#include "core/mp_screens.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "core/mp_front.hpp"
#include "core/rules_page.hpp"
#include "core/slots.hpp"
#include "core/units.hpp"
#include "core/version.hpp"
#include "core/world.hpp"

namespace wof {

Colour player_colour(int index) noexcept {
    const auto n = static_cast<int>(kPlayerColours.size());
    return kPlayerColours[static_cast<std::size_t>(((index % n) + n) % n)];
}

float colour_distance(Colour a, Colour b) noexcept {
    const auto channel = [](Colour c, unsigned shift) {
        return static_cast<float>((c >> shift) & 0xffu);
    };
    const float dr = channel(a, 16u) - channel(b, 16u);
    const float dg = channel(a, 8u) - channel(b, 8u);
    const float db = channel(a, 0u) - channel(b, 0u);
    return std::sqrt(dr * dr + dg * dg + db * db);
}

std::size_t field_max(FieldKind kind) noexcept {
    switch (kind) {
    case FieldKind::Name:
        return kSlotNameMax;
    case FieldKind::Address:
        return 40;
    case FieldKind::Password:
        return 24;
    }
    return kSlotNameMax;
}

bool field_char_ok(FieldKind kind, char c) noexcept {
    const bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    const bool digit = c >= '0' && c <= '9';
    switch (kind) {
    case FieldKind::Name:
        return slot_name_char(c);
    case FieldKind::Address:
        return letter || digit || c == '.' || c == ':' || c == '-';
    case FieldKind::Password:
        return c > ' ' && c < 127;
    }
    return false;
}

bool field_type(TextField& f, std::string_view typed, bool replace) {
    std::string text = replace ? std::string{} : f.text;
    bool any = false;
    for (const char c : typed) {
        if (text.size() >= field_max(f.kind) || !field_char_ok(f.kind, c)) {
            continue;
        }
        text += c;
        any = true;
    }
    if (any) {
        f.text = std::move(text);
    }
    return any;
}

void field_backspace(TextField& f) noexcept {
    if (!f.text.empty()) {
        f.text.pop_back();
    }
}

std::string field_shown(const TextField& f) {
    return f.kind == FieldKind::Password ? std::string(f.text.size(), '*') : f.text;
}

bool field_ok(const TextField& f) noexcept {
    switch (f.kind) {
    case FieldKind::Name:
        return check_slot_name(f.text, {}) == NameProblem::None;
    case FieldKind::Address:
        return !f.text.empty() && f.text.front() != ':' && f.text.front() != '.';
    case FieldKind::Password:
        return true;
    }
    return false;
}

bool address_ok(std::string_view text) noexcept {
    std::string_view host = text;
    const auto colon = text.rfind(':');
    if (colon != std::string_view::npos) {
        const std::string_view port = text.substr(colon + 1);
        if (port.empty() || port.size() > 5) {
            return false;
        }
        int p = 0;
        for (const char c : port) {
            if (c < '0' || c > '9') {
                return false;
            }
            p = p * 10 + (c - '0');
        }
        if (p < 1 || p > 65535) {
            return false;
        }
        host = text.substr(0, colon);
    }
    return !host.empty() && std::all_of(host.begin(), host.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
               c == '.' || c == '-';
    });
}

std::string fit_text(std::string_view s, std::size_t chars) {
    if (s.size() <= chars || chars == 0) {
        return std::string(s.substr(0, chars));
    }
    return std::string(s.substr(0, chars - 1)) + "~";
}

const char* mp_mode_name(MpMode m) noexcept {
    switch (m) {
    case MpMode::CoopEscalation:
        return "CO-OP ESCALATION";
    }
    return "?";
}

namespace {

std::string ping_limit(int ms) {
    return ms <= 0 ? "OFF" : std::to_string(ms) + " MS";
}

} // namespace

std::vector<SettingRow> host_rows(const LobbySettings& s) {
    return {
        {"MODE", mp_mode_name(s.mode)},
        {"PLAYERS", std::to_string(s.max_players)},
        {"PASSWORD", s.password.empty() ? "NONE" : std::string(s.password.size(), '*')},
        {"IP LIST", s.whitelist ? "WHITELIST" : "BLACKLIST"},
        {"PING LIMIT", ping_limit(s.ping_limit_ms)},
        {"PORT", std::to_string(s.port)},
    };
}

