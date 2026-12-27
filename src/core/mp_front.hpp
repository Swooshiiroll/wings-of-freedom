#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/ip_list.hpp"
#include "core/lobby.hpp"
#include "core/menu.hpp"
#include "core/mp_screens.hpp"

namespace wof {

// Multiplayer's screens in play (design/multiplayer.md, The screens; the approved mock-ups,
// core/mp_screens.hpp): which page shows, what's lit and typed, and what a key or a click does.
// No SDL: game/mp_view draws them, and the front end does what the actions say.

enum class MpPage : std::uint8_t {
    Name,     // your pilot name: the first time, or the menu's Pilot name
    Menu,     // the Multiplayer menu
    Host,     // host setup
    Join,     // the saved servers (#388) and an address
    Password, // joining a game with a password
    Joining,  // waiting for the host's answer
    Notice,   // why it didn't work: a refusal, no game there, the game lost
    Lobby,
    // The host's powers (#338 PR 7; design/multiplayer.md, The host's powers):
    GiveSave,  // the lobby's SAVE: a save kept here, for the pilot lit
    IpList,    // Host setup's IP list
    IpAdd,     // its ADD IP: one typed in
    IpPilots,  // its ADD PILOT: a pilot who has played here
    Players,   // the pause menu's PLAYERS, over the battle
    Rules,     // the lobby's GAME RULES (#361): the host's to change, a player's to read
    CoopSaves, // Host game's list of co-op saves (design/coop_saves.md), before Host setup
    // Bots (#361 step 3; design/bots_and_rules.md, Filling a seat), the host's, over the lobby:
    BotFill,  // a free seat lit: ADD A BOT? YES or NO (owner)
    BotPanel, // a bot's panel: a new one's (ADD BOT, CANCEL), or a bot's reopened (DONE, REMOVE)
    // The lobby's Esc, back or LEAVE (#377, owner 2026-12-17), over the lobby: LEAVE THE GAME?
    // (the host's CLOSE THE GAME?) YES or NO. Nothing leaves the lobby without it.
    LeaveAsk,
    // Join's saved servers (#388, owner 2026-12-18), over Join: ADD A SERVER or EDIT SERVER (a
    // name and an address), and REMOVE's REMOVE <NAME>? YES or NO, NO lit as it opens.
    ServerEdit,
    ServerRemove,
};

// The Multiplayer menu (owner, 2026-12-13: your pilot name is changed here).
enum MpMenuRow : int { kMpMenuHost, kMpMenuJoin, kMpMenuPilot, kMpMenuOptions, kMpMenuBack };
inline constexpr int kMpMenuRows = 5;

// (Host setup's rows, MpHostRow, are core/mp_screens.hpp's, beside host_rows.)

// The IP list's buttons, left to right.
enum MpIpButton : int { kIpRemove, kIpAdd, kIpPilot, kIpBack };
inline constexpr int kIpButtons = 4;
inline constexpr int kIpRowsShown = 8; // the most entries the list shows at once
inline constexpr int kPicksShown = 6;  // and SAVE's or ADD PILOT's list
// PLAYERS' buttons, left to right.
enum MpPlayersButton : int { kPlayersKick, kPlayersBan, kPlayersBack };
inline constexpr int kPlayersButtons = 3;

// Join: a server in the list, the address, a button under it, or one of the buttons beside the
// list (ADD, EDIT, REMOVE; #388, owner: beside it).
enum class JoinFocus : std::uint8_t { List, Address, Join, Refresh, Back, Add, Edit, Remove };
// ADD A SERVER / EDIT SERVER's rows: its two lines, then OK and BACK side by side.
enum MpServerRow : int { kServerName, kServerAddress, kServerOk, kServerBack };

// The lobby's buttons, left to right.
enum MpLobbyButton : int {
    kLobbyReady,
    kLobbyHangar,
    kLobbyStart,
    kLobbyKick,
    kLobbyBan,
    kLobbySave, // the host's: a save kept here for the pilot lit (#338 PR 7)
    kLobbyLeave,
};
inline constexpr int kLobbyButtons = 7;
// The Hangar in the lobby (and at base) comes with the multiplayer saves (#338, PR 6b).
inline constexpr bool kMpHangarOpen = kMpHangarWired;

struct MpFront {
    MpPage page = MpPage::Menu;
    // The box highlighted by Ctrl+A (#456), by its page and row (mp_selected; 0 for none). A co-op
    // save's name has its own (SlotList::selected).
    int selected_box = 0;
    bool first_name = false; // the name screen came before any name: its Back leaves Multiplayer
    int menu_row = kMpMenuHost;
    std::string pilot;                   // your name as kept (multiplayer.txt)
    TextField name{FieldKind::Name, ""}; // as typed on the name screen
    int name_button = 0;                 // OK (0) or BACK (1)
    LobbySettings settings;              // Host setup's
    int host_row = kHostMode;            // the first row (#361)
    std::string version; // this game's: a server of another version is greyed in the list
    // Join's saved servers (#388) in the order added, each with its status; the one lit (0 with
    // none), the first shown.
    std::vector<ServerRow> servers;
    int join_row = 0;
    int join_top = 0;
    JoinFocus join_focus = JoinFocus::List;
    bool join_typed = false; // JOIN takes the address typed, not the server lit
    // ADD A SERVER / EDIT SERVER: its lines, the row lit (MpServerRow), the server being edited
    // (-1: a new one); REMOVE's YES (0) or NO (1).
    TextField server_name{FieldKind::Name, ""};
    TextField server_address{FieldKind::Address, ""};
    int server_row = kServerName;
    int server_editing = -1;
    int remove_button = 1;
    TextField address{FieldKind::Address, ""};
    TextField password{FieldKind::Password, ""};
    std::string joining;      // the address being joined
    std::string joining_host; // its host's name, from the list ("" for a typed address)
    int dialog_button = 0;    // the password's JOIN (0) or BACK (1)
    std::string notice_title;
    std::string notice_why;
    std::string notice_advice;
    MpPage notice_back = MpPage::Join; // where the notice's OK goes
    int lobby_button = kLobbyReady;
    // The host's powers (#338 PR 7). The lobby's pilot list: the pilot lit, by seat (-1 none),
    // whether the keys are on the list (a player's too, to look: #378), and KICK or BAN pressed
    // once (it asks for a second press).
    int lobby_pilot = -1;
    bool lobby_in_list = false;
    int lobby_confirm = -1;
    // SAVE's and ADD PILOT's list (the game fills it as it opens): its title and rows, the one lit
    // (picks.size(): CANCEL), the first shown; SAVE's rows' saves (the game's own numbering).
    std::string pick_title;
    std::vector<ListRow> picks;
    int pick_row = 0;
    int pick_top = 0;
    std::vector<int> pick_saves;
    // The IP list (Host setup's): the lists themselves (kept in multiplayer.txt), the pilots who
    // have played here (ADD PILOT's), the entry lit, the first shown, the button lit (-1: the keys
    // are on the list), and ADD IP's line and button.
    IpList lists;
    std::vector<IpEntry> known;
    int ip_row = 0;
    int ip_top = 0;
    int ip_button = -1;
    TextField ip_typed{FieldKind::Address, ""};
    int ip_add_button = 0;
    // PLAYERS, over the battle: the pilot lit (by seat), the button lit (-1: the keys are on the
    // list), and KICK or BAN pressed once.
    int players_seat = -1;
    int players_button = -1;
    int players_confirm = -1;
    // The lobby's GAME RULES (#361): its button lit (the keys there, reached by Up from the
    // right-hand buttons, owner 2026-12-15) and the button Up came from; the page's lit line and
    // scroll, and its list's height (rules_area: the game sets it, by Navigation Tips); and, for a
    // player, the host changed the rules since they were Ready (the lobby says so).
    bool lobby_on_rules = false;
    RulesPage rules_page{};
    int rules_area = kRulesArea;
    bool rules_changed = false;
    // What a player last saw of the host's lobby: its rules, and whether they were Ready then.
    std::optional<GameRules> seen_rules;
    bool seen_ready = false;
    // Host game's co-op saves (design/coop_saves.md): the list (the slot list's own model), what
    // the game is to do with it, and whether the save hosted has its rules fixed (its first battle
    // has flown: the host then changes only the runway's, #481).
    SlotList coop;
    SlotAction coop_do;
    bool rules_locked = false;
    // Bots (#361 step 3): the seat being filled or set up; ADD A BOT?'s button (YES 0, NO 1); the
    // panel's bot (its callsign, setup and plane: the game fills them as it opens), its row lit
    // (kBotRows: BEHAVIOUR, SKILL, PLANE, then its two buttons), and whether it's new.
    int bot_seat = -1;
    int fill_button = 0;
    std::string bot_name;
    BotSetup bot_setup{};
    PlaneId bot_plane = PlaneId::P12E;
    int bot_row = 0;
    bool bot_new = true;
    // The leave prompt's button (#377): YES 0, NO 1, NO lit as it opens (owner).
    int leave_button = 1;
};
// The bot's panel's rows: its three settings, then its two buttons (ADD BOT and CANCEL, or DONE
// and REMOVE).
enum MpBotRow : int { kBotBehaviour, kBotSkill, kBotPlane, kBotOk, kBotOther };
inline constexpr int kBotRows = 5;

enum class MpAction : std::uint8_t {
    None,
    Title,        // out of Multiplayer, to the title
    NameSaved,    // the name screen's OK: keep `name` (multiplayer.txt)
    Options,      // the Options menu, over the Multiplayer menu
    HostSaved,    // host setup changed: keep it (multiplayer.txt)
    OpenLobby,    // host a game with `settings`
    Join,         // join `joining`, with `password`
    Refresh,      // ask the saved servers again, at once
    ServersSaved, // a saved server added, changed or removed: keep them (servers.txt, #388)
    CancelJoin,   // stop joining
    Ready,        // Ready, or not
    Start,        // the host starts the battle now
    Leave,        // out of the lobby, its prompt's YES (the host's closes the game for everyone)
    Hangar,       // the Hangar on your multiplayer save (PR 6b)
    // The host's powers (#338 PR 7):
    Kick,         // send away the pilot lit (the lobby's, or PLAYERS')
    Ban,          // and ban them
    SaveList,     // SAVE: the game fills `picks` with the saves kept here, then GiveSave shows
    GiveSave,     // SAVE's save picked: pick_saves[pick_row] goes to the pilot lit
    IpList,       // Host setup's IP LIST: the game fills `known`, then the IP list shows
    PlayersBack,  // PLAYERS' BACK: back to the pause menu
    RulesChanged, // the host changed a game rule (`settings.rules`): to the lobby, and keep it
    CoopSaves,    // Host game, or Host setup's BACK: the game fills `coop` (design/coop_saves.md)
    CoopSave,     // a co-op save picked, made, renamed, copied or deleted: the game does `coop_do`
    // Bots (#361 step 3), the host's, for seat `bot_seat`:
    BotNew,    // ADD A BOT?'s YES: the panel opens on a new bot, the game drawing its callsign
    BotOpen,   // a bot's row chosen: its panel opens, the game filling in its callsign and setup
    BotAdd,    // the panel's ADD BOT: the bot goes into the seat, as `bot_setup` says
    BotChange, // its DONE: `bot_setup` is the bot's now
    BotRemove, // its REMOVE: the seat is free again
};

// What the lobby's buttons can do now.
struct LobbyView {
    bool host = false;      // you're the host: Start, Kick, Ban and Save are yours
    bool ready = false;     // you're Ready: the button undoes it
    bool all_ready = false; // everyone is: Start can start
    // Who's in the lobby, by seat (bit s: seat s taken), which seats are bots' (#361 step 3), how
    // many seats it has, and the pilot lit in its list, if they are one (-1 none, a free seat, or
    // a bot): Kick, Ban and Save act on them, never on you (seat 0) or a bot.
    std::uint32_t taken = 0;
    std::uint32_t bots = 0;
    int seats = 0;
    int pilot = -1;
    std::string pilot_name;
    // The pilot lit came in on a new save, made this game: SAVE is for them alone (a lost key's
    // new one, owner 2026-12-13). The game says (it keeps the saves).
    bool pilot_new_save = false;
    GameRules rules{};         // the lobby's game rules (#361): the host's, as everyone sees them
    bool rules_locked = false; // fixed: its co-op save's first battle has flown
};
// The lobby as the screens' keys and buttons see it: `you` your seat, the pilot lit `f`'s.
[[nodiscard]] LobbyView lobby_view_of(const MpFront& f, const Lobby* lobby, int you, bool host);
// Whether a lobby button shows (a player has no Start, Kick or Ban), and whether it can be chosen
// (core/front.hpp's rule: one that can't is greyed, and never lit).
[[nodiscard]] bool lobby_button_shown(int b, const LobbyView& v) noexcept;
[[nodiscard]] bool lobby_button_open(int b, const LobbyView& v) noexcept;
// Host setup's rows that can be chosen.
[[nodiscard]] bool host_row_open(const MpFront& f, int row) noexcept;
// Whether JOIN can take saved server `i`: any but one that answered with another version (ASKING
// and OFFLINE try anyway, owner). Every server can be lit, for EDIT and REMOVE.
[[nodiscard]] bool join_row_open(const MpFront& f, int i) noexcept;
// Whether JOIN has something to join: the address typed (when that's what it takes), or the
// server lit. Greyed, and never lit, when not.
[[nodiscard]] bool join_can_join(const MpFront& f) noexcept;
// Whether a button beside the list can be chosen: ADD until there are kMaxServers, EDIT and
// REMOVE while there's a server.
[[nodiscard]] bool join_side_open(const MpFront& f, JoinFocus b) noexcept;
// Whether ADD A SERVER / EDIT SERVER's OK can be chosen: a name and an address both usable.
[[nodiscard]] bool server_ok(const MpFront& f) noexcept;

// Multiplayer opens (the title's Multiplayer): the name screen the first time, else the menu.
void mp_open(MpFront& f, bool have_name);
// The pages the front end moves to.
void mp_to_menu(MpFront& f) noexcept;
// On to Host setup, a co-op save picked (design/coop_saves.md).
void mp_to_host(MpFront& f) noexcept;
void mp_to_join(MpFront& f) noexcept;
void mp_to_lobby(MpFront& f) noexcept;
void mp_joining(MpFront& f, std::string address, std::string host);
void mp_notice(MpFront& f, std::string title, std::string why, std::string advice, MpPage back);
// Join's saved servers (#388): set from servers.txt (all ASKING, the lit one kept in range),
// and back out to keep them.
void mp_set_servers(MpFront& f, const std::vector<SavedServer>& servers);
[[nodiscard]] std::vector<SavedServer> mp_saved_servers(const MpFront& f);
// Their status: time passing (OFFLINE after kServerOfflineS of silence), server `i`'s answer, and
// REFRESH (each asked again from the start: OFFLINE back to ASKING).
void mp_servers_tick(MpFront& f, float dt) noexcept;
void mp_server_heard(MpFront& f, std::size_t i, const LanGame& game);
// An answer from `from`: heard by every server asked there (`asked`, by row, none for a row not
// asked yet; the same address saved twice: both). How many heard it.
int mp_server_answer(MpFront& f, const std::vector<std::optional<ServerAt>>& asked,
                     const ServerAt& from, const LanGame& game);
void mp_servers_refresh(MpFront& f) noexcept;
// Each frame in the lobby: a button that can't be chosen now (Start, once someone isn't Ready)
// isn't left lit.
void mp_settle(MpFront& f, const LobbyView& lobby) noexcept;
// A player's copy of the lobby came in (each frame in a game's lobby; #361): a change of the host's
// rules that cancelled their Ready says so until they're Ready again (owner), and their GAME RULES
// page, if it's open, stays on its rule.
void mp_lobby_seen(MpFront& f, const GameRules& rules, bool ready);
// What the lobby says under its buttons about the one lit.
[[nodiscard]] std::string lobby_hint(const MpFront& f, const LobbyView& lobby);

// A key: Up, Down, Left, Right, Select (Enter) and Back (Esc).
MpAction mp_input(MpFront& f, MenuInput in, const LobbyView& lobby);
// Tab: on Join, to the address and back.
void mp_tab(MpFront& f) noexcept;
// Text typed (SDL's text input) into the line showing, and Backspace. On a highlighted box, text
// replaces what's there (unless none of it fits: then the box stays), and Backspace clears it.
MpAction mp_type(MpFront& f, std::string_view text);
MpAction mp_backspace(MpFront& f);
// The text boxes' copy and paste (#456, owner 2026-12-23), on the box being typed into:
// Ctrl+A highlights all of it, if there's any; a key, Tab, a click or another box drops that.
void mp_select_all(MpFront& f);
[[nodiscard]] bool mp_selected(const MpFront& f) noexcept;
void mp_deselect(MpFront& f) noexcept; // for the keys that do nothing else here (Home, End...)
// What Ctrl+C and Ctrl+X take: all of the box, or "" for none, or a password (never copied out).
[[nodiscard]] std::string mp_copy(const MpFront& f);
// Ctrl+V: the clipboard's line (paste_line), typed. The port takes only digits, or none of it.
MpAction mp_paste(MpFront& f, std::string_view clipboard);
// Whether a line is being typed into: letters are text then, not keys.
[[nodiscard]] bool mp_typing(const MpFront& f) noexcept;
// The line being typed into, for its caret ("" for none).
[[nodiscard]] const TextField* mp_field(const MpFront& f) noexcept;

// The screen a page draws as, and what it draws (game/mp_view.cpp): the page's state, with the
// lobby's when there is one (`you`: your seat in it).
[[nodiscard]] MpScreen screen_of(MpPage p) noexcept;
[[nodiscard]] MpSample front_sample(const MpFront& f, const Lobby* lobby, int you);
// PLAYERS over the battle (#338 PR 7): its lit row in `m.scores` (the battle's scoreboard), its
// button, and what it says.
void players_onto(MpSample& m, const MpFront& f, const LobbyView& v);

// --- Where things are, in view pixels (the mock-ups' places): drawn there, and found there by
// the mouse.

struct MpBox {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    [[nodiscard]] bool contains(float px, float py) const noexcept {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};
[[nodiscard]] MpBox mp_menu_row(int view_w, int row) noexcept;
[[nodiscard]] MpBox mp_name_field(int view_w) noexcept;
[[nodiscard]] MpBox mp_name_button(int view_w, int b) noexcept; // OK, BACK
[[nodiscard]] MpBox mp_host_row(int row) noexcept;              // settings, then the buttons
[[nodiscard]] MpBox mp_join_game(int view_w, int i) noexcept;   // the list's row i (of those shown)
[[nodiscard]] MpBox mp_join_list(int view_w) noexcept;          // the list's panel
[[nodiscard]] MpBox mp_join_address() noexcept;
// Join, Refresh and Back under the address; Add, Edit and Remove beside the list (#388).
[[nodiscard]] MpBox mp_join_button(int view_w, JoinFocus b) noexcept;
// ADD A SERVER / EDIT SERVER: its box, its NAME and ADDRESS lines (MpServerRow), and its OK and
// BACK (mp_dialog_button with MpPage::ServerEdit). REMOVE's prompt and its YES (0) and NO (1).
[[nodiscard]] MpBox mp_server_dialog(int view_w, int view_h) noexcept;
[[nodiscard]] MpBox mp_server_field(int view_w, int view_h, int row) noexcept;
[[nodiscard]] MpBox mp_remove_dialog(int view_w, int view_h) noexcept;
[[nodiscard]] MpBox mp_remove_button(int view_w, int view_h, int b) noexcept;
[[nodiscard]] MpBox mp_dialog(int view_w, int view_h, float w, float h) noexcept;
[[nodiscard]] MpBox mp_password_field(int view_w, int view_h) noexcept;
[[nodiscard]] MpBox mp_dialog_button(int view_w, int view_h, MpPage page, int b) noexcept;
[[nodiscard]] MpBox mp_lobby_button(int b) noexcept;
// The lobby's GAME RULES button, in its settings panel (#361).
[[nodiscard]] MpBox mp_lobby_rules(int view_w) noexcept;
// The host's powers (#338 PR 7): the lobby's pilot row `i` (in the list as drawn); the IP list's
// row `i` (of those shown) and button; SAVE's or ADD PILOT's row `i` of those shown (kPicksShown:
// CANCEL); ADD IP's line (its buttons: mp_dialog_button with MpPage::IpAdd); and PLAYERS' panel
// for `rows` pilots, its row `i` and its buttons.
[[nodiscard]] MpBox mp_lobby_pilot(int i) noexcept;
[[nodiscard]] MpBox mp_ip_row(int view_w, int i) noexcept;
[[nodiscard]] MpBox mp_ip_button(int b) noexcept;
[[nodiscard]] MpBox mp_pick_row(int view_w, int view_h, int i) noexcept;
[[nodiscard]] MpBox mp_ip_add_field(int view_w, int view_h) noexcept;
[[nodiscard]] MpBox mp_players_panel(int view_w, int rows) noexcept;
[[nodiscard]] MpBox mp_players_row(int view_w, int rows, int i) noexcept;
[[nodiscard]] MpBox mp_players_button(int view_w, int rows, int b) noexcept;
// Bots (#361 step 3; the step-1 mock-ups' places): ADD A BOT?'s dialog and its YES (0) and NO (1);
// the bot's panel, its rows (kBotBehaviour..kBotPlane) and its two buttons (kBotOk, kBotOther),
// a new bot's ADD BOT and CANCEL or a reopened one's DONE and REMOVE.
[[nodiscard]] MpBox mp_fill_dialog(int view_w, int view_h) noexcept;
[[nodiscard]] MpBox mp_fill_button(int view_w, int view_h, int b) noexcept;
[[nodiscard]] MpBox mp_bot_dialog(int view_w, int view_h) noexcept;
[[nodiscard]] MpBox mp_bot_row(int view_w, int view_h, int row) noexcept;
[[nodiscard]] MpBox mp_bot_button(int view_w, int view_h, bool fresh, int row) noexcept;
// The leave prompt (#377): its dialog, the host's a line taller and wider (CLOSE THE GAME? and
// what it does), and its YES (0) and NO (1).
[[nodiscard]] MpBox mp_leave_dialog(int view_w, int view_h, bool host) noexcept;
[[nodiscard]] MpBox mp_leave_button(int view_w, int view_h, bool host, int b) noexcept;
// A battle started (the countdown ran out, or START) while the leave prompt was open: it closes,
// unanswered, and the battle goes on as usual (owner, 2026-12-17).
void mp_battle_started(MpFront& f) noexcept;
// The game's end over the battle: its panel for `rows` players (and under Banks Shared, `vault`,
// the VAULT's line under them, #380), and its BACK TO LOBBY button.
[[nodiscard]] MpBox mp_summary_panel(int view_w, int rows, bool vault = false) noexcept;
[[nodiscard]] MpBox mp_summary_button(int view_w, int rows, bool vault = false) noexcept;
inline constexpr int kMpListShown = 5; // the most saved servers the list shows at once

// The mouse at a view point: lights what's under it; a click (`clicks` 2 for a double) does it.
MpAction mp_point(MpFront& f, float x, float y, bool click, int clicks, const LobbyView& lobby,
                  int view_w, int view_h);
// The wheel: on the GAME RULES page the list scrolls `notches` lines, as the slot's page (#361);
// on Join, its saved servers, the lit one staying lit (#388).
void mp_wheel(MpFront& f, int notches, const LobbyView& lobby);

} // namespace wof
