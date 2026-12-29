#pragma once

// What the panel painters share (core/dashboard_art.cpp, the pre-war panel; core/jet_panel.cpp,
// the jet's): the painter over a canvas and its art, the panel's colours, and the pieces both
// draw. Internal to the painters.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/canvas.hpp"
#include "core/dashboard_art.hpp"
#include "core/hash.hpp"
#include "core/pad_icons.hpp"
#include "core/pixel_font.hpp"

namespace wof {

inline constexpr Colour kInk = rgb(230, 226, 204);
inline constexpr Colour kAccent = rgb(240, 188, 60);
inline constexpr Colour kWarn = rgb(232, 60, 44);
inline constexpr Colour kDark = rgb(18, 19, 16);
// A lamp's glint when lit and when out, and the dull glass of one that's out (the status lamps'
// unlit amber).
inline constexpr Colour kLitGlint = rgb(255, 255, 235);
inline constexpr Colour kOutGlint = rgb(128, 124, 104);
inline constexpr Colour kOutGlass = rgb(80, 62, 20);

class Painter {
  public:
    Painter(Canvas& c, const ArtLayout& l, const ArtPictures& art) : c_(c), l_(l), art_(art) {}

    // A part where the layout puts it (or shifted from there), if there is one.
    void image(std::string_view name, int dx = 0, int dy = 0) {
        const ArtRect* r = l_.find(name);
        const auto p = art_.find(name);
        if (r != nullptr && p != art_.end()) {
            c_.blit(p->second, r->x + dx, r->y + dy);
        }
    }

    // A part's picture at a place of our own (the weapons box repeats its lamps), if there is one.
    void image_at(std::string_view name, int x, int y) {
        const auto p = art_.find(name);
        if (p != art_.end()) {
            c_.blit(p->second, x, y);
        }
    }

    // A part's art at its rect's size, where that differs from the picture's (arrange_layout):
    // the middle row and column are repeated, or dropped.
    void stretched(std::string_view name) {
        const ArtRect* r = l_.find(name);
        const auto p = art_.find(name);
        if (r == nullptr || p == art_.end()) {
            return;
        }
        const Picture& art = p->second;
        const auto from = [](int at, int size, int wanted) {
            const int middle = size / 2;
            return at < middle ? at : std::max(middle, at - (wanted - size));
        };
        for (int y = 0; y < r->h; ++y) {
            const int row = from(y, art.h, r->h);
            for (int x = 0; x < r->w; ++x) {
                const Colour c =
                    art.pixels[static_cast<std::size_t>(row) * static_cast<std::size_t>(art.w) +
                               static_cast<std::size_t>(from(x, art.w, r->w))];
                if ((c >> 24u) != 0u) {
                    c_.set(r->x + x, r->y + y, c);
                }
            }
        }
    }

    // Puts a lamp that's just been drawn out: its glass (the colour at its middle) goes dull and
    // its glint dim, like an unlit lamp's, and the rim stays.
    void put_out(std::string_view name) {
        const ArtRect* r = l_.find(name);
        if (r == nullptr || r->w <= 0 || r->h <= 0) {
            return;
        }
        const Colour glass = c_.at(r->x + r->w / 2, r->y + r->h / 2);
        for (int y = r->y; y < r->y + r->h; ++y) {
            for (int x = r->x; x < r->x + r->w; ++x) {
                const Colour now = c_.at(x, y);
                if (now == glass) {
                    c_.set(x, y, kOutGlass);
                } else if (now == kLitGlint) {
                    c_.set(x, y, kOutGlint);
                }
            }
        }
    }

    // A dial's markings in the plane's units: "_de" for metric if there, else "_us" or plain.
    void markings(const std::string& dial, UnitSystem units) {
        if (units == UnitSystem::Metric && l_.find(dial + "_markings_de") != nullptr) {
            image(dial + "_markings_de");
        } else if (l_.find(dial + "_markings_us") != nullptr) {
            image(dial + "_markings_us");
        } else {
            image(dial + "_markings");
        }
    }

