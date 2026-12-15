#include "game/mp_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>

#include "core/mp_front.hpp"
#include "core/slots.hpp"
#include "core/units.hpp"
#include "game/rules_view.hpp"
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

// The keys, along the bottom (at most 58 characters); none with Navigation Tips off (#358).
void hint(SDL_Renderer* r, int w, int h, const std::string& s) {
    centred(r, 0.0f, fw(w), fw(h) - 14.0f, tip(s), kDim);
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

// Host setup's text boxes (the password and the port, #356; owner, 2026-12-13): at most 5
// characters show, as a port is at most 5 digits (a longer password shows just 5 stars), centred
// in a box a little wider than them, drawn as a field box is.
constexpr std::size_t kHostBoxChars = 5;
constexpr float kHostBoxW = 8.0f * kGlyph + 10.0f;
void text_box(SDL_Renderer* r, SDL_FRect box, const TextField& f, bool active, bool caret) {
    fill(r, box, SDL_Color{255, 255, 255, 14});
    frame(r, box, active ? kTitle : kDim);
    std::string shown = field_shown(f);
    shown.resize(std::min(shown.size(), kHostBoxChars));
    const float x = box.x + std::floor((box.w - width_of(shown)) * 0.5f);
    text(r, x, box.y + std::floor((box.h - kGlyph) * 0.5f), shown, kText);
    if (active && caret) {
        fill(r, {x + width_of(shown), box.y + 2.0f, 1.0f, box.h - 4.0f}, kTitle);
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

SDL_FRect rect(const MpBox& b) {
    return {b.x, b.y, b.w, b.h};
}

// Host setup's rows and the like as the screens' model has them (core/mp_front.hpp).
MpFront model_of(const MpSample& m) {
    MpFront f;
    f.settings = m.settings;
    f.version = m.version;
    f.lan = m.lan;
    return f;
}

void name_screen(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    backdrop(r, w, "MULTIPLAYER", "");
    centred(r, 0.0f, fw(w), 84.0f, "YOUR PILOT NAME", kText);
    field_box(r, rect(mp_name_field(w)), m.name, true, caret);
    centred(r, 0.0f, fw(w), 124.0f, m.name_note, kDim);
    // OK is greyed, and never lit, until the name is one that can be used.
    button(r, rect(mp_name_button(w, 0)), "OK", m.name_button == 0 && field_ok(m.name),
           field_ok(m.name));
    button(r, rect(mp_name_button(w, 1)), "BACK", m.name_button == 1, true);
    hint(r, w, h, "TYPE A NAME   ENTER: OK   ESC: BACK");
}

void menu_screen(SDL_Renderer* r, const MpSample& m, int w, int h) {
    backdrop(r, w, "MULTIPLAYER", "PILOT: " + m.name.text);
    // Your pilot name is changed here (owner, 2026-12-13).
    constexpr const char* kRows[kMpMenuRows] = {"Host game", "Join game", "Pilot name", "Options",
                                                "Back"};
    constexpr const char* kSays[kMpMenuRows] = {"Your PC runs the battle; friends join it.",
                                                "A game on your network, or an address.",
                                                "The name the others see.", "", ""};
    const int lit = std::clamp(m.menu_row, 0, kMpMenuRows - 1);
    for (int i = 0; i < kMpMenuRows; ++i) {
        const MpBox b = mp_menu_row(w, i);
        if (i == lit) {
            fill(r, rect(b), kLitFill);
        }
        centred(r, b.x, b.w, b.y + 3.0f, kRows[i], i == lit ? kTitle : kText);
    }
    centred(r, 0.0f, fw(w), 176.0f, kSays[lit], kDim);
    hint(r, w, h, "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: BACK");
}

void host_screen(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    backdrop(r, w, "HOST GAME", "");
    const MpFront f = model_of(m);
    const std::vector<SettingRow> rows = host_rows(m.settings);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto row = static_cast<int>(i);
        const MpBox b = mp_host_row(row);
        const bool open = host_row_open(f, row); // greyed, never lit (OPEN LOBBY with no port)
        const bool lit = row == m.host_row && open;
        // The password and the port are text boxes; every other row Left and Right step shows
        // its arrows, lit or not, as Options' rows do; MODE (one mode so far) none (owner,
        // 2026-12-13, #356).
        const bool typed = row == kHostPassword || row == kHostPort;
        const bool steps = !typed && row != kHostMode;
        if (lit) {
            fill(r, rect(b), kRowLit);
        }
        const SDL_Color c = !open ? kOff : lit ? kTitle : kText;
        text(r, b.x + 4.0f, b.y + 2.0f, rows[i].label, c);
        if (typed) {
            const TextField t =
                row == kHostPassword
                    ? TextField{FieldKind::Password, m.settings.password}
                    : TextField{FieldKind::Address,
                                m.settings.port > 0 ? std::to_string(m.settings.port) : ""};
            text_box(r, {b.x + b.w - kHostBoxW - 2.0f, b.y, kHostBoxW, b.h}, t, lit, caret);
            continue;
        }
        const std::string value = steps ? "< " + rows[i].value + " >" : rows[i].value;
        text_right(r, b.x + b.w - 4.0f, b.y + 2.0f, value, c);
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
    button(r, rect(mp_host_row(kHostOpen)), "OPEN LOBBY", m.host_row == kHostOpen,
           host_row_open(f, kHostOpen));
    button(r, rect(mp_host_row(kHostBack)), "BACK", m.host_row == kHostBack, true);
    centred(r, 0.0f, fw(w), 236.0f, host_hint(m.settings, m.host_row), kDim);
    hint(r, w, h,
         m.host_row == kHostPassword || m.host_row == kHostPort
             ? "UP/DOWN: SETTING   TYPE IT   ESC: BACK"
             : "UP/DOWN: SETTING   LEFT/RIGHT: CHANGE   ESC: BACK");
}

void join_screen(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    backdrop(r, w, "JOIN GAME", "");
    const MpFront f = model_of(m);
    const auto focus = static_cast<JoinFocus>(m.join_focus);
    const float x = 24.0f;
    const float lw = fw(w) - 48.0f;
    text(r, x, 44.0f, "GAMES ON YOUR NETWORK", kTitle);
    fill(r, {x, 56.0f, lw, 76.0f}, kPanel);
    std::string other_version; // a host running another version, to say so
    int shown = 0;
    for (std::size_t i = 0; i < m.lan.size(); ++i) {
        const LanGame& g = m.lan[i];
        const bool same = join_row_open(f, static_cast<int>(i));
        if (!same && other_version.empty()) {
            other_version = fit_text(g.host, 11) + " runs v" + g.version;
        }
        const int at = static_cast<int>(i) - m.join_top;
        if (at < 0 || at >= kMpListShown) {
            continue;
        }
        ++shown;
        const MpBox b = mp_join_game(w, at);
        const float y = b.y;
        // Lit while the list is where you are (never a game you can't join).
        const bool lit = static_cast<int>(i) == m.join_row && same &&
                         (focus == JoinFocus::List || (focus == JoinFocus::Join && !m.join_typed));
        if (lit) {
            fill(r, rect(b), kLitFill);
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
    if (shown < kMpListShown) {
        text(r, x + 6.0f, mp_join_game(w, shown).y + 3.0f, "SEARCHING...", kDim);
    }
    text(r, x, 144.0f, "OR TYPE AN ADDRESS", kTitle);
    field_box(r, rect(mp_join_address()), m.address, focus == JoinFocus::Address, caret);
    // JOIN is lit with what it joins: the game lit, or the address being typed.
    const bool can_join = m.join_typed ? field_ok(m.address) : join_row_open(f, m.join_row);
    button(r, rect(mp_join_button(JoinFocus::Join)), "JOIN",
           can_join && (focus == JoinFocus::Join || focus == JoinFocus::List ||
                        focus == JoinFocus::Address),
           can_join); // greyed, never lit, with nothing to join
    button(r, rect(mp_join_button(JoinFocus::Refresh)), "REFRESH", focus == JoinFocus::Refresh,
           true);
    button(r, rect(mp_join_button(JoinFocus::Back)), "BACK", focus == JoinFocus::Back, true);
    if (!other_version.empty()) {
        centred(r, 0.0f, fw(w), 214.0f, other_version + ": switch in the launcher to join.", kDim);
    }
    hint(r, w, h, "UP/DOWN: GAME   TAB: ADDRESS   ENTER: JOIN   ESC: BACK");
}

void password_dialog(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    join_screen(r, m, w, h, false);
    const SDL_FRect b = dialog(r, w, h, 260.0f, 90.0f);
    centred(r, b.x, b.w, b.y + 8.0f, fit_text(m.dialog_host, 14) + "'S GAME HAS A PASSWORD",
            kTitle);
    field_box(r, rect(mp_password_field(w, h)), m.password, true, caret);
    button(r, rect(mp_dialog_button(w, h, MpPage::Password, 0)), "JOIN", m.dialog_button == 0,
           true);
    button(r, rect(mp_dialog_button(w, h, MpPage::Password, 1)), "BACK", m.dialog_button == 1,
           true);
}

void joining_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    join_screen(r, m, w, h, false);
    const SDL_FRect b = dialog(r, w, h, 260.0f, 64.0f);
    centred(r, b.x, b.w, b.y + 8.0f, "JOINING " + fit_text(m.dialog_host, 22) + "...", kTitle);
    centred(r, b.x, b.w, b.y + 22.0f, "Waiting for the host's answer.", kDim);
    button(r, rect(mp_dialog_button(w, h, MpPage::Joining, 0)), "CANCEL", true, true);
}

// Why it didn't work, over the screen it goes back to.
void notice_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    switch (m.notice_behind) {
    case MpScreen::Host:
        host_screen(r, m, w, h, false);
        break;
    case MpScreen::Menu:
        menu_screen(r, m, w, h);
        break;
    case MpScreen::Password:
    case MpScreen::Join:
    default:
        join_screen(r, m, w, h, false);
        break;
    }
    const SDL_FRect b = dialog(r, w, h, 340.0f, 84.0f);
    centred(r, b.x, b.w, b.y + 8.0f, fit_text(m.notice_title, 40), kBad);
    centred(r, b.x, b.w, b.y + 24.0f, fit_text(m.notice_why, 40), kText);
    if (!m.notice_advice.empty()) {
        centred(r, b.x, b.w, b.y + 36.0f, fit_text(m.notice_advice, 40), kDim);
    }
    button(r, rect(mp_dialog_button(w, h, MpPage::Notice, 0)), "OK", true, true);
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
        const bool lit = static_cast<int>(i) == m.lobby_row; // the host's powers' (PR 7)
        if (lit) {
            fill(r, {x, y, lw, 12.0f}, kRowLit);
            if (m.lobby_in_list) { // the keys are here
                frame(r, {x, y, lw, 12.0f}, kTitle);
            }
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
    const auto you = static_cast<std::size_t>(std::max(0, m.you));
    if (you < m.players.size()) {
        // Picked in the hangar, on your multiplayer save (owner, 2026-12-12; #338 PR 6b: until
        // then everyone flies the host's first fighter).
        text(r, x, 172.0f, "YOUR PLANE", kDim);
        text(r, x + 96.0f, 172.0f, std::string(plane_type(m.players[you].plane).name), kTitle);
    }
    const bool ready = all_ready(m.players);
    centred(r, px, pw, 172.0f,
            ready && m.countdown_s >= 0.0f
                ? "STARTING IN " + std::to_string(static_cast<int>(std::ceil(m.countdown_s)))
            : ready ? std::string("EVERYONE IS READY")
                    : std::string("WAITING FOR"),
            ready ? kGood : kWarn);
    if (!ready) {
        centred(r, px, pw, 184.0f, waiting_for(m.players, chars_in(pw - 8.0f)), kText);
    }
    // A player has no Start, Kick, Ban or Save; what can't be chosen now is greyed, and never lit
    // (Kick, Ban and Save until a pilot other than you is lit).
    LobbyView v;
    v.host = m.you == 0 && you < m.players.size() && m.players[you].host;
    v.ready = m.you_ready;
    v.all_ready = ready;
    v.pilot_new_save = m.lobby_pilot_new;
    if (m.lobby_row > 0 && static_cast<std::size_t>(m.lobby_row) < m.players.size()) {
        v.pilot = m.players[static_cast<std::size_t>(m.lobby_row)].colour;
    }
    constexpr const char* kLabels[kLobbyButtons] = {"READY", "HANGAR", "START", "KICK",
                                                    "BAN",   "SAVE",   "LEAVE"};
    for (int b = 0; b < kLobbyButtons; ++b) {
        if (!lobby_button_shown(b, v)) {
            continue;
        }
        const bool open = lobby_button_open(b, v);
        button(r, rect(mp_lobby_button(b)), kLabels[b],
               open && b == m.lobby_button && !m.lobby_in_list, open);
        if (b == kLobbyReady && m.you_ready) { // you're Ready: a tick on the button
            const MpBox box = mp_lobby_button(b);
            fill(r, {box.x + 4.0f, box.y + 4.0f, 3.0f, box.h - 8.0f}, kGood);
        }
    }
    const bool asking = m.lobby_says.find("PRESS AGAIN") != std::string::npos;
    centred(r, 0.0f, fw(w), 230.0f, m.lobby_says, asking ? kWarn : kDim);
    hint(r, w, h,
         m.lobby_in_list ? "UP/DOWN: PILOT   ENTER: TO THE BUTTONS"
         : v.host        ? "ARROWS OR MOUSE   UP: A PILOT   ESC: LEAVE"
                         : "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: LEAVE");
}

// --- Bots and the game rules (#361's mock-ups; design/bots_and_rules.md) ---

// The lobby as #361 has it: bots in the pilot list, a free seat between taken ones, and the
// settings panel's GAME RULES button over a summary of the rules changed. Today's lobby_screen
// stays as it is until step 2 wires this in.
void lobby_361(SDL_Renderer* r, const MpSample& m, int w, int h) {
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
    std::vector<LobbyPlayer> people; // the players, for READY and WAITING FOR
    for (std::size_t i = 0; i < places; ++i) {
        const float y = 63.0f + fw(i) * 13.0f;
        const bool lit = static_cast<int>(i) == m.lobby_row;
        if (lit) {
            fill(r, {x, y, lw, 12.0f}, kRowLit);
            if (m.lobby_in_list) { // the keys are here
                frame(r, {x, y, lw, 12.0f}, kTitle);
            }
        }
        if (i >= m.players.size() || m.players[i].empty) {
            // A free seat: the host lights it to fill it with a bot.
            text(r, x + 14.0f, y + 2.0f, "-", lit ? kTitle : kOff);
            continue;
        }
        const LobbyPlayer& p = m.players[i];
        if (!p.bot) {
            people.push_back(p);
        }
        swatch(r, x + 4.0f, y + 3.0f, p.colour);
        text(r, x + 14.0f, y + 2.0f, fit_text(p.name, 11), lit ? kTitle : kText);
        text(r, x + 104.0f, y + 2.0f, fit_text(short_plane_name(p.plane), 12), kText);
        // A bot's ping column says BOT (owner).
        text_right(r, x + 230.0f, y + 2.0f,
                   p.bot    ? std::string("BOT")
                   : p.host ? std::string("HOST")
                            : std::to_string(p.ping_ms),
                   !p.bot && p.ping_ms > 100 ? kWarn : kDim);
        text_right(r, x + lw - 4.0f, y + 2.0f, p.ready ? "READY" : "...", p.ready ? kGood : kDim);
    }

    // The connection's settings, then GAME RULES and what's changed in them.
    const float px = 298.0f;
    const float pw = fw(w) - px - 10.0f;
    fill(r, {px, 48.0f, pw, 148.0f}, kPanel);
    text(r, px + 6.0f, 52.0f, "SETTINGS", kTitle);
    float y = 64.0f;
    for (const SettingRow& row : lobby_rows(m.settings)) {
        if (row.label != "PLAYERS" && row.label != "PASSWORD" && row.label != "PING LIMIT") {
            continue; // the rest moved to GAME RULES
        }
        text(r, px + 6.0f, y, row.label, kDim);
        text_right(r, px + pw - 6.0f, y, row.value, kText);
        y += 10.0f;
    }
    button(r, {px + 6.0f, 96.0f, pw - 12.0f, 14.0f}, "GAME RULES", false, true);
    y = 116.0f;
    for (const SummaryLine& s : rules_summary(m.rules, 8, chars_in(pw - 12.0f))) {
        // A rule's name dim, as the settings' are; DEFAULT RULES and + N MORE plain.
        const bool note = s.label == "DEFAULT RULES" || s.label.starts_with("+ ");
        text(r, px + 6.0f, y, s.label, note ? kText : kDim);
        text_right(r, px + pw - 6.0f, y, s.value, s.red ? kBad : kText);
        y += 10.0f;
    }

    // Yours, and who it waits for.
    const auto you = static_cast<std::size_t>(std::max(0, m.you));
    if (you < m.players.size()) {
        text(r, x, 172.0f, "YOUR PLANE", kDim);
        text(r, x + 96.0f, 172.0f, std::string(plane_type(m.players[you].plane).name), kTitle);
    }
    // The countdown once everyone's Ready; no WAITING FOR line before (owner, 2026-12-14): the
    // READY column says who isn't.
    const bool ready = all_ready(people);
    if (ready) {
        text(r, x, 186.0f,
             m.countdown_s >= 0.0f
                 ? "STARTING IN " + std::to_string(static_cast<int>(std::ceil(m.countdown_s)))
                 : std::string("EVERYONE IS READY"),
             kGood);
    }

    LobbyView v;
    v.host = m.you == 0 && you < m.players.size() && m.players[you].host;
    v.ready = m.you_ready;
    v.all_ready = ready;
    v.pilot_new_save = m.lobby_pilot_new;
    // KICK, BAN and SAVE are greyed for a bot, or a free seat (owner).
    if (m.lobby_row > 0 && static_cast<std::size_t>(m.lobby_row) < m.players.size()) {
        const LobbyPlayer& lit = m.players[static_cast<std::size_t>(m.lobby_row)];
        if (!lit.bot && !lit.empty) {
            v.pilot = lit.colour;
        }
    }
    constexpr const char* kLabels[kLobbyButtons] = {"READY", "HANGAR", "START", "KICK",
                                                    "BAN",   "SAVE",   "LEAVE"};
    for (int b = 0; b < kLobbyButtons; ++b) {
        if (!lobby_button_shown(b, v)) {
            continue;
        }
        const bool open = lobby_button_open(b, v);
        button(r, rect(mp_lobby_button(b)), kLabels[b],
               open && b == m.lobby_button && !m.lobby_in_list, open);
        if (b == kLobbyReady && m.you_ready) {
            const MpBox box = mp_lobby_button(b);
            fill(r, {box.x + 4.0f, box.y + 4.0f, 3.0f, box.h - 8.0f}, kGood);
        }
    }
    const bool asking = m.lobby_says.find("PRESS AGAIN") != std::string::npos ||
                        m.lobby_says.find("RULES CHANGED") != std::string::npos;
    centred(r, 0.0f, fw(w), 230.0f, m.lobby_says, asking ? kWarn : kDim);
    hint(r, w, h,
         m.lobby_in_list ? "UP/DOWN: SEAT   ENTER: CHOOSE   ESC: TO THE BUTTONS"
         : v.host        ? "ARROWS OR MOUSE   UP: A SEAT   ESC: LEAVE"
                         : "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: LEAVE");
}

// Two buttons side by side, centred in a dialog at `y`.
void button_pair(SDL_Renderer* r, const SDL_FRect& d, float y, const char* a, float aw,
                 const char* b, float bw, int lit) {
    const float gap = 8.0f;
    const float left = d.x + std::floor((d.w - aw - gap - bw) * 0.5f);
    button(r, {left, y, aw, 16.0f}, a, lit == 0, true);
    button(r, {left + aw + gap, y, bw, 16.0f}, b, lit == 1, true);
}

// The host lit a free seat (owner, 2026-12-14: ADD A BOT?, and nothing more).
void fill_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    lobby_361(r, m, w, h);
    const SDL_FRect d = dialog(r, w, h, 200.0f, 56.0f);
    centred(r, d.x, d.w, d.y + 10.0f, "ADD A BOT?", kTitle);
    button_pair(r, d, d.y + 30.0f, "YES", 64.0f, "NO", 64.0f, m.fill_button);
}

// The bot's panel: its behaviour, skill and whose plane it copies (owner); a new one's ADD BOT or
// CANCEL, a reopened one's DONE or REMOVE.
void bot_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    lobby_361(r, m, w, h);
    const SDL_FRect d = dialog(r, w, h, 320.0f, 140.0f);
    centred(r, d.x, d.w, d.y + 8.0f, (m.bot_new ? "NEW BOT: " : "BOT: ") + m.bot_name, kTitle);
    const std::size_t copies = static_cast<std::size_t>(std::max(0, m.bot.copies));
    const LobbyPlayer* whose = copies < m.players.size() ? &m.players[copies] : nullptr;
    const std::string pilot = whose != nullptr ? whose->name : "?";
    const bool wing = flies_wing(m.bot.behaviour);
    // A wingman copies the player it flies with, so PLANE picks that player (owner).
    const std::string rows[3][2] = {
        {"BEHAVIOUR", bot_behaviour_name(m.bot.behaviour)},
        {"SKILL", bot_skill_name(m.bot.skill)},
        {wing ? "WINGS FOR" : "PLANE", wing ? pilot : pilot + "'S"},
    };
    for (int i = 0; i < 3; ++i) {
        const SDL_FRect b{d.x + 8.0f, d.y + 24.0f + fw(i) * 13.0f, d.w - 16.0f, 12.0f};
        const bool lit = i == m.bot_row;
        if (lit) {
            fill(r, b, kRowLit);
        }
        text(r, b.x + 4.0f, b.y + 2.0f, rows[i][0], lit ? kTitle : kText);
        text_right(r, b.x + b.w - 4.0f, b.y + 2.0f, "< " + rows[i][1] + " >", lit ? kTitle : kText);
    }
    if (whose != nullptr) {
        centred(r, d.x, d.w, d.y + 68.0f,
                fit_text("Flies a copy of " + pilot + "'s " + short_plane_name(whose->plane) + ".",
                         chars_in(d.w - 16.0f)),
                kDim);
    }
    const std::string said = m.bot_row == 0   ? bot_behaviour_hint(m.bot.behaviour)
                             : m.bot_row == 1 ? bot_skill_hint(m.bot.skill)
                             : m.bot_row == 2
                                 ? (wing ? "The player it flies with: it copies their "
                                           "plane and fits."
                                         : "The player whose plane and fits it copies.")
                                 : std::string();
    float y = d.y + 84.0f; // centred, as the line above it (owner, 2026-12-14)
    for (const std::string& line : wrap(said, chars_in(d.w - 20.0f))) {
        centred(r, d.x, d.w, y, line, kDim);
        y += 10.0f;
    }
    if (m.bot_new) {
        button_pair(r, d, d.y + 114.0f, "ADD BOT", 72.0f, "CANCEL", 64.0f, m.bot_row - 3);
    } else {
        button_pair(r, d, d.y + 114.0f, "DONE", 64.0f, "REMOVE", 72.0f, m.bot_row - 3);
    }
}

// --- The host's powers (#338 PR 7; design/multiplayer.md, The host's powers) ---

// A list's row: the pilot, the IP and its note.
void list_row(SDL_Renderer* r, const MpBox& b, const ListRow& row, bool lit) {
    if (lit) {
        fill(r, rect(b), kRowLit);
    }
    const SDL_Color c = row.off ? kOff : lit ? kTitle : kText;
    text(r, b.x + 6.0f, b.y + 2.0f, row.pilot.empty() ? "-" : fit_text(row.pilot, 12), c);
    text(r, b.x + 112.0f, b.y + 2.0f, fit_text(row.ip, 15), row.off ? kOff : kDim);
    text_right(r, b.x + b.w - 6.0f, b.y + 2.0f, row.note,
               row.off                ? kOff
               : row.note == "BANNED" ? kBad
                                      : kDim);
}

// SAVE's or ADD PILOT's list, over the screen it came from: a row to pick, or CANCEL.
void pick_dialog(SDL_Renderer* r, const MpSample& m, int w, int h, const std::string& none) {
    const MpBox cancel = mp_pick_row(w, h, kPicksShown);
    const MpBox first = mp_pick_row(w, h, 0);
    const SDL_FRect d = dialog(r, w, h, 300.0f, 24.0f + fw(kPicksShown) * 13.0f + 30.0f);
    centred(r, d.x, d.w, d.y + 8.0f, fit_text(m.pick_title, 34), kTitle);
    for (int i = 0; i < kPicksShown; ++i) {
        const auto at = static_cast<std::size_t>(m.pick_top + i);
        if (at < m.picks.size()) {
            list_row(r, mp_pick_row(w, h, i), m.picks[at],
                     static_cast<int>(at) == m.pick_row && !m.picks[at].off);
        }
    }
    if (m.picks.empty()) {
        centred(r, d.x, d.w, first.y + 2.0f, none, kDim);
    }
    button(r, rect(cancel), "CANCEL", m.pick_row >= static_cast<int>(m.picks.size()), true);
}

void give_save_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    lobby_screen(r, m, w, h);
    pick_dialog(r, m, w, h, "NO OTHER SAVES KEPT HERE");
}

void ip_list_screen(SDL_Renderer* r, const MpSample& m, int w, int h) {
    const bool white = m.settings.whitelist;
    backdrop(r, w, "IP LIST",
             white ? "WHITELIST: ONLY THESE CAN JOIN, AND YOU" : "BLACKLIST: THE BANNED STAY OUT");
    const float x = 24.0f;
    const float lw = fw(w) - 48.0f;
    fill(r, {x, 50.0f, lw, 14.0f + fw(kIpRowsShown) * 13.0f}, kPanel);
    text(r, x + 6.0f, 52.0f, "PILOT", kDim);
    text(r, x + 112.0f, 52.0f, "IP", kDim);
    for (int i = 0; i < kIpRowsShown; ++i) {
        const auto at = static_cast<std::size_t>(m.ip_top + i);
        if (at < m.ip_rows.size()) {
            list_row(r, mp_ip_row(w, i), m.ip_rows[at],
                     static_cast<int>(at) == m.ip_row && m.ip_button < 0);
        }
    }
    if (m.ip_rows.empty()) {
        centred(r, x, lw, mp_ip_row(w, 0).y + 2.0f,
                white ? "NOBODY LISTED: ONLY YOU CAN JOIN" : "NOBODY BANNED", kDim);
    } else if (static_cast<std::size_t>(m.ip_top + kIpRowsShown) < m.ip_rows.size()) {
        text_right(r, x + lw - 6.0f, 52.0f, "MORE BELOW", kDim);
    }
    constexpr const char* kLabels[kIpButtons] = {"REMOVE", "ADD IP", "ADD PILOT", "BACK"};
    for (int b = 0; b < kIpButtons; ++b) {
        const bool open = b != kIpRemove || !m.ip_rows.empty(); // greyed, never lit, if empty
        button(r, rect(mp_ip_button(b)), kLabels[b], open && b == m.ip_button, open);
    }
    const std::string says =
        m.ip_button == kIpRemove  ? (white ? "Take that IP off the list." : "Lift that ban.")
        : m.ip_button == kIpAdd   ? "Type an IP: four numbers, as 192.168.0.5."
        : m.ip_button == kIpPilot ? (white ? "A pilot who has played here: their last IP."
                                           : "A pilot who has played here: their key and IP.")
        : m.ip_button == kIpBack  ? "Back to Host setup."
        : white                   ? "Left and Right on Host setup switch to the blacklist."
                                  : "Bans hold in both modes. A ban keeps out a key or an IP.";
    centred(r, 0.0f, fw(w), 212.0f, says, kDim);
    hint(r, w, h, "UP/DOWN: ENTRY   LEFT/RIGHT: BUTTON   ESC: BACK");
}

void ip_add_dialog(SDL_Renderer* r, const MpSample& m, int w, int h, bool caret) {
    ip_list_screen(r, m, w, h);
    const SDL_FRect b = dialog(r, w, h, 260.0f, 90.0f);
    centred(r, b.x, b.w, b.y + 8.0f, m.settings.whitelist ? "LET AN IP IN" : "BAN AN IP", kTitle);
    field_box(r, rect(mp_ip_add_field(w, h)), m.ip_typed, true, caret);
    const bool ok = ip_ok(m.ip_typed.text); // greyed, never lit, until it's an IP
    button(r, rect(mp_dialog_button(w, h, MpPage::IpAdd, 0)), "OK", ok && m.ip_add_button == 0, ok);
    button(r, rect(mp_dialog_button(w, h, MpPage::IpAdd, 1)), "BACK", m.ip_add_button == 1, true);
}

void ip_pilots_dialog(SDL_Renderer* r, const MpSample& m, int w, int h) {
    ip_list_screen(r, m, w, h);
    pick_dialog(r, m, w, h, "NOBODY HAS PLAYED HERE YET");
}

// A panel centred over the battle, the battle shaded behind it unless `shade` is false (the
// scoreboard, which the owner wants as see-through as the end screen; 2026-12-14, #361).
SDL_FRect over(SDL_Renderer* r, int w, int h, float pw, float ph, float top, bool shade = true) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (shade) {
        fill(r, {0.0f, 0.0f, fw(w), fw(h)}, kShade);
    }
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
        if (!s.bot) { // a bot banks nothing: its points are blank (#361, owner)
            text_right(r, x + 360.0f, y, grouped(fw(s.sortie), 1), c);
            text_right(r, x + 416.0f, y, grouped(fw(s.banked), 1), c);
        }
        if (ping) {
            text_right(r, x + 452.0f, y,
                       s.bot    ? std::string("BOT")
                       : s.host ? std::string("HOST")
                                : std::to_string(s.ping_ms),
                       !s.bot && s.ping_ms > 100 ? kWarn : kDim);
        }
    }
}

