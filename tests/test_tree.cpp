#include "core/fitting.hpp"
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
    for (const Nation nation : {Nation::US, Nation::Germany, Nation::Japan}) {
        const FighterLine tree = fighter_line(nation);
        for (std::size_t step = 0; step < tree.size(); ++step) {
            const PlaneId id = tree[step];
            CAPTURE(std::string(plane_type(id).id));
            // From each line's third fighter on they came from the factory; the first two (the
            // biplanes) can fit them.
            CHECK(factory_flaps(id) == (step >= 2));
            CHECK(takes_flaps(id) == (step < 2));
            CHECK(ladder_steps(id, FitPart::Flaps) == (takes_flaps(id) ? 2 : 1));
            const auto fit = [&](int flaps) {
                return fit_plane(id, outfit_with(FitPart::Flaps, flaps), r.flight, r.damage,
                                 r.scale, r.upgrade)
                    .flight;
            };
            const FlightParams stock = fit(0);
            const FlightParams flapped = fit(1);
            const float share = takes_flaps(id) ? 0.89f : 1.0f;
            CHECK(stall_speed_at(flapped, 0.0f) == doctest::Approx(stock.stall_u_s * share));
            // In a turn too.
            CHECK(stall_speed_at(flapped, 60.0f) ==
                  doctest::Approx(stall_speed_at(stock, 60.0f) * share));
            CHECK(flapped.stall_u_s == stock.stall_u_s);
        }
    }
    CHECK_FALSE(takes_flaps(PlaneId::F22A));
    CHECK_FALSE(takes_flaps(PlaneId::XWing));
    // The P-26A: 79 mph without them, 70 with.
    const FlightParams p26 = fit_plane(PlaneId::P26A, outfit_with(FitPart::Flaps, 1), r.flight,
                                       r.damage, r.scale, r.upgrade)
                                 .flight;
    CHECK(mph_of(p26.stall_u_s, r.scale) == doctest::Approx(79.0f));
    CHECK(mph_of(stall_speed_at(p26, 0.0f), r.scale) == doctest::Approx(70.3f).epsilon(0.005));
}

