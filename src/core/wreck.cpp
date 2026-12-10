#include "core/wreck.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

#include "core/hash.hpp"
#include "core/rng.hpp"

namespace wof {
namespace {

constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;
constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

// Each thing drawn from the seed has a stream of its own, so one doesn't follow another, and the
// functions that need the same choice (what tore off, the skin's gaps, the path's wave) draw it
// the same way.
constexpr std::uint64_t kCrumpleStream = 0xc4a5u;
constexpr std::uint64_t kBitsStream = 0xb175u;
constexpr std::uint64_t kTornStream = 0x7041u;
constexpr std::uint64_t kSkinStream = 0x5c1au;
constexpr std::uint64_t kPathStream = 0xd4a6u;

constexpr Rgb8 kBlade = kBladeColour; // a propeller's blades, bare metal
constexpr Rgb8 kTyre{36, 36, 34};
constexpr Rgb8 kHub{150, 150, 144};
constexpr Rgb8 kScrap{58, 56, 52};        // torn metal and fittings
constexpr Rgb8 kBareMetal{196, 194, 186}; // scratched through the paint
constexpr Rgb8 kStreakSoot{40, 34, 28};   // soot and dirt smeared on in the slide
constexpr Rgb8 kShellSoot{38, 31, 26};
constexpr Rgb8 kShellAsh{92, 88, 82};

[[nodiscard]] Vec3 add(Vec3 a, Vec3 b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
[[nodiscard]] Vec3 sub(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] Vec3 mul(Vec3 a, float k) noexcept {
    return {a.x * k, a.y * k, a.z * k};
}
[[nodiscard]] Vec3 lerp(Vec3 a, Vec3 b, float t) noexcept {
    return add(a, mul(sub(b, a), t));
}
[[nodiscard]] float axis_of(Vec3 p, int axis) noexcept {
    return axis == 0 ? p.x : axis == 1 ? p.y : p.z;
}
[[nodiscard]] float distance(Vec3 a, Vec3 b) noexcept {
    const Vec3 d = sub(a, b);
    return std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
}

// Turns about the axes through the origin, the ways pose_point does: pitch about x (+ puts +y up),
// bank about y (+ puts +x down) and heading about z (+ turns +y toward +x).
[[nodiscard]] Vec3 pitch_by(Vec3 p, float deg) noexcept {
    const float t = deg * kDegToRad;
    return {p.x, p.y * std::cos(t) - p.z * std::sin(t), p.y * std::sin(t) + p.z * std::cos(t)};
}
[[nodiscard]] Vec3 bank_by(Vec3 p, float deg) noexcept {
    const float b = deg * kDegToRad;
    return {p.x * std::cos(b) + p.z * std::sin(b), p.y, p.z * std::cos(b) - p.x * std::sin(b)};
}
[[nodiscard]] Vec3 yaw_by(Vec3 p, float deg) noexcept {
    const float h = deg * kDegToRad;
    return {p.x * std::cos(h) + p.y * std::sin(h), -p.x * std::sin(h) + p.y * std::cos(h), p.z};
}

struct Bounds {
    Vec3 lo{};
    Vec3 hi{};

    [[nodiscard]] Vec3 mid() const noexcept { return mul(add(lo, hi), 0.5f); }
    [[nodiscard]] Vec3 size() const noexcept { return sub(hi, lo); }
    void take(Vec3 c) noexcept {
        lo = {std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)};
        hi = {std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)};
    }
};

[[nodiscard]] Bounds bounds_of(const Block& b) noexcept {
    Bounds out{b.corners[0], b.corners[0]};
    for (const Vec3& c : b.corners) {
        out.take(c);
    }
    return out;
}

// The bounds of the blocks of `part`; false when there are none.
[[nodiscard]] bool part_bounds(const std::vector<Block>& m, Part part, Bounds& out) noexcept {
    bool found = false;
    for (const Block& b : m) {
        if (b.part != part) {
            continue;
        }
        if (!found) {
            out = bounds_of(b);
            found = true;
        }
        for (const Vec3& c : b.corners) {
            out.take(c);
        }
    }
    return found;
}

[[nodiscard]] Vec3 centre_of(const Block& b) noexcept {
    Vec3 c{};
    for (const Vec3& k : b.corners) {
        c = add(c, mul(k, 0.125f));
    }
    return c;
}

[[nodiscard]] float volume_of(const Block& b) noexcept {
    const Vec3 s = bounds_of(b).size();
    return s.x * s.y * s.z;
}

[[nodiscard]] float between(Rng& rng, float lo, float hi) noexcept {
    return lo + (hi - lo) * rng.next_float();
}
[[nodiscard]] float either(Rng& rng) noexcept {
    return (rng.next_u32() & 1u) != 0u ? 1.0f : -1.0f;
}
[[nodiscard]] bool chance(Rng& rng, float p) noexcept {
    return rng.next_float() < p;
}
// One of 0 .. n - 1 (n > 0).
[[nodiscard]] std::size_t pick(Rng& rng, std::size_t n) noexcept {
    return static_cast<std::size_t>(rng.next_below(static_cast<std::uint32_t>(n)));
}

void move_block(Block& b, Vec3 by) noexcept {
    for (Vec3& c : b.corners) {
        c = add(c, by);
    }
}

[[nodiscard]] std::uint8_t toward(std::uint8_t from, std::uint8_t to, float k) noexcept {
    const float v =
        static_cast<float>(from) + (static_cast<float>(to) - static_cast<float>(from)) * k;
    return static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(v)), 0, 255));
}
[[nodiscard]] Rgb8 blend(Rgb8 a, Rgb8 b, float k) noexcept {
    return {toward(a.r, b.r, k), toward(a.g, b.g, k), toward(a.b, b.b, k)};
}

// A block's edges in three families of four, each joining one face to the opposite one: end to end
// (0-3 to 4-7), and the two ways across the ends.
using Edge = std::array<std::size_t, 2>;
using Family = std::array<Edge, 4>;
constexpr std::array<Family, 3> kFamilies{{
    {{{{0, 4}}, {{1, 5}}, {{2, 6}}, {{3, 7}}}},
    {{{{0, 1}}, {{3, 2}}, {{4, 5}}, {{7, 6}}}},
    {{{{0, 3}}, {{1, 2}}, {{4, 7}}, {{5, 6}}}},
}};

// The family whose edges run most along `axis` (0 x, 1 y, 2 z).
[[nodiscard]] const Family& family_along(const Block& b, int axis) noexcept {
    std::size_t best = 0;
    float most = -1.0f;
    for (std::size_t f = 0; f < kFamilies.size(); ++f) {
        float run = 0.0f;
        for (const Edge& e : kFamilies[f]) {
            run += std::abs(axis_of(b.corners[e[1]], axis) - axis_of(b.corners[e[0]], axis));
        }
        if (run > most) {
            most = run;
            best = f;
        }
    }
    return kFamilies[best];
}

// Cuts a block across `axis` at `at` into the piece on the low side and the piece on the high side.
// False (and nothing cut) unless every edge of the family running along the axis crosses `at`.
[[nodiscard]] bool cut(const Block& b, int axis, float at, Block& low, Block& high) noexcept {
    const Family& f = family_along(b, axis);
    Block lo_piece = b;
    Block hi_piece = b;
    for (const Edge& e : f) {
        const Vec3 p = b.corners[e[0]];
        const Vec3 q = b.corners[e[1]];
        const float dp = axis_of(p, axis) - at;
        const float dq = axis_of(q, axis) - at;
        if ((dp < 0.0f) == (dq < 0.0f)) {
            return false;
        }
        const Vec3 m = lerp(p, q, dp / (dp - dq));
        if (dp < 0.0f) {
            lo_piece.corners[e[1]] = m;
            hi_piece.corners[e[0]] = m;
        } else {
            lo_piece.corners[e[0]] = m;
            hi_piece.corners[e[1]] = m;
        }
    }
    low = lo_piece;
    high = hi_piece;
    return true;
}

// Less than this above the ground is not worth drawing.
constexpr float kMinAboveU = 0.15f;

// Cuts away what's below the ground (z < 0): along the family of edges the ground crosses, each
// buried end moves up to where its edge meets the ground. Where the ground only clips a corner, the
// buried corners are pressed flat onto it. False when nothing worth drawing is left above.
[[nodiscard]] bool clip_to_ground(Block& b) noexcept {
    float top = b.corners[0].z;
    bool buried = false;
    for (const Vec3& c : b.corners) {
        top = std::max(top, c.z);
        buried = buried || c.z < 0.0f;
    }
    if (top < kMinAboveU) {
        return false;
    }
    if (!buried) {
        return true;
    }
    const Family* best = nullptr;
    float steepest = -1.0f;
    for (const Family& f : kFamilies) {
        bool crosses = true;
        float rise = 0.0f;
        for (const Edge& e : f) {
            const float za = b.corners[e[0]].z;
            const float zb = b.corners[e[1]].z;
            crosses = crosses && std::max(za, zb) > 0.0f;
            rise += std::abs(zb - za);
        }
        if (crosses && rise > steepest) {
            steepest = rise;
            best = &f;
        }
    }
    if (best == nullptr) {
        for (Vec3& c : b.corners) {
            c.z = std::max(c.z, 0.0f);
        }
        return true;
    }
    for (const Edge& e : *best) {
        Vec3& p = b.corners[e[0]];
        Vec3& q = b.corners[e[1]];
        if (p.z < 0.0f) {
            p = lerp(p, q, p.z / (p.z - q.z));
            p.z = 0.0f;
        } else if (q.z < 0.0f) {
            q = lerp(q, p, q.z / (q.z - p.z));
            q.z = 0.0f;
        }
    }
    for (Vec3& c : b.corners) {
        c.z = std::max(c.z, 0.0f); // what rounding left a hair below
    }
    return true;
}

// Presses what's below the ground flat onto it. A block that was all below lies on the ground as a
// thin plate (its corners 0-3 underneath, 4-7 on top, as the models build them).
void press_onto_ground(Block& b) noexcept {
    bool above = false;
    for (Vec3& c : b.corners) {
        above = above || c.z > kMinAboveU;
        c.z = std::max(c.z, 0.0f);
    }
    if (!above) {
        for (std::size_t i = 0; i < 4; ++i) {
            b.corners[i].z = 0.0f;
            b.corners[i + 4].z = 0.25f;
        }
    }
}

[[nodiscard]] bool is_wing(Part p) noexcept {
    return p == Part::LeftWing || p == Part::RightWing;
}
[[nodiscard]] bool is_engine(Part p) noexcept {
    return p == Part::Engine || p == Part::Engine2;
}
// -1 for the left wing or the first engine (a twin's left), 1 for the right.
[[nodiscard]] float side_of(Part p) noexcept {
    return p == Part::LeftWing || p == Part::Engine ? -1.0f : 1.0f;
}
[[nodiscard]] Part wing_on(float side) noexcept {
    return side < 0.0f ? Part::LeftWing : Part::RightWing;
}
[[nodiscard]] std::size_t side_index(float side) noexcept {
    return side < 0.0f ? 0u : 1u;
}

// A wing's upright struts (a biplane's): wing blocks standing taller than they are long or wide
// (a wing with dihedral rises more than 1.5 u from root to tip, but it's far wider than that).
[[nodiscard]] bool is_strut(const Block& b) noexcept {
    const Vec3 s = bounds_of(b).size();
    return is_wing(b.part) && s.z > 1.2f && s.z > 1.5f * std::max(s.x, s.y);
}
[[nodiscard]] bool is_panel(const Block& b) noexcept {
    return is_wing(b.part) && !is_strut(b);
}
// Fixed landing gear: a block of the fuselage well below the belly, off the centreline (a ventral
// gondola is on it).
[[nodiscard]] bool is_gear(const Block& b) noexcept {
    const Bounds bb = bounds_of(b);
    return b.part == Part::Fuselage && bb.lo.z < -2.5f && std::abs(bb.mid().x) > 1.4f;
}
[[nodiscard]] bool is_spinner(const Block& b) noexcept {
    return b.spinner && is_engine(b.part) && !b.detail;
}

