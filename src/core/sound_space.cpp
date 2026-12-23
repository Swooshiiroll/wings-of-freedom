#include "core/sound_space.hpp"

#include <algorithm>
#include <cmath>

#include "core/dashboard.hpp"

namespace wof {

float sound_pan(float view_x, float view_w, const SoundParams& p) noexcept {
    if (view_w <= 0.0f) {
        return 0.0f;
    }
    const float half = view_w * 0.5f;
    return std::clamp((view_x - half) / half * p.pan_edge, -1.0f, 1.0f);
}

float heard_distance(float dx, float dy, float dz, const SoundParams& p) noexcept {
    const float h = dz * p.height_factor;
    return std::sqrt(dx * dx + dy * dy + h * h);
}

float distance_gain(float distance_u, const SoundParams& p) noexcept {
    const float d = std::max(0.0f, distance_u);
    const float range = std::max(1.0f, p.range_u);
    if (d >= range) {
        return 0.0f;
    }
    const float falloff = std::max(1.0f, p.falloff_u);
    const float fade = std::clamp((range - d) / (range * 0.25f), 0.0f, 1.0f);
    return std::clamp(falloff / (falloff + d) * fade, 0.0f, 1.0f);
}

float still_loud(std::uint32_t age, std::uint32_t full, std::uint32_t length) noexcept {
    const std::uint32_t falls = length > full ? length - full : 1;
    const float share = static_cast<float>(age > full ? age - full : 0) / static_cast<float>(falls);
    return std::pow(0.01f, std::clamp(share, 0.0f, 1.0f));
}

float sound_gain(const SoundPoint& listener, const SoundPoint& source,
                 const SoundParams& p) noexcept {
    return distance_gain(
        heard_distance(source.x - listener.x, source.y - listener.y, source.z - listener.z, p), p);
}

float doppler_ratio(const SoundPoint& listener, const SoundPoint& source,
                    const SoundParams& p) noexcept {
    const float hf = p.height_factor;
    const float dx = source.x - listener.x;
    const float dy = source.y - listener.y;
    const float dz = (source.z - listener.z) * hf;
    const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
    const float c = std::max(1.0f, p.sound_speed_u_s);
    if (d < 1e-3f || p.doppler <= 0.0f) {
        return 1.0f;
    }
    // Along the line from the listener to the source: the listener's speed toward it, and the
    // source's away from the listener.
    const float ux = dx / d;
    const float uy = dy / d;
    const float uz = dz / d;
    const float toward = (listener.vx * ux + listener.vy * uy + listener.vz * hf * uz) * p.doppler;
    const float away = (source.vx * ux + source.vy * uy + source.vz * hf * uz) * p.doppler;
    // f' = f (c + toward) / (c + away), the source never reaching the speed of sound toward you.
    const float num = std::max(0.0f, c + toward);
    const float den = std::max(0.1f * c, c + away);
    return std::clamp(num / den, kMinDoppler, kMaxDoppler);
}

float muffle_hz(float cockpit_share, float wound_share, const SoundParams& p) noexcept {
    const float worst = std::clamp(std::max(cockpit_share, wound_share), 0.0f, 1.0f);
    const float from = std::clamp(p.muffle_from, 0.0f, 0.99f);
    const float share = std::clamp((worst - from) / (1.0f - from), 0.0f, 1.0f);
    if (share <= 0.0f || p.muffle_depth <= 0.0f) {
        return kOpenHz;
    }
    return std::max(10.0f, kOpenHz / std::exp2(p.muffle_depth * share));
}

Muffle stack_muffles(const Muffle& a, const Muffle& b) noexcept {
    Muffle m;
    m.gain = a.gain * b.gain;
    if (a.hz >= kOpenHz || b.hz >= kOpenHz) {
        m.hz = std::min(a.hz, b.hz); // open air passes the other through
        return m;
    }
    // Each Butterworth low-pass is 1 / (1 + (f / fc)^4) in power, so the pair is 3 dB down where
    // (1 + u / A)(1 + u / B) = 2, with u = f^4, A and B the cutoffs^4. Counted from the lower
    // cutoff (A = 1, B = (hi / lo)^4 >= 1): u^2 + (1 + B) u - B = 0, its root taken as
    // 2B / ((1 + B) + sqrt((1 + B)^2 + 4B)), which stays exact as B grows.
    const double lo = std::max(1.0, static_cast<double>(std::min(a.hz, b.hz)));
    const double hi = std::max(lo, static_cast<double>(std::max(a.hz, b.hz)));
    const double r = hi / lo;
    const double big = r * r * r * r;
    const double u = 2.0 * big / ((1.0 + big) + std::sqrt((1.0 + big) * (1.0 + big) + 4.0 * big));
    m.hz = static_cast<float>(lo * std::sqrt(std::sqrt(u)));
    return m;
}

Muffle cockpit_muffle(Cockpit c, const SoundParams& p) noexcept {
    const bool open = c == Cockpit::Open;
    Muffle m;
    m.hz = std::clamp(open ? p.open_cockpit_hz : p.canopy_hz, 10.0f, kOpenHz);
    m.gain = std::clamp(open ? p.open_cockpit_gain : p.canopy_gain, 0.0f, 1.0f);
    return m;
}

Muffle outside_muffle(HearMode mode, bool from_cockpit, Cockpit c, const SoundParams& p) noexcept {
    return mode == HearMode::Simulation && from_cockpit ? cockpit_muffle(c, p) : Muffle{};
}

Muffle air_muffle(float distance_u, const SoundParams& p) noexcept {
    Muffle m;
    const float from = std::max(0.0f, p.falloff_u);
    const float to = std::max(from + 1.0f, p.range_u);
    const float share = std::clamp((distance_u - from) / (to - from), 0.0f, 1.0f);
    if (share > 0.0f) {
        const float far_hz = std::clamp(p.gun_far_hz, 10.0f, kOpenHz);
        m.hz = kOpenHz * std::exp2(share * std::log2(far_hz / kOpenHz));
    }
    return m;
}

float own_engine_gain(HearMode mode, const SoundParams& p) noexcept {
    return std::clamp(mode == HearMode::Simulation ? p.sim_own_engine : p.own_engine, 0.0f, 2.0f);
}

Muffle own_engine_muffle(HearMode mode, Cockpit c, const SoundParams& p) noexcept {
    Muffle m;
    if (mode == HearMode::Simulation) {
        const float hz = c == Cockpit::Open ? p.sim_own_open_cockpit_hz : p.sim_own_canopy_hz;
        m.hz = std::clamp(hz, 10.0f, kOpenHz);
    }
    return m;
}

float throttle_pitch(float throttle) noexcept {
    return engine_rpm(throttle, true) / kRecipeRpm;
}

float engine_share(float throttle, float idle_share) noexcept {
    if (idle_share <= 0.0f) {
        return throttle_pitch(throttle);
    }
    const float idle = std::min(1.0f, idle_share);
    return idle + (1.0f - idle) * std::clamp(throttle, 0.0f, 1.0f);
}

Heard fly_by_heard(float t, const SoundParams& p) noexcept {
    const float x = -kFlyByHalfU + kFlyBySpeedUS * std::clamp(t, 0.0f, kFlyBySeconds);
    const SoundPoint listener{};
    const SoundPoint source{x, kFlyByPassU, 0.0f, kFlyBySpeedUS, 0.0f, 0.0f};
    Heard h;
    h.gain = sound_gain(listener, source, p);
    // The screen from -kFlyByHalfU (its left edge) to kFlyByHalfU, two wide.
    h.pan = sound_pan(1.0f + x / kFlyByHalfU, 2.0f, p);
    h.pitch = doppler_ratio(listener, source, p);
    h.distance_u = heard_distance(source.x, source.y, source.z, p);
    return h;
}

} // namespace wof
