#include "core/raster.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>

#include "core/iso.hpp"

namespace wof {
namespace {

constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;

// The six faces of a block, as corner indices going round each one.
constexpr std::array<std::array<int, 4>, 6> kFaces = {{
    {{0, 1, 2, 3}},
    {{4, 5, 6, 7}},
    {{0, 1, 5, 4}},
    {{1, 2, 6, 5}},
    {{2, 3, 7, 6}},
    {{3, 0, 4, 7}},
}};

// Toward the sun: above, and to the left of the viewer (who looks north from the south).
constexpr Vec3 kSun{-0.45f, -0.35f, 0.82f};
constexpr float kAmbient = 0.52f;
constexpr Vec3 kToEye{0.0f, -0.8660254f, 0.5f}; // towards the viewer, as project()'s depth has it

// A projected corner: pixel position, and depth (bigger is nearer the viewer, who looks north from
// the south and above).
struct Projected {
    float x = 0.0f;
    float y = 0.0f;
    float depth = 0.0f;
};

[[nodiscard]] Vec3 sub(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] Vec3 cross(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

[[nodiscard]] float dot(Vec3 a, Vec3 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

[[nodiscard]] Projected project(Vec3 w, float ox, float oy, bool flat) noexcept {
    constexpr float kRoot2 = std::numbers::sqrt2_v<float>;
    const float z = flat ? 0.0f : w.z;
    // The same view as core/iso.hpp, with the model's own height; depth is along the view.
    return {ox + kRoot2 * w.x, oy - 0.5f * kRoot2 * w.y - kModelHeightPxPerU * z,
            0.5f * z - 0.8660254f * w.y};
}

// The marks of wing wear: where (share of the half span out, share of the chord from the trailing
// edge), how big (share of the half span), from which level, and whether a piece is gone.
struct Mark {
    float out;
    float chord;
    float size;
    std::uint8_t level;
    bool torn;
};
constexpr std::array<Mark, 8> kMarks{{
    {0.55f, 0.55f, 0.030f, 1, false},
    {0.80f, 0.40f, 0.030f, 1, false},
    {0.36f, 0.45f, 0.030f, 2, false},
    {0.68f, 0.60f, 0.040f, 2, false},
    {0.90f, 0.50f, 0.030f, 2, false},
    {0.46f, 0.55f, 0.045f, 3, false},
    {0.62f, 0.00f, 0.120f, 3, true}, // out of the trailing edge
    {1.00f, 0.80f, 0.100f, 3, true}, // the tip
}};
// A hole is about a pixel: pixels are 0.7 u apart across the span, twice that along the chord.
constexpr float kHoleU = 0.45f;
constexpr float kHoleChordU = 0.75f;
constexpr float kTearU = 1.2f; // and a tear at least this far into the wing

enum class Spot : std::uint8_t { Whole, Hole, Gone };

// One wing block's wear: its side's level and span, and its own chord.
struct BlockWear {
    std::uint8_t level = 0;
    bool left = false;
    float span = 1.0f;
    float back = 0.0f; // the trailing edge's y
    float chord = 1.0f;

    [[nodiscard]] Spot at(Vec3 p) const noexcept {
        const float x = std::abs(p.x);
        Spot found = Spot::Whole;
        for (const Mark& m : kMarks) {
            if (m.level > level) {
                continue;
            }
            // The left wing's holes aren't the right's mirrored.
            const float along = left && !m.torn ? 1.0f - m.chord : m.chord;
            const float dx = x - m.out * span;
            const float dy = p.y - (back + along * chord);
            float rx = std::max(kHoleU, m.size * span);
            float ry = std::max(kHoleChordU, m.size * span);
            if (m.torn) {
                const float ragged =
                    1.0f + 0.35f * std::sin(5.0f * std::atan2(dy, dx) + 9.0f * m.out);
                rx = ry = std::max(kTearU, m.size * span) * ragged;
            }
            if (dx * dx / (rx * rx) + dy * dy / (ry * ry) <= 1.0f) {
                if (m.torn) {
                    return Spot::Gone;
                }
                found = Spot::Hole;
            }
        }
        return found;
    }
};

// The wear on a block of the model, if it's a damaged wing's.
[[nodiscard]] BlockWear wear_of(const std::vector<Block>& model, const Block& blk,
                                WingWear wear) noexcept {
    BlockWear out;
    if (blk.part != Part::LeftWing && blk.part != Part::RightWing) {
        return out;
    }
    out.left = blk.part == Part::LeftWing;
    out.level = out.left ? wear.left : wear.right;
    if (out.level == 0) {
        return out;
    }
    float span = 0.1f;
    for (const Block& b : model) {
        if (b.part == blk.part) {
            for (const Vec3& c : b.corners) {
                span = std::max(span, std::abs(c.x));
            }
        }
    }
    // Its own chord; an insignia's plate takes the chord of what it lies on (the wing's skin, or
    // the coat of paint on it), so its holes and tears are the wing's own there.
    const Block* chord_of = &blk;
    if (blk.plate) {
        Vec3 mid{};
        for (const Vec3& c : blk.corners) {
            mid = {mid.x + c.x / 8.0f, mid.y + c.y / 8.0f, mid.z + c.z / 8.0f};
        }
        float nearest = 1e9f;
        float closest = 1e9f;
        for (const Block& b : model) {
            if (b.part != blk.part || b.plate) {
                continue;
            }
            Vec3 lo = b.corners[0];
            Vec3 hi = lo;
            for (const Vec3& c : b.corners) {
                lo = {std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)};
                hi = {std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)};
            }
            if (mid.x < lo.x || mid.x > hi.x || mid.y < lo.y || mid.y > hi.y) {
                continue;
            }
            // Of the blocks there (the skin and its coats, a biplane's two wings), the one its
            // height is in, or nearest; of those, the thinnest round it: the coat it lies on.
            const float off = std::max({0.0f, lo.z - mid.z, mid.z - hi.z});
            const float centre = std::abs(0.5f * (lo.z + hi.z) - mid.z);
            if (off < nearest || (off == nearest && centre < closest)) {
                nearest = off;
                closest = centre;
                chord_of = &b;
            }
        }
    }
    float lo = chord_of->corners[0].y;
    float hi = lo;
    for (const Vec3& c : chord_of->corners) {
        lo = std::min(lo, c.y);
        hi = std::max(hi, c.y);
    }
    out.span = span;
    out.back = lo;
    out.chord = std::max(0.1f, hi - lo);
    return out;
}

// A steady scatter in [0, 1) from three cell numbers and a frame.
[[nodiscard]] float scatter(int a, int b, int c, int frame) noexcept {
    std::uint32_t h =
        static_cast<std::uint32_t>(a) * 73856093u ^ static_cast<std::uint32_t>(b) * 19349663u ^
        static_cast<std::uint32_t>(c) * 83492791u ^ static_cast<std::uint32_t>(frame) * 2654435761u;
    h ^= h >> 13u;
    h *= 1274126177u;
    h ^= h >> 16u;
    return static_cast<float>(h % 1024u) / 1024.0f;
}

// One engine's fire, in the model's frame (sizes follow the engine's, so every scale looks alike).
struct Fire {
    bool on = false; // burning or scorched
    bool burning = false;
    float x = 0.0f;      // the engine's middle
    float half = 1.0f;   // how far to either side it reaches
    float front = 0.0f;  // the engine's front
    float back = 0.0f;   // as far back as it has crept
    float top = 0.0f;    // the engine's top
    float length = 1.0f; // the engine's length
    float cell = 0.5f;   // the flicker's grain
    int stage = 0;
    int frame = 0;

