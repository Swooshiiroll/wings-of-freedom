#include "game/mp_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>

#include "core/slots.hpp"
#include "core/units.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

using namespace ui;

constexpr SDL_Color kShade{0, 0, 0, 130};
constexpr SDL_Color kPanelFill{18, 24, 32, 232};
constexpr SDL_Color kRowLit{70, 82, 104, 255};

SDL_Color sdl(Colour c) {
    return {static_cast<Uint8>((c >> 16u) & 0xffu), static_cast<Uint8>((c >> 8u) & 0xffu),
            static_cast<Uint8>(c & 0xffu), 255};
}

float fw(int v) {
    return static_cast<float>(v);
}

float fw(std::size_t v) {
    return static_cast<float>(v);
}

std::size_t chars_in(float width) {
    return static_cast<std::size_t>(std::max(0.0f, width) / kGlyph);
}

std::string clock(float seconds) {
    const int s = static_cast<int>(std::ceil(std::max(0.0f, seconds)));
    char buf[16];
    std::snprintf(buf, sizeof buf, "%d:%02d", s / 60, s % 60);
    return buf;
}

// A full screen's backdrop and title, with a line under it.
void backdrop(SDL_Renderer* r, int w, const std::string& title, const std::string& under) {
    colour(r, kBackground);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    centred(r, 0.0f, fw(w), 14.0f, title, kTitle, 2.0f);
    if (!under.empty()) {
        centred(r, 0.0f, fw(w), 34.0f, under, kDim);
    }
}

// The keys, along the bottom (at most 58 characters).
void hint(SDL_Renderer* r, int w, int h, const std::string& s) {
    centred(r, 0.0f, fw(w), fw(h) - 14.0f, prompt(s), kDim);
}

// A line of typing in its box, with a caret.
void field_box(SDL_Renderer* r, SDL_FRect box, const TextField& f, bool active, bool caret) {
    fill(r, box, SDL_Color{255, 255, 255, 14});
    frame(r, box, active ? kTitle : kDim);
    const std::string shown = fit_text(field_shown(f), chars_in(box.w - 10.0f));
    text(r, box.x + 4.0f, box.y + std::floor((box.h - kGlyph) * 0.5f), shown, kText);
    if (active && caret) {
        fill(r, {box.x + 4.0f + width_of(shown), box.y + 3.0f, 1.0f, box.h - 6.0f}, kTitle);
    }
}

void swatch(SDL_Renderer* r, float x, float y, int colour_index) {
    fill(r, {x, y, 6.0f, 6.0f}, sdl(player_colour(colour_index)));
}

void lines(SDL_Renderer* r, float x, float& y, const std::string& s, float width, SDL_Color c) {
    for (const std::string& line : wrap(s, chars_in(width))) {
        text(r, x, y, line, c);
        y += 10.0f;
    }
}

// A dialog box centred over a screen, shaded behind.
SDL_FRect dialog(SDL_Renderer* r, int w, int h, float dw, float dh) {
    fill(r, {0.0f, 0.0f, fw(w), fw(h)}, kShade);
    const SDL_FRect box{std::floor((fw(w) - dw) * 0.5f), std::floor((fw(h) - dh) * 0.5f), dw, dh};
    fill(r, box, kPanelFill);
    frame(r, box, kDim);
    return box;
}

void name_screen(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    backdrop(r, w, "MULTIPLAYER", "");
    centred(r, 0.0f, fw(w), 84.0f, "YOUR PILOT NAME", kText);
    const float bw = fw(kSlotNameMax) * kGlyph + 10.0f;
    field_box(r, {std::floor((fw(w) - bw) * 0.5f), 98.0f, bw, 16.0f}, m.name, true, caret);
    centred(r, 0.0f, fw(w), 124.0f, "The others see it. Change it in Options.", kDim);
    const float x = std::floor(fw(w) * 0.5f);
    button(r, {x - 70.0f, 150.0f, 64.0f, 16.0f}, "OK", true, field_ok(m.name));
    button(r, {x + 6.0f, 150.0f, 64.0f, 16.0f}, "BACK", false, true);
    hint(r, w, h, "TYPE A NAME   ENTER: OK   ESC: BACK");
}

