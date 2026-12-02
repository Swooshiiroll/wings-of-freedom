#pragma once

#include <cstdint>
#include <vector>

#include "core/canvas.hpp"

namespace wof {

// A bomb's crater (design/bomb_effects.md): a dug pit with a raised rim of fresh earth lit from the
// upper left like everything else, a halo of scorch streaks and a few dirt flecks, drawn flat on
// the ground in pixels. No SDL.

// How far each part of a crater reaches, as a share of the blast radius R: the pit, the rim and the
// scorch. The edges are made irregular by up to a tenth, so no two craters match.
inline constexpr float kCraterPit = 0.25f;
inline constexpr float kCraterRim = 0.40f;
inline constexpr float kCraterScorch = 0.55f;

// The crater of a bomb whose blast radius is `radius_u` u, as seen from 30 degrees above (a ground
// circle is a 2:1 ellipse) at 1x, its ground point at the middle of the picture. Every pixel is
// whole or clear. The seed varies one crater from another.
[[nodiscard]] Picture crater_picture(float radius_u, std::uint32_t seed);

// One crater on the ground.
struct Crater {
    float x = 0.0f;
    float y = 0.0f;
    float radius_u = 0.0f;
    std::uint32_t seed = 0;
    float fading_s = -1.0f; // negative: it stays; else how long it has been fading away
};

// The craters of a sortie: they stay until it ends, at most `most` of them. A new one over the
// limit starts the oldest fading, away over kCraterFadeS.
inline constexpr float kCraterFadeS = 2.0f;
inline constexpr int kCraters = 60;

class CraterField {
  public:
    explicit CraterField(int most = kCraters) noexcept : most_(most) {}

    void set_most(int most) noexcept;
    void add(float x, float y, float radius_u, std::uint32_t seed);
    void tick(float dt);
    void clear() noexcept { list_.clear(); }

    [[nodiscard]] const std::vector<Crater>& craters() const noexcept { return list_; }
    // 1 whole, falling to 0 as it fades.
    [[nodiscard]] static float alpha(const Crater& c) noexcept;

  private:
    int most_;
    std::vector<Crater> list_;
};

} // namespace wof
