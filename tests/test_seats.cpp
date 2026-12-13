#include "core/seats.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/radar.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's seats (design/multiplayer.md, Co-op Escalation; #338).

namespace {

// A game of `n` seats (the occupied ones flying), each in its own plane: P-12Es unless `types`
// says otherwise.
World game(Rules& r, int n, std::uint32_t occupied = 0xffu, std::vector<PlaneId> types = {}) {
    r.fits.clear();
    r.fitted.clear();
    for (int s = 0; s < n; ++s) {
        const auto i = static_cast<std::size_t>(s);
        r.add_fit(Fit{i < types.size() ? types[i] : PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, n, occupied);
    return w;
}

// Steps the world, each seat holding its command in `cmds` (none: no input).
void fly(World& w, const Rules& r, float seconds, std::vector<InputCommand> cmds = {}) {
    cmds.resize(w.seats.size());
    for (int t = 0; t < static_cast<int>(seconds * kTicksPerSecond); ++t) {
        step(w, cmds, r);
    }
}

// One tick, with seat `s` pressing SOS.
void press_sos(World& w, const Rules& r, int s) {
    std::vector<InputCommand> cmds(w.seats.size());
    cmds[static_cast<std::size_t>(s)].sos = true;
    step(w, cmds, r);
}

[[nodiscard]] bool has_event(const World& w, EventKind kind) {
    return std::any_of(w.events.begin(), w.events.end(),
                       [kind](const Event& e) { return e.kind == kind; });
}

// An enemy fighter near seat 0. Returns its body.
int enemy(World& w, const Rules& r, float dx = 400.0f) {
    const int body = static_cast<int>(w.bodies.size());
    const Body& me = w.bodies.front();
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, me.x + dx, me.y + 400.0f, me.z,
                  180.0f);
    return body;
}

// Seat s's plane flying off the south edge: it lands.
void land_seat(World& w, int s) {
    Body& b = w.bodies[static_cast<std::size_t>(s)];
    b.y = 1.0f;
    b.heading_deg = 180.0f;
}

} // namespace

TEST_CASE("Singleplayer has no seats, and its waves aren't grown") {
    const World w;
    CHECK_FALSE(seated(w));
    CHECK(players_in_game(w) == 0);
    CHECK(seat_of(w, 0) == -1);
    CHECK(scaled_for_players(6, 0, 0.5f) == 6);
    CHECK(scaled_for_players(6, 1, 0.5f) == 6);
}

TEST_CASE("A game starts with every player in formation, each in their own seat's plane") {
    Rules r;
    const World w = game(r, 4, 0b0111u, {PlaneId::P12E, PlaneId::Fury1, PlaneId::He51B});
    REQUIRE(seated(w));
    CHECK(players_in_game(w) == 3);
    CHECK(w.seats[3].state == SeatState::Empty);
    CHECK(w.bodies[3].outcome != Outcome::Flying); // parked
    for (int s = 0; s < 3; ++s) {
        const Body& b = w.bodies[static_cast<std::size_t>(s)];
        CHECK(w.seats[static_cast<std::size_t>(s)].state == SeatState::Flying);
        CHECK(b.outcome == Outcome::Flying);
        CHECK(b.fit == s);
        CHECK(b.heading_deg == doctest::Approx(0.0f));
        const auto [x, y] = formation_spot(r, s);
        CHECK(b.x == doctest::Approx(x));
        CHECK(b.y == doctest::Approx(y));
    }
    CHECK(w.bodies[1].type == static_cast<std::uint8_t>(PlaneId::Fury1));
    // The leader in the middle, then right and left a rank back each: nobody on top of anybody.
    CHECK(w.bodies[1].x > w.bodies[0].x);
    CHECK(w.bodies[2].x < w.bodies[0].x);
    CHECK(w.bodies[1].y < w.bodies[0].y);
}

TEST_CASE("Waves grow by half for each player after the first, rounded half up") {
    CHECK(scaled_for_players(1, 2, 0.5f) == 2); // wave 1: 1.5 -> 2
    CHECK(scaled_for_players(2, 2, 0.5f) == 3);
    CHECK(scaled_for_players(3, 4, 0.5f) == 8); // 7.5 -> 8
    CHECK(scaled_for_players(6, 3, 0.5f) == 12);
    CHECK(scaled_for_players(6, 8, 0.5f) == 27);
}

TEST_CASE("A wave brings more fighters for the players in the game, from their middle") {
    Rules r;
    World w = game(r, 2);
    w.waves = start_waves(r, Nation::Germany, 1);
    w.bodies[0].unhurt = true;
    w.bodies[1].unhurt = true;
    bool arrived = false;
    for (int t = 0; t < 20 * kTicksPerSecond && !arrived; ++t) {
        fly(w, r, kTickSeconds);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::WaveArrived) {
                arrived = true;
                CHECK(e.damage == doctest::Approx(2.0f)); // wave 1's one fighter, for two
            }
        }
    }
    REQUIRE(arrived);
    CHECK(enemies_alive(w) + w.waves.waiting == 2);
    // Aimed from the players' middle, out_u away (or clamped inside the map).
    const float mx = (w.bodies[0].x + w.bodies[1].x) * 0.5f;
    CHECK(w.match.mid_x == doctest::Approx(mx).epsilon(0.01));
}

