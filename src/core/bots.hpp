#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>

#include "core/rng.hpp"

namespace wof {

// Bots: AI teammates in a multiplayer game's empty seats (design/bots_and_rules.md, Bots; #361).
// Step 1 drew their lobby rows and panel on the mock-ups; step 3 flies them (core/bot_ai.hpp).

enum class BotBehaviour : std::uint8_t { Hunter, Wingman, WingmanThenHunter, BomberHunter };
inline constexpr int kBotBehaviours = 4;
enum class BotSkill : std::uint8_t { Rookie, Seasoned, Veteran, Ace };
inline constexpr int kBotSkills = 4;

// A bot's panel (owner, 2026-12-14): a new one starts as a Seasoned Wingman on the host, whose
// plane it copies.
struct BotSetup {
    BotBehaviour behaviour = BotBehaviour::Wingman;
    BotSkill skill = BotSkill::Seasoned;
    // The seat whose plane it copies: a wingman's player; the host's (seat 0) at first. -1 once
    // that player has left: it keeps the plane it last copied, and hunts (owner, in the lobby as
    // in a battle, 2026-12-16).
    int copies = 0;
    friend constexpr bool operator==(const BotSetup&, const BotSetup&) = default;
};

// tuning.txt `bots.*`, all (start) values (design/bots_and_rules.md, Skill and In the battle).
struct BotParams {
    // The waves whose enemies Rookie, Seasoned and Veteran fly as (core/ai.hpp skill_of).
    float rookie_wave = 1.0f;
    float seasoned_wave = 4.0f;
    float veteran_wave = 7.0f;
    // Ace, a step past any enemy (owner): its aim error each way, and between looks.
    float ace_aim_deg = 1.0f;
    float ace_reaction_s = 0.1f;
    // "Low" (owner): fuel under this share of a full tank, or hit points under this share (or
    // every gun and cannon empty): it goes home to land.
    float low_fuel = 0.25f;
    float low_hp = 0.5f;
    // A wingman's station on its player: this far out per place (they take turns either side),
    // this far behind, and this much further behind per place out (as the escort's).
    float wing_right_u = 90.0f;
    float wing_back_u = 40.0f;
    float wing_back_step_u = 30.0f;
    // With no player flying: circling over the base, this far north of the south edge; flying to
    // it from further than this, round it nearer, at this share of its top level speed.
    float base_circle_u = 900.0f;
    float circle_round_u = 400.0f;
    float circle_speed = 0.8f;
    // A bot's SOS call that lapsed, or that another bot said no to: it doesn't call again for this
    // long (owner, 2026-12-16).
    float sos_retry_s = 60.0f;

    // How it flies a fight, by skill (#375; design/bots_and_rules.md, Skill), each indexed by
    // BotSkill (Rookie, Seasoned, Veteran, Ace), its tuning keys `bots.<level>_*`:
    // - it holds Maneuver while the turn it wants is past this (degrees);
    std::array<float, kBotSkills> maneuver_deg{60.0f, 30.0f, 20.0f, 10.0f};
    // - and lets go of it below this times its stall speed in a full Maneuver turn;
    std::array<float, kBotSkills> speed_margin{1.05f, 1.2f, 1.3f, 1.4f};
    // - so slow, it holds its nose at least this far down to win speed back (degrees);
    std::array<float, kBotSkills> regain_pitch_deg{0.0f, 0.0f, 4.0f, 6.0f};
    // - and it notices an enemy on its tail after this long (s).
    std::array<float, kBotSkills> notice_s{2.0f, 1.0f, 0.6f, 0.3f};
    // An enemy is attacking a plane within this of it (u), its nose within this of it (degrees).
    // (The spec's start was 500 u; at that range an enemy behind is still out of its guns' reach,
    // and quick-noticing bots broke and switched targets at every enemy turning their way.)
    float attack_u = 300.0f;
    float attack_deg = 30.0f;
    // A Hunter lets its target go further than this (u); a Wingman its own past this share of the
    // cover range (base.cover_range_u) from the player it guards.
    float drop_u = 2500.0f;
    float wing_drop_share = 1.5f;
    // Picking the best shot: each degree off its nose counts as this far (u).
    float pick_turn_u = 8.0f;
    // An enemy is on a bot's tail within this of it (degrees), attacking it.
    float tail_deg = 60.0f;
    // A break, from an enemy on its tail, lasts this long (s).
    float break_s = 1.0f;
    // On its shot, its own target in its guns' reach and within this of its nose (degrees), a bot
    // finishes the shot before it breaks from an enemy on its tail (owner).
    float shot_deg = 30.0f;
    // Every bot looks this share of ai.avoid_s ahead for a collision, whatever its skill (owner,
    // #375): with the enemies' longer look-ahead it spent a quarter of a fight evading.
    float avoid_share = 0.4f;

    friend constexpr bool operator==(const BotParams&, const BotParams&) = default;
};

[[nodiscard]] const char* bot_behaviour_name(BotBehaviour b) noexcept;
[[nodiscard]] const char* bot_skill_name(BotSkill s) noexcept;
// Whether a behaviour can be picked: Bomber hunter waits for the bombers' return to the waves
// (#248; owner).
[[nodiscard]] bool bot_behaviour_open(BotBehaviour b) noexcept;
// Whether it flies on a player's wing, so its PLANE row picks that player (WINGS FOR OSPREY).
[[nodiscard]] bool flies_wing(BotBehaviour b) noexcept;
// What the panel says about the lit choice.
[[nodiscard]] std::string bot_behaviour_hint(BotBehaviour b);
[[nodiscard]] std::string bot_skill_hint(BotSkill s);

// The bots' callsigns: the owner's list (2026-12-14). Each bot draws one at random, never one in
// use in the game (step 3).
inline constexpr std::array<const char*, 46> kBotCallsigns = {
    "ORIOLE",  "SPARROW",   "SWALLOW",    "ROBIN",   "WREN",   "CRANE",      "JACKDAW",
    "PENGUIN", "PUFFIN",    "TOUCAN",     "PARROT",  "MACAW",  "CROW",       "VULTURE",
    "FINCH",   "CUCKOO",    "MALLARD",    "BLUEJAY", "HERON",  "KIWI",       "GOOSE",
    "SWAN",    "FALCON",    "CARDINAL",   "HAWK",    "EAGLE",  "PELICAN",    "ALBATROSS",
    "WIGEON",  "GROUSE",    "ROADRUNNER", "SWIFT",   "RAIL",   "SANDPIPER",  "WHIMBREL",
    "GODWIT",  "TURNSTONE", "JAEGER",     "GULL",    "PETREL", "KINGFISHER", "MERLIN",
    "KESTREL", "VIREO",     "SHRIKE",     "RAVEN",
};

// A new bot's callsign (owner): one from the list at random, never one already in use in the game
// (`in_use`: everyone's names, compared without regard to case). "" if every one is (never, with 46
// names and at most 8 seats).
[[nodiscard]] std::string draw_callsign(std::span<const std::string> in_use, Rng& rng);

} // namespace wof
