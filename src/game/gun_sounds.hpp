#pragma once

#include <array>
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

// The guns in flight (#408 build plans B and C, design/sound_guns.md): core/gun_listen plans your
// gun voice and every other firing plane's from the world (the rounds each has fired, Sound Mode);
// this carries the plan out on Audio's gun voices: yours started kept on your first rounds, the
// others' as they come into earshot firing, each fed its rounds as they're fired, set as it moves,
// and stopped after its last. It reads the world and never changes it. Main thread only; with no
// audio (a tool mode, no device) it does nothing at all.
class GunSounds {
  public:
    // `pauses`: they hold with the effects as the game pauses. The sound board's play on.
    explicit GunSounds(bool pauses = true) : pauses_(pauses) {
        actions_.reserve(3 * kGunVoicesHeard);
    }

    // Once a frame while a flight shows, after EngineSounds::update (game/engine_sounds.hpp):
    // `scene` the world as it stands and as the view draws it, `listener` your plane and the
    // view's, `mode` Options > Audio's Sound Mode, the `clocks` the rounds are counted on
    // (core/gun_listen.hpp: in a joined game your plane's own, and the tick the others are shown
    // at), the Guns volume (`guns_volume`, 0 to 100: at 0 no gun voice starts, and those playing
    // stop), and whether an engine waits for room (EngineSounds::waiting: a plane's guns the mixer
    // dropped come back after the engines).
    void update(Audio* audio, const GunScene& scene, const Rules& rules, const Listener& listener,
                const SoundParams& p, SoundMode mode, const GunClocks& clocks, int guns_volume,
                bool engines_waiting);
    // No flight under the screen (the title, the hangar, the save slots): every gun stops.
    void stop(Audio* audio);

  private:
    void run(Audio& audio);

    bool pauses_ = true;
    GunListen listen_; // yours
    OtherGuns others_; // everyone else's
    std::vector<GunVoiceAction> actions_;
    std::array<Voice, kGunVoicesHeard> voices_{}; // by GunVoiceAction::voice: yours first
};

} // namespace wof::game
