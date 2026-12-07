#include "core/hangar.hpp"
#include "core/progress.hpp"
#include "core/score.hpp"
#include "core/upgrades.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "core/tuning.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// A world with the player and one enemy, to feed score_tick events.
World two_planes(const Rules& r) {
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P12E, 1000.0f, 1000.0f, 0.0f));
    w.bodies.push_back(new_plane(r, PlaneId::Ar65E, 1000.0f, 3000.0f, 180.0f));
    return w;
}

Event down(int who) {
    return Event{EventKind::EnemyDown, who, 0, 0.0f, 0.0f, 0.0f, 0.0f};
}

} // namespace

TEST_CASE("Flaps cut the stall speed of the planes that came without them, at any speed") {
    const Rules r;
    for (const Nation nation : {Nation::US, Nation::Germany}) {
        const FighterLine tree = fighter_line(nation);
        for (std::size_t step = 0; step < tree.size(); ++step) {
            const PlaneId id = tree[step];
            CAPTURE(std::string(plane_type(id).id));
            // From each line's third fighter on they came from the factory; the first two (the
            // biplanes) can fit them.
            CHECK(factory_flaps(id) == (step >= 2));
            CHECK(takes_flaps(id) == (step < 2));
            const auto fit = [&](UpgradeSet set) {
                return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade).flight;
            };
            const FlightParams stock = fit(0);
            const FlightParams flapped = fit(upgrade_bit(Upgrade::Flaps));
            const float share = takes_flaps(id) ? 0.89f : 1.0f;
            CHECK(stall_speed_at(flapped, 0.0f) == doctest::Approx(stock.stall_u_s * share));
            // In a turn too.
            CHECK(stall_speed_at(flapped, 60.0f) ==
                  doctest::Approx(stall_speed_at(stock, 60.0f) * share));
            CHECK(flapped.stall_u_s == stock.stall_u_s);
        }
    }
    CHECK_FALSE(takes_flaps(PlaneId::F22A));
    // The P-26A: 79 mph without them, 70 with.
    const FlightParams p26 = fit_plane(PlaneId::P26A, upgrade_bit(Upgrade::Flaps), r.flight,
                                       r.damage, r.scale, r.upgrade)
                                 .flight;
    CHECK(mph_of(p26.stall_u_s, r.scale) == doctest::Approx(79.0f));
    CHECK(mph_of(stall_speed_at(p26, 0.0f), r.scale) == doctest::Approx(70.3f).epsilon(0.005));
}

TEST_CASE("Flaps are bought like any upgrade, and a factory plane has nothing to buy") {
    const Rules r;
    NationProgress n;
    n.points = 10000;
    for (PlaneProgress& plane : n.planes) {
        plane.owned = true;
    }
    CHECK(r.price.flaps == 400);
    CHECK(upgrade_state(n, 0, Upgrade::Flaps, r.price) == BuyState::Open);
    CHECK(buy_upgrade(n, 0, Upgrade::Flaps, r.price));
    CHECK(n.points == 9600);
    CHECK(upgrade_state(n, 2, Upgrade::Flaps, r.price) == BuyState::Owned);
    CHECK_FALSE(buy_upgrade(n, 2, Upgrade::Flaps, r.price));
    CHECK(n.points == 9600);
    // Saved and read back.
    Progress g;
    g.nations[0] = n;
    Progress again;
    std::string errors;
    CHECK(from_progress(to_progress(g), again, errors));
    CHECK(has_upgrade(again.nations[0].planes[0].upgrades, Upgrade::Flaps));
    // Its row in the lists is the ninth, the last on a plane without a rear gunner.
    CHECK(upgrade_row(8).tiers[0] == Upgrade::Flaps);
    CHECK(std::string(upgrade_row_name(PlaneId::P26A, 8)) == "WING FLAPS");
    CHECK(upgrade_rows(PlaneId::P26A) == 9);
}

TEST_CASE("A chain raises the multiplier by a half each kill, up to x4") {
    const ScoreParams p;
    CHECK(chain_multiplier(1, p) == doctest::Approx(1.0f));
    CHECK(chain_multiplier(2, p) == doctest::Approx(1.5f));
    CHECK(chain_multiplier(3, p) == doctest::Approx(2.0f));
    CHECK(chain_multiplier(7, p) == doctest::Approx(4.0f));
    CHECK(chain_multiplier(20, p) == doctest::Approx(4.0f));
}

TEST_CASE("Fighters score 100 and bombers 250; kills within 20 s chain") {
    const Rules r;
    World w = two_planes(r);
    RunScore s;
    w.events = {down(1)};
    score_tick(s, w, r.score, kTickSeconds);
    CHECK(s.points == 100);
    CHECK(s.fighters == 1);
    w.events.clear();
    for (int i = 0; i < 19 * kTicksPerSecond; ++i) {
        score_tick(s, w, r.score, kTickSeconds);
    }
    CHECK(s.chain == 1); // still going
    w.events = {down(1)};
    score_tick(s, w, r.score, kTickSeconds);
    CHECK(s.points == 250); // 100 + 150
    w.events.clear();
    for (int i = 0; i < 21 * kTicksPerSecond; ++i) {
        score_tick(s, w, r.score, kTickSeconds);
    }
    CHECK(s.chain == 0); // gone
    score_kill(s, Role::Bomber, r.score);
    CHECK(s.points == 500);
    CHECK(s.bombers == 1);
}

TEST_CASE("Waves count as they arrive") {
    const Rules r;
    World w = two_planes(r);
    RunScore s;
    w.events = {Event{EventKind::WaveArrived, 1, -1, 0.0f, 0.0f, 0.0f, 1.0f}};
    score_tick(s, w, r.score, kTickSeconds);
    score_tick(s, w, r.score, kTickSeconds);
    CHECK(s.waves == 2);
}

TEST_CASE("Points are banked only at home, with the damage tier and wave bonuses") {
    const Rules r;
    Body b = new_plane(r, PlaneId::P12E, 0.0f, 0.0f, 180.0f);
    const DamageParams& d = plane_of(r, b).damage;
    CHECK(damage_share(b, d) == doctest::Approx(0.0f));
    RunScore s;
    s.points = 1000;
    s.waves = 6;
    b.outcome = Outcome::ReturnedHome;
    const Payout home = payout(s, b, d, r.score);
    CHECK(home.banked);
    CHECK(home.tier == DamageTier::Untouchable);
    CHECK(home.total == 2100);                           // 1000 x (1 + 0.5 + 0.6)
    CHECK(payout(s, b, d, r.score, true).total == 1050); // an SOS landing: half
    b.outcome = Outcome::ShotDown;
    CHECK(payout(s, b, d, r.score).total == 0);
    b.outcome = Outcome::ReturnedHome;
    // The pilot's wounds count among your hit points.
    const float pilot = d.wound_damage * static_cast<float>(d.pilot_wounds);
    b.damage.pilot = d.wound_damage;
    CHECK(damage_share(b, d) == doctest::Approx(d.wound_damage / (210.0f + pilot)));
    CHECK(payout(s, b, d, r.score).tier == DamageTier::Scratch);
    CHECK(payout(s, b, d, r.score).total == 1700); // 1000 x (1 + 0.1 + 0.6)
    b.damage.pilot = 0.0f;
    b.damage.fuselage = 0.0f; // 60 HP gone
    CHECK(damage_share(b, d) == doctest::Approx(60.0f / (210.0f + pilot)));
    CHECK(payout(s, b, d, r.score).tier == DamageTier::Torn);
    CHECK(payout(s, b, d, r.score).total == 1850);
}

TEST_CASE("Each damage tier has its range, name and bonus") {
    const ScoreParams p;
    CHECK(tier_of(0.0f) == DamageTier::Untouchable);
    CHECK(tier_of(0.01f) == DamageTier::Scratch);
    CHECK(tier_of(0.199f) == DamageTier::Scratch);
    CHECK(tier_of(0.2f) == DamageTier::Torn);
    CHECK(tier_of(0.4f) == DamageTier::Pieces);
    CHECK(tier_of(0.6f) == DamageTier::Beyond);
    CHECK(tier_of(1.0f) == DamageTier::Beyond);
    CHECK(std::string(tier_name(DamageTier::Untouchable)) == "UNTOUCHABLE");
    CHECK(std::string(tier_name(DamageTier::Scratch)) == "JUST A SCRATCH");
    CHECK(std::string(tier_name(DamageTier::Torn)) == "BATTLE TORN");
    CHECK(std::string(tier_name(DamageTier::Pieces)) == "SHOT TO PIECES");
    CHECK(std::string(tier_name(DamageTier::Beyond)) == "BEYOND REPAIR");
    CHECK(tier_bonus(DamageTier::Untouchable, p) == doctest::Approx(0.5f));
    CHECK(tier_bonus(DamageTier::Scratch, p) == doctest::Approx(0.1f));
    CHECK(tier_bonus(DamageTier::Torn, p) == doctest::Approx(0.25f));
    CHECK(tier_bonus(DamageTier::Pieces, p) == doctest::Approx(0.5f));
    CHECK(tier_bonus(DamageTier::Beyond, p) == doctest::Approx(1.0f));
}

TEST_CASE("A plane falling over the south edge isn't home") {
    const Rules r;
    Body b = new_plane(r, PlaneId::P12E, 100.0f, 10.0f, 180.0f);
    b.z = 100.0f;
    b.damage.going_down = true;
    b.y = -5.0f;
    apply_edges(b, r.edge, kTickSeconds);
    CHECK(b.outcome == Outcome::Flying);
    b.damage.going_down = false;
    apply_edges(b, r.edge, kTickSeconds);
    CHECK(b.outcome == Outcome::ReturnedHome);
    CHECK(got_home(b));
}

