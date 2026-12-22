#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "game/audio.hpp"

namespace wof {
struct Rules;
}

namespace wof::game {

// Your guns in flight (#408 build plan B, design/sound_guns.md): core/gun_listen plans your gun
// voice from the world (your plane's fired rounds, Sound Mode); this carries the plan out on
// Audio's gun voice, started kept on your first rounds, fed each tick's rounds, and stopped after
// the last. It reads the world and never changes it. Main thread only; with no audio (a tool mode,
// no device) it does nothing at all.
class GunSounds {
  public:
    GunSounds() { actions_.reserve(8); }

    // Once a frame while a flight shows, as EngineSounds::update (game/engine_sounds.hpp): `bodies`
    // as the view draws them, `listener` your plane and the view's, `mode` Options > Audio's Sound
    // Mode, the `clocks` the rounds are counted on (core/gun_listen.hpp: in a joined game your
    // plane's own, not the world's), and the Guns volume (`guns_volume`, 0 to 100: at 0 no gun
    // voice starts, and one playing stops).
    void update(Audio* audio, std::span<const Body> bodies, const Rules& rules,
                const Listener& listener, const SoundParams& p, SoundMode mode,
                const GunClocks& clocks, int guns_volume);
    // No flight under the screen (the title, the hangar, the save slots): your guns stop.
    void stop(Audio* audio);

  private:
    void run(Audio& audio);

    GunListen listen_;
    std::vector<GunVoiceAction> actions_;
    Voice voice_;
};

} // namespace wof::game
