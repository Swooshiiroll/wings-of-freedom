#include "core/bomb_model.hpp"

#include <algorithm>
#include <cmath>

#include <doctest/doctest.h>

#include "core/weapons.hpp"

using namespace wof;

namespace {

struct Extent {
    float lo = 1e9f;
    float hi = -1e9f;
    [[nodiscard]] float span() const { return hi - lo; }
};

Extent along_y(const std::vector<Block>& model) {
    Extent e;
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            e.lo = std::min(e.lo, c.y);
            e.hi = std::max(e.hi, c.y);
        }
    }
    return e;
}

// How wide the body is across (x): the fuselage pieces that span the middle, not the fins.
float body_half_width(const std::vector<Block>& model) {
    float w = 0.0f;
    for (const Block& b : model) {
        float lo = 1e9f;
        float hi = -1e9f;
        for (const Vec3& c : b.corners) {
            lo = std::min(lo, c.y);
            hi = std::max(hi, c.y);
        }
        if (b.part != Part::Fuselage || lo > 0.0f || hi < 0.0f) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            w = std::max(w, std::abs(c.x));
        }
    }
    return w;
}

bool has_colour(const std::vector<Block>& model, Rgb8 colour) {
    return std::any_of(model.begin(), model.end(),
                       [colour](const Block& b) { return b.colour == colour; });
}

} // namespace

TEST_CASE("Each nation has its own bomb: a fat US one with a yellow band, a slim German one") {
    const auto us = bomb_model(Nation::US, 100.0f);
    const auto de = bomb_model(Nation::Germany, 100.0f);
    CHECK_FALSE(us.empty());
    CHECK_FALSE(de.empty());
    CHECK(has_colour(us, Rgb8{224, 186, 50}));       // the yellow nose band
    CHECK_FALSE(has_colour(de, Rgb8{224, 186, 50})); // none on the German bomb
    CHECK(body_half_width(us) > body_half_width(de) * 1.2f);
    // Any other nation takes the US style.
    CHECK(bomb_model(Nation::UK, 100.0f).size() == us.size());
}

TEST_CASE("A bomb is 6 u long at 100 lb and grows with the cube root of its weight") {
    for (const Nation n : {Nation::US, Nation::Germany}) {
        const float at100 = along_y(bomb_model(n, 100.0f)).span();
        CHECK(at100 == doctest::Approx(kBombLengthU));
        CHECK(along_y(bomb_model(n, 22.05f)).span() ==
              doctest::Approx(at100 * std::cbrt(0.2205f)).epsilon(0.01));
        CHECK(along_y(bomb_model(n, 551.0f)).span() ==
              doctest::Approx(at100 * std::cbrt(5.51f)).epsilon(0.01));
    }
    // Drawn at twice the pixels, twice as big.
    CHECK(along_y(bomb_model(Nation::US, 100.0f, 2.0f * kBombPx)).span() ==
          doctest::Approx(2.0f * kBombLengthU));
}

TEST_CASE("A bomb's nose follows its path as it is drawn") {
    // Level and east: pointing east, no pitch.
    const Pose level = bomb_pose(150.0f, 0.0f, 0.0f);
    CHECK(level.heading_deg == doctest::Approx(90.0f));
    CHECK(level.pitch_deg == doctest::Approx(0.0f));
    // Falling north at 44 degrees: the drawn nose is far shallower than the real path, about 18.
    const Pose falling = bomb_pose(0.0f, 150.0f, -147.0f);
    CHECK(falling.heading_deg == doctest::Approx(0.0f));
    CHECK(falling.pitch_deg < -15.0f);
    CHECK(falling.pitch_deg > -21.0f);
    // The steeper it falls, the more nose-down; straight down points at the ground.
    CHECK(bomb_pose(0.0f, 50.0f, -147.0f).pitch_deg < falling.pitch_deg);
    CHECK(bomb_pose(0.0f, 0.0f, -100.0f).pitch_deg == doctest::Approx(-90.0f));
    // West is 270.
    CHECK(bomb_pose(-150.0f, 0.0f, -10.0f).heading_deg == doctest::Approx(270.0f));
}

