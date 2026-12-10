// Training inside a save (#310) and the paint looks carried through a flight (#290): only the
// save's own planes and bought fits in training; a look kept at take-off and on the wreck.
#include <cstddef>
#include <cstdint>

#include <doctest/doctest.h>

#include "core/base.hpp"
#include "core/fitting.hpp"
#include "core/flight.hpp"
#include "core/hangar.hpp"
#include "core/menu.hpp"
#include "core/progress.hpp"
#include "core/settings.hpp"
#include "core/world.hpp"
#include "core/wreck_site.hpp"

using namespace wof;

namespace {

NationProgress& us_of(Progress& g) {
    return g.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
}

} // namespace

TEST_CASE("Training's plane screen in a save opens on a plane it owns, and picks only those") {
    Progress g;
    NationProgress& us = us_of(g); // owns only the P-12E
    RangeSetup range;
    range.plane = static_cast<int>(PlaneId::P36A); // left from before: not owned here
    Hangar h = open_training_hangar(Nation::US, range, &us);
    CHECK(h.step == 0); // gives way to the plane the save flies
    // Outside a save (a developer's --training), every plane, as before.
    CHECK(open_training_hangar(Nation::US, range).step == 2);
    // Picking the P-36A does nothing in the save; the P-12E opens its fitting screen.
    hangar_point(h, 2);
    CHECK(hangar_select_training(h, range, &us) == HangarAction::None);
    CHECK(range.plane == static_cast<int>(PlaneId::P36A)); // unchanged
    hangar_point(h, 0);
    CHECK(hangar_select_training(h, range, &us) == HangarAction::Fit);
    CHECK(range.plane == static_cast<int>(PlaneId::P12E));
    us.planes[2].owned = true;
    hangar_point(h, 2);
    CHECK(hangar_select_training(h, range, &us) == HangarAction::Fit);
}

TEST_CASE("Training's fitting screen in a save fits only what was bought there") {
    PlaneProgress mine{true};
    Outfit fitted;
    Fitting f = open_fitting(PlaneId::P40E, 0, fitted, true);
    fitting_point(f, true, 4, fitted); // the engine's last step: not bought
    CHECK(fitting_select_training(f, fitted, &mine) == FitAction::None);
    CHECK(fitted.at(FitPart::Engine) == 0);
    mine.fits[static_cast<std::size_t>(part_index(FitPart::Engine))] = 1u << 4u;
    CHECK(fitting_select_training(f, fitted, &mine) == FitAction::Changed);
    CHECK(fitted.at(FitPart::Engine) == 4);
}

TEST_CASE("Training Options in a save steps only through the planes it owns") {
    Progress g;
    us_of(g).planes[2].owned = true; // the P-12E and the P-36A
    Settings s;
    s.range.plane = static_cast<int>(PlaneId::P12E);
    Menu m;
    m.training = true;
    m.home = Nation::US;
    m.own = &g;
    open_menu(m); // in flight: the pause menu's Training Options has the Plane row
    for (int i = 0; i < 2; ++i) {
        (void)menu_input(m, MenuInput::Down, s);
    }
    (void)menu_input(m, MenuInput::Select, s);
    REQUIRE(m.page == MenuPage::Training);
    m.row = kTrainPlane;
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.range.plane == static_cast<int>(PlaneId::P36A)); // past the P-26A
    (void)menu_input(m, MenuInput::Right, s);
    // On to the next nation's first, always owned.
    CHECK(s.range.plane == static_cast<int>(fighter_line(kRosterNations[1]).front()));
}

TEST_CASE("Taking off again keeps your plane's paint look (#290)") {
    const Rules r;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P12E, 1000.0f, 50.0f, 0.0f));
    w.bodies[0].look = Look::Tour;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    take_off(w, r, -1);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(w.bodies[0].look == Look::Tour);
}

TEST_CASE("A crash site keeps the plane's paint look for its wreck (#290)") {
    Body before = start_body(FlightParams{}, 100.0f, 100.0f, 0.0f);
    before.z = 0.5f;
    before.look = Look::Ace;
    Body after = before;
    after.z = 0.0f;
    after.outcome = Outcome::Crashed;
    CHECK(crash_site(before, after, 10, kWreckSteepDeg, kWreckShallowDeg).paint == Look::Ace);
}

TEST_CASE("Reset progress keeps the paint looks earned and the bests (owner, #290)") {
    NationProgress n{Nation::US};
    n.points = 500;
    n.planes[1].owned = true;
    n.planes[1].looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Ace));
    n.planes[1].look = Look::Ace;
    n.planes[1].best_kills = 8;
    n.planes[1].best_wave = 3;
    Hangar h = open_hangar(n);
    hangar_point(h, kHangarReset);
    CHECK(hangar_select(h, n, Prices{}) == HangarAction::None);    // asks first
    CHECK(hangar_select(h, n, Prices{}) == HangarAction::Changed); // and resets
    CHECK(n.points == 0);
    CHECK_FALSE(n.planes[1].owned); // the plane must be bought again
    CHECK(owns_look(n.planes[1], Look::Ace));
    CHECK(n.planes[1].look == Look::Ace);
    CHECK(n.planes[1].best_kills == 8);
    CHECK(n.planes[1].best_wave == 3);
}
