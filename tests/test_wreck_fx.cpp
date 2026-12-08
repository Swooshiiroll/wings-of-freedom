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

Colour pixel_at(const Picture& p, int x, int y) {
    return p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                    static_cast<std::size_t>(x)];
}

constexpr std::array<WreckLook, 3> kAllLooks{WreckLook::Steep, WreckLook::Middle,
                                             WreckLook::Shallow};
constexpr std::array<float, 3> kLookAngles{70.0f, 35.0f, 5.0f}; // one in each look

// A wreck and its flame sites, heading north (so its frame is the world's: x east, y north).
struct Burning {
    Wreck wreck;
    std::vector<FlameSite> sites;
};
Burning burning(PlaneId id, WreckLook look, std::uint32_t seed) {
    Burning b;
    b.wreck = wreck_of(id, look, kAllParts, seed);
    b.sites = wreck_flame_sites(b.wreck, plane_length_u(id), seed);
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

float highest_puff(const BlastShape& s) {
    float most = 0.0f;
    for (const BlastPuff& p : s.puffs) {
        most = std::max(most, p.dz);
    }
    return most;
}

// The ground point under the middle of a furrow picture's pixel, from the wreck's origin.
GroundPt ground_of(const FurrowPicture& f, int x, int y) {
    return {(static_cast<float>(x - f.origin_x) + 0.5f) / 1.41421356f,
            -(static_cast<float>(y - f.origin_y) + 0.5f) * 1.41421356f};
}

// How far a ground point lies across the path's centreline (+ to the right going back, as
// drag_path_at's `across`), and how far along it its nearest point is.
void across_path(const DragPath& path, GroundPt g, float& across, float& along) {
    float best = 1e30f;
    float walked = 0.0f;
    across = 0.0f;
    along = 0.0f;
    for (std::size_t i = 1; i < path.points.size(); ++i) {
        const GroundPt a = path.points[i - 1];
        const GroundPt b = path.points[i];
        const float sx = b.x - a.x;
        const float sy = b.y - a.y;
        const float seg = std::hypot(sx, sy);
        if (seg > 1e-6f) {
            const float t =
                std::clamp(((g.x - a.x) * sx + (g.y - a.y) * sy) / (seg * seg), 0.0f, 1.0f);
            const float ex = g.x - (a.x + sx * t);
            const float ey = g.y - (a.y + sy * t);
            const float e = std::hypot(ex, ey);
            if (e < best) {
                best = e;
                across = (ex * sy - ey * sx) / seg;
                along = walked + seg * t;
            }
        }
        walked += seg;
    }
}

int drawn_count(const Picture& p) {
    int n = 0;
    for (const Colour c : p.pixels) {
        n += (c >> 24u) != 0u ? 1 : 0;
    }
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

TEST_CASE("A plane's length: fighters about 16 to 22 u, bombers twice that") {
    for (const PlaneId id : {PlaneId::P12E, PlaneId::P26A, PlaneId::He51B, PlaneId::Bf109B}) {
        CHECK(plane_length_u(id) > 15.0f);
        CHECK(plane_length_u(id) < 24.0f);
    }
    for (const PlaneId id : {PlaneId::B6A, PlaneId::B10B, PlaneId::He111B2, PlaneId::Do23G}) {
        CHECK(plane_length_u(id) > 33.0f);
        CHECK(plane_length_u(id) < 50.0f);
    }
}

TEST_CASE("The burnt patch is sized by the plane, the same in every look, under the body") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::P36A, PlaneId::B10B,
                             PlaneId::He111B2, PlaneId::Do23G}) {
        const float length = plane_length_u(id);
        const float radius = wreck_patch_radius_u(length);
        CHECK(radius == doctest::Approx(0.55f * length + 3.0f));
        for (std::size_t look = 0; look < kLookAngles.size(); ++look) {
            for (const float heading : {0.0f, 120.0f, 250.0f}) {
                for (const std::uint32_t seed : {9u, 31u}) {
                    CAPTURE(static_cast<int>(id));
                    CAPTURE(look);
                    CAPTURE(heading);
                    CAPTURE(seed);
                    const CrashWreck c =
                        crash_wreck(id, kLookAngles[look], heading, kAllParts, seed);
                    const WreckPatch p = wreck_patch(c.wreck, heading, length);
                    // The same size in every look, however far the pieces lie.
                    CHECK(p.radius_u == doctest::Approx(radius));
                    // Under the wreck: its middle near the origin, within half a plane length.
                    CHECK(std::hypot(p.dx, p.dy) < 0.5f * length);
                    // The bits lie past its soot and burnt earth, on its faint edge at most.
                    for (const WreckBit& b : c.bits) {
                        CHECK(std::hypot(b.dx - p.dx, b.dy - p.dy) >= kPatchBurntReach * radius);
                    }
                }
            }
        }
    }
    // Turned with the heading: the same wreck's patch middle turns round the origin.
    const CrashWreck c = crash_wreck(PlaneId::B10B, 35.0f, 0.0f, kAllParts, 4);
    const WreckPatch north = wreck_patch(c.wreck, 0.0f, plane_length_u(PlaneId::B10B));
    const WreckPatch east = wreck_patch(c.wreck, 90.0f, plane_length_u(PlaneId::B10B));
    CHECK(std::hypot(north.dx, north.dy) ==
          doctest::Approx(std::hypot(east.dx, east.dy)).epsilon(0.01));
    CHECK(east.dx == doctest::Approx(north.dy).epsilon(0.02));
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
                const Colour px = pixel_at(a, x, y);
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

