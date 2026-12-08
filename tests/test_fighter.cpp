#include "core/fighter.hpp"
#include "core/hitbox.hpp"
#include "core/raster.hpp"
#include "core/wireframe.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <tuple>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

namespace {
constexpr int kCell = 48;
constexpr float kOrigin = 24.0f;
// The single-engined fighters (the twins, the Bf 110C, P-38F, Beaufighter and Mosquito, have their
// own tests, below).
constexpr std::array<ModelId, 32> kFighterModels{
    ModelId::P26, ModelId::He51, ModelId::P12, ModelId::Ar65, ModelId::P36, ModelId::Bf109,
    ModelId::Fury, ModelId::Gauntlet, ModelId::Gladiator, ModelId::Hurricane, ModelId::Spitfire,
    // Germany's of 1939-42 (#246).
    ModelId::Bf109E, ModelId::Bf109F, ModelId::Fw190,
    // Germany's second batch of 1940-42 (#246): the Ju 87D.
    ModelId::Ju87,
    // The US fighters of 1940-42 (#246).
    ModelId::P40, ModelId::P40E, ModelId::Wildcat,
    // The UK's (#246).
    ModelId::Hurricane2c, ModelId::Spitfire5b,
    // Germany's of 1943-45, batch 1 (#247).
    ModelId::Bf109G, ModelId::Fw190A8, ModelId::Fw190F8,
    // Germany's of 1943-45, batch 2 (#247).
    ModelId::Fw190D9,
    // The UK's of 1942-43, batch 1 (#247): the Typhoon Ib and Spitfire IX.
    ModelId::Typhoon, ModelId::Spitfire9,
    // Batch 2 (#247): the Tempest V.
    ModelId::Tempest5,
    // The US fighters of 1943-45, the first batch (#247).
    ModelId::P47, ModelId::Hellcat, ModelId::P51B, ModelId::Corsair, ModelId::P51D};

struct Centre {
    float x = 0.0f;
    float y = 0.0f;
    int count = 0;
};

// The average position of the pixels showing blocks that pass `pick`.
template <typename Pick> Centre centre_of(const Sprite& s, const std::vector<Block>& m, Pick pick) {
    Centre c;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            const int id = s.block_at(x, y);
            if (id >= 0 && pick(m[static_cast<std::size_t>(id)])) {
                c.x += static_cast<float>(x);
                c.y += static_cast<float>(y);
                ++c.count;
            }
        }
    }
    if (c.count > 0) {
        c.x /= static_cast<float>(c.count);
        c.y /= static_cast<float>(c.count);
    }
    return c;
}

Sprite plane(const std::vector<Block>& m, float heading, float pitch, float bank) {
    return render_model(m, Pose{heading, pitch, bank}, kCell, kCell, kOrigin, kOrigin);
}

// Where the nose is drawn: the spinner rendered on its own (in the whole plane it's often behind
// the cowling, seen from the south).
Centre nose_at(float heading, float pitch) {
    std::vector<Block> spinner;
    for (const Block& b : fighter_model()) {
        if (b.colour == kSpinnerColour) {
            spinner.push_back(b);
        }
    }
    REQUIRE(spinner.size() == 1u);
    return centre_of(plane(spinner, heading, pitch, 0.0f), spinner,
                     [](const Block&) { return true; });
}
} // namespace

TEST_CASE("Heading north, the nose points straight up the screen") {
    const Centre nose = nose_at(0.0f, 0.0f);
    REQUIRE(nose.count > 0);
    CHECK(std::abs(nose.x - kOrigin) < 1.5f);
    CHECK(nose.y < kOrigin - 4.0f);
}

TEST_CASE("Each heading points the nose its own way") {
    // East is screen right, west left, north up, south down.
    CHECK(nose_at(90.0f, 0.0f).x > kOrigin + 8.0f);
    CHECK(nose_at(270.0f, 0.0f).x < kOrigin - 8.0f);
    CHECK(nose_at(0.0f, 0.0f).y < kOrigin - 4.0f);
    CHECK(nose_at(180.0f, 0.0f).y > kOrigin + 4.0f);
}

TEST_CASE("Pitch shows: the nose rises when climbing and drops when diving") {
    for (const float heading : {0.0f, 90.0f, 200.0f, 315.0f}) {
        CAPTURE(heading);
        const Centre level = nose_at(heading, 0.0f);
        CHECK(nose_at(heading, 40.0f).y < level.y - 3.0f);
        CHECK(nose_at(heading, -40.0f).y > level.y + 3.0f);
        // And every 10 degrees between is a step on the way up.
        float last = nose_at(heading, -40.0f).y + 1.0f;
        for (int p = -40; p <= 40; p += 10) {
            const Centre c = nose_at(heading, static_cast<float>(p));
            CHECK(c.y < last);
            last = c.y;
        }
    }
}

TEST_CASE("Banking right puts the right wing down") {
    const auto m = fighter_model();
    const auto right = [](const Block& b) { return b.part == Part::RightWing; };
    const auto left = [](const Block& b) { return b.part == Part::LeftWing; };
    // Heading north, the nose points up the screen and the right wing to the right.
    const Sprite banked = plane(m, 0.0f, 0.0f, 30.0f);
    CHECK(centre_of(banked, m, right).y > centre_of(banked, m, left).y + 2.0f);
    const Sprite other = plane(m, 0.0f, 0.0f, -30.0f);
    CHECK(centre_of(other, m, right).y < centre_of(other, m, left).y - 2.0f);
    const Sprite level = plane(m, 0.0f, 0.0f, 0.0f);
    CHECK(centre_of(level, m, right).y ==
          doctest::Approx(centre_of(level, m, left).y).epsilon(0.05));
}

TEST_CASE("A dark outline surrounds the plane") {
    const auto m = fighter_model();
    const Sprite s = plane(m, 30.0f, 10.0f, 0.0f);
    int outline = 0;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            const auto filled = [&](int nx, int ny) {
                return nx >= 0 && ny >= 0 && nx < s.w && ny < s.h && s.block_at(nx, ny) >= 0;
            };
            if (s.block_at(x, y) == -2) {
                ++outline;
                CHECK(s.at(x, y) == kOutline);
                CHECK(
                    (filled(x - 1, y) || filled(x + 1, y) || filled(x, y - 1) || filled(x, y + 1)));
            }
            if (s.block_at(x, y) >= 0) {
                // Nothing drawn touches an empty pixel: the outline is always between.
                for (const auto& [dx, dy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
                    const int nx = x + dx;
                    const int ny = y + dy;
                    if (nx >= 0 && ny >= 0 && nx < s.w && ny < s.h) {
                        CHECK(s.block_at(nx, ny) != -1);
                    }
                }
            }
        }
    }
    CHECK(outline > 20);
}

TEST_CASE("The whole plane fits its 48 px cell at every pose") {
    const auto m = fighter_model();
    for (int h = 0; h < 32; ++h) {
        for (int p = -40; p <= 40; p += 20) {
            for (const float b : {-30.0f, 0.0f, 30.0f}) {
                const Sprite s = plane(m, static_cast<float>(h) * 11.25f, static_cast<float>(p), b);
                for (int i = 0; i < kCell; ++i) {
                    // Nothing on the border rows and columns, so nothing was cut off.
                    REQUIRE(s.block_at(i, 0) == -1);
                    REQUIRE(s.block_at(i, kCell - 1) == -1);
                    REQUIRE(s.block_at(0, i) == -1);
                    REQUIRE(s.block_at(kCell - 1, i) == -1);
                }
            }
        }
    }
}

TEST_CASE("The shadow is the plane flattened: see-through, and shorter when pitched") {
    const auto m = fighter_model();
    const auto count = [](const Sprite& s) {
        int n = 0;
        for (const std::uint32_t px : s.pixels) {
            if (px != 0u) {
                CHECK(px == kShadow);
                ++n;
            }
        }
        return n;
    };
    const int level =
        count(render_shadow(m, Pose{0.0f, 0.0f, 0.0f}, kCell, kCell, kOrigin, kOrigin));
    const int steep =
        count(render_shadow(m, Pose{0.0f, 40.0f, 0.0f}, kCell, kCell, kOrigin, kOrigin));
    CHECK(level > 60);
    CHECK(steep < level);
}

TEST_CASE("A plane can be drawn with a part missing") {
    const auto m = fighter_model();
    const auto left = [](const Block& b) { return b.part == Part::LeftWing; };
    const Sprite whole = render_model(m, Pose{}, kCell, kCell, kOrigin, kOrigin);
    const Sprite broken = render_model(m, Pose{}, kCell, kCell, kOrigin, kOrigin,
                                       kAllParts & ~part_bit(Part::LeftWing));
    CHECK(centre_of(whole, m, left).count > 0);
    CHECK(centre_of(broken, m, left).count == 0);
}

namespace {
// Where the He 51's nose is drawn: its spinner on its own.
Centre he51_nose_at(float heading, float pitch) {
    std::vector<Block> spinner;
    for (const Block& b : he51_model()) {
        if (b.colour == kSpinnerColour) {
            spinner.push_back(b);
        }
    }
    REQUIRE(spinner.size() == 1u);
    return centre_of(plane(spinner, heading, pitch, 0.0f), spinner,
                     [](const Block&) { return true; });
}
} // namespace

TEST_CASE("The He 51 points its nose along its heading, and its pitch shows") {
    CHECK(he51_nose_at(90.0f, 0.0f).x > kOrigin + 8.0f);
    CHECK(he51_nose_at(270.0f, 0.0f).x < kOrigin - 8.0f);
    CHECK(he51_nose_at(0.0f, 0.0f).y < kOrigin - 4.0f);
    for (const float heading : {0.0f, 120.0f, 250.0f}) {
        CAPTURE(heading);
        CHECK(he51_nose_at(heading, 40.0f).y < he51_nose_at(heading, 0.0f).y - 3.0f);
        CHECK(he51_nose_at(heading, -40.0f).y > he51_nose_at(heading, 0.0f).y + 3.0f);
    }
}

TEST_CASE("The He 51 is a biplane: each side's upper and lower wings are one part") {
    const auto m = he51_model();
    int left = 0;
    int right = 0;
    float top = -100.0f;
    float bottom = 100.0f;
    for (const Block& b : m) {
        left += b.part == Part::LeftWing ? 1 : 0;
        right += b.part == Part::RightWing ? 1 : 0;
        if (b.part == Part::LeftWing) {
            for (const Vec3& c : b.corners) {
                top = std::max(top, c.z);
                bottom = std::min(bottom, c.z);
            }
        }
    }
    // Upper and lower wings with their tips, and the N strut's two legs (#184).
    CHECK(left >= 5);
    CHECK(right == left);
    CHECK(top - bottom > 4.0f);
    // Losing the left wing takes both its wings off.
    const auto lw = [](const Block& b) { return b.part == Part::LeftWing; };
    const Sprite broken = render_model(m, Pose{}, kCell, kCell, kOrigin, kOrigin,
                                       kAllParts & ~part_bit(Part::LeftWing));
    CHECK(centre_of(broken, m, lw).count == 0);
    CHECK(plane_model(ModelId::He51).size() == m.size());
    CHECK(plane_model(ModelId::P26).size() == fighter_model().size());
}

TEST_CASE("The He 51 fits its 48 px cell at every pose") {
    const auto m = he51_model();
    for (int h = 0; h < 32; ++h) {
        for (int p = -40; p <= 40; p += 20) {
            for (const float b : {-30.0f, 0.0f, 30.0f}) {
                const Sprite s = plane(m, static_cast<float>(h) * 11.25f, static_cast<float>(p), b);
                for (int i = 0; i < kCell; ++i) {
                    REQUIRE(s.block_at(i, 0) == -1);
                    REQUIRE(s.block_at(i, kCell - 1) == -1);
                    REQUIRE(s.block_at(0, i) == -1);
                    REQUIRE(s.block_at(kCell - 1, i) == -1);
                }
            }
        }
    }
}

TEST_CASE("A scaled model fits its cell at the smallest and largest sprite sizes") {
    for (const ModelId id : kFighterModels) {
        for (const int step : {2, 4, 8, 12}) {
            const int cell = 6 * step * model_cells(id);
            const std::vector<Block> m =
                scaled_model(plane_model(id), static_cast<float>(step) / 8.0f);
            const int canvas = cell * 3; // drawn on a bigger canvas, nothing may fall outside
            const int lo = cell;
            const int hi = cell * 2;
            for (int h = 0; h < 32; h += 3) {
                for (int p = -40; p <= 40; p += 40) {
                    for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                        const Sprite s = render_model(
                            m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                            canvas, canvas, static_cast<float>(canvas) * 0.5f,
                            static_cast<float>(canvas) * 0.5f);
                        int outside = 0;
                        for (int y = 0; y < canvas; ++y) {
                            for (int x = 0; x < canvas; ++x) {
                                const bool in = x >= lo && x < hi && y >= lo && y < hi;
                                outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                            }
                        }
                        CAPTURE(static_cast<int>(id));
                        CAPTURE(step);
                        CAPTURE(h);
                        REQUIRE(outside == 0);
                    }
                }
            }
        }
    }
}

TEST_CASE("Seen from any heading, every part of the tail is drawn") {
    for (const ModelId id : kFighterModels) {
        const std::vector<Block> model = plane_model(id);
        CAPTURE(static_cast<int>(id));
        for (std::size_t i = 0; i < model.size(); ++i) {
            const Block& b = model[i];
            // Paint (the UK's bands) is only for looks, and may be thinner than a pixel.
            if (b.part != Part::Tail || b.detail) {
                continue;
            }
            CAPTURE(i);
            const std::vector<Block> one{b};
            for (int step = 0; step < 32; ++step) {
                const float heading = static_cast<float>(step) * 11.25f;
                CAPTURE(heading);
                const Sprite s = plane(one, heading, 0.0f, 0.0f);
                CHECK(std::any_of(s.block.begin(), s.block.end(),
                                  [](auto block) { return block >= 0; }));
            }
        }
    }
}

TEST_CASE("Heading north or south, the spinner shows too") {
    for (const ModelId id : kFighterModels) {
        const std::vector<Block> model = plane_model(id);
        CAPTURE(static_cast<int>(id));
        std::vector<Block> spinner;
        for (const Block& b : model) {
            if (b.colour == kSpinnerColour) {
                spinner.push_back(b);
            }
        }
        for (const float heading : {0.0f, 180.0f}) {
            const Sprite s = plane(spinner, heading, 0.0f, 0.0f);
            CHECK(
                std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
        }
    }
}

TEST_CASE("Every fighter points its nose along its heading, shows its pitch and fits its cell") {
    for (const ModelId id : kFighterModels) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> m = plane_model(id);
        std::vector<Block> spinner;
        for (const Block& b : m) {
            if (b.colour == kSpinnerColour) {
                spinner.push_back(b);
            }
        }
        REQUIRE(spinner.size() == 1u);
        const auto nose = [&](float heading, float pitch) {
            return centre_of(plane(spinner, heading, pitch, 0.0f), spinner,
                             [](const Block&) { return true; });
        };
        CHECK(nose(90.0f, 0.0f).x > kOrigin + 6.0f);
        CHECK(nose(270.0f, 0.0f).x < kOrigin - 6.0f);
        CHECK(nose(0.0f, 0.0f).y < kOrigin - 3.0f);
        CHECK(nose(180.0f, 0.0f).y > kOrigin + 3.0f);
        CHECK(nose(0.0f, 40.0f).y < nose(0.0f, 0.0f).y - 3.0f);
        CHECK(nose(0.0f, -40.0f).y > nose(0.0f, 0.0f).y + 3.0f);
        // Its own cell: a fighter's, or two for one at its true size past that (the Hurricane).
        const int cell = kCell * model_cells(id);
        const float mid = static_cast<float>(cell) * 0.5f;
        for (int h = 0; h < 32; ++h) {
            for (int p = -40; p <= 40; p += 20) {
                for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                    const Sprite s = render_model(
                        m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank}, cell,
                        cell, mid, mid);
                    for (int i = 0; i < cell; ++i) {
                        REQUIRE(s.block_at(i, 0) == -1);
                        REQUIRE(s.block_at(i, cell - 1) == -1);
                        REQUIRE(s.block_at(0, i) == -1);
                        REQUIRE(s.block_at(cell - 1, i) == -1);
                    }
                }
            }
        }
    }
}

TEST_CASE("Bombers fit their double cells at every pose and size, and are about twice a fighter") {
    float fighter = 0.0f; // the P-26A, half across
    for (const Block& b : plane_model(ModelId::P26)) {
        for (const Vec3& c : b.corners) {
            fighter = std::max(fighter, std::abs(c.x));
        }
    }
    for (const ModelId id : {ModelId::B6, ModelId::Do23, ModelId::B10, ModelId::He111,
                             ModelId::Heyford, ModelId::Blenheim}) {
        CAPTURE(static_cast<int>(id));
        REQUIRE(model_cells(id) == 2);
        for (const int step : {2, 4, 8, 12}) {
            const int cell = 6 * step * model_cells(id);
            const std::vector<Block> m =
                scaled_model(plane_model(id), static_cast<float>(step) / 8.0f);
            const int canvas = cell * 2;
            const int lo = cell / 2;
            const int hi = lo + cell;
            for (int h = 0; h < 32; h += 3) {
                for (int p = -40; p <= 40; p += 40) {
                    for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                        const Sprite s = render_model(
                            m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                            canvas, canvas, static_cast<float>(canvas) * 0.5f,
                            static_cast<float>(canvas) * 0.5f);
                        int outside = 0;
                        for (int y = 0; y < canvas; ++y) {
                            for (int x = 0; x < canvas; ++x) {
                                const bool in = x >= lo && x < hi && y >= lo && y < hi;
                                outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                            }
                        }
                        CAPTURE(step);
                        CAPTURE(h);
                        CAPTURE(p);
                        REQUIRE(outside == 0);
                    }
                }
            }
        }
        // Across: about twice the P-26A or more (the Blenheim I, the smallest, 1.97 times).
        float widest = 0.0f;
        for (const Block& b : plane_model(id)) {
            for (const Vec3& c : b.corners) {
                widest = std::max(widest, std::abs(c.x));
            }
        }
        CHECK(widest >= fighter * 1.9f);
        CHECK(widest <= 33.0f);
    }
}

TEST_CASE("The F-22 is its true size and shape, in a few flat colours") {
    const auto widest = [](ModelId id) {
        float w = 0.0f;
        for (const Block& b : plane_model(id)) {
            for (const Vec3& c : b.corners) {
                w = std::max(w, std::abs(c.x));
            }
        }
        return w;
    };
    float nose = 0.0f;
    float tail = 0.0f;
    float belly = 0.0f;
    for (const Block& b : plane_model(ModelId::F22)) {
        for (const Vec3& c : b.corners) {
            nose = std::max(nose, c.y);
            tail = std::min(tail, c.y);
            belly = std::min(belly, c.z);
        }
    }
    // The real one is 44 ft 6 in across and 62 ft 1 in long, and the P-36 37 ft 4 in across.
    CHECK(widest(ModelId::F22) * 2.0f / (nose - tail) == doctest::Approx(0.717).epsilon(0.03));
    CHECK(widest(ModelId::F22) / widest(ModelId::P36) == doctest::Approx(1.19).epsilon(0.05));
    CHECK(plane_type(PlaneId::F22A).size == doctest::Approx(1.6f));
    CHECK(belly < -2.0f); // a deep body, not a flat plate
    // Hits follow what's drawn: the wing's from its leading root to its trailing edge.
    const WingShape& wings = wing_shape(ModelId::F22);
    CHECK(wings.span == doctest::Approx(widest(ModelId::F22)));
    CHECK(wings.front == doctest::Approx(2.9f));
    CHECK(wings.back == doctest::Approx(-15.35f));
    std::vector<Rgb8> colours;
    bool glow = false;
    for (const Block& b : plane_model(ModelId::F22)) {
        if (std::none_of(colours.begin(), colours.end(), [&b](Rgb8 c) { return c == b.colour; })) {
            colours.push_back(b.colour);
        }
        glow = glow || b.colour == kSpinnerColour; // the nozzles', as red as a spinner
    }
    CHECK(colours.size() <= 6u);
    CHECK(glow);
}

TEST_CASE("The F-22 fits its double cell at every size and attitude") {
    for (const int step : {2, 8, 12}) {
        const int cell = 6 * step * model_cells(ModelId::F22);
        const std::vector<Block> m =
            scaled_model(plane_model(ModelId::F22), static_cast<float>(step) / 8.0f);
        const int canvas = cell * 2;
        const int lo = cell / 2;
        const int hi = lo + cell;
        for (int h = 0; h < 32; h += 4) {
            for (int p = -90; p <= 90; p += 45) {
                for (const float bank : {-60.0f, 0.0f, 60.0f}) {
                    const Sprite s = render_model(
                        m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                        canvas, canvas, static_cast<float>(cell), static_cast<float>(cell));
                    int outside = 0;
                    for (int y = 0; y < canvas; ++y) {
                        for (int x = 0; x < canvas; ++x) {
                            const bool in = x >= lo && x < hi && y >= lo && y < hi;
                            outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                        }
                    }
                    CAPTURE(step);
                    CAPTURE(h);
                    CAPTURE(p);
                    REQUIRE(outside == 0);
                }
            }
        }
    }
}

