#include "core/dither.hpp"

#include <cstddef>
#include <set>
#include <utility>

#include <doctest/doctest.h>

using namespace wof;

namespace {

std::set<std::pair<int, int>> drawn(int cx, int cy, float radius, float cover, int ax = 0,
                                    int ay = 0) {
    std::set<std::pair<int, int>> out;
    ribbon_pixels(cx, cy, radius, cover, ax, ay,
                  [&out](int x, int y, bool) { out.insert({x, y}); });
    return out;
}

} // namespace

TEST_CASE("The dither pattern has sixteen even steps, repeating every four pixels") {
    std::set<float> seen;
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            seen.insert(dither_threshold(x, y));
            CHECK(dither_threshold(x + 4, y - 4) == dither_threshold(x, y));
        }
    }
    CHECK(seen.size() == 16u);
    CHECK(*seen.begin() > 0.0f);
    CHECK(*seen.rbegin() < 1.0f);
}

TEST_CASE("A ribbon's puff grows and thins as it ages, and heavier smoke is bigger") {
    CHECK(ribbon_puff(0.0f, 1.0f).radius == doctest::Approx(2.5f));
    CHECK(ribbon_puff(1.0f, 1.0f).radius == doctest::Approx(6.5f));
    CHECK(ribbon_puff(0.0f, 1.0f).cover == doctest::Approx(1.0f));
    CHECK(ribbon_puff(1.0f, 1.0f).cover < 0.06f);
    CHECK(ribbon_puff(0.5f, 1.1f).radius > ribbon_puff(0.5f, 0.8f).radius);
    CHECK(ribbon_puff(2.0f, 1.0f).radius == doctest::Approx(6.5f)); // never past its end
}

TEST_CASE("A fresh puff is solid; an old one keeps about its cover's share, in the same places") {
    const auto solid = drawn(20, 20, 6.0f, 1.0f);
    const auto half = drawn(20, 20, 6.0f, 0.5f);
    const auto few = drawn(20, 20, 6.0f, 0.1f);
    CHECK(solid.size() > 100u);
    CHECK(static_cast<float>(half.size()) / static_cast<float>(solid.size()) ==
          doctest::Approx(0.5f).epsilon(0.1));
    CHECK(few.size() < half.size());
    for (const auto& p : few) {
        CHECK(half.count(p) == 1u); // thinning only takes pixels away
    }
}

TEST_CASE("The pattern is fixed to its anchor: moving both moves the same puff") {
    const auto a = drawn(20, 20, 5.0f, 0.4f, 0, 0);
    const auto b = drawn(23, 21, 5.0f, 0.4f, 3, 1);
    REQUIRE(a.size() == b.size());
    for (const auto& [x, y] : a) {
        CHECK(b.count({x + 3, y + 1}) == 1u);
    }
}

TEST_CASE("A fuel ribbon thickens as the leak worsens: a thread at first, never see-through fat") {
    const RibbonPuff light = spray_puff(0.0f, 0.36f); // a quarter of the fuselage gone
    const RibbonPuff heavy = spray_puff(0.0f, 0.8f);  // three quarters
    CHECK(light.radius < 1.0f);                       // one pixel wide at the plane
    CHECK(heavy.radius > 1.7f);
    CHECK(heavy.cover > light.cover);
    for (const float t : {0.0f, 0.5f, 0.9f}) {
        CAPTURE(t);
        const RibbonPuff a = spray_puff(t, 0.36f);
        const RibbonPuff b = spray_puff(t, 0.575f);
        const RibbonPuff c = spray_puff(t, 0.8f);
        CHECK(a.radius < b.radius);
        CHECK(b.radius < c.radius);
        CHECK(c.radius < ribbon_puff(t, 1.0f).radius); // thinner than heavy smoke
    }
    // Over a puff's life the heavy leak draws several times the pixels.
    const auto pixels = [](float strength) {
        std::size_t n = 0;
        for (int i = 0; i < 10; ++i) {
            const RibbonPuff p = spray_puff(static_cast<float>(i) / 10.0f, strength);
            n += drawn(20 + i, 20, p.radius, p.cover).size();
        }
        return n;
    };
    CHECK(pixels(0.8f) > 3u * pixels(0.36f));
}
