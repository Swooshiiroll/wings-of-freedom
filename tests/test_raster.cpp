#include "core/fighter.hpp"
#include "core/iso.hpp"
#include "core/raster.hpp"
#include "core/view_xf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

// A thin block's skeleton (#300, design/flight.md, Look): a block under a pixel across keeps a 1 px
// line through its middle in every pose, so gun barrels and struts don't come and go as a plane
// turns.

namespace {

constexpr Rgb8 kGrey{120, 124, 110};

// A gun barrel standing out of a wing, off the centre line: 0.3 u across, 3 u long.
std::vector<Block> barrel() {
    return {box(6.22f, 6.52f, -1.5f, 1.5f, -0.15f, 0.15f, kGrey, Part::RightWing)};
}

// Every baked pose: 32 headings, 9 pitches and 3 banks.
template <typename Each> void each_baked_pose(Each each) {
    for (int h = 0; h < kHeadings; ++h) {
        for (int p = -40; p <= 40; p += 10) {
            for (const float b : {-30.0f, 0.0f, 30.0f}) {
                each(Pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), b});
            }
        }
    }
}

// How many pixels show a block, and whether they're one run, each touching the next at a side or
// a corner.
struct Shown {
    int count = 0;
    bool one_run = false;
};

Shown shown(const Sprite& s) {
    std::vector<char> seen(s.block.size(), 0);
    std::vector<int> todo;
    Shown out;
    for (std::size_t i = 0; i < s.block.size(); ++i) {
        if (s.block[i] >= 0) {
            ++out.count;
            if (todo.empty()) {
                todo.push_back(static_cast<int>(i));
                seen[i] = 1;
            }
        }
    }
    int reached = 0;
    while (!todo.empty()) {
        const int i = todo.back();
        todo.pop_back();
        ++reached;
        const int x = i % s.w;
        const int y = i / s.w;
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const int nx = x + dx;
                const int ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= s.w || ny >= s.h) {
                    continue;
                }
                const auto n = static_cast<std::size_t>(ny * s.w + nx);
                if (seen[n] == 0 && s.block[n] >= 0) {
                    seen[n] = 1;
                    todo.push_back(static_cast<int>(n));
                }
            }
        }
    }
    out.one_run = out.count > 0 && reached == out.count;
    return out;
}

struct Px {
    float x = 0.0f;
    float y = 0.0f;
};

// A model point on the sprite, as the baker projects it (core/iso.hpp's view, the model's own
// height at kModelHeightPxPerU).
Px on_sprite(Vec3 p, const Pose& pose, float ox, float oy) {
    const Vec3 w = pose_point(p, pose);
    return {ox + std::numbers::sqrt2_v<float> * w.x,
            oy - 0.5f * std::numbers::sqrt2_v<float> * w.y - kModelHeightPxPerU * w.z};
}

// How far outside a block's outline on the sprite (the hull of its eight corners) point q lies,
// in pixels; 0 or less inside.
float outside_by(const std::array<Px, 8>& c, Px q) {
    float worst = -1e9f;
    for (std::size_t i = 0; i < 8; ++i) {
        for (std::size_t j = i + 1; j < 8; ++j) {
            const float ex = c[j].x - c[i].x;
            const float ey = c[j].y - c[i].y;
            const float len = std::sqrt(ex * ex + ey * ey);
            if (len < 1e-4f) {
                continue;
            }
            const auto side = [&](Px p) {
                return (ex * (p.y - c[i].y) - ey * (p.x - c[i].x)) / len;
            };
            float lo = 0.0f;
            float hi = 0.0f;
            for (const Px& p : c) {
                lo = std::min(lo, side(p));
                hi = std::max(hi, side(p));
            }
            // An edge of the hull: every corner on one side of it.
            if (lo >= -1e-4f) {
                worst = std::max(worst, -side(q));
            } else if (hi <= 1e-4f) {
                worst = std::max(worst, side(q));
            }
        }
    }
    return worst;
}

// How wide a block's outline is at its narrowest, in pixels.
float narrowest(const std::array<Px, 8>& c) {
    float least = 1e9f;
    for (std::size_t i = 0; i < 8; ++i) {
        for (std::size_t j = i + 1; j < 8; ++j) {
            const float ex = c[j].x - c[i].x;
            const float ey = c[j].y - c[i].y;
            const float len = std::sqrt(ex * ex + ey * ey);
            if (len < 1e-6f) {
                continue;
            }
            float lo = 0.0f;
            float hi = 0.0f;
            for (const Px& p : c) {
                const float s = (ex * (p.y - c[i].y) - ey * (p.x - c[i].x)) / len;
                lo = std::min(lo, s);
                hi = std::max(hi, s);
            }
            least = std::min(least, hi - lo);
        }
    }
    return least;
}

