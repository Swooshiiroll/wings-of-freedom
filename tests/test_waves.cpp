#include "core/waves.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/map.hpp"
#include "core/tuning.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// Pilots that never fire and planes that never ram, so a player circling survives any number of
// waves.
Rules quiet_rules() {
    Rules r;
    r.ai.fire_range_u = 0.0f;
    r.damage.collision_radius_u = 0.0f;
    r.wave.raid_every = 0; // fighters only: bombers have their own tests
    r.rederive();
    return r;
}

World fresh(const Rules& r, int first = 1) {
    World w;
    Body b = new_plane(r, PlaneId::P26A, 1440.0f, 1500.0f, 0.0f);
    w.bodies.push_back(b);
    // The German line, as in a run against Germany.
    w.waves = start_waves(r, Nation::Germany, first);
    return w;
}

void run(World& w, const Rules& r, float seconds) {
    InputCommand circle;
    circle.turn = 127;
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{circle}, r);
    }
}

} // namespace

TEST_CASE("Wave n brings 1 + n/2 fighters") {
    CHECK(wave_size(1) == 1);
    CHECK(wave_size(2) == 2);
    CHECK(wave_size(3) == 2);
    CHECK(wave_size(4) == 3);
    CHECK(wave_size(9) == 5);
}

TEST_CASE("Enemy fighters move up their tree every four waves, mixing as they go") {
    const auto span = [](int n) {
        const TierSpan s = enemy_steps(n, 4, 3);
        return std::pair{s.lo, s.hi};
    };
    CHECK(span(1) == std::pair{0, 0});
    CHECK(span(4) == std::pair{0, 0});
    CHECK(span(5) == std::pair{0, 1});
    CHECK(span(8) == std::pair{0, 1});
    CHECK(span(9) == std::pair{1, 2});
    CHECK(span(12) == std::pair{1, 2});
    CHECK(span(13) == std::pair{2, 2});
    CHECK(span(40) == std::pair{2, 2});
}

TEST_CASE("Since the lines grew, the enemy climbs its line every three waves (#246)") {
    const int every = WaveParams{}.tier_every;
    CHECK(every == 3);
    const auto span = [every](int n) {
        const TierSpan s = enemy_steps(n, every, 8);
        return std::pair{s.lo, s.hi};
    };
    CHECK(span(3) == std::pair{0, 0});
    CHECK(span(4) == std::pair{0, 1});
    CHECK(span(7) == std::pair{1, 2});
    CHECK(span(10) == std::pair{2, 3});
    CHECK(span(22) == std::pair{6, 7});
    CHECK(span(25) == std::pair{7, 7});
}

TEST_CASE("The waves send the enemy's tree: first types early, both in a mix, the last later") {
    const Rules r = quiet_rules();
    const FighterLine german = fighter_line(Nation::Germany);
    const auto types_at = [&](int first) {
        std::array<int, kMaxLine> seen{};
        for (std::uint64_t seed = 1; seed <= 20; ++seed) {
            World w = fresh(r, first);
            w.rng = Rng{seed};
            w.waves = start_waves(r, Nation::Germany, first);
            run(w, r, 10.0f + kTickSeconds);
            for (const Pilot& p : w.pilots) {
                const auto type =
                    static_cast<PlaneId>(w.bodies[static_cast<std::size_t>(p.body)].type);
                for (std::size_t step = 0; step < german.size(); ++step) {
                    seen[step] += type == german[step] ? 1 : 0;
                }
            }
        }
        return seen;
    };
    // Every 3 waves a step up the line (#246): waves 1-3 the first, 4-6 the first two mixed,
    // and on to the line's last.
    const auto from = [](const std::array<int, kMaxLine>& seen, std::size_t lo, std::size_t hi) {
        int n = 0;
        for (std::size_t i = lo; i <= hi && i < seen.size(); ++i) {
            n += seen[i];
        }
        return n;
    };
    const std::size_t last = german.size() - 1;
    const auto early = types_at(2);
    CHECK(early[0] > 0);
    CHECK(from(early, 1, last) == 0);
    const auto mixed = types_at(6);
    CHECK(mixed[0] > 0);
    CHECK(mixed[1] > 0);
    CHECK(from(mixed, 2, last) == 0);
    const auto middle = types_at(14); // steps 4 and 5 (the 4th and 5th from nought)
    CHECK(from(middle, 0, 2) == 0);
    CHECK(middle[3] + middle[4] > 0);
    CHECK(from(middle, 5, last) == 0);
    const auto late = types_at(40);
    CHECK(from(late, 0, last - 1) == 0);
    CHECK(late[last] > 0);
}

