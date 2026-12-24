#include "core/glide_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/balance.hpp"
#include "core/engine_sound.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

// The recipe's own blades a second.
constexpr float kPropPasses = 6.5f;

float of_glide(float speed_u_s, float u_per_mph) noexcept {
    return std::max(0.0f, speed_u_s) / std::max(1e-3f, u_per_mph * kGlideMph);
}

} // namespace

bool no_engine(const Body& b) noexcept {
    return b.outcome == Outcome::Flying && !engines_sound(b);
}

bool prop_turns(const Body& b) noexcept {
    const Damage& m = b.damage;
    return no_engine(b) && (m.engine > 0.0f || (m.engines > 1 && m.engine2 > 0.0f));
}

VoiceParams wind_heard(float speed_u_s, float u_per_mph, const SoundParams& p) noexcept {
    const float s = of_glide(speed_u_s, u_per_mph);
    VoiceParams v;
    v.gain = std::clamp(p.glide_wind * s * std::sqrt(s) * 0.45f, 0.0f, 1.2f);
    v.pitch = std::clamp(std::sqrt(s), 0.5f, 2.0f);
    return v;
}

VoiceParams prop_heard(float speed_u_s, int blades, float u_per_mph,
                       const SoundParams& p) noexcept {
    const float s = of_glide(speed_u_s, u_per_mph);
    const float passes =
        std::max(0.0f, p.glide_prop_rpm) * s * static_cast<float>(std::max(1, blades)) / 60.0f;
    VoiceParams v;
    v.gain = std::clamp(p.glide_prop * std::sqrt(s) * s * 0.75f, 0.0f, 1.5f);
    v.rpm = std::clamp(passes / kPropPasses, 0.125f, 8.0f);
    return v;
}

int GlideListen::playing() const noexcept {
    return static_cast<int>(std::count_if(voices_.begin(), voices_.end(),
                                          [](const Voice& v) { return v.on && !v.cut; }));
}

void GlideListen::dropped(int slot) noexcept {
    if (slot >= 0 && slot < kGlideSlots) {
        Voice& v = voices_[static_cast<std::size_t>(slot)];
        v.cut = v.on;
        v.at = tick_;
    }
}

void GlideListen::stop(int slot, std::vector<GlideAction>& out) {
    Voice& v = voices_[static_cast<std::size_t>(slot)];
    if (v.on && !v.cut) {
        GlideAction a;
        a.kind = GlideAction::Kind::Stop;
        a.slot = slot;
        out.push_back(a);
    }
    v = Voice{};
}

void GlideListen::stop_all(std::vector<GlideAction>& out) {
    for (int s = 0; s < kGlideSlots; ++s) {
        stop(s, out);
    }
}

void GlideListen::put(int slot, int body, const VoiceParams& heard, int& room,
                      std::vector<GlideAction>& out) {
    Voice& v = voices_[static_cast<std::size_t>(slot)];
    if (v.on && v.body != body) {
        stop(slot, out);
    }
    GlideAction a;
    a.slot = slot;
    a.params = heard;
    if (!v.on || v.cut) {
        if (v.cut) {
            // Dropped: not till there's room, nor before the engines are back.
            if (room <= 0 || waits_ || (tick_ >= v.at && tick_ - v.at < kBackAgainTicks) ||
                (came_back_ && back_at_ == tick_)) {
                return;
            }
            came_back_ = true;
            back_at_ = tick_;
        }
        a.prop = slot == kGlideProp;
        a.seed = static_cast<std::uint32_t>(body * 16 + slot + 1);
        --room;
        v.on = true;
        v.cut = false;
        v.body = body;
    } else if (worth_sending(v.sent, heard)) {
        a.kind = GlideAction::Kind::Set;
    } else {
        return;
    }
    v.sent = heard;
    out.push_back(a);
}

