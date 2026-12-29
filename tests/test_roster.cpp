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
#include "core/upgrades.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

using namespace wof;

namespace {

// A made-up line spanning two pages: two pre-war planes and one far past 1945 (the secret one,
// standing in for a late plane).
constexpr std::array<PlaneId, 3> kTwoPages{PlaneId::P12E, PlaneId::P26A, PlaneId::F22A};
// And one all on the 1931-39 page.
constexpr std::array<PlaneId, 3> kOnePage{PlaneId::P12E, PlaneId::P26A, PlaneId::P36A};

std::vector<PlaneId> planes_of(FighterLine line) {
    return {line.begin(), line.end()};
}

} // namespace

TEST_CASE("The UK flies: twelve fighters from the Fury to the Tempest V, and two raiders") {
    CHECK(playable(Nation::UK));
    CHECK(planes_of(fighter_line(Nation::UK)) ==
          std::vector<PlaneId>{PlaneId::Fury1, PlaneId::Gauntlet2, PlaneId::Gladiator1,
                               PlaneId::Hurricane1, PlaneId::Spitfire1, PlaneId::Beaufighter1,
                               PlaneId::Hurricane2c, PlaneId::Spitfire5b, PlaneId::Typhoon1b,
                               PlaneId::Spitfire9, PlaneId::Mosquito6, PlaneId::Tempest5});
    int year = 0;
    for (const PlaneId id : fighter_line(Nation::UK)) {
        CHECK(plane_type(id).nation == Nation::UK);
        CHECK(plane_type(id).year >= year); // in service order
        year = plane_type(id).year;
    }
    CHECK(line_pages(fighter_line(Nation::UK)) == std::vector<int>{0, 1, 2}); // and 1943-45 (#247)
    CHECK(planes_of(bomber_line(Nation::UK)) ==
          std::vector<PlaneId>{PlaneId::Heyford, PlaneId::Blenheim1});
    CHECK(alliance_of(Nation::UK) == Alliance::Allied);
    CHECK(alliance_of(Nation::USSR) == Alliance::Allied);
    CHECK(alliance_of(Nation::Japan) == Alliance::Axis);
    // The plane screen's tabs go round all four.
    CHECK(next_playable(Nation::US, 1) == Nation::Germany);
    CHECK(next_playable(Nation::Germany, 1) == Nation::UK);
    CHECK(next_playable(Nation::UK, 1) == Nation::Japan);
    CHECK(next_playable(Nation::Japan, 1) == Nation::US);
    CHECK(next_playable(Nation::US, -1) == Nation::Japan);
}

TEST_CASE("Japan flies: twelve fighters from the A2N3 to the N1K2-J, and no raiders yet") {
    CHECK(playable(Nation::Japan));
    CHECK(planes_of(fighter_line(Nation::Japan)) ==
          std::vector<PlaneId>{PlaneId::A2N3, PlaneId::Ki10, PlaneId::A5M4, PlaneId::Ki27b,
                               PlaneId::A6M2, PlaneId::Ki43, PlaneId::Ki45, PlaneId::Ki44,
                               PlaneId::Ki61, PlaneId::A6M5, PlaneId::Ki84, PlaneId::N1K2});
    int year = 0;
    for (const PlaneId id : fighter_line(Nation::Japan)) {
        CHECK(plane_type(id).nation == Nation::Japan);
        CHECK(plane_type(id).year >= year); // in service order
        year = plane_type(id).year;
    }
    CHECK(line_pages(fighter_line(Nation::Japan)) == std::vector<int>{0, 1, 2});
    CHECK(bomber_line(Nation::Japan).empty());
    // An Axis nation: it meets the Allies, and never Germany.
    const Foes foes = foes_of(Nation::Japan);
    REQUIRE(foes.count == 2);
    CHECK(foes.nations[0] == Nation::US);
    CHECK(foes.nations[1] == Nation::UK);
    // Its own progress, in the last place, so the other nations keep theirs.
    CHECK(nation_slot(Nation::Japan) == 3);
    CHECK(Progress{}.nations[3].nation == Nation::Japan);
}