// Everything the waves have sent goes down at once.
void down_all(World& w) {
    for (std::size_t i = 1; i < w.bodies.size(); ++i) {
        w.bodies[i].damage.going_down = true;
    }
}

// Steps with the player circling, calling the next wave or not; counts events of a kind.
int count_events(World& w, const Rules& r, float seconds, EventKind kind, bool call = false) {
    InputCommand c;
    c.turn = 127;
    c.next_wave = call;
    int n = 0;
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{c}, r);
        for (const Event& e : w.events) {
            n += e.kind == kind ? 1 : 0;
        }
    }
    return n;
}

TEST_CASE("The first wave comes at 10 s, and no other while any of it is up") {
    const Rules r = quiet_rules();
    World w = fresh(r);
    run(w, r, 9.9f);
    CHECK(w.pilots.empty());
    CHECK(count_events(w, r, 100.0f, EventKind::WaveArrived) == 1);
    CHECK(w.waves.current == 1);
    CHECK(w.pilots.size() == 1u);
}

TEST_CASE("Once everything is down the wave is cleared, and the next sets out 10 s later") {
    const Rules r = quiet_rules();
    World w = fresh(r);
    run(w, r, 11.0f);
    REQUIRE(w.waves.current == 1);
    down_all(w);
    CHECK_FALSE(wave_up(w));
    InputCommand circle;
    circle.turn = 127;
    step(w, std::vector<InputCommand>{circle}, r);
    REQUIRE(std::count_if(w.events.begin(), w.events.end(), [](const Event& e) {
                return e.kind == EventKind::WaveCleared && e.who == 1;
            }) == 1);
    CHECK(count_events(w, r, 9.8f, EventKind::WaveCleared) == 0); // announced once
    CHECK(w.waves.current == 1);
    CHECK(count_events(w, r, 0.3f, EventKind::WaveArrived) == 1);
    CHECK(w.waves.current == 2);
    CHECK(w.pilots.size() == 3u); // 1, then 2
}

TEST_CASE("A wave up for 3 minutes can be followed by the next, only when a player calls it") {
    const Rules r = quiet_rules();
    World w = fresh(r);
    run(w, r, 11.0f);
    CHECK(count_events(w, r, 170.0f, EventKind::WaveArrived, true) == 0); // too soon to call
    CHECK_FALSE(can_call_wave(w, r));
    run(w, r, 10.0f);
    CHECK(can_call_wave(w, r));
    CHECK(count_events(w, r, 60.0f, EventKind::WaveArrived) == 0); // never forced
    CHECK(count_events(w, r, 1.0f, EventKind::WaveArrived, true) == 1);
    CHECK(w.waves.current == 2);
    CHECK(w.pilots.size() == 3u); // the first wave's fighter is still about
    CHECK_FALSE(can_call_wave(w, r));
}

TEST_CASE("There's nothing to call before the first wave or once all is down") {
    Rules r = quiet_rules();
    r.wave.call_after_s = 1.0f;
    World w = fresh(r);
    run(w, r, 5.0f);
    CHECK_FALSE(can_call_wave(w, r));
    run(w, r, 8.0f);
    CHECK(can_call_wave(w, r));
    down_all(w);
    CHECK_FALSE(can_call_wave(w, r));
}

