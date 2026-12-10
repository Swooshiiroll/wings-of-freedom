#pragma once

#include <cstdint>

#include "core/canvas.hpp"
#include "core/controls.hpp"
#include "core/pad_family.hpp"

namespace wof {

// The pad buttons as prompts show them (design/controller.md, Prompts): pixel art in each family's
// own colours, 9 px high in the menus, 8 px in the dashboard's message strip.

inline constexpr int kPadIconH = 9;

[[nodiscard]] int pad_icon_width(PadFamily f, PadButton b) noexcept;
void draw_pad_icon(Canvas& c, int x, int y, PadFamily f, PadButton b) noexcept;

// The message strip's size: as wide, a pixel shorter, so it sits whole inside the strip.
void draw_pad_strip_icon(Canvas& c, int x, int y, PadFamily f, PadButton b) noexcept;

// A button written inside a line of text, so a prompt can be one string.
[[nodiscard]] constexpr char pad_token(PadButton b) noexcept {
    return static_cast<char>(0x80 + static_cast<int>(b));
}
[[nodiscard]] constexpr bool is_pad_token(char c) noexcept {
    const auto u = static_cast<unsigned char>(c);
    return u >= 0x80 && u < 0x80 + kPadButtons;
}
[[nodiscard]] constexpr PadButton token_button(char c) noexcept {
    return static_cast<PadButton>(static_cast<unsigned char>(c) - 0x80);
}

} // namespace wof
