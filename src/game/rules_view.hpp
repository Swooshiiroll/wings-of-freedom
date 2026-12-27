#pragma once

#include <SDL3/SDL.h>

#include <string>

#include "core/game_rules.hpp"

namespace wof::game {

// The GAME RULES page (design/bots_and_rules.md, #361): in multiplayer the lobby's (`host` names
// whose rules they are on a player's read-only page), in singleplayer the save slot's. One style
// for both (owner): a framed panel over the screen it opens from, which the caller draws first.
// Step 1 draws it from samples for the owner's approval.
void draw_rules_page(SDL_Renderer* r, const RulesContext& ctx, const GameRules& rules,
                     const RulesPage& page, const std::string& host, int view_w, int view_h);
// The slot's page from a sample (--menu rules; an Allied pilot's, or a German one's; `locked`, once
// it has flown: --menu rules-locked).
void draw_rules_sample(SDL_Renderer* r, bool allied_pilot, bool locked, int view_w, int view_h);

} // namespace wof::game
