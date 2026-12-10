#include "core/wireframe.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace wof {
namespace {

using Pt = WirePoint;

// The cross product, in doubles: the models' corners are floats, so their differences and
// products come out exact there, and a point repeated or right on a line gives exactly 0 on every
// compiler. In floats GCC fuses the multiply and the subtract (MSVC doesn't), which turned a
// repeated corner's 0 into a hair either side and left it doubled in a hull.
[[nodiscard]] double cross(Pt o, Pt a, Pt b) noexcept {
    const double ax = static_cast<double>(a.x) - static_cast<double>(o.x);
    const double ay = static_cast<double>(a.y) - static_cast<double>(o.y);
    const double bx = static_cast<double>(b.x) - static_cast<double>(o.x);
    const double by = static_cast<double>(b.y) - static_cast<double>(o.y);
    return ax * by - ay * bx;
}

// The convex hull (Andrew's monotone chain), counter-clockwise.
[[nodiscard]] std::vector<Pt> hull(std::vector<Pt> p) {
    std::sort(p.begin(), p.end(),
              [](Pt a, Pt b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    if (p.size() < 3) {
        return p;
    }
    std::vector<Pt> h(p.size() * 2);
    std::size_t k = 0;
    for (const Pt& q : p) {
        while (k >= 2 && cross(h[k - 2], h[k - 1], q) <= 0.0) {
            --k;
        }
        h[k++] = q;
    }
    const std::size_t lower = k + 1;
    for (std::size_t i = p.size() - 1; i-- > 0;) {
        while (k >= lower && cross(h[k - 2], h[k - 1], p[i]) <= 0.0) {
            --k;
        }
        h[k++] = p[i];
    }
    h.resize(k - 1);
    return h;
}

[[nodiscard]] float area(const std::vector<Pt>& poly) noexcept {
    double twice = 0.0; // in doubles too, so a block right at the size limit falls the same way
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Pt& a = poly[i];
        const Pt& b = poly[(i + 1) % poly.size()];
        twice += static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
    }
    return static_cast<float>(std::abs(twice) * 0.5);
}

} // namespace

std::vector<std::vector<WirePoint>> body_shapes(const std::vector<Block>& model) {
    std::vector<std::vector<WirePoint>> shapes;
    for (const Block& b : model) {
        if (b.part != Part::Fuselage) {
            continue;
        }
        std::vector<Pt> corners;
        float left = 0.0f;
        float right = 0.0f;
        for (const Vec3& c : b.corners) {
            corners.push_back({c.x, c.y});
            left = std::min(left, c.x);
            right = std::max(right, c.x);
        }
        if (left < 0.0f && right > 0.0f) {
            shapes.push_back(hull(std::move(corners)));
        }
    }
    return shapes;
}

namespace {

// A stretch of a segment, as fractions of it from its start (0) to its end (1).
struct Span {
    float lo = 0.0f;
    float hi = 0.0f;
};

// The stretch of the segment p0 -> p1 inside a counter-clockwise convex outline: strictly (on
// its edge is out), or with the outline's edge counted in (`edge`). Empty (lo >= hi) when it
// misses. Its ends are where the segment crosses the outline, worked out exactly rather than
// sampled, and models line their blocks' edges up exactly, so anything within kFlat of an
// outline's edge is on it: the same models give the same lines on every compiler.
[[nodiscard]] Span clip(const std::vector<Pt>& poly, Pt p0, Pt p1, bool edge) noexcept {
    if (poly.size() < 3) {
        return {};
    }
    constexpr double kFlat = 1e-9;   // u², on the line
    constexpr double kOnEdge = 1e-4; // u², near enough the edge to count it in
    const double slack = edge ? kOnEdge : -kFlat;
    double lo = 0.0;
    double hi = 1.0;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Pt& a = poly[i];
        const Pt& b = poly[(i + 1) % poly.size()];
        if (a.x == b.x && a.y == b.y) {
            continue; // a corner given twice is no edge
        }
        // Inside this edge where c0 + t (c1 - c0) > 0: the cross product runs straight along it.
        const double c0 = cross(a, b, p0) + slack;
        const double c1 = cross(a, b, p1) + slack;
        if (c0 <= 0.0 && c1 <= 0.0) {
            return {};
        }
        if (c0 > 0.0 && c1 > 0.0) {
            continue;
        }
        const double t = c0 / (c0 - c1);
        if (c0 <= 0.0) {
            lo = std::max(lo, t);
        } else {
            hi = std::min(hi, t);
        }
        if (lo >= hi) {
            return {};
        }
    }
    return {static_cast<float>(lo), static_cast<float>(hi)};
}

} // namespace

