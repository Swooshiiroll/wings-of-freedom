#include <string>
#include <vector>

#include "core/mp_front.hpp"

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

std::vector<LanGame> games() {
    return {
        {"OSPREY", MpMode::CoopEscalation, 3, 8, "0.1.1", false, "192.168.1.20"},
        {"WREN", MpMode::CoopEscalation, 2, 4, "0.1.2", false, "192.168.1.21"},
        {"HARRIER", MpMode::CoopEscalation, 6, 8, "0.1.1", true, "192.168.1.22:47900"},
    };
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
    CHECK(key(f, MenuInput::Select) == MpAction::Refresh); // the LAN list starts looking
    CHECK(f.page == MpPage::Join);
    key(f, MenuInput::Back);
    f.menu_row = kMpMenuHost;
    key(f, MenuInput::Select);
    CHECK(f.page == MpPage::Host);
}

TEST_CASE("Host setup steps its settings, skips the host's powers until they come, and opens") {
    MpFront f = at_menu();
    key(f, MenuInput::Select);
    REQUIRE(f.page == MpPage::Host);
    CHECK(f.host_row == kHostEnemy);
    CHECK(f.settings.enemy == Nation::Germany);
    CHECK(key(f, MenuInput::Right) == MpAction::HostSaved);
    CHECK(f.settings.enemy == Nation::UK);
    CHECK(key(f, MenuInput::Right) == MpAction::HostSaved);
    CHECK(f.settings.enemy == Nation::US); // round the three
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostPlayers);
    CHECK(key(f, MenuInput::Right) == MpAction::None); // 8 is the most
    for (int i = 0; i < 10; ++i) {
        key(f, MenuInput::Left);
    }
    CHECK(f.settings.max_players == 1);
    key(f, MenuInput::Down);
    CHECK(key(f, MenuInput::Select) == MpAction::HostSaved); // Enter steps it too
    CHECK_FALSE(f.settings.friendly_fire);
    // Down to the password: typed, as stars on the screen.
    while (f.host_row != kHostPassword) {
        key(f, MenuInput::Down);
    }
    CHECK(mp_typing(f));
    CHECK(mp_type(f, "hawk") == MpAction::HostSaved);
    CHECK(f.settings.password == "hawk");
    CHECK(mp_backspace(f) == MpAction::HostSaved);
    CHECK(f.settings.password == "haw");
    // The IP list and the ping limit are skipped (PR 7): Down goes to the port.
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostPort);
    CHECK_FALSE(host_row_open(f, kHostIpList));
    CHECK_FALSE(host_row_open(f, kHostPingLimit));
    key(f, MenuInput::Up);
    CHECK(f.host_row == kHostPassword);
    key(f, MenuInput::Down);
    // The port: typed digits, or stepped.
    while (f.settings.port > 0) {
        mp_backspace(f);
    }
    CHECK_FALSE(host_row_open(f, kHostOpen)); // no port, no lobby
    mp_type(f, "479x00");
    CHECK(f.settings.port == 47900);
    mp_type(f, "9");
    CHECK(f.settings.port == 47900); // past 65535
    key(f, MenuInput::Right);
    CHECK(f.settings.port == 47901);
    // OPEN LOBBY and BACK, side by side.
    key(f, MenuInput::Down);
    CHECK(f.host_row == kHostOpen);
    CHECK_FALSE(mp_typing(f));
    key(f, MenuInput::Right);
    CHECK(f.host_row == kHostBack);
    key(f, MenuInput::Left);
    CHECK(key(f, MenuInput::Select) == MpAction::OpenLobby);
    CHECK(key(f, MenuInput::Back) == MpAction::None);
    CHECK(f.page == MpPage::Menu);
}

TEST_CASE("Join lists this version's games to join, and greys the others") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    mp_found(f, games());
    CHECK(f.join_focus == JoinFocus::List);
    CHECK(f.join_row == 0);
    CHECK_FALSE(join_row_open(f, 1)); // v0.1.2
    key(f, MenuInput::Down);
    CHECK(f.join_row == 2); // past it
    // The list again, in another order: the lit game stays lit.
    std::vector<LanGame> again = games();
    std::swap(again[0], again[2]);
    mp_found(f, again);
    CHECK(f.join_row == 0);
    CHECK(f.lan[0].host == "HARRIER");
    mp_found(f, games());
    // An open game joins at once.
    f.join_row = 0;
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.page == MpPage::Joining);
    CHECK(f.joining == "192.168.1.20");
    CHECK(f.joining_host == "OSPREY");
    CHECK(key(f, MenuInput::Back) == MpAction::CancelJoin);
    CHECK(f.page == MpPage::Join);
    // One with a password asks for it first.
    f.join_row = 2;
    CHECK(key(f, MenuInput::Select) == MpAction::None);
    CHECK(f.page == MpPage::Password);
    CHECK(mp_typing(f));
    mp_type(f, "hawk");
    CHECK(f.password.text == "hawk");
    CHECK(key(f, MenuInput::Select) == MpAction::Join);
    CHECK(f.joining == "192.168.1.22:47900");
    CHECK(f.password.text == "hawk");
}

