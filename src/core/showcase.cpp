#include "core/showcase.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace wof {
namespace {

[[nodiscard]] Nation nation_of(const Showcase& s) noexcept {
    return kRosterNations[static_cast<std::size_t>(
        std::clamp(s.nation, 0, static_cast<int>(kRosterNations.size()) - 1))];
}

[[nodiscard]] const NationProgress& progress_of(const Showcase& s, const Progress& g) noexcept {
    return g.nations[static_cast<std::size_t>(nation_slot(nation_of(s)))];
}

[[nodiscard]] bool owned(const NationProgress& n, int step) noexcept {
    const auto size = static_cast<int>(fighter_line(n.nation).size());
    return step >= 0 && step < size && n.planes[static_cast<std::size_t>(step)].owned;
}

// The lit plane's looks shown: Plain, then each one earned, in order.
struct Shown {
    std::array<Look, kLookCount> looks{};
    int count = 0;
};
[[nodiscard]] Shown shown_looks(const Showcase& s, const Progress& g) noexcept {
    Shown out;
    out.looks[0] = Look::Plain;
    out.count = 1;
    const NationProgress& n = progress_of(s, g);
    if (!owned(n, s.plane) || !has_looks(showcase_plane(s))) {
        return out;
    }
    const PlaneProgress& p = n.planes[static_cast<std::size_t>(s.plane)];
    for (int i = 1; i < kLookCount; ++i) {
        const auto look = static_cast<Look>(i);
        if (owns_look(p, look)) {
            out.looks[static_cast<std::size_t>(out.count++)] = look;
        }
    }
    return out;
}

// The lit look's row in the looks shown (0, Plain, if it isn't among them).
[[nodiscard]] int lit_row(const Showcase& s, const Shown& shown) noexcept {
    for (int i = 0; i < shown.count; ++i) {
        if (static_cast<int>(shown.looks[static_cast<std::size_t>(i)]) == s.look) {
            return i;
        }
    }
    return 0;
}

// The lit look, always one shown (Plain if `s.look` isn't).
[[nodiscard]] Look lit_look(const Showcase& s, const Progress& g) noexcept {
    const Shown shown = shown_looks(s, g);
    return shown.looks[static_cast<std::size_t>(lit_row(s, shown))];
}

// On `nation`'s plane you fly (or its first, always yours).
void land_on(Showcase& s, const Progress& g, int nation) noexcept {
    s.nation = nation;
    s.in_looks = false;
    s.look = 0;
    const NationProgress& n = progress_of(s, g);
    s.plane = owned(n, n.flying) ? n.flying : 0;
}

} // namespace

Showcase open_showcase(const Progress& g, Nation nation) noexcept {
    Showcase s;
    land_on(s, g, nation_slot(nation));
    return s;
}

PlaneId showcase_plane(const Showcase& s) noexcept {
    const FighterLine line = fighter_line(nation_of(s));
    if (line.empty()) {
        return PlaneId{};
    }
    return line[static_cast<std::size_t>(
        std::clamp(s.plane, 0, static_cast<int>(line.size()) - 1))];
}

int showcase_looks(const Showcase& s, const Progress& g) noexcept {
    return shown_looks(s, g).count;
}

Look showcase_look_at(const Showcase& s, const Progress& g, int row) noexcept {
    const Shown shown = shown_looks(s, g);
    return row >= 0 && row < shown.count ? shown.looks[static_cast<std::size_t>(row)] : Look::Plain;
}

void showcase_move(Showcase& s, const Progress& g, int by) noexcept {
    if (by == 0) {
        return;
    }
    const int step = by < 0 ? -1 : 1;
    if (s.in_looks) {
        const Shown shown = shown_looks(s, g);
        const int row = ((lit_row(s, shown) + by) % shown.count + shown.count) % shown.count;
        s.look = static_cast<int>(shown.looks[static_cast<std::size_t>(row)]);
        return;
    }
    const NationProgress& n = progress_of(s, g);
    const auto size = static_cast<int>(fighter_line(n.nation).size());
    if (size == 0) {
        return;
    }
    // The owned plane after `from` going `step` (from -1 or `size`: the first or the last), or -1
    // past the end of the list.
    const auto next_owned = [&](int from) {
        for (int at = from + step; at >= 0 && at < size; at += step) {
            if (owned(n, at)) {
                return at;
            }
        }
        return -1;
    };
    for (int left = by < 0 ? -by : by; left > 0; --left) {
        switch (s.row) {
        case ShowcaseRow::Nation: // Down onto the first plane, Up round to BACK
            if (step > 0) {
                s.row = ShowcaseRow::Planes;
                s.plane = std::max(0, next_owned(-1)); // the first is always yours
            } else {
                s.row = ShowcaseRow::Back;
            }
            break;
        case ShowcaseRow::Back: // Up onto the last plane, Down round to the nation row
            if (step < 0) {
                s.row = ShowcaseRow::Planes;
                s.plane = std::max(0, next_owned(size));
            } else {
                s.row = ShowcaseRow::Nation;
            }
            break;
        case ShowcaseRow::Planes: {
            const int at = next_owned(s.plane); // only planes you own
            if (at >= 0) {
                s.plane = at;
            } else {
                s.row = step < 0 ? ShowcaseRow::Nation : ShowcaseRow::Back;
            }
            break;
        }
        }
    }
}