TEST_CASE("The furrow repeats by seed, differs between seeds, and a steep crash has none") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        CAPTURE(static_cast<int>(id));
        const CrashWreck c = crash_wreck(id, 10.0f, 120.0f, kAllParts, 12);
        REQUIRE(!c.path.empty());
        const FurrowPicture a = drag_path_picture(c.path, 12);
        const FurrowPicture b = drag_path_picture(c.path, 12);
        const FurrowPicture other = drag_path_picture(c.path, 13);
        REQUIRE(!a.empty());
        CHECK(same_pixels(a.pic, b.pic));
        CHECK(a.origin_x == b.origin_x);
        CHECK(a.origin_y == b.origin_y);
        CHECK(!same_pixels(a.pic, other.pic));
        CHECK(drawn_count(a.pic) > 100);
        // A steep crash ploughs no furrow.
        const CrashWreck steep = crash_wreck(id, 70.0f, 120.0f, kAllParts, 12);
        CHECK(steep.path.empty());
        CHECK(drag_path_picture(steep.path, 12).empty());
    }
    CHECK(drag_path_picture(DragPath{}, 1).empty());
}

TEST_CASE("The furrow lies along its path, within its stated reach, and runs back from the wreck") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        for (const float angle : {45.0f, 25.0f, 5.0f}) {
            for (const float heading : {0.0f, 120.0f, 250.0f}) {
                CAPTURE(static_cast<int>(id));
                CAPTURE(angle);
                CAPTURE(heading);
                const CrashWreck c = crash_wreck(id, angle, heading, kAllParts, 5);
                const FurrowPicture f = drag_path_picture(c.path, 5);
                REQUIRE(!f.empty());
                CHECK(f.reach_u > 0.5f * c.path.width_u);
                CHECK(f.origin_x >= 0);
                CHECK(f.origin_y >= 0);
                CHECK(f.origin_x < f.pic.w);
                CHECK(f.origin_y < f.pic.h);
                int behind = 0;
                int ahead = 0;
                for (int y = 0; y < f.pic.h; ++y) {
                    for (int x = 0; x < f.pic.w; ++x) {
                        const Colour px = pixel_at(f.pic, x, y);
                        if ((px >> 24u) == 0u) {
                            continue;
                        }
                        CHECK((px >> 24u) == 0xffu); // whole or clear, never see-through
                        const GroundPt g = ground_of(f, x, y);
                        CHECK(drag_path_distance(c.path, g.x, g.y) <= f.reach_u);
                        // Behind the wreck, back the way it came: against the heading.
                        const float fwd = g.x * std::sin(heading * 0.01745329f) +
                                          g.y * std::cos(heading * 0.01745329f);
                        (fwd > 0.6f * f.reach_u ? ahead : behind) += 1;
                    }
                }
                CHECK(ahead == 0);
                CHECK(behind > 50);
            }
        }
    }
}

