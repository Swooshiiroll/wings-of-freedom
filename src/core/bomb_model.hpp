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
// every other nation's is the fat AN-M style one (olive drab, yellow nose band, a square box fin).
// It scales with the cube root of the weight, like its blast, and with `px_100lb`, how many
// pixels long a 100 lb bomb is drawn (the model is drawn bigger than real so it can be read).
[[nodiscard]] std::vector<Block> bomb_model(Nation nation, float weight_lb,
                                            float px_100lb = kBombPx);

// How a bomb with this velocity (u/s, z up) is posed: its nose along its path as it's drawn. The
// model's own height is drawn taller than altitude (core/iso.hpp), so the drawn nose is shallower
// than the path's real angle. Straight down has no heading to take, so it points north.
[[nodiscard]] Pose bomb_pose(float vx, float vy, float vz) noexcept;

// The side of the square sprite cell a baked pose of `model` needs.
[[nodiscard]] int bomb_cell_px(const std::vector<Block>& model) noexcept;

} // namespace wof