TEST_CASE("Join takes a typed address: Tab, or down past the list") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    mp_found(f, games());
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
    CHECK(f.joining_host.empty());
    key(f, MenuInput::Back); // cancel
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
    // Nothing found, nothing typed: on the address, and Down goes past JOIN to REFRESH.
    CHECK(f.join_focus == JoinFocus::Address);
    CHECK_FALSE(join_can_join(f));
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Refresh);
    key(f, MenuInput::Left);
    CHECK(f.join_focus == JoinFocus::Refresh);
    const MpBox join = mp_join_button(JoinFocus::Join);
    mp_point(f, mid_x(join), mid_y(join), false, 0, {}, kW, kH);
    CHECK(f.join_focus == JoinFocus::Refresh);
    CHECK(mp_point(f, mid_x(join), mid_y(join), true, 1, {}, kW, kH) == MpAction::None);
    // Something typed: JOIN can be chosen.
    key(f, MenuInput::Up);
    mp_type(f, "10.0.0.5");
    CHECK(join_can_join(f));
    key(f, MenuInput::Down);
    CHECK(f.join_focus == JoinFocus::Join);
    // The game JOIN would join drops off the list: the cursor moves off the greyed JOIN.
    MpFront g = at_menu();
    g.menu_row = kMpMenuJoin;
    key(g, MenuInput::Select);
    mp_found(g, games());
    REQUIRE(g.join_focus == JoinFocus::List);
    g.join_focus = JoinFocus::Join;
    mp_found(g, {});
    CHECK(g.join_focus == JoinFocus::Refresh);
}

TEST_CASE("Join starts on the address; the first game found takes the focus unless you've begun") {
    MpFront f = at_menu();
    f.address.text = "192.168.0.50"; // remembered: Enter joins it
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    CHECK(f.join_focus == JoinFocus::Address);
    CHECK(mp_typing(f));
    // Only another version's game: nothing to light, still on the address.
    mp_found(f, {games()[1]});
    CHECK(f.join_focus == JoinFocus::Address);
    // One to join, before you've done anything: it's lit.
    mp_found(f, games());
    CHECK(f.join_focus == JoinFocus::List);
    CHECK(f.join_row == 0);
    // Typing first: the list takes nothing from you.
    MpFront g = at_menu();
    g.menu_row = kMpMenuJoin;
    key(g, MenuInput::Select);
    mp_type(g, "10.");
    mp_found(g, games());
    CHECK(g.join_focus == JoinFocus::Address);
    // Pointing at a button doesn't take the focus off the line being typed; a click does.
    const MpBox refresh = mp_join_button(JoinFocus::Refresh);
    mp_point(g, mid_x(refresh), mid_y(refresh), false, 0, {}, kW, kH);
    CHECK(g.join_focus == JoinFocus::Address);
    CHECK(mp_typing(g));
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
    s.enemy = Nation::UK;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P36A);
    lobby_join(l, 2, "WREN", PlaneId::P26A);
    lobby_ready(l, 2, true);
    mp_to_lobby(f);
    m = front_sample(f, &l, 2); // WREN's view
    REQUIRE(m.players.size() == 2);
    CHECK(m.you == 1);
    CHECK(m.players[static_cast<std::size_t>(m.you)].name == "WREN");
    CHECK(m.you_ready);
    CHECK(m.settings.enemy == Nation::UK);
    CHECK(m.lobby_says == "You're Ready. Press again if you're not.");
    m = front_sample(f, &l, 0); // the host's
    CHECK(m.you == 0);
    CHECK_FALSE(m.you_ready);
    // Off the lobby page, Host setup's own settings show.
    f.page = MpPage::Host;
    m = front_sample(f, &l, 0);
    CHECK(m.settings.enemy == f.settings.enemy);
    CHECK(m.players.empty());
}

