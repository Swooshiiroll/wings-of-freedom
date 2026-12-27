#include <string>
#include <vector>

#include "core/mp_front.hpp"
#include "core/rules_page.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's screens in play (design/multiplayer.md, The screens; #338): the pages, their keys
// and their mouse.

namespace {

constexpr int kW = 480;
constexpr int kH = 270;

MpAction key(MpFront& f, MenuInput in, const LobbyView& v = {}) {
    return mp_input(f, in, v);
}

MpFront at_menu() {
    MpFront f;
    f.pilot = "KESTREL";
    f.version = "0.1.1";
    mp_open(f, true);
    return f;
}

// Multiplayer > Host game: the co-op saves (design/coop_saves.md), then Host setup, as the game
// goes on once a save is picked.
void host_game(MpFront& f) {
    f.menu_row = kMpMenuHost;
    REQUIRE(key(f, MenuInput::Select) == MpAction::CoopSaves);
    REQUIRE(f.page == MpPage::CoopSaves);
    mp_to_host(f);
}

// Join's saved servers (#388), and what each answers: THURSDAY CREW open, WREN'S another version,
// HARRIER with a password.
std::vector<SavedServer> saved() {
    return {{"THURSDAY CREW", "192.168.1.20"},
            {"WREN'S", "192.168.1.21"},
            {"HARRIER", "harrier.example.net:47900"}};
}

std::vector<LanGame> games() {
    return {
        {"OSPREY", MpMode::CoopEscalation, 3, 8, "0.1.1", false, ""},
        {"WREN", MpMode::CoopEscalation, 2, 4, "0.1.2", false, ""},
        {"HARRIER", MpMode::CoopEscalation, 6, 8, "0.1.1", true, ""},
    };
}

// Multiplayer > Join, with the saved servers, each answered as games() says.
void open_join(MpFront& f) {
    mp_set_servers(f, saved());
    f.menu_row = kMpMenuJoin;
    REQUIRE(key(f, MenuInput::Select) == MpAction::Refresh); // the game asks each one at once
    REQUIRE(f.page == MpPage::Join);
    const std::vector<LanGame> g = games();
    for (std::size_t i = 0; i < g.size(); ++i) {
        mp_server_heard(f, i, g[i]);
    }
}

// A lobby as its buttons see it, with nobody lit.
LobbyView view_of(bool host, bool ready, bool all_ready) {
    LobbyView v;
    v.host = host;
    v.ready = ready;
    v.all_ready = all_ready;
    return v;
}

float mid_x(const MpBox& b) {
    return b.x + b.w * 0.5f;
}
float mid_y(const MpBox& b) {
    return b.y + b.h * 0.5f;
}

} // namespace

TEST_CASE("The first time, Multiplayer asks your name; Back leaves, OK keeps a good one") {
    MpFront f;
    f.version = "0.1.1";
    mp_open(f, false);
    CHECK(f.page == MpPage::Name);
    CHECK(mp_typing(f));
    CHECK(mp_field(f) == &f.name);
    CHECK(key(f, MenuInput::Back) == MpAction::Title);
    mp_open(f, false);
    CHECK(key(f, MenuInput::Select) == MpAction::None); // no name yet
    CHECK(f.page == MpPage::Name);
    mp_type(f, "Wren 2");
    CHECK(f.name.text == "Wren 2");
    mp_backspace(f);
    mp_type(f, "!");
    CHECK(key(f, MenuInput::Select) == MpAction::NameSaved);
    CHECK(f.pilot == "Wren !");
    CHECK(f.page == MpPage::Menu);
    CHECK_FALSE(f.first_name);
}

TEST_CASE("The Multiplayer menu: Host, Join, Pilot name, Options and Back") {
    MpFront f = at_menu();
    CHECK(f.page == MpPage::Menu);
    CHECK(f.menu_row == kMpMenuHost);
    CHECK_FALSE(mp_typing(f));
    key(f, MenuInput::Up);
    CHECK(f.menu_row == kMpMenuBack); // round and round
    CHECK(key(f, MenuInput::Select) == MpAction::Title);
    CHECK(key(f, MenuInput::Back) == MpAction::Title);
    // Pilot name: your name to change; Back keeps the old one.
    f.menu_row = kMpMenuPilot;
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Name);
    CHECK(f.name.text == "KESTREL");
    mp_backspace(f);
    CHECK(key(f, MenuInput::Back) == MpAction::None);
    CHECK(f.page == MpPage::Menu);
    CHECK(f.name.text == "KESTREL");
    CHECK(f.pilot == "KESTREL");
    f.menu_row = kMpMenuOptions;
    CHECK(key(f, MenuInput::Select) == MpAction::Options);
    f.menu_row = kMpMenuJoin;
    CHECK(key(f, MenuInput::Select) == MpAction::Refresh); // the game asks the saved servers
    CHECK(f.page == MpPage::Join);
    key(f, MenuInput::Back);
    f.menu_row = kMpMenuHost; // Host game: its co-op saves first (design/coop_saves.md)
    CHECK(key(f, MenuInput::Select) == MpAction::CoopSaves);
    CHECK(f.page == MpPage::CoopSaves);
}

TEST_CASE("Host setup steps its settings, skips the host's powers until they come, and opens") {
    MpFront f = at_menu();
    host_game(f);
    REQUIRE(f.page == MpPage::Host);
    CHECK(f.host_row == kHostMode);                    // the first row (#361)
    CHECK(key(f, MenuInput::Right) == MpAction::None); // Co-op Escalation only, for now
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostPlayers);
    CHECK(key(f, MenuInput::Right) == MpAction::None); // 8 is the most
    for (int i = 0; i < 10; ++i) {
        key(f, MenuInput::Left);
    }
    CHECK(f.settings.max_players == 1);
    CHECK(key(f, MenuInput::Select) == MpAction::HostSaved); // Enter steps it too
    CHECK(f.settings.max_players == 2);
    // Down to the password: typed, as stars on the screen.
    while (f.host_row != kHostPassword) {
        key(f, MenuInput::Down);
    }
    CHECK(mp_typing(f));
    CHECK(mp_type(f, "hawk") == MpAction::HostSaved);
    CHECK(f.settings.password == "hawk");
    CHECK(mp_backspace(f) == MpAction::HostSaved);
    CHECK(f.settings.password == "haw");
    // The IP list's mode switches with Left and Right; the ping limit steps (#338 PR 7).
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostIpList);
    CHECK_FALSE(f.settings.whitelist);
    CHECK(key(f, MenuInput::Right) == MpAction::HostSaved);
    CHECK(f.settings.whitelist);
    CHECK(key(f, MenuInput::Left) == MpAction::HostSaved);
    CHECK_FALSE(f.settings.whitelist);
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostPingLimit);
    CHECK(f.settings.ping_limit_ms == 0);
    CHECK(key(f, MenuInput::Right) == MpAction::HostSaved);
    CHECK(f.settings.ping_limit_ms == 50);
    CHECK(key(f, MenuInput::Left) == MpAction::HostSaved);
    CHECK(key(f, MenuInput::Left) == MpAction::None); // OFF is the least
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostPort);
    // The port: a text box, typed digits only (owner, 2026-12-13, #356: not stepped).
    while (f.settings.port > 0) {
        mp_backspace(f);
    }
    CHECK_FALSE(host_row_open(f, kHostOpen)); // no port, no lobby
    mp_type(f, "479x00");
    CHECK(f.settings.port == 47900);
    mp_type(f, "9");
    CHECK(f.settings.port == 47900); // past 65535
    CHECK(key(f, MenuInput::Right) == MpAction::None);
    CHECK(f.settings.port == 47900);
    // OPEN LOBBY and BACK, side by side.
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostOpen);
    CHECK_FALSE(mp_typing(f));
    key(f, MenuInput::Right);
    CHECK(f.host_row == kHostBack);
    key(f, MenuInput::Left);
    CHECK(key(f, MenuInput::Select) == MpAction::OpenLobby);
    CHECK(key(f, MenuInput::Back) == MpAction::CoopSaves); // the co-op saves, read again
    CHECK(f.page == MpPage::CoopSaves);
}

TEST_CASE("Join lists the saved servers: every one lights, JOIN takes this version's") {
    MpFront f = at_menu();
    open_join(f);
    CHECK(f.join_focus == JoinFocus::List);
    CHECK(f.join_row == 0);
    CHECK(join_row_open(f, 0));
    CHECK_FALSE(join_row_open(f, 1)); // v0.1.2
    // A build of the same stable can be joined (#386): this game is v0.1.1.
    std::vector<LanGame> fixes = games();
    fixes[1].version = "0.1.1-2";
    mp_server_heard(f, 1, fixes[1]);
    CHECK(join_row_open(f, 1));
    fixes[1].version = "0.1.1-pre.4"; // a test build before it: not the same stable
    mp_server_heard(f, 1, fixes[1]);
    CHECK_FALSE(join_row_open(f, 1));
    fixes[1].version = "0.1.1-2?"; // the same stable on another protocol: the game marks it so
    mp_server_heard(f, 1, fixes[1]);
    CHECK_FALSE(join_row_open(f, 1));
    mp_server_heard(f, 1, games()[1]);
    // Another version's server lights (EDIT and REMOVE take it), but nothing joins it.
    key(f, MenuInput::Down);
    CHECK(f.join_row == 1);
    CHECK_FALSE(join_can_join(f));
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Join);
    // One with a password asks for it first; the boxes name it by its saved name.
    key(f, MenuInput::Down);
    CHECK(f.join_row == 2);
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Password);
    CHECK(f.joining == "harrier.example.net:47900");
    CHECK(f.joining_host == "HARRIER");
    CHECK(mp_typing(f));
    mp_type(f, "hawk");
    CHECK(f.password.text == "hawk");
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.password.text == "hawk");
    CHECK(key(f, MenuInput::Back) == MpAction::CancelJoin);
    CHECK(f.page == MpPage::Join);
    // An open one joins at once, at its address as saved.
    f.join_row = 0;
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.page == MpPage::Joining);
    CHECK(f.joining == "192.168.1.20");
    CHECK(f.joining_host == "THURSDAY CREW");
}

TEST_CASE("Join tries a server that hasn't answered: ASKING... and OFFLINE (owner)") {
    MpFront f = at_menu();
    mp_set_servers(f, saved());
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    CHECK(f.servers[0].state == ServerState::Asking);
    CHECK(join_row_open(f, 0));
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.joining == "192.168.1.20");
    key(f, MenuInput::Back);
    mp_servers_tick(f, kServerOfflineS);
    CHECK(f.servers[0].state == ServerState::Offline);
    CHECK(join_row_open(f, 0));
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    key(f, MenuInput::Back);
    // REFRESH: asked again from the start, OFFLINE back to ASKING; one that answered stays up.
    mp_server_heard(f, 2, games()[2]);
    mp_servers_refresh(f);
    CHECK(f.servers[0].state == ServerState::Asking);
    CHECK(f.servers[2].state == ServerState::Up);
    CHECK(f.servers[2].quiet_s == 0.0f);
    // Opening Join again asks every one afresh.
    key(f, MenuInput::Back);
    REQUIRE(f.page == MpPage::Menu);
    key(f, MenuInput::Select);
    CHECK(f.servers[2].state == ServerState::Asking);
}

