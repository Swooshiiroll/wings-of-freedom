#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's wounds (#410 step 5; design/sound_blasts.md, Wounds), each a little flight
// (core/wound_flight: your Hurricane I firing in bursts, a Bf 109E coming past you firing) heard by
// the game's own planners and mixed by its mixer, into `folder`, in ARCADE and (-sim) SIMULATION:
// - wound-first.wav and wound-second.wav: the shock 2 s in, till it has cleared;
// - wound-on-you.wav: the first with hits landing on you all through it;
// - wound-dull.wav: the same scene unhurt, then what stays after one wound and after two;
// - wound-fatal.wav: the third, your plane howling down and into the ground;
// - wound-ringing-fading.wav: the ringing alone, as a first wound's and a second's fade;
// - wound-busy.wav: in the thick of it, through the final limiter.
// (wound-ringing.wav is its recipe's own, steady.) Each with its picture, PNG, and a numbers.txt
// line (appended to `numbers`); then the shock's measures, what it costs, how many voices play, and
// the guards. 0 if every guard held and every file saved, else 1.
[[nodiscard]] int save_wound_models(const std::string& base, const std::string& folder,
                                    std::string& numbers);

} // namespace wof::game
