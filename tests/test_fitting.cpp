#include "core/fitting.hpp"

#include <cmath>
#include <cstddef>
#include <string>

#include "core/fit_text.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr int kEngine = part_index(FitPart::Engine); // the parts in the approved mock-up's order
constexpr int kGuns = part_index(FitPart::Guns);
constexpr int kAmmo = part_index(FitPart::Ammo);

} // namespace

TEST_CASE("The parts come in the mock-up's order, the rear gunner only where it was carried") {
    CHECK(std::string(part_name(FitPart::Engine)) == "ENGINE");
    CHECK(std::string(part_name(FitPart::Guns)) == "GUNS");
    CHECK(std::string(part_name(FitPart::Ammo)) == "AMMUNITION");
    CHECK(fit_parts(PlaneId::P12E) == kListParts - 1);
    CHECK(fit_parts(PlaneId::Bf110C) == kListParts);
    // ARMOUR's zones are parts of their own, shown inside it (#315).
    CHECK(std::string(part_name(FitPart::ArmourPilot)) == "PILOT");
    CHECK(std::string(part_name(FitPart::Tanks)) == "TANKS");
    CHECK(std::string(part_key(FitPart::ArmourFuselage)) == "armour_fuselage");
    CHECK(std::string(part_name(FitPart::Gunner)) == "REAR GUNNER");
    for (int p = 0; p < kFitParts; ++p) {
        FitPart back{};
        CHECK(parse_part(part_key(static_cast<FitPart>(p)), back));
        CHECK(back == static_cast<FitPart>(p));
    }
}

TEST_CASE("A part's ladder: the factory part, then each researched fit (#267)") {
    CHECK(ladder_steps(PlaneId::P12E, FitPart::Engine) == 2);
    // Step 0 names the real part the plane left the factory with, without its horsepower.
    CHECK(fit_name(PlaneId::P12E, FitPart::Engine, 0) == "R-1340-17 WASP");
    CHECK(fit_name(PlaneId::P12E, FitPart::Engine, 1) == "R-1340-19 WASP");
    CHECK(ladder_steps(PlaneId::P40E, FitPart::Engine) == 5); // up to the XP-40Q-2's Allison
    CHECK(ladder_steps(PlaneId::P12E, FitPart::Ammo) == 3);
    CHECK(fit_name(PlaneId::P12E, FitPart::Ammo, 0) == "600 ROUNDS A GUN");
    CHECK(fit_name(PlaneId::P12E, FitPart::Ammo, 2) == "EXTRA AMMO BOXES");
    CHECK(fit_name(PlaneId::P12E, FitPart::ArmourPilot, 0) == "NONE"); // none from the factory
    CHECK(fit_name(PlaneId::P12E, FitPart::Bombs, 0) == "2 x 122 LB BOMBS");
    CHECK(fit_name(PlaneId::He51B, FitPart::Bombs, 0) == "NONE"); // its bombs were the C-1's
    // The P-40E's six .50s came from the factory, and no other fit was found: one step.
    CHECK(factory_part(PlaneId::P40E, FitPart::Guns));
    CHECK(ladder_steps(PlaneId::P40E, FitPart::Guns) == 1);
    CHECK(fit_name(PlaneId::P40E, FitPart::Guns, 0) == "6 x .50 BROWNING");
}

