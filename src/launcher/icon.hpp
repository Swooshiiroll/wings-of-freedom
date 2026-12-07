#pragma once

#include <SDL3/SDL.h>

#include <string>

namespace wof::launcher {

// The game's app icon (assets/icon, #249) beside the launcher: `folder` is that assets/icon/.

// For the window and the taskbar: icon-64.png and its other sizes.
void set_window_icon(SDL_Window* window, const std::string& folder);
// One of its PNGs (icon-16.png for the main screen's header, icon-32.png for the splash), to
// draw 1:1. nullptr if it can't be read.
SDL_Texture* load_icon(SDL_Renderer* r, const std::string& file);

// assets/icon/ beside the launcher.
[[nodiscard]] std::string icon_folder();

} // namespace wof::launcher
