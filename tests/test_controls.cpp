#include "core/controls.hpp"

#include <algorithm>
#include <string>
#include <utility>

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
    for (const DeadZone z : {DeadZone::None, DeadZone::Small, DeadZone::Medium, DeadZone::Large}) {
        for (const StickResponse s : {StickResponse::Curved, StickResponse::Straight}) {
            CHECK(shape_stick(0.05f, z, s) == 0.0f); // even None catches drift
            CHECK(shape_stick(1.0f, z, s) == doctest::Approx(1.0f));
            CHECK(shape_stick(-1.0f, z, s) == doctest::Approx(-1.0f));
        }
    }
    // None 8%, Small 15%, Medium 25%, Large 35% of the stick's travel (owner, 2026-12-11).
    constexpr StickResponse kStraight = StickResponse::Straight;
    CHECK(shape_stick(0.07f, DeadZone::None, kStraight) == 0.0f);
    CHECK(shape_stick(0.10f, DeadZone::None, kStraight) > 0.0f);
    CHECK(shape_stick(0.14f, DeadZone::Small, kStraight) == 0.0f);
    CHECK(shape_stick(0.17f, DeadZone::Small, kStraight) > 0.0f);
    CHECK(shape_stick(0.24f, DeadZone::Medium, kStraight) == 0.0f);
    CHECK(shape_stick(0.27f, DeadZone::Medium, kStraight) > 0.0f);
    CHECK(shape_stick(0.34f, DeadZone::Large, kStraight) == 0.0f);
    CHECK(shape_stick(0.37f, DeadZone::Large, kStraight) > 0.0f);
    CHECK(Settings{}.pad.dead_zone == DeadZone::Small); // the default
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

TEST_CASE("Twin stick: the left stick turns and throttles, the right stick dives and climbs "
          "(#399)") {
    PadSettings s;
    CHECK(s.layout == StickLayout::Classic); // the default
    s.layout = StickLayout::Twin;

    // Left stick forward opens the throttle; it no longer pitches.
    PadState pad;
    pad.left_x = -1.0f;
    pad.left_y = -1.0f; // forward
    InputCommand c = pad_command(pad, s);
    CHECK(c.turn == -kAxisFull);
    CHECK(c.throttle == kAxisFull);
    CHECK(c.pitch == 0);
    CHECK_FALSE(c.pitch_follows); // the pitch stick is centred: let go
    pad.left_y = 1.0f;            // back closes it
    CHECK(pad_command(pad, s).throttle == -kAxisFull);

    // The right stick forward dives, the nose following it; it no longer throttles.
    pad = PadState{};
    pad.right_y = -1.0f;
    c = pad_command(pad, s);
    CHECK(c.pitch == -kAxisFull);
    CHECK(c.pitch_follows);
    CHECK(c.throttle == 0);
    CHECK(c.turn == 0);
    s.invert = true; // Invert flips the pitch stick wherever it is
    CHECK(pad_command(pad, s).pitch == kAxisFull);

    // A full dive and a full turn together, each on its own stick.
    s.invert = false;
    pad.left_x = 1.0f;
    c = pad_command(pad, s);
    CHECK(c.turn == kAxisFull);
    CHECK(c.pitch == -kAxisFull);
}

