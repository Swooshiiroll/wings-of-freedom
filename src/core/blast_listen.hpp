#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/blast_model.hpp"
#include "core/body.hpp"
#include "core/crash_model.hpp"
#include "core/crash_sound.hpp"
#include "core/engine_listen.hpp"
#include "core/flak_model.hpp"
#include "core/gun_listen.hpp"
#include "core/mixer.hpp"
#include "core/sound_space.hpp"
#include "core/weapons.hpp"

namespace wof {

struct World; // core/world.hpp

// The bombs, the crashes and the heavy flak in flight (#409; design/sound_blasts.md, Bombs, Crashes
// and Flak): which blasts and crashes are heard, how loud and how late, and the rush of the bombs
// still falling. Pure: the front end (game/blast_sounds) carries the plan out on Audio's voices. It
// reads the world and its events, and never changes them.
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
//   takes the place of the one with the least left in it (still_loud), if it's louder than that.
// Crashes (step 2) go the same way, among the same voices: a plane reaching the ground, as its
// crash site appears (core/wreck_site.hpp, hit_the_ground), and two colliding in the air (the
// Collision event), each by its weight, its stuff and how it came in (core/crash_sound.hpp).
// - Yours (decided 9): your own crash, and a collision of yours, are heard at one level, at once,
//   wherever the view goes. Your crash has a place of its own among the sound.blast_voices, is
//   never dropped (PlayOptions::keep) and rings out over the death screen (PlayOptions::rings).
// Heavy flak (step 3) goes the same way too, among the same voices:
// - A shell's burst (the FlakBurst event), by whose gun fired it (core/flak_model.hpp) and where in
//   the air it is, late in SIMULATION as a blast is.
// - Its gun's fire, as it fires (FlakGun::since_fired_s, which a joined game has from the host's
//   news of the flashes): a thud from the ground, only low and near (flak_near). A gun's sound, so
//   it's never late.
// The light guns' fire is core/flak_listen.hpp's.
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
inline constexpr int kOwnCrashSlot = kMaxBlastVoices + kMaxRushVoices; // your crash's own
inline constexpr int kBlastSlots = kOwnCrashSlot + 1;
// The most blasts and crashes on their way to you at once; past it the oldest waits no longer (it's
// let go).
inline constexpr std::size_t kMaxLateBlasts = 256;
// How long your own plane's path is kept in a joined game (about a second), to know a collision of
// yours by (core/crash_sound.hpp, OwnPath): the events are shown up to 12 ticks behind the host's
// news (ClientSync::kBehindTicks, twice), so it covers news 0.8 s there and back.
inline constexpr std::size_t kOwnPathTicks = 64;

// What the air does to a blast that far away (heard_distance): a low-pass, blast_far_hz at
// falloff_u, an octave lower for each doubling of the distance, open close by. The crack goes
// first, so a far blast only thuds (est., from the air's absorption, which rises as the square of
// the pitch).
[[nodiscard]] Muffle blast_air(float distance_u, const SoundParams& p) noexcept;

// How a blast at (x, y) on the ground is heard from `ear`: `play` its size's.
[[nodiscard]] VoiceParams blast_heard(float x, float y, const BlastPlay& play, const Ear& ear,
                                      const Listener& listener, const SoundParams& p) noexcept;
// And another plane's crash, or two others' collision, at (x, y) and `z` u of height, at `share` of
// full loudness (sound.crashes or collisions).
[[nodiscard]] VoiceParams crash_heard(float x, float y, float z, float share, const Ear& ear,
                                      const Listener& listener, const SoundParams& p) noexcept;
// A heavy flak shell's burst at (x, y), `z` u of height up: `play` its table's pitch and gain, a
// little its own.
[[nodiscard]] VoiceParams burst_heard(float x, float y, float z, const BlastPlay& play,
                                      const Ear& ear, const Listener& listener,
                                      const SoundParams& p) noexcept;
// A heavy gun's fire at (x, y) on the ground; and its share, on top of the distance's, that far
// away (heard_distance): all of it to half of flak_near_u, evenly down to none there.
[[nodiscard]] float flak_near(float distance_u, const SoundParams& p) noexcept;
[[nodiscard]] VoiceParams flak_fire_heard(float x, float y, const BlastPlay& play, const Ear& ear,
                                          const Listener& listener, const SoundParams& p) noexcept;
// Whether a sound has reached `ear`, `age_ticks` after it was made at (x, y), `z` u of height up.
[[nodiscard]] bool blast_arrived(float x, float y, std::uint32_t age_ticks, const Ear& ear,
                                 const SoundParams& p, float z = 0.0f) noexcept;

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
        Crash, // a crash in `slot`: `plan`, heard as `params`; yours, if it's kOwnCrashSlot
        Burst, // a flak shell's burst in `slot`: shell `size`, variant `variant`, as `params`
        Fire,  // a heavy flak gun's own fire, the same way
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
    CrashPlan plan;
    // How loud one really is, for the mixer's drop order (PlayOptions::level), its times in frames.
    float level = 1.0f;
    std::int32_t full = 0;
    std::int32_t length = 0;
};

