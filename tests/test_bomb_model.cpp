#include "core/bomb_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <doctest/doctest.h>

#include "core/view_xf.hpp"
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

// How far across (x) the model's blocks of `part` reach; with `behind_middle`, only their corners
// at or behind the middle (y <= 0).
float reach_x(const std::vector<Block>& model, Part part, bool behind_middle = false) {
    float w = 0.0f;
    for (const Block& b : model) {
        if (b.part != part) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            if (!behind_middle || c.y <= 0.0f) {
                w = std::max(w, std::abs(c.x));
            }
        }
    }
    return w;
}

constexpr Rgb8 kUsBand{224, 186, 50}; // the US bomb's yellow nose band
constexpr Rgb8 kUkBuff{198, 160, 84}; // the UK bomb's buff yellow body
constexpr Rgb8 kUkBand{96, 170, 108}; // and its light green body band

} // namespace

TEST_CASE("Each nation has its own bomb: a fat US one with a yellow band, a slim German one") {
    const auto us = bomb_model(Nation::US, 100.0f);
    const auto de = bomb_model(Nation::Germany, 100.0f);
    CHECK_FALSE(us.empty());
    CHECK_FALSE(de.empty());
    CHECK(has_colour(us, kUsBand));       // the yellow nose band
    CHECK_FALSE(has_colour(de, kUsBand)); // none on the German bomb
    CHECK(body_half_width(us) > body_half_width(de) * 1.2f);
    // A nation without its own bomb takes the US style.
    for (const Nation n : {Nation::Italy, Nation::USSR}) {
        const auto other = bomb_model(n, 100.0f);
        CHECK(other.size() == us.size());
        CHECK(has_colour(other, kUsBand));
    }
}

TEST_CASE("The UK's bomb is the British GP one: buff, a teardrop, a drum no wider than its body") {
    const auto us = bomb_model(Nation::US, 100.0f);
    const auto de = bomb_model(Nation::Germany, 100.0f);
    const auto uk = bomb_model(Nation::UK, 100.0f);
    CHECK_FALSE(uk.empty());
    // Its own colours: buff yellow with a light green band, and no US yellow band.
    CHECK(has_colour(uk, kUkBuff));
    CHECK(has_colour(uk, kUkBand));
    CHECK_FALSE(has_colour(uk, kUsBand));
    CHECK_FALSE(has_colour(us, kUkBuff));
    CHECK_FALSE(has_colour(de, kUkBuff));
    // The tail's drum is as wide as the body, where the US box fin and the German ring stick out.
    CHECK(reach_x(uk, Part::Tail) <= reach_x(uk, Part::Fuselage) * 1.05f);
    CHECK(reach_x(us, Part::Tail) > reach_x(us, Part::Fuselage) * 1.3f);
    CHECK(reach_x(de, Part::Tail) > reach_x(de, Part::Fuselage) * 1.3f);
    // A teardrop: fattest ahead of the middle, narrower behind it; the other two are cylinders.
    CHECK(reach_x(uk, Part::Fuselage, true) < reach_x(uk, Part::Fuselage) * 0.9f);
    CHECK(reach_x(us, Part::Fuselage, true) > reach_x(us, Part::Fuselage) * 0.95f);
    CHECK(reach_x(de, Part::Fuselage, true) > reach_x(de, Part::Fuselage) * 0.95f);
}

TEST_CASE(
    "Japan's bomb is the Navy's Type 97: grey, a green nose band, a blue band, green struts") {
    constexpr Rgb8 kGrey{142, 148, 146};
    constexpr Rgb8 kGreen{58, 104, 70};
    constexpr Rgb8 kBlue{66, 96, 150};
    const auto jp = bomb_model(Nation::Japan, 100.0f);
    CHECK(has_colour(jp, kGrey));
    CHECK(has_colour(jp, kGreen));
    CHECK(has_colour(jp, kBlue));
    CHECK_FALSE(has_colour(jp, kUsBand));
    for (const Nation n : {Nation::US, Nation::Germany, Nation::UK}) {
        CHECK_FALSE(has_colour(bomb_model(n, 100.0f), kGrey));
    }
    // The square struts stand out from the body.
    CHECK(reach_x(jp, Part::Tail) > reach_x(jp, Part::Fuselage) * 1.2f);
}

