#include "game/dashboard_view.hpp"

#include <cstddef>
#include <cstring>
#include <string_view>
#include <utility>

namespace wof::game {
namespace {

// The custom file if there is one, else the shipped one.
[[nodiscard]] std::string art_file(const std::string& base, const std::string& name) {
    const std::string custom = base + "custom/dashboard/" + name;
    if (SDL_GetPathInfo(custom.c_str(), nullptr)) {
        return custom;
    }
    return base + "assets/dashboard/" + name;
}

[[nodiscard]] bool load_picture(const std::string& path, Picture& out) {
    SDL_Surface* loaded = SDL_LoadPNG(path.c_str());
    if (loaded == nullptr) {
        return false;
    }
    SDL_Surface* s = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_ARGB8888);
    SDL_DestroySurface(loaded);
    if (s == nullptr) {
        return false;
    }
    out.w = s->w;
    out.h = s->h;
    out.pixels.resize(static_cast<std::size_t>(s->w) * static_cast<std::size_t>(s->h));
    const auto row = static_cast<std::size_t>(s->w) * sizeof(Colour);
    for (int y = 0; y < s->h; ++y) {
        std::memcpy(
            out.pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(s->w),
            static_cast<const Uint8*>(s->pixels) + static_cast<std::ptrdiff_t>(y) * s->pitch, row);
    }
    SDL_DestroySurface(s);
    return true;
}

} // namespace

DashboardView::DashboardView(SDL_Renderer* renderer, const std::string& base)
    : renderer_(renderer) {
    const std::string path = art_file(base, "layout.txt");
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        SDL_Log("no dashboard art: %s", SDL_GetError());
        return;
    }
    std::string errors;
    if (!parse_art_layout(std::string_view(static_cast<const char*>(data), size), layout_,
                          errors)) {
        SDL_Log("%s has problems:\n%s", path.c_str(), errors.c_str());
    }
    SDL_free(data);
    for (const auto& [part, rect] : layout_.parts) {
        Picture picture;
        if (load_picture(art_file(base, part + ".png"), picture)) {
            art_.emplace(part, std::move(picture));
        } else {
            SDL_Log("dashboard art %s: %s", part.c_str(), SDL_GetError());
        }
    }
}

DashboardView::~DashboardView() {
    shutdown();
}

void DashboardView::shutdown() noexcept {
    if (texture_ != nullptr) {
        SDL_DestroyTexture(texture_);
        texture_ = nullptr;
    }
}

void DashboardView::draw(const PanelState& s, int view_w, int view_h) {
    if (texture_ == nullptr) {
        texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING, kPanelW, kPanelH);
        if (texture_ == nullptr) {
            SDL_Log("dashboard texture failed: %s", SDL_GetError());
            return;
        }
        SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_NONE);
    }
    paint_panel(canvas_, layout_, art_, s);
    SDL_UpdateTexture(texture_, nullptr, canvas_.pixels().data(),
                      kPanelW * static_cast<int>(sizeof(Colour)));

    const auto top = static_cast<float>(view_h - kPanelH);
    // A wider screen: the panel's colour (and its top edge) out to both sides.
    const auto band = [this](Colour c, const SDL_FRect& r) {
        SDL_SetRenderDrawColor(renderer_, static_cast<Uint8>((c >> 16u) & 0xffu),
                               static_cast<Uint8>((c >> 8u) & 0xffu), static_cast<Uint8>(c & 0xffu),
                               255);
        SDL_RenderFillRect(renderer_, &r);
    };
    const auto wide = static_cast<float>(view_w);
    band(layout_.fill, {0.0f, top, wide, static_cast<float>(kPanelH)});
    band(canvas_.at(0, 0), {0.0f, top, wide, 1.0f});
    band(canvas_.at(0, 1), {0.0f, top + 1.0f, wide, 1.0f});
    const SDL_FRect dst{static_cast<float>((view_w - kPanelW) / 2), top,
                        static_cast<float>(kPanelW), static_cast<float>(kPanelH)};
    SDL_RenderTexture(renderer_, texture_, nullptr, &dst);
}

} // namespace wof::game