    [[nodiscard]] bool covers(Vec3 p) const noexcept {
        return on && p.y >= back && p.y <= front + 0.01f && std::abs(p.x - x) <= half;
    }
    // The paint on the skin at p, over `colour`.
    [[nodiscard]] std::uint32_t paint(Vec3 p, std::uint32_t colour) const noexcept {
        const int cx = static_cast<int>(std::floor(p.x / cell));
        const int cy = static_cast<int>(std::floor(p.y / cell));
        const int cz = static_cast<int>(std::floor(p.z / cell));
        // 1 at the engine's front, 0 at the fire's rearmost reach.
        const float near_engine = (p.y - back) / std::max(0.1f, front - back);
        if (!burning) {
            // Scorch: soot, thickest at the engine.
            const float soot = scatter(cx, cy, cz, 0);
            return soot < 0.35f + 0.5f * near_engine ? kSoot : colour;
        }
        const float heat = 0.25f + 0.6f * near_engine + (scatter(cx, cy, cz, frame + 1) - 0.5f);
        if (heat > 0.8f) {
            return kFlameHot;
        }
        if (heat > 0.52f) {
            return kFlameMid;
        }
        if (heat > 0.28f) {
            return kFlameLow;
        }
        return heat > 0.1f ? kSoot : colour;
    }
};

// Where an engine's fire lies on this model, drawn with `parts`: none on an engine that isn't
// drawn (a twin's, gone with its wing).
[[nodiscard]] Fire fire_of(const std::vector<Block>& model, int engine, const BurnLook& burn,
                           std::uint32_t parts) {
    Fire f;
    const EngineBurn& e = burn.engine[static_cast<std::size_t>(engine)];
    const int stage = e.stage > 0 ? e.stage : e.scorch;
    if (stage == 0) {
        return f;
    }
    const Part part = engine == 0 ? Part::Engine : Part::Engine2;
    const bool twin = std::any_of(model.begin(), model.end(),
                                  [](const Block& b) { return b.part == Part::Engine2; });
    bool first = true;
    bool pit_first = true;
    float lo_x = 0.0f;
    float hi_x = 0.0f;
    float lo_y = 0.0f;
    float cockpit = 0.0f; // the pilot's seat: the back of the cockpit
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            if (b.part == part && shows(b, parts)) {
                lo_x = first ? c.x : std::min(lo_x, c.x);
                hi_x = first ? c.x : std::max(hi_x, c.x);
                lo_y = first ? c.y : std::min(lo_y, c.y);
                f.front = first ? c.y : std::max(f.front, c.y);
                f.top = first ? c.z : std::max(f.top, c.z);
                first = false;
            } else if (b.part == Part::Cockpit && !twin) {
                cockpit = pit_first ? c.y : std::min(cockpit, c.y);
                pit_first = false;
            }
        }
    }
    if (first) {
        return f; // no such engine
    }
    f.on = true;
    f.burning = e.stage > 0;
    f.x = (lo_x + hi_x) * 0.5f;
    f.half = (hi_x - lo_x) * 0.5f * 1.15f;
    f.length = std::max(0.1f, f.front - lo_y);
    f.cell = std::max(0.1f, (hi_x - lo_x) * 0.18f);
    f.stage = stage;
    f.frame = burn.frame % kFlameFrames;
    // To the cockpit's back, or, with none behind it (a twin's nacelle), back across the wing.
    const float far = !pit_first && cockpit < lo_y ? cockpit : lo_y - 1.5f * f.length;
    f.back = lo_y + (far - lo_y) * static_cast<float>(stage - 1) / 3.0f;
    return f;
}