void showcase_nation(Showcase& s, const Progress& g, int by) noexcept {
    if (by == 0) {
        return;
    }
    const auto count = static_cast<int>(kRosterNations.size());
    int next = s.nation;
    for (int tries = 0; tries < count; ++tries) {
        next = ((next + (by < 0 ? -1 : 1)) % count + count) % count;
        if (!fighter_line(kRosterNations[static_cast<std::size_t>(next)]).empty()) {
            break;
        }
    }
    land_on(s, g, next);
}

ShowcaseAction showcase_side(Showcase& s, const Progress& g, int dir) noexcept {
    if (dir == 0) {
        return ShowcaseAction::None;
    }
    if (s.in_looks) {
        s.in_looks = dir > 0; // Left: back to the planes
        return ShowcaseAction::None;
    }
    switch (s.row) {
    case ShowcaseRow::Nation:
        showcase_nation(s, g, dir);
        return ShowcaseAction::None;
    case ShowcaseRow::Back:
        return dir < 0 ? ShowcaseAction::Back : ShowcaseAction::None;
    case ShowcaseRow::Planes:
        if (dir < 0) {
            return ShowcaseAction::Back; // as Left from fitting's parts
        }
        if (owned(progress_of(s, g), s.plane)) {
            s.in_looks = true;
            s.look = static_cast<int>(
                progress_of(s, g).planes[static_cast<std::size_t>(s.plane)].look); // as worn
        }
        return ShowcaseAction::None;
    }
    return ShowcaseAction::None;
}

ShowcaseAction showcase_select(Showcase& s, Progress& g) noexcept {
    if (!s.in_looks && s.row != ShowcaseRow::Planes) {
        return s.row == ShowcaseRow::Back ? ShowcaseAction::Back : ShowcaseAction::None;
    }
    NationProgress& n = g.nations[static_cast<std::size_t>(nation_slot(nation_of(s)))];
    if (!owned(n, s.plane)) {
        return ShowcaseAction::None;
    }
    PlaneProgress& p = n.planes[static_cast<std::size_t>(s.plane)];
    if (!s.in_looks) {
        s.in_looks = true;
        s.look = static_cast<int>(p.look); // on the look it wears, always one you have
        return ShowcaseAction::None;
    }
    const Look look = lit_look(s, g);
    if (!owns_look(p, look) || p.look == look) {
        return ShowcaseAction::None;
    }
    p.look = look;
    return ShowcaseAction::Equipped;
}

ShowcaseAction showcase_back(Showcase& s) noexcept {
    s.in_looks = false;
    return ShowcaseAction::Back;
}

void showcase_point_plane(Showcase& s, const Progress& g, int step) noexcept {
    if (owned(progress_of(s, g), step)) {
        s.plane = step;
        s.in_looks = false;
        s.row = ShowcaseRow::Planes;
    }
}

void showcase_point_row(Showcase& s, ShowcaseRow row) noexcept {
    s.row = row;
    s.in_looks = false;
}

void showcase_point_look(Showcase& s, const Progress& g, int row) noexcept {
    if (s.in_looks && row >= 0 && row < showcase_looks(s, g)) {
        s.look = static_cast<int>(showcase_look_at(s, g, row));
    }
}

Look showcase_shown(const Showcase& s, const Progress& g) noexcept {
    const NationProgress& n = progress_of(s, g);
    if (!owned(n, s.plane)) {
        return Look::Plain;
    }
    const PlaneProgress& p = n.planes[static_cast<std::size_t>(s.plane)];
    return s.in_looks ? lit_look(s, g) : p.look;
}

ShowcaseFit showcase_fit(float length, float span, float height, int w, int h) noexcept {
    // Margins for the views' 1 px outlines and breathing room: 24 px across in all (split by
    // length against span, so about 11 for the side view and 13 for the top) and 6 up and down.
    const float len = std::max(1.0f, length);
    const float wide = std::max(1.0f, span);
    const float tall = std::max({1.0f, len, height}); // the top view is the plane's length tall
    ShowcaseFit f;
    f.px =
        std::max(1, static_cast<int>(std::floor(std::min(static_cast<float>(w - 24) / (len + wide),
                                                         static_cast<float>(h - 6) / tall))));
    f.side_w = static_cast<int>(std::floor(static_cast<float>(w) * len / (len + wide)));
    return f;
}

} // namespace wof
