#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's pops (#419, decided 57; design/sound_engine_model.md, The families on recipes):
// each family whose recipe has an `afterfire` line, and the Merlin to hear them against, as the
// game plays them, yours in ARCADE:
// - pops-FAMILY.wav: idling at speed, opened to full and held, chopped, then at half throttle;
// - pops-FAMILY-before.wav: the same without the line, so without its pops;
// - pops-FAMILY-dive.wav: the throttle shut at top speed, then dived to the limit;
// - pops-merlin.wav and pops-merlin-dive.wav: the Merlin's, on the engine model.
// Then what they measure (pops a second, the loudest over their own engine at full throttle and at
// idle), their cost, and the limits: between pops the recipe sample for sample as without them.
// 0 if every limit held and every file saved, else 1.
[[nodiscard]] int save_recipe_pops(const std::string& base, const std::string& folder,
                                   std::string& numbers);

} // namespace wof::game