// Fills a triangle into the sprite where it's nearer than what's there. `ma`, `mb` and `mc` are
// its corners in the model's frame, for the wear and any fire.
void fill(const Projected& a, const Projected& b, const Projected& c, Vec3 ma, Vec3 mb, Vec3 mc,
          const BlockWear& wear, const std::array<Fire, 2>& fires, std::uint32_t colour,
          std::int16_t id, Sprite& s, std::vector<float>& depth) {
    const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (std::abs(area) < 1e-6f) {
        return; // edge-on
    }
    const int x0 = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
    const int x1 = std::min(s.w - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
    const int y0 = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
    const int y1 = std::min(s.h - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));
    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            const float x = static_cast<float>(px) + 0.5f;
            const float y = static_cast<float>(py) + 0.5f;
            // Barycentric weights from the edge functions; inside when all share area's sign.
            const float wa = ((b.x - x) * (c.y - y) - (b.y - y) * (c.x - x)) / area;
            const float wb = ((c.x - x) * (a.y - y) - (c.y - y) * (a.x - x)) / area;
            const float wc = 1.0f - wa - wb;
            if (wa < 0.0f || wb < 0.0f || wc < 0.0f) {
                continue;
            }
            const float d = wa * a.depth + wb * b.depth + wc * c.depth;
            const std::size_t i = static_cast<std::size_t>(py) * static_cast<std::size_t>(s.w) +
                                  static_cast<std::size_t>(px);
            if (d > depth[i]) {
                std::uint32_t paint = colour;
                const Vec3 here{wa * ma.x + wb * mb.x + wc * mc.x,
                                wa * ma.y + wb * mb.y + wc * mc.y,
                                wa * ma.z + wb * mb.z + wc * mc.z};
                if (colour != kShadow) {
                    for (const Fire& f : fires) {
                        if (f.covers(here)) {
                            paint = f.paint(here, paint);
                        }
                    }
                }
                if (wear.level > 0) {
                    const Spot spot = wear.at(here);
                    if (spot == Spot::Gone) {
                        continue; // torn away: what's behind shows
                    }
                    if (spot == Spot::Hole && colour != kShadow) {
                        paint = kHole;
                    }
                }
                depth[i] = d;
                s.pixels[i] = paint;
                s.block[i] = id;
            }
        }
    }
}

