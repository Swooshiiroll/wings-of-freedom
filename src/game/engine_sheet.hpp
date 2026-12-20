#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's engine models (#419; design/sound_engine_model.md, Build plan step 2, and The
// sheet's renders): each variant spec the sheet knows a plane for (the Merlin III as the Spitfire
// I's step 0, the Merlin 66 as the Spitfire IX's step 1) read from assets/sound/engines/ (a
// custom/sound/engines/ file of the same name first, `like` too), and rendered by the engine model
// (core/engine_model.hpp) at idle, cruise, full, N1's run-up and a throttle chop into `folder`
// as model-VARIANT-CONDITION.wav and .png, with a numbers.txt line each (appended to `numbers`):
// its numbers, the engine measures (its firing frequency marked and looked near) and what the
// render cost as a share of one core. A spec with mistakes is listed by line on stderr and in
// numbers.txt and left out. `base` is the executable's folder. 0 if every spec read cleanly and
// every file saved, else 1.
[[nodiscard]] int save_engine_models(const std::string& base, const std::string& folder,
                                     std::string& numbers);

} // namespace wof::game
