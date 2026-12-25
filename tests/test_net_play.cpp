#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/gun_listen.hpp"
#include "core/kill_feed.hpp"
#include "core/net_play.hpp"
#include "core/seats.hpp"
#include "core/targeting.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"
#include "core/wreck_site.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's play over the network (design/multiplayer.md, The network; #338): the host's
// commands queue, and a player's game flying its own plane ahead and showing the others between
// snapshots. A host and a player's game here talk through encoded messages on a pretend network
// with a delay, losses and jitter.

namespace {

InputCommand turn_right() {
    InputCommand c;
    c.turn = kAxisFull;
    return c;
}

Inputs inputs(std::uint32_t first, std::vector<InputCommand> cmds, std::uint32_t seen = 0) {
    return Inputs{first, std::move(cmds), seen};
}

// The messages on their way one way, each arriving on its tick; some lost.
class Link {
  public:
    void send(int now, int delay, std::vector<std::uint8_t> msg) {
        on_way_.push_back({now + delay, std::move(msg)});
    }
    std::vector<std::vector<std::uint8_t>> arrived(int now) {
        std::vector<std::vector<std::uint8_t>> out;
        std::erase_if(on_way_, [&](auto& m) {
            if (m.first > now) {
                return false;
            }
            out.push_back(std::move(m.second));
            return true;
        });
        return out;
    }

  private:
    std::vector<std::pair<int, std::vector<std::uint8_t>>> on_way_;
};

// A host with two seats (0 its own, 1 a player's), and that player's game.
struct Pair {
    Rules host_rules;
    Rules player_rules;
    World w;
    HostSync host{2};
    ClientSync player;
    Link up;                                   // the player's Inputs
    Link down;                                 // snapshots, events and flak
    std::map<std::uint32_t, Body> host_flew;   // seat 1's plane after the host flew each command
    std::map<std::uint32_t, Body> player_flew; // and after the player's game did
    std::map<std::uint32_t, std::size_t> host_own_rounds;
    std::map<std::uint32_t, std::size_t> player_own_rounds;
    std::map<std::uint32_t, Body> host_seat0;                 // by host tick
    std::map<std::uint32_t, std::vector<Round>> host_rounds0; // seat 0's, by host tick
    int now = 0;

    Pair() {
        for (int s = 0; s < 2; ++s) {
            host_rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
        }
        start_seats(w, host_rules, 2, 0b11u);
        // The two never touch, so only the network moves seat 1.
        w.match.rules.friendly_fire = FriendlyFire::None;
        GameStart g;
        g.seed = 5;
        g.occupied = 0b11u;
        g.rules = w.match.rules;
        g.fits = host_rules.fits;
        add_fits(player_rules, g);
        player.start(g, 1, player_rules);
    }

    // One tick: the player's game, then the host, then what reaches the player. `up_delay` and
    // `down_delay` (ticks) say when each message gets there; `lose` says which are lost.
    template <typename Delay, typename Lose>
    void tick(const InputCommand& mine, const InputCommand& host_own, Delay delay, Lose lose) {
        const Inputs in = player.tick(mine, player_rules);
        player_flew[player.sequence()] = player.world().bodies[1];
        player_own_rounds[player.sequence()] = own_rounds(player.world(), 1);
        if (!lose(true)) {
            up.send(now, delay(true), encode(in));
        }
        for (const auto& m : up.arrived(now)) {
            Inputs got;
            REQUIRE(decode(m, got));
            host.inputs(1, got);
        }
        const std::uint32_t before = host.ack(1);
        step(w, host.commands(host_own), host_rules);
        host.stepped(w);
        if (host.ack(1) != before) {
            host_flew[host.ack(1)] = w.bodies[1];
            host_own_rounds[host.ack(1)] = own_rounds(w, 1);
        }
        const auto t = static_cast<std::uint32_t>(w.tick);
        host_seat0[t] = w.bodies[0];
        for (const Round& r : w.rounds) {
            if (r.owner == 0) {
                host_rounds0[t].push_back(r);
            }
        }
        // Events and flak go reliably, in order: always delivered, after the longest delay.
        if (!w.events.empty()) {
            down.send(now, 8, encode(HostSync::events(w)));
        }
        if (const auto f = host.flak(w)) {
            down.send(now, 8, encode(*f));
        }
        if (HostSync::snapshot_tick(w.tick, 30.0f)) {
            // Made whether or not it gets there: what the host sends twice goes by those made.
            const auto snapshot = encode(host.snapshot(w, 1));
            if (!lose(false)) {
                down.send(now, delay(false), snapshot);
            }
        }
        for (const auto& m : down.arrived(now)) {
            switch (msg_kind(m)) {
            case MsgKind::Snapshot: {
                Snapshot s;
                REQUIRE(decode(m, s));
                player.on_snapshot(s, player_rules);
                break;
            }
            case MsgKind::Events: {
                TickEvents e;
                REQUIRE(decode(m, e));
                player.on_events(std::move(e));
                break;
            }
            case MsgKind::FlakGuns: {
                FlakNews f;
                REQUIRE(decode(m, f));
                player.on_flak(f);
                break;
            }
            default:
                FAIL("a message of an unexpected kind");
            }
        }
        ++now;
    }

