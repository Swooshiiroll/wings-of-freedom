#include "core/mp_screens.hpp"
#include "core/seats.hpp"
#include "core/world.hpp"

#include <algorithm>
#include <array>
#include <set>
#include <string>

#include "core/mp_front.hpp"
#include "core/slots.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's screens (design/multiplayer.md, The screens; #338).

TEST_CASE("A pilot name follows the slot-name rules") {
    TextField f{FieldKind::Name, ""};
    CHECK(field_type(f, "Red Leader (2)!"));
    CHECK(f.text == "Red Leader (2)!"); // mixed case, brackets, as a slot's name
    CHECK_FALSE(field_type(f, "@#$/"));
    CHECK(field_ok(f));
    field_type(f, std::string(40, 'x'));
    CHECK(f.text.size() == kSlotNameMax);
    field_backspace(f);
    CHECK(f.text.size() == kSlotNameMax - 1);
    CHECK_FALSE(field_ok(TextField{FieldKind::Name, ""}));
    CHECK_FALSE(field_ok(TextField{FieldKind::Name, " Kestrel"})); // no leading space
    CHECK_FALSE(field_ok(TextField{FieldKind::Name, "Kestrel."})); // nor a trailing dot
    CHECK(field_ok(TextField{FieldKind::Name, "Kestrel"}));
}

TEST_CASE("An address takes a host and a port; a password shows as stars") {
    TextField a{FieldKind::Address, ""};
    field_type(a, "203.0.113.7:47815 ");
    CHECK(a.text == "203.0.113.7:47815");
    CHECK(field_ok(a));
    CHECK_FALSE(field_ok(TextField{FieldKind::Address, ":47815"}));
    TextField p{FieldKind::Password, ""};
    field_type(p, "s3cret!");
    CHECK(field_shown(p) == "*******");
    CHECK(p.text == "s3cret!");
}

TEST_CASE("Long text is cut with a mark, so two long names don't look the same") {
    CHECK(fit_text("KESTREL", 11) == "KESTREL");
    CHECK(fit_text("SQUADRON LEADER A", 11) == "SQUADRON L~");
    CHECK(fit_text("SQUADRON LEADER B", 11) == "SQUADRON L~");
    CHECK(fit_text("ABC", 0).empty());
}

TEST_CASE("Host setup lists the connection's settings, with a word on the lit one") {
    LobbySettings s;
    s.ping_limit_ms = 150;
    s.whitelist = true;
    const std::vector<SettingRow> rows = host_rows(s);
    const auto value = [&](const std::string& label) {
        const auto it = std::find_if(rows.begin(), rows.end(),
                                     [&](const SettingRow& r) { return r.label == label; });
        return it == rows.end() ? std::string("missing") : it->value;
    };
    CHECK(value("MODE") == "CO-OP ESCALATION");
    // The game's own rows are the lobby's GAME RULES now (#361).
    for (const char* gone :
         {"ENEMY", "FRIENDLY FIRE", "TEAMKILL PENALTY", "ENEMY AIM", "ENEMY COLLISIONS"}) {
        CHECK(value(gone) == "missing");
    }
    CHECK(rows.size() == 6);
    CHECK(rows.size() + 2 == static_cast<std::size_t>(kHostRows)); // then OPEN LOBBY and BACK
    CHECK(value("PASSWORD") == "NONE");
    CHECK(value("IP LIST") == "WHITELIST");
    CHECK(value("PING LIMIT") == "150 MS");
    CHECK(value("PORT") == "47815");
    for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
        CHECK_FALSE(host_hint(s, row).empty());
    }
    CHECK(host_hint(s, kHostIpList) == "Only listed IPs join. Enter or click IP LIST: the list.");
    CHECK(host_hint(s, kHostPort) == "The port players join on (UDP).");
}

