#include "core/base.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "core/dashboard.hpp"
#include "core/menu.hpp"
#include "core/score.hpp"
#include "core/targeting.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// You, a P-12E in the middle of the map heading north.
World you(const Rules& r, float y = 5000.0f) {
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P12E, 5000.0f, y, 0.0f));
    return w;
}

// An enemy fighter at a place. Returns its body.
int enemy(World& w, const Rules& r, float x, float y) {
    const int body = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, x, y, w.bodies[0].z, 0.0f);
    return body;
}

void fly(World& w, const Rules& r, float seconds, InputCommand cmd = {}) {
    const std::array<InputCommand, 1> commands = {cmd};
    for (int t = 0; t < static_cast<int>(seconds * kTicksPerSecond); ++t) {
        step(w, commands, r);
    }
}

void pass(World& w, const Rules& r, float seconds) {
    for (int t = 0; t < static_cast<int>(seconds * kTicksPerSecond) + 2; ++t) {
        base_tick(w, r, kTickSeconds);
    }
}

// The escort, arrived: an SOS and the wait.
void call_escort(World& w, const Rules& r) {
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r));
    pass(w, r, r.base.sos_escort_s);
}

[[nodiscard]] bool has_event(const World& w, EventKind kind) {
    return std::any_of(w.events.begin(), w.events.end(),
                       [kind](const Event& e) { return e.kind == kind; });
}

} // namespace

TEST_CASE("With the runway open, crossing the south edge lands you") {
    const Rules r;
    World w = you(r, 5.0f);
    w.bodies[0].heading_deg = 180.0f;
    fly(w, r, 1.0f);
    CHECK(w.bodies[0].outcome == Outcome::ReturnedHome);
}

TEST_CASE("With it closed, the plane turns itself back north whatever the keys say") {
    const Rules r;
    World w = you(r, 5.0f);
    w.bodies[0].heading_deg = 180.0f;
    w.base.closed_s = 600.0f;
    fly(w, r, 0.2f);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(w.bodies[0].turning_back);
    InputCommand against;
    against.turn = kAxisFull;
    for (int i = 0; i < 20 * kTicksPerSecond && w.bodies[0].turning_back; ++i) {
        fly(w, r, kTickSeconds, against);
        REQUIRE(w.bodies[0].outcome == Outcome::Flying);
    }
    CHECK_FALSE(w.bodies[0].turning_back);
    const float off = std::min(w.bodies[0].heading_deg, 360.0f - w.bodies[0].heading_deg);
    CHECK(off < 10.0f);
}

TEST_CASE("The closed runway counts down and says when it opens") {
    const Rules r;
    World w = you(r);
    w.base.closed_s = 0.5f;
    bool opened = false;
    for (int t = 0; t < kTicksPerSecond; ++t) {
        w.events.clear();
        base_tick(w, r, kTickSeconds);
        opened = opened || has_event(w, EventKind::RunwayOpened);
    }
    CHECK(opened);
    CHECK(w.base.closed_s == 0.0f);
}

TEST_CASE("A bomber reaching your base keeps a closed runway closed longer, not an open one") {
    const Rules r;
    for (const float closed : {60.0f, 0.0f}) {
        World w = you(r);
        w.bodies[0].unhurt = true;
        w.base.closed_s = closed;
        spawn_raid(w, r, PlaneId::Do23G, 1, {}, Skill{}, 9000.0f, 1.0f, 200.0f, 180.0f);
        fly(w, r, 1.0f);
        REQUIRE(w.waves.through == 1);
        const float expected = closed > 0.0f ? closed - 1.0f + r.base.bomber_delay_s : 0.0f;
        CHECK(w.base.closed_s == doctest::Approx(expected).epsilon(0.01));
    }
}

TEST_CASE("An SOS opens a closed runway, once a wave") {
    const Rules r;
    World w = you(r);
    CHECK_FALSE(call_sos(w, r)); // open already
    w.base.closed_s = 60.0f;
    InputCommand call;
    call.sos = true;
    const std::array<InputCommand, 1> commands = {call};
    step(w, commands, r);
    CHECK(has_event(w, EventKind::SosCalled));
    CHECK(w.base.closed_s == 0.0f);
    CHECK(w.base.sos_used);
    CHECK(w.base.sos_open);
    w.base.closed_s = 60.0f;
    CHECK_FALSE(call_sos(w, r)); // used
}

