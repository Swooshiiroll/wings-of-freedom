#pragma once

#include <vector>

#include "core/fighter.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

namespace wof {

// The falling bomb (design/bomb_effects.md): a blocky original general-purpose bomb, one shape per
// nation, baked by the same baker as the planes. No SDL.

// A 100 lb bomb's model is built this long, in u, which is about kBombPx pixels across the view;
// `px_100lb` scales it from there.
inline constexpr float kBombLengthU = 6.0f;
inline constexpr float kBombPx = 8.0f;
// Its real size: the AN-M30's 40.4 in on the planes' scale (1.3 ft per u) is 2.6 u, about 3.5 px.
inline constexpr float kBombRealPx = 3.5f;
// As the game draws it: a little bigger than real (owner, 2026-12-09, #305). `look.bomb_px`
// starts here.
inline constexpr float kBombLookPx = 4.5f;
// No bomb is drawn shorter than this, at any size step, so small and far bombs stay visible
// (`look.bomb_min_px`).
inline constexpr float kBombMinPx = 3.0f;

// The `px_100lb` a bomb of `weight_lb` is modelled at, drawn at `scale` of its full size step:
// `px_100lb` scaled, but never so small that the bomb itself comes out shorter than `min_px`.
// Only the length is held up: the bomb keeps its shape.
[[nodiscard]] float bomb_px_at(float weight_lb, float px_100lb, float min_px, float scale) noexcept;

// The model for a bomb of `weight_lb` dropped by a plane of `nation`, with its nose along +y and
// its middle at the origin. Germany's is the slim SC bomb (dark grey, cross fins inside a ring);
// the UK's the British GP one (a buff yellow teardrop, red nose band and light green body band, a
// long tail cone and a round drum fin no wider than the body); every other nation's is the fat
// AN-M style one (olive drab, yellow nose band, a square box fin).
// It scales with the cube root of the weight, like its blast (which matches real bombs closely),
// and with `px_100lb`, how many pixels long a 100 lb bomb is drawn: its real size by default.
[[nodiscard]] std::vector<Block> bomb_model(Nation nation, float weight_lb,
                                            float px_100lb = kBombRealPx);

// How the baker draws a bomb (core/raster's Drawn) at `scale` of its full size (bomb_px_at's px
// over look.bomb_px, which the floor can raise above the step's share): with the thin blocks'
// skeletons, so a bomb under a pixel across never vanishes at any angle (owner, 2026-12-09, #305;
// in #300, when bombs were drawn bigger, they had none).
[[nodiscard]] constexpr Drawn bomb_drawn(float scale = 1.0f) noexcept {
    return Drawn{.scale = scale, .skeletons = true};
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
