#include "game/dashboard_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string_view>

#include "core/pixel_font.hpp"

namespace wof::game {
namespace {

[[nodiscard]] SDL_FColor shade(Colour c) noexcept {
    const auto part = [c](unsigned shift) {
        return static_cast<float>((c >> shift) & 0xffu) / 255.0f;
    };
    return {part(16u), part(8u), part(0u), part(24u)};
}

void set_colour(SDL_Renderer* r, Colour c) {
    const SDL_FColor f = shade(c);
    SDL_SetRenderDrawColorFloat(r, f.r, f.g, f.b, f.a);
}

// The pixel font, `size` target pixels to each of its pixels.
void pixel_text(SDL_Renderer* r, float x, float y, std::string_view words, float size,
                Colour colour) {
    set_colour(r, colour);
    for (std::size_t i = 0; i < words.size(); ++i) {
        const Glyph g = glyph_of(words[i]);
        const float left = x + static_cast<float>(i) * static_cast<float>(kGlyphAdvance) * size;
        for (int row = 0; row < kGlyphH; ++row) {
            for (int col = 0; col < kGlyphW; ++col) {
                if (glyph_pixel(g, col, row)) {
                    const SDL_FRect dot{left + static_cast<float>(col) * size,
                                        y + static_cast<float>(row) * size, size, size};
                    SDL_RenderFillRect(r, &dot);
                }
            }
        }
    }
}

void thick_line(SDL_Renderer* r, SDL_FPoint a, SDL_FPoint b, float width, Colour colour) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float length = std::max(0.001f, std::hypot(dx, dy));
    const float nx = -dy / length * width * 0.5f;
    const float ny = dx / length * width * 0.5f;
    const SDL_FColor c = shade(colour);
    const std::array<SDL_Vertex, 4> v = {{{{a.x + nx, a.y + ny}, c, {0.0f, 0.0f}},
                                          {{b.x + nx, b.y + ny}, c, {0.0f, 0.0f}},
                                          {{b.x - nx, b.y - ny}, c, {0.0f, 0.0f}},
                                          {{a.x - nx, a.y - ny}, c, {0.0f, 0.0f}}}};
    constexpr std::array<int, 6> kQuad = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(r, nullptr, v.data(), 4, kQuad.data(), 6);
}

void disc(SDL_Renderer* r, SDL_FPoint at, float radius, Colour colour) {
    constexpr int kSides = 20;
    const SDL_FColor c = shade(colour);
    std::array<SDL_Vertex, kSides * 3> v{};
    for (int i = 0; i < kSides; ++i) {
        const auto point = [&](int k) {
            const float a = static_cast<float>(k) / static_cast<float>(kSides) * 2.0f *
                            std::numbers::pi_v<float>;
            return SDL_FPoint{at.x + std::cos(a) * radius, at.y + std::sin(a) * radius};
        };
        const auto k = static_cast<std::size_t>(i * 3);
        v[k] = {at, c, {0.0f, 0.0f}};
        v[k + 1] = {point(i), c, {0.0f, 0.0f}};
        v[k + 2] = {point(i + 1), c, {0.0f, 0.0f}};
    }
    SDL_RenderGeometry(r, nullptr, v.data(), kSides * 3, nullptr, 0);
}

} // namespace

DashboardView::DashboardView(SDL_Renderer* renderer, const std::string& base)
    : renderer_(renderer), base_(base) {
    const std::string path = file("layout.txt");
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
}

DashboardView::~DashboardView() {
    shutdown();
}

void DashboardView::shutdown() noexcept {
    for (auto& [name, t] : textures_) {
        if (t != nullptr) {
            SDL_DestroyTexture(t);
        }
    }
    textures_.clear();
}

std::string DashboardView::file(const std::string& name) const {
    const std::string custom = base_ + "custom/dashboard/" + name;
    if (SDL_GetPathInfo(custom.c_str(), nullptr)) {
        return custom;
    }
    return base_ + "assets/dashboard/" + name;
}

