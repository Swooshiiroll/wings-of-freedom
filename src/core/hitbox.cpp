#include "core/hitbox.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>
#include <vector>

#include "core/fighter.hpp"

namespace wof {
namespace {

[[nodiscard]] WingShape shape_of(ModelId id) {
    WingShape s;
    bool first = true;
    bool engine_first = true;
    for (const Block& b : airframe_model(id)) {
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

// Blocks further out than this from the middle line aren't the body (a twin's nacelles and pods).
constexpr float kBodyReach = 3.0f;
// Cockpit blocks closer together than twice this are one cockpit.
constexpr float kCockpitMargin = 0.5f;

[[nodiscard]] BodyShape body_of(ModelId id) {
    BodyShape s;
    bool first = true;
    bool tail_first = true;
    bool nacelle_first = true;
    for (const Block& b : airframe_model(id)) {
        if (b.part == Part::LeftWing || b.part == Part::RightWing) {
            continue;
        }
        float middle = 0.0f;
        Stretch along{b.corners[0].y, b.corners[0].y};
        for (const auto& at : b.corners) {
            middle += at.x / static_cast<float>(b.corners.size());
            along.back = std::min(along.back, at.y);
            along.front = std::max(along.front, at.y);
        }
        const bool engine = b.part == Part::Engine || b.part == Part::Engine2;
        if (std::abs(middle) > kBodyReach) {
            if (engine) {
                s.nacelle.back = nacelle_first ? along.back : std::min(s.nacelle.back, along.back);
                s.nacelle.front =
                    nacelle_first ? along.front : std::max(s.nacelle.front, along.front);
                nacelle_first = false;
            }
            continue;
        }
        s.rear = first ? along.back : std::min(s.rear, along.back);
        s.nose = first ? along.front : std::max(s.nose, along.front);
        first = false;
        if (engine) {
            s.engine.push_back(along);
        } else if (b.part == Part::Cockpit) {
            s.cockpit.push_back({along.back - kCockpitMargin, along.front + kCockpitMargin});
        } else if (b.part == Part::Tail) {
            s.tail_front = tail_first ? along.front : std::max(s.tail_front, along.front);
            tail_first = false;
        }
    }
    return s;
}

[[nodiscard]] bool within(const std::vector<Stretch>& stretches, float v) noexcept {
    return std::any_of(stretches.begin(), stretches.end(),
                       [v](const Stretch& s) { return v >= s.back && v <= s.front; });
}

// What a round crossing the body's middle line at v, from a side, strikes.
[[nodiscard]] Zone zone_at(const BodyShape& s, float v) noexcept {
    if (within(s.engine, v)) {
        return Zone::Nose;
    }
    if (within(s.cockpit, v)) {
        return Zone::Cockpit;
    }
    return v <= s.tail_front ? Zone::Rear : Zone::Middle;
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

const BodyShape& body_shape(ModelId id) {
    static const std::array<BodyShape, kModels> shapes = [] {
        std::array<BodyShape, kModels> all{};
        for (int i = 0; i < kModels; ++i) {
            all[static_cast<std::size_t>(i)] = body_of(static_cast<ModelId>(i));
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

    const BodyShape& body = body_shape(type.model);
    std::optional<float> t =
        enters(u0, v0, u1, v1, -p.body_half_u, p.body_half_u, body.rear, body.nose);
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
    const auto standing = [left, right](bool right_side) { return right_side ? right : left; };
    if (std::abs(du) <= std::abs(dv)) {
        // Along the body, from ahead or astern: where the whole line passes the middle.
        const float len2 = du * du + dv * dv;
        const float along = len2 > 0.0f ? -(u0 * du + v0 * dv) / len2 : 0.0f;
        const float side = u0 + du * along;
        const float out = std::abs(side);
        if (out > p.body_half_u && out <= wings.span && standing(side > 0.0f)) {
            const bool engine =
                wings.engine_out > 0.0f && out >= wings.engine_in && out <= wings.engine_out;
            hit.strike = {engine ? Zone::Engine : Zone::Wing, side > 0.0f};
        }
        return hit;
    }
    // From a side: where it crosses the body's middle line.
    const float v = v0 - u0 / du * dv;
    if (v < body.rear || v > body.nose) {
        // Past the body's end: it only clipped a wing.
        hit.strike = {Zone::Wing, u0 + du * *t > 0.0f};
        return hit;
    }
    const bool from_right = du < 0.0f;
    // A twin's near engine is in the way.
    const bool nacelle = wings.engine_out > 0.0f && v >= body.nacelle.back &&
                         v <= body.nacelle.front && standing(from_right);
    if (nacelle) {
        hit.strike = HitSpot{Zone::Engine, from_right};
        return hit;
    }
    const Zone zone = zone_at(body, v);
    // Engines side by side in the body: the near one is in the way.
    hit.strike = HitSpot{zone, zone == Zone::Nose && type.engines > 1 && from_right};
    return hit;
}

std::optional<HitSpot> plane_touch(const Body& b, const WeaponParams& p, float x0, float y0,
                                   float x1, float y1) noexcept {
    const PlaneType& type = plane_type(b.type);
    const WingShape& wings = wing_shape(type.model);
    const BodyShape& body = body_shape(type.model);
    const float h = b.heading_deg * std::numbers::pi_v<float> / 180.0f;
    const float s = std::sin(h);
    const float c = std::cos(h);
    const auto u_of = [&](float x, float y) { return (x - b.x) * c - (y - b.y) * s; };
    const auto v_of = [&](float x, float y) { return (x - b.x) * s + (y - b.y) * c; };
    const float u0 = u_of(x0, y0);
    const float v0 = v_of(x0, y0);
    const float u1 = u_of(x1, y1);
    const float v1 = v_of(x1, y1);
    const std::optional<float> in_body =
        enters(u0, v0, u1, v1, -p.body_half_u, p.body_half_u, body.rear, body.nose);
    const bool left = b.damage.left_wing > 0.0f;
    const bool right = b.damage.right_wing > 0.0f;
    std::optional<float> in_wings;
    if (left || right) {
        in_wings = enters(u0, v0, u1, v1, left ? -wings.span : 0.0f, right ? wings.span : 0.0f,
                          wings.back, wings.front);
    }
    if (!in_body && !in_wings) {
        return std::nullopt;
    }
    // Out on a wing first: that wing, or the engine on it (a twin's).
    if (in_wings && (!in_body || *in_wings < *in_body)) {
        const float u = u0 + (u1 - u0) * *in_wings;
        const float out = std::abs(u);
        if (out > p.body_half_u) {
            const bool engine =
                wings.engine_out > 0.0f && out >= wings.engine_in && out <= wings.engine_out;
            return HitSpot{engine ? Zone::Engine : Zone::Wing, u > 0.0f};
        }
    }
    // The body first: what's there along it.
    const float t = in_body ? *in_body : *in_wings;
    const float u = u0 + (u1 - u0) * t;
    const float v = v0 + (v1 - v0) * t;
    // In through the nose's face (the spinner is ahead of the engine itself): the nose, if an
    // engine is in the front of the body (not a twin's out on the wings, nor a jet's at the back);
    // through the tail's face, the tail.
    constexpr float kFace = 1e-3f;
    const bool engine_ahead = std::any_of(body.engine.begin(), body.engine.end(),
                                          [](const Stretch& e) { return e.front > 0.0f; });
    const Zone zone = v >= body.nose - kFace && engine_ahead ? Zone::Nose
                      : v <= body.rear + kFace               ? Zone::Rear
                                                             : zone_at(body, v);
    return HitSpot{zone, zone == Zone::Nose && type.engines > 1 && u > 0.0f};
}

} // namespace wof
