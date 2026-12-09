#pragma once

#include <vector>

#include "core/fighter.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

namespace wof {

// The falling bomb (design/bomb_effects.md): a blocky original general-purpose bomb, one shape per
// nation, baked by the same baker as the planes. No SDL.

// A 100 lb bomb's model is this long, in u: about 8 px across the view (`look.bomb_px`).
inline constexpr float kBombLengthU = 6.0f;
inline constexpr float kBombPx = 8.0f;

// The model for a bomb of `weight_lb` dropped by a plane of `nation`, with its nose along +y and
// its middle at the origin. Germany's is the slim SC bomb (dark grey, cross fins inside a ring);
// the UK's the British GP one (a buff yellow teardrop, red nose band and light green body band, a
// long tail cone and a round drum fin no wider than the body); every other nation's is the fat
// AN-M style one (olive drab, yellow nose band, a square box fin).
// It scales with the cube root of the weight, like its blast, and with `px_100lb`, how many
// pixels long a 100 lb bomb is drawn (the model is drawn bigger than real so it can be read).
[[nodiscard]] std::vector<Block> bomb_model(Nation nation, float weight_lb,
                                            float px_100lb = kBombPx);

// How the baker draws a bomb (core/raster's Drawn) at `scale` of its full size step: without the
// thin blocks' skeletons, so the bombs look as approved (the owner's decision of 2026-12-09, #300).
[[nodiscard]] constexpr Drawn bomb_drawn(float scale = 1.0f) noexcept {
    return Drawn{.scale = scale, .skeletons = false};
}

// How a bomb with this velocity (u/s, z up) is posed: its nose along its path as it's drawn. The
// model's own height is drawn taller than altitude (core/iso.hpp), so the drawn nose is shallower
// than the path's real angle. Straight down has no heading to take, so it points north.
[[nodiscard]] Pose bomb_pose(float vx, float vy, float vz) noexcept;

// The side of the square sprite cell a baked pose of `model` needs.
[[nodiscard]] int bomb_cell_px(const std::vector<Block>& model) noexcept;

// A falling bomb is baked pose by pose as it's first seen, to the nearest of 32 headings and 5
// degrees of pitch (from straight down to straight up), so the same few sprites are reused.
inline constexpr int kBombHeadings = 32;
inline constexpr float kBombPitchStepDeg = 5.0f;
inline constexpr int kBombPitches = 37; // -90 .. +90 in 5 degree steps
struct BombPoseKey {
    int heading = 0; // 0..31, clockwise from north
    int pitch = 0;   // 0..36; 0 is straight down, 18 level

    friend constexpr bool operator==(const BombPoseKey&, const BombPoseKey&) = default;
};
[[nodiscard]] BombPoseKey bomb_pose_key(const Pose& pose) noexcept;
[[nodiscard]] Pose bomb_pose_of(const BombPoseKey& key) noexcept;

// A bomb's weight from its blast radius: blast_of (core/weapons.hpp) the other way round, given the
// 100 lb blast's radius.
[[nodiscard]] float bomb_weight_lb(float blast_radius_u, float radius_100lb_u) noexcept;

} // namespace wof