TEST_CASE("The fighters of 1943-45: factory flaps, and their real armour kit to buy (#247)") {
    const Rules r;
    for (const PlaneId plane :
         {PlaneId::Bf109G6, PlaneId::Fw190A8, PlaneId::Fw190F8, PlaneId::Fw190D9,
          PlaneId::Typhoon1b, PlaneId::Spitfire9, PlaneId::Mosquito6, PlaneId::Tempest5,
          PlaneId::P47D, PlaneId::F6F3, PlaneId::P51B, PlaneId::F4U1D, PlaneId::P51D}) {
        CAPTURE(std::string(plane_type(plane).id));
        // Flaps from the factory (their approved stall figures count them), no rear gunner.
        CHECK(factory_flaps(plane));
        CHECK_FALSE(takes_flaps(plane));
        CHECK(fit_name(plane, FitPart::Flaps, 0) == "WING FLAPS");
        CHECK_FALSE(takes_rear_gunner(plane));
        // No factory armour (owner, 2026-12-07): each zone NONE, the real kit a fit to buy, its
        // weight already in the plane's figures (owner, Q6, #315).
        CHECK_FALSE(factory_armour(plane));
        CHECK(armour_zones(plane, Outfit{}) == 0);
        CHECK(fit_name(plane, FitPart::ArmourPilot, 0) == "NONE");
        CHECK(fit_real(plane, FitPart::ArmourPilot, 1));
        CHECK_FALSE(fit_note(plane, FitPart::ArmourPilot, 1).empty());
        CHECK(armour_step(plane, FitPart::ArmourPilot, 1)->weight_lb == 0.0f);
        // The ammunition's factory boxes are named.
        CHECK(fit_name(plane, FitPart::Ammo, 0) != "NONE");
    }
    CHECK(fit_name(PlaneId::P47D, FitPart::ArmourPilot, 1) == "PILOT ARMOUR, GLASS");
    CHECK(fit_name(PlaneId::Bf109G6, FitPart::ArmourPilot, 1) == "SEAT, RADIATOR ARMOUR");
    CHECK(fit_name(PlaneId::Fw190A8, FitPart::ArmourPilot, 1) == "PILOT AND COWL ARMOUR");
    CHECK(fit_name(PlaneId::Spitfire9, FitPart::ArmourPilot, 1) == "PILOT ARMOUR PLATES");
    CHECK(fit_name(PlaneId::P47D, FitPart::Ammo, 0) == "267 ROUNDS A GUN");
    CHECK(fit_name(PlaneId::Fw190A8, FitPart::Ammo, 0) == "475 + 250 + 140 RDS");
    // Sealed tanks halve a leak (#315: a row of their own, the Spitfire IX's lower tank too).
    const auto leak = [&r](PlaneId plane, int tanks) {
        return fit_plane(plane, outfit_with(FitPart::Tanks, tanks), r.flight, r.damage, r.scale,
                         r.upgrade)
            .damage.leak_tank_s;
    };
    CHECK(leak(PlaneId::Tempest5, 1) == doctest::Approx(leak(PlaneId::Tempest5, 0) * 2.0f));
    CHECK(leak(PlaneId::Spitfire9, 1) == doctest::Approx(leak(PlaneId::Spitfire9, 0) * 2.0f));
}

