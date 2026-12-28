#include <cmath>
#include <string>
#include <vector>

#include "core/fitting.hpp"
#include "core/hangar.hpp"
#include "core/mp_files.hpp"
#include "core/net_msg.hpp"
#include "core/net_sync.hpp"
#include "core/seats.hpp"
#include "core/tuning.hpp"
#include "core/unlocks.hpp"
#include "core/waves.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer saves (design/multiplayer.md, Players, names and saves; #338 PR 6b): the Hangar's
// changes checked on the host, what a save flies, and the late joiner's stop in the Hangar.

namespace {

const Prices kPrices{};
const WeaponParams kWeapons{};

NationProgress& us(Progress& p) {
    return p.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
}

// A fit a plane can take (a part's first step past the factory's), with its price; step 0 if
// there's none.
struct CheapFit {
    FitPart part = FitPart::Engine;
    int step = 0;
    int price = 0;
};
CheapFit cheap_fit(PlaneId plane) {
    for (int part = 0; part < kFitParts; ++part) {
        const auto fp = static_cast<FitPart>(part);
        const int price = fit_price(plane, fp, 1, kPrices, kWeapons);
        Progress p;
        us(p).points = 1'000'000;
        if (buy_fit(us(p), 0, fp, 1, price)) {
            return {fp, 1, price};
        }
    }
    return {};
}

} // namespace

TEST_CASE("The Hangar's changes to a save: what it bought, paid for, and picked from its own") {
    Progress save;
    us(save).points = 20'000;
    Progress wanted = save;
    // Bought the second plane, picked it, and bought and fitted a fit on the first.
    NationProgress& w = us(wanted);
    REQUIRE(buy_plane(w, 1, kPrices));
    w.flying = 1;
    const PlaneId first = fighter_line(Nation::US)[0];
    const CheapFit fit = cheap_fit(first);
    REQUIRE(fit.step > 0);
    REQUIRE(buy_fit(w, 0, fit.part, fit.step, fit.price));
    w.planes[0].fitted.set(fit.part, fit.step);
    REQUIRE(hangar_change(save, wanted, kPrices, kWeapons));
    CHECK(us(save).points == 20'000 - plane_price(1, kPrices) - fit.price);
    CHECK(us(save).planes[1].owned);
    CHECK(us(save).flying == 1);
    CHECK(us(save).planes[0].fitted.at(fit.part) == fit.step);
    CHECK(save == wanted);
    // Nothing new: the same save again is fine.
    CHECK(hangar_change(save, wanted, kPrices, kWeapons));
}

TEST_CASE("A save change the Hangar couldn't make is refused whole, the save untouched") {
    Progress save;
    us(save).points = 5'000;
    const Progress before = save;
    const auto refused = [&](const Progress& wanted) {
        Progress s = save;
        const bool ok = hangar_change(s, wanted, kPrices, kWeapons);
        CHECK(s == before); // untouched
        return !ok;
    };
    {
        Progress w = save; // a plane it can't afford
        us(w).planes[5].owned = true;
        us(w).points -= plane_price(5, kPrices);
        CHECK(refused(w));
    }
    {
        Progress w = save; // flying one it doesn't own
        us(w).flying = 3;
        CHECK(refused(w));
    }
    {
        Progress w = save; // a fit fitted that it doesn't own
        const CheapFit fit = cheap_fit(fighter_line(Nation::US)[0]);
        us(w).planes[0].fitted.set(fit.part, fit.step);
        CHECK(refused(w));
    }
    {
        Progress w = save; // a paint look earned out of thin air
        us(w).planes[0].looks = 0xff;
        us(w).planes[0].look = Look::Ace;
        CHECK(refused(w));
    }
    {
        Progress w = save; // the first plane given up
        us(w).planes[0].owned = false;
        CHECK(refused(w));
    }
    {
        Progress w = save; // another nation's slot claiming another nation
        w.nations[1].nation = Nation::US;
        CHECK(refused(w));
    }
}

TEST_CASE("Armour by zone on a multiplayer save: factory armour off for free, a kit bought once") {
    const FighterLine line = fighter_line(Nation::US);
    bool took_off = false;
    bool bought_kit = false;
    for (std::size_t s = 0; s < line.size(); ++s) {
        const PlaneId plane = line[s];
        for (int z = 0; z < kArmourZones; ++z) {
            const FitPart zone = zone_part(z);
            // The factory's armour taken off: NONE is free, never bought, so the host takes it.
            const int none = armour_none_step(plane, zone);
            if (!took_off && factory_fit(plane, zone, 0) && none > 0) {
                Progress save;
                us(save).planes[s].owned = true;
                Progress wanted = save;
                fit_armour(plane, us(wanted).planes[s].fitted, zone, none);
                REQUIRE(hangar_change(save, wanted, kPrices, kWeapons));
                CHECK(us(save).planes[s].fitted.at(zone) == none);
                CHECK(us(save).points == us(wanted).points);
                took_off = true;
            }
            // A kit covering more than one zone: bought once, owned and fitted in all of them.
            for (int step = 1; !bought_kit && step < ladder_steps(plane, zone); ++step) {
                int covered = 0;
                for (int o = 0; o < kArmourZones; ++o) {
                    covered += kit_step_in(plane, zone, step, zone_part(o)) > 0 ? 1 : 0;
                }
                if (covered < 2) {
                    continue;
                }
                Progress save;
                us(save).points = 1'000'000;
                us(save).planes[s].owned = true;
                Progress wanted = save;
                const int price = fit_price(plane, zone, step, kPrices, kWeapons);
                REQUIRE(buy_fit(us(wanted), static_cast<int>(s), zone, step, price));
                fit_armour(plane, us(wanted).planes[s].fitted, zone, step);
                REQUIRE(hangar_change(save, wanted, kPrices, kWeapons));
                CHECK(us(save).points == 1'000'000 - price);
                CHECK(save == wanted);
                bought_kit = true;
            }
        }
    }
    CHECK(took_off);
    CHECK(bought_kit);
}

TEST_CASE("A save's own paint look and bests stay the host's; it flies the look it owns") {
    Progress save;
    us(save).planes[0].looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Ace));
    us(save).planes[0].best_kills = 7;
    Progress wanted = save;
    us(wanted).planes[0].look = Look::Ace; // owned: picked
    REQUIRE(hangar_change(save, wanted, kPrices, kWeapons));
    CHECK(us(save).planes[0].look == Look::Ace);
    CHECK(us(save).planes[0].best_kills == 7);
    const PlaneId first = fighter_line(Nation::US)[0];
    CHECK(save_look(save, Nation::US) == (has_looks(first) ? Look::Ace : Look::Plain));
    // What it flies: the nation's chosen plane, its fits.
    us(save).planes[0].fitted = Outfit{};
    const Fit f = save_fit(save, Nation::US);
    CHECK(f.type == first);
    CHECK(f.outfit == Outfit{});
    CHECK(save_fit(save, Nation::Germany).type == fighter_line(Nation::Germany)[0]);
}

