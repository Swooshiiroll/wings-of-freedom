#include "launcher/icon.hpp"

namespace wof::launcher {

void set_window_icon(SDL_Window* window, const std::string& folder) {
    SDL_Surface* icon = SDL_LoadPNG((folder + "icon-64.png").c_str());
    if (icon == nullptr) {
        SDL_Log("no window icon: %s", SDL_GetError());
        return;
    }
    for (const char* name :
         {"icon-16.png", "icon-32.png", "icon-48.png", "icon-128.png", "icon-256.png"}) {
        SDL_Surface* other = SDL_LoadPNG((folder + name).c_str());
        if (other != nullptr) {
            SDL_AddSurfaceAlternateImage(icon, other); // the icon keeps its own reference
            SDL_DestroySurface(other);
        }
    }
    if (!SDL_SetWindowIcon(window, icon)) {
        SDL_Log("window icon not set: %s", SDL_GetError());
    }
    SDL_DestroySurface(icon);
}

SDL_Texture* load_icon(SDL_Renderer* r, const std::string& file) {
    SDL_Surface* s = SDL_LoadPNG(file.c_str());
    if (s == nullptr) {
        SDL_Log("no icon %s: %s", file.c_str(), SDL_GetError());
        return nullptr;
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    SDL_DestroySurface(s);
    if (t != nullptr) {
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    }
    return t;
}

std::string icon_folder() {
    const char* base = SDL_GetBasePath();
    return std::string(base != nullptr ? base : "") + "assets/icon/";
}

} // namespace wof::launcher