    static std::size_t own_rounds(const World& world, int owner) {
        return static_cast<std::size_t>(
            std::count_if(world.rounds.begin(), world.rounds.end(),
                          [owner](const Round& r) { return r.owner == owner && !r.gunner; }));
    }
};

// A pilot's script: turns this way and that, climbs and dives a little, opens up, and fires in
// bursts.
InputCommand script(int t) {
    InputCommand c;
    c.turn = static_cast<std::int8_t>(((t / 50) % 3 - 1) * kAxisFull);
    c.pitch = static_cast<std::int8_t>(((t / 70) % 2 == 0 ? 1 : -1) * 40);
    c.throttle = t < 120 ? static_cast<std::int8_t>(kAxisFull) : 0;
    c.guns = (t / 30) % 2 == 0;
    c.tight = (t / 90) % 2 == 1;
    return c;
}

InputCommand host_script(int t) {
    InputCommand c;
    c.turn = static_cast<std::int8_t>((t / 120) % 2 == 0 ? 30 : -30);
    c.guns = (t / 20) % 3 == 0;
    return c;
}

} // namespace

TEST_CASE("The host flies a seat's commands in order, each once, and the last held through a gap") {
    InputQueue q;
    InputCommand fire;
    fire.guns = true;
    fire.sos = true;
    q.add(inputs(1, {turn_right(), fire}));
    q.add(inputs(1, {turn_right(), fire})); // the same again (repeated against loss)
    CHECK(q.waiting() == 2);
    CHECK(q.next() == turn_right());
    CHECK(q.ack() == 1);
    CHECK(q.next() == fire);
    CHECK(q.ack() == 2);
    // A gap: the last again, still firing, without its press of SOS.
    InputCommand held = q.next();
    CHECK(held.guns);
    CHECK_FALSE(held.sos);
    CHECK(q.ack() == 2);
    for (int k = 1; k < InputQueue::kHoldTicks; ++k) {
        CHECK(q.next().guns);
    }
    CHECK(q.next() == InputCommand{}); // and then hands off
    // Command 3 was lost for good: 4 and 5 fly in order.
    q.add(inputs(4, {turn_right(), fire}, 99));
    CHECK(q.seen() == 99);
    CHECK(q.next() == turn_right());
    CHECK(q.ack() == 4);
    q.add(inputs(2, {fire, fire, fire})); // old ones: flown or skipped already
    CHECK(q.next() == fire);
    CHECK(q.ack() == 5);
    CHECK(q.waiting() == 0);
}

TEST_CASE("A player's game far ahead of the host has its oldest commands dropped") {
    static_assert(InputQueue::kMaxWaiting == kMaxInputs, "the steps below fill it exactly");
    InputQueue q;
    const std::vector<InputCommand> eight(kMaxInputs, turn_right());
    q.add(inputs(1, eight)); // 1-8 waiting: full
    CHECK(q.waiting() == 8);
    q.add(inputs(2, eight)); // 9 too: over, so down to the newest two, 8 and 9
    CHECK(q.waiting() == InputQueue::kKeep);
    // The next message repeats the dropped ones: they stay dropped, and only 10 is new.
    q.add(inputs(3, eight));
    CHECK(q.waiting() == InputQueue::kKeep + 1);
    (void)q.next();
    CHECK(q.ack() == 8);
}

TEST_CASE("A player's game seated past the setup's fits still has a plane to fly") {
    Rules r;
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    GameStart g;
    g.fits = r.fits;
    ClientSync c;
    c.start(g, 2, r);
    REQUIRE(c.world().bodies.size() >= 3);
    (void)c.tick(turn_right(), r);
    CHECK(c.drawn_own().outcome != Outcome::Flying); // not until a snapshot says so
}

TEST_CASE("A heavy gun's muzzle flash shows when the time shown reaches the tick it fired") {
    Rules r;
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, r, 1, 0b1u);
    w.flak.guns.resize(2);
    w.flak.guns[0].kind = FlakKind::Heavy;
    GameStart g;
    g.fits = r.fits;
    ClientSync c;
    c.start(g, 0, r);
    c.on_flak(flak_news(w.flak));
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    bool flashed = false;
    for (std::uint32_t t = 90; t <= 130; t += 2) {
        // Gun 0 fired in the tick that made tick 100 (and never again); gun 1 never.
        w.tick = t;
        w.flak.guns[0].since_fired_s = t >= 100 ? static_cast<float>(t - 100) * kTickSeconds : 1e9f;
        const Snapshot s = make_snapshot(w, 0, 0, t > 4 ? t - 4 : 0, ended);
        Snapshot got;
        REQUIRE(decode(encode(s), got));
        c.on_snapshot(got, r);
        for (int k = 0; k < 2; ++k) {
            (void)c.tick({}, r);
            const float since = c.world().flak.guns[0].since_fired_s;
            if (c.shown() < 100) {
                CHECK(since > 1.0f);
            } else {
                CHECK(since == doctest::Approx(static_cast<float>(c.shown() - 100) * kTickSeconds));
                flashed = true;
            }
            CHECK(c.world().flak.guns[1].since_fired_s > 1.0f);
        }
    }
    CHECK(flashed);
}