TEST_CASE("Join takes a typed address: Tab, or down past the list") {
    MpFront f = at_menu();
    open_join(f);
    key(f, MenuInput::Down); // WREN'S
    key(f, MenuInput::Down); // HARRIER
    key(f, MenuInput::Down); // the address
    CHECK(f.join_focus == JoinFocus::Address);
    CHECK(mp_typing(f));
    CHECK(mp_field(f) == &f.address);
    CHECK(key(f, MenuInput::Select) == MpAction::None); // nothing typed
    mp_type(f, "203.0.113.7:47815 x");                  // a space isn't an address's
    CHECK(f.address.text == "203.0.113.7:47815x");
    mp_backspace(f);
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.joining == "203.0.113.7:47815");
    CHECK(f.joining_host.empty()); // typed: the game remembers it for next time
    key(f, MenuInput::Back);       // cancel
    // Tab goes back to the list, and to the address again.
    mp_tab(f);
    CHECK(f.join_focus == JoinFocus::List);
    mp_tab(f);
    CHECK(f.join_focus == JoinFocus::Address);
    // Down to the buttons: JOIN takes the address typed; REFRESH asks again; BACK leaves.
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Join);
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.joining == "203.0.113.7:47815");
    key(f, MenuInput::Back);
    f.join_focus = JoinFocus::Join;
    key(f, MenuInput::Right);
    CHECK(key(f, MenuInput::Select) == MpAction::Refresh);
    key(f, MenuInput::Right);
    key(f, MenuInput::Right);
    CHECK(f.join_focus == JoinFocus::Back);
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Menu);
}

TEST_CASE("JOIN with nothing to join is greyed: the keys and the mouse pass it by") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    // No saved servers, nothing typed: on the address, and Down goes past JOIN to REFRESH.
    CHECK(f.join_focus == JoinFocus::Address);
    CHECK_FALSE(join_can_join(f));
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Refresh);
    key(f, MenuInput::Left);
    CHECK(f.join_focus == JoinFocus::Refresh);
    const MpBox join = mp_join_button(kW, JoinFocus::Join);
    mp_point(f, mid_x(join), mid_y(join), false, 0, {}, kW, kH);
    CHECK(f.join_focus == JoinFocus::Refresh);
    CHECK(mp_point(f, mid_x(join), mid_y(join), true, 1, {}, kW, kH) == MpAction::None);
    // Something typed: JOIN can be chosen.
    key(f, MenuInput::Up);
    mp_type(f, "10.0.0.5");
    CHECK(join_can_join(f));
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Join);
    // The server JOIN would join answers with another version: the cursor moves off the greyed
    // JOIN.
    MpFront g = at_menu();
    mp_set_servers(g, saved());
    g.menu_row = kMpMenuJoin;
    key(g, MenuInput::Select);
    REQUIRE(g.join_focus == JoinFocus::List);
    g.join_focus = JoinFocus::Join;
    CHECK(join_can_join(g)); // ASKING: it tries
    mp_server_heard(g, 0, games()[1]);
    CHECK(g.join_focus == JoinFocus::Refresh);
}

TEST_CASE("Join starts on the first saved server, or on the address with none") {
    MpFront f = at_menu();
    f.address.text = "192.168.0.50"; // remembered: Enter joins it
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    CHECK(f.join_focus == JoinFocus::Address);
    CHECK(mp_typing(f));
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.joining == "192.168.0.50");
    // Pointing at a button doesn't take the focus off the line being typed; a click does.
    MpFront g = at_menu();
    g.menu_row = kMpMenuJoin;
    key(g, MenuInput::Select);
    const MpBox refresh = mp_join_button(kW, JoinFocus::Refresh);
    mp_point(g, mid_x(refresh), mid_y(refresh), false, 0, {}, kW, kH);
    CHECK(g.join_focus == JoinFocus::Address);
    CHECK(mp_typing(g));
    // With saved servers: the first one lit.
    MpFront h = at_menu();
    open_join(h);
    CHECK(h.join_focus == JoinFocus::List);
    CHECK(h.join_row == 0);
    CHECK_FALSE(h.join_typed);
    CHECK_FALSE(mp_typing(h));
}

TEST_CASE("ADD, EDIT and REMOVE beside the list: Right to them, Left back") {
    MpFront f = at_menu();
    open_join(f);
    key(f, MenuInput::Down); // WREN'S
    key(f, MenuInput::Right);
    CHECK(f.join_focus == JoinFocus::Add);
    CHECK(f.join_row == 1); // still the one EDIT and REMOVE take
    key(f, MenuInput::Up);
    CHECK(f.join_focus == JoinFocus::Add);
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Edit);
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Remove);
    key(f, MenuInput::Left);
    CHECK(f.join_focus == JoinFocus::List);
    CHECK(f.join_row == 1);
    // Down past REMOVE: the address line; Up from it: the list.
    f.join_focus = JoinFocus::Remove;
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Address);
    CHECK(f.join_typed);
    key(f, MenuInput::Up);
    CHECK(f.join_focus == JoinFocus::List);
}

TEST_CASE("ADD A SERVER: a name and an address, OK greyed until both are usable") {
    MpFront f = at_menu();
    open_join(f);
    f.join_focus = JoinFocus::Add;
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    REQUIRE(f.page == MpPage::ServerEdit);
    CHECK(f.server_editing == -1);
    CHECK(f.server_row == kServerName);
    CHECK(f.server_name.text.empty());
    CHECK(f.server_address.text.empty());
    CHECK(mp_typing(f));
    CHECK(mp_field(f) == &f.server_name);
    CHECK_FALSE(server_ok(f));
    // Enter goes on to the next line; on ADDRESS, back to a line that isn't usable yet.
    key(f, MenuInput::Select);
    CHECK(f.server_row == kServerAddress);
    CHECK(mp_field(f) == &f.server_address);
    mp_type(f, "10.0.0.9");
    key(f, MenuInput::Select);
    CHECK(f.server_row == kServerName); // no name yet
    mp_type(f, "NEW BOX");
    CHECK(server_ok(f));
    key(f, MenuInput::Down);
    key(f, MenuInput::Down);
    CHECK(f.server_row == kServerOk);
    CHECK_FALSE(mp_typing(f));
    CHECK(key(f, MenuInput::Select) == MpAction::ServersSaved);
    CHECK(f.page == MpPage::Join);
    REQUIRE(f.servers.size() == 4);
    CHECK(f.servers[3].server == SavedServer{"NEW BOX", "10.0.0.9"}); // on the end
    CHECK(f.servers[3].state == ServerState::Asking);
    CHECK(f.join_row == 3); // lit in the list
    CHECK(f.join_focus == JoinFocus::List);
    CHECK(mp_saved_servers(f).back() == SavedServer{"NEW BOX", "10.0.0.9"});
    // Down past a greyed OK goes to BACK; Tab goes round the lines; Esc keeps nothing.
    f.join_focus = JoinFocus::Add;
    key(f, MenuInput::Select);
    mp_type(f, "X");
    key(f, MenuInput::Down);
    key(f, MenuInput::Down);
    CHECK(f.server_row == kServerBack);
    key(f, MenuInput::Left);
    CHECK(f.server_row == kServerBack); // OK greyed: never lit
    mp_tab(f);
    CHECK(f.server_row == kServerName);
    mp_tab(f);
    CHECK(f.server_row == kServerAddress);
    mp_type(f, "1.2.3.4");
    mp_tab(f);
    CHECK(f.server_row == kServerOk);
    CHECK(key(f, MenuInput::Back) == MpAction::None);
    CHECK(f.page == MpPage::Join);
    CHECK(f.servers.size() == 4);
}

TEST_CASE("EDIT SERVER changes the lit one where it is; a new address asks again") {
    MpFront f = at_menu();
    open_join(f);
    f.join_row = 2; // HARRIER, up with a password
    f.join_focus = JoinFocus::Edit;
    key(f, MenuInput::Select);
    REQUIRE(f.page == MpPage::ServerEdit);
    CHECK(f.server_editing == 2);
    CHECK(f.server_name.text == "HARRIER");
    CHECK(f.server_address.text == "harrier.example.net:47900");
    CHECK(front_sample(f, nullptr, 0).server_new == false);
    for (int i = 0; i < 7; ++i) {
        mp_backspace(f);
    }
    mp_type(f, "HAWK'S");
    key(f, MenuInput::Select); // to ADDRESS
    key(f, MenuInput::Select); // to OK
    CHECK(key(f, MenuInput::Select) == MpAction::ServersSaved);
    REQUIRE(f.servers.size() == 3);
    CHECK(f.servers[2].server.name == "HAWK'S");
    CHECK(f.servers[2].state == ServerState::Up); // the same address: what it said still holds
    CHECK(f.join_row == 2);
    // An address that can't be joined greys OK: a port past 65535.
    f.join_focus = JoinFocus::Edit;
    key(f, MenuInput::Select);
    key(f, MenuInput::Down);
    mp_type(f, "0");
    CHECK(f.server_address.text == "harrier.example.net:479000");
    CHECK_FALSE(server_ok(f));
    // A new address: asked again from the start.
    mp_backspace(f);
    mp_backspace(f);
    mp_type(f, "1");
    key(f, MenuInput::Select);
    CHECK(key(f, MenuInput::Select) == MpAction::ServersSaved);
    CHECK(f.servers[2].server.address == "harrier.example.net:47901");
    CHECK(f.servers[2].state == ServerState::Asking);
    CHECK(f.servers[1].server.name == "WREN'S"); // the others where they were
}

TEST_CASE("REMOVE asks first, NO lit; YES takes the lit server off the list") {
    MpFront f = at_menu();
    open_join(f);
    f.join_row = 1;
    f.join_focus = JoinFocus::Remove;
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    REQUIRE(f.page == MpPage::ServerRemove);
    CHECK(f.remove_button == 1); // NO (owner)
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Join);
    CHECK(f.servers.size() == 3);
    key(f, MenuInput::Select);
    key(f, MenuInput::Left);
    CHECK(key(f, MenuInput::Back) == MpAction::None); // Esc: NO, whatever's lit
    CHECK(f.servers.size() == 3);
    key(f, MenuInput::Select);
    key(f, MenuInput::Left);
    CHECK(f.remove_button == 0);
    CHECK(key(f, MenuInput::Select) == MpAction::ServersSaved);
    CHECK(f.page == MpPage::Join);
    REQUIRE(f.servers.size() == 2);
    CHECK(f.servers[0].server.name == "THURSDAY CREW");
    CHECK(f.servers[1].server.name == "HARRIER");
    CHECK(f.join_row == 1);
    CHECK(f.join_focus == JoinFocus::Remove);
    // The last one gone: EDIT and REMOVE greyed, the keys on ADD.
    key(f, MenuInput::Select);
    key(f, MenuInput::Left);
    key(f, MenuInput::Select);
    key(f, MenuInput::Select);
    key(f, MenuInput::Left);
    CHECK(key(f, MenuInput::Select) == MpAction::ServersSaved);
    CHECK(f.servers.empty());
    CHECK(f.join_focus == JoinFocus::Add);
}

