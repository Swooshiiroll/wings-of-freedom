#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/iso.hpp"

namespace wof {

// Something 30,000 ft (look.zoom_height_u) above you is drawn this much bigger (design/planes.md,
// Height).
inline constexpr float kMaxGrowth = 1.5f;

// How big something at height `z` is drawn when the player's plane (the camera's eye) is at
// `eye_z` (design/planes.md, Height): full size at the player's height, shrinking the further
// below it is, down to `at_ceiling` for the ground seen from `ceiling` (30,000 ft,
// look.zoom_height_u), and growing the further above, up to kMaxGrowth. Further below than that it
// goes on shrinking, to `at_top` for something `top` below (the game's 65,000 ft ceiling); with no
// `top`, it stops.
[[nodiscard]] constexpr float depth_scale(float z, float eye_z, float ceiling, float at_ceiling,
                                          float top = 0.0f, float at_top = 0.0f) noexcept {
    if (ceiling <= 0.0f) {
        return 1.0f;
    }
    const float below = (eye_z - z) / ceiling; // in ceilings; negative when above
    if (below > 1.0f && top > ceiling) {
        const float further = std::min(1.0f, (eye_z - z - ceiling) / (top - ceiling));
        return at_ceiling + (std::min(at_top, at_ceiling) - at_ceiling) * further;
    }
    const float k =
        below >= 0.0f ? 1.0f - (1.0f - at_ceiling) * below : 1.0f - (kMaxGrowth - 1.0f) * below;
    return std::clamp(k, at_ceiling, kMaxGrowth);
}

// The plane sprites' sizes (design/planes.md): a depth scale rounded to the nearest 1/8, from 1/4
// to 3/2, each baked as crisp pixel art. Returned as eighths (2..12).
inline constexpr int kMinSizeStep = 2;
inline constexpr int kFullSizeStep = 8;
inline constexpr int kMaxSizeStep = 12;

[[nodiscard]] inline int size_step(float k) noexcept {
    return std::clamp(static_cast<int>(std::lround(k * 8.0f)), kMinSizeStep, kMaxSizeStep);
}

// How much of its height a point `below` u under your height (`eye_z`) drops in the view, as a
// share of the iso projection's 0.4 px a u: 1 at your height, the ground's own scale `ground_k`
// at the ground, and in between falling as a real perspective does, 1 / (1 + b × below), so the
// drop drawn only ever grows the further down a point is (#324). The sizes' depth_scale falls in
// a straight line instead: below × depth_scale stops growing 20,000 ft under you, so a bomb
// dropped from higher stopped, crept back up the view and then landed.
[[nodiscard]] constexpr float drop_scale(float below, float eye_z, float ground_k) noexcept {
    if (below <= 0.0f || eye_z <= 0.0f || ground_k <= 0.0f || ground_k >= 1.0f) {
        return 1.0f;
    }
    const float b = (1.0f / ground_k - 1.0f) / eye_z;
    return 1.0f / (1.0f + b * std::min(below, eye_z));
}

// Where the world lands in the view (design/planes.md, Height). The iso projection is the
// parallel projection along the camera's axis, so the world at each height is a copy of itself
// scaled about the focus: a point lands at centre + (iso(x, y, z) − focus) × depth_scale(z).
// Your plane's height is drawn full size, the ground (and everything else) by its depth. Between
// your height and the ground, the drop down the view from your height goes by drop_scale
// instead, so what falls keeps falling down the view (#324); across, and at the ground and above
// you, nothing changes.
struct ViewXf {
    ScreenPt focus;           // the iso pixel the world is scaled about
    float eye_z = 0.0f;       // the player's height: drawn full size
    float ceiling = 600.0f;   // 30,000 ft (look.zoom_height_u): the ground's size there
    float at_ceiling = 0.25f; // is at_ceiling
    float cx = 0.0f;          // where the focus is drawn, in view pixels: the view's middle,
    float cy = 0.0f;          // or a little above or below it (core/camera.hpp, framing_of)
    float top = 0.0f;         // the highest any plane goes, and the ground's size from there
    float at_top = 0.0f;

    [[nodiscard]] float scale_at(float z) const noexcept {
        return depth_scale(z, eye_z, ceiling, at_ceiling, top, at_top);
    }

