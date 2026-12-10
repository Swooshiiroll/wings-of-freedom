#include "core/camera.hpp"
#include "core/view_xf.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include <doctest/doctest.h>

using namespace wof;

namespace {
Body plane_at(float x, float y, float z, float heading) {
    Body b;
    b.x = x;
    b.y = y;
    b.z = z;
    b.heading_deg = heading;
    return b;
}
} // namespace

TEST_CASE("Low down, the camera aims a little above halfway up from the shadow to the plane") {
    CameraParams p;
    p.lead_u = 0.0f;
    Camera cam;
    const Body b = plane_at(1000.0f, 2000.0f, 100.0f, 0.0f);
    cam.snap_to(b, p);
    const ScreenPt plane = to_screen(b.x, b.y, b.z);
    const ScreenPt shadow = to_screen(b.x, b.y, 0.0f);
    CHECK(cam.focus().x == doctest::Approx(plane.x));
    CHECK(cam.focus().y == doctest::Approx(shadow.y + (plane.y - shadow.y) * 0.6f));
}

TEST_CASE("The camera leads along the heading, so north leads straight up") {
    CameraParams p; // lead 10 u
    Camera cam;
    const Body b = plane_at(1000.0f, 2000.0f, 0.0f, 0.0f);
    cam.snap_to(b, p);
    CHECK(cam.lead().x == doctest::Approx(0.0f));
    CHECK(cam.lead().y == doctest::Approx(10.0f));
    const ScreenPt centre = to_screen(b.x, b.y);
    CHECK(cam.focus().x == doctest::Approx(centre.x));
    CHECK(cam.focus().y < centre.y); // up
}

