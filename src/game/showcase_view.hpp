#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <tuple>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"
#include "core/showcase.hpp"

namespace wof::game {

// The Hangar's side profiles (core/showcase.hpp), each a model in a look drawn straight from the
// side (core/raster's render_ortho) at a whole number of pixels to the u, baked on first use and
// kept until the Hangar closes.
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
    // `id` in `look`, as big as fits in max_w x max_h.
    Profile profile(ModelId id, Look look, int max_w, int max_h);
    void clear() noexcept;

  private:
    SDL_Renderer* renderer_;
    std::map<std::tuple<ModelId, Look, int, int>, Profile> made_;
};

// Draws the Hangar over the whole view: the nation tab, the planes you own down the left, the lit
// one large in side profile on the right, and its looks under it: Plain and the ones earned (a
// locked look isn't shown, owner, 2026-12-10).
void draw_showcase(SDL_Renderer* r, ShowcaseArt& art, const Showcase& s, const Progress& g,
                   int view_w, int view_h);

// The mouse over the Hangar: a plane row (its step in the line) or a look row. False if neither.
bool showcase_hit(const Showcase& s, const Progress& g, int view_w, int view_h, float x, float y,
                  bool& look, int& index);

} // namespace wof::game
