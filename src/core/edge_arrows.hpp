#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/colour.hpp"
#include "core/view.hpp"

namespace wof {

// The arrows at the view's edge toward the planes off screen (design/flight.md, Enemies; #464):
// one for each enemy, and for each direction with teammates, escorts or bombers in it. Those in
// about the same direction stand side by side along the edge instead of over one another, each
// still pointing its plane's true way. A friend close to the view shows a "!" with its height
// instead (design/multiplayer.md, Edge arrows; #466).

// A plane off screen, by its body.
struct OffScreen {
    std::size_t body = 0;
    int side = 0;          // arrow_sides' code (core/radar.hpp)
    EdgeArrow at;          // toward it (core/view.hpp)
    float distance = 0.0f; // across the ground, u
    bool bomber = false;   // a bigger arrow, shared by the bombers in about its direction
    bool locked = false;   // the targeting gauge's enemy: white
    float screens = 0.0f;  // how far out of the view it is (screens_out)
    float above_u = 0.0f;  // its height over the plane the view follows
};

// How far (px, py) is out of the view, in screens: 0.5 is half the view's width past its left or
// right edge, or half its height past the top or bottom, whichever is the more. 0 inside it.
[[nodiscard]] float screens_out(float px, float py, int view_w, int view_h) noexcept;

// A friend's arrow is a "!" within this of the view, whichever way it's flying (owner, 2026-12-24),
// and stays one until kCloseSlack past that, so it doesn't flicker.
inline constexpr float kCloseScreens = 0.5f;
inline constexpr float kCloseSlack = 0.05f;

// What stands for a plane: an arrow, or a friend's "!" by where it is against you: with an arrow
// over it when it's higher, between two bars when it's about level, with an arrow under it when
// it's lower. (The height chevrons beside a plane in view, core/height_aid.hpp, are the other way
// about: they mark where you are against it.)
enum class EdgeMark : std::uint8_t { Arrow, Higher, Level, Lower };

// Level is within this of your height: 750 ft, about where pilots start to evade one another
// (ai.cpp). It stays level until kLevelSlackU past that.
inline constexpr float kLevelU = 15.0f;
inline constexpr float kLevelSlackU = 3.0f;
[[nodiscard]] EdgeMark height_mark(float above_u, EdgeMark was = EdgeMark::Arrow) noexcept;

// A "!"'s filled rectangles, px from its middle: no further than kMarkHalfW to each side of it and
// kMarkHalfH up and down. Drawn with a dark edge 1 px wide all round, as it's thinner than an arrow
// and a teammate's green is close to the fields'. None for Arrow.
struct MarkRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};
inline constexpr int kMarkHalfW = 3;
inline constexpr int kMarkHalfH = 8;
inline constexpr Colour kMarkEdge = rgb(24, 28, 20);
[[nodiscard]] std::span<const MarkRect> mark_rects(EdgeMark mark) noexcept;

// An arrow to draw, `arrow_outline(angle_rad, size)` round (x, y), or a "!", `mark_rects(mark)`.
struct PlacedArrow {
    std::size_t body = 0; // the plane it points at: the nearest of those sharing it
    float x = 0.0f;
    float y = 0.0f;
    float angle_rad = 0.0f;
    float size = 1.0f;
    Colour colour = 0;
    EdgeMark mark = EdgeMark::Arrow;
};

// How much of the edge an arrow takes, px: a fighter's and a bomber's, with a gap, however it's
// turned and round the corners too. A "!" is taller than an arrow is wide, so it takes more: up to
// four in one place never overlap, though round a corner one can just touch an arrow.
inline constexpr float kArrowRoomPx = 16.0f;
inline constexpr float kBomberArrowRoomPx = 32.0f;
inline constexpr float kMarkRoomPx = 28.0f;
inline constexpr float kBomberArrowSize = 1.7f;

// The nudges that stand things `room` px wide side by side along a closed edge of `length` px:
// how far each moves from `along`, its own place on it. They keep their order and move no further
// than they have to (least squares). A thing moving a little moves the places taken a little; two
// passing each other swap theirs, once one is plainly past by `last`, their nudges so far (none:
// at once). A crowd of more than about six in one place (four "!"s) squeezes: those further out are
// packed ever tighter, over one another, so none ends far from its own place. (Several beside a
// crowd of a dozen or more can still be moved a little further than they need. With 30 or so all
// round the edge, those either side of its widest gap can meet and overlap.)
[[nodiscard]] std::vector<float> spread_along(const std::vector<float>& along,
                                              const std::vector<float>& room, float length,
                                              const std::vector<float>& last = {});
// A nudge as it is up to six arrows' (2.5 rooms), then ever less more, never past
// kFarthestNudgePx.
inline constexpr float kFullNudgePx = 2.5f * kArrowRoomPx;
inline constexpr float kFarthestNudgePx = 80.0f;
[[nodiscard]] float squeeze_nudge(float px) noexcept;

// An enemy's arrow: kEnemyArrow (core/mp_screens.hpp) up to kArrowNearU across the ground, then
// darker the farther it is (owner, 2026-12-24), to kFarArrowShare of it from kArrowFarU, where a
// wave sets out (wave.out_u, as it comes).
inline constexpr float kArrowNearU = 400.0f;
inline constexpr float kArrowFarU = 6'000.0f;
inline constexpr float kFarArrowShare = 0.5f;
[[nodiscard]] Colour enemy_arrow_colour(float distance_u) noexcept;

// The arrows from frame to frame: the nudges slide, so one arriving or leaving, or two changing
// places, doesn't make the others jump, and friends' shared arrow slides over when another of them
// becomes the nearest.
class EdgeArrows {
  public:
    // This frame's, in drawing order: enemies' from the farthest to the nearest, then friends',
    // the locked one, and friends' "!"s. `margin` is edge_arrow's; `dt_s` the time since the last
    // frame.
    [[nodiscard]] std::vector<PlacedArrow> place(const std::vector<OffScreen>& seen, int view_w,
                                                 int view_h, float margin, float dt_s);
    void clear() noexcept { last_.clear(); }

  private:
    // An arrow of the last frame's.
    struct Last {
        std::size_t body = 0;
        std::vector<std::size_t> sharing; // the friends it stood for, if they share
        float nudge = 0.0f;               // from its own place, clear of the others
        float slide = 0.0f;               // and what's left of its way from the one it took over
        float stands = 0.0f;              // where that left it, px round the edge
        float turn = 0.0f;                // what's left of its turn from that one's angle
        float angle_rad = 0.0f;           // and the angle it was drawn at
        EdgeMark mark = EdgeMark::Arrow;
    };
    std::vector<Last> last_;
};

} // namespace wof
