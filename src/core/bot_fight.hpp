#pragma once

#include "core/ai.hpp"
#include "core/bots.hpp"
#include "core/input.hpp"
#include "core/rng.hpp"

namespace wof {

struct World;
struct Rules;
struct FlightParams;

// How a bot flies a fight (#375; design/bots_and_rules.md, Flying and fighting like a player):
// as a good player would, for bots only. Enemy pilots and the SOS escort fly as before (core/ai).

// How a bot of one skill flies (BotParams' per-level numbers, tuning `bots.<level>_*`).
struct BotFlying {
    float maneuver_deg = 30.0f;    // holds Maneuver while the turn it wants is past this
    float speed_margin = 1.2f;     // and lets go of it below this times its Maneuver stall speed
    float regain_pitch_deg = 0.0f; // so slow, its nose at least this far down to win speed back
    float notice_s = 1.0f;         // it notices an enemy on its tail after this long
};
[[nodiscard]] BotFlying bot_flying(const BotParams& b, BotSkill level) noexcept;

// The speed below which a bot lets go of Maneuver: its margin times the plane's stall speed in a
// full Maneuver turn (flight.tight_bank_deg's bank), where holding it on would stall it.
[[nodiscard]] float bot_slow_below(const BotFlying& f, const FlightParams& flight) noexcept;

// A bot's command this tick, after its target (Pilot::target, an enemy plane) on a Hunt order: its
// orders pick the target (core/bot_ai.cpp), this flies the fight. It keeps the turn-fighter's
// geometry (aim behind the tail until on it, ease off when overshooting), and:
// - it sees the target every reaction_s with its skill's error, and steers to that picture's lead
//   (core/targeting.hpp, lead_of), or to the plane itself out of its guns' reach;
// - it fires only when the targeting gauge's sum says a round would hit (aim_at, by the Enemy
//   Aiming Tolerance its rounds are judged by), never out of rounds (hold_fire) or with a
//   teammate in line;
// - it holds Maneuver (InputCommand::tight) while the turn it wants is past its skill's
//   maneuver_deg, or it's breaking, and it has speed to spare (bot_slow_below), never as the dive
//   brakes; slower, it lets go, and a Veteran or an Ace lowers its nose to win speed back;
// - breaking (Pilot::break_s, from the enemy on its tail it broke from, Pilot::break_from, while
//   that's its target and up): a full Maneuver turn toward the enemy's side, nose level
//   (Phase::Defend);
// - kept from the enemy pilots: collision evasion, the floor and the stall, the battle edge, and
//   the dive to douse a fire.
[[nodiscard]] InputCommand bot_fight(Pilot& p, const World& world, const Rules& rules,
                                     Rng& rng) noexcept;

} // namespace wof
