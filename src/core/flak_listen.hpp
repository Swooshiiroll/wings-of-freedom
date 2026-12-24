#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/sound_space.hpp"

namespace wof {

struct World; // core/world.hpp

// The light flak guns' fire (#409 step 3; design/sound_blasts.md, Flak): machine guns and cannon on
// the ground, each heard from where it stands on a gun voice of its own (core/gun_voice.hpp), as
// another plane's guns are (core/gun_listen.hpp, OtherGuns). Pure: the front end
// (game/blast_sounds) carries the plan out. It reads the world and never changes it.
//
// - The rounds, once a tick (collect). In a game on this PC, and a host's, each gun's shots as it
//   fires them (FlakGun::since_fired_s), exactly. In a joined game they're counted from the rounds
//   the host's snapshots bring, each with whose it is and the tick it was fired (Round::owner,
//   born), as the other planes' are (RoundCounts): exact in number but for one whose two snapshots
//   were both lost, or that hit something within about two ticks; and at most a snapshot late (2
//   ticks, 33 ms), which the gun voice's own clock evens out.
// - How loud: flak_guns of your guns' loudness in ARCADE, in either Sound Mode (#463), then by
//   distance and height, pan and Doppler, dulled by the air and your cockpit (outside_shots_heard).
//   Never late, in either mode.
// - Which: the nearest flak_voices guns firing, one heard keeping its place against one as near
//   (kKeepHeard). A voice starts on a gun's first rounds and stops kGunStopTicks after its last, or
//   once it's out of range, out-ranked or another gun (the machine guns' places take cannon). One
//   the mixer drops comes back with its next rounds once there's room, after any engine waiting.
// They play at the Explosions volume, as all flak does; with that at 0 none starts.

// The most light guns heard at once (SoundParams::flak_voices is kept within it).
inline constexpr int kMaxFlakGuns = 8;
static_assert(kGunVoicesHeard + kMaxFlakGuns < kGunVoices,
              "the mixer has a gun voice for every plane's guns and every flak gun heard");

// A gun at (x, y) on the ground, as heard from `ear`.
[[nodiscard]] VoiceParams flak_gun_heard(float x, float y, const Ear& ear, const Listener& listener,
                                         const SoundParams& p) noexcept;

class FlakGuns {
  public:
    struct Voice {
        bool on = false;
        int gun = -1;
        GunFit fit;
        VoiceParams sent;
        std::uint32_t last = 0; // its last rounds, by the ticks collected
        bool cut = false;       // gone (dropped): silent, waiting for room
        bool back = false;      // it has come back from that, last at `back_at`
        std::uint32_t back_at = 0;
    };

    // This tick's shots: `world` just stepped, or as a joined game shows it. Once a tick, after the
    // step, and not while the battle is held.
    void collect(const World& world, const GunClocks& clocks);
    // This frame's changes, appended to `out` (GunVoiceAction: `voice` 0 to kMaxFlakGuns - 1,
    // `body` the gun): `drawn` the planes where the view draws them, `world` its guns, whether they
    // may start (`allowed`), the mixer's free voices, and whether an engine waits for one.
    void plan(std::span<const Body> drawn, const World& world, const GunClocks& clocks,
              const Listener& listener, const SoundParams& p, bool allowed, int room,
              bool engines_waiting, std::vector<GunVoiceAction>& out);
    // No flight (the title, the hangar): every voice stops, and the shots are counted afresh.
    void stop_all(std::vector<GunVoiceAction>& out);
    // A Start the front end couldn't carry out, and a voice the mixer refused or dropped.
    void forget(int voice) noexcept;
    void dropped(int voice) noexcept;

    [[nodiscard]] std::span<const Voice> voices() const noexcept { return voices_; }
    [[nodiscard]] int playing() const noexcept;

  private:
    void see(const GunClocks& clocks) noexcept;
    void stop(std::size_t voice, std::vector<GunVoiceAction>& out);

    std::array<Voice, kMaxFlakGuns> voices_{};
    std::vector<int> rounds_; // each gun's since the last plan
    GunClocks clocks_;
    bool started_ = false;        // `clocks_` is a count's
    bool afresh_ = false;         // a new battle: every voice stops at the next plan
    bool collecting_ = false;     // `collected_` and `through_` are a count's
    std::uint32_t collected_ = 0; // the clock shown at the last tick collected
    std::uint32_t through_ = 0;   // rounds fired before this tick are counted (a joined game's)
    std::uint32_t now_ = 0;       // ticks collected
    bool came_back_ = false;      // one came back, last at `back_at_` (one a tick)
    std::uint32_t back_at_ = 0;
    std::vector<HeardRank> ranked_;
    std::vector<int> heard_;
};

} // namespace wof
