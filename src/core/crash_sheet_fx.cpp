#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "core/blast_fx.hpp"
#include "core/crash_sheet.hpp"
#include "core/fighter.hpp"
#include "core/planes.hpp"
#include "core/wreck_fx.hpp"

// The crash sheet's sections for what goes on around a wreck (wof-texture): the burnt patch, the
// drag path's furrow, the fire, the smoke, the impact and the whole site together
// (core/wreck_fx.hpp).

namespace wof {
namespace {

constexpr float kHeading = 120.0f; // as the wreck sections: every wreck crashed heading ESE
constexpr float kSqrt2 = std::numbers::sqrt2_v<float>;

// The 1x canvas a site is drawn on before its row is cut down, and the wreck's origin on it: room
// for the longest furrow and trail of bits and the tallest smoke column.
constexpr int kSiteW = 480;
constexpr int kSiteH = 360;
constexpr int kSiteX = 290;
constexpr int kSiteY = 236;

// One crash, worked out once: its wreck, drag path and bits (crash_wreck, from one seed), its
// patch, furrow and flame sites.
struct Site {
    PlaneId id = PlaneId::P26A;
    float heading_deg = kHeading;
    std::uint32_t seed = 0;
    float plane_size = 1.0f;
    float plane_length = 1.0f;
    CrashWreck crash;
    WreckExtent extent;
    WreckPatch patch;
    Picture patch_pic;
    FurrowPicture furrow;
    std::vector<FlameSite> flames;
};

[[nodiscard]] Site make_site(PlaneId id, float angle_deg, std::uint32_t seed,
                             float heading_deg = kHeading) {
    Site s;
    s.id = id;
    s.heading_deg = heading_deg;
    s.seed = seed;
    s.plane_size = plane_type(id).size;
    s.plane_length = plane_length_u(id);
    s.crash = crash_wreck(id, angle_deg, heading_deg, kAllParts, seed);
    s.extent = wreck_extent(s.crash.wreck);
    s.patch = wreck_patch(s.crash.wreck, heading_deg, s.plane_length);
    s.patch_pic = wreck_patch_picture(s.patch.radius_u, seed);
    s.furrow = drag_path_picture(s.crash.path, seed);
    s.flames = wreck_flame_sites(s.crash.wreck, s.plane_length, seed);
    return s;
}

// What's drawn of a site, at what age: the wreck charred by its age (char_model of age over the
// fire's 2 minutes); the rest as asked.
struct Layers {
    float age_s = 0.0f;
    bool patch = true;
    bool furrow = true;
    bool bits = true;
    bool wreck = true;
    bool fire = false;
    bool smoke = false;
    bool blast = false;
    float head_start_s = 0.0f;
};

void put(Picture& pic, int x, int y, Colour c) {
    if (x < 0 || y < 0 || x >= pic.w || y >= pic.h) {
        return;
    }
    pic.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(pic.w) +
               static_cast<std::size_t>(x)] = c;
}

void blit_into(Picture& onto, const Picture& p, int x, int y) {
    for (int py = 0; py < p.h; ++py) {
        for (int px = 0; px < p.w; ++px) {
            const Colour c = p.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(p.w) +
                                      static_cast<std::size_t>(px)];
            if ((c >> 24u) != 0u) {
                put(onto, x + px, y + py, c);
            }
        }
    }
}

