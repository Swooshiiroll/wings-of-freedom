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
// fire, the smoke, the impact and the whole site together (core/wreck_fx.hpp).

namespace wof {
namespace {

constexpr float kHeading = 120.0f; // as the wreck sections: every wreck crashed heading ESE
constexpr float kSqrt2 = std::numbers::sqrt2_v<float>;

// The 1x canvas a site is drawn on before its row is cut down, and the wreck's origin on it: room
// for the longest trail of bits and the tallest smoke column.
constexpr int kSiteW = 400;
constexpr int kSiteH = 330;
constexpr int kSiteX = 200;
constexpr int kSiteY = 230;

// One crash, worked out once: its wreck, bits, patch and flame sites.
struct Site {
    PlaneId id = PlaneId::P26A;
    float heading_deg = kHeading;
    std::uint32_t seed = 0;
    float plane_size = 1.0f;
    Wreck wreck;
    std::vector<WreckBit> bits;
    WreckExtent extent;
    WreckPatch patch;
    Picture patch_pic;
    std::vector<FlameSite> flames;
};

[[nodiscard]] Site make_site(PlaneId id, float angle_deg, std::uint32_t seed) {
    const PlaneType& t = plane_type(id);
    const std::vector<Block> model = plane_model(t.model);
    const WreckLook look = wreck_look(angle_deg);
    Site s;
    s.id = id;
    s.seed = seed;
    s.plane_size = t.size;
    s.wreck = crumple(model, look, kAllParts, seed, t.jet);
    s.bits = wreck_bits(model, t.jet, look, angle_deg, kHeading, seed);
    s.extent = wreck_extent(s.wreck);
    s.patch = wreck_patch(s.wreck, kHeading, s.bits);
    s.patch_pic = wreck_patch_picture(s.patch.radius_u, seed);
    s.flames = wreck_flame_sites(s.wreck, seed);
    return s;
}

// What's drawn of a site, at what age: always the wreck, charred by its age (char_model of age
// over the fire's 2 minutes); the rest as asked.
struct Layers {
    float age_s = 0.0f;
    bool patch = true;
    bool bits = false;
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
// order the game will: the patch, the bits, the wreck, its smoke, its fire, then the blast.
[[nodiscard]] Picture site_picture(const Site& s, const Layers& l) {
    Picture pic = clear_picture(kSiteW, kSiteH);
    const auto plot = [&pic](int x, int y, Colour c) { put(pic, x, y, c); };
    // The middle of the wreck on the ground: where the patch, the smoke and the blast stand.
    const int mx = kSiteX + static_cast<int>(std::lround(kSqrt2 * s.patch.dx));
    const int my = kSiteY + static_cast<int>(std::lround(-0.5f * kSqrt2 * s.patch.dy));
    if (l.patch) {
        blit_into(pic, s.patch_pic, mx - s.patch_pic.w / 2, my - s.patch_pic.h / 2);
    }
    if (l.bits) {
        constexpr int kBitCell = 40;
        constexpr float kBitMid = 20.0f;
        for (const WreckBit& bit : s.bits) {
            const Sprite b =
                outlined_bit(bit.kind)
                    ? render_model(bit.blocks, bit.pose, kBitCell, kBitCell, kBitMid, kBitMid)
                    : render_model_plain(bit.blocks, bit.pose, kBitCell, kBitCell, kBitMid,
                                         kBitMid);
            const int gx = kSiteX + static_cast<int>(std::lround(kSqrt2 * bit.dx));
            const int gy = kSiteY + static_cast<int>(std::lround(-0.5f * kSqrt2 * bit.dy));
            paste(pic, b, gx - kBitCell / 2, gy - kBitCell / 2);
        }
    }
    const float char01 = std::min(1.0f, l.age_s / kWreckFireS);
    paste(pic,
          render_model(char01 > 0.0f ? char_model(s.wreck, char01) : s.wreck.blocks,
                       wreck_pose(s.heading_deg), kSiteW, kSiteH, static_cast<float>(kSiteX),
                       static_cast<float>(kSiteY)),
          0, 0);
    if (l.smoke) {
        blast_pixels(wreck_smoke(s.extent.reach_u, s.extent.top_u, l.age_s, s.seed), mx, my, 1.0f,
                     0, 0, plot);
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

// The pictures of a row cut down to what any of them drew, and `margin` around it, so each frame
// is framed the same and the wreck stays put from cell to cell.
void crop_together(std::vector<Picture>& pics, int margin) {
    int x0 = kSiteW;
    int y0 = kSiteH;
    int x1 = -1;
    int y1 = -1;
    for (const Picture& p : pics) {
        for (int y = 0; y < p.h; ++y) {
            for (int x = 0; x < p.w; ++x) {
                if ((p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                              static_cast<std::size_t>(x)] >>
                     24u) != 0u) {
                    x0 = std::min(x0, x);
                    y0 = std::min(y0, y);
                    x1 = std::max(x1, x);
                    y1 = std::max(y1, y);
                }
            }
        }
    }
    if (x1 < 0) {
        return;
    }
    x0 = std::max(0, x0 - margin);
    y0 = std::max(0, y0 - margin);
    x1 = std::min(kSiteW - 1, x1 + margin);
    y1 = std::min(kSiteH - 1, y1 + margin);
    for (Picture& p : pics) {
        Picture out = clear_picture(x1 - x0 + 1, y1 - y0 + 1);
        for (int y = y0; y <= y1 && y < p.h; ++y) {
            for (int x = x0; x <= x1 && x < p.w; ++x) {
                out.pixels[static_cast<std::size_t>(y - y0) * static_cast<std::size_t>(out.w) +
                           static_cast<std::size_t>(x - x0)] =
                    p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                             static_cast<std::size_t>(x)];
            }
        }
        p = std::move(out);
    }
}

// A row of one site drawn several ways, framed together.
[[nodiscard]] CrashRow site_row(const std::string& label, const Site& s,
                                const std::vector<std::pair<Layers, std::string>>& frames) {
    std::vector<Picture> pics;
    pics.reserve(frames.size());
    for (const auto& [layers, caption] : frames) {
        pics.push_back(site_picture(s, layers));
    }
    crop_together(pics, 4);
    CrashRow row{label, {}};
    for (std::size_t i = 0; i < pics.size(); ++i) {
        row.cells.push_back({std::move(pics[i]), frames[i].second});
    }
    return row;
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
        CrashRow row{id == PlaneId::P26A ? "BOEING P-26A" : "MARTIN B-10B", {}};
        for (std::size_t i = 0; i < kLooks.size(); ++i) {
            const Site s = make_site(id, kLooks[i].angle_deg, 300u + static_cast<std::uint32_t>(i));
            Layers l;
            l.bits = true;
            std::vector<Picture> one{site_picture(s, l)};
            crop_together(one, 4);
            char caption[48];
            std::snprintf(caption, sizeof caption, "%s, PATCH R %d U", kLooks[i].caption,
                          static_cast<int>(std::lround(s.patch.radius_u)));
            row.cells.push_back({std::move(one.front()), caption});
        }
        rows.push_back(std::move(row));
    }
    // The patch alone, to judge its pixels: a fighter's and a bomber's size, two seeds each.
    CrashRow alone{"THE PATCH ALONE, TWO SEEDS AT EACH SIZE", {}};
    for (const float r : {14.0f, 27.0f}) {
        for (const std::uint32_t seed : {5u, 6u}) {
            char caption[32];
            std::snprintf(caption, sizeof caption, "R %d U, SEED %u", static_cast<int>(r),
                          static_cast<unsigned>(seed));
            alone.cells.push_back({wreck_patch_picture(r, seed), caption});
        }
    }
    rows.push_back(std::move(alone));
    return {"BURNT PATCH, UNDER THE WRECK ONLY: ITS FOOTPRINT + 3 U, SMALLER WHEN BITS ARE CLOSE "
            "(NEVER UNDER 80% OF THE FOOTPRINT), SO THE BITS LIE ON CLEAN GROUND. DRAWN: PATCH, "
            "BITS, WRECK",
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
    constexpr std::array<RowSpec, 4> kRows{
        {{PlaneId::P26A, kFighterAngle, 0.0f, "BOEING P-26A, SHALLOW: FROM THE ENGINE"},
         {PlaneId::B10B, kBomberAngle, 0.0f, "MARTIN B-10B, MIDDLE: FROM BOTH ENGINES"},
         {PlaneId::P26A, kFighterAngle, 8.0f,
          "BOEING P-26A, SHALLOW, BURNED 8 S IN THE AIR FIRST: LANDS AT THE 6 S STAGE"},
         {PlaneId::P26A, 70.0f, 0.0f,
          "BOEING P-26A, STEEP (EXTRA ROW): FROM THE GROUND WHERE THE NOSE WENT IN"}}};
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
        rows.push_back(site_row(spec.label, s, frames));
    }
    return {"THE FIRE OVER TWO MINUTES: RISING STRAIGHT UP, SPREADING AT 3, 6 AND 10 S, SHRINKING "
            "ALL AROUND FROM 90 S, OUT AT 120 S; CHARRED BY AGE. EACH CELL: WRECK ON ITS PATCH "
            "AND ITS FIRE (NO BITS, NO SMOKE)",
            cell_grid(rows)};
}

[[nodiscard]] CrashSection smoke_section() {
    constexpr std::array<float, 7> kAges{0.0f, 10.0f, 60.0f, 150.0f, 270.0f, 290.0f, 300.0f};
    std::vector<CrashRow> rows;
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        const bool fighter = id == PlaneId::P26A;
        const Site s = make_site(id, fighter ? kFighterAngle : kBomberAngle, 500u);
        std::vector<std::pair<Layers, std::string>> frames;
        for (const float age : kAges) {
            Layers l;
            l.age_s = age;
            l.fire = true;
            l.smoke = true;
            frames.emplace_back(l, seconds(age) + ", FIRE " + fire_state(age, 0.0f));
        }
        char label[96];
        std::snprintf(label, sizeof label, "%s: COLUMN %d U TALL",
                      fighter ? "BOEING P-26A, SHALLOW" : "MARTIN B-10B, MIDDLE",
                      static_cast<int>(std::lround(wreck_smoke_top_u(s.extent.reach_u))));
        rows.push_back(site_row(label, s, frames));
    }
    return {"THE SMOKE OVER FIVE MINUTES: BUILDS AS IT RISES, STANDS, THINS OVER THE LAST 60 S, "
            "GONE AT 300 S. EACH CELL: WRECK ON ITS PATCH, ITS SMOKE AND FIRE (NO BITS)",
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
            l.bits = true;
            l.fire = true;
            l.smoke = true;
            l.blast = true;
            frames.emplace_back(l, seconds(age));
        }
        char label[96];
        std::snprintf(label, sizeof label, "%s: SIZE %.1f, BLAST RADIUS %d U",
                      fighter ? "BOEING P-26A, SHALLOW" : "MARTIN B-10B, MIDDLE",
                      static_cast<double>(s.plane_size),
                      static_cast<int>(std::lround(crash_blast_radius(s.plane_size))));
        rows.push_back(site_row(label, s, frames));
    }
    return {
        "THE IMPACT: THE BOMBS' PIXEL BLAST, RADIUS 16 U X THE PLANE'S SIZE, OVER THE NEW SITE. "
        "THE VIEW SHAKES 1-2 PX FOR 0.33 S WITHIN 4 RADII (BLAST_SHAKE, AS A BOMB'S)",
        cell_grid(rows)};
}

