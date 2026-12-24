#pragma once

#include <cstdint>

#include "core/engine_model.hpp"
#include "core/sound_recipe.hpp"

namespace wof {

// The pops of an engine on its recipe (#419, decided 57; design/sound_engine_model.md, The families
// on recipes): a recipe with an `afterfire` line pops as an engine on the engine model does, after
// a throttle chop and in a dive with the throttle back. They are the model's own: an EngineModel of
// an engine with no cylinders (EngineBuild::events 0), so nothing sounds but its afterfire, decided
// and made by the same code as the Merlin's, and in its exhaust. The mixer plays it beside the
// recipe's voice and adds the two, so the recipe itself is never touched: with no pop sounding it's
// the same samples as without the line. Integer only.

// What a recipe engine's pops are worked out from (VoiceParams::pops): its crank's rpm (Q16), its
// load and its overrun (Q16 0..1, as EngineInputs'), and which of its engines fire (a bit each,
// the left or only one first; 0: none, so no pops: a recipe played with no plane).
struct PopsHeard {
    std::int32_t rpm = 0;
    std::int32_t load = 0;
    std::int32_t overrun = 0;
    std::uint32_t firing = 0;

    friend constexpr bool operator==(const PopsHeard&, const PopsHeard&) = default;
};

// The model of a recipe's pops: its `afterfire` line's, through the Merlin's exhausts (and the
// line's muffle, a turbo's), for an engine rated at `rated_rpm`.
[[nodiscard]] EngineBuild pops_build(const Recipe& recipe, int rated_rpm) noexcept;
// Engine `e`'s inputs, at the high-cut's scale (EngineTune::highcut).
[[nodiscard]] EngineInputs pops_inputs(const PopsHeard& p, int e, std::int32_t highcut) noexcept;

// The recipes play about this much louder than the model's engines (3.2 dB; core/balance.cpp's
// rows), and each voice's trim takes it off again: so the pops go up by it too (Q16), to stand as
// far over their own engine as the Merlin's do over it.
inline constexpr std::int64_t kPopsOver = 94'700;

} // namespace wof