    // The gauge the next needles belong to: they wag (core/needle_wag.hpp); cracked, they jitter
    // or cut out; shot down, they hang at `slump_deg`, twitching.
    void use(const PanelState& s, Gauge g, float slump_deg = 180.0f) {
        const auto i = static_cast<std::size_t>(g);
        fault_ = s.fault[i];
        wag_deg_ = s.wag_deg[i];
        quiver_px_ = s.quiver_px[i];
        slump_.reset();
        rest_deg_ = 0.0f;
        swing_ = 1.0f;
        if (s.wrecked) {
            const auto spell = static_cast<int>(s.shake / 6u);
            const auto twitch =
                static_cast<float>(hash2(0, static_cast<int>(i), spell, 4) % 7u) - 3.0f;
            fault_ = {};
            slump_ = slump_deg + twitch;
        }
    }
    // And they swing up at power-on (PanelState::swing): `share` of the way from `rest_deg`, where
    // the dial reads zero, to where they'd point, wag, jitter and all. Until the next use().
    void swings_from(float rest_deg, float share) {
        rest_deg_ = rest_deg;
        swing_ = share;
    }
    void done() {
        fault_ = {};
        wag_deg_ = 0.0f;
        quiver_px_ = 0.0f;
        slump_.reset();
        rest_deg_ = 0.0f;
        swing_ = 1.0f;
    }
    [[nodiscard]] const GaugeFault& fault() const noexcept { return fault_; }

    // How a needle ends: a plain line, or a small triangle (the altimeter's third needle).
    enum class Tip : std::uint8_t { Plain, Triangle };

    // A needle about a dial's middle: as long as its part reaches above it, with a short tail. A
    // plain one is two pixels wide if its part is; a Triangle one is a 1 px line with a 3 px
    // triangle at its tip, however wide its part (which shows the triangle).
    void needle(std::string_view name, const ArtRect& dial, float angle, Tip end = Tip::Plain) {
        const ArtRect* r = l_.find(name);
        if (r == nullptr || fault_.blank) {
            return;
        }
        const float length = dial.cy() - static_cast<float>(r->y);
        if (slump_) {
            angle = *slump_;
            *slump_ -= 65.0f; // the next needle hangs apart from this one
        } else {
            angle += fault_.jitter_deg + wag_deg_ + arc_deg(quiver_px_, length);
        }
        angle = swung(rest_deg_, angle, swing_);
        const Colour colour = l_.colour(name);
        const Point tip = polar(dial, angle, length);
        const Point tail = polar(dial, angle + 180.0f, length * 0.2f);
        c_.line(tail.x, tail.y, tip.x, tip.y, colour);
        if (end == Tip::Triangle) {
            // Its base a pixel in from the tip, a pixel to either side.
            const Point base = polar(dial, angle, length - 1.0f);
            const float a = angle * std::numbers::pi_v<float> / 180.0f;
            const Point left{base.x - std::cos(a), base.y - std::sin(a)};
            const Point right{base.x + std::cos(a), base.y + std::sin(a)};
            c_.line(left.x, left.y, right.x, right.y, colour);
            c_.line(left.x, left.y, tip.x, tip.y, colour);
            c_.line(right.x, right.y, tip.x, tip.y, colour);
        } else if (r->w >= 2) {
            const Point side = polar(dial, angle + 90.0f, 1.0f);
            c_.line(side.x, side.y, tip.x, tip.y, colour);
        }
    }

    // The angle that moves a point `radius` out by `px` along its circle, in degrees.
    [[nodiscard]] static float arc_deg(float px, float radius) {
        return radius > 0.0f ? px / radius * 180.0f / std::numbers::pi_v<float> : 0.0f;
    }

    [[nodiscard]] static Point polar(const ArtRect& dial, float angle, float radius) {
        const float a = angle * std::numbers::pi_v<float> / 180.0f;
        return {dial.cx() + std::sin(a) * radius, dial.cy() - std::cos(a) * radius};
    }

    void text_at(float cx, float cy, std::string_view words, Colour colour) {
        c_.text_centred(cx, static_cast<int>(std::floor(cy)) - kGlyphH / 2, words, colour);
    }

