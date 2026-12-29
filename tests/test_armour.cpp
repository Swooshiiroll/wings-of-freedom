// Armour by zone (#315, design/armour.md): the zones' fits from the ladders, the kit rule, what
// armour does to rounds and bursts, its weight, prices, old saves and the fitting screen's zones.
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/damage.hpp"
#include "core/fire.hpp"
#include "core/fit_data.hpp"
#include "core/fitting.hpp"
#include "core/flak.hpp"
#include "core/plane_rules.hpp"
#include "core/progress.hpp"
#include "core/upgrades.hpp"
#include "core/weapons.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// The step of a named fit in a plane's zone (-1 if there's none).
int step_named(PlaneId plane, FitPart zone, std::string_view name) {
    for (int s = 0; s < armour_steps(plane, zone); ++s) {
        if (const ArmourStep* a = armour_step(plane, zone, s); a != nullptr && name == a->name) {
            return s;
        }
    }
    return -1;
}

PlaneRules fitted(PlaneId plane, const Outfit& l) {
    const Rules r;
    return fit_plane(plane, l, r.flight, r.damage, r.scale, r.upgrade);
}

// Rules with every P-26A armoured in all five zones, or none.
Rules p26a_rules(bool armoured) {
    Rules r;
    if (armoured) {
        r.planes[static_cast<std::size_t>(PlaneId::P26A)].damage.armour =
            kArmourPilot | kArmourEngine | kArmourWings | kArmourTail | kArmourFuselage;
    }
    return r;
}

World with_p26a(const Rules& r, float z) {
    World w;
    Body b = new_plane(r, PlaneId::P26A, 1440.0f, 2400.0f, 0.0f);
    b.z = z;
    b.speed_u_s = 150.0f;
    b.throttle = 1.0f;
    w.bodies.push_back(b);
    return w;
}

// Everything a hit can take away.
float everything(const Body& b) {
    return total_hp(b) - b.damage.pilot;
}

// What another plane's rounds take from a P-26A in 40 ticks, armoured or not.
float rounds_taken(bool armoured, float& event_damage) {
    const Rules r = p26a_rules(armoured);
    World w = with_p26a(r, 100.0f);
    Body target = w.bodies[0];
    target.y += 150.0f;
    w.bodies.push_back(target);
    const float before = everything(w.bodies[1]);
    InputCommand fire;
    fire.guns = true;
    event_damage = 0.0f;
    for (int i = 0; i < 40; ++i) {
        step(w, std::vector<InputCommand>{fire, InputCommand{}}, r);
        for (const Event& e : w.events) {
            event_damage += e.kind == EventKind::RoundHitPlane ? e.damage : 0.0f;
        }
    }
    return before - everything(w.bodies[1]);
}

} // namespace

TEST_CASE("Every fighter's armour comes by zone from its ladder, each zone with its NONE") {
    int fighters = 0;
    for (const Nation nation : kRosterNations) {
        for (const PlaneId plane : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(plane).id));
            ++fighters;
            CHECK(gross_lb(plane) > 1000.0f);
            for (int z = 0; z < kArmourZones; ++z) {
                const FitPart zone = zone_part(z);
                CAPTURE(part_name(zone));
                int nones = 0;
                for (int s = 0; s < armour_steps(plane, zone); ++s) {
                    const ArmourStep* a = armour_step(plane, zone, s);
                    REQUIRE(a != nullptr);
                    if (a->covers == 0) {
                        ++nones;
                        CHECK(std::string(a->name) == "NONE");
                        continue;
                    }
                    CHECK((a->covers & zone_bit(zone)) != 0); // it covers its own zone
                    // A kit is the same kit in every zone it covers.
                    for (int k = 0; k < kArmourZones; ++k) {
                        if (((a->covers >> k) & 1) == 0) {
                            continue;
                        }
                        const int there = kit_step_in(plane, zone, s, zone_part(k));
                        REQUIRE(there >= 0);
                        const ArmourStep* b = armour_step(plane, zone_part(k), there);
                        CHECK(std::string(b->name) == a->name);
                        CHECK(b->weight_lb == a->weight_lb);
                        CHECK(b->covers == a->covers);
                    }
                    CHECK(a->factory == (plane == PlaneId::P40E || plane == PlaneId::F4F4 ||
                                         plane == PlaneId::P38F || plane == PlaneId::Ki44) *
                                            (s == 0));
                }
                CHECK(nones == 1);
                CHECK(armour_none_step(plane, zone) == (factory_fit(plane, zone, 0) ? 1 : 0));
            }
            // Every zone can be armoured on its own (owner, Q9): a fit covering it alone.
            for (int z = 0; z < kArmourZones; ++z) {
                bool alone = false;
                for (int s = 0; s < armour_steps(plane, zone_part(z)); ++s) {
                    alone = alone ||
                            armour_step(plane, zone_part(z), s)->covers == zone_bit(zone_part(z));
                }
                CHECK(alone);
            }
        }
    }
    CHECK(fighters == 48);
    CHECK(gross_lb(PlaneId::P40E) == doctest::Approx(8280.0f));
    CHECK(armour_steps(PlaneId::F22A, FitPart::ArmourPilot) == 0);  // the secret plane takes none
    CHECK(armour_steps(PlaneId::XWing, FitPart::ArmourPilot) == 0); // nor the XF-77 Starling
}

