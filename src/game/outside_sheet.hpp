#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's outside sounds (#463, design/sound.md, The standard for every sound): how loud
// each kind of them is as the game plays it (core/loudness), in ARCADE, and in SIMULATION through a
// closed canopy and in an open cockpit, near and far, each held to the standard; the hits on other
// planes at three strengths against your own engine and the engine of the plane they land on; then
// little flights to hear it by:
// - hits-quiet-STRENGTH-MODE.wav, STRENGTH before (as in format 72), a (the loudest), b (the
//   default) or c (the quietest) and MODE arcade or sim: your engine at full throttle and your guns
//   in bursts at a Bf 109E, two rounds in five hitting it, at 100 u, 300 u and 800 u: a Hurricane
//   I's eight Brownings, then a Tempest V's four Hispanos;
// - outside-engines-before-sim.wav and -now-sim: one plane past you, then four, then eight;
// - outside-guns-before-sim.wav and -now-sim: one plane firing near you, then four;
// - outside-busy-before-sim.wav and -now-sim: the thick of a fight.
// Each with its picture and its numbers (appended to `numbers`). 0 if every limit held and every
// file saved, else 1.
[[nodiscard]] int save_outside_models(const std::string& base, const std::string& folder,
                                      std::string& numbers);

} // namespace wof::game
