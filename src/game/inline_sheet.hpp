#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's inline engines (#419, build plan E; design/sound_engine_model.md, The inline
// engines as built): each of the seven families as the game plays it, by one of its planes:
// - inline-FAMILY.wav: yours in ARCADE: idling, opened to full and held, chopped, then at half;
// - inline-FAMILY-before.wav: the same on its recipe, as it was;
// - inline-FAMILY-past.wav: one flying past you, your own engine stopped;
// - inline-all.wav: a Merlin and then the seven, 2 s each at full throttle, to tell them apart.
// Each with its picture and its numbers (appended to `numbers`). 0 if every limit held and every
// file saved, else 1.
[[nodiscard]] int save_inline_engines(const std::string& base, const std::string& folder,
                                      std::string& numbers);

} // namespace wof::game