[[nodiscard]] std::uint32_t shaded(Rgb8 c, float light) noexcept {
    const auto ch = [light](std::uint8_t v) {
        return static_cast<std::uint32_t>(
            std::clamp(static_cast<int>(std::lround(static_cast<float>(v) * light)), 0, 255));
    };
    return 0xff000000u | (ch(c.r) << 16u) | (ch(c.g) << 8u) | ch(c.b);
}

// Draws every face of the selected blocks. `flat`: the shadow (everything at height 0, one colour).
Sprite render(const std::vector<Block>& model, const Pose& pose, int w, int h, float ox, float oy,
              std::uint32_t parts, bool flat, WingWear wear, const std::array<Fire, 2>& fires,
              std::vector<float>& depth) {
    Sprite s;
    s.w = w;
    s.h = h;
    const auto n = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    s.pixels.assign(n, 0u);
    s.block.assign(n, static_cast<std::int16_t>(-1));
    depth.assign(n, -std::numeric_limits<float>::infinity());
    const float sun_len = std::sqrt(dot(kSun, kSun));
    for (std::size_t bi = 0; bi < model.size(); ++bi) {
        const Block& blk = model[bi];
        if (!shows(blk, parts)) {
            continue;
        }
        std::array<Vec3, 8> world{};
        Vec3 centre{};
        for (std::size_t k = 0; k < 8; ++k) {
            world[k] = pose_point(blk.corners[k], pose);
            centre = {centre.x + world[k].x / 8.0f, centre.y + world[k].y / 8.0f,
                      centre.z + world[k].z / 8.0f};
        }
        std::array<Projected, 8> pr{};
        const BlockWear worn = wear_of(model, blk, wear);
        const float column = ox + (centre_sliver(blk) ? 0.5f : 0.0f); // so it still shows
        for (std::size_t k = 0; k < 8; ++k) {
            pr[k] = project(world[k], column, oy, flat);
        }
        for (const auto& f : kFaces) {
            const auto c0 = static_cast<std::size_t>(f[0]);
            const auto c1 = static_cast<std::size_t>(f[1]);
            const auto c2 = static_cast<std::size_t>(f[2]);
            const auto c3 = static_cast<std::size_t>(f[3]);
            std::uint32_t colour = kShadow;
            if (!flat) {
                // The face's normal, turned to point out of the block, against the sun.
                Vec3 normal = cross(sub(world[c1], world[c0]), sub(world[c3], world[c0]));
                const Vec3 face_mid{(world[c0].x + world[c2].x) * 0.5f,
                                    (world[c0].y + world[c2].y) * 0.5f,
                                    (world[c0].z + world[c2].z) * 0.5f};
                if (dot(normal, sub(face_mid, centre)) < 0.0f) {
                    normal = {-normal.x, -normal.y, -normal.z};
                }
                // A worn wing has gaps: only the faces turned to the eye, so what's behind a gap
                // shows, not the inside of the wing. A plate (an insignia's piece) is drawn only
                // by its faces turned to the eye too: the others are hidden behind them anyway.
                if ((worn.level > 0 || blk.plate) && dot(normal, kToEye) <= 0.0f) {
                    continue;
                }
                const float len = std::sqrt(dot(normal, normal));
                const float lit =
                    len > 0.0f ? std::max(0.0f, dot(normal, kSun) / (len * sun_len)) : 0.0f;
                colour = shaded(blk.colour, kAmbient + (1.0f - kAmbient) * lit);
            }
            const auto id = static_cast<std::int16_t>(bi);
            const auto& m = blk.corners;
            // Tail parts don't burn.
            const std::array<Fire, 2> none{};
            const std::array<Fire, 2>& on_it = blk.part == Part::Tail ? none : fires;
            fill(pr[c0], pr[c1], pr[c2], m[c0], m[c1], m[c2], worn, on_it, colour, id, s, depth);
            fill(pr[c0], pr[c2], pr[c3], m[c0], m[c2], m[c3], worn, on_it, colour, id, s, depth);
        }
    }
    return s;
}