TEST_CASE("ADD is greyed at 50 saved servers; EDIT and REMOVE with none") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    CHECK(join_side_open(f, JoinFocus::Add));
    CHECK_FALSE(join_side_open(f, JoinFocus::Edit));
    CHECK_FALSE(join_side_open(f, JoinFocus::Remove));
    // An empty list: Up from the address is ADD, and past it (EDIT, REMOVE greyed) the address.
    key(f, MenuInput::Up);
    CHECK(f.join_focus == JoinFocus::Add);
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Address);
    key(f, MenuInput::Up);
    key(f, MenuInput::Left);
    CHECK(f.join_focus == JoinFocus::Address);
    f.join_focus = JoinFocus::Edit; // (never lit with none, but its Enter does nothing)
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Join);
    // 50: ADD greyed, Right from the list goes to EDIT; more than 50 from the file are dropped.
    std::vector<SavedServer> many;
    for (std::size_t i = 0; i < kMaxServers + 3; ++i) {
        many.push_back({"BOX " + std::to_string(i), "10.0.0." + std::to_string(i)});
    }
    mp_set_servers(f, many);
    CHECK(f.servers.size() == kMaxServers);
    CHECK_FALSE(join_side_open(f, JoinFocus::Add));
    f.join_focus = JoinFocus::List;
    key(f, MenuInput::Right);
    CHECK(f.join_focus == JoinFocus::Edit);
    key(f, MenuInput::Up);
    CHECK(f.join_focus == JoinFocus::Edit); // past the greyed ADD: nowhere
    f.join_focus = JoinFocus::Add;
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Join);
}

TEST_CASE("An answer is heard by every server asked where it came from, and no other") {
    MpFront f = at_menu();
    std::vector<SavedServer> s = saved();
    s.push_back({"CREW AGAIN", "192.168.1.20:47815"}); // the same place, saved twice
    mp_set_servers(f, s);
    const std::vector<std::optional<ServerAt>> asked = {
        ServerAt{"192.168.1.20", 47815},
        std::nullopt, // not asked yet (its name still being looked up, say)
        ServerAt{"198.51.100.9", 47900},
        ServerAt{"192.168.1.20", 47815},
    };
    CHECK(mp_server_answer(f, asked, {"192.168.1.20", 47815}, games()[0]) == 2);
    CHECK(f.servers[0].state == ServerState::Up);
    CHECK(f.servers[3].state == ServerState::Up);
    CHECK(f.servers[3].game.address == "192.168.1.20:47815"); // joined as saved
    CHECK(f.servers[1].state == ServerState::Asking);
    // From another port, or a place nobody was asked at: nobody's.
    CHECK(mp_server_answer(f, asked, {"198.51.100.9", 47815}, games()[2]) == 0);
    CHECK(mp_server_answer(f, asked, {"203.0.113.1", 47900}, games()[2]) == 0);
    CHECK(f.servers[2].state == ServerState::Asking);
    CHECK(mp_server_answer(f, asked, {"198.51.100.9", 47900}, games()[2]) == 1);
    CHECK(f.servers[2].game.locked);
    // A list shorter than the servers (one added since it was asked): the rest wait.
    CHECK(mp_server_answer(f, {ServerAt{"192.168.1.20", 47815}}, {"192.168.1.20", 47815},
                           games()[0]) == 1);
}

TEST_CASE("The mouse wheel scrolls Join's list; the lit server stays lit, out of sight or not") {
    MpFront f = at_menu();
    std::vector<SavedServer> many;
    for (int i = 0; i < 12; ++i) {
        many.push_back({"BOX " + std::to_string(i), "10.0.0." + std::to_string(i)});
    }
    mp_set_servers(f, many);
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    REQUIRE(f.join_row == 0);
    mp_wheel(f, 3, {});
    CHECK(f.join_top == 3);
    CHECK(f.join_row == 0); // scrolled out of sight, still the one JOIN, EDIT and REMOVE take
    mp_wheel(f, 50, {});
    CHECK(f.join_top == 12 - kMpListShown); // to the end, no further
    CHECK(f.join_row == 0);
    // A key brings it back into view.
    key(f, MenuInput::Down);
    CHECK(f.join_row == 1);
    CHECK(f.join_top == 1);
    mp_wheel(f, -50, {});
    CHECK(f.join_top == 0);
    CHECK(f.join_row == 1);
    // A click on a row in view lights it.
    mp_wheel(f, 4, {});
    const MpBox fifth = mp_join_game(kW, 0); // the first shown: BOX 4
    mp_point(f, mid_x(fifth), mid_y(fifth), true, 1, {}, kW, kH);
    CHECK(f.join_row == 4);
    // A short list doesn't scroll.
    MpFront g = at_menu();
    open_join(g);
    mp_wheel(g, 2, {});
    CHECK(g.join_top == 0);
    CHECK(g.join_row == 0);
}

TEST_CASE("The screens' data: the page's state, and the lobby's from your seat") {
    MpFront f = at_menu();
    f.joining = "10.0.0.5:47900";
    f.joining_host = "";
    MpSample m = front_sample(f, nullptr, 0);
    CHECK(m.dialog_host == "10.0.0.5:47900"); // a typed address names itself
    CHECK(m.players.empty());
    CHECK(m.scores.empty());
    CHECK(m.lobby_row == -1);
    LobbySettings s;
    s.max_players = 3;
    s.rules.enemy_nations = kEnemyUK;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P36A);
    lobby_join(l, 2, "WREN", PlaneId::P26A);
    lobby_ready(l, 2, true);
    mp_to_lobby(f);
    m = front_sample(f, &l, 2);     // WREN's view
    REQUIRE(m.players.size() == 3); // every seat, in seat order (#361 step 3)
    CHECK(m.players[1].empty);      // (the free seat between)
    CHECK(m.you == 2);
    CHECK(m.players[static_cast<std::size_t>(m.you)].name == "WREN");
    CHECK(m.you_ready);
    CHECK(m.settings.rules.enemy_nations == kEnemyUK);
    CHECK(m.rules == s.rules); // the GAME RULES summary's (#361)
    CHECK(m.lobby_says == "You're Ready. Press again if you're not.");
    m = front_sample(f, &l, 0); // the host's
    CHECK(m.you == 0);
    CHECK_FALSE(m.you_ready);
    // Off the lobby page, Host setup's own settings show.
    f.page = MpPage::Host;
    m = front_sample(f, &l, 0);
    CHECK(m.settings.rules == f.settings.rules);
    CHECK(m.players.empty());
}

TEST_CASE("A long list scrolls to keep the lit server in sight") {
    MpFront f = at_menu();
    std::vector<SavedServer> many;
    for (int i = 0; i < 7; ++i) {
        many.push_back({"BOX " + std::to_string(i), "10.0.0." + std::to_string(i)});
    }
    mp_set_servers(f, many);
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    for (int i = 0; i < 6; ++i) {
        key(f, MenuInput::Down);
    }
    CHECK(f.join_row == 6);
    CHECK(f.join_top == 6 - kMpListShown + 1);
    for (int i = 0; i < 4; ++i) {
        key(f, MenuInput::Up);
    }
    CHECK(f.join_row == 2);
    CHECK(f.join_top == 2);
}

TEST_CASE("A notice's OK goes back where it says") {
    MpFront f = at_menu();
    mp_notice(f, "CAN'T JOIN WREN", "THE HOST RUNS v0.1.2; YOU HAVE v0.1.1",
              "Switch versions in the launcher.", MpPage::Join);
    CHECK(f.page == MpPage::Notice);
    key(f, MenuInput::Select);
    CHECK(f.page == MpPage::Join);
    mp_notice(f, "CAN'T HOST", "PORT 80 IS IN USE", "", MpPage::Host);
    key(f, MenuInput::Back);
    CHECK(f.page == MpPage::Host);
}

TEST_CASE("The lobby's buttons: a player's and the host's, greyed ones never lit") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    const LobbyView player = view_of(false, false, false);
    CHECK_FALSE(lobby_button_shown(kLobbyStart, player));
    CHECK_FALSE(lobby_button_shown(kLobbyKick, player));
    CHECK(lobby_button_shown(kLobbyHangar, player));
    CHECK(lobby_button_open(kLobbyHangar, player)); // your multiplayer save's (PR 6b)
    CHECK(f.lobby_button == kLobbyReady);
    key(f, MenuInput::Right, player);
    CHECK(f.lobby_button == kLobbyHangar);
    CHECK(key(f, MenuInput::Select, player) == MpAction::Hangar);
    CHECK(lobby_hint(f, player) == "Your plane, its fits and its paint, on your save here.");
    key(f, MenuInput::Right, player);
    CHECK(f.lobby_button == kLobbyLeave); // past the host's buttons
    key(f, MenuInput::Right, player);
    CHECK(f.lobby_button == kLobbyReady); // round
    CHECK(key(f, MenuInput::Select, player) == MpAction::Ready);
    CHECK(key(f, MenuInput::Back, player) == MpAction::None); // it asks first (#377)
    CHECK(f.page == MpPage::LeaveAsk);
    CHECK(key(f, MenuInput::Back, player) == MpAction::None); // Esc again: NO
    REQUIRE(f.page == MpPage::Lobby);
    CHECK(lobby_hint(f, player) == "Ready: the countdown starts when everyone is.");
    CHECK(lobby_hint(f, view_of(false, true, false)) == "You're Ready. Press again if you're not.");
    // The host: Start once everyone is Ready; Kick, Ban and Save greyed with no pilot lit.
    const LobbyView waiting = view_of(true, true, false);
    const LobbyView all = view_of(true, true, true);
    CHECK_FALSE(lobby_button_open(kLobbyStart, waiting));
    CHECK(lobby_button_open(kLobbyStart, all));
    CHECK_FALSE(lobby_button_open(kLobbyKick, all));
    CHECK_FALSE(lobby_button_open(kLobbyBan, all));
    key(f, MenuInput::Right, all);
    key(f, MenuInput::Right, all);
    CHECK(f.lobby_button == kLobbyStart);
    CHECK(key(f, MenuInput::Select, all) == MpAction::Start);
    // Someone isn't Ready any more: Start isn't left lit.
    mp_settle(f, waiting);
    CHECK(f.lobby_button == kLobbyReady);
    key(f, MenuInput::Right, waiting);
    key(f, MenuInput::Right, waiting);
    CHECK(f.lobby_button == kLobbyLeave);
    CHECK(lobby_hint(f, waiting) == "Close the game: everyone leaves it.");
}