TEST_CASE("The next wave recharges the SOS") {
    const Rules r;
    World w = you(r);
    w.bodies[0].unhurt = true;
    w.waves = start_waves(r, Nation::Germany, 1);
    w.base.sos_used = true;
    for (int t = 0; t < 60 * kTicksPerSecond && w.waves.current == 0; ++t) {
        update_waves(w, r);
    }
    REQUIRE(w.waves.current == 1);
    CHECK_FALSE(w.base.sos_used);
}

TEST_CASE(
    "The escort is four of your nation's, two steps above yours, from the south, after a wait") {
    const Rules r;
    World w = you(r);
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r));
    pass(w, r, r.base.sos_escort_s - 1.0f);
    CHECK(escorts_flying(w) == 0);
    pass(w, r, 1.0f);
    REQUIRE(escorts_flying(w) == 4);
    CHECK(has_event(w, EventKind::EscortArrived));
    for (const Pilot& p : w.pilots) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        CHECK(p.friendly);
        CHECK(p.duty == Duty::Cover);
        CHECK(b.type == static_cast<std::uint8_t>(escort_type(PlaneId::P12E))); // the P-36A
        CHECK(b.y < w.bodies[0].y);
    }
}

TEST_CASE("Taking off: serviced, just north of the edge, the runway closed behind you") {
    const Rules r;
    World w = you(r, 0.0f);
    enemy(w, r, 9000.0f, 9000.0f);
    w.bodies[0].damage.fuselage = 1.0f;
    w.bodies[0].fuel = 0.1f;
    w.bodies[0].heading_deg = 180.0f;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    const Body bandit = w.bodies[1];
    CHECK_FALSE(land(w));
    take_off(w, r, -1);
    const Body& me = w.bodies[0];
    const Body fresh = new_plane(r, PlaneId::P12E, me.x, me.y, 0.0f);
    CHECK(me.outcome == Outcome::Flying);
    CHECK(me.y == doctest::Approx(r.base.takeoff_u));
    CHECK(me.heading_deg == doctest::Approx(0.0f));
    CHECK(me.z == doctest::Approx(fresh.z));
    CHECK(me.fuel == doctest::Approx(1.0f));
    CHECK(damage_share(me, plane_of(r, me).damage) == doctest::Approx(0.0f));
    CHECK(w.base.closed_s == doctest::Approx(r.base.closed_s));
    CHECK(w.bodies[1].x == bandit.x); // the battle as you left it
    CHECK(w.bodies[1].y == bandit.y);
}

TEST_CASE("After an SOS landing the escort stays a while past take-off, then heads home") {
    const Rules r;
    World w = you(r);
    call_escort(w, r);
    w.bodies[0].outcome = Outcome::ReturnedHome;
    CHECK(land(w));
    take_off(w, r, -1);
    CHECK_FALSE(w.base.sos_open);
    CHECK(escorts_flying(w) == 4);
    pass(w, r, r.base.escort_after_s);
    CHECK(escorts_flying(w) == 0);
    w.bodies[0].unhurt = true;
    fly(w, r, 90.0f);
    for (const Pilot& p : w.pilots) {
        CHECK(w.bodies[static_cast<std::size_t>(p.body)].outcome != Outcome::Flying);
    }
}

TEST_CASE("Your escort stays in the battle area while you skirt the south edge") {
    const Rules r;
    World w = you(r, 60.0f);
    w.bodies[0].unhurt = true;
    w.bodies[0].heading_deg = 90.0f;
    call_escort(w, r);
    fly(w, r, 20.0f);
    CHECK(escorts_flying(w) == 4);
}

TEST_CASE("Land before the escort arrives and it meets you at take-off") {
    const Rules r;
    World w = you(r);
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r));
    w.bodies[0].outcome = Outcome::ReturnedHome;
    CHECK(land(w));
    CHECK(w.base.escort_waiting);
    CHECK(w.pilots.empty());
    take_off(w, r, -1);
    CHECK(escorts_flying(w) == 4);
}

TEST_CASE("A landing without an SOS sends any escort home") {
    const Rules r;
    World w = you(r);
    call_escort(w, r);
    w.base.sos_open = false; // as after an SOS landing and take-off
    w.bodies[0].outcome = Outcome::ReturnedHome;
    CHECK_FALSE(land(w));
    take_off(w, r, -1);
    CHECK(escorts_flying(w) == 0);
}

