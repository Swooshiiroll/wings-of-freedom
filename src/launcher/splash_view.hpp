#pragma once

#include <SDL3/SDL.h>

#include "core/launcher_splash.hpp"

namespace wof::launcher {

// Draws the update check's splash (core/launcher_splash.hpp, design/launcher.md, The update check
// at start) over its kSplashW x kSplashH view. `icon`: the game's 32 x 32 app icon, drawn 1:1
// (nullptr: none).
void draw_splash(SDL_Renderer* r, const LauncherSplash& s, SDL_Texture* icon);

} // namespace wof::launcher
