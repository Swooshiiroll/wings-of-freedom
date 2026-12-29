#include "core/secret.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "core/camera.hpp"
#include "core/hangar.hpp"
#include "core/hitbox.hpp"
#include "core/menu.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"
#include "core/score.hpp"
#include "core/settings.hpp"
#include "core/tuning.hpp"
#include "core/upgrades.hpp"
#include "core/view_xf.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// How many times typing `text` completes the code.
int typed(std::string_view text) {
    CodeEntry entry;
    int times = 0;
    for (const char c : text) {
        times += code_feed(entry, c) ? 1 : 0;
    }
    return times;
}

int typed_xwing(std::string_view text) {
    CodeEntry entry;
    int times = 0;
    for (const char c : text) {
        times += code_feed_xwing(entry, c) ? 1 : 0;
    }
    return times;
}

} // namespace

TEST_CASE("RAPTOR, in either case, completes the code; a wrong letter starts over") {
    CHECK(typed("RAPTOR") == 1);
    CHECK(typed("raptor") == 1);
    CHECK(typed("RaPtOr") == 1);
    CHECK(typed("RRAPTOR") == 1);
    CHECK(typed("RAPTRAPTOR") == 1);
    CHECK(typed("XXRAPTORXXRAPTOR") == 2);
    CHECK(typed("RAPTXOR") == 0);
    CHECK(typed("RAPTO") == 0);
    CHECK(typed("APTOR") == 0);
}

TEST_CASE("STARFIGHTER, in either case, completes its code; the codes don't unlock each other") {
    CHECK(typed_xwing("STARFIGHTER") == 1);
    CHECK(typed_xwing("starfighter") == 1);
    CHECK(typed_xwing("StArFiGhTeR") == 1);
    CHECK(typed_xwing("SSTARFIGHTER") == 1);
    CHECK(typed_xwing("STASTARFIGHTER") == 1);
    CHECK(typed_xwing("STARFIGHTERSTARFIGHTER") == 2);
    CHECK(typed_xwing("STARFIGHTE") == 0);
    CHECK(typed_xwing("TARFIGHTER") == 0);
    CHECK(typed_xwing("XWING") == 0);
    CHECK(typed("STARFIGHTER") == 0);
    CHECK(typed_xwing("RAPTOR") == 0);
}

TEST_CASE("The secret planes are outside both trees, so no enemy flies them") {
    for (const PlaneId secret : kSecretPlanes) {
        const PlaneType& t = plane_type(secret);
        CAPTURE(std::string(t.id));
        CHECK(t.secret);
        CHECK(t.nation == Nation::US);
    }
    for (const Nation n : kRosterNations) {
        for (const PlaneId id : fighter_line(n)) {
            CHECK_FALSE(plane_type(id).secret);
        }
    }
    PlaneId found{};
    CHECK(find_plane("f22", found));
    CHECK(found == PlaneId::F22A);
    CHECK(find_plane("xwing", found));
    CHECK(found == PlaneId::XWing);
    CHECK(std::string(model_name(PlaneId::XWing)) == "XF-77 Starling");
    CHECK(std::string(plane_type(PlaneId::XWing).name) == "XF-77 Starling");
}

TEST_CASE("The F-22: 65,000 ft, a jet's thrust, twice the HP, one cannon, no bombs") {
    const Rules rules;
    const PlaneRules& f22 = rules.planes[static_cast<std::size_t>(PlaneId::F22A)];
    const PlaneRules& p26 = rules.planes[static_cast<std::size_t>(PlaneId::P26A)];
    CHECK(f22.flight.ceiling_u == doctest::Approx(1300.0f));
    CHECK(p26.flight.ceiling_u == doctest::Approx(548.0f)); // its own 27,400 ft (#259)
    // The same thrust standing still as at half and full speed.
    const float top = f22.flight.max_level_u_s;
    CHECK(thrust(f22.aero, 10.0f, 1.0f) == doctest::Approx(thrust(f22.aero, top * 0.5f, 1.0f)));
    CHECK(thrust(f22.aero, top, 1.0f) == doctest::Approx(thrust(f22.aero, top * 0.5f, 1.0f)));
    CHECK(f22.damage.engines == 2);
    CHECK(f22.damage.engines_inboard);
    CHECK_FALSE(rules.planes[static_cast<std::size_t>(PlaneId::He111B2)].damage.engines_inboard);
    CHECK(f22.damage.engine_hp == doctest::Approx(p26.damage.engine_hp * 2.0f));
    CHECK(f22.damage.wing_hp == doctest::Approx(p26.damage.wing_hp * 2.0f));
    CHECK(f22.damage.fuselage_hp == doctest::Approx(p26.damage.fuselage_hp * 2.0f));
    CHECK(f22.damage.tail_hp == doctest::Approx(p26.damage.tail_hp * 2.0f));
    REQUIRE(f22.gun_count == 1);
    CHECK(f22.guns[0].calibre == Calibre::Cannon20);
    CHECK(f22.bombs == 0);
}

