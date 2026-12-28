#include "core/fit_data.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <string>

#include "core/fitting.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The researched fits (#267): design/ladders/<id>.md and design/fit_figures.md, generated into
// core/fit_data.cpp by tools/fit-data/gen.pl.

namespace {

constexpr std::array<FitPart, 4> kResearched{FitPart::Engine, FitPart::Guns, FitPart::Fuel,
                                             FitPart::Bombs};

[[nodiscard]] float carried(const PlaneType& t) {
    return static_cast<float>(t.bombs) * t.bomb_lb;
}

} // namespace

TEST_CASE("Every built fighter has its researched ladders, step 0 the factory fit") {
    for (const Nation nation : kRosterNations) {
        for (const PlaneId id : fighter_line(nation)) {
            const PlaneType& t = plane_type(id);
            CAPTURE(std::string(t.id));
            for (const FitPart part : kResearched) {
                CAPTURE(part_index(part));
                const int steps = researched_steps(id, part);
                CHECK(steps >= 1);
                CHECK(steps <= kMaxSteps);
                for (int s = 0; s < steps; ++s) {
                    CAPTURE(s);
                    REQUIRE(find_step(id, part, s) != nullptr); // no gaps
                }
            }
            // Step 0 is the plane as built: its power for the POWER line, its bombs as flown.
            CHECK(find_step(id, FitPart::Engine, 0)->hp > 0.0f);
            const LadderStep& bombs = *find_step(id, FitPart::Bombs, 0);
            CHECK(static_cast<float>(bombs.bombs) * bombs.bomb_lb ==
                  doctest::Approx(carried(t)).epsilon(0.001));
            // The factory loadout leaves the plane as it is.
            const PlaneType same = fitted_type(id, Outfit{});
            CHECK(same.top_mph == t.top_mph);
            CHECK(same.climb_fpm == t.climb_fpm);
            CHECK(same.guns == t.guns);
        }
    }
    // The secret planes and the bombers have none.
    CHECK(researched_steps(PlaneId::F22A, FitPart::Engine) == 0);
    CHECK(researched_steps(PlaneId::XWing, FitPart::Engine) == 0);
    CHECK(researched_steps(PlaneId::Heyford, FitPart::Guns) == 0);
}

TEST_CASE("Each researched fit sets its figures, and beats the factory fit on its measure") {
    const Rules r;
    for (const LadderStep& f : all_fits()) {
        if (f.step == 0) {
            continue;
        }
        const PlaneType& t = plane_type(f.plane);
        const auto part = static_cast<FitPart>(f.part);
        CAPTURE(std::string(t.id));
        CAPTURE(f.part);
        CAPTURE(f.step);
        CAPTURE(std::string(f.name));
        const PlaneType now = fitted_type(f.plane, outfit_with(part, f.step));
        switch (part) {
        case FitPart::Engine:
            // Its own speed and climb, and a ceiling only where the research gives one.
            CHECK(f.hp > 0.0f);
            CHECK(now.top_mph == doctest::Approx(f.mph));
            CHECK(now.climb_fpm == doctest::Approx(f.climb_fpm));
            CHECK(now.ceiling_ft == (f.ceiling_ft > 0.0f ? f.ceiling_ft : t.ceiling_ft));
            // A gain in speed and climb, or a higher ceiling (owner: steps that help only high
            // up count by their ceiling).
            CHECK((fit_gain(f.plane, part, f.step, r.weapon) > 0.0f ||
                   now.ceiling_ft > t.ceiling_ft));
            break;
        case FitPart::Guns: {
            // The pilot's guns as listed, and the gunner's kept: four entries at most.
            const std::span<const FitGun> guns = fit_guns(f);
            CHECK_FALSE(guns.empty());
            int rear = 0;
            for (int g = 0; g < t.gun_count; ++g) {
                rear += t.guns[static_cast<std::size_t>(g)].mount != Mount::Fixed ? 1 : 0;
            }
            CHECK(static_cast<int>(guns.size()) + rear <= kMaxGuns);
            CHECK(now.gun_count == static_cast<int>(guns.size()) + rear);
            for (const FitGun& g : guns) {
                CHECK(g.rpm > 0.0f);
                CHECK(g.rounds > 0);
                CHECK(g.barrels >= 1);
            }
            break;
        }
        case FitPart::Fuel:
            CHECK(now.endurance_h == doctest::Approx(f.endurance_h));
            CHECK(now.endurance_h > t.endurance_h);
            break;
        case FitPart::Bombs:
            CHECK(now.bombs == f.bombs);
            CHECK(carried(now) > 0.0f);
            break;
        default:
            break;
        }
        // A measured cost is a share below 1 (owner, 2026-12-07); there are three.
        CHECK(f.speed_share > 0.5f);
        CHECK(f.speed_share <= 1.0f);
        CHECK(f.climb_share > 0.5f);
        CHECK(f.climb_share <= 1.0f);
    }
}