void menu_screen(SDL_Renderer* r, const MpSample& m, int w, int h) {
    backdrop(r, w, "MULTIPLAYER", "PILOT: " + m.name.text);
    constexpr const char* kRows[] = {"Host game", "Join game", "Options", "Back"};
    constexpr const char* kSays[] = {"Your PC runs the battle; friends join it.",
                                     "A game on your network, or an address.", "", ""};
    const float rw = 160.0f;
    const float x = std::floor((fw(w) - rw) * 0.5f);
    for (int i = 0; i < 4; ++i) {
        const float y = 84.0f + fw(i) * 16.0f;
        if (i == m.menu_row) {
            fill(r, {x, y, rw, 14.0f}, kLitFill);
        }
        centred(r, x, rw, y + 3.0f, kRows[i], i == m.menu_row ? kTitle : kText);
    }
    centred(r, 0.0f, fw(w), 160.0f, kSays[m.menu_row], kDim);
    hint(r, w, h, "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: BACK");
}

void host_screen(SDL_Renderer* r, const MpSample& m, int w, int h) {
    backdrop(r, w, "HOST GAME", "");
    const std::vector<SettingRow> rows = host_rows(m.settings);
    const float x = 16.0f;
    const float rw = 272.0f;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const float y = 44.0f + fw(i) * 13.0f;
        const bool lit = static_cast<int>(i) == m.host_row;
        if (lit) {
            fill(r, {x, y, rw, 12.0f}, kRowLit);
        }
        text(r, x + 4.0f, y + 2.0f, rows[i].label, lit ? kTitle : kText);
        const std::string value = lit ? "< " + rows[i].value + " >" : rows[i].value;
        text_right(r, x + rw - 4.0f, y + 2.0f, value, lit ? kTitle : kText);
    }
    // Where friends find you.
    const float px = 300.0f;
    const float pw = fw(w) - px - 12.0f;
    fill(r, {px, 44.0f, pw, 184.0f}, kPanel);
    text(r, px + 6.0f, 50.0f, "YOUR ADDRESS", kTitle);
    text(r, px + 6.0f, 64.0f, "LAN " + m.lan_address, kText);
    text(r, px + 6.0f, 76.0f, "PORT " + std::to_string(m.settings.port), kText);
    float y = 94.0f;
    lines(r, px + 6.0f, y,
          "Over the internet: forward UDP port " + std::to_string(m.settings.port) +
              " on your router to this PC, and give friends your internet address. A LAN or "
              "VPN needs nothing.",
          pw - 12.0f, kDim);
    y += 6.0f;
    lines(r, px + 6.0f, y, "Your PC runs the battle: keep the game running while you host.",
          pw - 12.0f, kWarn);
    const float by = 194.0f;
    button(r, {x, by, 120.0f, 16.0f}, "OPEN LOBBY", false, true);
    button(r, {x + 128.0f, by, 64.0f, 16.0f}, "BACK", false, true);
    centred(r, 0.0f, fw(w), 236.0f, host_hint(m.settings, m.host_row), kDim);
    hint(r, w, h, "UP/DOWN: SETTING   LEFT/RIGHT: CHANGE   ESC: BACK");
}

void join_screen(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    backdrop(r, w, "JOIN GAME", "");
    const float x = 24.0f;
    const float lw = fw(w) - 48.0f;
    text(r, x, 44.0f, "GAMES ON YOUR NETWORK", kTitle);
    fill(r, {x, 56.0f, lw, 76.0f}, kPanel);
    std::string other_version; // a host running another version, to say so
    for (std::size_t i = 0; i < m.lan.size(); ++i) {
        const LanGame& g = m.lan[i];
        const float y = 58.0f + fw(i) * 14.0f;
        const bool lit = static_cast<int>(i) == m.join_row;
        const bool same = g.version == m.version;
        if (!same && other_version.empty()) {
            other_version = fit_text(g.host, 11) + " runs v" + g.version;
        }
        if (lit) {
            fill(r, {x, y, lw, 13.0f}, kLitFill);
        }
        const SDL_Color c = !same ? kOff : lit ? kTitle : kText;
        text(r, x + 6.0f, y + 3.0f, fit_text(g.host, 11), c);
        text(r, x + 100.0f, y + 3.0f, mp_mode_name(g.mode), same ? kDim : kOff);
        text(r, x + 248.0f, y + 3.0f,
             std::to_string(g.players) + "/" + std::to_string(g.max_players), c);
        text(r, x + 290.0f, y + 3.0f, "v" + g.version, same ? kDim : kBad);
        text_right(r, x + lw - 6.0f, y + 3.0f, g.locked ? "PASSWORD" : "OPEN",
                   !same      ? kOff
                   : g.locked ? kWarn
                              : kGood);
    }
    text(r, x + 6.0f, 58.0f + fw(m.lan.size()) * 14.0f + 3.0f, "SEARCHING...", kDim);
    text(r, x, 144.0f, "OR TYPE AN ADDRESS", kTitle);
    field_box(r, {x, 156.0f, 42.0f * kGlyph, 16.0f}, m.address, false, caret);
    const float by = 184.0f;
    button(r, {x, by, 64.0f, 16.0f}, "JOIN", true, true);
    button(r, {x + 72.0f, by, 80.0f, 16.0f}, "REFRESH", false, true);
    button(r, {x + 160.0f, by, 64.0f, 16.0f}, "BACK", false, true);
    if (!other_version.empty()) {
        centred(r, 0.0f, fw(w), 214.0f, other_version + ": switch in the launcher to join.", kDim);
    }
    hint(r, w, h, "UP/DOWN: GAME   TAB: ADDRESS   ENTER: JOIN   ESC: BACK");
}

