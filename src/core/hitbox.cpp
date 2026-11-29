#include "core/hitbox.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

#include "core/fighter.hpp"

namespace wof {
namespace {

[[nodiscard]] WingShape shape_of(ModelId id) {
    WingShape s;
    bool first = true;
    bool engine_first = true;
    for (const Block& b : plane_model(id)) {
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        float low = 0.0f;
        float high = 0.0f;
        float middle = 0.0f;
        for (std::size_t i = 0; i < b.corners.size(); ++i) {
            const float x = std::abs(b.corners[i].x);
            low = i == 0 ? x : std::min(low, x);
            high = i == 0 ? x : std::max(high, x);
            middle += b.corners[i].x / static_cast<float>(b.corners.size());
            if (wing) {
                s.span = std::max(s.span, x);
                s.back = first ? b.corners[i].y : std::min(s.back, b.corners[i].y);
                s.front = first ? b.corners[i].y : std::max(s.front, b.corners[i].y);
                first = false;
            }
        }
        // An engine off the middle line is out on a wing.
        if ((b.part == Part::Engine || b.part == Part::Engine2) && std::abs(middle) > 3.0f) {
            s.engine_in = engine_first ? low : std::min(s.engine_in, low);
            s.engine_out = engine_first ? high : std::max(s.engine_out, high);
            engine_first = false;
        }
    }
    return s;
}

// Where along the segment (u0, v0)-(u1, v1) it first enters the box, 0..1.
[[nodiscard]] std::optional<float> enters(float u0, float v0, float u1, float v1, float u_lo,
                                          float u_hi, float v_lo, float v_hi) noexcept {
    float in = 0.0f;
    float out = 1.0f;
    const std::array<std::array<float, 4>, 2> axes = {
        {{u0, u1 - u0, u_lo, u_hi}, {v0, v1 - v0, v_lo, v_hi}}};
    for (const auto& [from, step, lo, hi] : axes) {
        if (std::abs(step) < 1e-6f) {
            if (from < lo || from > hi) {
                return std::nullopt;
            }
            continue;
        }
        float a = (lo - from) / step;
        float b = (hi - from) / step;
        if (a > b) {
            std::swap(a, b);
        }
        in = std::max(in, a);
        out = std::min(out, b);
    }
    return in <= out ? std::optional<float>(in) : std::nullopt;
}

} // namespace

const WingShape& wing_shape(ModelId id) {
    static const std::array<WingShape, kModels> shapes = [] {
        std::array<WingShape, kModels> all{};
        for (int i = 0; i < kModels; ++i) {
            all[static_cast<std::size_t>(i)] = shape_of(static_cast<ModelId>(i));
        }
        return all;
    }();
    return shapes[static_cast<std::size_t>(id)];
}

std::optional<PlaneHit> plane_hit(const Body& b, const WeaponParams& p, float x0, float y0,
                                  float x1, float y1) noexcept {
    const PlaneType& type = plane_type(b.type);
    const WingShape& wings = wing_shape(type.model);
    // The path in the plane's own frame: u toward its right wingtip, v toward its nose.
    const float h = b.heading_deg * std::numbers::pi_v<float> / 180.0f;
    const float s = std::sin(h);
    const float c = std::cos(h);
    const auto u_of = [&](float x, float y) { return (x - b.x) * c - (y - b.y) * s; };
    const auto v_of = [&](float x, float y) { return (x - b.x) * s + (y - b.y) * c; };
    const float u0 = u_of(x0, y0);
    const float v0 = v_of(x0, y0);
    const float u1 = u_of(x1, y1);
    const float v1 = v_of(x1, y1);
    const float du = u1 - u0;
    const float dv = v1 - v0;
    const float len2 = du * du + dv * dv;
    // How far along the line it passes closest to the middle.
    const float along = len2 > 0.0f ? -(u0 * du + v0 * dv) / len2 : 0.0f;

    std::optional<float> t;
    const float near_t = std::clamp(along, 0.0f, 1.0f);
    if (std::hypot(u0 + du * near_t, v0 + dv * near_t) <= p.hit_radius_u * type.size) {
        t = near_t;
    }
    const bool left = b.damage.left_wing > 0.0f;
    const bool right = b.damage.right_wing > 0.0f;
    if (const auto at = enters(u0, v0, u1, v1, left ? -wings.span : 0.0f, right ? wings.span : 0.0f,
                               wings.back, wings.front);
        at.has_value() && (left || right)) {
        t = t.has_value() ? std::min(*t, *at) : *at;
    }
    if (!t.has_value()) {
        return std::nullopt;
    }

    PlaneHit hit;
    hit.t = *t;
    // Where the whole line passes the middle: out to one side, it's that wing (or its engine).
    const float side = u0 + du * along;
    const float out = std::abs(side);
    if (out > p.body_half_u && out <= wings.span && (side < 0.0f ? left : right)) {
        const bool engine =
            wings.engine_out > 0.0f && out >= wings.engine_in && out <= wings.engine_out;
        if (engine) {
            hit.part = side < 0.0f ? Part::Engine : Part::Engine2;
        } else {
            hit.part = side < 0.0f ? Part::LeftWing : Part::RightWing;
        }
    }
    return hit;
}

} // namespace wof
