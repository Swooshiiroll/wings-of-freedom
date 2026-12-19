#pragma once

#include <cstdint>

#include "core/body.hpp"
#include "core/damage.hpp"
#include "core/planes.hpp"

namespace wof {

struct World;

// A run's points (design/aircraft_tree.md, Points): kills, chains, and what's banked when the
// player gets home.

// The points' numbers (tuning.txt `score.*`), all (start) values.
struct ScoreParams {
    int fighter_points = 100;
    int bomber_points = 250;
    int flak_light = 50;  // a machine gun or light cannon destroyed
    int flak_heavy = 150; // a heavy gun
    // A kill within this of the last keeps the chain; 0: no time limit. The Multiplier game rule
    // sets it (score_params, #361): it's no longer a tuning key. Per Wave also ends the chain at
    // each wave's clear.
    float chain_window_s = 20.0f;
    bool chain_per_wave = false;
    float chain_step = 0.5f; // and raises the multiplier by this
    float chain_max = 4.0f;
    // Landing adds a share by how damaged you got home (design/base.md), and each wave flown.
    float tier_untouched = 0.5f; // "Untouchable": not a scratch
    float tier_scratch = 0.1f;   // "Just a Scratch": under 20% of your hit points lost
    float tier_torn = 0.25f;     // "Battle Torn": under 40%
    float tier_pieces = 0.5f;    // "Shot to Pieces": under 60%
    float tier_beyond = 1.0f;    // "Beyond Repair": 60% or more
    float wave_bonus = 0.1f;
    float sos_share = 0.5f;    // an SOS landing banks this share of it all
    float escort_share = 0.5f; // your escort's kills pay this share, outside your chain

    friend constexpr bool operator==(const ScoreParams&, const ScoreParams&) = default;
};

// One run's score so far.
struct RunScore {
    int fighters = 0; // shot down
    int bombers = 0;
    int guns = 0;         // flak guns destroyed
    int points = 0;       // from kills, chains included
    int chain = 0;        // kills in the chain now
    float chain_s = 0.0f; // until the chain ends
    int waves = 0;        // waves that came while the player flew
    bool earns = true;    // false in the secret plane: kills count, points don't

    friend constexpr bool operator==(const RunScore&, const RunScore&) = default;
};

// The multiplier for the `chain`th kill of a chain: x1, x1.5, x2 ... up to chain_max.
[[nodiscard]] float chain_multiplier(int chain, const ScoreParams& p) noexcept;

// A kill of a plane in a role.
void score_kill(RunScore& s, Role role, const ScoreParams& p) noexcept;
// What shooting down a plane of type `t` is worth before the chain: a bomber's points for a
// bomber or an attack plane (PlaneType::attacker, the Ju 87D: it makes for your base), a
// fighter's for any other.
[[nodiscard]] int kill_points(const PlaneType& t, const ScoreParams& p) noexcept;
// A kill of a plane of type `t`: its kill_points into the chain, and one more of its role in the
// tally, an attack plane's counted as a bomber's (owner, 2026-12-05).
void score_kill(RunScore& s, const PlaneType& t, const ScoreParams& p) noexcept;
// A flak gun destroyed: in the chain like a kill.
void score_gun(RunScore& s, bool heavy, const ScoreParams& p) noexcept;
// Points worth `base` into the chain, with nothing added to the tally: multiplayer pays each kill
// to every player, while the kill counts only for whoever did the most damage (core/seats.hpp).
void score_points(RunScore& s, int base, const ScoreParams& p) noexcept;
// A kill of a plane of type `t` in the tally only, without its points.
void count_kill(RunScore& s, const PlaneType& t) noexcept;

// One tick, after the world's step: the chain's clock, new waves and the player's kills.
// Singleplayer's: `p` as score_params gives it, by the Multiplier rule (a wave's clear ends the
// chain under Per Wave).
void score_tick(RunScore& s, const World& w, const ScoreParams& p, float dt) noexcept;

struct GameRules;
// The points' numbers under the game rules: the chain's window is Mult. Timer under Timed, none
// otherwise (#361).
[[nodiscard]] ScoreParams score_params(const ScoreParams& base, const GameRules& g) noexcept;

// How damaged you got home, by share of your hit points lost.
enum class DamageTier : std::uint8_t { Untouchable, Scratch, Torn, Pieces, Beyond };
[[nodiscard]] DamageTier tier_of(float damage_share) noexcept;
[[nodiscard]] const char* tier_name(DamageTier t) noexcept; // "UNTOUCHABLE"
[[nodiscard]] float tier_bonus(DamageTier t, const ScoreParams& p) noexcept;

// Home: flown off the south edge, not falling out of control.
[[nodiscard]] bool got_home(const Body& b) noexcept;

// Your run's end after a crash waits (design/crash_sites.md, Your crash and the death screen): shot
// down, a collision or flying into the ground. Leaving the battle area or getting home doesn't.
[[nodiscard]] bool death_screen_waits(const Body& b) noexcept;
// Whether the death screen is due: your plane is down, and its wait (`wait_s`, look.death_wait_s)
// is over after `waited_s` of the battle going on, or it doesn't wait.
[[nodiscard]] bool death_screen_due(const Body& b, float waited_s, float wait_s) noexcept;

// What a sortie earns when it ends.
struct Payout {
    bool banked = false; // got home
    bool sos = false;    // on an SOS landing: a share of it is banked
    int points = 0;      // from kills
    DamageTier tier = DamageTier::Untouchable;
    float tier_share = 0.0f;
    float wave_share = 0.0f;
    int total = 0; // what's banked: points with the bonuses; 0 if not got home
};
[[nodiscard]] Payout payout(const RunScore& s, const Body& b, const DamageParams& d,
                            const ScoreParams& p, bool sos = false) noexcept;

// A run over all its sorties (design/base.md).
struct RunTally {
    int fighters = 0; // shot down
    int bombers = 0;
    int landings = 0;
    int banked = 0; // over every landing

    friend constexpr bool operator==(const RunTally&, const RunTally&) = default;
};
// A sortie over: its kills join the tally, and what it banked if it got home.
void add_sortie(RunTally& t, const RunScore& s, const Payout& p) noexcept;

} // namespace wof
