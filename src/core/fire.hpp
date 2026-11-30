#pragma once

#include <cstdint>

#include "core/body.hpp"
#include "core/damage.hpp"
#include "core/rng.hpp"

namespace wof {

// Engine fire (design/damage.md): a badly hit engine catches, burns itself out, and in time
// spreads to the fuselage and the pilot, until a fast dive blows it out or the extinguisher puts
// it out. No SDL.

[[nodiscard]] bool on_fire(const Body& b) noexcept; // any engine burning

enum class FireChange : std::uint8_t {
    None,
    Caught,       // an engine caught fire this tick
    BlownOut,     // put out by the dive
    Extinguished, // by the extinguisher, the engine unharmed by it
    Limp,         // by the standard extinguisher: the engine in limp mode from here
};

// Developer tool (number pad 9): sets the next engine still running alight, down to the share it
// would catch at. Nothing to a plane that can't be hurt.
void start_fire(Body& b, const DamageParams& d) noexcept;

// One tick of a plane's fire: hit engines may catch (by chance), burning ones
// lose health and then spread, a fast enough dive (against `dive_limit_u_s`) or `extinguish`
// puts them out. Returns what changed.
FireChange update_fire(Body& b, const DamageParams& d, bool extinguish, float dive_limit_u_s,
                       Rng& rng, float dt) noexcept;

} // namespace wof
