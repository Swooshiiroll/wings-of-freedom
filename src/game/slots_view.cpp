#include "game/slots_view.hpp"

#include <array>
#include <cmath>
#include <string>
#include <vector>

#include "core/units.hpp"

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f; // the debug font's character size

constexpr SDL_Color kTitle{255, 236, 170, 255};
constexpr SDL_Color kText{236, 232, 200, 255};
constexpr SDL_Color kDim{140, 140, 128, 255};
constexpr SDL_Color kOff{84, 88, 90, 255};
constexpr SDL_Color kWarn{240, 180, 90, 255};
constexpr SDL_Color kBad{235, 110, 90, 255};

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x), std::floor(y), s.c_str());
}

float width_of(const std::string& s) {
    return static_cast<float>(s.size()) * kGlyph;
}

void centred(SDL_Renderer* r, float left, float w, float y, const std::string& s, SDL_Color c,
             float size = 1.0f) {
    const float x = std::floor(left + (w - width_of(s) * size) * 0.5f);
    float sx = 1.0f;
    float sy = 1.0f;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_SetRenderScale(r, sx * size, sy * size);
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x / size), std::floor(y / size), s.c_str());
    SDL_SetRenderScale(r, sx, sy);
}

// Words wrapped to `chars` a line.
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

const char* nation_tag(std::size_t i) noexcept {
    const Nation n = kRosterNations[i];
    return n == Nation::Germany ? "DE" : n == Nation::UK ? "UK" : "US";
}

void fill(SDL_Renderer* r, SDL_FRect box, SDL_Color c) {
    colour(r, c);
    SDL_RenderFillRect(r, &box);
}

void frame(SDL_Renderer* r, SDL_FRect box, SDL_Color c) {
    colour(r, c);
    SDL_RenderRect(r, &box);
}

// A button: its box, lit or not, and its label.
void button(SDL_Renderer* r, SDL_FRect box, const char* label, bool lit, bool enabled) {
    fill(r, box, lit ? SDL_Color{255, 220, 120, 70} : SDL_Color{255, 255, 255, 14});
    frame(r, box, lit ? kTitle : enabled ? kDim : kOff);
    centred(r, box.x, box.w, box.y + 3.0f, label, lit ? kTitle : enabled ? kText : kOff);
}

void draw_row(SDL_Renderer* r, const SlotList& l, const SlotLayout& s, int row, float y) {
    const bool lit = row == l.row;
    if (lit) {
        fill(r, {s.list_x, y, s.list_w, s.row_h - 2.0f}, {255, 220, 120, 60});
    }
    const float left = s.list_x + 6.0f;
    const float right = s.list_x + s.list_w - 6.0f;
    if (row >= static_cast<int>(l.slots.size())) {
        text(r, left, y + 7.0f, "+ NEW SLOT", lit ? kTitle : kText);
        return;
    }
    const SlotInfo& slot = l.slots[static_cast<std::size_t>(row)];
    text(r, left, y + 3.0f, slot.name, lit ? kTitle : kText);
    if (!slot.readable) {
        const std::string bad = "CAN'T READ";
        text(r, right - width_of(bad), y + 3.0f, bad, kBad);
        return;
    }
    const std::string when = slot.saved.empty() ? "NEVER PLAYED" : slot.saved;
    text(r, right - width_of(when), y + 3.0f, when, kDim);

    // The second line: the version that saved it, marked when it isn't this one, and the points.
    std::string version = slot.version.empty() ? "NO VERSION" : "v" + slot.version;
    SDL_Color mark_colour = kDim;
    switch (slot_open(l.game_version, slot.version)) {
    case SlotOpen::Open:
        break;
    case SlotOpen::WarnOlder:
        version += " older";
        mark_colour = kWarn;
        break;
    case SlotOpen::Block:
        version += " NEWER";
        mark_colour = kBad;
        break;
    }
    text(r, left, y + 12.0f, version, mark_colour);
    std::string points;
    for (std::size_t n = 0; n < slot.points.size(); ++n) {
        points += (n == 0 ? "" : "  ") + std::string(nation_tag(n)) + " " +
                  grouped(static_cast<float>(slot.points[n]), 1);
    }
    text(r, right - width_of(points), y + 12.0f, points, kDim);
}

