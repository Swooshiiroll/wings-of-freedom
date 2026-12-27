#include <string>
#include <vector>

#include "core/lobby.hpp"
#include "core/net_msg.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The lobby (design/multiplayer.md, The lobby; #338): Ready, the countdown, the battle and back.

namespace {

Lobby four() {
    LobbySettings s;
    s.max_players = 4;
    return open_lobby(s, "KESTREL", PlaneId::P36A);
}

} // namespace

TEST_CASE("A lobby has a seat for each player, the host in the first") {
    const Lobby l = four();
    REQUIRE(l.seats.size() == 4);
    CHECK(l.seats[0].taken);
    CHECK(l.seats[0].name == "KESTREL");
    CHECK(l.seats[0].plane == PlaneId::P36A);
    CHECK_FALSE(l.seats[1].taken);
    CHECK(lobby_count(l) == 1);
    CHECK(lobby_taken(l) == 0b1u);
    CHECK_FALSE(l.in_game);
}

TEST_CASE("Players come and go, and the screen lists them in seat order with their colours") {
    Lobby l = four();
    lobby_join(l, 2, "WREN", PlaneId::P26A);
    lobby_join(l, 1, "OSPREY", PlaneId::Gladiator1);
    CHECK(lobby_count(l) == 3);
    CHECK(lobby_taken(l) == 0b111u);
    const std::vector<LobbyPlayer> p = lobby_players(l);
    REQUIRE(p.size() == 4); // every seat, a free one as an empty row (#361 step 3)
    CHECK(p[0].name == "KESTREL");
    CHECK(p[0].host);
    CHECK(p[1].name == "OSPREY");
    CHECK(p[1].colour == 1);
    CHECK(p[2].name == "WREN");
    CHECK(p[2].colour == 2);
    CHECK_FALSE(p[2].host);
    CHECK_FALSE(p[2].empty);
    CHECK(p[3].empty);
    CHECK(p[3].colour == 3);
    lobby_leave(l, 1);
    CHECK(lobby_count(l) == 2);
    CHECK(lobby_taken(l) == 0b101u);
    // A gap stays in its place: the list is in seat order, the free seat between.
    const std::vector<LobbyPlayer> gap = lobby_players(l);
    REQUIRE(gap.size() == 4);
    CHECK(gap[1].empty);
    CHECK(gap[2].name == "WREN");
    // A seat that isn't there is ignored.
    lobby_join(l, 9, "NOBODY", PlaneId::P26A);
    lobby_leave(l, -1);
    CHECK(lobby_count(l) == 2);
}

TEST_CASE(
    "The countdown runs once everyone is Ready, stops if anyone isn't, and starts the battle") {
    Lobby l = four();
    lobby_join(l, 1, "WREN", PlaneId::P26A);
    CHECK_FALSE(lobby_tick(l, 0.1f, 10.0f));
    CHECK(l.countdown_s < 0.0f); // nobody Ready
    lobby_ready(l, 0, true);
    CHECK_FALSE(lobby_all_ready(l));
    CHECK_FALSE(lobby_tick(l, 0.1f, 10.0f));
    CHECK(l.countdown_s < 0.0f); // WREN isn't
    lobby_ready(l, 1, true);
    CHECK(lobby_all_ready(l));
    CHECK_FALSE(lobby_tick(l, 1.0f, 10.0f));
    CHECK(l.countdown_s == doctest::Approx(9.0f));
    // WREN isn't Ready after all: it stops, and starts again from the top.
    lobby_ready(l, 1, false);
    CHECK_FALSE(lobby_tick(l, 1.0f, 10.0f));
    CHECK(l.countdown_s < 0.0f);
    lobby_ready(l, 1, true);
    CHECK_FALSE(lobby_tick(l, 1.0f, 10.0f));
    CHECK(l.countdown_s == doctest::Approx(9.0f));
    // Someone new comes in: not Ready, so it stops.
    lobby_join(l, 2, "OSPREY", PlaneId::P26A);
    CHECK(l.countdown_s < 0.0f);
    CHECK_FALSE(lobby_tick(l, 1.0f, 10.0f));
    lobby_leave(l, 2);
    // Run down: the battle starts.
    for (int i = 0; i < 9; ++i) {
        CHECK_FALSE(lobby_tick(l, 1.0f, 10.0f));
    }
    CHECK(lobby_tick(l, 1.0f, 10.0f));
    lobby_start(l);
    CHECK(l.in_game);
    CHECK(l.countdown_s < 0.0f);
    // During the battle, Ready means nothing, and nothing counts down.
    lobby_ready(l, 1, false);
    CHECK(l.seats[1].ready);
    CHECK_FALSE(lobby_tick(l, 1.0f, 10.0f));
    // Over: back to the lobby, nobody Ready (each comes back on their own).
    lobby_end(l);
    CHECK_FALSE(l.in_game);
    CHECK_FALSE(l.seats[0].ready);
    CHECK_FALSE(l.seats[1].ready);
    CHECK(lobby_count(l) == 2);
}

