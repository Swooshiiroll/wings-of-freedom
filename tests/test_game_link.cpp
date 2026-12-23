#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <string>
#include <thread>
#include <vector>

#include "core/bot_ai.hpp"
#include "core/seats.hpp"
#include "core/tuning.hpp"
#include "core/world.hpp"
#include "net/crypto.hpp"
#include "net/game_link.hpp"

#include <doctest/doctest.h>

using namespace wof;
using namespace wof::net;

// A multiplayer game on this machine's loopback: a host stepping its world and a player's game
// joining it (design/multiplayer.md, The network; #338).

namespace {

struct Net {
    Net() { REQUIRE(startup()); }
    ~Net() { shutdown(); }
};

Player player(std::string name, std::uint8_t seed) {
    std::array<std::uint8_t, 32> s{};
    s.fill(seed);
    return Player{std::move(name), key_pair(s)};
}

// A host's game of `seats` seats, the host alone in seat 0, all in P-12Es.
struct HostGame {
    Rules rules;
    World w;
    HostLink link;
    GameStart start;

    explicit HostGame(int seats) {
        for (int s = 0; s < seats; ++s) {
            rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
        }
        start_seats(w, rules, seats, 0b1u);
        start.seed = 99;
        start.fits = rules.fits;
        HostOptions o;
        o.port = 0;
        o.version = "0.1.1";
        o.name = "KESTREL";
        o.tuning = to_tuning(Tuning{});
        REQUIRE(link.open(o, start));
    }

    void tick(const InputCommand& own = {}) {
        link.service(w, rules);
        step(w, link.commands(own), rules);
        link.stepped(w, 30.0f);
    }
};

// A player's game: what the game does with the host's news.
struct PlayerGame {
    Rules rules;
    JoinLink link;
    std::vector<JoinNews> news;
    bool leave_hangar = true; // a late joiner out of the Hangar at once

