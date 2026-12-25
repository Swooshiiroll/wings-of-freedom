#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's engine models (#419; design/sound_engine_model.md, Generic engines, and The
// sheet's renders): each engine family on the model, as a plane of its own (the Merlin as the
// Spitfire I's step 0, the Merlin two-stage as the Spitfire IX's step 1, the DB 60X as the
// Bf 109G-6's, the BMW 801 as the Fw 190A-8's, the Double Wasp as the F6F-3's and the Double Wasp
// turbo as the P-47D's; of Japan's, the Kotobuki as the Ki-27b's, the Sakae as the A6M2's, the
// Sakae with stacks as the A6M5's, the Ha-109 as the Ki-44's and the Homare as the Ki-84's; each
// step 0), its spec read from custom/sound/engines/FAMILY.txt, `like` too (none is shipped since
// decided 58: every engine plays its recipe, so without a custom one there's nothing here), and
// rendered by the engine model (core/engine_model.hpp) at idle,
// half throttle, full and a throttle chop into `folder` as model-FAMILY-CONDITION.wav and .png,
// with a numbers.txt line each (appended to `numbers`): its numbers, the engine measures (its
// firing frequency marked and looked near) and what the render cost as a share of one core. A spec
// with mistakes is listed by line on stderr and in numbers.txt and left out. `base` is the
// executable's folder. Then what the busiest engines cost, mixed: yours and eight heard, on their
// recipes (recipe-busy-single, recipe-busy-twins), and on the model for custom specs. 0 if every
// spec read cleanly and every file saved, else 1.
[[nodiscard]] int save_engine_models(const std::string& base, const std::string& folder,
                                     std::string& numbers);

} // namespace wof::game
