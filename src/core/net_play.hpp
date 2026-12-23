#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <utility>
#include <vector>

#include "core/net_msg.hpp"
#include "core/net_sync.hpp"
#include "core/world.hpp"

namespace wof {

// Multiplayer's play over the network (design/multiplayer.md, The network), with no I/O: the host
// runs the battle on its players' commands and sends each a snapshot; a player's game flies its own
// plane ahead on its own commands (prediction) and shows the others a little behind, smoothly
// between snapshots (interpolation). src/net carries the bytes.

// --- The host -----------------------------------------------------------------------------------

// A seat's commands as they arrive, flown one a tick in their order. Each arrives several times
// (Inputs repeats the last few against loss); a lost one is skipped. With none waiting, the host
// flies the last again without its presses (a held trigger stays held), and after kHoldTicks of
// that, nothing: the plane flies on hands-off until the player is heard from or times out.
class InputQueue {
  public:
    static constexpr int kHoldTicks = 15;
    // More waiting than this and the player's game is ahead of the host: the oldest are dropped,
    // down to kKeep, so their commands aren't flown ever later.
    static constexpr std::size_t kMaxWaiting = 8;
    static constexpr std::size_t kKeep = 2;

    void add(const Inputs& in);
    // This tick's command.
    [[nodiscard]] InputCommand next();
    // The last of the player's own commands flown.
    [[nodiscard]] std::uint32_t ack() const noexcept { return last_; }
    // The newest snapshot the player has said they have.
    [[nodiscard]] std::uint32_t seen() const noexcept { return seen_; }
    [[nodiscard]] std::size_t waiting() const noexcept { return queue_.size(); }

  private:
    std::deque<std::pair<std::uint32_t, InputCommand>> queue_; // by number, oldest first
    std::uint32_t last_ = 0;
    std::uint32_t dropped_ = 0; // the newest dropped: older never come back in
    std::uint32_t seen_ = 0;
    InputCommand held_;
    int missed_ = 0;
};

// The host's side: each seat's commands, and what goes to each player after a tick.
class HostSync {
  public:
    explicit HostSync(int seats);
    // A player's Inputs message (seat 0 is the host's own, which comes in through commands()).
    void inputs(int seat, const Inputs& in);
    // A new player in a seat: their commands start again from 1.
    void reset_seat(int seat);
    // This tick's commands for step(), by seat: the host's own first, then each player's.
    [[nodiscard]] std::vector<InputCommand> commands(const InputCommand& host_own);
    // After step(): notes the planes that stopped flying this tick.
    void stepped(const World& w);
    // The snapshot for a seat. Each round, bomb and flash goes in two of its snapshots (against one
    // lost), or until the player says they have it.
    [[nodiscard]] Snapshot snapshot(const World& w, int seat);
    // The last of a seat's own commands flown.
    [[nodiscard]] std::uint32_t ack(int seat) const noexcept;
    // This tick's events, for everyone (after step()).
    [[nodiscard]] static TickEvents events(const World& w);
    // The guns, if they've changed since the last news sent.
    [[nodiscard]] std::optional<FlakNews> flak(const World& w);
    // Whether this tick sends snapshots: net.snapshot_hz of the 60 ticks a second.
    [[nodiscard]] static bool snapshot_tick(std::int64_t tick, float snapshot_hz) noexcept;

  private:
    std::vector<InputQueue> queues_;
    std::vector<std::array<std::uint32_t, 2>> sent_; // by seat: its last two snapshots' ticks
    std::vector<std::uint32_t> ended_;               // by body: the tick it stopped flying
    std::vector<Outcome> outcomes_;                  // by body, as last seen
    std::optional<FlakNews> flak_sent_;
};

// --- A player's game ----------------------------------------------------------------------------

// A player's own picture of the battle, built from the host's messages, and their plane flown
// ahead. Its world() is a World as step() leaves one, so everything that draws or reads a world
// (radar, arrows, the dashboard) works on it unchanged; only the host steps the real one.
class ClientSync {
  public:
    // The other planes are shown this many ticks behind the newest snapshot: two snapshots' worth
    // and a little more, so one lost or late still has a next to move towards.
    static constexpr std::uint32_t kBehindTicks = 6;
    // A correction to your own plane smaller than this is eased in over kEaseTicks; a bigger one
    // (a take-off, a respawn) jumps.
    static constexpr float kEaseUnderU = 30.0f;
    static constexpr int kEaseTicks = 6;
    static constexpr std::size_t kRing = 128;   // commands kept for flying on again
    static constexpr std::size_t kHistory = 16; // each plane's snapshots kept
    // The furthest aim_world flies a plane on (half a second): past that it's a lag spike, and a
    // guess that far out is worse than none.
    static constexpr std::uint32_t kAimAheadTicks = 30;

