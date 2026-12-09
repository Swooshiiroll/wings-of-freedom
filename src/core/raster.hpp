#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/fighter.hpp"
#include "core/iso.hpp"

namespace wof {

// Bakes a blocky model into pixel-art sprites (design/flight.md, Look): a small software
// rasterizer, so the planes are drawn at every heading, pitch and bank without drawing each one by
// hand. Pure maths: the front end uploads the pixels.
//
// The projection is the view the ground uses (core/iso.hpp): north up, looked at from 30° above,
// and the model's own height at 1.22 px per u, so the plane looks solid. (Altitude is drawn
// squeezed, at 0.4 px per u, as the gap to the shadow.)

// A plane's attitude, in degrees: compass heading, nose-up pitch, right-wing-down bank.
struct Pose {
    float heading_deg = 0.0f;
    float pitch_deg = 0.0f;
    float bank_deg = 0.0f;
};

// Turns a point in the plane's frame into the world's (x east, y north, z up): bank about the nose,
// then pitch about the wings, then heading about the vertical.
[[nodiscard]] Vec3 pose_point(Vec3 p, const Pose& pose) noexcept;

// A sprite: w x h pixels, 0xAARRGGBB, and which block of the model each pixel shows (for tests):
// -1 empty, -2 outline, -3 a tongue of flame.
struct Sprite {
    int w = 0;
    int h = 0;
    std::vector<std::uint32_t> pixels;
    std::vector<std::int16_t> block;

    [[nodiscard]] std::uint32_t at(int x, int y) const noexcept {
        return pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                      static_cast<std::size_t>(x)];
    }
    [[nodiscard]] int block_at(int x, int y) const noexcept {
        return block[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                     static_cast<std::size_t>(x)];
    }
};

// Whether the baker draws a block half a pixel over: a block on the centreline narrower than a
// pixel (a fin, a spinner) would cover no pixel centre seen end-on, heading north or south, and
// vanish. A mark on a fin's middle-line blade (Block::blade) goes as that blade, so the two stay
// together at every size.
[[nodiscard]] bool centre_sliver(const Block& b) noexcept;

inline constexpr std::uint32_t kOutline = 0xff1a1c14u;
inline constexpr std::uint32_t kShadow = 0x60000000u; // black at 38%

// How worn each wing looks: 0 whole, 1 a few bullet holes, 2 more, 3 holed with pieces torn out
// of the trailing edge and the tip (design/damage.md). Painted in the wing's own frame, so the
// marks stay put on it whatever the attitude.
struct WingWear {
    std::uint8_t left = 0;
    std::uint8_t right = 0;

    [[nodiscard]] constexpr bool any() const noexcept { return left > 0 || right > 0; }
    friend constexpr bool operator==(const WingWear&, const WingWear&) = default;
};

// The wear for a wing's health left (0..1): from a quarter, half and three quarters damaged.
[[nodiscard]] constexpr std::uint8_t wear_level(float health) noexcept {
    return health <= 0.25f ? 3 : health <= 0.5f ? 2 : health <= 0.75f ? 1 : 0;
}

inline constexpr std::uint32_t kHole = 0xff14120eu; // a bullet hole in a wing

// Fire on a plane (design/damage.md, Visual effects), by engine (a single-engined plane's is the
// first). `stage` 1..4 while it burns, how far back the flames have crept; `scorch` 1..4 once
// it's out, how far it reached.
struct EngineBurn {
    std::uint8_t stage = 0;
    std::uint8_t scorch = 0;

    friend constexpr bool operator==(const EngineBurn&, const EngineBurn&) = default;
};

inline constexpr int kFlameFrames = 4;

struct BurnLook {
    std::array<EngineBurn, 2> engine{};
    std::uint8_t frame = 0; // the flames' animation, 0..kFlameFrames - 1

    [[nodiscard]] constexpr bool burning() const noexcept {
        return engine[0].stage > 0 || engine[1].stage > 0;
    }
    [[nodiscard]] constexpr bool any() const noexcept {
        return burning() || engine[0].scorch > 0 || engine[1].scorch > 0;
    }
    friend constexpr bool operator==(const BurnLook&, const BurnLook&) = default;
};

// How far a fire that has burned for `seconds` has crept: further at 3 s and 6 s, and to the
// cockpit at 10 s.
[[nodiscard]] constexpr std::uint8_t burn_stage(float seconds) noexcept {
    return seconds >= 10.0f ? 4 : seconds >= 6.0f ? 3 : seconds >= 3.0f ? 2 : 1;
}

inline constexpr std::uint32_t kFlameHot = 0xfffff096u; // yellow, nearest the engine
inline constexpr std::uint32_t kFlameMid = 0xffff9628u; // orange
inline constexpr std::uint32_t kFlameLow = 0xffc83c19u; // red
inline constexpr std::uint32_t kSoot = 0xff261f1au;     // charred skin