void password_dialog(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    join_screen(r, m, w, h, false);
    const SDL_FRect b = dialog(r, w, h, 260.0f, 90.0f);
    const std::string host = m.lan.size() > 1 ? m.lan[1].host : "THE HOST";
    centred(r, b.x, b.w, b.y + 8.0f, fit_text(host, 14) + "'S GAME HAS A PASSWORD", kTitle);
    field_box(r, {b.x + 20.0f, b.y + 26.0f, b.w - 40.0f, 16.0f}, m.password, true, caret);
    button(r, {b.x + b.w * 0.5f - 70.0f, b.y + 58.0f, 64.0f, 16.0f}, "JOIN", true, true);
    button(r, {b.x + b.w * 0.5f + 6.0f, b.y + 58.0f, 64.0f, 16.0f}, "BACK", false, true);
}

void refused_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    join_screen(r, m, w, h, false);
    const SDL_FRect b = dialog(r, w, h, 340.0f, 84.0f);
    centred(r, b.x, b.w, b.y + 8.0f, "CAN'T JOIN " + fit_text(m.refused_by, 14), kBad);
    centred(r, b.x, b.w, b.y + 24.0f, m.refused_why, kText);
    centred(r, b.x, b.w, b.y + 36.0f, "Switch versions in the launcher.", kDim);
    button(r, {b.x + b.w * 0.5f - 32.0f, b.y + 56.0f, 64.0f, 16.0f}, "OK", true, true);
}

void lobby_screen(SDL_Renderer* r, const MpSample& m, int w, int h) {
    backdrop(r, w, "LOBBY",
             std::string(mp_mode_name(m.settings.mode)) + " - HOSTED BY " +
                 (m.players.empty() ? "?" : fit_text(m.players.front().name, 16)));
    const float x = 12.0f;
    const float lw = 278.0f;
    const auto places = static_cast<std::size_t>(std::clamp(m.settings.max_players, 1, 8));
    fill(r, {x, 48.0f, lw, 14.0f + 8.0f * 13.0f}, kPanel);
    text(r, x + 14.0f, 52.0f, "PILOT", kDim);
    text(r, x + 104.0f, 52.0f, "PLANE", kDim);
    text_right(r, x + 230.0f, 52.0f, "PING", kDim);
    text_right(r, x + lw - 4.0f, 52.0f, "READY", kDim);
    for (std::size_t i = 0; i < places; ++i) {
        const float y = 63.0f + fw(i) * 13.0f;
        if (i >= m.players.size()) {
            text(r, x + 14.0f, y + 2.0f, "-", kOff); // an empty place
            continue;
        }
        const LobbyPlayer& p = m.players[i];
        const bool lit = static_cast<int>(i) == m.lobby_row;
        if (lit) {
            fill(r, {x, y, lw, 12.0f}, kRowLit);
        }
        swatch(r, x + 4.0f, y + 3.0f, p.colour);
        text(r, x + 14.0f, y + 2.0f, fit_text(p.name, 11), lit ? kTitle : kText);
        text(r, x + 104.0f, y + 2.0f, fit_text(short_plane_name(p.plane), 12), kText);
        text_right(r, x + 230.0f, y + 2.0f, p.host ? "HOST" : std::to_string(p.ping_ms),
                   p.ping_ms > 100 ? kWarn : kDim);
        text_right(r, x + lw - 4.0f, y + 2.0f, p.ready ? "READY" : "...", p.ready ? kGood : kDim);
    }
    // The host's settings (changed only by the host, on Host game).
    const float px = 298.0f;
    const float pw = fw(w) - px - 10.0f;
    fill(r, {px, 48.0f, pw, 118.0f}, kPanel);
    text(r, px + 6.0f, 52.0f, "SETTINGS", kTitle);
    float y = 66.0f;
    for (const SettingRow& row : lobby_rows(m.settings)) {
        text(r, px + 6.0f, y, row.label, kDim);
        text_right(r, px + pw - 6.0f, y, row.value, kText);
        y += 12.0f;
    }
    // Yours, and who it waits for.
    if (!m.players.empty()) {
        // Picked in the hangar, on your multiplayer save (owner, 2026-12-12).
        text(r, x, 172.0f, "YOUR PLANE", kDim);
        text(r, x + 96.0f, 172.0f, std::string(plane_type(m.players.front().plane).name), kTitle);
    }
    const bool ready = all_ready(m.players);
    centred(r, px, pw, 172.0f,
            ready && m.countdown_s >= 0.0f
                ? "STARTING IN " + std::to_string(static_cast<int>(std::ceil(m.countdown_s)))
                : "WAITING FOR",
            ready ? kGood : kWarn);
    if (!ready) {
        centred(r, px, pw, 184.0f, waiting_for(m.players, chars_in(pw - 8.0f)), kText);
    }
    const float by = 206.0f;
    button(r, {x, by, 64.0f, 16.0f}, "READY", false, true);
    button(r, {x + 72.0f, by, 72.0f, 16.0f}, "HANGAR", false, true);
    button(r, {x + 152.0f, by, 64.0f, 16.0f}, "START", false, ready);
    button(r, {x + 224.0f, by, 56.0f, 16.0f}, "KICK", true, true);
    button(r, {x + 288.0f, by, 48.0f, 16.0f}, "BAN", false, true);
    button(r, {x + 344.0f, by, 64.0f, 16.0f}, "LEAVE", false, true);
    const auto lit = static_cast<std::size_t>(m.lobby_row);
    if (lit < m.players.size() && !m.players[lit].host) {
        centred(r, 0.0f, fw(w), 230.0f,
                "Host: kick " + fit_text(m.players[lit].name, 16) + " out of the game.", kDim);
    }
    hint(r, w, h, "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: LEAVE");
}