TEST_CASE("The measured costs: the Spitfires' tanks, the XP-36F's Madsens, the G-6's gondolas") {
    const PlaneType wing = fitted_type(PlaneId::Spitfire1, outfit_with(FitPart::Fuel, 4));
    CHECK(wing.top_mph == doctest::Approx(354.0f * 0.927f));
    const PlaneType slipper = fitted_type(PlaneId::Spitfire5b, outfit_with(FitPart::Fuel, 2));
    CHECK(slipper.top_mph == doctest::Approx(371.0f * 0.953f));
    CHECK(slipper.climb_fpm == doctest::Approx(3250.0f * 0.806f));
    const PlaneType madsen = fitted_type(PlaneId::P36A, outfit_with(FitPart::Guns, 4));
    CHECK(madsen.top_mph == doctest::Approx(313.0f * 0.847f));
    CHECK(madsen.guns[2].calibre == Calibre::Cannon23);
    // Costs stack with an engine: the fit's speed, then the share.
    const PlaneType both = fitted_type(
        PlaneId::Spitfire5b, outfit_with(FitPart::Engine, 1, outfit_with(FitPart::Fuel, 2)));
    CHECK(both.top_mph == doctest::Approx(381.0f * 0.953f));
    // The Bf 109G-6's R6 gondolas (8 km/h slower) and R IV mock-ups (322 mph against 326), #247.
    for (const int step : {1, 3}) {
        CAPTURE(step);
        const PlaneType g6 = fitted_type(PlaneId::Bf109G6, outfit_with(FitPart::Guns, step));
        CHECK(g6.top_mph == doctest::Approx(398.0f * 0.988f));
        CHECK(g6.climb_fpm == doctest::Approx(3350.0f));
    }
    CHECK(fitted_type(PlaneId::Bf109G6, outfit_with(FitPart::Guns, 2)).top_mph ==
          doctest::Approx(398.0f)); // the hub MK 108 has no measured cost
    int costs = 0;
    for (const LadderStep& f : all_fits()) {
        costs += f.speed_share < 1.0f || f.climb_share < 1.0f ? 1 : 0;
    }
    CHECK(costs == 5);
}

