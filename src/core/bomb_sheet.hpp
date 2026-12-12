#pragma once

#include "core/bomb_model.hpp"
#include "core/canvas.hpp"

namespace wof {

// The mock-up picture of the bomb look (design/bomb_effects.md), saved by `--bomb-sheet`: the US,
// German and UK bombs at three weights and four poses, from just released to nearly down, on
// pasture green, drawn at 1x by the real baker and enlarged so the pixels can be judged. No SDL.
//
// `px_100lb` is how many pixels long a 100 lb bomb is drawn (`look.bomb_px`), and no bomb is drawn
// shorter than `min_px` (`look.bomb_min_px`).
[[nodiscard]] Canvas bomb_sheet(float px_100lb = kBombLookPx, float min_px = kBombMinPx);

} // namespace wof
