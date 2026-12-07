#pragma once

#include <SDL3/SDL.h>

#include "core/launcher_ui.hpp"

namespace wof::launcher {

// Draws the launcher's main screen (core/launcher_ui.hpp, design/launcher.md) over the whole view.
// `icon`: the game's 32 x 32 app icon, drawn 1:1 in the corner (nullptr: none).
void draw_launcher(SDL_Renderer* r, const LauncherScreen& s, SDL_Texture* icon, int view_w,
                   int view_h);

} // namespace wof::launcher
