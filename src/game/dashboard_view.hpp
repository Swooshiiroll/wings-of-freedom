#pragma once

#include <SDL3/SDL.h>

#include <string>

#include "core/dashboard_art.hpp"

namespace wof::game {

// Draws the cockpit dashboard across the bottom of the view: painted from its art on a canvas
// each frame (core/dashboard_art.hpp) and uploaded as one texture, centred, with the panel's
// colour filling any wider screen. The pre-war art is read from assets/dashboard beside the game,
// the jet's from assets/dashboard_jet and the XF-77 Starling's from assets/dashboard_starling; a
// PNG or layout.txt in custom/<folder> takes its place (updates leave that alone). The cockpit
// damage art is read the same way from assets/damage and custom/damage.
class DashboardView {
  public:
    // `base` is the game's folder, with its trailing separator.
    DashboardView(SDL_Renderer* renderer, const std::string& base);
    ~DashboardView();
    DashboardView(const DashboardView&) = delete;
    DashboardView& operator=(const DashboardView&) = delete;

    // At the bottom of the current render target, view_w x view_h art pixels. `slide` is how much
    // of the panel is still below the bottom (the mission intro's slide up, core/intro.hpp's
    // panel_slide): 1 all of it, 0 none, the panel and its colour beside it pushed down by that
    // share of its height in whole rows (panel_slide_rows).
    void draw(const PanelState& s, int view_w, int view_h, float slide = 0.0f);

    // Shot down: the shattered canopy over the w x h play area at the target's top left.
    void draw_canopy(int w, int h);

    // Frees the texture. Before the renderer goes away.
    void shutdown() noexcept;

  private:
    // One panel's layout and pictures, the damage art among them.
    struct Art {
        ArtLayout layout;
        ArtPictures pictures;
    };

    SDL_Renderer* renderer_;
    SDL_Texture* texture_ = nullptr;
    Art war_;
    Art jet_;
    Art starling_;
    Canvas canvas_{kPanelW, kPanelH};
    SDL_Texture* canopy_ = nullptr; // painted once for each size
    int canopy_w_ = 0;
    int canopy_h_ = 0;
};

} // namespace wof::game
