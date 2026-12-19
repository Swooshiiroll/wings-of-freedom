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
    return h;
}

} // namespace wof