TEST_CASE("Buying a fit takes two presses and fits it at once (#414)") {
    const Rules r;
    NationProgress n{Nation::US};
    n.points = 5000;
    const PlaneId plane = fighter_line(Nation::US)[0];
    Fitting f = open_fitting(plane, 0, n.planes[0].fitted, false);
    CHECK(f.part == kEngine);
    CHECK(f.fit == 0);
    CHECK_FALSE(f.in_fits);
    // Enter on a part goes over to its fits, as Right does.
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    CHECK(f.in_fits);
    fitting_move(f, 1, n.planes[0].fitted);
    CHECK(f.fit == 1);
    const int price = fit_price(plane, FitPart::Engine, 1, r.price, r.weapon);
    CHECK(price > 0);
    CHECK(fit_state(n, 0, FitPart::Engine, 1, price) == FitState::Open);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None); // asks
    CHECK(f.confirm);
    // The lit buy (BUY? on its row) goes out with any move away (#414): up and back...
    fitting_move(f, -1, n.planes[0].fitted);
    CHECK_FALSE(f.confirm);
    fitting_move(f, 1, n.planes[0].fitted);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    // ...the mouse onto another fit, or over to the parts...
    fitting_point(f, true, 0, n.planes[0].fitted);
    CHECK_FALSE(f.confirm);
    fitting_point(f, true, 1, n.planes[0].fitted);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    fitting_point(f, false, f.part, n.planes[0].fitted);
    CHECK_FALSE(f.confirm);
    fitting_side(f, 1, n.planes[0].fitted);
    CHECK(f.in_fits);
    CHECK(f.fit == 1);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    // ...or Left; over the same fit it stays, and the click is the second press.
    fitting_side(f, -1, n.planes[0].fitted);
    CHECK_FALSE(f.confirm);
    fitting_side(f, 1, n.planes[0].fitted);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    fitting_point(f, true, 1, n.planes[0].fitted);
    CHECK(f.confirm);
    CHECK(n.points == 5000); // nothing bought while lit
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::Changed); // buys and fits it
    CHECK_FALSE(f.confirm);
    CHECK(n.points == 5000 - price);
    CHECK(owns_fit(n.planes[0], FitPart::Engine, 1));
    CHECK(n.planes[0].fitted.at(FitPart::Engine) == 1); // on at once
    CHECK(fit_state(n, 0, FitPart::Engine, 1, price) == FitState::Fitted);
    // Another press on it changes nothing, and costs nothing.
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    CHECK(n.points == 5000 - price);
    // The factory engine it replaced stays owned, and one press puts it back.
    CHECK(fit_state(n, 0, FitPart::Engine, 0, 0) == FitState::Owned);
    // Back to the factory engine: still owned, taken off.
    fitting_move(f, -1, n.planes[0].fitted);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::Changed);
    CHECK(owns_fit(n.planes[0], FitPart::Engine, 1));
    CHECK(fit_state(n, 0, FitPart::Engine, 0, 0) == FitState::Fitted);
    CHECK(n.points == 5000 - price); // fitting costs nothing
}

TEST_CASE("Any researched fit can be bought at any time; stacked ones go in order (#267)") {
    const Rules r;
    NationProgress n{Nation::US};
    n.points = 100000;
    // The P-36A's fourth engine with none of the others.
    const int p36a = 2;
    n.planes[static_cast<std::size_t>(p36a)].owned = true;
    const int price = fit_price(PlaneId::P36A, FitPart::Engine, 3, r.price, r.weapon);
    CHECK(fit_state(n, p36a, FitPart::Engine, 3, price) == FitState::Open);
    CHECK(buy_fit(n, p36a, FitPart::Engine, 3, price));
    CHECK_FALSE(owns_fit(n.planes[static_cast<std::size_t>(p36a)], FitPart::Engine, 1));
    // Double ammunition goes on the larger boxes (owner, 2026-12-07).
    CHECK(fit_state(n, p36a, FitPart::Ammo, 2, r.price.ammo2) == FitState::Locked);
    CHECK(buy_fit(n, p36a, FitPart::Ammo, 1, r.price.ammo));
    CHECK(fit_state(n, p36a, FitPart::Ammo, 2, r.price.ammo2) == FitState::Open);
}

TEST_CASE("One too dear can't be bought, nor a fit for a plane you don't own") {
    const Rules r;
    NationProgress n{Nation::US};
    n.points = 100;
    const PlaneId plane = fighter_line(Nation::US)[0];
    CHECK(fit_state(n, 0, FitPart::Ammo, 1, r.price.ammo) == FitState::TooDear);
    Fitting f = open_fitting(plane, 0, Outfit{}, false);
    fitting_side(f, 1);
    fitting_move(f, 1, Outfit{});
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    CHECK_FALSE(owns_fit(n.planes[0], FitPart::Engine, 1));
    n.points = 100000;
    CHECK(fit_state(n, 2, FitPart::Engine, 1, 100) == FitState::Locked);
}

