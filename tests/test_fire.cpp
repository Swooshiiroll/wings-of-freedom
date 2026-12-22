#include "core/fire.hpp"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include <doctest/doctest.h>

#include "core/ai.hpp"
#include "core/dashboard.hpp"
#include "core/fitting.hpp"
#include "core/menu.hpp"
#include "core/progress.hpp"
#include "core/settings.hpp"
#include "core/upgrades.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

using namespace wof;

namespace {
constexpr float kDive = 300.0f; // a dive limit for the bare checks: blown out from 225

Body plane_with(const DamageParams& d) {
    Body b;
    b.fuel = 1.0f;
    b.speed_u_s = 120.0f;
    repair(b, d);
    return b;
}

FireChange tick(Body& b, const DamageParams& d, Rng& rng, bool pull = false) {
    return update_fire(b, d, pull, kDive, rng, kTickSeconds);
}

// Runs the fire for `seconds`, returning the last change that wasn't None.
FireChange burn_for(Body& b, const DamageParams& d, Rng& rng, float seconds) {
    FireChange last = FireChange::None;
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        const FireChange c = tick(b, d, rng);
        last = c != FireChange::None ? c : last;
    }
    return last;
}

// The plane's damage numbers with a sure catch, for the checks that aren't about the chance.
DamageParams sure() {
    DamageParams d;
    d.fire.first_chance = 1.0f;
    return d;
}

Rules sure_rules() {
    Rules r;
    r.damage.fire.first_chance = 1.0f;
    r.rederive();
    return r;
}

// A hit that takes the engine past the point it catches.
void set_alight(Body& b, const DamageParams& d, Rng& rng) {
    apply_hit(b, Part::Engine, d.engine_hp * 0.7f, d);
    REQUIRE(tick(b, d, rng) == FireChange::Caught);
    REQUIRE(on_fire(b));
}
} // namespace

TEST_CASE("A fire your own bomb started doesn't count against the landing bonus") {
    Rules r;
    DamageParams d = r.planes[static_cast<std::size_t>(PlaneId::P26A)].damage;
    d.fire.first_chance = 1.0f; // it catches
    for (const bool own : {true, false}) {
        CAPTURE(own);
        Body b = new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f);
        const float hit = d.engine_hp * (1.0f - d.fire.ignite_share * 0.5f);
        if (own) {
            apply_own_hit(b, Part::Engine, hit, d);
        } else {
            apply_hit(b, Part::Engine, hit, d);
        }
        const float struck = damage_share(b, d);
        Rng rng(1);
        for (int i = 0; i < 10 * kTicksPerSecond; ++i) {
            static_cast<void>(update_fire(b, d, false, 1000.0f, rng, kTickSeconds));
        }
        CHECK(damage_share(b, d) > struck); // it burned
        CHECK(bonus_share(b, d) == doctest::Approx(own ? 0.0f : damage_share(b, d)));
    }
}

TEST_CASE("The engine catches once a hit takes two thirds of it, not before") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    apply_hit(b, Part::Engine, d.engine_hp * 0.6f, d);
    CHECK(tick(b, d, rng) == FireChange::None);
    CHECK_FALSE(on_fire(b));
    apply_hit(b, Part::Engine, d.engine_hp * 0.1f, d);
    CHECK(tick(b, d, rng) == FireChange::Caught);
    CHECK(on_fire(b));
}

TEST_CASE("A fire burns the engine out in about 20 s and spreads from 10 s") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    set_alight(b, d, rng);
    burn_for(b, d, rng, 9.0f);
    CHECK(b.damage.fuselage == d.fuselage_hp); // not spread yet
    CHECK(b.damage.pilot == 0.0f);
    CHECK(b.engine_on);
    burn_for(b, d, rng, 13.0f);
    CHECK(b.damage.engine == 0.0f);
    CHECK_FALSE(b.engine_on);
    CHECK(b.damage.fuselage < d.fuselage_hp);
    CHECK(b.damage.pilot > 0.0f);
    CHECK(b.damage.left_wing < d.wing_hp); // and the wings
    CHECK(b.damage.right_wing == b.damage.left_wing);
    CHECK(on_fire(b)); // dead engine or not, it burns until put out
}