    // The message strip's words, with a held button's bar of five blocks after them. A pad
    // button among the words (pad_token) is drawn as its picture, in `family`'s colours. The first
    // `accent` among the words, if any, is in `accent_colour`.
    void strip_words(float cx, float cy, std::string_view words, Colour colour, float hold,
                     PadFamily family = PadFamily::Xbox, std::string_view accent = {},
                     Colour accent_colour = 0u) {
        const std::size_t from = accent.empty() ? std::string_view::npos : words.find(accent);
        const auto stands_out = [from, accent](std::size_t i) {
            return from != std::string_view::npos && i >= from && i < from + accent.size();
        };
        constexpr int kBlocks = 5;
        constexpr int kBlockW = 4;
        constexpr int kStep = kBlockW + 1;
        constexpr int kBarW = kBlocks * kStep - 1;
        int words_w = -1; // a glyph's gap after the last one doesn't count
        for (const char ch : words) {
            words_w +=
                is_pad_token(ch) ? pad_icon_width(family, token_button(ch)) + 1 : kGlyphAdvance;
        }
        const int total = words_w + (hold < 0.0f ? 0 : kGlyphAdvance + kBarW);
        const int left = static_cast<int>(std::floor(cx)) - total / 2;
        const int top = static_cast<int>(std::floor(cy)) - kGlyphH / 2;
        int x = left;
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (is_pad_token(words[i])) {
                const PadButton b = token_button(words[i]);
                draw_pad_strip_icon(c_, x, top - (kPadIconH - kGlyphH) / 2, family, b);
                x += pad_icon_width(family, b) + 1;
            } else {
                c_.text(x, top, words.substr(i, 1), stands_out(i) ? accent_colour : colour);
                x += kGlyphAdvance;
            }
        }
        if (hold < 0.0f) {
            return;
        }
        const int full = static_cast<int>(hold * static_cast<float>(kBlocks));
        for (int i = 0; i < kBlocks; ++i) {
            const Rect block{left + words_w + kGlyphAdvance + i * kStep, top, kBlockW, kGlyphH};
            if (i < full) {
                c_.fill(block, colour);
            } else {
                c_.frame(block, colour);
            }
        }
    }

    // A picture centred at (cx, cy), leaving alone any pixel inside the `keep` rectangles.
    void stamp(std::string_view name, int cx, int cy, const std::vector<ArtRect>& keep = {}) {
        const auto found = art_.find(name);
        if (found == art_.end()) {
            return;
        }
        const Picture& p = found->second;
        for (int row = 0; row < p.h; ++row) {
            for (int col = 0; col < p.w; ++col) {
                const int x = cx - p.w / 2 + col;
                const int y = cy - p.h / 2 + row;
                const bool kept = std::any_of(keep.begin(), keep.end(), [x, y](const ArtRect& r) {
                    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
                });
                const Colour c =
                    p.pixels[static_cast<std::size_t>(row) * static_cast<std::size_t>(p.w) +
                             static_cast<std::size_t>(col)];
                if (!kept && (c >> 24u) != 0u) {
                    c_.set(x, y, c);
                }
            }
        }
    }

    Canvas& canvas() { return c_; }
    const ArtLayout& layout() const { return l_; }
    ArtRect rect(std::string_view name) const {
        const ArtRect* r = l_.find(name);
        return r != nullptr ? *r : ArtRect{};
    }

  private:
    Canvas& c_;
    const ArtLayout& l_;
    const ArtPictures& art_;
    GaugeFault fault_;
    float wag_deg_ = 0.0f;
    float quiver_px_ = 0.0f;
    std::optional<float> slump_;
    float rest_deg_ = 0.0f;
    float swing_ = 1.0f;
};

// The plane's wireframe in "damage_background", each part shaded by what's left of it, and the
// pilot's light.
void damage_diagram(const PanelState& s, Painter& p);

// Words as a broken LCD shows them (shot down): jittering, doubled, torn and flickering.
void broken_words(Canvas& c, const ArtRect& strip, std::string_view words, Colour colour,
                  std::uint32_t shake);

// The bare panel's damage pictures: a bullet hole or torn metal.
[[nodiscard]] std::string panel_picture(bool tear, int variant);

// The jet's glass cockpit (core/jet_panel.cpp).
void paint_jet_panel(Painter& p, const PanelState& s);
// The XF-77 Starling's cockpit (core/jet_panel.cpp; design/starling_panel.md).
void paint_starling_panel(Painter& p, const PanelState& s);

} // namespace wof