TEST_CASE("Snapshots go out net.snapshot_hz times a second") {
    int sent = 0;
    for (int t = 0; t < 60; ++t) {
        sent += HostSync::snapshot_tick(t, 30.0f) ? 1 : 0;
    }
    CHECK(sent == 30);
    CHECK(HostSync::snapshot_tick(7, 60.0f));
    CHECK(HostSync::snapshot_tick(0, 0.0f)); // at least once a second
}

TEST_CASE("Your plane flies ahead exactly as the host will fly it") {
    Pair p;
    const auto fixed = [](bool up) { return up ? 4 : 5; }; // about 150 ms there and back
    const auto none = [](bool) { return false; };
    for (int t = 0; t < 120; ++t) {
        p.tick(script(t), host_script(t), fixed, none);
    }
    // After the first snapshots, nothing more needs correcting, turning, climbing or firing.
    const int settled = p.player.corrections();
    for (int t = 120; t < 900; ++t) {
        p.tick(script(t), host_script(t), fixed, none);
    }
    CHECK(p.player.corrections() == settled);
    CHECK(p.player.drawn_own() == p.player.world().bodies[1]); // no correction being eased in
    // Each command: the same plane after it here and on the host, bit for bit, and the same
    // rounds of its own in the air.
    int compared = 0;
    for (const auto& [seq, body] : p.host_flew) {
        if (seq < 200) {
            continue;
        }
        REQUIRE(p.player_flew.count(seq) == 1);
        CHECK(p.player_flew[seq] == body);
        CHECK(p.player_own_rounds[seq] == p.host_own_rounds[seq]);
        ++compared;
    }
    CHECK(compared > 600);
    CHECK(p.player_own_rounds.rbegin()->second > 0);
    // And it's really flying: well away from where it started.
    CHECK(std::hypot(p.w.bodies[1].x - p.host_flew.begin()->second.x,
                     p.w.bodies[1].y - p.host_flew.begin()->second.y) > 500.0f);
}

TEST_CASE("The others are shown a little behind, where the host had them, and their rounds too") {
    Pair p;
    const auto fixed = [](bool up) { return up ? 4 : 5; };
    const auto none = [](bool) { return false; };
    int checked = 0;
    int rounds_checked = 0;
    for (int t = 0; t < 600; ++t) {
        p.tick(script(t), host_script(t), fixed, none);
        if (t < 60) {
            continue;
        }
        // kBehindTicks behind the newest snapshot, give or take one.
        const std::uint32_t behind = p.player.newest() - p.player.shown();
        CHECK(behind >= ClientSync::kBehindTicks - 1);
        CHECK(behind <= ClientSync::kBehindTicks + 1);
        // The host's plane where the host had it then: exactly on a snapshot's tick, and on the
        // line between two in between.
        const Body& seen = p.player.world().bodies[0];
        const Body& was = p.host_seat0.at(p.player.shown());
        CHECK(std::abs(seen.x - was.x) < 0.05f);
        CHECK(std::abs(seen.y - was.y) < 0.05f);
        CHECK(std::abs(seen.z - was.z) < 0.05f);
        ++checked;
        // Its rounds: each where one of the host's was then.
        const auto& host_rounds = p.host_rounds0[p.player.shown()];
        for (const Round& r : p.player.world().rounds) {
            if (r.owner != 0) {
                continue;
            }
            const bool there =
                std::any_of(host_rounds.begin(), host_rounds.end(), [&](const Round& h) {
                    return std::abs(h.x - r.x) < 0.01f && std::abs(h.y - r.y) < 0.01f &&
                           std::abs(h.z - r.z) < 0.01f;
                });
            CHECK(there);
            ++rounds_checked;
        }
    }
    CHECK(checked > 500);
    CHECK(rounds_checked > 1000);
}

