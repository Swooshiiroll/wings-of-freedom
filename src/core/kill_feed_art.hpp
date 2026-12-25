#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "core/canvas.hpp"
#include "core/kill_feed.hpp"
#include "core/planes.hpp"

namespace wof {

// The kill feed's picture (#469, design/kill_feed.md; the owner's pick, mock-up C, 2026-12-24):
// small solid shapes in the game's own art pixels. Pure pixels, no SDL: the front end uploads the
// canvas and shows it at the view's scale.

inline constexpr int kFeedRowH = 15;    // a row's height, in art pixels
inline constexpr int kFeedRowGap = 1;   // between rows
inline constexpr int kFeedNameMax = 16; // a longer name is cut here

// Which way a plane's nose points: up in most rows, at the other plane in a collision.
enum class FeedTurn : std::uint8_t { Up, Right, Left };

enum class FeedPixel : std::uint8_t { Clear, Plane, Lost };

// A plane from above, cropped to what's drawn.
struct FeedIcon {
    int w = 0;
    int h = 0;
    std::vector<FeedPixel> pixels;
    [[nodiscard]] FeedPixel at(int x, int y) const noexcept {
        return x < 0 || y < 0 || x >= w || y >= h
                   ? FeedPixel::Clear
                   : pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                            static_cast<std::size_t>(x)];
    }
};

// Draws the rows, keeping each plane's shape once it's made (from its model, a few milliseconds).
class FeedArt {
  public:
    // `lost` lights its part: nothing for a plane not lost, or one that only crashed. (A plane
    // burned down is all one colour, so none of it is Lost: draw() colours it.)
    [[nodiscard]] FeedIcon icon(PlaneId plane, std::optional<LossHow> lost, FeedTurn turn);
    // The rows, the first on top, against the canvas's right edge, clear around them. Empty with
    // no rows.
    [[nodiscard]] Canvas draw(const std::vector<FeedRow>& rows);

  private:
    // A plane's shape, nose up or turned: for each pixel whether it's the plane, and which parts it
    // shows (a bit each, part_bit).
    struct Shape {
        int w = 0;
        int h = 0;
        std::vector<bool> on;
        std::vector<std::uint32_t> parts;
    };
    const Shape& shape(PlaneId plane, bool turned);

    std::map<std::pair<PlaneId, bool>, Shape> made_;
};

} // namespace wof