// A site at 1x on a kSiteW x kSiteH canvas, the wreck's origin at (kSiteX, kSiteY), drawn in the
// order the game will: the patch, the furrow, the bits, the wreck, its smoke, its fire, then the
// blast.
[[nodiscard]] Picture site_picture(const Site& s, const Layers& l) {
    Picture pic = clear_picture(kSiteW, kSiteH);
    const auto plot = [&pic](int x, int y, Colour c) { put(pic, x, y, c); };
    // The middle of the wreck's body on the ground: where the patch, the smoke and the blast stand.
    const int mx = kSiteX + static_cast<int>(std::lround(kSqrt2 * s.patch.dx));
    const int my = kSiteY + static_cast<int>(std::lround(-0.5f * kSqrt2 * s.patch.dy));
    if (l.patch) {
        blit_into(pic, s.patch_pic, mx - s.patch_pic.w / 2, my - s.patch_pic.h / 2);
    }
    if (l.furrow && !s.furrow.empty()) {
        blit_into(pic, s.furrow.pic, kSiteX - s.furrow.origin_x, kSiteY - s.furrow.origin_y);
    }
    if (l.bits) {
        // Each bit baked in a cell of its own, big enough for it (a bomber's torn-off tail or wing
        // too), put where it lies.
        for (const WreckBit& bit : s.crash.bits) {
            float reach = 1.0f;
            for (const Block& b : bit.blocks) {
                for (const Vec3& c : b.corners) {
                    reach = std::max({reach, std::abs(c.x), std::abs(c.y), c.z});
                }
            }
            const int cell = std::max(40, 2 * static_cast<int>(std::ceil(1.8f * reach)) + 8);
            const auto mid = static_cast<float>(cell / 2);
            const Sprite b = outlined_bit(bit.kind)
                                 ? render_model(bit.blocks, bit.pose, cell, cell, mid, mid)
                                 : render_model_plain(bit.blocks, bit.pose, cell, cell, mid, mid);
            const int gx = kSiteX + static_cast<int>(std::lround(kSqrt2 * bit.dx));
            const int gy = kSiteY + static_cast<int>(std::lround(-0.5f * kSqrt2 * bit.dy));
            paste(pic, b, gx - cell / 2, gy - cell / 2);
        }
    }
    if (l.wreck) {
        const float char01 = std::min(1.0f, l.age_s / kWreckFireS);
        paste(pic,
              render_model(char01 > 0.0f ? char_model(s.crash.wreck, char01) : s.crash.wreck.blocks,
                           wreck_pose(s.heading_deg), kSiteW, kSiteH, static_cast<float>(kSiteX),
                           static_cast<float>(kSiteY)),
              0, 0);
    }
    if (l.smoke) {
        blast_pixels(wreck_smoke(s.plane_size, s.extent.top_u, l.age_s, s.seed), mx, my, 1.0f, 0, 0,
                     plot);
    }
    if (l.fire) {
        wreck_fire_pixels(wreck_fire(s.flames, s.heading_deg, l.age_s, l.head_start_s, s.seed),
                          kSiteX, kSiteY, 1.0f, plot);
    }
    if (l.blast) {
        blast_pixels(blast_shape(crash_blast_radius(s.plane_size), l.age_s, s.seed), mx, my, 1.0f,
                     0, 0, plot);
    }
    return pic;
}

struct Frame {
    int x0 = 0;
    int y0 = 0;
    int x1 = -1;
    int y1 = -1;
};

// What any of the pictures drew, and `margin` around it.
[[nodiscard]] Frame frame_of(const std::vector<Picture>& pics, int margin) {
    Frame f{kSiteW, kSiteH, -1, -1};
    for (const Picture& p : pics) {
        for (int y = 0; y < p.h; ++y) {
            for (int x = 0; x < p.w; ++x) {
                if ((p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                              static_cast<std::size_t>(x)] >>
                     24u) != 0u) {
                    f.x0 = std::min(f.x0, x);
                    f.y0 = std::min(f.y0, y);
                    f.x1 = std::max(f.x1, x);
                    f.y1 = std::max(f.y1, y);
                }
            }
        }
    }
    if (f.x1 < 0) {
        return f;
    }
    f.x0 = std::max(0, f.x0 - margin);
    f.y0 = std::max(0, f.y0 - margin);
    f.x1 = std::min(kSiteW - 1, f.x1 + margin);
    f.y1 = std::min(kSiteH - 1, f.y1 + margin);
    return f;
}