TEST_CASE("With jitter, the others' rounds stay where the host had them") {
    Pair p;
    std::uint32_t seed = 777;
    const auto jitter = [&seed](bool) {
        seed = seed * 1664525u + 1013904223u;
        return 3 + static_cast<int>((seed >> 8u) % 6);
    };
    const auto none = [](bool) { return false; };
    int rounds_checked = 0;
    for (int t = 0; t < 600; ++t) {
        p.tick(script(t), host_script(t), jitter, none);
        if (t < 60) {
            continue;
        }
        const auto& host_rounds = p.host_rounds0[p.player.shown()];
        for (const Round& r : p.player.world().rounds) {
            if (r.owner != 0) {
                continue;
            }
            const bool there =
                std::any_of(host_rounds.begin(), host_rounds.end(), [&](const Round& h) {
                    return std::abs(h.x - r.x) < 0.05f && std::abs(h.y - r.y) < 0.05f &&
                           std::abs(h.z - r.z) < 0.05f;
                });
            CHECK(there);
            ++rounds_checked;
        }
    }
    CHECK(rounds_checked > 1000);
}

TEST_CASE("Through losses and jitter your plane stays close, and settles when they stop") {
    Pair p;
    std::uint32_t seed = 12345;
    const auto rnd = [&seed] {
        seed = seed * 1664525u + 1013904223u;
        return seed >> 8u;
    };
    const auto jitter = [&](bool) { return 3 + static_cast<int>(rnd() % 6); };
    const auto lossy = [&](bool) { return rnd() % 4 == 0; }; // a quarter of everything lost
    float worst = 0.0f;
    for (int t = 0; t < 900; ++t) {
        p.tick(script(t), host_script(t), jitter, lossy);
        if (t > 120) {
            // Where you're drawn against where the host flies you, a command for a command.
            const std::uint32_t seq = p.player.sequence();
            const auto host = p.host_flew.find(seq - 10);
            const auto mine = p.player_flew.find(seq - 10);
            if (host != p.host_flew.end() && mine != p.player_flew.end()) {
                worst = std::max(worst, std::hypot(host->second.x - mine->second.x,
                                                   host->second.y - mine->second.y));
            }
        }
    }
    MESSAGE("worst gap with losses: ", worst, " u; corrections: ", p.player.corrections());
    CHECK(worst < ClientSync::kEaseUnderU);
    // The network clears up: corrections stop, and your plane is where the host has it.
    const auto fixed = [](bool up) { return up ? 4 : 5; };
    const auto none = [](bool) { return false; };
    for (int t = 900; t < 1020; ++t) {
        p.tick(script(t), host_script(t), fixed, none);
    }
    const int settled = p.player.corrections();
    for (int t = 1020; t < 1200; ++t) {
        p.tick(script(t), host_script(t), fixed, none);
    }
    CHECK(p.player.corrections() == settled);
    const std::uint32_t last = p.host_flew.rbegin()->first;
    CHECK(p.player_flew[last] == p.host_flew[last]);
}

TEST_CASE("A tick's events reach the player's game once, as the time shown reaches that tick") {
    Pair p;
    const auto fixed = [](bool up) { return up ? 4 : 5; };
    const auto none = [](bool) { return false; };
    for (int t = 0; t < 60; ++t) {
        p.tick({}, {}, fixed, none);
    }
    const std::uint32_t at = p.player.newest() + 3;
    p.player.on_events(TickEvents{at, {Event{EventKind::EnemyDown, 9, 0}}});
    int seen = 0;
    for (int t = 0; t < 30; ++t) {
        p.tick({}, {}, fixed, none);
        for (const Event& e : p.player.world().events) {
            if (e.kind == EventKind::EnemyDown && e.who == 9) {
                ++seen;
                CHECK(p.player.shown() >= at);
                CHECK(p.player.shown() <= at + 1);
            }
        }
    }
    CHECK(seen == 1);
}

