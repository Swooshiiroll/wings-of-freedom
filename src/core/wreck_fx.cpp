#include "core/wreck_fx.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/dither.hpp"
#include "core/hash.hpp"

namespace wof {
namespace {

constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
constexpr float kSqrt2 = std::numbers::sqrt2_v<float>;

// A number in [0, 1) from the seed, two whole numbers and what it's for.
[[nodiscard]] float unit(std::uint32_t seed, int a, int b, std::uint64_t salt) noexcept {
    return static_cast<float>(hash2(seed, a, b, salt) >> 40u) / 16777216.0f;
}

[[nodiscard]] Vec3 sub(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] Vec3 cross(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
[[nodiscard]] float dot(Vec3 a, Vec3 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
[[nodiscard]] float length(Vec3 a) noexcept {
    return std::sqrt(dot(a, a));
}
[[nodiscard]] Vec3 lerp(Vec3 a, Vec3 b, float t) noexcept {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

[[nodiscard]] Colour mix(int r0, int g0, int b0, int r1, int g1, int b1, float t) noexcept {
    const float k = std::clamp(t, 0.0f, 1.0f);
    const auto ch = [k](int a, int b) {
        return static_cast<int>(std::lround(static_cast<float>(a) +
                                            (static_cast<float>(b) - static_cast<float>(a)) * k));
    };
    return rgb(ch(r0, r1), ch(g0, g1), ch(b0, b1));
}

// A smooth wobble in [-1, 1] round the angle, a few harmonics with phases from the seed.
struct Wobble {
    std::array<float, 3> phase{};

    Wobble(std::uint32_t seed, std::uint64_t salt) noexcept {
        for (std::size_t k = 0; k < phase.size(); ++k) {
            phase[k] = kTwoPi * unit(seed, static_cast<int>(k), 0, salt);
        }
    }
    [[nodiscard]] float at(float theta) const noexcept {
        float s = 0.0f;
        for (std::size_t k = 0; k < phase.size(); ++k) {
            s += std::sin(static_cast<float>(k + 2) * theta + phase[k]);
        }
        return s / 3.0f;
    }
};

// --- The patch's colours: soot, burnt earth and singed ground, and the ash lying on it.
constexpr Colour kPatchCore = rgb(24, 20, 17);
constexpr Colour kPatchSoot = rgb(38, 31, 25);
constexpr Colour kPatchBurnt = rgb(60, 48, 36);
constexpr Colour kPatchScorch = rgb(82, 68, 47);
constexpr Colour kPatchAsh = rgb(100, 96, 88);
constexpr Colour kPatchAshPale = rgb(150, 146, 136);

// How far each part of the patch reaches, as a share of its (irregular) edge: the solid soot
// middle, the burnt earth around it, then scorch streaks out to the edge.
constexpr float kPatchCoreShare = 0.40f;
constexpr float kPatchBurntShare = 0.66f;
constexpr float kPatchEdgeLeast = 0.84f; // the edge comes in to this share of the radius
constexpr float kPatchBurntWobble = 0.10f;
static_assert(kPatchBurntShare * (1.0f + kPatchBurntWobble) <= kPatchBurntReach);

// --- The furrow's colours: scraped soil in the trench, fresh earth heaped along its edges.
constexpr Colour kFurrowDeep = rgb(40, 31, 23); // the trench's shadowed wall; deepest at the wreck
constexpr Colour kFurrowSoil = rgb(58, 45, 32); // its floor
constexpr Colour kFurrowScrape = rgb(78, 61, 43); // scratched along it, and its lit wall
constexpr Colour kRidgeLit = rgb(152, 124, 85);   // fresh earth facing the light
constexpr Colour kRidgeMid = rgb(124, 99, 67);
constexpr Colour kRidgeShade = rgb(96, 76, 52); // and turned away from it

// The light, travelling across the screen from the upper left to the lower right (as the baker's).
constexpr float kLightX = 0.70710678f;
constexpr float kLightY = 0.70710678f;

// The furrow's shape along the path, `t` 0 at the wreck to 1 at the far end, where the plane first
// touched. The trench: a little wider than the path at the wreck, narrower farther back, tapering
// away to nothing over the far kFurrowTipShare. The ridges: kRidgeShare of the path's width each
// (at least kRidgeLeastU), heaped highest near the wreck, where it ploughed slowest.
constexpr float kFurrowWideEnd = 1.15f;
constexpr float kFurrowNarrowEnd = 0.8f;
constexpr float kFurrowTipShare = 0.3f;
constexpr float kFurrowWobble = 0.12f; // how much the trench's edges wander
constexpr float kRidgeShare = 0.5f;
constexpr float kRidgeLeastU = 1.5f;
constexpr float kRidgeWobble = 0.2f;
constexpr float kRidgeTipShare = 0.2f;
// Clods thrown out beside the ridges: how far past them at most (and a share of the path's width).
constexpr float kCloddingU = 1.6f;
constexpr float kCloddingShare = 0.2f;
// The pixel a point falls in is up to half a pixel off it (a clod two pixels wide, one more).
constexpr float kPixelSlackU = 1.4f;

[[nodiscard]] float furrow_taper(float t, float tip) noexcept {
    return std::clamp((1.0f - t) / tip, 0.0f, 1.0f);
}
[[nodiscard]] float trench_half_u(float width_u, float t, float wobble) noexcept {
    return 0.5f * width_u * (kFurrowWideEnd + (kFurrowNarrowEnd - kFurrowWideEnd) * t) *
           std::pow(furrow_taper(t, kFurrowTipShare), 0.6f) * (1.0f + kFurrowWobble * wobble);
}
[[nodiscard]] float ridge_u(float width_u, float t, float wobble) noexcept {
    return std::max(kRidgeLeastU, kRidgeShare * width_u) * (1.25f - 0.45f * t) *
           std::sqrt(furrow_taper(t, kRidgeTipShare)) * (1.0f + kRidgeWobble * wobble);
}

// A smooth wander in [-1, 1] along the path, two waves with lengths and phases from the seed.
struct Wander {
    float k1 = 1.0f;
    float k2 = 1.0f;
    float p1 = 0.0f;
    float p2 = 0.0f;

    Wander(std::uint32_t seed, std::uint64_t salt, float width_u) noexcept
        : k1(kTwoPi / (2.5f + width_u + 2.0f * unit(seed, 0, 1, salt))),
          k2(kTwoPi / (1.1f + 0.4f * width_u + unit(seed, 0, 2, salt))),
          p1(kTwoPi * unit(seed, 0, 3, salt)), p2(kTwoPi * unit(seed, 0, 4, salt)) {}
    [[nodiscard]] float at(float d) const noexcept {
        return (std::sin(k1 * d + p1) + 0.6f * std::sin(k2 * d + p2)) / 1.6f;
    }
};

// The fire's spread, by stage: the share of the wreck it has reached (FlameSite::share).
constexpr std::array<float, 4> kStageReach{0.12f, 0.38f, 0.66f, 1.0f};
constexpr float kSiteSpacingU = 3.8f; // between flame sites on a fighter's wreck
constexpr float kFlameTallU = 5.0f;   // a full flame's height on a fighter's wreck
constexpr float kFlameWideU = 1.7f;   // and its foot
constexpr float kFizzle = 0.3f;       // below this strength the flames go out one by one

// How fast the smoke's puffs climb.
constexpr float kSmokeRiseUps = 7.0f;

// Tuned timings are kept from dividing by nothing, and the late column from vanishing under its
// own foot (tuning.cpp's ranges keep them well clear of these anyway).
constexpr float kLeastS = 0.01f;
constexpr float kLeastSmokeShare = 0.05f;

// How big a wreck's flames are against a fighter's, by the plane's length: a bomber's are bigger.
[[nodiscard]] float size_of(float plane_length_u) noexcept {
    return std::clamp(std::sqrt(plane_length_u / 20.0f), 0.85f, 1.35f);
}

} // namespace

float plane_length_u(PlaneId id) {
    return model_length(airframe_model(plane_type(id).model));
}

WreckExtent wreck_extent(const Wreck& wreck) noexcept {
    WreckExtent e;
    if (wreck.blocks.empty()) {
        return e;
    }
    float lo_x = wreck.blocks.front().corners[0].x;
    float hi_x = lo_x;
    float lo_y = wreck.blocks.front().corners[0].y;
    float hi_y = lo_y;
    for (const Block& b : wreck.blocks) {
        for (const Vec3& c : b.corners) {
            lo_x = std::min(lo_x, c.x);
            hi_x = std::max(hi_x, c.x);
            lo_y = std::min(lo_y, c.y);
            hi_y = std::max(hi_y, c.y);
            e.top_u = std::max(e.top_u, c.z);
        }
    }
    e.mx = 0.5f * (lo_x + hi_x);
    e.my = 0.5f * (lo_y + hi_y);
    for (const Block& b : wreck.blocks) {
        for (const Vec3& c : b.corners) {
            e.reach_u = std::max(e.reach_u, std::hypot(c.x - e.mx, c.y - e.my));
        }
    }
    return e;
}

WreckPatch wreck_patch(const Wreck& wreck, float heading_deg, float plane_length_u) {
    // The middle of the body's footprint (a Steep heap's body chunks, a Middle wreck's two halves,
    // a Shallow wreck's body), or of the whole wreck when there's no body left.
    float lo_x = 0.0f;
    float hi_x = 0.0f;
    float lo_y = 0.0f;
    float hi_y = 0.0f;
    bool any = false;
    for (const Block& b : wreck.blocks) {
        if (b.detail ||
            (b.part != Part::Fuselage && b.part != Part::Cockpit && b.part != Part::Tail)) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            lo_x = any ? std::min(lo_x, c.x) : c.x;
            hi_x = any ? std::max(hi_x, c.x) : c.x;
            lo_y = any ? std::min(lo_y, c.y) : c.y;
            hi_y = any ? std::max(hi_y, c.y) : c.y;
            any = true;
        }
    }
    Vec3 mid{};
    if (any) {
        mid = {0.5f * (lo_x + hi_x), 0.5f * (lo_y + hi_y), 0.0f};
    } else {
        const WreckExtent e = wreck_extent(wreck);
        mid = {e.mx, e.my, 0.0f};
    }
    const Vec3 at = pose_point(mid, wreck_pose(heading_deg));
    return {at.x, at.y, wreck_patch_radius_u(plane_length_u)};
}

Picture wreck_patch_picture(float radius_u, std::uint32_t seed) {
    const float r = std::max(1.0f, radius_u);
    const int half_w = static_cast<int>(std::ceil(kSqrt2 * r)) + 1;
    const int half_h = static_cast<int>(std::ceil(0.5f * kSqrt2 * r)) + 1;
    Picture pic;
    pic.w = half_w * 2 + 1;
    pic.h = half_h * 2 + 1;
    pic.pixels.assign(static_cast<std::size_t>(pic.w) * static_cast<std::size_t>(pic.h), Colour{0});

    const Wobble edge(seed, 11);
    const Wobble core_edge(seed, 12);
    const Wobble burnt_edge(seed, 13);
    const float streak_phase = kTwoPi * unit(seed, 0, 0, 14);
    const float streaks = 7.0f + std::floor(5.0f * unit(seed, 0, 0, 15)); // 7 to 11 of them

    for (int py = 0; py < pic.h; ++py) {
        for (int px = 0; px < pic.w; ++px) {
            const int ix = px - half_w;
            const int iy = py - half_h;
            // The ground point under this pixel, in u from the patch's middle.
            const float gx = static_cast<float>(ix) / kSqrt2;
            const float gy = -static_cast<float>(iy) * kSqrt2;
            const float rho = std::hypot(gx, gy);
            if (rho > r) {
                continue;
            }
            const float theta = std::atan2(gy, gx);
            const float outer =
                r * (kPatchEdgeLeast + (1.0f - kPatchEdgeLeast) * (0.5f + 0.5f * edge.at(theta)));
            const float s = rho / outer;
            const float core = kPatchCoreShare * (1.0f + 0.16f * core_edge.at(theta));
            const float burnt =
                kPatchBurntShare * (1.0f + kPatchBurntWobble * burnt_edge.at(theta));
            const float speck = unit(seed, ix, iy, 16);
            const float shade = dither_threshold(px, py);
            Colour out = 0;
            if (s <= core) {
                // Soot, the deepest black in patches, with grey ash lying in it here and there.
                out = speck < 0.015f ? kPatchAsh : shade < 0.3f ? kPatchSoot : kPatchCore;
            } else if (s <= burnt) {
                // Burnt earth: soot thinning out into brown.
                const float v = (s - core) / std::max(0.001f, burnt - core);
                out = speck < 0.012f              ? kPatchAsh
                      : shade < 0.85f - 0.75f * v ? kPatchSoot
                                                  : kPatchBurnt;
            } else if (s <= 1.0f) {
                // Scorch streaks running out from the middle, thinning to the edge, and between
                // them only a few flecks of ash.
                const float v = (s - burnt) / std::max(0.001f, 1.0f - burnt);
                const float streak =
                    0.5f + 0.5f * std::sin(theta * streaks + streak_phase + 3.0f * v);
                const float cover = (1.0f - v) * (streak > 0.45f ? 0.95f : 0.12f);
                if (shade <= cover) {
                    out = v < 0.45f ? kPatchBurnt : kPatchScorch;
                } else if (speck < 0.035f) {
                    out = unit(seed, ix, iy, 17) < 0.7f ? kPatchAsh : kPatchAshPale;
                }
            } else if (speck < 0.02f) {
                out = kPatchAsh; // a fleck blown just past the edge
            }
            pic.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(pic.w) +
                       static_cast<std::size_t>(px)] = out;
        }
    }
    return pic;
}

FurrowPicture drag_path_picture(const DragPath& path, std::uint32_t seed) {
    FurrowPicture out;
    if (path.points.size() < 2 || path.length_u <= 0.0f) {
        return out;
    }
    const float wide = std::max(1.0f, path.width_u);
    const float length = path.length_u;
    const float ridge_most =
        std::max(kRidgeLeastU, kRidgeShare * wide) * 1.25f * (1.0f + kRidgeWobble);
    const float trench_most = 0.5f * wide * kFurrowWideEnd * (1.0f + kFurrowWobble);
    const float clod_most = kCloddingU + kCloddingShare * wide;
    out.reach_u = trench_most + ridge_most + 0.3f + clod_most + kPixelSlackU;

    // The picture: the path's points and the reach around them, on the screen at 1x.
    float lo_x = path.points.front().x;
    float hi_x = lo_x;
    float lo_y = path.points.front().y;
    float hi_y = lo_y;
    for (const GroundPt& p : path.points) {
        lo_x = std::min(lo_x, p.x);
        hi_x = std::max(hi_x, p.x);
        lo_y = std::min(lo_y, p.y);
        hi_y = std::max(hi_y, p.y);
    }
    const int x0 = static_cast<int>(std::floor(kSqrt2 * (lo_x - out.reach_u))) - 1;
    const int x1 = static_cast<int>(std::ceil(kSqrt2 * (hi_x + out.reach_u))) + 1;
    const int y0 = static_cast<int>(std::floor(-0.5f * kSqrt2 * (hi_y + out.reach_u))) - 1;
    const int y1 = static_cast<int>(std::ceil(-0.5f * kSqrt2 * (lo_y - out.reach_u))) + 1;
    out.origin_x = -x0;
    out.origin_y = -y0;
    Picture& pic = out.pic;
    pic.w = x1 - x0 + 1;
    pic.h = y1 - y0 + 1;
    pic.pixels.assign(static_cast<std::size_t>(pic.w) * static_cast<std::size_t>(pic.h), Colour{0});
    const auto at_px = [&pic](int x, int y) -> Colour& {
        return pic.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(pic.w) +
                          static_cast<std::size_t>(x)];
    };

