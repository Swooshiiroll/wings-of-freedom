#include "core/gun_spec.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace wof {
namespace {

constexpr std::int64_t kMicro = 1'000'000;
constexpr std::int64_t kMaxWhole = 1'000'000;

// A decimal (an optional minus, digits, an optional point and up to six places) in millionths,
// with integer maths only: "-1.5" is -1,500,000. As core/engine_spec.cpp reads its numbers.
std::optional<std::int64_t> parse_micros(std::string_view s) {
    bool negative = false;
    std::size_t i = 0;
    if (i < s.size() && s[i] == '-') {
        negative = true;
        ++i;
    }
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
        frac += round_up ? 1 : 0;
    }
    if (!digits || i != s.size()) {
        return std::nullopt;
    }
    const std::int64_t v = whole * kMicro + frac;
    return negative ? -v : v;
}

// A whole number from lo to hi.
std::optional<int> parse_whole(std::string_view s, int lo, int hi) {
    if (s.empty() || s.size() > 6) {
        return std::nullopt;
    }
    int v = 0;
    for (const char c : s) {
        if (c < '0' || c > '9') {
            return std::nullopt;
        }
        v = v * 10 + (c - '0');
    }
    if (v < lo || v > hi) {
        return std::nullopt;
    }
    return v;
}

// A decimal from lo to hi (both in millionths), rounded half up (away from 0) into `unit`
// (millionths of it: 1,000 for thousandths, 10,000 for hundredths): the value in that unit.
std::optional<std::int32_t> read_in(std::string_view s, std::int64_t lo, std::int64_t hi,
                                    std::int64_t unit) {
    const auto v = parse_micros(s);
    if (!v || *v < lo || *v > hi) {
        return std::nullopt;
    }
    const std::int64_t half = unit / 2;
    return static_cast<std::int32_t>(*v >= 0 ? (*v + half) / unit : -((-*v + half) / unit));
}

// A decimal from lo to hi (millionths) in Q16, either sign.
std::optional<std::int32_t> read_q16(std::string_view s, std::int64_t lo, std::int64_t hi) {
    const auto v = parse_micros(s);
    if (!v || *v < lo || *v > hi) {
        return std::nullopt;
    }
    return *v >= 0 ? q16_of_micros(*v) : -q16_of_micros(-*v);
}

std::string quoted(std::string_view w) {
    return "\"" + std::string(w) + "\"";
}

constexpr std::array<const char*, kGunActions> kActionWords{
    "closed-bolt",      "open-bolt", "blowback", "gas",
    "delayed-blowback", "recoil",    "loader",   "rotary"};

constexpr std::array<Calibre, kCalibres> kCalibreOrder{
    Calibre::Rifle,     Calibre::Heavy,    Calibre::Cannon20, Calibre::Cannon23, Calibre::Cannon30,
    Calibre::Cannon30L, Calibre::Cannon37, Calibre::Cannon40, Calibre::Cannon57};

// Which keys a file has given (so each comes once, and `like` knows what it replaces).
enum Key : std::uint8_t {
    kGun,
    kName,
    kCalibre,
    kEnergy,
    kReport,
    kBlast,
    kAction,
    kEvent,
    kWeight,
    kImpulse,
    kRing,
    kVariants,
    kJitter,
    kSpin,
    kLaser,
    kKeys
};

struct Reader {
    GunSoundSpec spec;
    std::vector<RecipeError> errors;
    std::array<int, kKeys> seen{};       // the line each key was given on (0: not in this file)
    std::array<bool, kKeys> inherited{}; // given by the `like` file

    void fail(int line, std::string message) { errors.push_back({line, std::move(message)}); }
};

void read_text(Reader& r, std::string_view text, const GunSpecSource& source, int depth);

void apply_like(Reader& r, int line, std::string_view id, const GunSpecSource& source, int depth) {
    if (depth >= kMaxGunLikeDepth) {
        r.fail(line, "like goes more than " + std::to_string(kMaxGunLikeDepth) +
                         " files deep (does it come back round to itself?)");
        return;
    }
    const std::optional<std::string> text = source ? source(id) : std::nullopt;
    if (!text) {
        r.fail(line, "like " + std::string(id) + ": no such gun file");
        return;
    }
    Reader base;
    read_text(base, *text, source, depth + 1);
    if (!base.errors.empty()) {
        r.fail(line, "like " + std::string(id) + ": its file has mistakes (line " +
                         std::to_string(base.errors.front().line) + ": " +
                         base.errors.front().message + ")");
        return;
    }
    r.spec = base.spec;
    for (std::size_t k = 0; k < kKeys; ++k) {
        r.inherited[k] = base.seen[k] != 0 || base.inherited[k];
    }
}

