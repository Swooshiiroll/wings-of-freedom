#include "core/hangar.hpp"
#include "core/progress.hpp"
#include "core/score.hpp"
#include "core/upgrades.hpp"

#include <cstddef>
#include <string>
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
        const FighterTree tree = fighter_tree(nation);
        for (std::size_t step = 0; step < tree.size(); ++step) {
            const PlaneId id = tree[step];
            CAPTURE(std::string(plane_type(id).id));
            // Each tree's third fighter had them from the factory; the first two can fit them.
            CHECK(factory_flaps(id) == (step == 2));
            CHECK(takes_flaps(id) == (step != 2));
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
    // Its row in the lists is the ninth.
    CHECK(upgrade_row(kUpgradeRows - 1).tiers[0] == Upgrade::Flaps);
    CHECK(std::string(upgrade_row_name(PlaneId::P26A, kUpgradeRows - 1)) == "WING FLAPS");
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
    for (const Nation nation : {Nation::US, Nation::Germany}) {
        for (const PlaneId id : fighter_tree(nation)) {
            CAPTURE(std::string(plane_type(id).id));
            const auto fit = [&](UpgradeSet set) {
                return fit_plane(id, set, r.flight, r.damage, r.scale, r.upgrade);
            };
            const PlaneRules stock = fit(0);
            CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);

            const PlaneRules guns = fit(upgrade_bit(Upgrade::Guns));
            const bool new_fifty =
                guns.guns[1].calibre == Calibre::Heavy && stock.guns[1].calibre == Calibre::Rifle;
            const bool better_gun = guns.gun_count > stock.gun_count || new_fifty;
            CHECK(better_gun);

            const PlaneRules engine = fit(upgrade_bit(Upgrade::Engine));
            CHECK(engine.flight.max_level_u_s ==
                  doctest::Approx(stock.flight.max_level_u_s * 1.10f));
            CHECK(best_climb(engine.flight) ==
                  doctest::Approx(best_climb(stock.flight) * 1.13f).epsilon(0.03));

            const PlaneRules fuel = fit(upgrade_bit(Upgrade::Fuel));
            CHECK(fuel.flight.tank_s == doctest::Approx(stock.flight.tank_s * 1.45f));

            const PlaneRules armour = fit(upgrade_bit(Upgrade::Armour));
            CHECK(armour.damage.wound_damage == doctest::Approx(stock.damage.wound_damage * 2.0f));
            CHECK(armour.damage.leak_tank_s ==
                  doctest::Approx(stock.damage.leak_tank_s * (id == PlaneId::P36A ? 2.0f : 1.0f)));

            const PlaneRules bombs = fit(upgrade_bit(Upgrade::Bombs));
            CHECK(static_cast<float>(bombs.bombs) * bombs.bomb_lb >
                  static_cast<float>(stock.bombs) * stock.bomb_lb);

            const PlaneRules sight = fit(upgrade_bit(Upgrade::Sight));
            CHECK(sight.flight == stock.flight);
            CHECK(std::string(upgrade_info(id, Upgrade::Sight).label) == "BOMB SIGHT");
            for (int u = 0; u < kUpgrades; ++u) {
                CHECK(std::string(upgrade_info(id, static_cast<Upgrade>(u)).label).size() > 0u);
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

TEST_CASE("Planes are bought in order, upgrades only for planes you own") {
    const Prices p;
    NationProgress n;
    CHECK(n.planes[0].owned);
    CHECK(plane_state(n, 1, p) == BuyState::TooDear);
    n.points = 20000;
    CHECK(plane_state(n, 2, p) == BuyState::Locked); // step 2 first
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
    hangar_point(h, kTreeSteps + static_cast<int>(Upgrade::Sight));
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
    Hangar h = open_hangar(n);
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
    CHECK(h.row == kTreeSteps);
    hangar_move(h, 2);
    CHECK(h.row == kTreeSteps + 2);
    hangar_side(h, 1); // already on the right: stays
    CHECK(h.row == kTreeSteps + 2);
    hangar_side(h, -1); // back where you were on the left
    CHECK(h.row == kHangarReset);
    hangar_side(h, 1);
    CHECK(h.row == kTreeSteps + 2); // and where you were on the right
    hangar_move(h, -3);             // up past the top of the upgrades: the tab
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
    CHECK(hangar_select_training(h, Nation::Germany, s) == HangarAction::Changed);
    CHECK(s.plane == static_cast<int>(PlaneId::Bf109B));
    CHECK(h.row == kHangarFly); // picked: on to Fly
    CHECK(h.step == 2);
    hangar_side(h, 1);
    CHECK(hangar_select_training(h, Nation::Germany, s) == HangarAction::Changed);
    CHECK(has_upgrade(s.upgrades, static_cast<Upgrade>(0)));
    hangar_select_training(h, Nation::Germany, s);
    CHECK_FALSE(has_upgrade(s.upgrades, static_cast<Upgrade>(0)));
    hangar_side(h, -1); // back to Fly, which flies the range at once (#234)
    CHECK(h.row == kHangarFly);
    CHECK(hangar_select_training(h, Nation::Germany, s) == HangarAction::Fly);
    // Rules, between Fly and Quit, opens the range's options; nothing is changed by it.
    const RangeSetup before = s;
    hangar_move(h, 1);
    CHECK(h.row == kHangarRules);
    CHECK(hangar_select_training(h, Nation::Germany, s) == HangarAction::Rules);
    CHECK(s == before);
    hangar_move(h, 1);
    CHECK(h.row == kHangarQuit);
    CHECK(hangar_select_training(h, Nation::Germany, s) == HangarAction::Quit);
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
    // The second does nothing by itself, and the counter's four digits hold the most there is.
    CHECK(total(PlaneId::P12E, upgrade_bit(Upgrade::Ammo2)) == 1200);
    for (const Nation nation : {Nation::US, Nation::Germany}) {
        for (const PlaneId id : fighter_tree(nation)) {
            CHECK(total(id, kAllUpgrades) <= 9999);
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

TEST_CASE("The upgrade lists have nine rows: tiers stack on one, with a mark each") {
    CHECK(kUpgradeRows == 9);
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
    hangar_point(h, kTreeSteps + 7);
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
    CHECK(kHangarFly == kTreeSteps + kUpgradeRows);
}
