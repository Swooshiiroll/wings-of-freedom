#include "core/game_rules.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include "core/base.hpp"
#include "core/flak.hpp"
#include "core/score.hpp"
#include "core/seats.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The game rules in the battle (design/bots_and_rules.md; #361, step 2A): each rule's choices do
// what the spec says. The defaults' own play is pinned by the other tests, and singleplayer's by
// the fingerprint in test_trace.cpp.

namespace {

// A game of `n` seats, each flying a P-12E.
World game(Rules& r, int n) {
    r.fits.clear();
    r.fitted.clear();
    for (int s = 0; s < n; ++s) {
        r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, n, 0xffu);
    return w;
}

// A singleplayer world: you over the middle of the map.
World alone(const Rules& r) {
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, static_cast<float>(14000), 3000.0f, 0.0f));
    return w;
}

void fly(World& w, const Rules& r, float seconds, std::vector<InputCommand> cmds = {}) {
    cmds.resize(std::max<std::size_t>(1, w.seats.size()));
    for (int t = 0; t < static_cast<int>(seconds * kTicksPerSecond); ++t) {
        step(w, cmds, r);
    }
}

void press_sos(World& w, const Rules& r, int s) {
    std::vector<InputCommand> cmds(std::max<std::size_t>(1, w.seats.size()));
    cmds[static_cast<std::size_t>(s)].sos = true;
    step(w, cmds, r);
}

[[nodiscard]] bool has_event(const World& w, EventKind kind) {
    return std::any_of(w.events.begin(), w.events.end(),
                       [kind](const Event& e) { return e.kind == kind; });
}

// An enemy fighter far from everyone (it keeps a wave up). Returns its body.
int far_enemy(World& w, const Rules& r) {
    const int body = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, 30000.0f, 30000.0f, 200.0f, 180.0f);
    return body;
}

void land_seat(World& w, int s) {
    Body& b = w.bodies[static_cast<std::size_t>(s)];
    b.y = 1.0f;
    b.heading_deg = 180.0f;
}

// How many fighters wave `first` brings under the scaling, in singleplayer.
int arrived(WaveScaling scaling, int first) {
    const Rules r;
    World w = alone(r);
    w.match.rules.waves = scaling;
    w.waves = start_waves(r, Nation::Germany, first);
    InputCommand circle;
    circle.turn = 127;
    for (int t = 0; t < 30 * kTicksPerSecond; ++t) {
        step(w, std::vector<InputCommand>{circle}, r);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::WaveArrived) {
                return static_cast<int>(e.damage);
            }
        }
    }
    return -1;
}

} // namespace

TEST_CASE("Wave Scaling scales the whole wave, rounded half up once and never below 1") {
    const int n = wave_fighters(4, Rules{}.wave.raid_every);
    REQUIRE(n > 1);
    CHECK(arrived(WaveScaling::Standard, 4) == n);
    CHECK(arrived(WaveScaling::Double, 4) == 2 * n);
    CHECK(arrived(WaveScaling::Half, 4) ==
          static_cast<int>(std::floor(static_cast<float>(n) * 0.5f + 0.5f)));
    CHECK(arrived(WaveScaling::Quarter, 4) ==
          std::max(1, static_cast<int>(std::floor(static_cast<float>(n) * 0.25f + 0.5f))));
    CHECK(arrived(WaveScaling::Quarter, 1) == 1); // wave 1's one fighter stays one
}

TEST_CASE("A fixed Enemy Fighting Style is every fighter's") {
    for (const auto& [rule, style] : {std::pair{FightStyle::TurnFight, Style::Turn},
                                      std::pair{FightStyle::ClimbDive, Style::DiveClimb},
                                      std::pair{FightStyle::HitRun, Style::HeadOn}}) {
        const Rules r;
        World w = alone(r);
        w.match.rules.style = rule;
        w.waves = start_waves(r, Nation::Germany, 8);
        fly(w, r, 15.0f);
        REQUIRE_FALSE(w.pilots.empty());
        for (const Pilot& p : w.pilots) {
            CAPTURE(static_cast<int>(rule));
            CHECK(p.style == style);
        }
    }
}

