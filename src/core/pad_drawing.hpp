#pragma once

#include <vector>

#include "core/canvas.hpp"
#include "core/controls.hpp"
#include "core/pad_family.hpp"

namespace wof {

// The Controller page's picture of your pad (design/controller.md, The Controller page): its
// shape, sticks, pads and buttons, one dark colour for every pad, the buttons as the prompts draw
// them. What can't be bound (trackpads, back buttons) is drawn dim.

inline constexpr int kPadDrawW = 200;
inline constexpr int kPadDrawH = 115;

// A button's middle on the drawing.
struct PadSpot {
    PadButton button = PadButton::A;
    int x = 0;
    int y = 0;
};
[[nodiscard]] std::vector<PadSpot> pad_spots(PadModel m);

void draw_pad_model(Canvas& c, int x, int y, PadModel m);

} // namespace wof
