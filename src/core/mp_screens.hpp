#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/bots.hpp"
#include "core/colour.hpp"
#include "core/game_rules.hpp"
#include "core/net_msg.hpp"
#include "core/planes.hpp"
#include "core/score.hpp"
#include "core/slot_list.hpp"
#include "core/weapons.hpp"

namespace wof {

// Multiplayer's screens (design/multiplayer.md, The screens and The lobby): what each shows, for
// the front end to draw. Phase 1's mock-ups draw them from samples (mp_sample) for the owner to
// approve before they're wired in.

// Whose side a plane is on, in a battle (#461; owner, 2026-12-23): enemies red, teammates green (in
// seats, players and bots alike, whoever they are), your SOS escort blue, and the target you've
// locked white. The edge arrows (core/edge_arrows; a farther enemy's darker), a friend's name tag
// and height chevrons (core/height_aid) and the jet's radar (core/jet_panel).
inline constexpr Colour kEnemyArrow = rgb(255, 56, 48);
inline constexpr Colour kTeammateArrow = rgb(110, 219, 89);
inline constexpr Colour kEscortArrow = rgb(90, 170, 255);
inline constexpr Colour kLockedArrow = rgb(255, 255, 255);

// The player colours, in lobby order: each player's row in the lobby and on the scoreboard, never
// in the battle itself. Each stands apart from the others.
inline constexpr std::array<Colour, 8> kPlayerColours = {
    rgb(255, 210, 80),  // gold
    rgb(100, 200, 255), // sky
    rgb(255, 130, 200), // pink
    rgb(170, 140, 255), // violet
    rgb(60, 210, 190),  // teal
    rgb(210, 180, 130), // tan
    rgb(210, 60, 220),  // magenta
    rgb(150, 180, 200), // steel
};
[[nodiscard]] Colour player_colour(int index) noexcept;
// How far apart two colours are, in RGB.
[[nodiscard]] float colour_distance(Colour a, Colour b) noexcept;

// A line of typing: a pilot's name, an address or a password.
enum class FieldKind : std::uint8_t {
    Name,     // the slot-name rules (core/slots.hpp): up to 24, letters, digits, - _ ' ( ) . !
    Address,  // an IPv4 address or host name, and :port, up to 40
    Password, // anything printable but space, up to 24, shown as stars
};
struct TextField {
    FieldKind kind = FieldKind::Name;
    std::string text;
};
[[nodiscard]] std::size_t field_max(FieldKind kind) noexcept;
[[nodiscard]] bool field_char_ok(FieldKind kind, char c) noexcept;
// Types what it can of `typed` (SDL's text input) into the field, or in place of all it holds
// (`replace`: it's highlighted, #456); returns whether any went in. When none does, the field
// stays.
bool field_type(TextField& f, std::string_view typed, bool replace = false);
void field_backspace(TextField& f) noexcept;
// What the field shows: a password as stars.
[[nodiscard]] std::string field_shown(const TextField& f);
// Whether the field holds something it can use: a name by the slot-name rules (proposed in
// design/multiplayer.md), an address with a host.
[[nodiscard]] bool field_ok(const TextField& f) noexcept;
// Whether an address can be joined as written (net::parse_address's rule, #388): a host name or an
// IPv4 address (letters, digits, `.` and `-`), and an optional `:port` from 1 to 65535. A saved
// server's must be; the line typed for a one-off join is only checked as it's joined.
[[nodiscard]] bool address_ok(std::string_view text) noexcept;
// Text cut to `chars`, a cut one ending in ~ so two long names don't look the same.
[[nodiscard]] std::string fit_text(std::string_view s, std::size_t chars);

enum class MpMode : std::uint8_t { CoopEscalation };
[[nodiscard]] const char* mp_mode_name(MpMode m) noexcept;
// The most players in a Co-op game, the host included (16 in Squadrons, phase 3).
inline constexpr int kMpMostPlayers = 8;

// The host's settings for a game (design/multiplayer.md, The lobby).
struct LobbySettings {
    MpMode mode = MpMode::CoopEscalation;
    // The game rules (design/bots_and_rules.md, #361): the host sets them on the lobby's GAME RULES
    // page; they replace the enemy, friendly fire, penalty, enemy aim and collisions rows.
    GameRules rules{};
    int max_players = 8;     // 1 to 8 in Co-op (16 in Squadrons, phase 3)
    std::string password;    // empty: none
    std::string save_name{}; // the co-op save hosted (design/coop_saves.md): the lobby shows it
    bool whitelist = false;  // the IP list's mode: off, a blacklist
    int ping_limit_ms = 0;   // 0: no limit
    int port = 47815;
};

// A setting's row: its label and value.
struct SettingRow {
    std::string label;
    std::string value;
};
// Host setup: the settings in host_rows' order, then its two buttons. The game's own rows (the
// enemy, friendly fire, the penalty, enemy aim, collisions) are the lobby's GAME RULES now (#361).
enum MpHostRow : int {
    kHostMode,
    kHostPlayers,
    kHostPassword,
    kHostIpList,
    kHostPingLimit,
    kHostPort,
    kHostOpen, // OPEN LOBBY
    kHostBack,
};
inline constexpr int kHostRows = 8;
// Host setup's rows, in its order.
[[nodiscard]] std::vector<SettingRow> host_rows(const LobbySettings& s);
// What host setup says about row `row` while it's lit.
[[nodiscard]] std::string host_hint(const LobbySettings& s, int row);
// The lobby's settings panel: host setup's rows the players care about, the same labels, the
// password only as whether there is one.
[[nodiscard]] std::vector<SettingRow> lobby_rows(const LobbySettings& s);

// A player in the lobby.
struct LobbyPlayer {
    std::string name;
    int colour = 0;
    PlaneId plane = PlaneId::P12E;
    bool ready = false;
    bool host = false;
    int ping_ms = 0;
    // #361's mock-ups: a bot in the seat (always Ready, BOT for its ping), and its panel's setup;
    // or a free seat between taken ones.
    bool bot = false;
    BotSetup setup{};
    bool empty = false;
};
// Everyone is ready: the countdown runs.
[[nodiscard]] bool all_ready(const std::vector<LobbyPlayer>& players) noexcept;
// Who the lobby still waits for, in at most `chars`: names while they fit, then "+N".
[[nodiscard]] std::string waiting_for(const std::vector<LobbyPlayer>& players, std::size_t chars);

// A plane's short name for a list (core/planes.hpp model_name): P-36A, Gladiator I, Bf 109B.
[[nodiscard]] std::string short_plane_name(PlaneId id);
// A nation's tag for a list: US, UK, DE.
[[nodiscard]] const char* nation_tag(Nation n) noexcept;

// The message strip while you're down (owner, 2026-12-12; worded by the Life Rule, owner
// 2026-12-15, #361): OUT: 7 - WATCHING: OSPREY - LEFT/RIGHT: SWITCH, the respawn's countdown;
// under Wave Clear OUT: STAND-BY; under Permadeath DEAD.
[[nodiscard]] std::string spectate_message(const std::string& watching, float respawn_s,
                                           LifeRule life = LifeRule::TimeDelay);
// The strip while a late joiner waits for the wave to end (design/multiplayer.md): whom they're
// watching meanwhile, if anyone is flying. JOINING AFTER THIS WAVE - WATCHING OSPREY - LEFT/RIGHT:
// SWITCH
[[nodiscard]] std::string joining_message(const std::string& watching);
// What a player's game says when a seat's pilot changes in the roster (`was` before, `now` after,
// each with whether it's a bot's; #361 step 3): "WREN JOINED" for a player in (a free seat or a
// bot's), "WREN LEFT" for one out (the seat free, or its bot back); "" for a bot coming, going or
// renamed, or no change.
[[nodiscard]] std::string roster_notice(const std::string& was, bool was_bot,
                                        const std::string& now, bool now_bot);
// The strip when a bot says no to an SOS (owner; #361 step 3B): OSPREY CALLS SOS - ROBIN SAYS NO
[[nodiscard]] std::string sos_refused_message(const std::string& caller, const std::string& bot);

// The base panel's rows (the approved mock-up): Take off, then the Hangar (after an SOS landing,
// the greyed Emergency Services Only).
inline constexpr int kMpBaseRows = 2;
inline constexpr int kMpBaseTakeOff = 0;
inline constexpr int kMpBaseHangar = 1;
// Whether the Hangar at base is wired in a game in play (#338: with the multiplayer saves, PR 6b).
inline constexpr bool kMpHangarWired = true;
// Whether a row can be chosen: Take off always; the Hangar when it's open, and never after an SOS
// landing. One that can't is greyed and never lit (core/front.hpp's rule, owner, 2026-12-09).
[[nodiscard]] bool base_row_open(int row, bool sos, bool hangar_open) noexcept;
// The row Up (`dir` -1) or Down (+1) from `row`, past the rows that can't be chosen; `row` itself
// if there's none that way.
[[nodiscard]] int base_row_step(int row, int dir, bool sos, bool hangar_open) noexcept;

// A game found on the LAN.
struct LanGame {
    std::string host;
    MpMode mode = MpMode::CoopEscalation;
    int players = 1;
    int max_players = 8;
    std::string version;
    bool locked = false; // a password
    std::string address; // where to join it, as typed: "192.168.1.20" (or with :port)
    std::string save{};  // the co-op save it plays (design/coop_saves.md): the list shows it
};

// Join's saved servers (#388, owner 2026-12-18): a name of your choosing and an address, kept in
// servers.txt (owner: a file of their own) in the order you added them. The LAN list is hidden for
// now (its network side, net::LanSearch's broadcast, is kept for when it comes back).
struct SavedServer {
    std::string name;    // the slot-name rules (FieldKind::Name), never empty
    std::string address; // as typed: an IPv4 address or a host name, with :port
    friend bool operator==(const SavedServer&, const SavedServer&) = default;
};
inline constexpr std::size_t kMaxServers = 50;
// A saved server's status, asked every 2 s (owner: from the internet too): ASKING... until the
// first answer, then its answer, and OFFLINE after kServerOfflineS of silence.
enum class ServerState : std::uint8_t { Asking, Up, Offline };
inline constexpr float kServerAskS = 2.0f; // each asked this often (REFRESH: at once)
inline constexpr float kServerOfflineS = 6.0f;
// Where a saved server was asked: the IPv4 address its address came to (a host name's, looked up),
// and its port. An answer is its row's only if it came from there.
struct ServerAt {
    std::string ip;
    std::uint16_t port = 0;
    friend bool operator==(const ServerAt&, const ServerAt&) = default;
};
struct ServerRow {
    ServerRow() = default;
    explicit ServerRow(SavedServer s) : server(std::move(s)) {} // ASKING..., not yet asked
    SavedServer server;
    ServerState state = ServerState::Asking;
    LanGame game;         // its last answer (Up)
    float quiet_s = 0.0f; // since it was last heard (or asked again from the start)
};
// Time passing for a row: silent for kServerOfflineS, it's OFFLINE.
void server_tick(ServerRow& row, float dt) noexcept;
// Its answer came: Up, with what it said, its clock from 0.
void server_heard(ServerRow& row, LanGame game);
// Whether an Up row runs a version that can't play with `version` (greyed, JOIN can't take it). A
// build of the same stable can (#386, `play_together`).
[[nodiscard]] bool server_other_version(const ServerRow& row, std::string_view version) noexcept;

// A scoreboard row (design/multiplayer.md, The scoreboard).
struct ScoreRow {
    std::string name;
    int colour = 0;
    PlaneId plane = PlaneId::P12E;
    int kills = 0;
    int deaths = 0;
    int sortie = 0; // unbanked points
    int banked = 0; // the points they can spend (#380, owner); -1: blank (Banks Shared, unknown)
    int ping_ms = 0;
    bool down = false; // waiting to respawn
    bool host = false;
    bool bot = false; // #361: BOT for its ping, its points blank (owner)
    // Its pilot left in the air, their plane still falling: DIS. for its ping (#380, owner
    // 2026-12-18), their name and BANKED kept.
    bool left = false;
};
// What the PING column says for a row (#361, #380): BOT, DIS., HOST, or the ping in ms.
[[nodiscard]] std::string ping_text(const ScoreRow& row);

// A row of the host's lists (#338 PR 7): the IP list's entries, SAVE's saves, ADD PILOT's pilots.
struct ListRow {
    std::string pilot; // "" for an IP typed in
    std::string ip;
    std::string note; // BANNED, ALLOWED, or when a save was last played
    bool off = false; // greyed, never lit: a save whose pilot is in the game
    friend bool operator==(const ListRow&, const ListRow&) = default;
};

// The screens the mock-ups show.
enum class MpScreen : std::uint8_t {
    Name,       // your pilot name, the first time
    Menu,       // the Multiplayer menu
    Host,       // host setup
    Join,       // the saved servers (#388) and an address
    Password,   // joining a game with a password
    Refused,    // a host said no, and why
    Lobby,      // the lobby
    Scoreboard, // Tab held, over the battle
    Spectate,   // waiting to respawn, following a teammate (its words on the message strip)
    Base,       // at base while the battle goes on
    BaseSos,    // an SOS landing: service only
    Summary,    // the game's end, over the battle
    Joining,    // waiting for the host's answer
    // The host's powers (#338 PR 7):
    GiveSave, // the lobby's SAVE: a save kept here for the pilot lit
    IpList,   // Host setup's IP list: its bans, or the IPs its whitelist lets in
    IpAdd,    // the IP list's ADD IP: one typed in
    IpPilots, // the IP list's ADD PILOT: a pilot who has played here
    Players,  // the pause menu's PLAYERS, over the battle: kick or ban
    // Bots and the game rules (#361, step 1's mock-ups; design/bots_and_rules.md):
    Rules,          // the lobby's GAME RULES, the host's, at its top
    RulesMid,       // scrolled to the spawning and base rows
    RulesEnd,       // scrolled to its end
    RulesGuest,     // a player reading the host's rules
    LobbyBots,      // the lobby with bots, the host lighting one
    LobbyRuled,     // a player's lobby after the host changed the rules
    BotFill,        // ADD A BOT?
    BotPanel,       // a new bot's panel
    BotEdit,        // a bot's panel reopened, with REMOVE
    ScoreboardBots, // the scoreboard with bots
    PlayersBots,    // PLAYERS with a bot lit
    CoopSaves,      // Host game's co-op saves (design/coop_saves.md)
    // The lobby's leave prompt (#377): a player's LEAVE THE GAME?, and the host's CLOSE THE GAME?
    LeaveAsk,
    LeaveAskHost,
    ScoreboardVault, // the scoreboard under Banks Shared: BANKED blank, the VAULT under it (#380)
    ScoreboardLeft,  // a pilot who left in the air: DIS. for their ping, their BANKED kept
    // Join's saved servers (#388): ADD A SERVER, EDIT SERVER, and REMOVE's YES or NO, over Join.
    ServerAdd,
    ServerEdit,
    ServerRemove,
    RulesLocked, // the host's GAME RULES once the co-op save has flown: only the runway's change
};
inline constexpr int kMpScreens = 38;
// The --menu name of each, and back.
[[nodiscard]] const char* mp_screen_name(MpScreen s) noexcept;
[[nodiscard]] bool parse_mp_screen(std::string_view text, MpScreen& out) noexcept;
// Whether it's drawn over the battle rather than in place of it.
[[nodiscard]] bool over_battle(MpScreen s) noexcept;

// Everything the mock-ups draw: sample players and games.
struct MpSample {
    std::string version = "0.1.1"; // this build's
    bool selected = false;         // the box being typed into is highlighted (Ctrl+A, #456)
    TextField name{FieldKind::Name, "KESTREL"};
    TextField address{FieldKind::Address, "203.0.113.7:47815"};
    TextField password{FieldKind::Password, "hawk"};
    int menu_row = 0;
    LobbySettings settings;
    int host_row = 3; // friendly fire
    std::string lan_address = "192.168.1.20";
    std::vector<ServerRow> servers; // Join's saved servers (#388)
    int join_row = 0;
    int join_top = 0;        // the first server the list shows
    int join_focus = 0;      // JoinFocus (core/mp_front.hpp): the list, the address, or a button
    bool join_typed = false; // JOIN takes the address typed
    // ADD A SERVER / EDIT SERVER (#388): its lines, the row lit (NAME, ADDRESS, OK, BACK), and
    // whether it's a new one; REMOVE's YES (0) or NO (1).
    TextField server_name{FieldKind::Name, "THURSDAY CREW"};
    TextField server_address{FieldKind::Address, "203.0.113.7"};
    int server_row = 0;
    bool server_new = true;
    int remove_button = 1;
    int name_button = 0; // the name screen's OK (0) or BACK (1)
    std::string name_note = "The others see it. Change it on the Multiplayer menu.";
    std::string dialog_host = "HARRIER";  // the game the password is for
    std::string joining = "192.168.1.20"; // the address being joined
    int dialog_button = 0;                // the password's JOIN (0) or BACK (1)
    // A notice: why a join didn't work, or a game was lost; drawn over the screen it goes back to.
    MpScreen notice_behind = MpScreen::Join;
    std::string notice_title = "CAN'T JOIN WREN";
    std::string notice_why = "THE HOST RUNS v0.1.2; YOU HAVE v0.1.1";
    std::string notice_advice = "Switch versions in the launcher.";
    std::vector<LobbyPlayer> players;
    int lobby_row = -1;           // a player lit (for the host's powers, #338 PR 7); -1 for none
    bool lobby_in_list = false;   // the keys are on the pilot list (the lit one shows its cursor)
    bool lobby_pilot_new = false; // the pilot lit came in on a new save: SAVE can be chosen
    int you = 0;                  // your place in `players`
    int lobby_button = 0;         // MpLobbyButton: the button lit
    bool lobby_on_rules = false;  // GAME RULES is lit (#361)
    bool you_ready = true;        // the READY button undoes it
    std::string lobby_says;       // under the buttons: what the lit one does
    float countdown_s = -1.0f;    // the countdown, once all are ready; negative: not running
    std::vector<ScoreRow> scores;
    int vault = -1; // Banks Shared: the co-op save's vault, a line under the players' table (#380)
    int wave = 4;
    int watching = 1; // the scoreboard row the respawn view follows
    float respawn_s = 7.0f;
    float base_left_s = 24.0f;
    int base_row = kMpBaseTakeOff;
    bool hangar_open = true; // false: the Hangar row greyed (a game in play, until it's wired)
    std::vector<std::string> report;
    std::vector<std::string> sos_report;
    // The host's powers (#338 PR 7). The IP list: the rows of the mode showing (settings'
    // whitelist), the one lit, and its buttons (REMOVE, ADD IP, ADD PILOT, BACK; -1: the keys are
    // on the list).
    std::vector<ListRow> ip_rows;
    int ip_row = 0;
    int ip_top = 0; // the first row shown
    int ip_button = -1;
    TextField ip_typed{FieldKind::Address, "203.0.113.40"}; // ADD IP's line
    int ip_add_button = 0;                                  // its OK (0) or BACK (1)
    // SAVE's and ADD PILOT's list: its title, rows, the one lit (rows.size(): CANCEL), the first
    // shown.
    std::string pick_title;
    std::vector<ListRow> picks;
    int pick_row = 0;
    int pick_top = 0;
    // PLAYERS: the pilot lit (in `scores`; -1 none), its buttons (KICK, BAN, BACK; -1: the keys
    // are on the list), and what it says under them.
    int players_row = -1;
    int players_button = -1;
    std::string players_says;
    // Bots and the game rules (#361's mock-ups): the rules, and their page's scroll. Only the new
    // screens draw the lobby as #361 has it (GAME RULES and its summary), so today's mp-lobby
    // shot is unchanged.
    GameRules rules{};
    RulesPage rules_page{};
    bool rules_read_only = false;
    bool rules_fixed_later = false; // the host's, before its co-op save's first battle: the warning
    bool rules_host_locked = false; // the host's, after it: only the runway's rows change
    // Host game's co-op saves (design/coop_saves.md).
    SlotList coop;
    // The seat being filled (ADD A BOT?: YES 0, NO 1), and the bot's panel: its
    // callsign, its setup, the row lit (BEHAVIOUR, SKILL, PLANE, then its two buttons), and
    // whether it's new (ADD BOT, CANCEL) or reopened (DONE, REMOVE).
    int fill_button = 0;
    std::string bot_name = "ROBIN";
    BotSetup bot{};
    PlaneId bot_plane = PlaneId::P12E; // its own plane, once its player has left (copies -1)
    int bot_row = 0;
    bool bot_new = true;
    int leave_button = 1; // the leave prompt's YES (0) or NO (1), NO lit as it opens (#377)
};
[[nodiscard]] MpSample mp_sample();
// And as screen `s` shows it (ADD PILOT's list is pilots, not SAVE's saves).
[[nodiscard]] MpSample mp_sample_for(MpScreen s);

struct World;
// The screens' data from a game in play (#338): the scoreboard's rows (each seat with a player in
// it), the wave, your base panel's time and landing report, and the respawn view's teammate.
// `names` and `pings` by seat; `watching` the seat the respawn view follows. `banked` by seat, and
// `vault`: the host's figures for BANKED (#380, net_msg.hpp Banked; -1 for none).
[[nodiscard]] MpSample live_sample(const World& w, std::size_t you,
                                   const std::vector<std::string>& names,
                                   const std::vector<int>& pings, int watching,
                                   const std::vector<int>& banked = {}, int vault = -1);
// What the players' table keeps of a pilot who left in the air (#380, owner 2026-12-18): while
// their plane falls (Seat::leaving), their row keeps their name and their BANKED figure (DIS. for
// its ping). Only the host knows at once who left in the air, so it keeps them and sends them in
// Banked; a player's game takes them from there (table_left).
// - The host's, each frame: `kept` holds each seat's name and figure while its pilot is in it, and
//   the call updates it. For a seat being left it puts the kept ones in `names`, in `b.seats` and
//   in `b.left`, over the roster's "" (or the name of someone waiting for that plane to come down).
struct TableKept {
    std::vector<std::string> names;
    std::vector<int> banked;
};
void table_keep(TableKept& kept, const World& w, std::vector<std::string>& names, Banked& b);
// - A player's game: the names the host kept (`b.left`) over the roster's.
void table_left(const Banked& b, std::vector<std::string>& names);
// A landing's report on the base panel, as the mock-ups have it: the sortie's points, the bonuses
// (or the SOS landing's share), and what was banked.
[[nodiscard]] std::vector<std::string> landing_report(const Payout& paid);

} // namespace wof