[[nodiscard]] bool has_part(const std::vector<Block>& m, Part p) noexcept {
    return std::any_of(m.begin(), m.end(), [p](const Block& b) { return b.part == p; });
}
[[nodiscard]] bool has_gear(const std::vector<Block>& m) noexcept {
    return std::any_of(m.begin(), m.end(), [](const Block& b) { return is_gear(b); });
}
// A twin's engines hang on its wings; a jet's are in its body.
[[nodiscard]] bool wing_engines(const std::vector<Block>& m, bool jet) noexcept {
    return !jet && has_part(m, Part::Engine2);
}
// How far out a wing reaches from the centreline; 0 with no such wing.
[[nodiscard]] float half_span(const std::vector<Block>& m, Part wing) noexcept {
    float most = 0.0f;
    for (const Block& b : m) {
        if (b.part == wing) {
            for (const Vec3& c : b.corners) {
                most = std::max(most, std::abs(c.x));
            }
        }
    }
    return most;
}

// A blade on the centreline (a fin) thinner than this shows no pixel seen end-on: the baker
// nudges it half a pixel only while it's on the centreline (core/raster.cpp), and a wreck's
// isn't, so it's thickened to this.
constexpr float kMinBladeU = 0.75f;

void thicken(Block& b) noexcept {
    const Bounds bb = bounds_of(b);
    const float wide = bb.hi.x - bb.lo.x;
    if (wide >= kMinBladeU || wide <= 0.0f) {
        return;
    }
    const float mid = bb.mid().x;
    const float k = kMinBladeU / wide;
    for (Vec3& c : b.corners) {
        c.x = mid + (c.x - mid) * k;
    }
}

// The biggest block of `part`: the main fuselage block, which the body is measured against.
[[nodiscard]] const Block* biggest(const std::vector<Block>& m, Part part) noexcept {
    const Block* best = nullptr;
    float most = -1.0f;
    for (const Block& b : m) {
        if (b.part == part && !b.detail && volume_of(b) > most) {
            most = volume_of(b);
            best = &b;
        }
    }
    return best;
}

// How wide the plane's body is: its main fuselage block's width.
[[nodiscard]] float body_width(const std::vector<Block>& m) noexcept {
    const Block* main = biggest(m, Part::Fuselage);
    return main == nullptr ? 1.5f : std::max(1.5f, bounds_of(*main).size().x);
}

// The body: the big fuselage blocks on the centreline (a belly box under the top one counts;
// gear, a gondola, a fairing or a strut don't).
[[nodiscard]] std::vector<std::size_t> body_blocks(const std::vector<Block>& m) {
    std::vector<std::size_t> out;
    const Block* main = biggest(m, Part::Fuselage);
    if (main == nullptr) {
        return out;
    }
    const float least = 0.25f * volume_of(*main);
    for (std::size_t i = 0; i < m.size(); ++i) {
        const Block& b = m[i];
        if (b.part == Part::Fuselage && !b.detail && volume_of(b) >= least &&
            std::abs(bounds_of(b).mid().x) < 1.5f) {
            out.push_back(i);
        }
    }
    return out;
}

// How big a plane's pieces are against a fighter's: a bomber's are bigger.
[[nodiscard]] float size_of(float length) noexcept {
    return std::clamp(std::sqrt(length / 18.0f), 1.0f, 1.6f);
}

// --- Pieces of a block --------------------------------------------------------------------------

// A point inside a block by where it lies between its faces, each 0 to 1: `a` from the 0-3-7-4
// face to the 1-2-6-5 one (across: a wing's root to its tip), `c` from the 0-1-5-4 face to the
// 3-2-6-7 one (along: a wing's trailing edge to its leading edge, a body's front to its back or
// the other way), `e` from the 0-1-2-3 face to the 4-5-6-7 one (up: a wing's underside to its top).
// The models build every block this way.
[[nodiscard]] Vec3 point_in(const Block& b, float a, float c, float e) noexcept {
    const auto& k = b.corners;
    const Vec3 lo = lerp(lerp(k[0], k[1], a), lerp(k[3], k[2], a), c);
    const Vec3 hi = lerp(lerp(k[4], k[5], a), lerp(k[7], k[6], a), c);
    return lerp(lo, hi, e);
}

// The piece of a block between those, in its paint (beyond 0 or 1 reaches a little past a face).
[[nodiscard]] Block sub_block(const Block& b, float a0, float a1, float c0, float c1, float e0,
                              float e1) noexcept {
    Block k = b;
    k.corners = {{point_in(b, a0, c0, e0), point_in(b, a1, c0, e0), point_in(b, a1, c1, e0),
                  point_in(b, a0, c1, e0), point_in(b, a0, c0, e1), point_in(b, a1, c0, e1),
                  point_in(b, a1, c1, e1), point_in(b, a0, c1, e1)}};
    return k;
}

// How long a block's three families of edges are, on average: across (a), along (c) and up (e).
[[nodiscard]] std::array<float, 3> edge_lengths(const Block& b) noexcept {
    const auto& k = b.corners;
    return {0.25f * (distance(k[0], k[1]) + distance(k[3], k[2]) + distance(k[4], k[5]) +
                     distance(k[7], k[6])),
            0.25f * (distance(k[0], k[3]) + distance(k[1], k[2]) + distance(k[4], k[7]) +
                     distance(k[5], k[6])),
            0.25f * (distance(k[0], k[4]) + distance(k[1], k[5]) + distance(k[2], k[6]) +
                     distance(k[3], k[7]))};
}

// --- Pieces of the plane ------------------------------------------------------------------------

using Piece = std::vector<Block>;

void append(Piece& to, const Piece& from) {
    to.insert(to.end(), from.begin(), from.end());
}

// Turns a piece about `pivot` the way pose_point turns a plane: bank, then pitch, then heading.
void turn_piece(Piece& p, Vec3 pivot, const Pose& pose) {
    for (Block& b : p) {
        for (Vec3& c : b.corners) {
            c = add(pivot, pose_point(sub(c, pivot), pose));
        }
    }
}

void shift_piece(Piece& p, Vec3 by) {
    for (Block& b : p) {
        move_block(b, by);
    }
}

// The bounds of a piece's blocks, leaving out its propeller's thin blades; false when it has none.
[[nodiscard]] bool solid_bounds(const Piece& p, Bounds& out) noexcept {
    bool found = false;
    for (const Block& b : p) {
        if (b.detail) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            if (!found) {
                out = {c, c};
                found = true;
            }
            out.take(c);
        }
    }
    return found;
}

// Lowers or lifts a piece so its lowest point (its blades aside) is `sink` u into the ground.
void lay_piece(Piece& p, float sink) {
    Bounds bb;
    if (solid_bounds(p, bb)) {
        shift_piece(p, {0.0f, 0.0f, -bb.lo.z - sink});
    }
}

// Squeezes a piece's heights toward its underside by `k` (a biplane's wings collapsing together).
void squash_piece(Piece& p, float k) {
    Bounds bb;
    if (!solid_bounds(p, bb)) {
        return;
    }
    for (Block& b : p) {
        for (Vec3& c : b.corners) {
            c.z = bb.lo.z + (c.z - bb.lo.z) * k;
        }
    }
}

// --- The drag path's wave ------------------------------------------------------------------------

// How the path wanders: in the wreck's frame it runs back along -y from the origin, `at(d)` u
// toward +x of straight back at `d` u back: a gentle wave and a slow drift to one side.
struct Wave {
    float amp = 0.0f;
    float wavelength = 1.0f;
    float phase = 0.0f;
    float drift = 0.0f;
    float length = 1.0f;

    [[nodiscard]] float at(float d) const noexcept {
        return amp * (std::sin(kTwoPi * d / wavelength + phase) - std::sin(phase)) +
               drift * d * d / length;
    }
};

[[nodiscard]] Wave path_wave(float length, std::uint32_t seed) noexcept {
    Rng rng(seed, kPathStream);
    Wave w;
    w.length = std::max(1.0f, length);
    w.amp = w.length * between(rng, 0.025f, 0.05f);
    w.wavelength = w.length * between(rng, 1.1f, 1.8f);
    w.phase = kTwoPi * rng.next_float();
    w.drift = between(rng, -0.03f, 0.03f);
    return w;
}

// --- Shared building ----------------------------------------------------------------------------

// A block from two ends of four corners each, going round the same way.
Block hexa(const std::array<Vec3, 4>& a, const std::array<Vec3, 4>& b, Rgb8 colour, Part part) {
    Block k;
    for (std::size_t i = 0; i < 4; ++i) {
        k.corners[i] = a[i];
        k.corners[i + 4] = b[i];
    }
    k.colour = colour;
    k.part = part;
    return k;
}

// A flat bar from `from` along `along` for `len`, `wide` across `across` and `thick` along `up`.
Block bar(Vec3 from, Vec3 along, float len, Vec3 across, float wide, Vec3 up, float thick,
          Rgb8 colour, Part part) {
    const Vec3 w = mul(across, 0.5f * wide);
    const Vec3 t = mul(up, 0.5f * thick);
    const Vec3 to = add(from, mul(along, len));
    const auto end = [&](Vec3 at) {
        return std::array<Vec3, 4>{sub(sub(at, w), t), sub(add(at, w), t), add(add(at, w), t),
                                   add(sub(at, w), t)};
    };
    return hexa(end(from), end(to), colour, part);
}

// The propeller's `n` blades on a spinner, stopped at `turn` degrees from level and bent from about
// halfway out: the first, and any pointing down into the ground, well back; the others less, or a
// little forward. Drawn longer than real (about 2.3 cowlings across, at least 4.2 u), or the bend
// would hide behind the cowling.
void add_blades(Piece& m, const Block& spinner, float cowl_half, float turn, int n, Rng& rng) {
    const Bounds sb = bounds_of(spinner);
    const Vec3 hub = sb.mid();
    const float radius = std::max(4.2f, 2.3f * cowl_half);
    const float root = 0.4f * (sb.hi.x - sb.lo.x);
    const float knee = 0.55f * radius;
    const float chord = std::max(0.9f, 0.24f * radius);
    constexpr Vec3 kAft{0.0f, -1.0f, 0.0f};
    constexpr Vec3 kFore{0.0f, 1.0f, 0.0f};
    for (int i = 0; i < n; ++i) {
        const float phi =
            (turn + 360.0f * static_cast<float>(i) / static_cast<float>(n)) * kDegToRad;
        const Vec3 out{std::cos(phi), 0.0f, std::sin(phi)};
        const Vec3 across{-std::sin(phi), 0.0f, std::cos(phi)};
        const bool hard = i == 0 || std::sin(phi) < -0.3f;
        const float bend =
            (hard ? between(rng, 45.0f, 78.0f) : between(rng, -22.0f, 35.0f)) * kDegToRad;
        Block inner = bar(add(hub, mul(out, root)), out, knee - root, across, chord, kFore, 0.45f,
                          kBlade, spinner.part);
        const Vec3 bent = add(mul(out, std::cos(bend)), mul(kAft, std::sin(bend)));
        const Vec3 bent_up = add(mul(kFore, std::cos(bend)), mul(out, std::sin(bend)));
        Block outer = bar(add(hub, mul(out, knee)), bent, radius - knee, across, chord * 0.85f,
                          bent_up, 0.45f, kBlade, spinner.part);
        inner.detail = true;
        outer.detail = true;
        m.push_back(inner);
        m.push_back(outer);
    }
}