TEST_CASE("In a network game each enemy fighter is one of the nations ticked") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.enemy_nations = kEnemyUS | kEnemyUK;
    w.waves = start_waves(r, Nation::Germany, 12);
    std::set<Nation> seen;
    for (int t = 0; t < 40 * kTicksPerSecond; ++t) {
        step(w, std::vector<InputCommand>(2), r);
    }
    for (const Pilot& p : w.pilots) {
        seen.insert(plane_type(w.bodies[static_cast<std::size_t>(p.body)].type).nation);
    }
    REQUIRE_FALSE(seen.empty());
    CHECK(seen.count(Nation::Germany) == 0);
    CHECK(seen.size() == 2); // both come, fighter by fighter
}

TEST_CASE("Each flak gun is one of the nations ticked, or the run's") {
    Rng rng{7};
    const FlakField mixed =
        place_flak(Nation::Germany, FlakParams{}, rng, {Nation::US, Nation::UK});
    std::set<Nation> seen;
    for (const FlakGun& g : mixed.guns) {
        seen.insert(g.nation);
        CHECK(g.hp == doctest::Approx(flak_stats(g.nation, g.kind).hp));
    }
    CHECK(seen == std::set<Nation>{Nation::US, Nation::UK});
    Rng again{7};
    const FlakField one = place_flak(Nation::UK, FlakParams{}, again);
    for (const FlakGun& g : one.guns) {
        CHECK(g.nation == Nation::UK);
    }
}

TEST_CASE("Friendly Fire: teammates' weapons and collisions by its choice") {
    for (const FriendlyFire f : {FriendlyFire::None, FriendlyFire::CollisionsOnly,
                                 FriendlyFire::WeaponsOnly, FriendlyFire::All}) {
        Rules r;
        World w = game(r, 2);
        w.match.rules.friendly_fire = f;
        CAPTURE(static_cast<int>(f));
        const bool weapons = f == FriendlyFire::WeaponsOnly || f == FriendlyFire::All;
        const bool collisions = f == FriendlyFire::CollisionsOnly || f == FriendlyFire::All;
        CHECK(spared(w, 0, 1) == !weapons);
        CHECK(can_collide(w, r, 0, 1) == collisions);
        CHECK_FALSE(spared(w, 0, 0)); // your own bombs still reach you
    }
}

TEST_CASE("Penalty +1:-1: the victim keeps theirs and takes as much again from the guilty") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.penalty = Penalty::PlusMinus;
    w.seats[0].score.points = 400; // the owner's example
    w.seats[0].score.chain = 3;
    w.seats[0].score.chain_s = 10.0f;
    w.seats[1].score.points = 300;
    w.seats[0].last_hit = 1; // the teammate's hit sent it down
    w.bodies[0].damage.going_down = true;
    w.bodies[0].outcome = Outcome::ShotDown;
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].teamkills == 1);
    CHECK(w.seats[0].score.points == 700);
    CHECK(w.seats[1].score.points == 0);
    CHECK(w.seats[0].score.chain == 0); // the multiplier resets, as on any death
}

TEST_CASE("Penalty None: a teammate's teamkill costs the victim nothing, and nobody else (#423)") {
    for (const MultiplierRule m :
         {MultiplierRule::Timed, MultiplierRule::PerWave, MultiplierRule::Persistent}) {
        CAPTURE(static_cast<int>(m));
        Rules r;
        World w = game(r, 3);
        w.match.rules.penalty = Penalty::None;
        w.match.rules.multiplier = m;
        const float window = m == MultiplierRule::Timed ? 10.0f : 0.0f;
        w.seats[0].score.points = 400;
        w.seats[0].score.chain = 3;
        w.seats[0].score.chain_s = window;
        w.seats[1].score.points = 300;
        w.seats[2].score.chain = 2;
        w.seats[2].score.chain_s = window;
        w.seats[0].last_hit = 1; // the teammate's hit sent it down
        w.bodies[0].damage.going_down = true;
        w.bodies[0].outcome = Outcome::ShotDown;
        fly(w, r, kTickSeconds);
        REQUIRE(w.seats[0].state == SeatState::Down);
        CHECK(w.seats[0].deaths == 1);
        CHECK(w.seats[1].teamkills == 1); // still counted
        CHECK(w.seats[0].score.points == 400);
        CHECK(w.seats[1].score.points == 300);
        CHECK(w.seats[0].score.chain == 3); // kept, as on a landing
        CHECK(w.seats[2].score.chain == 2); // under Persistent too: nobody's resets
        if (m == MultiplierRule::Timed) {   // its timer runs on while you're down
            fly(w, r, 5.0f);
            REQUIRE(w.seats[0].state == SeatState::Down); // the default 10 s Delay
            CHECK(w.seats[0].score.chain == 3);
            CHECK(w.seats[0].score.chain_s == doctest::Approx(5.0f).epsilon(0.02));
            fly(w, r, 5.0f);
            CHECK(w.seats[0].score.chain == 0); // and ends the chain when it runs out
        }
    }
}

