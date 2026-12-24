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
                  const RevsParams& rp, float race) noexcept {
    RevsInput in = revs_input(b);
    const auto f = static_cast<std::size_t>(e.family);
    const int idle = f < recipes.idle_rpm.size() ? recipes.idle_rpm[f] : 0;
    in.idle_share = idle_share_of(idle, e.rpm, rp.idle_share);
    if (b.damage.going_down) { // its power is cut, but a good engine races (#410)
        in.running = {engine_good(b, 0), engine_good(b, 1)};
        in.race = race;
    }
    return in;
}

// The same for a plane on its recipe: its revs only as the game plays them racing (#410), and for
// its knock.
RevsInput recipe_revs(const Body& b, const Recipe& recipe, float race) noexcept {
    RevsInput in = revs_input(b);
    in.idle_share = recipe.idle > 0 ? static_cast<float>(recipe.idle) / static_cast<float>(kUnity)
                                    : throttle_pitch(0.0f);
    if (b.damage.going_down) {
        in.running = {engine_good(b, 0), engine_good(b, 1)};
        in.race = race;
    }
    return in;
}

// Revs this far over its rating (a share) are a race's, not rounding.
constexpr float kOverRating = 1e-3f;

// How much an engine backfires as it coughs or starves (EngineFaults::bang).
std::int32_t backfires(const SoundParams& p) noexcept {
    return static_cast<std::int32_t>(std::lround(std::clamp(p.backfire, 0.0f, 3.0f) * kUnity));
}