// A 1 px dark line around everything drawn, in the empty pixels next to it.
void outline(Sprite& s) {
    const std::vector<std::int16_t> drawn = s.block;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            const std::size_t i = static_cast<std::size_t>(y) * static_cast<std::size_t>(s.w) +
                                  static_cast<std::size_t>(x);
            if (drawn[i] >= 0) {
                continue;
            }
            const auto filled = [&](int nx, int ny) {
                return nx >= 0 && ny >= 0 && nx < s.w && ny < s.h &&
                       drawn[static_cast<std::size_t>(ny) * static_cast<std::size_t>(s.w) +
                             static_cast<std::size_t>(nx)] >= 0;
            };
            if (filled(x - 1, y) || filled(x + 1, y) || filled(x, y - 1) || filled(x, y + 1)) {
                s.pixels[i] = kOutline;
                s.block[i] = -2;
            }
        }
    }
}

// Tongues of flame past the plane's edges: from points along the fire, trailing back and up, a
// different length each frame. Drawn over the outline, hidden behind what's nearer.
void tongues(Sprite& s, const std::vector<float>& depth, const Fire& f, const Pose& pose, float ox,
             float oy) {
    if (!f.burning) {
        return;
    }
    const int count = 2 + f.stage;
    for (int t = 0; t < count; ++t) {
        const float side = (static_cast<float>(t % 3) - 1.0f) * f.half * 0.9f;
        const float along =
            f.front - 0.2f * f.length -
            (f.front - f.back) * 0.8f * static_cast<float>(t) / static_cast<float>(count);
        const float reach = f.length * (0.9f + 1.3f * scatter(t, 7, 3, f.frame + 1));
        const float sway = (scatter(t, 11, 5, f.frame + 1) - 0.5f) * f.half * 2.0f;
        const float lift = f.length * (0.4f + 0.8f * scatter(t, 13, 9, f.frame + 1));
        constexpr int kSteps = 10;
        for (int k = 0; k <= kSteps; ++k) {
            const float a = static_cast<float>(k) / static_cast<float>(kSteps);
            const Vec3 at{f.x + side + sway * a, along - reach * a,
                          f.top * (1.0f - 0.3f * a) + lift * a};
            const Projected p = project(pose_point(at, pose), ox, oy, false);
            const std::uint32_t colour = a < 0.3f ? kFlameHot : a < 0.65f ? kFlameMid : kFlameLow;
            // Two pixels wide at the root, one toward the tip.
            const int wide = a < 0.5f && f.length > 1.2f ? 2 : 1;
            const int x = static_cast<int>(std::floor(p.x));
            const int y = static_cast<int>(std::floor(p.y));
            for (int dy = 0; dy < wide; ++dy) {
                for (int dx = 0; dx < wide; ++dx) {
                    const int px = x + dx;
                    const int py = y + dy;
                    if (px < 0 || py < 0 || px >= s.w || py >= s.h) {
                        continue;
                    }
                    const std::size_t i =
                        static_cast<std::size_t>(py) * static_cast<std::size_t>(s.w) +
                        static_cast<std::size_t>(px);
                    // A little in front of the skin it rises from.
                    if (p.depth + 0.6f >= depth[i]) {
                        s.pixels[i] = colour;
                        s.block[i] = -3;
                    }
                }
            }
        }
    }
}