// The battle's shade and a panel centred over it.
SDL_FRect over(SDL_Renderer* r, int w, int h, float pw, float ph, float top) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    fill(r, {0.0f, 0.0f, fw(w), fw(h)}, kShade);
    const SDL_FRect panel{std::floor((fw(w) - pw) * 0.5f), top, pw, ph};
    fill(r, panel, kPanelFill);
    return panel;
}

// The players' table: the scoreboard's, and the game's end's.
void score_table(SDL_Renderer* r, const MpSample& m, float x, float top, bool ping) {
    text(r, x + 10.0f, top, "PILOT", kDim);
    text(r, x + 104.0f, top, "PLANE", kDim);
    text_right(r, x + 280.0f, top, "K", kDim);
    text_right(r, x + 304.0f, top, "D", kDim);
    text_right(r, x + 360.0f, top, "SORTIE", kDim);
    text_right(r, x + 416.0f, top, "BANKED", kDim);
    if (ping) {
        text_right(r, x + 452.0f, top, "PING", kDim);
    }
    for (std::size_t i = 0; i < m.scores.size(); ++i) {
        const ScoreRow& s = m.scores[i];
        const float y = top + 12.0f + fw(i) * 13.0f;
        const SDL_Color c = s.down && ping ? kDim : kText;
        swatch(r, x, y + 1.0f, s.colour);
        text(r, x + 10.0f, y, fit_text(s.name, 11), c);
        const PlaneType& t = plane_type(s.plane);
        text(r, x + 104.0f, y,
             std::string(nation_tag(t.nation)) + " " + fit_text(short_plane_name(s.plane), 12), c);
        if (s.down && ping) { // the game's end has everyone down: no mark there
            text(r, x + 230.0f, y, "DOWN", kBad);
        }
        text_right(r, x + 280.0f, y, std::to_string(s.kills), c);
        text_right(r, x + 304.0f, y, std::to_string(s.deaths), c);
        text_right(r, x + 360.0f, y, grouped(fw(s.sortie), 1), c);
        text_right(r, x + 416.0f, y, grouped(fw(s.banked), 1), c);
        if (ping) {
            text_right(r, x + 452.0f, y, s.host ? "HOST" : std::to_string(s.ping_ms),
                       s.ping_ms > 100 ? kWarn : kDim);
        }
    }
}

