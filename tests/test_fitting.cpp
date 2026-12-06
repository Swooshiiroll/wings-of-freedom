#include "core/fitting.hpp"

#include <cstddef>
#include <string>

#include "core/fit_text.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// The part of a plane's fitting screen that is `row`'s upgrade row.
int part_of_row(int row) {
    for (int part = 0; part < kFitParts; ++part) {
        if (part_row(part) == row) {
            return part;
        }
    }
    return -1;
}

constexpr int kEngine = 0; // the parts in the approved mock-up's order
constexpr int kGuns = 1;
constexpr int kAmmo = 6;

} // namespace

TEST_CASE("The parts come in the mock-up's order, the rear gunner only where it was carried") {
    CHECK(std::string(part_name(kEngine)) == "ENGINE");
    CHECK(std::string(part_name(kGuns)) == "GUNS");
    CHECK(std::string(part_name(kAmmo)) == "AMMUNITION");
    CHECK(part_row(kEngine) == 1);
    CHECK(part_row(kGuns) == 0);
    // Every upgrade row is one part, once.
    for (int row = 0; row < kUpgradeRows; ++row) {
        CAPTURE(row);
        CHECK(part_of_row(row) >= 0);
    }
    CHECK(fit_parts(PlaneId::P12E) == kFitParts - 1);
    CHECK(fit_parts(PlaneId::Bf110C) == kFitParts);
    CHECK(std::string(part_name(kFitParts - 1)) == "REAR GUNNER");
}

TEST_CASE("A part's ladder: the factory part, then each tier; a factory fit is a ladder of one") {
    CHECK(ladder_steps(PlaneId::P12E, kEngine) == 2);
    // Step 0 names the real part the plane left the factory with (owner, 2026-12-06).
    CHECK(fit_name(PlaneId::P12E, kEngine, 0) == "500 HP WASP");
    CHECK(fit_name(PlaneId::P12E, kEngine, 1) ==
          std::string(upgrade_info(PlaneId::P12E, Upgrade::Engine).label));
    CHECK(ladder_steps(PlaneId::P12E, kAmmo) == 3);
    CHECK(fit_name(PlaneId::P12E, kAmmo, 0) == "600 ROUNDS A GUN");
    CHECK(fit_name(PlaneId::P12E, kAmmo, 2) == "EXTRA AMMO BOXES");
    CHECK(fit_name(PlaneId::P12E, 3, 0) == "NONE"); // no armour from the factory
    CHECK(fit_name(PlaneId::P12E, 4, 0) == "2 x 122 LB BOMBS");
    CHECK(fit_name(PlaneId::He51B, 4, 0) == "NONE"); // its bombs were the C-1's
    // The P-40E's six .50s came from the factory: its guns are one fit, already on.
    CHECK(factory_part(PlaneId::P40E, kGuns));
    CHECK(ladder_steps(PlaneId::P40E, kGuns) == 1);
    CHECK(fit_name(PlaneId::P40E, kGuns, 0) == std::string(upgrade_row_name(PlaneId::P40E, 0)));
    CHECK(fitted_step(PlaneId::P40E, 0, kGuns) == 0);
    CHECK(owned_steps(PlaneId::P40E, 0, kGuns) == 1);
}

TEST_CASE("Putting a part on a step sets its row's tiers below it and clears those above") {
    UpgradeSet set = upgrade_bit(Upgrade::Engine);
    set = with_step(set, kAmmo, 2);
    CHECK(has_upgrade(set, Upgrade::Ammo));
    CHECK(has_upgrade(set, Upgrade::Ammo2));
    CHECK(has_upgrade(set, Upgrade::Engine)); // other parts untouched
    CHECK(fitted_step(PlaneId::P12E, set, kAmmo) == 2);
    set = with_step(set, kAmmo, 1);
    CHECK(has_upgrade(set, Upgrade::Ammo));
    CHECK_FALSE(has_upgrade(set, Upgrade::Ammo2));
    set = with_step(set, kAmmo, 0);
    CHECK(fitted_step(PlaneId::P12E, set, kAmmo) == 0);
}