std::vector<WireLine> top_wireframe(const std::vector<Block>& model, float min_area) {
    struct Shape {
        std::vector<Pt> outline;
        Part part = Part::Fuselage;
        Part mount = Part::Fuselage;
        float low = 0.0f; // its height range, u
        float high = 0.0f;
    };
    std::vector<Shape> shapes;
    for (const Block& b : model) {
        std::vector<Pt> corners;
        float low = b.corners.empty() ? 0.0f : b.corners.front().z;
        float high = low;
        for (const Vec3& c : b.corners) {
            corners.push_back({c.x, c.y});
            low = std::min(low, c.z);
            high = std::max(high, c.z);
        }
        std::vector<Pt> outline = hull(std::move(corners));
        if (b.detail || outline.size() < 3 || area(outline) < min_area) {
            continue;
        }
        shapes.push_back({std::move(outline), b.part, b.mount, low, high});
    }
    // Two blocks of a part are one surface when their heights meet: a wing's panels, a tail's
    // pieces. A biplane's upper and lower wings don't, so each keeps its own outline (owner).
    constexpr float kMeet = 0.05f; // u
    const auto same_surface = [&](const Shape& a, const Shape& b) {
        return a.part == b.part && a.low <= b.high + kMeet && b.low <= a.high + kMeet;
    };
    // The filled body the wings and the tail stop at, from its structure only: paint (detail
    // blocks) never changes the wireframe.
    std::vector<Block> structure;
    for (const Block& b : model) {
        if (!b.detail) {
            structure.push_back(b);
        }
    }
    const std::vector<std::vector<Pt>> body = body_shapes(structure);
    // Only a surface's outside edge is drawn: a stretch of a block's edge goes where just beyond
    // it is none of that surface's other blocks (no seams between the blocks a wing or a tail is
    // built from), and a wing's or the tail's edge not where it runs across the filled body (or
    // along its edge, which the fill draws).
    constexpr float kBeyond = 0.05f; // u, how far beyond the edge "outside" is looked for
    constexpr float kLeast = 0.02f;  // u, shorter bits left between hidden stretches are dropped
    std::vector<WireLine> lines;
    for (std::size_t s = 0; s < shapes.size(); ++s) {
        const Shape& sh = shapes[s];
        const bool under_body =
            sh.part == Part::LeftWing || sh.part == Part::RightWing || sh.part == Part::Tail;
        for (std::size_t i = 0; i < sh.outline.size(); ++i) {
            const Pt a = sh.outline[i];
            const Pt z = sh.outline[(i + 1) % sh.outline.size()];
            const float dx = z.x - a.x;
            const float dy = z.y - a.y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len <= 0.0f) {
                continue;
            }
            // Outward: the outline runs counter-clockwise.
            const Pt out{dy / len * kBeyond, -dx / len * kBeyond};
            const Pt a_out{a.x + out.x, a.y + out.y};
            const Pt z_out{z.x + out.x, z.y + out.y};
            std::vector<Span> hidden;
            for (std::size_t o = 0; o < shapes.size(); ++o) {
                if (o != s && same_surface(shapes[o], sh)) {
                    hidden.push_back(clip(shapes[o].outline, a_out, z_out, false));
                }
            }
            if (under_body) {
                for (const std::vector<Pt>& b : body) {
                    hidden.push_back(clip(b, a, z, true));
                }
            }
            std::sort(hidden.begin(), hidden.end(),
                      [](Span l, Span r) { return l.lo < r.lo || (l.lo == r.lo && l.hi < r.hi); });
            // What's left between the hidden stretches is drawn.
            const auto draw = [&](float t0, float t1) {
                if ((t1 - t0) * len < kLeast) {
                    return;
                }
                const Pt p0 = t0 <= 0.0f ? a : Pt{a.x + dx * t0, a.y + dy * t0};
                const Pt p1 = t1 >= 1.0f ? z : Pt{a.x + dx * t1, a.y + dy * t1};
                lines.push_back({p0.x, p0.y, p1.x, p1.y, sh.part, sh.mount});
            };
            float from = 0.0f;
            for (const Span& h : hidden) {
                if (h.lo >= h.hi) {
                    continue;
                }
                if (h.lo > from) {
                    draw(from, h.lo);
                }
                from = std::max(from, h.hi);
            }
            if (from < 1.0f) {
                draw(from, 1.0f);
            }
        }
    }
    return lines;
}

} // namespace wof