TEST_CASE("The furrow is longer the shallower the crash") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        CAPTURE(static_cast<int>(id));
        const auto farthest = [id](float angle) {
            const CrashWreck c = crash_wreck(id, angle, 120.0f, kAllParts, 8);
            const FurrowPicture f = drag_path_picture(c.path, 8);
            float most = 0.0f;
            for (int y = 0; y < f.pic.h; ++y) {
                for (int x = 0; x < f.pic.w; ++x) {
                    if ((pixel_at(f.pic, x, y) >> 24u) != 0u) {
                        const GroundPt g = ground_of(f, x, y);
                        most = std::max(most, std::hypot(g.x, g.y));
                    }
                }
            }
            return most;
        };
        const float steepish = farthest(45.0f);
        const float shallow = farthest(5.0f);
        const float length = plane_length_u(id);
        CHECK(shallow > 1.8f * steepish);
        // About 1.2 plane lengths at 45 degrees and 2.8 at 5 (drag_path_length).
        CHECK(steepish == doctest::Approx(1.2f * length).epsilon(0.25));
        CHECK(shallow == doctest::Approx(2.8f * length).epsilon(0.2));
        const CrashWreck c45 = crash_wreck(id, 45.0f, 120.0f, kAllParts, 8);
        const CrashWreck c5 = crash_wreck(id, 5.0f, 120.0f, kAllParts, 8);
        CHECK(drawn_count(drag_path_picture(c5.path, 8).pic) >
              2 * drawn_count(drag_path_picture(c45.path, 8).pic));
    }
}

