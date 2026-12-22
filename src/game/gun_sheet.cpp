#include "game/gun_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/engine_sound.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_model.hpp"
#include "core/gun_spec.hpp"
#include "core/gun_voice.hpp"
#include "core/gunners.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "core/sound_space.hpp"
#include "core/synth.hpp"
#include "core/upgrades.hpp"
#include "game/asset_path.hpp"
#include "game/audio.hpp"

namespace wof::game {
namespace {

constexpr std::string_view kGunSpecs = "sound/guns";
constexpr int kRate = kSampleRate;
// Room after the trigger's let go for the last shots, the body and the limiter to ring out.
constexpr int kTail = kMaxGunTableSamples + kGunTailSamples + kMaxGunLook;
// A single shot's WAV: 50 ms of quiet, the shot, quiet to 0.4 s (0.6 s for the longest tables).
constexpr int kSingleLead = kRate / 20;
// A gun's burst fires at least this many shots (the slow cannon's 1.5 s would hold too few to
// measure their pulse).
constexpr int kBurstShots = 6;
// Each render is timed this many times, the fastest kept (a busy machine's hiccups left out).
constexpr int kTimings = 3;
// The spec's automatic guards (design/sound_guns.md, Validation).
constexpr double kMaxPulseError = 0.02;
constexpr double kMaxFitPeakDb = -1.0;
constexpr double kMaxCostPercent = 0.4;
// Your engine at full throttle, as the spec reckons it (How loud your guns play): ARCADE's bed
// (own_engine 0.4) and SIMULATION's (sim_own_engine 1.0), dBFS RMS; and where an eight-Browning
// burst sits against it as played, its voice at the mode's gain (own_guns, sim_own_guns): 4-8 dB
// over the bed (decided 39), and within 3 dB either way of SIMULATION's (decided 40).
constexpr double kBedDb = -27.5;
constexpr double kSimEngineDb = -19.5;
constexpr double kOverBedLow = 4.0;
constexpr double kOverBedHigh = 8.0;
constexpr double kSimLevelWithin = 3.0;
// Nine gun voices at once, your own and the 8 nearest others (design/sound_guns.md, Cost: a
// 16-plane dogfight), under this share of a core.
constexpr double kMaxFightPercent = 3.0;
// The fly-by (core/sound_space.hpp, fly_by_heard) in the game's ticks, and how long after it the
// last shots may ring.
constexpr int kFlyByTicks = static_cast<int>(kFlyBySeconds) * 60;
constexpr int kFlyByTailTicks = 60;
// How far off eight Brownings of another plane are measured (build plan C), u.
constexpr std::array<int, 4> kFarSteps{100, 400, 1000, 2000};
// The fits that fly past (build plan A's five).
constexpr std::array<std::string_view, 5> kFlyByFits{"hurricane1-0", "bf109f4-0", "p47d-0",
                                                     "fw190a3-0", "spitfire5b-0"};
// Report centres are held to the energies' order between guns whose energies differ by more than
// this share (closer ones, the rifle-calibre guns' 3.0-3.3 kJ, may fall either way).
constexpr double kOrderTie = 0.10;
// Where a gun sounds hollow (decided 26): the band between the thump and the crack.
constexpr double kBodyLowHz = 200.0;
constexpr double kBodyHighHz = 800.0;
constexpr double kCrackLowHz = 1000.0;
// The five named guns of build plan A, each with a crack-led burst too (decided 30's reference).
constexpr std::array<GunType, 5> kNamedGuns{GunType::Browning303, GunType::Mg17,
                                            GunType::Browning50, GunType::Mg151_20,
                                            GunType::HispanoII};

std::string fixed(double v, int places) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

// Decibels with their sign: "+5.8 dB".
std::string signed_db(double db) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%+.1f dB", db);
    return buf;
}

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](char c) {
        return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    });
    return s;
}

std::string pad_to(std::string s, std::size_t width) {
    if (s.size() < width) {
        s.append(width - s.size(), ' ');
    }
    return s;
}

std::optional<std::string> read_text(const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return std::nullopt;
    }
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

