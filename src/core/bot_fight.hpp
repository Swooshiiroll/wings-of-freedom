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

// The speed below which a bot lets go of Maneuver: its margin times the plane's stall speed in a
// full Maneuver turn (flight.tight_bank_deg's bank), where holding it on would stall it.
[[nodiscard]] float bot_slow_below(const Skill& s, const FlightParams& flight) noexcept;

// A bot's command this tick, after its target (Pilot::target, an enemy plane) on a Hunt order: its
// orders pick the target (core/bot_ai.cpp), this flies the fight. It keeps the turn-fighter's
// geometry (aim behind the tail until on it, ease off when overshooting), and:
// - it sees the target every reaction_s with its skill's error, and steers to that picture's lead
//   (core/targeting.hpp, lead_of), or to the plane itself out of its guns' reach;
// - reading its shot right (Skill::judge of its looks), it fires only when the targeting gauge's
//   sum says a round would hit (aim_at, by the Enemy Aiming Tolerance its rounds are judged by);
//   misreading it, when its own aim says it's lined up (skill.think_deg), however far off that is;
//   never out of rounds (hold_fire) or with a teammate in line;
// - it turns as hard as its skill dares (Skill::turn), and with a target in reach it turns with it,
//   not after it (Skill::track), so its nose doesn't trail a turning enemy;
// - circling its target without a shot for its skill's stale_s, it slows and pulls harder to cut
//   inside, then lets go to win its speed back, by turns (#432);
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
