#include "core/raster.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/fire.hpp"
#include "core/planes.hpp"
#include "core/world.hpp"

using namespace wof;

namespace {

constexpr int kCell = 96;
const Pose kPose{90.0f, 0.0f, 0.0f}; // heading east, seen side on

Sprite drawn(const BurnLook& burn, PlaneId id = PlaneId::P26A) {
    return render_model(plane_model(plane_type(id).model), kPose, kCell, kCell, kCell * 0.5f,
                        kCell * 0.5f, kAllParts, {}, burn);
}

int count(const Sprite& s, std::uint32_t colour) {
    return static_cast<int>(std::count(s.pixels.begin(), s.pixels.end(), colour));
}

int flames(const Sprite& s) {
    return count(s, kFlameHot) + count(s, kFlameMid) + count(s, kFlameLow);
}

BurnLook burning(std::uint8_t stage, std::uint8_t frame = 0) {
    BurnLook b;
    b.engine[0].stage = stage;
    b.frame = frame;
    return b;
}

} // namespace

TEST_CASE("A fire creeps back in four stages, reaching the cockpit at ten seconds") {
    CHECK(burn_stage(0.0f) == 1);
    CHECK(burn_stage(2.9f) == 1);
    CHECK(burn_stage(3.0f) == 2);
    CHECK(burn_stage(6.0f) == 3);
    CHECK(burn_stage(10.0f) == 4);
    CHECK(burn_stage(60.0f) == 4);
}

TEST_CASE("Only a burning plane has flames, more the further the fire has crept") {
    CHECK(flames(drawn({})) == 0);
    const int early = flames(drawn(burning(1)));
    const int late = flames(drawn(burning(4)));
    CHECK(early > 10);
    CHECK(late > early + 10);
}

TEST_CASE("The flames change from frame to frame, and lick past the plane's edges") {
    const Sprite plain = drawn({});
    const Sprite a = drawn(burning(3, 0));
    const Sprite b = drawn(burning(3, 1));
    CHECK(a.pixels != b.pixels);
    int outside = 0; // flame where the plane itself isn't
    for (std::size_t i = 0; i < a.block.size(); ++i) {
        if (a.block[i] == -3 && plain.block[i] < 0) {
            ++outside;
        }
    }
    CHECK(outside > 3);
}

TEST_CASE("Put out, the fire leaves scorch and no flames") {
    BurnLook out;
    out.engine[0].scorch = 3;
    const Sprite s = drawn(out);
    CHECK(flames(s) == 0);
    CHECK(count(s, kSoot) > count(drawn({}), kSoot) + 10);
    CHECK(std::count(s.block.begin(), s.block.end(), static_cast<std::int16_t>(-3)) == 0);
}

TEST_CASE("A twin's engines burn by themselves") {
    BurnLook left;
    left.engine[0].stage = 2;
    BurnLook right;
    right.engine[1].stage = 2;
    // Heading north, the left engine is on the left of the sprite.
    const auto sides = [](const BurnLook& b) {
        const Sprite s = render_model(plane_model(plane_type(PlaneId::He111B2).model),
                                      {0.0f, 0.0f, 0.0f}, 192, 192, 96.0f, 96.0f, kAllParts, {}, b);
        int on_left = 0;
        int on_right = 0;
        for (int y = 0; y < s.h; ++y) {
            for (int x = 0; x < s.w; ++x) {
                const std::uint32_t p = s.at(x, y);
                if (p == kFlameHot || p == kFlameMid || p == kFlameLow) {
                    ++(x < s.w / 2 ? on_left : on_right);
                }
            }
        }
        return std::pair{on_left, on_right};
    };
    CHECK(sides(left).first > 10);
    CHECK(sides(left).second == 0);
    CHECK(sides(right).second > 10);
    CHECK(sides(right).first == 0);
}

TEST_CASE("Every plane's engine can show fire") {
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CAPTURE(i);
        CHECK(flames(drawn(burning(2), id)) > 0);
    }
}

TEST_CASE("The scorch reaches as far as the longest the engine burned, until repaired") {
    const Rules r;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f));
    Body& b = w.bodies[0];
    const DamageParams& d = plane_of(r, b).damage;
    start_fire(b, d);
    for (int i = 0; i < 7 * kTicksPerSecond; ++i) {
        update_fire(b, d, false, 1000.0f, w.rng, kTickSeconds);
    }
    CHECK(b.damage.charred_s[0] == doctest::Approx(7.0f).epsilon(0.02));
    CHECK(burn_stage(b.damage.charred_s[0]) == 3);
    update_fire(b, d, true, 1000.0f, w.rng, kTickSeconds); // the extinguisher
    CHECK_FALSE(on_fire(b));
    CHECK(burn_stage(b.damage.charred_s[0]) == 3);
    repair(b, d);
    CHECK(b.damage.charred_s[0] == doctest::Approx(0.0f));
}
