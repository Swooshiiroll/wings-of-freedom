#include "core/fighter.hpp"
#include "core/hitbox.hpp"
#include "core/raster.hpp"
#include "core/wireframe.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

namespace {
constexpr int kCell = 48;
constexpr float kOrigin = 24.0f;
// The single-engined fighters (the twin Beaufighter has its own tests, below).
constexpr std::array<ModelId, 13> kFighterModels{
    ModelId::P26,       ModelId::He51,      ModelId::P12,      ModelId::Ar65,
    ModelId::P36,       ModelId::Bf109,     ModelId::Fury,     ModelId::Gauntlet,
    ModelId::Gladiator, ModelId::Hurricane, ModelId::Spitfire, ModelId::Hurricane2c,
    ModelId::Spitfire5b};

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
    CHECK(left == 3); // upper, lower and the strut between
    CHECK(right == 3);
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
// The UK's fighters of 1940-42 (#246): the twin Beaufighter IF, and the Hurricane IIc and
// Spitfire Vb in the day fighters' scheme of 1941 (design/planes/<id>.md).
constexpr Rgb8 kMediumSeaGrey{142, 155, 156};
constexpr Rgb8 kGunMetal{44, 44, 42};
constexpr Rgb8 kGlassColour{52, 66, 76};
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