    void service() {
        for (JoinNews& n : link.service(rules)) {
            if (n.kind == JoinNews::Kind::Welcomed) {
                Tuning t;
                std::string errors;
                REQUIRE(from_tuning(n.tuning, t, errors));
                rules = t.rules;
            } else if (n.kind == JoinNews::Kind::Started) {
                add_fits(rules, n.start);
                link.start(n.start, rules);
                // A late joiner goes to the Hangar first (#338, PR 6b): this one leaves it at
                // once. (The lobby's start has nobody in it: the request is nothing then.)
                if (leave_hangar) {
                    link.request(Request::HangarDone);
                }
            }
            news.push_back(std::move(n));
        }
    }
};

// Both, a tick each, for up to `seconds` of real time or until `done`.
template <typename Done>
void play(HostGame& h, PlayerGame& p, const InputCommand& mine, Done done, double seconds = 5.0) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (!done() && std::chrono::steady_clock::now() < end) {
        h.tick();
        p.service();
        p.link.tick(mine, p.rules);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

// A host's game opened in its lobby (design/multiplayer.md, The lobby): the battle starts when the
// game says so.
struct LobbyHost {
    int seats;
    Rules rules;
    World w;
    HostLink link;

    explicit LobbyHost(int n) : seats(n) {
        LobbySettings s;
        s.max_players = n;
        HostOptions o;
        o.port = 0;
        o.version = "0.1.1";
        o.name = "KESTREL";
        o.tuning = to_tuning(Tuning{});
        REQUIRE(link.open(o, open_lobby(s, "KESTREL", PlaneId::P12E)));
    }

    // A frame: the network, the lobby, and a tick of the battle when there is one.
    void frame() {
        link.service(w, rules);
        link.lobby_frame(1.0f / 60.0f);
        if (link.in_game()) {
            step(w, link.commands({}), rules);
            link.stepped(w, 30.0f);
        }
    }

    // The battle, for everyone in the lobby.
    void start() {
        rules = Rules{};
        for (int s = 0; s < seats; ++s) {
            rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
        }
        w = World{};
        start_seats(w, rules, seats, lobby_taken(link.lobby()));
        GameStart g;
        g.seed = 77;
        g.fits = rules.fits;
        link.start(w, g);
    }
};

template <typename Done> void run(LobbyHost& h, PlayerGame& p, Done done, double seconds = 5.0) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (!done() && std::chrono::steady_clock::now() < end) {
        h.frame();
        p.service();
        p.link.tick({}, p.rules);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

bool heard(const PlayerGame& p, JoinNews::Kind kind) {
    return std::any_of(p.news.begin(), p.news.end(),
                       [kind](const JoinNews& n) { return n.kind == kind; });
}

} // namespace

TEST_CASE("Players meet in the lobby, Ready up, fly the battle, and come back to the lobby") {
    Net net;
    LobbyHost h(3);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    // In the lobby: both listed, nobody Ready, no battle.
    run(h, p, [&] { return p.link.has_lobby() && lobby_count(p.link.lobby()) == 2; });
    REQUIRE(p.link.has_lobby());
    CHECK(p.link.in());
    CHECK_FALSE(p.link.playing());
    CHECK_FALSE(p.link.lobby().in_game);
    REQUIRE(p.link.lobby().seats.size() == 3);
    CHECK(p.link.lobby().seats[0].name == "KESTREL");
    CHECK(p.link.lobby().seats[1].name == "WREN");
    CHECK_FALSE(heard(p, JoinNews::Kind::Started));
    // WREN is Ready; the host sees it, and everyone sees it.
    p.link.request(Request::Ready);
    run(h, p, [&] { return p.link.lobby().seats[1].ready; });
    CHECK(h.link.lobby().seats[1].ready);
    CHECK_FALSE(lobby_all_ready(h.link.lobby()));
    // The host too: the countdown runs, and everyone sees it.
    lobby_ready(h.link.lobby(), 0, true);
    CHECK_FALSE(lobby_tick(h.link.lobby(), 1.0f, 10.0f));
    run(h, p, [&] { return p.link.lobby().countdown_s > 0.0f; });
    CHECK(p.link.lobby().countdown_s == doctest::Approx(9.0f));
    // It ran out: the battle starts for both, in formation.
    h.start();
    run(h, p, [&] { return p.link.playing() && p.link.sync().newest() > 30; });
    REQUIRE(p.link.playing());
    CHECK(p.link.seat() == 1);
    CHECK(h.w.seats[1].state == SeatState::Flying);
    CHECK(p.link.lobby().in_game);
    // Ready means nothing in a battle.
    p.link.request(Request::NotReady);
    // Over: back to the lobby, nobody Ready, and the player told.
    h.link.end();
    run(h, p, [&] { return heard(p, JoinNews::Kind::Ended); });
    CHECK(heard(p, JoinNews::Kind::Ended));
    CHECK_FALSE(p.link.playing());
    CHECK(p.link.in());
    CHECK_FALSE(p.link.lobby().in_game);
    CHECK_FALSE(p.link.lobby().seats[1].ready);
    CHECK_FALSE(h.link.lobby().seats[0].ready);
    // And again: a second battle, from its start.
    p.news.clear();
    p.link.request(Request::Ready);
    run(h, p, [&] { return h.link.lobby().seats[1].ready; });
    lobby_ready(h.link.lobby(), 0, true);
    h.start();
    run(h, p, [&] { return p.link.playing() && p.link.sync().newest() > 30; });
    REQUIRE(p.link.playing());
    CHECK(p.link.world().tick < 600); // this battle's, not the last one's
}

TEST_CASE("BANKED's figures reach a player as they join, and again when they change (#380)") {
    Net net;
    LobbyHost h(3);
    Banked figures{{1450, -1, -1}, -1};
    h.link.bank(figures); // sent to nobody: nobody's in yet
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    CHECK(p.link.banked() == Banked{}); // none heard yet
    // The game banks the figures every frame: unchanged, they still go to the newcomer.
    const auto until_heard = [&] {
        run(h, p, [&] {
            h.link.bank(figures);
            return p.link.banked() == figures;
        });
        CHECK(p.link.banked() == figures);
    };
    until_heard();
    // WREN's save found: their figure.
    figures.seats[1] = 600;
    until_heard();
    // Banks Shared: nobody's own, the vault alone.
    figures = Banked{{-1, -1, -1}, 3200};
    until_heard();
    // A pilot who left in the air: their name, for the players' games whose roster has cleared it.
    figures.left = {"", "", "OSPREY"};
    until_heard();
}

TEST_CASE("A bot in the lobby: a player sees it marked, joins past it, and flies with it") {
    // (#361 step 3; design/bots_and_rules.md, Bots.)
    Net net;
    LobbyHost h(3);
    REQUIRE(h.link.add_bot(1, "ROBIN", PlaneId::P12E, BotSetup{}));
    CHECK_FALSE(h.link.add_bot(1, "SWIFT", PlaneId::P12E, BotSetup{})); // a bot's already
    CHECK_FALSE(h.link.add_bot(0, "SWIFT", PlaneId::P12E, BotSetup{})); // the host's
    CHECK(h.link.names()[1] == "ROBIN");
    CHECK(h.link.bots() == 0b10u);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p, [&] { return p.link.has_lobby() && lobby_count(p.link.lobby()) == 3; });
    REQUIRE(p.link.has_lobby());
    CHECK(p.link.seat() == 2); // never the bot's seat
    REQUIRE(p.link.lobby().seats.size() == 3);
    CHECK(p.link.lobby().seats[1].bot);
    CHECK(p.link.lobby().seats[1].ready);
    CHECK(p.link.lobby().seats[1].name == "ROBIN");
    CHECK_FALSE(p.link.lobby().seats[2].bot);
    run(h, p, [&] { return p.link.names().size() == 3 && p.link.names()[1] == "ROBIN"; });
    CHECK(p.link.bots() == 0b10u); // the roster says so: no JOINED news for it
    // Renamed (a player came in with its name): everyone's roster has the new one.
    h.link.rename_bot(1, "SWIFT");
    CHECK(h.link.lobby().seats[1].name == "SWIFT");
    run(h, p, [&] { return p.link.names()[1] == "SWIFT"; });
    CHECK(p.link.names()[1] == "SWIFT");
    // The battle: the bot's seat flies, and the player's world has its mark.
    h.start();
    seat_bot(h.w, h.rules, 1, BotSetup{});
    run(h, p, [&] { return p.link.playing() && p.link.sync().newest() > 30; });
    REQUIRE(p.link.playing());
    CHECK(h.w.seats[1].state == SeatState::Flying);
    REQUIRE(p.link.world().seats.size() == 3);
    CHECK(p.link.world().seats[1].bot);
    CHECK_FALSE(p.link.world().seats[2].bot);
    // In a battle it stays: changed or taken out only in the lobby (owner).
    CHECK_FALSE(h.link.remove_bot(1));
    CHECK_FALSE(h.link.change_bot(1, BotSetup{BotBehaviour::Hunter}, PlaneId::P12E));
    // Back in the lobby, it's taken out: the seat is free, for everyone.
    h.link.end();
    CHECK(h.link.lobby().seats[1].ready); // (still Ready after the battle)
    CHECK(h.link.remove_bot(1));
    CHECK(h.link.bots() == 0u);
    CHECK(h.link.names()[1].empty());
    CHECK_FALSE(h.link.remove_bot(1));
    run(h, p, [&] { return p.link.names()[1].empty() && !p.link.lobby().seats[1].taken; });
    CHECK(p.link.bots() == 0u);
    CHECK_FALSE(p.link.lobby().seats[1].taken);
}

TEST_CASE("A full lobby: a joiner takes the bot's seat, and it's back when they leave") {
    // (#361 step 3C; owner: in the lobby too.)
    Net net;
    LobbyHost h(2);
    REQUIRE(h.link.add_bot(1, "ROBIN", PlaneId::P12E, BotSetup{BotBehaviour::Hunter}));
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p, [&] { return p.link.has_lobby() && h.link.names()[1] == "WREN"; });
    REQUIRE(h.link.names()[1] == "WREN");
    CHECK(p.link.seat() == 1); // the bot's, the only one
    CHECK(h.link.benched(1));
    CHECK(h.link.bots() == 0u);
    CHECK_FALSE(h.link.lobby().seats[1].bot);
    CHECK(h.link.take_returned().empty());
    // WREN leaves: ROBIN is back in its seat, as it was.
    p.link.leave();
    run(h, p, [&] { return h.link.lobby().seats[1].bot; });
    REQUIRE(h.link.lobby().seats[1].bot);
    CHECK(h.link.lobby().seats[1].name == "ROBIN");
    CHECK(h.link.lobby().seats[1].ready);
    CHECK(h.link.lobby().seats[1].setup.behaviour == BotBehaviour::Hunter);
    CHECK(h.link.names()[1] == "ROBIN");
    CHECK(h.link.bots() == 0b10u);
    CHECK_FALSE(h.link.benched(1));
    CHECK(h.link.take_returned() == std::vector<int>{1});
}

