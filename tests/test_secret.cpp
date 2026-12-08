#include "core/secret.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "core/camera.hpp"
#include "core/hangar.hpp"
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

TEST_CASE("The F-22 is outside both trees, so no enemy flies it") {
    const PlaneType& t = plane_type(PlaneId::F22A);
    CHECK(t.secret);
    CHECK(t.nation == Nation::US);
    for (const Nation n : {Nation::US, Nation::Germany}) {
        for (const PlaneId id : fighter_line(n)) {
            CHECK_FALSE(plane_type(id).secret);
        }
    }
    PlaneId found{};
    CHECK(find_plane("f22", found));
    CHECK(found == PlaneId::F22A);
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

TEST_CASE("It takes no fits") {
    const Rules r;
    const PlaneRules bare =
        fit_plane(PlaneId::F22A, Outfit{}, r.flight, r.damage, r.scale, r.upgrade);
    Outfit all;
    all.step.fill(2);
    const PlaneRules asked = fit_plane(PlaneId::F22A, all, r.flight, r.damage, r.scale, r.upgrade);
    for (int p = 0; p < kFitParts; ++p) {
        CHECK(ladder_steps(PlaneId::F22A, static_cast<FitPart>(p)) == 1);
    }
    CHECK(bare == asked);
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

TEST_CASE("The plane screen shows its row only when told to, and picks it without saving") {
    const Prices prices;
    NationProgress n;
    Hangar h = open_hangar(n);
    hangar_point(h, kHangarSecret);
    CHECK(h.row != kHangarSecret); // not there yet

    hangar_secret(h, true, false);
    CHECK(h.row == 0); // it just appears
    // Down from the third plane is the secret one, then Fly.
    hangar_point(h, 2);
    hangar_move(h, 1);
    CHECK(h.row == kHangarSecret);
    CHECK(h.showing_secret);
    hangar_side(h, 1);
    CHECK(h.row == kHangarSecret); // no upgrades to go over to
    const NationProgress before = n;
    CHECK(hangar_select(h, n, prices) == HangarAction::None);
    CHECK(n == before);
    CHECK(h.secret_flying);
    CHECK(h.row == kHangarFly);

    // It opens on it, and choosing another plane takes its place.
    Hangar again = open_hangar(n);
    hangar_secret(again, true, true);
    CHECK(again.row == kHangarSecret);
    hangar_point(again, 0);
    (void)hangar_select(again, n, prices);
    CHECK_FALSE(again.secret_flying);

    // Reset progress leaves it.
    hangar_secret(h, true, true);
    hangar_point(h, kHangarReset);
    (void)hangar_select(h, n, prices);
    CHECK(hangar_select(h, n, prices) == HangarAction::Changed);
    CHECK(h.secret);
    CHECK(h.secret_flying);
}

TEST_CASE("Training can fly it, takes no fits for it and never saves it") {
    Settings s;
    Hangar h = open_training_hangar(Nation::US, s.range);
    hangar_secret(h, true, false);
    hangar_point(h, kHangarSecret);
    CHECK(hangar_select_training(h, s.range) == HangarAction::Changed);
    CHECK(s.range.plane == static_cast<int>(PlaneId::F22A));

    const std::string text = to_settings(s);
    CHECK(text.find("f22") == std::string::npos);
    CHECK(text.find("training.plane = first") != std::string::npos);

    Settings read;
    std::string errors;
    CHECK_FALSE(from_settings("training.plane = f22\n", read, errors));
    CHECK(read.range.plane == -1);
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