TEST_CASE("Flaps are bought like any fit, and a factory plane has nothing to buy") {
    const Rules r;
    NationProgress n;
    n.points = 10000;
    for (PlaneProgress& plane : n.planes) {
        plane.owned = true;
    }
    CHECK(r.price.flaps == 400);
    CHECK(fit_buy_state(n, 0, FitPart::Flaps, 1, r.price.flaps) == BuyState::Open);
    CHECK(buy_fit(n, 0, FitPart::Flaps, 1, r.price.flaps));
    CHECK(n.points == 9600);
    CHECK(fit_buy_state(n, 2, FitPart::Flaps, 1, r.price.flaps) == BuyState::Locked); // P-36A
    CHECK_FALSE(buy_fit(n, 2, FitPart::Flaps, 1, r.price.flaps));
    CHECK(n.points == 9600);
    // Saved and read back.
    Progress g;
    g.nations[0] = n;
    Progress again;
    std::string errors;
    CHECK(from_progress(to_progress(g), again, errors));
    CHECK(owns_fit(again.nations[0].planes[0], FitPart::Flaps, 1));
    CHECK(fit_name(PlaneId::P26A, FitPart::Flaps, 1) == "WING FLAPS");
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

TEST_CASE("Each fit changes what it says, on every fighter") {
    const Rules r;
    for (const Nation nation : {Nation::US, Nation::Germany, Nation::UK, Nation::Japan}) {
        for (const PlaneId id : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(id).id));
            const auto fit = [&](FitPart part, int step) {
                return fit_plane(id, outfit_with(part, step), r.flight, r.damage, r.scale,
                                 r.upgrade);
            };
            const PlaneRules stock =
                fit_plane(id, Outfit{}, r.flight, r.damage, r.scale, r.upgrade);
            // The factory fits are the plane as everyone flies it.
            CHECK(stock.flight == r.planes[static_cast<std::size_t>(id)].flight);

            // Armour by zone (#315): each zone's fits armour the zones they cover, and sealed
            // tanks halve a leak; the factory's are in effect already (owner, C6).
            for (int z = 0; z < kArmourZones; ++z) {
                const FitPart zone = zone_part(z);
                CAPTURE(part_name(zone));
                for (int s = 0; s < ladder_steps(id, zone); ++s) {
                    const ArmourStep* a = armour_step(id, zone, s);
                    REQUIRE(a != nullptr);
                    Outfit l;
                    fit_armour(id, l, zone, s);
                    const PlaneRules armour =
                        fit_plane(id, l, r.flight, r.damage, r.scale, r.upgrade);
                    if (zone == FitPart::Tanks) {
                        CHECK(
                            armour.damage.leak_tank_s ==
                            doctest::Approx(r.damage.leak_tank_s * (a->covers != 0 ? 2.0f : 1.0f)));
                    } else {
                        CHECK(armour.damage.armour ==
                              static_cast<std::uint8_t>(armour_zones(id, l) &
                                                        ~zone_bit(FitPart::Tanks)));
                        CHECK(((armour.damage.armour & zone_bit(zone)) != 0) == (a->covers != 0));
                    }
                    CHECK(armour.damage.wound_damage == doctest::Approx(r.damage.wound_damage));
                }
            }
            // The bomb sight changes nothing in flight.
            CHECK(fit(FitPart::Sight, 1).flight == stock.flight);
            CHECK(fit_name(id, FitPart::Sight, 1) == "BOMB SIGHT");
            // Each researched engine step changes the speed, the climb or the ceiling.
            for (int s = 1; s < ladder_steps(id, FitPart::Engine); ++s) {
                CAPTURE(s);
                const PlaneRules e = fit(FitPart::Engine, s);
                CHECK((e.flight.max_level_u_s != stock.flight.max_level_u_s ||
                       best_climb(e.flight) != best_climb(stock.flight) ||
                       e.flight.ceiling_u != stock.flight.ceiling_u));
            }
            for (int s = 1; s < ladder_steps(id, FitPart::Fuel); ++s) {
                CAPTURE(s);
                CHECK(fit(FitPart::Fuel, s).flight.tank_s > stock.flight.tank_s);
            }
            for (int s = 1; s < ladder_steps(id, FitPart::Bombs); ++s) {
                CAPTURE(s);
                const PlaneRules b = fit(FitPart::Bombs, s);
                CHECK(static_cast<float>(b.bombs) * b.bomb_lb !=
                      static_cast<float>(stock.bombs) * stock.bomb_lb);
            }
            for (int s = 1; s < ladder_steps(id, FitPart::Guns); ++s) {
                CAPTURE(s);
                const PlaneRules g = fit(FitPart::Guns, s);
                CHECK_FALSE((g.guns == stock.guns && g.gun_count == stock.gun_count));
            }
        }
    }
}

TEST_CASE("A body with a fit flies the fitted plane") {
    Rules r;
    const int fit = r.add_fit({PlaneId::P26A, outfit_with(FitPart::Guns, 1)});
    const Body mine = new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f, fit);
    const Body stock = new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f);
    CHECK(mine.loadout.guns[1].rounds == 200); // the .50
    CHECK(stock.loadout.guns[1].rounds == 500);
    CHECK(plane_of(r, mine).guns[1].calibre == Calibre::Heavy);
    CHECK(plane_of(r, stock).guns[1].calibre == Calibre::Rifle);
    r.rederive(); // a tuning change keeps the fit
    CHECK(plane_of(r, mine).guns[1].calibre == Calibre::Heavy);
}

