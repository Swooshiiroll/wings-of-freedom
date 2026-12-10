#pragma once

#include <SDL3/SDL.h>

#include "core/front.hpp"

namespace wof::game {

// Draws the title and campaign mode screens (core/front.hpp) over the whole view. The title shows
// `version`, the build's full version (design/saves.md, Versions).
void draw_front(SDL_Renderer* r, const Front& f, int view_w, int view_h, const char* version,
                const char* save = "");

} // namespace wof::game
