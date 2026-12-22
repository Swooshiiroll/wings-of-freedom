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

// Your own engine as heard from your cockpit, and another plane's from `at`: everything but what it
// plays (a recipe's rpm and tune, or the model's inputs).
VoiceParams own_heard(const Body& b, const SoundParams& p, HearMode mode) noexcept {
    VoiceParams v;
    v.gain = own_engine_gain(mode, p);
    v.pan = 0.0f;
    v.pitch = 1.0f;
    // Through your own cockpit in SIMULATION (owner, 2026-12-19): duller, as loud.
    const auto type = static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1));
    v.muffle_hz = own_engine_muffle(mode, cockpit_of(type), p).hz;
    return v;
}

VoiceParams outside_heard(const Body& b, const SoundPoint& at, const ViewXf& xf, float view_w,
                          const SoundParams& p, const Muffle& outside) noexcept {
    VoiceParams v;
    const SoundPoint from = body_point(b, p);
    v.gain = sound_gain(at, from, p) * outside.gain;
    v.pan = sound_pan(xf.at(b.x, b.y, b.z).x, view_w, p);
    v.pitch = doppler_ratio(at, from, p);
    v.muffle_hz = outside.hz;
    return v;
}

// A plane's revs input, its engine idling at its spec's idle.
RevsInput revs_in(const Body& b, const EngineSound& e, const EngineRecipes& recipes,
                  const RevsParams& rp) noexcept {
    RevsInput in = revs_input(b);
    const auto f = static_cast<std::size_t>(e.family);
    const int idle = f < recipes.idle_rpm.size() ? recipes.idle_rpm[f] : 0;
    in.idle_share = idle_share_of(idle, e.rpm, rp.idle_share);
    return in;
}

