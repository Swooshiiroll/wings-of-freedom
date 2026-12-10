#include "game/pad_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "core/canvas.hpp"
#include "core/colour.hpp"
#include "core/pad_drawing.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

// A canvas's pixels, drawn 1:1 into the view.
void blit(SDL_Renderer* r, const Canvas& c, float x, float y) {
    for (int row = 0; row < c.height(); ++row) {
        for (int col = 0; col < c.width(); ++col) {
            const Colour p = c.at(col, row);
            if ((p >> 24u) == 0u) {
                continue;
            }
            SDL_SetRenderDrawColor(r, static_cast<Uint8>(p >> 16u), static_cast<Uint8>(p >> 8u),
                                   static_cast<Uint8>(p), static_cast<Uint8>(p >> 24u));
            const SDL_FRect dot{x + static_cast<float>(col), y + static_cast<float>(row), 1.0f,
                                1.0f};
            SDL_RenderFillRect(r, &dot);
        }
    }
}

float icon(SDL_Renderer* r, float x, float y, PadFamily f, PadButton b, bool strip = false) {
    Canvas c(pad_icon_width(f, b), kPadIconH);
    (strip ? draw_pad_strip_icon : draw_pad_icon)(c, 0, 0, f, b);
    blit(r, c, x, y);
    return static_cast<float>(c.width());
}

[[nodiscard]] float prompt_width(const std::string& words, PadFamily f) {
    float w = 0.0f;
    for (const char ch : words) {
        w += is_pad_token(ch) ? static_cast<float>(pad_icon_width(f, token_button(ch))) + 1.0f
                              : ui::kGlyph;
    }
    return w;
}

// The pad's drawing, as a texture: made again only when another pad's is wanted.
void draw_pad(SDL_Renderer* r, float x, float y, PadModel m) {
    static SDL_Texture* texture = nullptr;
    static SDL_Renderer* owner = nullptr;
    static int drawn = -1;
    if (texture == nullptr || owner != r) {
        texture = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
                                    kPadDrawW, kPadDrawH);
        if (texture == nullptr) {
            return;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        owner = r;
        drawn = -1;
    }
    if (drawn != static_cast<int>(m)) {
        Canvas c(kPadDrawW, kPadDrawH);
        draw_pad_model(c, 0, 0, m);
        SDL_UpdateTexture(texture, nullptr, c.pixels().data(),
                          kPadDrawW * static_cast<int>(sizeof(Colour)));
        drawn = static_cast<int>(m);
    }
    const SDL_FRect dst{x, y, static_cast<float>(kPadDrawW), static_cast<float>(kPadDrawH)};
    SDL_RenderTexture(r, texture, nullptr, &dst);
}

// What a button does, in words short enough for the drawing's margins.
[[nodiscard]] const char* job(const PadBindings& buttons, PadButton b) {
    if (b == PadButton::Start) {
        return "PAUSE"; // whatever else is bound
    }
    constexpr std::array<const char*, kActions> kWords = {
        "",        "",        "",         "",     "",       "",     "GUNS",
        "CANNONS", "HEAVY",   "SWITCH",   "WAVE", "TARGET", "AIM",  "AUTO",
        "EXTING.", "ZOOM IN", "ZOOM OUT", "SOS",  "TURN",   "RADAR"};
    for (std::size_t i = 0; i < kActions; ++i) {
        if (buttons[i] == static_cast<std::int8_t>(b)) {
            return kWords[i];
        }
    }
    return "-";
}

constexpr std::array<PadButton, 7> kLeftButtons{
    PadButton::LeftTrigger, PadButton::LeftShoulder, PadButton::LeftStick, PadButton::DpadUp,
    PadButton::DpadDown,    PadButton::DpadLeft,     PadButton::DpadRight};
constexpr std::array<PadButton, 8> kRightButtons{PadButton::RightTrigger,
                                                 PadButton::RightShoulder,
                                                 PadButton::Start,
                                                 PadButton::Y,
                                                 PadButton::B,
                                                 PadButton::X,
                                                 PadButton::A,
                                                 PadButton::RightStick};

} // namespace

void prompt_centred(SDL_Renderer* r, float cx, float y, const std::string& words, PadFamily f,
                    SDL_Color c) {
    float x = std::floor(cx - prompt_width(words, f) * 0.5f);
    for (const char ch : words) {
        if (is_pad_token(ch)) {
            x += icon(r, x, y, f, token_button(ch)) + 1.0f;
        } else {
            ui::text(r, x, y + 1.0f, std::string(1, ch), c);
            x += ui::kGlyph;
        }
    }
}

