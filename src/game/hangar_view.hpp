#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "core/body.hpp"
#include "core/fitting.hpp"
#include "core/hangar.hpp"
#include "core/progress.hpp"
#include "core/score.hpp"
#include "core/units.hpp"
#include "core/world.hpp"

namespace wof::game {

// Draws the hangar (core/hangar.hpp) and the run summary (design/aircraft_tree.md, Screens), in art
// pixels, with the debug font.

// Which way a click at `x` on the nation tab goes: -1 on its left half, else 1.
[[nodiscard]] int hangar_tab_dir(int view_w, float x) noexcept;

// The hangar's row under a view position, or -1.
[[nodiscard]] int hangar_row_at(int view_w, int view_h, const Hangar& h, float x, float y);

// The page whose tab is under a view position, or -1.
[[nodiscard]] int hangar_page_at(int view_w, int view_h, const Hangar& h, float x, float y);

// In training (h.training) the planes are all free, and `range` says what's picked. Beside the
// list, the highlighted plane's stats as fitted (#262). `clock`: a multiplayer Hangar opened at
// base shows its time to take-off as its title (AT BASE: ..., owner 2026-12-13); empty for none.
void draw_hangar(SDL_Renderer* r, const Hangar& h, const NationProgress& n, Nation nation,
                 const RangeSetup& range, const Rules& rules, UnitSystem units, int view_w,
                 int view_h, const std::string& clock = {});

// The fitting screen (core/fitting.hpp, #262): the plane's name and figures across the top, its
// parts (or, while picking a fit, its stats) on the left, the highlighted part's fits and the
// highlighted fit's details on the right. `n` is the nation's progress, its points to spend and
// the plane's fits (in training, `fitted` says what's on and everything is free).
void draw_fitting(SDL_Renderer* r, const Fitting& f, const NationProgress& n, const Outfit& fitted,
                  const Rules& rules, UnitSystem units, int view_w, int view_h,
                  const std::string& clock = {}); // as the Hangar's

// What a click on the fitting screen hits: a part (in_fits false) or a fit of the shown ladder,
// its index; false for neither.
[[nodiscard]] bool fitting_hit(int view_w, int view_h, const Fitting& f, float x, float y,
                               bool& in_fits, int& index);

struct Summary {
    Outcome outcome = Outcome::Flying;
    long seconds = 0;
    int wave = 0;
    RunTally tally; // kills and banked points over every sortie
    Payout payout;  // the last sortie's, when it didn't get home
    Nation nation = Nation::US;
    bool kept = false; // progress is saved: the banked points are the nation's now
    int points_now = 0;
    int through = 0;         // enemy bombers that reached your base
    int guns = 0;            // flak guns destroyed
    bool stood_down = false; // ended at base
    std::string reason;      // how the plane was lost, as the message strip says it
    // The paint looks unlocked this run (#290), as the message strip said them.
    std::vector<std::string> unlocks{};
};

// Centred across the view, ending just above `bottom`: the end menu is under it (#234).
void draw_summary(SDL_Renderer* r, const Summary& s, int view_w, float bottom);

} // namespace wof::game
