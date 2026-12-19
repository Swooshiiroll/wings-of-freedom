#include "net/session.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <utility>

#include "core/ip_list.hpp"
#include "core/slots.hpp"
#include "core/version.hpp"

#include <enet/enet.h>

namespace wof::net {
namespace {

int g_users = 0; // startup() calls not yet shut down

// A disconnect's data: why.
constexpr enet_uint32 kLeaving = 1; // the player left
constexpr enet_uint32 kRemoved = 2; // the host sent them away
constexpr enet_uint32 kClosed = 3;  // the host closed the game
constexpr enet_uint32 kBanned = 4;  // the host sent them away and banned them

constexpr enet_uint32 kHandshakeMs = 10000; // a joiner not in by then is dropped
// Each ENet channel is sealed on its own (net/crypto.hpp).
static_assert(kChannels <= Sealer::kChannelCount);
constexpr std::size_t kMaxPacket = 4u << 20; // a Welcome (tuning and a save) fits well under

// An unreliable packet bigger than one datagram (a busy snapshot) goes as unreliable pieces too:
// without the flag ENet sends those pieces reliably, and a lost one would hold up the next
// snapshots behind it.
ENetPacket* packet(std::span<const std::uint8_t> data, bool reliable) {
    const auto flags = static_cast<enet_uint32>(reliable ? ENET_PACKET_FLAG_RELIABLE
                                                         : ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT);
    return enet_packet_create(data.data(), data.size(), flags);
}

void send_to(ENetPeer* peer, Channel channel, std::span<const std::uint8_t> data, bool reliable) {
    if (peer == nullptr) {
        return;
    }
    ENetPacket* p = packet(data, reliable);
    if (enet_peer_send(peer, static_cast<enet_uint8>(channel), p) < 0) {
        enet_packet_destroy(p); // not connected: ENet didn't take it
    }
}

std::string ip_of(const ENetAddress& a) {
    char buf[64] = {};
    return enet_address_get_host_ip(&a, buf, sizeof buf) == 0 ? std::string(buf) : std::string();
}

} // namespace

bool startup() {
    if (g_users++ == 0 && enet_initialize() != 0) {
        g_users = 0;
        return false;
    }
    return true;
}

void shutdown() {
    if (g_users > 0 && --g_users == 0) {
        enet_deinitialize();
    }
}

std::optional<Address> parse_address(std::string_view text) {
    while (!text.empty() && text.front() == ' ') {
        text.remove_prefix(1);
    }
    while (!text.empty() && text.back() == ' ') {
        text.remove_suffix(1);
    }
    Address a;
    const auto colon = text.rfind(':');
    std::string_view host = text;
    if (colon != std::string_view::npos) {
        const std::string_view port = text.substr(colon + 1);
        if (port.empty() || port.size() > 5 ||
            !std::all_of(port.begin(), port.end(), [](char c) { return c >= '0' && c <= '9'; })) {
            return std::nullopt;
        }
        const int p = std::stoi(std::string(port));
        if (p < 1 || p > 65535) {
            return std::nullopt;
        }
        a.port = static_cast<std::uint16_t>(p);
        host = text.substr(0, colon);
    }
    if (host.empty() || !std::all_of(host.begin(), host.end(), [](char c) {
            return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '.' || c == '-';
        })) {
        return std::nullopt;
    }
    a.host = std::string(host);
    return a;
}

std::string address_text(const Address& a) {
    return a.port == kDefaultPort ? a.host : a.host + ":" + std::to_string(a.port);
}

// --- Host ---------------------------------------------------------------------------------------

namespace {

// Where a connection is in joining.
struct Joiner {
    // Ping: their key checked out, and the host's ping limit measures them before they're in.
    enum class Stage : std::uint8_t { Hello, Proof, Ping, In, Refused } stage = Stage::Hello;
    ENetPeer* peer = nullptr;
    enet_uint32 since_ms = 0; // when it connected
    Hello hello;
    Nonce nonce{};
    Hash record{}; // the join's record (net/crypto.hpp): what the player must sign
    Sealer seal;   // from the Challenge on, every packet both ways
    PeerInfo info;
    bool leaving = false; // said Bye
    bool removed = false; // the host sent it away
    // The ping limit's measure: the round trips so far, and the one on its way.
    std::vector<int> pings;
    enet_uint32 ping_sent_ms = 0;
};

// To a joiner, sealed under its join's keys (nothing before it has them).
void send_sealed(ENetPeer* peer, Channel channel, std::span<const std::uint8_t> data,
                 bool reliable) {
    auto* j = peer != nullptr ? static_cast<Joiner*>(peer->data) : nullptr;
    if (j != nullptr && j->seal.ready()) {
        send_to(peer, channel, j->seal.seal(static_cast<std::uint8_t>(channel), data), reliable);
    }
}

} // namespace

struct Host::Impl {
    ENetHost* host = nullptr;
    HostOptions options;
    std::vector<ENetPeer*> seats; // a player's connection by seat; the host's own (0) is empty
    std::vector<std::unique_ptr<Joiner>> joiners;
    std::uint32_t bots = 0; // the bots' seats (#361 step 3): a bit per seat

