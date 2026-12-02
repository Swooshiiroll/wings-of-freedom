#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/colour.hpp"

namespace wof {

// A small software canvas for pixel art drawn at run time (the dashboard): 0xAARRGGBB pixels,
// with alpha blended over what's there. No SDL; the front end uploads the pixels.

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    friend constexpr bool operator==(const Rect&, const Rect&) = default;
};

// A loaded piece of art: w x h pixels, row by row.
struct Picture {
    int w = 0;
    int h = 0;
    std::vector<Colour> pixels;
};

struct Point {
    float x = 0.0f;
    float y = 0.0f;
};

class Canvas {
  public:
    Canvas(int w, int h);

    [[nodiscard]] int width() const noexcept { return w_; }
    [[nodiscard]] int height() const noexcept { return h_; }
    [[nodiscard]] const std::vector<Colour>& pixels() const noexcept { return pixels_; }
    [[nodiscard]] Colour at(int x, int y) const noexcept; // 0 outside

    void clear(Colour c) noexcept;
    void set(int x, int y, Colour c) noexcept; // blends by c's alpha; clipped
    void put(int x, int y, Colour c) noexcept; // replaces, so it can clear a hole; clipped
    void fill(Rect r, Colour c) noexcept;
    void frame(Rect r, Colour c) noexcept; // a 1 px outline
    void line(float x0, float y0, float x1, float y1, Colour c) noexcept;
    // A picture with its top-left at (x, y); its clear pixels leave what's there.
    void blit(const Picture& p, int x, int y) noexcept;
    // The pixels whose middle is inside the outline.
    void polygon(const std::vector<Point>& outline, Colour c) noexcept;
    // A filled circle, and a 1 px ring.
    void disc(float cx, float cy, float radius, Colour c) noexcept;
    void ring(float cx, float cy, float radius, Colour c) noexcept;
    // Text in the 3x5 pixel font (core/pixel_font.hpp), from its top-left or centred on x.
    void text(int x, int y, std::string_view s, Colour c) noexcept;
    void text_centred(float cx, int y, std::string_view s, Colour c) noexcept;

  private:
    int w_;
    int h_;
    std::vector<Colour> pixels_;
};

} // namespace wof
