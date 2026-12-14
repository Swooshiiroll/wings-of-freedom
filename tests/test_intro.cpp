#include "core/intro.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

#include "core/ai.hpp"
#include "core/camera.hpp"
#include "core/dashboard.hpp"
#include "core/planes.hpp"
#include "core/targets.hpp"
#include "core/tuning.hpp"
#include "core/view.hpp"
#include "core/view_xf.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kDt = 1.0f / 60.0f;

// A fresh intro whose fly-in has been worked out as `fly_in` seconds. With the start values the
// plane appears at 1 s and arrives at 1 + fly_in; the panel is up 1 s later and the swing takes 2
// s.
Intro fresh(const IntroParams& p, float fly_in = 3.0f) {
    Intro i;
    intro_set_fly_in(i, p, fly_in);
    return i;
}

// Runs the clock to `t` seconds.
void run_to(Intro& i, const IntroParams& p, float t) {
    while (i.t_s + kDt * 0.5f < t && !i.live) {
        static_cast<void>(intro_tick(i, p, kDt));
    }
}

} // namespace

TEST_CASE("The intro goes through its phases in order, at the times the spec gives") {
    const IntroParams p; // 1 s wait, 1 s slide, 2 s swing (the diagram flickers in its first 0.5)
    Intro i = fresh(p); // a 3 s fly-in: appears at 1, arrives at 4, the panel is up at 5, live at 7
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    run_to(i, p, 0.9f);
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    run_to(i, p, 1.5f);
    CHECK(intro_phase(i, p) == IntroPhase::FlyIn);
    run_to(i, p, 4.2f);
    CHECK(intro_phase(i, p) == IntroPhase::SlideIn);
    run_to(i, p, 5.2f);
    CHECK(intro_phase(i, p) == IntroPhase::Swing);
    run_to(i, p, 6.8f);
    CHECK(intro_phase(i, p) == IntroPhase::Swing);
    run_to(i, p, 7.2f);
    CHECK(intro_phase(i, p) == IntroPhase::Live);
    CHECK(intro_live(i));
}

TEST_CASE("The world takes no tick until the controls are live, then takes every one") {
    const IntroParams p;
    Intro i = fresh(p, 2.0f); // live at 1 + 2 + 1 + 2 = 6 s
    int taken = 0;
    int ticks_until_live = 0;
    for (int t = 0; t < 600; ++t) {
        if (intro_tick(i, p, kDt)) {
            ++taken;
        } else {
            ++ticks_until_live;
        }
    }
    CHECK(ticks_until_live > 355);
    CHECK(ticks_until_live < 365); // 6 s of 60 ticks, give or take the tick that latches it
    CHECK(taken == 600 - ticks_until_live);
    CHECK(intro_live(i));
}

TEST_CASE(
    "Your plane flies, with no controls, from the dashboard's slide to the end of the swing") {
    const IntroParams p;
    Intro i = fresh(p, 3.0f);
    CHECK_FALSE(intro_flying(i, p)); // waiting
    run_to(i, p, 2.5f);
    CHECK_FALSE(intro_flying(i, p)); // flying in: only drawn sliding, the world held
    run_to(i, p, 4.2f);
    CHECK(intro_flying(i, p)); // the panel slides up
    run_to(i, p, 6.0f);
    CHECK(intro_flying(i, p)); // the needles swing
    run_to(i, p, 7.2f);
    CHECK_FALSE(intro_flying(i, p)); // live: the world takes the ticks itself
}