bool save_picture(const Canvas& picture, const std::string& path) {
    std::vector<Colour> pixels = picture.pixels();
    SDL_Surface* s =
        SDL_CreateSurfaceFrom(picture.width(), picture.height(), SDL_PIXELFORMAT_ARGB8888,
                              pixels.data(), picture.width() * 4);
    const bool ok = s != nullptr && SDL_SavePNG(s, path.c_str());
    if (!ok) {
        SDL_Log("saving %s failed: %s", path.c_str(), SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok;
}

// The WAV and the picture of `samples` as NAME.wav and NAME.png; false if either didn't save.
bool save_sound(const std::string& folder, const std::string& name, const std::string& title,
                const std::vector<std::int16_t>& samples, const SoundNumbers& n) {
    bool ok = true;
    const std::vector<std::uint8_t> wav = wav_bytes(samples);
    const std::string wav_path = folder + name + ".wav";
    if (!SDL_SaveFile(wav_path.c_str(), wav.data(), wav.size())) {
        SDL_Log("saving %s failed: %s", wav_path.c_str(), SDL_GetError());
        ok = false;
    }
    return save_picture(sound_picture(title, samples, n), folder + name + ".png") && ok;
}

// The RMS (dBFS) of samples [from, to).
double rms_db(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to) {
    to = std::min(to, s.size());
    if (to <= from) {
        return kSilentDb;
    }
    double sum = 0.0;
    for (std::size_t i = from; i < to; ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    const double rms = std::sqrt(sum / static_cast<double>(to - from));
    return rms > 0.0 ? 20.0 * std::log10(rms / 32768.0) : kSilentDb;
}

// A Q24 gain in dB.
double q24_db(std::int32_t g) {
    return g > 0 ? 20.0 * std::log10(static_cast<double>(g) / (1 << 24)) : kSilentDb;
}

// A render of the gun voice (render_gun_voice), timed: the fastest of kTimings, as a share of a
// core, with what the voice did.
struct Timed {
    std::vector<std::int16_t> samples;
    GunVoiceStats stats;
    double percent = 0.0;
};
Timed render_timed(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                   std::string_view who, int held, const GunSoundParams& p) {
    Timed t;
    double best = 1e30;
    for (int k = 0; k < kTimings; ++k) {
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        t.samples = render_gun_voice(slots, count, who, held, held + kTail, false, p, &t.stats);
        const double took = static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                            static_cast<double>(SDL_GetPerformanceFrequency());
        best = std::min(best, took);
    }
    const double seconds = static_cast<double>(std::max<std::size_t>(1, t.samples.size())) / kRate;
    t.percent = 100.0 * best / seconds;
    return t;
}

// The report's centre (design/sound_guns.md, Validation): each variant's outside table (the report
// alone) measured on its own, the variants' mean (so their ±1 dB doesn't weigh one over another).
double report_centre_hz(const GunTables& t) {
    double sum = 0.0;
    for (int v = 0; v < t.variants; ++v) {
        const std::int16_t* r = t.table(GunMix::Outside, v);
        sum += shot_centre_hz(std::vector<std::int16_t>(r, r + t.length),
                              static_cast<std::size_t>(t.pre));
    }
    return t.variants > 0 ? sum / t.variants : 0.0;
}

// Where a sound's power is (decided 26 and 30): its thump's band, the hollow band between the thump
// and the crack, and the crack's, each as a share of the whole (dB).
std::string bands_of(const std::vector<std::int16_t>& s) {
    return "under 200 Hz " + fixed(band_share_db(s, 0.0, kBodyLowHz), 1) + " dB, 200-800 Hz " +
           fixed(band_share_db(s, kBodyLowHz, kBodyHighHz), 1) + " dB, over 1 kHz " +
           fixed(band_share_db(s, kCrackLowHz, kRate / 2.0 + 1.0), 1) + " dB";
}

// The limiter's work on a render: its deepest gain reduction and the share of samples it held.
std::string limiter_of(const GunVoiceStats& s, std::size_t samples) {
    return "limiter " + fixed(-q24_db(s.lowest_q24), 1) + " dB at most, on " +
           fixed(100.0 * static_cast<double>(s.limited) /
                     static_cast<double>(std::max<std::size_t>(1, samples)),
                 1) +
           "% of it";
}

// A gun's pulse, measured over the band its rate is in: the envelope against itself; for a gun past
// 50 a second (the M61A2: its shots a tone, their envelope too even to read so), the strongest line
// of the pulse spectrum within a fifth of its rate, between its bins.
double pulse_of(const std::vector<std::int16_t>& s, double rate) {
    if (rate <= 50.0) {
        return shot_rate_hz(s, std::min(1.0, rate * 0.5), std::max(60.0, rate * 1.5));
    }
    const std::vector<double> spectrum = pulse_spectrum(s);
    const double bin = pulse_bin_hz();
    const auto lo = static_cast<std::size_t>(rate * 0.8 / bin);
    const auto hi = std::min(spectrum.size() - 2, static_cast<std::size_t>(rate * 1.2 / bin));
    std::size_t best = lo;
    for (std::size_t k = lo; k <= hi; ++k) {
        best = spectrum[k] > spectrum[best] ? k : best;
    }
    if (best == 0 || best + 1 >= spectrum.size()) {
        return 0.0;
    }
    const double a = spectrum[best - 1];
    const double b = spectrum[best];
    const double c = spectrum[best + 1];
    const double den = a - 2.0 * b + c;
    const double shift = den < 0.0 ? std::clamp(0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
    return (static_cast<double>(best) + shift) * bin;
}

// Another plane's guns as the game plays them, through its mixer (build plan C): each tick (as a
// frame of the game) `heard(tick)` says how, and `fires(tick)` whether its triggers are held. At
// the mixer's full volumes and panned hard left, so the left side is the voice at its gain, as the
// levels here are reckoned; the pan is left out of a mono WAV.
struct Outside {
    std::vector<std::int16_t> samples;
    GunVoiceStats stats;
};
template <typename Heard, typename Fires>
Outside render_outside(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                       std::string_view who, const GunSoundParams& gun, int ticks, int tail,
                       Heard heard, Fires fires) {
    Outside o;
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < kMaxGunSlots; ++s) {
        seeds[static_cast<std::size_t>(s)] = gun_seed(who, s);
    }
    const auto left = [&heard](int tick) {
        VoiceParams v = heard(tick);
        v.pan = -1.0f;
        return v;
    };
    Mixer mixer(4, 1);
    PlayOptions how;
    how.kind = SoundKind::Guns;
    const VoiceId id = mixer.play_guns(slots, count, seeds, gun, left(0), how);
    std::vector<std::int16_t> stereo(static_cast<std::size_t>(2 * kGunTickSamples));
    int pressed = -1; // the tick this burst's trigger was pressed
    for (int tick = 0; tick < ticks + tail; ++tick) {
        if (tick < ticks) {
            mixer.set(id, left(tick));
            pressed = !fires(tick) ? -1 : pressed < 0 ? tick : pressed;
            if (pressed >= 0) {
                std::array<int, kMaxGunSlots> rounds{};
                for (int s = 0; s < count; ++s) {
                    const auto i = static_cast<std::size_t>(s);
                    const std::int32_t rpm = slots[i].rpm * slots[i].guns;
                    rounds[i] = slots[i].tables == nullptr
                                    ? 0
                                    : static_cast<int>(rounds_by_tick(rpm, tick - pressed) -
                                                       rounds_by_tick(rpm, tick - pressed - 1));
                }
                mixer.fire(id, rounds);
            }
        } else if (tick == ticks + 3) {
            mixer.stop(id); // once every round has had time to fire
        }
        if (const GunVoice* v = mixer.gun_voice(id)) {
            o.stats = v->stats();
        } else {
            break; // rung out
        }
        mixer.mix(stereo.data(), kGunTickSamples);
        if (const GunVoice* v = mixer.gun_voice(id)) {
            o.stats = v->stats();
        }
        for (int i = 0; i < kGunTickSamples; ++i) {
            o.samples.push_back(stereo[static_cast<std::size_t>(2 * i)]);
        }
    }
    return o;
}

// A plane's guns flown past you firing (the sound board's fly-by): its share of your guns'
// loudness, its distance and Doppler, through `outside`.
template <typename Fires>
Outside render_fly_by(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                      std::string_view who, HearMode mode, const Muffle& outside,
                      const SoundParams& p, Fires fires) {
    bool merged = false;
    return render_outside(
        slots, count, who, outside_gun_params(p), kFlyByTicks, kFlyByTailTicks,
        [&](int tick) {
            const Heard h = fly_by_heard(static_cast<float>(tick) / 60.0f, p);
            VoiceParams v = outside_guns_heard(h.distance_u, mode, true, outside, p, merged);
            v.pitch = h.pitch;
            merged = v.merged;
            return v;
        },
        fires);
}

// What the mixer costs with these gun voices firing all at once, as a share of a core, less what
// it costs with none (the fastest of kTimings each).
struct CostVoice {
    std::array<GunSlotPlay, kMaxGunSlots> slots{};
    int count = 0;
    VoiceParams heard;
    GunSoundParams gun;
};
double mixer_percent(const std::vector<CostVoice>& voices) {
    constexpr int kTicks = 180;
    double best = 1e30;
    std::vector<std::int16_t> stereo(static_cast<std::size_t>(2 * kGunTickSamples));
    for (int k = 0; k < kTimings; ++k) {
        Mixer mixer(48, 8);
        std::vector<VoiceId> ids;
        for (std::size_t v = 0; v < voices.size(); ++v) {
            const CostVoice& c = voices[v];
            std::array<std::uint32_t, kMaxGunSlots> seeds{};
            for (int s = 0; s < kMaxGunSlots; ++s) {
                seeds[static_cast<std::size_t>(s)] = gun_seed(static_cast<int>(v), s);
            }
            ids.push_back(mixer.play_guns(c.slots, c.count, seeds, c.gun, c.heard));
        }
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int tick = 0; tick < kTicks; ++tick) {
            for (std::size_t v = 0; v < voices.size(); ++v) {
                const CostVoice& c = voices[v];
                std::array<int, kMaxGunSlots> rounds{};
                for (int s = 0; s < c.count; ++s) {
                    const auto i = static_cast<std::size_t>(s);
                    const std::int32_t rpm = c.slots[i].rpm * c.slots[i].guns;
                    rounds[i] =
                        static_cast<int>(rounds_by_tick(rpm, tick) - rounds_by_tick(rpm, tick - 1));
                }
                mixer.fire(ids[v], rounds);
            }
            mixer.mix(stereo.data(), kGunTickSamples);
        }
        const double took = static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                            static_cast<double>(SDL_GetPerformanceFrequency());
        best = std::min(best, took);
    }
    return 100.0 * best / (kTicks / 60.0);
}

// One gun's row and one fit's in the measures' table.
struct GunRow {
    std::string id;
    double energy_kj = 0.0;
    std::int32_t rpm = 0;
    std::string action;
    double report_hz = 0.0;
    double ring_hz = 0.0;
    double knock_hz = 0.0;
    double pulse = 0.0;
    double peak = 0.0;
    double rms = 0.0;
    double body = 0.0; // the 200-800 Hz share, dB
    double centre = 0.0;
    double cost = 0.0;
};
struct FitRow {
    std::string id;
    std::string guns;
    double shots_a_second = 0.0;
    double peak = 0.0;
    double rms = 0.0;
    double firing_rms = 0.0;
    double limit_db = 0.0;
    double sim_peak = 0.0;
    double sim_firing_rms = 0.0;
    double cost = 0.0;
    std::int64_t dropped = 0;
    std::int64_t rounds = 0;
    std::int64_t shots = 0;
};

// What a fit's guns are, as its line says: "8 x BROWNING .303 MK II (1,150), ...".
std::string guns_of(const GunFit& fit, const std::array<GunSpecEntry, kGunTypes>& specs,
                    bool gunners) {
    std::string s;
    for (int i = 0; i < fit.count; ++i) {
        const GunFitSlot& g = fit.slot[static_cast<std::size_t>(i)];
        if (g.gunner != gunners) {
            continue;
        }
        const GunSpecEntry& e = specs[static_cast<std::size_t>(g.type)];
        s += (s.empty() ? "" : ", ") + std::to_string(g.guns) + " x " +
             (e.ok() ? e.parse.spec.name : std::string(gun_type_id(g.type))) + " (" +
             std::to_string(g.rpm) + ")";
    }
    return s;
}

} // namespace

int save_gun_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const auto saved = [&result](bool ok) { result |= ok ? 0 : 1; };
    const GunSpecSource source = [&base](std::string_view id) {
        return read_text(asset_file(base, kGunSpecs, std::string(id) + ".txt"));
    };
    // ---- Every spec file there is parses with no mistakes (the calibres' generic ones too) ----
    int files = 0;
    for (const std::string& name : asset_names(base, kGunSpecs, ".txt")) {
        const std::string path = asset_file(base, kGunSpecs, name + ".txt");
        const std::optional<std::string> text = read_text(path);
        ++files;
        const GunSpecParse parse = text ? parse_gun_spec(*text, source) : GunSpecParse{};
        if (!text || !parse.ok()) {
            if (!text) {
                std::fprintf(stderr, "%s: can't read it\n", path.c_str());
            }
            for (const RecipeError& err : parse.errors) {
                std::fprintf(stderr, "%s:%d: %s\n", path.c_str(), err.line, err.message.c_str());
            }
            numbers += "gun spec " + name + "  MISTAKES (" + path + ")\n";
            result = 1;
        }
    }
    // ---- Each gun type's own spec; one playing its calibre's, or none, fails ----
    const std::array<GunSpecEntry, kGunTypes> specs = read_gun_specs(base, false);
    std::array<const GunSoundSpec*, kGunTypes> good{};
    for (int t = 0; t < kGunTypes; ++t) {
        const GunSpecEntry& e = specs[static_cast<std::size_t>(t)];
        const char* id = gun_type_id(static_cast<GunType>(t));
        if (!e.ok() || e.generic) {
            numbers += std::string("gun-") + id + "  " +
                       (e.ok() ? "NO SPEC OF ITS OWN: plays its calibre's (" + e.path + ")"
                               : std::string("NO SPEC: silent")) +
                       "\n";
            result = 1;
        }
        good[static_cast<std::size_t>(t)] =
            e.ok() ? &specs[static_cast<std::size_t>(t)].parse.spec : nullptr;
    }
    // ---- The tables, as the game builds them: every type and rate the planes fly with ----
    const SoundParams params;
    const GunSoundParams p = gun_params_of(params);
    const Uint64 built_from = SDL_GetTicksNS();
    const GunTableSet set = build_gun_table_set(good, gun_table_keys(), p);
    std::size_t table_samples = 0;
    for (const GunTables& t : set.tables) {
        table_samples += t.samples.size();
    }
    numbers += "gun tables (the game's, thump-led): " + std::to_string(files) + " spec files, " +
               std::to_string(set.keys.size()) + " gun types and rates, " +
               fixed(static_cast<double>(table_samples) * 2.0 / 1e6, 1) + " MB, built in " +
               fixed(static_cast<double>(SDL_GetTicksNS() - built_from) / 1e6, 0) + " ms\n";
    const auto tables_of = [&set](GunType type, std::int32_t rpm) -> const GunTables* {
        const int at = find_gun_table(set.keys, type, rpm);
        const GunTables* t = at >= 0 ? &set.tables[static_cast<std::size_t>(at)] : nullptr;
        return t != nullptr && !t->samples.empty() ? t : nullptr;
    };

    // The mechanism's figures (a gun's action and ring) only while a mix has it: decided 45 took it
    // out of them all.
    const bool mechanism = mechanism_heard();

    // ---- Every gun: one shot, and a burst, close (the named five's crack-led burst too) ----
    std::vector<GunRow> guns;
    for (int ti = 0; ti < kGunTypes; ++ti) {
        const auto type = static_cast<GunType>(ti);
        const std::int32_t rpm = gun_sheet_rpm(type);
        const GunTables* t = tables_of(type, rpm);
        if (t == nullptr) {
            continue;
        }
        const GunSoundSpec& spec = *good[static_cast<std::size_t>(ti)];
        const std::string id = gun_type_id(type);
        const std::string says = upper(spec.name);
        // One shot, close.
        std::vector<std::int16_t> single(
            static_cast<std::size_t>(std::max(kRate * 2 / 5, kSingleLead + t->length + kRate / 20)),
            0);
        const std::int16_t* shot = t->table(GunMix::Close, 0);
        for (int i = 0; i < t->length; ++i) {
            single[static_cast<std::size_t>(kSingleLead + i)] = shot[i];
        }
        const SoundNumbers sn = sound_numbers(single);
        numbers +=
            numbers_line("gun-" + id + "-single", sn,
                         "one shot, close (variant 0, from 50 ms; the table alone)") +
            "  report " + fixed(t->report_mhz / 1000.0, 0) + " Hz, " +
            (mechanism ? "ring " + fixed(t->ring_mhz / 1000.0, 0) + " Hz, " : std::string()) +
            "knock " + fixed(t->knock_mhz / 1000.0, 0) + " Hz  " + bands_of(single) + "\n";
        saved(
            save_sound(folder, "gun-" + id + "-single", says + "  (ONE SHOT, CLOSE)", single, sn));
        // One gun firing 1.5 s (at least kBurstShots shots), close, through the voice.
        const int held = std::max(kGunBurstSamples,
                                  static_cast<int>(std::ceil(kBurstShots * 60.0 / rpm * kRate)));
        const double seconds = static_cast<double>(held) / kRate;
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{t, GunMix::Close, rpm, 1}}};
        const Timed burst = render_timed(one, 1, id, held, p);
        const SoundNumbers bn = sound_numbers(burst.samples);
        const double rate = rpm / 60.0;
        // The pulse is the voice's shots while it fires (from 0.1 s to the let go: the burst's
        // start and end would swamp a fast gun's), measured before its body and limiter (which
        // hold a fast gun's envelope flat: the M61A2's 100 a second fuse into a tone).
        GunSoundParams dry = p;
        dry.body = false;
        dry.drive_cdb = 0;
        dry.ceiling_cdb = 0;
        const std::vector<std::int16_t> shots =
            render_gun_voice(one, 1, id, held, held + kTail, false, dry);
        const double pulse =
            pulse_of(std::vector<std::int16_t>(
                         shots.begin() + std::min<std::size_t>(shots.size(), kRate / 10),
                         shots.begin() +
                             std::min<std::size_t>(shots.size(), static_cast<std::size_t>(held))),
                     rate);
        numbers += numbers_line("gun-" + id + "-burst", bn,
                                "one gun, " + std::to_string(rpm) + " a minute, " +
                                    fixed(seconds, 1) + " s, close") +
                   "  rounds " + std::to_string(burst.stats.rounds) + ", shots " +
                   std::to_string(burst.stats.shots) + "  pulse (dry) " + fixed(pulse, 2) +
                   " a second (game " + fixed(rate, 2) + ", " +
                   fixed(100.0 * (pulse / rate - 1.0), 2) + "%)  " + bands_of(burst.samples) +
                   "  " + limiter_of(burst.stats, burst.samples.size()) + "  voice " +
                   fixed(burst.percent, 4) + "% of a core\n";
        saved(save_sound(folder, "gun-" + id + "-burst",
                         says + "  (" + std::to_string(rpm) + " A MINUTE, " + fixed(seconds, 1) +
                             " S, CLOSE)",
                         burst.samples, bn));
        // The named five: crack-led too, the reference (decided 30, 37).
        if (std::find(kNamedGuns.begin(), kNamedGuns.end(), type) != kNamedGuns.end()) {
            GunSoundParams crack = p;
            crack.lead = GunLead::Crack;
            const GunTables ct = build_gun_tables(spec, id, rpm, crack);
            const std::array<GunSlotPlay, kMaxGunSlots> cone{{{&ct, GunMix::Close, rpm, 1}}};
            GunVoiceStats cs;
            const std::vector<std::int16_t> c =
                render_gun_voice(cone, 1, id, held, held + kTail, false, crack, &cs);
            const SoundNumbers cn = sound_numbers(c);
            numbers += numbers_line("gun-" + id + "-burst-crack", cn,
                                    "crack-led (the reference), the same burst") +
                       "  " + bands_of(c) + "  " + limiter_of(cs, c.size()) + "\n";
            saved(save_sound(folder, "gun-" + id + "-burst-crack",
                             says + "  (" + std::to_string(rpm) + " A MINUTE, CLOSE, CRACK-LED)", c,
                             cn));
        }
        guns.push_back({id, spec.energy_j / 1000.0, rpm, action_word(spec.action),
                        t->report_mhz / 1000.0, t->ring_mhz / 1000.0, t->knock_mhz / 1000.0, pulse,
                        bn.peak_db, bn.rms_db,
                        band_share_db(burst.samples, kBodyLowHz, kBodyHighHz), report_centre_hz(*t),
                        burst.percent});
    }

    // ---- Every plane's fit at every GUNS step, from your cockpit, firing 3 s ----
    std::vector<FitRow> fits;
    // The fits the drive is shown on.
    struct SweepFit {
        std::string id;
        std::array<GunSlotPlay, kMaxGunSlots> slots;
        int count = 0;
    };
    std::vector<SweepFit> sweep;
    for (int pi = 0; pi < kPlaneTypes; ++pi) {
        const auto plane = static_cast<PlaneId>(pi);
        const PlaneType& pt = plane_type(plane);
        if (pt.role != Role::Fighter) {
            continue; // bombers aren't flown: their gunners fly past, below
        }
        const std::string pid(pt.id);
        const int steps = std::max(1, ladder_steps(plane, FitPart::Guns));
        for (int step = 0; step <= steps; ++step) {
            // The steps, then (step == steps) the plane's own gunner alone, if it takes one.
            const bool gunner = step == steps;
            if (gunner && !takes_rear_gunner(plane)) {
                break;
            }
            const GunFit fit =
                gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, gunner ? 0 : step)));
            std::array<GunSlotPlay, kMaxGunSlots> arcade = own_slots(fit, HearMode::Arcade, params);
            std::array<GunSlotPlay, kMaxGunSlots> sim =
                own_slots(fit, HearMode::Simulation, params);
            double shots_a_minute = 0.0;
            bool any = false;
            bool missing = false;
            for (int s = 0; s < fit.count; ++s) {
                const auto i = static_cast<std::size_t>(s);
                const GunFitSlot& g = fit.slot[i];
                // The trigger's guns, or the gunner's alone.
                const bool plays = g.gunner == gunner && g.rpm > 0;
                const GunTables* t = plays ? tables_of(g.type, g.rpm) : nullptr;
                missing = missing || (plays && t == nullptr);
                arcade[i].tables = t;
                sim[i].tables = t;
                if (t != nullptr) {
                    any = true;
                    shots_a_minute += static_cast<double>(g.rpm) * g.guns;
                }
            }
            const std::string name =
                "gun-" + pid + "-" + (gunner ? std::string("gunner") : std::to_string(step));
            if (missing) {
                numbers += name + "  NOT RENDERED: a gun's spec is missing\n";
                result = 1;
                continue;
            }
            if (!any) {
                continue; // no gun at this step (or only a gunner's: its own line)
            }
            const std::string fitted =
                gunner ? "REAR GUNNER" : fit_name(plane, FitPart::Guns, step);
            const std::string what = guns_of(fit, specs, gunner);
            const std::string says = upper(std::string(pt.name)) + ", GUNS " +
                                     (gunner ? std::string("(REAR GUNNER)")
                                             : std::to_string(step) + " " + upper(fitted));
            const Timed a = render_timed(arcade, fit.count, name, kGunFitSamples, p);
            const SoundNumbers an = sound_numbers(a.samples);
            const double firing = rms_db(a.samples, kRate / 10, kGunFitSamples);
            numbers += numbers_line(name, an,
                                    std::string("ARCADE, ") +
                                        (gunner ? "your gunner alone, at own_gunner"
                                                : "the trigger's guns (a gunner silent), close") +
                                        ", firing 3 s: " + what) +
                       "  rounds " + std::to_string(a.stats.rounds) + ", shots " +
                       std::to_string(a.stats.shots) + " (" + fixed(shots_a_minute / 60.0, 1) +
                       " a second), dropped " + std::to_string(a.stats.dropped) +
                       "  rms while firing " + fixed(firing, 1) + " dBFS  " + bands_of(a.samples) +
                       "  " + limiter_of(a.stats, a.samples.size()) + "  voice " +
                       fixed(a.percent, 4) + "% of a core\n";
            saved(save_sound(folder, name, says + "  (ARCADE)", a.samples, an));
            // SIMULATION: each slot's cockpit mix, through your own engine's canopy muffle (a
            // low-pass, as the mixer's), at the voice's own level as ARCADE's is: the game turns
            // each down by its mode's gain (the guards below).
            GunVoiceStats ss;
            std::vector<std::int16_t> s = render_gun_voice(sim, fit.count, name, kGunFitSamples,
                                                           kGunFitSamples + kTail, false, p, &ss);
            const Muffle muffle =
                own_engine_muffle(HearMode::Simulation, cockpit_of(plane), params);
            Svf cut;
            cut.set_cutoff(static_cast<std::int32_t>(std::lround(muffle.hz * 1000.0f)));
            for (std::int16_t& v : s) {
                v = saturate16(cut.low(v));
            }
            const SoundNumbers sn = sound_numbers(s);
            const double sim_firing = rms_db(s, kRate / 10, kGunFitSamples);
            numbers += numbers_line(name + "-sim", sn,
                                    "SIMULATION, the cockpit mix through a " + fixed(muffle.hz, 0) +
                                        " Hz low-pass") +
                       "  rms while firing " + fixed(sim_firing, 1) + " dBFS  " + bands_of(s) +
                       "  " + limiter_of(ss, s.size()) + "\n";
            saved(save_sound(folder, name + "-sim",
                             says + "  (SIMULATION: COCKPIT, " + fixed(muffle.hz, 0) + " HZ)", s,
                             sn));
            if (name == "gun-hurricane1-0" || name == "gun-typhoon1b-0" ||
                name == "gun-mosquito6-2" || name == "gun-ju87d-1") {
                sweep.push_back({name.substr(4), arcade, fit.count});
            }
            fits.push_back({name.substr(4), what, shots_a_minute / 60.0, an.peak_db, an.rms_db,
                            firing, -q24_db(a.stats.lowest_q24), sn.peak_db, sim_firing, a.percent,
                            a.stats.dropped, a.stats.rounds, a.stats.shots});
        }
    }

    // ---- Others' guns (build plan C): flown past you firing, as the game plays them ----
    double loudest_fly_by = kSilentDb;
    std::string loudest_fly_by_id;
    bool fly_counts_ok = true;
    // One fly-by: rendered, measured, pictured and saved.
    const auto fly_by = [&](const std::string& name, const std::string& title,
                            const std::string& what,
                            const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                            bool simulation, bool bursts) {
        const HearMode mode = simulation ? HearMode::Simulation : HearMode::Arcade;
        const Muffle outside = simulation ? cockpit_muffle(Cockpit::Closed, params) : Muffle{};
        // A bomber's gunners fire bursts, all at once, as the game's do (core/gunners.hpp), one of
        // them as it's closest; the trigger's guns fire all the way past.
        const GunnerParams gunner;
        const auto on = static_cast<int>(std::lround(gunner.burst_s * 60.0f));
        const int cycle = on + static_cast<int>(std::lround(gunner.pause_s * 60.0f));
        const int first = kFlyByTicks / 2 - on / 2; // the middle one's start
        const Outside o = render_fly_by(slots, count, name, mode, outside, params, [&](int tick) {
            return !bursts || ((tick - first) % cycle + cycle) % cycle < on;
        });
        const SoundNumbers n = sound_numbers(o.samples);
        const auto part = [&o](double from, double to) {
            return rms_db(o.samples, static_cast<std::size_t>(from * kRate),
                          static_cast<std::size_t>(to * kRate));
        };
        const Heard in = fly_by_heard(0.0f, params);
        const Heard by = fly_by_heard(kFlyBySeconds / 2.0f, params);
        const Heard out = fly_by_heard(kFlyBySeconds, params);
        numbers += numbers_line(name, n,
                                std::string(simulation ? "SIMULATION, through a closed canopy"
                                                       : "ARCADE, in open air") +
                                    ", flown past you " + fixed(kFlyByPassU, 0) +
                                    " u off, firing " + (bursts ? "bursts" : "all the way") +
                                    ", at its share of your guns' loudness (mono: its pan isn't "
                                    "in it): " +
                                    what) +
                   "  rounds " + std::to_string(o.stats.rounds) + ", shots " +
                   std::to_string(o.stats.shots) + ", dropped " + std::to_string(o.stats.dropped) +
                   "  rms coming (its first 0.6 s) " + fixed(part(0.0, 0.6), 1) +
                   " dBFS, closest (0.6 s) " + fixed(part(2.7, 3.3), 1) +
                   " dBFS, gone (its last 0.6 s) " + fixed(part(5.4, 6.0), 1) + " dBFS  Doppler x" +
                   fixed(in.pitch, 2) + " to x" + fixed(by.pitch, 2) + " to x" +
                   fixed(out.pitch, 2) + "  " + limiter_of(o.stats, o.samples.size()) + "\n";
        saved(save_sound(folder, name, title, o.samples, n));
        fly_counts_ok = fly_counts_ok && o.stats.rounds == o.stats.shots;
        if (n.peak_db > loudest_fly_by) {
            loudest_fly_by = n.peak_db;
            loudest_fly_by_id = name;
        }
    };
    // Each gun alone, at its sheet rate.
    for (int ti = 0; ti < kGunTypes; ++ti) {
        const auto type = static_cast<GunType>(ti);
        const std::int32_t rpm = gun_sheet_rpm(type);
        const GunTables* t = tables_of(type, rpm);
        if (t == nullptr) {
            continue;
        }
        const std::string id = gun_type_id(type);
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{t, GunMix::Outside, rpm, 1}}};
        fly_by("gun-" + id + "-flyby",
               upper(good[static_cast<std::size_t>(ti)]->name) + "  (ONE GUN FLOWN PAST)",
               "one gun, " + std::to_string(rpm) + " a minute", one, 1, false, false);
    }
    // The five fits, in each mode; and each bomber's gunners.
    const auto with_tables = [&](const GunFit& fit, bool gunners) {
        std::array<GunSlotPlay, kMaxGunSlots> slots = outside_slots(fit);
        for (int s = 0; s < fit.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const GunFitSlot& g = fit.slot[i];
            slots[i].tables = g.gunner == gunners && g.rpm > 0 ? tables_of(g.type, g.rpm) : nullptr;
        }
        return slots;
    };
    for (int pi = 0; pi < kPlaneTypes; ++pi) {
        const auto plane = static_cast<PlaneId>(pi);
        const PlaneType& pt = plane_type(plane);
        const std::string pid(pt.id);
        const bool bomber = pt.role == Role::Bomber;
        const bool flies =
            std::find(kFlyByFits.begin(), kFlyByFits.end(), pid + "-0") != kFlyByFits.end();
        if (!bomber && !flies) {
            continue;
        }
        const GunFit fit = gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, 0)));
        const std::string what = guns_of(fit, specs, bomber);
        if (what.empty()) {
            continue; // no gunners
        }
        const std::string says = upper(std::string(pt.name));
        const std::array<GunSlotPlay, kMaxGunSlots> slots = with_tables(fit, bomber);
        if (bomber) {
            fly_by("gun-" + pid + "-gunners-flyby", says + ", GUNNERS  (FLOWN PAST)", what, slots,
                   fit.count, false, true);
            continue;
        }
        fly_by("gun-" + pid + "-0-flyby", says + ", GUNS 0  (FLOWN PAST, ARCADE)", what, slots,
               fit.count, false, false);
        fly_by("gun-" + pid + "-0-flyby-sim", says + ", GUNS 0  (FLOWN PAST, CLOSED CANOPY)", what,
               slots, fit.count, true, false);
    }

    // ---- How loud others' guns are (build plan C): eight Brownings of another plane, still, by
    // distance, against your own eight and your engine ----
    const GunFit eight = gun_fit_of(plane_type(PlaneId::Hurricane1));
    const std::array<GunSlotPlay, kMaxGunSlots> theirs = with_tables(eight, false);
    const auto always = [](int) { return true; };
    const auto steady = [&](const std::array<GunSlotPlay, kMaxGunSlots>& slots,
                            const GunSoundParams& gun, const VoiceParams& v) {
        const Outside o = render_outside(
            slots, eight.count, "gun-hurricane1-0", gun, 180, 0, [&v](int) { return v; }, always);
        return rms_db(o.samples, kRate / 10, kGunFitSamples);
    };
    numbers += "\nothers' guns' loudness (sound.other_guns " + fixed(params.other_guns, 2) +
               "): eight Brownings of another plane (hurricane1-0), still, as played, RMS while "
               "firing; against your own eight from the same cockpit, and your engine at full "
               "throttle (" +
               fixed(kBedDb, 1) + " dBFS in ARCADE, " + fixed(kSimEngineDb, 1) +
               " in SIMULATION)\n";
    numbers += "  " + pad_to("heard in", 34) + pad_to("your own", 13);
    for (const int u : kFarSteps) {
        numbers += pad_to(std::to_string(u) + " u: level, own, engine", 36);
    }
    numbers += "\n";
    struct Place {
        const char* name;
        HearMode mode;
        Cockpit cockpit;
    };
    for (const Place& at :
         {Place{"ARCADE", HearMode::Arcade, Cockpit::Closed},
          Place{"SIMULATION, closed canopy", HearMode::Simulation, Cockpit::Closed},
          Place{"SIMULATION, open cockpit", HearMode::Simulation, Cockpit::Open}}) {
        std::array<GunSlotPlay, kMaxGunSlots> mine = own_slots(eight, at.mode, params);
        for (std::size_t s = 0; s < mine.size(); ++s) {
            mine[s].tables = theirs[s].tables;
        }
        const double own = steady(mine, p, own_guns_heard(at.mode, at.cockpit, params));
        const double engine = at.mode == HearMode::Simulation ? kSimEngineDb : kBedDb;
        numbers += "  " + pad_to(at.name, 34) + pad_to(fixed(own, 1) + " dBFS", 13);
        for (const int u : kFarSteps) {
            const double level = steady(
                theirs, outside_gun_params(params),
                outside_guns_heard(static_cast<float>(u), at.mode, true,
                                   outside_muffle(at.mode, true, at.cockpit, params), params));
            numbers += pad_to(fixed(level, 1) + " dBFS, " + signed_db(level - own) + ", " +
                                  signed_db(level - engine),
                              36);
        }
        numbers += "\n";
    }

    // ---- What others' gun voices cost (design/sound_guns.md, Cost) ----
    const auto outside_voice = [&](const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                                   float distance_u, float pitch) {
        CostVoice c{slots, count, {}, outside_gun_params(params)};
        c.heard = outside_guns_heard(distance_u, HearMode::Simulation, true,
                                     cockpit_muffle(Cockpit::Closed, params), params);
        c.heard.pitch = pitch;
        return c;
    };
    // The busiest fit: the Ju 87D's MG 17s and WB 81 pods, 340 shots a second.
    const GunFit busy = gun_fit_of(fitted_type(PlaneId::Ju87D, outfit_with(FitPart::Guns, 1)));
    const std::array<GunSlotPlay, kMaxGunSlots> busy_theirs = with_tables(busy, false);
    std::array<GunSlotPlay, kMaxGunSlots> busy_mine = own_slots(busy, HearMode::Simulation, params);
    for (std::size_t s = 0; s < busy_mine.size(); ++s) {
        busy_mine[s].tables = busy_theirs[s].tables;
    }
    // (its gunner's slot fires nothing here: the trigger's guns alone)
    const auto fight = [&](int others) {
        std::vector<CostVoice> v{{busy_mine, busy.count,
                                  own_guns_heard(HearMode::Simulation, Cockpit::Closed, params),
                                  p}};
        for (int k = 0; k < others; ++k) {
            const auto n = static_cast<float>(k);
            v.push_back(
                outside_voice(busy_theirs, busy.count, 100.0f + 60.0f * n, 0.8f + 0.05f * n));
        }
        return v;
    };
    const double idle = mixer_percent({});
    const double near_eight =
        mixer_percent({outside_voice(theirs, eight.count, 100.0f, 1.1f)}) - idle;
    const double far_eight =
        mixer_percent({outside_voice(theirs, eight.count, 2000.0f, 1.1f)}) - idle;
    const double near_busy =
        mixer_percent({outside_voice(busy_theirs, busy.count, 100.0f, 1.1f)}) - idle;
    const double far_busy =
        mixer_percent({outside_voice(busy_theirs, busy.count, 2000.0f, 1.1f)}) - idle;
    const double nine = mixer_percent(fight(8)) - idle;
    const double seventeen = mixer_percent(fight(kMaxOtherGuns)) - idle;
    numbers += "\nothers' gun voices' cost (timed, this machine; through the mixer, at a Doppler "
               "ratio and behind a canopy, less the mixer's own " +
               fixed(idle, 3) + "%)\n";
    numbers += "  eight Brownings, a barrel each " + fixed(near_eight, 3) + "%, merged " +
               fixed(far_eight, 3) + "%; the busiest fit (ju87d-1) " + fixed(near_busy, 3) +
               "%, merged " + fixed(far_busy, 3) + "%\n";
    numbers += "  a 16-plane fight's guns, every voice at the busiest fit: yours and 8 others " +
               fixed(nine, 2) + "%; yours and 16 others (sound.gun_voices at its most) " +
               fixed(seventeen, 2) + "%\n";

    // ---- The limiter's drive (sound.gun_drive_db, decided 35): how loud the voice is by it ----
    numbers += "\nthe limiter's drive (sound.gun_drive_db; the default " +
               fixed(p.drive_cdb / 100.0, 1) + " dB, ceiling " + fixed(p.ceiling_cdb / 100.0, 1) +
               " dBFS): the voice's own level, before own_guns turns it down: each fit's RMS while "
               "firing over your engine's bed (" +
               fixed(kBedDb, 1) + " dBFS), and the limiter's most\n";
    numbers += "  " + pad_to("drive", 8);
    for (const SweepFit& f : sweep) {
        numbers += pad_to(f.id, 22);
    }
    numbers += "\n";
    for (const int drive_db : {0, 3, 6, 9, 12, 15}) {
        GunSoundParams d = p;
        d.drive_cdb = drive_db * 100;
        numbers += "  " + pad_to(std::to_string(drive_db) + " dB", 8);
        for (const SweepFit& f : sweep) {
            GunVoiceStats st;
            const std::vector<std::int16_t> s =
                render_gun_voice(f.slots, f.count, "gun-" + f.id, kGunFitSamples,
                                 kGunFitSamples + kTail, false, d, &st);
            numbers += pad_to("+" + fixed(rms_db(s, kRate / 10, kGunFitSamples) - kBedDb, 1) +
                                  " dB (" + fixed(-q24_db(st.lowest_q24), 1) + ")",
                              22);
        }
        numbers += "\n";
    }

    // ---- The measures (design/sound_guns.md, Validation) ----
    numbers +=
        "\ngun measures (thump-led, the default: decided 37; #408 build plan B; the voice's own "
        "level, as the WAVs" +
        std::string(mechanism ? "" : "; the mechanism off in every mix: decided 45") + ")\n";
    numbers += "  " + pad_to("gun", 14) + pad_to("energy", 11) +
               (mechanism ? pad_to("action", 18) : std::string()) + pad_to("report", 9) +
               (mechanism ? pad_to("ring", 9) : std::string()) + pad_to("knock", 9) +
               pad_to("game rate", 20) + pad_to("pulse", 20) + pad_to("peak", 12) +
               pad_to("rms", 12) + pad_to("200-800 Hz", 12) + pad_to("report centre", 15) +
               "voice\n";
    double worst_pulse = 0.0;
    std::string worst_pulse_id;
    for (const GunRow& g : guns) {
        const double rate = g.rpm / 60.0;
        const double off = g.pulse / rate - 1.0;
        if (worst_pulse_id.empty() || std::abs(off) >= std::abs(worst_pulse)) {
            worst_pulse = off;
            worst_pulse_id = g.id;
        }
        numbers += "  " + pad_to(g.id, 14) + pad_to(fixed(g.energy_kj, 1) + " kJ", 11) +
                   (mechanism ? pad_to(g.action, 18) : std::string()) +
                   pad_to(fixed(g.report_hz, 0), 9) +
                   (mechanism ? pad_to(fixed(g.ring_hz, 0), 9) : std::string()) +
                   pad_to(fixed(g.knock_hz, 0), 9) +
                   pad_to(std::to_string(g.rpm) + " (" + fixed(rate, 2) + "/s)", 20) +
                   pad_to(fixed(g.pulse, 2) + "/s (" + fixed(100.0 * off, 2) + "%)", 20) +
                   pad_to(fixed(g.peak, 1) + " dBFS", 12) + pad_to(fixed(g.rms, 1) + " dBFS", 12) +
                   pad_to(fixed(g.body, 1) + " dB", 12) + pad_to(fixed(g.centre, 0) + " Hz", 15) +
                   fixed(g.cost, 4) + "% of a core\n";
    }
    numbers += "  " + pad_to("fit", 22) + pad_to("shots/s", 9) + pad_to("peak", 12) +
               pad_to("rms", 12) + pad_to("firing rms", 12) + pad_to("limiter", 10) +
               pad_to("sim peak", 12) + pad_to("sim firing", 12) + pad_to("voice", 18) + "guns\n";
    const FitRow* loudest = nullptr;
    const FitRow* busiest = nullptr;
    const FitRow* costliest = nullptr;
    const FitRow* hurricane = nullptr;
    bool counts_ok = true;
    for (const FitRow& f : fits) {
        numbers += "  " + pad_to(f.id, 22) + pad_to(fixed(f.shots_a_second, 1), 9) +
                   pad_to(fixed(f.peak, 1) + " dBFS", 12) + pad_to(fixed(f.rms, 1) + " dBFS", 12) +
                   pad_to(fixed(f.firing_rms, 1) + " dBFS", 12) +
                   pad_to(fixed(f.limit_db, 1) + " dB", 10) +
                   pad_to(fixed(f.sim_peak, 1) + " dBFS", 12) +
                   pad_to(fixed(f.sim_firing_rms, 1) + " dBFS", 12) +
                   pad_to(fixed(f.cost, 4) + "%", 18) + f.guns + "\n";
        loudest = loudest == nullptr || f.peak > loudest->peak ? &f : loudest;
        busiest = busiest == nullptr || f.shots_a_second > busiest->shots_a_second ? &f : busiest;
        costliest = costliest == nullptr || f.cost > costliest->cost ? &f : costliest;
        if (f.id == "hurricane1-0") {
            hurricane = &f;
        }
        counts_ok = counts_ok && f.rounds == f.shots;
    }

    // ---- The guards ----
    const bool pulse_ok = !guns.empty() && std::abs(worst_pulse) < kMaxPulseError;
    std::vector<GunRow> by_energy = guns;
    std::sort(by_energy.begin(), by_energy.end(),
              [](const GunRow& a, const GunRow& b) { return a.energy_kj < b.energy_kj; });
    bool order_ok = !by_energy.empty();
    std::string order;
    std::string out_of_order;
    for (std::size_t i = 0; i < by_energy.size(); ++i) {
        order += (i > 0 ? " > " : "") + by_energy[i].id + " " + fixed(by_energy[i].centre, 0);
        // Against every lighter gun whose energy is clearly less: its centre must be higher.
        for (std::size_t j = 0; j < i; ++j) {
            if (by_energy[i].energy_kj > by_energy[j].energy_kj * (1.0 + kOrderTie) &&
                !(by_energy[i].centre < by_energy[j].centre)) {
                order_ok = false;
                out_of_order += (out_of_order.empty() ? "" : ", ") + by_energy[i].id + " over " +
                                by_energy[j].id;
            }
        }
    }
    const bool peak_ok = loudest != nullptr && loudest->peak < kMaxFitPeakDb;
    const bool cost_ok = costliest != nullptr && costliest->cost < kMaxCostPercent;
    // Eight Brownings as played: the voice's level at the mode's gain (the -sim render has been
    // through the canopy already), against your engine in that mode.
    const auto gain_db = [&params](HearMode mode) {
        const double gain = own_guns_heard(mode, cockpit_of(PlaneId::Hurricane1), params).gain;
        return 20.0 * std::log10(std::max(gain, 1e-6));
    };
    const double arcade_gain = gain_db(HearMode::Arcade);
    const double sim_gain = gain_db(HearMode::Simulation);
    const double over_bed =
        hurricane != nullptr ? hurricane->firing_rms + arcade_gain - kBedDb : 0.0;
    const double over_sim =
        hurricane != nullptr ? hurricane->sim_firing_rms + sim_gain - kSimEngineDb : 0.0;
    const bool bed_ok = hurricane != nullptr && over_bed >= kOverBedLow && over_bed <= kOverBedHigh;
    const bool sim_ok = hurricane != nullptr && std::abs(over_sim) <= kSimLevelWithin;
    numbers += "guns' guards (#408 build plans B and C, thump-led)\n";
    numbers += std::string("  each gun's pulse within 2% of its game rate: ") +
               (pulse_ok ? "pass" : "FAIL") + " (furthest " + worst_pulse_id + ", " +
               fixed(100.0 * worst_pulse, 2) + "%)\n";
    numbers += std::string("  the report centres in the energies' order (energies within ") +
               fixed(100.0 * kOrderTie, 0) +
               "% may fall either way): " + (order_ok ? "pass" : "FAIL (" + out_of_order + ")") +
               " (" + order + " Hz)\n";
    numbers += std::string("  the loudest ARCADE fit under -1 dBFS: ") +
               (peak_ok ? "pass" : "FAIL") +
               (loudest != nullptr ? " (" + loudest->id + ", " + fixed(loudest->peak, 1) + " dBFS)"
                                   : std::string()) +
               "\n";
    numbers += "  eight Brownings as played in ARCADE (the voice at own_guns, " +
               signed_db(arcade_gain) + ") " + fixed(kOverBedLow, 0) + "-" +
               fixed(kOverBedHigh, 0) + " dB over your engine's bed (" + fixed(kBedDb, 1) +
               " dBFS RMS) while firing: " + (bed_ok ? "pass" : "FAIL") + " (hurricane1-0, " +
               signed_db(over_bed) +
               (hurricane != nullptr ? ", limiter " + fixed(hurricane->limit_db, 1) + " dB at most"
                                     : std::string()) +
               ")\n";
    numbers += "  eight Brownings as played in SIMULATION (the voice at sim_own_guns, " +
               signed_db(sim_gain) + ") within " + fixed(kSimLevelWithin, 0) +
               " dB of your engine there (" + fixed(kSimEngineDb, 1) +
               " dBFS RMS) while firing: " + (sim_ok ? "pass" : "FAIL") + " (hurricane1-0, " +
               signed_db(over_sim) + ")\n";
    numbers += std::string("  the costliest fit's voice under 0.4% of a core (timed, this "
                           "machine): ") +
               (cost_ok ? "pass" : "OVER") +
               (costliest != nullptr
                    ? " (" + costliest->id + ", " + fixed(costliest->cost, 4) + "%; the busiest, " +
                          busiest->id + " at " + fixed(busiest->shots_a_second, 0) + " a second, " +
                          fixed(busiest->cost, 4) + "%)"
                    : std::string()) +
               "\n";
    numbers += std::string("  (not a guard) every fit fired exactly its rounds: ") +
               (counts_ok ? "yes" : "NO") + "\n";
    // Others' guns' (build plan C).
    const bool fly_ok = loudest_fly_by < kMaxFitPeakDb;
    const bool fight_ok = nine < kMaxFightPercent;
    numbers += std::string("  the loudest fly-by under -1 dBFS: ") + (fly_ok ? "pass" : "FAIL") +
               " (" + loudest_fly_by_id + ", " + fixed(loudest_fly_by, 1) + " dBFS)\n";
    numbers += std::string("  every fly-by fired exactly its rounds: ") +
               (fly_counts_ok ? "pass" : "FAIL") + "\n";
    numbers += std::string("  your guns and 8 others', each at the busiest fit, under ") +
               fixed(kMaxFightPercent, 0) +
               "% of a core (timed, this machine): " + (fight_ok ? "pass" : "OVER") + " (" +
               fixed(nine, 2) + "%)\n";
    if (!(pulse_ok && order_ok && peak_ok && bed_ok && sim_ok && fly_ok && fly_counts_ok)) {
        result = 1;
    }
    SDL_Log("gun sheet: %zu guns, %zu fits; pulse %s, order %s, peak %s, as played against your "
            "engine: ARCADE %s (%+.1f dB), SIMULATION %s (%+.1f dB); cost %s; fly-bys %s, nine "
            "voices %.2f%%",
            guns.size(), fits.size(), pulse_ok ? "pass" : "FAIL", order_ok ? "pass" : "FAIL",
            peak_ok ? "pass" : "FAIL", bed_ok ? "pass" : "FAIL", over_bed, sim_ok ? "pass" : "FAIL",
            over_sim, cost_ok ? "pass" : "OVER", fly_ok && fly_counts_ok ? "pass" : "FAIL", nine);
    return result;
}

} // namespace wof::game
