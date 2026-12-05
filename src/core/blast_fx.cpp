#include "core/blast_fx.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/hash.hpp"

namespace wof {
namespace {

constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

// A number in [0, 1) from the seed, the piece and what it's for.
[[nodiscard]] float unit(std::uint32_t seed, int piece, std::uint64_t salt) noexcept {
    return static_cast<float>(hash2(seed, piece, 0, salt) >> 40u) / 16777216.0f;
}

[[nodiscard]] float lerp(float a, float b, float t) noexcept {
    return a + (b - a) * std::clamp(t, 0.0f, 1.0f);
}

[[nodiscard]] Colour mix(int r0, int g0, int b0, int r1, int g1, int b1, float t) noexcept {
    return rgb(
        static_cast<int>(std::lround(lerp(static_cast<float>(r0), static_cast<float>(r1), t))),
        static_cast<int>(std::lround(lerp(static_cast<float>(g0), static_cast<float>(g1), t))),
        static_cast<int>(std::lround(lerp(static_cast<float>(b0), static_cast<float>(b1), t))));
}

[[nodiscard]] float ease_out(float t) noexcept {
    const float k = 1.0f - std::clamp(t, 0.0f, 1.0f);
    return 1.0f - k * k;
}

constexpr int kSmokePuffs = 7;
constexpr float kSmokeFrom = 0.12f; // the smoke starts to show behind the fire

void add_smoke(BlastShape& s, float radius_u, float t, std::uint32_t seed) {
    if (t < kSmokeFrom) {
        return;
    }
    const float v = std::clamp((t - kSmokeFrom) / (kBlastS - kSmokeFrom), 0.0f, 1.0f); // its age
    const float height = radius_u * 1.2f * (0.3f + 0.7f * ease_out(t / 1.5f)) * (1.0f + 0.25f * v);
    const float soot = std::pow(v, 0.7f); // black at first, then grey
    for (int i = 0; i < kSmokePuffs; ++i) {
        const float f = (static_cast<float>(i) + 0.5f) / static_cast<float>(kSmokePuffs);
        BlastPuff p;
        p.dx = radius_u * 0.14f * (unit(seed, i, 21) - 0.5f) * (0.5f + f);
        p.dy = radius_u * 0.14f * (unit(seed, i, 22) - 0.5f) * (0.5f + f);
        p.dz = height * f;
        p.radius_u = radius_u * (0.17f + 0.13f * f) * (1.0f + 0.9f * v);
        p.cover = std::clamp(1.0f * std::pow(1.0f - v, 1.2f) * (1.0f - 0.3f * f), 0.0f, 1.0f);
        p.light = mix(48, 43, 38, 147, 147, 140, soot);
        p.dark = mix(22, 20, 18, 105, 106, 100, soot);
        if (p.cover >= 0.04f) {
            s.puffs.push_back(p);
        }
    }
}

void add_fire(BlastShape& s, float radius_u, float t, std::uint32_t seed) {
    if (t >= kBlastFireS) {
        return;
    }
    const float u = t / kBlastFireS;
    const float size = radius_u * (0.18f + 0.46f * std::sqrt(u));
    const float lift = radius_u * 0.42f * u;
    // The outer fire: four lobes in red that darken and thin as it burns out.
    for (int k = 0; k < 4; ++k) {
        const float ang = kTwoPi * (static_cast<float>(k) / 4.0f + 0.08f * unit(seed, k, 31));
        BlastPuff p;
        p.dx = std::cos(ang) * size * 0.38f;
        p.dy = std::sin(ang) * size * 0.38f;
        p.dz = lift + size * 0.2f * (unit(seed, k, 32) - 0.5f);
        p.radius_u = size * 0.68f;
        p.cover = std::clamp(1.0f - 0.8f * std::max(0.0f, (u - 0.4f) / 0.6f), 0.05f, 1.0f);
        p.light = mix(214, 66, 28, 110, 30, 22, u);
        p.dark = mix(150, 40, 24, 70, 24, 20, u);
        s.puffs.push_back(p);
    }
    // The orange middle: three smaller lobes.
    for (int k = 0; k < 3; ++k) {
        const float ang = kTwoPi * (static_cast<float>(k) / 3.0f + 0.1f * unit(seed, k, 33));
        BlastPuff p;
        p.dx = std::cos(ang) * size * 0.25f;
        p.dy = std::sin(ang) * size * 0.25f;
        p.dz = lift + size * 0.1f;
        p.radius_u = size * 0.55f;
        p.cover = std::clamp(1.0f - 0.9f * std::max(0.0f, (u - 0.3f) / 0.7f), 0.05f, 1.0f);
        p.light = mix(255, 150, 40, 214, 90, 28, u);
        p.dark = mix(214, 100, 28, 170, 60, 24, u);
        s.puffs.push_back(p);
    }
    // The hot yellow core, gone by about half way.
    const float core = size * 0.42f * std::max(0.0f, 1.0f - u / 0.55f);
    if (core > 0.2f) {
        BlastPuff p;
        p.dz = lift + size * 0.15f;
        p.radius_u = core;
        p.light = rgb(255, 238, 150);
        p.dark = rgb(255, 206, 90);
        s.puffs.push_back(p);
    }
}

void add_flash(BlastShape& s, float radius_u, float t) {
    if (t >= kBlastFlashS) {
        return;
    }
    BlastPuff p;
    p.dz = radius_u * 0.12f;
    p.radius_u = radius_u * 0.55f * (0.5f + 5.0f * t);
    p.light = rgb(255, 248, 196);
    p.dark = rgb(255, 230, 150);
    s.puffs.push_back(p);
}

void add_flecks(BlastShape& s, float radius_u, float t, std::uint32_t seed) {
    const int count = 10 + static_cast<int>(radius_u * 0.5f);
    for (int i = 0; i < count; ++i) {
        const float flight = 0.55f + 0.35f * unit(seed, i, 12); // how long it's in the air
        if (t < 0.03f || t >= flight) {
            continue;
        }
        const float ang = kTwoPi * unit(seed, i, 10);
        const float range = radius_u * (0.30f + 0.60f * unit(seed, i, 11)); // never past 0.9 R
        const float peak = radius_u * (0.35f + 0.45f * unit(seed, i, 13));
        const float q = t / flight;
        BlastFleck f;
        f.dx = std::cos(ang) * range * q;
        f.dy = std::sin(ang) * range * q;
        f.dz = 4.0f * peak * q * (1.0f - q);
        f.colour = unit(seed, i, 14) < 0.5f ? rgb(64, 48, 34) : rgb(120, 96, 66);
        s.flecks.push_back(f);
    }
}

} // namespace

BlastShape blast_shape(float radius_u, float age_s, std::uint32_t seed) {
    BlastShape s;
    if (radius_u <= 0.0f || age_s < 0.0f || age_s >= kBlastS) {
        return s;
    }
    add_smoke(s, radius_u, age_s, seed);
    add_fire(s, radius_u, age_s, seed);
    add_flash(s, radius_u, age_s);
    add_flecks(s, radius_u, age_s, seed);
    if (age_s < kBlastRingS) {
        const float q = age_s / kBlastRingS;
        s.ring_u = radius_u * q;
        s.ring_cover = 0.55f * (1.0f - q);
    }
    return s;
}

void paint_blast(Canvas& c, const BlastShape& shape, int cx, int cy, float scale, int anchor_x,
                 int anchor_y) {
    blast_pixels(shape, cx, cy, scale, anchor_x, anchor_y,
                 [&c](int x, int y, Colour colour) { c.set(x, y, colour); });
}

ShakePx blast_shake(float distance_u, float radius_u, float age_s, std::uint32_t tick) noexcept {
    if (radius_u <= 0.0f || age_s < 0.0f || age_s >= kBlastShakeS ||
        distance_u >= kBlastShakeRangeR * radius_u) {
        return {};
    }
    // Full within 1.4 R, falling to nothing at 4 R; heavier blasts shake harder; it dies away.
    const float near = 1.0f - std::clamp((distance_u - kBlastShakeFullR * radius_u) /
                                             ((kBlastShakeRangeR - kBlastShakeFullR) * radius_u),
                                         0.0f, 1.0f);
    const float heavy = std::clamp(std::sqrt(radius_u / 20.0f), 0.7f, 1.4f);
    const float amp = (1.0f + near) * heavy * (1.0f - age_s / kBlastShakeS);
    const int ax = static_cast<int>(std::lround(amp));
    const int ay = static_cast<int>(std::lround(amp * 0.6f));
    return {(tick & 1u) != 0u ? ax : -ax, (tick & 2u) != 0u ? ay : -ay};
}

} // namespace wof