TEST_CASE("A loop that flies only your plane on the ticks the clock allows leaves the rest alone") {
    // This is the contract main.cpp follows: it steps the world only when intro_tick says so, and
    // flies your plane alone (fly_players) between your plane's arrival and then. That it does is
    // checked in shots and by hand, since the tests don't link it.
    Tuning tuning;
    tuning.rules.fits = {};
    tuning.rules.rederive();
    World held;
    held.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 3000.0f, 800.0f, 0.0f, 0));
    held.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 3400.0f, 900.0f, 180.0f, 0));
    held.waves = start_waves(tuning.rules, Nation::Germany, 1);
    held.targets = practice_targets(tuning.rules.targets);
    const World start = held;
    const std::array<InputCommand, 1> hands = {InputCommand{}};

    const IntroParams p;
    Intro i = fresh(p, 2.0f); // arrives at 3 s, live at 6 s
    int flown = 0;
    int ticks_live = 0;
    for (int t = 0; t < 500; ++t) {
        if (intro_tick(i, p, kDt)) {
            step(held, hands, tuning.rules);
            ++ticks_live;
        } else if (intro_flying(i, p)) {
            fly_players(held, hands, tuning.rules);
            ++flown;
        } else {
            // Waiting and flying in: nothing moves at all.
            REQUIRE(held.bodies[0].y == doctest::Approx(800.0f));
        }
        if (ticks_live == 0) {
            // Up to the moment the controls go live: your plane may fly, nothing else does.
            REQUIRE(held.tick == 0);
            REQUIRE(held.waves.timer_s == doctest::Approx(start.waves.timer_s));
            REQUIRE(held.bodies[1].x == doctest::Approx(3400.0f));
            REQUIRE(held.bodies[1].y == doctest::Approx(900.0f));
            REQUIRE(held.targets == start.targets);
        }
    }
    REQUIRE(flown > 100);
    REQUIRE(ticks_live > 100);
    // Your plane did fly on during the slide and the swing (north at its start speed), but the
    // wave clock only began when the controls went live: wave 1 still comes after its own 10 s.
    CHECK(held.tick == ticks_live);
    CHECK(held.waves.timer_s < start.waves.timer_s);
}

TEST_CASE("fly_players flies a plane by the rules step() does") {
    Tuning tuning;
    tuning.rules.fits = {};
    tuning.rules.rederive();
    World alone;
    alone.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 14400.0f, 800.0f, 0.0f, 0));
    World stepped = alone;
    const std::array<InputCommand, 1> hands = {InputCommand{}};
    for (int t = 0; t < 180; ++t) { // three seconds
        fly_players(alone, hands, tuning.rules);
        step(stepped, hands, tuning.rules);
    }
    CHECK(alone.tick == 0);
    CHECK(stepped.tick == 180);
    CHECK(alone.bodies[0].y > 800.0f + 100.0f); // north, at its start speed
    CHECK(alone.bodies[0].x == doctest::Approx(stepped.bodies[0].x));
    CHECK(alone.bodies[0].y == doctest::Approx(stepped.bodies[0].y));
    CHECK(alone.bodies[0].z == doctest::Approx(stepped.bodies[0].z));
    CHECK(alone.bodies[0].speed_u_s == doctest::Approx(stepped.bodies[0].speed_u_s));
    CHECK(alone.bodies[0].fuel == doctest::Approx(stepped.bodies[0].fuel));
}

TEST_CASE("fly_players leaves alone a plane that isn't flying, one with an AI pilot, and a command "
          "with no plane") {
    Tuning tuning;
    tuning.rules.fits = {};
    tuning.rules.rederive();
    World w;
    w.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 3000.0f, 800.0f, 0.0f, 0));
    w.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 3400.0f, 900.0f, 0.0f, 0));
    w.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 3800.0f, 900.0f, 0.0f, 0));
    w.bodies[1].outcome = Outcome::ShotDown; // no longer flying
    Pilot pilot;
    pilot.body = 2; // flown by an AI, whatever command comes in
    w.pilots.push_back(pilot);
    const World before = w;
    // Five commands for three bodies: the extras have no plane.
    const std::array<InputCommand, 5> hands{};
    fly_players(w, hands, tuning.rules);
    CHECK(w.bodies[0].y > before.bodies[0].y); // a player's plane flew on
    CHECK(w.bodies[1].y == before.bodies[1].y);
    CHECK(w.bodies[2].y == before.bodies[2].y);
}

