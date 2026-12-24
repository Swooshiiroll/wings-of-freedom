#include "core/seats.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "core/damage.hpp"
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
    const float mx = (w.bodies[0].x + w.bodies[1].x) * 0.5f;
    CHECK(w.match.mid_x == doctest::Approx(mx).epsilon(0.01));
    // The first of them came in out_u from the players' middle (a tick's flying out).
    const Body& first = w.bodies[2];
    const float from_middle = std::hypot(first.x - w.match.mid_x, first.y - w.match.mid_y);
    CHECK(from_middle == doctest::Approx(r.wave.out_u).epsilon(0.01));
}

TEST_CASE("With nobody flying, the waves keep the players' last middle") {
    Rules r;
    World w = game(r, 2);
    fly(w, r, 1.0f);
    const float x = w.match.mid_x;
    const float y = w.match.mid_y;
    land_seat(w, 0);
    land_seat(w, 1);
    fly(w, r, 0.5f);
    REQUIRE(players_flying(w) == 0);
    fly(w, r, 1.0f);
    CHECK(w.match.mid_x == doctest::Approx(x).epsilon(0.05));
    CHECK(w.match.mid_y == doctest::Approx(y).epsilon(0.05));
}

TEST_CASE("The most enemies in the air grows with the players too") {
    Rules r;
    World w = game(r, 3);
    for (Body& b : w.bodies) {
        b.unhurt = true;
    }
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.current = 1;
    w.waves.timer_s = 1000.0f;
    w.waves.waiting = 40;
    fly(w, r, kTickSeconds);
    CHECK(enemies_alive(w) == scaled_for_players(r.wave.max_alive, 3, r.mp.wave_per_player));
    CHECK(enemies_alive(w) == 12);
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
    CHECK(w.seats[1].state == SeatState::Flying);                      // the battle goes on
    fly(w, r, static_cast<float>(w.match.rules.runway_time_s) - 1.0f); // Runway Time (#361)
    CHECK(w.seats[0].state == SeatState::AtBase);
    fly(w, r, 1.5f);
    CHECK(w.seats[0].state == SeatState::Flying);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    // Its landing started the Return Window, which ran its full time: the runway is shut.
    fly(w, r, 1.0f);
    CHECK(runway_shut(w.base));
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
    fly(w, r, static_cast<float>(w.match.rules.delay_s) - 0.5f); // Delay (#361)
    CHECK(w.seats[0].state == SeatState::Down);
    fly(w, r, 1.0f);
    CHECK(w.seats[0].state == SeatState::Flying);
    CHECK(w.base.closed_s == 0.0f);
    // From its own formation spot, heading north.
    CHECK(w.bodies[0].x == doctest::Approx(formation_spot(r, 0).first).epsilon(0.001));
    CHECK(w.bodies[0].y > formation_spot(r, 0).second);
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
    fly(w, r, static_cast<float>(w.match.rules.delay_s) + 1.0f);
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
    const float vote = static_cast<float>(w.match.rules.vote_s); // Vote Timer (#361)
    for (int t = 0; t < static_cast<int>((vote + 1.0f) * kTicksPerSecond); ++t) {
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

TEST_CASE("Everyone landing under the SOS gets an SOS landing, until its window ends") {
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
    CHECK(w.base.window_sos); // the first SOS landing started the SOS Window
    request_take_off(w, 0);
    fly(w, r, kTickSeconds);
    CHECK(w.base.sos_open); // a take-off doesn't end it: the window runs its full time (owner)
    CHECK(w.base.escort_leave_s > 0.0f);
    fly(w, r, static_cast<float>(w.match.rules.sos_window_s));
    CHECK_FALSE(w.base.sos_open);
    CHECK(runway_shut(w.base)); // and the runway shut again
    w.base = BaseState{};       // open again, for the next landing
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
    // The machine guns at their damage before #429: at 3.5 and 6 the lone enemy shoots down all
    // three hands-off players before the SOS escort comes, and this is about whom it picks.
    r.weapon.calibres[static_cast<std::size_t>(Calibre::Rifle)].damage = 1.0f;
    r.weapon.calibres[static_cast<std::size_t>(Calibre::Heavy)].damage = 2.5f;
    World w = game(r, 3);
    const int e = enemy(w, r);
    Pilot& p = w.pilots.back();
    w.seats[2].score.fighters = 2; // the biggest threat
    p.look_s = 0.0f;
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.target == 2);
    w.seats[1].score.fighters = 2; // tied: it keeps its pick, look after look
    for (int look = 0; look < 20; ++look) {
        p.look_s = 0.0f;
        (void)ai_command(p, w, r, w.rng);
        CHECK(p.target == 2);
    }
    // A pick that's no longer among the most is dropped for one that is.
    w.seats[0].score.fighters = 3;
    p.look_s = 0.0f;
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.target == 0);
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

TEST_CASE("A joiner not yet off the ground earns nothing: they earn from their take-off") {
    Rules r;
    World w = game(r, 3, 0b011u);
    join_seat(w, 2, true); // a late joiner, in the Hangar (owner, 2026-12-13)
    for (Body& b : w.bodies) {
        b.unhurt = true;
    }
    const int e = enemy(w, r, 3000.0f);
    Pilot& p = w.pilots.back();
    p.hurt = true;
    p.damage_by[0] = 10.0f;
    w.bodies[static_cast<std::size_t>(e)].damage.going_down = true;
    fly(w, r, kTickSeconds);
    CHECK(w.seats[0].score.points == r.score.fighter_points);
    CHECK(w.seats[1].score.points == r.score.fighter_points);
    CHECK(w.seats[2].state == SeatState::Joining);
    CHECK(w.seats[2].score.points == 0);
}

TEST_CASE("Friendly fire off: players' fire passes through each other, and they don't collide") {
    Rules r;
    World w = game(r, 2);
    CHECK_FALSE(spared(w, 0, 1));
    CHECK(can_collide(w, r, 0, 1));
    w.match.rules.friendly_fire = FriendlyFire::None;
    CHECK(spared(w, 0, 1));
    CHECK_FALSE(spared(w, 0, 0)); // your own bombs still reach you
    CHECK_FALSE(can_collide(w, r, 0, 1));
    const int e = enemy(w, r);
    CHECK(can_collide(w, r, 0, e));
    w.match.rules.collisions = Collisions::EnemiesOnly; // the lobby's Mid-air collisions off
    CHECK_FALSE(can_collide(w, r, 0, e));
}

TEST_CASE(
    "A teamkill counts against the teammate, and the 1:1 Penalty docks what the victim lost") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.penalty = Penalty::OneOne;
    w.seats[0].score.points = 100; // the victim's unbanked points, lost
    w.seats[1].score.points = 150;
    w.seats[0].last_hit = 1; // the teammate's hit sent it down
    w.bodies[0].damage.going_down = true;
    w.bodies[0].outcome = Outcome::ShotDown;
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].teamkills == 1);
    CHECK(w.seats[0].deaths == 1);
    CHECK(w.seats[0].teamkills == 0);
    CHECK(w.seats[1].score.points == 50); // the 100 the victim lost
    CHECK(w.seats[0].score.points == 0);
    bool teamkill = false;
    for (const Event& e : w.events) {
        teamkill = teamkill || (e.kind == EventKind::PlayerDown && e.by == 1 && e.damage > 0.5f);
    }
    CHECK(teamkill);
}

