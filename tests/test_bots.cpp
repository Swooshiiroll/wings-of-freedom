#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/bot_ai.hpp"
#include "core/bots.hpp"
#include "core/flak.hpp"
#include "core/lobby.hpp"
#include "core/map.hpp"
#include "core/mp_front.hpp"
#include "core/net_msg.hpp"
#include "core/net_sync.hpp"
#include "core/seats.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Bots (#361 step 3; design/bots_and_rules.md, Bots): AI teammates in a multiplayer game's seats.
// Their names and skills, the lobby's bots and its screens, their messages, the rules that leave
// them out, and how they fly.

namespace {

// A game of `n` seats, all flying P-12Es.
World game(Rules& r, int n) {
    r.fits.clear();
    r.fitted.clear();
    for (int s = 0; s < n; ++s) {
        r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, n, 0xffu);
    return w;
}

// Steps the world: the bots' commands filled in (as the host fills them), the players hands-off.
void fly(World& w, const Rules& r, float seconds) {
    for (int t = 0; t < static_cast<int>(seconds * kTicksPerSecond); ++t) {
        std::vector<InputCommand> cmds(w.seats.size());
        fly_bots(w, r, cmds);
        step(w, cmds, r);
    }
}

[[nodiscard]] bool has_event(const World& w, EventKind kind, int who) {
    return std::any_of(w.events.begin(), w.events.end(),
                       [&](const Event& e) { return e.kind == kind && e.who == who; });
}

// An enemy fighter `dx` east and `dy` north of seat 0. Returns its body.
int enemy(World& w, const Rules& r, float dx, float dy) {
    const int body = static_cast<int>(w.bodies.size());
    const Body& me = w.bodies.front();
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, me.x + dx, me.y + dy, me.z, 180.0f);
    return body;
}

[[nodiscard]] float apart(const World& w, int a, int b) {
    const Body& one = w.bodies[static_cast<std::size_t>(a)];
    const Body& two = w.bodies[static_cast<std::size_t>(b)];
    return std::hypot(one.x - two.x, one.y - two.y);
}

// What a kill by seat 2, a bot, pays the players in seats 0 and 1 (and the bot), by the rule.
std::vector<int> bot_kill_pays(PointsRule rule, int pays) {
    Rules r;
    World w = game(r, 3);
    w.seats[2].bot = true;
    w.seats[2].pays = pays;
    w.match.rules.points = rule;
    const int e = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, 30000.0f, 30000.0f, 200.0f, 180.0f);
    w.events.clear();
    w.events.push_back(Event{EventKind::EnemyDown, e, 2, 0.0f, 0.0f, 0.0f, 0.0f});
    seats_score(w, r);
    CHECK(w.seats[2].score.fighters == 1); // its kill, on its own row
    return {w.seats[0].score.points, w.seats[1].score.points, w.seats[2].score.points};
}

} // namespace

// --- Names and skills ---

TEST_CASE("A bot's callsign is from the owner's list, never one in the game, in any case") {
    Rng rng(42);
    const std::vector<std::string> in_use{"KESTREL", "robin"};
    for (int i = 0; i < 300; ++i) {
        const std::string name = draw_callsign(in_use, rng);
        CHECK(name != "KESTREL");
        CHECK(name != "ROBIN");
        CHECK(std::find(kBotCallsigns.begin(), kBotCallsigns.end(), name) != kBotCallsigns.end());
    }
    std::vector<std::string> all(kBotCallsigns.begin(), kBotCallsigns.end());
    CHECK(draw_callsign(all, rng).empty()); // (never, with at most 8 seats)
    all.pop_back();
    CHECK(draw_callsign(all, rng) == "RAVEN"); // the only one left
}

TEST_CASE("Bots fly as the waves' enemies: Rookie wave 1, Seasoned 4, Veteran 7; Ace past any") {
    const AiParams ai;
    const BotParams b;
    for (const auto& [skill, wave] :
         {std::pair{BotSkill::Rookie, 1}, std::pair{BotSkill::Seasoned, 4},
          std::pair{BotSkill::Veteran, 7}}) {
        const Skill got = bot_skill(b, ai, skill);
        const Skill want = skill_of(ai, wave);
        CHECK(got.aim_error_deg == want.aim_error_deg);
        CHECK(got.reaction_s == want.reaction_s);
        CHECK(got.avoid_frac == want.avoid_frac);
    }
    const Skill ace = bot_skill(b, ai, BotSkill::Ace);
    const Skill best = skill_of(ai, 99);
    CHECK(ace.aim_error_deg < best.aim_error_deg);
    CHECK(ace.reaction_s < best.reaction_s);
    CHECK(ace.avoid_frac == ai.avoid_best_frac);
}

TEST_CASE("A bot is low with every gun empty, its fuel short, or badly hurt") {
    Rules r;
    World w = game(r, 2);
    CHECK_FALSE(bot_low(w, r, 1));
    Body& b = w.bodies[1];
    // One gun with rounds left is enough to fight on; none, and it's low (owner).
    for (GunState& g : b.loadout.guns) {
        g.rounds = 0;
    }
    CHECK(bot_low(w, r, 1));
    CHECK(guns_empty(b));
    b.loadout.guns[0].rounds = 10;
    CHECK_FALSE(bot_low(w, r, 1));
    b.fuel = 0.2f; // under a quarter
    CHECK(bot_low(w, r, 1));
    b.fuel = 0.3f;
    CHECK_FALSE(bot_low(w, r, 1));
    // Under half its hit points.
    const DamageParams& d = plane_of(r, b).damage;
    b.damage.engine = d.engine_hp * 0.1f;
    b.damage.left_wing = d.wing_hp * 0.1f;
    b.damage.right_wing = d.wing_hp * 0.1f;
    b.damage.fuselage = d.fuselage_hp * 0.1f;
    b.damage.tail = d.tail_hp * 0.1f;
    CHECK(bot_low(w, r, 1));
}

// --- The lobby ---

TEST_CASE("The host fills a free seat with a bot, sets it up and takes it out; it's always Ready") {
    LobbySettings s;
    s.max_players = 4;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P36A);
    lobby_join(l, 1, "OSPREY", PlaneId::P26A);
    CHECK(lobby_add_bot(l, 2, "ROBIN", PlaneId::P36A, BotSetup{}));
    CHECK_FALSE(lobby_add_bot(l, 1, "SWIFT", PlaneId::P36A, BotSetup{})); // a player's
    CHECK_FALSE(lobby_add_bot(l, 2, "SWIFT", PlaneId::P36A, BotSetup{})); // a bot's already
    CHECK(l.seats[2].taken);
    CHECK(l.seats[2].bot);
    CHECK(l.seats[2].ready);
    CHECK(lobby_count(l) == 3); // the most players counts bots too (owner)
    CHECK(lobby_taken(l) == 0b111u);
    CHECK(lobby_bots(l) == 0b100u);
    lobby_ready(l, 2, false); // a bot's Ready isn't anyone's to take back
    CHECK(l.seats[2].ready);
    lobby_ready(l, 0, true);
    lobby_ready(l, 1, true);
    CHECK(lobby_all_ready(l));
    // A rule changed: the players' Ready goes, the bot's stays.
    GameRules g = l.settings.rules;
    g.friendly_fire = FriendlyFire::None;
    REQUIRE(lobby_rules(l, g));
    CHECK_FALSE(l.seats[0].ready);
    CHECK(l.seats[2].ready);
    // Its panel's changes.
    const BotSetup hunter{BotBehaviour::Hunter, BotSkill::Ace, 1};
    CHECK(lobby_set_bot(l, 2, hunter, PlaneId::P26A));
    CHECK(l.seats[2].setup == hunter);
    CHECK(l.seats[2].plane == PlaneId::P26A);
    CHECK_FALSE(lobby_set_bot(l, 1, hunter, PlaneId::P26A)); // a player isn't a bot
    // The screen's list: every seat in order, the bot marked, the free one empty.
    const std::vector<LobbyPlayer> p = lobby_players(l);
    REQUIRE(p.size() == 4);
    CHECK(p[2].bot);
    CHECK(p[2].setup == hunter);
    CHECK_FALSE(p[1].bot);
    CHECK(p[3].empty);
    // In a battle nothing changes (owner: the lobby's only); back, the bot is still Ready.
    lobby_start(l);
    CHECK_FALSE(lobby_add_bot(l, 3, "SWIFT", PlaneId::P36A, BotSetup{}));
    CHECK_FALSE(lobby_remove_bot(l, 2));
    CHECK_FALSE(lobby_set_bot(l, 2, BotSetup{}, PlaneId::P36A));
    lobby_end(l);
    CHECK(l.seats[2].ready);
    CHECK_FALSE(l.seats[1].ready);
    // Taken out: the seat is free again.
    CHECK_FALSE(lobby_remove_bot(l, 1)); // a player isn't
    CHECK(lobby_remove_bot(l, 2));
    CHECK_FALSE(l.seats[2].taken);
    CHECK(lobby_bots(l) == 0u);
}