TEST_CASE("After a turn the lead eases round instead of jumping") {
    CameraParams p;
    Camera cam;
    Body b = plane_at(0.0f, 0.0f, 0.0f, 0.0f);
    cam.snap_to(b, p);     // leading north
    b.heading_deg = 90.0f; // now east
    cam.follow(b, p);
    CHECK(cam.lead().x > 0.0f);
    CHECK(cam.lead().x < 1.0f); // one tick in: only a little way round
    for (int i = 0; i < 5 * 60; ++i) {
        cam.follow(b, p);
    }
    CHECK(cam.lead().x == doctest::Approx(10.0f).epsilon(0.01));
    CHECK(cam.lead().y == doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("focus interpolates between the last two ticks") {
    CameraParams p;
    p.lead_u = 0.0f;
    Camera cam;
    Body b = plane_at(0.0f, 0.0f, 0.0f, 0.0f);
    cam.snap_to(b, p);
    const ScreenPt before = cam.focus();
    b.y = 10.0f;
    cam.follow(b, p);
    const ScreenPt after = cam.focus(1.0f);
    const ScreenPt half = cam.focus(0.5f);
    CHECK(cam.focus(0.0f).x == doctest::Approx(before.x));
    CHECK(half.x == doctest::Approx((before.x + after.x) * 0.5f));
    CHECK(half.y == doctest::Approx((before.y + after.y) * 0.5f));
}

TEST_CASE("view_origin snaps the view to whole art pixels") {
    CHECK(view_origin({100.4f, 50.6f}, 480, 270) == PixelPt{-140, -84});
    CHECK(view_origin({0.0f, 0.0f}, 512, 288) == PixelPt{-256, -144});
    CHECK(view_origin({-0.6f, 0.6f}, 2, 2) == PixelPt{-2, 0});
}

TEST_CASE("Your plane stays near the middle as you climb, the shadow gap growing then holding") {
    CameraParams p;
    p.lead_u = 0.0f;
    // The whole view, and some shorter ones (above the dashboard).
    for (const int view_h : {270, 174, 190, 206}) {
        const auto h = static_cast<float>(view_h);
        float last_gap = -1.0f;
        for (float z = 0.0f; z <= 600.0f; z += 10.0f) {
            CAPTURE(view_h);
            CAPTURE(z);
            Camera cam;
            const Body b = plane_at(1000.0f, 2000.0f, z, 0.0f);
            cam.snap_to(b, p, h, ground_zoom(z, 600.0f, 0.25f));
            const ViewXf xf = make_view(cam.focus(), z, 600.0f, 0.25f, 480, view_h, cam.drop());
            const ScreenPt plane = xf.at(b.x, b.y, z);
            const ScreenPt shadow = xf.at(b.x, b.y, 0.0f);
            const float gap = shadow.y - plane.y;
            CHECK(plane.x == doctest::Approx(240.0f).epsilon(0.01));
            CHECK(plane.y <= h * 0.5f + 1.0f);
            CHECK(plane.y >= h * 0.5f - kCameraRise - 1.0f);
            CHECK(gap >= last_gap - 1.0f); // whole-pixel snapping wobbles by a pixel
            CHECK(gap <= kCameraGap + 1.0f);
            CHECK(shadow.y < h);
            last_gap = gap;
        }
        CHECK(last_gap == doctest::Approx(kCameraGap).epsilon(0.02));
    }
}

TEST_CASE("The gap is what it was low down, and the default lead moves the plane only a little") {
    CameraParams p;
    Camera cam;
    const Body b = plane_at(1000.0f, 2000.0f, 160.0f, 90.0f); // heading east
    cam.snap_to(b, p, 174.0f, ground_zoom(160.0f, 600.0f, 0.25f));
    const ViewXf xf = make_view(cam.focus(), 160.0f, 600.0f, 0.25f, 480, 174, cam.drop());
    const ScreenPt plane = xf.at(b.x, b.y, b.z);
    CHECK(std::abs(plane.x - 240.0f) <= 15.0f);
    CHECK(plane.x < 240.0f); // behind the middle, looking ahead
    CHECK(xf.at(b.x, b.y, 0.0f).y - plane.y == doctest::Approx(56.0f).epsilon(0.05));
}

// A plane flying straight and level at a constant speed, the camera holding it, drawn at a frame
// rate of its own: how far does the plane's place on screen wander once the lead has settled?
namespace {
struct Wander {
    float snapped = 0.0f; // from the ground's view (focus snapped to whole pixels)
    float smooth = 0.0f;  // from smooth_view
    bool ground_whole = true;
};
Wander wander_of(float heading, float speed, float frame_hz) {
    constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;
    const CameraParams p;
    Body b = plane_at(1000.0f, 1000.0f, 160.0f, heading);
    Camera cam;
    cam.snap_to(b, p, 174.0f, ground_zoom(b.z, 600.0f, 0.25f));
    Body prev = b;
    float acc = 0.0f;
    Wander w;
    float lo_s[2] = {1e9f, 1e9f}, hi_s[2] = {-1e9f, -1e9f};
    float lo_m[2] = {1e9f, 1e9f}, hi_m[2] = {-1e9f, -1e9f};
    const int frames = static_cast<int>(frame_hz * 14.0f);
    for (int f = 0; f < frames; ++f) {
        acc += 1.0f / frame_hz;
        while (acc >= kTickSeconds) {
            prev = b;
            b.x += std::sin(heading * kDegToRad) * speed * kTickSeconds;
            b.y += std::cos(heading * kDegToRad) * speed * kTickSeconds;
            cam.follow(b, p, 174.0f, ground_zoom(b.z, 600.0f, 0.25f));
            acc -= kTickSeconds;
        }
        const float alpha = acc / kTickSeconds;
        const float x = prev.x + (b.x - prev.x) * alpha;
        const float y = prev.y + (b.y - prev.y) * alpha;
        const ViewXf ground =
            make_view(cam.focus(alpha), b.z, 600.0f, 0.25f, 480, 174, cam.drop(alpha));
        const ViewXf air = smooth_view(ground, cam.focus(alpha));
        w.ground_whole =
            w.ground_whole &&
            std::abs((ground.focus.x - ground.cx) - std::round(ground.focus.x - ground.cx)) <
                1e-3f &&
            std::abs((ground.focus.y - ground.cy) - std::round(ground.focus.y - ground.cy)) < 1e-3f;
        if (f > static_cast<int>(frame_hz * 8.0f)) { // the lead has settled
            const ScreenPt s = ground.at(x, y, b.z);
            const ScreenPt m = air.at(x, y, b.z);
            lo_s[0] = std::min(lo_s[0], s.x);
            hi_s[0] = std::max(hi_s[0], s.x);
            lo_s[1] = std::min(lo_s[1], s.y);
            hi_s[1] = std::max(hi_s[1], s.y);
            lo_m[0] = std::min(lo_m[0], m.x);
            hi_m[0] = std::max(hi_m[0], m.x);
            lo_m[1] = std::min(lo_m[1], m.y);
            hi_m[1] = std::max(hi_m[1], m.y);
        }
    }
    w.snapped = std::max(hi_s[0] - lo_s[0], hi_s[1] - lo_s[1]);
    w.smooth = std::max(hi_m[0] - lo_m[0], hi_m[1] - lo_m[1]);
    return w;
}
} // namespace

TEST_CASE("A plane the camera holds stays where it is on screen: the ground's snap would wander it "
          "(#316)") {
    float worst_snapped = 0.0f;
    for (const float heading : {0.0f, 30.0f, 45.0f, 90.0f, 135.0f, 200.0f}) {
        for (const float speed : {60.0f, 110.0f, 200.0f}) {
            for (const float hz : {59.0f, 100.0f, 144.0f}) {
                CAPTURE(heading);
                CAPTURE(speed);
                CAPTURE(hz);
                const Wander w = wander_of(heading, speed, hz);
                CHECK(w.smooth < 0.01f); // held still: no pixel hops
                CHECK(w.ground_whole);   // the ground's focus still snaps to whole pixels
                worst_snapped = std::max(worst_snapped, w.snapped);
            }
        }
    }
    // The snapped view moves it by most of a pixel: what smooth_view is for.
    CHECK(worst_snapped > 0.4f);
}