TEST_CASE("A baked bomb fits its cell, and a heavier one draws bigger") {
    const auto painted_width = [](Nation n, float lb) {
        const auto model = bomb_model(n, lb);
        const int cell = bomb_cell_px(model);
        const Sprite s =
            render_model(model, bomb_pose(150.0f, 0.0f, 0.0f), cell, cell,
                         static_cast<float>(cell) * 0.5f, static_cast<float>(cell) * 0.5f);
        int lo = cell;
        int hi = -1;
        for (int y = 0; y < cell; ++y) {
            for (int x = 0; x < cell; ++x) {
                if ((s.at(x, y) >> 24u) == 0u) {
                    continue;
                }
                lo = std::min(lo, x);
                hi = std::max(hi, x);
                // Nothing touches the edge of the cell.
                CHECK(x > 0);
                CHECK(y > 0);
                CHECK(x < cell - 1);
                CHECK(y < cell - 1);
            }
        }
        return hi - lo + 1;
    };
    for (const Nation n : {Nation::US, Nation::Germany}) {
        const int small = painted_width(n, 22.05f);
        const int mid = painted_width(n, 100.0f);
        const int large = painted_width(n, 551.0f);
        CAPTURE(small);
        CAPTURE(mid);
        CAPTURE(large);
        CHECK(small < mid);
        CHECK(mid < large);
        CHECK(mid >= 6);
        CHECK(mid <= 12);
    }
}

TEST_CASE("A pose is snapped to 32 headings and 5 degrees of pitch, and back") {
    // Level and north is the middle of the pitch range; straight down is the first pitch.
    const BombPoseKey level = bomb_pose_key({0.0f, 0.0f, 0.0f});
    CHECK(level.heading == 0);
    CHECK(level.pitch == 18);
    CHECK(bomb_pose_key({0.0f, -90.0f, 0.0f}).pitch == 0);
    CHECK(bomb_pose_key({0.0f, 90.0f, 0.0f}).pitch == kBombPitches - 1);
    // Past straight down or up clamps, and a heading just short of a full turn wraps to north.
    CHECK(bomb_pose_key({0.0f, -120.0f, 0.0f}).pitch == 0);
    CHECK(bomb_pose_key({359.9f, 0.0f, 0.0f}).heading == 0);
    CHECK(bomb_pose_key({-10.0f, 0.0f, 0.0f}).heading == 31);
    CHECK(bomb_pose_key({90.0f, 0.0f, 0.0f}).heading == 8);
    // Snapping never moves a pose further than half a step, and the key's pose is a fixed point.
    for (float h = 0.0f; h < 360.0f; h += 7.0f) {
        for (float p = -90.0f; p <= 90.0f; p += 3.0f) {
            const BombPoseKey k = bomb_pose_key({h, p, 0.0f});
            const Pose back = bomb_pose_of(k);
            CHECK(std::abs(back.pitch_deg - p) <= kBombPitchStepDeg * 0.5f + 0.001f);
            const float dh = std::abs(std::remainder(back.heading_deg - h, 360.0f));
            CHECK(dh <= 360.0f / static_cast<float>(kBombHeadings) * 0.5f + 0.001f);
            CHECK(bomb_pose_key(back) == k);
            CHECK(back.bank_deg == doctest::Approx(0.0f));
        }
    }
}

TEST_CASE("A bomb's weight comes back from its blast radius") {
    WeaponParams p;
    for (const float lb : {22.05f, 100.0f, 250.0f, 551.0f, 2000.0f}) {
        CAPTURE(lb);
        const Blast blast = blast_of(lb, p);
        CHECK(bomb_weight_lb(blast.radius_u, p.blast_radius_u) ==
              doctest::Approx(lb).epsilon(0.001));
    }
    // A zero radius anywhere falls back to the 100 lb bomb.
    CHECK(bomb_weight_lb(0.0f, 20.0f) == doctest::Approx(100.0f));
    CHECK(bomb_weight_lb(20.0f, 0.0f) == doctest::Approx(100.0f));
}
