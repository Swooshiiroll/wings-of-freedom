#include "core/engine_spec.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace wof {
namespace {

constexpr std::int64_t kMicro = 1'000'000;
constexpr std::int64_t kMaxWhole = 1'000'000;

// A decimal (an optional minus, digits, an optional point and up to six places) in millionths,
// with integer maths only: "-1.5" is -1,500,000.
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

// A decimal from lo to hi (both in millionths), rounded half up into `unit` (millionths of it:
// 1,000 for thousandths, 10,000 for hundredths): the value in that unit.
std::optional<std::int32_t> read_in(std::string_view s, std::int64_t lo, std::int64_t hi,
                                    std::int64_t unit) {
    const auto v = parse_micros(s);
    if (!v || *v < lo || *v > hi) {
        return std::nullopt;
    }
    const std::int64_t half = unit / 2;
    return static_cast<std::int32_t>(*v >= 0 ? (*v + half) / unit : -((-*v + half) / unit));
}

// A decimal from lo to hi (millionths) in Q16.
std::optional<std::int32_t> read_q16(std::string_view s, std::int64_t lo, std::int64_t hi) {
    const auto v = parse_micros(s);
    if (!v || *v < lo || *v > hi) {
        return std::nullopt;
    }
    return q16_of_micros(*v);
}

std::string quoted(std::string_view w) {
    return "\"" + std::string(w) + "\"";
}

// Which keys a file has given (so each comes once, and `like` knows what it replaces).
enum Key : std::uint8_t {
    kName,
    kLayout,
    kOrder,
    kAngles,
    kRpm,
    kSupercharger,
    kOutlets,
    kPulse,
    kStub,
    kFormant,
    kDirect,
    kFlow,
    kJitter,
    kTrim,
    kAfterfire,
    kClosed,
    kPipe,
    kFan,
    kTurbo,
    kHighcut,
    kShroud,
    kKeys
};

struct Reader {
    EngineSpec spec;
    std::vector<RecipeError> errors;
    std::array<int, kKeys> seen{}; // the line each key was given on (0: not in this file)
    std::vector<std::string_view> order_words; // read once the layout is known
    int order_line = 0;
    std::vector<std::string_view> angle_words;
    int angle_line = 0;
    std::vector<std::string_view> trim_words;
    int trim_line = 0;
    std::vector<std::string_view> group_words; // a radial's `outlets groups`, once it's known
    int group_line = 0;
    std::array<int, kMaxOutletGroups> pipe_line{}; // each group's `pipe` line in this file
    std::array<bool, kKeys> inherited{};           // given by the `like` file
    bool layout_bad = false; // this file's layout line has a mistake (said there)