TEST_CASE("A kit fills every zone it covers, and comes off whole (owner, 2026-12-10)") {
    // The Typhoon's 780 lb kit: the pilot and the engine.
    const PlaneId t = PlaneId::Typhoon1b;
    const int kit = step_named(t, FitPart::ArmourPilot, "780 LB EXTRA ARMOUR");
    REQUIRE(kit >= 0);
    Outfit l;
    fit_armour(t, l, FitPart::ArmourPilot, kit);
    CHECK(l.at(FitPart::ArmourPilot) == kit);
    CHECK(l.at(FitPart::ArmourEngine) ==
          kit_step_in(t, FitPart::ArmourPilot, kit, FitPart::ArmourEngine));
    CHECK(armour_zones(t, l) == (zone_bit(FitPart::ArmourPilot) | zone_bit(FitPart::ArmourEngine)));
    // A plate in one of its zones takes the whole kit off: the pilot goes back to NONE.
    const int plate = step_named(t, FitPart::ArmourEngine, "ENGINE ARMOUR PLATE");
    REQUIRE(plate >= 0);
    fit_armour(t, l, FitPart::ArmourEngine, plate);
    CHECK(l.at(FitPart::ArmourEngine) == plate);
    CHECK(l.at(FitPart::ArmourPilot) == armour_none_step(t, FitPart::ArmourPilot));
    // Fitting a kit takes off what each of its zones held.
    const int seat = step_named(t, FitPart::ArmourPilot, "SEAT ARMOUR, SCREEN");
    fit_armour(t, l, FitPart::ArmourPilot, seat);
    fit_armour(t, l, FitPart::ArmourEngine,
               kit_step_in(t, FitPart::ArmourPilot, kit, FitPart::ArmourEngine));
    CHECK(l.at(FitPart::ArmourPilot) == kit);
    // A three-zone kit: the Fw 190A-3's ground-attack armour.
    const PlaneId a3 = PlaneId::Fw190A3;
    Outfit g;
    fit_armour(a3, g, FitPart::ArmourFuselage,
               step_named(a3, FitPart::ArmourFuselage, "GROUND-ATTACK ARMOUR"));
    CHECK(armour_zones(a3, g) == (zone_bit(FitPart::ArmourPilot) | zone_bit(FitPart::ArmourEngine) |
                                  zone_bit(FitPart::ArmourFuselage)));
    // An outfit with a kit in only some of its zones is put right: the kit comes off.
    Outfit broken;
    broken.set(FitPart::ArmourPilot, kit);
    CHECK(clamp_outfit(t, broken).at(FitPart::ArmourPilot) ==
          armour_none_step(t, FitPart::ArmourPilot));
    // As text, the same: a kit named in one zone fills them all.
    Outfit read;
    CHECK(parse_outfit("armour_pilot=" + std::to_string(kit), t, read));
    CHECK(read == clamp_outfit(t, read));
    CHECK(armour_zones(t, read) == armour_zones(t, l));
}