TEST_CASE("The kill feed's rows are the same in a player's game as on the host (#469)") {
    Pair p;
    const auto spawn = [&p](PlaneId type, float dx) {
        const int body = static_cast<int>(p.w.bodies.size());
        const Body& me = p.w.bodies.front();
        spawn_fighter(p.w, p.host_rules, type, Style::Turn, Skill{}, me.x + dx, me.y + 3000.0f,
                      me.z, 0.0f);
        p.w.pilots.back().hold_fire = true;
        return static_cast<std::size_t>(body);
    };
    const std::size_t a = spawn(PlaneId::Bf109G6, -2000.0f);
    const std::size_t b = spawn(PlaneId::Bf110C, 0.0f);
    const std::size_t c = spawn(PlaneId::Fw190A8, 2000.0f);
    const std::vector<std::string> names{"SWOOSH", "OSPREY"};
    const auto fall = [&p](std::size_t body, Fall how) {
        p.w.bodies[body].damage.going_down = true;
        p.w.bodies[body].damage.fall = how;
    };
    const auto credit = [&p](std::size_t body, int seat) {
        for (Pilot& q : p.w.pilots) {
            if (q.body == static_cast<int>(body)) {
                q.hurt = true;
                q.damage_by[static_cast<std::size_t>(seat)] = 50.0f;
            }
        }
    };
    std::vector<FeedRow> host;   // as seat 1 should see them
    std::vector<FeedRow> player; // as their game does
    for (int t = 0; t < 400; ++t) {
        if (t == 60) {
            credit(a, 0); // the host's
            fall(a, Fall::Wing);
        } else if (t == 90) {
            credit(b, 1); // the player's own, of a twin
            fall(b, Fall::Engine);
        } else if (t == 91) {
            fall(c, Fall::Tail); // nobody's
        } else if (t == 150) {
            p.w.seats[0].last_hit = static_cast<int>(c); // the host's plane, by one already down
            fall(0, Fall::Pilot);
        }
        p.tick({}, {}, [t](bool) { return 2 + t % 5; }, [t](bool) { return t % 7 == 0; });
        for (const Event& e : p.w.events) {
            if (const auto l = loss_of(e)) {
                host.push_back(feed_row(*l, p.w, 1, names));
            }
        }
        for (const Event& e : p.player.world().events) {
            if (const auto l = loss_of(e)) {
                player.push_back(feed_row(*l, p.player.world(), 1, names));
            }
        }
    }
    REQUIRE(host.size() == 4);
    CHECK(player == host);
    CHECK(player[0].by == FeedPlane{"SWOOSH", FeedSide::Teammate, PlaneId::P12E, std::nullopt});
    CHECK(player[0].lost.plane == PlaneId::Bf109G6);
    CHECK(player[1].by.side == FeedSide::You);
    CHECK(feed_words(*player[1].lost.lost, player[1].lost.plane) == "ENGINES");
    CHECK(player[2].kind == FeedKind::Crash);
    CHECK(player[3].by.side == FeedSide::Enemy);
    CHECK(player[3].lost.name == "SWOOSH");
}

TEST_CASE("Your own guns are heard as your plane fires them, through late snapshots (#408)") {
    Pair p;
    const auto fixed = [](bool up) { return up ? 4 : 5; };
    GunListen listen;
    const SoundParams sound;
    Listener you;
    you.you = 1;
    you.eye = 1;
    std::array<int, kMaxGunSlots> heard{};
    std::array<int, kMaxGunSlots> first{};
    bool flying = false;
    std::uint32_t was = 0;
    int stood = 0;  // ticks the others stood still while you fired
    int caught = 0; // and moved on two
    for (int t = 0; t < 420; ++t) {
        InputCommand mine;
        mine.guns = t % 60 < 45;
        // Snapshots lost: a long gap (the time shown then jumps), then short ones (it stands
        // still, then catches up two ticks at a time).
        const auto lost = [t](bool up) {
            return !up && ((t >= 120 && t < 160) || (t >= 180 && t % 40 < 10));
        };
        p.tick(mine, InputCommand{}, fixed, lost);
        const std::uint32_t shown = p.player.shown();
        stood += flying && mine.guns && shown == was ? 1 : 0;
        caught += flying && shown == was + 2 ? 1 : 0;
        was = shown;
        const std::vector<Body>& bodies = p.player.world().bodies;
        std::vector<GunVoiceAction> out;
        listen.plan(bodies, p.player_rules, you, sound,
                    GunClocks::client(p.player.sequence(), p.player.newest(), shown), true, out);
        const Loadout& mine_now = bodies[1].loadout;
        if (!flying && bodies[1].outcome == Outcome::Flying) {
            flying = true; // in the air: counted from here
            for (std::size_t s = 0; s < first.size(); ++s) {
                first[s] = mine_now.guns[s].fired;
            }
        }
        for (const GunVoiceAction& a : out) {
            for (std::size_t s = 0; s < heard.size() && a.kind == GunVoiceAction::Kind::Fire; ++s) {
                heard[s] += a.rounds[s];
                CHECK(a.rounds[s] <= 1); // never a burst
            }
        }
        for (std::size_t s = 0; s < heard.size(); ++s) {
            REQUIRE(heard[s] == mine_now.guns[s].fired - first[s]); // each round, as it's fired
        }
    }
    CHECK(flying);
    CHECK(p.player.corrections() == 0);
    CHECK(stood > 10);
    CHECK(caught > 5);
    CHECK(heard[0] > 40);
}