void draw_dialog(SDL_Renderer* r, const SlotList& l, const SlotLayout& s, bool caret) {
    if (l.mode == SlotMode::Browse) {
        return;
    }
    // Darken what's behind, then the box.
    fill(r, {0.0f, 0.0f, 10000.0f, 10000.0f}, {0, 0, 0, 140});
    const SDL_FRect box{s.box_x, s.box_y, s.box_w, s.box_h};
    fill(r, box, {28, 36, 48, 255});
    frame(r, box, kTitle);
    const SlotInfo* lit = slot_lit(l);
    const std::string name = lit != nullptr ? lit->name : "";
    const auto chars = static_cast<std::size_t>((s.box_w - 16.0f) / kGlyph);
    float y = s.box_y + 8.0f;
    const auto say = [&](const std::string& message, SDL_Color c) {
        for (const std::string& line : wrap(message, chars)) {
            centred(r, s.box_x, s.box_w, y, line, c);
            y += 10.0f;
        }
    };
    const auto choices = [&](const char* first, const char* second) {
        button(r, {s.choice_x0, s.choice_y, s.choice_w, s.button_h}, first, l.choice == 0, true);
        button(r, {s.choice_x1, s.choice_y, s.choice_w, s.button_h}, second, l.choice == 1, true);
    };
    switch (l.mode) {
    case SlotMode::Browse:
        return; // no dialog
    case SlotMode::Naming: {
        const char* what = l.naming == Naming::New      ? "NEW SLOT"
                           : l.naming == Naming::Rename ? "RENAME"
                                                        : "COPY";
        centred(r, s.box_x, s.box_w, y, what, kTitle);
        y += 16.0f;
        const SDL_FRect field{s.box_x + 24.0f, y - 3.0f, s.box_w - 48.0f, 14.0f};
        fill(r, field, {10, 14, 20, 255});
        frame(r, field, kDim);
        const std::string shown = l.text + (caret ? "_" : " ");
        text(r, field.x + 4.0f, y, shown, kText);
        y += 18.0f;
        if (l.problem != NameProblem::None) {
            centred(r, s.box_x, s.box_w, y, std::string(name_problem_text(l.problem)), kBad);
        }
        centred(r, s.box_x, s.box_w, s.choice_y + 3.0f, "ENTER: OK   ESC: CANCEL", kDim);
        return;
    }
    case SlotMode::ConfirmDelete:
        say("Delete " + name + "?", kTitle);
        say("This can't be undone.", kText);
        choices("YES", "NO");
        return;
    case SlotMode::WarnOlder:
        say(name + " was saved by v" +
                (lit != nullptr && !lit->version.empty() ? lit->version : "an unknown") +
                ", an older version. It will be updated to v" + l.game_version +
                "; a backup of it is kept.",
            kText);
        choices("PLAY", "BACK");
        return;
    case SlotMode::Blocked: {
        const std::string theirs = lit != nullptr ? lit->version : "";
        say(name + " was saved by v" + theirs + ", newer than this version (v" + l.game_version +
                "). Play it in v" + theirs + " or later.",
            kText);
        const float w = s.choice_w;
        button(r, {s.box_x + (s.box_w - w) * 0.5f, s.choice_y, w, s.button_h}, "BACK", true, true);
        return;
    }
    }
}

} // namespace

void draw_slots(SDL_Renderer* r, const SlotList& l, int view_w, int view_h, bool caret) {
    SDL_SetRenderDrawColor(r, 22, 30, 40, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const SlotLayout s = slot_layout(view_w, view_h);
    const auto w = static_cast<float>(view_w);
    centred(r, 0.0f, w, s.list_y - 30.0f, "SAVE SLOTS", kTitle, 2.0f);
    const std::string mine = "v" + l.game_version;
    text(r, s.list_x + s.list_w - width_of(mine), s.list_y - 12.0f, mine, kDim);
    if (!l.notice.empty()) {
        // Cut to the space left of the version.
        const auto room = static_cast<std::size_t>((s.list_w - width_of(mine)) / kGlyph) - 2;
        text(r, s.list_x, s.list_y - 12.0f, l.notice.substr(0, room), kBad);
    }

    for (int i = 0; i < kSlotVisibleRows; ++i) {
        const int row = l.top + i;
        if (row >= slot_rows(l)) {
            break;
        }
        draw_row(r, l, s, row, s.list_y + static_cast<float>(i) * s.row_h);
    }
    // More above or below: a small arrow at the list's edge.
    if (l.top > 0) {
        text(r, s.list_x + s.list_w + 2.0f, s.list_y, "^", kDim);
    }
    if (l.top + kSlotVisibleRows < slot_rows(l)) {
        text(r, s.list_x + s.list_w + 2.0f,
             s.list_y + static_cast<float>(kSlotVisibleRows) * s.row_h - 10.0f, "v", kDim);
    }

    constexpr std::array<const char*, kSlotButtons> kLabels = {"PLAY", "NEW",    "RENAME",
                                                               "COPY", "DELETE", "BACK"};
    for (int b = 0; b < kSlotButtons; ++b) {
        const float x = s.button_x0 + static_cast<float>(b) * (s.button_w + s.button_gap);
        button(r, {x, s.buttons_y, s.button_w, s.button_h}, kLabels[static_cast<std::size_t>(b)],
               l.mode == SlotMode::Browse && b == l.button, slot_button_enabled(l, b));
    }
    centred(r, 0.0f, w, s.buttons_y + s.button_h + 10.0f,
            "N NEW   R RENAME   C COPY   DEL DELETE   ESC BACK", kDim);
    draw_dialog(r, l, s, caret);
}

} // namespace wof::game