TEST_CASE("An armoured zone takes half a round or burst; collisions and fire hit in full") {
    DamageParams d;
    d.engines = 2;
    d.armour = kArmourWings;
    Body b;
    repair(b, d);
    apply_hit(b, Part::LeftWing, 10.0f, d, true); // a round
    CHECK(b.damage.left_wing == doctest::Approx(35.0f));
    apply_hit(b, Part::LeftWing, 10.0f, d); // a collision or fire
    CHECK(b.damage.left_wing == doctest::Approx(25.0f));
    apply_hit(b, Part::Engine, 10.0f, d, true); // not armoured
    CHECK(b.damage.engine == doctest::Approx(30.0f));
    CHECK(armour_share(Part::RightWing, d) == doctest::Approx(0.5f));
    CHECK(armour_share(Part::Tail, d) == doctest::Approx(1.0f));

    // One engine fit covers both of a twin's engines.
    d.armour = kArmourEngine;
    repair(b, d);
    apply_hit(b, Part::Engine2, 10.0f, d, true);
    CHECK(b.damage.engine2 == doctest::Approx(35.0f));

    // An armoured fuselage's overflow reaches an unarmoured tail in full.
    d.armour = kArmourFuselage;
    repair(b, d);
    apply_hit(b, Part::Fuselage, 130.0f, d, true); // 65 taken: 60 empties it, 10 more raw spare
    CHECK(b.damage.fuselage == doctest::Approx(0.0f));
    CHECK(b.damage.tail == doctest::Approx(20.0f));

    // The pilot's armour: a wound takes 10 from rounds, still 5 from fire; the gunners too.
    d.armour = kArmourPilot;
    repair(b, d);
    apply_hit(b, Part::Cockpit, 5.0f, d, true);
    CHECK(b.damage.wounds == 0);
    apply_hit(b, Part::Cockpit, 5.0f, d, true);
    CHECK(b.damage.wounds == 1);
    apply_hit(b, Part::Cockpit, 5.0f, d); // fire
    CHECK(b.damage.wounds == 2);
    apply_hit(b, Part::DorsalGunner, 10.0f, d, true);
    CHECK(b.damage.gunner[1] == doctest::Approx(5.0f));
    CHECK(armour_share(Part::NoseGunner, d) == doctest::Approx(0.5f));

    // The tail's own armour.
    d.armour = kArmourTail;
    repair(b, d);
    apply_hit(b, Part::Tail, 10.0f, d, true);
    CHECK(b.damage.tail == doctest::Approx(25.0f));
    apply_hit(b, Part::Fuselage, 10.0f, d, true); // the fuselage isn't armoured
    CHECK(b.damage.fuselage == doctest::Approx(50.0f));
}

