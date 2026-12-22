#pragma once

#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "core/net_msg.hpp"
#include "core/world.hpp"

namespace wof {

// Multiplayer's game messages (design/multiplayer.md, The network): what a host sends its players
// so every game shows the same battle. Written and read here with no I/O; core/net_play.hpp says
// when they're sent and what a player's game does with them.

// --- The battle's setup -------------------------------------------------------------------------

// Sent once to each player as the battle starts (or as they join it).
struct GameStart {
    std::uint64_t seed = 0; // the battle's: its ground
    Nation enemy = Nation::Germany;
    std::uint32_t occupied = 1; // a bit per seat with a player in it now
    // The game rules (core/game_rules.hpp, Match::rules): fixed for the battle (#361).
    GameRules rules{};
    // The battle starts now with the co-op opening (design/multiplayer.md, The co-op opening):
    // true for the players in it at its start, false for a late joiner.
    bool opening = false;
    // Each seat's plane: seat s flies fit s (Rules::fits), so a player's game flies its own plane
    // by the same rules as the host.
    std::vector<Fit> fits;
    friend bool operator==(const GameStart&, const GameStart&) = default;
};

// --- Planes -------------------------------------------------------------------------------------

// What a player's game knows of an AI pilot: enough to tell the sides apart and label it.
struct PilotView {
    bool has = false; // the plane has an AI pilot (else it's a player's)
    Duty duty = Duty::Hunt;
    bool friendly = false; // an SOS escort
    bool leaving = false;  // heading home
    friend constexpr bool operator==(const PilotView&, const PilotView&) = default;
};
[[nodiscard]] PilotView pilot_view(const World& w, int body) noexcept;

// Another plane in a snapshot, as a player's game draws it: about 45 bytes, more while it falls or
// burns. Where it is, how it sits and moves, the damage you can see (each part's health, a fall, a
// fire, a leak), its pilot, and when it stopped flying (a wreck's look comes from that tick).
// Angles go to a hundredth of a degree, health to an eighth of a point (any left stays some); the
// rest of a Body (its guns, the edge's countdown) stays at its defaults.
struct OtherBody {
    std::uint16_t index = 0; // in World::bodies
    Body body;
    PilotView pilot;
    std::uint32_t ended = 0; // the host's tick it stopped flying (0: flying)
    friend constexpr bool operator==(const OtherBody&, const OtherBody&) = default;
};
// A body as a snapshot carries another plane: what's left of it after the trip.
[[nodiscard]] Body seen_body(const Body& b) noexcept;
// Two of a plane's snapshots, `t` of the way from `a` to `b`: its position and attitude in
// between, and everything else from `a` until `t` reaches 1.
[[nodiscard]] Body body_between(const Body& a, const Body& b, float t) noexcept;

// --- The world now ------------------------------------------------------------------------------

// The battle as the host has it after a tick, for one player. Their own plane comes whole, so their
// game can fly it on from there exactly as the host does; the others as they're drawn.
struct Snapshot {
    std::uint32_t tick = 0;   // the host's World::tick: the ticks flown so far
    std::uint32_t ack = 0;    // the last of this player's commands the host has flown
    std::uint8_t you = 0;     // their seat (and body)
    std::uint16_t bodies = 0; // how many the host's world has
    WaveState waves;
    BaseState base;
    Match match;
    std::vector<Seat> seats; // every seat (its last_hit, sent_down_by and ran_dry stay the host's)
    Body own;
    // The other planes flying, a player's always, and any that stopped flying in the last 2 s.
    std::vector<OtherBody> others;
    // Rounds fired and bombs dropped lately (each goes in two snapshots, against one lost), still
    // in the air now; not their own guns' or bombs' (their game has those already), their gunner's
    // yes.
    std::vector<Round> rounds;
    std::vector<Bomb> bombs;
    // The flak guns that fired lately, for their muzzle flash: each gun's index and the tick it
    // fired.
    std::vector<std::pair<std::uint16_t, std::uint32_t>> flashes;
};
// Planes that stopped flying are sent this long after (for their fall to finish on screen).
inline constexpr std::uint32_t kEndedTicks = 120;
// Rounds, bombs and flashes from further back than this are never sent (a long gap looks like a
// short pause in the firing).
inline constexpr std::uint32_t kRoundsBackTicks = 30;

// The snapshot of `w` for seat `you`, who has flown up to command `ack`, with the rounds, bombs and
// flashes fired from tick `since` on. `ended[i]` is the tick body i stopped flying (0: flying).
[[nodiscard]] Snapshot make_snapshot(const World& w, int you, std::uint32_t ack,
                                     std::uint32_t since, std::span<const std::uint32_t> ended);

// A tick's events, for every player: tick is the World::tick after it (its snapshot's).
struct TickEvents {
    std::uint32_t tick = 0;
    std::vector<Event> events;
    friend bool operator==(const TickEvents&, const TickEvents&) = default;
};

// The enemy's guns on the ground, sent when one is added or destroyed: where each stands, its
// kind, and whether it's still firing.
struct FlakNews {
    Nation nation = Nation::Germany;
    int destroyed = 0;
    std::vector<FlakGun> guns; // kind, nation, x, y and alive; the rest at its defaults
};
[[nodiscard]] FlakNews flak_news(const FlakField& f);
// Whether two fields' guns look the same (kind, nation, place, alive): no news to send.
[[nodiscard]] bool same_guns(const FlakNews& a, const FlakNews& b) noexcept;

// The game rules, in a message (GameStart's, and the lobby's from #361's step 2C). Rules that
// aren't valid (rules_valid: an enum out of range, no nation ticked, a time not one of its row's
// choices) fail the reader.
void write_rules(ByteWriter& w, const GameRules& g);
[[nodiscard]] GameRules read_rules(ByteReader& r);

[[nodiscard]] std::vector<std::uint8_t> encode(const GameStart& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Snapshot& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const TickEvents& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const FlakNews& m);
// Each reads a whole message of its kind, or returns false (core/net_msg.hpp's rules).
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, GameStart& out);

// A seat's plane and fits changed in the Hangar (#338, PR 6b): for its next take-off, on every
// game (Rules::fits). Its paint goes with its body in the snapshots.
struct FitChange {
    std::uint8_t seat = 0;
    Fit fit;
    friend bool operator==(const FitChange&, const FitChange&) = default;
};
[[nodiscard]] std::vector<std::uint8_t> encode(const FitChange& m);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, FitChange& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Snapshot& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, TickEvents& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, FlakNews& out);

// A whole Body, exactly (a player's own plane), and back.
void write_body(ByteWriter& w, const Body& b);
[[nodiscard]] Body read_body(ByteReader& r);

} // namespace wof
