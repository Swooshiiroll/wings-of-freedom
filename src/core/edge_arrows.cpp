#include "core/edge_arrows.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

#include "core/mp_screens.hpp"
#include "core/radar.hpp"

namespace wof {

namespace {

// Planes of a side within about 25 degrees of each other share an arrow, where they share.
constexpr float kShareRad = 0.45f;
// The nudges' time constant: they've all but settled in a quarter of a second.
constexpr float kSlideS = 0.08f;
// How much of its last nudge an arrow leans, for its order: two side by side change places once one
// is about 5 px past the other. Without it, two in almost the same direction would keep swapping as
// the view shakes.
constexpr float kHoldShare = 0.25f;

// The rectangle the arrows stand on, `margin` inside the view, as a line: px clockwise from its
// top left corner.
struct Edge {
    float left = 0.0f;
    float top = 0.0f;
    float w = 1.0f;
    float h = 1.0f;

    Edge(int view_w, int view_h, float margin) noexcept
        : left(margin), top(margin), w(std::max(1.0f, static_cast<float>(view_w) - 2.0f * margin)),
          h(std::max(1.0f, static_cast<float>(view_h) - 2.0f * margin)) {}

    [[nodiscard]] float length() const noexcept { return 2.0f * (w + h); }
    // How far round a point on it is: by the side it's nearest.
    [[nodiscard]] float along(float x, float y) const noexcept {
        const float dx = std::clamp(x - left, 0.0f, w);
        const float dy = std::clamp(y - top, 0.0f, h);
        const std::array<float, 4> off{dy, w - dx, h - dy, dx}; // from the top, right, bottom, left
        switch (std::min_element(off.begin(), off.end()) - off.begin()) {
        case 0:
            return dx;
        case 1:
            return w + dy;
        case 2:
            return w + h + (w - dx);
        default:
            return 2.0f * w + h + (h - dy);
        }
    }
    [[nodiscard]] std::array<float, 2> at(float px) const noexcept {
        float s = std::fmod(px, length());
        s = s < 0.0f ? s + length() : s;
        if (s < w) {
            return {left + s, top};
        }
        if (s < w + h) {
            return {left + w, top + (s - w)};
        }
        if (s < 2.0f * w + h) {
            return {left + w - (s - w - h), top + h};
        }
        return {left, top + h - (s - 2.0f * w - h)};
    }
};

[[nodiscard]] Colour darker(Colour c, float share) noexcept {
    const auto part = [c, share](unsigned shift) {
        return static_cast<int>(std::lround(static_cast<float>((c >> shift) & 0xffu) * share));
    };
    return rgb(part(16u), part(8u), part(0u));
}

} // namespace

float squeeze_nudge(float px) noexcept {
    const float past = std::abs(px) - kFullNudgePx;
    if (past <= 0.0f) {
        return px;
    }
    constexpr float kMore = kFarthestNudgePx - kFullNudgePx;
    return std::copysign(kFullNudgePx + kMore * past / (kMore + past), px);
}

std::vector<float> spread_along(const std::vector<float>& along, const std::vector<float>& room,
                                float length, const std::vector<float>& last) {
    const std::size_t n = along.size();
    std::vector<float> nudge(n, 0.0f);
    if (n < 2) {
        return nudge;
    }
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(),
                     [&along](std::size_t a, std::size_t b) { return along[a] < along[b]; });
    // The edge is closed: cut it at its widest gap, so it can be taken as a line.
    std::size_t first = 0;
    float widest = along[order.front()] + length - along[order.back()];
    for (std::size_t i = 1; i < n; ++i) {
        const float gap = along[order[i]] - along[order[i - 1]];
        if (gap > widest) {
            widest = gap;
            first = i;
        }
    }
    std::vector<float> line = along;
    for (std::size_t i = 0; i < first; ++i) {
        line[order[i]] += length;
    }
    std::rotate(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(first), order.end());
    // In their order on it, each leaning a little the way it was last nudged: two change places
    // only once one is plainly past the other.
    std::vector<float> leaning = line;
    for (std::size_t i = 0; i < std::min(n, last.size()); ++i) {
        leaning[i] += kHoldShare * last[i];
    }
    std::stable_sort(order.begin(), order.end(),
                     [&leaning](std::size_t a, std::size_t b) { return leaning[a] < leaning[b]; });