TEST_CASE("In the world: rounds, bombs and flak bursts are halved; collisions and fire aren't") {
    // Another plane's rounds (fighters', gunners' and flak guns' streams all fly as rounds).
    float bare_events = 0.0f;
    float armoured_events = 0.0f;
    const float bare = rounds_taken(false, bare_events);
    const float armoured = rounds_taken(true, armoured_events);
    REQUIRE(bare > 0.0f);
    CHECK(armoured == doctest::Approx(bare * 0.5f).epsilon(0.001));
    CHECK(armoured_events == doctest::Approx(armoured)); // the hits say what they took

    // Your own bomb's blast.
    const auto own_bomb = [](bool armour) {
        const Rules r = p26a_rules(armour);
        World w = with_p26a(r, 10.0f);
        const float before = everything(w.bodies[0]);
        InputCommand drop;
        drop.heavy = true;
        step(w, std::vector<InputCommand>{drop}, r);
        for (int i = 0; i < 60; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
        }
        return before - everything(w.bodies[0]);
    };
    REQUIRE(own_bomb(false) > 0.0f);
    CHECK(own_bomb(true) == doctest::Approx(own_bomb(false) * 0.5f).epsilon(0.001));

    // A heavy flak gun's bursts.
    const auto flak = [](bool armour) {
        const Rules r = p26a_rules(armour);
        World w;
        Body b = new_plane(r, PlaneId::P26A, 5000.0f, 5000.0f, 0.0f);
        b.z = 100.0f;
        b.speed_u_s = 0.0f;
        w.bodies.push_back(b);
        w.flak.nation = Nation::Germany;
        w.flak.places.push_back(FlakPlace{});
        FlakGun g;
        g.kind = FlakKind::Heavy;
        g.x = 4900.0f;
        g.y = 5000.0f;
        g.hp = flak_stats(Nation::Germany, FlakKind::Heavy).hp;
        w.flak.guns.push_back(g);
        const float before = everything(w.bodies[0]);
        for (int i = 0; i < 6 * kTicksPerSecond; ++i) {
            update_flak(w, r);
        }
        return before - everything(w.bodies[0]);
    };
    REQUIRE(flak(false) > 0.0f);
    CHECK(flak(true) == doctest::Approx(flak(false) * 0.5f).epsilon(0.001));

    // A collision: in full.
    const auto collision = [](bool armour) {
        const Rules r = p26a_rules(armour);
        World w = with_p26a(r, 100.0f);
        Body other = w.bodies[0];
        other.x += 5.0f;
        other.z += 2.0f;
        other.damage.fuselage = 20.0f;
        w.bodies.push_back(other);
        const float before = everything(w.bodies[0]);
        collide(w, r);
        return before - everything(w.bodies[0]);
    };
    REQUIRE(collision(false) > 0.0f);
    CHECK(collision(true) == doctest::Approx(collision(false)));

    // A fire spreading: in full.
    const auto burning = [](bool armour) {
        const Rules r = p26a_rules(armour);
        World w = with_p26a(r, 400.0f);
        start_fire(w.bodies[0], r.damage);
        const float before = everything(w.bodies[0]);
        for (int i = 0; i < 15 * kTicksPerSecond; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
        }
        return before - everything(w.bodies[0]);
    };
    REQUIRE(burning(false) > 0.0f);
    CHECK(burning(true) == doctest::Approx(burning(false)));
}

TEST_CASE("A plane's fits set the zones its damage armours, and sealed tanks") {
    const PlaneId p = PlaneId::P12E;
    Outfit l;
    fit_armour(p, l, FitPart::ArmourTail, 1);
    fit_armour(p, l, FitPart::Tanks, 1);
    const PlaneRules pr = fitted(p, l);
    CHECK(pr.damage.armour == kArmourTail);
    CHECK(pr.damage.armour_share == doctest::Approx(Rules{}.upgrade.armour_share));
    CHECK(pr.damage.leak_tank_s == doctest::Approx(Rules{}.damage.leak_tank_s * 2.0f));
    CHECK(pr.damage.wound_damage == doctest::Approx(Rules{}.damage.wound_damage));
}

TEST_CASE("Armour's weight costs climb, speed and stall; the factory's taken off gives it back") {
    // The P-40E as it comes from the factory, plating its other four zones: 455 lb, 5.5% of its
    // 8,280 (design/armour.md).
    const PlaneId p = PlaneId::P40E;
    Outfit l;
    for (const FitPart zone : {FitPart::ArmourEngine, FitPart::ArmourWings, FitPart::ArmourTail,
                               FitPart::ArmourFuselage}) {
        fit_armour(p, l, zone,
                   step_named(p, zone,
                              std::string(part_name(zone)) == "WINGS"
                                  ? "WING ARMOUR PLATE"
                                  : std::string(part_name(zone)) + " ARMOUR PLATE"));
    }
    CHECK(armour_weight_lb(p, l) == doctest::Approx(455.0f));
    const float pct = 455.0f / 8280.0f;
    const PlaneRules stock = fitted(p, Outfit{});
    const PlaneRules plated = fitted(p, l);
    CHECK(plated.flight.max_level_u_s ==
          doctest::Approx(stock.flight.max_level_u_s * (1.0f - 0.3f * pct)).epsilon(0.001));
    CHECK(plated.flight.stall_u_s ==
          doctest::Approx(stock.flight.stall_u_s * (1.0f + 0.5f * pct)).epsilon(0.001));
    CHECK(best_climb(plated.flight) ==
          doctest::Approx(best_climb(stock.flight) * (1.0f - 1.0f * pct)).epsilon(0.01));
    // NONE on its factory kit and tanks makes it lighter than it came.
    Outfit off;
    fit_armour(p, off, FitPart::ArmourPilot, armour_none_step(p, FitPart::ArmourPilot));
    fit_armour(p, off, FitPart::Tanks, armour_none_step(p, FitPart::Tanks));
    CHECK(armour_weight_lb(p, off) < 0.0f);
    CHECK(fitted(p, off).flight.max_level_u_s > stock.flight.max_level_u_s);
    // A real kit in the plane's own figures weighs nothing (owner, Q6).
    Outfit seat;
    fit_armour(PlaneId::Typhoon1b, seat, FitPart::ArmourPilot, 1);
    CHECK(armour_weight_lb(PlaneId::Typhoon1b, seat) == 0.0f);
    CHECK(fitted(PlaneId::Typhoon1b, seat).flight == fitted(PlaneId::Typhoon1b, Outfit{}).flight);
}