// The blades on every spinner of a piece, each sized by its own engine's cowling. `turn` picks
// where each propeller stopped.
template <typename Turn> void blades_on(Piece& m, int n, Turn&& turn, Rng& rng) {
    if (n <= 0) {
        return;
    }
    const std::size_t count = m.size();
    for (std::size_t i = 0; i < count; ++i) {
        const Block spinner = m[i];
        if (!is_spinner(spinner)) {
            continue;
        }
        Bounds eb;
        float cowl = 1.0f;
        if (part_bounds(m, spinner.part, eb)) {
            cowl = 0.5f * (eb.hi.x - eb.lo.x);
        }
        add_blades(m, spinner, std::min(cowl, 2.2f), turn(rng), n, rng);
    }
}

// Bends a wing's outer part: each of its blocks outboard of the break (`at` of the half span, and
// outboard of a twin's engine at `nacelle`) turns about the break line, back by `sweep` and down by
// `droop` degrees; a block across the break is cut there first.
void bend_wing(Piece& m, Part wing, float at, float sweep, float droop, float nacelle) {
    Bounds wb;
    if (!part_bounds(m, wing, wb)) {
        return;
    }
    const float side = side_of(wing);
    const float span = side < 0.0f ? -wb.lo.x : wb.hi.x;
    const float station = std::min(std::max(at * span, nacelle + 1.0f), 0.85f * span);
    const Vec3 pivot{side * station, wb.mid().y, wb.mid().z};
    const auto bend = [&](Block& b) {
        for (Vec3& c : b.corners) {
            c = add(pivot, yaw_by(bank_by(sub(c, pivot), side * droop), side * sweep));
        }
    };
    Piece out;
    out.reserve(m.size() + 8);
    for (const Block& b : m) {
        if (b.part != wing) {
            out.push_back(b);
            continue;
        }
        const Bounds bb = bounds_of(b);
        const float inner = side < 0.0f ? -bb.hi.x : bb.lo.x; // nearest the fuselage
        const float outer = side < 0.0f ? -bb.lo.x : bb.hi.x;
        if (outer <= station) {
            out.push_back(b);
            continue;
        }
        if (inner >= station) {
            Block o = b;
            bend(o);
            out.push_back(o);
            continue;
        }
        Block low;
        Block high;
        if (!cut(b, 0, side * station, low, high)) {
            Block o = b;
            if (std::abs(bb.mid().x) > station) {
                bend(o);
            }
            out.push_back(o);
            continue;
        }
        Block& in = side < 0.0f ? high : low;
        Block& off = side < 0.0f ? low : high;
        bend(off);
        out.push_back(in);
        out.push_back(off);
    }
    m = std::move(out);
}

// Breaks the back where the tail starts: the tail, and what of the fuselage lies behind that, turns
// down by `droop` and aside by `yaw` about the join.
void break_back(Piece& m, float droop, float yaw) {
    Bounds tb;
    if (!part_bounds(m, Part::Tail, tb)) {
        return;
    }
    // The join: the front of the tail, at the middle of its front face.
    float join = tb.lo.y;
    for (const Block& b : m) {
        if (b.part == Part::Tail) {
            join = std::max(join, bounds_of(b).hi.y);
        }
    }
    float zsum = 0.0f;
    int zn = 0;
    for (const Block& b : m) {
        if (b.part != Part::Tail) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            if (c.y >= join - 0.01f) {
                zsum += c.z;
                ++zn;
            }
        }
    }
    const Vec3 pivot{0.0f, join, zn > 0 ? zsum / static_cast<float>(zn) : 0.0f};
    const auto turn = [&](Block& b) {
        for (Vec3& c : b.corners) {
            c = add(pivot, yaw_by(pitch_by(sub(c, pivot), droop), yaw));
        }
    };
    Piece out;
    out.reserve(m.size() + 4);
    for (const Block& b : m) {
        if (b.part == Part::Tail) {
            Block t = b;
            turn(t);
            out.push_back(t);
            continue;
        }
        if (b.part != Part::Fuselage && b.part != Part::Cockpit) {
            out.push_back(b);
            continue;
        }
        const Bounds bb = bounds_of(b);
        if (bb.lo.y >= join) {
            out.push_back(b);
            continue;
        }
        if (bb.hi.y <= join) {
            Block t = b;
            turn(t);
            out.push_back(t);
            continue;
        }
        Block back;
        Block front;
        if (cut(b, 1, join, back, front)) {
            turn(back);
            out.push_back(front);
            out.push_back(back);
        } else {
            out.push_back(b);
        }
    }
    m = std::move(out);
}

// Knocks every corner about by up to `amount` u, and never more than a fifth of the block's own
// size that way, so thin blocks keep their shape.
void knock_about(Piece& m, float amount, Rng& rng) {
    for (Block& b : m) {
        const Vec3 s = bounds_of(b).size();
        const Vec3 most{std::min(amount, 0.2f * s.x), std::min(amount, 0.2f * s.y),
                        std::min(amount, 0.2f * s.z)};
        for (Vec3& c : b.corners) {
            c = add(c, {between(rng, -most.x, most.x), between(rng, -most.y, most.y),
                        between(rng, -most.z, most.z)});
        }
    }
}

// Where the fire starts: the middle of each engine's blocks (not its blades), or `fallback`.
void find_fires(const Piece& m, Wreck& w, Vec3 fallback) {
    w.fires = 0;
    for (const Part engine : {Part::Engine, Part::Engine2}) {
        Vec3 sum{};
        int n = 0;
        for (const Block& b : m) {
            if (b.part == engine && !b.detail) {
                sum = add(sum, centre_of(b));
                ++n;
            }
        }
        if (n > 0) {
            w.fire[static_cast<std::size_t>(w.fires++)] = mul(sum, 1.0f / static_cast<float>(n));
        }
    }
    if (w.fires == 0) {
        w.fire[0] = fallback;
        w.fires = 1;
    }
}

// Lays the blocks into the wreck on the ground. `press`: wings and the tail are pressed flat
// against it where they meet it, never cut away, so a part that's there always shows; everything
// else is cut off at the ground, and what's left below is dropped.
void settle(const Piece& m, Wreck& w, bool press) {
    w.blocks.reserve(m.size());
    for (Block b : m) {
        if (press && (is_wing(b.part) || b.part == Part::Tail)) {
            press_onto_ground(b);
            w.blocks.push_back(b);
        } else if (clip_to_ground(b)) {
            w.blocks.push_back(b);
        }
    }
}

// What the looks need to know of the plane.
struct Kit {
    float length = 1.0f; // nose to tail, u
    float size = 1.0f;   // size_of(length)
    bool jet = false;
    bool wing_engines = false;
    int blades = 2;
};

// --- What tears off ------------------------------------------------------------------------------

// Splits `m` at x = `at` on one wing's side: the wing's blocks inboard stay in `keep` with all the
// others, those outboard go to `off` (a block across it is cut there; a strut goes by its middle).
void split_wing(const Piece& m, Part wing, float at, Piece& keep, Piece& off) {
    const float side = side_of(wing);
    const float station = std::abs(at);
    for (const Block& b : m) {
        if (b.part != wing) {
            keep.push_back(b);
            continue;
        }
        const Bounds bb = bounds_of(b);
        const float inner = side < 0.0f ? -bb.hi.x : bb.lo.x;
        const float outer = side < 0.0f ? -bb.lo.x : bb.hi.x;
        Block low;
        Block high;
        if (outer <= station) {
            keep.push_back(b);
        } else if (inner >= station) {
            off.push_back(b);
        } else if (!is_strut(b) && cut(b, 0, side * station, low, high)) {
            keep.push_back(side < 0.0f ? high : low);
            off.push_back(side < 0.0f ? low : high);
        } else {
            (std::abs(bb.mid().x) > station ? off : keep).push_back(b);
        }
    }
}

// The blocks a torn part takes with it from `m` (`off`), and what's left (`keep`). A twin's whole
// wing (`wing_engines`) takes the engine on it too, and the gear under that engine.
void tear(const Piece& m, const Torn& t, bool wing_engines, Piece& keep, Piece& off) {
    switch (t.what) {
    case TornPart::Wing:
        for (const Block& b : m) {
            const bool same_side = (bounds_of(b).mid().x < 0.0f) == (side_of(t.part) < 0.0f);
            const bool its_engine =
                wing_engines && ((is_engine(b.part) && side_of(b.part) == side_of(t.part)) ||
                                 (is_gear(b) && same_side));
            (b.part == t.part || its_engine ? off : keep).push_back(b);
        }
        return;
    case TornPart::Wingtip:
        split_wing(m, t.part, side_of(t.part) * t.from * half_span(m, t.part), keep, off);
        return;
    case TornPart::Wheels:
        for (const Block& b : m) {
            (is_gear(b) ? off : keep).push_back(b);
        }
        return;
    case TornPart::Propeller:
        for (const Block& b : m) {
            (is_spinner(b) && b.part == t.part ? off : keep).push_back(b);
        }
        return;
    case TornPart::Tail:
        for (const Block& b : m) {
            (b.part == Part::Tail ? off : keep).push_back(b);
        }
        return;
    }
    keep = m;
}

// The model's blocks still on the plane after the air.
[[nodiscard]] Piece still_on(const std::vector<Block>& model, std::uint32_t parts) {
    Piece m;
    m.reserve(model.size() + 8);
    for (const Block& b : model) {
        if ((part_bit(b.part) & parts) != 0u) {
            m.push_back(b);
        }
    }
    return m;
}

// --- The skin of a Shallow wreck -----------------------------------------------------------------

// A skin panel torn out of a Shallow wreck: the model's block it was on, where on it (a and c of
// point_in), and its paint. The same for the same seed, so the wreck's gaps and the panels lying
// along the path agree.
struct SkinGap {
    std::size_t block = 0;
    float a0 = 0.0f;
    float a1 = 1.0f;
    float c0 = 0.0f;
    float c1 = 1.0f;
    Rgb8 colour{};
};