std::array<Px, 8> outline_of(const Block& b, const Pose& pose, float ox, float oy) {
    std::array<Px, 8> c{};
    for (std::size_t k = 0; k < 8; ++k) {
        c[k] = on_sprite(b.corners[k], pose, ox, oy);
    }
    return c;
}

} // namespace

TEST_CASE("A gun barrel shows as one line in every baked pose, at every size and sub-pixel place") {
    int poses = 0;
    int missing = 0;
    int broken = 0;
    for (int step = kMinSizeStep; step <= kMaxSizeStep; ++step) {
        // Drawn as the bake draws each size step: told by its own size, 0.3 u across.
        const Drawn drawn{.scale = static_cast<float>(step) / 8.0f};
        const std::vector<Block> m = scaled_model(barrel(), drawn.scale);
        // Big enough for the barrel at this size, wherever it turns.
        const int half =
            static_cast<int>(std::ceil(7.0f * static_cast<float>(step) / 8.0f * 1.5f)) + 3;
        each_baked_pose([&](const Pose& pose) {
            // The origin a tenth of a pixel over at a time, each way: every pair at full size, and
            // ten pairs that take each tenth once each way at the others.
            for (int fx = 0; fx < 10; ++fx) {
                for (int fy = 0; fy < 10; ++fy) {
                    if (step != kFullSizeStep && fy != (fx * 3 + step) % 10) {
                        continue;
                    }
                    const float ox = static_cast<float>(half) + 0.1f * static_cast<float>(fx);
                    const float oy = static_cast<float>(half) + 0.1f * static_cast<float>(fy);
                    const Shown s = shown(render_model(m, pose, 2 * half + 2, 2 * half + 2, ox, oy,
                                                       kAllParts, {}, {}, drawn));
                    ++poses;
                    if (s.count == 0) {
                        if (missing == 0) {
                            MESSAGE("missing: step " << step << " heading " << pose.heading_deg
                                                     << " pitch " << pose.pitch_deg << " bank "
                                                     << pose.bank_deg << " at +" << fx << "/10, +"
                                                     << fy << "/10");
                        }
                        ++missing;
                    } else if (!s.one_run) {
                        if (broken == 0) {
                            MESSAGE("broken: step " << step << " heading " << pose.heading_deg
                                                    << " pitch " << pose.pitch_deg << " bank "
                                                    << pose.bank_deg << " at +" << fx << "/10, +"
                                                    << fy << "/10");
                        }
                        ++broken;
                    }
                }
            }
        });
    }
    CHECK(poses == 32 * 9 * 3 * (100 + 10 * 10));
    CHECK(missing == 0);
    CHECK(broken == 0);
}

TEST_CASE("A gun barrel's shadow shows at every heading") {
    const std::vector<Block> m = barrel();
    int missing = 0;
    each_baked_pose([&](const Pose& pose) {
        const Sprite s = render_shadow(m, pose, 32, 32, 16.0f, 16.0f);
        const bool any = std::any_of(s.pixels.begin(), s.pixels.end(),
                                     [](std::uint32_t px) { return px == kShadow; });
        CHECK(std::all_of(s.pixels.begin(), s.pixels.end(),
                          [](std::uint32_t px) { return px == 0u || px == kShadow; }));
        missing += any ? 0 : 1;
    });
    CHECK(missing == 0);
}

TEST_CASE("A thin fin off the centre line shows seen edge-on, heading north or south") {
    // 0.3 u thick, 3 u of chord and 2.5 u high, out on a tailplane: no pixel centre falls inside
    // it, flying north or south.
    const std::vector<Block> fin{box(4.05f, 4.35f, -1.5f, 1.5f, 0.0f, 2.5f, kGrey, Part::Tail)};
    for (const int heading : {0, 16}) {
        CAPTURE(heading);
        const Sprite s = render_model(fin, Pose{static_cast<float>(heading) * 11.25f, 0.0f, 0.0f},
                                      48, 48, 24.0f, 24.0f);
        const Shown on = shown(s);
        CHECK(on.count >= 4); // about its 5 px of height
        CHECK(on.one_run);
    }
}