TEST_CASE("The lobby message marks a bot's seat; its setup stays the host's") {
    LobbySettings s;
    s.max_players = 4;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P36A);
    REQUIRE(lobby_add_bot(l, 1, "ROBIN", PlaneId::P26A,
                          BotSetup{BotBehaviour::Hunter, BotSkill::Ace, 0}));
    Lobby got;
    REQUIRE(decode(encode(l), got));
    REQUIRE(got.seats.size() == 4);
    CHECK(got.seats[1].bot);
    CHECK(got.seats[1].ready);
    CHECK(got.seats[1].name == "ROBIN");
    CHECK(got.seats[1].plane == PlaneId::P26A);
    CHECK(got.seats[1].setup == BotSetup{}); // (a player's copy has only the mark)
    CHECK_FALSE(got.seats[0].bot);
    CHECK_FALSE(got.seats[2].bot);
}

TEST_CASE("The roster says which seats are bots', so their coming and going isn't news") {
    const Roster r{{"KESTREL", "", "ROBIN", "OSPREY"}, 0b0100u};
    Roster got;
    REQUIRE(decode(encode(r), got));
    CHECK(got == r);
    CHECK(kNetProtocol == 12); // (11 the bots' marks, 12 a bot's no to an SOS)
}

// --- The lobby's screens ---

namespace {

constexpr int kW = 480;
constexpr int kH = 270;

// KESTREL hosting, OSPREY in seat 1, ROBIN (a bot) in seat 3, seats 2 and 4 free.
Lobby with_a_bot() {
    LobbySettings s;
    s.max_players = 5;
    Lobby l = open_lobby(s, "KESTREL", PlaneId::P12E);
    lobby_join(l, 1, "OSPREY", PlaneId::P26A);
    REQUIRE(lobby_add_bot(l, 3, "ROBIN", PlaneId::P12E, BotSetup{}));
    return l;
}

MpFront in_lobby() {
    MpFront f;
    f.pilot = "KESTREL";
    mp_open(f, true);
    mp_to_lobby(f);
    return f;
}

float mid_x(const MpBox& b) {
    return b.x + b.w * 0.5f;
}
float mid_y(const MpBox& b) {
    return b.y + b.h * 0.5f;
}

} // namespace

TEST_CASE("The host lights a free seat: ADD A BOT? YES opens a new bot's panel, ADD BOT adds it") {
    MpFront f = in_lobby();
    const Lobby l = with_a_bot();
    const auto view = [&] { return lobby_view_of(f, &l, 0, true); };
    CHECK(view().seats == 5);
    CHECK(view().bots == 0b1000u);
    // Up from the buttons: the list, on the last pilot's seat; Up again, the free seat 2.
    mp_input(f, MenuInput::Up, view());
    REQUIRE(f.lobby_in_list);
    CHECK(f.lobby_pilot == 3);
    CHECK(lobby_hint(f, view()).empty()); // a bot lit: no line (owner)
    mp_input(f, MenuInput::Up, view());
    CHECK(f.lobby_pilot == 2);
    CHECK(lobby_hint(f, view()) == "Enter: add a bot here.");
    CHECK(view().pilot == -1); // nobody to kick
    // Enter: ADD A BOT?, YES lit.
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::None);
    REQUIRE(f.page == MpPage::BotFill);
    CHECK(f.bot_seat == 2);
    CHECK(f.fill_button == 0);
    CHECK(screen_of(f.page) == MpScreen::BotFill);
    // NO: back to the list.
    mp_input(f, MenuInput::Right, view());
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    CHECK(f.lobby_in_list);
    // YES: a new bot's panel, a Seasoned Wingman on the host (owner); the game draws its name.
    mp_input(f, MenuInput::Select, view());
    mp_input(f, MenuInput::Left, view());
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::BotNew);
    REQUIRE(f.page == MpPage::BotPanel);
    CHECK(f.bot_new);
    CHECK(f.bot_setup == BotSetup{});
    CHECK(f.bot_row == kBotBehaviour);
    // BEHAVIOUR: Right to Wingman, then hunter; Bomber hunter is skipped (greyed, owner).
    mp_input(f, MenuInput::Right, view());
    CHECK(f.bot_setup.behaviour == BotBehaviour::WingmanThenHunter);
    mp_input(f, MenuInput::Right, view());
    CHECK(f.bot_setup.behaviour == BotBehaviour::Hunter);
    // SKILL: Left from Seasoned to Rookie.
    mp_input(f, MenuInput::Down, view());
    mp_input(f, MenuInput::Left, view());
    CHECK(f.bot_setup.skill == BotSkill::Rookie);
    // PLANE: round the players (not the bot, not a free seat): OSPREY, then back to KESTREL.
    mp_input(f, MenuInput::Down, view());
    mp_input(f, MenuInput::Right, view());
    CHECK(f.bot_setup.copies == 1);
    mp_input(f, MenuInput::Right, view());
    CHECK(f.bot_setup.copies == 0);
    // Down to the buttons: ADD BOT lit; Right, CANCEL; Left, ADD BOT, and it's added.
    mp_input(f, MenuInput::Down, view());
    CHECK(f.bot_row == kBotOk);
    mp_input(f, MenuInput::Right, view());
    CHECK(f.bot_row == kBotOther);
    mp_input(f, MenuInput::Left, view());
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::BotAdd);
    CHECK(f.page == MpPage::Lobby);
    // Its screen's data: the seat lit is the one filled.
    f.page = MpPage::BotPanel;
    const MpSample m = front_sample(f, &l, 0);
    CHECK(m.lobby_row == 2);
    CHECK(m.bot == f.bot_setup);
    CHECK_FALSE(m.bot_new == false);
    CHECK(m.lobby_says.empty());
}

TEST_CASE("A bot's row reopens its panel: DONE keeps the changes, REMOVE takes it out, Esc none") {
    MpFront f = in_lobby();
    const Lobby l = with_a_bot();
    const auto view = [&] { return lobby_view_of(f, &l, 0, true); };
    mp_input(f, MenuInput::Up, view()); // the list, on ROBIN (seat 3)
    REQUIRE(f.lobby_pilot == 3);
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::BotOpen);
    REQUIRE(f.page == MpPage::BotPanel);
    CHECK_FALSE(f.bot_new);
    CHECK(f.bot_seat == 3);
    // Esc: nothing changes.
    CHECK(mp_input(f, MenuInput::Back, view()) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    // Again, a change, and DONE.
    mp_input(f, MenuInput::Select, view());
    f.bot_setup = BotSetup{}; // (the game fills in its setup as the panel opens)
    mp_input(f, MenuInput::Down, view());
    mp_input(f, MenuInput::Right, view());
    CHECK(f.bot_setup.skill == BotSkill::Veteran);
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::BotChange); // Enter on a row: DONE
    // REMOVE.
    mp_input(f, MenuInput::Select, view());
    f.bot_row = kBotOther;
    CHECK(mp_input(f, MenuInput::Select, view()) == MpAction::BotRemove);
    CHECK(f.page == MpPage::Lobby);
}