// 1 to 3 of them, on the body, the tail cone and the inner wings (never on what tore off).
[[nodiscard]] std::vector<SkinGap> skin_gaps(const std::vector<Block>& model, std::uint32_t parts,
                                             const std::vector<Torn>& torn, std::uint32_t seed) {
    std::vector<SkinGap> out;
    std::array<bool, 2> wing_gone{false, false};
    std::array<float, 2> station{1e9f, 1e9f}; // where a wingtip tore off, |x|
    bool tail_gone = false;
    for (const Torn& t : torn) {
        const std::size_t s = side_index(side_of(t.part));
        if (t.what == TornPart::Wing) {
            wing_gone[s] = true;
        } else if (t.what == TornPart::Wingtip) {
            station[s] = t.from * half_span(still_on(model, parts), t.part);
        }
        tail_gone = tail_gone || t.what == TornPart::Tail;
    }
    const std::vector<std::size_t> body = body_blocks(model);
    const Block* cone = biggest(model, Part::Tail);
    struct Spot {
        std::size_t block;
        bool wing;
    };
    std::vector<Spot> spots;
    for (std::size_t i = 0; i < model.size(); ++i) {
        const Block& b = model[i];
        if ((part_bit(b.part) & parts) == 0u) {
            continue;
        }
        if (is_panel(b) && !wing_gone[side_index(side_of(b.part))]) {
            spots.push_back({i, true});
        } else if (std::find(body.begin(), body.end(), i) != body.end() ||
                   (!tail_gone && &b == cone)) {
            spots.push_back({i, false});
        }
    }
    if (spots.empty()) {
        return out;
    }
    Rng rng(seed, kSkinStream);
    const std::size_t n = 1u + pick(rng, 3);
    // A few tries for each (a spot on a wing can have no room inboard of a torn tip), and at
    // least one on the body if no try found room.
    for (std::size_t k = 0; k < 4 * n && out.size() < n; ++k) {
        Spot spot = spots[pick(rng, spots.size())];
        if (k + 1 == 4 * n && out.empty()) {
            const auto body_spot =
                std::find_if(spots.begin(), spots.end(), [](const Spot& sp) { return !sp.wing; });
            if (body_spot != spots.end()) {
                spot = *body_spot;
            }
        }
        const Block& b = model[spot.block];
        const std::array<float, 3> len = edge_lengths(b);
        SkinGap g;
        g.block = spot.block;
        g.colour = b.colour;
        if (spot.wing) {
            // On the inner part of the panel, and inboard of where a wingtip tore off.
            const float da = std::clamp(between(rng, 1.4f, 2.1f) / len[0], 0.05f, 0.3f);
            const float dc = std::clamp(between(rng, 1.2f, 1.8f) / len[1], 0.15f, 0.6f);
            g.a0 = between(rng, 0.08f, std::max(0.08f, 0.45f - da));
            g.c0 = between(rng, 0.1f, std::max(0.1f, 0.9f - dc));
            g.a1 = g.a0 + da;
            g.c1 = g.c0 + dc;
            const float x0 = std::abs(point_in(b, 0.0f, 0.5f, 1.0f).x);
            const float x1 = std::abs(point_in(b, 1.0f, 0.5f, 1.0f).x);
            if (x1 <= x0 + 0.01f) {
                continue; // not a panel running root to tip
            }
            const float a_tip = (station[side_index(side_of(b.part))] - 0.5f - x0) / (x1 - x0);
            if (a_tip < g.a1) {
                g.a1 = a_tip;
                g.a0 = std::max(0.0f, a_tip - da);
            }
            if (g.a1 <= g.a0 + 0.01f) {
                continue; // no room inboard of the torn tip
            }
        } else {
            const float da = std::clamp(between(rng, 1.0f, 1.5f) / len[0], 0.2f, 0.7f);
            const float dc = std::clamp(between(rng, 1.3f, 2.0f) / len[1], 0.08f, 0.4f);
            g.a0 = between(rng, 0.15f, std::max(0.15f, 0.85f - da));
            g.c0 = between(rng, 0.15f, std::max(0.15f, 0.85f - dc));
            g.a1 = g.a0 + da;
            g.c1 = g.c0 + dc;
        }
        out.push_back(g);
    }
    return out;
}

// A thin block laid over the top of `b` (a and c as point_in), standing `proud` u above it.
[[nodiscard]] Block over_top(const Block& b, float a0, float a1, float c0, float c1, float proud,
                             Rgb8 colour) {
    const float up = std::max(0.1f, edge_lengths(b)[2]);
    Block d = sub_block(b, a0, a1, c0, c1, 0.5f, 1.0f + proud / up);
    d.colour = colour;
    d.detail = false;
    return d;
}

// The slide's marks on the skin, as thin blocks laid over it: streaks along the wings' chord, some
// scratched through to bare metal and some sooty, a sooty scraped band along the bottom of the
// body and the tail cone, and a streak or two on top of the body.
void scratch_skin(Piece& m, Rng& rng) {
    const std::vector<std::size_t> body = body_blocks(m);
    const Block* cone_ptr = biggest(m, Part::Tail);
    const std::size_t cone =
        cone_ptr == nullptr ? m.size() : static_cast<std::size_t>(cone_ptr - m.data());
    const std::size_t count = m.size();
    const auto streak_colour = [&rng](Rgb8 paint) {
        return chance(rng, 0.5f) ? blend(paint, kBareMetal, 0.6f) : blend(paint, kStreakSoot, 0.6f);
    };
    for (std::size_t i = 0; i < count; ++i) {
        const Block b = m[i];
        const std::array<float, 3> len = edge_lengths(b);
        if (is_panel(b)) {
            const int streaks = std::clamp(static_cast<int>(std::lround(len[0] / 3.0f)), 1, 7);
            for (int k = 0; k < streaks; ++k) {
                const float da = std::clamp(between(rng, 0.8f, 1.2f) / len[0], 0.02f, 0.25f);
                const float a0 = between(rng, 0.03f, 0.97f - da);
                m.push_back(over_top(b, a0, a0 + da, between(rng, 0.0f, 0.35f),
                                     between(rng, 0.6f, 1.0f), 0.05f, streak_colour(b.colour)));
            }
            continue;
        }
        const bool is_body = std::find(body.begin(), body.end(), i) != body.end();
        if (!is_body && i != cone) {
            continue;
        }
        // The scraped band along the bottom, a little proud of the sides so it shows on them.
        Block band = sub_block(b, -0.04f, 1.04f, -0.01f, 1.01f, 0.0f, between(rng, 0.3f, 0.42f));
        band.colour = blend(b.colour, kStreakSoot, 0.55f);
        m.push_back(band);
        const float da = std::clamp(0.8f / std::max(0.1f, len[0]), 0.1f, 0.5f);
        const float a0 = between(rng, 0.2f, std::max(0.2f, 0.8f - da));
        m.push_back(over_top(b, a0, a0 + da, between(rng, 0.0f, 0.4f), between(rng, 0.55f, 1.0f),
                             0.05f, streak_colour(b.colour)));
    }
}

// --- Steep: a pile of scrap ----------------------------------------------------------------------

// A block cut into pieces along its edges, about `size` u each way (1 to 6 a way, at least 2 in
// all unless it's small already), the cuts nudged by the seed.
void chunk_block(const Block& b, float size, Rng& rng, Piece& out) {
    const std::array<float, 3> len = edge_lengths(b);
    std::array<int, 3> n{};
    std::size_t longest = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        n[i] = std::clamp(static_cast<int>(std::lround(len[i] / size * between(rng, 0.8f, 1.25f))),
                          1, 6);
        if (len[i] > len[longest]) {
            longest = i;
        }
    }
    if (n[0] * n[1] * n[2] < 2 && len[longest] > 0.6f * size) {
        n[longest] = 2;
    }
    std::array<std::array<float, 7>, 3> at{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto ni = static_cast<std::size_t>(n[i]);
        at[i][0] = 0.0f;
        at[i][ni] = 1.0f;
        for (std::size_t k = 1; k < ni; ++k) {
            at[i][k] = (static_cast<float>(k) + between(rng, -0.3f, 0.3f)) / static_cast<float>(ni);
        }
    }
    for (std::size_t i = 0; i < static_cast<std::size_t>(n[0]); ++i) {
        for (std::size_t j = 0; j < static_cast<std::size_t>(n[1]); ++j) {
            for (std::size_t k = 0; k < static_cast<std::size_t>(n[2]); ++k) {
                out.push_back(sub_block(b, at[0][i], at[0][i + 1], at[1][j], at[1][j + 1], at[2][k],
                                        at[2][k + 1]));
            }
        }
    }
}

// What sticks out of the heap whole, so you can tell roughly what it was.
enum class Sticks : std::uint8_t { Tail, WingStub, Propeller };

constexpr float kGoneShare = 0.3f;    // of a steep wreck's chunks, buried out of sight
constexpr float kChunkShrink = 0.82f; // a chunk's size against its cut

