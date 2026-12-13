#include "core/mp_front.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/planes.hpp"
#include "core/slots.hpp"

namespace wof {

namespace {

constexpr float kGlyphPx = 8.0f; // the font's character width (game/ui_draw.hpp, kGlyph)

int wrap(int v, int n) noexcept {
    return ((v % n) + n) % n;
}

// The next row from `row` by `dir`, round and round, past the ones `open` refuses; `row` itself
// if there's none.
template <typename Open> int step_rows(int row, int dir, int rows, Open open) {
    for (int k = 1; k <= rows; ++k) {
        const int r = wrap(row + dir * k, rows);
        if (open(r)) {
            return r;
        }
    }
    return row;
}

// --- Host setup ---

bool typed_row(int row) noexcept {
    return row == kHostPassword || row == kHostPort;
}

// A setting stepped on (`dir` 1) or back (-1); whether it changed.
bool change_setting(LobbySettings& s, int row, int dir) {
    const LobbySettings was = s;
    switch (row) {
    case kHostEnemy: {
        int at = 0;
        for (std::size_t i = 0; i < kRosterNations.size(); ++i) {
            at = kRosterNations[i] == s.enemy ? static_cast<int>(i) : at;
        }
        s.enemy = kRosterNations[static_cast<std::size_t>(
            wrap(at + dir, static_cast<int>(kRosterNations.size())))];
        break;
    }
    case kHostPlayers:
        s.max_players = std::clamp(s.max_players + dir, 1, kMpMostPlayers);
        break;
    case kHostFriendlyFire:
        s.friendly_fire = !s.friendly_fire;
        break;
    case kHostTeamkill:
        s.teamkill_penalty = !s.teamkill_penalty;
        break;
    case kHostEnemyAim:
        s.enemy_height_rule = static_cast<HeightRule>(
            wrap(static_cast<int>(s.enemy_height_rule) + dir, kHeightRules));
        break;
    case kHostCollisions:
        s.enemy_collisions = !s.enemy_collisions;
        break;
    case kHostPort:
        s.port = std::clamp(s.port + dir, 1, 65535);
        break;
    default:
        break; // the mode (Co-op Escalation only, for now), and the rows that are typed
    }
    return s.max_players != was.max_players || s.enemy != was.enemy ||
           s.friendly_fire != was.friendly_fire || s.teamkill_penalty != was.teamkill_penalty ||
           s.enemy_height_rule != was.enemy_height_rule ||
           s.enemy_collisions != was.enemy_collisions || s.port != was.port;
}

MpAction host_select(MpFront& f) {
    if (f.host_row == kHostOpen) {
        return host_row_open(f, kHostOpen) ? MpAction::OpenLobby : MpAction::None;
    }
    if (f.host_row == kHostBack) {
        mp_to_menu(f);
        return MpAction::None;
    }
    return !typed_row(f.host_row) && change_setting(f.settings, f.host_row, 1) ? MpAction::HostSaved
                                                                               : MpAction::None;
}

// --- Join ---

int first_open_game(const MpFront& f, int from, int dir) {
    for (int i = from; i >= 0 && i < static_cast<int>(f.lan.size()); i += dir) {
        if (join_row_open(f, i)) {
            return i;
        }
    }
    return -1;
}

void show_lit(MpFront& f) noexcept {
    if (f.join_row < f.join_top) {
        f.join_top = f.join_row;
    } else if (f.join_row >= f.join_top + kMpListShown) {
        f.join_top = f.join_row - kMpListShown + 1;
    }
    f.join_top =
        std::clamp(f.join_top, 0, std::max(0, static_cast<int>(f.lan.size()) - kMpListShown));
}

MpAction join_game(MpFront& f, int i) {
    if (!join_row_open(f, i)) {
        return MpAction::None;
    }
    const LanGame& g = f.lan[static_cast<std::size_t>(i)];
    f.password.text.clear();
    if (g.locked) { // its password first
        f.joining = g.address;
        f.joining_host = g.host;
        f.dialog_button = 0;
        f.page = MpPage::Password;
        return MpAction::None;
    }
    mp_joining(f, g.address, g.host);
    return MpAction::Join;
}

MpAction join_typed(MpFront& f) {
    if (!field_ok(f.address)) {
        return MpAction::None;
    }
    f.password.text.clear();
    mp_joining(f, f.address.text, "");
    return MpAction::Join;
}

MpAction join_select(MpFront& f) {
    switch (f.join_focus) {
    case JoinFocus::List:
        return join_game(f, f.join_row);
    case JoinFocus::Address:
        return join_typed(f);
    case JoinFocus::Join:
        return f.join_typed ? join_typed(f) : join_game(f, f.join_row);
    case JoinFocus::Refresh:
        return MpAction::Refresh;
    case JoinFocus::Back:
        mp_to_menu(f);
        return MpAction::None;
    }
    return MpAction::None;
}

void join_move(MpFront& f, MenuInput in) {
    const bool any = first_open_game(f, 0, 1) >= 0;
    switch (f.join_focus) {
    case JoinFocus::List:
        if (in == MenuInput::Up || in == MenuInput::Down) {
            const int dir = in == MenuInput::Up ? -1 : 1;
            const int next = first_open_game(f, f.join_row + dir, dir);
            if (next >= 0) {
                f.join_row = next;
            } else if (dir > 0) {
                f.join_focus = JoinFocus::Address;
            }
        }
        f.join_typed = f.join_focus == JoinFocus::Address;
        break;
    case JoinFocus::Address:
        if (in == MenuInput::Up && any) {
            f.join_focus = JoinFocus::List;
            f.join_typed = false;
            if (!join_row_open(f, f.join_row)) {
                f.join_row = first_open_game(f, 0, 1);
            }
        } else if (in == MenuInput::Down) {
            // JOIN greyed (nothing typed) is passed by, to REFRESH.
            f.join_focus = join_can_join(f) ? JoinFocus::Join : JoinFocus::Refresh;
        }
        break;
    case JoinFocus::Join:
    case JoinFocus::Refresh:
    case JoinFocus::Back: {
        const int b = static_cast<int>(f.join_focus) - static_cast<int>(JoinFocus::Join);
        if (in == MenuInput::Up) {
            f.join_focus = JoinFocus::Address;
            f.join_typed = true;
        } else if (in == MenuInput::Left || in == MenuInput::Right) {
            const int lowest = join_can_join(f) ? 0 : 1; // past a greyed JOIN
            const int to = std::clamp(b + (in == MenuInput::Left ? -1 : 1), lowest, 2);
            f.join_focus = static_cast<JoinFocus>(static_cast<int>(JoinFocus::Join) + to);
        }
        break;
    }
    }
    show_lit(f);
}

// --- The lobby ---

MpAction lobby_select(MpFront& f, const LobbyView& v) {
    if (!lobby_button_open(f.lobby_button, v)) {
        return MpAction::None;
    }
    switch (f.lobby_button) {
    case kLobbyReady:
        return MpAction::Ready;
    case kLobbyHangar:
        return MpAction::Hangar;
    case kLobbyStart:
        return MpAction::Start;
    case kLobbyLeave:
        return MpAction::Leave;
    default:
        return MpAction::None; // Kick and Ban: the host's powers (PR 7)
    }
}

// --- The name ---

MpAction name_ok(MpFront& f) {
    if (!field_ok(f.name)) {
        return MpAction::None;
    }
    f.pilot = f.name.text;
    f.first_name = false;
    f.page = MpPage::Menu;
    return MpAction::NameSaved;
}

MpAction name_back(MpFront& f) {
    f.name.text = f.pilot;
    if (f.first_name) {
        return MpAction::Title;
    }
    f.page = MpPage::Menu;
    return MpAction::None;
}

MpAction menu_select(MpFront& f) {
    switch (f.menu_row) {
    case kMpMenuHost:
        f.page = MpPage::Host;
        f.host_row = kHostEnemy;
        return MpAction::None;
    case kMpMenuJoin:
        mp_to_join(f);
        return MpAction::Refresh;
    case kMpMenuPilot:
        f.page = MpPage::Name;
        f.first_name = false;
        f.name.text = f.pilot;
        f.name_button = 0;
        return MpAction::None;
    case kMpMenuOptions:
        return MpAction::Options;
    case kMpMenuBack:
        return MpAction::Title;
    default:
        return MpAction::None;
    }
}

} // namespace

bool lobby_button_shown(int b, const LobbyView& v) noexcept {
    if (b == kLobbyStart || b == kLobbyKick || b == kLobbyBan) {
        return v.host;
    }
    return b >= 0 && b < kLobbyButtons;
}

bool lobby_button_open(int b, const LobbyView& v) noexcept {
    if (!lobby_button_shown(b, v)) {
        return false;
    }
    switch (b) {
    case kLobbyHangar:
        return kMpHangarOpen;
    case kLobbyStart:
        return v.all_ready;
    case kLobbyKick:
    case kLobbyBan:
        return kMpHostPowers;
    default:
        return true;
    }
}

bool host_row_open(const MpFront& f, int row) noexcept {
    switch (row) {
    case kHostIpList:
    case kHostPingLimit:
        return kMpHostPowers;
    case kHostOpen:
        return f.settings.port >= 1 && f.settings.port <= 65535;
    default:
        return row >= 0 && row < kHostRows;
    }
}

bool join_row_open(const MpFront& f, int i) noexcept {
    return i >= 0 && static_cast<std::size_t>(i) < f.lan.size() &&
           f.lan[static_cast<std::size_t>(i)].version == f.version;
}

bool join_can_join(const MpFront& f) noexcept {
    return f.join_typed ? field_ok(f.address) : join_row_open(f, f.join_row);
}

void mp_open(MpFront& f, bool have_name) {
    f.first_name = !have_name;
    f.name.text = f.pilot;
    f.name_button = 0;
    f.page = have_name ? MpPage::Menu : MpPage::Name;
    f.menu_row = kMpMenuHost;
}

void mp_to_menu(MpFront& f) noexcept {
    f.page = MpPage::Menu;
}

void mp_to_join(MpFront& f) noexcept {
    f.page = MpPage::Join;
    f.lan.clear();
    f.join_row = 0;
    f.join_top = 0;
    // On the address while the list is empty (Enter joins the one remembered); the first game
    // found takes the focus, unless you've done something here first.
    f.join_focus = JoinFocus::Address;
    f.join_typed = true;
    f.join_touched = false;
}

void mp_to_lobby(MpFront& f) noexcept {
    f.page = MpPage::Lobby;
    f.lobby_button = kLobbyReady;
}

void mp_joining(MpFront& f, std::string address, std::string host) {
    f.page = MpPage::Joining;
    f.joining = std::move(address);
    f.joining_host = std::move(host);
}

void mp_notice(MpFront& f, std::string title, std::string why, std::string advice, MpPage back) {
    f.page = MpPage::Notice;
    f.notice_title = std::move(title);
    f.notice_why = std::move(why);
    f.notice_advice = std::move(advice);
    f.notice_back = back;
}

void mp_found(MpFront& f, std::vector<LanGame> games) {
    const std::string lit = f.join_row >= 0 && static_cast<std::size_t>(f.join_row) < f.lan.size()
                                ? f.lan[static_cast<std::size_t>(f.join_row)].address
                                : std::string();
    f.lan = std::move(games);
    f.join_row = -1;
    for (std::size_t i = 0; i < f.lan.size(); ++i) {
        if (!lit.empty() && f.lan[i].address == lit && join_row_open(f, static_cast<int>(i))) {
            f.join_row = static_cast<int>(i);
        }
    }
    if (f.join_row < 0) {
        f.join_row = std::max(0, first_open_game(f, 0, 1));
    }
    const bool any = first_open_game(f, 0, 1) >= 0;
    if (!f.join_touched && any && f.join_focus == JoinFocus::Address) {
        f.join_focus = JoinFocus::List; // the first game found, lit
        f.join_typed = false;
    } else if (f.join_focus == JoinFocus::List && !any) {
        f.join_focus = JoinFocus::Address; // nothing left to light in the list
        f.join_typed = true;
    } else if (f.join_focus == JoinFocus::Join && !join_can_join(f)) {
        f.join_focus = JoinFocus::Refresh; // what JOIN would join has gone: it's greyed
    }
    show_lit(f);
}

void mp_settle(MpFront& f, const LobbyView& lobby) noexcept {
    if (!lobby_button_open(f.lobby_button, lobby)) {
        f.lobby_button = kLobbyReady;
    }
}

std::string lobby_hint(const MpFront& f, const LobbyView& lobby) {
    switch (f.lobby_button) {
    case kLobbyReady:
        return lobby.ready ? "You're Ready. Press again if you're not."
                           : "Ready: the countdown starts when everyone is.";
    case kLobbyHangar:
        return "Your plane, its fits and its paint, on your save here.";
    case kLobbyStart:
        return "Start now, without the countdown.";
    case kLobbyLeave:
        return lobby.host ? "Close the game: everyone leaves it." : "Leave the game.";
    default:
        return "";
    }
}

MpAction mp_input(MpFront& f, MenuInput in, const LobbyView& lobby) {
    switch (f.page) {
    case MpPage::Name:
        if (in == MenuInput::Select) {
            return f.name_button == 1 ? name_back(f) : name_ok(f);
        }
        if (in == MenuInput::Back) {
            return name_back(f);
        }
        return MpAction::None;
    case MpPage::Menu:
        if (in == MenuInput::Up || in == MenuInput::Down) {
            f.menu_row = wrap(f.menu_row + (in == MenuInput::Up ? -1 : 1), kMpMenuRows);
        } else if (in == MenuInput::Select) {
            return menu_select(f);
        } else if (in == MenuInput::Back) {
            return MpAction::Title;
        }
        return MpAction::None;
    case MpPage::Host:
        if (in == MenuInput::Up || in == MenuInput::Down) {
            f.host_row = step_rows(f.host_row, in == MenuInput::Up ? -1 : 1, kHostRows,
                                   [&f](int r) { return host_row_open(f, r); });
        } else if (in == MenuInput::Left || in == MenuInput::Right) {
            const int dir = in == MenuInput::Left ? -1 : 1;
            if (f.host_row == kHostOpen || f.host_row == kHostBack) {
                const int to = std::clamp(f.host_row + dir, static_cast<int>(kHostOpen),
                                          static_cast<int>(kHostBack));
                f.host_row = host_row_open(f, to) ? to : f.host_row;
            } else if (change_setting(f.settings, f.host_row, dir)) {
                return MpAction::HostSaved;
            }
        } else if (in == MenuInput::Select) {
            return host_select(f);
        } else if (in == MenuInput::Back) {
            mp_to_menu(f);
        }
        return MpAction::None;
    case MpPage::Join:
        f.join_touched = true;
        if (in == MenuInput::Select) {
            return join_select(f);
        }
        if (in == MenuInput::Back) {
            mp_to_menu(f);
            return MpAction::None;
        }
        join_move(f, in);
        return MpAction::None;
    case MpPage::Password:
        if (in == MenuInput::Left || in == MenuInput::Right) {
            f.dialog_button = in == MenuInput::Left ? 0 : 1;
        } else if (in == MenuInput::Select && f.dialog_button == 0) {
            mp_joining(f, f.joining, f.joining_host);
            return MpAction::Join;
        } else if (in == MenuInput::Select || in == MenuInput::Back) {
            f.page = MpPage::Join;
        }
        return MpAction::None;
    case MpPage::Joining:
        if (in == MenuInput::Select || in == MenuInput::Back) {
            f.page = MpPage::Join;
            return MpAction::CancelJoin;
        }
        return MpAction::None;
    case MpPage::Notice:
        if (in == MenuInput::Select || in == MenuInput::Back) {
            f.page = f.notice_back;
        }
        return MpAction::None;
    case MpPage::Lobby:
        if (in == MenuInput::Select) {
            return lobby_select(f, lobby);
        }
        if (in == MenuInput::Back) {
            return MpAction::Leave;
        }
        if (in == MenuInput::Left || in == MenuInput::Right || in == MenuInput::Up ||
            in == MenuInput::Down) {
            const int dir = in == MenuInput::Left || in == MenuInput::Up ? -1 : 1;
            f.lobby_button = step_rows(f.lobby_button, dir, kLobbyButtons,
                                       [&lobby](int b) { return lobby_button_open(b, lobby); });
        }
        return MpAction::None;
    }
    return MpAction::None;
}

void mp_tab(MpFront& f) noexcept {
    if (f.page != MpPage::Join) {
        return;
    }
    f.join_touched = true;
    if (f.join_focus == JoinFocus::Address) {
        if (first_open_game(f, 0, 1) >= 0) {
            f.join_focus = JoinFocus::List;
            f.join_typed = false;
            if (!join_row_open(f, f.join_row)) {
                f.join_row = first_open_game(f, 0, 1);
            }
        }
    } else {
        f.join_focus = JoinFocus::Address;
        f.join_typed = true;
    }
    show_lit(f);
}

MpAction mp_type(MpFront& f, std::string_view text) {
    switch (f.page) {
    case MpPage::Name:
        field_type(f.name, text);
        break;
    case MpPage::Password:
        field_type(f.password, text);
        break;
    case MpPage::Join:
        if (f.join_focus == JoinFocus::Address && field_type(f.address, text)) {
            f.join_typed = true;
            f.join_touched = true;
        }
        break;
    case MpPage::Host:
        if (f.host_row == kHostPassword) {
            TextField p{FieldKind::Password, f.settings.password};
            if (field_type(p, text)) {
                f.settings.password = p.text;
                return MpAction::HostSaved;
            }
        } else if (f.host_row == kHostPort) {
            bool any = false;
            for (const char c : text) {
                const int next = f.settings.port * 10 + (c - '0');
                if (c >= '0' && c <= '9' && next <= 65535) {
                    f.settings.port = next;
                    any = true;
                }
            }
            if (any) {
                return MpAction::HostSaved;
            }
        }
        break;
    default:
        break;
    }
    return MpAction::None;
}

MpAction mp_backspace(MpFront& f) {
    switch (f.page) {
    case MpPage::Name:
        field_backspace(f.name);
        break;
    case MpPage::Password:
        field_backspace(f.password);
        break;
    case MpPage::Join:
        if (f.join_focus == JoinFocus::Address) {
            field_backspace(f.address);
            f.join_typed = true;
            f.join_touched = true;
        }
        break;
    case MpPage::Host:
        if (f.host_row == kHostPassword && !f.settings.password.empty()) {
            f.settings.password.pop_back();
            return MpAction::HostSaved;
        }
        if (f.host_row == kHostPort && f.settings.port > 0) {
            f.settings.port /= 10; // 0 while it's being typed: OPEN LOBBY waits for a port
            return MpAction::HostSaved;
        }
        break;
    default:
        break;
    }
    return MpAction::None;
}

bool mp_typing(const MpFront& f) noexcept {
    switch (f.page) {
    case MpPage::Name:
    case MpPage::Password:
        return true;
    case MpPage::Join:
        return f.join_focus == JoinFocus::Address;
    case MpPage::Host:
        return typed_row(f.host_row);
    default:
        return false;
    }
}

const TextField* mp_field(const MpFront& f) noexcept {
    switch (f.page) {
    case MpPage::Name:
        return &f.name;
    case MpPage::Password:
        return &f.password;
    case MpPage::Join:
        return f.join_focus == JoinFocus::Address ? &f.address : nullptr;
    default:
        return nullptr;
    }
}

MpScreen screen_of(MpPage p) noexcept {
    switch (p) {
    case MpPage::Name:
        return MpScreen::Name;
    case MpPage::Menu:
        return MpScreen::Menu;
    case MpPage::Host:
        return MpScreen::Host;
    case MpPage::Join:
        return MpScreen::Join;
    case MpPage::Password:
        return MpScreen::Password;
    case MpPage::Joining:
        return MpScreen::Joining;
    case MpPage::Notice:
        return MpScreen::Refused;
    case MpPage::Lobby:
        return MpScreen::Lobby;
    }
    return MpScreen::Menu;
}

MpSample front_sample(const MpFront& f, const Lobby* lobby, int you) {
    MpSample m;
    m.version = f.version;
    m.name = f.name;
    m.name_button = f.name_button;
    m.address = f.address;
    m.password = f.password;
    m.menu_row = f.menu_row;
    m.settings = f.settings;
    m.host_row = f.host_row;
    m.lan_address.clear();
    m.lan = f.lan;
    m.join_row = f.join_row;
    m.join_top = f.join_top;
    m.join_focus = static_cast<int>(f.join_focus);
    m.join_typed = f.join_typed;
    m.joining = f.joining;
    m.dialog_host = f.joining_host.empty() ? f.joining : f.joining_host;
    m.dialog_button = f.dialog_button;
    m.notice_behind = screen_of(f.notice_back);
    m.notice_title = f.notice_title;
    m.notice_why = f.notice_why;
    m.notice_advice = f.notice_advice;
    m.players.clear();
    m.scores.clear();
    m.report.clear();
    m.sos_report.clear();
    m.lobby_row = -1;
    m.lobby_button = f.lobby_button;
    m.you = 0;
    m.you_ready = false;
    m.lobby_says.clear();
    if (lobby != nullptr && f.page == MpPage::Lobby) {
        m.settings = lobby->settings;
        m.players = lobby_players(*lobby);
        m.countdown_s = lobby->countdown_s;
        for (std::size_t i = 0; i < m.players.size(); ++i) {
            m.you = m.players[i].colour == you ? static_cast<int>(i) : m.you;
        }
        const bool ready = you >= 0 && static_cast<std::size_t>(you) < lobby->seats.size() &&
                           lobby->seats[static_cast<std::size_t>(you)].ready;
        m.you_ready = ready;
        m.lobby_says = lobby_hint(f, LobbyView{you == 0, ready, lobby_all_ready(*lobby)});
    }
    return m;
}

// --- Where things are ---

MpBox mp_menu_row(int view_w, int row) noexcept {
    constexpr float kW = 160.0f;
    return {std::floor((static_cast<float>(view_w) - kW) * 0.5f),
            84.0f + static_cast<float>(row) * 16.0f, kW, 14.0f};
}

MpBox mp_name_field(int view_w) noexcept {
    const float w = static_cast<float>(kSlotNameMax) * kGlyphPx + 10.0f;
    return {std::floor((static_cast<float>(view_w) - w) * 0.5f), 98.0f, w, 16.0f};
}

MpBox mp_name_button(int view_w, int b) noexcept {
    const float x = std::floor(static_cast<float>(view_w) * 0.5f);
    return {b == 0 ? x - 70.0f : x + 6.0f, 150.0f, 64.0f, 16.0f};
}

MpBox mp_host_row(int row) noexcept {
    if (row == kHostOpen) {
        return {16.0f, 194.0f, 120.0f, 16.0f};
    }
    if (row == kHostBack) {
        return {144.0f, 194.0f, 64.0f, 16.0f};
    }
    return {16.0f, 44.0f + static_cast<float>(row) * 13.0f, 272.0f, 12.0f};
}

MpBox mp_join_game(int view_w, int i) noexcept {
    return {24.0f, 58.0f + static_cast<float>(i) * 14.0f, static_cast<float>(view_w) - 48.0f,
            13.0f};
}

MpBox mp_join_address() noexcept {
    return {24.0f, 156.0f, 42.0f * kGlyphPx, 16.0f};
}

MpBox mp_join_button(JoinFocus b) noexcept {
    switch (b) {
    case JoinFocus::Refresh:
        return {96.0f, 184.0f, 80.0f, 16.0f};
    case JoinFocus::Back:
        return {184.0f, 184.0f, 64.0f, 16.0f};
    default:
        return {24.0f, 184.0f, 64.0f, 16.0f};
    }
}

MpBox mp_dialog(int view_w, int view_h, float w, float h) noexcept {
    return {std::floor((static_cast<float>(view_w) - w) * 0.5f),
            std::floor((static_cast<float>(view_h) - h) * 0.5f), w, h};
}

MpBox mp_password_field(int view_w, int view_h) noexcept {
    const MpBox b = mp_dialog(view_w, view_h, 260.0f, 90.0f);
    return {b.x + 20.0f, b.y + 26.0f, b.w - 40.0f, 16.0f};
}

MpBox mp_dialog_button(int view_w, int view_h, MpPage page, int b) noexcept {
    if (page == MpPage::Password) {
        const MpBox d = mp_dialog(view_w, view_h, 260.0f, 90.0f);
        return {d.x + d.w * 0.5f + (b == 0 ? -70.0f : 6.0f), d.y + 58.0f, 64.0f, 16.0f};
    }
    if (page == MpPage::Joining) {
        const MpBox d = mp_dialog(view_w, view_h, 260.0f, 64.0f);
        return {d.x + d.w * 0.5f - 40.0f, d.y + 40.0f, 80.0f, 16.0f};
    }
    const MpBox d = mp_dialog(view_w, view_h, 340.0f, 84.0f); // a notice's OK
    return {d.x + d.w * 0.5f - 32.0f, d.y + 56.0f, 64.0f, 16.0f};
}

MpBox mp_lobby_button(int b) noexcept {
    constexpr MpBox kButtons[kLobbyButtons] = {
        {12.0f, 206.0f, 64.0f, 16.0f},  {84.0f, 206.0f, 72.0f, 16.0f},
        {164.0f, 206.0f, 64.0f, 16.0f}, {236.0f, 206.0f, 56.0f, 16.0f},
        {300.0f, 206.0f, 48.0f, 16.0f}, {356.0f, 206.0f, 64.0f, 16.0f},
    };
    return kButtons[std::clamp(b, 0, kLobbyButtons - 1)];
}

MpBox mp_summary_panel(int view_w, int rows) noexcept {
    constexpr float kW = 468.0f;
    return {std::floor((static_cast<float>(view_w) - kW) * 0.5f), 34.0f, kW,
            76.0f + static_cast<float>(rows) * 13.0f};
}

MpBox mp_summary_button(int view_w, int rows) noexcept {
    const MpBox p = mp_summary_panel(view_w, rows);
    return {p.x + p.w * 0.5f - 64.0f, p.y + p.h - 22.0f, 128.0f, 16.0f};
}

MpAction mp_point(MpFront& f, float x, float y, bool click, int clicks, const LobbyView& lobby,
                  int view_w, int view_h) {
    switch (f.page) {
    case MpPage::Name:
        for (int b = 0; b < 2; ++b) {
            if (mp_name_button(view_w, b).contains(x, y)) {
                f.name_button = b;
                if (click) {
                    return b == 0 ? name_ok(f) : name_back(f);
                }
            }
        }
        return MpAction::None;
    case MpPage::Menu:
        for (int r = 0; r < kMpMenuRows; ++r) {
            if (mp_menu_row(view_w, r).contains(x, y)) {
                f.menu_row = r;
                if (click) {
                    return menu_select(f);
                }
            }
        }
        return MpAction::None;
    case MpPage::Host:
        for (int r = 0; r < kHostRows; ++r) {
            const MpBox box = mp_host_row(r);
            if (!box.contains(x, y) || !host_row_open(f, r)) {
                continue;
            }
            const bool was_lit = f.host_row == r;
            f.host_row = r;
            if (!click) {
                return MpAction::None;
            }
            if (r == kHostOpen || r == kHostBack) {
                return host_select(f);
            }
            if (!was_lit || typed_row(r)) {
                return MpAction::None; // the first click lights it
            }
            // On the lit row, a click on its "<" steps back, elsewhere on.
            const std::vector<SettingRow> rows = host_rows(f.settings);
            const float value_w =
                static_cast<float>(rows[static_cast<std::size_t>(r)].value.size() + 4) * kGlyphPx;
            const int dir = x < box.x + box.w - 4.0f - value_w + 12.0f ? -1 : 1;
            return change_setting(f.settings, r, dir) ? MpAction::HostSaved : MpAction::None;
        }
        return MpAction::None;
    case MpPage::Join:
        for (int i = 0; i < kMpListShown; ++i) {
            const int game = f.join_top + i;
            if (click && mp_join_game(view_w, i).contains(x, y) && join_row_open(f, game)) {
                // A click lights a game, a double click joins it (as the save list, owner,
                // 2026-12-11).
                f.join_touched = true;
                f.join_row = game;
                f.join_focus = JoinFocus::List;
                f.join_typed = false;
                return clicks >= 2 ? join_game(f, game) : MpAction::None;
            }
        }
        if (click && mp_join_address().contains(x, y)) {
            f.join_touched = true;
            f.join_focus = JoinFocus::Address;
            f.join_typed = true;
            return MpAction::None;
        }
        for (const JoinFocus b : {JoinFocus::Join, JoinFocus::Refresh, JoinFocus::Back}) {
            if (!mp_join_button(b).contains(x, y) || (b == JoinFocus::Join && !join_can_join(f))) {
                continue; // a greyed JOIN doesn't light
            }
            // Pointing lights a button only once the keys are among them: it never takes the
            // focus off the list or the line being typed; a click does.
            const bool on_buttons =
                f.join_focus != JoinFocus::List && f.join_focus != JoinFocus::Address;
            if (on_buttons || click) {
                f.join_touched = true;
                f.join_focus = b;
            }
            if (click) {
                return join_select(f);
            }
        }
        return MpAction::None;
    case MpPage::Password:
        for (int b = 0; b < 2; ++b) {
            if (mp_dialog_button(view_w, view_h, f.page, b).contains(x, y)) {
                f.dialog_button = b;
                if (click) {
                    return mp_input(f, MenuInput::Select, lobby);
                }
            }
        }
        return MpAction::None;
    case MpPage::Joining:
    case MpPage::Notice:
        if (click && mp_dialog_button(view_w, view_h, f.page, 0).contains(x, y)) {
            return mp_input(f, MenuInput::Select, lobby);
        }
        return MpAction::None;
    case MpPage::Lobby:
        for (int b = 0; b < kLobbyButtons; ++b) {
            if (mp_lobby_button(b).contains(x, y) && lobby_button_open(b, lobby)) {
                f.lobby_button = b;
                if (click) {
                    return lobby_select(f, lobby);
                }
            }
        }
        return MpAction::None;
    }
    return MpAction::None;
}

} // namespace wof
