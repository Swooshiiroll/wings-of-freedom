#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/glide_listen.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "game/audio.hpp"

namespace wof {
struct Rules;
}

namespace wof::game {

// A plane with no engine left (#410, design/sound_blasts.md, Gliding and Falling planes):
// core/glide_listen plans the wind over it and its propeller turning in it; this carries the plan
// out on Audio's voices, from the recipes glide-wind and glide-prop. It reads the world and never
// changes it. Main thread only; with no audio (a tool mode, no device) it does nothing at all.
class GlideSounds {
  public:
    // `pauses`: they hold with the effects as the game pauses. The sound board's play on.
    explicit GlideSounds(bool pauses = true) : pauses_(pauses) {
        actions_.reserve(2 * kGlideSlots);
    }

    // Once a frame while a flight shows, after EngineSounds::update: `bodies` as the view draws
    // them, `tick` your plane's own clock, the Engines and the Wind & Cues volumes (0 to 100: at 0
    // the propeller, or the wind, never starts), and the other planes' engines heard
    // (EngineSounds::others), whose places the falling ones' winds share, and whether one waits for
    // room (EngineSounds::waiting): the engines come back first.
    void update(Audio* audio, std::span<const Body> bodies, const Rules& rules,
                const Listener& listener, const SoundParams& p, SoundMode mode, std::uint32_t tick,
                int engines_volume, int wind_volume, int engines_heard, bool engines_waiting);
    // No flight under the screen (the title, the hangar, the save slots): they stop.
    void stop(Audio* audio);

  private:
    void run(Audio& audio);

    bool pauses_ = true;
    GlideListen listen_;
    std::vector<GlideAction> actions_;
    std::array<Voice, kGlideSlots> voices_{};
};

} // namespace wof::game