TEST_CASE("The furrow: a dark trench, the upper-left ridge lit, the lower-right one in shade") {
    // Heading north, it runs back south, straight down the screen: the right side going back is
    // the west, the upper left of it on the screen. Heading south, the other way round.
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        for (const float heading : {0.0f, 180.0f}) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(heading);
            const CrashWreck c = crash_wreck(id, 8.0f, heading, kAllParts, 3);
            const FurrowPicture f = drag_path_picture(c.path, 3);
            const float w = c.path.width_u;
            double trench = 0.0;
            int trench_n = 0;
            double lit = 0.0;
            int lit_n = 0;
            double shaded = 0.0;
            int shaded_n = 0;
            for (int y = 0; y < f.pic.h; ++y) {
                for (int x = 0; x < f.pic.w; ++x) {
                    const Colour px = pixel_at(f.pic, x, y);
                    if ((px >> 24u) == 0u) {
                        continue;
                    }
                    float across = 0.0f;
                    float along = 0.0f;
                    across_path(c.path, ground_of(f, x, y), across, along);
                    // The near part, short of the taper, past the soot at the wreck end.
                    if (along < 0.25f * c.path.length_u || along > 0.6f * c.path.length_u) {
                        continue;
                    }
                    const float upper_left = heading == 0.0f ? across : -across;
                    if (std::abs(across) < 0.3f * w) {
                        trench += lum(px);
                        ++trench_n;
                    } else if (std::abs(across) > 0.66f * w &&
                               std::abs(across) < 0.66f * w + 1.0f) {
                        (upper_left > 0.0f ? lit : shaded) += lum(px);
                        (upper_left > 0.0f ? lit_n : shaded_n) += 1;
                    }
                }
            }
            REQUIRE(trench_n > 10);
            REQUIRE(lit_n > 5);
            REQUIRE(shaded_n > 5);
            CHECK(trench / trench_n < 230.0);              // dark scraped soil
            CHECK(lit / lit_n > trench / trench_n + 60.0); // lighter raised earth...
            CHECK(lit / lit_n > shaded / shaded_n + 25.0); // ...lit on the upper left
            CHECK(shaded / shaded_n > trench / trench_n);  // the shaded ridge still raised
        }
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
        for (const WreckLook look : kAllLooks) {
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

TEST_CASE("The fire starts at the engines and covers every piece of the wreck by 10 s") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::B10B, PlaneId::He111B2}) {
        for (const WreckLook look : kAllLooks) {
            for (const std::uint32_t seed : {7u, 19u}) {
                CAPTURE(static_cast<int>(id));
                CAPTURE(static_cast<int>(look));
                CAPTURE(seed);
                const Burning b = burning(id, look, seed);
                const float length = plane_length_u(id);
                // At first only near the engines: every flame's foot is close to one.
                const WreckFire first = wreck_fire(b.sites, 0.0f, 0.5f, 0.0f, seed);
                CHECK(first.stage == 1);
                REQUIRE(!first.empty());
                for (const WreckFlame& f : first.flames) {
                    float nearest = 1e9f;
                    for (int i = 0; i < b.wreck.fires; ++i) {
                        const Vec3 at = b.wreck.fire[static_cast<std::size_t>(i)];
                        nearest = std::min(nearest, std::hypot(f.dx - at.x, f.dy - at.y));
                    }
                    CHECK(nearest < 0.3f * length);
                }
                // Both engines of a twin, wherever they lie (on a Middle twin's torn-off wings).
                for (int i = 0; i < b.wreck.fires; ++i) {
                    const Vec3 at = b.wreck.fire[static_cast<std::size_t>(i)];
                    CHECK(std::any_of(first.flames.begin(), first.flames.end(),
                                      [&](const WreckFlame& f) {
                                          return std::hypot(f.dx - at.x, f.dy - at.y) < 4.0f;
                                      }));
                }
                // It spreads at 3 and 6 s, and is everywhere at 10 s.
                const WreckFire at3 = wreck_fire(b.sites, 0.0f, 3.0f, 0.0f, seed);
                const WreckFire at6 = wreck_fire(b.sites, 0.0f, 6.0f, 0.0f, seed);
                const WreckFire at10 = wreck_fire(b.sites, 0.0f, 10.0f, 0.0f, seed);
                CHECK(at3.stage == 2);
                CHECK(at6.stage == 3);
                CHECK(at10.stage == 4);
                CHECK(first.flames.size() <= at3.flames.size());
                CHECK(at3.flames.size() <= at6.flames.size());
                CHECK(at6.flames.size() <= at10.flames.size());
                CHECK(first.flames.size() < at10.flames.size());
                CHECK(at10.reach >= 1.0f);
                CHECK(at10.flames.size() == b.sites.size());
                // Every piece of the wreck (a Steep heap's chunks and what sticks out of it, a
                // Middle wreck's halves and its wings lying apart) has a flame on it or close by.
                const float near_u = length < 30.0f ? 4.5f : 6.5f;
                for (const Block& blk : b.wreck.blocks) {
                    if (blk.detail) {
                        continue;
                    }
                    float lo_x = blk.corners[0].x;
                    float hi_x = lo_x;
                    float lo_y = blk.corners[0].y;
                    float hi_y = lo_y;
                    for (const Vec3& k : blk.corners) {
                        lo_x = std::min(lo_x, k.x);
                        hi_x = std::max(hi_x, k.x);
                        lo_y = std::min(lo_y, k.y);
                        hi_y = std::max(hi_y, k.y);
                    }
                    float nearest = 1e9f;
                    for (const WreckFlame& f : at10.flames) {
                        const float ex = std::max({lo_x - f.dx, 0.0f, f.dx - hi_x});
                        const float ey = std::max({lo_y - f.dy, 0.0f, f.dy - hi_y});
                        nearest = std::min(nearest, std::hypot(ex, ey));
                    }
                    CHECK(nearest < near_u);
                }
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
        for (const WreckLook look : kAllLooks) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(static_cast<int>(look));
            const Burning b = burning(id, look, 13);
            // Every whole second shows the same flicker frame (12 frames a second, 4 to a cycle),
            // so second by second only the dying down changes the flames.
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

TEST_CASE("The smoke column's height: by the plane, full while it burns, then half") {
    CHECK(kWreckSmokeLateShare == 0.5f);
    CHECK(kWreckSmokeLowerS == 10.0f);
    CHECK(wreck_smoke_full_u(1.0f) == doctest::Approx(55.0f)); // a fighter
    CHECK(wreck_smoke_full_u(2.0f) == doctest::Approx(80.0f)); // a bomber
    CHECK(wreck_smoke_share(0.0f) == 1.0f);
    CHECK(wreck_smoke_share(110.0f) == 1.0f);
    CHECK(wreck_smoke_share(kWreckFireS) == 1.0f);
    CHECK(wreck_smoke_share(125.0f) == doctest::Approx(0.75f));
    CHECK(wreck_smoke_share(130.0f) == doctest::Approx(0.5f));
    CHECK(wreck_smoke_share(250.0f) == doctest::Approx(0.5f));
    CHECK(wreck_smoke_top_u(2.0f, 200.0f) == doctest::Approx(40.0f));
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::B10B, PlaneId::Do23G}) {
        const float size = plane_type(id).size;
        const float full = wreck_smoke_full_u(size);
        std::array<float, 3> tops{};
        for (std::size_t look = 0; look < kLookAngles.size(); ++look) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(look);
            const CrashWreck c = crash_wreck(id, kLookAngles[look], 120.0f, kAllParts, 6);
            const float wreck_top = wreck_extent(c.wreck).top_u;
            // Full height before the fire is out: its puffs reach most of the way to the top.
            for (const float age : {40.0f, 80.0f, 109.0f}) {
                CAPTURE(age);
                const float h = highest_puff(wreck_smoke(size, wreck_top, age, 6));
                CHECK(h > 0.88f * full);
                CHECK(h <= full + 0.01f);
            }
            tops[look] = highest_puff(wreck_smoke(size, wreck_top, 80.0f, 6));
            // About half after it has come down.
            for (const float age : {131.0f, 180.0f, 230.0f}) {
                CAPTURE(age);
                const float h = highest_puff(wreck_smoke(size, wreck_top, age, 6));
                CHECK(h > 0.4f * full);
                CHECK(h <= 0.5f * full + 0.01f);
            }
            // Coming down in between.
            const float mid = highest_puff(wreck_smoke(size, wreck_top, 125.0f, 6));
            CHECK(mid < 0.8f * full);
            CHECK(mid > 0.55f * full);
            CHECK(wreck_smoke(size, wreck_top, kWreckSmokeS, 6).empty());
        }
        // The same column in every look, however far the pieces were thrown.
        const auto [lo, hi] = std::minmax_element(tops.begin(), tops.end());
        CHECK(*hi - *lo < 0.06f * full);
    }
    // A bomber's is taller than a fighter's.
    CHECK(wreck_smoke_full_u(plane_type(PlaneId::B10B).size) >
          wreck_smoke_full_u(plane_type(PlaneId::P26A).size) + 20.0f);
}