TEST_CASE("The lobby shows host setup's settings by the same labels, the password as yes or no") {
    LobbySettings s;
    s.password = "hawk";
    s.ping_limit_ms = 150;
    const std::vector<SettingRow> rows = lobby_rows(s);
    std::vector<std::string> labels;
    for (const SettingRow& r : rows) {
        labels.push_back(r.label);
    }
    CHECK(labels == std::vector<std::string>{"PLAYERS", "PASSWORD", "PING LIMIT"});
    REQUIRE(rows.size() == 3);
    CHECK(rows[1].value == "YES");
    CHECK(rows[2].value == "150 MS");
}

TEST_CASE("The lobby's countdown waits for everyone to be ready, and says who it waits for") {
    std::vector<LobbyPlayer> players = {{"A", 0, PlaneId::P12E, true, true, 0},
                                        {"WREN", 1, PlaneId::P12E, false, false, 30}};
    CHECK_FALSE(all_ready(players));
    CHECK(waiting_for(players, 21) == "WREN");
    players.push_back({"OSPREY", 2, PlaneId::P12E, false, false, 30});
    players.push_back({"HARRIER", 3, PlaneId::P12E, false, false, 30});
    CHECK(waiting_for(players, 20) == "WREN, OSPREY +1");
    CHECK(waiting_for(players, 21) == "WREN, OSPREY, HARRIER"); // just fits
    CHECK(waiting_for(players, 40) == "WREN, OSPREY, HARRIER");
    CHECK(waiting_for(players, 8).size() <= 8);
    for (LobbyPlayer& p : players) {
        p.ready = true;
    }
    CHECK(all_ready(players));
    CHECK(waiting_for(players, 21).empty());
    CHECK_FALSE(all_ready({}));
}

TEST_CASE("Enemies, teammates, your escort and the locked target stand well apart (#461)") {
    const std::array<Colour, 4> sides{kEnemyArrow, kTeammateArrow, kEscortArrow, kLockedArrow};
    for (std::size_t i = 0; i < sides.size(); ++i) {
        for (std::size_t j = i + 1; j < sides.size(); ++j) {
            CAPTURE(i);
            CAPTURE(j);
            CHECK(colour_distance(sides[i], sides[j]) > 150.0f);
        }
    }
    // Red, green and blue in so many words.
    const auto red = [](Colour c) { return static_cast<int>((c >> 16u) & 0xffu); };
    const auto green = [](Colour c) { return static_cast<int>((c >> 8u) & 0xffu); };
    const auto blue = [](Colour c) { return static_cast<int>(c & 0xffu); };
    CHECK(red(kEnemyArrow) > 2 * std::max(green(kEnemyArrow), blue(kEnemyArrow)));
    CHECK(green(kTeammateArrow) > std::max(red(kTeammateArrow), blue(kTeammateArrow)) + 80);
    CHECK(blue(kEscortArrow) > std::max(red(kEscortArrow), green(kEscortArrow)) + 80);
}

TEST_CASE("Each player's colour stands apart from the others") {
    std::set<Colour> seen(kPlayerColours.begin(), kPlayerColours.end());
    CHECK(seen.size() == kPlayerColours.size());
    CHECK(player_colour(8) == player_colour(0));
    for (std::size_t i = 0; i < kPlayerColours.size(); ++i) {
        const Colour c = kPlayerColours[i];
        CAPTURE(i);
        for (std::size_t j = i + 1; j < kPlayerColours.size(); ++j) {
            CAPTURE(j);
            CHECK(colour_distance(c, kPlayerColours[j]) > 60.0f);
        }
    }
}

TEST_CASE("Every multiplayer screen has a --menu name, and the battle's are drawn over it") {
    for (int i = 0; i < kMpScreens; ++i) {
        const auto s = static_cast<MpScreen>(i);
        MpScreen back = MpScreen::Menu;
        REQUIRE(parse_mp_screen(mp_screen_name(s), back));
        CHECK(back == s);
    }
    MpScreen s = MpScreen::Menu;
    CHECK_FALSE(parse_mp_screen("lobby", s));
    CHECK(over_battle(MpScreen::Scoreboard));
    CHECK(over_battle(MpScreen::Base));
    CHECK(over_battle(MpScreen::BaseSos));
    CHECK(over_battle(MpScreen::Summary));
    CHECK(over_battle(MpScreen::ScoreboardVault));
    CHECK_FALSE(over_battle(MpScreen::Lobby));
    CHECK_FALSE(over_battle(MpScreen::Password));
}

