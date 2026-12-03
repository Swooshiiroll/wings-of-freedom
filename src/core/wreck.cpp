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

// The wreck and its bits draw from their own streams of the seed, so one doesn't follow the other.
constexpr std::uint64_t kCrumpleStream = 0xc4a5u;
constexpr std::uint64_t kBitsStream = 0xb175u;

constexpr Rgb8 kBlade = kBladeColour; // a propeller's blades, bare metal
constexpr Rgb8 kTyre{36, 36, 34};
constexpr Rgb8 kHub{150, 150, 144};
constexpr Rgb8 kScrap{58, 56, 52}; // torn metal and fittings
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

void move_block(Block& b, Vec3 by) noexcept {
    for (Vec3& c : b.corners) {
        c = add(c, by);
    }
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

// How a wreck is crumpled: its look's pose and bends, drawn from the seed.
struct Plan {
    float pitch = 0.0f; // the whole wreck's, nose down negative
    float bank = 0.0f;
    float yaw = 0.0f;        // turned from the heading as it came to rest
    float bury = 0.0f;       // Steep, Middle: how far back from the nose the ground cuts
    bool belly = false;      // Shallow: the ground at the belly instead
    float tail_droop = 0.0f; // the back broken where the tail starts: + droops it
    float tail_yaw = 0.0f;   // and turns it aside
    float jitter = 0.0f;     // how far the corners are knocked about, as a share of the length
    std::array<float, 2> wing_break{}; // per side (left, right): where the wing bends, of the span
    std::array<float, 2> sweep{};      // the outer wing turned back (+) or forward (-)
    std::array<float, 2> droop{};      // and bent down (+) or up (-)
    bool blades = false;               // the propeller's blades, bent back
    float blade_turn = 0.0f;           // the propeller's turn from level
    bool slump = false;                // a biplane's upper wing comes down onto the lower
};

Plan plan_for(WreckLook look, float nose_len, float length, bool twin, bool jet, Rng& rng) {
    Plan p;
    // How far the nose went in: an engine's length on a single, a share of the plane on a twin or
    // a jet (whose engines are behind).
    const auto bury_by = [&](float single, float other) {
        return twin || jet ? other * length : single * nose_len;
    };
    switch (look) {
    case WreckLook::Steep:
        p.pitch = -between(rng, 58.0f, 70.0f);
        p.bank = either(rng) * between(rng, 0.0f, 8.0f);
        p.yaw = between(rng, -6.0f, 6.0f);
        p.bury = bury_by(0.8f, 0.2f);
        p.tail_yaw = between(rng, -5.0f, 5.0f);
        p.jitter = 0.02f;
        p.slump = true;
        for (std::size_t s = 0; s < 2; ++s) {
            p.wing_break[s] = between(rng, 0.25f, 0.5f);
            p.sweep[s] = -between(rng, 8.0f, 28.0f);
            p.droop[s] = between(rng, 4.0f, 24.0f);
        }
        break;
    case WreckLook::Middle:
        p.pitch = -between(rng, 15.0f, 21.0f);
        p.bank = either(rng) * between(rng, 3.0f, 10.0f);
        p.yaw = between(rng, -8.0f, 8.0f);
        p.bury = bury_by(1.0f, 0.14f);
        p.tail_droop = -p.pitch * between(rng, 0.7f, 1.1f);
        p.tail_yaw = either(rng) * between(rng, 5.0f, 14.0f);
        p.jitter = 0.012f;
        for (std::size_t s = 0; s < 2; ++s) {
            p.wing_break[s] = between(rng, 0.45f, 0.7f);
            p.sweep[s] = between(rng, 4.0f, 16.0f);
            p.droop[s] = between(rng, -18.0f, 22.0f);
        }
        p.blades = !jet;
        p.blade_turn = 90.0f + between(rng, -30.0f, 30.0f); // one blade up out of the ground
        break;
    case WreckLook::Shallow: {
        p.pitch = -between(rng, 2.0f, 5.0f);
        p.bank = either(rng) * between(rng, 2.0f, 7.0f);
        p.yaw = between(rng, -12.0f, 12.0f);
        p.belly = true;
        p.tail_droop = between(rng, 0.0f, 3.0f);
        p.tail_yaw = either(rng) * between(rng, 6.0f, 14.0f);
        p.jitter = 0.009f;
        const std::size_t up = (rng.next_u32() & 1u) != 0u ? 1u : 0u;
        for (std::size_t s = 0; s < 2; ++s) {
            p.wing_break[s] = between(rng, 0.5f, 0.75f);
            p.sweep[s] = between(rng, 3.0f, 12.0f);
            p.droop[s] = s == up ? -between(rng, 8.0f, 22.0f) : between(rng, -12.0f, 6.0f);
        }
        p.blades = !jet;
        p.blade_turn = between(rng, -30.0f, 30.0f);
        break;
    }
    }
    return p;
}

// Bends a wing's outer part: each of its blocks outboard of the break turns about the break line,
// and a block across the break is cut there first.
void bend_wing(std::vector<Block>& m, Part wing, float side, const Plan& plan, float nacelle) {
    Bounds wb;
    if (!part_bounds(m, wing, wb)) {
        return;
    }
    const std::size_t s = side < 0.0f ? 0u : 1u;
    const float span = side < 0.0f ? -wb.lo.x : wb.hi.x;
    // Outboard of a twin's engine, and short of the tip.
    const float at = std::min(std::max(plan.wing_break[s] * span, nacelle + 1.0f), 0.85f * span);
    const Vec3 pivot{side * at, wb.mid().y, wb.mid().z};
    const auto turned = [&](Vec3 c) {
        return add(pivot,
                   yaw_by(bank_by(sub(c, pivot), side * plan.droop[s]), side * plan.sweep[s]));
    };
    const auto bend = [&](Block& b) {
        for (Vec3& c : b.corners) {
            c = turned(c);
        }
    };
    std::vector<Block> out;
    out.reserve(m.size() + 8);
    for (const Block& b : m) {
        if (b.part != wing) {
            out.push_back(b);
            continue;
        }
        const Bounds bb = bounds_of(b);
        const float inner = side < 0.0f ? -bb.hi.x : bb.lo.x; // nearest the fuselage
        const float outer = side < 0.0f ? -bb.lo.x : bb.hi.x;
        if (outer <= at) {
            out.push_back(b);
            continue;
        }
        if (inner >= at) {
            Block o = b;
            bend(o);
            out.push_back(o);
            continue;
        }
        Block low;
        Block high;
        if (!cut(b, 0, side * at, low, high)) {
            Block o = b;
            if (std::abs(bb.mid().x) > at) {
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
void break_back(std::vector<Block>& m, float droop, float yaw) {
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
    std::vector<Block> out;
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
void knock_about(std::vector<Block>& m, float amount, Rng& rng) {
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

// The propeller's blades on a spinner, stopped at `turn` degrees from level and bent from about
// halfway out: the first well back, the other less, or a little forward. Drawn longer than real
// (about 2.3 cowlings across), or the bend would hide behind the cowling.
void add_blades(std::vector<Block>& m, const Block& spinner, float cowl_half, float turn,
                Rng& rng) {
    const Bounds sb = bounds_of(spinner);
    const Vec3 hub = sb.mid();
    const float radius = std::max(4.2f, 2.3f * cowl_half);
    const float root = 0.4f * (sb.hi.x - sb.lo.x);
    const float knee = 0.55f * radius;
    const float chord = std::max(0.9f, 0.24f * radius);
    constexpr Vec3 kAft{0.0f, -1.0f, 0.0f};
    constexpr Vec3 kFore{0.0f, 1.0f, 0.0f};
    for (int i = 0; i < 2; ++i) {
        const float phi = (turn + 180.0f * static_cast<float>(i)) * kDegToRad;
        const Vec3 out{std::cos(phi), 0.0f, std::sin(phi)};
        const Vec3 across{-std::sin(phi), 0.0f, std::cos(phi)};
        const float bend =
            (i == 0 ? between(rng, 35.0f, 75.0f) : between(rng, -25.0f, 40.0f)) * kDegToRad;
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

// The biggest block of `part`: the main fuselage block, which the body is measured against.
[[nodiscard]] const Block* biggest(const std::vector<Block>& m, Part part) noexcept {
    const Block* best = nullptr;
    float most = -1.0f;
    for (const Block& b : m) {
        if (b.part == part && volume_of(b) > most) {
            most = volume_of(b);
            best = &b;
        }
    }
    return best;
}

// A biplane's upper wing comes down: the struts give way and it slumps onto the fuselage and the
// engines, so the two wings crumple together. Heights between the wings are squeezed into the
// smaller gap; the lower wing and everything under it stay. Nothing happens to a monoplane.
void slump_upper_wing(std::vector<Block>& m) {
    const Block* body = biggest(m, Part::Fuselage);
    if (body == nullptr) {
        return;
    }
    const Bounds bb = bounds_of(*body);
    const float body_top = bb.hi.z;
    bool lower = false;
    bool upper = false;
    float lower_top = 0.0f; // the lower wings' top
    float upper_bottom = 0.0f;
    float floor_z = body_top; // what the upper wing comes down onto
    for (const Block& b : m) {
        const Bounds k = bounds_of(b);
        if (b.part == Part::Engine || b.part == Part::Engine2) {
            floor_z = std::max(floor_z, k.hi.z);
        }
        if (!is_wing(b.part) || k.size().z > 1.5f) {
            continue; // a strut
        }
        if (k.mid().z < bb.mid().z) {
            lower_top = lower ? std::max(lower_top, k.hi.z) : k.hi.z;
            lower = true;
        } else if (k.lo.z > body_top - 0.05f) {
            upper_bottom = upper ? std::min(upper_bottom, k.lo.z) : k.lo.z;
            upper = true;
        }
    }
    if (!lower || !upper || upper_bottom <= floor_z || upper_bottom <= lower_top + 0.1f) {
        return;
    }
    const float drop = upper_bottom - floor_z;
    const float squeeze = (floor_z - lower_top) / (upper_bottom - lower_top);
    const auto slumped = [&](float z) {
        if (z <= lower_top) {
            return z;
        }
        return z >= upper_bottom ? z - drop : lower_top + (z - lower_top) * squeeze;
    };
    for (Block& b : m) {
        // The wings and their struts, and the cabane struts on top of the fuselage.
        const bool above_body = b.part == Part::Fuselage && bounds_of(b).lo.z >= body_top - 0.05f;
        if (!is_wing(b.part) && !above_body) {
            continue;
        }
        for (Vec3& c : b.corners) {
            c.z = slumped(c.z);
        }
    }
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

Wreck crumple(const std::vector<Block>& model, WreckLook look, std::uint32_t parts,
              std::uint32_t seed, bool jet) {
    Wreck w;
    w.look = look;
    Rng rng(seed, kCrumpleStream);
    std::vector<Block> m;
    m.reserve(model.size() + 8);
    for (const Block& b : model) {
        if ((part_bit(b.part) & parts) != 0u) {
            m.push_back(b);
        }
    }
    if (m.empty()) {
        return w;
    }
    const float length = model_length(model);
    float front = m.front().corners[0].y;
    for (const Block& b : m) {
        front = std::max(front, bounds_of(b).hi.y);
    }
    Bounds e1;
    Bounds e2;
    const bool has_e1 = part_bounds(m, Part::Engine, e1);
    const bool has_e2 = part_bounds(m, Part::Engine2, e2);
    const bool twin = has_e2;
    const float nose_len = has_e1 ? front - e1.lo.y : 0.15f * length;
    // The fire starts at the engines, wherever they are (a jet's are at the tail).
    std::array<Vec3, 2> fire{};
    int fires = 0;
    if (has_e1) {
        fire[static_cast<std::size_t>(fires++)] = e1.mid();
    }
    if (has_e2) {
        fire[static_cast<std::size_t>(fires++)] = e2.mid();
    }
    if (fires == 0) {
        fire[0] = {0.0f, front - 0.1f * length, 0.0f};
        fires = 1;
    }
    const Plan plan = plan_for(look, nose_len, length, twin, jet, rng);

    for (Block& b : m) {
        if (b.part == Part::Tail) {
            thicken(b);
        }
    }
    if (plan.slump) {
        slump_upper_wing(m);
    }
    // The wings bend outboard of a twin's engines.
    const float nacelle_l = has_e1 && twin ? -e1.lo.x : 0.0f;
    const float nacelle_r = has_e2 ? e2.hi.x : 0.0f;
    bend_wing(m, Part::LeftWing, -1.0f, plan, nacelle_l);
    bend_wing(m, Part::RightWing, 1.0f, plan, nacelle_r);
    if (!jet) {
        break_back(m, plan.tail_droop, plan.tail_yaw);
    }
    knock_about(m, plan.jitter * length, rng);
    if (plan.blades) {
        const std::size_t n = m.size();
        for (std::size_t i = 0; i < n; ++i) {
            const Block spinner = m[i];
            if (spinner.colour != kSpinnerColour ||
                (spinner.part != Part::Engine && spinner.part != Part::Engine2)) {
                continue;
            }
            const Bounds& eb = spinner.part == Part::Engine ? e1 : e2;
            const float cowl = 0.5f * (eb.hi.x - eb.lo.x);
            add_blades(m, spinner, std::min(cowl, 2.2f), plan.blade_turn, rng);
        }
    }

    // Laid down: posed, then lowered onto the ground.
    const Pose pose{plan.yaw, plan.pitch, plan.bank};
    // The body: the big fuselage blocks on the centreline (a belly box under the top one counts;
    // gear, a gondola or a fairing don't).
    std::vector<const Block*> body;
    float mid_z = 0.0f;
    if (const Block* main = biggest(m, Part::Fuselage); main != nullptr) {
        Bounds zs = bounds_of(*main);
        for (const Block& b : m) {
            const Bounds bb = bounds_of(b);
            if (b.part == Part::Fuselage && volume_of(b) >= 0.25f * volume_of(*main) &&
                std::abs(bb.mid().x) < 1.5f) {
                body.push_back(&b);
                zs.take(bb.lo);
                zs.take(bb.hi);
            }
        }
        mid_z = zs.mid().z;
    }
    float drop = 0.0f;
    if (plan.belly) {
        float belly = 0.0f;
        bool first = true;
        for (const Block* b : body) {
            for (const Vec3& c : b->corners) {
                const float z = pose_point(c, pose).z;
                belly = first ? z : std::min(belly, z);
                first = false;
            }
        }
        constexpr float kSinkU = 0.25f; // into the soil
        drop = -belly - kSinkU;
    } else {
        drop = -pose_point({0.0f, front - plan.bury, mid_z}, pose).z;
    }
    for (Block& b : m) {
        for (Vec3& c : b.corners) {
            c = pose_point(c, pose);
            c.z += drop;
        }
    }
    for (int i = 0; i < fires; ++i) {
        Vec3& f = fire[static_cast<std::size_t>(i)];
        f = pose_point(f, pose);
        f.z += drop;
    }
    // A twin's engine whose wing was lost in the air lies on the ground beside it (a jet's are in
    // its body).
    for (const Part engine : {Part::Engine, Part::Engine2}) {
        const Part wing = engine == Part::Engine ? Part::LeftWing : Part::RightWing;
        if (!twin || jet || (part_bit(wing) & parts) != 0u) {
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

    // The nose and body go into the ground; wings and the tail are pressed flat against it, so a
    // part that wasn't lost always shows.
    w.blocks.reserve(m.size());
    for (Block& b : m) {
        if (is_wing(b.part) || b.part == Part::Tail) {
            press_onto_ground(b);
            w.blocks.push_back(b);
        } else if (clip_to_ground(b)) {
            w.blocks.push_back(b);
        }
    }
    w.fire = fire;
    w.fires = fires;
    return w;
}

Wreck wreck_of(PlaneId id, WreckLook look, std::uint32_t parts, std::uint32_t seed) {
    const PlaneType& t = plane_type(id);
    return crumple(plane_model(t.model), look, parts, seed, t.jet);
}

namespace {

constexpr float kCharSoft = 0.4f; // how wide the edge of the char is, as a share of the wreck

// The share of the way from the fire's start to the wreck's farthest block that this block lies.
[[nodiscard]] float fire_distance(const Wreck& w, Vec3 at) noexcept {
    float best = -1.0f;
    for (int i = 0; i < std::max(1, w.fires); ++i) {
        const Vec3 d = sub(at, w.fire[static_cast<std::size_t>(i)]);
        const float r = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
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

[[nodiscard]] std::uint8_t toward(std::uint8_t from, std::uint8_t to, float k) noexcept {
    const float v =
        static_cast<float>(from) + (static_cast<float>(to) - static_cast<float>(from)) * k;
    return static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(v)), 0, 255));
}

// The colour a block ends as: soot, a little ashen on some blocks, and never lighter than its
// paint.
[[nodiscard]] Rgb8 shell_of(const Block& b) noexcept {
    const Vec3 c = centre_of(b);
    const std::uint64_t h = hash2(0x5007u, static_cast<int>(std::lround(c.x * 4.0f)),
                                  static_cast<int>(std::lround(c.y * 4.0f)),
                                  static_cast<std::uint64_t>(std::lround(c.z * 4.0f)));
    const float ash = 0.5f * static_cast<float>(h % 1000u) / 1000.0f;
    const Rgb8 shell{toward(kShellSoot.r, kShellAsh.r, ash), toward(kShellSoot.g, kShellAsh.g, ash),
                     toward(kShellSoot.b, kShellAsh.b, ash)};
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
        const Rgb8 shell = shell_of(b);
        b.colour = {toward(b.colour.r, shell.r, k), toward(b.colour.g, shell.g, k),
                    toward(b.colour.b, shell.b, k)};
    }
    return out;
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
    [[nodiscard]] Rgb8 pick(Rng& rng) const noexcept {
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

std::vector<Block> propeller_bit(float s, Rng& rng) {
    std::vector<Block> m;
    const float hub = 0.45f * s;
    m.push_back(box(-hub, hub, -hub, hub, 0.0f, 0.8f * s, kSpinnerColour, Part::Fuselage));
    constexpr Vec3 kUp{0.0f, 0.0f, 1.0f};
    for (const float side : {-1.0f, 1.0f}) {
        const Vec3 out{side, 0.0f, 0.0f};
        const Vec3 across{0.0f, 1.0f, 0.0f};
        const Vec3 base{side * 0.8f * hub, 0.0f, 0.3f * s};
        m.push_back(
            bar(base, out, 1.5f * s, across, 0.7f * s, kUp, 0.3f * s, kBlade, Part::Fuselage));
        const float bend = side * between(rng, 25.0f, 65.0f) * kDegToRad;
        const Vec3 bent{side * std::cos(bend), std::sin(bend), 0.0f};
        const Vec3 bent_across{-std::sin(bend) * side, std::cos(bend) * side, 0.0f};
        m.push_back(bar(add(base, mul(out, 1.5f * s)), bent, 1.4f * s, bent_across, 0.6f * s, kUp,
                        0.3f * s, kBlade, Part::Fuselage));
    }
    return laid(std::move(m), between(rng, -6.0f, 6.0f), between(rng, -6.0f, 6.0f));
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

// Whether the model has its wheels down: a block of the fuselage well below the belly, off the
// centreline (a ventral gondola is on it).
[[nodiscard]] bool has_gear(const std::vector<Block>& model) noexcept {
    for (const Block& b : model) {
        const Bounds bb = bounds_of(b);
        if (b.part == Part::Fuselage && bb.lo.z < -2.5f && std::abs(bb.mid().x) > 1.4f) {
            return true;
        }
    }
    return false;
}

} // namespace

std::vector<WreckBit> wreck_bits(const std::vector<Block>& model, bool jet, WreckLook look,
                                 float angle_deg, float heading_deg, std::uint32_t seed) {
    std::vector<WreckBit> bits;
    if (look == WreckLook::Steep || model.empty()) {
        return bits;
    }
    Rng rng(seed, kBitsStream);
    const float length = model_length(model);
    const float s = std::clamp(std::sqrt(length / 20.0f), 0.85f, 1.6f); // a bomber's are bigger
    // How many, how far, and how many big ones.
    float base = 0.0f;
    float reach = 0.0f; // the farthest from the wreck's origin
    float start = 0.0f; // and the nearest, clear of the wreck
    int big = 0;
    if (look == WreckLook::Shallow) {
        const float t = std::clamp(angle_deg / kWreckShallowDeg, 0.0f, 1.0f);
        base = 9.0f + (5.0f - 9.0f) * t;
        reach = (kWreckTrailLengths + (1.7f - kWreckTrailLengths) * t) * length;
        start = 0.65f * length;
        big = 1 + static_cast<int>(rng.next_u32() & 1u);
    } else {
        const float t = std::clamp(
            (angle_deg - kWreckShallowDeg) / (kWreckSteepDeg - kWreckShallowDeg), 0.0f, 1.0f);
        base = 3.0f + (1.0f - 3.0f) * t;
        reach = (1.0f + (0.75f - 1.0f) * t) * length;
        start = 0.5f * length;
        big = static_cast<int>(rng.next_u32() & 1u);
    }
    const int count = std::clamp(static_cast<int>(std::floor(base + rng.next_float())), 1, 10);
    big = std::min(big, count);

    Palette paint;
    Palette wings;
    Rgb8 fin = kScrap;
    float fin_tall = -1.0f;
    Rgb8 light = kScrap;
    int lightest = -1;
    for (const Block& b : model) {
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
    const bool wheels = has_gear(model);

    // Which bits are big: a wheel (if it has its wheels down), a propeller (dug in, Middle: on a
    // shallow wreck it's still on, bent), or a piece of wing; a jet's is a tail fin.
    std::vector<BitKind> kinds;
    for (int i = 0; i < big; ++i) {
        if (jet) {
            kinds.push_back(i == 0 ? BitKind::TailFin : BitKind::Panel);
            continue;
        }
        std::array<BitKind, 3> can{};
        std::size_t n = 0;
        if (wheels) {
            can[n++] = BitKind::Wheel;
        }
        if (look == WreckLook::Middle) {
            can[n++] = BitKind::Propeller;
        }
        can[n++] = BitKind::WingPiece;
        BitKind k = can[rng.next_below(static_cast<std::uint32_t>(n))];
        if (!kinds.empty() && kinds.front() == k) {
            k = BitKind::WingPiece == k ? BitKind::Panel : BitKind::WingPiece;
        }
        kinds.push_back(k);
    }
    bool lip = false;
    while (static_cast<int>(kinds.size()) < count) {
        if (jet) {
            kinds.push_back(!lip && rng.next_float() < 0.5f ? BitKind::IntakeLip : BitKind::Panel);
            lip = lip || kinds.back() == BitKind::IntakeLip;
        } else {
            kinds.push_back(rng.next_float() < 0.55f ? BitKind::Panel : BitKind::Fragment);
        }
    }
    // Shuffled along the trail, so the big ones aren't always first.
    for (std::size_t i = kinds.size(); i > 1; --i) {
        const std::size_t j = rng.next_below(static_cast<std::uint32_t>(i));
        std::swap(kinds[i - 1], kinds[j]);
    }

    const float h = heading_deg * kDegToRad;
    const float fx = std::sin(h); // ahead
    const float fy = std::cos(h);
    const float rx = std::cos(h); // to the right
    const float ry = -std::sin(h);
    bits.reserve(kinds.size());
    for (std::size_t i = 0; i < kinds.size(); ++i) {
        WreckBit bit;
        bit.kind = kinds[i];
        const float slot = (static_cast<float>(i) + rng.next_float()) / static_cast<float>(count);
        float along = 0.0f;
        float aside = 0.0f;
        if (look == WreckLook::Shallow) {
            // Strung out behind along its slide, spreading a little the farther they went.
            const float d = start + (reach - start) * slot;
            along = -d;
            aside = (rng.next_float() - 0.5f) * length * (0.3f + 0.4f * slot);
        } else {
            // Thrown about close by, behind and to the sides.
            const float d = start + (reach - start) * rng.next_float();
            const float a = (180.0f + between(rng, -105.0f, 105.0f)) * kDegToRad;
            along = d * std::cos(a);
            aside = d * std::sin(a);
        }
        bit.dx = fx * along + rx * aside;
        bit.dy = fy * along + ry * aside;
        bit.pose = {between(rng, 0.0f, 360.0f), 0.0f, 0.0f};
        switch (bit.kind) {
        case BitKind::Panel:
            bit.blocks = panel_bit(s, paint.pick(rng), rng);
            break;
        case BitKind::Fragment:
            bit.blocks = fragment_bit(s, rng.next_float() < 0.25f ? kScrap : paint.pick(rng), rng);
            break;
        case BitKind::Wheel:
            bit.blocks = wheel_bit(s, rng);
            break;
        case BitKind::Propeller:
            bit.blocks = propeller_bit(s, rng);
            break;
        case BitKind::WingPiece:
            bit.blocks =
                wing_piece_bit(s, wings.colours.empty() ? paint.pick(rng) : wings.pick(rng), rng);
            break;
        case BitKind::TailFin:
            bit.blocks = tail_fin_bit(s, fin, rng);
            break;
        case BitKind::IntakeLip:
            bit.blocks = intake_lip_bit(s, light, rng);
            break;
        }
        bits.push_back(std::move(bit));
    }
    return bits;
}

} // namespace wof