    // How far along the path each point is.
    const std::size_t n = path.points.size();
    std::vector<float> along(n, 0.0f);
    for (std::size_t i = 1; i < n; ++i) {
        along[i] = along[i - 1] + std::hypot(path.points[i].x - path.points[i - 1].x,
                                             path.points[i].y - path.points[i - 1].y);
    }
    const float drawn_length = std::max(0.1f, along.back());

    const Wander trench_edge(seed, 51, wide);
    const Wander ridge_edge(seed, 52, wide);
    const float soot_u = 0.9f * wide + 3.0f; // how far back from the wreck its soot lies
    const float scratch_u = std::max(0.45f, 0.18f * wide); // the scratches' spacing across it

    for (int py = 0; py < pic.h; ++py) {
        for (int px = 0; px < pic.w; ++px) {
            // The ground point under the middle of this pixel, from the wreck's origin.
            const float gx = (static_cast<float>(px - out.origin_x) + 0.5f) / kSqrt2;
            const float gy = -(static_cast<float>(py - out.origin_y) + 0.5f) * kSqrt2;
            // The nearest point of the centreline: how far, how far along, and which way.
            float best = 1e30f;
            float d = 0.0f;
            float ox = 0.0f;
            float oy = 0.0f;
            float across = 0.0f; // signed: + to the right going back
            for (std::size_t i = 1; i < n; ++i) {
                const GroundPt a = path.points[i - 1];
                const GroundPt b = path.points[i];
                const float sx = b.x - a.x;
                const float sy = b.y - a.y;
                const float seg2 = sx * sx + sy * sy;
                const float t =
                    seg2 <= 1e-12f
                        ? 0.0f
                        : std::clamp(((gx - a.x) * sx + (gy - a.y) * sy) / seg2, 0.0f, 1.0f);
                const float ex = gx - (a.x + sx * t);
                const float ey = gy - (a.y + sy * t);
                const float e2 = ex * ex + ey * ey;
                if (e2 < best) {
                    best = e2;
                    d = along[i - 1] + std::sqrt(seg2) * t;
                    ox = ex;
                    oy = ey;
                    const float seg = std::sqrt(std::max(seg2, 1e-12f));
                    across = (ex * sy - ey * sx) / seg;
                }
            }
            const float dist = std::sqrt(best);
            if (dist > trench_most + ridge_most + 0.5f) {
                continue;
            }
            const float t = std::clamp(d / drawn_length, 0.0f, 1.0f);
            const float hw = trench_half_u(wide, t, trench_edge.at(d));
            const float rw = ridge_u(wide, t, ridge_edge.at(d));
            if (dist >= hw + rw) {
                continue;
            }
            // How much this side faces the light: 1 turned to the upper left, -1 away from it.
            float light = 0.0f;
            if (dist > 1e-4f) {
                const float sx = kSqrt2 * ox;
                const float sy = -0.5f * kSqrt2 * oy;
                const float s = std::hypot(sx, sy);
                light = -(sx * kLightX + sy * kLightY) / s;
            }
            const float shade = dither_threshold(px, py);
            const float speck = unit(seed, px - out.origin_x, py - out.origin_y, 53);
            const float soot = std::clamp(1.0f - d / soot_u, 0.0f, 1.0f);
            Colour c = 0;
            if (dist < hw) {
                // The trench: where the plane first touched it's a shallow scuff, broken up.
                const float cover = std::clamp((1.0f - t) / 0.22f, 0.0f, 1.0f);
                if (shade > 0.15f + 0.95f * cover) {
                    continue;
                }
                const float q = dist / hw; // 0 on the centreline, 1 at its edge
                const int band = static_cast<int>(std::floor((across + 8.0f * wide) / scratch_u));
                const bool scratch =
                    unit(seed, band, 0, 54) < 0.4f &&
                    unit(seed, band, static_cast<int>(std::floor(d / 2.2f)), 55) < 0.75f;
                if (light > 0.3f && q > 0.5f) {
                    c = kFurrowDeep; // the upper-left wall, in its own shadow
                } else if (light < -0.3f && q > 0.62f) {
                    c = shade < 0.75f ? kFurrowScrape : kFurrowSoil; // the wall facing the light
                } else if (scratch) {
                    c = kFurrowScrape;
                } else {
                    // Gouged deepest where it slowed and stopped, at the wreck.
                    c = shade < 0.55f * (1.0f - t / 0.35f) ? kFurrowDeep : kFurrowSoil;
                }
                if (speck < 0.92f * soot * soot) {
                    c = shade < 0.5f ? kPatchCore : kPatchSoot;
                }
            } else {
                // The fresh earth heaped along it: lighter on the side facing the light, crumbling
                // at its outer edge, thinning out toward where it first touched.
                const float v = (dist - hw) / rw; // 0 at the trench, 1 at its outside
                if (v > 0.65f && speck > 1.0f - 0.6f * (v - 0.65f) / 0.35f) {
                    continue;
                }
                if (t > 0.72f && shade > furrow_taper(t, 0.28f) + 0.1f) {
                    continue;
                }
                const float tone = 0.5f + 0.5f * light + 0.35f * (shade - 0.5f);
                c = tone > 0.62f ? kRidgeLit : tone < 0.38f ? kRidgeShade : kRidgeMid;
                if (speck < 0.55f * soot * soot) {
                    c = shade < 0.5f ? kPatchSoot : kPatchBurnt;
                }
            }
            at_px(px, py) = c;
        }
    }