namespace {

// A round from body `by` hitting seat `s`'s plane.
[[nodiscard]] Event round_hit(int s, int by, float damage) {
    return Event{EventKind::RoundHitPlane, s, by, 0.0f, 0.0f, 0.0f, damage};
}

// One tick's seats as step() runs them: the rounds' and blasts' hits, then the rest.
void hits(World& w, const Rules& r, std::vector<Event> events) {
    w.events = std::move(events);
    seats_hits(w, r);
    seats_tick(w, r);
}

} // namespace

TEST_CASE("A teamkill goes by the hit that sent the plane down, not the most damage (#423)") {
    // The teammate's round sends it down after an enemy did more; the enemy then shoots the
    // falling plane: the teammate's teamkill.
    {
        Rules r;
        World w = game(r, 2);
        const int e = enemy(w, r, 3000.0f);
        hits(w, r, {round_hit(0, e, 60.0f)});
        CHECK(w.seats[0].last_hit == e);
        CHECK(w.seats[0].sent_down_by == kNotDown);
        w.bodies[0].damage.going_down = true;
        hits(w, r, {round_hit(0, 1, 5.0f)});
        CHECK(w.seats[0].sent_down_by == 1);
        hits(w, r, {round_hit(0, e, 60.0f)});
        CHECK(w.seats[0].last_hit == e);
        CHECK(w.seats[0].sent_down_by == 1); // hits on a falling plane don't count
        w.bodies[0].outcome = Outcome::ShotDown;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == 1);
        CHECK(w.seats[0].last_hit == -1); // a new life's hits
        CHECK(w.seats[0].sent_down_by == kNotDown);
    }
    // The other way round: the teammate did the most damage, but flak sent it down: nobody's.
    {
        Rules r;
        World w = game(r, 2);
        hits(w, r, {round_hit(0, 1, 60.0f)});
        w.bodies[0].damage.going_down = true;
        hits(w, r, {Event{EventKind::BlastHitPlane, 0, -5, 0.0f, 0.0f, 0.0f, 5.0f}}); // gun 3
        CHECK(w.seats[0].sent_down_by == -2);
        hits(w, r, {round_hit(0, 1, 60.0f)}); // the teammate shoots the falling plane
        w.bodies[0].outcome = Outcome::ShotDown;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == 0);
        CHECK(w.seats[0].deaths == 1);
    }
    // A teammate's bomb blast that sends it down: theirs.
    {
        Rules r;
        World w = game(r, 2);
        w.bodies[0].damage.going_down = true;
        hits(w, r, {Event{EventKind::BlastHitPlane, 0, 1, 0.0f, 0.0f, 0.0f, 30.0f}});
        CHECK(w.seats[0].sent_down_by == 1);
        w.bodies[0].outcome = Outcome::ShotDown;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == 1);
    }
    // Hit by a teammate but still flyable, then into the ground: a plain crash, nobody's.
    {
        Rules r;
        World w = game(r, 2);
        hits(w, r, {round_hit(0, 1, 60.0f)});
        w.bodies[0].outcome = Outcome::Crashed;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == 0);
        CHECK(w.seats[0].deaths == 1);
    }
    // A hit that does no damage takes no blame (owner).
    {
        Rules r;
        World w = game(r, 2);
        hits(w, r, {round_hit(0, 1, 0.0f)});
        CHECK(w.seats[0].last_hit == -1);
    }
}