TEST_CASE("KICK, BAN and SAVE are greyed for a bot, in the lobby and on PLAYERS") {
    MpFront f = in_lobby();
    const Lobby l = with_a_bot();
    f.lobby_pilot = 3; // ROBIN
    LobbyView v = lobby_view_of(f, &l, 0, true);
    v.pilot_new_save = true;
    CHECK(v.pilot == -1);
    CHECK_FALSE(lobby_button_open(kLobbyKick, v));
    CHECK_FALSE(lobby_button_open(kLobbyBan, v));
    CHECK_FALSE(lobby_button_open(kLobbySave, v));
    f.lobby_pilot = 1; // OSPREY: a player, KICK and BAN as ever
    CHECK(lobby_button_open(kLobbyKick, lobby_view_of(f, &l, 0, true)));
    // PLAYERS over the battle: the bot lit, KICK and BAN greyed, and no line for it.
    f.page = MpPage::Players;
    f.players_seat = 3;
    f.players_button = -1;
    const LobbyView p = lobby_view_of(f, &l, 0, true);
    CHECK(p.pilot == -1);
    mp_input(f, MenuInput::Select, p);
    CHECK(f.players_button == kPlayersBack); // (KICK can't be lit)
    MpSample m;
    m.scores = {ScoreRow{"KESTREL", 0}, ScoreRow{"OSPREY", 1}, ScoreRow{"ROBIN", 3}};
    m.scores[2].bot = true;
    players_onto(m, f, p);
    CHECK(m.players_says.empty());
}

TEST_CASE("The mouse: a click on a free seat asks ADD A BOT?, on a bot opens its panel") {
    MpFront f = in_lobby();
    const Lobby l = with_a_bot();
    const auto view = [&] { return lobby_view_of(f, &l, 0, true); };
    // Seat 4, free: its row (the list is in seat order).
    const MpBox free_row = mp_lobby_pilot(4);
    CHECK(mp_point(f, mid_x(free_row), mid_y(free_row), true, 1, view(), kW, kH) == MpAction::None);
    REQUIRE(f.page == MpPage::BotFill);
    CHECK(f.bot_seat == 4);
    // YES, clicked.
    const MpBox yes = mp_fill_button(kW, kH, 0);
    CHECK(mp_point(f, mid_x(yes), mid_y(yes), true, 1, view(), kW, kH) == MpAction::BotNew);
    REQUIRE(f.page == MpPage::BotPanel);
    // The SKILL row: pointing lights it, a click on it lit steps it on.
    const MpBox skill = mp_bot_row(kW, kH, kBotSkill);
    mp_point(f, skill.x + 10.0f, mid_y(skill), false, 0, view(), kW, kH);
    CHECK(f.bot_row == kBotSkill);
    mp_point(f, skill.x + 10.0f, mid_y(skill), true, 1, view(), kW, kH);
    CHECK(f.bot_setup.skill == BotSkill::Veteran);
    // CANCEL: nothing added.
    const MpBox cancel = mp_bot_button(kW, kH, true, kBotOther);
    CHECK(mp_point(f, mid_x(cancel), mid_y(cancel), true, 1, view(), kW, kH) == MpAction::None);
    CHECK(f.page == MpPage::Lobby);
    // ROBIN's row: its panel, DONE and REMOVE.
    const MpBox robin = mp_lobby_pilot(3);
    CHECK(mp_point(f, mid_x(robin), mid_y(robin), true, 1, view(), kW, kH) == MpAction::BotOpen);
    CHECK_FALSE(f.bot_new);
    const MpBox remove = mp_bot_button(kW, kH, false, kBotOther);
    CHECK(mp_point(f, mid_x(remove), mid_y(remove), true, 1, view(), kW, kH) ==
          MpAction::BotRemove);
}

TEST_CASE("ADD A BOT? closes if a player takes the seat meanwhile; a gone bot's panel too") {
    MpFront f = in_lobby();
    Lobby l = with_a_bot();
    f.page = MpPage::BotFill;
    f.bot_seat = 2;
    lobby_join(l, 2, "WREN", PlaneId::P12E);
    mp_settle(f, lobby_view_of(f, &l, 0, true));
    CHECK(f.page == MpPage::Lobby);
    f.page = MpPage::BotPanel;
    f.bot_new = false;
    f.bot_seat = 3;
    REQUIRE(lobby_remove_bot(l, 3));
    mp_settle(f, lobby_view_of(f, &l, 0, true));
    CHECK(f.page == MpPage::Lobby);
}

// --- The rules that leave bots out ---

TEST_CASE("A bot is never paid: its kills pay the players by the Points rule") {
    const int k = Rules{}.score.fighter_points;
    const int half = static_cast<int>(std::floor(static_cast<float>(k) / 2.0f + 0.5f));
    CHECK(bot_kill_pays(PointsRule::Shared, -1) == std::vector<int>{k, k, 0});
    CHECK(bot_kill_pays(PointsRule::Split, -1) == std::vector<int>{half, half, 0});
    // Individual: a wingman's pay the player it guards; a hunter's are split (owner).
    CHECK(bot_kill_pays(PointsRule::Individual, 1) == std::vector<int>{0, k, 0});
    CHECK(bot_kill_pays(PointsRule::Individual, -1) == std::vector<int>{half, half, 0});
}

TEST_CASE("A bot in the air keeps nobody's multiplier going, nor the game") {
    Rules r;
    World w = game(r, 2);
    w.seats[1].bot = true;
    // You at base, the bot flying: your chain resets, and its kill pays you x1.
    w.seats[0].state = SeatState::AtBase;
    w.seats[0].timer_s = 30.0f;
    w.seats[0].score.chain = 3;
    w.seats[0].score.chain_s = 10.0f;
    const int e = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, 30000.0f, 30000.0f, 200.0f, 180.0f);
    w.events.clear();
    w.events.push_back(Event{EventKind::EnemyDown, e, 1, 0.0f, 0.0f, 0.0f, 0.0f});
    seats_score(w, r);
    CHECK(w.seats[0].score.chain == 0);
    CHECK(w.seats[0].score.points == r.score.fighter_points);
    // You down, the bot flying: the game is over (owner).
    Rules r2;
    World v = game(r2, 2);
    v.seats[1].bot = true;
    v.bodies[0].outcome = Outcome::Crashed;
    std::vector<InputCommand> cmds(2);
    step(v, cmds, r2);
    CHECK(v.match.over);
    CHECK(v.seats[1].state == SeatState::Flying);
}

TEST_CASE("A bot's teamkill is counted, but no points move to or from a bot") {
    for (const Penalty p : {Penalty::OneOne, Penalty::PlusMinus, Penalty::None}) {
        CAPTURE(static_cast<int>(p));
        // The bot downs you: counted; you lose or keep yours as a victim does; it's docked nothing.
        Rules r;
        World w = game(r, 3);
        w.seats[1].bot = true;
        w.match.rules.penalty = p;
        w.seats[0].score.points = 400;
        w.seats[0].hurt_by = {{1, 40.0f}};
        w.bodies[0].outcome = Outcome::ShotDown;
        std::vector<InputCommand> cmds(3);
        step(w, cmds, r);
        CHECK(w.seats[1].teamkills == 1);
        CHECK(w.seats[1].score.points == 0);
        CHECK(w.seats[0].score.points == (p == Penalty::PlusMinus ? 400 : 0));
        // You down the bot: counted, and nothing taken from you.
        World v = game(r, 3);
        v.seats[1].bot = true;
        v.match.rules.penalty = p;
        v.seats[0].score.points = 300;
        v.seats[1].hurt_by = {{0, 40.0f}};
        v.bodies[1].outcome = Outcome::ShotDown;
        step(v, cmds, r);
        CHECK(v.seats[0].teamkills == 1);
        CHECK(v.seats[0].score.points == 300);
    }
}

TEST_CASE("Under Persistent a bot shot down resets nobody's multiplier") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.multiplier = MultiplierRule::Persistent;
    w.seats[1].bot = true;
    w.seats[0].score.chain = 4;
    w.bodies[1].outcome = Outcome::ShotDown;
    std::vector<InputCommand> cmds(2);
    step(w, cmds, r);
    REQUIRE(w.seats[1].state == SeatState::Down);
    CHECK(w.seats[0].score.chain == 4);
}

// --- The SOS (#361 step 3B) ---