// Whether either engine still turns.
bool turning(const EngineRevs& revs) noexcept {
    return revs.revs(0) >= kSpunDown || revs.revs(1) >= kSpunDown;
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

bool EngineRecipes::on_model(const EngineSound& e) const noexcept {
    const auto i = static_cast<std::size_t>(e.family);
    return i < model.size() && model[i] && e.rpm > 0 && e.family != EngineFamily::Jet;
}

namespace {

// Where level_speed_u_s looks: from the dive limit (top) down to the stall's margin (hold), in
// kLevelSteps.
constexpr int kLevelSteps = 128;
struct LevelSearch {
    float hold;
    float top;
    float step;
};
LevelSearch level_search(const FlightParams& f) noexcept {
    const float hold = stall_speed_at(f, 0.0f) + f.stall_margin_u_s;
    const float top = std::max(hold, f.dive_limit_u_s);
    return {hold, top, (top - hold) / kLevelSteps};
}

// The least level_speed_u_s can give for `f` at any throttle: the stall's margin, or its last look
// should the float steps end a hair under it.
float least_level_u_s(const LevelSearch& s) noexcept {
    return std::min(s.hold, s.top - s.step * static_cast<float>(kLevelSteps));
}

} // namespace

float level_speed_u_s(const Aero& a, const FlightParams& f, float throttle) noexcept {
    const float t = std::clamp(throttle, 0.0f, 1.0f);
    // What's left of the thrust over the drag, level, at a speed: it holds that speed at 0.
    const auto spare = [&](float v) { return thrust(a, v, t) - drag(a, f, v); };
    const auto [hold, top, step] = level_search(f);
    if (spare(top) >= 0.0f) {
        return top;
    }
    // Slowing from above, it settles where the spare first reaches 0: the fastest speed where
    // the thrust meets the drag. Looked for from the dive limit down, then pinned between.
    float hi = top;
    for (int i = 1; i <= kLevelSteps; ++i) {
        const float v = top - step * static_cast<float>(i);
        if (spare(v) >= 0.0f) {
            float lo = v;
            for (int k = 0; k < 24; ++k) {
                const float mid = 0.5f * (lo + hi);
                (spare(mid) >= 0.0f ? lo : hi) = mid;
            }
            return 0.5f * (lo + hi);
        }
        hi = v;
    }
    return hold; // too little throttle to fly level anywhere: it sinks, holding the stall's margin
}

float overrun_of(float throttle, float speed_u_s, float level_u_s, const FlightParams& f) noexcept {
    const float back = std::clamp((kOverrunThrottle - throttle) / kOverrunThrottle, 0.0f, 1.0f);
    if (back <= 0.0f) {
        return 0.0f;
    }
    const float from = level_u_s + kOverrunFrom * f.max_level_u_s;
    const float span = f.dive_limit_u_s - from;
    const float dive = span > 0.0f ? std::clamp((speed_u_s - from) / span, 0.0f, 1.0f)
                                   : (speed_u_s > from ? 1.0f : 0.0f);
    return back * dive;
}

float body_overrun(const Body& b, const Rules& rules) noexcept {
    if (b.outcome != Outcome::Flying || b.throttle >= kOverrunThrottle) {
        return 0.0f; // (its level speed not looked for: no overrun at that throttle at any speed)
    }
    // As the flight model flies it now (core/world.cpp, step): its own rules, a damaged engine's
    // lower power.
    const PlaneRules& plane = plane_of(rules, b);
    // No faster than the least level speed it could have (at any throttle and power) plus
    // kOverrunFrom of its top speed: overrun_of's dive starts above that, so it's 0 as the whole
    // sum would give (the same float steps), with its level speed not looked for.
    if (b.speed_u_s <=
        least_level_u_s(level_search(plane.flight)) + kOverrunFrom * plane.flight.max_level_u_s) {
        return 0.0f;
    }
    const Aero a = aero_now(b, plane, handling_of(b, plane.damage));
    return overrun_of(b.throttle, b.speed_u_s, level_speed_u_s(a, plane.flight, b.throttle),
                      plane.flight);
}

std::int32_t airspeed_m_s(float speed_u_s, const PlaneScale& s) noexcept {
    return static_cast<std::int32_t>(std::lround(mph_of(speed_u_s, s) * 0.44704f));
}

std::array<EngineInputs, 2> model_inputs(const Body& b, const EngineSound& e,
                                         const EngineRevs& revs, const RevsInput& in,
                                         const Rules& rules, const SoundParams& p) noexcept {
    std::array<EngineInputs, 2> out{};
    const int engines = std::clamp(e.engines, 1, 2);
    const std::int32_t airspeed =
        b.outcome == Outcome::Flying ? airspeed_m_s(b.speed_u_s, rules.scale) : 0;
    const bool any = in.running[0] || (engines > 1 && in.running[1]);
    const auto overrun =
        static_cast<std::int32_t>(std::lround((any ? body_overrun(b, rules) : 0.0f) * kUnity));
    const std::int32_t highcut = highcut_q16(p.engine_highcut);
    for (int k = 0; k < engines; ++k) {
        const auto i = static_cast<std::size_t>(k);
        const bool running = in.running[i];
        const float share = revs.revs(k);
        EngineInputs& m = out[i];
        if (running || share >= kSpunDown) {
            const float detune = k == 1 ? 1.0f + p.twin_detune : 1.0f;
            const double rpm = static_cast<double>(share) * e.rpm * detune;
            m.rpm = static_cast<std::int32_t>(std::lround(std::clamp(rpm, 0.0, 30'000.0) * kUnity));
        }
        m.load = static_cast<std::int32_t>(std::lround(engine_load(in.throttle, running) * kUnity));
        m.overrun = running ? overrun : 0;
        m.firing = running;
        m.airspeed = airspeed;
        m.highcut = highcut;
    }
    for (int k = engines; k < 2; ++k) {
        out[static_cast<std::size_t>(k)].firing = false; // no such engine
    }
    return out;
}

float recipe_rpm_share(float throttle, const Recipe& recipe) noexcept {
    return engine_share(throttle, static_cast<float>(recipe.idle) / static_cast<float>(kUnity));
}

VoiceParams own_engine_heard(const Body& b, const EngineTune& tune, const Recipe& recipe,
                             const SoundParams& p, HearMode mode) noexcept {
    VoiceParams v = own_heard(b, p, mode);
    v.rpm = recipe_rpm_share(b.throttle, recipe);
    v.engine = tune;
    return v;
}

VoiceParams engine_heard(const Body& b, const SoundPoint& at, const ViewXf& xf, float view_w,
                         const EngineTune& tune, const Recipe& recipe, const SoundParams& p,
                         const Muffle& outside) noexcept {
    VoiceParams v = outside_heard(b, at, xf, view_w, p, outside);
    v.rpm = recipe_rpm_share(b.throttle, recipe);
    v.engine = tune;
    return v;
}

bool worth_sending(const VoiceParams& sent, const VoiceParams& now) noexcept {
    bool model = false;
    for (std::size_t e = 0; e < sent.model.size(); ++e) {
        const EngineInputs& a = sent.model[e];
        const EngineInputs& b = now.model[e];
        model = model || a.firing != b.firing || a.highcut != b.highcut ||
                moved(static_cast<float>(a.rpm), static_cast<float>(b.rpm), kPitchStep, 0.0f) ||
                std::abs(a.load - b.load) > kLoadStep ||
                std::abs(a.overrun - b.overrun) > kLoadStep ||
                (a.overrun == 0) != (b.overrun == 0) || std::abs(a.airspeed - b.airspeed) >= 2;
    }
    return model || sent.engine != now.engine || sent.merged != now.merged ||
           moved(sent.gain, now.gain, kGainStep, 0.001f) ||
           std::abs(sent.pan - now.pan) > kPanStep ||
           moved(sent.pitch, now.pitch, kPitchStep, 0.0f) ||
           moved(sent.rpm, now.rpm, kPitchStep, 0.0f) ||
           moved(sent.muffle_hz, now.muffle_hz, kPitchStep, 0.0f);
}

void take_loudest(std::vector<HeardRank>& ranked, int cap, std::vector<int>& out) {
    out.clear();
    const auto louder = [](const HeardRank& a, const HeardRank& b) {
        return a.rank != b.rank ? a.rank > b.rank : a.body < b.body;
    };
    const auto n = std::min(ranked.size(), static_cast<std::size_t>(std::max(0, cap)));
    std::partial_sort(ranked.begin(), ranked.begin() + static_cast<std::ptrdiff_t>(n), ranked.end(),
                      louder);
    for (std::size_t i = 0; i < n; ++i) {
        out.push_back(ranked[i].body);
    }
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
    take_loudest(scratch, cap, out);
}

EngineListen::EngineListen() {
    before_.reserve(kEngineSlots);
    heard_.reserve(kEngineSlots);
}

void EngineListen::forget(int slot) noexcept {
    if (slot >= 0 && slot < kEngineSlots) {
        voices_[static_cast<std::size_t>(slot)] = Voice{};
    }
}

void EngineListen::dropped(int slot) noexcept {
    if (slot < 0 || slot >= kEngineSlots) {
        return;
    }
    Voice& v = voices_[static_cast<std::size_t>(slot)];
    if (v.keep) {
        v = Voice{};
    } else {
        v.cut = v.on;
    }
}

bool EngineListen::waiting() const noexcept {
    return std::any_of(voices_.begin(), voices_.end(),
                       [](const Voice& v) { return v.on && v.cut; });
}

void EngineListen::stop_all(std::vector<EngineAction>& out) {
    for (std::size_t s = 0; s < voices_.size(); ++s) {
        Voice& v = voices_[s];
        if (v.on && !v.cut) {
            EngineAction a;
            a.kind = EngineAction::Kind::Stop;
            a.slot = static_cast<int>(s);
            a.body = v.body;
            out.push_back(a);
        }
        v = Voice{};
    }
}

void EngineListen::plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
                        const EngineRecipes& recipes, const SoundParams& p,
                        std::vector<EngineAction>& out, const RevsClocks& clocks,
                        const RevsParams& revs, int room) {
    const Ear ear = ear_of(bodies, listener, p);
    if (ear.from == HearFrom::Nowhere) {
        stop_all(out);
        return;
    }
    const auto count = static_cast<int>(bodies.size());
    // Your plane's revs run on its own ticks, every other's on the tick shown.
    const auto tick_of = [&](int body) { return body == listener.you ? clocks.own : clocks.shown; };
    if (came_back_ && clocks.own < back_at_) {
        came_back_ = false; // the clock started again (another battle)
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

    // Let go of those no longer heard, and those whose engine, recipe or spec has changed (they
    // start again below). On the model, a plane heard until its engine stopped is kept while its
    // revs spin down (heard after the rest, below).
    for (std::size_t s = 0; s < voices_.size(); ++s) {
        Voice& v = voices_[s];
        if (!v.on) {
            continue;
        }
        const bool there = v.body >= 0 && v.body < count;
        bool keep = std::find(heard_.begin(), heard_.end(), v.body) != heard_.end();
        bool same = false;
        if (there) {
            const Body& b = bodies[static_cast<std::size_t>(v.body)];
            const EngineSound now = body_engine(b, rules);
            if (v.model) {
                same =
                    now == v.engine && recipes.on_model(now) &&
                    recipes.model_generation[static_cast<std::size_t>(now.family)] == v.generation;
                v.revs.update(revs_in(b, now, recipes, revs), tick_of(v.body), revs);
            } else {
                const int key = recipes.key_of(now.family);
                same = now == v.engine && !recipes.on_model(now) && key == v.recipe && key >= 0 &&
                       recipes.generation[static_cast<std::size_t>(key)] == v.generation;
            }
            // Stopped (not out-ranked or out of range): heard spinning down.
            if (!keep && same && !v.cut && v.model && !engine_running(b) && turning(v.revs)) {
                heard_.push_back(v.body);
                keep = true;
            }
        }
        keep = keep && same;
        if (!keep) {
            if (!v.cut) {
                EngineAction a;
                a.kind = EngineAction::Kind::Stop;
                a.slot = static_cast<int>(s);
                a.body = v.body;
                out.push_back(a);
            }
            v = Voice{};
        }
    }

    // Start those newly heard, and set the rest where they've moved enough.
    int left = room; // less those started here
    for (const int body : heard_) {
        const Body& b = bodies[static_cast<std::size_t>(body)];
        auto slot = std::find_if(voices_.begin(), voices_.end(),
                                 [body](const Voice& v) { return v.on && v.body == body; });
        const bool fresh = slot == voices_.end();
        // Yours from the cockpit (loud and close in SIMULATION, through your cockpit's lighter
        // muffle; the bed, or spinning down once it has stopped); the others through it (open air
        // in ARCADE and from the camera).
        const bool own = body == ear.bed || (body == listener.you && ear.from == HearFrom::Cockpit);
        bool back = false;
        if (!fresh && slot->cut) {
            // Its voice was dropped: silent until there's room, the nearest first (they come
            // loudest first), one a tick. Your own (dropped while you watched from the camera)
            // never waits: it's kept.
            const bool again = slot->back && clocks.own >= slot->back_at &&
                               clocks.own - slot->back_at < kBackAgainTicks;
            if (!own && (left <= 0 || again || (came_back_ && back_at_ == clocks.own))) {
                continue;
            }
            back = true;
            slot->cut = false;
            if (!own) {
                came_back_ = true;
                back_at_ = clocks.own;
                slot->back = true;
                slot->back_at = clocks.own;
            }
        }
        const bool starts = fresh || back;
        EngineSound engine;
        int key = -1;
        bool model = false;
        if (fresh) {
            engine = body_engine(b, rules);
            model = recipes.on_model(engine);
            key = model ? -1 : recipes.key_of(engine.family);
            slot =
                std::find_if(voices_.begin(), voices_.end(), [](const Voice& v) { return !v.on; });
            if ((!model && key < 0) || slot == voices_.end()) {
                continue; // nothing to play it with
            }
        } else {
            engine = slot->engine;
            key = slot->recipe;
            model = slot->model;
        }
        VoiceParams heard;
        if (model) {
            // Its revs: a plane newly heard starts on where they're heading.
            const RevsInput in = revs_in(b, engine, recipes, revs);
            if (fresh) {
                slot->revs = EngineRevs{};
                slot->revs.update(in, tick_of(body), revs);
            }
            heard = own ? own_heard(b, p, listener.mode)
                        : outside_heard(b, ear.at, listener.xf, listener.view_w, p, ear.outside);
            heard.model = model_inputs(b, engine, slot->revs, in, rules, p);
        } else {
            const Recipe& recipe = *recipes.recipe[static_cast<std::size_t>(key)];
            // Its recipe's high-cut times the tuning's (sound.engine_highcut): a new value is a
            // new tune, so a voice playing is set to it (worth_sending) and its synth glides there.
            const EngineTune tune = engine_tune(engine, recipe, p.twin_detune, p.engine_highcut);
            heard = own ? own_engine_heard(b, tune, recipe, p, listener.mode)
                        : engine_heard(b, ear.at, listener.xf, listener.view_w, tune, recipe, p,
                                       ear.outside);
        }
        EngineAction a;
        a.slot = static_cast<int>(slot - voices_.begin());
        a.body = body;
        a.params = heard;
        if (starts) {
            --left;
            a.kind = EngineAction::Kind::Start;
            a.family = engine.family;
            a.recipe = key;
            a.seed = seed_of(body, b.type);
            a.keep = own;
            slot->on = true;
            slot->body = body;
            slot->engine = engine;
            slot->recipe = key;
            slot->model = model;
            slot->keep = own;
            if (model) {
                const auto f = static_cast<std::size_t>(engine.family);
                a.model = true;
                a.row = engine_row(engine);
                a.engines = std::clamp(engine.engines, 1, 2);
                // Each engine its own randomness (design/sound_engine_model.md, Determinism): its
                // family, which engine, and the plane's seed; never the clock.
                const auto voice = static_cast<int>(a.seed & 0x7fffffffu);
                a.seeds = {engine_seed(family_id(engine.family), 0, voice),
                           engine_seed(family_id(engine.family), 1, voice)};
                slot->generation = recipes.model_generation[f];
            } else {
                slot->generation = recipes.generation[static_cast<std::size_t>(key)];
            }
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
