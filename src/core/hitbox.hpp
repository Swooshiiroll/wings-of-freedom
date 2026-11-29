#pragma once

#include <optional>

#include "core/body.hpp"
#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

// A plane as rounds see it, from above (design/flight.md, Hitting a plane): its body, a circle
// about its middle, and its wings out to their tips, as its model has them. In the model's frame,
// u: x toward the right wingtip, y toward the nose.
struct WingShape {
    float span = 0.0f; // middle to wingtip
    float back = 0.0f; // the wings' rearmost and foremost edges
    float front = 0.0f;
    float engine_in = 0.0f;  // engines out on the wings (a twin's): from here to here from the
    float engine_out = 0.0f; // middle, each side; both 0 without
};
[[nodiscard]] const WingShape& wing_shape(ModelId id);

struct PlaneHit {
    float t = 0.0f; // how far along the path, 0..1
    // What a round out on a wing strikes: that wing, or its engine. Empty near the body, where
    // the part is chosen by the odds.
    std::optional<Part> part;
};

// Where the path (x0, y0) to (x1, y1), across the ground, strikes the plane; empty if it misses.
// A wing already lost can't be hit.
[[nodiscard]] std::optional<PlaneHit> plane_hit(const Body& b, const WeaponParams& p, float x0,
                                                float y0, float x1, float y1) noexcept;

} // namespace wof
