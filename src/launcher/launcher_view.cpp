#include "launcher/launcher_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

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

// The release types' marks (#386): STABLE green, FIX blue, TEST amber.
constexpr SDL_Color kFix{120, 170, 240, 255};
SDL_Color type_colour(ReleaseType t) noexcept {
    return t == ReleaseType::Stable ? kGood : t == ReleaseType::Fix ? kFix : kWarn;
}

void draw_header(SDL_Renderer* r, const LauncherScreen& s, SDL_Texture* icon,
                 const LauncherLayout& l, float w) {
    float title_x = l.margin;
    if (icon != nullptr) {
        const SDL_FRect at{l.margin, l.icon_y, l.icon_size, l.icon_size};
        SDL_RenderTexture(r, icon, nullptr, &at);
        title_x += l.icon_size + 8.0f;
    }
    centred(r, title_x, width_of("WINGS OF FREEDOM") * 2.0f, l.title_y, "WINGS OF FREEDOM", kTitle,
            2.0f);
    text_right(r, w - l.margin, l.title_y + 4.0f, "LAUNCHER " + s.launcher_version, kDim);
}

void draw_banner(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l, float w) {
    const SDL_FRect box{l.margin, l.banner_y, w - 2.0f * l.margin, l.banner_h};
    if (!launcher_banner_shown(s)) {
        if (!s.line.empty()) {
            text(r, box.x + 6.0f, box.y + 5.0f, s.line, kDim);
        }
        return;
    }
    const bool focused =
        !s.unlit && s.focus == LauncherFocus::Banner && s.mode == LauncherMode::Main;
    fill(r, box, {90, 70, 30, 255});
    frame(r, box, kTitle);
    text(r, box.x + 6.0f, box.y + 5.0f,
         (s.first_install ? "INSTALL THE GAME: " : "UPDATE AVAILABLE: ") + s.update, kTitle);
    const float bw = l.banner_button_w;
    const float right = box.x + box.w - 2.0f;
    button(r, {right - bw, box.y + 2.0f, bw, box.h - 4.0f}, "NOT NOW",
           focused && s.banner_button == 1, true);
    button(r, {right - 2.0f * bw - 4.0f, box.y + 2.0f, bw, box.h - 4.0f}, "INSTALL",
           focused && s.banner_button == 0, s.online);
}

void draw_list(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l) {
    const SDL_FRect box{l.list_x, l.panel_y, l.list_w, l.panel_h};
    panel(r, box, s.focus == LauncherFocus::List || s.focus == LauncherFocus::Types);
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
        text(r, left + 112.0f, y, std::string(release_type_name(v.type)), type_colour(v.type));
        if (v.installed) {
            tick(r, right - 7.0f, y + 1.0f, kGood);
        } else if (v.fresh) {
            text_right(r, right, y, "NEW", kTitle);
        }
    }
    if (s.top > 0) {
        text_right(r, right, l.rows_y - 10.0f, "^", kDim);
    }
    if (s.top + l.rows < static_cast<int>(s.rows.size())) {
        text_right(r, right, l.check_y, "V", kDim); // under the "^", clear of the box's words
    }
    // The type boxes (#386): `[x] STABLE  [ ] FIX  [ ] TEST`. The one the keys are on is lit as a
    // row is, its word bright, unless the mouse has moved off it.
    for (int b = 0; b < kTypeBoxes; ++b) {
        const auto i = static_cast<std::size_t>(b);
        const ReleaseType type = kTypeOfBox[i];
        const bool lit = !s.unlit && s.focus == LauncherFocus::Types && s.type_box == b &&
                         s.mode == LauncherMode::Main;
        if (lit) {
            fill(r, {l.type_x[i] - 2.0f, l.check_y - 2.0f, l.type_w[i] + 4.0f, 12.0f}, kLitFill);
        }
        const SDL_FRect tickbox{l.type_x[i], l.check_y, 8.0f, 8.0f};
        frame(r, tickbox, kText);
        if (shows(s.shown, type)) {
            fill(r, {tickbox.x + 2.0f, tickbox.y + 2.0f, 4.0f, 4.0f}, kTitle);
        }
        text(r, l.type_x[i] + 14.0f, l.check_y, std::string(release_type_name(type)),
             lit ? kTitle : kText);
    }
}

