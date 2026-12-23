#include "game/slots_view.hpp"

#include <algorithm>
#include <array>
#include <string>

#include "core/mp_screens.hpp"
#include "core/units.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

using namespace ui;

const char* nation_tag(std::size_t i) noexcept {
    const Nation n = kRosterNations[i];
    return n == Nation::Germany ? "DE" : n == Nation::UK ? "UK" : n == Nation::Japan ? "JP" : "US";
}

void draw_row(SDL_Renderer* r, const SlotList& l, const SlotLayout& s, int row, float y) {
    const bool lit = row == l.row;
    if (lit) {
        fill(r, {s.list_x, y, s.list_w, s.row_h - 2.0f}, kLitFill);
    }
    const float left = s.list_x + 6.0f;
    const float right = s.list_x + s.list_w - 6.0f;
    if (row >= static_cast<int>(l.slots.size())) {
        text(r, left, y + 7.0f, l.coop ? "+ NEW SAVE" : "+ NEW SLOT", lit ? kTitle : kText);
        return;
    }
    const SlotInfo& slot = l.slots[static_cast<std::size_t>(row)];
    if (l.coop) { // one line (owner): THURSDAY CREW   3 PILOTS  BEST WAVE 12  2026-12-14
        // The name, cut (ending in ~) to the room the facts leave it.
        const auto name_in = [&](float room) {
            const float per = width_of("M");
            return fit_text(slot.name, static_cast<std::size_t>(std::max(0.0f, room - per) / per));
        };
        if (!slot.readable) {
            const float bad_x = right - width_of("CAN'T READ");
            text(r, left, y + 7.0f, name_in(bad_x - left), lit ? kTitle : kText);
            text(r, bad_x, y + 7.0f, "CAN'T READ", kBad);
            return;
        }
        // Its date, marked as a slot's version is when another version saved it.
        const SlotOpen open = slot_open(l.game_version, slot.version);
        const std::string when = slot.saved.empty() ? "NEVER PLAYED" : slot.saved.substr(0, 10);
        const std::string facts = std::to_string(std::max(0, slot.pilots)) + " PILOT" +
                                  (slot.pilots == 1 ? "  " : "S ") + " BEST WAVE " +
                                  std::to_string(std::max(0, slot.best_wave)) + "  ";
        const float facts_x = right - width_of(when) - width_of(facts);
        text(r, left, y + 7.0f, name_in(facts_x - left), lit ? kTitle : kText);
        text(r, right - width_of(when), y + 7.0f, when,
             open == SlotOpen::Block       ? kBad
             : open == SlotOpen::WarnOlder ? kWarn
                                           : kDim);
        text(r, facts_x, y + 7.0f, facts, kDim);
        return;
    }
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
    version += slot_version_mark(l.game_version, slot.version);
    const SlotOpen open = slot_open(l.game_version, slot.version);
    const SDL_Color mark_colour = open == SlotOpen::Block       ? kBad
                                  : open == SlotOpen::WarnOlder ? kWarn
                                                                : kDim;
    text(r, left, y + 12.0f, version, mark_colour);
    const auto points_text = [&slot](bool in_thousands) {
        std::string out;
        for (std::size_t n = 0; n < slot.points.size(); ++n) {
            const int p = slot.points[n];
            out += (n == 0 ? "" : "  ") + std::string(nation_tag(n)) + " " +
                   (in_thousands && p >= 1000 ? std::to_string(p / 1000) + "K"
                                              : grouped(static_cast<float>(p), 1));
        }
        return out;
    };
    std::string points = points_text(false);
    if (left + width_of(version) + width_of("  ") + width_of(points) > right) {
        points = points_text(true); // four big totals beside a long version: 45K for 45,000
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
    fill(r, box, kPanel);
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
        const char* what = l.naming == Naming::New      ? (l.coop ? "NEW SAVE" : "NEW SLOT")
                           : l.naming == Naming::Rename ? "RENAME"
                                                        : "COPY";
        centred(r, s.box_x, s.box_w, y, what, kTitle);
        y += 16.0f;
        const SDL_FRect field{s.box_x + 24.0f, y - 3.0f, s.box_w - 48.0f, 14.0f};
        fill(r, field, {10, 14, 20, 255});
        frame(r, field, kDim);
        if (l.selected) { // Ctrl+A (#456)
            text_selected(r, field.x + 4.0f, y, l.text, field.y + 2.0f, field.y + field.h - 2.0f);
        } else {
            text(r, field.x + 4.0f, y, l.text + (caret ? "_" : " "), kText);
        }
        y += 18.0f;
        if (l.problem != NameProblem::None) {
            centred(r, s.box_x, s.box_w, y, std::string(name_problem_text(l.problem)), kBad);
        }
        centred(r, s.box_x, s.box_w, s.choice_y + 3.0f, ui::prompt("ENTER: OK   ESC: CANCEL"),
                kDim);
        return;
    }
    case SlotMode::ConfirmDelete:
        say("Delete " + name + "?", kTitle);
        say("This can't be undone.", kText);
        choices("YES", "NO");
        return;
    case SlotMode::WarnOlder:
        say(slot_warn_text(name, lit != nullptr ? lit->version : std::string{}, l.game_version),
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
    colour(r, kBackground);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const SlotLayout s = slot_layout(view_w, view_h);
    const auto w = static_cast<float>(view_w);
    centred(r, 0.0f, w, s.list_y - 30.0f, l.coop ? "CO-OP SAVES" : "SAVE SLOTS", kTitle, 2.0f);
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

    // Grey until a slot is lit (but BACK); a grey button is never drawn lit, and with the mouse in
    // use only the one under the pointer is.
    constexpr std::array<const char*, kSlotButtons> kLabels = {"PLAY", "RENAME", "COPY", "DELETE",
                                                               "BACK"};
    for (int b = 0; b < kSlotButtons; ++b) {
        const float x = s.button_x0 + static_cast<float>(b) * (s.button_w + s.button_gap);
        button(r, {x, s.buttons_y, s.button_w, s.button_h}, kLabels[static_cast<std::size_t>(b)],
               slot_button_lit(l, b), slot_button_enabled(l, b));
    }
    draw_dialog(r, l, s, caret);
}

} // namespace wof::game
