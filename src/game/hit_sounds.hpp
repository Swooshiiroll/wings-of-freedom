#pragma once

#include <array>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/hit_listen.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "game/audio.hpp"

namespace wof {
struct World;
struct Rules;
} // namespace wof

namespace wof::game {

// The hits in flight (#408 build plan D, design/sound_guns.md): core/hit_listen takes each tick's
// hits from the world's events and plans the streams that play them (on you, yours on others,
// others' on others); this carries the plan out on Audio's hit streams. It reads the world and
// never changes it. Main thread only; with no audio (a tool mode, no device) it does nothing at
// all.
class HitSounds {
  public:
    // `pauses`: as GunSounds'.
    explicit HitSounds(bool pauses = true) : pauses_(pauses) { actions_.reserve(4 * kHitStreams); }

    // Once a tick, after the world has stepped and before its events are the next tick's:
    // `you` your plane, `eye` the one the view follows, `clocks` as GunSounds::update's.
    void collect(const Audio* audio, const World& world, const Rules& rules, int you, int eye,
                 const GunClocks& clocks);
    // Once a frame while a flight shows, after GunSounds::update (game/gun_sounds.hpp): `drawn`
    // the planes where the view draws them, the rest as its.
    void update(Audio* audio, std::span<const Body> drawn, const Listener& listener,
                const SoundParams& p, SoundMode mode, const GunClocks& clocks, int guns_volume,
                bool engines_waiting);
    // No flight under the screen (the title, the hangar, the save slots): every hit stops.
    void stop(Audio* audio);

  private:
    void run(Audio& audio);

    bool pauses_ = true;
    HitListen listen_;
    std::vector<HitStreamAction> actions_;
    std::array<Voice, kHitStreams> voices_{}; // by HitStreamAction::stream
};

} // namespace wof::game
