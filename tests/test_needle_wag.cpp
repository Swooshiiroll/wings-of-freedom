#include "core/needle_wag.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/engine_revs.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr auto kSpeedo = static_cast<std::size_t>(Gauge::Airspeed);
constexpr auto kCard = static_cast<std::size_t>(Gauge::Compass);
constexpr auto kClimbs = static_cast<std::size_t>(Gauge::Climb);

// One tick of flight at these readings, the wag put on them.
PanelState fly(NeedleWag& wag, PanelState s, std::uint32_t tick, const WagParams& p = {},
               bool on = true) {
    s.tick = tick;
    wag.update(s, p);
    wag.apply(s, p, on);
    return s;
}

PanelState cruise() {
    PanelState s;
    s.speed_mph = 120.0f;
    s.throttle = 1.0f;
    s.revs = {1.0f, 1.0f}; // rated (core/engine_revs.hpp)
    s.heading_deg = 90.0f;
    return s;
}

bool steady(const PanelState& s) {
    const auto zero = [](float v) { return v == 0.0f; };
    return std::all_of(s.wag_deg.begin(), s.wag_deg.end(), zero) &&
           std::all_of(s.quiver_px.begin(), s.quiver_px.end(), zero) && s.ball_wag == 0.0f &&
           s.ball_quiver_px == 0.0f;
}

} // namespace

TEST_CASE("Needle wag: the first reading is where the needles are, nothing swings in from zero") {
    NeedleWag wag;
    PanelState s = cruise();
    s.vz_u_s = 20.0f;
    const PanelState shown = fly(wag, s, 500u);
    CHECK(shown.wag_deg[kSpeedo] == 0.0f);
    CHECK(shown.wag_deg[kCard] == 0.0f);
    CHECK(shown.wag_deg[kClimbs] == 0.0f);
    CHECK(shown.ball_wag == 0.0f);
}

TEST_CASE("Needle wag: a needle lags a change, swings a quarter past it and settles") {
    NeedleWag wag;
    PanelState s = cruise();
    s.speed_mph = 100.0f;
    fly(wag, s, 0u);
    s.speed_mph = 140.0f; // 20 degrees more on the dial
    const float step =
        airspeed_angle(140.0f, UnitSystem::Imperial) - airspeed_angle(100.0f, UnitSystem::Imperial);
    CHECK(step == doctest::Approx(20.0f));
    const float first = fly(wag, s, 1u).wag_deg[kSpeedo];
    CHECK(first < -0.8f * step); // still near the old reading
    float past = 0.0f;
    float late = 0.0f;
    for (std::uint32_t tick = 2; tick <= 90; ++tick) {
        const float off = fly(wag, s, tick).wag_deg[kSpeedo];
        past = std::max(past, off);
        if (tick >= 31) { // from half a second on
            late = std::max(late, std::abs(off));
        }
    }
    CHECK(past > 0.18f * step);
    CHECK(past < 0.32f * step);
    CHECK(late < 0.6f);
}

TEST_CASE("Needle wag: a break in the ticks, or going back, starts afresh") {
    NeedleWag wag;
    PanelState s = cruise();
    fly(wag, s, 100u);
    s.speed_mph = 300.0f;
    CHECK(fly(wag, s, 1000u).wag_deg[kSpeedo] == 0.0f);
    s.speed_mph = 50.0f;
    CHECK(fly(wag, s, 3u).wag_deg[kSpeedo] == 0.0f);
}

TEST_CASE("Needle wag: the compass card goes the short way round north") {
    NeedleWag wag;
    PanelState s = cruise();
    s.heading_deg = 350.0f;
    fly(wag, s, 0u);
    s.heading_deg = 10.0f;
    float worst = 0.0f;
    float off = fly(wag, s, 1u).wag_deg[kCard];
    CHECK(off < -15.0f); // still near 350, which is 20 degrees short of 10
    CHECK(off > -21.0f);
    for (std::uint32_t tick = 2; tick <= 90; ++tick) {
        off = fly(wag, s, tick).wag_deg[kCard];
        worst = std::max(worst, std::abs(off));
    }
    CHECK(worst <= 21.0f); // never the long way
    CHECK(std::abs(off) < 0.1f);
}

