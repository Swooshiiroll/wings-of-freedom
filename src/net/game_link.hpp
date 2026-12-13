#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/net_play.hpp"
#include "core/net_sync.hpp"
#include "core/world.hpp"
#include "net/session.hpp"

namespace wof::net {

// A multiplayer game over the network (design/multiplayer.md, The network): the host's session and
// its world's sync together, and a player's. The game calls these each frame and tick; they carry
// the messages between core/net_play and the session.

// --- The host -----------------------------------------------------------------------------------

class HostLink {
  public:
    // Opens the game: `start` is the battle's setup (its fits one a seat; seat 0 is the host's),
    // and the world it describes is already seated (start_seats).
    bool open(const HostOptions& options, const GameStart& start);
    void close();
    [[nodiscard]] bool is_open() const noexcept { return host_.is_open(); }
    [[nodiscard]] std::uint16_t port() const noexcept { return host_.port(); }

    // Before the tick: players joining (into their seat), leaving or gone silent (their plane goes
    // down, core/seats.hpp), their commands and requests.
    void service(World& w, const Rules& rules);
    // This tick's commands for step(), by seat: the host's own in seat 0.
    [[nodiscard]] std::vector<InputCommand> commands(const InputCommand& own);
    // After the tick: its events to everyone, the flak when it changes, and snapshots
    // `snapshot_hz` times a second.
    void stepped(const World& w, float snapshot_hz);

    // Each seat's pilot (the host's first; "" for an empty seat).
    [[nodiscard]] const std::vector<std::string>& names() const noexcept { return names_; }
    [[nodiscard]] int ping_ms(int seat) const noexcept { return host_.ping_ms(seat); }
    // What happened since the last call, for the message strip: "WREN JOINED".
    [[nodiscard]] std::vector<std::string> take_news();
    // Sends what the tick queued now, rather than at the next service().
    void flush();

  private:
    void send_roster();

    Host host_;
    HostSync sync_{1};
    GameStart start_;
    std::vector<std::string> names_;
    std::vector<std::string> news_;
    std::vector<bool> flak_due_; // by seat: the guns to send with their first commands
    std::vector<int> waiting_;   // newcomers whose seat's last plane is still coming down
};

// --- A player's game ----------------------------------------------------------------------------

// What a player's game hears from the host, for it to act on.
struct JoinNews {
    enum class Kind : std::uint8_t {
        Welcomed, // in: `tuning` is the host's, to fly by
        Started,  // the battle's setup: apply it (add_fits), then start()
        Refused,  // not let in: `text` says why
        Lost,     // the game is gone: `text` says why
    } kind = Kind::Welcomed;
    std::string tuning;
    int seat = 0;
    GameStart start;
    std::string text;
};

class JoinLink {
  public:
    bool join(const Address& to, const Player& me, std::string version, std::string password,
              std::uint32_t timeout_ms);
    void leave();

    // Each frame: the host's messages. Snapshots and events go to the battle once it has started.
    [[nodiscard]] std::vector<JoinNews> service(const Rules& rules);
    // The battle starts here, with the host's tuning and the setup's fits in `rules`.
    void start(const GameStart& g, const Rules& rules);
    // One tick: your command flies your plane on, and goes to the host.
    void tick(const InputCommand& cmd, const Rules& rules);
    // Asks the host for something that isn't a command.
    void request(Request r);
    // Sends what the tick queued now, rather than at the next service().
    void flush();

    [[nodiscard]] bool playing() const noexcept { return started_ && client_.in(); }
    [[nodiscard]] int seat() const noexcept { return seat_; }
    [[nodiscard]] const World& world() const noexcept { return sync_.world(); }
    [[nodiscard]] Body drawn_own() const noexcept { return sync_.drawn_own(); }
    [[nodiscard]] const ClientSync& sync() const noexcept { return sync_; }
    [[nodiscard]] const std::vector<std::string>& names() const noexcept { return names_; }
    [[nodiscard]] int ping_ms() const noexcept { return client_.ping_ms(); }

  private:
    void take(std::span<const std::uint8_t> m, const Rules& rules);
    static constexpr std::size_t kHeld = 256; // messages kept before the start, at most

    Client client_;
    ClientSync sync_;
    std::vector<std::vector<std::uint8_t>> held_;
    int seat_ = 0;
    bool started_ = false;
    std::string version_;
    std::string to_; // the address joined, as the player gave it: "192.168.1.20" or "host:47900"
    std::vector<std::string> names_;
};

} // namespace wof::net