TEST_CASE("Armour costs 500 a zone it covers and 700 for sealed tanks; a kit is owned in all") {
    const Rules r;
    const PlaneId t = PlaneId::Typhoon1b;
    const int kit = step_named(t, FitPart::ArmourPilot, "780 LB EXTRA ARMOUR");
    CHECK(fit_price(t, FitPart::ArmourPilot, kit, r.price, r.weapon) == 1000);
    CHECK(fit_price(t, FitPart::Tanks, 1, r.price, r.weapon) == r.price.sealed_tanks);
    CHECK(fit_price(t, FitPart::ArmourTail, 0, r.price, r.weapon) == 0); // NONE
    CHECK(fit_price(PlaneId::Fw190A3, FitPart::ArmourPilot,
                    step_named(PlaneId::Fw190A3, FitPart::ArmourPilot, "GROUND-ATTACK ARMOUR"),
                    r.price, r.weapon) == 1500);
    CHECK(fit_price(PlaneId::P40E, FitPart::ArmourPilot, 0, r.price, r.weapon) == 0); // factory

    NationProgress n{Nation::UK};
    n.points = 100000;
    const int at = line_step(t);
    n.planes[static_cast<std::size_t>(at)].owned = true;
    CHECK(buy_fit(n, at, FitPart::ArmourPilot, kit, 1000));
    const PlaneProgress& p = n.planes[static_cast<std::size_t>(at)];
    CHECK(owns_fit(p, FitPart::ArmourPilot, kit));
    CHECK(owns_fit(p, FitPart::ArmourEngine,
                   kit_step_in(t, FitPart::ArmourPilot, kit, FitPart::ArmourEngine)));
    CHECK(n.points == 99000);
    // NONE and factory armour are free to fit, never bought.
    CHECK(fit_buy_state(n, at, FitPart::ArmourTail, 0, 0) == BuyState::Owned);
    NationProgress us{Nation::US};
    const int p40e = line_step(PlaneId::P40E);
    us.planes[static_cast<std::size_t>(p40e)].owned = true;
    CHECK(fit_buy_state(us, p40e, FitPart::ArmourPilot, 1, 0) == BuyState::Owned); // its NONE
}