TEST_CASE("The scoreboard under Banks Shared: BANKED blank, the vault the one figure (#380)") {
    const MpSample each = mp_sample_for(MpScreen::Scoreboard);
    CHECK(each.vault == -1);
    CHECK(each.scores[0].banked == 1450); // what KESTREL can spend
    MpScreen s = MpScreen::Menu;
    REQUIRE(parse_mp_screen("scoreboard-vault", s));
    CHECK(s == MpScreen::ScoreboardVault);
    const MpSample m = mp_sample_for(MpScreen::ScoreboardVault);
    CHECK(m.settings.rules.banks == BanksRule::Shared);
    CHECK(m.vault == 3200);
    REQUIRE(m.scores.size() == each.scores.size());
    for (const ScoreRow& row : m.scores) {
        CHECK(row.banked == -1);
    }
    // A pilot who left in the air (owner, 2026-12-18): DIS. for their ping, the name whole, their
    // BANKED kept.
    const MpSample left = mp_sample_for(MpScreen::ScoreboardLeft);
    CHECK(over_battle(MpScreen::ScoreboardLeft));
    CHECK(left.scores[3].left);
    CHECK(left.scores[3].name == "BADGER");
    CHECK(ping_text(left.scores[3]) == "DIS.");
    CHECK(left.scores[3].banked == each.scores[3].banked);
    // The game's end makes room for the vault's line: its button a row lower.
    CHECK(mp_summary_panel(1920, 4, true).h == mp_summary_panel(1920, 5).h);
    CHECK(mp_summary_button(1920, 4, true).y == mp_summary_button(1920, 4).y + 13.0f);
}

TEST_CASE("The mock-ups' samples have players in their own colours, and you host none of Join's") {
    const MpSample m = mp_sample();
    REQUIRE(m.players.size() == 4);
    CHECK(m.players.front().host);
    std::set<int> colours;
    for (const LobbyPlayer& p : m.players) {
        colours.insert(p.colour);
    }
    CHECK(colours.size() == m.players.size());
    CHECK(m.scores.size() == m.players.size());
    CHECK(field_ok(m.name));
    CHECK(std::none_of(m.servers.begin(), m.servers.end(),
                       [&](const ServerRow& s) { return s.game.host == m.name.text; }));
    // Join's saved servers (#388) show each state: up, asking, offline and another version's.
    REQUIRE(m.servers.size() == 5);
    CHECK(m.servers[0].state == ServerState::Up);
    CHECK(m.servers[2].state == ServerState::Asking);
    CHECK(m.servers[3].state == ServerState::Offline);
    CHECK(server_other_version(m.servers[4], m.version));
    CHECK_FALSE(server_other_version(m.servers[0], m.version));
    for (const ServerRow& s : m.servers) {
        CHECK(field_ok(TextField{FieldKind::Name, s.server.name}));
        CHECK(field_ok(TextField{FieldKind::Address, s.server.address}));
    }
}

