#pragma once

#include <array>
#include <cstdint>

#include "core/gun_voice.hpp"
#include "core/hit_model.hpp"

namespace wof {

// A hit stream (#408 build plan D; design/sound_guns.md, Many hits: hit streams): one mixer voice
// for a struck plane, playing each hit that lands on it from the bank's tables (core/hit_model.hpp)
// through the gun voice's own machinery: its playheads (core/gun_voice.hpp, ShotHead), a body rung
// under them and its limiter, so fifty hits a second thicken instead of clipping.
//
// - Each hit (HitShot) names its table and how loud and how far to a side it is, and lands `delay`
//   samples on, but at least `gap` after the last: a tick's hits are spread across the tick by the
//   one who sends them (core/hit_listen.hpp), and stay so when two ticks' come together.
// - Up to kMaxHitHeads sound at once. One more takes the oldest's place, which fades away over 3 ms
//   (kHitFadeSamples) rather than stopping short.
// - The body: under hits on you in SIMULATION your airframe's, as your guns have but
//   kHitBodyLiftCdb louder (the thud); under hits on others the air's; under hits on you in ARCADE
//   none.
// - The two sides (`wide`): hits on you come from the side of the part they struck, so that stream
//   has a left and a right, under one limiter. Every other stream is one sound, which the mixer
//   pans.
//
// - Doppler (heard) reads the whole stream faster or slower, a straight line between its samples:
//   its hits are summed first, as they are in their tables, two samples ahead of what's read, so a
//   dozen of them cost one's worth of it.
//
// Plain fixed-size data: it allocates nothing and takes no lock, so the audio thread runs it. The
// same samples however its rendering is cut into blocks (its hits land where they're due), and
// integer only. A stream with nothing sounding costs next to nothing.

inline constexpr int kMaxHitHeads = 12;
// A stolen hit's fade (3 ms).
inline constexpr int kHitFadeSamples = kSampleRate * 3 / 1000;
// The loudest a hit is played, before its side's pan (Q16).
inline constexpr std::int32_t kMaxHitGain = 2 * kUnity;
// Hits still to land at once, a stream; one more is let go.
inline constexpr int kMaxHitsWaiting = 48;
// A hit never waits for the ones before it (`gap`) longer than this past its time (2 ticks).
inline constexpr std::int32_t kMaxHitLate = 2 * kGunTickSamples;
// How much louder the airframe rings to a hit on it than to its own guns (hundredths of a dB).
inline constexpr std::int32_t kHitBodyLiftCdb = 1400;

enum class HitBody : std::uint8_t { None, Airframe, Air };

// One hit for a stream.
struct HitShot {
    std::uint8_t calibre = 0; // Calibre
    std::uint8_t surface = 0; // HitSurface
    std::uint8_t variant = 0;
    std::int32_t gain = kUnity; // Q16, up to kMaxHitGain
    std::int32_t pan = 0;       // -kUnity (left) to kUnity (right): a wide stream's only
    std::int32_t delay = 0;     // samples from now
    std::int32_t gap = 0;       // and at least this many after the stream's last

    friend constexpr bool operator==(const HitShot&, const HitShot&) = default;
};

// What a stream did (the sheet's and the tests').
struct HitVoiceStats {
    std::int64_t hits = 0;    // given
    std::int64_t landed = 0;  // begun
    std::int64_t cut = 0;     // faded for a newer one
    std::int64_t dropped = 0; // never heard: no room to wait
    std::int32_t lowest_q24 = 1 << 24;
};

class HitVoice {
  public:
    // Ready, with nothing sounding: `tables` stay put and unchanged while it plays, the limiter's
    // numbers are the guns' (`p`).
    void start(const HitTables* tables, const GunSoundParams& p, HitBody body, bool wide) noexcept;
    // A hit; ignored once it has ceased, or for a table there isn't.
    void hit(const HitShot& h) noexcept;
    // No more hits: those still to land are let go, those sounding ring out.
    void cease() noexcept;
    // Its Doppler ratio (Q16), as a gun voice's.
    void heard(std::int32_t pace) noexcept;
    // The next `count` samples into `left`, and a wide stream's right side into `right` (which any
    // other leaves alone).
    void render(std::int16_t* left, std::int16_t* right, int count) noexcept;

    [[nodiscard]] bool wide() const noexcept { return wide_; }
    [[nodiscard]] bool ceased() const noexcept { return ceased_; }
    // Ceased, every hit rung out and its body and limiter quiet: the mixer can let it go.
    [[nodiscard]] bool done() const noexcept {
        return ceased_ && head_count_ == 0 && quiet_ >= kGunTailSamples;
    }
    // Hits sounding (those fading away too), and those still to land.
    [[nodiscard]] int playing() const noexcept { return head_count_; }
    [[nodiscard]] int waiting() const noexcept { return wait_count_; }
    [[nodiscard]] std::int32_t pace() const noexcept { return pace_; }
    [[nodiscard]] HitVoiceStats stats() const noexcept;
    [[nodiscard]] int latency() const noexcept { return limiter_.look(); }

  private:
    // Room for those fading away beside those that aren't: a hit each quarter of a millisecond.
    static constexpr int kHeads = 2 * kMaxHitHeads;
    // A hit sounding. Its times are in the stream's own samples (src_), which its Doppler reads.
    struct Head {
        ShotHead shot;
        std::int64_t from = 0;      // where it began
        std::int32_t left = kUnity; // its sides' gains
        std::int32_t right = kUnity;
        std::int64_t gone = kNever; // when it has faded away, if it's fading
    };
    static constexpr std::int64_t kNever = INT64_MAX;
    struct Waiting {
        HitShot hit;
        std::int64_t at = 0;
    };

    void land(const Waiting& w) noexcept;
    void add_heads(int have, int n) noexcept; // the hits' next `n` samples, after `have` ahead
    void clear_tail() noexcept;               // the body and limiter, as they start

    const HitTables* tables_ = nullptr;
    bool wide_ = false;
    bool ceased_ = false;
    HitBody body_ = HitBody::None;
    std::array<Waiting, kMaxHitsWaiting> wait_{}; // the first due first
    int wait_count_ = 0;
    std::array<Head, kHeads> heads_{}; // oldest first
    int head_count_ = 0;
    std::int64_t now_ = 0;
    std::int64_t last_ = -kSampleRate; // when the last hit lands
    std::int32_t pace_ = kUnity;
    // The stream's own samples read next: ahead[0] is its src_-th, the read point frac_ past it
    // (Q16), kAhead of them kept from block to block.
    static constexpr int kAhead = 2;
    static constexpr int kMostAhead = 2 * kGunBlock + kAhead + 2;
    std::int64_t src_ = 0;
    std::uint32_t frac_ = 0;
    std::array<std::int32_t, kMostAhead> left_{};
    std::array<std::int32_t, kMostAhead> right_{};
    std::array<std::int32_t, kMostAhead> one_{};
    GunSoundParams gun_;
    ShotBody shared_;
    GunLimiter limiter_;
    GunLimiter::Delay right_delay_{};
    std::int64_t quiet_ = 0; // samples since anything sounded
    std::int64_t hits_ = 0;
    std::int64_t landed_ = 0;
    std::int64_t cut_ = 0;
    std::int64_t dropped_ = 0;
};

} // namespace wof
