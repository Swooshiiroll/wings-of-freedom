#include "game/pad_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "core/canvas.hpp"
#include "core/colour.hpp"
#include "core/menu.hpp"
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

// What a button does, in words short enough for the drawing's margins. With Combined fire on
// (`combined`, #444) each fire button's is ALL GUNS.
[[nodiscard]] const char* job(const PadBindings& buttons, PadButton b, bool combined) {
    if (b == PadButton::Start) {
        return "PAUSE"; // whatever else is bound
    }
    constexpr std::array<const char*, kActions> kWords = {
        "",       "",     "",       "",        "",        "",         "GUNS", "CANNONS", "HEAVY",
        "SWITCH", "WAVE", "TARGET", "EXTING.", "ZOOM IN", "ZOOM OUT", "SOS",  "TURN",    "RADAR"};
    for (std::size_t i = 0; i < kActions; ++i) {
        if (buttons[i] == static_cast<std::int8_t>(b)) {
            const auto a = static_cast<Action>(i);
            if (combined && (a == Action::Guns || a == Action::Cannons)) {
                return "ALL GUNS";
            }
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
    if (!page.tabs) {
        ui::centred(r, 0.0f, w, oy + 10.0f, "CONTROLLER", ui::kTitle);
    }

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
            // A value that would run into its label loses the spaces inside its arrows (owner,
            // 2026-12-18: STICK LAYOUT's <TWIN STICK>, #399); a click's "<" (arrow_dir) agrees.
            const bool tight = value_tight(static_cast<int>(row.label.size()),
                                           static_cast<int>(row.value.size()), kListW);
            ui::text_right(r, left + kListW - 4.0f, y + 1.0f,
                           tight ? "<" + row.value + ">" : "< " + row.value + " >", c);
        } else if (lit && page.capturing) {
            ui::text_right(r, left + kListW - 4.0f, y + 1.0f, "...", c);
        } else if (row.button >= 0) {
            const auto b = static_cast<PadButton>(row.button);
            icon(r, left + kListW - 4.0f - static_cast<float>(pad_icon_width(family, b)), y, family,
                 b);
        }
    }

    // Each button's job, in two columns (no picture of the pad for now: owner, 2026-12-10).
    const float art_x = ox + 228.0f;
    const auto jobs = [&](float x, const auto& buttons) {
        float ly = oy + 26.0f;
        for (const PadButton b : buttons) {
            const float iw = icon(r, x, ly, family, b);
            ui::text(r, x + iw + 4.0f, ly + 1.0f, job(page.buttons, b, page.combined_fire),
                     ui::kText);
            ly += 11.0f;
        }
    };
    jobs(art_x + 12.0f, kLeftButtons);
    jobs(art_x + 128.0f, kRightButtons);

    // The sticks themselves, which can't be rebound: their jobs by the layout (#399).
    const bool twin = page.layout == StickLayout::Twin;
    ui::text(r, art_x + 12.0f, oy + 122.0f, twin ? "L: TURN/THROT." : "L STICK: FLY", ui::kDim);
    ui::text(r, art_x + 128.0f, oy + 122.0f, twin ? "R: DIVE/CLIMB" : "R: THROTTLE", ui::kDim);

    const std::string a{pad_token(PadButton::A)};
    const std::string x{pad_token(PadButton::X)};
    const std::string b{pad_token(PadButton::B)};
    const std::string lb{pad_token(PadButton::LeftShoulder)};
    const std::string rb{pad_token(PadButton::RightShoulder)};
    const std::string d_left{pad_token(PadButton::DpadLeft)};
    const std::string d_right{pad_token(PadButton::DpadRight)};
    const std::string start{pad_token(PadButton::Start)};
    // The keys, unless Navigation Tips is off (#358); a binding's wait is always said.
    const std::string keys =
        page.on_tabs ? d_left + d_right + " Keyboard or Controller   " + b + " back"
                     : a + " rebind   " + x + " clear   " + lb + rb + " tabs   " + b + " back";
    // A lit row's own hint takes the keys' place, as on the Gameplay page (#399).
    const std::string hint = page.capturing           ? "PRESS A BUTTON   " + start + " cancel"
                             : !page.row_hint.empty() ? page.row_hint
                             : ui::tips()             ? keys
                                                      : std::string();
    // Below the last of the rows (19 since the aiming buttons went, #433), inside the panel.
    prompt_centred(r, w * 0.5f, oy + 257.0f, hint, family, ui::kDim);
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