TEST_CASE(
    "The XF-77 Starling: 65,000 ft, jet's thrust, wing-pair engines, four L-7 laser cannons") {
    const Rules rules;
    const PlaneRules& x = rules.planes[static_cast<std::size_t>(PlaneId::XWing)];
    const PlaneRules& p26 = rules.planes[static_cast<std::size_t>(PlaneId::P26A)];
    CHECK(plane_type(PlaneId::XWing).top_mph == doctest::Approx(652.0f));
    CHECK(x.flight.ceiling_u == doctest::Approx(1300.0f));
    CHECK(plane_type(PlaneId::XWing).size == doctest::Approx(1.25f));
    // Constant thrust, as the F-22's: same at rest, half and full speed.
    const float top = x.flight.max_level_u_s;
    CHECK(thrust(x.aero, 10.0f, 1.0f) == doctest::Approx(thrust(x.aero, top * 0.5f, 1.0f)));
    CHECK(thrust(x.aero, top, 1.0f) == doctest::Approx(thrust(x.aero, top * 0.5f, 1.0f)));
    // Four engines grouped in two wing pairs: one engine node each side, out on the wing.
    CHECK(x.damage.engines == 2);
    CHECK_FALSE(x.damage.engines_inboard);
    CHECK(wing_shape(ModelId::XWing).engine_out > 0.0f);
    CHECK(x.damage.engine_hp == doctest::Approx(60.0f));
    CHECK(x.damage.wing_hp == doctest::Approx(60.0f));
    CHECK(x.damage.fuselage_hp == doctest::Approx(100.0f));
    CHECK(x.damage.tail_hp == doctest::Approx(50.0f));
    CHECK(2.0f * x.damage.engine_hp + 2.0f * x.damage.wing_hp + x.damage.fuselage_hp +
              x.damage.tail_hp >
          p26.damage.engine_hp + 2.0f * p26.damage.wing_hp + p26.damage.fuselage_hp +
              p26.damage.tail_hp);
    // Four L-7s, one at each S-foil tip: upper and lower on either side, a laser bolt a shot,
    // 1,000 rounds a minute each and 200 rounds apiece (800 in all).
    REQUIRE(x.gun_count == 4);
    constexpr std::array<float, 4> kSide{-14.4f, 14.4f, -14.4f, 14.4f};
    constexpr std::array<float, 4> kHeight{2.70f, 2.70f, -2.70f, -2.70f};
    for (int g = 0; g < x.gun_count; ++g) {
        const GunSpec& gun = x.guns[static_cast<std::size_t>(g)];
        CAPTURE(g);
        CHECK(gun.calibre == Calibre::Cannon20);
        CHECK(gun.rpm == doctest::Approx(1000.0f));
        CHECK(gun.rounds == 200);
        CHECK(gun.barrels == 1);
        CHECK(gun.mount == Mount::Fixed);
        CHECK(gun.type == GunType::XWingLaser);
        CHECK(gun.tracer);
        CHECK(gun.side_u == doctest::Approx(kSide[static_cast<std::size_t>(g)]));
        CHECK(gun.height_u == doctest::Approx(kHeight[static_cast<std::size_t>(g)]));
    }
    CHECK(x.bombs == 0);
    const Body b = new_plane(rules, PlaneId::XWing, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(b, plane_of(rules, b), Calibre::Cannon20) == 800);
}

TEST_CASE("It takes no fits") {
    const Rules r;
    Outfit all;
    all.step.fill(2);
    for (const PlaneId secret : kSecretPlanes) {
        CAPTURE(std::string(plane_type(secret).id));
        const PlaneRules bare = fit_plane(secret, Outfit{}, r.flight, r.damage, r.scale, r.upgrade);
        const PlaneRules asked = fit_plane(secret, all, r.flight, r.damage, r.scale, r.upgrade);
        for (int p = 0; p < kFitParts; ++p) {
            CHECK(ladder_steps(secret, static_cast<FitPart>(p)) == 1);
        }
        CHECK(bare == asked);
    }
}

TEST_CASE("The rotary cannon keeps its 6,000 rounds a minute, more than one a tick") {
    const Rules rules;
    World w;
    w.bodies.push_back(new_plane(rules, PlaneId::F22A, 1000.0f, 1000.0f, 0.0f));
    std::array<InputCommand, 1> commands{};
    commands[0].guns = true;
    const int rounds = plane_of(rules, w.bodies[0]).guns[0].rounds;
    for (int i = 0; i < kTicksPerSecond; ++i) {
        step(w, commands, rules);
    }
    const int fired = rounds - w.bodies[0].loadout.guns[0].rounds;
    CHECK(fired >= 99);
    CHECK(fired <= 101);
}

