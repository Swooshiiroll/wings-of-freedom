#include "core/bomb_sheet.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>

#include "core/blast_fx.hpp"
#include "core/crater.hpp"
#include "core/pixel_font.hpp"
#include "core/raster.hpp"

namespace wof {
namespace {

constexpr Colour kGround = rgb(98, 140, 70); // pasture green, to judge how it reads on the ground
constexpr Colour kBack = rgb(24, 26, 22);
constexpr Colour kInk = rgb(236, 232, 204);
constexpr Colour kDim = rgb(150, 150, 130);

// Blits a 1x sprite enlarged `k` times, its top-left at (x, y); clear pixels leave what's there.
void blit_sprite(Canvas& c, const Sprite& s, int x, int y, int k) {
    for (int sy = 0; sy < s.h; ++sy) {
        for (int sx = 0; sx < s.w; ++sx) {
            const Colour px = s.at(sx, sy);
            if ((px >> 24u) == 0u) {
                continue;
            }
            c.fill({x + sx * k, y + sy * k, k, k}, px);
        }
    }
}

struct PoseSpec {
    const char* label;
    float vx;
    float vy;
    float vz;
};

// From just released, level, to nearly down; the last is falling the other way, to check every
// heading reads.
constexpr std::array<PoseSpec, 4> kPoses = {{{"RELEASED", 150.0f, 0.0f, 0.0f},
                                             {"MID FALL", 150.0f, 0.0f, -75.0f},
                                             {"NEARLY DOWN", 150.0f, 0.0f, -147.0f},
                                             {"NW", -106.0f, 106.0f, -100.0f}}};

struct WeightSpec {
    const char* label;
    float lb;
    bool outlined;
};
constexpr std::array<WeightSpec, 4> kWeights = {{{"10 KG", 22.05f, true},
                                                 {"100 LB", 100.0f, true},
                                                 {"500 LB", 500.0f, true},
                                                 {"100 LB, NO OUTLINE", 100.0f, false}}};

// One frame of a blast: a ground-coloured cell `cw` x `ch` px (at 1x) enlarged `k` times, the
// blast of `radius_u` at `age_s` standing on its ground point (gx, gy), and the age underneath.
void blast_frame(Canvas& c, int x, int y, int cw, int ch, int gx, int gy, int k, float radius_u,
                 float age_s) {
    c.fill({x, y, cw * k, ch * k}, kGround);
    const BlastShape s = blast_shape(radius_u, age_s, 11);
    blast_pixels(s, gx, gy, 1.0f, 0, 0, [&](int px, int py, Colour colour) {
        if (px >= 0 && py >= 0 && px < cw && py < ch) {
            c.fill({x + px * k, y + py * k, k, k}, colour);
        }
    });
    char label[24];
    std::snprintf(label, sizeof label, "%.2f S", static_cast<double>(age_s));
    c.text(x + 3, y + ch * k + 4, label, kDim);
}

} // namespace

Canvas bomb_sheet(float px_100lb, float min_px) {
    constexpr int kScale = 6;
    constexpr int kMargin = 12;
    constexpr int kCell = 30 * kScale; // room for the biggest bomb's cell at this enlargement
    constexpr int kLabel = 14;
    struct NationSpec {
        Nation nation;
        const char* title;
    };
    constexpr std::array<NationSpec, 4> kNations = {{{Nation::US, "US: AN-M STYLE"},
                                                     {Nation::Germany, "GERMANY: SC STYLE"},
                                                     {Nation::UK, "UK: 250 LB GP STYLE"},
                                                     {Nation::Japan, "JAPAN: TYPE 97 STYLE"}}};
    const int nations = static_cast<int>(kNations.size());
    const int columns = static_cast<int>(kPoses.size());
    const int block_w = columns * kCell;
    const int w = kMargin * (nations + 1) + block_w * nations;
    const int rows = static_cast<int>(kWeights.size());
    const int bombs_h = kMargin * 2 + 16 + rows * (kCell + kLabel);
    constexpr int kBlastA = 16 + 64 * 3 + kLabel;    // a 100 lb blast, frame by frame
    constexpr int kBlastB = 16 + 100 * 2 + kLabel;   // a 10 kg blast and a 500 lb one
    constexpr int kCraterRow = 16 + 40 * 4 + kLabel; // the crater at three sizes, and others
    const int h = bombs_h + kBlastA + kBlastB + kCraterRow + kMargin;
    Canvas c(w, h);
    c.clear(kBack);

    for (int n = 0; n < nations; ++n) {
        const int left = kMargin + n * (block_w + kMargin);
        const NationSpec& nation = kNations[static_cast<std::size_t>(n)];
        c.text(left, kMargin, nation.title, kInk);
        for (int r = 0; r < rows; ++r) {
            const int top = kMargin + 16 + r * (kCell + kLabel);
            c.fill({left, top, block_w, kCell}, kGround);
            const float lb = kWeights[static_cast<std::size_t>(r)].lb;
            const float px = bomb_px_at(lb, px_100lb, min_px, 1.0f);
            const auto model = bomb_model(nation.nation, lb, px);
            const int cell = bomb_cell_px(model);
            for (int p = 0; p < columns; ++p) {
                const PoseSpec& pose = kPoses[static_cast<std::size_t>(p)];
                const Pose at = bomb_pose(pose.vx, pose.vy, pose.vz);
                const float mid = static_cast<float>(cell) * 0.5f;
                // As the game draws them (bomb_drawn: with the thin blocks' skeletons, #305), at
                // the share the floor may have raised them to.
                const Drawn drawn = bomb_drawn(px / px_100lb);
                const Sprite s =
                    kWeights[static_cast<std::size_t>(r)].outlined
                        ? render_model(model, at, cell, cell, mid, mid, kAllParts, {}, {}, drawn)
                        : render_model_plain(model, at, cell, cell, mid, mid, drawn);
                const int x = left + p * kCell + (kCell - cell * kScale) / 2;
                const int y = top + (kCell - cell * kScale) / 2;
                blit_sprite(c, s, x, y, kScale);
                if (r == rows - 1) {
                    c.text(left + p * kCell + 4, top + kCell + 4, pose.label, kDim);
                }
                // Today's bomb, a 3 x 2 dark rectangle, for comparison.
                if (n == 0 && r == 1 && p == columns - 1) {
                    const int tx = left + (p + 1) * kCell - 4 * kScale - 10;
                    c.fill({tx, top + 12, 3 * kScale, 2 * kScale}, rgb(36, 38, 30));
                    c.text(tx - 6, top + 12 + 2 * kScale + 4, "TODAY", kDim);
                }
            }
            c.text(left + 4, top + 4, kWeights[static_cast<std::size_t>(r)].label, kInk);
        }
    }
    // The blast, a 100 lb bomb's (radius 20 u), from the flash to the last wisps of smoke.
    int top = bombs_h - kMargin;
    c.text(kMargin, top,
           "BLAST, 100 LB (RADIUS 20 U): FLASH, FIREBALL, FLECKS AND RING, THEN SMOKE", kInk);
    constexpr std::array<float, 6> kHundred = {0.05f, 0.20f, 0.50f, 0.90f, 1.50f, 3.00f};
    for (std::size_t i = 0; i < kHundred.size(); ++i) {
        blast_frame(c, kMargin + static_cast<int>(i) * (64 * 3 + 8), top + 16, 64, 64, 32, 46, 3,
                    20.0f, kHundred[i]);
    }
    // The same at the other weights: a 10 kg bomb (radius 12 u) and a 500 lb one (34 u).
    top += kBlastA;
    c.text(kMargin, top, "10 KG (RADIUS 12 U) AND 500 LB (RADIUS 34 U)", kInk);
    constexpr std::array<float, 3> kOthers = {0.20f, 0.70f, 2.00f};
    for (std::size_t i = 0; i < kOthers.size(); ++i) {
        blast_frame(c, kMargin + static_cast<int>(i) * (44 * 3 + 8), top + 16, 44, 44, 22, 32, 3,
                    12.1f, kOthers[i]);
        blast_frame(c, kMargin + 3 * (44 * 3 + 8) + 24 + static_cast<int>(i) * (100 * 2 + 8),
                    top + 16, 100, 96, 50, 76, 2, 34.2f, kOthers[i]);
    }

    // The crater: a dug pit with a raised rim lit from the upper left, scorch and flecks; 10 kg,
    // 100 lb, 500 lb, then two more 100 lb and 500 lb ones to show they differ.
    top += kBlastB;
    c.text(kMargin, top,
           "CRATER: 10 KG, 100 LB, 500 LB, THEN OTHER SEEDS (THEY STAY FOR THE SORTIE)", kInk);
    struct CraterSpec {
        float radius_u;
        std::uint32_t seed;
    };
    constexpr std::array<CraterSpec, 5> kCraters5 = {
        {{12.1f, 4}, {20.0f, 4}, {34.2f, 4}, {20.0f, 9}, {34.2f, 9}}};
    for (std::size_t i = 0; i < kCraters5.size(); ++i) {
        const int x = kMargin + static_cast<int>(i) * (70 * 4 + 6);
        c.fill({x, top + 16, 70 * 4, 40 * 4}, kGround);
        const Picture pic = crater_picture(kCraters5[i].radius_u, kCraters5[i].seed);
        for (int py = 0; py < pic.h; ++py) {
            for (int px = 0; px < pic.w; ++px) {
                const Colour px_c =
                    pic.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(pic.w) +
                               static_cast<std::size_t>(px)];
                if ((px_c >> 24u) == 0u) {
                    continue;
                }
                c.fill({x + (35 - pic.w / 2 + px) * 4, top + 16 + (20 - pic.h / 2 + py) * 4, 4, 4},
                       px_c);
            }
        }
    }
    return c;
}

} // namespace wof