TEST_CASE("Penalty None: a plane down with no teammate to blame loses all, as before (#423)") {
    // Sent down with nothing recorded, by the plane's own bomb, or by flak's hit after a
    // teammate's; or a teammate's hit last, but still flyable and into the ground: nobody's
    // teamkill (the hit that sent it down decides, #423).
    for (int how = 0; how < 4; ++how) {
        CAPTURE(how);
        Rules r;
        World w = game(r, 2);
        w.match.rules.penalty = Penalty::None;
        w.match.rules.multiplier = MultiplierRule::Persistent;
        w.seats[0].score.points = 400;
        w.seats[0].score.chain = 3;
        w.seats[1].score.chain = 2;
        w.seats[0].last_hit = std::array{-1, 0, -2, 1}[static_cast<std::size_t>(how)];
        w.bodies[0].damage.going_down = how != 3;
        w.bodies[0].outcome = how == 3 ? Outcome::Crashed : Outcome::ShotDown;
        fly(w, r, kTickSeconds);
        CHECK(w.seats[0].score.points == 0);
        CHECK(w.seats[0].score.chain == 0);
        CHECK(w.seats[1].score.chain == 0); // Persistent: a player shot down resets everyone's
        CHECK(w.seats[0].teamkills == 0);
        CHECK(w.seats[1].teamkills == 0);
    }
}

TEST_CASE("The aiming tolerances: the enemy's band, and the host's rule for every player") {
    GameRules g;
    CHECK(enemy_height_rule(g) == HeightRule::Forgiving);
    g.enemy_aim = EnemyAim::Tight;
    CHECK(enemy_height_rule(g) == HeightRule::Strict);
    CHECK_FALSE(forced_player_rule(g).has_value()); // User: each player's own
    g.player_aim = PlayerAim::None;
    CHECK(forced_player_rule(g) == HeightRule::AutoAim);
    g.player_aim = PlayerAim::Loose;
    CHECK(forced_player_rule(g) == HeightRule::Forgiving);
    g.player_aim = PlayerAim::Tight;
    CHECK(forced_player_rule(g) == HeightRule::Strict);
    // Today's options as their nearest rules (owner).
    CHECK(enemy_aim_of(HeightRule::AutoAim) == EnemyAim::Loose);
    CHECK(enemy_aim_of(HeightRule::Strict) == EnemyAim::Tight);
    CHECK(collisions_of(false) == Collisions::EnemiesOnly);
    CHECK(friendly_fire_of(false) == FriendlyFire::None);
    CHECK(penalty_of(true) == Penalty::OneOne);
}

TEST_CASE("Life Rule: Instant at once, Time Delay after its delay, Permadeath never") {
    {
        Rules r;
        World w = game(r, 2);
        w.match.rules.life = LifeRule::Instant;
        w.bodies[0].outcome = Outcome::Crashed;
        fly(w, r, kTickSeconds);
        REQUIRE(w.seats[0].state == SeatState::Down);
        fly(w, r, kTickSeconds);
        CHECK(w.seats[0].state == SeatState::Flying);
    }
    {
        Rules r;
        World w = game(r, 2);
        w.match.rules.delay_s = 25;
        w.bodies[0].outcome = Outcome::Crashed;
        fly(w, r, 24.0f);
        CHECK(w.seats[0].state == SeatState::Down);
        fly(w, r, 2.0f);
        CHECK(w.seats[0].state == SeatState::Flying);
    }
    {
        Rules r;
        World w = game(r, 2);
        w.match.rules.life = LifeRule::Permadeath;
        w.bodies[0].outcome = Outcome::Crashed;
        fly(w, r, 60.0f);
        CHECK(w.seats[0].state == SeatState::Down); // out until the game ends
        CHECK_FALSE(w.match.over);                  // the other one still flies
    }
}

