#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's pops (#419, decided 57 and 58; design/sound_engine_model.md, The families on
// recipes): each of the twenty-three piston families, on a plane of its own as the game plays it,
// yours in ARCADE:
// - pops-FAMILY.wav: idling at speed, opened to full and held, chopped, then at half throttle;
// - pops-FAMILY-before.wav: the same without the line, so without its pops;
// - pops-FAMILY-dive.wav: the throttle shut at top speed, then dived to the limit.
// Then what they measure against the Merlin's (pops a second, the loudest over their own engine at
// full throttle and at idle), their cost, and the limits: between pops the recipe sample for sample
// as without them. 0 if every limit held and every file saved, else 1.
[[nodiscard]] int save_recipe_pops(const std::string& base, const std::string& folder,
                                   std::string& numbers);

} // namespace wof::game
