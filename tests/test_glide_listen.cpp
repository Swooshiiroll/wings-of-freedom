#include "core/glide_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/iso.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using K = GlideAction::Kind;

struct GlideRig {
    Rules rules;
    SoundParams p;
    std::vector<Body> bodies;
    GlideListen listen;
    std::vector<GlideAction> out;
    HearMode mode = HearMode::Arcade;
    std::uint32_t tick = 100;
    bool wind = true;
    bool prop = true;
    int falls = 8;
    int room = 40;
    bool waiting = false; // an engine wants one

    GlideRig() { bodies.push_back(plane(PlaneId::Spitfire9, 0.0f)); }
    static Body plane(PlaneId type, float x) {
        Body b;
        b.type = static_cast<std::uint8_t>(type);
        b.x = x;
        b.z = 100.0f;
        b.speed_u_s = 128.2f; // 200 mph
        b.heading_deg = 0.0f;
        return b;
    }
    const std::vector<GlideAction>& frame(int eye = 0) {
        ++tick;
        out.clear();
        const Body& b = bodies[static_cast<std::size_t>(eye)];
        Listener l;
        l.you = 0;
        l.eye = eye;
        l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        l.mode = mode;
        listen.plan(bodies, rules, l, p, tick, wind, prop, falls, room, waiting, out);
        return out;
    }
    [[nodiscard]] const GlideAction* of(int slot, K kind = K::Start) const {
        const auto it = std::find_if(out.begin(), out.end(), [&](const GlideAction& a) {
            return a.slot == slot && a.kind == kind;
        });
        return it != out.end() ? &*it : nullptr;
    }
};

void starve(Body& b) {
    b.fuel = 0.0f;
    b.engine_on = false;
    b.damage.stopped = EngineStop::OutOfFuel;
}
void shoot_out(Body& b) {
    b.damage.engine = 0.0f;
    b.engine_on = false;
    b.damage.stopped = EngineStop::ShotOut;
}

} // namespace

TEST_CASE("Gliding: out of fuel or with a ruptured tank the propeller turns in the wind; shot out "
          "or burnt "
          "out there's only the wind") {
    for (const EngineStop stop : {EngineStop::OutOfFuel, EngineStop::TankRuptured,
                                  EngineStop::ShotOut, EngineStop::BurnedOut}) {
        CAPTURE(static_cast<int>(stop));
        GlideRig g;
        CHECK(g.frame().empty()); // its engine runs: neither
        const bool fuel = stop == EngineStop::OutOfFuel || stop == EngineStop::TankRuptured;
        if (fuel) {
            starve(g.bodies[0]);
        } else {
            shoot_out(g.bodies[0]);
        }
        g.frame();
        REQUIRE(g.of(kGlideWind) != nullptr);
        CHECK_FALSE(g.of(kGlideWind)->prop);
        CHECK((g.of(kGlideProp) != nullptr) == fuel);
        CHECK(g.listen.playing() == (fuel ? 2 : 1));
        // Landed, both go.
        g.bodies[0].outcome = Outcome::ReturnedHome;
        g.frame();
        CHECK(g.listen.playing() == 0);
    }
    // A twin with one engine left has no glide; with both dry, or one shot out and one dry, a
    // propeller still turns.
    GlideRig twin;
    twin.bodies[0] = GlideRig::plane(PlaneId::Bf110C, 0.0f);
    twin.bodies[0].damage.engines = 2;
    twin.bodies[0].damage.engine2 = 40.0f;
    twin.bodies[0].damage.engine = 0.0f;
    CHECK(twin.frame().empty());
    starve(twin.bodies[0]);
    twin.frame();
    CHECK(twin.of(kGlideProp) != nullptr);
    // The jet has none.
    GlideRig jet;
    jet.bodies[0] = GlideRig::plane(PlaneId::F22A, 0.0f);
    starve(jet.bodies[0]);
    jet.frame();
    CHECK(jet.of(kGlideWind) != nullptr);
    CHECK(jet.of(kGlideProp) == nullptr);
}

TEST_CASE("The wind and the propeller follow the airspeed, a blade at a time") {
    const SoundParams p;
    const float mph = PlaneScale{}.u_per_mph;
    const VoiceParams slow = wind_heard(100.0f * mph, mph, p);
    const VoiceParams fast = wind_heard(400.0f * mph, mph, p);
    CHECK(fast.gain == doctest::Approx(1.2f).epsilon(0.001)); // held there
    CHECK(wind_heard(200.0f * mph, mph, p).gain == doctest::Approx(2.8284f * slow.gain));
    CHECK(fast.pitch > slow.pitch);
    CHECK(wind_heard(0.0f, mph, p).gain == 0.0f);
    // Three blades at 130 rpm: six and a half a second, the recipe's own.
    CHECK(prop_heard(200.0f * mph, 3, mph, p).rpm == doctest::Approx(1.0f));
    CHECK(prop_heard(200.0f * mph, 4, mph, p).rpm == doctest::Approx(4.0f / 3.0f));
    CHECK(prop_heard(100.0f * mph, 3, mph, p).rpm == doctest::Approx(0.5f));
    CHECK(prop_heard(100.0f * mph, 3, mph, p).gain < prop_heard(200.0f * mph, 3, mph, p).gain);
}