namespace {

// Out of rounds: "low" (owner), and no side effects on its flying.
void empty_guns(World& w, int s) {
    for (GunState& g : w.bodies[static_cast<std::size_t>(s)].loadout.guns) {
        g.rounds = 0;
    }
}

[[nodiscard]] bool refused(const World& w, int asked, int by) {
    return std::any_of(w.events.begin(), w.events.end(), [&](const Event& e) {
        return e.kind == EventKind::SosRefused && e.who == asked && e.by == by;
    });
}

} // namespace

TEST_CASE("A bot votes on your SOS at once: yes if you or it is low, else no, which ends it") {
    const auto ask = [](bool you_low, bool bot_is_low) {
        Rules r;
        World w = game(r, 2);
        w.seats[1].bot = true;
        w.base.closed_s = 90.0f; // shut
        if (you_low) {
            empty_guns(w, 0);
        }
        if (bot_is_low) {
            empty_guns(w, 1);
        }
        std::vector<InputCommand> cmds(2);
        cmds[0].sos = true;
        step(w, cmds, r);
        CHECK(players_flying(w) == 1);
        CHECK(seats_flying(w) == 2); // the bot counts among the others flying: it's asked
        CHECK(has_event(w, EventKind::SosAsked, 0));
        return w;
    };
    // Neither low: it says no, and the call ends there (OSPREY CALLS SOS - ROBIN SAYS NO).
    World no = ask(false, false);
    CHECK(refused(no, 0, 1));
    CHECK(no.match.sos.caller == -1);
    CHECK_FALSE(has_event(no, EventKind::SosCalled, 0));
    CHECK_FALSE(no.base.sos_used);         // nothing spent: you can ask again
    CHECK(no.seats[0].sos_wait_s == 0.0f); // (the wait is a bot's alone)
    // You low, or it: yes, and with nobody else to ask, it's called.
    for (const auto& [you_low, it_low] : {std::pair{true, false}, std::pair{false, true}}) {
        World yes = ask(you_low, it_low);
        CHECK(has_event(yes, EventKind::SosConfirmed, 1));
        CHECK(has_event(yes, EventKind::SosCalled, 0));
        CHECK(yes.base.sos_open);
    }
}

TEST_CASE("A bot's yes isn't enough while another player flies: they hold SOS too") {
    Rules r;
    World w = game(r, 3);
    w.seats[1].bot = true;
    w.base.closed_s = 90.0f;
    empty_guns(w, 0); // you're low: the bot says yes
    std::vector<InputCommand> cmds(3);
    cmds[0].sos = true;
    step(w, cmds, r);
    CHECK(has_event(w, EventKind::SosConfirmed, 1));
    CHECK(w.match.sos.caller == 0); // waiting for seat 2
    cmds[0].sos = false;
    cmds[2].sos = true;
    step(w, cmds, r);
    CHECK(has_event(w, EventKind::SosCalled, 0));
}

TEST_CASE("A low bot calls an SOS while the runway is shut; the players confirm it") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    empty_guns(w, 1);
    w.base.closed_s = 300.0f;
    std::vector<InputCommand> cmds(2);
    fly_bots(w, r, cmds);
    CHECK(cmds[1].sos);
    step(w, cmds, r);
    CHECK(has_event(w, EventKind::SosAsked, 1));
    REQUIRE(w.match.sos.caller == 1);
    // You hold SOS: it's called; the runway opens, and the bot makes for home.
    std::vector<InputCommand> yes(2);
    yes[0].sos = true;
    fly_bots(w, r, yes);
    step(w, yes, r);
    CHECK(has_event(w, EventKind::SosCalled, 1));
    CHECK_FALSE(runway_shut(w.base));
    std::vector<InputCommand> next(2);
    fly_bots(w, r, next);
    CHECK(w.seats[1].brain.leaving); // home, to land
}

TEST_CASE("A bot alone in the air calls its SOS at once, and under Open voting too") {
    {
        Rules r;
        World w = game(r, 2);
        w.seats[0].state = SeatState::AtBase; // you at base
        w.seats[0].timer_s = 300.0f;
        w.bodies[0].outcome = Outcome::ReturnedHome;
        seat_bot(w, r, 1, BotSetup{});
        empty_guns(w, 1);
        w.base.closed_s = 300.0f;
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        step(w, cmds, r);
        CHECK(has_event(w, EventKind::SosCalled, 1));
    }
    {
        Rules r;
        World w = game(r, 2);
        w.match.rules.voting = SosVoting::Open;
        seat_bot(w, r, 1, BotSetup{});
        empty_guns(w, 1);
        w.base.closed_s = 300.0f;
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        step(w, cmds, r);
        CHECK(has_event(w, EventKind::SosCalled, 1)); // (it spends the team's SOS)
        CHECK(w.base.sos_used);
    }
}

TEST_CASE("Bots can't call under Once per Player or Disabled, with the team's spent, or waiting") {
    const auto calls = [](SosRule rule, bool spent, float wait_s) {
        Rules r;
        World w = game(r, 2);
        w.match.rules.sos = rule;
        seat_bot(w, r, 1, BotSetup{});
        empty_guns(w, 1);
        w.base.closed_s = 300.0f;
        w.base.sos_used = spent;
        w.seats[1].sos_wait_s = wait_s;
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        return cmds[1].sos;
    };
    CHECK(calls(SosRule::EveryWave, false, 0.0f));
    CHECK(calls(SosRule::OncePerGame, false, 0.0f));
    CHECK(calls(SosRule::Unlimited, true, 0.0f));            // any time the runway's shut
    CHECK_FALSE(calls(SosRule::OncePerPlayer, false, 0.0f)); // none of its own (owner)
    CHECK_FALSE(calls(SosRule::Disabled, false, 0.0f));
    CHECK_FALSE(calls(SosRule::EveryWave, true, 0.0f));   // the team's used this wave
    CHECK_FALSE(calls(SosRule::EveryWave, false, 10.0f)); // its wait still running
    // A bot's press under Once per Player is nothing, even if it were made.
    Rules r;
    World w = game(r, 2);
    w.match.rules.sos = SosRule::OncePerPlayer;
    w.seats[1].bot = true;
    w.base.closed_s = 300.0f;
    std::vector<InputCommand> cmds(2);
    cmds[1].sos = true;
    step(w, cmds, r);
    CHECK_FALSE(has_event(w, EventKind::SosAsked, 1));
    CHECK_FALSE(has_event(w, EventKind::SosCalled, 1));
}

TEST_CASE("A bot's call that comes to nothing waits before the next (60 s, owner)") {
    Rules r;
    World w = game(r, 3);
    seat_bot(w, r, 2, BotSetup{});
    empty_guns(w, 2);
    w.base.closed_s = 600.0f;
    // It asks; nobody holds SOS, and the vote lapses.
    int asked = 0;
    int lapsed_at = -1;
    int asked_again_at = -1;
    for (int t = 0; t < 100 * kTicksPerSecond && asked_again_at < 0; ++t) {
        std::vector<InputCommand> cmds(3);
        fly_bots(w, r, cmds);
        step(w, cmds, r);
        if (has_event(w, EventKind::SosAsked, 2)) {
            ++asked;
            if (asked == 2) {
                asked_again_at = t;
            }
        }
        if (has_event(w, EventKind::SosLapsed, 2) && lapsed_at < 0) {
            lapsed_at = t;
            CHECK(w.seats[2].sos_wait_s > 59.0f);
        }
    }
    REQUIRE(lapsed_at > 0);
    REQUIRE(asked_again_at > 0);
    const float waited = static_cast<float>(asked_again_at - lapsed_at) * kTickSeconds;
    CHECK(waited == doctest::Approx(r.bots.sos_retry_s).epsilon(0.02));
}