TEST_CASE("The fighters of 1943-45 take their researched fits (#247)") {
    // Each part's steps, as the ladders have them (the Spitfire IX's mixed bombs left out).
    struct Steps {
        PlaneId plane;
        int engine, guns, fuel, bombs;
    };
    for (const Steps& s :
         {Steps{PlaneId::P47D, 4, 1, 5, 4}, Steps{PlaneId::F6F3, 3, 3, 3, 4},
          Steps{PlaneId::P51B, 5, 2, 4, 3}, Steps{PlaneId::F4U1D, 2, 2, 4, 2},
          Steps{PlaneId::P51D, 3, 2, 3, 3}, Steps{PlaneId::Bf109G6, 6, 5, 3, 4},
          Steps{PlaneId::Fw190A8, 3, 3, 3, 7}, Steps{PlaneId::Fw190F8, 2, 2, 3, 6},
          Steps{PlaneId::Fw190D9, 3, 3, 3, 2}, Steps{PlaneId::Typhoon1b, 4, 2, 2, 2},
          Steps{PlaneId::Spitfire9, 4, 2, 6, 2}, Steps{PlaneId::Mosquito6, 3, 3, 3, 2},
          Steps{PlaneId::Tempest5, 3, 2, 3, 3}}) {
        CAPTURE(std::string(plane_type(s.plane).id));
        CHECK(researched_steps(s.plane, FitPart::Engine) == s.engine);
        CHECK(researched_steps(s.plane, FitPart::Guns) == s.guns);
        CHECK(researched_steps(s.plane, FitPart::Fuel) == s.fuel);
        CHECK(researched_steps(s.plane, FitPart::Bombs) == s.bombs);
        CHECK(researched_steps(s.plane, FitPart::Flaps) == 0); // flaps from the factory
    }
    // Step 0 names the factory part, from the ladder.
    CHECK(std::string(find_step(PlaneId::P47D, FitPart::Engine, 0)->name) == "R-2800-63");
    CHECK(std::string(find_step(PlaneId::Tempest5, FitPart::Guns, 0)->name) == "4 x 20 MM HISPANO");
    // A step may pass the next plane in the line (real is real): the P-47M's engine.
    CHECK(fitted_type(PlaneId::P47D, outfit_with(FitPart::Engine, 3)).top_mph ==
          doctest::Approx(473.0f));
    // The GM-1 steps count by their ceiling, the Merlin 70's and Merlin 72s' too.
    CHECK(fitted_type(PlaneId::Bf109G6, outfit_with(FitPart::Engine, 1)).ceiling_ft ==
          doctest::Approx(39000.0f));
    CHECK(fitted_type(PlaneId::Fw190A8, outfit_with(FitPart::Engine, 1)).ceiling_ft ==
          doctest::Approx(37400.0f));
    CHECK(fitted_type(PlaneId::Spitfire9, outfit_with(FitPart::Engine, 2)).ceiling_ft ==
          doctest::Approx(45000.0f));
    CHECK(fitted_type(PlaneId::Mosquito6, outfit_with(FitPart::Engine, 1)).ceiling_ft ==
          doctest::Approx(37000.0f));
    // A twin's power is each engine's.
    CHECK(fitted_hp(PlaneId::Mosquito6, Outfit{}) == doctest::Approx(1635.0f));
    // The bombs: the Fw 190F-8 leaves the factory with its SC 500; the A-8's heaviest field mod.
    CHECK(fitted_type(PlaneId::Fw190F8, Outfit{}).bomb_lb == doctest::Approx(1102.0f));
    const PlaneType sc1800 = fitted_type(PlaneId::Fw190A8, outfit_with(FitPart::Bombs, 6));
    CHECK(sc1800.bombs == 1);
    CHECK(sc1800.bomb_lb == doctest::Approx(3968.0f));
    // The Typhoon's twelve Brownings: four entries of three.
    const PlaneType ia = fitted_type(PlaneId::Typhoon1b, outfit_with(FitPart::Guns, 1));
    CHECK(ia.gun_count == 4);
    CHECK(ia.guns[0].calibre == Calibre::Rifle);
    CHECK(ia.guns[0].barrels == 3);
}

