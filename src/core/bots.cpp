#include "core/bots.hpp"

#include <algorithm>
#include <vector>

#include "core/slots.hpp"

namespace wof {

std::string draw_callsign(std::span<const std::string> in_use, Rng& rng) {
    std::vector<const char*> free;
    for (const char* name : kBotCallsigns) {
        if (std::none_of(in_use.begin(), in_use.end(),
                         [name](const std::string& n) { return same_name(n, name); })) {
            free.push_back(name);
        }
    }
    if (free.empty()) {
        return "";
    }
    return free[rng.next_below(static_cast<std::uint32_t>(free.size()))];
}

const char* bot_behaviour_name(BotBehaviour b) noexcept {
    switch (b) {
    case BotBehaviour::Hunter:
        return "HUNTER";
    case BotBehaviour::Wingman:
        return "WINGMAN";
    case BotBehaviour::WingmanThenHunter:
        return "WINGMAN, THEN HUNTER";
    case BotBehaviour::BomberHunter:
        return "BOMBER HUNTER";
    }
    return "?";
}

const char* bot_skill_name(BotSkill s) noexcept {
    switch (s) {
    case BotSkill::Rookie:
        return "ROOKIE";
    case BotSkill::Seasoned:
        return "SEASONED";
    case BotSkill::Veteran:
        return "VETERAN";
    case BotSkill::Ace:
        return "ACE";
    }
    return "?";
}

bool bot_behaviour_open(BotBehaviour b) noexcept {
    return b != BotBehaviour::BomberHunter;
}

bool flies_wing(BotBehaviour b) noexcept {
    return b == BotBehaviour::Wingman || b == BotBehaviour::WingmanThenHunter;
}

std::string bot_behaviour_hint(BotBehaviour b) {
    switch (b) {
    case BotBehaviour::Hunter:
        return "Goes after the enemies on its own, picking its own targets, like a player.";
    case BotBehaviour::Wingman:
        return "Keeps station on its player's wing, and fights the enemies near them.";
    case BotBehaviour::WingmanThenHunter:
        return "A wingman that hunts on its own while its player is at base, down or joining.";
    case BotBehaviour::BomberHunter:
        return "Goes for the bombers first. It comes when bombers are back in the waves.";
    }
    return "";
}

std::string bot_skill_hint(BotSkill s) {
    switch (s) {
    case BotSkill::Rookie:
        return "Flies like wave 1's enemies.";
    case BotSkill::Seasoned:
        return "Flies like wave 4's enemies.";
    case BotSkill::Veteran:
        return "Flies like wave 7's enemies, the best an enemy gets.";
    case BotSkill::Ace:
        return "Better than any enemy.";
    }
    return "";
}

} // namespace wof
