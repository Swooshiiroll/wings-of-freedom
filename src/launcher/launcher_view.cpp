#include "launcher/launcher_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>

#include "game/ui_draw.hpp"

namespace wof::launcher {
namespace {

using namespace game::ui;

// The installed mark: a tick, 7 x 6 pixels, two pixels thick, its top left at (x, y).
void tick(SDL_Renderer* r, float x, float y, SDL_Color c) {
    colour(r, c);
    for (float t = 0.0f; t < 2.0f; t += 1.0f) {
        SDL_RenderLine(r, x, y + 3.0f + t, x + 2.0f, y + 5.0f + t);
        SDL_RenderLine(r, x + 2.0f, y + 5.0f + t, x + 7.0f, y + t);
    }
}

// The panel a focus sits in is framed brighter.
void panel(SDL_Renderer* r, SDL_FRect box, bool focused) {
    fill(r, box, kPanel);
    frame(r, box, focused ? kTitle : kOff);
}

void draw_banner(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l, float w) {
    const SDL_FRect box{l.margin, l.banner_y, w - 2.0f * l.margin, l.banner_h};
    if (s.update.empty()) {
        if (!s.line.empty()) {
            text(r, box.x + 6.0f, box.y + 5.0f, s.line, kDim);
        }
        return;
    }
    const bool focused = s.focus == LauncherFocus::Banner;
    fill(r, box, {90, 70, 30, 255});
    frame(r, box, kTitle);
    text(r, box.x + 6.0f, box.y + 5.0f, "UPDATE AVAILABLE: " + s.update, kTitle);
    const float bw = l.banner_button_w;
    const float right = box.x + box.w - 2.0f;
    button(r, {right - bw, box.y + 2.0f, bw, box.h - 4.0f}, "NOT NOW",
           focused && s.banner_button == 1, true);
    button(r, {right - 2.0f * bw - 4.0f, box.y + 2.0f, bw, box.h - 4.0f}, "INSTALL",
           focused && s.banner_button == 0, true);
}

void draw_list(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l) {
    const SDL_FRect box{l.list_x, l.panel_y, l.list_w, l.panel_h};
    panel(r, box, s.focus == LauncherFocus::List);
    const float left = box.x + 6.0f;
    const float right = box.x + box.w - 6.0f;
    text(r, left, box.y + 5.0f, "VERSIONS", kTitle);
    // The legend for the tick.
    text_right(r, right, box.y + 5.0f, "INSTALLED", kDim);
    tick(r, right - width_of("INSTALLED") - 13.0f, box.y + 6.0f, kGood);

    for (int i = 0; i < l.rows; ++i) {
        const int row = s.top + i;
        if (row >= static_cast<int>(s.rows.size())) {
            break;
        }
        const LauncherRow& v = s.rows[static_cast<std::size_t>(row)];
        const float y = l.rows_y + static_cast<float>(i) * l.row_h;
        const bool lit = row == s.row;
        if (lit) {
            fill(r, {box.x + 1.0f, y - 2.0f, box.w - 2.0f, l.row_h}, kLitFill);
        }
        text(r, left, y, v.tag, lit ? kTitle : kText);
        if (v.test) {
            text(r, left + 112.0f, y, "TEST", kWarn);
        }
        if (v.installed) {
            tick(r, right - 7.0f, y + 1.0f, kGood);
        } else if (v.fresh) {
            text_right(r, right, y, "NEW", kTitle);
        }
    }
    if (s.top > 0) {
        text_right(r, right, l.rows_y - 10.0f, "^", kDim);
    }
    // The Show test builds box.
    const SDL_FRect tickbox{left, l.check_y, 8.0f, 8.0f};
    frame(r, tickbox, kText);
    if (s.show_test) {
        fill(r, {tickbox.x + 2.0f, tickbox.y + 2.0f, 4.0f, 4.0f}, kTitle);
    }
    text(r, left + 14.0f, l.check_y, "SHOW TEST BUILDS (T)", kText);
}

void draw_notes(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l) {
    const SDL_FRect box{l.notes_x, l.panel_y, l.notes_w, l.panel_h};
    panel(r, box, s.focus == LauncherFocus::Notes);
    if (s.rows.empty()) {
        return;
    }
    const LauncherRow& v = s.rows[static_cast<std::size_t>(s.row)];
    const float left = box.x + 6.0f;
    const float right = box.x + box.w - 6.0f;
    text(r, left, box.y + 5.0f, v.tag, kTitle);
    if (v.test) {
        text(r, left + width_of(v.tag) + 8.0f, box.y + 5.0f, "TEST", kWarn);
    }
    text_right(r, right, box.y + 5.0f, v.installed ? "INSTALLED" : "NOT INSTALLED",
               v.installed ? kGood : kDim);
    if (!s.released.empty()) {
        text(r, left, box.y + 16.0f, "RELEASED " + s.released, kDim);
    }
    colour(r, kOff);
    SDL_RenderLine(r, box.x + 4.0f, box.y + 27.0f, box.x + box.w - 5.0f, box.y + 27.0f);

    for (int i = 0; i < l.lines; ++i) {
        const int line = s.notes_top + i;
        if (line >= static_cast<int>(s.notes.size())) {
            break;
        }
        text(r, left, l.notes_y + static_cast<float>(i) * l.line_h,
             s.notes[static_cast<std::size_t>(line)], kText);
    }
    // The scroll bar, when the notes are longer than the panel.
    const auto total = static_cast<int>(s.notes.size());
    if (total > l.lines) {
        const float track_y = l.notes_y;
        const float track_h = static_cast<float>(l.lines) * l.line_h - 2.0f;
        const float bar_h =
            std::max(6.0f, track_h * static_cast<float>(l.lines) / static_cast<float>(total));
        const float bar_y = track_y + (track_h - bar_h) * static_cast<float>(s.notes_top) /
                                          static_cast<float>(total - l.lines);
        fill(r, {right - 2.0f, track_y, 2.0f, track_h}, {255, 255, 255, 20});
        fill(r, {right - 2.0f, std::floor(bar_y), 2.0f, std::floor(bar_h)}, kDim);
    }
}

void draw_buttons(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l, float w) {
    const bool focused = s.focus == LauncherFocus::Buttons;
    const LauncherRow* lit = s.rows.empty() ? nullptr : &s.rows[static_cast<std::size_t>(s.row)];
    const bool installed = lit != nullptr && lit->installed;
    constexpr std::array<const char*, 3> kLabels = {"INSTALL", "DELETE", "SAVES"};
    const std::array<bool, 3> enabled = {lit != nullptr && !installed, installed, true};
    for (int b = 0; b < 3; ++b) {
        const float x = l.margin + static_cast<float>(b) * (l.button_w + l.button_gap);
        const auto k = static_cast<std::size_t>(b);
        button(r, {x, l.buttons_y, l.button_w, l.button_h}, kLabels[k], focused && s.button == b,
               enabled[k]);
    }
    // Play: bigger, on the right, always lit gold so it reads as the main thing to do.
    const SDL_FRect play{w - l.margin - l.play_w, l.buttons_y, l.play_w, l.button_h};
    const bool play_lit = focused && s.button == kLauncherPlay;
    fill(r, play, play_lit ? SDL_Color{255, 220, 120, 110} : SDL_Color{255, 220, 120, 50});
    frame(r, play, kTitle);
    centred(r, play.x, play.w, play.y + 5.0f, s.play.empty() ? "PLAY" : "PLAY " + s.play, kTitle);
}

} // namespace

void draw_launcher(SDL_Renderer* r, const LauncherScreen& s, SDL_Texture* icon, int view_w,
                   int view_h) {
    colour(r, kBackground);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const LauncherLayout l = launcher_layout(view_w, view_h);
    const auto w = static_cast<float>(view_w);

    // The header: the game's icon, its name, and the launcher's own version.
    float title_x = l.margin;
    if (icon != nullptr) {
        const SDL_FRect at{l.margin, 6.0f, 16.0f, 16.0f};
        SDL_RenderTexture(r, icon, nullptr, &at);
        title_x += 22.0f;
    }
    centred(r, title_x, width_of("WINGS OF FREEDOM") * 2.0f, 6.0f, "WINGS OF FREEDOM", kTitle,
            2.0f);
    text_right(r, w - l.margin, 10.0f, "LAUNCHER " + s.launcher_version, kDim);

    draw_banner(r, s, l, w);
    draw_list(r, s, l);
    draw_notes(r, s, l);
    draw_buttons(r, s, l, w);
}

} // namespace wof::launcher