TEST_CASE("Your escort and you can't hurt each other") {
    const Rules r;
    World w = you(r);
    const int bandit = enemy(w, r, 9000.0f, 9000.0f);
    call_escort(w, r);
    const int friend_body = w.pilots.back().body;
    CHECK(team_of(w, 0) == Team::Player);
    CHECK(team_of(w, bandit) == Team::Enemy);
    CHECK(team_of(w, friend_body) == Team::Escort);
    CHECK(spared(w, 0, friend_body));
    CHECK(spared(w, friend_body, 0));
    CHECK_FALSE(spared(w, friend_body, bandit));
    CHECK_FALSE(spared(w, bandit, friend_body));
    CHECK_FALSE(spared(w, bandit, 0));
    CHECK_FALSE(spared(w, 0, bandit));
    CHECK_FALSE(spared(w, -2, 0)); // flak

    Body& escort = w.bodies[static_cast<std::size_t>(friend_body)];
    escort.x = w.bodies[0].x;
    escort.y = w.bodies[0].y;
    escort.z = w.bodies[0].z;
    collide(w, r);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(escort.outcome == Outcome::Flying);
}

TEST_CASE("Enemy fighters go for whoever is nearer; your gauge and the waves ignore the escort") {
    const Rules r;
    World w = you(r);
    call_escort(w, r);
    CHECK_FALSE(wave_up(w));
    CHECK(enemies_alive(w) == 0);
    TargetLock lock;
    update_lock(lock, w, 0, true);
    CHECK(lock.body == -1);

    const int friend_body = w.pilots.front().body;
    const Body& near = w.bodies[static_cast<std::size_t>(friend_body)];
    const float x = near.x;
    const float y = near.y - 100.0f;
    const int bandit = enemy(w, r, x, y);
    Pilot& pilot = w.pilots.back();
    (void)ai_command(pilot, w, r, w.rng);
    CHECK(pilot.target != 0);
    CHECK(team_of(w, pilot.target) == Team::Escort);
    w.bodies[0].x = w.bodies[static_cast<std::size_t>(bandit)].x;
    w.bodies[0].y = w.bodies[static_cast<std::size_t>(bandit)].y + 20.0f;
    pilot.look_s = 0.0f;
    (void)ai_command(pilot, w, r, w.rng);
    CHECK(pilot.target == 0);
}

TEST_CASE("Your escort's kills pay half, outside your chain and tally") {
    const Rules r;
    World w = you(r);
    w.bodies[0].unhurt = true;
    const int bandit = enemy(w, r, 9000.0f, 9000.0f);
    call_escort(w, r);
    const int friend_body = w.pilots.back().body;
    w.pilots.front().escort_by = friend_body;
    w.bodies[static_cast<std::size_t>(bandit)].damage.going_down = true;
    fly(w, r, kTickSeconds);
    const auto down = std::find_if(w.events.begin(), w.events.end(),
                                   [](const Event& e) { return e.kind == EventKind::EnemyDown; });
    REQUIRE(down != w.events.end());
    CHECK(down->who == bandit);
    CHECK(down->by == friend_body);
    CHECK(w.waves.kills == 0);
    RunScore s;
    score_tick(s, w, r.score, kTickSeconds);
    CHECK(s.points == r.score.fighter_points / 2);
    CHECK(s.chain == 0);
    CHECK(s.fighters == 0);
}

TEST_CASE("With no waves, as in training, each take-off recharges the SOS") {
    const Rules r;
    for (const bool waves : {false, true}) {
        World w = you(r);
        if (waves) {
            w.waves = start_waves(r, Nation::Germany, 1);
        }
        w.base.sos_used = true;
        w.bodies[0].outcome = Outcome::ReturnedHome;
        take_off(w, r, -1);
        CHECK(w.base.sos_used == waves);
    }
}

TEST_CASE("The run's tally adds each sortie, banking only those that got home") {
    RunTally t;
    RunScore s;
    s.fighters = 2;
    s.bombers = 1;
    Payout home;
    home.banked = true;
    home.total = 500;
    add_sortie(t, s, home);
    add_sortie(t, s, Payout{});
    CHECK(t.fighters == 4);
    CHECK(t.bombers == 2);
    CHECK(t.landings == 1);
    CHECK(t.banked == 500);
}

TEST_CASE("The strip warns of a closed runway with the time left and the SOS key") {
    MessageInput in;
    in.status = "WAVE 1";
    in.runway_warn_s = 82.4f;
    CHECK(panel_message(in).text == "RUNWAY CLOSED - 01:23");
    in.sos_key = "P";
    CHECK(panel_message(in).text == "RUNWAY CLOSED - 01:23   P: SOS");
    in.turning_back = true;
    CHECK(panel_message(in).text == "RUNWAY CLOSED: TURNING BACK");
}

