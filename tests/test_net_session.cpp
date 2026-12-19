#include "net/session.hpp"

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "net/crypto.hpp"
#include "net/lan.hpp"

#include <doctest/doctest.h>

using namespace wof;
using namespace wof::net;

// Multiplayer's sessions on this machine's loopback (design/multiplayer.md, The network; #338).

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

HostOptions options() {
    HostOptions o;
    o.port = 0; // any free one
    o.max_players = 4;
    o.version = "0.1.1";
    o.name = "Kestrel";
    o.timeout_ms = 20000; // (the time-out test sets its own short one)
    o.tuning = "format = 43\n";
    return o;
}

Address at(const Host& h) {
    return Address{"127.0.0.1", h.port()};
}

// Pumps both ends until `done` says so, or two seconds pass.
template <typename Done>
void pump(Host& h, std::vector<HostEvent>& host_events, Client& c,
          std::vector<ClientEvent>& client_events, Done done) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!done() && std::chrono::steady_clock::now() < end) {
        for (HostEvent& e : h.service()) {
            host_events.push_back(std::move(e));
        }
        for (ClientEvent& e : c.service()) {
            client_events.push_back(std::move(e));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

// Joins `me` to `h`: the client's first answer (welcomed or refused), if one came.
std::optional<ClientEvent> join(Host& h, Client& c, const Player& me,
                                std::vector<HostEvent>& host_events, std::string version = "0.1.1",
                                std::string password = "") {
    REQUIRE(c.join(at(h), me, std::move(version), std::move(password), 20000));
    std::vector<ClientEvent> got;
    pump(h, host_events, c, got, [&] { return !got.empty(); });
    if (got.empty()) {
        return std::nullopt;
    }
    return got.front();
}

} // namespace

TEST_CASE("Addresses take a host and an optional port") {
    const auto a = parse_address("192.168.1.20:5000");
    REQUIRE(a);
    CHECK(a->host == "192.168.1.20");
    CHECK(a->port == 5000);
    CHECK(parse_address(" kestrel-pc ")->port == kDefaultPort);
    CHECK_FALSE(parse_address(""));
    CHECK_FALSE(parse_address("host:99999"));
    CHECK_FALSE(parse_address("host:"));
    CHECK_FALSE(parse_address("bad host"));
    // And back: the port only when it isn't the default.
    CHECK(address_text(*a) == "192.168.1.20:5000");
    CHECK(address_text(Address{"192.168.1.20", kDefaultPort}) == "192.168.1.20");
}

TEST_CASE("Keys sign and verify; another key or another message fails") {
    const Player a = player("A", 1);
    const Player b = player("B", 2);
    const std::vector<std::uint8_t> msg = {1, 2, 3};
    const Signature sig = sign(a.keys, msg);
    CHECK(verify(a.keys.public_key, sig, msg));
    CHECK_FALSE(verify(b.keys.public_key, sig, msg));
    const std::vector<std::uint8_t> other = {1, 2, 4};
    CHECK_FALSE(verify(a.keys.public_key, sig, other));
    const Nonce n{};
    CHECK(password_hash("", n) == Hash{});
    CHECK(password_hash("hawk", n) != password_hash("hawk2", n));
    CHECK(random_bytes() != random_bytes());
}

TEST_CASE("A player joins: their key checks out, they're welcomed in a seat with the tuning") {
    Net net;
    Host h;
    HostOptions o = options();
    o.save_for = [](const PeerInfo& p) { return "pilot = " + p.name + "\n"; };
    REQUIRE(h.open(o));
    Client c;
    std::vector<HostEvent> events;
    const std::optional<ClientEvent> answer = join(h, c, player("Osprey", 5), events);
    REQUIRE(answer);
    REQUIRE(answer->kind == ClientEvent::Kind::Welcomed);
    CHECK(answer->welcome.seat == 1); // the host's own is 0
    CHECK(answer->welcome.tuning == "format = 43\n");
    CHECK(answer->welcome.save == "pilot = Osprey\n");
    CHECK(c.in());
    REQUIRE(!events.empty());
    CHECK(events.front().kind == HostEvent::Kind::Joined);
    CHECK(events.front().info.name == "Osprey");
    CHECK(events.front().info.ip == "127.0.0.1");
    CHECK(events.front().info.key == player("Osprey", 5).keys.public_key);
    CHECK(h.players() == 1);
}

TEST_CASE("A stable and its fixes play together; a test build of it doesn't (#386)") {
    Net net;
    Host h;
    REQUIRE(h.open(options())); // v0.1.1
    std::vector<HostEvent> events;
    {
        Client c;
        const auto answer = join(h, c, player("Osprey", 5), events, "0.1.1-2", "");
        REQUIRE(answer);
        CHECK(answer->kind == ClientEvent::Kind::Welcomed);
    }
    {
        Client c;
        const auto answer = join(h, c, player("Merlin", 6), events, "0.1.1-pre.9", "");
        REQUIRE(answer);
        REQUIRE(answer->kind == ClientEvent::Kind::Refused);
        CHECK(answer->refuse.reason == RefuseReason::Version);
    }
}

TEST_CASE("A player with another version, a wrong password or a taken name is refused") {
    Net net;
    Host h;
    HostOptions o = options();
    o.password = "hawk";
    REQUIRE(h.open(o));
    std::vector<HostEvent> events;
    {
        Client c;
        const auto answer = join(h, c, player("Osprey", 5), events, "0.1.2", "hawk");
        REQUIRE(answer);
        REQUIRE(answer->kind == ClientEvent::Kind::Refused);
        CHECK(answer->refuse.reason == RefuseReason::Version);
        CHECK(refuse_text(answer->refuse, "0.1.2") == "THE HOST RUNS v0.1.1; YOU HAVE v0.1.2");
    }
    {
        Client c;
        const auto answer = join(h, c, player("Osprey", 5), events, "0.1.1", "kite");
        REQUIRE(answer);
        CHECK(answer->refuse.reason == RefuseReason::Password);
    }
    {
        Client c;
        const auto answer = join(h, c, player("kestrel", 6), events, "0.1.1", "hawk");
        REQUIRE(answer);
        CHECK(answer->refuse.reason == RefuseReason::Name); // the host's own, in any case
    }
    {
        Client c;
        const auto answer = join(h, c, player("Osprey", 5), events, "0.1.1", "hawk");
        REQUIRE(answer);
        CHECK(answer->kind == ClientEvent::Kind::Welcomed);
    }
}

TEST_CASE("A key that doesn't match its signature is refused") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Player forger = player("Wren", 7);
    forger.keys.public_key = player("Osprey", 5).keys.public_key; // claims another's key
    Client c;
    std::vector<HostEvent> events;
    const auto answer = join(h, c, forger, events);
    REQUIRE(answer);
    REQUIRE(answer->kind == ClientEvent::Kind::Refused);
    CHECK(answer->refuse.reason == RefuseReason::BadProof);
}

