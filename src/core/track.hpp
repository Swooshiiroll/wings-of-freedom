#pragma once

#include <cmath>

#include "core/body.hpp"

namespace wof {

struct Rules;

// Where a plane is and how it's moving: along its heading at its speed across the ground, turning
// as its bank turns it now (core/flight), and up or down at its height rate. Pilots look ahead with
// it to evade one another (core/ai.cpp), and the view for friends about to fly in
// (core/edge_arrows.hpp).
struct Track {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float heading = 0.0f; // radians
    float sin_h = 0.0f;   // and its sine and cosine
    float cos_h = 1.0f;
    float level = 0.0f; // u/s across the ground
    float climb = 0.0f; // u/s of height (at the height share)
    float turn = 0.0f;  // radians a second, right positive
};
[[nodiscard]] Track track_of(const Rules& rules, const Body& b) noexcept;

// Where it will be `s` seconds on, holding its turn.
[[nodiscard]] inline Track ahead(const Track& k, float s) noexcept {
    Track at = k;
    at.z += k.climb * s;
    if (std::abs(k.turn) < 1e-4f) {
        at.x += k.sin_h * k.level * s;
        at.y += k.cos_h * k.level * s;
        return at;
    }
    at.heading = k.heading + k.turn * s;
    at.sin_h = std::sin(at.heading);
    at.cos_h = std::cos(at.heading);
    const float r = k.level / k.turn;
    at.x += r * (k.cos_h - at.cos_h);
    at.y += r * (at.sin_h - k.sin_h);
    return at;
}

} // namespace wof
