#include "core/layout.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>

#include "core/pixel_font.hpp"

namespace wof {
namespace {

constexpr std::array<const char*, kAreaKinds> kAreaWords{"woods", "lake", "sea",
                                                         "city",  "town", "village"};
constexpr std::array<const char*, kLineKinds> kLineWords{"river", "road", "railway"};
constexpr std::array<const char*, kSiteKinds> kSiteWords{"airfield", "base", "depot", "aa"};

constexpr int kMaxCoordU = 1'000'000; // far past any map, and well inside an int

// One word of a line: plain, or a quoted name (quoted, so "12" in quotes stays a name).
struct Token {
    std::string text;
    bool quoted = false;
};

// The words of one line, without its comment. False if a quote is never closed.
bool tokenize(std::string_view line, std::vector<Token>& out) {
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
        Token t;
        if (c == '"') {
            const std::size_t end = line.find('"', i + 1);
            if (end == std::string_view::npos) {
                return false;
            }
            t.text = std::string(line.substr(i + 1, end - i - 1));
            t.quoted = true;
            i = end + 1;
        } else {
            std::size_t end = i;
            while (end < line.size() && line[end] != ' ' && line[end] != '\t' &&
                   line[end] != '\r' && line[end] != '#' && line[end] != '"') {
                ++end;
            }
            t.text = std::string(line.substr(i, end - i));
            i = end;
        }
        out.push_back(std::move(t));
    }
    return true;
}

// A number in whole u: digits, an optional minus and an optional decimal part, rounded half away
// from zero. Integer maths only, so every client reads the same file the same way.
std::optional<int> parse_number(std::string_view s) {
    std::size_t i = 0;
    const bool negative = !s.empty() && s[0] == '-';
    if (negative) {
        ++i;
    }
    long long whole = 0;
    bool digits = false;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
        whole = whole * 10 + (s[i] - '0');
        digits = true;
        if (whole > kMaxCoordU) {
            return std::nullopt;
        }
        ++i;
    }
    bool round_up = false;
    if (i < s.size() && s[i] == '.') {
        ++i;
        bool first = true;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
            if (first) {
                round_up = s[i] >= '5';
                first = false;
            }
            digits = true;
            ++i;
        }
    }
    if (!digits || i != s.size()) {
        return std::nullopt;
    }
    const long long magnitude = whole + (round_up ? 1 : 0);
    if (magnitude > kMaxCoordU) {
        return std::nullopt;
    }
    return static_cast<int>(negative ? -magnitude : magnitude);
}

std::optional<LayoutPoint> parse_point(const Token& t) {
    if (t.quoted) {
        return std::nullopt;
    }
    const std::size_t comma = t.text.find(',');
    if (comma == std::string::npos || t.text.find(',', comma + 1) != std::string::npos) {
        return std::nullopt;
    }
    const std::string_view text = t.text;
    const auto x = parse_number(text.substr(0, comma));
    const auto y = parse_number(text.substr(comma + 1));
    if (!x || !y) {
        return std::nullopt;
    }
    return LayoutPoint{*x, *y};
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

// Reads points from `tokens[from]` on; false (with `bad` set to the culprit) if one isn't a point.
bool read_points(const std::vector<Token>& tokens, std::size_t from, std::vector<LayoutPoint>& out,
                 std::string& bad) {
    for (std::size_t i = from; i < tokens.size(); ++i) {
        const auto p = parse_point(tokens[i]);
        if (!p) {
            bad = tokens[i].text;
            return false;
        }
        out.push_back(*p);
    }
    return true;
}

} // namespace

const char* area_word(AreaKind k) noexcept {
    return kAreaWords[static_cast<std::size_t>(k)];
}
const char* line_word(LineKind k) noexcept {
    return kLineWords[static_cast<std::size_t>(k)];
}
const char* site_word(SiteKind k) noexcept {
    return kSiteWords[static_cast<std::size_t>(k)];
}