    // A world point (x east, y north, z up, in u) in view pixels.
    [[nodiscard]] ScreenPt at(float x, float y, float z) const noexcept {
        const float k = scale_at(z);
        if (z <= 0.0f || z >= eye_z) {
            const ScreenPt s = to_screen(x, y, z);
            return {(s.x - focus.x) * k + cx, (s.y - focus.y) * k + cy};
        }
        // The point at your height, scaled by this one's depth, then dropped down the view.
        const ScreenPt level = to_screen(x, y, eye_z);
        const float below = eye_z - z;
        const float drop = kHeightPxPerU * below * drop_scale(below, eye_z, scale_at(0.0f));
        return {(level.x - focus.x) * k + cx, (level.y - focus.y) * k + drop + cy};
    }
};

// The view for a focus, the player's height and a view size. The focus is snapped so that the
// player's height lands on whole pixels (crisp pixel art at full size).
[[nodiscard]] inline ViewXf make_view(ScreenPt focus, float eye_z, float ceiling, float at_ceiling,
                                      int view_w, int view_h, float drop = 0.0f, float top = 0.0f,
                                      float at_top = 0.0f) noexcept {
    ViewXf v;
    v.cx = static_cast<float>(view_w) * 0.5f;
    v.cy = static_cast<float>(view_h) * 0.5f + drop;
    v.focus = {std::round(focus.x - v.cx) + v.cx, std::round(focus.y - v.cy) + v.cy};
    v.eye_z = eye_z;
    v.ceiling = ceiling;
    v.at_ceiling = at_ceiling;
    v.top = top;
    v.at_top = at_top;
    return v;
}

// The ground at 30,000 ft (look.zoom_height_u) changes level: below it the near ground (one pixel
// to the iso pixel), above it the far ground (one to every other iso pixel, which keeps the tiles
// to make about as many). The two are filtered differently, so switching at once showed as a sudden
// blur (#341). Instead the game cross-fades them over kBlendHalf ceilings either side of 30,000 ft.
// How far through that: 0 is the near ground alone, 1 the far ground alone, a smooth step between
// (0.5 at 30,000 ft). Always 0 if the game has no ceiling above 30,000 ft (`top`).
inline constexpr float kBlendHalf = 0.2f;

[[nodiscard]] constexpr float ground_blend(float eye_z, float ceiling, float top) noexcept {
    if (ceiling <= 0.0f || top <= ceiling) {
        return 0.0f;
    }
    const float t =
        std::clamp((eye_z / ceiling - (1.0f - kBlendHalf)) / (2.0f * kBlendHalf), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Which ground the view is about to need, so the game can make its tiles a few a frame ahead of
// being drawn (#341), instead of all in the one frame they first are:
//   Far:  from 0.7 ceilings up to the top of the cross-fade: the far ground, for the climb.
//   Near: from the top of the cross-fade up to 1.5 ceilings: the near ground, for the dive back.
enum class GroundWarm : std::uint8_t { None, Far, Near };
inline constexpr float kWarmFarFrom = 0.7f;  // ceilings
inline constexpr float kWarmNearUpTo = 1.5f; // ceilings

[[nodiscard]] constexpr GroundWarm ground_to_warm(float eye_z, float ceiling, float top) noexcept {
    if (ceiling <= 0.0f || top <= ceiling) {
        return GroundWarm::None;
    }
    const float up = 1.0f + kBlendHalf;
    if (eye_z > kWarmFarFrom * ceiling && eye_z < up * ceiling) {
        return GroundWarm::Far;
    }
    return eye_z >= up * ceiling && eye_z < kWarmNearUpTo * ceiling ? GroundWarm::Near
                                                                    : GroundWarm::None;
}

// The pixels of a ground level (one pixel every `step` iso pixels, 1 for the near ground) the view
// shows at the top of the cross-fade, 1.2 ceilings (36,000 ft), where both levels are drawn and the
// ground is seen smallest: its top-left corner and size, with a margin of 4 pixels. The tiles of
// the level about to be drawn are warmed over it.
struct WarmRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    friend constexpr bool operator==(const WarmRect&, const WarmRect&) = default;
};

[[nodiscard]] inline WarmRect warm_rect(const ViewXf& xf, int view_w, int view_h,
                                        int step) noexcept {
    // A level pixel's size in the view there.
    const float wide = depth_scale(0.0f, (1.0f + kBlendHalf) * xf.ceiling, xf.ceiling,
                                   xf.at_ceiling, xf.top, xf.at_top) *
                       static_cast<float>(step);
    const float f = 1.0f / static_cast<float>(step);
    return {static_cast<int>(std::floor(xf.focus.x * f - xf.cx / wide)) - 4,
            static_cast<int>(std::floor(xf.focus.y * f - xf.cy / wide)) - 4,
            static_cast<int>(static_cast<float>(view_w) / wide) + 8,
            static_cast<int>(static_cast<float>(view_h) / wide) + 8};
}

} // namespace wof