TEST_CASE("Planes are open by points in any order, fits only for planes you own") {
    const Prices p;
    NationProgress n;
    CHECK(n.planes[0].owned);
    CHECK(plane_state(n, 1, p) == BuyState::TooDear);
    n.points = 20000;
    CHECK(plane_state(n, 2, p) == BuyState::Open); // no need for step 1 first
    CHECK(plane_state(n, static_cast<int>(fighter_line(n.nation).size()), p) ==
          BuyState::Locked); // past the end of the line
    CHECK(fit_buy_state(n, 1, FitPart::Sight, 1, p.sight) == BuyState::Locked);
    CHECK(buy_plane(n, 1, p));
    CHECK(n.points == 17000);
    CHECK_FALSE(buy_plane(n, 1, p)); // once
    CHECK(buy_plane(n, 2, p));
    CHECK(n.points == 9000);
    CHECK(buy_fit(n, 1, FitPart::Sight, 1, p.sight));
    CHECK(n.points == 8700);
    CHECK_FALSE(buy_fit(n, 1, FitPart::Sight, 1, p.sight));
    CHECK(owns_fit(n.planes[1], FitPart::Sight, 1));
    CHECK_FALSE(owns_fit(n.planes[0], FitPart::Sight, 1)); // that plane only
}

TEST_CASE("progress.txt keeps points, planes and their fits for both nations") {
    Progress g;
    g.nations[0].points = 450;
    g.nations[0].planes[1].owned = true;
    g.nations[0].flying = 1;
    g.nations[0].planes[1].fits[part_index(FitPart::Guns)] = 0b10;
    g.nations[0].planes[1].fits[part_index(FitPart::Sight)] = 0b10;
    g.nations[0].planes[1].fitted = outfit_with(FitPart::Guns, 1);
    g.nations[1].points = 12;
    g.nations[1].planes[0].fits[part_index(FitPart::Fuel)] = 0b10;
    Progress back;
    std::string errors;
    CHECK(from_progress(to_progress(g), back, errors));
    CHECK(errors.empty());
    CHECK(back == g);
    Progress odd;
    CHECK_FALSE(from_progress("us.points = lots\nzzz = 1\nus.flying = p36a\n", odd, errors));
    CHECK(odd.nations[0].points == 0);
    CHECK(odd.nations[0].flying == 0); // not owned
    // A fit on that isn't owned is taken off; a step past the ladder is reported.
    Progress off;
    errors.clear();
    CHECK(from_progress("format = 2\np26a.fitted = engine=1\n", off, errors));
    CHECK(off.nations[0].planes[1].fitted == Outfit{});
    CHECK_FALSE(from_progress("format = 2\np26a.engine = 9\n", off, errors));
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
    // Bought, it's the plane to fly, and its fitting screen opens (#262).
    CHECK(hangar_select(h, n, p) == HangarAction::Fit);
    CHECK(n.planes[1].owned);
    CHECK(n.flying == 1);
    CHECK(h.step == 1); // its stats show
    CHECK(n.points == 500);
    hangar_fitted(h); // back from fitting: on to Fly
    CHECK(h.row == kHangarFly);
    // Back to the first plane: choosing it makes it the one to fly and fits it out.
    hangar_point(h, 0);
    CHECK(hangar_select(h, n, p) == HangarAction::Fit);
    CHECK(n.flying == 0);
    // The one already chosen opens its fitting screen as well.
    CHECK(hangar_select(h, n, p) == HangarAction::Fit);
    CHECK(n.flying == 0);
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

TEST_CASE("The plane screen: one column under a nation tab") {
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
    hangar_move(h, 4); // down the left column: planes, Fly, Rules (#361)
    CHECK(h.row == kHangarSlotRules);
    CHECK(hangar_select(h, n, Prices{}) == HangarAction::SlotRules); // the slot's GAME RULES
    hangar_move(h, 1);
    CHECK(h.row == kHangarReset);
    // One column now: the upgrades are on the fitting screen (#262), so left and right stay put.
    CHECK(hangar_side(h, 1) == HangarAction::None);
    CHECK(h.row == kHangarReset);
    CHECK(hangar_side(h, -1) == HangarAction::None);
    CHECK(h.row == kHangarReset);
    hangar_move(h, -6); // up past the top of the planes: the tab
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
    CHECK(hangar_select_training(h, s) == HangarAction::Fit); // its fitting screen (#262)
    CHECK(s.plane == static_cast<int>(PlaneId::Bf109B));
    hangar_fitted(h);
    CHECK(h.row == kHangarFly); // back from fitting: on to Fly
    CHECK(h.step == 2);
    CHECK(hangar_select_training(h, s) == HangarAction::Fly); // flies the range at once (#234)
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

TEST_CASE("Right on a plane you own opens its fitting screen as Enter does; Left comes back onto "
          "it (#298)") {
    const Prices p;
    NationProgress n;
    n.points = 3500;
    Hangar h = open_hangar(n);
    // The first plane, yours from the start: it's the one to fly, and its fitting screen opens.
    CHECK(hangar_right(h, n, p) == HangarAction::Fit);
    CHECK(n.flying == 0);
    hangar_back_to_plane(h); // Left from its parts: the cursor on that plane, not on Fly
    CHECK(h.row == 0);
    // One to buy: Right does nothing, and never starts a purchase.
    hangar_point(h, 1);
    CHECK(hangar_right(h, n, p) == HangarAction::None);
    CHECK_FALSE(h.confirm);
    CHECK_FALSE(n.planes[1].owned);
    CHECK(h.row == 1);
    // Bought with Enter (two presses), Right opens its fitting screen too.
    CHECK(hangar_select(h, n, p) == HangarAction::None);
    CHECK(hangar_select(h, n, p) == HangarAction::Fit);
    hangar_fitted(h); // Esc or BACK: on to Fly
    CHECK(h.row == kHangarFly);
    hangar_point(h, 0);
    hangar_point(h, 1);
    CHECK(hangar_right(h, n, p) == HangarAction::Fit);
    CHECK(n.flying == 1);
    hangar_back_to_plane(h);
    CHECK(h.row == 1);
    CHECK(h.step == 1);
    // The buttons ignore Right: Fly doesn't fly, Reset doesn't ask, Quit doesn't quit.
    for (const int row : {kHangarFly, kHangarSlotRules, kHangarReset, kHangarQuit}) {
        hangar_point(h, row);
        CHECK(hangar_right(h, n, p) == HangarAction::None);
        CHECK_FALSE(h.confirm);
    }
    // The secret planes have no fitting screen.
    hangar_secret(h, PlaneId::F22A, true, false);
    hangar_point(h, kHangarSecret);
    CHECK(hangar_right(h, n, p) == HangarAction::None);
    CHECK_FALSE(chosen_secret(h));
    hangar_secret(h, PlaneId::XWing, true, false);
    hangar_point(h, kHangarSecret + 1);
    CHECK(hangar_right(h, n, p) == HangarAction::None);
    CHECK_FALSE(chosen_secret(h));
    // The nation tab: the next nation, as before.
    hangar_point(h, kHangarNation);
    CHECK(hangar_right(h, n, p) == HangarAction::NextNation);
}

TEST_CASE("In training Right opens any plane's fitting screen, everything being free (#298)") {
    RangeSetup s;
    s.plane = static_cast<int>(PlaneId::He51B);
    Hangar h = open_training_hangar(Nation::Germany, s);
    hangar_point(h, 2);
    CHECK(hangar_right_training(h, s) == HangarAction::Fit);
    CHECK(s.plane == static_cast<int>(PlaneId::Bf109B));
    hangar_back_to_plane(h);
    CHECK(h.row == 2);
    // Fly doesn't fly the range on Right, nor do Rules or Quit act.
    const RangeSetup before = s;
    for (const int row : {kHangarFly, kHangarRules, kHangarQuit}) {
        hangar_point(h, row);
        CHECK(hangar_right_training(h, s) == HangarAction::None);
    }
    hangar_secret(h, PlaneId::F22A, true, false);
    hangar_point(h, kHangarSecret);
    CHECK(hangar_right_training(h, s) == HangarAction::None); // the F-22 takes no fits
    hangar_secret(h, PlaneId::XWing, true, false);
    hangar_point(h, kHangarSecret + 1);
    CHECK(hangar_right_training(h, s) == HangarAction::None); // nor the XF-77 Starling
    CHECK(s == before);
}

TEST_CASE("Points and prices are in the tuning file, the fits' gains too (#267)") {
    Tuning t;
    std::string errors;
    CHECK(from_tuning("price.step2 = 1000\nscore.chain_max = 6\nprice.gain_engine = 0.2\n"
                      "price.fit_floor = 0.5\n",
                      t, errors));
    CHECK(t.rules.price.step2 == 1000);
    CHECK(t.rules.score.chain_max == doctest::Approx(6.0f));
    CHECK(t.rules.price.gain_engine == doctest::Approx(0.2f));
    CHECK(t.rules.price.fit_floor == doctest::Approx(0.5f));
    // The flat engine and fuel steps are gone: the fits set the figures.
    errors.clear();
    CHECK_FALSE(from_tuning("upgrade.engine_speed = 1.2\n", t, errors));
}

TEST_CASE("Ammunition boxes: half as many rounds again a step, for every gun the pilot fires") {
    const Rules r;
    const auto total = [&](PlaneId id, const Outfit& o) {
        const PlaneRules p = fit_plane(id, o, r.flight, r.damage, r.scale, r.upgrade);
        int n = 0;
        for (int g = 0; g < p.gun_count; ++g) {
            n += p.guns[static_cast<std::size_t>(g)].rounds;
        }
        return n;
    };
    CHECK(total(PlaneId::P12E, Outfit{}) == 1200);
    CHECK(total(PlaneId::P12E, outfit_with(FitPart::Ammo, 1)) == 1800);
    CHECK(total(PlaneId::P12E, outfit_with(FitPart::Ammo, 2)) == 2400);
    CHECK(total(PlaneId::P26A, outfit_with(FitPart::Ammo, 2)) == 2000);
    // The guns a gun fit brings get them too: the Bf 109B's four MG 17s.
    const Outfit guns = outfit_with(FitPart::Guns, 2);
    CHECK(total(PlaneId::Bf109B, guns) == 1840);
    CHECK(total(PlaneId::Bf109B, outfit_with(FitPart::Ammo, 1, guns)) == 2760);
    CHECK(total(PlaneId::Bf109B, outfit_with(FitPart::Ammo, 2, guns)) == 3680);
    // The counter's five digits hold the most there is, every part on its last step.
    for (const Nation nation : kRosterNations) {
        for (const PlaneId id : fighter_line(nation)) {
            CAPTURE(std::string(plane_type(id).id));
            for (int s = 0; s < ladder_steps(id, FitPart::Guns); ++s) {
                Outfit all = outfit_with(FitPart::Guns, s, outfit_with(FitPart::Ammo, 2));
                all.set(FitPart::Gunner, ladder_steps(id, FitPart::Gunner) - 1);
                for (int g = 0; g < kMaxGuns; ++g) {
                    const PlaneRules p = fit_plane(id, all, r.flight, r.damage, r.scale, r.upgrade);
                    CHECK(p.guns[static_cast<std::size_t>(g)].rounds <= 99999);
                }
            }
        }
    }
}

TEST_CASE("The extra ammunition boxes go on the larger ones: bought, fitted and saved so") {
    const Rules r;
    Progress g;
    NationProgress& n = g.nations[0];
    n.planes[0].owned = true;
    n.points = 100000;
    CHECK(fit_price(PlaneId::P12E, FitPart::Ammo, 1, r.price, r.weapon) == 500);
    CHECK(fit_price(PlaneId::P12E, FitPart::Ammo, 2, r.price, r.weapon) == 800);
    CHECK(fit_buy_state(n, 0, FitPart::Ammo, 2, 800) == BuyState::Locked);
    CHECK(buy_fit(n, 0, FitPart::Ammo, 1, 500));
    CHECK(fit_buy_state(n, 0, FitPart::Ammo, 2, 800) == BuyState::Open);
    CHECK(buy_fit(n, 0, FitPart::Ammo, 2, 800));
    n.planes[0].fitted.set(FitPart::Ammo, 2);
    Progress back;
    std::string errors;
    CHECK(from_progress(to_progress(g), back, errors));
    CHECK(back.nations[0].planes[0] == n.planes[0]);
}

TEST_CASE("The rear gunner is a part, on the planes that carried one (#246)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, const Outfit& o) {
        return fit_plane(id, o, r.flight, r.damage, r.scale, r.upgrade);
    };
    const Outfit gunner = outfit_with(FitPart::Gunner, 1);
    // Its own part, shown only on planes that carried a rear gunner: the Bf 110C, the Ju 87D and
    // Japan's Ki-45.
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CAPTURE(std::string(plane_type(id).id));
        const bool carried = id == PlaneId::Bf110C || id == PlaneId::Ju87D || id == PlaneId::Ki45;
        CHECK(takes_rear_gunner(id) == carried);
        CHECK(fit_parts(id) == (carried ? 10 : 9)); // the fitting screen's parts (#262)
        CHECK(ladder_steps(id, FitPart::Gunner) == (carried ? 2 : 1));
    }
    CHECK(fit_name(PlaneId::Bf110C, FitPart::Gunner, 1) == "REAR GUNNER");
    CHECK(fit_name(PlaneId::Ju87D, FitPart::Gunner, 1) == "REAR GUNNER (MG 81Z)");
    CHECK(fit_real(PlaneId::Bf110C, FitPart::Gunner, 1));
    // Its own price, the guns' to start (price.gunner).
    const Prices p;
    CHECK(fit_price(PlaneId::Bf110C, FitPart::Gunner, 1, p, r.weapon) == p.guns);

    for (const PlaneId id : {PlaneId::Bf110C, PlaneId::Ju87D, PlaneId::Ki45}) {
        CAPTURE(std::string(plane_type(id).id));
        const PlaneType& t = plane_type(id);
        // Silent without it: its gun isn't carried, so it never fires and takes no hits.
        const PlaneRules none = fit(id, Outfit{});
        CHECK(none.gun_count == t.gun_count - 1);
        for (int g = 0; g < none.gun_count; ++g) {
            CHECK(none.guns[static_cast<std::size_t>(g)].mount == Mount::Fixed);
        }
        CHECK(none.damage.gunners == 0);
        CHECK(none.damage.gunner_at == 0);
        CHECK(pilot_guns(none) == pilot_guns(fit(id, gunner)));
        // Fitted, it flies: the real gun at the real rate, a dorsal gunner to hit.
        const PlaneRules with = fit(id, gunner);
        REQUIRE(with.gun_count == t.gun_count);
        const GunSpec& rear = with.guns[static_cast<std::size_t>(t.gun_count - 1)];
        CHECK(rear == t.guns[static_cast<std::size_t>(t.gun_count - 1)]);
        CHECK(rear.mount == Mount::Dorsal);
        CHECK(with.damage.gunners == 1);
        // The ammo boxes add to its rounds too (owner, C5).
        const PlaneRules boxes = fit(id, outfit_with(FitPart::Ammo, 1, gunner));
        CHECK(boxes.guns[static_cast<std::size_t>(t.gun_count - 1)].rounds ==
              static_cast<int>(
                  std::lround(static_cast<float>(rear.rounds) * (1.0f + r.upgrade.ammo_step))));
        // Every gun fit keeps the rear gun as it is (#267).
        for (int s = 1; s < ladder_steps(id, FitPart::Guns); ++s) {
            CAPTURE(s);
            const PlaneRules g = fit(id, outfit_with(FitPart::Guns, s, gunner));
            REQUIRE(g.gun_count >= 1);
            CHECK(g.guns[static_cast<std::size_t>(g.gun_count - 1)] == rear);
        }
    }
    // On a plane without one the part does nothing.
    CHECK(fit(PlaneId::Bf109E3, gunner).guns == fit(PlaneId::Bf109E3, Outfit{}).guns);
}