TEST_CASE("A bomb is its real size, 2.6 u at 100 lb, growing with the cube root of its weight") {
    for (const Nation n : {Nation::US, Nation::Germany, Nation::UK, Nation::Japan}) {
        const float at100 = along_y(bomb_model(n, 100.0f)).span();
        CHECK(at100 == doctest::Approx(kBombLengthU * kBombRealPx / kBombPx));
        // The AN-M30's 40.4 in on the planes' scale, 1.3 ft per u (#305).
        CHECK(at100 == doctest::Approx(40.4f / 12.0f / 1.3f).epsilon(0.02));
        CHECK(along_y(bomb_model(n, 22.05f)).span() ==
              doctest::Approx(at100 * std::cbrt(0.2205f)).epsilon(0.01));
        CHECK(along_y(bomb_model(n, 551.0f)).span() ==
              doctest::Approx(at100 * std::cbrt(5.51f)).epsilon(0.01));
    }
    // The cube root fits real bombs: the SC 1800 (1,800 kg) comes out within 2% of its real 3.5 m.
    CHECK(along_y(bomb_model(Nation::Germany, 3968.3f)).span() ==
          doctest::Approx(3.5f / 0.3048f / 1.3f).epsilon(0.02));
    // Built at kBombPx it's kBombLengthU long; at twice the pixels, twice as big.
    CHECK(along_y(bomb_model(Nation::US, 100.0f, kBombPx)).span() == doctest::Approx(kBombLengthU));
    CHECK(along_y(bomb_model(Nation::US, 100.0f, 2.0f * kBombPx)).span() ==
          doctest::Approx(2.0f * kBombLengthU));
}

TEST_CASE("The Stuka's 1,800 kg bomb is well under half the Ju 87D's length (#305)") {
    const float plane = along_y(plane_model(plane_type(PlaneId::Ju87D).model)).span();
    // At its real size under a third, as it was; as the game draws it, a little bigger.
    const float real = along_y(bomb_model(Nation::Germany, 3968.3f)).span();
    const float drawn = along_y(bomb_model(Nation::Germany, 3968.3f, kBombLookPx)).span();
    CAPTURE(plane);
    CAPTURE(real);
    CAPTURE(drawn);
    CHECK(real < plane / 3.0f);
    CHECK(real > plane / 4.0f);
    CHECK(drawn > real);
    CHECK(drawn < plane * 0.45f);
}

TEST_CASE("No bomb is drawn shorter than look.bomb_min_px, at any size step (#305)") {
    for (const float look : {kBombRealPx, kBombLookPx}) {
        for (const float lb : {22.05f, 100.0f, 551.0f, 2204.6f, 3968.3f}) {
            const float by_weight = std::cbrt(lb / 100.0f);
            for (int step = kMinSizeStep; step <= kMaxSizeStep; ++step) {
                const float scale = static_cast<float>(step) / static_cast<float>(kFullSizeStep);
                const float px = bomb_px_at(lb, look, kBombMinPx, scale);
                CAPTURE(look);
                CAPTURE(lb);
                CAPTURE(step);
                // The bomb itself is at least the floor, and never smaller than its own size.
                CHECK(px * by_weight >= kBombMinPx - 0.001f);
                CHECK(px >= look * scale - 0.001f);
                // Big enough already, it's left at its own size.
                if (look * scale * by_weight >= kBombMinPx) {
                    CHECK(px == doctest::Approx(look * scale));
                }
            }
        }
    }
    // A raised floor holds every bomb up to it, a 100 lb one at full size too.
    CHECK(bomb_px_at(100.0f, kBombRealPx, 6.0f, 1.0f) == doctest::Approx(6.0f));
    CHECK(bomb_px_at(100.0f, 8.0f, kBombMinPx, 1.0f) == doctest::Approx(8.0f));
}

