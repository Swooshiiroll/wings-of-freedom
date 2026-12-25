#pragma once

#include <SDL3/SDL.h>

#include <cstdint>

#include "core/kill_feed.hpp"
#include "core/kill_feed_art.hpp"

namespace wof::game {

// Shows multiplayer's kill feed (#469, design/kill_feed.md): core/kill_feed_art's picture, uploaded
// again only when a row comes or goes, drawn 1:1 in the view's art pixels.
class FeedView {
  public:
    explicit FeedView(SDL_Renderer* r) noexcept : renderer_(r) {}
    ~FeedView();
    FeedView(const FeedView&) = delete;
    FeedView& operator=(const FeedView&) = delete;

    // In the top right corner of a view `view_w` wide, its first row at `top`. Gives where its last
    // row ends, or 0 with nothing to show.
    int draw(const KillFeed& feed, int view_w, int top);

  private:
    void drop() noexcept;

    SDL_Renderer* renderer_;
    FeedArt art_;
    SDL_Texture* texture_ = nullptr;
    int w_ = 0;
    int h_ = 0;
    std::uint32_t shown_ = 0; // the feed's version in the texture
};

} // namespace wof::game
