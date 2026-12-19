#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/net_msg.hpp"
#include "net/crypto.hpp"

namespace wof::net {

// Multiplayer's sessions over ENet (design/multiplayer.md, The network): a host the players join,
// and a player's link to it. Each is pumped from the game's main thread (service(), which never
// waits) and hands back what happened as events. No SDL: the server program (phase 4) uses them
// too.

// ENet's channels: reliable for the session and the lobby, reliable for each tick's events,
// unreliable (and sequenced) for snapshots and inputs.
enum class Channel : std::uint8_t { Session = 0, Events = 1, Fast = 2 };
inline constexpr std::size_t kChannels = 3;

// Starts and stops ENet for the program (counted, so tests and the game can both call it).
bool startup();
void shutdown();

// "host" or "host:port" (an IPv4 address or a name), the port defaulting to kDefaultPort.
struct Address {
    std::string host;
    std::uint16_t port = kDefaultPort;
};
[[nodiscard]] std::optional<Address> parse_address(std::string_view text);
// And back, as a player would type it: the port only when it isn't the default.
[[nodiscard]] std::string address_text(const Address& a);

// Someone who has proved their key and been let in.
struct PeerInfo {
    int seat = -1;
    std::string name;
    PublicKey key{};
    std::string ip;
};

struct HostOptions {
    std::uint16_t port = kDefaultPort; // 0: any free port (tests)
    int max_players = 8;               // the host's own seat (0) included
    std::string version;               // this game's: a player with another is refused
    std::string password;              // empty: none
    std::string name;                  // the host's pilot name, for its status answer
    std::string save{};                // the co-op save it plays, for its status answer
    // The host's own key (its multiplayer key), which signs each join; none: a new one for the
    // game.
    KeyPair keys;
    std::uint8_t mode = 0;            // its MpMode (core/mp_screens.hpp), for its status
    std::uint32_t timeout_ms = 20000; // a player silent this long drops out (net.timeout_s)
    std::string tuning;               // sent to each player at Welcome
    // Who may come in, once their key checks out: nothing to let them in, or why not (a ban, the
    // whitelist, a taken name: the game's rules). Optional.
    std::function<std::optional<RefuseReason>(const PeerInfo&)> admit;
    // Their multiplayer save there, as text, for Welcome. Optional.
    std::function<std::string(const PeerInfo&)> save_for;
    // The ping limit in ms (0: none): judged once, as a player joins, on the middle of
    // kPingChecks pings sent after their key checks out (core/ip_list.hpp; owner, 2026-12-13).
    int ping_limit_ms = 0;
    // Whether a status question (a saved server's or the LAN list's) from this IP gets the
    // host's answer: the game's IP list (core/ip_list.hpp status_answered; #388). Unset: everyone,
    // the internet too.
    std::function<bool(std::string_view ip)> answers;
};

struct HostEvent {
    enum class Kind : std::uint8_t {
        Joined, // a player is in, in `info.seat`
        Left,   // a player left or dropped out (`timed_out`: went silent)
        Inputs, // a player's commands
        Data,   // anything else a player sent (lobby requests, chat later)
    };
    Kind kind = Kind::Joined;
    int seat = -1;
    PeerInfo info;
    Inputs inputs;
    std::vector<std::uint8_t> data;
    Channel channel = Channel::Session;
    bool timed_out = false; // Left: went silent, rather than leaving or being sent away
};

class Host {
  public:
    struct Impl; // (session.cpp; public only so its LAN answer can reach it)
    Host();
    ~Host();
    Host(const Host&) = delete;
    Host& operator=(const Host&) = delete;

    // Opens the port; false if it can't (taken, or no network).
    bool open(const HostOptions& options);
    void close();
    [[nodiscard]] bool is_open() const noexcept;
    [[nodiscard]] std::uint16_t port() const noexcept;

    // Pumps the network once, without waiting.
    std::vector<HostEvent> service();
    // To one player, or to everyone in.
    void send(int seat, Channel channel, std::span<const std::uint8_t> data, bool reliable);
    void broadcast(Channel channel, std::span<const std::uint8_t> data, bool reliable);
    // Sends what's queued now (else it goes at the next service()).
    void flush();
    // Sends a player away: a kick, or with `banned` a ban (their game says which). Keeping them out
    // afterwards is the game's (HostOptions::admit).
    void remove(int seat, bool banned = false);
    // A player's round trip in ms, or -1.
    [[nodiscard]] int ping_ms(int seat) const noexcept;
    [[nodiscard]] int players() const noexcept; // in, the host's own seat not counted
    // The seats the host's bots fill (#361 step 3; a bit per seat): a joiner takes one only when
    // no seat is empty (a random one, step 3C), and its status answer counts them.
    void set_bot_seats(std::uint32_t bots) noexcept;

  private:
    std::unique_ptr<Impl> impl_;
};

// A player's identity for joining: their name and keys.
struct Player {
    std::string name;
    KeyPair keys;
};

// Why the host went away.
enum class LostReason : std::uint8_t {
    TimedOut, // silent past the time-out
    Removed,  // the host sent you away (a kick)
    Closed,   // the host closed the game
    NoAnswer, // nothing answered at that address: no game there (or a firewall in the way)
    Unproved, // the host's challenge didn't check out: someone in between changed it
    Banned,   // the host sent you away and banned you
};

struct ClientEvent {
    enum class Kind : std::uint8_t {
        Welcomed, // in: `welcome`
        Refused,  // not in: `refuse`
        Data,     // a message from the host
        Lost,     // the host went away (or never answered)
    };
    Kind kind = Kind::Lost;
    Welcome welcome;
    Refuse refuse;
    std::vector<std::uint8_t> data;
    Channel channel = Channel::Session;
    LostReason lost = LostReason::TimedOut;
};

class Client {
  public:
    Client();
    ~Client();
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    // Starts joining; the answer comes as an event. False if it can't even start (a bad address).
    bool join(const Address& to, const Player& me, std::string version, std::string password,
              std::uint32_t timeout_ms = 20000);
    void leave();
    std::vector<ClientEvent> service();
    void send(Channel channel, std::span<const std::uint8_t> data, bool reliable);
    void flush();
    [[nodiscard]] bool in() const noexcept; // welcomed and still connected
    [[nodiscard]] int ping_ms() const noexcept;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace wof::net