void draw_controller_page(SDL_Renderer* r, const ControllerPage& page, int view_w, int view_h) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const auto w = static_cast<float>(view_w);
    // Laid out for the smallest view and centred in a bigger one, as menu_layout has the rows.
    const auto ox = static_cast<float>(std::max(0, view_w - 480) / 2);
    const auto oy = static_cast<float>(std::max(0, view_h - 270) / 2);
    ui::fill(r, {0.0f, 0.0f, w, static_cast<float>(view_h)}, {0, 0, 0, 130});
    ui::fill(r, {ox + 4.0f, oy + 4.0f, 472.0f, 262.0f}, {18, 24, 32, 240});
    const PadFamily family = family_of(page.model);
    ui::centred(r, 0.0f, w, oy + 10.0f, "CONTROLLER", ui::kTitle);

    const float left = ox + 10.0f;
    constexpr float kListW = 212.0f;
    constexpr float kRowH = 11.0f;
    float y = oy + 26.0f;
    for (std::size_t i = 0; i < page.rows.size(); ++i, y += kRowH) {
        const ControllerRow& row = page.rows[i];
        const bool lit = static_cast<int>(i) == page.lit;
        if (lit) {
            const SDL_Color bar =
                page.capturing ? SDL_Color{150, 90, 40, 255} : SDL_Color{70, 82, 104, 255};
            ui::fill(r, {left, y - 1.0f, kListW, kRowH - 1.0f}, bar);
        }
        const SDL_Color c = lit ? ui::kTitle : ui::kText;
        ui::text(r, left + 4.0f, y + 1.0f, row.label, c);
        if (!row.value.empty()) {
            ui::text_right(r, left + kListW - 4.0f, y + 1.0f, "< " + row.value + " >", c);
        } else if (lit && page.capturing) {
            ui::text_right(r, left + kListW - 4.0f, y + 1.0f, "...", c);
        } else if (row.button >= 0) {
            const auto b = static_cast<PadButton>(row.button);
            icon(r, left + kListW - 4.0f - static_cast<float>(pad_icon_width(family, b)), y, family,
                 b);
        }
    }

    // The picture: the pad, with each button's job beside it.
    const float art_x = ox + 228.0f;
    constexpr float kArtW = 244.0f;
    draw_pad(r, art_x + std::floor((kArtW - static_cast<float>(kPadDrawW)) * 0.5f), oy + 24.0f,
             page.model);
    const auto jobs = [&](float x, const auto& buttons) {
        float ly = oy + 141.0f;
        for (const PadButton b : buttons) {
            const float iw = icon(r, x, ly, family, b);
            ui::text(r, x + iw + 4.0f, ly + 1.0f, job(page.buttons, b), ui::kText);
            ly += 11.0f;
        }
    };
    jobs(art_x + 12.0f, kLeftButtons);
    jobs(art_x + 128.0f, kRightButtons);

    // The sticks themselves, which can't be rebound.
    ui::text(r, art_x + 12.0f, oy + 232.0f, "L STICK: FLY", ui::kDim);
    ui::text(r, art_x + 128.0f, oy + 232.0f, "R: THROTTLE", ui::kDim);

    const std::string a{pad_token(PadButton::A)};
    const std::string x{pad_token(PadButton::X)};
    const std::string b{pad_token(PadButton::B)};
    const std::string start{pad_token(PadButton::Start)};
    const std::string hint = page.capturing ? "PRESS A BUTTON   " + start + " cancel"
                                            : a + " rebind   " + x + " clear   " + b + " back";
    prompt_centred(r, w * 0.5f, oy + 252.0f, hint, family, ui::kDim);
}

void draw_pad_offer(SDL_Renderer* r, PadFamily f, const std::string& pad, int view_w, int view_h) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const float cx = static_cast<float>(view_w) * 0.5f;
    const float top = std::floor(static_cast<float>(view_h) * 0.5f) - 28.0f;
    ui::fill(r, {cx - 120.0f, top, 240.0f, 56.0f}, {18, 24, 32, 245});
    ui::frame(r, {cx - 120.0f, top, 240.0f, 56.0f}, ui::kTitle);
    ui::centred(r, cx - 120.0f, 240.0f, top + 8.0f, "USE THIS PAD?", ui::kTitle);
    ui::centred(r, cx - 120.0f, 240.0f, top + 22.0f, pad, ui::kDim);
    const std::string answers =
        std::string{pad_token(PadButton::A)} + " YES     " + pad_token(PadButton::B) + " NO";
    prompt_centred(r, cx, top + 38.0f, answers, f, ui::kText);
}

} // namespace wof::game
