// The long lines of planes (design/aircraft_roster.md, phase 1: the groundwork).

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <doctest/doctest.h>

#include "core/base.hpp"
#include "core/flak.hpp"
#include "core/hangar.hpp"
#include "core/menu.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"
#include "core/settings.hpp"
#include "core/training.hpp"
#include "core/waves.hpp"

using namespace wof;

namespace {

// A made-up line spanning two pages: two pre-war planes and one far past 1945 (the secret one,
// standing in for a late plane).
constexpr std::array<PlaneId, 3> kTwoPages{PlaneId::P12E, PlaneId::P26A, PlaneId::F22A};

std::vector<PlaneId> planes_of(FighterLine line) {
    return {line.begin(), line.end()};
}

} // namespace

TEST_CASE("The UK is on the roster but can't be played or fought until its planes are built") {
    CHECK_FALSE(playable(Nation::UK));
    CHECK(fighter_line(Nation::UK).empty());
    CHECK(bomber_line(Nation::UK).empty());
    CHECK(playable(Nation::US));
    CHECK(playable(Nation::Germany));
    CHECK(alliance_of(Nation::UK) == Alliance::Allied);
    CHECK(alliance_of(Nation::USSR) == Alliance::Allied);
    CHECK(alliance_of(Nation::Japan) == Alliance::Axis);
    // The plane screen's tabs go round the playable ones.
    CHECK(next_playable(Nation::US, 1) == Nation::Germany);
    CHECK(next_playable(Nation::Germany, 1) == Nation::US);
    CHECK(next_playable(Nation::US, -1) == Nation::Germany);
}

TEST_CASE("The enemy is picked from the playable nations of the other side") {
    const Foes german = foes_of(Nation::Germany);
    REQUIRE(german.count == 1); // the UK joins with its planes
    CHECK(german.nations[0] == Nation::US);
    CHECK(foes_of(Nation::US).nations[0] == Nation::Germany);
    Rng a{7};
    Rng b{7};
    CHECK(pick_enemy(Nation::US, a) == Nation::Germany);
    CHECK(pick_enemy(Nation::Germany, a) == Nation::US);
    CHECK(a.next_u32() == b.next_u32()); // one foe: nothing taken from the rng
}

TEST_CASE("A line is split into pages by year, and only pages with planes show") {
    CHECK(line_page(1931) == 0);
    CHECK(line_page(1939) == 0);
    CHECK(line_page(1940) == 1);
    CHECK(line_page(1942) == 1);
    CHECK(line_page(1943) == 2);
    CHECK(std::string(page_name(1)) == "1940-42");
    CHECK(line_pages(fighter_line(Nation::US)) == std::vector<int>{0});
    CHECK(line_pages(kTwoPages) == std::vector<int>{0, 2});
    CHECK(page_steps(kTwoPages, 0) == std::vector<int>{0, 1});
    CHECK(page_steps(kTwoPages, 2) == std::vector<int>{2});
    CHECK(page_steps(kTwoPages, 1).empty());
}

TEST_CASE("With one page there's no page row; with more, it sits under the nation tab") {
    NationProgress n;
    Hangar h = open_hangar(n);
    hangar_point(h, kHangarPage);
    CHECK(h.row != kHangarPage); // one page: no row
    hangar_move(h, -1);
    CHECK(h.row == kHangarNation);

    Hangar two = hangar_on(kTwoPages, 0);
    CHECK(two.page == 0);
    hangar_move(two, -1);
    CHECK(two.row == kHangarPage);
    hangar_move(two, -1);
    CHECK(two.row == kHangarNation);
    hangar_move(two, 1);
    CHECK(two.row == kHangarPage);
    CHECK(hangar_side(two, 1) == HangarAction::None); // flips to the next page with planes
    CHECK(two.page == 2);
    CHECK(two.step == 2);
    hangar_move(two, 1); // down into its list
    CHECK(two.row == 2);
    hangar_move(two, 1);
    CHECK(two.row == kHangarFly); // that page has one plane
    hangar_point(two, kHangarPage);
    hangar_side(two, 1); // round again to the first page
    CHECK(two.page == 0);
    hangar_page(two, 1); // an empty page can't be shown
    CHECK(two.page == 0);
    hangar_page(two, 2); // a click on its tab
    CHECK(two.page == 2);
    CHECK(hangar_on(kTwoPages, 2).page == 2); // it opens on the page of your plane
}

TEST_CASE("Prices follow the line: the first free, then 3000, 8000, and growing from there") {
    const Prices p;
    CHECK(plane_price(0, p) == 0);
    CHECK(plane_price(1, p) == 3000);
    CHECK(plane_price(2, p) == 8000);
    CHECK(plane_price(3, p) == 10500); // 8000 x 1.3, to the nearest 500
    CHECK(plane_price(4, p) == 13500);
    CHECK(plane_price(11, p) == 85000);
}

TEST_CASE("Any plane is open to buy at its price, whatever else you own") {
    const Prices p;
    NationProgress n{Nation::Germany};
    n.points = 8000;
    CHECK(plane_state(n, 2, p) == BuyState::Open);
    CHECK(buy_plane(n, 2, p));
    CHECK_FALSE(n.planes[1].owned);
    CHECK(n.points == 0);
    // The Bf 109B came with flaps: nothing to buy.
    CHECK(upgrade_state(n, 2, Upgrade::Flaps, p) == BuyState::Owned);
    CHECK(upgrade_state(n, 0, Upgrade::Flaps, p) == BuyState::TooDear);
    CHECK(plane_state(n, 3, p) == BuyState::Locked); // past the end of the line
}

