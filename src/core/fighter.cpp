#include "core/fighter.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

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