TEST_CASE("Japan's progress is saved and read back, and a save from before Japan starts it fresh") {
    Progress g;
    g.nations[3].points = 750;
    g.nations[3].planes[4].owned = true;
    g.nations[3].flying = 4;
    const std::string text = to_progress(g);
    CHECK(text.find("jp.points = 750\n") != std::string::npos);
    CHECK(text.find("jp.flying = a6m2\n") != std::string::npos);
    Progress back;
    std::string errors;
    CHECK(from_progress(text, back, errors));
    CHECK(errors.empty());
    CHECK(back == g);
    Progress old;
    CHECK(from_progress("format = 4\nus.points = 20\nuk.points = 30\n", old, errors));
    CHECK(old.nations[0].points == 20);
    CHECK(old.nations[2].points == 30);
    CHECK(old.nations[3].points == 0);
    CHECK(old.nations[3].planes[0].owned);
}

TEST_CASE("The enemy is picked from the playable nations of the other side") {
    const Foes german = foes_of(Nation::Germany);
    REQUIRE(german.count == 2);
    CHECK(german.nations[0] == Nation::US);
    CHECK(german.nations[1] == Nation::UK);
    REQUIRE(foes_of(Nation::US).count == 2);
    CHECK(foes_of(Nation::US).nations[1] == Nation::Japan);
    CHECK(foes_of(Nation::UK).nations[0] == Nation::Germany);
    Rng a{7};
    Rng b{7};
    // An Allied pilot meets Germany or Japan, never the other Ally.
    int germany = 0;
    int japan = 0;
    for (int i = 0; i < 200; ++i) {
        const Nation met = pick_enemy(i % 2 == 0 ? Nation::US : Nation::UK, a);
        germany += met == Nation::Germany ? 1 : 0;
        japan += met == Nation::Japan ? 1 : 0;
    }
    CHECK(germany + japan == 200);
    CHECK(germany > 60);
    CHECK(japan > 60);
    a = b;
    // A German pilot meets either, the same one for the same seed.
    int us = 0;
    int uk = 0;
    for (std::uint64_t seed = 1; seed <= 64; ++seed) {
        Rng r{seed};
        Rng again{seed};
        const Nation n = pick_enemy(Nation::Germany, r);
        CHECK(pick_enemy(Nation::Germany, again) == n);
        (n == Nation::US ? us : uk) += 1;
    }
    CHECK(us > 10);
    CHECK(uk > 10);
}

TEST_CASE("A line is split into pages by year, and only pages with planes show") {
    CHECK(line_page(1931) == 0);
    CHECK(line_page(1939) == 0);
    CHECK(line_page(1940) == 1);
    CHECK(line_page(1942) == 1);
    CHECK(line_page(1943) == 2);
    CHECK(std::string(page_name(1)) == "1940-42");
    CHECK(line_pages(fighter_line(Nation::US)) == std::vector<int>{0, 1, 2}); // with 1943-45 (#247)
    CHECK(line_pages(kTwoPages) == std::vector<int>{0, 2});
    CHECK(page_steps(kTwoPages, 0) == std::vector<int>{0, 1});
    CHECK(page_steps(kTwoPages, 2) == std::vector<int>{2});
    CHECK(page_steps(kTwoPages, 1).empty());
}

TEST_CASE("With one page there's no page row; with more, it sits under the nation tab") {
    Hangar h = hangar_on(kOnePage, 0);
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
    // Right on the page tab flips it, as before (#298).
    NationProgress n;
    CHECK(two.row == kHangarPage);
    CHECK(hangar_right(two, n, Prices{}) == HangarAction::None);
    CHECK(two.page == 0); // round to the first page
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
    // The Bf 109B came with flaps: no step to buy. The Ar 65E has none: flaps cost points.
    CHECK(ladder_steps(PlaneId::Bf109B, FitPart::Flaps) == 1);
    CHECK(fit_buy_state(n, 2, FitPart::Flaps, 1, p.flaps) == BuyState::Locked);
    CHECK(fit_buy_state(n, 0, FitPart::Flaps, 1, p.flaps) == BuyState::TooDear);
    CHECK(plane_state(n, static_cast<int>(fighter_line(Nation::Germany).size()), p) ==
          BuyState::Locked); // past the end of the line
}