TEST_CASE("A saved server's status: ASKING..., its answer, then OFFLINE after 6 s of silence") {
    ServerRow row{{"THURSDAY CREW", "203.0.113.7"}};
    CHECK(row.state == ServerState::Asking);
    server_tick(row, kServerOfflineS - 0.1f);
    CHECK(row.state == ServerState::Asking);
    server_tick(row, 0.2f);
    CHECK(row.state == ServerState::Offline);
    LanGame g{"OSPREY", MpMode::CoopEscalation, 3, 8, "0.1.1", true, "10.9.9.9"};
    server_heard(row, g);
    CHECK(row.state == ServerState::Up);
    CHECK(row.quiet_s == 0.0f);
    CHECK(row.game.host == "OSPREY");
    CHECK(row.game.locked);
    CHECK(row.game.address == "203.0.113.7"); // joined as saved
    server_tick(row, kServerOfflineS - 0.1f);
    CHECK(row.state == ServerState::Up); // still up until 6 s of silence
    server_tick(row, 0.2f);
    CHECK(row.state == ServerState::Offline);
    CHECK_FALSE(server_other_version(row, "0.1.2")); // offline: no version to judge by
}

TEST_CASE("A saved server's address must be joinable as written: a host, and a port 1-65535") {
    for (const char* good : {"203.0.113.7", "203.0.113.7:47815", "harrier.example.net:1", "my-box",
                             "localhost:65535", "10.0.0.1:00047"}) {
        CAPTURE(good);
        CHECK(address_ok(good));
    }
    for (const char* bad : {"", ":47815", "203.0.113.7:", "host:0", "host:65536", "host:99999",
                            "host:123456", "a:b:c", "a:b", "host_name", "203.0.113.7:4781x"}) {
        CAPTURE(bad);
        CHECK_FALSE(address_ok(bad));
    }
}

TEST_CASE("Join's new mock-ups have names") {
    MpScreen s{};
    CHECK(parse_mp_screen("mp-server-add", s));
    CHECK(s == MpScreen::ServerAdd);
    CHECK(parse_mp_screen("mp-server-edit", s));
    CHECK(s == MpScreen::ServerEdit);
    CHECK(parse_mp_screen("mp-server-remove", s));
    CHECK(s == MpScreen::ServerRemove);
    CHECK(std::string(mp_screen_name(MpScreen::ServerRemove)) == "mp-server-remove");
    CHECK_FALSE(over_battle(MpScreen::ServerAdd));
}

TEST_CASE("A plane's short name is its model's, as the hangar shows it") {
    CHECK(short_plane_name(PlaneId::P36A) == "P-36A");
    CHECK(short_plane_name(PlaneId::Bf109B) == "Bf 109B");
    CHECK(short_plane_name(PlaneId::P51B) == "P-51B");
    CHECK(short_plane_name(PlaneId::P47D) == "P-47D");
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CHECK(short_plane_name(id) == std::string(model_name(id)));
    }
    CHECK(std::string(nation_tag(Nation::Germany)) == "DE");
    CHECK(std::string(nation_tag(Nation::UK)) == "UK");
}

TEST_CASE("Waiting to respawn, the message strip counts down and says whom you're watching") {
    CHECK(spectate_message("OSPREY", 6.2f) == "OUT: 7 - WATCHING: OSPREY - LEFT/RIGHT: SWITCH");
    CHECK(spectate_message("WREN", -1.0f).starts_with("OUT: 0 - WATCHING: WREN"));
    // By the Life Rule (owner, 2026-12-15, #361): no countdown under Wave Clear or Permadeath.
    CHECK(spectate_message("WREN", 0.0f, LifeRule::WaveClear) ==
          "OUT: STAND-BY - WATCHING: WREN - LEFT/RIGHT: SWITCH");
    CHECK(spectate_message("WREN", 0.0f, LifeRule::Permadeath) ==
          "DEAD - WATCHING: WREN - LEFT/RIGHT: SWITCH");
}

TEST_CASE("A late joiner's strip says when they come in, and whom they watch meanwhile") {
    CHECK(joining_message("OSPREY") ==
          "JOINING AFTER THIS WAVE - WATCHING OSPREY - LEFT/RIGHT: SWITCH");
    CHECK(joining_message("") == "JOINING AFTER THIS WAVE"); // nobody flying to watch
}