TEST_CASE("The mouse lights what it points at, and a click does it") {
    MpFront f = at_menu();
    const MpBox options = mp_menu_row(kW, kMpMenuOptions);
    CHECK(mp_point(f, mid_x(options), mid_y(options), false, 1, {}, kW, kH) == MpAction::None);
    CHECK(f.menu_row == kMpMenuOptions);
    CHECK(mp_point(f, mid_x(options), mid_y(options), true, 1, {}, kW, kH) == MpAction::Options);
    // Host setup: a click lights a row, the next steps it; the greyed rows don't light.
    host_game(f);
    const MpBox list = mp_host_row(kHostIpList);
    mp_point(f, mid_x(list), mid_y(list), true, 1, {}, kW, kH);
    CHECK(f.host_row == kHostIpList);
    CHECK_FALSE(f.settings.whitelist);
    CHECK(mp_point(f, list.x + list.w - 8.0f, mid_y(list), true, 1, {}, kW, kH) ==
          MpAction::HostSaved);
    CHECK(f.settings.whitelist);
    const MpBox ip = mp_host_row(kHostIpList); // open now (#338 PR 7)
    mp_point(f, mid_x(ip), mid_y(ip), true, 1, {}, kW, kH);
    CHECK(f.host_row == kHostIpList);
    const MpBox players = mp_host_row(kHostPlayers);
    mp_point(f, mid_x(players), mid_y(players), true, 1, {}, kW, kH);
    // On the lit row, a click on the "<" steps it back.
    const float back_x = players.x + players.w - 4.0f - (1.0f + 4.0f) * 8.0f + 2.0f;
    mp_point(f, back_x, mid_y(players), true, 1, {}, kW, kH);
    CHECK(f.settings.max_players == 7);
    const MpBox open = mp_host_row(kHostOpen);
    CHECK(mp_point(f, mid_x(open), mid_y(open), true, 1, {}, kW, kH) == MpAction::OpenLobby);
    // Join: a click lights a server, a double click joins it.
    mp_set_servers(f, saved());
    mp_to_join(f);
    const std::vector<LanGame> heard = games();
    for (std::size_t i = 0; i < heard.size(); ++i) {
        mp_server_heard(f, i, heard[i]);
    }
    const MpBox harrier = mp_join_game(kW, 2);
    CHECK(mp_point(f, mid_x(harrier), mid_y(harrier), true, 1, {}, kW, kH) == MpAction::None);
    CHECK(f.join_row == 2);
    const MpBox wren = mp_join_game(kW, 1);
    CHECK(mp_point(f, mid_x(wren), mid_y(wren), true, 2, {}, kW, kH) == MpAction::None);
    CHECK(f.join_row == 1); // another version's: lit (for EDIT and REMOVE), never joined
    CHECK(f.page == MpPage::Join);
    const MpBox osprey = mp_join_game(kW, 0);
    CHECK(mp_point(f, mid_x(osprey), mid_y(osprey), true, 2, {}, kW, kH) == MpAction::Join);
    CHECK(f.joining == "192.168.1.20");
    const MpBox cancel = mp_dialog_button(kW, kH, MpPage::Joining, 0);
    CHECK(mp_point(f, mid_x(cancel), mid_y(cancel), true, 1, {}, kW, kH) == MpAction::CancelJoin);
    const MpBox refresh = mp_join_button(kW, JoinFocus::Refresh);
    CHECK(mp_point(f, mid_x(refresh), mid_y(refresh), true, 1, {}, kW, kH) == MpAction::Refresh);
    // Beside the list (#388): pointing lights one only once the keys are among them; a click
    // presses it.
    f.join_focus = JoinFocus::List;
    const MpBox edit_box = mp_join_button(kW, JoinFocus::Edit);
    CHECK(edit_box.x >= mp_join_list(kW).x + mp_join_list(kW).w); // beside the list, not on it
    CHECK(edit_box.x + edit_box.w <= static_cast<float>(kW) - 24.0f);
    mp_point(f, mid_x(edit_box), mid_y(edit_box), false, 0, {}, kW, kH);
    CHECK(f.join_focus == JoinFocus::List);
    f.join_row = 0;
    CHECK(mp_point(f, mid_x(edit_box), mid_y(edit_box), true, 1, {}, kW, kH) == MpAction::None);
    REQUIRE(f.page == MpPage::ServerEdit);
    CHECK(f.server_name.text == "THURSDAY CREW");
    const MpBox address_box = mp_server_field(kW, kH, kServerAddress);
    mp_point(f, mid_x(address_box), mid_y(address_box), true, 1, {}, kW, kH);
    CHECK(f.server_row == kServerAddress);
    const MpBox ok_box = mp_dialog_button(kW, kH, MpPage::ServerEdit, 0);
    mp_point(f, mid_x(ok_box), mid_y(ok_box), false, 0, {}, kW, kH);
    CHECK(f.server_row == kServerAddress); // pointing doesn't take the line being typed
    CHECK(mp_point(f, mid_x(ok_box), mid_y(ok_box), true, 1, {}, kW, kH) == MpAction::ServersSaved);
    CHECK(f.page == MpPage::Join);
    const MpBox remove_box = mp_join_button(kW, JoinFocus::Remove);
    mp_point(f, mid_x(remove_box), mid_y(remove_box), true, 1, {}, kW, kH);
    REQUIRE(f.page == MpPage::ServerRemove);
    const MpBox no_box = mp_remove_button(kW, kH, 1);
    const MpBox yes_box = mp_remove_button(kW, kH, 0);
    CHECK(no_box.x > yes_box.x);
    CHECK(mp_point(f, mid_x(yes_box), mid_y(yes_box), true, 1, {}, kW, kH) ==
          MpAction::ServersSaved);
    CHECK(f.servers.size() == 2);
    CHECK(f.servers[0].server.name == "WREN'S");
    // The lobby: only the buttons that can be chosen light.
    mp_to_lobby(f);
    const LobbyView v = view_of(true, false, false);
    const MpBox start = mp_lobby_button(kLobbyStart);
    mp_point(f, mid_x(start), mid_y(start), false, 1, v, kW, kH);
    CHECK(f.lobby_button == kLobbyReady);
    const MpBox leave = mp_lobby_button(kLobbyLeave);
    CHECK(mp_point(f, mid_x(leave), mid_y(leave), true, 1, v, kW, kH) == MpAction::None);
    REQUIRE(f.page == MpPage::LeaveAsk); // LEAVE asks too (#377)
    const MpBox yes = mp_leave_button(kW, kH, v.host, 0);
    CHECK(mp_point(f, mid_x(yes), mid_y(yes), true, 1, v, kW, kH) == MpAction::Leave);
}

// --- Left and Right between the seats and GAME RULES (#378; owner, 2026-12-17) ---

TEST_CASE("The host: Right from the seats to GAME RULES, Left back to the same seat") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    LobbyView host = view_of(true, false, false);
    host.taken = 0b111u; // the host and two players
    host.seats = 4;
    // GAME RULES first (Up from LEAVE), then Left: the last pilot's seat, the first time.
    f.lobby_button = kLobbyLeave;
    key(f, MenuInput::Up, host);
    REQUIRE(f.lobby_on_rules);
    key(f, MenuInput::Left, host);
    CHECK_FALSE(f.lobby_on_rules);
    CHECK(f.lobby_in_list);
    CHECK(f.lobby_pilot == 2);
    // Up to seat 1, Right to GAME RULES, Left back to seat 1.
    key(f, MenuInput::Up, host);
    REQUIRE(f.lobby_pilot == 1);
    CHECK(key(f, MenuInput::Right, host) == MpAction::None);
    CHECK(f.lobby_on_rules);
    CHECK_FALSE(f.lobby_in_list);
    CHECK(f.lobby_pilot == 1); // still lit, to come back to
    CHECK(lobby_hint(f, host) == "Modify game rules.");
    key(f, MenuInput::Left, host);
    CHECK(f.lobby_in_list);
    CHECK(f.lobby_pilot == 1);
    // Right, then Down: from GAME RULES, Down still goes to the buttons.
    key(f, MenuInput::Right, host);
    key(f, MenuInput::Down, host);
    CHECK_FALSE(f.lobby_on_rules);
    CHECK_FALSE(f.lobby_in_list);
    CHECK(f.lobby_button == kLobbyLeave);
    // Left in the list still goes back to the buttons, and the host's Enter on a free seat still
    // asks ADD A BOT?.
    key(f, MenuInput::Up, host);
    REQUIRE(f.lobby_on_rules);
    key(f, MenuInput::Left, host);
    key(f, MenuInput::Left, host);
    CHECK_FALSE(f.lobby_in_list);
    key(f, MenuInput::Up, host); // (from LEAVE: GAME RULES again)
    key(f, MenuInput::Left, host);
    key(f, MenuInput::Down, host);
    key(f, MenuInput::Down, host);
    REQUIRE(f.lobby_pilot == 3); // the free seat
    key(f, MenuInput::Select, host);
    CHECK(f.page == MpPage::BotFill);
}

TEST_CASE("A player lights the seats to look, and moves between them and GAME RULES") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    LobbyView player = view_of(false, false, false);
    player.taken = 0b111u;
    player.seats = 4;
    // Up from READY: the seats, on the last pilot's (a player's too now).
    REQUIRE(f.lobby_button == kLobbyReady);
    key(f, MenuInput::Up, player);
    CHECK(f.lobby_in_list);
    CHECK(f.lobby_pilot == 2);
    CHECK(lobby_hint(f, player).empty()); // nothing to do with a seat
    // Up and Down move; Enter does nothing, on a pilot or a free seat.
    key(f, MenuInput::Down, player);
    REQUIRE(f.lobby_pilot == 3);
    CHECK(key(f, MenuInput::Select, player) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    CHECK(f.lobby_in_list);
    key(f, MenuInput::Up, player);
    CHECK(key(f, MenuInput::Select, player) == MpAction::None);
    CHECK(f.lobby_in_list);
    // The frame's settling keeps a player's seat lit.
    mp_settle(f, player);
    CHECK(f.lobby_in_list);
    CHECK(f.lobby_pilot == 2);
    // Right to GAME RULES, Left back to the same seat.
    key(f, MenuInput::Right, player);
    CHECK(f.lobby_on_rules);
    CHECK(lobby_hint(f, player) == "Read game rules.");
    key(f, MenuInput::Left, player);
    CHECK(f.lobby_in_list);
    CHECK(f.lobby_pilot == 2);
    // A click on a seat lights it, the keys in the list; it opens nothing.
    mp_to_lobby(f);
    const MpBox seat = mp_lobby_pilot(1);
    CHECK(mp_point(f, mid_x(seat), mid_y(seat), true, 1, player, kW, kH) == MpAction::None);
    CHECK(f.lobby_pilot == 1);
    CHECK(f.lobby_in_list);
    CHECK(f.page == MpPage::Lobby);
    const MpBox free_seat = mp_lobby_pilot(3);
    mp_point(f, mid_x(free_seat), mid_y(free_seat), true, 1, player, kW, kH);
    CHECK(f.page == MpPage::Lobby); // no ADD A BOT? for a player
}