TEST_CASE("A tumbling pose is drawn to the nearest heading, 5 degrees of pitch and 15 of bank") {
    CHECK(tumble_key({0.0f, 0.0f, 0.0f}) == TumbleKey{0, 0, 0});
    CHECK(tumble_key({359.0f, -2.0f, 7.0f}) == TumbleKey{0, 0, 0});
    CHECK(tumble_key({0.0f, -4.0f, 0.0f}) == TumbleKey{0, 71, 0});
    CHECK(tumble_key({90.0f, -90.0f, 180.0f}) == TumbleKey{8, 54, 12});
    CHECK(tumble_key({90.0f, 270.0f, -180.0f}) == TumbleKey{8, 54, 12}); // the same attitude
    CHECK(tumble_key({0.0f, -15.0f, 405.0f}) == TumbleKey{0, 69, 3});
    // A tail-less flip snaps to 15 degrees: a third as many poses.
    CHECK(tumble_key({0.0f, -8.0f, 0.0f}, kTumbleFlipStepDeg) == TumbleKey{0, 69, 0});
    CHECK(tumble_key({0.0f, -7.0f, 0.0f}, kTumbleFlipStepDeg) == TumbleKey{0, 0, 0});
    CHECK(tumble_key({0.0f, 100.0f, 0.0f}, kTumbleFlipStepDeg) == TumbleKey{0, 21, 0});
    const Pose p = tumble_pose({8, 54, 12});
    CHECK(p.heading_deg == 90.0f);
    CHECK(p.pitch_deg == 270.0f);
    CHECK(p.bank_deg == 180.0f);
    // Upside down and nose-first poses are drawn: the sprite isn't empty.
    for (const Pose& pose : {Pose{45.0f, -75.0f, 120.0f}, Pose{200.0f, 180.0f, 0.0f}}) {
        const Sprite s = render_model(fighter_model(), pose, 48, 48, 24.0f, 24.0f);
        int drawn = 0;
        for (const std::uint32_t px : s.pixels) {
            drawn += px != 0u ? 1 : 0;
        }
        CHECK(drawn > 40);
    }
}

namespace {
// Pixels of the left or right wing in a sprite, and how many of them are holes.
struct WingPixels {
    int drawn = 0;
    int holes = 0;
};
WingPixels wing_pixels(const std::vector<Block>& model, const Sprite& s, Part wing) {
    WingPixels out;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            const int block = s.block_at(x, y);
            if (block >= 0 && model[static_cast<std::size_t>(block)].part == wing) {
                ++out.drawn;
                out.holes += s.at(x, y) == kHole ? 1 : 0;
            }
        }
    }
    return out;
}
} // namespace

TEST_CASE("A wing shows wear from a quarter, half and three quarters damaged") {
    CHECK(wear_level(1.0f) == 0);
    CHECK(wear_level(0.76f) == 0);
    CHECK(wear_level(0.75f) == 1);
    CHECK(wear_level(0.5f) == 2);
    CHECK(wear_level(0.25f) == 3);
    CHECK(wear_level(0.01f) == 3);
}

TEST_CASE("Every plane's wings get holes, then more, then pieces torn out, on that side only") {
    for (int m = 0; m < kModels; ++m) {
        CAPTURE(m);
        const std::vector<Block> model = plane_model(static_cast<ModelId>(m));
        const int cell = model_cells(static_cast<ModelId>(m)) * 48;
        const float mid = static_cast<float>(cell) * 0.5f;
        std::array<WingPixels, 4> right{};
        std::array<WingPixels, 4> left{};
        for (std::uint8_t level = 0; level <= 3; ++level) {
            const Sprite s =
                render_model(model, Pose{}, cell, cell, mid, mid, kAllParts, WingWear{0, level});
            right[level] = wing_pixels(model, s, Part::RightWing);
            left[level] = wing_pixels(model, s, Part::LeftWing);
        }
        CHECK(right[0].holes == 0);
        CHECK(right[1].holes > 0);
        CHECK(right[2].holes > right[1].holes);
        CHECK(right[3].drawn < right[2].drawn * 95 / 100); // pieces gone
        CHECK(right[3].drawn > right[0].drawn / 2);        // but a wing still
        for (std::size_t level = 1; level <= 3; ++level) {
            CHECK(left[level].holes == 0);
            CHECK(left[level].drawn == left[0].drawn);
        }
        // And the left wing the same way, in a bank.
        const Pose banked{135.0f, 10.0f, 30.0f};
        const Sprite whole = render_model(model, banked, cell, cell, mid, mid);
        const Sprite torn =
            render_model(model, banked, cell, cell, mid, mid, kAllParts, WingWear{3, 0});
        CHECK(wing_pixels(model, torn, Part::LeftWing).holes > 0);
        CHECK(wing_pixels(model, torn, Part::LeftWing).drawn <
              wing_pixels(model, whole, Part::LeftWing).drawn);
    }
}

namespace {
struct Extent {
    int x0 = 1 << 20;
    int y0 = 1 << 20;
    int x1 = -1;
    int y1 = -1;
};

// Where block `b` shows in the sprite.
Extent extent_of(const Sprite& s, int b) {
    Extent e;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            if (s.block_at(x, y) == b) {
                e.x0 = std::min(e.x0, x);
                e.y0 = std::min(e.y0, y);
                e.x1 = std::max(e.x1, x);
                e.y1 = std::max(e.y1, y);
            }
        }
    }
    return e;
}

constexpr Rgb8 kGrey{150, 150, 150};
} // namespace

TEST_CASE("Seen straight on, a block shows at its true size from the side, top and front") {
    // 4 u across, 8 u long (nose at y = 5), 1 u tall, at 4 px per u, origin at (50, 50).
    const std::vector<Block> model{
        box(-2.0f, 2.0f, -3.0f, 5.0f, 0.0f, 1.0f, kGrey, Part::Fuselage)};
    const auto at = [&model](OrthoView v) { return render_ortho(model, v, 100, 100, 50, 50, 4); };

    const Extent top = extent_of(at(OrthoView::Top), 0); // nose up
    CHECK(top.x0 == 42);
    CHECK(top.x1 == 57);
    CHECK(top.y0 == 30);
    CHECK(top.y1 == 61);

    const Extent side = extent_of(at(OrthoView::Side), 0); // from the left: nose to the left
    CHECK(side.x0 == 30);
    CHECK(side.x1 == 61);
    CHECK(side.y0 == 46);
    CHECK(side.y1 == 49);

    const Extent front = extent_of(at(OrthoView::Front), 0);
    CHECK(front.x0 == 42);
    CHECK(front.x1 == 57);
    CHECK(front.y0 == 46);
    CHECK(front.y1 == 49);

    // The 1 px outline goes round it.
    CHECK(at(OrthoView::Top).block_at(41, 40) == -2);
}

TEST_CASE("Seen straight on, the nearer block hides the one behind it") {
    // From above, the upper block.
    const std::vector<Block> stacked{
        box(-1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 1.0f, kGrey, Part::Fuselage),
        box(-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 2.0f, kGrey, Part::Fuselage)};
    CHECK(render_ortho(stacked, OrthoView::Top, 100, 100, 50, 50, 4).block_at(50, 50) == 1);
    // From the left, the left one.
    const std::vector<Block> sides{
        box(2.0f, 4.0f, -1.0f, 1.0f, 0.0f, 1.0f, kGrey, Part::RightWing),
        box(-4.0f, -2.0f, -1.0f, 1.0f, 0.0f, 1.0f, kGrey, Part::LeftWing)};
    CHECK(render_ortho(sides, OrthoView::Side, 100, 100, 50, 50, 4).block_at(50, 48) == 1);
    // From ahead, the front one; and the right wing shows on the viewer's left.
    const std::vector<Block> ends{box(-1.0f, 1.0f, 2.0f, 4.0f, 0.0f, 1.0f, kGrey, Part::Engine),
                                  box(-1.0f, 1.0f, -4.0f, -2.0f, 0.0f, 1.0f, kGrey, Part::Tail)};
    CHECK(render_ortho(ends, OrthoView::Front, 100, 100, 50, 50, 4).block_at(50, 48) == 0);
    CHECK(extent_of(render_ortho(sides, OrthoView::Front, 100, 100, 50, 50, 4), 0).x1 < 50);
}

TEST_CASE(
    "Every plane's straight-on views are drawn, mirrored left to right from above and ahead") {
    for (int i = 0; i < kModels; ++i) {
        const auto id = static_cast<ModelId>(i);
        CAPTURE(i);
        const std::vector<Block> model = plane_model(id);
        for (const OrthoView view : kOrthoViews) {
            CAPTURE(static_cast<int>(view));
            const Sprite s = render_ortho(model, view, 400, 400, 200, 200, 4);
            int drawn = 0;
            int mirrored = 0;
            for (int y = 0; y < s.h; ++y) {
                for (int x = 0; x < s.w; ++x) {
                    if (s.block_at(x, y) >= 0) {
                        ++drawn;
                        mirrored += s.block_at(399 - x, y) >= 0 ? 1 : 0;
                    }
                }
            }
            CHECK(drawn > 200);
            // Nothing reaches the edge: the plane fits its 100 u panel.
            CHECK(extent_of(s, -2).x0 > 0);
            // The Spitfire's radiator hangs under its starboard wing alone, and its smaller oil
            // cooler under the port: seen from ahead it's a little lopsided, as the real one.
            const bool lopsided =
                (id == ModelId::Spitfire || id == ModelId::Spitfire5b) && view == OrthoView::Front;
            if (view != OrthoView::Side) {
                CHECK(mirrored * 100 >= drawn * (lopsided ? 92 : 97));
            }
        }
    }
}

TEST_CASE("The model views sheet lays out its panels and grid as tools/plane-ref draws them") {
    const ViewsLayout layout; // 8 px per u, 40 u each way, 16 px margins
    const Sprite empty = model_views({}, layout);
    CHECK(empty.w == 3 * 640 + 4 * 16);
    CHECK(empty.h == 640 + 2 * 16);
    CHECK(views_origin(OrthoView::Side, layout) == std::array<int, 2>{336, 336});
    CHECK(views_origin(OrthoView::Top, layout) == std::array<int, 2>{992, 336});
    CHECK(views_origin(OrthoView::Front, layout) == std::array<int, 2>{1648, 336});
    CHECK(empty.at(5, 5) == kViewsMargin);
    CHECK(empty.at(336, 336) == kViewsAxis);
    CHECK(empty.at(336 + 8, 336 - 8) == kViewsMinor);  // u = 1, 1
    CHECK(empty.at(336 + 80, 336 - 4) == kViewsMajor); // the line at u = 10
    CHECK(empty.at(336 + 4, 336 - 4) == kViewsPaper);
    CHECK(empty.at(992 - 80, 336 + 4) == kViewsMajor); // u = -10 in the top view

    // Two blocks side by side: their meeting edge is drawn darker.
    const std::vector<Block> pair{box(-2.0f, 0.0f, -2.0f, 2.0f, 0.0f, 1.0f, kGrey, Part::LeftWing),
                                  box(0.0f, 2.0f, -2.0f, 2.0f, 0.0f, 1.0f, kGrey, Part::RightWing)};
    const Sprite sheet = model_views(pair, layout);
    const auto [ox, oy] = views_origin(OrthoView::Top, layout);
    CHECK(sheet.block_at(ox - 1, oy) == 0);
    CHECK(sheet.block_at(ox, oy) == 1);
    CHECK((sheet.at(ox - 1, oy) & 0xffu) < (sheet.at(ox - 3, oy) & 0xffu));
}

namespace {
constexpr std::array<ModelId, 3> kUkModels{ModelId::Fury, ModelId::Gauntlet, ModelId::Gladiator};

// How far a model reaches: out to either side, forward, back, up and down.
struct Reach {
    float span = 0.0f;
    float nose = -100.0f;
    float tail = 100.0f;
    float top = -100.0f;
    float bottom = 100.0f;
};
Reach reach_of(const std::vector<Block>& m) {
    Reach r;
    for (const Block& b : m) {
        for (const Vec3& c : b.corners) {
            r.span = std::max(r.span, std::abs(c.x));
            r.nose = std::max(r.nose, c.y);
            r.tail = std::min(r.tail, c.y);
            r.top = std::max(r.top, c.z);
            r.bottom = std::min(r.bottom, c.z);
        }
    }
    return r;
}

// A band's colour, not the silver, the dark parts or the glass.
bool bright(Rgb8 c) {
    const int hi = std::max({c.r, c.g, c.b});
    const int lo = std::min({c.r, c.g, c.b});
    return hi - lo > 80;
}
} // namespace

TEST_CASE("The UK's biplanes are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // level, wheels to the top, as their reference drawings have it
    };
    // design/planes/<id>.md
    for (const Real& real :
         {Real{ModelId::Fury, 30.0f, 26.0f + 8.0f / 12.0f, 8.0f},
          Real{ModelId::Gauntlet, 32.0f + 9.5f / 12.0f, 26.0f + 5.0f / 12.0f, 8.45f},
          Real{ModelId::Gladiator, 32.0f + 3.0f / 12.0f, 27.0f + 5.0f / 12.0f, 8.6f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
}

TEST_CASE("The UK's biplanes: each side's two wings and struts are one part, mirrored") {
    for (const ModelId id : kUkModels) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        int left = 0;
        int right = 0;
        float top = -100.0f;
        float bottom = 100.0f;
        for (const Block& b : m) {
            left += b.part == Part::LeftWing ? 1 : 0;
            right += b.part == Part::RightWing ? 1 : 0;
            if (b.part == Part::LeftWing) {
                for (const Vec3& c : b.corners) {
                    top = std::max(top, c.z);
                    bottom = std::min(bottom, c.z);
                }
            }
        }
        CHECK(left == right);
        CHECK(top - bottom > 4.0f); // an upper and a lower wing
        const auto lw = [](const Block& b) { return b.part == Part::LeftWing; };
        const Sprite broken = render_model(m, Pose{}, kCell, kCell, kOrigin, kOrigin,
                                           kAllParts & ~part_bit(Part::LeftWing));
        CHECK(centre_of(broken, m, lw).count == 0); // both go together
    }
}

TEST_CASE("Hits on the UK's biplanes follow their models: span, wings and nose") {
    for (const ModelId id : kUkModels) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
    }
}

namespace {
constexpr std::array<ModelId, 2> kUkMonoplanes{ModelId::Hurricane, ModelId::Spitfire};

// How thick a block is between its two ends (corners 0-3 and 4-7): a plate's underside to its
// top, a profile's one side to the other.
float thickness(const Block& b) {
    float most = 0.0f;
    for (std::size_t i = 0; i < 4; ++i) {
        const Vec3 a = b.corners[i];
        const Vec3 o = b.corners[i + 4];
        most = std::max(most, std::hypot(o.x - a.x, o.y - a.y, o.z - a.z));
    }
    return most;
}

// The RAF's colours (design/planes/<id>.md): the camouflage as built, the fighters' Sky underneath
// and the bombers' Night (far darker than the camouflage); the bands' white.
constexpr Rgb8 kDarkEarth{116, 95, 70};
constexpr Rgb8 kDarkGreen{72, 72, 55};
constexpr Rgb8 kSky{187, 201, 165};
bool night(Rgb8 c) {
    return std::max({c.r, c.g, c.b}) < 60;
}
bool white(Rgb8 c) {
    return std::min({c.r, c.g, c.b}) > 200;
}
// A coat of Sky under a wing or the fuselage: a plate a hair thick.
bool underside_coat(const Block& b) {
    return b.detail && thickness(b) < 0.1f && b.colour == kSky;
}
// The red, white and blue bands: paint, the red and the blue bright.
bool band(const Block& b) {
    return b.detail && (bright(b.colour) || white(b.colour)) && b.colour != kSpinnerColour;
}
bool on_wing(const Block& b) {
    return b.part == Part::LeftWing || b.part == Part::RightWing;
}
} // namespace

TEST_CASE("The Hurricane and Spitfire are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight with the gear up, radiator to fin top, as their references
    };
    // design/planes/<id>.md
    for (const Real& real :
         {Real{ModelId::Hurricane, 40.0f, 31.0f + 5.0f / 12.0f, 6.6f},
          Real{ModelId::Spitfire, 36.0f + 10.0f / 12.0f, 29.0f + 11.0f / 12.0f, 6.3f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
}

TEST_CASE("The Hurricane and Spitfire: the true 1940 camouflage above, Sky underneath") {
    for (const ModelId id : kUkMonoplanes) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        // The coats under the wings and the belly, Sky on both sides (owner, 2026-12-04).
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            coats += underside_coat(b) ? 1 : 0;
            CHECK(b.colour != Rgb8{40, 43, 47}); // no Night underneath any more
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(coats >= 8);
        // They, the camouflage's patches and the bands are paint, off the damage wireframe.
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight they never show, not even as a stray pixel at an edge.
        int shown = 0;
        for (int h = 0; h < 32; ++h) {
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            for (const auto block : s.block) {
                shown += block >= 0 && underside_coat(m[static_cast<std::size_t>(block)]) ? 1 : 0;
            }
        }
        CHECK(shown == 0);
        // From above, each wing shows the two camouflage colours as built, Dark Earth and Dark
        // Green, besides its bands (and maybe a glimpse of the Spitfire's radiator behind it);
        // from below, upside down, each is Sky.
        const Sprite above = plane(m, 0.0f, 0.0f, 0.0f);
        const Sprite below = plane(m, 0.0f, 0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            for (const auto block : above.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                if (b.part == wing && !band(b) && b.colour != kSky &&
                    std::none_of(camo.begin(), camo.end(),
                                 [&b](Rgb8 c) { return c == b.colour; })) {
                    camo.push_back(b.colour);
                }
            }
            CHECK(camo.size() == 2u);
            for (const Rgb8 c : camo) {
                CHECK((c == kDarkEarth || c == kDarkGreen));
            }
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    ++drawn;
                    under += m[static_cast<std::size_t>(block)].colour == kSky ? 1 : 0;
                }
            }
            CHECK(under * 3 > drawn * 2);
        }
    }
}

TEST_CASE("Hits on the Hurricane and Spitfire follow their models, and their radiators aren't "
          "engine hits") {
    for (const ModelId id : kUkMonoplanes) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        // The engine is all ahead of the cockpit: the radiator under the Hurricane's centre
        // section and the Spitfire's under its wing are the fuselage's and the wing's.
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

namespace {
constexpr std::array<ModelId, 2> kUkBombers{ModelId::Heyford, ModelId::Blenheim};
constexpr Rgb8 kNivo{64, 71, 53}; // design/planes/heyford.md
constexpr int kBomberCell = 96;   // a bomber's double cell at full size
} // namespace

TEST_CASE("The UK's bombers are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // level, as their reference drawings have it
    };
    // design/planes/<id>.md: the Heyford from its wheels to its fin tops, the Blenheim I from its
    // belly to its fin top.
    for (const Real& real :
         {Real{ModelId::Heyford, 75.0f, 58.0f, 15.9f},
          Real{ModelId::Blenheim, 56.0f + 4.0f / 12.0f, 39.0f + 9.0f / 12.0f, 8.6f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
}

TEST_CASE("The UK's bombers point their noses along their heading by their two red hubs, and their "
          "pitch shows") {
    for (const ModelId id : kUkBombers) {
        CAPTURE(static_cast<int>(id));
        std::vector<Block> hubs;
        for (const Block& b : plane_model(id)) {
            if (b.colour == kSpinnerColour) {
                hubs.push_back(b);
            }
        }
        REQUIRE(hubs.size() == 2u); // one on each engine
        constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
        const auto nose = [&hubs](float heading, float pitch) {
            return centre_of(render_model(hubs, Pose{heading, pitch, 0.0f}, kBomberCell,
                                          kBomberCell, kMid, kMid),
                             hubs, [](const Block&) { return true; });
        };
        CHECK(nose(90.0f, 0.0f).x > kMid + 6.0f);
        CHECK(nose(270.0f, 0.0f).x < kMid - 6.0f);
        CHECK(nose(0.0f, 0.0f).y < kMid - 3.0f);
        CHECK(nose(180.0f, 0.0f).y > kMid + 3.0f);
        CHECK(std::abs(nose(0.0f, 0.0f).x - kMid) < 1.5f); // between the engines
        CHECK(nose(0.0f, 40.0f).y < nose(0.0f, 0.0f).y - 3.0f);
        CHECK(nose(0.0f, -40.0f).y > nose(0.0f, 0.0f).y + 3.0f);
    }
}

TEST_CASE("The UK's bombers: their engines are out on the wings, and hits follow their models") {
    for (const ModelId id : kUkBombers) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span)); // the tips are the widest
        // Their nacelles: a twin's engines on the wings, hit over them, not along the body.
        CHECK(wings.engine_in > 3.0f);
        CHECK(wings.engine_out < 9.0f);
        const BodyShape& body = body_shape(id);
        CHECK(body.engine.empty());
        CHECK(body.nose == doctest::Approx(r.nose));
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.cockpit.empty()); // the pilot, and the gunners' places
        CHECK(body.nacelle.front > body.nacelle.back);
        // Every part of the tail shows from every heading.
        for (const Block& b : m) {
            if (b.part != Part::Tail || b.detail) {
                continue;
            }
            const std::vector<Block> one{b};
            for (int step = 0; step < 32; ++step) {
                const Sprite s =
                    render_model(one, Pose{static_cast<float>(step) * 11.25f, 0.0f, 0.0f},
                                 kBomberCell, kBomberCell, 48.0f, 48.0f);
                CHECK(std::any_of(s.block.begin(), s.block.end(),
                                  [](auto block) { return block >= 0; }));
            }
        }
    }
}

