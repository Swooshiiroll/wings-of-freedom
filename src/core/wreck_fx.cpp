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

// The fire's spread, by stage: the share of the wreck it has reached (FlameSite::share).
constexpr std::array<float, 4> kStageReach{0.12f, 0.38f, 0.66f, 1.0f};
constexpr float kSiteSpacingU = 3.8f; // between flame sites on a fighter's wreck
constexpr float kFlameTallU = 5.0f;   // a full flame's height on a fighter's wreck
constexpr float kFlameWideU = 1.7f;   // and its foot
constexpr float kFizzle = 0.3f;       // below this strength the flames go out one by one

// How fast the smoke's puffs climb.
constexpr float kSmokeRiseUps = 7.0f;

// How big a wreck's flames and smoke are against a fighter's: a bomber's are bigger.
[[nodiscard]] float size_of(float reach_u) noexcept {
    return std::clamp(std::sqrt(reach_u / 12.0f), 0.85f, 1.35f);
}

} // namespace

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

WreckPatch wreck_patch(const Wreck& wreck, float heading_deg, const std::vector<WreckBit>& bits) {
    const WreckExtent e = wreck_extent(wreck);
    const Vec3 mid = pose_point({e.mx, e.my, 0.0f}, wreck_pose(heading_deg));
    float radius = e.reach_u + kPatchMarginU;
    // The bits lie on clean ground: the patch shrinks until the nearest is past its soot and burnt
    // earth, but it always spreads under most of the wreck.
    for (const WreckBit& bit : bits) {
        radius = std::min(radius, (std::hypot(bit.dx - mid.x, bit.dy - mid.y) - kPatchBitClearU) /
                                      kPatchBitsFrom);
    }
    return {mid.x, mid.y, std::max(radius, kPatchLeast * e.reach_u)};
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
            const float burnt = kPatchBurntShare * (1.0f + 0.10f * burnt_edge.at(theta));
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

std::vector<FlameSite> wreck_flame_sites(const Wreck& wreck, std::uint32_t seed) {
    std::vector<FlameSite> out;
    if (wreck.blocks.empty()) {
        return out;
    }
    const WreckExtent e = wreck_extent(wreck);
    const float s = size_of(e.reach_u);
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

float wreck_fire_strength(float age_s) noexcept {
    if (age_s < 0.0f || age_s >= kWreckFireS) {
        return 0.0f;
    }
    const float dying_from = kWreckFireS - kWreckDyingS;
    return age_s <= dying_from ? 1.0f : (kWreckFireS - age_s) / kWreckDyingS;
}

WreckFire wreck_fire(const std::vector<FlameSite>& sites, float heading_deg, float age_s,
                     float head_start_s, std::uint32_t seed) {
    WreckFire fire;
    const float strength = wreck_fire_strength(age_s);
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

BlastShape wreck_smoke(float reach_u, float top_u, float age_s, std::uint32_t seed) {
    BlastShape out;
    if (reach_u <= 0.0f || age_s < 0.0f || age_s >= kWreckSmokeS) {
        return out;
    }
    const float top = wreck_smoke_top_u(reach_u);
    // It rises out of the fire, above the wreck's body.
    const float base = std::clamp(0.5f * top_u + 3.0f, 2.0f, 0.4f * top);
    const float climb = top - base;
    const float r0 = 1.6f + 0.2f * reach_u;
    const float every = 0.55f * r0 / kSmokeRiseUps; // seconds between puffs leaving the wreck
    const float fade =
        std::clamp((kWreckSmokeS - age_s) / (kWreckSmokeThinning * kWreckSmokeS), 0.0f, 1.0f);
    const float sway_phase = kTwoPi * unit(seed, 0, 0, 41);
    // The puffs still climbing, each left at k * every; the lowest (the newest) first, so the
    // higher lie over the lower, as the bombs' smoke does.
    const int newest = static_cast<int>(std::floor(age_s / every));
    const int oldest =
        std::max(0, static_cast<int>(std::ceil((age_s - climb / kSmokeRiseUps) / every)));
    for (int k = newest; k >= oldest; --k) {
        const float risen = (age_s - static_cast<float>(k) * every) * kSmokeRiseUps;
        const float f = std::clamp(risen / climb, 0.0f, 1.0f);
        BlastPuff p;
        // Straight up from the fire, then bending away east on the breeze, swaying a little.
        const float sway = std::sin(0.45f * age_s + 4.0f * f + sway_phase);
        p.dx = 0.22f * top * std::pow(f, 1.6f) + 0.05f * top * f * sway +
               0.5f * r0 * (unit(seed, k, 0, 42) - 0.5f);
        p.dy = 0.3f * r0 * (unit(seed, k, 0, 43) - 0.5f);
        p.dz = base + risen;
        // Thinner where it leaves the fire, swelling within the first few puffs.
        const float leaving = std::min(1.0f, f / 0.1f);
        p.radius_u = r0 * (1.0f + 1.4f * f) * (0.65f + 0.35f * leaving) *
                     (0.9f + 0.2f * unit(seed, k, 0, 44)) * (0.75f + 0.25f * fade);
        // Solid low down, breaking up toward the top.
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