TEST_CASE("Buying a fit takes two presses and leaves it owned; another press fits it") {
    const Prices prices;
    NationProgress n{Nation::US};
    n.points = 1000;
    const PlaneId plane = fighter_line(Nation::US)[0];
    Fitting f = open_fitting(plane, 0, fitted_upgrades(n.planes[0]), false);
    CHECK(f.part == kEngine);
    CHECK(f.fit == 0);
    CHECK_FALSE(f.in_fits);
    // Enter on a part goes over to its fits, as Right does.
    CHECK(fitting_select(f, n, prices) == FitAction::None);
    CHECK(f.in_fits);
    fitting_move(f, 1, fitted_upgrades(n.planes[0]));
    CHECK(f.fit == 1);
    CHECK(fit_state(plane, n.planes[0], n.points, kEngine, 1, prices) == FitState::Open);
    CHECK(fitting_select(f, n, prices) == FitAction::None); // asks
    CHECK(f.confirm);
    CHECK(fitting_select(f, n, prices) == FitAction::Changed); // buys
    CHECK(n.points == 1000 - prices.engine);
    CHECK(has_upgrade(n.planes[0].upgrades, Upgrade::Engine));
    CHECK_FALSE(has_upgrade(fitted_upgrades(n.planes[0]), Upgrade::Engine)); // not on yet
    CHECK(fit_state(plane, n.planes[0], n.points, kEngine, 1, prices) == FitState::Owned);
    CHECK(fitting_select(f, n, prices) == FitAction::Changed); // fits it
    CHECK(has_upgrade(fitted_upgrades(n.planes[0]), Upgrade::Engine));
    CHECK(fit_state(plane, n.planes[0], n.points, kEngine, 1, prices) == FitState::Fitted);
    // Back to the engine as built: still owned, taken off.
    fitting_move(f, -1, fitted_upgrades(n.planes[0]));
    CHECK(fitting_select(f, n, prices) == FitAction::Changed);
    CHECK(has_upgrade(n.planes[0].upgrades, Upgrade::Engine));
    CHECK(has_upgrade(n.planes[0].unfitted, Upgrade::Engine));
    CHECK(fit_state(plane, n.planes[0], n.points, kEngine, 0, prices) == FitState::Fitted);
    CHECK(n.points == 1000 - prices.engine); // fitting costs nothing
}

TEST_CASE("A fit above one not yet bought is locked, one too dear can't be bought") {
    const Prices prices;
    NationProgress n{Nation::US};
    n.points = 100;
    const PlaneId plane = fighter_line(Nation::US)[0];
    CHECK(fit_state(plane, n.planes[0], n.points, kAmmo, 2, prices) == FitState::Locked);
    CHECK(fit_state(plane, n.planes[0], n.points, kAmmo, 1, prices) == FitState::TooDear);
    Fitting f = open_fitting(plane, 0, 0, false);
    fitting_side(f, 1);
    fitting_move(f, 1, 0);
    CHECK(fitting_select(f, n, prices) == FitAction::None);
    CHECK(fitting_select(f, n, prices) == FitAction::None);
    CHECK(n.planes[0].upgrades == 0);
    // A plane not owned can't be fitted out.
    n.points = 100000;
    CHECK(fit_state(fighter_line(Nation::US)[2], n.planes[2], n.points, kEngine, 1, prices) ==
          FitState::Locked);
}

TEST_CASE("Moving among the parts shows each ladder on its fitted step; the cursor stays inside") {
    UpgradeSet fitted = with_step(0, kAmmo, 1);
    Fitting f = open_fitting(PlaneId::P12E, 0, fitted, false);
    fitting_move(f, -1, fitted);
    CHECK(f.part == kEngine); // no wrapping
    fitting_move(f, kAmmo, fitted);
    CHECK(f.part == kAmmo);
    CHECK(f.fit == 1);
    fitting_side(f, 1);
    fitting_move(f, 5, fitted);
    CHECK(f.fit == 2); // the ladder's last
    fitting_side(f, -1);
    CHECK_FALSE(f.in_fits);
    fitting_point(f, true, 0, fitted);
    CHECK(f.in_fits);
    CHECK(f.fit == 0);
    fitting_point(f, false, kGuns, fitted);
    CHECK(f.part == kGuns);
    CHECK(f.fit == 0);
}