TEST_CASE("Ignored long enough, a fire brings the plane down") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    set_alight(b, d, rng);
    burn_for(b, d, rng, 120.0f);
    CHECK(b.damage.going_down);
}

TEST_CASE("The standard extinguisher puts it out once, leaving limp mode") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    CHECK(b.damage.bottles == 1);
    CHECK(tick(b, d, rng, true) == FireChange::None);
    CHECK(b.damage.bottles == 1); // not wasted without a fire
    set_alight(b, d, rng);
    CHECK(tick(b, d, rng, true) == FireChange::Limp);
    CHECK_FALSE(on_fire(b));
    CHECK(b.damage.limp);
    CHECK(b.damage.bottles == 0);
}

TEST_CASE("Fire suppression spares the engine; the second bottle gives another use") {
    DamageParams d = sure();
    d.clean_extinguish = true;
    d.bottles = 2;
    d.fire.relight_chance = 1.0f;
    Rng rng(1);
    Body b = plane_with(d);
    set_alight(b, d, rng);
    CHECK(tick(b, d, rng, true) == FireChange::Extinguished);
    CHECK_FALSE(b.damage.limp);
    apply_hit(b, Part::Engine, 1.0f, d);
    CHECK(tick(b, d, rng) == FireChange::Caught);
    CHECK(tick(b, d, rng, true) == FireChange::Extinguished);
    CHECK(b.damage.bottles == 0);
    apply_hit(b, Part::Engine, 1.0f, d);
    tick(b, d, rng);
    CHECK(tick(b, d, rng, true) == FireChange::None); // empty: still burning
    CHECK(on_fire(b));
}

TEST_CASE("Once out, a further hit relights it only by chance") {
    DamageParams d = sure();
    d.fire.relight_chance = 0.3f;
    Rng rng(7);
    int relit = 0;
    constexpr int kTries = 1000;
    for (int i = 0; i < kTries; ++i) {
        Body b = plane_with(d);
        set_alight(b, d, rng);
        tick(b, d, rng, true);
        apply_hit(b, Part::Engine, 0.5f, d);
        tick(b, d, rng);
        relit += on_fire(b) ? 1 : 0;
        // Without another hit it never comes back.
    }
    CHECK(relit > 240);
    CHECK(relit < 360);
    Body b = plane_with(d);
    set_alight(b, d, rng);
    tick(b, d, rng, true);
    burn_for(b, d, rng, 30.0f);
    CHECK_FALSE(on_fire(b));
}

TEST_CASE("A fast dive held 3 s blows it out; a slow or short one doesn't") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    set_alight(b, d, rng);
    b.pitch_deg = -30.0f;
    b.speed_u_s = kDive * 0.7f; // too slow
    burn_for(b, d, rng, 4.0f);
    CHECK(on_fire(b));
    b.speed_u_s = kDive * 0.8f;
    burn_for(b, d, rng, 2.5f);
    CHECK(on_fire(b));
    b.pitch_deg = 0.0f; // eased off: starts again
    tick(b, d, rng);
    b.pitch_deg = -30.0f;
    burn_for(b, d, rng, 2.5f);
    CHECK(on_fire(b));
    CHECK(burn_for(b, d, rng, 0.7f) == FireChange::BlownOut);
    CHECK_FALSE(on_fire(b));
    CHECK(b.damage.bottles == 1);
}

