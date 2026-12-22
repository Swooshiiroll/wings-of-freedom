#include "core/insignia.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <utility>

namespace wof::insignia {
namespace {

constexpr float kPi = std::numbers::pi_v<float>;
using Poly = std::vector<Point>;

// =================================================================================================
// Shapes, in a mark's own plane
// =================================================================================================

// Twice the signed area of the triangle o, p, q: positive when it turns anticlockwise.
[[nodiscard]] float cross(Point o, Point p, Point q) noexcept {
    return (p.a - o.a) * (q.b - o.b) - (p.b - o.b) * (q.a - o.a);
}

[[nodiscard]] float area(const Poly& p) noexcept {
    float s = 0.0f;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const Point& q = p[i];
        const Point& r = p[(i + 1) % p.size()];
        s += q.a * r.b - r.a * q.b;
    }
    return 0.5f * s;
}

[[nodiscard]] Point centroid(const Poly& p) noexcept {
    Point c;
    for (const Point& q : p) {
        c.a += q.a / static_cast<float>(p.size());
        c.b += q.b / static_cast<float>(p.size());
    }
    return c;
}

[[nodiscard]] Poly rect(float a0, float a1, float b0, float b1) {
    return {{a0, b0}, {a1, b0}, {a1, b1}, {a0, b1}};
}

[[nodiscard]] Point polar(Point c, float r, float t) noexcept {
    return {c.a + r * std::cos(t), c.b + r * std::sin(t)};
}

// A disc `d` u across centred on c, as a regular polygon of the disc's area: 8 to 16 corners by its
// size, round enough at any scale from the sprite's few pixels to a close-up (16 px per u).
[[nodiscard]] Poly disc(float d, Point c = {}) {
    const int even = static_cast<int>(std::lround(d * 2.0f)) * 2;
    const int sides = std::clamp(even, 8, 16);
    const float n = static_cast<float>(sides);
    const float r = 0.5f * d * std::sqrt(2.0f * kPi / (n * std::sin(2.0f * kPi / n)));
    Poly p;
    for (int i = 0; i < sides; ++i) {
        p.push_back(polar(c, r, 2.0f * kPi * (static_cast<float>(i) + 0.5f) / n));
    }
    return p;
}

// Drops corners that repeat the last or lie on the line through their neighbours.
[[nodiscard]] Poly tidy(const Poly& p) {
    Poly out;
    for (const Point& q : p) {
        if (out.empty() || std::abs(q.a - out.back().a) + std::abs(q.b - out.back().b) > 1e-5f) {
            out.push_back(q);
        }
    }
    while (out.size() > 1 &&
           std::abs(out.front().a - out.back().a) + std::abs(out.front().b - out.back().b) <=
               1e-5f) {
        out.pop_back();
    }
    bool dropped = true;
    while (dropped && out.size() > 3) {
        dropped = false;
        for (std::size_t i = 0; i < out.size(); ++i) {
            const Point& prev = out[(i + out.size() - 1) % out.size()];
            const Point& next = out[(i + 1) % out.size()];
            if (std::abs(cross(prev, out[i], next)) < 1e-7f) {
                out.erase(out.begin() + static_cast<std::ptrdiff_t>(i));
                dropped = true;
                break;
            }
        }
    }
    return out;
}

// The part of the convex `p` inside the convex `window` (Sutherland-Hodgman); empty if none.
[[nodiscard]] Poly clip(Poly p, const Poly& window) {
    const float turn = area(window) >= 0.0f ? 1.0f : -1.0f;
    for (std::size_t e = 0; e < window.size() && p.size() >= 3; ++e) {
        const Point s = window[e];
        const Point f = window[(e + 1) % window.size()];
        Poly next;
        next.reserve(p.size() + 2);
        for (std::size_t i = 0; i < p.size(); ++i) {
            const Point cur = p[i];
            const Point nxt = p[(i + 1) % p.size()];
            const float dc = turn * cross(s, f, cur);
            const float dn = turn * cross(s, f, nxt);
            if (dc >= 0.0f) {
                next.push_back(cur);
            }
            if ((dc >= 0.0f) != (dn >= 0.0f)) {
                const float t = dc / (dc - dn);
                next.push_back({cur.a + (nxt.a - cur.a) * t, cur.b + (nxt.b - cur.b) * t});
            }
        }
        p = std::move(next);
    }
    return p.size() >= 3 ? p : Poly{};
}

void add(Mark& m, Poly p, Rgb8 colour, int layer) {
    m.pieces.push_back({std::move(p), colour, layer});
}

// A plus centred on (0, 0), its arms `half_w` either side of its middle lines and `half_l` long,
// as three pieces that don't overlap (the across arm whole, the up arm above and below it).
void plus(Mark& m, float half_w, float half_l, Rgb8 colour, int layer) {
    add(m, rect(-half_l, half_l, -half_w, half_w), colour, layer);
    add(m, rect(-half_w, half_w, half_w, half_l), colour, layer);
    add(m, rect(-half_w, half_w, -half_l, -half_w), colour, layer);
}

// A bar from p to q, `width` across, run on past both ends by `over`.
[[nodiscard]] Poly bar(Point p, Point q, float width, float over) {
    const float len = std::hypot(q.a - p.a, q.b - p.b);
    const float da = (q.a - p.a) / len;
    const float db = (q.b - p.b) / len;
    const float ha = -db * width * 0.5f;
    const float hb = da * width * 0.5f;
    const Point s{p.a - da * over, p.b - db * over};
    const Point e{q.a + da * over, q.b + db * over};
    return {{s.a + ha, s.b + hb}, {e.a + ha, e.b + hb}, {e.a - ha, e.b - hb}, {s.a - ha, s.b - hb}};
}

// =================================================================================================
// The surface under a mark
// =================================================================================================

// The canopy glass and the pilot's head: never a surface for a mark.
constexpr Rgb8 kGlass = kCanopyGlassColour;
constexpr Rgb8 kLeather = kPilotColour;

// The faces of a block, as core/raster.cpp draws them (each split along its first diagonal).
constexpr std::array<std::array<std::size_t, 4>, 6> kFaces{{
    {{0, 1, 2, 3}},
    {{4, 5, 6, 7}},
    {{0, 1, 5, 4}},
    {{1, 2, 6, 5}},
    {{2, 3, 7, 6}},
    {{3, 0, 4, 7}},
}};

// A face turned less toward the surface's outside than this (the cosine) isn't part of it: a
// wing's leading edge, a fuselage's top seen from the side.
constexpr float kFacing = 0.25f;
// The surface is looked for this far either side of where the insignia's place says it is, and
// then a mark lies on what's within this of the surface at its middle (so not on a strut, a gun
// or the far side).
constexpr float kFind = 1.0f;
constexpr float kWindow = 0.5f;
// A piece of a mark is left off where something else of the surface stands this much over it all
// round (it would be hidden under it).
constexpr float kCovered = 0.005f;
// Pieces smaller than this (u squared) are left off.
constexpr float kMinArea = 2e-4f;
// Paint standing up to this far over the structure is a coat on it; further, it's something on it
// (an exhaust, a rack), which a mark doesn't climb over.
constexpr float kMaxCoat = 0.2f;
// A coat's thickness under a mark is measured at (kCoatGrid + 1) squared points across where they
// meet.
constexpr int kCoatGrid = 6;

// A mark's plates: the lowest layer's outer face this far proud of the surface, each layer this
// much more, the inner face this far inside the surface.
constexpr float kProud = 0.02f;
constexpr float kStep = 0.012f;
constexpr float kSink = 0.01f;
// A one-face fin mark (FinFace) is a slab through the fin, on its middle line as the fin is: its
// seen face this far proud of the fin a layer (from kFaceStep), over the coats; its other face
// buried kFaceBury inside the fin's far face (its structure, whatever the coats or the layer).
constexpr float kFaceStep = 0.0015f;
constexpr float kFaceBury = 0.005f;
constexpr float kFaceInset = 0.03f; // the buried face this much smaller all round
constexpr float kFaceEdge = 0.005f; // and the seen face this much (a 200th of a pixel)

[[nodiscard]] Vec3 sub(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] Vec3 cross3(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
[[nodiscard]] float dot3(Vec3 a, Vec3 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// How a surface is seen: its kind and side (-1 the left; a Fin's is 1).
struct Frame {
    Surface on = Surface::Side;
    float side = 1.0f;
};

[[nodiscard]] bool on_wing(const Frame& f) noexcept {
    return f.on == Surface::WingTop || f.on == Surface::WingUnder;
}

// A model point in a surface's own terms: where on it (a, b) and how far out (h).
struct Uvh {
    Point at;
    float h = 0.0f;
};
[[nodiscard]] Uvh to_frame(Vec3 p, const Frame& f) noexcept {
    switch (f.on) {
    case Surface::WingTop:
        return {{p.x, p.y}, p.z};
    case Surface::WingUnder:
        return {{p.x, p.y}, -p.z};
    default:
        return {{p.y, p.z}, f.side * p.x};
    }
}
[[nodiscard]] Vec3 to_model(Point p, float h, const Frame& f) noexcept {
    switch (f.on) {
    case Surface::WingTop:
        return {p.a, p.b, h};
    case Surface::WingUnder:
        return {p.a, p.b, -h};
    default:
        return {f.side * h, p.a, p.b};
    }
}
[[nodiscard]] Vec3 outward(const Frame& f) noexcept {
    switch (f.on) {
    case Surface::WingTop:
        return {0.0f, 0.0f, 1.0f};
    case Surface::WingUnder:
        return {0.0f, 0.0f, -1.0f};
    default:
        return {f.side, 0.0f, 0.0f};
    }
}

struct Bounds {
    Vec3 lo{};
    Vec3 hi{};
};
[[nodiscard]] Bounds bounds_of(const Block& b) noexcept {
    Bounds k{b.corners[0], b.corners[0]};
    for (const Vec3& c : b.corners) {
        k.lo = {std::min(k.lo.x, c.x), std::min(k.lo.y, c.y), std::min(k.lo.z, c.z)};
        k.hi = {std::max(k.hi.x, c.x), std::max(k.hi.y, c.y), std::max(k.hi.z, c.z)};
    }
    return k;
}

// Whether a block is part of a surface: its structure and the paint on it (the coats, which may
// be all there is of a body's lower half), never the glass, the pilot, a strut or a tail wheel.
[[nodiscard]] bool skin(const Block& b, const Frame& f) noexcept {
    if (b.colour == kGlass || b.colour == kLeather) {
        return false;
    }
    const Bounds k = bounds_of(b);
    const float wide = k.hi.x - k.lo.x;
    const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
    switch (f.on) {
    case Surface::WingTop:
    case Surface::WingUnder: {
        // That side's wing, but not the struts standing on it (taller than they're long or
        // wide, as core/wreck's are told).
        const float tall = k.hi.z - k.lo.z;
        const bool strut = tall > 1.2f && tall > 1.5f * std::max(wide, k.hi.y - k.lo.y);
        return b.part == (f.side < 0.0f ? Part::LeftWing : Part::RightWing) && !strut;
    }
    case Surface::Side:
        return !wing && b.part != Part::Cockpit;
    case Surface::Fin:
    case Surface::FinFace:
        // The blades on the middle line: thinner than the tail cone and the tailplane, thicker
        // than a tail wheel or skid.
        return b.part == Part::Tail && std::abs(k.lo.x + k.hi.x) < 0.02f && wide >= 0.3f &&
               wide <= 0.8f;
    case Surface::OuterFin:
        return b.part == Part::Tail && wide <= 0.8f &&
               (f.side > 0.0f ? k.lo.x >= 3.0f : k.hi.x <= -3.0f);
    }
    return false;
}

// One flat piece of a surface: a face of a block (or half of one that isn't flat), seen along the
// surface's outward direction, its height a plane over it.
struct Facet {
    std::array<Point, 4> corner{};
    std::size_t n = 3;
    float turn = 1.0f; // 1 when its corners go round anticlockwise
    float h0 = 0.0f;   // height = h0 + ha * a + hb * b
    float ha = 0.0f;
    float hb = 0.0f;
    Point lo;
    Point hi;
    float low = 0.0f; // its lowest and highest heights
    float high = 0.0f;
    Part part = Part::Fuselage;
    Part mount = Part::Fuselage;
    bool paint = false; // a paint block's
    float blade = 0.0f; // a middle-line fin blade's width (Block::blade)

    [[nodiscard]] float height(Point p) const noexcept { return h0 + ha * p.a + hb * p.b; }
    [[nodiscard]] Poly outline() const {
        return {corner.begin(), corner.begin() + static_cast<std::ptrdiff_t>(n)};
    }
    // Whether p is on it (its edges count).
    [[nodiscard]] bool holds(Point p) const noexcept {
        constexpr float kEdge = 1e-4f;
        if (p.a < lo.a - kEdge || p.a > hi.a + kEdge || p.b < lo.b - kEdge || p.b > hi.b + kEdge) {
            return false;
        }
        for (std::size_t i = 0; i < n; ++i) {
            const Point& s = corner[i];
            const Point& e = corner[(i + 1) % n];
            const float len = std::hypot(e.a - s.a, e.b - s.b);
            if (len > 1e-6f && turn * cross(s, e, p) < -kEdge * len) {
                return false;
            }
        }
        return true;
    }
};

// Adds the facet through `c` (three or four model points, going round) if it faces out.
void add_facet(std::vector<Facet>& out, const std::array<Vec3, 4>& c, std::size_t n, Vec3 block_mid,
               const Block& b, const Frame& f) {
    // Its normal by Newell's method, sound when two corners coincide (a three-cornered face
    // given as four).
    Vec3 normal{};
    Vec3 mid{};
    for (std::size_t i = 0; i < n; ++i) {
        const Vec3& p = c[i];
        const Vec3& q = c[(i + 1) % n];
        normal = {normal.x + (p.y - q.y) * (p.z + q.z), normal.y + (p.z - q.z) * (p.x + q.x),
                  normal.z + (p.x - q.x) * (p.y + q.y)};
        mid = {mid.x + p.x / static_cast<float>(n), mid.y + p.y / static_cast<float>(n),
               mid.z + p.z / static_cast<float>(n)};
    }
    if (dot3(normal, sub(mid, block_mid)) < 0.0f) {
        normal = {-normal.x, -normal.y, -normal.z};
    }
    const float len = std::sqrt(dot3(normal, normal));
    if (len < 1e-8f || dot3(normal, outward(f)) < kFacing * len) {
        return;
    }
    Facet k;
    k.n = n;
    std::array<float, 4> h{};
    for (std::size_t i = 0; i < n; ++i) {
        const Uvh u = to_frame(c[i], f);
        k.corner[i] = u.at;
        h[i] = u.h;
    }
    const Poly ring = k.outline();
    const float a2 = area(ring);
    if (std::abs(a2) < 1e-6f) {
        return; // edge-on
    }
    k.turn = a2 > 0.0f ? 1.0f : -1.0f;
    // The plane through the three corners that span the most (any two may coincide).
    constexpr std::array<std::array<std::size_t, 3>, 4> kThrees{
        {{{0, 1, 2}}, {{0, 1, 3}}, {{0, 2, 3}}, {{1, 2, 3}}}};
    float det = 0.0f;
    std::array<std::size_t, 3> t{0, 1, 2};
    for (const auto& three : kThrees) {
        if (three[2] >= n) {
            continue;
        }
        const Point a = k.corner[three[0]];
        const Point e = k.corner[three[1]];
        const Point g = k.corner[three[2]];
        const float d = (e.a - a.a) * (g.b - a.b) - (e.b - a.b) * (g.a - a.a);
        if (std::abs(d) > std::abs(det)) {
            det = d;
            t = three;
        }
    }
    if (std::abs(det) < 1e-8f) {
        return;
    }
    const Point p0 = k.corner[t[0]];
    const Point p1 = k.corner[t[1]];
    const Point p2 = k.corner[t[2]];
    const float h0 = h[t[0]];
    const float h1 = h[t[1]];
    const float h2 = h[t[2]];
    k.ha = ((h1 - h0) * (p2.b - p0.b) - (p1.b - p0.b) * (h2 - h0)) / det;
    k.hb = ((p1.a - p0.a) * (h2 - h0) - (h1 - h0) * (p2.a - p0.a)) / det;
    k.h0 = h0 - k.ha * p0.a - k.hb * p0.b;
    k.lo = k.corner[0];
    k.hi = k.corner[0];
    k.low = h[0];
    k.high = h[0];
    for (std::size_t i = 1; i < n; ++i) {
        k.lo = {std::min(k.lo.a, k.corner[i].a), std::min(k.lo.b, k.corner[i].b)};
        k.hi = {std::max(k.hi.a, k.corner[i].a), std::max(k.hi.b, k.corner[i].b)};
        k.low = std::min(k.low, h[i]);
        k.high = std::max(k.high, h[i]);
    }
    k.part = b.part;
    k.mount = b.mount;
    k.paint = b.detail;
    if (f.on == Surface::Fin || f.on == Surface::FinFace) {
        const Bounds e = bounds_of(b);
        if (std::abs(e.lo.x + e.hi.x) < 1e-5f) { // a blade centred on the middle line
            k.blade = e.hi.x - e.lo.x;
        }
    }
    out.push_back(k);
}

// Every facet of the surface that could lie under a mark within (lo, hi).
[[nodiscard]] std::vector<Facet> facets_of(const std::vector<Block>& base, const Frame& f, Point lo,
                                           Point hi) {
    std::vector<Facet> out;
    for (const Block& b : base) {
        if (!skin(b, f)) {
            continue;
        }
        std::array<Uvh, 8> uvh{};
        Point blo{1e9f, 1e9f};
        Point bhi{-1e9f, -1e9f};
        Vec3 mid{};
        for (std::size_t i = 0; i < 8; ++i) {
            uvh[i] = to_frame(b.corners[i], f);
            blo = {std::min(blo.a, uvh[i].at.a), std::min(blo.b, uvh[i].at.b)};
            bhi = {std::max(bhi.a, uvh[i].at.a), std::max(bhi.b, uvh[i].at.b)};
            mid = {mid.x + b.corners[i].x / 8.0f, mid.y + b.corners[i].y / 8.0f,
                   mid.z + b.corners[i].z / 8.0f};
        }
        if (bhi.a < lo.a || blo.a > hi.a || bhi.b < lo.b || blo.b > hi.b) {
            continue;
        }
        for (const auto& face : kFaces) {
            const std::array<Vec3, 4> c{b.corners[face[0]], b.corners[face[1]], b.corners[face[2]],
                                        b.corners[face[3]]};
            // A flat face whose outline is convex is one facet; otherwise its two triangles, as
            // the baker draws them.
            const Vec3 n = cross3(sub(c[1], c[0]), sub(c[2], c[0]));
            const float nl = std::sqrt(dot3(n, n));
            const bool flat = nl > 1e-8f && std::abs(dot3(sub(c[3], c[0]), n)) < 1e-4f * nl;
            bool convex = flat;
            if (flat) {
                std::array<Point, 4> q{};
                for (std::size_t i = 0; i < 4; ++i) {
                    q[i] = to_frame(c[i], f).at;
                }
                float sign = 0.0f;
                for (std::size_t i = 0; i < 4 && convex; ++i) {
                    const float t = cross(q[i], q[(i + 1) % 4], q[(i + 2) % 4]);
                    if (std::abs(t) < 1e-7f) {
                        continue;
                    }
                    if (sign == 0.0f) {
                        sign = t;
                    } else if ((t > 0.0f) != (sign > 0.0f)) {
                        convex = false;
                    }
                }
            }
            if (convex) {
                add_facet(out, c, 4, mid, b, f);
            } else {
                add_facet(out, {c[0], c[1], c[2], c[2]}, 3, mid, b, f);
                add_facet(out, {c[0], c[2], c[3], c[3]}, 3, mid, b, f);
            }
        }
    }
    return out;
}

// The outermost surface at p among `facets` with heights in [lo, hi]; -infinity if none.
[[nodiscard]] float outermost(const std::vector<Facet>& facets, Point p, float lo,
                              float hi) noexcept {
    float best = -std::numeric_limits<float>::infinity();
    for (const Facet& k : facets) {
        if (k.high < lo || k.low > hi || !k.holds(p)) {
            continue;
        }
        const float h = k.height(p);
        if (h >= lo && h <= hi) {
            best = std::max(best, h);
        }
    }
    return best;
}

// Whether the piece `q` on facet `on` is hidden all over by something of the surface over it.
[[nodiscard]] bool buried(const Poly& q, const Facet& on, const std::vector<Facet>& facets,
                          float lo, float hi) {
    const Point c = centroid(q);
    std::vector<Point> samples{c};
    for (const Point& p : q) {
        samples.push_back({p.a + (c.a - p.a) * 0.25f, p.b + (c.b - p.b) * 0.25f});
    }
    for (const Point& s : samples) {
        if (on.height(s) >= outermost(facets, s, lo, hi) - kCovered) {
            return false;
        }
    }
    return true;
}

// A convex outline as four-cornered pieces (a three-cornered one with its last corner twice): the
// strips between its corners' `a`, each a trapezoid, so a disc's plates meet in parallel lines.
[[nodiscard]] std::vector<std::array<Point, 4>> strips(const Poly& q) {
    if (q.size() <= 4) {
        return {{q[0], q[1], q[2], q[q.size() - 1]}};
    }
    std::vector<float> cuts;
    for (const Point& p : q) {
        cuts.push_back(p.a);
    }
    std::sort(cuts.begin(), cuts.end());
    std::vector<std::array<Point, 4>> out;
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
        if (cuts[i + 1] - cuts[i] < 1e-4f) {
            continue;
        }
        constexpr float kFar = 1e4f;
        const Poly s = tidy(clip(q, rect(cuts[i], cuts[i + 1], -kFar, kFar)));
        if (s.size() == 3 || s.size() == 4) {
            out.push_back({s[0], s[1], s[2], s[s.size() - 1]});
        } else {
            for (std::size_t j = 1; j + 1 < s.size(); j += 2) {
                out.push_back({s[0], s[j], s[j + 1], s[std::min(j + 2, s.size() - 1)]});
            }
        }
    }
    return out;
}

// Whether the edge from `s` to `e` lies on the surface's outline: along one of facet `on`'s edges,
// with nothing of `surface` just beyond it (for a fin, its top, back or foot, not where it meets
// the fin's next block).
[[nodiscard]] bool along_outline(Point s, Point e, const Facet& on,
                                 const std::vector<Facet>& surface) noexcept {
    constexpr float kOnEdge = 1e-4f;
    constexpr float kBeyond = 0.01f; // how far past the edge the surface is looked for
    if (std::hypot(e.a - s.a, e.b - s.b) < kOnEdge) {
        return false; // a three-cornered piece's last corner, given twice
    }
    const Poly ring = on.outline();
    const auto on_edge = [](Point p, Point a, Point b) {
        const float len = std::hypot(b.a - a.a, b.b - a.b);
        if (len < 1e-6f || std::abs(cross(a, b, p)) > kOnEdge * len) {
            return false;
        }
        const float t = ((p.a - a.a) * (b.a - a.a) + (p.b - a.b) * (b.b - a.b)) / (len * len);
        return t >= -kOnEdge && t <= 1.0f + kOnEdge;
    };
    for (std::size_t i = 0; i < ring.size(); ++i) {
        const Point& a = ring[i];
        const Point& b = ring[(i + 1) % ring.size()];
        if (!on_edge(s, a, b) || !on_edge(e, a, b)) {
            continue;
        }
        // Just outside the facet across that edge (its inside is to the left going round
        // anticlockwise): the outline only if no other facet of the surface is there.
        const float len = std::hypot(b.a - a.a, b.b - a.b);
        const Point out{on.turn * (b.b - a.b) / len, -on.turn * (b.a - a.a) / len};
        const Point beyond{0.5f * (s.a + e.a) + kBeyond * out.a,
                           0.5f * (s.b + e.b) + kBeyond * out.b};
        return std::none_of(surface.begin(), surface.end(),
                            [&](const Facet& k) { return &k != &on && k.holds(beyond); });
    }
    return false;
}

// Lays `q` (a piece cut to facet `on`, one of `surface`'s) as plates, `lift` over the facet (the
// coats of paint on it).
void emit(std::vector<Block>& out, const Poly& q, const Facet& on,
          const std::vector<Facet>& surface, const Frame& f, const Piece& piece, float lift) {
    const float layer = static_cast<float>(piece.layer);
    const float off = lift + kProud + kStep * layer;
    const float face = lift + kFaceStep * (layer + 1.0f);
    for (const std::array<Point, 4>& quad : strips(q)) {
        Point mid;
        for (const Point& p : quad) {
            mid = {mid.a + 0.25f * p.a, mid.b + 0.25f * p.b};
        }
        Block k;
        for (std::size_t j = 0; j < 4; ++j) {
            const Point p = quad[j];
            const float h = on.height(p);
            switch (f.on) {
            case Surface::Fin:
                // A slab through the fin, both faces at once, on the middle line as the fin is;
                // the baker nudges it as it nudges its blade (Block::blade, centre_sliver).
                k.corners[j] = {-(h + off), p.a, p.b};
                k.corners[j + 4] = {h + off, p.a, p.b};
                break;
            case Surface::FinFace: {
                // Its buried face a little smaller all round, and its seen face a hair, so no
                // edge of it reaches the fin's outline, to show on the other side.
                const float d = std::hypot(mid.a - p.a, mid.b - p.b);
                const auto toward = [&](float by) {
                    const float t = d > 1e-6f ? std::min(by, 0.5f * d) / d : 0.0f;
                    return Point{p.a + (mid.a - p.a) * t, p.b + (mid.b - p.b) * t};
                };
                const Point s = toward(kFaceInset);
                const Point o = toward(kFaceEdge);
                k.corners[j] = {-f.side * (on.height(s) - kFaceBury), s.a, s.b};
                k.corners[j + 4] = {f.side * (on.height(o) + face), o.a, o.b};
                break;
            }
            default:
                k.corners[j] = to_model(p, h - kSink, f);
                k.corners[j + 4] = to_model(p, h + off, f);
                break;
            }
        }
        k.colour = piece.colour;
        k.part = on.part;
        k.mount = on.mount;
        k.detail = true;
        k.plate = true;
        // A mark through the fin keeps the edges it shares with the fin's outline: its paint over
        // the fin's top and back. Its edges inside the outline stay off, as every other plate's.
        if (f.on == Surface::Fin) {
            for (std::size_t j = 0; j < 4; ++j) {
                if (along_outline(quad[j], quad[(j + 1) % 4], on, surface)) {
                    k.edges = static_cast<std::uint8_t>(k.edges | (1u << j));
                }
            }
        }
        k.blade = on.blade;
        out.push_back(k);
    }
}

// Lays `mark` with its (0, 0) at `anchor` on the surface `f` of `base`, adding its plates to
// `out`; `ref` is about how far out the surface is there. Returns how many plates it laid.
int place(std::vector<Block>& out, const std::vector<Block>& base, const Mark& mark, const Frame& f,
          Point anchor, float ref) {
    if (mark.pieces.empty()) {
        return 0;
    }
    std::vector<Poly> polys;
    Point lo{1e9f, 1e9f};
    Point hi{-1e9f, -1e9f};
    for (const Piece& piece : mark.pieces) {
        Poly p;
        for (const Point& q : piece.outline) {
            p.push_back({anchor.a + q.a, anchor.b + q.b});
            lo = {std::min(lo.a, p.back().a), std::min(lo.b, p.back().b)};
            hi = {std::max(hi.a, p.back().a), std::max(hi.b, p.back().b)};
        }
        polys.push_back(std::move(p));
    }
    const std::vector<Facet> all = facets_of(base, f, lo, hi);
    // The surface's height at the mark: under its middle, or else under the first of its pieces
    // that's on it.
    std::vector<Point> probes{{(lo.a + hi.a) * 0.5f, (lo.b + hi.b) * 0.5f}, anchor};
    for (const Poly& p : polys) {
        probes.push_back(centroid(p));
    }
    float at = -std::numeric_limits<float>::infinity();
    for (const Point& p : probes) {
        at = outermost(all, p, ref - kFind, ref + kFind);
        if (std::isfinite(at)) {
            break;
        }
    }
    if (!std::isfinite(at)) {
        return 0;
    }
    const float w_lo = at - kWindow;
    const float w_hi = at + kWindow;
    // The surface: the structure, and paint with no structure behind it (a body's lower coat, its
    // structure being the upper). Paint lying over the structure (a camouflage patch, an
    // underside's plate, a mottle, a squadron's decking) is a coat: the whole mark is lifted over
    // the thickest coat under it, so it lies smooth, split only where the structure is.
    std::vector<Facet> structure;
    for (const Facet& k : all) {
        if (!k.paint && k.high >= w_lo && k.low <= w_hi) {
            structure.push_back(k);
        }
    }
    std::vector<Facet> near = structure;
    float lift = 0.0f;
    for (const Facet& k : all) {
        if (!k.paint || k.high < w_lo || k.low > w_hi) {
            continue;
        }
        if (!std::isfinite(outermost(structure, centroid(k.outline()), w_lo, w_hi))) {
            near.push_back(k);
            continue;
        }
        // How thick the coat is under the mark: measured on a grid across where the two meet, not
        // at the coat's middle. A coat needn't be even (a decking that tapers apart from the
        // fuselage under it): lifted by its middle's thickness, the Fury's Ace roundel sank under
        // its yellow decking, the blue ring hidden and the white over it (#329).
        const Point olo{std::max(k.lo.a, lo.a), std::max(k.lo.b, lo.b)};
        const Point ohi{std::min(k.hi.a, hi.a), std::min(k.hi.b, hi.b)};
        if (olo.a > ohi.a || olo.b > ohi.b) {
            continue;
        }
        // The grid, and the corners of the coat cut to the mark's box, so a narrow coat lying
        // between the grid's points is measured too.
        std::vector<Point> at_points = tidy(clip(k.outline(), rect(lo.a, hi.a, lo.b, hi.b)));
        for (int i = 0; i <= kCoatGrid; ++i) {
            for (int j = 0; j <= kCoatGrid; ++j) {
                constexpr auto kSteps = static_cast<float>(kCoatGrid);
                const Point p{olo.a + (ohi.a - olo.a) * static_cast<float>(i) / kSteps,
                              olo.b + (ohi.b - olo.b) * static_cast<float>(j) / kSteps};
                if (k.holds(p)) {
                    at_points.push_back(p);
                }
            }
        }
        for (const Point& p : at_points) {
            const float under = outermost(structure, p, w_lo, w_hi);
            const float h = k.height(p);
            if (std::isfinite(under) && h > under && h <= under + kMaxCoat) {
                lift = std::max(lift, h - under);
            }
        }
    }
    int laid = 0;
    for (std::size_t i = 0; i < polys.size(); ++i) {
        const Poly& p = polys[i];
        Point plo = p.front();
        Point phi = p.front();
        for (const Point& q : p) {
            plo = {std::min(plo.a, q.a), std::min(plo.b, q.b)};
            phi = {std::max(phi.a, q.a), std::max(phi.b, q.b)};
        }
        for (const Facet& k : near) {
            if (k.hi.a < plo.a || k.lo.a > phi.a || k.hi.b < plo.b || k.lo.b > phi.b) {
                continue;
            }
            const Poly q = tidy(clip(p, k.outline()));
            if (q.size() < 3 || std::abs(area(q)) < kMinArea) {
                continue;
            }
            const float hc = k.height(centroid(q));
            if (hc < w_lo || hc > w_hi || buried(q, k, near, w_lo, w_hi)) {
                continue;
            }
            const std::size_t before = out.size();
            emit(out, q, k, near, f, mark.pieces[i], lift);
            laid += static_cast<int>(out.size() - before);
        }
    }
    return laid;
}

// =================================================================================================
// Each plane's insignia (insignia\{us,de,uk}.md and the owner's decisions on #294, 2026-12-09)
// =================================================================================================

Insignia put(Mark m, Surface on, Sides sides, float x, float y, float z) {
    return {std::move(m), on, sides, {x, y, z}};
}

// The odd number of stripes nearest `height` / 0.8 u (red at the top and the bottom).
[[nodiscard]] int coarse_stripes(float height) noexcept {
    const int n = static_cast<int>(std::lround(height / 0.8f));
    return n % 2 == 1 ? n : (height / 0.8f > static_cast<float>(n) ? n + 1 : std::max(1, n - 1));
}

// ---- The US (insignia\us.md) ----

// The pre-war Army set (type A): stars on the top of both wings and under both wings near the
// tips (a biplane's upper and lower), none on the fuselage, and the rudder stripes.
struct UsPreWar {
    Vec3 top;
    Vec3 under;
    float d = 36.0f; // the blue disc, in inches
    float hinge = 0.0f;
    float blue_back = 0.0f; // the blue band's back edge
    float z0 = 0.0f;        // the rudder's bottom and top
    float z1 = 0.0f;
};
InsigniaSet us_prewar(const UsPreWar& p) {
    InsigniaSet s;
    s.push_back(
        put(us_star(Star::A, in(p.d)), Surface::WingTop, Sides::Both, p.top.x, p.top.y, p.top.z));
    s.push_back(put(us_star(Star::A, in(p.d)), Surface::WingUnder, Sides::Both, p.under.x,
                    p.under.y, p.under.z));
    const float height = p.z1 - p.z0;
    s.push_back(put(us_army_rudder(p.hinge - p.blue_back, height, coarse_stripes(height)),
                    Surface::Fin, Sides::Both, 0.0f, p.hinge, p.z0));
    return s;
}

// The 1941-45 layout (Army from February 1941; Navy from February 1943): both fuselage sides, the
// upper left and the lower right wing.
struct UsLayout {
    float body_y, body_z, body_x, body_d; // the fuselage star's centre, its side, its size (in)
    float wing_x, wing_y, top_z, under_z, wing_d;
};
InsigniaSet us_layout(const UsLayout& p, Star type) {
    InsigniaSet s;
    s.push_back(
        put(us_star(type, in(p.body_d)), Surface::Side, Sides::Both, p.body_x, p.body_y, p.body_z));
    s.push_back(put(us_star(type, in(p.wing_d)), Surface::WingTop, Sides::Left, p.wing_x, p.wing_y,
                    p.top_z));
    s.push_back(put(us_star(type, in(p.wing_d)), Surface::WingUnder, Sides::Right, p.wing_x,
                    p.wing_y, p.under_z));
    return s;
}

InsigniaSet us_plain(ModelId id) {
    switch (id) {
    case ModelId::P12:
        return us_prewar(
            {{9.14f, 2.71f, 3.27f}, {7.73f, 1.15f, -1.09f}, 36.0f, -6.90f, -7.38f, -0.56f, 3.56f});
    case ModelId::P26: // measured on Karlstrom's four-view
        return us_prewar(
            {{8.35f, 3.66f, 0.22f}, {8.35f, 3.66f, -0.32f}, 36.0f, -7.62f, -8.10f, -0.48f, 3.46f});
    case ModelId::P36:
        return us_prewar({{11.96f, 3.62f, 0.05f},
                          {11.96f, 3.62f, -0.40f},
                          36.0f,
                          -9.46f,
                          -10.28f,
                          0.50f,
                          5.05f});
    case ModelId::P40: // the 1941 set, as at Pearl Harbor
        return us_layout({-4.10f, 0.0f, 0.81f, 35.0f, 9.96f, 2.75f, -0.45f, -0.97f, 35.0f},
                         Star::A);
    case ModelId::P40E: // its game year, 1941: the red centre (owner)
        return us_layout({-4.73f, 0.10f, 0.80f, 35.0f, 9.97f, 2.81f, -0.32f, -0.77f, 35.0f},
                         Star::A);
    case ModelId::Wildcat: {
        // The Navy's 1942 layout, the star alone: all four wing places and both fuselage sides
        // (the VF-4 forward star is #290's look, not this).
        InsigniaSet s;
        s.push_back(
            put(us_star(Star::D, in(45.0f)), Surface::Side, Sides::Both, 1.15f, -5.0f, 0.38f));
        s.push_back(
            put(us_star(Star::D, in(50.0f)), Surface::WingTop, Sides::Both, 10.36f, 3.32f, 0.99f));
        s.push_back(put(us_star(Star::D, in(50.0f)), Surface::WingUnder, Sides::Both, 10.36f, 3.32f,
                        0.46f));
        return s;
    }
    case ModelId::P38: {
        // The star alone (no Torch ring, owner): on each boom's outboard side, the upper left and
        // the lower right wing.
        InsigniaSet s;
        s.push_back(
            put(us_star(Star::D, in(25.0f)), Surface::Side, Sides::Both, 7.03f, -1.6f, 0.44f));
        s.push_back(
            put(us_star(Star::D, in(30.0f)), Surface::WingTop, Sides::Left, 15.78f, 3.92f, 1.76f));
        s.push_back(put(us_star(Star::D, in(30.0f)), Surface::WingUnder, Sides::Right, 15.78f,
                        3.92f, 1.29f));
        return s;
    }
    case ModelId::P47:
        return us_layout({-4.44f, -0.25f, 1.29f, 35.0f, 11.01f, 4.15f, -0.11f, -0.53f, 45.0f},
                         Star::F);
    case ModelId::Hellcat:
        return us_layout({-4.24f, -0.71f, 1.13f, 40.0f, 11.62f, 3.79f, 0.20f, -0.45f, 45.0f},
                         Star::F);
    case ModelId::P51B:
        return us_layout({-4.23f, -0.14f, 0.80f, 30.0f, 9.90f, 2.74f, -0.40f, -0.89f, 35.0f},
                         Star::F);
    case ModelId::Corsair:
        return us_layout({-4.10f, 0.64f, 1.0f, 40.0f, 11.13f, 4.08f, -0.67f, -1.40f, 45.0f},
                         Star::F);
    case ModelId::P51D:
        return us_layout({-4.40f, 0.02f, 0.79f, 35.0f, 9.90f, 2.71f, -0.11f, -0.67f, 35.0f},
                         Star::F);
    default:
        return {};
    }
}

// ---- Germany (insignia\de.md) ----

// One cross's place (x the surface's side, a hair proud: the surface is found under it) and `a`.
struct DeCross {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float a = 0.0f;
};
struct DePlaces {
    DeCross body;
    DeCross top;
    DeCross under;
    DeCross fin;
    bool twin_fins = false; // the Bf 110C: the fins' outer faces only
};

// The German types (insignia\de.md, The types).
enum class DeSet : std::uint8_t {
    T2,      // 1935-39: narrow crosses with a thin outline in all six places; the tail flag
    T3,      // 1939-43: wide on the fuselage and underneath, narrow on top, outlined; fin cross
    T3Late,  // late 1943: as T3 without the outline
    T4Early, // 1943-44: upper wings white angles only; the rest black and wide white, no outline
    T4Late,  // late 1944-45: angles only, white (black underneath); the fin cross plain black
};

InsigniaSet de_set(const DePlaces& p, DeSet set, const Mark& tail) {
    Cross body{p.body.a, kWide, kOutline};
    Cross top{p.top.a, kNarrow, kOutlineTop};
    Cross under{p.under.a, kWide, kOutline};
    Cross fin{p.fin.a, kWide, kOutline};
    switch (set) {
    case DeSet::T2:
        body.white = kNarrow;
        under.white = kNarrow;
        break;
    case DeSet::T3:
        break;
    case DeSet::T3Late:
        body.outline = top.outline = under.outline = fin.outline = 0.0f;
        break;
    case DeSet::T4Early:
        body.outline = under.outline = fin.outline = 0.0f;
        top = {p.top.a, kNarrow, 0.0f, false, kDeWhite};
        break;
    case DeSet::T4Late:
        body = {p.body.a, kWide, 0.0f, false, kDeWhite};
        top = {p.top.a, kNarrow, 0.0f, false, kDeWhite};
        under = {p.under.a, kWide, 0.0f, false, kDeBlack};
        fin = {p.fin.a, 0.0f, 0.0f, true, kDeWhite};
        break;
    }
    InsigniaSet s;
    s.push_back(put(balkenkreuz(body), Surface::Side, Sides::Both, p.body.x, p.body.y, p.body.z));
    s.push_back(put(balkenkreuz(top), Surface::WingTop, Sides::Both, p.top.x, p.top.y, p.top.z));
    s.push_back(
        put(balkenkreuz(under), Surface::WingUnder, Sides::Both, p.under.x, p.under.y, p.under.z));
    if (set == DeSet::T2) {
        s.push_back(put(tail, Surface::Fin, Sides::Both, 0.0f, p.fin.y, p.fin.z));
    } else if (p.twin_fins) {
        s.push_back(
            put(balkenkreuz(fin), Surface::OuterFin, Sides::Both, p.fin.x, p.fin.y, p.fin.z));
    } else {
        s.push_back(put(balkenkreuz(fin), Surface::Fin, Sides::Both, 0.0f, p.fin.y, p.fin.z));
    }
    return s;
}

// The pre-war tail flag of a plane whose band runs from z `lo` to `hi`, the disc `disc` u across
// centred on (y, z).
Mark flag_at(float lo, float hi, float z, float disc) {
    return tail_flag(lo - z, hi - z, disc);
}

InsigniaSet de_plain(ModelId id) {
    switch (id) {
    case ModelId::Ar65: {
        // 1933 (T1): the tail flags only; no crosses yet. Port: the red band, the white disc on
        // the hinge and a Balkenkreuz in it; starboard: the black-white-red stripes in the band's
        // place.
        InsigniaSet s;
        s.push_back(put(flag_at(3.25f, 4.55f, 3.90f, 1.1f), Surface::FinFace, Sides::Left, 0.2f,
                        -9.27f, 3.90f));
        s.push_back(put(reich_stripes(3.25f - 3.90f, 4.55f - 3.90f), Surface::FinFace, Sides::Right,
                        0.2f, -9.27f, 3.90f));
        return s;
    }
    case ModelId::He51: // T2, measured on I./JG 132's He 51A-1 of 1935 [P1]
        return de_set({{0.93f, -2.08f, 0.50f, 2.07f},
                       {8.83f, 4.05f, 3.72f, 2.52f},
                       {5.93f, 3.38f, -0.93f, 2.02f},
                       {0.0f, -8.40f, 2.90f, 0.0f}},
                      DeSet::T2, flag_at(2.22f, 3.55f, 2.90f, 1.13f));
    case ModelId::Bf109: {
        // T2, measured on the Dübendorf Bf 109 B [P2]: the band from 14 % up the fin to its top
        // (z 3.95 at the hinge), the disc centred in it (owner).
        constexpr float kLo = 2.48f;
        constexpr float kTop = 3.95f;
        constexpr float kMid = 0.5f * (kLo + kTop);
        return de_set({{0.77f, -2.46f, 0.70f, 1.64f},
                       {7.41f, 3.90f, 0.20f, 2.52f},
                       {6.70f, 3.87f, -0.36f, 2.52f},
                       {0.0f, -9.27f, kMid, 0.0f}},
                      DeSet::T2, flag_at(kLo, 99.0f, kMid, 1.09f));
    }
    case ModelId::Bf109E:
        return de_set({{0.70f, -3.35f, 0.68f, 2.27f},
                       {7.41f, 4.14f, -0.29f, 2.52f},
                       {6.69f, 4.11f, -0.84f, 2.52f},
                       {0.20f, -8.50f, 2.89f, 1.0f}},
                      DeSet::T3, {});
    case ModelId::Bf110:
        return de_set({{0.84f, -5.72f, 0.03f, 2.27f},
                       {15.45f, 4.72f, 0.30f, 2.52f},
                       {10.85f, 4.57f, -0.80f, 3.15f},
                       {6.06f, -13.05f, 1.85f, 1.5f},
                       true},
                      DeSet::T3, {});
    case ModelId::Bf109F:
    case ModelId::Bf109G:
        return de_set({{0.70f, -3.53f, 0.43f, 2.02f},
                       {7.47f, 3.90f, -0.17f, 2.52f},
                       {6.76f, 3.86f, -0.69f, 2.52f},
                       {0.24f, -8.96f, 2.68f, 1.26f}},
                      id == ModelId::Bf109G ? DeSet::T3Late : DeSet::T3, {});
    case ModelId::Fw190:
        return de_set({{0.85f, -2.99f, 0.20f, 2.02f},
                       {8.20f, 4.09f, 0.04f, 2.52f},
                       {7.28f, 4.08f, -0.62f, 2.52f},
                       {0.27f, -8.78f, 2.12f, 1.67f}},
                      DeSet::T3, {});
    case ModelId::Ju87:
        return de_set({{0.88f, -5.60f, 0.68f, 2.27f},
                       {12.37f, 4.02f, 0.93f, 2.52f},
                       {9.36f, 3.68f, -0.32f, 3.15f},
                       {0.17f, -11.00f, 3.65f, 2.15f}},
                      DeSet::T3, {});
    case ModelId::Fw190A8:
        return de_set({{0.85f, -3.13f, 0.20f, 2.02f},
                       {8.21f, 3.93f, 0.03f, 2.52f},
                       {7.33f, 3.92f, -0.61f, 2.52f},
                       {0.27f, -8.80f, 2.15f, 1.67f}},
                      DeSet::T4Early, {});
    case ModelId::Fw190F8: // the underwing crosses out past the outer ETC 50 rack
        return de_set({{0.86f, -3.18f, 0.25f, 2.02f},
                       {8.21f, 3.93f, 0.06f, 2.52f},
                       {7.80f, 3.93f, -0.52f, 2.52f},
                       {0.27f, -8.77f, 2.15f, 1.67f}},
                      DeSet::T4Early, {});
    case ModelId::Fw190D9:
        return de_set({{0.85f, -3.92f, 0.14f, 2.02f},
                       {8.20f, 3.79f, -0.03f, 2.52f},
                       {7.33f, 3.79f, -0.68f, 2.52f},
                       {0.28f, -10.72f, 2.15f, 1.67f}},
                      DeSet::T4Late, {});
    default:
        return {};
    }
}

// ---- The UK (insignia\uk.md) ----

// A UK plane's places: the upper wing's roundel, the underwing's (none without `under`), the
// fuselage's, and the fin flash's rear edge (the hinge) and base.
struct UkPlaces {
    float upper_x, upper_y, upper_z;
    float under_x, under_y, under_z;
    float body_y, body_z, body_x;
    float hinge, base;
};

InsigniaSet uk_set(const UkPlaces& p, const Mark& upper, const Mark& under, const Mark& body,
                   const Mark& fin) {
    InsigniaSet s;
    s.push_back(put(upper, Surface::WingTop, Sides::Both, p.upper_x, p.upper_y, p.upper_z));
    if (!under.pieces.empty()) {
        s.push_back(put(under, Surface::WingUnder, Sides::Both, p.under_x, p.under_y, p.under_z));
    }
    s.push_back(put(body, Surface::Side, Sides::Both, p.body_x, p.body_y, p.body_z));
    if (!fin.pieces.empty()) {
        s.push_back(put(fin, Surface::Fin, Sides::Both, 0.0f, p.hinge, p.base));
    }
    return s;
}

// The Hurricanes' fuselage A1, Hawker's: a 35 in Type A (red 7, white 21) in a 5 in yellow ring.
Mark hawker_a1(const RafColours& c) {
    return rings(
        {{in(45.0f), c.yellow}, {in(35.0f), c.blue}, {in(21.0f), c.white}, {in(7.0f), c.red}});
}

InsigniaSet uk_plain(ModelId id) {
    const RafColours& dull = kRafDull;
    const RafColours& bright = kRafBright;
    const auto r = [](Roundel t, float inches, const RafColours& c) {
        return raf_roundel(t, in(inches), c);
    };
    switch (id) {
    case ModelId::Fury: {
        // 1930-34, silver: Type A on the top of the upper wing, under the lower wing and on the
        // fuselage; the rudder striped red, white and blue from the hinge, filling it.
        InsigniaSet s =
            uk_set({9.0f, 4.0f, 3.1f, 7.9f, 1.95f, -1.14f, -2.2f, 0.1f, 0.93f, 0.0f, 0.0f},
                   r(Roundel::A, 48.0f, bright), r(Roundel::A, 44.0f, bright),
                   r(Roundel::A, 28.0f, bright), {});
        s.push_back(
            put(raf_rudder_stripes(0.6f, bright), Surface::Fin, Sides::Both, 0.0f, -8.4f, 0.0f));
        return s;
    }
    case ModelId::Gauntlet: // 1936-38, silver: no rudder stripes
        return uk_set({10.9f, 4.7f, 3.44f, 10.9f, 3.25f, -1.39f, -1.3f, 0.0f, 1.05f, 0.0f, 0.0f},
                      r(Roundel::A, 44.0f, bright), r(Roundel::A, 44.0f, bright),
                      r(Roundel::A, 24.0f, bright), {});
    case ModelId::Gladiator:
        return uk_set({10.6f, 5.0f, 3.39f, 10.6f, 3.2f, -1.25f, -0.9f, 0.1f, 1.2f, 0.0f, 0.0f},
                      r(Roundel::A, 44.0f, bright), r(Roundel::A, 44.0f, bright),
                      r(Roundel::A, 24.0f, bright), {});
    case ModelId::Hurricane:   // August to November 1940, as its Sky undersides
    case ModelId::Hurricane2c: // the 1941 set
        return uk_set({10.5f, 4.0f, -0.51f, 10.5f, 4.0f, -1.1f, -2.1f, 0.1f, 1.24f, -10.9f, 0.8f},
                      r(Roundel::B, 49.0f, dull), r(Roundel::A, 50.0f, dull), hawker_a1(dull),
                      raf_fin_flash(Flash::F1940, dull));
    case ModelId::Spitfire:
    case ModelId::Spitfire5b:
        return uk_set({9.4f, 3.9f, -0.05f, 9.4f, 3.9f, -0.6f, -2.12f, 0.5f, 1.0f, -10.3f, 1.35f},
                      r(Roundel::B, 56.0f, dull), r(Roundel::A, 50.0f, dull),
                      r(Roundel::A1, 35.0f, dull), raf_fin_flash(Flash::F1940, dull));
    case ModelId::Beaufighter: // No. 252 Squadron, 1941: under-wing roundels before A513/41
        return uk_set({19.5f, 6.4f, 1.05f, 19.5f, 6.4f, 0.7f, -5.0f, 0.2f, 1.3f, -13.29f, 1.66f},
                      r(Roundel::B, 50.0f, dull), r(Roundel::A, 50.0f, dull),
                      r(Roundel::A1, 35.0f, dull), raf_fin_flash(Flash::F1940, dull));
    case ModelId::Typhoon: // the July 1942 set
        return uk_set(
            {10.45f, 5.3f, -0.43f, 10.45f, 5.3f, -1.0f, -0.7f, 0.0f, 1.17f, -10.67f, 1.14f},
            r(Roundel::B, 48.0f, dull), r(Roundel::C, 32.0f, dull), r(Roundel::C1, 36.0f, dull),
            raf_fin_flash(Flash::F1942, dull));
    case ModelId::Spitfire9:
        return uk_set({9.4f, 3.5f, -0.05f, 9.4f, 3.5f, -0.6f, -2.55f, 0.5f, 0.97f, -10.73f, 1.35f},
                      r(Roundel::B, 56.0f, dull), r(Roundel::C, 32.0f, dull),
                      r(Roundel::C1, 36.0f, dull), raf_fin_flash(Flash::F1942, dull));
    case ModelId::Mosquito: // no under-wing roundels: not a day fighter (A513/41)
        return uk_set({13.0f, 5.9f, 1.09f, 0.0f, 0.0f, 0.0f, -5.5f, 0.4f, 1.25f, -12.9f, 1.5f},
                      r(Roundel::B, 72.0f, dull), {}, r(Roundel::C1, 36.0f, dull),
                      raf_fin_flash(Flash::F1942, dull));
    case ModelId::Tempest5:
        return uk_set(
            {10.54f, 4.85f, -0.72f, 10.54f, 4.85f, -1.2f, -1.8f, 0.1f, 1.13f, -11.33f, 1.45f},
            r(Roundel::B, 48.0f, dull), r(Roundel::C, 32.0f, dull), r(Roundel::C1, 36.0f, dull),
            raf_fin_flash(Flash::F1942, dull));
    default:
        return {};
    }
}

// ---- Japan (design/planes/a2n.md) ----

// 1933: six plain hinomaru, on the top of the upper wing (1.0 m, est.), under the lower one
// (0.87 m, est.) and on the fuselage sides (0.70 m, measured on a photo of Hokoku-60). None under
// the upper wing or on the lower one's top.
InsigniaSet a2n_plain() {
    InsigniaSet s;
    s.push_back(put(hinomaru(2.5f), Surface::WingTop, Sides::Both, 10.0f, 3.95f, 3.33f));
    s.push_back(put(hinomaru(2.2f), Surface::WingUnder, Sides::Both, 7.9f, 2.1f, -1.14f));
    s.push_back(put(hinomaru(1.77f), Surface::Side, Sides::Both, 1.1f, -0.5f, 0.0f));
    return s;
}

// Each plane's places and sizes are its design/planes/<id>.md's (National insignia).
InsigniaSet jp_plain(ModelId id) {
    switch (id) {
    case ModelId::A2N:
        return a2n_plain();
    // ---- Kawasaki Ki-10-II ----
    case ModelId::Ki10: {
        // 0.87 m on the upper wing's top, 0.79 m under the lower one; none on the fuselage.
        InsigniaSet s;
        s.push_back(put(hinomaru(2.2f), Surface::WingTop, Sides::Both, 9.9f, 4.05f, 3.48f));
        s.push_back(put(hinomaru(2.0f), Surface::WingUnder, Sides::Both, 7.6f, 2.5f, -1.31f));
        return s;
    }
    // ---- Mitsubishi A5M4 ----
    case ModelId::A5M: {
        // Six plain hinomaru: 0.70 m on the fuselage sides, measured on a photo and two profiles;
        // 0.89 m on and under the wings, est. from two photos and the profiles.
        InsigniaSet s;
        s.push_back(put(hinomaru(2.25f), Surface::WingTop, Sides::Both, 11.1f, 4.65f, 0.07f));
        s.push_back(put(hinomaru(2.25f), Surface::WingUnder, Sides::Both, 11.1f, 4.65f, -0.29f));
        s.push_back(put(hinomaru(1.77f), Surface::Side, Sides::Both, 1.08f, 0.75f, 0.2f));
        return s;
    }
    // ---- Nakajima Ki-27b ----
    case ModelId::Ki27: {
        // 1939: four plain hinomaru, all on the wing, 0.95 m: the tops measured on a photo from
        // above, the undersides the same (est.). The Army had none on the fuselage yet.
        InsigniaSet s;
        s.push_back(put(hinomaru(2.4f), Surface::WingTop, Sides::Both, 11.2f, 4.4f, 0.41f));
        s.push_back(put(hinomaru(2.4f), Surface::WingUnder, Sides::Both, 11.2f, 4.4f, 0.0f));
        return s;
    }
    // ---- Mitsubishi A6M2 Zero ----
    case ModelId::A6M2: {
        // 1940-42, Mitsubishi-built: plain discs, 0.90 m on the wings (their place est.) and 0.75 m
        // on the fuselage, just behind its joint.
        InsigniaSet s;
        s.push_back(put(hinomaru(2.27f), Surface::WingTop, Sides::Both, 11.4f, 4.4f, 0.25f));
        s.push_back(put(hinomaru(2.27f), Surface::WingUnder, Sides::Both, 11.4f, 4.4f, -0.2f));
        s.push_back(put(hinomaru(1.89f), Surface::Side, Sides::Both, 1.22f, -0.9f, 0.0f));
        return s;
    }
    // ---- Nakajima Ki-43-I ----
    case ModelId::Ki43: // 1.1 m, on the wings only
        return {put(hinomaru(2.8f), Surface::WingTop, Sides::Both, 10.7f, 5.15f, 0.263f),
                put(hinomaru(2.8f), Surface::WingUnder, Sides::Both, 10.7f, 5.15f, -0.247f)};
    // ---- Nakajima Ki-44-II ----
    // 1942-43 on bare metal: no borders. 1.09 m on the wings, over the ailerons' front (measured on
    // a photo; the underside est. the same), and 0.85 m on the rear fuselage (on five).
    case ModelId::Ki44: {
        InsigniaSet s;
        s.push_back(put(hinomaru(2.75f), Surface::WingTop, Sides::Both, 8.0f, 4.75f, -0.45f));
        s.push_back(put(hinomaru(2.75f), Surface::WingUnder, Sides::Both, 8.0f, 4.75f, -1.05f));
        s.push_back(put(hinomaru(2.15f), Surface::Side, Sides::Both, 0.83f, -2.8f, 0.0f));
        return s;
    }
    // ---- Kawasaki Ki-45 KAI ----
    case ModelId::Ki45: {
        // Wings only, top and underside, plain: 1.3 m (est., off two photos of the Ko). The Army
        // left the fuselage bare until late 1942.
        InsigniaSet s;
        s.push_back(put(hinomaru(3.3f), Surface::WingTop, Sides::Both, 11.6f, 5.5f, 0.79f));
        s.push_back(put(hinomaru(3.3f), Surface::WingUnder, Sides::Both, 11.6f, 5.5f, 0.16f));
        return s;
    }
    // ---- Kawasaki Ki-61-I ----
    case ModelId::Ki61: {
        // Plain discs, with no border on bare metal (design/planes/ki61.md): 0.75 m on each side of
        // the body, and 0.9 m (est.) on the wings, out by the ailerons.
        return {put(hinomaru(1.9f), Surface::Side, Sides::Both, 0.9f, -3.8f, 0.35f),
                put(hinomaru(2.3f), Surface::WingTop, Sides::Both, 9.6f, 3.1f, 0.03f),
                put(hinomaru(2.3f), Surface::WingUnder, Sides::Both, 9.6f, 3.1f, -0.47f)};
    }
    // ---- Mitsubishi A6M5 Zero ----
    case ModelId::A6M5: {
        // 1943, on dark green: 0.80 m on the sides and 1.17 m on the wing tops with a 75 mm white
        // border, measured on photos of 030; 1.17 m under the wings without one.
        InsigniaSet s;
        s.push_back(put(bordered_hinomaru(2.95f, 3.33f), Surface::WingTop, Sides::Both, 9.3f, 4.35f,
                        0.22f));
        s.push_back(put(hinomaru(2.95f), Surface::WingUnder, Sides::Both, 9.3f, 4.35f, -0.39f));
        s.push_back(
            put(bordered_hinomaru(2.02f, 2.4f), Surface::Side, Sides::Both, 1.2f, -1.35f, 0.0f));
        return s;
    }
    // ---- Nakajima Ki-84-I ----
    case ModelId::Ki84: {
        // Six: 75 mm (0.19 u) white borders on the wing tops and the fuselage, none underneath.
        InsigniaSet s;
        s.push_back(put(bordered_hinomaru(2.8f, 3.18f), Surface::WingTop, Sides::Both, 10.5f, 4.9f,
                        -0.02f));
        s.push_back(put(hinomaru(2.65f), Surface::WingUnder, Sides::Both, 10.5f, 4.9f, -0.47f));
        s.push_back(
            put(bordered_hinomaru(2.3f, 2.68f), Surface::Side, Sides::Both, 1.02f, -2.1f, 0.6f));
        return s;
    }
    // ---- Kawanishi N1K2-J ----
    case ModelId::N1K2: {
        // The fuselage discs alone with the 75 mm white border; none on the wings, as on both
        // restored aircraft (design/japan.md).
        InsigniaSet s;
        s.push_back(put(hinomaru(2.7f), Surface::WingTop, Sides::Both, 10.5f, 4.1f, -0.09f));
        s.push_back(put(hinomaru(2.7f), Surface::WingUnder, Sides::Both, 10.5f, 4.1f, -0.62f));
        s.push_back(
            put(bordered_hinomaru(2.27f, 2.65f), Surface::Side, Sides::Both, 1.14f, -4.5f, 0.25f));
        return s;
    }
    default:
        return {};
    }
}

} // namespace

// =================================================================================================
// Marks
// =================================================================================================

Mark rings(const std::vector<Ring>& list) {
    Mark m;
    int layer = 0;
    for (const Ring& ring : list) {
        add(m, disc(ring.d), ring.colour, layer++);
    }
    return m;
}

Mark hinomaru(float d) {
    return rings({{d, kJpRed}});
}

Mark bordered_hinomaru(float d, float outside) {
    return rings({{outside, kJpWhite}, {d, kJpRed}});
}

Mark raf_roundel(Roundel type, float d, const RafColours& c) {
    switch (type) {
    case Roundel::A:
        return rings({{d, c.blue}, {d * 3.0f / 5.0f, c.white}, {d / 5.0f, c.red}});
    case Roundel::A1:
        return rings({{d, c.yellow},
                      {d * 5.0f / 7.0f, c.blue},
                      {d * 3.0f / 7.0f, c.white},
                      {d / 7.0f, c.red}});
    case Roundel::B:
        return rings({{d, c.blue}, {d * 2.0f / 5.0f, c.red}});
    case Roundel::C:
        return rings({{d, c.blue}, {d / 2.0f, c.white}, {d * 3.0f / 8.0f, c.red}});
    case Roundel::C1:
        return rings({{d, c.yellow},
                      {d * 8.0f / 9.0f, c.blue},
                      {d * 4.0f / 9.0f, c.white},
                      {d / 3.0f, c.red}});
    case Roundel::D:
        return rings({{d, c.blue}, {d * 2.0f / 3.0f, c.white}, {d / 3.0f, c.red}});
    case Roundel::Seac:
        return rings({{d, kSeacDarkBlue}, {d * 2.0f / 5.0f, kSeacLightBlue}});
    }
    return {};
}

Mark raf_fin_flash(Flash type, const RafColours& c) {
    struct Stripe {
        float inches;
        Rgb8 colour;
    };
    std::vector<Stripe> stripes; // from the hinge forward
    float high = 24.0f;
    switch (type) {
    case Flash::F1940:
        stripes = {{8.0f, c.blue}, {8.0f, c.white}, {8.0f, c.red}};
        high = 27.0f;
        break;
    case Flash::F1942:
        stripes = {{11.0f, c.blue}, {2.0f, c.white}, {11.0f, c.red}};
        break;
    case Flash::Seac:
        stripes = {{8.0f, kSeacDarkBlue}, {8.0f, kSeacLightBlue}};
        break;
    case Flash::F1947:
        stripes = {{8.0f, c.blue}, {8.0f, c.white}, {8.0f, c.red}};
        break;
    }
    Mark m;
    float a = 0.0f;
    for (const Stripe& s : stripes) {
        add(m, rect(a, a + in(s.inches), 0.0f, in(high)), s.colour, 0);
        a += in(s.inches);
    }
    return m;
}

Mark raf_rudder_stripes(float width, const RafColours& c) {
    // Tall enough for any rudder, and the last runs on past the trailing edge: the outline cuts
    // them.
    constexpr float kTall = 10.0f;
    Mark m;
    add(m, rect(-width, 0.0f, -kTall, kTall), c.red, 0);
    add(m, rect(-2.0f * width, -width, -kTall, kTall), c.white, 0);
    add(m, rect(-3.0f * width - 2.0f, -2.0f * width, -kTall, kTall), c.blue, 0);
    return m;
}

Mark us_star(Star type, float d) {
    const float r = 0.5f * d;
    Mark m;
    if (type == Star::E || type == Star::F) {
        const Rgb8 border = type == Star::E ? kUsRed : kUsBlue;
        const float e = r / 8.0f;
        const float hi = 0.309017f * r; // sin 18 degrees: the side points' height
        const float lo = hi - 0.5f * r;
        add(m, disc(2.0f * (r + e)), border, 0);
        add(m, rect(-2.0f * r - e, 2.0f * r + e, lo - e, hi + e), border, 0);
        add(m, rect(-2.0f * r, -0.9f * r, lo, hi), kUsWhite, 1);
        add(m, rect(0.9f * r, 2.0f * r, lo, hi), kUsWhite, 1);
    }
    add(m, disc(d), kUsBlue, 2);
    // The white star, its points on the disc, one up: five kites meeting in the middle.
    const float inner = r * 0.381966f; // the inner corners, on the star's inner pentagon
    const float half = kPi / 5.0f;
    for (int k = 0; k < 5; ++k) {
        const float t = 0.5f * kPi + 2.0f * half * static_cast<float>(k);
        add(m, {polar({}, r, t), polar({}, inner, t + half), {}, polar({}, inner, t - half)},
            kUsWhite, 3);
    }
    if (type == Star::A) {
        add(m, disc(0.618034f * r), kUsRed, 4); // tangent to the inner pentagon: 0.31 d across
    }
    return m;
}

Mark us_army_rudder(float blue, float height, int count) {
    Mark m;
    add(m, rect(-blue, 0.0f, 0.0f, height), kUsBlue, 0);
    const float h = height / static_cast<float>(std::max(1, count));
    for (int i = 0; i < count; ++i) {
        const float top = height - h * static_cast<float>(i);
        // Back past the trailing edge: the outline cuts them.
        add(m, rect(-blue - 4.0f, -blue, top - h, top), i % 2 == 0 ? kUsRed : kUsWhite, 0);
    }
    return m;
}

Mark balkenkreuz(const Cross& c) {
    const float core = c.a / 8.0f; // half the core's arm width (a/4 across)
    const float w = c.a * c.white;
    const float o = c.a * c.outline;
    const float half = c.a * 0.5f;
    Mark m;
    if (o > 0.0f) {
        plus(m, core + w + o, half + o, kDeBlack, 0);
    }
    if (w > 0.0f) {
        if (c.core) {
            plus(m, core + w, half, kDeWhite, 1);
        } else {
            // The four angles, each an L of two strips that don't overlap.
            for (const float sa : {-1.0f, 1.0f}) {
                for (const float sb : {-1.0f, 1.0f}) {
                    const auto strip = [&](float a0, float a1, float b0, float b1) {
                        add(m,
                            rect(std::min(sa * a0, sa * a1), std::max(sa * a0, sa * a1),
                                 std::min(sb * b0, sb * b1), std::max(sb * b0, sb * b1)),
                            c.angles, 1);
                    };
                    strip(core, half, core, core + w);     // along the across arm
                    strip(core, core + w, core + w, half); // along the up arm
                }
            }
        }
    }
    if (c.core) {
        plus(m, core, half, kDeBlack, 2);
    }
    return m;
}

Mark tail_flag(float band_lo, float band_hi, float disc_d) {
    Mark m;
    add(m, rect(-20.0f, 20.0f, band_lo, band_hi), kDeRed, 0);
    add(m, disc(disc_d), kDeWhite, 1);
    for (Piece p : balkenkreuz({disc_d * 0.8f, kNarrow, kOutline}).pieces) {
        p.layer += 2;
        m.pieces.push_back(std::move(p));
    }
    return m;
}

Mark reich_stripes(float band_lo, float band_hi) {
    const float h = (band_hi - band_lo) / 3.0f;
    Mark m;
    add(m, rect(-20.0f, 20.0f, band_hi - h, band_hi), kDeBlack, 0);
    add(m, rect(-20.0f, 20.0f, band_lo + h, band_hi - h), kDeWhite, 0);
    add(m, rect(-20.0f, 20.0f, band_lo, band_lo + h), kDeRed, 0);
    return m;
}

Mark roc_sun(float d) {
    const float r = 0.5f * d;
    const float tips = 0.85f * r;
    const float ring = tips * 17.0f / 30.0f;
    const float sun = tips * 15.0f / 30.0f;
    Mark m;
    add(m, disc(d), kRocBlue, 0);
    const float half = kPi / 12.0f;
    for (int k = 0; k < 12; ++k) {
        const float t = 0.5f * kPi + 2.0f * half * static_cast<float>(k);
        add(m, {polar({}, tips, t), polar({}, ring, t + half), {}, polar({}, ring, t - half)},
            kRocWhite, 1);
    }
    add(m, disc(2.0f * ring), kRocBlue, 2);
    add(m, disc(2.0f * sun), kRocWhite, 3);
    return m;
}

Mark spanish_roundel(float d) {
    const float r = 0.5f * d;
    const float k = r * 0.7071f;
    const Poly black = disc(d);
    Mark m;
    add(m, black, kDeBlack, 0);
    add(m, clip(bar({-k, -k}, {k, k}, d * 0.2f, r), black), kDeWhite, 1);
    add(m, clip(bar({-k, k}, {k, -k}, d * 0.2f, r), black), kDeWhite, 2);
    return m;
}

// =================================================================================================
// Sets and laying
// =================================================================================================

InsigniaSet plain_insignia(ModelId id) {
    InsigniaSet s = us_plain(id);
    if (s.empty()) {
        s = de_plain(id);
    }
    if (s.empty()) {
        s = uk_plain(id);
    }
    if (s.empty()) {
        s = jp_plain(id);
    }
    return s;
}

int lay(std::vector<Block>& model, const InsigniaSet& set) {
    const std::vector<Block> base = model;
    int missed = 0;
    for (const Insignia& ins : set) {
        std::vector<float> sides;
        if (ins.on == Surface::Fin) {
            sides = {1.0f};
        } else if (ins.sides == Sides::Left) {
            sides = {-1.0f};
        } else if (ins.sides == Sides::Right) {
            sides = {1.0f};
        } else {
            sides = {-1.0f, 1.0f};
        }
        for (const float side : sides) {
            const Frame f{ins.on, side};
            Point anchor{ins.at.y, ins.at.z};
            float ref = std::abs(ins.at.x);
            if (on_wing(f)) {
                anchor = {side * ins.at.x, ins.at.y};
                ref = f.on == Surface::WingTop ? ins.at.z : -ins.at.z;
            } else if (f.on == Surface::Fin || f.on == Surface::FinFace) {
                ref = 0.2f;
            }
            if (place(model, base, ins.mark, f, anchor, ref) == 0) {
                ++missed;
            }
        }
    }
    return missed;
}

} // namespace wof::insignia