TEST_CASE("Life Rule Wave Clear: back when the wave is cleared") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.life = LifeRule::WaveClear;
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.current = 1;
    w.waves.timer_s = 1000.0f;
    const int e = far_enemy(w, r); // the wave is still up
    w.bodies[0].outcome = Outcome::Crashed;
    fly(w, r, 5.0f);
    CHECK(w.seats[0].state == SeatState::Down);
    w.bodies[static_cast<std::size_t>(e)].outcome = Outcome::ShotDown; // its last enemy down
    fly(w, r, 0.1f);
    CHECK(w.waves.cleared);
    CHECK(w.seats[0].state == SeatState::Flying);
}

TEST_CASE("Runway Time is the time at base") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.runway_time_s = 45;
    land_seat(w, 0);
    fly(w, r, 44.0f);
    CHECK(w.seats[0].state == SeatState::AtBase);
    fly(w, r, 2.0f);
    CHECK(w.seats[0].state == SeatState::Flying);
}

TEST_CASE("The Return Window: open while it runs, then shut until its landers' cooldown is done") {
    Rules r;
    World w = game(r, 3);
    w.match.rules.return_window_s = 15;
    w.match.rules.runway_time_s = 30;
    w.match.rules.cooldown_s = 30;
    land_seat(w, 0);
    fly(w, r, 5.0f);
    CHECK(w.base.window_s > 0.0f); // the first landing started it
    CHECK_FALSE(runway_shut(w.base));
    land_seat(w, 1); // inside the window: a normal landing too
    fly(w, r, 11.0f);
    CHECK(w.base.window_s < 0.0f); // run out
    CHECK(w.base.pending);         // shut while its landers are at base
    CHECK(runway_shut(w.base));
    // The dial's wait: the last lander's time left at base, plus the cooldown.
    CHECK(w.base.closed_s > 30.0f);
    fly(w, r, 20.0f); // both have taken off (at about 30 s and 35 s)
    CHECK(w.seats[0].state == SeatState::Flying);
    CHECK(w.seats[1].state == SeatState::Flying);
    CHECK_FALSE(w.base.pending);
    CHECK(runway_shut(w.base)); // the cooldown, from the last take-off
    fly(w, r, 30.0f);
    CHECK_FALSE(runway_shut(w.base));
}

TEST_CASE("Runway Usage Open never shuts; Once shuts until the next wave's clear") {
    {
        Rules r;
        World w = game(r, 2);
        w.match.rules.runway = RunwayUsage::Open;
        land_seat(w, 0);
        fly(w, r, 60.0f);
        CHECK(w.base.window_s < 0.0f);
        CHECK_FALSE(runway_shut(w.base));
    }
    {
        Rules r;
        World w = game(r, 2);
        w.match.rules.runway = RunwayUsage::Once;
        w.waves = start_waves(r, Nation::Germany, 1);
        w.waves.current = 1;
        w.waves.timer_s = 1000.0f;
        const int e = far_enemy(w, r);
        land_seat(w, 0);
        fly(w, r, static_cast<float>(w.match.rules.return_window_s) + 1.0f);
        CHECK(w.base.shut_for_wave);
        CHECK(runway_shut(w.base));
        fly(w, r, 60.0f);
        CHECK(runway_shut(w.base)); // no clock: the wave is still up
        w.bodies[static_cast<std::size_t>(e)].outcome = Outcome::ShotDown;
        fly(w, r, 0.1f);
        CHECK_FALSE(runway_shut(w.base)); // its clear opens it (owner)
    }
}