TEST_CASE("In a world: the key puts it out, limp mode takes the power away") {
    const Rules r = sure_rules();
    World w;
    Body me = new_plane(r, PlaneId::P26A, 1440.0f, 2400.0f, 0.0f);
    me.z = 600.0f;
    me.speed_u_s = 150.0f;
    me.throttle = 1.0f;
    w.bodies.push_back(me);
    const DamageParams& d = plane_of(r, me).damage;
    apply_hit(w.bodies[0], Part::Engine, d.engine_hp * 0.7f, d);
    step(w, std::vector<InputCommand>{InputCommand{}}, r);
    CHECK(on_fire(w.bodies[0]));
    InputCommand pull;
    pull.extinguish = true;
    step(w, std::vector<InputCommand>{pull}, r);
    CHECK_FALSE(on_fire(w.bodies[0]));
    CHECK(w.bodies[0].damage.limp);
    CHECK(w.events.size() == 1);
    CHECK(w.events[0].kind == EventKind::Fire);
    for (int i = 0; i < 10 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
    }
    CHECK(w.bodies[0].speed_u_s < 130.0f); // limp power can't hold 150
}

TEST_CASE("A burning enemy fighter dives, and its dive can blow the fire out") {
    const Rules r = sure_rules();
    World w;
    Body me = new_plane(r, PlaneId::P26A, 1440.0f, 1200.0f, 0.0f);
    me.z = 500.0f;
    me.speed_u_s = 150.0f;
    w.bodies.push_back(me);
    Body e = new_plane(r, PlaneId::He51B, 6000.0f, 6000.0f, 0.0f);
    e.z = 500.0f;
    e.speed_u_s = 130.0f;
    e.throttle = 1.0f;
    w.pilots.push_back(new_pilot(1, Style::Turn, Skill{0.0f, 0.1f}, w.rng));
    w.bodies.push_back(e);
    const DamageParams& d = plane_of(r, e).damage;
    apply_hit(w.bodies[1], Part::Engine, d.engine_hp * 0.7f, d);
    float lowest_pitch = 0.0f;
    float out_after = -1.0f;
    for (int i = 0; i < 20 * kTicksPerSecond && out_after < 0.0f; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
        lowest_pitch = std::min(lowest_pitch, w.bodies[1].pitch_deg);
        if (!on_fire(w.bodies[1])) {
            out_after = static_cast<float>(i) / kTicksPerSecond;
        }
    }
    CHECK(lowest_pitch < -20.0f);
    MESSAGE("blown out after ", out_after, " s");
    CHECK(out_after > 0.0f);
    CHECK(w.bodies[1].damage.engine > 0.0f);
    CHECK(w.bodies[1].outcome == Outcome::Flying);
}

TEST_CASE("Fire suppression: the extinguisher, then the second bottle on it") {
    const Rules r;
    const auto fit = [&](int step) {
        return fit_plane(PlaneId::P26A, outfit_with(FitPart::Suppression, step), r.flight, r.damage,
                         r.scale, r.upgrade)
            .damage;
    };
    CHECK(fit(0).bottles == 1);
    CHECK_FALSE(fit(0).clean_extinguish);
    CHECK(fit(1).clean_extinguish);
    CHECK(fit(1).bottles == 1);
    // FIRE SUPPRESSION's second step adds the bottle.
    CHECK(fit(2).clean_extinguish);
    CHECK(fit(2).bottles == 2);

    // The bottle goes on the extinguisher (owner, 2026-12-07): bought in order.
    NationProgress n;
    n.planes[0].owned = true;
    n.points = 100000;
    CHECK(fit_buy_state(n, 0, FitPart::Suppression, 2, r.price.bottle) == BuyState::Locked);
    CHECK(buy_fit(n, 0, FitPart::Suppression, 1, r.price.suppression));
    CHECK(fit_buy_state(n, 0, FitPart::Suppression, 2, r.price.bottle) == BuyState::Open);
}