Wreck scrap_pile(const Piece& m, const Kit& kit, Rng& rng) {
    Wreck w;
    w.look = WreckLook::Steep;
    const float length = kit.length;
    const float radius = std::clamp(0.33f * length, 5.0f, 15.0f); // the heap's, across
    const float deep = 0.85f * radius;                            // and along
    const float tall = std::clamp(0.15f * length, 2.6f, 6.5f);
    // How high the heap is at (x, y): highest in the middle, down to the ground at its rim.
    const auto mound = [&](float x, float y) {
        const float r2 = (x * x) / (radius * radius) + (y * y) / (deep * deep);
        return tall * std::max(0.0f, 1.0f - r2);
    };
    // The plane's footprint squeezed into the heap's, so the pieces lie roughly where they were:
    // the engine at the front, the tail at the back, the wings to the sides.
    float span = 0.0f;
    for (const Block& b : m) {
        for (const Vec3& c : b.corners) {
            span = std::max(span, std::abs(c.x));
        }
    }
    const float kx = radius / std::max(radius, span);
    const float ky = deep / std::max(deep, 0.5f * length);

    // What could stick out, then two or three of those (all there are when fewer).
    const Block* cone = biggest(m, Part::Tail);
    std::array<const Block*, 2> panel{};
    for (const Block& b : m) {
        if (!is_panel(b)) {
            continue;
        }
        const Block*& best = panel[side_index(side_of(b.part))];
        if (best == nullptr || volume_of(b) > volume_of(*best)) {
            best = &b;
        }
    }
    std::vector<const Block*> spinners;
    for (const Block& b : m) {
        if (is_spinner(b)) {
            spinners.push_back(&b);
        }
    }
    // The tail, when it's there, always (it says most what the plane was); then one or both of a
    // wing stub and the propeller.
    std::vector<Sticks> can;
    if (panel[0] != nullptr || panel[1] != nullptr) {
        can.push_back(Sticks::WingStub);
    }
    if (!kit.jet && kit.blades > 0 && !spinners.empty()) {
        can.push_back(Sticks::Propeller);
    }
    if (can.size() == 2) {
        if (chance(rng, 0.5f)) {
            std::swap(can[0], can[1]);
        }
        if (cone != nullptr && chance(rng, 0.45f)) {
            can.pop_back();
        }
    }
    if (cone != nullptr) {
        can.push_back(Sticks::Tail);
    }
    const auto sticks = [&can](Sticks s) {
        return std::find(can.begin(), can.end(), s) != can.end();
    };

    Piece rest;    // what goes into chunks
    Piece upright; // what sticks out, posed
    const Block* stub_panel = nullptr;
    float stub_share = 0.0f;
    bool stub_root_low = true; // a = 0 is the root
    if (sticks(Sticks::WingStub)) {
        const std::size_t s = panel[0] != nullptr && panel[1] != nullptr ? pick(rng, 2)
                              : panel[0] != nullptr                      ? 0u
                                                                         : 1u;
        stub_panel = panel[s];
        // About a quarter to a third of the plane's length, so a bomber's isn't a whole wing.
        stub_share = std::min(0.65f, between(rng, 0.24f, 0.34f) * length /
                                         std::max(1.0f, edge_lengths(*stub_panel)[0]));
        stub_root_low = std::abs(point_in(*stub_panel, 0.0f, 0.5f, 0.5f).x) <
                        std::abs(point_in(*stub_panel, 1.0f, 0.5f, 0.5f).x);
    }
    const Block* prop = nullptr;
    if (sticks(Sticks::Propeller)) {
        prop = spinners[pick(rng, spinners.size())];
    }
    float cone_cut = 0.0f;
    bool cone_rear_high = true; // c = 1 is the back of the tail cone
    if (sticks(Sticks::Tail)) {
        cone_cut = between(rng, 0.35f, 0.55f);
        cone_rear_high = point_in(*cone, 0.5f, 1.0f, 0.5f).y < point_in(*cone, 0.5f, 0.0f, 0.5f).y;
    }

    // The tail: the back of the tail cone with the tailplane and fin on it, rising out of the back
    // of the heap.
    Piece tail;
    // The wing stub: the inner part of a wing, out of one side, its tip raised.
    Piece stub;
    // The propeller: its spinner and bent blades, pointing up out of the front.
    Piece spin;
    for (const Block& b : m) {
        if (sticks(Sticks::Tail) && b.part == Part::Tail) {
            if (&b == cone) {
                const float c0 = cone_rear_high ? cone_cut : 0.0f;
                const float c1 = cone_rear_high ? 1.0f : 1.0f - cone_cut;
                tail.push_back(sub_block(b, 0.0f, 1.0f, c0, c1, 0.0f, 1.0f));
                rest.push_back(cone_rear_high
                                   ? sub_block(b, 0.0f, 1.0f, 0.0f, cone_cut, 0.0f, 1.0f)
                                   : sub_block(b, 0.0f, 1.0f, 1.0f - cone_cut, 1.0f, 0.0f, 1.0f));
            } else {
                Block t = b;
                thicken(t);
                tail.push_back(t);
            }
        } else if (&b == stub_panel) {
            const float a0 = stub_root_low ? 0.0f : 1.0f - stub_share;
            const float a1 = stub_root_low ? stub_share : 1.0f;
            stub.push_back(sub_block(b, a0, a1, 0.0f, 1.0f, 0.0f, 1.0f));
            rest.push_back(stub_root_low
                               ? sub_block(b, stub_share, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f)
                               : sub_block(b, 0.0f, 1.0f - stub_share, 0.0f, 1.0f, 0.0f, 1.0f));
        } else if (&b == prop) {
            spin.push_back(b);
        } else {
            rest.push_back(b);
        }
    }
    if (!tail.empty()) {
        const float cf = cone_rear_high ? cone_cut : 1.0f - cone_cut;
        const Vec3 pivot = point_in(*cone, 0.5f, cf, 0.5f);
        shift_piece(tail, mul(pivot, -1.0f));
        turn_piece(tail, {},
                   {between(rng, -25.0f, 25.0f), -between(rng, 35.0f, 60.0f),
                    either(rng) * between(rng, 5.0f, 25.0f)});
        const float x = between(rng, -0.2f, 0.2f) * radius;
        const float y = -between(rng, 0.3f, 0.45f) * deep;
        shift_piece(tail, {x, y, 0.6f * mound(x, y)});
        append(upright, tail);
    }
    if (!stub.empty()) {
        const float side = side_of(stub_panel->part);
        const Vec3 pivot = point_in(stub.front(), stub_root_low ? 0.0f : 1.0f, 0.5f, 0.5f);
        shift_piece(stub, mul(pivot, -1.0f));
        turn_piece(stub, {},
                   {between(rng, -30.0f, 30.0f), between(rng, -10.0f, 10.0f),
                    -side * between(rng, 20.0f, 40.0f)});
        const float x = side * between(rng, 0.35f, 0.5f) * radius;
        const float y = between(rng, -0.3f, 0.2f) * deep;
        shift_piece(stub, {x, y, 0.7f * mound(x, y)});
        append(upright, stub);
    }
    if (!spin.empty()) {
        Bounds eb;
        float cowl = 1.0f;
        if (part_bounds(m, prop->part, eb)) {
            cowl = 0.5f * (eb.hi.x - eb.lo.x);
        }
        add_blades(spin, spin.front(), std::min(cowl, 2.2f), between(rng, 0.0f, 360.0f), kit.blades,
                   rng);
        const Vec3 pivot = centre_of(spin.front());
        shift_piece(spin, mul(pivot, -1.0f));
        turn_piece(
            spin, {},
            {between(rng, -35.0f, 35.0f), between(rng, 20.0f, 55.0f), between(rng, -20.0f, 20.0f)});
        const float x = between(rng, -0.25f, 0.25f) * radius;
        const float y = between(rng, 0.35f, 0.55f) * deep;
        shift_piece(spin, {x, y, mound(x, y) + 0.5f});
        append(upright, spin);
    }

    // Everything else in chunks (about a third of them went into the ground), tumbled and dropped
    // into a low heap, a few lying out past its rim; each a shade lighter or darker than the next,
    // some smeared with dirt, so they part.
    Piece broken;
    for (const Block& b : rest) {
        chunk_block(b, 2.2f * kit.size, rng, broken);
    }
    Piece chunks;
    chunks.reserve(broken.size() + upright.size() + 4);
    for (const Block& c : broken) {
        if (!chance(rng, kGoneShare)) {
            chunks.push_back(c);
        }
    }
    for (Block& c : chunks) {
        const Vec3 was = centre_of(c);
        // A little smaller than its cut, so the dark inside of the heap shows between them.
        for (Vec3& k : c.corners) {
            k = lerp(was, k, kChunkShrink);
        }
        float x = was.x * kx + between(rng, -0.3f, 0.3f) * radius;
        float y = was.y * ky + between(rng, -0.3f, 0.3f) * deep;
        const float r = std::sqrt((x * x) / (radius * radius) + (y * y) / (deep * deep));
        const float rim = between(rng, 0.9f, 1.15f);
        if (r > rim) {
            x *= rim / r;
            y *= rim / r;
        }
        const float z = mound(x, y) * between(rng, 0.45f, 1.0f);
        // Out at the rim they lie flatter.
        const float tumble = 75.0f * std::min(1.0f, 0.35f + mound(x, y) / tall);
        Piece one{c};
        turn_piece(one, was,
                   {between(rng, 0.0f, 360.0f), between(rng, -tumble, tumble),
                    between(rng, -tumble, tumble)});
        shift_piece(one, sub({x, y, z}, was));
        c = one.front();
        const float shade = between(rng, 0.76f, 1.12f);
        c.colour = shade < 1.0f ? blend(c.colour, Rgb8{}, 1.0f - shade)
                                : blend(c.colour, Rgb8{255, 255, 255}, 0.5f * (shade - 1.0f));
        if (chance(rng, 0.12f)) {
            c.colour = blend(c.colour, kStreakSoot, 0.4f);
        }
    }
    // The heap's dark inside: torn metal and fittings in shadow under the chunks.
    for (int i = 0; i < 4; ++i) {
        const float x = between(rng, -0.35f, 0.35f) * radius;
        const float y = between(rng, -0.35f, 0.35f) * deep;
        const float hx = between(rng, 0.2f, 0.32f) * radius;
        const float hy = between(rng, 0.2f, 0.32f) * deep;
        Block core =
            box(x - hx, x + hx, y - hy, y + hy, 0.0f, 0.7f * mound(x, y), kScrap, Part::Fuselage);
        Piece one{core};
        turn_piece(one, {x, y, 0.0f}, {between(rng, 0.0f, 90.0f), 0.0f, 0.0f});
        chunks.push_back(one.front());
    }
    append(chunks, upright);
    find_fires(chunks, w, {0.0f, 0.5f * deep, 0.5f * tall});
    settle(chunks, w, false);
    return w;
}

// --- Middle: torn up -----------------------------------------------------------------------------

Wreck torn_up(const Piece& m, const Kit& kit, std::uint32_t seed, Rng& rng) {
    Wreck w;
    w.look = WreckLook::Middle;
    const float length = kit.length;
    const float sz = kit.size;
    const Wave wave = path_wave(length, seed);

    // Where it snaps: a little behind the wing, but in front of where the tail starts, so the
    // whole tail goes with the tail half, and well in front of the tail's end.
    float wing_back = 0.0f;
    bool any_wing = false;
    float tail_end = 0.0f;
    float join = -1e9f;
    for (const Block& b : m) {
        const Bounds bb = bounds_of(b);
        if (is_panel(b)) {
            wing_back = any_wing ? std::min(wing_back, bb.lo.y) : bb.lo.y;
            any_wing = true;
        }
        if (b.part == Part::Tail) {
            join = std::max(join, bb.hi.y);
        }
        tail_end = std::min(tail_end, bb.lo.y);
    }
    if (!any_wing) {
        wing_back = -0.05f * length;
    }
    const float y_break = std::max(
        {wing_back - between(rng, 0.5f, 1.5f) * sz, join + 0.3f, tail_end + 0.3f * length});
    const Block* main = biggest(m, Part::Fuselage);
    const float z_mid = main == nullptr ? 0.0f : bounds_of(*main).mid().z;
    const float body = body_width(m);

    // The pieces: the front half, the tail half, each side's wing (a biplane's upper and lower
    // panels apart; a twin's engine on its lower wing) and a twin's engine whose wing was lost.
    Piece front;
    Piece back;
    std::array<Piece, 2> lower;
    std::array<Piece, 2> upper;
    std::array<Piece, 2> loose;
    const std::array<bool, 2> has_wing{has_part(m, Part::LeftWing), has_part(m, Part::RightWing)};
    // A biplane's panels lie at two heights; a monoplane's (even a shoulder wing's) at one.
    std::array<float, 2> panel_lo{1e9f, 1e9f};
    std::array<float, 2> panel_hi{-1e9f, -1e9f};
    for (const Block& b : m) {
        if (is_panel(b)) {
            const std::size_t s = side_index(side_of(b.part));
            panel_lo[s] = std::min(panel_lo[s], bounds_of(b).mid().z);
            panel_hi[s] = std::max(panel_hi[s], bounds_of(b).mid().z);
        }
    }
    for (const Block& b : m) {
        const Bounds bb = bounds_of(b);
        if (is_gear(b) || is_strut(b)) {
            continue; // broken off
        }
        if (is_wing(b.part)) {
            const std::size_t s = side_index(side_of(b.part));
            const bool biplane = panel_hi[s] - panel_lo[s] > 2.0f;
            const bool high = biplane && bb.mid().z > 0.5f * (panel_lo[s] + panel_hi[s]);
            (high ? upper[s] : lower[s]).push_back(b);
            continue;
        }
        if (is_engine(b.part) && kit.wing_engines) {
            const std::size_t s = side_index(side_of(b.part));
            (has_wing[s] ? lower[s] : loose[s]).push_back(b);
            continue;
        }
        Block lo;
        Block hi;
        if (bb.lo.y >= y_break) {
            front.push_back(b);
        } else if (bb.hi.y <= y_break) {
            back.push_back(b);
        } else if (cut(b, 1, y_break, lo, hi)) {
            back.push_back(lo);
            front.push_back(hi);
        } else {
            (bb.mid().y >= y_break ? front : back).push_back(b);
        }
    }
    for (Block& b : back) {
        if (b.part == Part::Tail) {
            thicken(b);
        }
    }
    if (!kit.jet) {
        const auto any_turn = [](Rng& r) { return between(r, 0.0f, 360.0f); };
        blades_on(front, kit.blades, any_turn, rng);
        for (std::size_t s = 0; s < 2; ++s) {
            blades_on(lower[s], kit.blades, any_turn, rng);
            blades_on(loose[s], kit.blades, any_turn, rng);
        }
    }

    // The front half dug in nose down.
    const Pose front_pose{between(rng, -8.0f, 8.0f), -between(rng, 8.0f, 15.0f),
                          either(rng) * between(rng, 3.0f, 10.0f)};
    turn_piece(front, {}, front_pose);
    Bounds fb;
    float drop = 0.0f;
    if (solid_bounds(front, fb)) {
        drop = -fb.lo.z - between(rng, 0.4f, 0.9f) * sz;
    }
    shift_piece(front, {0.0f, 0.0f, drop});
    Vec3 snap = pose_point({0.0f, y_break, z_mid}, front_pose);
    snap.z += drop;

    // The tail half a little behind, along the path, turned aside at a kink.
    if (!back.empty()) {
        const Vec3 pivot{0.0f, y_break, z_mid};
        turn_piece(back, pivot,
                   {either(rng) * between(rng, 20.0f, 45.0f), between(rng, -4.0f, 6.0f),
                    either(rng) * between(rng, 0.0f, 25.0f)});
        const float gap = between(rng, 0.14f, 0.24f) * length;
        const float d = std::max(0.0f, -snap.y) + gap;
        shift_piece(back, sub({wave.at(d), snap.y - gap, snap.z}, pivot));
        lay_piece(back, 0.15f);
    }

    // The wings ripped off, lying beside it, clear of the body: one swung back, the other back a
    // little or forward, some flipped over, a biplane's upper panel thrown a little farther.
    const std::size_t swung = pick(rng, 2);
    const auto lay_wing = [&](Piece& p, float side, bool high) {
        if (p.empty()) {
            return;
        }
        bend_wing(p, wing_on(side), between(rng, 0.5f, 0.75f), between(rng, -8.0f, 12.0f),
                  between(rng, -15.0f, 15.0f), 0.0f);
        Bounds bb;
        if (!solid_bounds(p, bb)) {
            return;
        }
        if (chance(rng, 0.45f)) {
            turn_piece(p, bb.mid(), {0.0f, 180.0f, 0.0f}); // over on its back
            (void)solid_bounds(p, bb);
        }
        float root = std::abs(bb.mid().x);
        for (const Block& b : p) {
            if (!b.detail) {
                for (const Vec3& c : b.corners) {
                    root = std::min(root, std::abs(c.x));
                }
            }
        }
        const Vec3 pivot{side * root, bb.mid().y, bb.lo.z};
        const float sweep =
            side_index(side) == swung ? between(rng, 15.0f, 40.0f) : between(rng, -20.0f, 20.0f);
        turn_piece(p, pivot, {side * sweep, 0.0f, 0.0f});
        const float out =
            (high ? between(rng, 2.0f, 3.0f) : between(rng, 1.0f, 2.0f)) * body + 1.0f * sz;
        const float aft = (high ? between(rng, 0.2f, 0.4f) : between(rng, 0.0f, 0.2f)) * length;
        shift_piece(p, {side * out, -aft, 0.0f});
        lay_piece(p, 0.1f);
    };
    for (std::size_t s = 0; s < 2; ++s) {
        const float side = s == 0 ? -1.0f : 1.0f;
        lay_wing(lower[s], side, false);
        lay_wing(upper[s], side, true);
        if (!loose[s].empty()) {
            shift_piece(loose[s], {side * between(rng, 1.0f, 3.0f) * sz, 0.0f, 0.0f});
            lay_piece(loose[s], 0.1f);
        }
    }

    Piece all = front;
    append(all, back);
    for (std::size_t s = 0; s < 2; ++s) {
        append(all, lower[s]);
        append(all, upper[s]);
        append(all, loose[s]);
    }
    knock_about(all, 0.01f * length, rng);
    find_fires(all, w, {0.0f, 0.3f * length, 0.0f});
    settle(all, w, true);
    return w;
}