TEST_CASE(
    "Both layouts: the dead zone and response shape turn and pitch; the throttle is straight") {
    for (const StickLayout layout : {StickLayout::Classic, StickLayout::Twin}) {
        PadSettings s;
        s.layout = layout;
        s.response = StickResponse::Curved;
        const bool twin = layout == StickLayout::Twin;
        PadState pad;
        pad.left_x = 0.6f;
        (twin ? pad.right_y : pad.left_y) = 0.6f;  // the pitch stick
        (twin ? pad.left_y : pad.right_y) = -0.6f; // the throttle stick, forward
        const InputCommand curved = pad_command(pad, s);
        s.response = StickResponse::Straight;
        const InputCommand straight = pad_command(pad, s);
        CHECK(curved.turn < straight.turn);
        CHECK(curved.pitch < straight.pitch);
        CHECK(curved.throttle == straight.throttle);
        CHECK(curved.throttle > 0);
        // Inside the dead zone each stick is let go.
        pad = PadState{};
        pad.left_x = 0.1f;
        pad.left_y = 0.1f;
        pad.right_y = 0.1f;
        const InputCommand rest = pad_command(pad, s);
        CHECK(rest.turn == 0);
        CHECK(rest.pitch == 0);
        CHECK(rest.throttle == 0);
    }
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

TEST_CASE("The target button's hold takes half a second, its tap acting before that (#472)") {
    constexpr float dt = 1.0f / 60.0f;
    HoldTimer t{.takes_s = kTargetHoldS};
    int fired_at = 0;
    for (int i = 1; i <= 60; ++i) {
        if (t.update(true, dt).hold) {
            CHECK(fired_at == 0); // once
            fired_at = i;
        }
        if (i == 15) {
            REQUIRE(t.share());
            CHECK(*t.share() == doctest::Approx(0.5f).epsilon(0.02));
        }
    }
    CHECK(fired_at == 30);
    CHECK_FALSE(t.update(false, dt).tap); // letting go after it does nothing more
    for (int i = 0; i < 28; ++i) {
        CHECK_FALSE(t.update(true, dt).hold);
    }
    CHECK(t.update(false, dt).tap);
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

TEST_CASE("Combined fire: either button fires both kinds, and off changes nothing (#444)") {
    for (const bool guns : {false, true}) {
        for (const bool cannons : {false, true}) {
            CAPTURE(guns);
            CAPTURE(cannons);
            InputCommand asked;
            asked.guns = guns;
            asked.cannons = cannons;
            asked.heavy = true;
            asked.turn = 60;
            CHECK(combine_fire(asked, false) == asked);
            const InputCommand on = combine_fire(asked, true);
            CHECK(on.guns == (guns || cannons));
            CHECK(on.cannons == (guns || cannons));
            // Nothing else: the bombs and the stick stay as asked.
            InputCommand rest = on;
            rest.guns = guns;
            rest.cannons = cannons;
            CHECK(rest == asked);
        }
    }
    // The whole way: a key or a pad's trigger alone fires every gun of a plane with both kinds.
    const std::size_t all = fired(PlaneId::Spitfire5b, true, true);
    REQUIRE(all > fired(PlaneId::Spitfire5b, true, false));
    REQUIRE(all > fired(PlaneId::Spitfire5b, false, true));
    for (const PadButton b : {PadButton::RightShoulder, PadButton::RightTrigger}) {
        PadState pad;
        pad.press(b);
        const InputCommand c =
            combine_fire(merge_commands(InputCommand{}, pad_command(pad, PadSettings{})), true);
        CHECK(fired(PlaneId::Spitfire5b, c.guns, c.cannons) == all);
    }
}

TEST_CASE("The pad's options are saved and read back") {
    Settings s;
    s.pad.invert = true;
    s.pad.dead_zone = DeadZone::Large;
    s.pad.response = StickResponse::Straight;
    s.pad.layout = StickLayout::Twin;
    Settings read;
    std::string errors;
    CHECK(from_settings(to_settings(s), read, errors));
    CHECK(read.pad == s.pad);
    // The stick layout (#399): its words, and a file from before it reads Classic.
    CHECK(to_settings(s).find("pad_layout = twin\n") != std::string::npos);
    CHECK(to_settings(Settings{}).find("pad_layout = classic\n") != std::string::npos);
    Settings old;
    CHECK(from_settings("pad_invert = on\n", old, errors));
    CHECK(old.pad.layout == StickLayout::Classic);
    Settings twin;
    CHECK(from_settings("pad_layout = twin\n", twin, errors));
    CHECK(twin.pad.layout == StickLayout::Twin);
    Settings bad;
    CHECK_FALSE(from_settings("pad_layout = sideways\n", bad, errors));
    CHECK(bad.pad.layout == StickLayout::Classic);
    errors.clear();
    for (const DeadZone z : {DeadZone::None, DeadZone::Small, DeadZone::Medium, DeadZone::Large}) {
        s.pad.dead_zone = z;
        Settings again;
        CHECK(from_settings(to_settings(s), again, errors));
        CHECK(again.pad.dead_zone == z);
    }
    // The words: a saved one keeps its name at the new sizes (owner, 2026-12-11).
    CHECK(to_settings(Settings{}).find("pad_dead_zone = small\n") != std::string::npos);
    for (const auto& [word, zone] :
         {std::pair{"none", DeadZone::None}, std::pair{"small", DeadZone::Small},
          std::pair{"medium", DeadZone::Medium}, std::pair{"large", DeadZone::Large}}) {
        Settings w;
        CHECK(from_settings(std::string("pad_dead_zone = ") + word + "\n", w, errors));
        CHECK(w.pad.dead_zone == zone);
    }
}

TEST_CASE("One pad button an action: binding takes it from where it was, and X clears") {
    PadSettings pad;
    CHECK(pad_button_of(pad, Action::Guns) == PadButton::RightShoulder);
    CHECK(bind_pad(pad, Action::Guns, PadButton::X));
    CHECK(pad_button_of(pad, Action::Guns) == PadButton::X);
    CHECK_FALSE(pad_button_of(pad, Action::Heavy)); // it had X
    CHECK_FALSE(bind_pad(pad, Action::Guns, PadButton::Start));
    CHECK_FALSE(bind_pad(pad, Action::Dive, PadButton::A)); // the stick's
    CHECK(pad_button_of(pad, Action::Guns) == PadButton::X);
    clear_pad(pad, Action::Guns);
    CHECK_FALSE(pad_button_of(pad, Action::Guns));
}

TEST_CASE("Your pad is the remembered one, else the first; the first of two of a name") {
    const std::vector<std::string> pads{"DualSense", "Xbox", "Xbox"};
    CHECK(your_pad(pads, "Xbox") == 1);
    CHECK(your_pad(pads, "Steam Controller") == 0); // away: the first stands in
    CHECK(your_pad(pads, "") == 0);
    CHECK(your_pad({}, "Xbox") == 0);
}

TEST_CASE("The pad counts as touched on a press or a pushed stick, not on a resting one") {
    PadState pad;
    pad.left_x = 0.2f;
    CHECK_FALSE(pad_touched(pad, 0u));
    CHECK(pad_touched(pad, 1u));
    pad.left_y = -0.9f;
    CHECK(pad_touched(pad, 0u));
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