TEST_CASE("An old save's armour step becomes its kit, owned and fitted (owner, Q10)") {
    // A format-3 save: the Ar 65E's seat plate owned and on; the Typhoon's sealed kit owned but
    // taken off.
    const std::string old = "format = 3\nde.flying = ar65\nar65.armour = 1\n"
                            "ar65.fitted = armour=1 engine=1\n"
                            "uk.points = 10\ntyphoon1b.owned = 1\ntyphoon1b.armour = 1\n";
    Progress g;
    std::string errors;
    CHECK(from_progress(old, g, errors));
    CAPTURE(errors);
    const PlaneProgress& ar65 =
        g.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].planes[0];
    const int seat = step_named(PlaneId::Ar65E, FitPart::ArmourPilot, "SEAT ARMOUR PLATE");
    CHECK(ar65.fitted.at(FitPart::ArmourPilot) == seat);
    CHECK(ar65.fitted.at(FitPart::Armour) == 0);
    CHECK(owns_fit(ar65, FitPart::ArmourPilot, seat));
    CHECK(ar65.fitted.at(FitPart::Tanks) == 0); // it didn't seal
    const PlaneProgress& typhoon =
        g.nations[static_cast<std::size_t>(nation_slot(Nation::UK))]
            .planes[static_cast<std::size_t>(line_step(PlaneId::Typhoon1b))];
    CHECK(fit_name(PlaneId::Typhoon1b, FitPart::ArmourPilot,
                   typhoon.fitted.at(FitPart::ArmourPilot)) == "SEAT ARMOUR, SCREEN");
    CHECK(fit_name(PlaneId::Typhoon1b, FitPart::Tanks, typhoon.fitted.at(FitPart::Tanks)) ==
          "SEALED TANKS");
    CHECK(owns_fit(typhoon, FitPart::Tanks, typhoon.fitted.at(FitPart::Tanks)));
    // Saved again it's format 4, and reads back the same.
    const std::string kept = to_progress(g);
    CHECK(kept.find("format = 4\n") != std::string::npos);
    CHECK(kept.find("ar65.armour =") == std::string::npos);
    Progress back;
    CHECK(from_progress(kept, back, errors));
    CHECK(back == g);
    // A format-1 save's armour upgrade is refunded at the 400 it cost.
    Progress one;
    CHECK(from_progress("p12e.upgrades = armour\n", one, errors));
    CHECK(one.nations[0].refunded == kOldArmourPrice);
    // Training's settings.txt (no format line): `armour=1` becomes its kit too.
    Outfit range;
    CHECK(parse_outfit("armour=1", PlaneId::P12E, range));
    CHECK(fit_name(PlaneId::P12E, FitPart::ArmourPilot, range.at(FitPart::ArmourPilot)) ==
          "SEAT ARMOUR PLATE");
    // The planes with factory armour have nothing to convert.
    Outfit factory;
    CHECK_FALSE(old_armour(PlaneId::P40E, factory));
    for (const Nation nation : kRosterNations) {
        for (const PlaneId plane : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(plane).id));
            Outfit kit;
            if (nation == Nation::Japan) { // never had an armour step to convert
                CHECK_FALSE(old_armour(plane, kit));
                continue;
            }
            CHECK(old_armour(plane, kit) == !factory_armour(plane));
            if (!factory_armour(plane)) {
                CHECK((armour_zones(plane, kit) & zone_bit(FitPart::ArmourPilot)) != 0);
            }
        }
    }
}

