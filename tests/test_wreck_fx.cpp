#include "core/wreck_fx.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <doctest/doctest.h>

#include "core/blast_fx.hpp"
#include "core/crash_sheet.hpp"
#include "core/fighter.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"
#include "core/wreck.hpp"

using namespace wof;

namespace {

int red(Colour c) {
    return static_cast<int>((c >> 16u) & 0xffu);
}
int green(Colour c) {
    return static_cast<int>((c >> 8u) & 0xffu);
}
int blue(Colour c) {
    return static_cast<int>(c & 0xffu);
}
int lum(Colour c) {
    return red(c) + green(c) + blue(c);
}

bool same_pixels(const Picture& a, const Picture& b) {
    return a.w == b.w && a.h == b.h && a.pixels == b.pixels;
}

// A wreck and its flame sites, heading north (so its frame is the world's: x east, y north).
struct Burning {
    Wreck wreck;
    std::vector<FlameSite> sites;
};
Burning burning(PlaneId id, WreckLook look, std::uint32_t seed) {
    Burning b;
    b.wreck = wreck_of(id, look, kAllParts, seed);
    b.sites = wreck_flame_sites(b.wreck, seed);
    return b;
}

float tallest(const WreckFire& f) {
    float most = 0.0f;
    for (const WreckFlame& flame : f.flames) {
        most = std::max(most, flame.height_u);
    }
    return most;
}

int fire_pixel_count(const WreckFire& f) {
    int n = 0;
    wreck_fire_pixels(f, 200, 200, 1.0f, [&](int, int, Colour) { ++n; });
    return n;
}

int smoke_pixel_count(const BlastShape& s) {
    int n = 0;
    blast_pixels(s, 200, 300, 1.0f, 0, 0, [&](int, int, Colour) { ++n; });
    return n;
}

} // namespace

TEST_CASE("A wreck's extent: its footprint's middle, how far it reaches and its top") {
    const Wreck w = wreck_of(PlaneId::P26A, WreckLook::Shallow, kAllParts, 3);
    const WreckExtent e = wreck_extent(w);
    CHECK(e.reach_u > 8.0f);
    CHECK(e.reach_u < 20.0f);
    CHECK(e.top_u > 1.0f);
    for (const Block& b : w.blocks) {
        for (const Vec3& c : b.corners) {
            CHECK(std::hypot(c.x - e.mx, c.y - e.my) <= e.reach_u + 1e-4f);
            CHECK(c.z <= e.top_u + 1e-4f);
        }
    }
    // A bomber's reaches further than a fighter's.
    CHECK(wreck_extent(wreck_of(PlaneId::B10B, WreckLook::Shallow, kAllParts, 3)).reach_u >
          1.5f * e.reach_u);
    CHECK(wreck_extent(Wreck{}).reach_u == 0.0f);
}

TEST_CASE("The burnt patch covers the wreck's footprint and stops short of the bits") {
    const PlaneType& t = plane_type(PlaneId::P26A);
    const std::vector<Block> model = plane_model(t.model);
    for (const float angle : {70.0f, 35.0f, 5.0f}) {
        for (const float heading : {0.0f, 120.0f, 250.0f}) {
            CAPTURE(angle);
            CAPTURE(heading);
            const WreckLook look = wreck_look(angle);
            const Wreck w = crumple(model, look, kAllParts, 9, t.jet);
            const auto bits = wreck_bits(model, t.jet, look, angle, heading, 9);
            const WreckExtent e = wreck_extent(w);
            const WreckPatch p = wreck_patch(w, heading, bits);
            CHECK(p.radius_u <= e.reach_u + kPatchMarginU + 1e-4f);
            CHECK(p.radius_u >= kPatchLeast * e.reach_u - 1e-4f);
            // Its middle is the footprint's, turned to the heading.
            CHECK(std::hypot(p.dx, p.dy) == doctest::Approx(std::hypot(e.mx, e.my)).epsilon(0.01));
            // The bits lie on clean ground, past its soot and burnt earth, unless it would have
            // to shrink below most of the wreck.
            if (p.radius_u > kPatchLeast * e.reach_u + 1e-3f) {
                for (const WreckBit& b : bits) {
                    CHECK(std::hypot(b.dx - p.dx, b.dy - p.dy) >=
                          kPatchBitsFrom * p.radius_u + kPatchBitClearU - 0.01f);
                }
            }
        }
    }
    // A steep wreck has no bits, so its patch is the footprint and the margin.
    const Wreck steep = crumple(model, WreckLook::Steep, kAllParts, 9, t.jet);
    CHECK(wreck_patch(steep, 0.0f, {}).radius_u ==
          doctest::Approx(wreck_extent(steep).reach_u + kPatchMarginU));
    // A shallow crash's trail starts well clear, so its patch keeps its full size.
    const Wreck shallow = crumple(model, WreckLook::Shallow, kAllParts, 9, t.jet);
    const auto trail = wreck_bits(model, t.jet, WreckLook::Shallow, 2.0f, 0.0f, 9);
    CHECK(wreck_patch(shallow, 0.0f, trail).radius_u >= wreck_extent(shallow).reach_u);
}

