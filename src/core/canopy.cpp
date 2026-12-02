#include "core/dashboard_art.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <string_view>

#include "core/hash.hpp"

namespace wof {
namespace {

constexpr Colour kMagenta = rgb(255, 0, 255); // in the art: a hole
constexpr Colour kCrack = rgb(236, 240, 236);
constexpr Colour kEdge = rgb(14, 16, 14);

// Where the rounds struck, as shares of the play area, and how big.
struct Strike {
    float x;
    float y;
    const char* art;
};
constexpr std::array<Strike, 7> kStrikes = {{{0.15f, 0.24f, "canopy_big"},
                                             {0.82f, 0.33f, "canopy_big"},
                                             {0.55f, 0.67f, "canopy_mid"},
                                             {0.27f, 0.79f, "canopy_small"},
                                             {0.93f, 0.88f, "canopy_small"},
                                             {0.49f, 0.09f, "canopy_small"},
                                             {0.03f, 0.67f, "canopy_small"}}};
// The long cracks that join them.
constexpr std::array<std::array<int, 2>, 7> kRuns = {
    {{0, 1}, {0, 2}, {2, 1}, {2, 3}, {1, 4}, {0, 6}, {5, 2}}};

// Each pixel of a strike's art that is (or isn't) a hole, at its place on the canvas.
template <typename Fn>
void each_pixel(const Canvas& c, const ArtPictures& art, const Strike& s, Fn&& fn) {
    const auto found = art.find(std::string_view(s.art));
    if (found == art.end()) {
        return;
    }
    const Picture& p = found->second;
    const int left = static_cast<int>(std::lround(s.x * static_cast<float>(c.width()))) - p.w / 2;
    const int top = static_cast<int>(std::lround(s.y * static_cast<float>(c.height()))) - p.h / 2;
    for (int row = 0; row < p.h; ++row) {
        for (int col = 0; col < p.w; ++col) {
            fn(left + col, top + row,
               p.pixels[static_cast<std::size_t>(row) * static_cast<std::size_t>(p.w) +
                        static_cast<std::size_t>(col)]);
        }
    }
}

} // namespace

void paint_canopy(Canvas& c, const ArtPictures& art) {
    c.clear(0u);
    const auto w = static_cast<float>(c.width());
    const auto h = static_cast<float>(c.height());
    // The long cracks first: straight pieces with a kink or two.
    for (std::size_t run = 0; run < kRuns.size(); ++run) {
        const Strike& from = kStrikes[static_cast<std::size_t>(kRuns[run][0])];
        const Strike& to = kStrikes[static_cast<std::size_t>(kRuns[run][1])];
        float x = from.x * w;
        float y = from.y * h;
        for (int i = 1; i <= 3; ++i) {
            const float t = static_cast<float>(i) / 3.0f;
            const std::uint64_t kink = hash2(0, static_cast<int>(run), i, 6);
            const float dx = i < 3 ? static_cast<float>(kink % 19u) - 9.0f : 0.0f;
            const float dy = i < 3 ? static_cast<float>((kink >> 16u) % 19u) - 9.0f : 0.0f;
            const float nx = (from.x + (to.x - from.x) * t) * w + dx;
            const float ny = (from.y + (to.y - from.y) * t) * h + dy;
            c.line(x + 1.0f, y + 1.0f, nx + 1.0f, ny + 1.0f, kEdge);
            c.line(x, y, nx, ny, kCrack);
            x = nx;
            y = ny;
        }
    }
    for (const Strike& s : kStrikes) {
        each_pixel(c, art, s, [&c](int x, int y, Colour pixel) {
            if ((pixel >> 24u) != 0u && pixel != kMagenta) {
                c.set(x, y, pixel);
            }
        });
    }
    // The holes last, over everything: the world shows through them.
    for (const Strike& s : kStrikes) {
        each_pixel(c, art, s, [&c](int x, int y, Colour pixel) {
            if (pixel == kMagenta) {
                c.put(x, y, 0u);
            }
        });
    }
}

} // namespace wof
