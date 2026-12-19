#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/sound_recipe.hpp"
#include "core/sound_space.hpp"
#include "core/synth.hpp"

namespace wof {

// The mixer (design/sound.md, How sounds are heard): a fixed pool of voices mixed to 48 kHz
// interleaved stereo 16-bit. Pure: the front end (game/audio) hands it to SDL, whose audio thread
// calls mix(). All its memory is set aside when it's made, so mix() never allocates, and it never
// locks; it isn't thread-safe either, so the front end hands it work on the audio thread's side
// (through a lock-free queue or SDL's stream lock, src/game/CLAUDE.md).
//
// A voice plays a rendered one-shot (samples in a bank owned elsewhere, which must outlive it and
// not change) or a continuous recipe synthesized as it plays (core/synth.hpp). Each voice has a
// gain, a pan, a pitch ratio (a one-shot is resampled; a continuous voice changes its synth's
// pitch) and a muffling low-pass; a change glides over kRampFrames, so it never clicks.
//
// Two buses, effects and music, each with its volume; then the master volume, the mute, and the
// background fade (the game in the background: all sound fades out over kFadeFrames, and back).
// Past full scale the output is held there, never wrapped.

enum class Bus : std::uint8_t { Effects, Music };
enum class Volume : std::uint8_t { Master, Effects, Music };

// A voice's gain changes, pan changes and stops glide over this many frames (about 5 ms).
inline constexpr int kRampFrames = 256;
// The background fade: 0.1 s.
inline constexpr int kFadeFrames = kSampleRate / 10;
// mix() works through its frames this many at a time.
inline constexpr int kMixChunk = 256;
// The most voices a mixer can have.
inline constexpr int kMaxVoiceCap = 256;

// How a voice is heard; the front end works these out with core/sound_space.hpp.
struct VoiceParams {
    float gain = 1.0f;         // 0 to 2
    float pan = 0.0f;          // -1 left to 1 right
    float pitch = 1.0f;        // the pitch ratio (Doppler, the throttle): an eighth to 8
    float muffle_hz = kOpenHz; // the muffling low-pass's cutoff: kOpenHz and above, none

    friend constexpr bool operator==(const VoiceParams&, const VoiceParams&) = default;
};

// A voice that was started. It stays valid until the voice ends or is dropped; after that the
// mixer ignores it.
struct VoiceId {
    std::uint32_t slot = 0;
    std::uint32_t serial = 0; // 0: no voice (it wasn't started)

    [[nodiscard]] constexpr bool valid() const noexcept { return serial != 0; }
    friend constexpr bool operator==(const VoiceId&, const VoiceId&) = default;
};

class Mixer {
  public:
    // A pool of `voice_cap` voices (SoundParams::voice_cap, 1 to kMaxVoiceCap).
    explicit Mixer(int voice_cap);

    [[nodiscard]] int capacity() const noexcept { return static_cast<int>(slots_.size()); }
    // Voices playing (or fading out) now.
    [[nodiscard]] int active() const noexcept;

    // Starts a one-shot: `length` samples at `samples`. With every voice busy, the quietest goes
    // first (its gain times its bus's volume; the oldest of equals); if the new voice would be the
    // quietest, it isn't started (its id isn't valid).
    VoiceId play(const std::int16_t* samples, int length, Bus bus,
                 const VoiceParams& params) noexcept;
    // Starts a continuous recipe (a loop: an engine, the wind), played until it's stopped. The
    // recipe is copied; `seed` varies its noise.
    VoiceId play_continuous(const Recipe& recipe, Bus bus, const VoiceParams& params,
                            std::uint32_t seed = 0) noexcept;

    // Changes how a voice is heard; it glides there.
    void set(VoiceId id, const VoiceParams& params) noexcept;
    // Stops a voice: a one-shot fades out over kRampFrames; a continuous voice is let go and
    // falls silent over its recipe's releases.
    void stop(VoiceId id) noexcept;
    // Whether a voice is still playing (fading out counts).
    [[nodiscard]] bool playing(VoiceId id) const noexcept;

    // A volume, 0 to 100 (Settings keep them in steps of 10): the share of full loudness. A change
    // glides over kRampFrames.
    void set_volume(Volume which, int percent) noexcept;
    [[nodiscard]] int volume(Volume which) const noexcept;
    // Mute silences everything (gliding), and keeps the volumes.
    void set_muted(bool muted) noexcept;
    [[nodiscard]] bool muted() const noexcept { return muted_; }
    // The game in the background: everything fades out over kFadeFrames, and back in after.
    void set_background(bool background) noexcept;

    // The next `frames` frames into `out`, left and right in turn (2 x frames samples).
    void mix(std::int16_t* out, int frames) noexcept;

  private:
    // A value (Q16, not negative) gliding to a target in a straight line over kRampFrames, frame
    // by frame. It's kept kRampFrames times finer, so its steps are even all the way.
    struct Ramp {
        std::int64_t fine = 0; // the value times kRampFrames
        std::int32_t target = 0;
        std::int64_t step = 0;
        int left = 0;

        void jump(std::int32_t v) noexcept;
        void to(std::int32_t v) noexcept;
        std::int32_t next() noexcept;
        [[nodiscard]] std::int32_t value() const noexcept;
        [[nodiscard]] bool still() const noexcept { return left == 0; }
    };

    struct Slot {
        bool active = false;
        bool continuous = false;
        bool stopping = false;
        bool muffled = false;
        bool settle = false; // the muffle was just switched on: start it from the next sample
        Bus bus = Bus::Effects;
        std::uint32_t serial = 0;
        const std::int16_t* samples = nullptr;
        std::int32_t length = 0;
        std::uint64_t pos = 0;      // where in a one-shot, in samples (Q16)
        std::uint32_t pitch = 0;    // a one-shot's step a frame (Q16)
        std::int32_t gain = kUnity; // the gain set (Q16), for the drop order
        Ramp left;                  // gain times pan, each side (Q16)
        Ramp right;
        Svf muffle;
        ContinuousVoice synth;
    };

    VoiceId start_slot(Bus bus, bool continuous, const VoiceParams& params) noexcept;
    void apply(Slot& s, const VoiceParams& params, bool glide) noexcept;
    [[nodiscard]] Slot* find(VoiceId id) noexcept;
    [[nodiscard]] const Slot* find(VoiceId id) const noexcept;
    [[nodiscard]] std::int64_t audibility(const Slot& s) const noexcept;
    void mix_voice(Slot& s, int frames) noexcept;

    std::vector<Slot> slots_;
    std::vector<std::int16_t> synth_buf_; // kMixChunk
    std::vector<std::int32_t> acc_;       // kMixChunk frames x 2 sides x 2 buses
    std::uint32_t next_serial_ = 0;
    std::array<int, 3> percent_{100, 100, 100}; // master, effects, music
    std::array<Ramp, 3> volume_{};
    bool muted_ = false;
    bool background_ = false;
    int fade_ = kFadeFrames; // kFadeFrames: fully heard; 0: silent in the background
};

} // namespace wof