LayoutParse parse_layout(std::string_view text) {
    LayoutParse out;
    Layout& lay = out.layout;
    const auto fail = [&out](int line, std::string message) {
        out.errors.push_back({line, std::move(message)});
    };
    bool have_header = false;
    int line_no = 0;
    std::size_t start = 0;
    std::vector<Token> tokens;
    while (start <= text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        const std::string_view line = text.substr(start, end - start);
        ++line_no;
        start = end + 1;
        if (!tokenize(line, tokens)) {
            fail(line_no, "a name's closing quote is missing");
            continue;
        }
        if (tokens.empty()) {
            continue;
        }
        const std::string& word = tokens[0].text;
        if (!have_header) {
            have_header = true;
            if (word != "layout" || tokens[0].quoted) {
                fail(line_no, "a layout starts with \"layout 1\"");
                // Read on regardless, to report the rest of its mistakes too.
            } else {
                const auto v = tokens.size() == 2 ? parse_number(tokens[1].text) : std::nullopt;
                if (!v || *v != kLayoutFormat) {
                    fail(line_no, "this game reads layout format 1");
                }
                continue;
            }
        }
        if (tokens[0].quoted) {
            fail(line_no, "a line starts with what it is, not a name");
            continue;
        }
        if (word == "layout") {
            fail(line_no, "\"layout\" comes once, first");
            continue;
        }
        if (word == "name") {
            std::string name;
            for (std::size_t i = 1; i < tokens.size(); ++i) {
                name += (i > 1 ? " " : "") + tokens[i].text;
            }
            if (name.empty()) {
                fail(line_no, "name needs the layout's name");
            }
            lay.name = name;
            continue;
        }
        if (word == "covers") {
            const auto a = tokens.size() == 3 ? parse_point(tokens[1]) : std::nullopt;
            const auto b = tokens.size() == 3 ? parse_point(tokens[2]) : std::nullopt;
            if (!a || !b) {
                fail(line_no, "covers takes two points: the south-west and north-east corners");
            } else if (b->x <= a->x || b->y <= a->y) {
                fail(line_no, "covers' second corner must be north-east of its first");
            } else {
                lay.covers = {a->x, a->y, b->x, b->y};
            }
            continue;
        }
        // An optional (or required) quoted name after the word.
        std::size_t next = 1;
        std::string name;
        if (next < tokens.size() && tokens[next].quoted) {
            name = tokens[next].text;
            ++next;
        }
        if (const auto a = word_index(kAreaWords, word)) {
            LayoutArea area;
            area.kind = static_cast<AreaKind>(*a);
            area.name = name;
            const bool settlement = area.kind == AreaKind::City || area.kind == AreaKind::Town ||
                                    area.kind == AreaKind::Village;
            std::string bad;
            if (settlement && name.empty()) {
                fail(line_no, "a " + word + " needs a name in quotes");
            } else if (!read_points(tokens, next, area.outline, bad)) {
                fail(line_no, "\"" + bad + "\" isn't a point like 1200,-300");
            } else if (area.outline.size() < 3) {
                fail(line_no, "an outline needs 3 points or more");
            } else {
                lay.areas.push_back(std::move(area));
            }
            continue;
        }
        if (const auto l = word_index(kLineWords, word)) {
            LayoutLine ln;
            ln.kind = static_cast<LineKind>(*l);
            ln.name = name;
            if (ln.kind == LineKind::Railway) {
                ln.width_u = kRailwayWidthU;
            } else {
                const auto w = next < tokens.size() && !tokens[next].quoted &&
                                       tokens[next].text.find(',') == std::string::npos
                                   ? parse_number(tokens[next].text)
                                   : std::nullopt;
                if (!w || *w < 1) {
                    fail(line_no,
                         "a " + word + " needs its width in u (1 or more) before its line");
                    continue;
                }
                ln.width_u = *w;
                ++next;
            }
            std::string bad;
            if (!read_points(tokens, next, ln.points, bad)) {
                fail(line_no, "\"" + bad + "\" isn't a point like 1200,-300");
            } else if (ln.points.size() < 2) {
                fail(line_no, "a line needs 2 points or more");
            } else {
                lay.lines.push_back(std::move(ln));
            }
            continue;
        }
        if (const auto s = word_index(kSiteWords, word)) {
            LayoutSite site;
            site.kind = static_cast<SiteKind>(*s);
            site.name = name;
            const bool airfield = site.kind == SiteKind::Airfield;
            const std::size_t want = next + (airfield ? 4 : 2);
            if (name.empty()) {
                fail(line_no, "a " + word + " needs a name in quotes");
                continue;
            }
            if (tokens.size() != want) {
                fail(line_no, airfield ? "an airfield takes a name, ours or enemy, a point, a "
                                         "heading and a length"
                                       : "a " + word + " takes a name, ours or enemy, and a point");
                continue;
            }
            const std::string& side = tokens[next].text;
            if (tokens[next].quoted || (side != "ours" && side != "enemy")) {
                fail(line_no, "a " + word + "'s side is ours or enemy");
                continue;
            }
            site.side = side == "ours" ? LayoutSide::Ours : LayoutSide::Enemy;
            const auto p = parse_point(tokens[next + 1]);
            if (!p) {
                fail(line_no, "\"" + tokens[next + 1].text + "\" isn't a point like 1200,-300");
                continue;
            }
            site.at = *p;
            if (airfield) {
                const auto heading = parse_number(tokens[next + 2].text);
                const auto length = parse_number(tokens[next + 3].text);
                if (!heading || *heading < 0 || *heading > 359) {
                    fail(line_no, "an airfield's heading is in degrees, 0-359");
                    continue;
                }
                if (!length || *length < 1) {
                    fail(line_no, "an airfield's runway length is in u, 1 or more");
                    continue;
                }
                site.heading_deg = *heading;
                site.length_u = *length;
            }
            lay.sites.push_back(std::move(site));
            continue;
        }
        fail(line_no, "\"" + word + "\" isn't something a layout has");
    }
    if (!have_header) {
        fail(1, "a layout starts with \"layout 1\"");
    }
    return out;
}