// --- Shallow: scratched up -----------------------------------------------------------------------

Wreck scratched(Piece m, const Kit& kit, const std::vector<Block>& model,
                const std::vector<Torn>& torn, const std::vector<SkinGap>& gaps, Rng& rng) {
    Wreck w;
    w.look = WreckLook::Shallow;
    const float length = kit.length;

    // The skin: the slide's scratches and soot, and the dark gaps of the panels torn out.
    scratch_skin(m, rng);
    for (const SkinGap& g : gaps) {
        m.push_back(over_top(model[g.block], g.a0, g.a1, g.c0, g.c1, 0.1f, kSkinGapColour));
    }
    // What tore off is gone: it lies along the drag path (wreck_bits).
    for (const Torn& t : torn) {
        Piece keep;
        Piece off;
        tear(m, t, kit.wing_engines, keep, off);
        m = std::move(keep);
    }
    for (Block& b : m) {
        if (b.part == Part::Tail) {
            thicken(b);
        }
    }

    // A little bent and kinked, as it slid.
    const float pitch = -between(rng, 2.0f, 5.0f);
    const float bank = either(rng) * between(rng, 2.0f, 6.0f);
    const float yaw = between(rng, -12.0f, 12.0f);
    Bounds e1;
    Bounds e2;
    const bool has_e1 = part_bounds(m, Part::Engine, e1);
    const bool has_e2 = part_bounds(m, Part::Engine2, e2);
    const float nacelle_l = has_e1 && kit.wing_engines ? -e1.lo.x : 0.0f;
    const float nacelle_r = has_e2 && kit.wing_engines ? e2.hi.x : 0.0f;
    const bool left_up = chance(rng, 0.5f);
    for (const Part wing : {Part::LeftWing, Part::RightWing}) {
        const bool up = (wing == Part::LeftWing) == left_up;
        bend_wing(m, wing, between(rng, 0.5f, 0.75f), between(rng, 2.0f, 8.0f),
                  up ? -between(rng, 6.0f, 16.0f) : between(rng, -8.0f, 4.0f),
                  wing == Part::LeftWing ? nacelle_l : nacelle_r);
    }
    if (!kit.jet) {
        break_back(m, between(rng, 0.0f, 3.0f), either(rng) * between(rng, 3.0f, 9.0f));
    }
    knock_about(m, 0.006f * length, rng);
    const std::vector<std::size_t> body = body_blocks(m);
    if (!kit.jet) {
        // Stopped with no blade pointing straight down into the ground.
        const int n = kit.blades;
        blades_on(
            m, n,
            [n](Rng& r) {
                return n % 2 == 0 ? between(r, -30.0f, 30.0f) : 90.0f + between(r, -25.0f, 25.0f);
            },
            rng);
    }

    // On its belly: posed, then lowered so the body sits a little into the soil.
    const Pose pose{yaw, pitch, bank};
    float belly = 0.0f;
    bool first = true;
    for (const std::size_t i : body) {
        for (const Vec3& c : m[i].corners) {
            const float z = pose_point(c, pose).z;
            belly = first ? z : std::min(belly, z);
            first = false;
        }
    }
    if (first) {
        Bounds bb;
        if (solid_bounds(m, bb)) {
            belly = bb.lo.z;
        }
    }
    constexpr float kSinkU = 0.25f;
    turn_piece(m, {}, pose);
    shift_piece(m, {0.0f, 0.0f, -belly - kSinkU});
    // A twin's engine whose wing was lost in the air lies on the ground beside it.
    for (const Part engine : {Part::Engine, Part::Engine2}) {
        if (!kit.wing_engines || has_part(m, wing_on(side_of(engine)))) {
            continue;
        }
        Bounds eb;
        if (!part_bounds(m, engine, eb) || eb.lo.z <= 0.0f) {
            continue;
        }
        for (Block& b : m) {
            if (b.part == engine) {
                move_block(b, {0.0f, 0.0f, -eb.lo.z - 0.15f});
            }
        }
    }
    find_fires(m, w, pose_point({0.0f, 0.4f * length, 0.0f}, pose));
    settle(m, w, true);
    return w;
}

} // namespace

float model_length(const std::vector<Block>& model) noexcept {
    if (model.empty()) {
        return 0.0f;
    }
    float lo = model.front().corners[0].y;
    float hi = lo;
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            lo = std::min(lo, c.y);
            hi = std::max(hi, c.y);
        }
    }
    return hi - lo;
}

std::vector<Torn> torn_parts(const std::vector<Block>& model, bool jet, WreckLook look,
                             std::uint32_t parts, std::uint32_t seed) {
    std::vector<Torn> out;
    if (look != WreckLook::Shallow) {
        return out;
    }
    const Piece m = still_on(model, parts);
    if (m.empty()) {
        return out;
    }
    const std::array<bool, 2> wing{has_part(m, Part::LeftWing), has_part(m, Part::RightWing)};
    std::array<bool, 2> spinner{false, false};
    for (const Block& b : m) {
        if (is_spinner(b)) {
            spinner[side_index(side_of(b.part))] = true;
        }
    }
    const bool twin = wing_engines(m, jet);
    Rng rng(seed, kTornStream);
    if (wing[0] || wing[1]) {
        const std::size_t s = wing[0] && wing[1] ? pick(rng, 2) : wing[0] ? 0u : 1u;
        Torn t;
        t.part = s == 0 ? Part::LeftWing : Part::RightWing;
        t.what = chance(rng, 0.45f) ? TornPart::Wing : TornPart::Wingtip;
        if (t.what == TornPart::Wing && twin) {
            spinner[s] = false; // its propeller goes with the wing and its engine
        }
        if (t.what == TornPart::Wingtip) {
            // Past the middle of the span, and outboard of a twin's engine.
            float least = 0.5f;
            const float span = half_span(m, t.part);
            Bounds eb;
            if (twin && span > 0.0f && part_bounds(m, s == 0 ? Part::Engine : Part::Engine2, eb)) {
                least =
                    std::max(least, std::max(std::abs(eb.lo.x), std::abs(eb.hi.x)) / span + 0.08f);
            }
            t.from = std::clamp(between(rng, 0.55f, 0.72f), least, 0.85f);
        }
        out.push_back(t);
    }
    if (!jet && has_gear(m)) {
        out.push_back({TornPart::Wheels, Part::Fuselage, 0.0f});
    }
    if (!jet && (spinner[0] || spinner[1])) {
        const std::size_t s = spinner[0] && spinner[1] ? pick(rng, 2) : spinner[0] ? 0u : 1u;
        out.push_back({TornPart::Propeller, s == 0 ? Part::Engine : Part::Engine2, 0.0f});
    }
    if (has_part(m, Part::Tail)) {
        out.push_back({TornPart::Tail, Part::Tail, 0.0f});
    }
    for (std::size_t i = out.size(); i > 1; --i) {
        std::swap(out[i - 1], out[pick(rng, i)]);
    }
    out.resize(std::min(out.size(), std::size_t{1} + pick(rng, 3)));
    return out;
}

Wreck crumple(const std::vector<Block>& model, WreckLook look, std::uint32_t parts,
              std::uint32_t seed, bool jet, int blades) {
    Piece m = still_on(model, parts);
    if (m.empty()) {
        Wreck w;
        w.look = look;
        return w;
    }
    Kit kit;
    kit.length = model_length(model);
    kit.size = size_of(kit.length);
    kit.jet = jet;
    kit.wing_engines = wing_engines(m, jet);
    kit.blades = jet ? 0 : std::max(0, blades);
    Rng rng(seed, kCrumpleStream);
    switch (look) {
    case WreckLook::Steep:
        return scrap_pile(m, kit, rng);
    case WreckLook::Middle:
        return torn_up(m, kit, seed, rng);
    case WreckLook::Shallow: {
        const std::vector<Torn> torn = torn_parts(model, jet, look, parts, seed);
        return scratched(std::move(m), kit, model, torn, skin_gaps(model, parts, torn, seed), rng);
    }
    }
    return {};
}

Wreck wreck_of(PlaneId id, WreckLook look, std::uint32_t parts, std::uint32_t seed) {
    const PlaneType& t = plane_type(id);
    return crumple(airframe_model(t.model), look, parts, seed, t.jet, propeller_blades(id));
}

namespace {

constexpr float kCharSoft = 0.4f; // how wide the edge of the char is, as a share of the wreck

// The share of the way from the fire's start to the wreck's farthest block that this block lies.
[[nodiscard]] float fire_distance(const Wreck& w, Vec3 at) noexcept {
    float best = -1.0f;
    for (int i = 0; i < std::max(1, w.fires); ++i) {
        const float r = distance(at, w.fire[static_cast<std::size_t>(i)]);
        best = best < 0.0f ? r : std::min(best, r);
    }
    return best;
}

[[nodiscard]] float farthest(const Wreck& w) noexcept {
    float most = 0.1f;
    for (const Block& b : w.blocks) {
        most = std::max(most, fire_distance(w, centre_of(b)));
    }
    return most;
}

[[nodiscard]] float char_of(float share, float char01) noexcept {
    const float c = std::clamp(char01, 0.0f, 1.0f);
    if (c >= 1.0f) {
        return 1.0f; // a shell all over, the farthest block too
    }
    return std::clamp((c * (1.0f + kCharSoft) - share) / kCharSoft, 0.0f, 1.0f);
}

// The colour a block ends as: soot, a little ashen on some blocks, and never lighter than its
// paint.
[[nodiscard]] Rgb8 shell_of(const Block& b) noexcept {
    const Vec3 c = centre_of(b);
    const std::uint64_t h = hash2(0x5007u, static_cast<int>(std::lround(c.x * 4.0f)),
                                  static_cast<int>(std::lround(c.y * 4.0f)),
                                  static_cast<std::uint64_t>(std::lround(c.z * 4.0f)));
    const float ash = 0.5f * static_cast<float>(h % 1000u) / 1000.0f;
    const Rgb8 shell = blend(kShellSoot, kShellAsh, ash);
    return {std::min(shell.r, b.colour.r), std::min(shell.g, b.colour.g),
            std::min(shell.b, b.colour.b)};
}

} // namespace