TEST_CASE("Multiplayer never calls a wave early") {
    Rules r;
    World w = game(r, 2);
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.current = 1;
    w.waves.waiting = 1; // still up
    w.waves.since_s = r.wave.call_after_s + 1.0f;
    CHECK_FALSE(can_call_wave(w, r));
}

TEST_CASE("Landing gives you the base's time while the battle goes on, then you're back up") {
    Rules r;
    World w = game(r, 2);
    land_seat(w, 0);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    CHECK(w.seats[1].state == SeatState::Flying); // the battle goes on
    fly(w, r, r.mp.base_s - 1.0f);
    CHECK(w.seats[0].state == SeatState::AtBase);
    fly(w, r, 1.5f);
    CHECK(w.seats[0].state == SeatState::Flying);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    // A take-off from a landing closes the runway behind it.
    CHECK(w.base.closed_s > r.base.closed_s - 2.0f);
}

TEST_CASE("Take off leaves the base before the time is up") {
    Rules r;
    World w = game(r, 2);
    land_seat(w, 1);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[1].state == SeatState::AtBase);
    request_take_off(w, 1);
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].state == SeatState::Flying);
}

TEST_CASE("You respawn the respawn time after your crash, and it doesn't close the runway") {
    Rules r;
    World w = game(r, 2);
    w.bodies[0].damage.going_down = true; // falling: still in the air, not down yet
    fly(w, r, kTickSeconds);
    CHECK(w.seats[0].state == SeatState::Flying);
    w.bodies[0].outcome = Outcome::Crashed;
    fly(w, r, kTickSeconds);
    REQUIRE(w.seats[0].state == SeatState::Down);
    CHECK(w.seats[0].deaths == 1);
    CHECK(has_event(w, EventKind::PlayerDown));
    fly(w, r, r.mp.respawn_s - 0.5f);
    CHECK(w.seats[0].state == SeatState::Down);
    fly(w, r, 1.0f);
    CHECK(w.seats[0].state == SeatState::Flying);
    CHECK(w.base.closed_s == 0.0f);
}

TEST_CASE("The game ends when every player is down at once") {
    Rules r;
    World w = game(r, 2);
    w.bodies[0].outcome = Outcome::Crashed;
    fly(w, r, kTickSeconds);
    CHECK_FALSE(w.match.over);
    w.bodies[1].outcome = Outcome::ShotDown;
    fly(w, r, kTickSeconds);
    CHECK(w.match.over);
    CHECK(has_event(w, EventKind::GameOver));
    fly(w, r, r.mp.respawn_s + 1.0f);
    CHECK(w.seats[0].state == SeatState::Down); // no respawns after the end
}

TEST_CASE("An SOS asked for needs every other player flying to confirm it") {
    Rules r;
    World w = game(r, 3);
    w.base.closed_s = 60.0f;
    press_sos(w, r, 0);
    CHECK(has_event(w, EventKind::SosAsked));
    CHECK(w.match.sos.caller == 0);
    CHECK_FALSE(w.base.sos_used);
    press_sos(w, r, 1);
    CHECK(has_event(w, EventKind::SosConfirmed));
    CHECK_FALSE(w.base.sos_used);
    press_sos(w, r, 2);
    CHECK(w.base.sos_used);
    CHECK(w.base.sos_open);
    CHECK(w.base.closed_s == 0.0f);
    CHECK(has_event(w, EventKind::SosCalled));
    CHECK(w.match.sos.caller == -1);
}

