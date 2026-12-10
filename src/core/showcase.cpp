#include "core/showcase.hpp"

#include <algorithm>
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

int showcase_looks(const Showcase& s) noexcept {
    return has_looks(showcase_plane(s)) ? kLookCount : 1;
}

void showcase_move(Showcase& s, const Progress& g, int by) noexcept {
    if (by == 0) {
        return;
    }
    const int step = by < 0 ? -1 : 1;
    if (s.in_looks) {
        const int looks = showcase_looks(s);
        s.look = ((s.look + by) % looks + looks) % looks;
        return;
    }
    const NationProgress& n = progress_of(s, g);
    const auto size = static_cast<int>(fighter_line(n.nation).size());
    if (size == 0) {
        return;
    }
    for (int left = by < 0 ? -by : by; left > 0; --left) {
        // Only to planes you own: the first always is, so this ends.
        for (int tries = 0; tries < size; ++tries) {
            s.plane = (s.plane + step + size) % size;
            if (owned(n, s.plane)) {
                break;
            }
        }
    }
}

void showcase_nation(Showcase& s, const Progress& g, int by) noexcept {
    if (s.in_looks || by == 0) {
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

ShowcaseAction showcase_select(Showcase& s, Progress& g) noexcept {
    NationProgress& n = g.nations[static_cast<std::size_t>(nation_slot(nation_of(s)))];
    if (!owned(n, s.plane)) {
        return ShowcaseAction::None;
    }
    PlaneProgress& p = n.planes[static_cast<std::size_t>(s.plane)];
    if (!s.in_looks) {
        s.in_looks = true;
        s.look = std::clamp(static_cast<int>(p.look), 0, showcase_looks(s) - 1);
        return ShowcaseAction::None;
    }
    const auto look = static_cast<Look>(std::clamp(s.look, 0, showcase_looks(s) - 1));
    if (!owns_look(p, look) || p.look == look) {
        return ShowcaseAction::None;
    }
    p.look = look;
    return ShowcaseAction::Equipped;
}

ShowcaseAction showcase_back(Showcase& s) noexcept {
    if (s.in_looks) {
        s.in_looks = false;
        return ShowcaseAction::None;
    }
    return ShowcaseAction::Back;
}

void showcase_point_plane(Showcase& s, const Progress& g, int step) noexcept {
    if (owned(progress_of(s, g), step)) {
        s.plane = step;
        s.in_looks = false;
    }
}

void showcase_point_look(Showcase& s, int look) noexcept {
    if (s.in_looks && look >= 0 && look < showcase_looks(s)) {
        s.look = look;
    }
}

Look showcase_shown(const Showcase& s, const Progress& g) noexcept {
    const NationProgress& n = progress_of(s, g);
    if (!owned(n, s.plane)) {
        return Look::Plain;
    }
    const PlaneProgress& p = n.planes[static_cast<std::size_t>(s.plane)];
    if (s.in_looks) {
        const auto lit = static_cast<Look>(std::clamp(s.look, 0, showcase_looks(s) - 1));
        if (owns_look(p, lit)) {
            return lit;
        }
    }
    return p.look;
}

} // namespace wof
