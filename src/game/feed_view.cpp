#include "game/feed_view.hpp"

#include "core/canvas.hpp"

namespace wof::game {

FeedView::~FeedView() {
    drop();
}

void FeedView::drop() noexcept {
    if (texture_ != nullptr) {
        SDL_DestroyTexture(texture_);
        texture_ = nullptr;
    }
}

int FeedView::draw(const KillFeed& feed, int view_w, int top) {
    if (feed.rows().empty()) {
        return 0;
    }
    if (texture_ == nullptr || shown_ != feed.version()) {
        drop();
        const Canvas picture = art_.draw(feed.rows());
        w_ = picture.width();
        h_ = picture.height();
        shown_ = feed.version();
        texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
                                     w_, h_);
        if (texture_ == nullptr) {
            return 0;
        }
        SDL_UpdateTexture(texture_, nullptr, picture.pixels().data(), w_ * 4);
        SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_BLEND);
    }
    constexpr int kMargin = 4;
    const SDL_FRect at{static_cast<float>(view_w - kMargin - w_), static_cast<float>(top),
                       static_cast<float>(w_), static_cast<float>(h_)};
    SDL_RenderTexture(renderer_, texture_, nullptr, &at);
    return top + h_;
}

} // namespace wof::game