TEST_CASE("Bombers and escorts hold the next wave until they're down or gone") {
    Rules r = quiet_rules();
    r.wave.raid_every = 0; // the wave's own 4 fighters; its raid spawned straight in, below
    World w = fresh(r, 6);
    run(w, r, 10.0f + kTickSeconds);
    // 3 bombers and 1 escort, as wave 6's raid brings when bombers are in the game (#283).
    const std::array<PlaneId, 1> guard{PlaneId::He51B};
    spawn_raid(w, r, PlaneId::Do23G, 3, guard, Skill{}, static_cast<float>(kMapWidthU) * 0.5f,
               static_cast<float>(kMapDepthU) - r.wave.edge_inset_u, r.wave.raid_low_u, 180.0f);
    const auto set = [&w](Duty duty, Outcome outcome) {
        for (const Pilot& p : w.pilots) {
            if (p.duty == duty) {
                w.bodies[static_cast<std::size_t>(p.body)].outcome = outcome;
            }
        }
    };
    set(Duty::Hunt, Outcome::ShotDown);
    CHECK(wave_up(w));
    set(Duty::Bomb, Outcome::ReturnedHome); // reached your base
    CHECK(wave_up(w));                      // the escort is still about
    set(Duty::Escort, Outcome::ShotDown);
    CHECK_FALSE(wave_up(w));
}

TEST_CASE("Fighters appear about a minute out, from the north, east or west, never the south") {
    const Rules r = quiet_rules();
    const auto side = static_cast<float>(kMapWidthU);
    struct Spot {
        float x;
        float y;
    };
    // The middle, the start by the south edge, the north-east corner and the west edge.
    const std::array<Spot, 4> spots = {Spot{side * 0.5f, side * 0.5f}, Spot{side * 0.5f, 480.0f},
                                       Spot{side - 500.0f, side - 500.0f}, Spot{300.0f, 9000.0f}};
    int north = 0;
    int east = 0;
    int west = 0;
    for (std::size_t s = 0; s < spots.size(); ++s) {
        for (std::uint64_t seed = 1; seed <= 24; ++seed) {
            World w = fresh(r, 5); // three of them, from one side
            w.rng = Rng{seed};
            w.bodies[0].x = spots[s].x;
            w.bodies[0].y = spots[s].y;
            w.bodies[0].z = seed % 2 == 0 ? 150.0f : 400.0f;
            w.bodies[0].speed_u_s = 0.0f;
            w.waves.timer_s = 0.0f; // at once, before the player moves
            run(w, r, kTickSeconds);
            REQUIRE(w.pilots.size() == 3u);
            for (const Pilot& p : w.pilots) {
                const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
                const float dx = b.x - w.bodies[0].x;
                const float dy = b.y - w.bodies[0].y;
                CAPTURE(s);
                CAPTURE(seed);
                CAPTURE(dx);
                CAPTURE(dy);
                CHECK(std::abs(b.z - w.bodies[0].z) <= 65.0f);
                CHECK((b.type == static_cast<std::uint8_t>(PlaneId::Ar65E) ||
                       b.type == static_cast<std::uint8_t>(PlaneId::He51B)));
                CHECK(std::hypot(dx, dy) > 4800.0f);
                CHECK(std::hypot(dx, dy) < 6500.0f);
                CHECK(dy >= -10.0f);
                CHECK(b.x >= 0.0f);
                CHECK(b.x <= side);
                CHECK(b.y <= side);
                if (s == 0) {
                    (std::abs(dx) < dy ? north : dx > 0.0f ? east : west) += 1;
                }
            }
        }
    }
    CHECK(north > 0);
    CHECK(east > 0);
    CHECK(west > 0);
}

TEST_CASE("A wave from a minute out comes and finds you") {
    const Rules r = quiet_rules();
    World w = fresh(r);
    w.bodies[0].x = static_cast<float>(kMapWidthU) * 0.5f;
    float closest = 1.0e9f;
    InputCommand circle;
    circle.turn = 127;
    for (int i = 0; i < 300 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{circle}, r);
        for (const Pilot& p : w.pilots) {
            const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
            closest = std::min(closest, std::hypot(b.x - w.bodies[0].x, b.y - w.bodies[0].y));
        }
    }
    CHECK(closest < 300.0f);
}

