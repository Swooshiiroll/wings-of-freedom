#pragma once

#include <span>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "core/wound_listen.hpp"
#include "game/audio.hpp"

namespace wof::game {

// Your own wounds (#410, design/sound_blasts.md, Wounds): core/wound_listen works out what they do
// to your hearing; this puts it on everything of the world at once (Audio::set_hearing) and plays
// the ringing (the recipe wound-ringing, in the ears' own place: PlayOptions::ears). It reads the
// world and never changes it. Main thread only; with no audio (a tool mode, no device) it does
// nothing at all.
class WoundSounds {
  public:
    // `board`: the sound board's own, on its own sounds, playing on over a paused game.
    explicit WoundSounds(bool board = false) : board_(board) {}

    // Once a frame while a flight shows, before every other sound's update: `bodies` as the view
    // draws them, `clocks` as the guns' (GunSounds::update), the Wind & Cues volume (0 to 100: at 0
    // the ringing never starts). The numbers all the others are to be heard with
    // (WoundListen::heard_with).
    SoundParams update(Audio* audio, std::span<const Body> bodies, const Listener& listener,
                       const SoundParams& p, SoundMode mode, const GunClocks& clocks,
                       int wind_volume);
    // No flight under the screen (the title, the hangar, the save slots): clear hearing, no
    // ringing.
    void stop(Audio* audio);

  private:
    bool board_ = false;
    WoundListen listen_;
    Voice ringing_;
    float sent_ = 0.0f; // its gain
};

} // namespace wof::game
