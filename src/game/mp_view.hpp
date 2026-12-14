#pragma once

#include <SDL3/SDL.h>

#include "core/mp_screens.hpp"

namespace wof::game {

// Multiplayer's screens (design/multiplayer.md, The screens): the full-screen ones in place of
// the battle, the scoreboard, the respawn view and the base panel over it. Phase 1 draws them
// from samples, as mock-ups for the owner (`--menu mp-name|mp|mp-host|mp-join|mp-lobby|
// scoreboard|spectate|mp-base`).
void draw_mp_screen(SDL_Renderer* r, MpScreen screen, const MpSample& m, int view_w, int view_h,
                    bool caret);

} // namespace wof::game