TEST_CASE("Every old armour step converts as design/armour_old_saves.md maps it") {
    constexpr std::uint8_t P = kArmourPilot;
    constexpr std::uint8_t E = kArmourEngine;
    constexpr std::uint8_t F = kArmourFuselage;
    struct Row {
        PlaneId plane;
        const char* kit;
        std::uint8_t zones;
        bool sealed;
    };
    const std::array<Row, 33> rows{{
        {PlaneId::P12E, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::P26A, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::P36A, "SEAT ARMOUR PLATE", P, true},
        {PlaneId::Ar65E, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::He51B, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::Bf109B, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::Fury1, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::Gauntlet2, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::Gladiator1, "SEAT ARMOUR PLATE", P, false},
        {PlaneId::Hurricane1, "ARMOUR AND SCREEN", P, false},
        {PlaneId::Spitfire1, "SEAT AND HEAD ARMOUR", P | E, false},
        {PlaneId::Bf109E3, "HEAD AND BACK ARMOUR", P, false},
        {PlaneId::Bf109F4, "ARMOUR GLASS, PLATES", P | F, false},
        {PlaneId::Fw190A3, "GROUND-ATTACK ARMOUR", P | E | F, false},
        {PlaneId::Bf110C, "CREW ARMOUR", P, false},
        {PlaneId::Ju87D, "GROUND-ATTACK ARMOUR", P | E | F, false},
        {PlaneId::P40B, "PILOT ARMOUR PLATES", P, true},
        {PlaneId::Beaufighter1, "ARMOUR DOORS, SCREEN", P, false},
        {PlaneId::Hurricane2c, "350 LB EXTRA ARMOUR", P | E, false},
        {PlaneId::Spitfire5b, "UNDER-SEAT ARMOUR", P | E, false},
        {PlaneId::Bf109G6, "SEAT, RADIATOR ARMOUR", P | E | F, true},
        {PlaneId::Fw190A8, "PILOT AND COWL ARMOUR", P | E, true},
        {PlaneId::Fw190F8, "GROUND-ATTACK ARMOUR", P | E | F, true},
        {PlaneId::Fw190D9, "PILOT AND RING ARMOUR", P | E, true},
        {PlaneId::Typhoon1b, "SEAT ARMOUR, SCREEN", P, true},
        {PlaneId::Spitfire9, "PILOT ARMOUR PLATES", P | E, false},
        {PlaneId::Mosquito6, "ARMOURED SCREEN", P, true},
        {PlaneId::Tempest5, "HEAD AND BACK ARMOUR", P, true},
        {PlaneId::P47D, "PILOT ARMOUR, GLASS", P, true},
        {PlaneId::F6F3, "COCKPIT, OIL ARMOUR", P | E, true},
        {PlaneId::P51B, "SEAT AND HEAD ARMOUR", P, true},
        {PlaneId::F4U1D, "PILOT ARMOUR, GLASS", P, true},
        {PlaneId::P51D, "HEAD AND BACK ARMOUR", P, true},
    }};
    int sealed = 0;
    for (const Row& row : rows) {
        const PlaneType& t = plane_type(row.plane);
        CAPTURE(std::string(t.id));
        sealed += row.sealed ? 1 : 0;
        // A save of the plane owning its old step, not fitted.
        const std::string id(t.id);
        Progress g;
        std::string errors;
        CHECK(from_progress(id + ".owned = 1\n" + id + ".armour = 1\n", g, errors));
        const PlaneProgress& p = g.nations[static_cast<std::size_t>(nation_slot(t.nation))]
                                     .planes[static_cast<std::size_t>(line_step(row.plane))];
        CHECK(fit_name(row.plane, FitPart::ArmourPilot, p.fitted.at(FitPart::ArmourPilot)) ==
              row.kit);
        const std::uint8_t zones = armour_zones(row.plane, p.fitted);
        CHECK((zones & ~zone_bit(FitPart::Tanks)) == row.zones);
        CHECK(((zones & zone_bit(FitPart::Tanks)) != 0) == row.sealed);
        // Owned (or free) in every zone it's fitted in.
        for (int z = 0; z < kArmourZones; ++z) {
            const FitPart zone = zone_part(z);
            CHECK((owns_fit(p, zone, p.fitted.at(zone)) ||
                   free_fit(row.plane, zone, p.fitted.at(zone))));
        }
    }
    CHECK(sealed == 14);
}

TEST_CASE("Each zone's ladder: NONE, the factory kit, then lightest first by what it costs") {
    for (const Nation nation : kRosterNations) {
        for (const PlaneId plane : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(plane).id));
            for (int z = 0; z < kArmourZones; ++z) {
                const FitPart zone = zone_part(z);
                CAPTURE(part_name(zone));
                const LadderOrder o = ladder_order(plane, zone);
                CHECK(o.step[0] == armour_none_step(plane, zone));
                float last = -1.0f;
                for (int row = 1; row < o.count; ++row) {
                    const ArmourStep* a =
                        armour_step(plane, zone, o.step[static_cast<std::size_t>(row)]);
                    REQUIRE(a != nullptr);
                    if (row == 1 && factory_fit(plane, zone, 0)) {
                        CHECK(a->factory);
                        continue;
                    }
                    CHECK(a->weight_lb >= last);
                    last = a->weight_lb;
                }
            }
        }
    }
}

