#pragma once

#include <array>
#include <span>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/body.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "game/audio.hpp"

namespace wof {
struct World;
struct Rules;
struct LookParams;
} // namespace wof

namespace wof::game {

// The bombs and crashes in flight (#409, design/sound_blasts.md): core/blast_listen takes each
// tick's blasts and crashes from the world and plans the voices that play them, and the rush of the
// bombs still falling; this carries the plan out on Audio's voices, the rush from the recipe
// bomb-rush. It reads the world and never changes it. Main thread only; with no audio (a tool mode,
// no device) it does nothing at all.
class BlastSounds {
  public:
    // `pauses`: they're a world's sounds, holding with the effects as the game pauses. The sound
    // board's play on.
    explicit BlastSounds(bool pauses = true) : pauses_(pauses) {
        actions_.reserve(2 * kBlastSlots);
    }

    // Once a tick, after the world has stepped and before its events are the next tick's, as
    // HitSounds::collect: `before` its bodies as they were before the tick.
    void collect(const Audio* audio, const World& world, std::span<const Body> before,
                 const Rules& rules, const LookParams& look, int you, const GunClocks& clocks);
    // Once a frame while a flight shows, held or not: `drawn` the planes where the view draws them,
    // `world` its falling bombs, the rest as HitSounds::update's.
    void update(Audio* audio, std::span<const Body> drawn, const World& world, const Rules& rules,
                const GunClocks& clocks, const Listener& listener, const SoundParams& p,
                SoundMode mode, int explosions_volume, bool engines_waiting);
    // No flight under the screen (the title, the hangar, the save slots): every one stops, and the
    // blasts still on their way go.
    void stop(Audio* audio);

    // Blasts on their way, and playing (the sound board's).
    [[nodiscard]] int waiting() const noexcept { return listen_.waiting(); }
    [[nodiscard]] int playing() const noexcept { return listen_.blasts_playing(); }
    [[nodiscard]] bool own_crash() const noexcept { return listen_.own_crash_playing(); }

  private:
    void run(Audio& audio);

    bool pauses_ = true;
    BlastListen listen_;
    std::vector<BlastAction> actions_;
    std::array<Voice, kBlastSlots> voices_{}; // by BlastAction::slot
};

} // namespace wof::game