[[nodiscard]] CrashSection whole_section() {
    constexpr std::array<float, 6> kAges{0.0f, 10.0f, 60.0f, 110.0f, 150.0f, 300.0f};
    std::vector<CrashRow> rows;
    for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
        const bool fighter = id == PlaneId::P26A;
        const Site s = make_site(id, fighter ? kFighterAngle : kBomberAngle, 700u);
        std::vector<std::pair<Layers, std::string>> frames;
        for (const float age : kAges) {
            Layers l;
            l.age_s = age;
            l.bits = true;
            l.fire = true;
            l.smoke = true;
            const std::string state = wreck_fire_strength(age) > 0.0f
                                          ? "FIRE " + fire_state(age, 0.0f)
                                      : age < kWreckSmokeS ? "SMOKE, FIRE OUT"
                                                           : "BURNT OUT";
            frames.emplace_back(l, seconds(age) + ": " + state);
        }
        rows.push_back(
            site_row(fighter ? "BOEING P-26A, SHALLOW" : "MARTIN B-10B, MIDDLE", s, frames));
    }
    return {"THE WHOLE SITE: PATCH, BITS, WRECK, FIRE AND SMOKE (THE BLAST LEFT OUT: SEE THE "
            "IMPACT)",
            cell_grid(rows)};
}

} // namespace

std::vector<CrashSection> wreck_fx_sections() {
    std::vector<CrashSection> out;
    out.push_back(patch_section());
    out.push_back(fire_section());
    out.push_back(smoke_section());
    out.push_back(impact_section());
    out.push_back(whole_section());
    return out;
}

} // namespace wof