TEST_CASE("Singleplayer's take-off shuts the runway by Runway Usage; Training keeps today's") {
    for (const RunwayUsage u : {RunwayUsage::Cooldown, RunwayUsage::Once, RunwayUsage::Open}) {
        const Rules r;
        World w = alone(r);
        w.match.rules.runway = u;
        w.match.rules.cooldown_s = 90;
        w.bodies[0].outcome = Outcome::ReturnedHome;
        CHECK_FALSE(land(w));
        take_off(w, r, -1);
        CAPTURE(static_cast<int>(u));
        CHECK(w.base.closed_s == doctest::Approx(u == RunwayUsage::Cooldown ? 90.0f : 0.0f));
        CHECK(w.base.shut_for_wave == (u == RunwayUsage::Once));
        CHECK(runway_shut(w.base) == (u != RunwayUsage::Open));
        // Training: today's runway, whatever the rules.
        take_off(w, r, -1, kTrainingRunwayS);
        CHECK(w.base.closed_s == doctest::Approx(kTrainingRunwayS));
        CHECK_FALSE(w.base.shut_for_wave);
    }
}

TEST_CASE("The SOS rule: Disabled, Every Wave's recharge, Once per Game's none, Unlimited") {
    const auto calls = [](SosRule rule, int times, bool new_wave_between) {
        const Rules r;
        World w = alone(r);
        w.match.rules.sos = rule;
        w.waves = start_waves(r, Nation::Germany, 1);
        int called = 0;
        for (int i = 0; i < times; ++i) {
            w.base.closed_s = 60.0f;
            w.base.sos_open = false;
            called += call_sos(w, r) ? 1 : 0;
            if (new_wave_between) {
                w.waves.timer_s = 0.0f; // the next wave sets out now
                w.waves.cleared = true;
                fly(w, r, kTickSeconds);
            }
        }
        return called;
    };
    CHECK(calls(SosRule::Disabled, 2, true) == 0);
    CHECK(calls(SosRule::EveryWave, 2, false) == 1);
    CHECK(calls(SosRule::EveryWave, 2, true) == 2);
    CHECK(calls(SosRule::OncePerGame, 2, true) == 1);
    CHECK(calls(SosRule::Unlimited, 3, false) == 3);
}

TEST_CASE("SOS Once per Player: each player's own; Voting Open calls it at once") {
    Rules r;
    World w = game(r, 3);
    w.match.rules.sos = SosRule::OncePerPlayer;
    w.match.rules.voting = SosVoting::Open;
    w.base.closed_s = 60.0f;
    press_sos(w, r, 0);
    CHECK(has_event(w, EventKind::SosCalled)); // no asking under Open (owner)
    CHECK_FALSE(has_event(w, EventKind::SosAsked));
    CHECK(w.seats[0].sos_used);
    CHECK_FALSE(w.base.sos_used);
    w.base = BaseState{};
    w.base.closed_s = 60.0f;
    press_sos(w, r, 0);
    CHECK_FALSE(has_event(w, EventKind::SosCalled)); // seat 0's is used
    press_sos(w, r, 1);
    CHECK(has_event(w, EventKind::SosCalled)); // seat 1's isn't
    CHECK(w.seats[1].sos_used);
}

TEST_CASE("Points: Individual pays the one credited, Split those flying, Shared everyone") {
    const auto pay = [](PointsRule rule, bool third_at_base) {
        Rules r;
        World w = game(r, 3);
        w.match.rules.points = rule;
        if (third_at_base) {
            w.seats[2].state = SeatState::AtBase;
        }
        const int e = far_enemy(w, r);
        w.events.clear();
        w.events.push_back(Event{EventKind::EnemyDown, e, 1, 0.0f, 0.0f, 0.0f, 0.0f});
        seats_score(w, r);
        return std::vector<int>{w.seats[0].score.points, w.seats[1].score.points,
                                w.seats[2].score.points};
    };
    const int k = Rules{}.score.fighter_points;
    CHECK(pay(PointsRule::Shared, false) == std::vector<int>{k, k, k});
    CHECK(pay(PointsRule::Individual, false) == std::vector<int>{0, k, 0});
    const int third = static_cast<int>(std::floor(static_cast<float>(k) / 3.0f + 0.5f));
    CHECK(pay(PointsRule::Split, false) == std::vector<int>{third, third, third});
    const int half = static_cast<int>(std::floor(static_cast<float>(k) / 2.0f + 0.5f));
    CHECK(pay(PointsRule::Split, true) == std::vector<int>{half, half, 0}); // the players flying
}

