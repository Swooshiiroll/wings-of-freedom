#include "core/engine_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/planes.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;

// Whether two settings are further apart than `share` of the larger (and than `floor`).
bool moved(float a, float b, float share, float floor) noexcept {
    return std::abs(a - b) > std::max(floor, share * std::max(std::abs(a), std::abs(b)));
}

// A body's noise seed: two planes with one engine don't hiss or bark in step.
std::uint32_t seed_of(int body, std::uint8_t type) noexcept {
    std::uint32_t x =
        (static_cast<std::uint32_t>(body + 1) * 0x9e3779b9u) ^ (std::uint32_t{type} * 0x85ebca6bu);
    x ^= x >> 16u;
    x *= 0x7feb352du;
    x ^= x >> 15u;
    return x;
}

} // namespace

SoundPoint body_point(const Body& b, const SoundParams& p) noexcept {
    SoundPoint s{b.x, b.y, b.z};
    if (b.outcome != Outcome::Flying) {
        return s;
    }
    const bool falling = b.damage.going_down;
    const float course = (falling ? b.damage.course_deg : b.heading_deg) * kToRad;
    const float path = (falling ? b.damage.dive_deg : b.pitch_deg) * kToRad;
    const float across = b.speed_u_s * std::cos(path);
    // A stalled or recovering plane falls at its own rate, wherever its nose is (core/flight.cpp).
    const float up = !falling && b.sinking ? b.climb_u_s : b.speed_u_s * std::sin(path);
    s.vx = std::sin(course) * across;
    s.vy = std::cos(course) * across;
    s.vz = p.height_factor > 0.0f ? up / p.height_factor : 0.0f;
    return s;
}

bool engine_running(const Body& b) noexcept {
    return b.outcome == Outcome::Flying && b.engine_on;
}

Ear ear_of(std::span<const Body> bodies, const Listener& listener, const SoundParams& p) noexcept {
    Ear ear;
    const auto count = static_cast<int>(bodies.size());
    if (listener.eye < 0 || listener.eye >= count) {
        return ear;
    }
    const Body& eye = bodies[static_cast<std::size_t>(listener.eye)];
    ear.at = body_point(eye, p);
    // In your cockpit while you fly (owner, 2026-12-19): with your engine stopped too, gliding,
    // where your bed falls silent. Going down, you hear from the camera.
    if (listener.eye == listener.you && in_the_fight(eye)) {
        ear.from = HearFrom::Cockpit;
        ear.bed = engine_running(eye) ? listener.you : -1;
        // Through your own plane's cockpit, in SIMULATION.
        const auto type = static_cast<PlaneId>(std::min<int>(eye.type, kPlaneTypes - 1));
        ear.outside = outside_muffle(listener.mode, true, cockpit_of(type), p);
    } else {
        ear.from = HearFrom::Camera; // open air: no cockpit
    }
    return ear;
}

EngineSound body_engine(const Body& b, const Rules& rules) noexcept {
    const auto type = static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1));
    if (b.fit >= 0) {
        const auto at = static_cast<std::size_t>(b.fit);
        if (at < rules.fits.size() && rules.fits[at].type == type) {
            return engine_sound(rules.fits[at]);
        }
    }
    return engine_sound(type, Outfit{});
}

int EngineRecipes::key_of(EngineFamily f) const noexcept {
    const auto i = static_cast<std::size_t>(f);
    if (i < static_cast<std::size_t>(kEngineFamilies) && recipe[i] != nullptr) {
        return static_cast<int>(i);
    }
    return recipe[kFallbackRecipe] != nullptr ? kFallbackRecipe : -1;
}

float recipe_rpm_share(float throttle, const Recipe& recipe) noexcept {
    return engine_share(throttle, static_cast<float>(recipe.idle) / static_cast<float>(kUnity));
}

VoiceParams own_engine_heard(const Body& b, const EngineTune& tune, const Recipe& recipe,
                             const SoundParams& p, HearMode mode) noexcept {
    VoiceParams v;
    v.gain = own_engine_gain(mode, p);
    v.pan = 0.0f;
    v.pitch = 1.0f;
    // Through your own cockpit in SIMULATION (owner, 2026-12-19): duller, as loud.
    const auto type = static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1));
    v.muffle_hz = own_engine_muffle(mode, cockpit_of(type), p).hz;
    v.rpm = recipe_rpm_share(b.throttle, recipe);
    v.engine = tune;
    return v;
}

VoiceParams engine_heard(const Body& b, const SoundPoint& at, const ViewXf& xf, float view_w,
                         const EngineTune& tune, const Recipe& recipe, const SoundParams& p,
                         const Muffle& outside) noexcept {
    VoiceParams v;
    const SoundPoint from = body_point(b, p);
    v.gain = sound_gain(at, from, p) * outside.gain;
    v.pan = sound_pan(xf.at(b.x, b.y, b.z).x, view_w, p);
    v.pitch = doppler_ratio(at, from, p);
    v.muffle_hz = outside.hz;
    v.rpm = recipe_rpm_share(b.throttle, recipe);
    v.engine = tune;
    return v;
}

bool worth_sending(const VoiceParams& sent, const VoiceParams& now) noexcept {
    return sent.engine != now.engine || moved(sent.gain, now.gain, kGainStep, 0.001f) ||
           std::abs(sent.pan - now.pan) > kPanStep ||
           moved(sent.pitch, now.pitch, kPitchStep, 0.0f) ||
           moved(sent.rpm, now.rpm, kPitchStep, 0.0f) ||
           moved(sent.muffle_hz, now.muffle_hz, kPitchStep, 0.0f);
}