TEST_CASE("A multiplayer save keeps the nation it flies from") {
    MpSave s;
    s.pilot = "WREN";
    s.key.fill(3);
    s.ip = "192.168.0.50";
    s.nation = Nation::UK;
    us(s.progress).points = 1234;
    MpSave back;
    std::string errors;
    REQUIRE(from_mp_save(to_mp_save(s), back, errors));
    CHECK(errors.empty());
    CHECK(back.nation == Nation::UK);
    CHECK(us(back.progress).points == 1234);
    std::string bad;
    MpSave odd;
    CHECK(from_mp_save("pilot = WREN\nkey = " + std::string(64, 'a') + "\nnation = mars\n", odd,
                       bad));
    CHECK(bad.find("nation") != std::string::npos);
    CHECK(odd.nation == Nation::US);
}

TEST_CASE("A save with a line it can't read is kept, what it could read with it; one without a "
          "key isn't") {
    MpSave s;
    s.pilot = "WREN";
    s.key.fill(5);
    us(s.progress).points = 50;
    const std::string text = to_mp_save(s) + "mystery = 1\n"; // a newer version's line, say
    MpSave back;
    std::string errors;
    CHECK(from_mp_save(text, back, errors));
    CHECK(us(back.progress).points == 50);
    CHECK(back.key == s.key);
    CHECK(errors.find("mystery") != std::string::npos);
    // Without its key, whose it is can't be known: no save.
    MpSave none;
    std::string why;
    CHECK_FALSE(from_mp_save("pilot = WREN\nus.points = 50\n", none, why));
}

