#include "game/front_view.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <string>

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f; // the debug font's character size

constexpr SDL_Color kTitle{255, 236, 170, 255};
constexpr SDL_Color kText{236, 232, 200, 255};
constexpr SDL_Color kDim{140, 140, 128, 255};
constexpr SDL_Color kOff{84, 88, 90, 255}; // can't be chosen

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

// Text centred across the view, `size` view pixels to each of the font's.
void centred(SDL_Renderer* r, int view_w, float y, const std::string& s, SDL_Color c,
             float size = 1.0f) {
    const float w = static_cast<float>(s.size()) * kGlyph * size;
    const float x = std::floor((static_cast<float>(view_w) - w) * 0.5f);
    float sx = 1.0f;
    float sy = 1.0f;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_SetRenderScale(r, sx * size, sy * size);
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x / size), std::floor(y / size), s.c_str());
    SDL_SetRenderScale(r, sx, sy);
}

} // namespace

void draw_front(SDL_Renderer* r, const Front& f, int view_w, int view_h, const char* version,
                const char* save) {
    SDL_SetRenderDrawColor(r, 22, 30, 40, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const FrontLayout l = front_layout(f.page, view_w, view_h);
    const bool title = f.page == FrontPage::Title;
    const bool single = f.page == FrontPage::Single;
    if (title) {
        centred(r, view_w, l.y - 52.0f, "WINGS OF FREEDOM", kTitle, 2.0f);
    } else {
        centred(r, view_w, l.y - 36.0f, single ? "SINGLEPLAYER" : "CAMPAIGN", kTitle, 2.0f);
        if (save != nullptr && save[0] != '\0') {
            centred(r, view_w, l.y - 18.0f, save, kDim); // the save you're in
        }
    }

    constexpr std::array<const char*, kTitleRows> kTitleLabels = {
        "Singleplayer", "Multiplayer (Under Construction)", "Options", "Quit"};
    constexpr std::array<const char*, kSingleRows> kSingleLabels = {"Campaign", "Training",
                                                                    "Hangar", "Options", "Quit"};
    constexpr std::array<const char*, kModeRows> kModeLabels = {"Escalation", "Back"};
    for (int i = 0; i < front_rows(f.page); ++i) {
        const float y = l.y + static_cast<float>(i) * l.row_h;
        if (i == f.row) {
            const SDL_FRect bar{l.x, y, l.w, l.row_h - 2.0f};
            SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
            SDL_RenderFillRect(r, &bar);
        }
        const auto k = static_cast<std::size_t>(i);
        const SDL_Color c = !front_enabled(f.page, i) ? kOff : i == f.row ? kTitle : kText;
        centred(r, view_w, y + 3.0f,
                title    ? kTitleLabels[k]
                : single ? kSingleLabels[k]
                         : kModeLabels[k],
                c);
    }
    if (f.page == FrontPage::Modes) {
        const float below = l.y + static_cast<float>(front_rows(f.page)) * l.row_h + 12.0f;
        centred(r, view_w, below,
                f.row == kModeEscalation ? "Waves that keep growing. Get home to bank." : "", kDim);
    }
    centred(r, view_w, static_cast<float>(view_h) - 16.0f,
            title ? "ARROWS OR MOUSE   ENTER: CHOOSE"
                  : "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: BACK",
            kDim);
    if (title) {
        // The full version, in the bottom left corner.
        colour(r, kDim);
        SDL_RenderDebugText(r, 6.0f, static_cast<float>(view_h) - 16.0f,
                            (std::string("v") + version).c_str());
    }
}

} // namespace wof::game
