#include "core/blast_fx.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kR = 20.0f; // a 100 lb bomb's blast

int red(Colour c) {
    return static_cast<int>((c >> 16u) & 0xffu);
}
int green(Colour c) {
    return static_cast<int>((c >> 8u) & 0xffu);
}
int blue(Colour c) {
    return static_cast<int>(c & 0xffu);
}

// Fire is warm; smoke is grey or black.
bool is_fire(const BlastPuff& p) {
    return red(p.light) - blue(p.light) >= 60;
}

float biggest_fire(const BlastShape& s) {
    float r = 0.0f;
    for (const BlastPuff& p : s.puffs) {
        if (is_fire(p)) {
            r = std::max(r, std::hypot(std::hypot(p.dx, p.dy), 0.0f) + p.radius_u);
        }
    }
    return r;
}

float highest_smoke(const BlastShape& s) {
    float z = 0.0f;
    for (const BlastPuff& p : s.puffs) {
        if (!is_fire(p)) {
            z = std::max(z, p.dz);
        }
    }
    return z;
}

float thickest_smoke(const BlastShape& s) {
    float c = 0.0f;
    for (const BlastPuff& p : s.puffs) {
        if (!is_fire(p)) {
            c = std::max(c, p.cover);
        }
    }
    return c;
}

bool has_core(const BlastShape& s) {
    return std::any_of(s.puffs.begin(), s.puffs.end(),
                       [](const BlastPuff& p) { return green(p.light) >= 230 && p.cover >= 1.0f; });
}

} // namespace

TEST_CASE("A blast is repeatable, differs by seed, and is gone by four seconds") {
    const BlastShape a = blast_shape(kR, 0.4f, 7);
    const BlastShape b = blast_shape(kR, 0.4f, 7);
    CHECK(a.puffs.size() == b.puffs.size());
    CHECK(a.flecks.size() == b.flecks.size());
    REQUIRE_FALSE(a.puffs.empty());
    CHECK(a.puffs.front().dx == b.puffs.front().dx);
    CHECK(a.flecks.front().dx == b.flecks.front().dx);
    const BlastShape other = blast_shape(kR, 0.4f, 8);
    CHECK(other.flecks.front().dx != a.flecks.front().dx);
    CHECK_FALSE(blast_shape(kR, 3.5f, 7).empty()); // the last wisps
    CHECK(blast_shape(kR, kBlastS, 7).empty());
    CHECK(blast_shape(kR, -0.1f, 7).empty());
    CHECK(blast_shape(0.0f, 0.4f, 7).empty());
}

TEST_CASE("The flash is only the first tenth of a second") {
    const auto flash = [](float t) {
        const BlastShape s = blast_shape(kR, t, 3);
        return std::any_of(s.puffs.begin(), s.puffs.end(), [](const BlastPuff& p) {
            return green(p.light) >= 245 && blue(p.light) >= 180;
        });
    };
    CHECK(flash(0.02f));
    CHECK(flash(0.09f));
    CHECK_FALSE(flash(0.12f));
    CHECK_FALSE(flash(0.5f));
}

TEST_CASE("The fireball grows, loses its hot core, cools and is out in a second") {
    CHECK(biggest_fire(blast_shape(kR, 0.1f, 3)) < biggest_fire(blast_shape(kR, 0.6f, 3)));
    CHECK(has_core(blast_shape(kR, 0.2f, 3)));
    CHECK_FALSE(has_core(blast_shape(kR, 0.8f, 3)));
    // It cools: the outer fire's red channel falls as it burns out.
    const auto outer_red = [](float t) {
        const BlastShape s = blast_shape(kR, t, 3);
        for (const BlastPuff& p : s.puffs) {
            if (is_fire(p) || red(p.light) > 90) {
                return red(p.light);
            }
        }
        return 0;
    };
    CHECK(outer_red(0.2f) > outer_red(0.95f));
    // It is no bigger than the blast: the fireball reaches about 0.6 R.
    CHECK(biggest_fire(blast_shape(kR, 0.95f, 3)) <= kR * 0.9f);
    const BlastShape out = blast_shape(kR, kBlastFireS + 0.01f, 3);
    CHECK(std::none_of(out.puffs.begin(), out.puffs.end(), is_fire));
}