float block_char(const Wreck& wreck, const Block& block, float char01) noexcept {
    return char_of(fire_distance(wreck, centre_of(block)) / farthest(wreck), char01);
}

std::vector<Block> char_model(const Wreck& wreck, float char01) {
    std::vector<Block> out = wreck.blocks;
    const float most = farthest(wreck);
    for (Block& b : out) {
        const float k = char_of(fire_distance(wreck, centre_of(b)) / most, char01);
        if (k <= 0.0f) {
            continue;
        }
        b.colour = blend(b.colour, shell_of(b), k);
    }
    return out;
}

DragPath drag_path(const std::vector<Block>& model, WreckLook look, float angle_deg,
                   float heading_deg, std::uint32_t seed) {
    DragPath p;
    if (look == WreckLook::Steep || model.empty()) {
        return p;
    }
    const float length = model_length(model);
    p.length_u = drag_path_length(look, angle_deg, length);
    p.width_u = std::max(2.0f, body_width(model) * (look == WreckLook::Shallow ? 1.35f : 1.0f));
    const Wave wave = path_wave(length, seed);
    const float step = std::max(0.5f, length / 16.0f);
    const int n = std::max(1, static_cast<int>(std::ceil(p.length_u / step)));
    const Pose pose = wreck_pose(heading_deg);
    p.points.reserve(static_cast<std::size_t>(n) + 1u);
    for (int i = 0; i <= n; ++i) {
        const float d = std::min(p.length_u, static_cast<float>(i) * step);
        const Vec3 g = pose_point({wave.at(d), -d, 0.0f}, pose);
        p.points.push_back({g.x, g.y});
    }
    return p;
}

void drag_path_at(const DragPath& path, float d_u, GroundPt& at, GroundPt& across) noexcept {
    at = {};
    across = {1.0f, 0.0f};
    if (path.points.empty()) {
        return;
    }
    at = path.points.front();
    float left = std::max(0.0f, d_u);
    for (std::size_t i = 1; i < path.points.size(); ++i) {
        const GroundPt a = path.points[i - 1];
        const GroundPt b = path.points[i];
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float seg = std::hypot(dx, dy);
        if (seg <= 1e-6f) {
            continue;
        }
        across = {dy / seg, -dx / seg};
        const float t = std::min(1.0f, left / seg);
        at = {a.x + dx * t, a.y + dy * t};
        if (left <= seg) {
            return;
        }
        left -= seg;
    }
}

float drag_path_distance(const DragPath& path, float x, float y) noexcept {
    if (path.points.empty()) {
        return 1e9f;
    }
    float best = std::hypot(x - path.points.front().x, y - path.points.front().y);
    for (std::size_t i = 1; i < path.points.size(); ++i) {
        const GroundPt a = path.points[i - 1];
        const GroundPt b = path.points[i];
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float seg2 = dx * dx + dy * dy;
        const float t = seg2 <= 1e-12f
                            ? 0.0f
                            : std::clamp(((x - a.x) * dx + (y - a.y) * dy) / seg2, 0.0f, 1.0f);
        best = std::min(best, std::hypot(x - (a.x + dx * t), y - (a.y + dy * t)));
    }
    return best;
}

namespace {

// The plane's colours, for the bits: each block's colour, as often as it's big.
struct Palette {
    std::vector<Rgb8> colours;
    std::vector<float> weights;
    float total = 0.0f;

    void add_colour(Rgb8 c, float weight) {
        for (std::size_t i = 0; i < colours.size(); ++i) {
            if (colours[i] == c) {
                weights[i] += weight;
                total += weight;
                return;
            }
        }
        colours.push_back(c);
        weights.push_back(weight);
        total += weight;
    }
    [[nodiscard]] Rgb8 pick_colour(Rng& rng) const noexcept {
        if (colours.empty()) {
            return kScrap;
        }
        float at = rng.next_float() * total;
        for (std::size_t i = 0; i < colours.size(); ++i) {
            at -= weights[i];
            if (at < 0.0f) {
                return colours[i];
            }
        }
        return colours.back();
    }
};

// A small model laid on the ground: tilted, then lifted so its lowest corner is at z = 0.
std::vector<Block> laid(std::vector<Block> m, float pitch, float bank) {
    float low = 0.0f;
    bool first = true;
    for (Block& b : m) {
        for (Vec3& c : b.corners) {
            c = bank_by(pitch_by(c, pitch), bank);
            low = first ? c.z : std::min(low, c.z);
            first = false;
        }
    }
    for (Block& b : m) {
        move_block(b, {0.0f, 0.0f, -low});
    }
    return m;
}

// A piece moved so the middle of its footprint is over (0, 0).
std::vector<Block> centred(std::vector<Block> m) {
    Bounds bb;
    if (solid_bounds(m, bb)) {
        shift_piece(m, {-bb.mid().x, -bb.mid().y, 0.0f});
    }
    return m;
}

// Knocks a bit's corners about by up to `amount` u.
void dent(Block& b, float amount, Rng& rng) {
    for (Vec3& c : b.corners) {
        c = add(c, {between(rng, -amount, amount), between(rng, -amount, amount),
                    between(rng, -0.6f * amount, 0.6f * amount)});
    }
}

std::vector<Block> panel_bit(float s, Rgb8 colour, Rng& rng) {
    const float w = s * between(rng, 1.3f, 2.1f);
    const float l = s * between(rng, 1.7f, 2.8f);
    Block b = box(-0.5f * w, 0.5f * w, -0.5f * l, 0.5f * l, 0.0f, 0.3f * s, colour, Part::Fuselage);
    dent(b, 0.18f * s, rng);
    return laid({b}, between(rng, -14.0f, 14.0f), between(rng, -14.0f, 14.0f));
}

std::vector<Block> fragment_bit(float s, Rgb8 colour, Rng& rng) {
    const float e = s * between(rng, 0.7f, 1.2f);
    Block b =
        box(-0.5f * e, 0.5f * e, -0.35f * e, 0.35f * e, 0.0f, 0.6f * e, colour, Part::Fuselage);
    dent(b, 0.2f * e, rng);
    return laid({b}, between(rng, -30.0f, 30.0f), between(rng, -30.0f, 30.0f));
}

std::vector<Block> wheel_bit(float s, Rng& rng) {
    const float r = 0.95f * s;
    std::vector<Block> m;
    m.push_back(box(-r, r, -0.45f * r, 0.45f * r, 0.0f, 0.55f * r, kTyre, Part::Fuselage));
    m.push_back(box(-0.45f * r, 0.45f * r, -r, r, 0.0f, 0.55f * r, kTyre, Part::Fuselage));
    m.push_back(
        box(-0.3f * r, 0.3f * r, -0.3f * r, 0.3f * r, 0.55f * r, 0.72f * r, kHub, Part::Fuselage));
    return laid(std::move(m), 0.0f, between(rng, 0.0f, 16.0f));
}

std::vector<Block> wing_piece_bit(float s, Rgb8 colour, Rng& rng) {
    const float len = s * between(rng, 3.5f, 5.5f);
    const float c0 = s * between(rng, 2.6f, 3.4f);
    const float c1 = 0.8f * c0;
    const float t = 0.5f * s;
    Block b = hexa({Vec3{0.0f, -0.5f * c0, 0.0f}, Vec3{len, -0.5f * c1, 0.0f},
                    Vec3{len, 0.5f * c1, 0.0f}, Vec3{0.0f, 0.5f * c0, 0.0f}},
                   {Vec3{0.0f, -0.5f * c0, t}, Vec3{len, -0.5f * c1, t}, Vec3{len, 0.5f * c1, t},
                    Vec3{0.0f, 0.5f * c0, t}},
                   colour, Part::Fuselage);
    // The torn end is ragged.
    for (const std::size_t i : {std::size_t{0}, std::size_t{3}, std::size_t{4}, std::size_t{7}}) {
        b.corners[i] = add(b.corners[i], {between(rng, -0.6f * s, 0.6f * s),
                                          between(rng, -0.3f * s, 0.3f * s), 0.0f});
    }
    move_block(b, {-0.5f * len, 0.0f, 0.0f});
    return laid({b}, between(rng, -8.0f, 8.0f), either(rng) * between(rng, 8.0f, 24.0f));
}

std::vector<Block> tail_fin_bit(float s, Rgb8 colour, Rng& rng) {
    const float h = 2.8f * s;
    const float root = 3.2f * s;
    const float tip = 1.6f * s;
    const float t = 0.4f * s;
    // Upright, swept back, then lying on its side.
    Block b = hexa({Vec3{-0.5f * t, -0.5f * root, 0.0f}, Vec3{0.5f * t, -0.5f * root, 0.0f},
                    Vec3{0.5f * t, 0.5f * root, 0.0f}, Vec3{-0.5f * t, 0.5f * root, 0.0f}},
                   {Vec3{-0.5f * t, -0.5f * root - 0.8f * s, h},
                    Vec3{0.5f * t, -0.5f * root - 0.8f * s, h},
                    Vec3{0.5f * t, -0.5f * root - 0.8f * s + tip, h},
                    Vec3{-0.5f * t, -0.5f * root - 0.8f * s + tip, h}},
                   colour, Part::Fuselage);
    return laid({b}, between(rng, -6.0f, 6.0f), either(rng) * between(rng, 78.0f, 88.0f));
}

std::vector<Block> intake_lip_bit(float s, Rgb8 colour, Rng& rng) {
    std::vector<Block> m;
    const float t = 0.35f * s;
    m.push_back(box(0.0f, 2.2f * s, 0.0f, t, 0.0f, t, colour, Part::Fuselage));
    m.push_back(box(0.0f, t, 0.0f, 1.5f * s, 0.0f, t, colour, Part::Fuselage));
    for (Block& b : m) {
        move_block(b, {-1.1f * s, -0.75f * s, 0.0f});
    }
    return laid(std::move(m), between(rng, -10.0f, 10.0f), between(rng, -10.0f, 10.0f));
}

// Where the bits go: `d` u along the path, `aside` u across it.
void put_on_path(WreckBit& bit, const DragPath& path, float d, float aside) {
    GroundPt at;
    GroundPt across;
    drag_path_at(path, d, at, across);
    bit.dx = at.x + across.x * aside;
    bit.dy = at.y + across.y * aside;
}

// Whether a piece holds a biplane's wing panels, at two heights.
[[nodiscard]] bool biplane_piece(const Piece& p) noexcept {
    float lo = 1e9f;
    float hi = -1e9f;
    for (const Block& b : p) {
        if (is_panel(b)) {
            lo = std::min(lo, bounds_of(b).mid().z);
            hi = std::max(hi, bounds_of(b).mid().z);
        }
    }
    return hi - lo > 2.0f;
}

// The parts torn off a Shallow wreck, as bits: the plane's own blocks, centred and laid on the
// ground. The wheels come as one bit for each side's gear, but for a side whose whole wing tore
// off (`wing_gone`, left and right) with the gear under its engine; a twin's whole wing brings its
// engine, its propeller's blades bent, and that gear folded up under it.
void torn_bits(const Piece& m, const Torn& t, bool wing_engines, std::array<bool, 2> wing_gone,
               int blades, float heading_deg, Rng& rng, std::vector<WreckBit>& out) {
    Piece keep;
    Piece off;
    tear(m, t, wing_engines, keep, off);
    if (off.empty()) {
        return;
    }
    WreckBit bit;
    bit.torn = true;
    bit.part = t.part;
    switch (t.what) {
    case TornPart::Wing:
    case TornPart::Wingtip: {
        bit.kind = BitKind::Wing;
        Piece p = centred(std::move(off));
        const bool engine =
            std::any_of(p.begin(), p.end(), [](const Block& b) { return is_engine(b.part); });
        // The gear under a twin's engine folds up under the wing.
        float under = 1e9f;
        for (const Block& b : p) {
            if (is_panel(b)) {
                under = std::min(under, bounds_of(b).lo.z);
            }
        }
        for (Block& b : p) {
            if (is_gear(b) && under < 1e8f) {
                for (Vec3& c : b.corners) {
                    c.z = under + (c.z - under) * 0.25f;
                }
            }
        }
        if (biplane_piece(p)) {
            // A biplane's panels and struts fold together, less over an engine between them.
            squash_piece(p, engine ? 0.5f : 0.3f);
        }
        blades_on(p, blades, [](Rng& r) { return between(r, 0.0f, 360.0f); }, rng);
        const bool flipped = chance(rng, 0.4f);
        bit.blocks = laid(std::move(p), (flipped ? 180.0f : 0.0f) + between(rng, -5.0f, 5.0f),
                          between(rng, -6.0f, 6.0f));
        bit.pose = {heading_deg + between(rng, -70.0f, 70.0f), 0.0f, 0.0f};
        out.push_back(std::move(bit));
        return;
    }
    case TornPart::Wheels:
        bit.kind = BitKind::Wheel;
        for (const float side : {-1.0f, 1.0f}) {
            if (wing_gone[side_index(side)]) {
                continue; // that gear went with its wing
            }
            Piece p;
            for (const Block& b : off) {
                if ((bounds_of(b).mid().x < 0.0f) == (side < 0.0f)) {
                    p.push_back(b);
                }
            }
            if (p.empty()) {
                continue;
            }
            WreckBit one = bit;
            one.blocks = laid(centred(std::move(p)), between(rng, -10.0f, 10.0f),
                              side * between(rng, 70.0f, 90.0f));
            one.pose = {between(rng, 0.0f, 360.0f), 0.0f, 0.0f};
            out.push_back(std::move(one));
        }
        return;
    case TornPart::Propeller: {
        bit.kind = BitKind::Propeller;
        Bounds eb;
        float cowl = 1.0f;
        if (part_bounds(m, t.part, eb)) {
            cowl = 0.5f * (eb.hi.x - eb.lo.x);
        }
        add_blades(off, off.front(), std::min(cowl, 2.2f), between(rng, 0.0f, 360.0f), blades, rng);
        const Vec3 hub = centre_of(off.front());
        shift_piece(off, mul(hub, -1.0f));
        // Lying flat on its blades, the bends turned up.
        bit.blocks =
            laid(std::move(off), -90.0f + between(rng, -12.0f, 12.0f), between(rng, -12.0f, 12.0f));
        bit.pose = {between(rng, 0.0f, 360.0f), 0.0f, 0.0f};
        out.push_back(std::move(bit));
        return;
    }
    case TornPart::Tail: {
        bit.kind = BitKind::Tail;
        for (Block& b : off) {
            thicken(b);
        }
        // Upright, leaning, or now and then on its side.
        const float lean =
            chance(rng, 0.3f) ? between(rng, 70.0f, 90.0f) : between(rng, 8.0f, 30.0f);
        bit.blocks = laid(centred(std::move(off)), between(rng, -6.0f, 6.0f), either(rng) * lean);
        bit.pose = {heading_deg + between(rng, -60.0f, 60.0f), 0.0f, 0.0f};
        out.push_back(std::move(bit));
        return;
    }
    }
}

} // namespace