// A scroll bar down the right of a panel, when `total` lines don't fit in `shown`.
void scroll_bar(SDL_Renderer* r, float right, float top, float height, int first, int shown,
                int total) {
    if (total <= shown) {
        return;
    }
    const float bar_h =
        std::max(6.0f, height * static_cast<float>(shown) / static_cast<float>(total));
    const float bar_y =
        top + (height - bar_h) * static_cast<float>(first) / static_cast<float>(total - shown);
    fill(r, {right - 2.0f, top, 2.0f, height}, {255, 255, 255, 20});
    fill(r, {right - 2.0f, std::floor(bar_y), 2.0f, std::floor(bar_h)}, kDim);
}

void draw_notes(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l) {
    const SDL_FRect box{l.notes_x, l.panel_y, l.notes_w, l.panel_h};
    panel(r, box, s.focus == LauncherFocus::Notes);
    const LauncherRow* v = launcher_lit(s);
    if (v == nullptr) {
        return;
    }
    const float left = box.x + 6.0f;
    const float right = box.x + box.w - 6.0f;
    const float room = right - left;
    constexpr float kGap = 8.0f;
    text(r, left, box.y + 5.0f, v->tag, kTitle);
    float title_w = width_of(v->tag);
    const std::string mark(release_type_name(v->type));
    text(r, left + title_w + kGap, box.y + 5.0f, mark, type_colour(v->type));
    title_w += kGap + width_of(mark);
    // The status sits right of the title. On a narrow panel it moves down beside the date, unless
    // a remark is there ("NO LINUX BUILD" says enough); the date then drops "RELEASED" if need be.
    const std::string status = v->installed ? "INSTALLED" : "NOT INSTALLED";
    const SDL_Color status_c = v->installed ? kGood : kDim;
    std::string below = s.remark;
    SDL_Color below_c = kWarn;
    if (title_w + kGap + width_of(status) <= room) {
        text_right(r, right, box.y + 5.0f, status, status_c);
    } else if (below.empty()) {
        below = status;
        below_c = status_c;
    }
    if (!s.released.empty()) {
        std::string date = "RELEASED " + s.released;
        const float below_w = below.empty() ? 0.0f : kGap + width_of(below);
        if (width_of(date) + below_w > room) {
            date = s.released;
        }
        if (width_of(date) + below_w <= room) {
            text(r, left, box.y + 16.0f, date, kDim);
        }
    }
    if (!below.empty()) {
        text_right(r, right, box.y + 16.0f, below, below_c);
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
    scroll_bar(r, right, l.notes_y, static_cast<float>(l.lines) * l.line_h - 2.0f, s.notes_top,
               l.lines, static_cast<int>(s.notes.size()));
    // The rest is on GitHub: a link, underlined (Enter too, with the notes focused).
    constexpr const char* kLink = "RELEASE NOTES ON GITHUB";
    text(r, left, l.link_y, kLink, kTitle);
    colour(r, kTitle);
    SDL_RenderLine(r, left, l.link_y + 9.0f, left + width_of(kLink) - 1.0f, l.link_y + 9.0f);
}

void draw_buttons(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l, float w) {
    const bool focused =
        !s.unlit && s.focus == LauncherFocus::Buttons && s.mode == LauncherMode::Main;
    constexpr std::array<const char*, 3> kLabels = {"INSTALL", "DELETE", "SAVES"};
    for (int b = 0; b < 3; ++b) {
        const float x = l.margin + static_cast<float>(b) * (l.button_w + l.button_gap);
        button(r, {x, l.buttons_y, l.button_w, l.button_h}, kLabels[static_cast<std::size_t>(b)],
               focused && s.button == b, launcher_button_enabled(s, b));
    }
    // Play, labelled LAUNCH (#278): bigger, on the right, gold so it reads as the main thing to do.
    // With an uninstalled version lit it reads INSTALL and installs that one (#412).
    const SDL_FRect play{w - l.margin - l.play_w, l.buttons_y, l.play_w, l.button_h};
    const bool installs = launcher_play_installs(s);
    const char* verb = installs ? "INSTALL" : "LAUNCH";
    if (!launcher_button_enabled(s, kLauncherPlay)) {
        button(r, play, verb, false, false);
        return;
    }
    const bool play_lit = focused && s.button == kLauncherPlay;
    fill(r, play, play_lit ? SDL_Color{255, 220, 120, 110} : SDL_Color{255, 220, 120, 50});
    frame(r, play, kTitle);
    const std::string& tag = installs ? launcher_lit(s)->tag : s.play;
    centred(r, play.x, play.w, play.y + 5.0f, std::string(verb) + " " + tag, kTitle);
}

// The Saves page: the slots' backups, full width, with Restore and Back.
void draw_saves(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l, float w) {
    text(r, l.margin + 6.0f, l.banner_y + 5.0f, "SAVES: THE BACKUPS OF YOUR SAVE SLOTS", kTitle);
    const SDL_FRect box{l.margin, l.panel_y, w - 2.0f * l.margin, l.panel_h};
    panel(r, box, true);
    const float left = box.x + 6.0f;
    const float right = box.x + box.w - 6.0f;
    const float version_x = left + 200.0f;
    text(r, left, box.y + 5.0f, "SLOT", kDim);
    text(r, version_x, box.y + 5.0f, "BACKUP FROM", kDim);
    text_right(r, right - 4.0f, box.y + 5.0f, "SAVED", kDim);

    if (s.backups.empty()) {
        const std::vector<std::string> lines =
            wrap("NO BACKUPS YET. A SLOT'S BACKUP IS MADE WHEN A NEWER VERSION OPENS IT, AND "
                 "RESTORE PUTS IT BACK.",
                 static_cast<std::size_t>((box.w - 12.0f) / kGlyph));
        for (std::size_t i = 0; i < lines.size(); ++i) {
            text(r, left, l.rows_y + 4.0f + static_cast<float>(i) * l.line_h, lines[i], kText);
        }
    }
    bool any_gone = false;
    for (int i = 0; i < l.backup_rows; ++i) {
        const int at = s.backup_top + i;
        if (at >= static_cast<int>(s.backups.size())) {
            break;
        }
        const BackupRow& b = s.backups[static_cast<std::size_t>(at)];
        const float y = l.rows_y + static_cast<float>(i) * l.row_h;
        const bool lit = at == s.backup_row;
        if (lit) {
            fill(r, {box.x + 1.0f, y - 2.0f, box.w - 2.0f, l.row_h}, kLitFill);
        }
        text(r, left, y, b.name, !b.slot ? kWarn : lit ? kTitle : kText);
        text(r, version_x, y, b.version.empty() ? "?" : "v" + b.version, kText);
        text_right(r, right - 4.0f, y, b.saved, kDim);
        any_gone = any_gone || !b.slot;
    }
    scroll_bar(r, right, l.rows_y - 2.0f, static_cast<float>(l.backup_rows) * l.row_h, s.backup_top,
               l.backup_rows, static_cast<int>(s.backups.size()));
    if (any_gone) {
        text(r, left, box.y + box.h - 12.0f, "IN ORANGE: THE SLOT IS GONE. RESTORE BRINGS IT BACK.",
             kWarn);
    }
    const bool restore = !s.backups.empty();
    const bool lit = !s.unlit && s.mode == LauncherMode::Saves;
    button(r, {l.margin, l.buttons_y, l.button_w, l.button_h}, "RESTORE",
           lit && restore && s.saves_button == kSavesRestore, restore);
    button(r, {l.margin + l.button_w + l.button_gap, l.buttons_y, l.button_w, l.button_h}, "BACK",
           lit && s.saves_button == kSavesBack, true);
}

// A dialog over the screen: its lines, then one or two buttons.
void draw_dialog(SDL_Renderer* r, const LauncherScreen& s, const LauncherLayout& l, float w,
                 float h) {
    std::vector<std::string> lines;
    std::string first;
    std::string second;
    SDL_Color head = kTitle;
    const auto chars = static_cast<std::size_t>((l.box_w - 24.0f) / kGlyph);
    switch (s.mode) {
    case LauncherMode::ConfirmDelete:
        lines = {"DELETE " + s.message + "?", "", "YOUR SAVES ARE KEPT."};
        first = "DELETE";
        second = "CANCEL";
        break;
    case LauncherMode::ConfirmRestore: {
        if (s.backup_row < 0 || s.backup_row >= static_cast<int>(s.backups.size())) {
            return;
        }
        const BackupRow& b = s.backups[static_cast<std::size_t>(s.backup_row)];
        lines = wrap("RESTORE THE BACKUP OF " + b.name + "?", chars);
        lines.emplace_back();
        for (std::string& line :
             wrap(b.slot ? "THE SLOT AS IT IS NOW BECOMES THE BACKUP: RESTORE AGAIN TO UNDO IT."
                         : "THE SLOT IS GONE: THIS BRINGS IT BACK.",
                  chars)) {
            lines.push_back(std::move(line));
        }
        first = "RESTORE";
        second = "CANCEL";
        break;
    }
    case LauncherMode::Message:
        // Each line of the message wrapped on its own.
        for (std::size_t at = 0; at <= s.message.size();) {
            const std::size_t nl = std::min(s.message.find('\n', at), s.message.size());
            for (std::string& line : wrap(s.message.substr(at, nl - at), chars)) {
                lines.push_back(std::move(line));
            }
            at = nl + 1;
        }
        head = kText;
        first = "OK";
        second = s.message_logs ? "OPEN LOGS" : "";
        break;
    case LauncherMode::Busy:
        lines = {s.busy_title};
        first = "CANCEL";
        break;
    case LauncherMode::Main:
    case LauncherMode::Saves:
        return;
    }
    fill(r, {0.0f, 0.0f, w, h}, {0, 0, 0, 150});
    const SDL_FRect box{l.box_x, l.box_y, l.box_w, l.box_h};
    fill(r, box, kPanel);
    frame(r, box, kTitle);
    for (std::size_t i = 0; i < lines.size() && i < 5; ++i) {
        centred(r, box.x, box.w, box.y + 10.0f + static_cast<float>(i) * l.line_h, lines[i],
                i == 0 ? head : kText);
    }
    if (s.mode == LauncherMode::Busy) {
        const SDL_FRect bar{box.x + 16.0f, box.y + 30.0f, box.w - 32.0f, 8.0f};
        frame(r, bar, kDim);
        fill(r, {bar.x + 2.0f, bar.y + 2.0f, std::floor((bar.w - 4.0f) * s.busy_progress), 4.0f},
             kTitle);
        centred(r, box.x, box.w, box.y + 44.0f, s.busy_detail, kDim);
    }
    if (second.empty()) {
        button(r, {l.choice_mid, l.choice_y, l.choice_w, l.choice_h}, first, !s.unlit, true);
        return;
    }
    button(r, {l.choice_x0, l.choice_y, l.choice_w, l.choice_h}, first, !s.unlit && s.choice == 0,
           true);
    button(r, {l.choice_x1, l.choice_y, l.choice_w, l.choice_h}, second, !s.unlit && s.choice == 1,
           true);
}

} // namespace

void draw_launcher(SDL_Renderer* r, const LauncherScreen& s, SDL_Texture* icon, int view_w,
                   int view_h) {
    colour(r, kBackground);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const LauncherLayout l = launcher_layout(view_w, view_h);
    const auto w = static_cast<float>(view_w);
    draw_header(r, s, icon, l, w);
    const bool saves = s.mode == LauncherMode::Saves || s.mode == LauncherMode::ConfirmRestore;
    if (saves) {
        draw_saves(r, s, l, w);
    } else {
        draw_banner(r, s, l, w);
        draw_list(r, s, l);
        draw_notes(r, s, l);
        draw_buttons(r, s, l, w);
    }
    draw_dialog(r, s, l, w, static_cast<float>(view_h));
}

} // namespace wof::launcher