TEST_CASE("A thin block's line takes the colour of its face turned most to the eye") {
    // Flying north, the fin's faces cover no pixel centre, so all of it is the line: in the colour
    // of its back, which faces the eye, as a broad block's back is drawn.
    const std::vector<Block> fin{box(4.05f, 4.35f, -1.5f, 1.5f, 0.0f, 2.5f, kGrey, Part::Tail)};
    const std::vector<Block> broad{box(2.0f, 6.0f, -1.5f, 1.5f, 0.0f, 2.5f, kGrey, Part::Tail)};
    const Sprite thin = render_model_plain(fin, Pose{}, 48, 48, 24.0f, 24.0f);
    const Sprite wide = render_model_plain(broad, Pose{}, 48, 48, 24.0f, 24.0f);
    // The broad block's lowest pixel in its middle column is on its back.
    const int mid = static_cast<int>(24.0f + std::numbers::sqrt2_v<float> * 4.0f);
    std::uint32_t back = 0u;
    for (int y = 0; y < wide.h; ++y) {
        if (wide.block_at(mid, y) >= 0) {
            back = wide.at(mid, y);
        }
    }
    REQUIRE(back != 0u);
    int drawn = 0;
    for (int y = 0; y < thin.h; ++y) {
        for (int x = 0; x < thin.w; ++x) {
            if (thin.block_at(x, y) >= 0) {
                ++drawn;
                CHECK(thin.at(x, y) == back);
            }
        }
    }
    CHECK(drawn >= 4);
}

TEST_CASE("A dot of a block draws exactly one pixel") {
    // 0.3 u each way: under half a pixel, so it shows as the one pixel holding its middle.
    const std::vector<Block> dot{
        box(2.95f, 3.25f, -2.45f, -2.15f, 0.25f, 0.55f, kGrey, Part::Fuselage)};
    int wrong = 0;
    each_baked_pose([&](const Pose& pose) {
        for (int f = 0; f < 10; ++f) {
            const float at = 20.0f + 0.1f * static_cast<float>(f);
            const Sprite s =
                render_model(dot, pose, 40, 40, at, 20.0f + 0.07f * static_cast<float>(f));
            const Shown on = shown(s);
            if (on.count != 1) {
                if (wrong == 0) {
                    MESSAGE("heading " << pose.heading_deg << " pitch " << pose.pitch_deg
                                       << " bank " << pose.bank_deg << " +" << f
                                       << "/10: " << on.count << " px");
                }
                ++wrong;
            }
        }
    });
    CHECK(wrong == 0);
}

TEST_CASE("Nothing broad grows: no pixel's centre outside a broad block's outline") {
    // A broad block has no skeleton at all; a wing's skin, thin only in depth, gets one only where
    // it's seen edge-on (its outline under a pixel across), so wherever it's wider it draws only
    // what its faces cover.
    const Block broad = box(1.0f, 5.0f, -3.0f, 3.0f, -1.0f, 2.0f, kGrey, Part::Fuselage);
    const Block wing = box(1.5f, 7.5f, -2.0f, 2.0f, -0.15f, 0.15f, kGrey, Part::RightWing);
    int checked = 0;
    int grown = 0;
    int edge_on = 0;
    for (const Block& b : {broad, wing}) {
        for (int h = 0; h < kHeadings; h += 1) {
            for (int p = -40; p <= 40; p += 20) {
                for (const float bank : {-30.0f, 0.0f, 30.0f}) {
                    const Pose pose{static_cast<float>(h) * 11.25f, static_cast<float>(p), bank};
                    const float ox = 32.0f + 0.13f * static_cast<float>(h % 7);
                    const float oy = 32.0f + 0.29f * static_cast<float>(h % 3);
                    const std::array<Px, 8> c = outline_of(b, pose, ox, oy);
                    if (narrowest(c) < 1.0f) {
                        ++edge_on; // the wing's line, drawn by design
                        continue;
                    }
                    const Sprite s = render_model(std::vector<Block>{b}, pose, 64, 64, ox, oy);
                    for (int y = 0; y < s.h; ++y) {
                        for (int x = 0; x < s.w; ++x) {
                            if (s.block_at(x, y) < 0) {
                                continue;
                            }
                            ++checked;
                            const Px centre{static_cast<float>(x) + 0.5f,
                                            static_cast<float>(y) + 0.5f};
                            grown += outside_by(c, centre) > 1e-3f ? 1 : 0;
                        }
                    }
                }
            }
        }
    }
    CHECK(checked > 10000);
    CHECK(grown == 0);
    // The wing is seen edge-on heading east or west, banked 30 degrees toward the eye.
    CHECK(edge_on >= 2);
}