TEST_CASE("The new calibres arm the fits that carried them (#265)") {
    const auto calibres = [](PlaneId id, int step) {
        std::array<int, kCalibres> n{};
        const PlaneType t = fitted_type(id, outfit_with(FitPart::Guns, step));
        for (int g = 0; g < t.gun_count; ++g) {
            ++n[static_cast<std::size_t>(t.guns[static_cast<std::size_t>(g)].calibre)];
        }
        return n;
    };
    CHECK(calibres(PlaneId::Bf110C, 1)[static_cast<std::size_t>(Calibre::Cannon30L)] == 1);
    CHECK(calibres(PlaneId::Bf110C, 4)[static_cast<std::size_t>(Calibre::Cannon37)] == 1);
    CHECK(calibres(PlaneId::Bf110C, 5)[static_cast<std::size_t>(Calibre::Cannon30)] == 1);
    CHECK(calibres(PlaneId::Ju87D, 3)[static_cast<std::size_t>(Calibre::Cannon37)] == 2);
    CHECK(calibres(PlaneId::Hurricane2c, 2)[static_cast<std::size_t>(Calibre::Cannon40)] == 2);
    // The fighters of 1943-45 (#247): the MK 108 in the G-6's hub, the K-6's three, the A-8/R2's
    // two outer ones, the D-11's; the Tsetse's 57 mm Molins.
    CHECK(calibres(PlaneId::Bf109G6, 2)[static_cast<std::size_t>(Calibre::Cannon30)] == 1);
    CHECK(calibres(PlaneId::Bf109G6, 4)[static_cast<std::size_t>(Calibre::Cannon30)] == 3);
    CHECK(calibres(PlaneId::Fw190A8, 2)[static_cast<std::size_t>(Calibre::Cannon30)] == 2);
    CHECK(calibres(PlaneId::Fw190D9, 1)[static_cast<std::size_t>(Calibre::Cannon30)] == 2);
    CHECK(calibres(PlaneId::Mosquito6, 2)[static_cast<std::size_t>(Calibre::Cannon57)] == 1);
}

TEST_CASE("An engine fit's ceiling becomes the plane's (owner, 2026-12-07)") {
    const Rules r;
    const PlaneRules gm1 = fit_plane(PlaneId::Bf109E3, outfit_with(FitPart::Engine, 3), r.flight,
                                     r.damage, r.scale, r.upgrade);
    const PlaneRules stock =
        fit_plane(PlaneId::Bf109E3, Outfit{}, r.flight, r.damage, r.scale, r.upgrade);
    CHECK(gm1.flight.ceiling_u > stock.flight.ceiling_u);
    CHECK(fitted_type(PlaneId::Bf109E3, outfit_with(FitPart::Engine, 3)).ceiling_ft ==
          doctest::Approx(40200.0f));
}

TEST_CASE("Enemies fly their factory fits") {
    const Rules r;
    for (const Nation nation : kRosterNations) {
        for (const PlaneId id : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(id).id));
            const PlaneRules stock =
                fit_plane(id, Outfit{}, r.flight, r.damage, r.scale, r.upgrade);
            CHECK(r.planes[static_cast<std::size_t>(id)].flight == stock.flight);
            CHECK(pilot_guns(r.planes[static_cast<std::size_t>(id)]) == pilot_guns(stock));
        }
    }
}

TEST_CASE("An outfit reads and writes as part=step words, kept inside the ladders") {
    const Outfit o = outfit_with(FitPart::Engine, 4, outfit_with(FitPart::Ammo, 2));
    CHECK(outfit_text(o) == "engine=4 ammo=2");
    Outfit back;
    CHECK(parse_outfit("engine=4,ammo=2", PlaneId::P40E, back));
    CHECK(back == o);
    CHECK(parse_outfit("engine=9", PlaneId::P12E, back)); // past the ladder: its last step
    CHECK(back.at(FitPart::Engine) == 1);
    CHECK_FALSE(parse_outfit("wings=1", PlaneId::P12E, back));
    CHECK_FALSE(parse_outfit("engine", PlaneId::P12E, back));
    CHECK(outfit_text(Outfit{}).empty());
}

TEST_CASE("The redone pre-war fighters' gun fits keep the cowl pair where the factory has it") {
    // The cowl guns (or the P-26A's in the fuselage sides) moved to their real places with the
    // redos (#183-#188, owner 2026-12-08); a gun fit that keeps the pair keeps them there. Wing
    // guns (±4) and a centreline gun aren't the pair.
    for (const PlaneId id : {PlaneId::P26A, PlaneId::P12E, PlaneId::P36A, PlaneId::He51B,
                             PlaneId::Ar65E, PlaneId::Bf109B}) {
        CAPTURE(static_cast<int>(id));
        const float factory = std::abs(plane_type(id).guns[0].side_u);
        int pairs = 0;
        for (int s = 1; s < researched_steps(id, FitPart::Guns); ++s) {
            const LadderStep* fit = find_step(id, FitPart::Guns, s);
            REQUIRE(fit != nullptr);
            CAPTURE(s);
            for (const FitGun& g : fit_guns(*fit)) {
                const float out = std::abs(g.side_u);
                if (out > 0.0f && out < 2.0f) {
                    CHECK(out == doctest::Approx(factory));
                    ++pairs;
                }
            }
        }
        CHECK(pairs >= 2); // every one of them has a gun fit that keeps the pair
    }
}