// The pictures cut down to the frame, so each is framed the same and the wreck stays put from cell
// to cell.
void crop_to(std::vector<Picture>& pics, const Frame& f) {
    if (f.x1 < 0) {
        return;
    }
    for (Picture& p : pics) {
        Picture out = clear_picture(f.x1 - f.x0 + 1, f.y1 - f.y0 + 1);
        for (int y = f.y0; y <= f.y1 && y < p.h; ++y) {
            for (int x = f.x0; x <= f.x1 && x < p.w; ++x) {
                out.pixels[static_cast<std::size_t>(y - f.y0) * static_cast<std::size_t>(out.w) +
                           static_cast<std::size_t>(x - f.x0)] =
                    p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                             static_cast<std::size_t>(x)];
            }
        }
        p = std::move(out);
    }
}

void crop_together(std::vector<Picture>& pics, int margin) {
    crop_to(pics, frame_of(pics, margin));
}

// A row of one site drawn several ways, framed together. `on_wreck`: framed on the wreck, its
// patch, fire and smoke only, the furrow and the bits running out of the frame (for the fire and
// smoke sections, so their many cells stay narrow); otherwise on everything drawn.
[[nodiscard]] CrashRow site_row(const std::string& label, const Site& s,
                                const std::vector<std::pair<Layers, std::string>>& frames,
                                bool on_wreck = false) {
    std::vector<Picture> pics;
    std::vector<Picture> framing;
    pics.reserve(frames.size());
    for (const auto& [layers, caption] : frames) {
        pics.push_back(site_picture(s, layers));
        if (on_wreck) {
            Layers just = layers;
            just.furrow = false;
            just.bits = false;
            framing.push_back(site_picture(s, just));
        }
    }
    crop_to(pics, frame_of(on_wreck ? framing : pics, on_wreck ? 8 : 4));
    CrashRow row{label, {}};
    for (std::size_t i = 0; i < pics.size(); ++i) {
        row.cells.push_back({std::move(pics[i]), frames[i].second});
    }
    return row;
}

// One picture of a site, framed on all of it.
[[nodiscard]] Picture one_picture(const Site& s, const Layers& l) {
    std::vector<Picture> one{site_picture(s, l)};
    crop_together(one, 4);
    return std::move(one.front());
}

[[nodiscard]] std::string seconds(float age_s) {
    char text[16];
    if (age_s < 1.0f && age_s > 0.0f) {
        std::snprintf(text, sizeof text, "%.2f S", static_cast<double>(age_s));
    } else {
        std::snprintf(text, sizeof text, "%d S", static_cast<int>(std::lround(age_s)));
    }
    return text;
}

// What the fire is doing at an age: its stage while it spreads, how far it has died down, or out.
[[nodiscard]] std::string fire_state(float age_s, float head_start_s) {
    const float strength = wreck_fire_strength(age_s);
    char text[24];
    if (strength <= 0.0f) {
        std::snprintf(text, sizeof text, "OUT");
    } else if (strength < 1.0f) {
        std::snprintf(text, sizeof text, "DYING %d%%",
                      static_cast<int>(std::lround(strength * 100)));
    } else {
        std::snprintf(text, sizeof text, "STAGE %d", burn_stage(age_s + head_start_s));
    }
    return text;
}

[[nodiscard]] const char* plane_label(PlaneId id) {
    return id == PlaneId::P26A ? "BOEING P-26A" : "MARTIN B-10B";
}

constexpr float kFighterAngle = 5.0f; // shallow
constexpr float kBomberAngle = 35.0f; // middle