TEST_CASE("An old progress file reads, its upgrades refunded as points (#267)") {
    const std::string old = "us.points = 120\nus.flying = p36a\np12e.owned = 1\np12e.upgrades =\n"
                            "p26a.owned = 0\np36a.owned = 1\np36a.upgrades = sight\n"
                            "de.points = 5\nde.flying = ar65\n";
    Progress g;
    std::string errors;
    const bool read = from_progress(old, g, errors);
    CAPTURE(errors);
    CHECK(read);
    const NationProgress& us = g.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
    // The bomb sight paid 300: back as points, the plane on its factory fits (owner, 2026-12-07).
    CHECK(us.points == 120 + Prices{}.sight);
    CHECK(us.refunded == Prices{}.sight);
    CHECK(us.flying == 2);
    CHECK(us.planes[2].owned);
    CHECK_FALSE(us.planes[1].owned);
    CHECK(us.planes[2].fitted == Outfit{});
    CHECK_FALSE(owns_fit(us.planes[2], FitPart::Sight, 1));
    CHECK(g.nations[static_cast<std::size_t>(nation_slot(Nation::Germany))].points == 5);
    // The UK's progress is kept the same way, by plane id.
    NationProgress& uk = g.nations[static_cast<std::size_t>(nation_slot(Nation::UK))];
    uk.points = 42;
    uk.planes[4].owned = true;
    uk.planes[4].fits[part_index(FitPart::Engine)] = 0b1010; // steps 1 and 3
    uk.planes[4].fitted = outfit_with(FitPart::Engine, 3);
    uk.flying = 4;
    const std::string kept = to_progress(g);
    CHECK(kept.find("format = 4\n") != std::string::npos);
    CHECK(kept.find("uk.flying = spitfire1") != std::string::npos);
    CHECK(kept.find("spitfire1.engine = 1 3\n") != std::string::npos);
    CHECK(kept.find("spitfire1.fitted = engine=3\n") != std::string::npos);
    Progress back;
    std::string none;
    CHECK(from_progress(kept, back, none));
    CAPTURE(none);
    // Format 2 is no refund: read back, it's the same (the refund notice isn't kept).
    for (NationProgress& n : g.nations) {
        n.refunded = 0;
    }
    CHECK(back == g);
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

TEST_CASE("The UK's flak is its own: the Vickers, the pom-pom and the 3-inch 20 cwt") {
    CHECK(std::string(flak_stats(Nation::UK, FlakKind::MachineGun).name) == "Vickers .303 AA");
    CHECK(std::string(flak_stats(Nation::UK, FlakKind::Cannon).name) == "2-pdr pom-pom");
    const FlakStats& heavy = flak_stats(Nation::UK, FlakKind::Heavy);
    CHECK(std::string(heavy.name) == "3-inch 20 cwt");
    // Its heavy gun reaches 16,000 ft, well short of the US and German ones.
    CHECK(heavy.reach_u < flak_stats(Nation::US, FlakKind::Heavy).reach_u);
    CHECK(heavy.reach_u < flak_stats(Nation::Germany, FlakKind::Heavy).reach_u);
    CHECK(flak_stats(Nation::UK, FlakKind::MachineGun).rpm <
          flak_stats(Nation::Germany, FlakKind::MachineGun).rpm);
}

TEST_CASE("The SOS escort flies two steps above yours, the line's last past its end") {
    CHECK(escort_type(PlaneId::P12E) == PlaneId::P36A);
    CHECK(escort_type(PlaneId::P26A) == PlaneId::P40B);
    CHECK(escort_type(PlaneId::P36A) == PlaneId::P40E);
    CHECK(escort_type(PlaneId::F4F4) == PlaneId::P47D);
    CHECK(escort_type(PlaneId::P38F) == PlaneId::F6F3);
    CHECK(escort_type(PlaneId::F4U1D) == PlaneId::P51D);
    CHECK(escort_type(PlaneId::P51D) == PlaneId::P51D);
    CHECK(escort_type(PlaneId::Ar65E) == PlaneId::Bf109B);
    CHECK(escort_type(PlaneId::Bf109E3) == PlaneId::Bf109F4);
    CHECK(escort_type(PlaneId::Fury1) == PlaneId::Gladiator1);
    CHECK(escort_type(PlaneId::Gladiator1) == PlaneId::Spitfire1);
    CHECK(escort_type(PlaneId::Hurricane1) == PlaneId::Beaufighter1);
    CHECK(escort_type(PlaneId::Hurricane2c) == PlaneId::Typhoon1b);
    CHECK(escort_type(PlaneId::F22A) == PlaneId::P51D); // outside the line: the last
    CHECK(escort_type(PlaneId::XWing) == PlaneId::P51D);
    CHECK(escort_type(PlaneId::A2N3) == PlaneId::A5M4);
    CHECK(escort_type(PlaneId::Ki84) == PlaneId::N1K2);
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
    CHECK(range_foes(s, Nation::US).count == 2);
    s.enemy_nation = static_cast<int>(Nation::Germany);
    CHECK(range_fighters(s, Nation::US) == planes_of(fighter_line(Nation::Germany)));
    // Bombers are out for now (#283): training offers none.
    CHECK(range_bombers(s, Nation::US) ==
          (kBombersInGame ? planes_of(bomber_line(Nation::Germany)) : std::vector<PlaneId>{}));
    CHECK(range_choice(static_cast<int>(PlaneId::He51B), range_fighters(s, Nation::US)) ==
          static_cast<int>(PlaneId::He51B));
    CHECK(range_choice(static_cast<int>(PlaneId::P26A), range_fighters(s, Nation::US)) == -1);

    Menu m;
    Settings settings;
    open_training(m, Nation::US);
    CHECK(m.foe_choice); // Germany or Japan: a "their nation" row
    m.row = training_line(m, kTrainFighterPlane);
    CHECK(menu_input(m, MenuInput::Right, settings) == MenuAction::SettingsChanged);
    CHECK(settings.range.fighter_plane == static_cast<int>(PlaneId::Ar65E));
    CHECK(menu_input(m, MenuInput::Left, settings) == MenuAction::SettingsChanged);
    CHECK(settings.range.fighter_plane == -1); // Mixed
    if (kBombersInGame) {
        m.row = training_line(m, kTrainBomberPlane);
        CHECK(menu_input(m, MenuInput::Left, settings) == MenuAction::SettingsChanged);
        CHECK(settings.range.bomber_plane == static_cast<int>(PlaneId::He111B2));
    }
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
    CHECK(s.nation == Nation::UK);
    CHECK_FALSE(from_settings("training.bomber_plane = p12e\n", s, errors)); // not a bomber
}

TEST_CASE("A German pilot's training chooses the nation it fights, and Mixed offers both lines") {
    Menu m;
    open_training(m, Nation::Germany);
    CHECK(m.foe_choice);
    bool has_nation_row = false;
    for (int row = 0; row < menu_rows(m.page, false, true); ++row) {
        has_nation_row = has_nation_row || training_item(m, row) == kTrainEnemyNation;
    }
    CHECK(has_nation_row);
    RangeSetup s; // their nation Mixed
    std::vector<PlaneId> both = planes_of(fighter_line(Nation::US));
    for (const PlaneId id : fighter_line(Nation::UK)) {
        both.push_back(id);
    }
    CHECK(range_fighters(s, Nation::Germany) == both);
    s.enemy_nation = static_cast<int>(Nation::UK);
    CHECK(range_fighters(s, Nation::Germany) == planes_of(fighter_line(Nation::UK)));
    CHECK(range_bombers(s, Nation::Germany) ==
          (kBombersInGame ? planes_of(bomber_line(Nation::UK)) : std::vector<PlaneId>{}));
    // A UK pilot chooses between Germany and Japan.
    Menu uk;
    open_training(uk, Nation::UK);
    CHECK(uk.foe_choice);
    s.enemy_nation = static_cast<int>(Nation::Japan);
    CHECK(range_fighters(s, Nation::UK) == planes_of(fighter_line(Nation::Japan)));
}

TEST_CASE("Names lose their maker, two-word makers too: the Heyford isn't 'Page Heyford'") {
    CHECK(std::string(model_name(PlaneId::P12E)) == "P-12E");
    CHECK(std::string(model_name(PlaneId::He51B)) == "He 51B");
    CHECK(std::string(model_name(PlaneId::Heyford)) == "Heyford");
    CHECK(std::string(model_name(PlaneId::Spitfire1)) == "Spitfire I");
    CHECK(std::string(model_name(PlaneId::Bf109E3)) == "Bf 109E-3");
    CHECK(std::string(model_name(PlaneId::Bf109F4)) == "Bf 109F-4");
    CHECK(std::string(model_name(PlaneId::Fw190A3)) == "Fw 190A-3"); // Focke-Wulf is one word
    CHECK(std::string(model_name(PlaneId::F22A)) == "F-22A Raptor");
    CHECK(std::string(model_name(PlaneId::XWing)) == "XF-77 Starling");
    CHECK(std::string(model_name(PlaneId::Bf110C)) == "Bf 110C");
    CHECK(std::string(model_name(PlaneId::Ju87D)) == "Ju 87D");
}

TEST_CASE("The hangar counts every gun an entry stands for: 8 x .303, then 12") {
    const Rules r;
    // The plane with its GUNS part on `step`.
    const auto fit = [&r](PlaneId id, int step) {
        return pilot_guns(fit_plane(id, outfit_with(FitPart::Guns, step), r.flight, r.damage,
                                    r.scale, r.upgrade));
    };
    const auto rifle = static_cast<std::size_t>(Calibre::Rifle);
    const auto cannon = static_cast<std::size_t>(Calibre::Cannon20);
    CHECK(fit(PlaneId::Hurricane1, 0)[rifle] == 8);
    CHECK(fit(PlaneId::Hurricane1, 1)[cannon] == 4);  // the Sea Hurricane IC's four cannon
    CHECK(fit(PlaneId::Hurricane2c, 1)[rifle] == 12); // the IIB's twelve Brownings
    CHECK(fit(PlaneId::Spitfire1, 0)[rifle] == 8);
    CHECK(fit(PlaneId::Spitfire1, 1)[cannon] == 2); // the IB's two cannon alone
    const auto ib = fit(PlaneId::Spitfire1, 2);     // and with four Brownings
    CHECK(ib[rifle] == 4);
    CHECK(ib[cannon] == 2);
    CHECK(fit(PlaneId::Fury1, 0)[rifle] == 2);
    CHECK(fit(PlaneId::Heyford, 0)[rifle] == 0); // gunners aren't the pilot's
    // Germany's of 1939-42 (#246): the E-3's 2 + 2, then the motor cannon's 2 + 3; the F-4's 2 + 1,
    // then the R1's 2 + 3; the Fw 190A-3's six, 2 + 4, its four entries counting their pairs.
    CHECK(fit(PlaneId::Bf109E3, 0)[rifle] == 2);
    CHECK(fit(PlaneId::Bf109E3, 0)[cannon] == 2);
    CHECK(fit(PlaneId::Bf109E3, 1)[rifle] == 2);
    CHECK(fit(PlaneId::Bf109E3, 1)[cannon] == 3);
    CHECK(fit(PlaneId::Bf109F4, 0)[rifle] == 2);
    CHECK(fit(PlaneId::Bf109F4, 0)[cannon] == 1);
    CHECK(fit(PlaneId::Bf109F4, 1)[rifle] == 2);
    CHECK(fit(PlaneId::Bf109F4, 1)[cannon] == 3);
    CHECK(fit(PlaneId::Fw190A3, 0)[rifle] == 2);
    CHECK(fit(PlaneId::Fw190A3, 0)[cannon] == 4);
    CHECK(fit(PlaneId::Fw190A3, 1)[cannon] == 4);
    // The Bf 110C's 4 x 7.92 mm and 2 x 20 mm (its rear MG 15 is the gunner's), the G-2's cannon
    // pair the same count; the Ju 87D's two wing MG 17s, or the D-5's two cannon.
    CHECK(fit(PlaneId::Bf110C, 0)[rifle] == 4);
    CHECK(fit(PlaneId::Bf110C, 0)[cannon] == 2);
    CHECK(fit(PlaneId::Bf110C, 2)[cannon] == 2);
    CHECK(fit(PlaneId::Ju87D, 0)[rifle] == 2);
    const auto d5 = fit(PlaneId::Ju87D, 2);
    CHECK(d5[rifle] == 0);
    CHECK(d5[cannon] == 2);
}

TEST_CASE("The UK's flak has the owner's approved figures") {
    const auto same = [](const FlakStats& s, float rpm, float damage, float reach, float range,
                         float hp, float speed, float burst) {
        CHECK(s.rpm == rpm);
        CHECK(s.damage == damage);
        CHECK(s.reach_u == reach);
        CHECK(s.range_u == range);
        CHECK(s.hp == hp);
        CHECK(s.speed_u_s == speed);
        CHECK(s.burst_u == burst);
    };
    same(flak_stats(Nation::UK, FlakKind::MachineGun), 475.0f, 1.0f, 60.0f, 180.0f, 20.0f, 360.0f,
         0.0f);
    same(flak_stats(Nation::UK, FlakKind::Cannon), 96.0f, 15.0f, 102.0f, 240.0f, 30.0f, 340.0f,
         0.0f);
    same(flak_stats(Nation::UK, FlakKind::Heavy), 17.0f, 13.0f, 320.0f, 400.0f, 45.0f, 400.0f,
         15.0f);
    // Japan's (design/planes.md, Japan's guns).
    same(flak_stats(Nation::Japan, FlakKind::MachineGun), 450.0f, 2.5f, 66.0f, 180.0f, 20.0f,
         380.0f, 0.0f);
    same(flak_stats(Nation::Japan, FlakKind::Cannon), 120.0f, 8.0f, 70.0f, 240.0f, 30.0f, 340.0f,
         0.0f);
    same(flak_stats(Nation::Japan, FlakKind::Heavy), 18.0f, 13.0f, 476.0f, 400.0f, 45.0f, 400.0f,
         15.0f);
}

TEST_CASE("A UK pilot, and a German pilot's UK training enemy, are saved and read back") {
    Settings s;
    s.nation = Nation::UK;
    s.range.enemy_nation = static_cast<int>(Nation::UK);
    s.range.fighter_plane = static_cast<int>(PlaneId::Spitfire1);
    s.range.bomber_plane = static_cast<int>(PlaneId::Heyford);
    const std::string text = to_settings(s);
    CHECK(text.find("nation = uk") != std::string::npos);
    Settings back;
    std::string errors;
    CHECK(from_settings(text, back, errors));
    CAPTURE(errors);
    CHECK(back.nation == Nation::UK);
    CHECK(back.range.enemy_nation == static_cast<int>(Nation::UK));
    CHECK(back.range.fighter_plane == static_cast<int>(PlaneId::Spitfire1));
    CHECK(back.range.bomber_plane == static_cast<int>(PlaneId::Heyford));
}