TEST_CASE("A bot's SOS brings the escort in the players' planes, never its own") {
    Rules r;
    r.fits.clear();
    r.fitted.clear();
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});  // you: the US
    r.add_fit(Fit{PlaneId::He51B, Outfit{}}); // the bot: Germany
    World w;
    start_seats(w, r, 2, 0b11u);
    w.seats[0].state = SeatState::AtBase; // nobody but the bot flying
    w.seats[0].timer_s = 600.0f;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    seat_bot(w, r, 1, BotSetup{});
    empty_guns(w, 1);
    w.base.closed_s = 300.0f;
    bool arrived = false;
    for (int t = 0; t < 60 * kTicksPerSecond && !arrived; ++t) {
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        step(w, cmds, r);
        arrived = std::any_of(w.events.begin(), w.events.end(),
                              [](const Event& e) { return e.kind == EventKind::EscortArrived; });
    }
    REQUIRE(arrived);
    int escorts = 0;
    for (const Pilot& p : w.pilots) {
        if (p.friendly) {
            ++escorts;
            CHECK(plane_type(w.bodies[static_cast<std::size_t>(p.body)].type).nation == Nation::US);
        }
    }
    CHECK(escorts > 0);
}

TEST_CASE("Under Open voting there's no vote: a bot that isn't low doesn't stop your call") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.voting = SosVoting::Open;
    w.seats[1].bot = true;
    w.base.closed_s = 90.0f;
    std::vector<InputCommand> cmds(2);
    cmds[0].sos = true;
    step(w, cmds, r);
    CHECK(has_event(w, EventKind::SosCalled, 0));
    CHECK_FALSE(refused(w, 0, 1));
}

TEST_CASE("A bot's call with everyone down before it's called comes to nothing, and it waits") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    empty_guns(w, 1);
    w.base.closed_s = 300.0f;
    std::vector<InputCommand> cmds(2);
    fly_bots(w, r, cmds);
    step(w, cmds, r);
    REQUIRE(w.match.sos.caller == 1); // asked, you yet to confirm
    // You and the bot both go down: nobody is left flying to call it.
    w.bodies[0].outcome = Outcome::Crashed;
    w.bodies[1].outcome = Outcome::Crashed;
    std::vector<InputCommand> none(2);
    step(w, none, r);
    CHECK(has_event(w, EventKind::SosLapsed, 1));
    CHECK_FALSE(has_event(w, EventKind::SosCalled, 1));
    CHECK(w.seats[1].sos_wait_s > 59.0f);
}

TEST_CASE("A bot's SOS with a player flying: the escort in that player's planes") {
    Rules r;
    r.fits.clear();
    r.fitted.clear();
    r.add_fit(Fit{PlaneId::P12E, Outfit{}});  // you: the US
    r.add_fit(Fit{PlaneId::He51B, Outfit{}}); // the bot: Germany
    World w;
    start_seats(w, r, 2, 0b11u);
    seat_bot(w, r, 1, BotSetup{});
    empty_guns(w, 1);
    w.base.closed_s = 300.0f;
    bool arrived = false;
    for (int t = 0; t < 60 * kTicksPerSecond && !arrived; ++t) {
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        cmds[0].sos = w.match.sos.caller == 1; // you confirm its call
        step(w, cmds, r);
        arrived = std::any_of(w.events.begin(), w.events.end(),
                              [](const Event& e) { return e.kind == EventKind::EscortArrived; });
    }
    REQUIRE(arrived);
    CHECK(w.match.sos_caller == 1);
    int escorts = 0;
    for (const Pilot& p : w.pilots) {
        if (p.friendly) {
            ++escorts;
            CHECK(plane_type(w.bodies[static_cast<std::size_t>(p.body)].type).nation == Nation::US);
        }
    }
    CHECK(escorts > 0);
}

TEST_CASE("The strip names who called and which bot said no") {
    CHECK(sos_refused_message("OSPREY", "ROBIN") == "OSPREY CALLS SOS - ROBIN SAYS NO");
}

TEST_CASE("A bot's no crosses to the players' games") {
    TickEvents m{120u, {Event{EventKind::SosRefused, 0, 2, 1.0f, 2.0f, 3.0f, 0.0f}}};
    TickEvents got;
    REQUIRE(decode(encode(m), got));
    CHECK(got == m);
}

// --- How bots fly ---

TEST_CASE("Bots fly hands-off in the co-op opening, as everyone does") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    start_opening(w, 5.0f);
    const int e = enemy(w, r, 300.0f, 300.0f);
    static_cast<void>(e);
    std::vector<InputCommand> cmds(2);
    cmds[1].guns = true;
    cmds[1].turn = 100;
    fly_bots(w, r, cmds);
    CHECK(cmds[1].turn == 0);
    CHECK(cmds[1].pitch == 0);
    CHECK_FALSE(cmds[1].guns);
}

TEST_CASE("A Wingman keeps station on its player's wing, and its kills are theirs") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{BotBehaviour::Wingman, BotSkill::Veteran, 0});
    REQUIRE(w.seats[1].bot);
    fly(w, r, 20.0f);
    REQUIRE(w.seats[1].state == SeatState::Flying);
    CHECK(w.seats[1].brain.duty == Duty::Cover);
    CHECK(w.seats[1].brain.ward == 0);
    CHECK(w.seats[1].pays == 0);
    CHECK(apart(w, 0, 1) < 400.0f);
}

TEST_CASE("A Wingman breaks off to fight an enemy near its player") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{BotBehaviour::Wingman, BotSkill::Veteran, 0});
    const int e = enemy(w, r, 500.0f, 700.0f); // within the cover range of you
    std::vector<InputCommand> cmds(2);
    fly_bots(w, r, cmds);
    CHECK(w.seats[1].brain.duty == Duty::Cover);
    CHECK(w.seats[1].brain.target == e); // after it, still your wingman
    CHECK(w.seats[1].pays == 0);
}

TEST_CASE("With no player flying, a bot circles over the base, and fights what comes near") {
    Rules r;
    World w = game(r, 2);
    w.seats[0].state = SeatState::AtBase; // you at base for a while
    w.seats[0].timer_s = 300.0f;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    seat_bot(w, r, 1, BotSetup{BotBehaviour::Wingman, BotSkill::Seasoned, 0});
    const float base_x = static_cast<float>(kMapWidthU) * 0.5f;
    const float base_y = r.bots.base_circle_u;
    fly(w, r, 20.0f);
    REQUIRE(w.seats[1].state == SeatState::Flying);
    const Body& b = w.bodies[1];
    CHECK(std::hypot(b.x - base_x, b.y - base_y) < 1200.0f); // round the base, not away
    CHECK(w.seats[1].pays == -1);
    // An enemy comes near: it goes for it.
    const Body me = w.bodies[1];
    const int e = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, me.x + 400.0f, me.y + 400.0f, me.z,
                  180.0f);
    std::vector<InputCommand> cmds(2);
    fly_bots(w, r, cmds);
    CHECK(w.seats[1].brain.duty == Duty::Hunt);
    CHECK(w.seats[1].brain.target == e);
}

TEST_CASE("A bot's rounds judge height by the Enemy Aiming Tolerance, not the players'") {
    // A plane dead ahead of each seat, between the Tight (Strict) band and the Loose (Forgiving)
    // one above it; the players' rule forced Tight; seat 1 a bot.
    const auto hits = [](EnemyAim enemy_aim) {
        Rules r;
        World w = game(r, 2);
        w.seats[1].bot = true;
        w.match.rules.player_aim = PlayerAim::Tight;
        w.match.rules.enemy_aim = enemy_aim;
        const float above = (r.weapon.band_strict_u + r.weapon.band_forgiving_u) * 0.5f;
        for (int s = 0; s < 2; ++s) {
            const Body me = w.bodies[static_cast<std::size_t>(s)];
            Body t = new_plane(r, PlaneId::P12E, me.x, me.y + 60.0f, 0.0f);
            t.z = me.z + above;
            w.bodies.push_back(t);
        }
        std::vector<InputCommand> cmds(2);
        cmds[0].guns = true;
        cmds[1].guns = true;
        std::pair<int, int> got{0, 0}; // the player's hits, the bot's
        for (int t = 0; t < kTicksPerSecond; ++t) {
            step(w, cmds, r);
            for (const Event& e : w.events) {
                if (e.kind == EventKind::RoundHitPlane) {
                    got.first += e.by == 0 && e.who == 2 ? 1 : 0;
                    got.second += e.by == 1 && e.who == 3 ? 1 : 0;
                }
            }
        }
        return got;
    };
    const auto loose = hits(EnemyAim::Loose);
    CHECK(loose.first == 0); // the player's: Tight, a miss
    CHECK(loose.second > 0); // the bot's: the enemy's Loose, a hit
    const auto tight = hits(EnemyAim::Tight);
    CHECK(tight.second == 0); // the enemy's Tight: the bot misses too
}