TEST_CASE("Japan's twelve have their researched ladders (design/japan.md), step 0 as built") {
    struct Row {
        PlaneId plane;
        int engine, guns, fuel, bombs, flaps;
        bool factory_kit;
    };
    const Rules r;
    for (const Row& row :
         {Row{PlaneId::A2N3, 2, 2, 2, 2, 2, false}, Row{PlaneId::Ki10, 2, 2, 2, 2, 2, false},
          Row{PlaneId::A5M4, 2, 3, 3, 3, 0, false}, Row{PlaneId::Ki27b, 2, 2, 2, 2, 0, false},
          Row{PlaneId::A6M2, 2, 2, 2, 3, 0, false}, Row{PlaneId::Ki43, 3, 3, 2, 3, 0, false},
          Row{PlaneId::Ki45, 3, 2, 2, 3, 0, false}, Row{PlaneId::Ki44, 3, 2, 2, 3, 0, true},
          Row{PlaneId::Ki61, 2, 2, 3, 3, 0, false}, Row{PlaneId::A6M5, 2, 4, 2, 3, 0, false},
          Row{PlaneId::Ki84, 2, 2, 2, 2, 0, false}, Row{PlaneId::N1K2, 3, 2, 2, 3, 0, false}}) {
        const PlaneType& t = plane_type(row.plane);
        CAPTURE(std::string(t.id));
        CHECK(researched_steps(row.plane, FitPart::Engine) == row.engine);
        CHECK(researched_steps(row.plane, FitPart::Guns) == row.guns);
        CHECK(researched_steps(row.plane, FitPart::Fuel) == row.fuel);
        CHECK(researched_steps(row.plane, FitPart::Bombs) == row.bombs);
        CHECK(researched_steps(row.plane, FitPart::Flaps) == row.flaps);
        CHECK(takes_flaps(row.plane) == (row.flaps > 0));
        CHECK(factory_flaps(row.plane) == (row.flaps == 0));
        // The owner's rule: only the fighters of 1942 come with their kit fitted.
        CHECK(factory_armour(row.plane) == row.factory_kit);
        // The factory loadout leaves the plane as it is.
        const PlaneType same = fitted_type(row.plane, Outfit{});
        CHECK(same.top_mph == t.top_mph);
        CHECK(same.climb_fpm == t.climb_fpm);
        CHECK(same.endurance_h == t.endurance_h);
        CHECK(same.guns == t.guns);
        const LadderStep& bombs = *find_step(row.plane, FitPart::Bombs, 0);
        CHECK(static_cast<float>(bombs.bombs) * bombs.bomb_lb ==
              doctest::Approx(carried(t)).epsilon(0.005));
        // Every engine betters the plane as built, and every tank and bomb load the one before.
        for (int s = 1; s < row.engine; ++s) {
            const PlaneType e = fitted_type(row.plane, outfit_with(FitPart::Engine, s));
            CHECK(e.top_mph > t.top_mph);
            CHECK(e.climb_fpm >= t.climb_fpm);
        }
        for (int s = 1; s < row.fuel; ++s) {
            CHECK(fitted_type(row.plane, outfit_with(FitPart::Fuel, s)).endurance_h >
                  fitted_type(row.plane, outfit_with(FitPart::Fuel, s - 1)).endurance_h);
        }
        for (int s = 1; s < row.bombs; ++s) {
            CHECK(carried(fitted_type(row.plane, outfit_with(FitPart::Bombs, s))) >
                  carried(fitted_type(row.plane, outfit_with(FitPart::Bombs, s - 1))));
        }
        // Every step can be read: a name and a note, and the boxes' own.
        for (const FitPart part : kResearched) {
            for (int s = 1; s < researched_steps(row.plane, part); ++s) {
                CHECK_FALSE(fit_name(row.plane, part, s).empty());
                CHECK_FALSE(fit_note(row.plane, part, s).empty());
            }
        }
        CHECK(fit_name(row.plane, FitPart::Ammo, 0) != "NONE");
        CHECK_FALSE(fit_note(row.plane, FitPart::Ammo, 0).empty());
        // Each zone can be plated or bared, and sealing halves a leak.
        CHECK(armour_steps(row.plane, FitPart::Tanks) == 2);
        const auto leak = [&](int step) {
            return fit_plane(row.plane, outfit_with(FitPart::Tanks, step), r.flight, r.damage,
                             r.scale, r.upgrade)
                .damage.leak_tank_s;
        };
        const int none = armour_none_step(row.plane, FitPart::Tanks);
        CHECK(leak(1 - none) == doctest::Approx(leak(none) * 2.0f));
    }
    // The N1K2-J's six guns fit in the four entries: each wing's cannon pair up.
    const PlaneType george = fitted_type(PlaneId::N1K2, outfit_with(FitPart::Guns, 1));
    CHECK(george.gun_count == 4);
    CHECK(george.guns[0].barrels == 2);
    CHECK(george.guns[0].calibre == Calibre::Cannon20);
    CHECK(george.guns[2].calibre == Calibre::Heavy);
    // The Ki-45's gunner stays when its nose guns change.
    CHECK(fitted_type(PlaneId::Ki45, outfit_with(FitPart::Guns, 1)).guns[3].mount == Mount::Dorsal);
    // The kits of 1943-45 weigh nothing: they're in the planes' figures.
    CHECK(armour_step(PlaneId::Ki84, FitPart::ArmourPilot, 1)->weight_lb == 0.0f);
    CHECK(fit_name(PlaneId::N1K2, FitPart::ArmourPilot, 1) == "ARMOURED SCREEN");
}

