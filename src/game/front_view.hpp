#pragma once

#include <SDL3/SDL.h>

#include "core/front.hpp"

namespace wof::game {

// Draws the title and campaign mode screens (core/front.hpp) over the whole view.
void draw_front(SDL_Renderer* r, const Front& f, int view_w, int view_h);

} // namespace wof::game