TEST_CASE("In SIMULATION an open cockpit lets in more of the wind than a closed one; ARCADE is "
          "open air") {
    const auto wind = [](PlaneId plane, HearMode mode) {
        GlideRig g;
        g.mode = mode;
        g.bodies[0] = GlideRig::plane(plane, 0.0f);
        shoot_out(g.bodies[0]);
        g.frame();
        REQUIRE(g.of(kGlideWind) != nullptr);
        return g.of(kGlideWind)->params;
    };
    const VoiceParams closed = wind(PlaneId::Spitfire9, HearMode::Simulation);
    const VoiceParams open = wind(PlaneId::Gladiator1, HearMode::Simulation); // (a canopy: closed)
    const VoiceParams fury = wind(PlaneId::Fury1, HearMode::Simulation);
    CHECK(open.gain == closed.gain);
    CHECK(fury.gain > closed.gain);
    CHECK(fury.muffle_hz > closed.muffle_hz);
    const VoiceParams arcade = wind(PlaneId::Spitfire9, HearMode::Arcade);
    // ARCADE in open air, at your engine's own bed level there.
    CHECK(arcade.gain == doctest::Approx(0.4f * 0.45f));
    CHECK(closed.gain == doctest::Approx(0.5f * 0.45f));
    CHECK(arcade.muffle_hz >= kOpenHz);
}

TEST_CASE(
    "Falling: with the engine dead there's only the wind, yours from the camera and the others' by "
    "distance; with a good one, none") {
    GlideRig g;
    shoot_out(g.bodies[0]);
    g.bodies[0].damage.going_down = true;
    g.mode = HearMode::Simulation;
    g.frame();
    REQUIRE(g.of(kGlideWind) != nullptr);
    CHECK(g.of(kGlideWind)->params.muffle_hz >= kOpenHz); // the camera: open air
    CHECK(g.of(kGlideProp) == nullptr);
    // A good engine howls instead (core/engine_listen.hpp).
    GlideRig howl;
    howl.bodies[0].engine_on = false;
    howl.bodies[0].damage.going_down = true;
    CHECK(howl.frame().empty());
    // Others: those falling with none, the nearest first, as many as there's room for.
    GlideRig many;
    for (int k = 0; k < 5; ++k) {
        many.bodies.push_back(
            GlideRig::plane(PlaneId::Bf109E3, 200.0f + 300.0f * static_cast<float>(k)));
        Body& b = many.bodies.back();
        shoot_out(b);
        b.damage.going_down = k != 1; // (the second only glides: not heard)
    }
    many.falls = 3;
    many.frame();
    CHECK(many.listen.playing() == 3);
    const float near = many.of(2)->params.gain;
    CHECK(near > many.of(3)->params.gain);
    CHECK(many.of(2)->params.pan > 0.0f);
    many.falls = 0; // the engines have every place
    many.frame();
    CHECK(many.listen.playing() == 0);
    // One hits the ground: its wind stops there.
    many.falls = 3;
    many.frame();
    many.bodies[1].outcome = Outcome::ShotDown;
    many.frame();
    CHECK(std::count_if(many.out.begin(), many.out.end(),
                        [](const GlideAction& a) { return a.kind == K::Stop; }) == 1);
    // Watching a teammate glide: the wind over theirs, from the camera.
    GlideRig watch;
    watch.bodies.push_back(GlideRig::plane(PlaneId::Spitfire9, 100.0f));
    starve(watch.bodies[1]);
    watch.bodies[0].outcome = Outcome::Crashed;
    watch.frame(1);
    CHECK(watch.of(kGlideWind) != nullptr);
    CHECK(watch.of(kGlideProp) == nullptr); // yours alone
}

TEST_CASE("Each volume at 0 starts none of its own; a voice dropped comes back once there's room") {
    GlideRig g;
    starve(g.bodies[0]);
    g.wind = false;
    g.frame();
    CHECK(g.of(kGlideWind) == nullptr);
    CHECK(g.of(kGlideProp) != nullptr);
    g.wind = true;
    g.prop = false;
    g.frame();
    CHECK(g.of(kGlideWind) != nullptr);
    CHECK(g.of(kGlideProp, K::Stop) != nullptr);
    g.listen.dropped(kGlideWind);
    CHECK(g.listen.playing() == 0);
    g.frame();
    CHECK(g.out.empty()); // not at once
    g.tick += kBackAgainTicks;
    g.room = 0;
    g.frame();
    CHECK(g.out.empty()); // nor with no room
    g.room = 1;
    g.frame();
    CHECK(g.of(kGlideWind) != nullptr);
    g.out.clear();
    g.listen.stop_all(g.out);
    CHECK(g.out.size() == 1);
    CHECK(g.listen.playing() == 0);
}

TEST_CASE("The winds dropped come back after the engines, one a tick") {
    GlideRig g;
    starve(g.bodies[0]);
    g.frame();
    REQUIRE(g.listen.playing() == 2);
    g.listen.dropped(kGlideWind);
    g.listen.dropped(kGlideProp);
    g.tick += kBackAgainTicks;
    g.waiting = true; // an engine wants the room
    g.frame();
    CHECK(g.out.empty());
    g.waiting = false;
    g.frame();
    CHECK(g.out.size() == 1);
    CHECK(g.of(kGlideWind) != nullptr);
    g.frame();
    CHECK(g.of(kGlideProp) != nullptr);
    CHECK(g.listen.playing() == 2);
}