void scoreboard(SDL_Renderer* r, const MpSample& m, int w, int h) {
    const float ph = 54.0f + fw(m.scores.size()) * 13.0f;
    const SDL_FRect p = over(r, w, h, 468.0f, ph, 30.0f);
    centred(r, p.x, p.w, p.y + 6.0f,
            std::string(mp_mode_name(m.settings.mode)) + " - WAVE " + std::to_string(m.wave),
            kTitle);
    score_table(r, m, p.x + 6.0f, p.y + 22.0f, true);
    centred(r, p.x, p.w, p.y + p.h - 12.0f, prompt("HOLD TAB"), kDim);
}

void base_panel(SDL_Renderer* r, const MpSample& m, int w, int h, bool sos) {
    // An SOS landing: Take off, and only service (owner, 2026-12-12).
    const std::vector<std::string> labels =
        sos ? std::vector<std::string>{"Take off", "Emergency Services Only"}
            : std::vector<std::string>{"Take off", "Hangar"}; // fits and a change of plane
    const int rows = static_cast<int>(labels.size());
    const std::vector<std::string>& report = sos ? m.sos_report : m.report;
    const float rows_y = 40.0f + fw(report.size()) * 10.0f;
    const SDL_FRect p = over(r, w, h, 300.0f, rows_y + fw(rows) * 14.0f + 18.0f, 40.0f);
    centred(r, p.x, p.w, p.y + 6.0f, sos ? "SOS LANDING" : "AT BASE", kTitle);
    centred(r, p.x, p.w, p.y + 18.0f, "BACK IN THE AIR IN " + clock(m.base_left_s), kWarn);
    float y = p.y + 34.0f;
    for (const std::string& said : report) {
        centred(r, p.x, p.w, y, said, kText);
        y += 10.0f;
    }
    y = p.y + rows_y;
    for (int i = 0; i < rows; ++i) {
        const float ry = y + fw(i) * 14.0f;
        const bool shut = !base_row_open(i, sos, m.hangar_open); // greyed, never lit
        if (i == m.base_row && !shut) {
            fill(r, {p.x + 8.0f, ry, p.w - 16.0f, 13.0f}, kRowLit);
        }
        text(r, p.x + 14.0f, ry + 3.0f, labels[static_cast<std::size_t>(i)],
             shut              ? kOff
             : i == m.base_row ? kTitle
                               : kText);
    }
    centred(r, p.x, p.w, y + fw(rows) * 14.0f + 4.0f, "The battle goes on without you", kDim);
}

void summary(SDL_Renderer* r, const MpSample& m, int w, int h) {
    const float ph = 76.0f + fw(m.scores.size()) * 13.0f;
    const SDL_FRect p = over(r, w, h, 468.0f, ph, 34.0f);
    centred(r, p.x, p.w, p.y + 6.0f, "GAME OVER", kBad);
    centred(r, p.x, p.w, p.y + 18.0f,
            "SQUADRON KILLED IN ACTION - WAVE " + std::to_string(m.wave) + " REACHED", kText);
    score_table(r, m, p.x + 6.0f, p.y + 34.0f, false);
    const float by = p.y + p.h - 22.0f;
    button(r, {p.x + p.w * 0.5f - 64.0f, by, 128.0f, 16.0f}, "BACK TO LOBBY", true, true);
}

} // namespace

void draw_mp_screen(SDL_Renderer* r, MpScreen screen, const MpSample& m, int view_w, int view_h,
                    bool caret) {
    switch (screen) {
    case MpScreen::Name:
        name_screen(r, m, view_w, view_h, caret);
        break;
    case MpScreen::Menu:
        menu_screen(r, m, view_w, view_h);
        break;
    case MpScreen::Host:
        host_screen(r, m, view_w, view_h);
        break;
    case MpScreen::Join:
        join_screen(r, m, view_w, view_h, caret);
        break;
    case MpScreen::Password:
        password_dialog(r, m, view_w, view_h, caret);
        break;
    case MpScreen::Refused:
        refused_dialog(r, m, view_w, view_h);
        break;
    case MpScreen::Lobby:
        lobby_screen(r, m, view_w, view_h);
        break;
    case MpScreen::Scoreboard:
        scoreboard(r, m, view_w, view_h);
        break;
    case MpScreen::Spectate:
        break; // its words are on the dashboard's message strip (spectate_message)
    case MpScreen::Base:
        base_panel(r, m, view_w, view_h, false);
        break;
    case MpScreen::BaseSos:
        base_panel(r, m, view_w, view_h, true);
        break;
    case MpScreen::Summary:
        summary(r, m, view_w, view_h);
        break;
    }
}

} // namespace wof::game