TEST_CASE("Needle wag: the quiver grows with the revs and the airspeed, and repeats exactly") {
    const WagParams p;
    PanelState s;
    s.engine_running = {false, false};
    s.speed_mph = 0.0f;
    CHECK(quiver_reach(s, p) == 0.0f);
    s.speed_mph = p.full_mph; // gliding fast: the airframe still shakes
    const float glide = quiver_reach(s, p);
    CHECK(glide == doctest::Approx(0.5f * p.quiver_px * (1.0f - p.rpm_share)));
    s.engine_running = {true, true};
    s.revs = {1.0f, 1.0f}; // rated (#419: the revs, as the tachometer reads them)
    CHECK(quiver_reach(s, p) == doctest::Approx(0.5f * p.quiver_px));
    s.speed_mph = 0.0f;
    const float revving = quiver_reach(s, p);
    s.revs = {RevsParams{}.idle_share, RevsParams{}.idle_share}; // idling
    CHECK(quiver_reach(s, p) < revving);
    CHECK(quiver_reach(s, p) > 0.0f);
    s.revs = {1.04f, 1.04f}; // past rated (the revs never are) shakes no more than rated
    CHECK(quiver_reach(s, p) == doctest::Approx(revving));
    s.revs = {0.0f, 1.0f};
    CHECK(quiver_reach(s, p) == doctest::Approx(0.0f)); // one engine fitted: only the first's
    s.engines = 2; // a twin with its first engine stopped: the running one's
    CHECK(quiver_reach(s, p) == doctest::Approx(revving));

    NeedleWag wag;
    PanelState flat = cruise();
    flat.speed_mph = p.full_mph;
    float most = 0.0f;
    for (std::uint32_t tick = 0; tick < 600; ++tick) {
        const PanelState shown = fly(wag, flat, tick, p);
        most = std::max(most, std::abs(shown.quiver_px[kSpeedo]));
        CHECK(std::abs(shown.quiver_px[kSpeedo]) <= 0.5f * p.quiver_px + 0.001f);
        PanelState again = flat;
        again.tick = tick;
        wag.apply(again, p, true);
        CHECK(again.quiver_px[kSpeedo] == shown.quiver_px[kSpeedo]);
    }
    CHECK(most > 0.35f * p.quiver_px); // it does shake
}

TEST_CASE("Needle wag: the sway is slow and smooth, never a shiver, and fades in with the revs") {
    const WagParams p;
    NeedleWag wag;
    PanelState flat = cruise();
    flat.speed_mph = p.full_mph;
    float last = fly(wag, flat, 0u, p).quiver_px[kSpeedo];
    float step = 0.0f;
    for (std::uint32_t tick = 1; tick < 1200; ++tick) {
        const float now = fly(wag, flat, tick, p).quiver_px[kSpeedo];
        step = std::max(step, std::abs(now - last));
        last = now;
    }
    // Flat out, a tip moves a fifth of a pixel a tick at most (the first quiver moved nearly one).
    CHECK(step < 0.2f);

    // Throttle from shut to open: the sway builds over about a second, not at once.
    NeedleWag slow;
    PanelState idle = cruise();
    idle.speed_mph = 0.0f;
    idle.revs = {RevsParams{}.idle_share, RevsParams{}.idle_share};
    fly(slow, idle, 0u, p);
    idle.revs = {1.0f, 1.0f};
    float peak = 0.0f;
    for (std::uint32_t tick = 1; tick <= 6; ++tick) {
        peak = std::max(peak, std::abs(fly(slow, idle, tick, p).quiver_px[kSpeedo]));
    }
    CHECK(peak < 0.5f * quiver_reach(idle, p)); // a tenth of a second in: well short of it
    float later = 0.0f;
    for (std::uint32_t tick = 7; tick <= 400; ++tick) {
        later = std::max(later, std::abs(fly(slow, idle, tick, p).quiver_px[kSpeedo]));
    }
    CHECK(later > 0.6f * quiver_reach(
                             idle, p)); // and it gets there (a random sway, so not always flat out)
}