TEST_CASE("In a battle a joiner takes a bot's seat; it flies on, and carries on if they leave") {
    // (#361 step 3C.)
    Net net;
    LobbyHost h(2);
    REQUIRE(h.link.add_bot(1, "ROBIN", PlaneId::P12E, BotSetup{}));
    lobby_ready(h.link.lobby(), 0, true);
    h.start();
    seat_bot(h.w, h.rules, 1, BotSetup{});
    for (int i = 0; i < 30; ++i) {
        h.frame();
    }
    REQUIRE(h.w.seats[1].bot);
    PlayerGame p;
    p.leave_hangar = false; // they stay in the Hangar: never off the ground
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p, [&] { return h.link.names()[1] == "WREN"; });
    REQUIRE(h.link.names()[1] == "WREN");
    // Their seat, in the Hangar; the bot flying on off it.
    CHECK(h.w.seats[1].state == SeatState::Joining);
    CHECK_FALSE(h.w.seats[1].bot);
    const auto loose = std::find_if(h.w.pilots.begin(), h.w.pilots.end(),
                                    [](const Pilot& pl) { return pl.bot && pl.bot_seat == 1; });
    REQUIRE(loose != h.w.pilots.end());
    CHECK_FALSE(loose->leaving);
    // They leave before taking off: the bot carries on in its seat.
    p.link.leave();
    run(h, p, [&] { return h.w.seats[1].bot; });
    CHECK(h.w.seats[1].bot);
    CHECK(h.w.seats[1].state == SeatState::Flying);
    CHECK(std::none_of(h.w.pilots.begin(), h.w.pilots.end(),
                       [](const Pilot& pl) { return pl.bot && !pl.leaving; }));
    CHECK(h.link.names()[1] == "ROBIN");
    CHECK(h.link.take_returned() == std::vector<int>{1});
}