TEST_CASE("The smoke column rises and spreads, thins out and is gone by four seconds") {
    CHECK(highest_smoke(blast_shape(kR, 0.3f, 3)) < highest_smoke(blast_shape(kR, 1.5f, 3)));
    CHECK(highest_smoke(blast_shape(kR, 1.5f, 3)) <= kR * 1.6f);
    CHECK(thickest_smoke(blast_shape(kR, 0.5f, 3)) > thickest_smoke(blast_shape(kR, 2.0f, 3)));
    CHECK(thickest_smoke(blast_shape(kR, 2.0f, 3)) > thickest_smoke(blast_shape(kR, 3.8f, 3)));
    CHECK(thickest_smoke(blast_shape(kR, 3.8f, 3)) < 0.2f);
    // Black at first, grey later.
    const auto smoke_light = [](float t) {
        for (const BlastPuff& p : blast_shape(kR, t, 3).puffs) {
            if (!is_fire(p)) {
                return red(p.light);
            }
        }
        return 0;
    };
    CHECK(smoke_light(0.3f) < smoke_light(3.0f));
}

TEST_CASE("Dirt flecks fly out on arcs and land inside the radius, in about a second") {
    // None at the very start, some in the air, none after they've landed.
    CHECK(blast_shape(kR, 0.0f, 5).flecks.empty());
    CHECK(blast_shape(kR, 0.3f, 5).flecks.size() == static_cast<std::size_t>(10 + kR * 0.5f));
    CHECK(blast_shape(kR, kBlastFireS, 5).flecks.empty());
    bool lifted = false;
    for (float t = 0.04f; t < 0.95f; t += 0.01f) {
        for (const BlastFleck& f : blast_shape(kR, t, 5).flecks) {
            CHECK(std::hypot(f.dx, f.dy) <= 0.9f * kR + 0.001f);
            CHECK(f.dz >= -0.001f);
            CHECK(f.dz <= 0.85f * kR + 0.001f);
            lifted = lifted || f.dz > 0.2f * kR;
        }
    }
    CHECK(lifted);
    // Heavier blasts throw more.
    CHECK(blast_shape(34.0f, 0.3f, 5).flecks.size() > blast_shape(12.0f, 0.3f, 5).flecks.size());
}

TEST_CASE("The ring runs out to the damage radius in half a second and thins as it goes") {
    CHECK(blast_shape(kR, 0.0f, 3).ring_u == doctest::Approx(0.0f));
    CHECK(blast_shape(kR, 0.25f, 3).ring_u == doctest::Approx(kR * 0.5f));
    CHECK(blast_shape(kR, 0.45f, 3).ring_u > blast_shape(kR, 0.25f, 3).ring_u);
    CHECK(blast_shape(kR, 0.45f, 3).ring_cover < blast_shape(kR, 0.1f, 3).ring_cover);
    CHECK(blast_shape(kR, kBlastRingS, 3).ring_u == doctest::Approx(0.0f));
    CHECK(blast_shape(kR, 0.25f, 3).ring_cover <= 0.55f); // faint
}

TEST_CASE("A heavier blast is bigger all round") {
    CHECK(biggest_fire(blast_shape(34.0f, 0.6f, 3)) >
          biggest_fire(blast_shape(kR, 0.6f, 3)) * 1.5f);
    CHECK(highest_smoke(blast_shape(34.0f, 1.5f, 3)) >
          highest_smoke(blast_shape(kR, 1.5f, 3)) * 1.5f);
    CHECK(biggest_fire(blast_shape(12.0f, 0.6f, 3)) < biggest_fire(blast_shape(kR, 0.6f, 3)));
}

