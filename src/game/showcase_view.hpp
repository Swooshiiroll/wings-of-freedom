#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <tuple>
#include <vector>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"
#include "core/raster.hpp"
#include "core/showcase.hpp"

namespace wof::game {

// The Hangar's pictures (core/showcase.hpp), each a model in a look drawn straight from the side
// and from above (core/raster's render_ortho) at a whole number of pixels to the u, baked on
// first use and kept until the Hangar closes.
class ShowcaseArt {
  public:
    explicit ShowcaseArt(SDL_Renderer* r) noexcept : renderer_(r) {}
    ~ShowcaseArt();
    ShowcaseArt(const ShowcaseArt&) = delete;
    ShowcaseArt& operator=(const ShowcaseArt&) = delete;

    struct Profile {
        SDL_Texture* texture = nullptr;
        int w = 0;
        int h = 0;
    };
    // `id` in `look` from the side and from above (nose up), at one scale, as big as both fit in
    // max_w x max_h (core/showcase.hpp, showcase_fit). `side_w` is the side view's share of the
    // width; the top view has the rest.
    struct Views {
        Profile side;
        Profile top;
        int side_w = 0;
    };
    Views views(ModelId id, Look look, int max_w, int max_h);
    void clear() noexcept;

  private:
    // One view of `model` at `px` to the u, cropped to what's drawn; `reach` is its farthest
    // corner from the origin, in u.
    Profile render(const std::vector<Block>& model, OrthoView view, int px, float reach);

    SDL_Renderer* renderer_;
    std::map<std::tuple<ModelId, Look, int, int>, Views> made_;
};

// Draws the Hangar over the whole view: the nation tab, the planes you own down the left, the lit
// one on the right from the side and from above, and its looks under it: Plain and the ones earned
// (a locked look isn't shown, owner, 2026-12-10).
void draw_showcase(SDL_Renderer* r, ShowcaseArt& art, const Showcase& s, const Progress& g,
                   int view_w, int view_h);

// The mouse over the Hangar: a plane row (its step in the line) or a look row. False if neither.
bool showcase_hit(const Showcase& s, const Progress& g, int view_w, int view_h, float x, float y,
                  bool& look, int& index);

} // namespace wof::game