TEST_CASE("Each upgrade changes what it says, on every fighter") {
    const Rules r;
    // The pilot's rounds a minute, every gun an entry stands for counted in its rate.
    const auto fire = [](const PlaneRules& p) {
        float rpm = 0.0f;
        for (int g = 0; g < p.gun_count; ++g) {
            const GunSpec& gun = p.guns[static_cast<std::size_t>(g)];
            rpm += gun.mount == Mount::Fixed ? gun.rpm : 0.0f;
        }
        return rpm;
    };
    for (const Nation nation : {Nation::US, Nation::Germany, Nation::UK}) {
        for (const PlaneId id : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(id).id));
            const auto fit = [&](UpgradeSet set) {
                return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
            };
            const PlaneRules stock = fit(0);
            CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);

            // More guns, a heavier one (a .50 or a cannon in a gun's place), more fire, or more
            // rounds (the Beaufighter's belt-fed Hispanos, #246).
            const PlaneRules guns = fit(upgrade_bit(Upgrade::Guns));
            bool heavier = false;
            for (int g = 0; g < std::min(guns.gun_count, stock.gun_count); ++g) {
                // By the damage a hit does: the enum's order isn't size order (#265).
                const auto hit = [&r](const PlaneRules& p, int gun) {
                    return r.weapon
                        .calibres[static_cast<std::size_t>(
                            p.guns[static_cast<std::size_t>(gun)].calibre)]
                        .damage;
                };
                heavier = heavier || hit(guns, g) > hit(stock, g);
            }
            const auto rounds = [](const PlaneRules& p) {
                int n = 0;
                for (int g = 0; g < p.gun_count; ++g) {
                    n += p.guns[static_cast<std::size_t>(g)].rounds;
                }
                return n;
            };
            const bool better_gun = guns.gun_count > stock.gun_count || heavier ||
                                    fire(guns) > fire(stock) || rounds(guns) > rounds(stock);
            // The F4F-4's is a trade the owner chose (#246, F3): the FM-1's four guns, firing
            // for longer. The P-40E's guns are its factory fit, with nothing to buy (E3).
            CHECK((better_gun || id == PlaneId::F4F4 || factory_fit(id, Upgrade::Guns)));

            const PlaneRules engine = fit(upgrade_bit(Upgrade::Engine));
            CHECK(engine.flight.max_level_u_s ==
                  doctest::Approx(stock.flight.max_level_u_s * 1.10f));
            CHECK(best_climb(engine.flight) ==
                  doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));

            const PlaneRules fuel = fit(upgrade_bit(Upgrade::Fuel));
            CHECK(fuel.flight.tank_s == doctest::Approx(stock.flight.tank_s * 1.45f));

            const PlaneRules armour = fit(upgrade_bit(Upgrade::Armour));
            // Armour from the factory is in effect already (owner, C6): nothing more to fit.
            const PlaneRules bare =
                fit_plane(PlaneId::P12E, 0, r.flight, r.damage, r.scale, r.upgrade);
            const float before =
                factory_armour(id) ? bare.damage.wound_damage : stock.damage.wound_damage;
            const float leak_before =
                factory_armour(id) ? bare.damage.leak_tank_s : stock.damage.leak_tank_s;
            CHECK(armour.damage.wound_damage == doctest::Approx(before * 2.0f));
            const bool sealed = id == PlaneId::P36A || id == PlaneId::P40B || factory_armour(id);
            CHECK(armour.damage.leak_tank_s ==
                  doctest::Approx(leak_before * (sealed ? 2.0f : 1.0f)));

            const PlaneRules bombs = fit(upgrade_bit(Upgrade::Bombs));
            CHECK(static_cast<float>(bombs.bombs) * bombs.bomb_lb >
                  static_cast<float>(stock.bombs) * stock.bomb_lb);

            const PlaneRules sight = fit(upgrade_bit(Upgrade::Sight));
            CHECK(sight.flight == stock.flight);
            CHECK(std::string(upgrade_info(id, Upgrade::Sight).label) == "BOMB SIGHT");
            for (int u = 0; u < kUpgrades; ++u) {
                if (static_cast<Upgrade>(u) == Upgrade::RearGunner && !takes_rear_gunner(id)) {
                    continue; // the row isn't shown (#246)
                }
                const std::string label = upgrade_info(id, static_cast<Upgrade>(u)).label;
                CAPTURE(label);
                CHECK(label.size() > 0u);
                CHECK(label.size() <= 24u); // the most the hangar's row has room for
            }
        }
    }
}

TEST_CASE("A body with a fit flies the upgraded plane") {
    Rules r;
    const int fit = r.add_fit({PlaneId::P26A, upgrade_bit(Upgrade::Guns)});
    const Body mine = new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f, fit);
    const Body stock = new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f);
    CHECK(mine.loadout.guns[1].rounds == 200); // the .50
    CHECK(stock.loadout.guns[1].rounds == 500);
    CHECK(plane_of(r, mine).guns[1].calibre == Calibre::Heavy);
    CHECK(plane_of(r, stock).guns[1].calibre == Calibre::Rifle);
    r.rederive(); // a tuning change keeps the fit
    CHECK(plane_of(r, mine).guns[1].calibre == Calibre::Heavy);
}

TEST_CASE("Planes are open by points in any order, upgrades only for planes you own") {
    const Prices p;
    NationProgress n;
    CHECK(n.planes[0].owned);
    CHECK(plane_state(n, 1, p) == BuyState::TooDear);
    n.points = 20000;
    CHECK(plane_state(n, 2, p) == BuyState::Open); // no need for step 1 first
    CHECK(plane_state(n, static_cast<int>(fighter_line(n.nation).size()), p) ==
          BuyState::Locked); // past the end of the line
    CHECK(upgrade_state(n, 1, Upgrade::Guns, p) == BuyState::Locked);
    CHECK(buy_plane(n, 1, p));
    CHECK(n.points == 17000);
    CHECK_FALSE(buy_plane(n, 1, p)); // once
    CHECK(buy_plane(n, 2, p));
    CHECK(n.points == 9000);
    CHECK(buy_upgrade(n, 1, Upgrade::Sight, p));
    CHECK(n.points == 8700);
    CHECK_FALSE(buy_upgrade(n, 1, Upgrade::Sight, p));
    CHECK(has_upgrade(n.planes[1].upgrades, Upgrade::Sight));
    CHECK_FALSE(has_upgrade(n.planes[0].upgrades, Upgrade::Sight)); // that plane only
}

TEST_CASE("progress.txt keeps points, planes and upgrades for both nations") {
    Progress g;
    g.nations[0].points = 450;
    g.nations[0].planes[1].owned = true;
    g.nations[0].flying = 1;
    g.nations[0].planes[1].upgrades =
        static_cast<UpgradeSet>(upgrade_bit(Upgrade::Guns) | upgrade_bit(Upgrade::Sight));
    g.nations[1].points = 12;
    g.nations[1].planes[0].upgrades = upgrade_bit(Upgrade::Fuel);
    Progress back;
    std::string errors;
    CHECK(from_progress(to_progress(g), back, errors));
    CHECK(errors.empty());
    CHECK(back == g);
    Progress odd;
    CHECK_FALSE(from_progress("us.points = lots\nzzz = 1\nus.flying = p36a\n", odd, errors));
    CHECK(odd.nations[0].points == 0);
    CHECK(odd.nations[0].flying == 0); // not owned
}

TEST_CASE("The hangar buys with two presses, and moving cancels") {
    const Prices p;
    NationProgress n;
    n.points = 3500;
    Hangar h = open_hangar(n);
    CHECK(h.row == 0);
    hangar_move(h, 1); // the second plane
    CHECK(h.step == 1);
    CHECK(hangar_select(h, n, p) == HangarAction::None); // asks
    CHECK(h.confirm);
    CHECK(h.row == 1); // still on the plane until it's bought
    hangar_move(h, 1);
    hangar_move(h, -1); // moved: the question is gone
    CHECK_FALSE(h.confirm);
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(hangar_select(h, n, p) == HangarAction::Changed);
    CHECK(n.planes[1].owned);
    CHECK(n.flying == 1);
    CHECK(h.row == kHangarFly); // bought: on to Fly
    CHECK(h.step == 1);         // still showing its upgrades
    CHECK(n.points == 500);
    // An upgrade of the shown plane: the sight (300).
    hangar_point(h, kHangarUpgrades + static_cast<int>(Upgrade::Sight));
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(hangar_select(h, n, p) == HangarAction::Changed);
    CHECK(n.points == 200);
    // Back to the first plane: choosing it just selects it.
    hangar_point(h, 0);
    CHECK(hangar_select(h, n, p) == HangarAction::Changed);
    CHECK(n.flying == 0);
    CHECK(h.row == kHangarFly);
    // The one already chosen: nothing changes, and the cursor still goes to Fly.
    hangar_point(h, 0);
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(h.row == kHangarFly);
    // One you can't have yet leaves the cursor where it is.
    hangar_point(h, 2);
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(h.row == 2);
    hangar_point(h, kHangarFly);
    CHECK(hangar_select(h, n, p) == HangarAction::Fly);
    hangar_point(h, kHangarReset);
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(hangar_select(h, n, p) == HangarAction::Changed);
    CHECK(n == NationProgress{});
    hangar_point(h, kHangarQuit);
    CHECK(hangar_select(h, n, p) == HangarAction::Quit);
}

TEST_CASE("The plane screen: two columns under a nation tab") {
    NationProgress n;
    // A line all on one page, so no page row sits under the tab.
    constexpr std::array<PlaneId, 3> one_page{PlaneId::P12E, PlaneId::P26A, PlaneId::P36A};
    Hangar h = hangar_on(one_page, 0);
    hangar_move(h, -1); // up from the top: the tab
    CHECK(h.row == kHangarNation);
    CHECK(hangar_side(h, 1) == HangarAction::NextNation);
    CHECK(hangar_side(h, -1) == HangarAction::PrevNation);
    CHECK(hangar_select(h, n, Prices{}) == HangarAction::NextNation);
    CHECK(h.row == kHangarNation);
    hangar_move(h, 1);
    CHECK(h.row == 0);
    hangar_move(h, 4); // down the left column: planes, Fly, Reset
    CHECK(h.row == kHangarReset);
    CHECK(hangar_side(h, 1) == HangarAction::None); // over to the upgrades
    CHECK(h.row == kHangarUpgrades);
    hangar_move(h, 2);
    CHECK(h.row == kHangarUpgrades + 2);
    hangar_side(h, 1); // already on the right: stays
    CHECK(h.row == kHangarUpgrades + 2);
    hangar_side(h, -1); // back where you were on the left
    CHECK(h.row == kHangarReset);
    hangar_side(h, 1);
    CHECK(h.row == kHangarUpgrades + 2); // and where you were on the right
    hangar_move(h, -3);                  // up past the top of the upgrades: the tab
    CHECK(h.row == kHangarNation);
    hangar_move(h, -1); // and round to the bottom of the left column
    CHECK(h.row == kHangarQuit);
    hangar_move(h, 1);
    CHECK(h.row == kHangarNation);
}

