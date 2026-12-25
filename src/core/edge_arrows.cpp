#include "core/edge_arrows.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <numeric>
#include <utility>

#include "core/mp_screens.hpp"
#include "core/radar.hpp"

namespace wof {

namespace {

// Planes of a side within about 25 degrees of each other share an arrow, where they share.
constexpr float kShareRad = 0.45f;
constexpr float kFullTurn = 2.0f * std::numbers::pi_v<float>;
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
    // How far round from `a` to `b`, the shorter way: negative anticlockwise.
    [[nodiscard]] float between(float a, float b) const noexcept {
        return std::remainder(b - a, length());
    }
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

// How far along the line `from` to `to`, 0..1, is the first of it inside a view `w` x `h` px, or
// -1 if none is.
[[nodiscard]] float first_inside(ScreenPt from, ScreenPt to, float w, float h) noexcept {
    float in = 0.0f;
    float out = 1.0f;
    const std::array<std::array<float, 3>, 2> ways{
        {{from.x, to.x - from.x, w}, {from.y, to.y - from.y, h}}};
    for (const auto& [at, way, size] : ways) {
        if (way == 0.0f) {
            if (at < 0.0f || at > size) {
                return -1.0f;
            }
            continue;
        }
        const float a = -at / way;
        const float b = (size - at) / way;
        in = std::max(in, std::min(a, b));
        out = std::min(out, std::max(a, b));
    }
    return in <= out ? in : -1.0f;
}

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

FlyIn flies_in(const ViewXf& xf, const Track& followed, const Track& plane, int view_w,
               int view_h) noexcept {
    const auto on = [](const Track& k, float s) {
        Track straight = ahead(k, std::min(s, kHoldsTurnS));
        straight.turn = 0.0f;
        return ahead(straight, std::max(0.0f, s - kHoldsTurnS));
    };
    constexpr int kSteps = 8; // each taken as straight across the view
    ScreenPt from = xf.at(plane.x, plane.y, plane.z);
    for (int i = 1; i <= kSteps; ++i) {
        const float s = kFlyInS * static_cast<float>(i) / static_cast<float>(kSteps);
        const Track its = on(plane, s);
        const Track yours = on(followed, s);
        // The view goes with the plane it follows: as it is now, for the other less that one's way.
        const ScreenPt to = xf.at(its.x - (yours.x - followed.x), its.y - (yours.y - followed.y),
                                  its.z - (yours.z - followed.z));
        const float in = first_inside(from, to, static_cast<float>(view_w), //
                                      static_cast<float>(view_h));
        if (in >= 0.0f) {
            return {true, from.x + (to.x - from.x) * in, from.y + (to.y - from.y) * in};
        }
        from = to;
    }
    return {};
}

EdgeMark height_mark(float above_u, EdgeMark was) noexcept {
    if (std::abs(above_u) <= kLevelU + (was == EdgeMark::Level ? kLevelSlackU : 0.0f)) {
        return EdgeMark::Level;
    }
    return above_u > 0.0f ? EdgeMark::Higher : EdgeMark::Lower;
}

std::span<const MarkRect> mark_rects(EdgeMark mark) noexcept {
    // The "!" is 3 x 9: its stem, narrower at the foot, a gap and its dot.
    static constexpr std::array<MarkRect, 7> kHigher{{{0, -8, 1, 1}, // the arrow over it
                                                      {-1, -7, 3, 1},
                                                      {-2, -6, 5, 1},
                                                      {-3, -5, 7, 1},
                                                      {-1, -1, 3, 4},
                                                      {0, 3, 1, 2},
                                                      {-1, 6, 3, 2}}};
    static constexpr std::array<MarkRect, 5> kLevel{
        {{-3, -8, 7, 1}, {-1, -4, 3, 4}, {0, 0, 1, 2}, {-1, 3, 3, 2}, {-3, 8, 7, 1}}};
    static constexpr std::array<MarkRect, 7> kLower{{{-1, -8, 3, 4},
                                                     {0, -4, 1, 2},
                                                     {-1, -1, 3, 2},
                                                     {-3, 4, 7, 1}, // the arrow under it
                                                     {-2, 5, 5, 1},
                                                     {-1, 6, 3, 1},
                                                     {0, 7, 1, 1}}};
    switch (mark) {
    case EdgeMark::Higher:
        return kHigher;
    case EdgeMark::Level:
        return kLevel;
    case EdgeMark::Lower:
        return kLower;
    case EdgeMark::Arrow:
        break;
    }
    return {};
}

std::vector<PlacedArrow> EdgeArrows::place(const std::vector<OffScreen>& seen, int view_w,
                                           int view_h, float margin, float dt_s) {
    const float dt = std::max(0.0f, dt_s);
    if (view_w != view_w_ || view_h != view_h_) { // zoomed or resized: another edge altogether
        last_.clear();
        view_w_ = view_w;
        view_h_ = view_h;
    }
    struct Arrow {
        std::size_t plane = 0; // in `seen`
        bool bomber = false;
        bool locked = false;
        std::vector<std::size_t> sharing; // friends' bodies, if they share it
        EdgeMark mark = EdgeMark::Arrow;
        float held_s = 0.0f;
    };
    std::vector<Arrow> arrows;
    const auto was = [this](std::size_t body) -> const Last* {
        const auto it = std::find_if(last_.begin(), last_.end(),
                                     [body](const Last& l) { return l.body == body; });
        return it != last_.end() ? &*it : nullptr;
    };
    // Each enemy fighter has its own, and each friend about to fly in its "!".
    std::vector<bool> own(seen.size(), false);
    for (std::size_t i = 0; i < seen.size(); ++i) {
        const OffScreen& s = seen[i];
        Arrow a;
        a.plane = i;
        a.locked = s.locked;
        if (s.side == kEnemyArrows) {
            own[i] = !s.bomber;
        } else {
            const Last* before = was(s.body);
            const bool had = before != nullptr && before->mark != EdgeMark::Arrow;
            a.held_s = s.fly_in.coming ? 0.0f : had ? before->held_s + dt : kMarkHoldS;
            a.mark = height_mark(s.above_u, had ? before->mark : EdgeMark::Arrow);
            own[i] = a.held_s < kMarkHoldS;
        }
        if (own[i]) {
            arrows.push_back(std::move(a));
        }
    }
    // The enemy's bombers, and other teammates and escorts, share: one arrow a direction.
    for (const int side : {kEnemyArrows, kEscortArrows, kPlayerArrows}) {
        std::vector<Sighting> sharing;
        std::vector<std::size_t> planes;
        for (std::size_t i = 0; i < seen.size(); ++i) {
            const OffScreen& s = seen[i];
            if (s.side == side && !own[i]) {
                sharing.push_back({s.at.angle_rad, s.distance, s.bomber, s.locked});
                planes.push_back(i);
            }
        }
        for (const ArrowGroup& g : group_arrows(sharing, kShareRad)) {
            Arrow a;
            a.plane = planes[g.nearest];
            a.bomber = g.bomber;
            a.locked = g.locked;
            for (std::size_t i = 0; side != kEnemyArrows && i < g.members.size(); ++i) {
                a.sharing.push_back(seen[planes[g.members[i]]].body);
            }
            arrows.push_back(std::move(a));
        }
    }

    // Side by side, sliding to where they belong; a new one starts there. A "!" belongs where its
    // friend comes in, or last would have.
    const Edge edge(view_w, view_h, margin);
    std::vector<float> along;
    std::vector<float> room;
    std::vector<float> last;
    for (const Arrow& a : arrows) {
        const OffScreen& s = seen[a.plane];
        const Last* before = was(s.body);
        along.push_back(a.mark == EdgeMark::Arrow ? edge.along(s.at.x, s.at.y)
                        : s.fly_in.coming         ? edge.along(s.fly_in.x, s.fly_in.y)
                                                  : before->along);
        room.push_back(a.mark != EdgeMark::Arrow ? kMarkRoomPx
                       : a.bomber                ? kBomberArrowRoomPx
                                                 : kArrowRoomPx);
        last.push_back(before != nullptr ? before->nudge : 0.0f);
    }
    const std::vector<float> nudge = spread_along(along, room, edge.length(), last);
    // The friends' arrow that this new one takes over: another friend was its nearest last frame,
    // and it stood for this one too, or that friend shares this one now. (The nearer, of two that
    // have joined.)
    const auto has = [](const std::vector<std::size_t>& bodies, std::size_t body) {
        return std::find(bodies.begin(), bodies.end(), body) != bodies.end();
    };
    const auto leads = [&](std::size_t body) { // still the nearest of those sharing one
        return std::any_of(arrows.begin(), arrows.end(), [&](const Arrow& a) {
            return !a.sharing.empty() && seen[a.plane].body == body;
        });
    };
    const auto taken_over = [&](const Arrow& a, float place) -> const Last* {
        const OffScreen& s = seen[a.plane];
        const Last* from = nullptr;
        float nearest = edge.length();
        for (const Last& l : last_) {
            if (l.sharing.empty() || leads(l.body) ||
                (!has(l.sharing, s.body) && !has(a.sharing, l.body))) {
                continue;
            }
            const float off = std::abs(edge.between(place, l.stands()));
            if (off < nearest) {
                from = &l;
                nearest = off;
            }
        }
        return from;
    };
    const float left = std::exp(-dt / kSlideS); // of the way still to go
    std::vector<Last> now;
    for (std::size_t i = 0; i < arrows.size(); ++i) {
        const Arrow& a = arrows[i];
        const OffScreen& s = seen[a.plane];
        Last l;
        l.body = s.body;
        l.sharing = a.sharing;
        l.along = along[i];
        l.nudge = nudge[i];
        l.mark = a.mark;
        l.held_s = a.held_s;
        // Where it slides from: its own last place, for a "!", whose own can move a long way at
        // once, and for the arrow after it; or the one it takes over.
        const Last* before = was(s.body);
        const Last* from = nullptr;
        if (before != nullptr) {
            l.nudge += (before->nudge - l.nudge) * left;
            l.slide = before->slide * left;
            l.turn = before->turn * left;
            if (before->mark != EdgeMark::Arrow || l.mark != EdgeMark::Arrow) {
                from = before;
            }
        } else if (!a.sharing.empty()) {
            from = taken_over(a, along[i]);
            if (from != nullptr) {
                l.turn = std::remainder(from->angle_rad - s.at.angle_rad, kFullTurn) * left;
            }
        }
        if (from != nullptr) {
            l.slide = edge.between(l.along + l.nudge, from->stands()) * left;
        }
        l.angle_rad = s.at.angle_rad + l.turn;
        now.push_back(std::move(l));
    }
    last_ = std::move(now);

    // The nearest enemies over the farther, friends' clear of the lot, the locked one over those,
    // and a "!" over all.
    std::vector<std::size_t> order(arrows.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    const auto layer = [&](std::size_t i) {
        return arrows[i].mark != EdgeMark::Arrow            ? 3
               : arrows[i].locked                           ? 2
               : seen[arrows[i].plane].side == kEnemyArrows ? 0
                                                            : 1;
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
        const auto [x, y] = edge.at(last_[i].stands());
        const Colour colour = arrows[i].locked          ? kLockedArrow
                              : s.side == kEnemyArrows  ? enemy_arrow_colour(s.distance)
                              : s.side == kEscortArrows ? kEscortArrow
                                                        : kTeammateArrow;
        placed.push_back({s.body, x, y, last_[i].angle_rad,
                          arrows[i].bomber ? kBomberArrowSize : 1.0f, colour, arrows[i].mark});
    }
    return placed;
}

} // namespace wof