// What's wrong with a plane's engines, and how they die, onto how it's heard (#410): each engine's
// faults, a dying one's end from the revs and throttle it had, a dead one's silence, and a racing
// one at full load. On a recipe only once there's any of it, so a whole engine's stays as it was.
// Returns what a racing one is held to (1: not at all).
float hurt_inputs(EngineListen::Voice& v, const Body& b, const EngineSound& engine,
                  const Rules& rules, const SoundParams& p, bool yours, bool close, float race,
                  VoiceParams& heard) noexcept {
    if (b.outcome != Outcome::Flying) {
        return 1.0f; // down or landed: spinning down as ever
    }
    const DamageParams& d = plane_of(rules, b).damage;
    const int engines = std::clamp(engine.engines, 1, 2);
    const bool jet = engine.family == EngineFamily::Jet;
    std::array<EngineFaults, 2> faults{};
    bool any = v.racing;
    for (int k = 0; k < engines; ++k) {
        const auto e = static_cast<std::size_t>(k);
        const EngineListen::Voice::Life& l = v.life[e];
        if (l.good) {
            const float left = yours && b.engine_on && !b.endless ? fuel_left_s(b, rules) : -1.0f;
            faults[e] = engine_faults(b, k, d, p, left);
            if (jet) {
                faults[e].knock = 0;  // (no crank to knock)
                faults[e].starve = 0; // (nor cylinders to cough: with no fuel it spools down)
                faults[e].bang = 0;
            }
        } else if (l.end != EngineEnd::None) {
            faults[e].end = l.end;
            faults[e].end_ms = l.ms;
            if (l.end == EngineEnd::Starved) {
                faults[e].bang = backfires(p);
            }
            if (l.end == EngineEnd::BurntOut) {
                faults[e].knock = static_cast<std::int32_t>(
                    std::lround(std::clamp(p.engine_knock, 0.0f, 2.0f) * kUnity));
            }
        }
        // (one still over its rating is settling from a race: patched up in the air)
        any = any || !l.good || faults[e].any() || v.revs.revs(k) > 1.0f + kOverRating;
    }
    if (!any) {
        return 1.0f; // whole, or whole again
    }
    float level = 1.0f;
    float most = 0.0f;
    for (int k = 0; k < engines; ++k) {
        const auto e = static_cast<std::size_t>(k);
        const EngineListen::Voice::Life& l = v.life[e];
        EngineInputs& in = heard.model[e];
        const bool dying = !l.good && l.end != EngineEnd::None;
        const auto gone = static_cast<float>(v.seen - l.at) / static_cast<float>(kGoneTicks);
        const float share = dying      ? l.revs
                            : l.good   ? v.revs.revs(k)
                            : l.fading ? l.revs * std::max(0.0f, 1.0f - gone)
                                       : 0.0f;
        most = std::max(most, share);
        in.faults = faults[e];
        in.firing = l.good;
        if (!v.model || !l.good) {
            const float detune = k == 1 ? 1.0f + p.twin_detune : 1.0f;
            in.rpm = static_cast<std::int32_t>(std::lround(
                std::clamp(share * static_cast<float>(engine.rpm) * detune, 0.0f, 30'000.0f) *
                kUnity));
        }
        if (dying) {
            in.load = static_cast<std::int32_t>(std::lround(l.throttle * kUnity));
        }
        if (v.racing) {
            in.load = l.good ? kUnity : in.load;
            in.overrun = 0;
        }
    }
    // How far past its rating it turns: racing, or by the revs it really has as it dies or settles
    // after a race, so what's held of it never jumps back.
    const float past = std::max(v.racing ? race - 1.0f : 0.0f, most - 1.0f);
    if (v.racing || past > kOverRating) {
        // The faster its prop and its firings go the louder the model makes it, up to 8 dB: held to
        // half that. A twin the camera rides with, both engines racing right there, would be louder
        // than its own crash, so more is taken off it (the sheet's guard), and for the rest of that
        // fall if it loses one, or the other would jump. A single's howl is as the owner approved
        // it.
        v.twin_fall = v.twin_fall || (v.racing && engines > 1 && v.life[0].good && v.life[1].good);
        const float held = close && v.model && v.twin_fall ? 7.8f : 2.4f;
        level = 1.0f / (1.0f + held * past);
        if (v.model) {
            // Inside the model, whose racing goes over full scale: turned down after it, by the
            // voice's gain, it would crackle (EngineInputs::level). With up to 3 dB of room more,
            // that its trim gives back.
            const float room = 1.0f + 1.6f * past;
            for (EngineInputs& in : heard.model) {
                in.level = static_cast<std::int32_t>(std::lround(level / room * kUnity));
            }
            heard.trim *= room;
        } else {
            heard.gain *= level;
        }
    }
    // A recipe's own speed: racing or settling from it, or as it was when the last of its engines
    // stopped.
    if (!v.model && (v.racing || past > kOverRating || (!v.life[0].good && !v.life[1].good))) {
        heard.rpm = std::max(most, 0.01f);
    }
    return level;
}

// What a recipe engine's pops are worked out from (its `afterfire` line; core/engine_pops.hpp): its
// revs, throttle and overrun as the model's engines are fed theirs (model_inputs), so they come
// just when a Merlin's would. None from an engine stopped, dead or dying, nor from one racing as
// its plane falls.
PopsHeard pops_heard(const EngineListen::Voice& v, const Body& b, const EngineSound& e,
                     const Rules& rules) noexcept {
    PopsHeard out;
    const RevsInput in = revs_input(b);
    for (int k = 0; k < std::clamp(e.engines, 1, 2); ++k) {
        const auto i = static_cast<std::size_t>(k);
        out.firing |= in.running[i] && v.life[i].good && !v.racing ? 1u << i : 0u;
    }
    if (out.firing == 0) {
        return out;
    }
    const float rpm = std::max(v.revs.revs(0), v.revs.revs(1)) * static_cast<float>(e.rpm);
    out.rpm = static_cast<std::int32_t>(std::lround(std::clamp(rpm, 0.0f, 30'000.0f) * kUnity));
    out.load = static_cast<std::int32_t>(std::lround(engine_load(in.throttle, true) * kUnity));
    out.overrun = static_cast<std::int32_t>(std::lround(body_overrun(b, rules) * kUnity));
    return out;
}

// Whose an engine is and where it's heard from: yours from your cockpit; yours from the camera, as
// you fall or crash; one the camera rides with otherwise, another's or yours landed; or another's
// outside.
enum class Place : std::uint8_t { Own, Fallen, Watched, Outside };

// How loud a shot-down plane's howl may be as it passes, dB over your own engine at full throttle.
constexpr float kHowlOverDb = 3.0f;

// An engine's balance onto how it's heard (#455): `held` what its race is held to (hurt_inputs),
// `crowd` what the others' ceiling leaves of it.
void balance_engine(EngineListen::Voice& v, const EngineSound& e, const Body& b, Place place,
                    float top_m_s, float held, float crowd, bool fresh, std::uint32_t now,
                    HearMode mode, bool from_cockpit, const SoundParams& p,
                    VoiceParams& heard) noexcept {
    // The throttle it's heard at: racing, all of it; dying, what it had.
    float throttle = b.throttle;
    if (v.racing) {
        throttle = 1.0f;
    } else if (!v.life[0].good && !v.life[1].good) {
        throttle = std::max(v.life[0].throttle, v.life[1].throttle);
    }
    EngineBalance bal;
    if (v.model) {
        const auto turns = static_cast<float>(std::max(heard.model[0].rpm, heard.model[1].rpm)) /
                           static_cast<float>(kUnity);
        const float share = turns / static_cast<float>(std::max(1, e.rpm));
        const auto airspeed = static_cast<float>(heard.model[0].airspeed);
        const float mach = tip_mach(e, share, airspeed);
        bal = model_balance(e, throttle, share, airspeed, top_m_s);
        // Near its dive limit a whole engine's model needs room too (#454), its trim giving it
        // back. (A racing one has its own.)
        if (const float room = held < 1.0f ? 1.0f : dive_room(mach); room > 1.0f) {
            for (EngineInputs& in : heard.model) {
                in.level = static_cast<std::int32_t>(std::lround(kUnity / room));
            }
            heard.trim *= room;
        }
    } else {
        bal = recipe_balance(e, throttle);
        heard.engine.level = recipe_level(e.family, throttle);
    }
    if (place == Place::Own) {
        heard.trim *= bal.trim;
        return;
    }
    if (place == Place::Fallen) {
        return; // as the owner approved your fall
    }
    // Gliding to where it's wanted; at once as it's first heard (or the view cuts), and as it dies.
    const bool watched = place == Place::Watched;
    const bool dies = !v.life[0].good && !v.life[1].good &&
                      (v.life[0].end != EngineEnd::None || v.life[1].end != EngineEnd::None);
    const bool at_once = fresh || v.watched != watched || (dies && !v.dies);
    v.watched = watched;
    v.dies = dies;
    const auto glided = [&](float to) {
        v.turned_db = at_once ? to : glide_db(v.turned_db, to, now - v.turned_at);
        v.turned_at = now;
        return gain_of_db(v.turned_db);
    };
    if (watched) {
        const float mine = 20.0f * std::log10(std::max(own_engine_gain(mode, p), 1e-6f));
        heard.trim *= bal.trim * glided(b.damage.going_down ? 0.0f : mine);
        return;
    }
    // Another plane's: a share of your own engine's loudness, and no louder than that at full
    // throttle however fast it dives; howling down, up to kHowlOverDb over it.
    const float past = std::max(v.revs.revs(0), v.revs.revs(1)) - 1.0f;
    const float most = v.racing ? kHowlOverDb * std::clamp(past / 0.05f, 0.0f, 1.0f) : 0.0f;
    const float loud = bal.over_db + 20.0f * std::log10(std::max(held, 0.01f));
    // Dying, it's let out from under that: its propeller falls silent with it, and what's left is
    // its bang and its grinding, as loud as in level flight.
    const float over = dies ? 0.0f : std::min(0.0f, most - loud);
    const float to = over + 20.0f * std::log10(std::max(crowd, 0.001f));
    heard.trim *= bal.trim * outside_engine_gain(mode, from_cockpit, p) *
                  std::max(0.0f, p.other_engines) * glided(to);
}

// Whether either engine still turns.
bool turning(const EngineRevs& revs) noexcept {
    return revs.revs(0) >= kSpunDown || revs.revs(1) >= kSpunDown;
}

} // namespace

// ---- Hurt, dying and racing (#410) ----

bool engine_good(const Body& b, int e) noexcept {
    const Damage& m = b.damage;
    if (b.outcome != Outcome::Flying || e < 0 || e >= std::max(1, m.engines) || e > 1) {
        return false;
    }
    return (e == 0 ? m.engine : m.engine2) > 0.0f &&
           (b.engine_on || (m.going_down && b.fuel > 0.0f));
}

bool engines_sound(const Body& b) noexcept {
    return engine_running(b) || (b.damage.going_down && (engine_good(b, 0) || engine_good(b, 1)));
}

float race_of(const Body& b, const FlightParams& f, const SoundParams& p) noexcept {
    if (!b.damage.going_down) {
        return 0.0f;
    }
    // (from well under its top speed: a plane shot down in a turn is slow, and howls as it falls)
    const float from = 0.6f * f.max_level_u_s;
    const float dive =
        std::clamp((b.speed_u_s - from) / std::max(1.0f, f.dive_limit_u_s - from), 0.0f, 1.0f);
    return 1.0f + std::max(0.0f, p.howl_over) * dive;
}

float fuel_left_s(const Body& b, const Rules& rules) noexcept {
    const PlaneRules& plane = plane_of(rules, b);
    const FlightParams& f = plane.flight;
    const float burn = (f.idle_burn + (1.0f - f.idle_burn) * std::clamp(b.throttle, 0.0f, 1.0f)) /
                       std::max(1.0f, f.tank_s);
    const float gone = burn + handling_of(b, plane.damage).leak_per_s;
    return gone > 0.0f ? std::max(0.0f, b.fuel) / gone : 1e9f;
}

EngineFaults engine_faults(const Body& b, int e, const DamageParams& d, const SoundParams& p,
                           float left_s) noexcept {
    const auto q16 = [](float v, float most) {
        return static_cast<std::int32_t>(std::lround(std::clamp(v, 0.0f, most) * kUnity));
    };
    EngineFaults f;
    const float health = part_health(b, e == 0 ? Part::Engine : Part::Engine2, d);
    const float smoke = d.fire.smoke_share;
    if (smoke > 0.0f && health <= smoke) {
        const float worse = std::clamp((smoke - health) / smoke, 0.0f, 1.0f);
        f.miss = q16(p.engine_miss * (0.03f + 0.97f * worse * std::sqrt(worse)), 0.9f);
        f.cough = q16((worse - 0.6f) / 0.4f, 1.0f);
        const float bad = d.fire.ignite_share;
        if (bad > 0.0f && health <= bad) {
            f.knock = q16(p.engine_knock * (0.35f + 0.65f * (bad - health) / bad), 2.0f);
        }
    }
    if (left_s >= 0.0f && left_s < p.sputter_s) {
        f.starve = q16(1.0f - left_s / std::max(0.1f, p.sputter_s), 1.0f);
    }
    if (f.cough > 0 || f.starve > 0) {
        f.bang = backfires(p);
    }
    return f;
}

EngineEnd end_of(const Body& b, int e, bool jet, float health) noexcept {
    const Damage& m = b.damage;
    if ((e == 0 ? m.engine : m.engine2) > 0.0f) {
        return jet ? EngineEnd::JetStarved : EngineEnd::Starved;
    }
    if (jet) {
        return EngineEnd::JetShotOut;
    }
    // A fire takes the last of an engine a sliver at a time; anything more at once was a hit.
    const bool burning = m.burning[e == 0 ? 0 : 1];
    return m.burned || (burning && health < 1.0f) ? EngineEnd::BurntOut : EngineEnd::ShotOut;
}

std::int32_t end_ms(EngineEnd end, bool starved, const SoundParams& p) noexcept {
    const auto ms = [](float s) {
        return static_cast<std::int32_t>(std::lround(std::clamp(s, 0.05f, 20.0f) * 1000.0f));
    };
    switch (end) {
    case EngineEnd::ShotOut:
        return ms(p.shot_out_s);
    case EngineEnd::BurntOut:
        return ms(p.burnt_out_s);
    case EngineEnd::Starved:
        return starved ? 900 : ms(p.sputter_s);
    case EngineEnd::JetShotOut:
        return 2'200;
    case EngineEnd::JetStarved:
        return 4'000;
    case EngineEnd::None:
        break;
    }
    return 0;
}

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

namespace {

// Whether an engine's faults have moved enough to say so again.
bool moved_fault(const EngineFaults& a, const EngineFaults& b) noexcept {
    const auto by = [](std::int32_t x, std::int32_t y) {
        return std::abs(x - y) > kLoadStep || (x == 0) != (y == 0);
    };
    return a.end != b.end || by(a.miss, b.miss) || by(a.cough, b.cough) || by(a.knock, b.knock) ||
           by(a.starve, b.starve) || by(a.bang, b.bang);
}

} // namespace

bool worth_sending(const VoiceParams& sent, const VoiceParams& now) noexcept {
    // How loud it is altogether: its gain and trim, and what it's held to inside the model.
    const auto loud = [](const VoiceParams& v) {
        return v.gain * v.trim *
               (static_cast<float>(v.model[0].level) / static_cast<float>(kUnity));
    };
    bool model = false;
    for (std::size_t e = 0; e < sent.model.size(); ++e) {
        const EngineInputs& a = sent.model[e];
        const EngineInputs& b = now.model[e];
        model = model || a.firing != b.firing || a.highcut != b.highcut ||
                moved(static_cast<float>(a.rpm), static_cast<float>(b.rpm), kPitchStep, 0.0f) ||
                std::abs(a.load - b.load) > kLoadStep || std::abs(a.level - b.level) > kLoadStep ||
                std::abs(a.overrun - b.overrun) > kLoadStep || moved_fault(a.faults, b.faults) ||
                (a.overrun == 0) != (b.overrun == 0) || std::abs(a.airspeed - b.airspeed) >= 2;
    }
    return model || sent.engine != now.engine || moved(loud(sent), loud(now), kGainStep, 0.001f) ||
           std::abs(sent.pan - now.pan) > kPanStep ||
           moved(sent.pitch, now.pitch, kPitchStep, 0.0f) ||
           moved(sent.rpm, now.rpm, kPitchStep, 0.0f) ||
           moved(sent.muffle_hz, now.muffle_hz, kPitchStep, 0.0f);
}

bool pops_worth_sending(const PopsHeard& sent, const PopsHeard& now) noexcept {
    return sent.firing != now.firing || (sent.overrun == 0) != (now.overrun == 0) ||
           std::abs(sent.load - now.load) > kLoadStep ||
           std::abs(sent.overrun - now.overrun) > kLoadStep ||
           moved(static_cast<float>(sent.rpm), static_cast<float>(now.rpm), kPitchStep, 0.0f);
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
        if (body == bed || !engines_sound(b)) {
            continue;
        }
        const float gain = distance_gain(heard_distance(b.x - at.x, b.y - at.y, b.z - at.z, p), p);
        const bool kept = std::find(before.begin(), before.end(), body) != before.end();
        if (gain <= 0.0f || (!kept && gain < kStartGain)) {
            continue;
        }
        // (One heard going down keeps its place till it's down, so its howl isn't cut off halfway.)
        const float held = kept && b.damage.going_down ? 1000.0f : 0.0f;
        scratch.push_back({body, held + (kept ? gain * kKeepHeard : gain)});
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

int EngineListen::others() const noexcept {
    return static_cast<int>(std::count_if(voices_.begin(), voices_.end(),
                                          [](const Voice& v) { return v.on && !v.keep; }));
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

void EngineListen::watch(Voice& v, const Body& b, bool yours, std::uint32_t tick,
                         const SoundParams& p) noexcept {
    // News held up so long that what happened meanwhile is over, or another battle's clock (one
    // that has started again is far off too: it wraps).
    const bool late = tick - v.seen > kEndLateTicks;
    const bool jet = v.engine.family == EngineFamily::Jet;
    for (std::size_t e = 0; e < v.life.size(); ++e) {
        Voice::Life& l = v.life[e];
        const int k = static_cast<int>(e);
        if (engine_good(b, k)) {
            if (l.end != EngineEnd::None && !late) {
                l.back_at = l.back ? l.back_at : tick;
                l.back = true;
                if (tick - l.back_at < kBackToLifeTicks) {
                    continue;
                }
            }
            l = Voice::Life{};
            v.struck = false;
            l.good = true;
            l.health = e == 0 ? b.damage.engine : b.damage.engine2;
            continue;
        }
        l.back = false;
        if (l.good) {
            // It has just stopped: in the air, by its cause; down or landed, not at all.
            const float health = l.health;
            l = Voice::Life{};
            if (b.outcome == Outcome::Flying && !late) {
                l.end = end_of(b, k, jet, health);
                l.starved = yours && b.damage.fuselage > 0.0f;
                l.ms = end_ms(l.end, l.starved, p);
                l.at = tick;
                // (a recipe follows the throttle at once: what it was playing)
                l.revs = v.model ? v.revs.revs(k) : v.sent.rpm;
                l.throttle = b.throttle;
            } else if (b.outcome == Outcome::Flying && v.model) {
                l.fading = true;
                l.at = tick;
                l.revs = v.revs.revs(k);
            }
        } else if (l.end != EngineEnd::None && b.outcome != Outcome::Flying) {
            l.end = EngineEnd::None;
            v.struck = true;
        } else if (l.end != EngineEnd::None &&
                   (late || v.cut ||
                    (tick - l.at) * 1000 / static_cast<std::uint32_t>(kTicksPerSecond) >
                        static_cast<std::uint32_t>(l.ms + kEndTailMs))) {
            l.end = EngineEnd::None;
        }
    }
    v.seen = tick;
}

void EngineListen::crowd(std::span<const Body> bodies, const Ear& ear, const Listener& listener,
                         const SoundParams& p) {
    crowd_.clear();
    for (const int body : heard_) {
        const Body& b = bodies[static_cast<std::size_t>(body)];
        const auto v = std::find_if(voices_.begin(), voices_.end(),
                                    [body](const Voice& x) { return x.on && x.body == body; });
        CrowdOne one;
        // Yours and the plane the camera rides with aren't in it.
        const bool apart = body == ear.bed || body == listener.eye ||
                           (body == listener.you && ear.from == HearFrom::Cockpit);
        if (!apart) {
            const bool dying = v != voices_.end() && (v->life[0].end != EngineEnd::None ||
                                                      v->life[1].end != EngineEnd::None);
            const float gain = sound_gain(ear.at, body_point(b, p), p);
            // (dying, as loud as it was: its throttle then)
            const float throttle = b.damage.going_down ? 1.0f
                                   : engine_running(b) ? b.throttle
                                   : dying ? std::max(v->life[0].throttle, v->life[1].throttle)
                                           : 0.0f;
            one.power = gain * gain * std::pow(10.0f, 0.1f * throttle_fall_db(throttle));
            one.stands_out = b.damage.going_down || dying;
            one.silent = v != voices_.end() && v->cut; // (dropped: it comes back where it should)
        }
        crowd_.push_back(one);
    }
    crowd_ceiling(crowd_, p.engine_crowd_db);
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
            const float race = race_of(b, plane_of(rules, b).flight, p);
            watch(v, b, v.body == listener.you, tick_of(v.body), p);
            if (v.model) {
                same =
                    now == v.engine && recipes.on_model(now) &&
                    recipes.model_generation[static_cast<std::size_t>(now.family)] == v.generation;
                v.revs.update(revs_in(b, now, recipes, revs, race), tick_of(v.body), revs);
            } else {
                const int key = recipes.key_of(now.family);
                if (key >= 0) {
                    v.revs.update(
                        recipe_revs(b, *recipes.recipe[static_cast<std::size_t>(key)], race),
                        tick_of(v.body), revs);
                }
                same = now == v.engine && !recipes.on_model(now) && key == v.recipe && key >= 0 &&
                       recipes.generation[static_cast<std::size_t>(key)] == v.generation;
            }
            // Stopped (not out-ranked or out of range): in the air heard dying; down or landed,
            // spinning down on the model, unless it raced or was dying all the way there.
            const bool dying = v.life[0].end != EngineEnd::None || v.life[1].end != EngineEnd::None;
            const bool spinning = b.outcome != Outcome::Flying && v.model && !v.racing &&
                                  !v.struck && !engine_running(b) && turning(v.revs);
            if (!keep && same && !v.cut && !engines_sound(b) && (dying || spinning)) {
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
    crowd(bodies, ear, listener, p);
    // As the view cuts each goes to its level at once: one held down far off may be the nearest
    // now.
    const bool cuts = eye_ != listener.eye || from_ != ear.from;
    eye_ = listener.eye;
    from_ = ear.from;
    int left = room; // less those started here
    for (std::size_t at = 0; at < heard_.size(); ++at) {
        const int body = heard_[at];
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
        float held = 1.0f;
        const float race = race_of(b, plane_of(rules, b).flight, p);
        if (fresh) {
            // Newly heard, its engines are as they are: one dead already is silent.
            slot->engine = engine;
            slot->model = model;
            for (std::size_t e = 0; e < slot->life.size(); ++e) {
                slot->life[e] = Voice::Life{};
                slot->life[e].good = engine_good(b, static_cast<int>(e));
                slot->life[e].health = e == 0 ? b.damage.engine : b.damage.engine2;
            }
            slot->seen = tick_of(body);
        }
        slot->racing = b.damage.going_down && engines_sound(b);
        slot->twin_fall = slot->twin_fall &&
                          (b.damage.going_down ||
                           std::max(slot->revs.revs(0), slot->revs.revs(1)) > 1.0f + kOverRating);
        if (model) {
            // Its revs: a plane newly heard starts on where they're heading.
            const RevsInput in = revs_in(b, engine, recipes, revs, race);
            if (fresh) {
                slot->revs = EngineRevs{};
                slot->revs.update(in, tick_of(body), revs);
            }
            heard = own ? own_heard(b, p, listener.mode)
                        : outside_heard(b, ear.at, listener.xf, listener.view_w, p, ear.outside);
            heard.model = model_inputs(b, engine, slot->revs, in, rules, p);
            held = hurt_inputs(*slot, b, engine, rules, p, body == listener.you,
                               body == listener.eye, race, heard);
        } else {
            const Recipe& recipe = *recipes.recipe[static_cast<std::size_t>(key)];
            // Its recipe's high-cut times the tuning's (sound.engine_highcut): a new value is a
            // new tune, so a voice playing is set to it (worth_sending) and its synth glides there.
            const EngineTune tune = engine_tune(engine, recipe, p.twin_detune, p.engine_highcut);
            heard = own ? own_engine_heard(b, tune, recipe, p, listener.mode)
                        : engine_heard(b, ear.at, listener.xf, listener.view_w, tune, recipe, p,
                                       ear.outside);
            if (fresh) {
                slot->revs = EngineRevs{};
                slot->revs.update(recipe_revs(b, recipe, race), tick_of(body), revs);
            }
            held = hurt_inputs(*slot, b, engine, rules, p, body == listener.you,
                               body == listener.eye, race, heard);
            if (recipe.afterfire.size > 0) {
                heard.pops = pops_heard(*slot, b, engine, rules);
            }
        }
        const Place place = own                    ? Place::Own
                            : body != listener.eye ? Place::Outside
                            : body == listener.you && b.outcome != Outcome::ReturnedHome &&
                                    b.outcome != Outcome::LeftArea
                                ? Place::Fallen
                                : Place::Watched;
        balance_engine(
            *slot, engine, b, place,
            static_cast<float>(airspeed_m_s(plane_of(rules, b).flight.max_level_u_s, rules.scale)),
            held, crowd_[at].gain, starts || cuts, clocks.own, listener.mode,
            ear.from == HearFrom::Cockpit, p, heard);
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
        } else if (pops_worth_sending(slot->sent.pops, heard.pops)) {
            a.kind = EngineAction::Kind::Set;
            a.params = slot->sent;
            a.params.pops = heard.pops;
        } else {
            continue;
        }
        slot->sent = a.params;
        out.push_back(a);
    }
}

} // namespace wof