    // The battle starts: the host's setup, and `you` (your seat). `rules` must be the host's
    // tuning with g.fits added in order (add_fits).
    void start(const GameStart& g, int you, const Rules& rules);
    void on_snapshot(const Snapshot& s, const Rules& rules);
    void on_events(TickEvents e);
    void on_flak(const FlakNews& f);
    // One of your ticks (60 a second): your command flies your plane on now, the others move on
    // to the time shown, and the world's events are this tick's. Returns the Inputs to send.
    [[nodiscard]] Inputs tick(const InputCommand& cmd, const Rules& rules);

    [[nodiscard]] const World& world() const noexcept { return world_; }
    [[nodiscard]] int you() const noexcept { return you_; }
    // Your plane as drawn: where it's flown to, plus what's left of a correction being eased in
    // while it flies.
    [[nodiscard]] Body drawn_own() const noexcept;
    // The world to aim in (#391): the others where they are at your plane's time. They're shown
    // kBehindTicks behind the newest snapshot, and your plane flies ahead of it by the commands
    // the host hasn't flown yet, so the targeting gauge and auto-targeting, aiming at the others
    // as shown, aimed where they were a moment ago, and a turning enemy got away. Here each other
    // plane still in the fight is flown on from its newest snapshot to your plane's time (at most
    // kAimAheadTicks), turning as it turned between its last two. Your plane is as flown here,
    // and a plane the newest snapshot has out of the fight is as it has it, so the aim lets go of
    // a kill at once. Nothing is drawn from it.
    [[nodiscard]] World aim_world(const Rules& rules) const;
    // How many ticks your plane is ahead of the newest snapshot: the commands the host hadn't
    // flown when it sent it.
    [[nodiscard]] std::uint32_t ahead() const noexcept { return ack_ <= seq_ ? seq_ - ack_ : 0; }
    [[nodiscard]] std::uint32_t newest() const noexcept { return newest_; }
    // The host tick the other planes are shown at.
    [[nodiscard]] std::uint32_t shown() const noexcept { return shown_; }
    [[nodiscard]] std::uint32_t sequence() const noexcept { return seq_; }
    // The host tick another plane stopped flying (0: flying, or not seen to stop): its wreck's look
    // comes from that tick, as the host's does.
    [[nodiscard]] std::uint32_t ended(int body) const noexcept;
    // Snapshots that found your plane somewhere other than where this game had flown it (a hit, a
    // landing, a command the host flew late): for the tests and a network readout. Between a host
    // and a player on different systems (Windows and Linux) the last bit of a sine can differ, so
    // there every snapshot may correct a hair's breadth: harmless, but this counts it.
    [[nodiscard]] int corrections() const noexcept { return corrections_; }

  private:
    struct Slot {
        std::uint32_t seq = 0;
        InputCommand cmd;
        Body after; // your plane after this command, as flown here
    };
    // A round, a bomb or a flak gun's flash, waiting until the time shown reaches its tick.
    struct Shot {
        enum class Kind : std::uint8_t { Round, Bomb, Flash } kind = Kind::Round;
        std::uint32_t at = 0;
        Round round;
        Bomb bomb;
        std::uint16_t gun = 0;
    };

    void fly_own(const InputCommand& cmd, const Rules& rules, bool keep_shots);
    void move_shots(const Rules& rules, std::uint32_t others_ticks);
    void release_shots(const Rules& rules);
    void show_others();

    World world_;
    int you_ = 0;
    std::uint32_t seq_ = 0;
    std::array<Slot, kRing> ring_{};
    std::uint32_t newest_ = 0;
    std::uint32_t ack_ = 0; // the last of your commands the host had flown, by the newest snapshot
    std::uint32_t shown_ = 0;
    std::uint32_t shots_through_ = 0; // rounds and bombs fired before this tick are in hand
    std::vector<std::deque<std::pair<std::uint32_t, Body>>> history_; // by body
    std::vector<PilotView> pilots_;                                   // by body
    std::vector<std::uint32_t> ended_;                                // by body
    std::vector<Shot> waiting_;
    std::deque<TickEvents> events_;
    float ease_x_ = 0.0f, ease_y_ = 0.0f, ease_z_ = 0.0f; // the correction left to ease in
    int ease_left_ = 0;
    int corrections_ = 0;
};

// A player's Rules for a game: the host's tuning, with each seat's fit added in seat order.
void add_fits(Rules& rules, const GameStart& g);

} // namespace wof
