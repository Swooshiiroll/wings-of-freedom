#include "core/fighter.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <utility>

namespace wof {
namespace {

constexpr Rgb8 kEngineFace{46, 46, 42};
constexpr Rgb8 kGlass{52, 66, 76};
constexpr Rgb8 kLeather{98, 68, 42};

// A block that runs along y from y0 to y1, with a different cross-section at each end: at y0 it
// spans x -w0..w0 and z b0..t0, at y1 x -w1..w1 and z b1..t1 (a taper).
Block taper_y(float y0, float w0, float b0, float t0, float y1, float w1, float b1, float t1,
              Rgb8 colour, Part part) {
    Block k;
    k.corners = {{{-w0, y0, b0},
                  {w0, y0, b0},
                  {w1, y1, b1},
                  {-w1, y1, b1},
                  {-w0, y0, t0},
                  {w0, y0, t0},
                  {w1, y1, t1},
                  {-w1, y1, t1}}};
    k.colour = colour;
    k.part = part;
    return k;
}

} // namespace

Block box(float x0, float x1, float y0, float y1, float z0, float z1, Rgb8 colour,
          Part part) noexcept {
    Block k;
    k.corners = {{{x0, y0, z0},
                  {x1, y0, z0},
                  {x1, y1, z0},
                  {x0, y1, z0},
                  {x0, y0, z1},
                  {x1, y0, z1},
                  {x1, y1, z1},
                  {x0, y1, z1}}};
    k.colour = colour;
    k.part = part;
    return k;
}

} // namespace wof

namespace wof {
namespace {

constexpr Rgb8 kRlmGrey{176, 179, 168}; // the He 51's pre-war light grey
constexpr Rgb8 kGreyMetal{140, 143, 136};
constexpr Rgb8 kDark{44, 44, 42};

// A thin upright strut from (x, y, z0) to (x, y, z1).
Block strut(float x, float y, float z0, float z1, Part part) {
    return box(x - 0.15f, x + 0.15f, y - 0.2f, y + 0.2f, z0, z1, kDark, part);
}

// A straight biplane wing from the root at x = root to the tip at x = tip, its chord from y_back
// to y_front, its underside at z at the root, `thick` deep, the tip raised by `dihedral`.
Block slab(float root, float tip, float y_back, float y_front, float z, float thick, float dihedral,
           Part part, Rgb8 colour = kRlmGrey) {
    Block k;
    k.corners = {{{root, y_back, z},
                  {tip, y_back, z + dihedral},
                  {tip, y_front, z + dihedral},
                  {root, y_front, z},
                  {root, y_back, z + thick},
                  {tip, y_back, z + thick + dihedral},
                  {tip, y_front, z + thick + dihedral},
                  {root, y_front, z + thick}}};
    k.colour = colour;
    k.part = part;
    return k;
}

// A monoplane's low wing, tapering from the root (chord back0..front0) to the tip (back1..front1),
// from z `bottom` to `top` at the root, the tip raised by `dihedral`.
Block low_wing(float root, float tip, float back0, float front0, float back1, float front1,
               float bottom, float top, float dihedral, Part part, Rgb8 colour) {
    Block k;
    k.corners = {{{root, back0, bottom},
                  {tip, back1, bottom + dihedral},
                  {tip, front1, bottom + dihedral},
                  {root, front0, bottom},
                  {root, back0, top},
                  {tip, back1, top + dihedral},
                  {tip, front1, top + dihedral},
                  {root, front0, top}}};
    k.colour = colour;
    k.part = part;
    return k;
}

constexpr Rgb8 kArmyOlive{92, 98, 56}; // the US Army's pre-war scheme, as on the P-26
constexpr Rgb8 kArmyOliveDark{70, 76, 44};
constexpr Rgb8 kArmyYellow{224, 182, 46};
constexpr Rgb8 kSilver{182, 186, 192}; // bare metal
constexpr Rgb8 kSilverDark{128, 132, 140};
constexpr Rgb8 kRlm02{118, 128, 104};   // the Ar 65's grey-green
constexpr Rgb8 kRlmBlue{146, 172, 196}; // its pale blue underside

// A fin: an upright blade on the tail, its back at y0 and front at y1, `height` tall.
Block fin_blade(float y0, float y1, float height, Rgb8 colour) {
    return taper_y(y0, 0.22f, 0.4f, height, y1, 0.22f, 0.4f, 0.6f, colour, Part::Tail);
}

// An open cockpit: windscreen at `y` and the pilot's head behind it.
void open_cockpit(std::vector<Block>& m, float y) {
    m.push_back(box(-0.6f, 0.6f, y - 0.4f, y, 1.3f, 1.9f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, y - 1.5f, y - 0.7f, 1.3f, 2.3f, kLeather, Part::Cockpit));
}

// Fixed landing gear: a leg and a wheel each side, at x = +-`x`.
void fixed_gear(std::vector<Block>& m, float x) {
    for (const float side : {-1.0f, 1.0f}) {
        const float at = side * x;
        m.push_back(box(at - 0.25f, at + 0.25f, 2.2f, 2.7f, -2.8f, -1.0f, kDark, Part::Fuselage));
        m.push_back(box(at - 0.3f, at + 0.3f, 1.6f, 3.3f, -3.8f, -2.4f, kDark, Part::Fuselage));
    }
}

} // namespace

namespace {

// The UK's pre-war fighters (#250, design/planes/<id>.md): silver, with red, white and blue bands
// round the rear fuselage and no national markings (owner, 2026-12-04). The dope is a little
// brighter and bluer than the He 51's grey, so the two read apart.
constexpr Rgb8 kUkSilver{196, 200, 206};
constexpr Rgb8 kUkMetal{226, 229, 232};  // the Fury's polished nose panels
constexpr Rgb8 kUkStrut{140, 144, 150};  // silver-grey struts and legs
constexpr Rgb8 kCollector{150, 104, 64}; // a Mercury's bronze exhaust collector ring
constexpr Rgb8 kUkRed{196, 36, 40};      // the bands
constexpr Rgb8 kUkWhite{236, 236, 232};
constexpr Rgb8 kUkBlue{40, 62, 152};

// Paint: a block only for looks, left off the damage wireframe.
Block paint(Block b) {
    b.detail = true;
    return b;
}

// A box from x `in` to `out` on one side: -1 the left, 1 the right.
Block side_box(float side, float in, float out, float y0, float y1, float z0, float z1, Rgb8 colour,
               Part part) {
    const float a = side * in;
    const float b = side * out;
    return box(std::min(a, b), std::max(a, b), y0, y1, z0, z1, colour, part);
}

// A leaning strut or leg: one end centred on (x0, y0) at height z0, the other on (x1, y1) at z1,
// `hx` and `hy` either side. Left off the damage wireframe, like the upright struts its area
// filter drops (a lean gives a strut a bigger footprint, not a bigger part).
Block lean(float x0, float y0, float z0, float x1, float y1, float z1, float hx, float hy,
           Rgb8 colour, Part part) {
    Block k;
    k.detail = true;
    k.corners = {{{x0 - hx, y0 - hy, z0},
                  {x0 + hx, y0 - hy, z0},
                  {x0 + hx, y0 + hy, z0},
                  {x0 - hx, y0 + hy, z0},
                  {x1 - hx, y1 - hy, z1},
                  {x1 + hx, y1 - hy, z1},
                  {x1 + hx, y1 + hy, z1},
                  {x1 - hx, y1 + hy, z1}}};
    k.colour = colour;
    k.part = part;
    return k;
}

// A blade on the middle line, `half` either side of it, with any four-cornered profile seen from
// the side: its corners as (y, z), going round.
Block profile(float half, const std::array<std::array<float, 2>, 4>& yz, Rgb8 colour, Part part) {
    Block k;
    for (std::size_t i = 0; i < 4; ++i) {
        k.corners[i] = {-half, yz[i][0], yz[i][1]};
        k.corners[i + 4] = {half, yz[i][0], yz[i][1]};
    }
    k.colour = colour;
    k.part = part;
    return k;
}

// A wing slab from x a to b on one side whose underside follows `under` (its height at |x|), so the
// pieces of one wing share its dihedral.
template <typename Under>
Block span_slab(float side, float a, float b, float back, float front, float thick,
                const Under& under, Part part, Rgb8 colour) {
    return slab(side * a, side * b, back, front, under(a), thick, under(b) - under(a), part,
                colour);
}

// A fuselage's section at one place along it: its half-width, underside and top.
struct Section {
    float half = 0.0f;
    float bottom = 0.0f;
    float top = 0.0f;
};

// The section at y of a taper running from s0 at y0 to s1 at y1.
Section section_at(float y0, Section s0, float y1, Section s1, float y) {
    const float f = (y - y0) / (y1 - y0);
    return {s0.half + (s1.half - s0.half) * f, s0.bottom + (s1.bottom - s0.bottom) * f,
            s0.top + (s1.top - s0.top) * f};
}

// The UK's red, white and blue bands, on every UK plane and on the fuselage only (owner,
// 2026-12-04): three round the rear fuselage from `ring_y` back, red in front, each 1.2 u long
// (owner, 2026-12-04: 0.8 u ones were under a pixel tall flying up or down the screen) and a hair
// proud of it (`section(y)` gives the fuselage there), reaching `below` under it. Paint, and they
// go with the tail.
template <typename SectionAt>
void uk_rings(std::vector<Block>& m, const SectionAt& section, float ring_y, float below) {
    constexpr float kBand = 1.2f;
    constexpr float kProud = 0.04f;
    constexpr std::array<Rgb8, 3> kColours{kUkRed, kUkWhite, kUkBlue};
    for (std::size_t i = 0; i < kColours.size(); ++i) {
        const float front = ring_y - kBand * static_cast<float>(i);
        const float back = front - kBand;
        const Section a = section(front);
        const Section b = section(back);
        m.push_back(paint(taper_y(front, a.half + kProud, a.bottom - below, a.top + kProud, back,
                                  b.half + kProud, b.bottom - below, b.top + kProud, kColours[i],
                                  Part::Tail)));
    }
}

} // namespace

// The Hawker Fury I (design/planes/fury1.md), from its reference drawing at 1.3 ft per u: a slim
// biplane with a pointed Kestrel nose in polished metal, a chin radiator between the gear legs, a
// flat upper wing over a smaller lower one with a little dihedral, joined by N struts. Aluminium
// dope with red, white and blue bands round the rear fuselage. 23.1 u across, 20.5 u long, 8.0 u
// from the wheels to the fin top.
std::vector<Block> fury_model() {
    std::vector<Block> m;
    // The Kestrel's cowl and pointed nose, the spinner, the radiator and the exhaust rows.
    m.push_back(
        taper_y(5.3f, 1.22f, -1.37f, 1.35f, 7.6f, 1.08f, -1.06f, 0.95f, kUkMetal, Part::Engine));
    m.push_back(
        taper_y(7.6f, 1.08f, -1.06f, 0.95f, 9.4f, 0.45f, -0.42f, 0.42f, kUkMetal, Part::Engine));
    m.push_back(taper_y(9.4f, 0.42f, -0.42f, 0.42f, 10.24f, 0.08f, -0.08f, 0.08f, kSpinnerColour,
                        Part::Engine));
    m.push_back(box(-0.87f, 0.87f, 2.7f, 3.98f, -2.38f, -1.38f, kDark, Part::Engine));
    // The fuselage, polished to just behind the cockpit, the headrest, and the rear fuselage.
    m.push_back(box(-1.22f, 1.22f, -0.4f, 5.3f, -1.38f, 1.5f, kUkMetal, Part::Fuselage));
    m.push_back(
        taper_y(-0.3f, 0.45f, 1.45f, 1.65f, -2.7f, 0.2f, 1.3f, 1.36f, kUkSilver, Part::Fuselage));
    m.push_back(
        taper_y(-0.4f, 1.12f, -1.35f, 1.5f, -8.4f, 0.26f, -0.64f, 0.81f, kUkSilver, Part::Tail));
    // The fin, the rudder reaching below the fuselage, and the tailplane with its rounded tips.
    // The fin and rudder are 0.4 u thick, as the other fighters': thinner, the rudder drops out
    // of the sprite seen from nearly ahead or behind.
    m.push_back(
        taper_y(-8.4f, 0.2f, 0.81f, 3.47f, -6.35f, 0.2f, 0.81f, 0.9f, kUkSilver, Part::Tail));
    m.push_back(
        taper_y(-10.2f, 0.2f, 0.1f, 1.9f, -8.4f, 0.2f, -0.67f, 3.47f, kUkSilver, Part::Tail));
    m.push_back(box(-3.2f, 3.2f, -9.38f, -6.34f, 0.72f, 0.9f, kUkSilver, Part::Tail));
    // The open cockpit: windscreen and the pilot's head.
    m.push_back(box(-0.5f, 0.5f, 1.2f, 1.6f, 1.5f, 2.12f, kGlass, Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 0.0f, 0.85f, 1.5f, 2.35f, kLeather, Part::Cockpit));
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = side < 0.0f ? Part::LeftWing : Part::RightWing;
        m.push_back(side_box(side, 1.12f, 1.3f, 5.9f, 7.5f, 0.3f, 0.55f, kDark, Part::Engine));
        m.back().detail = true; // the exhausts
        m.push_back(side_box(side, 3.2f, 3.92f, -8.7f, -6.6f, 0.72f, 0.9f, kUkSilver, Part::Tail));
        // The upper wing, flat, and its rounded tip; the lower wing and its tip, with dihedral;
        // the N strut's two legs. Each side's wings and struts are one part. The slabs are 0.8 u
        // thick on the real wings' mid-surfaces (the real 0.44 breaks up edge-on, as on the He 51).
        m.push_back(slab(0.0f, side * 9.6f, 2.05f, 5.95f, 2.3f, 0.8f, 0.0f, wing, kUkSilver));
        m.push_back(side_box(side, 9.6f, 11.54f, 2.6f, 5.4f, 2.3f, 3.1f, kUkSilver, wing));
        m.push_back(
            slab(side * 1.22f, side * 8.24f, 0.12f, 3.77f, -1.54f, 0.8f, 0.42f, wing, kUkSilver));
        m.push_back(
            slab(side * 8.24f, side * 10.05f, 0.6f, 3.3f, -1.12f, 0.8f, 0.11f, wing, kUkSilver));
        // The N strut's legs lean out and forward, as traced: from x 6.42 on the lower wing to
        // 7.43 under the upper one.
        for (const auto& [foot, head] : {std::pair{3.36f, 5.64f}, std::pair{1.59f, 3.46f}}) {
            m.push_back(lean(side * 6.42f, foot, -0.43f, side * 7.43f, head, 2.3f, 0.15f, 0.15f,
                             kUkStrut, wing));
        }
        // The cabane and the gear legs, leaning out; the wheels.
        m.push_back(lean(side * 1.35f, 4.1f, 1.0f, side * 1.8f, 4.1f, 2.3f, 0.15f, 0.2f, kUkStrut,
                         Part::Fuselage));
        m.push_back(lean(side * 0.9f, 4.725f, -1.38f, side * 1.85f, 4.725f, -3.76f, 0.2f, 0.225f,
                         kUkStrut, Part::Fuselage));
        m.push_back(
            side_box(side, 2.05f, 2.46f, 3.92f, 5.5f, -4.55f, -2.97f, kDark, Part::Fuselage));
    }
    // The bands round the rear fuselage behind the cockpit.
    const auto rear = [](float y) {
        return section_at(-0.4f, {1.12f, -1.35f, 1.5f}, -8.4f, {0.26f, -0.64f, 0.81f}, y);
    };
    uk_rings(m, rear, -2.8f, 0.04f);
    return m;
}

// The Gloster Gauntlet II (design/planes/gauntlet2.md), from its reference drawing at 1.3 ft per
// u: a two-bay biplane of equal span with rounded tips and a little dihedral on both wings, a
// Mercury radial in a ringed cowling with its bronze collector ring, an open cockpit and split
// gear. Aluminium with red, white and blue bands round the rear fuselage. 25.1 u across, 20.3 u
// long, 8.5 u from the wheels to the top wing.
std::vector<Block> gauntlet_model() {
    std::vector<Block> m;
    // The hub, the engine face, the collector ring and the cowling (crossed boxes read round),
    // and the nose panels behind it.
    m.push_back(box(-0.4f, 0.4f, 9.05f, 10.16f, -0.4f, 0.4f, kSpinnerColour, Part::Engine));
    m.push_back(box(-1.4f, 1.4f, 8.91f, 9.05f, -1.4f, 1.4f, kDark, Part::Engine));
    m.push_back(box(-1.7f, 1.7f, 8.65f, 8.91f, -1.19f, 1.19f, kCollector, Part::Engine));
    m.push_back(box(-1.19f, 1.19f, 8.65f, 8.91f, -1.7f, 1.7f, kCollector, Part::Engine));
    m.push_back(box(-1.78f, 1.78f, 7.56f, 8.65f, -1.25f, 1.25f, kSilverDark, Part::Engine));
    m.push_back(box(-1.25f, 1.25f, 7.56f, 8.65f, -1.78f, 1.78f, kSilverDark, Part::Engine));
    m.push_back(box(-1.3f, 1.3f, 6.5f, 7.56f, -1.6f, 1.6f, kSilverDark, Part::Engine));
    m.push_back(box(-1.27f, 1.27f, 0.6f, 6.5f, -1.78f, 1.66f, kUkSilver, Part::Fuselage));
    // The open cockpit: windscreen and the pilot's head.
    m.push_back(box(-0.55f, 0.55f, 2.62f, 3.0f, 1.66f, 2.2f, kGlass, Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 1.5f, 2.3f, 1.42f, 2.55f, kLeather, Part::Cockpit));
    // The tail cone tapers from the fuselage to the rudder: from y 0.6 to -7.8 it narrows from 1.27
    // to 0.3 u either side, its underside rises from -1.75 to -0.95 and its top falls from 1.64 to
    // 0.6.
    m.push_back(
        taper_y(0.6f, 1.27f, -1.75f, 1.64f, -7.8f, 0.3f, -0.95f, 0.6f, kUkSilver, Part::Tail));
    // The fin, the rudder with its rounded top and the foot below the fuselage, the tailplane.
    m.push_back(taper_y(-7.6f, 0.2f, 0.6f, 3.3f, -5.7f, 0.2f, 0.6f, 0.9f, kUkSilver, Part::Tail));
    m.push_back(box(-0.2f, 0.2f, -10.1f, -7.6f, -0.5f, 2.6f, kUkSilver, Part::Tail));
    m.push_back(box(-0.2f, 0.2f, -9.5f, -7.6f, 2.6f, 3.5f, kUkSilver, Part::Tail));
    m.push_back(box(-0.2f, 0.2f, -9.2f, -7.6f, -0.95f, -0.5f, kUkSilver, Part::Tail));
    m.push_back(box(-2.0f, 2.0f, -9.0f, -5.8f, -0.32f, -0.02f, kUkSilver, Part::Tail));
    m.push_back(box(-0.15f, 0.15f, -7.13f, -6.47f, -1.98f, -1.32f, kDark, Part::Fuselage));
    // Both wings rise 0.47-0.48 u to their tips.
    const auto upper = [](float x) { return 2.22f + 0.48f * x / 12.56f; };
    const auto lower = [](float x) { return -1.79f + 0.47f * (x - 1.27f) / 11.29f; };
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = side < 0.0f ? Part::LeftWing : Part::RightWing;
        m.push_back(
            side_box(side, 2.0f, 4.28f, -8.6f, -6.4f, -0.32f, -0.02f, kUkSilver, Part::Tail));
        // The upper wing: its centre with the cut-out over the cockpit, the panel out to the
        // tip, and the rounded tip. The lower wing and its tip. A strut at each bay.
        m.push_back(span_slab(side, 0.0f, 2.6f, 3.3f, 6.79f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 2.6f, 11.0f, 2.54f, 6.79f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 11.0f, 12.56f, 3.2f, 6.2f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 1.27f, 11.0f, 1.0f, 5.28f, 0.7f, lower, wing, kUkSilver));
        m.push_back(span_slab(side, 11.0f, 12.56f, 1.9f, 4.6f, 0.7f, lower, wing, kUkSilver));
        m.push_back(side_box(side, 4.75f, 5.05f, 4.45f, 4.75f, -0.94f, 2.41f, kUkStrut, wing));
        m.push_back(side_box(side, 9.35f, 9.65f, 4.45f, 4.75f, -0.75f, 2.58f, kUkStrut, wing));
        // The cabane, the gear legs and the wheels.
        m.push_back(
            side_box(side, 0.85f, 1.15f, 5.25f, 5.55f, 1.66f, 2.25f, kUkStrut, Part::Fuselage));
        // The legs run up from the hubs to the fuselage's underside, as traced from ahead.
        m.push_back(lean(side * 1.05f, 6.15f, -1.74f, side * 2.45f, 6.15f, -3.9f, 0.13f, 0.2f,
                         kUkStrut, Part::Fuselage));
        m.push_back(
            side_box(side, 2.25f, 2.75f, 5.11f, 7.19f, -5.0f, -2.92f, kDark, Part::Fuselage));
    }
    // The bands round the rear fuselage behind the cockpit.
    const auto cone = [](float y) {
        return section_at(0.6f, {1.27f, -1.75f, 1.64f}, -7.8f, {0.3f, -0.95f, 0.6f}, y);
    };
    uk_rings(m, cone, -0.4f, 0.04f);
    return m;
}

// The Gloster Gladiator I (design/planes/gladiator1.md), from its reference drawing at 1.3 ft per
// u: a single-bay biplane of equal span with rounded tips, a Mercury in a ringed cowling, the
// RAF's first enclosed cockpit, cantilever legs and a Lewis gun fairing under each lower wing.
// Aluminium with red, white and blue bands round the rear fuselage. 24.7 u across, 21.1 u long, 8.6
// u from the wheels to the fin top.
std::vector<Block> gladiator_model() {
    std::vector<Block> m;
    // The cowling (crossed boxes read round) with the collector ring at its front, the engine
    // face and the spinner.
    m.push_back(box(-1.65f, 1.65f, 7.4f, 9.0f, -1.15f, 1.15f, kSilverDark, Part::Engine));
    m.push_back(box(-1.15f, 1.15f, 7.4f, 9.0f, -1.65f, 1.65f, kSilverDark, Part::Engine));
    m.push_back(box(-1.65f, 1.65f, 9.0f, 9.22f, -1.15f, 1.15f, kCollector, Part::Engine));
    m.push_back(box(-1.15f, 1.15f, 9.0f, 9.22f, -1.65f, 1.65f, kCollector, Part::Engine));
    m.push_back(box(-1.35f, 1.35f, 9.22f, 9.42f, -1.35f, 1.35f, kDark, Part::Engine));
    m.push_back(box(-0.55f, 0.55f, 9.42f, 10.55f, -0.55f, 0.55f, kSpinnerColour, Part::Engine));
    // The fuselage, the rear fuselage and the tail cone.
    m.push_back(taper_y(-1.0f, 1.22f, -1.55f, 1.67f, 7.4f, 1.37f, -1.55f, 1.45f, kUkSilver,
                        Part::Fuselage));
    m.push_back(
        taper_y(-1.0f, 1.2f, -1.45f, 1.62f, -6.2f, 0.76f, -0.76f, 1.02f, kUkSilver, Part::Tail));
    m.push_back(
        taper_y(-6.2f, 0.76f, -0.76f, 1.02f, -9.0f, 0.2f, -0.45f, 0.8f, kUkSilver, Part::Tail));
    // The canopy, the windscreen sloping down to the deck, and the pilot's head just above.
    m.push_back(box(-0.72f, 0.72f, -0.15f, 2.57f, 1.67f, 2.59f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(2.57f, 0.72f, 1.67f, 2.59f, 2.97f, 0.72f, 1.67f, 1.75f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, 0.4f, 1.2f, 1.67f, 2.7f, kLeather, Part::Cockpit));
    // The tailplane and its rounded tips, the fin, the rudder reaching below the fuselage with its
    // rounded back and top, and the tail wheel.
    m.push_back(box(-2.6f, 2.6f, -9.4f, -6.0f, -0.1f, 0.2f, kUkSilver, Part::Tail));
    m.push_back(taper_y(-8.3f, 0.2f, 0.8f, 3.69f, -6.2f, 0.2f, 0.8f, 1.0f, kUkSilver, Part::Tail));
    m.push_back(box(-0.2f, 0.2f, -10.2f, -8.3f, -0.55f, 3.0f, kUkSilver, Part::Tail));
    // Its rounded back, run forward through the rudder so it's long enough to show side-on, and
    // its rounded top, flat at z 3.69 from y -9.7 to the hinge, capping the rudder and the fin's
    // top from the rudder's back to the fin's leading edge (big enough to show from any side).
    // A hair thinner than the rudder, so their sides don't share a plane.
    m.push_back(box(-0.19f, 0.19f, -10.55f, -8.3f, 0.1f, 2.3f, kUkSilver, Part::Tail));
    m.push_back(profile(0.19f, {{{-10.2f, 2.4f}, {-9.7f, 3.69f}, {-8.3f, 3.69f}, {-7.6f, 2.79f}}},
                        kUkSilver, Part::Tail));
    m.push_back(box(-0.15f, 0.15f, -7.5f, -6.84f, -1.79f, -0.75f, kDark, Part::Fuselage));
    // The upper wing rises 0.42 u to its tips, the lower 0.47 u.
    const auto upper = [](float x) { return 2.23f + 0.42f * x / 12.35f; };
    const auto lower = [](float x) { return -1.65f + 0.47f * (x - 1.25f) / 11.1f; };
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = side < 0.0f ? Part::LeftWing : Part::RightWing;
        m.push_back(side_box(side, 2.6f, 4.3f, -8.7f, -6.7f, -0.1f, 0.2f, kUkSilver, Part::Tail));
        // The upper wing: its centre with the cut-out over the cockpit, the panel, and two steps
        // for the rounded tip. The lower wing and its tip. The front and rear struts, leaning
        // forward with the stagger, and the Lewis gun's fairing under the lower wing.
        m.push_back(span_slab(side, 0.0f, 3.65f, 3.4f, 7.12f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 3.65f, 10.5f, 2.79f, 7.12f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 10.5f, 11.6f, 3.1f, 6.95f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 11.6f, 12.35f, 3.8f, 6.3f, 0.8f, upper, wing, kUkSilver));
        m.push_back(span_slab(side, 1.25f, 10.0f, 0.94f, 5.4f, 0.8f, lower, wing, kUkSilver));
        m.push_back(span_slab(side, 10.0f, 11.6f, 1.25f, 5.1f, 0.8f, lower, wing, kUkSilver));
        m.push_back(span_slab(side, 11.6f, 12.35f, 2.0f, 4.6f, 0.8f, lower, wing, kUkSilver));
        constexpr float kStrutX = 9.12f;
        for (const auto& [foot, head] : {std::pair{4.72f, 6.43f}, std::pair{2.57f, 4.39f}}) {
            m.push_back(lean(side * kStrutX, foot, lower(kStrutX) + 0.8f, side * kStrutX, head,
                             upper(kStrutX), 0.15f, 0.15f, kDark, wing));
        }
        m.push_back(side_box(side, 4.61f, 5.05f, 1.84f, 4.92f, -1.9f, -1.3f, kUkSilver, wing));
        // The cabane and the main legs leaning out, the wheels.
        m.push_back(lean(side * 1.43f, 4.55f, 1.0f, side * 2.55f, 4.55f, 2.3f, 0.15f, 0.25f, kDark,
                         Part::Fuselage));
        m.push_back(lean(side * 1.32f, 6.1f, -1.55f, side * 2.25f, 6.1f, -3.6f, 0.2f, 0.2f, kDark,
                         Part::Fuselage));
        m.push_back(
            side_box(side, 2.5f, 3.08f, 5.17f, 7.05f, -4.89f, -3.01f, kDark, Part::Fuselage));
    }
    // The bands round the rear fuselage behind the cockpit.
    const auto rear = [](float y) {
        return section_at(-1.0f, {1.2f, -1.45f, 1.62f}, -6.2f, {0.76f, -0.76f, 1.02f}, y);
    };
    uk_rings(m, rear, -1.2f, 0.04f);
    return m;
}

namespace {

constexpr Rgb8 kBlue{44, 82, 148}; // the B-10B's true blue
constexpr Rgb8 kBlueDark{34, 62, 112};
constexpr Rgb8 kRlm63{162, 166, 154};    // the Do 23's light grey
constexpr Rgb8 kRlmBrown{110, 90, 62};   // the He 111's splinter brown
constexpr Rgb8 kRlmSplinter{70, 88, 58}; // and green

// A radial engine's nacelle at x, from y0 to y1, with a dark face and a red hub.
void radial(std::vector<Block>& m, float x, float y0, float y1, float z, Rgb8 colour, Part part) {
    m.push_back(box(x - 2.0f, x + 2.0f, y0, y1, z - 1.8f, z + 1.8f, colour, part));
    m.push_back(box(x - 1.6f, x + 1.6f, y1, y1 + 0.4f, z - 1.4f, z + 1.4f, kDark, part));
    m.push_back(
        box(x - 0.6f, x + 0.6f, y1 + 0.4f, y1 + 1.6f, z - 0.6f, z + 0.6f, kSpinnerColour, part));
}

// A long inline engine's nacelle at x, pointed, with a red spinner.
void inline_engine(std::vector<Block>& m, float x, float y0, float y1, float z, Rgb8 colour,
                   Part part) {
    Block nacelle =
        taper_y(y0, 1.7f, z - 1.7f, z + 1.5f, y1, 1.0f, z - 0.9f, z + 0.9f, colour, part);
    for (Vec3& c : nacelle.corners) {
        c.x += x;
    }
    m.push_back(nacelle);
    m.push_back(box(x - 0.6f, x + 0.6f, y1, y1 + 1.6f, z - 0.6f, z + 0.6f, kSpinnerColour, part));
}

// The two sides: -1 left (Engine, LeftWing), 1 right (Engine2, RightWing).
constexpr Part wing_of(float side) {
    return side < 0.0f ? Part::LeftWing : Part::RightWing;
}
constexpr Part engine_of(float side) {
    return side < 0.0f ? Part::Engine : Part::Engine2;
}

// A twin's engines out on its wings hang from them (owner, 2026-12-05): a lost wing takes its
// engine with it, nacelle, spinner and all, Engine with the left wing and Engine2 with the right.
// Called once the model is built.
void hang_engines(std::vector<Block>& m) {
    for (Block& b : m) {
        if (b.part == Part::Engine) {
            b.mount = Part::LeftWing;
        } else if (b.part == Part::Engine2) {
            b.mount = Part::RightWing;
        }
    }
}

// A block hanging from the wing on `side` (-1 the left), such as the gear under a twin's engine:
// it goes with that wing.
Block hung(float side, Block b) {
    b.mount = wing_of(side);
    return b;
}

} // namespace

// The Keystone B-6A: a big twin-engined biplane, radials between the wings, open cockpits, olive
// drab and yellow. About 58 u across and 38 u long.
std::vector<Block> b6_model() {
    std::vector<Block> m;
    m.push_back(
        taper_y(13.0f, 1.8f, -1.6f, 2.0f, 17.0f, 0.9f, -0.8f, 1.2f, kArmyOlive, Part::Fuselage));
    m.push_back(box(-1.8f, 1.8f, -4.0f, 13.0f, -1.6f, 2.0f, kArmyOlive, Part::Fuselage));
    m.push_back(
        taper_y(-4.0f, 1.8f, -1.6f, 2.0f, -20.0f, 0.5f, 0.0f, 1.2f, kArmyOlive, Part::Tail));
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_of(side);
        m.push_back(
            slab(side * 1.8f, side * 27.0f, -2.0f, 5.0f, -1.6f, 0.9f, 0.8f, wing, kArmyYellow));
        m.push_back(
            slab(side * 0.3f, side * 29.0f, -1.0f, 6.0f, 6.0f, 0.9f, 0.6f, wing, kArmyYellow));
        m.push_back(
            box(side * 13.0f - 0.2f, side * 13.0f + 0.2f, 1.0f, 1.6f, -0.6f, 6.4f, kDark, wing));
        m.push_back(
            box(side * 23.0f - 0.2f, side * 23.0f + 0.2f, 1.0f, 1.6f, -0.3f, 6.6f, kDark, wing));
        radial(m, side * 8.0f, 2.0f, 7.0f, 2.2f, kArmyOliveDark, engine_of(side));
        // The gear under the engine, its leg and wheel: they go with the wing and its engine.
        m.push_back(hung(side, box(side * 8.0f - 0.5f, side * 8.0f + 0.5f, 2.5f, 3.5f, -4.0f, 0.4f,
                                   kDark, Part::Fuselage)));
        m.push_back(hung(side, box(side * 8.0f - 0.8f, side * 8.0f + 0.8f, 1.5f, 4.5f, -5.8f, -3.6f,
                                   kDark, Part::Fuselage)));
    }
    m.push_back(box(-8.0f, 8.0f, -20.0f, -15.5f, 0.4f, 0.9f, kArmyYellow, Part::Tail));
    m.push_back(fin_blade(-21.0f, -15.5f, 7.0f, kArmyYellow));
    m.push_back(box(-0.9f, 0.9f, 8.0f, 9.0f, 2.0f, 2.9f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, 6.2f, 7.2f, 2.0f, 3.2f, kLeather, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, -4.5f, -3.5f, 2.0f, 3.0f, kLeather, Part::Cockpit));
    hang_engines(m);
    return m;
}

// The Dornier Do 23G: a shoulder-wing twin with long inline engines, a boxy fuselage and big
// spatted wheels, in light grey. About 64 u across and 48 u long.
std::vector<Block> do23_model() {
    std::vector<Block> m;
    m.push_back(taper_y(16.0f, 2.0f, -2.2f, 1.8f, 22.0f, 1.0f, -1.2f, 0.8f, kGlass, Part::Cockpit));
    m.push_back(box(-2.0f, 2.0f, -6.0f, 16.0f, -2.2f, 1.8f, kRlm63, Part::Fuselage));
    m.push_back(taper_y(-6.0f, 2.0f, -2.2f, 1.8f, -26.0f, 0.5f, 0.0f, 1.4f, kRlm63, Part::Tail));
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_of(side);
        m.push_back(low_wing(side * 1.8f, side * 26.0f, -3.0f, 7.0f, -2.0f, 5.5f, 1.8f, 2.8f, 0.6f,
                             wing, kRlm63));
        m.push_back(low_wing(side * 26.0f, side * 32.0f, -2.0f, 5.5f, -0.5f, 3.5f, 2.4f, 3.2f, 0.2f,
                             wing, kRlm63));
        inline_engine(m, side * 9.0f, 1.0f, 11.0f, 1.2f, kGreyMetal, engine_of(side));
        // The gear under the engine, its leg and spat: they go with the wing and its engine.
        m.push_back(hung(side, box(side * 9.0f - 0.5f, side * 9.0f + 0.5f, 4.0f, 5.0f, -4.0f, 0.0f,
                                   kDark, Part::Fuselage)));
        m.push_back(hung(side, box(side * 9.0f - 1.2f, side * 9.0f + 1.2f, 2.5f, 7.0f, -6.0f, -3.6f,
                                   kRlm63, Part::Fuselage)));
    }
    m.push_back(box(-9.0f, 9.0f, -25.0f, -20.0f, 0.6f, 1.1f, kRlm63, Part::Tail));
    m.push_back(fin_blade(-26.5f, -19.0f, 8.0f, kRlm63));
    m.push_back(box(-1.0f, 1.0f, 9.0f, 12.0f, 1.8f, 3.0f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, -3.0f, -2.0f, 1.8f, 2.8f, kLeather, Part::Cockpit));
    hang_engines(m);
    return m;
}

// The Martin B-10B: a mid-wing twin with two radials, a glazed nose turret and a long canopy;
// true blue with chrome yellow wings. About 55 u across and 35 u long.
std::vector<Block> b10_model() {
    std::vector<Block> m;
    m.push_back(taper_y(12.0f, 1.9f, -2.4f, 2.0f, 16.0f, 1.2f, -1.4f, 1.0f, kGlass, Part::Cockpit));
    m.push_back(box(-1.9f, 1.9f, -3.0f, 12.0f, -2.4f, 2.0f, kBlue, Part::Fuselage));
    m.push_back(taper_y(-3.0f, 1.9f, -2.4f, 2.0f, -18.0f, 0.4f, 0.0f, 1.2f, kBlue, Part::Tail));
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_of(side);
        m.push_back(low_wing(side * 1.8f, side * 27.5f, -3.0f, 6.0f, -0.5f, 3.0f, -0.6f, 0.4f, 1.8f,
                             wing, kArmyYellow));
        m.push_back(box(side * 7.5f - 1.9f, side * 7.5f + 1.9f, -4.0f, 3.0f, -1.6f, 1.4f, kBlueDark,
                        engine_of(side)));
        radial(m, side * 7.5f, 3.0f, 8.0f, -0.1f, kBlue, engine_of(side));
    }
    m.push_back(box(-7.5f, 7.5f, -18.0f, -14.0f, 0.5f, 1.0f, kArmyYellow, Part::Tail));
    m.push_back(fin_blade(-19.0f, -13.5f, 6.5f, kArmyYellow));
    m.push_back(box(-0.9f, 0.9f, 4.0f, 9.0f, 2.0f, 3.2f, kGlass, Part::Cockpit));
    m.push_back(box(-0.9f, 0.9f, -4.0f, -1.0f, 2.0f, 3.0f, kGlass, Part::Cockpit));
    hang_engines(m);
    return m;
}

// The Heinkel He 111B: a twin with rounded wings, inline engines, a glazed nose, a stepped cockpit
// and a belly gun; green and brown splinter over pale blue. About 58 u across and 45 u long.
std::vector<Block> he111_model() {
    std::vector<Block> m;
    m.push_back(taper_y(15.0f, 2.0f, -2.2f, 1.6f, 21.0f, 0.8f, -1.2f, 0.4f, kGlass, Part::Cockpit));
    m.push_back(box(-2.0f, 2.0f, 4.0f, 15.0f, 0.0f, 1.8f, kRlmSplinter, Part::Fuselage));
    m.push_back(box(-2.0f, 2.0f, -6.0f, 4.0f, 0.0f, 1.8f, kRlmBrown, Part::Fuselage));
    m.push_back(box(-2.0f, 2.0f, -6.0f, 15.0f, -2.2f, 0.0f, kRlmBlue, Part::Fuselage));
    m.push_back(
        taper_y(-6.0f, 2.0f, -2.2f, 1.8f, -23.0f, 0.4f, 0.0f, 1.2f, kRlmSplinter, Part::Tail));
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_of(side);
        m.push_back(low_wing(side * 1.8f, side * 12.0f, -4.0f, 8.0f, -4.5f, 7.0f, -1.0f, 0.2f, 0.8f,
                             wing, kRlmBrown));
        m.push_back(low_wing(side * 12.0f, side * 23.0f, -4.5f, 7.0f, -3.0f, 4.5f, -0.2f, 0.8f,
                             1.0f, wing, kRlmSplinter));
        m.push_back(low_wing(side * 23.0f, side * 29.0f, -3.0f, 4.5f, -0.5f, 2.0f, 0.8f, 1.5f, 0.6f,
                             wing, kRlmBrown));
        inline_engine(m, side * 8.0f, 1.0f, 12.0f, -0.2f, kRlmSplinter, engine_of(side));
    }
    m.push_back(low_wing(-0.5f, -9.0f, -23.0f, -17.0f, -22.5f, -20.0f, 0.6f, 1.1f, 0.0f, Part::Tail,
                         kRlmSplinter));
    m.push_back(low_wing(0.5f, 9.0f, -23.0f, -17.0f, -22.5f, -20.0f, 0.6f, 1.1f, 0.0f, Part::Tail,
                         kRlmSplinter));
    m.push_back(fin_blade(-24.0f, -17.5f, 7.0f, kRlmBrown));
    m.push_back(box(-1.2f, 1.2f, 9.0f, 14.0f, 1.8f, 2.9f, kGlass, Part::Cockpit));
    m.push_back(box(-0.9f, 0.9f, -4.0f, -1.5f, 1.8f, 2.8f, kGlass, Part::Cockpit));
    m.push_back(box(-1.1f, 1.1f, -4.0f, -1.0f, -3.8f, -2.2f, kDark, Part::Fuselage));
    hang_engines(m);
    return m;
}

namespace {

// The secret jet, shaped from a three-view of the real one at its true size, in the game's own
// style (owner, 2026-12-01): a few flat, bold colours like the other fighters', a dark belly, a
// gold canopy, and a red glow in the nozzles like their red spinners.
constexpr Rgb8 kJetLight{176, 180, 170};  // the wings and tailplanes
constexpr Rgb8 kJetMid{124, 128, 118};    // the body
constexpr Rgb8 kJetShade{80, 82, 76};     // the belly and the fins
constexpr Rgb8 kJetGold{214, 172, 62};    // the canopy
constexpr Rgb8 kJetGlow = kSpinnerColour; // in the nozzles

// A slice of body with sloped sides, centred on x = `at`, from y0 behind to y1 ahead: at each end
// half-width `lo` along its underside and `hi` along its top, between heights b and t. The sun
// lights its two shoulders differently, which gives the body its depth.
Block bevel(float y0, float lo0, float hi0, float b0, float t0, float y1, float lo1, float hi1,
            float b1, float t1, Rgb8 colour, Part part, float at = 0.0f) {
    Block k;
    k.corners = {{{at - lo0, y0, b0},
                  {at + lo0, y0, b0},
                  {at + lo1, y1, b1},
                  {at - lo1, y1, b1},
                  {at - hi0, y0, t0},
                  {at + hi0, y0, t0},
                  {at + hi1, y1, t1},
                  {at - hi1, y1, t1}}};
    k.colour = colour;
    k.part = part;
    return k;
}

// A point of a shape seen from above, with its underside and top there.
struct PlanPoint {
    float x = 0.0f;
    float y = 0.0f;
    float bottom = 0.0f;
    float top = 0.0f;
};

// A block from four such points going round; `side` -1 mirrors it to the left.
Block plan_block(float side, const std::array<PlanPoint, 4>& p, Rgb8 colour, Part part) {
    Block k;
    for (std::size_t i = 0; i < 4; ++i) {
        k.corners[i] = {side * p[i].x, p[i].y, p[i].bottom};
        k.corners[i + 4] = {side * p[i].x, p[i].y, p[i].top};
    }
    k.colour = colour;
    k.part = part;
    return k;
}

// The slanted face of an intake, `deep` u back from it: its corners as (x, y) pairs, top inner,
// top outer, bottom outer, bottom inner, between heights `bottom` and `top`.
Block intake_face(float side, const std::array<float, 8>& at, float top, float bottom, float deep,
                  Rgb8 colour) {
    Block k;
    k.corners = {{{side * at[6], at[7] - deep, bottom},
                  {side * at[4], at[5] - deep, bottom},
                  {side * at[4], at[5], bottom},
                  {side * at[6], at[7], bottom},
                  {side * at[0], at[1] - deep, top},
                  {side * at[2], at[3] - deep, top},
                  {side * at[2], at[3], top},
                  {side * at[0], at[1], top}}};
    k.colour = colour;
    k.part = Part::Fuselage;
    return k;
}

// A piece of a fin leaning 28 degrees outward on `side`: its foot from back0 to front0, its head
// from back1 to front1.
Block canted_fin(float side, float back0, float front0, float back1, float front1, float thick,
                 Rgb8 colour) {
    Block b = box(-thick, thick, back0, front0, 1.2f, 8.4f, colour, Part::Tail);
    for (std::size_t i = 0; i < 8; ++i) {
        const bool top = i >= 4;
        const bool front = i % 4 >= 2;
        b.corners[i].x += side * (top ? 7.6f : 3.9f);
        if (top) {
            b.corners[i].y = front ? front1 : back1;
        }
    }
    return b;
}

} // namespace

std::vector<Block> f22_model() {
    std::vector<Block> m;
    // A block that's only for looks, kept off the damage wireframe.
    const auto detail = [&m](Block b) {
        b.detail = true;
        m.push_back(b);
    };

    // The nose: a sharp chine along each side, rounded above it and dark below.
    struct Station {
        float y = 0.0f;
        float half = 0.0f;
        float top = 0.0f;
        float bottom = 0.0f;
    };
    constexpr std::array<Station, 4> kNose{{{24.5f, 0.08f, 0.1f, -0.1f},
                                            {22.2f, 0.95f, 0.7f, -0.7f},
                                            {18.3f, 1.77f, 1.9f, -1.25f},
                                            {12.4f, 2.33f, 2.3f, -1.7f}}};
    for (std::size_t i = 0; i + 1 < kNose.size(); ++i) {
        const Station f = kNose[i];
        const Station a = kNose[i + 1];
        m.push_back(bevel(a.y, a.half, a.half * 0.45f, 0.0f, a.top, f.y, f.half, f.half * 0.45f,
                          0.0f, f.top, kJetMid, Part::Fuselage));
        detail(bevel(a.y, a.half * 0.4f, a.half, a.bottom, 0.0f, f.y, f.half * 0.4f, f.half,
                     f.bottom, 0.0f, kJetShade, Part::Fuselage));
        for (const float side : {-1.0f, 1.0f}) {
            detail(plan_block(side,
                              {{{a.half - 0.5f, a.y, -0.05f, 0.2f},
                                {a.half, a.y, -0.05f, 0.1f},
                                {f.half, f.y, -0.05f, 0.1f},
                                {std::max(0.0f, f.half - 0.5f), f.y, -0.05f, 0.2f}}},
                              kJetLight, Part::Fuselage));
        }
    }

    // The gold bubble canopy.
    struct Bubble {
        float y = 0.0f;
        float half = 0.0f;
        float top = 0.0f;
    };
    constexpr std::array<Bubble, 5> kCanopy{{{18.9f, 0.35f, 2.1f},
                                             {16.6f, 1.2f, 3.75f},
                                             {13.8f, 1.55f, 4.45f},
                                             {11.0f, 1.4f, 4.2f},
                                             {8.2f, 0.9f, 3.1f}}};
    for (std::size_t i = 0; i + 1 < kCanopy.size(); ++i) {
        const Bubble f = kCanopy[i];
        const Bubble a = kCanopy[i + 1];
        m.push_back(bevel(a.y, a.half, a.half * 0.55f, 1.8f, a.top, f.y, f.half, f.half * 0.55f,
                          1.8f, f.top, kJetGold, Part::Cockpit));
    }

    // The spine behind it, and the top of the body back to the nozzles.
    constexpr std::array<Station, 6> kDeck{{{12.4f, 1.1f, 1.8f},
                                            {9.4f, 1.7f, 2.9f},
                                            {3.2f, 2.0f, 2.6f},
                                            {-1.0f, 2.2f, 2.35f},
                                            {-9.3f, 2.4f, 2.3f},
                                            {-15.0f, 2.6f, 1.5f}}};
    for (std::size_t i = 0; i + 1 < kDeck.size(); ++i) {
        const Station f = kDeck[i];
        const Station a = kDeck[i + 1];
        m.push_back(bevel(a.y, a.half + 0.9f, a.half * 0.55f, 0.0f, a.top, f.y, f.half + 0.9f,
                          f.half * 0.55f, 0.0f, f.top, kJetMid, Part::Fuselage));
    }

    for (const float side : {-1.0f, 1.0f}) {
        // The shoulders, sloping from the top of the body out to the edge over each intake.
        m.push_back(plan_block(side,
                               {{{1.0f, 12.4f, 0.4f, 1.7f},
                                 {2.33f, 12.4f, 0.5f, 0.9f},
                                 {4.85f, 10.05f, 0.5f, 0.95f},
                                 {1.8f, 10.05f, 0.4f, 2.1f}}},
                               kJetMid, Part::Fuselage));
        m.push_back(plan_block(side,
                               {{{1.8f, 10.05f, 0.4f, 2.1f},
                                 {4.85f, 10.05f, 0.5f, 0.95f},
                                 {5.61f, 2.72f, 0.4f, 0.95f},
                                 {2.2f, 2.72f, 0.4f, 2.4f}}},
                               kJetMid, Part::Fuselage));
        m.push_back(plan_block(side,
                               {{{2.2f, 2.72f, 0.2f, 2.4f},
                                 {5.61f, 2.72f, 0.3f, 0.95f},
                                 {5.0f, -9.0f, 0.2f, 0.85f},
                                 {2.4f, -9.0f, 0.2f, 2.2f}}},
                               kJetMid, Part::Fuselage));
        // The intakes: parallelograms leaning in toward the keel, their lips swept back from
        // inner to outer, dark below.
        Block upper;
        upper.corners = {{{side * 1.5f, -2.0f, -0.6f},
                          {side * 4.5f, -2.0f, -0.6f},
                          {side * 4.3f, 9.9f, -0.6f},
                          {side * 1.6f, 11.6f, -0.6f},
                          {side * 2.0f, -2.0f, 0.8f},
                          {side * 5.2f, -2.0f, 0.8f},
                          {side * 4.9f, 10.4f, 0.8f},
                          {side * 2.15f, 12.2f, 0.8f}}};
        upper.colour = kJetMid;
        m.push_back(upper);
        Block lower;
        lower.corners = {{{side * 1.0f, -2.0f, -2.1f},
                          {side * 3.7f, -2.0f, -2.1f},
                          {side * 3.8f, 9.4f, -2.0f},
                          {side * 1.2f, 11.0f, -2.0f},
                          {side * 1.5f, -2.0f, -0.6f},
                          {side * 4.5f, -2.0f, -0.6f},
                          {side * 4.3f, 9.9f, -0.6f},
                          {side * 1.6f, 11.6f, -0.6f}}};
        lower.colour = kJetShade;
        detail(lower);
        // A pale lip over the dark mouth, and the lip's shadow seen from above.
        detail(intake_face(side, {2.15f, 12.55f, 4.95f, 10.75f, 4.6f, 10.4f, 1.9f, 12.2f}, 1.1f,
                           0.65f, 0.7f, kJetLight));
        detail(intake_face(side, {2.3f, 12.8f, 4.98f, 11.0f, 3.9f, 10.05f, 1.35f, 11.7f}, 0.7f,
                           -1.75f, 1.2f, kDark));
        detail(plan_block(side,
                          {{{2.1f, 11.7f, 0.9f, 1.5f},
                            {4.6f, 9.5f, 0.9f, 1.08f},
                            {4.9f, 10.15f, 0.9f, 1.08f},
                            {2.3f, 12.45f, 0.9f, 1.5f}}},
                          kDark, Part::Fuselage));
    }

    // The belly: a keel between the intakes, deep back to the nozzles.
    detail(bevel(-2.0f, 1.0f, 1.2f, -2.1f, 0.0f, 12.4f, 0.7f, 2.2f, -1.7f, 0.0f, kJetShade,
                 Part::Fuselage));
    detail(bevel(-9.0f, 3.4f, 4.8f, -2.1f, 0.3f, -2.0f, 3.6f, 5.0f, -2.1f, 0.3f, kJetShade,
                 Part::Fuselage));
    detail(bevel(-15.0f, 2.8f, 3.6f, -1.0f, 0.2f, -9.0f, 3.4f, 4.6f, -2.1f, 0.2f, kJetShade,
                 Part::Fuselage));

    for (const float side : {-1.0f, 1.0f}) {
        // Two engines side by side in the body, each with a flat nozzle glowing inside, and the
        // boom outside it that carries the tailplane.
        const Part engine = side < 0.0f ? Part::Engine : Part::Engine2;
        m.push_back(box(side * 0.35f, side * 3.1f, -15.0f, -9.0f, -1.0f, 1.4f, kJetShade, engine));
        m.push_back(box(side * 0.35f, side * 3.1f, -18.2f, -15.0f, -0.8f, 0.8f, kJetShade, engine));
        detail(box(side * 0.6f, side * 2.85f, -18.8f, -18.2f, -0.55f, 0.55f, kJetGlow, engine));
        m.push_back(
            box(side * 3.1f, side * 4.1f, -20.5f, -9.0f, -0.6f, 0.9f, kJetLight, Part::Tail));
    }
    // The sting between the nozzles.
    m.push_back(box(-0.28f, 0.28f, -21.0f, -15.0f, -0.25f, 0.25f, kJetLight, Part::Tail));

    for (const float side : {-1.0f, 1.0f}) {
        // The wing: swept 42 degrees in front, its trailing edge angling forward toward the
        // clipped tip, drooping a little.
        const Part wing = side < 0.0f ? Part::LeftWing : Part::RightWing;
        struct Rib {
            float x = 0.0f;
            float back = 0.0f;
            float front = 0.0f;
            float bottom = 0.0f;
            float top = 0.0f;
        };
        constexpr std::array<Rib, 5> kRibs{{{5.0f, -15.35f, 2.9f, 0.2f, 0.95f},
                                            {9.5f, -14.76f, -0.77f, 0.15f, 0.7f},
                                            {14.0f, -13.19f, -4.7f, 0.05f, 0.45f},
                                            {15.4f, -12.71f, -5.92f, 0.0f, 0.4f},
                                            {17.57f, -10.83f, -7.82f, -0.05f, 0.25f}}};
        for (std::size_t i = 0; i + 1 < kRibs.size(); ++i) {
            const Rib r = kRibs[i];
            const Rib o = kRibs[i + 1];
            m.push_back(plan_block(side,
                                   {{{r.x, r.back, r.bottom, r.top},
                                     {o.x, o.back, o.bottom, o.top},
                                     {o.x, o.front, o.bottom, o.top},
                                     {r.x, r.front, r.bottom, r.top}}},
                                   kJetLight, wing));
        }
        // The flaperon and aileron along the trailing edge.
        detail(plan_block(side,
                          {{{8.0f, -15.2f, 0.3f, 0.82f},
                            {15.2f, -12.8f, 0.2f, 0.46f},
                            {14.6f, -11.0f, 0.2f, 0.5f},
                            {8.0f, -13.0f, 0.3f, 0.84f}}},
                          kJetMid, wing));
        // The six-sided tailplane, reaching aft of the nozzles.
        m.push_back(plan_block(side,
                               {{{4.0f, -15.0f, -0.2f, 0.35f},
                                 {7.79f, -15.98f, -0.2f, 0.35f},
                                 {7.38f, -24.0f, -0.2f, 0.35f},
                                 {3.65f, -20.5f, -0.2f, 0.35f}}},
                               kJetLight, Part::Tail));
        m.push_back(plan_block(side,
                               {{{7.79f, -15.98f, -0.2f, 0.35f},
                                 {11.51f, -19.49f, -0.2f, 0.35f},
                                 {11.51f, -22.68f, -0.2f, 0.35f},
                                 {7.38f, -24.0f, -0.2f, 0.35f}}},
                               kJetLight, Part::Tail));
        // The canted fin and its rudder.
        m.push_back(canted_fin(side, -17.2f, -8.8f, -14.9f, -12.4f, 0.32f, kJetShade));
        detail(canted_fin(side, -19.5f, -17.2f, -16.0f, -14.9f, 0.34f, kJetMid));
    }
    return m;
}

namespace {

// The RAF's camouflage of 1940 (design/planes/hurricane1.md, spitfire1.md, blenheim1.md): the
// Temperate Land Scheme's Dark Earth and Dark Green above, as built, not lightened. Underneath,
// the fighters wear Sky (owner, 2026-12-04, picked from the paint pictures) and the Blenheim I the
// bombers' Night. Screen approximations of the BS 381C colours; no national markings.
constexpr Rgb8 kDarkEarth{116, 95, 70}; // BS 381C 450
constexpr Rgb8 kDarkGreen{72, 72, 55};  // BS 381C 641, one green for every RAF plane
constexpr Rgb8 kSky{187, 201, 165};     // BS 381C 210
constexpr Rgb8 kNight{40, 43, 47};      // BS 381C 642
constexpr float kCoat = 0.05f;          // a coat of paint as a block: a plate a hair thick
// The undersides' plates stop this far inside the edges, so seen from above (30 degrees) their
// edges hide behind the wing or fuselage and never show as a stray pixel.
constexpr float kUnderInset = 0.15f;
constexpr Part wing_part(float side) {
    return side < 0.0f ? Part::LeftWing : Part::RightWing;
}

Vec3 mix(Vec3 p, Vec3 q, float t) {
    return {p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, p.z + (q.z - p.z) * t};
}

// The underside of a fuselage block (a box or a taper_y, both symmetric about the middle line) as
// a plate a hair under it in `colour`, stopping short of its edges and ends all round.
void belly(std::vector<Block>& m, const Block& b, Rgb8 colour) {
    // Its underside: left and right at the back, right and left at the front.
    const auto& c = b.corners;
    const auto at = [&c](float across, float along) {
        return mix(mix(c[0], c[1], across), mix(c[3], c[2], across), along);
    };
    const float wide = (std::abs(c[1].x - c[0].x) + std::abs(c[2].x - c[3].x)) * 0.5f;
    const float in = kUnderInset / wide;
    const float end = kUnderInset / std::abs(c[3].y - c[0].y);
    const std::array<Vec3, 4> face{at(in, end), at(1.0f - in, end), at(1.0f - in, 1.0f - end),
                                   at(in, 1.0f - end)};
    Block k;
    for (std::size_t i = 0; i < face.size(); ++i) {
        k.corners[i] = {face[i].x, face[i].y, face[i].z - kCoat};
        k.corners[i + 4] = face[i];
    }
    k.colour = colour;
    k.part = b.part;
    m.push_back(paint(k));
}

// A blade from x0 to x1 with any four-cornered profile seen from the side: its corners as (y, z),
// going round.
Block side_profile(float x0, float x1, const std::array<std::array<float, 2>, 4>& yz, Rgb8 colour,
                   Part part) {
    Block k = profile(0.0f, yz, colour, part);
    for (std::size_t i = 0; i < 4; ++i) {
        k.corners[i].x = x0;
        k.corners[i + 4].x = x1;
    }
    return k;
}

// A wing's section at one place along its span: x out from the middle, its trailing and leading
// edges, its underside and top.
struct WingStation {
    float x = 0.0f;
    float back = 0.0f;
    float front = 0.0f;
    float bottom = 0.0f;
    float top = 0.0f;
};

// The section a share t of the way from a to b.
WingStation station_between(const WingStation& a, const WingStation& b, float t) {
    const auto at = [t](float p, float q) { return p + (q - p) * t; };
    return {at(a.x, b.x), at(a.back, b.back), at(a.front, b.front), at(a.bottom, b.bottom),
            at(a.top, b.top)};
}

// A wing panel from station a to b on `side` (-1 the left), in one camouflage colour, with its
// underside a plate under it in `under`, stopping short of its edges and ends all round (where the
// next panel is thinner, the end shows too). The panel's outline is the damage wireframe's; the
// plate is paint.
void wing_panel(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                Rgb8 camo, Rgb8 under_colour) {
    m.push_back(plan_block(side,
                           {{{a.x, a.back, a.bottom, a.top},
                             {b.x, b.back, b.bottom, b.top},
                             {b.x, b.front, b.bottom, b.top},
                             {a.x, a.front, a.bottom, a.top}}},
                           camo, wing_part(side)));
    const float in = kUnderInset / (b.x - a.x);
    const WingStation i = station_between(a, b, in);
    const WingStation o = station_between(a, b, 1.0f - in);
    const auto under = [](const WingStation& s, bool front) {
        return PlanPoint{s.x, front ? s.front - kUnderInset : s.back + kUnderInset,
                         s.bottom - kCoat, s.bottom};
    };
    m.push_back(
        paint(plan_block(side, {{under(i, false), under(o, false), under(o, true), under(i, true)}},
                         under_colour, wing_part(side))));
}

// A patch of the other camouflage colour painted on a panel's top: from the trailing edge between
// shares `back0` and `back1` of the way out to the leading edge between `front0` and `front1`.
void wing_patch(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                std::array<float, 4> shares, Rgb8 colour) {
    const auto at = [&a, &b](float t, bool front) {
        const WingStation s = station_between(a, b, t);
        return PlanPoint{s.x, front ? s.front : s.back, s.top, s.top + kCoat};
    };
    const auto [back0, back1, front0, front1] = shares;
    m.push_back(paint(
        plan_block(side, {{at(back0, false), at(back1, false), at(front1, true), at(front0, true)}},
                   colour, wing_part(side))));
}

// The other of the two camouflage colours.
constexpr Rgb8 other_camo(Rgb8 c) {
    return c == kDarkEarth ? kDarkGreen : kDarkEarth;
}

// The day fighters' scheme from August 1941 (design/planes/hurricane2c.md, spitfire5b.md): Ocean
// Grey in Dark Earth's place, the same Dark Green, and Medium Sea Grey underneath. Ocean Grey isn't
// a BS 381C colour: one screen match for every plane in it, the Spitfire Vb research's bluer one
// (owner, 2026-12-05, picked from the paint pictures).
constexpr Rgb8 kMediumSeaGrey{142, 155, 156}; // BS 381C 637
constexpr Rgb8 kOceanGrey{97, 106, 110};      // est., between BS 381C 638 and 640

// A day fighter's camouflage: the colour in Dark Earth's place, Dark Green, and the undersides'.
struct RafScheme {
    Rgb8 earth;
    Rgb8 green;
    Rgb8 under;
};
constexpr RafScheme kTemperate{kDarkEarth, kDarkGreen, kSky}; // 1940, over Sky

// The other of a scheme's two upper colours.
constexpr Rgb8 other_of(Rgb8 c, const RafScheme& s) {
    return c == s.earth ? s.green : s.earth;
}

// A block moved `dx` along x (an engine's nacelle, built on the middle line).
Block moved(Block b, float dx) {
    for (Vec3& c : b.corners) {
        c.x += dx;
    }
    return b;
}

} // namespace

namespace {

// The Hurricane I and IIc: one airframe (design/planes/hurricane2c.md). The IIc's Merlin XX bay is
// 0.26 u (4 in) longer, so everything ahead of the firewall sits that much further forward, behind
// the Mk II's longer, more pointed spinner; and its four Hispanos' barrels stand out of the
// leading edge.
std::vector<Block> hurricane_build(const RafScheme& s, bool iic) {
    const float fwd = iic ? 0.26f : 0.0f;
    std::vector<Block> m;
    // The spinner, the nose tapering to it, the cowling, and the exhaust stacks.
    if (iic) {
        m.push_back(taper_y(10.8f, 0.79f, -0.36f, 1.24f, 12.47f, 0.12f, 0.32f, 0.56f,
                            kSpinnerColour, Part::Engine));
    } else {
        m.push_back(taper_y(10.54f, 0.79f, -0.36f, 1.24f, 12.05f, 0.25f, 0.19f, 0.69f,
                            kSpinnerColour, Part::Engine));
    }
    const Block nose = taper_y(9.2f + fwd, 1.28f, -1.22f, 1.51f, 10.54f + fwd, 0.95f, -0.4f, 1.22f,
                               s.green, Part::Engine);
    const Block cowl = taper_y(7.3f + fwd, 1.33f, -1.66f, 1.63f, 9.2f + fwd, 1.28f, -1.22f, 1.51f,
                               s.green, Part::Engine);
    // The fuselage to behind the cockpit, the rear body and the tail cone.
    const Block fuselage =
        box(-1.33f, 1.33f, -1.5f, 7.3f + fwd, -1.75f, 1.6f, s.earth, Part::Fuselage);
    const Block rear =
        taper_y(-6.5f, 0.8f, -1.45f, 1.02f, -1.5f, 1.3f, -1.68f, 1.97f, s.green, Part::Tail);
    const Block cone =
        taper_y(-10.9f, 0.2f, -0.92f, 0.6f, -6.5f, 0.8f, -1.45f, 1.02f, s.earth, Part::Tail);
    // The IIc's nose stays in camouflage underneath: its underside slopes up to the spinner steeply
    // enough to face you from ahead, and the slimmer spinner no longer hides it.
    if (iic) {
        m.push_back(nose);
    }
    for (const Block& b : iic ? std::vector<Block>{cowl, fuselage, rear, cone}
                              : std::vector<Block>{nose, cowl, fuselage, rear, cone}) {
        m.push_back(b);
        belly(m, b, s.under);
    }
    // The decking behind the cockpit, and the radiator bath under the centre section, in the
    // undersides' colour. The radiator is Fuselage: an Engine block there would make side hits on
    // the cockpit count as the engine's (core/hitbox.cpp).
    m.push_back(
        taper_y(-1.5f, 0.72f, 1.6f, 1.97f, 0.3f, 0.72f, 1.6f, 2.33f, s.green, Part::Fuselage));
    m.push_back(paint(side_profile(
        -1.15f, 1.15f, {{{0.4f, -1.75f}, {1.4f, -2.77f}, {3.7f, -2.77f}, {4.1f, -1.75f}}}, s.under,
        Part::Fuselage)));
    // The bands round the rear body, reaching under its underside's plate.
    const auto rear_at = [](float y) {
        return section_at(-1.5f, {1.3f, -1.68f, 1.97f}, -6.5f, {0.8f, -1.45f, 1.02f}, y);
    };
    uk_rings(m, rear_at, -2.6f, 0.08f);
    // The canopy: the windscreen sloping down to the cowling, the hood, and the pilot's head.
    m.push_back(taper_y(3.85f, 0.72f, 1.6f, 2.41f, 4.6f, 0.5f, 1.6f, 1.78f, kGlass, Part::Cockpit));
    m.push_back(box(-0.72f, 0.72f, 0.3f, 3.85f, 1.6f, 2.44f, kGlass, Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 0.9f, 1.8f, 1.6f, 2.6f, kLeather, Part::Cockpit));
    // The keel under the rear body; the fin in three steps to its rounded top, and the rudder's
    // foot under the tail cone.
    m.push_back(profile(0.15f, {{{-9.3f, -1.1f}, {-8.1f, -1.58f}, {-5.6f, -1.52f}, {-5.6f, -1.2f}}},
                        s.earth, Part::Tail));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-12.03f, 0.55f}, {-7.33f, 0.93f}, {-8.11f, 2.21f}, {-11.9f, 2.21f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.9f, 2.21f}, {-8.11f, 2.21f}, {-9.44f, 3.48f}, {-11.3f, 3.48f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.45f, 3.2f}, {-9.2f, 3.2f}, {-9.95f, 3.79f}, {-10.75f, 3.79f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.85f, -0.5f}, {-10.9f, -0.9f}, {-10.9f, 0.6f}, {-12.03f, 0.55f}}}}) {
        m.push_back(profile(0.22f, yz, s.green, Part::Tail));
    }
    // The wing: a thick inner panel, the outer panel and the rounded tip, the tip raised 0.55 u.
    constexpr WingStation kRoot{1.33f, 0.33f, 6.83f, -1.62f, -0.67f};
    constexpr WingStation kJointIn{8.0f, 1.53f, 6.26f, -1.39f, -0.44f};
    constexpr WingStation kJointOut{8.0f, 1.53f, 6.26f, -1.24f, -0.64f};
    constexpr WingStation kTipRoot{14.1f, 2.64f, 5.74f, -0.92f, -0.32f};
    constexpr WingStation kTip{15.38f, 3.9f, 4.9f, -0.85f, -0.25f};
    for (const float side : {-1.0f, 1.0f}) {
        // The camouflage: green inboard on the starboard wing, earth on the port, swapping at
        // each panel, with a patch of the other colour across the inner and outer panels.
        const Rgb8 inner = side < 0.0f ? s.earth : s.green;
        const Rgb8 outer = other_of(inner, s);
        // The exhaust stacks, and the fillet at the wing root's trailing edge.
        m.push_back(paint(
            side_box(side, 1.3f, 1.45f, 7.6f + fwd, 9.7f + fwd, 0.6f, 0.9f, kDark, Part::Engine)));
        m.push_back(
            side_box(side, 1.33f, 2.1f, -0.9f, 0.35f, -1.75f, -1.1f, inner, Part::Fuselage));
        wing_panel(m, side, kRoot, kJointIn, inner, s.under);
        wing_patch(m, side, kRoot, kJointIn, {0.45f, 0.85f, 0.1f, 0.5f}, outer);
        wing_panel(m, side, kJointOut, kTipRoot, outer, s.under);
        wing_patch(m, side, kJointOut, kTipRoot, {0.2f, 0.6f, 0.5f, 0.9f}, inner);
        wing_panel(m, side, kTipRoot, kTip, inner, s.under);
        // The IIc's Hispanos, gun metal: a fairing round each gun's front at the leading edge,
        // and its barrel standing out of it (0.3 u square, a little over the real sleeve's 0.25 u,
        // so it shows). They're the wing's, and go with it.
        if (iic) {
            for (const auto& [x, back, joint, tip] :
                 {std::array<float, 4>{4.72f, 6.55f, 7.12f, 9.0f},
                  std::array<float, 4>{6.3f, 6.4f, 7.2f, 9.08f}}) {
                const Part wing = wing_part(side);
                m.push_back(
                    side_box(side, x - 0.2f, x + 0.2f, back, joint, -1.2f, -0.8f, kDark, wing));
                m.push_back(
                    side_box(side, x - 0.15f, x + 0.15f, joint, tip, -1.15f, -0.85f, kDark, wing));
            }
        }
        // The tailplane and its rounded tip, one colour a side.
        const Rgb8 tail = side < 0.0f ? s.earth : s.green;
        m.push_back(plan_block(side,
                               {{{0.2f, -11.0f, 0.53f, 0.78f},
                                 {3.4f, -10.65f, 0.53f, 0.78f},
                                 {3.4f, -8.42f, 0.53f, 0.78f},
                                 {0.2f, -7.9f, 0.53f, 0.78f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{3.4f, -10.65f, 0.53f, 0.78f},
                                 {4.17f, -10.1f, 0.53f, 0.78f},
                                 {4.17f, -9.0f, 0.53f, 0.78f},
                                 {3.4f, -8.42f, 0.53f, 0.78f}}},
                               tail, Part::Tail));
    }
    return m;
}

} // namespace

// The Hawker Hurricane I (design/planes/hurricane1.md) as flown in 1940, from its reference
// drawing at 1.3 ft per u: the Merlin's long nose behind the Rotol propeller's big pointed spinner,
// a deep rear fuselage with its humped decking, the radiator bath under the centre section, a
// thick wing with rounded tips and its gear up, and a tall rounded fin, the rudder reaching under
// the tail. Dark Earth and Dark Green above and Sky underneath, with the UK's red, white and blue
// bands round the rear fuselage, no national markings. 30.8 u across, 24.1 u long, 6.6 u from the
// radiator to the fin top.
std::vector<Block> hurricane_model() {
    return hurricane_build(kTemperate, false);
}

// The Hawker Hurricane IIc (design/planes/hurricane2c.md) of 1941, from its reference drawing at
// 1.3 ft per u: the Hurricane I's airframe with the Merlin XX's nose 0.26 u longer behind the Mk
// II's longer, more pointed spinner, and four 20 mm Hispanos, two a wing, their barrels standing
// 2.3-2.6 u out of the leading edge. The Day Fighter Scheme: Ocean Grey and Dark Green above and
// Medium Sea Grey underneath, the Mk I's paint block for block, with the UK's red, white and blue
// bands round the rear fuselage, no national markings; the game's red spinner. 30.8 u across,
// 24.5 u long, 6.6 u from the radiator to the fin top.
std::vector<Block> hurricane2c_model() {
    return hurricane_build({kOceanGrey, kDarkGreen, kMediumSeaGrey}, true);
}

namespace {

// The Spitfire I and Vb: one airframe (design/planes/spitfire5b.md). The wing sits 0.6 u lower on
// the fuselage than the Spitfire I's reference drawing put it (NACA's front view and photographs,
// owner 2026-12-04): its root's underside at the fuselage's bottom. The Vb's B wing adds a
// Hispano in each wing, its barrel standing ahead of the leading edge, the drum blisters over the
// wing, and the larger oil cooler.
std::vector<Block> spitfire_build(const RafScheme& s, bool vb) {
    std::vector<Block> m;
    // The spinner, the cowling over the chin (in two tapers, to follow its curve), and the exhaust
    // stacks.
    m.push_back(taper_y(9.96f, 0.86f, -0.23f, 1.39f, 11.51f, 0.25f, 0.33f, 0.83f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(6.76f, 1.01f, -0.25f, 1.47f, 9.96f, 0.88f, -0.25f, 1.39f, s.green, Part::Engine));
    const Block chin =
        taper_y(6.76f, 1.01f, -1.63f, -0.25f, 8.5f, 0.95f, -1.3f, -0.25f, s.green, Part::Engine);
    const Block chin_front =
        taper_y(8.5f, 0.95f, -1.3f, -0.25f, 9.85f, 0.86f, -0.35f, -0.25f, s.green, Part::Engine);
    // The fuselage: the tank bay, the cockpit, the decking behind it, and the tail cone in two
    // tapers.
    const Block tanks = box(-1.2f, 1.2f, 3.2f, 6.76f, -1.65f, 1.53f, s.earth, Part::Fuselage);
    const Block cockpit = box(-1.2f, 1.2f, 0.4f, 3.2f, -1.69f, 1.53f, s.green, Part::Fuselage);
    const Block spine =
        taper_y(-2.0f, 1.0f, -1.5f, 1.89f, 0.4f, 1.14f, -1.7f, 2.02f, s.earth, Part::Fuselage);
    const Block cone =
        taper_y(-6.2f, 0.67f, -0.95f, 1.52f, -2.0f, 1.0f, -1.5f, 1.89f, s.green, Part::Tail);
    const Block cone_aft =
        taper_y(-10.4f, 0.25f, -0.43f, 1.3f, -6.2f, 0.67f, -0.95f, 1.52f, s.earth, Part::Tail);
    for (const Block& b : {chin, tanks, cockpit, spine, cone, cone_aft}) {
        m.push_back(b);
        belly(m, b, s.under);
    }
    // The chin's front curves up to the spinner, steep enough to face you from ahead: it stays
    // in camouflage, or a sliver of its underside would show over the nose.
    m.push_back(chin_front);
    // The carburettor intake under the nose, in the undersides' colour.
    m.push_back(paint(box(-0.35f, 0.35f, 4.6f, 6.6f, -2.08f, -1.65f, s.under, Part::Fuselage)));
    // The bands round the tail cone, reaching under its underside's plate.
    // (They run from the tail cone onto its aft taper, past y -6.2.)
    const auto cone_at = [](float y) {
        return y >= -6.2f
                   ? section_at(-2.0f, {1.0f, -1.5f, 1.89f}, -6.2f, {0.67f, -0.95f, 1.52f}, y)
                   : section_at(-6.2f, {0.67f, -0.95f, 1.52f}, -10.4f, {0.25f, -0.43f, 1.3f}, y);
    };
    uk_rings(m, cone_at, -2.8f, 0.08f);
    // The windscreen, the blown hood and the pilot's head.
    m.push_back(
        taper_y(2.37f, 0.77f, 1.53f, 2.24f, 3.2f, 0.56f, 1.53f, 1.62f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(0.55f, 0.77f, 1.53f, 2.12f, 2.37f, 0.77f, 1.53f, 2.28f, kGlass, Part::Cockpit));
    m.push_back(box(-0.32f, 0.32f, 1.05f, 1.75f, 1.53f, 2.34f, kLeather, Part::Cockpit));
    // The fin in three steps to its rounded top, the rudder's foot, and the tailwheel.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-11.48f, 1.3f}, {-8.0f, 1.45f}, {-8.79f, 2.45f}, {-11.28f, 2.45f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.28f, 2.45f}, {-8.79f, 2.45f}, {-9.3f, 3.35f}, {-10.93f, 3.35f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.1f, 3.0f}, {-9.05f, 3.0f}, {-9.9f, 3.79f}, {-10.4f, 3.79f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.2f, 0.07f}, {-10.4f, -0.43f}, {-10.4f, 1.3f}, {-11.51f, 1.3f}}}}) {
        m.push_back(profile(0.2f, yz, s.green, Part::Tail));
    }
    // The tailwheel is only for looks (too small to show at every heading), and goes with the tail.
    m.push_back(paint(box(-0.15f, 0.15f, -10.1f, -9.6f, -1.1f, -0.45f, kDark, Part::Tail)));
    // The elliptical wing: four tapered panels a side, thinning toward the tip, with 6 degrees of
    // dihedral on the leading edge.
    constexpr std::array<WingStation, 5> kWing{{{1.2f, 0.55f, 6.85f, -1.63f, -0.82f},
                                                {6.2f, 0.82f, 6.66f, -1.05f, -0.35f},
                                                {10.5f, 1.8f, 6.15f, -0.54f, 0.05f},
                                                {12.7f, 2.84f, 5.59f, -0.28f, 0.25f},
                                                {14.15f, 4.25f, 4.65f, -0.11f, 0.39f}}};
    for (const float side : {-1.0f, 1.0f}) {
        // The camouflage: green inboard on the starboard wing, earth on the port, swapping at
        // each panel, with a patch of the other colour across the two inner panels.
        Rgb8 camo = side < 0.0f ? s.earth : s.green;
        m.push_back(
            paint(side_box(side, 1.01f, 1.21f, 7.95f, 9.55f, 0.72f, 1.02f, kDark, Part::Engine)));
        m.push_back(side_box(side, 1.2f, 1.8f, -0.6f, 0.55f, -1.69f, -1.05f, camo, Part::Fuselage));
        constexpr std::array<std::array<float, 4>, 4> kPatches{{{0.45f, 0.9f, 0.15f, 0.6f},
                                                                {0.1f, 0.5f, 0.45f, 0.85f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f}}};
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, s.under);
            if (kPatches[i][0] < 1.0f) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other_of(camo, s));
            }
            camo = other_of(camo, s);
        }
        if (vb) {
            const Part wing = wing_part(side);
            // The Hispano at the wing's lower edge, gun metal: its barrel standing 1.95 u ahead
            // of the leading edge, thin like the Gladiator's struts, and its sleeve. The wing's,
            // and gone with it.
            m.push_back(side_box(side, 5.12f, 5.32f, 6.69f, 8.63f, -1.15f, -0.95f, kDark, wing));
            m.push_back(side_box(side, 5.05f, 5.39f, 6.69f, 6.97f, -1.2f, -0.88f, kDark, wing));
            // The drum's blister over the wing, a teardrop with its blunt end forward, in the
            // inner panel's colour: paint, 0.2 u proud of the wing.
            m.push_back(paint(moved(taper_y(2.0f, 0.06f, -0.45f, -0.2f, 3.96f, 0.24f, -0.45f, -0.2f,
                                            side < 0.0f ? s.earth : s.green, wing),
                                    side * 5.6f)));
        }
        // The tailplane, inner and outer, one colour a side.
        const Rgb8 tail = side < 0.0f ? s.earth : s.green;
        m.push_back(plan_block(side,
                               {{{0.3f, -10.89f, 0.79f, 1.07f},
                                 {2.3f, -10.89f, 0.79f, 1.07f},
                                 {2.3f, -8.12f, 0.79f, 1.07f},
                                 {0.3f, -7.84f, 0.79f, 1.07f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{2.3f, -10.89f, 0.79f, 1.07f},
                                 {4.0f, -10.06f, 0.79f, 1.07f},
                                 {4.0f, -9.4f, 0.79f, 1.07f},
                                 {2.3f, -8.12f, 0.79f, 1.07f}}},
                               tail, Part::Tail));
    }
    // The radiator under the starboard wing and the oil cooler under the port, in the undersides'
    // colour, their tops inside the wing. They're the wings' (as Engine blocks this near the middle
    // they'd stretch the nose's hits back over the cockpit, core/hitbox.cpp), and paint, inside the
    // wings' outlines. The Vb's oil cooler is the larger one, a deeper housing with a circular
    // entry (est. size).
    m.push_back(paint(side_profile(
        1.8f, 3.2f, {{{1.54f, -2.15f}, {4.15f, -2.47f}, {4.31f, -1.4f}, {1.54f, -1.4f}}}, s.under,
        Part::RightWing)));
    if (vb) {
        m.push_back(paint(box(-2.6f, -1.85f, 4.4f, 6.4f, -2.05f, -1.45f, s.under, Part::LeftWing)));
        m.push_back(paint(box(-2.47f, -1.97f, 6.4f, 6.44f, -2.0f, -1.55f, kDark, Part::LeftWing)));
    } else {
        m.push_back(paint(box(-2.5f, -1.9f, 5.0f, 6.3f, -2.05f, -1.45f, s.under, Part::LeftWing)));
    }
    return m;
}

} // namespace

// The Supermarine Spitfire I (design/planes/spitfire1.md) as flown in early 1940, from its
// reference drawing at 1.3 ft per u, the wing 0.6 u lower than that drawing put it (#246): a slim
// fuselage with the Merlin's long nose and its chin, the blown hood, the thin elliptical wing in
// four tapered panels a side with 6 degrees of dihedral, its root's underside at the fuselage's
// bottom, the radiator under the starboard wing and the oil cooler under the port, a rounded fin
// and tailplane, and the fixed tailwheel. Dark Earth and Dark Green above and Sky underneath, with
// the UK's red, white and blue bands round the rear fuselage, no national markings. 28.3 u across,
// 23.0 u long, 6.3 u from the radiator to the fin top.
std::vector<Block> spitfire_model() {
    return spitfire_build(kTemperate, false);
}

// The Supermarine Spitfire Vb (design/planes/spitfire5b.md) of 1941, from its reference drawing at
// 1.3 ft per u: the Spitfire I's airframe and lowered wing as the B wing, a 20 mm Hispano's barrel
// standing 1.95 u ahead of each wing's leading edge, the drum blisters over the wing and the larger
// oil cooler under the port wing. The Day Fighter Scheme: Ocean Grey and Dark Green above and
// Medium Sea Grey underneath, the Mk I's paint block for block, with the UK's red, white and blue
// bands round the rear fuselage (no Sky band), no national markings; the game's red spinner. 28.3
// u across, 23.0 u long, 6.3 u from the radiator to the fin top.
std::vector<Block> spitfire5b_model() {
    return spitfire_build({kOceanGrey, kDarkGreen, kMediumSeaGrey}, true);
}

namespace {

// Germany's day-fighter camouflage (design/planes/bf109e3.md, bf109f4.md, fw190a3.md): one set of
// screen estimates of the RLM paints for every German plane (owner, 2026-12-05; no source gives
// sRGB values), and the yellow RLM 04 of Germany's ID marks, a yellow nose and rudder. No national
// insignia: no crosses, swastikas, codes or numbers.
// 1940 (the Bf 109E-3): RLM 71 and 02 above, 65 underneath and up the sides, the sides mottled.
constexpr Rgb8 kRlm71{76, 86, 62};
constexpr Rgb8 kRlm65 = kRlmBlue;
constexpr Rgb8 kRlm65Mottle{124, 138, 136}; // 65 darkened with a mottle of 02 and 71
// 1941-42 (the Bf 109F-4 and Fw 190A-3): RLM 74 and 75 above, 76 underneath and up the sides, as
// the Bf 109F-4's research estimates them.
constexpr Rgb8 kRlm74{72, 80, 76};
constexpr Rgb8 kRlm75{112, 110, 120};
constexpr Rgb8 kRlm76{178, 192, 198};
constexpr Rgb8 kRlm76Mottle{150, 160, 164}; // 76 mottled with 74 and 75
// The ID marks' yellow, as the Bf 109E-3's research estimates it.
constexpr Rgb8 kRlm04{232, 172, 32};

// A cut across a body taper: at height z0 at its y0 end and z1 at its y1 end, `colour` below it.
struct Cut {
    float z0 = 0.0f;
    float z1 = 0.0f;
    Rgb8 colour{};
};

// A body taper from section a at y0 to b at y1, in coats from the bottom up: one under each cut,
// and `top` over the last. The lowest coat is the structure, its underside a plate in `under`
// (unless it's that colour already); the coats over it are paint, so the damage wireframe sees one
// block.
void coats(std::vector<Block>& m, float y0, Section a, float y1, Section b,
           std::initializer_list<Cut> cuts, Rgb8 top, Rgb8 under, Part part) {
    float lo0 = a.bottom;
    float lo1 = b.bottom;
    bool first = true;
    const auto coat = [&](float hi0, float hi1, Rgb8 colour) {
        const Block k = taper_y(y0, a.half, lo0, hi0, y1, b.half, lo1, hi1, colour, part);
        if (first) {
            m.push_back(k);
            if (colour != under) {
                belly(m, k, under);
            }
            first = false;
        } else {
            m.push_back(paint(k));
        }
        lo0 = hi0;
        lo1 = hi1;
    };
    for (const Cut& c : cuts) {
        coat(c.z0, c.z1, c.colour);
    }
    coat(a.top, b.top, top);
}

// The height a share of the way up a section.
float up(Section s, float share) {
    return s.bottom + (s.top - s.bottom) * share;
}

// A cut a share of the way up a taper, the colour below it.
Cut cut_at(Section a, Section b, float share, Rgb8 colour) {
    return {up(a, share), up(b, share), colour};
}

// One wing of a German fighter: its panels from the root out in a splinter of two colours,
// swapping at each panel, with a patch of the other colour across the first two, and its
// underside in `under`. The starboard wing starts with `first`, the port with `second`.
template <std::size_t N>
void splinter_wing(std::vector<Block>& m, float side, const std::array<WingStation, N>& wing,
                   Rgb8 first, Rgb8 second, Rgb8 under) {
    constexpr std::array<std::array<float, 4>, 2> kPatches{
        {{0.45f, 0.9f, 0.15f, 0.6f}, {0.1f, 0.5f, 0.45f, 0.85f}}};
    Rgb8 camo = side < 0.0f ? second : first;
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const Rgb8 other = camo == first ? second : first;
        wing_panel(m, side, wing[i], wing[i + 1], camo, under);
        if (i < kPatches.size()) {
            wing_patch(m, side, wing[i], wing[i + 1], kPatches[i], other);
        }
        camo = other;
    }
}

// The Fw 190's round cowling from section a at y0 to b at y1, an octagon seen from ahead: its lower
// third (up to z -0.5) chamfered at the bottom, the structure; a straight band over it, and a top
// chamfered from as far over the middle, both paint so the damage wireframe sees one block.
void round_cowl(std::vector<Block>& m, float y0, Section a, float y1, Section b, Rgb8 colour) {
    constexpr float kThird = -0.5f;
    constexpr float kFlat = 0.6f; // the octagon's top and bottom, as a share of its width
    const auto shoulder = [](Section s) { return s.bottom + s.top - kThird; };
    m.push_back(bevel(y0, a.half * kFlat, a.half, a.bottom, kThird, y1, b.half * kFlat, b.half,
                      b.bottom, kThird, colour, Part::Engine));
    m.push_back(paint(taper_y(y0, a.half, kThird, shoulder(a), y1, b.half, kThird, shoulder(b),
                              colour, Part::Engine)));
    m.push_back(paint(bevel(y0, a.half, a.half * kFlat, shoulder(a), a.top, y1, b.half,
                            b.half * kFlat, shoulder(b), b.top, colour, Part::Engine)));
}

using Profile = std::array<std::array<float, 2>, 4>;

} // namespace

// The Messerschmitt Bf 109E-3 (design/planes/bf109e3.md) as flown in 1940, from its reference
// drawing at 1.3 ft per u: a slim fuselage with the DB 601's pointed nose behind a small spinner,
// the oil cooler under it and the supercharger intake on the port side, the squared hood, the
// square-cut wing in three tapered panels a side with the traced 3.6 degrees of dihedral and a
// radiator under each root, and the braced tailplane high on the fin (the struts left off). RLM 71
// and 02 in a splinter above, 65 underneath and up the sides, the sides mottled; the yellow ID
// nose and rudder with its horn (owner, 2026-12-04), no national insignia; the game's red spinner.
// 24.9 u across, 21.8 u long, 5.2 u from the radiators to the fin top.
std::vector<Block> bf109e_model() {
    std::vector<Block> m;
    // The spinner; the nose and cowling, yellow all round, with the oil cooler under them; the
    // exhaust stacks.
    m.push_back(taper_y(10.02f, 0.68f, -0.68f, 0.68f, 10.9f, 0.2f, -0.2f, 0.2f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kNoseTip{0.75f, -0.77f, 0.78f};
    constexpr Section kNose{0.95f, -1.05f, 1.12f};
    constexpr Section kFirewall{0.95f, -1.19f, 1.48f};
    coats(m, 9.3f, kNose, 10.02f, kNoseTip, {cut_at(kNose, kNoseTip, 0.8f, kRlm04)}, kRlm04, kRlm04,
          Part::Engine);
    coats(m, 6.42f, kFirewall, 9.3f, kNose, {cut_at(kFirewall, kNose, 0.8f, kRlm04)}, kRlm04,
          kRlm04, Part::Engine);
    m.push_back(paint(box(-0.55f, 0.55f, 6.62f, 8.49f, -1.33f, -1.04f, kRlm04, Part::Engine)));
    // The fuselage to behind the cockpit, the rear body and the tail cone: 71 and 02 on top in
    // turn, the sides mottled, 65 underneath. The spine behind the hood.
    constexpr Section kCockpitBack{0.8f, -0.89f, 1.6f};
    constexpr Section kCockpitFront{0.925f, -1.22f, 1.6f};
    constexpr Section kRearBack{0.41f, -0.03f, 1.72f};
    constexpr Section kRearFront{0.8f, -0.89f, 2.06f};
    constexpr Section kConeBack{0.12f, 0.53f, 1.59f}; // carried back to the rudder's hinge
    coats(m, -1.5f, kCockpitBack, 6.42f, kCockpitFront,
          {cut_at(kCockpitBack, kCockpitFront, 0.84f, kRlm65Mottle)}, kRlm71, kRlm65,
          Part::Fuselage);
    m.push_back(
        taper_y(-1.5f, 0.6f, 1.6f, 2.06f, 0.82f, 0.62f, 1.6f, 2.16f, kRlm02, Part::Fuselage));
    coats(m, -6.5f, kRearBack, -1.5f, kRearFront,
          {cut_at(kRearBack, kRearFront, 0.8f, kRlm65Mottle)}, kRlm71, kRlm65, Part::Tail);
    // (The tail cone's belly rises steeply to the tail: its 65 is a coat of its own, as a plate
    // under it would show past its narrow sides.)
    coats(m, -9.27f, kConeBack, -6.5f, kRearBack,
          {cut_at(kConeBack, kRearBack, 0.35f, kRlm65),
           cut_at(kConeBack, kRearBack, 0.8f, kRlm65Mottle)},
          kRlm02, kRlm65, Part::Tail);
    // The supercharger intake, on the port side only.
    m.push_back(paint(box(-1.12f, -0.8f, 5.68f, 6.67f, 0.1f, 0.44f, kRlm65Mottle, Part::Fuselage)));
    // The windscreen, the squared hood and the pilot's head.
    m.push_back(taper_y(3.86f, 0.68f, 1.6f, 2.14f, 4.2f, 0.5f, 1.6f, 1.64f, kGlass, Part::Cockpit));
    m.push_back(box(-0.68f, 0.68f, 0.82f, 3.86f, 1.6f, 2.16f, kGlass, Part::Cockpit));
    m.push_back(box(-0.3f, 0.3f, 1.9f, 2.7f, 1.6f, 2.22f, kLeather, Part::Cockpit));
    // The fin, mottled; the rudder in two pieces down to its trailing edge, yellow; the horn
    // balance over the fin, yellow, and the tailwheel, both only for looks (too small to show at
    // every heading).
    m.push_back(profile(0.18f, {{{-9.27f, 1.6f}, {-7.0f, 1.6f}, {-8.4f, 3.4f}, {-9.27f, 3.4f}}},
                        kRlm65Mottle, Part::Tail));
    for (const Profile& yz :
         {Profile{{{-10.9f, 1.08f}, {-9.27f, 0.54f}, {-9.27f, 2.92f}, {-10.45f, 2.92f}}},
          Profile{{{-10.45f, 2.92f}, {-9.27f, 2.92f}, {-9.27f, 3.82f}, {-10.0f, 3.52f}}}}) {
        m.push_back(profile(0.18f, yz, kRlm04, Part::Tail));
    }
    m.push_back(
        paint(profile(0.18f, {{{-9.27f, 3.4f}, {-8.4f, 3.4f}, {-8.75f, 3.8f}, {-9.27f, 3.85f}}},
                      kRlm04, Part::Tail)));
    m.push_back(paint(box(-0.15f, 0.15f, -8.84f, -8.18f, -0.51f, 0.45f, kDark, Part::Tail)));
    // The square-cut wing: three tapered panels a side, thinning toward the tip, the mid-line
    // rising 0.7 u (3.6 degrees, as traced).
    constexpr std::array<WingStation, 4> kWing{{{0.925f, 1.12f, 6.47f, -1.28f, -0.55f},
                                                {6.0f, 1.96f, 6.18f, -0.9f, -0.35f},
                                                {11.6f, 2.93f, 5.84f, -0.4f, -0.125f},
                                                {12.46f, 3.7f, 5.45f, -0.33f, -0.1f}}};
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(
            paint(side_box(side, 0.95f, 1.1f, 6.5f, 9.2f, -0.49f, 0.0f, kDark, Part::Engine)));
        splinter_wing(m, side, kWing, kRlm71, kRlm02, kRlm65);
        // The radiator under the wing root, the wing's (an Engine block this near the middle
        // would stretch the nose's hits back under the cockpit, core/hitbox.cpp), and paint.
        m.push_back(paint(
            side_box(side, 1.5f, 2.6f, 2.42f, 3.71f, -1.35f, -1.08f, kRlm65, wing_part(side))));
        // The tailplane high on the fin and its rounded tip (from 2.8 u out, wide enough to show
        // at every heading), one colour a side.
        const Rgb8 tail = side < 0.0f ? kRlm02 : kRlm71;
        m.push_back(plan_block(side,
                               {{{0.15f, -9.95f, 1.92f, 2.16f},
                                 {2.8f, -9.72f, 1.92f, 2.16f},
                                 {2.8f, -7.85f, 1.92f, 2.16f},
                                 {0.15f, -7.53f, 1.92f, 2.16f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{2.8f, -9.72f, 1.92f, 2.16f},
                                 {3.61f, -9.3f, 1.92f, 2.16f},
                                 {3.61f, -8.1f, 1.92f, 2.16f},
                                 {2.8f, -7.85f, 1.92f, 2.16f}}},
                               tail, Part::Tail));
    }
    return m;
}

namespace {

// The Bf 109F's wing (the F-4's and the G-6's) with its rounded tips: four tapered panels a side,
// thinning toward the tip, the mid-line rising 0.1 u a u.
constexpr std::array<WingStation, 5> kBf109fWing{{{1.0f, 0.8f, 6.22f, -1.43f, -0.7f},
                                                  {6.0f, 1.72f, 5.9f, -0.79f, -0.29f},
                                                  {10.6f, 2.55f, 5.62f, -0.18f, 0.08f},
                                                  {11.9f, 3.1f, 5.38f, -0.01f, 0.18f},
                                                  {12.52f, 4.0f, 4.8f, 0.07f, 0.2f}}};

// Everything behind the nose that the Bf 109F-4 and G-6 share (design/planes/bf109g6.md: their
// outlines agree within about 0.05 u): the cockpit section, the rear body and the tail cone, the
// hood, the fin with `rudder` behind it, the exhausts, the wing and its radiators, and the
// tailplane.
void bf109f_airframe(std::vector<Block>& m, Rgb8 rudder) {
    // The cockpit section, the rear body and the tail cone: 75 and 74 on top in turn, the sides
    // mottled, 76 underneath.
    constexpr Section kCockpit{0.95f, -1.4f, 1.35f};
    constexpr Section kRearBack{0.66f, -0.82f, 1.68f};
    constexpr Section kRearFront{0.85f, -1.3f, 1.88f};
    constexpr Section kConeBack{0.12f, 0.27f, 1.07f};
    coats(m, 0.5f, kCockpit, 5.4f, kCockpit, {cut_at(kCockpit, kCockpit, 0.8f, kRlm76Mottle)},
          kRlm75, kRlm76, Part::Fuselage);
    coats(m, -3.5f, kRearBack, 0.5f, kRearFront,
          {cut_at(kRearBack, kRearFront, 0.8f, kRlm76Mottle)}, kRlm74, kRlm76, Part::Tail);
    coats(m, -9.3f, kConeBack, -3.5f, kRearBack, {cut_at(kConeBack, kRearBack, 0.8f, kRlm76Mottle)},
          kRlm75, kRlm76, Part::Tail);
    // The windscreen, the hood and the pilot's head.
    m.push_back(
        taper_y(3.56f, 0.69f, 1.35f, 1.88f, 3.99f, 0.5f, 1.35f, 1.4f, kGlass, Part::Cockpit));
    m.push_back(box(-0.69f, 0.69f, 0.5f, 3.56f, 1.35f, 1.89f, kGlass, Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 1.4f, 2.4f, 1.35f, 1.95f, kLeather, Part::Cockpit));
    // The fin in two steps to its rounded top, mottled; the rudder behind the hinge in two, and its
    // foot under the tail cone. 0.44 u thick, as the Hurricane's: the drawing's 0.26 drops out of
    // the sprite seen from ahead or behind.
    for (const Profile& yz :
         {Profile{{{-9.63f, 1.07f}, {-6.9f, 1.07f}, {-7.71f, 2.0f}, {-9.63f, 2.0f}}},
          Profile{{{-9.63f, 2.0f}, {-7.71f, 2.0f}, {-8.9f, 3.42f}, {-9.63f, 3.52f}}}}) {
        m.push_back(profile(0.22f, yz, kRlm76Mottle, Part::Tail));
    }
    for (const Profile& yz :
         {Profile{{{-11.25f, 0.88f}, {-9.3f, 0.27f}, {-9.3f, 1.07f}, {-11.27f, 1.07f}}},
          Profile{{{-11.27f, 1.07f}, {-9.63f, 1.07f}, {-9.63f, 2.6f}, {-10.82f, 2.6f}}},
          Profile{{{-10.82f, 2.6f}, {-9.63f, 2.6f}, {-9.63f, 3.52f}, {-10.25f, 3.3f}}}}) {
        m.push_back(profile(0.22f, yz, rudder, Part::Tail));
    }
    // The wing with its rounded tips.
    const auto& kWing = kBf109fWing;
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(
            paint(side_box(side, 1.02f, 1.12f, 6.24f, 9.24f, -0.68f, -0.49f, kDark, Part::Engine)));
        // The wing root fillets, under the wing's root.
        m.push_back(
            paint(side_box(side, 0.95f, 1.15f, 0.6f, 5.8f, -1.4f, -0.9f, kRlm76, Part::Fuselage)));
        splinter_wing(m, side, kWing, kRlm74, kRlm75, kRlm76);
        // The shallow radiator under the wing, the wing's (owner, 2026-12-04), and paint.
        m.push_back(paint(
            side_box(side, 1.35f, 3.4f, 2.09f, 3.33f, -1.53f, -1.0f, kRlm76, wing_part(side))));
        // The tailplane and its rounded tip (from 2.2 u out, wide enough to show at every
        // heading), one colour a side.
        const Rgb8 tail = side < 0.0f ? kRlm75 : kRlm74;
        m.push_back(plan_block(side,
                               {{{0.13f, -10.25f, 1.64f, 1.84f},
                                 {2.2f, -10.09f, 1.64f, 1.84f},
                                 {2.2f, -8.12f, 1.64f, 1.84f},
                                 {0.13f, -7.86f, 1.64f, 1.84f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{2.2f, -10.09f, 1.64f, 1.84f},
                                 {3.44f, -9.8f, 1.64f, 1.84f},
                                 {3.44f, -8.35f, 1.64f, 1.84f},
                                 {2.2f, -8.12f, 1.64f, 1.84f}}},
                               tail, Part::Tail));
    }
}

} // namespace

// The Messerschmitt Bf 109F-4 (design/planes/bf109f4.md) as delivered in 1941, from its reference
// drawing at 1.3 ft per u: the big spinner blended into a longer, rounder cowling with the slim oil
// cooler under it and the rounded supercharger intake on the port side, the hood, the wing with
// its rounded tips in four tapered panels a side and the shallow radiators under it, and the
// rounded fin with the cantilever tailplane, no struts. RLM 74 and 75 in a splinter above, 76
// underneath and up the sides, the sides mottled; the whole nose yellow (the 1940 "yellow
// motor-nose") and the rudder (owner, 2026-12-05, picked from the paint pictures), no national
// insignia; the game's red spinner. 25.0 u across, 22.55 u long, 5.06 u from the oil cooler to the
// fin top.
std::vector<Block> bf109f_model() {
    std::vector<Block> m;
    // The spinner; the nose and cowling, yellow all round, with the oil cooler under them and the
    // supercharger intake on the port side; the exhaust stacks.
    m.push_back(taper_y(10.09f, 0.78f, -0.96f, 0.68f, 11.28f, 0.08f, -0.21f, -0.06f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(9.0f, 0.93f, -1.15f, 0.91f, 10.09f, 0.74f, -0.98f, 0.71f, kRlm04, Part::Engine));
    m.push_back(
        taper_y(5.4f, 1.02f, -1.36f, 1.29f, 9.0f, 0.93f, -1.15f, 0.91f, kRlm04, Part::Engine));
    m.push_back(paint(box(-0.55f, 0.55f, 6.19f, 8.13f, -1.54f, -1.25f, kRlm04, Part::Engine)));
    m.push_back(paint(box(-1.39f, -1.02f, 5.9f, 6.7f, -0.15f, 0.35f, kRlm04, Part::Engine)));
    bf109f_airframe(m, kRlm04);
    return m;
}

namespace {
// A band round a body from y0 to y1 (the body's section at y from `section`), a hair proud of it
// and reaching under its belly's coat: paint, the tail's. Split at `knots` (where the body's
// sections change slope), so it follows the body.
template <typename SectionAt>
void band_on(std::vector<Block>& m, float y0, float y1, const SectionAt& section,
             std::initializer_list<float> knots, Rgb8 colour) {
    constexpr float kProud = 0.04f;
    float from = std::min(y0, y1);
    const float to = std::max(y0, y1);
    while (from < to) {
        float next = to;
        for (const float k : knots) {
            if (k > from + 0.01f && k < next) {
                next = k;
            }
        }
        const Section a = section(from);
        const Section b = section(next);
        m.push_back(
            paint(taper_y(from, a.half + kProud, a.bottom - kProud, a.top + kProud, next,
                          b.half + kProud, b.bottom - kProud, b.top + kProud, colour, Part::Tail)));
        from = next;
    }
}

} // namespace

// The Messerschmitt Bf 109G-6 (design/planes/bf109g6.md) of late 1943, from its reference drawing
// at 1.3 ft per u: the Bf 109F-4's airframe (their outlines agree within about 0.05 u) with the two
// bulges over the MG 131s' breeches ahead of the windscreen ("die Beule") and the fixed tailwheel.
// RLM 74 and 75 in a splinter above, 76 underneath and up the sides, the sides mottled; Germany's
// 1940-42 ID marks in the game, the whole nose yellow and the rudder (owner, 2026-12-07, picked
// from the paint pictures), the bulges camouflaged so they read against the yellow; no national
// insignia; the game's red spinner. 25.0 u across, 22.55 u long, 5.06 u from the oil cooler to the
// fin top.
std::vector<Block> bf109g6_model() {
    std::vector<Block> m;
    // The spinner; the nose and cowling, yellow all round, with the oil cooler under them and the
    // supercharger intake on the port side; the bulges over the MG 131s in RLM 74, rising a little
    // over the cowling and the cockpit section behind it.
    m.push_back(taper_y(10.09f, 0.78f, -0.96f, 0.68f, 11.28f, 0.08f, -0.21f, -0.06f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(9.0f, 0.93f, -1.15f, 0.91f, 10.09f, 0.74f, -0.98f, 0.71f, kRlm04, Part::Engine));
    m.push_back(
        taper_y(5.4f, 1.02f, -1.36f, 1.29f, 9.0f, 0.93f, -1.15f, 0.91f, kRlm04, Part::Engine));
    m.push_back(paint(box(-0.55f, 0.55f, 6.19f, 8.13f, -1.54f, -1.25f, kRlm04, Part::Engine)));
    m.push_back(paint(box(-1.39f, -1.02f, 5.9f, 6.7f, -0.15f, 0.35f, kRlm04, Part::Engine)));
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(paint(bevel(4.81f, 0.38f, 0.25f, 0.34f, 1.36f, 5.45f, 0.38f, 0.25f, 0.34f,
                                1.41f, kRlm74, Part::Engine, side * 0.6f)));
        m.push_back(paint(bevel(5.45f, 0.38f, 0.25f, 0.34f, 1.41f, 6.14f, 0.38f, 0.25f, 0.34f,
                                1.24f, kRlm74, Part::Engine, side * 0.6f)));
    }
    // The fixed tailwheel, only for looks.
    m.push_back(paint(box(-0.17f, 0.17f, -9.23f, -8.37f, -0.75f, 0.15f, kDark, Part::Tail)));
    bf109f_airframe(m, kRlm04);
    return m;
}

// The Focke-Wulf Fw 190A-3 (design/planes/fw190a3.md) as flown in 1942, from its reference drawing
// at 1.3 ft per u: the BMW 801's big round cowling with its lip, a dark engine face and a small
// spinner, the gun deck rising to the windscreen, the bulged hood, the exhaust slots behind the
// cowling, the broad wing in four tapered panels a side with its rounded tips and about 6 degrees
// of dihedral on the mid-line, and the tall fin and rudder. RLM 74 and 75 in a splinter above, 76
// underneath and up the sides with patches of 75; the whole cowling yellow and the rudder (owner,
// 2026-12-05, picked from the paint pictures), no national insignia; the game's red spinner. 26.5 u
// across, 22.1 u long, 5.4 u from the cowling's underside to the fin top.
std::vector<Block> fw190_model() {
    std::vector<Block> m;
    // The spinner; the cowling's lip and the cowling, yellow all round; the dark engine face
    // inside the lip.
    m.push_back(taper_y(9.61f, 0.56f, -0.56f, 0.57f, 11.04f, 0.06f, -0.06f, 0.06f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kLip{1.1f, -1.1f, 1.05f};
    constexpr Section kCowlFront{1.63f, -1.59f, 1.58f};
    constexpr Section kFirewall{1.63f, -1.62f, 1.78f};
    round_cowl(m, 8.73f, kCowlFront, 9.58f, kLip, kRlm04);
    round_cowl(m, 6.47f, kFirewall, 8.73f, kCowlFront, kRlm04);
    m.push_back(paint(box(-0.98f, 0.98f, 9.56f, 9.63f, -0.98f, 0.93f, kDark, Part::Engine)));
    // The gun deck, the cockpit's body under the hood, the rear fuselage, the rear body dipping
    // behind the cockpit and rising to the fin, and the tail cone: 74 and 75 on top in turn, the
    // sides and the underside 76.
    constexpr Section kDeckBack{1.4f, -1.5f, 1.94f};
    constexpr Section kSillBack{1.1f, -1.29f, 1.3f};
    constexpr Section kSillFront{1.4f, -1.5f, 1.3f};
    constexpr Section kRearBack{0.88f, -1.17f, 1.75f};
    constexpr Section kRearFront{1.1f, -1.29f, 2.03f};
    constexpr Section kDip{0.54f, -0.86f, 1.16f};
    constexpr Section kFinRoot{0.42f, -0.74f, 1.45f};
    constexpr Section kConeBack{0.17f, -0.4f, 1.45f};
    constexpr float kSides = 0.75f;
    coats(m, 3.71f, kDeckBack, 6.47f, kFirewall, {cut_at(kDeckBack, kFirewall, kSides, kRlm76)},
          kRlm74, kRlm76, Part::Fuselage);
    coats(m, -0.62f, kSillBack, 3.71f, kSillFront, {cut_at(kSillBack, kSillFront, kSides, kRlm76)},
          kRlm75, kRlm76, Part::Fuselage);
    coats(m, -2.0f, kRearBack, -0.62f, kRearFront, {cut_at(kRearBack, kRearFront, kSides, kRlm76)},
          kRlm74, kRlm76, Part::Fuselage);
    coats(m, -5.8f, kDip, -2.0f, kRearBack, {cut_at(kDip, kRearBack, kSides, kRlm76)}, kRlm75,
          kRlm76, Part::Tail);
    coats(m, -7.19f, kFinRoot, -5.8f, kDip, {cut_at(kFinRoot, kDip, kSides, kRlm76)}, kRlm74,
          kRlm76, Part::Tail);
    coats(m, -9.62f, kConeBack, -7.19f, kFinRoot, {cut_at(kConeBack, kFinRoot, kSides, kRlm76)},
          kRlm75, kRlm76, Part::Tail);
    // The mottle: patches of 75 on the sides, a hair proud of them, by the cockpit and behind it.
    const auto side_at = [&](float y) {
        return y >= -0.62f ? section_at(-0.62f, kSillBack, 3.71f, kSillFront, y)
                           : section_at(-5.8f, kDip, -2.0f, kRearBack, y);
    };
    for (const auto& [back, front, lo, hi] : {std::array<float, 4>{0.4f, 2.2f, -0.2f, 0.5f},
                                              std::array<float, 4>{-4.6f, -3.0f, -0.3f, 0.6f}}) {
        const Section a = side_at(back);
        const Section b = side_at(front);
        m.push_back(paint(taper_y(back, a.half + 0.04f, lo, hi, front, b.half + 0.04f, lo, hi,
                                  kRlm75, back >= -0.62f ? Part::Fuselage : Part::Tail)));
    }
    // The windscreen, the bulged hood narrowing to its top and its back, and the pilot's head.
    m.push_back(taper_y(2.6f, 0.7f, 1.3f, 2.48f, 3.71f, 0.4f, 1.3f, 1.94f, kGlass, Part::Cockpit));
    m.push_back(bevel(0.7f, 0.74f, 0.32f, 1.3f, 2.55f, 2.6f, 0.74f, 0.32f, 1.3f, 2.55f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.62f, 0.4f, 0.15f, 1.3f, 2.03f, 0.7f, 0.74f, 0.32f, 1.3f, 2.55f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 0.8f, 1.7f, 1.3f, 2.6f, kLeather, Part::Cockpit));
    // The fin in two pieces under its leading edge, 76, with a patch of 75 a hair proud of it; the
    // rudder in two, to its rounded top, yellow.
    for (const Profile& yz :
         {Profile{{{-9.62f, 1.2f}, {-7.1f, 1.2f}, {-7.77f, 2.2f}, {-9.62f, 2.2f}}},
          Profile{{{-9.62f, 2.2f}, {-7.77f, 2.2f}, {-8.9f, 3.72f}, {-9.62f, 3.76f}}}}) {
        m.push_back(profile(0.2f, yz, kRlm76, Part::Tail));
    }
    m.push_back(paint(profile(0.24f, {{{-9.5f, 2.3f}, {-8.0f, 2.3f}, {-8.5f, 3.0f}, {-9.5f, 3.0f}}},
                              kRlm75, Part::Tail)));
    for (const Profile& yz :
         {Profile{{{-10.82f, 0.12f}, {-9.62f, -0.37f}, {-9.62f, 1.45f}, {-11.04f, 1.45f}}},
          Profile{{{-11.04f, 1.45f}, {-9.62f, 1.45f}, {-9.62f, 3.73f}, {-10.3f, 3.45f}}}}) {
        m.push_back(profile(0.18f, yz, kRlm04, Part::Tail));
    }
    // The broad wing with its rounded tips: four tapered panels a side, thinning toward the tip.
    constexpr std::array<WingStation, 5> kWing{{{1.3f, 1.23f, 6.84f, -1.15f, -0.4f},
                                                {6.5f, 1.81f, 6.33f, -0.72f, -0.08f},
                                                {11.7f, 2.44f, 5.8f, -0.05f, 0.28f},
                                                {12.9f, 3.0f, 5.65f, 0.15f, 0.35f},
                                                {13.25f, 4.05f, 4.8f, 0.22f, 0.36f}}};
    for (const float side : {-1.0f, 1.0f}) {
        // The exhaust slots behind the cowling (the fuselage's: an Engine block there would
        // stretch the engine's hits back over the gun deck, core/hitbox.cpp).
        m.push_back(
            paint(side_box(side, 1.45f, 1.62f, 5.37f, 6.07f, 0.06f, 0.76f, kDark, Part::Fuselage)));
        splinter_wing(m, side, kWing, kRlm74, kRlm75, kRlm76);
        // The tailplane and its rounded tip, one colour a side.
        const Rgb8 tail = side < 0.0f ? kRlm75 : kRlm74;
        m.push_back(plan_block(side,
                               {{{0.2f, -9.46f, 0.58f, 0.84f},
                                 {3.8f, -9.46f, 0.58f, 0.84f},
                                 {3.8f, -7.47f, 0.58f, 0.84f},
                                 {0.2f, -7.19f, 0.58f, 0.84f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{3.8f, -9.46f, 0.58f, 0.84f},
                                 {4.75f, -8.95f, 0.58f, 0.84f},
                                 {4.75f, -7.8f, 0.58f, 0.84f},
                                 {3.8f, -7.47f, 0.58f, 0.84f}}},
                               tail, Part::Tail));
    }
    return m;
}

namespace {

// A late Fw 190 as its own reference drawing traced it (design/planes/fw190a8.md, fw190f8.md). The
// A-8 and F-8 are one airframe, traced twice from Huber's A-8 three-view; each keeps its own trace.
struct LateFw190 {
    float spinner_back;          // the spinner runs from here to its tip, tip_y
    float spinner_half;          // its half-width and height there
    float lip_y;                 // the cowling's armoured lip ring
    Section lip;                 //
    float cowl_y;                // where the lip has widened to the full cowling
    Section cowl;                //
    float firewall_y;            //
    Section firewall;            // the cowling's back
    std::array<float, 5> cheek;  // the bulge low on each side of the cowling: y0, y1, out, z0, z1
    float deck_y;                // the gun deck runs back to here, the windscreen's foot
    Section deck;                //
    Section deck_front;          // the gun deck at the firewall
    std::array<float, 7> cover;  // over the MG 131s, each side: in, out, y0, y1, z0, top0, top1
    float sill_y;                // the cockpit's body runs back to here, the hood's end
    Section sill;                //
    Section sill_front;          // the cockpit's body at deck_y
    float rear_y;                // the rear fuselage runs back to here
    Section rear;                //
    Section rear_front;          // the rear fuselage at sill_y
    float dip_y;                 // the spine's lowest place behind the cockpit
    Section dip;                 //
    float fin_y;                 // the rear body's end, under the fin's foot
    Section fin_root;            //
    float cone_y;                // the tail cone's end, at the rudder's hinge
    Section cone;                //
    std::array<float, 6> screen; // the windscreen: y back, y front, half back and front, top back
                                 // and front
    std::array<std::array<float, 3>, 4> hood; // from the windscreen back: y, half-width, top
    float sill_z;                             // the glazing's foot
    std::array<float, 2> pilot;               // his head, y back and front
    std::array<WingStation, 5> wing;
    std::array<std::array<float, 3>, 3> tailplane; // root, mid, tip: x, back, front
    std::array<float, 2> tailplane_z;              // its underside and top
    std::array<Profile, 2> fin;                    // under its leading edge
    std::array<Profile, 2> rudder;                 // behind the hinge
    std::array<float, 4> exhausts;                 // y0, y1, z0, z1
    std::array<float, 2> exhaust_x;                // in, out
    Part exhaust_part;           // the fuselage's behind the firewall, the engine's ahead of it
    std::array<float, 6> intake; // the D-9's supercharger scoop, starboard: x0, x1, y0, y1, z0, z1
    float tip_y;                 // the spinner's tip
    float hood_top;              // the hood's half-width at its top, a share of that at the sill
    Rgb8 first;  // the camouflage's two colours: the gun deck's top and the starboard
    Rgb8 second; // wing's root, and the other
};

constexpr LateFw190 kFw190A8{
    10.21f,
    0.57f,
    9.76f,
    {1.12f, -1.14f, 1.12f},
    8.73f,
    {1.6f, -1.6f, 1.59f},
    6.68f,
    {1.6f, -1.63f, 1.75f},
    {6.71f, 8.9f, 1.75f, -0.95f, -0.06f},
    3.58f,
    {1.4f, -1.52f, 1.94f},
    {1.55f, -1.63f, 1.79f},
    {0.05f, 0.4f, 4.02f, 6.51f, 1.6f, 1.97f, 1.86f},
    -0.71f,
    {1.1f, -1.27f, 1.4f},
    {1.4f, -1.52f, 1.4f},
    -2.0f,
    {0.9f, -1.18f, 1.8f},
    {1.1f, -1.27f, 2.02f},
    -5.95f,
    {0.53f, -0.87f, 1.16f},
    -7.32f,
    {0.42f, -0.72f, 1.4f},
    -9.63f,
    {0.17f, -0.45f, 1.45f},
    {2.45f, 3.58f, 0.85f, 0.46f, 2.51f, 1.92f},
    {{{2.45f, 0.85f, 2.51f}, {0.9f, 0.7f, 2.34f}, {-0.24f, 0.52f, 2.12f}, {-0.71f, 0.3f, 2.02f}}},
    1.4f,
    {0.8f, 1.7f},
    {{{1.4f, 1.09f, 7.1f, -1.15f, -0.4f},
      {6.5f, 1.65f, 6.19f, -0.71f, -0.1f},
      {11.7f, 2.23f, 5.69f, -0.1f, 0.3f},
      {12.83f, 2.74f, 5.55f, 0.18f, 0.37f},
      {13.26f, 4.08f, 4.44f, 0.25f, 0.4f}}},
    {{{0.42f, -9.61f, -7.35f}, {3.8f, -9.61f, -7.64f}, {4.74f, -9.1f, -7.95f}}},
    {0.48f, 0.8f},
    {{Profile{{{-9.63f, 1.2f}, {-7.05f, 1.2f}, {-7.93f, 2.2f}, {-9.63f, 2.2f}}},
      Profile{{{-9.63f, 2.2f}, {-7.93f, 2.2f}, {-9.0f, 3.68f}, {-9.63f, 3.77f}}}}},
    {{Profile{{{-10.93f, 0.11f}, {-9.63f, -0.39f}, {-9.63f, 0.89f}, {-11.21f, 0.89f}}},
      Profile{{{-11.21f, 0.89f}, {-9.63f, 0.89f}, {-9.63f, 3.72f}, {-10.46f, 3.4f}}}}},
    {5.0f, 6.6f, -0.25f, 0.65f},
    {1.45f, 1.62f},
    Part::Fuselage,
    {},
    11.21f,
    0.47f,
    kRlm74,
    kRlm75};

constexpr LateFw190 kFw190F8{
    9.79f,
    0.63f,
    9.73f,
    {1.12f, -1.1f, 1.1f},
    8.72f,
    {1.62f, -1.58f, 1.59f},
    6.75f,
    {1.62f, -1.65f, 1.77f},
    {6.98f, 8.75f, 1.8f, -0.75f, -0.1f},
    3.61f,
    {1.4f, -1.53f, 1.94f},
    {1.62f, -1.65f, 1.77f},
    {0.0f, 0.6f, 4.9f, 6.2f, 1.6f, 1.97f, 1.88f},
    -0.71f,
    {1.08f, -1.21f, 1.24f},
    {1.4f, -1.53f, 1.24f},
    -2.3f,
    {0.88f, -1.16f, 1.73f},
    {1.08f, -1.21f, 2.04f},
    -5.84f,
    {0.55f, -0.87f, 1.17f},
    -7.26f,
    {0.45f, -0.73f, 1.42f},
    -9.6f,
    {0.15f, -0.4f, 1.42f},
    {2.33f, 3.61f, 0.84f, 0.44f, 2.51f, 1.92f},
    {{{2.33f, 0.84f, 2.51f}, {1.5f, 0.86f, 2.45f}, {0.5f, 0.8f, 2.3f}, {-0.71f, 0.62f, 2.04f}}},
    1.24f,
    {0.3f, 1.2f},
    {{{1.3f, 1.0f, 7.19f, -1.4f, -0.42f},
      {6.5f, 1.65f, 6.2f, -0.7f, -0.07f},
      {11.7f, 2.2f, 5.69f, 0.02f, 0.33f},
      {12.82f, 2.72f, 5.51f, 0.19f, 0.39f},
      {13.26f, 3.8f, 4.5f, 0.27f, 0.41f}}},
    {{{0.5f, -9.61f, -7.35f}, {3.8f, -9.61f, -7.63f}, {4.75f, -9.1f, -7.9f}}},
    {0.52f, 0.82f},
    {{Profile{{{-9.6f, 1.2f}, {-7.1f, 1.2f}, {-7.92f, 2.2f}, {-9.6f, 2.2f}}},
      Profile{{{-9.6f, 2.2f}, {-7.92f, 2.2f}, {-9.1f, 3.72f}, {-9.6f, 3.82f}}}}},
    {{Profile{{{-10.96f, 0.13f}, {-9.6f, -0.37f}, {-9.6f, 0.84f}, {-11.21f, 0.84f}}},
      Profile{{{-11.21f, 0.84f}, {-9.6f, 0.84f}, {-9.6f, 3.73f}, {-10.42f, 3.44f}}}}},
    {5.35f, 5.94f, 0.19f, 0.78f},
    {1.45f, 1.62f},
    Part::Fuselage,
    {},
    11.21f,
    0.47f,
    kRlm74,
    kRlm75};

// The late-war camouflage (design/planes/fw190d9.md, Colours): RLM 81 and 82 over 76 from
// September 1944, screen estimates lifted from Marshall's chart as the German set's 74 and 75 are,
// so they don't read black over the farmland.
constexpr Rgb8 kRlm81{96, 84, 70};
constexpr Rgb8 kRlm82{80, 98, 68};

// The Fw 190D-9 (design/planes/fw190d9.md) as its reference traced it: the Jumo 213's long nose
// behind the annular radiator's lip ring, the gun deck, the blown hood, and the rear body with the
// tail plug, the A-series' wing and tail. No cheeks or gun covers (zeros); its exhausts are the
// engine's, ahead of the firewall.
constexpr LateFw190 kFw190D9{
    11.45f,
    0.74f,
    11.4f,
    {1.12f, -1.08f, 1.14f},
    10.6f,
    {1.42f, -1.47f, 1.41f},
    6.29f,
    {1.42f, -1.62f, 1.65f},
    {},
    3.39f,
    {1.45f, -1.6f, 1.84f},
    {1.45f, -1.62f, 1.65f},
    {},
    -0.64f,
    {1.12f, -1.4f, 1.21f},
    {1.4f, -1.6f, 1.21f},
    -2.0f,
    {0.97f, -1.3f, 1.73f},
    {1.12f, -1.4f, 2.02f},
    -6.2f,
    {0.57f, -0.97f, 1.05f},
    -7.5f,
    {0.5f, -0.85f, 1.16f},
    -11.55f,
    {0.17f, -0.37f, 1.43f},
    {2.2f, 3.39f, 0.78f, 0.42f, 2.39f, 1.84f},
    {{{2.2f, 0.78f, 2.39f}, {1.5f, 0.77f, 2.51f}, {0.5f, 0.76f, 2.34f}, {-0.64f, 0.58f, 2.02f}}},
    1.21f,
    {0.3f, 1.3f},
    {{{1.4f, 0.9f, 7.0f, -1.22f, -0.52f},
      {6.5f, 1.49f, 6.06f, -0.8f, -0.16f},
      {11.7f, 2.11f, 5.54f, -0.04f, 0.24f},
      {12.75f, 2.51f, 5.44f, 0.13f, 0.31f},
      {13.25f, 3.95f, 4.29f, 0.21f, 0.35f}}},
    {{{0.45f, -10.99f, -8.74f}, {3.8f, -10.99f, -9.03f}, {4.74f, -10.5f, -9.35f}}},
    {0.64f, 0.84f},
    {{Profile{{{-11.55f, 1.2f}, {-8.5f, 1.2f}, {-9.38f, 2.2f}, {-11.55f, 2.2f}}},
      Profile{{{-11.55f, 2.2f}, {-9.38f, 2.2f}, {-10.5f, 3.7f}, {-11.55f, 3.76f}}}}},
    {{Profile{{{-12.6f, 0.02f}, {-11.55f, -0.37f}, {-11.55f, 0.9f}, {-12.97f, 0.9f}}},
      Profile{{{-12.97f, 0.9f}, {-11.55f, 0.9f}, {-11.55f, 3.75f}, {-12.4f, 3.25f}}}}},
    {6.55f, 9.57f, -0.62f, -0.24f},
    {1.42f, 1.56f},
    Part::Engine,
    {1.35f, 1.94f, 6.8f, 8.55f, 0.2f, 0.85f},
    12.99f,
    0.53f,
    kRlm81,
    kRlm82};

// The round cowling of round_cowl, an octagon seen from ahead, in three colours: `low` on its lower
// chamfer (up to z -0.5), `sides` on the band over it, and `top` on the top chamfer. The lowest
// piece is the structure, the rest paint.
void round_cowl3(std::vector<Block>& m, float y0, Section a, float y1, Section b, Rgb8 low,
                 Rgb8 sides, Rgb8 top) {
    constexpr float kThird = -0.5f;
    constexpr float kFlat = 0.6f;
    const auto shoulder = [](Section s) { return s.bottom + s.top - kThird; };
    m.push_back(bevel(y0, a.half * kFlat, a.half, a.bottom, kThird, y1, b.half * kFlat, b.half,
                      b.bottom, kThird, low, Part::Engine));
    m.push_back(paint(taper_y(y0, a.half, kThird, shoulder(a), y1, b.half, kThird, shoulder(b),
                              sides, Part::Engine)));
    m.push_back(paint(bevel(y0, a.half, a.half * kFlat, shoulder(a), a.top, y1, b.half,
                            b.half * kFlat, shoulder(b), b.top, top, Part::Engine)));
}

// A wing's section `x` out from the middle, between its stations.
template <std::size_t N> WingStation wing_at(const std::array<WingStation, N>& wing, float x) {
    for (std::size_t i = 0; i + 1 < N; ++i) {
        if (x <= wing[i + 1].x || i + 2 == N) {
            return station_between(wing[i], wing[i + 1],
                                   (x - wing[i].x) / (wing[i + 1].x - wing[i].x));
        }
    }
    return wing[0];
}

// Luftflotte 4's yellow V under the port wing, from September 1944 (design/planes/fw190f8.md): its
// point near the trailing edge, its arms 0.64 u wide at 45 degrees, opening forward to the leading
// edge, and over it onto the wing's top for 0.6 m (1.54 u). Paint, a hair under the wing's coat.
template <std::size_t N>
void luftflotte4_v(std::vector<Block>& m, const std::array<WingStation, N>& wing) {
    constexpr float kHalf = 0.4525f; // half an arm across, along the span: 0.32 / cos 45
    constexpr float kOver = 1.54f;
    constexpr float kTip = 8.2f; // the point, x and y
    constexpr float kTipY = 2.3f;
    constexpr float kSide = -1.0f; // the port wing
    const auto under = [&wing](float x, float y) {
        const WingStation s = wing_at(wing, x);
        return PlanPoint{x, y, s.bottom - 2.0f * kCoat, s.bottom - kCoat};
    };
    const auto arm = [&](float x0, float x1) { // a straight piece of an arm, x0 nearer the point
        const float y0 = kTipY + std::abs(x0 - kTip);
        const float y1 = kTipY + std::abs(x1 - kTip);
        m.push_back(paint(plan_block(kSide,
                                     {{under(x0 - kHalf, y0), under(x0 + kHalf, y0),
                                       under(x1 + kHalf, y1), under(x1 - kHalf, y1)}},
                                     kRlm04, Part::LeftWing)));
    };
    // Each arm meets the leading edge where its 45 degrees reach it: the inner at x 3.78, the
    // outer at 11.6 (on this wing). The inner one crosses the panels' joint at 6.5.
    const float inner = 3.78f;
    const float outer = 11.6f;
    arm(kTip, 6.5f);
    arm(6.5f, inner);
    arm(kTip, outer);
    for (const float x : {inner, outer}) {
        const auto top = [&wing](float at, bool front) {
            const WingStation s = wing_at(wing, at);
            return PlanPoint{at, front ? s.front : s.front - kOver, s.top, s.top + kCoat};
        };
        m.push_back(paint(plan_block(kSide,
                                     {{top(x - kHalf, false), top(x + kHalf, false),
                                       top(x + kHalf, true), top(x - kHalf, true)}},
                                     kRlm04, Part::LeftWing)));
    }
}

// Which late Fw 190 a build is.
enum class LateFwKind : std::uint8_t { A8, F8, D9 };

// A late Fw 190, each in the ID marks the owner picked from the paint pictures (2026-12-07): the
// A-8 and D-9 Germany's 1940-42 marks in the game, the whole cowling and the rudder yellow; the
// F-8 its own 1944 marks on the Eastern Front, the cowling's lower chamfer yellow, a yellow band
// round the rear fuselage, the wingtips' undersides, and Luftflotte 4's yellow V under the port
// wing.
std::vector<Block> late_fw190_build(const LateFw190& p, LateFwKind kind) {
    const bool f8 = kind == LateFwKind::F8;
    const bool yellow_nose = !f8;
    const Rgb8 low = yellow_nose || f8 ? kRlm04 : kRlm76;
    const Rgb8 sides = yellow_nose ? kRlm04 : kRlm76;
    const Rgb8 top = yellow_nose ? kRlm04 : p.first;
    std::vector<Block> m;
    // The spinner, and on the A-8 the dark cooling fan behind it inside the lip; the cowling's lip
    // and the cowling, in three colours for the F-8's yellow underside; the dark engine face inside
    // the lip (the D-9's annular radiator); the bulge low on each side of the cowling; the D-9's
    // supercharger scoop on its starboard side.
    m.push_back(taper_y(p.spinner_back, p.spinner_half, -p.spinner_half, p.spinner_half, p.tip_y,
                        0.06f, -0.06f, 0.06f, kSpinnerColour, Part::Engine));
    if (p.spinner_back - p.lip_y > 0.1f) {
        m.push_back(
            paint(box(-0.6f, 0.6f, p.lip_y, p.spinner_back, -0.6f, 0.6f, kDark, Part::Engine)));
    }
    round_cowl3(m, p.cowl_y, p.cowl, p.lip_y, p.lip, low, sides, top);
    round_cowl3(m, p.firewall_y, p.firewall, p.cowl_y, p.cowl, low, sides, top);
    m.push_back(paint(box(-p.lip.half + 0.12f, p.lip.half - 0.12f, p.lip_y - 0.07f, p.lip_y,
                          p.lip.bottom + 0.12f, p.lip.top - 0.12f, kDark, Part::Engine)));
    const auto [cheek0, cheek1, cheek_out, cheek_lo, cheek_hi] = p.cheek;
    if (cheek_out > 0.0f) {
        for (const float side : {-1.0f, 1.0f}) {
            m.push_back(paint(side_box(side, p.firewall.half - 0.05f, cheek_out, cheek0, cheek1,
                                       cheek_lo, cheek_hi, sides, Part::Engine)));
        }
    }
    const auto [intake_in, intake_out, intake0, intake1, intake_lo, intake_hi] = p.intake;
    if (intake_out > intake_in) {
        m.push_back(paint(side_box(1.0f, intake_in, intake_out, intake0, intake1, intake_lo,
                                   intake_hi, sides, Part::Engine)));
    }
    // The gun deck, the cockpit's body under the hood, the rear fuselage, the rear body dipping
    // behind the cockpit and rising to the fin, and the tail cone: the camouflage's two colours on
    // top in turn, the sides and the underside 76.
    constexpr float kSides = 0.75f;
    const auto body = [&m](float y0, Section a, float y1, Section b, Rgb8 colour, Part part) {
        coats(m, y0, a, y1, b, {cut_at(a, b, kSides, kRlm76)}, colour, kRlm76, part);
    };
    body(p.deck_y, p.deck, p.firewall_y, p.deck_front, p.first, Part::Fuselage);
    body(p.sill_y, p.sill, p.deck_y, p.sill_front, p.second, Part::Fuselage);
    body(p.rear_y, p.rear, p.sill_y, p.rear_front, p.first, Part::Fuselage);
    body(p.dip_y, p.dip, p.rear_y, p.rear, p.second, Part::Tail);
    body(p.fin_y, p.fin_root, p.dip_y, p.dip, p.first, Part::Tail);
    body(p.cone_y, p.cone, p.fin_y, p.fin_root, p.second, Part::Tail);
    // The body's section at y behind the cockpit.
    const auto rear_at = [&p](float y) {
        return y >= p.rear_y  ? section_at(p.rear_y, p.rear, p.sill_y, p.rear_front, y)
               : y >= p.dip_y ? section_at(p.dip_y, p.dip, p.rear_y, p.rear, y)
               : y >= p.fin_y ? section_at(p.fin_y, p.fin_root, p.dip_y, p.dip, y)
                              : section_at(p.cone_y, p.cone, p.fin_y, p.fin_root, y);
    };
    // The mottle: patches of the second colour on the sides, a hair proud of them, by the cockpit
    // and behind it.
    for (const auto& [back, front, lo, hi] : {std::array<float, 4>{0.4f, 2.2f, -0.2f, 0.5f},
                                              std::array<float, 4>{-4.6f, -3.0f, -0.3f, 0.6f}}) {
        const Section a = back >= p.sill_y
                              ? section_at(p.sill_y, p.sill, p.deck_y, p.sill_front, back)
                              : rear_at(back);
        const Section b = front >= p.sill_y
                              ? section_at(p.sill_y, p.sill, p.deck_y, p.sill_front, front)
                              : rear_at(front);
        m.push_back(paint(taper_y(back, a.half + 0.04f, lo, hi, front, b.half + 0.04f, lo, hi,
                                  p.second, back >= p.sill_y ? Part::Fuselage : Part::Tail)));
    }
    // The covers over the MG 131s on the gun deck (the D-9's deck rises to its own).
    const auto [cover_in, cover_out, cover0, cover1, cover_lo, cover_top0, cover_top1] = p.cover;
    if (cover_out > cover_in) {
        for (const float side : {-1.0f, 1.0f}) {
            m.push_back(paint(plan_block(side,
                                         {{{cover_in, cover0, cover_lo, cover_top0},
                                           {cover_out, cover0, cover_lo, cover_top0},
                                           {cover_out, cover1, cover_lo, cover_top1},
                                           {cover_in, cover1, cover_lo, cover_top1}}},
                                         side < 0.0f ? p.second : p.first, Part::Fuselage)));
        }
    }
    // The windscreen, the hood narrowing to its top and its back, and the pilot's head.
    const auto [screen_back, screen_front, screen_half0, screen_half1, screen_top0, screen_top1] =
        p.screen;
    m.push_back(taper_y(screen_back, screen_half0, p.sill_z, screen_top0, screen_front,
                        screen_half1, p.sill_z, screen_top1, kGlass, Part::Cockpit));
    for (std::size_t i = 0; i + 1 < p.hood.size(); ++i) {
        const auto [y1, half1, top1] = p.hood[i];
        const auto [y0, half0, top0] = p.hood[i + 1];
        m.push_back(bevel(y0, half0, half0 * p.hood_top, p.sill_z, top0, y1, half1,
                          half1 * p.hood_top, p.sill_z, top1, kGlass, Part::Cockpit));
    }
    m.push_back(
        box(-0.35f, 0.35f, p.pilot[0], p.pilot[1], p.sill_z, 2.4f, kLeather, Part::Cockpit));
    // The fin under its leading edge, 76, with a patch of the second colour a hair proud of it;
    // the rudder behind the hinge to its rounded top. The fin 0.44 u thick and the rudder 0.36, as
    // on the Bf 109F-4 and the A-3: thinner, they drop out of the sprite seen from ahead or behind.
    for (const Profile& yz : p.fin) {
        m.push_back(profile(0.22f, yz, kRlm76, Part::Tail));
    }
    m.push_back(paint(profile(0.26f,
                              {{{p.cone_y + 0.12f, 2.3f},
                                {p.cone_y + 1.62f, 2.3f},
                                {p.cone_y + 1.12f, 3.0f},
                                {p.cone_y + 0.12f, 3.0f}}},
                              p.second, Part::Tail)));
    for (const Profile& yz : p.rudder) {
        m.push_back(profile(0.18f, yz, yellow_nose ? kRlm04 : kRlm76, Part::Tail));
    }
    const auto [exhaust0, exhaust1, exhaust_lo, exhaust_hi] = p.exhausts;
    const auto [tail_lo, tail_hi] = p.tailplane_z;
    for (const float side : {-1.0f, 1.0f}) {
        // The exhausts: slots behind the cowling, the fuselage's (an Engine block there would
        // stretch the engine's hits back over the gun deck, core/hitbox.cpp); on the D-9 the
        // stubs along its nose, the engine's.
        m.push_back(paint(side_box(side, p.exhaust_x[0], p.exhaust_x[1], exhaust0, exhaust1,
                                   exhaust_lo, exhaust_hi, kDark, p.exhaust_part)));
        // The broad wing with its rounded tips: four tapered panels a side, thinning toward the
        // tip.
        const std::size_t wing_from = m.size();
        splinter_wing(m, side, p.wing, p.first, p.second, kRlm76);
        const Rgb8 inner = side < 0.0f ? p.second : p.first;
        if (f8) {
            // The F-8's Eastern Front marks: yellow under the wingtips, from 11.7 u out (the tip
            // panels' coats of 76 recoloured, so they hide from above as every coat does).
            for (std::size_t i = wing_from; i < m.size(); ++i) {
                Block& b = m[i];
                const float in = std::min({std::abs(b.corners[0].x), std::abs(b.corners[1].x),
                                           std::abs(b.corners[2].x), std::abs(b.corners[3].x)});
                if (b.detail && b.colour == kRlm76 && in >= p.wing[2].x) {
                    b.colour = kRlm04;
                }
            }
            // The two ETC 50 racks under each wing (their places across the span estimated).
            for (const auto& [in, out, lo, hi] :
                 {std::array<float, 4>{5.48f, 5.72f, -1.15f, -0.75f},
                  std::array<float, 4>{6.28f, 6.52f, -1.05f, -0.65f}}) {
                m.push_back(
                    paint(side_box(side, in, out, 4.0f, 5.6f, lo, hi, kRlm76, wing_part(side))));
            }
        } else if (kind == LateFwKind::A8) {
            // The bulge over the bigger main wheel on the wing's root, and the barrels of the
            // root and outer MG 151/20s out of the leading edge.
            m.push_back(paint(
                side_box(side, 1.85f, 2.79f, 2.24f, 4.65f, -0.45f, -0.2f, inner, wing_part(side))));
            m.push_back(paint(
                side_box(side, 2.24f, 2.38f, 6.6f, 7.5f, -0.94f, -0.8f, kDark, wing_part(side))));
            m.push_back(paint(
                side_box(side, 5.8f, 5.95f, 6.25f, 7.45f, -0.52f, -0.38f, kDark, wing_part(side))));
        }
        // The tailplane and its rounded tip, one colour a side.
        const auto& [root, mid, tip] = p.tailplane;
        const Rgb8 tail = side < 0.0f ? p.second : p.first;
        m.push_back(plan_block(side,
                               {{{root[0], root[1], tail_lo, tail_hi},
                                 {mid[0], mid[1], tail_lo, tail_hi},
                                 {mid[0], mid[2], tail_lo, tail_hi},
                                 {root[0], root[2], tail_lo, tail_hi}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{mid[0], mid[1], tail_lo, tail_hi},
                                 {tip[0], tip[1], tail_lo, tail_hi},
                                 {tip[0], tip[2], tail_lo, tail_hi},
                                 {mid[0], mid[2], tail_lo, tail_hi}}},
                               tail, Part::Tail));
    }
    if (f8) {
        // The ETC 501 under the belly, and its long fairing tapering back to the fuselage.
        m.push_back(paint(box(-0.25f, 0.25f, 2.57f, 5.65f, -2.0f, -1.45f, kRlm76, Part::Fuselage)));
        m.push_back(paint(taper_y(-0.75f, 0.2f, -1.25f, -1.15f, 2.57f, 0.2f, -1.93f, -1.45f, kRlm76,
                                  Part::Fuselage)));
        // The Eastern Front, 1944: a yellow band 40 cm wide round the rear fuselage ahead of the
        // tailplane (Luftflotte 4's order), and Luftflotte 4's V (its yellow cowling band left
        // off: no source places it).
        band_on(m, -7.25f, -6.25f, rear_at, {p.dip_y}, kRlm04);
        luftflotte4_v(m, p.wing);
    }
    return m;
}

} // namespace

// The Focke-Wulf Fw 190A-8 (design/planes/fw190a8.md) of 1944, from its reference drawing at 1.3 ft
// per u: the A-3's airframe with the engine 15 cm further forward, the dark cooling fan behind the
// spinner, the covers over the MG 131s on the gun deck, the bulges over the bigger main wheels on
// the wing roots, and the barrels of the four MG 151/20s out of the leading edge. RLM 74 and 75 in
// a splinter above, 76 underneath and up the sides with patches of 75; Germany's 1940-42 ID marks
// in the game, the whole cowling yellow and the rudder (owner, 2026-12-07, picked from the paint
// pictures); no national insignia; the game's red spinner. 26.5 u across, 22.4 u long, 5.4 u from
// the cowling's underside to the fin top.
std::vector<Block> fw190a8_model() {
    return late_fw190_build(kFw190A8, LateFwKind::A8);
}

// The Focke-Wulf Fw 190F-8 (design/planes/fw190f8.md) of 1944, from its reference drawing at 1.3 ft
// per u: the A-8's airframe as an attack plane, with no outer cannon, the ETC 501 and its long
// fairing under the belly and two ETC 50 racks under each wing. In the A-8's camouflage with its
// own 1944 Eastern Front marks (owner, 2026-12-07, picked from the paint pictures): the cowling's
// underside yellow, a yellow band round the rear fuselage, yellow under the wingtips and
// Luftflotte 4's yellow V under the port wing, over the leading edge onto its top; no national
// insignia; the game's red spinner. 26.5 u across, 22.4 u long, 5.5 u from the cowling's underside
// to the fin top (5.8 u down to the rack). Its fin is the A-8's 0.44 u, not the drawing's 0.22.
std::vector<Block> fw190f8_model() {
    return late_fw190_build(kFw190F8, LateFwKind::F8);
}

// The Focke-Wulf Fw 190D-9 (design/planes/fw190d9.md) of late 1944, from its reference drawing at
// 1.3 ft per u: the Jumo 213's long nose behind the annular radiator's lip ring, which reads as a
// radial's round cowling from ahead, with six exhaust stubs a side and the supercharger scoop on
// the starboard side; the gun deck rising to the windscreen, the blown hood, the rear body
// lengthened by the tail plug, and the A-series' wing and early fin. RLM 81 and 82 in a splinter
// above, 76 underneath and up the sides with patches of 82; Germany's 1940-42 ID marks in the
// game, the whole cowling from the radiator's lip to the firewall, the scoop and the rudder yellow
// (owner, 2026-12-07, picked from the paint pictures); no national insignia; the game's red
// spinner. 26.5 u across, 26.0 u long (the drawing's length), 5.4 u from the belly to the fin top.
std::vector<Block> fw190d9_model() {
    return late_fw190_build(kFw190D9, LateFwKind::D9);
}

namespace {

// NIVO (Night Invisible Varnish Orfordness), the inter-war RAF night bombers' dark grey-green
// overall finish (design/planes/heyford.md), and a darker shade of it for the radiators and the
// gun rings.
constexpr Rgb8 kNivo{64, 71, 53};
constexpr Rgb8 kNivoDark{48, 54, 40};

// A body taper split a third of the way up its sides: the lower third in `low` (paint, as its
// outline from above is the upper block's), the rest in `high`.
void two_tone(std::vector<Block>& m, float y0, float w0, float b0, float t0, float y1, float w1,
              float b1, float t1, Rgb8 high, Rgb8 low, Part part) {
    const float m0 = b0 + (t0 - b0) / 3.0f;
    const float m1 = b1 + (t1 - b1) / 3.0f;
    m.push_back(taper_y(y0, w0, m0, t0, y1, w1, m1, t1, high, part));
    m.push_back(paint(taper_y(y0, w0, b0, m0, y1, w1, b1, m1, low, part)));
}

} // namespace

// The Handley Page Heyford IA (design/planes/heyford.md), from its reference drawing at 1.3 ft per
// u: a twin-engined biplane whose fuselage hangs from the underside of the upper wing, two Kestrel
// nacelles slung under the upper wing with their radiators below, the thick centre section of the
// lower wing carrying the bombs far below on keel struts, spatted wheels under the engines, one
// interplane strut pair a side, open gun rings in the nose and the back, the "dustbin" turret
// lowered under the fuselage, and a tailplane with twin fins. NIVO dark grey-green overall, with
// the UK's red, white and blue bands round the rear fuselage (owner, 2026-12-04), no national
// markings; the game's red spinners. 57.7 u across, 44.6 u long, 15.9 u from the wheels to the fin
// tops.
std::vector<Block> heyford_model() {
    std::vector<Block> m;
    // The fuselage: the nose tapering to the gunner's ring, the cockpit section, the section under
    // the wing reaching up to it, the middle, and the rear fuselage tapering to the tail.
    m.push_back(
        taper_y(15.6f, 1.55f, -1.9f, 1.75f, 22.3f, 0.9f, -1.6f, 1.4f, kNivo, Part::Fuselage));
    m.push_back(box(-1.6f, 1.6f, 11.35f, 15.6f, -1.9f, 1.95f, kNivo, Part::Fuselage));
    m.push_back(box(-1.6f, 1.6f, 3.5f, 11.35f, -1.9f, 2.65f, kNivo, Part::Fuselage));
    m.push_back(
        taper_y(-4.5f, 1.2f, -1.6f, 1.65f, 3.5f, 1.55f, -1.85f, 1.8f, kNivo, Part::Fuselage));
    m.push_back(taper_y(-17.3f, 1.0f, -1.0f, 1.3f, -4.5f, 1.2f, -1.6f, 1.65f, kNivo, Part::Tail));
    // The open cockpit: windscreen and the pilot's head. The gunners' rings and heads (gunners
    // aren't model parts, as on the B-6A): the nose, the dorsal, and the dustbin lowered.
    m.push_back(box(-0.9f, 0.9f, 16.9f, 17.4f, 1.6f, 2.4f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, 15.7f, 16.6f, 1.6f, 2.7f, kLeather, Part::Cockpit));
    m.push_back(box(-0.85f, 0.85f, 20.1f, 21.8f, 1.3f, 1.8f, kNivoDark, Part::Fuselage));
    m.push_back(box(-0.45f, 0.45f, 20.5f, 21.3f, 1.3f, 2.35f, kLeather, Part::Cockpit));
    m.push_back(box(-0.9f, 0.9f, -2.45f, -0.6f, 1.5f, 1.95f, kNivoDark, Part::Fuselage));
    m.push_back(box(-0.45f, 0.45f, -2.0f, -1.1f, 1.5f, 2.5f, kLeather, Part::Cockpit));
    m.push_back(box(-1.0f, 1.0f, -4.1f, -2.15f, -4.3f, -1.6f, kNivo, Part::Fuselage));
    // The thick centre section of the lower wing, the bomb cells, deep at the front; and the keel
    // struts up to the fuselage, a V seen from ahead.
    m.push_back(
        taper_y(1.65f, 6.2f, -6.1f, -5.1f, 9.35f, 6.2f, -6.1f, -4.45f, kNivo, Part::Fuselage));
    // The tailplane: its middle through the fuselage's end, then its outer panels and rounded tips.
    m.push_back(box(-4.7f, 4.7f, -22.3f, -16.6f, 1.05f, 1.55f, kNivo, Part::Tail));
    // The tail wheel on its strut, only for looks (too small to show at every heading).
    m.push_back(lean(0.0f, -17.4f, -0.95f, 0.0f, -18.5f, -2.0f, 0.15f, 0.15f, kDark, Part::Tail));
    m.push_back(paint(box(-0.3f, 0.3f, -18.95f, -18.05f, -2.7f, -1.9f, kDark, Part::Tail)));
    // The upper wing rises 0.5 u to its tips, the lower 1.0 u.
    const auto upper = [](float x) { return 2.65f + 0.5f * x / 28.85f; };
    const auto lower = [](float x) { return -5.4f + 1.0f * (x - 7.75f) / 21.1f; };
    constexpr float kUpperThick = 0.85f;
    constexpr float kLowerThick = 0.72f;
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_of(side);
        const Part engine = engine_of(side);
        // The upper wing and its rounded tip; the lower wing from the bomb cells out, and its tip.
        m.push_back(span_slab(side, 0.0f, 26.8f, 3.5f, 11.35f, kUpperThick, upper, wing, kNivo));
        m.push_back(plan_block(side,
                               {{{26.8f, 3.5f, upper(26.8f), upper(26.8f) + kUpperThick},
                                 {28.85f, 5.0f, upper(28.85f), upper(28.85f) + kUpperThick},
                                 {28.85f, 9.6f, upper(28.85f), upper(28.85f) + kUpperThick},
                                 {26.8f, 11.35f, upper(26.8f), upper(26.8f) + kUpperThick}}},
                               kNivo, wing));
        m.push_back(span_slab(side, 6.2f, 26.8f, 1.65f, 9.35f, kLowerThick, lower, wing, kNivo));
        m.push_back(plan_block(side,
                               {{{26.8f, 1.65f, lower(26.8f), lower(26.8f) + kLowerThick},
                                 {28.85f, 3.2f, lower(28.85f), lower(28.85f) + kLowerThick},
                                 {28.85f, 7.6f, lower(28.85f), lower(28.85f) + kLowerThick},
                                 {26.8f, 9.35f, lower(26.8f), lower(26.8f) + kLowerThick}}},
                               kNivo, wing));
        // The interplane struts, sloping back with the stagger.
        constexpr float kStrutX = 20.7f;
        for (const auto& [foot, head] : {std::pair{8.75f, 10.55f}, std::pair{4.3f, 6.4f}}) {
            m.push_back(lean(side * kStrutX, foot, lower(kStrutX) + kLowerThick, side * kStrutX,
                             head, upper(kStrutX), 0.15f, 0.2f, kDark, wing));
        }
        // The Kestrel's nacelle under the upper wing, its nose, the red spinner, the tail of the
        // nacelle tapering up and in, and the radiator under it.
        const float at = side * 6.9f;
        m.push_back(box(at - 1.05f, at + 1.05f, 8.0f, 14.0f, -1.3f, 2.65f, kNivo, engine));
        m.push_back(moved(
            taper_y(14.0f, 1.05f, -1.0f, 2.55f, 14.85f, 0.8f, 0.1f, 1.6f, kNivo, engine), at));
        m.push_back(box(at - 0.45f, at + 0.45f, 14.85f, 15.6f, 0.2f, 1.1f, kSpinnerColour, engine));
        m.push_back(
            moved(taper_y(3.15f, 0.7f, 0.1f, 2.65f, 8.0f, 1.05f, -1.3f, 2.65f, kNivo, engine), at));
        m.push_back(box(at - 0.75f, at + 0.75f, 10.6f, 12.75f, -2.15f, -1.3f, kNivoDark, engine));
        // The undercarriage leg, sloping back from the radiator; the spat, rounded at the front;
        // the wheel (all three hang from the engine, so they go with the wing); the keel strut
        // from the fuselage down to the bomb cells.
        m.push_back(hung(
            side, lean(at, 10.1f, -2.15f, at, 9.75f, -5.2f, 0.3f, 0.35f, kDark, Part::Fuselage)));
        m.push_back(hung(
            side, side_profile(at - 0.75f, at + 0.75f,
                               {{{6.75f, -8.35f}, {12.6f, -8.35f}, {12.6f, -7.0f}, {6.75f, -7.0f}}},
                               kNivo, Part::Fuselage)));
        m.push_back(hung(
            side, side_profile(at - 0.75f, at + 0.75f,
                               {{{6.75f, -7.0f}, {12.6f, -7.0f}, {10.6f, -5.15f}, {6.75f, -6.1f}}},
                               kNivo, Part::Fuselage)));
        m.push_back(hung(
            side, box(at - 0.45f, at + 0.45f, 8.5f, 11.8f, -9.55f, -8.35f, kDark, Part::Fuselage)));
        m.push_back(lean(side * 1.4f, 7.6f, -1.85f, side * 0.45f, 7.6f, -4.6f, 0.15f, 0.2f, kDark,
                         Part::Fuselage));
        // The tailplane's outer panel and rounded tip; the fin and the lower fin at its tip.
        m.push_back(plan_block(side,
                               {{{4.7f, -22.3f, 1.05f, 1.55f},
                                 {8.33f, -21.56f, 1.05f, 1.55f},
                                 {8.33f, -17.23f, 1.05f, 1.55f},
                                 {4.7f, -16.84f, 1.05f, 1.55f}}},
                               kNivo, Part::Tail));
        m.push_back(plan_block(side,
                               {{{8.33f, -21.56f, 1.05f, 1.55f},
                                 {9.61f, -19.6f, 1.05f, 1.55f},
                                 {9.61f, -18.3f, 1.05f, 1.55f},
                                 {8.33f, -17.23f, 1.05f, 1.55f}}},
                               kNivo, Part::Tail));
        // 0.6 u thick: the plan's 0.5 drops out of the sprite seen from ahead or behind.
        const float fin_in = side < 0.0f ? -5.15f : 4.55f;
        m.push_back(
            side_profile(fin_in, fin_in + 0.6f,
                         {{{-21.55f, 1.55f}, {-16.94f, 1.55f}, {-18.38f, 6.35f}, {-21.55f, 5.49f}}},
                         kNivo, Part::Tail));
        m.push_back(
            side_profile(fin_in, fin_in + 0.6f,
                         {{{-21.55f, -0.6f}, {-19.3f, -0.98f}, {-18.9f, 1.05f}, {-21.55f, 1.05f}}},
                         kNivo, Part::Tail));
    }
    // The bands round the rear fuselage, from y -7.0 back.
    const auto rear_at = [](float y) {
        return section_at(-4.5f, {1.2f, -1.6f, 1.65f}, -17.3f, {1.0f, -1.0f, 1.3f}, y);
    };
    uk_rings(m, rear_at, -7.0f, 0.04f);
    hang_engines(m);
    return m;
}

// The Bristol Blenheim I (design/planes/blenheim1.md), from its reference drawing at 1.3 ft per u:
// a mid-wing twin with the short glazed nose of the pilot and navigator, two Mercury radials in
// ringed cowlings with their fairings running back over the wing and the gear bays under it, the
// tapered wing with about 5 degrees of dihedral outboard of the engines, the dorsal turret, a
// flat-topped rear fuselage, and a sloped fin with a rounded rudder reaching under the tail. Dark
// Earth and Dark Green above, Night below and a third of the way up the fuselage sides, with the
// UK's red, white and blue bands round the rear fuselage (owner, 2026-12-04), no national markings;
// the game's red hubs. 43.3 u across, 30.6 u long, 8.6 u from the belly to the fin top.
std::vector<Block> blenheim_model() {
    std::vector<Block> m;
    // The glazed nose and its tip.
    m.push_back(
        taper_y(10.5f, 1.6f, -2.1f, 2.1f, 13.6f, 1.45f, -2.0f, 1.4f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(13.6f, 1.45f, -2.0f, 1.4f, 15.29f, 0.35f, -1.1f, -0.6f, kGlass, Part::Cockpit));
    // The fuselage, earth on top; behind the wing, green; the rear fuselage, earth again, its belly
    // rising to the tail. Night on the lower third all along.
    two_tone(m, 3.0f, 1.6f, -2.1f, 2.1f, 10.5f, 1.6f, -2.1f, 2.1f, kDarkEarth, kNight,
             Part::Fuselage);
    two_tone(m, -3.0f, 1.5f, -1.2f, 2.1f, 3.0f, 1.6f, -2.0f, 2.1f, kDarkGreen, kNight,
             Part::Fuselage);
    two_tone(m, -12.6f, 0.55f, 0.1f, 2.1f, -3.0f, 1.5f, -1.2f, 2.1f, kDarkEarth, kNight,
             Part::Tail);
    // The B.I turret, raised: its glass dome (the gunner isn't a model part: Cockpit, as the
    // B-10B's rear glazing) and the gun aft.
    m.push_back(box(-1.0f, 1.0f, -1.3f, 0.9f, 2.0f, 2.75f, kGlass, Part::Cockpit));
    m.push_back(box(-0.7f, 0.7f, -1.1f, 0.7f, 2.0f, 3.0f, kGlass, Part::Cockpit));
    m.push_back(paint(box(-0.15f, 0.15f, -2.8f, -1.3f, 2.6f, 2.9f, kDark, Part::Fuselage)));
    // The fin with its sloped leading edge; the rudder, its rounded top (a hair thinner where it
    // overlaps the piece below, so their sides don't share a plane), and its lobe under the tail.
    m.push_back(profile(0.2f, {{{-12.6f, 2.1f}, {-8.92f, 2.1f}, {-11.77f, 5.7f}, {-12.6f, 6.3f}}},
                        kDarkGreen, Part::Tail));
    m.push_back(profile(0.2f,
                        {{{-15.28f, 1.45f}, {-12.6f, 1.45f}, {-12.6f, 5.0f}, {-15.28f, 3.58f}}},
                        kDarkGreen, Part::Tail));
    m.push_back(profile(0.19f, {{{-15.1f, 3.7f}, {-12.6f, 3.7f}, {-12.6f, 6.48f}, {-14.1f, 5.86f}}},
                        kDarkGreen, Part::Tail));
    m.push_back(profile(0.2f,
                        {{{-15.28f, 1.45f}, {-14.1f, 0.52f}, {-12.6f, 0.1f}, {-12.6f, 1.45f}}},
                        kDarkGreen, Part::Tail));
    // The wing: the centre section through the nacelles, the outer wing with its dihedral, and the
    // tip; Night underneath.
    constexpr std::array<WingStation, 4> kWing{{{1.6f, 1.5f, 10.35f, -1.25f, 0.15f},
                                                {8.0f, 2.62f, 10.1f, -0.83f, 0.33f},
                                                {18.0f, 4.36f, 8.9f, 0.39f, 0.92f},
                                                {21.67f, 6.3f, 7.9f, 0.83f, 1.13f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part engine = engine_of(side);
        // The camouflage: earth inboard on the port wing, green on the starboard, swapping at each
        // panel, with a patch of the other colour across the centre section and the outer wing.
        Rgb8 camo = side < 0.0f ? kDarkEarth : kDarkGreen;
        constexpr std::array<std::array<float, 4>, 3> kPatches{
            {{0.5f, 0.95f, 0.15f, 0.55f}, {0.15f, 0.55f, 0.5f, 0.9f}, {1.0f, 1.0f, 1.0f, 1.0f}}};
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, kNight);
            if (kPatches[i][0] < 1.0f) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other_camo(camo));
            }
            camo = other_camo(camo);
        }
        // The Mercury: its ringed cowling (crossed boxes read round), the dark engine face and the
        // red hub. The fairing over the wing, narrowing to a point at mid-chord, and the gear bay
        // under it back to the trailing edge, Night.
        const float at = side * 6.0f;
        m.push_back(box(at - 1.7f, at + 1.7f, 10.4f, 13.15f, -1.5f, 0.9f, kDarkEarth, engine));
        m.push_back(box(at - 1.2f, at + 1.2f, 10.4f, 13.15f, -2.0f, 1.4f, kDarkEarth, engine));
        m.push_back(box(at - 1.4f, at + 1.4f, 13.15f, 13.3f, -1.7f, 1.1f, kDark, engine));
        m.push_back(box(at - 0.5f, at + 0.5f, 13.3f, 14.2f, -0.8f, 0.2f, kSpinnerColour, engine));
        m.push_back(moved(
            taper_y(8.5f, 1.4f, -0.95f, 1.09f, 10.4f, 1.5f, -0.95f, 1.4f, kDarkGreen, engine), at));
        m.push_back(moved(
            taper_y(6.2f, 0.15f, -0.95f, 0.65f, 8.5f, 1.4f, -0.95f, 1.09f, kDarkGreen, engine),
            at));
        m.push_back(moved(
            taper_y(7.0f, 1.5f, -2.1f, -0.95f, 10.4f, 1.5f, -2.05f, -0.95f, kNight, engine), at));
        m.push_back(moved(
            taper_y(1.6f, 1.0f, -1.25f, -0.95f, 7.0f, 1.5f, -2.1f, -0.95f, kNight, engine), at));
        // The tailplane and its rounded tip, one colour a side.
        const Rgb8 tail = side < 0.0f ? kDarkEarth : kDarkGreen;
        m.push_back(plan_block(side,
                               {{{0.0f, -13.8f, 1.55f, 1.85f},
                                 {5.0f, -12.93f, 1.55f, 1.85f},
                                 {5.0f, -9.95f, 1.55f, 1.85f},
                                 {0.0f, -9.3f, 1.55f, 1.85f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{5.0f, -12.93f, 1.55f, 1.85f},
                                 {6.4f, -11.9f, 1.55f, 1.85f},
                                 {6.4f, -10.9f, 1.55f, 1.85f},
                                 {5.0f, -9.95f, 1.55f, 1.85f}}},
                               tail, Part::Tail));
    }
    // The bands round the rear fuselage (over its Night third too), from y -4.0 back.
    const auto rear_at = [](float y) {
        return section_at(-3.0f, {1.5f, -1.2f, 2.1f}, -12.6f, {0.55f, 0.1f, 2.1f}, y);
    };
    uk_rings(m, rear_at, -4.0f, 0.04f);
    hang_engines(m);
    return m;
}

namespace {

// Germany's colours of 1940-42 on the Bf 110C and Ju 87D (design/planes/bf110c.md, ju87d.md): the
// German line's one set of screen estimates of the RLM paints, the Bf 109E-3's 1940 values (owner,
// 2026-12-05), each shared by the two planes; RLM 70, which the Bf 109E-3 doesn't wear, from the
// Ju 87D's research. RLM 04's yellow for Germany's ID marks. No national insignia: no crosses,
// swastikas, codes or numbers.
constexpr Rgb8 kGelb = kRlm04;            // RLM 04 {232, 172, 32}, the ID marks
constexpr Rgb8 kSchwarzgruen{40, 50, 38}; // RLM 70
constexpr Rgb8 kDunkelgruen = kRlm71;     // RLM 71 {76, 86, 62}
constexpr Rgb8 kGrau02 = kRlm02;          // RLM 02 {118, 128, 104}
constexpr Rgb8 kHellblau = kRlmBlue;      // RLM 65 {146, 172, 196}

// The Bf 110C's ID marks (owner, 2026-12-05, from the paint pictures; design/planes/bf110c.md,
// Colours and ID marks): the upper nose, the MG 17 cowling, and the whole fins and rudders, both
// faces.
constexpr Rgb8 kBf110Nose = kGelb;
constexpr Rgb8 kBf110Fins = kGelb;

// The Ju 87D's (design/planes/ju87d.md, Colours and ID marks): the cowling yellow all round, its
// upper part and its under-pan with the oil-cooler scoop, and the rudder.
constexpr Rgb8 kJu87Cowl = kGelb;
constexpr Rgb8 kJu87Pan = kGelb;
constexpr Rgb8 kJu87Rudder = kGelb;

// A body taper from section a at y0 to b at y1, moved `dx` along x, cut across at heights cut0 (at
// its y0 end) and cut1 (at its y1 end): `low` below the cut, `high` above it. The upper block is
// the structure (seen from above it has the whole block's outline), the lower one paint.
void cut_body(std::vector<Block>& m, float y0, Section a, float y1, Section b, float cut0,
              float cut1, Rgb8 low, Rgb8 high, Part part, float dx = 0.0f) {
    m.push_back(moved(taper_y(y0, a.half, cut0, a.top, y1, b.half, cut1, b.top, high, part), dx));
    m.push_back(paint(
        moved(taper_y(y0, a.half, a.bottom, cut0, y1, b.half, b.bottom, cut1, low, part), dx)));
}

// The height a share of the way up a section.
float height_in(Section s, float share) {
    return s.bottom + (s.top - s.bottom) * share;
}

// One wing of a German plane: its panels from the root out in a splinter of two colours, swapping
// at each panel, with a patch of the other colour across each of the first `patched` panels (up to
// three), and RLM 65 underneath (`under`). The starboard wing starts with `first`, the port with
// `second`.
template <std::size_t N>
void rlm_wing(std::vector<Block>& m, float side, const std::array<WingStation, N>& wing, Rgb8 first,
              Rgb8 second, Rgb8 under, std::size_t patched) {
    constexpr std::array<std::array<float, 4>, 3> kPatches{
        {{0.45f, 0.9f, 0.15f, 0.6f}, {0.1f, 0.5f, 0.45f, 0.85f}, {0.5f, 0.95f, 0.2f, 0.6f}}};
    Rgb8 camo = side < 0.0f ? second : first;
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const Rgb8 other = camo == first ? second : first;
        wing_panel(m, side, wing[i], wing[i + 1], camo, under);
        if (i < std::min(patched, kPatches.size())) {
            wing_patch(m, side, wing[i], wing[i + 1], kPatches[i], other);
        }
        camo = other;
    }
}

// The x span from `in` to `out` on one side (-1 the left), lowest first.
std::array<float, 2> across(float side, float in, float out) {
    return {std::min(side * in, side * out), std::max(side * in, side * out)};
}

} // namespace

// The Messerschmitt Bf 110C (design/planes/bf110c.md) as flown in 1940, from its reference drawing
// at 1.3 ft per u: a long slim fuselage with the blunt nose of the MG 17 bay, the long glasshouse
// canopy of the pilot and the radio operator with his MG 15 out of its back, a low wing with its
// centre section flat on top and about 4 degrees of dihedral outboard of the two DB 601s, their
// nacelles running back over the wing and their gear bays under it (the gear up), a radiator under
// each outer wing, and the tailplane with the twin fins and rudders at its tips. RLM 71 and 02 in a
// splinter above, 65 underneath and high up the sides; the yellow ID marks on the upper nose and
// the whole fins and rudders (owner, 2026-12-05), no national insignia; the game's red
// spinners. 41.0 u across, 30.6 u long, 5.65 u from the gear bays to the fin tops.
std::vector<Block> bf110_model() {
    std::vector<Block> m;
    // The nose: the MG 17 bay and its blunt tip, cut along the lower panel line, the cowling above
    // it the yellow ID mark and RLM 65 below.
    constexpr float kPanelLine = -0.11f;
    constexpr Section kNoseTip{0.2f, -0.7f, -0.05f};
    constexpr Section kNoseBack{0.92f, -1.49f, 0.84f};
    constexpr Section kBay{1.18f, -1.65f, 1.26f};
    cut_body(m, 13.4f, kNoseBack, 15.29f, kNoseTip, kPanelLine, kPanelLine, kHellblau, kBf110Nose,
             Part::Fuselage);
    cut_body(m, 10.6f, kBay, 13.4f, kNoseBack, kPanelLine, kPanelLine, kHellblau, kBf110Nose,
             Part::Fuselage);
    // The fuselage, RLM 65 high up its sides under a spine of 71 (the high demarcation, three
    // quarters of the way up), and the decking behind the canopy in 02; the rear fuselage tapering
    // to the tail the same way, and the tail cone under the tailplane.
    constexpr Section kBody{1.19f, -1.65f, 1.26f};
    constexpr Section kRearFront{1.03f, -1.44f, 1.52f};
    constexpr Section kRearBack{0.44f, -0.88f, 0.9f};
    constexpr float kSpine = 0.75f;
    cut_body(m, -2.0f, kBody, 10.6f, kBody, height_in(kBody, kSpine), height_in(kBody, kSpine),
             kHellblau, kDunkelgruen, Part::Fuselage);
    m.push_back(box(-1.03f, 1.03f, -2.0f, 2.1f, 1.26f, 1.61f, kGrau02, Part::Fuselage));
    cut_body(m, -11.69f, kRearBack, -2.0f, kRearFront, height_in(kRearBack, kSpine),
             height_in(kRearFront, kSpine), kHellblau, kDunkelgruen, Part::Tail);
    m.push_back(
        taper_y(-15.0f, 0.15f, -0.1f, 0.45f, -11.69f, 0.42f, -0.8f, 0.45f, kHellblau, Part::Tail));
    // The long canopy: the sloped windscreen, the pilot's and the radio operator's sections, and
    // the gunner's sloping down to the decking; his MG 15 out of its back (the gunner isn't a model
    // part).
    m.push_back(bevel(9.75f, 0.99f, 0.68f, 1.26f, 2.07f, 10.6f, 0.86f, 0.6f, 1.26f, 1.3f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(4.89f, 0.99f, 0.68f, 1.26f, 2.18f, 9.75f, 0.99f, 0.68f, 1.26f, 2.07f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(3.05f, 0.99f, 0.68f, 1.26f, 2.04f, 4.89f, 0.99f, 0.68f, 1.26f, 2.18f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(2.1f, 0.86f, 0.6f, 1.26f, 1.65f, 3.05f, 0.99f, 0.68f, 1.26f, 2.04f, kGlass,
                      Part::Cockpit));
    m.push_back(paint(box(0.55f, 0.75f, 1.1f, 2.1f, 1.75f, 1.95f, kDark, Part::Fuselage)));
    // The wing: the centre section through the nacelles, the outer wing with its dihedral, and the
    // square tip.
    constexpr std::array<WingStation, 4> kWing{{{1.19f, -0.06f, 8.57f, -1.63f, -0.11f},
                                                {7.1f, 0.98f, 7.92f, -1.17f, -0.08f},
                                                {18.0f, 2.88f, 6.72f, -0.1f, 0.42f},
                                                {20.5f, 3.6f, 6.31f, 0.11f, 0.53f}}};
    constexpr Section kCowlBack{1.25f, -2.62f, 0.71f};
    constexpr Section kCowlMid{1.07f, -1.93f, 0.4f};
    constexpr Section kCowlFront{0.75f, -1.54f, -0.07f};
    constexpr float kNacelleSides = 0.7f; // RLM 65 this far up the nacelles
    for (const float side : {-1.0f, 1.0f}) {
        const Part engine = engine_of(side);
        const Rgb8 camo = side < 0.0f ? kGrau02 : kDunkelgruen;
        rlm_wing(m, side, kWing, kDunkelgruen, kGrau02, kHellblau, 2);
        // The radiator under the outer wing, in 65 (the wing's, and paint inside its outline).
        m.push_back(paint(
            side_box(side, 7.2f, 8.8f, 3.6f, 5.6f, -1.45f, -1.05f, kHellblau, wing_of(side))));
        // The DB 601: the red spinner; the cowling in two tapers to follow its curve, 71 or 02
        // over 65 sides; the fairing over the wing, ending ahead of the trailing edge; the gear bay
        // under the wing; and the exhaust stubs either side of the cowling as a strip.
        const float at = side * 5.82f;
        m.push_back(moved(taper_y(11.62f, 0.75f, -1.54f, -0.08f, 12.68f, 0.12f, -0.93f, -0.69f,
                                  kSpinnerColour, engine),
                          at));
        cut_body(m, 7.65f, kCowlBack, 10.86f, kCowlMid, height_in(kCowlBack, kNacelleSides),
                 height_in(kCowlMid, kNacelleSides), kHellblau, camo, engine, at);
        cut_body(m, 10.86f, kCowlMid, 11.62f, kCowlFront, height_in(kCowlMid, kNacelleSides),
                 height_in(kCowlFront, kNacelleSides), kHellblau, camo, engine, at);
        m.push_back(moved(
            taper_y(1.95f, 1.18f, -0.1f, -0.05f, 7.65f, 1.18f, -0.1f, 0.69f, camo, engine), at));
        m.push_back(moved(
            taper_y(1.5f, 1.18f, -1.75f, -1.17f, 7.65f, 1.18f, -2.69f, -1.17f, kHellblau, engine),
            at));
        for (const float face : {-1.0f, 1.0f}) {
            m.push_back(moved(
                paint(side_box(face, 1.2f, 1.43f, 8.0f, 10.6f, -1.26f, -0.76f, kDark, engine)),
                at));
        }
        // The tailplane, one colour a side, its trailing edges meeting in a point in the middle
        // and its outer corners rounded off.
        m.push_back(plan_block(side,
                               {{{0.0f, -15.27f, 0.45f, 0.8f},
                                 {4.73f, -14.83f, 0.45f, 0.8f},
                                 {4.73f, -11.62f, 0.45f, 0.8f},
                                 {0.0f, -11.38f, 0.45f, 0.8f}}},
                               camo, Part::Tail));
        m.push_back(plan_block(side,
                               {{{4.73f, -14.83f, 0.45f, 0.8f},
                                 {5.53f, -14.0f, 0.45f, 0.8f},
                                 {5.53f, -11.66f, 0.45f, 0.8f},
                                 {4.73f, -11.62f, 0.45f, 0.8f}}},
                               camo, Part::Tail));
        // The fin at the tailplane's tip, its leading edge curving back to the rounded top, and the
        // rudder behind it, both the yellow ID mark. Both 0.68 u thick about the traced 5.70 (the
        // real 0.32 drops out of the sprite seen from ahead or behind, as the Heyford's did).
        const auto [fin_in, fin_out] = across(side, 5.36f, 6.04f);
        m.push_back(side_profile(
            fin_in, fin_out,
            {{{-13.85f, -0.85f}, {-11.69f, -0.85f}, {-11.69f, 0.95f}, {-13.85f, 0.95f}}},
            kBf110Fins, Part::Tail));
        m.push_back(
            side_profile(fin_in, fin_out,
                         {{{-13.85f, 0.95f}, {-11.72f, 0.95f}, {-12.75f, 2.75f}, {-13.85f, 2.96f}}},
                         kBf110Fins, Part::Tail));
        m.push_back(side_profile(
            fin_in, fin_out,
            {{{-14.65f, -0.62f}, {-13.85f, -0.85f}, {-13.85f, 0.95f}, {-14.88f, 0.95f}}},
            kBf110Fins, Part::Tail));
        m.push_back(
            side_profile(fin_in, fin_out,
                         {{{-14.88f, 0.95f}, {-13.85f, 0.95f}, {-13.85f, 2.96f}, {-14.42f, 2.41f}}},
                         kBf110Fins, Part::Tail));
    }
    hang_engines(m);
    return m;
}

// The Junkers Ju 87D-1 (design/planes/ju87d.md) as flown in 1942, from its reference drawing at
// 1.3 ft per u: the Jumo 211's deep cowling behind a pointed spinner with the oil-cooler scoop
// under it, the D's lower, cleaner canopy ending in the gunner's MG 81Z, the inverted gull wing
// (the centre section drooping to the crank at the fixed spatted gear, the outer wing rising 8.5
// degrees) with a coolant radiator under each centre section and the dive brakes under the outer
// leading edges, and the tall square fin and rudder. RLM 70 and 71 in a splinter above, 65
// underneath; the yellow ID marks on the cowling, all round, and the rudder (owner, 2026-12-05), no
// national insignia; the game's red spinner. 34.8 u across, 28.1 u long, 10.8 u from the wheels to
// the fin top.
std::vector<Block> ju87_model() {
    std::vector<Block> m;
    // The spinner; the nose cowl and the cowling back to the firewall, each cut a third of the way
    // up into its upper part and its under-pan, the yellow ID mark all round; the oil-cooler scoop
    // under them, reaching back to the firewall; the exhaust stacks.
    m.push_back(taper_y(12.45f, 0.68f, -0.25f, 1.07f, 14.08f, 0.1f, 0.31f, 0.51f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kSpinnerBack{1.13f, -0.48f, 1.33f};
    constexpr Section kCowlMid{1.2f, -0.95f, 1.72f};
    constexpr Section kFirewall{1.27f, -1.0f, 2.45f};
    constexpr float kPan = 0.3f;
    cut_body(m, 6.9f, kFirewall, 10.4f, kCowlMid, height_in(kFirewall, kPan),
             height_in(kCowlMid, kPan), kJu87Pan, kJu87Cowl, Part::Engine);
    cut_body(m, 10.4f, kCowlMid, 12.45f, kSpinnerBack, height_in(kCowlMid, kPan),
             height_in(kSpinnerBack, kPan), kJu87Pan, kJu87Cowl, Part::Engine);
    m.push_back(side_profile(-0.6f, 0.6f,
                             {{{6.9f, -1.57f}, {10.0f, -1.75f}, {11.0f, -0.95f}, {6.9f, -0.95f}}},
                             kJu87Pan, Part::Engine));
    // The fuselage, its belly rising behind the wing, in a splinter of 70 and 71 with 65 under it,
    // and the decking ahead of the windscreen.
    const Block aft = taper_y(-1.8f, 1.3f, -1.04f, 1.85f, 0.04f, 1.3f, -1.39f, 1.85f, kDunkelgruen,
                              Part::Fuselage);
    const Block middle = taper_y(0.04f, 1.3f, -1.39f, 1.85f, 3.35f, 1.3f, -1.55f, 1.85f,
                                 kSchwarzgruen, Part::Fuselage);
    const Block fore = box(-1.3f, 1.3f, 3.35f, 6.9f, -1.57f, 1.85f, kDunkelgruen, Part::Fuselage);
    // The rear body, and the tail cone with its belly rising to the rudder. The cone's 65 stops at
    // y -11: on its narrow end a plate would show past its edges from above.
    constexpr Section kConeFront{0.55f, -0.21f, 1.97f};
    constexpr Section kConeEnd{0.2f, 0.1f, 1.9f};
    const Block rear = taper_y(-8.2f, kConeFront.half, kConeFront.bottom, kConeFront.top, -1.8f,
                               1.26f, -1.04f, 1.82f, kSchwarzgruen, Part::Tail);
    const Block cone =
        taper_y(-12.6f, kConeEnd.half, kConeEnd.bottom, kConeEnd.top, -8.2f, kConeFront.half,
                kConeFront.bottom, kConeFront.top, kDunkelgruen, Part::Tail);
    for (const Block& b : {aft, middle, fore, rear}) {
        m.push_back(b);
        belly(m, b, kHellblau);
    }
    m.push_back(cone);
    const Section at = section_at(-12.6f, kConeEnd, -8.2f, kConeFront, -11.0f);
    belly(m,
          taper_y(-11.0f, at.half, at.bottom, at.top, -8.2f, kConeFront.half, kConeFront.bottom,
                  kConeFront.top, kDunkelgruen, Part::Tail),
          kHellblau);
    m.push_back(taper_y(5.1f, 1.0f, 1.85f, 2.55f, 6.9f, 1.27f, 1.85f, 2.45f, kSchwarzgruen,
                        Part::Fuselage));
    // The canopy: the windscreen, the pilot's hood, and the gunner's hood curving down to the
    // decking, with the pilot and the gunner inside (the gunner isn't a model part: Cockpit, as on
    // the Blenheim I); the MG 81Z in its lens mount at the back.
    m.push_back(bevel(4.25f, 1.0f, 0.65f, 1.85f, 3.27f, 5.1f, 1.0f, 0.65f, 1.85f, 2.55f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.2f, 1.0f, 0.65f, 1.85f, 3.27f, 4.25f, 1.0f, 0.65f, 1.85f, 3.27f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.6f, 1.0f, 0.65f, 1.85f, 3.05f, 1.2f, 1.0f, 0.65f, 1.85f, 3.27f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-1.8f, 0.6f, 0.4f, 1.82f, 1.9f, -0.6f, 1.0f, 0.65f, 1.85f, 3.05f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 2.6f, 3.5f, 2.0f, 3.0f, kLeather, Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, -0.6f, 0.3f, 2.0f, 2.9f, kLeather, Part::Cockpit));
    m.push_back(paint(profile(0.15f, {{{-2.9f, 2.6f}, {-1.3f, 2.3f}, {-1.3f, 2.6f}, {-2.9f, 2.9f}}},
                              kDark, Part::Fuselage)));
    // The fin, its leading edge sloping back to the square top, and the rudder behind the hinge,
    // the yellow ID mark (a hair thinner than the fin, so their sides don't share a plane); the
    // tailwheel, only for looks.
    m.push_back(profile(0.15f,
                        {{{-12.3f, 1.9f}, {-8.93f, 1.95f}, {-10.6f, 5.43f}, {-12.3f, 5.43f}}},
                        kDunkelgruen, Part::Tail));
    m.push_back(profile(0.12f, {{{-14.0f, 0.6f}, {-12.3f, 0.1f}, {-12.3f, 5.43f}, {-13.7f, 5.15f}}},
                        kJu87Rudder, Part::Tail));
    m.push_back(paint(box(-0.15f, 0.15f, -12.0f, -11.5f, -1.24f, -0.06f, kDark, Part::Tail)));
    // The inverted gull wing: the centre section drooping to the crank, three outer panels rising
    // to the tip, and the rounded tip.
    constexpr std::array<WingStation, 6> kWing{{{1.3f, -1.45f, 7.02f, -0.75f, 0.35f},
                                                {4.0f, -0.67f, 6.95f, -1.15f, -0.2f},
                                                {8.3f, 0.44f, 6.67f, -0.52f, 0.46f},
                                                {12.4f, 1.66f, 6.38f, 0.27f, 0.93f},
                                                {16.55f, 3.34f, 6.07f, 1.01f, 1.41f},
                                                {17.42f, 4.4f, 5.85f, 1.12f, 1.33f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Rgb8 camo = side < 0.0f ? kSchwarzgruen : kDunkelgruen;
        rlm_wing(m, side, kWing, kDunkelgruen, kSchwarzgruen, kHellblau, 3);
        // The dive brakes under the outer wing's leading edge, fixed (paint, inside the wing's
        // outline seen from above, in its underside's 65).
        m.push_back(paint(plan_block(side,
                                     {{{4.6f, 5.7f, -1.47f, -1.22f},
                                       {9.6f, 5.7f, -0.67f, -0.42f},
                                       {9.6f, 6.3f, -0.67f, -0.42f},
                                       {4.6f, 6.3f, -1.47f, -1.22f}}},
                                     kHellblau, wing_of(side))));
        m.push_back(
            paint(side_box(side, 1.27f, 1.37f, 10.3f, 11.8f, -0.35f, 0.15f, kDark, Part::Engine)));
        // The coolant radiator under the centre section, in 65: the fuselage's (an Engine block
        // there would make hits under the wing count as the engine's, core/hitbox.cpp), and paint.
        const auto [rad_in, rad_out] = across(side, 1.35f, 3.25f);
        m.push_back(paint(side_profile(
            rad_in, rad_out, {{{4.6f, -2.0f}, {6.6f, -2.0f}, {6.8f, -0.9f}, {4.4f, -0.9f}}},
            kHellblau, Part::Fuselage)));
        // The fixed gear: the leg in its fairing, the spat and the wheel.
        const auto [leg_in, leg_out] = across(side, 3.55f, 4.05f);
        m.push_back(side_profile(leg_in, leg_out,
                                 {{{5.11f, -3.3f}, {6.92f, -3.3f}, {6.77f, -1.1f}, {4.8f, -1.1f}}},
                                 camo, Part::Fuselage));
        const auto [spat_in, spat_out] = across(side, 3.38f, 4.2f);
        m.push_back(side_profile(spat_in, spat_out,
                                 {{{4.6f, -4.05f}, {8.1f, -4.37f}, {7.7f, -3.25f}, {3.98f, -3.6f}}},
                                 camo, Part::Fuselage));
        const auto [wheel_in, wheel_out] = across(side, 3.65f, 3.95f);
        m.push_back(
            side_profile(wheel_in, wheel_out,
                         {{{6.3f, -5.38f}, {7.45f, -5.38f}, {7.81f, -4.3f}, {5.95f, -4.3f}}}, kDark,
                         Part::Fuselage));
        // The tailplane, one colour a side, its tip rounded off at the front.
        m.push_back(plan_block(side,
                               {{{0.0f, -12.36f, 1.64f, 1.88f},
                                 {6.07f, -12.36f, 1.64f, 1.88f},
                                 {6.23f, -10.3f, 1.64f, 1.88f},
                                 {0.0f, -9.8f, 1.64f, 1.88f}}},
                               camo, Part::Tail));
    }
    return m;
}

namespace {

// The US's colours of 1940-42 (design/planes/p40b.md, p40e.md, f4f4.md, p38f.md): screen
// approximations of the Army's Specification 24114, olive drab above and neutral grey underneath,
// one of each for every Army plane (owner, 2026-12-05); and of the Navy's Blue Gray over Light Gray
// from October 1941. No national insignia.
constexpr Rgb8 kOliveDrab41{81, 76, 64};      // FS 34087's match
constexpr Rgb8 kNeutralGrey43{112, 120, 127}; // FS 36173
constexpr Rgb8 kNavyBlueGray{99, 125, 139};   // FS 35189 (f4f4.md)
constexpr Rgb8 kNavyLightGray{176, 174, 170}; // FS 36440, the pink taken out (f4f4.md)
// The US's ID marks (owner, 2026-12-04, #246): white bands round the nose and across the fin and
// tailplane, its 1943 marks used early, in the UK bands' white, so the game has one white. The fin
// and tailplane bands are 1.2 u wide on every US plane, as the UK's rings (owner, 2026-12-05).
constexpr Rgb8 kIdWhite = kUkWhite;
// A band is a hair proud of what it's painted on, as the UK's rings, and reaches far enough under
// to cover a belly's coat.
constexpr float kBandProud = 0.04f;
constexpr float kBandBelow = 0.08f;

// A body taper between two sections.
Block section_taper(float y0, Section s0, float y1, Section s1, Rgb8 colour, Part part) {
    return taper_y(y0, s0.half, s0.bottom, s0.top, y1, s1.half, s1.bottom, s1.top, colour, part);
}

// A wing or tailplane panel from station a to b on `side` (-1 the left) in `top`, with its
// underside a plate under it in `under`, stopping short of its edges and ends (wing_panel, for any
// part). The panel's outline is the damage wireframe's; the plate is paint.
void plated_panel(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                  Rgb8 top, Rgb8 under, Part part) {
    m.push_back(plan_block(side,
                           {{{a.x, a.back, a.bottom, a.top},
                             {b.x, b.back, b.bottom, b.top},
                             {b.x, b.front, b.bottom, b.top},
                             {a.x, a.front, a.bottom, a.top}}},
                           top, part));
    if (b.x - a.x <= 2.0f * kUnderInset + 0.05f) {
        return; // too narrow for a plate inside it
    }
    const float in = kUnderInset / (b.x - a.x);
    const WingStation i = station_between(a, b, in);
    const WingStation o = station_between(a, b, 1.0f - in);
    const auto plate = [](const WingStation& s, bool front) {
        return PlanPoint{s.x, front ? s.front - kUnderInset : s.back + kUnderInset,
                         s.bottom - kCoat, s.bottom};
    };
    m.push_back(paint(plan_block(
        side, {{plate(i, false), plate(o, false), plate(o, true), plate(i, true)}}, under, part)));
}

// A white band round a body from y0 back to y1, over its sections there: paint.
Block band_round(float y0, Section s0, float y1, Section s1, Part part) {
    const auto out = [](Section s) {
        return Section{s.half + kBandProud, s.bottom - kBandBelow, s.top + kBandProud};
    };
    return paint(section_taper(y0, out(s0), y1, out(s1), kIdWhite, part));
}

// A white band chordwise across a tailplane panel (stations a to b on `side`), from x0 to x1 out,
// over its top and round its underside, below any coat there: paint.
void band_across(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                 float x0, float x1) {
    const WingStation i = station_between(a, b, (x0 - a.x) / (b.x - a.x));
    const WingStation o = station_between(a, b, (x1 - a.x) / (b.x - a.x));
    for (const bool top : {true, false}) {
        const auto at = [top](const WingStation& s, bool front) {
            const float z = top ? s.top : s.bottom - kBandBelow;
            return PlanPoint{s.x, front ? s.front : s.back, z, z + kCoat};
        };
        m.push_back(paint(plan_block(side, {{at(i, false), at(o, false), at(o, true), at(i, true)}},
                                     kIdWhite, Part::Tail)));
    }
}

// A body taper `at` out along x in two colours: `high` above the cut and `low` under it (paint, as
// the outline from above is the upper block's). `cut0` and `cut1` are the cut's heights at the two
// ends, kept within the section there.
void two_colour(std::vector<Block>& m, float at, float y0, Section s0, float cut0, float y1,
                Section s1, float cut1, Rgb8 high, Rgb8 low, Part part) {
    const float c0 = std::clamp(cut0, s0.bottom, s0.top);
    const float c1 = std::clamp(cut1, s1.bottom, s1.top);
    m.push_back(
        moved(section_taper(y0, {s0.half, c0, s0.top}, y1, {s1.half, c1, s1.top}, high, part), at));
    if (c0 > s0.bottom || c1 > s1.bottom) {
        m.push_back(moved(paint(section_taper(y0, {s0.half, s0.bottom, c0}, y1,
                                              {s1.half, s1.bottom, c1}, low, part)),
                          at));
    }
}

} // namespace

// The Curtiss P-40B (design/planes/p40b.md) of 1941, from its reference drawing at 1.3 ft per u:
// the Allison's long, slim nose behind a small spinner, the shallow chin radiator under it, the
// sliding hood and the razorback behind it, a tapered wing with rounded tips and its gear up, and
// a rounded fin with the rudder's foot under the tail. Olive drab above and neutral grey
// underneath, with the US's white ID bands round the nose and across the fin and the tailplane
// (owner, 2026-12-04), no national insignia; the game's red spinner. 28.6 u across, 24.4 u long,
// 6.2 u from the belly to the fin top.
std::vector<Block> p40b_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kOliveDrab41;
    constexpr Rgb8 kUnder = kNeutralGrey43;
    // The spinner, the nose tapering to it, the cowling back to the firewall, the chin radiator
    // under them, and the decking ahead of the windscreen.
    m.push_back(taper_y(10.85f, 0.72f, -0.72f, 0.72f, 12.2f, 0.22f, -0.22f, 0.22f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kNoseBack{1.2f, -0.9f, 1.25f};
    constexpr Section kNoseFront{0.85f, -0.72f, 0.83f};
    const Block nose = section_taper(8.6f, kNoseBack, 10.85f, kNoseFront, kTop, Part::Engine);
    const Block cowl =
        section_taper(4.3f, {1.27f, -0.9f, 1.2f}, 8.6f, kNoseBack, kTop, Part::Engine);
    const Block chin =
        taper_y(4.3f, 0.95f, -2.3f, -0.9f, 9.2f, 0.95f, -1.8f, -0.9f, kTop, Part::Engine);
    // The fuselage over the wing with its belly fairing, the rear body and the tail cone.
    const Block centre = box(-1.25f, 1.25f, 2.0f, 4.3f, -2.5f, 0.72f, kTop, Part::Fuselage);
    const Block fairing =
        taper_y(-2.6f, 1.1f, -2.1f, 0.72f, 2.0f, 1.25f, -2.5f, 0.72f, kTop, Part::Fuselage);
    const Block rear =
        taper_y(-8.1f, 0.3f, -1.32f, 1.29f, -2.6f, 1.0f, -1.87f, 1.79f, kTop, Part::Tail);
    const Block cone =
        taper_y(-12.0f, 0.1f, -0.47f, 0.6f, -8.1f, 0.3f, -1.32f, 1.29f, kTop, Part::Tail);
    for (const Block& b : {nose, cowl, chin, centre, fairing, rear, cone}) {
        m.push_back(b);
        belly(m, b, kUnder);
    }
    // The chin's front, raked up to the nose (in olive drab: it faces you from ahead).
    m.push_back(profile(0.95f, {{{9.2f, -1.8f}, {9.83f, -1.39f}, {9.92f, -0.9f}, {9.2f, -0.9f}}},
                        kTop, Part::Engine));
    m.push_back(box(-1.1f, 1.1f, 3.6f, 4.3f, 0.72f, 1.17f, kTop, Part::Fuselage));
    // The razorback behind the hood; the windscreen, the sliding hood and the pilot's head.
    m.push_back(
        taper_y(-2.6f, 0.6f, 0.72f, 1.79f, -0.14f, 0.6f, 0.72f, 2.0f, kTop, Part::Fuselage));
    m.push_back(
        taper_y(2.1f, 0.9f, 0.72f, 2.05f, 3.68f, 0.55f, 0.72f, 1.16f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(-0.14f, 0.62f, 0.72f, 2.01f, 0.6f, 0.9f, 0.72f, 2.03f, kGlass, Part::Cockpit));
    m.push_back(box(-0.9f, 0.9f, 0.6f, 2.1f, 0.72f, 2.06f, kGlass, Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 0.6f, 1.6f, 0.72f, 1.9f, kLeather, Part::Cockpit));
    // The fin in three steps to its rounded top (the top over the middle step, so on its own it's
    // big enough to show at every heading), and the rudder's foot under the tail cone.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-12.2f, 0.6f}, {-8.13f, 1.29f}, {-9.07f, 2.53f}, {-11.84f, 2.53f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.84f, 2.53f}, {-9.07f, 2.53f}, {-9.62f, 3.2f}, {-11.29f, 3.2f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.84f, 2.53f}, {-9.07f, 2.53f}, {-10.2f, 3.66f}, {-10.8f, 3.6f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.9f, -0.5f}, {-10.9f, -1.0f}, {-10.9f, 0.75f}, {-12.2f, 0.7f}}}}) {
        m.push_back(profile(0.2f, yz, kTop, Part::Tail));
    }
    // The wing: the inner panel to the joint, the outer panel and the rounded tip in two, rising
    // about 4.6 degrees, olive drab above and grey underneath.
    constexpr std::array<WingStation, 5> kWing{{{1.25f, -1.75f, 5.1f, -2.12f, -1.09f},
                                                {7.0f, -0.18f, 4.93f, -1.37f, -0.72f},
                                                {12.5f, 1.35f, 4.79f, -0.62f, -0.22f},
                                                {13.56f, 1.95f, 4.7f, -0.32f, -0.12f},
                                                {14.32f, 3.3f, 3.9f, -0.16f, -0.02f}}};
    // The tailplane and its rounded tip (from inside the tailplane, so the tip on its own is big
    // enough to show at every heading).
    constexpr WingStation kTailRoot{0.15f, -12.14f, -7.82f, 0.42f, 0.8f};
    constexpr WingStation kTailJoint{3.95f, -11.2f, -9.2f, 0.42f, 0.8f};
    constexpr WingStation kTailTipRoot{3.5f, -11.31f, -9.04f, 0.47f, 0.75f};
    constexpr WingStation kTailTip{4.55f, -10.5f, -10.0f, 0.47f, 0.75f};
    for (const float side : {-1.0f, 1.0f}) {
        // The exhaust stacks, and the fillet at the wing root's trailing edge.
        m.push_back(
            paint(side_box(side, 1.18f, 1.33f, 7.1f, 9.5f, 0.15f, 0.55f, kDark, Part::Engine)));
        m.push_back(plan_block(side,
                               {{{0.85f, -3.25f, -2.02f, -1.92f},
                                 {1.96f, -1.56f, -2.1f, -1.25f},
                                 {1.96f, -0.9f, -2.1f, -1.15f},
                                 {0.85f, -0.9f, -2.1f, -1.15f}}},
                               kTop, Part::Fuselage));
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailJoint, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTailTipRoot, kTailTip, kTop, kUnder, Part::Tail);
        // The white band across each tailplane half, 1.2 u wide, about its middle.
        band_across(m, side, kTailRoot, kTailJoint, 2.17f, 3.37f);
    }
    // The white nose band, 24 in from the cowling's front back, round the nose and the chin's
    // front; and the 1.2 u band across the fin and rudder, about the fin's middle, in two pieces
    // to follow its outline either side of the step at z 2.53.
    m.push_back(band_round(9.3f, section_at(8.6f, kNoseBack, 10.85f, kNoseFront, 9.3f), 10.87f,
                           kNoseFront, Part::Engine));
    m.push_back(paint(profile(0.95f + kBandProud,
                              {{{9.3f, -1.78f}, {9.86f, -1.42f}, {9.95f, -0.86f}, {9.3f, -0.86f}}},
                              kIdWhite, Part::Engine)));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-11.94f, 1.985f}, {-8.66f, 1.985f}, {-9.07f, 2.53f}, {-11.84f, 2.53f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.84f, 2.53f}, {-9.07f, 2.53f}, {-9.61f, 3.185f}, {-11.3f, 3.185f}}}}) {
        m.push_back(paint(profile(0.2f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
    return m;
}

// The Curtiss P-40E Warhawk (design/planes/p40e.md) of 1941, from its reference drawing at 1.3 ft
// per u: the Allison F's shorter, deeper nose, the big radiator scoop right under the spinner, a
// clean cowling with only the carburettor scoop on top, the wing of the six .50s, the sliding hood
// with the rear-view windows behind it, and the rounded fin with the rudder's foot under the tail.
// Olive drab above and neutral grey underneath, low on the chin and the fuselage, with the US's
// white ID bands round the nose and across the fin and tailplane (owner, 2026-12-04), no national
// insignia; the game's red spinner. 28.7 u across, 24.4 u long, 6.6 u from the chin to the fin top.
std::vector<Block> p40e_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kOliveDrab41;
    constexpr Rgb8 kUnder = kNeutralGrey43;
    // The spinner, the cowling back to the firewall, and the carburettor scoop on top.
    m.push_back(taper_y(10.29f, 1.0f, -1.03f, 1.0f, 12.2f, 0.25f, -0.25f, 0.25f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlBack{1.06f, -1.0f, 1.33f};
    constexpr Section kCowlFront{1.01f, -1.0f, 1.23f};
    m.push_back(section_taper(4.5f, kCowlBack, 10.29f, kCowlFront, kTop, Part::Engine));
    m.push_back(profile(0.38f, {{{6.07f, 1.25f}, {10.04f, 1.18f}, {10.04f, 1.28f}, {7.06f, 1.42f}}},
                        kTop, Part::Engine));
    // The chin's radiator scoop, deepest under the exhausts and rising to its intake, grey below
    // z -1.85; the dark intake.
    constexpr float kChinCut = -1.85f;
    constexpr Section kChinBack{1.0f, -2.32f, -1.0f};
    constexpr Section kChinDeep{1.0f, -2.71f, -1.0f};
    constexpr Section kChinRise{0.97f, -2.5f, -1.0f};
    constexpr Section kChinFront{0.95f, -1.96f, -1.0f};
    two_colour(m, 0.0f, 4.5f, kChinBack, kChinCut, 7.6f, kChinDeep, kChinCut, kTop, kUnder,
               Part::Engine);
    two_colour(m, 0.0f, 7.6f, kChinDeep, kChinCut, 9.2f, kChinRise, kChinCut, kTop, kUnder,
               Part::Engine);
    two_colour(m, 0.0f, 9.2f, kChinRise, kChinCut, 9.96f, kChinFront, kChinCut, kTop, kUnder,
               Part::Engine);
    m.push_back(paint(box(-0.8f, 0.8f, 9.97f, 10.01f, -1.85f, -1.1f, kDark, Part::Engine)));
    // The fuselage, grey below z -1.9; the rear body and the tail cone, with grey bellies.
    two_colour(m, 0.0f, -1.5f, {1.08f, -2.06f, 1.33f}, -1.9f, 4.5f, {1.23f, -2.31f, 1.33f}, -1.9f,
               kTop, kUnder, Part::Fuselage);
    const Block rear =
        taper_y(-7.83f, 0.53f, -1.12f, 1.48f, -1.5f, 1.08f, -2.06f, 2.11f, kTop, Part::Tail);
    m.push_back(rear);
    belly(m, rear, kUnder);
    // The tail cone, without a grey coat: its belly is so shallow that a coat's pixel would show
    // from above where it meets the rear body.
    m.push_back(
        taper_y(-10.06f, 0.2f, -0.9f, 1.21f, -7.83f, 0.53f, -1.12f, 1.48f, kTop, Part::Tail));
    // The spine behind the hood; the windscreen, the sliding hood and the pilot's head.
    m.push_back(
        taper_y(-1.5f, 0.75f, 1.33f, 2.11f, -0.1f, 0.78f, 1.33f, 2.24f, kTop, Part::Fuselage));
    m.push_back(
        taper_y(1.85f, 0.85f, 1.33f, 2.29f, 3.71f, 0.55f, 1.33f, 1.38f, kGlass, Part::Cockpit));
    m.push_back(box(-0.85f, 0.85f, -0.1f, 1.85f, 1.33f, 2.27f, kGlass, Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 0.5f, 1.3f, 1.33f, 2.15f, kLeather, Part::Cockpit));
    // The fin in two overlapping steps to its rounded top, and the rudder's foot under the tail
    // cone.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-12.19f, 1.21f}, {-8.03f, 1.48f}, {-9.3f, 3.05f}, {-11.54f, 3.05f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.77f, 2.61f}, {-8.94f, 2.61f}, {-10.0f, 3.84f}, {-11.03f, 3.63f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.6f, -0.5f}, {-10.06f, -0.9f}, {-10.06f, 1.21f}, {-12.19f, 1.21f}}}}) {
        m.push_back(profile(0.2f, yz, kTop, Part::Tail));
    }
    // The wing: the inner panel, the outer panel and the rounded tip in two, rising about 6
    // degrees, olive drab above and grey underneath. The outer panel is in two, so the tear a
    // badly worn wing shows from 0.62 of its span (core/raster.cpp, measured from each block's
    // rearmost edge) starts nearer its trailing edge.
    constexpr std::array<WingStation, 6> kWing{{{1.23f, -1.69f, 5.06f, -1.95f, -1.02f},
                                                {7.6f, -0.05f, 4.96f, -1.09f, -0.51f},
                                                {8.0f, 0.085f, 4.946f, -1.037f, -0.477f},
                                                {13.6f, 1.97f, 4.75f, -0.29f, -0.02f},
                                                {14.04f, 2.44f, 4.49f, -0.21f, -0.04f},
                                                {14.34f, 3.2f, 3.9f, -0.17f, -0.03f}}};
    // The tailplane and its rounded tip (from inside the tailplane, so the tip on its own shows).
    constexpr WingStation kTailRoot{0.2f, -12.15f, -7.76f, 0.65f, 1.0f};
    constexpr WingStation kTailJoint{3.97f, -11.3f, -9.13f, 0.65f, 1.0f};
    constexpr WingStation kTailTipRoot{3.5f, -11.41f, -8.96f, 0.7f, 0.95f};
    constexpr WingStation kTailTip{4.88f, -10.45f, -10.05f, 0.7f, 0.95f};
    for (const float side : {-1.0f, 1.0f}) {
        // The exhaust stacks; the rear-view windows either side of the spine and the turtle deck;
        // and the fillets at the wing root.
        m.push_back(
            paint(side_box(side, 1.0f, 1.35f, 6.58f, 9.38f, -0.15f, 0.28f, kDark, Part::Engine)));
        m.push_back(paint(plan_block(side,
                                     {{{0.755f, -1.5f, 1.33f, 2.0f},
                                       {0.795f, -1.5f, 1.33f, 2.0f},
                                       {0.82f, -0.26f, 1.33f, 2.0f},
                                       {0.78f, -0.26f, 1.33f, 2.0f}}},
                                     kGlass, Part::Fuselage)));
        m.push_back(paint(plan_block(side,
                                     {{{0.97f, -2.82f, 1.06f, 1.97f},
                                       {1.01f, -2.82f, 1.06f, 1.97f},
                                       {1.12f, -1.5f, 1.06f, 2.0f},
                                       {1.08f, -1.5f, 1.06f, 2.0f}}},
                                     kGlass, Part::Tail)));
        m.push_back(plan_block(side,
                               {{{1.0f, 5.0f, -2.1f, -1.2f},
                                 {2.1f, 5.0f, -2.1f, -1.2f},
                                 {1.6f, 5.5f, -2.1f, -1.2f},
                                 {1.0f, 6.0f, -2.1f, -1.2f}}},
                               kTop, Part::Fuselage));
        m.push_back(plan_block(side,
                               {{{0.95f, -3.2f, -1.95f, -1.45f},
                                 {2.26f, -1.42f, -1.95f, -1.45f},
                                 {2.26f, -1.2f, -1.95f, -1.45f},
                                 {0.95f, -1.2f, -1.95f, -1.45f}}},
                               kTop, Part::Fuselage));
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailJoint, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTailTipRoot, kTailTip, kTop, kUnder, Part::Tail);
        // The white stripe fore and aft across each tailplane, 1.2 u wide, about halfway out.
        band_across(m, side, kTailRoot, kTailJoint, 2.095f, 3.295f);
    }
    // The 24 in white nose band from the spinner back, round the cowling, the chin and the scoop;
    // the 1.2 u band across the fin and rudder, about two-thirds up, in two pieces to follow the
    // fin's two steps.
    m.push_back(band_round(8.75f, section_at(4.5f, kCowlBack, 10.29f, kCowlFront, 8.75f), 10.31f,
                           kCowlFront, Part::Engine));
    m.push_back(band_round(8.75f, section_at(7.6f, kChinDeep, 9.2f, kChinRise, 8.75f), 9.2f,
                           kChinRise, Part::Engine));
    m.push_back(band_round(9.2f, kChinRise, 9.98f, kChinFront, Part::Engine));
    m.push_back(paint(profile(0.38f + kBandProud,
                              {{{8.75f, 1.2f}, {10.06f, 1.17f}, {10.06f, 1.32f}, {8.75f, 1.38f}}},
                              kIdWhite, Part::Engine)));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-11.83f, 2.235f}, {-8.64f, 2.235f}, {-8.94f, 2.61f}, {-11.77f, 2.61f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.77f, 2.61f}, {-8.94f, 2.61f}, {-9.65f, 3.435f}, {-11.17f, 3.435f}}}}) {
        m.push_back(paint(profile(0.2f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
    return m;
}

// The Grumman F4F-4 Wildcat (design/planes/f4f4.md) of 1942, from its reference drawing at 1.3 ft
// per u, its wings spread and its gear up: the Twin Wasp's short cowling behind a small hub, a
// deep, stubby fuselage with the belly pan over the wheel wells, the canopy and the high turtle
// deck behind it, a straight tapered mid wing, a fin with its dorsal fillet, and the fixed tail
// wheel. The Navy's Blue Gray over Light Gray of 1942, the fuselage Light Gray below the wing root,
// with the US's white ID bands round the nose and across the fin and tailplane (owner, 2026-12-04),
// no national insignia; the game's red spinner on the hub. 29.2 u across, 22.0 u long, 7.2 u from
// the belly pan to the fin top.
std::vector<Block> f4f4_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kNavyBlueGray;
    constexpr Rgb8 kUnder = kNavyLightGray;
    constexpr float kCut = -0.4f; // Blue Gray down to about the wing root's underside
    // The hub, the cowling tapering to its lip, and the dark engine inside it. The hub is the
    // game's red spinner (owner, C8), as big as the He 51's, the smallest, rather than the real
    // 0.48 u: smaller, it drops out of the sprite seen from the side.
    m.push_back(taper_y(9.43f, 0.35f, -0.35f, 0.35f, 11.01f, 0.2f, -0.2f, 0.2f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlBack{1.82f, -1.87f, 1.87f};
    constexpr Section kLip{1.25f, -1.2f, 1.43f};
    two_colour(m, 0.0f, 7.45f, kCowlBack, kCut, 9.43f, kLip, kCut, kTop, kUnder, Part::Engine);
    m.push_back(paint(box(-0.95f, 0.95f, 9.43f, 9.49f, -0.9f, 1.13f, kDark, Part::Engine)));
    // The fuselage: forward, under the canopy, and the turtle deck behind it; the rear body and
    // the tail cone; and the belly pan under the wheel wells.
    constexpr Section kFwd{1.86f, -1.97f, 2.18f};
    constexpr Section kSill{1.8f, -1.87f, 1.8f};
    constexpr Section kDeckFront{1.75f, -1.87f, 2.91f};
    constexpr Section kDeckBack{1.62f, -1.55f, 2.28f};
    constexpr Section kRear{0.95f, -0.92f, 1.71f};
    two_colour(m, 0.0f, 4.42f, kFwd, kCut, 7.45f, kCowlBack, kCut, kTop, kUnder, Part::Fuselage);
    two_colour(m, 0.0f, 1.2f, kSill, kCut, 4.42f, kFwd, kCut, kTop, kUnder, Part::Fuselage);
    two_colour(m, 0.0f, -2.0f, kDeckBack, kCut, 1.2f, kDeckFront, kCut, kTop, kUnder,
               Part::Fuselage);
    two_colour(m, 0.0f, -6.3f, kRear, kCut, -2.0f, kDeckBack, kCut, kTop, kUnder, Part::Tail);
    two_colour(m, 0.0f, -10.34f, {0.2f, -0.11f, 1.5f}, kCut, -6.3f, kRear, kCut, kTop, kUnder,
               Part::Tail);
    m.push_back(profile(0.9f, {{{3.6f, -1.95f}, {4.4f, -2.4f}, {6.4f, -2.02f}, {6.4f, -1.85f}}},
                        kUnder, Part::Fuselage));
    // The windscreen, the hood and the pilot's head.
    m.push_back(
        taper_y(3.45f, 0.83f, 1.8f, 3.05f, 4.42f, 0.45f, 1.8f, 2.18f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(1.18f, 0.83f, 1.8f, 2.91f, 3.45f, 0.83f, 1.8f, 3.1f, kGlass, Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 1.8f, 2.8f, 1.8f, 2.85f, kLeather, Part::Cockpit));
    // The fin: its dorsal fillet, then three steps to its square-cut top (the top over the middle
    // step, so on its own it shows at every heading); and the rudder's foot under the tailplane.
    m.push_back(profile(0.3f, {{{-7.65f, 1.6f}, {-6.0f, 1.6f}, {-6.15f, 1.72f}, {-7.63f, 2.77f}}},
                        kTop, Part::Tail));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-10.96f, 1.45f}, {-7.62f, 1.55f}, {-7.7f, 2.9f}, {-10.88f, 2.9f}}},
          std::array<std::array<float, 2>, 4>{
              {{-10.88f, 2.9f}, {-7.7f, 2.9f}, {-8.32f, 4.0f}, {-10.74f, 4.0f}}},
          std::array<std::array<float, 2>, 4>{
              {{-10.79f, 3.5f}, {-8.04f, 3.5f}, {-8.84f, 4.74f}, {-10.5f, 4.74f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.01f, 0.9f}, {-9.8f, 0.25f}, {-9.8f, 1.5f}, {-10.99f, 1.5f}}}}) {
        m.push_back(profile(0.2f, yz, kTop, Part::Tail));
    }
    // The fixed tail wheel on its strut, only for looks (too small to show at every heading).
    m.push_back(lean(0.0f, -7.05f, -0.77f, 0.0f, -7.61f, -1.48f, 0.08f, 0.08f, kDark, Part::Tail));
    m.push_back(paint(box(-0.12f, 0.12f, -7.95f, -7.27f, -1.82f, -1.14f, kDark, Part::Tail)));
    // The wing: root, middle, outer panel and rounded tip, each stepping up with the dihedral,
    // Light Gray all over underneath.
    constexpr std::array<WingStation, 5> kWing{{{1.7f, -0.23f, 6.05f, -0.41f, 0.59f},
                                                {5.5f, 0.3f, 5.88f, -0.04f, 0.77f},
                                                {10.0f, 0.93f, 5.68f, 0.42f, 0.97f},
                                                {14.17f, 1.52f, 5.5f, 0.83f, 1.16f},
                                                {14.61f, 2.9f, 4.75f, 0.95f, 1.11f}}};
    // The tailplane, flat, inner and outer.
    constexpr WingStation kTailRoot{0.15f, -11.0f, -7.11f, 1.32f, 1.62f};
    constexpr WingStation kTailMid{3.0f, -10.74f, -7.93f, 1.32f, 1.62f};
    constexpr WingStation kTailTip{5.26f, -10.3f, -8.65f, 1.34f, 1.6f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailMid, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTailMid, kTailTip, kTop, kUnder, Part::Tail);
        // The white band across each tailplane, 1.2 u wide (owner, 2026-12-05), centred 33 in
        // from its tip.
        band_across(m, side, kTailRoot, kTailMid, 2.545f, 3.0f);
        band_across(m, side, kTailMid, kTailTip, 3.0f, 3.745f);
    }
    // The 24 in white nose band, most of the short cowling from its lip back; the 1.2 u band
    // across the fin and rudder, centred 26 in below the fin's top, in two pieces to follow the
    // fin's steps.
    m.push_back(band_round(7.89f, section_at(7.45f, kCowlBack, 9.43f, kLip, 7.89f), 9.45f, kLip,
                           Part::Engine));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-10.9f, 2.525f}, {-7.68f, 2.525f}, {-7.7f, 2.9f}, {-10.88f, 2.9f}}},
          std::array<std::array<float, 2>, 4>{
              {{-10.88f, 2.9f}, {-7.7f, 2.9f}, {-8.165f, 3.725f}, {-10.775f, 3.725f}}}}) {
        m.push_back(paint(profile(0.2f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
    return m;
}

namespace {

// A P-38F body taper `at` out along x: olive drab, grey on its lower half.
void p38_body(std::vector<Block>& m, float at, float y0, Section s0, float y1, Section s1,
              Part part) {
    two_colour(m, at, y0, s0, (s0.bottom + s0.top) * 0.5f, y1, s1, (s1.bottom + s1.top) * 0.5f,
               kOliveDrab41, kNeutralGrey43, part);
}

} // namespace

// The Lockheed P-38F Lightning (design/planes/p38f.md), the P-38F-1 of 1942, from its reference
// drawing at 1.3 ft per u: the gondola with the guns in its nose and the canopy; the two Allisons'
// booms from the red spinners back past the wing, the turbo-superchargers on top and the radiators
// either side behind the wing; the twin fins with their ventral fins; the tailplane between and
// beyond the booms; and the long tapered wing with its centre section and rounded tips. Olive drab
// above and neutral grey underneath, the gondola and the booms grey on their lower halves, with the
// US's white ID marks on the gondola's nose cone and across both fins and the tailplane (owner,
// 2026-12-04), no national insignia; the game's red spinners. 40.0 u across, 29.1 u long, 6.7 u
// from the gondola's belly to the fin tops.
std::vector<Block> p38f_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kOliveDrab41;
    constexpr Rgb8 kUnder = kNeutralGrey43;
    // The gondola: the nose cone and the nose with the guns, the gun bay and the cockpit, and its
    // rear tapering to a point at the wing's trailing edge.
    constexpr Section kNoseTip{0.15f, -0.3f, 0.1f};
    constexpr Section kNoseCone{0.62f, -1.2f, 0.85f};
    constexpr Section kNose{0.99f, -1.6f, 1.25f};
    constexpr Section kBayFront{1.22f, -1.89f, 1.54f};
    constexpr Section kBayBack{1.22f, -1.87f, 1.54f};
    constexpr Section kRear{1.13f, -1.73f, 1.54f};
    constexpr Section kRearMid{0.83f, -1.15f, 1.54f};
    p38_body(m, 0.0f, 13.3f, kNoseCone, 14.55f, kNoseTip, Part::Fuselage);
    p38_body(m, 0.0f, 11.5f, kNose, 13.3f, kNoseCone, Part::Fuselage);
    p38_body(m, 0.0f, 8.27f, kBayFront, 11.5f, kNose, Part::Fuselage);
    p38_body(m, 0.0f, 4.94f, kBayBack, 8.27f, kBayFront, Part::Fuselage);
    p38_body(m, 0.0f, 4.0f, kRear, 4.94f, kBayBack, Part::Fuselage);
    p38_body(m, 0.0f, 1.73f, kRearMid, 4.0f, kRear, Part::Fuselage);
    p38_body(m, 0.0f, -0.7f, {0.1f, -0.1f, 0.38f}, 1.73f, kRearMid, Part::Fuselage);
    // The windscreen, the hood, the canopy's back sloping down to the gondola, and the pilot.
    m.push_back(
        taper_y(6.91f, 0.95f, 1.54f, 2.64f, 8.14f, 0.8f, 1.54f, 1.6f, kGlass, Part::Cockpit));
    m.push_back(box(-0.95f, 0.95f, 5.06f, 6.91f, 1.54f, 2.64f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(1.75f, 0.7f, 1.54f, 1.58f, 5.06f, 0.95f, 1.54f, 2.64f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, 4.2f, 5.4f, 1.54f, 2.35f, kLeather, Part::Cockpit));
    // The booms: Engine (left) and Engine2 (right) from the spinner to the wing's trailing edge, as
    // the Blenheim's nacelles; the tail's behind it.
    constexpr Section kCowlLip{0.8f, -0.2f, 1.1f};
    constexpr Section kCowlFront{1.15f, -0.9f, 1.54f};
    constexpr Section kCowl{1.2f, -1.43f, 1.54f};
    constexpr Section kBoomBack{0.94f, -0.82f, 1.54f};
    constexpr Section kRadiators{0.63f, -0.06f, 1.54f};
    constexpr Section kRadiator{1.21f, -0.35f, 1.38f};
    constexpr Section kRearBoom{0.36f, 0.73f, 1.54f};
    for (const float side : {-1.0f, 1.0f}) {
        const float at = side * 6.15f;
        const Part engine = engine_of(side);
        // The red spinner, the cowling, the boom over the wing, and the turbo-supercharger's
        // fairing on top.
        m.push_back(moved(taper_y(10.57f, 0.55f, -0.22f, 0.88f, 11.83f, 0.15f, 0.2f, 0.46f,
                                  kSpinnerColour, engine),
                          at));
        p38_body(m, at, 9.6f, kCowlFront, 10.57f, kCowlLip, engine);
        p38_body(m, at, 6.42f, kCowl, 9.6f, kCowlFront, engine);
        p38_body(m, at, -0.58f, kBoomBack, 6.42f, kCowl, engine);
        m.push_back(side_profile(at - 0.55f, at + 0.55f,
                                 {{{0.06f, 1.54f}, {6.15f, 1.54f}, {5.58f, 1.87f}, {3.01f, 1.89f}}},
                                 kTop, engine));
        // The boom past the radiators, their housings either side, the slim rear boom and the
        // tail cone.
        p38_body(m, at, -5.83f, kRadiators, -0.58f, kBoomBack, Part::Tail);
        p38_body(m, at, -5.2f, kRadiator, -2.6f, kRadiator, Part::Tail);
        p38_body(m, at, -10.6f, kRearBoom, -5.83f, kRadiators, Part::Tail);
        // The tail cone is too slim to split: whole in olive drab (so on its own it shows at
        // every heading), its lower half's grey a hair proud of it.
        constexpr Section kConeEnd{0.19f, 0.96f, 1.45f};
        m.push_back(
            moved(section_taper(-14.2f, kConeEnd, -10.6f, kRearBoom, kTop, Part::Tail), at));
        const auto lower = [](Section s) {
            return Section{s.half + 0.02f, s.bottom - 0.02f, (s.bottom + s.top) * 0.5f};
        };
        m.push_back(moved(paint(section_taper(-14.2f, lower(kConeEnd), -10.6f, lower(kRearBoom),
                                              kUnder, Part::Tail)),
                          at));
        // The fin in three steps to its round top (each on its own big enough to show at every
        // heading), and the ventral fin under the boom.
        for (const auto& yz :
             {std::array<std::array<float, 2>, 4>{
                  {{-14.55f, 1.45f}, {-10.61f, 1.54f}, {-11.16f, 3.5f}, {-14.25f, 3.5f}}},
              std::array<std::array<float, 2>, 4>{
                  {{-14.25f, 3.5f}, {-11.16f, 3.5f}, {-11.86f, 4.4f}, {-13.71f, 4.4f}}},
              std::array<std::array<float, 2>, 4>{
                  {{-14.01f, 3.9f}, {-11.47f, 3.9f}, {-12.45f, 4.76f}, {-13.25f, 4.7f}}},
              std::array<std::array<float, 2>, 4>{
                  {{-14.2f, 0.3f}, {-13.1f, -0.57f}, {-10.5f, 0.78f}, {-14.5f, 1.1f}}}}) {
            m.push_back(moved(profile(0.2f, yz, kTop, Part::Tail), at));
        }
        // The white band round each fin and rudder, 1.2 u wide, at mid-height.
        m.push_back(
            moved(paint(profile(
                      0.2f + kBandProud,
                      {{{-14.41f, 2.385f}, {-10.85f, 2.385f}, {-11.23f, 3.585f}, {-14.2f, 3.585f}}},
                      kIdWhite, Part::Tail)),
                  at));
    }
    // The wing: the centre section from the middle to the booms, the outer wing in two panels
    // rising with the 5 deg 40 min dihedral, and the rounded tip in two, grey underneath. Each runs
    // a little into its boom, so no gap shows beside it.
    constexpr WingStation kCentreRoot{0.0f, -0.7f, 6.76f, 0.0f, 1.2f};
    constexpr WingStation kCentreEnd{5.7f, 0.46f, 6.47f, 0.06f, 1.22f};
    constexpr std::array<WingStation, 5> kOuter{{{6.6f, 0.52f, 6.3f, 0.09f, 1.17f},
                                                 {12.9f, 1.73f, 5.79f, 0.9f, 1.57f},
                                                 {18.53f, 2.84f, 5.32f, 1.66f, 1.95f},
                                                 {19.5f, 3.65f, 4.98f, 1.83f, 1.98f},
                                                 {20.0f, 4.15f, 4.65f, 1.92f, 2.0f}}};
    // The tailplane between the booms, and its rounded tips beyond them (each from inside the
    // tailplane, so on its own it shows at every heading).
    constexpr WingStation kTailLeft{-6.93f, -13.82f, -10.94f, 1.33f, 1.53f};
    constexpr WingStation kTailRight{6.93f, -13.82f, -10.94f, 1.33f, 1.53f};
    plated_panel(m, 1.0f, kTailLeft, kTailRight, kTop, kUnder, Part::Tail);
    for (const float side : {-1.0f, 1.0f}) {
        plated_panel(m, side, kCentreRoot, kCentreEnd, kTop, kUnder, wing_part(side));
        for (std::size_t i = 0; i + 1 < kOuter.size(); ++i) {
            plated_panel(m, side, kOuter[i], kOuter[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, {6.0f, -13.82f, -10.94f, 1.34f, 1.52f},
                     {7.8f, -13.6f, -11.15f, 1.34f, 1.52f}, kTop, kUnder, Part::Tail);
        plated_panel(m, side, {6.8f, -13.82f, -10.94f, 1.35f, 1.51f},
                     {8.37f, -13.0f, -11.75f, 1.35f, 1.51f}, kTop, kUnder, Part::Tail);
    }
    // The white band fore and aft across the tailplane's middle, 1.2 u wide, and the gondola's nose
    // cone white, its front 24 in.
    band_across(m, 1.0f, kTailLeft, kTailRight, -0.6f, 0.6f);
    m.push_back(band_round(13.0f, section_at(11.5f, kNose, 13.3f, kNoseCone, 13.0f), 13.3f,
                           kNoseCone, Part::Fuselage));
    m.push_back(band_round(13.3f, kNoseCone, 14.55f, kNoseTip, Part::Fuselage));
    // The booms ahead of the trailing edge, the engines, go with their wings; the rear booms are
    // the tail's, and stay with it.
    hang_engines(m);
    return m;
}

// The Bristol Beaufighter IF (design/planes/beaufighter1.md), the day fighter without radar, from
// its reference drawing at 1.3 ft per u: a deep fuselage, its sides sloping in to a narrower top,
// with a short rounded nose (the four cannon under it), the pilot's canopy over the leading edge
// and the observer's glass cupola aft; two Hercules radials in big round cowlings well ahead of the
// wing, on nacelles that run back over it with the gear bays under it; a flat centre section and
// outer wings with 6.3 degrees of dihedral and rounded tips; a flat tailplane, and a tall fin with
// a curved leading edge, the rudder reaching under the tail. No. 252 Squadron's 1940 camouflage,
// Dark Earth and Dark Green above and Sky underneath, with the UK's red, white and blue bands round
// the rear fuselage, no national markings; the game's red spinners. 44.5 u across, 31.8 u long, 8.5
// u from the nacelles to the fin top.
std::vector<Block> beaufighter_model() {
    std::vector<Block> m;
    const auto with_belly = [&m](const Block& b) {
        m.push_back(b);
        belly(m, b, kSky);
    };
    // The nose, from the foot of the windscreen to its round cap, which ends about level with the
    // cowlings' fronts (the Mk IF's plain nose, with no radome), in two tapers to its tip. All of
    // it stays in camouflage underneath: its underside curves up steeply enough to face you from
    // ahead.
    m.push_back(taper_y(12.4f, 1.37f, -2.2f, 1.0f, 13.15f, 1.18f, -1.82f, 0.38f, kDarkGreen,
                        Part::Fuselage));
    m.push_back(taper_y(13.15f, 1.18f, -1.82f, 0.38f, 13.8f, 0.93f, -1.58f, 0.14f, kDarkGreen,
                        Part::Fuselage));
    m.push_back(taper_y(13.8f, 0.93f, -1.58f, 0.14f, 14.2f, 0.36f, -1.06f, -0.38f, kDarkGreen,
                        Part::Fuselage));
    // The forward fuselage under the canopy, narrowing to the nose: full width to its waist, then
    // sloping in to its top.
    with_belly(taper_y(10.15f, 1.8f, -2.7f, 0.75f, 12.4f, 1.37f, -2.2f, 0.75f, kDarkEarth,
                       Part::Fuselage));
    m.push_back(bevel(10.15f, 1.8f, 1.3f, 0.75f, 1.73f, 12.4f, 1.37f, 1.0f, 0.75f, 1.56f,
                      kDarkEarth, Part::Fuselage));
    with_belly(box(-1.82f, 1.82f, 5.69f, 10.15f, -2.7f, 0.75f, kDarkEarth, Part::Fuselage));
    m.push_back(bevel(5.69f, 1.82f, 1.3f, 0.75f, 1.73f, 10.15f, 1.82f, 1.3f, 0.75f, 1.73f,
                      kDarkEarth, Part::Fuselage));
    // Behind the canopy, the fuselage as tall as it, its belly rising aft; then the rear fuselage
    // tapering to the tail.
    with_belly(bevel(1.2f, 1.82f, 0.8f, -2.57f, 2.55f, 5.69f, 1.82f, 0.8f, -2.7f, 2.74f, kDarkGreen,
                     Part::Fuselage));
    with_belly(bevel(-4.0f, 1.43f, 0.75f, -1.87f, 2.22f, 1.2f, 1.82f, 0.8f, -2.57f, 2.55f,
                     kDarkEarth, Part::Fuselage));
    with_belly(bevel(-9.44f, 0.75f, 0.4f, -1.25f, 1.66f, -4.0f, 1.43f, 0.75f, -1.87f, 2.22f,
                     kDarkGreen, Part::Tail));
    with_belly(bevel(-13.3f, 0.3f, 0.2f, -0.77f, 1.4f, -9.44f, 0.75f, 0.4f, -1.25f, 1.66f,
                     kDarkEarth, Part::Tail));
    // The UK's bands round the rear fuselage from y -4.0 back, proud of its sloped sides and
    // reaching under its Sky plate: paint, and they go with the tail.
    constexpr std::array<Rgb8, 3> kRwb{kUkRed, kUkWhite, kUkBlue};
    for (std::size_t i = 0; i < kRwb.size(); ++i) {
        constexpr float kBand = 1.2f;
        constexpr float kProud = 0.04f;
        const auto at = [](float y) {
            const float f = (y + 9.44f) / 5.44f; // from y -9.44 to -4.0
            return std::array<float, 4>{0.75f + 0.68f * f, 0.4f + 0.35f * f, -1.25f - 0.62f * f,
                                        1.66f + 0.56f * f}; // lo, hi, bottom, top
        };
        const float front = -4.0f - kBand * static_cast<float>(i);
        const auto [lo1, hi1, b1, t1] = at(front);
        const auto [lo0, hi0, b0, t0] = at(front - kBand);
        m.push_back(
            paint(bevel(front - kBand, lo0 + kProud, hi0 + kProud, b0 - 0.08f, t0 + kProud, front,
                        lo1 + kProud, hi1 + kProud, b1 - 0.08f, t1 + kProud, kRwb[i], Part::Tail)));
    }
    // The pilot's canopy: the hood, and the windscreen sloping down to the nose.
    m.push_back(bevel(5.69f, 0.9f, 0.55f, 1.6f, 2.75f, 10.4f, 0.9f, 0.55f, 1.6f, 2.72f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(10.4f, 0.9f, 0.55f, 1.6f, 2.72f, 11.2f, 0.85f, 0.5f, 1.6f, 1.65f, kGlass,
                      Part::Cockpit));
    // The observer's glass cupola, round (crossed): the fuselage's, so side hits there aren't the
    // pilot's (the Mk IF's observer had no gun).
    m.push_back(bevel(-1.3f, 1.2f, 0.85f, 2.3f, 2.95f, 0.86f, 1.2f, 0.85f, 2.3f, 2.95f, kGlass,
                      Part::Fuselage));
    m.push_back(bevel(-1.49f, 0.8f, 0.45f, 2.3f, 2.85f, 1.05f, 0.8f, 0.45f, 2.3f, 2.85f, kGlass,
                      Part::Fuselage));
    m.push_back(bevel(-1.0f, 0.75f, 0.4f, 2.3f, 3.17f, 0.55f, 0.75f, 0.4f, 2.3f, 3.17f, kGlass,
                      Part::Fuselage));
    // The fin and rudder in steps up to the rounded top, its leading edge curving back, and the
    // rudder's lobe under the tail.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-15.88f, 1.6f}, {-9.44f, 1.6f}, {-10.72f, 3.39f}, {-15.5f, 3.39f}}},
          std::array<std::array<float, 2>, 4>{
              {{-15.5f, 3.39f}, {-10.72f, 3.39f}, {-12.29f, 4.75f}, {-14.87f, 4.75f}}},
          std::array<std::array<float, 2>, 4>{
              {{-14.87f, 4.75f}, {-12.29f, 4.75f}, {-13.6f, 5.49f}, {-14.3f, 5.49f}}},
          std::array<std::array<float, 2>, 4>{
              {{-15.77f, 0.2f}, {-13.29f, 0.2f}, {-13.29f, 1.6f}, {-15.9f, 1.6f}}},
          std::array<std::array<float, 2>, 4>{
              {{-14.6f, -0.55f}, {-13.29f, -0.77f}, {-13.29f, 0.2f}, {-15.6f, 0.2f}}}}) {
        m.push_back(profile(0.2f, yz, kDarkGreen, Part::Tail));
    }
    // The wing: the flat centre section through the nacelles, the outer wing with its dihedral,
    // and the rounded tip in two steps; Sky underneath.
    constexpr std::array<WingStation, 5> kWing{{{1.82f, 1.24f, 10.15f, -1.22f, 0.18f},
                                                {8.66f, 2.21f, 10.1f, -0.99f, 0.15f},
                                                {20.74f, 4.21f, 8.7f, 0.7f, 1.15f},
                                                {21.85f, 4.99f, 7.9f, 0.7f, 1.15f},
                                                {22.25f, 5.9f, 6.96f, 0.7f, 1.15f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part engine = engine_of(side);
        // The camouflage: earth inboard on the port wing, green on the starboard, swapping at each
        // panel, with a patch of the other colour across the centre section and the outer wing.
        Rgb8 camo = side < 0.0f ? kDarkEarth : kDarkGreen;
        constexpr std::array<std::array<float, 4>, 4> kPatches{{{0.5f, 0.95f, 0.15f, 0.55f},
                                                                {0.15f, 0.55f, 0.5f, 0.9f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f}}};
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, kSky);
            if (kPatches[i][0] < 1.0f) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other_camo(camo));
            }
            camo = i < 2 ? other_camo(camo) : camo; // the tip's two steps, one colour
        }
        // The root fillet at the trailing edge, blending into the fuselage.
        m.push_back(plan_block(side,
                               {{{1.82f, -0.3f, -1.2f, -0.55f},
                                 {2.59f, 1.24f, -1.2f, -0.55f},
                                 {2.59f, 2.0f, -1.2f, -0.55f},
                                 {1.82f, 2.0f, -1.2f, -0.55f}}},
                               side < 0.0f ? kDarkEarth : kDarkGreen, Part::Fuselage));
        // The Hercules: its round cowling (crossed boxes) with the gills at the back, the dark
        // engine face and the red spinner.
        const float at = side * 6.84f;
        const Block cowl =
            box(at - 1.2f, at + 1.2f, 10.34f, 14.05f, -2.42f, 1.01f, kDarkGreen, engine);
        with_belly(cowl);
        m.push_back(
            box(at - 1.715f, at + 1.715f, 10.34f, 14.05f, -1.905f, 0.495f, kDarkGreen, engine));
        m.push_back(box(at - 1.4f, at + 1.4f, 14.05f, 14.25f, -2.1f, 0.7f, kDark, engine));
        m.push_back(moved(taper_y(14.25f, 0.5f, -1.24f, -0.24f, 15.9f, 0.2f, -0.94f, -0.54f,
                                  kSpinnerColour, engine),
                          at));
        // The nacelle's fairing over the wing, narrowing to a point well ahead of the trailing
        // edge, and the gear bay under the wing, round below, its end rounded.
        const float fair = side * 6.895f;
        m.push_back(moved(bevel(6.81f, 1.6f, 1.6f, -0.3f, 1.16f, 10.34f, 1.765f, 1.765f, -0.3f,
                                1.01f, kDarkEarth, engine),
                          fair));
        m.push_back(moved(bevel(4.79f, 1.025f, 1.025f, -0.3f, 1.16f, 6.81f, 1.6f, 1.6f, -0.3f,
                                1.16f, kDarkEarth, engine),
                          fair));
        m.push_back(moved(bevel(3.61f, 0.1f, 0.1f, -0.3f, 0.75f, 4.79f, 1.025f, 1.025f, -0.3f,
                                1.16f, kDarkEarth, engine),
                          fair));
        with_belly(moved(bevel(7.35f, 1.3f, 1.71f, -2.98f, -0.9f, 10.34f, 1.3f, 1.71f, -2.6f, -0.9f,
                               kDarkEarth, engine),
                         at));
        with_belly(moved(bevel(3.9f, 1.0f, 1.4f, -2.47f, -0.9f, 7.35f, 1.3f, 1.71f, -2.98f, -0.9f,
                               kDarkEarth, engine),
                         at));
        // The tailplane and its rounded tip, flat, one colour a side.
        const Rgb8 tail = side < 0.0f ? kDarkEarth : kDarkGreen;
        m.push_back(plan_block(side,
                               {{{0.2f, -14.15f, 0.98f, 1.46f},
                                 {6.43f, -13.22f, 0.98f, 1.46f},
                                 {6.43f, -9.63f, 0.98f, 1.46f},
                                 {0.2f, -9.63f, 0.98f, 1.46f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{6.43f, -13.22f, 0.98f, 1.46f},
                                 {7.75f, -12.1f, 0.98f, 1.46f},
                                 {7.75f, -11.1f, 0.98f, 1.46f},
                                 {6.43f, -9.63f, 0.98f, 1.46f}}},
                               tail, Part::Tail));
    }
    hang_engines(m);
    return m;
}

namespace {

// The UK's fighters of 1942-43 (#247, design/planes/typhoon1b.md, spitfire9.md, mosquito6.md):
// the Day Fighter Scheme of 1941-44, the Hurricane IIc's and Spitfire Vb's colours.
constexpr RafScheme kDayFighter{kOceanGrey, kDarkGreen, kMediumSeaGrey};

// A fin or rudder built in steps, each a profile `half` either side of the middle line.
void fin_steps(std::vector<Block>& m, float half,
               std::initializer_list<std::array<std::array<float, 2>, 4>> steps, Rgb8 colour) {
    for (const auto& yz : steps) {
        m.push_back(profile(half, yz, colour, Part::Tail));
    }
}

// The period ID marks' colours (design/planes/typhoon1b.md, mosquito6.md; owner, 2026-12-07,
// picked from the paint pictures): the invasion and underwing stripes' black (est.), with the
// game's ID white, and a UK yellow of its own (est.), not Germany's RLM 04, so a UK plane's
// yellow doesn't read as a German one from above.
constexpr Rgb8 kStripeBlack{30, 30, 30};
constexpr Rgb8 kUkYellow{224, 176, 48};
// A mark round a fuselage stands a hair proud of it and reaches under its belly's coat.
constexpr float kMarkProud = 0.04f;
constexpr float kMarkBelow = 0.08f;

// A band round a fuselage from `front` back to `back` (`section(y)` gives the fuselage there), in
// one piece for each of the fuselage's tapers it crosses (split at `joints`, the tapers' ends), so
// each follows its own taper: paint. The pieces behind `tail_from` are the tail's, the others the
// fuselage's, and go with what they're painted on.
template <typename SectionAt>
void fuselage_band(std::vector<Block>& m, const SectionAt& section, float front, float back,
                   Rgb8 colour, float tail_from, std::initializer_list<float> joints = {}) {
    const auto piece = [&](float y0, float y1) {
        const Section a = section(y0);
        const Section b = section(y1);
        const Part part = (y0 + y1) * 0.5f < tail_from ? Part::Tail : Part::Fuselage;
        m.push_back(paint(taper_y(y0, a.half + kMarkProud, a.bottom - kMarkBelow,
                                  a.top + kMarkProud, y1, b.half + kMarkProud,
                                  b.bottom - kMarkBelow, b.top + kMarkProud, colour, part)));
    };
    float at = front;
    for (const float joint : joints) {
        if (joint < at && joint > back) {
            piece(at, joint);
            at = joint;
        }
    }
    piece(at, back);
}

// A stripe chordwise across a wing (stations `w`, on `side`) from x0 to x1 out, in one piece for
// each panel it crosses: over its top (above the camouflage's patches), or under its underside
// (below its coat); the full chord, or only `depth` back from the leading edge. A mark painted over
// another on the top is lifted a coat (`over`). Paint, the wing's.
template <std::size_t N>
void wing_stripe(std::vector<Block>& m, float side, const std::array<WingStation, N>& w, float x0,
                 float x1, Rgb8 colour, bool top, float depth = 100.0f, bool over = false) {
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const float a = std::max(x0, w[i].x);
        const float b = std::min(x1, w[i + 1].x);
        if (b <= a || w[i + 1].x <= w[i].x) {
            continue; // not on this panel (or two stations at one place)
        }
        const float span = w[i + 1].x - w[i].x;
        const WingStation sa = station_between(w[i], w[i + 1], (a - w[i].x) / span);
        const WingStation sb = station_between(w[i], w[i + 1], (b - w[i].x) / span);
        const auto at = [top, depth, over](const WingStation& s, bool front) {
            const float z = top ? s.top + kCoat * (over ? 2.0f : 1.0f) : s.bottom - kMarkBelow;
            return PlanPoint{s.x, front ? s.front : std::max(s.back, s.front - depth), z,
                             z + kCoat};
        };
        m.push_back(
            paint(plan_block(side, {{at(sa, false), at(sb, false), at(sb, true), at(sa, true)}},
                             colour, wing_part(side))));
    }
}

} // namespace

// The Hawker Typhoon Ib (design/planes/typhoon1b.md) of 1942, from its reference drawing at 1.3 ft
// per u: the Sabre's long, deep cowling behind the three-blade propeller's spinner, the big chin
// radiator under it, the 1942 car-door canopy with its framed hood and rear panel sloping into the
// spine, a thick wing with a flat centre section and 6 degrees of dihedral outboard, its gear up,
// four 20 mm Hispanos' bare barrels standing out of the leading edges, and a tall rounded fin. The
// Day Fighter Scheme, Ocean Grey and Dark Green above and Medium Sea Grey underneath, with the
// Typhoon's own ID marks of 1943 (owner, 2026-12-07): the Sky band round the rear fuselage, a
// yellow stripe over each wing's inner cannon, yellow outer leading edges, and black-and-white
// stripes under the wings; no national insignia, and the game's red spinner. 32.0 u across, 24.5 u
// long, 6.7 u from the radiator to the fin top.
std::vector<Block> typhoon1b_model() {
    constexpr RafScheme s = kDayFighter;
    std::vector<Block> m;
    const auto with_belly = [&m](const Block& b) {
        m.push_back(b);
        belly(m, b, kDayFighter.under);
    };
    // The spinner and the cowling, full width back from where it starts to round in to the spinner.
    m.push_back(taper_y(10.68f, 0.93f, -0.4f, 1.46f, 12.23f, 0.15f, 0.37f, 0.67f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(9.3f, 1.45f, -0.4f, 1.66f, 10.68f, 1.0f, -0.4f, 1.46f, s.green, Part::Engine));
    m.push_back(
        taper_y(6.0f, 1.45f, -0.4f, 1.8f, 9.3f, 1.45f, -0.4f, 1.66f, s.green, Part::Engine));
    // The chin radiator under the engine, the engine's (as it sits on the middle line under it),
    // its fairing back to the firewall; camouflage down its sides to halfway, Medium Sea Grey
    // below.
    two_colour(m, 0.0f, 6.0f, {1.45f, -2.15f, -0.4f}, -1.5f, 7.25f, {1.56f, -2.2f, -0.4f}, -1.5f,
               s.green, s.under, Part::Engine);
    two_colour(m, 0.0f, 7.25f, {1.56f, -2.67f, -0.4f}, -1.5f, 10.3f, {1.4f, -2.3f, -0.4f}, -1.5f,
               s.green, s.under, Part::Engine);
    // The fuselage: the centre to the firewall, the rear body and the tail cone.
    with_belly(
        taper_y(0.2f, 1.25f, -1.97f, 1.74f, 6.0f, 1.45f, -2.17f, 1.8f, s.earth, Part::Fuselage));
    with_belly(
        taper_y(-4.6f, 0.82f, -1.56f, 1.34f, 0.2f, 1.25f, -1.97f, 1.74f, s.green, Part::Fuselage));
    with_belly(
        taper_y(-10.67f, 0.35f, -1.36f, 1.0f, -4.6f, 0.82f, -1.56f, 1.34f, s.earth, Part::Tail));
    // The car-door canopy: the windscreen, the hood with its doors (its roof highest over the
    // windscreen's back frame), the rear panel sloping into the spine, and the pilot's head.
    m.push_back(
        taper_y(3.67f, 0.8f, 1.76f, 2.42f, 4.79f, 0.6f, 1.76f, 1.8f, kGlass, Part::Cockpit));
    m.push_back(box(-0.8f, 0.8f, 2.8f, 3.67f, 1.76f, 2.52f, kGlass, Part::Cockpit));
    m.push_back(taper_y(0.7f, 0.8f, 1.74f, 1.98f, 2.8f, 0.8f, 1.76f, 2.52f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(-0.26f, 0.3f, 1.7f, 1.74f, 0.7f, 0.8f, 1.72f, 1.98f, kGlass, Part::Cockpit));
    m.push_back(box(-0.33f, 0.33f, 1.5f, 2.2f, 1.76f, 2.38f, kLeather, Part::Cockpit));
    // The fin in three steps to its rounded top, and the rudder: its foot under the tail cone, its
    // main blade and its rounded top.
    fin_steps(m, 0.2f,
              {{{{-10.67f, 1.0f}, {-7.62f, 1.14f}, {-8.83f, 2.7f}, {-10.67f, 2.7f}}},
               {{{-10.67f, 2.7f}, {-8.83f, 2.7f}, {-9.55f, 3.6f}, {-10.67f, 3.6f}}},
               {{{-10.67f, 3.2f}, {-9.25f, 3.2f}, {-10.3f, 4.03f}, {-10.67f, 4.05f}}},
               {{{-11.7f, -0.9f}, {-10.67f, -1.36f}, {-10.67f, 0.6f}, {-12.2f, 0.6f}}},
               {{{-12.24f, 0.6f}, {-10.67f, 0.6f}, {-10.67f, 3.3f}, {-12.05f, 3.1f}}},
               {{{-11.95f, 3.1f}, {-10.67f, 3.3f}, {-10.67f, 4.05f}, {-11.3f, 3.88f}}}},
              s.green);
    // The wing: the flat centre section, the outer wing with its dihedral, and the rounded tip in
    // two steps.
    constexpr std::array<WingStation, 6> kWing{{{1.45f, 1.42f, 8.24f, -1.82f, -0.76f},
                                                {5.8f, 2.16f, 7.94f, -1.82f, -0.76f},
                                                {10.66f, 2.99f, 7.6f, -1.12f, -0.42f},
                                                {14.6f, 3.66f, 7.32f, -0.55f, -0.13f},
                                                {15.5f, 4.05f, 6.95f, -0.42f, -0.12f},
                                                {15.98f, 4.9f, 5.9f, -0.3f, -0.18f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        // The camouflage: green inboard on the starboard wing, grey on the port, swapping at each
        // panel, with a patch of the other colour across the two inner panels; the tip one colour.
        const Rgb8 inner = side < 0.0f ? s.earth : s.green;
        Rgb8 camo = inner;
        constexpr std::array<std::array<float, 4>, 5> kPatches{{{0.45f, 0.9f, 0.1f, 0.55f},
                                                                {0.15f, 0.55f, 0.45f, 0.85f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f}}};
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, s.under);
            if (kPatches[i][0] < 1.0f) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other_of(camo, s));
            }
            camo = i < 3 ? other_of(camo, s) : camo;
        }
        // The exhaust stubs, six a side in one strip, and the fillet at the wing root's trailing
        // edge.
        m.push_back(
            paint(side_box(side, 1.4f, 1.75f, 7.05f, 9.6f, 0.15f, 0.45f, kDark, Part::Engine)));
        m.push_back(side_box(side, 1.3f, 2.0f, 0.76f, 1.6f, -1.95f, -1.2f, inner, Part::Fuselage));
        // The Hispanos, gun metal: each barrel's recoil-spring sleeve at the leading edge and the
        // bare barrel standing 2.2 u ahead of it (0.3 u square, as the Hurricane IIc's). The
        // wing's, and gone with it.
        for (const auto& [x, z, back, joint] : {std::array<float, 4>{6.4f, -1.22f, 7.6f, 8.75f},
                                                std::array<float, 4>{8.4f, -1.01f, 7.46f, 8.61f}}) {
            m.push_back(
                side_box(side, x - 0.2f, x + 0.2f, back, joint, z - 0.2f, z + 0.2f, kDark, wing));
            m.push_back(side_box(side, x - 0.15f, x + 0.15f, joint, 10.1f, z - 0.15f, z + 0.15f,
                                 kDark, wing));
        }
        // The tailplane, flat, in two panels and its rounded tip, one colour a side.
        const Rgb8 tail = side < 0.0f ? s.earth : s.green;
        for (const auto& [x0, back0, front0, x1, back1, front1] :
             {std::array<float, 6>{0.39f, -10.36f, -7.37f, 2.5f, -10.14f, -7.53f},
              std::array<float, 6>{2.5f, -10.14f, -7.53f, 4.18f, -9.63f, -7.72f},
              std::array<float, 6>{3.6f, -9.81f, -7.65f, 4.73f, -9.0f, -8.3f}}) {
            m.push_back(plan_block(side,
                                   {{{x0, back0, 0.38f, 0.62f},
                                     {x1, back1, 0.38f, 0.62f},
                                     {x1, front1, 0.38f, 0.62f},
                                     {x0, front0, 0.38f, 0.62f}}},
                                   tail, Part::Tail));
        }
        // The 1943 ID marks on the wing: the yellow stripe over the inner cannon, 18 in wide,
        // leading edge to trailing edge; the yellow strip along the outer leading edge; and
        // underneath, four 12 in black stripes 24 in apart from the root out, white between them.
        wing_stripe(m, side, kWing, 5.82f, 6.98f, kUkYellow, true);
        wing_stripe(m, side, kWing, 8.6f, 14.5f, kUkYellow, true, 0.3f);
        constexpr std::array<float, 8> kBlack{1.45f, 2.22f, 3.76f, 4.53f,
                                              6.06f, 6.83f, 8.37f, 9.14f};
        for (std::size_t i = 0; i < kBlack.size(); ++i) {
            const float out = i + 1 < kBlack.size() ? kBlack[i + 1] : kBlack[i];
            if (out > kBlack[i]) {
                wing_stripe(m, side, kWing, kBlack[i], out, i % 2 == 0 ? kStripeBlack : kUkWhite,
                            false);
            }
        }
    }
    // The Sky band, 18 in, round the rear fuselage just ahead of the tailplane: paint, the tail's.
    const auto cone_at = [](float y) {
        return section_at(-4.6f, {0.82f, -1.56f, 1.34f}, -10.67f, {0.35f, -1.36f, 1.0f}, y);
    };
    fuselage_band(m, cone_at, -6.2f, -7.35f, kSky, -4.6f);
    return m;
}

// The Supermarine Spitfire IX (design/planes/spitfire9.md), the F IX of 1942, from its reference
// drawing at 1.3 ft per u: the Spitfire Vb's airframe (a Vc's) 0.43 u further aft, with the
// two-stage Merlin 61's longer cowling, six exhaust stacks a side and the four-blade Rotol's
// longer, pointed spinner; two equal radiators, one under each wing; the shorter, wider carburettor
// intake; and the C wing, its Hispano's shorter barrel standing 1.8 u ahead of the leading edge, a
// stub on the empty outer cannon port, and the Vc's large blisters. The Day Fighter Scheme, Ocean
// Grey and Dark Green above and Medium Sea Grey underneath, the Vb's paint block for block, with
// its own period ID mark, the Sky band round the rear fuselage (owner, 2026-12-07); no national
// insignia, and the game's red spinner. 28.3 u across, 23.9 u long, 6.3 u from the radiators to the
// fin top.
std::vector<Block> spitfire9_model() {
    constexpr RafScheme s = kDayFighter;
    std::vector<Block> m;
    // The long, pointed spinner, the cowling, and the chin in two tapers to follow its curve up to
    // the spinner.
    m.push_back(taper_y(10.34f, 0.86f, -0.23f, 1.39f, 11.94f, 0.12f, 0.43f, 0.73f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(6.33f, 1.01f, -0.25f, 1.47f, 10.34f, 0.88f, -0.25f, 1.39f, s.green, Part::Engine));
    const Block chin =
        taper_y(6.33f, 1.01f, -1.63f, -0.25f, 8.46f, 0.97f, -1.31f, -0.25f, s.green, Part::Engine);
    const Block chin_front =
        taper_y(8.46f, 0.97f, -1.31f, -0.25f, 10.2f, 0.87f, -0.38f, -0.25f, s.green, Part::Engine);
    // The fuselage, the Vb's 0.43 u aft: the tank bay, the cockpit, the decking behind it, and the
    // tail cone in two tapers.
    const Block tanks = box(-1.2f, 1.2f, 2.77f, 6.33f, -1.65f, 1.53f, s.earth, Part::Fuselage);
    const Block cockpit = box(-1.2f, 1.2f, -0.03f, 2.77f, -1.69f, 1.53f, s.green, Part::Fuselage);
    const Block spine =
        taper_y(-2.43f, 1.0f, -1.5f, 1.89f, -0.03f, 1.14f, -1.7f, 2.02f, s.earth, Part::Fuselage);
    const Block cone =
        taper_y(-6.63f, 0.67f, -0.95f, 1.52f, -2.43f, 1.0f, -1.5f, 1.89f, s.green, Part::Tail);
    const Block cone_aft =
        taper_y(-10.83f, 0.25f, -0.43f, 1.3f, -6.63f, 0.67f, -0.95f, 1.52f, s.earth, Part::Tail);
    for (const Block& b : {chin, tanks, cockpit, spine, cone, cone_aft}) {
        m.push_back(b);
        belly(m, b, s.under);
    }
    // The chin's front curves up to the spinner, steep enough to face you from ahead: it stays in
    // camouflage.
    m.push_back(chin_front);
    // The Sky band, 18 in, round the tail cone just ahead of the tailplane's root: paint, the
    // tail's.
    const auto cone_aft_at = [](float y) {
        return section_at(-6.63f, {0.67f, -0.95f, 1.52f}, -10.83f, {0.25f, -0.43f, 1.3f}, y);
    };
    fuselage_band(m, cone_aft_at, -7.03f, -8.18f, kSky, -2.43f);
    // The carburettor intake under the nose, shorter and wider than the Vb's, in the undersides'
    // colour.
    m.push_back(paint(box(-0.45f, 0.45f, 4.57f, 6.17f, -2.08f, -1.62f, s.under, Part::Fuselage)));
    // The windscreen, the blown hood and the pilot's head.
    m.push_back(
        taper_y(1.94f, 0.77f, 1.53f, 2.24f, 2.77f, 0.56f, 1.53f, 1.62f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(0.12f, 0.77f, 1.53f, 2.12f, 1.94f, 0.77f, 1.53f, 2.28f, kGlass, Part::Cockpit));
    m.push_back(box(-0.32f, 0.32f, 0.62f, 1.32f, 1.53f, 2.34f, kLeather, Part::Cockpit));
    // The fin in three steps to its rounded top, the rudder's foot, and the tailwheel (only for
    // looks, and gone with the tail).
    fin_steps(m, 0.2f,
              {{{{-11.91f, 1.3f}, {-8.43f, 1.45f}, {-9.22f, 2.45f}, {-11.71f, 2.45f}}},
               {{{-11.71f, 2.45f}, {-9.22f, 2.45f}, {-9.73f, 3.35f}, {-11.36f, 3.35f}}},
               {{{-11.53f, 3.0f}, {-9.48f, 3.0f}, {-10.33f, 3.79f}, {-10.83f, 3.79f}}},
               {{{-11.63f, 0.07f}, {-10.83f, -0.43f}, {-10.83f, 1.3f}, {-11.94f, 1.3f}}}},
              s.green);
    m.push_back(paint(box(-0.15f, 0.15f, -10.53f, -10.03f, -1.1f, -0.45f, kDark, Part::Tail)));
    // The elliptical wing, the Vb's 0.43 u aft: four tapered panels a side, thinning toward the
    // tip, with 6 degrees of dihedral on the leading edge.
    constexpr std::array<WingStation, 5> kWing{{{1.2f, 0.12f, 6.42f, -1.63f, -0.82f},
                                                {6.2f, 0.39f, 6.23f, -1.05f, -0.35f},
                                                {10.5f, 1.37f, 5.72f, -0.54f, 0.05f},
                                                {12.7f, 2.41f, 5.16f, -0.28f, 0.25f},
                                                {14.15f, 3.82f, 4.22f, -0.11f, 0.39f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        // The camouflage: green inboard on the starboard wing, grey on the port, swapping at each
        // panel, with a patch of the other colour across the two inner panels.
        const Rgb8 inner = side < 0.0f ? s.earth : s.green;
        Rgb8 camo = inner;
        // The six exhaust stacks in one strip, and the fillet at the wing root's trailing edge.
        m.push_back(
            paint(side_box(side, 1.01f, 1.21f, 7.19f, 9.56f, 0.7f, 1.05f, kDark, Part::Engine)));
        m.push_back(
            side_box(side, 1.2f, 1.8f, -1.03f, 0.12f, -1.69f, -1.05f, camo, Part::Fuselage));
        constexpr std::array<std::array<float, 4>, 4> kPatches{{{0.45f, 0.9f, 0.15f, 0.6f},
                                                                {0.1f, 0.5f, 0.45f, 0.85f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f}}};
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, s.under);
            if (kPatches[i][0] < 1.0f) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other_of(camo, s));
            }
            camo = other_of(camo, s);
        }
        // The C wing's Hispano in the inner bay, gun metal: its shorter barrel fairing standing
        // 1.8 u ahead of the leading edge, and its sleeve; the rubber stub on the empty outer port.
        // The wing's, and gone with it.
        m.push_back(side_box(side, 5.12f, 5.32f, 6.26f, 8.06f, -1.15f, -0.95f, kDark, wing));
        m.push_back(side_box(side, 5.05f, 5.39f, 6.26f, 6.54f, -1.2f, -0.88f, kDark, wing));
        m.push_back(paint(side_box(side, 5.58f, 5.74f, 6.22f, 6.46f, -1.12f, -0.92f, kDark, wing)));
        // The Vc's large blister over the cannon's feed, a teardrop with its blunt end forward, in
        // the inner panel's colour: paint, 0.2 u proud of the wing.
        m.push_back(paint(
            moved(taper_y(1.57f, 0.08f, -0.45f, -0.2f, 3.53f, 0.4f, -0.45f, -0.2f, inner, wing),
                  side * 5.55f)));
        // The radiator under each wing, the same size both sides (the intercooler's and the oil
        // cooler's beside the coolant's halves), in the undersides' colour, its top inside the
        // wing: the wing's, and paint, as the Vb's.
        m.push_back(paint(side_profile(
            side < 0.0f ? -3.2f : 1.4f, side < 0.0f ? -1.4f : 3.2f,
            {{{1.05f, -2.15f}, {3.65f, -2.47f}, {3.9f, -1.4f}, {1.05f, -1.4f}}}, s.under, wing)));
        // The tailplane, inner and outer, one colour a side.
        const Rgb8 tail = side < 0.0f ? s.earth : s.green;
        m.push_back(plan_block(side,
                               {{{0.3f, -11.32f, 0.79f, 1.07f},
                                 {2.3f, -11.32f, 0.79f, 1.07f},
                                 {2.3f, -8.55f, 0.79f, 1.07f},
                                 {0.3f, -8.27f, 0.79f, 1.07f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{2.3f, -11.32f, 0.79f, 1.07f},
                                 {4.0f, -10.49f, 0.79f, 1.07f},
                                 {4.0f, -9.83f, 0.79f, 1.07f},
                                 {2.3f, -8.55f, 0.79f, 1.07f}}},
                               tail, Part::Tail));
    }
    return m;
}

// The de Havilland Mosquito FB.VI (design/planes/mosquito6.md), the Series 2 of 1943-45, from its
// reference drawing at 1.3 ft per u: the fighter's round gun nose with the four Brownings' muzzles,
// the flat windscreen and the side-by-side canopy with its two crew, a slim fuselage tapering to
// the tail; two Merlin 25s in long cowlings well ahead of the wing, their exhaust shrouds bulging
// either side, on nacelles that run back under the wing to a point at its trailing edge; the inner
// wing's radiator leading edge between the fuselage and the nacelles, and the outer wing with a
// little dihedral and rounded tips; a flat tailplane with rounded tips, and a tall fin with a
// curved leading edge. The Day Fighter Scheme, Ocean Grey and Dark Green above and Medium Sea Grey
// underneath, with the June 1944 invasion stripes as its period ID marks (owner, 2026-12-07): five
// 24 in bands, white, black, white, black, white, round the rear fuselage and round each wing
// outboard of its nacelle; no national insignia, and the game's red spinners. 41.7 u across, 31.7 u
// long over the guns, 9.8 u from the nacelles to the fin top.
std::vector<Block> mosquito6_model() {
    constexpr RafScheme s = kDayFighter;
    std::vector<Block> m;
    const auto with_belly = [&m](const Block& b) {
        m.push_back(b);
        belly(m, b, kDayFighter.under);
    };
    // The gun nose in three tapers to its round cap; its front stays in camouflage underneath, as
    // it curves up to face you from ahead. The four Brownings' muzzles stand out of it (paint).
    with_belly(
        taper_y(12.4f, 1.36f, -2.18f, 1.02f, 13.9f, 0.98f, -1.85f, 0.93f, s.green, Part::Fuselage));
    m.push_back(
        taper_y(13.9f, 0.98f, -1.85f, 0.93f, 14.72f, 0.6f, -1.31f, 0.51f, s.green, Part::Fuselage));
    m.push_back(taper_y(14.72f, 0.6f, -1.31f, 0.51f, 15.25f, 0.15f, -0.65f, -0.15f, s.green,
                        Part::Fuselage));
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(paint(
            side_box(side, 0.16f, 0.32f, 15.0f, 15.84f, 0.07f, 0.23f, kDark, Part::Fuselage)));
        m.push_back(paint(
            side_box(side, 0.63f, 0.79f, 14.45f, 15.7f, 0.07f, 0.23f, kDark, Part::Fuselage)));
    }
    // The forward fuselage under the canopy, narrowing to the nose; behind the canopy, the
    // fuselage as tall as its back; the centre over the bomb bay, its belly rising aft; and the
    // rear fuselage in two tapers to the tail cone.
    with_belly(
        taper_y(10.15f, 1.5f, -2.33f, 1.2f, 12.4f, 1.36f, -2.18f, 1.02f, s.earth, Part::Fuselage));
    with_belly(box(-1.5f, 1.5f, 5.9f, 10.15f, -2.35f, 1.2f, s.earth, Part::Fuselage));
    with_belly(box(-1.5f, 1.5f, 4.3f, 5.9f, -2.35f, 1.93f, s.green, Part::Fuselage));
    with_belly(
        taper_y(-4.0f, 1.39f, -1.15f, 1.82f, 4.3f, 1.5f, -2.35f, 1.93f, s.green, Part::Fuselage));
    with_belly(
        taper_y(-9.67f, 0.87f, -0.32f, 1.74f, -4.0f, 1.39f, -1.15f, 1.82f, s.earth, Part::Tail));
    with_belly(
        taper_y(-14.0f, 0.6f, 0.43f, 1.44f, -9.67f, 0.87f, -0.32f, 1.74f, s.green, Part::Tail));
    m.push_back(
        taper_y(-15.84f, 0.12f, 0.95f, 1.12f, -14.0f, 0.6f, 0.43f, 1.44f, s.earth, Part::Tail));
    // The canopy: the flat windscreen, the hood, and its back sloping down to the fuselage; the
    // pilot on the left and the navigator on his right, a little behind.
    m.push_back(
        taper_y(10.2f, 1.3f, 1.2f, 2.22f, 11.35f, 1.2f, 1.2f, 1.28f, kGlass, Part::Cockpit));
    m.push_back(box(-1.32f, 1.32f, 7.6f, 10.2f, 1.2f, 2.3f, kGlass, Part::Cockpit));
    m.push_back(taper_y(5.9f, 0.9f, 1.9f, 1.97f, 7.6f, 1.32f, 1.2f, 2.2f, kGlass, Part::Cockpit));
    m.push_back(box(-0.85f, -0.25f, 8.2f, 8.9f, 1.2f, 2.4f, kLeather, Part::Cockpit));
    m.push_back(box(0.25f, 0.85f, 7.8f, 8.5f, 1.2f, 2.36f, kLeather, Part::Cockpit));
    // The fin and rudder in steps up to the rounded top, its leading edge curving back.
    fin_steps(m, 0.2f,
              {{{{-13.84f, 1.0f}, {-9.5f, 1.4f}, {-10.42f, 3.56f}, {-13.75f, 3.56f}}},
               {{{-13.75f, 3.56f}, {-10.42f, 3.56f}, {-11.04f, 5.08f}, {-13.6f, 5.08f}}},
               {{{-13.6f, 5.08f}, {-11.04f, 5.08f}, {-11.84f, 6.6f}, {-13.3f, 6.6f}}},
               {{{-13.49f, 5.6f}, {-11.29f, 5.6f}, {-12.35f, 7.05f}, {-12.9f, 7.0f}}}},
              s.green);
    // The wing: the inner wing with the radiators' leading edge, the wing under the nacelle, the
    // outer wing with its dihedral, and the rounded tip in two steps; Medium Sea Grey underneath.
    constexpr std::array<WingStation, 9> kWing{{{1.64f, -0.42f, 10.15f, -0.6f, 1.21f},
                                                {4.93f, 0.63f, 10.15f, -0.47f, 1.17f},
                                                {4.93f, 0.63f, 9.0f, -0.47f, 1.17f},
                                                {7.36f, 1.36f, 9.0f, -0.15f, 1.05f},
                                                {12.41f, 2.99f, 8.72f, 0.28f, 1.07f},
                                                {17.07f, 4.49f, 8.46f, 0.7f, 1.2f},
                                                {19.6f, 5.36f, 8.33f, 0.93f, 1.25f},
                                                {20.4f, 6.05f, 8.12f, 1.05f, 1.24f},
                                                {20.84f, 6.95f, 7.45f, 1.12f, 1.2f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part engine = engine_of(side);
        // The camouflage: green inboard on the starboard wing, grey on the port, swapping at each
        // panel outboard of the nacelle, with a patch of the other colour across the inner wing
        // and the first outer panel; the tip's two steps one colour.
        const Rgb8 inner = side < 0.0f ? s.earth : s.green;
        const Rgb8 outer = other_of(inner, s);
        wing_panel(m, side, kWing[0], kWing[1], inner, s.under);
        wing_patch(m, side, kWing[0], kWing[1], {0.5f, 0.95f, 0.1f, 0.55f}, outer);
        wing_panel(m, side, kWing[2], kWing[3], inner, s.under);
        Rgb8 camo = outer;
        for (std::size_t i = 3; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, s.under);
            if (i == 3) {
                wing_patch(m, side, kWing[i], kWing[i + 1], {0.15f, 0.55f, 0.45f, 0.9f},
                           other_of(camo, s));
            }
            camo = i < 5 ? other_of(camo, s) : camo;
        }
        // The Merlin's nacelle: the red spinner, the cowling in three to the wing,
        // the exhaust shrouds bulging either side, the nacelle under the wing to its point at the
        // trailing edge, and its fairing over the wing narrowing to a point.
        const float at = side * 6.15f;
        const Rgb8 cowl = side < 0.0f ? s.green : s.earth;
        const Rgb8 nacelle = other_of(cowl, s);
        m.push_back(moved(taper_y(14.19f, 0.88f, -1.3f, 0.46f, 15.14f, 0.15f, -0.6f, -0.24f,
                                  kSpinnerColour, engine),
                          at));
        m.push_back(moved(
            taper_y(12.9f, 1.22f, -2.07f, 0.92f, 14.19f, 0.88f, -1.32f, 0.48f, cowl, engine), at));
        with_belly(moved(
            taper_y(11.4f, 1.2f, -2.4f, 0.98f, 12.9f, 1.22f, -2.07f, 0.92f, cowl, engine), at));
        with_belly(moved(
            taper_y(9.0f, 1.08f, -2.72f, 1.08f, 11.4f, 1.2f, -2.4f, 0.98f, cowl, engine), at));
        m.push_back(moved(
            taper_y(9.0f, 1.65f, -1.25f, -0.45f, 12.85f, 1.4f, -1.1f, -0.6f, cowl, engine), at));
        with_belly(moved(
            taper_y(3.0f, 0.85f, -2.4f, -0.25f, 9.0f, 1.08f, -2.72f, -0.25f, nacelle, engine), at));
        with_belly(moved(
            taper_y(1.3f, 0.6f, -1.82f, -0.25f, 3.0f, 0.85f, -2.4f, -0.25f, nacelle, engine), at));
        m.push_back(moved(
            taper_y(0.15f, 0.08f, -0.45f, -0.25f, 1.3f, 0.6f, -1.82f, -0.25f, nacelle, engine),
            at));
        m.push_back(moved(
            taper_y(6.24f, 0.06f, 1.0f, 1.15f, 9.0f, 0.95f, 1.0f, 1.15f, nacelle, engine), at));
        // The tailplane, flat, in two panels and its rounded tip, one colour a side.
        const Rgb8 tail = side < 0.0f ? s.earth : s.green;
        for (const auto& [x0, back0, front0, x1, back1, front1] :
             {std::array<float, 6>{0.5f, -15.21f, -10.97f, 5.08f, -14.9f, -11.69f},
              std::array<float, 6>{5.08f, -14.9f, -11.69f, 7.36f, -14.31f, -12.79f},
              std::array<float, 6>{6.6f, -14.59f, -12.32f, 8.0f, -13.85f, -13.35f}}) {
            m.push_back(plan_block(side,
                                   {{{x0, back0, 0.75f, 1.1f},
                                     {x1, back1, 0.75f, 1.1f},
                                     {x1, front1, 0.75f, 1.1f},
                                     {x0, front0, 0.75f, 1.1f}}},
                                   tail, Part::Tail));
        }
    }
    // The invasion stripes, each 24 in (1.54 u): round the fuselage, the aft one 18 in ahead of the
    // tailplane's leading edge, a piece for each taper they cross; and round each wing, upper and
    // lower surfaces, starting 24 in outboard of the nacelle and leaving the outer wing plain.
    const auto fuselage_at = [](float y) {
        if (y >= -4.0f) {
            return section_at(4.3f, {1.5f, -2.35f, 1.93f}, -4.0f, {1.39f, -1.15f, 1.82f}, y);
        }
        if (y >= -9.67f) {
            return section_at(-4.0f, {1.39f, -1.15f, 1.82f}, -9.67f, {0.87f, -0.32f, 1.74f}, y);
        }
        return section_at(-9.67f, {0.87f, -0.32f, 1.74f}, -14.0f, {0.6f, 0.43f, 1.44f}, y);
    };
    constexpr float kStripe = 1.538f;
    for (int i = 0; i < 5; ++i) {
        const Rgb8 colour = i % 2 == 0 ? kUkWhite : kStripeBlack;
        const float front = -2.13f - kStripe * static_cast<float>(i);
        fuselage_band(m, fuselage_at, front, front - kStripe, colour, -4.0f, {-4.0f, -9.67f});
        const float out = 8.9f + kStripe * static_cast<float>(i);
        for (const float side : {-1.0f, 1.0f}) {
            for (const bool top : {true, false}) {
                wing_stripe(m, side, kWing, out, out + kStripe, colour, top);
            }
        }
    }
    hang_engines(m);
    return m;
}

// The Hawker Tempest V (design/planes/tempest5.md), the Series 1 of spring and summer 1944, from
// its reference drawing at 1.3 ft per u: the Typhoon's Sabre and chin radiator 21 in further
// forward behind the four-blade propeller's spinner, the fuel bay between the engine and the
// cockpit, the sliding bubble hood, the thin semi-elliptical wing (flat inboard, rising outboard)
// with its gear up and four long-barrelled Hispano Mk IIs standing out of the leading edges, the
// big tailplane, and the tall fin with its long dorsal fillet. The Day Fighter Scheme, Ocean Grey
// and Dark Green above and Medium Sea Grey underneath, with its June-August 1944 ID marks (owner,
// 2026-12-07): the Sky band ahead of the tail, the invasion stripes round the rear fuselage and the
// wings, and yellow outer leading edges; no national insignia, and the game's red spinner. 31.5 u
// across, 25.9 u long, 7.5 u from the radiator to the fin top.
std::vector<Block> tempest5_model() {
    constexpr RafScheme s = kDayFighter;
    std::vector<Block> m;
    const auto with_belly = [&m](const Block& b) {
        m.push_back(b);
        belly(m, b, kDayFighter.under);
    };
    // The spinner, and the cowling in two tapers, rounding in to the spinner.
    m.push_back(taper_y(11.45f, 0.88f, -0.48f, 1.32f, 12.95f, 0.12f, 0.3f, 0.54f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(10.0f, 1.23f, -0.64f, 1.72f, 11.45f, 0.95f, -0.6f, 1.36f, s.green, Part::Engine));
    m.push_back(
        taper_y(6.65f, 1.37f, -0.68f, 1.9f, 10.0f, 1.23f, -0.64f, 1.72f, s.green, Part::Engine));
    // The chin radiator under the engine, the engine's, and its fairing back to the firewall;
    // camouflage down their sides to halfway, Medium Sea Grey below.
    two_colour(m, 0.0f, 6.65f, {1.37f, -1.85f, -0.68f}, -1.5f, 8.7f, {1.05f, -2.62f, -0.68f}, -1.5f,
               s.green, s.under, Part::Engine);
    two_colour(m, 0.0f, 8.7f, {1.0f, -2.68f, -0.68f}, -1.5f, 11.0f, {0.95f, -2.4f, -0.68f}, -1.5f,
               s.green, s.under, Part::Engine);
    // The fuselage: the fuel bay, the cockpit bay, the fuselage behind it, the rear body and the
    // tail cone.
    with_belly(
        taper_y(4.5f, 1.38f, -1.8f, 1.95f, 6.65f, 1.38f, -1.85f, 1.9f, s.earth, Part::Fuselage));
    with_belly(
        taper_y(0.4f, 1.32f, -1.64f, 1.88f, 4.5f, 1.38f, -1.8f, 1.95f, s.green, Part::Fuselage));
    with_belly(
        taper_y(-2.0f, 1.11f, -1.55f, 1.75f, 0.4f, 1.32f, -1.64f, 1.88f, s.earth, Part::Fuselage));
    with_belly(
        taper_y(-6.0f, 0.73f, -1.22f, 1.47f, -2.0f, 1.11f, -1.55f, 1.75f, s.green, Part::Tail));
    with_belly(
        taper_y(-11.33f, 0.3f, -0.98f, 1.4f, -6.0f, 0.73f, -1.22f, 1.47f, s.earth, Part::Tail));
    // The bubble hood: the windscreen, the hood at its highest over the pilot and its back
    // narrowing to a point on the spine, and the pilot's head.
    m.push_back(taper_y(3.35f, 0.6f, 1.93f, 2.6f, 4.5f, 0.5f, 1.93f, 1.98f, kGlass, Part::Cockpit));
    m.push_back(box(-0.66f, 0.66f, 1.4f, 3.35f, 1.9f, 2.75f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(-0.3f, 0.12f, 1.86f, 1.9f, 1.4f, 0.62f, 1.88f, 2.62f, kGlass, Part::Cockpit));
    m.push_back(box(-0.33f, 0.33f, 1.5f, 2.3f, 1.93f, 2.55f, kLeather, Part::Cockpit));
    // The dorsal fillet along the spine, the fin in three steps to its rounded top, and the
    // rudder's foot under the tail cone.
    fin_steps(m, 0.2f,
              {{{{-8.0f, 1.4f}, {-6.0f, 1.45f}, {-7.0f, 1.8f}, {-8.0f, 2.36f}}},
               {{{-12.94f, 1.4f}, {-8.0f, 1.4f}, {-8.67f, 2.97f}, {-12.8f, 2.97f}}},
               {{{-12.8f, 2.97f}, {-8.67f, 2.97f}, {-9.56f, 4.19f}, {-12.17f, 4.19f}}},
               {{{-12.42f, 3.8f}, {-9.31f, 3.8f}, {-10.3f, 4.8f}, {-11.7f, 4.68f}}},
               {{{-12.45f, -0.6f}, {-11.33f, -1.0f}, {-11.33f, 1.4f}, {-12.94f, 1.4f}}}},
              s.green);
    // The wing: the flat inner panel, the outer panels rising to the tip, and the rounded tip in
    // two steps.
    constexpr std::array<WingStation, 7> kWing{{{1.38f, 0.76f, 7.68f, -1.78f, -0.98f},
                                                {6.0f, 1.21f, 7.65f, -1.73f, -0.91f},
                                                {10.0f, 2.01f, 7.51f, -1.31f, -0.75f},
                                                {13.0f, 3.23f, 7.23f, -1.01f, -0.59f},
                                                {14.8f, 3.85f, 6.9f, -0.62f, -0.36f},
                                                {15.4f, 4.25f, 6.75f, -0.6f, -0.33f},
                                                {15.77f, 5.1f, 6.05f, -0.5f, -0.38f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        // The camouflage: green inboard on the starboard wing, grey on the port, swapping at each
        // panel, with a patch of the other colour across the two inner panels; the tip one colour.
        const Rgb8 inner = side < 0.0f ? s.earth : s.green;
        Rgb8 camo = inner;
        constexpr std::array<std::array<float, 4>, 6> kPatches{{{0.45f, 0.9f, 0.1f, 0.55f},
                                                                {0.15f, 0.55f, 0.45f, 0.85f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f},
                                                                {1.0f, 1.0f, 1.0f, 1.0f}}};
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, s.under);
            if (kPatches[i][0] < 1.0f) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other_of(camo, s));
            }
            camo = i < 3 ? other_of(camo, s) : camo;
        }
        // The exhaust stubs, six a side in one strip, and the root fillet at the trailing edge.
        m.push_back(
            paint(side_box(side, 1.2f, 1.42f, 7.8f, 10.45f, 0.4f, 0.7f, kDark, Part::Engine)));
        m.push_back(plan_block(side,
                               {{{1.3f, -0.5f, -1.78f, -1.2f},
                                 {1.45f, -0.5f, -1.78f, -1.2f},
                                 {2.1f, 0.8f, -1.78f, -1.2f},
                                 {1.3f, 0.8f, -1.78f, -1.2f}}},
                               inner, Part::Fuselage));
        // The Series 1's long Hispano Mk II barrels in their fairings, gun metal, 0.3 u square (as
        // the Hurricane IIc's), standing 0.78 and 0.9 u ahead of the leading edge. The wing's, and
        // gone with it.
        for (const auto& [x, muzzle] :
             {std::array<float, 2>{6.3f, 8.41f}, std::array<float, 2>{7.03f, 8.53f}}) {
            m.push_back(
                side_box(side, x - 0.15f, x + 0.15f, 7.3f, muzzle, -1.45f, -1.15f, kDark, wing));
        }
        // The big tailplane, inner and outer panels and its rounded tip (from inside the outer
        // panel, so on its own it shows at every heading), thinning outward; one colour a side.
        const Rgb8 tail = side < 0.0f ? s.earth : s.green;
        for (const auto& [x0, back0, front0, b0, t0, x1, back1, front1, b1, t1] :
             {std::array<float, 10>{0.5f, -11.33f, -7.57f, 0.6f, 1.1f, 2.6f, -10.89f, -7.85f, 0.68f,
                                    1.02f},
              std::array<float, 10>{2.6f, -10.89f, -7.85f, 0.68f, 1.02f, 4.6f, -10.39f, -8.21f,
                                    0.75f, 0.95f},
              std::array<float, 10>{4.0f, -10.57f, -8.04f, 0.74f, 0.96f, 5.25f, -9.6f, -8.9f, 0.8f,
                                    0.9f}}) {
            m.push_back(plan_block(side,
                                   {{{x0, back0, b0, t0},
                                     {x1, back1, b1, t1},
                                     {x1, front1, b1, t1},
                                     {x0, front0, b0, t0}}},
                                   tail, Part::Tail));
        }
    }
    // The June-August 1944 ID marks (owner, 2026-12-07, look b2): the 18 in Sky band immediately
    // ahead of the tail unit; five 18 in invasion stripes, white, black, white, black, white, round
    // the rear fuselage ahead of it and round each wing, upper and lower surfaces, from 6 in
    // inboard of where the roundel was; and the yellow strip along the outer leading edges, outer
    // cannon to tip, over the stripes. Each band in a piece for each taper it crosses.
    const auto fuselage_at = [](float y) {
        if (y >= -2.0f) {
            return section_at(0.4f, {1.32f, -1.64f, 1.88f}, -2.0f, {1.11f, -1.55f, 1.75f}, y);
        }
        if (y >= -6.0f) {
            return section_at(-2.0f, {1.11f, -1.55f, 1.75f}, -6.0f, {0.73f, -1.22f, 1.47f}, y);
        }
        return section_at(-6.0f, {0.73f, -1.22f, 1.47f}, -11.33f, {0.3f, -0.98f, 1.4f}, y);
    };
    constexpr float kStripe = 1.154f; // 18 in
    fuselage_band(m, fuselage_at, -6.42f, -7.57f, kSky, -2.0f, {-2.0f, -6.0f});
    for (int i = 0; i < 5; ++i) {
        const Rgb8 colour = i % 2 == 0 ? kUkWhite : kStripeBlack;
        const float back = -6.42f + kStripe * static_cast<float>(4 - i); // the last on the band
        fuselage_band(m, fuselage_at, back + kStripe, back, colour, -2.0f, {-2.0f, -6.0f});
        const float in = 2.85f + kStripe * static_cast<float>(i);
        for (const float side : {-1.0f, 1.0f}) {
            for (const bool top : {true, false}) {
                wing_stripe(m, side, kWing, in, in + kStripe, colour, top);
            }
        }
    }
    for (const float side : {-1.0f, 1.0f}) {
        wing_stripe(m, side, kWing, 7.2f, 15.6f, kUkYellow, true, 0.3f, true);
    }
    return m;
}

namespace {

// The Navy's tri-colour of 1943 (design/planes/f6f3.md, Colours): screen estimates of Sea Blue
// (FS 35042, the two matches' mean), Intermediate Blue (FS 35164) and the slightly warm Insignia
// White (FS 37875). No national insignia.
constexpr Rgb8 kNavySeaBlue{58, 64, 72};
constexpr Rgb8 kNavyIntermediateBlue{100, 112, 129};
constexpr Rgb8 kNavyInsigniaWhite{236, 232, 224};

// A body taper in three colours, the Navy's tri-colour: `top` above the upper cut (hi0 at y0, hi1
// at y1), `mid` between it and the lower cut `lo`, and `under` below that. The highest band is the
// outline (as two_colour's upper block); where a section's top is under the upper cut, `mid` runs
// to the top there instead.
void three_colour(std::vector<Block>& m, float y0, Section s0, float hi0, float y1, Section s1,
                  float hi1, float lo, Rgb8 top, Rgb8 mid, Rgb8 under, Part part) {
    const float l0 = std::clamp(lo, s0.bottom, s0.top);
    const float l1 = std::clamp(lo, s1.bottom, s1.top);
    const float h0 = std::clamp(hi0, l0, s0.top);
    const float h1 = std::clamp(hi1, l1, s1.top);
    const bool banded = h0 < s0.top || h1 < s1.top;
    if (banded) {
        m.push_back(section_taper(y0, {s0.half, h0, s0.top}, y1, {s1.half, h1, s1.top}, top, part));
        m.push_back(paint(section_taper(y0, {s0.half, l0, h0}, y1, {s1.half, l1, h1}, mid, part)));
    } else {
        m.push_back(section_taper(y0, {s0.half, l0, s0.top}, y1, {s1.half, l1, s1.top}, mid, part));
    }
    if (l0 > s0.bottom || l1 > s1.bottom) {
        m.push_back(paint(section_taper(y0, {s0.half, s0.bottom, l0}, y1, {s1.half, s1.bottom, l1},
                                        under, part)));
    }
}

// The invasion stripes of June 1944 (design/planes/p47d.md, Colours): five bands, white, black,
// white, black, white, each 18 in; the black an estimate (design/planes/p51b.md).
constexpr Rgb8 kUsStripeBlack{34, 34, 32};
constexpr std::array<Rgb8, 5> kInvasionStripes{kIdWhite, kUsStripeBlack, kIdWhite, kUsStripeBlack,
                                               kIdWhite};
constexpr float kStripeU = 1.154f; // 18 in

// A band of `colour` round a body from y0 back to y1, over its sections there: paint.
Block ring_of(float y0, Section s0, float y1, Section s1, Rgb8 colour, Part part) {
    const auto out = [](Section s) {
        return Section{s.half + kBandProud, s.bottom - kBandBelow, s.top + kBandProud};
    };
    return paint(section_taper(y0, out(s0), y1, out(s1), colour, part));
}

// A chordwise band of `colour` from x0 to x1 out across a wing whose stations are `wing`, over its
// top and round its underside (below its coat), split at the stations: paint, with the wing.
template <std::size_t N>
void wing_band(std::vector<Block>& m, float side, const std::array<WingStation, N>& wing, float x0,
               float x1, Rgb8 colour) {
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const WingStation& a = wing[i];
        const WingStation& b = wing[i + 1];
        const float lo = std::max(x0, a.x);
        const float hi = std::min(x1, b.x);
        if (hi <= lo) {
            continue;
        }
        const WingStation p = station_between(a, b, (lo - a.x) / (b.x - a.x));
        const WingStation q = station_between(a, b, (hi - a.x) / (b.x - a.x));
        for (const bool top : {true, false}) {
            const auto at = [top](const WingStation& s, bool front) {
                const float z = top ? s.top : s.bottom - kBandBelow;
                return PlanPoint{s.x, front ? s.front : s.back, z, z + kCoat};
            };
            m.push_back(
                paint(plan_block(side, {{at(p, false), at(q, false), at(q, true), at(p, true)}},
                                 colour, wing_part(side))));
        }
    }
}

} // namespace

// The Republic P-47D Thunderbolt (design/planes/p47d.md), the razorback D-10/-11 of late 1943,
// from its reference drawing at 1.3 ft per u: the R-2800's big round cowling with the deep chin of
// the oil cooler and intercooler intakes under it, a deep fuselage, the framed sliding hood and the
// razorback spine behind it falling to the fin, the elliptical wing with its four .50s a side
// staggered in the leading edge, the elliptical tailplane, and the rounded fin with the rudder's
// foot under the tail. Olive drab over neutral grey, the grey below the wing root's underside on
// the fuselage and the chin; the US's white ID bands round the nose and across the fin and
// tailplane, and the invasion stripes of June 1944 round the rear fuselage and the wings (owner,
// 2026-12-07), no national insignia; the game's red spinner. 31.4 u across, 27.8 u long, 8.1 u from
// the belly to the fin top.
std::vector<Block> p47d_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kOliveDrab41;
    constexpr Rgb8 kUnder = kNeutralGrey43;
    constexpr float kCut = -1.6f; // grey below the wing root's underside
    // The spinner, the cowling back to the firewall (the cowl flaps in it), the dark engine in the
    // cowl's opening, and the chin under it, grey below the cut.
    m.push_back(taper_y(12.23f, 0.36f, -0.38f, 0.38f, 13.88f, 0.08f, -0.08f, 0.08f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlBack{1.66f, -1.0f, 1.97f};
    constexpr Section kCowlFront{1.45f, -1.0f, 1.3f};
    m.push_back(section_taper(8.24f, kCowlBack, 12.23f, kCowlFront, kTop, Part::Engine));
    m.push_back(paint(box(-1.1f, 1.1f, 12.23f, 12.27f, -0.9f, 1.15f, kDark, Part::Engine)));
    two_colour(m, 0.0f, 8.24f, {1.22f, -2.73f, -1.0f}, kCut, 12.15f, {1.0f, -2.1f, -1.0f}, kCut,
               kTop, kUnder, Part::Engine);
    // The fuselage ahead of the windscreen and under the canopy; the rear body, the tail cone and
    // the tail's end under the rudder, the grey rising aft along them.
    constexpr Section kFwd{1.68f, -2.84f, 2.05f};
    constexpr Section kMidBack{1.58f, -2.5f, 1.77f};
    constexpr Section kRearBack{1.15f, -1.63f, 1.2f};
    constexpr Section kConeBack{0.33f, -0.44f, 1.0f};
    two_colour(m, 0.0f, 4.49f, kFwd, kCut, 8.24f, {1.66f, -2.73f, 1.97f}, kCut, kTop, kUnder,
               Part::Fuselage);
    two_colour(m, 0.0f, -0.6f, kMidBack, kCut, 4.49f, {1.68f, -2.84f, 1.77f}, kCut, kTop, kUnder,
               Part::Fuselage);
    two_colour(m, 0.0f, -6.3f, kRearBack, -0.95f, -0.6f, {1.57f, -2.5f, 1.77f}, kCut, kTop, kUnder,
               Part::Tail);
    two_colour(m, 0.0f, -12.0f, kConeBack, -0.2f, -6.3f, kRearBack, -0.95f, kTop, kUnder,
               Part::Tail);
    m.push_back(taper_y(-13.85f, 0.06f, 0.3f, 1.0f, -12.0f, 0.33f, -0.44f, 1.0f, kTop, Part::Tail));
    // The razorback spine from the hood to the fin.
    m.push_back(taper_y(-8.96f, 0.22f, 1.0f, 1.26f, -0.6f, 0.6f, 1.6f, 2.63f, kTop, Part::Tail));
    // The windscreen, the sliding hood (its sides leaning in to the roof) and the pilot's head.
    m.push_back(bevel(3.41f, 0.82f, 0.42f, 1.77f, 2.8f, 4.49f, 0.6f, 0.5f, 1.77f, 2.05f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.85f, 0.82f, 0.4f, 1.77f, 2.84f, 3.41f, 0.82f, 0.42f, 1.77f, 2.84f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.6f, 0.7f, 0.35f, 1.77f, 2.63f, 0.85f, 0.82f, 0.4f, 1.77f, 2.79f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.3f, 0.3f, 1.3f, 2.2f, 1.77f, 2.7f, kLeather, Part::Cockpit));
    // The fin in steps to its round top (each step overlapping the one under it, so on its own it
    // shows at every heading), its leading edge sloping back from the spine.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-13.88f, 0.9f}, {-8.96f, 1.15f}, {-10.25f, 3.35f}, {-13.47f, 3.35f}}},
          std::array<std::array<float, 2>, 4>{
              {{-13.47f, 3.25f}, {-10.19f, 3.25f}, {-10.96f, 4.48f}, {-12.95f, 4.48f}}},
          std::array<std::array<float, 2>, 4>{
              {{-13.03f, 4.3f}, {-10.84f, 4.3f}, {-11.68f, 5.14f}, {-12.5f, 5.26f}}}}) {
        m.push_back(profile(0.18f, yz, kTop, Part::Tail));
    }
    // The wing: inner, middle and outer panels and the elliptical tip in two, thinning and rising
    // with the dihedral, grey underneath. Its top rises about 4 deg and its underside about 7. The
    // middle panel is in two, so the tear a badly worn wing shows from 0.62 of its span
    // (core/raster.cpp, measured from each block's rearmost edge) starts at its trailing edge.
    constexpr std::array<WingStation, 7> kWing{{{1.2f, 0.18f, 7.25f, -1.75f, -0.82f},
                                                {7.0f, 0.66f, 6.97f, -1.04f, -0.38f},
                                                {9.5f, 1.215f, 6.835f, -0.72f, -0.21f},
                                                {12.0f, 1.77f, 6.7f, -0.4f, -0.04f},
                                                {14.6f, 3.2f, 6.43f, -0.06f, 0.13f},
                                                {15.25f, 3.85f, 6.08f, 0.0f, 0.14f},
                                                {15.68f, 4.7f, 5.4f, 0.04f, 0.14f}}};
    // The elliptical tailplane, inner, outer and tip, 12 in above the thrust line.
    constexpr WingStation kTailRoot{0.3f, -13.31f, -9.05f, 0.63f, 0.91f};
    constexpr WingStation kTailJoint{3.2f, -13.31f, -9.97f, 0.63f, 0.91f};
    constexpr WingStation kTailOut{3.2f, -13.31f, -9.97f, 0.67f, 0.87f};
    constexpr WingStation kTailEnd{5.6f, -12.68f, -10.88f, 0.67f, 0.87f};
    // The tip a little thicker than the real one, so seen edge on it still shows.
    constexpr WingStation kTipRoot{5.2f, -12.79f, -10.73f, 0.66f, 0.88f};
    constexpr WingStation kTip{6.12f, -12.2f, -11.6f, 0.66f, 0.88f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailJoint, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTailOut, kTailEnd, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTipRoot, kTip, kTop, kUnder, Part::Tail);
        // The four .50s' barrels, staggered out of the leading edge: paint, with the wing.
        for (const auto& [x, y] :
             {std::array<float, 2>{6.86f, 8.1f}, std::array<float, 2>{7.28f, 7.75f},
              std::array<float, 2>{7.65f, 7.33f}, std::array<float, 2>{8.06f, 7.05f}}) {
            m.push_back(paint(side_box(side, x - 0.06f, x + 0.06f, 6.8f, y, -0.74f, -0.62f, kDark,
                                       wing_part(side))));
        }
        // The white band fore and aft across each tailplane, 1.2 u wide, centred 33 in in from
        // its tip.
        band_across(m, side, kTailOut, kTailEnd, 3.44f, 4.64f);
    }
    // The US's white ID marks (owner, 2026-12-07, look a+b): the 24 in nose band round the cowl
    // and its chin; the 1.2 u band across the fin and rudder, centred 32 in below the fin top, in
    // two pieces to follow the fin's steps.
    m.push_back(band_round(10.69f, section_at(8.24f, kCowlBack, 12.23f, kCowlFront, 10.69f), 12.25f,
                           kCowlFront, Part::Engine));
    constexpr Section kChinBack{1.22f, -2.73f, -1.0f};
    constexpr Section kChinFront{1.0f, -2.1f, -1.0f};
    m.push_back(band_round(10.69f, section_at(8.24f, kChinBack, 12.15f, kChinFront, 10.69f), 12.17f,
                           kChinFront, Part::Engine));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-13.594f, 2.61f}, {-9.816f, 2.61f}, {-10.25f, 3.35f}, {-13.47f, 3.35f}}},
          std::array<std::array<float, 2>, 4>{
              {{-13.45f, 3.35f}, {-10.253f, 3.35f}, {-10.541f, 3.81f}, {-13.233f, 3.81f}}}}) {
        m.push_back(paint(profile(0.18f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
    // And the invasion stripes of June 1944: round the rear fuselage and its razorback spine from
    // 18 in ahead of the tailplane's root leading edge (y -7.95) forward to y -2.18, and round
    // each wing from x 2.30 to 8.07 (est.: 6 in inboard of where the wing star sat).
    const auto body = [&](float y) {
        return y >= -6.3f ? section_at(-6.3f, kRearBack, -0.6f, {1.57f, -2.5f, 1.77f}, y)
                          : section_at(-12.0f, kConeBack, -6.3f, kRearBack, y);
    };
    const auto spine = [](float y) {
        return section_at(-8.96f, {0.22f, 1.0f, 1.26f}, -0.6f, {0.6f, 1.6f, 2.63f}, y);
    };
    for (std::size_t i = 0; i < kInvasionStripes.size(); ++i) {
        const Rgb8 colour = kInvasionStripes[i];
        const float front = -2.18f - kStripeU * static_cast<float>(i);
        const float back = front - kStripeU;
        m.push_back(ring_of(back, body(back), front, body(front), colour, Part::Tail));
        m.push_back(ring_of(back, spine(back), front, spine(front), colour, Part::Tail));
        const float out = 2.3f + kStripeU * static_cast<float>(i);
        for (const float side : {-1.0f, 1.0f}) {
            wing_band(m, side, kWing, out, out + kStripeU, colour);
        }
    }
    return m;
}

// The Grumman F6F-3 Hellcat (design/planes/f6f3.md), the standard production aircraft of 1943,
// from its reference drawing at 1.3 ft per u, its wings spread and its gear up: the R-2800's big
// round cowling with its deep lower lip behind a small hub, a deep fuselage with the cockpit high
// on its hump and the turtle deck behind it, a long tapering rear body, the low wing with its flat
// centre section and the outer panels' dihedral from the fold, a tall rounded fin with its dorsal
// fillet, and a tailplane low on the tail cone. The Navy's 1943 tri-colour: Sea Blue on top,
// Intermediate Blue on the sides and the fin, Insignia White underneath; the US's white ID bands
// round the nose and across the fin and tailplane (owner, 2026-12-07), no national insignia; the
// game's red spinner on the hub. 32.9 u across, 25.8 u long, 6.5 u from
// the belly to the fin top.
std::vector<Block> f6f3_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kNavySeaBlue;
    constexpr Rgb8 kSide = kNavyIntermediateBlue;
    constexpr Rgb8 kUnder = kNavyInsigniaWhite;
    constexpr float kHigh = 1.2f; // Sea Blue above, Intermediate Blue down to the wing's underside
    constexpr float kLow = -1.6f; // and Insignia White below
    // The hub, the game's red spinner at the F4F-4's 0.7 u; the cowling in two tapers from its lip
    // back, and the dark engine in its opening.
    m.push_back(taper_y(11.23f, 0.35f, -0.35f, 0.35f, 12.89f, 0.15f, -0.15f, 0.15f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlBack{1.91f, -2.55f, 1.97f};
    constexpr Section kCowlMid{1.8f, -2.43f, 1.86f};
    constexpr Section kLip{1.43f, -1.77f, 1.27f};
    three_colour(m, 7.86f, kCowlBack, kHigh, 9.6f, kCowlMid, kHigh, kLow, kTop, kSide, kUnder,
                 Part::Engine);
    three_colour(m, 9.6f, kCowlMid, kHigh, 11.23f, kLip, kHigh, kLow, kTop, kSide, kUnder,
                 Part::Engine);
    m.push_back(paint(box(-1.05f, 1.05f, 11.23f, 11.29f, -1.35f, 0.9f, kDark, Part::Engine)));
    // The fuselage: forward, under the canopy, rear A with the turtle deck on it, rear B, the tail
    // cone and the tail's end under the rudder. Sea Blue on the top, its line falling with the
    // rear body's top.
    constexpr Section kFwd{1.93f, -2.8f, 2.13f};
    constexpr Section kSill{1.87f, -2.83f, 2.13f};
    constexpr Section kRearA{1.75f, -2.83f, 1.9f};
    constexpr Section kRearB{1.36f, -2.71f, 1.6f};
    constexpr Section kCone{0.88f, -2.51f, 0.79f};
    constexpr Section kEnd{0.45f, -2.29f, 0.55f};
    three_colour(m, 4.62f, kFwd, kHigh, 7.86f, kCowlBack, kHigh, kLow, kTop, kSide, kUnder,
                 Part::Fuselage);
    three_colour(m, 1.64f, kSill, kHigh, 4.62f, kFwd, kHigh, kLow, kTop, kSide, kUnder,
                 Part::Fuselage);
    three_colour(m, -2.3f, kRearB, 1.0f, 1.64f, kRearA, kHigh, kLow, kTop, kSide, kUnder,
                 Part::Fuselage);
    three_colour(m, -6.3f, kCone, 0.3f, -2.3f, kRearB, 1.0f, kLow, kTop, kSide, kUnder,
                 Part::Fuselage);
    three_colour(m, -9.3f, kEnd, 0.1f, -6.3f, kCone, 0.3f, kLow, kTop, kSide, kUnder, Part::Tail);
    // The tail's end without a white coat: seen from behind, its end's white showed as a stray
    // pixel under the rudder.
    three_colour(m, -12.6f, {0.15f, -2.1f, -1.4f}, -1.4f, -9.3f, kEnd, kEnd.top, -3.0f, kTop, kSide,
                 kUnder, Part::Tail);
    // The turtle deck behind the canopy, Sea Blue.
    m.push_back(
        taper_y(-2.3f, 0.55f, 1.6f, 1.81f, 1.64f, 0.85f, 1.9f, 2.79f, kTop, Part::Fuselage));
    // The sloping windscreen, the hood (its sides leaning in to the roof) and the pilot's head.
    m.push_back(bevel(3.56f, 0.85f, 0.4f, 2.13f, 2.94f, 4.62f, 0.7f, 0.6f, 2.13f, 2.18f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(2.3f, 0.85f, 0.4f, 2.13f, 3.0f, 3.56f, 0.85f, 0.4f, 2.13f, 2.97f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.64f, 0.85f, 0.45f, 2.13f, 2.79f, 2.3f, 0.85f, 0.4f, 2.13f, 3.0f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 2.3f, 3.1f, 2.13f, 2.85f, kLeather, Part::Cockpit));
    // The fin: its dorsal fillet, then three steps to its rounded top (each overlapping the one
    // under it, so on its own it shows at every heading), the rudder reaching down behind the tail.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-9.9f, 0.55f}, {-8.28f, 0.51f}, {-9.28f, 1.14f}, {-9.9f, 1.95f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.89f, -1.4f}, {-9.3f, 0.0f}, {-9.92f, 2.4f}, {-12.66f, 2.4f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.66f, 2.3f}, {-9.87f, 2.3f}, {-10.39f, 3.2f}, {-12.39f, 3.2f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.5f, 2.95f}, {-10.22f, 2.95f}, {-10.9f, 3.64f}, {-12.0f, 3.64f}}}}) {
        m.push_back(profile(0.22f, yz, kSide, Part::Tail));
    }
    // The wing: the flat centre section to the fold, then the outer panels rising with the
    // dihedral, and the blunt tip in two; Sea Blue on top and Insignia White underneath.
    constexpr std::array<WingStation, 6> kWing{{{1.6f, -0.41f, 7.23f, -1.62f, -0.42f},
                                                {4.6f, 0.08f, 6.99f, -1.6f, -0.45f},
                                                {9.5f, 0.88f, 6.55f, -0.8f, 0.0f},
                                                {14.5f, 1.7f, 6.1f, 0.02f, 0.46f},
                                                {16.22f, 1.98f, 5.94f, 0.28f, 0.6f},
                                                {16.47f, 2.75f, 5.67f, 0.32f, 0.58f}}};
    // The tailplane, its centre and outer panels and the rounded tip (from inside the tailplane,
    // so on its own it shows at every heading).
    constexpr WingStation kTailRoot{0.15f, -12.17f, -8.07f, -0.55f, -0.1f};
    constexpr WingStation kTailMid{3.0f, -12.17f, -8.7f, -0.55f, -0.1f};
    constexpr WingStation kTailEnd{6.4f, -12.17f, -9.67f, -0.55f, -0.1f};
    constexpr WingStation kTipRoot{6.0f, -12.17f, -9.56f, -0.5f, -0.15f};
    constexpr WingStation kTip{7.1f, -11.4f, -10.2f, -0.5f, -0.15f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailMid, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTailMid, kTailEnd, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTipRoot, kTip, kTop, kUnder, Part::Tail);
        // The white band fore and aft across each tailplane, 1.2 u wide, centred 33 in from its
        // tip (from below it vanishes on the Insignia White).
        band_across(m, side, kTailMid, kTailEnd, 4.4f, 5.6f);
    }
    // The US's white ID marks (owner, 2026-12-07, look a): the 24 in nose band from the cowl's lip
    // back; the 1.2 u band across the fin and rudder, centred 26 in below the fin top, over the
    // dorsal fillet's top too, in two pieces to follow the fin's steps.
    m.push_back(band_round(9.69f, section_at(9.6f, kCowlMid, 11.23f, kLip, 9.69f), 11.25f, kLip,
                           Part::Engine));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-12.722f, 1.37f}, {-9.456f, 1.37f}, {-9.92f, 2.4f}, {-12.66f, 2.4f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.63f, 2.4f}, {-9.928f, 2.4f}, {-10.026f, 2.57f}, {-12.579f, 2.57f}}}}) {
        m.push_back(paint(profile(0.22f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
    return m;
}

// The North American P-51B Mustang (design/planes/p51b.md), the P-51B-1/-5 of winter 1943-44,
// from its reference drawing at 1.3 ft per u: the big spinner and the Merlin's slim cowling with
// the six exhaust stubs a side, the framed "birdcage" canopy flush with the razorback spine that
// falls to the fin, the radiator scoop under the belly, the laminar-flow wing with its straight
// leading edge to the root, the flat tailplane, and the fin and rudder with the rudder's base under
// the tail. Olive drab over neutral grey, low on the sides, the scoop grey; the ETO's white bands
// of early 1944 round the nose and across the wings, tailplane and fin (owner, 2026-12-07), no
// national insignia; the game's red spinner. 28.5 u across, 24.8 u long, 7.1 u from the scoop to
// the fin top.
std::vector<Block> p51b_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kOliveDrab41;
    constexpr Rgb8 kUnder = kNeutralGrey43;
    constexpr float kCut = -1.0f;     // grey below, along the fuselage
    constexpr float kChinCut = -1.1f; // and under the chin
    // The spinner, the cowling in three tapers back to the firewall (grey under the chin), and the
    // carburettor intake under the spinner.
    m.push_back(taper_y(10.66f, 0.92f, -0.92f, 0.92f, 12.4f, 0.15f, -0.15f, 0.15f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlAft{1.21f, -1.94f, 1.41f};
    constexpr Section kCowl{1.2f, -1.92f, 1.26f};
    constexpr Section kCowlMid{1.08f, -1.68f, 1.07f};
    constexpr Section kCowlFront{0.9f, -1.13f, 0.92f};
    two_colour(m, 0.0f, 4.6f, kCowlAft, kChinCut, 7.0f, kCowl, kChinCut, kTop, kUnder,
               Part::Engine);
    two_colour(m, 0.0f, 7.0f, kCowl, kChinCut, 9.27f, kCowlMid, kChinCut, kTop, kUnder,
               Part::Engine);
    two_colour(m, 0.0f, 9.27f, kCowlMid, kChinCut, 10.66f, kCowlFront, kChinCut, kTop, kUnder,
               Part::Engine);
    m.push_back(box(-0.42f, 0.42f, 9.4f, 10.62f, -1.4f, -1.05f, kUnder, Part::Engine));
    m.push_back(paint(box(-0.32f, 0.32f, 10.62f, 10.66f, -1.33f, -1.1f, kDark, Part::Engine)));
    // The fuselage from the firewall to behind the canopy, grey low on its sides; the rear body
    // and the tail cone, the grey rising aft.
    constexpr Section kBody{1.21f, -1.94f, 1.23f};
    constexpr Section kBodyBack{1.0f, -1.62f, 1.23f};
    constexpr Section kRear{0.54f, -1.06f, 0.9f};
    constexpr Section kConeEnd{0.2f, -0.46f, 0.5f};
    two_colour(m, 0.0f, -1.6f, kBodyBack, kCut, 4.6f, kBody, kCut, kTop, kUnder, Part::Fuselage);
    two_colour(m, 0.0f, -7.6f, kRear, -0.7f, -1.6f, kBodyBack, kCut, kTop, kUnder, Part::Tail);
    two_colour(m, 0.0f, -11.32f, kConeEnd, -0.25f, -7.6f, kRear, -0.7f, kTop, kUnder, Part::Tail);
    // The razorback: its front behind the canopy, then the spine falling to the fin.
    m.push_back(
        taper_y(-1.6f, 0.5f, 1.23f, 1.87f, -0.33f, 0.6f, 1.23f, 1.97f, kTop, Part::Fuselage));
    m.push_back(taper_y(-7.6f, 0.2f, 0.9f, 1.09f, -1.6f, 0.5f, 1.23f, 1.87f, kTop, Part::Tail));
    // The radiator scoop under the belly, grey: its lip (2.6 in off the belly), the scoop, and its
    // rear to the exit flap, all of it fuselage, as on the P-51D (owner, 2026-12-07).
    m.push_back(
        taper_y(1.4f, 0.98f, -2.83f, -1.85f, 2.5f, 0.98f, -2.55f, -1.89f, kUnder, Part::Fuselage));
    m.push_back(
        taper_y(-1.6f, 0.98f, -2.66f, -1.62f, 1.4f, 0.98f, -2.83f, -1.85f, kUnder, Part::Fuselage));
    m.push_back(
        taper_y(-4.8f, 0.8f, -1.34f, -1.3f, -1.6f, 0.98f, -2.66f, -1.62f, kUnder, Part::Fuselage));
    m.push_back(paint(box(-0.7f, 0.7f, 2.5f, 2.54f, -2.55f, -2.0f, kDark, Part::Fuselage)));
    // The framed canopy: the flat windscreen, the hood with its sides leaning in to the flat roof,
    // and the rear glazing down to the spine; and the pilot's head.
    m.push_back(bevel(3.21f, 0.8f, 0.3f, 1.23f, 2.07f, 3.94f, 0.72f, 0.6f, 1.23f, 1.42f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.98f, 0.8f, 0.3f, 1.23f, 2.09f, 3.21f, 0.8f, 0.3f, 1.23f, 2.09f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.33f, 0.6f, 0.3f, 1.23f, 1.97f, 0.98f, 0.8f, 0.3f, 1.23f, 2.09f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.38f, 0.38f, 0.9f, 1.8f, 1.23f, 1.95f, kLeather, Part::Cockpit));
    // The fin with its leading edge sloping back from the spine, its rounded top over it (so on its
    // own it shows at every heading), and the rudder's base under the tail.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-12.25f, 0.9f}, {-8.36f, 0.95f}, {-9.75f, 3.95f}, {-11.64f, 3.95f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.72f, 3.7f}, {-9.75f, 3.7f}, {-10.2f, 4.27f}, {-11.3f, 4.27f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.3f, 0.9f}, {-10.9f, 0.9f}, {-11.0f, -0.46f}, {-12.1f, -0.1f}}}}) {
        m.push_back(profile(0.17f, yz, kTop, Part::Tail));
    }
    // The wing: inner and outer panels with straight edges, and the rounded tip; grey underneath.
    constexpr std::array<WingStation, 4> kWing{{{1.21f, -0.96f, 5.51f, -1.95f, -0.95f},
                                                {7.0f, 0.1f, 5.07f, -1.25f, -0.58f},
                                                {13.6f, 1.32f, 4.57f, -0.44f, -0.16f},
                                                {14.24f, 2.9f, 4.1f, -0.38f, -0.13f}}};
    // The flat tailplane and its rounded tip (from inside the tailplane, so on its own it shows).
    constexpr WingStation kTailRoot{0.5f, -10.78f, -7.49f, 0.59f, 0.93f};
    constexpr WingStation kTailEnd{4.54f, -10.38f, -8.39f, 0.59f, 0.93f};
    constexpr WingStation kTipRoot{4.1f, -10.42f, -8.29f, 0.62f, 0.9f};
    constexpr WingStation kTip{5.07f, -9.9f, -8.8f, 0.62f, 0.9f};
    for (const float side : {-1.0f, 1.0f}) {
        // The six exhaust stubs; the side glazing below the sill; the fillets at the wing root's
        // leading and trailing edges.
        m.push_back(
            paint(side_box(side, 1.15f, 1.32f, 7.1f, 9.4f, 0.02f, 0.37f, kDark, Part::Engine)));
        m.push_back(paint(plan_block(side,
                                     {{{1.04f, 0.1f, 0.67f, 1.23f},
                                       {1.08f, 0.1f, 0.67f, 1.23f},
                                       {1.2f, 3.6f, 0.67f, 1.23f},
                                       {1.16f, 3.6f, 0.67f, 1.23f}}},
                                     kGlass, Part::Cockpit)));
        m.push_back(plan_block(side,
                               {{{1.1f, 5.0f, -1.95f, -1.2f},
                                 {1.6f, 5.0f, -1.95f, -1.2f},
                                 {1.6f, 5.4f, -1.95f, -1.2f},
                                 {1.1f, 5.86f, -1.95f, -1.2f}}},
                               kTop, Part::Fuselage));
        m.push_back(plan_block(side,
                               {{{0.95f, -1.35f, -1.9f, -1.5f},
                                 {1.6f, -0.96f, -1.9f, -1.5f},
                                 {1.6f, -0.6f, -1.9f, -1.5f},
                                 {0.95f, -0.6f, -1.9f, -1.5f}}},
                               kTop, Part::Fuselage));
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailEnd, kTop, kUnder, Part::Tail);
        plated_panel(m, side, kTipRoot, kTip, kTop, kUnder, Part::Tail);
        // The 15 in white bands fore and aft across each tailplane, halfway out, and chordwise
        // round each inner wing, top and bottom (centred at x 7.0, est.).
        band_across(m, side, kTailRoot, kTailEnd, 2.28f, 3.24f);
        wing_band(m, side, kWing, 6.5f, 7.46f, kIdWhite);
    }
    // The ETO's white recognition bands of January to April 1944 (owner, 2026-12-07, look b): the
    // 12 in nose band behind the spinner, round the cowling and over the carburettor intake; the
    // 12 in band across the fin and rudder, halfway up.
    m.push_back(band_round(9.89f, section_at(9.27f, kCowlMid, 10.66f, kCowlFront, 9.89f), 10.68f,
                           kCowlFront, Part::Engine));
    m.push_back(paint(box(-0.46f, 0.46f, 9.89f, 10.64f, -1.48f, -1.01f, kIdWhite, Part::Engine)));
    const auto leading = [](float z) { return -8.36f - 1.39f * (z - 0.95f) / 3.0f; };
    const auto trailing = [](float z) { return -12.25f + 0.61f * (z - 0.9f) / 3.05f; };
    constexpr float kFinBand0 = 2.31f;
    constexpr float kFinBand1 = 3.08f;
    m.push_back(paint(profile(0.17f + kBandProud,
                              {{{trailing(kFinBand0), kFinBand0},
                                {leading(kFinBand0), kFinBand0},
                                {leading(kFinBand1), kFinBand1},
                                {trailing(kFinBand1), kFinBand1}}},
                              kIdWhite, Part::Tail)));
    return m;
}

namespace {

// A Navy scheme (design/planes/f4u1d.md, Colours): the top, the sides and fin, the undersides, and
// the outer wing panels' undersides (on the Corsair, outboard of the fold).
struct NavyScheme {
    Rgb8 top;
    Rgb8 side;
    Rgb8 under;
    Rgb8 outer_under;
};
// Glossy Sea Blue overall (ANA 623, FS 15042), the Navy's fighters from 1944 (owner, 2026-12-07,
// picked from the paint pictures): a screen estimate between the measured chip and a paint maker's
// match, reading as a dark navy blue.
constexpr Rgb8 kGlossySeaBlue{30, 42, 62};
constexpr NavyScheme kGlossySeaBlueOverall{kGlossySeaBlue, kGlossySeaBlue, kGlossySeaBlue,
                                           kGlossySeaBlue};

// A body section with sloped sides: its half-width along its underside and along its top, its
// underside and its top (as bevel takes them).
struct Slope {
    float lo = 0.0f;
    float hi = 0.0f;
    float bottom = 0.0f;
    float top = 0.0f;
};

// A sloped section's half-width at height z.
float slope_half(Slope s, float z) {
    return s.lo + (s.hi - s.lo) * (z - s.bottom) / (s.top - s.bottom);
}

// A coat of `colour` over a sloped slice from a at y0 to b at y1, between heights z0 and z1 (each
// kept within the section there), a hair proud of it: paint. Nothing where it would be empty.
void slope_coat(std::vector<Block>& m, float y0, Slope a, float y1, Slope b, float z0, float z1,
                Rgb8 colour, Part part) {
    constexpr float kProud = 0.02f;
    const float a0 = std::clamp(z0, a.bottom, a.top);
    const float a1 = std::clamp(z1, a.bottom, a.top);
    const float b0 = std::clamp(z0, b.bottom, b.top);
    const float b1 = std::clamp(z1, b.bottom, b.top);
    if (a1 - a0 < 0.01f && b1 - b0 < 0.01f) {
        return;
    }
    m.push_back(paint(bevel(y0, slope_half(a, a0) + kProud, slope_half(a, a1) + kProud, a0 - kProud,
                            a1 + kProud, y1, slope_half(b, b0) + kProud, slope_half(b, b1) + kProud,
                            b0 - kProud, b1 + kProud, colour, part)));
}

// A Navy body slice from a at y0 to b at y1 in the scheme's side colour, the outline; with the top
// colour above `high` and the under colour below `low` as coats a hair proud of it, where the
// scheme has them (Glossy Sea Blue overall has none).
void navy_body(std::vector<Block>& m, float y0, Slope a, float y1, Slope b, float high, float low,
               const NavyScheme& s, Part part) {
    m.push_back(
        bevel(y0, a.lo, a.hi, a.bottom, a.top, y1, b.lo, b.hi, b.bottom, b.top, s.side, part));
    if (s.top != s.side) {
        slope_coat(m, y0, a, y1, b, high, 100.0f, s.top, part);
    }
    if (s.under != s.side) {
        slope_coat(m, y0, a, y1, b, -100.0f, low, s.under, part);
    }
}

// The Corsair in a Navy scheme (design/planes/f4u1d.md): the model is the same in either.
std::vector<Block> corsair_build(const NavyScheme& s) {
    std::vector<Block> m;
    constexpr float kHigh = 1.0f; // the tri-colour's Sea Blue above, est.
    constexpr float kLow = -1.2f; // and Insignia White below, est.
    // The hub, the game's red spinner at the F4F-4's 0.7 u; the cowling from the cowl flaps to its
    // lip, and the dark engine in its opening.
    m.push_back(taper_y(11.25f, 0.35f, -0.35f, 0.35f, 12.82f, 0.15f, -0.15f, 0.15f, kSpinnerColour,
                        Part::Engine));
    constexpr Slope kCowlBack{1.86f, 1.86f, -1.84f, 1.85f};
    constexpr Slope kCowlMid{1.8f, 1.8f, -1.8f, 1.79f};
    constexpr Slope kLip{1.45f, 1.45f, -1.5f, 1.5f};
    navy_body(m, 8.43f, kCowlBack, 10.5f, kCowlMid, kHigh, kLow, s, Part::Engine);
    navy_body(m, 10.5f, kCowlMid, 11.25f, kLip, kHigh, kLow, s, Part::Engine);
    m.push_back(paint(box(-1.05f, 1.05f, 11.25f, 11.31f, -1.05f, 1.05f, kDark, Part::Engine)));
    // The fuselage: forward to the windscreen, under the hood (its top at the sill), the rear
    // fuselage with its high turtle deck, the rear body and the tail cone (the hook's stinger).
    constexpr Slope kWindscreen{1.75f, 1.45f, -1.72f, 2.22f};
    constexpr Slope kSill{1.75f, 1.45f, -1.72f, 2.0f};
    constexpr Slope kHoodBack{1.58f, 1.3f, -1.66f, 2.0f};
    constexpr Slope kDeck{1.58f, 0.85f, -1.66f, 3.05f};
    constexpr Slope kFinFront{1.01f, 0.55f, -0.9f, 2.1f};
    constexpr Slope kRearBody{0.5f, 0.3f, -0.14f, 1.8f};
    navy_body(m, 2.72f, kWindscreen, 8.43f, {1.86f, 1.6f, -1.84f, 1.85f}, kHigh, kLow, s,
              Part::Fuselage);
    navy_body(m, -0.51f, kHoodBack, 2.72f, kSill, kHigh, kLow, s, Part::Fuselage);
    navy_body(m, -6.73f, kFinFront, -0.51f, kDeck, kHigh, kLow, s, Part::Fuselage);
    navy_body(m, -10.7f, kRearBody, -6.73f, kFinFront, kHigh, kLow, s, Part::Tail);
    navy_body(m, -12.82f, {0.2f, 0.2f, 0.4f, 0.95f}, -10.7f, kRearBody, kHigh, kLow, s, Part::Tail);
    // The -1D's raised, frameless blown hood: the windscreen, the hood to its top and its back down
    // to the turtle deck; and the pilot's head.
    m.push_back(bevel(1.25f, 1.06f, 0.6f, 2.0f, 3.08f, 2.72f, 0.6f, 0.3f, 2.0f, 2.22f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.3f, 1.06f, 0.62f, 2.0f, 3.25f, 1.25f, 1.06f, 0.6f, 2.0f, 3.08f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.51f, 0.69f, 0.45f, 2.0f, 3.05f, 0.3f, 1.06f, 0.62f, 2.0f, 3.25f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 0.0f, 1.0f, 2.0f, 2.95f, kLeather, Part::Cockpit));
    // The fin and rudder in three steps to the round top (each overlapping the one under it, so on
    // its own it shows at every heading), its leading edge sloping back from the turtle deck.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-10.95f, 1.5f}, {-6.6f, 1.95f}, {-7.13f, 3.4f}, {-10.6f, 3.4f}}},
          std::array<std::array<float, 2>, 4>{
              {{-10.62f, 3.3f}, {-7.1f, 3.3f}, {-7.62f, 4.9f}, {-10.29f, 4.9f}}},
          std::array<std::array<float, 2>, 4>{
              {{-10.42f, 4.7f}, {-7.55f, 4.7f}, {-8.63f, 6.03f}, {-9.9f, 5.4f}}}}) {
        m.push_back(profile(0.15f, yz, s.side, Part::Tail));
    }
    // The inverted gull wing: the root and inner panels falling about 22 degrees to the crank, the
    // outer panels rising about 8.5 degrees, and the rounded tip in two. The undersides inboard of
    // the fold in the under colour, outboard of it in the outer panels' own.
    constexpr std::array<WingStation, 8> kWing{{{1.72f, 0.52f, 7.15f, -1.86f, -0.3f},
                                                {3.2f, 0.52f, 7.29f, -2.29f, -1.04f},
                                                {4.7f, 0.52f, 7.29f, -2.49f, -1.44f},
                                                {8.0f, 0.8f, 7.1f, -1.94f, -1.06f},
                                                {11.5f, 1.33f, 6.86f, -1.33f, -0.62f},
                                                {14.5f, 2.33f, 6.62f, -0.76f, -0.26f},
                                                {15.18f, 3.07f, 6.28f, -0.5f, -0.23f},
                                                {15.76f, 4.5f, 5.45f, -0.32f, -0.18f}}};
    // The flat tailplane and its rounded tip (from inside the tailplane, so on its own it shows).
    constexpr WingStation kTailRoot{0.3f, -12.24f, -8.71f, 0.95f, 1.3f};
    constexpr WingStation kTailEnd{5.22f, -11.67f, -9.49f, 0.95f, 1.3f};
    constexpr WingStation kTipRoot{4.9f, -11.7f, -9.43f, 0.98f, 1.27f};
    constexpr WingStation kTip{6.41f, -10.95f, -10.25f, 0.98f, 1.27f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], s.top, i < 2 ? s.under : s.outer_under,
                         wing_part(side));
        }
        // The centre-section pylons, built in and capped when empty.
        m.push_back(paint(
            side_box(side, 1.8f, 2.05f, 3.6f, 6.4f, -2.45f, -1.88f, s.under, wing_part(side))));
        plated_panel(m, side, kTailRoot, kTailEnd, s.top, s.under, Part::Tail);
        plated_panel(m, side, kTipRoot, kTip, s.top, s.under, Part::Tail);
    }
    return m;
}

} // namespace

// The Vought F4U-1D Corsair (design/planes/f4u1d.md), the standard production aircraft of 1944-45,
// from its reference drawing at 1.3 ft per u, its wings spread and its gear up: the R-2800's big
// round cowling behind a small hub, the long nose with the cockpit far aft, the -1D's raised
// frameless blown hood on its high turtle deck, the inverted gull wing falling to its crank and
// rising to rounded tips, the capped centre-section pylons under the roots, the round-topped fin
// and the elliptical tailplane. Glossy Sea Blue overall with no marks (owner, 2026-12-07; the Navy
// had no recognition marks in 1944), no national insignia; the game's red spinner on the hub. 31.5
// u across, 25.6 u long, 8.5 u from the crank's underside to the fin top.
std::vector<Block> f4u1d_model() {
    return corsair_build(kGlossySeaBlueOverall);
}

namespace {

// The P-51D's rear fuselage section at y: the fuselage ahead of y -2.10, the rear body, the tail
// cone.
Section p51d_body(float y) {
    constexpr Section kBody{1.21f, -1.92f, 1.45f};
    constexpr Section kBodyBack{0.97f, -1.85f, 1.54f};
    constexpr Section kRear{0.54f, -1.02f, 1.55f};
    if (y >= -2.1f) {
        return section_at(-2.1f, kBodyBack, 5.0f, kBody, y);
    }
    if (y >= -7.5f) {
        return section_at(-7.5f, kRear, -2.1f, kBodyBack, y);
    }
    return section_at(-10.5f, {0.24f, -0.49f, 1.3f}, -7.5f, kRear, y);
}

// The P-51D's radiator scoop section at y, its middle (y -1.90 to 0.25) or its rear fairing (y
// -4.40 to -1.90); false where it has none.
bool p51d_scoop(float y, Section& out) {
    if (y >= -1.9f && y <= 0.25f) {
        out = section_at(-1.9f, {0.8f, -2.43f, -1.85f}, 0.25f, {0.8f, -2.8f, -1.85f}, y);
        return true;
    }
    if (y >= -4.4f && y < -1.9f) {
        out = section_at(-4.4f, {0.55f, -1.5f, -1.48f}, -1.9f, {0.8f, -2.43f, -1.85f}, y);
        return true;
    }
    return false;
}

// The invasion stripes of June 1944 round the P-51D's rear fuselage and the scoop under it, from y
// -1.80 back to -7.57: five 18 in bands, each in pieces split at the body's and the scoop's joints
// so each follows its taper. The order's spacing (18 in ahead of the tailplane) doesn't fit the
// Mustang, so they sit behind the wing and end just ahead of the tailplane, as on the real planes.
void p51d_stripes(std::vector<Block>& m) {
    for (std::size_t i = 0; i < kInvasionStripes.size(); ++i) {
        const Rgb8 colour = kInvasionStripes[i];
        const float front = -1.8f - kStripeU * static_cast<float>(i);
        const float back = front - kStripeU;
        std::array<float, 6> cuts{back, front, -2.1f, -7.5f, -4.4f, -1.9f};
        std::sort(cuts.begin(), cuts.end());
        for (std::size_t c = 0; c + 1 < cuts.size(); ++c) {
            const float y0 = std::max(cuts[c], back);
            const float y1 = std::min(cuts[c + 1], front);
            if (y1 - y0 < 0.01f) {
                continue;
            }
            const Part part = 0.5f * (y0 + y1) >= -2.1f ? Part::Fuselage : Part::Tail;
            m.push_back(ring_of(y0, p51d_body(y0), y1, p51d_body(y1), colour, part));
            Section s0;
            Section s1;
            if (p51d_scoop(y0, s0) && p51d_scoop(y1, s1)) {
                m.push_back(ring_of(y0, s0, y1, s1, colour, Part::Fuselage));
            }
        }
    }
}

} // namespace

// The North American P-51D Mustang (design/planes/p51d.md), the D-15/-20 of late 1944, from its
// reference drawing at 1.3 ft per u: the big spinner and the Merlin's slim cowling with the chin
// intake and the six exhaust stubs a side, the frameless bubble canopy on the cut-down rear body,
// the dorsal fin fillet running up into the fin, the radiator scoop under the belly, the wing with
// the kink in its leading edge at the root, and the flat tailplane. Natural metal with the olive
// drab anti-glare panel on the top of the cowling ahead of the windscreen, and the invasion stripes
// of June 1944 round the rear fuselage and the wings (owner, 2026-12-07), no national insignia; the
// game's red spinner. 28.5 u across, 24.8 u long, 7.2 u from the scoop to the fin top.
std::vector<Block> p51d_model() {
    std::vector<Block> m;
    constexpr Rgb8 kMetal = kSilver;
    constexpr Rgb8 kGlare = kOliveDrab41;
    constexpr float kGlareFoot = 0.55f; // the anti-glare panel down to just above the exhausts
    // The spinner; the cowling in two tapers and the nose ring, the chin intake's dark face where
    // the cowl steps in to the ring.
    m.push_back(taper_y(10.72f, 0.9f, -0.91f, 0.9f, 12.41f, 0.15f, -0.15f, 0.15f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlRear{1.21f, -1.92f, 1.45f};
    constexpr Section kCowlMid{1.08f, -1.74f, 1.21f};
    constexpr Section kCowlFront{0.96f, -1.48f, 1.02f};
    constexpr Section kRingBack{0.96f, -1.1f, 1.02f};
    constexpr Section kRingFront{0.9f, -0.98f, 0.98f};
    m.push_back(section_taper(5.0f, kCowlRear, 8.5f, kCowlMid, kMetal, Part::Engine));
    m.push_back(section_taper(8.5f, kCowlMid, 10.25f, kCowlFront, kMetal, Part::Engine));
    m.push_back(section_taper(10.25f, kRingBack, 10.72f, kRingFront, kMetal, Part::Engine));
    m.push_back(paint(box(-0.4f, 0.4f, 10.25f, 10.29f, -1.46f, -1.12f, kDark, Part::Engine)));
    // The fuselage from the firewall to behind the canopy, the rear body and the tail cone.
    constexpr Section kBody{1.21f, -1.92f, 1.45f};
    constexpr Section kBodyBack{0.97f, -1.85f, 1.54f};
    constexpr Section kRear{0.54f, -1.02f, 1.55f};
    m.push_back(section_taper(-2.1f, kBodyBack, 5.0f, kBody, kMetal, Part::Fuselage));
    m.push_back(section_taper(-7.5f, kRear, -2.1f, kBodyBack, kMetal, Part::Tail));
    m.push_back(section_taper(-10.5f, {0.24f, -0.49f, 1.3f}, -7.5f, kRear, kMetal, Part::Tail));
    // The olive drab anti-glare panel over the top of the cowling and the fuselage ahead of the
    // windscreen, a hair proud of them: paint.
    const Section windscreen_base = section_at(-2.1f, kBodyBack, 5.0f, kBody, 3.95f);
    const std::array<std::pair<float, Section>, 5> glare{{{3.95f, windscreen_base},
                                                          {5.0f, kCowlRear},
                                                          {8.5f, kCowlMid},
                                                          {10.25f, kCowlFront},
                                                          {10.74f, kRingFront}}};
    for (std::size_t i = 0; i + 1 < glare.size(); ++i) {
        // The nose ring steps in from the cowl's front: its back section is the ring's own. The
        // panel behind the firewall (y 5.0) is the fuselage's.
        const Section a = i == 3 ? kRingBack : glare[i].second;
        const Section b = glare[i + 1].second;
        m.push_back(paint(
            section_taper(glare[i].first, {a.half + kBandProud, kGlareFoot, a.top + kBandProud},
                          glare[i + 1].first, {b.half + kBandProud, kGlareFoot, b.top + kBandProud},
                          kGlare, i == 0 ? Part::Fuselage : Part::Engine)));
    }
    // The radiator scoop under the belly: its front with the lip, the middle, and its rear fairing
    // out under the rear body; the dark intake.
    m.push_back(
        taper_y(0.25f, 0.8f, -2.8f, -1.85f, 2.49f, 0.8f, -2.6f, -1.85f, kMetal, Part::Fuselage));
    m.push_back(
        taper_y(-1.9f, 0.8f, -2.43f, -1.85f, 0.25f, 0.8f, -2.8f, -1.85f, kMetal, Part::Fuselage));
    m.push_back(
        taper_y(-4.4f, 0.55f, -1.5f, -1.48f, -1.9f, 0.8f, -2.43f, -1.85f, kMetal, Part::Fuselage));
    m.push_back(paint(box(-0.7f, 0.7f, 2.49f, 2.53f, -2.55f, -2.0f, kDark, Part::Fuselage)));
    // The flat windscreen, the bubble hood (its sides curving in to the top) sliding back to the
    // spine, and the pilot's head.
    m.push_back(bevel(2.8f, 0.85f, 0.5f, 1.46f, 2.18f, 3.95f, 0.62f, 0.55f, 1.46f, 1.5f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.0f, 0.94f, 0.62f, 1.46f, 2.33f, 2.8f, 0.88f, 0.55f, 1.46f, 2.2f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.0f, 0.92f, 0.6f, 1.46f, 2.17f, 1.0f, 0.94f, 0.62f, 1.46f, 2.33f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-2.1f, 0.3f, 0.2f, 1.5f, 1.56f, 0.0f, 0.92f, 0.6f, 1.46f, 2.17f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 0.4f, 1.3f, 1.46f, 2.18f, kLeather, Part::Cockpit));
    // The dorsal fin fillet up the spine into the fin's leading edge, the fin and rudder with the
    // rounded top, and the rudder's base under the tail cone.
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-9.4f, 1.35f}, {-6.8f, 1.45f}, {-8.67f, 1.82f}, {-9.27f, 2.9f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.25f, 1.3f}, {-8.67f, 1.45f}, {-10.05f, 4.36f}, {-11.6f, 4.36f}}},
          std::array<std::array<float, 2>, 4>{
              {{-12.41f, 0.2f}, {-10.5f, -0.49f}, {-10.5f, 1.4f}, {-12.35f, 1.4f}}}}) {
        m.push_back(profile(0.14f, yz, kMetal, Part::Tail));
    }
    // The wing: the root with the kink in its leading edge, the middle and outer panels, and the
    // rounded tip in two. The straight middle is in three, so the tear a badly worn wing shows from
    // 0.62 of its span (core/raster.cpp, measured from each block's rearmost edge) starts at its
    // trailing edge.
    constexpr std::array<WingStation, 8> kWing{{{1.21f, -1.1f, 5.95f, -1.92f, -0.62f},
                                                {1.67f, -0.97f, 5.61f, -1.81f, -0.62f},
                                                {3.0f, -0.71f, 5.33f, -1.5f, -0.6f},
                                                {7.2f, 0.084f, 5.025f, -0.996f, -0.302f},
                                                {8.8f, 0.387f, 4.909f, -0.804f, -0.189f},
                                                {13.75f, 1.32f, 4.55f, -0.2f, 0.15f},
                                                {13.9f, 1.97f, 4.47f, -0.18f, 0.13f},
                                                {14.24f, 3.0f, 4.1f, -0.08f, 0.08f}}};
    // The flat tailplane and its rounded tip (from inside the tailplane, so on its own it shows).
    constexpr WingStation kTailRoot{0.7f, -10.84f, -7.69f, 0.62f, 0.98f};
    constexpr WingStation kTailEnd{4.65f, -10.44f, -8.5f, 0.7f, 0.9f};
    constexpr WingStation kTipRoot{4.2f, -10.49f, -8.41f, 0.7f, 0.9f};
    constexpr WingStation kTip{5.07f, -9.6f, -8.85f, 0.72f, 0.88f};
    for (const float side : {-1.0f, 1.0f}) {
        // The six exhaust stubs, and the fillet at the wing root's trailing edge.
        m.push_back(
            paint(side_box(side, 1.1f, 1.31f, 6.95f, 9.2f, 0.12f, 0.45f, kDark, Part::Engine)));
        m.push_back(plan_block(side,
                               {{{0.95f, -1.8f, -1.88f, -1.35f},
                                 {1.6f, -1.1f, -1.88f, -1.35f},
                                 {1.6f, -1.0f, -1.88f, -1.35f},
                                 {0.95f, -1.0f, -1.88f, -1.35f}}},
                               kMetal, Part::Fuselage));
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kMetal, kMetal, wing_part(side));
        }
        plated_panel(m, side, kTailRoot, kTailEnd, kMetal, kMetal, Part::Tail);
        plated_panel(m, side, kTipRoot, kTip, kMetal, kMetal, Part::Tail);
        // The invasion stripes round each wing, top and bottom, from x 2.30 to 8.07 (est.: 6 in
        // inboard of where the wing star sat).
        for (std::size_t i = 0; i < kInvasionStripes.size(); ++i) {
            const float out = 2.3f + kStripeU * static_cast<float>(i);
            wing_band(m, side, kWing, out, out + kStripeU, kInvasionStripes[i]);
        }
    }
    // The invasion stripes of June 1944 (owner, 2026-12-07, look b2) round the rear fuselage.
    p51d_stripes(m);
    return m;
}

namespace {

// The pre-war US fighters redone from their reference drawings (#183, #185, #187): helpers.

// A round cowling from radius r0 at y0 to r1 at y1 about the thrust line z = `at`, an octagon seen
// from ahead: the middle band the structure, its chamfered top and bottom paint, so the damage
// wireframe sees one block.
void round_nose(std::vector<Block>& m, float y0, float r0, float y1, float r1, float at,
                Rgb8 colour) {
    constexpr float kFlat = 0.414f; // a regular octagon's half-side, as a share of its radius
    m.push_back(taper_y(y0, r0, at - r0 * kFlat, at + r0 * kFlat, y1, r1, at - r1 * kFlat,
                        at + r1 * kFlat, colour, Part::Engine));
    m.push_back(paint(bevel(y0, r0 * kFlat, r0, at - r0, at - r0 * kFlat, y1, r1 * kFlat, r1,
                            at - r1, at - r1 * kFlat, colour, Part::Engine)));
    m.push_back(paint(bevel(y0, r0, r0 * kFlat, at + r0 * kFlat, at + r0, y1, r1, r1 * kFlat,
                            at + r1 * kFlat, at + r1, colour, Part::Engine)));
}

// A wing or tailplane piece from station a to b on `side` (-1 the left), one colour all round.
Block plain_panel(float side, const WingStation& a, const WingStation& b, Rgb8 colour, Part part) {
    return plan_block(side,
                      {{{a.x, a.back, a.bottom, a.top},
                        {b.x, b.back, b.bottom, b.top},
                        {b.x, b.front, b.bottom, b.top},
                        {a.x, a.front, a.bottom, a.top}}},
                      colour, part);
}

// A blade between x a and b (either order) with a four-cornered side profile.
Block side_blade(float a, float b, const Profile& yz, Rgb8 colour, Part part) {
    return side_profile(std::min(a, b), std::max(a, b), yz, colour, part);
}

} // namespace

// The Boeing P-26A "Peashooter" of 1934 (design/planes/p26a.md), from its reference drawing at 1.3
// ft per u, traced from the NACA's three-view: the R-1340 in a Townend ring, the deep fuselage with
// the raised headrest behind the open cockpit, the wire-braced low wing straight out to its
// elliptical tips, the trousered gear with its wheel pants, the swept tailplane and the round
// rudder. Olive drab, chrome yellow wings and tail, no markings; the game's red spinner (the real
// one had a bare hub). 21.5 u across, 18.15 u long, 7.25 u from the wheels to the fin top.
std::vector<Block> fighter_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kArmyOlive;
    constexpr Rgb8 kWings = kArmyYellow;
    constexpr float kThrust = 0.25f;
    // The spinner, the Townend ring and the engine's dark face in it.
    m.push_back(taper_y(8.16f, 0.45f, kThrust - 0.45f, kThrust + 0.45f, 9.075f, 0.12f,
                        kThrust - 0.12f, kThrust + 0.12f, kSpinnerColour, Part::Engine));
    round_nose(m, 7.2f, 1.5f, 8.05f, 1.55f, kThrust, kArmyOliveDark);
    m.push_back(box(-1.05f, 1.05f, 8.05f, 8.16f, kThrust - 1.05f, kThrust + 1.05f, kEngineFace,
                    Part::Engine));
    // The fuselage: behind the ring to the gun deck, the cockpit, the waist, the rear body and the
    // tail cone; the raised headrest (8 in higher from 1934).
    constexpr Section kNose{1.12f, -1.02f, 1.39f};    // y 7.2
    constexpr Section kGuns{1.33f, -1.12f, 1.92f};    // y 4.8
    constexpr Section kCockpit{1.30f, -1.25f, 1.75f}; // y 2.4
    constexpr Section kWaist{1.05f, -0.98f, 1.62f};   // y -1.0
    constexpr Section kEnd{0.08f, 0.0f, 0.6f};        // y -9.0 (y -5.6: 0.40, -0.45, 0.98)
    m.push_back(section_taper(4.8f, kGuns, 7.2f, kNose, kBody, Part::Fuselage));
    m.push_back(section_taper(2.4f, kCockpit, 4.8f, kGuns, kBody, Part::Fuselage));
    m.push_back(section_taper(-1.0f, kWaist, 2.4f, kCockpit, kBody, Part::Fuselage));
    m.push_back(section_taper(-9.0f, kEnd, -1.0f, kWaist, kBody, Part::Tail));
    m.push_back(
        taper_y(-0.6f, 0.25f, 1.6f, 1.78f, 2.4f, 0.45f, 1.7f, 2.95f, kBody, Part::Fuselage));
    // The pilot's head (the windscreen ahead of it is under a pixel at every size, so it's left
    // off).
    m.push_back(box(-0.4f, 0.4f, 2.55f, 3.35f, 1.7f, 2.6f, kLeather, Part::Cockpit));
    // The fin, and the rudder in two pieces to its round back.
    m.push_back(profile(0.2f, {{{-7.62f, 0.7f}, {-5.6f, 0.9f}, {-7.4f, 3.2f}, {-7.62f, 3.46f}}},
                        kWings, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-9.075f, 1.92f}, {-7.62f, 1.92f}, {-7.62f, 3.46f}, {-8.83f, 2.92f}}},
                        kWings, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-8.63f, -0.15f}, {-7.62f, -0.48f}, {-7.62f, 1.92f}, {-9.075f, 1.92f}}},
                        kWings, Part::Tail));
    m.push_back(paint(box(-0.12f, 0.12f, -6.85f, -6.39f, -0.91f, -0.3f, kDark, Part::Tail)));
    // The wing, straight to x 7.52 and then its elliptical tip, rising about 3 degrees; the
    // tailplane with its swept leading edge, the tip from inside it so it shows on its own.
    constexpr std::array<WingStation, 4> kWing{{{1.25f, 1.17f, 5.79f, -0.69f, 0.05f},
                                                {7.52f, 1.24f, 5.79f, -0.38f, 0.2f},
                                                {9.85f, 2.76f, 5.09f, -0.2f, 0.27f},
                                                {10.75f, 3.85f, 4.2f, -0.06f, 0.26f}}};
    constexpr WingStation kTailRoot{0.3f, -8.2f, -5.23f, 0.3f, 0.48f};
    constexpr WingStation kTailTip{3.65f, -7.3f, -6.95f, 0.33f, 0.45f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kWings, wing_part(side)));
        }
        m.push_back(plain_panel(side, kTailRoot, kTailTip, kWings, Part::Tail));
        // The gear: the trouser fairing down from the wing into the wheel pant, the wheel inside.
        m.push_back(side_blade(side * 1.6f, side * 2.4f,
                               {{{4.8f, -3.6f}, {6.3f, -3.79f}, {6.0f, -0.6f}, {2.9f, -0.6f}}},
                               kBody, Part::Fuselage));
    }
    return m;
}

// The Boeing P-12E of 1931 (design/planes/p12e.md), from its reference drawing at 1.3 ft per u:
// the Wasp in a Townend ring, the semi-monocoque fuselage with the Panama headrest behind the open
// cockpit, the flat upper wing well ahead of the shorter lower one, both with round tips and joined
// by an N strut a side, the cabane, the spreader-bar gear, the big round rudder and the tail skid.
// Olive drab with its struts and gear, chrome yellow wings and tail, no markings; the game's red
// spinner (the real one had a bare hub). 23.1 u across, 15.6 u long, 7.6 u from the wheels to the
// fin top.
std::vector<Block> p12_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kArmyOlive;
    constexpr Rgb8 kWings = kArmyYellow;
    constexpr float kThrust = 0.2f;
    // The spinner, the Townend ring and the engine's face.
    m.push_back(taper_y(6.59f, 0.4f, kThrust - 0.4f, kThrust + 0.4f, 7.24f, 0.12f, kThrust - 0.12f,
                        kThrust + 0.12f, kSpinnerColour, Part::Engine));
    round_nose(m, 5.83f, 1.55f, 6.48f, 1.6f, kThrust, kArmyOliveDark);
    m.push_back(box(-1.05f, 1.05f, 6.48f, 6.59f, kThrust - 1.05f, kThrust + 1.05f, kEngineFace,
                    Part::Engine));
    // The fuselage: behind the ring to the deepest belly, on to the windscreen, the cockpit, the
    // rear body and the tail cone; the Panama headrest that held the life raft.
    constexpr Section kRing{1.05f, -1.44f, 1.67f};      // y 5.83
    constexpr Section kBelly{1.05f, -1.9f, 1.84f};      // y 2.85
    constexpr Section kScreen{1.05f, -1.69f, 2.01f};    // y 0.28
    constexpr Section kSeatFront{1.05f, -1.69f, 1.46f}; // y 0.28, the cockpit's rim
    constexpr Section kSeatBack{1.0f, -1.2f, 1.46f};    // y -1.36
    constexpr Section kRearFront{1.0f, -1.2f, 1.92f};   // y -1.36
    constexpr Section kEnd{0.1f, -0.3f, 1.1f};          // y -7.9 (y -5.4: 0.4, -0.5, 1.5)
    m.push_back(section_taper(2.85f, kBelly, 5.83f, kRing, kBody, Part::Fuselage));
    m.push_back(section_taper(0.28f, kScreen, 2.85f, kBelly, kBody, Part::Fuselage));
    m.push_back(section_taper(-1.36f, kSeatBack, 0.28f, kSeatFront, kBody, Part::Fuselage));
    m.push_back(section_taper(-7.9f, kEnd, -1.36f, kRearFront, kBody, Part::Tail));
    m.push_back(
        taper_y(-3.8f, 0.3f, 1.4f, 2.01f, -1.36f, 0.55f, 1.4f, 2.34f, kBody, Part::Fuselage));
    // The windscreen and the pilot's head.
    m.push_back(box(-0.55f, 0.55f, 0.12f, 0.32f, 1.95f, 2.36f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, -1.2f, -0.4f, 1.4f, 2.35f, kLeather, Part::Cockpit));
    // The fin, the big round rudder in two pieces reaching below the tail, and the tail skid.
    m.push_back(profile(0.2f, {{{-6.9f, 1.1f}, {-5.38f, 1.4f}, {-6.4f, 3.15f}, {-6.9f, 3.56f}}},
                        kWings, Part::Tail));
    m.push_back(profile(0.19f, {{{-8.34f, 1.5f}, {-6.9f, 1.5f}, {-6.9f, 3.56f}, {-7.75f, 3.1f}}},
                        kWings, Part::Tail));
    m.push_back(profile(0.19f, {{{-7.75f, -0.56f}, {-6.9f, -0.3f}, {-6.9f, 1.5f}, {-8.34f, 1.5f}}},
                        kWings, Part::Tail));
    m.push_back(lean(0.0f, -7.0f, -0.3f, 0.0f, -7.5f, -0.95f, 0.08f, 0.1f, kDark, Part::Fuselage));
    // The wings: the upper flat, 2 u ahead of the lower, which rises about 1 degree; each with its
    // round tip in two pieces. The tailplane, its tip from inside it.
    constexpr std::array<WingStation, 3> kUpper{{{0.0f, 0.78f, 4.63f, 2.64f, 3.1f},
                                                 {9.63f, 0.78f, 4.63f, 2.64f, 3.1f},
                                                 {11.54f, 2.2f, 3.2f, 2.66f, 3.08f}}};
    constexpr std::array<WingStation, 3> kLower{{{1.0f, -0.29f, 2.59f, -1.1f, -0.64f},
                                                 {8.68f, -0.29f, 2.59f, -0.97f, -0.51f},
                                                 {10.13f, 0.75f, 1.55f, -0.94f, -0.5f}}};
    constexpr WingStation kTailRoot{0.3f, -7.1f, -4.3f, 0.7f, 0.96f};
    constexpr WingStation kTailTip{4.74f, -6.85f, -6.2f, 0.72f, 0.94f};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kUpper.size(); ++i) {
            m.push_back(plain_panel(side, kUpper[i], kUpper[i + 1], kWings, wing));
            m.push_back(plain_panel(side, kLower[i], kLower[i + 1], kWings, wing));
        }
        m.push_back(plain_panel(side, kTailRoot, kTailTip, kWings, Part::Tail));
        // The N strut at x 7.5 as one broad blade leaning forward with the stagger (its two legs
        // and the diagonal between them), and the cabane, the same.
        m.push_back(
            lean(side * 7.5f, 1.25f, -0.56f, side * 7.5f, 2.95f, 2.64f, 0.1f, 0.75f, kBody, wing));
        m.push_back(lean(side * 0.9f, 2.2f, 1.9f, side * 1.8f, 2.75f, 2.64f, 0.1f, 0.85f, kBody,
                         Part::Fuselage));
        // The gear: the two legs of each V down to the axle, and the wheel.
        m.push_back(lean(side * 0.8f, 4.6f, -1.55f, side * 2.3f, 4.13f, -3.11f, 0.1f, 0.12f, kBody,
                         Part::Fuselage));
        m.push_back(lean(side * 0.8f, 2.9f, -1.8f, side * 2.3f, 4.13f, -3.11f, 0.1f, 0.12f, kBody,
                         Part::Fuselage));
        m.push_back(
            side_box(side, 2.25f, 2.65f, 3.17f, 5.09f, -4.07f, -2.15f, kDark, Part::Fuselage));
    }
    // The spreader bar between the axles.
    m.push_back(paint(box(-2.25f, 2.25f, 4.06f, 4.2f, -3.18f, -3.04f, kDark, Part::Fuselage)));
    return m;
}

// The Curtiss P-36A Hawk of 1938 (design/planes/p36a.md), from its reference drawing at 1.3 ft per
// u, traced from the NACA's three-view: the Twin Wasp's long round cowling behind a pointed
// spinner, the canopy and the spine with the rear windows behind it, the wing with its swept-back
// leading edge and forward-swept trailing edge, its wheels retracted flat in it and bulging under,
// the tall fin and the round rudder. Natural metal, no markings; the game's red spinner. 28.7 u
// across, 21.9 u long, 6.4 u from the belly to the fin top.
std::vector<Block> p36_model() {
    std::vector<Block> m;
    constexpr Rgb8 kMetal = kSilver;
    constexpr float kThrust = 0.3f;
    // The spinner, the cowling in two tapers, and the engine's dark face inside its lip.
    m.push_back(taper_y(8.71f, 0.55f, kThrust - 0.55f, kThrust + 0.55f, 10.01f, 0.15f,
                        kThrust - 0.15f, kThrust + 0.15f, kSpinnerColour, Part::Engine));
    round_nose(m, 6.4f, 1.5f, 8.62f, 1.5f, kThrust, kMetal);
    m.push_back(
        box(-0.9f, 0.9f, 8.62f, 8.71f, kThrust - 0.9f, kThrust + 0.9f, kEngineFace, Part::Engine));
    // The fuselage to the windscreen, under the canopy, the rear body and the tail cone; the spine
    // behind the canopy and its rear windows.
    constexpr Section kFirewall{1.46f, -1.33f, 2.05f}; // y 6.4
    constexpr Section kScreen{1.25f, -1.36f, 2.44f};   // y 3.4
    constexpr Section kSeat{1.25f, -1.36f, 1.98f};     // y 3.4, under the canopy
    constexpr Section kWaist{1.05f, -1.0f, 1.98f};     // y -1.2
    constexpr Section kWaistTail{1.05f, -1.0f, 2.1f};
    constexpr Section kRear{0.4f, -0.18f, 2.22f}; // y -7.0
    constexpr Section kEnd{0.1f, 0.4f, 1.4f};     // y -11.0
    m.push_back(section_taper(3.4f, kScreen, 6.4f, kFirewall, kMetal, Part::Fuselage));
    m.push_back(section_taper(-1.2f, kWaist, 3.4f, kSeat, kMetal, Part::Fuselage));
    m.push_back(section_taper(-7.0f, kRear, -1.2f, kWaistTail, kMetal, Part::Tail));
    m.push_back(section_taper(-11.0f, kEnd, -7.0f, kRear, kMetal, Part::Tail));
    m.push_back(
        taper_y(-6.9f, 0.25f, 1.98f, 2.22f, -0.6f, 0.72f, 1.98f, 3.04f, kMetal, Part::Fuselage));
    m.push_back(paint(
        taper_y(-4.0f, 0.5f, 2.1f, 2.45f, -0.6f, 0.75f, 2.1f, 2.85f, kGlass, Part::Fuselage)));
    // The windscreen up to the canopy's top, and the sliding canopy back to the spine.
    m.push_back(
        taper_y(2.16f, 0.8f, 1.98f, 3.18f, 3.4f, 0.7f, 1.98f, 2.44f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(-0.6f, 0.75f, 1.98f, 3.04f, 2.16f, 0.8f, 1.98f, 3.18f, kGlass, Part::Cockpit));
    // The tall fin, and the round rudder in two pieces.
    m.push_back(profile(0.2f, {{{-9.46f, 1.55f}, {-7.06f, 2.1f}, {-9.0f, 4.75f}, {-9.46f, 5.05f}}},
                        kMetal, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-11.91f, 2.56f}, {-9.46f, 2.56f}, {-9.46f, 5.05f}, {-11.0f, 4.62f}}},
                        kMetal, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-11.3f, 0.55f}, {-9.46f, 0.5f}, {-9.46f, 2.56f}, {-11.91f, 2.56f}}},
                        kMetal, Part::Tail));
    // The wing: inner and outer panels and the round tip in two, with 6 degrees on the underside;
    // the tailplane and its round tip, from inside it so it shows on its own.
    constexpr std::array<WingStation, 4> kWing{{{1.2f, -0.89f, 5.45f, -1.09f, -0.32f},
                                                {8.0f, 0.91f, 5.33f, -0.68f, -0.1f},
                                                {13.4f, 2.37f, 5.23f, -0.3f, 0.1f},
                                                {14.36f, 3.6f, 4.6f, -0.15f, 0.06f}}};
    constexpr WingStation kTailRoot{0.3f, -10.64f, -6.76f, 1.66f, 1.92f};
    constexpr WingStation kTailJoint{4.21f, -10.16f, -6.76f, 1.66f, 1.92f};
    constexpr WingStation kTailTipIn{3.6f, -10.3f, -6.8f, 1.67f, 1.91f};
    constexpr WingStation kTailTip{4.98f, -8.7f, -7.95f, 1.68f, 1.9f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kMetal, wing_part(side)));
        }
        m.push_back(plain_panel(side, kTailRoot, kTailJoint, kMetal, Part::Tail));
        m.push_back(plain_panel(side, kTailTipIn, kTailTip, kMetal, Part::Tail));
        // The retracted wheel's bulge under the wing.
        m.push_back(
            side_box(side, 2.0f, 2.85f, 3.6f, 5.2f, -1.61f, -0.95f, kMetal, wing_part(side)));
    }
    return m;
}

namespace {

// The redone pre-war German fighters (#184, #186, #188; design/planes/he51b.md, ar65.md,
// bf109b.md), each built from its reference drawing at 1.3 ft per u, keeping its old model's
// origin, in the period colours the owner picked from the paint pictures (2026-12-08; the other
// looks are in design/paint_jobs.md): the German line's screen estimates of RLM 02, 65, 70 and 71.
// No national insignia.
constexpr Rgb8 kRlm70 = kSchwarzgruen; // RLM 70 {40, 50, 38}, as the Ju 87D's
// The biplanes' wing slabs (owner, 2026-12-08: from the sprite sheets, so a wing seen edge-on
// still reads): this thick, on the real wings' mid-surfaces.
constexpr float kBiplaneUpper = 0.8f;
constexpr float kBiplaneLower = 0.7f;

std::vector<Block> he51_build() {
    constexpr Rgb8 kBody = kRlm02; // the owner's pick, look (c2)
    std::vector<Block> m;
    // The spinner, the cowl tapering to the pointed nose, and the radiator under it.
    m.push_back(taper_y(9.35f, 0.62f, -0.4f, 0.84f, 10.5f, 0.1f, 0.12f, 0.32f, kSpinnerColour,
                        Part::Engine));
    m.push_back(taper_y(6.5f, 1.0f, -0.92f, 2.1f, 9.35f, 0.72f, -0.55f, 1.8f, kBody, Part::Engine));
    m.push_back(box(-1.0f, 1.0f, 6.0f, 7.0f, -1.5f, -0.85f, kDark, Part::Engine));
    // The fuselage, the headrest decking, the rear body and the tail cone.
    m.push_back(taper_y(0.0f, 1.1f, -1.2f, 2.1f, 6.5f, 1.0f, -0.92f, 2.1f, kBody, Part::Fuselage));
    m.push_back(taper_y(-3.0f, 0.3f, 2.1f, 2.15f, 1.0f, 0.5f, 2.1f, 2.31f, kBody, Part::Fuselage));
    m.push_back(taper_y(-5.5f, 0.55f, -0.66f, 1.95f, 0.0f, 1.1f, -1.2f, 2.1f, kBody, Part::Tail));
    m.push_back(taper_y(-10.0f, 0.06f, 0.0f, 1.0f, -5.5f, 0.55f, -0.66f, 1.95f, kBody, Part::Tail));
    // The open cockpit: windscreen and the pilot's head.
    m.push_back(box(-0.6f, 0.6f, 2.5f, 3.0f, 2.1f, 2.58f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, 1.2f, 2.0f, 2.1f, 2.75f, kLeather, Part::Cockpit));
    // The fin, and the big rounded rudder in two pieces down to the tail's end; the tailskid.
    m.push_back(profile(0.2f, {{{-8.4f, 1.9f}, {-5.6f, 1.95f}, {-7.4f, 3.85f}, {-8.4f, 4.29f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.2f, {{{-10.0f, 0.0f}, {-8.4f, 0.0f}, {-8.4f, 4.29f}, {-10.0f, 3.42f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.19f, {{{-10.7f, 1.0f}, {-10.0f, 0.0f}, {-10.0f, 3.42f}, {-10.7f, 1.9f}}},
                        kBody, Part::Tail));
    m.push_back(paint(box(-0.1f, 0.1f, -7.6f, -7.0f, -1.1f, -0.6f, kDark, Part::Tail)));
    // The wings: the upper one flat over the cabane, the lower one smaller and staggered back.
    constexpr float kUpperMid = 3.32f;
    constexpr float kLowerMid = -0.575f;
    const float ub = kUpperMid - kBiplaneUpper * 0.5f;
    const float ut = kUpperMid + kBiplaneUpper * 0.5f;
    const float lb = kLowerMid - kBiplaneLower * 0.5f;
    const float lt = kLowerMid + kBiplaneLower * 0.5f;
    const auto flat = [](float x, float y, float b, float t) { return PlanPoint{x, y, b, t}; };
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        // The exhaust stubs, six a side, as one strip.
        m.push_back(
            paint(side_box(side, 0.75f, 1.2f, 6.2f, 8.6f, 0.45f, 1.35f, kDark, Part::Engine)));
        // The tailplane on the rear body and its rounded tip.
        m.push_back(
            plan_block(side,
                       {{flat(0.15f, -9.25f, 1.08f, 1.33f), flat(3.5f, -9.07f, 1.08f, 1.33f),
                         flat(3.5f, -6.49f, 1.08f, 1.33f), flat(0.15f, -5.65f, 1.08f, 1.33f)}},
                       kBody, Part::Tail));
        m.push_back(
            plan_block(side,
                       {{flat(3.5f, -9.07f, 1.08f, 1.33f), flat(4.6f, -8.4f, 1.08f, 1.33f),
                         flat(4.6f, -7.4f, 1.08f, 1.33f), flat(3.5f, -6.49f, 1.08f, 1.33f)}},
                       kBody, Part::Tail));
        // The upper wing and its elliptical tip in two steps; the lower wing and its rounded tip.
        m.push_back(plan_block(side,
                               {{flat(0.0f, 1.53f, ub, ut), flat(11.0f, 2.0f, ub, ut),
                                 flat(11.0f, 6.16f, ub, ut), flat(0.0f, 6.26f, ub, ut)}},
                               kBody, wing));
        m.push_back(plan_block(side,
                               {{flat(11.0f, 2.0f, ub, ut), flat(13.0f, 2.56f, ub, ut),
                                 flat(13.0f, 5.65f, ub, ut), flat(11.0f, 6.16f, ub, ut)}},
                               kBody, wing));
        m.push_back(plan_block(side,
                               {{flat(13.0f, 2.56f, ub, ut), flat(13.88f, 3.4f, ub, ut),
                                 flat(13.88f, 4.4f, ub, ut), flat(13.0f, 5.65f, ub, ut)}},
                               kBody, wing));
        m.push_back(plan_block(side,
                               {{flat(1.1f, 2.15f, lb, lt), flat(10.0f, 2.15f, lb, lt),
                                 flat(10.0f, 4.6f, lb, lt), flat(1.1f, 4.6f, lb, lt)}},
                               kBody, wing));
        m.push_back(plan_block(side,
                               {{flat(10.0f, 2.15f, lb, lt), flat(10.85f, 2.9f, lb, lt),
                                 flat(10.85f, 3.9f, lb, lt), flat(10.0f, 4.6f, lb, lt)}},
                               kBody, wing));
        // The N strut's two legs, leaning out from the lower wing to the upper.
        for (const auto& [foot, head] : {std::pair{4.25f, 6.0f}, std::pair{2.67f, 3.83f}}) {
            m.push_back(
                lean(side * 7.1f, foot, lt, side * 9.0f, head, ub, 0.15f, 0.15f, kDark, wing));
        }
        // The cabane's two legs and the gear's V, leaning out; the teardrop spats and the tyres.
        for (const auto& [foot, head] : {std::pair{4.4f, 4.9f}, std::pair{3.0f, 3.4f}}) {
            m.push_back(lean(side * 0.8f, foot, 2.05f, side * 1.85f, head, ub, 0.12f, 0.12f, kDark,
                             Part::Fuselage));
        }
        for (const auto& [top, foot] : {std::pair{6.0f, 5.9f}, std::pair{4.6f, 5.5f}}) {
            m.push_back(lean(side * 0.9f, top, -1.05f, side * 2.9f, foot, -2.8f, 0.15f, 0.15f,
                             kDark, Part::Fuselage));
        }
        m.push_back(
            side_box(side, 2.55f, 3.25f, 4.5f, 6.3f, -4.15f, -2.75f, kBody, Part::Fuselage));
        m.push_back(moved(
            taper_y(6.3f, 0.35f, -4.15f, -2.75f, 6.9f, 0.18f, -3.6f, -3.15f, kBody, Part::Fuselage),
            side * 2.9f));
        m.push_back(moved(
            taper_y(4.1f, 0.2f, -3.9f, -3.3f, 4.5f, 0.35f, -4.15f, -2.75f, kBody, Part::Fuselage),
            side * 2.9f));
        m.push_back(paint(
            side_box(side, 2.78f, 3.02f, 4.95f, 5.85f, -4.33f, -4.1f, kDark, Part::Fuselage)));
    }
    return m;
}

std::vector<Block> ar65_build() {
    constexpr Rgb8 kBody = kRlm02; // the owner's pick, look (c)
    std::vector<Block> m;
    // The spinner, the cowl, and the deep chin radiator with its dark face.
    m.push_back(taper_y(8.85f, 0.55f, -0.35f, 0.75f, 9.95f, 0.08f, 0.12f, 0.28f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(6.5f, 1.15f, -1.05f, 2.49f, 8.85f, 0.9f, -0.62f, 1.95f, kBody, Part::Engine));
    m.push_back(box(-1.15f, 1.15f, 5.0f, 6.3f, -2.1f, -1.0f, kBody, Part::Engine));
    m.push_back(paint(box(-1.0f, 1.0f, 6.3f, 6.35f, -2.0f, -1.1f, kDark, Part::Engine)));
    // The fuselage, the headrest hump, the rear body and the tail cone.
    m.push_back(
        taper_y(0.0f, 1.0f, -1.3f, 2.55f, 6.5f, 1.15f, -1.05f, 2.49f, kBody, Part::Fuselage));
    m.push_back(
        taper_y(-3.0f, 0.35f, 2.5f, 2.58f, 0.6f, 0.55f, 2.5f, 2.86f, kBody, Part::Fuselage));
    m.push_back(taper_y(-6.25f, 0.42f, -0.4f, 2.3f, 0.0f, 1.0f, -1.3f, 2.55f, kBody, Part::Tail));
    m.push_back(taper_y(-10.8f, 0.08f, 0.45f, 1.6f, -6.25f, 0.42f, -0.4f, 2.3f, kBody, Part::Tail));
    // The open cockpit: windscreen and the pilot's head.
    m.push_back(box(-0.55f, 0.55f, 0.6f, 1.1f, 2.5f, 2.9f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, -0.9f, -0.1f, 2.5f, 3.15f, kLeather, Part::Cockpit));
    // The big rounded fin and rudder, the rudder in two pieces; the tailskid.
    m.push_back(profile(0.2f, {{{-9.27f, 2.3f}, {-6.25f, 2.3f}, {-8.5f, 5.03f}, {-9.27f, 5.1f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.2f, {{{-10.5f, 0.48f}, {-9.27f, 0.2f}, {-9.27f, 5.08f}, {-10.5f, 4.38f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-11.25f, 1.2f}, {-10.5f, 0.48f}, {-10.5f, 4.38f}, {-11.25f, 2.6f}}},
                        kBody, Part::Tail));
    m.push_back(paint(box(-0.1f, 0.1f, -8.3f, -7.6f, -0.7f, -0.1f, kDark, Part::Tail)));
    constexpr float kAr65Upper = 0.6f;
    // The upper wing rises 0.84 u from the middle to the tips (about 3.8 degrees); the lower one
    // is flat.
    const auto under_upper = [](float x) {
        return 3.285f + 0.84f / 12.6f * x - kAr65Upper * 0.5f; // 3.285 at the middle
    };
    const auto upper = [&under_upper](float x, float y) {
        const float mid = under_upper(x) + kAr65Upper * 0.5f;
        return PlanPoint{x, y, mid - kAr65Upper * 0.5f, mid + kAr65Upper * 0.5f};
    };
    const float lb = -1.09f - kBiplaneLower * 0.5f;
    const float lt = -1.09f + kBiplaneLower * 0.5f;
    const auto lower = [lb, lt](float x, float y) { return PlanPoint{x, y, lb, lt}; };
    const auto flat = [](float x, float y, float b, float t) { return PlanPoint{x, y, b, t}; };
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        m.push_back(
            paint(side_box(side, 1.12f, 1.2f, 6.6f, 7.9f, 1.48f, 1.75f, kDark, Part::Engine)));
        // The tailplane on the fin and its rounded tip.
        m.push_back(plan_block(side,
                               {{flat(0.15f, -10.0f, 2.47f, 2.7f), flat(3.1f, -10.0f, 2.47f, 2.7f),
                                 flat(3.1f, -7.0f, 2.47f, 2.7f), flat(0.15f, -7.0f, 2.47f, 2.7f)}},
                               kBody, Part::Tail));
        m.push_back(plan_block(side,
                               {{flat(3.1f, -10.0f, 2.47f, 2.7f), flat(4.33f, -9.3f, 2.47f, 2.7f),
                                 flat(4.33f, -7.7f, 2.47f, 2.7f), flat(3.1f, -7.0f, 2.47f, 2.7f)}},
                               kBody, Part::Tail));
        // The upper wing and its rounded tip in two steps; the lower wing, cut back at the root,
        // and its rounded tip.
        m.push_back(plan_block(
            side,
            {{upper(0.0f, 2.3f), upper(12.6f, 2.3f), upper(12.6f, 6.55f), upper(0.0f, 6.55f)}},
            kBody, wing));
        m.push_back(plan_block(
            side,
            {{upper(12.6f, 2.3f), upper(13.6f, 2.75f), upper(13.6f, 6.15f), upper(12.6f, 6.55f)}},
            kBody, wing));
        m.push_back(plan_block(
            side,
            {{upper(13.6f, 2.75f), upper(14.13f, 3.8f), upper(14.13f, 5.1f), upper(13.6f, 6.15f)}},
            kBody, wing));
        m.push_back(plan_block(
            side,
            {{lower(1.15f, 2.3f), lower(3.0f, 0.65f), lower(3.0f, 4.25f), lower(1.15f, 4.25f)}},
            kBody, wing));
        m.push_back(plan_block(
            side,
            {{lower(3.0f, 0.65f), lower(10.5f, 0.65f), lower(10.5f, 4.25f), lower(3.0f, 4.25f)}},
            kBody, wing));
        m.push_back(plan_block(
            side,
            {{lower(10.5f, 0.65f), lower(11.5f, 1.8f), lower(11.5f, 3.2f), lower(10.5f, 4.25f)}},
            kBody, wing));
        // Two interplane struts: one upright, one leaning out.
        m.push_back(lean(side * 6.6f, 3.7f, lt, side * 6.6f, 5.8f, under_upper(6.6f), 0.15f, 0.15f,
                         kDark, wing));
        m.push_back(lean(side * 7.35f, 1.5f, lt, side * 9.0f, 3.3f, under_upper(9.0f), 0.15f, 0.15f,
                         kDark, wing));
        // The cabane's two legs, leaning out; the gear's V and its cross brace, the wheels.
        for (const auto& [foot, head] : {std::pair{5.3f, 5.6f}, std::pair{3.2f, 3.5f}}) {
            m.push_back(lean(side * 0.9f, foot, 2.45f, side * 1.5f, head, under_upper(1.5f), 0.12f,
                             0.12f, kDark, Part::Fuselage));
        }
        for (const float top : {5.6f, 3.8f}) {
            m.push_back(lean(side * 0.9f, top, -1.3f, side * 2.5f, 5.35f, -3.25f, 0.15f, 0.15f,
                             kDark, Part::Fuselage));
        }
        m.push_back(lean(side * 0.15f, 5.35f, -2.1f, side * 2.5f, 5.35f, -3.25f, 0.12f, 0.12f,
                         kDark, Part::Fuselage));
        m.push_back(side_box(side, 2.45f, 2.95f, 4.5f, 6.2f, -4.1f, -2.4f, kDark, Part::Fuselage));
    }
    return m;
}

std::vector<Block> bf109b_build() {
    // The owner's pick, look (c): the two greens above in turn, RLM 65 underneath.
    constexpr Rgb8 kTop70 = kRlm70;
    constexpr Rgb8 kTop71 = kRlm71;
    std::vector<Block> m;
    // The spinner over the wooden propeller's hub; the nose and the cowl, their sides RLM 65 below
    // a low line, with the chin radiator under them.
    m.push_back(taper_y(9.84f, 0.48f, -0.28f, 0.68f, 10.69f, 0.15f, 0.05f, 0.35f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kNoseTip{0.6f, -0.54f, 0.94f};
    constexpr Section kNose{0.88f, -0.79f, 1.39f};
    constexpr Section kFirewall{0.94f, -1.0f, 1.63f};
    constexpr float kLow = 0.3f; // the RLM 65 up the sides, a share of the way up
    coats(m, 8.86f, kNose, 9.84f, kNoseTip, {cut_at(kNose, kNoseTip, kLow, kRlm65)}, kTop70, kRlm65,
          Part::Engine);
    coats(m, 6.3f, kFirewall, 8.86f, kNose, {cut_at(kFirewall, kNose, kLow, kRlm65)}, kTop71,
          kRlm65, Part::Engine);
    m.push_back(box(-0.9f, 0.9f, 6.3f, 8.32f, -1.17f, -0.8f, kRlm65, Part::Engine));
    m.push_back(paint(box(-0.8f, 0.8f, 8.32f, 8.37f, -1.12f, -0.85f, kDark, Part::Engine)));
    // The fuselage to behind the hood, the spine, the rear body and the tail cone, carried back to
    // the rudder's hinge: the two greens on top in turn, RLM 65 below the low line.
    constexpr Section kCockpitBack{0.8f, -0.79f, 1.71f};
    constexpr Section kCockpitFront{0.95f, -1.05f, 1.66f};
    constexpr Section kRearFront{0.8f, -0.79f, 2.16f};
    constexpr Section kRearBack{0.435f, 0.04f, 1.85f};
    constexpr Section kConeBack{0.14f, 0.62f, 1.8f};
    coats(m, -1.48f, kCockpitBack, 6.3f, kCockpitFront,
          {cut_at(kCockpitBack, kCockpitFront, kLow, kRlm65)}, kTop70, kRlm65, Part::Fuselage);
    m.push_back(
        taper_y(-1.48f, 0.6f, 1.71f, 2.16f, 0.64f, 0.62f, 1.71f, 2.26f, kTop71, Part::Fuselage));
    coats(m, -6.4f, kRearBack, -1.48f, kRearFront, {cut_at(kRearBack, kRearFront, kLow, kRlm65)},
          kTop71, kRlm65, Part::Tail);
    coats(m, -9.27f, kConeBack, -6.4f, kRearBack, {cut_at(kConeBack, kRearBack, 0.35f, kRlm65)},
          kTop70, kRlm65, Part::Tail);
    // The windscreen, the long framed hood and the pilot's head.
    m.push_back(
        taper_y(3.69f, 0.62f, 1.71f, 2.17f, 4.18f, 0.5f, 1.71f, 1.75f, kGlass, Part::Cockpit));
    m.push_back(box(-0.62f, 0.62f, 0.64f, 3.69f, 1.71f, 2.27f, kGlass, Part::Cockpit));
    m.push_back(box(-0.3f, 0.3f, 1.57f, 2.36f, 1.71f, 2.33f, kLeather, Part::Cockpit));
    // The fin; the rudder in two pieces down to its trailing edge; the fixed tailwheel, only for
    // looks.
    m.push_back(profile(0.18f, {{{-9.27f, 1.8f}, {-6.89f, 1.8f}, {-8.37f, 3.87f}, {-9.27f, 3.95f}}},
                        kTop71, Part::Tail));
    m.push_back(profile(0.18f,
                        {{{-10.0f, 0.78f}, {-9.27f, 0.62f}, {-9.27f, 3.95f}, {-10.0f, 3.62f}}},
                        kTop71, Part::Tail));
    m.push_back(profile(0.18f,
                        {{{-10.89f, 1.25f}, {-10.0f, 0.78f}, {-10.0f, 3.62f}, {-10.89f, 1.45f}}},
                        kTop71, Part::Tail));
    m.push_back(paint(box(-0.12f, 0.12f, -8.86f, -8.37f, -0.35f, 0.45f, kDark, Part::Tail)));
    // The square-cut wing: three tapered panels a side, thinning toward the tip, the mid-line
    // rising 1.1 u (about 5.3 degrees, as traced).
    constexpr std::array<WingStation, 4> kWing{{{0.8f, 0.88f, 6.25f, -1.1f, -0.36f},
                                                {6.0f, 1.71f, 5.93f, -0.45f, 0.08f},
                                                {11.8f, 2.79f, 5.57f, 0.33f, 0.56f},
                                                {12.46f, 3.44f, 5.31f, 0.36f, 0.58f}}};
    constexpr std::array<std::array<float, 4>, 2> kPatches{
        {{0.45f, 0.9f, 0.15f, 0.6f}, {0.1f, 0.5f, 0.45f, 0.85f}}};
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(
            paint(side_box(side, 0.86f, 0.98f, 6.79f, 9.2f, -0.12f, 0.06f, kDark, Part::Engine)));
        // The wing: a splinter of the two greens, swapping at each panel, with a patch of the other
        // across the first two, RLM 65 underneath.
        Rgb8 camo = side < 0.0f ? kTop70 : kTop71;
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            const Rgb8 other = camo == kTop71 ? kTop70 : kTop71;
            wing_panel(m, side, kWing[i], kWing[i + 1], camo, kRlm65);
            if (i < kPatches.size()) {
                wing_patch(m, side, kWing[i], kWing[i + 1], kPatches[i], other);
            }
            camo = other;
        }
        // The tailplane on the fin at the canopy-top line and its rounded tip, one colour a side.
        const Rgb8 tail = side < 0.0f ? kTop70 : kTop71;
        m.push_back(plan_block(side,
                               {{{0.15f, -10.12f, 2.0f, 2.24f},
                                 {2.6f, -9.94f, 2.0f, 2.24f},
                                 {2.6f, -8.0f, 2.0f, 2.24f},
                                 {0.15f, -7.73f, 2.0f, 2.24f}}},
                               tail, Part::Tail));
        m.push_back(plan_block(side,
                               {{{2.6f, -9.94f, 2.0f, 2.24f},
                                 {3.6f, -9.62f, 2.0f, 2.24f},
                                 {3.6f, -8.3f, 2.0f, 2.24f},
                                 {2.6f, -8.0f, 2.0f, 2.24f}}},
                               tail, Part::Tail));
    }
    return m;
}

} // namespace

// The Heinkel He 51B-1 (design/planes/he51b.md), from its reference drawing at 1.3 ft per u: a
// pointed BMW VI nose with six exhaust stubs a side and a radiator under it, a flat upper wing on a
// cabane over a smaller lower wing staggered back, joined by N struts, the big rounded fin and
// rudder, a tailplane braced on the rear body, and teardrop spats on V legs. Plain RLM 02 (the
// owner's pick from the paint pictures); the game's red spinner; no national insignia. 27.8 u
// across, 21.2 u long, 8.6 u from the tyres to the fin top.
std::vector<Block> he51_model() {
    return he51_build();
}

// The Arado Ar 65E (design/planes/ar65.md), from its reference drawing at 1.3 ft per u: a BMW VI
// nose with a deep chin radiator, an upper wing with 3.8 degrees of dihedral over a flat lower wing
// cut back at the root, two struts a side, the tall rounded fin and rudder with the tailplane on
// it, and wheels on a braced V. Plain RLM 02 (the owner's pick from the paint pictures); the game's
// red spinner; no national insignia. 28.3 u across, 21.2 u long, 9.2 u from the wheels to the fin
// top.
std::vector<Block> ar65_model() {
    return ar65_build();
}

// The Messerschmitt Bf 109B-1 (design/planes/bf109b.md), from its reference drawing at 1.3 ft per
// u: the Jumo 210's nose with the wooden propeller's spinner, the chin radiator and the exhaust
// row, the long framed hood, the square-cut wing in three tapered panels a side with the traced 5.3
// degrees of dihedral, and the braced tailplane on the fin (the struts left off). RLM 70 and 71 in
// a splinter above, 65 underneath and low up the sides (the owner's pick from the paint pictures);
// the game's red spinner; no national insignia. 24.9 u across, 21.6 u long, 5.15 u from the
// radiator to the fin top.
std::vector<Block> bf109_model() {
    return bf109b_build();
}

std::vector<Block> plane_model(ModelId id) {
    switch (id) {
    case ModelId::F22:
        return f22_model();
    case ModelId::He51:
        return he51_model();
    case ModelId::P12:
        return p12_model();
    case ModelId::Ar65:
        return ar65_model();
    case ModelId::P36:
        return p36_model();
    case ModelId::Bf109:
        return bf109_model();
    case ModelId::B6:
        return b6_model();
    case ModelId::Do23:
        return do23_model();
    case ModelId::B10:
        return b10_model();
    case ModelId::He111:
        return he111_model();
    case ModelId::Fury:
        return fury_model();
    case ModelId::Gauntlet:
        return gauntlet_model();
    case ModelId::Gladiator:
        return gladiator_model();
    case ModelId::Hurricane:
        return hurricane_model();
    case ModelId::Spitfire:
        return spitfire_model();
    case ModelId::Heyford:
        return heyford_model();
    case ModelId::Blenheim:
        return blenheim_model();
    case ModelId::Bf109E:
        return bf109e_model();
    case ModelId::Bf109F:
        return bf109f_model();
    case ModelId::Fw190:
        return fw190_model();
    case ModelId::Bf110:
        return bf110_model();
    case ModelId::Ju87:
        return ju87_model();
    case ModelId::P40:
        return p40b_model();
    case ModelId::P40E:
        return p40e_model();
    case ModelId::Wildcat:
        return f4f4_model();
    case ModelId::P38:
        return p38f_model();
    case ModelId::Beaufighter:
        return beaufighter_model();
    case ModelId::Hurricane2c:
        return hurricane2c_model();
    case ModelId::Spitfire5b:
        return spitfire5b_model();
    case ModelId::Bf109G:
        return bf109g6_model();
    case ModelId::Fw190A8:
        return fw190a8_model();
    case ModelId::Fw190F8:
        return fw190f8_model();
    case ModelId::Fw190D9:
        return fw190d9_model();
    case ModelId::Typhoon:
        return typhoon1b_model();
    case ModelId::Spitfire9:
        return spitfire9_model();
    case ModelId::Mosquito:
        return mosquito6_model();
    case ModelId::Tempest5:
        return tempest5_model();
    case ModelId::P47:
        return p47d_model();
    case ModelId::Hellcat:
        return f6f3_model();
    case ModelId::P51B:
        return p51b_model();
    case ModelId::Corsair:
        return f4u1d_model();
    case ModelId::P51D:
        return p51d_model();
    case ModelId::P26:
        break;
    }
    return fighter_model();
}

std::vector<Block> scaled_model(std::vector<Block> model, float s) {
    for (Block& b : model) {
        for (Vec3& c : b.corners) {
            c = {c.x * s, c.y * s, c.z * s};
        }
    }
    return model;
}

} // namespace wof