// --- Leaving the lobby asks first (#377; owner, 2026-12-17) ---

TEST_CASE("Esc, back and LEAVE in the lobby ask LEAVE THE GAME?, NO lit, and Esc again is NO") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    const LobbyView player = view_of(false, false, false);
    f.lobby_button = kLobbyHangar;
    // Esc (or the pad's back): the prompt, NO lit, the lobby's lit button kept for NO.
    CHECK(key(f, MenuInput::Back, player) == MpAction::None);
    REQUIRE(f.page == MpPage::LeaveAsk);
    CHECK(f.leave_button == 1);
    CHECK(screen_of(f.page) == MpScreen::LeaveAsk);
    // Enter on NO: back to the lobby, as it was.
    CHECK(key(f, MenuInput::Select, player) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    CHECK(f.lobby_button == kLobbyHangar);
    // Esc again while it's open is NO (owner).
    key(f, MenuInput::Back, player);
    REQUIRE(f.page == MpPage::LeaveAsk);
    CHECK(key(f, MenuInput::Back, player) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    // Left lights YES, Right NO; Up and Down do nothing; Enter on YES leaves.
    key(f, MenuInput::Back, player);
    key(f, MenuInput::Left, player);
    CHECK(f.leave_button == 0);
    key(f, MenuInput::Right, player);
    CHECK(f.leave_button == 1);
    key(f, MenuInput::Up, player);
    key(f, MenuInput::Down, player);
    CHECK(f.leave_button == 1);
    CHECK(f.page == MpPage::LeaveAsk);
    key(f, MenuInput::Left, player);
    CHECK(key(f, MenuInput::Select, player) == MpAction::Leave);
    // It opens on NO each time, however it was left.
    mp_to_lobby(f);
    key(f, MenuInput::Back, player);
    CHECK(f.leave_button == 1);
    key(f, MenuInput::Back, player);
    // The LEAVE button asks too (owner).
    f.lobby_button = kLobbyLeave;
    CHECK(key(f, MenuInput::Select, player) == MpAction::None);
    CHECK(f.page == MpPage::LeaveAsk);
    key(f, MenuInput::Back, player);
    CHECK(f.lobby_button == kLobbyLeave);
}

TEST_CASE("The host's Esc on GAME RULES asks too, and a KICK half-pressed is forgotten") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    LobbyView host = view_of(true, false, false);
    host.taken = 0b11u;
    host.pilot = 1;
    // KICK pressed once, then Esc: the prompt, and KICK asks again afterwards.
    f.lobby_button = kLobbyKick;
    REQUIRE(key(f, MenuInput::Select, host) == MpAction::None);
    REQUIRE(f.lobby_confirm == kLobbyKick);
    key(f, MenuInput::Back, host);
    CHECK(f.page == MpPage::LeaveAsk);
    CHECK(f.lobby_confirm == -1);
    key(f, MenuInput::Back, host);
    // On GAME RULES: Esc asks, and NO leaves the keys there.
    f.lobby_button = kLobbyLeave;
    key(f, MenuInput::Up, host);
    REQUIRE(f.lobby_on_rules);
    CHECK(key(f, MenuInput::Back, host) == MpAction::None);
    CHECK(f.page == MpPage::LeaveAsk);
    key(f, MenuInput::Select, host); // NO
    CHECK(f.page == MpPage::Lobby);
    CHECK(f.lobby_on_rules);
    // YES: the host's closes the game (the game does it, as before).
    key(f, MenuInput::Back, host);
    key(f, MenuInput::Left, host);
    CHECK(key(f, MenuInput::Select, host) == MpAction::Leave);
}

TEST_CASE("The leave prompt by mouse, its places, and a battle starting closes it") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    const LobbyView player = view_of(false, false, false);
    const LobbyView host = view_of(true, false, false);
    // The host's box is taller and wider (CLOSE THE GAME? and what it does); the buttons sit in it.
    const MpBox small = mp_leave_dialog(kW, kH, false);
    const MpBox big = mp_leave_dialog(kW, kH, true);
    CHECK(big.w > small.w);
    CHECK(big.h > small.h);
    for (const bool h : {false, true}) {
        const MpBox d = mp_leave_dialog(kW, kH, h);
        for (int b = 0; b < 2; ++b) {
            const MpBox button = mp_leave_button(kW, kH, h, b);
            CHECK(button.x >= d.x);
            CHECK(button.x + button.w <= d.x + d.w);
            CHECK(button.y + button.h <= d.y + d.h);
        }
    }
    key(f, MenuInput::Back, player);
    // Pointing lights an answer; a click on NO stays, on YES leaves.
    const MpBox yes = mp_leave_button(kW, kH, false, 0);
    const MpBox no = mp_leave_button(kW, kH, false, 1);
    CHECK(mp_point(f, mid_x(yes), mid_y(yes), false, 1, player, kW, kH) == MpAction::None);
    CHECK(f.leave_button == 0);
    CHECK(f.page == MpPage::LeaveAsk);
    CHECK(mp_point(f, mid_x(no), mid_y(no), true, 1, player, kW, kH) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    // A click elsewhere while it's open does nothing: the lobby's buttons under it don't answer.
    key(f, MenuInput::Back, host);
    const MpBox ready = mp_lobby_button(kLobbyReady);
    CHECK(mp_point(f, mid_x(ready), mid_y(ready), true, 1, host, kW, kH) == MpAction::None);
    CHECK(f.page == MpPage::LeaveAsk);
    // The countdown runs out (or START): it closes unanswered (owner), and nothing else changes.
    mp_battle_started(f);
    CHECK(f.page == MpPage::Lobby);
    f.page = MpPage::Rules;
    mp_battle_started(f); // any other page is left alone
    CHECK(f.page == MpPage::Rules);
}

TEST_CASE("The leave prompt as drawn: over the lobby, the host's own words") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    key(f, MenuInput::Back, view_of(false, false, false));
    Lobby l = open_lobby(LobbySettings{}, "KESTREL", PlaneId::P12E);
    const MpSample m = front_sample(f, &l, 0);
    CHECK(m.leave_button == 1);
    CHECK_FALSE(m.players.empty()); // the lobby under it
    CHECK(m.lobby_says.empty());    // no line under the buttons while it asks
    // The mock-ups: a player's and the host's.
    MpScreen s{};
    REQUIRE(parse_mp_screen("mp-leave", s));
    CHECK(s == MpScreen::LeaveAsk);
    const MpSample player = mp_sample_for(MpScreen::LeaveAsk);
    CHECK(player.you == 1);
    CHECK_FALSE(player.players[1].host);
    REQUIRE(parse_mp_screen("mp-leave-host", s));
    const MpSample hosting = mp_sample_for(s);
    CHECK(hosting.you == 0);
    CHECK(hosting.players[0].host);
    CHECK(hosting.leave_button == 1);
}

// --- The host's powers (#338 PR 7; design/multiplayer.md, The host's powers) ---

namespace {

// A lobby with the host (KESTREL) in seat 0 and OSPREY and WREN in seats 1 and 2.
Lobby three() {
    LobbySettings s;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P12E);
    lobby_join(l, 1, "OSPREY", PlaneId::P12E);
    lobby_join(l, 2, "WREN", PlaneId::P12E);
    return l;
}

} // namespace

TEST_CASE("The host lights a pilot from the buttons; KICK and BAN ask twice, never at you") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    const Lobby l = three();
    const auto view = [&] { return lobby_view_of(f, &l, 0, true); };
    CHECK(view().taken == 0b111u);
    CHECK_FALSE(lobby_button_open(kLobbyKick, view())); // nobody lit
    // Up from the buttons: the list, on the last pilot.
    key(f, MenuInput::Up, view());
    CHECK(f.lobby_in_list);
    CHECK(f.lobby_pilot == 2);
    key(f, MenuInput::Up, view());
    CHECK(f.lobby_pilot == 1);
    key(f, MenuInput::Up, view());
    CHECK(f.lobby_pilot == 0);                          // you can be lit...
    CHECK_FALSE(lobby_button_open(kLobbyKick, view())); // ...but not kicked
    CHECK(lobby_hint(f, view()) == "You: pick another pilot.");
    key(f, MenuInput::Down, view());
    CHECK(f.lobby_pilot == 1);
    CHECK(view().pilot_name == "OSPREY");
    // Enter: to the buttons, on KICK, the pilot still lit.
    key(f, MenuInput::Select, view());
    CHECK_FALSE(f.lobby_in_list);
    CHECK(f.lobby_button == kLobbyKick);
    CHECK(lobby_button_open(kLobbyBan, view()));
    CHECK_FALSE(lobby_button_open(kLobbySave, view())); // OSPREY's save isn't a new one
    LobbyView fresh = view();
    fresh.pilot_new_save = true;
    CHECK(lobby_button_open(kLobbySave, fresh)); // SAVE is for a new save alone (owner)
    // The first press asks; anything else and it asks again; the second press kicks.
    CHECK(key(f, MenuInput::Select, view()) == MpAction::None);
    CHECK(lobby_hint(f, view()) == "KICK OSPREY? PRESS AGAIN");
    key(f, MenuInput::Right, view());
    CHECK(f.lobby_button == kLobbyBan);
    CHECK(key(f, MenuInput::Select, view()) == MpAction::None);
    CHECK(lobby_hint(f, view()) == "BAN OSPREY? PRESS AGAIN");
    CHECK(key(f, MenuInput::Select, view()) == MpAction::Ban);
    key(f, MenuInput::Left, view());
    CHECK(f.lobby_button == kLobbyKick);
    CHECK(key(f, MenuInput::Select, view()) == MpAction::None);
    CHECK(key(f, MenuInput::Select, view()) == MpAction::Kick);
    // OSPREY gone: their seat stays lit, free now (#361 step 3: the host lights free seats too,
    // to fill them with bots), and KICK isn't left lit.
    Lobby gone = l;
    lobby_leave(gone, 1);
    mp_settle(f, lobby_view_of(f, &gone, 0, true));
    CHECK(f.lobby_pilot == 1);
    CHECK(lobby_view_of(f, &gone, 0, true).pilot == -1); // nobody to kick
    CHECK(f.lobby_button == kLobbyReady);
    // A player's Up reaches the list too, to look (#378, owner 2026-12-17): no KICK for them.
    MpFront p = at_menu();
    mp_to_lobby(p);
    key(p, MenuInput::Up, lobby_view_of(p, &l, 1, false));
    CHECK(p.lobby_in_list);
    CHECK(key(p, MenuInput::Select, lobby_view_of(p, &l, 1, false)) == MpAction::None);
    CHECK(p.lobby_in_list);
}