TEST_CASE("The save and plane messages come through whole, and bad ones are refused") {
    const SaveText t{Nation::Germany, "format = 3\nus.points = 10\n", 300};
    for (const MsgKind kind : {MsgKind::SaveUpdate, MsgKind::SaveChange}) {
        SaveText back;
        REQUIRE(decode(encode(t, kind), kind, back));
        CHECK(back == t);
        CHECK(back.change == 300);
    }
    CHECK(same_save(t, SaveText{Nation::Germany, t.progress, 7})); // the same, numbered apart
    CHECK_FALSE(same_save(t, SaveText{Nation::UK, t.progress, 300}));
    SaveText wrong;
    CHECK_FALSE(decode(encode(t, MsgKind::SaveUpdate), MsgKind::SaveChange, wrong));
    std::vector<std::uint8_t> bad_nation = encode(t, MsgKind::SaveUpdate);
    bad_nation[1] = static_cast<std::uint8_t>(Nation::USSR); // not on the roster
    CHECK_FALSE(decode(bad_nation, MsgKind::SaveUpdate, wrong));
    // The host's answer to a change it refused (INSUFFICIENT FUNDS, design/coop_saves.md).
    SaveText no = t;
    no.refused = true;
    SaveText back;
    REQUIRE(decode(encode(no, MsgKind::SaveUpdate), MsgKind::SaveUpdate, back));
    CHECK(back.refused);
    CHECK(back == no);
    CHECK(same_save(no, t)); // the same save: refused or not
    REQUIRE(decode(encode(t, MsgKind::SaveUpdate), MsgKind::SaveUpdate, back));
    CHECK_FALSE(back.refused);
    std::vector<std::uint8_t> bad_flag = encode(no, MsgKind::SaveUpdate);
    bad_flag.back() = 2; // neither yes nor no
    CHECK_FALSE(decode(bad_flag, MsgKind::SaveUpdate, wrong));
    std::vector<std::uint8_t> short_one = encode(t, MsgKind::SaveUpdate);
    short_one.pop_back(); // an older game's, without it
    CHECK_FALSE(decode(short_one, MsgKind::SaveUpdate, wrong));
    FitChange f;
    f.seat = 3;
    f.fit.type = PlaneId::Bf109B;
    f.fit.outfit.set(FitPart::Engine, 2);
    FitChange fb;
    REQUIRE(decode(encode(f), fb));
    CHECK(fb == f);
    std::vector<std::uint8_t> far = encode(f);
    far[1] = 200; // no such seat
    CHECK_FALSE(decode(far, fb));
    Request r = Request::TakeOff;
    REQUIRE(decode(encode(Request::HangarDone), r));
    CHECK(r == Request::HangarDone);
}

TEST_CASE("A late joiner in the Hangar is in the game, and takes off only once out of it") {
    Tuning t;
    Rules& rules = t.rules;
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, rules, 2, 0b1u);
    w.waves.enabled = false; // nothing to wait for: a joiner would go at once
    join_seat(w, 1, true);
    CHECK(w.seats[1].state == SeatState::Joining);
    CHECK(w.seats[1].hangar);
    CHECK(players_in_game(w) == 2); // counted from the start (owner, 2026-12-13)
    for (int i = 0; i < 30; ++i) {
        step(w, std::vector<InputCommand>(2), rules);
    }
    CHECK(w.seats[1].state == SeatState::Joining); // still choosing
    leave_hangar(w, 1);
    step(w, std::vector<InputCommand>(2), rules);
    CHECK(w.seats[1].state == SeatState::Flying);
    // A joiner without the Hangar (the default) goes at once, as before.
    World w2;
    start_seats(w2, rules, 2, 0b1u);
    w2.waves.enabled = false;
    join_seat(w2, 1);
    step(w2, std::vector<InputCommand>(2), rules);
    CHECK(w2.seats[1].state == SeatState::Flying);
}