TEST_CASE("Its engines sit side by side in the body: hit along it or from a side, and losing one") {
    const Rules rules;
    Body b = new_plane(rules, PlaneId::F22A, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(rules, b).damage;
    Rng rng(5);
    std::array<int, kParts> astern{};
    for (int i = 0; i < 20000; ++i) {
        ++astern[static_cast<std::size_t>(
            strike_part(b, {Zone::Body, false}, HitFrom::Behind, d, rng))];
    }
    CHECK(astern[static_cast<std::size_t>(Part::Engine)] > 1000);
    CHECK(astern[static_cast<std::size_t>(Part::Engine2)] > 1000);
    CHECK(strike_part(b, {Zone::Nose, false}, HitFrom::Left, d, rng) == Part::Engine);
    CHECK(strike_part(b, {Zone::Nose, true}, HitFrom::Right, d, rng) == Part::Engine2);

    apply_hit(b, Part::Engine, d.engine_hp, d);
    CHECK(b.engine_on);
    CHECK(handling_of(b, d).top_speed_share == doctest::Approx(std::cbrt(0.5f)).epsilon(0.01));
    apply_hit(b, Part::Engine2, d.engine_hp, d);
    CHECK_FALSE(b.engine_on);
}

TEST_CASE("Kills in it count, but earn no points") {
    const Rules rules;
    RunScore s;
    s.earns = false;
    score_kill(s, Role::Fighter, rules.score);
    score_kill(s, Role::Bomber, rules.score);
    score_gun(s, true, rules.score);
    CHECK(s.points == 0);
    CHECK(s.chain == 0);
    CHECK(s.fighters == 1);
    CHECK(s.bombers == 1);
    CHECK(s.guns == 1);
}

TEST_CASE("The plane screen shows its rows only when told to, and picks each without saving") {
    const Prices prices;
    NationProgress n;
    Hangar h = open_hangar(n);
    hangar_point(h, kHangarSecret);
    CHECK(h.row != kHangarSecret); // not there yet
    hangar_point(h, kHangarSecret + 1);
    CHECK(h.row != kHangarSecret + 1);

    hangar_secret(h, PlaneId::F22A, true, false);
    hangar_secret(h, PlaneId::XWing, true, false);
    CHECK(h.row == 0); // it just appears
    // Down from the third plane: the F-22A, the XF-77 Starling, then Fly.
    hangar_point(h, 2);
    hangar_move(h, 1);
    CHECK(h.row == kHangarSecret);
    CHECK(shown_secret(h) == PlaneId::F22A);
    hangar_move(h, 1);
    CHECK(h.row == kHangarSecret + 1);
    CHECK(shown_secret(h) == PlaneId::XWing);
    hangar_side(h, 1);
    CHECK(h.row == kHangarSecret + 1); // no upgrades to go over to
    const NationProgress before = n;
    CHECK(hangar_select(h, n, prices) == HangarAction::None);
    CHECK(n == before);
    CHECK(chosen_secret(h) == PlaneId::XWing);
    CHECK_FALSE(h.secret_flying[0]);
    CHECK(h.secret_flying[1]);
    CHECK(h.row == kHangarFly);

    // Choosing the F-22A instead takes the XF-77 Starling's place.
    hangar_point(h, kHangarSecret);
    CHECK(hangar_select(h, n, prices) == HangarAction::None);
    CHECK(chosen_secret(h) == PlaneId::F22A);
    CHECK_FALSE(h.secret_flying[1]);
    CHECK(h.row == kHangarFly);

    // Showing the chosen secret again (as a second code's unlock does) doesn't pull the cursor
    // off the row the player is on.
    hangar_point(h, 0);
    hangar_secret(h, PlaneId::F22A, true, true);
    CHECK(chosen_secret(h) == PlaneId::F22A);
    CHECK(h.row == 0);

    // It opens on it, and choosing another plane takes its place.
    Hangar again = open_hangar(n);
    hangar_secret(again, PlaneId::F22A, true, true);
    CHECK(again.row == kHangarSecret);
    hangar_point(again, 0);
    (void)hangar_select(again, n, prices);
    CHECK_FALSE(chosen_secret(again));

    // Reset progress leaves both rows and the chosen one.
    hangar_secret(h, PlaneId::XWing, true, true);
    hangar_point(h, kHangarReset);
    (void)hangar_select(h, n, prices);
    CHECK(hangar_select(h, n, prices) == HangarAction::Changed);
    CHECK(h.secret_shown[0]);
    CHECK(h.secret_shown[1]);
    CHECK(chosen_secret(h) == PlaneId::XWing);
}

TEST_CASE("With only one secret row shown, it sits directly under the page's planes") {
    const Prices prices;
    NationProgress n;
    Hangar h = open_hangar(n);
    hangar_secret(h, PlaneId::XWing, true, false); // the F-22A still locked
    CHECK(h.secret_shown[0] == false);
    CHECK(h.secret_shown[1]);
    hangar_point(h, 2);
    hangar_move(h, 1);
    CHECK(h.row == kHangarSecret + 1); // directly under the last plane, no F-22A gap
    CHECK(shown_secret(h) == PlaneId::XWing);
    hangar_move(h, 1);
    CHECK(h.row == kHangarFly);

    // Unlocking the F-22A inserts its row before the XF-77 Starling's; the page's planes and the
    // buttons stay in order and both rows are reachable.
    hangar_secret(h, PlaneId::F22A, true, false);
    hangar_point(h, 2);
    hangar_move(h, 1);
    CHECK(h.row == kHangarSecret);
    CHECK(shown_secret(h) == PlaneId::F22A);
    hangar_move(h, 1);
    CHECK(h.row == kHangarSecret + 1);
    CHECK(shown_secret(h) == PlaneId::XWing);
    hangar_move(h, 1);
    CHECK(h.row == kHangarFly);
    CHECK(hangar_select(h, n, prices) == HangarAction::Fly);
}

TEST_CASE("Training can fly each secret plane, takes no fits for it and never saves it") {
    for (int i = 0; i < kSecretPlaneCount; ++i) {
        const PlaneId plane = kSecretPlanes[static_cast<std::size_t>(i)];
        CAPTURE(std::string(plane_type(plane).id));
        Settings one;
        Hangar h = open_training_hangar(Nation::US, one.range);
        hangar_secret(h, plane, true, false);
        hangar_point(h, kHangarSecret + i);
        CHECK(hangar_select_training(h, one.range) == HangarAction::Changed);
        CHECK(one.range.plane == static_cast<int>(plane));

        const std::string text = to_settings(one);
        CHECK(text.find(plane_type(plane).id) == std::string::npos);
        CHECK(text.find("training.plane = first") != std::string::npos);

        Settings read;
        std::string errors;
        CHECK_FALSE(from_settings("training.plane = " + std::string(plane_type(plane).id) + "\n",
                                  read, errors));
        CHECK(read.range.plane == -1);
    }
}

TEST_CASE("The default tuning keeps every size as it was: the zoom is measured from 30,000 ft") {
    // What the view is given (main.cpp: ground_zoom and make_view): look.zoom_height_u, not the
    // ceiling, as the height the ground is a quarter at (#259).
    const Tuning t;
    const auto zoom = [&](float z) {
        return ground_zoom(z, t.look.zoom_height_u, t.look.zoom_at_ceiling,
                           t.rules.flight.ceiling_u, t.look.zoom_at_top);
    };
    CHECK(t.look.zoom_height_u == doctest::Approx(600.0f));
    CHECK(t.rules.flight.ceiling_u == doctest::Approx(1300.0f));
    CHECK(zoom(0.0f) == doctest::Approx(1.0f));
    CHECK(zoom(600.0f) == doctest::Approx(0.25f)); // 30,000 ft: a quarter, as before
    CHECK(zoom(1300.0f) == doctest::Approx(0.1f)); // 65,000 ft: a tenth, as the F-22 saw it
    // And a plane 30,000 ft above you is drawn its biggest, 1.5x.
    CHECK(depth_scale(700.0f, 100.0f, t.look.zoom_height_u, t.look.zoom_at_ceiling,
                      t.rules.flight.ceiling_u, t.look.zoom_at_top) == doctest::Approx(kMaxGrowth));
    CHECK(kMaxGrowth == doctest::Approx(1.5f));
}

TEST_CASE("Above 30,000 ft the ground goes on shrinking, to a tenth at the 65,000 ft ceiling") {
    // Up to 30,000 ft, as before.
    CHECK(ground_zoom(0.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(1.0f));
    CHECK(ground_zoom(300.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(0.625f));
    CHECK(ground_zoom(600.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(0.25f));
    // And on above it.
    CHECK(ground_zoom(950.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(0.175f));
    CHECK(ground_zoom(1300.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(0.1f));
    CHECK(ground_zoom(5000.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(0.1f));
    CHECK(ground_zoom(1300.0f, 600.0f, 0.25f) == doctest::Approx(0.25f));
    CHECK(depth_scale(0.0f, 1300.0f, 600.0f, 0.25f, 1300.0f, 0.1f) == doctest::Approx(0.1f));
    // Planes below keep the smallest sprite.
    CHECK(size_step(0.1f) == kMinSizeStep);
}