TEST_CASE("A dead engine sends a plane down as it dies, though it glides and may land (#423)") {
    // The teammate's round kills the engine; the plane glides (it isn't falling), an enemy hits it,
    // and it glides into the ground: the teammate's teamkill.
    {
        Rules r;
        World w = game(r, 2);
        const int e = enemy(w, r, 3000.0f);
        w.bodies[0].damage.engine = 0.0f;
        hits(w, r, {round_hit(0, 1, 10.0f)});
        CHECK_FALSE(w.bodies[0].damage.going_down);
        CHECK(w.seats[0].sent_down_by == 1);
        hits(w, r, {round_hit(0, e, 10.0f)});
        CHECK(w.seats[0].sent_down_by == 1);
        w.bodies[0].outcome = Outcome::Crashed;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == 1);
    }
    // Glided home and landed: nothing happens, and the next life starts clean.
    {
        Rules r;
        World w = game(r, 2);
        w.bodies[0].damage.engine = 0.0f;
        hits(w, r, {round_hit(0, 1, 10.0f)});
        REQUIRE(w.seats[0].sent_down_by == 1);
        w.bodies[0].outcome = Outcome::ReturnedHome;
        hits(w, r, {});
        CHECK(w.seats[0].state == SeatState::AtBase);
        CHECK(w.seats[0].sent_down_by == kNotDown);
        CHECK(w.seats[0].last_hit == -1);
        CHECK(w.seats[0].deaths == 0);
        CHECK(w.seats[1].teamkills == 0);
    }
}

TEST_CASE("A tank run dry while leaking sends the plane down; dry without a leak doesn't (#423)") {
    for (const bool leaking : {true, false}) {
        CAPTURE(leaking);
        Rules r;
        World w = game(r, 2);
        hits(w, r, {round_hit(0, 1, 10.0f)});
        if (leaking) {
            w.bodies[0].damage.fuselage *= 0.5f; // holed: it leaks
        }
        w.bodies[0].fuel = 0.0f;
        hits(w, r, {});
        CHECK(w.seats[0].sent_down_by == (leaking ? 1 : kNotDown));
        w.bodies[0].outcome = Outcome::Crashed;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == (leaking ? 1 : 0));
    }
}