TEST_CASE("The smoke is a black column, there until near five minutes, thinning at the end") {
    const float size = 1.0f;
    const float top = 5.0f;
    CHECK(kWreckSmokeS == 300.0f);
    for (const float age : {5.0f, 60.0f, 150.0f, 270.0f, 289.0f}) {
        CAPTURE(age);
        const BlastShape s = wreck_smoke(size, top, age, 9);
        REQUIRE(!s.empty());
        for (const BlastPuff& p : s.puffs) {
            // Black: every channel dark.
            CHECK(red(p.light) <= 70);
            CHECK(green(p.light) <= 70);
            CHECK(blue(p.light) <= 70);
            CHECK(red(p.dark) <= 40);
            CHECK(p.dz > 0.0f);
            CHECK(p.dz <= wreck_smoke_top_u(size, age) + 0.01f);
        }
    }
    CHECK(wreck_smoke(size, top, kWreckSmokeS, 9).empty());
    CHECK(wreck_smoke(size, top, 400.0f, 9).empty());
    CHECK(wreck_smoke(size, top, -1.0f, 9).empty());
    CHECK(wreck_smoke(0.0f, top, 60.0f, 9).empty());
    // It builds as the first puffs climb: lower at 2 s than at 60.
    CHECK(highest_puff(wreck_smoke(size, top, 2.0f, 9)) <
          0.5f * highest_puff(wreck_smoke(size, top, 60.0f, 9)));
    // Thinner near the end than in its later middle: fewer pixels and a thinner most-covered puff.
    const BlastShape mid = wreck_smoke(size, top, 180.0f, 9);
    const BlastShape late = wreck_smoke(size, top, 290.0f, 9);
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
    CHECK(smoke_pixel_count(wreck_smoke(size, top, 235.0f, 9)) >=
          smoke_pixel_count(wreck_smoke(size, top, 180.0f, 9)) * 3 / 4);
    // Shorter once the fire is out: fewer pixels than while it burns.
    CHECK(smoke_pixel_count(wreck_smoke(size, top, 180.0f, 9)) <
          smoke_pixel_count(wreck_smoke(size, top, 100.0f, 9)));
    // Repeatable by seed.
    const BlastShape a = wreck_smoke(size, top, 77.0f, 9);
    const BlastShape b = wreck_smoke(size, top, 77.0f, 9);
    REQUIRE(a.puffs.size() == b.puffs.size());
    for (std::size_t i = 0; i < a.puffs.size(); ++i) {
        CHECK(a.puffs[i].dx == b.puffs[i].dx);
        CHECK(a.puffs[i].radius_u == b.puffs[i].radius_u);
    }
    const BlastShape c = wreck_smoke(size, top, 77.0f, 10);
    CHECK(c.puffs.front().dx != a.puffs.front().dx);
}