TEST_CASE("With no player in the air, kills pay x1 and build nothing; a landing keeps yours") {
    Rules r;
    World w = game(r, 2);
    const int e = far_enemy(w, r);
    // A chain going, then everyone off the air: it resets, and a kill pays x1 outside it.
    for (Seat& seat : w.seats) {
        seat.score.chain = 3;
        seat.score.chain_s = 10.0f;
        seat.state = SeatState::AtBase;
    }
    w.events.clear();
    w.events.push_back(Event{EventKind::EnemyDown, e, 0, 0.0f, 0.0f, 0.0f, 0.0f});
    seats_score(w, r);
    CHECK(w.seats[0].score.chain == 0);
    CHECK(w.seats[0].score.points == r.score.fighter_points);
    CHECK(w.seats[1].score.chain == 0);

    // A landing keeps your multiplier while the other one flies (owner).
    Rules r2;
    World v = game(r2, 2);
    v.seats[0].score.chain = 3;
    v.seats[0].score.chain_s = 10.0f;
    land_seat(v, 0);
    fly(v, r2, 0.2f);
    REQUIRE(v.seats[0].state == SeatState::AtBase);
    CHECK(v.seats[0].score.chain == 3);
}

TEST_CASE("The Multiplier: Timed's window, Per Wave's clear, Persistent's shot down") {
    GameRules g;
    g.mult_timer_s = 45;
    CHECK(score_params(ScoreParams{}, g).chain_window_s == doctest::Approx(45.0f));
    g.multiplier = MultiplierRule::PerWave;
    CHECK(score_params(ScoreParams{}, g).chain_window_s == 0.0f);
    CHECK(score_params(ScoreParams{}, g).chain_per_wave);
    g.multiplier = MultiplierRule::Persistent;
    CHECK(score_params(ScoreParams{}, g).chain_window_s == 0.0f);
    CHECK_FALSE(score_params(ScoreParams{}, g).chain_per_wave);

    // Untimed, the chain doesn't run out.
    ScoreParams untimed = ScoreParams{};
    untimed.chain_window_s = 0.0f;
    RunScore s;
    score_points(s, 100, untimed);
    score_points(s, 100, untimed);
    CHECK(s.chain == 2);
    World quiet;
    score_tick(s, quiet, untimed, 600.0f);
    CHECK(s.chain == 2);
    // Per Wave: a wave's clear ends it.
    untimed.chain_per_wave = true;
    quiet.events.push_back(Event{EventKind::WaveCleared, 1, -1, 0.0f, 0.0f, 0.0f, 0.0f});
    score_tick(s, quiet, untimed, kTickSeconds);
    CHECK(s.chain == 0);

    // Persistent in multiplayer: a player shot down resets everyone's.
    Rules r;
    World w = game(r, 2);
    w.match.rules.multiplier = MultiplierRule::Persistent;
    w.seats[1].score.chain = 4;
    w.bodies[0].outcome = Outcome::ShotDown;
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].score.chain == 0);
}

TEST_CASE("Every default rule is one of its choices, and nothing else is") {
    CHECK(rules_valid(GameRules{}));
    CHECK(rules_valid(default_rules(RulesContext{false, false, false, false, false})));
    GameRules r;
    r.enemy_nations = 0;
    CHECK_FALSE(rules_valid(r));
    r = GameRules{};
    r.enemy_nations = 16; // no such nation
    CHECK_FALSE(rules_valid(r));
    for (int* v : {&r.delay_s, &r.runway_time_s, &r.return_window_s, &r.cooldown_s, &r.vote_s,
                   &r.sos_window_s, &r.mult_timer_s}) {
        r = GameRules{};
        const int kept = *v;
        *v = 0;
        CHECK_FALSE(rules_valid(r));
        *v = kept + 1;
        CHECK_FALSE(rules_valid(r));
    }
}

