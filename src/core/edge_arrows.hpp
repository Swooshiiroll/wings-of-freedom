#pragma once

#include <cstddef>
#include <vector>

#include "core/colour.hpp"
#include "core/view.hpp"

namespace wof {

// The arrows at the view's edge toward the planes off screen (design/flight.md, Enemies; #464):
// one for each enemy, and for each direction with teammates, escorts or bombers in it. Those in
// about the same direction stand side by side along the edge instead of over one another, each
// still pointing its plane's true way.

// A plane off screen, by its body.
struct OffScreen {
    std::size_t body = 0;
    int side = 0;          // arrow_sides' code (core/radar.hpp)
    EdgeArrow at;          // toward it (core/view.hpp)
    float distance = 0.0f; // across the ground, u
    bool bomber = false;   // a bigger arrow, shared by the bombers in about its direction
    bool locked = false;   // the targeting gauge's enemy: white
};

// An arrow to draw: `arrow_outline(angle_rad, size)` round (x, y).
struct PlacedArrow {
    std::size_t body = 0; // the plane it points at: the nearest of those sharing it
    float x = 0.0f;
    float y = 0.0f;
    float angle_rad = 0.0f;
    float size = 1.0f;
    Colour colour = 0;
};

// How much of the edge an arrow takes, px: a fighter's and a bomber's, with a gap, however it's
// turned and round the corners too.
inline constexpr float kArrowRoomPx = 16.0f;
inline constexpr float kBomberArrowRoomPx = 32.0f;
inline constexpr float kBomberArrowSize = 1.7f;

// The nudges that stand things `room` px wide side by side along a closed edge of `length` px:
// how far each moves from `along`, its own place on it. They keep their order and move no further
// than they have to (least squares). A thing moving a little moves the places taken a little; two
// passing each other swap theirs, once one is plainly past by `last`, their nudges so far (none:
// at once). A crowd of more than about six in one place squeezes: those further out are packed ever
// tighter, over one another, so none ends far from its own place. (Several beside a crowd of a
// dozen or more can still be moved a little further than they need. With 30 or so all round the
// edge, those either side of its widest gap can meet and overlap.)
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
// places, doesn't make the others jump.
class EdgeArrows {
  public:
    // This frame's, in drawing order: enemies' from the farthest to the nearest, then friends',
    // then the locked one. `margin` is edge_arrow's; `dt_s` the time since the last frame.
    [[nodiscard]] std::vector<PlacedArrow> place(const std::vector<OffScreen>& seen, int view_w,
                                                 int view_h, float margin, float dt_s);
    void clear() noexcept { nudges_.clear(); }

  private:
    struct Nudge {
        std::size_t body = 0;
        float px = 0.0f;
    };
    std::vector<Nudge> nudges_; // of the last frame's arrows
};

} // namespace wof