TEST_CASE("The charring: even over the fire's time, then a shell; the game's steps follow it") {
    CHECK(wreck_char(0.0f) == 0.0f);
    CHECK(wreck_char(60.0f) == doctest::Approx(0.5f));
    CHECK(wreck_char(kWreckFireS) == 1.0f);
    CHECK(wreck_char(500.0f) == 1.0f);
    CHECK(wreck_char(-3.0f) == 0.0f);
    CHECK(wreck_char(30.0f, 60.0f) == doctest::Approx(0.5f)); // a tuned fire
    CHECK(kWreckCharSteps == 48);
    CHECK(wreck_char_at_step(0) == 0.0f);
    CHECK(wreck_char_at_step(kWreckCharSteps) == 1.0f);
    CHECK(wreck_char_at_step(24) == doctest::Approx(0.5f));
    CHECK(wreck_char_at_step(99) == 1.0f);
    CHECK(wreck_char_at_step(-1) == 0.0f);
    // 0 at the start, 1 from the end of the fire on, never going back, and never ahead of the
    // smooth char.
    CHECK(wreck_char_step(0.0f) == 0);
    CHECK(wreck_char_step(kWreckFireS) == kWreckCharSteps);
    CHECK(wreck_char_step(kWreckFireS + 0.01f) == kWreckCharSteps);
    CHECK(wreck_char_step(10000.0f) == kWreckCharSteps);
    CHECK(wreck_char_step(-1.0f) == 0);
    CHECK(wreck_char_step(2.4f) == 0);
    CHECK(wreck_char_step(2.51f) == 1); // a step every 2.5 s
    CHECK(wreck_char_step(5.01f) == 2);
    CHECK(wreck_char_step(119.9f) == kWreckCharSteps - 1);
    int last = 0;
    int changes = 0;
    for (int tick = 0; tick <= 130 * 60; ++tick) {
        const float age = static_cast<float>(tick) / 60.0f;
        const int step = wreck_char_step(age);
        CHECK(step >= last);
        CHECK(step <= last + 1); // one at a time
        CHECK(wreck_char_at_step(step) <= wreck_char(age) + 1e-5f);
        CHECK(wreck_char(age) - wreck_char_at_step(step) < 1.0f / kWreckCharSteps + 1e-5f);
        CHECK(step == wreck_char_step(age)); // the same age, the same step
        changes += step != last ? 1 : 0;
        last = step;
    }
    CHECK(changes == kWreckCharSteps);
    // A tuned fire chars on its own time.
    CHECK(wreck_char_step(30.0f, 60.0f) == kWreckCharSteps / 2);
    CHECK(wreck_char_step(60.0f, 60.0f) == kWreckCharSteps);
    CHECK(wreck_char_step(60.0f, 240.0f) == kWreckCharSteps / 4);
}

