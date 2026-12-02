#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace wof {

// The dithered ribbon that smoke and fuel spray trail (design/damage.md, Visual effects): hard
// pixels that thin out in a checker pattern, never see-through. No SDL.

// The 4 x 4 ordered pattern: each pixel's threshold, in (0, 1).
[[nodiscard]] constexpr float dither_threshold(int x, int y) noexcept {
    constexpr std::array<int, 16> kOrder = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    const int at = ((y & 3) << 2) | (x & 3);
    return (static_cast<float>(kOrder[static_cast<std::size_t>(at)]) + 0.5f) / 16.0f;
}

// One puff of the ribbon: its radius in art pixels at your height, and the share of its pixels
// drawn.
struct RibbonPuff {
    float radius = 0.0f;
    float cover = 0.0f;
};

// A puff `t` of the way through its life (0..1). `thickness` scales it: heavier smoke is bigger.
[[nodiscard]] constexpr RibbonPuff ribbon_puff(float t, float thickness) noexcept {
    const float age = std::clamp(t, 0.0f, 1.0f);
    return {(2.5f + 4.0f * age) * thickness, 1.0f - 0.96f * age};
}

// A puff of the fuel spray's ribbon: a broken thread at a small leak, thicker and denser the
// worse the fuselage is holed (`strength` 0..1, core/damage.hpp's leak_strength).
[[nodiscard]] constexpr RibbonPuff spray_puff(float t, float strength) noexcept {
    const float s = std::clamp(strength, 0.0f, 1.0f);
    const RibbonPuff puff = ribbon_puff(t, 0.1f + 0.75f * s);
    return {puff.radius, puff.cover * (0.5f + 0.5f * s)};
}

// Calls `pixel(x, y, under)` for each pixel of a puff centred on (cx, cy) that the pattern keeps;
// `under` is its lower half, drawn darker. The pattern is anchored at (anchor_x, anchor_y), a
// point fixed to the ground, so it doesn't shimmer as the view moves and neighbouring puffs
// share it.
template <typename Pixel>
void ribbon_pixels(int cx, int cy, float radius, float cover, int anchor_x, int anchor_y,
                   Pixel&& pixel) {
    const int reach = static_cast<int>(std::ceil(radius));
    for (int dy = -reach; dy <= reach; ++dy) {
        for (int dx = -reach; dx <= reach; ++dx) {
            if (static_cast<float>(dx * dx + dy * dy) > radius * radius) {
                continue;
            }
            const int x = cx + dx;
            const int y = cy + dy;
            if (dither_threshold(x - anchor_x, y - anchor_y) <= cover) {
                pixel(x, y, dy > 0);
            }
        }
    }
}

} // namespace wof