TEST_CASE("Every fit's guns name their real gun, and a fitted plane keeps it (#408)") {
    // The researched fits' gun ids (design/fit_figures.md), each of its own calibre.
    for (const LadderStep& f : all_fits()) {
        for (const FitGun& g : fit_guns(f)) {
            CAPTURE(std::string(plane_type(f.plane).id));
            CAPTURE(f.step);
            CAPTURE(std::string(gun_type_id(g.type)));
            const bool rifle = g.type == GunType::Browning303 || g.type == GunType::Vickers303 ||
                               g.type == GunType::Lewis303 || g.type == GunType::VickersK ||
                               g.type == GunType::Browning30 || g.type == GunType::Mg17 ||
                               g.type == GunType::Mg15 || g.type == GunType::Mg81 ||
                               g.type == GunType::Type89;
            CHECK(rifle == (g.calibre == Calibre::Rifle));
        }
    }
    // A fitted plane's guns carry the fit's: the Bf 110C's BK 3.7 (GUNS 4) after its MG 17s.
    const PlaneType bk = fitted_type(PlaneId::Bf110C, outfit_with(FitPart::Guns, 4));
    CHECK(bk.guns[0].type == GunType::Mg17);
    CHECK(bk.guns[2].type == GunType::Bk37);
    CHECK(bk.guns[3].type == GunType::Mg15); // the rear gunner's, kept as the plane has it
    // And whether they fire through the propeller: the Fw 190A-8's cowl and root guns do, its
    // outer cannons don't (GUNS 1).
    const PlaneType a8 = fitted_type(PlaneId::Fw190A8, outfit_with(FitPart::Guns, 1));
    CHECK(a8.guns[0].type == GunType::Mg131);
    CHECK(a8.guns[0].synced);
    CHECK(a8.guns[1].synced);
    CHECK_FALSE(a8.guns[2].synced);
    // The Fury's Yugoslav wing guns sound as Browning .303s (Q13e).
    const PlaneType fury = fitted_type(PlaneId::Fury1, outfit_with(FitPart::Guns, 1));
    CHECK(fury.guns[0].type == GunType::Vickers303);
    CHECK(fury.guns[2].type == GunType::Browning303);
}