TEST_CASE("The tuned timings move the fire and the smoke; the defaults are the start values") {
    const WreckFxParams defaults;
    CHECK(defaults.fire_s == kWreckFireS);
    CHECK(defaults.dying_s == kWreckDyingS);
    CHECK(defaults.smoke_s == kWreckSmokeS);
    CHECK(defaults.smoke_late_share == kWreckSmokeLateShare);
    CHECK(defaults.smoke_lower_s == kWreckSmokeLowerS);
    CHECK(kWreckSmokeS == 300.0f);
    CHECK(kWreckSmokeLateShare == 0.5f);
    CHECK(kWreckSmokeLowerS == 10.0f);
    // A shorter fire dying down over less.
    WreckFxParams p;
    p.fire_s = 60.0f;
    p.dying_s = 10.0f;
    CHECK(wreck_fire_strength(49.0f, p) == 1.0f);
    CHECK(wreck_fire_strength(55.0f, p) == doctest::Approx(0.5f));
    CHECK(wreck_fire_strength(60.0f, p) == 0.0f);
    CHECK(wreck_fire_strength(55.0f) == 1.0f); // the defaults still burn fully then
    const Burning b = burning(PlaneId::P26A, WreckLook::Shallow, 8);
    CHECK(!wreck_fire(b.sites, 0.0f, 59.0f, 0.0f, 8, p).empty());
    CHECK(wreck_fire(b.sites, 0.0f, 60.0f, 0.0f, 8, p).empty());
    CHECK(!wreck_fire(b.sites, 0.0f, 60.0f, 0.0f, 8).empty());
    // The default arguments are the defaults.
    const WreckFire a = wreck_fire(b.sites, 30.0f, 100.0f, 2.0f, 8);
    const WreckFire a2 = wreck_fire(b.sites, 30.0f, 100.0f, 2.0f, 8, defaults);
    REQUIRE(a.flames.size() == a2.flames.size());
    for (std::size_t i = 0; i < a.flames.size(); ++i) {
        CHECK(a.flames[i].height_u == a2.flames[i].height_u);
    }
    // The smoke: lowering from the tuned fire's end, over the tuned time, to the tuned share.
    p.smoke_lower_s = 20.0f;
    p.smoke_late_share = 0.3f;
    p.smoke_s = 200.0f;
    CHECK(wreck_smoke_share(60.0f, p) == 1.0f);
    CHECK(wreck_smoke_share(70.0f, p) == doctest::Approx(0.65f));
    CHECK(wreck_smoke_share(80.0f, p) == doctest::Approx(0.3f));
    CHECK(wreck_smoke_share(150.0f, p) == doctest::Approx(0.3f));
    CHECK(wreck_smoke_share(80.0f) == 1.0f); // the default fire still burns
    CHECK(wreck_smoke_top_u(1.0f, 150.0f, p) == doctest::Approx(55.0f * 0.3f));
    const float top = 5.0f;
    CHECK(!wreck_smoke(1.0f, top, 195.0f, 9, p).empty()); // thin by now, nearly gone
    CHECK(wreck_smoke(1.0f, top, 200.0f, 9, p).empty());
    CHECK(!wreck_smoke(1.0f, top, 200.0f, 9).empty());
    for (const float age : {100.0f, 150.0f}) {
        CAPTURE(age);
        const BlastShape s = wreck_smoke(1.0f, top, age, 9, p);
        REQUIRE(!s.empty());
        CHECK(highest_puff(s) <= 0.3f * 55.0f + 0.01f);
        CHECK(highest_puff(s) > 0.2f * 55.0f);
    }
    // Thinning over the last fifth of the tuned life: fewer pixels at 190 s than at 120 s.
    CHECK(smoke_pixel_count(wreck_smoke(1.0f, top, 190.0f, 9, p)) <
          smoke_pixel_count(wreck_smoke(1.0f, top, 120.0f, 9, p)) / 2);
    // And the default arguments are the defaults.
    const BlastShape d1 = wreck_smoke(2.0f, top, 140.0f, 4);
    const BlastShape d2 = wreck_smoke(2.0f, top, 140.0f, 4, defaults);
    REQUIRE(d1.puffs.size() == d2.puffs.size());
    for (std::size_t i = 0; i < d1.puffs.size(); ++i) {
        CHECK(d1.puffs[i].dz == d2.puffs[i].dz);
        CHECK(d1.puffs[i].cover == d2.puffs[i].cover);
    }
    // Even an extreme tuning stays drawable.
    WreckFxParams odd;
    odd.smoke_late_share = 0.1f;
    odd.smoke_lower_s = 0.5f;
    odd.dying_s = 600.0f; // longer than the burn: it dies down all the way
    odd.fire_s = 10.0f;
    CHECK(wreck_fire_strength(5.0f, odd) < 1.0f);
    CHECK(wreck_fire_strength(5.0f, odd) > 0.0f);
    const BlastShape low = wreck_smoke(2.0f, 12.0f, 100.0f, 3, odd);
    for (const BlastPuff& puff : low.puffs) {
        CHECK(std::isfinite(puff.dz));
        CHECK(std::isfinite(puff.radius_u));
        CHECK(puff.dz <= 0.1f * 80.0f + 0.01f);
    }
}

TEST_CASE("The crash sheet's site sections build, with furrows, fire and smoke on them") {
    const std::vector<CrashSection> sections = wreck_fx_sections();
    REQUIRE(sections.size() == 6u);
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
