#include "core/colour.hpp"

#include <array>

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("The average of one colour is that colour, and of none is 0") {
    const std::array<Colour, 1> one{rgb(12, 200, 99, 255)};
    CHECK(average(one) == rgb(12, 200, 99, 255));
    CHECK(average({}) == 0);
}

TEST_CASE("The average takes each channel on its own") {
    const std::array<Colour, 4> block{rgb(0, 0, 0), rgb(100, 200, 40), rgb(100, 0, 40),
                                      rgb(200, 200, 0)};
    CHECK(average(block) == rgb(100, 100, 20));
    const std::array<Colour, 2> blue_red{rgb(0, 0, 255), rgb(255, 0, 0)};
    CHECK(average(blue_red) == rgb(128, 0, 128)); // 127.5 rounds up
}

TEST_CASE("Averaging a block of one colour changes nothing, so a flat field stays flat") {
    const Colour wheat = rgb(196, 168, 92);
    const std::array<Colour, 16> flat{wheat, wheat, wheat, wheat, wheat, wheat, wheat, wheat,
                                      wheat, wheat, wheat, wheat, wheat, wheat, wheat, wheat};
    CHECK(average(flat) == wheat);
}

TEST_CASE("The average of a hard edge sits between the two sides (no sharp 2 px steps)") {
    const Colour field = rgb(98, 140, 70);
    const Colour river = rgb(62, 102, 138);
    // A diagonal edge across a 2x2 block: one pixel river, three field.
    const std::array<Colour, 4> edge{field, field, field, river};
    const Colour mix = average(edge);
    CHECK(mix != field);
    CHECK(mix != river);
    CHECK(((mix >> 16u) & 0xffu) == 89); // 98 - 36 / 4
}
