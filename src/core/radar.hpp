#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/planes.hpp"

namespace wof {

struct World;

// The jet panel's radar (design/jet_panel.md): a square north-up map around your plane, in shares
// of its half-width. It only reads the world.

inline constexpr std::array<float, 3> kRadarMiles{2.0f, 5.0f, 12.0f};
inline constexpr int kRadarStart = 1;        // every flight starts on 5 miles
inline constexpr float kRadarLevelU = 20.0f; // within this of your height reads as level

enum class BlipKind : std::uint8_t { Fighter, Bomber, Escort, Teammate };

struct Blip {
    float x = 0.0f; // east of you
    float y = 0.0f; // north of you
    BlipKind kind = BlipKind::Fighter;
    std::int8_t height = 0; // 1 higher than you, -1 lower, 0 about level
    bool locked = false;    // the targeting aid's enemy

    friend constexpr bool operator==(const Blip&, const Blip&) = default;
};

struct RadarPicture {
    float miles = kRadarMiles[kRadarStart];
    std::vector<Blip> blips;
    // The battle area's edges, in the same shares from you.
    float west = -9.0f;
    float east = 9.0f;
    float south = -9.0f; // your runway is beyond it
    float north = 9.0f;
};

// A mile across the ground, in u.
[[nodiscard]] float u_per_mile(const PlaneScale& s) noexcept;

// What's within `miles` of body `me`, east-west and north-south: the enemy planes still flying
// (and training's drones), your escort, and the battle area's edges. `locked` is the targeting
// aid's body, or -1.
[[nodiscard]] RadarPicture radar_picture(const World& w, std::size_t me, int locked, float miles,
                                         const PlaneScale& scale);

// Whose arrow each plane gets at the view's edge, by body (design/flight.md, Enemies;
// design/multiplayer.md, Teammates): the enemy's, your escort's (none once it's heading home), each
// teammate's in their own colour (kPlayerArrows + their seat), and none for you or an empty seat.
inline constexpr int kNoArrow = -1;
inline constexpr int kEnemyArrows = 0;
inline constexpr int kEscortArrows = 1;
inline constexpr int kPlayerArrows = 10;
[[nodiscard]] std::vector<int> arrow_sides(const World& w, std::size_t you);

} // namespace wof