TEST_CASE("The Heyford is NIVO all over, with the UK's bands and the game's red spinners") {
    const auto m = plane_model(ModelId::Heyford);
    std::vector<Block> structure;
    for (const Block& b : m) {
        // NIVO, its darker shade, the struts and tyres, the windscreen, the heads, the spinners,
        // and the bands.
        const bool known = b.colour == kNivo || b.colour == Rgb8{48, 54, 40} ||
                           b.colour == Rgb8{44, 44, 42} || b.colour == Rgb8{52, 66, 76} ||
                           b.colour == Rgb8{98, 68, 42} || b.colour == kSpinnerColour || band(b);
        CHECK(known);
        if (!b.detail) {
            structure.push_back(b);
        }
    }
    // The bands are paint, off the damage wireframe.
    CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
    // From above, most of it is NIVO.
    const Sprite s =
        render_model(m, Pose{30.0f, 0.0f, 0.0f}, kBomberCell, kBomberCell, 48.0f, 48.0f);
    int drawn = 0;
    int nivo = 0;
    for (const auto block : s.block) {
        if (block >= 0) {
            ++drawn;
            nivo += m[static_cast<std::size_t>(block)].colour == kNivo ? 1 : 0;
        }
    }
    CHECK(nivo * 10 > drawn * 7);
}

TEST_CASE("The Blenheim I: Dark Earth and Dark Green above, Night below and a third of the way up "
          "its sides, with the UK's bands") {
    const auto m = plane_model(ModelId::Blenheim);
    std::vector<Block> structure;
    for (const Block& b : m) {
        CHECK((!bright(b.colour) || b.colour == kSpinnerColour || band(b)));
        if (!b.detail) {
            structure.push_back(b);
        }
    }
    // The undersides' plates, the lower third and the bands are paint, off the damage wireframe.
    CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
    // From above each wing shows the two colours besides its bands; upside down, each is mostly
    // Night.
    const Sprite above = render_model(m, Pose{}, kBomberCell, kBomberCell, 48.0f, 48.0f);
    const Sprite below =
        render_model(m, Pose{0.0f, 0.0f, 180.0f}, kBomberCell, kBomberCell, 48.0f, 48.0f);
    for (const Part wing : {Part::LeftWing, Part::RightWing}) {
        CAPTURE(static_cast<int>(wing));
        std::vector<Rgb8> camo;
        int under = 0;
        int drawn = 0;
        for (const auto block : above.block) {
            const Block* b = block >= 0 ? &m[static_cast<std::size_t>(block)] : nullptr;
            if (b != nullptr && b->part == wing && !band(*b)) {
                const Rgb8 c = b->colour;
                CHECK_FALSE(night(c));
                if (std::none_of(camo.begin(), camo.end(), [c](Rgb8 k) { return k == c; })) {
                    camo.push_back(c);
                }
            }
        }
        CHECK(camo.size() == 2u);
        for (const auto block : below.block) {
            if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                ++drawn;
                under += night(m[static_cast<std::size_t>(block)].colour) ? 1 : 0;
            }
        }
        // (Its wing is thick: from 30 degrees its edges show too.)
        CHECK(under * 5 > drawn * 3);
    }
    // From the side, at y -8.3 on the rear fuselage behind the bands (its belly at z -0.48, its top
    // at 2.1): Night low down, Dark Earth higher up.
    const Sprite side = render_ortho(m, OrthoView::Side, 400, 200, 200, 100, 8);
    const auto colour_at = [&](float y, float z) {
        const int block = side.block_at(200 - static_cast<int>(std::lround(y * 8.0f)),
                                        100 - static_cast<int>(std::lround(z * 8.0f)));
        REQUIRE(block >= 0);
        return m[static_cast<std::size_t>(block)].colour;
    };
    CHECK(night(colour_at(-8.3f, -0.25f)));
    CHECK(colour_at(-8.3f, 1.2f) == kDarkEarth);
}

namespace {
constexpr std::array<ModelId, 10> kUkPlanes{
    ModelId::Fury,        ModelId::Gauntlet,  ModelId::Gladiator, ModelId::Hurricane,
    ModelId::Spitfire,    ModelId::Heyford,   ModelId::Blenheim,  ModelId::Beaufighter,
    ModelId::Hurricane2c, ModelId::Spitfire5b};
constexpr Rgb8 kUkRed{196, 36, 40};
constexpr Rgb8 kUkWhite{236, 236, 232};
constexpr Rgb8 kUkBlue{40, 62, 152};
// Where one of the three 1.2 u rings still drops out of the full-size sprite, level: the heading
// steps (of 11.25 degrees) per plane, nearly all flying straight down the screen (step 16).
struct RingGap {
    ModelId id;
    int step;
};
constexpr std::array<RingGap, 16> kRingGaps{{{ModelId::Fury, 1},
                                             {ModelId::Fury, 14},
                                             {ModelId::Fury, 16},
                                             {ModelId::Fury, 18},
                                             {ModelId::Gauntlet, 16},
                                             {ModelId::Gladiator, 16},
                                             {ModelId::Hurricane, 16},
                                             {ModelId::Spitfire, 15},
                                             {ModelId::Spitfire, 16},
                                             {ModelId::Spitfire, 17},
                                             {ModelId::Heyford, 16},
                                             {ModelId::Beaufighter, 16},
                                             {ModelId::Hurricane2c, 16},
                                             {ModelId::Spitfire5b, 15},
                                             {ModelId::Spitfire5b, 16},
                                             {ModelId::Spitfire5b, 17}}};
} // namespace

TEST_CASE(
    "Every UK plane wears its red, white and blue bands on the fuselage only, and they show at "
    "every heading") {
    for (const ModelId id : kUkPlanes) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        // Three rings round the rear fuselage, red in front, paint that goes with the tail (owner,
        // 2026-12-04: the British colours on the fuselage only).
        std::vector<Rgb8> rings;
        std::vector<Block> structure;
        for (const Block& b : m) {
            const bool rwb = b.colour == kUkRed || b.colour == kUkWhite || b.colour == kUkBlue;
            if (rwb) {
                CHECK(b.detail);
                CHECK(b.part == Part::Tail);
                rings.push_back(b.colour);
            }
            CHECK_FALSE((on_wing(b) && (rwb || band(b)))); // nothing of them on the wings
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(rings == std::vector<Rgb8>{kUkRed, kUkWhite, kUkBlue});
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Level, at full size (the 1080p medium zoom's art), all three show at every one of the 32
        // headings, but for the few gaps above, where two of them do (owner, 2026-12-04: the
        // rings made 1.2 u long so they show flying up and down the screen too).
        const int cell = kCell * model_cells(id);
        const float mid = static_cast<float>(cell) * 0.5f;
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = render_model(m, Pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f}, cell,
                                          cell, mid, mid);
            std::array<int, 3> seen{};
            for (const auto block : s.block) {
                if (block < 0) {
                    continue;
                }
                const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                seen[0] += c == kUkRed ? 1 : 0;
                seen[1] += c == kUkWhite ? 1 : 0;
                seen[2] += c == kUkBlue ? 1 : 0;
            }
            const int shown = (seen[0] > 0 ? 1 : 0) + (seen[1] > 0 ? 1 : 0) + (seen[2] > 0 ? 1 : 0);
            const bool gap = std::any_of(kRingGaps.begin(), kRingGaps.end(),
                                         [id, h](RingGap g) { return g.id == id && g.step == h; });
            CHECK(shown >= (gap ? 2 : 3));
        }
    }
}

namespace {
// Germany's fighters of 1939-42 (#246, design/planes/<id>.md): each one's camouflage above, its
// underside colour (RLM 65 on the 1940 Bf 109E-3, 76 on the others), and its rudder's hinge; one
// set of RLM colours for all of them (owner, 2026-12-05).
struct GermanPaint {
    ModelId id;
    Rgb8 first; // the starboard wing's inner panel
    Rgb8 second;
    Rgb8 under;
    float hinge;
};
constexpr std::array<GermanPaint, 3> kGermanFighters{
    {{ModelId::Bf109E, {76, 86, 62}, {118, 128, 104}, {146, 172, 196}, -9.27f},
     {ModelId::Bf109F, {72, 80, 76}, {112, 110, 120}, {178, 192, 198}, -9.63f},
     {ModelId::Fw190, {72, 80, 76}, {112, 110, 120}, {178, 192, 198}, -9.62f}}};
// RLM 04, the yellow of Germany's ID marks, the same on every German plane.
constexpr Rgb8 kRlm04{232, 172, 32};
bool yellow(Rgb8 c) {
    return c.r > 200 && c.g > 150 && c.b < 100; // any yellow, to catch one that isn't RLM 04
}
// A coat of the underside colour: a plate a hair thick.
bool coat(const Block& b, Rgb8 under) {
    return b.detail && thickness(b) < 0.1f && b.colour == under;
}
// How far forward and back a block reaches.
std::pair<float, float> along(const Block& b) {
    float back = 100.0f;
    float front = -100.0f;
    for (const Vec3& c : b.corners) {
        back = std::min(back, c.y);
        front = std::max(front, c.y);
    }
    return {back, front};
}
} // namespace

TEST_CASE("Germany's fighters of 1939-42 are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight with the gear up, as their references
    };
    // design/planes/<id>.md: the E-3's and F-4's real span and length; the Fw 190A-3's real span
    // and its traced length, 8.75 m, as its approved drawing.
    for (const Real& real :
         {Real{ModelId::Bf109E, 32.0f + 4.6f / 12.0f, 28.0f + 4.0f / 12.0f, 5.2f},
          Real{ModelId::Bf109F, 32.0f + 6.5f / 12.0f, 29.0f + 4.0f / 12.0f, 5.06f},
          Real{ModelId::Fw190, 34.0f + 5.6f / 12.0f, 28.0f + 8.0f / 12.0f, 5.4f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
        CHECK(model_cells(real.id) == 1); // a fighter's cell holds each
    }
}

TEST_CASE("Germany's fighters of 1939-42: a splinter of two colours above, their underside colour "
          "below") {
    for (const GermanPaint& p : kGermanFighters) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            coats += coat(b, p.under) ? 1 : 0;
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(coats >= 8);
        // The coats, the camouflage's patches and the upper coats of the body are paint, off the
        // damage wireframe.
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight the underside never shows, not even a stray pixel.
        int shown = 0;
        for (int h = 0; h < 32; ++h) {
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            for (const auto block : s.block) {
                shown += block >= 0 && coat(m[static_cast<std::size_t>(block)], p.under) ? 1 : 0;
            }
        }
        CHECK(shown == 0);
        // From above each wing shows the two colours of its splinter; upside down, it's mostly
        // the underside colour.
        const Sprite above = plane(m, 0.0f, 0.0f, 0.0f);
        const Sprite below = plane(m, 0.0f, 0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            for (const auto block : above.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                if (b.part == wing && std::none_of(camo.begin(), camo.end(),
                                                   [&b](Rgb8 c) { return c == b.colour; })) {
                    camo.push_back(b.colour);
                }
            }
            CHECK(camo.size() == 2u);
            for (const Rgb8 c : camo) {
                CHECK((c == p.first || c == p.second));
            }
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    ++drawn;
                    under += m[static_cast<std::size_t>(block)].colour == p.under ? 1 : 0;
                }
            }
            // (Their wings are small for their thickness at the root: from 30 degrees the edges
            // show more than on the Hurricane's or Spitfire's.)
            CHECK(under * 2 > drawn);
        }
    }
}

TEST_CASE("Germany's fighters of 1939-42 wear the yellow ID marks, the whole nose and the rudder "
          "only, and the game's red spinner") {
    for (const GermanPaint& p : kGermanFighters) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        int spinners = 0;
        int nose = 0;
        int rudder = 0;
        for (const Block& b : m) {
            spinners += b.colour == kSpinnerColour ? 1 : 0;
            // The whole nose yellow (owner, 2026-12-05: the Bf 109F-4's and Fw 190A-3's picked from
            // the paint pictures): every engine block but the spinner and the dark exhausts and
            // engine face.
            if (b.part == Part::Engine) {
                CHECK((b.colour == kRlm04 || b.colour == kSpinnerColour ||
                       std::max({b.colour.r, b.colour.g, b.colour.b}) < 60));
            }
            if (!yellow(b.colour)) {
                continue;
            }
            // Never on the wings or the body: the nose (the engine's) or behind the hinge.
            CHECK(b.colour == kRlm04);
            const auto [back, front] = along(b);
            const bool on_nose = b.part == Part::Engine;
            const bool on_rudder = b.part == Part::Tail && front <= p.hinge + 1.0f;
            CHECK((on_nose || on_rudder));
            nose += on_nose ? 1 : 0;
            rudder += on_rudder && back < p.hinge ? 1 : 0;
        }
        CHECK(spinners == 1);
        CHECK(nose > 0);
        CHECK(rudder > 0);
        // From above the yellow nose shows at every heading.
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            CHECK(std::any_of(s.block.begin(), s.block.end(), [&m](auto block) {
                return block >= 0 && m[static_cast<std::size_t>(block)].colour == kRlm04 &&
                       m[static_cast<std::size_t>(block)].part == Part::Engine;
            }));
        }
        // Flying across the screen, both show.
        for (const float heading : {90.0f, 270.0f}) {
            const Sprite s = plane(m, heading, 0.0f, 0.0f);
            int seen_nose = 0;
            int seen_rudder = 0;
            for (const auto block : s.block) {
                if (block < 0 || !yellow(m[static_cast<std::size_t>(block)].colour)) {
                    continue;
                }
                const bool engine = m[static_cast<std::size_t>(block)].part == Part::Engine;
                seen_nose += engine ? 1 : 0;
                seen_rudder += engine ? 0 : 1;
            }
            CHECK(seen_nose > 0);
            CHECK(seen_rudder > 0);
        }
    }
}

