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
                      float heading_deg, const DragPath* path) {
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
    if (path != nullptr) {
        for (const GroundPt& p : path->points) {
            reach = std::max({reach, std::abs(p.x), std::abs(p.y)});
        }
    }
    constexpr float kRoot2 = std::numbers::sqrt2_v<float>;
    const int half_w = static_cast<int>(std::ceil(kRoot2 * reach)) + 24;
    const int half_h = static_cast<int>(std::ceil(1.6f * reach)) + 24;
    Picture pic = clear_picture(2 * half_w, 2 * half_h);
    const auto ox = static_cast<float>(half_w);
    const auto oy = static_cast<float>(half_h);
    // The path's centreline, a pixel wide, under everything (a check, not the furrow's look).
    if (kShowPathGuide && path != nullptr && path->points.size() > 1) {
        for (std::size_t i = 1; i < path->points.size(); ++i) {
            const GroundPt a = path->points[i - 1];
            const GroundPt b = path->points[i];
            const ScreenPt sa = to_screen(a.x, a.y);
            const ScreenPt sb = to_screen(b.x, b.y);
            const int steps =
                1 +
                static_cast<int>(std::ceil(std::max(std::abs(sb.x - sa.x), std::abs(sb.y - sa.y))));
            for (int k = 0; k <= steps; ++k) {
                const float t = static_cast<float>(k) / static_cast<float>(steps);
                const int x = static_cast<int>(std::floor(ox + sa.x + (sb.x - sa.x) * t));
                const int y = static_cast<int>(std::floor(oy + sa.y + (sb.y - sa.y) * t));
                if (x >= 0 && y >= 0 && x < pic.w && y < pic.h) {
                    pic.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(pic.w) +
                               static_cast<std::size_t>(x)] = kPathGuide;
                }
            }
        }
    }
    // The bits lie on the ground: each baked in a cell of its own (big enough for a bomber's torn
    // tail), put where it lies.
    for (const WreckBit& bit : bits) {
        float bit_reach = 1.0f;
        for (const Block& b : bit.blocks) {
            for (const Vec3& c : b.corners) {
                bit_reach = std::max({bit_reach, std::abs(c.x), std::abs(c.y), c.z});
            }
        }
        const int cell = std::max(40, 2 * static_cast<int>(std::ceil(1.8f * bit_reach)) + 8);
        const auto mid = static_cast<float>(cell / 2);
        const Sprite s = outlined_bit(bit.kind)
                             ? render_model(bit.blocks, bit.pose, cell, cell, mid, mid)
                             : render_model_plain(bit.blocks, bit.pose, cell, cell, mid, mid);
        const int gx = static_cast<int>(std::lround(ox + kRoot2 * bit.dx));
        const int gy = static_cast<int>(std::lround(oy - 0.5f * kRoot2 * bit.dy));
        paste(pic, s, gx - cell / 2, gy - cell / 2);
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
constexpr std::array<LookSpec, 3> kLooks{{{WreckLook::Steep, 70.0f, "STEEP 70: SCRAP PILE"},
                                          {WreckLook::Middle, 35.0f, "MIDDLE 35: TORN UP"},
                                          {WreckLook::Shallow, 5.0f, "SHALLOW 5: SCRATCHED UP"}}};

[[nodiscard]] std::uint32_t seed_of(PlaneId id, int salt) noexcept {
    return 7919u * (static_cast<std::uint32_t>(id) + 1u) + static_cast<std::uint32_t>(salt);
}

// A picture widened with clear columns on both sides to at least `w` pixels, so a small wreck's
// caption fits under it.
[[nodiscard]] Picture widened(const Picture& p, int w) {
    if (p.w >= w) {
        return p;
    }
    Picture out = clear_picture(w, p.h);
    const int left = (w - p.w) / 2;
    for (int y = 0; y < p.h; ++y) {
        for (int x = 0; x < p.w; ++x) {
            out.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                       static_cast<std::size_t>(x + left)] =
                p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                         static_cast<std::size_t>(x)];
        }
    }
    return out;
}

// A plane's wreck as it crashed at `angle_deg` (its look from wreck_look), with what tore off and
// its bits along its drag path.
[[nodiscard]] Picture crash_of(PlaneId id, float angle_deg, std::uint32_t parts, std::uint32_t seed,
                               float heading_deg = kHeading, float char01 = 0.0f) {
    const CrashWreck c = crash_wreck(id, angle_deg, heading_deg, parts, seed);
    return widened(wreck_picture(char01 > 0.0f ? char_model(c.wreck, char01) : c.wreck.blocks,
                                 c.bits, heading_deg, &c.path),
                   36);
}

