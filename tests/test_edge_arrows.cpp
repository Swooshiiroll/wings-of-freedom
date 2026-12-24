#include "core/edge_arrows.hpp"

#include "core/mp_screens.hpp"
#include "core/radar.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <random>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kMargin = 12.0f;
constexpr float kFrame = 1.0f / 60.0f;

// The play areas of a 1080p window at each zoom, and a Steam Deck's (test_view.cpp).
constexpr std::array<std::pair<int, int>, 4> kViews = {
    {{480, 190}, {640, 254}, {960, 380}, {1280, 640}}};

// A plane `deg` round from the view's right, clockwise, well off screen.
OffScreen plane(std::size_t body, float deg, std::pair<int, int> view, int side = kEnemyArrows,
                float distance = 1'000.0f) {
    const float a = deg * std::numbers::pi_v<float> / 180.0f;
    const auto [w, h] = view;
    OffScreen s;
    s.body = body;
    s.side = side;
    s.at = edge_arrow(static_cast<float>(w) * 0.5f + 5'000.0f * std::cos(a),
                      static_cast<float>(h) * 0.5f + 5'000.0f * std::sin(a), w, h, kMargin);
    s.distance = distance;
    return s;
}

using Point = std::array<float, 2>;
using Triangle = std::array<Point, 3>;

// Whether two triangles overlap: none of their sides has one wholly on each side of it.
bool overlap(const Triangle& a, const Triangle& b) {
    for (const auto& [one, other] : {std::pair{&a, &b}, std::pair{&b, &a}}) {
        for (std::size_t i = 0; i < 3; ++i) {
            const Point& p = (*one)[i];
            const Point& q = (*one)[(i + 1) % 3];
            const Point& r = (*one)[(i + 2) % 3];
            const auto beyond = [&p, &q](const Point& at) {
                return (q[0] - p[0]) * (at[1] - p[1]) - (q[1] - p[1]) * (at[0] - p[0]);
            };
            const float in = beyond(r) > 0.0f ? 1.0f : -1.0f;
            if (std::all_of(other->begin(), other->end(),
                            [&](const Point& at) { return beyond(at) * in <= 0.0f; })) {
                return false;
            }
        }
    }
    return true;
}

bool overlap(const PlacedArrow& a, const PlacedArrow& b) {
    const auto halves = [](const PlacedArrow& p) {
        std::array<Point, 4> o = arrow_outline(p.angle_rad, p.size);
        for (Point& at : o) {
            at = {at[0] + p.x, at[1] + p.y};
        }
        return std::array<Triangle, 2>{Triangle{o[0], o[1], o[2]}, Triangle{o[0], o[2], o[3]}};
    };
    for (const Triangle& s : halves(a)) {
        for (const Triangle& t : halves(b)) {
            if (overlap(s, t)) {
                return true;
            }
        }
    }
    return false;
}

const PlacedArrow& of(const std::vector<PlacedArrow>& arrows, std::size_t body) {
    const auto at = std::find_if(arrows.begin(), arrows.end(),
                                 [body](const PlacedArrow& a) { return a.body == body; });
    REQUIRE(at != arrows.end());
    return *at;
}

} // namespace

TEST_CASE("An arrow on its own stands where its plane's line meets the edge, all the way round") {
    for (const auto& view : kViews) {
        CAPTURE(view.first);
        for (int half = 0; half < 720; ++half) { // every half degree
            CAPTURE(half);
            const OffScreen s = plane(1, 0.5f * static_cast<float>(half), view);
            EdgeArrows edge;
            const auto arrows = edge.place({s}, view.first, view.second, kMargin, kFrame);
            REQUIRE(arrows.size() == 1u);
            CHECK(std::abs(arrows[0].x - s.at.x) < 0.01f);
            CHECK(std::abs(arrows[0].y - s.at.y) < 0.01f);
            CHECK(arrows[0].angle_rad == s.at.angle_rad);
        }
    }
}

TEST_CASE("Moved aside, an arrow still points its own plane's way") {
    std::vector<OffScreen> seen;
    for (std::size_t i = 0; i < 6; ++i) {
        // Not in their order round the edge, and at different distances, so drawn in another.
        const std::size_t mixed = (i * 5 + 2) % 6;
        seen.push_back(plane(i + 1, 40.0f + 1.5f * static_cast<float>(mixed), kViews[1],
                             kEnemyArrows, 700.0f + 400.0f * static_cast<float>((i * 3) % 7)));
    }
    EdgeArrows edge;
    const auto arrows = edge.place(seen, 640, 254, kMargin, kFrame);
    REQUIRE(arrows.size() == 6u);
    for (const OffScreen& s : seen) {
        CAPTURE(s.body);
        CHECK(of(arrows, s.body).angle_rad == s.at.angle_rad);
        CHECK(of(arrows, s.body).colour == enemy_arrow_colour(s.distance));
    }
}