TEST_CASE("A late joiner out of the Hangar waits for the co-op opening to end, then takes off") {
    Tuning t;
    Rules& rules = t.rules;
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, rules, 2, 0b1u);
    w.waves = start_waves(rules, Nation::Germany, 1); // before wave 1: a joiner would go at once
    start_opening(w, 1.0f);                           // but a second of opening is playing
    CHECK(opening_now(w));
    join_seat(w, 1, true);
    leave_hangar(w, 1);
    for (int i = 0; i < 30; ++i) {
        step(w, std::vector<InputCommand>(2), rules);
    }
    CHECK(w.seats[1].state == SeatState::Joining); // out of the Hangar, waiting
    while (opening_now(w)) {
        step(w, std::vector<InputCommand>(2), rules);
    }
    CHECK(w.tick == kTicksPerSecond); // it ends on time
    step(w, std::vector<InputCommand>(2), rules);
    CHECK(w.seats[1].state == SeatState::Flying);
}

TEST_CASE("The co-op opening holds the first wave back by its length, and only the first") {
    Tuning t;
    Rules& rules = t.rules;
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, rules, 1, 0b1u);
    w.waves = start_waves(rules, Nation::Germany, 1);
    start_opening(w, 11.0f);
    CHECK(w.waves.timer_s == doctest::Approx(rules.wave.first_s + 11.0f));
    // Wave 1 sets out the first wave's delay after the opening, not before.
    const auto ticks_of = [](float s) {
        return static_cast<int>(std::lround(s * kTicksPerSecond));
    };
    for (int i = 0; i < ticks_of(11.0f + rules.wave.first_s) - 2; ++i) {
        step(w, std::vector<InputCommand>(1), rules);
    }
    CHECK(w.waves.current == 0);
    for (int i = 0; i < 4; ++i) {
        step(w, std::vector<InputCommand>(1), rules);
    }
    CHECK(w.waves.current == 1);
    // No opening: nothing waits.
    World plain;
    start_seats(plain, rules, 1, 0b1u);
    CHECK_FALSE(opening_now(plain));
}

TEST_CASE("The Hangar on a multiplayer save: PAINT then DONE, no Quit, reset or secret plane") {
    Progress p;
    Hangar h = open_hangar(us(p));
    h.multiplayer = true;
    hangar_secret(h, PlaneId::F22A, true, false); // even unlocked, they aren't offered
    hangar_secret(h, PlaneId::XWing, true, false);
    hangar_point(h, kHangarQuit);
    CHECK(h.row != kHangarQuit);
    hangar_point(h, kHangarSecret);
    CHECK(h.row != kHangarSecret);
    hangar_point(h, kHangarSecret + 1);
    CHECK(h.row != kHangarSecret + 1);
    hangar_point(h, kHangarReset);
    REQUIRE(h.row == kHangarReset);
    const int points = us(p).points;
    CHECK(hangar_select(h, us(p), kPrices) == HangarAction::Paint);
    CHECK(hangar_select(h, us(p), kPrices) == HangarAction::Paint); // never a reset
    CHECK(us(p).points == points);
    // PAINT above DONE (owner, 2026-12-13): down from PAINT is DONE, and down from DONE goes
    // round to the nation tab, past where Quit would be.
    hangar_move(h, 1);
    CHECK(h.row == kHangarFly);
    CHECK(hangar_select(h, us(p), kPrices) == HangarAction::Fly);
    hangar_move(h, 1);
    CHECK(h.row == kHangarNation);
    // Up from PAINT is the last plane of the page.
    hangar_point(h, kHangarReset);
    hangar_move(h, -1);
    CHECK(hangar_row(h.row).kind == HangarKind::Plane);
    CHECK(hangar_buttons(h) == 2);
    CHECK(hangar_button_slot(h, kHangarReset) == 0);
    CHECK(hangar_button_slot(h, kHangarFly) == 1);
    CHECK(hangar_button_slot(h, kHangarQuit) == -1);
    // Singleplayer's are FLY, RULES, RESET PROGRESS, QUIT (owner, #361).
    Hangar sp = open_hangar(us(p));
    CHECK(hangar_buttons(sp) == 4);
    CHECK(hangar_button_slot(sp, kHangarFly) == 0);
    CHECK(hangar_button_slot(sp, kHangarSlotRules) == 1);
    CHECK(hangar_button_slot(sp, kHangarReset) == 2);
    CHECK(hangar_button_slot(sp, kHangarQuit) == 3);
    CHECK(hangar_button_slot(h, kHangarSlotRules) == -1); // the lobby has its own (step 2C)
}