TEST_CASE("The patch picture repeats by seed, differs between seeds and stays inside its radius") {
    for (const float r : {9.0f, 14.0f, 27.0f}) {
        CAPTURE(r);
        const Picture a = wreck_patch_picture(r, 5);
        const Picture b = wreck_patch_picture(r, 5);
        const Picture c = wreck_patch_picture(r, 6);
        CHECK(same_pixels(a, b));
        CHECK(!same_pixels(a, c));
        const int half_w = a.w / 2;
        const int half_h = a.h / 2;
        double dark_sum = 0.0;
        int dark_n = 0;
        double edge_sum = 0.0;
        int edge_n = 0;
        int drawn = 0;
        for (int y = 0; y < a.h; ++y) {
            for (int x = 0; x < a.w; ++x) {
                const Colour px =
                    a.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(a.w) +
                             static_cast<std::size_t>(x)];
                if ((px >> 24u) == 0u) {
                    continue;
                }
                CHECK((px >> 24u) == 0xffu); // whole or clear
                ++drawn;
                // The ground point under it, as a share of the radius.
                const float gx = static_cast<float>(x - half_w) / 1.41421356f;
                const float gy = static_cast<float>(y - half_h) * 1.41421356f;
                const float s = std::hypot(gx, gy) / r;
                CHECK(s <= 1.0f + 1e-4f); // nothing beyond its radius
                if (s < 0.3f) {
                    dark_sum += lum(px);
                    ++dark_n;
                } else if (s > 0.7f) {
                    edge_sum += lum(px);
                    ++edge_n;
                }
            }
        }
        CHECK(drawn > 30);
        REQUIRE(dark_n > 0);
        REQUIRE(edge_n > 0);
        // The middle is darker than the edge, and solid where the edge is broken.
        CHECK(dark_sum / dark_n < edge_sum / edge_n);
        CHECK(dark_sum / dark_n < 120.0);
    }
}

TEST_CASE("The crash's blast is a bomb's, scaled by the plane's size") {
    CHECK(crash_blast_radius(1.0f) == doctest::Approx(16.0f));
    CHECK(crash_blast_radius(plane_type(PlaneId::B10B).size) == doctest::Approx(32.0f));
    CHECK(crash_blast_radius(2.0f) > crash_blast_radius(1.0f));
    CHECK(!blast_shape(crash_blast_radius(1.0f), 0.3f, 4).empty());
}

