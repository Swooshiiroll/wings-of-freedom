#include "core/sound_recipe.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace wof {
namespace {

constexpr std::array<const char*, kWaves> kWaveWords{"square", "triangle", "saw", "sine", "noise"};
// SoundKind's words, None's first (never written: a recipe of no type leaves the line out).
constexpr std::array<const char*, kSoundKinds> kKindWords{"none", "engines", "guns", "explosions",
                                                          "wind-cues"};

constexpr std::int64_t kMicro = 1'000'000;
constexpr std::int64_t kMaxWhole = 1'000'000; // far past any number a recipe needs
constexpr std::int64_t kMaxMicroSeconds = std::int64_t{kMaxSoundSeconds} * kMicro;
constexpr std::int32_t kOverToTheEnd = -1; // a slide with no "over": resolved once the length is

// The words of one line, without its comment: split at spaces and tabs, with "->" a word of its
// own even when it's written without spaces (440->220).
void tokenize(std::string_view line, std::vector<std::string_view>& out) {
    out.clear();
    std::size_t i = 0;
    while (i < line.size()) {
        const char c = line[i];
        if (c == '#') {
            break;
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            ++i;
            continue;
        }
        if (line.substr(i, 2) == "->") {
            out.push_back(line.substr(i, 2));
            i += 2;
            continue;
        }
        std::size_t end = i;
        while (end < line.size() && line[end] != ' ' && line[end] != '\t' && line[end] != '\r' &&
               line[end] != '#' && line.substr(end, 2) != "->") {
            ++end;
        }
        out.push_back(line.substr(i, end - i));
        i = end;
    }
}

// A plain decimal ("440", "0.25", ".5") in millionths, rounded half up past the sixth decimal.
// Integer maths only, so every compiler reads a recipe the same way. No signs.
std::optional<std::int64_t> parse_micros(std::string_view s) {
    std::size_t i = 0;
    std::int64_t whole = 0;
    bool digits = false;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
        whole = whole * 10 + (s[i] - '0');
        digits = true;
        if (whole > kMaxWhole) {
            return std::nullopt;
        }
        ++i;
    }
    std::int64_t frac = 0;
    if (i < s.size() && s[i] == '.') {
        ++i;
        int places = 0;
        bool round_up = false;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
            if (places < 6) {
                frac = frac * 10 + (s[i] - '0');
            } else if (places == 6) {
                round_up = s[i] >= '5';
            }
            ++places;
            digits = true;
            ++i;
        }
        for (int p = places; p < 6; ++p) {
            frac *= 10;
        }
        if (round_up) {
            ++frac;
        }
    }
    if (!digits || i != s.size()) {
        return std::nullopt;
    }
    return whole * kMicro + frac;
}

template <std::size_t N>
std::optional<std::size_t> word_index(const std::array<const char*, N>& words, std::string_view w) {
    for (std::size_t i = 0; i < N; ++i) {
        if (w == words[i]) {
            return i;
        }
    }
    return std::nullopt;
}

std::string quoted(std::string_view w) {
    return "\"" + std::string(w) + "\"";
}

// What a slide's numbers are: their unit's conversion and range, for its messages.
struct SlideKind {
    std::int64_t lo_micros;
    std::int64_t hi_micros;
    const char* what; // "a pitch is in Hz, 1 to 20000"
};

// Reads `VALUE [-> VALUE [over SECONDS]]` from tokens[from] on, in milli-Hz. On a mistake, `why`
// says what's wrong.
std::optional<Slide> read_slide(const std::vector<std::string_view>& t, std::size_t from,
                                const SlideKind& kind, std::string& why) {
    const std::size_t n = t.size() - from;
    if (n != 1 && n != 3 && n != 5) {
        why = "a slide is written like 440 -> 220 over 0.3";
        return std::nullopt;
    }
    const auto value = [&](std::string_view w) -> std::optional<std::int32_t> {
        const auto v = parse_micros(w);
        if (!v || *v < kind.lo_micros || *v > kind.hi_micros) {
            why = quoted(w) + ": " + kind.what;
            return std::nullopt;
        }
        return mhz_of_micros(*v);
    };
    const auto a = value(t[from]);
    if (!a) {
        return std::nullopt;
    }
    Slide s{*a, *a, 0};
    if (n == 1) {
        return s;
    }
    if (t[from + 1] != "->") {
        why = "a slide is written like 440 -> 220 over 0.3";
        return std::nullopt;
    }
    const auto b = value(t[from + 2]);
    if (!b) {
        return std::nullopt;
    }
    s.to = *b;
    s.over = kOverToTheEnd;
    if (n == 5) {
        if (t[from + 3] != "over") {
            why = "a slide is written like 440 -> 220 over 0.3";
            return std::nullopt;
        }
        const auto over = parse_micros(t[from + 4]);
        if (!over || *over <= 0 || *over > kMaxMicroSeconds) {
            why = "a slide's \"over\" is in seconds, above 0 and up to 60";
            return std::nullopt;
        }
        s.over = std::max(1, samples_of_micros(*over));
    }
    return s;
}