    [[nodiscard]] bool bot_seat(std::size_t s) const noexcept {
        return s < 32 && ((bots >> s) & 1u) != 0;
    }

    // A joiner's seat: the first with nobody in it; with none, a random bot's (#361 step 3C,
    // owner: the bot gives it up). -1: every seat is a player's, the game is full.
    [[nodiscard]] int free_seat() const {
        std::vector<int> bot_seats;
        for (std::size_t s = 1; s < seats.size(); ++s) {
            if (seats[s] != nullptr) {
                continue;
            }
            if (!bot_seat(s)) {
                return static_cast<int>(s);
            }
            bot_seats.push_back(static_cast<int>(s));
        }
        if (bot_seats.empty()) {
            return -1;
        }
        const auto pick = random_bytes()[0] % bot_seats.size();
        return bot_seats[pick];
    }

    // A player in (or the host) with this name, other than one with this key.
    [[nodiscard]] bool name_taken(std::string_view name, const PublicKey* key) const {
        if (same_name(name, options.name)) {
            return true;
        }
        return std::any_of(joiners.begin(), joiners.end(), [&](const auto& j) {
            return j->stage == Joiner::Stage::In && same_name(j->info.name, name) &&
                   (key == nullptr || j->info.key != *key);
        });
    }

    // Sealed once the join has its keys (a refusal at the Hello, another version say, can't be).
    void refuse(ENetPeer* peer, Joiner& j, RefuseReason why) {
        j.stage = Joiner::Stage::Refused;
        const std::vector<std::uint8_t> said = encode(Refuse{why, options.version});
        if (j.seal.ready()) {
            send_sealed(peer, Channel::Session, said, true);
        } else {
            send_to(peer, Channel::Session, said, true);
        }
        enet_peer_disconnect_later(peer, 0);
    }

    void forget(Joiner* j) {
        joiners.erase(std::remove_if(joiners.begin(), joiners.end(),
                                     [j](const auto& p) { return p.get() == j; }),
                      joiners.end());
    }

    // A seated player's connection dropped here and now: their seat freed, a Left event.
    void drop_now(Joiner& j, std::vector<HostEvent>& out) {
        seats[static_cast<std::size_t>(j.info.seat)] = nullptr;
        HostEvent left;
        left.kind = HostEvent::Kind::Left;
        left.seat = j.info.seat;
        left.info = j.info;
        out.push_back(std::move(left));
        ENetPeer* peer = j.peer;
        peer->data = nullptr;
        enet_peer_disconnect_now(peer, kRemoved);
        forget(&j);
    }

    [[nodiscard]] LanReply lan_reply() const {
        LanReply r;
        r.version = options.version;
        r.host = options.name;
        r.mode = options.mode;
        // The players in, and the bots: the most players counts both (#361, owner).
        int in = 1;
        for (std::size_t s = 1; s < seats.size(); ++s) {
            in += seats[s] != nullptr || bot_seat(s) ? 1 : 0;
        }
        r.players = static_cast<std::uint8_t>(in);
        r.max_players = static_cast<std::uint8_t>(options.max_players);
        r.password = !options.password.empty();
        r.port = host != nullptr ? host->address.port : options.port;
        r.save = options.save;
        return r;
    }