TEST_CASE("A wing's skin seen edge-on still shows, as a line") {
    // Heading east banked 30 degrees left (or west banked right), the eye looks along the wing.
    const std::vector<Block> wing{
        box(1.5f, 7.5f, -2.0f, 2.0f, -0.15f, 0.15f, kGrey, Part::RightWing)};
    for (const Pose& pose : {Pose{90.0f, 0.0f, -30.0f}, Pose{270.0f, 0.0f, 30.0f}}) {
        CAPTURE(pose.heading_deg);
        REQUIRE(narrowest(outline_of(wing[0], pose, 32.0f, 32.0f)) < 1.0f);
        const Shown on = shown(render_model(wing, pose, 64, 64, 32.0f, 32.0f));
        CHECK(on.count >= 5); // its 4 u of chord, across the sprite
        CHECK(on.one_run);
    }
}

TEST_CASE("An insignia's plate seen edge-on draws nothing: it's paint, never shape") {
    // As thick as the fin above (0.3 u, past the coats' 0.1 u, and not detail), so only its being
    // a plate keeps its line off: flying north, its faces cover no pixel centre.
    Block plate = box(4.05f, 4.35f, -1.5f, 1.5f, 0.0f, 2.5f, kGrey, Part::Tail);
    // Its broad faces (corners 0-3 and 4-7, as core/insignia lays a plate) are its x faces: box()
    // makes its ends along z, so reorder the corners to put them along x.
    const std::array<Vec3, 8> c = plate.corners;
    plate.corners = {c[0], c[3], c[7], c[4], c[1], c[2], c[6], c[5]};
    plate.plate = true;
    plate.detail = false;
    const Sprite s = render_model(std::vector<Block>{plate}, Pose{}, 48, 48, 24.0f, 24.0f);
    CHECK(shown(s).count == 0);
    // The same block as shape gets its line back.
    plate.plate = false;
    CHECK(shown(render_model(std::vector<Block>{plate}, Pose{}, 48, 48, 24.0f, 24.0f)).count >= 4);
}

TEST_CASE("Seen straight on, a plate is drawn by its broad faces only, and not where they're a "
          "sliver to the eye (#329)") {
    // A plate 0.3 u thick lying flat under a left wing, its broad faces up and down: from the side
    // those are edge-on, and its edges face the eye, 0.3 u tall at 8 px per u.
    Block plate = box(-3.0f, -1.0f, -1.0f, 1.0f, 0.0f, 0.3f, kGrey, Part::LeftWing);
    plate.plate = true;
    const auto side = [](const Block& b) {
        return shown(
            render_ortho(std::vector<Block>{b}, OrthoView::Side, 64, 64, 32.0f, 32.0f, 8.0f));
    };
    CHECK(side(plate).count == 0);
    // As shape its edges show; and as a fin mark's edges on the fin's outline do, its paint over
    // the fin's top and back (Block::edges: all four kept).
    Block shape = plate;
    shape.plate = false;
    CHECK(side(shape).count >= 30);
    Block kept = plate;
    kept.edges = 0x0f;
    CHECK(side(kept).count >= 30);

    // Turned toward the eye about the plane's long axis, as a lower wing's underside is by its
    // dihedral, it shows only once it's turned enough not to be a streak.
    const auto tipped = [&plate](float deg) {
        const float c = std::cos(deg * std::numbers::pi_v<float> / 180.0f);
        const float s = std::sin(deg * std::numbers::pi_v<float> / 180.0f);
        Block b = plate;
        for (Vec3& p : b.corners) {
            p = {p.x * c - p.z * s, p.y, p.x * s + p.z * c}; // its outer (left) edge lower
        }
        return b;
    };
    CHECK(side(tipped(5.0f)).count == 0);
    CHECK(side(tipped(30.0f)).count >= 30);
}