std::string host_hint(const LobbySettings& s, int row) {
    switch (row) { // by Host setup's rows (MpHostRow)
    case kHostMode:
        return "Co-op Escalation: the waves, together.";
    case kHostPlayers:
        return "The most players, you included: 1 to 8.";
    case kHostPassword:
        return "Players type it to join. None: anyone can.";
    case kHostIpList:
        // (Enter, or a click on the row's name, opens the list; #338 PR 7.)
        return s.whitelist ? "Only listed IPs join. Enter or click IP LIST: the list."
                           : "All but the banned join. Enter or click IP LIST: the list.";
    case kHostPingLimit:
        return "Players slower than this can't join (judged as they join).";
    case kHostPort:
        return "The port players join on (UDP).";
    default:
        return "";
    }
}

std::vector<SettingRow> lobby_rows(const LobbySettings& s) {
    std::vector<SettingRow> rows;
    for (SettingRow& row : host_rows(s)) {
        if (row.label == "MODE" || row.label == "IP LIST" || row.label == "PORT") {
            continue;
        }
        if (row.label == "PASSWORD") {
            row.value = s.password.empty() ? "NONE" : "YES";
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

bool all_ready(const std::vector<LobbyPlayer>& players) noexcept {
    return !players.empty() && std::all_of(players.begin(), players.end(),
                                           [](const LobbyPlayer& p) { return p.ready; });
}

std::string waiting_for(const std::vector<LobbyPlayer>& players, std::size_t chars) {
    std::vector<std::string> names;
    for (const LobbyPlayer& p : players) {
        if (!p.ready) {
            names.push_back(p.name);
        }
    }
    std::string line;
    for (std::size_t i = 0; i < names.size(); ++i) {
        const std::string next = (line.empty() ? "" : ", ") + names[i];
        const std::size_t after = names.size() - i - 1; // still to list after this one
        const std::string more = after > 0 ? " +" + std::to_string(after) : "";
        if (line.size() + next.size() + more.size() > chars) {
            if (line.empty()) { // not even the first fits whole: cut it
                const std::string rest = " +" + std::to_string(after);
                return fit_text(names[i], chars - std::min(chars, after > 0 ? rest.size() : 0)) +
                       (after > 0 ? rest : "");
            }
            return line + " +" + std::to_string(names.size() - i);
        }
        line += next;
    }
    return line;
}

std::string short_plane_name(PlaneId id) {
    return std::string(model_name(id));
}

const char* nation_tag(Nation n) noexcept {
    switch (n) {
    case Nation::US:
        return "US";
    case Nation::UK:
        return "UK";
    case Nation::Germany:
        return "DE";
    case Nation::Italy:
        return "IT";
    case Nation::Japan:
        return "JP";
    case Nation::USSR:
        return "SU";
    }
    return "?";
}

std::string spectate_message(const std::string& watching, float respawn_s, LifeRule life) {
    const int left = static_cast<int>(std::ceil(std::max(0.0f, respawn_s)));
    const std::string state = life == LifeRule::Permadeath  ? "DEAD"
                              : life == LifeRule::WaveClear ? "OUT: STAND-BY"
                                                            : "OUT: " + std::to_string(left);
    return state + " - WATCHING: " + watching + " - LEFT/RIGHT: SWITCH";
}

std::string joining_message(const std::string& watching) {
    std::string said = "JOINING AFTER THIS WAVE";
    if (!watching.empty()) {
        said += " - WATCHING " + watching + " - LEFT/RIGHT: SWITCH";
    }
    return said;
}

std::string roster_notice(const std::string& was, bool was_bot, const std::string& now,
                          bool now_bot) {
    if (was == now && was_bot == now_bot) {
        return "";
    }
    if (!now.empty() && !now_bot && (was != now || was_bot)) {
        return now + " JOINED";
    }
    if (!was.empty() && !was_bot && (now.empty() || now_bot)) {
        return was + " LEFT";
    }
    return "";
}

std::string sos_refused_message(const std::string& caller, const std::string& bot) {
    return caller + " CALLS SOS - " + bot + " SAYS NO";
}

bool base_row_open(int row, bool sos, bool hangar_open) noexcept {
    if (row == kMpBaseTakeOff) {
        return true;
    }
    return row == kMpBaseHangar && hangar_open && !sos;
}

int base_row_step(int row, int dir, bool sos, bool hangar_open) noexcept {
    for (int r = row + dir; r >= 0 && r < kMpBaseRows; r += dir) {
        if (base_row_open(r, sos, hangar_open)) {
            return r;
        }
    }
    return row;
}

namespace {
constexpr std::array<const char*, kMpScreens> kScreenNames = {
    "mp-name", "mp", "mp-host", "mp-join", "mp-password", "mp-refused", "mp-lobby", "scoreboard",
    "spectate", "mp-base", "mp-base-sos", "mp-summary", "mp-joining", "mp-give-save", "mp-ip-list",
    "mp-ip-add", "mp-ip-pilots", "players",
    // #361's mock-ups
    "mp-rules", "mp-rules-mid", "mp-rules-end", "mp-rules-guest", "mp-lobby-bots", "mp-lobby-ruled",
    "mp-bot-fill", "mp-bot-panel", "mp-bot-edit", "scoreboard-bots", "players-bots",
    "mp-coop-saves",                                       // (design/coop_saves.md)
    "mp-leave", "mp-leave-host",                           // (#377)
    "scoreboard-vault", "scoreboard-left",                 // (#380)
    "mp-server-add", "mp-server-edit", "mp-server-remove", // (#388)
    "mp-rules-locked"};

// #361's samples: a lobby of three players and two bots, three seats free (one between them).
void with_bots(MpSample& m) {
    m.lobby_says.clear(); // each screen says its own
    LobbyPlayer robin{"ROBIN", 2, PlaneId::P36A, true, false, 0};
    robin.bot = true; // a Seasoned Wingman on KESTREL, the host: a new bot's setup
    LobbyPlayer open_seat{"", 3, PlaneId::P12E, false, false, 0};
    open_seat.empty = true;
    LobbyPlayer swift{"SWIFT", 5, PlaneId::Gladiator1, true, false, 0};
    swift.bot = true;
    swift.setup = {BotBehaviour::Hunter, BotSkill::Veteran, 1}; // OSPREY's plane
    m.players = {
        {"KESTREL", 0, PlaneId::P36A, true, true, 0},
        {"OSPREY", 1, PlaneId::Gladiator1, true, false, 38},
        robin,
        open_seat,
        {"WREN", 4, PlaneId::P26A, false, false, 61},
        swift,
    };
    ScoreRow robin_score{"ROBIN", 2, PlaneId::P36A, 4, 1, 0, 0, 0, false, false};
    robin_score.bot = true;
    ScoreRow swift_score{"SWIFT", 5, PlaneId::Gladiator1, 2, 0, 0, 0, 0, false, false};
    swift_score.bot = true;
    m.scores = {
        {"KESTREL", 0, PlaneId::P36A, 5, 1, 900, 1450, 0, false, true},
        {"OSPREY", 1, PlaneId::Gladiator1, 3, 0, 900, 2100, 38, false, false},
        robin_score,
        {"WREN", 4, PlaneId::P26A, 1, 2, 0, 600, 61, true, false},
        swift_score,
    };
    // Some rules changed.
    m.rules.waves = WaveScaling::Half;
    m.rules.life = LifeRule::Permadeath;
    m.rules.points = PointsRule::Split;
}

// The page lit on `id`, scrolled from the line `from` (RuleId::Back: to its end), or as little
// more as it takes to show it.
void rules_on(MpSample& m, const RulesContext& ctx, RuleId id, RuleId from) {
    const std::vector<RuleLine> lines = rules_lines(ctx, m.rules);
    m.rules_page.lit = std::max(0, line_of(lines, id));
    m.rules_page.top =
        from == RuleId::Back ? static_cast<int>(lines.size()) : std::max(0, line_of(lines, from));
    rules_keep_visible(m.rules_page, lines, kRulesArea);
}

} // namespace

const char* mp_screen_name(MpScreen s) noexcept {
    return kScreenNames[static_cast<std::size_t>(s)];
}

bool parse_mp_screen(std::string_view text, MpScreen& out) noexcept {
    for (int i = 0; i < kMpScreens; ++i) {
        if (text == kScreenNames[static_cast<std::size_t>(i)]) {
            out = static_cast<MpScreen>(i);
            return true;
        }
    }
    return false;
}

void server_tick(ServerRow& row, float dt) noexcept {
    row.quiet_s += dt;
    if (row.quiet_s >= kServerOfflineS) {
        row.state = ServerState::Offline;
    }
}

void server_heard(ServerRow& row, LanGame game) {
    row.state = ServerState::Up;
    row.game = std::move(game);
    row.game.address = row.server.address; // joined as saved, whatever answered
    row.quiet_s = 0.0f;
}

bool server_other_version(const ServerRow& row, std::string_view version) noexcept {
    // A build of the same stable plays with this one (#386: v0.1.1, v0.1.1-1, v0.1.1-2).
    return row.state == ServerState::Up && !play_together(row.game.version, version);
}

bool over_battle(MpScreen s) noexcept {
    return s == MpScreen::Scoreboard || s == MpScreen::Spectate || s == MpScreen::Base ||
           s == MpScreen::BaseSos || s == MpScreen::Summary || s == MpScreen::Players ||
           s == MpScreen::ScoreboardBots || s == MpScreen::PlayersBots ||
           s == MpScreen::ScoreboardVault || s == MpScreen::ScoreboardLeft;
}

MpSample mp_sample() {
    MpSample m;
    m.settings.password = "hawk";
    m.settings.save_name = "THURSDAY CREW";
    // Join's saved servers (#388): each of the list's states, THURSDAY CREW lit.
    const auto up = [](std::string name, std::string address, LanGame g) {
        ServerRow row{{std::move(name), std::move(address)}};
        server_heard(row, std::move(g));
        return row;
    };
    const ServerRow asking{{"MIKE'S BOX", "mikesbox.example.net"}};
    ServerRow offline{{"OLD BOX", "10.0.0.12"}};
    server_tick(offline, kServerOfflineS);
    m.servers = {
        up("THURSDAY CREW", "203.0.113.7",
           {"OSPREY", MpMode::CoopEscalation, 3, 8, "0.1.1", false, "", "THURSDAY CREW"}),
        up("HARRIER'S", "harrier.example.net:47900",
           {"HARRIER", MpMode::CoopEscalation, 6, 8, "0.1.1", true, ""}),
        asking,
        offline,
        up("WREN", "198.51.100.4", {"WREN", MpMode::CoopEscalation, 2, 4, "0.1.2", false, ""}),
    };
    m.players = {
        {"KESTREL", 0, PlaneId::P36A, true, true, 0},
        {"OSPREY", 1, PlaneId::Gladiator1, true, false, 38},
        {"WREN", 2, PlaneId::P26A, false, false, 61},
        {"BADGER", 3, PlaneId::Bf109B, true, false, 112},
    };
    m.scores = {
        {"KESTREL", 0, PlaneId::P36A, 5, 1, 900, 1450, 0, false, true},
        {"OSPREY", 1, PlaneId::Gladiator1, 3, 0, 900, 2100, 38, false, false},
        {"WREN", 2, PlaneId::P26A, 1, 2, 0, 600, 61, true, false},
        {"BADGER", 3, PlaneId::Bf109B, 2, 1, 900, 875, 112, false, false},
    };
    m.report = {"SORTIE: 2 FIGHTERS, 1 FLAK GUN", "BATTLE TORN +25%   WAVES +10%", "BANKED 1,450"};
    // The lobby as it plays: no pilot lit (the host lights one for KICK, BAN, SAVE), READY lit.
    m.lobby_row = -1;
    m.lobby_says = "You're Ready. Press again if you're not.";
    m.sos_report = {"SORTIE: 1 FIGHTER", "ESCORT'S KILLS +50", "SOS: HALF BANKED, 340"};
    // The host's powers (#338 PR 7): the IP list's bans, the saves SAVE offers (OSPREY's greyed:
    // they're in the game), the pilots ADD PILOT offers, and PLAYERS on BADGER.
    m.ip_rows = {{"BADGER", "203.0.113.7", "BANNED", false},
                 {"OSPREY2", "198.51.100.20", "BANNED", false},
                 {"", "192.0.2.66", "BANNED", false}};
    m.picks = {{"WREN", "203.0.113.9", "12-11", false},
               {"OSPREY", "198.51.100.2", "12-12", true},
               {"HARRIER", "192.168.1.22", "12-09", false}};
    m.pick_title = "GIVE WREN2 A SAVE";
    m.players_row = 3;
    m.players_button = 0;
    m.players_says = "KICK BADGER? PRESS AGAIN";
    return m;
}

MpSample mp_sample_for(MpScreen s) {
    MpSample m = mp_sample();
    if (s == MpScreen::IpPilots) { // ADD PILOT: the pilots who have played here
        m.pick_title = "BAN A PILOT";
        m.picks = {{"BADGER", "203.0.113.7", "LISTED", true},
                   {"WREN", "203.0.113.9", "", false},
                   {"HARRIER", "192.168.1.22", "", false}};
        m.pick_row = 1;
    }
    if (s == MpScreen::GiveSave) { // WREN2, a new save, lit for SAVE
        m.players.push_back({"WREN2", 4, PlaneId::P12E, false, false, 80});
        m.lobby_row = 4;
        m.lobby_pilot_new = true;
    }

    // #361's mock-ups (design/bots_and_rules.md).
    const RulesContext host;
    switch (s) {
    case MpScreen::Rules: // two nations ticked, half the enemies, Wave Scaling lit
        with_bots(m);
        m.rules.enemy_nations = kEnemyGermany | kEnemyUK;
        rules_on(m, host, RuleId::Waves, RuleId::Gameplay);
        break;
    case MpScreen::RulesMid: // the runway always open: the SOS rows greyed
        with_bots(m);
        m.rules.runway = RunwayUsage::Open;
        m.rules.life = LifeRule::TimeDelay;
        m.rules.delay_s = 5; // Delay shows under Time Delay
        rules_on(m, host, RuleId::Runway, RuleId::Collisions);
        break;
    case MpScreen::RulesEnd: // the points rows, Per Wave greying Mult. Timer
        with_bots(m);
        m.rules.banks = BanksRule::Shared;
        m.rules.multiplier = MultiplierRule::PerWave;
        rules_on(m, host, RuleId::Banks, RuleId::Back);
        break;
    case MpScreen::RulesGuest: { // OSPREY reads KESTREL's rules
        with_bots(m);
        m.you = 1;
        m.rules_read_only = true;
        m.rules.enemy_nations = kEnemyGermany | kEnemyUK;
        RulesContext guest;
        guest.read_only = true;
        rules_on(m, guest, RuleId::Waves, RuleId::Gameplay);
        break;
    }
    case MpScreen::RulesLocked: { // as it opens, on Runway Usage
        with_bots(m);
        m.rules_read_only = true;
        m.rules_host_locked = true;
        m.rules.banks = BanksRule::Shared;
        RulesContext flown;
        flown.read_only = true;
        flown.host_locked = true;
        m.rules_page = rules_open(flown, m.rules);
        break;
    }
    case MpScreen::LobbyBots: // the host lights ROBIN
        with_bots(m);
        m.lobby_row = 2;
        m.lobby_in_list = true;
        m.lobby_says.clear(); // no line for a bot lit (owner, 2026-12-14)
        break;
    case MpScreen::LobbyRuled: // OSPREY's lobby: the host changed the rules, so nobody's Ready
        with_bots(m);
        m.you = 1;
        m.you_ready = false;
        for (LobbyPlayer& p : m.players) {
            p.ready = p.bot; // bots are always Ready (owner)
        }
        m.rules.enemy_nations = kEnemyGermany | kEnemyUK;
        m.rules.style = FightStyle::HitRun;
        m.rules.friendly_fire = FriendlyFire::WeaponsOnly;
        m.rules.sos = SosRule::Unlimited;
        m.rules.banks = BanksRule::Shared;
        m.lobby_button = 0;                              // READY
        m.lobby_says = "RULES CHANGED - READY CANCELED"; // (owner, 2026-12-14)
        break;
    case MpScreen::BotFill: // the free seat lit, and its question
        with_bots(m);
        m.lobby_row = 3;
        m.lobby_in_list = true;
        break;
    case MpScreen::BotPanel: // a new bot: a Seasoned Wingman on the host
        with_bots(m);
        m.lobby_row = 3;
        m.lobby_in_list = true;
        m.bot_name = "PUFFIN";
        m.bot = BotSetup{};
        m.bot_row = 0;
        m.bot_new = true;
        break;
    case MpScreen::BotEdit: // SWIFT's panel reopened
        with_bots(m);
        m.lobby_row = 5;
        m.lobby_in_list = true;
        m.bot_name = "SWIFT";
        m.bot = m.players[5].setup;
        m.bot_row = 1;
        m.bot_new = false;
        break;
    case MpScreen::ScoreboardBots:
        with_bots(m);
        break;
    case MpScreen::PlayersBots: // the host lights ROBIN: no KICK or BAN for a bot
        with_bots(m);
        m.players_row = 2;
        m.players_button = -1;
        m.players_says.clear(); // no line for a bot lit (owner, 2026-12-14)
        break;
    case MpScreen::CoopSaves: { // two saves, the first lit (design/coop_saves.md)
        std::vector<SlotInfo> saves(2);
        saves[0].name = "THURSDAY CREW";
        saves[0].version = m.version;
        saves[0].saved = "2026-12-14 21:05";
        saves[0].pilots = 3;
        saves[0].best_wave = 12;
        saves[1].name = "RAID NIGHT";
        saves[1].version = m.version;
        saves[1].saved = "2026-12-10 20:30";
        saves[1].pilots = 5;
        saves[1].best_wave = 7;
        m.coop = open_slot_list(std::move(saves), m.version);
        m.coop.new_base = "Co-op";
        m.coop.coop = true;
        slot_select(m.coop, "THURSDAY CREW");
        break;
    }
    case MpScreen::LeaveAsk: // OSPREY pressed Esc: LEAVE THE GAME?, NO lit (#377)
        with_bots(m);
        m.you = 1;
        m.lobby_button = kLobbyLeave;
        m.leave_button = 1;
        break;
    case MpScreen::LeaveAskHost: // KESTREL, the host: CLOSE THE GAME?
        with_bots(m);
        m.lobby_button = kLobbyLeave;
        m.leave_button = 1;
        break;
    case MpScreen::ScoreboardVault: // Banks Shared: BANKED blank, the vault under it (#380)
        m.settings.rules.banks = BanksRule::Shared;
        for (ScoreRow& row : m.scores) {
            row.banked = -1;
        }
        m.vault = 3200;
        break;
    case MpScreen::ScoreboardLeft: // BADGER left in the air: DIS., their BANKED kept (#380)
        m.scores[3].left = true;
        break;
    case MpScreen::ServerAdd: // ADD A SERVER, the address being typed (#388)
        m.join_focus = static_cast<int>(JoinFocus::Add);
        m.server_new = true;
        m.server_name.text = "THURSDAY CREW";
        m.server_address.text = "203.0.113.7";
        m.server_row = 1;
        break;
    case MpScreen::ServerEdit: // EDIT SERVER on HARRIER'S, its name lit
        m.join_focus = static_cast<int>(JoinFocus::Edit);
        m.join_row = 1;
        m.server_new = false;
        m.server_name.text = "HARRIER'S";
        m.server_address.text = "harrier.example.net:47900";
        m.server_row = 0;
        break;
    case MpScreen::ServerRemove: // REMOVE OLD BOX? with NO lit (owner)
        m.join_focus = static_cast<int>(JoinFocus::Remove);
        m.join_row = 3;
        m.remove_button = 1;
        break;
    default:
        break;
    }
    return m;
}

} // namespace wof

namespace wof {

std::vector<std::string> landing_report(const Payout& paid) {
    const auto pct = [](float share) { return std::to_string(std::lround(share * 100.0f)); };
    std::vector<std::string> out = {"SORTIE: " + grouped(static_cast<float>(paid.points), 1) +
                                    " POINTS"};
    if (paid.sos) {
        out.push_back("SOS LANDING: A SHARE BANKED");
    } else {
        out.push_back(std::string(tier_name(paid.tier)) + " +" + pct(paid.tier_share) +
                      "%   WAVES +" + pct(paid.wave_share) + "%");
    }
    out.push_back("BANKED " + grouped(static_cast<float>(paid.total), 1));
    return out;
}

std::string ping_text(const ScoreRow& row) {
    return row.bot    ? std::string("BOT")
           : row.left ? std::string("DIS.") // (owner, 2026-12-18)
           : row.host ? std::string("HOST")
                      : std::to_string(row.ping_ms);
}

void table_keep(TableKept& kept, const World& w, std::vector<std::string>& names, Banked& b) {
    const std::size_t n = w.seats.size();
    kept.names.resize(n);
    kept.banked.resize(n, -1);
    names.resize(std::max(names.size(), n));
    b.seats.resize(std::max(b.seats.size(), n), -1);
    b.left.clear();
    for (std::size_t s = 0; s < n; ++s) {
        const Seat& seat = w.seats[s];
        if (seat.leaving) { // as they were before they left
            names[s] = kept.names[s];
            b.seats[s] = kept.banked[s];
            b.left.resize(n);
            b.left[s] = kept.names[s];
        } else if (seat.state != SeatState::Empty && !names[s].empty()) {
            kept.names[s] = names[s];
            kept.banked[s] = b.seats[s];
        }
    }
}

void table_left(const Banked& b, std::vector<std::string>& names) {
    for (std::size_t s = 0; s < b.left.size(); ++s) {
        if (!b.left[s].empty()) {
            names.resize(std::max(names.size(), s + 1));
            names[s] = b.left[s];
        }
    }
}

MpSample live_sample(const World& w, std::size_t you, const std::vector<std::string>& names,
                     const std::vector<int>& pings, int watching, const std::vector<int>& banked,
                     int vault) {
    MpSample m;
    m.scores.clear();
    m.players.clear();
    m.servers.clear();
    m.watching = 0;
    for (std::size_t s = 0; s < w.seats.size() && s < w.bodies.size(); ++s) {
        const Seat& seat = w.seats[s];
        if (seat.state == SeatState::Empty) {
            continue;
        }
        if (static_cast<int>(s) == watching) {
            m.watching = static_cast<int>(m.scores.size());
        }
        ScoreRow row;
        row.name =
            s < names.size() && !names[s].empty() ? names[s] : "PILOT " + std::to_string(s + 1);
        row.colour = static_cast<int>(s);
        row.plane = static_cast<PlaneId>(w.bodies[s].type);
        row.kills =
            seat.tally.fighters + seat.tally.bombers + seat.score.fighters + seat.score.bombers;
        row.deaths = seat.deaths;
        row.sortie = seat.score.points;
        row.banked = s < banked.size() ? banked[s] : -1; // the points to spend (#380, owner)
        row.ping_ms = s < pings.size() ? pings[s] : 0;
        row.down = seat.state == SeatState::Down;
        row.host = s == 0;
        row.bot = seat.bot;      // BOT for its ping, its points blank (#361 step 3)
        row.left = seat.leaving; // its pilot gone, the plane falling: DIS. (#380)
        m.scores.push_back(std::move(row));
    }
    m.vault = vault;
    m.wave = w.waves.current;
    if (you < w.seats.size()) {
        const Seat& mine = w.seats[you];
        m.respawn_s = mine.state == SeatState::Down ? mine.timer_s : 0.0f;
        m.base_left_s = mine.state == SeatState::AtBase ? mine.timer_s : 0.0f;
        m.base_row = kMpBaseTakeOff; // the game sets its own
        m.hangar_open = kMpHangarWired;
        m.report = landing_report(mine.last);
        m.sos_report = m.report;
    }
    return m;
}

} // namespace wof
