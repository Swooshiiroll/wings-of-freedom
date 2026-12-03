#include "core/bomb_sheet.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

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

} // namespace

Canvas bomb_sheet(float px_100lb) {
    constexpr int kScale = 6;
    constexpr int kMargin = 12;
    constexpr int kCell = 30 * kScale; // room for the biggest bomb's cell at this enlargement
    constexpr int kLabel = 14;
    const int columns = static_cast<int>(kPoses.size());
    const int block_w = columns * kCell;
    const int w = kMargin * 3 + block_w * 2;
    const int rows = static_cast<int>(kWeights.size());
    const int h = kMargin * 2 + 16 + rows * (kCell + kLabel);
    Canvas c(w, h);
    c.clear(kBack);

    const std::array<Nation, 2> nations = {Nation::US, Nation::Germany};
    for (int n = 0; n < 2; ++n) {
        const int left = kMargin + n * (block_w + kMargin);
        const std::string title = n == 0 ? "US: AN-M STYLE" : "GERMANY: SC STYLE";
        c.text(left, kMargin, title, kInk);
        for (int r = 0; r < rows; ++r) {
            const int top = kMargin + 16 + r * (kCell + kLabel);
            c.fill({left, top, block_w, kCell}, kGround);
            const auto model = bomb_model(nations[static_cast<std::size_t>(n)],
                                          kWeights[static_cast<std::size_t>(r)].lb, px_100lb);
            const int cell = bomb_cell_px(model);
            for (int p = 0; p < columns; ++p) {
                const PoseSpec& pose = kPoses[static_cast<std::size_t>(p)];
                const Pose at = bomb_pose(pose.vx, pose.vy, pose.vz);
                const float mid = static_cast<float>(cell) * 0.5f;
                const Sprite s = kWeights[static_cast<std::size_t>(r)].outlined
                                     ? render_model(model, at, cell, cell, mid, mid)
                                     : render_model_plain(model, at, cell, cell, mid, mid);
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
    return c;
}

} // namespace wof