// ---- The annotated map ----

namespace {

constexpr Colour kWash = 0x40ffffffu;      // over the margin past the battle area
constexpr Colour kGrid = 0x22000000u;      // a line every mile
constexpr Colour kTextInk = 0xff141414u;   // names on the map
constexpr Colour kTextHalo = 0xb0f4f0e0u;  // behind them
constexpr Colour kPanelText = 0xffe8e2d0u; // the legend's words
constexpr Colour kAreaEdgeShade = 0xff000000u;

Colour mix(Colour a, Colour b, int pct_b) noexcept {
    const auto ch = [&](unsigned shift) {
        const int x = static_cast<int>((a >> shift) & 0xffu);
        const int y = static_cast<int>((b >> shift) & 0xffu);
        return static_cast<Colour>((x * (100 - pct_b) + y * pct_b) / 100);
    };
    return 0xff000000u | (ch(16u) << 16u) | (ch(8u) << 8u) | ch(0u);
}

struct Mapper {
    LayoutRect covers;
    int u = 32;

    [[nodiscard]] float fx(int x) const noexcept {
        return static_cast<float>(x - covers.x0) / static_cast<float>(u);
    }
    [[nodiscard]] float fy(int y) const noexcept {
        return static_cast<float>(covers.y1 - y) / static_cast<float>(u);
    }
};

// The pixels whose middle is inside the outline, looking only at its bounding box.
void fill_outline(Canvas& c, const std::vector<Point>& pts, Colour colour) {
    float lo_y = pts[0].y;
    float hi_y = lo_y;
    for (const Point& p : pts) {
        lo_y = std::min(lo_y, p.y);
        hi_y = std::max(hi_y, p.y);
    }
    const int y0 = std::max(0, static_cast<int>(std::floor(lo_y)));
    const int y1 = std::min(c.height() - 1, static_cast<int>(std::ceil(hi_y)));
    std::vector<float> cross;
    for (int y = y0; y <= y1; ++y) {
        const float py = static_cast<float>(y) + 0.5f;
        cross.clear();
        for (std::size_t i = 0, j = pts.size() - 1; i < pts.size(); j = i++) {
            const Point& a = pts[i];
            const Point& b = pts[j];
            if ((a.y > py) != (b.y > py)) {
                cross.push_back(a.x + (py - a.y) / (b.y - a.y) * (b.x - a.x));
            }
        }
        std::sort(cross.begin(), cross.end());
        for (std::size_t k = 0; k + 1 < cross.size(); k += 2) {
            const int xa = std::max(0, static_cast<int>(std::ceil(cross[k] - 0.5f)));
            const int xb =
                std::min(c.width() - 1, static_cast<int>(std::floor(cross[k + 1] - 0.5f)));
            for (int x = xa; x <= xb; ++x) {
                c.set(x, y, colour);
            }
        }
    }
}

// A line `wpx` pixels thick, as discs stamped along it.
void thick_line(Canvas& c, Point a, Point b, float wpx, Colour colour) {
    if (wpx <= 1.0f) {
        c.line(a.x, a.y, b.x, b.y, colour);
        return;
    }
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    const int steps = std::max(1, static_cast<int>(std::ceil(len * 2.0f)));
    for (int s = 0; s <= steps; ++s) {
        const float t = static_cast<float>(s) / static_cast<float>(steps);
        c.disc(a.x + dx * t, a.y + dy * t, wpx * 0.5f, colour);
    }
}

// Text in the pixel font at twice its size, over a pale halo so it reads on any colour.
void label(Canvas& c, int x, int y, std::string_view s, Colour ink, Colour halo) {
    constexpr int kScale = 2;
    const int w = text_width(s) * kScale;
    c.fill({x - 2, y - 2, w + 4, kGlyphH * kScale + 4}, halo);
    int pen = x;
    for (const char ch : s) {
        const Glyph g = glyph_of(ch);
        for (int row = 0; row < kGlyphH; ++row) {
            for (int col = 0; col < kGlyphW; ++col) {
                if (glyph_pixel(g, col, row)) {
                    c.fill({pen + col * kScale, y + row * kScale, kScale, kScale}, ink);
                }
            }
        }
        pen += kGlyphAdvance * kScale;
    }
}

void label_centred(Canvas& c, float cx, int y, std::string_view s) {
    const int w = text_width(s) * 2;
    label(c, static_cast<int>(std::lround(cx)) - w / 2, y, s, kTextInk, kTextHalo);
}

std::vector<Point> to_pixels(const Mapper& m, const std::vector<LayoutPoint>& pts) {
    std::vector<Point> out;
    out.reserve(pts.size());
    for (const LayoutPoint& p : pts) {
        out.push_back({m.fx(p.x), m.fy(p.y)});
    }
    return out;
}

// The marker for a site, centred on (x, y).
void site_marker(Canvas& c, const Mapper& m, const LayoutSite& s) {
    const Colour colour = preview_colour(s.side);
    const float x = m.fx(s.at.x);
    const float y = m.fy(s.at.y);
    switch (s.kind) {
    case SiteKind::Airfield: {
        // The runway, at its length and heading, about a twelfth as wide as it's long.
        const float rad = static_cast<float>(s.heading_deg) * std::numbers::pi_v<float> / 180.0f;
        const float half = static_cast<float>(s.length_u) * 0.5f / static_cast<float>(m.u);
        const float dx = std::sin(rad) * half;
        const float dy = -std::cos(rad) * half;
        const float wide =
            std::max(3.0f, static_cast<float>(s.length_u) / 12.0f / static_cast<float>(m.u));
        thick_line(c, {x - dx, y - dy}, {x + dx, y + dy}, wide + 2.0f, kPreviewRailway);
        thick_line(c, {x - dx, y - dy}, {x + dx, y + dy}, wide, colour);
        c.ring(x, y, 7.0f, colour);
        break;
    }
    case SiteKind::Base: {
        const int ix = static_cast<int>(std::lround(x));
        const int iy = static_cast<int>(std::lround(y));
        c.fill({ix - 5, iy - 5, 11, 11}, kPreviewRailway);
        c.fill({ix - 4, iy - 4, 9, 9}, colour);
        break;
    }
    case SiteKind::Depot: {
        const std::vector<Point> tri{{x, y - 6.0f}, {x + 6.0f, y + 5.0f}, {x - 6.0f, y + 5.0f}};
        fill_outline(c, tri, colour);
        c.line(tri[0].x, tri[0].y, tri[1].x, tri[1].y, kPreviewRailway);
        c.line(tri[1].x, tri[1].y, tri[2].x, tri[2].y, kPreviewRailway);
        c.line(tri[2].x, tri[2].y, tri[0].x, tri[0].y, kPreviewRailway);
        break;
    }
    case SiteKind::AntiAir:
        c.disc(x, y, 5.0f, kPreviewRailway);
        c.disc(x, y, 4.0f, colour);
        c.disc(x, y, 1.5f, kPreviewRailway);
        break;
    }
}

void legend(Canvas& c, const Layout& lay, int left, int u_per_px) {
    c.fill({left, 0, kPreviewLegendPx, c.height()}, kPreviewPanel);
    int y = 10;
    const int x = left + 10;
    const auto heading = [&](std::string_view s) {
        label(c, x, y, s, kPanelText, kPreviewPanel);
        y += 18;
    };
    const auto swatch = [&](Colour colour, std::string_view s, bool line) {
        // On a patch of farmland, so dark kinds (the railway) show against the panel.
        c.fill({x - 1, y - 1, 24, 12}, kPreviewFarmland);
        if (line) {
            c.fill({x, y + 3, 22, 4}, colour);
        } else {
            c.fill({x, y, 22, 10}, colour);
        }
        label(c, x + 30, y, s, kPanelText, kPreviewPanel);
        y += 16;
    };
    heading(lay.name.empty() ? "LAYOUT" : lay.name);
    y += 4;
    for (int k = 0; k < kAreaKinds; ++k) {
        swatch(preview_colour(static_cast<AreaKind>(k)), area_word(static_cast<AreaKind>(k)),
               false);
    }
    for (int k = 0; k < kLineKinds; ++k) {
        swatch(preview_colour(static_cast<LineKind>(k)), line_word(static_cast<LineKind>(k)), true);
    }
    y += 6;
    swatch(kPreviewOurs, "ours", false);
    swatch(kPreviewEnemy, "enemy", false);
    swatch(kPreviewFront, "front", true);
    y += 6;
    label(c, x, y, "AIRFIELD: RUNWAY", kPanelText, kPreviewPanel);
    y += 16;
    label(c, x, y, "BASE: SQUARE", kPanelText, kPreviewPanel);
    y += 16;
    label(c, x, y, "DEPOT: TRIANGLE", kPanelText, kPreviewPanel);
    y += 16;
    label(c, x, y, "AA: DOT", kPanelText, kPreviewPanel);
    y += 24;
    // A mile, to scale.
    const int mile_px = std::max(1, kMileU / u_per_px);
    c.fill({x, y, std::min(mile_px, kPreviewLegendPx - 20), 4}, kPanelText);
    y += 10;
    label(c, x, y, "1 MILE", kPanelText, kPreviewPanel);
    y += 16;
    label(c, x, y, std::to_string(u_per_px) + " U A PIXEL", kPanelText, kPreviewPanel);
}

} // namespace