TEST_CASE("Needle wag: none when turned off, on a glass panel or shot down") {
    NeedleWag wag;
    PanelState s = cruise();
    fly(wag, s, 0u);
    s.speed_mph = 250.0f;
    s.heading_deg = 200.0f;
    CHECK_FALSE(steady(fly(wag, s, 1u)));
    CHECK(steady(fly(wag, s, 2u, {}, false)));
    PanelState jet = s;
    jet.panel = PanelKind::Jet;
    CHECK(steady(fly(wag, jet, 3u)));
    PanelState starling = s;
    starling.panel = PanelKind::Starling;
    CHECK(steady(fly(wag, starling, 5u)));
    PanelState dead = s;
    dead.wrecked = true;
    CHECK(steady(fly(wag, dead, 4u)));
}

TEST_CASE("Needle wag: the slip ball slides out while the turn changes, then centres") {
    NeedleWag wag;
    PanelState s = cruise();
    fly(wag, s, 0u);
    float out = 0.0f;
    for (std::uint32_t tick = 1; tick <= 30; ++tick) { // rolling into a right turn
        s.turn_deg_s = 2.0f * static_cast<float>(tick);
        out = std::min(out, fly(wag, s, tick).ball_wag);
    }
    CHECK(out < -0.15f);
    float left = 0.0f;
    for (std::uint32_t tick = 31; tick <= 120; ++tick) { // holding it
        left = fly(wag, s, tick).ball_wag;
    }
    CHECK(std::abs(left) < 0.02f);
}

TEST_CASE("Needle wag: the sway is random, never a repeating wave, and each needle has its own") {
    const WagParams p;
    NeedleWag wag;
    PanelState flat = cruise();
    flat.speed_mph = p.full_mph;
    std::vector<float> speedo;
    int opposite = 0;
    for (std::uint32_t tick = 0; tick < 3000; ++tick) {
        const PanelState shown = fly(wag, flat, tick, p);
        speedo.push_back(shown.quiver_px[kSpeedo]);
        const float other = shown.quiver_px[kClimbs];
        opposite += (shown.quiver_px[kSpeedo] > 0.0f) != (other > 0.0f) ? 1 : 0;
    }
    // The peaks differ in height (a plain wave's don't), and there are plenty of them.
    std::vector<float> peaks;
    for (std::size_t i = 1; i + 1 < speedo.size(); ++i) {
        if (speedo[i] > speedo[i - 1] && speedo[i] >= speedo[i + 1] && speedo[i] > 0.0f) {
            peaks.push_back(speedo[i]);
        }
    }
    REQUIRE(peaks.size() >= 15);
    const auto [low, high] = std::minmax_element(peaks.begin(), peaks.end());
    CHECK(*high - *low > 0.15f * p.quiver_px);
    // Two needles sway apart: they point opposite ways a good share of the time.
    CHECK(opposite > 600);
    CHECK(opposite < 2400);
}

TEST_CASE("Needle wag: the altimeter's needles sway too, without lagging") {
    const WagParams p;
    NeedleWag wag;
    PanelState s = cruise();
    s.speed_mph = p.full_mph;
    constexpr auto kAlt = static_cast<std::size_t>(Gauge::Altimeter);
    float most = 0.0f;
    for (std::uint32_t tick = 0; tick < 1200; ++tick) {
        s.height_u = 100.0f + static_cast<float>(tick); // climbing fast: no lag on it
        const PanelState shown = fly(wag, s, tick, p);
        most = std::max(most, std::abs(shown.quiver_px[kAlt]));
        CHECK(shown.wag_deg[kAlt] == 0.0f);
        CHECK(std::abs(shown.quiver_px[kAlt]) <= 0.5f * p.quiver_px + 0.001f);
    }
    CHECK(most > 0.3f * p.quiver_px);
}