TEST_CASE("No more than six are in the air; the rest wait for a place") {
    const Rules r = quiet_rules();
    World w = fresh(r, 13); // seven fighters
    run(w, r, 12.0f);
    CHECK(enemies_alive(w) == 6);
    CHECK(w.waves.waiting == 1);
    CHECK(wave_up(w));
    // One goes down: the waiting one takes its place.
    w.bodies[1].damage.going_down = true;
    const std::size_t before = w.pilots.size();
    run(w, r, kTickSeconds);
    CHECK(w.pilots.size() == before + 1);
    CHECK(enemies_alive(w) == 6);
}

TEST_CASE("No waves when they're off, and none after the player is down") {
    const Rules r = quiet_rules();
    World off = fresh(r);
    off.waves.enabled = false;
    run(off, r, 20.0f);
    CHECK(off.pilots.empty());
    World down = fresh(r);
    down.bodies[0].outcome = Outcome::Crashed;
    run(down, r, 20.0f);
    CHECK(down.pilots.empty());
}

TEST_CASE("The same seed gives the same fight") {
    const Rules r;
    World a = fresh(r, 4);
    World b = fresh(r, 4);
    run(a, r, 30.0f);
    run(b, r, 30.0f);
    REQUIRE(a.bodies.size() == b.bodies.size());
    CHECK(a.bodies == b.bodies);
    CHECK(a.waves == b.waves);
}

TEST_CASE("The ai and wave numbers are in the tuning file") {
    Tuning t;
    std::string errors;
    CHECK(from_tuning("ai.aim_error_first_deg = 12\nwave.max_alive = 3\nwave.first_s = 2\n"
                      "wave.break_s = 4\nwave.call_after_s = 90\nwave.out_u = 3000\n",
                      t, errors));
    CHECK(t.rules.ai.aim_error_first_deg == doctest::Approx(12.0f));
    CHECK(t.rules.wave.max_alive == 3);
    CHECK(t.rules.wave.first_s == doctest::Approx(2.0f));
    CHECK(t.rules.wave.break_s == doctest::Approx(4.0f));
    CHECK(t.rules.wave.call_after_s == doctest::Approx(90.0f));
    CHECK(t.rules.wave.out_u == doctest::Approx(3000.0f));
    Tuning back;
    CHECK(from_tuning(to_tuning(t), back, errors));
    CHECK(back == t);
}

// --- Enemy attack planes (design/flight.md, Enemy attack planes) ---

namespace {

constexpr float kBaseX = static_cast<float>(kMapWidthU) * 0.5f;

// You (a P-26A) at (x, y), and a wave's Ju 87D on its run from (ax, ay) heading `heading`, coming
// in at height `az`.
World attack_world(const Rules& r, float x, float y, float ax, float ay, float heading = 0.0f,
                   float az = 200.0f) {
    World w;
    Body me = new_plane(r, PlaneId::P26A, x, y, 0.0f);
    me.z = 200.0f;
    w.bodies.push_back(me);
    spawn_wave_fighter(w, r, PlaneId::Ju87D, Style::Turn, skill_of(r.ai, 5), ax, ay, az, heading);
    return w;
}

// Your round, or another plane's (`owner`), striking body `body` this tick.
void strike(World& w, std::size_t body, int owner) {
    Round round;
    const Body& b = w.bodies[body];
    round.x = b.x;
    round.y = b.y - 4.0f;
    round.z = b.z;
    round.vy = 500.0f + b.speed_u_s;
    round.life_s = 0.5f;
    round.owner = owner;
    w.rounds.push_back(round);
}

float to_base(const Body& b) {
    return std::hypot(kBaseX - b.x, b.y);
}

} // namespace

