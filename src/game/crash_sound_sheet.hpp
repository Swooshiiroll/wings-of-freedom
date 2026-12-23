#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's crashes (#409 step 2; design/sound_blasts.md, Crashes), heard and mixed as the
// game does (game/sheet_flight), into `folder`:
// - crash-LOOK-PLANE.wav, each look (steep, middle, shallow) of a fabric biplane (the Gladiator), a
//   metal fighter (the P-51D), the wooden Mosquito and a big bomber (the He 111): in ARCADE two
//   different ones 1,000 ft below you and one 5,000 ft, then in SIMULATION one of each;
// - crash-yours.wav and -sim: you're shot down at full throttle, your guns firing and another plane
//   firing by you; 1.5 s after the crash the death screen comes up, and everything but your crash
//   fades; crash-yours-shallow, a belly landing; crash-yours-leaving, the death screen left early;
// - collision-yours.wav and -sim, two fighters, you one of them; collision-others, two others 300 u
//   off, in ARCADE and then in SIMULATION;
// - crashes-busy.wav and -sim: your guns over a stick of 1,000 lb bombs, a collision and five
//   planes coming down round you.
// The first are mono, each voice hard left, as the bombs' renders; those with your crash, a
// collision or everything at once are placed as in flight (their left side), through the final
// limiter, so 3 dB under. Each with its picture, PNG, and a numbers.txt line (appended to
// `numbers`); then every look's measures, how loud crashes are against a bomb and your guns, what
// they cost, and the spec's guards. 0 if every guard but the timed one held and every file saved,
// else 1.
[[nodiscard]] int save_crash_models(const std::string& base, const std::string& folder,
                                    std::string& numbers);

} // namespace wof::game
