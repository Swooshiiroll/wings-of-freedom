#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/fighter.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

namespace wof {

// A crash site's wreck (design/crash_sites.md): the plane's own model in its own paint, crumpled by
// how steeply it hit, the bits it shed, and the charring of its fire. Pure maths on blocks for the
// sprite baker's thread: no SDL, nothing shared. Every wreck is drawn from a seed, so no two match
// and a screenshot repeats.

// The crash angle (how steeply the nose pointed down at impact, in degrees) picks the look: Steep
// over kWreckSteepDeg, Shallow under kWreckShallowDeg, Middle between them with both ends
// included (exactly 50 and exactly 20 are Middle).
inline constexpr float kWreckSteepDeg = 50.0f; // (start); the tuning keys come with the game wiring
inline constexpr float kWreckShallowDeg = 20.0f; // (start)

enum class WreckLook : std::uint8_t {
    Steep,   // nose buried, tail sticking up, wings crumpled
    Middle,  // nose dug in, tail low, wings bent
    Shallow, // flat on its belly, propeller bent, wings bent
};

[[nodiscard]] constexpr WreckLook wreck_look(float angle_deg) noexcept {
    if (angle_deg > kWreckSteepDeg) {
        return WreckLook::Steep;
    }
    return angle_deg < kWreckShallowDeg ? WreckLook::Shallow : WreckLook::Middle;
}

// A crumpled plane, lying on the ground. Its frame: y along the heading it crashed on, x to the
// right of it, z up from the ground (z = 0), the plane's own origin above (0, 0). Nothing of it is
// below the ground: what went in is cut away.
struct Wreck {
    std::vector<Block> blocks;
    // Where its fire starts (design/crash_sites.md, The fire): the middle of each engine, in the
    // same frame (a buried engine's is below the ground): both on a twin, the tail on a jet.
    std::array<Vec3, 2> fire{};
    int fires = 0;
    WreckLook look = WreckLook::Middle;
};

// `model` (core/fighter.hpp) crumpled into a wreck of `look`. Parts not in `parts` (part_bit), lost
// in the air, stay missing; a twin keeps both engines. `jet`: no propeller, and the fire starts at
// the tail. Steep: pitched nose down about 60 degrees, the nose cut off at the ground, the tail up,
// the wings broken and folded down and forward (a biplane's upper wing slumped onto the lower).
// Middle: pitched down about 18 degrees, the nose dug in to the back of the engine (one blade of
// the propeller sticking up), the back broken so the tail droops low, the wings bent. Shallow:
// flat on its belly, the propeller's blades bent, the wings bent up, the tail kinked aside. Every
// corner is knocked about a little; wings and the tail are pressed flat where they meet the
// ground, never cut off. The model itself is not changed.
[[nodiscard]] Wreck crumple(const std::vector<Block>& model, WreckLook look, std::uint32_t parts,
                            std::uint32_t seed, bool jet = false);

// The bent propeller's blades on a Middle or Shallow wreck (detail blocks of the engine's part).
inline constexpr Rgb8 kBladeColour{132, 132, 126};

// The same for a plane of the roster, by its model and whether it's a jet.
[[nodiscard]] Wreck wreck_of(PlaneId id, WreckLook look, std::uint32_t parts, std::uint32_t seed);

// The pose to draw a wreck's blocks at: turned to the heading it crashed on. The crumpling is in
// the blocks, so pitch and bank are level.
[[nodiscard]] constexpr Pose wreck_pose(float heading_deg) noexcept {
    return {heading_deg, 0.0f, 0.0f};
}

// The wreck's blocks blackened by its fire (design/crash_sites.md, The fire): 0 is exactly its
// paint, 1 a burnt shell. The char spreads from the fire's start (Wreck::fire) outward, so the
// blocks nearest it go first; each block's colour only ever darkens, toward kSoot (a little ashen
// on some blocks, so the shell still shows its shape).
[[nodiscard]] std::vector<Block> char_model(const Wreck& wreck, float char01);
// How charred one block of the wreck is at `char01`, 0..1 (char_model's blend).
[[nodiscard]] float block_char(const Wreck& wreck, const Block& block, float char01) noexcept;

// The pieces a crash strews behind the wreck (design/crash_sites.md, The wreck): none for Steep, a
// few close for Middle, a trail for Shallow, more and farther the shallower the angle. Big ones
// (one or two at most) are a wheel, a propeller or a piece of wing; on a jet, a tail fin. The rest
// are panels and fragments in the plane's colours, and on a jet an intake lip; a jet has no
// propeller.
enum class BitKind : std::uint8_t {
    Panel,
    Fragment,
    Wheel,
    Propeller,
    WingPiece,
    TailFin,
    IntakeLip
};

[[nodiscard]] constexpr bool big_bit(BitKind k) noexcept {
    switch (k) {
    case BitKind::Wheel:
    case BitKind::Propeller:
    case BitKind::WingPiece:
    case BitKind::TailFin:
        return true;
    case BitKind::Panel:
    case BitKind::Fragment:
    case BitKind::IntakeLip:
        return false;
    }
    return false;
}

// Whether a bit is drawn with the baker's dark outline (render_model) or without it
// (render_model_plain): the big pieces of the plane with it; the small ones without, where it would
// eat the shape, and the wheel, which is dark already.
[[nodiscard]] constexpr bool outlined_bit(BitKind k) noexcept {
    return big_bit(k) && k != BitKind::Wheel;
}

struct WreckBit {
    BitKind kind = BitKind::Panel;
    float dx = 0.0f; // where it lies from the wreck's origin, in u on the ground: x east, y north
    float dy = 0.0f;
    std::vector<Block> blocks; // its own small model, lying on the ground (z = 0 under it)
    Pose pose;                 // to draw it at: the heading it came to rest at, level
};

// Very shallow (0 degrees): 9 or 10 bits over about three plane lengths; at kWreckShallowDeg about
// 5 over under two; Middle 3 or 4 down to 1 or 2, within a plane length; Steep none.
inline constexpr float kWreckTrailLengths = 3.0f; // a very shallow crash's trail, in plane lengths

// The bits of a wreck of `model` (for its colours, its length and its gear) that crashed at
// `angle_deg` with the look `look` (wreck_look of the angle) on `heading_deg`: the trail lies
// behind it, opposite its heading.
[[nodiscard]] std::vector<WreckBit> wreck_bits(const std::vector<Block>& model, bool jet,
                                               WreckLook look, float angle_deg, float heading_deg,
                                               std::uint32_t seed);

// A plane's length along y (nose to tail), in u.
[[nodiscard]] float model_length(const std::vector<Block>& model) noexcept;

} // namespace wof