namespace {
// A bomb as BombSprites bakes it at a size step: its model at bomb_px_at's size, and the baker told
// the share that really is (the floor can raise it above the step's).
Sprite baked_bomb(Nation n, float lb, int step, const BombPoseKey& pose) {
    const float scale = static_cast<float>(step) / static_cast<float>(kFullSizeStep);
    const float px = bomb_px_at(lb, kBombLookPx, kBombMinPx, scale);
    const auto model = bomb_model(n, lb, px);
    const int cell = bomb_cell_px(model);
    const float mid = static_cast<float>(cell) * 0.5f;
    return render_model(model, bomb_pose_of(pose), cell, cell, mid, mid, kAllParts, {}, {},
                        bomb_drawn(px / kBombLookPx));
}
} // namespace

TEST_CASE("Every baked pose of every bomb at every size step shows on the screen (#305)") {
    // The weights under the floor all bake the same model; heavier ones only grow.
    for (const Nation n : {Nation::US, Nation::Germany, Nation::UK, Nation::Japan}) {
        for (const float lb : {22.05f, 100.0f, 551.0f}) {
            for (int step = kMinSizeStep; step <= kMaxSizeStep; ++step) {
                int fewest = 1 << 20;
                for (int h = 0; h < kBombHeadings; ++h) {
                    for (int p = 0; p < kBombPitches; ++p) {
                        const Sprite s = baked_bomb(n, lb, step, BombPoseKey{h, p});
                        int shown = 0;
                        for (const std::uint32_t px : s.pixels) {
                            shown += (px >> 24u) != 0u ? 1 : 0;
                        }
                        fewest = std::min(fewest, shown);
                    }
                }
                CAPTURE(static_cast<int>(n));
                CAPTURE(lb);
                CAPTURE(step);
                CHECK(fewest >= 8); // with its outline: never a lone stray pixel
            }
        }
    }
}

TEST_CASE("A bomb the floor holds up looks the same at every size step it's held at (#305)") {
    // A 100 lb bomb is held at the floor's length below some step: there it's the same model, so
    // it must bake the same sprite, its thin fins' lines included, and never lose them as it
    // falls away from you.
    for (const Nation n : {Nation::US, Nation::Germany, Nation::UK, Nation::Japan}) {
        const float lb = 100.0f;
        int held = 0;
        for (int step = kMinSizeStep + 1; step <= kMaxSizeStep; ++step) {
            const float scale = static_cast<float>(step) / static_cast<float>(kFullSizeStep);
            if (kBombLookPx * scale >= kBombMinPx) {
                break; // past the floor: drawn at its own size
            }
            ++held;
            for (int h = 0; h < kBombHeadings; ++h) {
                for (int p = 0; p < kBombPitches; p += 4) {
                    const BombPoseKey pose{h, p};
                    CAPTURE(static_cast<int>(n));
                    CAPTURE(step);
                    CAPTURE(h);
                    CAPTURE(p);
                    CHECK(baked_bomb(n, lb, step, pose).pixels ==
                          baked_bomb(n, lb, kMinSizeStep, pose).pixels);
                }
            }
        }
        CHECK(held >= 2); // steps 3 and 4 at least are held up with step 2
    }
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
    const auto painted_width = [](Nation n, float lb, float px_100lb) {
        const auto model = bomb_model(n, lb, px_100lb);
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
    for (const Nation n : {Nation::US, Nation::Germany, Nation::UK, Nation::Japan}) {
        // Built at kBombPx, so the weights are far enough apart to tell.
        const int small = painted_width(n, 22.05f, kBombPx);
        const int mid = painted_width(n, 100.0f, kBombPx);
        const int large = painted_width(n, 551.0f, kBombPx);
        CAPTURE(small);
        CAPTURE(mid);
        CAPTURE(large);
        CHECK(small < mid);
        CHECK(mid < large);
        CHECK(mid >= 6);
        CHECK(mid <= 12);
        // As the game draws it, a 100 lb bomb flying across is a few pixels long, outline included.
        const int drawn = painted_width(n, 100.0f, kBombLookPx);
        CAPTURE(drawn);
        CHECK(drawn >= 4);
        CHECK(drawn <= 9);
        CHECK(drawn < mid);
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

TEST_CASE(
    "Real-size bombs are drawn with the thin blocks' skeletons, so they never vanish (#305)") {
    CHECK((bomb_drawn().skeletons && bomb_drawn(0.25f).skeletons &&
           bomb_drawn(0.25f).scale == 0.25f));
}
