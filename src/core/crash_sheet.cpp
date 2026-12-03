#include "core/crash_sheet.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>

#include "core/body.hpp"
#include "core/fighter.hpp"
#include "core/planes.hpp"

namespace wof {

Picture clear_picture(int w, int h) {
    Picture p;
    p.w = std::max(0, w);
    p.h = std::max(0, h);
    p.pixels.assign(static_cast<std::size_t>(p.w) * static_cast<std::size_t>(p.h), 0u);
    return p;
}

void paste(Picture& onto, const Sprite& s, int x, int y) {
    for (int sy = 0; sy < s.h; ++sy) {
        const int py = y + sy;
        if (py < 0 || py >= onto.h) {
            continue;
        }
        for (int sx = 0; sx < s.w; ++sx) {
            const int px = x + sx;
            const Colour c = s.at(sx, sy);
            if (px < 0 || px >= onto.w || (c >> 24u) == 0u) {
                continue;
            }
            onto.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(onto.w) +
                        static_cast<std::size_t>(px)] = c;
        }
    }
}

Picture cropped(const Picture& p, int margin) {
    int x0 = p.w;
    int y0 = p.h;
    int x1 = -1;
    int y1 = -1;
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
    if (x1 < 0) {
        return clear_picture(2 * margin + 1, 2 * margin + 1);
    }
    Picture out = clear_picture(x1 - x0 + 1 + 2 * margin, y1 - y0 + 1 + 2 * margin);
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            out.pixels[static_cast<std::size_t>(y - y0 + margin) * static_cast<std::size_t>(out.w) +
                       static_cast<std::size_t>(x - x0 + margin)] =
                p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                         static_cast<std::size_t>(x)];
        }
    }
    return out;
}

void blit_enlarged(Canvas& c, const Picture& p, int x, int y, int k) {
    for (int py = 0; py < p.h; ++py) {
        for (int px = 0; px < p.w; ++px) {
            const Colour colour =
                p.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(p.w) +
                         static_cast<std::size_t>(px)];
            if ((colour >> 24u) != 0u) {
                c.fill({x + px * k, y + py * k, k, k}, colour);
            }
        }
    }
}

Picture wreck_picture(const std::vector<Block>& blocks, const std::vector<WreckBit>& bits,
                      float heading_deg) {
    // Room for the longest trail (three lengths and a bit behind) on every side of the origin.
    float reach = 1.0f;
    for (const Block& b : blocks) {
        for (const Vec3& c : b.corners) {
            reach = std::max({reach, std::abs(c.x), std::abs(c.y), c.z});
        }
    }
    for (const WreckBit& bit : bits) {
        reach = std::max({reach, std::abs(bit.dx), std::abs(bit.dy)});
    }
    constexpr float kRoot2 = std::numbers::sqrt2_v<float>;
    const int half_w = static_cast<int>(std::ceil(kRoot2 * reach)) + 16;
    const int half_h = static_cast<int>(std::ceil(1.6f * reach)) + 16;
    Picture pic = clear_picture(2 * half_w, 2 * half_h);
    const auto ox = static_cast<float>(half_w);
    const auto oy = static_cast<float>(half_h);
    // The bits lie on the ground: each baked in a small cell of its own, put where it lies.
    constexpr int kBitCell = 40;
    constexpr float kBitMid = 20.0f;
    for (const WreckBit& bit : bits) {
        const Sprite s =
            outlined_bit(bit.kind)
                ? render_model(bit.blocks, bit.pose, kBitCell, kBitCell, kBitMid, kBitMid)
                : render_model_plain(bit.blocks, bit.pose, kBitCell, kBitCell, kBitMid, kBitMid);
        const int gx = static_cast<int>(std::lround(ox + kRoot2 * bit.dx));
        const int gy = static_cast<int>(std::lround(oy - 0.5f * kRoot2 * bit.dy));
        paste(pic, s, gx - kBitCell / 2, gy - kBitCell / 2);
    }
    paste(pic, render_model(blocks, wreck_pose(heading_deg), pic.w, pic.h, ox, oy), 0, 0);
    return cropped(pic, 3);
}