TEST_CASE("In a battle: a joiner who took off leaves, and the bot comes back by the Life Rule") {
    // (#361 step 3C: once their plane is down; a joiner coming meanwhile takes it again.)
    Net net;
    LobbyHost h(2);
    REQUIRE(h.link.add_bot(1, "ROBIN", PlaneId::P12E, BotSetup{}));
    lobby_ready(h.link.lobby(), 0, true);
    h.start();
    seat_bot(h.w, h.rules, 1, BotSetup{});
    h.w.seats[1].tally.fighters = 3; // its row so far
    PlayerGame p;                    // out of the Hangar at once: no wave up, they take off
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p,
        [&] { return h.link.names()[1] == "WREN" && h.w.seats[1].state == SeatState::Flying; });
    REQUIRE(h.w.seats[1].state == SeatState::Flying); // WREN, flying
    CHECK_FALSE(h.w.seats[1].bot);
    // They leave in the air: their plane goes down; once it's down, ROBIN is back, down by the
    // Life Rule (Time Delay), its row as it was.
    p.link.leave();
    run(h, p, [&] { return h.w.seats[1].bot; }, 15.0);
    REQUIRE(h.w.seats[1].bot);
    CHECK(h.w.seats[1].state == SeatState::Down);
    CHECK(h.w.seats[1].tally.fighters == 3);
    CHECK(h.link.names()[1] == "ROBIN");
    CHECK(h.link.take_returned() == std::vector<int>{1});
}

TEST_CASE("A battle's end with a bot's return still due: it's back in the lobby") {
    Net net;
    LobbyHost h(2);
    REQUIRE(h.link.add_bot(1, "ROBIN", PlaneId::P12E, BotSetup{}));
    lobby_ready(h.link.lobby(), 0, true);
    h.start();
    seat_bot(h.w, h.rules, 1, BotSetup{});
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p,
        [&] { return h.link.names()[1] == "WREN" && h.w.seats[1].state == SeatState::Flying; });
    REQUIRE(h.w.seats[1].state == SeatState::Flying);
    p.link.leave();
    run(h, p, [&] { return h.link.lobby().seats[1].bot; });
    REQUIRE(h.link.lobby().seats[1].bot); // its lobby seat at once; the battle's still to come
    h.link.end();                         // the battle over before WREN's plane is down
    CHECK(h.link.names()[1] == "ROBIN");
    CHECK(h.link.lobby().seats[1].ready);
    CHECK(h.link.take_returned() == std::vector<int>{1});
}

TEST_CASE("In the lobby a battle's requests are ignored: there's no battle for them") {
    Net net;
    LobbyHost h(2);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p, [&] { return lobby_count(h.link.lobby()) == 2; });
    REQUIRE(lobby_count(h.link.lobby()) == 2);
    REQUIRE(h.w.seats.empty()); // the lobby has no seated world
    p.link.request(Request::TakeOff);
    p.link.request(aim_request(HeightRule::Strict));
    p.link.request(Request::Ready);
    run(h, p, [&] { return h.link.lobby().seats[1].ready; });
    CHECK(h.link.lobby().seats[1].ready); // the requests after them came through
    CHECK(h.w.seats.empty());
}

