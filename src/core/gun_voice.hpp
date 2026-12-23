#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/engine_model.hpp"
#include "core/gun_model.hpp"

namespace wof {

// The gun voice (#408 build plan B; design/sound_guns.md, Many guns at once: the gun voice): one
// mixer voice for a firing plane, playing its guns from their shot tables (core/gun_model.hpp).
//
// - Up to kMaxGunSlots slots (the plane's GunSpec entries), each a gun type's tables, its mix and
//   its real guns, each gun a barrel on its own clock: barrel 0 at exactly one gun's game rate, the
//   others detuned evenly either side (GunSoundParams::detune, summing to nothing, shuffled by the
//   slot's seed), every shot jittered by the spec's `jitter` of its cycle.
// - The budget (Exact shot counts): each tick the voice is given each slot's new rounds (fire, from
//   GunState::fired's difference, core/gun_listen.hpp). A barrel fires on its clock only while its
//   slot has rounds; one due with none waits up to kGunLateSamples (2 ticks and 5 ms), then stops,
//   its clock reset for the next burst. Rounds for a slot whose barrels have stopped start them
//   again: the first barrel of a burst (the first slot's barrel 0, with no barrel firing) at once
//   (decided 29 and 36), every other barrel up to start_ms late. A barrel that fires late carries
//   its clock on from that shot, so the voice settles a little behind the budget. Rounds left over
//   at the end of a block beyond those the slot's barrels will fire within kGunLateSamples let its
//   earliest barrel fire early. So it fires exactly the simulation's rounds, no phantom shot after
//   a burst, and a single 57 mm round is a single shot.
// - Each shot starts a playhead on one of the type's variants, read to its end, at its slot's gain;
//   past kMaxGunPlayheads the oldest is dropped.
// - The shared body (One voice per firing plane): under the shots, the airframe's two resonances
//   (kGunBody, est.) rung by everything the voice plays, so overlapping tails thicken into one
//   roar; under others' guns (GunSoundParams::air), the air's (kGunAir, est.).
// - The limiter (decided 35; The gun voice's limiter): the voice is driven drive_cdb into a
//   look-ahead peak limiter that holds it under ceiling_cdb, so eight Brownings' roar is raised
//   without clipping while four Hispanos' peaks stay at the ceiling. That's the voice's own level:
//   your guns are turned down after it (own_guns, sim_own_guns).
//
// - Others' guns (build plan C; Distance, Doppler and pan) are heard at a Doppler ratio (heard),
//   each barrel on its own clock however far away (decided 46). At 1, the default, every sample is
//   as it was, so your own guns' never change.
//
// Plain fixed-size data: it allocates nothing and takes no lock, so the audio thread runs it
// (src/game/CLAUDE.md). Integer only, seeded by the plane and the slot, never the clock, and the
// same samples however its rendering is cut into blocks (its decisions fall on a fixed grid of
// kGunBlock samples from its start, and where rounds are given).

// A barrel due with no rounds waits this long (2 ticks and 5 ms) before it stops: client snapshots
// come every 2 ticks.
inline constexpr std::int32_t kGunLateSamples = 2 * kSampleRate / 60 + kSampleRate / 200;
// The limiter's longest look-ahead (5.3 ms).
inline constexpr int kMaxGunLook = 256;
// After its last sound a voice rings this long (its body and limiter) before it's done (0.1 s).
inline constexpr int kGunTailSamples = kSampleRate / 10;

// The shared body's resonances (est., set by ear): the airframe's lowest panel and spar modes, each
// a resonator rung by the voice's sum, at its level (hundredths of a dB) under it.
struct GunBodyMode {
    std::int32_t mhz;
    std::int32_t q; // Q16
    std::int32_t cdb;
};
inline constexpr std::array<GunBodyMode, 2> kGunBody{{
    {85'000, kUnity * 3, -1000},
    {210'000, kUnity * 2, -1400},
}};

// And the air's, under others' guns: broad and low (est., set by ear), a dull boom with no note of
// its own, where the airframe's ring at a pitch.
inline constexpr std::array<GunBodyMode, kGunBody.size()> kGunAir{{
    {120'000, kUnity, -1000},
    {280'000, kUnity * 4 / 5, -1200},
}};

// The Doppler ratio a gun voice takes (Q16): a half to 2 (core/sound_space.hpp, doppler_ratio).
inline constexpr std::int32_t kMinGunPace = kUnity / 2;
inline constexpr std::int32_t kMaxGunPace = 2 * kUnity;
// How far behind the game's clock a barrel's own may fall as a plane flies away (10 ms): with the
// 25 ms it may start late, still inside kGunLateSamples, so no round is ever left over to be fired
// out of its turn.
inline constexpr std::int32_t kGunLagSamples = kSampleRate / 100;

// A look-ahead peak limiter (design/sound_guns.md, The gun voice's limiter), integer, on the audio
// thread. Each sample is driven (drive_cdb) and the gain it needs to stay under the ceiling worked
// out; the gain applied is the least of those over the look-ahead (a window of `look` + 1 samples,
// a running minimum), let back up towards unity over release_ms (one pole, to 1/e), then averaged
// over the look-ahead so it glides down rather than steps; the sound is delayed by the look-ahead,
// so the gain is down before each peak arrives and no sample ever passes the ceiling.
class GunLimiter {
  public:
    // A side's driven sound, look + 1 deep: the limiter's own, and a second side's its caller
    // keeps.
    using Delay = std::array<std::int32_t, kMaxGunLook + 1>;

    // Sets it from the params and clears it.
    void set(const GunSoundParams& p) noexcept;
    // The next sample out for `x` in (the voice's sum before the drive): `look` samples late.
    [[nodiscard]] std::int16_t next(std::int32_t x) noexcept;
    // The same for two sides (a hit stream on you, core/hit_voice.hpp), both under the gain the
    // louder needs, so neither moves the other: `left` becomes its sample out, and the right's is
    // returned. The right's delay is the caller's, cleared as the limiter is set.
    [[nodiscard]] std::int16_t next_pair(std::int32_t& left, std::int32_t right,
                                         Delay& right_delay) noexcept;

    [[nodiscard]] int look() const noexcept { return look_; }
    // The gain on the sample just out (Q24) and the least since set.
    [[nodiscard]] std::int32_t gain_q24() const noexcept { return held_; }
    [[nodiscard]] std::int32_t lowest_q24() const noexcept { return lowest_; }
    // Samples out with their gain under unity (by more than 0.1 dB) since set.
    [[nodiscard]] std::int64_t limited() const noexcept { return limited_; }

  private:
    // The gain on the sample going out, held_, for one coming in `ax` at its loudest (driven).
    void hold(std::int64_t ax) noexcept;
    // `driven` into a side's delay, and that side's sample out at held_.
    [[nodiscard]] std::int16_t pass(std::int64_t driven, Delay& delay) const noexcept;
    void step() noexcept; // a sample on

    std::int64_t drive_ = kUnity; // Q16
    std::int64_t ceiling_ = 0;    // sample units
    int look_ = 1;
    std::int64_t release_ = 0; // Q30: the share of the way back to unity a sample
    std::int64_t n_ = 0;       // samples in
    int in_ = 0;               // where this one goes: in delay_ (n_ round its length),
    int smooth_in_ = 0;        // and in smooth_ (n_ round look_)
    Delay delay_{};            // the driven sound
    // The running minimum: (sample, gain) pairs, their gains rising, the oldest first: at most one
    // for each sample of the window, look + 1 (every need above the last).
    std::array<std::int64_t, kMaxGunLook + 1> min_at_{};
    std::array<std::int32_t, kMaxGunLook + 1> min_gain_{};
    int min_head_ = 0;
    int min_count_ = 0;
    std::int32_t released_ = 1 << 24;                // after the release, Q24
    std::array<std::int32_t, kMaxGunLook> smooth_{}; // its last `look`, for the average
    std::int64_t smooth_sum_ = 0;
    int steady_ = 0; // samples since a need in the window, or the gain, last moved
    std::int32_t held_ = 1 << 24;
    std::int32_t lowest_ = 1 << 24;
    std::int64_t limited_ = 0;
};

// A shot (or a hit, core/hit_voice.hpp) sounding: where it is in its table.
struct ShotHead {
    const std::int16_t* table = nullptr;
    std::int64_t pos_q16 = 0; // into the table at the block's start (below 0: starts in it)
    std::int32_t length = 0;
    std::int32_t gain = kUnity;

    [[nodiscard]] bool over() const noexcept { return (pos_q16 >> 16) >= length; }
};
// Its next `n` samples (at most kGunBlock, but any number at kUnity) added to `acc`, read at `pace`
// (Q16, the Doppler ratio: a straight line between the table's samples; at kUnity, as the table has
// them), and its place moved on.
void add_shot(ShotHead& ph, std::int32_t pace, std::int32_t* acc, int n) noexcept;

// The shared body: two resonances (kGunBody, kGunAir) rung by the voice's sum, under it.
class ShotBody {
  public:
    // Its modes, each `lift_cdb` over its level.
    void set(const std::array<GunBodyMode, kGunBody.size()>& modes,
             std::int32_t lift_cdb = 0) noexcept;
    // What it adds to the voice for `x`, the voice's sum.
    [[nodiscard]] std::int32_t next(std::int32_t x) noexcept {
        std::int64_t body = 0;
        for (std::size_t m = 0; m < modes_.size(); ++m) {
            body += std::int64_t{modes_[m].band(x)} * gain_[m];
        }
        return static_cast<std::int32_t>(body >> 16);
    }

  private:
    std::array<Resonator, kGunBody.size()> modes_{};
    std::array<std::int32_t, kGunBody.size()> gain_{};
};

// What a gun voice did (the sheet's and the tests'): rounds given, shots fired and dropped, and its
// limiter's deepest gain (Q24) and samples limited.
struct GunVoiceStats {
    std::int64_t rounds = 0;
    std::int64_t shots = 0;
    std::int64_t dropped = 0;
    std::int32_t lowest_q24 = 1 << 24;
    std::int64_t limited = 0;
};

class GunVoice {
  public:
    // Arms `slot_count` slots (none firing yet), each seeded by `seeds[slot]`, clearing everything.
    // Allocates nothing: the tables are read where they are, and must stay put and unchanged while
    // it plays.
    void start(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
               const std::array<std::uint32_t, kMaxGunSlots>& seeds,
               const GunSoundParams& p = {}) noexcept;
    // Each slot's new rounds (the budget), from now. Ignored once it has ceased.
    void fire(const std::array<int, kMaxGunSlots>& rounds) noexcept;
    // No more shots: the rounds waiting are dropped and every barrel stops; the shots playing ring
    // out (done).
    void cease() noexcept;
    // How it's heard from outside, from now (others' guns; start sets the default, your own's):
    // `pace`, the Doppler ratio (Q16, kMinGunPace to kMaxGunPace): its shots play that much faster
    // or slower, a straight line between their samples, and its barrels' clocks run at it as far as
    // the count lets them: never ahead of the game's (a shot can't come before its round, and a
    // barrel left waiting for one fires on the tick with every other), nor more than
    // kGunLagSamples behind.
    void heard(std::int32_t pace) noexcept;
    // The next `count` samples into `out`.
    void render(std::int16_t* out, int count) noexcept;

    [[nodiscard]] std::int32_t pace() const noexcept { return pace_; }

    [[nodiscard]] std::int64_t position() const noexcept { return now_; }
    [[nodiscard]] GunVoiceStats stats() const noexcept;
    [[nodiscard]] int playing() const noexcept { return head_count_; }
    // A slot's rounds not fired yet.
    [[nodiscard]] int budget(int slot) const noexcept;
    // No barrel firing, no round waiting and no shot sounding.
    [[nodiscard]] bool idle() const noexcept;
    // Ceased, every shot rung out and its body and limiter quiet: the mixer can let it go.
    [[nodiscard]] bool done() const noexcept {
        return ceased_ && head_count_ == 0 && quiet_ >= kGunTailSamples;
    }
    [[nodiscard]] bool ceased() const noexcept { return ceased_; }
    // The samples the limiter delays everything by.
    [[nodiscard]] int latency() const noexcept { return limiter_.look(); }
    // A slot's gun `gun` (0 to its guns - 1): its rate's detune (Q16; gun 0's is 0), and when its
    // latest burst's first shot landed (samples from the start: its table's start plus its lead;
    // -1 before it has fired).
    [[nodiscard]] std::int32_t detune(int slot, int gun) const noexcept;
    [[nodiscard]] std::int64_t first_shot(int slot, int gun) const noexcept;

  private:
    struct Barrel {
        std::int64_t period_q16 = 0;  // samples between its shots, Q16
        std::int64_t nominal_q16 = 0; // its clock: the next shot's time before jitter
        std::int64_t lag_q16 = 0;     // and how far behind that Doppler has it (heard)
        std::int64_t due = 0;         // the next shot's table start (jittered; its lead before)
        std::int64_t first = -1;
        std::int32_t detune = 0;
        std::int32_t jitter = 0; // Q16 of its cycle
        std::uint8_t slot = 0;
        std::uint8_t gun = 0;
        bool running = false;
        bool fresh = false; // its burst's first shot is next
    };

    void restart(int slot) noexcept;
    void shoot(Barrel& b, std::int64_t at, std::int64_t block_start) noexcept;
    void settle_block() noexcept; // at a block's end: stop late barrels, fire early ones
    std::int32_t next_random(int slot) noexcept; // 0..65535, a slot's own stream

    std::array<GunSlotPlay, kMaxGunSlots> slots_{};
    int slot_count_ = 0;
    std::array<std::uint32_t, kMaxGunSlots> rng_{};
    std::array<std::int32_t, kMaxGunSlots> budget_{};
    std::array<Barrel, kMaxGunSlots * kMaxGunsPerSlot> barrels_{};
    int barrel_count_ = 0;
    std::int64_t delay_most_ = 0;
    std::array<ShotHead, kMaxGunPlayheads> heads_{}; // oldest first
    int head_count_ = 0;
    std::array<std::int32_t, kGunBlock> acc_{};
    std::int32_t pace_ = kUnity;
    bool body_ = true;
    ShotBody shared_;
    GunLimiter limiter_;
    std::int64_t now_ = 0;
    std::int64_t rounds_ = 0;
    std::int64_t shots_ = 0;
    std::int64_t dropped_ = 0;
    std::int64_t quiet_ = 0; // samples since anything sounded
    bool ceased_ = false;
};

// A slot's random seed (design/sound_guns.md, Barrels out of step): from what fires (the plane's
// body index in the game, gun_seed(int); a name on the sheet) and the slot, never the clock.
[[nodiscard]] std::uint32_t gun_seed(std::string_view who, int slot) noexcept;
[[nodiscard]] std::uint32_t gun_seed(int body, int slot) noexcept;

// The rounds a gun entry has fired by tick `tick` (0 the press) with its trigger held, as
// core/weapons.cpp fires them: the first at the press, then one each 60 / rpm s on the tick that
// reaches it, more than one a tick past 3,600 a minute (rpm the entry's, its guns' together).
[[nodiscard]] std::int64_t rounds_by_tick(std::int32_t rpm, std::int64_t tick) noexcept;

// The ticks' length in samples (60 a second).
inline constexpr int kGunTickSamples = kSampleRate / 60;

// A burst as the game plays it: the trigger held `held` samples (every tick from the press, at 0,
// to before `held` fires its slots' rounds, rounds_by_tick at each slot's rpm x guns; a slot with
// no tables none), the voice
// given each tick's new rounds on the tick; then on until every shot has rung out (at most `total`
// samples in all; at least `total` when `pad`). Seeded per slot by gun_seed(who, slot). For the
// sound sheet and the tests, not the audio thread (it allocates the samples). `stats`, when given,
// is set to the voice's.
[[nodiscard]] std::vector<std::int16_t>
render_gun_voice(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
                 std::string_view who, int held, int total, bool pad, const GunSoundParams& p = {},
                 GunVoiceStats* stats = nullptr);

// How long the sheet fires: a gun's burst 1.5 s, a fit's 3 s (so its barrels drift through each
// other: two 2% apart meet every 2.6 s).
inline constexpr int kGunBurstSamples = kSampleRate * 3 / 2;
inline constexpr int kGunFitSamples = kSampleRate * 3;

} // namespace wof
