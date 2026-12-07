#pragma once

#include <SDL3/SDL.h>

#include "core/slot_list.hpp"

namespace wof::game {

// Draws the save slot list (core/slot_list.hpp, design/saves.md) over the whole view, with its
// dialog when one is open. `caret`: the name's cursor shows (it blinks).
void draw_slots(SDL_Renderer* r, const SlotList& l, int view_w, int view_h, bool caret);

} // namespace wof::game