TEST_CASE("Flame sites spread over the wreck, starting at the engines") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::B10B, PlaneId::He111B2}) {
        for (const WreckLook look : {WreckLook::Steep, WreckLook::Middle, WreckLook::Shallow}) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(static_cast<int>(look));
            const Burning b = burning(id, look, 21);
            REQUIRE(b.sites.size() >= 6u);
            int at_engine = 0;
            for (const FlameSite& s : b.sites) {
                CHECK(s.share >= 0.0f);
                CHECK(s.share <= 1.0f);
                CHECK(s.at.z >= 0.0f);
                at_engine += s.share == 0.0f ? 1 : 0;
            }
            CHECK(at_engine == 3 * b.wreck.fires); // three across each engine
            CHECK(std::any_of(b.sites.begin(), b.sites.end(),
                              [](const FlameSite& s) { return s.share > 0.9f; }));
        }
    }
    // Repeatable.
    const Burning a = burning(PlaneId::B10B, WreckLook::Middle, 4);
    const Burning a2 = burning(PlaneId::B10B, WreckLook::Middle, 4);
    REQUIRE(a.sites.size() == a2.sites.size());
    for (std::size_t i = 0; i < a.sites.size(); ++i) {
        CHECK(a.sites[i].at.x == a2.sites[i].at.x);
        CHECK(a.sites[i].size_u == a2.sites[i].size_u);
    }
}

TEST_CASE("The fire starts at the engines and covers the whole wreck by 10 s") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        for (const WreckLook look : {WreckLook::Middle, WreckLook::Shallow}) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(static_cast<int>(look));
            const Burning b = burning(id, look, 7);
            // At first only near the engines: every flame's foot is close to one.
            const WreckFire first = wreck_fire(b.sites, 0.0f, 0.5f, 0.0f, 7);
            CHECK(first.stage == 1);
            REQUIRE(!first.empty());
            const WreckExtent e = wreck_extent(b.wreck);
            for (const WreckFlame& f : first.flames) {
                float nearest = 1e9f;
                for (int i = 0; i < b.wreck.fires; ++i) {
                    const Vec3 at = b.wreck.fire[static_cast<std::size_t>(i)];
                    nearest = std::min(nearest, std::hypot(f.dx - at.x, f.dy - at.y));
                }
                CHECK(nearest < 0.45f * e.reach_u);
            }
            // Both engines of a twin.
            for (int i = 0; i < b.wreck.fires; ++i) {
                const Vec3 at = b.wreck.fire[static_cast<std::size_t>(i)];
                CHECK(
                    std::any_of(first.flames.begin(), first.flames.end(), [&](const WreckFlame& f) {
                        return std::hypot(f.dx - at.x, f.dy - at.y) < 4.0f;
                    }));
            }
            // It spreads at 3 and 6 s, and is everywhere at 10 s.
            const WreckFire at3 = wreck_fire(b.sites, 0.0f, 3.0f, 0.0f, 7);
            const WreckFire at6 = wreck_fire(b.sites, 0.0f, 6.0f, 0.0f, 7);
            const WreckFire at10 = wreck_fire(b.sites, 0.0f, 10.0f, 0.0f, 7);
            CHECK(at3.stage == 2);
            CHECK(at6.stage == 3);
            CHECK(at10.stage == 4);
            CHECK(first.flames.size() < at3.flames.size());
            CHECK(at3.flames.size() < at6.flames.size());
            CHECK(at6.flames.size() < at10.flames.size());
            CHECK(at10.reach >= 1.0f);
            CHECK(at10.flames.size() == b.sites.size());
            // Every block of the wreck has a flame on it or close by.
            for (const Block& blk : b.wreck.blocks) {
                if (blk.detail) {
                    continue;
                }
                Vec3 c{};
                for (const Vec3& k : blk.corners) {
                    c = {c.x + k.x / 8.0f, c.y + k.y / 8.0f, c.z + k.z / 8.0f};
                }
                float nearest = 1e9f;
                for (const WreckFlame& f : at10.flames) {
                    nearest = std::min(nearest, std::hypot(f.dx - c.x, f.dy - c.y));
                }
                CHECK(nearest < 0.5f * e.reach_u);
            }
        }
    }
}