void choose_heard(std::span<const Body> bodies, int bed, const SoundPoint& at,
                  std::span<const int> before, int cap, const SoundParams& p,
                  std::vector<HeardRank>& scratch, std::vector<int>& out) {
    out.clear();
    scratch.clear();
    if (cap <= 0) {
        return;
    }
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const Body& b = bodies[i];
        const int body = static_cast<int>(i);
        if (body == bed || !engine_running(b)) {
            continue;
        }
        const float gain = distance_gain(heard_distance(b.x - at.x, b.y - at.y, b.z - at.z, p), p);
        const bool kept = std::find(before.begin(), before.end(), body) != before.end();
        if (gain <= 0.0f || (!kept && gain < kStartGain)) {
            continue;
        }
        scratch.push_back({body, kept ? gain * kKeepHeard : gain});
    }
    const auto louder = [](const HeardRank& a, const HeardRank& b) {
        return a.rank != b.rank ? a.rank > b.rank : a.body < b.body;
    };
    const auto n = std::min(scratch.size(), static_cast<std::size_t>(cap));
    std::partial_sort(scratch.begin(), scratch.begin() + static_cast<std::ptrdiff_t>(n),
                      scratch.end(), louder);
    for (std::size_t i = 0; i < n; ++i) {
        out.push_back(scratch[i].body);
    }
}

EngineListen::EngineListen() {
    before_.reserve(kEngineSlots);
    heard_.reserve(kEngineSlots);
}

void EngineListen::stop_all(std::vector<EngineAction>& out) {
    for (std::size_t s = 0; s < voices_.size(); ++s) {
        Voice& v = voices_[s];
        if (v.on) {
            EngineAction a;
            a.kind = EngineAction::Kind::Stop;
            a.slot = static_cast<int>(s);
            a.body = v.body;
            out.push_back(a);
            v = Voice{};
        }
    }
}

void EngineListen::plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
                        const EngineRecipes& recipes, const SoundParams& p,
                        std::vector<EngineAction>& out) {
    const Ear ear = ear_of(bodies, listener, p);
    if (ear.from == HearFrom::Nowhere) {
        stop_all(out);
        return;
    }

    // Who's heard now: your own engine, the bed (from the cockpit, while it runs), then the others,
    // loudest first (from the camera, the plane it rides with among them).
    before_.clear();
    for (const Voice& v : voices_) {
        if (v.on && v.body != ear.bed) {
            before_.push_back(v.body);
        }
    }
    choose_heard(bodies, ear.bed, ear.at, before_, std::clamp(p.engine_voices, 0, kMaxEngineVoices),
                 p, ranked_, heard_);
    if (ear.bed >= 0) {
        heard_.insert(heard_.begin(), ear.bed);
    }

    // Let go of those no longer heard, and those whose engine or recipe has changed (they start
    // again below).
    for (std::size_t s = 0; s < voices_.size(); ++s) {
        Voice& v = voices_[s];
        if (!v.on) {
            continue;
        }
        bool keep = std::find(heard_.begin(), heard_.end(), v.body) != heard_.end();
        if (keep) {
            const EngineSound now = body_engine(bodies[static_cast<std::size_t>(v.body)], rules);
            const int key = recipes.key_of(now.family);
            keep = now == v.engine && key == v.recipe && key >= 0 &&
                   recipes.generation[static_cast<std::size_t>(key)] == v.generation;
        }
        if (!keep) {
            EngineAction a;
            a.kind = EngineAction::Kind::Stop;
            a.slot = static_cast<int>(s);
            a.body = v.body;
            out.push_back(a);
            v = Voice{};
        }
    }

    // Start those newly heard, and set the rest where they've moved enough.
    for (const int body : heard_) {
        const Body& b = bodies[static_cast<std::size_t>(body)];
        auto slot = std::find_if(voices_.begin(), voices_.end(),
                                 [body](const Voice& v) { return v.on && v.body == body; });
        const bool fresh = slot == voices_.end();
        EngineSound engine;
        int key = -1;
        if (fresh) {
            engine = body_engine(b, rules);
            key = recipes.key_of(engine.family);
            slot =
                std::find_if(voices_.begin(), voices_.end(), [](const Voice& v) { return !v.on; });
            if (key < 0 || slot == voices_.end()) {
                continue; // nothing to play it with
            }
        } else {
            engine = slot->engine;
            key = slot->recipe;
        }
        const Recipe& recipe = *recipes.recipe[static_cast<std::size_t>(key)];
        // Its recipe's high-cut times the tuning's (sound.engine_highcut): a new value is a new
        // tune, so a voice playing is set to it (worth_sending) and its synth glides there.
        const EngineTune tune = engine_tune(engine, recipe, p.twin_detune, p.engine_highcut);
        // Yours from the cockpit (loud and close in SIMULATION, through your cockpit's lighter
        // muffle); the others through it (open air in ARCADE and from the camera).
        const VoiceParams heard = body == ear.bed
                                      ? own_engine_heard(b, tune, recipe, p, listener.mode)
                                      : engine_heard(b, ear.at, listener.xf, listener.view_w, tune,
                                                     recipe, p, ear.outside);
        EngineAction a;
        a.slot = static_cast<int>(slot - voices_.begin());
        a.body = body;
        a.params = heard;
        if (fresh) {
            a.kind = EngineAction::Kind::Start;
            a.family = engine.family;
            a.recipe = key;
            a.seed = seed_of(body, b.type);
            slot->on = true;
            slot->body = body;
            slot->engine = engine;
            slot->recipe = key;
            slot->generation = recipes.generation[static_cast<std::size_t>(key)];
        } else if (worth_sending(slot->sent, heard)) {
            a.kind = EngineAction::Kind::Set;
        } else {
            continue;
        }
        slot->sent = heard;
        out.push_back(a);
    }
}

} // namespace wof