TEST_CASE("The points are the host's own sums: a player's copy can't make them") {
    Progress save;
    us(save).points = 5'000;
    Progress wanted = save;
    us(wanted).points = 50'000; // out of thin air
    REQUIRE(hangar_change(save, wanted, kPrices, kWeapons));
    CHECK(us(save).points == 5'000);
    // A copy a landing's points hadn't reached yet still buys what the host's points afford.
    Progress behind = save;
    us(behind).points = 0;
    us(behind).planes[1].owned = true;
    us(save).points = 5'000; // the host's, banked meanwhile
    REQUIRE(hangar_change(save, behind, kPrices, kWeapons));
    CHECK(us(save).planes[1].owned);
    CHECK(us(save).points == 5'000 - plane_price(1, kPrices));
}

namespace {

World two_seats(Rules& rules) {
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    World w;
    start_seats(w, rules, 2, 0b11u);
    return w;
}

} // namespace

TEST_CASE("BANKED's figures: each save's points for the nation it flies, or the vault (#380)") {
    std::vector<MpSave> saves(3);
    us(saves[0].progress).points = 1450;
    saves[0].progress.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].points = 99;
    saves[1].nation = Nation::Germany; // its nation tab: what it flies and spends
    saves[1].progress.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].points = 2100;
    us(saves[1].progress).points = 7;
    us(saves[2].progress).points = 600;
    // Seat 0 the first save, seat 1 none (a bot's, or not found yet), seat 2 the third, seat 3 the
    // second; seat 4 past the list.
    const std::vector<int> seat_save = {0, -1, 2, 1};
    const Banked b = banked_points(saves, seat_save, 5);
    CHECK(b.seats == std::vector<int>{1450, -1, 600, 2100, -1});
    CHECK(b.vault == -1);
    // Banks Shared: nobody's own, the vault alone (owner).
    const int vault = 3200;
    const Banked shared = banked_points(saves, seat_save, 5, &vault);
    CHECK(shared.seats == std::vector<int>(5, -1));
    CHECK(shared.vault == 3200);
    // A save index out of the list is none.
    CHECK(banked_points(saves, {5}, 1).seats == std::vector<int>{-1});
}

TEST_CASE("A seat's battle tick: its landing banked into the flown plane's nation") {
    Tuning t;
    World w = two_seats(t.rules);
    Progress save;
    w.events.push_back(Event{EventKind::SeatLanded, 1, -1, 0.0f, 0.0f, 0.0f, 1234.0f});
    CHECK(seat_save_tick(save, w, 1, 0));
    CHECK(us(save).points == 1234);
    CHECK_FALSE(seat_save_tick(save, w, 0, 0)); // seat 0 didn't land
    // In another nation's plane, into that nation's points.
    w.bodies[1].type = static_cast<std::uint8_t>(PlaneId::Bf109B);
    CHECK(seat_save_tick(save, w, 1, 0));
    CHECK(save.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].points == 1234);
    CHECK(us(save).points == 1234);
    // A leaving seat (its pilot gone, the seat perhaps another's now), or an empty one: nothing.
    w.seats[1].leaving = true;
    CHECK_FALSE(seat_save_tick(save, w, 1, 0));
    w.seats[1] = Seat{};
    CHECK_FALSE(seat_save_tick(save, w, 1, 0));
    CHECK_FALSE(seat_save_tick(save, w, 7, 0)); // no such seat
}

TEST_CASE("A seat's battle tick: the paint looks its plane earns, by singleplayer's goals") {
    Tuning t;
    World w = two_seats(t.rules);
    Progress save;
    const PlaneId plane = PlaneId::P12E;
    REQUIRE(w.seats[1].state == SeatState::Flying);
    REQUIRE(has_looks(plane));
    // Tour Complete by the waves cleared since its take-off (the host counts them from a late
    // joiner's take-off): one short isn't it.
    (void)seat_save_tick(save, w, 1, tour_goal(plane) - 1); // (its best wave noted)
    CHECK_FALSE(owns_look(us(save).planes[0], Look::Tour));
    CHECK(seat_save_tick(save, w, 1, tour_goal(plane)));
    CHECK(owns_look(us(save).planes[0], Look::Tour));
    w.seats[1].score.fighters = ace_goal(plane);
    CHECK(seat_save_tick(save, w, 1, 0));
    CHECK(owns_look(us(save).planes[0], Look::Ace));
    CHECK(us(save).planes[0].best_kills == ace_goal(plane));
    // Not flying (a joiner, say): nothing judged.
    Progress other;
    w.seats[1].state = SeatState::Joining;
    CHECK_FALSE(seat_save_tick(other, w, 1, 0));
}

