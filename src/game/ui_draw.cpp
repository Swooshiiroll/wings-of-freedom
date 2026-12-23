#include "game/ui_draw.hpp"

#include <array>
#include <cmath>
#include <string_view>
#include <utility>

#include "core/canvas.hpp"
#include "core/colour.hpp"
#include "core/text.hpp"

namespace wof::game::ui {
namespace {

std::optional<PadFamily> prompting_family; // set once a frame (set_prompting)
bool tips_shown = true;                    // Navigation Tips (set_tips)
bool all_capitals = false;                 // the game's text in capitals (set_capitals, #381)

// Words with pad buttons among them (pad_token): the buttons as pictures, the rest in the font.
void write(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    std::size_t from = 0;
    for (std::size_t i = 0; i <= s.size(); ++i) {
        if (i < s.size() && !is_pad_token(s[i])) {
            continue;
        }
        if (i > from) {
            const std::string run =
                all_capitals ? capitals(s.substr(from, i - from)) : s.substr(from, i - from);
            colour(r, c);
            SDL_RenderDebugText(r, std::floor(x), std::floor(y), run.c_str());
            x += static_cast<float>(run.size()) * kGlyph;
        }
        if (i < s.size()) {
            x += pad_button(r, std::floor(x), std::floor(y) - 1.0f,
                            prompting_family.value_or(PadFamily::Xbox), token_button(s[i])) +
                 1.0f;
        }
        from = i + 1;
    }
}

} // namespace

void set_prompting(std::optional<PadFamily> family) noexcept {
    prompting_family = family;
}

std::optional<PadFamily> prompting() noexcept {
    return prompting_family;
}

void set_tips(bool shown) noexcept {
    tips_shown = shown;
}

bool tips() noexcept {
    return tips_shown;
}

void set_capitals(bool on) noexcept {
    all_capitals = on;
}

std::string tip(std::string hint) {
    return tips_shown ? prompt(std::move(hint)) : std::string();
}

std::string prompt(std::string hint) {
    if (!prompting_family) {
        return hint;
    }
    const auto t = [](PadButton b) { return std::string(1, pad_token(b)); };
    const std::string up = t(PadButton::DpadUp);
    const std::string down = t(PadButton::DpadDown);
    const std::string left = t(PadButton::DpadLeft);
    const std::string right = t(PadButton::DpadRight);
    const std::array<std::pair<std::string_view, std::string>, 13> swaps{{
        {"N NEW   R RENAME   C COPY   DEL DELETE", t(PadButton::A) + " CHOOSE"},
        {"ARROWS OR MOUSE", "D-PAD"},
        {"Q/E", t(PadButton::LeftShoulder) + t(PadButton::RightShoulder)}, // the Controls tabs
        {"Left/Right", left + right},
        {"UP/DOWN", up + down},
        {"LEFT: PARTS", left + ": PARTS"},
        {"RIGHT: ITS FITS", right + ": ITS FITS"},
        {"UP: PARTS", up + ": PARTS"},
        {"Enter", t(PadButton::A)},
        {"ENTER", t(PadButton::A)},
        {"Esc", t(PadButton::B)},
        {"ESC", t(PadButton::B)},
        {"Delete", t(PadButton::X)},
    }};
    for (const auto& [from, to] : swaps) {
        for (std::size_t at = hint.find(from); at != std::string::npos;
             at = hint.find(from, at + to.size())) {
            hint.replace(at, from.size(), to);
        }
    }
    return hint;
}

float pad_button(SDL_Renderer* r, float x, float y, PadFamily f, PadButton b) {
    Canvas c(pad_icon_width(f, b), kPadIconH);
    draw_pad_icon(c, 0, 0, f, b);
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
    return static_cast<float>(c.width());
}

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

float width_of(std::string_view s) noexcept {
    float w = 0.0f;
    for (const char ch : s) {
        w += is_pad_token(ch) ? static_cast<float>(pad_icon_width(
                                    prompting_family.value_or(PadFamily::Xbox), token_button(ch))) +
                                    1.0f
                              : kGlyph;
    }
    return w;
}

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    write(r, x, y, s, c);
}

void text_selected(SDL_Renderer* r, float x, float y, const std::string& s, float top,
                   float bottom) {
    fill(r, {x - 1.0f, top, width_of(s) + 2.0f, bottom - top}, kTitle);
    text(r, x, y, s, kBackground);
}

void text_right(SDL_Renderer* r, float right, float y, const std::string& s, SDL_Color c) {
    text(r, right - width_of(s), y, s, c);
}

void centred(SDL_Renderer* r, float left, float w, float y, const std::string& s, SDL_Color c,
             float size) {
    const float x = std::floor(left + (w - width_of(s) * size) * 0.5f);
    float sx = 1.0f;
    float sy = 1.0f;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_SetRenderScale(r, sx * size, sy * size);
    write(r, x / size, y / size, s, c);
    SDL_SetRenderScale(r, sx, sy);
}

void fill(SDL_Renderer* r, SDL_FRect box, SDL_Color c) {
    colour(r, c);
    SDL_RenderFillRect(r, &box);
}

void frame(SDL_Renderer* r, SDL_FRect box, SDL_Color c) {
    colour(r, c);
    SDL_RenderRect(r, &box);
}

void button(SDL_Renderer* r, SDL_FRect box, const std::string& label, bool lit, bool enabled) {
    fill(r, box, lit ? SDL_Color{255, 220, 120, 70} : SDL_Color{255, 255, 255, 14});
    frame(r, box, lit ? kTitle : enabled ? kDim : kOff);
    centred(r, box.x, box.w, box.y + std::floor((box.h - kGlyph) * 0.5f), label,
            lit       ? kTitle
            : enabled ? kText
                      : kOff);
}

std::vector<std::string> wrap(const std::string& s, std::size_t chars) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t at = 0;
    while (at < s.size()) {
        const std::size_t space = s.find(' ', at);
        const std::string word =
            s.substr(at, space == std::string::npos ? std::string::npos : space - at);
        at = space == std::string::npos ? s.size() : space + 1;
        if (!line.empty() && line.size() + 1 + word.size() > chars) {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

} // namespace wof::game::ui
