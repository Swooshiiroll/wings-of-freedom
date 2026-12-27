#include "core/mp_front.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/planes.hpp"
#include "core/rules_page.hpp"
#include "core/slots.hpp"
#include "core/text.hpp"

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
    case kHostPlayers:
        s.max_players = std::clamp(s.max_players + dir, 1, kMpMostPlayers);
        break;
    case kHostIpList: // blacklist or whitelist (owner, 2026-12-13); Enter opens the list
        s.whitelist = !s.whitelist;
        break;
    case kHostPingLimit:
        s.ping_limit_ms = ping_step(s.ping_limit_ms, dir);
        break;
    default:
        break; // the mode (Co-op Escalation only, for now), and the text boxes (password, port:
               // #356)
    }
    return s.max_players != was.max_players || s.port != was.port || s.whitelist != was.whitelist ||
           s.ping_limit_ms != was.ping_limit_ms;
}

void ip_to_list(MpFront& f) noexcept;

MpAction host_select(MpFront& f) {
    if (f.host_row == kHostOpen) {
        return host_row_open(f, kHostOpen) ? MpAction::OpenLobby : MpAction::None;
    }
    if (f.host_row == kHostBack) {
        // Back to the co-op saves (design/coop_saves.md), read again: the one hosted is stamped.
        f.page = MpPage::CoopSaves;
        return MpAction::CoopSaves;
    }
    if (f.host_row == kHostIpList) {
        ip_to_list(f);
        return MpAction::IpList; // the game fills `known` (the pilots who have played here)
    }
    return !typed_row(f.host_row) && change_setting(f.settings, f.host_row, 1) ? MpAction::HostSaved
                                                                               : MpAction::None;
}

// --- Join ---

int server_count(const MpFront& f) noexcept {
    return static_cast<int>(f.servers.size());
}

// The server lit kept in the list, and in view.
void show_lit(MpFront& f) noexcept {
    const int n = server_count(f);
    f.join_row = std::clamp(f.join_row, 0, std::max(0, n - 1));
    if (f.join_row < f.join_top) {
        f.join_top = f.join_row;
    } else if (f.join_row >= f.join_top + kMpListShown) {
        f.join_top = f.join_row - kMpListShown + 1;
    }
    f.join_top = std::clamp(f.join_top, 0, std::max(0, n - kMpListShown));
}

bool on_side(JoinFocus b) noexcept {
    return b == JoinFocus::Add || b == JoinFocus::Edit || b == JoinFocus::Remove;
}

int side_index(JoinFocus b) noexcept {
    return static_cast<int>(b) - static_cast<int>(JoinFocus::Add);
}

JoinFocus side_button(int i) noexcept {
    return static_cast<JoinFocus>(static_cast<int>(JoinFocus::Add) + i);
}

// The first button beside the list that can be chosen, from `from` by `dir`; List for none.
JoinFocus side_from(const MpFront& f, int from, int dir) noexcept {
    for (int i = from; i >= 0 && i < 3; i += dir) {
        if (join_side_open(f, side_button(i))) {
            return side_button(i);
        }
    }
    return JoinFocus::List;
}

MpAction join_game(MpFront& f, int i) {
    if (!join_row_open(f, i)) {
        return MpAction::None;
    }
    const ServerRow& s = f.servers[static_cast<std::size_t>(i)];
    f.password.text.clear();
    if (s.state == ServerState::Up && s.game.locked) { // its password first
        f.joining = s.server.address;
        f.joining_host = s.server.name;
        f.dialog_button = 0;
        f.page = MpPage::Password;
        return MpAction::None;
    }
    // (Its name for the boxes, JOINING THURSDAY CREW...; the game remembers only a typed address.)
    mp_joining(f, s.server.address, s.server.name);
    return MpAction::Join;
}

// ADD A SERVER (`editing` -1) or EDIT SERVER on server `editing`, on its NAME.
void server_open(MpFront& f, int editing) {
    f.page = MpPage::ServerEdit;
    f.server_editing = editing;
    f.server_row = kServerName;
    const bool known = editing >= 0 && editing < server_count(f);
    f.server_name.text = known ? f.servers[static_cast<std::size_t>(editing)].server.name : "";
    f.server_address.text =
        known ? f.servers[static_cast<std::size_t>(editing)].server.address : "";
}

// OK: a new server on the end of the list, or the one edited changed where it is (asked again
// from the start if its address changed); lit in the list either way.
MpAction server_save(MpFront& f) {
    if (!server_ok(f)) {
        return MpAction::None; // greyed
    }
    SavedServer s{f.server_name.text, f.server_address.text};
    if (f.server_editing >= 0 && f.server_editing < server_count(f)) {
        ServerRow& row = f.servers[static_cast<std::size_t>(f.server_editing)];
        if (row.server.address != s.address) {
            row = ServerRow{std::move(s)};
        } else {
            row.server = std::move(s);
        }
        f.join_row = f.server_editing;
    } else if (f.servers.size() < kMaxServers) {
        f.servers.push_back(ServerRow{std::move(s)});
        f.join_row = server_count(f) - 1;
    } else {
        return MpAction::None;
    }
    f.page = MpPage::Join;
    f.join_focus = JoinFocus::List;
    f.join_typed = false;
    show_lit(f);
    return MpAction::ServersSaved;
}

MpAction server_input(MpFront& f, MenuInput in) {
    const bool ok = server_ok(f);
    switch (in) {
    case MenuInput::Back:
        f.page = MpPage::Join;
        return MpAction::None;
    case MenuInput::Up:
        f.server_row = f.server_row >= kServerOk ? static_cast<int>(kServerAddress)
                                                 : static_cast<int>(kServerName);
        return MpAction::None;
    case MenuInput::Down:
        if (f.server_row == kServerName) {
            f.server_row = kServerAddress;
        } else if (f.server_row == kServerAddress) {
            f.server_row = ok ? kServerOk : kServerBack; // past a greyed OK
        }
        return MpAction::None;
    case MenuInput::Left:
    case MenuInput::Right:
        if (f.server_row >= kServerOk) {
            f.server_row = in == MenuInput::Left && ok ? kServerOk : kServerBack;
        }
        return MpAction::None;
    case MenuInput::Clear: // (Delete is a key binding's, not a line's)
        return MpAction::None;
    case MenuInput::Select:
        break; // below
    }
    switch (f.server_row) {
    case kServerName:
        f.server_row = kServerAddress;
        return MpAction::None;
    case kServerAddress: // on to OK, or back to a line that isn't usable yet
        f.server_row = ok                         ? static_cast<int>(kServerOk)
                       : !field_ok(f.server_name) ? static_cast<int>(kServerName)
                                                  : static_cast<int>(kServerAddress);
        return MpAction::None;
    case kServerOk:
        return server_save(f);
    default: // BACK
        f.page = MpPage::Join;
        return MpAction::None;
    }
}

// REMOVE <NAME>?: YES takes the server lit off the list; NO (lit as it opens) or Esc keeps it.
MpAction remove_input(MpFront& f, MenuInput in) {
    if (in == MenuInput::Left || in == MenuInput::Right) {
        f.remove_button = in == MenuInput::Left ? 0 : 1;
        return MpAction::None;
    }
    if (in != MenuInput::Select && in != MenuInput::Back) {
        return MpAction::None;
    }
    f.page = MpPage::Join;
    if (in == MenuInput::Back || f.remove_button != 0 || f.join_row < 0 ||
        f.join_row >= server_count(f)) {
        return MpAction::None;
    }
    f.servers.erase(f.servers.begin() + f.join_row);
    show_lit(f);
    if (!join_side_open(f, f.join_focus)) {
        f.join_focus = side_from(f, 0, 1); // the list emptied: ADD
    }
    if (f.join_focus == JoinFocus::List) {
        f.join_focus = JoinFocus::Address;
        f.join_typed = true;
    }
    return MpAction::ServersSaved;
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
    case JoinFocus::Add:
    case JoinFocus::Edit:
        if (join_side_open(f, f.join_focus)) {
            server_open(f, f.join_focus == JoinFocus::Add ? -1 : f.join_row);
        }
        return MpAction::None;
    case JoinFocus::Remove:
        if (join_side_open(f, f.join_focus)) {
            f.page = MpPage::ServerRemove;
            f.remove_button = 1; // NO lit as it opens (owner)
        }
        return MpAction::None;
    }
    return MpAction::None;
}

