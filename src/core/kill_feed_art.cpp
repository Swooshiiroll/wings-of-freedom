#include "core/kill_feed_art.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

#include "core/fighter.hpp"
#include "core/mp_screens.hpp"
#include "core/pixel_font.hpp"
#include "core/raster.hpp"

namespace wof {
namespace {

constexpr Colour kBack = 0x990c0c0au; // the strip behind a row: dark, and seen through
constexpr Colour kYou = rgb(255, 255, 255);
constexpr Colour kEnemy = rgb(255, 138, 114); // paler than their arrows, so a lost part shows on it
constexpr Colour kLostPart = rgb(255, 58, 40);
constexpr Colour kOnFire = rgb(240, 122, 40);
constexpr Colour kWords = rgb(255, 200, 74);
constexpr Colour kBlastOuter = rgb(242, 112, 30);
constexpr Colour kBlastInner = rgb(255, 226, 122);

constexpr int kGap = 3; // between the things in a row, and inside its ends
constexpr float kPxPerU = 0.49f;
constexpr int kIconMax = kFeedRowH - 2; // a plane's height in a row at most: a bigger one shrinks

// A flak gun, its barrel up.
constexpr std::array<std::string_view, 12> kFlakGun = {
    "..............#", ".............##", "............##.", "...........##..",
    "....###...##...", "...########....", "...#######.....", "....######.....",
    "....#####......", "...#######.....", "...#######.....", "##############."};

[[nodiscard]] Colour colour_of(FeedSide s) noexcept {
    switch (s) {
    case FeedSide::You:
        return kYou;
    case FeedSide::Teammate:
        return kTeammateArrow;
    case FeedSide::Escort:
        return kEscortArrow;
    case FeedSide::Enemy:
        break;
    }
    return kEnemy;
}

[[nodiscard]] std::uint32_t lit_parts(std::optional<LossHow> lost) noexcept {
    if (!lost) {
        return 0u;
    }
    switch (*lost) {
    case LossHow::LeftWing:
        return part_bit(Part::LeftWing);
    case LossHow::RightWing:
        return part_bit(Part::RightWing);
    case LossHow::Tail:
        return part_bit(Part::Tail);
    case LossHow::Pilot:
        return part_bit(Part::Cockpit);
    case LossHow::Engine:
        return part_bit(Part::Engine) | part_bit(Part::Engine2);
    case LossHow::Tank:
        return part_bit(Part::Fuselage);
    case LossHow::Crashed:
    case LossHow::Burned:
        break;
    }
    return 0u;
}

[[nodiscard]] std::string cut(const std::string& name) {
    return name.substr(0, static_cast<std::size_t>(kFeedNameMax));
}

void draw_icon(Canvas& c, int x, int y, const FeedIcon& icon, const FeedPlane& p) {
    const Colour plane = p.lost == LossHow::Burned ? kOnFire : colour_of(p.side);
    for (int j = 0; j < icon.h; ++j) {
        for (int i = 0; i < icon.w; ++i) {
            const FeedPixel px = icon.at(i, j);
            if (px != FeedPixel::Clear) {
                c.set(x + i, y + j, px == FeedPixel::Lost ? kLostPart : plane);
            }
        }
    }
}

void draw_flak(Canvas& c, int x, int y) {
    for (std::size_t j = 0; j < kFlakGun.size(); ++j) {
        for (std::size_t i = 0; i < kFlakGun[j].size(); ++i) {
            if (kFlakGun[j][i] == '#') {
                c.set(x + static_cast<int>(i), y + static_cast<int>(j), kEnemy);
            }
        }
    }
}

// An explosion: an eight-pointed star with a bright middle.
constexpr int kBlastR = 6;
void draw_blast(Canvas& c, int cx, int cy) {
    const auto in = [](float x, float y, float r) {
        constexpr float kPoint = 0.7853982f; // an eighth of a turn
        const float off = std::abs(std::remainder(std::atan2(y, x), kPoint)) / (kPoint * 0.5f);
        return std::hypot(x, y) <= r * (1.0f - 0.48f * off);
    };
    const auto r = static_cast<float>(kBlastR);
    for (int j = -kBlastR; j <= kBlastR; ++j) {
        for (int i = -kBlastR; i <= kBlastR; ++i) {
            const auto x = static_cast<float>(i);
            const auto y = static_cast<float>(j);
            if (in(x, y, r * 0.55f)) {
                c.set(cx + i, cy + j, kBlastInner);
            } else if (in(x, y, r + 0.35f)) {
                c.set(cx + i, cy + j, kBlastOuter);
            }
        }
    }
}

} // namespace

const FeedArt::Shape& FeedArt::shape(PlaneId plane, bool turned) {
    const auto key = std::make_pair(plane, turned);
    if (const auto found = made_.find(key); found != made_.end()) {
        return found->second;
    }
    const std::vector<Block> model = plane_model(plane_type(plane).model);
    // Its reach either side of the middle line, and ahead and astern of its origin.
    float half_span = 1.0f;
    float ahead = 0.0f;
    float astern = 0.0f;
    for (const Block& b : model) {
        for (const Vec3& p : b.corners) {
            half_span = std::max(half_span, std::abs(p.x));
            ahead = std::max(ahead, p.y);
            astern = std::max(astern, -p.y);
        }
    }
    // As tall as the row at most: its length nose up, its span turned.
    const float tall = turned ? 2.0f * half_span : ahead + astern;
    const float px = std::min(kPxPerU, (static_cast<float>(kIconMax) - 0.5f) / tall);
    // Drawn `kFine` times as fine, then each art pixel is on where the plane covers enough of it.
    // The middle line runs down the middle of a pixel, so both sides come out alike.
    constexpr int kFine = 9;
    const int half = static_cast<int>(std::ceil(std::max({half_span, ahead, astern}) * px)) + 1;
    const int n = 2 * half + 1;
    const auto origin = static_cast<float>(n * kFine) * 0.5f;
    const Sprite fine = render_ortho(model, OrthoView::Top, n * kFine, n * kFine, origin, origin,
                                     px * static_cast<float>(kFine));
    struct Cover {
        int all = 0;
        std::array<int, kParts> part{};
    };
    std::vector<Cover> cover(static_cast<std::size_t>(n) * static_cast<std::size_t>(n));
    for (int y = 0; y < n * kFine; ++y) {
        for (int x = 0; x < n * kFine; ++x) {
            if ((fine.at(x, y) >> 24u) == 0u) {
                continue;
            }
            Cover& c = cover[static_cast<std::size_t>(y / kFine) * static_cast<std::size_t>(n) +
                             static_cast<std::size_t>(x / kFine)];
            ++c.all;
            if (const int block = fine.block_at(x, y); block >= 0) {
                const Block& b = model[static_cast<std::size_t>(block)];
                ++c.part[static_cast<std::size_t>(b.part)];
                if (b.mount != b.part && b.mount != Part::Fuselage) {
                    ++c.part[static_cast<std::size_t>(b.mount)]; // goes with the wing it hangs from
                }
            }
        }
    }
    const auto on = [&](int x, int y) {
        // The thin rear fuselage still shows down the middle line.
        constexpr int kPixel = kFine * kFine;
        const int least = x == half ? kPixel / 5 : kPixel * 4 / 9;
        return cover[static_cast<std::size_t>(y) * static_cast<std::size_t>(n) +
                     static_cast<std::size_t>(x)]
                   .all >= least;
    };
    int x0 = n;
    int x1 = -1;
    int y0 = n;
    int y1 = -1;
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            if (on(x, y)) {
                x0 = std::min(x0, x);
                x1 = std::max(x1, x);
                y0 = std::min(y0, y);
                y1 = std::max(y1, y);
            }
        }
    }
    Shape s;
    s.w = std::max(0, x1 - x0 + 1);
    s.h = std::max(0, y1 - y0 + 1);
    std::vector<const Cover*> covers;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const Cover& c = cover[static_cast<std::size_t>(y) * static_cast<std::size_t>(n) +
                                   static_cast<std::size_t>(x)];
            std::uint32_t parts = 0u;
            for (std::size_t p = 0; p < c.part.size(); ++p) {
                parts |= c.part[p] * 5 >= c.all * 2 && c.part[p] > 0 ? 1u << p : 0u;
            }
            s.on.push_back(on(x, y));
            s.parts.push_back(s.on.back() ? parts : 0u);
            covers.push_back(&c);
        }
    }
    // A small part (a cockpit) may win too few pixels to see: it gets its two best covered, or,
    // when a wing hides all but one, the pixel ahead of that or behind it.
    constexpr std::ptrdiff_t kLeast = 2;
    for (std::size_t p = 0; p < static_cast<std::size_t>(kParts); ++p) {
        const std::uint32_t bit = 1u << p;
        while (std::count_if(s.parts.begin(), s.parts.end(),
                             [bit](std::uint32_t v) { return (v & bit) != 0u; }) < kLeast) {
            std::size_t best = covers.size();
            for (std::size_t i = 0; i < covers.size(); ++i) {
                if (s.on[i] && (s.parts[i] & bit) == 0u && covers[i]->part[p] > 0 &&
                    (best == covers.size() || covers[i]->part[p] > covers[best]->part[p])) {
                    best = i;
                }
            }
            const auto row = static_cast<std::size_t>(s.w);
            for (std::size_t i = 0; best == covers.size() && i < covers.size(); ++i) {
                if ((s.parts[i] & bit) == 0u) {
                    continue;
                }
                if (i >= row && s.on[i - row]) {
                    best = i - row;
                } else if (i + row < covers.size() && s.on[i + row]) {
                    best = i + row;
                }
            }
            if (best == covers.size()) {
                break; // it has no such part
            }
            s.parts[best] |= bit;
        }
    }
    return made_.emplace(key, std::move(s)).first->second;
}