TEST_CASE("Joining just as a battle ends never starts it: the player waits in the lobby") {
    Net net;
    LobbyHost h(2);
    lobby_ready(h.link.lobby(), 0, true);
    h.start();
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    // The handshake, up to the host letting them in (and sending the battle's setup)...
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (h.link.names()[1].empty() && std::chrono::steady_clock::now() < end) {
        p.service();
        h.link.service(h.w, h.rules);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE_FALSE(h.link.names()[1].empty());
    // ...and in the same moment the battle ends: the lobby says so right behind the setup.
    h.link.end();
    h.link.lobby_frame(0.0f);
    h.link.flush();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    run(h, p, [&] { return p.link.has_lobby() && !p.link.lobby().in_game; });
    for (int i = 0; i < 20; ++i) {
        h.frame();
        p.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(p.link.in());
    CHECK_FALSE(p.link.playing()); // not stuck in a battle that's over
    REQUIRE(p.link.has_lobby());
    CHECK_FALSE(p.link.lobby().in_game);
    // A battle that did start here has ended here too.
    CHECK(heard(p, JoinNews::Kind::Started) == heard(p, JoinNews::Kind::Ended));
}

TEST_CASE("A player joining while the battle is on goes straight into it") {
    Net net;
    LobbyHost h(2);
    lobby_ready(h.link.lobby(), 0, true);
    h.start();
    REQUIRE(h.link.in_game());
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    run(h, p, [&] { return p.link.playing() && h.w.seats[1].state == SeatState::Flying; });
    REQUIRE(p.link.playing());
    CHECK(h.w.seats[1].state == SeatState::Flying); // before wave 1: at once
    CHECK(h.link.lobby().seats[1].name == "WREN");
    CHECK(p.link.lobby().in_game);
    // Leaving frees the lobby's seat as well.
    p.link.leave();
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (h.link.lobby().seats[1].taken && std::chrono::steady_clock::now() < end) {
        h.frame();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK_FALSE(h.link.lobby().seats[1].taken);
}

TEST_CASE("A player joins a game over the network and flies in it, as the host has them") {
    Net net;
    HostGame h(3);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    // In: seated, started, and flying (before the first wave, a joiner takes off at once).
    play(h, p, {}, [&] { return p.link.playing() && p.link.sync().newest() > 60; });
    REQUIRE(p.link.playing());
    CHECK(p.link.seat() == 1);
    CHECK(h.w.seats[1].state == SeatState::Flying);
    CHECK(p.link.names() == std::vector<std::string>{"KESTREL", "WREN", ""});
    CHECK(h.link.names()[1] == "WREN");
    const std::vector<std::string> news = h.link.take_news();
    CHECK(news == std::vector<std::string>{"WREN JOINED"});
    // Turning hard right for a while: the host flies the player's plane by their commands...
    InputCommand right;
    right.turn = kAxisFull;
    const float heading = h.w.bodies[1].heading_deg;
    int ticks = 0;
    play(h, p, right, [&] { return ++ticks > 240; });
    CHECK(std::abs(h.w.bodies[1].heading_deg - heading) > 30.0f);
    // ...and the player's game has it where the host does (a few ticks ahead, so near).
    const Body& mine = p.link.world().bodies[1];
    CHECK(std::hypot(mine.x - h.w.bodies[1].x, mine.y - h.w.bodies[1].y) < 60.0f);
    // The host's plane, a teammate, is shown where it was a moment ago.
    const Body& host_plane = p.link.world().bodies[0];
    CHECK(host_plane.outcome == Outcome::Flying);
    CHECK(std::hypot(host_plane.x - h.w.bodies[0].x, host_plane.y - h.w.bodies[0].y) < 60.0f);
}

TEST_CASE("A player at base asks the host to take off now, and leaving empties their seat") {
    Net net;
    HostGame h(2);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(h, p, {}, [&] { return p.link.playing() && h.w.seats[1].state == SeatState::Flying; });
    REQUIRE(h.w.seats[1].state == SeatState::Flying);
    // At base (as a landing leaves it): the request goes through.
    h.w.seats[1].state = SeatState::AtBase;
    h.w.seats[1].timer_s = 25.0f;
    p.link.request(Request::TakeOff);
    play(h, p, {}, [&] { return h.w.seats[1].state != SeatState::AtBase; });
    CHECK(h.w.seats[1].state == SeatState::Flying);
    (void)h.link.take_news();
    // Leaving: the host hears it, and the plane goes down as its pilot's would.
    p.link.leave();
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    std::vector<std::string> news;
    while (news.empty() && std::chrono::steady_clock::now() < end) {
        h.tick();
        news = h.link.take_news();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(news == std::vector<std::string>{"WREN LEFT"});
    CHECK(h.w.seats[1].leaving);
    CHECK(h.link.names()[1].empty());
}

TEST_CASE("The host closing the game tells the player why") {
    Net net;
    auto h = std::make_unique<HostGame>(2);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h->link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(*h, p, {}, [&] { return p.link.playing(); });
    REQUIRE(p.link.playing());
    h->link.close();
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (std::chrono::steady_clock::now() < end &&
           std::none_of(p.news.begin(), p.news.end(),
                        [](const JoinNews& n) { return n.kind == JoinNews::Kind::Lost; })) {
        p.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    const auto lost = std::find_if(p.news.begin(), p.news.end(), [](const JoinNews& n) {
        return n.kind == JoinNews::Kind::Lost;
    });
    REQUIRE(lost != p.news.end());
    CHECK(lost->text == "THE HOST CLOSED THE GAME");
    CHECK_FALSE(p.link.playing());
}

TEST_CASE("Joining an address with no game there says so, not that contact was lost") {
    Net net;
    // A port nothing listens on: a host's, closed again.
    std::uint16_t port = 0;
    {
        HostGame h(2);
        port = h.link.port();
        h.link.close();
    }
    PlayerGame p;
    REQUIRE(p.link.join(Address{"127.0.0.1", port}, player("WREN", 4), "0.1.1", "", 300));
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (p.news.empty() && std::chrono::steady_clock::now() < end) {
        p.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(p.news.size() == 1);
    CHECK(p.news[0].kind == JoinNews::Kind::Lost);
    CHECK(p.news[0].text == "NO GAME FOUND AT " + address_text(Address{"127.0.0.1", port}));
}

TEST_CASE("A player back before their old plane is down waits for it, then flies again") {
    Net net;
    HostGame h(2);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(h, p, {}, [&] { return p.link.playing() && h.w.seats[1].state == SeatState::Flying; });
    REQUIRE(h.w.seats[1].state == SeatState::Flying);
    // Gone in the air: the plane goes down as its pilot's would...
    p.link.leave();
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!h.w.seats[1].leaving && std::chrono::steady_clock::now() < end) {
        h.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(h.w.seats[1].leaving);
    // ...and they're back (the same seat) before it has crashed.
    PlayerGame again;
    REQUIRE(again.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "",
                            20000));
    play(h, again, {}, [&] { return again.link.playing(); });
    REQUIRE(again.link.playing());
    CHECK(again.link.seat() == 1);
    // Their game says their Aiming Tolerance once, as it starts: kept until the seat is theirs, and
    // not the falling plane's (#440).
    again.link.request(aim_request(HeightRule::Strict));
    int ticks = 0;
    play(h, again, {}, [&] { return ++ticks > 30; });
    REQUIRE(h.w.seats[1].leaving);
    CHECK(h.w.seats[1].aim == HeightRule::Forgiving);
    // Once the old plane is down, the seat is theirs: they take off (before wave 1, at once).
    play(
        h, again, {},
        [&] { return !h.w.seats[1].leaving && h.w.seats[1].state == SeatState::Flying; }, 60.0);
    CHECK(h.w.seats[1].state == SeatState::Flying);
    CHECK_FALSE(h.w.seats[1].leaving);
    CHECK(h.w.seats[1].aim == HeightRule::Strict);
    // Theirs now: a change goes straight in.
    again.link.request(aim_request(HeightRule::AutoAim));
    play(h, again, {}, [&] { return h.w.seats[1].aim == HeightRule::AutoAim; });
    CHECK(h.w.seats[1].aim == HeightRule::AutoAim);
}

TEST_CASE("What a pilot asked for while waiting for their seat goes with them (#440)") {
    Net net;
    HostGame h(2);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(h, p, {}, [&] { return p.link.playing() && h.w.seats[1].state == SeatState::Flying; });
    p.link.leave();
    int ticks = 0;
    play(h, p, {}, [&] { return h.w.seats[1].leaving; });
    REQUIRE(h.w.seats[1].leaving);
    // The next one asks for Tight and gives up before the plane is down...
    PlayerGame second;
    REQUIRE(second.link.join(Address{"127.0.0.1", h.link.port()}, player("FINCH", 5), "0.1.1", "",
                             20000));
    play(h, second, {}, [&] { return second.link.playing(); });
    REQUIRE(second.link.playing());
    second.link.request(aim_request(HeightRule::Strict));
    play(h, second, {}, [&] { return ++ticks > 30; });
    second.link.leave();
    play(h, second, {}, [&] { return h.link.names()[1].empty(); });
    REQUIRE(h.link.names()[1].empty());
    REQUIRE(h.w.seats[1].leaving);
    // ...so the one after has the default until their own game says.
    PlayerGame third;
    REQUIRE(third.link.join(Address{"127.0.0.1", h.link.port()}, player("ROBIN", 6), "0.1.1", "",
                            20000));
    play(
        h, third, {},
        [&] { return !h.w.seats[1].leaving && h.w.seats[1].state == SeatState::Flying; }, 60.0);
    CHECK(h.w.seats[1].state == SeatState::Flying);
    CHECK(h.w.seats[1].aim == HeightRule::Forgiving);
}

TEST_CASE("A late joiner waits in the Hangar, and the save and plane go between the games") {
    Net net;
    HostGame h(2);
    PlayerGame p;
    p.leave_hangar = false; // choosing a plane
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(h, p, {}, [&] { return p.link.playing() && p.link.sync().newest() > 30; });
    REQUIRE(p.link.playing());
    // In the game (counted), but in the Hangar: no take-off yet.
    CHECK(h.w.seats[1].state == SeatState::Joining);
    CHECK(h.w.seats[1].hangar);
    // Their own game sees it too (the seat flags' hangar bit): the base panel and the scoreboard
    // read it there.
    REQUIRE(p.link.world().seats.size() > 1);
    CHECK(p.link.world().seats[1].hangar);
    int ticks = 0;
    play(h, p, {}, [&] { return ++ticks > 60; });
    CHECK(h.w.seats[1].state == SeatState::Joining);
    // Who came in, for the game to find their save.
    const std::vector<PeerInfo> joined = h.link.take_joined();
    REQUIRE(joined.size() == 1);
    CHECK(joined[0].name == "WREN");
    CHECK(joined[0].seat == 1);
    // The host's copy of their save reaches them...
    h.link.send_save(1, SaveText{Nation::UK, "format = 3\n"});
    play(h, p, {}, [&] {
        return std::any_of(p.news.begin(), p.news.end(),
                           [](const JoinNews& n) { return n.kind == JoinNews::Kind::Saved; });
    });
    const auto saved = std::find_if(p.news.begin(), p.news.end(), [](const JoinNews& n) {
        return n.kind == JoinNews::Kind::Saved;
    });
    REQUIRE(saved != p.news.end());
    CHECK(saved->save.nation == Nation::UK);
    // ...their Hangar's changes reach the host...
    p.link.send_save_change(SaveText{Nation::Germany, "format = 3\n"});
    std::vector<HostLink::SaveWanted> wanted;
    play(h, p, {}, [&] {
        for (HostLink::SaveWanted& w : h.link.take_save_changes()) {
            wanted.push_back(std::move(w));
        }
        return !wanted.empty();
    });
    REQUIRE(wanted.size() == 1);
    CHECK(wanted[0].seat == 1);
    CHECK(wanted[0].save.nation == Nation::Germany);
    // ...and the plane it flies next reaches every game.
    h.link.send_fit(1, Fit{PlaneId::Bf109B, Outfit{}});
    play(h, p, {}, [&] {
        return std::any_of(p.news.begin(), p.news.end(),
                           [](const JoinNews& n) { return n.kind == JoinNews::Kind::Fitted; });
    });
    const auto fitted = std::find_if(p.news.begin(), p.news.end(), [](const JoinNews& n) {
        return n.kind == JoinNews::Kind::Fitted;
    });
    REQUIRE(fitted != p.news.end());
    CHECK(fitted->fit.seat == 1);
    CHECK(fitted->fit.fit.type == PlaneId::Bf109B);
    // Out of the Hangar: before wave 1, they take off at once.
    p.link.request(Request::HangarDone);
    play(h, p, {}, [&] { return h.w.seats[1].state == SeatState::Flying; });
    CHECK(h.w.seats[1].state == SeatState::Flying);
    CHECK_FALSE(h.w.seats[1].hangar);
    play(h, p, {}, [&] { return p.link.world().seats[1].state == SeatState::Flying; });
    CHECK_FALSE(p.link.world().seats[1].hangar);
}

TEST_CASE("A player gone before the game took their Hangar change: it's dropped with them") {
    Net net;
    HostGame h(2);
    PlayerGame p;
    p.leave_hangar = false;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(h, p, {}, [&] { return p.link.playing() && p.link.sync().newest() > 30; });
    REQUIRE(p.link.playing());
    p.link.send_save_change(SaveText{Nation::Germany, "format = 3\n"});
    int ticks = 0;
    play(h, p, {}, [&] { return ++ticks > 30; }); // arrived, not taken
    p.link.leave();
    ticks = 0;
    play(h, p, {}, [&] { return ++ticks > 60; });
    CHECK(h.link.take_save_changes().empty());
    CHECK(h.link.take_joined().empty());
}

TEST_CASE("The host sends a pilot away: their seat's key and IP known, the news says which") {
    Net net;
    HostGame h(3);
    PlayerGame p;
    REQUIRE(
        p.link.join(Address{"127.0.0.1", h.link.port()}, player("WREN", 4), "0.1.1", "", 20000));
    play(h, p, {}, [&] { return p.link.playing() && p.link.sync().newest() > 10; });
    REQUIRE(p.link.playing());
    (void)h.link.take_news();
    // Who's in seat 1 (for a ban, or SAVE): nobody else, and never the host's own seat.
    const PeerInfo* wren = h.link.peer(1);
    REQUIRE(wren != nullptr);
    CHECK(wren->name == "WREN");
    CHECK(wren->ip == "127.0.0.1");
    CHECK(h.link.peer(0) == nullptr);
    CHECK(h.link.peer(2) == nullptr);
    // Banned: they hear it was a ban, and the strip says so.
    h.link.remove(1, true);
    bool lost = false;
    play(h, p, {}, [&] {
        for (const JoinNews& n : p.news) {
            lost = lost || n.kind == JoinNews::Kind::Lost;
        }
        return lost && h.link.peer(1) == nullptr;
    });
    CHECK(lost);
    const auto said = std::find_if(p.news.begin(), p.news.end(), [](const JoinNews& n) {
        return n.kind == JoinNews::Kind::Lost;
    });
    REQUIRE(said != p.news.end());
    CHECK(said->text == "THE HOST BANNED YOU FROM THIS GAME");
    CHECK(h.link.take_news() == std::vector<std::string>{"WREN WAS BANNED"});
    CHECK(h.link.peer(1) == nullptr);
    h.link.remove(1, false); // nobody there: nothing happens
}

namespace {

// Three seats, two players besides the host, each with their own key, name and IP.
struct Remembering {
    Rules r;
    World w;
    std::vector<PeerInfo> peers = std::vector<PeerInfo>(3);
    Remembering() {
        for (int s = 0; s < 3; ++s) {
            r.add_fit(Fit{PlaneId::P12E, Outfit{}});
        }
        start_seats(w, r, 3, 0b111u);
        w.match.rules.life = LifeRule::Permadeath;
        for (int s = 1; s < 3; ++s) {
            PeerInfo& p = peers[static_cast<std::size_t>(s)];
            p.seat = s;
            p.key.fill(static_cast<std::uint8_t>(s));
            p.name = s == 1 ? "WREN" : "OSPREY";
            p.ip = "192.168.0." + std::to_string(20 + s);
        }
    }
};

} // namespace

TEST_CASE("The host remembers who is out for good and whose SOS is spent (#361)") {
    Remembering g;
    g.w.seats[1].state = SeatState::Down;   // shot down
    g.w.bodies[2].damage.going_down = true; // falling: leaving now wouldn't escape it
    g.w.seats[2].sos_used = true;           // and spent their own SOS
    net::PilotMemory memory;
    memory.note(g.w, g.peers);
    CHECK(memory.of(g.peers[1]).out);
    CHECK(memory.of(g.peers[2]).out);
    CHECK(memory.of(g.peers[2]).sos_used);
    // The same pilot by name from the same IP, with a new key (as a save is found, owner).
    PeerInfo again = g.peers[1];
    again.key.fill(7);
    CHECK(memory.of(again).out);
    again.ip = "10.0.0.9"; // another IP: someone else
    CHECK_FALSE(memory.of(again).out);
    PeerInfo stranger;
    stranger.seat = 1;
    stranger.key.fill(9);
    stranger.name = "KESTREL";
    stranger.ip = "192.168.0.21";
    CHECK_FALSE(memory.of(stranger).out); // a new player has their own
    // Back in an empty seat: down, watching; and their SOS still spent.
    g.w.seats[1] = Seat{};
    const net::PilotMemory::Kept back = memory.of(g.peers[1]);
    join_seat(g.w, 1, true, back.out, back.sos_used);
    CHECK(g.w.seats[1].state == SeatState::Down);
    g.w.seats[2] = Seat{};
    join_seat(g.w, 2, true, false, true);
    CHECK(g.w.seats[2].state == SeatState::Joining);
    CHECK(g.w.seats[2].sos_used);
    memory.clear();
    CHECK_FALSE(memory.of(g.peers[1]).out);
}

TEST_CASE("Leaving in the air under Permadeath is out; a newcomer isn't blamed for that plane") {
    Remembering g;
    net::PilotMemory memory;
    memory.left(g.w, g.peers[1], 1); // WREN leaves, flying (owner: it counts)
    leave_seat(g.w, g.r, 1);
    CHECK(memory.of(g.peers[1]).out);
    // A newcomer gets WREN's seat while the plane still falls: never their plane, nor their SOS.
    g.w.seats[1].sos_used = true;
    PeerInfo newcomer;
    newcomer.seat = 1;
    newcomer.key.fill(5);
    newcomer.name = "HARRIER";
    newcomer.ip = "192.168.0.40";
    g.peers[1] = newcomer;
    memory.note(g.w, g.peers);
    CHECK_FALSE(memory.of(newcomer).out);
    CHECK_FALSE(memory.of(newcomer).sos_used);
    // Outside Permadeath leaving isn't out, though a spent SOS still counts.
    Remembering easy;
    easy.w.match.rules.life = LifeRule::TimeDelay;
    easy.w.seats[2].sos_used = true;
    net::PilotMemory calm;
    calm.left(easy.w, easy.peers[2], 2);
    CHECK_FALSE(calm.of(easy.peers[2]).out);
    CHECK(calm.of(easy.peers[2]).sos_used);
}
