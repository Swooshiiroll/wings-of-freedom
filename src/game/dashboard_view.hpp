#pragma once

#include <SDL3/SDL.h>

#include <string>

#include "core/dashboard_art.hpp"

namespace wof::game {

// Draws the cockpit dashboard across the bottom of the view: painted from its art on a canvas
// each frame (core/dashboard_art.hpp) and uploaded as one texture, centred, with the panel's
// colour filling any wider screen. The art is read from assets/dashboard beside the game; a PNG
// or layout.txt in custom/dashboard takes its place (updates leave that alone).
class DashboardView {
  public:
    // `base` is the game's folder, with its trailing separator.
    DashboardView(SDL_Renderer* renderer, const std::string& base);
    ~DashboardView();
    DashboardView(const DashboardView&) = delete;
    DashboardView& operator=(const DashboardView&) = delete;

    // At the bottom of the current render target, view_w x view_h art pixels.
    void draw(const PanelState& s, int view_w, int view_h);

    // Frees the texture. Before the renderer goes away.
    void shutdown() noexcept;

  private:
    SDL_Renderer* renderer_;
    SDL_Texture* texture_ = nullptr;
    ArtLayout layout_;
    ArtPictures art_;
    Canvas canvas_{kPanelW, kPanelH};
};

} // namespace wof::game