FeedIcon FeedArt::icon(PlaneId plane, std::optional<LossHow> lost, FeedTurn turn) {
    const Shape& s = shape(plane, turn != FeedTurn::Up);
    const std::uint32_t lit = lit_parts(lost);
    FeedIcon icon;
    icon.w = turn == FeedTurn::Up ? s.w : s.h;
    icon.h = turn == FeedTurn::Up ? s.h : s.w;
    for (int y = 0; y < icon.h; ++y) {
        for (int x = 0; x < icon.w; ++x) {
            // Turned right, its nose (the shape's top) is at the right and its left wing on top.
            const int u = turn == FeedTurn::Up ? x : turn == FeedTurn::Right ? y : s.w - 1 - y;
            const int v = turn == FeedTurn::Up ? y : turn == FeedTurn::Right ? s.h - 1 - x : x;
            const auto i = static_cast<std::size_t>(v) * static_cast<std::size_t>(s.w) +
                           static_cast<std::size_t>(u);
            icon.pixels.push_back(!s.on[i]                   ? FeedPixel::Clear
                                  : (s.parts[i] & lit) != 0u ? FeedPixel::Lost
                                                             : FeedPixel::Plane);
        }
    }
    return icon;
}

Canvas FeedArt::draw(const std::vector<FeedRow>& rows) {
    // A row is laid out twice: once for its width, then drawn at its place.
    const auto lay = [this](Canvas* c, int x, int top, const FeedRow& r) {
        const int from = x;
        const auto words = [&](const std::string& s, Colour colour) {
            if (c != nullptr) {
                c->text(x, top + (kFeedRowH - kGlyphH) / 2, s, colour);
            }
            x += text_width(s) + kGap;
        };
        const auto plane = [&](const FeedPlane& p, FeedTurn turn) {
            const FeedIcon i = icon(p.plane, p.lost, turn);
            if (c != nullptr) {
                draw_icon(*c, x, top + (kFeedRowH - i.h) / 2, i, p);
            }
            x += i.w + kGap;
        };
        x += kGap;
        switch (r.kind) {
        case FeedKind::Kill:
            words(cut(r.by.name), colour_of(r.by.side));
            plane(r.by, FeedTurn::Up);
            words(feed_words(r.lost.lost.value_or(LossHow::Crashed), r.lost.plane), kWords);
            plane(r.lost, FeedTurn::Up);
            words(cut(r.lost.name), colour_of(r.lost.side));
            break;
        case FeedKind::Flak:
            if (c != nullptr) {
                draw_flak(*c, x, top + (kFeedRowH - static_cast<int>(kFlakGun.size())) / 2);
            }
            x += static_cast<int>(kFlakGun.front().size()) + kGap;
            words(feed_words(r.lost.lost.value_or(LossHow::Crashed), r.lost.plane), kWords);
            plane(r.lost, FeedTurn::Up);
            words(cut(r.lost.name), colour_of(r.lost.side));
            break;
        case FeedKind::Collision:
            words(cut(r.by.name), colour_of(r.by.side));
            plane(r.by, FeedTurn::Right);
            plane(r.lost, FeedTurn::Left);
            words(cut(r.lost.name), colour_of(r.lost.side));
            break;
        case FeedKind::Crash:
            words(cut(r.lost.name), colour_of(r.lost.side));
            plane(r.lost, FeedTurn::Up);
            if (c != nullptr) {
                draw_blast(*c, x + kBlastR, top + kFeedRowH / 2);
            }
            x += 2 * kBlastR + 1 + kGap;
            break;
        }
        return x - from;
    };
    std::vector<int> widths;
    int w = 0;
    for (const FeedRow& r : rows) {
        widths.push_back(lay(nullptr, 0, 0, r));
        w = std::max(w, widths.back());
    }
    const int h =
        rows.empty() ? 0 : static_cast<int>(rows.size()) * (kFeedRowH + kFeedRowGap) - kFeedRowGap;
    Canvas c(w, h);
    int top = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        for (int y = top; y < top + kFeedRowH; ++y) {
            for (int x = w - widths[i]; x < w; ++x) {
                c.put(x, y, kBack);
            }
        }
        lay(&c, w - widths[i], top, rows[i]);
        top += kFeedRowH + kFeedRowGap;
    }
    return c;
}

} // namespace wof
