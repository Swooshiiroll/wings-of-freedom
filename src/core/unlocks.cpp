#include "core/unlocks.hpp"

#include <algorithm>

namespace wof {
namespace {

// Its rank: its step in its line, from 1.
[[nodiscard]] int rank_of(PlaneId id) noexcept {
    return line_step(id) + 1;
}

} // namespace

int ace_goal(PlaneId id) noexcept {
    return 5 + rank_of(id);
}

int tour_goal(PlaneId id) noexcept {
    return 4 + rank_of(id);
}

bool experte(PlaneId id) noexcept {
    return plane_type(id).nation == Nation::Germany;
}

std::vector<Unlocked> note_progress(PlaneProgress& p, PlaneId plane, int sortie_kills,
                                    int cleared_wave) {
    std::vector<Unlocked> out;
    if (!has_looks(plane)) {
        return out;
    }
    p.best_kills = std::max(p.best_kills, sortie_kills);
    p.best_wave = std::max(p.best_wave, cleared_wave);
    const auto unlock = [&](Look look, bool met) {
        if (met && !owns_look(p, look)) {
            p.looks = static_cast<std::uint8_t>(p.looks | (1u << static_cast<unsigned>(look)));
            out.push_back({plane, look});
        }
    };
    unlock(Look::Ace, sortie_kills >= ace_goal(plane));
    unlock(Look::Tour, cleared_wave >= tour_goal(plane));
    return out;
}

std::string unlock_message(PlaneId plane, Look look) {
    const std::string name(look_info(plane, look).name);
    if (look == Look::Tour) {
        return "TOUR COMPLETE - " + name + " UNLOCKED";
    }
    return std::string(experte(plane) ? "EXPERTE" : "ACE") + " ACHIEVED - " + name + " UNLOCKED";
}

std::string goal_text(const PlaneProgress& p, PlaneId plane, Look look) {
    if (look == Look::Ace) {
        return std::to_string(ace_goal(plane)) + " KILLS IN ONE SORTIE - BEST " +
               std::to_string(p.best_kills);
    }
    if (look == Look::Tour) {
        return "CLEAR WAVE " + std::to_string(tour_goal(plane)) + " - BEST " +
               std::to_string(p.best_wave);
    }
    return {};
}

} // namespace wof
