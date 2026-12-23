#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's flak (#409 step 3; design/sound_blasts.md, Flak), heard and mixed as the game
// does (game/sheet_flight), into `folder`, by nation (us, de, uk, jp):
// - flak-burst-NATION.wav and -sim: its heavy shell's bursts, two right by you (30 ft), two at
//   1,000 ft and two at 5,000 ft; in SIMULATION each comes when its sound does;
// - flak-guns-NATION.wav: its light guns firing at you by the game's own rule as you fly past them
//   and then over them at 500 ft: three machine guns, then three cannon, in ARCADE; then the cannon
//   again in SIMULATION;
// - flak-heavy-guns.wav: the heavy guns' own fire from low over them, each nation's twice from
//   300 ft, then the 8.8 cm's from 1,000 ft and 1,500 ft;
// - flak-barrage.wav and -sim: six 8.8 cm guns firing at you as you fly through at 5,000 ft with
//   your engine, another plane firing behind you from 5 s on;
// - flak-busy.wav: your guns over a stick of 1,000 lb bombs, a plane coming down and flak of every
//   kind, low.
// The first two are mono, each voice hard left, as the bombs' renders; the rest placed as in flight
// (their left side), so 3 dB under, through the final limiter. Each with its picture, PNG, and a
// numbers.txt line (appended to `numbers`); then every burst's and gun's measures, how loud they
// are against your guns, what they cost, and the spec's guards. 0 if every guard but the timed one
// held and every file saved, else 1.
[[nodiscard]] int save_flak_models(const std::string& base, const std::string& folder,
                                   std::string& numbers);

} // namespace wof::game
