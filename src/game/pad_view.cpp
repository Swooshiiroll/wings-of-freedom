#include "game/pad_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "core/canvas.hpp"
#include "core/colour.hpp"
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

// The pad itself, 110 x 80: its outline, with its buttons where they are.
constexpr int kPadW = 112;
constexpr int kPadH = 84;

struct Spot {
    PadButton b;
    int x; // the middle of the button on the pad
    int y;
};

[[nodiscard]] std::array<Spot, 15> spots(PadFamily f) {
    const bool x = f == PadFamily::Xbox;
    // Xbox: left stick high, D-pad low. PlayStation: the other way round.
    const int stick_x = x ? 27 : 41;
    const int stick_y = x ? 30 : 47;
    const int dpad_x = x ? 41 : 27;
    const int dpad_y = x ? 47 : 30;
    return {{{PadButton::LeftTrigger, 22, 4},
             {PadButton::LeftShoulder, 28, 14},
             {PadButton::RightTrigger, 90, 4},
             {PadButton::RightShoulder, 84, 14},
             {PadButton::LeftStick, stick_x, stick_y},
             {PadButton::DpadUp, dpad_x, dpad_y},
             {PadButton::Back, 47, 28},
             {PadButton::Start, 65, 28},
             {PadButton::Y, 85, 25},
             {PadButton::X, 76, 34},
             {PadButton::B, 94, 34},
             {PadButton::A, 85, 43},
             {PadButton::RightStick, 71, 47},
             {PadButton::Guide, 0, 0},
             {PadButton::Guide, 0, 0}}};
}

void pad_body(Canvas& c) {
    const Colour fill = rgb(58, 66, 82);
    const Colour edge = rgb(150, 162, 186);
    const std::vector<Point> shape{{14, 20},  {26, 16},  {42, 18},  {70, 18}, {86, 16}, {98, 20},
                                   {105, 34}, {110, 60}, {107, 76}, {98, 80}, {88, 70}, {76, 58},
                                   {36, 58},  {24, 70},  {14, 80},  {5, 76},  {2, 60},  {7, 34}};
    c.polygon(shape, fill);
    for (std::size_t i = 0; i < shape.size(); ++i) {
        const Point a = shape[i];
        const Point b = shape[(i + 1) % shape.size()];
        c.line(a.x, a.y, b.x, b.y, edge);
    }
}

void draw_pad(SDL_Renderer* r, float x, float y, PadFamily f) {
    Canvas c(kPadW, kPadH);
    pad_body(c);
    for (const Spot& s : spots(f)) {
        if (s.b == PadButton::Guide) {
            continue;
        }
        const int w = pad_icon_width(f, s.b);
        if (s.b == PadButton::DpadUp) {
            // The whole D-pad, no arm lit.
            const Colour grey = rgb(150, 154, 162);
            c.fill({s.x - 2, s.y - 6, 5, 13}, grey);
            c.fill({s.x - 6, s.y - 2, 13, 5}, grey);
            continue;
        }
        draw_pad_icon(c, s.x - w / 2, s.y - kPadIconH / 2, f, s.b);
    }
    blit(r, c, x, y);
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
            icon(r, left + kListW - 4.0f - static_cast<float>(pad_icon_width(page.family, b)), y,
                 page.family, b);
        }
    }

    // The picture: the pad, with each button's job beside it.
    const float art_x = ox + 228.0f;
    constexpr float kArtW = 244.0f;
    draw_pad(r, art_x + std::floor((kArtW - kPadW) * 0.5f), oy + 36.0f, page.family);
    const auto jobs = [&](float x, const auto& buttons) {
        float ly = oy + 128.0f;
        for (const PadButton b : buttons) {
            const float iw = icon(r, x, ly, page.family, b);
            ui::text(r, x + iw + 4.0f, ly + 1.0f, job(page.buttons, b), ui::kText);
            ly += 11.0f;
        }
    };
    jobs(art_x + 12.0f, kLeftButtons);
    jobs(art_x + 128.0f, kRightButtons);

    // The sticks themselves, which can't be rebound.
    ui::text(r, art_x + 12.0f, oy + 219.0f, "L STICK: FLY", ui::kDim);
    ui::text(r, art_x + 128.0f, oy + 219.0f, "R: THROTTLE", ui::kDim);

    const std::string a{pad_token(PadButton::A)};
    const std::string x{pad_token(PadButton::X)};
    const std::string b{pad_token(PadButton::B)};
    const std::string start{pad_token(PadButton::Start)};
    const std::string hint = page.capturing ? "PRESS A BUTTON   " + start + " cancel"
                                            : a + " rebind   " + x + " clear   " + b + " back";
    prompt_centred(r, w * 0.5f, oy + 252.0f, hint, page.family, ui::kDim);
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