[[nodiscard]] CrashSection patch_section() {
    struct LookSpec {
        float angle_deg;
        const char* caption;
    };
    constexpr std::array<LookSpec, 3> kLooks{
        {{70.0f, "STEEP, 70 DEG"}, {35.0f, "MIDDLE, 35 DEG"}, {5.0f, "SHALLOW, 5 DEG"}}};
    std::vector<CrashRow> rows;
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        CrashRow row{plane_label(id), {}};
        for (std::size_t i = 0; i < kLooks.size(); ++i) {
            const Site s = make_site(id, kLooks[i].angle_deg, 300u + static_cast<std::uint32_t>(i));
            char caption[48];
            std::snprintf(caption, sizeof caption, "%s, PATCH R %d U", kLooks[i].caption,
                          static_cast<int>(std::lround(s.patch.radius_u)));
            row.cells.push_back({one_picture(s, Layers{}), caption});
        }
        rows.push_back(std::move(row));
    }
    // The patch alone, to judge its pixels: a fighter's and a bomber's, two seeds each.
    CrashRow alone{"THE PATCH ALONE, TWO SEEDS AT EACH SIZE", {}};
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        const float r = wreck_patch_radius_u(plane_length_u(id));
        for (const std::uint32_t seed : {5u, 6u}) {
            char caption[40];
            std::snprintf(caption, sizeof caption, "%s R %d U, SEED %u",
                          id == PlaneId::P26A ? "P-26A" : "B-10B", static_cast<int>(std::lround(r)),
                          static_cast<unsigned>(seed));
            alone.cells.push_back({wreck_patch_picture(r, seed), caption});
        }
    }
    rows.push_back(std::move(alone));
    return {"BURNT PATCH, SIZED BY THE PLANE (0.55 OF ITS LENGTH + 3 U, THE SAME IN EVERY LOOK), "
            "UNDER THE MIDDLE OF THE WRECK'S BODY. DRAWN: PATCH, FURROW, BITS, WRECK",
            cell_grid(rows)};
}

[[nodiscard]] CrashSection drag_path_section() {
    constexpr std::array<float, 3> kAngles{30.0f, 15.0f, 3.0f};
    constexpr std::array<std::uint32_t, 2> kSeeds{800u, 801u};
    std::vector<CrashRow> rows;
    const auto configs_row = [&](PlaneId id, bool alone) {
        CrashRow row{std::string(plane_label(id)) +
                         (alone ? ": THE FURROW ALONE"
                                : ": WITH ITS PATCH, BITS AND WRECK, AS THE GAME DRAWS IT"),
                     {}};
        for (const float a : kAngles) {
            for (const std::uint32_t seed : kSeeds) {
                const Site s = make_site(id, a, seed);
                Layers l;
                if (alone) {
                    l.patch = false;
                    l.bits = false;
                    l.wreck = false;
                }
                char caption[48];
                std::snprintf(caption, sizeof caption, "%d DEG, SEED %u: %.1f LENGTHS",
                              static_cast<int>(a), static_cast<unsigned>(seed),
                              static_cast<double>(s.crash.path.length_u / s.plane_length));
                row.cells.push_back({one_picture(s, l), caption});
            }
        }
        return row;
    };
    for (const bool alone : {true, false}) {
        for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
            rows.push_back(configs_row(id, alone));
        }
    }
    // The light: the upper-left ridge lit, the lower-right one in shade, whichever way it runs.
    CrashRow headings{"BOEING P-26A, 10 DEG, THE FURROW ALONE AT EIGHT HEADINGS: THE UPPER-LEFT "
                      "RIDGE LIT",
                      {}};
    for (int k = 0; k < 8; ++k) {
        const float hd = 45.0f * static_cast<float>(k);
        const Site s = make_site(PlaneId::P26A, 10.0f, 802u, hd);
        Layers l;
        l.patch = false;
        l.bits = false;
        l.wreck = false;
        char caption[24];
        std::snprintf(caption, sizeof caption, "HEADING %d", static_cast<int>(hd));
        headings.cells.push_back({one_picture(s, l), caption});
    }
    rows.push_back(std::move(headings));
    return {"THE DRAG PATH: A DARK FURROW OF SCRAPED SOIL, LIGHTER RAISED DIRT ALONG BOTH EDGES, "
            "CLODS BESIDE IT, SOOT AT THE WRECK END. 1 PLANE LENGTH AT 50 DEG TO 3 AT 0. NONE "
            "WHEN STEEP",
            cell_grid(rows)};
}

