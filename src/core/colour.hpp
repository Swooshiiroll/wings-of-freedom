#pragma once

#include <cstdint>

namespace wof {

// 0xAARRGGBB, for what the core works out and the front end draws (the dashboard).
using Colour = std::uint32_t;

[[nodiscard]] constexpr Colour rgb(int r, int g, int b, int a = 255) noexcept {
    return (static_cast<Colour>(a) << 24u) | (static_cast<Colour>(r) << 16u) |
           (static_cast<Colour>(g) << 8u) | static_cast<Colour>(b);
}

} // namespace wof