// A straight-on view's axes in the model's frame: the screen's right and up, and toward the eye.
struct ViewAxes {
    Vec3 right;
    Vec3 up;
    Vec3 eye;
};

[[nodiscard]] ViewAxes axes_of(OrthoView view) noexcept {
    switch (view) {
    case OrthoView::Side: // from the left: the nose (+y) to the left
        return {{0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {-1.0f, 0.0f, 0.0f}};
    case OrthoView::Top: // from above: the nose up
        return {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    case OrthoView::Front: // from ahead: the right wing (+x) on the viewer's left
        return {{-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}};
    }
    return {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
}

// How heavy the grid line at `offset` pixels into a panel is: 0 none, 1 a u, 2 ten u, 3 an axis.
// `toward`: +1 when u grows with the pixel (columns), -1 when it shrinks (rows).
[[nodiscard]] int grid_rank(int offset, int toward, const ViewsLayout& l) noexcept {
    if (offset % l.px_per_u != 0) {
        return 0;
    }
    const int k = toward * (offset / l.px_per_u - l.half_u);
    if (k == 0) {
        return 3;
    }
    if (k % 10 == 0) {
        return 2;
    }
    return l.px_per_u >= 4 ? 1 : 0;
}

[[nodiscard]] std::uint32_t darker(std::uint32_t c) noexcept {
    const auto ch = [c](unsigned shift) { return ((c >> shift) & 0xffu) * 7u / 10u; };
    return (c & 0xff000000u) | (ch(16u) << 16u) | (ch(8u) << 8u) | ch(0u);
}

} // namespace

bool centre_sliver(const Block& b) noexcept {
    // A mark on a fin's middle-line blade goes as the blade (core/insignia).
    if (b.blade > 0.0f) {
        return b.blade * std::numbers::sqrt2_v<float> < 1.0f;
    }
    float lo = b.corners[0].x;
    float hi = lo;
    for (const Vec3& c : b.corners) {
        lo = std::min(lo, c.x);
        hi = std::max(hi, c.x);
    }
    return std::abs(lo + hi) < 0.01f && (hi - lo) * std::numbers::sqrt2_v<float> < 1.0f;
}

Sprite render_ortho(const std::vector<Block>& model, OrthoView view, int w, int h, float ox,
                    float oy, float px_per_u) {
    Sprite s;
    s.w = w;
    s.h = h;
    const auto n = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    s.pixels.assign(n, 0u);
    s.block.assign(n, static_cast<std::int16_t>(-1));
    std::vector<float> depth(n, -std::numeric_limits<float>::infinity());
    const ViewAxes ax = axes_of(view);
    // The light comes from the viewer's upper left, as the sun does in the game's view.
    const Vec3 light{-0.45f * ax.right.x + 0.35f * ax.up.x + 0.82f * ax.eye.x,
                     -0.45f * ax.right.y + 0.35f * ax.up.y + 0.82f * ax.eye.y,
                     -0.45f * ax.right.z + 0.35f * ax.up.z + 0.82f * ax.eye.z};
    const float light_len = std::sqrt(dot(light, light));
    const BlockWear whole{};
    const std::array<Fire, 2> no_fire{};
    for (std::size_t bi = 0; bi < model.size(); ++bi) {
        const Block& blk = model[bi];
        const auto& m = blk.corners;
        std::array<Projected, 8> pr{};
        Vec3 centre{};
        for (std::size_t k = 0; k < 8; ++k) {
            pr[k] = {ox + px_per_u * dot(m[k], ax.right), oy - px_per_u * dot(m[k], ax.up),
                     dot(m[k], ax.eye)};
            centre = {centre.x + m[k].x / 8.0f, centre.y + m[k].y / 8.0f, centre.z + m[k].z / 8.0f};
        }
        for (const auto& f : kFaces) {
            const auto c0 = static_cast<std::size_t>(f[0]);
            const auto c1 = static_cast<std::size_t>(f[1]);
            const auto c2 = static_cast<std::size_t>(f[2]);
            const auto c3 = static_cast<std::size_t>(f[3]);
            Vec3 normal = cross(sub(m[c1], m[c0]), sub(m[c3], m[c0]));
            const Vec3 face_mid{(m[c0].x + m[c2].x) * 0.5f, (m[c0].y + m[c2].y) * 0.5f,
                                (m[c0].z + m[c2].z) * 0.5f};
            if (dot(normal, sub(face_mid, centre)) < 0.0f) {
                normal = {-normal.x, -normal.y, -normal.z};
            }
            const float len = std::sqrt(dot(normal, normal));
            const float lit =
                len > 0.0f ? std::max(0.0f, dot(normal, light) / (len * light_len)) : 0.0f;
            const std::uint32_t colour = shaded(blk.colour, kAmbient + (1.0f - kAmbient) * lit);
            const auto id = static_cast<std::int16_t>(bi);
            fill(pr[c0], pr[c1], pr[c2], m[c0], m[c1], m[c2], whole, no_fire, colour, id, s, depth);
            fill(pr[c0], pr[c2], pr[c3], m[c0], m[c2], m[c3], whole, no_fire, colour, id, s, depth);
        }
    }
    outline(s);
    return s;
}

Sprite model_views(const std::vector<Block>& model, const ViewsLayout& layout) {
    const int p = views_panel_px(layout);
    const int half_px = layout.half_u * layout.px_per_u;
    Sprite out;
    out.w = 3 * p + 4 * layout.margin;
    out.h = p + 2 * layout.margin;
    const auto n = static_cast<std::size_t>(out.w) * static_cast<std::size_t>(out.h);
    out.pixels.assign(n, kViewsMargin);
    out.block.assign(n, static_cast<std::int16_t>(-1));
    const auto index = [&out](int x, int y) {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(out.w) +
               static_cast<std::size_t>(x);
    };
    constexpr std::array<std::uint32_t, 4> kLine{kViewsPaper, kViewsMinor, kViewsMajor, kViewsAxis};
    for (const OrthoView view : kOrthoViews) {
        const auto [ox, oy] = views_origin(view, layout);
        const int left = ox - half_px;
        const int top = oy - half_px;
        for (int y = 0; y < p; ++y) {
            for (int x = 0; x < p; ++x) {
                const int rank = std::max(grid_rank(x, 1, layout), grid_rank(y, -1, layout));
                out.pixels[index(left + x, top + y)] = kLine[static_cast<std::size_t>(rank)];
            }
        }
        const Sprite v =
            render_ortho(model, view, p, p, static_cast<float>(half_px),
                         static_cast<float>(half_px), static_cast<float>(layout.px_per_u));
        for (int y = 0; y < p; ++y) {
            for (int x = 0; x < p; ++x) {
                const int b = v.block_at(x, y);
                if (b == -1) {
                    continue;
                }
                std::uint32_t colour = v.at(x, y);
                // Where another block starts to the right or below: a seam.
                const int right = x + 1 < p ? v.block_at(x + 1, y) : -1;
                const int below = y + 1 < p ? v.block_at(x, y + 1) : -1;
                if (b >= 0 && ((right >= 0 && right != b) || (below >= 0 && below != b))) {
                    colour = darker(colour);
                }
                out.pixels[index(left + x, top + y)] = colour;
                out.block[index(left + x, top + y)] = static_cast<std::int16_t>(b);
            }
        }
    }
    return out;
}

TumbleKey tumble_key(const Pose& pose, float pitch_step_deg) noexcept {
    const auto step = [](float deg, float size) {
        const int steps = static_cast<int>(360.0f / size);
        const int i = static_cast<int>(std::lround(deg / size)) % steps;
        return i < 0 ? i + steps : i;
    };
    // Snapped to the asked step, then counted in the key's fine ones.
    const float pitch = std::round(pose.pitch_deg / pitch_step_deg) * pitch_step_deg;
    return {heading_index(pose.heading_deg), step(pitch, kTumblePitchStepDeg),
            step(pose.bank_deg, kTumbleBankStepDeg)};
}

Pose tumble_pose(const TumbleKey& key) noexcept {
    return {static_cast<float>(key.heading) * (360.0f / static_cast<float>(kHeadings)),
            static_cast<float>(key.pitch) * kTumblePitchStepDeg,
            static_cast<float>(key.bank) * kTumbleBankStepDeg};
}

Vec3 pose_point(Vec3 p, const Pose& pose) noexcept {
    // Bank about the nose (y): positive puts the right wing (x > 0) down.
    const float b = pose.bank_deg * kDegToRad;
    const Vec3 banked{p.x * std::cos(b) + p.z * std::sin(b), p.y,
                      p.z * std::cos(b) - p.x * std::sin(b)};
    // Pitch about the wings (x): positive puts the nose (y > 0) up.
    const float t = pose.pitch_deg * kDegToRad;
    const Vec3 pitched{banked.x, banked.y * std::cos(t) - banked.z * std::sin(t),
                       banked.y * std::sin(t) + banked.z * std::cos(t)};
    // Heading about the vertical: forward goes to (sin h, cos h), right to (cos h, -sin h).
    const float hd = pose.heading_deg * kDegToRad;
    return {pitched.x * std::cos(hd) + pitched.y * std::sin(hd),
            -pitched.x * std::sin(hd) + pitched.y * std::cos(hd), pitched.z};
}

Sprite render_model(const std::vector<Block>& model, const Pose& pose, int w, int h, float ox,
                    float oy, std::uint32_t parts, WingWear wear, const BurnLook& burn) {
    const std::array<Fire, 2> fires = {fire_of(model, 0, burn, parts),
                                       fire_of(model, 1, burn, parts)};
    std::vector<float> depth;
    Sprite s = render(model, pose, w, h, ox, oy, parts, false, wear, fires, depth);
    outline(s);
    for (const Fire& f : fires) {
        tongues(s, depth, f, pose, ox, oy);
    }
    return s;
}

Sprite render_model_plain(const std::vector<Block>& model, const Pose& pose, int w, int h, float ox,
                          float oy) {
    const std::array<Fire, 2> fires = {fire_of(model, 0, BurnLook{}, kAllParts),
                                       fire_of(model, 1, BurnLook{}, kAllParts)};
    std::vector<float> depth;
    return render(model, pose, w, h, ox, oy, kAllParts, false, WingWear{}, fires, depth);
}

Sprite render_shadow(const std::vector<Block>& model, const Pose& pose, int w, int h, float ox,
                     float oy, std::uint32_t parts, WingWear wear) {
    std::vector<float> depth;
    return render(model, pose, w, h, ox, oy, parts, true, wear, {}, depth);
}

} // namespace wof