std::vector<WreckBit> wreck_bits(const std::vector<Block>& model, bool jet, WreckLook look,
                                 float angle_deg, float heading_deg, std::uint32_t seed,
                                 std::uint32_t parts, int blades) {
    std::vector<WreckBit> bits;
    if (look == WreckLook::Steep || model.empty()) {
        return bits;
    }
    const Piece m = still_on(model, parts);
    if (m.empty()) {
        return bits;
    }
    const DragPath path = drag_path(model, look, angle_deg, heading_deg, seed);
    const std::vector<Torn> torn = torn_parts(model, jet, look, parts, seed);
    const std::vector<SkinGap> gaps =
        look == WreckLook::Shallow ? skin_gaps(model, parts, torn, seed) : std::vector<SkinGap>{};
    Rng rng(seed, kBitsStream);
    const float length = model_length(model);
    const float s = std::clamp(std::sqrt(length / 20.0f), 0.85f, 1.6f); // a bomber's are bigger
    // Behind the wreck, clear of its burnt patch (a stubby plane's wide wings reach far).
    const float span = std::max(half_span(m, Part::LeftWing), half_span(m, Part::RightWing));
    const float start = std::max(0.8f * length, 0.8f * span + 4.5f);
    const float reach = std::max(start + 0.1f * length, path.length_u);
    const float wide = path.width_u;

    // The torn-off parts first, on the path, from just behind the wreck. A twin's whole wing takes
    // its engine and the gear under it.
    const bool twin = wing_engines(m, jet);
    std::array<bool, 2> wing_gone{false, false};
    for (const Torn& t : torn) {
        if (twin && t.what == TornPart::Wing) {
            wing_gone[side_index(side_of(t.part))] = true;
        }
    }
    const std::size_t torn_n = torn.size();
    for (std::size_t i = 0; i < torn_n; ++i) {
        const std::size_t before = bits.size();
        torn_bits(m, torn[i], twin, wing_gone, jet ? 0 : blades, heading_deg, rng, bits);
        const float slot =
            (static_cast<float>(i) + between(rng, 0.2f, 0.8f)) / static_cast<float>(torn_n);
        const float d = start + (0.85f * reach - start) * slot;
        float side = either(rng);
        for (std::size_t k = before; k < bits.size(); ++k) {
            // Each side's wheel a little apart.
            put_on_path(bits[k], path, d + 0.12f * length * static_cast<float>(k - before),
                        side * between(rng, 0.0f, 0.3f * wide + 0.08f * length));
            side = -side;
        }
    }

    // How many strewn bits, by the angle: 9 or 10 at 0 degrees down to 1 or 2 at kWreckSteepDeg.
    const float t = std::clamp(angle_deg / kWreckSteepDeg, 0.0f, 1.0f);
    const int count =
        std::clamp(static_cast<int>(std::floor(9.5f - 8.5f * t + rng.next_float())), 1, 10);

    Palette paint;
    Palette wings;
    Rgb8 fin = kScrap;
    float fin_tall = -1.0f;
    Rgb8 light = kScrap;
    int lightest = -1;
    for (const Block& b : m) {
        if (b.part == Part::Cockpit) {
            continue;
        }
        const float v = volume_of(b);
        paint.add_colour(b.colour, v);
        if (is_wing(b.part)) {
            wings.add_colour(b.colour, v);
        }
        const Bounds bb = bounds_of(b);
        if (b.part == Part::Tail && bb.size().z > fin_tall) {
            fin_tall = bb.size().z;
            fin = b.colour;
        }
        const int lum = b.colour.r + b.colour.g + b.colour.b;
        if (b.part == Part::Fuselage && lum > lightest) {
            lightest = lum;
            light = b.colour;
        }
    }

    // Which: the skin panels torn out of a Shallow wreck first, in their own paint; then at most
    // one big one (a wheel off a Middle wreck's broken gear, or a piece of wing; on a jet a tail
    // fin); the rest panels and fragments (on a jet, panels and an intake lip).
    struct Strewn {
        BitKind kind;
        Rgb8 colour;
        bool has_colour;
    };
    std::vector<Strewn> kinds;
    for (const SkinGap& g : gaps) {
        if (static_cast<int>(kinds.size()) < count) {
            kinds.push_back({BitKind::Panel, g.colour, true});
        }
    }
    if (static_cast<int>(kinds.size()) < count) {
        if (jet) {
            if (chance(rng, 0.5f) && has_part(m, Part::Tail)) {
                kinds.push_back({BitKind::TailFin, fin, true});
            }
        } else if (look == WreckLook::Middle) {
            if (chance(rng, 0.65f)) {
                kinds.push_back(
                    {has_gear(m) && chance(rng, 0.6f) ? BitKind::Wheel : BitKind::WingPiece, kScrap,
                     false});
            }
        } else if (chance(rng, 0.4f)) {
            kinds.push_back({BitKind::WingPiece, kScrap, false});
        }
    }
    bool lip = false;
    while (static_cast<int>(kinds.size()) < count) {
        if (jet) {
            const bool now = !lip && chance(rng, 0.5f);
            kinds.push_back({now ? BitKind::IntakeLip : BitKind::Panel, kScrap, false});
            lip = lip || now;
        } else {
            kinds.push_back(
                {chance(rng, 0.55f) ? BitKind::Panel : BitKind::Fragment, kScrap, false});
        }
    }
    // Shuffled along the path, so the big ones and the skin panels aren't always first.
    for (std::size_t i = kinds.size(); i > 1; --i) {
        std::swap(kinds[i - 1], kinds[pick(rng, i)]);
    }

    for (std::size_t i = 0; i < kinds.size(); ++i) {
        WreckBit bit;
        bit.kind = kinds[i].kind;
        const float slot = (static_cast<float>(i) + rng.next_float()) / static_cast<float>(count);
        // Along the path, spreading a little wider the farther out.
        const float d = start + (reach - start) * slot;
        const float aside = (rng.next_float() - 0.5f) * 2.0f *
                            (0.5f * wide + 0.16f * length * (0.3f + 0.7f * slot));
        put_on_path(bit, path, d, aside);
        bit.pose = {between(rng, 0.0f, 360.0f), 0.0f, 0.0f};
        switch (bit.kind) {
        case BitKind::Panel:
            bit.blocks =
                panel_bit(s, kinds[i].has_colour ? kinds[i].colour : paint.pick_colour(rng), rng);
            break;
        case BitKind::Fragment:
            bit.blocks = fragment_bit(s, chance(rng, 0.25f) ? kScrap : paint.pick_colour(rng), rng);
            break;
        case BitKind::Wheel:
            bit.blocks = wheel_bit(s, rng);
            break;
        case BitKind::WingPiece:
            bit.blocks = wing_piece_bit(
                s, wings.colours.empty() ? paint.pick_colour(rng) : wings.pick_colour(rng), rng);
            break;
        case BitKind::TailFin:
            bit.blocks = tail_fin_bit(s, fin, rng);
            break;
        case BitKind::IntakeLip:
            bit.blocks = intake_lip_bit(s, light, rng);
            break;
        case BitKind::Propeller:
        case BitKind::Wing:
        case BitKind::Tail:
            bit.blocks = fragment_bit(s, kScrap, rng); // only ever torn off, never strewn
            break;
        }
        bits.push_back(std::move(bit));
    }
    return bits;
}

CrashWreck crash_wreck(PlaneId id, float angle_deg, float heading_deg, std::uint32_t parts,
                       std::uint32_t seed) {
    return crash_wreck(id, wreck_look(angle_deg), angle_deg, heading_deg, parts, seed);
}

CrashWreck crash_wreck(PlaneId id, WreckLook look, float angle_deg, float heading_deg,
                       std::uint32_t parts, std::uint32_t seed, Look paint) {
    const PlaneType& t = plane_type(id);
    const std::vector<Block> model = airframe_model(t.model, paint);
    const int blades = propeller_blades(id);
    CrashWreck c;
    c.wreck = crumple(model, look, parts, seed, t.jet, blades);
    c.path = drag_path(model, look, angle_deg, heading_deg, seed);
    c.bits = wreck_bits(model, t.jet, look, angle_deg, heading_deg, seed, parts, blades);
    return c;
}

} // namespace wof