TEST_CASE("Another player's guns are heard in a player's game as the host has them fired, every "
          "round once, late snapshots and lost ones or not (#408)") {
    for (const int loss : {0, 1, 2}) {
        CAPTURE(loss);
        Pair p;
        const auto delay = [&](bool up) { return up ? 4 : loss == 2 && p.now % 14 < 7 ? 9 : 5; };
        // Every third snapshot lost: each round goes in two.
        int sent = 0;
        const auto lost = [&](bool up) { return !up && loss == 1 && ++sent % 3 == 0; };
        OtherGuns others;
        const SoundParams sound;
        Listener you;
        you.you = 1;
        you.eye = 1;
        you.view_w = 640.0f;
        std::array<int, kMaxGunSlots> heard{};
        int most = 0;
        int starts = 0;
        for (int t = 0; t < 420; ++t) {
            InputCommand host_own;
            host_own.guns = t >= 60 && t < 360 && t % 80 < 50;
            p.tick(InputCommand{}, host_own, delay, lost);
            const World& w = p.player.world();
            std::vector<GunVoiceAction> out;
            others.plan(GunScene{w.bodies, w.bodies, w.rounds}, p.player_rules, you, sound,
                        GunClocks::client(p.player.sequence(), p.player.newest(), p.player.shown()),
                        true, 8, false, out);
            // The snapshots bring no other plane's counts: only its rounds.
            REQUIRE(w.bodies[0].loadout.guns[0].fired == 0);
            for (const GunVoiceAction& a : out) {
                CHECK(a.body == 0);
                starts += a.kind == GunVoiceAction::Kind::Start ? 1 : 0;
                for (std::size_t s = 0; s < heard.size() && a.kind == GunVoiceAction::Kind::Fire;
                     ++s) {
                    heard[s] += a.rounds[s];
                    most = std::max(most, a.rounds[s]);
                }
            }
        }
        // Every one the host's plane fired.
        for (std::size_t s = 0; s < heard.size(); ++s) {
            CHECK(heard[s] == p.w.bodies[0].loadout.guns[s].fired);
        }
        CHECK(heard[0] > 50);
        CHECK(most <= 3); // a snapshot or two's worth at once
        CHECK(starts == 1);
    }
}

TEST_CASE("Your plane crashes on the ground with a correction still being eased in (#409)") {
    // Drawn above the ground on the tick it hit, it would leave no crash site and make no sound.
    Rules r;
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    int crashes = 0;
    for (int h = 1; h <= 16; ++h) { // how high the host has it, half a u at a time
        CAPTURE(h);
        World w;
        start_seats(w, r, 1, 0b1u);
        GameStart g;
        g.fits = r.fits;
        ClientSync c;
        c.start(g, 0, r);
        const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
        Body& own = w.bodies[0];
        own.pitch_deg = -60.0f;
        own.speed_u_s = 200.0f;
        own.z = 30.0f;
        w.tick = 100;
        c.on_snapshot(make_snapshot(w, 0, 0, 0, ended), r);
        const Inputs in = c.tick({}, r);
        // The host has it lower than it was flown here: a small correction, eased in.
        own = c.world().bodies[0];
        own.z = 0.5f * static_cast<float>(h);
        w.tick = 102;
        c.on_snapshot(make_snapshot(w, 0, in.first, 0, ended), r);
        Body before = c.drawn_own();
        REQUIRE(before.z > own.z + 1.0f); // still drawn up there
        for (int t = 0; t < 120 && before.outcome == Outcome::Flying; ++t) {
            (void)c.tick({}, r);
            const Body after = c.drawn_own();
            if (after.outcome != Outcome::Flying) {
                CHECK(hit_the_ground(before, after));
                ++crashes;
            }
            before = after;
        }
    }
    CHECK(crashes == 16);
}

TEST_CASE("Older snapshots, and one for another seat, change nothing") {
    Rules r;
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, r, 2, 0b11u);
    GameStart g;
    g.fits = r.fits;
    ClientSync c;
    c.start(g, 1, r);
    w.tick = 100;
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    c.on_snapshot(make_snapshot(w, 1, 0, 0, ended), r);
    CHECK(c.newest() == 100);
    w.tick = 98;
    w.bodies[0].x += 500.0f;
    c.on_snapshot(make_snapshot(w, 1, 0, 0, ended), r);
    CHECK(c.newest() == 100);
    w.tick = 102;
    c.on_snapshot(make_snapshot(w, 0, 0, 0, ended), r); // seat 0's
    CHECK(c.newest() == 100);
}

TEST_CASE("The host's game rules stay in the player's game through its snapshots") {
    Rules r;
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, r, 2, 0b11u);
    w.match.rules.sos = SosRule::Disabled;
    w.match.rules.player_aim = PlayerAim::Tight;
    w.match.rules.cooldown_s = 90;
    GameStart g;
    g.fits = r.fits;
    g.rules = w.match.rules;
    ClientSync c;
    c.start(g, 1, r);
    CHECK(c.world().match.rules == g.rules);
    w.tick = 100;
    w.match.over = true; // the snapshot's own match news still comes through
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    c.on_snapshot(make_snapshot(w, 1, 0, 0, ended), r);
    REQUIRE(c.newest() == 100);
    CHECK(c.world().match.rules == g.rules); // a snapshot doesn't carry them (#361)
    CHECK(c.world().match.over);
}