TEST_CASE("A click on a pilot lights them; SAVE opens the saves and CANCEL comes back") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    const Lobby l = three();
    const auto view = [&] {
        LobbyView v = lobby_view_of(f, &l, 0, true);
        v.pilot_new_save = true; // WREN came in on a new save
        return v;
    };
    const MpBox wren = mp_lobby_pilot(2); // the third row drawn
    CHECK(mp_point(f, mid_x(wren), mid_y(wren), true, 1, view(), kW, kH) == MpAction::None);
    CHECK(f.lobby_pilot == 2);
    const MpBox save = mp_lobby_button(kLobbySave);
    CHECK(mp_point(f, mid_x(save), mid_y(save), true, 1, view(), kW, kH) == MpAction::SaveList);
    // The game fills the list: OSPREY's greyed (in the game).
    f.page = MpPage::GiveSave;
    f.picks = {{"OSPREY", "10.0.0.3", "12-12", true}, {"WREN", "203.0.113.9", "12-11", false}};
    f.pick_saves = {4, 7};
    f.pick_row = -1;
    key(f, MenuInput::Down, view());
    CHECK(f.pick_row == 1); // past the greyed
    key(f, MenuInput::Up, view());
    CHECK(f.pick_row == 1); // nothing open above
    key(f, MenuInput::Down, view());
    CHECK(f.pick_row == 2); // CANCEL
    CHECK(key(f, MenuInput::Select, view()) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    f.page = MpPage::GiveSave;
    f.pick_row = 1;
    CHECK(key(f, MenuInput::Select, view()) == MpAction::GiveSave);
    CHECK(f.page == MpPage::Lobby);
    // The mouse: a click lights, a double click gives.
    f.page = MpPage::GiveSave;
    f.pick_row = 2;
    const MpBox row = mp_pick_row(kW, kH, 1);
    CHECK(mp_point(f, mid_x(row), mid_y(row), true, 1, view(), kW, kH) == MpAction::None);
    CHECK(f.pick_row == 1);
    CHECK(mp_point(f, mid_x(row), mid_y(row), true, 2, view(), kW, kH) == MpAction::GiveSave);
}

TEST_CASE("The IP list: the mode's entries, REMOVE lifts one, ADD IP takes only an IP") {
    MpFront f = at_menu();
    host_game(f);
    f.lists.bans = {{"203.0.113.7", "BADGER", std::nullopt}, {"192.0.2.66", "", std::nullopt}};
    f.lists.allowed = {{"10.0.0.5", "OSPREY", std::nullopt}};
    while (f.host_row != kHostIpList) {
        key(f, MenuInput::Down);
    }
    CHECK(key(f, MenuInput::Select) == MpAction::IpList); // the game fills the pilots known
    REQUIRE(f.page == MpPage::IpList);
    CHECK(f.ip_button == -1);
    CHECK(front_sample(f, nullptr, 0).ip_rows.size() == 2); // the bans: blacklist mode
    CHECK(front_sample(f, nullptr, 0).ip_rows[0].note == "BANNED");
    key(f, MenuInput::Down);
    CHECK(f.ip_row == 1);
    key(f, MenuInput::Select); // to its REMOVE
    CHECK(f.ip_button == kIpRemove);
    CHECK(key(f, MenuInput::Select) == MpAction::HostSaved);
    REQUIRE(f.lists.bans.size() == 1);
    CHECK(f.lists.bans[0].pilot == "BADGER");
    CHECK(f.ip_row == 0);
    // ADD IP: OK only for an IP.
    key(f, MenuInput::Right);
    CHECK(f.ip_button == kIpAdd);
    key(f, MenuInput::Select);
    REQUIRE(f.page == MpPage::IpAdd);
    CHECK(mp_typing(f));
    mp_type(f, "203.0.113");
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::IpAdd);
    mp_type(f, ".40");
    CHECK(key(f, MenuInput::Select) == MpAction::HostSaved);
    CHECK(f.page == MpPage::IpList);
    REQUIRE(f.lists.bans.size() == 2);
    CHECK(f.lists.bans[1].ip == "203.0.113.40");
    CHECK_FALSE(f.lists.bans[1].key);
    // Removing every entry: REMOVE greys, and the keys go to ADD IP.
    f.lists.bans.clear();
    key(f, MenuInput::Up);
    CHECK(f.ip_button != kIpRemove);
    key(f, MenuInput::Left);
    CHECK(f.ip_button != kIpRemove);
    // BACK (or Esc): Host setup, on the IP LIST row.
    CHECK(key(f, MenuInput::Back) == MpAction::None);
    CHECK(f.page == MpPage::Host);
    CHECK(f.host_row == kHostIpList);
}

TEST_CASE("ADD PILOT: a ban takes their key and IP, the whitelist their IP; the listed greyed") {
    MpFront f = at_menu();
    f.page = MpPage::IpList;
    PublicKey wren{};
    wren.fill(4);
    PublicKey badger{};
    badger.fill(9);
    f.known = {{"203.0.113.7", "BADGER", badger}, {"203.0.113.9", "WREN", wren}};
    f.lists.bans = {{"203.0.113.7", "BADGER", badger}};
    f.ip_button = kIpPilot;
    key(f, MenuInput::Select);
    REQUIRE(f.page == MpPage::IpPilots);
    REQUIRE(f.picks.size() == 2);
    CHECK(f.picks[0].off); // banned already
    CHECK(f.pick_row == 1);
    CHECK(key(f, MenuInput::Select) == MpAction::HostSaved);
    CHECK(f.page == MpPage::IpList);
    REQUIRE(f.lists.bans.size() == 2);
    CHECK(f.lists.bans[1].key == wren);
    // In whitelist mode, their IP only.
    f.settings.whitelist = true;
    f.ip_button = kIpPilot;
    key(f, MenuInput::Select);
    REQUIRE(f.page == MpPage::IpPilots);
    CHECK(f.pick_row == 0);
    CHECK(key(f, MenuInput::Select) == MpAction::HostSaved);
    REQUIRE(f.lists.allowed.size() == 1);
    CHECK(f.lists.allowed[0].ip == "203.0.113.7");
    CHECK_FALSE(f.lists.allowed[0].key);
}

TEST_CASE("PLAYERS over the battle: KICK and BAN on the lit pilot, twice; BACK to the menu") {
    MpFront f = at_menu();
    const Lobby l = three();
    f.page = MpPage::Players;
    f.players_seat = 1;
    const auto view = [&] { return lobby_view_of(f, &l, 0, true); };
    CHECK(view().pilot == 1);
    key(f, MenuInput::Down, view());
    CHECK(f.players_seat == 2);
    key(f, MenuInput::Down, view()); // past the last: the buttons
    CHECK(f.players_button == kPlayersKick);
    CHECK(key(f, MenuInput::Select, view()) == MpAction::None);
    MpSample m = mp_sample();
    players_onto(m, f, view());
    CHECK(m.scores.size() == 3); // BADGER (seat 3) isn't in this game: not drawn, not clicked
    CHECK(m.players_row == 2);
    CHECK(m.players_says == "KICK WREN? PRESS AGAIN");
    CHECK(key(f, MenuInput::Select, view()) == MpAction::Kick);
    // You: KICK and BAN greyed, BACK only.
    key(f, MenuInput::Up, view());
    key(f, MenuInput::Up, view());
    key(f, MenuInput::Up, view());
    CHECK(f.players_seat == 0);
    key(f, MenuInput::Select, view());
    CHECK(f.players_button == kPlayersBack);
    key(f, MenuInput::Left, view());
    CHECK(f.players_button == kPlayersBack);
    CHECK(key(f, MenuInput::Select, view()) == MpAction::PlayersBack);
    CHECK(key(f, MenuInput::Back, view()) == MpAction::PlayersBack);
    // The mouse: a click lights a pilot, then BAN asks and bans.
    const MpBox osprey = mp_players_row(kW, 3, 1);
    mp_point(f, mid_x(osprey), mid_y(osprey), true, 1, view(), kW, kH);
    CHECK(f.players_seat == 1);
    const MpBox ban = mp_players_button(kW, 3, kPlayersBan);
    CHECK(mp_point(f, mid_x(ban), mid_y(ban), true, 1, view(), kW, kH) == MpAction::None);
    CHECK(mp_point(f, mid_x(ban), mid_y(ban), true, 1, view(), kW, kH) == MpAction::Ban);
}

TEST_CASE("A click on IP LIST's name opens the list; on its value, the mode switches") {
    MpFront f = at_menu();
    host_game(f);
    const MpBox ip = mp_host_row(kHostIpList);
    CHECK(mp_point(f, ip.x + 8.0f, mid_y(ip), true, 1, {}, kW, kH) == MpAction::IpList);
    CHECK(f.page == MpPage::IpList);
    key(f, MenuInput::Back);
    REQUIRE(f.page == MpPage::Host);
    CHECK(f.host_row == kHostIpList);
    CHECK(mp_point(f, ip.x + ip.w - 8.0f, mid_y(ip), true, 1, {}, kW, kH) == MpAction::HostSaved);
    CHECK(f.settings.whitelist);
    CHECK(f.page == MpPage::Host);
}

TEST_CASE("Back in the lobby after a battle, nobody is lit and the keys are on the buttons") {
    MpFront f = at_menu();
    f.lobby_pilot = 2;
    f.lobby_in_list = true;
    f.lobby_confirm = kLobbyKick;
    mp_to_lobby(f);
    CHECK(f.lobby_pilot == -1);
    CHECK_FALSE(f.lobby_in_list);
    CHECK(f.lobby_confirm == -1);
    // SAVE's list closes when its pilot goes.
    const Lobby l = three();
    f.lobby_pilot = 2;
    f.page = MpPage::GiveSave;
    Lobby gone = l;
    lobby_leave(gone, 2);
    mp_settle(f, lobby_view_of(f, &gone, 0, true));
    CHECK(f.page == MpPage::Lobby);
}