// Draws the model's blocks that show with `parts` (core/fighter.hpp's shows(): its part is there,
// and what it hangs from, so a twin's engine goes with its lost wing, and its fire with it), posed,
// with its origin at pixel (ox, oy) of a w x h sprite: z-buffered, flat-shaded by a fixed sun from
// the upper left, with a 1 px dark outline.
[[nodiscard]] Sprite render_model(const std::vector<Block>& model, const Pose& pose, int w, int h,
                                  float ox, float oy, std::uint32_t parts = kAllParts,
                                  WingWear wear = {}, const BurnLook& burn = {});

// The same without the 1 px dark outline, for small things (a bomb) where it would eat the shape.
[[nodiscard]] Sprite render_model_plain(const std::vector<Block>& model, const Pose& pose, int w,
                                        int h, float ox, float oy);

// The model's shadow: the posed model (the blocks that show with `parts`) flattened onto the
// ground, as a see-through dark shape with its origin (the point under the plane) at pixel (ox,
// oy).
[[nodiscard]] Sprite render_shadow(const std::vector<Block>& model, const Pose& pose, int w, int h,
                                   float ox, float oy, std::uint32_t parts = kAllParts,
                                   WingWear wear = {});

// Straight-on views of a model, for checking it against a reference drawing (tools/plane-ref), in
// the model's frame (x toward the right wingtip, y toward the nose, z up): from the left with the
// nose to the left, from above with the nose up, and from ahead.
enum class OrthoView : std::uint8_t { Side, Top, Front };
inline constexpr std::array<OrthoView, 3> kOrthoViews{OrthoView::Side, OrthoView::Top,
                                                      OrthoView::Front};

// The model seen straight on at `px_per_u` pixels to the u, its origin at pixel (ox, oy) of a
// w x h sprite: z-buffered, flat-shaded by a light from the viewer's upper left, with the 1 px dark
// outline.
[[nodiscard]] Sprite render_ortho(const std::vector<Block>& model, OrthoView view, int w, int h,
                                  float ox, float oy, float px_per_u);

// The three views side by side, left to right side, top, front (--model-views). Each is a square
// panel 2 * half_u across with the model's origin at its centre, on a grid: a line every u (when
// it's at least 4 px), a heavier one every 10 u, and the axes through the origin. The line for
// u = k is pixel column ox + k * px_per_u, and pixel row oy - k * px_per_u. Where two blocks meet,
// the edge is drawn darker, so the blocks can be told apart. tools/plane-ref/draw.ps1 draws
// references in exactly this layout.
struct ViewsLayout {
    int px_per_u = 8;
    int half_u = 40;
    int margin = 16; // pixels around and between the panels
};
[[nodiscard]] constexpr int views_panel_px(const ViewsLayout& l) noexcept {
    return 2 * l.half_u * l.px_per_u;
}
// Panel `view`'s origin, in the sheet's pixels.
[[nodiscard]] constexpr std::array<int, 2> views_origin(OrthoView view,
                                                        const ViewsLayout& l) noexcept {
    const int i = static_cast<int>(view);
    return {l.margin + i * (views_panel_px(l) + l.margin) + l.half_u * l.px_per_u,
            l.margin + l.half_u * l.px_per_u};
}
inline constexpr std::uint32_t kViewsMargin = 0xff57534au;
inline constexpr std::uint32_t kViewsPaper = 0xffe9e4d6u;
inline constexpr std::uint32_t kViewsMinor = 0xffd3cbb6u;
inline constexpr std::uint32_t kViewsMajor = 0xffa99e84u;
inline constexpr std::uint32_t kViewsAxis = 0xff6b6150u;
[[nodiscard]] Sprite model_views(const std::vector<Block>& model, const ViewsLayout& layout);

// A falling plane tumbles through every attitude, far past the poses baked in advance, so those
// are drawn as they're first needed: to the nearest of 32 headings, 5 degrees of pitch (so a nose
// going slowly over is smooth) and 15 of bank.
inline constexpr float kTumblePitchStepDeg = 5.0f;
inline constexpr float kTumbleBankStepDeg = 15.0f;
// A tail-less plane's end-over-end flip is drawn in these coarser pitch steps, as chunky as the
// roll, so it reads like the other falls (owner, 2026-12-01).
inline constexpr float kTumbleFlipStepDeg = 15.0f;
struct TumbleKey {
    int heading = 0; // 0..31
    int pitch = 0;   // 0..71, from level
    int bank = 0;    // 0..23, from level

    friend constexpr bool operator==(const TumbleKey&, const TumbleKey&) = default;
};
// `pitch_step_deg`: a multiple of kTumblePitchStepDeg to snap the pitch to.
[[nodiscard]] TumbleKey tumble_key(const Pose& pose,
                                   float pitch_step_deg = kTumblePitchStepDeg) noexcept;
[[nodiscard]] Pose tumble_pose(const TumbleKey& key) noexcept;

} // namespace wof