TEST_CASE("The host sends the flak when a gun changes, and the player's game shows it") {
    Rules r;
    World w;
    w.flak.nation = Nation::Germany;
    w.flak.guns.resize(2);
    w.flak.guns[1].x = 300.0f;
    HostSync h(1);
    const auto first = h.flak(w);
    REQUIRE(first);
    CHECK_FALSE(h.flak(w)); // nothing new
    w.flak.guns[0].wait_s = 2.0f;
    CHECK_FALSE(h.flak(w)); // nothing anyone sees
    w.flak.guns[0].alive = false;
    ++w.flak.destroyed;
    const auto second = h.flak(w);
    REQUIRE(second);
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    GameStart g;
    g.fits = r.fits;
    ClientSync c;
    c.start(g, 0, r);
    c.on_flak(*second);
    REQUIRE(c.world().flak.guns.size() == 2);
    CHECK_FALSE(c.world().flak.guns[0].alive);
    CHECK(c.world().flak.guns[1].x == 300.0f);
    CHECK(c.world().flak.destroyed == 1);
}

TEST_CASE("A full game's snapshots: eight players firing into a wave") {
    Rules r;
    for (int s = 0; s < 8; ++s) {
        r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, 8, 0xffu);
    w.waves = start_waves(r, Nation::Germany, 3);
    w.waves.timer_s = 0.0f;
    HostSync host(8);
    std::size_t biggest = 0;
    std::size_t total = 0;
    int sent = 0;
    std::size_t most_planes = 0;
    for (int t = 0; t < 60 * 30; ++t) {
        std::vector<InputCommand> cmds(8);
        for (std::size_t s = 0; s < cmds.size(); ++s) {
            cmds[s].guns = (t / 40 + static_cast<int>(s)) % 3 != 0;
            cmds[s].turn = static_cast<std::int8_t>((t / 90 + static_cast<int>(s)) % 3 * 40 - 40);
        }
        step(w, cmds, r);
        host.stepped(w);
        most_planes = std::max(most_planes, w.bodies.size());
        if (HostSync::snapshot_tick(w.tick, 30.0f)) {
            // The player has every snapshot so far (they say so with each tick's Inputs).
            host.inputs(1, Inputs{static_cast<std::uint32_t>(t + 1),
                                  {InputCommand{}},
                                  static_cast<std::uint32_t>(w.tick) - 2});
            const std::size_t bytes = encode(host.snapshot(w, 1)).size();
            biggest = std::max(biggest, bytes);
            total += bytes;
            ++sent;
        }
    }
    MESSAGE("8 players, up to ", most_planes, " planes: snapshots average ", total / sent,
            " bytes, biggest ", biggest, " (", total * 8 / 30 / 1000, " kbit/s to each player)");
    CHECK(biggest < 16384);
}

TEST_CASE("Aiming, a player's game has the others where they are at its own plane's time (#391)") {
    Rules r;
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, r, 2, 0b11u);
    // An enemy flying north-east at 100 u/s, level.
    Body e = new_plane(r, PlaneId::He51B, w.bodies[1].x + 300.0f, w.bodies[1].y + 300.0f, 45.0f);
    e.z = w.bodies[1].z;
    e.speed_u_s = 100.0f;
    w.pilots.push_back(new_pilot(2, Style::Turn, Skill{}, w.rng));
    w.bodies.push_back(e);
    GameStart g;
    g.fits = r.fits;
    ClientSync c;
    c.start(g, 1, r);
    for (int t = 0; t < 10; ++t) {
        static_cast<void>(c.tick(InputCommand{}, r)); // your commands 1 to 10
    }
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    w.tick = 100;
    c.on_snapshot(make_snapshot(w, 1, 3, 0, ended), r);
    // Two ticks on it has turned a degree right, and your teammate is going down.
    w.tick = 102;
    Body& enemy = w.bodies[2];
    enemy.heading_deg = 46.0f;
    enemy.x += 2.0f;
    enemy.y += 2.0f;
    w.bodies[0].damage.going_down = true;
    c.on_snapshot(make_snapshot(w, 1, 4, 0, ended), r);
    REQUIRE(c.ahead() == 6); // commands 5 to 10 not flown by the host yet

    const World aimed = c.aim_world(r);
    REQUIRE(aimed.bodies.size() == 3);
    CHECK(aimed.bodies[1] == c.world().bodies[1]); // your plane: as flown here
    // Out of the fight in the newest snapshot: as that has it (not as shown, still flying), so
    // nothing aims at it any more.
    CHECK(aimed.bodies[0].damage.going_down);
    CHECK(aimed.bodies[0].x == doctest::Approx(w.bodies[0].x));
    CHECK(aimed.bodies[0].y == doctest::Approx(w.bodies[0].y));
    CHECK_FALSE(aim_at(aimed, r, 1, 0).locked);
    // The enemy: six ticks on from tick 102, still turning half a degree a tick.
    const Body& ahead = aimed.bodies[2];
    CHECK(ahead.heading_deg == doctest::Approx(49.0f).epsilon(0.001));
    const float flown = std::hypot(ahead.x - enemy.x, ahead.y - enemy.y);
    CHECK(flown == doctest::Approx(100.0f * 6.0f / 60.0f).epsilon(0.01));
    const float way = std::atan2(ahead.x - enemy.x, ahead.y - enemy.y) * 180.0f / 3.14159265f;
    CHECK(way == doctest::Approx(47.75f).epsilon(0.01)); // the turn's middle
    CHECK(ahead.z == doctest::Approx(enemy.z));

    // Far ahead (no snapshots for a while), it flies on no more than kAimAheadTicks.
    for (int t = 0; t < 60; ++t) {
        static_cast<void>(c.tick(InputCommand{}, r));
    }
    const World later = c.aim_world(r);
    const Body& capped = later.bodies[2];
    CHECK(capped.heading_deg ==
          doctest::Approx(46.0f + 0.5f * static_cast<float>(ClientSync::kAimAheadTicks))
              .epsilon(0.001));
    CHECK(std::hypot(capped.x - enemy.x, capped.y - enemy.y) <=
          100.0f * static_cast<float>(ClientSync::kAimAheadTicks) / 60.0f + 0.01f);
}

