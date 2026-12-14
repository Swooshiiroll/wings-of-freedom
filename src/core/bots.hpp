#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace wof {

// Bots: AI teammates in a multiplayer game's empty seats (design/bots_and_rules.md, Bots; #361).
// Step 1 draws their lobby rows and panel on the mock-ups; step 3 flies them.

enum class BotBehaviour : std::uint8_t { Hunter, Wingman, WingmanThenHunter, BomberHunter };
inline constexpr int kBotBehaviours = 4;
enum class BotSkill : std::uint8_t { Rookie, Seasoned, Veteran, Ace };
inline constexpr int kBotSkills = 4;

// A bot's panel (owner, 2026-12-14): a new one starts as a Seasoned Wingman on the host, whose
// plane it copies.
struct BotSetup {
    BotBehaviour behaviour = BotBehaviour::Wingman;
    BotSkill skill = BotSkill::Seasoned;
    int copies = 0; // the seat whose plane it copies: a wingman's player; the host's (seat 0)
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

} // namespace wof
