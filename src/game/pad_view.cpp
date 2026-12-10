#include "game/pad_view.hpp"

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

// What each button does, in words short enough for the drawing's margins.
struct Job {
    PadButton b;
    const char* words;
};

constexpr std::array<Job, 9> kLeftJobs{{{PadButton::LeftTrigger, "EXTING."},
                                        {PadButton::LeftShoulder, "TURN"},
                                        {PadButton::LeftStick, "WAVE"},
                                        {PadButton::DpadUp, "ZOOM IN"},
                                        {PadButton::DpadDown, "ZOOM OUT"},
                                        {PadButton::DpadLeft, "AIM"},
                                        {PadButton::DpadRight, "AUTO"},
                                        {PadButton::Back, "-"},
                                        {PadButton::Guide, ""}}};
constexpr std::array<Job, 9> kRightJobs{{{PadButton::RightTrigger, "CANNONS"},
                                         {PadButton::RightShoulder, "GUNS"},
                                         {PadButton::Start, "PAUSE"},
                                         {PadButton::Y, "SOS"},
                                         {PadButton::B, "TARGET"},
                                         {PadButton::X, "HEAVY"},
                                         {PadButton::A, "SWITCH"},
                                         {PadButton::RightStick, "RADAR"},
                                         {PadButton::Guide, ""}}};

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
    ui::fill(r, {0.0f, 0.0f, w, static_cast<float>(view_h)}, {0, 0, 0, 130});
    ui::fill(r, {4.0f, 4.0f, w - 8.0f, static_cast<float>(view_h) - 8.0f}, {18, 24, 32, 240});
    ui::centred(r, 0.0f, w, 10.0f, "CONTROLLER", ui::kTitle);

    constexpr float kLeft = 10.0f;
    constexpr float kListW = 212.0f;
    constexpr float kRowH = 11.0f;
    float y = 26.0f;
    for (std::size_t i = 0; i < page.rows.size(); ++i, y += kRowH) {
        const ControllerRow& row = page.rows[i];
        const bool lit = static_cast<int>(i) == page.lit;
        if (lit) {
            ui::fill(r, {kLeft, y - 1.0f, kListW, kRowH}, {70, 82, 104, 255});
        }
        const SDL_Color c = lit ? ui::kTitle : ui::kText;
        ui::text(r, kLeft + 4.0f, y + 1.0f, row.label, c);
        if (!row.value.empty()) {
            ui::text_right(r, kLeft + kListW - 4.0f, y + 1.0f, "< " + row.value + " >", c);
        } else if (row.button >= 0) {
            const auto b = static_cast<PadButton>(row.button);
            icon(r, kLeft + kListW - 4.0f - static_cast<float>(pad_icon_width(page.family, b)),
                 y, //
                 page.family, b);
        }
    }

    // The picture: the pad, with each button's job beside it.
    constexpr float kArtX = 228.0f;
    constexpr float kArtW = 244.0f;
    const float pad_x = kArtX + std::floor((kArtW - kPadW) * 0.5f);
    draw_pad(r, pad_x, 36.0f, page.family);
    float ly = 128.0f;
    for (std::size_t i = 0; i < kLeftJobs.size(); ++i, ly += 11.0f) {
        const Job& l = kLeftJobs[i];
        if (l.b != PadButton::Guide && l.b != PadButton::Back) {
            const float iw = icon(r, kArtX + 12.0f, ly, page.family, l.b);
            ui::text(r, kArtX + 12.0f + iw + 4.0f, ly + 1.0f, l.words, ui::kText);
        }
        const Job& rt = kRightJobs[i];
        if (rt.b != PadButton::Guide) {
            const float iw = icon(r, kArtX + 128.0f, ly, page.family, rt.b);
            ui::text(r, kArtX + 128.0f + iw + 4.0f, ly + 1.0f, rt.words, ui::kText);
        }
    }

    // The sticks themselves, which can't be rebound.
    ui::text(r, kArtX + 12.0f, ly + 3.0f, "L STICK: FLY", ui::kDim);
    ui::text(r, kArtX + 128.0f, ly + 3.0f, "R: THROTTLE", ui::kDim);

    const std::string hint = std::string{pad_token(PadButton::A)} + " rebind   " +
                             pad_token(PadButton::X) + " clear   " + pad_token(PadButton::B) +
                             " back";
    prompt_centred(r, w * 0.5f, static_cast<float>(view_h) - 20.0f, hint, page.family, ui::kDim);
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

void draw_button_sheet(SDL_Renderer* r, int view_w, int view_h) {
    const auto w = static_cast<float>(view_w);
    ui::fill(r, {0.0f, 0.0f, w, static_cast<float>(view_h)}, ui::kBackground);
    ui::centred(r, 0.0f, w, 8.0f, "PAD BUTTONS", ui::kTitle);
    constexpr float kXbox = 168.0f;
    constexpr float kPs = 328.0f;
    constexpr float kGap = 70.0f; // from the menu size to the message bar's
    ui::text(r, kXbox, 26.0f, "XBOX STYLE", ui::kDim);
    ui::text(r, kPs, 26.0f, "PLAYSTATION", ui::kDim);
    for (const float x : {kXbox, kPs}) {
        ui::text(r, x, 38.0f, "MENU", ui::kDim);
        ui::text(r, x + kGap, 38.0f, "BAR", ui::kDim);
    }
    const std::array<std::pair<const char*, std::vector<PadButton>>, 7> lines{{
        {"Face buttons", {PadButton::A, PadButton::B, PadButton::X, PadButton::Y}},
        {"Shoulders", {PadButton::LeftShoulder, PadButton::RightShoulder}},
        {"Triggers", {PadButton::LeftTrigger, PadButton::RightTrigger}},
        {"D-pad up down", {PadButton::DpadUp, PadButton::DpadDown}},
        {"D-pad left right", {PadButton::DpadLeft, PadButton::DpadRight}},
        {"Stick clicks", {PadButton::LeftStick, PadButton::RightStick}},
        {"Start, Select", {PadButton::Start, PadButton::Back}},
    }};
    float y = 54.0f;
    for (const auto& [name, buttons] : lines) {
        ui::text(r, 12.0f, y + 1.0f, name, ui::kText);
        for (const auto& [family, left] :
             {std::pair{PadFamily::Xbox, kXbox}, std::pair{PadFamily::PlayStation, kPs}}) {
            float x = left;
            for (const PadButton b : buttons) {
                x += icon(r, x, y, family, b) + 4.0f;
            }
            x = left + kGap;
            // On the strip's own black, as in flight.
            ui::fill(r, {x - 3.0f, y - 2.0f, 62.0f, 12.0f}, {18, 19, 16, 255});
            for (const PadButton b : buttons) {
                x += icon(r, x, y, family, b, true) + 4.0f;
            }
        }
        y += 20.0f;
    }
}

} // namespace wof::game
