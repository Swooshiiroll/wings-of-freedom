#pragma once

#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "core/ai.hpp"
#include "core/bots.hpp"
#include "core/game_rules.hpp"
#include "core/input.hpp"
#include "core/score.hpp"
#include "core/weapons.hpp"

namespace wof {

struct World;
struct Rules;

// Multiplayer's seats (design/multiplayer.md, Co-op Escalation): one per player, seat s flying
// body s. A world without seats is singleplayer, and every rule here sits behind seated(w), so
// singleplayer plays exactly as it always has.

// tuning.txt `mp.*`, all (start) values.
struct MpParams {
    float wave_per_player = 0.5f;    // each player after the first adds this share to a wave
    float formation_right_u = 60.0f; // take-off spots: this far apart across,
    float formation_back_u = 40.0f;  // and each rank this far behind the one ahead
    float countdown_s = 10.0f;       // the lobby's countdown once everyone is ready

    friend constexpr bool operator==(const MpParams&, const MpParams&) = default;
};

enum class SeatState : std::uint8_t {
    Empty,   // nobody in it: its plane parked off the battle
    Joining, // in the game, waiting for the wave to be cleared to take off
    Flying,
    AtBase, // landed: serviced and shopping for the Runway Time (#361)
    Down,   // crashed: back by the Life Rule (#361)
};

// How a seat's plane takes off (core/base.hpp, take_off).
enum class TakeOff : std::uint8_t {
    Start,   // the game's start: everyone together, in formation
    Landing, // after a landing: this closes the runway
    Respawn, // after a crash
    Join,    // a late joiner's first
};

// A seat's plane not sent down by damage in this life (Seat::sent_down_by, #423).
inline constexpr int kNotDown = -3;

struct Seat {
    SeatState state = SeatState::Empty;
    float timer_s = 0.0f;                   // AtBase: until the take-off; Down: until the respawn
    HeightRule aim = HeightRule::Forgiving; // this player's own aim height rule
    bool sos_landing = false;               // the last landing was under the SOS
    bool sos_used = false;                  // SOS Once per Player: this player's is used (#361)
    bool go_now = false;                    // asked to take off before its time at base is up
    bool leaving = false;                   // leaving the game: empty once down or landed
    // Joining: still in the Hangar, choosing a plane (owner, 2026-12-13: a late joiner goes there
    // first, in the game meanwhile). Out of it, they take off at the wave's clear as any joiner.
    bool hangar = false;
    RunScore score; // this sortie, unbanked
    RunTally tally; // the whole game
    Payout last;    // the last landing's
    int deaths = 0;
    int teamkills = 0;
    // The teamkill rule (owner, 2026-12-21, #423): the hit that sent the plane down decides.
    // `last_hit` is what last hit this plane, doing damage, since it took off (a round, a blast or
    // a collision): the body, -2 for flak, -1 for nothing. When damage first sends the plane down
    // (it falls, every engine is destroyed, or the tank runs dry while leaking), it's kept in
    // `sent_down_by`, and later hits don't count. A plane never sent down (flown into the ground,
    // or run dry without a leak, still flyable) keeps kNotDown: nobody's teamkill.
    int last_hit = -1;
    int sent_down_by = kNotDown;
    // For the kill feed (core/kill_feed.hpp), the host's alone: the plane this one ran into with a
    // blow that brought it down (or stopped its engine), and whether this life's loss is told.
    int rammed_by = -1;
    bool told = false;
    // The tank ran dry with no leak in this life: a plain glide, its own doing. From then on only
    // a fall (a wing, the tail or the pilot) sends it down, not a hole or a dead engine (owner).
    bool ran_dry = false;
    // A bot's seat (#361 step 3; design/bots_and_rules.md, Bots): an AI teammate flies it, and
    // the rules for players leave it out where the spec says (it's never paid, keeps nobody's
    // multiplier going, and doesn't keep the game going). The rest is the host's alone, never
    // sent: its panel's setup; its pilot, which is never in World::pilots, so its plane stays a
    // teammate's (Team::Player), not the escort's; and the player its kills pay under Points
    // Individual while it's on a wing (core/bot_ai.hpp; -1: hunting, its kills split).
    bool bot = false;
    BotSetup setup{};
    Pilot brain{};
    int pays = -1;
    float sos_wait_s = 0.0f; // a bot's call lapsed or turned down: until it may call again (3B)
};

// An SOS asked for and waiting for the others flying to confirm it (owner, 2026-12-12): the
// players by holding SOS, the bots by their vote (#361 step 3B). The caller may be a bot.
struct SosRequest {
    int caller = -1; // -1: none
    float timer_s = 0.0f;
    std::uint32_t confirmed = 0; // a bit per seat
};

// The game's own rules, and where it's up to.
struct Match {
    // The game rules (design/bots_and_rules.md, #361): the host's from the lobby in multiplayer,
    // the save slot's in singleplayer. Fixed for a battle.
    GameRules rules{};
    bool over = false; // every player was down at once
    // The tick the co-op opening ends (design/multiplayer.md, start_opening): until then a late
    // joiner out of the Hangar waits. The host's alone: it isn't sent.
    std::int64_t opening_until = 0;
    SosRequest sos;
    int sos_caller = 0; // who called the last SOS: their escort fighters come first
    int escort_pot = 0; // the escort's kills' share this SOS: paid into each SOS landing
    // The flying players' middle, and their average height; kept when nobody is flying.
    float mid_x = 0.0f;
    float mid_y = 0.0f;
    float mid_z = 0.0f;
};

// Whether the world has seats: a multiplayer game.
[[nodiscard]] bool seated(const World& w) noexcept;
// The seat flying `body`, or -1 (an AI's plane, or singleplayer).
[[nodiscard]] int seat_of(const World& w, int body) noexcept;
// Players in the game: every seat that isn't empty, flying or not (bots too: they grow the waves,
// #361).
[[nodiscard]] int players_in_game(const World& w) noexcept;
// Players flying now, bots not counted (#361: a bot keeps nobody's multiplier going).
[[nodiscard]] int players_flying(const World& w) noexcept;
// Seats flying now, players' and bots' (the SOS escort comes for either).
[[nodiscard]] int seats_flying(const World& w) noexcept;
// A number of enemies grown for the players in the game: each after the first adds
// mp.wave_per_player of it, rounded half up. One player (or singleplayer) leaves it as it is.
[[nodiscard]] int scaled_for_players(int n, int players, float per_player) noexcept;

// Where seat `s` takes off: its place in the formation (lobby order: the leader in the middle,
// then right and left of it a rank further back each), just north of the south edge.
[[nodiscard]] std::pair<float, float> formation_spot(const Rules& rules, int s) noexcept;

// Starts a game: `count` seats, seat s flying body s (so call it before any other plane is in the
// world) and fit s (rules.fits). The seats in `occupied` (a bit per seat) take off together in
// formation; the others are empty, their planes parked.
void start_seats(World& w, const Rules& rules, int count, std::uint32_t occupied);
// A player arrives in an empty seat: they take off when the current wave is cleared. `hangar`:
// they go to the Hangar first (a late joiner, owner 2026-12-13), and take off only once out of it,
// and never while the co-op opening plays (start_opening). A player shot down under Permadeath who
// left comes back `out_for_good`: down, watching, until the game ends; `sos_used`: their own SOS
// under Once per Player is spent (#361: the host knows them by their key, owner).
void join_seat(World& w, int s, bool hangar = false, bool out_for_good = false,
               bool sos_used = false);
// The co-op opening, `opening_s` long from now (design/multiplayer.md, The co-op opening). The
// battle's clock runs through it, since a network game never pauses, so the first wave waits its
// length too (wave 1 still comes its delay after the controls go live), and a late joiner out of
// the Hangar waits for its end. Each player's own game flies them hands-off meanwhile.
void start_opening(World& w, float opening_s) noexcept;
// Whether the co-op opening is still playing.
[[nodiscard]] bool opening_now(const World& w) noexcept;
// A late joiner is out of the Hangar: they take off at the wave's clear (at once, if it's clear).
void leave_hangar(World& w, int s) noexcept;
// A player leaves: in the air their plane goes down as if its pilot were killed, and the seat is
// empty once it has crashed; at base or down, at once.
void leave_seat(World& w, const Rules& rules, int s);
// A player at base asks to take off before their time there is up.
void request_take_off(World& w, int s) noexcept;

// The SOS from the seats' commands this tick (step() calls it), by the SOS and SOS Voting rules
// (#361): under Democratic a request anyone flying starts, which the others flying confirm within
// the Vote Timer (with nobody else flying it's called at once); under Open it's called at once.
// Bots (step 3B) call one when low (core/bot_ai.hpp), never under Once per Player; a bot flying
// votes at once, yes if it or the caller is low, else no, which ends the call (SosRefused). A
// bot's call that came to nothing waits bots.sos_retry_s before its next.
void seats_sos(World& w, const Rules& rules, std::span<const InputCommand> commands);
// The tick's round and blast hits on the seats' planes, for the teamkill rule (the hit that sent
// the plane down decides, #423). step() runs it after the projectiles move and before collide(),
// so a collision (note_hurt) comes after them, as in the game.
void seats_hits(World& w, const Rules& rules);
// A collision's damage, `amount` of hit points lost by body `body` to body `by`: a player's is a
// hit for the teamkill rule (#423), and an enemy's counts against the player who rammed it (its
// kill goes by damage done).
void note_hurt(World& w, const Rules& rules, int body, int by, float amount);
// A collision with `by` brought body `body` down, or stopped its engine: for the kill feed.
void note_rammed(World& w, int body, int by) noexcept;
// This tick's points from its events (seats_tick runs it): every kill and flak gun pays by the
// Points rule (#361), at x1 and building no multiplier while no player is in the air; the kill
// counts for its `by`; the escort's kills go into the SOS's pot.
void seats_score(World& w, const Rules& rules);
// One tick, at the end of step(): the players' landings, crashes and take-offs (by the Life Rule
// and Runway Time), their points (seats_score: the kill counted for whoever did the most damage),
// the middle, and the game's end.
void seats_tick(World& w, const Rules& rules);

} // namespace wof