[[nodiscard]] CrashSection fire_section() {
    constexpr std::array<float, 10> kAges{0.0f,  3.0f,  6.0f,   10.0f,  30.0f,
                                          60.0f, 90.0f, 105.0f, 115.0f, 120.0f};
    struct RowSpec {
        PlaneId id;
        float angle_deg;
        float head_start_s;
        const char* label;
    };
    constexpr std::array<RowSpec, 6> kRows{
        {{PlaneId::P26A, kFighterAngle, 0.0f, "BOEING P-26A, SHALLOW: FROM THE ENGINE"},
         {PlaneId::P26A, 35.0f, 0.0f,
          "BOEING P-26A, MIDDLE: FROM THE ENGINE IN THE FRONT HALF, OVER THE TAIL HALF AND BOTH "
          "WINGS"},
         {PlaneId::P26A, 70.0f, 0.0f, "BOEING P-26A, STEEP: FROM THE ENGINE CHUNKS, OVER THE HEAP"},
         {PlaneId::B10B, kBomberAngle, 0.0f,
          "MARTIN B-10B, MIDDLE: FROM BOTH ENGINES ON THE TORN-OFF WINGS, OVER BOTH HALVES"},
         {PlaneId::B10B, 70.0f, 0.0f, "MARTIN B-10B, STEEP: FROM BOTH ENGINES' CHUNKS"},
         {PlaneId::P26A, kFighterAngle, 8.0f,
          "BOEING P-26A, SHALLOW, BURNED 8 S IN THE AIR FIRST: LANDS AT THE 6 S STAGE"}}};
    std::vector<CrashRow> rows;
    for (const RowSpec& spec : kRows) {
        const Site s = make_site(spec.id, spec.angle_deg, 400u);
        std::vector<std::pair<Layers, std::string>> frames;
        for (const float age : kAges) {
            Layers l;
            l.age_s = age;
            l.fire = true;
            l.head_start_s = spec.head_start_s;
            frames.emplace_back(l, seconds(age) + " " + fire_state(age, spec.head_start_s));
        }
        rows.push_back(site_row(spec.label, s, frames, true));
    }
    return {"THE FIRE OVER TWO MINUTES: RISING STRAIGHT UP, SPREADING AT 3, 6 AND 10 S OVER EVERY "
            "PIECE OF THE WRECK (NOT THE BITS), SHRINKING ALL AROUND FROM 90 S, OUT AT 120 S. "
            "CHARRED BY AGE. FRAMED ON THE WRECK (NO SMOKE)",
            cell_grid(rows)};
}

[[nodiscard]] CrashSection smoke_section() {
    constexpr std::array<float, 9> kAges{0.0f,   10.0f,  60.0f,  118.0f, 125.0f,
                                         132.0f, 200.0f, 270.0f, 300.0f};
    std::vector<CrashRow> rows;
    struct RowSpec {
        PlaneId id;
        float angle_deg;
        const char* look;
    };
    constexpr std::array<RowSpec, 4> kRows{{{PlaneId::P26A, kFighterAngle, "SHALLOW"},
                                            {PlaneId::P26A, 35.0f, "MIDDLE"},
                                            {PlaneId::B10B, kBomberAngle, "MIDDLE"},
                                            {PlaneId::B10B, 70.0f, "STEEP"}}};
    for (const RowSpec& spec : kRows) {
        const Site s = make_site(spec.id, spec.angle_deg, 500u);
        std::vector<std::pair<Layers, std::string>> frames;
        for (const float age : kAges) {
            Layers l;
            l.age_s = age;
            l.fire = true;
            l.smoke = true;
            char text[32];
            std::snprintf(text, sizeof text, "%s, TOP %d U", seconds(age).c_str(),
                          static_cast<int>(std::lround(wreck_smoke_top_u(s.plane_size, age))));
            frames.emplace_back(l,
                                age < kWreckSmokeS ? std::string(text) : seconds(age) + ", GONE");
        }
        char label[96];
        std::snprintf(
            label, sizeof label, "%s, %s: COLUMN %d U, THEN %d U", plane_label(spec.id), spec.look,
            static_cast<int>(std::lround(wreck_smoke_full_u(s.plane_size))),
            static_cast<int>(std::lround(wreck_smoke_full_u(s.plane_size) * kWreckSmokeLateShare)));
        rows.push_back(site_row(label, s, frames, true));
    }
    return {"THE SMOKE OVER FIVE MINUTES: BY THE PLANE'S SIZE (55 U A FIGHTER, 80 U A BOMBER, IN "
            "EVERY LOOK), FULL WHILE THE FIRE BURNS, DOWN TO HALF OVER 120-130 S, THINS OVER THE "
            "LAST 60 S, GONE AT 300 S. FRAMED ON THE WRECK",
            cell_grid(rows)};
}

