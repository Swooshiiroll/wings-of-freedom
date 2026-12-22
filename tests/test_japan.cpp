// Japan's fighters after the A2N3 (design/japan.md, core/models_jp.inc): each one's size, features,
// paint and national insignia against its design/planes/<id>.md.

#include "core/fighter.hpp"
#include "core/hitbox.hpp"
#include "core/insignia.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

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

// PLACEHOLDER

// ==== end of a6m2 ====

// ==== Nakajima Ki-43-I (`ki43`) ====

// PLACEHOLDER

// ==== end of ki43 ====

// ==== Nakajima Ki-44-II (`ki44`) ====

// PLACEHOLDER

// ==== end of ki44 ====

// ==== Kawasaki Ki-45 KAI (`ki45`) ====

// PLACEHOLDER

// ==== end of ki45 ====

// ==== Kawasaki Ki-61-I (`ki61`) ====

// PLACEHOLDER

// ==== end of ki61 ====

// ==== Mitsubishi A6M5 Zero (`a6m5`) ====

// PLACEHOLDER

// ==== end of a6m5 ====

// ==== Nakajima Ki-84-I (`ki84`) ====

// PLACEHOLDER

// ==== end of ki84 ====

// ==== Kawanishi N1K2-J (`n1k2`) ====

// PLACEHOLDER

// ==== end of n1k2 ====
