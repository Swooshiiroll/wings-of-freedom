#include "core/fit_data.hpp"

#include <array>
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
    // The secret plane and the bombers have none.
    CHECK(researched_steps(PlaneId::F22A, FitPart::Engine) == 0);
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

TEST_CASE("The measured costs: the Spitfires' tanks and the XP-36F's Madsens") {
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
    int costs = 0;
    for (const LadderStep& f : all_fits()) {
        costs += f.speed_share < 1.0f || f.climb_share < 1.0f ? 1 : 0;
    }
    CHECK(costs == 3);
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
