#include "core/wireframe.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace wof {
namespace {

using Pt = WirePoint;

[[nodiscard]] float cross(Pt o, Pt a, Pt b) noexcept {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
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
        while (k >= 2 && cross(h[k - 2], h[k - 1], q) <= 0.0f) {
            --k;
        }
        h[k++] = q;
    }
    const std::size_t lower = k + 1;
    for (std::size_t i = p.size() - 1; i-- > 0;) {
        while (k >= lower && cross(h[k - 2], h[k - 1], p[i]) <= 0.0f) {
            --k;
        }
        h[k++] = p[i];
    }
    h.resize(k - 1);
    return h;
}

[[nodiscard]] float area(const std::vector<Pt>& poly) noexcept {
    float twice = 0.0f;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Pt& a = poly[i];
        const Pt& b = poly[(i + 1) % poly.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return std::abs(twice) * 0.5f;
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

// Inside a counter-clockwise convex outline: strictly, or with its edge counted in (`edge`).
[[nodiscard]] bool inside(const std::vector<Pt>& poly, Pt q, bool edge = false) noexcept {
    if (poly.size() < 3) {
        return false;
    }
    constexpr float kOnEdge = 1e-4f;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const float c = cross(poly[i], poly[(i + 1) % poly.size()], q);
        if (edge ? c < -kOnEdge : c <= 0.0f) {
            return false;
        }
    }
    return true;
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
    // Only a surface's outside edge is drawn: a piece of a block's edge goes where just beyond it
    // is none of that surface's other blocks (no seams between the blocks a wing or a tail is
    // built from), and a wing's or the tail's edge not where it runs across the filled body.
    constexpr float kStep = 0.25f;   // u, the pieces an edge is tested in
    constexpr float kBeyond = 0.05f; // u, how far beyond the edge "outside" is looked for
    std::vector<WireLine> lines;
    for (std::size_t s = 0; s < shapes.size(); ++s) {
        const Shape& sh = shapes[s];
        const bool under_body =
            sh.part == Part::LeftWing || sh.part == Part::RightWing || sh.part == Part::Tail;
        const auto shown = [&](Pt mid, Pt out) {
            for (std::size_t o = 0; o < shapes.size(); ++o) {
                if (o != s && same_surface(shapes[o], sh) && inside(shapes[o].outline, out)) {
                    return false;
                }
            }
            if (under_body) {
                for (const std::vector<Pt>& b : body) {
                    if (inside(b, mid, true)) { // on the body's edge too: the fill draws it
                        return false;
                    }
                }
            }
            return true;
        };
        for (std::size_t i = 0; i < sh.outline.size(); ++i) {
            const Pt a = sh.outline[i];
            const Pt z = sh.outline[(i + 1) % sh.outline.size()];
            const float dx = z.x - a.x;
            const float dy = z.y - a.y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len <= 0.0f) {
                continue;
            }
            const Pt normal{dy / len, -dx / len}; // outward: the outline runs counter-clockwise
            const int pieces = std::max(1, static_cast<int>(std::ceil(len / kStep)));
            const auto at = [&](float t) { return Pt{a.x + dx * t, a.y + dy * t}; };
            bool open = false;
            float start = 0.0f;
            for (int k = 0; k < pieces; ++k) {
                const float t0 = static_cast<float>(k) / static_cast<float>(pieces);
                const float t1 = static_cast<float>(k + 1) / static_cast<float>(pieces);
                const Pt mid = at((t0 + t1) * 0.5f);
                const bool keep =
                    shown(mid, {mid.x + normal.x * kBeyond, mid.y + normal.y * kBeyond});
                if (keep && !open) {
                    open = true;
                    start = t0;
                } else if (!keep && open) {
                    open = false;
                    const Pt p0 = at(start);
                    const Pt p1 = at(t0);
                    lines.push_back({p0.x, p0.y, p1.x, p1.y, sh.part, sh.mount});
                }
            }
            if (open) {
                const Pt p0 = at(start);
                lines.push_back({p0.x, p0.y, z.x, z.y, sh.part, sh.mount});
            }
        }
    }
    return lines;
}

} // namespace wof