TEST_CASE("Prices follow the gain over the factory fit, never under the floor (owner, #267)") {
    const Rules r;
    const Prices& p = r.price;
    // The P-40E's V-1710-121: 362 to 422 mph and 2,400 to 4,410 ft/min.
    const float gain = 0.5f * ((422.0f / 362.0f - 1.0f) + (4410.0f / 2400.0f - 1.0f));
    CHECK(fit_gain(PlaneId::P40E, FitPart::Engine, 4, r.weapon) == doctest::Approx(gain));
    const int xp40q = fit_price(PlaneId::P40E, FitPart::Engine, 4, p, r.weapon);
    CHECK(xp40q == static_cast<int>(std::lround(800.0f * gain / 0.1f / 100.0f)) * 100);
    // A GM-1 step: priced by its engine's speed and climb, as the step it goes on (its ceiling
    // isn't counted), and shown after it.
    CHECK(fit_gain(PlaneId::Bf109E3, FitPart::Engine, 3, r.weapon) ==
          doctest::Approx(fit_gain(PlaneId::Bf109E3, FitPart::Engine, 2, r.weapon)));
    CHECK(fit_price(PlaneId::P40B, FitPart::Engine, 0, p, r.weapon) == 0); // the factory's
    // The F4F-4's FM-1 guns: four .50s, less fire, so the floor (800 x 0.25).
    CHECK(fit_gain(PlaneId::F4F4, FitPart::Guns, 1, r.weapon) < 0.0f);
    CHECK(fit_price(PlaneId::F4F4, FitPart::Guns, 1, p, r.weapon) == 200);
    // Bombs by the pounds more carried: the P-38F's 2 x 2,000 lb, 4,000 lb.
    CHECK(fit_gain(PlaneId::P38F, FitPart::Bombs, 3, r.weapon) == doctest::Approx(4000.0f));
    CHECK(fit_price(PlaneId::P38F, FitPart::Bombs, 3, p, r.weapon) == 4000);
    // Fuel by endurance: the P-12E's belly tank doubles its 3.5 h.
    CHECK(fit_price(PlaneId::P12E, FitPart::Fuel, 1, p, r.weapon) ==
          static_cast<int>(std::lround(500.0f * (7.0f / 3.5f - 1.0f) / 0.45f / 100.0f)) * 100);
    // Every price a whole hundred; the other parts keep their set prices.
    CHECK(fit_price(PlaneId::P12E, FitPart::Flaps, 1, p, r.weapon) == p.flaps);
    CHECK(fit_price(PlaneId::P12E, FitPart::Suppression, 2, p, r.weapon) == p.bottle);
    for (const LadderStep& s : all_fits()) {
        const int price = fit_price(s.plane, static_cast<FitPart>(s.part), s.step, p, r.weapon);
        CHECK(price % 100 == 0);
        if (s.step > 0 && s.part != part_index(FitPart::Flaps)) {
            CHECK(price >= 100);
        }
    }
}

TEST_CASE("Gun fits keep their prices and order: the machine guns priced at 1 and 2.5 (#429)") {
    const Rules r;
    const Prices& p = r.price;
    REQUIRE(r.weapon.calibres[static_cast<std::size_t>(Calibre::Rifle)].damage == 3.5f);
    // The prices from before the owner's balance tune: a cannon battery still costs what it
    // did, though eight .303s now out-fire it in a fight.
    CHECK(fit_price(PlaneId::Hurricane1, FitPart::Guns, 1, p, r.weapon) == 4000);
    CHECK(fit_price(PlaneId::P51B, FitPart::Guns, 1, p, r.weapon) == 5100);
    CHECK(fit_price(PlaneId::Ju87D, FitPart::Guns, 2, p, r.weapon) == 11700);
    CHECK(fit_price(PlaneId::Hurricane2c, FitPart::Guns, 1, p, r.weapon) == 200);
    // Every GUNS fit is priced as at the old damage, whatever the calibres hit for.
    WeaponParams old = r.weapon;
    old.calibres[static_cast<std::size_t>(Calibre::Rifle)].damage = 1.0f;
    old.calibres[static_cast<std::size_t>(Calibre::Heavy)].damage = 2.5f;
    for (const LadderStep& s : all_fits()) {
        if (s.part == part_index(FitPart::Guns)) {
            CAPTURE(static_cast<int>(s.plane));
            CAPTURE(static_cast<int>(s.step));
            CHECK(fit_price(s.plane, FitPart::Guns, s.step, p, r.weapon) ==
                  fit_price(s.plane, FitPart::Guns, s.step, p, old));
        }
    }
    // The ladders that the new damage would have shuffled keep their order.
    const LadderOrder p36 = ladder_order(PlaneId::P36A, FitPart::Guns);
    CHECK(p36.step[1] == 1);
    CHECK(p36.step[2] == 2);
    CHECK(p36.step[3] == 3);
    CHECK(p36.step[4] == 4);
    const LadderOrder f6f = ladder_order(PlaneId::F6F3, FitPart::Guns);
    CHECK(f6f.step[1] == 2);
    CHECK(f6f.step[2] == 1);
}