TEST_CASE("A wave's Ju 87D makes for your base at its run height and the speed it came in at") {
    Rules r = quiet_rules();
    // Each attack plane flies its run at its own researched height (#247): the Ju 87D at 10,000 ft.
    const float run_u = plane_type(PlaneId::Ju87D).attack_ft / kFeetPerU;
    CHECK(run_u == doctest::Approx(200.0f));
    // Coming in below its run height, and above it: it climbs or dives to it on the way.
    for (const float from : {120.0f, 320.0f}) {
        CAPTURE(from);
        World w = attack_world(r, 2000.0f, 20000.0f, 20000.0f, 20000.0f, 0.0f, from);
        REQUIRE(w.pilots.size() == 1u);
        const Pilot& p = w.pilots[0];
        const Body& b = w.bodies[1];
        CHECK(p.duty == Duty::Attack);
        CHECK(b.z == doctest::Approx(from));
        CHECK(p.height_u == doctest::Approx(run_u));
        CHECK(p.cruise_u_s == doctest::Approx(plane_of(r, b).flight.max_level_u_s * 0.8f));
        CHECK(enemies_alive(w) == 1); // one of its wave's places
        const float start = to_base(b);
        float slowest = b.speed_u_s;
        for (int i = 0; i < 60 * kTicksPerSecond; ++i) {
            run(w, r, kTickSeconds);
            slowest = std::min(slowest, b.speed_u_s);
        }
        CHECK(p.duty == Duty::Attack);
        CHECK(p.doing == Phase::Course);
        const float bearing = std::atan2(kBaseX - b.x, -b.y) * 57.2958f;
        CHECK(std::abs(std::remainder(b.heading_deg - bearing, 360.0f)) < 3.0f);
        CHECK(std::abs(b.z - run_u) < 5.0f);
        CHECK(std::abs(b.speed_u_s - p.cruise_u_s) < 3.0f);
        CHECK(slowest > p.cruise_u_s * 0.8f); // a climb never slows it much
        CHECK(start - to_base(b) > p.cruise_u_s * 50.0f);
    }
    // The provoking range is a tuning value; the run height is each plane's own (owner, F1, Y1).
    Tuning t;
    std::string errors;
    CHECK(from_tuning("ai.attack_break_u = 500\n", t, errors));
    CHECK(t.rules.ai.attack_break_u == doctest::Approx(500.0f));
    CHECK(plane_type(PlaneId::Fw190F8).attack_ft == doctest::Approx(6000.0f));
    CHECK(plane_type(PlaneId::Typhoon1b).attack_ft == doctest::Approx(8000.0f));
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& pt = plane_type(i);
        CAPTURE(std::string(pt.id));
        CHECK((pt.attack_ft > 0.0f) == pt.attacker);
    }
}

TEST_CASE("A Ju 87D that reaches your base counts as a bomber through") {
    const Rules r = quiet_rules();
    World w = attack_world(r, 3000.0f, 10000.0f, kBaseX + 200.0f, 500.0f, 180.0f);
    w.base.closed_s = 100.0f;
    int reached = 0;
    float closed_before = 0.0f;
    float closed_after = 0.0f;
    for (int i = 0; i < 30 * kTicksPerSecond && w.waves.through == 0; ++i) {
        const float before = w.base.closed_s;
        run(w, r, kTickSeconds);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::BomberThrough) {
                ++reached;
                CHECK(e.who == 1);
                closed_before = before;
                closed_after = w.base.closed_s;
            }
        }
    }
    CHECK(reached == 1);
    CHECK(w.waves.through == 1);
    CHECK(w.bodies[1].outcome == Outcome::ReturnedHome);
    CHECK(w.pilots[0].through);
    // A closed runway stays closed longer, as for a bomber.
    CHECK(closed_after == doctest::Approx(closed_before - kTickSeconds + r.base.bomber_delay_s));
    CHECK_FALSE(wave_up(w)); // gone
    run(w, r, 1.0f);
    CHECK(w.waves.through == 1); // counted once
}

