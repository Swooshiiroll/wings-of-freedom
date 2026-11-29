#include "core/view.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace wof {

ViewFit fit_view(int out_w, int out_h) noexcept {
    const int w = std::max(1, out_w);
    const int h = std::max(1, out_h);
    const int scale = std::max(1, std::min(w / kBaseViewW, h / kBaseViewH));
    return {scale, (w + scale - 1) / scale, (h + scale - 1) / scale};
}

const char* zoom_name(Zoom z) noexcept {
    return z == Zoom::Close ? "close" : z == Zoom::Far ? "far" : "medium";
}

bool parse_zoom(std::string_view text, Zoom& out) noexcept {
    for (int i = 0; i < kZooms; ++i) {
        const auto z = static_cast<Zoom>(i);
        if (text == zoom_name(z)) {
            out = z;
            return true;
        }
    }
    return false;
}

Zoom zoom_step(Zoom z, int dir) noexcept {
    return static_cast<Zoom>(std::clamp(static_cast<int>(z) + dir, 0, kZooms - 1));
}

ViewFit fit_world(const ViewFit& view, int out_w, int panel_h, Zoom z) noexcept {
    const int scale = std::max(1, view.scale - static_cast<int>(z));
    const int pixels_w = std::max(1, out_w);
    const int pixels_h = std::max(1, view.h - panel_h) * view.scale;
    return {scale, (pixels_w + scale - 1) / scale, std::max(60, (pixels_h + scale - 1) / scale)};
}

WindowSize start_window(int usable_w, int usable_h, int decor_h) noexcept {
    const int k = std::max(1, std::min(usable_w / kBaseViewW, (usable_h - decor_h) / kBaseViewH));
    return {kBaseViewW * k, kBaseViewH * k};
}

EdgeArrow edge_arrow(float px, float py, int view_w, int view_h, float margin) noexcept {
    const float cx = static_cast<float>(view_w) * 0.5f;
    const float cy = static_cast<float>(view_h) * 0.5f;
    const float dx = px - cx;
    const float dy = py - cy;
    const float hw = std::max(1.0f, cx - margin);
    const float hh = std::max(1.0f, cy - margin);
    EdgeArrow a{px, py, std::atan2(dy, dx), true};
    if (std::abs(dx) <= hw && std::abs(dy) <= hh) {
        return a;
    }
    // Pull the point in along its line from the centre until it meets the inner rectangle.
    const float k = std::min(std::abs(dx) > 0.0f ? hw / std::abs(dx) : 1e9f,
                             std::abs(dy) > 0.0f ? hh / std::abs(dy) : 1e9f);
    a.x = cx + dx * k;
    a.y = cy + dy * k;
    a.on_screen = false;
    return a;
}

std::vector<ArrowGroup> group_arrows(const std::vector<Sighting>& seen, float spread_rad,
                                     float level_u) {
    std::vector<std::size_t> order(seen.size());
    for (std::size_t i = 0; i < order.size(); ++i) {
        order[i] = i;
    }
    std::stable_sort(order.begin(), order.end(), [&seen](std::size_t a, std::size_t b) {
        return seen[a].distance < seen[b].distance;
    });
    std::vector<ArrowGroup> groups;
    for (const std::size_t i : order) {
        const Sighting& s = seen[i];
        const auto joined = std::find_if(groups.begin(), groups.end(), [&](const ArrowGroup& g) {
            constexpr float kTurn = 2.0f * std::numbers::pi_v<float>;
            return std::abs(std::remainder(s.angle_rad - g.angle_rad, kTurn)) <= spread_rad;
        });
        if (joined != groups.end()) {
            joined->bomber = joined->bomber || s.bomber;
            joined->locked = joined->locked || s.locked;
        } else {
            const HeightMark mark = s.dz > level_u    ? HeightMark::Higher
                                    : s.dz < -level_u ? HeightMark::Lower
                                                      : HeightMark::Level;
            groups.push_back({s.angle_rad, mark, i, s.bomber, s.locked});
        }
    }
    return groups;
}

} // namespace wof