TEST_CASE(
    "The runway dial: the cooldown its full turn, the longest wait while pending, Once full") {
    World w;
    w.match.rules.cooldown_s = 90;
    CHECK(runway_dial(w).closed_s == 0.0f); // open
    CHECK(runway_dial(w).full_s == doctest::Approx(90.0f));
    w.base.closed_s = 40.0f;
    CHECK(runway_dial(w).closed_s == doctest::Approx(40.0f));
    CHECK(runway_dial(w).full_s == doctest::Approx(90.0f));
    w.base.pending = true; // a lander's 25 s left at base, then the cooldown
    w.base.closed_s = 115.0f;
    CHECK(runway_dial(w).closed_s == doctest::Approx(115.0f));
    CHECK(runway_dial(w).full_s == doctest::Approx(115.0f));
    w.base = BaseState{};
    w.base.shut_for_wave = true; // Once: full until the clear
    CHECK(runway_dial(w).closed_s == doctest::Approx(90.0f));
    CHECK(runway_dial(w).full_s == doctest::Approx(90.0f));
}

TEST_CASE("Wave Scaling scales the players' grown wave once, and the most in the air with it") {
    // Three players: each after the first adds half (mp.wave_per_player), so twice the wave; Half
    // makes it the wave again, rounded once.
    Rules r;
    World w = game(r, 3);
    w.match.rules.waves = WaveScaling::Half;
    w.waves = start_waves(r, Nation::Germany, 5);
    int brought = -1;
    for (int t = 0; t < 30 * kTicksPerSecond && brought < 0; ++t) {
        step(w, std::vector<InputCommand>(3), r);
        for (const Event& e : w.events) {
            brought = e.kind == EventKind::WaveArrived ? static_cast<int>(e.damage) : brought;
        }
    }
    const int n = wave_fighters(5, r.wave.raid_every);
    CHECK(brought == static_cast<int>(std::floor(static_cast<float>(n) * 2.0f * 0.5f + 0.5f)));

    // The most in the air at once is scaled too.
    for (const WaveScaling s : {WaveScaling::Standard, WaveScaling::Double}) {
        Rules few;
        few.wave.max_alive = 2;
        World v = alone(few);
        v.match.rules.waves = s;
        v.waves = start_waves(few, Nation::Germany, 9);
        REQUIRE(wave_fighters(9, few.wave.raid_every) > 4);
        for (int t = 0; t < 15 * kTicksPerSecond; ++t) {
            step(v, std::vector<InputCommand>(1), few);
        }
        CAPTURE(static_cast<int>(s));
        CHECK(static_cast<int>(v.pilots.size()) == (s == WaveScaling::Double ? 4 : 2));
    }
}

TEST_CASE("A flak gun pays by the Points rule") {
    for (const PointsRule rule : {PointsRule::Individual, PointsRule::Split}) {
        Rules r;
        World w = game(r, 2);
        w.match.rules.points = rule;
        w.events.clear();
        w.events.push_back(Event{EventKind::FlakDown, 0, 1, 0.0f, 0.0f, 0.0f, 1.0f}); // heavy
        seats_score(w, r);
        CAPTURE(static_cast<int>(rule));
        const int heavy = r.score.flak_heavy;
        if (rule == PointsRule::Individual) {
            CHECK(w.seats[0].score.points == 0);
            CHECK(w.seats[1].score.points == heavy);
        } else {
            const int half = static_cast<int>(std::floor(static_cast<float>(heavy) / 2.0f + 0.5f));
            CHECK(w.seats[0].score.points == half);
            CHECK(w.seats[1].score.points == half);
        }
    }
}

TEST_CASE("Multiplier Per Wave in a co-op game: a wave's clear ends everyone's chain") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.multiplier = MultiplierRule::PerWave;
    for (Seat& seat : w.seats) {
        seat.score.chain = 3;
    }
    w.events.clear();
    w.events.push_back(Event{EventKind::WaveCleared, 1, -1, 0.0f, 0.0f, 0.0f, 0.0f});
    seats_score(w, r);
    CHECK(w.seats[0].score.chain == 0);
    CHECK(w.seats[1].score.chain == 0);
    // Under Timed a clear leaves it.
    w.match.rules.multiplier = MultiplierRule::Timed;
    w.seats[0].score.chain = 3;
    w.seats[0].score.chain_s = 10.0f;
    seats_score(w, r);
    CHECK(w.seats[0].score.chain == 3);
}