    // Clods of dirt thrown out beside it, more where it dug deepest, on the grass.
    const int clods = std::clamp(static_cast<int>(std::lround(length / 2.5f)), 6, 48);
    for (int i = 0; i < clods; ++i) {
        const float d = drawn_length * std::pow(unit(seed, i, 0, 61), 1.5f);
        const float t = d / drawn_length;
        const float side = unit(seed, i, 1, 62) < 0.5f ? -1.0f : 1.0f;
        const float out_u = trench_half_u(wide, t, trench_edge.at(d)) +
                            ridge_u(wide, t, ridge_edge.at(d)) + 0.3f +
                            unit(seed, i, 2, 63) * clod_most;
        GroundPt at;
        GroundPt dir;
        drag_path_at(path, d, at, dir);
        const float cx = at.x + dir.x * side * out_u;
        const float cy = at.y + dir.y * side * out_u;
        const int x = out.origin_x + static_cast<int>(std::floor(kSqrt2 * cx));
        const int y = out.origin_y + static_cast<int>(std::floor(-0.5f * kSqrt2 * cy));
        const float pick_colour = unit(seed, i, 3, 64);
        const Colour colour = pick_colour < 0.45f   ? kRidgeMid
                              : pick_colour < 0.75f ? kRidgeShade
                              : pick_colour < 0.9f  ? kRidgeLit
                                                    : kFurrowSoil;
        const int width = unit(seed, i, 4, 65) < 0.3f ? 2 : 1;
        for (int k = 0; k < width; ++k) {
            if (x + k >= 0 && y >= 0 && x + k < pic.w && y < pic.h && at_px(x + k, y) == 0u) {
                at_px(x + k, y) = colour;
            }
        }
    }
    return out;
}

std::vector<FlameSite> wreck_flame_sites(const Wreck& wreck, float plane_length_u,
                                         std::uint32_t seed) {
    std::vector<FlameSite> out;
    if (wreck.blocks.empty()) {
        return out;
    }
    const float s = size_of(plane_length_u);
    const float spacing = kSiteSpacingU * s;
    const int fires = std::clamp(wreck.fires, 1, 2);

    // The engines first, where the fire starts: three spots across the top of what's left of each
    // (the middle one burning the biggest), or at the ground where a buried nose went in.
    std::vector<Vec3> spots;
    std::vector<float> sizes;
    for (int i = 0; i < fires; ++i) {
        const Vec3 f = wreck.fire[static_cast<std::size_t>(i)];
        float top = std::max(0.0f, f.z);
        for (const Block& b : wreck.blocks) {
            for (const Vec3& c : b.corners) {
                if (std::hypot(c.x - f.x, c.y - f.y) <= 0.8f * spacing) {
                    top = std::max(top, std::min(c.z, std::max(0.0f, f.z) + 3.0f * s));
                }
            }
        }
        spots.push_back({f.x, f.y, top});
        sizes.push_back(1.3f * s);
        for (const float side : {-1.0f, 1.0f}) {
            spots.push_back({f.x + side * 0.45f * spacing, f.y - 0.2f * spacing, top});
            sizes.push_back(1.0f * s);
        }
    }
    const std::size_t engines = spots.size();

    // Then spots spread over the tops of the blocks: every face turned upward, a spot every
    // `spacing` or so, nudged a little by the seed.
    constexpr std::array<std::array<std::size_t, 4>, 6> kFaces = {{
        {{0, 1, 2, 3}},
        {{4, 5, 6, 7}},
        {{0, 1, 5, 4}},
        {{1, 2, 6, 5}},
        {{2, 3, 7, 6}},
        {{3, 0, 4, 7}},
    }};
    int n = 0;
    for (const Block& b : wreck.blocks) {
        if (b.detail) {
            continue; // the propeller's blades: too thin to burn
        }
        Vec3 centre{};
        for (const Vec3& c : b.corners) {
            centre = {centre.x + c.x * 0.125f, centre.y + c.y * 0.125f, centre.z + c.z * 0.125f};
        }
        for (const auto& face : kFaces) {
            const Vec3 q0 = b.corners[face[0]];
            const Vec3 q1 = b.corners[face[1]];
            const Vec3 q2 = b.corners[face[2]];
            const Vec3 q3 = b.corners[face[3]];
            Vec3 normal = cross(sub(q1, q0), sub(q3, q0));
            const Vec3 mid = lerp(q0, q2, 0.5f);
            if (dot(normal, sub(mid, centre)) < 0.0f) {
                normal = {-normal.x, -normal.y, -normal.z};
            }
            const float area = length(normal);
            if (area < 1.0f || normal.z < 0.3f * area) {
                continue; // a sliver, or not facing up
            }
            const int nu =
                std::max(1, static_cast<int>(std::lround(length(sub(q1, q0)) / spacing)));
            const int nv =
                std::max(1, static_cast<int>(std::lround(length(sub(q3, q0)) / spacing)));
            for (int j = 0; j < nv; ++j) {
                for (int i = 0; i < nu; ++i) {
                    ++n;
                    const float u = (static_cast<float>(i) + 0.25f + 0.5f * unit(seed, n, 0, 21)) /
                                    static_cast<float>(nu);
                    const float v = (static_cast<float>(j) + 0.25f + 0.5f * unit(seed, n, 0, 22)) /
                                    static_cast<float>(nv);
                    spots.push_back(lerp(lerp(q0, q1, u), lerp(q3, q2, u), v));
                }
            }
        }
    }

    // Spots too close to one already kept are dropped, so the flames spread evenly.
    std::vector<Vec3> kept;
    kept.reserve(spots.size());
    for (std::size_t i = 0; i < spots.size(); ++i) {
        const bool crowded =
            i >= engines && std::any_of(kept.begin(), kept.end(), [&](const Vec3& k) {
                return length(sub(k, spots[i])) < 0.6f * spacing;
            });
        if (!crowded) {
            kept.push_back(spots[i]);
        }
    }

    // How far each is from where the fire starts.
    std::vector<float> dist(kept.size(), 0.0f);
    float farthest = 0.1f;
    for (std::size_t i = 0; i < kept.size(); ++i) {
        float best = -1.0f;
        for (int k = 0; k < fires; ++k) {
            const float d = length(sub(kept[i], wreck.fire[static_cast<std::size_t>(k)]));
            best = best < 0.0f ? d : std::min(best, d);
        }
        dist[i] = i < engines ? 0.0f : best;
        farthest = std::max(farthest, dist[i]);
    }
    out.reserve(kept.size());
    for (std::size_t i = 0; i < kept.size(); ++i) {
        FlameSite site;
        site.at = kept[i];
        site.share = dist[i] / farthest;
        // Some spots burn tall, some low, so the flames don't stand like a fence.
        site.size_u =
            i < engines ? sizes[i] : s * (0.6f + 0.65f * unit(seed, static_cast<int>(i), 0, 23));
        out.push_back(site);
    }
    return out;
}

float wreck_char(float age_s, float fire_s) noexcept {
    return std::clamp(age_s / std::max(kLeastS, fire_s), 0.0f, 1.0f);
}

int wreck_char_step(float age_s, float fire_s) noexcept {
    const float steps = age_s / std::max(kLeastS, fire_s) * static_cast<float>(kWreckCharSteps);
    if (!(steps > 0.0f)) {
        return 0; // and a NaN
    }
    return steps >= static_cast<float>(kWreckCharSteps) ? kWreckCharSteps
                                                        : static_cast<int>(std::floor(steps));
}

float wreck_fire_strength(float age_s, const WreckFxParams& p) noexcept {
    if (age_s < 0.0f || age_s >= p.fire_s) {
        return 0.0f;
    }
    const float dying = std::max(kLeastS, p.dying_s);
    const float dying_from = p.fire_s - dying;
    return age_s <= dying_from ? 1.0f : (p.fire_s - age_s) / dying;
}

WreckFire wreck_fire(const std::vector<FlameSite>& sites, float heading_deg, float age_s,
                     float head_start_s, std::uint32_t seed, const WreckFxParams& p) {
    WreckFire fire;
    const float strength = wreck_fire_strength(age_s, p);
    if (strength <= 0.0f || sites.empty()) {
        return fire;
    }
    fire.stage = burn_stage(age_s + std::max(0.0f, head_start_s));
    fire.reach = kStageReach[static_cast<std::size_t>(fire.stage - 1)];
    fire.strength = strength;
    const int frame =
        static_cast<int>(std::floor(age_s * kWreckFlameFps)) % kFlameFrames + 1; // 1..4
    const Pose pose = wreck_pose(heading_deg);
    for (std::size_t i = 0; i < sites.size(); ++i) {
        const FlameSite& site = sites[i];
        const int id = static_cast<int>(i);
        if (site.share > fire.reach + 1e-4f) {
            continue; // not caught yet
        }
        // Fizzling out: the last little flames go out one by one, all over the wreck.
        if (strength < kFizzle && unit(seed, id, 0, 31) * kFizzle >= strength) {
            continue;
        }
        // The flames that caught first burn the biggest; each flickers frame to frame.
        const float heat = 1.25f - 0.45f * site.share / fire.reach;
        const float tall = 0.55f + 0.75f * unit(seed, id, frame, 32);
        const float wide = 0.8f + 0.4f * unit(seed, id, frame, 33);
        const Vec3 at = pose_point(site.at, pose);
        WreckFlame f;
        f.dx = at.x;
        f.dy = at.y;
        f.dz = at.z;
        f.height_u = kFlameTallU * site.size_u * heat * tall * strength;
        f.width_u = kFlameWideU * site.size_u * heat * wide * (0.35f + 0.65f * strength);
        f.lean = 0.7f * (unit(seed, id, frame, 34) - 0.5f);
        fire.flames.push_back(f);
    }
    // Back to front: the farther north first, and the lower first where they stand together.
    std::stable_sort(fire.flames.begin(), fire.flames.end(),
                     [](const WreckFlame& a, const WreckFlame& b) {
                         return a.dy - a.dz * 0.3f > b.dy - b.dz * 0.3f;
                     });
    return fire;
}

void paint_wreck_fire(Canvas& c, const WreckFire& fire, int cx, int cy, float scale) {
    wreck_fire_pixels(fire, cx, cy, scale,
                      [&c](int x, int y, Colour colour) { c.set(x, y, colour); });
}

BlastShape wreck_smoke(float plane_size, float wreck_top_u, float age_s, std::uint32_t seed,
                       const WreckFxParams& tuned) {
    BlastShape out;
    if (plane_size <= 0.0f || age_s < 0.0f || age_s >= tuned.smoke_s) {
        return out;
    }
    // Full height while the fire burns, then down to half: the column's shape stays the full
    // one's (how wide its puffs are and how far they've drifted by their height), and its puffs
    // fade out at its new, lower top, so it's the foot of the tall column.
    WreckFxParams q = tuned;
    q.smoke_lower_s = std::max(kLeastS, tuned.smoke_lower_s);
    q.smoke_late_share = std::clamp(tuned.smoke_late_share, kLeastSmokeShare, 1.0f);
    const float full = wreck_smoke_full_u(plane_size);
    const float top = wreck_smoke_top_u(plane_size, age_s, q);
    // It rises out of the fire, above the wreck's body, from the same height all its life.
    const float base = std::clamp(0.5f * wreck_top_u + 3.0f, 2.0f,
                                  std::max(2.0f, 0.4f * q.smoke_late_share * full));
    const float climb = std::max(1.0f, top - base);
    const float full_climb = full - base;
    const float r0 =
        1.2f + 2.6f * plane_size; // a puff's radius as it leaves: 3.8 u, a bomber's 6.4
    const float every = 0.55f * r0 / kSmokeRiseUps; // seconds between puffs leaving the wreck
    const float fade =
        std::clamp((q.smoke_s - age_s) / (kWreckSmokeThinning * q.smoke_s), 0.0f, 1.0f);
    const float sway_phase = kTwoPi * unit(seed, 0, 0, 41);
    // The puffs still climbing, each left at k * every; the lowest (the newest) first, so the
    // higher lie over the lower, as the bombs' smoke does.
    const int newest = static_cast<int>(std::floor(age_s / every));
    const int oldest =
        std::max(0, static_cast<int>(std::ceil((age_s - climb / kSmokeRiseUps) / every)));
    for (int k = newest; k >= oldest; --k) {
        const float risen = (age_s - static_cast<float>(k) * every) * kSmokeRiseUps;
        const float f = std::clamp(risen / climb, 0.0f, 1.0f);      // up its column now
        const float h = std::clamp(risen / full_climb, 0.0f, 1.0f); // up the full column
        BlastPuff p;
        // Straight up from the fire, then bending away east on the breeze, swaying a little.
        const float sway = std::sin(0.45f * age_s + 4.0f * h + sway_phase);
        p.dx = 0.22f * full * std::pow(h, 1.6f) + 0.05f * full * h * sway +
               0.5f * r0 * (unit(seed, k, 0, 42) - 0.5f);
        p.dy = 0.3f * r0 * (unit(seed, k, 0, 43) - 0.5f);
        p.dz = base + risen;
        // Thinner where it leaves the fire, swelling within the first few puffs.
        const float leaving = std::min(1.0f, h / 0.1f);
        p.radius_u = r0 * (1.0f + 1.4f * h) * (0.65f + 0.35f * leaving) *
                     (0.9f + 0.2f * unit(seed, k, 0, 44)) * (0.75f + 0.25f * fade);
        // Solid low down, breaking up toward its top.
        p.cover = (1.0f - 0.55f * f * f) * (0.5f + 0.5f * leaving) * std::pow(fade, 0.9f);
        p.light = mix(48, 43, 38, 66, 62, 56, f);
        p.dark = mix(22, 20, 18, 38, 36, 32, f);
        if (p.cover >= 0.04f) {
            out.puffs.push_back(p);
        }
    }
    return out;
}

} // namespace wof