    // Each one's place less the room of those before it: side by side is then "none before the
    // last", and the nearest such places are the means of the runs that break it (isotonic
    // regression, by pooling neighbours).
    struct Run {
        float sum = 0.0f;
        std::size_t count = 0;
        [[nodiscard]] float mean() const noexcept { return sum / static_cast<float>(count); }
    };
    std::vector<float> place(n); // its own, along the line
    std::vector<float> less(n);  // the room of those before it
    std::vector<Run> runs;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t k = order[i];
        less[i] = i > 0 ? less[i - 1] + 0.5f * (room[order[i - 1]] + room[k]) : 0.0f;
        place[i] = line[k];
        runs.push_back({place[i] - less[i], 1});
        while (runs.size() > 1 && runs[runs.size() - 2].mean() > runs.back().mean()) {
            const Run end = runs.back();
            runs.pop_back();
            runs.back().sum += end.sum;
            runs.back().count += end.count;
        }
    }
    std::vector<float> full(n); // the nudges with all their room
    std::vector<float> at(n);   // where each stands, squeezed
    std::size_t i = 0;
    for (const Run& run : runs) {
        for (std::size_t in = 0; in < run.count; ++in, ++i) {
            full[i] = run.mean() + less[i] - place[i];
            at[i] = place[i] + squeeze_nudge(full[i]);
        }
    }
    // A squeezed crowd leaves room it was given: those it pushed go back toward their own places,
    // outward from it, until each is just beside the one before. (The two that part, one pushed
    // each way, are never squeezed.)
    for (i = 1; i < n; ++i) {
        if (full[i] > 0.0f && full[i - 1] > 0.0f) {
            at[i] = std::min(at[i], std::max(place[i], at[i - 1] + less[i] - less[i - 1]));
        }
    }
    for (i = n - 1; i-- > 0;) {
        if (full[i] < 0.0f && full[i + 1] < 0.0f) {
            at[i] = std::max(at[i], std::min(place[i], at[i + 1] - less[i + 1] + less[i]));
        }
    }
    for (i = 0; i < n; ++i) {
        nudge[order[i]] = at[i] - place[i];
    }
    return nudge;
}

Colour enemy_arrow_colour(float distance_u) noexcept {
    // By the ratio of the distances: twice as far is as much darker near as far off.
    const float d = std::clamp(distance_u, kArrowNearU, kArrowFarU);
    const float far = std::log(d / kArrowNearU) / std::log(kArrowFarU / kArrowNearU);
    return darker(kEnemyArrow, 1.0f - (1.0f - kFarArrowShare) * far);
}

std::vector<PlacedArrow> EdgeArrows::place(const std::vector<OffScreen>& seen, int view_w,
                                           int view_h, float margin, float dt_s) {
    struct Arrow {
        std::size_t plane = 0; // in `seen`
        bool bomber = false;
        bool locked = false;
    };
    std::vector<Arrow> arrows;
    // Each enemy fighter has its own.
    for (std::size_t i = 0; i < seen.size(); ++i) {
        if (seen[i].side == kEnemyArrows && !seen[i].bomber) {
            arrows.push_back({i, false, seen[i].locked});
        }
    }
    // The enemy's bombers, teammates and escorts share: one arrow a direction.
    for (const int side : {kEnemyArrows, kEscortArrows, kPlayerArrows}) {
        std::vector<Sighting> sharing;
        std::vector<std::size_t> planes;
        for (std::size_t i = 0; i < seen.size(); ++i) {
            const OffScreen& s = seen[i];
            if (s.side == side && (side != kEnemyArrows || s.bomber)) {
                sharing.push_back({s.at.angle_rad, s.distance, s.bomber, s.locked});
                planes.push_back(i);
            }
        }
        for (const ArrowGroup& g : group_arrows(sharing, kShareRad)) {
            arrows.push_back({planes[g.nearest], g.bomber, g.locked});
        }
    }

    // Side by side, sliding to where they belong; a new one starts there.
    const Edge edge(view_w, view_h, margin);
    std::vector<float> along;
    std::vector<float> room;
    for (const Arrow& a : arrows) {
        const EdgeArrow& at = seen[a.plane].at;
        along.push_back(edge.along(at.x, at.y));
        room.push_back(a.bomber ? kBomberArrowRoomPx : kArrowRoomPx);
    }
    const auto was = [this](std::size_t body) {
        return std::find_if(nudges_.begin(), nudges_.end(),
                            [body](const Nudge& n) { return n.body == body; });
    };
    std::vector<float> last;
    for (const Arrow& a : arrows) {
        const auto it = was(seen[a.plane].body);
        last.push_back(it != nudges_.end() ? it->px : 0.0f);
    }
    std::vector<float> nudge = spread_along(along, room, edge.length(), last);
    const float left = std::exp(-std::max(0.0f, dt_s) / kSlideS); // of the way still to go
    std::vector<Nudge> now;
    for (std::size_t i = 0; i < arrows.size(); ++i) {
        const std::size_t body = seen[arrows[i].plane].body;
        if (was(body) != nudges_.end()) {
            nudge[i] += (last[i] - nudge[i]) * left;
        }
        now.push_back({body, nudge[i]});
    }
    nudges_ = std::move(now);

    // The nearest enemies over the farther, friends' clear of the lot, and the locked one on top.
    std::vector<std::size_t> order(arrows.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    const auto layer = [&](std::size_t i) {
        return arrows[i].locked ? 2 : seen[arrows[i].plane].side == kEnemyArrows ? 0 : 1;
    };
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (layer(a) != layer(b)) {
            return layer(a) < layer(b);
        }
        return seen[arrows[a].plane].distance > seen[arrows[b].plane].distance;
    });
    std::vector<PlacedArrow> placed;
    for (const std::size_t i : order) {
        const OffScreen& s = seen[arrows[i].plane];
        const auto [x, y] = edge.at(along[i] + nudge[i]);
        const Colour colour = arrows[i].locked          ? kLockedArrow
                              : s.side == kEnemyArrows  ? enemy_arrow_colour(s.distance)
                              : s.side == kEscortArrows ? kEscortArrow
                                                        : kTeammateArrow;
        placed.push_back(
            {s.body, x, y, s.at.angle_rad, arrows[i].bomber ? kBomberArrowSize : 1.0f, colour});
    }
    return placed;
}

} // namespace wof
