#pragma once

#include <string>
#include <vector>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"

namespace wof {

// The paint looks' goals (design/paint_unlocks.md, #290): earned by flying the plane in the
// campaign, never in training. The numbers come from the plane's rank, its step in its line
// (1 to 12; owner, 2026-12-08). No SDL.

// Planes shot down in one sortie for the Ace look (Experte on German planes): 5 + rank.
[[nodiscard]] int ace_goal(PlaneId id) noexcept;
// The wave to clear in one Escalation run for the Tour Complete look: 4 + rank.
[[nodiscard]] int tour_goal(PlaneId id) noexcept;
// German planes' Ace looks are called Experte.
[[nodiscard]] bool experte(PlaneId id) noexcept;

// A look just unlocked.
struct Unlocked {
    PlaneId plane{};
    Look look = Look::Plain;

    friend constexpr bool operator==(const Unlocked&, const Unlocked&) = default;
};

// Where a campaign run stands for `plane`, the one flown now: the planes shot down this sortie
// (kills count planes only) and the highest wave cleared this run. Raises its bests and unlocks
// each look whose goal is met, returning the looks just unlocked (in a plane without looks,
// none).
std::vector<Unlocked> note_progress(PlaneProgress& p, PlaneId plane, int sortie_kills,
                                    int cleared_wave);

// The message strip's line, and the end screen's, for a look just unlocked:
// "ACE ACHIEVED - FLYING TIGERS UNLOCKED", "EXPERTE ACHIEVED - ..." on German planes,
// "TOUR COMPLETE - ... UNLOCKED" (owner, 2026-12-09).
[[nodiscard]] std::string unlock_message(PlaneId plane, Look look);

// A locked look's goal and your best, for the later Achievements page (paint_unlocks.md, Later;
// the Hangar no longer shows locked looks): "6 KILLS IN ONE SORTIE - BEST 3",
// "CLEAR WAVE 5 - BEST 2". Empty for Plain.
[[nodiscard]] std::string goal_text(const PlaneProgress& p, PlaneId plane, Look look);

} // namespace wof