Canvas cell_grid(const std::vector<CrashRow>& rows) {
    constexpr int k = kCrashZoom;
    constexpr int kMargin = 6;
    constexpr int kGap = 6;
    constexpr int kLabelH = 9;
    constexpr int kCaptionH = 10;
    int w = 0;
    int h = kMargin;
    for (const CrashRow& row : rows) {
        int across = kMargin;
        int tall = 0;
        for (const CrashCell& cell : row.cells) {
            across += cell.art.w * k + kGap;
            tall = std::max(tall, cell.art.h * k);
        }
        w = std::max(w, across + kMargin);
        h += kLabelH + tall + kCaptionH + kGap;
    }
    Canvas c(std::max(w, 1), h + kMargin);
    c.clear(kCrashBack);
    int top = kMargin;
    for (const CrashRow& row : rows) {
        int tall = 0;
        for (const CrashCell& cell : row.cells) {
            tall = std::max(tall, cell.art.h * k);
        }
        c.text(kMargin, top, row.label, kCrashInk);
        top += kLabelH;
        int left = kMargin;
        for (const CrashCell& cell : row.cells) {
            const int cw = cell.art.w * k;
            c.fill({left, top, cw, tall}, kCrashGround);
            // Standing on the bottom of the cell, so the rows' wrecks line up.
            blit_enlarged(c, cell.art, left, top + tall - cell.art.h * k, k);
            c.text(left + 2, top + tall + 3, cell.caption, kCrashDim);
            left += cw + kGap;
        }
        top += tall + kCaptionH + kGap;
    }
    return c;
}

namespace {

constexpr float kHeading = 120.0f; // every wreck on the sheet crashed heading east-south-east

struct LookSpec {
    WreckLook look;
    float angle_deg;
    const char* caption;
};
constexpr std::array<LookSpec, 3> kLooks{{{WreckLook::Steep, 70.0f, "STEEP, 70 DEG"},
                                          {WreckLook::Middle, 35.0f, "MIDDLE, 35 DEG"},
                                          {WreckLook::Shallow, 5.0f, "SHALLOW, 5 DEG"}}};

[[nodiscard]] std::uint32_t seed_of(PlaneId id, int salt) noexcept {
    return 7919u * (static_cast<std::uint32_t>(id) + 1u) + static_cast<std::uint32_t>(salt);
}

// A plane's wreck as it crashed at `angle_deg` (its look from wreck_look), with its bits.
[[nodiscard]] Picture crash_of(PlaneId id, float angle_deg, std::uint32_t parts, std::uint32_t seed,
                               float heading_deg = kHeading, float char01 = 0.0f) {
    const PlaneType& t = plane_type(id);
    const std::vector<Block> model = plane_model(t.model);
    const WreckLook look = wreck_look(angle_deg);
    const Wreck w = crumple(model, look, parts, seed, t.jet);
    const std::vector<WreckBit> bits = wreck_bits(model, t.jet, look, angle_deg, heading_deg, seed);
    return wreck_picture(char01 > 0.0f ? char_model(w, char01) : w.blocks, bits, heading_deg);
}

[[nodiscard]] CrashRow looks_row(PlaneId id, std::uint32_t parts, const std::string& label) {
    CrashRow row{label, {}};
    for (std::size_t i = 0; i < kLooks.size(); ++i) {
        row.cells.push_back(
            {crash_of(id, kLooks[i].angle_deg, parts, seed_of(id, static_cast<int>(i))),
             kLooks[i].caption});
    }
    return row;
}

[[nodiscard]] std::string upper(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        if (ch >= 'a' && ch <= 'z') {
            ch = static_cast<char>(ch - 'a' + 'A');
        }
    }
    return out;
}

} // namespace

