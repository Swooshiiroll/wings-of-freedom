#pragma once

#include "core/planes.hpp"

namespace wof {

// The fitting screen's words for each fit (#262): the real name of what a plane left the factory
// with, and the note its details box shows, what a fit fixed or bettered on the fit before
// (owner-approved 2026-12-06; researched in design/factory_fits.md, sources there). Parts are the
// fitting screen's (core/fitting.hpp): 0 engine to 9 rear gunner; step 0 is the factory fit.

// The factory part's name ("525 HP KESTREL IIS"); nullptr if the plane left the factory with
// nothing there.
[[nodiscard]] const char* factory_part_name(PlaneId plane, int part) noexcept;
// A fit's note: the plane's own, else the one every plane shares; nullptr if there is none.
[[nodiscard]] const char* fit_text_note(PlaneId plane, int part, int step) noexcept;
// The note for flaps fitted at the factory.
[[nodiscard]] const char* factory_flaps_note() noexcept;

} // namespace wof
