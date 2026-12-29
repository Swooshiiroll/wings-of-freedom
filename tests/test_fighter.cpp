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
// The single-engined fighters (the twins, the Bf 110C, P-38F, Beaufighter, Mosquito and Ki-45, have
// their own tests, below).
constexpr std::array<ModelId, 43> kFighterModels{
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
    ModelId::P47, ModelId::Hellcat, ModelId::P51B, ModelId::Corsair, ModelId::P51D,
    // Japan's first (design/planes/a2n.md).
    ModelId::A2N, ModelId::Ki10, ModelId::A5M, ModelId::Ki27, ModelId::A6M2, ModelId::Ki43,
    ModelId::Ki44, ModelId::Ki61, ModelId::A6M5, ModelId::Ki84, ModelId::N1K2};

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
    // The game's airframe is the built model (its spinner marked and in its real colour).
    CHECK(airframe_model(ModelId::He51).size() == m.size());
    CHECK(airframe_model(ModelId::P26).size() == fighter_model().size());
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
                            static_cast<float>(canvas) * 0.5f, kAllParts, {}, {},
                            Drawn{.scale = static_cast<float>(step) / 8.0f});
                        // The plane's own pixels stay in the cell. Up to half size (steps 2 to 4)
                        // its 1 px outline may fall outside, and is clipped in the bake: a thin
                        // wingtip's skeleton reaches its true last column (#300, the owner's
                        // decisions of 2026-12-09; at half size, only the Ar 65E's left tip at one
                        // pose). From step 5 the outline stays in too.
                        const bool outline_may_clip = step <= 4;
                        int outside = 0;
                        for (int y = 0; y < canvas; ++y) {
                            for (int x = 0; x < canvas; ++x) {
                                const bool in = x >= lo && x < hi && y >= lo && y < hi;
                                const int b = s.block_at(x, y);
                                const bool drawn = outline_may_clip ? b >= 0 : b != -1;
                                outside += !in && drawn ? 1 : 0;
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
            if (b.spinner) {
                spinner.push_back(b);
            }
        }
        REQUIRE(!spinner.empty());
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
            if (b.spinner) {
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
                            static_cast<float>(canvas) * 0.5f, kAllParts, {}, {},
                            Drawn{.scale = static_cast<float>(step) / 8.0f});
                        // The bomber's own pixels stay in the cell; up to half size (steps 2 to 4)
                        // its outline may be clipped (#300, the owner's decisions of 2026-12-09, as
                        // for the fighters above), and from step 5 it stays in too.
                        const bool outline_may_clip = step <= 4;
                        int outside = 0;
                        for (int y = 0; y < canvas; ++y) {
                            for (int x = 0; x < canvas; ++x) {
                                const bool in = x >= lo && x < hi && y >= lo && y < hi;
                                const int b = s.block_at(x, y);
                                const bool drawn = outline_may_clip ? b >= 0 : b != -1;
                                outside += !in && drawn ? 1 : 0;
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
                        canvas, canvas, static_cast<float>(cell), static_cast<float>(cell),
                        kAllParts, {}, {}, Drawn{.scale = static_cast<float>(step) / 8.0f});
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

TEST_CASE("The XF-77 Starling is its true size and shape, in a few flat colours") {
    // design/planes/xwing.md: the Incom T-65B, 11.76 m (38 ft 7 in) across, 13.4 m long and 2.4 m
    // tall, at 1.3 ft per u: 29.7 u across, 33.8 u long and 6.1 u from the lower cannons to the
    // upper, the S-foils open in an X.
    const std::vector<Block> m = plane_model(ModelId::XWing);
    const Reach r = reach_of(m);
    CHECK(r.span * 2.0f == doctest::Approx(29.7f).epsilon(0.01));
    CHECK((r.nose - r.tail) == doctest::Approx(33.8f).epsilon(0.01));
    CHECK(r.top - r.bottom == doctest::Approx(6.1f).epsilon(0.02));
    // x = 0 on the centreline, y = 0 mid-length and z = 0 mid-fuselage.
    CHECK(r.nose == doctest::Approx(16.9f).epsilon(0.01));
    CHECK(r.tail == doctest::Approx(-16.9f).epsilon(0.01));
    CHECK(r.top == doctest::Approx(3.05f).epsilon(0.02));
    CHECK(r.bottom == doctest::Approx(-3.05f).epsilon(0.02));
    CHECK(model_cells(ModelId::XWing) == 2);
    CHECK_FALSE(has_looks(PlaneId::XWing)); // no unlockable looks: the plain paint is its only one
    // Hits follow what's drawn: the four S-foils out to their tips, the engine pods out on them,
    // the body from nose to tail with the pilot's cockpit.
    const WingShape& wings = wing_shape(ModelId::XWing);
    CHECK(wings.span == doctest::Approx(r.span));
    CHECK((wings.engine_in + wings.engine_out) * 0.5f > 3.0f); // the pods are outboard
    CHECK(wings.engine_out > wings.engine_in);
    CHECK(wings.back == doctest::Approx(-13.0f));
    CHECK(wings.front == doctest::Approx(2.8f)); // the S-foils' cannon tips reach forward
    const BodyShape& body = body_shape(ModelId::XWing);
    CHECK(body.nose == doctest::Approx(r.nose));
    CHECK(body.rear == doctest::Approx(-15.8f));
    CHECK(body.engine.empty()); // no engine in the nose or body
    REQUIRE_FALSE(body.cockpit.empty());
    CHECK(body.tail_front == doctest::Approx(-7.8f)); // the rear body between the engine pods
    // The XF-77 Starling has no tail fin or tailplane: its tail is the rear body between the engine
    // pods, which is structure and shows from every heading.
    int tail = 0;
    for (const Block& b : m) {
        if (b.part != Part::Tail || b.detail) {
            continue;
        }
        ++tail;
        const std::vector<Block> one{b};
        for (int step = 0; step < 32; ++step) {
            CAPTURE(step);
            const Sprite s = plane(one, static_cast<float>(step) * 11.25f, 0.0f, 0.0f);
            CHECK(
                std::any_of(s.block.begin(), s.block.end(), [](auto block) { return block >= 0; }));
        }
    }
    CHECK(tail > 0);
    // Four engine pods, two a side: both left pods on Engine, both right on Engine2, each hung on
    // its wing; each side has an upper pod and a lower one.
    int left = 0;
    int right = 0;
    int left_up = 0;
    int left_down = 0;
    int right_up = 0;
    int right_down = 0;
    for (const Block& b : m) {
        if (b.mount != Part::Fuselage) {
            float x = 0.0f;
            for (const Vec3& c : b.corners) {
                x += c.x / 8.0f;
            }
            CHECK((b.mount == Part::LeftWing ? x < -3.0f : x > 3.0f));
        }
        if (b.part != Part::Engine && b.part != Part::Engine2) {
            continue;
        }
        const bool is_left = b.part == Part::Engine;
        CHECK(b.mount == (is_left ? Part::LeftWing : Part::RightWing));
        left += is_left ? 1 : 0;
        right += is_left ? 0 : 1;
        float bottom = 100.0f;
        float top = -100.0f;
        for (const Vec3& c : b.corners) {
            bottom = std::min(bottom, c.z);
            top = std::max(top, c.z);
        }
        const bool up = top > 1.0f;
        const bool down = bottom < -1.0f;
        left_up += is_left && up ? 1 : 0;
        left_down += is_left && down ? 1 : 0;
        right_up += !is_left && up ? 1 : 0;
        right_down += !is_left && down ? 1 : 0;
    }
    CHECK(left > 0);
    CHECK(right == left);
    CHECK(left_up > 0);
    CHECK(left_down > 0);
    CHECK(right_up > 0);
    CHECK(right_down > 0);
    // A lost wing takes that side's S-foils, cannon and pods with it, and leaves the other side's.
    const int cell = kCell * model_cells(ModelId::XWing);
    const float mid = static_cast<float>(cell) * 0.5f;
    for (const Part lost : {Part::LeftWing, Part::RightWing}) {
        CAPTURE(static_cast<int>(lost));
        const auto on_side = [lost](const Block& b) { return b.part == lost || b.mount == lost; };
        const auto other_side = [lost](const Block& b) {
            return b.part == (lost == Part::LeftWing ? Part::RightWing : Part::LeftWing) ||
                   b.mount == (lost == Part::LeftWing ? Part::RightWing : Part::LeftWing);
        };
        const Sprite s = render_model(m, Pose{}, cell, cell, mid, mid, kAllParts & ~part_bit(lost));
        CHECK(centre_of(s, m, on_side).count == 0);
        CHECK(centre_of(s, m, other_side).count > 0);
    }
    // Losing the tail removes the rear body between the engine pods, and leaves the rest.
    const Sprite no_tail =
        render_model(m, Pose{}, cell, cell, mid, mid, kAllParts & ~part_bit(Part::Tail));
    CHECK(centre_of(no_tail, m, [](const Block& b) { return b.part == Part::Tail; }).count == 0);
    CHECK(centre_of(no_tail, m, [](const Block& b) { return b.part == Part::Fuselage; }).count > 0);
    // A few flat colours: off-white, light grey, dark, red trim, the blue astromech, the red
    // exhaust glow, the canopy glass and the pilot. No spinner: the glow is paint, and every red
    // in the game's spinner red is on a detail block.
    std::vector<Rgb8> colours;
    int glow = 0;
    bool blue = false;
    bool red = false;
    for (const Block& b : m) {
        if (std::none_of(colours.begin(), colours.end(), [&b](Rgb8 c) { return c == b.colour; })) {
            colours.push_back(b.colour);
        }
        CHECK_FALSE(b.spinner);
        if (b.colour == kSpinnerColour) {
            CHECK(b.detail); // the exhaust glow: never taken for a spinner
            CHECK((b.part == Part::Engine || b.part == Part::Engine2));
            ++glow;
        }
        blue = blue || b.colour == Rgb8{50, 92, 170};
        red = red || b.colour == Rgb8{172, 50, 44};
    }
    CHECK(colours.size() <= 8u);
    CHECK(colours.size() >= 6u);
    CHECK(glow == 4); // one in each engine pod's exhaust
    CHECK(blue);      // the astromech's dome
    CHECK(red);       // the stripes and trim
    for (const Block& b : airframe_model(ModelId::XWing)) {
        CHECK_FALSE(b.spinner);
    }
    CHECK(plane_model(ModelId::XWing).size() == airframe_model(ModelId::XWing).size());
}

TEST_CASE("The XF-77 Starling fits its cell at every size and attitude") {
    for (const int step : {2, 4, 8, 12}) {
        const int cell = 6 * step * model_cells(ModelId::XWing);
        const std::vector<Block> m =
            scaled_model(plane_model(ModelId::XWing), static_cast<float>(step) / 8.0f);
        const int canvas = cell * 2;
        const int lo = cell / 2;
        const int hi = lo + cell;
        for (int h = 0; h < 32; h += 4) {
            for (int p = -90; p <= 90; p += 45) {
                for (const float bank : {-60.0f, 0.0f, 60.0f}) {
                    const Sprite s = render_model(
                        m, Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank},
                        canvas, canvas, static_cast<float>(cell), static_cast<float>(cell),
                        kAllParts, {}, {}, Drawn{.scale = static_cast<float>(step) / 8.0f});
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

TEST_CASE("The A2N3 is its real size, its outer wings raised, silver with a red fin and rudder") {
    // design/planes/a2n.md: 9.37 m (30 ft 9 in) across and 6.18 m (20 ft 3 in) long, at 1.3 ft per
    // u; 7.4 u from the wheels to the fin top, level.
    const std::vector<Block> m = airframe_model(ModelId::A2N);
    const Reach r = reach_of(m);
    CHECK(r.span * 2.0f * 1.3f == doctest::Approx(30.74f).epsilon(0.01));
    CHECK((r.nose - r.tail) * 1.3f == doctest::Approx(20.28f).epsilon(0.01));
    CHECK(r.top - r.bottom == doctest::Approx(7.5f).epsilon(0.03));
    CHECK(model_cells(ModelId::A2N) == 1);
    constexpr Rgb8 kSilver{191, 194, 194};
    constexpr Rgb8 kRed{172, 58, 59};
    float mid_top = -100.0f; // the upper wing's top over the body, at x 2 and at its highest
    float bend_top = -100.0f;
    float tip_top = -100.0f;
    int left = 0;
    int right = 0;
    int red = 0;
    for (const Block& b : m) {
        left += b.part == Part::LeftWing ? 1 : 0;
        right += b.part == Part::RightWing ? 1 : 0;
        if (b.colour == kRed) {
            // The fin and the rudder on the middle line, no more: the tailplane is silver.
            ++red;
            CHECK(b.part == Part::Tail);
            for (const Vec3& c : b.corners) {
                CHECK(std::abs(c.x) == doctest::Approx(0.2f));
            }
        }
        if (b.part == Part::RightWing && !b.detail) {
            CHECK(b.colour == kSilver);
            for (const Vec3& c : b.corners) {
                mid_top = c.x < 0.1f ? std::max(mid_top, c.z) : mid_top;
                bend_top = std::abs(c.x - 2.0f) < 0.01f ? std::max(bend_top, c.z) : bend_top;
                tip_top = std::max(tip_top, c.z);
            }
        }
    }
    CHECK(red == 2);
    CHECK(left == right);
    CHECK(left > 6);                             // the two wings' panels and the N strut
    CHECK(bend_top == doctest::Approx(mid_top)); // flat over the middle
    CHECK(tip_top > mid_top + 0.5f);             // and raised outside it
    // Hits follow the model.
    const WingShape& wings = wing_shape(ModelId::A2N);
    CHECK(wings.span == doctest::Approx(11.82f));
    CHECK(wings.back == doctest::Approx(0.3f));
    CHECK(wings.front == doctest::Approx(5.43f));
    CHECK(wings.engine_out == doctest::Approx(0.0f)); // one engine, in the nose
    const BodyShape& body = body_shape(ModelId::A2N);
    CHECK(body.nose == doctest::Approx(7.81f)); // the hub
    CHECK(body.rear == doctest::Approx(-7.81f));
    REQUIRE_FALSE(body.engine.empty());
    REQUIRE_FALSE(body.cockpit.empty());
    // A lost wing takes both of its side's planes and its struts.
    const auto lw = [](const Block& b) { return b.part == Part::LeftWing; };
    const Sprite broken = render_model(m, Pose{}, kCell, kCell, kOrigin, kOrigin,
                                       kAllParts & ~part_bit(Part::LeftWing));
    CHECK(centre_of(broken, m, lw).count == 0);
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
        // The paint as built (the national insignia have their own tests, below).
        const auto m = airframe_model(id);
        // The coats under the wings and the belly, Sky on both sides (owner, 2026-12-04).
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            coats += underside_coat(b) ? 1 : 0;
            // No Night underneath any more: only the black spinner (#294).
            CHECK((b.spinner || b.colour != Rgb8{40, 43, 47}));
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
// The UK's bombers keep the red, white and blue bands (out of the game for now, their paint
// untouched); the UK's fighters are plain (owner, 2026-12-08, #289: "No fighter wears an ID mark",
// below).
constexpr Rgb8 kUkRed{196, 36, 40};
constexpr Rgb8 kUkWhite{236, 236, 232};
constexpr Rgb8 kUkBlue{40, 62, 152};
// Where one of the three 1.2 u rings still drops out of the full-size sprite, level: the heading
// steps (of 11.25 degrees) per plane, flying straight down the screen (step 16).
struct RingGap {
    ModelId id;
    int step;
};
constexpr std::array<RingGap, 1> kRingGaps{{{ModelId::Heyford, 16}}};
} // namespace

TEST_CASE("The UK's bombers wear their red, white and blue bands on the fuselage only, and they "
          "show at every heading") {
    for (const ModelId id : kUkBombers) {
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
// Any yellow, such as RLM 04, the yellow of Germany's old ID marks: none on a German plane now.
bool yellow(Rgb8 c) {
    return c.r > 200 && c.g > 150 && c.b < 100;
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
        const auto m = airframe_model(p.id); // the paint as built (the insignia: tests below)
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

namespace {
// The German camouflage's mottles: RLM 65 mottled with 02 and 71 (1940), 76 mottled with 74 and 75.
constexpr Rgb8 kRlm65Mottle{124, 138, 136};
constexpr Rgb8 kRlm76Mottle{150, 160, 164};
} // namespace

TEST_CASE("Germany's fighters of 1939-42 are plain: the nose and the rudder in the camouflage, and "
          "an RLM 70 spinner") {
    // Owner, 2026-12-08 (#289): no yellow nose or rudder any more; each in its period camouflage.
    // The spinner RLM 70, the standard propeller colour (#294).
    for (const GermanPaint& p : kGermanFighters) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = airframe_model(p.id);
        const auto camouflage = [&p](Rgb8 c) {
            return c == p.first || c == p.second || c == p.under || c == kRlm65Mottle ||
                   c == kRlm76Mottle;
        };
        int spinners = 0;
        int rudder = 0;
        for (const Block& b : m) {
            CAPTURE(b.colour.r);
            CAPTURE(b.colour.g);
            CAPTURE(b.colour.b);
            if (b.spinner) {
                ++spinners;
                CHECK(b.colour == Rgb8{40, 50, 38});
            }
            CHECK_FALSE(yellow(b.colour));
            const bool dark = std::max({b.colour.r, b.colour.g, b.colour.b}) < 60;
            // The nose: the camouflage, but for the spinner and the dark exhausts and engine face.
            if (b.part == Part::Engine) {
                CHECK((camouflage(b.colour) || b.spinner || dark));
            }
            // The rudder, behind the hinge: the camouflage too.
            const auto [back, front] = along(b);
            if (b.part == Part::Tail && front <= p.hinge + 1.0f && back < p.hinge && !dark) {
                CHECK(camouflage(b.colour));
                ++rudder;
            }
        }
        CHECK(spinners == 1);
        CHECK(rudder > 0);
        // From above, the nose shows the upper camouflage at every heading.
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            CHECK(std::any_of(s.block.begin(), s.block.end(), [&m, &p](auto block) {
                if (block < 0) {
                    return false;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                return b.part == Part::Engine && (b.colour == p.first || b.colour == p.second);
            }));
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

TEST_CASE("The redone German fighters are built plain in their period colours, with their real "
          "spinner and no ID marks") {
    // The He 51B and Ar 65E in RLM 02 (the owner's picks, 2026-12-08): their wings and tail all
    // that colour, the spinner too (#294).
    for (const auto& [id, grey] :
         {std::pair{ModelId::He51, kRlm02Grey}, std::pair{ModelId::Ar65, kRlm02Grey}}) {
        CAPTURE(static_cast<int>(id));
        int spinners = 0;
        for (const Block& b : airframe_model(id)) {
            if (b.spinner) {
                ++spinners;
                CHECK(b.colour == grey);
            }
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
    const auto m = airframe_model(ModelId::Bf109);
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
// Ju 87D, in the German line's one set of paints, the Bf 109E-3's 1940 values (owner, 2026-12-05),
// plain (owner, 2026-12-08, #289).
constexpr std::array<ModelId, 2> kGermanBatch2{ModelId::Bf110, ModelId::Ju87};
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
                            static_cast<float>(canvas) * 0.5f, kAllParts, {}, {},
                            Drawn{.scale = static_cast<float>(step) / 8.0f});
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

TEST_CASE(
    "The Bf 110C points its nose along its heading by its two spinners, and its pitch shows") {
    std::vector<Block> hubs;
    for (const Block& b : plane_model(ModelId::Bf110)) {
        if (b.spinner) {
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

TEST_CASE("The Bf 110C and Ju 87D wear their period colours, plain, with no ID marks or insignia") {
    for (const ModelId id : kGermanBatch2) {
        CAPTURE(static_cast<int>(id));
        const bool bf110 = id == ModelId::Bf110;
        // The airframe's paint (its national insignia are core/insignia's, tested below).
        const auto m = airframe_model(id);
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
                               b.colour == kHellblau || b.colour == kRlm65Mottle ||
                               b.colour == kGlassColour || b.colour == kLeatherColour ||
                               b.colour == kDarkColour || (b.spinner && b.colour == kSchwarzgruen);
            CHECK(known); // nothing else: no ID marks (the old yellow); RLM 70 spinners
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
    // Seen from the side, their plain factory finishes (owner, 2026-12-08, #289): the Bf 110C's
    // nose 65 high up its side under 71, its fin and rudder 65 mottled with 02 and 71, the rear
    // fuselage's side mottled the same high up under a spine of 71, and the decking in 02; the Ju
    // 87D's cowling in the splinter (70, then 71 on the nose cowl) far down its sides, its fin 71
    // and rudder 70, and its body in the splinter.
    const auto side_colour = [](ModelId id, float y, float z) {
        const auto m = airframe_model(id);
        const Sprite side = render_ortho(m, OrthoView::Side, 400, 200, 200, 100, 8);
        const int block = side.block_at(200 - static_cast<int>(std::lround(y * 8.0f)),
                                        100 - static_cast<int>(std::lround(z * 8.0f)));
        REQUIRE(block >= 0);
        return m[static_cast<std::size_t>(block)].colour;
    };
    CHECK(side_colour(ModelId::Bf110, 13.0f, 0.5f) == kDunkelgruen);
    CHECK(side_colour(ModelId::Bf110, 13.0f, -1.0f) == kHellblau);
    CHECK(side_colour(ModelId::Bf110, -14.3f, 1.5f) == kRlm65Mottle);
    CHECK(side_colour(ModelId::Bf110, -5.0f, -0.5f) == kRlm65Mottle);
    CHECK(side_colour(ModelId::Bf110, -5.0f, 1.1f) == kDunkelgruen);
    CHECK(side_colour(ModelId::Bf110, -13.0f, 0.5f) == kRlm65Mottle);
    CHECK(side_colour(ModelId::Bf110, -13.4f, 2.4f) == kRlm65Mottle);
    CHECK(side_colour(ModelId::Bf110, 0.0f, 1.45f) == kGrau02);
    CHECK(side_colour(ModelId::Ju87, 9.0f, 0.5f) == kSchwarzgruen);
    CHECK(side_colour(ModelId::Ju87, 9.0f, -0.8f) == kSchwarzgruen);
    CHECK(side_colour(ModelId::Ju87, 11.5f, 0.5f) == kDunkelgruen);
    CHECK(side_colour(ModelId::Ju87, -13.2f, 3.0f) == kSchwarzgruen);
    CHECK(side_colour(ModelId::Ju87, -11.0f, 3.5f) == kDunkelgruen);
    CHECK(side_colour(ModelId::Ju87, -4.0f, 0.5f) == kSchwarzgruen);
}

namespace {
// The US fighters of 1940-42 (#246) with their engine in the nose.
constexpr std::array<ModelId, 3> kUsSingles{ModelId::P40, ModelId::P40E, ModelId::Wildcat};
// The white of the US's old ID bands (the UK bands' white): none on a fighter now (#289).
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

TEST_CASE("The US fighters of 1940-42 wear their period colours, plain, with no ID bands") {
    for (const UsPaint& p : kUsPaint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = airframe_model(p.id); // the paint (its insignia: tests below)
        // No white bands round the nose or across the tail (owner, 2026-12-08, #289).
        std::vector<Block> structure;
        for (const Block& b : m) {
            CHECK(b.colour != kIdWhite);
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        const int cell = kCell * model_cells(p.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const auto at = [&](float heading, float bank) {
            return render_model(m, Pose{heading, 0.0f, bank}, cell, cell, mid, mid);
        };
        // The underside's coats never show from above in level flight, not even a stray pixel.
        int coats = 0;
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = at(static_cast<float>(h) * 11.25f, 0.0f);
            for (const auto block : s.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                coats += b.detail && thickness(b) < 0.1f && b.colour == p.under ? 1 : 0;
            }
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
    "The P-38F points its nose along its heading by its two spinners, and fits its double cell at "
    "every pose and size") {
    const auto m = plane_model(ModelId::P38);
    REQUIRE(model_cells(ModelId::P38) == 2); // 40 u across
    std::vector<Block> spinners;
    for (const Block& b : m) {
        if (b.spinner) {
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
                        static_cast<float>(canvas) * 0.5f, kAllParts, {}, {},
                        Drawn{.scale = static_cast<float>(step) / 8.0f});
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
        const auto m = airframe_model(df.id); // the paint (its insignia: tests below)
        // The coats under the wings and the belly, Medium Sea Grey; nothing of the 1940 scheme
        // but the spinner's Sky (#294).
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            coats += coat_of(b, kMediumSeaGrey) ? 1 : 0;
            CHECK((b.spinner || b.colour != kSky));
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
            // The cannon are left out: gun metal, they show from below too now that a barrel
            // under a pixel across keeps its line (#300, the owner's decision of 2026-12-09).
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing &&
                    m[static_cast<std::size_t>(block)].colour != kGunMetal) {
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

TEST_CASE("The Beaufighter points its nose along its heading by its two spinners, and fits its "
          "double cell at every pose and size") {
    const auto m = plane_model(ModelId::Beaufighter);
    std::vector<Block> spinners;
    for (const Block& b : m) {
        if (b.spinner) {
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
                        static_cast<float>(canvas) * 0.5f, kAllParts, {}, {},
                        Drawn{.scale = static_cast<float>(step) / 8.0f});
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

TEST_CASE("The Beaufighter: Dark Earth and Dark Green above, Sky underneath, plain") {
    const auto m = airframe_model(ModelId::Beaufighter); // the paint (its insignia: tests below)
    int coats = 0;
    std::vector<Block> structure;
    for (const Block& b : m) {
        // The camouflage, Sky, the glass, the engine faces and the black spinners (#294); no
        // bands (owner, 2026-12-08, #289).
        const bool known = b.colour == kDarkEarth || b.colour == kDarkGreen || b.colour == kSky ||
                           b.colour == kGlassColour || b.colour == kGunMetal ||
                           (b.spinner && b.colour == Rgb8{40, 43, 47});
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
// top, Intermediate Blue on the sides and Insignia White underneath (Sea Blue as researched). All
// plain (owner, 2026-12-08, #289): no ID bands, no invasion stripes, no ETO bands.
constexpr Rgb8 kSeaBlue{58, 64, 72};
constexpr Rgb8 kIntermediateBlue{100, 112, 129};
constexpr Rgb8 kInsigniaWhite{236, 232, 224};
// The old invasion stripes' black (none now).
constexpr Rgb8 kUsStripeBlack{34, 34, 32};
constexpr std::array<UsPaint, 3> kUs43Paint{{{ModelId::P47, kOliveDrab, kNeutralGrey},
                                             {ModelId::Hellcat, kSeaBlue, kInsigniaWhite},
                                             {ModelId::P51B, kOliveDrab, kNeutralGrey}}};
// An old mark's colour: the ID white or the invasion stripes' black.
bool mark(Rgb8 c) {
    return c == kIdWhite || c == kUsStripeBlack;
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

TEST_CASE("The P-47D, F6F-3 and P-51B wear their period colours, plain") {
    for (const UsPaint& p : kUs43Paint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = airframe_model(p.id); // the paint (its insignia: tests below)
        // No marks (owner, 2026-12-08, #289): no white bands, no invasion stripes.
        std::vector<Block> structure;
        for (const Block& b : m) {
            CHECK_FALSE(mark(b.colour));
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        const int cell = kCell * model_cells(p.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const auto at = [&](float heading, float bank) {
            return render_model(m, Pose{heading, 0.0f, bank}, cell, cell, mid, mid);
        };
        // The underside's coats never show from above in level flight, not even a stray pixel.
        int coats = 0;
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = at(static_cast<float>(h) * 11.25f, 0.0f);
            for (const auto block : s.block) {
                if (block >= 0) {
                    const Block& b = m[static_cast<std::size_t>(block)];
                    coats += b.detail && thickness(b) < 0.1f && b.colour == p.under ? 1 : 0;
                }
            }
        }
        CHECK(coats == 0);
        // From above each wing is the top colour (but the P-47D's gun barrels); upside down,
        // mostly the under colour.
        const Sprite above = at(0.0f, 0.0f);
        const Sprite below = at(0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            int top = 0;
            for (const auto block : above.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    CHECK((c == p.top || c == kGunMetal));
                    top += c == p.top ? 1 : 0;
                }
            }
            CHECK(top > 0);
            // The sliver-thin blocks (under 1 u in span: the F6F-3's blunt tips) are left out.
            // Under a pixel across, they keep their line now and show their top colour from
            // below, as the coat of paint under them keeps none (#300, the owner's decision of
            // 2026-12-09).
            const auto sliver = [](const Block& b) {
                float lo = b.corners[0].x;
                float hi = lo;
                for (const Vec3& c : b.corners) {
                    lo = std::min(lo, c.x);
                    hi = std::max(hi, c.x);
                }
                return hi - lo < 1.0f;
            };
            int drawn = 0;
            int under = 0;
            for (const auto block : below.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing &&
                    !sliver(m[static_cast<std::size_t>(block)])) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    ++drawn;
                    under += c == p.under ? 1 : 0;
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
// (2026-12-07): the F4U-1D in Glossy Sea Blue overall, the P-51D in natural metal with an olive
// drab anti-glare panel; both plain (owner, 2026-12-08, #289).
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

TEST_CASE("The F4U-1D and P-51D wear their period colours, plain") {
    for (const UsPaint& p : kUs44Paint) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = airframe_model(p.id); // the paint (its insignia: tests below)
        // No marks on either (owner, 2026-12-08, #289): the P-51D's invasion stripes are gone.
        std::vector<Block> structure;
        for (const Block& b : m) {
            CHECK_FALSE(mark(b.colour));
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        const int cell = kCell * model_cells(p.id);
        const float mid = static_cast<float>(cell) * 0.5f;
        const auto at = [&](float heading, float bank) {
            return render_model(m, Pose{heading, 0.0f, bank}, cell, cell, mid, mid);
        };
        // From above each wing is its top colour; upside down, mostly its under colour.
        const Sprite above = at(0.0f, 0.0f);
        const Sprite below = at(0.0f, 180.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            int top = 0;
            for (const auto block : above.block) {
                if (block >= 0 && m[static_cast<std::size_t>(block)].part == wing) {
                    const Rgb8 c = m[static_cast<std::size_t>(block)].colour;
                    CHECK(c == p.top);
                    top += c == p.top ? 1 : 0;
                }
            }
            CHECK(top > 0);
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
    // The Corsair is Glossy Sea Blue overall: every block but the glass, the pilot, the black hub
    // (#294) and the dark engine face, its pylons too (kept, owner).
    constexpr Rgb8 kCanopyGlass{52, 66, 76};
    constexpr Rgb8 kPilot{98, 68, 42};
    const auto corsair = airframe_model(ModelId::Corsair);
    for (const Block& b : corsair) {
        const bool other = b.colour == kCanopyGlass || b.colour == kPilot ||
                           (b.spinner && b.colour == Rgb8{30, 30, 30}) || b.colour == kGunMetal;
        CHECK((other || b.colour == kGlossySeaBlue));
    }
    CHECK(std::any_of(corsair.begin(), corsair.end(), [](const Block& b) {
        return b.part == Part::RightWing && b.detail && reach_of({b}).bottom < -2.4f;
    })); // a pylon, under the wing root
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
// 2026-12-05). The F-22's are in its body; the XF-77 Starling has a pair of pods on each of its
// S-foils (Engine the left pair, Engine2 the right).
constexpr std::array<ModelId, 12> kWingEngineTwins{
    ModelId::B6,          ModelId::Do23,     ModelId::B10,   ModelId::He111,
    ModelId::Heyford,     ModelId::Blenheim, ModelId::Bf110, ModelId::P38,
    ModelId::Beaufighter, ModelId::Mosquito, ModelId::Ki45,  ModelId::XWing};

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
// 2026-12-05), plain (owner, 2026-12-08, #289).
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

TEST_CASE("Germany's fighters of 1943-45 (batch 1): RLM 74 and 75 above, 76 below, and an RLM 70 "
          "spinner") {
    for (const ModelId id : kGerman4345) {
        CAPTURE(static_cast<int>(id));
        const auto m = airframe_model(id); // the paint (its insignia: tests below)
        int coats = 0;
        int spinners = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            coats += b.detail && thickness(b) < 0.1f && b.colour == kLateRlm76 ? 1 : 0;
            spinners += b.spinner && b.colour == Rgb8{40, 50, 38} ? 1 : 0;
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
        // From above each wing shows the two colours of its splinter.
        const Sprite above = plane(m, 0.0f, 0.0f, 0.0f);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            for (const auto block : above.block) {
                if (block < 0) {
                    continue;
                }
                const Block& b = m[static_cast<std::size_t>(block)];
                if (b.part == wing && b.colour != kDarkColour &&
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

TEST_CASE("The Bf 109G-6 and the late Fw 190s are plain: the nose and the rudder in the "
          "camouflage, no theatre marks") {
    // Owner, 2026-12-08 (#289): no yellow nose or rudder, and none of the F-8's 1944 Eastern Front
    // marks (its yellow lower cowling, band, wingtips and Luftflotte 4's V); each plane's look (c)
    // of #247. The cowling's top chamfer the camouflage's first colour (the D-9's RLM 81), the
    // rest 76 or its mottle; the G-6's MG 131 bulges RLM 74.
    constexpr Rgb8 kLateRlm81{96, 84, 70};
    constexpr Rgb8 kLateRlm76Mottle{150, 160, 164};
    struct Late {
        ModelId id;
        Rgb8 top;
        float hinge;
    };
    for (const Late& p :
         {Late{ModelId::Bf109G, kLateRlm74, -9.63f}, Late{ModelId::Fw190A8, kLateRlm74, -9.63f},
          Late{ModelId::Fw190F8, kLateRlm74, -9.6f}, Late{ModelId::Fw190D9, kLateRlm81, -11.55f}}) {
        CAPTURE(static_cast<int>(p.id));
        const auto m = airframe_model(p.id); // the paint (its insignia: tests below)
        int rudder = 0;
        for (const Block& b : m) {
            CAPTURE(b.colour.r);
            CAPTURE(b.colour.g);
            CAPTURE(b.colour.b);
            CHECK_FALSE(yellow(b.colour));
            if (b.part == Part::Engine) {
                CHECK((b.colour == p.top || b.colour == kLateRlm76 ||
                       b.colour == kLateRlm76Mottle || b.spinner || b.colour == kDarkColour));
            }
            const auto [back, front] = along(b);
            if (b.part == Part::Tail && front <= p.hinge + 0.35f && back < p.hinge &&
                b.colour != kDarkColour) {
                CHECK((b.colour == kLateRlm76 || b.colour == kLateRlm76Mottle));
                ++rudder;
            }
        }
        CHECK(rudder > 0);
        // From above the cowling's camouflaged top shows at every heading.
        for (int h = 0; h < 32; ++h) {
            CAPTURE(h);
            const Sprite s = plane(m, static_cast<float>(h) * 11.25f, 0.0f, 0.0f);
            CHECK(std::any_of(s.block.begin(), s.block.end(), [&m, &p](auto block) {
                return block >= 0 && m[static_cast<std::size_t>(block)].colour == p.top &&
                       m[static_cast<std::size_t>(block)].part == Part::Engine;
            }));
        }
    }
}

TEST_CASE("The Fw 190D-9 is its real size at 1.3 ft per u, in RLM 81 and 82 over 76") {
    // design/planes/fw190d9.md: its real span, and the drawing's length, 26.0 u (10.30 m; the
    // quoted 10.20 m is 1.2% shorter), 5.42 u from the belly to the fin top in flight. (The
    // airframe: its insignia are tested below.)
    const auto m = airframe_model(ModelId::Fw190D9);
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
    // RLM 81 and 82 above, 76 underneath (plain, tested with the G-6 and the other late Fw 190s),
    // one RLM 70 spinner; the underside's coats never show from above, and each wing shows its two
    // colours.
    constexpr Rgb8 kRlm81{96, 84, 70};
    constexpr Rgb8 kRlm82{80, 98, 68};
    int coats = 0;
    int spinners = 0;
    std::vector<Block> structure;
    for (const Block& b : m) {
        coats += b.detail && thickness(b) < 0.1f && b.colour == kLateRlm76 ? 1 : 0;
        spinners += b.spinner && b.colour == Rgb8{40, 50, 38} ? 1 : 0;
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
// FB.VI twin, and batch 2's Tempest V, in the Day Fighter Scheme, plain (owner, 2026-12-08, #289).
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
// The period ID marks they wore until #289 (none now): the Sky band, the stripes' black and white,
// and the Typhoon's and Tempest's UK yellow.
constexpr Rgb8 kStripeBlack{30, 30, 30};
constexpr Rgb8 kUkYellow{224, 176, 48};
bool p4_mark(Rgb8 c) {
    return c == kSky || c == kStripeBlack || c == kUkWhite || c == kUkYellow;
}
} // namespace

TEST_CASE("The Typhoon Ib, Spitfire IX, Mosquito FB.VI and Tempest V: Ocean Grey and Dark Green "
          "above, Medium Sea Grey underneath, plain") {
    for (const ModelId id : kUk1942) {
        CAPTURE(static_cast<int>(id));
        const auto m = airframe_model(id); // the paint (its insignia: tests below)
        const int cell = kCell * model_cells(id);
        const float mid = static_cast<float>(cell) * 0.5f;
        int coats = 0;
        std::vector<Block> structure;
        for (const Block& b : m) {
            // The scheme, the glass, the crew, the gun metal and the spinners (Sky, the Mosquito's
            // Ocean Grey, #294): nothing else, no ID marks (owner, 2026-12-08, #289).
            const bool known = b.colour == kOceanGrey || b.colour == kDarkGreen ||
                               b.colour == kMediumSeaGrey || b.colour == kGlassColour ||
                               b.colour == kLeatherColour || b.colour == kGunMetal || b.spinner;
            CHECK(known);
            CHECK_FALSE((p4_mark(b.colour) && !b.spinner));
            coats += coat_of(b, kMediumSeaGrey) ? 1 : 0;
            if (!b.detail) {
                structure.push_back(b);
            }
        }
        CHECK(coats >= 10);
        // The coats and the camouflage's patches are paint, off the damage wireframe.
        CHECK(top_wireframe(m).size() == top_wireframe(structure).size());
        // Seen from above in level flight the coats never show, not even as a stray pixel.
        int shown = 0;
        for (int h = 0; h < 32; ++h) {
            const Sprite s = render_model(m, Pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f}, cell,
                                          cell, mid, mid);
            for (const auto block : s.block) {
                shown += block >= 0 && coat_of(m[static_cast<std::size_t>(block)], kMediumSeaGrey)
                             ? 1
                             : 0;
            }
        }
        CHECK(shown == 0);
        // From above each wing shows the two upper colours; upside down, mostly Medium Sea Grey.
        const Sprite above = render_model(m, Pose{}, cell, cell, mid, mid);
        const Sprite below = render_model(m, Pose{0.0f, 0.0f, 180.0f}, cell, cell, mid, mid);
        for (const Part wing : {Part::LeftWing, Part::RightWing}) {
            CAPTURE(static_cast<int>(wing));
            std::vector<Rgb8> camo;
            for (const auto block : above.block) {
                const Block* b = block >= 0 ? &m[static_cast<std::size_t>(block)] : nullptr;
                if (b == nullptr || b->part != wing || b->colour == kMediumSeaGrey ||
                    b->colour == kGunMetal) {
                    continue;
                }
                if (std::none_of(camo.begin(), camo.end(),
                                 [b](Rgb8 k) { return k == b->colour; })) {
                    camo.push_back(b->colour);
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
            CHECK(under * 2 > drawn);
        }
    }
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

TEST_CASE("The Mosquito points its nose along its heading by its two spinners, and fits its double "
          "cell at every pose and size") {
    const auto m = plane_model(ModelId::Mosquito);
    std::vector<Block> spinners;
    for (const Block& b : m) {
        if (b.spinner) {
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
                        static_cast<float>(canvas) * 0.5f, kAllParts, {}, {},
                        Drawn{.scale = static_cast<float>(step) / 8.0f});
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
TEST_CASE("The Tempest V takes two cells") {
    CHECK(model_cells(ModelId::Tempest5) == 2); // 15.8 u to a tip, past a fighter's cell
    CHECK(wing_shape(ModelId::Tempest5).span == doctest::Approx(15.77f));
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
        for (const Block& b : airframe_model(want.id)) {
            spinners += b.spinner ? 1 : 0;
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

TEST_CASE("No fighter wears an ID mark: plain in its period finish, with its real spinners (#289, "
          "#294)") {
    // The owner's paint review (2026-12-08, #289): every fighter plain. Gone are the game's ID
    // marks (the US white nose, fin and tailplane bands; Germany's yellow noses, cowlings, rudders
    // and fins; the UK's red, white and blue rings) and the real theatre and unit marks (invasion
    // stripes, Sky bands, the UK yellow leading edges and cannon stripes, the ETO bands, the
    // Typhoon's black-and-white underwing stripes, the Fw 190F-8's 1944 East marks). The colours,
    // as they were in core/fighter.cpp. The airframe's paint carries none of them. The national
    // insignia (#294) aren't ID marks, though the pre-1938 RAF roundels share the old rings'
    // bright red, white and blue: they're the plates core/insignia lays on the surfaces after the
    // airframe's blocks, never a band round the body (tested with the insignia, below).
    constexpr Rgb8 kBandWhite{236, 236, 232};    // the US bands and the UK rings' white
    constexpr Rgb8 kIdYellow{232, 172, 32};      // RLM 04
    constexpr Rgb8 kRingRed{196, 36, 40};        // the UK rings' red
    constexpr Rgb8 kRingBlue{40, 62, 152};       // and blue
    constexpr Rgb8 kTheatreYellow{224, 176, 48}; // the UK's period yellow
    constexpr Rgb8 kUkStripeBlack{30, 30, 30};   // the UK's invasion and underwing stripes
    constexpr Rgb8 kUsBlack{34, 34, 32};         // the US invasion stripes
    constexpr Rgb8 kSkyBand{187, 201, 165};      // Sky: the 1940 undersides, never a band
    constexpr std::array<Rgb8, 7> kMarks{kBandWhite,     kIdYellow,      kRingRed, kRingBlue,
                                         kTheatreYellow, kUkStripeBlack, kUsBlack};
    // The four lines' fighters (design/aircraft_roster.md, design/japan.md), with their nation's
    // other tells: a German, UK or Japanese fighter has no yellow at all; only the RAF's
    // 1940 scheme (the Hurricane I, Spitfire I and Beaufighter IF) has Sky, as its undersides.
    enum class Nation { Us, De, Uk, Jp };
    struct Fighter {
        ModelId id;
        Nation nation;
    };
    constexpr std::array<Fighter, 48> kFighters{{
        {ModelId::P26, Nation::Us},         {ModelId::P12, Nation::Us},
        {ModelId::P36, Nation::Us},         {ModelId::P40, Nation::Us},
        {ModelId::P40E, Nation::Us},        {ModelId::Wildcat, Nation::Us},
        {ModelId::P38, Nation::Us},         {ModelId::P47, Nation::Us},
        {ModelId::Hellcat, Nation::Us},     {ModelId::P51B, Nation::Us},
        {ModelId::P51D, Nation::Us},        {ModelId::Corsair, Nation::Us},
        {ModelId::He51, Nation::De},        {ModelId::Ar65, Nation::De},
        {ModelId::Bf109, Nation::De},       {ModelId::Bf109E, Nation::De},
        {ModelId::Bf110, Nation::De},       {ModelId::Bf109F, Nation::De},
        {ModelId::Fw190, Nation::De},       {ModelId::Ju87, Nation::De},
        {ModelId::Bf109G, Nation::De},      {ModelId::Fw190A8, Nation::De},
        {ModelId::Fw190F8, Nation::De},     {ModelId::Fw190D9, Nation::De},
        {ModelId::Fury, Nation::Uk},        {ModelId::Gauntlet, Nation::Uk},
        {ModelId::Gladiator, Nation::Uk},   {ModelId::Hurricane, Nation::Uk},
        {ModelId::Spitfire, Nation::Uk},    {ModelId::Beaufighter, Nation::Uk},
        {ModelId::Hurricane2c, Nation::Uk}, {ModelId::Spitfire5b, Nation::Uk},
        {ModelId::Typhoon, Nation::Uk},     {ModelId::Spitfire9, Nation::Uk},
        {ModelId::Mosquito, Nation::Uk},    {ModelId::Tempest5, Nation::Uk},
        {ModelId::A2N, Nation::Jp},         {ModelId::Ki10, Nation::Jp},
        {ModelId::A5M, Nation::Jp},         {ModelId::Ki27, Nation::Jp},
        {ModelId::A6M2, Nation::Jp},        {ModelId::Ki43, Nation::Jp},
        {ModelId::Ki44, Nation::Jp},        {ModelId::Ki45, Nation::Jp},
        {ModelId::Ki61, Nation::Jp},        {ModelId::A6M5, Nation::Jp},
        {ModelId::Ki84, Nation::Jp},        {ModelId::N1K2, Nation::Jp},
    }};
    for (const Fighter& f : kFighters) {
        CAPTURE(static_cast<int>(f.id));
        const bool sky_scheme =
            f.id == ModelId::Hurricane || f.id == ModelId::Spitfire || f.id == ModelId::Beaufighter;
        int spinners = 0;
        const std::vector<Block> airframe = airframe_model(f.id);
        for (const Block& b : airframe) {
            CAPTURE(b.colour.r);
            CAPTURE(b.colour.g);
            CAPTURE(b.colour.b);
            // (The F4U-1D's black hub shares the stripes' black: a spinner isn't a mark.)
            for (const Rgb8 mark : kMarks) {
                CHECK((b.spinner || b.colour != mark));
            }
            // (Not on the US planes: the pre-war chrome yellow wings are their finish.)
            if (f.nation != Nation::Us) {
                CHECK_FALSE(yellow(b.colour));
            }
            // Sky: the 1940 scheme's undersides, and the 1941-44 spinners (#294).
            if (b.colour == kSkyBand && !b.spinner) {
                CHECK(sky_scheme);
            }
            spinners += b.spinner ? 1 : 0;
            CHECK_FALSE(b.plate);
        }
        // Its spinners: one on each nose, two on the twins, none in the game's red any more.
        const bool twin = f.id == ModelId::P38 || f.id == ModelId::Beaufighter ||
                          f.id == ModelId::Mosquito || f.id == ModelId::Bf110 ||
                          f.id == ModelId::Ki45;
        CHECK(spinners == (twin ? 2 : 1));
        for (const Block& b : airframe) {
            CHECK((!b.spinner || b.colour != kSpinnerColour));
        }
        // Everything the game adds to the airframe is an insignia's plate.
        const std::vector<Block> flown = plane_model(f.id);
        REQUIRE(flown.size() > airframe.size());
        for (std::size_t i = airframe.size(); i < flown.size(); ++i) {
            CHECK(flown[i].plate);
            CHECK(flown[i].detail);
        }
    }
}

TEST_CASE("The Bf 109F-4's and G-6's plain nose keeps a tall structure, its outline unchanged") {
    // #289: the nose is three coats (76 under the exhausts, the mottle, 74 on top). The mottled
    // band is the structure, so its upward faces, where a wreck's flames sit (core/wreck_fx.cpp),
    // reach near the cowling's top (0.91 u at the nose, 1.29 at the firewall), not buried in it.
    for (const ModelId id : {ModelId::Bf109F, ModelId::Bf109G}) {
        CAPTURE(static_cast<int>(id));
        float top = -100.0f;
        float lo_y = 100.0f;
        float hi_y = -100.0f;
        float half = 0.0f;
        for (const Block& b : plane_model(id)) {
            if (b.part != Part::Engine || b.detail || b.spinner) {
                continue;
            }
            for (const Vec3& c : b.corners) {
                top = std::max(top, c.z);
                lo_y = std::min(lo_y, c.y);
                hi_y = std::max(hi_y, c.y);
                half = std::max(half, std::abs(c.x));
            }
        }
        // Four fifths of the way up the firewall's section: -1.36 + 0.8 * 2.65.
        CHECK(top == doctest::Approx(0.76f).epsilon(0.01));
        // The plan outline as before: the nose from the firewall (y 5.4) to the spinner (10.09),
        // 1.02 u either side.
        CHECK(lo_y == doctest::Approx(5.4f));
        CHECK(hi_y == doctest::Approx(10.09f));
        CHECK(half == doctest::Approx(1.02f));
    }
}
