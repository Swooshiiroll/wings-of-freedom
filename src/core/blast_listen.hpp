#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/blast_model.hpp"
#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/mixer.hpp"
#include "core/sound_space.hpp"
#include "core/weapons.hpp"

namespace wof {

struct World; // core/world.hpp

// The bombs in flight (#409; design/sound_blasts.md, Bombs): which blasts are heard, how loud and
// how late, and the rush of the bombs still falling. Pure: the front end (game/blast_sounds)
// carries the plan out on Audio's voices. It reads the world and its events, and never changes
// them.
//
// Each tick, collect takes that tick's Blast events, once: a frame can run several ticks, and in a
// joined game they come as the host's events, at the tick shown. Then, once a frame, plan has them
// heard:
// - How loud: sound.blasts, the bomb's own size (core/blast_model.hpp), then by distance and height
//   alone, yours too (decided 5), panned by where the view draws the crater, with the crack taken
//   off by the air (blast_air), and through your cockpit in SIMULATION (Ear::outside).
// - How late (decided 4): in ARCADE at once, with the flash. In SIMULATION once its sound has had
//   time to reach you, at sound.speed_u_s over the heard distance to where you are now: fly away
//   from it and it takes longer, and one whose sound fades out before it catches you is never
//   heard. Its time is the game's: ticks, so a held battle holds a late blast too, and it comes
//   when the battle goes on. A blast keeps the rule it burst under: switch Sound Mode, and the ones
//   on their way still arrive in their own time, not all at once.
// - Which: the loudest sound.blast_voices, by their size as well as how far off they are. One more
//   takes the place of the one with the least left in it, if it's louder than that.
// The bombs still falling, every one, yours too (decided 6), rush through the air: louder and
// higher the faster they fall, lower the heavier, by distance, pan and Doppler, coming in over half
// a second (kRushInS) and stopping as they burst. The nearest sound.whistle_voices. They aren't
// late in either mode.
//
// From the camera (going down, on the death screen, watching a teammate) they're all heard from
// there. A new battle, or leaving for the title or the hangar, stops every one and forgets those on
// their way. With the Explosions volume at 0 none starts, and what's due meanwhile is let go.

// Voices: blasts, then the bombs' rushes (SoundParams::blast_voices and whistle_voices are kept
// within them).
inline constexpr int kMaxBlastVoices = 24;
inline constexpr int kMaxRushVoices = 16;
inline constexpr int kBlastSlots = kMaxBlastVoices + kMaxRushVoices;
// The most blasts on their way to you at once; past it the oldest waits no longer (it's let go).
inline constexpr std::size_t kMaxLateBlasts = 256;

// What the air does to a blast that far away (heard_distance): a low-pass, blast_far_hz at
// falloff_u, an octave lower for each doubling of the distance, open close by. The crack goes
// first, so a far blast only thuds (est., from the air's absorption, which rises as the square of
// the pitch).
[[nodiscard]] Muffle blast_air(float distance_u, const SoundParams& p) noexcept;

// How a blast at (x, y) on the ground is heard from `ear`: `play` its size's.
[[nodiscard]] VoiceParams blast_heard(float x, float y, const BlastPlay& play, const Ear& ear,
                                      const Listener& listener, const SoundParams& p) noexcept;
// Whether a blast's sound has reached `ear`, `age_ticks` after it burst at (x, y).
[[nodiscard]] bool blast_arrived(float x, float y, std::uint32_t age_ticks, const Ear& ear,
                                 const SoundParams& p) noexcept;

// A falling bomb's airspeed as a real one's, u/s across: the game's fall is squeezed as its heights
// are (a u of height is 50 ft, one across 2.3), so its fall counts as what a real bomb would have
// from the same height, up to kBombTopSpeed (about 550 mph, near a heavy bomb's terminal speed).
inline constexpr float kBombTopSpeed = 350.0f;
struct BombAir {
    float speed = 0.0f; // along its path
    float down = 0.0f;  // its fall's part of it
};
[[nodiscard]] BombAir bomb_air(const Bomb& b, float gravity, float u_per_mph) noexcept;

// The rush of a bomb of `weight_lb` at that airspeed: its loudness against one at kRushSpeed, as
// the 5/2 power of the speed, and its pitch against a 500 lb bomb's there, rising with the speed
// and falling with the bomb's size (the wake's pitch is speed over width).
inline constexpr float kRushSpeed = 240.0f; // 375 mph
inline constexpr float kRushInS = 0.5f;
// Each bomb's starts in its own place in the first 2 s of the recipe (assets/sound/bomb-rush.txt),
// so two dropped together aren't one sound twice as loud.
inline constexpr int kRushFrom = 2 * kSampleRate;
[[nodiscard]] float rush_gain(float speed) noexcept;
[[nodiscard]] float rush_pitch(float speed, float weight_lb) noexcept;
// How it's heard from `ear`, all the way in.
[[nodiscard]] VoiceParams rush_heard(const Bomb& b, float weight_lb, float gravity, float u_per_mph,
                                     const Ear& ear, const Listener& listener,
                                     const SoundParams& p) noexcept;

// One change to a voice, for the front end to carry out.
struct BlastAction {
    enum class Kind : std::uint8_t {
        Blast, // a blast in `slot`: size `size`, variant `variant`, heard as `params`
        Rush,  // a falling bomb's rush in `slot`, from sample `from` of it, heard as `params`
        Set,   // `slot`'s voice: `params`
        Stop,  // `slot`'s voice, let go
    };
    Kind kind = Kind::Blast;
    int slot = 0;
    int size = 0;
    int variant = 0;
    int from = 0;
    VoiceParams params;
};

class BlastListen {
  public:
    // This tick's blasts: `world` just stepped (or as a joined game shows it), `clocks` its ticks,
    // `radius_100lb_u` the 100 lb bomb's blast (WeaponParams::blast_radius_u). Call it once a tick,
    // after the step, and not while the battle is held.
    void collect(const World& world, const GunClocks& clocks, float radius_100lb_u);