TEST_CASE("Each enemy fighter off screen has its own arrow, side by side (#464)") {
    for (const auto& view : kViews) {
        CAPTURE(view.first);
        // Six, the most in the air for one player at Wave Scaling 1:1, all in one direction.
        for (int deg = 0; deg < 360; deg += 3) {
            CAPTURE(deg);
            std::vector<OffScreen> seen;
            for (std::size_t i = 0; i < 6; ++i) {
                seen.push_back(plane(i + 1, static_cast<float>(deg), view));
            }
            EdgeArrows edge;
            const auto arrows = edge.place(seen, view.first, view.second, kMargin, kFrame);
            REQUIRE(arrows.size() == 6u);
            for (std::size_t i = 0; i < arrows.size(); ++i) {
                // It points the plane's true way, on the edge, all of it in the view.
                CHECK(arrows[i].angle_rad == seen[i].at.angle_rad);
                for (const auto& [x, y] : arrow_outline(arrows[i].angle_rad, arrows[i].size)) {
                    CHECK(arrows[i].x + x > 0.0f);
                    CHECK(arrows[i].x + x < static_cast<float>(view.first));
                    CHECK(arrows[i].y + y > 0.0f);
                    CHECK(arrows[i].y + y < static_cast<float>(view.second));
                }
                for (std::size_t j = i + 1; j < arrows.size(); ++j) {
                    CAPTURE(i);
                    CAPTURE(j);
                    CHECK_FALSE(overlap(arrows[i], arrows[j]));
                }
            }
        }
    }
}

TEST_CASE("Arrows a few degrees apart don't overlap either, bombers' and friends' among them") {
    for (const auto& view : kViews) {
        CAPTURE(view.first);
        for (int deg = 0; deg < 360; deg += 5) {
            CAPTURE(deg);
            const auto d = static_cast<float>(deg);
            std::vector<OffScreen> seen = {
                plane(1, d, view), plane(2, d + 2.0f, view), plane(3, d + 5.0f, view),
                plane(4, d + 1.0f, view, kPlayerArrows), plane(5, d + 3.0f, view, kEscortArrows)};
            seen.push_back(plane(6, d + 4.0f, view));
            seen.back().bomber = true;
            EdgeArrows edge;
            const auto arrows = edge.place(seen, view.first, view.second, kMargin, kFrame);
            REQUIRE(arrows.size() == 6u);
            for (std::size_t i = 0; i < arrows.size(); ++i) {
                for (std::size_t j = i + 1; j < arrows.size(); ++j) {
                    CAPTURE(arrows[i].body);
                    CAPTURE(arrows[j].body);
                    CHECK_FALSE(overlap(arrows[i], arrows[j]));
                }
            }
        }
    }
}

TEST_CASE("Up to six arrows never overlap, whichever ways they point, round the corners too") {
    std::mt19937 dice(464); // the same every run
    std::uniform_real_distribution<float> any(0.0f, 360.0f);
    std::uniform_real_distribution<float> near(-25.0f, 25.0f);
    int overlaps = 0;
    for (const auto& view : kViews) {
        for (int round = 0; round < 3'000; ++round) {
            const float toward = any(dice);
            std::vector<OffScreen> seen;
            for (std::size_t i = 0; i < 6; ++i) {
                seen.push_back(plane(i + 1, toward + near(dice), view));
            }
            EdgeArrows edge;
            const auto arrows = edge.place(seen, view.first, view.second, kMargin, kFrame);
            for (std::size_t i = 0; i < arrows.size(); ++i) {
                for (std::size_t j = i + 1; j < arrows.size(); ++j) {
                    overlaps += overlap(arrows[i], arrows[j]) ? 1 : 0;
                }
            }
        }
    }
    CHECK(overlaps == 0);
}