// Seconds (0 to 60) in samples.
std::optional<std::int32_t> read_seconds(std::string_view w) {
    const auto v = parse_micros(w);
    if (!v || *v > kMaxMicroSeconds) {
        return std::nullopt;
    }
    return samples_of_micros(*v);
}

// A share from 0 to 1 in Q16.
std::optional<std::int32_t> read_share(std::string_view w, std::int64_t lo = 0,
                                       std::int64_t hi = kMicro) {
    const auto v = parse_micros(w);
    if (!v || *v < lo || *v > hi) {
        return std::nullopt;
    }
    return q16_of_micros(*v);
}

// Which of a voice's lines it has had, so each comes once.
struct VoiceSeen {
    int line = 0; // the voice line's
    bool pitch = false;
    bool duty = false;
    bool envelope = false;
    bool gain = false;
    bool start = false;
    bool bark = false;
    int rough = 0; // the rough line's: noise needs a bark for it, which may come after
    bool follow = false;
    bool swell = false;
    bool prop = false;
};

// The bark line's `width`, `depth` and `rise` after its rate: `width SHARE depth SHARE rise SHARE`,
// any of them, in any order. On a mistake, `why` says what's wrong.
bool read_bark_shape(const std::vector<std::string_view>& t, RecipeVoice& v, std::string& why) {
    std::array<bool, 3> had{};
    for (std::size_t i = 2; i < t.size(); i += 2) {
        constexpr std::array<const char*, 3> kWords{"width", "depth", "rise"};
        const auto which = word_index(kWords, t[i]);
        if (!which || i + 1 >= t.size()) {
            why = "a bark is written like bark 300 width 0.4 depth 0.9 rise 0.1";
            return false;
        }
        if (had[*which]) {
            why = "the bark has " + quoted(t[i]) + " twice";
            return false;
        }
        had[*which] = true;
        const auto s = *which == 0   ? read_share(t[i + 1], 50'000)
                       : *which == 1 ? read_share(t[i + 1])
                                     : read_share(t[i + 1], 10'000);
        if (!s) {
            why = *which == 0   ? "a bark's width is a share of its cycle, 0.05 to 1"
                  : *which == 1 ? "a bark's depth is a share, 0 to 1"
                                : "a bark's rise is a share of its cycle, 0.01 to 1";
            return false;
        }
        (*which == 0 ? v.bark_width : *which == 1 ? v.bark_depth : v.bark_rise) = *s;
    }
    // A soft bark rises, then falls, within its cycle: past it, the next stroke's rise would cut
    // its fall off with an edge.
    if (v.bark_rise != 0 && v.bark_rise + v.bark_width > kUnity) {
        why = "a bark's rise and width together are a whole cycle at most";
        return false;
    }
    return true;
}

// The afterfire line: `afterfire SIZE [rate N] [for S] [muffle HZ]`, what follows the size in any
// order. On a mistake, `why` says what's wrong.
std::optional<RecipeAfterfire> read_afterfire(const std::vector<std::string_view>& t,
                                              std::string& why) {
    RecipeAfterfire a;
    const auto size = t.size() >= 2 ? read_share(t[1]) : std::nullopt;
    if (!size) {
        why = "an afterfire's size is a share, 0 to 1 (afterfire 0.3 rate 4 for 1.5)";
        return std::nullopt;
    }
    a.size = *size;
    std::array<bool, 3> had{};
    for (std::size_t i = 2; i < t.size(); i += 2) {
        constexpr std::array<const char*, 3> kWords{"rate", "for", "muffle"};
        const auto which = word_index(kWords, t[i]);
        if (!which || i + 1 >= t.size()) {
            why = "an afterfire is written like afterfire 0.3 rate 4 for 1.5 muffle 720";
            return std::nullopt;
        }
        if (had[*which]) {
            why = "the afterfire has " + quoted(t[i]) + " twice";
            return std::nullopt;
        }
        had[*which] = true;
        const auto v = parse_micros(t[i + 1]);
        if (*which == 0 && v && *v >= kMicro && *v <= 20 * kMicro) {
            a.rate_mhz = static_cast<std::int32_t>((*v + 500) / 1000);
        } else if (*which == 1 && v && *v >= kMicro / 5 && *v <= 5 * kMicro) {
            a.ms = static_cast<std::int32_t>((*v + 500) / 1000);
        } else if (*which == 2 && v && *v >= 100 * kMicro && *v <= 4000 * kMicro) {
            a.muffle_mhz = mhz_of_micros(*v);
        } else {
            why = *which == 0   ? "an afterfire's rate is pops a second, 1 to 20"
                  : *which == 1 ? "an afterfire's \"for\" is in seconds, 0.2 to 5"
                                : "an afterfire's muffle is in Hz, 100 to 4000";
            return std::nullopt;
        }
    }
    return a;
}

} // namespace

const char* wave_word(Wave w) noexcept {
    return kWaveWords[static_cast<std::size_t>(w)];
}

const char* kind_word(SoundKind k) noexcept {
    return kKindWords[static_cast<std::size_t>(k)];
}

RecipeParse parse_recipe(std::string_view text) {
    RecipeParse out;
    Recipe& r = out.recipe;
    r.voices.reserve(kMaxRecipeVoices);
    const auto fail = [&out](int line, std::string message) {
        out.errors.push_back({line, std::move(message)});
    };
    int header_line = 0;
    int length_line = 0;
    int loop_line = 0;
    int rpm_line = 0;
    int idle_line = 0;
    int kind_line = 0;
    int highcut_line = 0;
    int afterfire_line = 0;
    std::vector<VoiceSeen> seen;
    seen.reserve(kMaxRecipeVoices);
    // The voice the lines are setting: the recipe's last, or, past the most voices, a spare whose
    // lines are still checked for their own mistakes.
    RecipeVoice spare;
    VoiceSeen spare_seen;
    RecipeVoice* voice = nullptr;
    VoiceSeen* voice_seen = nullptr;

    int line_no = 0;
    std::size_t begin = 0;
    std::vector<std::string_view> t;
    while (begin <= text.size()) {
        std::size_t end = text.find('\n', begin);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        const std::string_view line = text.substr(begin, end - begin);
        ++line_no;
        begin = end + 1;
        tokenize(line, t);
        if (t.empty()) {
            continue;
        }
        const std::string_view word = t[0];
        if (header_line == 0) {
            header_line = line_no;
            if (word != "sound") {
                fail(line_no, "a sound starts with \"sound 1\"");
                // Read on regardless, to report the rest of its mistakes too.
            } else {
                const auto v = t.size() == 2 ? parse_micros(t[1]) : std::nullopt;
                if (!v || *v != std::int64_t{kRecipeFormat} * kMicro) {
                    fail(line_no, "this game reads sound format 1");
                }
                continue;
            }
        }
        if (word == "sound") {
            fail(line_no, "\"sound\" comes once, first");
            continue;
        }
        if (word == "length") {
            const auto v = t.size() == 2 ? parse_micros(t[1]) : std::nullopt;
            if (length_line != 0) {
                fail(line_no, "a sound has one length");
            } else if (!v || *v <= 0 || *v > kMaxMicroSeconds) {
                fail(line_no, "length is in seconds, above 0 and up to 60");
            } else {
                r.length = std::max(1, samples_of_micros(*v));
                length_line = line_no;
            }
            continue;
        }
        if (word == "loop") {
            if (t.size() != 1) {
                fail(line_no, "loop takes nothing after it");
            } else if (loop_line != 0) {
                fail(line_no, "loop comes once");
            } else {
                r.loop = true;
                loop_line = line_no;
            }
            continue;
        }
        if (word == "rpm") {
            const auto v = t.size() == 2 ? parse_micros(t[1]) : std::nullopt;
            if (rpm_line != 0) {
                fail(line_no, "a sound has one rpm");
            } else if (!v || *v < std::int64_t{kMinRecipeRpm} * kMicro ||
                       *v > std::int64_t{kMaxRecipeRpm} * kMicro) {
                fail(line_no, "rpm is the engine's speed it's written at, 100 to 10000");
            } else {
                r.rpm = static_cast<std::int32_t>((*v + kMicro / 2) / kMicro);
                rpm_line = line_no;
            }
            continue;
        }
        if (word == "idle") {
            const auto v = t.size() == 2 ? read_share(t[1], 10'000) : std::nullopt;
            if (idle_line != 0) {
                fail(line_no, "a sound has one idle");
            } else if (!v) {
                fail(line_no, "idle is a share of the full pitch, 0.01 to 1");
            } else {
                r.idle = *v;
                idle_line = line_no;
            }
            continue;
        }
        if (word == "kind") {
            // Its type (#407): "none" isn't written, so it isn't read either.
            const auto k = t.size() == 2 ? word_index(kKindWords, t[1]) : std::nullopt;
            if (kind_line != 0) {
                fail(line_no, "a sound has one kind");
            } else if (!k || *k == 0) {
                fail(line_no, "a kind is engines, guns, explosions or wind-cues");
            } else {
                r.kind = static_cast<SoundKind>(*k);
                kind_line = line_no;
            }
            continue;
        }
        if (word == "highcut") {
            // The whole sound's high-cut (owner, 2026-12-19): an engine's scratchy top.
            const auto v = t.size() == 2 ? parse_micros(t[1]) : std::nullopt;
            if (highcut_line != 0) {
                fail(line_no, "a sound has one highcut");
            } else if (!v || *v < std::int64_t{kMinCutoffMhz} * 1000 ||
                       *v > std::int64_t{kMaxCutoffMhz} * 1000) {
                fail(line_no, "a highcut is in Hz, 10 to 20000");
            } else {
                r.highcut = mhz_of_micros(*v);
                highcut_line = line_no;
            }
            continue;
        }
        if (word == "afterfire") {
            std::string why;
            const auto a = read_afterfire(t, why);
            if (afterfire_line != 0) {
                fail(line_no, "a sound has one afterfire");
            } else if (!a) {
                fail(line_no, why);
            } else {
                r.afterfire = *a;
                afterfire_line = line_no;
            }
            continue;
        }
        if (word == "voice") {
            const auto w = t.size() == 2 ? word_index(kWaveWords, t[1]) : std::nullopt;
            if (!w) {
                fail(line_no, "a voice is square, triangle, saw, sine or noise");
            }
            if (static_cast<int>(r.voices.size()) >= kMaxRecipeVoices) {
                fail(line_no, "a sound has at most 8 voices");
                spare = RecipeVoice{};
                spare_seen = VoiceSeen{};
                voice = &spare;
                voice_seen = &spare_seen;
            } else {
                r.voices.emplace_back();
                seen.push_back(VoiceSeen{});
                voice = &r.voices.back();
                voice_seen = &seen.back();
            }
            voice_seen->line = w ? line_no : 0; // a bad voice isn't checked for its pitch
            voice->wave = w ? static_cast<Wave>(*w) : Wave::Square;
            continue;
        }
        const bool voice_word = word == "pitch" || word == "duty" || word == "envelope" ||
                                word == "filter" || word == "gain" || word == "start" ||
                                word == "bark" || word == "rough" || word == "follow" ||
                                word == "swell" || word == "prop";
        if (!voice_word) {
            fail(line_no, quoted(word) + " isn't something a sound has");
            continue;
        }
        if (voice == nullptr) {
            fail(line_no, quoted(word) + " belongs to a voice: put it under a voice line");
            continue;
        }
        RecipeVoice& v = *voice;
        VoiceSeen& vs = *voice_seen;
        const bool noise = v.wave == Wave::Noise;
        if (word == "pitch") {
            const SlideKind kind =
                noise
                    ? SlideKind{1 * kMicro, 48'000 * kMicro, "a noise's pitch is in Hz, 1 to 48000"}
                    : SlideKind{1 * kMicro, 20'000 * kMicro, "a pitch is in Hz, 1 to 20000"};
            std::string why;
            const auto s = read_slide(t, 1, kind, why);
            if (vs.pitch) {
                fail(line_no, "a voice has one pitch");
            } else if (!s) {
                fail(line_no, why);
            } else {
                v.pitch = *s;
                vs.pitch = true;
            }
            continue;
        }
        if (word == "duty") {
            const auto d = t.size() == 2 ? read_share(t[1], 10'000, 990'000) : std::nullopt;
            if (v.wave != Wave::Square) {
                fail(line_no, "duty is for square voices");
            } else if (vs.duty) {
                fail(line_no, "a voice has one duty");
            } else if (!d) {
                fail(line_no, "duty is a share of the cycle, 0.01 to 0.99");
            } else {
                v.duty = *d;
                vs.duty = true;
            }
            continue;
        }
        if (word == "envelope") {
            if (vs.envelope) {
                fail(line_no, "a voice has one envelope");
                continue;
            }
            Envelope e;
            std::array<bool, 4> had{};
            std::string why;
            if (t.size() < 3 || t.size() % 2 == 0) {
                why = "an envelope is written like attack 0.01 decay 0.1 sustain 0.5 release 0.2";
            }
            for (std::size_t i = 1; why.empty() && i + 1 < t.size(); i += 2) {
                constexpr std::array<const char*, 4> kStages{"attack", "decay", "sustain",
                                                             "release"};
                const auto stage = word_index(kStages, t[i]);
                if (!stage) {
                    why = quoted(t[i]) + " isn't attack, decay, sustain or release";
                } else if (had[*stage]) {
                    why = "the envelope has " + quoted(t[i]) + " twice";
                } else if (*stage == 2) {
                    const auto s = read_share(t[i + 1]);
                    if (!s) {
                        why = "sustain is a level, 0 to 1";
                    } else {
                        e.sustain = *s;
                    }
                } else {
                    const auto s = read_seconds(t[i + 1]);
                    if (!s) {
                        why = std::string(kStages[*stage]) + " is in seconds, 0 to 60";
                    } else {
                        (*stage == 0 ? e.attack : *stage == 1 ? e.decay : e.release) = *s;
                    }
                }
                if (stage) {
                    had[*stage] = true;
                }
            }
            if (!why.empty()) {
                fail(line_no, why);
            } else {
                v.envelope = e;
                vs.envelope = true;
            }
            continue;
        }
        if (word == "filter") {
            const bool low = t.size() >= 2 && t[1] == "lowpass";
            const bool high = t.size() >= 2 && t[1] == "highpass";
            if (!low && !high) {
                fail(line_no, "a filter is lowpass or highpass, then its cutoff in Hz");
                continue;
            }
            RecipeFilter& f = low ? v.lowpass : v.highpass;
            // "track [POWER]" last: the cutoff follows the voice's pitch (owner, 2026-12-20).
            std::size_t words = t.size();
            std::optional<std::int32_t> track = 0;
            if (words >= 4 && t[words - 1] == "track") {
                track = kUnity;
                words -= 1;
            } else if (words >= 5 && t[words - 2] == "track") {
                track = read_share(t[words - 1], 10'000, 2 * kMicro);
                words -= 2;
            }
            const std::vector<std::string_view> cut(t.begin(),
                                                    t.begin() + static_cast<std::ptrdiff_t>(words));
            std::string why;
            const auto s = cut.size() >= 3 ? read_slide(cut, 2,
                                                        SlideKind{10 * kMicro, 20'000 * kMicro,
                                                                  "a cutoff is in Hz, 10 to 20000"},
                                                        why)
                                           : std::nullopt;
            if (f.on) {
                fail(line_no, std::string("a voice has one ") + (low ? "lowpass" : "highpass"));
            } else if (!track) {
                fail(line_no, "a filter's track is a power of the voice's pitch, 0.01 to 2");
            } else if (!s) {
                fail(line_no, why.empty() ? "a filter needs its cutoff in Hz" : why);
            } else {
                f.on = true;
                f.cutoff = *s;
                f.track = *track;
            }
            continue;
        }
        if (word == "gain") {
            const auto g = t.size() == 2 ? read_share(t[1]) : std::nullopt;
            if (vs.gain) {
                fail(line_no, "a voice has one gain");
            } else if (!g) {
                fail(line_no, "gain is a share, 0 to 1");
            } else {
                v.gain = *g;
                vs.gain = true;
            }
            continue;
        }
        if (word == "bark") {
            const auto hz = t.size() >= 2 ? parse_micros(t[1]) : std::nullopt;
            std::string why;
            RecipeVoice shaped = v;
            if (vs.bark) {
                fail(line_no, "a voice has one bark");
            } else if (!hz || *hz < kMicro || *hz > 20'000 * kMicro) {
                fail(line_no, "a bark's rate is in Hz, 1 to 20000 (bark 300 width 0.4 depth 0.9)");
            } else if (!read_bark_shape(t, shaped, why)) {
                fail(line_no, why);
            } else {
                v.bark = mhz_of_micros(*hz);
                v.bark_width = shaped.bark_width;
                v.bark_depth = shaped.bark_depth;
                v.bark_rise = shaped.bark_rise;
                vs.bark = true;
            }
            continue;
        }
        if (word == "rough") {
            const auto s = t.size() == 2 ? read_share(t[1]) : std::nullopt;
            if (vs.rough != 0) {
                fail(line_no, "a voice has one rough");
            } else if (!s) {
                fail(line_no, "rough is a share, 0 to 1");
            } else {
                v.rough = *s;
                vs.rough = line_no;
            }
            continue;
        }
        if (word == "follow" || word == "swell") {
            const bool follow = word == "follow";
            const auto s = t.size() == 2 ? read_share(t[1], 0, 4 * kMicro) : std::nullopt;
            if (follow ? vs.follow : vs.swell) {
                fail(line_no, std::string("a voice has one ") + (follow ? "follow" : "swell"));
            } else if (!s) {
                fail(line_no, std::string(follow ? "follow" : "swell") +
                                  " is a power of the rpm share, 0 to 4");
            } else {
                (follow ? v.follow : v.swell) = *s;
                (follow ? vs.follow : vs.swell) = true;
            }
            continue;
        }
        if (word == "prop") {
            const auto s = t.size() == 2 ? read_share(t[1], 250'000, 8 * kMicro) : std::nullopt;
            if (noise) {
                fail(line_no, "prop is for square, triangle, saw and sine voices");
            } else if (vs.prop) {
                fail(line_no, "a voice has one prop");
            } else if (!s) {
                fail(line_no, "prop is a multiple of the blade-pass, 0.25 to 8");
            } else {
                v.prop = *s;
                vs.prop = true;
            }
            continue;
        }
        // start
        const auto s = t.size() == 2 ? read_seconds(t[1]) : std::nullopt;
        if (vs.start) {
            fail(line_no, "a voice has one start");
        } else if (!s) {
            fail(line_no, "start is in seconds, 0 to 60");
        } else {
            v.start = *s;
            vs.start = true;
        }
    }

    if (header_line == 0) {
        fail(1, "a sound starts with \"sound 1\"");
        return out;
    }
    if (length_line == 0) {
        fail(header_line, "a sound needs its length (length 0.5)");
    }
    if (r.voices.empty()) {
        fail(header_line, "a sound needs a voice (voice square)");
    }
    if (afterfire_line != 0 && !r.loop) {
        fail(afterfire_line, "afterfire is an engine's, which is a loop");
    }
    for (std::size_t i = 0; i < r.voices.size(); ++i) {
        RecipeVoice& v = r.voices[i];
        const VoiceSeen& vs = seen[i];
        if (vs.line == 0) {
            continue; // its own line was wrong
        }
        if (v.wave != Wave::Noise && !vs.pitch) {
            fail(vs.line, std::string("a ") + wave_word(v.wave) + " voice needs its pitch");
        }
        if (v.wave == Wave::Noise && vs.rough != 0 && !vs.bark) {
            // Plain noise has no cycles to vary: it's random already.
            fail(vs.rough, "rough on a noise voice needs a bark, whose swells it varies");
        }
        if (length_line != 0 && v.start >= r.length) {
            fail(vs.line, "this voice starts at or after the sound's end");
        } else if (length_line != 0 && !r.loop &&
                   std::int64_t{v.start} + std::max(v.envelope.release, kMinReleaseSamples) >=
                       r.length) {
            // A one-shot's voice is let go its release before the end: here that's at or before
            // its start, so it would be silent.
            fail(vs.line, "this voice's release (2 ms at least) doesn't fit between its start and "
                          "the sound's end");
        }
        // Slides and sweeps with no "over" take until the sound's end.
        for (Slide* s : {&v.pitch, &v.lowpass.cutoff, &v.highpass.cutoff}) {
            if (s->over == kOverToTheEnd) {
                s->over = std::max(1, r.length - v.start);
            }
        }
    }
    std::stable_sort(out.errors.begin(), out.errors.end(),
                     [](const RecipeError& a, const RecipeError& b) { return a.line < b.line; });
    return out;
}

} // namespace wof