    // The fall's numbers for the rush.
    struct Fall {
        float gravity = 90.0f;
        float u_per_mph = 0.641f;
        float radius_100lb_u = 20.0f;
    };
    // This frame's changes, appended to `out`: `drawn` the planes where the view draws them,
    // `bombs` the world's falling, whether they may start (`allowed`: the Explosions volume over
    // 0), the mixer's free voices (`room`), and whether an engine waits for one
    // (EngineListen::waiting): a rush the mixer dropped comes back as a plane's guns do
    // (core/gun_listen.hpp), after the engines, the nearest first, one a tick, and none again
    // within kBackAgainTicks of coming back; and in over half a second again, as it's in mid-noise.
    void plan(std::span<const Body> drawn, std::span<const Bomb> bombs, const Listener& listener,
              const SoundParams& p, const Fall& fall, bool allowed, int room, bool engines_waiting,
              std::vector<BlastAction>& out);
    // No flight (the title, the hangar): every voice stops, and the blasts on their way go.
    void stop_all(std::vector<BlastAction>& out);
    // The voice is gone (the mixer's notice: refused or dropped).
    void dropped(int slot) noexcept;

    // Blasts still on their way to you (the tests').
    [[nodiscard]] int waiting() const noexcept { return static_cast<int>(late_.size()); }
    [[nodiscard]] int blasts_playing() const noexcept;
    [[nodiscard]] int rushes_playing() const noexcept;

  private:
    // A blast that has burst and isn't heard yet.
    struct Late {
        float x = 0.0f;
        float y = 0.0f;
        std::int32_t tnt_g = 0;
        std::uint32_t at = 0;
        bool ruled = false; // `delayed` has been set, by the Sound Mode it burst in
        bool delayed = false;
    };
    struct BlastVoice {
        bool on = false;
        float x = 0.0f;
        float y = 0.0f;
        BlastPlay play;
        float level = 1.0f; // its table's own loudness (blast_level), which `sent` doesn't say
        std::uint32_t from = 0;
        std::uint32_t length = 0; // ticks
        VoiceParams sent;
    };
    struct RushVoice {
        bool on = false;
        bool cut = false; // dropped: silent, waiting for room
        int owner = -1;
        std::uint32_t born = 0;
        float radius = 0.0f;
        float x = 0.0f; // where it was last
        float y = 0.0f;
        float z = 0.0f;
        std::uint32_t from = 0; // when it last came in
        bool back = false;      // it has come back, at `back_at`
        std::uint32_t back_at = 0;
        VoiceParams sent;
    };

    void forget_all() noexcept;
    void stop_blast(int i, std::vector<BlastAction>& out);
    void stop_rush(int i, std::vector<BlastAction>& out);
    // False if every voice is louder.
    bool start_blast(const Late& b, const BlastPlay& play, float level, const VoiceParams& heard,
                     int cap, std::vector<BlastAction>& out);
    // How much of a blast's loudness is left by now (1 as it starts).
    [[nodiscard]] float left_of(const BlastVoice& v) const noexcept;
    void plan_rushes(std::span<const Bomb> bombs, const Ear& ear, const Listener& listener,
                     const SoundParams& p, const Fall& fall, bool allowed, int room,
                     bool engines_waiting, std::vector<BlastAction>& out);

    std::vector<Late> late_;
    std::array<BlastVoice, kMaxBlastVoices> blasts_{};
    std::array<RushVoice, kMaxRushVoices> rushes_{};
    std::uint32_t now_ = 0; // ticks collected
    GunClocks clocks_;
    bool started_ = false;
    bool afresh_ = false; // a new battle: every voice stops at the next plan
    int last_variant_ = -1;
    bool came_back_ = false; // a rush has, last at `back_at_`
    std::uint32_t back_at_ = 0;
    std::uint32_t heard_ = 0; // blasts so far, for the variants
    std::vector<HeardRank> ranked_;
    std::vector<int> chosen_;
};

} // namespace wof
