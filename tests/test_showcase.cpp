#include "core/showcase.hpp"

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
    showcase_move(s, g, 1);
    CHECK(s.plane == 0); // round again
    showcase_move(s, g, -1);
    CHECK(s.plane == 2);
    // The mouse can't light a plane you don't own either.
    showcase_point_plane(s, g, 1);
    CHECK(s.plane == 2);
    showcase_point_plane(s, g, 0);
    CHECK(s.plane == 0);
}

TEST_CASE("It opens on the plane you fly; Left and Right change nation") {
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
    // Esc: back to the planes, then out of the Hangar.
    CHECK(showcase_back(s) == ShowcaseAction::None);
    CHECK_FALSE(s.in_looks);
    CHECK(showcase_shown(s, g) == Look::Tour);
    CHECK(showcase_back(s) == ShowcaseAction::Back);
}
