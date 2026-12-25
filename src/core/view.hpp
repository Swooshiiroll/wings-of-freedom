#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace wof {

// The pixel-art view (design/flight.md, World and view): the art is 480x270, shown at the largest
// whole-number scale that fits the window. Screens that 270 doesn't divide evenly (1440p, Steam
// Deck) show more of the world instead of borders or blurry pixels.

inline constexpr int kBaseViewW = 480;
inline constexpr int kBaseViewH = 270;

// The scale and the art pixels the view covers.
struct ViewFit {
    int scale = 1;
    int w = kBaseViewW;
    int h = kBaseViewH;

    friend constexpr bool operator==(ViewFit, ViewFit) = default;
};

// For a window of out_w x out_h real pixels: the largest whole scale with 480 x scale <= out_w and
// 270 x scale <= out_h (at least 1), and the view is the window divided by it, rounded up (the
// last partial pixel is cropped). 1080p gives 4x at 480x270, 1440p 5x at 512x288, and the
// Steam Deck 2x at 640x400.
[[nodiscard]] ViewFit fit_view(int out_w, int out_h) noexcept;

// How far out the play area is zoomed (design/menus.md, Display): whole scales below the view's
// own. The dashboard, menus and text stay at the view's.
enum class Zoom : std::uint8_t { Close, Medium, Far };
inline constexpr int kZooms = 3;
[[nodiscard]] const char* zoom_name(Zoom z) noexcept; // "close", "medium", "far"
bool parse_zoom(std::string_view text, Zoom& out) noexcept;
// One level closer (-1) or farther (1), stopping at the ends.
[[nodiscard]] Zoom zoom_step(Zoom z, int dir) noexcept;

// The play area's own fit: the window's pixels above the dashboard (`panel_h` view pixels of
// `view`), at as many whole scales below the view's as the zoom says, never under 1. Close is
// the view itself above the dashboard.
[[nodiscard]] ViewFit fit_world(const ViewFit& view, int out_w, int panel_h, Zoom z) noexcept;

struct WindowSize {
    int w = 0;
    int h = 0;

    friend constexpr bool operator==(WindowSize, WindowSize) = default;
};

// The window the game opens with: the largest whole multiple of 480x270 that fits a display's
// usable area, keeping `decor_h` spare for the title bar (at least 1x). On a 1080p screen with a
// taskbar that's 3x, 1440x810.
[[nodiscard]] WindowSize start_window(int usable_w, int usable_h, int decor_h = 48) noexcept;

// Where to draw the arrow toward something off screen (design/flight.md, Enemies): on the view's
// edge, `margin` inside it, on the line from the centre to the thing's view position, pointing
// along that line. `on_screen` when it's inside the margins and needs no arrow.
struct EdgeArrow {
    float x = 0.0f;
    float y = 0.0f;
    float angle_rad = 0.0f; // 0 points right, a quarter turn down
    bool on_screen = true;
};
[[nodiscard]] EdgeArrow edge_arrow(float px, float py, int view_w, int view_h,
                                   float margin) noexcept;

// A ring lying flat on the ground, as the view sees it: an ellipse half as high as it's wide
// (core/iso.hpp, 30 degrees above).
struct RingSize {
    int half_w = 0;
    int half_h = 0;

    friend constexpr bool operator==(RingSize, RingSize) = default;
};
// For a circle of `radius_u` on ground drawn at `ground_scale` (its depth scale), never narrower
// than `least_half_w` each side.
[[nodiscard]] RingSize ground_ring_size(float radius_u, float ground_scale,
                                        int least_half_w) noexcept;
// The 1 px outline of an ellipse with those half axes, as offsets from its centre.
[[nodiscard]] std::vector<std::array<int, 2>> ellipse_outline(int half_w, int half_h);

// An edge arrow's outline from its middle, px: its tip, one barb, the notch behind it and the other
// barb. Longer than it's wide, so its tip is plain however it's turned (an even triangle's could be
// any corner; #461). `size` 1, or more for a bomber's; at up to 1.7 it stays inside the 12 px
// margin of edge_arrow.
[[nodiscard]] std::array<std::array<float, 2>, 4> arrow_outline(float angle_rad,
                                                                float size) noexcept;

// One arrow stands for those of a side that share one (core/edge_arrows.hpp: teammates, escorts,
// bombers) in about the same direction: the nearest first, each joining a group within `spread_rad`
// of its angle.
struct Sighting {
    float angle_rad = 0.0f; // on screen, from the view's centre
    float distance = 0.0f;  // across the ground, u
    bool bomber = false;
    bool locked = false; // the targeting gauge's enemy
};
struct ArrowGroup {
    float angle_rad = 0.0f;
    std::size_t nearest = 0;          // the sighting the arrow points at
    std::vector<std::size_t> members; // every sighting sharing it, the nearest first
    bool bomber = false;              // any of them a bomber
    bool locked = false;              // the locked enemy is among them
};
[[nodiscard]] std::vector<ArrowGroup> group_arrows(const std::vector<Sighting>& seen,
                                                   float spread_rad);

} // namespace wof