SDL_Texture* DashboardView::texture(const std::string& part) {
    const auto found = textures_.find(part);
    if (found != textures_.end()) {
        return found->second;
    }
    SDL_Texture* t = nullptr;
    if (SDL_Surface* s = SDL_LoadPNG(file(part + ".png").c_str())) {
        t = SDL_CreateTextureFromSurface(renderer_, s);
        SDL_DestroySurface(s);
    }
    if (t == nullptr) {
        SDL_Log("dashboard art %s: %s", part.c_str(), SDL_GetError());
    } else {
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    }
    textures_.emplace(part, t);
    return t;
}

void DashboardView::draw(const PanelState& s, PanelSize size, int view_w, int view_h, int scale) {
    // Art pixels to target pixels: medium art is the view's width, four art pixels to one.
    const float k = static_cast<float>(scale) * static_cast<float>(kPanelViewW) / layout_.width *
                    art_scale(size);
    const float width = static_cast<float>(view_w * scale);
    const float tall = static_cast<float>(panel_height(size) * scale);
    const float top = static_cast<float>(view_h * scale) - tall;
    const float left = std::round((width - layout_.width * k) * 0.5f);

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    // A panel narrower than the screen (small, or a wide screen): its colour out to both sides.
    const SDL_FRect behind{0.0f, top, width, tall};
    set_colour(renderer_, layout_.fill);
    SDL_RenderFillRect(renderer_, &behind);

    const std::vector<ArtDraw> draws = panel_art(layout_, s);
    if (draws.empty()) { // no art: the message at least
        pixel_text(renderer_, 8.0f, top + 8.0f, s.message, static_cast<float>(scale),
                   rgb(230, 226, 204));
        return;
    }
    const auto at = [&](float x, float y) { return SDL_FPoint{left + x * k, top + y * k}; };
    for (const ArtDraw& d : draws) {
        switch (d.kind) {
        case ArtDraw::Kind::Image: {
            SDL_Texture* t = texture(d.part);
            if (t == nullptr) {
                break;
            }
            // Our own corners, not SDL_RenderTextureRotated: see core/dashboard_art.hpp.
            const std::array<ArtPoint, 4> corners = art_corners(d);
            const std::array<SDL_FPoint, 4> uv = {{{d.src_x, 0.0f},
                                                   {d.src_x + d.src_w, 0.0f},
                                                   {d.src_x + d.src_w, 1.0f},
                                                   {d.src_x, 1.0f}}};
            const SDL_FColor tint = shade(d.colour);
            std::array<SDL_Vertex, 4> v{};
            for (std::size_t i = 0; i < v.size(); ++i) {
                v[i] = {at(corners[i].x, corners[i].y), tint, uv[i]};
            }
            constexpr std::array<int, 6> kQuad = {0, 1, 2, 0, 2, 3};
            SDL_RenderGeometry(renderer_, t, v.data(), 4, kQuad.data(), 6);
            break;
        }
        case ArtDraw::Kind::Text: {
            const float px = std::max(1.0f, std::round(d.scale * k));
            const float across = static_cast<float>(text_width(d.text)) * px;
            const SDL_FPoint p = at(d.x, d.y);
            const float x = std::round(d.right ? p.x - across : p.x - across * 0.5f);
            const float y = std::round(p.y - static_cast<float>(kGlyphH) * px * 0.5f);
            if (d.plate) {
                const SDL_FRect plate{x - px, y - px, across + px * 2.0f,
                                      static_cast<float>(kGlyphH + 2) * px};
                set_colour(renderer_, rgb(18, 18, 16));
                SDL_RenderFillRect(renderer_, &plate);
            }
            pixel_text(renderer_, x, y, d.text, px, d.colour);
            break;
        }
        case ArtDraw::Kind::Line:
            thick_line(renderer_, at(d.x, d.y), at(d.w, d.h), std::max(1.0f, 3.0f * k), d.colour);
            break;
        case ArtDraw::Kind::Dot:
            disc(renderer_, at(d.x, d.y), d.w * k, d.colour);
            break;
        }
    }
}

} // namespace wof::game