TEST_CASE("In the game's view, a plate's edges aren't drawn either, only its broad faces (#329)") {
    // A plate standing upright facing south (the side the eye looks at), made 3 u thick so its top
    // edge covers pixels at the game's scale (0.7 px per u north to south): that edge faces the
    // eye, which looks down from the south, as its broad face does.
    Block plate = box(-6.0f, 6.0f, -4.5f, -1.5f, -6.0f, 6.0f, kGrey, Part::Fuselage);
    // Its broad faces are corners 0-3 and 4-7 (the plate's own axis is y here): reorder the box
    // (ends along z) so its ends are along y, as core/insignia lays a mark on a side.
    const std::array<Vec3, 8> c = plate.corners;
    plate.corners = {c[0], c[1], c[5], c[4], c[3], c[2], c[6], c[7]};
    plate.plate = true;
    const Sprite drawn = render_model(std::vector<Block>{plate}, Pose{}, 64, 64, 32.0f, 32.0f);
    plate.plate = false;
    const Sprite shape = render_model(std::vector<Block>{plate}, Pose{}, 64, 64, 32.0f, 32.0f);
    // As a plate it shows its broad face alone: a row of pixels fewer than the block with its top.
    CHECK(shown(drawn).count > 100);
    CHECK(shown(drawn).count + 10 < shown(shape).count);
}

TEST_CASE("A thin block's line is depth-tested: hidden behind a broad block, none of it shows") {
    // A barrel behind a broad block nearer the eye (to the south and above), which covers it.
    const Block rod = box(1.0f, 1.3f, 0.0f, 3.0f, 0.0f, 0.3f, kGrey, Part::Fuselage);
    const Block wall = box(-2.0f, 4.0f, -4.0f, -1.0f, -1.0f, 4.0f, kGrey, Part::Fuselage);
    // On its own, the barrel shows as its line.
    REQUIRE(shown(render_model(std::vector<Block>{rod}, Pose{}, 48, 48, 24.0f, 24.0f)).count >= 2);
    for (const auto& model : {std::vector<Block>{wall, rod}, std::vector<Block>{rod, wall}}) {
        const Sprite s = render_model(model, Pose{}, 48, 48, 24.0f, 24.0f);
        const auto rod_id = static_cast<std::int16_t>(model[0] == rod ? 0 : 1);
        CHECK(std::none_of(s.block.begin(), s.block.end(),
                           [rod_id](std::int16_t b) { return b == rod_id; }));
    }
}

TEST_CASE(
    "A thin block's line takes the wing's wear: gone where it's torn, holed where it's holed") {
    // A barrel along the span, the right wing's only block, so it sets the wing's span (8.5 u) and
    // chord. Flying north its faces cover no pixel centre (its outline lies between rows 23 and
    // 24), so what shows is its line, along row 23: one pixel a column.
    const std::vector<Block> barrel_wing{
        box(0.5f, 8.5f, -0.15f, 0.15f, -0.15f, 0.15f, kGrey, Part::RightWing)};
    const Sprite whole = render_model(barrel_wing, Pose{}, 48, 48, 24.0f, 23.95f);
    const Sprite worn =
        render_model(barrel_wing, Pose{}, 48, 48, 24.0f, 23.95f, kAllParts, WingWear{0, 3});
    // A hole a third of the way out (x 3.2 u, column 28), and the tip torn away (x 8.1 u,
    // column 35).
    REQUIRE(whole.block_at(28, 23) == 0);
    REQUIRE(whole.block_at(35, 23) == 0);
    CHECK(whole.at(28, 23) != kHole);
    CHECK(worn.at(28, 23) == kHole);
    CHECK(worn.block_at(35, 23) == -1);
    // The shadow loses the torn tip too, and shows no hole.
    const Sprite whole_shadow = render_shadow(barrel_wing, Pose{}, 48, 48, 24.0f, 23.95f);
    const Sprite worn_shadow =
        render_shadow(barrel_wing, Pose{}, 48, 48, 24.0f, 23.95f, kAllParts, WingWear{0, 3});
    CHECK(std::all_of(worn_shadow.pixels.begin(), worn_shadow.pixels.end(),
                      [](std::uint32_t px) { return px == 0u || px == kShadow; }));
    CHECK(std::count(worn_shadow.pixels.begin(), worn_shadow.pixels.end(), kShadow) <
          std::count(whole_shadow.pixels.begin(), whole_shadow.pixels.end(), kShadow));
}

