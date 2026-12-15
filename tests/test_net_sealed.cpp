#include <algorithm>
#include <array>
#include <chrono>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <vector>

#include "core/net_msg.hpp"
#include "core/world.hpp"
#include "net/crypto.hpp"
#include "net/game_link.hpp"
#include "net/session.hpp"

#include <doctest/doctest.h>
#include <enet/enet.h>

using namespace wof;
using namespace wof::net;

// The secure connection at work in the session (design/multiplayer.md, The network; #338): a raw
// ENet peer sends what no real game would, and the host and the player's game turn it away.

namespace {

struct Net {
    Net() { REQUIRE(startup()); }
    ~Net() { shutdown(); }
};

net::KeyPair keys(std::uint8_t fill) {
    std::array<std::uint8_t, 32> seed{};
    seed.fill(fill);
    return key_pair(seed);
}

HostOptions options() {
    HostOptions o;
    o.port = 0;
    o.max_players = 4;
    o.version = "0.1.1";
    o.name = "KESTREL";
    o.tuning = "format = 43\n";
    return o;
}

// One packet in, and the channel it came on.
struct Packet {
    enet_uint8 channel = 0;
    std::vector<std::uint8_t> data;
};

// An ENet end with none of the game's rules: it sends exactly what it's told.
struct Raw {
    ENetHost* host = nullptr;
    ENetPeer* peer = nullptr; // the one it's talking to
    bool connected = false;
    std::vector<Packet> in;

    // A player's end, connecting to `port`; or (`port` 0) a host's end, listening.
    explicit Raw(std::uint16_t port) {
        ENetAddress a;
        enet_address_set_host(&a, "127.0.0.1");
        if (port == 0) {
            a.port = 0;
            host = enet_host_create(&a, 4, kChannels, 0, 0);
        } else {
            a.port = port;
            host = enet_host_create(nullptr, 1, kChannels, 0, 0);
            peer = enet_host_connect(host, &a, kChannels, 0);
        }
        REQUIRE(host != nullptr);
    }
    ~Raw() {
        if (host != nullptr) {
            enet_host_destroy(host);
        }
    }
    Raw(const Raw&) = delete;
    Raw& operator=(const Raw&) = delete;

    void service() {
        ENetEvent e;
        while (enet_host_service(host, &e, 0) > 0) {
            if (e.type == ENET_EVENT_TYPE_CONNECT) {
                connected = true;
                peer = e.peer;
            } else if (e.type == ENET_EVENT_TYPE_RECEIVE) {
                in.push_back({e.channelID,
                              std::vector<std::uint8_t>(e.packet->data,
                                                        e.packet->data + e.packet->dataLength)});
                enet_packet_destroy(e.packet);
            } else if (e.type == ENET_EVENT_TYPE_DISCONNECT) {
                connected = false;
            }
        }
    }

    void send(Channel channel, std::span<const std::uint8_t> data, bool reliable) {
        ENetPacket* p = enet_packet_create(data.data(), data.size(),
                                           reliable ? ENET_PACKET_FLAG_RELIABLE
                                                    : ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT);
        if (enet_peer_send(peer, static_cast<enet_uint8>(channel), p) < 0) {
            enet_packet_destroy(p);
        }
        enet_host_flush(host);
    }

    std::uint16_t port() const { return host->address.port; }
};

// Pumps the host and the raw end until `done`, or five seconds.
void pump(Host& h, std::vector<HostEvent>& events, Raw& raw, const std::function<bool()>& done,
          double seconds = 5.0) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (!done() && std::chrono::steady_clock::now() < end) {
        for (HostEvent& e : h.service()) {
            events.push_back(std::move(e));
        }
        raw.service();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

bool any_of(const std::vector<HostEvent>& events, HostEvent::Kind kind) {
    return std::any_of(events.begin(), events.end(),
                       [kind](const HostEvent& e) { return e.kind == kind; });
}

Hello hello_of(const net::KeyPair& me, const OneTime& mine) {
    Hello h;
    h.version = "0.1.1";
    h.name = "WREN";
    h.key = me.public_key;
    h.exchange = mine.public_key;
    return h;
}

// Up to the host's Challenge to `hello`.
std::optional<Challenge> knock(Host& h, std::vector<HostEvent>& events, Raw& raw,
                               const Hello& hello) {
    pump(h, events, raw, [&] { return raw.connected; });
    REQUIRE(raw.connected);
    raw.send(Channel::Session, encode(hello), true);
    pump(h, events, raw, [&] { return !raw.in.empty(); });
    Challenge c;
    if (raw.in.empty() || !decode(raw.in.front().data, c)) {
        return std::nullopt;
    }
    raw.in.erase(raw.in.begin());
    return c;
}

} // namespace

TEST_CASE("A Proof sent unsealed (an older game's way) never gets the joiner in") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Raw raw(h.port());
    std::vector<HostEvent> events;
    const net::KeyPair wren = keys(2);
    const OneTime mine = one_time();
    const Hello hello = hello_of(wren, mine);
    const std::optional<Challenge> c = knock(h, events, raw, hello);
    REQUIRE(c);
    const std::optional<PlayerSide> side = player_side(wren, mine, hello, *c, "");
    REQUIRE(side);
    raw.send(Channel::Session, encode(side->proof), true); // the real Proof, but open
    pump(h, events, raw, [] { return false; }, 0.5);
    CHECK_FALSE(any_of(events, HostEvent::Kind::Joined));
    CHECK(h.players() == 0);
}

