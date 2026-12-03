#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

#include "core/blast_fx.hpp"
#include "core/canvas.hpp"
#include "core/iso.hpp"
#include "core/raster.hpp"
#include "core/wreck.hpp"

namespace wof {

// What a crash site does around its wreck (design/crash_sites.md): the burnt patch it lies on, the
// impact (the bombs' pixel blast, sized by the plane), the wreck's fire for two minutes and its
// black smoke column for five. Everything is a function of the wreck (or the plane's size), the
// age in simulation seconds and a seed, so a screenshot repeats. No SDL; nothing shared.

// --- Where the wreck lies ------------------------------------------------------------------------

// A wreck's spread on the ground, in its own frame (core/wreck.hpp): the middle of its footprint,
// how far its blocks reach from that middle across the ground, and its highest point.
struct WreckExtent {
    float mx = 0.0f;
    float my = 0.0f;
    float reach_u = 0.0f;
    float top_u = 0.0f;
};
[[nodiscard]] WreckExtent wreck_extent(const Wreck& wreck) noexcept;

// --- The burnt patch -----------------------------------------------------------------------------

// Scorched ground under and around the wreck: its middle as an offset from the wreck's origin (u
// east and north, turned to the heading it crashed on) and its radius: the wreck's footprint and a
// margin. The bits lie on clean ground, so it shrinks until the nearest bit is past its soot and
// burnt earth (kPatchBitsFrom of its radius out, among the last faint streaks at most), but never
// below kPatchLeast of the wreck's reach, so it always spreads under most of the wreck: a Middle
// crash's closest bits can lie on its faint edge. No crater.
struct WreckPatch {
    float dx = 0.0f;
    float dy = 0.0f;
    float radius_u = 0.0f;
};
inline constexpr float kPatchMarginU = 3.0f;   // beyond the wreck's footprint
inline constexpr float kPatchBitClearU = 2.5f; // between a bit's middle and the scorch
inline constexpr float kPatchBitsFrom = 0.8f;  // of the radius: the nearest bit at least this far
inline constexpr float kPatchLeast = 0.8f;     // of the wreck's reach: the smallest it gets
[[nodiscard]] WreckPatch wreck_patch(const Wreck& wreck, float heading_deg,
                                     const std::vector<WreckBit>& bits);

// The patch of `radius_u` u, flat on the ground as seen from 30 degrees above (a ground circle is a
// 2:1 ellipse) at 1x, its middle at the middle of the picture: a dark soot middle fading out
// through burnt earth to scorch streaks and a few ash flecks, its edge made irregular by the seed.
// Every pixel is whole or clear, and none lies beyond `radius_u`.
[[nodiscard]] Picture wreck_patch_picture(float radius_u, std::uint32_t seed);

// --- The impact ----------------------------------------------------------------------------------

// The crash's blast (core/blast_fx.hpp) is a bomb's, its radius 16 u per unit of the plane's size
// (core/planes.hpp: fighters 1, bombers 2), as the old crash fireball's was: a fighter's (16 u) is
// a little under a 100 lb bomb's (20 u) and a bomber's (32 u) about a 500 lb one's (34 u). The
// fireball (0.6 R) covers the wreck, and the ring runs out to about the burnt patch's edge. The
// view shake is blast_shake's.
inline constexpr float kCrashBlastPerSize = 16.0f;
[[nodiscard]] constexpr float crash_blast_radius(float plane_size) noexcept {
    return kCrashBlastPerSize * plane_size;
}

// --- The fire ------------------------------------------------------------------------------------

inline constexpr float kWreckFireS = 120.0f;   // (start) how long a wreck burns
inline constexpr float kWreckDyingS = 30.0f;   // (start) the last of it, as the flames die down
inline constexpr float kWreckFlameFps = 12.0f; // kFlameFrames frames, as the planes' fires flicker

// Where flames stand on a wreck: spots on the tops of its blocks (and at each engine, where the
// fire starts), in its own frame, with how far each is from where the fire starts (0 there, 1 at
// the farthest) and how big a flame there grows. Worked out once per wreck.
struct FlameSite {
    Vec3 at;
    float share = 0.0f;
    float size_u = 1.0f;
};
[[nodiscard]] std::vector<FlameSite> wreck_flame_sites(const Wreck& wreck, std::uint32_t seed);

// One tongue of flame rising straight up from the wreck: its foot as an offset from the wreck's
// origin (u east, north and up), how tall it stands and how wide its foot is this frame, and how
// far its tip sways sideways (a share of its height, + to the right).
struct WreckFlame {
    float dx = 0.0f;
    float dy = 0.0f;
    float dz = 0.0f;
    float height_u = 0.0f;
    float width_u = 0.0f;
    float lean = 0.0f;
};

struct WreckFire {
    std::vector<WreckFlame> flames; // back to front, the order they're drawn in
    std::uint8_t stage = 0;         // burn_stage of the fire's age; 0 once it's out
    float reach = 0.0f;             // the share of the wreck it has spread over (FlameSite::share)
    float strength = 0.0f;          // 1 burning fully, falling to 0 as it dies down