TEST_CASE("A thin block's line takes the fire as the faces do, and its shadow is only shadow") {
    // The engine's only block, so its fire covers all of it; flying north its faces cover no
    // pixel centre, so what shows is its line. Scorched, not burning: a burning engine's tongues
    // of flame are drawn over its own skin, and would hide the line; the scorch is the same
    // fire's paint on the skin.
    const std::vector<Block> engine{
        box(6.22f, 6.52f, -1.5f, 1.5f, -0.15f, 0.15f, kGrey, Part::Engine)};
    const auto line_pixels = [](const Sprite& s) {
        std::vector<std::uint32_t> out;
        for (int y = 0; y < s.h; ++y) {
            for (int x = 0; x < s.w; ++x) {
                if (s.block_at(x, y) == 0) {
                    out.push_back(s.at(x, y));
                }
            }
        }
        return out;
    };
    const std::vector<std::uint32_t> clean =
        line_pixels(render_model(engine, Pose{}, 48, 48, 24.0f, 24.0f));
    REQUIRE(!clean.empty());
    CHECK(std::count(clean.begin(), clean.end(), kSoot) == 0);
    int sooty = 0;
    for (std::uint8_t scorch = 1; scorch <= 4; ++scorch) {
        BurnLook burn;
        burn.engine[0].scorch = scorch;
        const std::vector<std::uint32_t> line =
            line_pixels(render_model(engine, Pose{}, 48, 48, 24.0f, 24.0f, kAllParts, {}, burn));
        CHECK(line.size() == clean.size());
        sooty += static_cast<int>(std::count(line.begin(), line.end(), kSoot));
    }
    CHECK(sooty >= 1);
    const Sprite shadow = render_shadow(engine, Pose{}, 48, 48, 24.0f, 24.0f);
    CHECK(std::count(shadow.pixels.begin(), shadow.pixels.end(), kShadow) >= 1);
    CHECK(std::all_of(shadow.pixels.begin(), shadow.pixels.end(),
                      [](std::uint32_t px) { return px == 0u || px == kShadow; }));
}

TEST_CASE("A coat of paint keeps no line at any size; a thin part built as paint keeps its own") {
    // A coat a hair thick (core/fighter's kCoat, 0.05 u) on a wing, seen edge-on: its faces cover
    // no pixel centre, and as paint it keeps no line, which would only show as a stray pixel of its
    // colour at the wing's outline (#300, the owner's decision of 2026-12-09).
    Block coat = box(1.5f, 7.5f, -2.0f, 2.0f, -0.025f, 0.025f, kGrey, Part::RightWing);
    coat.detail = true;
    const Pose edge_on{90.0f, 0.0f, -30.0f};
    for (const float scale : {0.25f, 1.0f, 1.5f}) {
        CAPTURE(scale);
        const std::vector<Block> m = scaled_model({coat}, scale);
        CHECK(shown(render_model(m, edge_on, 64, 64, 32.0f, 32.0f, kAllParts, {}, {},
                                 Drawn{.scale = scale}))
                  .count == 0);
        // As shape, the same block keeps its line.
        std::vector<Block> shape = m;
        shape[0].detail = false;
        CHECK(shown(render_model(shape, edge_on, 64, 64, 32.0f, 32.0f, kAllParts, {}, {},
                                 Drawn{.scale = scale}))
                  .count >= 1);
    }
    // A barrel built as paint, 0.12 u across (the P-47D's .50s): told by its own size, it keeps
    // its line at three quarters size and smaller too, where it's under 0.1 u as drawn.
    Block fifty = box(6.31f, 6.43f, -1.0f, 1.0f, -0.06f, 0.06f, kGrey, Part::RightWing);
    fifty.detail = true;
    for (const int step : {kMinSizeStep, 4, 6}) {
        CAPTURE(step);
        const float scale = static_cast<float>(step) / 8.0f;
        const std::vector<Block> m = scaled_model({fifty}, scale);
        int missing = 0;
        each_baked_pose([&](const Pose& pose) {
            const Sprite s = render_model(m, pose, 32, 32, 16.0f, 16.0f, kAllParts, {}, {},
                                          Drawn{.scale = scale});
            missing += shown(s).one_run ? 0 : 1;
        });
        CHECK(missing == 0);
    }
}

