#include "core/view.hpp"

#include "core/camera.hpp"
#include "core/view_xf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("fit_view uses the largest whole scale and shows more world on uneven screens") {
    CHECK(fit_view(1920, 1080) == ViewFit{4, 480, 270});
    CHECK(fit_view(2560, 1440) == ViewFit{5, 512, 288});
    CHECK(fit_view(1280, 800) == ViewFit{2, 640, 400}); // Steam Deck
    CHECK(fit_view(3840, 2160) == ViewFit{8, 480, 270});
    CHECK(fit_view(1366, 768) == ViewFit{2, 683, 384}); // the partial last pixel is cropped
    CHECK(fit_view(960, 540) == ViewFit{2, 480, 270});
    CHECK(fit_view(1440, 810) == ViewFit{3, 480, 270});
}

TEST_CASE("fit_view never goes below 1x") {
    CHECK(fit_view(400, 200) == ViewFit{1, 400, 200}); // smaller than the art: shows less
    CHECK(fit_view(0, 0) == ViewFit{1, 1, 1});
    CHECK(fit_view(5000, 100) == ViewFit{1, 5000, 100});
}

TEST_CASE("start_window is the largest 480x270 multiple that fits with a title bar") {
    CHECK(start_window(1920, 1040) == WindowSize{1440, 810}); // 1080p minus a taskbar
    CHECK(start_window(2560, 1400) == WindowSize{2400, 1350});
    CHECK(start_window(1280, 800) == WindowSize{960, 540});
    CHECK(start_window(3840, 2120) == WindowSize{3360, 1890});
    CHECK(start_window(600, 300) == WindowSize{480, 270}); // at least 1x
}

TEST_CASE("Depth: full size at your height, a quarter for the deck from the ceiling, 1.5x above") {
    CHECK(depth_scale(300.0f, 300.0f, 600.0f, 0.25f) == doctest::Approx(1.0f));
    CHECK(depth_scale(0.0f, 600.0f, 600.0f, 0.25f) == doctest::Approx(0.25f));
    CHECK(depth_scale(300.0f, 600.0f, 600.0f, 0.25f) == doctest::Approx(0.625f));
    CHECK(depth_scale(600.0f, 0.0f, 600.0f, 0.25f) == doctest::Approx(1.5f));
    CHECK(depth_scale(2000.0f, 0.0f, 600.0f, 0.25f) == doctest::Approx(1.5f));
    CHECK(depth_scale(-500.0f, 600.0f, 600.0f, 0.25f) == doctest::Approx(0.25f));
    for (const float eye : {0.0f, 150.0f, 450.0f, 600.0f}) {
        CHECK(depth_scale(0.0f, eye, 600.0f, 0.25f) ==
              doctest::Approx(ground_zoom(eye, 600.0f, 0.25f)));
    }
}

TEST_CASE("Sprite sizes round to the nearest eighth, from a quarter to 1.5x") {
    CHECK(size_step(1.0f) == 8);
    CHECK(size_step(0.93f) == 7);
    CHECK(size_step(0.25f) == 2);
    CHECK(size_step(0.1f) == 2);
    CHECK(size_step(1.5f) == 12);
    CHECK(size_step(3.0f) == 12);
}

TEST_CASE("The view scales the world about its centre, by each point's depth") {
    const ScreenPt focus = to_screen(1000.0f, 2000.0f, 600.0f * 0.6f);
    const ViewXf xf = make_view(focus, 600.0f, 600.0f, 0.25f, 480, 270);
    const ScreenPt centre = xf.at(1000.0f, 2000.0f, 360.0f);
    CHECK(centre.x == doctest::Approx(240.0f).epsilon(0.005));
    // A ground point is drawn a quarter as far from the centre as it is in iso pixels.
    const ScreenPt s = to_screen(1100.0f, 2000.0f, 0.0f);
    const ScreenPt g = xf.at(1100.0f, 2000.0f, 0.0f);
    CHECK(g.x - xf.cx == doctest::Approx((s.x - xf.focus.x) * 0.25f));
    CHECK(g.y - xf.cy == doctest::Approx((s.y - xf.focus.y) * 0.25f));
    // A point at your height isn't scaled.
    const ScreenPt s2 = to_screen(1100.0f, 2000.0f, 600.0f);
    CHECK(xf.at(1100.0f, 2000.0f, 600.0f).x - xf.cx == doctest::Approx(s2.x - xf.focus.x));
    // A length at a height scales with that height's depth.
    CHECK(xf.at(1010.0f, 2000.0f, 300.0f).x - xf.at(1000.0f, 2000.0f, 300.0f).x ==
          doctest::Approx(10.0f * std::numbers::sqrt2_v<float> * 0.625f));
}

