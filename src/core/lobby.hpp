#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "core/mp_screens.hpp"
#include "core/planes.hpp"

namespace wof {

// The lobby (design/multiplayer.md, The lobby): who's in which seat, who's Ready, the countdown,
// and whether a battle is on. The host keeps it and sends players a copy whenever it changes; a
// player's game draws its copy. No I/O.

struct LobbySeat {
    bool taken = false; // a player is in this seat, or a bot
    std::string name;
    PlaneId plane = PlaneId::P12E;
    bool ready = false;
    int ping_ms = 0; // the host's own seat: 0
    // A bot's seat (#361 step 3; design/bots_and_rules.md, Filling a seat): the host fills a free
    // seat with one, sets it up on its panel, and removes it, in the lobby only (owner). Always
    // Ready. Its setup is the host's alone: a player's copy has only the mark.
    bool bot = false;
    BotSetup setup{};
    friend bool operator==(const LobbySeat&, const LobbySeat&) = default;
};

struct Lobby {
    // The host's settings. A player's copy has the password only as whether there is one
    // (kPasswordMark).
    LobbySettings settings;
    std::vector<LobbySeat> seats; // by seat, seat 0 the host's
    float countdown_s = -1.0f;    // running once everyone is Ready; negative: not running
    bool in_game = false;         // a battle is on: a player joining goes straight into it
};
// What a player's copy has for a password: there is one.
inline constexpr const char* kPasswordMark = "*";

// The host's lobby: `settings.max_players` seats, the host (`host`) in seat 0, flying `plane`.
[[nodiscard]] Lobby open_lobby(const LobbySettings& settings, const std::string& host,
                               PlaneId plane);
// A player came in, or left (their seat is free again).
void lobby_join(Lobby& l, int seat, const std::string& name, PlaneId plane);
void lobby_leave(Lobby& l, int seat) noexcept;
// The host's bots (#361 step 3), never during a battle (owner): one into free seat `seat`, named
// `name`, flying `plane` (its copied player's), set up as `setup`; its setup or plane changed; or
// taken out. False if the seat isn't free (or a bot's, to change or remove).
bool lobby_add_bot(Lobby& l, int seat, const std::string& name, PlaneId plane,
                   const BotSetup& setup);
bool lobby_set_bot(Lobby& l, int seat, const BotSetup& setup, PlaneId plane) noexcept;
bool lobby_remove_bot(Lobby& l, int seat) noexcept;
// A player is Ready, or not. Nothing during a battle, or for an empty seat or a bot's.
void lobby_ready(Lobby& l, int seat, bool ready) noexcept;
// How many are in it, the host and bots included (the most players counts both, owner).
[[nodiscard]] int lobby_count(const Lobby& l) noexcept;
// Everyone in it is Ready (the host's Start, and the countdown, wait for that).
[[nodiscard]] bool lobby_all_ready(const Lobby& l) noexcept;
// The bit for each seat with a player or a bot in it.
[[nodiscard]] std::uint32_t lobby_taken(const Lobby& l) noexcept;
// The bit for each bot's seat.
[[nodiscard]] std::uint32_t lobby_bots(const Lobby& l) noexcept;
// A frame of `dt` s on the host: the countdown starts at `full_s` once everyone is Ready, runs
// down, and stops if anyone isn't Ready (or someone new comes in). True when it reaches 0: the
// battle starts (lobby_start).
bool lobby_tick(Lobby& l, float dt, float full_s) noexcept;
// The battle starts (the countdown ran out, or the host pressed Start): in_game, no countdown.
void lobby_start(Lobby& l) noexcept;
// The battle is over: back to the lobby, nobody Ready (but the bots, always Ready). Each player
// comes back to it on their own from the game's end (owner, 2026-12-13).
void lobby_end(Lobby& l) noexcept;
// The host changed the game rules (#361): a change clears everyone's Ready (a bot's stays) and
// the countdown (owner). Never during a battle. True if they changed.
bool lobby_rules(Lobby& l, const GameRules& rules) noexcept;

// The lobby screen's pilot list: every seat in seat order (its colour is its seat), a free one as
// an `empty` row, a bot's with its mark and setup (#361 step 3, as the mock-ups draw it).
[[nodiscard]] std::vector<LobbyPlayer> lobby_players(const Lobby& l);

// A player's copy of the lobby, as the host sends it (MsgKind::Lobby): the password only as
// whether there is one.
[[nodiscard]] std::vector<std::uint8_t> encode(const Lobby& l);
// False for another kind, a message cut short or too long, or a bad value.
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Lobby& out);

} // namespace wof