TEST_CASE("Training fits anything at once, free") {
    UpgradeSet fitted = 0;
    Fitting f = open_fitting(PlaneId::P12E, 0, fitted, true);
    fitting_point(f, false, kAmmo, fitted);
    fitting_point(f, true, 2, fitted);
    CHECK(fitting_select_training(f, fitted) == FitAction::Changed);
    CHECK(has_upgrade(fitted, Upgrade::Ammo2));
    CHECK(fitting_select_training(f, fitted) == FitAction::None); // already on
}

TEST_CASE("Bought fits taken off are saved, and old files keep everything fitted") {
    Progress g;
    NationProgress& us = g.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
    us.planes[0].upgrades =
        static_cast<UpgradeSet>(upgrade_bit(Upgrade::Engine) | upgrade_bit(Upgrade::Guns));
    us.planes[0].unfitted = upgrade_bit(Upgrade::Engine);
    const std::string text = to_progress(g);
    CHECK(text.find(".unfitted = engine\n") != std::string::npos);
    Progress back;
    std::string errors;
    CHECK(from_progress(text, back, errors));
    CHECK(back == g);
    // A file from before #262 has no unfitted line: what it bought is all on.
    Progress old;
    CHECK(from_progress("p12e.upgrades = engine guns\n", old, errors));
    const NationProgress& was = old.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
    CHECK(fitted_upgrades(was.planes[0]) == us.planes[0].upgrades);
    // Taken off but never bought makes no sense, and is dropped.
    Progress odd;
    CHECK(from_progress("p12e.upgrades = guns\np12e.unfitted = engine guns\n", odd, errors));
    CHECK(odd.nations[static_cast<std::size_t>(nation_slot(Nation::US))].planes[0].unfitted ==
          upgrade_bit(Upgrade::Guns));
}

TEST_CASE("A plane's stats come from its rules as fitted") {
    const Rules rules;
    const PlaneId plane = PlaneId::P26A;
    const PlaneRules stock =
        fit_plane(plane, 0, rules.flight, rules.damage, rules.scale, rules.upgrade);
    const PlaneStats s = plane_stats(stock, armoured(plane, 0), rules.scale, rules.weapon);
    const PlaneType& t = plane_type(plane);
    CHECK(s.mph == doctest::Approx(t.top_mph).epsilon(0.01));
    CHECK(s.turn_s == doctest::Approx(t.turn_s).epsilon(0.01));
    CHECK(s.endurance_h == doctest::Approx(t.endurance_h).epsilon(0.01));
    CHECK(s.stall_mph == doctest::Approx(t.stall_mph).epsilon(0.01));
    CHECK_FALSE(s.armour);
    float fire = 0.0f;
    for (int g = 0; g < t.gun_count; ++g) {
        const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
        fire +=
            gun.rpm / 60.0f * rules.weapon.calibres[static_cast<std::size_t>(gun.calibre)].damage;
    }
    CHECK(s.fire == doctest::Approx(fire));
    CHECK(s.fire_s > 0.0f);
    // With the engine fitted it's faster; armour shows; and the factory armour is always there.
    const PlaneRules engine = fit_plane(plane, upgrade_bit(Upgrade::Engine), rules.flight,
                                        rules.damage, rules.scale, rules.upgrade);
    CHECK(plane_stats(engine, false, rules.scale, rules.weapon).mph > s.mph);
    CHECK(armoured(plane, upgrade_bit(Upgrade::Armour)));
    CHECK(armoured(PlaneId::P40E, 0));
}

TEST_CASE("The parts list ends in BACK: Enter or a click there closes, and it has no fits") {
    const UpgradeSet fitted = 0;
    Fitting f = open_fitting(PlaneId::P12E, 0, fitted, false);
    const int back = fit_parts(PlaneId::P12E);
    fitting_move(f, 99, fitted);
    CHECK(f.part == back); // past the last part, and no further
    CHECK(fitting_on_back(f));
    fitting_side(f, 1); // BACK has no fits to go over to
    CHECK_FALSE(f.in_fits);
    NationProgress n;
    const Prices prices;
    CHECK(fitting_select(f, n, prices) == FitAction::Back);
    UpgradeSet range = 0;
    CHECK(fitting_select_training(f, range) == FitAction::Back);
    fitting_move(f, -1, fitted); // up to the last part
    CHECK_FALSE(fitting_on_back(f));
    fitting_point(f, false, back, fitted); // the mouse
    CHECK(fitting_on_back(f));
    // A plane with a rear gunner has a part more, so BACK is one lower.
    CHECK(fit_parts(PlaneId::Bf110C) == back + 1);
}