TEST_CASE("Armour the plane came with is fitted, in effect, and can be taken off (#315)") {
    const Rules r;
    // Owner, C6: the P-40E's, F4F-4's and P-38F's armour and sealed tanks.
    for (const PlaneId id : {PlaneId::P40E, PlaneId::F4F4, PlaneId::P38F}) {
        CAPTURE(std::string(plane_type(id).id));
        CHECK(factory_armour(id));
        CHECK(factory_fit(id, FitPart::ArmourPilot, 0));
        CHECK(factory_fit(id, FitPart::Tanks, 0));
        CHECK_FALSE(factory_part(id, FitPart::Armour)); // it opens the zones
        const PlaneRules stock = fit_plane(id, Outfit{}, r.flight, r.damage, r.scale, r.upgrade);
        // In effect without buying: the pilot armoured, a leak running slower.
        CHECK((stock.damage.armour & kArmourPilot) != 0);
        CHECK(stock.damage.leak_tank_s ==
              doctest::Approx(r.damage.leak_tank_s / r.upgrade.sealed_leak));
        // NONE takes it off (owner, 2026-12-10).
        Outfit off;
        fit_armour(id, off, FitPart::ArmourPilot, armour_none_step(id, FitPart::ArmourPilot));
        fit_armour(id, off, FitPart::Tanks, armour_none_step(id, FitPart::Tanks));
        const PlaneRules bare = fit_plane(id, off, r.flight, r.damage, r.scale, r.upgrade);
        CHECK(bare.damage.armour == 0);
        CHECK(bare.damage.leak_tank_s == doctest::Approx(r.damage.leak_tank_s));
    }
    // The F4F-4's kit covers the engine too (owner, Q5).
    CHECK(factory_fit(PlaneId::F4F4, FitPart::ArmourEngine, 0));
    CHECK_FALSE(factory_armour(PlaneId::P40B)); // its sealed tanks are a fit
    CHECK(factory_part(PlaneId::P36A, FitPart::Flaps));
    CHECK_FALSE(factory_part(PlaneId::P36A, FitPart::Armour));
}