TEST_CASE("Hits on Germany's fighters of 1939-42 follow their models, and their radiators and "
          "exhausts aren't engine hits") {
    for (const GermanPaint& p : kGermanFighters) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(p.id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(p.id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        // The engine is all ahead of the cockpit: the Bf 109s' radiators are the wings', the Fw
        // 190's exhaust slots the fuselage's.
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

namespace {
// The redone pre-war German fighters (#184, #186, #188; design/planes/he51b.md, ar65.md,
// bf109b.md), built in the period colours the owner picked (2026-12-08).
constexpr std::array<ModelId, 3> kRedoneGerman{ModelId::He51, ModelId::Ar65, ModelId::Bf109};
constexpr Rgb8 kRlm02Grey{118, 128, 104};
constexpr Rgb8 kRlm70Green{40, 50, 38};
constexpr Rgb8 kRlm71Green{76, 86, 62};
constexpr Rgb8 kRlm65Blue{146, 172, 196};
} // namespace

TEST_CASE("The redone He 51B, Ar 65E and Bf 109B are their real size at 1.3 ft per u, their old "
          "origins kept") {
    struct Real {
        ModelId id;
        float span_m;
        float length_m;
        float height_u; // level, as their references: the biplanes wheels to the top, the Bf 109B
                        // in flight with the gear up
        float nose;     // the spinner's tip, where the old model's mid-length puts it
    };
    constexpr float kMetresPerU = 1.3f * 0.3048f;
    for (const Real& real : {Real{ModelId::He51, 11.0f, 8.4f, 8.62f, 10.5f},
                             Real{ModelId::Ar65, 11.2f, 8.4f, 9.2f, 9.95f},
                             Real{ModelId::Bf109, 9.87f, 8.55f, 5.15f, 10.69f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * kMetresPerU == doctest::Approx(real.span_m).epsilon(0.01));
        CHECK((r.nose - r.tail) * kMetresPerU == doctest::Approx(real.length_m).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
        CHECK(r.nose == doctest::Approx(real.nose).epsilon(0.01));
        CHECK(model_cells(real.id) == 1);
    }
}

TEST_CASE("Hits on the redone He 51B, Ar 65E and Bf 109B follow their models, the engine all ahead "
          "of the cockpit") {
    for (const ModelId id : kRedoneGerman) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));     // the (upper) tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose));
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

TEST_CASE("The redone biplanes: each side's two wings and struts are one part") {
    for (const ModelId id : {ModelId::He51, ModelId::Ar65}) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        int left = 0;
        int right = 0;
        float top = -100.0f;
        float bottom = 100.0f;
        for (const Block& b : m) {
            left += b.part == Part::LeftWing ? 1 : 0;
            right += b.part == Part::RightWing ? 1 : 0;
            if (b.part == Part::LeftWing) {
                for (const Vec3& c : b.corners) {
                    top = std::max(top, c.z);
                    bottom = std::min(bottom, c.z);
                }
            }
        }
        CHECK(left == right);
        CHECK(top - bottom > 4.0f); // an upper and a lower wing
        const auto lw = [](const Block& b) { return b.part == Part::LeftWing; };
        const Sprite broken = render_model(m, Pose{}, kCell, kCell, kOrigin, kOrigin,
                                           kAllParts & ~part_bit(Part::LeftWing));
        CHECK(centre_of(broken, m, lw).count == 0);
    }
}

TEST_CASE("The redone German fighters are built plain in their period colours, with the game's red "
          "spinner and no ID marks") {
    // The He 51B and Ar 65E in RLM 02 (the owner's picks, 2026-12-08): their wings and tail all
    // that colour.
    for (const auto& [id, grey] :
         {std::pair{ModelId::He51, kRlm02Grey}, std::pair{ModelId::Ar65, kRlm02Grey}}) {
        CAPTURE(static_cast<int>(id));
        int spinners = 0;
        for (const Block& b : plane_model(id)) {
            spinners += b.colour == kSpinnerColour ? 1 : 0;
            CHECK_FALSE(yellow(b.colour)); // no ID marks until the owner picks a look
            const bool structure = !b.detail && (b.part == Part::LeftWing ||
                                                 b.part == Part::RightWing || b.part == Part::Tail);
            const bool dark = std::max({b.colour.r, b.colour.g, b.colour.b}) < 60;
            if (structure && !dark) {
                CHECK(b.colour == grey);
            }
        }
        CHECK(spinners == 1);
    }
    // The Bf 109B: RLM 70 and 71 in a splinter above, 65 underneath, never seen from above.
    const auto m = plane_model(ModelId::Bf109);
    int coats = 0;
    for (const Block& b : m) {
        CHECK_FALSE(yellow(b.colour));
        coats += coat(b, kRlm65Blue) ? 1 : 0;
    }
    CHECK(coats >= 6); // under each wing panel (the body's lowest coat is its RLM 65 itself)
    int shown = 0;
    for (int h = 0; h < 32; ++h) {
        const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
        for (const auto block : s.block) {
            shown += block >= 0 && coat(m[static_cast<std::size_t>(block)], kRlm65Blue) ? 1 : 0;
        }
    }
    CHECK(shown == 0);
    const Sprite above = plane(m, 0.0f, 0.0f, 0.0f);
    for (const Part wing : {Part::LeftWing, Part::RightWing}) {
        CAPTURE(static_cast<int>(wing));
        std::vector<Rgb8> camo;
        for (const auto block : above.block) {
            if (block < 0) {
                continue;
            }
            const Block& b = m[static_cast<std::size_t>(block)];
            if (b.part == wing &&
                std::none_of(camo.begin(), camo.end(), [&b](Rgb8 c) { return c == b.colour; })) {
                camo.push_back(b.colour);
            }
        }
        CHECK(camo.size() == 2u);
        for (const Rgb8 c : camo) {
            CHECK((c == kRlm70Green || c == kRlm71Green));
        }
    }
}

namespace {
// Germany's second batch of 1940-42 (#246, design/planes/<id>.md): the Bf 110C twin and the
// Ju 87D, in the German line's one set of paints, the Bf 109E-3's 1940 values, and its yellow
// (owner, 2026-12-05).
constexpr std::array<ModelId, 2> kGermanBatch2{ModelId::Bf110, ModelId::Ju87};
constexpr Rgb8 kGelb{232, 172, 32};       // RLM 04, the ID marks
constexpr Rgb8 kSchwarzgruen{40, 50, 38}; // RLM 70
constexpr Rgb8 kDunkelgruen{76, 86, 62};  // RLM 71
constexpr Rgb8 kGrau02{118, 128, 104};    // RLM 02
constexpr Rgb8 kHellblau{146, 172, 196};  // RLM 65
constexpr Rgb8 kGlassColour{52, 66, 76};
constexpr Rgb8 kLeatherColour{98, 68, 42};
constexpr Rgb8 kDarkColour{44, 44, 42};
// A coat of RLM 65 under a wing or the body: a plate a hair thick.
bool rlm65_coat(const Block& b) {
    return b.detail && thickness(b) < 0.1f && b.colour == kHellblau;
}
// The lowest and highest x, y and z of a block.
struct Box3 {
    Vec3 lo{100.0f, 100.0f, 100.0f};
    Vec3 hi{-100.0f, -100.0f, -100.0f};
};
Box3 extent3(const Block& b) {
    Box3 e;
    for (const Vec3& c : b.corners) {
        e.lo = {std::min(e.lo.x, c.x), std::min(e.lo.y, c.y), std::min(e.lo.z, c.z)};
        e.hi = {std::max(e.hi.x, c.x), std::max(e.hi.y, c.y), std::max(e.hi.z, c.z)};
    }
    return e;
}
} // namespace

TEST_CASE("The Bf 110C and Ju 87D are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight, level, as their reference drawings have it
    };
    // design/planes/<id>.md: the Bf 110C from its gear bays (the gear up) to its fin tops, the
    // Ju 87D from its fixed wheels to its fin top; the Ju 87D's length as traced (36 ft 6 in).
    for (const Real& real :
         {Real{ModelId::Bf110, 53.0f + 3.75f / 12.0f, 39.0f + 8.5f / 12.0f, 5.65f},
          Real{ModelId::Ju87, 45.0f + 3.3f / 12.0f, 36.0f + 6.0f / 12.0f, 10.8f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
}

TEST_CASE("The Bf 110C and Ju 87D take double cells and fit them at every pose and size") {
    for (const ModelId id : kGermanBatch2) {
        CAPTURE(static_cast<int>(id));
        REQUIRE(model_cells(id) == 2); // wider than a fighter's cell holds at the smallest sizes
        for (const int step : {2, 4, 8, 12}) {
            const int cell = 6 * step * model_cells(id);
            const std::vector<Block> m =
                scaled_model(plane_model(id), static_cast<float>(step) / 8.0f);
            const int canvas = cell * 2;
            const int lo = cell / 2;
            const int hi = lo + cell;
            for (int h = 0; h < 32; h += 3) {
                for (int p = -40; p <= 40; p += 40) {
                    for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                        const Sprite s = render_model(
                            m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                            canvas, canvas, static_cast<float>(canvas) * 0.5f,
                            static_cast<float>(canvas) * 0.5f);
                        int outside = 0;
                        for (int y = 0; y < canvas; ++y) {
                            for (int x = 0; x < canvas; ++x) {
                                const bool in = x >= lo && x < hi && y >= lo && y < hi;
                                outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                            }
                        }
                        CAPTURE(step);
                        CAPTURE(h);
                        CAPTURE(p);
                        REQUIRE(outside == 0);
                    }
                }
            }
        }
    }
}

TEST_CASE("The Bf 110C points its nose along its heading by its two red spinners, and its pitch "
          "shows") {
    std::vector<Block> hubs;
    for (const Block& b : plane_model(ModelId::Bf110)) {
        if (b.colour == kSpinnerColour) {
            hubs.push_back(b);
        }
    }
    REQUIRE(hubs.size() == 2u); // one on each engine
    constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
    const auto nose = [&hubs](float heading, float pitch) {
        return centre_of(
            render_model(hubs, Pose{heading, pitch, 0.0f}, kBomberCell, kBomberCell, kMid, kMid),
            hubs, [](const Block&) { return true; });
    };
    CHECK(nose(90.0f, 0.0f).x > kMid + 6.0f);
    CHECK(nose(270.0f, 0.0f).x < kMid - 6.0f);
    CHECK(nose(0.0f, 0.0f).y < kMid - 3.0f);
    CHECK(nose(180.0f, 0.0f).y > kMid + 3.0f);
    CHECK(std::abs(nose(0.0f, 0.0f).x - kMid) < 1.5f); // between the engines
    CHECK(nose(0.0f, 40.0f).y < nose(0.0f, 0.0f).y - 3.0f);
    CHECK(nose(0.0f, -40.0f).y > nose(0.0f, 0.0f).y + 3.0f);
}

TEST_CASE("The Bf 110C's engines are out on its wings, hits follow its model, and its twin fins "
          "show from every heading") {
    const auto m = plane_model(ModelId::Bf110);
    const Reach r = reach_of(m);
    const WingShape& wings = wing_shape(ModelId::Bf110);
    CHECK(wings.span == doctest::Approx(r.span)); // the tips are the widest
    // Its nacelles: hit over them, not along the body (engines_inboard is false).
    CHECK(wings.engine_in > 3.0f);
    CHECK(wings.engine_out < 8.0f);
    const BodyShape& body = body_shape(ModelId::Bf110);
    CHECK(body.engine.empty());
    CHECK(body.nose == doctest::Approx(r.nose)); // the nose tip, ahead of the spinners
    CHECK(body.rear == doctest::Approx(r.tail)); // the tailplane's trailing edge
    REQUIRE_FALSE(body.cockpit.empty());         // the pilot's and the radio operator's canopy
    CHECK(body.nacelle.front > body.nacelle.back);
    // Two engines, the left one Engine and the right one Engine2.
    for (const Block& b : m) {
        if (b.part == Part::Engine || b.part == Part::Engine2) {
            const Box3 e = extent3(b);
            CHECK((b.part == Part::Engine ? e.hi.x < -3.0f : e.lo.x > 3.0f));
        }
    }
    // Every part of the tail shows from every heading, the fins seen from ahead and behind too.
    for (const Block& b : m) {
        if (b.part != Part::Tail || b.detail) {
            continue;
        }
        const std::vector<Block> one{b};
        for (int step = 0; step < 32; ++step) {
            const Sprite s = render_model(one, Pose{static_cast<float>(step) * 11.25f, 0.0f, 0.0f},
                                          kBomberCell, kBomberCell, 48.0f, 48.0f);
            CAPTURE(step);
            CHECK(
                std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
        }
    }
}

TEST_CASE("Hits on the Ju 87D follow its model; its radiators aren't engine hits; its dive brakes "
          "are under its wings") {
    const auto m = plane_model(ModelId::Ju87);
    const Reach r = reach_of(m);
    const WingShape& wings = wing_shape(ModelId::Ju87);
    CHECK(wings.span == doctest::Approx(r.span));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::Ju87);
    CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
    CHECK(body.rear == doctest::Approx(r.tail)); // the rudder
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
    // The engine is all ahead of the cockpit: the radiators under the centre section are the
    // fuselage's.
    for (const Stretch& e : body.engine) {
        for (const Stretch& c : body.cockpit) {
            CHECK(e.back > c.front);
        }
    }
    // A dive brake under each outer wing's leading edge, from x 4.6 to 9.6, fixed, below the wing.
    for (const Part wing : {Part::LeftWing, Part::RightWing}) {
        CAPTURE(static_cast<int>(wing));
        int brakes = 0;
        for (const Block& b : m) {
            const Box3 e = extent3(b);
            if (b.part == wing && std::abs(e.hi.x - e.lo.x - 5.0f) < 0.01f &&
                std::min(std::abs(e.lo.x), std::abs(e.hi.x)) == doctest::Approx(4.6f) &&
                e.lo.y == doctest::Approx(5.7f) && e.hi.y == doctest::Approx(6.3f)) {
                ++brakes;
                CHECK(e.hi.z < -0.4f); // under the wing
            }
        }
        CHECK(brakes == 1);
    }
}

TEST_CASE("The Bf 110C and Ju 87D wear their period colours, Germany's yellow ID marks where they "
          "were painted, and no insignia") {
    for (const ModelId id : kGermanBatch2) {
        CAPTURE(static_cast<int>(id));
        const bool bf110 = id == ModelId::Bf110;
        const auto m = plane_model(id);
        // Two camouflage colours above: the Bf 110C's RLM 71 and 02, the Ju 87D's 70 and 71.
        const std::array<Rgb8, 2> camo = bf110 ? std::array<Rgb8, 2>{kDunkelgruen, kGrau02}
                                               : std::array<Rgb8, 2>{kSchwarzgruen, kDunkelgruen};
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            CAPTURE(b.colour.r);
            CAPTURE(b.colour.g);
            CAPTURE(b.colour.b);
            const bool known = b.colour == camo[0] || b.colour == camo[1] ||
                               b.colour == kHellblau || b.colour == kGelb ||
                               b.colour == kGlassColour || b.colour == kLeatherColour ||
                               b.colour == kDarkColour || b.colour == kSpinnerColour;
            CHECK(known); // nothing else: no insignia
            // The yellow only where the ID marks went (owner, 2026-12-05): the Bf 110C's upper nose
            // ahead of the windscreen and its whole fins and rudders, at the tailplane's tips; the
            // Ju 87D's cowling, all round with its scoop, and its rudder.
            if (b.colour == kGelb) {
                const Box3 e = extent3(b);
                const bool nose = bf110 ? b.part == Part::Fuselage && e.lo.y >= 10.6f - 0.01f &&
                                              e.lo.z >= -0.11f - 0.01f
                                        : b.part == Part::Engine;
                const bool tail = b.part == Part::Tail &&
                                  (bf110 ? std::min(std::abs(e.lo.x), std::abs(e.hi.x)) > 5.3f
                                         : e.hi.y <= -12.3f);
                CHECK((nose || tail));
            }
            coats += rlm65_coat(b) ? 1 : 0;
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        // RLM 65 underneath: plates under the wings and the body, paint, off the damage wireframe.
        CHECK(coats >= 6); // the Bf 110C's body is 65 below its spine, without plates
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight the plates never show, not even as a stray pixel.
        int shown = 0;
        for (int h = 0; h < 32; ++h) {
            const Sprite s = render_model(m, Pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f},
                                          kBomberCell, kBomberCell, 48.0f, 48.0f);
            for (const auto block : s.block) {
                shown += block >= 0 && rlm65_coat(m[static_cast<std::size_t>(block)]) ? 1 : 0;
            }
        }
        CHECK(shown == 0);
        // From above, each wing shows its two camouflage colours in a splinter; upside down,
        // mostly RLM 65.
        const Sprite above = render_model(m, Pose{}, kBomberCell, kBomberCell, 48.0f, 48.0f);
        const Sprite below =
            render_model(m, Pose{0.0f, 0.0f, 180.0f}, kBomberCell, kBomberCell, 48.0f, 48.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> seen;
            for (const auto block : above.block) {
                if (block < 0 || m[static_cast<std::size_t>(block)].part != wing) {
                    continue;
                }
                const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                if (std::none_of(seen.begin(), seen.end(), [c](Rgb8 k) { return k == c; })) {
                    seen.push_back(c);
                }
            }
            CHECK(seen.size() == 2u);
            for (const Rgb8 c : seen) {
                CHECK((c == camo[0] || c == camo[1]));
            }
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    ++drawn;
                    under += m[static_cast<std::size_t>(block)].colour == kHellblau ? 1 : 0;
                }
            }
            CHECK(under * 3 > drawn * 2);
        }
    }
    // Seen from the side: the Bf 110C's yellow upper nose over 65, its yellow fin and rudder, 65
    // high up the rear fuselage's side under a spine of 71, and the decking in 02; the Ju 87D's
    // yellow cowling and under-pan, its rudder, and its fin and body in the splinter.
    const auto side_colour = [](ModelId id, float y, float z) {
        const auto m = plane_model(id);
        const Sprite side = render_ortho(m, OrthoView::Side, 400, 200, 200, 100, 8);
        const int block = side.block_at(200 - static_cast<int>(std::lround(y * 8.0f)),
                                        100 - static_cast<int>(std::lround(z * 8.0f)));
        REQUIRE(block >= 0);
        return m[static_cast<std::size_t>(block)].colour;
    };
    CHECK(side_colour(ModelId::Bf110, 13.0f, 0.4f) == kGelb);
    CHECK(side_colour(ModelId::Bf110, 13.0f, -1.0f) == kHellblau);
    CHECK(side_colour(ModelId::Bf110, -14.3f, 1.5f) == kGelb);
    CHECK(side_colour(ModelId::Bf110, -5.0f, -0.5f) == kHellblau);
    CHECK(side_colour(ModelId::Bf110, -5.0f, 1.1f) == kDunkelgruen);
    CHECK(side_colour(ModelId::Bf110, -13.0f, 0.5f) == kGelb);
    CHECK(side_colour(ModelId::Bf110, -13.4f, 2.4f) == kGelb);
    CHECK(side_colour(ModelId::Bf110, 0.0f, 1.45f) == kGrau02);
    CHECK(side_colour(ModelId::Ju87, 9.0f, 0.5f) == kGelb);
    CHECK(side_colour(ModelId::Ju87, 9.0f, -0.8f) == kGelb);
    CHECK(side_colour(ModelId::Ju87, -13.2f, 3.0f) == kGelb);
    CHECK(side_colour(ModelId::Ju87, -11.0f, 3.5f) == kDunkelgruen);
    CHECK(side_colour(ModelId::Ju87, -4.0f, 0.5f) == kSchwarzgruen);
}

namespace {
// The US fighters of 1940-42 (#246) with their engine in the nose.
constexpr std::array<ModelId, 3> kUsSingles{ModelId::P40, ModelId::P40E, ModelId::Wildcat};
// Their ID bands' white: the UK bands', so the game has one.
constexpr Rgb8 kIdWhite{236, 236, 232};
// The colours each wears above and underneath (design/planes/<id>.md): one olive drab and one
// neutral grey for every Army plane (owner, 2026-12-05), the Navy's Blue Gray and Light Gray.
struct UsPaint {
    ModelId id;
    Rgb8 top;
    Rgb8 under;
};
constexpr Rgb8 kOliveDrab{81, 76, 64};
constexpr Rgb8 kNeutralGrey{112, 120, 127};
constexpr std::array<UsPaint, 4> kUsPaint{{{ModelId::P40, kOliveDrab, kNeutralGrey},
                                           {ModelId::P40E, kOliveDrab, kNeutralGrey},
                                           {ModelId::Wildcat, {99, 125, 139}, {176, 174, 170}},
                                           {ModelId::P38, kOliveDrab, kNeutralGrey}}};
} // namespace

TEST_CASE("The US fighters of 1940-42 are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight with the gear up, belly to fin top, as their references
    };
    // design/planes/<id>.md
    for (const Real& real : {Real{ModelId::P40, 37.0f + 3.5f / 12.0f, 31.0f + 8.5f / 12.0f, 6.2f},
                             Real{ModelId::P40E, 37.0f + 3.5f / 12.0f, 31.0f + 8.5f / 12.0f, 6.58f},
                             Real{ModelId::Wildcat, 38.0f, 28.0f + 7.6f / 12.0f, 7.17f},
                             Real{ModelId::P38, 52.0f, 37.0f + 10.0f / 12.0f, 6.68f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
}

TEST_CASE("The US fighters of 1940-42 wear their period colours and white ID bands round the nose "
          "and across the tail, never on the wings") {
    for (const UsPaint& p : kUsPaint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        // The bands are paint (off the damage wireframe) on the nose and the tail: across the fin
        // (both of the P-38F's) and over the tailplane's top and underside (each half's, or the
        // P-38F's one across its middle).
        int nose = 0;
        int tail = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            if (b.colour == kIdWhite) {
                CHECK(b.detail);
                CHECK_FALSE(on_wing(b));
                nose += b.part == Part::Engine || b.part == Part::Fuselage ? 1 : 0;
                tail += b.part == Part::Tail ? 1 : 0;
            }
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(nose >= 1);
        CHECK(tail >= 4);
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        const int cell = kCell * model_cells(p.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const auto at = [&](float heading, float bank) {
            return render_model(m, Pose{heading, 0.0f, bank}, cell, cell, mid, mid);
        };
        // The underside's coats never show from above in level flight, not even a stray pixel; the
        // white shows at every heading.
        int coats = 0;
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = at(static_cast<float>(h) * 11.25f, 0.0f);
            int white = 0;
            for (const auto block : s.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                coats += b.detail && thickness(b) < 0.1f && b.colour == p.under ? 1 : 0;
                white += b.colour == kIdWhite ? 1 : 0;
            }
            CHECK(white > 0);
        }
        CHECK(coats == 0);
        // From above each wing is the top colour; upside down, mostly the under colour.
        const Sprite above = at(0.0f, 0.0f);
        const Sprite below = at(0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            for (const auto block : above.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    CHECK(m[static_cast<std::size_t>(block)].colour == p.top);
                }
            }
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    ++drawn;
                    under += m[static_cast<std::size_t>(block)].colour == p.under ? 1 : 0;
                }
            }
            CHECK(under * 3 > drawn * 2);
        }
    }
}

TEST_CASE("The US fighters' fin and tailplane ID bands are 1.2 u wide, as the UK's rings") {
    // Owner, 2026-12-05: one width for every US plane's tail bands; the nose bands as built.
    constexpr float kBand = 1.2f;
    for (const UsPaint& p : kUsPaint) {
        CAPTURE(static_cast<int>(p.id));
        // The fin bands (profiles, one or two pieces a fin) from their lowest to their highest
        // point; the tailplane's (plates over and under it) across, a side at a time, or across
        // the P-38F's middle.
        float fin_lo = 100.0f;
        float fin_hi = -100.0f;
        std::array<float, 3> lo{100.0f, 100.0f, 100.0f}; // left, middle, right
        std::array<float, 3> hi{-100.0f, -100.0f, -100.0f};
        int fins = 0;
        int plates = 0;
        for (const Block& b : plane_model(p.id)) {
            if (b.colour != kIdWhite || b.part != Part::Tail) {
                continue;
            }
            const Reach r = reach_of({b});
            float x_lo = 100.0f;
            float x_hi = -100.0f;
            for (const Vec3& c : b.corners) {
                x_lo = std::min(x_lo, c.x);
                x_hi = std::max(x_hi, c.x);
            }
            if (thickness(b) >= 0.1f) {
                ++fins;
                fin_lo = std::min(fin_lo, r.bottom);
                fin_hi = std::max(fin_hi, r.top);
                continue;
            }
            ++plates;
            const std::size_t at = x_hi < 0.0f ? 0u : x_lo > 0.0f ? 2u : 1u;
            lo[at] = std::min(lo[at], at == 0u ? -x_hi : x_lo);
            hi[at] = std::max(hi[at], at == 0u ? -x_lo : x_hi);
        }
        REQUIRE(fins > 0);
        REQUIRE(plates > 0);
        CHECK(fin_hi - fin_lo == doctest::Approx(kBand).epsilon(0.01));
        for (std::size_t at = 0; at < 3; ++at) {
            CAPTURE(at);
            if (hi[at] > lo[at]) {
                CHECK(hi[at] - lo[at] == doctest::Approx(kBand).epsilon(0.01));
            }
        }
        // The middle band only on the P-38F; a band on each side of the others'.
        CHECK((hi[1] > lo[1]) == (p.id == ModelId::P38));
        CHECK((hi[0] > lo[0]) == (p.id != ModelId::P38));
        CHECK((hi[2] > lo[2]) == (p.id != ModelId::P38));
    }
}

