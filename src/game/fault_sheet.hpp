#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's hurt engines (#410; design/sound_blasts.md, Engines), each a little flight
// (core/hurt_flight) heard as the game hears it (core/engine_listen, core/glide_listen) and mixed
// by its mixer, into `folder`, yours and in SIMULATION (-sim) too, for a V12 (the Spitfire I's
// Merlin), a radial (the Fw 190A-8's BMW 801), an engine on its recipe (the P-40E's Allison) and a
// twin with only its right engine hurt (the Bf 110C):
// - hurt-rough-ID.wav: whole, half its health gone, three quarters gone, next to none left;
// - hurt-shot-out-, hurt-burnt-out-, hurt-out-of-fuel- and hurt-tank-ID.wav: dying, and the
//   glide after it (the twin flies on on its left, but for the fuel);
// - hurt-howl-past-ID.wav: another plane going down past you with a good engine, to the ground;
//   hurt-howl-yours-ID.wav, yours from the camera; and hurt-fall-dead.wav, the Merlin's both
//   ways with its engine shot out: only the wind;
// - hurt-dying-beside.wav: the four ways again, another Spitfire's 40 u off;
// - hurt-glide-open-sim.wav: out of fuel in a Fury's open cockpit;
// - hurt-jet.wav: the F-22's hurt, shot out and out of fuel;
// - hurt-busy.wav: your guns and your rough engine among eight others, dying, howling and whole,
//   through the final limiter.
// Each with its picture, PNG, and a numbers.txt line (appended to `numbers`); then what they cost
// against whole engines, how many voices they take, and the guards. 0 if every guard held and every
// file saved, else 1.
[[nodiscard]] int save_fault_models(const std::string& base, const std::string& folder,
                                    std::string& numbers);

} // namespace wof::game
