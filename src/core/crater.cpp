#include "core/crater.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "core/dither.hpp"
#include "core/hash.hpp"
#include "core/iso.hpp"

namespace wof {
namespace {

constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
constexpr float kRoot2 = std::numbers::sqrt2_v<float>;

// The light comes from the upper left of the screen: north-west on the ground.
constexpr float kSunX = -0.70710678f;
constexpr float kSunY = 0.70710678f;

constexpr Colour kFloor = rgb(30, 24, 20);
constexpr Colour kFloorLit = rgb(54, 42, 32); // the floor by the far wall, catching some light
constexpr Colour kShade = rgb(84, 64, 44);
constexpr Colour kMid = rgb(126, 98, 66);
constexpr Colour kLit = rgb(170, 138, 98);
constexpr Colour kCrest = rgb(190, 158, 114);
constexpr Colour kChar = rgb(38, 30, 24);
constexpr Colour kFleckDark = rgb(60, 46, 32);
constexpr Colour kFleckLight = rgb(110, 88, 60);

[[nodiscard]] float unit(std::uint32_t seed, int a, int b, std::uint64_t salt) noexcept {
    return static_cast<float>(hash2(seed, a, b, salt) >> 40u) / 16777216.0f;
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

} // namespace

Picture crater_picture(float radius_u, std::uint32_t seed) {
    const float reach = kCraterScorch * radius_u * 1.14f; // the scorch's most, in u
    const int half_w = static_cast<int>(std::ceil(kRoot2 * reach)) + 2;
    const int half_h = static_cast<int>(std::ceil(0.5f * kRoot2 * reach)) + 2;
    Picture pic;
    pic.w = half_w * 2 + 1;
    pic.h = half_h * 2 + 1;
    pic.pixels.assign(static_cast<std::size_t>(pic.w) * static_cast<std::size_t>(pic.h), Colour{0});

    const Wobble pit_edge(seed, 1);
    const Wobble rim_edge(seed, 2);
    const Wobble scorch_edge(seed, 3);
    const float streak_phase = kTwoPi * unit(seed, 0, 0, 4);

    for (int py = 0; py < pic.h; ++py) {
        for (int px = 0; px < pic.w; ++px) {
            // The ground point under this pixel's middle, in u from the crater's middle.
            const float gx = (static_cast<float>(px - half_w)) / kRoot2;
            const float gy = -(static_cast<float>(py - half_h)) * kRoot2;
            const float rho = std::hypot(gx, gy);
            const float theta = std::atan2(gy, gx);
            const float pit = kCraterPit * radius_u * (1.0f + 0.10f * pit_edge.at(theta));
            const float rim = kCraterRim * radius_u * (1.0f + 0.10f * rim_edge.at(theta));
            const float scorch = kCraterScorch * radius_u * (1.0f + 0.12f * scorch_edge.at(theta));
            const float nx = std::cos(theta);
            const float ny = std::sin(theta);
            Colour out = 0;
            if (rho <= pit) {
                // The floor: dark, a little lighter by the far wall where the light reaches it.
                const bool far_wall = (nx * -kSunX + ny * -kSunY) > 0.5f && rho > pit * 0.55f;
                out = far_wall ? kFloorLit : kFloor;
            } else if (rho <= rim) {
                const float s = (rho - pit) / std::max(0.001f, rim - pit);
                const bool inner = s < 0.45f;
                // Facing the light is lit: the outside of the rim on the sun's side, and the
                // inside of it on the far side.
                const float facing = (inner ? -1.0f : 1.0f) * (nx * kSunX + ny * kSunY);
                if (facing > 0.35f) {
                    out = (!inner && s > 0.45f && s < 0.62f) ? kCrest : kLit;
                } else if (facing > -0.35f) {
                    out = kMid;
                } else {
                    out = kShade;
                }
            } else if (rho <= scorch) {
                const float s = (rho - rim) / std::max(0.001f, scorch - rim);
                // Streaks run out from the pit, thinning as they go.
                const float streak = 0.5f + 0.5f * std::sin(theta * 9.0f + streak_phase + 4.0f * s);
                const float cover = 0.8f * (1.0f - s) * (0.3f + 0.7f * streak);
                if (dither_threshold(px, py) <= cover) {
                    out = kChar;
                } else if (unit(seed, px, py, 5) < 0.05f) {
                    out = unit(seed, px, py, 6) < 0.5f ? kFleckDark : kFleckLight;
                }
            }
            pic.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(pic.w) +
                       static_cast<std::size_t>(px)] = out;
        }
    }
    return pic;
}

void CraterField::set_most(int most) noexcept {
    most_ = std::max(1, most);
}

void CraterField::add(float x, float y, float radius_u, std::uint32_t seed) {
    list_.push_back(Crater{x, y, radius_u, seed, -1.0f});
    int staying = static_cast<int>(std::count_if(
        list_.begin(), list_.end(), [](const Crater& c) { return c.fading_s < 0.0f; }));
    // Past the limit the oldest start fading (the list is oldest first).
    for (Crater& c : list_) {
        if (staying <= most_) {
            break;
        }
        if (c.fading_s < 0.0f) {
            c.fading_s = 0.0f;
            --staying;
        }
    }
}

void CraterField::tick(float dt) {
    for (Crater& c : list_) {
        if (c.fading_s >= 0.0f) {
            c.fading_s += dt;
        }
    }
    std::erase_if(list_, [](const Crater& c) { return c.fading_s >= kCraterFadeS; });
}

float CraterField::alpha(const Crater& c) noexcept {
    return c.fading_s < 0.0f ? 1.0f : std::clamp(1.0f - c.fading_s / kCraterFadeS, 0.0f, 1.0f);
}

} // namespace wof