    [[nodiscard]] bool empty() const noexcept { return flames.empty(); }
};

// 1 while it burns fully, then shrinking evenly to 0 over the last kWreckDyingS: the flames shrink
// all around, everywhere at once, until the fire fizzles out at kWreckFireS (owner, 2026-12-03).
[[nodiscard]] float wreck_fire_strength(float age_s) noexcept;

// The fire of a wreck that crashed on `heading_deg` and landed `age_s` seconds ago. It starts at
// the engines (Wreck::fire) and spreads over the whole wreck in a burning plane's stages
// (burn_stage: further at 3 s and 6 s, everywhere at 10 s), counted from `head_start_s` (how long
// it had already burned in the air: a plane that burned for 8 s lands at the 6 s stage). It burns
// fully, then dies down, and is out at kWreckFireS. Unlike a flying plane's flames, which stream
// back in the airflow, these rise straight up and lick over the broken blocks, in the same colours
// (kFlameHot at the root, kFlameMid, kFlameLow at the tips), flickering through kFlameFrames frames
// at kWreckFlameFps. Empty once it's out.
[[nodiscard]] WreckFire wreck_fire(const std::vector<FlameSite>& sites, float heading_deg,
                                   float age_s, float head_start_s, std::uint32_t seed);

// Calls `pixel(x, y, colour)` for each pixel of one tongue drawn with the wreck's origin at screen
// (cx, cy), `scale` px per u (the depth scale at the ground). Its height is drawn at the model
// height scale (core/iso.hpp), like the wreck's blocks: wide at the foot and yellow in the middle
// low down, narrowing to a red tip, swaying by its lean.
template <typename Pixel>
void flame_pixels(const WreckFlame& f, int cx, int cy, float scale, Pixel&& pixel) {
    constexpr float kAcrossPxPerU = std::numbers::sqrt2_v<float>; // east-west, as the ground's
    const ScreenPt at = to_screen(f.dx, f.dy);
    const float foot_x = static_cast<float>(cx) + at.x * scale;
    const int foot_y =
        cy + static_cast<int>(std::lround((at.y - f.dz * kModelHeightPxPerU) * scale));
    const float tall = f.height_u * kModelHeightPxPerU * scale;
    const float wide = f.width_u * kAcrossPxPerU * scale;
    const int rows = std::max(1, static_cast<int>(std::lround(tall)));
    for (int r = 0; r < rows; ++r) {
        const float t = (static_cast<float>(r) + 0.5f) / static_cast<float>(rows); // 0 foot, 1 tip
        const float half = std::max(0.5f, 0.5f * wide * std::pow(1.0f - t, 0.8f));
        const float mid = foot_x + f.lean * tall * t * t;
        int x0 = static_cast<int>(std::floor(mid - half + 0.5f));
        int x1 = static_cast<int>(std::floor(mid + half - 0.5f));
        if (x1 < x0) {
            x0 = x1 = static_cast<int>(std::floor(mid));
        }
        for (int x = x0; x <= x1; ++x) {
            const float across = std::abs(static_cast<float>(x) + 0.5f - mid) / half;
            std::uint32_t colour = kFlameLow;
            if (t < 0.34f && across < 0.5f) {
                colour = kFlameHot;
            } else if (t < 0.72f && across < 0.85f) {
                colour = kFlameMid;
            }
            pixel(x, foot_y - r, static_cast<Colour>(colour));
        }
    }
}

// Every tongue of the fire, back to front.
template <typename Pixel>
void wreck_fire_pixels(const WreckFire& fire, int cx, int cy, float scale, Pixel&& pixel) {
    for (const WreckFlame& f : fire.flames) {
        flame_pixels(f, cx, cy, scale, pixel);
    }
}

// The same, painted on a canvas.
void paint_wreck_fire(Canvas& c, const WreckFire& fire, int cx, int cy, float scale);

// --- The smoke -----------------------------------------------------------------------------------

inline constexpr float kWreckSmokeS = 300.0f;      // (start) how long the column stands
inline constexpr float kWreckSmokeThinning = 0.2f; // the share of it at the end that thins out

// How tall the column stands over a wreck that reaches `reach_u` (WreckExtent): 36 u and 1.6 times
// the reach, so a fighter's (reach about 12 u) is about 55 u, some 67 px at 1x (from 8,000 ft,
// where the ground is drawn at 0.8, about 54 px), and a bomber's (reach 25 to 30 u) 76 to 84 u,
// about 100 px at 1x.
[[nodiscard]] constexpr float wreck_smoke_top_u(float reach_u) noexcept {
    return 36.0f + 1.6f * reach_u;
}

// The wreck's smoke column `age_s` seconds after it landed, as puffs (drawn with blast_pixels or
// paint_blast) around its ground point, the middle of the wreck (WreckPatch's): thick black
// dithered puffs rising out of the fire above the wreck's body (half its top, `top_u`, and 3 u) to
// wreck_smoke_top_u, widening as they climb and drifting a little east, as if on a light breeze,
// the same way at every wreck. It builds up over its first seconds as the first puffs climb (7 u a
// second), stands for kWreckSmokeS and thins out over the last share of it (kWreckSmokeThinning).
// Empty from kWreckSmokeS on. Drawn after the wreck and before its fire, so the flames show in
// front of the column's foot.
[[nodiscard]] BlastShape wreck_smoke(float reach_u, float top_u, float age_s, std::uint32_t seed);

} // namespace wof
