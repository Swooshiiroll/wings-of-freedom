#include "core/intro.hpp"

#include <array>
#include <cstdint>
#include <vector>

#include "core/camera.hpp"
#include "core/dashboard.hpp"
#include "core/planes.hpp"
#include "core/tuning.hpp"
#include "core/view.hpp"
#include "core/view_xf.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kDt = 1.0f / 60.0f;

// A fresh intro whose fly-in has been worked out as `fly_in` seconds.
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
    const IntroParams p; // 1 s wait, 0.5 s flicker, 0.5 s swing
    Intro i = fresh(p);  // a 3 s fly-in
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    run_to(i, p, 0.9f);
    CHECK(intro_phase(i, p) == IntroPhase::Wait);
    run_to(i, p, 1.5f); // the plane appears after 1 s
    CHECK(intro_phase(i, p) == IntroPhase::FlyIn);
    run_to(i, p, 4.2f); // it reaches its spot at 4 s
    CHECK(intro_phase(i, p) == IntroPhase::Flicker);
    run_to(i, p, 4.7f); // the flicker is 0.5 s
    CHECK(intro_phase(i, p) == IntroPhase::Swing);
    run_to(i, p, 6.0f); // the swing is 0.5 s: live at 5 s
    CHECK(intro_phase(i, p) == IntroPhase::Live);
    CHECK(intro_live(i));
}

TEST_CASE("The world takes no tick until the controls are live, then takes every one") {
    const IntroParams p;
    Intro i = fresh(p, 2.0f); // live at 1 + 2 + 0.5 + 0.5 = 4 s
    int taken = 0;
    int ticks_until_live = 0;
    for (int t = 0; t < 600; ++t) {
        if (intro_tick(i, p, kDt)) {
            ++taken;
        } else {
            ++ticks_until_live;
        }
    }
    CHECK(ticks_until_live > 235);
    CHECK(ticks_until_live < 245); // 4 s of 60 ticks, give or take the tick that latches it
    CHECK(taken == 600 - ticks_until_live);
    CHECK(intro_live(i));
}

TEST_CASE(
    "A loop that steps only on the ticks the clock allows leaves the world alone until live") {
    // This is the contract main.cpp follows (it steps the world only when intro_tick says to);
    // that the front end does so is checked in shots and by hand, since the tests don't link it.
    Tuning tuning;
    tuning.rules.fits = {};
    tuning.rules.rederive();
    World held;
    held.bodies.push_back(new_plane(tuning.rules, PlaneId::P26A, 3000.0f, 800.0f, 0.0f, 0));
    held.waves = start_waves(tuning.rules, Nation::Germany, 1);
    const WaveState first_wave = held.waves;
    World reference = held;
    const std::array<InputCommand, 1> hands = {InputCommand{}};

    const IntroParams p;
    Intro i = fresh(p, 2.0f);
    int ticks_live = 0;
    for (int t = 0; t < 400; ++t) {
        if (intro_tick(i, p, kDt)) {
            step(held, hands, tuning.rules);
            ++ticks_live;
        } else {
            // Before then: not the plane, not the wave clock, not the fuel.
            REQUIRE(held.tick == 0);
            REQUIRE(held.bodies[0].y == doctest::Approx(800.0f));
            REQUIRE(held.bodies[0].fuel == doctest::Approx(1.0f));
            REQUIRE(held.waves.timer_s == doctest::Approx(first_wave.timer_s));
        }
    }
    REQUIRE(ticks_live > 100); // it did go live, and ran
    // From then on it's the world a run that began live would have: the wave clock starts when
    // the controls go live, so wave 1 still comes after its own 10 s.
    for (int t = 0; t < ticks_live; ++t) {
        step(reference, hands, tuning.rules);
    }
    CHECK(held.tick == reference.tick);
    CHECK(held.bodies[0].y == doctest::Approx(reference.bodies[0].y));
    CHECK(held.bodies[0].fuel == doctest::Approx(reference.bodies[0].fuel));
    CHECK(held.waves.timer_s == doctest::Approx(reference.waves.timer_s));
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
    // Measured on the built game (#233): 2.81, 3.57 and 5.38 s, the whole intro about 2 s more.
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
    run_to(i, p, 3.5f);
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
    run_to(i, p, 5.2f); // past 1 + 4: the panel's coming up
    REQUIRE(intro_phase(i, p) == IntroPhase::Flicker);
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
    CHECK(slide_share(i, p) == doctest::Approx(1.0f)); // waiting: still off screen
    CHECK(slide_remaining_s(i, p) == doctest::Approx(3.0f));
    run_to(i, p, 2.5f); // half way through the fly-in
    CHECK(slide_share(i, p) == doctest::Approx(0.5f).epsilon(0.05));
    run_to(i, p, 4.5f);
    CHECK(slide_share(i, p) == 0.0f);
    CHECK(slide_remaining_s(i, p) == 0.0f);
    CHECK(slide_share(Intro{}, p) == 0.0f); // no fly-in worked out yet
}

TEST_CASE("The panel comes up in the flicker, dark and lit by turns, then stays lit") {
    const IntroParams p;
    Intro i = fresh(p, 1.0f); // arrives at 2 s; flicker 2.0-2.5 s; swing 2.5-3.0 s
    run_to(i, p, 1.9f);
    CHECK_FALSE(panel_shown(i, p));
    run_to(i, p, 2.02f);
    CHECK(panel_shown(i, p));
    CHECK_FALSE(panel_lit(i, p)); // dark as it appears
    int lit = 0;
    int dark = 0;
    int turns = 0;
    bool was = false;
    while (intro_phase(i, p) == IntroPhase::Flicker) {
        const bool now = panel_lit(i, p);
        (now ? lit : dark)++;
        turns += now != was ? 1 : 0;
        was = now;
        static_cast<void>(intro_tick(i, p, kDt));
    }
    CHECK(lit > 0);
    CHECK(dark > 0);
    CHECK(turns >= 5);      // a few flickers
    CHECK(panel_lit(i, p)); // and lit for good from the swing on
    run_to(i, p, 3.5f);
    CHECK(panel_lit(i, p));
    CHECK(panel_shown(i, p));
}

TEST_CASE("The needles swing up from zero, past their reading, and settle on it") {
    const IntroParams p;
    const float overshoot = 0.25f;
    Intro i = fresh(p, 1.0f); // swing 2.5-3.0 s
    run_to(i, p, 2.4f);
    CHECK(needle_swing(i, p, overshoot) == 0.0f);
    run_to(i, p, 2.5f + 0.0001f);
    CHECK(needle_swing(i, p, overshoot) < 0.1f);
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
}

TEST_CASE("The title stays until your controls are live, then fades out") {
    const IntroParams p; // a 0.3 s fade
    Intro i = fresh(p, 1.0f);
    CHECK(title_alpha(i, p) == 1.0f);
    run_to(i, p, 2.9f);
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
    CHECK(needle_swing(i, p, 0.25f) == 1.0f);
    CHECK(slide_share(i, p) == 0.0f);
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
    Intro i = fresh(p, 1.0f); // live at 1 + 1 + 0.5 + 0.5 = 3 s
    run_to(i, p, 3.2f);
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
    p.flicker_s = 0.0f;
    p.swing_s = 0.0f;
    p.title_fade_s = 0.0f;
    Intro i;
    CHECK(intro_tick(i, p, kDt)); // nothing to wait for
    CHECK(intro_live(i));
    CHECK(title_alpha(i, p) == 0.0f);
    CHECK(needle_swing(i, p, 0.25f) == 1.0f);
}
