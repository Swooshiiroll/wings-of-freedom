#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's guns (#408; design/sound_guns.md, Build plan A and A2): the five named guns'
// specs read from assets/sound/guns/ID.txt (a custom/sound/guns/ file of the same name first,
// `like` too), built into their shot tables by the gun model (core/gun_model.hpp) and rendered
// into `folder`, each render twice, crack-led and thump-led (decided 30), LEAD `crack` or `thump`:
// for each gun gun-ID-single-LEAD.wav (one shot, close), gun-ID-burst-LEAD.wav (one gun firing
// 1.5 s, close) and gun-ID-outside-LEAD.wav (the same burst at 400 u); the five fits of build plan
// A (core/gun_model.hpp, kGunSheetFits) as gun-FIT-LEAD.wav (ARCADE: the close mix) and
// gun-FIT-sim-LEAD.wav (SIMULATION: each slot's cockpit mix through your own engine's canopy
// muffle); and gun-browning-303-chip.wav, once, a chip-style Browning burst to compare (decided
// 10). Each thump-led render also gets a listening copy, its name plus -matched
// (gun-ID-burst-thump-matched.wav), at its crack-led twin's whole-file RMS, or at a -1 dBFS peak
// if that's less (decided 34). Each with its picture, PNG, and a numbers.txt line (appended to
// `numbers`): its numbers, its shots a second, the measured pulse, the report's centre, its power
// under 200 Hz, 200-800 Hz and over 1 kHz, what the voice cost as a share of one core, and a
// copy's gain; then, for each lead, the measures' table and the spec's automatic guards
// (design/sound_guns.md, Validation), and the copies' table. A spec with mistakes is listed by
// line on stderr and in numbers.txt and left out. `base` is the executable's folder. 0 if every
// spec read cleanly, every guard but the timed one held in both leads and every file saved, else
// 1.
[[nodiscard]] int save_gun_models(const std::string& base, const std::string& folder,
                                  std::string& numbers);

} // namespace wof::game