TEST_CASE("The strip says you're on fire and how to put it out") {
    MessageInput in;
    in.fire = true;
    in.bottles = 1;
    in.extinguish_key = "F";
    in.notice = "ENEMY DOWN";
    in.notice_s = 1.0f;
    CHECK(panel_message(in).text == "ENGINE FIRE! HOLD F: EXTINGUISHER (1)");
    CHECK(panel_message(in).tone == Tone::Warning);
    in.bottles = 0;
    CHECK(panel_message(in).text == "ENGINE FIRE! DIVE FAST TO PUT IT OUT");
}

TEST_CASE("F is the extinguisher, and the controls page has a row for it") {
    const Settings s;
    CHECK(s.keys[static_cast<std::size_t>(Action::Extinguish)] == KeyPair{9, 0});
    Settings back;
    std::string errors;
    Settings changed;
    CHECK(bind_key(changed.keys, Action::Extinguish, 0, 20));
    CHECK(from_settings(to_settings(changed), back, errors));
    CHECK(back.keys == changed.keys);
}

TEST_CASE("Every fighter can dive its fire out from 500 u, even with the engine gone") {
    const Rules r = sure_rules();
    for (const Nation nation : {Nation::US, Nation::Germany, Nation::Japan}) {
        for (const PlaneId id : fighter_line(nation)) {
            for (const bool dead : {false, true}) {
                World w;
                Body me = new_plane(r, id, 14400.0f, 14400.0f, 0.0f);
                me.z = 500.0f;
                me.speed_u_s = 150.0f;
                me.throttle = 1.0f;
                w.bodies.push_back(me);
                const DamageParams& d = plane_of(r, me).damage;
                apply_hit(w.bodies[0], Part::Engine, d.engine_hp * 0.7f, d);
                if (dead) { // burnt out since it caught
                    w.bodies[0].damage.burning[0] = true;
                    w.bodies[0].damage.engine = 0.0f;
                    w.bodies[0].engine_on = false;
                }
                InputCommand dive;
                dive.pitch = -127;
                float out_after = -1.0f;
                for (int i = 0; i < 12 * kTicksPerSecond && out_after < 0.0f; ++i) {
                    step(w, std::vector<InputCommand>{dive}, r);
                    if (!on_fire(w.bodies[0])) {
                        out_after = static_cast<float>(i) / kTicksPerSecond;
                    }
                }
                CAPTURE(std::string(plane_type(id).name));
                CAPTURE(dead);
                MESSAGE(std::string(plane_type(id).name), dead ? " (engine gone)" : "",
                        ": out after ", out_after, " s, ", 500.0f - w.bodies[0].z, " u lower");
                CHECK(out_after > 0.0f);
                CHECK(w.bodies[0].outcome == Outcome::Flying);
            }
        }
    }
}

TEST_CASE("Catching is one roll the first time; a destroyed engine never catches") {
    const DamageParams d;
    CHECK(d.fire.first_chance == doctest::Approx(0.5f));
    CHECK(d.fire.limp_power == doctest::Approx(0.35f));
    Rng rng(3);
    int caught = 0;
    constexpr int kTries = 1000;
    for (int i = 0; i < kTries; ++i) {
        Body b = plane_with(d);
        apply_hit(b, Part::Engine, d.engine_hp * 0.7f, d);
        tick(b, d, rng);
        const bool first = on_fire(b);
        caught += first ? 1 : 0;
        if (!first) { // spared: another hit doesn't roll again
            apply_hit(b, Part::Engine, 1.0f, d);
            tick(b, d, rng);
            CHECK_FALSE(on_fire(b));
        }
        Body dead = plane_with(d);
        apply_hit(dead, Part::Engine, d.engine_hp, d);
        tick(dead, d, rng);
        CHECK_FALSE(on_fire(dead));
    }
    CHECK(caught > 450);
    CHECK(caught < 550);
}

TEST_CASE("A shot-out engine says shot out, in the order a tick runs") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    apply_hit(b, Part::Engine, d.engine_hp, d); // the rounds land
    tick(b, d, rng);                            // then the fire
    note_engine_stop(b);                        // then the next tick's flight
    CHECK(std::string(stop_reason(b)) == "ENGINE DESTROYED");
}

