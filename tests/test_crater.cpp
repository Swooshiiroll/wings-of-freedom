#include "core/crater.hpp"

#include <cmath>

#include <doctest/doctest.h>

using namespace wof;

namespace {

int red(Colour c) {
    return static_cast<int>((c >> 16u) & 0xffu);
}

// The pixel at (x, y), 0 outside.
Colour at(const Picture& p, int x, int y) {
    if (x < 0 || y < 0 || x >= p.w || y >= p.h) {
        return 0;
    }
    return p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                    static_cast<std::size_t>(x)];
}

// Along a ray from the middle (dx, dy are the screen steps per k; the ground distance is 2 k u for
// the two diagonals), the red of the first and the last rim-coloured pixel. The rim is the only
// part brighter than 80 red inside the scorch.
struct RimEnds {
    int inner = 0;
    int outer = 0;
};
RimEnds rim_along(const Picture& p, int dx, int dy) {
    const int mx = p.w / 2;
    const int my = p.h / 2;
    RimEnds e;
    bool seen = false;
    for (int k = 1; k < p.h; ++k) {
        const Colour c = at(p, mx + dx * k, my + dy * k);
        if ((c >> 24u) != 0xffu || red(c) < 80) {
            continue;
        }
        if (!seen) {
            e.inner = red(c);
            seen = true;
        }
        e.outer = red(c);
    }
    return e;
}

} // namespace

TEST_CASE("A crater picture is repeatable, differs by seed and grows with the blast") {
    const Picture a = crater_picture(20.0f, 5);
    const Picture b = crater_picture(20.0f, 5);
    CHECK(a.w == b.w);
    CHECK(a.h == b.h);
    CHECK(a.pixels == b.pixels);
    const Picture other = crater_picture(20.0f, 6);
    CHECK(other.pixels != a.pixels);
    CHECK(a.pixels.size() == static_cast<std::size_t>(a.w) * static_cast<std::size_t>(a.h));
    // A ground circle is a 2:1 ellipse on the screen, and the middle is on the middle pixel.
    CHECK(a.w % 2 == 1);
    CHECK(a.h % 2 == 1);
    CHECK(a.w > 2 * a.h - 8);
    CHECK(a.w < 2 * a.h + 8);
    // Heavier is bigger, roughly in proportion to the radius.
    const Picture small = crater_picture(12.0f, 5);
    const Picture big = crater_picture(34.0f, 5);
    CHECK(small.w < a.w);
    CHECK(a.w < big.w);
    CHECK(big.w > small.w * 2);
}

TEST_CASE("A crater is whole pixels: a dark pit, a rim of earth, clear outside the scorch") {
    const Picture p = crater_picture(34.0f, 3);
    for (const Colour c : p.pixels) {
        CHECK(((c >> 24u) == 0u || (c >> 24u) == 0xffu));
    }
    // The pit is dark and opaque at the middle.
    const Colour middle = at(p, p.w / 2, p.h / 2);
    CHECK((middle >> 24u) == 0xffu);
    CHECK(red(middle) < 70);
    // The corners are clear, and so are the pixels just outside the scorch.
    CHECK(at(p, 0, 0) == 0);
    CHECK(at(p, p.w - 1, p.h - 1) == 0);
    CHECK(at(p, 0, p.h - 1) == 0);
    // Something of each part is drawn: pit, rim, scorch and flecks.
    int dark = 0;
    int earth = 0;
    int scorch = 0;
    for (const Colour c : p.pixels) {
        if ((c >> 24u) == 0u) {
            continue;
        }
        const int r = red(c);
        if (r < 34) {
            ++dark;
        } else if (r >= 80) {
            ++earth;
        } else {
            ++scorch;
        }
    }
    CHECK(dark > 20);
    CHECK(earth > 20);
    CHECK(scorch > 20);
}

TEST_CASE("A crater's rim is lit from the upper left") {
    // On the north-west side the outside of the rim faces the light, so it is brighter than the
    // inside; on the south-east side the inside faces it. Added over several seeds so one
    // crater's wobble can't decide it.
    int nw = 0;
    int se = 0;
    for (std::uint32_t seed = 1; seed <= 8; ++seed) {
        const Picture p = crater_picture(60.0f, seed);
        const RimEnds up = rim_along(p, -2, -1);
        const RimEnds down = rim_along(p, 2, 1);
        nw += up.outer - up.inner;
        se += down.outer - down.inner;
    }
    CHECK(nw > 0);
    CHECK(se < 0);
}

TEST_CASE("A sortie's craters stay, up to the limit, and then the oldest fade away") {
    CraterField f;
    for (int i = 0; i < 60; ++i) {
        f.add(static_cast<float>(i), 0.0f, 20.0f, static_cast<std::uint32_t>(i));
        f.tick(1.0f / 60.0f);
    }
    REQUIRE(f.craters().size() == 60);
    for (const Crater& c : f.craters()) {
        CHECK(CraterField::alpha(c) == doctest::Approx(1.0f));
    }
    // The sixty-first starts the oldest fading; it is gone two seconds on.
    f.add(61.0f, 0.0f, 20.0f, 61);
    REQUIRE(f.craters().size() == 61);
    CHECK(f.craters().front().x == doctest::Approx(0.0f));
    CHECK(CraterField::alpha(f.craters().front()) == doctest::Approx(1.0f));
    CHECK(CraterField::alpha(f.craters().back()) == doctest::Approx(1.0f));
    f.tick(kCraterFadeS * 0.5f);
    CHECK(CraterField::alpha(f.craters().front()) == doctest::Approx(0.5f));
    CHECK(CraterField::alpha(f.craters()[1]) == doctest::Approx(1.0f));
    f.tick(kCraterFadeS * 0.5f);
    REQUIRE(f.craters().size() == 60);
    CHECK(f.craters().front().x == doctest::Approx(1.0f)); // the oldest is gone
    CHECK(f.craters().back().x == doctest::Approx(61.0f));
}

TEST_CASE("The newest crater never fades, and the limit holds however many fall") {
    CraterField f(3);
    for (int i = 0; i < 40; ++i) {
        f.add(static_cast<float>(i), 0.0f, 12.0f, 1);
        int staying = 0;
        for (const Crater& c : f.craters()) {
            staying += c.fading_s < 0.0f ? 1 : 0;
        }
        CHECK(staying <= 3);
        CHECK(CraterField::alpha(f.craters().back()) == doctest::Approx(1.0f));
        f.tick(0.5f);
    }
    // Each one fades for two seconds and a bomb lands every half second: a handful are in the list.
    CHECK(f.craters().size() <= 3 + 5);
    // set_most changes the limit for the next one; clear empties it.
    f.set_most(1);
    f.add(99.0f, 0.0f, 12.0f, 2);
    int staying = 0;
    for (const Crater& c : f.craters()) {
        staying += c.fading_s < 0.0f ? 1 : 0;
    }
    CHECK(staying == 1);
    f.clear();
    CHECK(f.craters().empty());
}