TEST_CASE("A host alone starts their own game once they're Ready") {
    Lobby l = four();
    lobby_ready(l, 0, true);
    CHECK(lobby_all_ready(l));
    CHECK_FALSE(lobby_tick(l, 5.0f, 10.0f));
    CHECK(lobby_tick(l, 5.0f, 10.0f));
}

TEST_CASE("A player's copy of the lobby comes through whole, the password only as a mark") {
    LobbySettings s;
    s.max_players = 3;
    s.rules.enemy_nations = kEnemyUS | kEnemyUK; // the game rules (#361)
    s.rules.friendly_fire = FriendlyFire::None;
    s.rules.penalty = Penalty::PlusMinus;
    s.rules.enemy_aim = EnemyAim::Tight;
    s.rules.collisions = Collisions::Off;
    s.rules.life = LifeRule::Permadeath;
    s.rules.cooldown_s = 90;
    s.save_name = "THURSDAY CREW"; // its co-op save (design/coop_saves.md)
    s.password = "hawk#1";
    s.ping_limit_ms = 150;
    s.port = 47900;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P36A);
    lobby_join(l, 2, "WREN", PlaneId::Bf109B);
    l.seats[2].ping_ms = 61;
    lobby_ready(l, 2, true);
    l.countdown_s = 7.25f;
    Lobby got;
    REQUIRE(decode(encode(l), got));
    CHECK(got.settings.max_players == 3);
    CHECK(got.settings.rules == s.rules);
    CHECK(got.settings.save_name == "THURSDAY CREW");
    {
        Lobby longer = l; // a longer name (a folder made by hand) is sent cut, so it still reads
        longer.settings.save_name = std::string(40, 'S');
        Lobby cut;
        REQUIRE(decode(encode(longer), cut));
        CHECK(cut.settings.save_name == std::string(24, 'S'));
    }
    CHECK(got.settings.password == kPasswordMark); // never the password itself
    CHECK(got.settings.ping_limit_ms == 150);
    CHECK(got.settings.port == 47900);
    CHECK(got.countdown_s == doctest::Approx(7.3f)); // in tenths
    CHECK_FALSE(got.in_game);
    REQUIRE(got.seats.size() == 3);
    CHECK(got.seats[0] == l.seats[0]);
    CHECK_FALSE(got.seats[1].taken);
    CHECK(got.seats[2] == l.seats[2]);
    // No password, no countdown, a battle on.
    l.settings.password.clear();
    l.countdown_s = -1.0f;
    lobby_start(l);
    REQUIRE(decode(encode(l), got));
    CHECK(got.settings.password.empty());
    CHECK(got.countdown_s < 0.0f);
    CHECK(got.in_game);
}

TEST_CASE("A lobby message cut short, too long, or with a bad value is refused") {
    const std::vector<std::uint8_t> good = encode(four());
    Lobby got;
    REQUIRE(decode(good, got));
    for (std::size_t n = 0; n < good.size(); ++n) {
        CHECK_FALSE(decode(std::span(good.data(), n), got));
    }
    std::vector<std::uint8_t> longer = good;
    longer.push_back(0);
    CHECK_FALSE(decode(longer, got));
    std::vector<std::uint8_t> bad_enemy = good;
    bad_enemy[2] = 99; // after the kind and the mode
    CHECK_FALSE(decode(bad_enemy, got));
    std::vector<std::uint8_t> no_seats = good;
    no_seats[4] = 0; // the most players
    CHECK_FALSE(decode(no_seats, got));
    const std::vector<std::uint8_t> other = encode(Request::Ready);
    CHECK_FALSE(decode(other, got));
}

TEST_CASE("Ready and Not ready are requests a player sends") {
    for (const Request r : {Request::Ready, Request::NotReady}) {
        Request got = Request::TakeOff;
        REQUIRE(decode(encode(r), got));
        CHECK(got == r);
        CHECK_FALSE(requested_aim(r).has_value());
    }
}

TEST_CASE("A change of the game rules clears everyone's Ready and the countdown") {
    Lobby l = four();
    for (int s = 0; s < 4; ++s) {
        lobby_ready(l, s, true);
    }
    l.countdown_s = 6.0f;
    CHECK_FALSE(lobby_rules(l, l.settings.rules)); // the same: nothing changes
    CHECK(lobby_all_ready(l));
    GameRules harder = l.settings.rules;
    harder.waves = WaveScaling::Double;
    CHECK(lobby_rules(l, harder));
    CHECK(l.settings.rules == harder);
    CHECK(l.countdown_s < 0.0f);
    for (const LobbySeat& seat : l.seats) {
        CHECK_FALSE(seat.ready);
    }
    // Never during a battle, the runway's neither (#481).
    Lobby flying = l;
    lobby_start(flying);
    GameRules runway = harder;
    runway.runway = RunwayUsage::Once;
    CHECK_FALSE(lobby_rules(flying, runway));
    CHECK(flying.settings.rules == harder);
    // A message whose rules aren't valid doesn't read.
    Lobby bad = l;
    bad.settings.rules.cooldown_s = 7;
    Lobby got;
    CHECK_FALSE(decode(encode(bad), got));
}