TEST_CASE("Hits on the US fighters of 1940-42 follow their models, their engine all ahead of the "
          "cockpit") {
    for (const ModelId id : kUsSingles) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

TEST_CASE(
    "The P-38F points its nose along its heading by its two red spinners, and fits its double "
    "cell at every pose and size") {
    const auto m = plane_model(ModelId::P38);
    REQUIRE(model_cells(ModelId::P38) == 2); // 40 u across
    std::vector<Block> spinners;
    for (const Block& b : m) {
        if (b.colour == kSpinnerColour) {
            spinners.push_back(b);
        }
    }
    REQUIRE(spinners.size() == 2u); // one on each boom
    constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
    const auto nose = [&spinners](float heading, float pitch) {
        return centre_of(render_model(spinners, Pose{heading, pitch, 0.0f}, kBomberCell,
                                      kBomberCell, kMid, kMid),
                         spinners, [](const Block&) { return true; });
    };
    CHECK(nose(90.0f, 0.0f).x > kMid + 6.0f);
    CHECK(nose(270.0f, 0.0f).x < kMid - 6.0f);
    CHECK(nose(0.0f, 0.0f).y < kMid - 3.0f);
    CHECK(nose(180.0f, 0.0f).y > kMid + 3.0f);
    CHECK(std::abs(nose(0.0f, 0.0f).x - kMid) < 1.5f); // between the booms
    CHECK(nose(0.0f, 40.0f).y < nose(0.0f, 0.0f).y - 3.0f);
    CHECK(nose(0.0f, -40.0f).y > nose(0.0f, 0.0f).y + 3.0f);
    for (const float heading : {0.0f, 180.0f}) {
        const Sprite s =
            render_model(spinners, Pose{heading, 0.0f, 0.0f}, kBomberCell, kBomberCell, kMid, kMid);
        CHECK(std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
    }
    // Its double cell at every size step, nothing outside it.
    for (const int step : {2, 4, 8, 12}) {
        const int cell = 6 * step * model_cells(ModelId::P38);
        const std::vector<Block> scaled = scaled_model(m, static_cast<float>(step) / 8.0f);
        const int canvas = cell * 2;
        const int lo = cell / 2;
        const int hi = lo + cell;
        for (int h = 0; h < 32; h += 3) {
            for (int p = -40; p <= 40; p += 40) {
                for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                    const Sprite s = render_model(
                        scaled, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                        canvas, canvas, static_cast<float>(canvas) * 0.5f,
                        static_cast<float>(canvas) * 0.5f);
                    int outside = 0;
                    for (int y = 0; y < canvas; ++y) {
                        for (int x = 0; x < canvas; ++x) {
                            const bool in = x >= lo && x < hi && y >= lo && y < hi;
                            outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                        }
                    }
                    CAPTURE(step);
                    CAPTURE(h);
                    CAPTURE(p);
                    REQUIRE(outside == 0);
                }
            }
        }
    }
    // Every part of the tail shows from every heading.
    for (std::size_t i = 0; i < m.size(); ++i) {
        const Block& b = m[i];
        if (b.part != Part::Tail || b.detail) {
            continue;
        }
        CAPTURE(i);
        const std::vector<Block> one{b};
        for (int step = 0; step < 32; ++step) {
            CAPTURE(step);
            const Sprite s = render_model(one, Pose{static_cast<float>(step) * 11.25f, 0.0f, 0.0f},
                                          kBomberCell, kBomberCell, kMid, kMid);
            CHECK(
                std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
        }
    }
}

TEST_CASE("Hits on the P-38F follow its model: its engines are in the booms, hit over them, not "
          "along the gondola") {
    const auto m = plane_model(ModelId::P38);
    const Reach r = reach_of(m);
    const WingShape& wings = wing_shape(ModelId::P38);
    CHECK(wings.span == doctest::Approx(r.span)); // the tips are the widest
    // The booms: 6.15 u out, as the twins' engines on the wings.
    CHECK(wings.engine_in > 3.0f);
    CHECK(wings.engine_out < 9.0f);
    CHECK((wings.engine_in + wings.engine_out) * 0.5f == doctest::Approx(6.15f).epsilon(0.01));
    const BodyShape& body = body_shape(ModelId::P38);
    CHECK(body.engine.empty());
    CHECK(body.nose == doctest::Approx(r.nose)); // the gondola's nose
    REQUIRE_FALSE(body.cockpit.empty());
    // The booms' engine stretch: from the spinners to the wing's trailing edge.
    CHECK(body.nacelle.front == doctest::Approx(11.83f));
    CHECK(body.nacelle.back == doctest::Approx(-0.58f));
}

namespace {
// The UK's fighters of 1940-42 (#246): the twin Beaufighter IF, and the Hurricane IIc and
// Spitfire Vb in the day fighters' scheme of 1941 (design/planes/<id>.md).
constexpr Rgb8 kMediumSeaGrey{142, 155, 156};
constexpr Rgb8 kGunMetal{44, 44, 42};
// One Ocean Grey for both, the Spitfire Vb research's bluer one (owner, 2026-12-05).
constexpr Rgb8 kOceanGrey{97, 106, 110};
struct DayFighter {
    ModelId id;
};
constexpr std::array<DayFighter, 2> kDayFighters{{{ModelId::Hurricane2c}, {ModelId::Spitfire5b}}};

// A coat of `colour` under a wing or the fuselage: a plate a hair thick.
bool coat_of(const Block& b, Rgb8 colour) {
    return b.detail && thickness(b) < 0.1f && b.colour == colour;
}
} // namespace

TEST_CASE("The Beaufighter I, Hurricane IIc and Spitfire Vb are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // level with the gear up, as their reference drawings have it
    };
    // design/planes/<id>.md: the Beaufighter from its nacelles' bottoms to its fin top, the
    // Hurricane IIc and Spitfire Vb from their radiators to their fin tops; the IIc 0.42 u longer
    // than the Mk I, all of it in its nose.
    for (const Real& real :
         {Real{ModelId::Beaufighter, 57.0f + 10.0f / 12.0f, 41.0f + 4.0f / 12.0f, 8.5f},
          Real{ModelId::Hurricane2c, 40.0f, 31.0f + 10.5f / 12.0f, 6.6f},
          Real{ModelId::Spitfire5b, 36.0f + 10.0f / 12.0f, 29.0f + 11.0f / 12.0f, 6.3f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
    CHECK(reach_of(plane_model(ModelId::Hurricane2c)).nose -
              reach_of(plane_model(ModelId::Hurricane)).nose ==
          doctest::Approx(0.42f));
    CHECK(model_cells(ModelId::Beaufighter) == 2);
    CHECK(model_cells(ModelId::Hurricane2c) == 2); // as wide as the Mk I
    CHECK(model_cells(ModelId::Spitfire5b) == 1);
}

TEST_CASE("The Spitfire I's and Vb's wing sits 0.6 u lower than the Mk I's drawing put it, its "
          "root's underside at the fuselage's bottom") {
    for (const ModelId id : {ModelId::Spitfire, ModelId::Spitfire5b}) {
        CAPTURE(static_cast<int>(id));
        // The wing panels' lowest and highest points: the root's underside at z -1.63, by the
        // cockpit bay's bottom (-1.69), and the tips' tops at 0.39 (the drawing's -1.03 and 0.99).
        float bottom = 100.0f;
        float top = -100.0f;
        float span = 0.0f;
        for (const Block& b : plane_model(id)) {
            if (!on_wing(b) || b.detail || b.colour == kGunMetal) {
                continue;
            }
            for (const Vec3& c : b.corners) {
                bottom = std::min(bottom, c.z);
                top = std::max(top, c.z);
                span = std::max(span, std::abs(c.x));
            }
        }
        CHECK(bottom == doctest::Approx(-1.63f));
        CHECK(top == doctest::Approx(0.39f));
        CHECK(span == doctest::Approx(14.15f));
        // Only the height moved: the hit zones and the damage diagram, both from above, keep the
        // drawing's plan.
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(14.15f));
        CHECK(wings.back == doctest::Approx(0.55f));
    }
    CHECK(wing_shape(ModelId::Spitfire).front == doctest::Approx(6.85f));
}

TEST_CASE("The Hurricane IIc and Spitfire Vb: Ocean Grey and Dark Green above, Medium Sea Grey "
          "underneath, and gun-metal cannon ahead of the wing") {
    for (const DayFighter& df : kDayFighters) {
        CAPTURE(static_cast<int>(df.id));
        const auto m = plane_model(df.id);
        // The coats under the wings and the belly, Medium Sea Grey; nothing of the 1940 scheme.
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            coats += coat_of(b, kMediumSeaGrey) ? 1 : 0;
            CHECK(b.colour != kSky);
            CHECK(b.colour != kDarkEarth);
            CHECK(b.colour != Rgb8{109, 113, 105}); // the IIc research's greener Ocean Grey
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(coats >= 8);
        // They, the camouflage's patches and the bands are paint, off the damage wireframe.
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight they never show, not even as a stray pixel at an edge.
        int shown = 0;
        for (int h = 0; h < 32; ++h) {
            const int cell = kCell * model_cells(df.id);
            const float mid = static_cast<float>(cell) * 0.5f;
            const Sprite s = render_model(m, Pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f}, cell,
                                          cell, mid, mid);
            for (const auto block : s.block) {
                shown += block >= 0 && coat_of(m[static_cast<std::size_t>(block)], kMediumSeaGrey)
                             ? 1
                             : 0;
            }
        }
        CHECK(shown == 0);
        // From above, each wing shows the two upper colours (besides its gun metal and maybe a
        // glimpse of the Spitfire's radiator behind it); upside down, mostly Medium Sea Grey.
        const int cell = kCell * model_cells(df.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const Sprite above = render_model(m, Pose{}, cell, cell, mid, mid);
        const Sprite below = render_model(m, Pose{0.0f, 0.0f, 180.0f}, cell, cell, mid, mid);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            for (const auto block : above.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                if (b.part == wing && b.colour != kMediumSeaGrey && b.colour != kGunMetal &&
                    std::none_of(camo.begin(), camo.end(),
                                 [&b](Rgb8 c) { return c == b.colour; })) {
                    camo.push_back(b.colour);
                }
            }
            CHECK(camo.size() == 2u);
            for (const Rgb8 c : camo) {
                CHECK((c == kOceanGrey || c == kDarkGreen));
            }
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    ++drawn;
                    under += m[static_cast<std::size_t>(block)].colour == kMediumSeaGrey ? 1 : 0;
                }
            }
            CHECK(under * 3 > drawn * 2);
        }
        // The cannon: gun metal, the wings' (they go with them), standing ahead of the leading
        // edge (the IIc's 2.3-2.6 u, the Vb's 1.95 u), and they show from above.
        float edge = -100.0f;
        float muzzle = -100.0f;
        int barrels = 0;
        for (const Block& b : m) {
            for (const Vec3& c : b.corners) {
                if (on_wing(b) && !b.detail && b.colour != kGunMetal) {
                    edge = std::max(edge, c.y);
                }
                if (b.colour == kGunMetal && std::abs(c.x) > 3.0f && c.z > -2.0f) {
                    CHECK(on_wing(b));
                    muzzle = std::max(muzzle, c.y);
                }
            }
            barrels += on_wing(b) && !b.detail && b.colour == kGunMetal ? 1 : 0;
        }
        CHECK(barrels == (df.id == ModelId::Hurricane2c ? 8 : 4)); // a fairing or sleeve each too
        CHECK(muzzle - edge > 1.7f);
        CHECK(std::any_of(above.block.begin(), above.block.end(), [&m](auto block) {
            return block >= 0 && m[static_cast<std::size_t>(block)].colour == kGunMetal &&
                   on_wing(m[static_cast<std::size_t>(block)]);
        }));
    }
}

