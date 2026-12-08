#pragma once

#include <optional>
#include <vector>

#include "core/body.hpp"
#include "core/damage.hpp"
#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

// A plane as rounds see it, from above (design/flight.md, Hitting a plane): its body, a box from
// its nose to its tail, and its wings out to their tips, as its model has them. In the model's
// frame, u: x toward the right wingtip, y toward the nose.
struct WingShape {
    float span = 0.0f; // middle to wingtip
    float back = 0.0f; // the wings' rearmost and foremost edges
    float front = 0.0f;
    float engine_in = 0.0f;  // engines out on the wings (a twin's): from here to here from the
    float engine_out = 0.0f; // middle, each side; both 0 without
};
[[nodiscard]] const WingShape& wing_shape(ModelId id);

// A stretch along the body.
struct Stretch {
    float back = 0.0f;
    float front = 0.0f;
};

// What lies where along a plane's body, for rounds crossing it from a side.
struct BodyShape {
    float rear = 0.0f; // the body's ends
    float nose = 0.0f;
    float tail_front = 0.0f;      // behind this is the tail
    std::vector<Stretch> engine;  // an engine in the nose
    std::vector<Stretch> cockpit; // the pilot (and a bomber's other crew places)
    Stretch nacelle;              // engines out on the wings (a twin's): where along they sit
};
[[nodiscard]] const BodyShape& body_shape(ModelId id);

struct PlaneHit {
    float t = 0.0f; // how far along the path, 0..1
    HitSpot strike; // where on the plane (core/damage.hpp)
};

// Where the path (x0, y0) to (x1, y1), across the ground, strikes the plane; empty if it misses.
// A wing already lost can't be hit.
[[nodiscard]] std::optional<PlaneHit> plane_hit(const Body& b, const WeaponParams& p, float x0,
                                                float y0, float x1, float y1) noexcept;

// Where the path first touches the plane, for a collision (design/crash_sites.md): unlike a round,
// which passes a wing and is judged where it crosses the body, the nearest part is what the path
// meets first: a wing (or the engine on it), or the body's nose, cockpit, middle or tail. A wing
// already lost isn't there. Empty if it misses.
[[nodiscard]] std::optional<HitSpot> plane_touch(const Body& b, const WeaponParams& p, float x0,
                                                 float y0, float x1, float y1) noexcept;

} // namespace wof
