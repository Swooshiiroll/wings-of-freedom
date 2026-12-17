#pragma once

#include <span>

#include "core/world.hpp"

namespace wof {

// Bots in a battle (#361 step 3; design/bots_and_rules.md, Bots): AI teammates in a multiplayer
// game's seats. A bot's seat has no player: the host flies it, filling its command each tick
// before step() (fly_bots), so a player's game never does. A seated bot's pilot is kept in its
// seat (Seat::brain), not in World::pilots, so its plane is a teammate's: its rounds, collisions,
// fuel and ammunition, and its kills' credit, all go as a player's. The rules that leave bots out
// (pay, the multiplier, the game's end) are core/seats.cpp's. (A bot whose seat a joiner took
// flies on as a loose bot, a friendly pilot in World::pilots: displace_bot, step 3C.)

// How well a bot flies (owner): Rookie, Seasoned and Veteran aim and react as the enemies of the
// waves `bots.*_wave` (skill_of); Ace a step past any enemy. Every level looks ahead for collisions
// by bots.avoid_share of ai.avoid_s (#375, owner: the same for all).
[[nodiscard]] Skill bot_skill(const BotParams& b, const AiParams& ai, BotSkill s) noexcept;
// Enemy plane `enemy` is attacking plane `plane` (#375): within bots.attack_u of it, with its nose
// within bots.attack_deg of it.
[[nodiscard]] bool attacking(const World& w, const Rules& rules, int enemy, int plane) noexcept;
// Every gun and cannon on the plane is empty (owner, 2026-12-16: "out of rounds").
[[nodiscard]] bool guns_empty(const Body& b) noexcept;
// A bot is "low" (owner): out of rounds, fuel under bots.low_fuel, or hit points under
// bots.low_hp. It goes home to land while the runway is open.
[[nodiscard]] bool bot_low(const World& w, const Rules& rules, int s) noexcept;
// Makes seat `s` a bot's (once start_seats has seated the world): its setup, and a Turn-Fight
// pilot (owner) of its skill. Its plane is its seat's fit (Rules::fits), as a player's.
void seat_bot(World& w, const Rules& rules, int s, const BotSetup& setup);
// Each flying bot's command this tick, into `commands` (by seat), before step(). By its setup:
// - the co-op opening, or the game over: hands-off;
// - low with the runway open: home, to land (the Runway Time at base follows, as a player's);
// - low with the runway shut: it calls an SOS if it can (the team's under Once per Game and Every
//   Wave, any time under Unlimited, never under Once per Player; not again for bots.sos_retry_s
//   after one came to nothing), and meanwhile fights on, or out of rounds keeps by the nearest
//   player flying, guns cold;
// - an enemy on its tail (attacking it from within bots.tail_deg of its tail) for its skill's
//   notice time (bots.<level>_notice_s): it breaks, and fights that enemy while it's still there
//   (#375); on its shot at another (bots.shot_deg) it finishes that first;
// - a Wingman: on its player's wing while they fly, else the nearest other player's, its own place
//   there kept while it's off fighting; it goes for the attacker of that player nearest them, else
//   the enemy nearest them within the cover range, and keeps it until it's down or past
//   bots.wing_drop_share of the cover range from them (one that isn't their attacker it leaves for
//   one attacking them now; one seen on their tail it keeps while its nose swings off them; after
//   defending itself it fights on with the enemy it turned on; owner); with no player flying,
//   circling over the base, fighting what comes near it the same way;
// - a Wingman, then hunter: a Wingman while its player flies, else a Hunter;
// - a Hunter (and a bot whose player has left): keeps its target while it's up and within
//   bots.drop_u; else the nearest enemy attacking a player or a bot, else the best shot (nearest,
//   each degree off its nose counting bots.pick_turn_u); with none up, on the nearest player's
//   wing (owner), in a place after their Wingmen; with no player flying either, over the base.
// A bot's fight itself is bot_fight's (core/bot_fight.hpp).
// It also says whose kills it earns under Points Individual (Seat::pays: the player it guards).
// (Its votes on an SOS are seats_sos's, core/seats.hpp.) And it gives each loose bot (below) its
// orders, as a Hunter's.
void fly_bots(World& w, const Rules& rules, std::span<InputCommand> commands);

// --- A player joins into a bot's seat (#361 step 3C; design/bots_and_rules.md, Seats) ---

// A player joins into bot seat `s`: its plane, if flying, flies on off the seat as a loose bot, a
// friendly pilot of its own in World::pilots (Pilot::bot, bot_seat = s) flown as the escort is;
// the seat is empty, for join_seat. Returns the loose bot's body, or -1 (it wasn't flying).
int displace_bot(World& w, const Rules& rules, int s);
// That player took off: the loose bots from seat `s` turn neutral (owner): home to land, and no
// enemy's target.
void bots_neutral(World& w, int s) noexcept;
// That player left and seat `s` is empty: its bot back in it, set up as `setup`, its scoreboard
// row (`kept`: its seat as the player came) as it was. If they never took off (`took_off` false)
// it simply carries on (owner, 2026-12-16): a loose bot still flying back in its seat where it
// is, or at base or down as it was. Otherwise it's down, back by the Life Rule (owner): never
// under Permadeath.
void bot_back(World& w, const Rules& rules, int s, const BotSetup& setup, const Seat& kept,
              bool took_off);

} // namespace wof
