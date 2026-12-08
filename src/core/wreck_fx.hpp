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
// furrow its drag path ploughed, the impact (the bombs' pixel blast, sized by the plane), the
// wreck's fire for two minutes and its black smoke column for five. Everything is a function of
// the wreck, its path or the plane (its length or its size, never how far the wreck's pieces were
// thrown, so a plane's site is the same size in every look), the age in simulation seconds and a
// seed (the wreck's own), so a screenshot repeats. No SDL; nothing shared.
//
// The game draws a site in this order: the patch, the furrow, the bits, the wreck, its smoke, its
// fire, then the blast.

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

// A roster plane's length nose to tail in u (model_length of its model): what its patch and its
// flames are sized by. Fighters are 16 to 22 u, bombers 35 to 49.
[[nodiscard]] float plane_length_u(PlaneId id);

// --- The burnt patch -----------------------------------------------------------------------------

// Scorched ground under the wreck's body. Its radius is the plane's (kPatchBodyShare of its length
// and a margin: 13 u for a P-26A, 22 for a B-10B), the same in every look, so a Middle wreck's
// wings and halves lying wide don't make it balloon. Its middle (an offset from the wreck's origin,
// u east and north, turned to the heading it crashed on) is the middle of the body's footprint:
// the fuselage, cockpit and tail blocks, so it sits under a Steep heap, spans a Middle wreck's two
// halves, and lies under a Shallow wreck's body. The furrow starts on it. The bits lie past its
// soot and burnt earth, among its last faint streaks at most. No crater.
struct WreckPatch {
    float dx = 0.0f;
    float dy = 0.0f;
    float radius_u = 0.0f;
};
inline constexpr float kPatchBodyShare = 0.55f; // of the plane's length
inline constexpr float kPatchMarginU = 3.0f;    // and this much more
// How far out its soot and burnt earth reach at most, as a share of its radius (the rest is
// faint scorch streaks and ash).
inline constexpr float kPatchBurntReach = 0.73f;
[[nodiscard]] constexpr float wreck_patch_radius_u(float plane_length_u) noexcept {
    return kPatchBodyShare * plane_length_u + kPatchMarginU;
}
[[nodiscard]] WreckPatch wreck_patch(const Wreck& wreck, float heading_deg, float plane_length_u);

// The patch of `radius_u` u, flat on the ground as seen from 30 degrees above (a ground circle is a
// 2:1 ellipse) at 1x, its middle at the middle of the picture: a dark soot middle fading out
// through burnt earth to scorch streaks and a few ash flecks, its edge made irregular by the seed.
// Every pixel is whole or clear, and none lies beyond `radius_u`.
[[nodiscard]] Picture wreck_patch_picture(float radius_u, std::uint32_t seed);

// --- The furrow ----------------------------------------------------------------------------------

// The furrow a Middle or Shallow crash's drag path ploughed (core/wreck.hpp, DragPath), flat on the
// ground at 1x like the patch, lit from the upper left like everything else: a dark trench of
// scraped soil along the centreline (darkest and a little wider at the wreck, its upper-left wall
// in shadow, scratched along its length, tapering away to nothing at the far end where the plane
// first touched), lighter fresh earth heaped up along both edges (the upper-left ridge lit, the
// lower-right one in shade, ragged at the outside, wrapping round the wreck's end where the earth
// was pushed up ahead of it), a few clods of dirt thrown out beside it, and soot over its wreck
// end, which lies on the patch. Every pixel is whole or clear. It stays as long as the wreck.
struct FurrowPicture {
    Picture pic;
    int origin_x = 0; // the pixel of `pic` under the wreck's origin: draw `pic` with its top-left
    int origin_y = 0; // at the origin's screen point less (origin_x, origin_y)
    float reach_u = 0.0f; // no pixel's ground point lies farther than this from the centreline

    [[nodiscard]] bool empty() const noexcept { return pic.pixels.empty(); }
};
// Empty for an empty path (a Steep crash's). The same for the same path and seed (give it the
// wreck's seed), different for another seed.
[[nodiscard]] FurrowPicture drag_path_picture(const DragPath& path, std::uint32_t seed);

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

