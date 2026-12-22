#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's guns (#408; design/sound_guns.md, Build plans B and C): every gun type's spec
// read as the game reads it (game/audio.hpp read_gun_specs: assets/sound/guns/ID.txt, a
// custom/sound/guns/ file of the same name first, `like` too), its tables built as the game builds
// them (thump-led, decided 37; core/gun_listen.hpp build_gun_table_set), and rendered into `folder`
// through the gun voice (core/gun_voice.hpp: its budget, barrels, body and limiter):
// - for each gun, gun-ID-single.wav (one shot, close: the table alone) and gun-ID-burst.wav (one
//   gun at its sheet rate, close, 1.5 s or six shots), and for the five named guns of build plan
//   A gun-ID-burst-crack.wav too (crack-led, the reference);
// - for each fighter at each GUNS step, gun-PLANE-STEP.wav (ARCADE: the trigger's guns, the close
//   mix) and gun-PLANE-STEP-sim.wav (SIMULATION: each slot's cockpit mix through your own engine's
//   canopy muffle), firing 3 s; and for each that takes a rear gunner, gun-PLANE-gunner.wav and
//   -sim (your gunner alone, at own_gunner).
// All those at the voice's own level: own_guns and sim_own_guns, which turn it down in the game,
// aren't in them.
// - Others' guns (build plan C), flown past you firing as the sound board's fly-by goes (6 s, 40 u
//   off at the closest), each as the game plays another plane's, through its mixer: at other_guns
//   of your guns' loudness, by its distance and Doppler, dulled by the air. gun-ID-flyby.wav, one
//   gun of each type; gun-PLANE-0-flyby.wav for build plan A's five fits, and -flyby-sim through a
//   closed canopy; gun-BOMBER-gunners-flyby.wav, a bomber's gunners in their bursts. Mono, so
//   their pan isn't in them.
// Each with its picture, PNG, and a numbers.txt line (appended to `numbers`): its numbers, rounds
// and shots, the measured pulse, the report, ring and knock, its power under 200 Hz, 200-800 Hz
// and over 1 kHz, the limiter's work and what the voice cost as a share of one core; then the
// measures' table and the spec's automatic guards (Validation), among them eight Brownings as
// played (at the mode's gain) against your engine in ARCADE and in SIMULATION, at the default
// tuning; how loud eight Brownings of another plane are at four distances against your own and your
// engine; and what others' gun voices cost, up to a 16-plane fight's. Every spec file must parse
// with no mistakes, and every gun type have its own: a spec with mistakes is listed by line on
// stderr and in numbers.txt. `base` is the executable's folder. 0 if every spec read cleanly, every
// guard but the timed one held and every file saved, else 1.
[[nodiscard]] int save_gun_models(const std::string& base, const std::string& folder,
                                  std::string& numbers);

} // namespace wof::game