TEST_CASE("A bot holds fire with a teammate in line its rounds could hit") {
    const auto fires = [](FriendlyFire ff) {
        Rules r;
        World w = game(r, 2);
        w.match.rules.friendly_fire = ff;
        seat_bot(w, r, 1, BotSetup{BotBehaviour::Hunter, BotSkill::Ace, 0});
        Body& bot = w.bodies[1];
        bot.heading_deg = 0.0f;
        bot.pitch_deg = 0.0f;
        // You between it and an enemy dead ahead, all at its height.
        Body& you = w.bodies[0];
        you.x = bot.x;
        you.y = bot.y + 90.0f;
        you.z = bot.z;
        you.heading_deg = 0.0f;
        const int e = static_cast<int>(w.bodies.size());
        spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, bot.x, bot.y + 180.0f, bot.z,
                      180.0f);
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        CHECK(w.seats[1].brain.target == e);
        return cmds[1].guns;
    };
    CHECK_FALSE(fires(FriendlyFire::All));
    CHECK_FALSE(fires(FriendlyFire::WeaponsOnly));
    CHECK(fires(FriendlyFire::None)); // its rounds pass through you: it fires
    CHECK(fires(FriendlyFire::CollisionsOnly));
}

TEST_CASE("The SOS escort's planes are the players' nations, and it comes for a bot alone") {
    // A US player calls it, a bot in a German plane flying too: only US planes come.
    const auto nations = [](bool bot) {
        Rules r;
        r.fits.clear();
        r.fitted.clear();
        r.add_fit(Fit{PlaneId::P12E, Outfit{}});
        r.add_fit(Fit{PlaneId::He51B, Outfit{}});
        World w;
        start_seats(w, r, 2, 0b11u);
        w.seats[1].bot = bot;
        w.base.closed_s = 90.0f;
        empty_guns(w, 0); // you're low: a bot votes yes
        std::vector<InputCommand> cmds(2);
        cmds[0].sos = true;
        cmds[1].sos = true; // (two players: the other confirms; a bot votes by itself)
        step(w, cmds, r);
        cmds[0].sos = false;
        cmds[1].sos = false;
        bool arrived = false;
        for (int t = 0; t < 60 * kTicksPerSecond && !arrived; ++t) {
            step(w, cmds, r);
            arrived = std::any_of(w.events.begin(), w.events.end(), [](const Event& e) {
                return e.kind == EventKind::EscortArrived;
            });
        }
        REQUIRE(arrived);
        std::vector<Nation> out;
        for (const Pilot& p : w.pilots) {
            if (p.friendly) {
                out.push_back(plane_type(w.bodies[static_cast<std::size_t>(p.body)].type).nation);
            }
        }
        return out;
    };
    const std::vector<Nation> with_bot = nations(true);
    REQUIRE_FALSE(with_bot.empty());
    CHECK(std::all_of(with_bot.begin(), with_bot.end(), [](Nation n) { return n == Nation::US; }));
    const std::vector<Nation> two_players = nations(false); // (a player's German plane: theirs too)
    CHECK(std::any_of(two_players.begin(), two_players.end(),
                      [](Nation n) { return n == Nation::Germany; }));

    // Every player at base, a bot flying: the escort due still comes.
    Rules r;
    World w = game(r, 2);
    w.seats[0].state = SeatState::AtBase;
    w.seats[0].timer_s = 300.0f;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    w.seats[1].bot = true;
    w.base.escort_in_s = 0.5f;
    bool arrived = false;
    std::vector<InputCommand> cmds(2);
    for (int t = 0; t < 2 * kTicksPerSecond && !arrived; ++t) {
        step(w, cmds, r);
        arrived = std::any_of(w.events.begin(), w.events.end(),
                              [](const Event& e) { return e.kind == EventKind::EscortArrived; });
    }
    CHECK(arrived);
}

TEST_CASE("Once the game is over, bots fly hands-off and its seats stay as they were") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{BotBehaviour::Hunter, BotSkill::Ace, 0});
    w.bodies[0].outcome = Outcome::Crashed;
    std::vector<InputCommand> cmds(2);
    step(w, cmds, r);
    REQUIRE(w.match.over);
    const int e = enemy(w, r, 300.0f, 500.0f);
    static_cast<void>(e);
    cmds[1].guns = true;
    fly_bots(w, r, cmds);
    CHECK(cmds[1].turn == 0);
    CHECK_FALSE(cmds[1].guns);
    // The bot shot down now: its row doesn't change under the end.
    w.bodies[1].outcome = Outcome::ShotDown;
    fly(w, r, 1.0f);
    CHECK(w.seats[1].deaths == 0);
    CHECK(w.seats[1].state == SeatState::Flying);
}

TEST_CASE("A Hunter goes for the nearest enemy; with none up it forms up on a player") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{BotBehaviour::Hunter, BotSkill::Ace, 0});
    fly(w, r, 1.0f);
    CHECK(w.seats[1].brain.duty == Duty::Cover); // none up: on your wing (owner)
    CHECK(w.seats[1].brain.ward == 0);
    CHECK(w.seats[1].pays == -1);
    const int near = enemy(w, r, 600.0f, 1200.0f);
    const int far = enemy(w, r, -4000.0f, 6000.0f);
    w.bodies[static_cast<std::size_t>(near)].unhurt = true; // (it stays up to be chased)
    const float was = apart(w, 1, near);
    fly(w, r, 3.0f);
    CHECK(w.seats[1].brain.duty == Duty::Hunt);
    CHECK(w.seats[1].brain.target == near);
    CHECK(w.seats[1].brain.target != far);
    CHECK(apart(w, 1, near) < was);
}

TEST_CASE("A Wingman, then hunter, hunts while its player is off the air") {
    Rules r;
    World w = game(r, 3);
    seat_bot(w, r, 2, BotSetup{BotBehaviour::WingmanThenHunter, BotSkill::Seasoned, 0});
    const int e = enemy(w, r, 600.0f, 1500.0f);
    w.bodies[static_cast<std::size_t>(e)].unhurt = true;
    fly(w, r, 0.5f);
    CHECK(w.seats[2].brain.duty == Duty::Cover); // on your wing
    CHECK(w.seats[2].pays == 0);
    // You land: it hunts.
    w.seats[0].state = SeatState::AtBase;
    w.seats[0].timer_s = 300.0f;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    fly(w, r, 0.5f);
    CHECK(w.seats[2].brain.duty == Duty::Hunt);
    CHECK(w.seats[2].pays == -1);
    // A plain Wingman guards the other player meanwhile, and pays them.
    seat_bot(w, r, 2, BotSetup{BotBehaviour::Wingman, BotSkill::Seasoned, 0});
    fly(w, r, 0.5f);
    CHECK(w.seats[2].brain.duty == Duty::Cover);
    CHECK(w.seats[2].brain.ward == 1);
    CHECK(w.seats[2].pays == 1);
    // A bot whose player has left hunts.
    seat_bot(w, r, 2, BotSetup{BotBehaviour::Wingman, BotSkill::Seasoned, -1});
    fly(w, r, 0.5f);
    CHECK(w.seats[2].brain.duty == Duty::Hunt);
}

TEST_CASE("A low bot lands while the runway is open, and takes off after the Runway Time") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    w.bodies[1].fuel = 0.1f;
    REQUIRE(bot_low(w, r, 1));
    bool landed = false;
    for (int t = 0; t < 40 * kTicksPerSecond && !landed; ++t) {
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        step(w, cmds, r);
        landed = has_event(w, EventKind::SeatLanded, 1);
    }
    REQUIRE(landed);
    CHECK(w.seats[1].state == SeatState::AtBase);
    fly(w, r, static_cast<float>(w.match.rules.runway_time_s) + 1.0f);
    CHECK(w.seats[1].state == SeatState::Flying);
    CHECK_FALSE(bot_low(w, r, 1)); // full tanks again
}