TEST_CASE("A blast is painted in whole opaque pixels around its ground point") {
    for (const float t : {0.05f, 0.3f, 0.7f, 2.0f}) {
        CAPTURE(t);
        const BlastShape s = blast_shape(kR, t, 9);
        std::set<std::pair<int, int>> seen;
        int count = 0;
        blast_pixels(s, 100, 100, 1.0f, 0, 0, [&](int x, int y, Colour c) {
            CHECK((c >> 24u) == 0xffu);
            // Within the radius across and up and down the screen.
            CHECK(std::abs(x - 100) <= static_cast<int>(2.0f * kR));
            CHECK(y - 100 <= static_cast<int>(kR));
            CHECK(100 - y <= static_cast<int>(2.2f * kR));
            seen.insert({x, y});
            ++count;
        });
        CHECK(count > 0);
        CHECK(seen.size() > 10);
    }
    // The same on a canvas.
    Canvas c(200, 200);
    c.clear(rgb(0, 0, 0));
    paint_blast(c, blast_shape(kR, 0.3f, 9), 100, 140, 1.0f);
    bool any = false;
    for (const Colour px : c.pixels()) {
        any = any || px != rgb(0, 0, 0);
    }
    CHECK(any);
    // Twice the scale paints about four times the pixels.
    int small = 0;
    int big = 0;
    const BlastShape s = blast_shape(kR, 0.4f, 9);
    blast_pixels(s, 0, 0, 1.0f, 0, 0, [&](int, int, Colour) { ++small; });
    blast_pixels(s, 0, 0, 2.0f, 0, 0, [&](int, int, Colour) { ++big; });
    CHECK(big > small * 2);
}

TEST_CASE("A close blast shakes the view a pixel or two for a third of a second") {
    // Right at it: two pixels or so; beyond four times the radius: nothing.
    const ShakePx near = blast_shake(0.0f, kR, 0.0f, 0u);
    CHECK(std::abs(near.x) >= 1);
    CHECK(std::abs(near.x) <= 3);
    CHECK(blast_shake(kBlastShakeRangeR * kR, kR, 0.0f, 0u) == ShakePx{});
    CHECK(blast_shake(5.0f * kR, kR, 0.0f, 0u) == ShakePx{});
    // The range is wide: still a pixel at twice the radius and at three times, and just inside it.
    CHECK(std::abs(blast_shake(2.0f * kR, kR, 0.0f, 0u).x) >= 1);
    CHECK(std::abs(blast_shake(3.0f * kR, kR, 0.0f, 0u).x) >= 1);
    CHECK(std::abs(blast_shake(3.9f * kR, kR, 0.0f, 0u).x) >= 1);
    // It dies away, and is over at a third of a second.
    CHECK(std::abs(blast_shake(0.0f, kR, 0.25f, 0u).x) < std::abs(near.x));
    CHECK(blast_shake(0.0f, kR, kBlastShakeS, 0u) == ShakePx{});
    // Closer shakes harder; heavier shakes harder.
    CHECK(std::abs(blast_shake(0.0f, kR, 0.0f, 0u).x) >=
          std::abs(blast_shake(1.6f * kR, kR, 0.0f, 0u).x));
    CHECK(std::abs(blast_shake(1.0f * kR, kR, 0.0f, 0u).x) >=
          std::abs(blast_shake(3.0f * kR, kR, 0.0f, 0u).x));
    CHECK(std::abs(blast_shake(0.0f, 34.0f, 0.0f, 0u).x) >=
          std::abs(blast_shake(0.0f, 12.0f, 0.0f, 0u).x));
    // It alternates direction, tick to tick.
    CHECK(blast_shake(0.0f, kR, 0.0f, 0u).x == -blast_shake(0.0f, kR, 0.0f, 1u).x);
}