TEST_CASE("Training: Enter on a part goes to its fits; a factory fit changes nothing") {
    constexpr int kArmour = 3;
    // The P-40E's armour came from the factory. The range's one set keeps another plane's armour.
    UpgradeSet range = upgrade_bit(Upgrade::Armour);
    Fitting f = open_fitting(PlaneId::P40E, 0, range, true);
    fitting_point(f, false, kArmour, range);
    CHECK(fitting_select_training(f, range) == FitAction::None);
    CHECK(f.in_fits);
    CHECK(fitting_select_training(f, range) == FitAction::None);
    CHECK(has_upgrade(range, Upgrade::Armour));
    // In the campaign it's Fitted, and Enter does nothing either.
    NationProgress n = NationProgress{Nation::US};
    CHECK(fit_state(PlaneId::P40E, n.planes[0], 0, kArmour, 0, Prices{}) == FitState::Fitted);
}

TEST_CASE("The screen opens on the engine at its fitted step") {
    const UpgradeSet fitted = upgrade_bit(Upgrade::Engine);
    const Fitting f = open_fitting(PlaneId::P12E, 0, fitted, false);
    CHECK(f.part == kEngine);
    CHECK(f.fit == 1);
    CHECK_FALSE(f.in_fits);
}

TEST_CASE("Each fit's note: what it bettered on the fit before, and why it came in") {
    constexpr int kFlaps = 5;
    constexpr int kSight = 7;
    constexpr int kGunner = 9;
    CHECK(fit_note(PlaneId::Fury1, kEngine, 1).find("FURY II") != std::string::npos);
    CHECK(fit_note(PlaneId::Fury1, kEngine, 0).find("KESTREL IIS") != std::string::npos);
    CHECK(fit_note(PlaneId::Bf110C, kGunner, 1).find("MG 15") != std::string::npos);
    // The fits every plane shares have one note each.
    CHECK(fit_note(PlaneId::P12E, kSight, 1) == fit_note(PlaneId::Spitfire1, kSight, 1));
    CHECK(fit_note(PlaneId::P12E, kAmmo, 2) == fit_note(PlaneId::Bf109E3, kAmmo, 2));
    // A factory row: its own note (the P-40E's guns and armour), or the factory flaps' line.
    CHECK(fit_name(PlaneId::P40E, kGuns, 0) == "6 x .50 BROWNING");
    CHECK(fit_note(PlaneId::P40E, kGuns, 0).find("BROWNINGS") != std::string::npos);
    CHECK(fit_note(PlaneId::P40E, 3, 0).find("ARMOUR") != std::string::npos);
    CHECK(fit_note(PlaneId::P36A, kFlaps, 0) == std::string(factory_flaps_note()));
    // A part the factory left empty: NONE, and no note that would claim history.
    CHECK(fit_note(PlaneId::P12E, 3, 0).empty());
}

TEST_CASE("Every fighter's every fit has a name and a note that fit the screen") {
    for (const Nation nation : kRosterNations) {
        for (const PlaneId plane : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(plane).id));
            for (int part = 0; part < fit_parts(plane); ++part) {
                CAPTURE(part);
                for (int step = 0; step < ladder_steps(plane, part); ++step) {
                    CAPTURE(step);
                    const std::string name = fit_name(plane, part, step);
                    const std::string note = fit_note(plane, part, step);
                    CHECK_FALSE(name.empty());
                    // Only a part the factory left empty has no note.
                    CHECK(note.empty() == (step == 0 && name == "NONE"));
                    CHECK(note.size() <= 140u);
                    if (step == 0 && !factory_part(plane, part)) {
                        CHECK(name.size() <= 21u); // its row holds 21 beside FITTED
                    }
                }
            }
        }
    }
}