TEST_CASE("Life Rule Wave Clear: shot down in the break, back at once") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.life = LifeRule::WaveClear;
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.current = 1;
    w.waves.cleared = true; // the break: no wave in the air
    w.waves.timer_s = 1000.0f;
    w.bodies[0].outcome = Outcome::Crashed;
    fly(w, r, kTickSeconds);
    REQUIRE(w.seats[0].deaths == 1);
    fly(w, r, kTickSeconds);
    CHECK(w.seats[0].state == SeatState::Flying);
}

TEST_CASE("SOS Once per Player under Democratic: the asker's is spent, not the confirmer's") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.sos = SosRule::OncePerPlayer;
    w.base.closed_s = 60.0f;
    press_sos(w, r, 0);
    REQUIRE(has_event(w, EventKind::SosAsked));
    press_sos(w, r, 1); // the other one confirms
    REQUIRE(w.base.sos_open);
    CHECK(w.seats[0].sos_used);
    CHECK_FALSE(w.seats[1].sos_used);
}

TEST_CASE("A window closes once its landers are off again and nobody flying is left to land") {
    Rules r;
    World w = game(r, 2);
    const float cooldown = static_cast<float>(w.match.rules.cooldown_s);
    land_seat(w, 0);
    land_seat(w, 1);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    REQUIRE(w.seats[1].state == SeatState::AtBase);
    request_take_off(w, 0);
    request_take_off(w, 1);
    fly(w, r, 3.0f * kTickSeconds);
    CHECK(w.base.window_s < 0.0f);            // closed: everyone has landed in it
    CHECK(w.base.closed_s > cooldown - 1.0f); // the cooldown from the last take-off
    CHECK(runway_shut(w.base));
}

TEST_CASE(
    "While someone flying can still land, the window runs to its end, the cooldown from there") {
    Rules r;
    World w = game(r, 2);
    const float cooldown = static_cast<float>(w.match.rules.cooldown_s);
    const float window = static_cast<float>(w.match.rules.return_window_s);
    land_seat(w, 0);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    request_take_off(w, 0);
    fly(w, r, 1.0f);
    REQUIRE(w.seats[0].state == SeatState::Flying);
    CHECK(w.base.window_s > 0.0f); // seat 1 hasn't landed: it runs on
    CHECK_FALSE(runway_shut(w.base));
    fly(w, r, window - 1.0f);
    CHECK(w.base.window_s < 0.0f);
    CHECK(w.base.closed_s > cooldown - 1.0f); // from the window's end
}

TEST_CASE(
    "If the last who could land is shot down, the window closes, its cooldown from the take-off") {
    Rules r;
    World w = game(r, 2);
    const float cooldown = static_cast<float>(w.match.rules.cooldown_s);
    land_seat(w, 0);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    request_take_off(w, 0);
    fly(w, r, 10.0f);
    REQUIRE(w.base.window_s > 0.0f);
    w.bodies[1].outcome = Outcome::Crashed; // seat 1, the only one who could still land
    fly(w, r, 2.0f * kTickSeconds);
    CHECK(w.base.window_s < 0.0f);
    CHECK(w.base.closed_s == doctest::Approx(cooldown - 10.0f).epsilon(0.02));
}

TEST_CASE("Runway Usage Once: a wave's clear while the window runs counts, and leaves it open") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.runway = RunwayUsage::Once;
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.current = 1;
    w.waves.timer_s = 1000.0f;
    const int e = far_enemy(w, r);
    land_seat(w, 0);
    fly(w, r, 5.0f);
    REQUIRE(w.base.window_s > 0.0f);
    w.bodies[static_cast<std::size_t>(e)].outcome = Outcome::ShotDown; // cleared in the window
    fly(w, r, 0.1f);
    REQUIRE(w.waves.cleared);
    REQUIRE(w.base.window_s > 0.0f);
    fly(w, r, static_cast<float>(w.match.rules.return_window_s));
    CHECK(w.base.window_s < 0.0f);
    CHECK_FALSE(w.base.shut_for_wave); // the break can be used to land
    CHECK_FALSE(runway_shut(w.base));
}