// --- How long the fire and smoke last ------------------------------------------------------------

inline constexpr float kWreckFireS = 120.0f;  // (start) how long a wreck burns
inline constexpr float kWreckDyingS = 30.0f;  // (start) the last of it, as the flames die down
inline constexpr float kWreckSmokeS = 300.0f; // (start) how long the column stands
inline constexpr float kWreckSmokeLateShare = 0.5f; // (start) its height once the fire is out
inline constexpr float kWreckSmokeLowerS = 10.0f;   // (start) how long it takes to come down

// The tuned timings (look.wreck_fire_s, wreck_dying_s, wreck_smoke_s, wreck_smoke_late_share and
// wreck_smoke_lower_s, core/tuning.hpp's LookParams), the constants above by default: the crash
// sheet draws with the defaults, the game with the tuning file's.
struct WreckFxParams {
    float fire_s = kWreckFireS;
    float dying_s = kWreckDyingS;
    float smoke_s = kWreckSmokeS;
    float smoke_late_share = kWreckSmokeLateShare;
    float smoke_lower_s = kWreckSmokeLowerS;

    friend constexpr bool operator==(const WreckFxParams&, const WreckFxParams&) = default;
};

// --- The charring --------------------------------------------------------------------------------

// How charred the wreck is `age_s` after it landed (char_model's char01, core/wreck.hpp): it
// blackens evenly over the fire's `fire_s`, from 0 (its paint) to 1 (a burnt shell), and stays a
// shell. The crash sheet draws this.
[[nodiscard]] float wreck_char(float age_s, float fire_s = kWreckFireS) noexcept;

// The game bakes the charred wreck as a picture, so it chars in kWreckCharSteps steps rather than
// every frame: a step every 2.5 s over the fire's 2 minutes, each moving a block's blend at most
// 3.5 / 48 (about 7%, 8 colour levels from its paint to soot) at the char's front, so it reads as
// a smooth blackening. The step for `age_s`: 0 at the start, rising by one every fire_s /
// kWreckCharSteps, never ahead of wreck_char (floored), and kWreckCharSteps from fire_s on.
inline constexpr int kWreckCharSteps = 48;
[[nodiscard]] int wreck_char_step(float age_s, float fire_s = kWreckFireS) noexcept;
// The char level a step is baked at: step / kWreckCharSteps.
[[nodiscard]] constexpr float wreck_char_at_step(int step) noexcept {
    return static_cast<float>(std::clamp(step, 0, kWreckCharSteps)) /
           static_cast<float>(kWreckCharSteps);
}

// --- The fire ------------------------------------------------------------------------------------

inline constexpr float kWreckFlameFps = 12.0f; // kFlameFrames frames, as the planes' fires flicker

// Where flames stand on a wreck: spots on the tops of its blocks (and at each engine, where the
// fire starts), in its own frame, with how far each is from where the fire starts (0 there, 1 at
// the farthest) and how big a flame there grows, spaced and sized by the plane's length
// (plane_length_u). Every block of the wreck burns: a Steep heap's chunks and what sticks out of
// it, a Middle wreck's two halves and both wings lying apart, a Shallow wreck's body. The bits
// (the strewn bits and what tore off a Shallow wreck) don't: they keep their paint. Worked out
// once per wreck.
struct FlameSite {
    Vec3 at;
    float share = 0.0f;
    float size_u = 1.0f;
};
[[nodiscard]] std::vector<FlameSite> wreck_flame_sites(const Wreck& wreck, float plane_length_u,
                                                       std::uint32_t seed);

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

// 1 while it burns fully, then shrinking evenly to 0 over the last `p.dying_s` (kWreckDyingS): the
// flames shrink all around, everywhere at once, until the fire fizzles out at `p.fire_s`
// (kWreckFireS) (owner, 2026-12-03).
[[nodiscard]] float wreck_fire_strength(float age_s, const WreckFxParams& p = {}) noexcept;

