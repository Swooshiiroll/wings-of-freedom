#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's balance (#455, design/sound.md, Balance): how loud every plane's engine and guns
// are as the game plays them (core/loudness), at every step, near and far, alone and in a crowd,
// each held to its limit; then little flights to hear it by, each as it was before the balance too
// (balance-NAME-before.wav):
// - balance-engines.wav and balance-engines-half.wav: every engine family in turn, as yours;
// - balance-throttle.wav: the throttle closed and opened, on a recipe and then on the model;
// - balance-passes.wav (and -sim): one plane past you, then four, then eight;
// - balance-arriving.wav (and -sim): planes joining you one by one, to eight;
// - balance-guns.wav: fits from the lightest to the heaviest;
// - balance-other-guns.wav: one plane firing near you, then four;
// - balance-bursts.wav: one plane firing on beside you as five more fire short bursts;
// - balance-watching.wav (and -sim): your cockpit, your fall and crash, then the camera on a
//   teammate, on another, and back in your cockpit (before: as the camera first was);
// - balance-watching-guns.wav: from your cockpit among firing planes to a teammate among others,
// and
//   back;
// - balance-dive-p51b-3.wav, balance-dive-p47d-1.wav (and -sim): yours to its dive limit (#454);
// - balance-busy.wav (and -sim): the thick of a fight.
// Each with its picture and its numbers (appended to `numbers`). 0 if every limit held and every
// file saved, else 1.
[[nodiscard]] int save_balance_models(const std::string& base, const std::string& folder,
                                      std::string& numbers);

} // namespace wof::game
