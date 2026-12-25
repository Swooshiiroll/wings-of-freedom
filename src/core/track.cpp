#include "core/track.hpp"

#include <numbers>

#include "core/world.hpp"

namespace wof {

Track track_of(const Rules& rules, const Body& b) noexcept {
    constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;
    const PlaneRules& plane = plane_of(rules, b);
    const FlightParams& f = plane.flight;
    const float pitch = b.pitch_deg * kToRad;
    const float control = b.stalled ? f.stall_control : 1.0f;
    const float turn = b.damage.going_down
                           ? 0.0f
                           : turn_lean(b.bank_deg, f) * control * turn_rate(f, b.speed_u_s) *
                                 handling_of(b, plane.damage).turn_share;
    const float h = b.heading_deg * kToRad;
    return {b.x,
            b.y,
            b.z,
            h,
            std::sin(h),
            std::cos(h),
            b.speed_u_s * std::cos(pitch),
            b.speed_u_s * std::sin(pitch) * f.height_share,
            turn * kToRad};
}

} // namespace wof