TEST_CASE("Under any game rules a seat banks, and earns its looks and bests (#389)") {
    Tuning t;
    World w = two_seats(t.rules);
    // Easier rules than the defaults: they used to stop the looks (Red-Settings, removed #389).
    w.match.rules.waves = WaveScaling::Quarter;
    w.match.rules.collisions = Collisions::Off;
    w.match.rules.runway = RunwayUsage::Open;
    const PlaneId plane = PlaneId::P12E;
    REQUIRE(has_looks(plane));
    Progress save;
    w.seats[1].score.fighters = ace_goal(plane);
    w.events.push_back(Event{EventKind::SeatLanded, 1, -1, 0.0f, 0.0f, 0.0f, 500.0f});
    CHECK(seat_save_tick(save, w, 1, tour_goal(plane)));
    CHECK(us(save).points == 500); // banked
    CHECK(owns_look(us(save).planes[0], Look::Ace));
    CHECK(owns_look(us(save).planes[0], Look::Tour));
    CHECK(us(save).planes[0].best_kills == ace_goal(plane));
    CHECK(us(save).planes[0].best_wave == tour_goal(plane));
}

// --- Banks Shared: the co-op save's vault (design/coop_saves.md, #361 step F2) ---

TEST_CASE("Under Banks Shared a landing banks into the vault, not the save") {
    Tuning t;
    World w = two_seats(t.rules);
    Progress save;
    us(save).points = 40; // from before (Individual): left as it is
    int vault = 100;
    w.events.push_back(Event{EventKind::SeatLanded, 1, -1, 0.0f, 0.0f, 0.0f, 1234.0f});
    CHECK(seat_save_tick(save, w, 1, 0, &vault));
    CHECK(vault == 1334);
    CHECK(us(save).points == 40);
    CHECK_FALSE(seat_save_tick(save, w, 0, 0, &vault)); // seat 0 didn't land
    CHECK(vault == 1334);
}