TEST_CASE("Out of rounds with the runway shut, a bot keeps by a player, guns cold") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{BotBehaviour::Hunter, BotSkill::Seasoned, 0});
    for (GunState& g : w.bodies[1].loadout.guns) {
        g.rounds = 0;
    }
    w.base.closed_s = 120.0f;
    const int e = enemy(w, r, 200.0f, 400.0f);
    w.bodies[static_cast<std::size_t>(e)].unhurt = true;
    std::vector<InputCommand> cmds(2);
    fly_bots(w, r, cmds);
    CHECK(w.seats[1].brain.hold_fire);
    CHECK(w.seats[1].brain.duty == Duty::Cover);
    CHECK(w.seats[1].brain.ward == 0);
    CHECK_FALSE(cmds[1].guns);
}

TEST_CASE("A bot shot down comes back by the Life Rule, never under Permadeath") {
    {
        Rules r;
        World w = game(r, 2);
        seat_bot(w, r, 1, BotSetup{});
        w.match.rules.life = LifeRule::Instant;
        w.bodies[1].outcome = Outcome::Crashed;
        fly(w, r, 2.0f * kTickSeconds);
        CHECK(w.seats[1].state == SeatState::Flying);
        CHECK(w.seats[1].deaths == 1);
    }
    {
        Rules r;
        World w = game(r, 2);
        seat_bot(w, r, 1, BotSetup{});
        w.match.rules.life = LifeRule::Permadeath;
        w.bodies[1].outcome = Outcome::Crashed;
        fly(w, r, 30.0f);
        CHECK(w.seats[1].state == SeatState::Down);
        CHECK_FALSE(w.match.over); // you still fly
    }
}

TEST_CASE("Without bots, fly_bots changes nothing") {
    Rules r;
    World w = game(r, 2);
    std::vector<InputCommand> cmds(2);
    cmds[0].turn = 50;
    cmds[1].guns = true;
    fly_bots(w, r, cmds);
    CHECK(cmds[0].turn == 50);
    CHECK(cmds[1].guns);
    World alone;
    std::vector<InputCommand> one(1);
    fly_bots(alone, r, one); // singleplayer: no seats, nothing to do
    CHECK(one[0].turn == 0);
}

// --- A player joins into a bot's seat (#361 step 3C) ---

TEST_CASE("A player into a bot's seat: its plane flies on off the seat, the seat theirs") {
    Rules r;
    World w = game(r, 3);
    seat_bot(w, r, 2, BotSetup{});
    const Body was = w.bodies[2];
    const int loose = displace_bot(w, r, 2);
    REQUIRE(loose == 3); // a body of its own, after the seats'
    CHECK(w.seats[2].state == SeatState::Empty);
    CHECK_FALSE(w.seats[2].bot);
    CHECK(w.bodies[2].outcome != Outcome::Flying); // the seat's own, parked
    const Body& b = w.bodies[3];
    CHECK(b.outcome == Outcome::Flying);
    CHECK(b.x == was.x);
    CHECK(b.y == was.y);
    CHECK(b.type == was.type);
    CHECK(b.look == Look::Plain);
    REQUIRE(w.pilots.size() == 1);
    CHECK(w.pilots[0].bot);
    CHECK(w.pilots[0].friendly);
    CHECK(w.pilots[0].bot_seat == 2);
    CHECK_FALSE(w.pilots[0].leaving);
    CHECK(team_of(w, loose) == Team::Escort); // a teammate, never an enemy or a kill
    // Their seat, in the Hangar: it counts once for the waves; the bot flying on doesn't.
    join_seat(w, 2, true);
    CHECK(w.seats[2].state == SeatState::Joining);
    CHECK(players_in_game(w) == 3);
    // Its orders, as a Hunter's: the nearest enemy.
    const int e = enemy(w, r, 600.0f, 1200.0f);
    w.bodies[static_cast<std::size_t>(e)].unhurt = true;
    std::vector<InputCommand> cmds(3);
    fly_bots(w, r, cmds);
    CHECK(w.pilots[0].duty == Duty::Hunt);
    CHECK(w.pilots[0].target == e);
    // The escort sent home after an SOS isn't it.
    w.base.escort_leave_s = 0.01f;
    step(w, cmds, r);
    CHECK_FALSE(w.pilots[0].leaving);
    // A bot not flying: nothing flies on. A player's seat: nothing at all.
    World v = game(r, 2);
    seat_bot(v, r, 1, BotSetup{});
    v.seats[1].state = SeatState::Down;
    CHECK(displace_bot(v, r, 1) == -1);
    CHECK(v.seats[1].state == SeatState::Empty);
    CHECK(v.pilots.empty());
    CHECK(displace_bot(v, r, 0) == -1);
    CHECK(v.seats[0].state == SeatState::Flying);
}

TEST_CASE("When its seat's player takes off, the bot turns neutral: home, and no enemy's target") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    const int loose = displace_bot(w, r, 1);
    REQUIRE(loose >= 0);
    join_seat(w, 1, false); // out of the Hangar: they take off at once (no wave up)
    std::vector<InputCommand> cmds(2);
    step(w, cmds, r);
    REQUIRE(w.seats[1].state == SeatState::Flying);
    REQUIRE(w.pilots.size() == 1);
    CHECK(w.pilots[0].leaving);
    // An enemy beside it doesn't pick it: a player instead.
    Body& home = w.bodies[static_cast<std::size_t>(loose)];
    const int foe = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, home.x + 100.0f, home.y + 100.0f,
                  home.z, 180.0f);
    Pilot& enemy_pilot = w.pilots.back();
    REQUIRE(enemy_pilot.body == foe);
    static_cast<void>(ai_command(enemy_pilot, w, r, w.rng));
    CHECK(enemy_pilot.target != loose);
    CHECK(seat_of(w, enemy_pilot.target) >= 0);
    // Shot down on its way: nothing comes of it.
    World v = game(r, 2);
    seat_bot(v, r, 1, BotSetup{});
    const int down = displace_bot(v, r, 1);
    join_seat(v, 1, false);
    step(v, cmds, r);
    v.bodies[static_cast<std::size_t>(down)].outcome = Outcome::ShotDown;
    step(v, cmds, r);
    CHECK_FALSE(std::any_of(v.events.begin(), v.events.end(), [down](const Event& e) {
        return (e.kind == EventKind::EnemyDown || e.kind == EventKind::PlayerDown) && e.who == down;
    }));
    CHECK(v.seats[1].deaths == 0);
}

TEST_CASE("A neutral bot flies home over the south edge, and is gone") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    const int loose = displace_bot(w, r, 1);
    join_seat(w, 1, false);
    bool gone = false;
    for (int t = 0; t < 60 * kTicksPerSecond && !gone; ++t) {
        std::vector<InputCommand> cmds(2);
        fly_bots(w, r, cmds);
        step(w, cmds, r);
        gone = w.bodies[static_cast<std::size_t>(loose)].outcome == Outcome::ReturnedHome;
    }
    CHECK(gone);
}

TEST_CASE("Its player leaves before ever taking off: the bot simply carries on in its seat") {
    Rules r;
    World w = game(r, 2);
    const BotSetup hunter{BotBehaviour::Hunter, BotSkill::Ace, 0};
    seat_bot(w, r, 1, hunter);
    w.seats[1].tally.fighters = 5; // its row so far
    w.seats[1].deaths = 1;
    const Seat kept = w.seats[1];
    const int loose = displace_bot(w, r, 1);
    CHECK(w.bodies[static_cast<std::size_t>(loose)].fit == -1); // stock while it flies on
    join_seat(w, 1, true);                                      // in the Hangar
    fly(w, r, 1.0f);                                            // the bot flies on meanwhile
    const Body flying = w.bodies[static_cast<std::size_t>(loose)];
    leave_seat(w, r, 1);
    REQUIRE(w.seats[1].state == SeatState::Empty);
    bot_back(w, r, 1, hunter, kept, false);
    CHECK(w.seats[1].bot);
    CHECK(w.seats[1].state == SeatState::Flying);
    CHECK(w.seats[1].setup == hunter);
    CHECK(w.seats[1].tally.fighters == 5); // its scoreboard row as it was
    CHECK(w.seats[1].deaths == 1);
    CHECK(w.bodies[1].outcome == Outcome::Flying);
    CHECK(w.bodies[1].x == doctest::Approx(flying.x)); // its own plane, where it was
    CHECK(w.bodies[static_cast<std::size_t>(loose)].outcome == Outcome::ReturnedHome);
    CHECK(std::none_of(w.pilots.begin(), w.pilots.end(),
                       [](const Pilot& p) { return p.bot && !p.leaving; }));
}