TEST_CASE("Hits on the Hurricane IIc and Spitfire Vb follow their models, and their radiators "
          "aren't engine hits") {
    for (const DayFighter& df : kDayFighters) {
        CAPTURE(static_cast<int>(df.id));
        const auto m = plane_model(df.id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(df.id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(df.id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

TEST_CASE("The Beaufighter points its nose along its heading by its two red spinners, and fits "
          "its double cell at every pose and size") {
    const auto m = plane_model(ModelId::Beaufighter);
    std::vector<Block> spinners;
    for (const Block& b : m) {
        if (b.colour == kSpinnerColour) {
            spinners.push_back(b);
        }
    }
    REQUIRE(spinners.size() == 2u); // one on each engine, the left one Engine, the right Engine2
    CHECK(spinners[0].part != spinners[1].part);
    constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
    const auto nose = [&spinners](float heading, float pitch) {
        return centre_of(render_model(spinners, Pose{heading, pitch, 0.0f}, kBomberCell,
                                      kBomberCell, kMid, kMid),
                         spinners, [](const Block&) { return true; });
    };
    CHECK(nose(90.0f, 0.0f).x > kMid + 6.0f);
    CHECK(nose(270.0f, 0.0f).x < kMid - 6.0f);
    CHECK(nose(0.0f, 0.0f).y < kMid - 3.0f);
    CHECK(nose(180.0f, 0.0f).y > kMid + 3.0f);
    CHECK(std::abs(nose(0.0f, 0.0f).x - kMid) < 1.5f); // between the engines
    CHECK(nose(0.0f, 40.0f).y < nose(0.0f, 0.0f).y - 3.0f);
    CHECK(nose(0.0f, -40.0f).y > nose(0.0f, 0.0f).y + 3.0f);
    // Its double cell, at every size from a quarter to 1.5 times.
    for (const int step : {2, 4, 8, 12}) {
        const int cell = 6 * step * model_cells(ModelId::Beaufighter);
        const std::vector<Block> scaled = scaled_model(m, static_cast<float>(step) / 8.0f);
        const int canvas = cell * 2;
        const int lo = cell / 2;
        const int hi = lo + cell;
        for (int h = 0; h < 32; h += 3) {
            for (int p = -40; p <= 40; p += 40) {
                for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                    const Sprite s = render_model(
                        scaled, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                        canvas, canvas, static_cast<float>(canvas) * 0.5f,
                        static_cast<float>(canvas) * 0.5f);
                    int outside = 0;
                    for (int y = 0; y < canvas; ++y) {
                        for (int x = 0; x < canvas; ++x) {
                            const bool in = x >= lo && x < hi && y >= lo && y < hi;
                            outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                        }
                    }
                    CAPTURE(step);
                    CAPTURE(h);
                    CAPTURE(p);
                    REQUIRE(outside == 0);
                }
            }
        }
    }
}

TEST_CASE("The Beaufighter's engines are out on its wings, its observer's cupola isn't the pilot, "
          "and hits follow its model") {
    const auto m = plane_model(ModelId::Beaufighter);
    const Reach r = reach_of(m);
    const WingShape& wings = wing_shape(ModelId::Beaufighter);
    CHECK(wings.span == doctest::Approx(r.span)); // the tips are the widest
    // Its nacelles: hit over them, not along the body; 13.7 u apart.
    CHECK(wings.engine_in == doctest::Approx(5.13f).epsilon(0.01));
    CHECK(wings.engine_out == doctest::Approx(8.66f).epsilon(0.01));
    for (const Block& b : m) {
        if (b.part == Part::Engine || b.part == Part::Engine2) {
            for (const Vec3& c : b.corners) {
                CHECK((b.part == Part::Engine ? c.x < 0.0f : c.x > 0.0f)); // left, right
            }
        }
    }
    const BodyShape& body = body_shape(ModelId::Beaufighter);
    CHECK(body.engine.empty());
    // The round nose cap, about level with the cowlings' fronts (the spinners are on the wings).
    CHECK(body.nose == doctest::Approx(14.2f));
    CHECK(body.rear == doctest::Approx(r.tail));
    CHECK(body.nacelle.front > body.nacelle.back);
    // The pilot under his canopy; the cupola aft (y -1.49 to 1.05) is glass but the fuselage's.
    REQUIRE_FALSE(body.cockpit.empty());
    for (const Stretch& c : body.cockpit) {
        CHECK(c.back > 1.05f);
    }
    // Every part of the tail shows from every heading.
    for (const Block& b : m) {
        if (b.part != Part::Tail || b.detail) {
            continue;
        }
        const std::vector<Block> one{b};
        for (int step = 0; step < 32; ++step) {
            const Sprite s = render_model(one, Pose{static_cast<float>(step) * 11.25f, 0.0f, 0.0f},
                                          kBomberCell, kBomberCell, 48.0f, 48.0f);
            CHECK(
                std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
        }
    }
}

TEST_CASE("The Beaufighter: Dark Earth and Dark Green above, Sky underneath, with the UK's bands") {
    const auto m = plane_model(ModelId::Beaufighter);
    int coats = 0;
    std::vector<Block> structure;
    for (const Block& b : m) {
        // The camouflage, Sky, the glass, the engine faces, the spinners and the bands.
        const bool known = b.colour == kDarkEarth || b.colour == kDarkGreen || b.colour == kSky ||
                           b.colour == kGlassColour || b.colour == kGunMetal ||
                           b.colour == kSpinnerColour || band(b);
        CHECK(known);
        coats += coat_of(b, kSky) ? 1 : 0;
        if (!b.detail) {
            structure.push_back(b);
        }
    }
    CHECK(coats >= 12); // the wings', the fuselage's, the nacelles' and cowlings'
    CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
    // Seen from above in level flight the Sky never shows; from above each wing shows the two
    // colours, upside down mostly Sky.
    int shown = 0;
    for (int h = 0; h < 32; ++h) {
        const Sprite s = render_model(m, Pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f},
                                      kBomberCell, kBomberCell, 48.0f, 48.0f);
        for (const auto block : s.block) {
            shown += block >= 0 && coat_of(m[static_cast<std::size_t>(block)], kSky) ? 1 : 0;
        }
    }
    CHECK(shown == 0);
    const Sprite above = render_model(m, Pose{}, kBomberCell, kBomberCell, 48.0f, 48.0f);
    const Sprite below =
        render_model(m, Pose{0.0f, 0.0f, 180.0f}, kBomberCell, kBomberCell, 48.0f, 48.0f);
    for (const Part wing : {Part::LeftWing, Part::RightWing}) {
        CAPTURE(static_cast<int>(wing));
        std::vector<Rgb8> camo;
        for (const auto block : above.block) {
            const Block* b = block >= 0 ? &m[static_cast<std::size_t>(block)] : nullptr;
            if (b != nullptr && b->part == wing &&
                std::none_of(camo.begin(), camo.end(), [b](Rgb8 k) { return k == b->colour; })) {
                camo.push_back(b->colour);
            }
        }
        CHECK(camo.size() == 2u);
        for (const Rgb8 c : camo) {
            CHECK((c == kDarkEarth || c == kDarkGreen));
        }
        int drawn = 0;
        int under = 0;
        for (const auto block : below.block) {
            if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                ++drawn;
                under += m[static_cast<std::size_t>(block)].colour == kSky ? 1 : 0;
            }
        }
        CHECK(under * 3 > drawn * 2);
    }
}

namespace {
// The US fighters of 1943-45, the first batch (#247, design/planes/<id>.md): the P-47D and P-51B in
// the Army's olive drab over neutral grey, the F6F-3 in the Navy's 1943 tri-colour, Sea Blue on
// top, Intermediate Blue on the sides and Insignia White underneath. Their marks, picked from the
// paint pictures (owner, 2026-12-07): the P-47D the white ID bands and the invasion stripes, the
// F6F-3 the white ID bands, the P-51B the ETO's white bands of early 1944.
constexpr Rgb8 kSeaBlue{58, 64, 72};
constexpr Rgb8 kIntermediateBlue{100, 112, 129};
constexpr Rgb8 kInsigniaWhite{236, 232, 224};
constexpr Rgb8 kUsStripeBlack{34, 34, 32};
constexpr std::array<UsPaint, 3> kUs43Paint{{{ModelId::P47, kOliveDrab, kNeutralGrey},
                                             {ModelId::Hellcat, kSeaBlue, kInsigniaWhite},
                                             {ModelId::P51B, kOliveDrab, kNeutralGrey}}};
// A mark's colour: the ID white or the invasion stripes' black.
bool mark(Rgb8 c) {
    return c == kIdWhite || c == kUsStripeBlack;
}
// A fin band: a profile, its two sides at opposite x (a ring round the body is a taper, its two
// ends at the same x).
bool fin_profile(const Block& b) {
    return b.corners[0].x < 0.0f && b.corners[4].x > 0.0f;
}
} // namespace

TEST_CASE("The P-47D, F6F-3 and P-51B are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight with the gear up, belly (or scoop) to fin top
    };
    // design/planes/<id>.md: the P-47D the manual's 40 ft 9 5/16 in by 36 ft 1 3/16 in; the F6F-3
    // its 42 ft 10 in by the traced 33 ft 6 in, wings spread; the P-51B the NAA drawing's.
    for (const Real& real :
         {Real{ModelId::P47, 40.0f + 9.3125f / 12.0f, 36.0f + 1.1875f / 12.0f, 8.1f},
          Real{ModelId::Hellcat, 42.0f + 10.0f / 12.0f, 33.5f, 6.47f},
          Real{ModelId::P51B, 37.0f + 0.31f / 12.0f, 32.0f + 2.97f / 12.0f, 7.12f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
    // The two big ones' wingtips reach 16.5 u from the middle, past a fighter's cell.
    CHECK(model_cells(ModelId::P47) == 2);
    CHECK(model_cells(ModelId::Hellcat) == 2);
    CHECK(model_cells(ModelId::P51B) == 1);
}

TEST_CASE("The P-47D, F6F-3 and P-51B wear their period colours and the marks the owner picked") {
    for (const UsPaint& p : kUs43Paint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        // The marks are paint (off the damage wireframe): on the nose, across the tail, and on the
        // wings only the P-47D's stripes and the P-51B's ETO bands; black only in the stripes.
        int nose = 0;
        int tail = 0;
        int wings = 0;
        int black = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            if (mark(b.colour)) {
                CHECK(b.detail);
                nose += b.part == Part::Engine ? 1 : 0;
                tail += b.part == Part::Tail ? 1 : 0;
                wings += on_wing(b) ? 1 : 0;
                black += b.colour == kUsStripeBlack ? 1 : 0;
            }
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(nose >= 1);
        CHECK(tail >= 5); // the fin band, and each tailplane band over and under
        CHECK((wings > 0) == (p.id != ModelId::Hellcat));
        CHECK((black > 0) == (p.id == ModelId::P47));
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        const int cell = kCell * model_cells(p.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const auto at = [&](float heading, float bank) {
            return render_model(m, Pose{heading, 0.0f, bank}, cell, cell, mid, mid);
        };
        // The underside's coats never show from above in level flight, not even a stray pixel; the
        // white shows at every heading.
        int coats = 0;
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = at(static_cast<float>(h) * 11.25f, 0.0f);
            int white = 0;
            for (const auto block : s.block) {
                if (block >= 0) {
                    const Block& b = m[static_cast<std::size_t>(block)];
                    coats += b.detail && thickness(b) < 0.1f && b.colour == p.under ? 1 : 0;
                    white += b.colour == kIdWhite ? 1 : 0;
                }
            }
            CHECK(white > 0);
        }
        CHECK(coats == 0);
        // From above each wing is the top colour (but the P-47D's gun barrels and the marks);
        // upside down, mostly the under colour or the marks round the wing.
        const Sprite above = at(0.0f, 0.0f);
        const Sprite below = at(0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            int top = 0;
            for (const auto block : above.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    CHECK((c == p.top || c == kGunMetal || mark(c)));
                    top += c == p.top ? 1 : 0;
                }
            }
            CHECK(top > 0);
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    ++drawn;
                    under += c == p.under || mark(c) ? 1 : 0;
                }
            }
            CHECK(under * 3 > drawn * 2);
        }
    }
    // The Hellcat's sides are Intermediate Blue, between the Sea Blue top and the white belly; its
    // fin too.
    const auto hellcat = plane_model(ModelId::Hellcat);
    const auto has = [&hellcat](Rgb8 c, Part part) {
        return std::any_of(hellcat.begin(), hellcat.end(),
                           [c, part](const Block& b) { return b.colour == c && b.part == part; });
    };
    CHECK(has(kSeaBlue, Part::Fuselage));
    CHECK(has(kIntermediateBlue, Part::Fuselage));
    CHECK(has(kInsigniaWhite, Part::Fuselage));
    CHECK(has(kIntermediateBlue, Part::Tail));
}

TEST_CASE("The P-47D's and F6F-3's tail bands are 1.2 u wide, the P-51B's ETO bands their real "
          "width, and the P-47D's invasion stripes 18 in each") {
    struct Widths {
        ModelId id;
        float fin;       // the fin band, bottom to top
        float tailplane; // each tailplane band, across
        float wing;      // the marks round each wing, from the innermost to the outermost
    };
    // design/planes/<id>.md: 1.2 u for the game's US bands (owner, 2026-12-05); the ETO's 12 in fin
    // band and 15 in tailplane and wing bands; five 18 in stripes from x 2.30 out.
    for (const Widths& w : {Widths{ModelId::P47, 1.2f, 1.2f, 5.0f * 1.154f},
                            Widths{ModelId::Hellcat, 1.2f, 1.2f, 0.0f},
                            Widths{ModelId::P51B, 12.0f / 15.6f, 15.0f / 15.6f, 15.0f / 15.6f}}) {
        CAPTURE(static_cast<int>(w.id));
        float fin_lo = 100.0f;
        float fin_hi = -100.0f;
        std::array<float, 2> tail_lo{100.0f, 100.0f}; // left, right: out from the middle
        std::array<float, 2> tail_hi{-100.0f, -100.0f};
        std::array<float, 2> wing_lo{100.0f, 100.0f};
        std::array<float, 2> wing_hi{-100.0f, -100.0f};
        for (const Block& b : plane_model(w.id)) {
            if (!mark(b.colour)) {
                continue;
            }
            const Reach r = reach_of({b});
            if (b.part == Part::Tail && fin_profile(b)) {
                fin_lo = std::min(fin_lo, r.bottom);
                fin_hi = std::max(fin_hi, r.top);
                continue;
            }
            const bool tailplane = b.part == Part::Tail && thickness(b) < 0.1f;
            if (!tailplane && !on_wing(b)) {
                continue;
            }
            float x_lo = 100.0f;
            float x_hi = -100.0f;
            for (const Vec3& c : b.corners) {
                x_lo = std::min(x_lo, std::abs(c.x));
                x_hi = std::max(x_hi, std::abs(c.x));
            }
            const std::size_t at = b.corners[0].x < 0.0f ? 0u : 1u;
            auto& lo = tailplane ? tail_lo : wing_lo;
            auto& hi = tailplane ? tail_hi : wing_hi;
            lo[at] = std::min(lo[at], x_lo);
            hi[at] = std::max(hi[at], x_hi);
        }
        CHECK(fin_hi - fin_lo == doctest::Approx(w.fin).epsilon(0.01));
        for (std::size_t at = 0; at < 2; ++at) {
            CAPTURE(at);
            CHECK(tail_hi[at] - tail_lo[at] == doctest::Approx(w.tailplane).epsilon(0.01));
            if (w.wing > 0.0f) {
                CHECK(wing_hi[at] - wing_lo[at] == doctest::Approx(w.wing).epsilon(0.01));
            } else {
                CHECK(wing_hi[at] < wing_lo[at]); // none
            }
        }
    }
}

TEST_CASE("Hits on the P-47D, F6F-3 and P-51B follow their models, their engine all ahead of the "
          "cockpit") {
    for (const UsPaint& p : kUs43Paint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(p.id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(p.id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

TEST_CASE("The P-51B's whole radiator scoop counts as fuselage, as the P-51D's (owner, #247)") {
    // The scoop hangs under the belly: every block wholly below z -1.25 and within the scoop's
    // length, its lip, scoop and rear to the exit flap.
    int scoop = 0;
    for (const Block& b : plane_model(ModelId::P51B)) {
        float top = -100.0f;
        float front = -100.0f;
        float back = 100.0f;
        for (const Vec3& c : b.corners) {
            top = std::max(top, c.z);
            front = std::max(front, c.y);
            back = std::min(back, c.y);
        }
        if (top < -1.25f && back >= -4.81f && front <= 2.51f) {
            ++scoop;
            CHECK(b.part == Part::Fuselage);
        }
    }
    CHECK(scoop >= 3);
}

namespace {
// The second batch (#247, design/planes/<id>.md), as the owner picked them from the paint pictures
// (2026-12-07): the F4U-1D in Glossy Sea Blue overall with no marks, the P-51D in natural
// metal with an olive drab anti-glare panel and the invasion stripes of June 1944.
constexpr Rgb8 kGlossySeaBlue{30, 42, 62};
constexpr Rgb8 kNaturalMetal{182, 186, 192};
constexpr std::array<UsPaint, 2> kUs44Paint{{{ModelId::Corsair, kGlossySeaBlue, kGlossySeaBlue},
                                             {ModelId::P51D, kNaturalMetal, kNaturalMetal}}};
} // namespace

TEST_CASE("The F4U-1D and P-51D are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight with the gear up: the crank's underside, or the scoop, to the
                        // fin top
    };
    // design/planes/<id>.md: Vought's figures for the F4U-1D, wings spread; the NAA drawing's.
    for (const Real& real :
         {Real{ModelId::Corsair, 40.0f + 11.73f / 12.0f, 33.0f + 4.13f / 12.0f, 8.49f},
          Real{ModelId::P51D, 37.0f + 0.3125f / 12.0f, 32.0f + 3.3125f / 12.0f, 7.18f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
    // The Corsair, wider than the Hurricane I, takes a double cell; the P-51D a fighter's.
    CHECK(model_cells(ModelId::Corsair) == 2);
    CHECK(model_cells(ModelId::P51D) == 1);
}

TEST_CASE("The Corsair's inverted gull wing falls to its crank, its lowest point, then rises") {
    float crank_x = 0.0f;
    float lowest = 100.0f;
    float tip_bottom = 100.0f;
    float root_bottom = 100.0f;
    for (const Block& b : plane_model(ModelId::Corsair)) {
        if (b.part != Part::RightWing || b.detail) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            if (c.z < lowest) {
                lowest = c.z;
                crank_x = c.x;
            }
            root_bottom = c.x < 1.8f ? std::min(root_bottom, c.z) : root_bottom;
            tip_bottom = c.x > 15.0f ? std::min(tip_bottom, c.z) : tip_bottom;
        }
    }
    CHECK(crank_x == doctest::Approx(4.7f));
    CHECK(lowest == doctest::Approx(-2.49f));
    CHECK(root_bottom > lowest + 0.5f);
    CHECK(tip_bottom > lowest + 1.5f);
}

TEST_CASE("The F4U-1D and P-51D wear their period colours and the marks the owner picked") {
    for (const UsPaint& p : kUs44Paint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        // The Corsair has no marks; the P-51D's stripes are paint, round the rear fuselage and the
        // wings, white and black.
        int body = 0;
        int wings = 0;
        int white = 0;
        int black = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            if (mark(b.colour)) {
                CHECK(b.detail);
                CHECK(b.part != Part::Engine);
                body += b.part == Part::Fuselage || b.part == Part::Tail ? 1 : 0;
                wings += on_wing(b) ? 1 : 0;
                white += b.colour == kIdWhite ? 1 : 0;
                black += b.colour == kUsStripeBlack ? 1 : 0;
            }
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        const bool striped = p.id == ModelId::P51D;
        CHECK((body > 0) == striped);
        CHECK((wings > 0) == striped);
        CHECK((white > 0) == striped);
        CHECK((black > 0) == striped);
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // The underside's coats never show from above in level flight, not even a stray pixel.
        const int cell = kCell * model_cells(p.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const auto at = [&](float heading, float bank) {
            return render_model(m, Pose{heading, 0.0f, bank}, cell, cell, mid, mid);
        };
        if (p.under != p.top) {
            int coats = 0;
            for (int h = 0; h < 32; ++h) {
                const Sprite s = at(static_cast<float>(h) * 11.25f, 0.0f);
                for (const auto block : s.block) {
                    if (block >= 0) {
                        const Block& b = m[static_cast<std::size_t>(block)];
                        coats += b.detail && thickness(b) < 0.1f && b.colour == p.under ? 1 : 0;
                    }
                }
            }
            CHECK(coats == 0);
        }
        // From above each wing is its top colour (and the stripes); upside down, mostly its
        // under colour (or the stripes round it).
        const Sprite above = at(0.0f, 0.0f);
        const Sprite below = at(0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            int top = 0;
            for (const auto block : above.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    CHECK((c == p.top || mark(c)));
                    top += c == p.top ? 1 : 0;
                }
            }
            CHECK(top > 0);
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    ++drawn;
                    under += c == p.under || mark(c) ? 1 : 0;
                }
            }
            CHECK(under * 3 > drawn * 2);
        }
    }
    // The Corsair is Glossy Sea Blue overall: every block but the glass, the pilot, the red hub and
    // the dark engine face, its pylons too (kept, owner).
    constexpr Rgb8 kCanopyGlass{52, 66, 76};
    constexpr Rgb8 kPilot{98, 68, 42};
    const auto corsair = plane_model(ModelId::Corsair);
    for (const Block& b : corsair) {
        const bool other = b.colour == kCanopyGlass || b.colour == kPilot ||
                           b.colour == kSpinnerColour || b.colour == kGunMetal;
        CHECK((other || b.colour == kGlossySeaBlue));
    }
    CHECK(std::any_of(corsair.begin(), corsair.end(), [](const Block& b) {
        return b.part == Part::RightWing && b.detail && reach_of({b}).bottom < -2.4f;
    })); // a pylon, under the wing root
    // The P-51D's five stripes: 18 in each round the rear fuselage from y -1.80 back to -7.57, and
    // across each wing from x 2.30 to 8.07.
    float body_front = -100.0f;
    float body_back = 100.0f;
    float wing_in = 100.0f;
    float wing_out = -100.0f;
    for (const Block& b : plane_model(ModelId::P51D)) {
        if (!mark(b.colour)) {
            continue;
        }
        const Reach r = reach_of({b});
        if (on_wing(b)) {
            for (const Vec3& c : b.corners) {
                wing_in = std::min(wing_in, std::abs(c.x));
                wing_out = std::max(wing_out, std::abs(c.x));
            }
        } else {
            body_front = std::max(body_front, r.nose);
            body_back = std::min(body_back, r.tail);
        }
    }
    CHECK(body_front == doctest::Approx(-1.8f));
    CHECK(body_back == doctest::Approx(-1.8f - 5.0f * 1.154f));
    CHECK(wing_in == doctest::Approx(2.3f));
    CHECK(wing_out == doctest::Approx(2.3f + 5.0f * 1.154f));
    // The P-51D's olive drab anti-glare panel is paint on the nose, ahead of the windscreen (the
    // fuselage's behind the firewall, the engine's ahead of it).
    int glare = 0;
    for (const Block& b : plane_model(ModelId::P51D)) {
        if (b.colour == kOliveDrab) {
            CHECK(b.detail);
            CHECK((b.part == Part::Engine || b.part == Part::Fuselage));
            CHECK(reach_of({b}).tail >= 3.9f);
            ++glare;
        }
    }
    CHECK(glare > 0);
}

TEST_CASE("Hits on the F4U-1D and P-51D follow their models, their engine all ahead of the "
          "cockpit") {
    for (const UsPaint& p : kUs44Paint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = plane_model(p.id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(p.id);
        CHECK(wings.span == doctest::Approx(r.span));
        CHECK(wings.engine_out == doctest::Approx(0.0f));
        const BodyShape& body = body_shape(p.id);
        CHECK(body.nose == doctest::Approx(r.nose));
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

namespace {
// The twins with their engines out on their wings: a lost wing takes its engine with it (owner,
// 2026-12-05). The F-22's are in its body.
constexpr std::array<ModelId, 10> kWingEngineTwins{
    ModelId::B6,       ModelId::Do23,  ModelId::B10, ModelId::He111,       ModelId::Heyford,
    ModelId::Blenheim, ModelId::Bf110, ModelId::P38, ModelId::Beaufighter, ModelId::Mosquito};

[[nodiscard]] bool wing_engines(ModelId id) noexcept {
    return std::find(kWingEngineTwins.begin(), kWingEngineTwins.end(), id) !=
           kWingEngineTwins.end();
}

// The engine out on a wing: Engine on the left, Engine2 on the right.
[[nodiscard]] constexpr Part engine_on(Part wing) noexcept {
    return wing == Part::LeftWing ? Part::Engine : Part::Engine2;
}

// How many pixels show blocks that pass `pick`.
template <typename Pick> int pixels_of(const Sprite& s, const std::vector<Block>& m, Pick pick) {
    return centre_of(s, m, pick).count;
}

// Poses that show both sides: level at every quarter, banked, nose up and down, and upside down.
constexpr std::array<Pose, 8> kLostWingPoses{{{0.0f, 0.0f, 0.0f},
                                              {90.0f, 0.0f, 0.0f},
                                              {180.0f, 0.0f, 0.0f},
                                              {270.0f, 0.0f, 0.0f},
                                              {45.0f, 0.0f, 30.0f},
                                              {225.0f, 20.0f, -30.0f},
                                              {135.0f, -40.0f, 0.0f},
                                              {315.0f, 0.0f, 180.0f}}};
} // namespace

TEST_CASE("Only the twins with engines out on their wings hang their engines from them") {
    for (int i = 0; i < kModels; ++i) {
        const auto id = static_cast<ModelId>(i);
        CAPTURE(i);
        // The same twins the damage model finds out on the wings (engines_inboard).
        CHECK(wing_engines(id) == (wing_shape(id).engine_out > 0.0f));
        int engines = 0;
        for (const Block& b : plane_model(id)) {
            if (!wing_engines(id)) {
                CHECK(b.mount == Part::Fuselage); // nothing changes
                continue;
            }
            if (b.part == Part::Engine || b.part == Part::Engine2) {
                CHECK(b.mount == (b.part == Part::Engine ? Part::LeftWing : Part::RightWing));
                ++engines;
            }
            // Only a wing is ever hung from, and only by what's on its own side.
            CHECK((b.mount == Part::Fuselage || b.mount == Part::LeftWing ||
                   b.mount == Part::RightWing));
            if (b.mount != Part::Fuselage) {
                float x = 0.0f;
                for (const Vec3& c : b.corners) {
                    x += c.x / 8.0f;
                }
                CHECK((b.mount == Part::LeftWing ? x < -3.0f : x > 3.0f));
            }
        }
        CHECK((engines > 0) == wing_engines(id));
    }
}

TEST_CASE("The gear under a twin's engines goes with its wing too") {
    // The B-6A, Do 23G and Heyford have fixed gear under their engines: every block under a
    // nacelle hangs from that wing, so nothing is left in the air.
    for (const ModelId id : {ModelId::B6, ModelId::Do23, ModelId::Heyford}) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        for (const Part engine : {Part::Engine, Part::Engine2}) {
            float lo = 1e9f;
            float hi = -1e9f;
            float bottom = 1e9f;
            for (const Block& b : m) {
                if (b.part == engine) {
                    for (const Vec3& c : b.corners) {
                        lo = std::min(lo, c.x);
                        hi = std::max(hi, c.x);
                        bottom = std::min(bottom, c.z);
                    }
                }
            }
            int gear = 0;
            for (const Block& b : m) {
                float x = 0.0f;
                float low = 1e9f;
                for (const Vec3& c : b.corners) {
                    x += c.x / 8.0f;
                    low = std::min(low, c.z);
                }
                // Under the nacelle, reaching down below its belly, and not a wing.
                const bool under = x > lo && x < hi && low < bottom - 0.01f &&
                                   b.part != Part::LeftWing && b.part != Part::RightWing;
                if (under) {
                    CHECK(b.mount == (engine == Part::Engine ? Part::LeftWing : Part::RightWing));
                    ++gear;
                }
            }
            CHECK(gear >= 2); // a leg and a wheel or spat at least
        }
    }
}

TEST_CASE("A lost wing takes its engine with it, in the sprite and its shadow") {
    constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
    for (const ModelId id : kWingEngineTwins) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        for (const Part lost : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(lost));
            const Part gone = engine_on(lost);
            const Part kept = engine_on(lost == Part::LeftWing ? Part::RightWing : Part::LeftWing);
            const std::uint32_t parts = kAllParts & ~part_bit(lost);
            const auto with_it = [lost](const Block& b) { return b.mount == lost; };
            int whole_px = 0;
            int whole_shadow_px = 0;
            int kept_px = 0;
            for (const Pose& pose : kLostWingPoses) {
                CAPTURE(pose.heading_deg);
                CAPTURE(pose.bank_deg);
                const Sprite whole = render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid);
                const Sprite whole_shadow =
                    render_shadow(m, pose, kBomberCell, kBomberCell, kMid, kMid);
                const Sprite s = render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid, parts);
                const Sprite shadow =
                    render_shadow(m, pose, kBomberCell, kBomberCell, kMid, kMid, parts);
                whole_px += pixels_of(whole, m, [gone](const Block& b) { return b.part == gone; });
                whole_shadow_px += pixels_of(whole_shadow, m, with_it);
                // With the wing lost, nothing of that engine (or anything else hanging from the
                // wing) shows.
                CHECK(pixels_of(s, m, [gone](const Block& b) { return b.part == gone; }) == 0);
                CHECK(pixels_of(s, m, with_it) == 0);
                CHECK(pixels_of(shadow, m, with_it) == 0);
                kept_px += pixels_of(s, m, [kept](const Block& b) { return b.part == kept; });
            }
            CHECK(whole_px > 50); // whole, it shows
            CHECK(whole_shadow_px > 50);
            CHECK(kept_px > 50); // the other engine stays
        }
    }
}

TEST_CASE("An engine gone with its wing takes its fire with it") {
    constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
    const auto flames = [](const Sprite& s) {
        int n = 0;
        for (std::size_t i = 0; i < s.pixels.size(); ++i) {
            const std::uint32_t p = s.pixels[i];
            n += p == kFlameHot || p == kFlameMid || p == kFlameLow || s.block[i] == -3 ? 1 : 0;
        }
        return n;
    };
    for (const ModelId id : kWingEngineTwins) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        for (const int engine : {0, 1}) {
            CAPTURE(engine);
            BurnLook burn;
            burn.engine[static_cast<std::size_t>(engine)].stage = 3;
            const Part own = engine == 0 ? Part::LeftWing : Part::RightWing;
            const Part other = engine == 0 ? Part::RightWing : Part::LeftWing;
            const Pose pose{90.0f, 0.0f, 0.0f};
            CHECK(flames(render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid, kAllParts, {},
                                      burn)) > 10);
            CHECK(flames(render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid,
                                      kAllParts & ~part_bit(own), {}, burn)) == 0);
            // Its scorch goes too.
            BurnLook scorched;
            scorched.engine[static_cast<std::size_t>(engine)].scorch = 4;
            CHECK(render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid,
                               kAllParts & ~part_bit(own), {}, scorched)
                      .pixels == render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid,
                                              kAllParts & ~part_bit(own))
                                     .pixels);
            // The other wing lost, it burns on.
            CHECK(flames(render_model(m, pose, kBomberCell, kBomberCell, kMid, kMid,
                                      kAllParts & ~part_bit(other), {}, burn)) > 10);
        }
    }
}

