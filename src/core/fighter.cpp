#include "core/fighter.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <tuple>
#include <utility>

namespace wof {
namespace {

constexpr Rgb8 kOlive{92, 98, 56};
constexpr Rgb8 kOliveDark{70, 76, 44};
constexpr Rgb8 kYellow{224, 182, 46};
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

// One wing, from the root at x = root to the tip at x = tip (negative for the left wing): the
// chord runs from y_back to y_front at the root and narrows toward the tip, which is raised by
// `dihedral` u.
Block wing(float root, float tip, float dihedral, Part part) {
    constexpr float kRootBack = -0.6f;
    constexpr float kRootFront = 4.0f;
    constexpr float kTipBack = 0.4f;
    constexpr float kTipFront = 3.2f;
    constexpr float kBottom = -1.0f;
    constexpr float kTop = -0.55f;
    Block k;
    k.corners = {{{root, kRootBack, kBottom},
                  {tip, kTipBack, kBottom + dihedral},
                  {tip, kTipFront, kBottom + dihedral},
                  {root, kRootFront, kBottom},
                  {root, kRootBack, kTop},
                  {tip, kTipBack, kTop + dihedral},
                  {tip, kTipFront, kTop + dihedral},
                  {root, kRootFront, kTop}}};
    k.colour = kYellow;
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

std::vector<Block> fighter_model() {
    std::vector<Block> m;
    // The radial engine: two crossed boxes read as a round cowling, a dark engine face, and the
    // spinner.
    m.push_back(box(-1.9f, 1.9f, 5.4f, 8.0f, -1.2f, 1.7f, kOliveDark, Part::Engine));
    m.push_back(box(-1.35f, 1.35f, 5.4f, 8.0f, -1.75f, 2.25f, kOliveDark, Part::Engine));
    m.push_back(box(-1.5f, 1.5f, 8.0f, 8.25f, -1.3f, 1.8f, kEngineFace, Part::Engine));
    m.push_back(box(-0.5f, 0.5f, 8.25f, 9.2f, -0.25f, 0.75f, kSpinnerColour, Part::Engine));
    // Fuselage, and the tail cone tapering back to the tail.
    m.push_back(box(-1.2f, 1.2f, -2.0f, 5.4f, -1.1f, 1.3f, kOlive, Part::Fuselage));
    m.push_back(taper_y(-2.0f, 1.2f, -1.1f, 1.3f, -9.0f, 0.4f, -0.1f, 0.6f, kOlive, Part::Tail));
    // The low wings, with a little dihedral.
    m.push_back(wing(-1.2f, -11.0f, 0.9f, Part::LeftWing));
    m.push_back(wing(1.2f, 11.0f, 0.9f, Part::RightWing));
    // Tailplane and fin.
    m.push_back(box(-4.0f, 4.0f, -9.0f, -6.8f, 0.15f, 0.45f, kYellow, Part::Tail));
    Block fin = taper_y(-9.2f, 0.22f, 0.4f, 3.3f, -6.4f, 0.22f, 0.4f, 0.6f, kYellow, Part::Tail);
    m.push_back(fin);
    // The open cockpit: windscreen, the pilot's head, and the headrest fairing behind.
    m.push_back(box(-0.75f, 0.75f, 1.8f, 2.3f, 1.3f, 2.1f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, 0.4f, 1.2f, 1.3f, 2.35f, kLeather, Part::Cockpit));
    m.push_back(taper_y(0.2f, 0.4f, 1.3f, 2.4f, -3.6f, 0.2f, 1.3f, 1.45f, kOlive, Part::Fuselage));
    // The wheel spats under the wings.
    m.push_back(box(-3.1f, -2.2f, 0.8f, 3.6f, -3.0f, -1.0f, kOliveDark, Part::Fuselage));
    m.push_back(box(2.2f, 3.1f, 0.8f, 3.6f, -3.0f, -1.0f, kOliveDark, Part::Fuselage));
    return m;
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
constexpr Rgb8 kRlmGreen{90, 99, 84};   // the Bf 109B's dark grey-green, clear of the fields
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

// The Boeing P-12E: a short, stubby biplane with a radial engine, the upper wing a little longer,
// in the Army's olive drab and chrome yellow. About 23 u across and 16 u long.
std::vector<Block> p12_model() {
    std::vector<Block> m;
    m.push_back(box(-1.7f, 1.7f, 4.4f, 6.6f, -1.1f, 1.5f, kArmyOliveDark, Part::Engine));
    m.push_back(box(-1.2f, 1.2f, 4.4f, 6.6f, -1.55f, 1.95f, kArmyOliveDark, Part::Engine));
    m.push_back(box(-1.35f, 1.35f, 6.6f, 6.85f, -1.0f, 1.4f, kDark, Part::Engine));
    m.push_back(box(-0.45f, 0.45f, 6.85f, 7.7f, -0.25f, 0.65f, kSpinnerColour, Part::Engine));
    m.push_back(box(-1.1f, 1.1f, -1.5f, 4.4f, -1.0f, 1.3f, kArmyOlive, Part::Fuselage));
    m.push_back(
        taper_y(-1.5f, 1.1f, -1.0f, 1.3f, -8.0f, 0.35f, -0.1f, 0.6f, kArmyOlive, Part::Tail));
    for (const float side : {-1.0f, 1.0f}) {
        const Part part = side < 0.0f ? Part::LeftWing : Part::RightWing;
        m.push_back(
            slab(side * 1.0f, side * 10.2f, -0.8f, 2.2f, -1.2f, 0.8f, 0.5f, part, kArmyYellow));
        m.push_back(
            slab(side * 0.3f, side * 11.7f, 0.6f, 3.8f, 2.8f, 0.8f, 0.0f, part, kArmyYellow));
        m.push_back(strut(side * 7.0f, 1.4f, -0.3f, 2.8f, part));
        m.push_back(strut(side * 0.8f, 2.0f, 1.3f, 2.8f, Part::Fuselage));
    }
    m.push_back(box(-3.8f, 3.8f, -8.4f, -6.6f, 0.1f, 0.4f, kArmyYellow, Part::Tail));
    m.push_back(fin_blade(-8.8f, -6.6f, 2.8f, kArmyYellow));
    open_cockpit(m, -0.6f);
    fixed_gear(m, 2.1f);
    return m;
}

// The Arado Ar 65E: a big biplane with a long inline engine, a deep chin radiator and two struts a
// side, all in grey-green. About 29 u across and 22 u long.
std::vector<Block> ar65_model() {
    std::vector<Block> m;
    m.push_back(
        taper_y(5.0f, 1.25f, -1.1f, 1.3f, 9.3f, 0.85f, -0.6f, 0.9f, kGreyMetal, Part::Engine));
    m.push_back(box(-0.9f, 0.9f, 4.8f, 7.6f, -2.5f, -1.1f, kDark, Part::Engine));
    m.push_back(box(-0.45f, 0.45f, 9.3f, 10.2f, -0.2f, 0.6f, kSpinnerColour, Part::Engine));
    m.push_back(box(-1.15f, 1.15f, -2.0f, 5.0f, -1.1f, 1.3f, kRlm02, Part::Fuselage));
    m.push_back(taper_y(-2.0f, 1.15f, -1.1f, 1.3f, -11.0f, 0.35f, -0.1f, 0.6f, kRlm02, Part::Tail));
    for (const float side : {-1.0f, 1.0f}) {
        const Part part = side < 0.0f ? Part::LeftWing : Part::RightWing;
        m.push_back(slab(side * 1.1f, side * 12.6f, -1.4f, 2.2f, -1.2f, 0.8f, 0.5f, part, kRlm02));
        m.push_back(slab(side * 0.3f, side * 14.3f, 0.2f, 4.2f, 3.0f, 0.8f, 0.0f, part, kRlm02));
        m.push_back(strut(side * 6.0f, 1.2f, -0.4f, 3.0f, part));
        m.push_back(strut(side * 10.0f, 1.2f, -0.2f, 3.0f, part));
        m.push_back(strut(side * 0.8f, 1.8f, 1.3f, 3.0f, Part::Fuselage));
    }
    m.push_back(box(-4.8f, 4.8f, -11.0f, -8.8f, 0.1f, 0.4f, kRlm02, Part::Tail));
    m.push_back(fin_blade(-11.5f, -8.8f, 3.0f, kRlm02));
    open_cockpit(m, -0.7f);
    fixed_gear(m, 2.2f);
    return m;
}

// The Curtiss P-36A Hawk: a low-wing monoplane with a big radial, an enclosed canopy and its gear
// up; bare metal with yellow wings and tail. About 29 u across and 22 u long.
std::vector<Block> p36_model() {
    std::vector<Block> m;
    m.push_back(box(-1.8f, 1.8f, 5.8f, 8.8f, -1.3f, 1.7f, kSilverDark, Part::Engine));
    m.push_back(box(-1.3f, 1.3f, 5.8f, 8.8f, -1.75f, 2.15f, kSilverDark, Part::Engine));
    m.push_back(box(-1.4f, 1.4f, 8.8f, 9.05f, -1.1f, 1.6f, kDark, Part::Engine));
    m.push_back(box(-0.5f, 0.5f, 9.05f, 10.1f, -0.2f, 0.8f, kSpinnerColour, Part::Engine));
    m.push_back(box(-1.25f, 1.25f, -2.0f, 5.8f, -1.2f, 1.4f, kSilver, Part::Fuselage));
    m.push_back(
        taper_y(-2.0f, 1.25f, -1.2f, 1.4f, -11.0f, 0.35f, -0.1f, 0.7f, kSilver, Part::Tail));
    m.push_back(low_wing(-1.2f, -14.5f, -1.0f, 4.4f, 0.4f, 2.8f, -1.1f, -0.5f, 1.2f, Part::LeftWing,
                         kArmyYellow));
    m.push_back(low_wing(1.2f, 14.5f, -1.0f, 4.4f, 0.4f, 2.8f, -1.1f, -0.5f, 1.2f, Part::RightWing,
                         kArmyYellow));
    m.push_back(box(-5.0f, 5.0f, -11.4f, -9.2f, 0.15f, 0.45f, kArmyYellow, Part::Tail));
    m.push_back(fin_blade(-12.0f, -8.8f, 3.6f, kArmyYellow));
    // The canopy, its fairing running back to the tail, and the pilot inside.
    m.push_back(taper_y(3.2f, 0.65f, 1.4f, 2.4f, -0.2f, 0.65f, 1.4f, 2.6f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, -0.2f, 0.6f, 1.4f, 2.7f, kLeather, Part::Cockpit));
    m.push_back(
        taper_y(-0.2f, 0.55f, 1.4f, 2.5f, -4.2f, 0.2f, 1.4f, 1.5f, kSilver, Part::Fuselage));
    return m;
}

// The Messerschmitt Bf 109B: a slim low-wing monoplane with a pointed inline nose, a framed
// canopy and square-cut wingtips; dark green over a pale blue belly. About 25 u across and 22 u
// long.
std::vector<Block> bf109_model() {
    std::vector<Block> m;
    m.push_back(
        taper_y(5.5f, 1.1f, -1.0f, 1.2f, 9.8f, 0.65f, -0.5f, 0.8f, kRlmGreen, Part::Engine));
    m.push_back(box(-0.55f, 0.55f, 5.6f, 8.0f, -1.7f, -0.9f, kDark, Part::Engine));
    m.push_back(box(-0.45f, 0.45f, 9.8f, 10.8f, -0.25f, 0.65f, kSpinnerColour, Part::Engine));
    m.push_back(box(-1.05f, 1.05f, -2.0f, 5.5f, 0.0f, 1.3f, kRlmGreen, Part::Fuselage));
    m.push_back(box(-1.05f, 1.05f, -2.0f, 5.5f, -1.0f, 0.0f, kRlmBlue, Part::Fuselage));
    m.push_back(
        taper_y(-2.0f, 1.05f, -1.0f, 1.3f, -10.5f, 0.3f, -0.1f, 0.6f, kRlmGreen, Part::Tail));
    m.push_back(low_wing(-1.0f, -12.65f, -0.6f, 3.8f, 0.6f, 2.8f, -1.0f, -0.45f, 1.0f,
                         Part::LeftWing, kRlmGreen));
    m.push_back(low_wing(1.0f, 12.65f, -0.6f, 3.8f, 0.6f, 2.8f, -1.0f, -0.45f, 1.0f,
                         Part::RightWing, kRlmGreen));
    m.push_back(box(-4.2f, 4.2f, -10.4f, -8.6f, 0.3f, 0.6f, kRlmGreen, Part::Tail));
    m.push_back(fin_blade(-11.0f, -8.8f, 3.2f, kRlmGreen));
    m.push_back(box(-0.55f, 0.55f, -0.2f, 2.8f, 1.3f, 2.2f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(-0.2f, 0.5f, 1.3f, 2.1f, -4.0f, 0.2f, 1.3f, 1.45f, kRlmGreen, Part::Fuselage));
    return m;
}

std::vector<Block> he51_model() {
    std::vector<Block> m;
    // The inline engine's long, pointed nose, a radiator underneath, and the spinner.
    m.push_back(
        taper_y(5.5f, 1.2f, -1.0f, 1.3f, 10.0f, 0.6f, -0.35f, 0.7f, kGreyMetal, Part::Engine));
    m.push_back(box(-0.7f, 0.7f, 5.0f, 7.0f, -2.0f, -1.0f, kDark, Part::Engine));
    m.push_back(box(-0.35f, 0.35f, 10.0f, 11.0f, -0.15f, 0.55f, kSpinnerColour, Part::Engine));
    // Fuselage and tail cone.
    m.push_back(box(-1.1f, 1.1f, -2.0f, 5.5f, -1.0f, 1.3f, kRlmGrey, Part::Fuselage));
    m.push_back(
        taper_y(-2.0f, 1.1f, -1.0f, 1.3f, -11.0f, 0.35f, -0.1f, 0.6f, kRlmGrey, Part::Tail));
    // Biplane wings: the lower ones from the fuselage, the upper ones above on struts, staggered
    // forward. Each side's upper and lower wing (and its struts) are one part.
    // The slabs are 0.8 u thick (thinner ones break up edge-on), and the lower wings have a
    // little dihedral, so a wing seen edge-on still reads as a line.
    m.push_back(slab(-1.1f, -12.5f, -1.0f, 3.0f, -1.1f, 0.8f, 0.6f, Part::LeftWing));
    m.push_back(slab(1.1f, 12.5f, -1.0f, 3.0f, -1.1f, 0.8f, 0.6f, Part::RightWing));
    m.push_back(slab(-0.3f, -14.0f, 0.2f, 4.4f, 3.0f, 0.8f, 0.0f, Part::LeftWing));
    m.push_back(slab(0.3f, 14.0f, 0.2f, 4.4f, 3.0f, 0.8f, 0.0f, Part::RightWing));
    m.push_back(strut(-8.5f, 1.6f, -0.1f, 3.0f, Part::LeftWing));
    m.push_back(strut(8.5f, 1.6f, -0.1f, 3.0f, Part::RightWing));
    m.push_back(strut(-0.8f, 1.8f, 1.3f, 3.0f, Part::Fuselage)); // the cabane
    m.push_back(strut(0.8f, 1.8f, 1.3f, 3.0f, Part::Fuselage));
    // Tailplane and fin.
    m.push_back(box(-4.5f, 4.5f, -10.6f, -8.4f, 0.1f, 0.4f, kRlmGrey, Part::Tail));
    m.push_back(taper_y(-11.2f, 0.22f, 0.4f, 3.0f, -8.4f, 0.22f, 0.4f, 0.6f, kRlmGrey, Part::Tail));
    // The open cockpit, behind the upper wing.
    m.push_back(box(-0.6f, 0.6f, -0.6f, -0.2f, 1.3f, 1.9f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, -1.7f, -0.9f, 1.3f, 2.3f, kLeather, Part::Cockpit));
    // Fixed landing gear: legs and wheels.
    m.push_back(box(-2.4f, -1.9f, 3.0f, 3.5f, -3.0f, -1.0f, kDark, Part::Fuselage));
    m.push_back(box(1.9f, 2.4f, 3.0f, 3.5f, -3.0f, -1.0f, kDark, Part::Fuselage));
    m.push_back(box(-2.6f, -2.0f, 2.4f, 4.1f, -4.0f, -2.6f, kDark, Part::Fuselage));
    m.push_back(box(2.0f, 2.6f, 2.4f, 4.1f, -4.0f, -2.6f, kDark, Part::Fuselage));
    return m;
}

namespace {

// The UK's pre-war fighters (#250, design/planes/<id>.md): silver, with one real squadron's bars
// and no national markings (owner, 2026-12-04). The dope is a little brighter and bluer than the
// He 51's grey, so the two read apart.
constexpr Rgb8 kUkSilver{196, 200, 206};
constexpr Rgb8 kUkMetal{226, 229, 232};   // the Fury's polished nose panels
constexpr Rgb8 kUkStrut{140, 144, 150};   // silver-grey struts and legs
constexpr Rgb8 kCollector{150, 104, 64};  // a Mercury's bronze exhaust collector ring
constexpr Rgb8 kNo1Red{196, 32, 36};      // No. 1 Squadron's bars (the Fury)
constexpr Rgb8 kNo74Yellow{232, 190, 40}; // No. 74's band (the Gauntlet)
constexpr Rgb8 kNo72Red{200, 36, 36};     // No. 72's bars (the Gladiator)
constexpr Rgb8 kNo72Blue{36, 64, 160};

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

} // namespace

// The Hawker Fury I (design/planes/fury1.md), from its reference drawing at 1.3 ft per u: a slim
// biplane with a pointed Kestrel nose in polished metal, a chin radiator between the gear legs, a
// flat upper wing over a smaller lower one with a little dihedral, joined by N struts. Aluminium
// dope with No. 1 Squadron's red bars along the fuselage and across the top wing, and A Flight's
// red wheel discs. 23.1 u across, 20.5 u long, 8.0 u from the wheels to the fin top.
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
        // The cabane and the gear legs, leaning out; the wheels with their discs.
        m.push_back(lean(side * 1.35f, 4.1f, 1.0f, side * 1.8f, 4.1f, 2.3f, 0.15f, 0.2f, kUkStrut,
                         Part::Fuselage));
        m.push_back(lean(side * 0.9f, 4.725f, -1.38f, side * 1.85f, 4.725f, -3.76f, 0.2f, 0.225f,
                         kUkStrut, Part::Fuselage));
        m.push_back(
            side_box(side, 2.05f, 2.46f, 3.92f, 5.5f, -4.55f, -2.97f, kDark, Part::Fuselage));
        m.push_back(paint(
            side_box(side, 2.46f, 2.5f, 4.22f, 5.2f, -4.25f, -3.27f, kNo1Red, Part::Fuselage)));
        // No. 1 Squadron's two red bars across the top wing, joined at their ends.
        m.push_back(paint(side_box(side, 0.0f, 7.44f, 4.55f, 4.82f, 3.1f, 3.15f, kNo1Red, wing)));
        m.push_back(paint(side_box(side, 0.0f, 7.44f, 3.3f, 3.57f, 3.1f, 3.15f, kNo1Red, wing)));
        m.push_back(paint(side_box(side, 7.17f, 7.44f, 3.3f, 4.82f, 3.1f, 3.15f, kNo1Red, wing)));
    }
    // And along each side of the fuselage: two bars converging aft, joined at the front by a
    // short upright one. Each is a band through the fuselage a hair proud of its sides.
    m.push_back(paint(
        taper_y(0.9f, 1.25f, 0.2f, 0.47f, -0.4f, 1.25f, 0.13f, 0.4f, kNo1Red, Part::Fuselage)));
    m.push_back(
        paint(taper_y(-0.4f, 1.15f, 0.13f, 0.4f, -6.5f, 0.5f, -0.2f, 0.07f, kNo1Red, Part::Tail)));
    m.push_back(paint(
        taper_y(0.9f, 1.25f, -1.17f, -0.9f, -0.4f, 1.25f, -1.0f, -0.73f, kNo1Red, Part::Fuselage)));
    m.push_back(paint(
        taper_y(-0.4f, 1.15f, -1.0f, -0.73f, -6.5f, 0.5f, -0.22f, 0.05f, kNo1Red, Part::Tail)));
    m.push_back(paint(box(-1.25f, 1.25f, 0.9f, 1.17f, -1.17f, 0.47f, kNo1Red, Part::Fuselage)));
    return m;
}

// The Gloster Gauntlet II (design/planes/gauntlet2.md), from its reference drawing at 1.3 ft per
// u: a two-bay biplane of equal span with rounded tips and a little dihedral on both wings, a
// Mercury radial in a ringed cowling with its bronze collector ring, an open cockpit and split
// gear. Aluminium with No. 74 Squadron's yellow band and black dogteeth along the fuselage and
// across the top wing. 25.1 u across, 20.3 u long, 8.5 u from the wheels to the top wing.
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
    // The tail cone tapers from the fuselage to the rudder. As far back as the squadron's band it
    // is three layers, silver, the band, silver; then whole.
    constexpr float kConeFront = 0.6f;
    constexpr float kBandBack = -5.5f;
    constexpr float kBandLow = -0.8f;
    constexpr float kBandHigh = 0.65f;
    // Its section at y: from y 0.6 to -7.8 it narrows from 1.27 to 0.3 u either side, its
    // underside rises from -1.75 to -0.95 and its top falls from 1.64 to 0.6.
    const auto at = [](float from, float to, float y) {
        return from + (to - from) * (0.6f - y) / 8.4f;
    };
    const auto half = [&at](float y) { return at(1.27f, 0.3f, y); };
    const auto bottom = [&at](float y) { return at(-1.75f, -0.95f, y); };
    const auto top = [&at](float y) { return at(1.64f, 0.6f, y); };
    m.push_back(taper_y(kConeFront, half(kConeFront), bottom(kConeFront), kBandLow, kBandBack,
                        half(kBandBack), bottom(kBandBack), kBandLow, kUkSilver, Part::Tail));
    m.push_back(taper_y(kConeFront, half(kConeFront), kBandHigh, top(kConeFront), kBandBack,
                        half(kBandBack), kBandHigh, top(kBandBack), kUkSilver, Part::Tail));
    constexpr float kConeBack = -7.8f;
    m.push_back(taper_y(kBandBack, half(kBandBack), bottom(kBandBack), top(kBandBack), kConeBack,
                        half(kConeBack), bottom(kConeBack), top(kConeBack), kUkSilver, Part::Tail));
    // No. 74 Squadron's band, its dogteeth as alternating yellow and black blocks.
    constexpr int kTeeth = 8;
    const float tooth = (kBandBack - kConeFront) / static_cast<float>(kTeeth);
    for (int i = 0; i < kTeeth; ++i) {
        const float y0 = kConeFront + tooth * static_cast<float>(i);
        const float y1 = kConeFront + tooth * static_cast<float>(i + 1);
        m.push_back(paint(taper_y(y0, half(y0), kBandLow, kBandHigh, y1, half(y1), kBandLow,
                                  kBandHigh, i % 2 == 0 ? kNo74Yellow : kDark, Part::Tail)));
    }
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
        // The band across the top wing, out to where the roundels were: a thin plate on its top.
        constexpr int kWingTeeth = 12;
        constexpr float kWingTooth = 9.6f / static_cast<float>(kWingTeeth);
        const auto on_top = [&upper](float x) { return upper(x) + 0.8f; };
        for (int i = 0; i < kWingTeeth; ++i) {
            const float a = kWingTooth * static_cast<float>(i);
            const float b = kWingTooth * static_cast<float>(i + 1);
            m.push_back(paint(span_slab(side, a, b, 4.4f, 5.9f, 0.05f, on_top, wing,
                                        i % 2 == 0 ? kNo74Yellow : kDark)));
        }
    }
    return m;
}

// The Gloster Gladiator I (design/planes/gladiator1.md), from its reference drawing at 1.3 ft per
// u: a single-bay biplane of equal span with rounded tips, a Mercury in a ringed cowling, the
// RAF's first enclosed cockpit, cantilever legs and a Lewis gun fairing under each lower wing.
// Aluminium with No. 72 Squadron's bars, red with a blue centre, along the fuselage and across the
// top wing, and A Flight's red wheel discs. 24.7 u across, 21.1 u long, 8.6 u from the wheels to
// the fin top.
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
    const auto on_top = [&upper](float x) { return upper(x) + 0.8f; };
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
        // The cabane and the main legs leaning out, the wheels with their red discs.
        m.push_back(lean(side * 1.43f, 4.55f, 1.0f, side * 2.55f, 4.55f, 2.3f, 0.15f, 0.25f, kDark,
                         Part::Fuselage));
        m.push_back(lean(side * 1.32f, 6.1f, -1.55f, side * 2.25f, 6.1f, -3.6f, 0.2f, 0.2f, kDark,
                         Part::Fuselage));
        m.push_back(
            side_box(side, 2.5f, 3.08f, 5.17f, 7.05f, -4.89f, -3.01f, kDark, Part::Fuselage));
        m.push_back(paint(
            side_box(side, 3.08f, 3.12f, 5.47f, 6.75f, -4.59f, -3.31f, kNo72Red, Part::Fuselage)));
        // No. 72 Squadron's bar across the top wing: red, a blue centre, red.
        for (const auto& [back, front, colour] :
             {std::tuple{4.4f, 4.8f, kNo72Red}, std::tuple{4.8f, 5.2f, kNo72Blue},
              std::tuple{5.2f, 5.6f, kNo72Red}}) {
            m.push_back(
                paint(span_slab(side, 0.0f, 7.5f, back, front, 0.05f, on_top, wing, colour)));
        }
    }
    // And along each side of the fuselage, a hair proud of it: the bar from behind the cowling to
    // where the roundel was, then narrowing to a point.
    const auto fuselage = [](float y) { return 1.22f + 0.15f * (y + 1.0f) / 8.4f + 0.03f; };
    const auto rear = [](float y) { return 1.2f - 0.44f * (-1.0f - y) / 5.2f + 0.03f; };
    for (const auto& [low, high, colour] :
         {std::tuple{-0.4f, -0.05f, kNo72Red}, std::tuple{-0.05f, 0.25f, kNo72Blue},
          std::tuple{0.25f, 0.6f, kNo72Red}}) {
        m.push_back(paint(taper_y(-1.0f, fuselage(-1.0f), low, high, 4.1f, fuselage(4.1f), low,
                                  high, colour, Part::Fuselage)));
        // The narrowing part: the bar half as deep at its start, to a point at y -4.
        constexpr float kMid = 0.1f;
        m.push_back(paint(taper_y(-1.0f, rear(-1.0f), kMid + (low - kMid) * 0.5f,
                                  kMid + (high - kMid) * 0.5f, -4.0f, rear(-4.0f), kMid, kMid,
                                  colour, Part::Tail)));
    }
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
        m.push_back(box(side * 8.0f - 0.5f, side * 8.0f + 0.5f, 2.5f, 3.5f, -4.0f, 0.4f, kDark,
                        Part::Fuselage));
        m.push_back(box(side * 8.0f - 0.8f, side * 8.0f + 0.8f, 1.5f, 4.5f, -5.8f, -3.6f, kDark,
                        Part::Fuselage));
    }
    m.push_back(box(-8.0f, 8.0f, -20.0f, -15.5f, 0.4f, 0.9f, kArmyYellow, Part::Tail));
    m.push_back(fin_blade(-21.0f, -15.5f, 7.0f, kArmyYellow));
    m.push_back(box(-0.9f, 0.9f, 8.0f, 9.0f, 2.0f, 2.9f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, 6.2f, 7.2f, 2.0f, 3.2f, kLeather, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, -4.5f, -3.5f, 2.0f, 3.0f, kLeather, Part::Cockpit));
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
        m.push_back(box(side * 9.0f - 0.5f, side * 9.0f + 0.5f, 4.0f, 5.0f, -4.0f, 0.0f, kDark,
                        Part::Fuselage));
        m.push_back(box(side * 9.0f - 1.2f, side * 9.0f + 1.2f, 2.5f, 7.0f, -6.0f, -3.6f, kRlm63,
                        Part::Fuselage));
    }
    m.push_back(box(-9.0f, 9.0f, -25.0f, -20.0f, 0.6f, 1.1f, kRlm63, Part::Tail));
    m.push_back(fin_blade(-26.5f, -19.0f, 8.0f, kRlm63));
    m.push_back(box(-1.0f, 1.0f, 9.0f, 12.0f, 1.8f, 3.0f, kGlass, Part::Cockpit));
    m.push_back(box(-0.45f, 0.45f, -3.0f, -2.0f, 1.8f, 2.8f, kLeather, Part::Cockpit));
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