TEST_CASE("The base panel: take off, shop or stand down; no shop after an SOS") {
    Menu m;
    Settings s;
    open_base(m, false);
    CHECK(menu_rows(m.page) == 3);
    CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::None); // no way out but a choice
    CHECK(m.page == MenuPage::Base);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::TakeOff);
    CHECK(m.page == MenuPage::Closed);

    open_base(m, false);
    m.row = kBaseShop;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Shop);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Buy);
    m.shop_confirm = 0;
    menu_input(m, MenuInput::Down, s);
    CHECK(m.shop_confirm == -1); // moving off a row forgets the first press
    CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Base);

    open_base(m, true);
    m.row = kBaseShop;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Base);
    m.row = kBaseStandDown;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::StandDown);

    open_base(m, false);
    m.training = true;
    CHECK(menu_rows(m.page, m.training) == 2);
    m.row = 1;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::LeaveTraining);
}

TEST_CASE("Rearming at base fills the bigger ammunition boxes you've fitted") {
    Rules r;
    const int fit =
        r.add_fit({PlaneId::P12E, static_cast<UpgradeSet>(upgrade_bit(Upgrade::Ammo) |
                                                          upgrade_bit(Upgrade::Ammo2))});
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P12E, 1440.0f, 100.0f, 180.0f, fit));
    CHECK(w.bodies[0].loadout.guns[0].rounds == 1200);
    w.bodies[0].loadout.guns[0].rounds = 3;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    take_off(w, r, fit);
    CHECK(w.bodies[0].loadout.guns[0].rounds == 1200);
}

TEST_CASE("The Upgrades page and the shop have a row each; Left and Right cycle tiers") {
    // REAR GUNNER only for a plane with a rear gunner (#246).
    CHECK(menu_rows(MenuPage::Upgrades) == kUpgradeRows);
    CHECK(menu_rows(MenuPage::Shop) == kUpgradeRows);
    CHECK(menu_rows(MenuPage::Upgrades, false, false, false, true) == kUpgradeRows + 1);
    CHECK(menu_rows(MenuPage::Shop, false, false, false, true) == kUpgradeRows + 1);
    Menu m;
    Settings s;
    m.page = MenuPage::Upgrades;
    m.row = 6; // fire suppression
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.range.upgrades == upgrade_bit(Upgrade::Suppression));
    (void)menu_input(m, MenuInput::Select, s);
    CHECK(tiers_fitted(s.range.upgrades, 6) == 2);
    (void)menu_input(m, MenuInput::Left, s);
    CHECK(tiers_fitted(s.range.upgrades, 6) == 1);
    CHECK(menu_click(m, 6, 0, s, -1) == MenuAction::SettingsChanged); // the "<"
    CHECK(tiers_fitted(s.range.upgrades, 6) == 0);
}

TEST_CASE("At base the shop lists your plane's rows: REAR GUNNER only on a plane with one (#246)") {
    for (const bool gunner : {false, true}) {
        CAPTURE(gunner);
        Menu m;
        Settings s;
        // The range plane is the other kind: the base pages must not take their rows from it.
        s.range.plane = static_cast<int>(gunner ? PlaneId::Bf109E3 : PlaneId::Bf110C);
        m.home = Nation::Germany;
        open_base(m, false);
        m.rear_gunner = gunner; // as fill_shop sets it for the plane you fly
        menu_input(m, MenuInput::Down, s);
        REQUIRE(m.row == kBaseShop);
        menu_input(m, MenuInput::Select, s);
        REQUIRE(m.page == MenuPage::Shop);
        CHECK(m.rear_gunner == gunner);
        CHECK(menu_rows(m.page, m.training, m.preflight, m.foe_choice, m.rear_gunner) ==
              kUpgradeRows + (gunner ? 1 : 0));
    }
    // And nothing can sell a rear gunner to a plane that never had one.
    NationProgress n{Nation::Germany};
    n.points = 100000;
    for (std::size_t i = 0; i < n.planes.size(); ++i) {
        n.planes[i].owned = true;
    }
    const FighterLine line = fighter_line(Nation::Germany);
    for (std::size_t step = 0; step < line.size(); ++step) {
        CAPTURE(std::string(plane_type(line[step]).id));
        const BuyState state =
            upgrade_state(n, static_cast<int>(step), Upgrade::RearGunner, Prices{});
        CHECK((state == BuyState::Locked) == !takes_rear_gunner(line[step]));
    }
}