TEST_CASE("Factory armour is part of the plane whoever flies it, enemies and escorts too") {
    // Owner, 2026-12-05: as factory flaps are.
    const Rules r;
    for (const PlaneId id : {PlaneId::P40E, PlaneId::F4F4, PlaneId::P38F}) {
        CAPTURE(std::string(plane_type(id).id));
        const auto i = static_cast<std::size_t>(id);
        CHECK((r.planes[i].damage.armour & kArmourPilot) != 0);
        CHECK((r.enemy_planes[i].damage.armour & kArmourPilot) != 0);
        CHECK(r.planes[i].damage.leak_tank_s ==
              doctest::Approx(r.damage.leak_tank_s / r.upgrade.sealed_leak));
    }
    // Every other plane flies unarmoured.
    CHECK(r.planes[static_cast<std::size_t>(PlaneId::P40B)].damage.armour == 0);
    CHECK(r.planes[static_cast<std::size_t>(PlaneId::P40B)].damage.wound_damage ==
          doctest::Approx(r.damage.wound_damage));
}

TEST_CASE("The P-12E's and He 51B's bombs, as the sources have them (owner, 2026-12-06)") {
    const Rules r;
    const auto fit = [&r](PlaneId id, int step) {
        return fit_plane(id, outfit_with(FitPart::Bombs, step), r.flight, r.damage, r.scale,
                         r.upgrade);
    };
    const PlaneRules p12 = fit(PlaneId::P12E, 1);
    CHECK(p12.bombs == 4);
    CHECK(p12.bomb_lb == doctest::Approx(122.0f));
    CHECK(fit(PlaneId::He51B, 0).bombs == 0); // none from the factory
    const PlaneRules he51 = fit(PlaneId::He51B, 2);
    CHECK(he51.bombs == 4); // the C-1's 50 kg bombs
    CHECK(he51.bomb_lb == doctest::Approx(110.2f));
}