    void fail(int line, std::string message) { errors.push_back({line, std::move(message)}); }
};

// An outlet group's name (left, right, under) as its index, or nullopt.
constexpr std::array<const char*, kMaxOutletGroups> kGroupNames{"left", "right", "under"};
std::optional<int> group_of(std::string_view w) {
    for (std::size_t g = 0; g < kGroupNames.size(); ++g) {
        if (w == kGroupNames[g]) {
            return static_cast<int>(g);
        }
    }
    return std::nullopt;
}

// One cylinder's name in the order (on `layout`), as its index, bank and place; nullopt if it isn't
// one.
struct Cylinder {
    int index;
    int bank;
    int place;
};
std::optional<Cylinder> cylinder_of(std::string_view w, const EngineSpec& s) {
    const int n = s.cylinders;
    if (s.layout == EngineLayout::Vee || s.layout == EngineLayout::InvertedVee) {
        const int half = n / 2;
        if (!w.empty() &&
            (w.back() == 'A' || w.back() == 'B' || w.back() == 'L' || w.back() == 'R')) {
            const auto place = parse_whole(w.substr(0, w.size() - 1), 1, half);
            if (!place) {
                return std::nullopt;
            }
            const int bank = w.back() == 'A' || w.back() == 'L' ? 0 : 1;
            return Cylinder{bank * half + *place - 1, bank, *place};
        }
        const auto k = parse_whole(w, 1, n);
        if (!k) {
            return std::nullopt;
        }
        return Cylinder{*k - 1, (*k - 1) / half, (*k - 1) % half + 1};
    }
    if (s.layout == EngineLayout::H) {
        const int half = n / 2;
        if (w.size() < 2 || (w[0] != 'T' && w[0] != 'B')) {
            return std::nullopt;
        }
        const auto place = parse_whole(w.substr(1), 1, half);
        if (!place) {
            return std::nullopt;
        }
        const int bank = w[0] == 'T' ? 0 : 1;
        return Cylinder{bank * half + *place - 1, bank, *place};
    }
    const auto k = parse_whole(w, 1, n);
    if (!k) {
        return std::nullopt;
    }
    return Cylinder{*k - 1, 0, *k};
}

const char* cylinder_help(EngineLayout l) {
    switch (l) {
    case EngineLayout::Vee:
    case EngineLayout::InvertedVee:
        return "on a vee a cylinder is a number and its bank (1A, 6B; 1L, 6R) or 1 to its "
               "cylinders";
    case EngineLayout::Radial:
        return "on a radial a cylinder is 1 to its cylinders";
    case EngineLayout::H:
        return "on an h an event is two cylinders, T or B and 1 to half its cylinders: T1/B6";
    }
    return "";
}

// The order's words, once the layout is known.
void read_order(Reader& r) {
    EngineSpec& s = r.spec;
    const int line = r.order_line;
    if (r.order_words.size() > static_cast<std::size_t>(kMaxEngineEvents)) {
        r.fail(line, "an order has at most " + std::to_string(kMaxEngineEvents) + " events");
        return;
    }
    std::array<bool, kMaxCylinders> used{};
    int fired = 0;
    s.events = 0;
    for (const std::string_view word : r.order_words) {
        std::array<std::int8_t, 2> cyl{-1, -1};
        const std::size_t slash = word.find('/');
        const bool pair = slash != std::string_view::npos;
        if (pair != (s.layout == EngineLayout::H)) {
            r.fail(line, quoted(word) + ": " + cylinder_help(s.layout));
            return;
        }
        const std::array<std::string_view, 2> names{pair ? word.substr(0, slash) : word,
                                                    pair ? word.substr(slash + 1)
                                                         : std::string_view{}};
        for (std::size_t k = 0; k < (pair ? 2u : 1u); ++k) {
            const auto c = cylinder_of(names[k], s);
            if (!c) {
                r.fail(line, quoted(names[k]) + ": " + cylinder_help(s.layout));
                return;
            }
            // An h's pair is one cylinder on each crankshaft: a T and a B.
            if (k == 1 && cyl[0] >= 0 && s.bank[static_cast<std::size_t>(cyl[0])] == c->bank) {
                r.fail(line, quoted(word) + ": an h's event is one T and one B cylinder: T1/B6");
                return;
            }
            if (used[static_cast<std::size_t>(c->index)]) {
                r.fail(line, quoted(names[k]) + " fires twice in the order");
                return;
            }
            used[static_cast<std::size_t>(c->index)] = true;
            cyl[k] = static_cast<std::int8_t>(c->index);
            s.bank[static_cast<std::size_t>(c->index)] = static_cast<std::int8_t>(c->bank);
            s.place[static_cast<std::size_t>(c->index)] = static_cast<std::int8_t>(c->place);
            ++fired;
        }
        s.event_cylinders[static_cast<std::size_t>(s.events)] = cyl;
        ++s.events;
    }
    if (fired != s.cylinders) {
        r.fail(line, "the order fires " + std::to_string(fired) + " cylinders; the layout has " +
                         std::to_string(s.cylinders));
        return;
    }
    // Even firing until `angles` says otherwise.
    s.even = true;
    for (int e = 0; e < s.events; ++e) {
        s.event_angle[static_cast<std::size_t>(e)] = 720'000 * e / s.events;
    }
}

void read_angles(Reader& r) {
    EngineSpec& s = r.spec;
    if (r.angle_words.size() != static_cast<std::size_t>(s.events)) {
        r.fail(r.angle_line,
               "angles needs one for each event of the order (" + std::to_string(s.events) + ")");
        return;
    }
    std::int32_t last = -1;
    for (std::size_t e = 0; e < r.angle_words.size(); ++e) {
        // Below 720 once rounded to the thousandth (719.9995 is 720: the next cycle's 0).
        const auto a = read_in(r.angle_words[e], 0, 720 * kMicro, 1000);
        if (!a || *a >= 720'000 || *a <= last) {
            r.fail(r.angle_line, quoted(r.angle_words[e]) +
                                     ": angles are degrees from 0 up to 720, each above the last");
            return;
        }
        s.event_angle[e] = *a;
        last = *a;
    }
    s.even = false;
}

void read_trims(Reader& r) {
    EngineSpec& s = r.spec;
    if (r.trim_words.size() != static_cast<std::size_t>(s.events)) {
        r.fail(r.trim_line,
               "trim needs one for each event of the order (" + std::to_string(s.events) + ")");
        return;
    }
    for (std::size_t e = 0; e < r.trim_words.size(); ++e) {
        const auto t = read_in(r.trim_words[e], -12 * kMicro, 12 * kMicro, 10'000);
        if (!t) {
            r.fail(r.trim_line, quoted(r.trim_words[e]) + ": a trim is dB, -12 to 12");
            return;
        }
        s.trim_cdb[e] = *t;
    }
}

// A radial's `outlets groups` words, once the layout is known: each group's name, then its
// cylinders.
void read_groups(Reader& r) {
    EngineSpec& s = r.spec;
    const int line = r.group_line;
    s.outlet_group = no_groups();
    std::array<int, kMaxOutletGroups> members{};
    std::array<bool, kMaxOutletGroups> named{};
    int current = -1;
    for (const std::string_view word : r.group_words) {
        if (const auto g = group_of(word)) {
            if (named[static_cast<std::size_t>(*g)]) {
                r.fail(line, quoted(word) + " comes twice in the outlets");
                return;
            }
            named[static_cast<std::size_t>(*g)] = true;
            current = *g;
            continue;
        }
        const auto c = parse_whole(word, 1, s.cylinders);
        if (!c || current < 0) {
            r.fail(line, quoted(word) +
                             ": the groups are left, right or under, each then its "
                             "cylinders, 1 to " +
                             std::to_string(s.cylinders));
            return;
        }
        std::int8_t& at = s.outlet_group[static_cast<std::size_t>(*c - 1)];
        if (at >= 0) {
            r.fail(line, "cylinder " + std::string(word) + " is in two groups");
            return;
        }
        at = static_cast<std::int8_t>(current);
        ++members[static_cast<std::size_t>(current)];
    }
    for (std::size_t g = 0; g < kGroupNames.size(); ++g) {
        if (named[g] && members[g] == 0) {
            r.fail(line, quoted(kGroupNames[g]) + " has no cylinders");
            return;
        }
    }
}

// Reads `WORD VALUE` pairs from t[from] on, each word once, in any order: `apply` takes the word's
// index and its value's text and says what's wrong with it ("" if nothing).
template <std::size_t N>
bool read_words(const std::vector<std::string_view>& t, std::size_t from,
                const std::array<const char*, N>& words, std::string& why,
                const std::function<std::string(std::size_t, std::string_view)>& apply,
                std::array<bool, N>& had) {
    for (std::size_t i = from; i < t.size(); i += 2) {
        std::size_t which = N;
        for (std::size_t w = 0; w < N; ++w) {
            which = t[i] == words[w] ? w : which;
        }
        if (which == N || i + 1 >= t.size()) {
            return false;
        }
        if (had[which]) {
            why = quoted(t[i]) + " comes twice";
            return false;
        }
        had[which] = true;
        why = apply(which, t[i + 1]);
        if (!why.empty()) {
            return false;
        }
    }
    return true;
}

// The keys not built yet, and the build step that brings each.
struct Later {
    const char* key;
    const char* when;
};
constexpr std::array<Later, 3> kLater{{{"valves", "a later step (the mechanical parts)"},
                                       {"gear", "a later step (the mechanical parts)"},
                                       {"cockpit", "build plan D (direction)"}}};

// One line of the file (its words, comment gone): into r.
void read_line(Reader& r, int line, const std::vector<std::string_view>& t,
               const EngineSpecSource& source, int depth, bool first_setting);

// A whole file into r: each line, then what needs the layout (the order, its angles and trims).
// Returns the last line with a setting on it.
int read_text(Reader& r, std::string_view text, const EngineSpecSource& source, int depth);

void apply_like(Reader& r, int line, std::string_view variant, const EngineSpecSource& source,
                int depth) {
    if (depth >= kMaxLikeDepth) {
        r.fail(line, "like goes more than " + std::to_string(kMaxLikeDepth) +
                         " files deep (does it come back round to itself?)");
        return;
    }
    const std::optional<std::string> text = source ? source(variant) : std::nullopt;
    if (!text) {
        r.fail(line, "like " + std::string(variant) + ": no such engine file");
        return;
    }
    Reader base;
    read_text(base, *text, source, depth + 1);
    if (!base.errors.empty()) {
        r.fail(line, "like " + std::string(variant) + ": its file has mistakes (line " +
                         std::to_string(base.errors.front().line) + ": " +
                         base.errors.front().message + ")");
        return;
    }
    r.spec = base.spec;
    for (std::size_t k = 0; k < kKeys; ++k) {
        r.inherited[k] = base.seen[k] != 0 || base.inherited[k];
    }
}

void read_line(Reader& r, int line, const std::vector<std::string_view>& t,
               const EngineSpecSource& source, int depth, bool first_setting) {
    EngineSpec& s = r.spec;
    const std::string_view key = t[0];
    const std::size_t n = t.size();
    // Each key once a file (formant: any number), and each mistake said once.
    const auto once = [&](Key k) {
        if (r.seen[k] != 0 && k != kFormant) {
            r.fail(line, std::string(key) + " is given twice (line " + std::to_string(r.seen[k]) +
                             " too)");
            return false;
        }
        r.seen[k] = line;
        return true;
    };
    if (key == "like") {
        // A variant's name is its file's (assets/sound/engines/NAME.txt): nothing that reaches
        // another folder.
        const auto variant_name = [](std::string_view v) {
            return !v.empty() && std::all_of(v.begin(), v.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
            });
        };
        if (!first_setting) {
            r.fail(line, "like comes first, before any other setting");
        } else if (n != 2) {
            r.fail(line, "like is written like: like merlin-2stage");
        } else if (!variant_name(t[1])) {
            r.fail(line, "like names a family: lower-case letters, digits and - (like "
                         "merlin-2stage)");
        } else {
            apply_like(r, line, t[1], source, depth);
        }
        return;
    }
    for (const Later& later : kLater) {
        if (key == later.key) {
            r.fail(line, std::string(key) + " isn't built yet: it comes with " + later.when);
            return;
        }
    }
    if (key == "name") {
        if (!once(kName)) {
            return;
        }
        if (n < 2) {
            r.fail(line, "name is written like: name MERLIN 66");
            return;
        }
        std::string name;
        for (std::size_t i = 1; i < n; ++i) {
            name += (i > 1 ? " " : "") + std::string(t[i]);
        }
        const bool fits = std::all_of(name.begin(), name.end(), [](char c) {
            return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                   c == ' ' || c == '-' || c == '.' || c == '/' || c == '(' || c == ')';
        });
        if (!fits || name.size() > kMaxEngineName) {
            r.fail(line, "a name is 1-24 letters, digits, spaces, - . / ( )");
            return;
        }
        s.name = name;
    } else if (key == "layout") {
        if (!once(kLayout)) {
            return;
        }
        const std::string_view kind = n >= 2 ? t[1] : std::string_view{};
        // Any mistake here is the order's too: it's said once, here (read_text).
        r.layout_bad = true;
        if ((kind == "vee" || kind == "inverted-vee") && n == 4) {
            const auto c = parse_whole(t[2], 2, kMaxCylinders);
            const auto a = parse_whole(t[3], 15, 180);
            if (!c || *c % 2 != 0 || !a) {
                r.fail(line, "a vee is CYLINDERS (2-24, even) and its bank angle (15-180)");
                return;
            }
            s.layout = kind == "vee" ? EngineLayout::Vee : EngineLayout::InvertedVee;
            s.cylinders = *c;
            s.bank_angle = *a;
            s.rows = 0;
            r.layout_bad = false;
        } else if (kind == "radial" && n == 4) {
            const auto rows = parse_whole(t[2], 1, 4);
            const auto c = parse_whole(t[3], 3, kMaxCylinders);
            if (!rows || !c) {
                r.fail(line, "a radial is ROWS (1-4) and CYLINDERS (3-24)");
                return;
            }
            s.layout = EngineLayout::Radial;
            s.rows = *rows;
            s.cylinders = *c;
            s.bank_angle = 0;
            r.layout_bad = false;
        } else if (kind == "h" && n == 3) {
            const auto c = parse_whole(t[2], 16, 24);
            if (!c || *c % 8 != 0) {
                r.fail(line, "an h is 16 or 24 cylinders");
                return;
            }
            s.layout = EngineLayout::H;
            s.cylinders = *c;
            s.bank_angle = 0;
            s.rows = 0;
            r.layout_bad = false;
        } else {
            r.fail(line, "layout is written like: layout vee 12 60, layout inverted-vee 12 60, "
                         "layout radial 2 14 or layout h 24");
        }
    } else if (key == "order") {
        if (!once(kOrder)) {
            return;
        }
        if (n < 2) {
            r.fail(line, "order lists the cylinders as they fire: order 1A 6B 4A 3B ...");
            return;
        }
        r.order_words.assign(t.begin() + 1, t.end());
        r.order_line = line;
    } else if (key == "angles") {
        if (!once(kAngles)) {
            return;
        }
        r.angle_words.assign(t.begin() + 1, t.end());
        r.angle_line = line;
    } else if (key == "rpm") {
        if (!once(kRpm)) {
            return;
        }
        const auto idle = n == 3 && t[1] == "idle" ? parse_whole(t[2], 200, 1500) : std::nullopt;
        if (!idle) {
            r.fail(line, "rpm is written like: rpm idle 600 (200-1500)");
            return;
        }
        s.idle_rpm = *idle;
    } else if (key == "supercharger") {
        if (!once(kSupercharger)) {
            return;
        }
        const char* shape =
            "supercharger is written like: supercharger 2 gears 5.79 7.06 vanes 16 15 level -28 "
            "(stages 1-2; 1 or 2 gears, 1-15; a vane count a stage, 3-40; level dB, -60 to 0)";
        const auto stages = n >= 4 ? parse_whole(t[1], 1, kMaxStages) : std::nullopt;
        if (!stages || t[2] != "gears") {
            r.fail(line, shape);
            return;
        }
        s.stages = *stages;
        s.gear_count = 0;
        s.vanes = {};
        s.super_level_cdb = -3000;
        std::size_t i = 3;
        while (i < n && s.gear_count < 2 && t[i] != "vanes" && t[i] != "level") {
            const auto g = read_q16(t[i], kMicro, 15 * kMicro);
            if (!g) {
                r.fail(line, shape);
                return;
            }
            s.gears[static_cast<std::size_t>(s.gear_count++)] = *g;
            ++i;
        }
        if (s.gear_count == 0) {
            r.fail(line, shape);
            return;
        }
        while (i < n) {
            if (t[i] == "vanes") {
                ++i;
                for (int st = 0; st < s.stages; ++st, ++i) {
                    const auto v = i < n ? parse_whole(t[i], 3, 40) : std::nullopt;
                    if (!v) {
                        r.fail(line, shape);
                        return;
                    }
                    s.vanes[static_cast<std::size_t>(st)] = *v;
                }
            } else if (t[i] == "level" && i + 1 < n) {
                const auto l = read_in(t[i + 1], -60 * kMicro, 0, 10'000);
                if (!l) {
                    r.fail(line, shape);
                    return;
                }
                s.super_level_cdb = *l;
                i += 2;
            } else {
                r.fail(line, shape);
                return;
            }
        }
    } else if (key == "outlets") {
        if (!once(kOutlets)) {
            return;
        }
        const char* shape = "outlets is written like: outlets stubs 6 side spacing 0.15 from 0.6 "
                            "height 0.3 (stubs or pairs; spacing 0.05-1, from 0-5, height -1 to "
                            "1, metres), or a radial's outlets groups left 1 2 3 right 4 5 6 "
                            "under 7 8 9";
        if (n >= 2 && t[1] == "shroud") {
            r.fail(line, "outlets shroud: shrouds are a plane's, not its engine family's (the "
                         "Mosquito's, in its engine rows); how they sound is the shroud line "
                         "(shroud muffle 1200 level -3)");
            return;
        }
        if (n >= 2 && (t[1] == "ring" || t[1] == "turbo")) {
            r.fail(line, "outlets " + std::string(t[1]) +
                             " isn't built yet: it comes with the engines that have them (build "
                             "plan E)");
            return;
        }
        // A radial's groups: their cylinders are read once the layout is known (read_text).
        if (n >= 2 && t[1] == "groups") {
            if (n < 4) {
                r.fail(line, shape);
                return;
            }
            s.outlets = OutletKind::Groups;
            s.outlet_count = 0;
            s.outlet_spacing_mm = s.outlet_from_mm = s.outlet_height_mm = 0;
            r.group_words.assign(t.begin() + 2, t.end());
            r.group_line = line;
            return;
        }
        if (n != 10 || (t[1] != "stubs" && t[1] != "pairs") || t[3] != "side") {
            r.fail(line, shape);
            return;
        }
        s.outlet_group = no_groups();
        const auto count = parse_whole(t[2], 1, kMaxCylinders);
        if (!count) {
            r.fail(line, shape);
            return;
        }
        s.outlets = t[1] == "stubs" ? OutletKind::Stubs : OutletKind::Pairs;
        s.outlet_count = *count;
        std::array<bool, 3> had{};
        std::string why;
        constexpr std::array<const char*, 3> kWords{"spacing", "from", "height"};
        const bool good = read_words<3>(
            t, 4, kWords, why,
            [&s](std::size_t w, std::string_view v) -> std::string {
                const auto mm = w == 0   ? read_in(v, 50'000, kMicro, 1000)
                                : w == 1 ? read_in(v, 0, 5 * kMicro, 1000)
                                         : read_in(v, -kMicro, kMicro, 1000);
                if (!mm) {
                    return "x";
                }
                (w == 0   ? s.outlet_spacing_mm
                 : w == 1 ? s.outlet_from_mm
                          : s.outlet_height_mm) = *mm;
                return "";
            },
            had);
        if (!good || !had[0] || !had[1] || !had[2]) {
            r.fail(line, why.empty() || why == "x" ? shape : why);
        }
    } else if (key == "pulse") {
        if (!once(kPulse)) {
            return;
        }
        const char* shape = "pulse is written like: pulse rise 0.3 decay 1.2 dip 0.4 (ms 0.05-2, "
                            "ms 0.2-8, a share 0.05-1)";
        std::array<bool, 3> had{};
        std::string why;
        constexpr std::array<const char*, 3> kWords{"rise", "decay", "dip"};
        const bool good = read_words<3>(
            t, 1, kWords, why,
            [&s](std::size_t w, std::string_view v) -> std::string {
                if (w == 2) {
                    const auto d = read_q16(v, 50'000, kMicro);
                    if (!d) {
                        return "x";
                    }
                    s.dip = *d;
                    return "";
                }
                const auto us = w == 0 ? read_in(v, 50'000, 2 * kMicro, 1000)
                                       : read_in(v, 200'000, 8 * kMicro, 1000);
                if (!us) {
                    return "x";
                }
                (w == 0 ? s.rise_us : s.decay_us) = *us;
                return "";
            },
            had);
        if (!good || !had[0] || !had[1] || !had[2]) {
            r.fail(line, why.empty() || why == "x" ? shape : why);
            return;
        }
        // The whole pulse, its dip and all, fits the model's table at rated rpm and full load
        // (longer at low rpm, it's shortened to fit).
        if (pulse_end_q8(pulse_q8_of_us(s.rise_us), pulse_q8_of_us(s.decay_us), s.dip) >
            kMaxPulseEndQ8) {
            r.fail(line, "a pulse is at most 42.6 ms long, its dip and all: rise + decay + (rise + "
                         "6 x decay) / dip (ms)");
        }
    } else if (key == "stub") {
        if (!once(kStub)) {
            return;
        }
        const char* shape = "stub is written like: stub 0.12 q 2 level -6 (metres 0.03-1; Q "
                            "0.3-20 and level dB -40 to 12, optional)";
        const auto mm = n >= 2 ? read_in(t[1], 30'000, kMicro, 1000) : std::nullopt;
        if (!mm) {
            r.fail(line, shape);
            return;
        }
        s.stub_mm = *mm;
        s.stub_q = 2 * kUnity;
        s.stub_level_cdb = -600;
        std::array<bool, 2> had{};
        std::string why;
        constexpr std::array<const char*, 2> kWords{"q", "level"};
        const bool good = read_words<2>(
            t, 2, kWords, why,
            [&s](std::size_t w, std::string_view v) -> std::string {
                const auto x = w == 0 ? read_q16(v, 300'000, 20 * kMicro)
                                      : read_in(v, -40 * kMicro, 12 * kMicro, 10'000);
                if (!x) {
                    return "x";
                }
                (w == 0 ? s.stub_q : s.stub_level_cdb) = *x;
                return "";
            },
            had);
        if (!good) {
            r.fail(line, why.empty() || why == "x" ? shape : why);
        }
    } else if (key == "formant") {
        // The first in this file replaces the inherited ones.
        if (r.seen[kFormant] == 0) {
            s.formant_count = 0;
        }
        r.seen[kFormant] = line;
        const auto hz = n == 4 ? read_in(t[1], 20 * kMicro, 8000 * kMicro, 1000) : std::nullopt;
        const auto q = n == 4 ? read_q16(t[2], 300'000, 20 * kMicro) : std::nullopt;
        const auto db = n == 4 ? read_in(t[3], -40 * kMicro, 12 * kMicro, 10'000) : std::nullopt;
        if (!hz || !q || !db) {
            r.fail(line, "formant is written like: formant 220 2 -4 (Hz 20-8000, Q 0.3-20, dB -40 "
                         "to 12)");
            return;
        }
        if (s.formant_count >= kMaxFormants) {
            r.fail(line, "at most " + std::to_string(kMaxFormants) + " formants");
            return;
        }
        s.formants[static_cast<std::size_t>(s.formant_count++)] = {*hz, *q, *db};
    } else if (key == "direct") {
        if (!once(kDirect)) {
            return;
        }
        const auto db = n == 2 ? read_in(t[1], -40 * kMicro, 12 * kMicro, 10'000) : std::nullopt;
        if (!db) {
            r.fail(line, "direct is written like: direct -6 (dB, -40 to 12)");
            return;
        }
        s.direct_cdb = *db;
    } else if (key == "flow") {
        if (!once(kFlow)) {
            return;
        }
        const auto f = n == 2 ? read_q16(t[1], 0, kMicro) : std::nullopt;
        if (!f) {
            r.fail(line, "flow is a share, 0 to 1: flow 0.4");
            return;
        }
        s.flow = *f;
    } else if (key == "jitter") {
        if (!once(kJitter)) {
            return;
        }
        const char* shape = "jitter is written like: jitter 0.25 timing 0.12 wander 0.03 1.0 "
                            "(size 0-1, timing 0-0.4, wander 0-0.1 and 0.1-5 Hz)";
        const auto size = n >= 2 ? read_q16(t[1], 0, kMicro) : std::nullopt;
        if (!size) {
            r.fail(line, shape);
            return;
        }
        s.jitter = *size;
        s.timing = 0;
        s.wander = 0;
        s.wander_mhz = 0;
        std::size_t i = 2;
        bool timing = false;
        bool wander = false;
        while (i < n) {
            if (t[i] == "timing" && !timing && i + 1 < n) {
                const auto v = read_q16(t[i + 1], 0, 400'000);
                if (!v) {
                    r.fail(line, shape);
                    return;
                }
                s.timing = *v;
                timing = true;
                i += 2;
            } else if (t[i] == "wander" && !wander && i + 2 < n) {
                const auto d = read_q16(t[i + 1], 0, 100'000);
                const auto hz = read_in(t[i + 2], 100'000, 5 * kMicro, 1000);
                if (!d || !hz) {
                    r.fail(line, shape);
                    return;
                }
                s.wander = *d;
                s.wander_mhz = *hz;
                wander = true;
                i += 3;
            } else {
                r.fail(line, shape);
                return;
            }
        }
    } else if (key == "trim") {
        if (!once(kTrim)) {
            return;
        }
        r.trim_words.assign(t.begin() + 1, t.end());
        r.trim_line = line;
    } else if (key == "afterfire") {
        if (!once(kAfterfire)) {
            return;
        }
        const char* shape = "afterfire is written like: afterfire 0.3 rate 4 for 1.5 (size 0-1; "
                            "1-20 a second and 0.2-5 s, optional)";
        const auto size = n >= 2 ? read_q16(t[1], 0, kMicro) : std::nullopt;
        if (!size) {
            r.fail(line, shape);
            return;
        }
        s.afterfire = *size;
        s.afterfire_mhz = 4000;
        s.afterfire_ms = 1500;
        std::array<bool, 2> had{};
        std::string why;
        constexpr std::array<const char*, 2> kWords{"rate", "for"};
        const bool good = read_words<2>(
            t, 2, kWords, why,
            [&s](std::size_t w, std::string_view v) -> std::string {
                const auto x = w == 0 ? read_in(v, kMicro, 20 * kMicro, 1000)
                                      : read_in(v, 200'000, 5 * kMicro, 1000);
                if (!x) {
                    return "x";
                }
                (w == 0 ? s.afterfire_mhz : s.afterfire_ms) = *x;
                return "";
            },
            had);
        if (!good) {
            r.fail(line, why.empty() || why == "x" ? shape : why);
        }
    } else if (key == "pipe") {
        // One a group; the first in this file replaces the inherited ones.
        if (r.seen[kPipe] == 0) {
            s.pipes = {};
        }
        r.seen[kPipe] = line;
        const char* shape = "pipe is written like: pipe under 0.7 q 1.5 level -4 (left, right or "
                            "under; metres 0.03-1; Q 0.3-20 and level dB -40 to 12, optional)";
        const auto group = n >= 3 ? group_of(t[1]) : std::nullopt;
        if (!group) {
            r.fail(line, shape);
            return;
        }
        const auto g = static_cast<std::size_t>(*group);
        if (r.pipe_line[g] != 0) {
            r.fail(line, "pipe " + std::string(t[1]) + " is given twice (line " +
                             std::to_string(r.pipe_line[g]) + " too)");
            return;
        }
        r.pipe_line[g] = line;
        const auto mm = read_in(t[2], 30'000, kMicro, 1000);
        if (!mm) {
            r.fail(line, shape);
            return;
        }
        OutletPipe pipe{*mm, 2 * kUnity, -600};
        std::array<bool, 2> had{};
        std::string why;
        constexpr std::array<const char*, 2> kWords{"q", "level"};
        const bool good = read_words<2>(
            t, 3, kWords, why,
            [&pipe](std::size_t w, std::string_view v) -> std::string {
                const auto x = w == 0 ? read_q16(v, 300'000, 20 * kMicro)
                                      : read_in(v, -40 * kMicro, 12 * kMicro, 10'000);
                if (!x) {
                    return "x";
                }
                (w == 0 ? pipe.q : pipe.level_cdb) = *x;
                return "";
            },
            had);
        if (!good) {
            r.fail(line, why.empty() || why == "x" ? shape : why);
            return;
        }
        s.pipes[g] = pipe;
    } else if (key == "closed") {
        if (!once(kClosed)) {
            return;
        }
        const auto c = n == 2 ? read_q16(t[1], 20'000, kMicro) : std::nullopt;
        if (!c) {
            r.fail(line, "closed is a share of a full-load firing, 0.02 to 1: closed 0.125");
            return;
        }
        s.closed = *c;
    } else if (key == "fan") {
        if (!once(kFan)) {
            return;
        }
        const char* shape = "fan is written like: fan 12 1.72 level -24 (blades 2-40, its turns a "
                            "crank turn 0.1-10; level dB -60 to 0, optional)";
        const auto blades = n == 3 || n == 5 ? parse_whole(t[1], 2, 40) : std::nullopt;
        const auto ratio =
            n == 3 || n == 5 ? read_q16(t[2], 100'000, 10 * kMicro) : std::optional<std::int32_t>{};
        const auto level = n == 5 && t[3] == "level"
                               ? read_in(t[4], -60 * kMicro, 0, 10'000)
                               : (n == 3 ? std::optional<std::int32_t>(-3000) : std::nullopt);
        if (!blades || !ratio || !level) {
            r.fail(line, shape);
            return;
        }
        s.fan_blades = *blades;
        s.fan_ratio = *ratio;
        s.fan_level_cdb = *level;
    } else if (key == "turbo") {
        if (!once(kTurbo)) {
            return;
        }
        const char* shape = "turbo is written like: turbo muffle 600 level -6 (Hz 100-4000; level "
                            "dB -40 to 0, optional)";
        const auto hz = (n == 3 || n == 5) && t[1] == "muffle"
                            ? read_in(t[2], 100 * kMicro, 4000 * kMicro, 1000)
                            : std::nullopt;
        const auto level = n == 5 && t[3] == "level"
                               ? read_in(t[4], -40 * kMicro, 0, 10'000)
                               : (n == 3 ? std::optional<std::int32_t>(-600) : std::nullopt);
        if (!hz || !level) {
            r.fail(line, shape);
            return;
        }
        s.turbo_mhz = *hz;
        s.turbo_level_cdb = *level;
    } else if (key == "shroud") {
        if (!once(kShroud)) {
            return;
        }
        const char* shape = "shroud is written like: shroud muffle 1200 level -3 (Hz 100-4000; "
                            "level dB -40 to 0, optional)";
        const auto hz = (n == 3 || n == 5) && t[1] == "muffle"
                            ? read_in(t[2], 100 * kMicro, 4000 * kMicro, 1000)
                            : std::nullopt;
        const auto level =
            n == 5 && t[3] == "level"
                ? read_in(t[4], -40 * kMicro, 0, 10'000)
                : (n == 3 ? std::optional<std::int32_t>(kDefaultShroudCdb) : std::nullopt);
        if (!hz || !level) {
            r.fail(line, shape);
            return;
        }
        s.shroud_mhz = *hz;
        s.shroud_level_cdb = *level;
    } else if (key == "highcut") {
        if (!once(kHighcut)) {
            return;
        }
        const auto hz = n == 2 ? read_in(t[1], 100 * kMicro, 20000 * kMicro, 1000) : std::nullopt;
        if (!hz) {
            r.fail(line, "highcut is Hz, 100-20000: highcut 8000");
            return;
        }
        s.highcut_mhz = *hz;
    } else {
        r.fail(line, "unknown setting " + quoted(key));
    }
}

int read_text(Reader& r, std::string_view text, const EngineSpecSource& source, int depth) {
    int line = 0;
    std::size_t pos = 0;
    bool first = true;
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
            read_line(r, line, words, source, depth, first);
            first = false;
            last_line = line;
        }
        if (end == text.size()) {
            break;
        }
    }
    EngineSpec& s = r.spec;
    // What needs the layout: the order (and its angles and trims) is read against it; a layout
    // changed by this file over a `like` needs the order given again, and a new order is even
    // with no trims unless its angles and trims are given again. A layout line with a mistake is
    // said there only: nothing is read against it.
    const bool order_given = r.order_line != 0 || r.inherited[kOrder];
    bool order_good = false;
    bool layout_said = false; // a missing layout said at the order's line, so not again
    if (r.layout_bad) {
        // Said at the layout line.
    } else if (r.order_line != 0) {
        if (s.cylinders == 0) {
            r.fail(r.order_line, "the order needs a layout (layout vee 12 60)");
            layout_said = true;
        } else {
            const std::size_t before = r.errors.size();
            read_order(r);
            order_good = r.errors.size() == before && s.events > 0;
            if (r.trim_line == 0) {
                s.trim_cdb = {};
            }
        }
    } else if (r.seen[kLayout] != 0 && r.inherited[kOrder]) {
        r.fail(r.seen[kLayout], "a new layout needs its order given again");
    } else {
        order_good = s.events > 0;
    }
    // A radial's groups name its cylinders, so a new layout over a `like`'s groups needs its
    // outlets given again (stubs and pairs carry over: they're checked against the new vee below).
    if (!r.layout_bad && r.seen[kLayout] != 0 && r.seen[kOutlets] == 0 && r.inherited[kOutlets] &&
        s.outlets == OutletKind::Groups) {
        r.fail(r.seen[kLayout], "a new layout needs its outlets given again (its like's groups "
                                "name the old one's cylinders)");
    }
    // The angles and trims are read against a good order; with none given they're a mistake of
    // their own, and with the order's (or the layout's) mistake, said at its line.
    if (r.angle_line != 0 && !r.layout_bad) {
        if (order_good) {
            read_angles(r);
        } else if (!order_given) {
            r.fail(r.angle_line, "angles need the order first");
        }
    }
    if (r.trim_line != 0 && !r.layout_bad) {
        if (order_good) {
            read_trims(r);
        } else if (!order_given) {
            r.fail(r.trim_line, "trim needs the order first");
        }
    }
    // A radial's groups, read against its layout (a missing layout is said below).
    if (r.group_line != 0 && !r.layout_bad && s.cylinders > 0) {
        read_groups(r);
    }
    // Everything a variant needs, its own or its `like`'s.
    const auto has = [&r](Key k) { return r.seen[k] != 0 || r.inherited[k]; };
    // A radial's outlets are its groups and an h's its stacks, so the example is the layout's.
    const bool radial = has(kLayout) && s.layout == EngineLayout::Radial;
    const bool h = has(kLayout) && s.layout == EngineLayout::H;
    const std::array<std::pair<Key, const char*>, 6> needed{
        {{kName, "a name (name MERLIN 66)"},
         {kLayout, "a layout (layout vee 12 60)"},
         {kOrder, "a firing order (order 1A 6B 4A ...)"},
         {kRpm, "an idle rpm (rpm idle 600)"},
         {kOutlets, radial ? "its outlets (outlets groups left 1 2 3 right 4 5 6 under 7 8 9)"
                    : h    ? "its outlets (outlets pairs 6 side spacing 0.17 from 0.6 height 0)"
                           : "its outlets (outlets stubs 6 side spacing 0.15 from 0.6 height 0.3)"},
         {kPulse, "its pulse (pulse rise 0.3 decay 1.2 dip 0.4)"}}};
    for (const auto& [k, what] : needed) {
        if (!has(k) && !(k == kLayout && layout_said)) {
            r.fail(last_line, std::string("an engine needs ") + what);
        }
    }
    // The outlets fit the layout (once both read cleanly): a vee's banks, each cylinder one stub
    // or one of a pair; a radial's groups, each cylinder in one.
    if (r.errors.empty() && has(kOutlets) && has(kLayout) && s.cylinders > 0) {
        const int line_at = r.seen[kOutlets] != 0  ? r.seen[kOutlets]
                            : r.seen[kLayout] != 0 ? r.seen[kLayout]
                                                   : last_line;
        const bool vee = s.layout == EngineLayout::Vee || s.layout == EngineLayout::InvertedVee;
        if (s.layout == EngineLayout::H) {
            // An h's stacks: an event's two cylinders each, so both on one side of it.
            if (s.outlets != OutletKind::Pairs || s.outlet_count != s.events / 2) {
                r.fail(line_at,
                       "an h's outlets are its events' stacks, two cylinders each: pairs " +
                           std::to_string(s.events / 2) + " side");
            }
            for (int e = 0; e < s.events && r.errors.empty(); ++e) {
                const auto& two = s.event_cylinders[static_cast<std::size_t>(e)];
                if (outlet_group_of(s, two[0]) != outlet_group_of(s, two[1])) {
                    r.fail(r.order_line != 0 ? r.order_line : line_at,
                           "event " + std::to_string(e + 1) +
                               " fires a cylinder on each side: an h's two share a stack, so "
                               "they're on one (1 to " +
                               std::to_string(s.cylinders / 4) + ", or the rest)");
                }
            }
        } else if (s.outlets == OutletKind::Groups) {
            if (vee) {
                r.fail(line_at, "groups are a radial's outlets; a vee's are stubs or pairs");
            } else {
                for (int c = 0; c < kMaxCylinders; ++c) {
                    const bool grouped = s.outlet_group[static_cast<std::size_t>(c)] >= 0;
                    if (grouped != (c < s.cylinders)) {
                        r.fail(line_at,
                               c < s.cylinders
                                   ? "cylinder " + std::to_string(c + 1) + " is in no outlet group"
                                   : "the outlets name cylinder " + std::to_string(c + 1) +
                                         "; the layout has " + std::to_string(s.cylinders));
                        break;
                    }
                }
            }
        } else if (!vee) {
            r.fail(line_at, "stubs and pairs are a vee's; a radial's outlets are groups (outlets "
                            "groups left 1 2 3 right 4 5 6 under 7 8 9)");
        } else {
            const int bank = s.cylinders / 2;
            const int want = s.outlets == OutletKind::Stubs ? bank : bank / 2;
            if ((s.outlets == OutletKind::Pairs && bank % 2 != 0) || s.outlet_count != want) {
                r.fail(line_at, std::string(s.outlets == OutletKind::Stubs ? "stubs" : "pairs") +
                                    ": this vee has " + std::to_string(want) + " a side");
            }
        }
    }
    // Each pipe is a group's the outlets have: a vee's left and right banks, an h's sides, a
    // radial's named.
    if (r.errors.empty() && s.cylinders > 0) {
        const bool two_sides = s.layout != EngineLayout::Radial;
        for (std::size_t g = 0; g < kGroupNames.size(); ++g) {
            if (s.pipes[g].mm == 0) {
                continue;
            }
            bool exists = two_sides && static_cast<int>(g) != kGroupUnder;
            for (int c = 0; !two_sides && c < s.cylinders; ++c) {
                exists =
                    exists || s.outlet_group[static_cast<std::size_t>(c)] == static_cast<int>(g);
            }
            if (!exists) {
                // A pipe of this file's, at its line; one from its `like`, at the line that took
                // its group away (this file's outlets, or its layout), else the like's.
                const int at = r.pipe_line[g] != 0     ? r.pipe_line[g]
                               : r.seen[kOutlets] != 0 ? r.seen[kOutlets]
                               : r.seen[kLayout] != 0  ? r.seen[kLayout]
                                                       : last_line;
                r.fail(at, "pipe " + std::string(kGroupNames[g]) +
                               (r.pipe_line[g] != 0 ? "" : " (its like's)") +
                               ": the outlets have no " + kGroupNames[g] + " group");
            }
        }
    }
    return last_line;
}

} // namespace

EngineSpecParse parse_engine_spec(std::string_view text, const EngineSpecSource& source) {
    Reader r;
    read_text(r, text, source, 0);
    std::stable_sort(r.errors.begin(), r.errors.end(),
                     [](const RecipeError& a, const RecipeError& b) { return a.line < b.line; });
    return {std::move(r.spec), std::move(r.errors)};
}

} // namespace wof