TEST_CASE("The flames rise above the wreck's top at full burn") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        for (const float heading : {0.0f, 120.0f, 230.0f}) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(heading);
            const Burning b = burning(id, WreckLook::Shallow, 11);
            constexpr int kW = 300;
            constexpr int kH = 300;
            constexpr int kOx = 150;
            constexpr int kOy = 200;
            const Sprite s = render_model(b.wreck.blocks, wreck_pose(heading), kW, kH,
                                          static_cast<float>(kOx), static_cast<float>(kOy));
            // The wreck's top pixel in each column.
            std::array<int, kW> column_top{};
            for (int x = 0; x < kW; ++x) {
                column_top[static_cast<std::size_t>(x)] = kH;
                for (int y = 0; y < kH; ++y) {
                    if ((s.at(x, y) >> 24u) != 0u) {
                        column_top[static_cast<std::size_t>(x)] = y;
                        break;
                    }
                }
            }
            int above = 0;
            const WreckFire f = wreck_fire(b.sites, heading, 40.0f, 0.0f, 11);
            wreck_fire_pixels(f, kOx, kOy, 1.0f, [&](int x, int y, Colour c) {
                // Flame colours only, opaque.
                CHECK((c == kFlameHot || c == kFlameMid || c == kFlameLow));
                REQUIRE(x >= 0);
                REQUIRE(x < kW);
                above += y < column_top[static_cast<std::size_t>(x)] ? 1 : 0;
            });
            // Flames stand clear above the wreck's outline...
            CHECK(above >= 10);
            // ...and their tops above its highest point.
            float flame_top = 0.0f;
            for (const WreckFlame& flame : f.flames) {
                flame_top = std::max(flame_top, flame.dz + flame.height_u);
            }
            CHECK(flame_top > wreck_extent(b.wreck).top_u);
            // And every tongue stands upright: its pixels are above its foot.
            for (const WreckFlame& flame : f.flames) {
                const ScreenPt at = to_screen(flame.dx, flame.dy);
                const int foot =
                    kOy + static_cast<int>(std::lround(at.y - flame.dz * kModelHeightPxPerU));
                flame_pixels(flame, kOx, kOy, 1.0f, [&](int, int y, Colour) { CHECK(y <= foot); });
            }
        }
    }
}

TEST_CASE("The fire burns fully, shrinks all around in its last 30 s and is out at 120 s") {
    CHECK(kWreckFireS == 120.0f);
    CHECK(kWreckDyingS == 30.0f);
    CHECK(wreck_fire_strength(0.0f) == 1.0f);
    CHECK(wreck_fire_strength(90.0f) == 1.0f);
    CHECK(wreck_fire_strength(105.0f) == doctest::Approx(0.5f));
    CHECK(wreck_fire_strength(120.0f) == 0.0f);
    CHECK(wreck_fire_strength(-1.0f) == 0.0f);
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        CAPTURE(static_cast<int>(id));
        const Burning b = burning(id, WreckLook::Middle, 13);
        // Every whole second shows the same flicker frame (12 frames a second, 4 to a cycle), so
        // second by second only the dying down changes the flames.
        float last_tall = 1e9f;
        float last_area = 1e9f;
        std::size_t last_count = b.sites.size() + 1;
        for (int second = 90; second < 120; ++second) {
            CAPTURE(second);
            const WreckFire f = wreck_fire(b.sites, 0.0f, static_cast<float>(second), 0.0f, 13);
            float area = 0.0f;
            for (const WreckFlame& flame : f.flames) {
                area += flame.height_u * flame.width_u;
            }
            CHECK(tallest(f) <= last_tall + 1e-4f);
            CHECK(area <= last_area + 1e-4f);
            CHECK(f.flames.size() <= last_count);
            last_tall = tallest(f);
            last_area = area;
            last_count = f.flames.size();
        }
        // In pixels too, well apart.
        const int at95 = fire_pixel_count(wreck_fire(b.sites, 0.0f, 95.0f, 0.0f, 13));
        const int at105 = fire_pixel_count(wreck_fire(b.sites, 0.0f, 105.0f, 0.0f, 13));
        const int at115 = fire_pixel_count(wreck_fire(b.sites, 0.0f, 115.0f, 0.0f, 13));
        CHECK(at105 < at95);
        CHECK(at115 < at105);
        // Everywhere at once: at 100 s every site still burns, only smaller.
        const WreckFire full = wreck_fire(b.sites, 0.0f, 60.0f, 0.0f, 13);
        const WreckFire dying = wreck_fire(b.sites, 0.0f, 100.0f, 0.0f, 13);
        CHECK(dying.flames.size() == full.flames.size());
        CHECK(tallest(dying) < tallest(full));
        CHECK(!wreck_fire(b.sites, 0.0f, 116.0f, 0.0f, 13).empty()); // the last little flames
        CHECK(wreck_fire(b.sites, 0.0f, 120.0f, 0.0f, 13).empty());
        CHECK(wreck_fire(b.sites, 0.0f, 130.0f, 0.0f, 13).empty());
    }
}

