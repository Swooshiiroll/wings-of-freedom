#include "core/showcase.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include <doctest/doctest.h>

using namespace wof;

namespace {

NationProgress& us_of(Progress& g) {
    return g.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
}

} // namespace

TEST_CASE("The Hangar steps only through the planes you own (#310)") {
    Progress g;
    NationProgress& us = us_of(g);
    us.planes[2].owned = true; // the P-36A, past the P-26A you don't own
    Showcase s = open_showcase(g, Nation::US);
    CHECK(s.plane == 0); // on the plane you fly, the P-12E
    CHECK(showcase_plane(s) == PlaneId::P12E);
    showcase_move(s, g, 1);
    CHECK(s.plane == 2); // past the P-26A
    // Round through BACK and the nation row (#383).
    showcase_move(s, g, 1);
    CHECK(s.row == ShowcaseRow::Back);
    CHECK(s.plane == 2); // still drawn
    showcase_move(s, g, 1);
    CHECK(s.row == ShowcaseRow::Nation);
    showcase_move(s, g, 1);
    CHECK(s.row == ShowcaseRow::Planes);
    CHECK(s.plane == 0); // the first plane
    showcase_move(s, g, -1);
    CHECK(s.row == ShowcaseRow::Nation);
    showcase_move(s, g, -1);
    CHECK(s.row == ShowcaseRow::Back);
    showcase_move(s, g, -1);
    CHECK(s.row == ShowcaseRow::Planes);
    CHECK(s.plane == 2); // the last one you own
    // The mouse can't light a plane you don't own either.
    showcase_point_plane(s, g, 1);
    CHECK(s.plane == 2);
    showcase_point_plane(s, g, 0);
    CHECK(s.plane == 0);
}

TEST_CASE("It opens on the plane you fly; Q/E (or the nation row) change nation") {
    Progress g;
    us_of(g).planes[1].owned = true;
    us_of(g).flying = 1;
    Showcase s = open_showcase(g, Nation::US);
    CHECK(showcase_plane(s) == PlaneId::P26A);
    showcase_nation(s, g, 1);
    CHECK(s.nation != nation_slot(Nation::US));
    CHECK(s.plane == 0);
    showcase_nation(s, g, -1);
    CHECK(s.nation == nation_slot(Nation::US));
    CHECK(showcase_plane(s) == PlaneId::P26A);
}

TEST_CASE("The looks open on the one worn, and those earned come in order (#290)") {
    Progress g;
    PlaneProgress& p12 = us_of(g).planes[0];
    // Wearing Tour Complete, the Ace look not earned: it opens on Tour Complete, row 1.
    p12.looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Tour));
    p12.look = Look::Tour;
    Showcase s = open_showcase(g, Nation::US);
    showcase_select(s, g);
    CHECK(s.look == static_cast<int>(Look::Tour));
    CHECK(showcase_shown(s, g) == Look::Tour);
    showcase_move(s, g, -1);
    CHECK(s.look == static_cast<int>(Look::Plain));
    // All three earned: Plain, Ace, Tour Complete.
    p12.looks = static_cast<std::uint8_t>((1u << static_cast<unsigned>(Look::Ace)) |
                                          (1u << static_cast<unsigned>(Look::Tour)));
    REQUIRE(showcase_looks(s, g) == 3);
    CHECK(showcase_look_at(s, g, 0) == Look::Plain);
    CHECK(showcase_look_at(s, g, 1) == Look::Ace);
    CHECK(showcase_look_at(s, g, 2) == Look::Tour);
}

TEST_CASE("Selecting a plane shows the looks you have; locked ones are hidden (#290)") {
    Progress g;
    PlaneProgress& p12 = us_of(g).planes[0];
    Showcase s = open_showcase(g, Nation::US);
    // Nothing earned: Plain alone.
    CHECK(showcase_looks(s, g) == 1);
    CHECK(showcase_look_at(s, g, 0) == Look::Plain);
    // The Tour Complete look earned, the Ace look not: Plain and Tour Complete.
    p12.looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Tour));
    CHECK(showcase_looks(s, g) == 2);
    CHECK(showcase_look_at(s, g, 1) == Look::Tour);
    CHECK(showcase_look_at(s, g, 2) == Look::Plain); // past the end
    CHECK(showcase_select(s, g) == ShowcaseAction::None);
    CHECK(s.in_looks);
    CHECK(s.look == static_cast<int>(Look::Plain)); // on the look it wears
    // Down skips the locked Ace look: Tour Complete, shown as you light it.
    showcase_move(s, g, 1);
    CHECK(s.look == static_cast<int>(Look::Tour));
    CHECK(showcase_shown(s, g) == Look::Tour);
    showcase_move(s, g, 1); // round to Plain
    CHECK(s.look == static_cast<int>(Look::Plain));
    showcase_move(s, g, -1);
    CHECK(s.look == static_cast<int>(Look::Tour));
    // The mouse lights a look by its row.
    showcase_point_look(s, g, 0);
    CHECK(s.look == static_cast<int>(Look::Plain));
    showcase_point_look(s, g, 2); // no third row
    CHECK(s.look == static_cast<int>(Look::Plain));
    showcase_point_look(s, g, 1);
    CHECK(s.look == static_cast<int>(Look::Tour));
    CHECK(showcase_select(s, g) == ShowcaseAction::Equipped);
    CHECK(p12.look == Look::Tour);
    CHECK(showcase_select(s, g) == ShowcaseAction::None); // already on
    // Esc: out of the Hangar from the looks too, as fitting's Esc (#383).
    CHECK(showcase_back(s) == ShowcaseAction::Back);
    CHECK_FALSE(s.in_looks);
    CHECK(showcase_shown(s, g) == Look::Tour);
}