// What a Shallow crash tore off, for a caption: "TAIL, PROP" and the like.
[[nodiscard]] std::string torn_caption(PlaneId id, std::uint32_t parts, std::uint32_t seed) {
    const PlaneType& t = plane_type(id);
    std::string out;
    for (const Torn& torn :
         torn_parts(plane_model(t.model), t.jet, WreckLook::Shallow, parts, seed)) {
        const char* side = torn.part == Part::LeftWing ? "L " : "R ";
        std::string name;
        switch (torn.what) {
        case TornPart::Wing:
            name = std::string(side) + (t.engines == 2 ? "WING+ENGINE" : "WING");
            break;
        case TornPart::Wingtip:
            name = std::string(side) + "TIP";
            break;
        case TornPart::Wheels:
            name = "WHEELS";
            break;
        case TornPart::Propeller:
            name = "PROP";
            break;
        case TornPart::Tail:
            name = "TAIL";
            break;
        }
        out += (out.empty() ? "" : ", ") + name;
    }
    return out;
}

[[nodiscard]] CrashRow looks_row(PlaneId id, std::uint32_t parts, const std::string& label,
                                 int salt = 0) {
    CrashRow row{label, {}};
    for (std::size_t i = 0; i < kLooks.size(); ++i) {
        const std::uint32_t seed = seed_of(id, salt + static_cast<int>(i));
        std::string caption = kLooks[i].caption;
        if (kLooks[i].look == WreckLook::Shallow) {
            caption += ", OFF: " + torn_caption(id, parts, seed);
        }
        row.cells.push_back({crash_of(id, kLooks[i].angle_deg, parts, seed), caption});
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
    // Every plane in the three looks (the secret F-22 stays off).
    constexpr std::array<PlaneId, 6> kFighters{PlaneId::P12E,  PlaneId::P26A,  PlaneId::P36A,
                                               PlaneId::Ar65E, PlaneId::He51B, PlaneId::Bf109B};
    constexpr std::array<PlaneId, 4> kBombers{PlaneId::B6A, PlaneId::Do23G, PlaneId::B10B,
                                              PlaneId::He111B2};
    const auto blades_label = [](PlaneId id) {
        char text[64];
        std::snprintf(text, sizeof text, "%s, %d BLADES", upper(plane_type(id).name).c_str(),
                      propeller_blades(id));
        return std::string(text);
    };
    std::vector<CrashRow> fighters;
    for (const PlaneId id : kFighters) {
        fighters.push_back(looks_row(id, kAllParts, blades_label(id)));
    }
    out.push_back({"WRECKS: THE HARDER IT HIT, THE LESS PLANE IS LEFT. EACH FIGHTER IN THE THREE "
                   "LOOKS, HEADING 120, WITH WHAT TORE OFF AND ITS BITS ALONG ITS DRAG PATH",
                   cell_grid(fighters)});
    std::vector<CrashRow> bombers;
    for (const PlaneId id : kBombers) {
        bombers.push_back(looks_row(id, kAllParts, blades_label(id)));
    }
    out.push_back({"WRECKS: EACH BOMBER IN THE THREE LOOKS (A TWIN KEEPS BOTH ENGINES: ON ITS "
                   "TORN-OFF WINGS WHEN MIDDLE)",
                   cell_grid(bombers)});

    // Each wreck is different: the same plane and look from other seeds.
    {
        constexpr std::array<int, 4> kSalts{100, 101, 102, 103};
        std::vector<CrashRow> rows;
        struct SeedSpec {
            PlaneId id;
            float angle_deg;
            const char* label;
        };
        constexpr std::array<SeedSpec, 5> kSeeded{
            {{PlaneId::P26A, 70.0f, "BOEING P-26A, STEEP"},
             {PlaneId::P26A, 35.0f, "BOEING P-26A, MIDDLE"},
             {PlaneId::P26A, 5.0f, "BOEING P-26A, SHALLOW"},
             {PlaneId::He51B, 5.0f, "HEINKEL HE 51B, SHALLOW"},
             {PlaneId::He111B2, 5.0f, "HEINKEL HE 111B-2, SHALLOW"}}};
        for (const SeedSpec& spec : kSeeded) {
            CrashRow row{spec.label, {}};
            for (const int salt : kSalts) {
                const std::uint32_t seed = seed_of(spec.id, salt);
                char caption[64];
                std::snprintf(caption, sizeof caption, "SEED %u", static_cast<unsigned>(seed));
                std::string text = caption;
                if (wreck_look(spec.angle_deg) == WreckLook::Shallow) {
                    text += ", OFF: " + torn_caption(spec.id, kAllParts, seed);
                }
                row.cells.push_back({crash_of(spec.id, spec.angle_deg, kAllParts, seed), text});
            }
            rows.push_back(std::move(row));
        }
        out.push_back(
            {"EVERY WRECK DIFFERENT: THE SAME PLANE AND LOOK FROM FOUR SEEDS (SHALLOW: 1 TO "
             "3 PARTS TORN OFF, PICKED FROM THE SEED)",
             cell_grid(rows)});
    }

    // A Shallow twin can lose a whole wing with its engine (owner, 2026-12-03): the first three
    // seeds from 500 that tear one off, for each twin.
    {
        std::vector<CrashRow> rows;
        for (const PlaneId id : kBombers) {
            CrashRow row{upper(plane_type(id).name), {}};
            const std::vector<Block> model = plane_model(plane_type(id).model);
            for (std::uint32_t seed = 500; seed < 900 && row.cells.size() < 3; ++seed) {
                const auto torn = torn_parts(model, false, WreckLook::Shallow, kAllParts, seed);
                if (std::none_of(torn.begin(), torn.end(),
                                 [](const Torn& t) { return t.what == TornPart::Wing; })) {
                    continue;
                }
                char caption[24];
                std::snprintf(caption, sizeof caption,
                              "SEED %u, OFF: ", static_cast<unsigned>(seed));
                row.cells.push_back({crash_of(id, 5.0f, kAllParts, seed),
                                     caption + torn_caption(id, kAllParts, seed)});
            }
            rows.push_back(std::move(row));
        }
        out.push_back({"TWINS, SHALLOW: A WHOLE WING TORN OFF WITH ITS ENGINE AND PROPELLER, LYING "
                       "ALONG THE PATH. THE WRECK KEEPS ONE ENGINE, WHERE ITS FIRE STARTS",
                       cell_grid(rows)});
    }

    // The bits and the drag path by crash angle: more, farther and longer the shallower.
    {
        constexpr std::array<float, 6> kAngles{2.0f, 10.0f, 18.0f, 25.0f, 45.0f, 60.0f};
        std::vector<CrashRow> rows;
        for (const PlaneId id : {PlaneId::P26A, PlaneId::B10B}) {
            CrashRow row{upper(plane_type(id).name), {}};
            const float length = model_length(plane_model(plane_type(id).model));
            for (const float a : kAngles) {
                const WreckLook look = wreck_look(a);
                const CrashWreck c = crash_wreck(id, a, kHeading, kAllParts, seed_of(id, 20));
                int strewn = 0;
                for (const WreckBit& bit : c.bits) {
                    strewn += bit.torn ? 0 : 1;
                }
                char caption[64];
                if (look == WreckLook::Steep) {
                    std::snprintf(caption, sizeof caption, "%d DEG: NO PATH, NO BITS",
                                  static_cast<int>(a));
                } else {
                    std::snprintf(caption, sizeof caption, "%d DEG: PATH %.1f LENGTHS, %d BITS",
                                  static_cast<int>(a),
                                  static_cast<double>(drag_path_length(look, a, length) / length),
                                  strewn);
                }
                row.cells.push_back({crash_of(id, a, kAllParts, seed_of(id, 20)), caption});
            }
            rows.push_back(std::move(row));
        }
        out.push_back(
            {"STREWN BITS AND THE DRAG PATH BY CRASH ANGLE: 1 PLANE LENGTH AT 50 DEG TO 3 "
             "AT 0, THE BITS ALONG AND BESIDE IT. NONE WHEN STEEP. (THE FURROW ITSELF "
             "IS DRAWN ON THE GROUND NEXT)",
             cell_grid(rows)});
    }

    // Parts lost in the air stay missing.
    {
        const std::uint32_t no_left = kAllParts & ~part_bit(Part::LeftWing);
        const std::uint32_t no_right = kAllParts & ~part_bit(Part::RightWing);
        const std::uint32_t no_tail = kAllParts & ~part_bit(Part::Tail);
        std::vector<CrashRow> rows;
        rows.push_back(looks_row(PlaneId::P26A, no_left, "BOEING P-26A, LEFT WING SHOT OFF"));
        rows.push_back(looks_row(PlaneId::P26A, no_tail, "BOEING P-26A, TAIL CUT LOOSE"));
        rows.push_back(looks_row(PlaneId::B10B, no_right, "MARTIN B-10B, RIGHT WING SHOT OFF"));
        rows.push_back(looks_row(PlaneId::B10B, no_tail, "MARTIN B-10B, TAIL CUT LOOSE"));
        out.push_back(
            {"LOST IN THE AIR, MISSING ON THE WRECK: LESS SCRAP, AND NOTHING THERE TO TEAR "
             "OFF",
             cell_grid(rows)});
    }

    // Charring, from the engines outward.
    {
        constexpr std::array<float, 5> kChar{0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
        struct CharSpec {
            PlaneId id;
            float angle_deg;
            const char* label;
        };
        constexpr std::array<CharSpec, 3> kCharred{
            {{PlaneId::He51B, 70.0f, "HEINKEL HE 51B, STEEP: FROM THE ENGINE CHUNKS AT THE FRONT"},
             {PlaneId::B10B, 35.0f, "MARTIN B-10B, MIDDLE: FROM BOTH ENGINES, ON THE TORN WINGS"},
             {PlaneId::P36A, 5.0f, "CURTISS P-36A, SHALLOW: FROM THE ENGINE"}}};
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
        out.push_back({"CHARRING OVER THE 2 MINUTE FIRE, TO A BURNT SHELL (THE BITS AND TORN-OFF "
                       "PARTS KEEP THEIR PAINT)",
                       cell_grid(rows)});
    }

    // A fighter in each look at four headings, to check every way reads.
    {
        constexpr std::array<float, 4> kHeadingsShown{0.0f, 90.0f, 180.0f, 270.0f};
        std::vector<CrashRow> rows;
        for (const LookSpec& look : kLooks) {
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