TEST_CASE("An SOS not confirmed in time lapses, and the team's SOS is still unused") {
    Rules r;
    World w = game(r, 2);
    w.base.closed_s = 600.0f;
    press_sos(w, r, 1);
    REQUIRE(w.match.sos.caller == 1);
    bool lapsed = false;
    for (int t = 0; t < static_cast<int>((r.mp.sos_confirm_s + 1.0f) * kTicksPerSecond); ++t) {
        fly(w, r, kTickSeconds);
        lapsed = lapsed || has_event(w, EventKind::SosLapsed);
    }
    CHECK(lapsed);
    CHECK(w.match.sos.caller == -1);
    CHECK_FALSE(w.base.sos_used);
}

TEST_CASE("With nobody else flying, the SOS is called at once") {
    Rules r;
    World w = game(r, 2);
    land_seat(w, 1);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[1].state == SeatState::AtBase);
    w.base.closed_s = 60.0f;
    press_sos(w, r, 0);
    CHECK(w.base.sos_used);
    CHECK_FALSE(has_event(w, EventKind::SosAsked));
}

TEST_CASE("Everyone landing under the SOS gets an SOS landing, until a take-off ends it") {
    Rules r;
    World w = game(r, 3);
    w.base.sos_open = true;
    w.base.sos_used = true;
    land_seat(w, 0);
    land_seat(w, 1);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    REQUIRE(w.seats[1].state == SeatState::AtBase);
    CHECK(w.seats[0].sos_landing);
    CHECK(w.seats[1].sos_landing);
    CHECK(w.base.sos_open);
    request_take_off(w, 0);
    fly(w, r, kTickSeconds);
    CHECK_FALSE(w.base.sos_open);
    CHECK(w.base.escort_leave_s > 0.0f);
    CHECK(w.base.closed_s > 0.0f); // and it closed the runway
    w.base.closed_s = 0.0f;        // open again, for the next landing
    land_seat(w, 2);
    fly(w, r, 0.2f);
    REQUIRE(w.seats[2].state == SeatState::AtBase);
    CHECK_FALSE(w.seats[2].sos_landing);
}

TEST_CASE("The escort is shared out over the players and their nations, the caller's first") {
    Rules r;
    World w = game(r, 2, 0xffu, {PlaneId::P12E, PlaneId::Fury1});
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r, 1));
    fly(w, r, r.base.sos_escort_s + 0.5f);
    std::vector<const Pilot*> escort;
    for (const Pilot& p : w.pilots) {
        if (p.friendly) {
            escort.push_back(&p);
        }
    }
    REQUIRE(escort.size() == 4);
    CHECK(escort[0]->ward == 1); // the caller's first
    CHECK(escort[1]->ward == 0);
    CHECK(escort[2]->ward == 1);
    CHECK(escort[3]->ward == 0);
    const auto nation = [&](const Pilot* p) {
        return plane_type(w.bodies[static_cast<std::size_t>(p->body)].type).nation;
    };
    CHECK(nation(escort[0]) == Nation::UK);
    CHECK(nation(escort[1]) == Nation::US);
}

TEST_CASE("Enemy fighters go for the escort first, then the player with the most kills") {
    Rules r;
    World w = game(r, 3);
    const int e = enemy(w, r);
    Pilot& p = w.pilots.back();
    w.seats[2].score.fighters = 2; // the biggest threat
    p.look_s = 0.0f;
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.target == 2);
    w.seats[1].score.fighters = 2; // tied: it keeps its pick
    p.look_s = 0.0f;
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.target == 2);
    // An escort fighter flying: it goes first.
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r, 0));
    fly(w, r, r.base.sos_escort_s + 0.5f);
    Pilot& again = w.pilots[static_cast<std::size_t>(
        std::find_if(w.pilots.begin(), w.pilots.end(),
                     [e](const Pilot& q) { return q.body == e; }) -
        w.pilots.begin())];
    again.look_s = 0.0f;
    (void)ai_command(again, w, r, w.rng);
    CHECK(team_of(w, again.target) == Team::Escort);
}

