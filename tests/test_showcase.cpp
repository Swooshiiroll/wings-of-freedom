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

TEST_CASE("Selecting a plane shows its looks; only unlocked ones can be equipped (#290)") {
    Progress g;
    PlaneProgress& p12 = us_of(g).planes[0];
    p12.looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Tour));
    Showcase s = open_showcase(g, Nation::US);
    CHECK(showcase_looks(s) == 3);
    CHECK(showcase_select(s, g) == ShowcaseAction::None);
    CHECK(s.in_looks);
    CHECK(s.look == static_cast<int>(Look::Plain)); // on the look it wears
    // The Ace look is locked: it can't be equipped, and the profile keeps the look worn.
    showcase_move(s, g, 1);
    CHECK(s.look == static_cast<int>(Look::Ace));
    CHECK(showcase_shown(s, g) == Look::Plain);
    CHECK(showcase_select(s, g) == ShowcaseAction::None);
    CHECK(p12.look == Look::Plain);
    // The Tour Complete look is unlocked: shown as you light it, and equipped for the save.
    showcase_move(s, g, 1);
    CHECK(showcase_shown(s, g) == Look::Tour);
    CHECK(showcase_select(s, g) == ShowcaseAction::Equipped);
    CHECK(p12.look == Look::Tour);
    CHECK(showcase_select(s, g) == ShowcaseAction::None); // already on
    // Esc: back to the planes, then out of the Hangar.
    CHECK(showcase_back(s) == ShowcaseAction::None);
    CHECK_FALSE(s.in_looks);
    CHECK(showcase_shown(s, g) == Look::Tour);
    CHECK(showcase_back(s) == ShowcaseAction::Back);
}