TEST_CASE("A seated player's packets that aren't sealed under the join's keys are dropped") {
    Net net;
    Host h;
    REQUIRE(h.open(options()));
    Raw raw(h.port());
    std::vector<HostEvent> events;
    const net::KeyPair wren = keys(2);
    const OneTime mine = one_time();
    const Hello hello = hello_of(wren, mine);
    const std::optional<Challenge> c = knock(h, events, raw, hello);
    REQUIRE(c);
    const std::optional<PlayerSide> side = player_side(wren, mine, hello, *c, "");
    REQUIRE(side);
    Sealer seal;
    seal.start(side->keys, false);
    raw.send(Channel::Session, seal.seal(0, encode(side->proof)), true);
    pump(h, events, raw, [&] { return !raw.in.empty(); });
    REQUIRE_FALSE(raw.in.empty());
    std::vector<std::uint8_t> opened;
    REQUIRE(seal.open(raw.in.front().channel, raw.in.front().data, opened));
    Welcome w;
    REQUIRE(decode(opened, w));
    CHECK(w.seat == 1);
    CHECK(any_of(events, HostEvent::Kind::Joined));
    // In: a command sent open, as a forger on the network would, is dropped...
    Inputs inputs;
    inputs.first = 1;
    inputs.commands = {InputCommand{}};
    events.clear();
    raw.send(Channel::Fast, encode(inputs), false);
    std::vector<std::uint8_t> junk = seal.seal(2, encode(inputs));
    junk[10] ^= 0x01u; // damaged on the way
    raw.send(Channel::Fast, junk, false);
    pump(h, events, raw, [] { return false; }, 0.3);
    CHECK_FALSE(any_of(events, HostEvent::Kind::Inputs));
    CHECK(h.players() == 1); // and the player stays in
    // ...and the same sealed comes through.
    raw.send(Channel::Fast, seal.seal(2, encode(inputs)), false);
    pump(h, events, raw, [&] { return any_of(events, HostEvent::Kind::Inputs); });
    CHECK(any_of(events, HostEvent::Kind::Inputs));
}

TEST_CASE("A Challenge changed on the way stops the join: THE HOST DIDN'T PROVE ITS KEY") {
    Net net;
    Raw fake(0); // a "host" that changes its Challenge's one-time key after signing
    JoinLink link;
    Rules rules;
    const net::KeyPair wren = keys(2);
    REQUIRE(link.join(Address{"127.0.0.1", fake.port()}, Player{"WREN", wren}, "0.1.1", "", 20000));
    std::vector<JoinNews> news;
    bool challenged = false;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (news.empty() && std::chrono::steady_clock::now() < end) {
        for (JoinNews& n : link.service(rules)) {
            news.push_back(std::move(n));
        }
        fake.service();
        if (!challenged && !fake.in.empty()) {
            Hello hello;
            REQUIRE(decode(fake.in.front().data, hello));
            const std::optional<HostSide> side =
                host_side(keys(9), hello, random_bytes(), false, one_time());
            REQUIRE(side);
            Challenge changed = side->challenge;
            changed.exchange[0] ^= 0x01u;
            fake.send(Channel::Session, encode(changed), true);
            challenged = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE(news.size() == 1);
    CHECK(news[0].kind == JoinNews::Kind::Lost);
    CHECK(news[0].text == "THE HOST DIDN'T PROVE ITS KEY");
    CHECK_FALSE(link.in());
    // No Proof went out to it.
    fake.in.clear();
    for (int i = 0; i < 50; ++i) {
        fake.service();
        (void)link.service(rules);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(fake.in.empty());
}