TEST_CASE("The lobby's GAME RULES: Up from the right-hand buttons, the host's to change") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    LobbyView host = view_of(true, false, false);
    host.taken = 0b11u; // the host and one player
    // Up from READY, HANGAR or START goes to the pilot list, as before.
    f.lobby_button = kLobbyStart;
    key(f, MenuInput::Up, host);
    CHECK(f.lobby_in_list);
    CHECK_FALSE(f.lobby_on_rules);
    key(f, MenuInput::Back, host); // back to the buttons
    REQUIRE_FALSE(f.lobby_in_list);
    CHECK(lobby_hint(f, host) != "Modify game rules.");
    // Up from LEAVE (or KICK, BAN, SAVE): GAME RULES (owner, 2026-12-15); Down goes back.
    f.lobby_button = kLobbyLeave;
    key(f, MenuInput::Up, host);
    CHECK(f.lobby_on_rules);
    CHECK(lobby_hint(f, host) == "Modify game rules."); // (owner)
    key(f, MenuInput::Down, host);
    CHECK_FALSE(f.lobby_on_rules);
    CHECK(f.lobby_button == kLobbyLeave);
    key(f, MenuInput::Up, host);
    REQUIRE(f.lobby_on_rules);
    CHECK(key(f, MenuInput::Select, host) == MpAction::None); // the page opens
    REQUIRE(f.page == MpPage::Rules);
    CHECK(screen_of(f.page) == MpScreen::Rules);
    // The host steps a rule: their Host setup's rules change, for the game to send to the lobby.
    const GameRules before = f.settings.rules;
    MpAction did = MpAction::None;
    for (int i = 0; i < 40 && did != MpAction::RulesChanged; ++i) {
        did = key(f, MenuInput::Right, host); // the first rule that steps (past the ticks)
        if (did != MpAction::RulesChanged) {
            key(f, MenuInput::Down, host);
        }
    }
    CHECK(did == MpAction::RulesChanged);
    CHECK_FALSE(f.settings.rules == before);
    CHECK(key(f, MenuInput::Back, host) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    CHECK(f.lobby_on_rules); // still lit, back on the lobby
}

TEST_CASE("A player reads the host's GAME RULES; a change of them says so until they're Ready") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    LobbyView player = view_of(false, false, false);
    player.rules.waves = WaveScaling::Double; // the host's
    // The mouse: GAME RULES in the settings panel.
    const MpBox box = mp_lobby_rules(kW);
    mp_point(f, mid_x(box), mid_y(box), false, 0, player, kW, kH);
    CHECK(f.lobby_on_rules);
    mp_point(f, mid_x(box), mid_y(box), true, 1, player, kW, kH);
    REQUIRE(f.page == MpPage::Rules);
    const GameRules mine = f.settings.rules;
    for (int i = 0; i < 30; ++i) {
        CHECK(key(f, MenuInput::Right, player) == MpAction::None); // read only
        key(f, MenuInput::Down, player);
    }
    CHECK(f.settings.rules == mine);
    CHECK(lobby_hint(f, player) == "Read game rules.");
    const RulesPage was = f.rules_page;
    f.rules_page.top = 0;
    mp_wheel(f, 3, player); // the wheel scrolls it
    CHECK(f.rules_page.top == 3);
    CHECK(f.rules_page.lit == was.lit);
    key(f, MenuInput::Back, player);
    REQUIRE(f.page == MpPage::Lobby);
    // The host changed the rules: a player whose Ready it cancelled is told (owner).
    f.lobby_on_rules = false;
    GameRules host_rules = player.rules;
    mp_lobby_seen(f, host_rules, false);
    host_rules.sos = SosRule::Disabled;
    mp_lobby_seen(f, host_rules, false); // not Ready: no notice
    CHECK_FALSE(f.rules_changed);
    mp_lobby_seen(f, host_rules, true);
    host_rules.sos = SosRule::Unlimited;
    mp_lobby_seen(f, host_rules, false); // the change that cancelled it
    REQUIRE(f.rules_changed);
    CHECK(lobby_hint(f, player) == "RULES CHANGED - READY CANCELED");
    f.lobby_button = kLobbyReady;
    CHECK(key(f, MenuInput::Select, player) == MpAction::Ready);
    CHECK_FALSE(f.rules_changed);
}

TEST_CASE("Host game's co-op saves: a new one named and made, a save played, BACK to the menu") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuHost;
    REQUIRE(key(f, MenuInput::Select) == MpAction::CoopSaves);
    // The game fills the list (design/coop_saves.md): one save, as Host game reads them.
    std::vector<SlotInfo> saves(1);
    saves[0].name = "THURSDAY CREW";
    saves[0].version = "0.1.1";
    saves[0].pilots = 3;
    saves[0].best_wave = 12;
    f.coop = open_slot_list(saves, "0.1.1");
    f.coop.new_base = "Co-op";
    f.coop.coop = true;
    CHECK(screen_of(f.page) == MpScreen::CoopSaves);
    CHECK(front_sample(f, nullptr, 0).coop.slots.size() == 1);
    // Up from none lit: + NEW SAVE; Enter names it "Co-op 1" (owner), typed over.
    key(f, MenuInput::Up);
    REQUIRE(slot_on_new(f.coop));
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    REQUIRE(mp_typing(f));
    CHECK(f.coop.text == "Co-op 1");
    mp_backspace(f);
    mp_type(f, "9");
    CHECK(f.coop.text == "Co-op 9");
    CHECK(key(f, MenuInput::Select) == MpAction::CoopSave); // the game makes it, then hosts it
    CHECK(f.coop_do.what == SlotDo::Create);
    CHECK(f.coop_do.name == "Co-op 9");
    // A save lit and played: the game opens it, then Host setup.
    f.coop.mode = SlotMode::Browse;
    f.coop.row = 0;
    f.coop.button = kSlotPlay;
    CHECK(key(f, MenuInput::Select) == MpAction::CoopSave);
    CHECK(f.coop_do.what == SlotDo::Play);
    CHECK(f.coop_do.name == "THURSDAY CREW");
    mp_to_host(f);
    CHECK(f.page == MpPage::Host);
    CHECK(key(f, MenuInput::Back) == MpAction::CoopSaves); // Host setup's Esc: the list again
    CHECK(f.page == MpPage::CoopSaves);
    CHECK(key(f, MenuInput::Back) == MpAction::None); // the list's Esc: the menu
    CHECK(f.page == MpPage::Menu);
}

TEST_CASE("Once a co-op save has flown, only the runway's rules are the host's to change (#481)") {
    MpFront f = at_menu();
    mp_to_lobby(f);
    LobbyView host = view_of(true, false, false);
    f.lobby_button = kLobbyLeave;
    key(f, MenuInput::Up, host);
    REQUIRE(f.lobby_on_rules);
    CHECK(lobby_hint(f, host) == "Modify game rules.");
    host.rules_locked = true; // its first battle has flown
    CHECK(lobby_hint(f, host) == "Modify Runway Usage.");
    key(f, MenuInput::Select, host);
    REQUIRE(f.page == MpPage::Rules);
    int changes = 0;
    for (int i = 0; i < 40; ++i) { // round the page once and more
        if (key(f, MenuInput::Right, host) == MpAction::RulesChanged) {
            ++changes;
            CHECK(with_runway(host.rules, f.settings.rules) == f.settings.rules);
            CHECK_FALSE(f.settings.rules == host.rules);
        }
        key(f, MenuInput::Down, host);
    }
    CHECK(changes >= 3); // Runway Usage, Return Window and Runway Cooldown
    // The mouse: a click on every line shown changes only the runway's too.
    f.page = MpPage::Lobby;
    f.lobby_on_rules = true;
    key(f, MenuInput::Select, host); // opens on Runway Usage, its sub-rows shown
    REQUIRE(f.page == MpPage::Rules);
    int clicked = 0;
    for (float y = kRulesListY; y < kRulesListY + static_cast<float>(f.rules_area); y += 4.0f) {
        if (mp_point(f, rules_list_x(kW) + 20.0f, y, true, 1, host, kW, kH) ==
            MpAction::RulesChanged) {
            ++clicked;
            CHECK(with_runway(host.rules, f.settings.rules) == f.settings.rules);
        }
    }
    CHECK(clicked >= 3);
    CHECK(f.page == MpPage::Rules);
    LobbyView player = view_of(false, false, false); // a player's page still only reads
    player.rules_locked = true;
    CHECK(lobby_hint(f, player) == "Read game rules.");
    f.page = MpPage::Lobby;
    f.lobby_on_rules = true;
    key(f, MenuInput::Select, player);
    REQUIRE(f.page == MpPage::Rules);
    for (int i = 0; i < 40; ++i) {
        CHECK(key(f, MenuInput::Right, player) == MpAction::None);
        key(f, MenuInput::Down, player);
    }
    // The page as drawn: read-only, no warning; before the lock, the yellow warning for the host.
    Lobby l = open_lobby(LobbySettings{}, "KESTREL", PlaneId::P12E);
    f.rules_locked = true;
    MpSample m = front_sample(f, &l, 0);
    CHECK(m.rules_read_only);
    CHECK_FALSE(m.rules_fixed_later);
    CHECK(m.rules_host_locked); // only the runway's change; BACK says so
    m = front_sample(f, &l, 2);
    CHECK_FALSE(m.rules_host_locked); // a player's BACK still says the host sets them
    f.rules_locked = false;
    m = front_sample(f, &l, 0);
    CHECK_FALSE(m.rules_read_only);
    CHECK(m.rules_fixed_later);
    CHECK_FALSE(m.rules_host_locked);
    m = front_sample(f, &l, 2); // a player: read only, never warned
    CHECK(m.rules_read_only);
    CHECK_FALSE(m.rules_fixed_later);
    CHECK_FALSE(m.rules_host_locked);
}