TEST_CASE("What falls from your height keeps falling down the view, from any height (#324)") {
    // The game's view: the ground a quarter size from 30,000 ft and a tenth from 65,000 ft, framed
    // by the camera as in flight (heading north, the default lead).
    for (const float eye : {40.0f, 200.0f, 400.0f, 600.0f, 900.0f, 1300.0f}) {
        CAPTURE(eye);
        Body plane;
        plane.x = 1000.0f;
        plane.y = 2000.0f;
        plane.z = eye;
        Camera cam;
        const CameraParams p;
        cam.snap_to(plane, p, 270.0f, ground_zoom(eye, 600.0f, 0.25f, 1300.0f, 0.1f));
        const ViewXf xf =
            make_view(cam.focus(), eye, 600.0f, 0.25f, 480, 270, cam.drop(), 1300.0f, 0.1f);
        // A bomb straight below the plane, one well ahead and to the side of it, and one a
        // little south of it, drawn 10 px below the point the view is scaled about (further
        // south, at great heights, the north-south place still shrinks faster than the drop
        // grows near the ground: design/planes.md, Depth).
        const float d = to_screen(1000.0f, 2000.0f, eye).y - xf.focus.y;
        const float south = 2000.0f - (10.0f - d) / (0.5f * std::numbers::sqrt2_v<float>);
        for (const auto& [bx, by] : {std::pair{1000.0f, 2000.0f}, std::pair{1060.0f, 2090.0f},
                                     std::pair{1000.0f, south}}) {
            float last = xf.at(bx, by, eye).y;
            for (int i = 1; i <= 200; ++i) {
                const float z = eye * (1.0f - static_cast<float>(i) / 200.0f);
                const float y = xf.at(bx, by, z).y;
                CHECK(y > last);
                last = y;
            }
        }
        // The ground, your height and everything across are drawn where they were.
        const float k0 = xf.scale_at(0.0f);
        const ScreenPt g = to_screen(1060.0f, 2090.0f, 0.0f);
        CHECK(xf.at(1060.0f, 2090.0f, 0.0f).x == doctest::Approx((g.x - xf.focus.x) * k0 + xf.cx));
        CHECK(xf.at(1060.0f, 2090.0f, 0.0f).y == doctest::Approx((g.y - xf.focus.y) * k0 + xf.cy));
        const ScreenPt e = to_screen(1060.0f, 2090.0f, eye);
        CHECK(xf.at(1060.0f, 2090.0f, eye).y == doctest::Approx((e.y - xf.focus.y) + xf.cy));
        const ScreenPt m = to_screen(1060.0f, 2090.0f, eye * 0.5f);
        CHECK(xf.at(1060.0f, 2090.0f, eye * 0.5f).x ==
              doctest::Approx((m.x - xf.focus.x) * xf.scale_at(eye * 0.5f) + xf.cx));
        // Just above the ground it meets the ground's own place.
        CHECK(xf.at(1060.0f, 2090.0f, 0.01f).y ==
              doctest::Approx(xf.at(1060.0f, 2090.0f, 0.0f).y).epsilon(1e-4));
        // Above you, nothing changed.
        const ScreenPt a = to_screen(1060.0f, 2090.0f, eye + 100.0f);
        const float ka = xf.scale_at(eye + 100.0f);
        CHECK(xf.at(1060.0f, 2090.0f, eye + 100.0f).x ==
              doctest::Approx((a.x - xf.focus.x) * ka + xf.cx));
        CHECK(xf.at(1060.0f, 2090.0f, eye + 100.0f).y ==
              doctest::Approx((a.y - xf.focus.y) * ka + xf.cy));
    }
    // From 30,000 ft the drop is drawn 60 px at the ground, as before, and never more on the way
    // (it was 80 px at 20,000 ft below, then back up).
    CHECK(drop_scale(600.0f, 600.0f, 0.25f) == doctest::Approx(0.25f));
    CHECK(400.0f * drop_scale(400.0f, 600.0f, 0.25f) < 600.0f * 0.25f);
    CHECK(drop_scale(0.0f, 600.0f, 0.25f) == 1.0f);
    CHECK(drop_scale(100.0f, 0.0f, 1.0f) == 1.0f);
}