TEST_CASE("The training plane screen: everything free, Rules in Reset's place") {
    RangeSetup s;
    s.plane = static_cast<int>(PlaneId::He51B);
    Hangar h = open_training_hangar(Nation::Germany, s);
    CHECK(h.training);
    CHECK(h.row == 1); // on the plane you practise in
    hangar_point(h, 2);
    CHECK(hangar_select_training(h, s) == HangarAction::Changed);
    CHECK(s.plane == static_cast<int>(PlaneId::Bf109B));
    CHECK(h.row == kHangarFly); // picked: on to Fly
    CHECK(h.step == 2);
    hangar_side(h, 1);
    CHECK(hangar_select_training(h, s) == HangarAction::Changed);
    CHECK(has_upgrade(s.upgrades, static_cast<Upgrade>(0)));
    hangar_select_training(h, s);
    CHECK_FALSE(has_upgrade(s.upgrades, static_cast<Upgrade>(0)));
    hangar_side(h, -1); // back to Fly, which flies the range at once (#234)
    CHECK(h.row == kHangarFly);
    CHECK(hangar_select_training(h, s) == HangarAction::Fly);
    // Rules, between Fly and Quit, opens the range's options; nothing is changed by it.
    const RangeSetup before = s;
    hangar_move(h, 1);
    CHECK(h.row == kHangarRules);
    CHECK(hangar_select_training(h, s) == HangarAction::Rules);
    CHECK(s == before);
    hangar_move(h, 1);
    CHECK(h.row == kHangarQuit);
    CHECK(hangar_select_training(h, s) == HangarAction::Quit);
    hangar_point(h, kHangarRules); // the mouse reaches it too
    CHECK(h.row == kHangarRules);
}

TEST_CASE("Points, prices and upgrade strength are in the tuning file") {
    Tuning t;
    std::string errors;
    CHECK(from_tuning("price.step2 = 1000\nscore.chain_max = 6\nupgrade.engine_speed = 1.2\n", t,
                      errors));
    CHECK(t.rules.price.step2 == 1000);
    CHECK(t.rules.score.chain_max == doctest::Approx(6.0f));
    CHECK(t.rules.upgrade.engine_speed == doctest::Approx(1.2f));
}

TEST_CASE("Ammunition boxes: half as many rounds again a tier, for every gun the pilot fires") {
    const Rules r;
    const auto total = [&](PlaneId id, UpgradeSet set) {
        const PlaneRules p = fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
        int n = 0;
        for (int g = 0; g < p.gun_count; ++g) {
            n += p.guns[static_cast<std::size_t>(g)].rounds;
        }
        return n;
    };
    const UpgradeSet larger = upgrade_bit(Upgrade::Ammo);
    const auto both = static_cast<UpgradeSet>(larger | upgrade_bit(Upgrade::Ammo2));
    CHECK(total(PlaneId::P12E, 0) == 1200);
    CHECK(total(PlaneId::P12E, larger) == 1800);
    CHECK(total(PlaneId::P12E, both) == 2400);
    CHECK(total(PlaneId::P26A, both) == 2000);
    // The guns the guns upgrade adds get them too.
    const UpgradeSet guns = upgrade_bit(Upgrade::Guns);
    CHECK(total(PlaneId::Bf109B, guns) == 1840);
    CHECK(total(PlaneId::Bf109B, static_cast<UpgradeSet>(guns | larger)) == 2760);
    CHECK(total(PlaneId::Bf109B, static_cast<UpgradeSet>(guns | both)) == 3680);
    // The second does nothing by itself, and the counter's five digits hold the most there is.
    CHECK(total(PlaneId::P12E, upgrade_bit(Upgrade::Ammo2)) == 1200);
    for (const Nation nation : {Nation::US, Nation::Germany}) {
        for (const PlaneId id : fighter_line(nation)) {
            CHECK(total(id, kAllUpgrades) <= 99999);
        }
    }
}

TEST_CASE("The extra ammunition boxes go on the larger ones: bought, fitted and saved so") {
    const Rules r;
    Progress g;
    NationProgress& n = g.nations[0];
    n.planes[0].owned = true;
    n.points = 100000;
    CHECK(upgrade_price(Upgrade::Ammo, r.price) == 500);
    CHECK(upgrade_price(Upgrade::Ammo2, r.price) == 800);
    CHECK(upgrade_state(n, 0, Upgrade::Ammo2, r.price) == BuyState::Locked);
    buy_upgrade(n, 0, Upgrade::Ammo, r.price);
    CHECK(upgrade_state(n, 0, Upgrade::Ammo2, r.price) == BuyState::Open);
    buy_upgrade(n, 0, Upgrade::Ammo2, r.price);

    // The two above the eighth bit survive a save, and an old save still loads.
    Progress back;
    std::string errors;
    CHECK(from_progress(to_progress(g), back, errors));
    CHECK(back.nations[0].planes[0].upgrades == n.planes[0].upgrades);
    CHECK(has_upgrade(back.nations[0].planes[0].upgrades, Upgrade::Ammo2));

    Upgrade u = Upgrade::Guns;
    CHECK(parse_upgrade("ammo2", u));
    CHECK(u == Upgrade::Ammo2);
}

TEST_CASE("The upgrade lists have up to ten rows: tiers stack on one, with a mark each") {
    CHECK(kUpgradeRows == 10);
    // The tenth, REAR GUNNER, shows only on a plane that carried one (#246).
    CHECK(upgrade_row(9).tiers[0] == Upgrade::RearGunner);
    CHECK(upgrade_rows(false) == 9);
    CHECK(upgrade_rows(true) == 10);
    int tiers = 0;
    UpgradeSet seen = 0;
    for (int row = 0; row < kUpgradeRows; ++row) {
        const UpgradeRow r = upgrade_row(row);
        tiers += r.count;
        for (int i = 0; i < r.count; ++i) {
            seen =
                static_cast<UpgradeSet>(seen | upgrade_bit(r.tiers[static_cast<std::size_t>(i)]));
        }
    }
    CHECK(tiers == kUpgrades); // every upgrade on exactly one row
    CHECK(seen == kAllUpgrades);
    CHECK(std::string(upgrade_row_name(PlaneId::P12E, 7)) == "AMMO BOXES");
    CHECK(std::string(upgrade_row_name(PlaneId::P12E, 6)) == "FIRE SUPPRESSION");
    CHECK(std::string(upgrade_row_name(PlaneId::P12E, 5)) == "BOMB SIGHT");

    const UpgradeSet one = upgrade_bit(Upgrade::Ammo);
    CHECK(tier_marks(0, 7) == "[ ][ ]");
    CHECK(tier_marks(one, 7) == "[x][ ]");
    CHECK(tier_marks(kAllUpgrades, 7) == "[x][x]");
    CHECK(tier_marks(kAllUpgrades, 0).empty());
    CHECK(next_tier(0, 7) == Upgrade::Ammo);
    CHECK(next_tier(one, 7) == Upgrade::Ammo2);
    CHECK(next_tier(kAllUpgrades, 7) == Upgrade::Ammo2);

    // Training: none, tier 1, tier 2, none; and the other way. Other rows are left alone.
    const UpgradeSet guns = upgrade_bit(Upgrade::Guns);
    UpgradeSet s = cycle_row(guns, 7, 1);
    CHECK(s == (guns | one));
    s = cycle_row(s, 7, 1);
    CHECK(tiers_fitted(s, 7) == 2);
    CHECK(cycle_row(s, 7, 1) == guns);
    CHECK(tiers_fitted(cycle_row(guns, 7, -1), 7) == 2);
    CHECK(cycle_row(guns, 0, 1) == 0); // one tier: on and off

    CHECK(tier_text(Upgrade::Ammo, 0.5f) == "TIER 1: +50% ROUNDS.");
    CHECK(tier_text(Upgrade::Ammo2, 0.5f) == "TIER 2: +100% ROUNDS IN ALL.");
    CHECK(tier_text(Upgrade::Guns, 0.5f).empty());
    // The line under the hangar holds the longest of them.
    for (const Upgrade u : {Upgrade::Suppression, Upgrade::Bottle, Upgrade::Ammo, Upgrade::Ammo2}) {
        CHECK((tier_text(u, 0.5f) + " NEED 9,999 MORE POINTS").size() <= 60u);
    }
}

TEST_CASE("In the hangar one row buys its tiers in turn") {
    NationProgress n;
    n.planes[0].owned = true;
    n.points = 5000;
    const Prices p;
    Hangar h = open_hangar(n);
    hangar_point(h, kHangarUpgrades + 7);
    CHECK(hangar_select(h, n, p) == HangarAction::None); // asks first
    CHECK(hangar_select(h, n, p) == HangarAction::Changed);
    CHECK(tiers_fitted(n.planes[0].upgrades, 7) == 1);
    CHECK(n.points == 4500);
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(hangar_select(h, n, p) == HangarAction::Changed);
    CHECK(tiers_fitted(n.planes[0].upgrades, 7) == 2);
    CHECK(n.points == 3700);
    CHECK(hangar_select(h, n, p) == HangarAction::None); // nothing left on the row
    CHECK(n.points == 3700);
    CHECK(kHangarFly == kHangarUpgrades + kUpgradeRows);
}