TEST_CASE("Side by side: only those too close move, as little as they can, in their order") {
    const std::vector<float> room(4, 16.0f);
    // One on its own, a pair 6 px apart, and one well clear.
    const std::vector<float> nudge = spread_along({100.0f, 300.0f, 306.0f, 700.0f}, room, 1'000.0f);
    CHECK(nudge[0] == 0.0f);
    CHECK(nudge[1] == doctest::Approx(-5.0f)); // 10 px short of their room: 5 each
    CHECK(nudge[2] == doctest::Approx(5.0f));
    CHECK(nudge[3] == 0.0f);
    // The same whatever order they're given in.
    const std::vector<float> back = spread_along({700.0f, 306.0f, 300.0f, 100.0f}, room, 1'000.0f);
    CHECK(back[1] == doctest::Approx(5.0f));
    CHECK(back[2] == doctest::Approx(-5.0f));
    // A bigger one takes more of the edge.
    CHECK(spread_along({300.0f, 300.0f}, {16.0f, 28.0f}, 1'000.0f)[1] == doctest::Approx(11.0f));
    // Across the line's end, which is only its corner: the edge is closed.
    const std::vector<float> over = spread_along({998.0f, 4.0f}, {16.0f, 16.0f}, 1'000.0f);
    CHECK(over[0] == doctest::Approx(-5.0f));
    CHECK(over[1] == doctest::Approx(5.0f));
    CHECK(spread_along({}, {}, 1'000.0f).empty());
    CHECK(spread_along({5.0f}, {16.0f}, 1'000.0f) == std::vector<float>{0.0f});
}

TEST_CASE("A crowd squeezes together near its direction, every arrow kept, in order") {
    CHECK(squeeze_nudge(kFullNudgePx) == kFullNudgePx);
    CHECK(squeeze_nudge(-kFullNudgePx) == -kFullNudgePx);
    CHECK(squeeze_nudge(1e6f) <= kFarthestNudgePx);
    for (const std::size_t many : {std::size_t{20}, std::size_t{54}}) { // co-op's biggest waves
        CAPTURE(many);
        std::vector<float> along;
        for (std::size_t i = 0; i < many; ++i) {
            along.push_back(500.0f + 0.1f * static_cast<float>(i));
        }
        const std::vector<float> nudge =
            spread_along(along, std::vector<float>(many, kArrowRoomPx), 1'244.0f);
        for (std::size_t i = 0; i < many; ++i) {
            CHECK(std::abs(nudge[i]) <= kFarthestNudgePx);
            if (i > 0) {
                CHECK(along[i] + nudge[i] > along[i - 1] + nudge[i - 1]);
            }
        }
        // The middle ones still have their room; the outer ones are over one another.
        const std::size_t mid = many / 2;
        CHECK(along[mid] + nudge[mid] - along[mid - 1] - nudge[mid - 1] ==
              doctest::Approx(kArrowRoomPx).epsilon(0.01));
        CHECK(along[1] + nudge[1] - along[0] - nudge[0] < 0.25f * kArrowRoomPx);
    }
    // Each still has its own arrow.
    std::vector<OffScreen> seen;
    for (std::size_t i = 0; i < 20; ++i) {
        seen.push_back(plane(i + 1, 0.0f, kViews[1]));
    }
    EdgeArrows edge;
    CHECK(edge.place(seen, 640, 254, kMargin, kFrame).size() == 20u);
}

TEST_CASE("A squeezed crowd pushes a neighbour no further than it has to") {
    // A crowd in one place and one more, `gap` px to one side of it, then to the other.
    for (const auto& [many, gap] :
         {std::pair{20, 90.0f}, std::pair{11, 75.0f}, std::pair{20, 60.0f}, std::pair{40, 30.0f}}) {
        CAPTURE(many);
        CAPTURE(gap);
        for (const float side : {1.0f, -1.0f}) {
            CAPTURE(side);
            const auto n = static_cast<std::size_t>(many);
            std::vector<float> along(n, 500.0f);
            along.push_back(500.0f + side * gap);
            const std::vector<float> nudge =
                spread_along(along, std::vector<float>(n + 1, kArrowRoomPx), 1'244.0f);
            float end = 0.0f; // how far out the crowd reaches on that side
            for (std::size_t i = 0; i < n; ++i) {
                end = std::max(end, side * nudge[i]);
            }
            const float stands = gap + side * nudge[n];
            CHECK(stands >= gap - 0.01f); // never toward the crowd
            // At its own place if the crowd leaves it room there, else just beside the crowd (or,
            // squeezed itself, nearer).
            CHECK(stands <= std::max(gap, end + kArrowRoomPx) + 0.01f);
        }
    }
    // 20, and one 90 px off that has all its room: it doesn't move.
    std::vector<float> along(20, 500.0f);
    along.push_back(590.0f);
    CHECK(spread_along(along, std::vector<float>(21, kArrowRoomPx), 1'244.0f)[20] ==
          doctest::Approx(0.0f));
}

TEST_CASE("Two in almost the same direction don't keep changing places (a shaking view)") {
    for (const auto& view : kViews) {
        CAPTURE(view.first);
        // All the way round, and at the corners themselves: the edge's line starts at the top left.
        std::vector<float> ways;
        for (int deg = 0; deg < 360; deg += 2) {
            ways.push_back(static_cast<float>(deg));
        }
        const float corner = std::atan2(static_cast<float>(view.second) * 0.5f - kMargin,
                                        static_cast<float>(view.first) * 0.5f - kMargin) *
                             180.0f / std::numbers::pi_v<float>;
        ways.insert(ways.end(), {corner, 180.0f - corner, 180.0f + corner, 360.0f - corner});
        for (const float way : ways) {
            CAPTURE(way);
            EdgeArrows edge;
            PlacedArrow was;
            for (int i = 0; i < 30; ++i) {
                // Each a hair past the other in turn.
                const float off = i % 2 == 0 ? 0.01f : -0.01f;
                const auto arrows =
                    edge.place({plane(1, way + off, view), plane(2, way - off, view)}, view.first,
                               view.second, kMargin, kFrame);
                const PlacedArrow& now = of(arrows, 1);
                if (i > 0) {
                    CHECK(std::hypot(now.x - was.x, now.y - was.y) < 1.5f);
                }
                was = now;
            }
        }
    }
}

TEST_CASE("Frame by frame no arrow jumps, while one goes all the way round past the others") {
    for (const auto& view : kViews) {
        CAPTURE(view.first);
        EdgeArrows edge;
        std::vector<OffScreen> last;
        std::vector<PlacedArrow> before;
        for (int step = 0; step <= 1'500; ++step) {
            CAPTURE(step);
            const std::vector<OffScreen> seen = {plane(1, 17.0f, view), plane(2, 21.0f, view),
                                                 plane(3, 90.0f, view), plane(4, 92.0f, view),
                                                 plane(5, 0.25f * static_cast<float>(step), view)};
            const auto now = edge.place(seen, view.first, view.second, kMargin, kFrame);
            for (std::size_t i = 0; step > 0 && i < seen.size(); ++i) {
                const PlacedArrow& a = of(before, seen[i].body);
                const PlacedArrow& b = of(now, seen[i].body);
                const float own = std::hypot(seen[i].at.x - last[i].at.x, //
                                             seen[i].at.y - last[i].at.y);
                CHECK(std::hypot(b.x - a.x, b.y - a.y) < 1.5f * own + 0.3f * kArrowRoomPx);
            }
            last = seen;
            before = now;
        }
    }
}

TEST_CASE("One moving a little moves the places taken a little, across the line's end too") {
    // Three hold still while one goes all the way round, past each of them.
    const float length = 1'244.0f;
    const std::vector<float> room(4, kArrowRoomPx);
    std::vector<float> at = {200.0f, 210.0f, 700.0f, 0.0f};
    std::vector<float> was = spread_along(at, room, length);
    for (float along = 0.25f; along < length; along += 0.25f) {
        CAPTURE(along);
        at[3] = along;
        const std::vector<float> now = spread_along(at, room, length);
        // (Where it passes another, those two change places: sorted, the places barely move.)
        std::vector<float> before;
        std::vector<float> after;
        for (std::size_t i = 0; i < at.size(); ++i) {
            before.push_back((i == 3 ? along - 0.25f : at[i]) + was[i]);
            after.push_back(at[i] + now[i]);
        }
        std::sort(before.begin(), before.end());
        std::sort(after.begin(), after.end());
        // (Past either end of the edge a place is written a whole length on: the same one.)
        for (std::size_t i = 0; i < at.size(); ++i) {
            CHECK(std::abs(std::remainder(after[i] - before[i], length)) < 0.3f);
        }
        was = now;
    }
}

TEST_CASE("The nudges slide when an arrow arrives or two change places") {
    const std::pair<int, int> view = kViews[1];
    const auto place = [&view](EdgeArrows& edge, const std::vector<OffScreen>& seen) {
        return edge.place(seen, view.first, view.second, kMargin, kFrame);
    };
    EdgeArrows edge;
    const float alone = of(place(edge, {plane(1, 0.0f, view)}), 1).y;
    CHECK(alone == doctest::Approx(127.0f)); // the middle of the right side
    // Another in the same direction: the first starts across a little at a time, and gets there.
    const std::vector<OffScreen> both = {plane(1, 0.0f, view), plane(2, 0.0f, view)};
    float y = of(place(edge, both), 1).y;
    CHECK(y < alone);
    CHECK(alone - y < 0.25f * kArrowRoomPx);
    CHECK(of(place(edge, both), 2).y ==
          doctest::Approx(alone + 0.5f * kArrowRoomPx)); // the new one
    for (int i = 0; i < 30; ++i) {
        const float next = of(place(edge, both), 1).y;
        CHECK(next <= y);
        y = next;
    }
    CHECK(y == doctest::Approx(alone - 0.5f * kArrowRoomPx).epsilon(0.001));
    // One goes plainly past the other: they change places, and neither jumps.
    const std::vector<OffScreen> passed = {plane(1, 0.5f, view), plane(2, -0.5f, view)};
    const float own = passed[0].at.y - alone;
    CHECK(std::abs(of(place(edge, passed), 1).y - y) < own + 0.25f * kArrowRoomPx);
    for (int i = 0; i < 30; ++i) {
        (void)place(edge, passed);
    }
    CHECK(of(place(edge, passed), 1).y > of(place(edge, passed), 2).y);
    // The other goes: the first slides home, not at once. Cleared, it's there straight away.
    CHECK(of(place(edge, {plane(1, 0.0f, view)}), 1).y > alone + 0.25f * kArrowRoomPx);
    edge.clear();
    CHECK(of(place(edge, {plane(1, 0.0f, view)}), 1).y == doctest::Approx(alone));
}

TEST_CASE("Teammates, escorts and bombers in about the same direction share an arrow") {
    const std::pair<int, int> view = kViews[1];
    std::vector<OffScreen> seen = {
        plane(1, 0.0f, view, kPlayerArrows, 900.0f),  plane(2, 8.0f, view, kPlayerArrows, 400.0f),
        plane(3, 4.0f, view, kEscortArrows, 500.0f),  plane(4, 2.0f, view, kEnemyArrows, 3'000.0f),
        plane(5, 6.0f, view, kEnemyArrows, 2'000.0f), plane(6, 5.0f, view, kEnemyArrows, 600.0f)};
    seen[3].bomber = true;
    seen[4].bomber = true;
    EdgeArrows edge;
    const auto arrows = edge.place(seen, view.first, view.second, kMargin, kFrame);
    REQUIRE(arrows.size() == 4u); // teammates', the escort's, the bombers' and a fighter's
    CHECK(of(arrows, 2).colour == kTeammateArrow); // toward the nearest
    CHECK(of(arrows, 3).colour == kEscortArrow);
    CHECK(of(arrows, 5).size == kBomberArrowSize);
    CHECK(of(arrows, 5).colour == enemy_arrow_colour(2'000.0f));
    CHECK(of(arrows, 6).size == 1.0f);
    CHECK(edge.place({}, view.first, view.second, kMargin, kFrame).empty());
}

TEST_CASE("Farther enemies' arrows are darker, and never look like another side's (#464)") {
    CHECK(enemy_arrow_colour(0.0f) == kEnemyArrow);
    CHECK(enemy_arrow_colour(kArrowNearU) == kEnemyArrow);
    CHECK(enemy_arrow_colour(kArrowFarU) == enemy_arrow_colour(50'000.0f));
    const auto red = [](Colour c) { return static_cast<int>((c >> 16u) & 0xffu); };
    int last = 300;
    for (const float u : {400.0f, 800.0f, 1'500.0f, 3'000.0f, 6'000.0f}) {
        CAPTURE(u);
        const Colour c = enemy_arrow_colour(u);
        CHECK(red(c) < last - 15); // plainly darker at each step
        last = red(c);
        CHECK((c >> 24u) == 0xffu);
        for (const Colour other : {kTeammateArrow, kEscortArrow, kLockedArrow}) {
            CHECK(colour_distance(c, other) > 150.0f);
        }
    }
    CHECK(last >= 100); // still red, not black
}

TEST_CASE("The locked enemy is white however far, and on top; friends are over the enemies") {
    const std::pair<int, int> view = kViews[1];
    std::vector<OffScreen> seen = {
        plane(1, 0.0f, view, kEnemyArrows, 6'000.0f), plane(2, 0.0f, view, kEnemyArrows, 500.0f),
        plane(3, 0.0f, view, kPlayerArrows, 700.0f), plane(4, 0.0f, view, kEnemyArrows, 2'000.0f)};
    seen[0].locked = true;
    EdgeArrows edge;
    const auto arrows = edge.place(seen, view.first, view.second, kMargin, kFrame);
    REQUIRE(arrows.size() == 4u);
    CHECK(arrows[0].body == 4u); // the farther enemy
    CHECK(arrows[1].body == 2u); // the nearer over it
    CHECK(arrows[2].body == 3u); // the teammate
    CHECK(arrows[3].body == 1u); // the locked
    CHECK(arrows[3].colour == kLockedArrow);
}