std::vector<CrashSection> wreck_sections() {
    std::vector<CrashSection> out;
    // (a) Every plane in the three looks (the secret F-22 stays off).
    constexpr std::array<PlaneId, 6> kFighters{PlaneId::P12E,  PlaneId::P26A,  PlaneId::P36A,
                                               PlaneId::Ar65E, PlaneId::He51B, PlaneId::Bf109B};
    constexpr std::array<PlaneId, 4> kBombers{PlaneId::B6A, PlaneId::Do23G, PlaneId::B10B,
                                              PlaneId::He111B2};
    std::vector<CrashRow> fighters;
    for (const PlaneId id : kFighters) {
        fighters.push_back(looks_row(id, kAllParts, upper(plane_type(id).name)));
    }
    out.push_back({"WRECKS: EACH FIGHTER IN THE THREE LOOKS, HEADING 120 DEG, WITH ITS BITS",
                   cell_grid(fighters)});
    std::vector<CrashRow> bombers;
    for (const PlaneId id : kBombers) {
        bombers.push_back(looks_row(id, kAllParts, upper(plane_type(id).name)));
    }
    out.push_back({"WRECKS: EACH BOMBER IN THE THREE LOOKS", cell_grid(bombers)});

    // The bits by crash angle: more and farther the shallower.
    {
        constexpr std::array<float, 6> kAngles{2.0f, 10.0f, 18.0f, 25.0f, 45.0f, 60.0f};
        std::vector<CrashRow> rows;
        for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
            CrashRow row{upper(plane_type(id).name), {}};
            for (const float a : kAngles) {
                char caption[24];
                std::snprintf(caption, sizeof caption, "%d DEG", static_cast<int>(a));
                row.cells.push_back({crash_of(id, a, kAllParts, seed_of(id, 20)), caption});
            }
            rows.push_back(std::move(row));
        }
        out.push_back({"STREWN BITS BY CRASH ANGLE: A TRAIL WHEN SHALLOW, A FEW CLOSE WHEN MIDDLE, "
                       "NONE WHEN STEEP",
                       cell_grid(rows)});
    }

    // (b) Parts lost in the air stay missing.
    {
        const std::uint32_t no_left = kAllParts & ~part_bit(Part::LeftWing);
        const std::uint32_t no_right = kAllParts & ~part_bit(Part::RightWing);
        const std::uint32_t no_tail = kAllParts & ~part_bit(Part::Tail);
        std::vector<CrashRow> rows;
        rows.push_back(looks_row(PlaneId::P26A, no_left, "BOEING P-26A, LEFT WING SHOT OFF"));
        rows.push_back(looks_row(PlaneId::P26A, no_tail, "BOEING P-26A, TAIL CUT LOOSE"));
        rows.push_back(looks_row(PlaneId::B10B, no_right, "MARTIN B-10B, RIGHT WING SHOT OFF"));
        rows.push_back(looks_row(PlaneId::B10B, no_tail, "MARTIN B-10B, TAIL CUT LOOSE"));
        out.push_back({"LOST IN THE AIR, MISSING ON THE WRECK", cell_grid(rows)});
    }

    // (c) Charring, from the engines outward.
    {
        constexpr std::array<float, 5> kChar{0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
        struct CharSpec {
            PlaneId id;
            float angle_deg;
            const char* label;
        };
        constexpr std::array<CharSpec, 2> kCharred{
            {{PlaneId::P36A, 5.0f, "CURTISS P-36A, SHALLOW: FROM THE ENGINE"},
             {PlaneId::B10B, 35.0f, "MARTIN B-10B, MIDDLE: FROM BOTH ENGINES"}}};
        std::vector<CrashRow> rows;
        for (const CharSpec& spec : kCharred) {
            CrashRow row{spec.label, {}};
            for (const float ch : kChar) {
                char caption[24];
                std::snprintf(caption, sizeof caption, "%d PERCENT",
                              static_cast<int>(std::lround(ch * 100.0f)));
                Picture art = crash_of(spec.id, spec.angle_deg, kAllParts, seed_of(spec.id, 40),
                                       kHeading, ch);
                row.cells.push_back({std::move(art), caption});
            }
            rows.push_back(std::move(row));
        }
        out.push_back({"CHARRING OVER THE FIRE'S 2 MINUTES, TO A BURNT SHELL (BITS DON'T BURN)",
                       cell_grid(rows)});
    }

    // One wreck at four headings, steep and shallow, to check every way reads.
    {
        constexpr std::array<float, 4> kHeadingsShown{0.0f, 90.0f, 180.0f, 270.0f};
        std::vector<CrashRow> rows;
        for (const LookSpec& look : {kLooks[0], kLooks[2]}) {
            CrashRow row{std::string("BOEING P-26A, ") + look.caption, {}};
            for (const float hd : kHeadingsShown) {
                char caption[24];
                std::snprintf(caption, sizeof caption, "HEADING %d", static_cast<int>(hd));
                row.cells.push_back({crash_of(PlaneId::P26A, look.angle_deg, kAllParts,
                                              seed_of(PlaneId::P26A, 60), hd),
                                     caption});
            }
            rows.push_back(std::move(row));
        }
        out.push_back({"HEADINGS", cell_grid(rows)});
    }
    return out;
}

std::vector<CrashSection> crash_sheet_sections() {
    std::vector<CrashSection> out = wreck_sections();
    // Further sections go here (wof-texture: the burnt patch, the fire, the smoke, the impact).
    for (CrashSection& s : wreck_fx_sections()) {
        out.push_back(std::move(s));
    }
    return out;
}

Canvas compose_crash_sheet(const std::vector<CrashSection>& sections) {
    constexpr int kMargin = 12;
    constexpr int kTitleH = 10;
    constexpr int kGap = 14;
    int w = 0;
    int h = kMargin;
    for (const CrashSection& s : sections) {
        w = std::max(w, s.canvas.width());
        h += kTitleH + s.canvas.height() + kGap;
    }
    Canvas c(w + 2 * kMargin, h + kMargin - kGap);
    c.clear(kCrashBack);
    int top = kMargin;
    for (const CrashSection& s : sections) {
        c.text(kMargin, top, s.title, kCrashInk);
        top += kTitleH;
        c.blit(Picture{s.canvas.width(), s.canvas.height(), s.canvas.pixels()}, kMargin, top);
        top += s.canvas.height() + kGap;
    }
    return c;
}

Canvas crash_sheet() {
    return compose_crash_sheet(crash_sheet_sections());
}

} // namespace wof