// One line of the file (its words, comment gone): into r. `setting` counts the settings before it.
void read_line(Reader& r, int line, const std::vector<std::string_view>& t,
               const GunSpecSource& source, int depth, int setting) {
    GunSoundSpec& s = r.spec;
    const std::string_view key = t[0];
    const std::size_t n = t.size();
    // Each key once a file (event: any number), and each mistake said once.
    const auto once = [&](Key k) {
        if (r.seen[k] != 0 && k != kEvent) {
            r.fail(line, std::string(key) + " is given twice (line " + std::to_string(r.seen[k]) +
                             " too)");
            return false;
        }
        r.seen[k] = line;
        return true;
    };
    if (setting == 0) {
        // The format line first, always.
        if (key != "gun" || n != 2 || t[1] != "1") {
            r.fail(line, "a gun file starts with its format: gun 1");
        }
        r.seen[kGun] = line;
        return;
    }
    if (key == "gun") {
        r.fail(line, "gun 1 is the first setting, once");
        return;
    }
    if (key == "like") {
        const auto id_word = [](std::string_view v) {
            return !v.empty() && std::all_of(v.begin(), v.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
            });
        };
        if (setting != 1) {
            r.fail(line, "like comes right after gun 1, before any other setting");
        } else if (n != 2) {
            r.fail(line, "like is written like: like browning-303");
        } else if (!id_word(t[1])) {
            r.fail(line, "like names a gun: lower-case letters, digits and - (like browning-303)");
        } else {
            apply_like(r, line, t[1], source, depth);
        }
        return;
    }
    if (key == "name") {
        if (!once(kName)) {
            return;
        }
        if (n < 2) {
            r.fail(line, "name is written like: name BROWNING .303 MK II");
            return;
        }
        std::string name;
        for (std::size_t i = 1; i < n; ++i) {
            name += (i > 1 ? " " : "") + std::string(t[i]);
        }
        const bool fits = std::all_of(name.begin(), name.end(), [](char c) {
            return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                   c == ' ' || c == '-' || c == '.' || c == ',' || c == '/' || c == '(' || c == ')';
        });
        if (!fits || name.size() > kMaxGunName) {
            r.fail(line, "a name is 1-24 letters, digits, spaces, - . , / ( )");
            return;
        }
        s.name = name;
    } else if (key == "calibre") {
        if (!once(kCalibre)) {
            return;
        }
        bool found = false;
        for (const Calibre c : kCalibreOrder) {
            if (n == 2 && t[1] == calibre_word(c)) {
                s.calibre = c;
                found = true;
            }
        }
        if (!found) {
            r.fail(line, "calibre is one of rifle, heavy, cannon20, cannon23, cannon30, cannon30l, "
                         "cannon37, cannon40 or cannon57");
        }
    } else if (key == "energy") {
        if (!once(kEnergy)) {
            return;
        }
        const auto j = n == 2 ? read_in(t[1], 500'000, 2000 * kMicro, 1000) : std::nullopt;
        if (!j) {
            r.fail(line, "energy is the muzzle energy, kJ (0.5-2000): energy 3.0");
            return;
        }
        s.energy_j = *j;
    } else if (key == "report") {
        if (!once(kReport)) {
            return;
        }
        const auto hz = n == 2 ? read_in(t[1], 100 * kMicro, 8000 * kMicro, 1000) : std::nullopt;
        if (!hz) {
            r.fail(line, "report is the report's centre, Hz (100-8000): report 1600");
            return;
        }
        s.report_mhz = *hz;
    } else if (key == "blast") {
        if (!once(kBlast)) {
            return;
        }
        const auto db = n == 2 ? read_in(t[1], -12 * kMicro, 12 * kMicro, 10'000) : std::nullopt;
        if (!db) {
            r.fail(line, "blast is dB on the report, -12 to 12: blast 0");
            return;
        }
        s.blast_cdb = *db;
    } else if (key == "action") {
        if (!once(kAction)) {
            return;
        }
        bool found = false;
        for (std::size_t a = 0; a < kActionWords.size(); ++a) {
            if (n == 2 && t[1] == kActionWords[a]) {
                s.action = static_cast<GunAction>(a);
                found = true;
            }
        }
        if (!found) {
            r.fail(line, "action is one of closed-bolt, open-bolt, blowback, gas, "
                         "delayed-blowback, recoil, loader or rotary");
            return;
        }
        // A new action plays its own events, not its like's, unless this file gives some.
        if (r.seen[kEvent] == 0) {
            s.custom_events = false;
            s.event_count = 0;
            s.events = {};
        }
    } else if (key == "event") {
        // The first in this file replaces the inherited ones (or the action's).
        if (r.seen[kEvent] == 0) {
            s.event_count = 0;
            s.events = {};
        }
        r.seen[kEvent] = line;
        s.custom_events = true;
        const auto phase = n == 5 ? read_q16(t[1], -kMicro / 2, kMicro) : std::nullopt;
        const auto hz = n == 5 ? read_in(t[2], 100 * kMicro, 12000 * kMicro, 1000) : std::nullopt;
        const auto db = n == 5 ? read_in(t[3], -40 * kMicro, 12 * kMicro, 10'000) : std::nullopt;
        const auto us = n == 5 ? read_in(t[4], 200'000, 20 * kMicro, 1000) : std::nullopt;
        if (!phase || !hz || !db || !us) {
            r.fail(line, "event is written like: event -0.06 3200 -2 2 (its phase, a share of the "
                         "cycle -0.5 to 1; Hz 100-12000; dB -40 to 12; ms 0.2-20)");
            return;
        }
        if (s.event_count >= kMaxGunEvents) {
            r.fail(line, "at most " + std::to_string(kMaxGunEvents) + " events");
            return;
        }
        s.events[static_cast<std::size_t>(s.event_count++)] = {*phase, *hz, *db, *us};
    } else if (key == "weight") {
        if (!once(kWeight)) {
            return;
        }
        const auto g = n == 2 ? read_in(t[1], kMicro, 2000 * kMicro, 1000) : std::nullopt;
        if (!g) {
            r.fail(line, "weight is the gun's, kg (1-2000): weight 10");
            return;
        }
        s.weight_g = *g;
    } else if (key == "impulse") {
        if (!once(kImpulse)) {
            return;
        }
        const auto mns = n == 2 ? read_in(t[1], kMicro, 10000 * kMicro, 1000) : std::nullopt;
        if (!mns) {
            r.fail(line, "impulse is the recoil's a shot, N s (1-10000): impulse 10");
            return;
        }
        s.impulse_mns = *mns;
    } else if (key == "ring") {
        if (!once(kRing)) {
            return;
        }
        const auto hz = n == 3 ? read_in(t[1], 200 * kMicro, 8000 * kMicro, 1000) : std::nullopt;
        const auto ms = n == 3 ? parse_whole(t[2], 2, 200) : std::nullopt;
        if (!hz || !ms) {
            r.fail(line, "ring is written like: ring 2400 25 (Hz 200-8000; ms 2-200, whole)");
            return;
        }
        s.ring_mhz = *hz;
        s.ring_ms = *ms;
    } else if (key == "variants") {
        if (!once(kVariants)) {
            return;
        }
        const auto v = n == 2 ? parse_whole(t[1], 1, kMaxGunVariants) : std::nullopt;
        if (!v) {
            r.fail(line, "variants is 1-8: variants 4");
            return;
        }
        s.variants = *v;
    } else if (key == "jitter") {
        if (!once(kJitter)) {
            return;
        }
        const auto j = n == 2 ? read_q16(t[1], 0, kMicro / 10) : std::nullopt;
        if (!j) {
            r.fail(line, "jitter is a share of the cycle, 0 to 0.1: jitter 0.01");
            return;
        }
        s.jitter = *j;
    } else if (key == "spin") {
        if (!once(kSpin)) {
            return;
        }
        const auto ms = n == 2 ? read_in(t[1], 0, 5 * kMicro, 1000) : std::nullopt;
        if (!ms) {
            r.fail(line, "spin is a rotary gun's spin-up, s (0-5): spin 0.4");
            return;
        }
        s.spin_ms = *ms;
    } else if (key == "laser") {
        if (!once(kLaser)) {
            return;
        }
        const auto from = n == 4 ? read_in(t[1], 200 * kMicro, 8000 * kMicro, 1000) : std::nullopt;
        const auto to = n == 4 ? read_in(t[2], 100 * kMicro, 8000 * kMicro, 1000) : std::nullopt;
        const auto over = n == 4 ? read_in(t[3], 20'000, 500'000, 1000) : std::nullopt;
        if (!from || !to || !over) {
            r.fail(line, "laser is written like: laser 2400 500 0.11 (Hz 200-8000, Hz 100-8000, s "
                         "0.02-0.5)");
            return;
        }
        s.laser = true;
        s.laser_from_mhz = *from;
        s.laser_to_mhz = *to;
        s.laser_over_ms = *over;
    } else {
        r.fail(line, "unknown setting " + quoted(key));
    }
}

void read_text(Reader& r, std::string_view text, const GunSpecSource& source, int depth) {
    int line = 0;
    std::size_t pos = 0;
    int settings = 0;
    int last_line = 1;
    while (pos <= text.size()) {
        const std::size_t end = std::min(text.find('\n', pos), text.size());
        std::string_view l = text.substr(pos, end - pos);
        pos = end + 1;
        ++line;
        if (const std::size_t hash = l.find('#'); hash != std::string_view::npos) {
            l = l.substr(0, hash);
        }
        std::vector<std::string_view> words;
        std::size_t i = 0;
        while (i < l.size()) {
            while (i < l.size() && (l[i] == ' ' || l[i] == '\t' || l[i] == '\r')) {
                ++i;
            }
            const std::size_t start = i;
            while (i < l.size() && l[i] != ' ' && l[i] != '\t' && l[i] != '\r') {
                ++i;
            }
            if (i > start) {
                words.push_back(l.substr(start, i - start));
            }
        }
        if (!words.empty()) {
            read_line(r, line, words, source, depth, settings);
            ++settings;
            last_line = line;
        }
        if (end == text.size()) {
            break;
        }
    }
    if (settings == 0) {
        r.fail(1, "a gun file starts with its format: gun 1");
        return;
    }
    // Everything a gun needs, its own or its `like`'s. A laser has no action, weight or recoil: its
    // `laser` line is its sound, and its calibre and energy its damage and level.
    const auto has = [&r](Key k) { return r.seen[k] != 0 || r.inherited[k]; };
    const std::array<std::pair<Key, const char*>, 6> needed{
        {{kName, "a name (name BROWNING .303 MK II)"},
         {kCalibre, "its calibre (calibre rifle)"},
         {kEnergy, "its muzzle energy (energy 3.0)"},
         {kAction, "its action (action open-bolt)"},
         {kWeight, "its weight (weight 10)"},
         {kImpulse, "its recoil's impulse (impulse 10)"}}};
    for (const auto& [k, what] : needed) {
        if (r.spec.laser && (k == kAction || k == kWeight || k == kImpulse)) {
            continue;
        }
        if (!has(k)) {
            r.fail(last_line, std::string("a gun needs ") + what);
        }
    }
}

} // namespace

const char* action_word(GunAction a) noexcept {
    const auto i = static_cast<std::size_t>(a);
    return i < kActionWords.size() ? kActionWords[i] : "closed-bolt";
}

const char* calibre_word(Calibre c) noexcept {
    switch (c) {
    case Calibre::Rifle:
        return "rifle";
    case Calibre::Heavy:
        return "heavy";
    case Calibre::Cannon20:
        return "cannon20";
    case Calibre::Cannon23:
        return "cannon23";
    case Calibre::Cannon30:
        return "cannon30";
    case Calibre::Cannon30L:
        return "cannon30l";
    case Calibre::Cannon37:
        return "cannon37";
    case Calibre::Cannon40:
        return "cannon40";
    case Calibre::Cannon57:
        return "cannon57";
    }
    return "rifle";
}

int gun_table_ms(Calibre calibre, GunAction action) noexcept {
    if (action == GunAction::Rotary) {
        return 60; // the M61A2's shots fuse into a tone: short tables
    }
    switch (calibre) {
    case Calibre::Rifle:
        return 60;
    case Calibre::Heavy:
        return 80;
    case Calibre::Cannon20:
    case Calibre::Cannon23:
        return 150;
    case Calibre::Cannon30:
    case Calibre::Cannon30L:
        return 200;
    case Calibre::Cannon37:
    case Calibre::Cannon40:
        return 300;
    case Calibre::Cannon57:
        return 450;
    }
    return 60;
}

int gun_laser_table_ms(const GunSoundSpec& spec) noexcept {
    if (!spec.laser) {
        return 0;
    }
    // The chirp, and half as long again for the thrum to die, less the chirp itself: 1.5 x over
    // plus 20 ms.
    return spec.laser_over_ms * 3 / 2 + 20;
}

GunSpecParse parse_gun_spec(std::string_view text, const GunSpecSource& source) {
    Reader r;
    read_text(r, text, source, 0);
    std::stable_sort(r.errors.begin(), r.errors.end(),
                     [](const RecipeError& a, const RecipeError& b) { return a.line < b.line; });
    return {std::move(r.spec), std::move(r.errors)};
}

} // namespace wof
