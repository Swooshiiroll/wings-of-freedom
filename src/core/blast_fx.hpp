#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

#include "core/canvas.hpp"
#include "core/dither.hpp"
#include "core/iso.hpp"

namespace wof {

// A bomb's blast (design/bomb_effects.md): a flash, a fireball cooling through orange and red, dirt
// flecks, a faint ring running out to the damage radius and a column of smoke, in the dithered
// pixel style of the smoke and fire (core/dither.hpp): hard pixels, never see-through. Everything
// is a function of the blast radius, its age and a seed, so a screenshot is repeatable, and none
// of it knows what made the blast: a crash can use it later. No SDL.

inline constexpr float kBlastFlashS = 0.10f;
inline constexpr float kBlastRingS = 0.5f;
inline constexpr float kBlastFireS = 1.0f; // the fireball, and about when the flecks have landed
inline constexpr float kBlastS = 4.0f;     // the smoke has gone by here

// One round puff of fire or smoke: its middle as an offset from the blast's ground point (u, z up),
// its radius, its two tones (the lower half is drawn darker) and the share of its pixels the
// dither keeps.
struct BlastPuff {
    float dx = 0.0f;
    float dy = 0.0f;
    float dz = 0.0f;
    float radius_u = 0.0f;
    Colour light = 0;
    Colour dark = 0;
    float cover = 1.0f;
};

// A piece of dirt thrown up, as an offset from the ground point.
struct BlastFleck {
    float dx = 0.0f;
    float dy = 0.0f;
    float dz = 0.0f;
    Colour colour = 0;
};

struct BlastShape {
    std::vector<BlastPuff> puffs; // smoke, then fire, then the flash: drawn in order
    std::vector<BlastFleck> flecks;
    float ring_u = 0.0f; // the shock ring's radius on the ground; 0 when there's none
    float ring_cover = 0.0f;

    [[nodiscard]] bool empty() const noexcept {
        return puffs.empty() && flecks.empty() && ring_u <= 0.0f;
    }
};

inline constexpr Colour kBlastRing = rgb(255, 196, 120);

// The blast of radius `radius_u` (100 lb: 20 u), `age_s` seconds after it went off; seed varies
// one blast from another. Empty from kBlastS on.
[[nodiscard]] BlastShape blast_shape(float radius_u, float age_s, std::uint32_t seed);

// Calls `pixel(x, y, colour)` for each pixel of the shape drawn with its ground point at screen
// (cx, cy), `scale` px per u (the depth scale at the ground). A blast is a volume, so its height is
// drawn at the model height scale (core/iso.hpp), like a plane's, not at altitude's squeezed one.
// The dither is anchored at (anchor_x, anchor_y), a point fixed to the ground, so it doesn't
// shimmer as the view moves.
template <typename Pixel>
void blast_pixels(const BlastShape& shape, int cx, int cy, float scale, int anchor_x, int anchor_y,
                  Pixel&& pixel) {
    constexpr float kRoot2 = std::numbers::sqrt2_v<float>;
    // The ring lies flat on the ground: a circle seen from 30 degrees is a 2:1 ellipse.
    if (shape.ring_u > 0.0f && shape.ring_cover > 0.0f) {
        const float a = kRoot2 * shape.ring_u * scale;
        const float b = 0.5f * kRoot2 * shape.ring_u * scale;
        const int steps =
            std::max(16, static_cast<int>(std::ceil(6.2832f * std::max(a, b) * 1.5f)));
        for (int i = 0; i < steps; ++i) {
            const float ang = 6.2831853f * static_cast<float>(i) / static_cast<float>(steps);
            const int x = cx + static_cast<int>(std::lround(a * std::cos(ang)));
            const int y = cy + static_cast<int>(std::lround(b * std::sin(ang)));
            if (dither_threshold(x - anchor_x, y - anchor_y) <= shape.ring_cover) {
                pixel(x, y, kBlastRing);
            }
        }
    }
    for (const BlastPuff& p : shape.puffs) {
        const ScreenPt at = to_screen(p.dx, p.dy);
        const int px = cx + static_cast<int>(std::lround(at.x * scale));
        const int py =
            cy + static_cast<int>(std::lround((at.y - p.dz * kModelHeightPxPerU) * scale));
        ribbon_pixels(px, py, p.radius_u * scale, p.cover, anchor_x, anchor_y,
                      [&](int x, int y, bool low) { pixel(x, y, low ? p.dark : p.light); });
    }
    for (const BlastFleck& f : shape.flecks) {
        const ScreenPt at = to_screen(f.dx, f.dy);
        pixel(cx + static_cast<int>(std::lround(at.x * scale)),
              cy + static_cast<int>(std::lround((at.y - f.dz * kModelHeightPxPerU) * scale)),
              f.colour);
    }
}

// The same, painted on a canvas.
void paint_blast(Canvas& c, const BlastShape& shape, int cx, int cy, float scale, int anchor_x = 0,
                 int anchor_y = 0);

// The jolt a blast gives the view of a plane `distance_u` from it (design/bomb_effects.md): a pixel
// or two for about a third of a second, bigger for a closer or heavier blast, and none beyond four
// times the radius (owner, 2026-12-03: twice was too short). `tick` alternates its direction.
struct ShakePx {
    int x = 0;
    int y = 0;

    friend constexpr bool operator==(const ShakePx&, const ShakePx&) = default;
};
inline constexpr float kBlastShakeS = 0.33f;
inline constexpr float kBlastShakeFullR = 1.4f;  // full strength within this many blast radii
inline constexpr float kBlastShakeRangeR = 4.0f; // and none from this many
[[nodiscard]] ShakePx blast_shake(float distance_u, float radius_u, float age_s,
                                  std::uint32_t tick) noexcept;

} // namespace wof