TEST_CASE("Its player leaves before taking off, the bot at base when they came: still at base") {
    Rules r;
    World w = game(r, 2);
    w.match.rules.life = LifeRule::Permadeath; // (never "down for good" for a bot that wasn't)
    seat_bot(w, r, 1, BotSetup{});
    w.seats[1].state = SeatState::AtBase;
    w.seats[1].timer_s = 12.0f;
    w.bodies[1].outcome = Outcome::ReturnedHome;
    const Seat kept = w.seats[1];
    CHECK(displace_bot(w, r, 1) == -1); // nothing flies on
    join_seat(w, 1, true);
    leave_seat(w, r, 1);
    bot_back(w, r, 1, BotSetup{}, kept, false);
    CHECK(w.seats[1].bot);
    CHECK(w.seats[1].state == SeatState::AtBase);
    CHECK(w.seats[1].timer_s == doctest::Approx(12.0f));
}

TEST_CASE("Its player leaves after taking off: the bot comes back by the Life Rule") {
    const auto back = [](LifeRule life, float seconds) {
        Rules r;
        World w = game(r, 2);
        w.match.rules.life = life;
        seat_bot(w, r, 1, BotSetup{});
        const Seat kept = w.seats[1];
        displace_bot(w, r, 1);
        join_seat(w, 1, false);
        std::vector<InputCommand> cmds(2);
        step(w, cmds, r); // they take off: the bot neutral
        REQUIRE(w.seats[1].state == SeatState::Flying);
        w.seats[1].state = SeatState::AtBase; // landed, then gone: the seat empty at once
        w.bodies[1].outcome = Outcome::ReturnedHome;
        leave_seat(w, r, 1);
        REQUIRE(w.seats[1].state == SeatState::Empty);
        bot_back(w, r, 1, BotSetup{}, kept, true);
        CHECK(w.seats[1].bot);
        CHECK(w.seats[1].state == SeatState::Down); // as if just shot down (owner)
        CHECK(w.seats[1].deaths == 0);
        fly(w, r, seconds);
        return w.seats[1].state;
    };
    CHECK(back(LifeRule::Instant, 0.1f) == SeatState::Flying);
    CHECK(back(LifeRule::TimeDelay, 5.0f) == SeatState::Down); // the Delay: 10 s
    CHECK(back(LifeRule::TimeDelay, 11.0f) == SeatState::Flying);
    CHECK(back(LifeRule::Permadeath, 30.0f) == SeatState::Down); // never under Permadeath
}

TEST_CASE("A bot flying on off its seat: its kills pay the players as a hunter's") {
    const auto paid = [](PointsRule rule) {
        Rules r;
        World w = game(r, 3);
        w.match.rules.points = rule;
        seat_bot(w, r, 2, BotSetup{});
        const int loose = displace_bot(w, r, 2);
        join_seat(w, 2, true); // their seat, in the Hangar: not yet earning
        const int e = static_cast<int>(w.bodies.size());
        spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, 30000.0f, 30000.0f, 200.0f,
                      180.0f);
        w.events.clear();
        w.events.push_back(Event{EventKind::EnemyDown, e, loose, 0.0f, 0.0f, 0.0f, 0.0f});
        seats_score(w, r);
        CHECK(w.match.escort_pot == 0); // not the SOS's escort
        return std::vector<int>{w.seats[0].score.points, w.seats[1].score.points,
                                w.seats[2].score.points};
    };
    const int k = Rules{}.score.fighter_points;
    const int half = static_cast<int>(std::floor(static_cast<float>(k) / 2.0f + 0.5f));
    CHECK(paid(PointsRule::Shared) == std::vector<int>{k, k, 0});
    CHECK(paid(PointsRule::Individual) == std::vector<int>{half, half, 0});
    CHECK(paid(PointsRule::Split) == std::vector<int>{half, half, 0});
}

TEST_CASE("The roster's news: a player in or out, a bot's coming and going none") {
    CHECK(roster_notice("", false, "WREN", false) == "WREN JOINED");
    CHECK(roster_notice("ROBIN", true, "WREN", false) == "WREN JOINED"); // into a bot's seat
    CHECK(roster_notice("WREN", false, "", false) == "WREN LEFT");
    CHECK(roster_notice("WREN", false, "ROBIN", true) == "WREN LEFT"); // its bot back
    CHECK(roster_notice("WREN", false, "KITE", false) == "KITE JOINED");
    CHECK(roster_notice("", false, "ROBIN", true).empty());     // a bot added
    CHECK(roster_notice("ROBIN", true, "", false).empty());     // removed
    CHECK(roster_notice("ROBIN", true, "SWIFT", true).empty()); // renamed
    CHECK(roster_notice("WREN", false, "WREN", false).empty()); // no change
}

TEST_CASE("A loose bot fills no place in the wave, and with nobody up circles the base") {
    Rules r;
    World w = game(r, 2);
    w.seats[0].state = SeatState::AtBase; // every player at base
    w.seats[0].timer_s = 600.0f;
    w.bodies[0].outcome = Outcome::ReturnedHome;
    seat_bot(w, r, 1, BotSetup{});
    const int loose = displace_bot(w, r, 1);
    join_seat(w, 1, true);
    CHECK(enemies_alive(w) == 0); // not one of the wave's planes
    CHECK_FALSE(wave_up(w));
    fly(w, r, 15.0f);
    const Body& b = w.bodies[static_cast<std::size_t>(loose)];
    CHECK(b.outcome == Outcome::Flying);
    CHECK(std::hypot(b.x - static_cast<float>(kMapWidthU) * 0.5f, b.y - r.bots.base_circle_u) <
          1200.0f);
    CHECK(w.pilots[0].target == loose); // nobody to hunt or guard
}

TEST_CASE("Enemies don't take a loose bot for the escort: they go by the players") {
    Rules r;
    World w = game(r, 2);
    seat_bot(w, r, 1, BotSetup{});
    const int loose = displace_bot(w, r, 1);
    join_seat(w, 1, true);
    Body& b = w.bodies[static_cast<std::size_t>(loose)];
    b.x += 3000.0f; // away from you
    const int foe = static_cast<int>(w.bodies.size());
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, b.x + 200.0f, b.y + 200.0f, b.z,
                  180.0f);
    Pilot& enemy_pilot = w.pilots.back();
    REQUIRE(enemy_pilot.body == foe);
    static_cast<void>(ai_command(enemy_pilot, w, r, w.rng));
    CHECK(enemy_pilot.target == 0); // you, the player flying, not the bot beside it
}

TEST_CASE("Flak shoots at a bot flying on, never at a neutral one") {
    const auto looked = [](bool neutral) {
        Rules r;
        World w = game(r, 2);
        seat_bot(w, r, 1, BotSetup{});
        const int loose = displace_bot(w, r, 1);
        join_seat(w, 1, true);
        if (neutral) {
            bots_neutral(w, 1);
        }
        Body& b = w.bodies[static_cast<std::size_t>(loose)];
        b.x += 5000.0f; // far from you
        b.y += 5000.0f;
        b.z = 40.0f; // (a machine gun's reach: 60 u up)
        FlakGun g;
        g.x = b.x;
        g.y = b.y;
        w.flak.guns.push_back(g);
        w.flak.places.emplace_back(); // (a field with guns in it)
        update_flak(w, r);
        return w.flak.guns[0].seen_x == doctest::Approx(b.x);
    };
    CHECK(looked(false));
    CHECK_FALSE(looked(true));
}