TEST_CASE("A long list scrolls to keep the lit game in sight") {
    MpFront f = at_menu();
    f.menu_row = kMpMenuJoin;
    key(f, MenuInput::Select);
    std::vector<LanGame> many;
    for (int i = 0; i < 7; ++i) {
        many.push_back({"HOST" + std::to_string(i), MpMode::CoopEscalation, 1, 8, "0.1.1", false,
                        "10.0.0." + std::to_string(i)});
    }
    mp_found(f, many);
    for (int i = 0; i < 6; ++i) {
        key(f, MenuInput::Down);
    }
    CHECK(f.join_row == 6);
    CHECK(f.join_top == 6 - kMpListShown + 1);
    key(f, MenuInput::Up);
    key(f, MenuInput::Up);
    key(f, MenuInput::Up);
    key(f, MenuInput::Up);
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
    const LobbyView player{false, false, false};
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
    CHECK(key(f, MenuInput::Back, player) == MpAction::Leave);
    CHECK(lobby_hint(f, player) == "Ready: the countdown starts when everyone is.");
    CHECK(lobby_hint(f, {false, true, false}) == "You're Ready. Press again if you're not.");
    // The host: Start once everyone is Ready; Kick and Ban greyed until PR 7.
    const LobbyView waiting{true, true, false};
    const LobbyView all{true, true, true};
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
    f.menu_row = kMpMenuHost;
    key(f, MenuInput::Select);
    const MpBox ff = mp_host_row(kHostFriendlyFire);
    mp_point(f, mid_x(ff), mid_y(ff), true, 1, {}, kW, kH);
    CHECK(f.host_row == kHostFriendlyFire);
    CHECK(f.settings.friendly_fire);
    CHECK(mp_point(f, ff.x + ff.w - 8.0f, mid_y(ff), true, 1, {}, kW, kH) == MpAction::HostSaved);
    CHECK_FALSE(f.settings.friendly_fire);
    const MpBox ip = mp_host_row(kHostIpList);
    mp_point(f, mid_x(ip), mid_y(ip), true, 1, {}, kW, kH);
    CHECK(f.host_row == kHostFriendlyFire);
    const MpBox players = mp_host_row(kHostPlayers);
    mp_point(f, mid_x(players), mid_y(players), true, 1, {}, kW, kH);
    // On the lit row, a click on the "<" steps it back.
    const float back_x = players.x + players.w - 4.0f - (1.0f + 4.0f) * 8.0f + 2.0f;
    mp_point(f, back_x, mid_y(players), true, 1, {}, kW, kH);
    CHECK(f.settings.max_players == 7);
    const MpBox open = mp_host_row(kHostOpen);
    CHECK(mp_point(f, mid_x(open), mid_y(open), true, 1, {}, kW, kH) == MpAction::OpenLobby);
    // Join: a click lights a game, a double click joins it.
    mp_to_join(f);
    mp_found(f, games());
    const MpBox harrier = mp_join_game(kW, 2);
    CHECK(mp_point(f, mid_x(harrier), mid_y(harrier), true, 1, {}, kW, kH) == MpAction::None);
    CHECK(f.join_row == 2);
    const MpBox wren = mp_join_game(kW, 1);
    mp_point(f, mid_x(wren), mid_y(wren), true, 2, {}, kW, kH);
    CHECK(f.join_row == 2); // another version's: not even lit
    CHECK(f.page == MpPage::Join);
    const MpBox osprey = mp_join_game(kW, 0);
    CHECK(mp_point(f, mid_x(osprey), mid_y(osprey), true, 2, {}, kW, kH) == MpAction::Join);
    CHECK(f.joining == "192.168.1.20");
    const MpBox cancel = mp_dialog_button(kW, kH, MpPage::Joining, 0);
    CHECK(mp_point(f, mid_x(cancel), mid_y(cancel), true, 1, {}, kW, kH) == MpAction::CancelJoin);
    const MpBox refresh = mp_join_button(JoinFocus::Refresh);
    CHECK(mp_point(f, mid_x(refresh), mid_y(refresh), true, 1, {}, kW, kH) == MpAction::Refresh);
    // The lobby: only the buttons that can be chosen light.
    mp_to_lobby(f);
    const LobbyView v{true, false, false};
    const MpBox start = mp_lobby_button(kLobbyStart);
    mp_point(f, mid_x(start), mid_y(start), false, 1, v, kW, kH);
    CHECK(f.lobby_button == kLobbyReady);
    const MpBox leave = mp_lobby_button(kLobbyLeave);
    CHECK(mp_point(f, mid_x(leave), mid_y(leave), true, 1, v, kW, kH) == MpAction::Leave);
}
