// Japan's fighters after the A2N3 (design/japan.md, core/models_jp.inc): each one's size, features,
// paint and national insignia against its design/planes/<id>.md.

#include "core/fighter.hpp"
#include "core/hitbox.hpp"
#include "core/insignia.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"
#include "core/wireframe.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace wof;

// ==== Kawasaki Ki-10-II (`ki10`) ====

TEST_CASE("The Ki-10-II is its real size: a flat upper wing over a smaller one, bare wheels, all "
          "Army grey-green") {
    // design/planes/ki10.md: 10.02 m (32 ft 10 in) across, 8.19 m on the lower wing, 7.55 m
    // (24 ft 9 in) long and 3.05 m (10 ft) high, wheels down, at 1.3 ft per u.
    constexpr float kFtPerU = 1.3f;
    constexpr float kFtPerM = 3.28084f;
    constexpr Rgb8 kGreyGreen{177, 196, 177};
    const std::vector<Block> m = airframe_model(ModelId::Ki10);
    float span = 0.0f;
    float lower = 0.0f;
    float nose = -100.0f;
    float tail = 100.0f;
    float top = -100.0f;
    float bottom = 100.0f;
    float upper_top_mid = -100.0f; // the upper wing's top at the middle and anywhere
    float upper_top = -100.0f;
    float lower_front = -100.0f;
    float upper_front = -100.0f;
    int spinners = 0;
    int left = 0;
    int right = 0;
    for (const Block& b : m) {
        left += b.part == Part::LeftWing ? 1 : 0;
        right += b.part == Part::RightWing ? 1 : 0;
        const bool on_wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        if (b.spinner) {
            ++spinners;
            CHECK(b.colour == kGreyGreen); // the airframe's colour, no company's
        }
        if (b.part == Part::Tail && !b.detail) {
            CHECK(b.colour == kGreyGreen); // no tail marks
        }
        for (const Vec3& c : b.corners) {
            span = std::max(span, std::abs(c.x));
            nose = std::max(nose, c.y);
            tail = std::min(tail, c.y);
            top = std::max(top, c.z);
            bottom = std::min(bottom, c.z);
            if (on_wing && !b.detail) {
                CHECK(b.colour == kGreyGreen);
                if (c.z > 0.0f) {
                    upper_top = std::max(upper_top, c.z);
                    upper_front = std::max(upper_front, c.y);
                    upper_top_mid = c.x == 0.0f ? std::max(upper_top_mid, c.z) : upper_top_mid;
                } else {
                    lower = std::max(lower, std::abs(c.x));
                    lower_front = std::max(lower_front, c.y);
                }
            }
        }
    }
    CHECK(span * 2.0f * kFtPerU == doctest::Approx(10.02f * kFtPerM).epsilon(0.01));
    CHECK(lower * 2.0f * kFtPerU == doctest::Approx(8.19f * kFtPerM).epsilon(0.01));
    CHECK((nose - tail) * kFtPerU == doctest::Approx(7.55f * kFtPerM).epsilon(0.01));
    CHECK((top - bottom) * kFtPerU == doctest::Approx(3.05f * kFtPerM).epsilon(0.01));
    CHECK(model_cells(ModelId::Ki10) == 1);
    CHECK(spinners == 1);
    CHECK(left == right);
    CHECK(left == 12);                                  // nine panels and the N strut
    CHECK(upper_top == doctest::Approx(upper_top_mid)); // flat from tip to tip
    CHECK(upper_front - lower_front > 1.5f);            // and well ahead of the lower wing
    // The wheels are bare: dark tyres are the lowest thing on it.
    for (const Block& b : m) {
        for (const Vec3& c : b.corners) {
            if (c.z < bottom + 0.01f) {
                CHECK((b.part == Part::Fuselage && b.colour == Rgb8{44, 44, 42}));
            }
        }
    }
    // Every block has its mirror image.
    for (const Block& b : m) {
        const auto mirrored = [&b](const Block& o) {
            return o.colour == b.colour && o.detail == b.detail &&
                   std::all_of(b.corners.begin(), b.corners.end(), [&o](const Vec3& c) {
                       return std::any_of(o.corners.begin(), o.corners.end(), [&c](const Vec3& k) {
                           return std::abs(k.x + c.x) < 0.001f && std::abs(k.y - c.y) < 0.001f &&
                                  std::abs(k.z - c.z) < 0.001f;
                       });
                   });
        };
        CHECK(std::any_of(m.begin(), m.end(), mirrored));
    }
    // Hits follow the model.
    const WingShape& wings = wing_shape(ModelId::Ki10);
    CHECK(wings.span == doctest::Approx(12.644f));
    CHECK(wings.back == doctest::Approx(0.74f));
    CHECK(wings.front == doctest::Approx(5.84f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ki10);
    CHECK(body.nose == doctest::Approx(9.53f));
    CHECK(body.rear == doctest::Approx(-9.5f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

TEST_CASE("The Ki-10-II's hinomaru: plain red, on the upper wing and under the lower one only") {
    int tops = 0;
    int unders = 0;
    const std::vector<Block> plain = airframe_model(ModelId::Ki10);
    const std::vector<Block> marked = plane_model(ModelId::Ki10);
    REQUIRE(marked.size() > plain.size());
    for (std::size_t i = plain.size(); i < marked.size(); ++i) {
        const Block& b = marked[i];
        CHECK(b.plate);
        CHECK(b.colour == insignia::kJpRed);                            // no white border
        CHECK((b.part == Part::LeftWing || b.part == Part::RightWing)); // none on the fuselage
        float in = 100.0f;
        float out = 0.0f;
        for (const Vec3& c : b.corners) {
            in = std::min(in, std::abs(c.x));
            out = std::max(out, std::abs(c.x));
        }
        if (b.corners[0].z > 0.0f) {
            ++tops; // 0.87 m across, round x 9.9
            CHECK(in > 9.9f - 1.12f);
            CHECK(out < 9.9f + 1.12f);
        } else {
            ++unders; // 0.79 m across, round x 7.6
            CHECK(in > 7.6f - 1.02f);
            CHECK(out < 7.6f + 1.02f);
        }
    }
    CHECK(tops > 0);
    CHECK(unders > 0);
}

// ==== end of ki10 ====

// ==== Mitsubishi A5M4 (`a5m4`) ====

TEST_CASE("The A5M4 is its real size, on spats, its wing rising from the gear, silver with a red "
          "tail") {
    // design/planes/a5m4.md: 11.00 m (36 ft 1 in) across and 7.565 m (24 ft 10 in) long, at 1.3 ft
    // per u; 3.22 m level, from the wheels to the rudder's top, on the traced drawing.
    const std::vector<Block> m = airframe_model(ModelId::A5M);
    constexpr Rgb8 kSilver{191, 194, 194};
    constexpr Rgb8 kBlack{65, 65, 64};
    constexpr Rgb8 kRed{172, 58, 59};
    Vec3 lo{100.0f, 100.0f, 100.0f};
    Vec3 hi{-100.0f, -100.0f, -100.0f};
    float gear_top = -100.0f; // the wing's top out to the gear, and at its highest
    float tip_top = -100.0f;
    float spat_low = 100.0f; // what hangs under the wing: silver spats, then the wheels
    float screen_top = -100.0f;
    float screen_back = 100.0f;
    float pilot_front = -100.0f;
    std::array<int, 6> parts{};
    int red = 0;
    for (const Block& b : m) {
        ++parts[static_cast<std::size_t>(b.part)];
        // The tail from y -5.4 back is red, all of it but the wheel and the fin's silver foot, and
        // nothing ahead of it is.
        float back = 100.0f;
        float front = -100.0f;
        for (const Vec3& c : b.corners) {
            lo = {std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)};
            hi = {std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)};
            back = std::min(back, c.y);
            front = std::max(front, c.y);
            if (b.part == Part::RightWing) {
                gear_top = c.x < 3.6f ? std::max(gear_top, c.z) : gear_top;
                tip_top = std::max(tip_top, c.z);
            }
            if (b.part == Part::Fuselage && b.colour == kSilver) {
                spat_low = std::min(spat_low, c.z);
            }
            if (b.colour == kCanopyGlassColour) {
                screen_top = std::max(screen_top, c.z);
                screen_back = std::min(screen_back, c.y);
            }
            if (b.colour == kPilotColour) {
                pilot_front = std::max(pilot_front, c.y);
            }
        }
        if (b.colour == kRed) {
            ++red;
            CHECK(b.part == Part::Tail);
            CHECK(front <= -5.3f);
        } else if (!b.detail) {
            CHECK(back > -5.85f);
        }
        if (b.part == Part::LeftWing || b.part == Part::RightWing) {
            CHECK(b.colour == kSilver);
        }
    }
    CHECK((hi.x - lo.x) * 1.3f == doctest::Approx(36.09f).epsilon(0.01));
    CHECK((hi.y - lo.y) * 1.3f == doctest::Approx(24.82f).epsilon(0.01));
    CHECK((hi.z - lo.z) * 0.39624f == doctest::Approx(3.22f).epsilon(0.01));
    CHECK(model_cells(ModelId::A5M) == 1);
    CHECK(red == 8); // the tail cone, the fin, the rudder's two pieces, the tailplane's four
    CHECK(std::any_of(m.begin(), m.end(), [](const Block& b) {
        return b.part == Part::Engine && b.colour == kBlack; // the cowling
    }));
    CHECK(tip_top > gear_top + 0.8f); // flat to the gear, raised outside it
    CHECK(spat_low < -4.0f);          // the spats, nearly down to the tyres
    CHECK(pilot_front < screen_back); // an open cockpit: the glass is ahead of the pilot only
    CHECK(screen_top == doctest::Approx(2.38f));
    CHECK(parts[static_cast<std::size_t>(Part::LeftWing)] == 4);
    // The same on the left as on the right: every block has its mirror.
    for (const Block& b : m) {
        CHECK(std::any_of(m.begin(), m.end(), [&b](const Block& o) {
            return o.part == (b.part == Part::LeftWing    ? Part::RightWing
                              : b.part == Part::RightWing ? Part::LeftWing
                                                          : b.part) &&
                   o.colour == b.colour &&
                   std::all_of(b.corners.begin(), b.corners.end(), [&o](const Vec3& c) {
                       return std::any_of(o.corners.begin(), o.corners.end(), [&c](const Vec3& d) {
                           return std::abs(c.x + d.x) < 0.001f && std::abs(c.y - d.y) < 0.001f &&
                                  std::abs(c.z - d.z) < 0.001f;
                       });
                   });
        }));
    }
    // Hits follow the model.
    const WingShape& wings = wing_shape(ModelId::A5M);
    CHECK(wings.span == doctest::Approx(13.88f));
    CHECK(wings.back == doctest::Approx(1.53f));
    CHECK(wings.front == doctest::Approx(6.64f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::A5M);
    CHECK(body.nose == doctest::Approx(9.55f)); // the hub
    CHECK(body.rear == doctest::Approx(-9.55f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

TEST_CASE("The A5M4 wears six plain hinomaru: 0.89 m on and under the wings, 0.70 m on its sides") {
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::A5M);
    REQUIRE(set.size() == 3u);
    for (const insignia::Insignia& i : set) {
        CHECK(i.sides == insignia::Sides::Both);
        float half = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK(p.colour == insignia::kJpRed); // no white border
            for (const insignia::Point& q : p.outline) {
                half = std::max(half, std::hypot(q.a, q.b));
            }
        }
        // Its corners stand a little outside the round disc it's as big as (as on the A2N3).
        const float metres = i.on == insignia::Surface::Side ? 0.70f : 0.89f;
        CHECK(half * 2.0f * 0.39624f == doctest::Approx(metres).epsilon(0.05));
    }
}

// ==== end of a5m4 ====

// ==== Nakajima Ki-27b (`ki27b`) ====

TEST_CASE(
    "The Ki-27b is its real size, with fixed spatted gear and glass to the canopy's point, in "
    "the Army's grey-green") {
    // design/planes/ki27b.md: 11.31 m (37 ft 1 1/4 in) across, 7.53 m (24 ft 8 1/2 in) long and
    // 3.25 m (10 ft 8 in) high with its mast, which the model leaves off, at 1.3 ft per u.
    const std::vector<Block> m = airframe_model(ModelId::Ki27);
    constexpr Rgb8 kGreyGreen{177, 196, 177};
    float span = 0.0f;
    float nose = -100.0f;
    float tail = 100.0f;
    float top = -100.0f;
    float bottom = 100.0f;
    float wheels = 0.0f; // the lowest point's distance out, and its part
    Part lowest = Part::Tail;
    float glass_back = 0.0f; // the canopy's ends
    float glass_front = 0.0f;
    float root_front = 0.0f; // the right wing's leading edge at the body and near the tip
    float tip_front = 0.0f;
    float root_top = -100.0f; // its top there
    float tip_top = -100.0f;
    float root_chord = 0.0f;
    int left = 0;
    int right = 0;
    for (const Block& b : m) {
        left += b.part == Part::LeftWing ? 1 : 0;
        right += b.part == Part::RightWing ? 1 : 0;
        if (!b.detail && b.colour == kCanopyGlassColour) {
            CHECK(b.part == Part::Cockpit);
        }
        // One colour above and below: a wing or tail block is the grey-green, but the dark skid.
        if (!b.detail &&
            (b.part == Part::LeftWing || b.part == Part::RightWing || b.part == Part::Tail)) {
            CHECK(b.colour == kGreyGreen);
        }
        float back_at_root = 100.0f;
        for (const Vec3& c : b.corners) {
            span = std::max(span, std::abs(c.x));
            nose = std::max(nose, c.y);
            tail = std::min(tail, c.y);
            top = std::max(top, c.z);
            if (c.z < bottom) {
                bottom = c.z;
                wheels = std::abs(c.x);
                lowest = b.part;
            }
            if (b.part == Part::Cockpit) {
                glass_back = std::min(glass_back, c.y);
                glass_front = std::max(glass_front, c.y);
            }
            if (b.part == Part::RightWing && std::abs(c.x - 1.0f) < 0.01f) {
                root_front = std::max(root_front, c.y);
                root_top = std::max(root_top, c.z);
                back_at_root = std::min(back_at_root, c.y);
                root_chord = root_front - back_at_root;
            }
            if (b.part == Part::RightWing && std::abs(c.x - 12.0f) < 0.01f) {
                tip_front = std::max(tip_front, c.y);
                tip_top = std::max(tip_top, c.z);
            }
        }
    }
    CHECK(span * 2.0f * 1.3f == doctest::Approx(37.1f).epsilon(0.01));
    CHECK((nose - tail) * 1.3f == doctest::Approx(24.7f).epsilon(0.01));
    CHECK((top - bottom) * 1.3f == doctest::Approx(10.66f).epsilon(0.02));
    CHECK(model_cells(ModelId::Ki27) == 1);
    CHECK(left == right);
    CHECK(left == 4);
    // The wheels hang well out under the wings, far below the body.
    CHECK(bottom == doctest::Approx(-4.28f));
    CHECK(wheels > 3.0f);
    CHECK(lowest == Part::Fuselage); // the gear stays when a wing goes
    // The canopy's glass runs back behind the wing: the Ki-27b's all-round view (the Ki-27a's ended
    // in metal behind the hood).
    CHECK(glass_front > 5.0f);
    CHECK(glass_back < -1.0f);
    // The leading edge is straight across; the tips are raised.
    CHECK(tip_front == doctest::Approx(root_front).epsilon(0.01));
    CHECK(root_chord > 5.0f);
    CHECK(tip_top > root_top + 1.0f);
}

TEST_CASE("The Ki-27b is the same left and right") {
    const std::vector<Block> m = airframe_model(ModelId::Ki27);
    const auto has = [&](const Vec3& at, Rgb8 colour) {
        return std::any_of(m.begin(), m.end(), [&](const Block& b) {
            return b.colour == colour &&
                   std::any_of(b.corners.begin(), b.corners.end(), [&](const Vec3& c) {
                       return std::abs(c.x + at.x) < 0.001f && std::abs(c.y - at.y) < 0.001f &&
                              std::abs(c.z - at.z) < 0.001f;
                   });
        });
    };
    for (const Block& b : m) {
        for (const Vec3& c : b.corners) {
            CAPTURE(c.x);
            CAPTURE(c.y);
            CAPTURE(c.z);
            CHECK(has(c, b.colour));
        }
    }
}

TEST_CASE("The Ki-27b's tailplane meets its thin tail cone: no gap at the root") {
    const std::vector<Block> m = airframe_model(ModelId::Ki27);
    float root = 100.0f;
    for (const Block& b : m) {
        if (b.part != Part::Tail || b.detail) {
            continue;
        }
        float out = 0.0f;
        float in = 100.0f;
        for (const Vec3& c : b.corners) {
            out = std::max(out, c.x);
            in = std::min(in, c.x);
        }
        if (out > 3.0f) {
            root = std::min(root, in);
        }
    }
    CHECK(root <= 0.1f + 0.001f); // the cone is 0.1 u half wide at its end
}

TEST_CASE("The Ki-27b's small bare hub shows at every heading, pitch and bank") {
    std::vector<Block> hub;
    for (const Block& b : airframe_model(ModelId::Ki27)) {
        if (b.spinner) {
            CHECK(b.colour == Rgb8{182, 186, 192}); // bare metal: it has no spinner
            hub.push_back(b);
        }
    }
    REQUIRE(hub.size() == 1);
    for (int h = 0; h < 32; ++h) {
        for (const float pitch : {-40.0f, 0.0f, 40.0f}) {
            for (const float bank : {-60.0f, -30.0f, 0.0f, 30.0f, 60.0f}) {
                CAPTURE(h);
                CAPTURE(pitch);
                CAPTURE(bank);
                const Sprite s = render_model(
                    hub, Pose{static_cast<float>(h) * 11.25f, pitch, bank}, 48, 48, 24.0f, 24.0f);
                CHECK(std::any_of(s.block.begin(), s.block.end(),
                                  [](auto block) { return block >= 0; }));
            }
        }
    }
}

TEST_CASE("The Ki-27b wears four plain hinomaru, all on its wing") {
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::Ki27);
    REQUIRE(set.size() == 2);
    for (const insignia::Insignia& i : set) {
        CHECK((i.on == insignia::Surface::WingTop || i.on == insignia::Surface::WingUnder));
        CHECK(i.sides == insignia::Sides::Both);
        REQUIRE(i.mark.pieces.size() == 1); // no white border
        CHECK(i.mark.pieces[0].colour == insignia::kJpRed);
        float r = 0.0f;
        for (const insignia::Point& p : i.mark.pieces[0].outline) {
            r = std::max(r, std::hypot(p.a, p.b));
        }
        CHECK(r * 2.0f == doctest::Approx(2.4f).epsilon(0.05)); // 0.95 m
    }
    // Every one of them found the wing, and none reaches the body, the tail or past the tip.
    std::vector<Block> m = airframe_model(ModelId::Ki27);
    const std::size_t plain = m.size();
    CHECK(insignia::lay(m, set) == 0);
    REQUIRE(m.size() > plain);
    for (std::size_t i = plain; i < m.size(); ++i) {
        CHECK((m[i].part == Part::LeftWing || m[i].part == Part::RightWing));
        for (const Vec3& c : m[i].corners) {
            CHECK(std::abs(c.x) > 9.5f);
            CHECK(std::abs(c.x) < 13.0f);
        }
    }
}

TEST_CASE("The Ki-27b's hit shapes follow its model") {
    const WingShape& wings = wing_shape(ModelId::Ki27);
    CHECK(wings.span == doctest::Approx(14.25f));
    CHECK(wings.back == doctest::Approx(0.84f));
    CHECK(wings.front == doctest::Approx(6.22f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ki27);
    CHECK(body.nose == doctest::Approx(9.5f));   // the hub
    CHECK(body.rear == doctest::Approx(-9.65f)); // the skid, just past the rudder
    CHECK(body.tail_front == doctest::Approx(-1.09f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

// ==== end of ki27b ====

// ==== Mitsubishi A6M2 Zero (`a6m2`) ====

namespace a6m2_test {

constexpr Rgb8 kOliveGrey{144, 136, 111};
constexpr Rgb8 kCowlBlack{65, 65, 64};
constexpr Rgb8 kDarkMetal{44, 44, 42};

// How far the corners of the blocks `wanted` picks reach along each axis.
struct Extent {
    Vec3 lo{1000.0f, 1000.0f, 1000.0f};
    Vec3 hi{-1000.0f, -1000.0f, -1000.0f};
    int blocks = 0;
};

template <typename Wanted> Extent extent_of(const std::vector<Block>& m, Wanted wanted) {
    Extent e;
    for (const Block& b : m) {
        if (!wanted(b)) {
            continue;
        }
        ++e.blocks;
        for (const Vec3& c : b.corners) {
            e.lo = {std::min(e.lo.x, c.x), std::min(e.lo.y, c.y), std::min(e.lo.z, c.z)};
            e.hi = {std::max(e.hi.x, c.x), std::max(e.hi.y, c.y), std::max(e.hi.z, c.z)};
        }
    }
    return e;
}

bool wing(const Block& b) {
    return b.part == Part::LeftWing || b.part == Part::RightWing;
}

// The wing's chord `out` u from the middle, on the right.
float chord_at(const std::vector<Block>& m, float out) {
    for (const Block& b : m) {
        if (b.part != Part::RightWing || b.detail) {
            continue;
        }
        const Extent e = extent_of({b}, [](const Block&) { return true; });
        if (out < e.lo.x || out > e.hi.x) {
            continue;
        }
        const float t = (out - e.lo.x) / (e.hi.x - e.lo.x);
        std::array<float, 2> lo{1000.0f, 1000.0f};
        std::array<float, 2> hi{-1000.0f, -1000.0f};
        for (const Vec3& c : b.corners) {
            const std::size_t end = std::abs(c.x - e.lo.x) < std::abs(c.x - e.hi.x) ? 0 : 1;
            lo[end] = std::min(lo[end], c.y);
            hi[end] = std::max(hi[end], c.y);
        }
        return (hi[0] - lo[0]) * (1.0f - t) + (hi[1] - lo[1]) * t;
    }
    return 0.0f;
}

} // namespace a6m2_test

TEST_CASE("The A6M2 is its real size, with the Model 21's 12 m wing and long rounded tips") {
    using namespace a6m2_test;
    // design/planes/a6m2.md: 12.0 m (39 ft 4 in) across and 9.06 m (29 ft 9 in) long, 22.44 m2 of
    // wing, at 1.3 ft per u; 6.1 u from the oil cooler to the fin top with the gear up.
    const std::vector<Block> m = airframe_model(ModelId::A6M2);
    const Extent all = extent_of(m, [](const Block&) { return true; });
    CHECK((all.hi.x - all.lo.x) * 1.3f == doctest::Approx(39.37f).epsilon(0.01));
    CHECK((all.hi.y - all.lo.y) * 1.3f == doctest::Approx(29.72f).epsilon(0.01));
    CHECK(all.hi.z - all.lo.z == doctest::Approx(6.1f).epsilon(0.02));
    CHECK(model_cells(ModelId::A6M2) == 2); // the tips' corners reach past one cell's circle
    // The wing's area, through the body too: the straight panels' chords, then the tips'.
    float half = 1.2f * chord_at(m, 1.21f);
    for (float x = 1.21f; x < 15.13f; x += 0.01f) {
        half += 0.01f * chord_at(m, x);
    }
    CHECK(2.0f * half * 0.39624f * 0.39624f == doctest::Approx(22.44f).epsilon(0.02));
    // Straight-tapered to x 13, then rounded over the last 2.1 u (0.85 m) in three steps.
    CHECK(chord_at(m, 13.0f) == doctest::Approx(3.55f).epsilon(0.02));
    CHECK(chord_at(m, 14.1f) == doctest::Approx(2.8f).epsilon(0.02));
    CHECK(chord_at(m, 14.8f) == doctest::Approx(1.81f).epsilon(0.02));
    CHECK(chord_at(m, 15.13f) < 0.8f);
    // Its dihedral: the tip rises well above the root's top.
    const Extent root = extent_of(m, [](const Block& b) {
        const Extent e = extent_of({b}, wing);
        return e.blocks == 1 && !b.detail && std::max(e.hi.x, -e.lo.x) < 7.1f;
    });
    const Extent tip = extent_of(m, [](const Block& b) {
        const Extent e = extent_of({b}, wing);
        return e.blocks == 1 && !b.detail && std::max(e.hi.x, -e.lo.x) > 15.0f;
    });
    CHECK(root.blocks == 2);
    CHECK(tip.blocks == 2);
    CHECK(tip.hi.z > root.hi.z + 0.4f);
    CHECK(tip.lo.z > root.lo.z + 1.5f);
    CHECK(root.lo.z == doctest::Approx(-1.42f)); // a low wing
}

TEST_CASE("The A6M2's one-piece black cowling, its two exhaust pipes and its closed tail") {
    using namespace a6m2_test;
    const std::vector<Block> m = airframe_model(ModelId::A6M2);
    // The black is the cowling and nothing else: one closed drum from the firewall to the lip, with
    // no ring of stubs or gap in it (the A6M5's has them).
    const auto black = [](const Block& b) { return b.colour == kCowlBlack; };
    const Extent cowl = extent_of(m, black);
    CHECK(cowl.blocks == 6); // two lengths, each its middle band and two chamfers
    CHECK(cowl.lo.y == doctest::Approx(7.78f));
    CHECK(cowl.hi.y == doctest::Approx(10.1f));
    CHECK(cowl.hi.x == doctest::Approx(1.46f));
    std::vector<std::array<float, 2>> lengths;
    for (const Block& b : m) {
        if (black(b)) {
            CHECK(b.part == Part::Engine);
        }
        if (black(b) && !b.detail) {
            const Extent e = extent_of({b}, black);
            lengths.push_back({e.lo.y, e.hi.y});
        }
    }
    REQUIRE(lengths.size() == 2u);
    CHECK(lengths[0][1] == doctest::Approx(lengths[1][0])); // end to end
    // One exhaust pipe a side, low at the cowling's back, and no engine hits behind the cowling.
    int left = 0;
    int right = 0;
    for (const Block& b : m) {
        const Extent e = extent_of({b}, [](const Block&) { return true; });
        if (b.colour == kDarkMetal && b.part == Part::Fuselage && e.hi.z < 0.0f) {
            (e.lo.x > 0.0f ? right : left) += 1;
            CHECK(b.detail);
            CHECK(e.lo.y < 7.78f); // out behind the cowling
            CHECK(e.hi.y > 7.78f);
            CHECK(e.hi.z < -1.0f);
        }
        if (b.part == Part::Engine) {
            CHECK(e.lo.y >= 7.77f);
        }
    }
    CHECK(left == 1);
    CHECK(right == 1);
    // They stand clear of the round belly behind the cowling, so they show from either side.
    std::vector<Block> bare = m;
    std::erase_if(bare, [](const Block& b) {
        return b.colour == kDarkMetal && b.part == Part::Fuselage && b.corners[0].z < 0.0f;
    });
    CHECK(bare.size() + 2 == m.size());
    for (const float out : {-1.15f, 1.15f}) {
        const Vec3 edge{out, 7.6f, -1.35f};
        for (const Block& b : bare) {
            const Extent e = extent_of({b}, [](const Block&) { return true; });
            if (edge.y < e.lo.y || edge.y > e.hi.y || edge.z < e.lo.z || edge.z > e.hi.z) {
                continue;
            }
            // How wide this block is at the pipe's height, by its sloping side.
            float low = 0.0f;
            float high = 0.0f;
            for (const Vec3& c : b.corners) {
                float& at = c.z < (e.lo.z + e.hi.z) * 0.5f ? low : high;
                at = std::max(at, std::abs(c.x));
            }
            const float share = (edge.z - e.lo.z) / (e.hi.z - e.lo.z);
            CHECK(low + (high - low) * share < std::abs(out));
        }
    }
    // The rudder's base closes the notch between it and the tail cone: something of the fin's
    // thickness stands at y -10.6 all the way from the cone to the rudder.
    for (const float z : {-0.05f, 0.2f, 0.5f, 0.74f}) {
        CAPTURE(z);
        bool solid = false;
        for (const Block& b : m) {
            if (b.part != Part::Tail || b.detail || std::abs(b.corners[0].x) > 0.21f) {
                continue;
            }
            // The profile's four corners in the side view, and whether (-10.6, z) is inside them.
            int over = 0;
            int under = 0;
            for (std::size_t i = 0; i < 4; ++i) {
                const Vec3 p = b.corners[i];
                const Vec3 q = b.corners[(i + 1) % 4];
                const float turn = (q.y - p.y) * (z - p.z) - (q.z - p.z) * (-10.6f - p.y);
                over += turn >= 0.0f ? 1 : 0;
                under += turn <= 0.0f ? 1 : 0;
            }
            solid = solid || over == 4 || under == 4;
        }
        CHECK(solid);
    }
}

TEST_CASE("The A6M2 is olive-grey all over, the same on both sides, and hits follow it") {
    using namespace a6m2_test;
    const std::vector<Block> m = airframe_model(ModelId::A6M2);
    for (const Block& b : m) {
        const bool other = b.colour == kCowlBlack || b.spinner || b.colour == kDarkMetal ||
                           b.part == Part::Cockpit;
        CHECK((other || b.colour == kOliveGrey)); // no second colour, no band, no yellow
    }
    // Every block has its mirror image, of the same colour, on the other side.
    for (const Block& b : m) {
        const Extent e = extent_of({b}, [](const Block&) { return true; });
        const bool matched = std::any_of(m.begin(), m.end(), [&](const Block& o) {
            const Extent f = extent_of({o}, [](const Block&) { return true; });
            return o.colour == b.colour && o.detail == b.detail &&
                   std::abs(f.lo.x + e.hi.x) < 0.001f && std::abs(f.hi.x + e.lo.x) < 0.001f &&
                   std::abs(f.lo.y - e.lo.y) < 0.001f && std::abs(f.hi.y - e.hi.y) < 0.001f &&
                   std::abs(f.lo.z - e.lo.z) < 0.001f && std::abs(f.hi.z - e.hi.z) < 0.001f;
        });
        CHECK(matched);
    }
    const WingShape& wings = wing_shape(ModelId::A6M2);
    CHECK(wings.span == doctest::Approx(15.14f));
    CHECK(wings.back == doctest::Approx(0.68f));
    CHECK(wings.front == doctest::Approx(7.12f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::A6M2);
    CHECK(body.nose == doctest::Approx(11.43f));  // the spinner's tip
    CHECK(body.rear == doctest::Approx(-11.42f)); // the tail cone's point
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
    // The guns sit where its row puts them: the troughs on the cowling, the ports on the wing.
    const PlaneType& type = plane_type(PlaneId::A6M2);
    REQUIRE(type.gun_count == 4);
    for (int i = 0; i < type.gun_count; ++i) {
        const float side = type.guns[static_cast<std::size_t>(i)].side_u;
        CAPTURE(side);
        CHECK(std::any_of(m.begin(), m.end(), [&](const Block& b) {
            const Extent e = extent_of({b}, [](const Block&) { return true; });
            return b.colour == kDarkMetal && b.detail && side > e.lo.x && side < e.hi.x &&
                   e.hi.x - e.lo.x < 0.3f && (std::abs(side) > 1.0f ? wing(b) : e.lo.z > 1.0f);
        }));
    }
}

TEST_CASE("The A6M2's hinomaru: six plain red discs, 0.90 m on the wings and 0.75 m on the body") {
    using namespace a6m2_test;
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::A6M2);
    REQUIRE(set.size() == 3u); // each on both sides, none on the tail
    int tops = 0;
    int unders = 0;
    for (const insignia::Insignia& i : set) {
        CHECK(i.sides == insignia::Sides::Both);
        float half = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK(p.colour == insignia::kJpRed); // no white border before mid-1942
            for (const insignia::Point& q : p.outline) {
                half = std::max(half, std::hypot(q.a, q.b));
            }
        }
        const bool on_body = i.on == insignia::Surface::Side;
        CHECK(2.0f * half * 0.39624f == doctest::Approx(on_body ? 0.75f : 0.90f).epsilon(0.05));
        tops += i.on == insignia::Surface::WingTop ? 1 : 0;
        unders += i.on == insignia::Surface::WingUnder ? 1 : 0;
        if (on_body) {
            CHECK(i.at.y + half < 0.1f); // just behind the fuselage's joint
        } else {
            CHECK(i.at.x + half < 13.5f); // inboard of the fold
        }
    }
    CHECK(tops == 1);
    CHECK(unders == 1);
    std::vector<Block> m = airframe_model(ModelId::A6M2);
    CHECK(insignia::lay(m, set) == 0); // every one found its surface
}

// ==== end of a6m2 ====

// ==== Nakajima Ki-43-I (`ki43`) ====

TEST_CASE("The Ki-43-I is its real size, bare metal with grey-green fabric and a black panel") {
    // design/planes/ki43.md: 11.437 m (37 ft 6.3 in) across and 8.832 m (28 ft 11.7 in) long, at
    // 1.3 ft per u; 5.47 u from the scoop under its chin to the fin top.
    const std::vector<Block> m = airframe_model(ModelId::Ki43);
    constexpr Rgb8 kMetal{182, 186, 192};
    constexpr Rgb8 kFabric{177, 196, 177};
    constexpr Rgb8 kPanel{65, 65, 64};
    float span = 0.0f;
    float nose = -100.0f;
    float rear = 100.0f;
    float top = -100.0f;
    float bottom = 100.0f;
    float glare_back = 100.0f; // the black panel's ends
    float glare_front = -100.0f;
    float root_bottom = 100.0f; // the wing's underside, lowest at the root
    float tip_bottom = -100.0f;
    int left = 0;
    int right = 0;
    int spinner = 0;
    std::array<int, 3> fabric{}; // the rudder, the elevators, the ailerons
    for (const Block& b : m) {
        left += b.part == Part::LeftWing ? 1 : 0;
        right += b.part == Part::RightWing ? 1 : 0;
        spinner += b.spinner ? 1 : 0;
        float blade = 0.0f; // how far from the middle line it reaches
        for (const Vec3& c : b.corners) {
            span = std::max(span, std::abs(c.x));
            nose = std::max(nose, c.y);
            rear = std::min(rear, c.y);
            top = std::max(top, c.z);
            bottom = std::min(bottom, c.z);
            blade = std::max(blade, std::abs(c.x));
            if (b.colour == kPanel) {
                glare_back = std::min(glare_back, c.y);
                glare_front = std::max(glare_front, c.y);
                CHECK(c.z > 1.1f); // on the top only
            }
            if (b.part == Part::RightWing && !b.detail) {
                root_bottom = std::min(root_bottom, c.z);
                tip_bottom = c.x > 14.0f ? std::max(tip_bottom, c.z) : tip_bottom;
            }
        }
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        if (b.colour == kFabric) {
            // Only the moving surfaces, each behind its hinge.
            CHECK((wing || b.part == Part::Tail));
            CHECK(wing == b.detail); // the ailerons painted on, the rest blocks of their own
            ++fabric[wing ? 2u : (blade < 0.3f ? 0u : 1u)];
        } else if (wing || b.spinner) {
            CHECK(b.colour == kMetal);
        }
    }
    CHECK(span * 2.0f * 1.3f == doctest::Approx(37.52f).epsilon(0.01));
    CHECK((nose - rear) * 1.3f == doctest::Approx(28.98f).epsilon(0.01));
    CHECK(top - bottom == doctest::Approx(5.47f).epsilon(0.01));
    CHECK(model_cells(ModelId::Ki43) == 1);
    CHECK(left == right);
    CHECK(spinner == 1);
    CHECK(fabric[0] == 3);
    CHECK(fabric[1] == 4);
    CHECK(fabric[2] == 18);
    CHECK(glare_front == doctest::Approx(9.85f)); // from the cowling's lip
    CHECK(glare_back == doctest::Approx(4.9f));   // to under the windscreen
    CHECK(tip_bottom > root_bottom + 1.5f);       // the dihedral
    // Its left is its right, mirrored.
    for (const Block& b : m) {
        CHECK(std::any_of(m.begin(), m.end(), [&b](const Block& o) {
            return o.colour == b.colour && o.detail == b.detail &&
                   std::all_of(b.corners.begin(), b.corners.end(), [&o](const Vec3& c) {
                       return std::any_of(o.corners.begin(), o.corners.end(), [&c](const Vec3& p) {
                           return std::hypot(p.x + c.x, p.y - c.y, p.z - c.z) < 0.001f;
                       });
                   });
        }));
    }
}

TEST_CASE(
    "The Ki-43-I's wing: a dead straight leading edge, the trailing edge swept to round tips") {
    const std::vector<Block> m = airframe_model(ModelId::Ki43);
    int straight = 0;
    for (const Block& b : m) {
        if (b.part != Part::RightWing || b.detail) {
            continue;
        }
        float in = 100.0f;
        float out = 0.0f;
        float front = -100.0f;
        for (const Vec3& c : b.corners) {
            in = std::min(in, c.x);
            out = std::max(out, c.x);
            front = std::max(front, c.y);
        }
        if (out < 12.4f && in < 1.2f + out - 3.0f) { // the main panels, not the bulge at the root
            CHECK(front == doctest::Approx(7.13f));
            ++straight;
        }
    }
    CHECK(straight == 3);
    // Hits follow the model: the wing's leading edge is its root's bulge over the wheel.
    const WingShape& wings = wing_shape(ModelId::Ki43);
    CHECK(wings.span == doctest::Approx(14.43f));
    CHECK(wings.back == doctest::Approx(0.64f));
    CHECK(wings.front == doctest::Approx(7.48f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ki43);
    CHECK(body.nose == doctest::Approx(11.15f)); // the spinner's tip
    CHECK(body.rear == doctest::Approx(-11.14f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

TEST_CASE("The Ki-43-I's hinomaru: 1.1 m on both wings, above and below, none on its body") {
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::Ki43);
    REQUIRE(set.size() == 2u);
    CHECK(set[0].on == insignia::Surface::WingTop);
    CHECK(set[1].on == insignia::Surface::WingUnder);
    for (const insignia::Insignia& i : set) {
        CHECK(i.sides == insignia::Sides::Both);
        float half = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK(p.colour == insignia::kJpRed); // no white border in 1941
            for (const insignia::Point& q : p.outline) {
                half = std::max(half, std::hypot(q.a, q.b));
            }
        }
        CHECK(2.0f * half * 0.39624f == doctest::Approx(1.1f).epsilon(0.05));
    }
    std::vector<Block> m = airframe_model(ModelId::Ki43);
    CHECK(insignia::lay(m, set) == 0); // every one found its wing
}

// ==== end of ki43 ====

// ==== Nakajima Ki-44-II (`ki44`) ====

TEST_CASE("The Ki-44-II is its real size at 1.3 ft per u: small wings behind a big round cowl") {
    // design/planes/ki44.md: 9.45 m (31 ft 0 in) across and 8.90 m (29 ft 2 in) long; 5.3 u from
    // the oil cooler to the fin top, its gear up.
    constexpr float kMetresPerU = 0.39624f;
    const std::vector<Block> m = airframe_model(ModelId::Ki44);
    float half_span = 0.0f;
    float nose = -100.0f;
    float tail = 100.0f;
    float low = 100.0f;
    float high = -100.0f;
    float tailplane = 0.0f;
    // The cowling at its widest (y 7.13): its half width, its underside and its top, in metal.
    float cowl = 0.0f;
    float cowl_lo = 0.0f;
    float cowl_hi = 0.0f;
    float waist = 0.0f; // the rear body's half width where the tail cone starts
    // The wing's underside at the root, and its top at its highest.
    float wing_low = 0.0f;
    float wing_high = -100.0f;
    for (const Block& b : m) {
        for (const Vec3& c : b.corners) {
            nose = std::max(nose, c.y);
            tail = std::min(tail, c.y);
            low = std::min(low, c.z);
            high = std::max(high, c.z);
            if (b.part == Part::RightWing) {
                half_span = std::max(half_span, c.x);
                if (!b.detail) {
                    wing_high = std::max(wing_high, c.z);
                    wing_low = c.x < 1.0f ? std::min(wing_low, c.z) : wing_low;
                }
            } else if (b.part == Part::Tail) {
                tailplane = std::max(tailplane, c.x);
                if (std::abs(c.y + 6.0f) < 0.001f) {
                    waist = std::max(waist, c.x);
                }
            } else if (b.part == Part::Engine && std::abs(c.y - 7.13f) < 0.001f &&
                       b.colour == Rgb8{182, 186, 192}) {
                cowl = std::max(cowl, c.x);
                cowl_lo = std::min(cowl_lo, c.z);
                cowl_hi = std::max(cowl_hi, c.z);
            }
        }
    }
    CHECK(half_span * 2.0f * kMetresPerU == doctest::Approx(9.45f).epsilon(0.01));
    CHECK((nose - tail) * kMetresPerU == doctest::Approx(8.90f).epsilon(0.01));
    CHECK(high - low == doctest::Approx(5.31f).epsilon(0.01));
    CHECK(tailplane * 2.0f * kMetresPerU == doctest::Approx(3.50f).epsilon(0.01));
    CHECK(model_cells(ModelId::Ki44) == 1);
    // As wide as it's deep, and over two and a half times as wide as the rear body.
    CHECK(cowl == doctest::Approx(1.73f));
    CHECK(cowl_hi - cowl_lo == doctest::Approx(2.0f * cowl).epsilon(0.05));
    CHECK(cowl > 2.5f * waist);
    CHECK(waist > 0.5f);
    // A low wing, its tip raised by the 5 degrees of dihedral but still under the thrust line.
    CHECK(wing_low == doctest::Approx(-1.81f));
    CHECK(wing_high == doctest::Approx(-0.2f));
    // Short wings for its engine: under three quarters of the F6F-3's span.
    CHECK(half_span < 0.75f * wing_shape(ModelId::Hellcat).span);
}

TEST_CASE("The Ki-44-II: bare metal, grey-green control surfaces, a black panel and a brown "
          "spinner, the same on both sides") {
    constexpr Rgb8 kMetal{182, 186, 192};
    constexpr Rgb8 kGreyGreen{177, 196, 177};
    constexpr Rgb8 kGlare{65, 65, 64};
    constexpr Rgb8 kDark{44, 44, 42};
    constexpr Rgb8 kBrown{79, 58, 53};
    const std::vector<Block> m = airframe_model(ModelId::Ki44);
    int ailerons = 0;
    int elevators = 0;
    int rudder = 0;
    int glare = 0;
    int barrels = 0;
    int spinners = 0;
    for (const Block& b : m) {
        CAPTURE(b.colour.r);
        CAPTURE(b.colour.g);
        CAPTURE(b.colour.b);
        float lo_y = 100.0f;
        float hi_y = -100.0f;
        float half = 0.0f;
        float lo_x = 100.0f;
        for (const Vec3& c : b.corners) {
            lo_y = std::min(lo_y, c.y);
            hi_y = std::max(hi_y, c.y);
            half = std::max(half, std::abs(c.x));
            lo_x = std::min(lo_x, std::abs(c.x));
        }
        if (b.spinner) {
            ++spinners;
            CHECK(b.colour == kBrown);
        } else if (b.colour == kGreyGreen) {
            if (b.part == Part::Tail && half < 0.3f) {
                ++rudder; // behind the fin, structure
                CHECK(hi_y <= -10.0f);
                CHECK_FALSE(b.detail);
            } else {
                // Paint along a trailing edge.
                CHECK(b.detail);
                (b.part == Part::Tail ? elevators : ailerons) += 1;
                CHECK(hi_y < (b.part == Part::Tail ? -7.8f : 4.3f));
                CHECK((b.part == Part::Tail || lo_x > 5.0f)); // none on the inner wing
            }
        } else if (b.colour == kGlare) {
            ++glare;
            CHECK(b.detail);
            CHECK(lo_y >= 3.8f); // only ahead of the windscreen
            CHECK(half < 1.1f);  // and the cowl's shoulders bare
        } else if (b.colour == kDark) {
            CHECK(b.detail);
            barrels += b.part == Part::LeftWing || b.part == Part::RightWing ? 1 : 0;
        } else if (b.part != Part::Cockpit) {
            CHECK(b.colour == kMetal);
        }
        // Its mirror image is there too, block for block.
        const bool mirrored = std::any_of(m.begin(), m.end(), [&b](const Block& o) {
            const Part want = b.part == Part::LeftWing    ? Part::RightWing
                              : b.part == Part::RightWing ? Part::LeftWing
                                                          : b.part;
            if (o.part != want || o.colour != b.colour || o.detail != b.detail) {
                return false;
            }
            return std::all_of(b.corners.begin(), b.corners.end(), [&o](const Vec3& c) {
                return std::any_of(o.corners.begin(), o.corners.end(), [&c](const Vec3& d) {
                    return std::abs(c.x + d.x) < 1e-4f && std::abs(c.y - d.y) < 1e-4f &&
                           std::abs(c.z - d.z) < 1e-4f;
                });
            });
        });
        CHECK(mirrored);
    }
    CHECK(spinners == 1);
    CHECK(ailerons == 4); // two pieces a side, the outer wing's and the tip's
    CHECK(elevators == 4);
    CHECK(rudder == 2);
    CHECK(glare == 4);
    CHECK(barrels == 2);
}

TEST_CASE("The Ki-44-II's guns sit on its model, and its hits follow it") {
    const PlaneType& t = plane_type(PlaneId::Ki44);
    REQUIRE(t.gun_count == 4);
    // The 12.7 mm pair in the wings, first, on the two barrels; the 7.7 mm pair over the engine.
    for (const Block& b : airframe_model(ModelId::Ki44)) {
        if (b.colour == Rgb8{44, 44, 42} && b.part == Part::RightWing) {
            const auto [lo, hi] =
                std::minmax_element(b.corners.begin(), b.corners.end(),
                                    [](const Vec3& p, const Vec3& q) { return p.x < q.x; });
            CHECK(t.guns[1].side_u > lo->x);
            CHECK(t.guns[1].side_u < hi->x);
        }
    }
    CHECK(t.guns[0].side_u == doctest::Approx(-t.guns[1].side_u));
    CHECK(std::abs(t.guns[2].side_u) < 1.73f); // inside the cowling
    const WingShape& wings = wing_shape(ModelId::Ki44);
    CHECK(wings.span == doctest::Approx(11.93f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ki44);
    CHECK(body.nose == doctest::Approx(11.23f)); // the spinner's tip
    CHECK(body.rear == doctest::Approx(-11.23f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

TEST_CASE("The Ki-44-II's hinomaru: six plain red discs with no border, at their real sizes") {
    // design/planes/ki44.md: 1.09 m on and under the wings, 0.85 m on the rear fuselage.
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::Ki44);
    REQUIRE(set.size() == 3u);
    for (const insignia::Insignia& i : set) {
        CHECK(i.sides == insignia::Sides::Both);
        float half = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK(p.colour == insignia::kJpRed); // no white border
            for (const insignia::Point& q : p.outline) {
                half = std::max(half, std::hypot(q.a, q.b));
            }
        }
        const bool side = i.on == insignia::Surface::Side;
        CHECK(2.0f * half * 0.39624f == doctest::Approx(side ? 0.85f : 1.09f).epsilon(0.05));
        if (side) {
            CHECK(i.at.y < -1.5f); // well behind the cockpit
        } else {
            CHECK(i.at.x == doctest::Approx(8.0f)); // on the outer panels
        }
    }
    std::vector<Block> m = airframe_model(ModelId::Ki44);
    CHECK(insignia::lay(m, set) == 0); // every one found its surface
}

// ==== end of ki44 ====

// ==== Kawasaki Ki-45 KAI (`ki45`) ====

namespace {

constexpr Rgb8 kKi45Paint{177, 196, 177}; // the Army's grey-green
constexpr Rgb8 kKi45Spinner{79, 58, 53};  // the propellers' dark brown
constexpr int kKi45Cell = 96;             // a double sprite cell at full size
constexpr float kKi45Mid = kKi45Cell * 0.5f;

struct Ki45Box {
    Vec3 lo{100.0f, 100.0f, 100.0f};
    Vec3 hi{-100.0f, -100.0f, -100.0f};
};
void ki45_grow(Ki45Box& e, const Block& b) {
    for (const Vec3& c : b.corners) {
        e.lo = {std::min(e.lo.x, c.x), std::min(e.lo.y, c.y), std::min(e.lo.z, c.z)};
        e.hi = {std::max(e.hi.x, c.x), std::max(e.hi.y, c.y), std::max(e.hi.z, c.z)};
    }
}
Ki45Box ki45_box(const Block& b) {
    Ki45Box e;
    ki45_grow(e, b);
    return e;
}

// How many separate pieces a sprite's plane is in: pixels touching by a side or a corner are one.
int ki45_pieces(const Sprite& s) {
    std::vector<bool> seen(s.block.size(), false);
    int pieces = 0;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            const auto fresh = [&](int u, int v) {
                return u >= 0 && v >= 0 && u < s.w && v < s.h && s.block_at(u, v) >= 0 &&
                       !seen[static_cast<std::size_t>(v * s.w + u)];
            };
            if (!fresh(x, y)) {
                continue;
            }
            ++pieces;
            std::vector<std::array<int, 2>> todo{{x, y}};
            seen[static_cast<std::size_t>(y * s.w + x)] = true;
            while (!todo.empty()) {
                const auto [u, v] = todo.back();
                todo.pop_back();
                for (int dv = -1; dv <= 1; ++dv) {
                    for (int du = -1; du <= 1; ++du) {
                        if (fresh(u + du, v + dv)) {
                            seen[static_cast<std::size_t>((v + dv) * s.w + u + du)] = true;
                            todo.push_back({u + du, v + dv});
                        }
                    }
                }
            }
        }
    }
    return pieces;
}

} // namespace

TEST_CASE("The Ki-45 is its real size at 1.3 ft per u, and the same on both sides") {
    // design/planes/ki45.md: 15.02 m (49 ft 3 in) across and 10.60 m (34 ft 9 in) long; 7.8 u from
    // the oil coolers to the fin top, level with the gear up.
    const std::vector<Block> m = airframe_model(ModelId::Ki45);
    Ki45Box all;
    for (const Block& b : m) {
        ki45_grow(all, b);
    }
    CHECK((all.hi.x - all.lo.x) * 0.39624f == doctest::Approx(15.02f).epsilon(0.01));
    CHECK((all.hi.y - all.lo.y) * 0.39624f == doctest::Approx(10.6f).epsilon(0.01));
    CHECK(all.hi.z - all.lo.z == doctest::Approx(7.77f).epsilon(0.02));
    // Every block has its mirror image, a wing's or an engine's on the other side's part, but the
    // belly cannon's slot, which is to starboard.
    const auto other = [](Part p) {
        switch (p) {
        case Part::LeftWing:
            return Part::RightWing;
        case Part::RightWing:
            return Part::LeftWing;
        case Part::Engine:
            return Part::Engine2;
        case Part::Engine2:
            return Part::Engine;
        default:
            return p;
        }
    };
    int alone = 0;
    for (const Block& b : m) {
        const Ki45Box e = ki45_box(b);
        const bool mirrored = std::any_of(m.begin(), m.end(), [&](const Block& o) {
            const Ki45Box f = ki45_box(o);
            const auto near = [](float p, float q) { return std::abs(p - q) < 0.001f; };
            return o.part == other(b.part) && o.colour == b.colour && o.spinner == b.spinner &&
                   near(f.lo.x, -e.hi.x) && near(f.hi.x, -e.lo.x) && near(f.lo.y, e.lo.y) &&
                   near(f.hi.y, e.hi.y) && near(f.lo.z, e.lo.z) && near(f.hi.z, e.hi.z);
        });
        if (!mirrored) {
            ++alone;
            CHECK(b.detail);
            CHECK(e.lo.x > 0.0f);
            CHECK(e.hi.x < 1.0f);
            CHECK(e.hi.z < -1.5f);
        }
    }
    CHECK(alone == 1);
}

TEST_CASE("The Ki-45 takes double cells, fits them at every size, and never breaks up edge-on") {
    REQUIRE(model_cells(ModelId::Ki45) == 2);
    for (const int step : {2, 4, 8, 12}) {
        CAPTURE(step);
        const int cell = 12 * step;
        const float scale = static_cast<float>(step) / 8.0f;
        const std::vector<Block> m = scaled_model(plane_model(ModelId::Ki45), scale);
        const auto mid = static_cast<float>(cell);
        for (int h = 0; h < 32; h += 3) {
            for (int p = -40; p <= 40; p += 40) {
                for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                    const Sprite s = render_model(
                        m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                        cell * 2, cell * 2, mid, mid, kAllParts, {}, {}, Drawn{.scale = scale});
                    int outside = 0;
                    for (int y = 0; y < s.h; ++y) {
                        for (int x = 0; x < s.w; ++x) {
                            const bool in = x >= cell / 2 && x < cell / 2 + cell && y >= cell / 2 &&
                                            y < cell / 2 + cell;
                            outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                        }
                    }
                    CAPTURE(h);
                    CAPTURE(p);
                    REQUIRE(outside == 0);
                }
            }
        }
    }
    // Its long thin wing is nearly edge-on heading about north or south with the nose 30 degrees
    // down or up: no panel of it may drop out between two others.
    const std::vector<Block> m = plane_model(ModelId::Ki45);
    for (const int h : {0, 1, 2, 14, 15, 16, 17, 18, 30, 31}) {
        for (int p = -40; p <= 40; p += 10) {
            CAPTURE(h);
            CAPTURE(p);
            CHECK(ki45_pieces(render_model(
                      m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), 0.0f},
                      kKi45Cell, kKi45Cell, kKi45Mid, kKi45Mid)) == 1);
        }
    }
}

TEST_CASE("The Ki-45's engines are out on its wings, and hits follow its model") {
    const std::vector<Block> m = airframe_model(ModelId::Ki45);
    Ki45Box body_box; // all but the wings and the engines
    Ki45Box left;
    Ki45Box right;
    std::vector<Block> hubs;
    for (const Block& b : m) {
        if (b.part == Part::Engine || b.part == Part::Engine2) {
            ki45_grow(b.part == Part::Engine ? left : right, b);
            CHECK(b.mount == (b.part == Part::Engine ? Part::LeftWing : Part::RightWing));
            if (b.spinner) {
                hubs.push_back(b);
            }
        } else {
            CHECK_FALSE(b.spinner);
            if (b.part != Part::LeftWing && b.part != Part::RightWing) {
                ki45_grow(body_box, b);
            }
        }
    }
    CHECK(left.hi.x < -3.0f); // Engine on the left, Engine2 on the right
    CHECK(right.lo.x > 3.0f);
    REQUIRE(hubs.size() == 2u); // one spinner on each
    // Traced: 3.98 m between them, their tips a little short of the nose.
    CHECK(ki45_box(hubs[1]).hi.x + ki45_box(hubs[1]).lo.x ==
          doctest::Approx(3.98f / 0.39624f).epsilon(0.01));
    CHECK(ki45_box(hubs[1]).hi.y == doctest::Approx(12.42f));

    const WingShape& wings = wing_shape(ModelId::Ki45);
    CHECK(wings.span == doctest::Approx(18.95f));
    CHECK(wings.engine_in == doctest::Approx(right.lo.x));
    CHECK(wings.engine_out == doctest::Approx(right.hi.x));
    CHECK(wings.engine_in > 3.0f);
    CHECK(wings.engine_out < 7.0f);
    const BodyShape& body = body_shape(ModelId::Ki45);
    CHECK(body.engine.empty()); // none in the nose
    CHECK(body.nose == doctest::Approx(body_box.hi.y));
    CHECK(body.rear == doctest::Approx(body_box.lo.y));
    CHECK(body.tail_front == doctest::Approx(-5.0f));
    CHECK(body.nacelle.front == doctest::Approx(12.42f));
    CHECK(body.nacelle.back == doctest::Approx(1.65f));
    // The pilot's glass and the gunner's, with the painted spine between them.
    REQUIRE_FALSE(body.cockpit.empty());
    const auto manned = [&body](float y) {
        return std::any_of(body.cockpit.begin(), body.cockpit.end(),
                           [y](const Stretch& c) { return y >= c.back && y <= c.front; });
    };
    CHECK(manned(8.5f));
    CHECK(manned(2.0f));
    CHECK_FALSE(manned(5.0f));

    // The nose points along the heading, and the pitch shows.
    const auto nose = [&hubs](float heading, float pitch) {
        const Sprite s = render_model(hubs, Pose{heading, pitch, 0.0f}, kKi45Cell, kKi45Cell,
                                      kKi45Mid, kKi45Mid);
        float x_sum = 0.0f;
        float y_sum = 0.0f;
        int n = 0;
        for (int y = 0; y < s.h; ++y) {
            for (int x = 0; x < s.w; ++x) {
                if (s.block_at(x, y) >= 0) {
                    x_sum += static_cast<float>(x);
                    y_sum += static_cast<float>(y);
                    ++n;
                }
            }
        }
        REQUIRE(n > 0);
        return std::array<float, 2>{x_sum / static_cast<float>(n) - kKi45Mid,
                                    y_sum / static_cast<float>(n) - kKi45Mid};
    };
    CHECK(nose(90.0f, 0.0f)[0] > 6.0f);
    CHECK(nose(270.0f, 0.0f)[0] < -6.0f);
    CHECK(nose(0.0f, 0.0f)[1] < -3.0f);
    CHECK(nose(180.0f, 0.0f)[1] > 3.0f);
    CHECK(nose(0.0f, 40.0f)[1] < nose(0.0f, 0.0f)[1] - 3.0f);
}

TEST_CASE("The Ki-45 wears plain grey-green with brown spinners and red discs on its wings only") {
    const std::vector<Block> m = airframe_model(ModelId::Ki45);
    int glass = 0;
    for (const Block& b : m) {
        CAPTURE(b.colour.r);
        CAPTURE(b.colour.g);
        CAPTURE(b.colour.b);
        glass += b.part == Part::Cockpit ? 1 : 0;
        if (b.spinner) {
            CHECK(b.colour == kKi45Spinner);
        } else if (b.part == Part::LeftWing || b.part == Part::RightWing || b.part == Part::Tail) {
            CHECK(b.colour == kKi45Paint); // one colour above and below, the tail too
        } else {
            const int most = std::max({b.colour.r, b.colour.g, b.colour.b});
            const bool dark = most < 90; // the glass, the guns, the engines' insides
            CHECK((b.colour == kKi45Paint || dark));
        }
    }
    CHECK(glass == 4);
    // Everything added is a wing disc's: on both wings, 1.3 m across, nothing on the body or tail.
    const std::vector<Block> flown = plane_model(ModelId::Ki45);
    REQUIRE(flown.size() > m.size());
    Ki45Box disc;
    bool on_left = false;
    for (std::size_t i = m.size(); i < flown.size(); ++i) {
        CHECK(flown[i].plate);
        CHECK(flown[i].colour == insignia::kJpRed);
        CHECK((flown[i].part == Part::LeftWing || flown[i].part == Part::RightWing));
        on_left = on_left || flown[i].part == Part::LeftWing;
        if (flown[i].part == Part::RightWing) {
            ki45_grow(disc, flown[i]);
        }
    }
    CHECK(on_left);
    CHECK(disc.hi.y - disc.lo.y == doctest::Approx(1.3f / 0.39624f).epsilon(0.03));
    CHECK((disc.hi.x + disc.lo.x) * 0.5f == doctest::Approx(11.6f).epsilon(0.02));
}

TEST_CASE("The Ki-45's fin stands on its tail cone, with no slit under it") {
    // The review of its drawing (2026-12-22): the fin's rear foot reaches down into the cone.
    const std::vector<Block> m = airframe_model(ModelId::Ki45);
    const Sprite side = render_ortho(m, OrthoView::Side, 720, 360, 360.0f, 180.0f, 24.0f);
    for (float y = -13.0f; y <= -8.6f; y += 0.1f) {
        CAPTURE(y);
        // Down from inside the fin and rudder to inside the cone, all plane.
        const int x = static_cast<int>(std::lround(360.0f - y * 24.0f));
        bool open = false;
        for (float z = 1.45f; z >= 0.8f; z -= 0.04f) {
            open = open || side.block_at(x, static_cast<int>(std::lround(180.0f - z * 24.0f))) < 0;
        }
        CHECK_FALSE(open);
    }
}

// ==== end of ki45 ====

// ==== Kawasaki Ki-61-I (`ki61`) ====

namespace {

struct Ki61Box {
    Vec3 lo;
    Vec3 hi;
};
Ki61Box ki61_box(const Block& b) {
    Ki61Box k{b.corners[0], b.corners[0]};
    for (const Vec3& c : b.corners) {
        k.lo = {std::min(k.lo.x, c.x), std::min(k.lo.y, c.y), std::min(k.lo.z, c.z)};
        k.hi = {std::max(k.hi.x, c.x), std::max(k.hi.y, c.y), std::max(k.hi.z, c.z)};
    }
    return k;
}
// The reach of the blocks `wanted` picks.
template <class Wanted> Ki61Box ki61_reach(const std::vector<Block>& m, Wanted wanted) {
    Ki61Box all{{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    for (const Block& b : m) {
        if (wanted(b)) {
            const Ki61Box k = ki61_box(b);
            all.lo = {std::min(all.lo.x, k.lo.x), std::min(all.lo.y, k.lo.y),
                      std::min(all.lo.z, k.lo.z)};
            all.hi = {std::max(all.hi.x, k.hi.x), std::max(all.hi.y, k.hi.y),
                      std::max(all.hi.z, k.hi.z)};
        }
    }
    return all;
}
// How many of `blocks` are the mirror image, left for right, of block `b`.
int ki61_mirrors(const std::vector<Block>& blocks, const Block& b) {
    return static_cast<int>(std::count_if(blocks.begin(), blocks.end(), [&b](const Block& o) {
        return o.colour == b.colour && std::all_of(b.corners.begin(), b.corners.end(), [&](Vec3 c) {
                   return std::any_of(o.corners.begin(), o.corners.end(), [c](Vec3 d) {
                       return std::abs(d.x + c.x) < 1e-3f && std::abs(d.y - c.y) < 1e-3f &&
                              std::abs(d.z - c.z) < 1e-3f;
                   });
               });
    }));
}
constexpr Rgb8 kKi61Metal{182, 186, 192};
constexpr Rgb8 kKi61GreyGreen{177, 196, 177};
constexpr Rgb8 kKi61Black{65, 65, 64};
constexpr Rgb8 kKi61Brown{79, 58, 53};

} // namespace

TEST_CASE("The Ki-61 is its real size, with its belly radiator, high spine and long narrow wing") {
    // design/planes/ki61.md: 12.00 m across and 8.74 m long, at 0.39624 m per u.
    const std::vector<Block> m = airframe_model(ModelId::Ki61);
    const auto any = [](const Block&) { return true; };
    const Ki61Box all = ki61_reach(m, any);
    CHECK((all.hi.x - all.lo.x) * 0.39624f == doctest::Approx(12.0f).epsilon(0.01));
    CHECK((all.hi.y - all.lo.y) * 0.39624f == doctest::Approx(8.74f).epsilon(0.01));
    CHECK(all.hi.z - all.lo.z == doctest::Approx(6.1f).epsilon(0.01)); // gear up
    // The tailplane: 12 ft 6 in, measured by the US.
    const Ki61Box tail = ki61_reach(m, [](const Block& b) { return b.part == Part::Tail; });
    CHECK((tail.hi.x - tail.lo.x) * 1.3f == doctest::Approx(12.5f).epsilon(0.01));
    // The wing: its area within 3% of the published 20.0 sq m (each panel's trapezium, out from the
    // middle line), and its span 7 times its mean chord.
    float area = 0.0f;
    for (const Block& b : m) {
        if (b.part == Part::RightWing && !b.detail) {
            const auto& c = b.corners;
            area += (c[1].x - c[0].x) * ((c[3].y - c[0].y) + (c[2].y - c[1].y));
        }
    }
    area += 2.0f * 1.0f * 5.84f; // across the body
    CHECK(area * 0.39624f * 0.39624f == doctest::Approx(20.0f).epsilon(0.03));
    CHECK(30.28f * 30.28f / area > 6.8f);
    // The radiator is the lowest thing on it, behind the wing's leading half; the nose reaches 5.3
    // u ahead of the wing, thin.
    const Block* lowest = nullptr;
    for (const Block& b : m) {
        if (lowest == nullptr || ki61_box(b).lo.z < ki61_box(*lowest).lo.z) {
            lowest = &b;
        }
    }
    REQUIRE(lowest != nullptr);
    CHECK(lowest->part == Part::Fuselage);
    CHECK(ki61_box(*lowest).hi.y < 1.2f);
    CHECK(ki61_box(*lowest).lo.z < -1.8f);
    const WingShape& wings = wing_shape(ModelId::Ki61);
    CHECK(all.hi.y - wings.front > 5.0f);
    CHECK(model_cells(ModelId::Ki61) == 2); // one clips its wingtips at the smallest size
    // The pilot's head is under the hood.
    const Ki61Box glass = ki61_reach(m, [](const Block& b) {
        return b.part == Part::Cockpit && !b.detail && b.colour.b > b.colour.r;
    });
    const Ki61Box pilot = ki61_reach(m, [](const Block& b) {
        return b.part == Part::Cockpit && !b.detail && b.colour.b <= b.colour.r;
    });
    CHECK(pilot.hi.z < glass.hi.z - 0.05f);
    CHECK(pilot.hi.z > pilot.lo.z);
    // The guns sit in the model: the nose pair in the cowling's top, the wing pair at their ports.
    PlaneId id{};
    REQUIRE(find_plane("ki61", id));
    const PlaneType& plane = plane_type(id);
    CHECK(plane.guns[0].side_u == doctest::Approx(-5.84f));
    CHECK(plane.guns[1].side_u == doctest::Approx(5.84f));
    const auto port_at = [&m](float x, Part part) {
        return std::any_of(m.begin(), m.end(), [&](const Block& b) {
            const Ki61Box k = ki61_box(b);
            return b.detail && b.part == part && k.lo.x < x && k.hi.x > x && k.hi.x - k.lo.x < 0.3f;
        });
    };
    for (const float side : {-1.0f, 1.0f}) {
        CHECK(port_at(side * 5.84f, side < 0.0f ? Part::LeftWing : Part::RightWing));
        CHECK(port_at(side * 0.46f, Part::Engine));
    }
}

TEST_CASE("The Ki-61's two sides match, but for the intake on the left") {
    const std::vector<Block> m = airframe_model(ModelId::Ki61);
    int alone = 0;
    for (const Block& b : m) {
        if (ki61_mirrors(m, b) == 1) {
            continue;
        }
        ++alone;
        const Ki61Box k = ki61_box(b);
        CHECK(k.hi.x < -1.0f); // on the left side
        CHECK(b.part == Part::Engine);
        CHECK(b.detail);
    }
    CHECK(alone == 2); // the intake and its mouth
}

TEST_CASE("The Ki-61 is bare metal, its control surfaces grey-green, its spinner dark brown") {
    const std::vector<Block> m = airframe_model(ModelId::Ki61);
    int spinners = 0;
    int ailerons = 0;
    int elevators = 0;
    int rudders = 0;
    int glare = 0;
    for (const Block& b : m) {
        const Ki61Box k = ki61_box(b);
        if (b.spinner) {
            ++spinners;
            CHECK(b.colour == kKi61Brown);
            CHECK(k.lo.y > 9.5f);
        } else if (b.colour == kKi61GreyGreen) {
            if (b.part == Part::Tail && k.hi.x - k.lo.x < 0.5f) {
                ++rudders;
                CHECK(k.hi.y < -9.8f); // behind the hinge
            } else if (b.part == Part::Tail) {
                ++elevators;
                CHECK(k.hi.y < -9.5f);
                CHECK(b.detail);
            } else {
                ++ailerons;
                CHECK((b.part == Part::LeftWing || b.part == Part::RightWing));
                CHECK(std::min(std::abs(k.lo.x), std::abs(k.hi.x)) > 7.5f); // the outer half
                CHECK(b.detail);
            }
        } else if (b.colour == kKi61Black) {
            ++glare; // ahead of the windscreen, on the middle line
            CHECK(k.lo.y > 3.7f);
            CHECK(b.detail);
        } else if (!b.detail && b.part != Part::Cockpit) {
            CHECK(b.colour == kKi61Metal);
        }
    }
    CHECK(spinners == 1);
    CHECK(rudders == 3);
    CHECK(elevators == 8); // each side's in two, above and below
    CHECK(ailerons == 12); // each side's in three
    CHECK(glare == 3);
}

TEST_CASE("The Ki-61's hinomaru: six plain red discs, 0.75 m on the body and 0.9 m on the wings") {
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::Ki61);
    REQUIRE(set.size() == 3u);
    for (const insignia::Insignia& i : set) {
        CHECK(i.sides == insignia::Sides::Both);
        float half = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK(p.colour == insignia::kJpRed); // no white border on bare metal
            for (const insignia::Point& q : p.outline) {
                half = std::max(half, std::hypot(q.a, q.b));
            }
        }
        const float metres = i.on == insignia::Surface::Side ? 0.75f : 0.9f;
        CHECK(2.0f * half * 0.39624f == doctest::Approx(metres).epsilon(0.05));
        // On the body behind the wing, or out on the wing's outer half.
        CHECK((i.on == insignia::Surface::Side ? i.at.y < -2.0f : i.at.x > 8.0f));
    }
    std::vector<Block> m = airframe_model(ModelId::Ki61);
    CHECK(insignia::lay(m, set) == 0); // every one found its surface
}

TEST_CASE("The Ki-61's hit zones follow its model") {
    const WingShape& wings = wing_shape(ModelId::Ki61);
    CHECK(wings.span == doctest::Approx(15.14f));
    CHECK(wings.back == doctest::Approx(-0.1f));
    CHECK(wings.front == doctest::Approx(5.74f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ki61);
    CHECK(body.nose == doctest::Approx(11.04f));
    CHECK(body.rear == doctest::Approx(-11.04f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

// ==== end of ki61 ====

// ==== Mitsubishi A6M5 Zero (`a6m5`) ====

TEST_CASE("The A6M5 is its real size: the 11 m wing with rounded tips, separate exhaust stubs and "
          "long 20 mm barrels, dark green over grey") {
    // design/planes/a6m5.md: 11.0 m (36 ft 1 in) across and 9.121 m (29 ft 11 in) long, at 1.3 ft
    // per u; 6.07 u from the oil cooler to the fin top, gear up.
    const std::vector<Block> m = airframe_model(ModelId::A6M5);
    REQUIRE_FALSE(m.empty());
    Vec3 lo = m[0].corners[0];
    Vec3 hi = lo;
    constexpr Rgb8 kGreen{70, 77, 68};
    constexpr Rgb8 kGrey{139, 136, 127};
    constexpr Rgb8 kBlack{65, 65, 64};
    constexpr Rgb8 kBareMetal{182, 186, 192};
    constexpr Rgb8 kGunMetal{44, 44, 42};
    int left = 0;
    int right = 0;
    int black = 0;
    int spinner = 0;
    int stubs = 0;
    int barrels = 0;
    float root_chord = 0.0f; // the right wing at its root, at x 12 and at the tip
    float outer_chord = 0.0f;
    float tip_chord = 0.0f;
    float root_top = -100.0f;
    float tip_top = -100.0f;
    float exhaust_out = 0.0f;
    const auto chord_at = [](const Block& b, float x) {
        float back = 100.0f;
        float front = -100.0f;
        for (const Vec3& c : b.corners) {
            if (std::abs(c.x - x) < 0.01f) {
                back = std::min(back, c.y);
                front = std::max(front, c.y);
            }
        }
        return std::max(0.0f, front - back);
    };
    for (const Block& b : m) {
        Vec3 from = b.corners[0];
        Vec3 to = from;
        for (const Vec3& c : b.corners) {
            from = {std::min(from.x, c.x), std::min(from.y, c.y), std::min(from.z, c.z)};
            to = {std::max(to.x, c.x), std::max(to.y, c.y), std::max(to.z, c.z)};
        }
        lo = {std::min(lo.x, from.x), std::min(lo.y, from.y), std::min(lo.z, from.z)};
        hi = {std::max(hi.x, to.x), std::max(hi.y, to.y), std::max(hi.z, to.z)};
        left += b.part == Part::LeftWing ? 1 : 0;
        right += b.part == Part::RightWing ? 1 : 0;
        if (b.colour == kBlack) {
            ++black;
            CHECK(b.part == Part::Engine);
            CHECK(from.y > 7.3f); // the cowling and its flaps, no further back
        }
        if (b.spinner) {
            ++spinner;
            CHECK(b.colour == kBareMetal);
            CHECK(from.y > 10.0f);
        }
        if (b.part == Part::Engine && b.colour == kGunMetal && to.y < 7.7f &&
            to.x - from.x < 0.5f) {
            ++stubs;
            exhaust_out = std::max(exhaust_out, to.x);
        }
        if (b.part == Part::RightWing && b.colour == kGunMetal) {
            ++barrels;
            CHECK((from.x + to.x) * 0.5f == doctest::Approx(4.96f)); // where the gun fires from
            CHECK(to.y > 7.1f + 1.0f); // well ahead of the leading edge: the Mark 2's long barrel
        }
        if (b.part == Part::RightWing && !b.detail) {
            CHECK(b.colour == kGreen);
            root_chord = std::max(root_chord, chord_at(b, 1.3f));
            outer_chord = std::max(outer_chord, chord_at(b, 12.0f));
            tip_chord = std::max(tip_chord, chord_at(b, 13.88f));
            for (const Vec3& c : b.corners) {
                root_top = std::abs(c.x - 1.3f) < 0.01f ? std::max(root_top, c.z) : root_top;
                tip_top = std::abs(c.x - 13.88f) < 0.01f ? std::max(tip_top, c.z) : tip_top;
            }
        }
        // A lost tail leaves nothing hanging: what the fuselage keeps ends behind the side's
        // disc, body and spine together.
        CHECK((b.part != Part::Fuselage || from.y > -2.81f));
        if (b.colour == kGrey && (b.part == Part::Fuselage || b.part == Part::Tail)) {
            // Low on the body and under the tailplane, never up the sides.
            CHECK((to.z < 0.0f || std::max(-from.x, to.x) > 1.5f));
        }
    }
    CHECK((hi.x - lo.x) * 1.3f == doctest::Approx(36.09f).epsilon(0.01));
    CHECK((hi.y - lo.y) * 1.3f == doctest::Approx(29.92f).epsilon(0.01));
    CHECK(hi.z - lo.z == doctest::Approx(6.07f).epsilon(0.03));
    CHECK(hi.x == doctest::Approx(-lo.x));
    CHECK(model_cells(ModelId::A6M5) == 1);
    CHECK(left == right);
    CHECK(black > 0);
    CHECK(spinner == 1);        // a wreck hangs its propeller on it
    CHECK(stubs == 6);          // three a side
    CHECK(exhaust_out > 1.53f); // outside the cowling, so they show
    CHECK(barrels == 1);
    // The Model 52's wing: a straight taper to x 12, then a short tip rounded off in two steps.
    CHECK(root_chord == doctest::Approx(6.48f).epsilon(0.01));
    CHECK(outer_chord == doctest::Approx(3.79f).epsilon(0.01));
    CHECK(tip_chord == doctest::Approx(1.0f).epsilon(0.01));
    CHECK(tip_top > root_top + 0.8f); // its dihedral
    // Left and right are the same: every block off the middle line has its mirror image.
    for (const Block& b : m) {
        const auto spot = [](const Block& k, float turn) {
            Vec3 sum{};
            for (const Vec3& c : k.corners) {
                sum = {sum.x + c.x * turn, sum.y + c.y, sum.z + c.z};
            }
            return sum;
        };
        const Vec3 want = spot(b, -1.0f);
        CHECK(std::any_of(m.begin(), m.end(), [&](const Block& k) {
            const Vec3 at = spot(k, 1.0f);
            return k.colour == b.colour && std::abs(at.x - want.x) < 0.01f &&
                   std::abs(at.y - want.y) < 0.01f && std::abs(at.z - want.z) < 0.01f;
        }));
    }
    // Hits follow the model.
    const WingShape& wings = wing_shape(ModelId::A6M5);
    CHECK(wings.span == doctest::Approx(13.88f));
    CHECK(wings.back == doctest::Approx(0.62f));
    CHECK(wings.front == doctest::Approx(8.24f));     // the barrels' muzzles
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::A6M5);
    CHECK(body.nose == doctest::Approx(11.51f)); // the spinner's tip
    CHECK(body.rear == doctest::Approx(-11.51f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
    // From the side, rounds can strike the middle of the body, between the cockpit and the tail.
    CHECK(body.tail_front == doctest::Approx(-2.8f));
    CHECK(body.cockpit.front().back - body.tail_front > 1.5f);
}

TEST_CASE("The A6M5's hinomaru: white borders on the wing tops and the sides, none underneath") {
    // design/planes/a6m5.md: 1.17 m on the wings and 0.80 m on the sides, the border 75 mm more
    // all round, at 0.39624 m per u.
    using namespace wof::insignia;
    constexpr float kMetres = 0.39624f;
    const InsigniaSet set = plain_insignia(ModelId::A6M5);
    REQUIRE(set.size() == 3u);
    for (const Insignia& i : set) {
        CAPTURE(static_cast<int>(i.on));
        CHECK(i.sides == Sides::Both);
        float red = 0.0f;
        float white = 0.0f;
        for (const Piece& p : i.mark.pieces) {
            CHECK((p.colour == kJpRed || p.colour == kJpWhite));
            float& reach = p.colour == kJpRed ? red : white;
            for (const Point& q : p.outline) {
                reach = std::max(reach, std::hypot(q.a, q.b));
            }
        }
        const float across = i.on == Surface::Side ? 0.80f : 1.17f;
        CHECK(red * 2.0f * kMetres == doctest::Approx(across).epsilon(0.05));
        if (i.on == Surface::WingUnder) {
            CHECK(white == 0.0f);
        } else {
            CHECK((white - red) * kMetres == doctest::Approx(0.075f).epsilon(0.1));
        }
    }
}

// ==== end of a6m5 ====

// ==== Nakajima Ki-84-I (`ki84`) ====

namespace {

constexpr Rgb8 kKi84TestBrown{89, 84, 75};
constexpr Rgb8 kKi84TestGrey{139, 136, 127};
constexpr Rgb8 kKi84TestSpinner{83, 86, 64}; // est.

bool ki84_wing(const Block& b) {
    return b.part == Part::LeftWing || b.part == Part::RightWing;
}

} // namespace

TEST_CASE("The Ki-84-I is its real size at 1.3 ft per u, the same on both sides") {
    // design/planes/ki84.md: 11.238 m (36 ft 10.5 in) across and 9.92 m (32 ft 6.5 in) long; 6.6 u
    // from the oil cooler to the fin top, traced with the gear up.
    const std::vector<Block> m = airframe_model(ModelId::Ki84);
    float span = 0.0f;
    Vec3 lo = m.front().corners[0];
    Vec3 hi = lo;
    for (const Block& b : m) {
        for (const Vec3& c : b.corners) {
            span = std::max(span, std::abs(c.x));
            lo = {std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)};
            hi = {std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)};
        }
    }
    CHECK(span * 2.0f * 0.39624f == doctest::Approx(11.238f).epsilon(0.01));
    CHECK((hi.y - lo.y) * 0.39624f == doctest::Approx(9.92f).epsilon(0.01));
    CHECK(hi.z - lo.z == doctest::Approx(6.56f).epsilon(0.01));
    CHECK(model_cells(ModelId::Ki84) == 1);
    // Every block has its mirror image: the same colour and the same corners the other side.
    for (std::size_t i = 0; i < m.size(); ++i) {
        CAPTURE(i);
        CHECK(std::any_of(m.begin(), m.end(), [&b = m[i]](const Block& o) {
            return o.colour == b.colour && o.detail == b.detail &&
                   std::all_of(b.corners.begin(), b.corners.end(), [&o](const Vec3& c) {
                       return std::any_of(o.corners.begin(), o.corners.end(), [&c](const Vec3& k) {
                           return std::abs(k.x + c.x) < 1e-4f && std::abs(k.y - c.y) < 1e-4f &&
                                  std::abs(k.z - c.z) < 1e-4f;
                       });
                   });
        }));
    }
}

TEST_CASE("The Ki-84-I's shape: a straight leading edge, a small tailplane ahead of its round "
          "rudder, an oil cooler under the cowling, and no gap in its side") {
    const std::vector<Block> m = airframe_model(ModelId::Ki84);
    float root_chord = 0.0f; // at x 1.9, outside the fillet
    float tip_chord = 0.0f;  // at x 13.0, where the tip starts rounding
    float root_mid = 0.0f;
    float tip_mid = 0.0f;
    float tail_span = 0.0f;
    float tailplane_back = 0.0f;
    float rudder_back = 0.0f;
    bool cooler = false;
    for (const Block& b : m) {
        if (b.part == Part::RightWing && !b.detail) {
            for (const float x : {1.9f, 13.0f}) {
                Vec3 lo{0.0f, 100.0f, 100.0f};
                Vec3 hi{0.0f, -100.0f, -100.0f};
                for (const Vec3& c : b.corners) {
                    if (std::abs(c.x - x) < 0.01f) {
                        lo = {x, std::min(lo.y, c.y), std::min(lo.z, c.z)};
                        hi = {x, std::max(hi.y, c.y), std::max(hi.z, c.z)};
                    }
                }
                if (hi.y > lo.y) {
                    CHECK(hi.y == doctest::Approx(6.99f)); // straight across, root to tip
                    (x < 2.0f ? root_chord : tip_chord) = hi.y - lo.y;
                    (x < 2.0f ? root_mid : tip_mid) = (hi.z + lo.z) / 2.0f;
                }
            }
        }
        for (const Vec3& c : b.corners) {
            if (b.part == Part::Tail && std::abs(c.x) > 2.0f) {
                tail_span = std::max(tail_span, 2.0f * std::abs(c.x));
                tailplane_back = std::min(tailplane_back, c.y);
            } else if (b.part == Part::Tail) {
                rudder_back = std::min(rudder_back, c.y);
            }
            cooler = cooler || (b.part == Part::Engine && b.colour == kKi84TestGrey &&
                                c.z < -2.3f && std::abs(c.x) < 0.6f);
        }
    }
    CHECK(root_chord == doctest::Approx(5.84f)); // 2.31 m
    CHECK(tip_chord == doctest::Approx(3.66f));  // all the taper is in the trailing edge
    // The middle of the wing rises 5.4 degrees, as the three-view draws it.
    CHECK(std::atan2(tip_mid - root_mid, 11.1f) * 57.2958f == doctest::Approx(5.4f).epsilon(0.03));
    CHECK(tail_span == doctest::Approx(11.42f)); // 4.52 m
    CHECK(tailplane_back > rudder_back + 2.0f);
    CHECK(cooler);
    // The dashboard's diagram draws the cowling as one: no lines of the oil cooler's inside it.
    for (const WireLine& l : top_wireframe(m)) {
        CHECK_FALSE((l.part == Part::Engine && std::abs(l.x0) < 0.58f && std::abs(l.x1) < 0.58f &&
                     l.y0 < 9.0f && l.y1 < 9.0f));
    }
    // From the side nothing shows through it: every column is whole from its top to its bottom
    // (the fin stands on the tail cone, and the hood on the body).
    const Sprite side = render_ortho(m, OrthoView::Side, 1100, 400, 550.0f, 200.0f, 40.0f);
    int columns = 0;
    int holes = 0;
    for (int x = 0; x < side.w; ++x) {
        int first = -1;
        int last = -1;
        int drawn = 0;
        for (int y = 0; y < side.h; ++y) {
            if (side.block_at(x, y) >= 0) {
                first = first < 0 ? y : first;
                last = y;
                ++drawn;
            }
        }
        columns += drawn > 0 ? 1 : 0;
        holes += drawn > 0 && last - first + 1 != drawn ? 1 : 0;
    }
    CHECK(columns == doctest::Approx(1000).epsilon(0.01)); // 25.0 u
    CHECK(holes == 0);
}

TEST_CASE("The Ki-84-I is olive brown over grey, plain, with a dark green spinner") {
    const std::vector<Block> m = airframe_model(ModelId::Ki84);
    int brown = 0;
    int grey = 0;
    int spinners = 0;
    for (const Block& b : m) {
        CAPTURE(b.colour.r);
        CAPTURE(b.colour.g);
        CAPTURE(b.colour.b);
        if (b.spinner) {
            ++spinners;
            CHECK(b.colour == kKi84TestSpinner);
        } else if (b.colour == kKi84TestBrown) {
            ++brown;
        } else if (b.colour == kKi84TestGrey) {
            ++grey;
            // Grey is underneath: never over the thrust line but under the wings' and tailplane's
            // own panels, and never on the fin.
            const float low =
                std::min_element(b.corners.begin(), b.corners.end(),
                                 [](const Vec3& p, const Vec3& q) { return p.z < q.z; })
                    ->z;
            CHECK((low < 0.3f || b.detail));
            CHECK((!ki84_wing(b) || b.detail));
        } else {
            // Nothing else is painted: the exhausts, gun barrels, troughs and the intake, the
            // glass and the pilot.
            CHECK((b.detail || b.part == Part::Cockpit));
            CHECK(std::max({b.colour.r, b.colour.g, b.colour.b}) < 110);
        }
        CHECK(b.colour != insignia::kJpWhite); // no bands
        CHECK(b.colour != insignia::kJpRed);
    }
    CHECK(spinners == 1);
    CHECK(brown > 20);
    CHECK(grey > 15);
}

TEST_CASE("The Ki-84-I's hinomaru: 75 mm white borders on the wing tops and the fuselage, none "
          "under the wings") {
    // design/planes/ki84.md, National insignia: red 2.8 u on the wing tops, 2.65 under them and 2.3
    // on the fuselage.
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::Ki84);
    REQUIRE(set.size() == 3u);
    for (const insignia::Insignia& i : set) {
        CAPTURE(static_cast<int>(i.on));
        CHECK(i.sides == insignia::Sides::Both);
        float red = 0.0f;
        float white = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK((p.colour == insignia::kJpRed || p.colour == insignia::kJpWhite));
            float& reach = p.colour == insignia::kJpRed ? red : white;
            for (const insignia::Point& q : p.outline) {
                reach = std::max(reach, 2.0f * std::hypot(q.a, q.b));
            }
        }
        const bool under = i.on == insignia::Surface::WingUnder;
        const bool top = i.on == insignia::Surface::WingTop;
        CHECK(red == doctest::Approx(top ? 2.8f : under ? 2.65f : 2.3f).epsilon(0.05));
        if (under) {
            CHECK(white == 0.0f);
        } else {
            CHECK((white - red) / 2.0f * 396.24f == doctest::Approx(75.0f).epsilon(0.1)); // mm
        }
        if (i.on == insignia::Surface::Side) {
            CHECK(i.at.y == doctest::Approx(-2.1f)); // just behind the hood
        } else {
            CHECK(i.at.x == doctest::Approx(10.5f)); // well out, on both faces
        }
    }
    std::vector<Block> m = airframe_model(ModelId::Ki84);
    CHECK(insignia::lay(m, set) == 0); // every one found its surface
}

TEST_CASE("Hits on the Ki-84-I follow its model, its engine all ahead of the pilot; its guns are "
          "where the model has them") {
    const WingShape& wings = wing_shape(ModelId::Ki84);
    CHECK(wings.span == doctest::Approx(14.18f));
    CHECK(wings.back == doctest::Approx(-0.5f));      // the fillet
    CHECK(wings.front == doctest::Approx(7.52f));     // the Ho-5s' muzzles
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ki84);
    CHECK(body.nose == doctest::Approx(12.5f)); // the spinner's tip
    CHECK(body.rear == doctest::Approx(-12.5f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
    float firewall = 100.0f;
    for (const Stretch& e : body.engine) {
        firewall = std::min(firewall, e.back);
    }
    for (const Stretch& c : body.cockpit) {
        CHECK(c.front < firewall);
        CHECK(c.back > body.tail_front - 1.0f);
    }
    // The wing guns sit at their barrels, the nose guns at their troughs.
    const PlaneType& type = plane_type(PlaneId::Ki84);
    REQUIRE(type.gun_count == 4);
    const std::vector<Block> m = airframe_model(ModelId::Ki84);
    for (int g = 0; g < type.gun_count; ++g) {
        const auto& gun = type.guns[static_cast<std::size_t>(g)];
        CAPTURE(gun.side_u);
        const bool in_wing = std::abs(gun.side_u) > 2.0f;
        CHECK(std::any_of(m.begin(), m.end(), [&](const Block& b) {
            float middle = 0.0f;
            for (const Vec3& c : b.corners) {
                middle += c.x / static_cast<float>(b.corners.size());
            }
            return b.detail && b.colour != kKi84TestGrey && ki84_wing(b) == in_wing &&
                   std::abs(middle - gun.side_u) < 0.02f;
        }));
    }
}

// ==== end of ki84 ====

// ==== Kawanishi N1K2-J (`n1k2`) ====

TEST_CASE("The N1K2-J is its real size, with an oval cowling, a broad low wing that rises to the "
          "tips and a round-topped fin") {
    // design/planes/n1k2.md, from its handling manual: 11.990 m across, 9.346 m long, the fin top
    // 1.900 m above the thrust line (z 0) and the tailplane 4.500 m across, at 0.39624 m per u.
    constexpr float kMetres = 0.39624f;
    const std::vector<Block> m = airframe_model(ModelId::N1K2);
    float left = 0.0f;
    float right = 0.0f;
    float nose = 0.0f;
    float rear = 0.0f;
    float top = 0.0f;
    float bottom = 0.0f;
    float tailplane = 0.0f;
    float cowl_low = 0.0f; // the cowling's height at y 8, and how wide it is there and at its top
    float cowl_high = 0.0f;
    float cowl_half = 0.0f;
    float cowl_flat = 100.0f;
    float root_top = -100.0f; // the wing's top at the root and near the tip
    float tip_top = -100.0f;
    float root_chord_back = 100.0f;
    float root_chord_front = -100.0f;
    float muzzle = -100.0f;
    int barrels = 0;
    for (const Block& b : m) {
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        const bool barrel = wing && b.colour == Rgb8{44, 44, 42};
        barrels += barrel ? 1 : 0;
        for (const Vec3& c : b.corners) {
            left = std::min(left, c.x);
            right = std::max(right, c.x);
            nose = std::max(nose, c.y);
            rear = std::min(rear, c.y);
            top = std::max(top, c.z);
            bottom = std::min(bottom, c.z);
            if (b.part == Part::Tail) {
                tailplane = std::max(tailplane, std::abs(c.x));
            }
            if (b.part == Part::Engine && c.y == doctest::Approx(8.0f)) {
                cowl_low = std::min(cowl_low, c.z);
                cowl_high = std::max(cowl_high, c.z);
                cowl_half = std::max(cowl_half, std::abs(c.x));
                if (c.z > 1.9f) {
                    cowl_flat = std::min(cowl_flat, std::abs(c.x));
                }
            }
            if (barrel) {
                muzzle = std::max(muzzle, c.y);
                // Two a wing, at the guns' places in core/planes.cpp.
                CHECK(std::min(std::abs(std::abs(c.x) - 5.68f), std::abs(std::abs(c.x) - 6.45f)) <
                      0.16f);
            } else if (wing && !b.detail) {
                if (std::abs(c.x) == doctest::Approx(1.6f)) {
                    root_top = std::max(root_top, c.z);
                    root_chord_back = std::min(root_chord_back, c.y);
                    root_chord_front = std::max(root_chord_front, c.y);
                } else if (std::abs(c.x) == doctest::Approx(13.5f)) {
                    tip_top = std::max(tip_top, c.z);
                }
            }
        }
    }
    CHECK((right - left) * kMetres == doctest::Approx(11.990f).epsilon(0.01));
    CHECK((nose - rear) * kMetres == doctest::Approx(9.346f).epsilon(0.01));
    CHECK(top * kMetres == doctest::Approx(1.900f).epsilon(0.01));
    CHECK(top - bottom == doctest::Approx(6.8f).epsilon(0.02)); // the oil cooler to the fin top
    CHECK(2.0f * tailplane * kMetres == doctest::Approx(4.500f).epsilon(0.01));
    CHECK(right == doctest::Approx(-left));
    CHECK(model_cells(ModelId::N1K2) == 1);
    // The cowling's corners are cut off, and it's deeper than it's wide.
    CHECK(cowl_flat < 0.6f * cowl_half);
    CHECK(cowl_high - cowl_low > 2.0f * cowl_half);
    // The wing: 2.700 m of chord at the root (the manual's, on the middle line), rising outward,
    // and four cannon standing out of it.
    CHECK((root_chord_front - root_chord_back) * kMetres == doctest::Approx(2.6f).epsilon(0.03));
    CHECK(tip_top > root_top + 0.6f);
    CHECK(barrels == 4);
    CHECK(muzzle > root_chord_front + 0.9f);
    // Both sides alike: every block has its mirror image.
    for (const Block& b : m) {
        const bool mirrored = std::any_of(m.begin(), m.end(), [&](const Block& o) {
            return o.colour == b.colour && o.detail == b.detail &&
                   std::all_of(b.corners.begin(), b.corners.end(), [&](const Vec3& c) {
                       return std::any_of(o.corners.begin(), o.corners.end(), [&](const Vec3& q) {
                           return std::abs(q.x + c.x) < 0.001f && std::abs(q.y - c.y) < 0.001f &&
                                  std::abs(q.z - c.z) < 0.001f;
                       });
                   });
        });
        CHECK(mirrored);
    }
    // Hits follow the model.
    const WingShape& wings = wing_shape(ModelId::N1K2);
    CHECK(wings.span == doctest::Approx(15.13f));
    CHECK(wings.back == doctest::Approx(0.43f));
    CHECK(wings.front == doctest::Approx(7.9f));      // the cannon's muzzles
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::N1K2);
    CHECK(body.nose == doctest::Approx(11.79f)); // the spinner
    CHECK(body.rear == doctest::Approx(-11.79f));
    CHECK(body.tail_front == doctest::Approx(0.5f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
}

TEST_CASE("The N1K2-J is dark green over bare metal, a white border on its fuselage discs alone") {
    constexpr Rgb8 kGreen{70, 77, 68};
    constexpr Rgb8 kMetal{182, 186, 192};
    const std::vector<Block> m = airframe_model(ModelId::N1K2);
    int metal_wing = 0;
    int spinners = 0;
    for (const Block& b : m) {
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        spinners += b.spinner ? 1 : 0;
        CHECK((!b.spinner || b.colour == kGreen)); // no other colour on the nose
        if (b.colour == kMetal) {
            CHECK(b.detail); // the metal is a coat under the green structure, never on top of it
            metal_wing += wing ? 1 : 0;
            for (const Vec3& c : b.corners) {
                CHECK(c.z < 0.95f); // the tailplane's underside is the highest of it
            }
        } else if (!b.detail && b.part != Part::Cockpit && b.colour != Rgb8{44, 44, 42}) {
            CHECK(b.colour == kGreen);
        }
    }
    CHECK(spinners == 1);
    CHECK(metal_wing == 10); // under all five panels of each wing
    // The hinomaru (design/planes/n1k2.md): 1.07 m on the wings, top and bottom, with no border;
    // 0.90 m on the fuselage sides in a 75 mm white one.
    const insignia::InsigniaSet set = insignia::plain_insignia(ModelId::N1K2);
    REQUIRE(set.size() == 3u);
    int bordered = 0;
    for (const insignia::Insignia& i : set) {
        CHECK(i.sides == insignia::Sides::Both);
        float red = 0.0f;
        float white = 0.0f;
        for (const insignia::Piece& p : i.mark.pieces) {
            CHECK((p.colour == insignia::kJpRed || p.colour == insignia::kJpWhite));
            float& reach = p.colour == insignia::kJpRed ? red : white;
            for (const insignia::Point& q : p.outline) {
                reach = std::max(reach, 2.0f * std::hypot(q.a, q.b) * 0.39624f);
            }
        }
        if (i.on == insignia::Surface::Side) {
            ++bordered;
            CHECK(red == doctest::Approx(0.90f).epsilon(0.05));
            CHECK(white == doctest::Approx(1.05f).epsilon(0.05));
        } else {
            CHECK(red == doctest::Approx(1.07f).epsilon(0.05));
            CHECK(white == 0.0f);
        }
    }
    CHECK(bordered == 1);
    std::vector<Block> laid = m;
    CHECK(insignia::lay(laid, set) == 0); // every one found its surface
}

// ==== end of n1k2 ====