TEST_CASE("A plane already burning in the air lands at the stage it had reached") {
    const Burning b = burning(PlaneId::P26A, WreckLook::Shallow, 2);
    CHECK(wreck_fire(b.sites, 0.0f, 0.0f, 0.0f, 2).stage == 1);
    CHECK(wreck_fire(b.sites, 0.0f, 0.0f, 8.0f, 2).stage == 3); // 8 s: the 6 s stage
    CHECK(wreck_fire(b.sites, 0.0f, 2.0f, 8.0f, 2).stage == 4);
    CHECK(wreck_fire(b.sites, 0.0f, 0.0f, 8.0f, 2).flames.size() >
          wreck_fire(b.sites, 0.0f, 0.0f, 0.0f, 2).flames.size());
    // It still goes out two minutes after it landed.
    CHECK(wreck_fire(b.sites, 0.0f, 120.0f, 8.0f, 2).empty());
}

TEST_CASE("The fire repeats from its seed and flickers frame to frame") {
    const Burning b = burning(PlaneId::B10B, WreckLook::Shallow, 3);
    const WreckFire a = wreck_fire(b.sites, 45.0f, 30.0f, 0.0f, 3);
    const WreckFire a2 = wreck_fire(b.sites, 45.0f, 30.0f, 0.0f, 3);
    const WreckFire other = wreck_fire(b.sites, 45.0f, 30.0f, 0.0f, 4);
    const WreckFire next = wreck_fire(b.sites, 45.0f, 30.0f + 1.0f / kWreckFlameFps, 0.0f, 3);
    REQUIRE(a.flames.size() == a2.flames.size());
    for (std::size_t i = 0; i < a.flames.size(); ++i) {
        CHECK(a.flames[i].dx == a2.flames[i].dx);
        CHECK(a.flames[i].height_u == a2.flames[i].height_u);
    }
    const auto heights = [](const WreckFire& f) {
        std::vector<float> h;
        for (const WreckFlame& flame : f.flames) {
            h.push_back(flame.height_u);
        }
        return h;
    };
    CHECK(heights(a) != heights(other));
    CHECK(heights(a) != heights(next));
    // Four frames, then it repeats.
    const WreckFire cycle = wreck_fire(
        b.sites, 45.0f, 30.0f + static_cast<float>(kFlameFrames) / kWreckFlameFps, 0.0f, 3);
    CHECK(heights(a) == heights(cycle));
    // The same fire painted on a canvas.
    Canvas c(300, 300);
    c.clear(rgb(0, 0, 0));
    paint_wreck_fire(c, a, 150, 200, 1.0f);
    int lit = 0;
    for (const Colour px : c.pixels()) {
        lit += px != rgb(0, 0, 0) ? 1 : 0;
    }
    CHECK(lit > 50);
    CHECK(lit <= fire_pixel_count(a)); // where tongues overlap, a pixel is painted twice
}