TEST_CASE("The Hangar's keys are the fitting screen's (#383)") {
    Progress g;
    PlaneProgress& p12 = us_of(g).planes[0];
    p12.looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Tour));
    p12.look = Look::Tour;
    Showcase s = open_showcase(g, Nation::US);
    REQUIRE(s.row == ShowcaseRow::Planes);

    SUBCASE("Right opens the lit plane's looks, on the one worn; Left comes back") {
        CHECK(showcase_side(s, g, 1) == ShowcaseAction::None);
        CHECK(s.in_looks);
        CHECK(s.look == static_cast<int>(Look::Tour));
        CHECK(showcase_side(s, g, 1) == ShowcaseAction::None); // Right again: stays
        CHECK(s.in_looks);
        CHECK(showcase_side(s, g, -1) == ShowcaseAction::None);
        CHECK_FALSE(s.in_looks);
        CHECK(s.row == ShowcaseRow::Planes);
    }
    SUBCASE("Left from the planes leaves, as from fitting's parts") {
        CHECK(showcase_side(s, g, -1) == ShowcaseAction::Back);
    }
    SUBCASE("The nation row: Left/Right switch nation, and it stays lit; Enter does nothing") {
        showcase_move(s, g, -1); // Up from the first plane
        REQUIRE(s.row == ShowcaseRow::Nation);
        CHECK(showcase_side(s, g, 1) == ShowcaseAction::None);
        CHECK(s.nation != nation_slot(Nation::US));
        CHECK(s.row == ShowcaseRow::Nation);
        CHECK(showcase_side(s, g, -1) == ShowcaseAction::None);
        CHECK(s.nation == nation_slot(Nation::US));
        CHECK(showcase_select(s, g) == ShowcaseAction::None);
        CHECK_FALSE(s.in_looks);
    }
    SUBCASE("BACK: Enter or Left leaves, Right does nothing") {
        showcase_move(s, g, 1); // Down from the only plane
        REQUIRE(s.row == ShowcaseRow::Back);
        CHECK(showcase_side(s, g, 1) == ShowcaseAction::None);
        CHECK(showcase_side(s, g, -1) == ShowcaseAction::Back);
        CHECK(showcase_select(s, g) == ShowcaseAction::Back);
    }
    SUBCASE("Q/E switch nation from the looks too, closing them") {
        showcase_side(s, g, 1);
        REQUIRE(s.in_looks);
        showcase_nation(s, g, 1);
        CHECK_FALSE(s.in_looks);
        CHECK(s.nation != nation_slot(Nation::US));
        CHECK(s.row == ShowcaseRow::Planes);
        CHECK(s.plane == 0); // that nation's flown plane
    }
    SUBCASE("The mouse lights BACK or the nation row, and a plane brings the keys back") {
        showcase_side(s, g, 1);
        showcase_point_row(s, ShowcaseRow::Back);
        CHECK(s.row == ShowcaseRow::Back);
        CHECK_FALSE(s.in_looks);
        showcase_point_row(s, ShowcaseRow::Nation);
        CHECK(s.row == ShowcaseRow::Nation);
        showcase_point_plane(s, g, 0);
        CHECK(s.row == ShowcaseRow::Planes);
        CHECK(showcase_select(s, g) == ShowcaseAction::None); // Enter on it: its looks
        CHECK(s.in_looks);
    }
}

TEST_CASE("The Hangar's side and top views share one scale and fit side by side (#290)") {
    // A P-51D-like plane (25 u long, 29 u span, 8 u tall), a biplane and a P-38-like twin (the
    // widest span), in the 1080p panel and a small one.
    for (const auto& [len, span, tall] :
         {std::array{25.0f, 29.0f, 8.0f}, std::array{18.0f, 23.0f, 7.0f},
          std::array{28.0f, 40.0f, 10.0f}}) {
        for (const auto& [w, h] : {std::array{310, 113}, std::array{200, 60}}) {
            CAPTURE(len);
            CAPTURE(w);
            const ShowcaseFit f = showcase_fit(len, span, tall, w, h);
            CHECK(f.px >= 1);
            // The side view in its share, the top view (span wide, length tall) in the rest.
            CHECK(len * static_cast<float>(f.px) <= static_cast<float>(f.side_w));
            CHECK(span * static_cast<float>(f.px) <= static_cast<float>(w - f.side_w));
            CHECK(std::max(len, tall) * static_cast<float>(f.px) <= static_cast<float>(h));
            // With the margins for the outlines: 24 px across in all, 6 up and down.
            CHECK((len + span) * static_cast<float>(f.px) <= static_cast<float>(w - 24));
            CHECK(std::max(len, tall) * static_cast<float>(f.px) <= static_cast<float>(h - 6));
            // As big as fits: one more pixel to the u wouldn't.
            const auto more = static_cast<float>(f.px + 1);
            CHECK(((len + span) * more > static_cast<float>(w - 24) ||
                   std::max(len, tall) * more > static_cast<float>(h - 6)));
        }
    }
    // Never under one pixel to the u, however small the room.
    CHECK(showcase_fit(25.0f, 29.0f, 8.0f, 10, 10).px == 1);
}