namespace {

// Hard auto-targeting flown from a player's game on an enemy fighter that turns away, the network
// `up` and `down` ticks slow: how far off the plane's nose the host has the aim point, on average,
// and on how many ticks the host would have had a round fired then hit (#391).
struct Chase {
    float mean_off_deg = 0.0f;
    int would_hit = 0;
    int ticks = 0;
};

Chase chase(int up, int down, std::uint64_t seed) {
    Pair p;
    p.w.rng = Rng(seed); // the enemy's own dice: how it dodges about
    const auto delay = [up, down](bool going_up) { return going_up ? up : down; };
    const auto none = [](bool) { return false; };
    InputCommand open;
    open.throttle = static_cast<std::int8_t>(kAxisFull);
    for (int t = 0; t < 240; ++t) {
        p.tick(open, InputCommand{}, delay, none);
    }
    // 250 u ahead of seat 1, 4 degrees off its nose, its way and speed.
    const Body& me = p.w.bodies[1];
    const float off = (me.heading_deg + 4.0f) * 3.14159265f / 180.0f;
    Body e = new_plane(p.host_rules, PlaneId::He51B, me.x + std::sin(off) * 250.0f,
                       me.y + std::cos(off) * 250.0f, me.heading_deg);
    e.z = me.z;
    e.speed_u_s = me.speed_u_s;
    const int enemy = static_cast<int>(p.w.bodies.size());
    p.w.pilots.push_back(new_pilot(enemy, Style::Turn, Skill{}, p.w.rng));
    p.w.bodies.push_back(e);

    TargetLock lock;
    AssistState steering;
    Chase out;
    float off_sum = 0.0f;
    for (int t = 0; t < 360; ++t) {
        const World aimed = p.player.aim_world(p.player_rules);
        update_lock(lock, aimed, 1, false, false);
        const InputCommand cmd = assist(steering, aimed, p.player_rules, 1, lock.body,
                                        AutoTargeting::Hard, InputCommand{});
        p.tick(cmd, InputCommand{}, delay, none);
        const AimSolution truth = aim_at(p.w, p.host_rules, 1, enemy);
        if (t >= 30 && truth.locked) {
            off_sum += std::abs(truth.turn_deg);
            out.would_hit += truth.on_target ? 1 : 0;
            ++out.ticks;
        }
    }
    out.mean_off_deg = out.ticks > 0 ? off_sum / static_cast<float>(out.ticks) : 180.0f;
    return out;
}

} // namespace

TEST_CASE("A player's auto-targeting lines up on a turning enemy where the host has it (#391)") {
    // Aiming at the others as shown, it never lined up: 13 degrees off on a LAN and no hits at
    // all, 22 degrees off at about 150 ms.
    for (const auto& [up, down] :
         {std::pair{0, 0}, std::pair{2, 2}, std::pair{4, 5}, std::pair{9, 9}}) {
        CAPTURE(up);
        CAPTURE(down);
        // Four enemies' dice: one alone can dodge about more than most.
        Chase c;
        for (std::uint64_t seed = 1; seed <= 4; ++seed) {
            const Chase one = chase(up, down, seed);
            REQUIRE(one.ticks > 300); // locked throughout
            c.mean_off_deg += one.mean_off_deg / 4.0f;
            c.would_hit += one.would_hit;
            c.ticks += one.ticks;
        }
        MESSAGE("delay ", up, "/", down, ": ", c.mean_off_deg, " degrees off, ", c.would_hit,
                " of ", c.ticks, " ticks would hit");
        // Up to about 150 ms there and back it's a few degrees off and on target most ticks; at
        // 300 ms (9/9) it's further behind, but still often on.
        const bool slow = up + down > 10;
        CHECK(c.mean_off_deg < (slow ? 8.0f : 6.0f));
        CHECK(c.would_hit > c.ticks / (slow ? 3 : 2));
    }
}