TEST_CASE(
    "Gliding dry with no leak, only a fall sends the plane down, not a hole or engine (#423)") {
    // Dry with no leak, then a teammate holes its tank, or destroys its stopped engine: still a
    // plain crash (owner). Or takes a wing: that sends it down, and it's theirs.
    for (int how = 0; how < 3; ++how) {
        CAPTURE(how);
        Rules r;
        World w = game(r, 2);
        w.bodies[0].fuel = 0.0f;
        hits(w, r, {});
        CHECK(w.seats[0].ran_dry);
        CHECK(w.seats[0].sent_down_by == kNotDown);
        if (how == 0) {
            w.bodies[0].damage.fuselage *= 0.5f;
        } else if (how == 1) {
            w.bodies[0].damage.engine = 0.0f;
        } else {
            w.bodies[0].damage.going_down = true;
        }
        hits(w, r, {round_hit(0, 1, 10.0f)});
        CHECK(w.seats[0].sent_down_by == (how == 2 ? 1 : kNotDown));
        w.bodies[0].outcome = Outcome::Crashed;
        hits(w, r, {});
        CHECK(w.seats[1].teamkills == (how == 2 ? 1 : 0));
        CHECK_FALSE(w.seats[0].ran_dry); // a new life's tank
    }
}

TEST_CASE("A collision counts after the tick's rounds; a second blow changes nothing (#423)") {
    Rules r;
    World w = game(r, 2);
    const int e = enemy(w, r, 3000.0f);
    w.events = {round_hit(0, e, 5.0f)}; // an enemy nicks it, earlier in the tick
    seats_hits(w, r);
    CHECK(w.seats[0].sent_down_by == kNotDown);
    w.bodies[0].damage.going_down = true; // then the teammate's ram breaks its tail
    note_hurt(w, r, 0, 1, 40.0f);
    CHECK(w.seats[0].sent_down_by == 1);
    note_hurt(w, r, 0, e, 40.0f); // a second blow on the falling plane
    CHECK(w.seats[0].sent_down_by == 1);
    w.events.clear();
    seats_tick(w, r);
    CHECK(w.seats[0].sent_down_by == 1);
}

TEST_CASE("A teammate's ram that sends a plane down is their teamkill, through step() (#423)") {
    Rules r;
    World w = game(r, 2);
    w.bodies[1].x = w.bodies[0].x;
    w.bodies[1].y = w.bodies[0].y + 2.0f;
    w.bodies[1].z = w.bodies[0].z;
    fly(w, r, kTickSeconds);
    REQUIRE(has_event(w, EventKind::Collision));
    const auto down = [&](int s) {
        const Damage& m = w.bodies[static_cast<std::size_t>(s)].damage;
        return m.going_down || engines_lost(m);
    };
    // Nose into tail with equal totals: both planes break, and each is sent down by the other.
    REQUIRE(down(0));
    REQUIRE(down(1));
    CHECK(w.seats[0].sent_down_by == 1);
    CHECK(w.seats[1].sent_down_by == 0);
    // Both hit the ground (the one with a dead engine glides for minutes).
    for (Body& b : std::span(w.bodies).first(2)) {
        b.outcome = Outcome::Crashed;
    }
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].teamkills == 1);
    CHECK(w.seats[0].teamkills == 1);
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
    CHECK(w.base.closed_s == 0.0f); // a joiner's take-off leaves the runway open
}

TEST_CASE("A player leaving in the air goes down, and the seat empties once crashed") {
    Rules r;
    World w = game(r, 2);
    w.seats[1].last_hit = 0; // a teammate hit it earlier
    leave_seat(w, r, 1);
    CHECK(w.bodies[1].damage.going_down);
    for (int t = 0; t < 120 * kTicksPerSecond && w.seats[1].state != SeatState::Empty; ++t) {
        fly(w, r, kTickSeconds);
    }
    CHECK(w.seats[1].state == SeatState::Empty);
    CHECK(players_in_game(w) == 1);
    CHECK(w.seats[0].teamkills == 0); // leaving is nobody's teamkill
}

TEST_CASE("A teamkill's penalty takes no one below nothing") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.penalty = Penalty::OneOne;
    w.seats[0].score.points = 100;
    w.seats[1].score.points = 30;
    w.seats[0].last_hit = 1;
    w.bodies[0].damage.going_down = true;
    w.bodies[0].outcome = Outcome::ShotDown;
    fly(w, r, kTickSeconds);
    CHECK(w.seats[1].teamkills == 1);
    CHECK(w.seats[1].score.points == 0);
}

TEST_CASE("A flak gun pays every player, and counts for the one who shot it") {
    Rules r;
    World w = game(r, 2);
    w.events.clear();
    w.events.push_back(Event{EventKind::FlakDown, 0, 1, 0.0f, 0.0f, 0.0f, 1.0f}); // a heavy gun
    seats_score(w, r);
    CHECK(w.seats[0].score.points == r.score.flak_heavy);
    CHECK(w.seats[1].score.points == r.score.flak_heavy);
    CHECK(w.seats[1].score.guns == 1);
    CHECK(w.seats[0].score.guns == 0);
}