TEST_CASE("A full game, or the host's own rule (a ban), refuses") {
    Net net;
    Host h;
    HostOptions o = options();
    o.max_players = 2; // the host and one more
    o.admit = [](const PeerInfo& p) -> std::optional<RefuseReason> {
        return p.name == "Badger" ? std::optional(RefuseReason::Banned) : std::nullopt;
    };
    REQUIRE(h.open(o));
    std::vector<HostEvent> events;
    Client banned;
    const auto no = join(h, banned, player("Badger", 3), events);
    REQUIRE(no);
    CHECK(no->refuse.reason == RefuseReason::Banned);
    // Its connection closes (every client here shares 127.0.0.1, and one address holds at most
    // max_players connections).
    std::vector<ClientEvent> after;
    pump(h, events, banned, after, [&] { return h.players() == 0 && events.empty(); });
    const auto settle = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
    while (std::chrono::steady_clock::now() < settle) {
        (void)h.service();
        (void)banned.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    Client first;
    REQUIRE(join(h, first, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
    Client second;
    const auto full = join(h, second, player("Wren", 7), events);
    REQUIRE(full);
    CHECK(full->refuse.reason == RefuseReason::Full);
}

TEST_CASE("A joiner takes an empty seat first; with none, a bot's; full only with players") {
    // (#361 step 3C: a joiner with no empty seat takes a random bot's, owner.)
    Net net;
    Host h;
    REQUIRE(h.open(options())); // four seats
    h.set_bot_seats(0b0110u);   // bots in seats 1 and 2, seat 3 empty
    std::vector<HostEvent> events;
    Client first;
    const auto in = join(h, first, player("Osprey", 5), events);
    REQUIRE(in);
    REQUIRE(in->kind == ClientEvent::Kind::Welcomed);
    CHECK(in->welcome.seat == 3); // the empty seat, not a bot's
    Client second;
    const auto bot1 = join(h, second, player("Wren", 7), events);
    REQUIRE(bot1);
    REQUIRE(bot1->kind == ClientEvent::Kind::Welcomed);
    const int took = bot1->welcome.seat;
    CHECK((took == 1 || took == 2)); // a bot's
    Client third;
    const auto bot2 = join(h, third, player("Kite", 8), events);
    REQUIRE(bot2);
    REQUIRE(bot2->kind == ClientEvent::Kind::Welcomed);
    CHECK(bot2->welcome.seat == 3 - took); // the other bot's
    Client fourth;
    const auto full = join(h, fourth, player("Hawk", 9), events);
    REQUIRE(full);
    CHECK(full->refuse.reason == RefuseReason::Full); // every seat a player's
}

TEST_CASE("Inputs reach the host from their seat, and the host's data reaches the player") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Client c;
    std::vector<HostEvent> events;
    REQUIRE(join(h, c, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
    events.clear();
    Inputs in;
    in.first = 77;
    in.commands.resize(2);
    in.commands[1].guns = true;
    c.send(Channel::Fast, encode(in), false);
    const std::vector<std::uint8_t> world = {9, 8, 7};
    h.broadcast(Channel::Events, world, true);
    std::vector<ClientEvent> got;
    pump(h, events, c, got, [&] { return !events.empty() && !got.empty(); });
    REQUIRE(!events.empty());
    CHECK(events.front().kind == HostEvent::Kind::Inputs);
    CHECK(events.front().seat == 1);
    CHECK(events.front().inputs == in);
    REQUIRE(!got.empty());
    CHECK(got.front().kind == ClientEvent::Kind::Data);
    CHECK(got.front().channel == Channel::Events);
    CHECK(got.front().data == world);
}

TEST_CASE("A player leaving is told apart from one going silent past the time-out") {
    Net net;
    Host h;
    HostOptions o = options();
    o.timeout_ms = 1500; // a short one, for the silent player
    REQUIRE(h.open(o));
    std::vector<HostEvent> events;
    {
        Client c;
        REQUIRE(join(h, c, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
        events.clear();
        c.leave();
        std::vector<ClientEvent> none;
        pump(h, events, c, none, [&] { return !events.empty(); });
        REQUIRE(!events.empty());
        CHECK(events.front().kind == HostEvent::Kind::Left);
        CHECK_FALSE(events.front().timed_out);
    }
    {
        auto c = std::make_unique<Client>();
        REQUIRE(join(h, *c, player("Wren", 7), events)->kind == ClientEvent::Kind::Welcomed);
        events.clear();
        // Silent: the player's game stops answering (its network gone without a goodbye).
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(6);
        while (events.empty() && std::chrono::steady_clock::now() < end) {
            for (HostEvent& e : h.service()) {
                events.push_back(std::move(e));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        REQUIRE(!events.empty());
        CHECK(events.front().kind == HostEvent::Kind::Left);
        CHECK(events.front().timed_out);
    }
}

TEST_CASE("A LAN search finds the host, with its name, players, version and password") {
    Net net;
    Host h;
    HostOptions o = options();
    o.password = "hawk";
    REQUIRE(h.open(o));
    LanSearch search;
    REQUIRE(search.start());
    search.ask(at(h));
    std::vector<LanGame> found;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (found.empty() && std::chrono::steady_clock::now() < end) {
        (void)h.service();
        found = search.found();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(found.size() == 1);
    CHECK(found.front().reply.host == "Kestrel");
    CHECK(found.front().reply.players == 1);
    CHECK(found.front().reply.max_players == 4);
    CHECK(found.front().reply.version == "0.1.1");
    CHECK(found.front().reply.password);
    CHECK(found.front().reply.port == h.port());
    CHECK(found.front().ip == "127.0.0.1");
    CHECK(found.front().port == h.port()); // where it answered from: the port it was asked at
}

TEST_CASE("A host answers a saved server's question unless its IP list keeps the asker out") {
    Net net;
    for (const bool kept_out : {true, false}) {
        CAPTURE(kept_out);
        Host h;
        HostOptions o = options();
        std::string asked_by;
        o.answers = [&](std::string_view ip) {
            asked_by = std::string(ip);
            return !kept_out;
        };
        REQUIRE(h.open(o));
        LanSearch search;
        REQUIRE(search.start());
        search.ask(at(h));
        std::vector<LanGame> found;
        // Kept out: nothing comes back however long it's given; else the answer, at once.
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(600);
        while (found.empty() && std::chrono::steady_clock::now() < end) {
            (void)h.service();
            found = search.found();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        CHECK(asked_by == "127.0.0.1");
        CHECK(found.size() == (kept_out ? 0u : 1u));
    }
}

TEST_CASE("A host name is looked up to its address (no real DNS asked: localhost)") {
    Net net;
    CHECK(lookup("127.0.0.1") == "127.0.0.1");
    CHECK(lookup("localhost") == "127.0.0.1");
    CHECK(lookup("").empty());
}

TEST_CASE("A player the host sends away isn't counted as timed out, and hears why") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Client c;
    std::vector<HostEvent> events;
    REQUIRE(join(h, c, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
    events.clear();
    h.remove(1);
    std::vector<ClientEvent> got;
    pump(h, events, c, got, [&] { return !events.empty() && !got.empty(); });
    REQUIRE(!events.empty());
    CHECK(events.front().kind == HostEvent::Kind::Left);
    CHECK_FALSE(events.front().timed_out);
    REQUIRE(!got.empty());
    CHECK(got.front().kind == ClientEvent::Kind::Lost);
    CHECK(got.front().lost == LostReason::Removed);
    CHECK(h.players() == 0);
}

TEST_CASE("A banned player hears it was a ban, not a kick") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Client c;
    std::vector<HostEvent> events;
    REQUIRE(join(h, c, player("Badger", 5), events)->kind == ClientEvent::Kind::Welcomed);
    events.clear();
    h.remove(1, true);
    std::vector<ClientEvent> got;
    pump(h, events, c, got, [&] { return !events.empty() && !got.empty(); });
    REQUIRE(!events.empty());
    CHECK(events.front().kind == HostEvent::Kind::Left);
    CHECK_FALSE(events.front().timed_out);
    REQUIRE(!got.empty());
    CHECK(got.front().lost == LostReason::Banned);
}

TEST_CASE("The ping limit: a quick player gets in after the host's pings") {
    Net net;
    Host h;
    HostOptions o = options();
    o.ping_limit_ms = 300; // loopback answers in a millisecond or two
    REQUIRE(h.open(o));
    Client c;
    std::vector<HostEvent> events;
    const auto in = join(h, c, player("Osprey", 5), events);
    REQUIRE(in);
    CHECK(in->kind == ClientEvent::Kind::Welcomed);
    CHECK(h.players() == 1);
}

TEST_CASE("The ping limit: a player slower than it is refused, on the middle of their pings") {
    Net net;
    Host h;
    HostOptions o = options();
    o.ping_limit_ms = 50;
    REQUIRE(h.open(o));
    Client c;
    REQUIRE(c.join(at(h), player("Osprey", 5), "0.1.1", "", 20000));
    // The player's game answers every ping 120 ms late: the host is pumped all along, the
    // player's only every 120 ms.
    std::vector<HostEvent> events;
    std::vector<ClientEvent> got;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    auto last = std::chrono::steady_clock::now() - std::chrono::seconds(1);
    while (got.empty() && std::chrono::steady_clock::now() < end) {
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        if (std::chrono::steady_clock::now() - last >= std::chrono::milliseconds(120)) {
            last = std::chrono::steady_clock::now();
            for (ClientEvent& e : c.service()) {
                got.push_back(std::move(e));
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(!got.empty());
    CHECK(got.front().kind == ClientEvent::Kind::Refused);
    CHECK(got.front().refuse.reason == RefuseReason::Ping);
    CHECK(h.players() == 0);
}

TEST_CASE("The host closing tells its players the game has closed") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Client c;
    std::vector<HostEvent> events;
    REQUIRE(join(h, c, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
    h.close();
    std::vector<ClientEvent> got;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (got.empty() && std::chrono::steady_clock::now() < end) {
        for (ClientEvent& e : c.service()) {
            got.push_back(std::move(e));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(!got.empty());
    CHECK(got.front().kind == ClientEvent::Kind::Lost);
    CHECK(got.front().lost == LostReason::Closed);
}

TEST_CASE("A player whose old connection hasn't timed out yet can join again by the same key") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    std::vector<HostEvent> events;
    auto old = std::make_unique<Client>();
    REQUIRE(join(h, *old, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
    events.clear();
    // Their game crashed: the old connection still looks in to the host.
    Client again;
    const auto answer = join(h, again, player("Osprey", 5), events);
    REQUIRE(answer);
    CHECK(answer->kind == ClientEvent::Kind::Welcomed);
    REQUIRE(events.size() >= 2);
    CHECK(events[0].kind == HostEvent::Kind::Left); // the stale seat made way
    CHECK(events[1].kind == HostEvent::Kind::Joined);
    CHECK(h.players() == 1);
    // Another key with that name is still refused.
    Client other;
    const auto no = join(h, other, player("osprey", 9), events);
    REQUIRE(no);
    CHECK(no->refuse.reason == RefuseReason::Name);
}

TEST_CASE("Two joiners with one name at once: only the first gets in") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Client a;
    Client b;
    REQUIRE(a.join(at(h), player("Wren", 1), "0.1.1", "", 20000));
    REQUIRE(b.join(at(h), player("Wren", 2), "0.1.1", "", 20000));
    std::vector<HostEvent> events;
    std::vector<ClientEvent> got_a;
    std::vector<ClientEvent> got_b;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while ((got_a.empty() || got_b.empty()) && std::chrono::steady_clock::now() < end) {
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        for (ClientEvent& e : a.service()) {
            got_a.push_back(std::move(e));
        }
        for (ClientEvent& e : b.service()) {
            got_b.push_back(std::move(e));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(!got_a.empty());
    REQUIRE(!got_b.empty());
    const int welcomed = (got_a.front().kind == ClientEvent::Kind::Welcomed ? 1 : 0) +
                         (got_b.front().kind == ClientEvent::Kind::Welcomed ? 1 : 0);
    CHECK(welcomed == 1);
    CHECK(h.players() == 1);
}

TEST_CASE("A malformed message from a player in is dropped, and they stay in") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Client c;
    std::vector<HostEvent> events;
    REQUIRE(join(h, c, player("Osprey", 5), events)->kind == ClientEvent::Kind::Welcomed);
    events.clear();
    const std::vector<std::uint8_t> junk = {static_cast<std::uint8_t>(MsgKind::Inputs), 1, 2};
    c.send(Channel::Fast, junk, true);
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (std::chrono::steady_clock::now() < end) { // nothing should come of it
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        (void)c.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(events.empty());
    CHECK(c.in());
    CHECK(h.players() == 1);
}

TEST_CASE("The ping limit: two measured at once for the last seat, only one gets it") {
    Net net;
    Host h;
    HostOptions o = options();
    o.max_players = 2; // the host and one more
    o.ping_limit_ms = 300;
    REQUIRE(h.open(o));
    Client a;
    Client b;
    REQUIRE(a.join(at(h), player("Osprey", 5), "0.1.1", "", 20000));
    REQUIRE(b.join(at(h), player("Wren", 7), "0.1.1", "", 20000));
    std::vector<HostEvent> events;
    std::vector<ClientEvent> got_a;
    std::vector<ClientEvent> got_b;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while ((got_a.empty() || got_b.empty()) && std::chrono::steady_clock::now() < end) {
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        for (ClientEvent& e : a.service()) {
            got_a.push_back(std::move(e));
        }
        for (ClientEvent& e : b.service()) {
            got_b.push_back(std::move(e));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(!got_a.empty());
    REQUIRE(!got_b.empty());
    const int welcomed = (got_a.front().kind == ClientEvent::Kind::Welcomed ? 1 : 0) +
                         (got_b.front().kind == ClientEvent::Kind::Welcomed ? 1 : 0);
    CHECK(welcomed == 1);
    const ClientEvent& no =
        got_a.front().kind == ClientEvent::Kind::Refused ? got_a.front() : got_b.front();
    CHECK(no.kind == ClientEvent::Kind::Refused);
    CHECK(no.refuse.reason == RefuseReason::Full);
    CHECK(h.players() == 1);
}

TEST_CASE("The ping limit: one key joining twice at once ends with one seat, the last in") {
    Net net;
    Host h;
    HostOptions o = options();
    o.ping_limit_ms = 300;
    REQUIRE(h.open(o));
    Client a;
    Client b;
    REQUIRE(a.join(at(h), player("Osprey", 5), "0.1.1", "", 20000));
    REQUIRE(b.join(at(h), player("Osprey", 5), "0.1.1", "", 20000));
    std::vector<HostEvent> events;
    std::vector<ClientEvent> got_a;
    std::vector<ClientEvent> got_b;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while ((got_a.empty() || got_b.empty()) && std::chrono::steady_clock::now() < end) {
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        for (ClientEvent& e : a.service()) {
            got_a.push_back(std::move(e));
        }
        for (ClientEvent& e : b.service()) {
            got_b.push_back(std::move(e));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    // Let the first one's removal settle.
    const auto settle = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
    while (std::chrono::steady_clock::now() < settle) {
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        (void)a.service();
        (void)b.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(h.players() == 1);
}
