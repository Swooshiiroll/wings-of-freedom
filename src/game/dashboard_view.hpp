#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <string>

#include "core/dashboard_art.hpp"

namespace wof::game {

// Draws the cockpit dashboard from its art (core/dashboard_art.hpp) at the window's own
// resolution, across the bottom of the view. The art is read from assets/dashboard beside the
// game; a PNG or layout.txt in custom/dashboard takes its place (updates leave that alone).
class DashboardView {
  public:
    // `base` is the game's folder, with its trailing separator.
    DashboardView(SDL_Renderer* renderer, const std::string& base);
    ~DashboardView();
    DashboardView(const DashboardView&) = delete;
    DashboardView& operator=(const DashboardView&) = delete;

    // At the bottom of the current render target, which shows a view_w x view_h view at `scale`
    // target pixels per view pixel. Art wider than the view (large) loses its ends.
    void draw(const PanelState& s, PanelSize size, int view_w, int view_h, int scale);

    // Frees the textures. Before the renderer goes away.
    void shutdown() noexcept;

  private:
    [[nodiscard]] std::string file(const std::string& name) const; // the custom one first
    [[nodiscard]] SDL_Texture* texture(const std::string& part);

    SDL_Renderer* renderer_;
    std::string base_;
    ArtLayout layout_;
    std::map<std::string, SDL_Texture*, std::less<>> textures_; // nullptr: didn't load
};

} // namespace wof::game