[[nodiscard]] CrashSection impact_section() {
    constexpr std::array<float, 8> kAges{0.05f, 0.1f, 0.3f, 0.6f, 1.0f, 2.0f, 3.0f, 4.0f};
    std::vector<CrashRow> rows;
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        const bool fighter = id == PlaneId::P26A;
        const Site s = make_site(id, fighter ? kFighterAngle : kBomberAngle, 600u);
        std::vector<std::pair<Layers, std::string>> frames;
        for (const float age : kAges) {
            Layers l;
            l.age_s = age;
            l.fire = true;
            l.smoke = true;
            l.blast = true;
            frames.emplace_back(l, seconds(age));
        }
        char label[96];
        std::snprintf(label, sizeof label, "%s, %s: SIZE %.1f, BLAST RADIUS %d U", plane_label(id),
                      fighter ? "SHALLOW" : "MIDDLE", static_cast<double>(s.plane_size),
                      static_cast<int>(std::lround(crash_blast_radius(s.plane_size))));
        rows.push_back(site_row(label, s, frames));
    }
    return {
        "THE IMPACT: THE BOMBS' PIXEL BLAST, RADIUS 16 U X THE PLANE'S SIZE, OVER THE NEW SITE. "
        "THE VIEW SHAKES 1-2 PX FOR 0.33 S WITHIN 4 RADII (BLAST_SHAKE, AS A BOMB'S)",
        cell_grid(rows)};
}

[[nodiscard]] CrashSection whole_section() {
    constexpr std::array<float, 7> kAges{0.0f, 10.0f, 60.0f, 110.0f, 130.0f, 200.0f, 300.0f};
    std::vector<CrashRow> rows;
    struct RowSpec {
        PlaneId id;
        float angle_deg;
        const char* look;
    };
    constexpr std::array<RowSpec, 3> kRows{{{PlaneId::P26A, kFighterAngle, "SHALLOW"},
                                            {PlaneId::B10B, kBomberAngle, "MIDDLE"},
                                            {PlaneId::B10B, 12.0f, "SHALLOW"}}};
    for (const RowSpec& spec : kRows) {
        const Site s = make_site(spec.id, spec.angle_deg, 700u);
        std::vector<std::pair<Layers, std::string>> frames;
        for (const float age : kAges) {
            Layers l;
            l.age_s = age;
            l.fire = true;
            l.smoke = true;
            const std::string state = wreck_fire_strength(age) > 0.0f
                                          ? "FIRE " + fire_state(age, 0.0f)
                                      : age < kWreckSmokeS ? "SMOKE, FIRE OUT"
                                                           : "BURNT OUT";
            frames.emplace_back(l, seconds(age) + ": " + state);
        }
        rows.push_back(site_row(std::string(plane_label(spec.id)) + ", " + spec.look, s, frames));
    }
    return {"THE WHOLE SITE: PATCH, FURROW, BITS, WRECK, FIRE AND SMOKE (THE BLAST LEFT OUT: SEE "
            "THE IMPACT)",
            cell_grid(rows)};
}

} // namespace

std::vector<CrashSection> wreck_fx_sections() {
    std::vector<CrashSection> out;
    out.push_back(patch_section());
    out.push_back(drag_path_section());
    out.push_back(fire_section());
    out.push_back(smoke_section());
    out.push_back(impact_section());
    out.push_back(whole_section());
    return out;
}

} // namespace wof
