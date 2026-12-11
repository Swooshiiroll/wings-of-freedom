#include "core/controls.hpp"

#include <algorithm>

#include "core/targeting.hpp"
#include "core/weapons.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// The rounds each button fires from a plane in one tick.
std::size_t fired(PlaneId id, bool guns, bool cannons) {
    const Rules r;
    World w;
    w.bodies.push_back(new_plane(r, id, 1000.0f, 1000.0f, 0.0f));
    InputCommand c;
    c.guns = guns;
    c.cannons = cannons;
    fire_weapons(w, 0, c, r);
    return w.rounds.size();
}

} // namespace

TEST_CASE("A stick inside its dead zone is let go, and full travel is full either way") {
    for (const DeadZone z : {DeadZone::Small, DeadZone::Medium, DeadZone::Large}) {
        for (const StickResponse s : {StickResponse::Curved, StickResponse::Straight}) {
            CHECK(shape_stick(0.05f, z, s) == 0.0f);
            CHECK(shape_stick(1.0f, z, s) == doctest::Approx(1.0f));
            CHECK(shape_stick(-1.0f, z, s) == doctest::Approx(-1.0f));
        }
    }
    CHECK(shape_stick(0.2f, DeadZone::Medium, StickResponse::Straight) > 0.0f);
    CHECK(shape_stick(0.2f, DeadZone::Large, StickResponse::Straight) == 0.0f);
}

TEST_CASE("Curved is gentler than straight near the middle") {
    CHECK(shape_stick(0.5f, DeadZone::Medium, StickResponse::Curved) <
          shape_stick(0.5f, DeadZone::Medium, StickResponse::Straight));
}

TEST_CASE("Stick forward dives, inverted climbs, and the right stick works the throttle") {
    PadState pad;
    pad.left_x = 1.0f;
    pad.left_y = -1.0f; // forward
    pad.right_y = -1.0f;
    PadSettings s;
    InputCommand c = pad_command(pad, s);
    CHECK(c.turn == kAxisFull);
    CHECK(c.pitch == -kAxisFull);
    CHECK(c.throttle == kAxisFull);
    s.invert = true;
    c = pad_command(pad, s);
    CHECK(c.pitch == kAxisFull);
    CHECK(c.turn == kAxisFull);
}

TEST_CASE("The pad's buttons: RB guns, RT cannons, X heavy, LB maneuver") {
    PadState pad;
    pad.press(PadButton::RightShoulder);
    pad.press(PadButton::RightTrigger);
    pad.press(PadButton::X);
    pad.press(PadButton::LeftShoulder);
    const InputCommand c = pad_command(pad, PadSettings{});
    CHECK(c.guns);
    CHECK(c.cannons);
    CHECK(c.heavy);
    CHECK(c.tight);
    CHECK_FALSE(pad_command(PadState{}, PadSettings{}).guns);
}

TEST_CASE("Keys and pad together: the stronger axis and either button") {
    InputCommand keys;
    keys.turn = -127;
    keys.guns = true;
    InputCommand pad;
    pad.turn = 60;
    pad.pitch = 40;
    pad.cannons = true;
    const InputCommand c = merge_commands(keys, pad);
    CHECK(c.turn == -127);
    CHECK(c.pitch == 40);
    CHECK(c.guns);
    CHECK(c.cannons);
}

TEST_CASE("A tap acts on release; a hold acts once at 1 s and its release does nothing") {
    constexpr float dt = 1.0f / 60.0f;
    HoldTimer t;
    for (int i = 0; i < 10; ++i) {
        const auto r = t.update(true, dt);
        CHECK_FALSE((r.tap || r.hold));
    }
    CHECK_FALSE(t.share()); // too soon to show
    CHECK(t.update(false, dt).tap);

    int holds = 0;
    for (int i = 0; i < 90; ++i) {
        holds += t.update(true, dt).hold ? 1 : 0;
        if (i == 29) {
            REQUIRE(t.share());
            CHECK(*t.share() == doctest::Approx(0.5f).epsilon(0.02));
        }
        if (i == 59) {
            CHECK(holds == 1); // at one second, not after
        }
    }
    CHECK(holds == 1);
    CHECK_FALSE(t.share());
    CHECK_FALSE(t.update(false, dt).tap);
}

TEST_CASE("A plane with both kinds fires each from its own button; one kind fires from either") {
    CHECK(fired(PlaneId::P26A, true, false) > 0); // machine guns only
    CHECK(fired(PlaneId::P26A, false, true) == fired(PlaneId::P26A, true, false));
    CHECK(fired(PlaneId::Hurricane2c, true, false) > 0); // cannons only
    CHECK(fired(PlaneId::Hurricane2c, true, false) == fired(PlaneId::Hurricane2c, false, true));
    const std::size_t mg = fired(PlaneId::Spitfire5b, true, false);
    const std::size_t cannon = fired(PlaneId::Spitfire5b, false, true);
    CHECK(mg > 0);
    CHECK(cannon > 0);
    CHECK(fired(PlaneId::Spitfire5b, true, true) == mg + cannon);
    CHECK(fired(PlaneId::Spitfire5b, false, false) == 0);
}

TEST_CASE("Auto-targeting cycles only with the targeting aid on") {
    Settings s;
    CHECK(cycle_auto_targeting(s).text == "AUTO-TARGETING: slight");
    CHECK(s.auto_targeting == AutoTargeting::Slight);
    CHECK_FALSE(toggle_targeting_aid(s).refused);
    CHECK_FALSE(s.targeting);
    const SettingNotice n = cycle_auto_targeting(s);
    CHECK(n.refused);
    CHECK(n.text == "TARGETING AID OFF");
    CHECK(s.auto_targeting == AutoTargeting::Slight);
}

TEST_CASE("The pad's options are saved and read back") {
    Settings s;
    s.pad = {true, DeadZone::Large, StickResponse::Straight};
    Settings read;
    std::string errors;
    CHECK(from_settings(to_settings(s), read, errors));
    CHECK(read.pad == s.pad);
}

TEST_CASE("The pad's stick sets where the nose goes; a stronger key moves it as ever") {
    PadState pad;
    pad.left_y = -0.5f; // half forward
    const InputCommand stick = pad_command(pad, PadSettings{});
    CHECK(stick.pitch < 0);
    CHECK(stick.pitch_follows);
    CHECK_FALSE(pad_command(PadState{}, PadSettings{}).pitch_follows); // let go: auto-leveling's
    InputCommand keys;
    CHECK(merge_commands(keys, stick).pitch_follows);
    keys.pitch = kAxisFull; // a held key wins, and moves the nose at its rate
    const InputCommand both = merge_commands(keys, stick);
    CHECK(both.pitch == kAxisFull);
    CHECK_FALSE(both.pitch_follows);
}