TEST_CASE("Edge arrows: none for what's on screen, else on the edge toward it") {
    const EdgeArrow in = edge_arrow(100.0f, 100.0f, 480, 270, 10.0f);
    CHECK(in.on_screen);
    const EdgeArrow right = edge_arrow(2000.0f, 135.0f, 480, 270, 10.0f);
    CHECK_FALSE(right.on_screen);
    CHECK(right.x == doctest::Approx(470.0f));
    CHECK(right.y == doctest::Approx(135.0f));
    CHECK(right.angle_rad == doctest::Approx(0.0f));
    const EdgeArrow below = edge_arrow(240.0f, 900.0f, 480, 270, 10.0f);
    CHECK(below.y == doctest::Approx(260.0f));
    CHECK(below.angle_rad == doctest::Approx(1.5707963f));
    const EdgeArrow corner = edge_arrow(-760.0f, -865.0f, 480, 270, 10.0f); // up and left
    CHECK(corner.y == doctest::Approx(10.0f));
    CHECK(corner.x < 240.0f);
    CHECK(corner.x > 10.0f);
}

TEST_CASE("An edge arrow's tip is plain whichever way it points, and stays in the view (#461)") {
    for (int deg = 0; deg < 360; deg += 15) {
        CAPTURE(deg);
        const float angle = static_cast<float>(deg) * std::numbers::pi_v<float> / 180.0f;
        const auto shape = arrow_outline(angle, 1.0f);
        const auto apart = [&shape](std::size_t i, std::size_t j) {
            return std::hypot(shape[i][0] - shape[j][0], shape[i][1] - shape[j][1]);
        };
        // The tip lies that way, and its two sides are far longer than the back is wide.
        CHECK(shape[0][0] == doctest::Approx(7.0f * std::cos(angle)).epsilon(0.001));
        CHECK(shape[0][1] == doctest::Approx(7.0f * std::sin(angle)).epsilon(0.001));
        CHECK(apart(0, 1) == doctest::Approx(apart(0, 3)));
        CHECK(apart(0, 1) > 1.4f * apart(1, 3));
        // A bomber's, the biggest, stays inside the view wherever it stands on its edge.
        const EdgeArrow a = edge_arrow(320.0f + 5'000.0f * std::cos(angle),
                                       126.0f + 5'000.0f * std::sin(angle), 640, 252, 12.0f);
        REQUIRE_FALSE(a.on_screen);
        for (const auto& [x, y] : arrow_outline(a.angle_rad, 1.7f)) {
            CHECK(a.x + x > 0.0f);
            CHECK(a.x + x < 640.0f);
            CHECK(a.y + y > 0.0f);
            CHECK(a.y + y < 252.0f);
        }
    }
}

TEST_CASE("Planes in about the same direction share one arrow, toward the nearest") {
    // angle (rad), distance, a bomber, locked
    const std::vector<Sighting> seen = {{0.0f, 900.0f, true, false},
                                        {0.3f, 400.0f, false, false}, // the nearest
                                        {3.1f, 700.0f, false, false},
                                        {-3.1f, 800.0f, false, true}, // the same way, wrapped
                                        {1.6f, 500.0f, false, false}};
    const std::vector<ArrowGroup> groups = group_arrows(seen, 0.45f);
    REQUIRE(groups.size() == 3u);
    CHECK(groups[0].nearest == 1u);
    CHECK(groups[0].bomber); // any of them a bomber: a bigger arrow
    CHECK_FALSE(groups[0].locked);
    CHECK(groups[1].nearest == 4u);
    CHECK_FALSE(groups[1].bomber);
    CHECK(groups[2].nearest == 2u);
    CHECK(groups[2].locked); // the locked one among them: a white arrow
    CHECK(groups[0].members == std::vector<std::size_t>{1, 0}); // the nearest first
    CHECK(groups[1].members == std::vector<std::size_t>{4});
    CHECK(groups[2].members == std::vector<std::size_t>{2, 3});
    CHECK(group_arrows({}, 0.45f).empty());
}

TEST_CASE("The play area zooms out by whole scales below the view's, above the dashboard") {
    const auto at = [](int w, int h, Zoom z) { return fit_world(fit_view(w, h), w, 80, z); };
    // 1080p: 4x as before, then 3x and 2x; the 760 px above the dashboard.
    CHECK(at(1920, 1080, Zoom::Close) == ViewFit{4, 480, 190});
    CHECK(at(1920, 1080, Zoom::Medium) == ViewFit{3, 640, 254});
    CHECK(at(1920, 1080, Zoom::Far) == ViewFit{2, 960, 380});
    CHECK(at(2560, 1440, Zoom::Close) == ViewFit{5, 512, 208});
    CHECK(at(2560, 1440, Zoom::Medium) == ViewFit{4, 640, 260});
    CHECK(at(1280, 800, Zoom::Medium) == ViewFit{1, 1280, 640}); // Steam Deck
    CHECK(at(1280, 800, Zoom::Far) == ViewFit{1, 1280, 640});    // no further out than 1x
    CHECK(at(480, 270, Zoom::Far) == ViewFit{1, 480, 190});
    // Close is the view itself above the dashboard, whatever the window.
    for (const auto& [w, h] : {std::pair{1366, 768}, std::pair{1440, 810}, std::pair{3840, 2160}}) {
        const ViewFit view = fit_view(w, h);
        const ViewFit world = at(w, h, Zoom::Close);
        CHECK(world == ViewFit{view.scale, view.w, view.h - 80});
    }
}

TEST_CASE("Zoom steps stop at both ends, and have names") {
    CHECK(zoom_step(Zoom::Medium, -1) == Zoom::Close);
    CHECK(zoom_step(Zoom::Close, -1) == Zoom::Close);
    CHECK(zoom_step(Zoom::Medium, 1) == Zoom::Far);
    CHECK(zoom_step(Zoom::Far, 1) == Zoom::Far);
    Zoom z = Zoom::Close;
    CHECK(parse_zoom("far", z));
    CHECK(z == Zoom::Far);
    CHECK(std::string(zoom_name(z)) == "far");
    CHECK_FALSE(parse_zoom("huge", z));
}

TEST_CASE("A ring on the ground: half as high as it's wide, shrinking with the ground") {
    CHECK(ground_ring_size(6.0f, 1.0f, 5) == RingSize{8, 4});
    CHECK(ground_ring_size(6.0f, 0.8f, 5) == RingSize{7, 4});  // the usual height
    CHECK(ground_ring_size(6.0f, 0.25f, 5) == RingSize{5, 3}); // from the ceiling: still seen
    for (const auto& [w, h] : {std::pair{8, 4}, std::pair{7, 4}, std::pair{5, 3}}) {
        const auto ring = ellipse_outline(w, h);
        const auto has = [&ring](int x, int y) {
            return std::find(ring.begin(), ring.end(), std::array{x, y}) != ring.end();
        };
        CHECK(has(w, 0));
        CHECK(has(-w, 0));
        CHECK(has(0, h));
        CHECK(has(0, -h));
        CHECK_FALSE(has(0, 0)); // hollow
        for (const auto& [x, y] : ring) {
            CHECK(std::abs(x) <= w);
            CHECK(std::abs(y) <= h);
            CHECK(has(-x, y));
            CHECK(has(x, -y));
            // Unbroken: each pixel touches at least two others of the ring.
            int touching = 0;
            for (const auto& [u, v] : ring) {
                touching += std::abs(u - x) <= 1 && std::abs(v - y) <= 1 && (u != x || v != y);
            }
            CHECK(touching >= 2);
        }
    }
}

TEST_CASE("The ground cross-fades from the near level to the far one around 30,000 ft (#341)") {
    const float c = 600.0f;
    const float top = 1300.0f;
    CHECK(ground_blend(0.0f, c, top) == 0.0f);
    CHECK(ground_blend(0.8f * c, c, top) == 0.0f); // the near ground alone up to here
    CHECK(ground_blend(c, c, top) == doctest::Approx(0.5f));
    CHECK(ground_blend(1.2f * c, c, top) == 1.0f); // the far ground alone from here
    CHECK(ground_blend(top, c, top) == 1.0f);
    // Smooth and rising all the way across.
    float last = 0.0f;
    for (float z = 0.8f * c; z <= 1.2f * c; z += 4.0f) {
        const float now = ground_blend(z, c, top);
        CHECK(now >= last);
        CHECK(now - last < 0.06f); // no jump
        last = now;
    }
    // No ceiling above 30,000 ft, so no far ground to fade to.
    CHECK(ground_blend(top, c, c) == 0.0f);
    CHECK(ground_blend(top, 0.0f, top) == 0.0f);
}

TEST_CASE("Which ground to make ahead: the far one for the climb, the near one for the dive") {
    const float c = 600.0f;
    const float top = 1300.0f;
    CHECK(ground_to_warm(0.0f, c, top) == GroundWarm::None);
    CHECK(ground_to_warm(0.7f * c, c, top) == GroundWarm::None);
    // From 0.7 ceilings up to the top of the cross-fade: the far ground.
    CHECK(ground_to_warm(0.71f * c, c, top) == GroundWarm::Far);
    CHECK(ground_to_warm(c, c, top) == GroundWarm::Far);
    CHECK(ground_to_warm(1.19f * c, c, top) == GroundWarm::Far);
    // Above it, until 1.5 ceilings: the near ground, ready before the dive's cross-fade starts.
    CHECK(ground_to_warm(1.2f * c, c, top) == GroundWarm::Near);
    CHECK(ground_to_warm(1.49f * c, c, top) == GroundWarm::Near);
    CHECK(ground_to_warm(1.5f * c, c, top) == GroundWarm::None);
    CHECK(ground_to_warm(top, c, top) == GroundWarm::None);
    // No ceiling above 30,000 ft: no switch, so nothing to make ahead.
    CHECK(ground_to_warm(0.9f * c, c, c) == GroundWarm::None);
    CHECK(ground_to_warm(0.9f * c, 0.0f, top) == GroundWarm::None);
    // The near ground is never warmed while it is being drawn below the cross-fade, nor the far one
    // while it is drawn alone: each only the stretch before it is.
    for (float z = 0.0f; z < 1.6f * c; z += 5.0f) {
        const bool far_range = z > 0.7f * c && z < 1.2f * c;
        const bool near_range = z >= 1.2f * c && z < 1.5f * c;
        CAPTURE(z);
        CHECK((ground_to_warm(z, c, top) == GroundWarm::Far) == far_range);
        CHECK((ground_to_warm(z, c, top) == GroundWarm::Near) == near_range);
    }
}

TEST_CASE("The warm rectangle is what a level's pixels show at 36,000 ft, plus 4 pixels round") {
    const ViewXf xf =
        make_view({1000.0f, 500.0f}, 700.0f, 600.0f, 0.25f, 480, 270, 0.0f, 1300.0f, 0.1f);
    // The ground's size 36,000 ft up: 0.25 - 0.15 x (120 / 700).
    const float seen = depth_scale(0.0f, 720.0f, 600.0f, 0.25f, 1300.0f, 0.1f);
    CHECK(seen == doctest::Approx(0.25f - 0.15f * 120.0f / 700.0f));
    // Near ground (step 1): a near pixel is `seen` view pixels there.
    const WarmRect near = warm_rect(xf, 480, 270, 1);
    CHECK(near.w == static_cast<int>(480.0f / seen) + 8);
    CHECK(near.h == static_cast<int>(270.0f / seen) + 8);
    CHECK(near.x == static_cast<int>(std::floor(xf.focus.x - 240.0f / seen)) - 4);
    CHECK(near.y == static_cast<int>(std::floor(xf.focus.y - 135.0f / seen)) - 4);
    // Far ground (step 2): half as many pixels each way, over the same ground.
    const WarmRect far = warm_rect(xf, 480, 270, 2);
    CHECK(far.w == static_cast<int>(480.0f / (2.0f * seen)) + 8);
    CHECK(far.x == static_cast<int>(std::floor(xf.focus.x / 2.0f - 240.0f / (2.0f * seen))) - 4);
    CHECK(std::abs((near.w - 8) - 2 * (far.w - 8)) <= 1);
    // It covers what the view needs when drawn there, which is more than at 30,000 ft.
    CHECK(near.w > 480 * 4 + 8);
}
