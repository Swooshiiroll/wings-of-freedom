#pragma once

#include <cstdint>
#include <span>

namespace wof {

// 0xAARRGGBB, for what the core works out and the front end draws (the dashboard).
using Colour = std::uint32_t;

[[nodiscard]] constexpr Colour rgb(int r, int g, int b, int a = 255) noexcept {
    return (static_cast<Colour>(a) << 24u) | (static_cast<Colour>(r) << 16u) |
           (static_cast<Colour>(g) << 8u) | static_cast<Colour>(b);
}

// The mean of some colours, each channel (alpha too) on its own and rounded to the nearest. The
// ground seen from very high is made this way: each of its pixels the average of the pixels it
// stands for (#341). 0 for none.
[[nodiscard]] constexpr Colour average(std::span<const Colour> colours) noexcept {
    if (colours.empty()) {
        return 0;
    }
    std::uint32_t a = 0;
    std::uint32_t r = 0;
    std::uint32_t g = 0;
    std::uint32_t b = 0;
    for (const Colour c : colours) {
        a += c >> 24u;
        r += (c >> 16u) & 0xffu;
        g += (c >> 8u) & 0xffu;
        b += c & 0xffu;
    }
    const auto n = static_cast<std::uint32_t>(colours.size());
    const auto mean = [n](std::uint32_t sum) { return (sum + n / 2u) / n; };
    return (mean(a) << 24u) | (mean(r) << 16u) | (mean(g) << 8u) | mean(b);
}

} // namespace wof