TEST_CASE("The smoke is a black column, there until near five minutes, thinning at the end") {
    const float reach = 12.0f;
    const float top = 5.0f;
    CHECK(kWreckSmokeS == 300.0f);
    CHECK(wreck_smoke_top_u(12.0f) == doctest::Approx(55.2f));
    CHECK(wreck_smoke_top_u(23.0f) > wreck_smoke_top_u(12.0f));
    for (const float age : {5.0f, 60.0f, 150.0f, 270.0f, 289.0f}) {
        CAPTURE(age);
        const BlastShape s = wreck_smoke(reach, top, age, 9);
        REQUIRE(!s.empty());
        for (const BlastPuff& p : s.puffs) {
            // Black: every channel dark.
            CHECK(red(p.light) <= 70);
            CHECK(green(p.light) <= 70);
            CHECK(blue(p.light) <= 70);
            CHECK(red(p.dark) <= 40);
            CHECK(p.dz > 0.0f);
            CHECK(p.dz <= wreck_smoke_top_u(reach) + 0.01f);
        }
    }
    CHECK(wreck_smoke(reach, top, kWreckSmokeS, 9).empty());
    CHECK(wreck_smoke(reach, top, 400.0f, 9).empty());
    CHECK(wreck_smoke(reach, top, -1.0f, 9).empty());
    // A tall column once it has built up: its puffs reach most of the way to its top.
    float highest = 0.0f;
    for (const BlastPuff& p : wreck_smoke(reach, top, 60.0f, 9).puffs) {
        highest = std::max(highest, p.dz);
    }
    CHECK(highest > 0.85f * wreck_smoke_top_u(reach));
    // It builds as the first puffs climb: lower at 2 s than at 20.
    float early = 0.0f;
    for (const BlastPuff& p : wreck_smoke(reach, top, 2.0f, 9).puffs) {
        early = std::max(early, p.dz);
    }
    CHECK(early < 0.5f * highest);
    // Thinner near the end than in its middle: fewer pixels and a thinner most-covered puff.
    const BlastShape mid = wreck_smoke(reach, top, 100.0f, 9);
    const BlastShape late = wreck_smoke(reach, top, 290.0f, 9);
    CHECK(smoke_pixel_count(late) < smoke_pixel_count(mid) / 2);
    float mid_cover = 0.0f;
    float late_cover = 0.0f;
    for (const BlastPuff& p : mid.puffs) {
        mid_cover = std::max(mid_cover, p.cover);
    }
    for (const BlastPuff& p : late.puffs) {
        late_cover = std::max(late_cover, p.cover);
    }
    CHECK(late_cover < mid_cover);
    // Not thinning before the last fifth.
    CHECK(smoke_pixel_count(wreck_smoke(reach, top, 230.0f, 9)) >=
          smoke_pixel_count(wreck_smoke(reach, top, 100.0f, 9)) * 3 / 4);
    // Repeatable by seed.
    const BlastShape a = wreck_smoke(reach, top, 77.0f, 9);
    const BlastShape b = wreck_smoke(reach, top, 77.0f, 9);
    REQUIRE(a.puffs.size() == b.puffs.size());
    for (std::size_t i = 0; i < a.puffs.size(); ++i) {
        CHECK(a.puffs[i].dx == b.puffs[i].dx);
        CHECK(a.puffs[i].radius_u == b.puffs[i].radius_u);
    }
    const BlastShape c = wreck_smoke(reach, top, 77.0f, 10);
    CHECK(c.puffs.front().dx != a.puffs.front().dx);
}

TEST_CASE("The crash sheet's site sections build, with fire and smoke on them") {
    const std::vector<CrashSection> sections = wreck_fx_sections();
    REQUIRE(sections.size() == 5u);
    int flame = 0;
    int soot = 0;
    for (const CrashSection& s : sections) {
        CHECK(!s.title.empty());
        CHECK(s.canvas.width() > 200);
        CHECK(s.canvas.height() > 100);
        for (const Colour c : s.canvas.pixels()) {
            flame += c == kFlameHot || c == kFlameMid ? 1 : 0;
            soot += lum(c) < 100 && c != kCrashBack ? 1 : 0;
        }
    }
    CHECK(flame > 1000);
    CHECK(soot > 10000);
    // And the whole sheet carries them.
    CHECK(crash_sheet_sections().size() == wreck_sections().size() + sections.size());
}