TEST_CASE("An old progress file reads as before") {
    const std::string old = "us.points = 120\nus.flying = p36a\np12e.owned = 1\np12e.upgrades =\n"
                            "p26a.owned = 0\np36a.owned = 1\np36a.upgrades = sight\n"
                            "de.points = 5\nde.flying = ar65\n";
    Progress g;
    std::string errors;
    const bool read = from_progress(old, g, errors);
    CAPTURE(errors);
    CHECK(read);
    const NationProgress& us = g.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
    CHECK(us.points == 120);
    CHECK(us.flying == 2);
    CHECK(us.planes[2].owned);
    CHECK_FALSE(us.planes[1].owned);
    CHECK(has_upgrade(us.planes[2].upgrades, Upgrade::Sight));
    CHECK(g.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].points == 5);
    // A nation with no planes isn't written.
    CHECK(to_progress(g).find("uk.") == std::string::npos);
    // A plane that isn't in any line is reported and passed over; the rest still reads.
    Progress odd;
    std::string complaints;
    CHECK_FALSE(from_progress("spit9.owned = 1\np26a.owned = 1\n", odd, complaints));
    CHECK(odd.nations[0].planes[1].owned);
    CHECK(complaints.find("spit9") != std::string::npos);
}

TEST_CASE("Reset progress keeps the nation: a German tab stays German") {
    NationProgress n{Nation::Germany};
    n.points = 100;
    Hangar h = open_hangar(n);
    hangar_point(h, kHangarReset);
    CHECK(hangar_select(h, n, Prices{}) == HangarAction::None); // asks first
    CHECK(hangar_select(h, n, Prices{}) == HangarAction::Changed);
    CHECK(n == NationProgress{Nation::Germany});
    CHECK(planes_of(open_hangar(n).line) == planes_of(fighter_line(Nation::Germany)));
}

TEST_CASE("The UK's flak is the US's until its own comes with its planes") {
    for (const FlakKind k : {FlakKind::MachineGun, FlakKind::Cannon, FlakKind::Heavy}) {
        CHECK(&flak_stats(Nation::UK, k) == &flak_stats(Nation::US, k));
    }
}

TEST_CASE("The SOS escort flies two steps above yours, the line's last past its end") {
    CHECK(escort_type(PlaneId::P12E) == PlaneId::P36A);
    CHECK(escort_type(PlaneId::P26A) == PlaneId::P36A);
    CHECK(escort_type(PlaneId::P36A) == PlaneId::P36A);
    CHECK(escort_type(PlaneId::Ar65E) == PlaneId::Bf109B);
    CHECK(escort_type(PlaneId::F22A) == PlaneId::P36A); // outside the line: the last
}

TEST_CASE("Enemy tiers climb a long line to its end") {
    const auto span = [](int wave, int size) {
        const TierSpan s = enemy_steps(wave, 4, size);
        return std::pair{s.lo, s.hi};
    };
    CHECK(span(17, 12) == std::pair{3, 4});
    CHECK(span(100, 12) == std::pair{11, 11});
    CHECK(span(100, 1) == std::pair{0, 0});
}

TEST_CASE("Training offers any plane of the enemy line, and any of its bombers, by name") {
    RangeSetup s; // the P-12E against Germany
    CHECK(range_foes(s, Nation::US).count == 1);
    CHECK(range_fighters(s, Nation::US) == planes_of(fighter_line(Nation::Germany)));
    CHECK(range_bombers(s, Nation::US) == planes_of(bomber_line(Nation::Germany)));
    CHECK(range_choice(static_cast<int>(PlaneId::He51B), range_fighters(s, Nation::US)) ==
          static_cast<int>(PlaneId::He51B));
    CHECK(range_choice(static_cast<int>(PlaneId::P26A), range_fighters(s, Nation::US)) == -1);

    Menu m;
    Settings settings;
    open_training(m, Nation::US);
    CHECK_FALSE(m.foe_choice); // one nation to fight: no "their nation" row
    for (int row = 0; row < menu_rows(m.page, false, true); ++row) {
        CHECK(training_item(m, row) != kTrainEnemyNation);
    }
    m.row = training_line(m, kTrainFighterPlane);
    CHECK(menu_input(m, MenuInput::Right, settings) == MenuAction::SettingsChanged);
    CHECK(settings.range.fighter_plane == static_cast<int>(PlaneId::Ar65E));
    CHECK(menu_input(m, MenuInput::Left, settings) == MenuAction::SettingsChanged);
    CHECK(settings.range.fighter_plane == -1); // Mixed
    m.row = training_line(m, kTrainBomberPlane);
    CHECK(menu_input(m, MenuInput::Left, settings) == MenuAction::SettingsChanged);
    CHECK(settings.range.bomber_plane == static_cast<int>(PlaneId::He111B2));
}

TEST_CASE("The settings keep the training planes by id, and drop an old numbered choice") {
    Settings s;
    std::string errors;
    CHECK(from_settings("training.fighter_plane = 2\ntraining.bomber_plane = do23g\n"
                        "training.enemy_nation = de\nnation = uk\n",
                        s, errors));
    CHECK(s.range.fighter_plane == -1); // the old tree step: mixed
    CHECK(s.range.bomber_plane == static_cast<int>(PlaneId::Do23G));
    CHECK(s.range.enemy_nation == static_cast<int>(Nation::Germany));
    CHECK(s.nation == Nation::US); // the UK has no planes yet
    CHECK_FALSE(from_settings("training.bomber_plane = p12e\n", s, errors)); // not a bomber
}