namespace {

// The ground's play-area height the game shows with no dashboard (the full view) and above it, at
// a 1080p window, for a zoom (core/view.hpp).
struct Fly {
    float seconds;
    int full_h;
};

// How long the fly-in takes for the start of a run at a zoom on a 1080p window: the same view the
// game makes (core/camera.hpp snapped to the plane, core/view_xf.hpp).
Fly fly_in_at(Zoom zoom) {
    const Tuning t;
    const ViewFit view = fit_view(1920, 1080);
    const ViewFit area = fit_world(view, 1920, kPanelH, zoom);
    const ViewFit full = fit_world(view, 1920, 0, zoom);
    Rules rules = t.rules;
    rules.fits = {};
    rules.rederive();
    float top = rules.flight.ceiling_u;
    for (const PlaneRules& p : rules.planes) {
        top = p.flight.ceiling_u > top ? p.flight.ceiling_u : top;
    }
    const Body plane = new_plane(rules, PlaneId::P26A, 14400.0f, 480.0f, 0.0f, 0);
    const float ground =
        ground_zoom(plane.z, t.look.zoom_height_u, t.look.zoom_at_ceiling, top, t.look.zoom_at_top);
    Camera camera;
    camera.snap_to(plane, t.camera, static_cast<float>(area.h), ground);
    const ViewXf xf =
        make_view(camera.focus(1.0f), plane.z, t.look.zoom_height_u, t.look.zoom_at_ceiling, area.w,
                  area.h, camera.drop(1.0f), top, t.look.zoom_at_top);
    const float away = intro_distance_u(xf, plane.x, plane.y, plane.z, full.h);
    return {fly_in_seconds(away, plane.speed_u_s), full.h};
}

} // namespace

TEST_CASE("The fly-in at 1080p takes about 3, 4 and 5 seconds at close, medium and far") {
    // Measured on the built game (#233): 2.81, 3.57 and 5.38 s; the rest of the opening, the
    // panel's slide and the swing, is 3 s more.
    CHECK(fly_in_at(Zoom::Close).seconds == doctest::Approx(2.81f).epsilon(0.02));
    CHECK(fly_in_at(Zoom::Medium).seconds == doctest::Approx(3.57f).epsilon(0.02));
    CHECK(fly_in_at(Zoom::Far).seconds == doctest::Approx(5.38f).epsilon(0.02));
}

TEST_CASE(
    "The plane starts far enough back that neither it nor its shadow shows on a longer view") {
    const Fly near_view = fly_in_at(Zoom::Close);
    const Fly far_view = fly_in_at(Zoom::Far);
    CHECK(far_view.full_h > near_view.full_h);
    CHECK(far_view.seconds > near_view.seconds); // a taller view takes longer to cross
}

TEST_CASE("Live stays live: a window resized later never takes the controls back") {
    const IntroParams p;
    Intro i = fresh(p, 1.0f);
    run_to(i, p, 5.5f);
    REQUIRE(intro_live(i));
    intro_set_fly_in(i, p, 9.0f);
    CHECK(intro_live(i));
    CHECK(intro_phase(i, p) == IntroPhase::Live);
    CHECK(intro_tick(i, p, kDt));
}

TEST_CASE("The fly-in's length can change until the plane has arrived, not after") {
    const IntroParams p;
    Intro i = fresh(p, 3.0f);
    run_to(i, p, 2.0f); // mid fly-in
    intro_set_fly_in(i, p, 4.0f);
    CHECK(i.fly_in_s == doctest::Approx(4.0f));
    run_to(i, p, 5.2f); // past 1 + 4: the panel's sliding in
    REQUIRE(intro_phase(i, p) == IntroPhase::SlideIn);
    intro_set_fly_in(i, p, 1.0f);
    CHECK(i.fly_in_s == doctest::Approx(4.0f)); // unchanged
}

