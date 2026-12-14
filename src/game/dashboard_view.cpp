#include "game/dashboard_view.hpp"

#include <cstddef>
#include <cstring>
#include <string_view>
#include <utility>

namespace wof::game {
namespace {

// The custom file if there is one, else the shipped one.
[[nodiscard]] std::string art_file(const std::string& base, const std::string& name,
                                   const char* folder) {
    const std::string at = std::string(folder) + "/" + name;
    const std::string custom = base + "custom/" + at;
    if (SDL_GetPathInfo(custom.c_str(), nullptr)) {
        return custom;
    }
    return base + "assets/" + at;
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
    const auto load = [&base](Art& art, const char* folder, PanelKind kind) {
        const std::string path = art_file(base, "layout.txt", folder);
        std::size_t size = 0;
        void* data = SDL_LoadFile(path.c_str(), &size);
        if (data == nullptr) {
            SDL_Log("no %s art: %s", folder, SDL_GetError());
            return;
        }
        std::string errors;
        if (!parse_art_layout(std::string_view(static_cast<const char*>(data), size), art.layout,
                              errors, kind)) {
            SDL_Log("%s has problems:\n%s", path.c_str(), errors.c_str());
        }
        SDL_free(data);
        for (const auto& [part, rect] : art.layout.parts) {
            Picture picture;
            if (load_picture(art_file(base, part + ".png", folder), picture)) {
                art.pictures.emplace(part, std::move(picture));
            } else {
                SDL_Log("%s art %s: %s", folder, part.c_str(), SDL_GetError());
            }
        }
    };
    load(war_, "dashboard", PanelKind::PreWar);
    load(jet_, "dashboard_jet", PanelKind::Jet);
    for (const std::string& name : damage_art_names()) {
        Picture picture;
        if (load_picture(art_file(base, name + ".png", "damage"), picture)) {
            jet_.pictures.emplace(name, picture);
            war_.pictures.emplace(name, std::move(picture));
        } else {
            SDL_Log("damage art %s: %s", name.c_str(), SDL_GetError());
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
    if (canopy_ != nullptr) {
        SDL_DestroyTexture(canopy_);
        canopy_ = nullptr;
    }
}

void DashboardView::draw_canopy(int w, int h) {
    if (canopy_ == nullptr || w != canopy_w_ || h != canopy_h_) {
        if (canopy_ != nullptr) {
            SDL_DestroyTexture(canopy_);
        }
        canopy_ =
            SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
        if (canopy_ == nullptr) {
            SDL_Log("canopy texture failed: %s", SDL_GetError());
            return;
        }
        SDL_SetTextureScaleMode(canopy_, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(canopy_, SDL_BLENDMODE_BLEND);
        canopy_w_ = w;
        canopy_h_ = h;
        Canvas c(w, h);
        paint_canopy(c, war_.pictures);
        SDL_UpdateTexture(canopy_, nullptr, c.pixels().data(),
                          w * static_cast<int>(sizeof(Colour)));
    }
    const SDL_FRect dst{0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)};
    SDL_RenderTexture(renderer_, canopy_, nullptr, &dst);
}

void DashboardView::draw(const PanelState& s, int view_w, int view_h, float slide) {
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
    const Art& art = s.panel == PanelKind::Jet ? jet_ : war_;
    paint_panel(canvas_, art.layout, art.pictures, s);
    SDL_UpdateTexture(texture_, nullptr, canvas_.pixels().data(),
                      kPanelW * static_cast<int>(sizeof(Colour)));

    // Sliding in, it's pushed down whole rows, the part below the bottom cut off.
    const auto top = static_cast<float>(view_h - kPanelH + panel_slide_rows(slide, kPanelH));
    // A wider screen: the panel's colour (and its top edge) out to both sides, sliding with it.
    const auto band = [this](Colour c, const SDL_FRect& r) {
        SDL_SetRenderDrawColor(renderer_, static_cast<Uint8>((c >> 16u) & 0xffu),
                               static_cast<Uint8>((c >> 8u) & 0xffu), static_cast<Uint8>(c & 0xffu),
                               255);
        SDL_RenderFillRect(renderer_, &r);
    };
    const auto wide = static_cast<float>(view_w);
    band(art.layout.fill, {0.0f, top, wide, static_cast<float>(kPanelH)});
    band(canvas_.at(0, 0), {0.0f, top, wide, 1.0f});
    band(canvas_.at(0, 1), {0.0f, top + 1.0f, wide, 1.0f});
    const SDL_FRect dst{static_cast<float>((view_w - kPanelW) / 2), top,
                        static_cast<float>(kPanelW), static_cast<float>(kPanelH)};
    SDL_RenderTexture(renderer_, texture_, nullptr, &dst);
}

} // namespace wof::game