    void on_hello(ENetPeer* peer, Joiner& j, std::span<const std::uint8_t> msg);
    void on_proof(ENetPeer* peer, Joiner& j, enet_uint8 channel,
                  std::span<const std::uint8_t> sealed, std::vector<HostEvent>& out);
    // The ping limit (design/multiplayer.md, The host's powers): kPingChecks pings, one at a time,
    // judged on the middle one.
    void send_ping(ENetPeer* peer, Joiner& j) {
        j.ping_sent_ms = enet_time_get();
        send_sealed(peer, Channel::Session,
                    encode(PingCheck{static_cast<std::uint8_t>(j.pings.size())}), true);
    }
    void on_ping(ENetPeer* peer, Joiner& j, enet_uint8 channel,
                 std::span<const std::uint8_t> sealed, std::vector<HostEvent>& out);
    // In: a seat, the Welcome, and a Joined event (or Full, or Name, if that changed meanwhile).
    void let_in(ENetPeer* peer, Joiner& j, std::vector<HostEvent>& out);
    void on_receive(ENetPeer* peer, enet_uint8 channel, std::span<const std::uint8_t> sealed,
                    std::vector<HostEvent>& out);
};

namespace {

// The hosts open now, for the LAN answer (ENet's intercept has no room for our own pointer).
std::vector<std::pair<ENetHost*, Host::Impl*>> g_hosts;

// Answers a status question (a saved server's, or the LAN list's) on the game's own port; anything
// else goes on to ENet. From anywhere, the internet too (#388, owner 2026-12-18), but not to an IP
// the host's lists keep out (HostOptions::answers). The question is padded to the answer's size
// (kLanQueryBytes), so a forged sender can't use the answer to multiply traffic at someone.
int ENET_CALLBACK intercept(ENetHost* h, ENetEvent* /*event*/) {
    const std::span<const std::uint8_t> msg(h->receivedData, h->receivedDataLength);
    if (!decode_lan_query(msg)) {
        return 0;
    }
    for (const auto& [host, impl] : g_hosts) {
        if (host == h) {
            if (impl->options.answers && !impl->options.answers(ip_of(h->receivedAddress))) {
                return 1; // swallowed: kept out, the host shows OFFLINE to them
            }
            const std::vector<std::uint8_t> reply = encode(impl->lan_reply());
            ENetBuffer buf;
            buf.data = const_cast<std::uint8_t*>(reply.data());
            buf.dataLength = reply.size();
            enet_socket_send(h->socket, &h->receivedAddress, &buf, 1);
        }
    }
    return 1;
}

} // namespace

void Host::Impl::on_hello(ENetPeer* peer, Joiner& j, std::span<const std::uint8_t> msg) {
    Hello hello;
    if (!decode(msg, hello)) {
        // Another layout: a newer (or older) game. Its first fields still say which.
        std::uint32_t protocol = 0;
        std::string version;
        if (peek_hello(msg, protocol, version)) {
            refuse(peer, j,
                   protocol != kNetProtocol ? RefuseReason::Protocol : RefuseReason::Version);
        } else {
            enet_peer_disconnect(peer, 0);
        }
        return;
    }
    if (hello.protocol != kNetProtocol) {
        refuse(peer, j, RefuseReason::Protocol);
    } else if (!play_together(hello.version, options.version)) {
        // Another version; a stable and its fixes play together (#386).
        refuse(peer, j, RefuseReason::Version);
    } else if (check_slot_name(hello.name, {}) != NameProblem::None ||
               name_taken(hello.name, &hello.key)) {
        refuse(peer, j, RefuseReason::Name);
    } else if (free_seat() < 0 &&
               std::none_of(joiners.begin(), joiners.end(), [&](const auto& other) {
                   return other->stage == Joiner::Stage::In && other->info.key == hello.key;
               })) {
        refuse(peer, j, RefuseReason::Full);
    } else {
        // The Challenge, signed by the host's own key, and the join's keys (design/multiplayer.md,
        // The secure connection). A one-time key that makes no secret isn't a real game's.
        j.hello = hello;
        j.nonce = random_bytes();
        OneTime mine = one_time();
        std::optional<HostSide> side =
            host_side(options.keys, hello, j.nonce, !options.password.empty(), mine);
        net::forget(mine); // (not Impl::forget, which drops a joiner)
        if (!side) {
            enet_peer_disconnect(peer, 0);
            return;
        }
        j.record = side->record;
        j.seal.start(side->keys, true);
        net::forget(side->keys);
        j.stage = Joiner::Stage::Proof;
        send_to(peer, Channel::Session, encode(side->challenge), true);
    }
}

void Host::Impl::on_proof(ENetPeer* peer, Joiner& j, enet_uint8 channel,
                          std::span<const std::uint8_t> sealed, std::vector<HostEvent>& out) {
    // Sealed under the join's keys, on the session's channel: anything else wasn't sealed by the
    // one who said Hello (a relay passing it on can't), and is dropped as the joined player's
    // would be. A joiner that never proves itself is dropped at the deadline (kHandshakeMs).
    std::vector<std::uint8_t> msg;
    if (channel != static_cast<enet_uint8>(Channel::Session) ||
        !j.seal.open(channel, sealed, msg)) {
        return;
    }
    Proof proof;
    if (!decode(msg, proof)) {
        enet_peer_disconnect(peer, 0);
        return;
    }
    // Signed over this join's record: one a relay put its own one-time key into isn't.
    if (!proof_checks(j.hello.key, proof, j.record)) {
        refuse(peer, j, RefuseReason::BadProof);
        return;
    }
    if (!options.password.empty() &&
        !same_hash(proof.password, password_hash(options.password, j.nonce))) {
        refuse(peer, j, RefuseReason::Password);
        return;
    }
    // Again now the key is proved: a name another joiner took meanwhile.
    if (name_taken(j.hello.name, &j.hello.key)) {
        refuse(peer, j, RefuseReason::Name);
        return;
    }
    // (A seat is found at let_in: their old connection, if they have one, makes way only then.)
    const bool rejoining =
        std::any_of(joiners.begin(), joiners.end(), [&](const std::unique_ptr<Joiner>& other) {
            return other.get() != &j && other->stage == Joiner::Stage::In &&
                   other->info.key == j.hello.key;
        });
    const int seat = free_seat();
    if (seat < 0 && !rejoining) {
        refuse(peer, j, RefuseReason::Full);
        return;
    }
    PeerInfo info{seat, j.hello.name, j.hello.key, ip_of(peer->address)};
    if (options.admit) {
        if (const std::optional<RefuseReason> why = options.admit(info)) {
            refuse(peer, j, *why);
            return;
        }
    }
    j.info = info;
    if (options.ping_limit_ms > 0) { // measured first (owner: once, as they join)
        j.stage = Joiner::Stage::Ping;
        send_ping(peer, j);
        return;
    }
    let_in(peer, j, out);
}

void Host::Impl::on_ping(ENetPeer* peer, Joiner& j, enet_uint8 channel,
                         std::span<const std::uint8_t> sealed, std::vector<HostEvent>& out) {
    std::vector<std::uint8_t> msg;
    PingCheck back;
    if (channel != static_cast<enet_uint8>(Channel::Session) ||
        !j.seal.open(channel, sealed, msg) || !decode(msg, back) || back.n != j.pings.size()) {
        return; // not the answer to the ping on its way: dropped
    }
    j.pings.push_back(static_cast<int>(enet_time_get() - j.ping_sent_ms));
    if (j.pings.size() < static_cast<std::size_t>(kPingChecks)) {
        send_ping(peer, j);
        return;
    }
    if (ping_over(j.pings, options.ping_limit_ms)) {
        refuse(peer, j, RefuseReason::Ping);
        return;
    }
    let_in(peer, j, out);
}

void Host::Impl::let_in(ENetPeer* peer, Joiner& j, std::vector<HostEvent>& out) {
    // The same key already in: that's this player's old connection, gone stale (their game
    // crashed, say). It makes way for the new one, now that the new one is let in (two joining
    // with one key at once: the last in has it).
    for (const auto& other : joiners) {
        if (other.get() != &j && other->stage == Joiner::Stage::In &&
            other->info.key == j.info.key) {
            drop_now(*other, out);
            break;
        }
    }
    // (While their ping was measured, the last seat may have gone, or their name.)
    const int seat = free_seat();
    if (seat < 0) {
        refuse(peer, j, RefuseReason::Full);
        return;
    }
    if (name_taken(j.info.name, &j.info.key)) {
        refuse(peer, j, RefuseReason::Name);
        return;
    }
    j.info.seat = seat;
    seats[static_cast<std::size_t>(seat)] = peer;
    j.stage = Joiner::Stage::In;
    Welcome welcome;
    welcome.seat = static_cast<std::uint8_t>(seat);
    welcome.max_players = static_cast<std::uint8_t>(options.max_players);
    welcome.tuning = options.tuning;
    welcome.save = options.save_for ? options.save_for(j.info) : std::string();
    send_sealed(peer, Channel::Session, encode(welcome), true);
    HostEvent e;
    e.kind = HostEvent::Kind::Joined;
    e.seat = seat;
    e.info = j.info;
    out.push_back(std::move(e));
}

void Host::Impl::on_receive(ENetPeer* peer, enet_uint8 channel,
                            std::span<const std::uint8_t> sealed, std::vector<HostEvent>& out) {
    auto* j = static_cast<Joiner*>(peer->data);
    if (j == nullptr) {
        return;
    }
    switch (j->stage) {
    case Joiner::Stage::Hello:
        on_hello(peer, *j, sealed); // (not sealed yet: there are no keys)
        return;
    case Joiner::Stage::Proof:
        on_proof(peer, *j, channel, sealed, out);
        return;
    case Joiner::Stage::Ping:
        on_ping(peer, *j, channel, sealed, out);
        return;
    case Joiner::Stage::In: {
        // Sealed: one forged, damaged or replayed is dropped, as a lost one would be.
        std::vector<std::uint8_t> opened;
        if (!j->seal.open(channel, sealed, opened)) {
            return;
        }
        const std::span<const std::uint8_t> msg(opened);
        HostEvent e;
        e.seat = j->info.seat;
        e.info = j->info;
        e.channel = static_cast<Channel>(channel);
        if (msg_kind(msg) == MsgKind::Inputs) {
            if (!decode(msg, e.inputs)) {
                return; // a bad one is dropped, as a lost one would be
            }
            e.kind = HostEvent::Kind::Inputs;
        } else if (msg_kind(msg) == MsgKind::Bye) {
            j->leaving = true;
            return;
        } else {
            e.kind = HostEvent::Kind::Data;
            e.data.assign(msg.begin(), msg.end());
        }
        out.push_back(std::move(e));
        return;
    }
    case Joiner::Stage::Refused:
        return;
    }
}

Host::Host() : impl_(std::make_unique<Impl>()) {}

Host::~Host() {
    close();
}

bool Host::open(const HostOptions& options) {
    close();
    Impl& m = *impl_;
    m.options = options;
    m.options.max_players = std::clamp(options.max_players, 1, 64);
    if (m.options.keys.public_key == PublicKey{}) {
        m.options.keys = key_pair(random_bytes()); // none given: a new one for this game
    }
    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = options.port;
    // Room for every seat, and a few more connections to refuse politely.
    m.host = enet_host_create(&address, static_cast<std::size_t>(m.options.max_players) + 4,
                              kChannels, 0, 0);
    if (m.host == nullptr) {
        return false;
    }
    // One address can't hold every slot, and nobody buffers more than a game needs.
    m.host->duplicatePeers = static_cast<std::size_t>(m.options.max_players);
    m.host->maximumPacketSize = kMaxPacket;
    m.host->maximumWaitingData = kMaxPacket;
    m.host->intercept = intercept;
    g_hosts.emplace_back(m.host, &m);
    m.seats.assign(static_cast<std::size_t>(m.options.max_players), nullptr);
    m.bots = 0;
    return true;
}

void Host::close() {
    Impl& m = *impl_;
    if (m.host == nullptr) {
        return;
    }
    // Everyone connected, seated or still joining, is told the game has closed.
    for (std::size_t i = 0; i < m.host->peerCount; ++i) {
        ENetPeer* peer = &m.host->peers[i];
        if (peer->state != ENET_PEER_STATE_DISCONNECTED) {
            peer->data = nullptr;
            enet_peer_disconnect_now(peer, kClosed);
        }
    }
    g_hosts.erase(std::remove_if(g_hosts.begin(), g_hosts.end(),
                                 [&m](const auto& p) { return p.first == m.host; }),
                  g_hosts.end());
    enet_host_destroy(m.host);
    m.host = nullptr;
    m.seats.clear();
    m.joiners.clear();
}

bool Host::is_open() const noexcept {
    return impl_->host != nullptr;
}

std::uint16_t Host::port() const noexcept {
    return impl_->host != nullptr ? impl_->host->address.port : 0;
}

std::vector<HostEvent> Host::service() {
    Impl& m = *impl_;
    std::vector<HostEvent> out;
    ENetEvent e;
    while (m.host != nullptr && enet_host_service(m.host, &e, 0) > 0) {
        switch (e.type) {
        case ENET_EVENT_TYPE_CONNECT: {
            auto j = std::make_unique<Joiner>();
            j->peer = e.peer;
            j->since_ms = enet_time_get();
            e.peer->data = j.get();
            m.joiners.push_back(std::move(j));
            enet_peer_timeout(e.peer, 0, m.options.timeout_ms, m.options.timeout_ms);
            break;
        }
        case ENET_EVENT_TYPE_RECEIVE:
            m.on_receive(e.peer, e.channelID,
                         std::span<const std::uint8_t>(e.packet->data, e.packet->dataLength), out);
            enet_packet_destroy(e.packet);
            break;
        case ENET_EVENT_TYPE_DISCONNECT: {
            auto* j = static_cast<Joiner*>(e.peer->data);
            if (j != nullptr && j->stage == Joiner::Stage::In) {
                m.seats[static_cast<std::size_t>(j->info.seat)] = nullptr;
                HostEvent left;
                left.kind = HostEvent::Kind::Left;
                left.seat = j->info.seat;
                left.info = j->info;
                // Silent past the time-out, rather than leaving or being sent away (ENet gives a
                // disconnect the host made itself data 0, so `removed` is kept here).
                left.timed_out = !j->leaving && !j->removed && e.data != kLeaving;
                out.push_back(std::move(left));
            }
            m.forget(j);
            e.peer->data = nullptr;
            break;
        }
        case ENET_EVENT_TYPE_NONE:
            break;
        }
    }
    // A joiner not in by the deadline (connected, then nothing) gives its place back.
    if (m.host != nullptr) {
        const enet_uint32 now = enet_time_get();
        std::vector<Joiner*> late;
        for (const auto& j : m.joiners) {
            if ((j->stage == Joiner::Stage::Hello || j->stage == Joiner::Stage::Proof ||
                 j->stage == Joiner::Stage::Ping) &&
                now - j->since_ms > kHandshakeMs) {
                late.push_back(j.get());
            }
        }
        for (Joiner* j : late) {
            if (j->stage == Joiner::Stage::Ping) {
                // Their key checked out but their pings never came back in time: too slow for
                // the host's limit, and told so (sealed), rather than dropped unsaid.
                m.refuse(j->peer, *j, RefuseReason::Ping);
                continue;
            }
            j->peer->data = nullptr;
            enet_peer_disconnect_now(j->peer, 0);
            m.forget(j);
        }
    }
    return out;
}

void Host::send(int seat, Channel channel, std::span<const std::uint8_t> data, bool reliable) {
    const Impl& m = *impl_;
    if (seat > 0 && static_cast<std::size_t>(seat) < m.seats.size()) {
        send_sealed(m.seats[static_cast<std::size_t>(seat)], channel, data, reliable);
    }
}

void Host::broadcast(Channel channel, std::span<const std::uint8_t> data, bool reliable) {
    for (ENetPeer* peer : impl_->seats) { // sealed for each under its own keys
        send_sealed(peer, channel, data, reliable);
    }
}

void Host::remove(int seat, bool banned) {
    Impl& m = *impl_;
    if (seat <= 0 || static_cast<std::size_t>(seat) >= m.seats.size()) {
        return;
    }
    ENetPeer* peer = m.seats[static_cast<std::size_t>(seat)];
    if (peer == nullptr) {
        return;
    }
    if (auto* j = static_cast<Joiner*>(peer->data); j != nullptr) {
        j->removed = true;
    }
    enet_peer_disconnect(peer, banned ? kBanned : kRemoved);
}

int Host::ping_ms(int seat) const noexcept {
    const Impl& m = *impl_;
    if (seat <= 0 || static_cast<std::size_t>(seat) >= m.seats.size() ||
        m.seats[static_cast<std::size_t>(seat)] == nullptr) {
        return -1;
    }
    return static_cast<int>(m.seats[static_cast<std::size_t>(seat)]->roundTripTime);
}

int Host::players() const noexcept {
    return static_cast<int>(std::count_if(impl_->seats.begin(), impl_->seats.end(),
                                          [](ENetPeer* p) { return p != nullptr; }));
}

void Host::set_bot_seats(std::uint32_t bots) noexcept {
    impl_->bots = bots & ~1u; // (never the host's own seat)
}

// --- Client -------------------------------------------------------------------------------------

struct Client::Impl {
    enum class Stage : std::uint8_t { Off, Connecting, Challenge, Welcome, In, Done };
    ENetHost* host = nullptr;
    ENetPeer* peer = nullptr;
    Stage stage = Stage::Off;
    Player me;
    std::string version;
    std::string password;
    std::uint32_t timeout_ms = 20000;
    OneTime mine; // this join's one-time key, until the Challenge
    Hello hello;  // as sent: the join's record holds it
    Sealer seal;  // from the Proof on, every packet both ways