TEST_CASE("A kill counts for the player who did it the most damage, and pays every player") {
    Rules r;
    World w = game(r, 2);
    for (Body& b : w.bodies) {
        b.unhurt = true;
    }
    const int e = enemy(w, r, 3000.0f);
    Pilot& p = w.pilots.back();
    p.hurt = true;
    p.damage_by[0] = 10.0f;
    p.damage_by[1] = 50.0f;
    w.bodies[static_cast<std::size_t>(e)].damage.going_down = true;
    fly(w, r, kTickSeconds);
    bool counted = false;
    for (const Event& ev : w.events) {
        if (ev.kind == EventKind::EnemyDown) {
            counted = true;
            CHECK(ev.by == 1);
        }
    }
    REQUIRE(counted);
    CHECK(w.seats[1].score.fighters == 1);
    CHECK(w.seats[0].score.fighters == 0);
    CHECK(w.seats[0].score.points == r.score.fighter_points);
    CHECK(w.seats[1].score.points == r.score.fighter_points);
    CHECK(w.waves.kills == 1);
}

TEST_CASE("Friendly fire off: players' fire passes through each other, and they don't collide") {
    Rules r;
    World w = game(r, 2);
    CHECK_FALSE(spared(w, 0, 1));
    CHECK(can_collide(w, r, 0, 1));
    w.match.friendly_fire = false;
    CHECK(spared(w, 0, 1));
    CHECK_FALSE(spared(w, 0, 0)); // your own bombs still reach you
    CHECK_FALSE(can_collide(w, r, 0, 1));
    const int e = enemy(w, r);
    CHECK(can_collide(w, r, 0, e));
    w.match.enemy_collisions = false; // the lobby's Mid-air collisions
    CHECK_FALSE(can_collide(w, r, 0, e));
}

TEST_CASE("A teamkill counts against the teammate, and with the penalty on it costs them") {
    Rules r;
    World w = game(r, 2);
    w.match.teamkill_penalty = true;
    w.seats[1].score.points = 150;
    w.seats[0].hurt_by = {{-2, 10.0f}, {1, 40.0f}};
    w.bodies[0].outcome = Outcome::ShotDown;
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].teamkills == 1);
    CHECK(w.seats[1].score.points == 50); // a fighter's 100 off
    bool teamkill = false;
    for (const Event& e : w.events) {
        teamkill = teamkill || (e.kind == EventKind::PlayerDown && e.by == 1 && e.damage > 0.5f);
    }
    CHECK(teamkill);
}

TEST_CASE("Teammates show on the radar") {
    Rules r;
    World w = game(r, 2);
    w.bodies[1].x = w.bodies[0].x + 200.0f;
    const RadarPicture pic = radar_picture(w, 0, -1, kRadarMiles[kRadarStart], r.scale);
    REQUIRE(pic.blips.size() == 1);
    CHECK(pic.blips[0].kind == BlipKind::Teammate);
}

TEST_CASE("A late joiner takes off once the wave is cleared") {
    Rules r;
    World w = game(r, 2, 0b01u);
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.current = 1;
    w.waves.cleared = false;
    join_seat(w, 1);
    REQUIRE(w.seats[1].state == SeatState::Joining);
    w.waves.waiting = 3; // the wave is still up
    std::vector<InputCommand> none(2);
    step(w, none, r);
    CHECK(w.seats[1].state == SeatState::Joining);
    w.waves.waiting = 0;
    w.waves.cleared = true;
    w.waves.timer_s = 100.0f;
    step(w, none, r);
    CHECK(w.seats[1].state == SeatState::Flying);
    CHECK(w.bodies[1].outcome == Outcome::Flying);
}

TEST_CASE("A player leaving in the air goes down, and the seat empties once crashed") {
    Rules r;
    World w = game(r, 2);
    leave_seat(w, r, 1);
    CHECK(w.bodies[1].damage.going_down);
    for (int t = 0; t < 120 * kTicksPerSecond && w.seats[1].state != SeatState::Empty; ++t) {
        fly(w, r, kTickSeconds);
    }
    CHECK(w.seats[1].state == SeatState::Empty);
    CHECK(players_in_game(w) == 1);
}
