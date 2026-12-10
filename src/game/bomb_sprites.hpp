#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <unordered_map>

#include "core/planes.hpp"
#include "core/view_xf.hpp"
#include "core/weapons.hpp"

namespace wof::game {

// Draws falling bombs as the baked models of core/bomb_model (design/bomb_effects.md). A bomb is
// tiny, so each pose is baked on the main thread the first time it is seen, and kept: the same few
// sprites (a nation, a weight, a size step, a heading and a pitch) are reused all sortie. Like the
// planes, a bomb is never stretched: each size step is baked as pixel art.
class BombSprites {
  public:
    BombSprites() = default;
    ~BombSprites();
    BombSprites(const BombSprites&) = delete;
    BombSprites& operator=(const BombSprites&) = delete;

    // The bomb `b` of `nation`, sized by its depth, its nose along its path. `radius_100lb_u` is
    // the 100 lb blast's radius (it gives the weight back from the bomb's own), `px_100lb` how many
    // pixels long a 100 lb bomb is drawn (`look.bomb_px`), and `min_px` the shortest any bomb is
    // drawn at any size step (`look.bomb_min_px`).
    void draw(SDL_Renderer* r, const Bomb& b, Nation nation, const ViewXf& xf, float radius_100lb_u,
              float px_100lb, float min_px);

    // Frees every baked sprite (a changed `look.bomb_px` or `look.bomb_min_px` bakes them again).
    void clear() noexcept;

    [[nodiscard]] std::size_t cached() const noexcept { return textures_.size(); }

  private:
    struct Entry {
        SDL_Texture* texture = nullptr;
        int cell = 0;
    };
    std::unordered_map<std::uint64_t, Entry> textures_;
    float px_ = 0.0f;     // the size the cache was baked at
    float min_px_ = 0.0f; // and the shortest a bomb was drawn
};

} // namespace wof::game