TEST_CASE("The UK's first fighters take the owner's approved upgrades (#250)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    struct Row {
        Upgrade u;
        const char* label;
        bool real;
    };
    const auto rows = [](PlaneId id, std::initializer_list<Row> want) {
        for (const Row& row : want) {
            CAPTURE(row.label);
            CHECK(std::string(upgrade_info(id, row.u).label) == row.label);
            CHECK(upgrade_info(id, row.u).real == row.real);
        }
    };
    rows(PlaneId::Fury1, {{Upgrade::Guns, "2 WING .303S (YUGOSLAV)", true},
                          {Upgrade::Engine, "640 HP ENGINE (FURY II)", true},
                          {Upgrade::Fuel, "BELLY TANK", false},
                          {Upgrade::Armour, "SEAT ARMOUR PLATE", false},
                          {Upgrade::Bombs, "4 x 20 LB BOMBS (NIMROD)", true},
                          {Upgrade::Flaps, "WING FLAPS", false}});
    rows(PlaneId::Gauntlet2, {{Upgrade::Guns, "2 WING BROWNINGS", false},
                              {Upgrade::Engine, "MERCURY IX ENGINE", false},
                              {Upgrade::Fuel, "BELLY TANK", false},
                              {Upgrade::Armour, "SEAT ARMOUR PLATE", false},
                              {Upgrade::Bombs, "4 x 20 LB BOMBS", true},
                              {Upgrade::Flaps, "WING FLAPS", false}});
    rows(PlaneId::Gladiator1, {{Upgrade::Guns, "BROWNING GUNS (MK I)", true},
                               {Upgrade::Engine, "MERCURY VIIIA (MK II)", true},
                               {Upgrade::Fuel, "BELLY TANK", false},
                               {Upgrade::Armour, "SEAT ARMOUR PLATE", false},
                               {Upgrade::Bombs, "4 x 12 KG BOMBS (F 19)", true},
                               {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory

    const auto gun = [](const PlaneRules& p, int g) { return p.guns[static_cast<std::size_t>(g)]; };
    // The Fury: the Yugoslav pair under the lower wings, beside its Vickers.
    const PlaneRules fury = fit(PlaneId::Fury1, upgrade_bit(Upgrade::Guns));
    REQUIRE(fury.gun_count == 4);
    CHECK(gun(fury, 0) == plane_type(PlaneId::Fury1).guns[0]);
    CHECK(gun(fury, 1) == plane_type(PlaneId::Fury1).guns[1]);
    // The Gauntlet: the Gladiator's wing Brownings at the inner struts.
    const PlaneRules gauntlet = fit(PlaneId::Gauntlet2, upgrade_bit(Upgrade::Guns));
    REQUIRE(gauntlet.gun_count == 4);
    CHECK(gun(gauntlet, 0) == plane_type(PlaneId::Gauntlet2).guns[0]);
    // The Gladiator: four Brownings in place of the Vickers and the Lewis guns.
    const PlaneRules gladiator = fit(PlaneId::Gladiator1, upgrade_bit(Upgrade::Guns));
    REQUIRE(gladiator.gun_count == 4);
    struct Want {
        const PlaneRules* plane;
        int g;
        float rpm;
        int rounds;
        float side;
    };
    for (const Want& w :
         {Want{&fury, 2, 1000.0f, 500, -4.0f}, Want{&fury, 3, 1000.0f, 500, 4.0f},
          Want{&gauntlet, 2, 1140.0f, 400, -4.9f}, Want{&gauntlet, 3, 1140.0f, 400, 4.9f},
          Want{&gladiator, 0, 1000.0f, 600, -1.1f}, Want{&gladiator, 1, 1000.0f, 600, 1.1f},
          Want{&gladiator, 2, 1150.0f, 400, -4.84f}, Want{&gladiator, 3, 1150.0f, 400, 4.84f}}) {
        CAPTURE(w.g);
        const GunSpec g = gun(*w.plane, w.g);
        CHECK(g.calibre == Calibre::Rifle);
        CHECK(g.mount == Mount::Fixed);
        CHECK(g.rpm == doctest::Approx(w.rpm));
        CHECK(g.rounds == w.rounds);
        CHECK(g.side_u == doctest::Approx(w.side));
    }

    for (const auto& [id, bomb_lb] :
         {std::pair{PlaneId::Fury1, 20.0f}, std::pair{PlaneId::Gauntlet2, 20.0f},
          std::pair{PlaneId::Gladiator1, 26.46f}}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneRules stock = fit(id, 0);
        CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);
        const PlaneRules engine = fit(id, upgrade_bit(Upgrade::Engine));
        CHECK(engine.flight.max_level_u_s == doctest::Approx(stock.flight.max_level_u_s * 1.10f));
        CHECK(best_climb(engine.flight) ==
              doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));
        CHECK(fit(id, upgrade_bit(Upgrade::Fuel)).flight.tank_s ==
              doctest::Approx(stock.flight.tank_s * 1.45f));
        const PlaneRules armour = fit(id, upgrade_bit(Upgrade::Armour));
        CHECK(armour.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
        CHECK(armour.damage.leak_tank_s == doctest::Approx(stock.damage.leak_tank_s));
        const PlaneRules bombs = fit(id, upgrade_bit(Upgrade::Bombs));
        CHECK(stock.bombs == 0);
        CHECK(bombs.bombs == 4);
        CHECK(bombs.bomb_lb == doctest::Approx(bomb_lb));
        // Flaps: the Fury and Gauntlet can fit them; the Gladiator's came from the factory and
        // its 53 mph stall counts them.
        const bool factory = id == PlaneId::Gladiator1;
        CHECK(factory_flaps(id) == factory);
        CHECK(takes_flaps(id) == !factory);
        const FlightParams flapped = fit(id, upgrade_bit(Upgrade::Flaps)).flight;
        CHECK(stall_speed_at(flapped, 0.0f) ==
              doctest::Approx(stock.flight.stall_u_s * (factory ? 1.0f : 0.89f)));
        // The five-digit counter holds every round, with all the upgrades.
        const PlaneRules all = fit(id, kAllUpgrades);
        int rounds = 0;
        for (int g = 0; g < all.gun_count; ++g) {
            rounds += all.guns[static_cast<std::size_t>(g)].rounds;
        }
        CHECK(rounds <= 99999);
    }
}

TEST_CASE("The Hurricane and Spitfire take the owner's approved upgrades (#250)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    struct Row {
        Upgrade u;
        const char* label;
        bool real;
    };
    const auto rows = [](PlaneId id, std::initializer_list<Row> want) {
        for (const Row& row : want) {
            CAPTURE(row.label);
            CHECK(std::string(upgrade_info(id, row.u).label) == row.label);
            CHECK(upgrade_info(id, row.u).real == row.real);
        }
    };
    rows(PlaneId::Hurricane1, {{Upgrade::Guns, "12 BROWNINGS (IIB)", true},
                               {Upgrade::Engine, "100 OCTANE, 12 LB BOOST", true},
                               {Upgrade::Fuel, "2 x 40 GAL WING TANKS", true},
                               {Upgrade::Armour, "ARMOUR, ARMOURED SCREEN", true},
                               {Upgrade::Bombs, "2 x 250 LB BOMBS (IIB)", true},
                               {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory
    rows(PlaneId::Spitfire1, {{Upgrade::Guns, "20 MM CANNON (MK IB)", true},
                              {Upgrade::Engine, "+12 LB BOOST (100 OCT)", true},
                              {Upgrade::Fuel, "40 GAL TANK (MK II LR)", true},
                              {Upgrade::Armour, "SEAT AND HEAD ARMOUR", true},
                              {Upgrade::Bombs, "2 x 250 LB WING BOMBS", false},
                              {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory

    // The Hurricane IIB's twelve-gun wing: each pair becomes three Brownings in its place, at
    // three times one gun's 1,150 rounds a minute and 334 rounds.
    const PlaneRules iib = fit(PlaneId::Hurricane1, upgrade_bit(Upgrade::Guns));
    REQUIRE(iib.gun_count == 4);
    int barrels = 0;
    for (int g = 0; g < iib.gun_count; ++g) {
        CAPTURE(g);
        const GunSpec& gun = iib.guns[static_cast<std::size_t>(g)];
        CHECK(gun.calibre == Calibre::Rifle);
        CHECK(gun.mount == Mount::Fixed);
        CHECK(gun.rpm == doctest::Approx(3450.0f));
        CHECK(gun.rounds == 1002);
        CHECK(gun.barrels == 3);
        CHECK(gun.side_u ==
              doctest::Approx(
                  plane_type(PlaneId::Hurricane1).guns[static_cast<std::size_t>(g)].side_u));
        barrels += gun.barrels;
    }
    CHECK(barrels == 12);
    // The Spitfire IB: a 20 mm cannon with its 60-round drum for each inner pair; the outer pairs
    // stay, with the "b" wing's 350 rounds a gun.
    const PlaneRules ib = fit(PlaneId::Spitfire1, upgrade_bit(Upgrade::Guns));
    REQUIRE(ib.gun_count == 4);
    for (int g = 0; g < 2; ++g) {
        CAPTURE(g);
        const GunSpec& cannon = ib.guns[static_cast<std::size_t>(g)];
        CHECK(cannon.calibre == Calibre::Cannon20);
        CHECK(cannon.mount == Mount::Fixed);
        CHECK(cannon.rpm == doctest::Approx(650.0f));
        CHECK(cannon.rounds == 60);
        CHECK(cannon.barrels == 1);
        CHECK(cannon.side_u == doctest::Approx(g == 0 ? -5.4f : 5.4f));
        const GunSpec& outer = ib.guns[static_cast<std::size_t>(g + 2)];
        CHECK(outer.calibre == Calibre::Rifle);
        CHECK(outer.rpm == doctest::Approx(2300.0f));
        CHECK(outer.rounds == 700);
        CHECK(outer.barrels == 2);
        CHECK(outer.side_u == doctest::Approx(g == 0 ? -8.7f : 8.7f));
    }

    for (const PlaneId id : {PlaneId::Hurricane1, PlaneId::Spitfire1}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneRules stock = fit(id, 0);
        CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);
        const PlaneRules engine = fit(id, upgrade_bit(Upgrade::Engine));
        CHECK(engine.flight.max_level_u_s == doctest::Approx(stock.flight.max_level_u_s * 1.10f));
        CHECK(best_climb(engine.flight) ==
              doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));
        CHECK(fit(id, upgrade_bit(Upgrade::Fuel)).flight.tank_s ==
              doctest::Approx(stock.flight.tank_s * 1.45f));
        const PlaneRules armour = fit(id, upgrade_bit(Upgrade::Armour));
        CHECK(armour.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
        CHECK(armour.damage.leak_tank_s == doctest::Approx(stock.damage.leak_tank_s));
        // Two 250 lb bombs.
        const PlaneRules bombs = fit(id, upgrade_bit(Upgrade::Bombs));
        CHECK(stock.bombs == 0);
        CHECK(bombs.bombs == 2);
        CHECK(bombs.bomb_lb == doctest::Approx(250.0f));
        // Flaps from the factory, counted in their stall speeds: fitting them changes nothing.
        CHECK(factory_flaps(id));
        CHECK_FALSE(takes_flaps(id));
        CHECK(stall_speed_at(fit(id, upgrade_bit(Upgrade::Flaps)).flight, 0.0f) ==
              doctest::Approx(stock.flight.stall_u_s));
        // The five-digit counter holds every round, with all the upgrades.
        const PlaneRules all = fit(id, kAllUpgrades);
        int rounds = 0;
        for (int g = 0; g < all.gun_count; ++g) {
            rounds += all.guns[static_cast<std::size_t>(g)].rounds;
        }
        CHECK(rounds <= 99999);
    }
}

TEST_CASE("Germany's fighters of 1939-42 take the owner's approved upgrades (#246)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    struct Row {
        Upgrade u;
        const char* label;
    };
    // Every row a real fit of the type or a close variant (design/planes/<id>.md, owner
    // 2026-12-04), and the flaps from the factory.
    const auto rows = [](PlaneId id, std::initializer_list<Row> want) {
        for (const Row& row : want) {
            CAPTURE(row.label);
            CHECK(std::string(upgrade_info(id, row.u).label) == row.label);
            CHECK(upgrade_info(id, row.u).real);
        }
        for (int u = 0; u < kUpgrades; ++u) {
            if (static_cast<Upgrade>(u) == Upgrade::RearGunner && !takes_rear_gunner(id)) {
                continue; // the row isn't shown (#246)
            }
            const std::string label = upgrade_info(id, static_cast<Upgrade>(u)).label;
            CAPTURE(label);
            CHECK(label.size() > 0u);
            CHECK(label.size() <= 24u); // the most the hangar's row has room for
        }
    };
    rows(PlaneId::Bf109E3, {{Upgrade::Guns, "MOTOR CANNON MG FF (E-2)"},
                            {Upgrade::Engine, "DB 601N ENGINE (E-4/N)"},
                            {Upgrade::Fuel, "300 L DROP TANK (E-7)"},
                            {Upgrade::Armour, "HEAD AND BACK ARMOUR"},
                            {Upgrade::Bombs, "SC 250 BOMB (E-4/B)"},
                            {Upgrade::Flaps, "WING FLAPS"}});
    rows(PlaneId::Bf109F4, {{Upgrade::Guns, "2 MG 151 GONDOLAS (R1)"},
                            {Upgrade::Engine, "1.42 ATA, 1350 PS"},
                            {Upgrade::Fuel, "300 L DROP TANK"},
                            {Upgrade::Armour, "ARMOUR GLASS, TANK PLATE"},
                            {Upgrade::Bombs, "SC 250 BOMB (F-4/B)"},
                            {Upgrade::Flaps, "WING FLAPS"}});
    rows(PlaneId::Fw190A3, {{Upgrade::Guns, "MG 151/20 OUTBOARD (A-6)"},
                            {Upgrade::Engine, "FULL POWER (1.42 ATA)"},
                            {Upgrade::Fuel, "300 L DROP TANK"},
                            {Upgrade::Armour, "EXTRA ARMOUR (A-3/U3)"},
                            {Upgrade::Bombs, "SC 250 BOMB (ETC 501)"},
                            {Upgrade::Flaps, "WING FLAPS"}});

    const auto gun = [](const PlaneRules& p, int g) { return p.guns[static_cast<std::size_t>(g)]; };
    // The E-2's motor cannon: five guns in four entries, the MG 17s as one pair on the middle line,
    // the hub MG FF, the wing MG FFs as they were.
    const PlaneRules e2 = fit(PlaneId::Bf109E3, upgrade_bit(Upgrade::Guns));
    REQUIRE(e2.gun_count == 4);
    CHECK(gun(e2, 0) == GunSpec{Calibre::Rifle, 2000.0f, 2000, 0.0f, Mount::Fixed, 2});
    CHECK(gun(e2, 1) == GunSpec{Calibre::Cannon20, 520.0f, 60, 0.0f, Mount::Fixed, 1});
    CHECK(gun(e2, 2) == plane_type(PlaneId::Bf109E3).guns[2]);
    CHECK(gun(e2, 3) == plane_type(PlaneId::Bf109E3).guns[3]);
    // The F-4/R1: the hub cannon stays, the MG 17s become one pair, a gondola under each wing.
    const PlaneRules r1 = fit(PlaneId::Bf109F4, upgrade_bit(Upgrade::Guns));
    REQUIRE(r1.gun_count == 4);
    CHECK(gun(r1, 0) == plane_type(PlaneId::Bf109F4).guns[0]);
    CHECK(gun(r1, 1) == GunSpec{Calibre::Rifle, 2000.0f, 1000, 0.0f, Mount::Fixed, 2});
    CHECK(gun(r1, 2) == GunSpec{Calibre::Cannon20, 700.0f, 135, -4.8f, Mount::Fixed, 1});
    CHECK(gun(r1, 3) == GunSpec{Calibre::Cannon20, 700.0f, 135, 4.8f, Mount::Fixed, 1});
    // The A-6's outer MG 151/20s in the MG FFs' places.
    const PlaneRules a6 = fit(PlaneId::Fw190A3, upgrade_bit(Upgrade::Guns));
    REQUIRE(a6.gun_count == 4);
    CHECK(gun(a6, 0) == plane_type(PlaneId::Fw190A3).guns[0]);
    CHECK(gun(a6, 1) == plane_type(PlaneId::Fw190A3).guns[1]);
    CHECK(gun(a6, 2) == GunSpec{Calibre::Cannon20, 700.0f, 140, -6.2f, Mount::Fixed, 1});
    CHECK(gun(a6, 3) == GunSpec{Calibre::Cannon20, 700.0f, 140, 6.2f, Mount::Fixed, 1});

    // The pilot's rounds a minute, every gun an entry stands for counted in its rate.
    const auto fire = [](const PlaneRules& p) {
        float rpm = 0.0f;
        for (int g = 0; g < p.gun_count; ++g) {
            rpm += p.guns[static_cast<std::size_t>(g)].rpm;
        }
        return rpm;
    };
    for (const PlaneId id : {PlaneId::Bf109E3, PlaneId::Bf109F4, PlaneId::Fw190A3}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneRules stock = fit(id, 0);
        CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);
        CHECK(fire(fit(id, upgrade_bit(Upgrade::Guns))) > fire(stock));
        // The engine upgrade: the F-4's 1.42 ata and the Fw 190's full power (about 412 mph).
        const PlaneRules engine = fit(id, upgrade_bit(Upgrade::Engine));
        CHECK(engine.flight.max_level_u_s == doctest::Approx(stock.flight.max_level_u_s * 1.10f));
        CHECK(best_climb(engine.flight) ==
              doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));
        CHECK(fit(id, upgrade_bit(Upgrade::Fuel)).flight.tank_s ==
              doctest::Approx(stock.flight.tank_s * 1.45f));
        const PlaneRules armour = fit(id, upgrade_bit(Upgrade::Armour));
        CHECK(armour.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
        CHECK(armour.damage.leak_tank_s == doctest::Approx(stock.damage.leak_tank_s));
        // One SC 250, 250 kg.
        const PlaneRules bombs = fit(id, upgrade_bit(Upgrade::Bombs));
        CHECK(stock.bombs == 0);
        CHECK(bombs.bombs == 1);
        CHECK(bombs.bomb_lb == doctest::Approx(551.0f));
        // Flaps from the factory, counted in their stall speeds: fitting them changes nothing.
        CHECK(factory_flaps(id));
        CHECK_FALSE(takes_flaps(id));
        CHECK(stall_speed_at(fit(id, upgrade_bit(Upgrade::Flaps)).flight, 0.0f) ==
              doctest::Approx(stock.flight.stall_u_s));
        // The five-digit counter holds every round, with all the upgrades.
        const PlaneRules all = fit(id, kAllUpgrades);
        int rounds = 0;
        for (int g = 0; g < all.gun_count; ++g) {
            rounds += all.guns[static_cast<std::size_t>(g)].rounds;
        }
        CHECK(rounds <= 99999);
    }
    // The Fw 190A-3 at full power: about 412 mph.
    CHECK(mph_of(fit(PlaneId::Fw190A3, upgrade_bit(Upgrade::Engine)).flight.max_level_u_s,
                 r.scale) == doctest::Approx(412.5f).epsilon(0.01));
}

TEST_CASE("The Bf 110C and Ju 87D take the owner's approved upgrades (#246)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    struct Row {
        Upgrade u;
        const char* label;
        bool real;
    };
    const auto rows = [](PlaneId id, std::initializer_list<Row> want) {
        for (const Row& row : want) {
            CAPTURE(row.label);
            CHECK(std::string(upgrade_info(id, row.u).label) == row.label);
            CHECK(upgrade_info(id, row.u).real == row.real);
        }
        for (int u = 0; u < kUpgrades; ++u) {
            CHECK(std::string(upgrade_info(id, static_cast<Upgrade>(u)).label).size() <= 24u);
        }
    };
    rows(PlaneId::Bf110C, {{Upgrade::Guns, "2 x MG 151/20 (G-2)", true},
                           {Upgrade::Engine, "DB 601N ENGINES", true},
                           {Upgrade::Fuel, "2 x 300 L TANKS (D-3)", true},
                           {Upgrade::Armour, "CREW ARMOUR (C-4)", true},
                           {Upgrade::Bombs, "2 x 250 KG BOMBS (C-4/B)", true},
                           {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory
    rows(PlaneId::Ju87D, {{Upgrade::Guns, "2 x 20 MM MG 151 (D-5)", true},
                          {Upgrade::Engine, "JUMO 211P ENGINE", true},
                          {Upgrade::Fuel, "2 x 300 L DROP TANKS", true},
                          {Upgrade::Armour, "EXTRA ARMOUR (D-3)", true},
                          {Upgrade::Bombs, "1 x 1000 KG BOMB", true},
                          {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory

    // The Bf 110G-2's two MG 151/20 in place of the MG FF pair, 2 x 700 rounds a minute (est.) and
    // 750 rounds; the MG 17 pairs and the rear MG 15 stay.
    const PlaneType& bf110 = plane_type(PlaneId::Bf110C);
    const PlaneRules g2 =
        fit(PlaneId::Bf110C,
            static_cast<UpgradeSet>(upgrade_bit(Upgrade::Guns) | upgrade_bit(Upgrade::RearGunner)));
    REQUIRE(g2.gun_count == 4);
    CHECK(g2.guns[2] == GunSpec{Calibre::Cannon20, 1400.0f, 750, 0.0f, Mount::Fixed, 2});
    for (const std::size_t g : {std::size_t{0}, std::size_t{1}, std::size_t{3}}) {
        CHECK(g2.guns[g] == bf110.guns[g]);
    }
    // The Ju 87D-5's two MG 151/20, one in place of each wing MG 17, 700 rounds a minute and 500
    // rounds a gun (est.); the rear MG 81Z stays.
    const PlaneType& ju87 = plane_type(PlaneId::Ju87D);
    const PlaneRules d5 =
        fit(PlaneId::Ju87D,
            static_cast<UpgradeSet>(upgrade_bit(Upgrade::Guns) | upgrade_bit(Upgrade::RearGunner)));
    REQUIRE(d5.gun_count == 3);
    for (const std::size_t g : {std::size_t{0}, std::size_t{1}}) {
        CHECK(d5.guns[g] ==
              GunSpec{Calibre::Cannon20, 700.0f, 500, ju87.guns[g].side_u, Mount::Fixed, 1});
    }
    CHECK(d5.guns[2] == ju87.guns[2]);

    // Their bombs: the C-4/B's two 250 kg, and the SC 1000 for the Ju 87D's SC 500.
    for (const auto& [id, bombs, bomb_lb] :
         {std::tuple{PlaneId::Bf110C, 2, 551.0f}, std::tuple{PlaneId::Ju87D, 1, 2205.0f}}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneRules stock = fit(id, 0);
        CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);
        const PlaneRules bombed = fit(id, upgrade_bit(Upgrade::Bombs));
        CHECK(bombed.bombs == bombs);
        CHECK(bombed.bomb_lb == doctest::Approx(bomb_lb));
        CHECK(static_cast<float>(bombed.bombs) * bombed.bomb_lb >
              static_cast<float>(stock.bombs) * stock.bomb_lb);
        // The game's engine, tank and armour upgrades.
        const PlaneRules engine = fit(id, upgrade_bit(Upgrade::Engine));
        CHECK(engine.flight.max_level_u_s == doctest::Approx(stock.flight.max_level_u_s * 1.10f));
        CHECK(best_climb(engine.flight) ==
              doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));
        CHECK(fit(id, upgrade_bit(Upgrade::Fuel)).flight.tank_s ==
              doctest::Approx(stock.flight.tank_s * 1.45f));
        const PlaneRules armour = fit(id, upgrade_bit(Upgrade::Armour));
        CHECK(armour.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
        CHECK(armour.damage.leak_tank_s == doctest::Approx(stock.damage.leak_tank_s));
        // Flaps from the factory, counted in their stall speeds: fitting them changes nothing.
        CHECK(factory_flaps(id));
        CHECK_FALSE(takes_flaps(id));
        CHECK(stall_speed_at(fit(id, upgrade_bit(Upgrade::Flaps)).flight, 0.0f) ==
              doctest::Approx(stock.flight.stall_u_s));
        // Each of the dashboard's five-digit counters (one a calibre, the pilot's guns) holds
        // every round, with all the upgrades.
        const PlaneRules all = fit(id, kAllUpgrades);
        std::array<int, kCalibres> rounds{};
        for (int g = 0; g < all.gun_count; ++g) {
            const GunSpec& gun = all.guns[static_cast<std::size_t>(g)];
            if (gun.mount == Mount::Fixed) {
                rounds[static_cast<std::size_t>(gun.calibre)] += gun.rounds;
            }
        }
        for (const int n : rounds) {
            CHECK(n <= 99999);
        }
    }
}

TEST_CASE("The US fighters of 1940-42 take the owner's approved upgrades (#246)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    struct Row {
        Upgrade u;
        const char* label;
        bool real;
    };
    const auto rows = [](PlaneId id, std::initializer_list<Row> want) {
        for (const Row& row : want) {
            CAPTURE(row.label);
            CHECK(std::string(upgrade_info(id, row.u).label) == row.label);
            CHECK(upgrade_info(id, row.u).real == row.real);
        }
    };
    rows(PlaneId::P40B, {{Upgrade::Guns, "4 WING .50S FOR .30S", false},
                         {Upgrade::Engine, "1150 HP ALLISON (P-40D)", true},
                         {Upgrade::Fuel, "52 GAL DROP TANK (P-40C)", true},
                         {Upgrade::Armour, "SEALED TANKS (P-40C)", true},
                         {Upgrade::Bombs, "1 x 500 LB BOMB (P-40C)", true},
                         {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory
    // What the P-40E came with, its six .50s and its armour, shows as Factory (owner, C6 and E3).
    rows(PlaneId::P40E, {{Upgrade::Guns, "6 x .50 WING GUNS", true},
                         {Upgrade::Engine, "1325 HP ALLISON (P-40K)", true},
                         {Upgrade::Fuel, "52 GAL BELLY TANK", true},
                         {Upgrade::Armour, "ARMOUR, SEALED TANKS", true},
                         {Upgrade::Bombs, "1 x 500 LB BELLY BOMB", true},
                         {Upgrade::Flaps, "WING FLAPS", true}});
    // And the F4F-4's and P-38F's armour.
    rows(PlaneId::F4F4, {{Upgrade::Guns, "4 x .50, 430 RDS (FM-1)", true},
                         {Upgrade::Engine, "1350 HP CYCLONE (FM-2)", true},
                         {Upgrade::Fuel, "2 x 58 GAL DROP TANKS", true},
                         {Upgrade::Armour, "ARMOUR, SEALED TANKS", true},
                         {Upgrade::Bombs, "2 x 100 LB BOMBS", true},
                         {Upgrade::Flaps, "WING FLAPS", true}});
    rows(PlaneId::P38F, {{Upgrade::Guns, "2ND 20 MM (XP-49 TRIAL)", true},
                         {Upgrade::Engine, "V-1710-89/91 (P-38H)", true},
                         {Upgrade::Fuel, "2 x 165 GAL DROP TANKS", true},
                         {Upgrade::Armour, "ARMOUR, SEALED TANKS", true},
                         {Upgrade::Bombs, "2 x 1000 LB BOMBS", true},
                         {Upgrade::Flaps, "WING FLAPS", true}});
    const auto gun = [](const PlaneRules& p, int g) { return p.guns[static_cast<std::size_t>(g)]; };

    // The P-40E's six .50s are its fit: the guns row changes nothing.
    CHECK(fit(PlaneId::P40E, upgrade_bit(Upgrade::Guns)).guns == fit(PlaneId::P40E, 0).guns);
    CHECK(pilot_guns(fit(PlaneId::P40E, 0)) == std::array<int, kCalibres>{0, 6, 0});

    // The F4F-4's FM-1 guns, a trade (owner, F3): its inner pairs with 430 rounds a gun, the outer
    // guns gone; two-thirds of the fire for 32 s on the trigger instead of 18.
    const PlaneRules six = fit(PlaneId::F4F4, 0);
    const PlaneRules fm1 = fit(PlaneId::F4F4, upgrade_bit(Upgrade::Guns));
    REQUIRE(fm1.gun_count == 2);
    for (int g = 0; g < 2; ++g) {
        CAPTURE(g);
        GunSpec want = plane_type(PlaneId::F4F4).guns[static_cast<std::size_t>(g)];
        want.rounds = 860;
        CHECK(gun(fm1, g) == want);
    }
    CHECK(pilot_guns(fm1) == std::array<int, kCalibres>{0, 4, 0});
    const auto trigger_s = [](const GunSpec& g) {
        return static_cast<float>(g.rounds) / g.rpm * 60.0f;
    };
    CHECK(trigger_s(gun(six, 0)) == doctest::Approx(18.0f));
    CHECK(trigger_s(gun(fm1, 0)) == doctest::Approx(32.25f));

    // The P-38F: the XP-49 test-bed's second 20 mm in its free entry, beside the first.
    const PlaneRules p38f = fit(PlaneId::P38F, upgrade_bit(Upgrade::Guns));
    REQUIRE(p38f.gun_count == 4);
    for (int g = 0; g < 3; ++g) {
        CHECK(gun(p38f, g) == plane_type(PlaneId::P38F).guns[static_cast<std::size_t>(g)]);
    }
    CHECK(gun(p38f, 3) == GunSpec{Calibre::Cannon20, 650.0f, 150, 0.0f, Mount::Fixed, 1});
    CHECK(pilot_guns(p38f) == std::array<int, kCalibres>{0, 4, 2});

    // The P-40B: each wing pair of .30s becomes two .50s in its place, at twice one gun's 800
    // rounds a minute and 250 rounds; the cowl pair stays. Six .50s in all.
    const PlaneRules p40b = fit(PlaneId::P40B, upgrade_bit(Upgrade::Guns));
    REQUIRE(p40b.gun_count == 4);
    CHECK(gun(p40b, 0) == plane_type(PlaneId::P40B).guns[0]);
    CHECK(gun(p40b, 1) == plane_type(PlaneId::P40B).guns[1]);
    CHECK(gun(p40b, 2) == GunSpec{Calibre::Heavy, 1600.0f, 500, -5.3f, Mount::Fixed, 2});
    CHECK(gun(p40b, 3) == GunSpec{Calibre::Heavy, 1600.0f, 500, 5.3f, Mount::Fixed, 2});
    CHECK(pilot_guns(p40b) == std::array<int, kCalibres>{0, 6, 0});

    // Each plane's engine, fuel and bombs; the factory flaps counted in its stall speed.
    struct Load {
        PlaneId id;
        float bomb_lb;
        int bombs;
    };
    for (const Load& l : {Load{PlaneId::P40B, 500.0f, 1}, Load{PlaneId::P40E, 500.0f, 1},
                          Load{PlaneId::F4F4, 100.0f, 2}, Load{PlaneId::P38F, 1000.0f, 2}}) {
        CAPTURE(std::string(plane_type(l.id).id));
        const PlaneRules stock = fit(l.id, 0);
        CHECK(stock.flight == r.planes[static_cast<std::size_t>(l.id)].flight);
        const PlaneRules engine = fit(l.id, upgrade_bit(Upgrade::Engine));
        CHECK(engine.flight.max_level_u_s == doctest::Approx(stock.flight.max_level_u_s * 1.10f));
        CHECK(best_climb(engine.flight) ==
              doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));
        CHECK(fit(l.id, upgrade_bit(Upgrade::Fuel)).flight.tank_s ==
              doctest::Approx(stock.flight.tank_s * 1.45f));
        const PlaneRules bombs = fit(l.id, upgrade_bit(Upgrade::Bombs));
        CHECK(stock.bombs == 0);
        CHECK(bombs.bombs == l.bombs);
        CHECK(bombs.bomb_lb == doctest::Approx(l.bomb_lb));
        CHECK(factory_flaps(l.id));
        CHECK_FALSE(takes_flaps(l.id));
        CHECK(stall_speed_at(fit(l.id, upgrade_bit(Upgrade::Flaps)).flight, 0.0f) ==
              doctest::Approx(stock.flight.stall_u_s));
        // Every label fits the hangar's row; the five-digit counter holds every round.
        for (int u = 0; u < kUpgrades; ++u) {
            CHECK(std::string(upgrade_info(l.id, static_cast<Upgrade>(u)).label).size() <= 24u);
        }
        const PlaneRules all = fit(l.id, kAllUpgrades);
        int rounds = 0;
        for (int g = 0; g < all.gun_count; ++g) {
            rounds += all.guns[static_cast<std::size_t>(g)].rounds;
        }
        CHECK(rounds <= 99999);
    }

    // The P-40B's sealed tanks (the P-40C's): the pilot's armour, and a leak halved as on the
    // P-36A (owner, 2026-12-04).
    const PlaneRules stock = fit(PlaneId::P40B, 0);
    const PlaneRules sealed = fit(PlaneId::P40B, upgrade_bit(Upgrade::Armour));
    CHECK(sealed.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
    CHECK(sealed.damage.leak_tank_s == doctest::Approx(stock.damage.leak_tank_s * 2.0f));
}

TEST_CASE("The Beaufighter I, Hurricane IIc and Spitfire Vb take the owner's approved upgrades "
          "(#246)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    struct Row {
        Upgrade u;
        const char* label;
        bool real;
    };
    const auto rows = [](PlaneId id, std::initializer_list<Row> want) {
        for (const Row& row : want) {
            CAPTURE(row.label);
            CHECK(std::string(upgrade_info(id, row.u).label) == row.label);
            CHECK(upgrade_info(id, row.u).real == row.real);
        }
    };
    // design/planes/<id>.md, owner 2026-12-04 (the IIc's guns row I1).
    rows(PlaneId::Beaufighter1, {{Upgrade::Guns, "BELT-FED HISPANOS", true},
                                 {Upgrade::Engine, "HERCULES VI (MK VIF)", true},
                                 {Upgrade::Fuel, "SLIPPER TANKS (MK IC)", true},
                                 {Upgrade::Armour, "SEAT ARMOUR PLATE", false},
                                 {Upgrade::Bombs, "2 x 250 LB BOMBS (VIF)", true},
                                 {Upgrade::Flaps, "WING FLAPS", true}}); // from the factory
    rows(PlaneId::Hurricane2c, {{Upgrade::Guns, "2 x 40 MM CANNON (IID)", true},
                                {Upgrade::Engine, "+14 LB COMBAT BOOST", true},
                                {Upgrade::Fuel, "2 x 44 GAL DROP TANKS", true},
                                {Upgrade::Armour, "350 LB ARMOUR (MK IV)", true},
                                {Upgrade::Bombs, "2 x 500 LB BOMBS", true},
                                {Upgrade::Flaps, "WING FLAPS", true}});
    rows(PlaneId::Spitfire5b, {{Upgrade::Guns, "4 x 20 MM CANNON (VC)", true},
                               {Upgrade::Engine, "+16 LB BOOST (COMBAT)", true},
                               {Upgrade::Fuel, "45 GAL SLIPPER TANK", true},
                               {Upgrade::Armour, "UNDER-SEAT ARMOUR (VC)", true},
                               {Upgrade::Bombs, "1 x 500 LB BELLY BOMB", true},
                               {Upgrade::Flaps, "WING FLAPS", true}});

    // The Beaufighter's belt-fed Hispanos: 240 rounds a gun, so 480 a pair, at the same rate and
    // places; the Brownings as they were.
    const PlaneRules belt = fit(PlaneId::Beaufighter1, upgrade_bit(Upgrade::Guns));
    const PlaneType& beau = plane_type(PlaneId::Beaufighter1);
    REQUIRE(belt.gun_count == 4);
    for (int g = 0; g < 4; ++g) {
        CAPTURE(g);
        GunSpec want = beau.guns[static_cast<std::size_t>(g)];
        want.rounds = g < 2 ? 480 : want.rounds;
        CHECK(belt.guns[static_cast<std::size_t>(g)] == want);
    }
    // The Spitfire Vc's four belt-fed cannon, 120 rounds each and no Brownings: the inner pair
    // where the Vb's are, the outer in the C wing's second bay; the hangar's 4 x 20mm.
    const PlaneRules vc = fit(PlaneId::Spitfire5b, upgrade_bit(Upgrade::Guns));
    REQUIRE(vc.gun_count == 4);
    const std::array<float, 4> sides{-5.2f, 5.2f, -5.9f, 5.9f};
    for (int g = 0; g < 4; ++g) {
        CAPTURE(g);
        CHECK(vc.guns[static_cast<std::size_t>(g)] == GunSpec{Calibre::Cannon20, 650.0f, 120,
                                                              sides[static_cast<std::size_t>(g)],
                                                              Mount::Fixed, 1});
    }
    CHECK(pilot_guns(vc) == std::array<int, kCalibres>{0, 0, 4});
    // The IIc's guns row is the IID's (owner, I1, and its fit 2026-12-05): a 40 mm Vickers S under
    // each wing, 15 rounds at 100 a minute, and one aiming .303 a wing, every round a tracer.
    const PlaneRules iid = fit(PlaneId::Hurricane2c, upgrade_bit(Upgrade::Guns));
    REQUIRE(iid.gun_count == 4);
    CHECK(iid.guns[0] == GunSpec{Calibre::Cannon40, 100.0f, 15, -4.72f, Mount::Fixed, 1});
    CHECK(iid.guns[1] == GunSpec{Calibre::Cannon40, 100.0f, 15, 4.72f, Mount::Fixed, 1});
    CHECK(iid.guns[2] == GunSpec{Calibre::Rifle, 1150.0f, 334, -5.45f, Mount::Fixed, 1, true});
    CHECK(iid.guns[3] == GunSpec{Calibre::Rifle, 1150.0f, 334, 5.45f, Mount::Fixed, 1, true});
    CHECK(pilot_guns(iid) == std::array<int, kCalibres>{2, 0, 0, 2});
    CHECK(std::string(calibre_name(Calibre::Cannon40)) == "40mm");

    for (const auto& [id, bomb_lb, bombs] :
         {std::tuple{PlaneId::Beaufighter1, 250.0f, 2}, std::tuple{PlaneId::Hurricane2c, 500.0f, 2},
          std::tuple{PlaneId::Spitfire5b, 500.0f, 1}}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneRules stock = fit(id, 0);
        CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);
        const PlaneRules engine = fit(id, upgrade_bit(Upgrade::Engine));
        CHECK(engine.flight.max_level_u_s == doctest::Approx(stock.flight.max_level_u_s * 1.10f));
        CHECK(best_climb(engine.flight) ==
              doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));
        CHECK(fit(id, upgrade_bit(Upgrade::Fuel)).flight.tank_s ==
              doctest::Approx(stock.flight.tank_s * 1.45f));
        const PlaneRules armour = fit(id, upgrade_bit(Upgrade::Armour));
        CHECK(armour.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
        CHECK(armour.damage.leak_tank_s == doctest::Approx(stock.damage.leak_tank_s));
        const PlaneRules loaded = fit(id, upgrade_bit(Upgrade::Bombs));
        CHECK(stock.bombs == 0);
        CHECK(loaded.bombs == bombs);
        CHECK(loaded.bomb_lb == doctest::Approx(bomb_lb));
        // Flaps from the factory, counted in their stall speeds: fitting them changes nothing.
        CHECK(factory_flaps(id));
        CHECK_FALSE(takes_flaps(id));
        CHECK(stall_speed_at(fit(id, upgrade_bit(Upgrade::Flaps)).flight, 0.0f) ==
              doctest::Approx(stock.flight.stall_u_s));
        // The sight is every plane's, and every label fits the hangar's row.
        CHECK(fit(id, upgrade_bit(Upgrade::Sight)).flight == stock.flight);
        for (int u = 0; u < kUpgrades; ++u) {
            if (static_cast<Upgrade>(u) == Upgrade::RearGunner && !takes_rear_gunner(id)) {
                continue; // the row isn't shown (#246)
            }
            const std::string label = upgrade_info(id, static_cast<Upgrade>(u)).label;
            CAPTURE(label);
            CHECK(label.size() > 0u);
            CHECK(label.size() <= 24u);
        }
        // The five-digit counters hold every round of a calibre with all the upgrades, the
        // Beaufighter's .303s too (6,000 rounds, 12,000 with both boxes; owner, 2026-12-05, #246).
        const PlaneRules all = fit(id, kAllUpgrades);
        std::array<int, kCalibres> rounds{};
        for (int g = 0; g < all.gun_count; ++g) {
            const GunSpec& gun = all.guns[static_cast<std::size_t>(g)];
            rounds[static_cast<std::size_t>(gun.calibre)] += gun.rounds;
        }
        CHECK(rounds[static_cast<std::size_t>(Calibre::Cannon20)] <= 99999);
        CHECK(rounds[static_cast<std::size_t>(Calibre::Rifle)] <= 99999);
    }
}

TEST_CASE("The rear gunner is an upgrade, on the planes that carried one (#246)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    const auto with = [](std::initializer_list<Upgrade> ups) {
        UpgradeSet set = 0;
        for (const Upgrade u : ups) {
            set = static_cast<UpgradeSet>(set | upgrade_bit(u));
        }
        return set;
    };
    // Its own row, shown only on planes that carried a rear gunner: the Bf 110C and the Ju 87D.
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CAPTURE(std::string(plane_type(id).id));
        const bool carried = id == PlaneId::Bf110C || id == PlaneId::Ju87D;
        CHECK(takes_rear_gunner(id) == carried);
        CHECK(upgrade_rows(id) == (carried ? 10 : 9));
        CHECK(std::string(upgrade_info(id, Upgrade::RearGunner).label).empty() == !carried);
    }
    CHECK(std::string(upgrade_row_name(PlaneId::Bf110C, 9)) == "REAR GUNNER");
    CHECK(std::string(upgrade_row_name(PlaneId::Ju87D, 9)) == "REAR GUNNER (MG 81Z)");
    CHECK(upgrade_info(PlaneId::Bf110C, Upgrade::RearGunner).real);
    // Its own price, the guns' to start (price.gunner).
    const Prices p;
    CHECK(upgrade_price(Upgrade::RearGunner, p) == p.guns);
    CHECK(std::string(upgrade_key(Upgrade::RearGunner)) == "gunner");
    Upgrade parsed = Upgrade::Guns;
    CHECK(parse_upgrade("gunner", parsed));
    CHECK(parsed == Upgrade::RearGunner);

    for (const PlaneId id : {PlaneId::Bf110C, PlaneId::Ju87D}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneType& t = plane_type(id);
        // Silent without it: its gun isn't carried, so it never fires and takes no hits.
        const PlaneRules none = fit(id, 0);
        CHECK(none.gun_count == t.gun_count - 1);
        for (int g = 0; g < none.gun_count; ++g) {
            CHECK(none.guns[static_cast<std::size_t>(g)].mount == Mount::Fixed);
        }
        CHECK(none.damage.gunners == 0);
        CHECK(none.damage.gunner_at == 0);
        CHECK(pilot_guns(none) == pilot_guns(fit(id, with({Upgrade::RearGunner}))));
        // Bought, it flies: the real gun at the real rate, a dorsal gunner to hit.
        const PlaneRules gunner = fit(id, with({Upgrade::RearGunner}));
        REQUIRE(gunner.gun_count == t.gun_count);
        const GunSpec& rear = gunner.guns[static_cast<std::size_t>(t.gun_count - 1)];
        CHECK(rear == t.guns[static_cast<std::size_t>(t.gun_count - 1)]);
        CHECK(rear.mount == Mount::Dorsal);
        CHECK(gunner.damage.gunners == 1);
        // The ammo boxes add to its rounds too (owner, C5).
        const PlaneRules boxes = fit(id, with({Upgrade::RearGunner, Upgrade::Ammo}));
        CHECK(boxes.guns[static_cast<std::size_t>(t.gun_count - 1)].rounds ==
              static_cast<int>(
                  std::lround(static_cast<float>(rear.rounds) * (1.0f + r.upgrade.ammo_step))));
    }
    // On a plane without one the upgrade changes nothing.
    CHECK(fit(PlaneId::Bf109E3, with({Upgrade::RearGunner})).guns == fit(PlaneId::Bf109E3, 0).guns);
}

TEST_CASE("The hangar's REAR GUNNER row is there only for a plane with a rear gunner (#246)") {
    constexpr std::array<PlaneId, 2> line{PlaneId::Bf109E3, PlaneId::Bf110C};
    Hangar h = hangar_on(line, 1); // the Bf 110C
    hangar_point(h, kHangarUpgrades + 9);
    CHECK(h.row == kHangarUpgrades + 9);
    hangar_point(h, 0); // the Bf 109E-3 has no REAR GUNNER row
    hangar_point(h, kHangarUpgrades + 9);
    CHECK(h.row == 0);
    // Across to the right column from a plane without it: the last row it has.
    hangar_point(h, 1);
    hangar_point(h, kHangarUpgrades + 9);
    hangar_point(h, 0);
    hangar_side(h, 1);
    CHECK(h.row == kHangarUpgrades + 8);
    // Down the column: the Bf 110C's goes on to REAR GUNNER, the Bf 109E-3's stops at the flaps.
    hangar_point(h, 1);
    hangar_point(h, kHangarUpgrades + 8);
    hangar_move(h, 1);
    CHECK(h.row == kHangarUpgrades + 9);
    hangar_point(h, 0);
    hangar_point(h, kHangarUpgrades + 8);
    hangar_move(h, 1);
    CHECK(h.row != kHangarUpgrades + 9);
}

TEST_CASE("A bought rear gunner is kept in the saved progress (#246)") {
    Progress g;
    NationProgress n;
    n.nation = Nation::Germany;
    n.planes[0].owned = true;
    n.planes[0].upgrades = upgrade_bit(Upgrade::RearGunner);
    g.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))] = n;
    Progress again;
    std::string errors;
    CHECK(from_progress(to_progress(g), again, errors));
    CHECK(has_upgrade(
        again.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].planes[0].upgrades,
        Upgrade::RearGunner));
}

TEST_CASE("Armour the plane came with shows as Factory and is in effect; so are the P-40E's guns") {
    const Rules r;
    const auto fit = [&r](PlaneId id, UpgradeSet set) {
        return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
    };
    // Owner, C6: the P-40E's, F4F-4's and P-38F's armour and sealed tanks; E3: the P-40E's guns.
    for (const PlaneId id : {PlaneId::P40E, PlaneId::F4F4, PlaneId::P38F}) {
        CAPTURE(std::string(plane_type(id).id));
        CHECK(factory_armour(id));
        CHECK(factory_fit(id, Upgrade::Armour));
        const PlaneRules stock = fit(id, 0);
        // In effect without buying: a wound takes more hitting, a leak runs slower.
        CHECK(stock.damage.wound_damage ==
              doctest::Approx(r.damage.wound_damage / r.upgrade.armour_pilot));
        CHECK(stock.damage.leak_tank_s ==
              doctest::Approx(r.damage.leak_tank_s / r.upgrade.sealed_leak));
        CHECK(fit(id, upgrade_bit(Upgrade::Armour)).damage == stock.damage);
        // Nothing to buy.
        NationProgress n;
        n.nation = Nation::US;
        n.points = 100000;
        for (std::size_t s = 0; s < n.planes.size(); ++s) {
            n.planes[s].owned = true;
        }
        const int step = line_step(id);
        if (step >= 0) {
            CHECK(upgrade_state(n, step, Upgrade::Armour, Prices{}) == BuyState::Owned);
        }
    }
    CHECK(factory_fit(PlaneId::P40E, Upgrade::Guns));
    CHECK_FALSE(factory_fit(PlaneId::P40B, Upgrade::Guns));
    CHECK_FALSE(factory_armour(PlaneId::P40B)); // its sealed tanks are an upgrade
    CHECK(factory_fit(PlaneId::P36A, Upgrade::Flaps));
    CHECK_FALSE(factory_fit(PlaneId::P36A, Upgrade::Armour));
}

TEST_CASE("Factory armour is part of the plane whoever flies it, enemies and escorts too") {
    // Owner, 2026-12-05: as factory flaps are.
    const Rules r;
    for (const PlaneId id : {PlaneId::P40E, PlaneId::F4F4, PlaneId::P38F}) {
        CAPTURE(std::string(plane_type(id).id));
        const auto i = static_cast<std::size_t>(id);
        CHECK(r.planes[i].damage.wound_damage ==
              doctest::Approx(r.damage.wound_damage / r.upgrade.armour_pilot));
        CHECK(r.enemy_planes[i].damage.wound_damage ==
              doctest::Approx(r.damage.wound_damage / r.upgrade.armour_pilot));
        CHECK(r.planes[i].damage.leak_tank_s ==
              doctest::Approx(r.damage.leak_tank_s / r.upgrade.sealed_leak));
    }
    // Every other plane flies its stock damage.
    CHECK(r.planes[static_cast<std::size_t>(PlaneId::P40B)].damage.wound_damage ==
          doctest::Approx(r.damage.wound_damage));
}
