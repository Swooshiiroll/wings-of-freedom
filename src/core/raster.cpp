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

// A part on the centreline narrower than a pixel (fin, spinner) would cover no pixel centre seen
// end-on, heading north or south, and vanish.
[[nodiscard]] bool centre_sliver(const Block& b) noexcept {
    float lo = b.corners[0].x;
    float hi = lo;
    for (const Vec3& c : b.corners) {
        lo = std::min(lo, c.x);
        hi = std::max(hi, c.x);
    }
    return std::abs(lo + hi) < 0.01f && (hi - lo) * std::numbers::sqrt2_v<float> < 1.0f;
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
    float lo = blk.corners[0].y;
    float hi = lo;
    for (const Vec3& c : blk.corners) {
        lo = std::min(lo, c.y);
        hi = std::max(hi, c.y);
    }
    out.span = span;
    out.back = lo;
    out.chord = std::max(0.1f, hi - lo);
    return out;
}

// Fills a triangle into the sprite where it's nearer than what's there. `ma`, `mb` and `mc` are
// its corners in the model's frame, for the wear.
void fill(const Projected& a, const Projected& b, const Projected& c, Vec3 ma, Vec3 mb, Vec3 mc,
          const BlockWear& wear, std::uint32_t colour, std::int16_t id, Sprite& s,
          std::vector<float>& depth) {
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
                if (wear.level > 0) {
                    const Spot spot = wear.at({wa * ma.x + wb * mb.x + wc * mc.x,
                                               wa * ma.y + wb * mb.y + wc * mc.y,
                                               wa * ma.z + wb * mb.z + wc * mc.z});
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
              std::uint32_t parts, bool flat, WingWear wear) {
    Sprite s;
    s.w = w;
    s.h = h;
    const auto n = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    s.pixels.assign(n, 0u);
    s.block.assign(n, static_cast<std::int16_t>(-1));
    std::vector<float> depth(n, -std::numeric_limits<float>::infinity());
    const float sun_len = std::sqrt(dot(kSun, kSun));
    for (std::size_t bi = 0; bi < model.size(); ++bi) {
        const Block& blk = model[bi];
        if ((part_bit(blk.part) & parts) == 0) {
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
                // shows, not the inside of the wing.
                if (worn.level > 0 && dot(normal, kToEye) <= 0.0f) {
                    continue;
                }
                const float len = std::sqrt(dot(normal, normal));
                const float lit =
                    len > 0.0f ? std::max(0.0f, dot(normal, kSun) / (len * sun_len)) : 0.0f;
                colour = shaded(blk.colour, kAmbient + (1.0f - kAmbient) * lit);
            }
            const auto id = static_cast<std::int16_t>(bi);
            const auto& m = blk.corners;
            fill(pr[c0], pr[c1], pr[c2], m[c0], m[c1], m[c2], worn, colour, id, s, depth);
            fill(pr[c0], pr[c2], pr[c3], m[c0], m[c2], m[c3], worn, colour, id, s, depth);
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

} // namespace

TumbleKey tumble_key(const Pose& pose) noexcept {
    constexpr int kSteps = static_cast<int>(360.0f / kTumbleStepDeg);
    const auto step = [](float deg) {
        const int i = static_cast<int>(std::lround(deg / kTumbleStepDeg)) % kSteps;
        return i < 0 ? i + kSteps : i;
    };
    return {heading_index(pose.heading_deg), step(pose.pitch_deg), step(pose.bank_deg)};
}

Pose tumble_pose(const TumbleKey& key) noexcept {
    return {static_cast<float>(key.heading) * (360.0f / static_cast<float>(kHeadings)),
            static_cast<float>(key.pitch) * kTumbleStepDeg,
            static_cast<float>(key.bank) * kTumbleStepDeg};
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
                    float oy, std::uint32_t parts, WingWear wear) {
    Sprite s = render(model, pose, w, h, ox, oy, parts, false, wear);
    outline(s);
    return s;
}

Sprite render_shadow(const std::vector<Block>& model, const Pose& pose, int w, int h, float ox,
                     float oy, std::uint32_t parts, WingWear wear) {
    return render(model, pose, w, h, ox, oy, parts, true, wear);
}

} // namespace wof