TEST_CASE("The fly-in takes as long as the distance at the start speed") {
    CHECK(fly_in_seconds(330.0f, 110.0f) == doctest::Approx(3.0f));
    CHECK(fly_in_seconds(330.0f, 0.0f) == 0.0f);
    CHECK(fly_in_seconds(-5.0f, 110.0f) == 0.0f);
}

TEST_CASE("The plane slides in from all of the way back to its spot, then holds there") {
    const IntroParams p;
    Intro i = fresh(p, 3.0f);
    CHECK(fly_in_share(i, p) == doctest::Approx(1.0f)); // waiting: still off screen
    CHECK(fly_in_remaining_s(i, p) == doctest::Approx(3.0f));
    run_to(i, p, 2.5f); // half way through the fly-in
    CHECK(fly_in_share(i, p) == doctest::Approx(0.5f).epsilon(0.05));
    run_to(i, p, 4.5f);
    CHECK(fly_in_share(i, p) == 0.0f);
    CHECK(fly_in_remaining_s(i, p) == 0.0f);
    CHECK(fly_in_share(Intro{}, p) == 0.0f); // no fly-in worked out yet
}

TEST_CASE("The dashboard is below the screen until the plane arrives, slides up, then stays up") {
    const IntroParams p;
    Intro i = fresh(p, 3.0f); // arrives at 4 s, up at 5 s
    CHECK(panel_slide(i, p) == 1.0f);
    CHECK_FALSE(panel_shown(i, p));
    run_to(i, p, 3.5f);
    CHECK(panel_slide(i, p) == 1.0f); // still flying in
    CHECK_FALSE(panel_shown(i, p));
    run_to(i, p, 4.02f);
    CHECK(panel_shown(i, p)); // it starts to come up as the plane arrives
    float last = 1.0f;
    while (intro_phase(i, p) == IntroPhase::SlideIn) {
        const float now = panel_slide(i, p);
        CHECK(now <= last + 1.0e-6f); // only ever up
        CHECK(now >= 0.0f);
        last = now;
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(last < 0.01f);
    CHECK(panel_slide(i, p) == 0.0f);
    run_to(i, p, 6.0f);
    CHECK(panel_slide(i, p) == 0.0f); // and it stays up
    CHECK(panel_shown(i, p));
}

TEST_CASE("The diagram is dark as the panel slides in, flickers over the swing's start, then stays "
          "lit") {
    const IntroParams p;
    Intro i = fresh(p, 1.0f); // arrives at 2 s; up at 3 s; swing 3-5 s, the flicker 3.0-3.5 s
    run_to(i, p, 2.5f);
    REQUIRE(intro_phase(i, p) == IntroPhase::SlideIn);
    CHECK_FALSE(diagram_lit(i, p)); // dark while the panel slides up
    run_to(i, p, 2.95f);
    CHECK_FALSE(diagram_lit(i, p));
    run_to(i, p, 3.02f);
    REQUIRE(intro_phase(i, p) == IntroPhase::Swing);
    CHECK_FALSE(diagram_lit(i, p)); // dark as the swing begins
    int lit = 0;
    int dark = 0;
    int turns = 0;
    bool was = false;
    while (i.t_s < 3.5f - kDt) { // the flicker
        const bool now = diagram_lit(i, p);
        (now ? lit : dark)++;
        turns += now != was ? 1 : 0;
        was = now;
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(lit > 0);
    CHECK(dark > 0);
    CHECK(turns >= 5); // a few flickers
    run_to(i, p, 3.6f);
    CHECK(diagram_lit(i, p)); // and lit for good, with the swing still going
    REQUIRE(intro_phase(i, p) == IntroPhase::Swing);
    run_to(i, p, 5.5f);
    CHECK(diagram_lit(i, p));
}

TEST_CASE(
    "The needles swing up from zero, past their reading, and settle on it, over two seconds") {
    const IntroParams p;
    const float overshoot = 0.25f;
    Intro i = fresh(p, 1.0f); // the swing is 3-5 s
    run_to(i, p, 2.9f);
    CHECK(needle_swing(i, p, overshoot) == 0.0f); // still sliding in: at zero
    run_to(i, p, 3.0f + 0.0001f);
    CHECK(needle_swing(i, p, overshoot) < 0.1f);
    run_to(i, p, 3.5f);
    CHECK(needle_swing(i, p, overshoot) < 1.0f); // a quarter of the way: not there yet
    float peak = 0.0f;
    float last = 0.0f;
    while (!intro_live(i)) {
        last = needle_swing(i, p, overshoot);
        peak = last > peak ? last : peak;
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(peak == doctest::Approx(1.25f).epsilon(0.01));
    CHECK(last == doctest::Approx(1.0f).epsilon(0.02));
    CHECK(needle_swing(i, p, overshoot) == 1.0f); // live: on its reading
    // With no overshoot they come up to the reading and no further (the game always passes the
    // wag's own overshoot, whatever the Needle wag option says).
    Intro plain = fresh(p, 1.0f);
    float top = 0.0f;
    while (!intro_live(plain)) {
        top = std::max(top, needle_swing(plain, p, 0.0f));
        static_cast<void>(intro_tick(plain, p, kDt));
    }
    CHECK(top == doctest::Approx(1.0f).epsilon(0.01));
}

TEST_CASE("The title stays until your controls are live, then fades out") {
    const IntroParams p; // a 0.3 s fade
    Intro i = fresh(p, 1.0f);
    CHECK(title_alpha(i, p) == 1.0f);
    run_to(i, p, 4.9f);
    CHECK(title_alpha(i, p) == 1.0f); // the swing's still on
    while (!intro_live(i)) {
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(title_alpha(i, p) == 1.0f);
    for (int t = 0; t < 9; ++t) { // 0.15 s
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(title_alpha(i, p) == doctest::Approx(0.5f).epsilon(0.05));
    for (int t = 0; t < 20; ++t) {
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(title_alpha(i, p) == 0.0f);
}

TEST_CASE("An intro that's live from the start has no title and its panel up") {
    const IntroParams p;
    const Intro i = intro_live_now();
    CHECK(intro_live(i));
    CHECK(intro_phase(i, p) == IntroPhase::Live);
    CHECK(title_alpha(i, p) == 0.0f);
    CHECK(panel_shown(i, p));
    CHECK(panel_slide(i, p) == 0.0f);
    CHECK(diagram_lit(i, p));
    CHECK_FALSE(intro_flying(i, p));
    CHECK(needle_swing(i, p, 0.25f) == 1.0f);
    CHECK(fly_in_share(i, p) == 0.0f);
}

TEST_CASE("Each player's intro runs on its own clock") {
    const IntroParams p;
    Intro first = fresh(p, 2.0f);
    Intro second = fresh(p, 2.0f);
    run_to(first, p, 2.0f);
    CHECK(intro_phase(first, p) == IntroPhase::FlyIn);
    CHECK(intro_phase(second, p) == IntroPhase::Wait); // the other hasn't started its own
    run_to(second, p, 10.0f);
    CHECK(intro_live(second));
    CHECK_FALSE(intro_live(first));
}

TEST_CASE("The elapsed time carries on past the end, for the shot's --intro") {
    const IntroParams p;
    Intro i = fresh(p, 1.0f); // live at 1 + 1 + 1 + 2 = 5 s
    run_to(i, p, 5.2f);
    REQUIRE(intro_live(i));
    const float then = intro_elapsed_s(i);
    for (int t = 0; t < 60; ++t) {
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(intro_elapsed_s(i) == doctest::Approx(then + 1.0f).epsilon(0.01));
}

TEST_CASE("Tuned to nothing, the intro still ends and never divides by zero") {
    IntroParams p;
    p.delay_s = 0.0f;
    p.slide_s = 0.0f;
    p.flicker_s = 0.0f;
    p.swing_s = 0.0f;
    p.title_fade_s = 0.0f;
    Intro i = fresh(p, 0.0f);     // a fly-in of no time, too
    CHECK(intro_tick(i, p, kDt)); // nothing to wait for
    CHECK(intro_live(i));
    CHECK(title_alpha(i, p) == 0.0f);
    CHECK(needle_swing(i, p, 0.25f) == 1.0f);
    CHECK(panel_slide(i, p) == 0.0f);
    CHECK(diagram_lit(i, p));
}

TEST_CASE("The clock holds at the start until the view says how long the fly-in is") {
    const IntroParams p;
    Intro i;
    for (int t = 0; t < 120; ++t) { // two seconds of ticks before the first drawing
        CHECK_FALSE(intro_tick(i, p, kDt));
    }
    CHECK(i.t_s == 0.0f);
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    CHECK_FALSE(intro_flying(i, p));
    intro_set_fly_in(i, p, 3.0f);
    run_to(i, p, 0.5f);
    CHECK(intro_phase(i, p) == IntroPhase::Wait); // the 1 s wait starts now, not before
}

TEST_CASE(
    "With no wait the plane still flies in, whether a tick or the first drawing comes first") {
    IntroParams p;
    p.delay_s = 0.0f;
    Intro ticked_first;
    CHECK_FALSE(intro_tick(ticked_first, p, kDt)); // nothing happens before the length is set
    CHECK(intro_phase(ticked_first, p) == IntroPhase::Wait);
    intro_set_fly_in(ticked_first, p, 3.0f);
    CHECK(intro_phase(ticked_first, p) == IntroPhase::FlyIn);
    CHECK(fly_in_share(ticked_first, p) == doctest::Approx(1.0f));
    run_to(ticked_first, p, 1.5f);
    CHECK(intro_phase(ticked_first, p) == IntroPhase::FlyIn);
    run_to(ticked_first, p, 3.2f);
    CHECK(intro_phase(ticked_first, p) == IntroPhase::SlideIn);
    CHECK(intro_flying(ticked_first, p));
}

// The co-op opening (design/multiplayer.md, The co-op opening; owner, 2026-12-13).

TEST_CASE("The co-op opening: wait, the formation's fixed fly-in, the glide, then the dashboard") {
    const IntroParams p; // 1 s wait, 6 s fly-in, 1 s glide, 1 s slide, 2 s swing
    Intro i = intro_co_op(p);
    CHECK(i.co_op);
    CHECK(intro_length_s(i, p) == doctest::Approx(11.0f));
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    // Its fly-in is fixed, timed for the furthest view: the view never changes it.
    intro_set_fly_in(i, p, 2.0f);
    CHECK(i.fly_in_s == doctest::Approx(6.0f));
    run_to(i, p, 0.5f);
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    run_to(i, p, 4.0f);
    CHECK(intro_phase(i, p) == IntroPhase::FlyIn);
    CHECK(panel_slide(i, p) == doctest::Approx(1.0f));
    CHECK_FALSE(intro_flying(i, p));
    run_to(i, p, 7.5f);
    CHECK(intro_phase(i, p) == IntroPhase::Glide);
    CHECK(intro_flying(i, p));
    CHECK_FALSE(panel_shown(i, p)); // the dashboard waits for the camera
    CHECK(panel_slide(i, p) == doctest::Approx(1.0f));
    run_to(i, p, 8.5f);
    CHECK(intro_phase(i, p) == IntroPhase::SlideIn);
    CHECK(panel_slide(i, p) < 1.0f);
    CHECK(panel_slide(i, p) > 0.0f);
    run_to(i, p, 9.5f);
    CHECK(intro_phase(i, p) == IntroPhase::Swing);
    CHECK_FALSE(intro_live(i));
    run_to(i, p, 11.1f);
    CHECK(intro_live(i));
    CHECK(intro_elapsed_s(i) == doctest::Approx(11.0f).epsilon(0.01));
}

TEST_CASE("The co-op opening never holds the world; singleplayer's does until it's live") {
    const IntroParams p;
    Intro co_op = intro_co_op(p);
    CHECK_FALSE(intro_holds_world(co_op));
    Intro single = fresh(p);
    CHECK(intro_holds_world(single));
    run_to(single, p, 100.0f);
    CHECK_FALSE(intro_holds_world(single));
    CHECK_FALSE(intro_holds_world(intro_live_now()));
    // With no glide, singleplayer goes from the fly-in straight to the dashboard, as before.
    Intro sp = fresh(p, 3.0f);
    run_to(sp, p, 4.05f);
    CHECK(intro_phase(sp, p) == IntroPhase::SlideIn);
    CHECK(glide_share(sp, p) == doctest::Approx(1.0f));
}

TEST_CASE("The camera's glide from the leader to your plane eases from 0 to 1") {
    const IntroParams p;
    Intro i = intro_co_op(p);
    CHECK(glide_share(i, p) == doctest::Approx(0.0f));
    run_to(i, p, 7.0f);
    CHECK(glide_share(i, p) == doctest::Approx(0.0f).epsilon(0.01));
    run_to(i, p, 7.5f);
    CHECK(glide_share(i, p) == doctest::Approx(0.5f).epsilon(0.05));
    run_to(i, p, 8.0f);
    CHECK(glide_share(i, p) == doctest::Approx(1.0f).epsilon(0.01));
    run_to(i, p, 9.0f);
    CHECK(glide_share(i, p) == doctest::Approx(1.0f));
}

TEST_CASE("The co-op camera waits where the leader will arrive, then glides to your plane") {
    const IntroParams p;
    Body leader;
    leader.x = 1000.0f;
    leader.y = 100.0f;
    leader.z = 160.0f;
    leader.heading_deg = 0.0f; // north: +y
    leader.speed_u_s = 110.0f;
    Body yours = leader;
    yours.x = 1060.0f;
    yours.y = 40.0f;
    yours.z = 150.0f;
    Intro i = intro_co_op(p);
    // At the start: 7 s (the wait and the fly-in) of the leader's flight ahead of it.
    Body eye = opening_eye(i, p, leader, yours);
    CHECK(eye.x == doctest::Approx(1000.0f));
    CHECK(eye.y == doctest::Approx(100.0f + 110.0f * 7.0f));
    CHECK(eye.z == doctest::Approx(160.0f));
    // The spot stays put as the leader flies towards it.
    run_to(i, p, 3.0f);
    Body flown = leader;
    flown.y += 110.0f * i.t_s;
    CHECK(opening_eye(i, p, flown, yours).y == doctest::Approx(eye.y).epsilon(0.001));
    // Halfway through the glide: halfway between the leader and you.
    run_to(i, p, 7.5f);
    const float g = glide_share(i, p);
    eye = opening_eye(i, p, leader, yours);
    CHECK(eye.x == doctest::Approx(1000.0f + 60.0f * g));
    CHECK(eye.y == doctest::Approx(100.0f - 60.0f * g));
    // After it, and in singleplayer: your plane.
    run_to(i, p, 8.5f);
    eye = opening_eye(i, p, leader, yours);
    CHECK(eye.x == doctest::Approx(yours.x));
    CHECK(eye.y == doctest::Approx(yours.y));
    Intro single = fresh(p);
    CHECK(opening_eye(single, p, leader, yours).y == doctest::Approx(yours.y));
    // The leader's own view: it never moves off the leader.
    Intro mine = intro_co_op(p);
    run_to(mine, p, 7.5f);
    CHECK(opening_eye(mine, p, leader, leader).x == doctest::Approx(leader.x));
    CHECK(opening_eye(mine, p, leader, leader).y == doctest::Approx(leader.y));
}