TEST_CASE("A block thin only at the size it's drawn keeps no line: only real thin parts do") {
    // 2 u thick on the full-size plane, a quarter size it's 0.5 u (0.7 px across, covering no
    // pixel centre flying north). Told at its own size it isn't thin, so it's drawn as before #300:
    // by its faces alone, here nothing (the owner's decision of 2026-12-09).
    const Block broad = box(24.76f, 26.76f, -6.0f, 6.0f, -1.0f, 1.0f, kGrey, Part::RightWing);
    const std::vector<Block> quarter = scaled_model({broad}, 0.25f);
    CHECK(shown(render_model(quarter, Pose{}, 48, 48, 24.0f, 24.0f, kAllParts, {}, {},
                             Drawn{.scale = 0.25f}))
              .count == 0);
    // The same 0.5 u block, as thin on its own plane, keeps its line.
    CHECK(shown(render_model(quarter, Pose{}, 48, 48, 24.0f, 24.0f)).count >= 2);
}

TEST_CASE("At a distant size, a thin block gets a line only where it would drop out at full size") {
    // 0.8 u thick on the full-size plane (so thin), 0.2 u at a quarter size. Flying north its
    // outline is 0.28 px across as drawn: under a pixel, but over the quarter pixel it would be at
    // full size (1.13 px there), so it isn't one that drops out, and gets no line; placed so its
    // faces cover no pixel centre, it draws nothing, as before #300 (the owner, 2026-12-09).
    const Block slab = box(24.89f, 25.69f, -6.0f, 6.0f, 0.0f, 4.0f, kGrey, Part::Tail);
    const std::vector<Block> quarter = scaled_model({slab}, 0.25f);
    const std::array<Px, 8> outline = outline_of(quarter[0], Pose{}, 24.0f, 24.0f);
    REQUIRE(narrowest(outline) > 0.25f);
    REQUIRE(narrowest(outline) < 1.0f);
    CHECK(shown(render_model(quarter, Pose{}, 48, 48, 24.0f, 24.0f, kAllParts, {}, {},
                             Drawn{.scale = 0.25f}))
              .count == 0);
    // Gated as drawn at its own size, it would get one.
    CHECK(shown(render_model(quarter, Pose{}, 48, 48, 24.0f, 24.0f)).count >= 2);
}

TEST_CASE("Above full size nothing fattens: a block a pixel or more across as drawn gets no line") {
    // A fin 0.6 u thick on the full-size plane (so thin), drawn 1.5 times as big: flying north its
    // outline is about 1.27 px across, under the 1.5 px a full-size pixel would be there, but not
    // under a pixel as drawn, so it's drawn exactly as without skeletons (the owner, 2026-12-09).
    const Block fin = box(4.0f, 4.6f, -1.5f, 1.5f, 0.0f, 2.5f, kGrey, Part::Tail);
    const std::vector<Block> big = scaled_model({fin}, 1.5f);
    const std::array<Px, 8> outline = outline_of(big[0], Pose{}, 32.0f, 32.0f);
    REQUIRE(narrowest(outline) > 1.0f);
    REQUIRE(narrowest(outline) < 1.5f);
    const Sprite with =
        render_model(big, Pose{}, 64, 64, 32.0f, 32.0f, kAllParts, {}, {}, Drawn{.scale = 1.5f});
    const Sprite without = render_model(big, Pose{}, 64, 64, 32.0f, 32.0f, kAllParts, {}, {},
                                        Drawn{.scale = 1.5f, .skeletons = false});
    CHECK(with.pixels == without.pixels);
    CHECK(with.block == without.block);
}

TEST_CASE("Drawn without skeletons, a sub-pixel rod is drawn as before #300") {
    // The barrel flying north covers no pixel centre: without its skeleton it draws nothing, as
    // everything was drawn before #300 (the bombs until #305).
    const std::vector<Block> rod = barrel();
    const Drawn no_skeletons{.skeletons = false};
    CHECK(shown(render_model(rod, Pose{}, 48, 48, 24.0f, 24.0f, kAllParts, {}, {}, no_skeletons))
              .count == 0);
    CHECK(shown(render_model_plain(rod, Pose{}, 48, 48, 24.0f, 24.0f, no_skeletons)).count == 0);
    const Sprite shadow =
        render_shadow(rod, Pose{}, 48, 48, 24.0f, 24.0f, kAllParts, {}, no_skeletons);
    CHECK(std::count(shadow.pixels.begin(), shadow.pixels.end(), kShadow) == 0);
    // With them, it keeps its line.
    CHECK(shown(render_model(rod, Pose{}, 48, 48, 24.0f, 24.0f)).count >= 2);
    CHECK(shown(render_model_plain(rod, Pose{}, 48, 48, 24.0f, 24.0f)).count >= 2);
}