TEST_CASE("Hit by you or your escort, a Ju 87D breaks off for good and hunts") {
    const Rules r = quiet_rules();
    {
        World w = attack_world(r, kBaseX, 12000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        strike(w, 1, 0);
        run(w, r, kTickSeconds);
        CHECK(w.pilots[0].duty == Duty::Hunt);
        // Far from you, it never goes back to its run: it comes for you.
        const auto apart = [&w] {
            return std::hypot(w.bodies[1].x - w.bodies[0].x, w.bodies[1].y - w.bodies[0].y);
        };
        const float start = apart();
        bool on_course = false;
        float nearest = start;
        for (int i = 0; i < 45 * kTicksPerSecond; ++i) {
            run(w, r, kTickSeconds);
            on_course = on_course || w.pilots[0].doing == Phase::Course;
            nearest = std::min(nearest, apart());
        }
        CHECK(w.pilots[0].duty == Duty::Hunt);
        CHECK_FALSE(on_course);
        CHECK(w.pilots[0].target == 0);
        CHECK(nearest < r.ai.dogfight_u);
        CHECK(w.waves.through == 0);
    }
    {
        // Your escort's round.
        World w = attack_world(r, kBaseX, 12000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        Body escort = new_plane(r, PlaneId::P36A, kBaseX - 3000.0f, 12000.0f, 0.0f);
        escort.z = 200.0f;
        w.bodies.push_back(escort);
        Pilot cover = new_pilot(2, Style::Turn, Skill{}, w.rng);
        cover.friendly = true;
        cover.duty = Duty::Cover;
        w.pilots.push_back(cover);
        strike(w, 1, 2);
        run(w, r, kTickSeconds);
        CHECK(w.pilots[0].duty == Duty::Hunt);
    }
    {
        // Flak's, or another enemy's, don't provoke it.
        World w = attack_world(r, kBaseX, 12000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, kBaseX + 6000.0f, 15000.0f,
                      200.0f, 0.0f);
        strike(w, 1, -1);
        strike(w, 1, 2);
        run(w, r, kTickSeconds);
        CHECK(std::count_if(w.events.begin(), w.events.end(), [](const Event& e) {
                  return e.kind == EventKind::RoundHitPlane && e.who == 1;
              }) == 2);
        CHECK(w.pilots[0].duty == Duty::Attack);
    }
    {
        // Only rounds: your bomb's blast catching it doesn't (owner, 2026-12-05).
        World w = attack_world(r, kBaseX, 12000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        const Body& b = w.bodies[1];
        w.events = {Event{EventKind::BlastHitPlane, 1, 0, b.x, b.y, b.z, 10.0f}};
        provoke_attackers(w, r);
        CHECK(w.pilots[0].duty == Duty::Attack);
        w.events = {Event{EventKind::RoundHitPlane, 1, 0, b.x, b.y, b.z, 1.0f}};
        provoke_attackers(w, r);
        CHECK(w.pilots[0].duty == Duty::Hunt);
    }
}

TEST_CASE("A player or escort coming close provokes a Ju 87D; an enemy doesn't") {
    const Rules r = quiet_rules();
    const float inside = r.ai.attack_break_u - 20.0f;
    const float outside = r.ai.attack_break_u + 20.0f;
    for (const float d : {inside, outside}) {
        World w = attack_world(r, kBaseX + 2000.0f + d, 8000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        run(w, r, kTickSeconds);
        CHECK((w.pilots[0].duty == Duty::Hunt) == (d < r.ai.attack_break_u));
    }
    {
        // Your escort.
        World w = attack_world(r, 2000.0f, 20000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        Body escort = new_plane(r, PlaneId::P36A, kBaseX + 2000.0f + inside, 8000.0f, 0.0f);
        escort.z = 200.0f;
        w.bodies.push_back(escort);
        Pilot cover = new_pilot(2, Style::Turn, Skill{}, w.rng);
        cover.friendly = true;
        cover.duty = Duty::Cover;
        w.pilots.push_back(cover);
        run(w, r, kTickSeconds);
        CHECK(w.pilots[0].duty == Duty::Hunt);
    }
    {
        // An enemy fighter alongside.
        World w = attack_world(r, 2000.0f, 20000.0f, kBaseX + 2000.0f, 8000.0f, 180.0f);
        spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, kBaseX + 2000.0f + inside,
                      8000.0f, 300.0f, 180.0f);
        run(w, r, kTickSeconds);
        CHECK(w.pilots[0].duty == Duty::Attack);
    }
}

TEST_CASE("Shooting down a Ju 87D is worth a bomber's 250 points, and counts as a bomber") {
    const ScoreParams p;
    CHECK(kill_points(plane_type(PlaneId::Ju87D), p) == 250);
    CHECK(kill_points(plane_type(PlaneId::He111B2), p) == 250);
    CHECK(kill_points(plane_type(PlaneId::Bf110C), p) == 100);
    CHECK(kill_points(plane_type(PlaneId::Bf109E3), p) == 100);

    const Rules r = quiet_rules();
    World w = attack_world(r, 2000.0f, 20000.0f, kBaseX, 8000.0f);
    spawn_wave_fighter(w, r, PlaneId::Ju87D, Style::Turn, Skill{}, kBaseX + 500.0f, 8000.0f, 250.0f,
                       0.0f);
    spawn_wave_fighter(w, r, PlaneId::Ju87D, Style::Turn, Skill{}, kBaseX + 1000.0f, 8000.0f,
                       250.0f, 0.0f);
    RunScore s;
    const auto down = [&](int who, int by) {
        w.events = {Event{EventKind::EnemyDown, who, by, 0.0f, 0.0f, 0.0f, 0.0f}};
        score_tick(s, w, r.score, kTickSeconds);
    };
    down(1, 0);
    CHECK(s.points == 250);
    down(2, 0); // the chain's second: x1.5
    CHECK(s.points == 250 + 375);
    down(3, 4); // your escort's: half, outside the chain
    CHECK(s.points == 250 + 375 + 125);
    CHECK(s.chain == 2);
    // Your two are bombers in the run's tally, as their points are (owner, 2026-12-05).
    CHECK(s.bombers == 2);
    CHECK(s.fighters == 0);
    RunTally tally;
    add_sortie(tally, s, Payout{});
    CHECK(tally.bombers == 2);
    CHECK(tally.fighters == 0);
    // A fighter's kill still counts as a fighter.
    RunScore f;
    score_kill(f, plane_type(PlaneId::Bf109E3), p);
    CHECK(f.fighters == 1);
    CHECK(f.bombers == 0);
}

TEST_CASE("Only a wave sends a Ju 87D on its run: escorts and the range's fight as before") {
    const Rules r = quiet_rules();
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, 2000.0f, 2000.0f, 0.0f));
    const std::array<PlaneId, 1> guard{PlaneId::Ju87D};
    spawn_raid(w, r, PlaneId::Do23G, 2, guard, Skill{}, 14000.0f, 26000.0f, 200.0f, 180.0f);
    spawn_fighter(w, r, PlaneId::Ju87D, Style::Turn, Skill{}, 8000.0f, 8000.0f, 200.0f, 0.0f);
    REQUIRE(w.pilots.size() == 4u);
    CHECK(w.pilots[2].duty == Duty::Escort);
    CHECK(w.pilots[3].duty == Duty::Hunt);
    // And a wave's other fighters hunt.
    spawn_wave_fighter(w, r, PlaneId::Bf109E3, Style::Turn, Skill{}, 9000.0f, 9000.0f, 200.0f,
                       0.0f);
    CHECK(w.pilots.back().duty == Duty::Hunt);
}

TEST_CASE("Spawn and attack heights stay under the plane's own ceiling (#259)") {
    Rules r = quiet_rules();
    World w;
    // A He 51B asked to arrive at 1,000 u (50,000 ft) comes in just under its own 25,300 ft.
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, kBaseX, 15000.0f, 1000.0f, 180.0f);
    const float he51 = plane_of(r, w.bodies.back()).flight.ceiling_u;
    CHECK(he51 == doctest::Approx(25300.0f / 50.0f));
    CHECK(w.bodies.back().z == doctest::Approx(he51 - 20.0f));
    // Every attack plane's own run height is under its ceiling, so it flies it as researched
    // (#247).
    for (const PlaneId id : {PlaneId::Ju87D, PlaneId::Fw190F8, PlaneId::Typhoon1b}) {
        CAPTURE(std::string(plane_type(id).id));
        spawn_wave_fighter(w, r, id, Style::Turn, Skill{}, kBaseX, 15000.0f, 120.0f, 180.0f);
        CHECK(w.pilots.back().height_u == doctest::Approx(plane_type(id).attack_ft / 50.0f));
        CHECK(w.pilots.back().height_u < plane_of(r, w.bodies.back()).flight.ceiling_u - 20.0f);
    }
}
