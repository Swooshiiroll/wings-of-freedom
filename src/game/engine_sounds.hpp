#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_revs.hpp"
#include "core/engine_spec.hpp"
#include "core/settings.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_space.hpp"
#include "game/audio.hpp"

namespace wof {
struct Rules;
}

namespace wof::game {

// The engines in flight (#407, design/sound.md, Engines in flight): core/engine_listen plans which
// planes are heard and how; this carries the plan out on Audio's voices, one for each plane heard,
// started, set and stopped as planes come and go, their engines stop and their fits change. It
// reads the world and never changes it. Main thread only; with no audio (a tool mode, no device)
// it does nothing at all.
class EngineSounds {
  public:
    // `pauses`: they hold with the effects as the game pauses. The sound board's play on.
    explicit EngineSounds(bool pauses = true);

    // Once a frame while a flight shows (the battle, the training range, the run's opening, a
    // network game): `bodies` as the view draws them, `listener` your plane and the plane the view
    // follows (core/engine_listen.hpp, ear_of: your cockpit while the view follows your plane
    // flying, not going down, your engine the bed while it runs; else the camera, with no bed),
    // and `mode` Options > Audio's
    // Sound Mode (design/sound.md, Sound Mode: SIMULATION hears the others through your cockpit
    // and your engine loud; a change glides). A family with a good engine spec plays the engine
    // model (#419, build plan C), each plane's engines following their own revs on their clock of
    // `clocks` (core/engine_listen.hpp: in a joined game your plane's own ticks, the others' the
    // tick shown) with the tuning's `revs` (core/engine_revs.hpp); the rest their recipes. One the
    // mixer dropped starts again as soon as there's room (Audio::room; #408).
    void update(Audio* audio, const SoundLibrary& library, std::span<const Body> bodies,
                const Rules& rules, const Listener& listener, const SoundParams& p, SoundMode mode,
                const RevsClocks& clocks, const RevsParams& revs);
    // Whether an engine waits for room: the guns' way back (GunSounds::update) comes after.
    [[nodiscard]] bool waiting() const noexcept { return listen_.waiting(); }
    // Other planes' engines heard: the falling planes' winds take what's left of their places
    // (GlideSounds::update).
    [[nodiscard]] int others() const noexcept { return listen_.others(); }
    // No flight under the screen (the title, the hangar, the save slots): every engine stops.
    void stop(Audio* audio);

  private:
    void read_recipes(const SoundLibrary& library);
    void run(Audio& audio);

    bool pauses_ = true;
    EngineListen listen_;
    std::vector<EngineAction> actions_;
    std::array<Voice, kEngineSlots> voices_{};
    // The engine recipes as last read (their copies, so the plan's pointers stay good until the
    // next change), each family's then engine-default's.
    std::array<Recipe, kEngineFamilies + 1> kept_{};
    EngineRecipes recipes_;
    std::array<std::string, kEngineFamilies + 1> names_;
    // Each family's engine spec as last read (a good one's; a change starts its engines again).
    std::array<EngineSpec, kEngineFamilies> specs_{};
    std::uint64_t library_seen_ = 0;
    bool read_ = false;
    std::array<bool, kEngineFamilies> said_{}; // a family playing engine-default, logged once
};

} // namespace wof::game