Colour preview_colour(AreaKind k) noexcept {
    switch (k) {
    case AreaKind::Woods:
        return kPreviewWoods;
    case AreaKind::Lake:
        return kPreviewLake;
    case AreaKind::Sea:
        return kPreviewSea;
    case AreaKind::City:
        return kPreviewCity;
    case AreaKind::Town:
        return kPreviewTown;
    case AreaKind::Village:
        return kPreviewVillage;
    }
    return kPreviewFarmland;
}

Colour preview_colour(LineKind k) noexcept {
    switch (k) {
    case LineKind::River:
        return kPreviewRiver;
    case LineKind::Road:
        return kPreviewRoad;
    case LineKind::Railway:
        return kPreviewRailway;
    }
    return kPreviewRiver;
}

Colour preview_colour(LayoutSide s) noexcept {
    return s == LayoutSide::Ours ? kPreviewOurs : kPreviewEnemy;
}

PreviewPixel preview_pixel(const Layout& layout, int u_per_px, int x, int y) noexcept {
    const int u = std::max(1, u_per_px);
    const auto floor_div = [](int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); };
    return {floor_div(x - layout.covers.x0, u), floor_div(layout.covers.y1 - y, u)};
}

Canvas layout_preview(const Layout& layout, int u_per_px) {
    const int u = std::max(1, u_per_px);
    const Mapper m{layout.covers, u};
    const int map_w = std::max(1, layout.covers.width() / u);
    const int map_h = std::max(1, layout.covers.height() / u);
    Canvas c(map_w + kPreviewLegendPx, std::max(map_h, kPreviewMinHeightPx));
    c.clear(kPreviewPanel);
    c.fill({0, 0, map_w, map_h}, kPreviewFarmland);

    // Areas in the file's order, each with a darker edge.
    for (const LayoutArea& a : layout.areas) {
        const std::vector<Point> pts = to_pixels(m, a.outline);
        const Colour colour = preview_colour(a.kind);
        fill_outline(c, pts, colour);
        const Colour edge = mix(colour, kAreaEdgeShade, 30);
        for (std::size_t i = 0, j = pts.size() - 1; i < pts.size(); j = i++) {
            c.line(pts[j].x, pts[j].y, pts[i].x, pts[i].y, edge);
        }
    }
    // Lines over every area: rivers, then roads, then railways on top.
    for (const LineKind kind : {LineKind::River, LineKind::Road, LineKind::Railway}) {
        for (const LayoutLine& l : layout.lines) {
            if (l.kind != kind) {
                continue;
            }
            const std::vector<Point> pts = to_pixels(m, l.points);
            // At least 2 px for rivers and railways, so they read at any scale.
            const float wpx = std::max(kind == LineKind::Road ? 1.0f : 2.0f,
                                       static_cast<float>(l.width_u) / static_cast<float>(u));
            for (std::size_t i = 1; i < pts.size(); ++i) {
                thick_line(c, pts[i - 1], pts[i], wpx, preview_colour(kind));
            }
            if (kind == LineKind::Railway) {
                // Ties across the track every few pixels, so it reads as a railway.
                for (std::size_t i = 1; i < pts.size(); ++i) {
                    const float dx = pts[i].x - pts[i - 1].x;
                    const float dy = pts[i].y - pts[i - 1].y;
                    const float len = std::sqrt(dx * dx + dy * dy);
                    if (len < 1.0f) {
                        continue;
                    }
                    const float nx = -dy / len * 3.0f;
                    const float ny = dx / len * 3.0f;
                    for (float t = 0.0f; t <= len; t += 6.0f) {
                        const float px = pts[i - 1].x + dx * t / len;
                        const float py = pts[i - 1].y + dy * t / len;
                        c.line(px - nx, py - ny, px + nx, py + ny, kPreviewRailway);
                    }
                }
            }
        }
    }
    // The mile grid, the margin's wash, the battle area and the front.
    for (int gx = (layout.covers.x0 / kMileU) * kMileU; gx <= layout.covers.x1; gx += kMileU) {
        const float x = m.fx(gx);
        if (x >= 0.0f && x < static_cast<float>(map_w)) {
            c.fill({static_cast<int>(x), 0, 1, map_h}, kGrid);
        }
    }
    for (int gy = (layout.covers.y0 / kMileU) * kMileU; gy <= layout.covers.y1; gy += kMileU) {
        const float y = m.fy(gy);
        if (y >= 0.0f && y < static_cast<float>(map_h)) {
            c.fill({0, static_cast<int>(y), map_w, 1}, kGrid);
        }
    }
    const int bx0 = static_cast<int>(std::lround(m.fx(0)));
    const int bx1 = static_cast<int>(std::lround(m.fx(kMapWidthU)));
    const int by0 = static_cast<int>(std::lround(m.fy(kMapDepthU)));
    const int by1 = static_cast<int>(std::lround(m.fy(0)));
    for (int y = 0; y < map_h; ++y) {
        for (int x = 0; x < map_w; ++x) {
            if (x < bx0 || x >= bx1 || y < by0 || y >= by1) {
                c.set(x, y, kWash);
            }
        }
    }
    c.frame({bx0 - 1, by0 - 1, bx1 - bx0 + 2, by1 - by0 + 2}, kPreviewBattleEdge);
    c.frame({bx0 - 2, by0 - 2, bx1 - bx0 + 4, by1 - by0 + 4}, kPreviewBattleEdge);
    const int fy = static_cast<int>(std::lround(m.fy(kFrontU)));
    for (int x = bx0; x < bx1; ++x) {
        if ((x - bx0) % 12 < 8) {
            c.fill({x, fy - 1, 1, 3}, kPreviewFront);
        }
    }
    label(c, bx0 + 4, fy - 16, "FRONT", kPreviewFront, kTextHalo);

    // Sites over everything, then the names.
    for (const LayoutSite& s : layout.sites) {
        site_marker(c, m, s);
    }
    for (const LayoutArea& a : layout.areas) {
        if (a.name.empty()) {
            continue;
        }
        float sx = 0.0f;
        float sy = 0.0f;
        for (const LayoutPoint& p : a.outline) {
            sx += m.fx(p.x);
            sy += m.fy(p.y);
        }
        const float n = static_cast<float>(a.outline.size());
        label_centred(c, sx / n, static_cast<int>(std::lround(sy / n)) - 5, a.name);
    }
    for (const LayoutLine& l : layout.lines) {
        if (l.name.empty()) {
            continue;
        }
        // Halfway along the line, which is rarely a town it joins.
        const std::vector<Point> pts = to_pixels(m, l.points);
        float total = 0.0f;
        for (std::size_t i = 1; i < pts.size(); ++i) {
            total += std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
        }
        Point mid = pts.front();
        float left = total * 0.5f;
        for (std::size_t i = 1; i < pts.size(); ++i) {
            const float seg = std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
            if (seg >= left && seg > 0.0f) {
                mid = {pts[i - 1].x + (pts[i].x - pts[i - 1].x) * left / seg,
                       pts[i - 1].y + (pts[i].y - pts[i - 1].y) * left / seg};
                break;
            }
            left -= seg;
        }
        label(c, static_cast<int>(std::lround(mid.x)) + 6, static_cast<int>(std::lround(mid.y)) - 5,
              l.name, kTextInk, kTextHalo);
    }
    for (const LayoutSite& s : layout.sites) {
        label(c, static_cast<int>(std::lround(m.fx(s.at.x))) + 10,
              static_cast<int>(std::lround(m.fy(s.at.y))) - 5, s.name, preview_colour(s.side),
              kTextHalo);
    }
    legend(c, layout, map_w, u);
    return c;
}

} // namespace wof