TEST_CASE("Moving among the parts shows each ladder on its fitted step; the cursor stays inside") {
    const Outfit fitted = outfit_with(FitPart::Ammo, 1);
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
    Outfit fitted;
    Fitting f = open_fitting(PlaneId::P40E, 0, fitted, true);
    fitting_point(f, true, 4, fitted); // the engine's last step, nothing below it
    CHECK(fitting_select_training(f, fitted) == FitAction::Changed);
    CHECK(fitted.at(FitPart::Engine) == 4);
    CHECK(fitting_select_training(f, fitted) == FitAction::None); // already on
}

TEST_CASE("A plane's stats come from its rules as fitted") {
    const Rules rules;
    const PlaneId plane = PlaneId::P26A;
    const PlaneRules stock =
        fit_plane(plane, Outfit{}, rules.flight, rules.damage, rules.scale, rules.upgrade);
    const PlaneStats s =
        plane_stats(stock, armour_zones(plane, Outfit{}), rules.scale, rules.weapon);
    const PlaneType& t = plane_type(plane);
    CHECK(s.mph == doctest::Approx(t.top_mph).epsilon(0.01));
    CHECK(s.turn_s == doctest::Approx(t.turn_s).epsilon(0.01));
    CHECK(s.endurance_h == doctest::Approx(t.endurance_h).epsilon(0.01));
    CHECK(s.stall_mph == doctest::Approx(t.stall_mph).epsilon(0.01));
    CHECK(s.armour == 0);
    CHECK(s.fire == doctest::Approx(pilot_fire(t, rules.weapon)));
    CHECK(s.fire_s > 0.0f);
    // With the engine fitted it's faster; armour shows by zone; and the factory armour is always
    // there (#315).
    const PlaneRules engine = fit_plane(plane, outfit_with(FitPart::Engine, 1), rules.flight,
                                        rules.damage, rules.scale, rules.upgrade);
    CHECK(plane_stats(engine, 0, rules.scale, rules.weapon).mph > s.mph);
    CHECK(armour_zones(plane, outfit_with(FitPart::ArmourPilot, 1)) ==
          zone_bit(FitPart::ArmourPilot));
    CHECK(armour_zones(PlaneId::P40E, Outfit{}) ==
          (zone_bit(FitPart::ArmourPilot) | zone_bit(FitPart::Tanks)));
    CHECK(armour_summary(armour_zones(PlaneId::P40E, Outfit{})) == "1 ZONE, SEALED");
    CHECK(armour_summary(0) == "NONE");
}

TEST_CASE("The parts list ends in BACK: Enter or a click there closes, and it has no fits") {
    const Outfit fitted;
    Fitting f = open_fitting(PlaneId::P12E, 0, fitted, false);
    const int back = fit_parts(PlaneId::P12E);
    fitting_move(f, 99, fitted);
    CHECK(f.part == back); // past the last part, and no further
    CHECK(fitting_on_back(f));
    fitting_side(f, 1); // BACK has no fits to go over to
    CHECK_FALSE(f.in_fits);
    NationProgress n;
    const Rules r;
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::Back);
    Outfit range;
    CHECK(fitting_select_training(f, range) == FitAction::Back);
    fitting_move(f, -1, fitted); // up to the last part
    CHECK_FALSE(fitting_on_back(f));
    fitting_point(f, false, back, fitted); // the mouse
    CHECK(fitting_on_back(f));
    // A plane with a rear gunner has a part more, so BACK is one lower.
    CHECK(fit_parts(PlaneId::Bf110C) == back + 1);
}

