#pragma once

#include <cstdint>
#include <span>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/sound_space.hpp"

namespace wof {

// Your own wounds, as you hear them (#410; design/sound_blasts.md, Wounds). Pure: the front end
// (game/wound_sounds) carries it out.
//
// - The shock, as a wound lands, whatever caused it: everything drops at once to a dull, quiet
//   murmur (wound_hz, wound_loss_db) and clears over some seconds (wound_first_s, wound_second_s),
//   and your ears ring, faint and high, as long.
// - What stays till you're patched up: in ARCADE a low-pass on everything (wound_dull_hz,
//   wound_dull_2_hz); in SIMULATION, where your canopy cuts lower than that already, the cockpit's
//   own cutoffs a little lower for each wound (heard_with).
// - Only from your own cockpit, and only your own plane's: watching a teammate, or your own plane
//   falling (the last wound sends it down), from the camera, your hearing is clear.
//
// It's all worked out from your plane's count of wounds, which a joined game's snapshots carry, on
// your own clock: so it holds while the game does. A wound is heard once, when the count goes up.
// One first seen (joining or taking off wounded, another battle), or whose news comes over half a
// second late, leaves only the dullness; and a lower count (a repair, a new plane) clears it all.

// What it is this frame.
struct WoundHearing {
    Muffle ears;       // on everything of the world (Mixer::set_hearing)
    float ringing = 0; // the ringing's gain, 0 none

    friend constexpr bool operator==(const WoundHearing&, const WoundHearing&) = default;
};

// News later than this (0.5 s) brings no shock.
inline constexpr std::uint32_t kWoundLateTicks = 30;

// How much of the shock is left `share` of the way through it (0 to 1): all of it at first, holding
// a moment, then clearing.
[[nodiscard]] float shock_left(float share) noexcept;

class WoundListen {
  public:
    // This frame: `bodies` and `listener` as the other planners have them (the listener's mode the
    // Sound Mode), and `clocks` as the guns' (GunClocks: your own, and the newest news of you).
    WoundHearing plan(std::span<const Body> bodies, const Listener& listener, const SoundParams& p,
                      const GunClocks& clocks) noexcept;
    // The numbers everything else is heard with: in SIMULATION, wounded, your cockpit's own cutoffs
    // lower; else as they are.
    [[nodiscard]] SoundParams heard_with(const SoundParams& p, HearMode mode) const noexcept;
    // No flight (the title, the hangar): clear hearing, and nothing remembered.
    void reset() noexcept { *this = WoundListen{}; }

    // Your wounds as heard now (0 from the camera), and the shock under way: 0 none, else which
    // wound's (1 the first, 2 a later one).
    [[nodiscard]] int wounds() const noexcept { return known_ ? wounds_ : 0; }
    [[nodiscard]] int shock() const noexcept { return shock_; }

  private:
    bool known_ = false; // `wounds_` is what you had when last heard from your cockpit
    int wounds_ = 0;
    GunClocks clocks_;
    int shock_ = 0;
    std::uint32_t at_ = 0; // when it landed, by your own clock
};

} // namespace wof