TEST_CASE("The base panel's cursor moves between its rows, never onto a greyed one") {
    // The Hangar open: Up and Down move, stopping at the ends.
    CHECK(base_row_step(kMpBaseTakeOff, 1, false, true) == kMpBaseHangar);
    CHECK(base_row_step(kMpBaseHangar, 1, false, true) == kMpBaseHangar);
    CHECK(base_row_step(kMpBaseHangar, -1, false, true) == kMpBaseTakeOff);
    CHECK(base_row_step(kMpBaseTakeOff, -1, false, true) == kMpBaseTakeOff);
    // Greyed (not wired yet, or after an SOS landing): the cursor stays on Take off.
    CHECK(base_row_step(kMpBaseTakeOff, 1, false, false) == kMpBaseTakeOff);
    CHECK(base_row_step(kMpBaseTakeOff, 1, true, true) == kMpBaseTakeOff);
    CHECK(base_row_open(kMpBaseTakeOff, true, false));
    CHECK_FALSE(base_row_open(kMpBaseHangar, false, false));
    CHECK_FALSE(base_row_open(kMpBaseHangar, true, true));
    CHECK(base_row_open(kMpBaseHangar, false, true));
}

TEST_CASE("The live screens' data comes from the seats: each player's row, your base and respawn") {
    Rules r;
    for (int s = 0; s < 4; ++s) {
        r.add_fit(Fit{s == 2 ? PlaneId::Bf109E3 : PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, 4, 0b0111u); // seat 3 empty
    w.waves.current = 3;
    w.seats[0].tally = RunTally{4, 1, 2, 900};
    w.seats[0].score.fighters = 1;
    w.seats[0].score.points = 150;
    w.seats[1].state = SeatState::Down;
    w.seats[1].timer_s = 6.5f;
    w.seats[1].deaths = 2;
    w.seats[2].state = SeatState::AtBase;
    w.seats[2].timer_s = 21.0f;
    w.seats[2].last.points = 300;
    w.seats[2].last.total = 1450;
    w.seats[2].last.tier = DamageTier::Torn;
    w.seats[2].last.tier_share = 0.25f;
    w.seats[2].last.wave_share = 0.1f;
    const std::vector<std::string> names = {"KESTREL", "WREN", "", ""};
    const MpSample m = live_sample(w, 2, names, {0, 35, 12, 0}, 2, {1450, 2100, -1, -1});
    REQUIRE(m.scores.size() == 3);
    CHECK(m.scores[0].name == "KESTREL");
    CHECK(m.scores[0].host);
    CHECK(m.scores[0].kills == 6); // banked 4 + 1, and 1 this sortie
    CHECK(m.scores[0].sortie == 150);
    // BANKED is what they can spend, the host's figure, not the 900 banked this game (#380).
    CHECK(m.scores[0].banked == 1450);
    CHECK(m.scores[1].banked == 2100);
    CHECK(m.scores[2].banked == -1); // their save not found yet: blank
    CHECK(m.vault == -1);
    CHECK(m.scores[1].down);
    CHECK(m.scores[1].deaths == 2);
    CHECK(m.scores[1].ping_ms == 35);
    CHECK(m.scores[2].name == "PILOT 3"); // no name heard yet
    CHECK(m.scores[2].plane == PlaneId::Bf109E3);
    CHECK(m.scores[2].colour == 2);
    CHECK(m.wave == 3);
    CHECK(m.watching == 2);
    CHECK(m.base_left_s == 21.0f);
    CHECK(m.hangar_open);           // the Hangar at base, with the multiplayer saves (PR 6b)
    CHECK(mp_sample().hangar_open); // as the mock-ups showed it
    CHECK(m.report == std::vector<std::string>{"SORTIE: 300 POINTS",
                                               "BATTLE TORN +25%   WAVES +10%", "BANKED 1,450"});
    // Seat 1's view: respawning.
    const MpSample down = live_sample(w, 1, names, {}, 0);
    CHECK(down.respawn_s == 6.5f);
    CHECK(down.base_left_s == 0.0f);
    CHECK(down.scores[0].banked == -1); // no figures heard yet: blank
    // Banks Shared: every row blank, and the vault the one figure (#380, owner).
    const MpSample shared = live_sample(w, 0, names, {}, 0, {-1, -1, -1, -1}, 3200);
    CHECK(std::all_of(shared.scores.begin(), shared.scores.end(),
                      [](const ScoreRow& s) { return s.banked == -1; }));
    CHECK(shared.vault == 3200);
    Payout sos;
    sos.sos = true;
    sos.points = 100;
    sos.total = 340;
    CHECK(landing_report(sos) == std::vector<std::string>{"SORTIE: 100 POINTS",
                                                          "SOS LANDING: A SHARE BANKED",
                                                          "BANKED 340"});
}

TEST_CASE("A pilot who left in the air keeps their name and BANKED while the plane falls (#380)") {
    Rules r;
    for (int s = 0; s < 3; ++s) {
        r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, 3, 0b0111u);
    TableKept kept;
    // The host, in the game: the names and figures as they are, kept, and nobody left.
    std::vector<std::string> names = {"KESTREL", "WREN", "OSPREY"};
    Banked b{{1450, 600, 2100}, -1};
    table_keep(kept, w, names, b);
    CHECK(names == std::vector<std::string>{"KESTREL", "WREN", "OSPREY"});
    CHECK(b.seats == std::vector<int>{1450, 600, 2100});
    CHECK(b.left.empty());
    // WREN leaves in the air: the roster clears their name at once, the plane still falling.
    leave_seat(w, r, 1);
    REQUIRE(w.seats[1].leaving);
    names = {"KESTREL", "", "OSPREY"};
    table_keep(kept, w, names, b);
    CHECK(names[1] == "WREN");
    CHECK(b.seats[1] == 600);
    CHECK(b.left == std::vector<std::string>{"", "WREN", ""}); // for the players' games
    const MpSample m = live_sample(w, 0, names, {}, 0, b.seats);
    CHECK(m.scores[1].name == "WREN"); // the name whole (owner)
    CHECK(m.scores[1].left);
    CHECK(ping_text(m.scores[1]) == "DIS."); // in the PING column (owner, 2026-12-18)
    CHECK(m.scores[1].banked == 600);        // their points stay (owner)
    CHECK_FALSE(m.scores[0].left);
    CHECK(ping_text(m.scores[0]) == "HOST");
    // A newcomer waiting for that plane to come down: the row is still WREN's, and their figure.
    names = {"KESTREL", "HARRIER", "OSPREY"};
    b = Banked{{1450, 75, 2100}, -1};
    table_keep(kept, w, names, b);
    CHECK(names[1] == "WREN");
    CHECK(b.seats[1] == 600);
    CHECK(b.left[1] == "WREN");
    // A player's game takes the host's names, whatever its roster says or the order they come in.
    std::vector<std::string> theirs = {"KESTREL", "HARRIER", "OSPREY"};
    table_left(b, theirs);
    CHECK(theirs == std::vector<std::string>{"KESTREL", "WREN", "OSPREY"});
    theirs = {"KESTREL", ""};
    table_left(Banked{{}, -1, {"", "", "OSPREY"}}, theirs); // a short roster: made room
    CHECK(theirs == std::vector<std::string>{"KESTREL", "", "OSPREY"});
    // The plane down: the seat empties, and nobody is kept.
    w.seats[1] = Seat{};
    names = {"KESTREL", "HARRIER", "OSPREY"};
    b = Banked{{1450, 75, 2100}, -1};
    table_keep(kept, w, names, b);
    CHECK(b.left.empty());
    CHECK(names[1] == "HARRIER");
    // Others' rows: BOT, and a ping.
    ScoreRow bot;
    bot.bot = true;
    CHECK(ping_text(bot) == "BOT");
    ScoreRow far;
    far.ping_ms = 120;
    CHECK(ping_text(far) == "120");
}