TEST_CASE("Left from a hangar's parts or BACK closes the screen; elsewhere it stays (#298)") {
    const Outfit fitted;
    Fitting f = open_fitting(PlaneId::P12E, 0, fitted, false);
    f.left_closes = true; // opened from a hangar
    fitting_side(f, 1);   // over to the engine's fits
    CHECK(f.in_fits);
    CHECK(fitting_side(f, -1) == FitAction::None); // from the fits, back to the parts first
    CHECK_FALSE(f.in_fits);
    CHECK(fitting_side(f, -1) == FitAction::Back); // from the parts: closed
    fitting_move(f, 99, fitted);
    CHECK(fitting_on_back(f));
    CHECK(fitting_side(f, -1) == FitAction::Back); // from BACK too
    CHECK(fitting_side(f, 1) == FitAction::None);  // Right never closes it

    // The base shop's and Training Options' screens don't close on Left (owner: only the hangar).
    Fitting shop = open_fitting(PlaneId::P12E, 0, fitted, false);
    shop.at_base = true;
    CHECK_FALSE(shop.left_closes);
    CHECK(fitting_side(shop, -1) == FitAction::None);
    CHECK_FALSE(shop.in_fits);
    CHECK(shop.part == kEngine);
    Fitting range = open_fitting(PlaneId::P12E, 0, fitted, true);
    CHECK(fitting_side(range, -1) == FitAction::None);
}

TEST_CASE("A factory fit alone is Fitted, and Enter does nothing") {
    // The P-40E's six .50s came from the factory: a ladder of one.
    Outfit range;
    Fitting f = open_fitting(PlaneId::P40E, 0, range, true);
    fitting_point(f, false, kGuns, range);
    CHECK(fitting_select_training(f, range) == FitAction::None);
    CHECK(f.in_fits);
    CHECK(fitting_select_training(f, range) == FitAction::None);
    CHECK(range == Outfit{});
    NationProgress n{Nation::US};
    CHECK(fit_state(n, 0, FitPart::Guns, 0, 0) == FitState::Fitted);
}

TEST_CASE("The screen opens on the engine at its fitted step") {
    const Fitting f = open_fitting(PlaneId::P12E, 0, outfit_with(FitPart::Engine, 1), false);
    CHECK(f.part == kEngine);
    CHECK(f.fit == 1);
    CHECK_FALSE(f.in_fits);
}

TEST_CASE("Each fit's note: what it bettered on the fit before, and why it came in") {
    CHECK(fit_note(PlaneId::Fury1, FitPart::Engine, 2).find("FURY II") != std::string::npos);
    CHECK(fit_note(PlaneId::Bf110C, FitPart::Gunner, 1).find("MG 15") != std::string::npos);
    // The fits every plane shares have one note each.
    CHECK(fit_note(PlaneId::P12E, FitPart::Sight, 1) ==
          fit_note(PlaneId::Spitfire1, FitPart::Sight, 1));
    CHECK(fit_note(PlaneId::P12E, FitPart::Ammo, 2) ==
          fit_note(PlaneId::Bf109E3, FitPart::Ammo, 2));
    // A factory row: its own note (the P-40E's guns and armour), or the factory flaps' line.
    CHECK(fit_note(PlaneId::P40E, FitPart::Guns, 0).find("BROWNINGS") != std::string::npos);
    CHECK(fit_note(PlaneId::P40E, FitPart::ArmourPilot, 0).find("ARMOUR") != std::string::npos);
    CHECK(fit_note(PlaneId::P36A, FitPart::Flaps, 0) == std::string(factory_flaps_note()));
    // A part the factory left empty: NONE, and no note that would claim history.
    CHECK(fit_note(PlaneId::P12E, FitPart::ArmourPilot, 0).empty());
    CHECK(fit_note(PlaneId::P12E, FitPart::Armour, 0).empty());
}