TEST_CASE("Enemies colliding with each other: every player is paid, but it's nobody's kill") {
    Rules r;
    World w = game(r, 2);
    const int e = enemy(w, r);
    w.events.clear();
    w.events.push_back(Event{EventKind::EnemyDown, e, -1, 0.0f, 0.0f, 0.0f, 0.0f});
    seats_score(w, r);
    CHECK(w.seats[0].score.points == r.score.fighter_points);
    CHECK(w.seats[1].score.points == r.score.fighter_points);
    CHECK(w.seats[0].score.fighters == 0);
    CHECK(w.seats[1].score.fighters == 0);
}

TEST_CASE("The escort's kills pay whoever lands under its SOS, and nobody else") {
    Rules r;
    World w = game(r, 2);
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r, 0));
    fly(w, r, r.base.sos_escort_s + 0.5f);
    int escort = -1;
    for (const Pilot& p : w.pilots) {
        escort = escort < 0 && p.friendly ? p.body : escort;
    }
    REQUIRE(escort >= 0);
    const int e = enemy(w, r, 3000.0f);
    w.events.clear();
    w.events.push_back(Event{EventKind::EnemyDown, e, escort, 0.0f, 0.0f, 0.0f, 0.0f});
    seats_score(w, r);
    CHECK(w.seats[0].score.points == 0);
    CHECK(w.seats[1].score.points == 0);
    CHECK(w.match.escort_pot == r.score.fighter_points / 2);
    land_seat(w, 0);
    fly(w, r, 0.3f);
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    CHECK(w.seats[0].last.sos);
    CHECK(w.seats[0].last.points == r.score.fighter_points / 2); // before the SOS's half
}

TEST_CASE(
    "An escort not here yet meets the first take-off from an SOS landing, and leaves on time") {
    Rules r;
    World w = game(r, 2);
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r, 0));
    land_seat(w, 0);
    land_seat(w, 1);
    fly(w, r, 0.3f); // both down at base before it arrives
    REQUIRE(w.seats[0].state == SeatState::AtBase);
    REQUIRE(w.seats[1].state == SeatState::AtBase);
    REQUIRE(w.base.escort_in_s >= 0.0f);
    request_take_off(w, 0);
    fly(w, r, kTickSeconds);
    CHECK(escorts_flying(w) == r.base.escorts);
    CHECK(w.base.escort_in_s < 0.0f);
    CHECK(w.base.sos_open); // the SOS Window still runs: the escort's leaving goes by the take-off
    fly(w, r, r.base.escort_after_s + 1.0f);
    CHECK(escorts_flying(w) == 0); // all heading home
}

TEST_CASE("An escort fighter whose player isn't flying covers the nearest one who is") {
    Rules r;
    World w = game(r, 2);
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r, 1));
    fly(w, r, r.base.sos_escort_s + 0.5f);
    land_seat(w, 1);
    fly(w, r, 0.3f);
    REQUIRE(w.seats[1].state == SeatState::AtBase);
    Pilot* p = nullptr;
    for (Pilot& q : w.pilots) {
        p = p == nullptr && q.friendly && q.ward == 1 ? &q : p;
    }
    REQUIRE(p != nullptr);
    (void)ai_command(*p, w, r, w.rng);
    CHECK(p->target == 0);
}

TEST_CASE("A ram counts as damage: the rammer gets the enemy, and the enemy is on your list") {
    Rules r;
    World w = game(r, 2);
    const int e = enemy(w, r, 3000.0f);
    Body& foe = w.bodies[static_cast<std::size_t>(e)];
    foe.x = w.bodies[0].x;
    foe.y = w.bodies[0].y + 2.0f;
    foe.z = w.bodies[0].z;
    foe.heading_deg = 0.0f;
    fly(w, r, kTickSeconds);
    REQUIRE(has_event(w, EventKind::Collision));
    const Pilot& p = w.pilots.back();
    CHECK(p.damage_by[0] > 0.0f);
    CHECK(w.seats[0].last_hit == e); // a hit for the teamkill rule (#423)
}