TEST_CASE("The fitting screen: ARMOUR opens its zones; Left, BACK and Esc go up one level") {
    const PlaneId p = PlaneId::P40E;
    const Outfit l;
    Fitting f = open_fitting(p, 0, l, false);
    f.left_closes = true; // from a hangar: still, Left in the zones only goes up
    fitting_point(f, false, part_index(FitPart::Armour), l);
    CHECK(fitting_part(f) == FitPart::Armour);
    CHECK(fitting_side(f, 1, l) == FitAction::None);
    CHECK(f.in_zones);
    CHECK_FALSE(f.in_fits);
    CHECK(fitting_part(f) == FitPart::ArmourPilot);
    CHECK(fitting_rows(f) == kArmourZones);
    // The zone's ladder: NONE first, then the factory kit (owner, Q1).
    CHECK(fit_step_at(p, FitPart::ArmourPilot, 0) == armour_none_step(p, FitPart::ArmourPilot));
    CHECK(fit_step_at(p, FitPart::ArmourPilot, 1) == 0);
    CHECK(f.fit == 1); // its fitted row: the factory kit
    // Into PILOT's fits and back out to the zones.
    fitting_side(f, 1, l);
    CHECK(f.in_fits);
    CHECK(fitting_side(f, -1, l) == FitAction::None);
    CHECK(f.in_zones);
    CHECK_FALSE(f.in_fits);
    // Down to the zones' BACK: Enter there goes back to the parts, on ARMOUR.
    fitting_move(f, 99, l);
    CHECK(fitting_on_back(f));
    NationProgress n{Nation::US};
    const Rules r;
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None);
    CHECK_FALSE(f.in_zones);
    CHECK(fitting_part(f) == FitPart::Armour);
    // Esc: from a zone's fits to the zones, from the zones to the parts; then it closes.
    fitting_side(f, 1, l);
    fitting_side(f, 1, l);
    CHECK(f.in_fits);
    CHECK(fitting_back(f, l));
    CHECK(f.in_zones);
    CHECK_FALSE(f.in_fits);
    CHECK(fitting_back(f, l));
    CHECK_FALSE(f.in_zones);
    CHECK_FALSE(fitting_back(f, l));
    // Left on the zones never closes the screen, though it came from a hangar.
    fitting_side(f, 1, l);
    CHECK(fitting_side(f, -1, l) == FitAction::None);
    CHECK_FALSE(f.in_zones);
    CHECK(fitting_side(f, -1, l) == FitAction::Back); // from the parts it does (#298)
}

TEST_CASE("Fitting a kit from the screen fills its zones, and the preview shows it") {
    const PlaneId t = PlaneId::Typhoon1b;
    Outfit range;
    Fitting f = open_fitting(t, 0, range, true);
    fitting_point(f, false, part_index(FitPart::Armour), range);
    fitting_side(f, 1, range); // the zones, on PILOT
    fitting_side(f, 1, range); // PILOT's fits
    const int kit = step_named(t, FitPart::ArmourPilot, "780 LB EXTRA ARMOUR");
    fitting_point(f, true, fit_row_of(t, FitPart::ArmourPilot, kit), range);
    CHECK(armour_zones(t, fitting_preview(f, range)) ==
          (zone_bit(FitPart::ArmourPilot) | zone_bit(FitPart::ArmourEngine)));
    CHECK(fitting_select_training(f, range) == FitAction::Changed);
    CHECK(range.at(FitPart::ArmourEngine) ==
          kit_step_in(t, FitPart::ArmourPilot, kit, FitPart::ArmourEngine));
    CHECK(armour_summary(armour_zones(t, range)) == "2 ZONES");
}

TEST_CASE("Buying a kit in the campaign fits it in every zone it covers at once (#414)") {
    const Rules r;
    const PlaneId t = PlaneId::Typhoon1b;
    NationProgress n{Nation::UK};
    n.points = 100000;
    const int at = line_step(t);
    const auto i = static_cast<std::size_t>(at);
    n.planes[i].owned = true;
    Fitting f = open_fitting(t, at, n.planes[i].fitted, false);
    fitting_point(f, false, part_index(FitPart::Armour), n.planes[i].fitted);
    fitting_side(f, 1, n.planes[i].fitted); // the zones, on PILOT
    fitting_side(f, 1, n.planes[i].fitted); // PILOT's fits
    const int kit = step_named(t, FitPart::ArmourPilot, "780 LB EXTRA ARMOUR");
    fitting_point(f, true, fit_row_of(t, FitPart::ArmourPilot, kit), n.planes[i].fitted);
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::None); // asks
    CHECK(fitting_select(f, n, r.price, r.weapon) == FitAction::Changed);
    CHECK(n.points == 100000 - fit_price(t, FitPart::ArmourPilot, kit, r.price, r.weapon));
    CHECK(owns_fit(n.planes[i], FitPart::ArmourPilot, kit));
    CHECK(n.planes[i].fitted.at(FitPart::ArmourPilot) == kit);
    CHECK(n.planes[i].fitted.at(FitPart::ArmourEngine) ==
          kit_step_in(t, FitPart::ArmourPilot, kit, FitPart::ArmourEngine));
    CHECK(armour_summary(armour_zones(t, n.planes[i].fitted)) == "2 ZONES");
}