TEST_CASE("The co-op saves' mouse: as the slot list's, then Host setup's BACK to it again") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuHost;
    REQUIRE(key(f, MenuInput::Select) == MpAction::CoopSaves);
    std::vector<SlotInfo> saves(3);
    saves[0].name = "THURSDAY CREW";
    saves[0].version = "0.1.1";
    saves[0].saved = "2026-12-14 20:00";
    saves[1].name = "OLD CREW";
    saves[1].version = "0.1.0"; // an older version's: warned, backed up
    saves[1].saved = "2026-12-13 20:00";
    saves[2].name = "NEW CREW";
    saves[2].version = "0.2.0"; // a newer version's: can't be opened
    saves[2].saved = "2026-12-12 20:00";
    f.coop = open_slot_list(saves, "0.1.1");
    f.coop.coop = true;
    const SlotLayout s = slot_layout(kW, kH);
    const auto row_y = [&](int row) {
        return s.list_y + (static_cast<float>(row) + 0.5f) * s.row_h;
    };
    const auto button_x = [&](int b) {
        return s.button_x0 + static_cast<float>(b) * (s.button_w + s.button_gap) + 4.0f;
    };
    const float buttons_y = s.buttons_y + 4.0f;
    // Pointing lights a button only; a click lights a save, a second click on it plays it.
    CHECK(mp_point(f, 240.0f, row_y(0), false, 0, {}, kW, kH) == MpAction::None);
    CHECK(slot_lit(f.coop) == nullptr);
    CHECK(mp_point(f, 240.0f, row_y(0), true, 1, {}, kW, kH) == MpAction::None);
    REQUIRE(slot_lit(f.coop) != nullptr);
    CHECK(slot_lit(f.coop)->name == "THURSDAY CREW");
    CHECK(mp_point(f, 240.0f, row_y(0), true, 2, {}, kW, kH) == MpAction::CoopSave);
    CHECK(f.coop_do.what == SlotDo::Play);
    CHECK(f.coop_do.name == "THURSDAY CREW");
    CHECK_FALSE(f.coop_do.backup);
    // An older save warns; its first choice, clicked, plays it backed up.
    mp_point(f, 240.0f, row_y(1), true, 1, {}, kW, kH);
    REQUIRE(slot_lit(f.coop)->name == "OLD CREW");
    CHECK(mp_point(f, button_x(kSlotPlay), buttons_y, true, 1, {}, kW, kH) == MpAction::None);
    REQUIRE(f.coop.mode == SlotMode::WarnOlder);
    CHECK(mp_point(f, s.choice_x0 + 4.0f, s.choice_y + 4.0f, true, 1, {}, kW, kH) ==
          MpAction::CoopSave);
    CHECK(f.coop_do.what == SlotDo::Play);
    CHECK(f.coop_do.backup);
    // A newer one can't be opened: a click anywhere closes the notice.
    f.coop.mode = SlotMode::Browse;
    mp_point(f, 240.0f, row_y(2), true, 1, {}, kW, kH);
    REQUIRE(slot_lit(f.coop)->name == "NEW CREW");
    mp_point(f, button_x(kSlotPlay), buttons_y, true, 1, {}, kW, kH);
    REQUIRE(f.coop.mode == SlotMode::Blocked);
    CHECK(mp_point(f, 10.0f, 10.0f, true, 1, {}, kW, kH) == MpAction::None);
    CHECK(f.coop.mode == SlotMode::Browse);
    // DELETE asks first; its first choice, clicked, deletes; the second keeps it.
    mp_point(f, 240.0f, row_y(0), true, 1, {}, kW, kH);
    CHECK(mp_point(f, button_x(kSlotDelete), buttons_y, true, 1, {}, kW, kH) == MpAction::None);
    REQUIRE(f.coop.mode == SlotMode::ConfirmDelete);
    CHECK(mp_point(f, s.choice_x1 + 4.0f, s.choice_y + 4.0f, true, 1, {}, kW, kH) ==
          MpAction::None);
    CHECK(f.coop.mode == SlotMode::Browse);
    mp_point(f, button_x(kSlotDelete), buttons_y, true, 1, {}, kW, kH);
    REQUIRE(f.coop.mode == SlotMode::ConfirmDelete);
    CHECK(mp_point(f, s.choice_x0 + 4.0f, s.choice_y + 4.0f, true, 1, {}, kW, kH) ==
          MpAction::CoopSave);
    CHECK(f.coop_do.what == SlotDo::Delete);
    CHECK(f.coop_do.name == "THURSDAY CREW");
    // BACK clicked: the menu. Then Host setup's BACK clicked: the list, read again.
    CHECK(mp_point(f, button_x(kSlotBack), buttons_y, true, 1, {}, kW, kH) == MpAction::None);
    CHECK(f.page == MpPage::Menu);
    host_game(f);
    const MpBox back = mp_host_row(kHostBack);
    CHECK(mp_point(f, mid_x(back), mid_y(back), true, 1, {}, kW, kH) == MpAction::CoopSaves);
    CHECK(f.page == MpPage::CoopSaves);
}

TEST_CASE("Paste adds at the end, or replaces a highlighted box; copy takes all of it (#456)") {
    MpFront f = at_menu();
    f.page = MpPage::Join;
    f.join_focus = JoinFocus::Address;
    f.join_typed = false;
    f.address.text = "192.168.0.20";
    CHECK(mp_copy(f) == "192.168.0.20");
    CHECK_FALSE(mp_selected(f));
    CHECK(mp_paste(f, ":47815\n") == MpAction::None);
    CHECK(f.address.text == "192.168.0.20:47815"); // no highlight: on the end
    CHECK(f.join_typed);

    mp_select_all(f);
    CHECK(mp_selected(f));
    CHECK(front_sample(f, nullptr, 0).selected);
    mp_paste(f, " \n\n"); // nothing in it: the box and its highlight stay
    mp_paste(f, "@@@");
    CHECK(f.address.text == "192.168.0.20:47815");
    CHECK(mp_selected(f));
    mp_paste(f, "  203.0.113.7:47816 \r\nsecond line");
    CHECK(f.address.text == "203.0.113.7:47816");
    CHECK_FALSE(mp_selected(f));
    mp_select_all(f);
    mp_type(f, "h"); // a key typed replaces it too
    CHECK(f.address.text == "h");
    mp_select_all(f);
    mp_backspace(f);
    CHECK(f.address.text.empty());
    CHECK_FALSE(mp_selected(f));
    mp_select_all(f);
    CHECK_FALSE(mp_selected(f)); // nothing to highlight
    CHECK(mp_copy(f).empty());

    // On the server list, nothing is typed into: no copy, no paste.
    f.address.text = "wren.example";
    f.join_focus = JoinFocus::List;
    CHECK(mp_copy(f).empty());
    mp_select_all(f);
    CHECK_FALSE(mp_selected(f));
    mp_paste(f, "x");
    CHECK(f.address.text == "wren.example");
}

TEST_CASE("Another key, Tab, a click or another box drops the highlight (#456)") {
    MpFront f = at_menu();
    f.page = MpPage::ServerEdit;
    f.server_row = kServerName;
    f.server_name.text = "THURSDAY CREW";
    f.server_address.text = "203.0.113.7";
    mp_select_all(f);
    REQUIRE(mp_selected(f));
    mp_tab(f); // to the address
    CHECK_FALSE(mp_selected(f));
    mp_type(f, ":1");
    CHECK(f.server_address.text == "203.0.113.7:1"); // added, not replaced
    mp_select_all(f);
    f.server_row = kServerName; // however the box changes
    CHECK_FALSE(mp_selected(f));
    mp_select_all(f);
    key(f, MenuInput::Down);
    key(f, MenuInput::Up);
    CHECK(f.server_row == kServerName);
    CHECK_FALSE(mp_selected(f)); // back on it: gone for good
    mp_select_all(f);
    mp_point(f, 0.0f, 0.0f, false, 0, {}, kW, kH);
    CHECK(mp_selected(f)); // pointing doesn't
    mp_point(f, 0.0f, 0.0f, true, 1, {}, kW, kH);
    CHECK_FALSE(mp_selected(f)); // a click does
    mp_select_all(f);
    mp_deselect(f); // Home, End and the Page keys
    CHECK_FALSE(mp_selected(f));
}

TEST_CASE("The mouse moving Host setup to another row drops the highlight for good (#456)") {
    MpFront f = at_menu();
    f.page = MpPage::Host;
    f.host_row = kHostPassword;
    f.settings.password = "hawk";
    f.settings.port = 47815;
    mp_select_all(f);
    const MpBox own = mp_host_row(kHostPassword);
    const MpBox port = mp_host_row(kHostPort);
    mp_point(f, mid_x(own), mid_y(own), false, 0, {}, kW, kH);
    CHECK(mp_selected(f)); // over its own row, it stays
    mp_point(f, mid_x(port), mid_y(port), false, 0, {}, kW, kH);
    REQUIRE(f.host_row == kHostPort);
    CHECK_FALSE(mp_selected(f));
    mp_point(f, mid_x(own), mid_y(own), false, 0, {}, kW, kH);
    REQUIRE(f.host_row == kHostPassword);
    CHECK_FALSE(mp_selected(f)); // back again: still gone
    mp_backspace(f);
    CHECK(f.settings.password == "haw"); // one star, not all of it
}

TEST_CASE("A password is pasted in, never copied out (#456, owner)") {
    MpFront f = at_menu();
    f.page = MpPage::Password;
    mp_paste(f, " hawk \n");
    CHECK(f.password.text == "hawk");
    CHECK(mp_copy(f).empty());
    mp_select_all(f);
    CHECK(mp_selected(f)); // it can still be replaced whole
    CHECK(mp_copy(f).empty());
    mp_paste(f, "osprey");
    CHECK(f.password.text == "osprey");

    // Host setup's too, and its changes are kept as typed ones are.
    f.page = MpPage::Host;
    f.host_row = kHostPassword;
    f.settings.password = "old";
    mp_select_all(f);
    CHECK(mp_paste(f, "new") == MpAction::HostSaved);
    CHECK(f.settings.password == "new");
    CHECK(mp_copy(f).empty());
    mp_select_all(f);
    CHECK(mp_backspace(f) == MpAction::HostSaved);
    CHECK(f.settings.password.empty());
    CHECK(mp_paste(f, "  ") == MpAction::None);
}

TEST_CASE("The port takes a paste of digits only, or none of it (#456)") {
    MpFront f = at_menu();
    f.page = MpPage::Host;
    f.host_row = kHostPort;
    f.settings.port = 47815;
    CHECK(mp_copy(f) == "47815");
    mp_select_all(f);
    CHECK(mp_paste(f, "203.0.113.7:5000") == MpAction::None); // an address, not a port
    CHECK(f.settings.port == 47815);
    CHECK(mp_selected(f));
    CHECK(mp_paste(f, "5000\n") == MpAction::HostSaved);
    CHECK(f.settings.port == 5000);
    mp_select_all(f);
    CHECK(mp_backspace(f) == MpAction::HostSaved);
    CHECK(f.settings.port == 0);
    CHECK(mp_copy(f).empty()); // an empty box, not "0"
}

TEST_CASE(
    "The other boxes copy and paste as well: pilot name, ADD IP, a co-op save's name (#456)") {
    MpFront f = at_menu();
    f.page = MpPage::Name;
    f.name.text = "KESTREL";
    mp_select_all(f);
    mp_paste(f, "Red Leader");
    CHECK(f.name.text == "Red Leader");
    CHECK(mp_copy(f) == "Red Leader");
    f.page = MpPage::IpAdd;
    f.ip_typed.text.clear();
    mp_paste(f, "198.51.100.20");
    CHECK(mp_copy(f) == "198.51.100.20");

    f.page = MpPage::CoopSaves;
    CHECK(mp_copy(f).empty()); // the list: no name being typed
    slot_begin_new(f.coop);
    mp_select_all(f);
    CHECK(mp_selected(f));
    CHECK(mp_copy(f) == f.coop.text);
    mp_paste(f, "THURSDAY CREW");
    CHECK(f.coop.text == "THURSDAY CREW");
    CHECK_FALSE(mp_selected(f));
    mp_select_all(f);
    mp_tab(f); // Tab drops it here too
    CHECK_FALSE(mp_selected(f));
    mp_select_all(f);
    mp_backspace(f);
    CHECK(f.coop.text.empty());
}