void GlideListen::plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
                       const SoundParams& p, std::uint32_t tick, bool wind, bool prop, int falls,
                       int room, bool engines_waiting, std::vector<GlideAction>& out) {
    tick_ = tick;
    waits_ = engines_waiting;
    const Ear ear = ear_of(bodies, listener, p);
    if (ear.from == HearFrom::Nowhere) {
        stop_all(out);
        return;
    }
    const float per_mph = rules.scale.u_per_mph;
    // The plane you're in, or the camera rides with. From your cockpit they come at your engine's
    // own level in the Sound Mode, where it fell silent: a bed under the fight in ARCADE.
    const Body& eye = bodies[static_cast<std::size_t>(listener.eye)];
    // So do the wind's over a plane you watch, as its engine did (#455), rising to a fall's level
    // as it goes down. Your own fall's is as it was.
    const float mine = own_engine_gain(listener.mode, p);
    const float bed = ear.from == HearFrom::Cockpit ? mine : 1.0f;
    float watching = 1.0f;
    if (ear.from == HearFrom::Camera && listener.eye != listener.you) {
        const float to = eye.damage.going_down ? 0.0f : 20.0f * std::log10(std::max(mine, 1e-6f));
        watched_db_ = watched_ == listener.eye ? glide_db(watched_db_, to, tick - watched_at_) : to;
        watched_at_ = tick;
        watched_ = listener.eye;
        watching = gain_of_db(watched_db_);
    } else {
        watched_ = -1;
    }
    if (wind && no_engine(eye)) {
        VoiceParams v = wind_heard(eye.speed_u_s, per_mph, p);
        v.gain *= ear.outside.gain * bed;
        v.trim = watching;
        v.muffle_hz = ear.outside.hz;
        put(kGlideWind, listener.eye, v, room, out);
    } else {
        stop(kGlideWind, out);
    }
    const EngineSound engine = body_engine(eye, rules);
    if (prop && ear.from == HearFrom::Cockpit && engine.blades > 0 && prop_turns(eye)) {
        VoiceParams v = prop_heard(eye.speed_u_s, engine.blades, per_mph, p);
        v.gain *= ear.outside.gain * bed;
        v.muffle_hz = ear.outside.hz;
        put(kGlideProp, listener.eye, v, room, out);
    } else {
        stop(kGlideProp, out);
    }
    // The others falling with no engine, the nearest first.
    const auto falling = [this](int body) {
        return std::any_of(voices_.begin() + 2, voices_.end(),
                           [body](const Voice& v) { return v.on && v.body == body; });
    };
    ranked_.clear();
    for (std::size_t i = 0; i < bodies.size() && wind; ++i) {
        const Body& b = bodies[i];
        const int body = static_cast<int>(i);
        if (body == listener.eye || !b.damage.going_down || !no_engine(b)) {
            continue;
        }
        const float gain =
            distance_gain(heard_distance(b.x - ear.at.x, b.y - ear.at.y, b.z - ear.at.z, p), p);
        const bool kept = falling(body);
        if (gain > 0.0f && (kept || gain >= kStartGain)) {
            ranked_.push_back({body, kept ? gain * kKeepHeard : gain});
        }
    }
    take_loudest(ranked_, std::clamp(falls, 0, kMaxFallWinds), heard_);
    for (int s = 2; s < kGlideSlots; ++s) {
        const Voice& v = voices_[static_cast<std::size_t>(s)];
        if (v.on && std::find(heard_.begin(), heard_.end(), v.body) == heard_.end()) {
            stop(s, out);
        }
    }
    for (const int body : heard_) {
        const auto has = std::find_if(voices_.begin() + 2, voices_.end(),
                                      [body](const Voice& v) { return v.on && v.body == body; });
        const auto at = has != voices_.end() ? has
                                             : std::find_if(voices_.begin() + 2, voices_.end(),
                                                            [](const Voice& v) { return !v.on; });
        if (at == voices_.end()) {
            continue;
        }
        const Body& b = bodies[static_cast<std::size_t>(body)];
        const SoundPoint from = body_point(b, p);
        const float away =
            heard_distance(from.x - ear.at.x, from.y - ear.at.y, from.z - ear.at.z, p);
        const Muffle through = stack_muffles(air_muffle(away, p), ear.outside);
        VoiceParams v = wind_heard(b.speed_u_s, per_mph, p);
        v.gain *= distance_gain(away, p) * through.gain;
        v.muffle_hz = through.hz;
        v.pan = sound_pan(listener.xf.at(b.x, b.y, b.z).x, listener.view_w, p);
        v.pitch *= doppler_ratio(ear.at, from, p);
        put(static_cast<int>(at - voices_.begin()), body, v, room, out);
    }
}

} // namespace wof