    // The join over (left, lost, refused): its keys wiped.
    void forget_keys() noexcept {
        forget(mine);
        seal.reset();
    }

    void end() {
        if (host != nullptr) {
            enet_host_destroy(host);
        }
        host = nullptr;
        peer = nullptr;
    }
};

Client::Client() : impl_(std::make_unique<Impl>()) {}

Client::~Client() {
    leave();
    impl_->end();
}

bool Client::join(const Address& to, const Player& me, std::string version, std::string password,
                  std::uint32_t timeout_ms) {
    Impl& m = *impl_;
    leave();
    m.end();
    ENetAddress address;
    // An IPv4 address is read as one, never asked of DNS (Windows' resolver may try); only a host
    // name (the command line's --join NAME) is looked up here, waiting (#388).
    if (enet_address_set_host_ip(&address, to.host.c_str()) != 0 &&
        enet_address_set_host(&address, to.host.c_str()) != 0) {
        return false;
    }
    address.port = to.port;
    m.host = enet_host_create(nullptr, 1, kChannels, 0, 0);
    if (m.host == nullptr) {
        return false;
    }
    m.peer = enet_host_connect(m.host, &address, kChannels, 0);
    if (m.peer == nullptr) {
        m.end();
        return false;
    }
    enet_peer_timeout(m.peer, 0, timeout_ms, timeout_ms);
    m.me = me;
    m.version = std::move(version);
    m.password = std::move(password);
    m.timeout_ms = timeout_ms;
    m.mine = one_time();
    m.seal.reset(); // nothing is sealed until the Challenge brings the join's keys
    m.stage = Impl::Stage::Connecting;
    return true;
}

void Client::leave() {
    Impl& m = *impl_;
    if (m.peer != nullptr && m.stage != Impl::Stage::Done) {
        // A Bye first, then the disconnect: if that one datagram is lost, the Bye still says it.
        if (m.stage == Impl::Stage::In) {
            send_to(m.peer, Channel::Session,
                    m.seal.seal(static_cast<std::uint8_t>(Channel::Session), encode_bye()), false);
            enet_host_flush(m.host);
        }
        enet_peer_disconnect(m.peer, kLeaving);
        enet_host_flush(m.host);
    }
    m.stage = Impl::Stage::Done;
    m.forget_keys();
}

std::vector<ClientEvent> Client::service() {
    Impl& m = *impl_;
    std::vector<ClientEvent> out;
    ENetEvent e;
    while (m.host != nullptr && enet_host_service(m.host, &e, 0) > 0) {
        switch (e.type) {
        case ENET_EVENT_TYPE_CONNECT: {
            enet_peer_timeout(e.peer, 0, m.timeout_ms, m.timeout_ms);
            m.hello = Hello{};
            m.hello.version = m.version;
            m.hello.name = m.me.name;
            m.hello.key = m.me.keys.public_key;
            m.hello.exchange = m.mine.public_key;
            send_to(e.peer, Channel::Session, encode(m.hello), true);
            m.stage = Impl::Stage::Challenge;
            break;
        }
        case ENET_EVENT_TYPE_RECEIVE: {
            const std::span<const std::uint8_t> raw(e.packet->data, e.packet->dataLength);
            // From the Proof on, everything is sealed: one that doesn't open (forged, damaged,
            // replayed) is dropped. Before it, only the Challenge or a refusal at the Hello.
            std::vector<std::uint8_t> opened;
            const bool sealed = m.stage == Impl::Stage::Welcome || m.stage == Impl::Stage::In;
            if (sealed && !m.seal.open(e.channelID, raw, opened)) {
                enet_packet_destroy(e.packet);
                break;
            }
            const std::span<const std::uint8_t> msg =
                sealed ? std::span<const std::uint8_t>(opened) : raw;
            Refuse refuse;
            if ((m.stage == Impl::Stage::Challenge || m.stage == Impl::Stage::Welcome) &&
                decode(msg, refuse)) {
                ClientEvent r;
                r.kind = ClientEvent::Kind::Refused;
                r.refuse = refuse;
                out.push_back(std::move(r));
                m.stage = Impl::Stage::Done;
                m.forget_keys();
            } else if (m.stage == Impl::Stage::Challenge) {
                Challenge challenge;
                if (decode(msg, challenge)) {
                    // The host's signature over this join's record, and the join's keys
                    // (design/multiplayer.md, The secure connection).
                    std::optional<PlayerSide> side =
                        player_side(m.me.keys, m.mine, m.hello, challenge, m.password);
                    forget(m.mine);
                    if (!side) {
                        // Not the record the host signed: someone in between changed it.
                        ClientEvent lost;
                        lost.kind = ClientEvent::Kind::Lost;
                        lost.lost = LostReason::Unproved;
                        out.push_back(std::move(lost));
                        m.stage = Impl::Stage::Done;
                        m.forget_keys();
                        enet_peer_disconnect(e.peer, kLeaving);
                    } else {
                        m.seal.start(side->keys, false);
                        forget(side->keys);
                        send_to(e.peer, Channel::Session,
                                m.seal.seal(static_cast<std::uint8_t>(Channel::Session),
                                            encode(side->proof)),
                                true);
                        m.stage = Impl::Stage::Welcome;
                    }
                }
            } else if (m.stage == Impl::Stage::Welcome) {
                Welcome welcome;
                PingCheck ping;
                if (decode(msg, ping)) {
                    // The host's ping limit measuring us: straight back.
                    send_to(e.peer, Channel::Session,
                            m.seal.seal(static_cast<std::uint8_t>(Channel::Session), encode(ping)),
                            true);
                    enet_host_flush(m.host);
                } else if (decode(msg, welcome)) {
                    ClientEvent w;
                    w.kind = ClientEvent::Kind::Welcomed;
                    w.welcome = std::move(welcome);
                    out.push_back(std::move(w));
                    m.stage = Impl::Stage::In;
                }
            } else if (m.stage == Impl::Stage::In) {
                ClientEvent d;
                d.kind = ClientEvent::Kind::Data;
                d.channel = static_cast<Channel>(e.channelID);
                d.data.assign(msg.begin(), msg.end());
                out.push_back(std::move(d));
            }
            enet_packet_destroy(e.packet);
            break;
        }
        case ENET_EVENT_TYPE_DISCONNECT:
            if (m.stage != Impl::Stage::Done) {
                ClientEvent lost;
                lost.kind = ClientEvent::Kind::Lost;
                // Never connected at all (still Connecting): nothing there answered. (A join
                // whose Proof the host couldn't open, someone in between, ends here too, after the
                // host's deadline: told apart from a time-out it can't be, as ENet gives both
                // data 0.)
                lost.lost = m.stage == Impl::Stage::Connecting ? LostReason::NoAnswer
                            : e.data == kRemoved               ? LostReason::Removed
                            : e.data == kBanned                ? LostReason::Banned
                            : e.data == kClosed                ? LostReason::Closed
                                                               : LostReason::TimedOut;
                out.push_back(std::move(lost));
            }
            m.stage = Impl::Stage::Done;
            m.peer = nullptr;
            m.forget_keys();
            break;
        case ENET_EVENT_TYPE_NONE:
            break;
        }
    }
    return out;
}

void Client::send(Channel channel, std::span<const std::uint8_t> data, bool reliable) {
    Impl& m = *impl_;
    if (m.stage == Impl::Stage::In) {
        send_to(m.peer, channel, m.seal.seal(static_cast<std::uint8_t>(channel), data), reliable);
    }
}

bool Client::in() const noexcept {
    return impl_->stage == Impl::Stage::In && impl_->peer != nullptr;
}

int Client::ping_ms() const noexcept {
    return impl_->peer != nullptr ? static_cast<int>(impl_->peer->roundTripTime) : -1;
}

} // namespace wof::net

namespace wof::net {

void Host::flush() {
    if (impl_->host != nullptr) {
        enet_host_flush(impl_->host);
    }
}

void Client::flush() {
    if (impl_->host != nullptr) {
        enet_host_flush(impl_->host);
    }
}

} // namespace wof::net