TEST_CASE("A player's copy under Banks Shared shows the vault on every nation's tab") {
    Progress save;
    us(save).points = 40;
    save.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].points = 7;
    us(save).planes[1].owned = true;
    const Progress view = vault_view(save, 2'500);
    for (const NationProgress& n : view.nations) {
        CHECK(n.points == 2'500);
    }
    CHECK(view.nations[static_cast<std::size_t>(nation_slot(Nation::US))].planes[1].owned);
    // Bought on one tab, the Hangar takes the vault down on every tab (the lowest).
    Progress shown = view;
    us(shown).points -= 900;
    CHECK(even_vault(shown));
    for (const NationProgress& n : shown.nations) {
        CHECK(n.points == 1'600);
    }
    CHECK_FALSE(even_vault(shown)); // already even
}

TEST_CASE("Hangar changes under Banks Shared are paid from the vault; the save keeps its points") {
    Progress save;
    us(save).points = 40;
    int vault = 20'000;
    // As the player's Hangar sends it: the vault's view, a plane bought and a fit, then evened.
    Progress wanted = vault_view(save, vault);
    NationProgress& w = us(wanted);
    REQUIRE(buy_plane(w, 1, kPrices));
    w.flying = 1;
    const CheapFit fit = cheap_fit(fighter_line(Nation::US)[0]);
    REQUIRE(fit.step > 0);
    REQUIRE(buy_fit(w, 0, fit.part, fit.step, fit.price));
    w.planes[0].fitted.set(fit.part, fit.step);
    (void)even_vault(wanted);
    REQUIRE(hangar_change_from_vault(save, wanted, kPrices, kWeapons, vault));
    CHECK(vault == 20'000 - plane_price(1, kPrices) - fit.price);
    CHECK(us(save).points == 40); // the save's own, untouched
    CHECK(us(save).planes[1].owned);
    CHECK(us(save).flying == 1);
    CHECK(us(save).planes[0].fitted.at(fit.part) == fit.step);
}

TEST_CASE(
    "Banks Shared: tabs together can't spend more than the vault; a refusal changes nothing") {
    Progress save;
    const int price = plane_price(1, kPrices);
    int vault = price + price / 2; // one plane's worth and a half
    // The second plane bought on two tabs: each affordable alone, not both together.
    Progress wanted = vault_view(save, vault);
    for (const Nation n : {Nation::US, Nation::Germany}) {
        NationProgress& tab = wanted.nations[static_cast<std::size_t>(nation_slot(n))];
        REQUIRE(plane_price(1, kPrices) <= tab.points);
        REQUIRE(buy_plane(tab, 1, kPrices));
    }
    const Progress before = save;
    CHECK_FALSE(hangar_change_from_vault(save, wanted, kPrices, kWeapons, vault));
    CHECK(vault == price + price / 2);
    CHECK(save == before);
    // One of them is fine.
    Progress one = vault_view(save, vault);
    REQUIRE(buy_plane(us(one), 1, kPrices));
    REQUIRE(hangar_change_from_vault(save, one, kPrices, kWeapons, vault));
    CHECK(vault == price / 2);
    // Anything hangar_change refuses (a plane not paid for, say) is refused here too.
    Progress unpaid = vault_view(save, 0);
    unpaid.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].planes[1].owned = true;
    unpaid.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].flying = 1;
    int empty = 0;
    const Progress kept = save;
    CHECK_FALSE(hangar_change_from_vault(save, unpaid, kPrices, kWeapons, empty));
    CHECK(empty == 0);
    CHECK(save == kept);
}

TEST_CASE("Banks Shared: the host's vault, not the copy's, pays; exactly all of it is fine") {
    const int price = plane_price(1, kPrices);
    Progress save;
    // A copy showing more than the vault holds (a modified game, or a teammate spent it first).
    int vault = price - 1;
    Progress rich = vault_view(save, 1'000'000);
    REQUIRE(buy_plane(us(rich), 1, kPrices));
    CHECK_FALSE(hangar_change_from_vault(save, rich, kPrices, kWeapons, vault));
    CHECK(vault == price - 1);
    CHECK_FALSE(us(save).planes[1].owned);
    // A copy behind the vault (a landing banked meanwhile): the purchase goes through, at the
    // host's price, and spending exactly what it holds is fine.
    vault = price;
    Progress behind = vault_view(save, 0);
    us(behind).planes[1].owned = true;
    REQUIRE(hangar_change_from_vault(save, behind, kPrices, kWeapons, vault));
    CHECK(vault == 0);
    CHECK(us(save).planes[1].owned);
}

TEST_CASE("Banks Shared: a plane on one tab and a fit on another cost their sum") {
    Progress save;
    const CheapFit fit = cheap_fit(fighter_line(Nation::US)[0]);
    REQUIRE(fit.step > 0);
    const int price = plane_price(1, kPrices);
    int vault = price + fit.price + 5;
    Progress wanted = vault_view(save, vault);
    REQUIRE(buy_fit(us(wanted), 0, fit.part, fit.step, fit.price));
    NationProgress& de = wanted.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))];
    REQUIRE(buy_plane(de, 1, kPrices));
    REQUIRE(hangar_change_from_vault(save, wanted, kPrices, kWeapons, vault));
    CHECK(vault == 5);
    CHECK(save.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].planes[1].owned);
    CHECK(owns_fit(us(save).planes[0], fit.part, fit.step));
}

TEST_CASE("Banks Shared: two landings in one tick, in two nations' planes, both go to the vault") {
    Tuning t;
    World w = two_seats(t.rules);
    w.bodies[1].type = static_cast<std::uint8_t>(PlaneId::Bf109B);
    Progress first;
    Progress second;
    int vault = 0;
    w.events.push_back(Event{EventKind::SeatLanded, 0, -1, 0.0f, 0.0f, 0.0f, 300.0f});
    w.events.push_back(Event{EventKind::SeatLanded, 1, -1, 0.0f, 0.0f, 0.0f, 700.0f});
    CHECK(seat_save_tick(first, w, 0, 0, &vault));
    CHECK(seat_save_tick(second, w, 1, 0, &vault));
    CHECK(vault == 1'000);
    for (const Progress* p : {&first, &second}) {
        for (const NationProgress& n : p->nations) {
            CHECK(n.points == 0);
        }
    }
}