TEST_CASE("Number pad 9 starts a fire, unless the plane can't be hurt") {
    const DamageParams d;
    Body b = plane_with(d);
    start_fire(b, d);
    CHECK(on_fire(b));
    CHECK(b.damage.engine == doctest::Approx(d.engine_hp * d.fire.ignite_share));
    Body safe = plane_with(d);
    safe.unhurt = true;
    start_fire(safe, d);
    CHECK_FALSE(on_fire(safe));
}

TEST_CASE("A crash the fire caused reads PLANE BURNED DOWN; a later shot is its own cause") {
    const DamageParams d = sure();
    Rng rng(1);
    Body b = plane_with(d);
    set_alight(b, d, rng);
    burn_for(b, d, rng, 22.0f); // the engine burns out
    note_engine_stop(b);
    CHECK(std::string(stop_reason(b)) == "ENGINE BURNED OUT");
    Body glided = b;
    glided.outcome = Outcome::Crashed;
    CHECK(loss_report(glided) == "PLANE BURNED DOWN");
    Body shot = b; // the tail shot off the gliding wreck
    apply_hit(shot, Part::Tail, d.tail_hp, d);
    shot.outcome = Outcome::ShotDown;
    CHECK(loss_report(shot) == "TAIL CUT LOOSE");

    Body ignored = plane_with(d);
    set_alight(ignored, d, rng);
    burn_for(ignored, d, rng, 120.0f); // until the fire brings it down
    REQUIRE(ignored.damage.going_down);
    CHECK(std::string(downed_by(ignored)) == "PLANE BURNED DOWN");
}

TEST_CASE("Limp mode holds height after a fire, whatever the engine's damage") {
    const Rules r;
    for (const PlaneId id :
         {PlaneId::P12E,        PlaneId::P26A,       PlaneId::P36A,      PlaneId::Ar65E,
          PlaneId::He51B,       PlaneId::Bf109B,     PlaneId::Fury1,     PlaneId::Gauntlet2,
          PlaneId::Gladiator1,  PlaneId::Hurricane1, PlaneId::Spitfire1, PlaneId::Bf109E3,
          PlaneId::Bf109F4,     PlaneId::Fw190A3,    PlaneId::Bf110C,    PlaneId::Ju87D,
          PlaneId::P40B,        PlaneId::P40E,       PlaneId::F4F4,      PlaneId::Beaufighter1,
          PlaneId::Hurricane2c, PlaneId::Spitfire5b, PlaneId::A2N3,      PlaneId::Ki10,
          PlaneId::A5M4,        PlaneId::Ki27b,      PlaneId::A6M2,      PlaneId::Ki43,
          PlaneId::Ki44,        PlaneId::Ki61,       PlaneId::A6M5,      PlaneId::Ki84,
          PlaneId::N1K2,        PlaneId::Ki45}) {
        CAPTURE(static_cast<int>(id));
        World w;
        Body me = new_plane(r, id, 5000.0f, 5000.0f, 0.0f);
        const PlaneRules& plane = plane_of(r, me);
        me.z = 300.0f;
        // Near where level flight is easiest.
        me.speed_u_s = plane.flight.best_glide_u_s / 1.2f;
        me.throttle = 1.0f;
        me.damage.engine = 5.0f; // badly burned
        me.damage.limp = true;
        w.bodies.push_back(me);
        for (int i = 0; i < 20 * kTicksPerSecond; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
        }
        CHECK(w.bodies[0].z == doctest::Approx(300.0f).epsilon(0.001));
        CHECK_FALSE(w.bodies[0].stalled);
        CHECK(w.bodies[0].speed_u_s > plane.flight.stall_u_s + plane.flight.stall_margin_u_s);
    }
}