TEST_CASE("Every fighter's every fit has a name and a note that fit the screen") {
    for (const Nation nation : kRosterNations) {
        for (const PlaneId plane : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(plane).id));
            for (int part = 0; part < kFitParts; ++part) {
                const auto pt = static_cast<FitPart>(part);
                if (part >= fit_parts(plane) && !is_zone(pt)) {
                    continue; // a rear gunner it never carried
                }
                CAPTURE(part);
                for (int step = 0; step < ladder_steps(plane, pt); ++step) {
                    CAPTURE(step);
                    const std::string name = fit_name(plane, pt, step);
                    const std::string note = fit_note(plane, pt, step);
                    CAPTURE(name);
                    CHECK_FALSE(name.empty());
                    // Only a part the factory left empty (an armour zone's NONE) has no note.
                    CHECK(note.empty() == (name == "NONE" && (step == 0 || is_zone(pt))));
                    CHECK(note.size() <= 140u);
                    // Its row holds 21 beside FITTED.
                    CHECK(name.size() <= 21u);
                }
            }
        }
    }
}

TEST_CASE("Each ladder goes from least to most beneficial, so its prices go up (owner, #267)") {
    const Rules r;
    for (const Nation nation : kRosterNations) {
        for (const PlaneId plane : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(plane).id));
            for (int p = 0; p < kFitParts; ++p) {
                const auto part = static_cast<FitPart>(p);
                CAPTURE(p);
                const LadderOrder o = ladder_order(plane, part);
                CHECK(o.count == ladder_steps(plane, part));
                // The factory fit first; an armour zone's NONE (#315, owner Q1).
                CHECK(o.step[0] == (is_zone(part) ? armour_none_step(plane, part) : 0));
                int last_price = 0;
                float last_gain = -1e9f;
                for (int row = 0; row < o.count; ++row) {
                    const int step = o.step[static_cast<std::size_t>(row)];
                    CHECK(fit_step_at(plane, part, row) == step);
                    CHECK(fit_row_of(plane, part, step) == row);
                    if (row == 0) {
                        continue;
                    }
                    // Stacked generic fits keep their bought-in-order steps and set prices
                    // (fire suppression's bottle costs less than the sealing before it), so
                    // only the researched fits are ordered and priced by gain.
                    if (find_step(plane, part, step) != nullptr) {
                        const int price = fit_price(plane, part, step, r.price, r.weapon);
                        CHECK(price >= last_price);
                        last_price = price;
                        // At the damage the shop prices guns at (#429).
                        const float gain =
                            fit_gain(plane, part, step, priced_weapons(r.weapon, r.price));
                        CHECK(gain >= last_gain);
                        last_gain = gain;
                    }
                }
            }
        }
    }
    // The P-40E's engines: the P-40N's Allison (the floor) first, the XP-40Q's last. Saved by
    // their research steps, shown by benefit.
    CHECK(fit_step_at(PlaneId::P40E, FitPart::Engine, 1) == 3);
    CHECK(fit_step_at(PlaneId::P40E, FitPart::Engine, 4) == 4);
    // The screen's row is the shown order; what it buys is that row's step.
    NationProgress n{Nation::US};
    n.points = 100000;
    const int p40e = line_step(PlaneId::P40E);
    const auto at = static_cast<std::size_t>(p40e);
    n.planes[at].owned = true;
    Fitting f = open_fitting(PlaneId::P40E, p40e, Outfit{}, false);
    fitting_side(f, 1);
    fitting_move(f, 1, Outfit{});
    CHECK(fitting_step(f) == 3);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::Changed);
    CHECK(owns_fit(n.planes[at], FitPart::Engine, 3));
    CHECK(n.planes[at].fitted.at(FitPart::Engine) == 3); // bought and fitted (#414)
    // Reopened, the cursor finds the fitted step's row.
    CHECK(open_fitting(PlaneId::P40E, p40e, n.planes[at].fitted, false).fit == 1);
}