void join_move(MpFront& f, MenuInput in) {
    const int n = server_count(f);
    switch (f.join_focus) {
    case JoinFocus::List: // every server can be lit (to EDIT or REMOVE one of another version)
        if (in == MenuInput::Up) {
            f.join_row = std::max(0, f.join_row - 1);
        } else if (in == MenuInput::Down) {
            if (f.join_row + 1 < n) {
                ++f.join_row;
            } else {
                f.join_focus = JoinFocus::Address;
            }
        } else if (in == MenuInput::Right) {
            const JoinFocus b = side_from(f, 0, 1);
            f.join_focus = b == JoinFocus::List ? f.join_focus : b;
        }
        f.join_typed = f.join_focus == JoinFocus::Address;
        break;
    case JoinFocus::Add:
    case JoinFocus::Edit:
    case JoinFocus::Remove:
        if (in == MenuInput::Up || in == MenuInput::Down) {
            const int dir = in == MenuInput::Up ? -1 : 1;
            const JoinFocus b = side_from(f, side_index(f.join_focus) + dir, dir);
            if (b != JoinFocus::List) {
                f.join_focus = b;
            } else if (dir > 0) { // past the last: the address line
                f.join_focus = JoinFocus::Address;
                f.join_typed = true;
            }
        } else if (in == MenuInput::Left) {
            f.join_focus = n > 0 ? JoinFocus::List : JoinFocus::Address;
            f.join_typed = n == 0;
        }
        break;
    case JoinFocus::Address:
        if (in == MenuInput::Up && n > 0) {
            f.join_focus = JoinFocus::List;
            f.join_typed = false;
        } else if (in == MenuInput::Up && join_side_open(f, JoinFocus::Add)) {
            f.join_focus = JoinFocus::Add; // an empty list: ADD, over the line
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

bool taken(std::uint32_t mask, int seat) noexcept {
    return seat >= 0 && seat < 32 && (mask & (1u << static_cast<unsigned>(seat))) != 0;
}

// The next seat taken from `seat` by `dir` (no wrapping); `seat` itself if there's none that way.
int next_taken(std::uint32_t mask, int seat, int dir) noexcept {
    for (int s = seat + dir; s >= 0 && s < 32; s += dir) {
        if (taken(mask, s)) {
            return s;
        }
    }
    return seat;
}

int last_taken(std::uint32_t mask) noexcept {
    for (int s = 31; s >= 0; --s) {
        if (taken(mask, s)) {
            return s;
        }
    }
    return -1;
}

// KICK and BAN ask for a second press (owner, 2026-12-13): the first lights the question.
MpAction confirmed(int& confirm, int button, MpAction action) noexcept {
    if (confirm != button) {
        confirm = button;
        return MpAction::None;
    }
    confirm = -1;
    return action;
}

// The lobby's GAME RULES page opens (#361): the host's to change, a player's to read.
RulesContext lobby_rules_ctx(const LobbyView& v) noexcept {
    RulesContext ctx;
    // Fixed once its co-op save's first battle has flown, for the host too (owner); until then
    // the host's page warns (design/coop_saves.md).
    ctx.read_only = !v.host || v.rules_locked;
    ctx.fixed_later = v.host && !v.rules_locked;
    ctx.host_locked = v.host && v.rules_locked;
    return ctx;
}

// The co-op saves list's action (design/coop_saves.md): BACK to the menu here; the rest for the
// game to do (the files are its).
MpAction coop_act(MpFront& f, const SlotAction& a) {
    if (a.what == SlotDo::None) {
        return MpAction::None;
    }
    if (a.what == SlotDo::Back) {
        mp_to_menu(f);
        return MpAction::None;
    }
    f.coop_do = a;
    return MpAction::CoopSave;
}

// The lobby's Esc, back or LEAVE (#377): the prompt opens, NO lit (owner); the button lit, and
// GAME RULES if the keys were there, stay as they were for its NO.
MpAction ask_leave(MpFront& f) noexcept {
    f.page = MpPage::LeaveAsk;
    f.leave_button = 1;
    f.lobby_confirm = -1;
    return MpAction::None;
}

// The prompt's keys: Left and Right pick, Enter chooses, Esc or back is NO (owner).
MpAction leave_input(MpFront& f, MenuInput in) noexcept {
    if (in == MenuInput::Left || in == MenuInput::Right) {
        f.leave_button = in == MenuInput::Left ? 0 : 1;
    } else if (in == MenuInput::Select || in == MenuInput::Back) {
        const bool yes = in == MenuInput::Select && f.leave_button == 0;
        f.page = MpPage::Lobby; // (YES leaves it anyway, as the game does the action)
        return yes ? MpAction::Leave : MpAction::None;
    }
    return MpAction::None;
}

void mp_open_rules(MpFront& f, const LobbyView& v) {
    f.page = MpPage::Rules;
    f.rules_page = rules_open(lobby_rules_ctx(v), v.rules);
}

MpAction lobby_select(MpFront& f, const LobbyView& v) {
    if (!lobby_button_open(f.lobby_button, v)) {
        return MpAction::None;
    }
    switch (f.lobby_button) {
    case kLobbyReady:
        f.rules_changed = false; // (Ready again after the host changed the rules)
        return MpAction::Ready;
    case kLobbyHangar:
        return MpAction::Hangar;
    case kLobbyStart:
        return MpAction::Start;
    case kLobbyLeave:
        return ask_leave(f); // LEAVE asks too (owner, #377)
    case kLobbyKick:
        return confirmed(f.lobby_confirm, kLobbyKick, MpAction::Kick);
    case kLobbyBan:
        return confirmed(f.lobby_confirm, kLobbyBan, MpAction::Ban);
    case kLobbySave:
        f.pick_row = 0;
        f.pick_top = 0;
        return MpAction::SaveList; // the game fills the list and shows it
    default:
        return MpAction::None;
    }
}

// A seat with a player in it, not a bot (#361 step 3).
[[nodiscard]] bool player_seat(const LobbyView& v, int s) noexcept {
    return taken(v.taken, s) && !taken(v.bots, s);
}

// The host chose seat `s` in the pilot list (#361 step 3; design/bots_and_rules.md, Filling a
// seat): a free seat asks ADD A BOT?, a bot's opens its panel. Else nothing.
MpAction open_seat(MpFront& f, const LobbyView& v, int s) {
    if (!v.host || s <= 0 || s >= v.seats) {
        return MpAction::None;
    }
    f.lobby_confirm = -1;
    f.lobby_on_rules = false;
    if (!taken(v.taken, s)) {
        f.page = MpPage::BotFill;
        f.bot_seat = s;
        f.fill_button = 0;
        return MpAction::None;
    }
    if (taken(v.bots, s)) {
        f.page = MpPage::BotPanel;
        f.bot_seat = s;
        f.bot_new = false;
        f.bot_row = kBotBehaviour;
        return MpAction::BotOpen; // the game fills in its callsign and setup
    }
    return MpAction::None;
}

// The players a bot can copy, from `from` by `dir`, round the seats; `from` if there's none.
[[nodiscard]] int step_player(const LobbyView& v, int from, int dir) noexcept {
    const int n = v.seats;
    int s = from;
    for (int k = 0; k < n; ++k) {
        s = s < 0 ? (dir > 0 ? 0 : n - 1) : ((s + dir) % n + n) % n;
        if (player_seat(v, s)) {
            return s;
        }
    }
    return from;
}

// The bot's panel's lit row, stepped by `dir` (Left or Right): its behaviour (Bomber hunter
// greyed, owner), skill, or the player whose plane it copies (a wingman flies with them).
void bot_change(MpFront& f, const LobbyView& v, int dir) {
    BotSetup& b = f.bot_setup;
    switch (f.bot_row) {
    case kBotBehaviour: {
        int i = static_cast<int>(b.behaviour);
        for (int k = 0; k < kBotBehaviours; ++k) {
            i = ((i + dir) % kBotBehaviours + kBotBehaviours) % kBotBehaviours;
            if (bot_behaviour_open(static_cast<BotBehaviour>(i))) {
                break;
            }
        }
        b.behaviour = static_cast<BotBehaviour>(i);
        if (flies_wing(b.behaviour) && b.copies < 0) {
            b.copies = 0; // a wingman needs a player: the host, until another is picked
        }
        break;
    }
    case kBotSkill:
        b.skill = static_cast<BotSkill>(
            ((static_cast<int>(b.skill) + dir) % kBotSkills + kBotSkills) % kBotSkills);
        break;
    case kBotPlane:
        b.copies = step_player(v, b.copies, dir);
        break;
    default:
        break;
    }
}

// The panel's choice: ADD BOT or DONE (Enter on a setting does the same), CANCEL or REMOVE. Back
// to the lobby, its list as it was.
MpAction bot_select(MpFront& f) {
    f.page = MpPage::Lobby;
    if (f.bot_row != kBotOther) {
        return f.bot_new ? MpAction::BotAdd : MpAction::BotChange;
    }
    return f.bot_new ? MpAction::None : MpAction::BotRemove;
}

MpAction bot_panel_input(MpFront& f, MenuInput in, const LobbyView& v) {
    switch (in) {
    case MenuInput::Up:
        f.bot_row = f.bot_row >= kBotOk ? static_cast<int>(kBotPlane) : std::max(0, f.bot_row - 1);
        break;
    case MenuInput::Down:
        f.bot_row = f.bot_row < kBotOk ? f.bot_row + 1 : f.bot_row;
        break;
    case MenuInput::Left:
    case MenuInput::Right:
        if (f.bot_row >= kBotOk) {
            f.bot_row = in == MenuInput::Left ? kBotOk : kBotOther;
        } else {
            bot_change(f, v, in == MenuInput::Left ? -1 : 1);
        }
        break;
    case MenuInput::Select:
        return bot_select(f);
    case MenuInput::Back:
        f.page = MpPage::Lobby; // as CANCEL: nothing changes
        break;
    case MenuInput::Clear:
        break;
    }
    return MpAction::None;
}

MpAction bot_fill_input(MpFront& f, MenuInput in) {
    if (in == MenuInput::Left || in == MenuInput::Right) {
        f.fill_button = in == MenuInput::Left ? 0 : 1;
    } else if (in == MenuInput::Select && f.fill_button == 0) {
        // YES: a new bot's panel, a Seasoned Wingman on the host (owner).
        f.page = MpPage::BotPanel;
        f.bot_new = true;
        f.bot_setup = BotSetup{};
        f.bot_row = kBotBehaviour;
        return MpAction::BotNew; // the game draws its callsign
    } else if (in == MenuInput::Select || in == MenuInput::Back) {
        f.page = MpPage::Lobby;
    }
    return MpAction::None;
}

// Keys on the lobby's pilot list (the host's; a player's to look, #378): Up and Down through the
// seats, free ones too (#361 step 3), Down past the last (or Esc, or Left) back to the buttons,
// and Right to GAME RULES (#378, owner 2026-12-17), the seat still lit. The host's Enter on a free
// seat asks ADD A BOT?, on a bot opens its panel, on a pilot goes to KICK; a player's does nothing.
MpAction lobby_list_input(MpFront& f, MenuInput in, const LobbyView& v) {
    if (in == MenuInput::Up || in == MenuInput::Down) {
        const int to =
            std::clamp(f.lobby_pilot + (in == MenuInput::Up ? -1 : 1), 0, std::max(0, v.seats - 1));
        if (in == MenuInput::Down && to == f.lobby_pilot) {
            f.lobby_in_list = false; // past the last
        }
        f.lobby_pilot = to;
    } else if (in == MenuInput::Right) {
        f.lobby_in_list = false; // GAME RULES, across from the seats (#378)
        f.lobby_on_rules = true;
    } else if (in == MenuInput::Select && !v.host) {
        // A player only looks (#378).
    } else if (in == MenuInput::Select && f.lobby_pilot > 0 && !player_seat(v, f.lobby_pilot)) {
        return open_seat(f, v, f.lobby_pilot); // (the keys stay on the list for after)
    } else if (in == MenuInput::Select || in == MenuInput::Back || in == MenuInput::Left) {
        f.lobby_in_list = false;
        const LobbyView lit = [&] {
            LobbyView w = v;
            w.pilot = f.lobby_pilot;
            return w;
        }();
        if (in == MenuInput::Select && lobby_button_open(kLobbyKick, lit)) {
            f.lobby_button = kLobbyKick;
        }
    }
    return MpAction::None;
}

// --- The host's lists: SAVE's, ADD PILOT's, the IP list ---

std::vector<IpEntry>& shown_list(MpFront& f) noexcept {
    return f.settings.whitelist ? f.lists.allowed : f.lists.bans;
}

const std::vector<IpEntry>& shown_list(const MpFront& f) noexcept {
    return f.settings.whitelist ? f.lists.allowed : f.lists.bans;
}

// A pick list's row lit `dir` on, past the greyed; the last (picks.size()) is CANCEL.
void pick_move(MpFront& f, int dir) noexcept {
    const auto n = static_cast<int>(f.picks.size());
    for (int r = f.pick_row + dir; r >= 0 && r <= n; r += dir) {
        if (r == n || !f.picks[static_cast<std::size_t>(r)].off) {
            f.pick_row = r;
            break;
        }
    }
    if (f.pick_row < n) { // the rows shown follow the one lit
        f.pick_top = std::clamp(f.pick_top, f.pick_row - kPicksShown + 1, f.pick_row);
    }
}

void ip_settle(MpFront& f) noexcept {
    const auto n = static_cast<int>(shown_list(f).size());
    f.ip_row = std::clamp(f.ip_row, 0, std::max(0, n - 1));
    f.ip_top = std::clamp(f.ip_top, std::max(0, f.ip_row - kIpRowsShown + 1), f.ip_row);
    if (n == 0 && f.ip_button < 0) {
        f.ip_button = kIpAdd; // nothing to light on an empty list
    }
    if (f.ip_button == kIpRemove && n == 0) {
        f.ip_button = kIpAdd;
    }
}

void ip_to_list(MpFront& f) noexcept {
    f.page = MpPage::IpList;
    f.ip_row = 0;
    f.ip_top = 0;
    f.ip_button = -1;
    ip_settle(f);
}

// ADD PILOT: the pilots who have played here, those already on the list greyed.
void ip_pilots(MpFront& f) {
    f.page = MpPage::IpPilots;
    f.pick_title = f.settings.whitelist ? "LET A PILOT IN" : "BAN A PILOT";
    f.picks.clear();
    for (const IpEntry& k : f.known) {
        const bool listed =
            std::any_of(shown_list(f).begin(), shown_list(f).end(), [&](const IpEntry& e) {
                return e.ip == k.ip && (f.settings.whitelist || e.key == k.key);
            });
        f.picks.push_back({k.pilot, k.ip, listed ? "LISTED" : "", listed});
    }
    f.pick_row = -1;
    f.pick_top = 0;
    pick_move(f, 1);
}

MpAction ip_select(MpFront& f) {
    std::vector<IpEntry>& list = shown_list(f);
    switch (f.ip_button) {
    case -1: // on a row: to its REMOVE
        f.ip_button = list.empty() ? kIpAdd : kIpRemove;
        return MpAction::None;
    case kIpRemove:
        if (static_cast<std::size_t>(f.ip_row) < list.size()) {
            list.erase(list.begin() + f.ip_row); // a ban lifted, or an IP let in no more
            ip_settle(f);
            return MpAction::HostSaved;
        }
        return MpAction::None;
    case kIpAdd:
        f.page = MpPage::IpAdd;
        f.ip_typed.text.clear();
        f.ip_add_button = 0;
        return MpAction::None;
    case kIpPilot:
        ip_pilots(f);
        return MpAction::None;
    default: // BACK
        f.page = MpPage::Host;
        f.host_row = kHostIpList;
        return MpAction::None;
    }
}

MpAction ip_list_input(MpFront& f, MenuInput in) {
    const auto n = static_cast<int>(shown_list(f).size());
    if (in == MenuInput::Back) {
        f.page = MpPage::Host;
        f.host_row = kHostIpList;
        return MpAction::None;
    }
    if (in == MenuInput::Select) {
        return ip_select(f);
    }
    if (f.ip_button < 0) { // the keys on the list
        if (in == MenuInput::Up) {
            f.ip_row = std::max(0, f.ip_row - 1);
        } else if (in == MenuInput::Down) {
            if (f.ip_row + 1 < n) {
                ++f.ip_row;
            } else {
                f.ip_button = n > 0 ? kIpRemove : kIpAdd;
            }
        }
        ip_settle(f);
        return MpAction::None;
    }
    if (in == MenuInput::Up && n > 0) {
        f.ip_button = -1;
    } else if (in == MenuInput::Left || in == MenuInput::Right) {
        f.ip_button = step_rows(f.ip_button, in == MenuInput::Left ? -1 : 1, kIpButtons,
                                [n](int b) { return b != kIpRemove || n > 0; });
    }
    return MpAction::None;
}

MpAction ip_add_ok(MpFront& f) {
    if (!ip_ok(f.ip_typed.text)) {
        return MpAction::None; // OK is greyed until it's an IP
    }
    (void)add_entry(shown_list(f), IpEntry{f.ip_typed.text, "", std::nullopt});
    f.page = MpPage::IpList;
    ip_settle(f);
    return MpAction::HostSaved;
}

MpAction pick_select(MpFront& f) {
    const auto n = static_cast<int>(f.picks.size());
    const bool cancel = f.pick_row >= n || f.pick_row < 0;
    if (f.page == MpPage::GiveSave) {
        f.page = MpPage::Lobby;
        return cancel || f.picks[static_cast<std::size_t>(f.pick_row)].off ? MpAction::None
                                                                           : MpAction::GiveSave;
    }
    // ADD PILOT: on the list by their IP (and, for a ban, their key too).
    f.page = MpPage::IpList;
    const auto i = static_cast<std::size_t>(f.pick_row);
    if (cancel || f.picks[i].off || i >= f.known.size()) {
        return MpAction::None;
    }
    IpEntry e = f.known[i];
    if (f.settings.whitelist) {
        e.key.reset();
    }
    (void)add_entry(shown_list(f), std::move(e));
    ip_settle(f);
    return MpAction::HostSaved;
}

MpAction pick_input(MpFront& f, MenuInput in) {
    if (in == MenuInput::Up || in == MenuInput::Down) {
        pick_move(f, in == MenuInput::Up ? -1 : 1);
    } else if (in == MenuInput::Select) {
        return pick_select(f);
    } else if (in == MenuInput::Back) {
        f.page = f.page == MpPage::GiveSave ? MpPage::Lobby : MpPage::IpList;
    }
    return MpAction::None;
}

// --- PLAYERS, over the battle ---

bool players_open(const MpFront& f, int b, const LobbyView& v) noexcept {
    // (KICK and BAN greyed for a bot, owner: bots come and go in the lobby only.)
    return b == kPlayersBack || (f.players_seat > 0 && player_seat(v, f.players_seat));
}

MpAction players_input(MpFront& f, MenuInput in, const LobbyView& v) {
    if (in == MenuInput::Back) {
        f.players_confirm = -1;
        return MpAction::PlayersBack;
    }
    if (f.players_button < 0) { // on the list
        if (in == MenuInput::Up || in == MenuInput::Down) {
            const int to = next_taken(v.taken, f.players_seat, in == MenuInput::Up ? -1 : 1);
            if (in == MenuInput::Down && to == f.players_seat) {
                f.players_button = players_open(f, kPlayersKick, v) ? kPlayersKick : kPlayersBack;
            }
            f.players_seat = to;
        } else if (in == MenuInput::Select || in == MenuInput::Right) {
            f.players_button = players_open(f, kPlayersKick, v) ? kPlayersKick : kPlayersBack;
        }
        f.players_confirm = -1;
        return MpAction::None;
    }
    if (in == MenuInput::Up) {
        f.players_button = -1;
        f.players_confirm = -1;
    } else if (in == MenuInput::Left || in == MenuInput::Right) {
        f.players_button = step_rows(f.players_button, in == MenuInput::Left ? -1 : 1,
                                     kPlayersButtons, [&](int b) { return players_open(f, b, v); });
        f.players_confirm = -1;
    } else if (in == MenuInput::Select) {
        switch (f.players_button) {
        case kPlayersKick:
            return players_open(f, kPlayersKick, v)
                       ? confirmed(f.players_confirm, kPlayersKick, MpAction::Kick)
                       : MpAction::None;
        case kPlayersBan:
            return players_open(f, kPlayersBan, v)
                       ? confirmed(f.players_confirm, kPlayersBan, MpAction::Ban)
                       : MpAction::None;
        default:
            return MpAction::PlayersBack;
        }
    }
    return MpAction::None;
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
    case kMpMenuHost: // the co-op saves first (design/coop_saves.md): the game fills the list
        f.page = MpPage::CoopSaves;
        return MpAction::CoopSaves;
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

LobbyView lobby_view_of(const MpFront& f, const Lobby* lobby, int you, bool host) {
    LobbyView v;
    v.host = host;
    v.rules = f.settings.rules;
    v.rules_locked = f.rules_locked;
    if (lobby == nullptr) {
        return v;
    }
    v.rules = lobby->settings.rules;
    v.taken = lobby_taken(*lobby);
    v.bots = lobby_bots(*lobby);
    v.seats = static_cast<int>(std::min<std::size_t>(lobby->seats.size(), kMpMostPlayers));
    const auto me = static_cast<std::size_t>(you);
    v.ready = you >= 0 && me < lobby->seats.size() && lobby->seats[me].ready;
    v.all_ready = lobby_all_ready(*lobby);
    // The pilot lit: the lobby's, or PLAYERS' over the battle (a bot's isn't one, #361).
    const int lit = f.page == MpPage::Players ? f.players_seat : f.lobby_pilot;
    if (host && player_seat(v, lit)) {
        v.pilot = lit;
        v.pilot_name = lobby->seats[static_cast<std::size_t>(lit)].name;
    }
    return v;
}

bool lobby_button_shown(int b, const LobbyView& v) noexcept {
    if (b == kLobbyStart || b == kLobbyKick || b == kLobbyBan || b == kLobbySave) {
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
        return v.pilot > 0; // a pilot lit, and not you (owner, 2026-12-13)
    case kLobbySave:
        return v.pilot > 0 && v.pilot_new_save; // only for a new save (owner, 2026-12-13)
    default:
        return true;
    }
}

bool host_row_open(const MpFront& f, int row) noexcept {
    switch (row) {
    case kHostOpen:
        return f.settings.port >= 1 && f.settings.port <= 65535;
    default:
        return row >= 0 && row < kHostRows;
    }
}

bool join_row_open(const MpFront& f, int i) noexcept {
    // Another version's server can't be joined, unless it's a build of the same stable (#386).
    return i >= 0 && i < server_count(f) &&
           !server_other_version(f.servers[static_cast<std::size_t>(i)], f.version);
}

bool join_can_join(const MpFront& f) noexcept {
    return f.join_typed ? field_ok(f.address) : join_row_open(f, f.join_row);
}

bool join_side_open(const MpFront& f, JoinFocus b) noexcept {
    switch (b) {
    case JoinFocus::Add:
        return f.servers.size() < kMaxServers;
    case JoinFocus::Edit:
    case JoinFocus::Remove:
        return !f.servers.empty();
    default:
        return false;
    }
}

bool server_ok(const MpFront& f) noexcept {
    return field_ok(f.server_name) && address_ok(f.server_address.text);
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

void mp_to_host(MpFront& f) noexcept {
    f.page = MpPage::Host;
    f.host_row = kHostMode;
}

void mp_to_join(MpFront& f) noexcept {
    f.page = MpPage::Join;
    f.join_row = 0;
    f.join_top = 0;
    // Each server asked again from the start (what it said last visit may be old news).
    for (ServerRow& row : f.servers) {
        row.state = ServerState::Asking;
        row.quiet_s = 0.0f;
    }
    // On the first saved server; with none, on the address (Enter joins the one remembered).
    f.join_focus = f.servers.empty() ? JoinFocus::Address : JoinFocus::List;
    f.join_typed = f.servers.empty();
}

void mp_to_lobby(MpFront& f) noexcept {
    f.page = MpPage::Lobby;
    f.lobby_button = kLobbyReady;
    f.lobby_pilot = -1; // the keys back on the buttons, nobody lit
    f.lobby_in_list = false;
    f.lobby_confirm = -1;
    f.lobby_on_rules = false;
    f.rules_changed = false;
}

void mp_joining(MpFront& f, std::string address, std::string host) {
    f.page = MpPage::Joining;
    f.seen_rules.reset(); // a new game's lobby
    f.seen_ready = false;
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

void mp_set_servers(MpFront& f, const std::vector<SavedServer>& servers) {
    f.servers.clear();
    for (const SavedServer& s : servers) {
        if (f.servers.size() < kMaxServers) {
            f.servers.push_back(ServerRow{s});
        }
    }
    show_lit(f);
    // Nothing left to light in the list, nor to EDIT or REMOVE: the address line.
    if (f.servers.empty() && (f.join_focus == JoinFocus::List || f.join_focus == JoinFocus::Edit ||
                              f.join_focus == JoinFocus::Remove)) {
        f.join_focus = JoinFocus::Address;
        f.join_typed = true;
    }
}

std::vector<SavedServer> mp_saved_servers(const MpFront& f) {
    std::vector<SavedServer> out;
    out.reserve(f.servers.size());
    for (const ServerRow& row : f.servers) {
        out.push_back(row.server);
    }
    return out;
}

void mp_servers_tick(MpFront& f, float dt) noexcept {
    for (ServerRow& row : f.servers) {
        server_tick(row, dt);
    }
}

void mp_server_heard(MpFront& f, std::size_t i, const LanGame& game) {
    if (i >= f.servers.size()) {
        return;
    }
    server_heard(f.servers[i], game);
    if (f.join_focus == JoinFocus::Join && !join_can_join(f)) {
        f.join_focus = JoinFocus::Refresh; // what JOIN would join runs another version: greyed
    }
}

int mp_server_answer(MpFront& f, const std::vector<std::optional<ServerAt>>& asked,
                     const ServerAt& from, const LanGame& game) {
    int heard = 0;
    for (std::size_t i = 0; i < asked.size() && i < f.servers.size(); ++i) {
        if (asked[i] && *asked[i] == from) {
            mp_server_heard(f, i, game);
            ++heard;
        }
    }
    return heard;
}

void mp_servers_refresh(MpFront& f) noexcept {
    for (ServerRow& row : f.servers) {
        row.quiet_s = 0.0f;
        if (row.state == ServerState::Offline) {
            row.state = ServerState::Asking;
        }
    }
}

void mp_settle(MpFront& f, const LobbyView& lobby) noexcept {
    // Anyone lights any seat, free ones too (#361 step 3), a player's to look (#378); none past the
    // lobby's seats.
    if (f.lobby_pilot >= lobby.seats) {
        f.lobby_pilot = -1;
        f.lobby_in_list = false;
    }
    // A pilot gone (left, kicked) is asked about no more, nor offered a save.
    if (!player_seat(lobby, f.lobby_pilot)) {
        f.lobby_confirm = -1;
        if (f.page == MpPage::GiveSave) {
            f.page = MpPage::Lobby;
        }
    }
    // ADD A BOT? for a seat a player has come into meanwhile, or the panel of a bot gone: closed.
    const bool fresh = f.page == MpPage::BotFill || (f.page == MpPage::BotPanel && f.bot_new);
    if ((fresh && (!lobby.host || taken(lobby.taken, f.bot_seat))) ||
        (f.page == MpPage::BotPanel && !f.bot_new && !taken(lobby.bots, f.bot_seat))) {
        f.page = MpPage::Lobby;
    }
    if (!taken(lobby.taken, f.players_seat)) {
        f.players_seat = next_taken(lobby.taken, -1, 1);
        f.players_confirm = -1;
        if (f.players_button >= 0 && f.players_button != kPlayersBack) {
            f.players_button = kPlayersBack;
        }
    }
    if (!lobby_button_open(f.lobby_button, lobby)) {
        f.lobby_button = kLobbyReady;
        f.lobby_confirm = -1;
    }
}

void mp_lobby_seen(MpFront& f, const GameRules& rules, bool ready) {
    if (f.seen_rules && !(*f.seen_rules == rules)) {
        f.rules_changed = f.rules_changed || f.seen_ready; // only if it cancelled their Ready
        if (f.page == MpPage::Rules) { // the page stays on its rule as rows come and go
            RulesContext ctx;
            ctx.read_only = true;
            const std::vector<RuleLine> before = rules_lines(ctx, *f.seen_rules);
            const auto lit = static_cast<std::size_t>(std::max(0, f.rules_page.lit));
            const RuleId id = lit < before.size() ? before[lit].id : RuleId::Back;
            const std::vector<RuleLine> now = rules_lines(ctx, rules);
            const int at = line_of(now, id);
            f.rules_page.lit = at >= 0 && line_choosable(now[static_cast<std::size_t>(at)])
                                   ? at
                                   : rules_open(ctx, rules).lit;
            rules_keep_visible(f.rules_page, now, f.rules_area);
        }
    }
    f.seen_rules = rules;
    f.seen_ready = ready;
}

std::string lobby_hint(const MpFront& f, const LobbyView& lobby) {
    const std::string who = fit_text(lobby.pilot_name, 16);
    if (f.rules_changed) { // a player: the host changed the rules (#361, owner)
        return "RULES CHANGED - READY CANCELED";
    }
    if (f.lobby_on_rules) {
        // (owner, 2026-12-15; once its co-op save has flown, only Runway Usage changes: #481)
        return !lobby.host          ? "Read game rules."
               : lobby.rules_locked ? "Modify Runway Usage."
                                    : "Modify game rules.";
    }
    if (f.lobby_in_list) {
        if (!lobby.host) {
            return ""; // a player only looks: nothing to do with a seat (#378)
        }
        if (f.lobby_pilot > 0 && !taken(lobby.taken, f.lobby_pilot)) {
            return "Enter: add a bot here."; // (#361 step 3)
        }
        if (taken(lobby.bots, f.lobby_pilot)) {
            return ""; // no line for a bot lit (owner, 2026-12-14)
        }
        return lobby.pilot > 0 ? who + ": KICK, BAN or SAVE below." : "You: pick another pilot.";
    }
    switch (f.lobby_button) {
    case kLobbyKick:
        return f.lobby_confirm == kLobbyKick ? "KICK " + who + "? PRESS AGAIN"
                                             : "Send " + who + " away; they can join again.";
    case kLobbyBan:
        return f.lobby_confirm == kLobbyBan ? "BAN " + who + "? PRESS AGAIN"
                                            : "Send " + who + " away, and keep them out.";
    case kLobbySave:
        return "Give " + who + " a save kept here (a lost key's).";
    default:
        break;
    }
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
    mp_deselect(f);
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
            f.page = MpPage::CoopSaves; // back to the co-op saves, read again
            return MpAction::CoopSaves;
        }
        return MpAction::None;
    case MpPage::Join:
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
        if (f.lobby_in_list) {
            f.lobby_confirm = -1;
            return lobby_list_input(f, in, lobby);
        }
        if (f.lobby_on_rules) { // GAME RULES (#361): Enter opens it, Down goes back
            if (in == MenuInput::Select) {
                mp_open_rules(f, lobby);
            } else if (in == MenuInput::Left && last_taken(lobby.taken) >= 0) {
                // Left: the seats, across from it, on the seat lit before (else the last pilot's,
                // as Up from the buttons; #378, owner 2026-12-17).
                f.lobby_on_rules = false;
                f.lobby_in_list = true;
                if (f.lobby_pilot < 0 || f.lobby_pilot >= lobby.seats) {
                    f.lobby_pilot = last_taken(lobby.taken);
                }
            } else if (in == MenuInput::Down) {
                f.lobby_on_rules = false; // back to the button lit before, if it still can be
                if (!lobby_button_open(f.lobby_button, lobby)) {
                    f.lobby_button = kLobbyLeave;
                }
            } else if (in == MenuInput::Back) {
                return ask_leave(f); // (#377)
            }
            return MpAction::None;
        }
        if (in == MenuInput::Select) {
            return lobby_select(f, lobby);
        }
        f.lobby_confirm = -1; // anything but the second press asks again
        if (in == MenuInput::Back) {
            return ask_leave(f); // LEAVE THE GAME? first (owner, #377)
        }
        if (in == MenuInput::Up && f.lobby_button >= kLobbyKick) {
            // Up from the right-hand buttons: GAME RULES, over them (owner, 2026-12-15).
            f.lobby_on_rules = true; // (the button stays lit underneath, for Down)
            return MpAction::None;
        }
        if (in == MenuInput::Up && last_taken(lobby.taken) >= 0) {
            // Up from the buttons: the pilot list, on the seat lit (or the last pilot's); a
            // player's too, to look (#378).
            f.lobby_in_list = true;
            if (f.lobby_pilot < 0 || f.lobby_pilot >= lobby.seats) {
                f.lobby_pilot = last_taken(lobby.taken);
            }
            return MpAction::None;
        }
        if (in == MenuInput::Left || in == MenuInput::Right || in == MenuInput::Up ||
            in == MenuInput::Down) {
            const int dir = in == MenuInput::Left || in == MenuInput::Up ? -1 : 1;
            f.lobby_button = step_rows(f.lobby_button, dir, kLobbyButtons,
                                       [&lobby](int b) { return lobby_button_open(b, lobby); });
        }
        return MpAction::None;
    case MpPage::GiveSave:
    case MpPage::IpPilots:
        return pick_input(f, in);
    case MpPage::IpList:
        return ip_list_input(f, in);
    case MpPage::IpAdd:
        if (in == MenuInput::Left || in == MenuInput::Right) {
            f.ip_add_button = in == MenuInput::Left ? 0 : 1;
        } else if (in == MenuInput::Select && f.ip_add_button == 0) {
            return ip_add_ok(f);
        } else if (in == MenuInput::Select || in == MenuInput::Back) {
            f.page = MpPage::IpList;
        }
        return MpAction::None;
    case MpPage::Players:
        return players_input(f, in, lobby);
    case MpPage::Rules: {
        // The host changes the co-op save's rules until its first battle, and the runway's between
        // battles after it (kept in its save.txt), which go to the lobby; a player's page only
        // reads the host's.
        GameRules shown = lobby.rules;
        const RulesDo did =
            rules_input(f.rules_page, lobby_rules_ctx(lobby), shown, in, f.rules_area);
        if (did == RulesDo::Back) {
            f.page = MpPage::Lobby;
        } else if (did == RulesDo::Changed && lobby.host) {
            f.settings.rules = shown;
            return MpAction::RulesChanged;
        }
        return MpAction::None;
    }
    case MpPage::CoopSaves: // the slot list's own keys (design/coop_saves.md)
        return coop_act(f, slot_input(f.coop, in));
    case MpPage::BotFill:
        return bot_fill_input(f, in);
    case MpPage::BotPanel:
        return bot_panel_input(f, in, lobby);
    case MpPage::LeaveAsk:
        return leave_input(f, in);
    case MpPage::ServerEdit:
        return server_input(f, in);
    case MpPage::ServerRemove:
        return remove_input(f, in);
    }
    return MpAction::None;
}

void mp_deselect(MpFront& f) noexcept {
    f.selected_box = 0;
    f.coop.selected = false;
}

void mp_tab(MpFront& f) noexcept {
    mp_deselect(f);
    if (f.page == MpPage::ServerEdit) { // on to the next line (or OK, or BACK), and round
        f.server_row =
            f.server_row == kServerName ? static_cast<int>(kServerAddress)
            : f.server_row == kServerAddress
                ? (server_ok(f) ? static_cast<int>(kServerOk) : static_cast<int>(kServerBack))
                : static_cast<int>(kServerName);
        return;
    }
    if (f.page != MpPage::Join) {
        return;
    }
    if (f.join_focus == JoinFocus::Address) {
        if (!f.servers.empty()) {
            f.join_focus = JoinFocus::List;
            f.join_typed = false;
        }
    } else {
        f.join_focus = JoinFocus::Address;
        f.join_typed = true;
    }
    show_lit(f);
}

MpAction mp_type(MpFront& f, std::string_view text) {
    const bool all = mp_selected(f); // highlighted: the text goes in its place
    bool any = false;
    MpAction done = MpAction::None;
    switch (f.page) {
    case MpPage::Name:
        any = field_type(f.name, text, all);
        break;
    case MpPage::CoopSaves: // a save's name, as a slot's is typed
        slot_type(f.coop, text);
        break;
    case MpPage::Password:
        any = field_type(f.password, text, all);
        break;
    case MpPage::Join:
        if (f.join_focus == JoinFocus::Address && field_type(f.address, text, all)) {
            f.join_typed = true;
            any = true;
        }
        break;
    case MpPage::ServerEdit:
        if (f.server_row == kServerName) {
            any = field_type(f.server_name, text, all);
        } else if (f.server_row == kServerAddress) {
            any = field_type(f.server_address, text, all);
        }
        break;
    case MpPage::Host:
        if (f.host_row == kHostPassword) {
            TextField p{FieldKind::Password, f.settings.password};
            any = field_type(p, text, all);
            f.settings.password = p.text;
        } else if (f.host_row == kHostPort) {
            int port = all ? 0 : f.settings.port;
            for (const char c : text) {
                const int next = port * 10 + (c - '0');
                if (c >= '0' && c <= '9' && next <= 65535) {
                    port = next;
                    any = true;
                }
            }
            f.settings.port = any ? port : f.settings.port;
        }
        done = any ? MpAction::HostSaved : MpAction::None;
        break;
    case MpPage::IpAdd:
        any = field_type(f.ip_typed, text, all);
        break;
    default:
        break;
    }
    if (any) {
        f.selected_box = 0;
    }
    return done;
}

namespace {

// The box being typed into, by its page and, where a page has several, its row (0 for none).
int typed_box(const MpFront& f) noexcept {
    if (!mp_typing(f)) {
        return 0;
    }
    const int row = f.page == MpPage::Host         ? f.host_row
                    : f.page == MpPage::ServerEdit ? f.server_row
                                                   : 0;
    return (static_cast<int>(f.page) + 1) * 100 + row;
}

// What's in the box being typed into ("" for none).
std::string typed_text(const MpFront& f) {
    if (f.page == MpPage::CoopSaves) {
        return f.coop.mode == SlotMode::Naming ? f.coop.text : std::string{};
    }
    if (f.page == MpPage::Host) {
        return f.host_row == kHostPassword                      ? f.settings.password
               : f.host_row == kHostPort && f.settings.port > 0 ? std::to_string(f.settings.port)
                                                                : std::string{};
    }
    const TextField* field = mp_field(f);
    return field != nullptr ? field->text : std::string{};
}

MpAction backspace_once(MpFront& f) {
    switch (f.page) {
    case MpPage::Name:
        field_backspace(f.name);
        break;
    case MpPage::CoopSaves:
        slot_backspace(f.coop);
        break;
    case MpPage::Password:
        field_backspace(f.password);
        break;
    case MpPage::Join:
        if (f.join_focus == JoinFocus::Address) {
            field_backspace(f.address);
            f.join_typed = true;
        }
        break;
    case MpPage::ServerEdit:
        if (f.server_row == kServerName) {
            field_backspace(f.server_name);
        } else if (f.server_row == kServerAddress) {
            field_backspace(f.server_address);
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
    case MpPage::IpAdd:
        field_backspace(f.ip_typed);
        break;
    default:
        break;
    }
    return MpAction::None;
}

} // namespace

MpAction mp_backspace(MpFront& f) {
    if (!mp_selected(f)) {
        return backspace_once(f);
    }
    MpAction done = MpAction::None;
    while (!typed_text(f).empty()) {
        done = backspace_once(f);
    }
    f.selected_box = 0;
    return done;
}

void mp_select_all(MpFront& f) {
    if (f.page == MpPage::CoopSaves) {
        slot_select_all(f.coop);
    } else {
        f.selected_box = typed_text(f).empty() ? 0 : typed_box(f);
    }
}

bool mp_selected(const MpFront& f) noexcept {
    if (f.page == MpPage::CoopSaves) {
        return f.coop.mode == SlotMode::Naming && f.coop.selected;
    }
    return f.selected_box != 0 && f.selected_box == typed_box(f);
}

std::string mp_copy(const MpFront& f) {
    const bool secret =
        f.page == MpPage::Password || (f.page == MpPage::Host && f.host_row == kHostPassword);
    return secret ? std::string{} : typed_text(f);
}

MpAction mp_paste(MpFront& f, std::string_view clipboard) {
    const std::string_view line = paste_line(clipboard);
    if (f.page == MpPage::Host && f.host_row == kHostPort &&
        line.find_first_not_of("0123456789") != std::string_view::npos) {
        return MpAction::None; // an address, say: its digits aren't a port
    }
    return mp_type(f, line);
}

bool mp_typing(const MpFront& f) noexcept {
    switch (f.page) {
    case MpPage::Name:
    case MpPage::Password:
    case MpPage::IpAdd:
        return true;
    case MpPage::CoopSaves:
        return f.coop.mode == SlotMode::Naming;
    case MpPage::Join:
        return f.join_focus == JoinFocus::Address;
    case MpPage::ServerEdit:
        return f.server_row == kServerName || f.server_row == kServerAddress;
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
    case MpPage::IpAdd:
        return &f.ip_typed;
    case MpPage::Join:
        return f.join_focus == JoinFocus::Address ? &f.address : nullptr;
    case MpPage::ServerEdit:
        return f.server_row == kServerName      ? &f.server_name
               : f.server_row == kServerAddress ? &f.server_address
                                                : nullptr;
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
    case MpPage::GiveSave:
        return MpScreen::GiveSave;
    case MpPage::IpList:
        return MpScreen::IpList;
    case MpPage::IpAdd:
        return MpScreen::IpAdd;
    case MpPage::IpPilots:
        return MpScreen::IpPilots;
    case MpPage::Players:
        return MpScreen::Players;
    case MpPage::Rules:
        return MpScreen::Rules; // over the lobby (#361)
    case MpPage::CoopSaves:
        return MpScreen::CoopSaves;
    case MpPage::BotFill: // over the lobby (#361 step 3)
        return MpScreen::BotFill;
    case MpPage::BotPanel: // (a reopened bot's draws the same: DONE and REMOVE, by bot_new)
        return MpScreen::BotPanel;
    case MpPage::LeaveAsk: // over the lobby (#377)
        return MpScreen::LeaveAsk;
    case MpPage::ServerEdit: // over Join (#388): ADD A SERVER's or EDIT SERVER's, by server_new
        return MpScreen::ServerEdit;
    case MpPage::ServerRemove:
        return MpScreen::ServerRemove;
    }
    return MpScreen::Menu;
}

MpSample front_sample(const MpFront& f, const Lobby* lobby, int you) {
    MpSample m;
    m.version = f.version;
    m.selected = mp_selected(f);
    m.name = f.name;
    m.name_button = f.name_button;
    m.address = f.address;
    m.password = f.password;
    m.menu_row = f.menu_row;
    m.settings = f.settings;
    m.host_row = f.host_row;
    m.lan_address.clear();
    m.servers = f.servers;
    m.join_row = f.join_row;
    m.join_top = f.join_top;
    m.join_focus = static_cast<int>(f.join_focus);
    m.join_typed = f.join_typed;
    m.server_name = f.server_name; // ADD A SERVER / EDIT SERVER, and REMOVE's prompt (#388)
    m.server_address = f.server_address;
    m.server_row = f.server_row;
    m.server_new = f.server_editing < 0;
    m.remove_button = f.remove_button;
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
    m.lobby_in_list = f.lobby_in_list;
    m.lobby_button = f.lobby_button;
    m.lobby_on_rules = f.lobby_on_rules;
    m.coop = f.coop; // Host game's co-op saves (design/coop_saves.md)
    m.you = 0;
    m.you_ready = false;
    m.lobby_says.clear();
    // The bot's prompt and panel (#361 step 3).
    m.fill_button = f.fill_button;
    m.bot_name = f.bot_name;
    m.bot = f.bot_setup;
    m.bot_plane = f.bot_plane;
    m.bot_row = f.bot_row;
    m.bot_new = f.bot_new;
    m.leave_button = f.leave_button; // the leave prompt's (#377)
    const bool over_lobby = f.page == MpPage::Lobby || f.page == MpPage::GiveSave ||
                            f.page == MpPage::Rules || f.page == MpPage::BotFill ||
                            f.page == MpPage::BotPanel || f.page == MpPage::LeaveAsk;
    if (lobby != nullptr && over_lobby) {
        m.settings = lobby->settings;
        m.rules = lobby->settings.rules; // the summary, and the page (#361)
        m.rules_page = f.rules_page;
        m.rules_read_only = you != 0 || f.rules_locked; // fixed since its save's first battle
        m.rules_fixed_later = you == 0 && !f.rules_locked;
        m.rules_host_locked = you == 0 && f.rules_locked;
        m.players = lobby_players(*lobby); // every seat, in seat order (#361 step 3)
        m.countdown_s = lobby->countdown_s;
        const bool bot_page = f.page == MpPage::BotFill || f.page == MpPage::BotPanel;
        const int lit = bot_page ? f.bot_seat : f.lobby_pilot;
        for (std::size_t i = 0; i < m.players.size(); ++i) {
            const int seat = m.players[i].colour;
            m.you = seat == you && !m.players[i].empty ? static_cast<int>(i) : m.you;
            m.lobby_row = seat == lit ? static_cast<int>(i) : m.lobby_row;
        }
        const LobbyView v = lobby_view_of(f, lobby, you, you == 0);
        m.you_ready = v.ready;
        m.lobby_says = bot_page || f.page == MpPage::LeaveAsk ? std::string() : lobby_hint(f, v);
    }
    // The host's lists (#338 PR 7).
    for (const IpEntry& e : shown_list(f)) {
        m.ip_rows.push_back({e.pilot, e.ip, f.settings.whitelist ? "ALLOWED" : "BANNED", false});
    }
    m.ip_row = f.ip_row;
    m.ip_top = f.ip_top;
    m.ip_button = f.ip_button;
    m.ip_typed = f.ip_typed;
    m.ip_add_button = f.ip_add_button;
    m.pick_title = f.pick_title;
    m.picks = f.picks;
    m.pick_row = f.pick_row;
    m.pick_top = f.pick_top;
    return m;
}

void players_onto(MpSample& m, const MpFront& f, const LobbyView& v) {
    // The pilots in the game now (a seat still coming down after its pilot left isn't one): the
    // rows drawn, and the rows the keys and the mouse go by.
    std::erase_if(m.scores, [&v](const ScoreRow& r) { return !taken(v.taken, r.colour); });
    m.players_row = -1;
    for (std::size_t i = 0; i < m.scores.size(); ++i) {
        m.players_row = m.scores[i].colour == f.players_seat ? static_cast<int>(i) : m.players_row;
    }
    m.players_button = f.players_button;
    const std::string who = fit_text(v.pilot_name, 16);
    if (f.players_confirm == kPlayersKick || f.players_confirm == kPlayersBan) {
        m.players_says =
            (f.players_confirm == kPlayersKick ? "KICK " : "BAN ") + who + "? PRESS AGAIN";
    } else if (taken(v.bots, f.players_seat)) {
        m.players_says.clear(); // no line for a bot lit (owner, 2026-12-14)
    } else if (v.pilot <= 0) {
        m.players_says = "UP/DOWN: A PILOT (NOT YOU)";
    } else if (f.players_button == kPlayersBan) {
        m.players_says = "Send " + who + " away, and keep them out.";
    } else if (f.players_button == kPlayersKick) {
        m.players_says = "Send " + who + " away; they can join again.";
    } else {
        m.players_says = who + ": KICK OR BAN BELOW";
    }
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

// Join (#388, owner: ADD, EDIT and REMOVE beside the list): the list's panel, 80 px narrower than
// the screen's margins for the column of buttons, 8 px to its right.
constexpr float kSideW = 72.0f;
constexpr float kSideGap = 8.0f;

MpBox mp_join_list(int view_w) noexcept {
    return {24.0f, 56.0f, static_cast<float>(view_w) - 48.0f - kSideW - kSideGap, 76.0f};
}

MpBox mp_join_game(int view_w, int i) noexcept {
    const MpBox list = mp_join_list(view_w);
    return {list.x, 58.0f + static_cast<float>(i) * 14.0f, list.w, 13.0f};
}

MpBox mp_join_address() noexcept {
    return {24.0f, 158.0f, 42.0f * kGlyphPx, 16.0f}; // (under the lit server's address line)
}

MpBox mp_join_button(int view_w, JoinFocus b) noexcept {
    switch (b) {
    case JoinFocus::Refresh:
        return {96.0f, 184.0f, 80.0f, 16.0f};
    case JoinFocus::Back:
        return {184.0f, 184.0f, 64.0f, 16.0f};
    case JoinFocus::Add:
    case JoinFocus::Edit:
    case JoinFocus::Remove: {
        const MpBox list = mp_join_list(view_w);
        return {list.x + list.w + kSideGap,
                list.y + 2.0f + static_cast<float>(side_index(b)) * 20.0f, kSideW, 16.0f};
    }
    default:
        return {24.0f, 184.0f, 64.0f, 16.0f};
    }
}

// ADD A SERVER / EDIT SERVER: wide enough for a whole address (40 characters) in its line.
MpBox mp_server_dialog(int view_w, int view_h) noexcept {
    return mp_dialog(view_w, view_h, 360.0f, 112.0f);
}

MpBox mp_server_field(int view_w, int view_h, int row) noexcept {
    const MpBox d = mp_server_dialog(view_w, view_h);
    return {d.x + 10.0f, d.y + (row == kServerName ? 32.0f : 62.0f), d.w - 20.0f, 16.0f};
}

// REMOVE <NAME>? (a name of up to 24): as wide as the host's leave prompt, and laid out as it is.
MpBox mp_remove_dialog(int view_w, int view_h) noexcept {
    return mp_dialog(view_w, view_h, 296.0f, 56.0f);
}

MpBox mp_remove_button(int view_w, int view_h, int b) noexcept {
    const MpBox d = mp_remove_dialog(view_w, view_h);
    const float left = d.x + std::floor((d.w - 64.0f - 8.0f - 64.0f) * 0.5f);
    return {left + (b == 0 ? 0.0f : 72.0f), d.y + d.h - 26.0f, 64.0f, 16.0f};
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
    if (page == MpPage::Password || page == MpPage::IpAdd) { // (ADD IP is laid out alike)
        const MpBox d = mp_dialog(view_w, view_h, 260.0f, 90.0f);
        return {d.x + d.w * 0.5f + (b == 0 ? -70.0f : 6.0f), d.y + 58.0f, 64.0f, 16.0f};
    }
    if (page == MpPage::Joining) {
        const MpBox d = mp_dialog(view_w, view_h, 260.0f, 64.0f);
        return {d.x + d.w * 0.5f - 40.0f, d.y + 40.0f, 80.0f, 16.0f};
    }
    if (page == MpPage::ServerEdit) { // OK and BACK under its two lines (#388)
        const MpBox d = mp_server_dialog(view_w, view_h);
        return {d.x + d.w * 0.5f + (b == 0 ? -70.0f : 6.0f), d.y + 88.0f, 64.0f, 16.0f};
    }
    const MpBox d = mp_dialog(view_w, view_h, 340.0f, 84.0f); // a notice's OK
    return {d.x + d.w * 0.5f - 32.0f, d.y + 56.0f, 64.0f, 16.0f};
}

MpBox mp_lobby_rules(int view_w) noexcept {
    // Across the settings panel (game/mp_view.cpp: 298 px in, 10 px from the right), under its
    // three rows.
    return {304.0f, 96.0f, static_cast<float>(view_w) - 320.0f, 14.0f};
}

void mp_wheel(MpFront& f, int notches, const LobbyView& lobby) {
    if (f.page == MpPage::Rules) {
        rules_wheel(f.rules_page, lobby_rules_ctx(lobby), lobby.rules, notches, f.rules_area);
    } else if (f.page == MpPage::Join) {
        // Join's saved servers scroll (#388, owner 2026-12-18); the lit one stays lit, out of
        // sight or not (as GAME RULES', owner), and the keys bring it back into view.
        const int n = server_count(f);
        f.join_top = std::clamp(f.join_top + notches, 0, std::max(0, n - kMpListShown));
    }
}

MpBox mp_lobby_button(int b) noexcept {
    // READY, HANGAR, START, KICK, BAN, SAVE, LEAVE (SAVE joined them in #338 PR 7).
    constexpr MpBox kButtons[kLobbyButtons] = {
        {12.0f, 206.0f, 60.0f, 16.0f},  {79.0f, 206.0f, 68.0f, 16.0f},
        {154.0f, 206.0f, 60.0f, 16.0f}, {221.0f, 206.0f, 52.0f, 16.0f},
        {280.0f, 206.0f, 44.0f, 16.0f}, {331.0f, 206.0f, 52.0f, 16.0f},
        {390.0f, 206.0f, 60.0f, 16.0f},
    };
    return kButtons[std::clamp(b, 0, kLobbyButtons - 1)];
}

MpBox mp_lobby_pilot(int i) noexcept {
    return {12.0f, 63.0f + static_cast<float>(i) * 13.0f, 278.0f, 12.0f};
}

MpBox mp_fill_dialog(int view_w, int view_h) noexcept {
    return mp_dialog(view_w, view_h, 200.0f, 56.0f);
}

MpBox mp_fill_button(int view_w, int view_h, int b) noexcept {
    // YES and NO side by side, 8 px apart, centred (the step-1 mock-up's places).
    const MpBox d = mp_fill_dialog(view_w, view_h);
    const float left = d.x + std::floor((d.w - 64.0f - 8.0f - 64.0f) * 0.5f);
    return {left + (b == 0 ? 0.0f : 72.0f), d.y + 30.0f, 64.0f, 16.0f};
}

MpBox mp_leave_dialog(int view_w, int view_h, bool host) noexcept {
    // The host's a line taller for what closing does, and wide enough for it (33 characters, with
    // 16 px either side).
    return host ? mp_dialog(view_w, view_h, 296.0f, 66.0f)
                : mp_dialog(view_w, view_h, 200.0f, 56.0f);
}

MpBox mp_leave_button(int view_w, int view_h, bool host, int b) noexcept {
    // YES and NO side by side, 8 px apart, centred, 10 px above the box's foot (as ADD A BOT?'s).
    const MpBox d = mp_leave_dialog(view_w, view_h, host);
    const float left = d.x + std::floor((d.w - 64.0f - 8.0f - 64.0f) * 0.5f);
    return {left + (b == 0 ? 0.0f : 72.0f), d.y + d.h - 26.0f, 64.0f, 16.0f};
}

void mp_battle_started(MpFront& f) noexcept {
    if (f.page == MpPage::LeaveAsk) {
        f.page = MpPage::Lobby;
    }
}

MpBox mp_bot_dialog(int view_w, int view_h) noexcept {
    return mp_dialog(view_w, view_h, 320.0f, 140.0f);
}

MpBox mp_bot_row(int view_w, int view_h, int row) noexcept {
    const MpBox d = mp_bot_dialog(view_w, view_h);
    return {d.x + 8.0f, d.y + 24.0f + static_cast<float>(row) * 13.0f, d.w - 16.0f, 12.0f};
}

MpBox mp_bot_button(int view_w, int view_h, bool fresh, int row) noexcept {
    // ADD BOT (72) and CANCEL (64), or DONE (64) and REMOVE (72), 8 px apart, centred.
    const MpBox d = mp_bot_dialog(view_w, view_h);
    const float a = fresh ? 72.0f : 64.0f;
    const float b = fresh ? 64.0f : 72.0f;
    const float left = d.x + std::floor((d.w - a - 8.0f - b) * 0.5f);
    return row == kBotOk ? MpBox{left, d.y + 114.0f, a, 16.0f}
                         : MpBox{left + a + 8.0f, d.y + 114.0f, b, 16.0f};
}

MpBox mp_ip_row(int view_w, int i) noexcept {
    return {24.0f, 64.0f + static_cast<float>(i) * 13.0f, static_cast<float>(view_w) - 48.0f,
            12.0f};
}

MpBox mp_ip_button(int b) noexcept {
    constexpr MpBox kButtons[kIpButtons] = {{24.0f, 184.0f, 72.0f, 16.0f},
                                            {104.0f, 184.0f, 72.0f, 16.0f},
                                            {184.0f, 184.0f, 88.0f, 16.0f},
                                            {280.0f, 184.0f, 64.0f, 16.0f}};
    return kButtons[std::clamp(b, 0, kIpButtons - 1)];
}

namespace {
MpBox pick_dialog(int view_w, int view_h) noexcept {
    return mp_dialog(view_w, view_h, 300.0f,
                     24.0f + static_cast<float>(kPicksShown) * 13.0f + 30.0f);
}
} // namespace

MpBox mp_pick_row(int view_w, int view_h, int i) noexcept {
    const MpBox d = pick_dialog(view_w, view_h);
    if (i >= kPicksShown) { // CANCEL
        return {d.x + d.w * 0.5f - 40.0f, d.y + d.h - 22.0f, 80.0f, 16.0f};
    }
    return {d.x + 8.0f, d.y + 22.0f + static_cast<float>(i) * 13.0f, d.w - 16.0f, 12.0f};
}

MpBox mp_ip_add_field(int view_w, int view_h) noexcept {
    return mp_password_field(view_w, view_h); // laid out as the password's
}

MpBox mp_players_panel(int view_w, int rows) noexcept {
    // Thinner (owner, 2026-12-14, #361): its three buttons and a little room. And tight at the
    // bottom: 6 px under the buttons (the view adds a line while it has something to say).
    constexpr float kW = 232.0f;
    return {std::floor((static_cast<float>(view_w) - kW) * 0.5f), 40.0f, kW,
            62.0f + static_cast<float>(rows) * 13.0f};
}

MpBox mp_players_row(int view_w, int rows, int i) noexcept {
    const MpBox p = mp_players_panel(view_w, rows);
    return {p.x + 8.0f, p.y + 32.0f + static_cast<float>(i) * 13.0f, p.w - 16.0f, 12.0f};
}

MpBox mp_players_button(int view_w, int rows, int b) noexcept {
    const MpBox p = mp_players_panel(view_w, rows);
    const float x = p.x + (p.w - (3.0f * 64.0f + 2.0f * 8.0f)) * 0.5f;
    return {x + static_cast<float>(b) * 72.0f,
            p.y + 36.0f + static_cast<float>(rows) * 13.0f + 4.0f, 64.0f, 16.0f};
}

MpBox mp_summary_panel(int view_w, int rows, bool vault) noexcept {
    constexpr float kW = 468.0f;
    return {std::floor((static_cast<float>(view_w) - kW) * 0.5f), 34.0f, kW,
            76.0f + static_cast<float>(rows + (vault ? 1 : 0)) * 13.0f};
}

MpBox mp_summary_button(int view_w, int rows, bool vault) noexcept {
    const MpBox p = mp_summary_panel(view_w, rows, vault);
    return {p.x + p.w * 0.5f - 64.0f, p.y + p.h - 22.0f, 128.0f, 16.0f};
}

MpAction mp_point(MpFront& f, float x, float y, bool click, int clicks, const LobbyView& lobby,
                  int view_w, int view_h) {
    if (click) {
        mp_deselect(f);
    }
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
            if (!was_lit) {
                mp_deselect(f); // off the box: coming back doesn't light it again
            }
            if (!click) {
                return MpAction::None;
            }
            if (r == kHostOpen || r == kHostBack) {
                return host_select(f);
            }
            if (r == kHostIpList && x < box.x + box.w * 0.5f) {
                // A click on its name opens the list; on its value, the mode switches (owner,
                // 2026-12-13).
                ip_to_list(f);
                return MpAction::IpList;
            }
            if (!was_lit || typed_row(r)) {
                return MpAction::None; // the first click lights it
            }
            // On the lit row, a click on or around its "<" steps back, elsewhere on (its name too:
            // a stray click never steps a setting back; as the Options rows, arrow_dir).
            const std::vector<SettingRow> rows = host_rows(f.settings);
            const float value_w =
                static_cast<float>(rows[static_cast<std::size_t>(r)].value.size() + 4) * kGlyphPx;
            const float left = box.x + box.w - 4.0f - value_w;
            const int dir = x >= left - kGlyphPx && x < left + 2.0f * kGlyphPx ? -1 : 1;
            return change_setting(f.settings, r, dir) ? MpAction::HostSaved : MpAction::None;
        }
        return MpAction::None;
    case MpPage::Join:
        for (int i = 0; i < kMpListShown; ++i) {
            const int row = f.join_top + i;
            if (click && mp_join_game(view_w, i).contains(x, y) && row < server_count(f)) {
                // A click lights a server (any: EDIT and REMOVE take it), a double click joins it
                // (as the save list, owner, 2026-12-11).
                f.join_row = row;
                f.join_focus = JoinFocus::List;
                f.join_typed = false;
                return clicks >= 2 ? join_game(f, row) : MpAction::None;
            }
        }
        if (click && mp_join_address().contains(x, y)) {
            f.join_focus = JoinFocus::Address;
            f.join_typed = true;
            return MpAction::None;
        }
        for (const JoinFocus b : {JoinFocus::Join, JoinFocus::Refresh, JoinFocus::Back,
                                  JoinFocus::Add, JoinFocus::Edit, JoinFocus::Remove}) {
            const bool greyed = (b == JoinFocus::Join && !join_can_join(f)) ||
                                (on_side(b) && !join_side_open(f, b));
            if (!mp_join_button(view_w, b).contains(x, y) || greyed) {
                continue; // a greyed button doesn't light
            }
            // Pointing lights a button only once the keys are among them (those under the line,
            // or those beside the list): it never takes the focus off the list or the line being
            // typed; a click does.
            const bool among =
                on_side(b) ? on_side(f.join_focus)
                           : f.join_focus >= JoinFocus::Join && f.join_focus <= JoinFocus::Back;
            if (among || click) {
                f.join_focus = b;
            }
            if (click) {
                return join_select(f);
            }
        }
        return MpAction::None;
    case MpPage::ServerEdit: // its lines take the keys on a click; OK and BACK light by pointing
        for (const int row : {static_cast<int>(kServerName), static_cast<int>(kServerAddress)}) {
            if (click && mp_server_field(view_w, view_h, row).contains(x, y)) {
                f.server_row = row;
                return MpAction::None;
            }
        }
        for (const int b : {0, 1}) {
            if (!mp_dialog_button(view_w, view_h, f.page, b).contains(x, y) ||
                (b == 0 && !server_ok(f))) {
                continue; // a greyed OK doesn't light
            }
            const bool among = f.server_row >= kServerOk;
            if (among || click) {
                f.server_row = b == 0 ? kServerOk : kServerBack;
            }
            if (click) {
                return server_input(f, MenuInput::Select);
            }
        }
        return MpAction::None;
    case MpPage::ServerRemove:
        for (const int b : {0, 1}) {
            if (mp_remove_button(view_w, view_h, b).contains(x, y)) {
                f.remove_button = b;
                if (click) {
                    return remove_input(f, MenuInput::Select);
                }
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
    case MpPage::Lobby: {
        // The host's click on a seat (the list is in seat order): a pilot lit for KICK, BAN and
        // SAVE (#338 PR 7); a free seat asks ADD A BOT?, a bot's opens its panel (#361 step 3).
        // A player's click lights the seat to look, the keys in the list (#378).
        for (int s = 0; s < lobby.seats; ++s) {
            if (click && mp_lobby_pilot(s).contains(x, y)) {
                f.lobby_pilot = s;
                f.lobby_in_list = !lobby.host;
                f.lobby_on_rules = false;
                f.lobby_confirm = -1;
                return open_seat(f, lobby, s); // (nothing for a player)
            }
        }
        if (mp_lobby_rules(view_w).contains(x, y)) { // GAME RULES (#361)
            f.lobby_on_rules = true;
            f.lobby_in_list = false;
            f.lobby_confirm = -1;
            if (click) {
                mp_open_rules(f, lobby);
            }
            return MpAction::None;
        }
        for (int b = 0; b < kLobbyButtons; ++b) {
            if (mp_lobby_button(b).contains(x, y) && lobby_button_open(b, lobby)) {
                if (f.lobby_button != b) {
                    f.lobby_confirm = -1;
                }
                f.lobby_button = b;
                f.lobby_in_list = false;
                f.lobby_on_rules = false;
                if (click) {
                    return lobby_select(f, lobby);
                }
            }
        }
        return MpAction::None;
    }
    case MpPage::CoopSaves: { // as the slot list's mouse (game/main.cpp slots_event)
        SlotList& l = f.coop;
        switch (l.mode) {
        case SlotMode::Browse: {
            // Pointing lights only a button; a click lights a save, a double click plays it.
            const int b = slot_button_at(view_w, view_h, x, y);
            slot_mouse_moved(l, b);
            if (!click) {
                return MpAction::None;
            }
            if (const int row = slot_row_at(l, view_w, view_h, x, y); row >= 0) {
                return coop_act(f, slot_click_row(l, row, clicks));
            }
            return b >= 0 ? coop_act(f, slot_press(l, b)) : MpAction::None;
        }
        case SlotMode::ConfirmDelete:
        case SlotMode::WarnOlder:
            if (const int c = slot_choice_at(view_w, view_h, x, y); c >= 0) {
                slot_point_choice(l, c);
                if (click) {
                    return coop_act(f, slot_choose(l, c));
                }
            }
            return MpAction::None;
        case SlotMode::Blocked:
            return click ? coop_act(f, slot_choose(l, 1)) : MpAction::None;
        case SlotMode::Naming:
            return MpAction::None; // Enter or Esc
        }
        return MpAction::None;
    }
    case MpPage::BotFill: // ADD A BOT? (#361 step 3)
        for (int b = 0; b < 2; ++b) {
            if (mp_fill_button(view_w, view_h, b).contains(x, y)) {
                f.fill_button = b;
                if (click) {
                    return bot_fill_input(f, MenuInput::Select);
                }
            }
        }
        return MpAction::None;
    case MpPage::LeaveAsk: // LEAVE THE GAME? (#377): pointing lights, a click chooses
        for (int b = 0; b < 2; ++b) {
            if (mp_leave_button(view_w, view_h, lobby.host, b).contains(x, y)) {
                f.leave_button = b;
                if (click) {
                    return leave_input(f, MenuInput::Select);
                }
            }
        }
        return MpAction::None;
    case MpPage::BotPanel: { // the bot's panel: pointing lights, a click chooses
        for (const int b : {static_cast<int>(kBotOk), static_cast<int>(kBotOther)}) {
            if (mp_bot_button(view_w, view_h, f.bot_new, b).contains(x, y)) {
                f.bot_row = b;
                return click ? bot_select(f) : MpAction::None;
            }
        }
        for (int r = kBotBehaviour; r <= kBotPlane; ++r) {
            const MpBox box = mp_bot_row(view_w, view_h, r);
            if (!box.contains(x, y)) {
                continue;
            }
            const bool was_lit = f.bot_row == r;
            f.bot_row = r;
            if (click && was_lit) {
                // On the lit row, a click on or around its "<" steps back, elsewhere on (as Host
                // setup's rows; PLANE's always on, round the players).
                const std::string value = r == kBotBehaviour
                                              ? bot_behaviour_name(f.bot_setup.behaviour)
                                          : r == kBotSkill ? bot_skill_name(f.bot_setup.skill)
                                                           : "";
                int dir = 1;
                if (!value.empty()) {
                    const float value_w = static_cast<float>(value.size() + 4) * kGlyphPx;
                    const float left = box.x + box.w - 4.0f - value_w;
                    dir = x >= left - kGlyphPx && x < left + 2.0f * kGlyphPx ? -1 : 1;
                }
                bot_change(f, lobby, dir);
            }
            return MpAction::None;
        }
        return MpAction::None;
    }
    case MpPage::Rules: { // as the slot's page (core/rules_page.hpp), over the lobby
        GameRules shown = lobby.rules;
        const RulesContext ctx = lobby_rules_ctx(lobby);
        const std::vector<RuleLine> lines = rules_lines(ctx, shown);
        const int line = rules_hit(f.rules_page, lines, view_w, f.rules_area, x, y);
        if (!click) {
            rules_hover(f.rules_page, lines, line);
            return MpAction::None;
        }
        if (line < 0) {
            return MpAction::None;
        }
        const RulesDo did = rules_click(f.rules_page, ctx, shown, line, x, view_w, f.rules_area);
        if (did == RulesDo::Back) {
            f.page = MpPage::Lobby;
        } else if (did == RulesDo::Changed && lobby.host) {
            f.settings.rules = shown;
            return MpAction::RulesChanged;
        }
        return MpAction::None;
    }
    case MpPage::GiveSave:
    case MpPage::IpPilots: {
        // A click lights a row, a double click takes it (as the LAN list); CANCEL at once.
        if (mp_pick_row(view_w, view_h, kPicksShown).contains(x, y)) {
            f.pick_row = static_cast<int>(f.picks.size());
            return click ? pick_select(f) : MpAction::None;
        }
        for (int i = 0; i < kPicksShown; ++i) {
            const auto r = static_cast<std::size_t>(f.pick_top + i);
            if (click && r < f.picks.size() && !f.picks[r].off &&
                mp_pick_row(view_w, view_h, i).contains(x, y)) {
                f.pick_row = static_cast<int>(r);
                return clicks >= 2 ? pick_select(f) : MpAction::None;
            }
        }
        return MpAction::None;
    }
    case MpPage::IpList: {
        const auto n = static_cast<int>(shown_list(f).size());
        for (int i = 0; i < kIpRowsShown; ++i) {
            if (click && f.ip_top + i < n && mp_ip_row(view_w, i).contains(x, y)) {
                f.ip_row = f.ip_top + i;
                f.ip_button = -1;
                return MpAction::None;
            }
        }
        for (int b = 0; b < kIpButtons; ++b) {
            if (!mp_ip_button(b).contains(x, y) || (b == kIpRemove && n == 0)) {
                continue; // a greyed REMOVE doesn't light
            }
            f.ip_button = b;
            if (click) {
                return ip_select(f);
            }
        }
        return MpAction::None;
    }
    case MpPage::IpAdd:
        for (int b = 0; b < 2; ++b) {
            if (mp_dialog_button(view_w, view_h, f.page, b).contains(x, y) &&
                (b == 1 || ip_ok(f.ip_typed.text))) {
                f.ip_add_button = b;
                if (click) {
                    return mp_input(f, MenuInput::Select, lobby);
                }
            }
        }
        return MpAction::None;
    case MpPage::Players: { // (its rows are the pilots in the game, bots too, compacted)
        int rows = 0;
        for (int s = 0; s < 32; ++s) {
            rows += taken(lobby.taken, s) ? 1 : 0;
        }
        int row = 0;
        for (int s = 0; s < 32; ++s) {
            if (!taken(lobby.taken, s)) {
                continue;
            }
            if (click && mp_players_row(view_w, rows, row).contains(x, y)) {
                f.players_seat = s;
                f.players_button = -1;
                f.players_confirm = -1;
                return MpAction::None;
            }
            ++row;
        }
        for (int b = 0; b < kPlayersButtons; ++b) {
            if (!mp_players_button(view_w, rows, b).contains(x, y) || !players_open(f, b, lobby)) {
                continue;
            }
            if (f.players_button != b) {
                f.players_confirm = -1;
            }
            f.players_button = b;
            if (click) {
                return players_input(f, MenuInput::Select, lobby);
            }
        }
        return MpAction::None;
    }
    }
    return MpAction::None;
}

} // namespace wof