TEST_CASE("Engines in the nose or the body stay when a wing is lost") {
    // Every single-engined fighter, and the F-22 with its two side by side in the body: a lost
    // wing is drawn as before, with the engine still there and still able to burn.
    std::vector<ModelId> ids(kFighterModels.begin(), kFighterModels.end());
    ids.push_back(ModelId::F22);
    for (const ModelId id : ids) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const int cell = kCell * model_cells(id);
        const float mid = static_cast<float>(cell) * 0.5f;
        for (const Part lost : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(lost));
            // The old rule exactly: the lost wing's blocks left out, and nothing else.
            std::vector<Block> without;
            for (const Block& b : m) {
                if (b.part != lost) {
                    without.push_back(b);
                }
            }
            BurnLook burn;
            burn.engine[0].stage = 2;
            for (const Pose& pose : kLostWingPoses) {
                CAPTURE(pose.heading_deg);
                const Sprite s =
                    render_model(m, pose, cell, cell, mid, mid, kAllParts & ~part_bit(lost));
                CHECK(s.pixels == render_model(without, pose, cell, cell, mid, mid).pixels);
                CHECK(
                    render_model(m, pose, cell, cell, mid, mid, kAllParts & ~part_bit(lost), {},
                                 burn)
                        .pixels ==
                    render_model(without, pose, cell, cell, mid, mid, kAllParts, {}, burn).pixels);
            }
            // Side on, the engine shows.
            const Sprite side = render_model(m, Pose{90.0f, 0.0f, 0.0f}, cell, cell, mid, mid,
                                             kAllParts & ~part_bit(lost));
            CHECK(pixels_of(side, m, [](const Block& b) {
                      return b.part == Part::Engine || b.part == Part::Engine2;
                  }) > 0);
        }
    }
}

TEST_CASE("The damage wireframe knows what each line's block hangs from") {
    for (const ModelId id : kWingEngineTwins) {
        CAPTURE(static_cast<int>(id));
        int left = 0;
        int right = 0;
        for (const WireLine& w : top_wireframe(plane_model(id))) {
            if (w.part == Part::Engine) {
                CHECK(w.mount == Part::LeftWing);
                ++left;
            } else if (w.part == Part::Engine2) {
                CHECK(w.mount == Part::RightWing);
                ++right;
            }
        }
        CHECK(left > 0);
        CHECK(right == left);
    }
    for (const WireLine& w : top_wireframe(plane_model(ModelId::F22))) {
        CHECK(w.mount == Part::Fuselage);
    }
}

namespace {
// Germany's fighters of 1943-45, batch 1 (#247, design/planes/<id>.md): the Bf 109G-6, Fw 190A-8
// and Fw 190F-8 in RLM 74 and 75 over 76, the German line's one set of colours (owner,
// 2026-12-05), with no ID marks until the owner picks them from the paint pictures.
constexpr std::array<ModelId, 3> kGerman4345{ModelId::Bf109G, ModelId::Fw190A8, ModelId::Fw190F8};
constexpr Rgb8 kLateRlm74{72, 80, 76};
constexpr Rgb8 kLateRlm75{112, 110, 120};
constexpr Rgb8 kLateRlm76{178, 192, 198};
} // namespace

TEST_CASE("Germany's fighters of 1943-45 (batch 1) are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // in flight with the gear up
    };
    // design/planes/<id>.md: the G-6's real span and length (the F-4's airframe); the Fw 190s'
    // real span and their traced length, 22.42 u (8.89 m), as their approved drawings. The F-8's
    // height reaches down to its ETC 501 under the belly, 2.0 u under the spinner's axis.
    for (const Real& real :
         {Real{ModelId::Bf109G, 32.0f + 6.7f / 12.0f, 29.0f + 4.0f / 12.0f, 5.06f},
          Real{ModelId::Fw190A8, 34.0f + 5.6f / 12.0f, 22.42f * 1.3f, 5.4f},
          Real{ModelId::Fw190F8, 34.0f + 5.6f / 12.0f, 22.42f * 1.3f, 5.82f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
        CHECK(model_cells(real.id) == 1); // a fighter's cell holds each
    }
}

TEST_CASE("Germany's fighters of 1943-45 (batch 1): RLM 74 and 75 above, 76 below, and the game's "
          "red spinner") {
    for (const ModelId id : kGerman4345) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        int coats = 0;
        int spinners = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            // (The F-8's wingtips' coats are its yellow ID mark.)
            coats +=
                b.detail && thickness(b) < 0.1f && (b.colour == kLateRlm76 || b.colour == kRlm04)
                    ? 1
                    : 0;
            spinners += b.colour == kSpinnerColour ? 1 : 0;
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(coats >= 8);
        CHECK(spinners == 1);
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight the underside's coats never show.
        int shown = 0;
        for (int h = 0; h < 32; ++h) {
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            for (const auto block : s.block) {
                const Block* b = block >= 0 ? &m[static_cast<std::size_t>(block)] : nullptr;
                shown +=
                    b != nullptr && b->detail && thickness(*b) < 0.1f && b->colour == kLateRlm76
                        ? 1
                        : 0;
            }
        }
        CHECK(shown == 0);
        // From above each wing shows the two colours of its splinter (and the F-8's ID marks).
        const Sprite above = plane(m, 0.0f, 0.0f, 0.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            for (const auto block : above.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                if (b.part == wing && b.colour != kDarkColour && !yellow(b.colour) &&
                    std::none_of(camo.begin(), camo.end(),
                                 [&b](Rgb8 c) { return c == b.colour; })) {
                    camo.push_back(b.colour);
                }
            }
            CHECK(camo.size() == 2u);
            for (const Rgb8 c : camo) {
                CHECK((c == kLateRlm74 || c == kLateRlm75));
            }
        }
    }
}

TEST_CASE("Hits on Germany's fighters of 1943-45 (batch 1) follow their models, the engine all "
          "ahead of the cockpit") {
    for (const ModelId id : kGerman4345) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));     // the tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        // The G-6's bulges over its MG 131s are the engine's, but end ahead of the windscreen;
        // the Fw 190s' exhausts and gun covers are the fuselage's.
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

TEST_CASE("What sets each of Germany's fighters of 1943-45 (batch 1) apart from its forebear") {
    const auto highest = [](const std::vector<Block>& m, auto pick) {
        float top = -100.0f;
        for (const Block& b : m) {
            if (pick(b)) {
                top = std::max(top, extent3(b).hi.z);
            }
        }
        return top;
    };
    // The G-6: the F-4's airframe with the MG 131 bulges standing over the cowling and the
    // cockpit section ahead of the windscreen (design/planes/bf109g6.md), and the fixed
    // tailwheel; the F-4's nose stops at its cowling's 1.29.
    const auto engine = [](const Block& b) { return b.part == Part::Engine; };
    CHECK(highest(plane_model(ModelId::Bf109F), engine) == doctest::Approx(1.29f));
    const auto g6 = plane_model(ModelId::Bf109G);
    CHECK(highest(g6, engine) == doctest::Approx(1.41f));
    CHECK(reach_of(g6).span == doctest::Approx(reach_of(plane_model(ModelId::Bf109F)).span));
    CHECK(std::any_of(g6.begin(), g6.end(), [](const Block& b) {
        const Box3 e = extent3(b);
        return b.part == Part::Tail && e.lo.z < -0.7f && e.hi.y < -8.0f; // the tailwheel
    }));
    // The A-8's four MG 151/20 barrels stand out of the leading edge; the F-8 has no outer cannon,
    // but the ETC 501 under its belly and two ETC 50 racks under each wing.
    const auto barrels = [](const std::vector<Block>& m) {
        int n = 0;
        for (const Block& b : m) {
            const Box3 e = extent3(b);
            n += b.colour == kDarkColour &&
                         (b.part == Part::LeftWing || b.part == Part::RightWing) && e.hi.y > 7.4f
                     ? 1
                     : 0;
        }
        return n;
    };
    const auto a8 = plane_model(ModelId::Fw190A8);
    const auto f8 = plane_model(ModelId::Fw190F8);
    CHECK(barrels(a8) == 4);
    CHECK(barrels(f8) == 0);
    int belly_racks = 0;
    int wing_racks = 0;
    for (const Block& b : f8) {
        const Box3 e = extent3(b);
        belly_racks += b.part == Part::Fuselage && e.lo.z < -1.95f ? 1 : 0;
        wing_racks += (b.part == Part::LeftWing || b.part == Part::RightWing) &&
                              b.colour == kLateRlm76 && thickness(b) > 0.1f && e.lo.z < -0.9f &&
                              e.lo.y > 3.9f && e.hi.y < 5.7f
                          ? 1
                          : 0;
    }
    CHECK(belly_racks == 1);
    CHECK(wing_racks == 4);
    for (const Block& b : a8) {
        CHECK(extent3(b).lo.z > -1.7f); // no rack under the A-8
    }
}

TEST_CASE("The Bf 109G-6, Fw 190A-8 and Fw 190D-9 wear Germany's 1940-42 ID marks, the whole nose "
          "and the rudder yellow") {
    // Owner, 2026-12-07, picked from the paint pictures: look (a) for all three, the D-9's scoop
    // yellow too. The G-6's MG 131 bulges stay RLM 74, so they read against the yellow.
    for (const auto& [id, hinge] :
         {std::pair{ModelId::Bf109G, -9.63f}, std::pair{ModelId::Fw190A8, -9.63f},
          std::pair{ModelId::Fw190D9, -11.55f}}) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        int nose = 0;
        int rudder = 0;
        for (const Block& b : m) {
            if (b.part == Part::Engine) {
                CHECK((b.colour == kRlm04 || b.colour == kSpinnerColour ||
                       b.colour == kDarkColour || b.colour == kLateRlm74));
                // Only the G-6's bulges, behind the cowling's top, are camouflaged.
                if (b.colour == kLateRlm74) {
                    CHECK(id == ModelId::Bf109G);
                    CHECK(extent3(b).hi.z > 1.3f);
                }
            }
            if (!yellow(b.colour)) {
                continue;
            }
            CHECK(b.colour == kRlm04);
            const auto [back, front] = along(b);
            const bool on_nose = b.part == Part::Engine;
            const bool on_rudder = b.part == Part::Tail && front <= hinge + 0.35f;
            CHECK((on_nose || on_rudder));
            nose += on_nose ? 1 : 0;
            rudder += on_rudder && back < hinge ? 1 : 0;
        }
        CHECK(nose > 0);
        CHECK(rudder > 0);
        // From above the yellow nose shows at every heading; flying across the screen, both.
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            CHECK(std::any_of(s.block.begin(), s.block.end(), [&m](auto block) {
                return block >= 0 && m[static_cast<std::size_t>(block)].colour == kRlm04 &&
                       m[static_cast<std::size_t>(block)].part == Part::Engine;
            }));
        }
        for (const float heading : {90.0f, 270.0f}) {
            const Sprite s = plane(m, heading, 0.0f, 0.0f);
            CHECK(std::any_of(s.block.begin(), s.block.end(), [&m](auto block) {
                return block >= 0 && m[static_cast<std::size_t>(block)].colour == kRlm04 &&
                       m[static_cast<std::size_t>(block)].part == Part::Tail;
            }));
        }
    }
}

TEST_CASE("The Fw 190F-8 wears its 1944 Eastern Front marks and Luftflotte 4's V under the port "
          "wing") {
    // Owner, 2026-12-07, picked from the paint pictures (look b2): the cowling's lower chamfer
    // yellow, a 40 cm yellow band round the rear fuselage ahead of the tailplane, yellow under the
    // wingtips, and the V, its arms over the port wing's leading edge onto its top. The rudder
    // stays 76; no cowling band.
    const auto m = plane_model(ModelId::Fw190F8);
    int cowl = 0;
    int band = 0;
    int tips = 0;
    int v_marks = 0;
    for (const Block& b : m) {
        if (!yellow(b.colour)) {
            continue;
        }
        CHECK(b.colour == kRlm04);
        const Box3 e = extent3(b);
        if (b.part == Part::Engine) {
            CHECK(e.hi.z <= -0.5f + 1e-4f); // the lower chamfer only
            ++cowl;
        } else if (b.part == Part::Tail) {
            CHECK(b.detail);
            CHECK(e.lo.y >= -7.25f - 1e-4f); // the band, ahead of the tailplane and the rudder
            CHECK(e.hi.y <= -6.25f + 1e-4f);
            ++band;
        } else {
            REQUIRE((b.part == Part::LeftWing || b.part == Part::RightWing));
            CHECK(b.detail);
            CHECK(thickness(b) < 0.1f);
            if (e.lo.x >= 11.7f || e.hi.x <= -11.7f) {
                ++tips;
            } else {
                CHECK(b.part == Part::LeftWing); // the V is the port wing's only
                ++v_marks; // three pieces of arms underneath, two ends over the leading edge
            }
        }
    }
    CHECK(cowl == 2);
    CHECK(band >= 1);
    CHECK(tips == 4);
    CHECK(v_marks == 5);
    // From above, the band and the V's ends over the leading edge show at some headings, the
    // yellow under the wingtips at none.
    bool band_seen = false;
    bool v_seen = false;
    int tips_seen = 0;
    for (int h = 0; h < 32; ++h) {
        const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
        for (const auto block : s.block) {
            if (block < 0 || m[static_cast<std::size_t>(block)].colour != kRlm04) {
                continue;
            }
            const Block& b = m[static_cast<std::size_t>(block)];
            const Box3 e = extent3(b);
            band_seen = band_seen || b.part == Part::Tail;
            v_seen = v_seen || (b.part == Part::LeftWing && e.hi.x > -11.7f);
            tips_seen += (e.lo.x >= 11.7f || e.hi.x <= -11.7f) ? 1 : 0;
        }
    }
    CHECK(band_seen);
    CHECK(v_seen);
    CHECK(tips_seen == 0);
}

TEST_CASE("The Fw 190D-9 is its real size at 1.3 ft per u, in RLM 81 and 82 over 76") {
    // design/planes/fw190d9.md: its real span, and the drawing's length, 26.0 u (10.30 m; the
    // quoted 10.20 m is 1.2% shorter), 5.42 u from the belly to the fin top in flight.
    const auto m = plane_model(ModelId::Fw190D9);
    const Reach r = reach_of(m);
    CHECK(r.span * 2.0f * 1.3f == doctest::Approx(34.0f + 5.5f / 12.0f).epsilon(0.01));
    CHECK(r.nose - r.tail == doctest::Approx(25.98f).epsilon(0.01));
    CHECK(r.top - r.bottom == doctest::Approx(5.42f).epsilon(0.03));
    CHECK(model_cells(ModelId::Fw190D9) == 1);
    // The long nose: the engine runs 6.7 u ahead of the firewall (the A-8's 3.1), the annular
    // radiator's lip at y 11.4.
    float engine_back = 100.0f;
    float engine_front = -100.0f;
    for (const Block& b : m) {
        if (b.part == Part::Engine) {
            engine_back = std::min(engine_back, extent3(b).lo.y);
            engine_front = std::max(engine_front, extent3(b).hi.y);
        }
    }
    CHECK(engine_back == doctest::Approx(6.29f));
    CHECK(engine_front == doctest::Approx(12.99f));
    // RLM 81 and 82 above, 76 underneath (its yellow ID marks are tested with the G-6's and A-8's),
    // one red spinner; the underside's coats
    // never show from above, and each wing shows its two colours.
    constexpr Rgb8 kRlm81{96, 84, 70};
    constexpr Rgb8 kRlm82{80, 98, 68};
    int coats = 0;
    int spinners = 0;
    std::vector<Block> structure;
    for (const Block& b : m) {
        coats += b.detail && thickness(b) < 0.1f && b.colour == kLateRlm76 ? 1 : 0;
        spinners += b.colour == kSpinnerColour ? 1 : 0;
        CHECK_FALSE((b.colour == kLateRlm74 || b.colour == kLateRlm75));
        if (!b.detail) {
            structure.push_back(b);
        }
    }
    CHECK(coats >= 8);
    CHECK(spinners == 1);
    CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
    int shown = 0;
    for (int h = 0; h < 32; ++h) {
        const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
        for (const auto block : s.block) {
            const Block* b = block >= 0 ? &m[static_cast<std::size_t>(block)] : nullptr;
            shown += b != nullptr && b->detail && thickness(*b) < 0.1f && b->colour == kLateRlm76
                         ? 1
                         : 0;
        }
    }
    CHECK(shown == 0);
    const Sprite above = plane(m, 0.0f, 0.0f, 0.0f);
    for (const Part wing : {Part::LeftWing, Part::RightWing}) {
        std::vector<Rgb8> camo;
        for (const auto block : above.block) {
            if (block < 0) {
                continue;
            }
            const Block& b = m[static_cast<std::size_t>(block)];
            if (b.part == wing &&
                std::none_of(camo.begin(), camo.end(), [&b](Rgb8 c) { return c == b.colour; })) {
                camo.push_back(b.colour);
            }
        }
        CHECK(camo.size() == 2u);
        for (const Rgb8 c : camo) {
            CHECK((c == kRlm81 || c == kRlm82));
        }
    }
    // Hits follow the model: the tips the widest, one engine in the nose, all ahead of the
    // cockpit, its exhaust stubs the engine's.
    const WingShape& wings = wing_shape(ModelId::Fw190D9);
    CHECK(wings.span == doctest::Approx(r.span));
    CHECK(wings.engine_out == doctest::Approx(0.0f));
    const BodyShape& body = body_shape(ModelId::Fw190D9);
    CHECK(body.nose == doctest::Approx(r.nose));
    CHECK(body.rear == doctest::Approx(r.tail));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
    for (const Stretch& e : body.engine) {
        for (const Stretch& c : body.cockpit) {
            CHECK(e.back > c.front);
        }
    }
}

namespace {
// The UK's fighters of 1942-43, batch 1 (#247): the Typhoon Ib, the Spitfire IX and the Mosquito
// FB.VI twin, in the Day Fighter Scheme with no ID marks yet (the owner picks them from the paint
// pictures).
constexpr std::array<ModelId, 4> kUk1942{ModelId::Typhoon, ModelId::Spitfire9, ModelId::Mosquito,
                                         ModelId::Tempest5};
} // namespace

TEST_CASE("The Typhoon Ib, Spitfire IX and Mosquito FB.VI are their real size at 1.3 ft per u") {
    struct Real {
        ModelId id;
        float span_ft;
        float length_ft;
        float height_u; // level with the gear up, as their reference drawings have it
    };
    // design/planes/<id>.md: the Typhoon from its chin radiator to its fin top, the Spitfire IX
    // from its radiators, the Mosquito from its nacelles (its length over the Brownings' muzzles).
    for (const Real& real :
         {Real{ModelId::Typhoon, 41.0f + 7.0f / 12.0f, 31.0f + 10.0f / 12.0f, 6.72f},
          Real{ModelId::Spitfire9, 36.0f + 10.0f / 12.0f, 31.0f + 0.5f / 12.0f, 6.26f},
          Real{ModelId::Mosquito, 54.0f + 2.0f / 12.0f, 41.0f + 2.0f / 12.0f, 9.8f},
          // The Tempest V (batch 2), from its radiator to its fin top.
          Real{ModelId::Tempest5, 41.0f, 33.0f + 8.0f / 12.0f, 7.54f}}) {
        CAPTURE(static_cast<int>(real.id));
        const Reach r = reach_of(plane_model(real.id));
        CHECK(r.span * 2.0f * 1.3f == doctest::Approx(real.span_ft).epsilon(0.01));
        CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(real.length_ft).epsilon(0.01));
        CHECK(r.top - r.bottom == doctest::Approx(real.height_u).epsilon(0.03));
    }
    // The Spitfire IX is the Vb's airframe 0.43 u further aft, its nose 0.86 u (13.5 in) longer
    // in all, its wing the same.
    const Reach ix = reach_of(plane_model(ModelId::Spitfire9));
    const Reach vb = reach_of(plane_model(ModelId::Spitfire5b));
    CHECK(ix.tail == doctest::Approx(vb.tail - 0.43f));
    CHECK((ix.nose - ix.tail) - (vb.nose - vb.tail) == doctest::Approx(0.86f));
    CHECK(ix.span == doctest::Approx(vb.span));
    CHECK(model_cells(ModelId::Typhoon) == 2); // 16.0 u to a tip, past a fighter's cell
    CHECK(model_cells(ModelId::Spitfire9) == 1);
    CHECK(model_cells(ModelId::Mosquito) == 2);
}