TEST_CASE("Teammates colliding (friendly fire on) each count against the other") {
    Rules r;
    World w = game(r, 2);
    w.bodies[1].x = w.bodies[0].x;
    w.bodies[1].y = w.bodies[0].y + 2.0f;
    w.bodies[1].z = w.bodies[0].z;
    fly(w, r, kTickSeconds);
    REQUIRE(has_event(w, EventKind::Collision));
    CHECK(w.seats[0].last_hit == 1); // each a hit on the other (#423)
    CHECK(w.seats[1].last_hit == 0);
}

TEST_CASE("Each player's rounds judge height by their own aim rule") {
    Rules r;
    World w = game(r, 2);
    w.seats[0].aim = HeightRule::Strict;
    w.seats[1].aim = HeightRule::Forgiving;
    // A plane dead ahead of each, between Strict's band and Forgiving's above them.
    const float above = (r.weapon.band_strict_u + r.weapon.band_forgiving_u) * 0.5f;
    for (int s = 0; s < 2; ++s) {
        const Body me = w.bodies[static_cast<std::size_t>(s)];
        Body t = new_plane(r, PlaneId::P12E, me.x, me.y + 60.0f, 0.0f);
        t.z = me.z + above;
        w.bodies.push_back(t);
    }
    std::vector<InputCommand> cmds(2);
    cmds[0].guns = true;
    cmds[1].guns = true;
    int strict_hits = 0;
    int forgiving_hits = 0;
    for (int t = 0; t < kTicksPerSecond; ++t) {
        step(w, cmds, r);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::RoundHitPlane) {
                strict_hits += e.by == 0 && e.who == 2 ? 1 : 0;
                forgiving_hits += e.by == 1 && e.who == 3 ? 1 : 0;
            }
        }
    }
    CHECK(strict_hits == 0);
    CHECK(forgiving_hits > 0);
}

TEST_CASE("Auto-aim never angles a player's rounds at a teammate") {
    Rules r;
    // The climb a round of seat 0's gets, with a plane `ahead` of it: a teammate or not.
    const auto climb = [&](bool teammate) {
        World w = game(r, 2);
        w.seats[0].aim = HeightRule::AutoAim;
        const Body me = w.bodies[0];
        Body& other = teammate ? w.bodies[1] : w.bodies.emplace_back(w.bodies[1]);
        other.x = me.x;
        other.y = me.y + 80.0f;
        other.z = me.z + 20.0f;
        if (!teammate) {
            w.bodies[1].x = me.x + 2000.0f; // the teammate well out of the way
        }
        std::vector<InputCommand> cmds(2);
        cmds[0].guns = true;
        step(w, cmds, r);
        for (const Round& rd : w.rounds) {
            if (rd.owner == 0) {
                return rd.vz;
            }
        }
        return -1000.0f;
    };
    const float at_teammate = climb(true);
    const float at_other = climb(false);
    REQUIRE(at_teammate > -1000.0f);
    CHECK(at_other > at_teammate); // another plane there draws them up; a teammate doesn't
}

TEST_CASE(
    "Edge arrows: every teammate the same, so they share one; none for you, an empty seat or an "
    "escort going home") {
    Rules r;
    World w = game(r, 4, 0b1011u); // seat 2 empty
    const int foe = enemy(w, r);
    const int escort = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::P12E, Style::Turn, Skill{}, 9000.0f, 3000.0f, 300.0f, 0.0f);
    w.pilots.back().friendly = true;
    const int leaving = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::P12E, Style::Turn, Skill{}, 9100.0f, 3000.0f, 300.0f, 0.0f);
    w.pilots.back().friendly = true;
    w.pilots.back().leaving = true;
    const std::vector<int> side = arrow_sides(w, 1);
    REQUIRE(side.size() == w.bodies.size());
    CHECK(side[0] == kPlayerArrows);
    CHECK(side[1] == kNoArrow); // you
    CHECK(side[2] == kNoArrow); // nobody in it
    CHECK(side[3] == kPlayerArrows);
    CHECK(side[static_cast<std::size_t>(foe)] == kEnemyArrows);
    CHECK(side[static_cast<std::size_t>(escort)] == kEscortArrows);
    CHECK(side[static_cast<std::size_t>(leaving)] == kNoArrow);
    // Singleplayer: you are body 0, and every other plane is the enemy's or your escort's.
    World sp;
    sp.bodies.push_back(new_plane(r, PlaneId::P12E, 9000.0f, 3000.0f, 0.0f));
    spawn_fighter(sp, r, PlaneId::He51B, Style::Turn, Skill{}, 9500.0f, 4000.0f, 300.0f, 180.0f);
    CHECK(arrow_sides(sp, 0) == std::vector<int>{kNoArrow, kEnemyArrows});
}
