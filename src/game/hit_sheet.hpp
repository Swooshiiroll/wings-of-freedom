#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's hits (#408 build plan D; design/sound_guns.md, Hits, and Build plan, D): the hit
// bank built as the game builds it (core/hit_model.hpp), played as the game plays it, through its
// mixer, a hit stream (core/hit_voice.hpp) and its levels, into `folder`:
// - hit-CALIBRE-SURFACE.wav, each calibre on each surface, on you in ARCADE: its three variants a
//   half second apart, then a second of that calibre's usual gun at its rate, every round hitting.
//   Armour's ping is over metal skin, as in the game; hit-armour-ping.wav is a 20 mm on the plate
//   alone;
// - hits-on-you-PLANE.wav and -sim (SIMULATION), the Hurricane I, Spitfire IX and Mosquito VI: your
//   engine at full throttle, and rifle rounds, then 20 mm, on the fuselage, the engine, a wing, the
//   tail and the armoured pilot in turn;
// - hits-yours.wav and -sim: your eight Brownings in bursts at a Bf 109E 300 u ahead, two in five
//   hitting; hits-yours-cannon and -sim, a Tempest V's four Hispanos;
// - hits-others.wav and -sim: a fight 400 u off, then 1,200 u, its guns and its hits.
// Mono, so no pan is in them. Each with its picture, PNG, and a numbers.txt line (appended to
// `numbers`); then each hit's measures, the hits against your guns and your engine in both modes,
// what the streams cost as a share of one core, and the spec's guards. `base` is the executable's
// folder. 0 if every guard but the timed ones held and every file saved, else 1.
[[nodiscard]] int save_hit_models(const std::string& base, const std::string& folder,
                                  std::string& numbers);

} // namespace wof::game