void scoreboard(SDL_Renderer* r, const MpSample& m, int w, int h) {
    const float ph = 54.0f + fw(m.scores.size()) * 13.0f;
    const SDL_FRect p = over(r, w, h, 468.0f, ph, 30.0f, false); // no shade, as the end screen
    centred(r, p.x, p.w, p.y + 6.0f,
            std::string(mp_mode_name(m.settings.mode)) + " - WAVE " + std::to_string(m.wave),
            kTitle);
    score_table(r, m, p.x + 6.0f, p.y + 22.0f, true);
    centred(r, p.x, p.w, p.y + p.h - 12.0f, prompt("HOLD TAB"), kDim);
}

// PLAYERS (the host's pause menu, #338 PR 7): each pilot and their ping, KICK or BAN the lit one.
void players_panel(SDL_Renderer* r, const MpSample& m, int w, int /*h*/) {
    const auto rows = static_cast<int>(m.scores.size());
    const MpBox p = mp_players_panel(w, rows);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    // No shade over the battle, as the end screen (owner, 2026-12-14, #361); a line taller only
    // while it says something (KICK X? PRESS AGAIN).
    SDL_FRect panel = rect(p);
    if (!m.players_says.empty()) {
        panel.h += 12.0f;
    }
    fill(r, panel, kPanelFill);
    centred(r, p.x, p.w, p.y + 6.0f, "PLAYERS", kTitle);
    text(r, p.x + 22.0f, p.y + 20.0f, "PILOT", kDim);
    text_right(r, p.x + p.w - 14.0f, p.y + 20.0f, "PING", kDim);
    for (int i = 0; i < rows; ++i) {
        const ScoreRow& s = m.scores[static_cast<std::size_t>(i)];
        const MpBox b = mp_players_row(w, rows, i);
        const bool lit = i == m.players_row;
        if (lit) {
            fill(r, rect(b), kRowLit);
            if (m.players_button < 0) {
                frame(r, rect(b), kTitle);
            }
        }
        swatch(r, b.x + 4.0f, b.y + 3.0f, s.colour);
        text(r, b.x + 14.0f, b.y + 2.0f, fit_text(s.name, 16), lit ? kTitle : kText);
        text_right(r, b.x + b.w - 6.0f, b.y + 2.0f,
                   s.bot    ? std::string("BOT")
                   : s.host ? std::string("HOST")
                            : std::to_string(s.ping_ms),
                   !s.bot && s.ping_ms > 100 ? kWarn : kDim);
    }
    // KICK and BAN act on the lit pilot, never you, nor a bot (bots are the lobby's, #361):
    // greyed, and never lit, otherwise.
    const bool other = m.players_row >= 0 && m.players_row < rows &&
                       !m.scores[static_cast<std::size_t>(m.players_row)].host &&
                       !m.scores[static_cast<std::size_t>(m.players_row)].bot;
    constexpr const char* kLabels[kPlayersButtons] = {"KICK", "BAN", "BACK"};
    float under = p.y + p.h;
    for (int b = 0; b < kPlayersButtons; ++b) {
        const bool open = b == kPlayersBack || other;
        const MpBox box = mp_players_button(w, rows, b);
        button(r, rect(box), kLabels[b], open && b == m.players_button, open);
        under = box.y + box.h + 4.0f;
    }
    const bool asking = m.players_says.find("PRESS AGAIN") != std::string::npos;
    centred(r, p.x, p.w, under, m.players_says, asking ? kWarn : kDim);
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
    const auto rows = static_cast<int>(m.scores.size());
    const MpBox at = mp_summary_panel(w, rows);
    const SDL_FRect p = over(r, w, h, at.w, at.h, at.y);
    centred(r, p.x, p.w, p.y + 6.0f, "GAME OVER", kBad);
    centred(r, p.x, p.w, p.y + 18.0f,
            "SQUADRON KILLED IN ACTION - WAVE " + std::to_string(m.wave) + " REACHED", kText);
    score_table(r, m, p.x + 6.0f, p.y + 34.0f, false);
    button(r, rect(mp_summary_button(w, rows)), "BACK TO LOBBY", true, true);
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
        host_screen(r, m, view_w, view_h, caret);
        break;
    case MpScreen::Join:
        join_screen(r, m, view_w, view_h, caret);
        break;
    case MpScreen::Password:
        password_dialog(r, m, view_w, view_h, caret);
        break;
    case MpScreen::Joining:
        joining_dialog(r, m, view_w, view_h);
        break;
    case MpScreen::Refused:
        notice_dialog(r, m, view_w, view_h);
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
    case MpScreen::GiveSave:
        give_save_dialog(r, m, view_w, view_h);
        break;
    case MpScreen::IpList:
        ip_list_screen(r, m, view_w, view_h);
        break;
    case MpScreen::IpAdd:
        ip_add_dialog(r, m, view_w, view_h, caret);
        break;
    case MpScreen::IpPilots:
        ip_pilots_dialog(r, m, view_w, view_h);
        break;
    case MpScreen::Players:
    case MpScreen::PlayersBots:
        players_panel(r, m, view_w, view_h);
        break;
    case MpScreen::Rules:
    case MpScreen::RulesMid:
    case MpScreen::RulesEnd:
    case MpScreen::RulesGuest: {
        lobby_361(r, m, view_w, view_h); // it opens over the lobby, as the slot's over its hangar
        RulesContext ctx;
        ctx.read_only = m.rules_read_only;
        draw_rules_page(r, ctx, m.rules, m.rules_page,
                        m.players.empty() ? "?" : fit_text(m.players.front().name, 16), view_w,
                        view_h);
        break;
    }
    case MpScreen::LobbyBots:
    case MpScreen::LobbyRuled:
        lobby_361(r, m, view_w, view_h);
        break;
    case MpScreen::BotFill:
        fill_dialog(r, m, view_w, view_h);
        break;
    case MpScreen::BotPanel:
    case MpScreen::BotEdit:
        bot_dialog(r, m, view_w, view_h);
        break;
    case MpScreen::ScoreboardBots:
        scoreboard(r, m, view_w, view_h);
        break;
    }
}

} // namespace wof::game