// The fire of a wreck that crashed on `heading_deg` and landed `age_s` seconds ago. It starts at
// the engines (Wreck::fire) and spreads over the whole wreck in a burning plane's stages
// (burn_stage: further at 3 s and 6 s, everywhere at 10 s), counted from `head_start_s` (how long
// it had already burned in the air: a plane that burned for 8 s lands at the 6 s stage). It burns
// fully, then dies down, and is out at `p.fire_s` (wreck_fire_strength). Unlike a flying plane's
// flames, which stream back in the airflow, these rise straight up and lick over the broken
// blocks, in the same colours (kFlameHot at the root, kFlameMid, kFlameLow at the tips),
// flickering through kFlameFrames frames at kWreckFlameFps. Empty once it's out.
[[nodiscard]] WreckFire wreck_fire(const std::vector<FlameSite>& sites, float heading_deg,
                                   float age_s, float head_start_s, std::uint32_t seed,
                                   const WreckFxParams& p = {});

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

inline constexpr float kWreckSmokeThinning = 0.2f;  // the share of it at the end that thins out
inline constexpr float kWreckSmokeBaseU = 30.0f;    // its full height: this much,
inline constexpr float kWreckSmokePerSizeU = 25.0f; // and this much per unit of the plane's size

// How tall the column stands while the fire burns, by the plane's size (PlaneType::size, as the
// blast is): 55 u for a fighter (size 1; about 67 px at 1x, 54 px from 8,000 ft where the ground
// is drawn at 0.8) and 80 u for a bomber (size 2; about 98 px at 1x). The same for a plane in every
// look, however far its pieces lie.
[[nodiscard]] constexpr float wreck_smoke_full_u(float plane_size) noexcept {
    return kWreckSmokeBaseU + kWreckSmokePerSizeU * plane_size;
}

// The share of its full height the column stands at `age_s`: 1 while the fire burns (`p.fire_s`,
// kWreckFireS), then coming down evenly over `p.smoke_lower_s` (kWreckSmokeLowerS) to
// `p.smoke_late_share` (kWreckSmokeLateShare) for the rest of its five minutes, so a long run
// isn't crowded with tall columns (owner, 2026-12-03).
[[nodiscard]] constexpr float wreck_smoke_share(float age_s, const WreckFxParams& p = {}) noexcept {
    if (age_s <= p.fire_s) {
        return 1.0f;
    }
    if (age_s >= p.fire_s + p.smoke_lower_s) {
        return p.smoke_late_share;
    }
    return 1.0f + (p.smoke_late_share - 1.0f) * (age_s - p.fire_s) / p.smoke_lower_s;
}

// How tall the column stands at `age_s`.
[[nodiscard]] constexpr float wreck_smoke_top_u(float plane_size, float age_s,
                                                const WreckFxParams& p = {}) noexcept {
    return wreck_smoke_full_u(plane_size) * wreck_smoke_share(age_s, p);
}

// The wreck's smoke column `age_s` seconds after it landed, as puffs (drawn with blast_pixels or
// paint_blast) around its ground point, the middle of the wreck's body (WreckPatch's): thick black
// dithered puffs rising out of the fire above the wreck (half its top, `wreck_top_u`, and 3 u) to
// wreck_smoke_top_u, widening as they climb and drifting a little east, as if on a light breeze,
// the same way at every wreck. It builds up over its first seconds as the first puffs climb (7 u a
// second), stands full height while the fire burns, comes down to half (the puffs above fading
// out) and thins out over the last share of its life (kWreckSmokeThinning). Its puffs are sized by
// the plane too. Empty from `p.smoke_s` (kWreckSmokeS) on. Drawn after the wreck and before its
// fire, so the flames show in front of the column's foot.
[[nodiscard]] BlastShape wreck_smoke(float plane_size, float wreck_top_u, float age_s,
                                     std::uint32_t seed, const WreckFxParams& p = {});

} // namespace wof