class BlastListen {
  public:
    // What a tick is taken by: which body is yours, the 100 lb bomb's blast
    // (WeaponParams::blast_radius_u), and the crash angles the three looks split at
    // (look.wreck_steep_deg, look.wreck_shallow_deg).
    struct Tick {
        int you = -1;
        float radius_100lb_u = 20.0f;
        float steep_deg = 50.0f;
        float shallow_deg = 20.0f;
        CollisionReach reach; // how near two planes collide
    };
    // This tick's blasts, crashes and heavy flak: `world` just stepped (or as a joined game shows
    // it), `before` its bodies as they were before that, `clocks` its ticks. Call it once a tick,
    // after the step, and not while the battle is held.
    void collect(const World& world, std::span<const Body> before, const GunClocks& clocks,
                 const Tick& tick);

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
    // `clocks` as collect's: a new battle that hasn't ticked yet stops the last one's sounds too.
    void plan(std::span<const Body> drawn, std::span<const Bomb> bombs, const GunClocks& clocks,
              const Listener& listener, const SoundParams& p, const Fall& fall, bool allowed,
              int room, bool engines_waiting, std::vector<BlastAction>& out);
    // No flight (the title, the hangar): every voice stops, and the blasts on their way go.
    void stop_all(std::vector<BlastAction>& out);
    // The voice is gone (the mixer's notice: refused or dropped).
    void dropped(int slot) noexcept;

    // Blasts still on their way to you (the tests').
    [[nodiscard]] int waiting() const noexcept { return static_cast<int>(late_.size()); }
    [[nodiscard]] int blasts_playing() const noexcept;
    [[nodiscard]] int rushes_playing() const noexcept;
    [[nodiscard]] bool own_crash_playing() const noexcept { return own_.on; }

  private:
    enum class What : std::uint8_t { Bomb, Crash, Burst, Fire }; // (a collision is a Crash)
    // A blast that has burst, or a crash, and isn't heard yet.
    struct Late {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        std::int32_t tnt_g = 0; // a blast's
        What kind = What::Bomb;
        int shell = 0;  // a flak shell's, or its gun's (core/flak_model.hpp)
        CrashKind what; // a crash's
        std::uint32_t at = 0;
        bool ruled = false; // `delayed` has been set, by the Sound Mode it burst in
        bool delayed = false;
    };
    struct BlastVoice {
        bool on = false;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        BlastPlay play; // but for a crash; a flak shell's its `size`
        What kind = What::Bomb;
        bool yours = false;     // heard at one level wherever you are
        bool collision = false; // its loudness is the collisions', not the crashes'
        float level = 1.0f;     // its table's own loudness (blast_level), which `sent` doesn't say
        std::uint32_t from = 0;
        std::uint32_t full = 0;   // ticks it stays as loud (still_loud)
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
    // The clocks as they are now: started again, or another game's, everything is afresh.
    void see(const GunClocks& clocks) noexcept;
    void stop_blast(int i, std::vector<BlastAction>& out);
    void stop_rush(int i, std::vector<BlastAction>& out);
    // False if every voice is louder.
    bool start_blast(const Late& b, const BlastPlay& play, float level, const VoiceParams& heard,
                     int cap, std::vector<BlastAction>& out);
    bool start_crash(const Late& b, const VoiceParams& heard, int cap, const SoundParams& p,
                     float shallow_deg, std::vector<BlastAction>& out);
    bool start_flak(const Late& b, const BlastPlay& play, float level, const VoiceParams& heard,
                    int cap, std::vector<BlastAction>& out);
    // How the next burst, or a gun's fire, plays: its table read a little faster or slower and a
    // little louder or softer, so no two running are the same.
    [[nodiscard]] BlastPlay flak_play(const Late& b) const noexcept;
    // A voice for one as loud as `loud`: a free one, while fewer than `most` of the first `cap`
    // play, else the one with the least left in it if this is louder (or `anyway`), stopped; -1 if
    // there's none.
    int take_voice(float loud, int cap, int most, bool anyway, std::vector<BlastAction>& out);
    [[nodiscard]] static VoiceParams heard_now(const BlastVoice& v, const Ear& ear,
                                               const Listener& listener,
                                               const SoundParams& p) noexcept;
    // How much of its loudness is left by now (1 as it starts).
    [[nodiscard]] float left_of(const BlastVoice& v) const noexcept;
    void plan_rushes(std::span<const Bomb> bombs, const Ear& ear, const Listener& listener,
                     const SoundParams& p, const Fall& fall, bool allowed, int room,
                     bool engines_waiting, std::vector<BlastAction>& out);

    std::vector<Late> late_;
    std::array<BlastVoice, kMaxBlastVoices> blasts_{};
    BlastVoice own_; // your crash (kOwnCrashSlot)
    std::array<RushVoice, kMaxRushVoices> rushes_{};
    std::uint32_t now_ = 0; // ticks collected
    GunClocks clocks_;
    bool started_ = false;
    bool afresh_ = false; // a new battle: every voice stops at the next plan
    int last_variant_ = -1;
    bool came_back_ = false; // a rush has, last at `back_at_`
    std::uint32_t back_at_ = 0;
    std::uint32_t heard_ = 0;  // blasts so far, for the variants
    int crashes_ = 0;          // and crashes
    std::uint32_t bursts_ = 0; // and flak bursts, and guns' fire
    std::uint32_t fires_ = 0;
    // Your own plane's path in a joined game, by `now_` round its length.
    struct Flown {
        bool on = false;
        std::uint32_t at = 0;
        PathSpot spot;
    };
    std::array<Flown, kOwnPathTicks> path_{};
    std::uint32_t collected_ = 0; // the clock shown at the last tick collected
    bool collecting_ = false;     // `collected_` is a count's
    float shallow_deg_ = 20.0f;
    std::vector<HeardRank> ranked_;
    std::vector<int> chosen_;
};

} // namespace wof