namespace {
// Their period ID marks (owner, 2026-12-07): the Sky band, the stripes' black and white, and the
// Typhoon's UK yellow, not Germany's RLM 04.
constexpr Rgb8 kStripeBlack{30, 30, 30};
constexpr Rgb8 kUkYellow{224, 176, 48};
bool p4_mark(Rgb8 c) {
    return c == kSky || c == kStripeBlack || c == kUkWhite || c == kUkYellow;
}
} // namespace

TEST_CASE("The Typhoon Ib, Spitfire IX, Mosquito FB.VI and Tempest V: Ocean Grey and Dark Green "
          "above, Medium Sea Grey underneath, and each its own period ID marks") {
    for (const ModelId id : kUk1942) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const int cell = kCell * model_cells(id);
        const float mid = static_cast<float>(cell) * 0.5f;
        int coats = 0;
        std::vector<Block> structure;
        std::vector<Rgb8> marks;
        for (const Block& b : m) {
            // The scheme, the glass, the crew, the gun metal, the red spinners and the ID marks:
            // nothing else, no insignia.
            const bool known = b.colour == kOceanGrey || b.colour == kDarkGreen ||
                               b.colour == kMediumSeaGrey || b.colour == kGlassColour ||
                               b.colour == kLeatherColour || b.colour == kGunMetal ||
                               b.colour == kSpinnerColour || p4_mark(b.colour);
            CHECK(known);
            if (p4_mark(b.colour)) {
                CHECK(b.detail); // the marks are paint
                if (std::none_of(marks.begin(), marks.end(),
                                 [&b](Rgb8 c) { return c == b.colour; })) {
                    marks.push_back(b.colour);
                }
            }
            coats += coat_of(b, kMediumSeaGrey) ? 1 : 0;
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(coats >= 10);
        // Which marks: the Typhoon's 1943 set (Sky, yellow, black and white), the IX's Sky band,
        // the Mosquito's invasion stripes (black and white), the Tempest's 1944 set (all four).
        const auto has = [&marks](Rgb8 c) {
            return std::any_of(marks.begin(), marks.end(), [c](Rgb8 k) { return k == c; });
        };
        CHECK(has(kSky) == (id != ModelId::Mosquito));
        CHECK(has(kUkYellow) == (id == ModelId::Typhoon || id == ModelId::Tempest5));
        CHECK(has(kStripeBlack) == (id != ModelId::Spitfire9));
        CHECK(has(kUkWhite) == (id != ModelId::Spitfire9));
        // The coats, the camouflage's patches and the marks are paint, off the damage wireframe.
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight the coats never show, not even as a stray pixel; the
        // marks on the fuselage and the top of the wings do.
        int shown = 0;
        int marked = 0;
        for (int h = 0; h < 32; ++h) {
            const Sprite s = render_model(m, Pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f}, cell,
                                          cell, mid, mid);
            for (const auto block : s.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                shown += coat_of(b, kMediumSeaGrey) ? 1 : 0;
                marked += p4_mark(b.colour) ? 1 : 0;
            }
        }
        CHECK(shown == 0);
        CHECK(marked > 32 * 2); // the IX's slim band about 3 px a heading, the others far more
        // From above each wing shows the two upper colours (and the Typhoon's yellow, the
        // Mosquito's stripes); upside down, mostly Medium Sea Grey or the marks under it.
        const Sprite above = render_model(m, Pose{}, cell, cell, mid, mid);
        const Sprite below = render_model(m, Pose{0.0f, 0.0f, 180.0f}, cell, cell, mid, mid);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            bool wing_marks = false;
            for (const auto block : above.block) {
                const Block* b = block >= 0 ? &m[static_cast<std::size_t>(block)] : nullptr;
                if (b == nullptr || b->part != wing || b->colour == kMediumSeaGrey ||
                    b->colour == kGunMetal) {
                    continue;
                }
                if (p4_mark(b->colour)) {
                    wing_marks = true;
                } else if (std::none_of(camo.begin(), camo.end(),
                                        [b](Rgb8 k) { return k == b->colour; })) {
                    camo.push_back(b->colour);
                }
            }
            CHECK(camo.size() == 2u);
            for (const Rgb8 c : camo) {
                CHECK((c == kOceanGrey || c == kDarkGreen));
            }
            CHECK(wing_marks == (id != ModelId::Spitfire9)); // the IX's band is on the fuselage
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    ++drawn;
                    under += c == kMediumSeaGrey || p4_mark(c) ? 1 : 0;
                }
            }
            CHECK(under * 2 > drawn);
        }
    }
}

TEST_CASE("The Typhoon Ib's and Mosquito's stripes and bands sit where their research put them") {
    // The x (wings) or y (fuselage) extents of a mark's blocks of one colour, on the right side.
    const auto extent = [](ModelId id, Rgb8 colour, bool wing) {
        float lo = 100.0f;
        float hi = -100.0f;
        for (const Block& b : plane_model(id)) {
            if (b.colour != colour || on_wing(b) != wing) {
                continue;
            }
            for (const Vec3& c : b.corners) {
                const float v = wing ? c.x : c.y;
                if (!wing || c.x > 0.0f) {
                    lo = std::min(lo, v);
                    hi = std::max(hi, v);
                }
            }
        }
        return std::pair{lo, hi};
    };
    // The Sky bands, 18 in: the Typhoon's at its tailplane's leading edge, the IX's just ahead of
    // its tailplane's root.
    CHECK(extent(ModelId::Typhoon, kSky, false).first == doctest::Approx(-7.35f));
    CHECK(extent(ModelId::Typhoon, kSky, false).second == doctest::Approx(-6.2f));
    CHECK(extent(ModelId::Spitfire9, kSky, false).first == doctest::Approx(-8.18f));
    CHECK(extent(ModelId::Spitfire9, kSky, false).second == doctest::Approx(-7.03f));
    // The Typhoon's yellow from the inner cannon's stripe out to the leading edges' end, its
    // underwing stripes from the root to 9.14 u out.
    CHECK(extent(ModelId::Typhoon, kUkYellow, true).first == doctest::Approx(5.82f));
    CHECK(extent(ModelId::Typhoon, kUkYellow, true).second == doctest::Approx(14.5f));
    CHECK(extent(ModelId::Typhoon, kStripeBlack, true).first == doctest::Approx(1.45f));
    CHECK(extent(ModelId::Typhoon, kStripeBlack, true).second == doctest::Approx(9.14f));
    // The Mosquito's five 24 in stripes: round the fuselage from y -2.13 back to -9.82, and round
    // each wing from 8.90 to 16.59 u out.
    const auto fuselage = [&extent](Rgb8 c) { return extent(ModelId::Mosquito, c, false); };
    const auto wings = [&extent](Rgb8 c) { return extent(ModelId::Mosquito, c, true); };
    CHECK(fuselage(kUkWhite).second == doctest::Approx(-2.13f));
    CHECK(fuselage(kUkWhite).first == doctest::Approx(-2.13f - 5.0f * 1.538f));
    CHECK(wings(kUkWhite).first == doctest::Approx(8.9f));
    CHECK(wings(kUkWhite).second == doctest::Approx(8.9f + 5.0f * 1.538f));
    CHECK(wings(kStripeBlack).first == doctest::Approx(8.9f + 1.538f));
}
TEST_CASE("The Typhoon Ib's, Spitfire IX's and Tempest V's cannon stand ahead of the leading edge, "
          "and hits follow their models") {
    // The Tempest V's long Mk II barrels, each one block with its fairing, 0.78 and 0.9 u ahead.
    for (const auto& [id, barrels, ahead] :
         {std::tuple{ModelId::Typhoon, 8, 1.7f}, std::tuple{ModelId::Spitfire9, 4, 1.5f},
          std::tuple{ModelId::Tempest5, 4, 0.8f}}) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        // The cannon: gun metal, the wings' (they go with them), standing ahead of the leading
        // edge (the Typhoon's bare barrels 2.2 u, the IX's shorter fairing 1.8 u; measured here
        // from the wing root's leading edge, the furthest forward).
        float edge = -100.0f;
        float muzzle = -100.0f;
        int guns = 0;
        for (const Block& b : m) {
            for (const Vec3& c : b.corners) {
                if (on_wing(b) && !b.detail && b.colour != kGunMetal) {
                    edge = std::max(edge, c.y);
                }
                if (b.colour == kGunMetal && std::abs(c.x) > 3.0f && c.z > -2.0f) {
                    CHECK(on_wing(b));
                    muzzle = std::max(muzzle, c.y);
                }
            }
            guns += on_wing(b) && !b.detail && b.colour == kGunMetal ? 1 : 0;
        }
        CHECK(guns == barrels); // a barrel and its sleeve each
        CHECK(muzzle - edge > ahead);
        // Hits: the tips are the widest; one engine, in the nose, all of it ahead of the cockpit
        // (the Typhoon's chin radiator is the engine's, under it).
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));
        CHECK(wings.engine_out == doctest::Approx(0.0f));
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose)); // the spinner's tip
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}

TEST_CASE("The Mosquito points its nose along its heading by its two red spinners, and fits its "
          "double cell at every pose and size") {
    const auto m = plane_model(ModelId::Mosquito);
    std::vector<Block> spinners;
    for (const Block& b : m) {
        if (b.colour == kSpinnerColour) {
            spinners.push_back(b);
        }
    }
    REQUIRE(spinners.size() == 2u); // one on each engine, the left one Engine, the right Engine2
    CHECK(spinners[0].part != spinners[1].part);
    constexpr float kMid = static_cast<float>(kBomberCell) * 0.5f;
    const auto nose = [&spinners](float heading, float pitch) {
        return centre_of(render_model(spinners, Pose{heading, pitch, 0.0f}, kBomberCell,
                                      kBomberCell, kMid, kMid),
                         spinners, [](const Block&) { return true; });
    };
    CHECK(nose(90.0f, 0.0f).x > kMid + 6.0f);
    CHECK(nose(270.0f, 0.0f).x < kMid - 6.0f);
    CHECK(nose(0.0f, 0.0f).y < kMid - 3.0f);
    CHECK(nose(180.0f, 0.0f).y > kMid + 3.0f);
    CHECK(std::abs(nose(0.0f, 0.0f).x - kMid) < 1.5f); // between the engines
    CHECK(nose(0.0f, 40.0f).y < nose(0.0f, 0.0f).y - 3.0f);
    CHECK(nose(0.0f, -40.0f).y > nose(0.0f, 0.0f).y + 3.0f);
    for (const int step : {2, 4, 8, 12}) {
        const int cell = 6 * step * model_cells(ModelId::Mosquito);
        const std::vector<Block> scaled = scaled_model(m, static_cast<float>(step) / 8.0f);
        const int canvas = cell * 2;
        const int lo = cell / 2;
        const int hi = lo + cell;
        for (int h = 0; h < 32; h += 3) {
            for (int p = -40; p <= 40; p += 40) {
                for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                    const Sprite s = render_model(
                        scaled, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                        canvas, canvas, static_cast<float>(canvas) * 0.5f,
                        static_cast<float>(canvas) * 0.5f);
                    int outside = 0;
                    for (int y = 0; y < canvas; ++y) {
                        for (int x = 0; x < canvas; ++x) {
                            const bool in = x >= lo && x < hi && y >= lo && y < hi;
                            outside += !in && s.block_at(x, y) != -1 ? 1 : 0;
                        }
                    }
                    CAPTURE(step);
                    CAPTURE(h);
                    CAPTURE(p);
                    REQUIRE(outside == 0);
                }
            }
        }
    }
}

TEST_CASE("The Mosquito's engines are out on its wings, both crew sit under the canopy, and hits "
          "follow its model") {
    const auto m = plane_model(ModelId::Mosquito);
    const Reach r = reach_of(m);
    const WingShape& wings = wing_shape(ModelId::Mosquito);
    CHECK(wings.span == doctest::Approx(r.span)); // the tips are the widest
    // Its nacelles, 12.3 u apart: hit over them (with their exhaust shrouds), not along the body.
    CHECK(wings.engine_in == doctest::Approx(4.5f).epsilon(0.01));
    CHECK(wings.engine_out == doctest::Approx(7.8f).epsilon(0.01));
    for (const Block& b : m) {
        if (b.part == Part::Engine || b.part == Part::Engine2) {
            for (const Vec3& c : b.corners) {
                CHECK((b.part == Part::Engine ? c.x < 0.0f : c.x > 0.0f)); // left, right
            }
        }
    }
    const BodyShape& body = body_shape(ModelId::Mosquito);
    CHECK(body.engine.empty());
    CHECK(body.nose == doctest::Approx(r.nose)); // the Brownings' muzzles
    CHECK(body.rear == doctest::Approx(r.tail));
    CHECK(body.nacelle.front > body.nacelle.back);
    // The pilot and the navigator side by side, each under the canopy (y 5.9 to 11.35).
    int crew = 0;
    for (const Block& b : m) {
        if (b.colour == kLeatherColour) {
            CHECK(b.part == Part::Cockpit);
            CHECK(b.corners[0].y > 5.9f);
            CHECK(b.corners[6].y < 11.35f);
            ++crew;
        }
    }
    CHECK(crew == 2);
    REQUIRE_FALSE(body.cockpit.empty());
    // Every part of the tail shows from every heading.
    for (std::size_t i = 0; i < m.size(); ++i) {
        const Block& b = m[i];
        if (b.part != Part::Tail || b.detail) {
            continue;
        }
        CAPTURE(i);
        const std::vector<Block> one{b};
        for (int step = 0; step < 32; ++step) {
            CAPTURE(step);
            const Sprite s = render_model(one, Pose{static_cast<float>(step) * 11.25f, 0.0f, 0.0f},
                                          kBomberCell, kBomberCell, 48.0f, 48.0f);
            CHECK(
                std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
        }
    }
}
TEST_CASE("The Tempest V takes two cells and wears its June-August 1944 marks where they went") {
    CHECK(model_cells(ModelId::Tempest5) == 2); // 15.8 u to a tip, past a fighter's cell
    CHECK(wing_shape(ModelId::Tempest5).span == doctest::Approx(15.77f));
    // The extents, on the right side, of a mark's blocks of one colour: x on the wings, y round
    // the fuselage.
    const auto m = plane_model(ModelId::Tempest5);
    const auto extent = [&m](Rgb8 colour, bool wing, bool top) {
        float lo = 100.0f;
        float hi = -100.0f;
        for (const Block& b : m) {
            if (b.colour != colour || on_wing(b) != wing) {
                continue;
            }
            const bool upper = b.corners[0].z > -1.3f; // the wing's mid-thickness there
            if (wing && upper != top) {
                continue;
            }
            for (const Vec3& c : b.corners) {
                if (!wing || c.x > 0.0f) {
                    lo = std::min(lo, wing ? c.x : c.y);
                    hi = std::max(hi, wing ? c.x : c.y);
                }
            }
        }
        return std::pair{lo, hi};
    };
    // The Sky band, 18 in, immediately ahead of the tailplane (y -7.57); the five 18 in stripes
    // ahead of it, white first and last.
    CHECK(extent(kSky, false, true).first == doctest::Approx(-7.57f));
    CHECK(extent(kSky, false, true).second == doctest::Approx(-6.42f));
    CHECK(extent(kUkWhite, false, true).first == doctest::Approx(-6.42f));
    CHECK(extent(kUkWhite, false, true).second == doctest::Approx(-6.42f + 5.0f * 1.154f));
    CHECK(extent(kStripeBlack, false, true).second == doctest::Approx(-6.42f + 4.0f * 1.154f));
    // Round each wing, top and bottom, from 2.85 to 8.62 u out; the yellow over the outer leading
    // edge, outer cannon to tip.
    for (const bool top : {true, false}) {
        CAPTURE(top);
        CHECK(extent(kUkWhite, true, top).first == doctest::Approx(2.85f));
        CHECK(extent(kUkWhite, true, top).second == doctest::Approx(2.85f + 5.0f * 1.154f));
        CHECK(extent(kStripeBlack, true, top).first == doctest::Approx(2.85f + 1.154f));
    }
    CHECK(extent(kUkYellow, true, true).first == doctest::Approx(7.2f));
    CHECK(extent(kUkYellow, true, true).second == doctest::Approx(15.6f));
    // Seen from above, the yellow shows over the stripes, and both show.
    const int cell = kCell * model_cells(ModelId::Tempest5);
    const float mid = static_cast<float>(cell) * 0.5f;
    const Sprite above = render_model(m, Pose{}, cell, cell, mid, mid);
    int yellow = 0;
    int stripes = 0;
    for (const auto block : above.block) {
        if (block >= 0 && on_wing(m[static_cast<std::size_t>(block)])) {
            const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
            yellow += c == kUkYellow ? 1 : 0;
            stripes += c == kUkWhite || c == kStripeBlack ? 1 : 0;
        }
    }
    CHECK(yellow > 0);
    CHECK(stripes > 20);
}

TEST_CASE("The pre-war US fighters are their real size at 1.3 ft per u (#183, #185, #187)") {
    struct Size {
        ModelId id;
        float span;   // across, u
        float length; // spinner tip to rudder, u
        float height; // the lowest point to the highest, u
    };
    // P-26A 27 ft 11.6 in by 23 ft 7.25 in, wheels to fin top 7.25 u; P-12E 30 ft by 20 ft 3 in,
    // 7.6 u; P-36A 37 ft 4 in by 28 ft 6 in, belly to fin top 6.4 u (its wheel bulges 0.25 u
    // lower).
    for (const Size& want :
         {Size{ModelId::P26, 21.5f, 18.15f, 7.25f}, Size{ModelId::P12, 23.08f, 15.58f, 7.63f},
          Size{ModelId::P36, 28.72f, 21.92f, 6.66f}}) {
        CAPTURE(static_cast<int>(want.id));
        float span = 0.0f;
        float nose = -100.0f;
        float tail = 100.0f;
        float low = 100.0f;
        float high = -100.0f;
        int spinners = 0;
        for (const Block& b : plane_model(want.id)) {
            spinners += b.colour == kSpinnerColour ? 1 : 0;
            for (const Vec3& c : b.corners) {
                span = std::max(span, 2.0f * std::abs(c.x));
                nose = std::max(nose, c.y);
                tail = std::min(tail, c.y);
                low = std::min(low, c.z);
                high = std::max(high, c.z);
            }
        }
        CHECK(spinners == 1);
        CHECK(span == doctest::Approx(want.span).epsilon(0.01));
        CHECK(nose - tail == doctest::Approx(want.length).epsilon(0.01));
        CHECK(high - low == doctest::Approx(want.height).epsilon(0.02));
    }
    // The P-12E is a biplane: each side's wings, one above the fuselage and one below it.
    float upper = -100.0f;
    float lower = 100.0f;
    for (const Block& b : plane_model(ModelId::P12)) {
        if (b.part == Part::RightWing && !b.detail) {
            for (const Vec3& c : b.corners) {
                upper = std::max(upper, c.z);
                lower = std::min(lower, c.z);
            }
        }
    }
    CHECK(upper > 2.5f);
    CHECK(lower < -0.9f);
}

TEST_CASE("Hits on the redone P-26A, P-12E and P-36A follow their models, the engine all ahead of "
          "the cockpit") {
    for (const ModelId id : {ModelId::P26, ModelId::P12, ModelId::P36}) {
        CAPTURE(static_cast<int>(id));
        const auto m = plane_model(id);
        const Reach r = reach_of(m);
        const WingShape& wings = wing_shape(id);
        CHECK(wings.span == doctest::Approx(r.span));     // the (upper) tips are the widest
        CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
        const BodyShape& body = body_shape(id);
        CHECK(body.nose == doctest::Approx(r.nose));
        CHECK(body.rear == doctest::Approx(r.tail));
        REQUIRE_FALSE(body.engine.empty());
        REQUIRE_FALSE(body.cockpit.empty());
        for (const Stretch& e : body.engine) {
            for (const Stretch& c : body.cockpit) {
                CHECK(e.back > c.front);
            }
        }
    }
}
