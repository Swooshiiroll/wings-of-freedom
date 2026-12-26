#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/crash_model.hpp"
#include "core/engine_fault.hpp"
#include "core/engine_model.hpp"
#include "core/engine_pops.hpp"
#include "core/gun_voice.hpp"
#include "core/hit_voice.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_space.hpp"
#include "core/synth.hpp"

namespace wof {

// The mixer (design/sound.md, How sounds are heard): fixed pools of voices mixed to 48 kHz
// interleaved stereo 16-bit. Pure: the front end (game/audio) hands it to SDL, whose audio thread
// calls play_out(). All its memory is set aside when it's made, so that never allocates, and never
// locks; it isn't thread-safe either, so the front end hands it work on the audio thread's side
// (through a lock-free queue, core/spsc_ring.hpp, src/game/CLAUDE.md).
//
// A voice plays a rendered one-shot (samples in a bank owned elsewhere, which must outlive it and
// not change) or a continuous recipe synthesized as it plays (core/synth.hpp). Each voice has a
// gain, a pan, a pitch ratio (a one-shot is resampled; a continuous voice changes its synth's
// pitch) and a muffling low-pass. What a change does, so none clicks:
// - the gain and the pan glide over kRampFrames (256 frames, 5.3 ms);
// - the muffle's cutoff glides over kRampFrames too, evenly in octaves. Switched on, it sweeps
//   down from open hearing (kOpenHz) as the filtered sound fades in over the plain one, so the
//   filter's start is never heard. Switched off, it sweeps up to open, then the plain sound fades
//   back in over another kRampFrames (even open, the filter lags it a little), and only then is
//   the filter dropped;
// - a continuous voice's pitch glides over kGlideSamples (480, 10 ms; core/synth.hpp);
// - a one-shot's pitch changes at once: it's resampled, so its wave goes on unbroken, only faster
//   or slower;
// - stopping fades a one-shot out over kRampFrames, and lets a continuous voice go over its
//   recipe's releases (2 ms at least).
//
// A third kind of voice plays a plane's engines on the engine model (#419, build plan C;
// core/engine_model.hpp): one model per engine (a twin's two), from a pool of kEngineModelVoices
// set aside when the mixer is made (an engine's model is 10.8 KB, 2.7 of them its faults, #410; so
// a voice's two and the samples it keeps ahead 23.7 KB, the pool 0.95 MB). Its inputs (each
// engine's rpm, load, overrun, firing, airspeed, high-cut scale and faults: VoiceParams::model) are
// the models', which glide to them; its pitch is a time scale on all it plays (Doppler: it's
// resampled, a straight line between samples, the pitch gliding over kRampFrames), kept within a
// half and 2. It fades in over kModelAttack as it starts, and stopping it fades it out over
// kModelRelease (a dead engine stops firing by its inputs, not by stopping); it's gone at the end
// of that, or sooner once every engine has stopped turning (EngineModel::silent).
//
// An engine on its recipe that pops (its `afterfire` line, #419) has its pops from the same pool
// (core/engine_pops.hpp), added to what its synth plays before its muffle, gain and pan, so
// they're heard as it is: no voice of their own. With the pool all in use an engine on the model
// has its place, and the recipe plays on without its pops.
//
// A fourth plays a plane's guns (#408 build plans B and C; core/gun_voice.hpp): a gun voice from a
// pool of kGunVoices set aside when the mixer is made (10 KB each on MSVC), its slots on a bank's
// shot tables (core/gun_model.hpp), fed each slot's rounds as the game fires them (fire). Its pitch
// is its Doppler ratio, kept within a half and 2, taken at once as a one-shot's (its shots read
// faster or slower, their waves unbroken). Stopping it fires nothing more and lets its shots ring
// out; it's gone once they have (GunVoice::done).
//
// A fifth plays the hits on a plane (#408 build plan D; core/hit_voice.hpp): a hit stream from a
// pool of kHitVoices, on a bank's hit tables, given each hit as it lands (hit). Its pitch and its
// stopping are a gun voice's. The stream of hits on you has two sides, each hit's own pan in them,
// which this voice's pan and muffle then take together.
//
// Two buses, effects and music, each with its own voices (the music's are kept for it: effects
// never take them, owner 2026-12-19) and its volume; then the master volume, the mute, and the
// background fade (the game in the background: all sound fades out over kFadeFrames, and back).
// An effect of a type (PlayOptions::kind, its recipe's `kind`: #407, design/sound.md, Type
// volumes) plays at its type's volume too, on top of the effects': Master x Effects x its type,
// each squared (volume_gain) and gliding as the others do; one of no type, at Effects alone. The
// music has no types. The effects can be paused, holding their place.
//
// The final limiter (#409, design/sound_blasts.md, The mix; FinalLimiter): bombs over guns over an
// engine can pass full scale, and cut flat there they crackle. play_out, what the device is fed,
// turns the whole mix down for that moment instead, and leaves everything under its ceiling sample
// for sample as it was, kFinalLook samples later. mix is the same mix without it, held at full
// scale, never wrapped: the sound sheet's renders and the tests'.
//
// The voice limit (#408, design/sound_guns.md, The voice limit): with every voice of a bus busy, a
// new one takes the quietest by its heard gain, its gain times its type's volume (the volume's
// target, after the square curve: Master and Effects scale every effect alike), so a type at 0 goes
// first. A blast, a crash or a flak burst counts as what's left of it, by its own loudness too
// (PlayOptions::level): its gain alone would keep one that has all but died away over an engine; a
// voice kept (PlayOptions::keep: your engine bed, your guns) never goes, and at most kMaxKept are
// kept, so the cap always leaves room. Each voice ended to make room is told (take_dropped), so the
// front end can let the voice's owner know, and how many of a bus's voices are free (free_voices),
// so it can start one again once there's room.

enum class Bus : std::uint8_t { Effects, Music };
// The volumes: the master, the two buses, then the effects' four types in SoundKind's order.
enum class Volume : std::uint8_t {
    Master,
    Effects,
    Music,
    Engines,
    Guns,
    Explosions,
    WindCues,
};
inline constexpr int kVolumes = 7;

// The type volume an effect of kind `k` follows on top of Effects; SoundKind::None has none (it
// follows Effects alone), and gives Volume::Effects.
[[nodiscard]] constexpr Volume type_volume(SoundKind k) noexcept {
    return k == SoundKind::None
               ? Volume::Effects
               : static_cast<Volume>(static_cast<int>(Volume::Engines) + static_cast<int>(k) -
                                     static_cast<int>(SoundKind::Engines));
}
static_assert(type_volume(SoundKind::WindCues) == Volume::WindCues &&
                  static_cast<int>(Volume::WindCues) + 1 == kVolumes,
              "the type volumes come last, in SoundKind's order");

// A voice's gain, pan and muffle changes, a one-shot's stop, the volumes, the mute and the
// effects' pause glide over this many frames (5.3 ms).
inline constexpr int kRampFrames = 256;
// The background fade: 0.1 s.
inline constexpr int kFadeFrames = kSampleRate / 10;
// mix() works through its frames this many at a time.
inline constexpr int kMixChunk = 256;
// The most voices a bus can have.
inline constexpr int kMaxVoiceCap = 256;
// Engine-model voices at once (#419): core/engine_listen's kEngineSlots (33, every plane heard and
// your own) and room for a few fading out as others start.
inline constexpr int kEngineModelVoices = 40;
// An engine-model voice fades in over this many frames as it starts (0.3 s), and out over
// kModelRelease once it's stopped (0.4 s): the engine recipes' attack and release (start values).
inline constexpr int kModelAttack = kSampleRate * 3 / 10;
inline constexpr int kModelRelease = kSampleRate * 4 / 10;
// The resampled models' samples an engine-model voice keeps ahead: a chunk's at pitch 2, and two.
inline constexpr int kModelAhead = 2 * kMixChunk + 8;
// Gun voices at once (#408; design/sound_guns.md, Memory and load): your own, the nearest firing
// planes' (sound.gun_voices, at most 16), the light flak guns' (sound.flak_voices, at most 8) and
// room for some ringing out.
inline constexpr int kGunVoices = 32;
// Hit streams at once (#408 build plan D): on you, on the planes you're hitting, on others
// (sound.hit_voices, at most 16; core/hit_listen.hpp, kHitStreams) and room for some ringing out.
inline constexpr int kHitVoices = 26;
// Voices kept at once (PlayOptions::keep): your engine bed, your guns, your hit stream and your own
// crash.
inline constexpr int kMaxKept = 4;
// Crashes at once (#409 step 2): as many as blasts and crashes are heard (core/blast_listen.hpp,
// kMaxBlastVoices), yours, and room for some fading out.
inline constexpr int kCrashVoices = 32;

// The final limiter's look-ahead (1 ms, all the lateness it adds), its ceiling (-0.3 dBFS) and how
// slowly it lets go (120 ms to 1/e: several cycles of a big bomb's 45 Hz, so its gain never follows
// the wave).
inline constexpr int kFinalLook = kSampleRate / 1000;
inline constexpr std::int32_t kFinalCeiling = 31'655;
inline constexpr int kFinalReleaseMs = 120;

// A look-ahead peak limiter on the finished stereo mix, both sides under one gain, so nothing moves
// across. While nothing passes the ceiling, and once its gain is back up after something has, a
// sample comes out exactly as it went in, kFinalLook samples later. Integer only, allocates
// nothing.
class FinalLimiter {
  public:
    // The next frame in (any size), and the one out in its place.
    void next(std::int32_t& left, std::int32_t& right) noexcept;

    // The gain on the last frame out (Q24), the least so far, and the frames so far that came out
    // turned down.
    [[nodiscard]] std::int32_t gain_q24() const noexcept { return held_; }
    [[nodiscard]] std::int32_t lowest_q24() const noexcept { return lowest_; }
    [[nodiscard]] std::int64_t limited() const noexcept { return limited_; }

  private:
    static constexpr std::int32_t kOpen = 1 << 24;
    struct Frame {
        std::int32_t left = 0;
        std::int32_t right = 0;
    };
    // The frames on their way out, the gain each needs, and the gains averaged over the look-ahead.
    std::array<Frame, kFinalLook> frames_{};
    std::array<std::int32_t, kFinalLook + 1> needs_ = filled<kFinalLook + 1>();
    std::array<std::int32_t, kFinalLook> gains_ = filled<kFinalLook>();
    std::int64_t gain_sum_ = std::int64_t{kOpen} * kFinalLook;
    std::int32_t released_ = kOpen;
    std::int32_t held_ = kOpen;
    std::int32_t lowest_ = kOpen;
    std::int64_t limited_ = 0;
    int at_ = 0;      // in frames_ and gains_
    int need_at_ = 0; // in needs_
    int open_ = 0;    // frames in a row, up to the whole look-ahead, that needed nothing

    template <std::size_t N> static constexpr std::array<std::int32_t, N> filled() noexcept {
        std::array<std::int32_t, N> a{};
        for (std::int32_t& v : a) {
            v = kOpen;
        }
        return a;
    }
};

// A volume (0 to 100, the Options bar's percent) as the mixer plays it, Q16: loudness-shaped, the
// share squared, so each step of the bar sounds an even step (owner, 2026-12-19): 50 is a quarter
// (-12 dB), 0 silence, 100 full.
[[nodiscard]] constexpr std::int32_t volume_gain(int percent) noexcept {
    const std::int64_t p = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    return static_cast<std::int32_t>(p * p * kUnity / 10000);
}

// How a voice is heard; the front end works these out with core/sound_space.hpp.
struct VoiceParams {
    float gain = 1.0f; // 0 to 2
    // Its balance beside the others (#455, core/balance.hpp), times the gain, 0 to 4 in all. The
    // drop order goes by the gain alone, so balancing a sound never changes which voice makes room.
    float trim = 1.0f;
    float pan = 0.0f;          // -1 left to 1 right
    float pitch = 1.0f;        // the pitch ratio (Doppler, the throttle): an eighth to 8
    float muffle_hz = kOpenHz; // the muffling low-pass's cutoff: kOpenHz and above, none
    // A continuous voice's engine (design/sound.md, Engine lines; ignored by a one-shot): its rpm
    // share (an eighth to 8; core/sound_space.hpp, engine_share), which moves its whines and
    // swells on their own curves and multiplies with `pitch` for the rest; and how it plays for a
    // plane's engine (core/engine_sound.hpp, engine_tune; its number of engines read at the start).
    float rpm = 1.0f;
    EngineTune engine;
    // (An engine's recipe plays them too for its faults alone, #410: each one's `faults`, its
    // crank's `rpm` for its knock, and one stopped for good, rpm 0 with no fault, silent; once it
    // has had a fault. Without one they're ignored.) An engine-model voice's engines (#419,
    // Mixer::play_engine; ignored by every other voice): each one's inputs (core/engine_model.hpp:
    // its rpm and load from its revs, a dive's overrun, whether it fires, its airspeed, the
    // high-cut's scale), the left or only one first.
    std::array<EngineInputs, 2> model{};
    // An engine recipe's pops (#419, its `afterfire` line; ignored by every other voice). A set
    // that changes them alone leaves the recipe's own glides as they are, so it plays on sample for
    // sample.
    PopsHeard pops;

    friend constexpr bool operator==(const VoiceParams&, const VoiceParams&) = default;
};

// How a voice is started.
struct PlayOptions {
    Bus bus = Bus::Effects;
    // Whether pausing the effects holds it (a sound of the world) or it plays on (the sound
    // board's). The music never pauses with the effects.
    bool pauses = true;
    // Its type: an effect plays at its type volume too (None: Effects alone). Ignored on the
    // music bus. The front end gives every sound its recipe's (game/audio).
    SoundKind kind = SoundKind::None;
    std::uint32_t seed = 0; // a continuous voice's noise (two planes with one engine differ)
    // The bank a one-shot's samples belong to (or a gun voice's tables), so the front end can tell
    // when nothing plays from a bank any more (Mixer::uses) and free it.
    const void* owner = nullptr;
    // Never dropped for another voice (#408, The voice limit: your engine bed, your guns, your
    // hit stream; #409, your crash); past kMaxKept kept at once, an effect started kept isn't.
    // Ignored on the music bus.
    bool keep = false;
    // A one-shot starts this many samples in (held within it): several of one long noise at once,
    // each from its own place (#409, the falling bombs' rush).
    std::int32_t from = 0;
    // It rings on over the death screen (EffectsHold::Ending; #409, decided 9: your own crash), and
    // stopped it fades out over kRingStopFrames, not cut off.
    bool rings = false;
    // Inside your own head (#410: a wound's ringing): heard past the hearing (Mixer::set_hearing),
    // in a place of its own outside the voice cap, one at a time (another takes it over). So it's
    // never dropped, and no other voice is for it. One that doesn't pause (the sound board's) has
    // another such place, so the two never take each other's.
    bool ears = false;
    // How loud it really is, for the drop order alone (#409: a blast, a crash, a flak burst), as
    // its gain says only how far off it is: its samples' own loudness against the others'
    // (blast_level), and how it dies away (still_loud), `full` frames as loud as it starts and
    // `length` in all. By default as its gain has it to its end: every other sound's.
    float level = 1.0f;
    std::int32_t full = 0;
    std::int32_t length = 0; // 0: it doesn't die away
};

// How the effects are held (Mixer::hold_effects).
enum class EffectsHold : std::uint8_t {
    None,   // they play
    Paused, // a menu holds the battle: every effect that pauses fades out at once and waits
    Ending, // the death screen: the same, but over a second or so, and one that rings plays on
};
// A ringing voice stopped (0.25 s): leaving the death screen early.
inline constexpr int kRingStopFrames = kSampleRate / 4;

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
    // `voice_cap` voices for the effects (SoundParams::voice_cap) and `music_voices` the music's
    // own (SoundParams::music_voices), each 1 to kMaxVoiceCap.
    Mixer(int voice_cap, int music_voices);

    [[nodiscard]] int capacity(Bus bus) const noexcept;
    // Voices playing (or fading out) now, on both buses.
    [[nodiscard]] int active() const noexcept;
    // A bus's voices not in use: a new one starts there with nothing ended for it (#408, The voice
    // limit, A way back: game/audio's Audio::room).
    [[nodiscard]] int free_voices(Bus bus) const noexcept;

    // Starts a one-shot: `length` samples at `samples`. With every voice of its bus busy, that
    // bus's quietest goes first (its gain; the oldest of equals): music drops only music, effects
    // only effects. If the new voice would be the quietest, it isn't started (its id isn't valid).
    VoiceId play(const std::int16_t* samples, int length, const VoiceParams& params,
                 const PlayOptions& how = {}) noexcept;
    // Starts a continuous recipe (a loop: an engine, the wind), played until it's stopped. The
    // recipe is copied.
    VoiceId play_continuous(const Recipe& recipe, const VoiceParams& params,
                            const PlayOptions& how = {}) noexcept;
    // Starts a plane's engines on the engine model (#419): `engines` (1 or 2) models of `build`,
    // each set to the plane's `row` (set_row) and seeded by its `seeds`, at `params.model`'s
    // inputs; the build is copied. With every engine-model voice busy, one fading out goes; if
    // none is, it isn't started (its id isn't valid).
    VoiceId play_engine(const EngineBuild& build, const EngineRow& row, int engines,
                        const std::array<std::uint32_t, 2>& seeds, const VoiceParams& params,
                        const PlayOptions& how = {}) noexcept;
    // Samples the engines have cut flat, on the engine model (EngineModel::cut) or on their recipes
    // (ContinuousVoice::cut_flat, any loop's), by the voices of each place's last start: the
    // sheet's guard, as no level after it can show it.
    [[nodiscard]] std::int64_t engines_cut() const noexcept;
    // Engine-model voices in use (fading out counts).
    [[nodiscard]] int engines_playing() const noexcept;
    // Starts a plane's guns (#408, core/gun_voice.hpp): a gun voice on `slots` (their tables must
    // stay put and unchanged while it plays: the bank `how.owner` names), seeded by `seeds`, with
    // the voice's numbers `gun`, heard as `params` (gain, pan, muffle, its pitch the Doppler
    // ratio), firing nothing until fire gives it rounds. With every gun voice busy, one ringing out
    // goes; if none is, it isn't started (its id isn't valid).
    VoiceId play_guns(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
                      const std::array<std::uint32_t, kMaxGunSlots>& seeds,
                      const GunSoundParams& gun, const VoiceParams& params,
                      const PlayOptions& how = {}) noexcept;
    // A gun voice's new rounds, each slot's (GunVoice::fire); nothing for any other voice.
    void fire(VoiceId id, const std::array<int, kMaxGunSlots>& rounds) noexcept;
    // Gun voices in use (ringing out counts), and one's state (nullptr for no gun voice): the
    // tests' and the sheet's.
    [[nodiscard]] int guns_playing() const noexcept;
    [[nodiscard]] const GunVoice* gun_voice(VoiceId id) const noexcept;
    // Starts a struck plane's hit stream (#408, core/hit_voice.hpp) on `tables` (which must stay
    // put and unchanged while it plays: the bank `how.owner` names), its limiter the guns' numbers
    // `gun`, over `body`, with two sides if it's `wide`; silent until hit gives it one. With every
    // stream busy, one ringing out goes; if none is, it isn't started (its id isn't valid).
    VoiceId play_hits(const HitTables* tables, const GunSoundParams& gun, HitBody body, bool wide,
                      const VoiceParams& params, const PlayOptions& how = {}) noexcept;
    // Starts a crash (core/crash_model.hpp, CrashVoice): a plan's layers from `tables` as one
    // voice, over once the last has died away. No voice if there's no plan, or every crash voice is
    // in use.
    VoiceId play_crash(const CrashTables* tables, const CrashPlan& plan, const VoiceParams& params,
                       const PlayOptions& how = {}) noexcept;
    // A hit for a hit stream (HitVoice::hit); nothing for any other voice.
    void hit(VoiceId id, const HitShot& h) noexcept;
    // Hit streams in use (ringing out counts), and one's state (nullptr for none): the tests' and
    // the sheet's.
    [[nodiscard]] int hits_playing() const noexcept;
    [[nodiscard]] const HitVoice* hit_voice(VoiceId id) const noexcept;
    // The voice ended to make room for the last one started (its id; not valid if none was), and
    // forgotten: game/audio tells its owner (design/sound_guns.md, The voice limit: drop notices).
    [[nodiscard]] VoiceId take_dropped() noexcept;
    // Whether a voice is kept (PlayOptions::keep, within kMaxKept).
    [[nodiscard]] bool kept(VoiceId id) const noexcept;

    // Changes how a voice is heard: it glides there, but for a one-shot's pitch (the top of this
    // file says how).
    void set(VoiceId id, const VoiceParams& params) noexcept;
    // Stops a voice: a one-shot fades out over kRampFrames; a continuous voice is let go and
    // falls silent over its recipe's releases.
    void stop(VoiceId id) noexcept;
    // Stops every voice, as stop does.
    void stop_all() noexcept;
    // Whether a voice is still playing (fading out counts).
    [[nodiscard]] bool playing(VoiceId id) const noexcept;
    // Whether any voice still plays samples belonging to `owner` (PlayOptions::owner).
    [[nodiscard]] bool uses(const void* owner) const noexcept;

    // A volume, 0 to 100 (Settings keep them in steps of 10), played as volume_gain. A change
    // glides over kRampFrames. A type volume scales only the effects of its type (type_volume).
    void set_volume(Volume which, int percent) noexcept;
    [[nodiscard]] int volume(Volume which) const noexcept;
    // Mute silences everything (gliding), and keeps the volumes.
    void set_muted(bool muted) noexcept;
    [[nodiscard]] bool muted() const noexcept { return muted_; }
    // The game in the background: everything fades out over kFadeFrames, and back in after.
    void set_background(bool background) noexcept;

    // Pausing pauses the effects (design/sound.md, Edge cases): those that pause
    // (PlayOptions::pauses) fade out over kRampFrames and then hold their place, started ones
    // too, until they resume from it, fading back in. The music and the effects that don't pause
    // play on. A voice stopped while it's held is gone at once.
    // On the death screen (Ending) they fade out over `fade` frames instead, and one that rings
    // (PlayOptions::rings) plays on to its end.
    void hold_effects(EffectsHold hold, int fade = kRampFrames) noexcept;
    void pause_effects(bool paused) noexcept {
        hold_effects(paused ? EffectsHold::Paused : EffectsHold::None);
    }
    [[nodiscard]] bool effects_paused() const noexcept { return hold_ != EffectsHold::None; }

    // Your hearing (#410, design/sound_blasts.md, Wounds): what every effect of the world comes
    // through last, as one: a low-pass (kOpenHz and above, none) and a loss, gliding there over
    // kRampFrames. So a sound that starts meanwhile is heard through it from its first sample. The
    // music, the menus and the sound board's own sounds don't (those that don't pause); they have
    // one of their own, `board`, for the board's preview. Open and with no loss it isn't run at
    // all, and the mix is sample for sample as without.
    void set_hearing(const Muffle& m, bool board = false) noexcept;
    // Whether it's in the way now (gliding open counts).
    [[nodiscard]] bool hearing(bool board = false) const noexcept {
        return ears_[board ? 1 : 0].on;
    }

    // The next `frames` frames into `out`, left and right in turn (2 x frames samples), held at
    // full scale past it.
    void mix(std::int16_t* out, int frames) noexcept;
    // The same as the device plays them: through the final limiter, kFinalLook frames later.
    void play_out(std::int16_t* out, int frames) noexcept;
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return limiter_; }

  private:
    // A value (Q16, not negative) gliding to a target in a straight line over kRampFrames (or as
    // many as it's told), frame by frame. It's kept kRampFrames times finer, so its steps are even
    // all the way.
    struct Ramp {
        std::int64_t fine = 0; // the value times kRampFrames
        std::int32_t target = 0;
        std::int64_t step = 0;
        int left = 0;

        void jump(std::int32_t v) noexcept;
        void to(std::int32_t v, int frames = kRampFrames) noexcept;
        std::int32_t next() noexcept;
        [[nodiscard]] std::int32_t value() const noexcept;
        [[nodiscard]] bool still() const noexcept { return left == 0; }
    };

    // The muffle's cutoff (milli-Hz, kMinCutoffMhz..kMaxCutoffMhz) gliding to a target over
    // kRampFrames, evenly in octaves (the same ratio each frame, as the muffling deepens by
    // octaves), landing on it exactly. Integer each frame; the ratio is worked out as it's set.
    struct Sweep {
        std::int64_t fine = 0; // the cutoff << 8
        std::int32_t target = 0;
        std::int64_t ratio = 0; // each frame's, Q30
        int left = 0;

        void jump(std::int32_t mhz) noexcept;
        void to(std::int32_t mhz) noexcept;
        std::int32_t next() noexcept;
        [[nodiscard]] std::int32_t value() const noexcept {
            return static_cast<std::int32_t>(fine >> 8);
        }
        [[nodiscard]] bool still() const noexcept { return left == 0; }
    };

    // A hearing (set_hearing), on a sum's two sides: its low-pass, as a voice's muffle, and its
    // loss.
    struct Ears {
        bool on = false;
        bool settle = false; // just switched on: its filters start from the next frame
        Sweep cut;
        Ramp plain; // the plain sound's share against the filtered (Q16)
        Ramp loss;  // Q16
        Svf left;
        Svf right;

        void to(std::int32_t mhz, std::int32_t gain) noexcept;
        void next(std::int64_t& l, std::int64_t& r) noexcept;
    };

    struct Slot {
        bool active = false;
        bool ears = false; // PlayOptions::ears
        bool continuous = false;
        bool stopping = false;
        bool muffled = false; // the muffle's filter is in its path (until it has glided open)
        bool settle = false;  // the muffle was just switched on: start it from the next sample
        bool pauses = true;
        Bus bus = Bus::Effects;
        SoundKind kind = SoundKind::None; // None on the music bus
        std::uint32_t serial = 0;
        std::uint32_t seed = 0; // PlayOptions::seed
        const std::int16_t* samples = nullptr;
        const void* owner = nullptr;
        std::int32_t length = 0;
        std::uint64_t pos = 0;      // where in a one-shot, in samples (Q16)
        std::uint32_t pitch = 0;    // a one-shot's step a frame (Q16)
        std::int32_t gain = kUnity; // the gain set (Q16), for the drop order
        Ramp left;                  // gain times pan, each side (Q16)
        Ramp right;
        Sweep cut;  // the muffle's cutoff, gliding; kMaxCutoffMhz is open
        Ramp plain; // going off: the plain sound's share against the filtered (Q16)
        Svf muffle;
        ContinuousVoice synth;
        // An engine recipe's faults (#410): whether it has any, each engine's, how far each crank
        // turns a sample, those dead, and where in a fault's block it is.
        bool hurt = false;
        std::array<EngineFault, kMaxEngines> faults{};
        std::array<std::int64_t, kMaxEngines> turns{};
        std::uint32_t dead = 0;
        int fault_at = 0;
        int run = -1;      // an engine-model voice's engines (runs_); -1 for any other
        int pops = -1;     // an engine recipe's pops (runs_ too); -1 for any other
        VoiceParams asked; // what it was last set to, with pops
        int gun = -1;      // a gun voice's (guns_); -1 for any other
        int hit = -1;      // a hit stream's (hits_); -1 for any other
        int crash = -1;    // a crash's (crashes_); -1 for any other
        bool keep = false;
        bool rings = false;
        Ramp hold; // a ringing voice's own share: 0 while a menu holds it (Q16)
        // How loud it really is (PlayOptions::level), and the frames it has played.
        float loud = 1.0f;
        std::uint32_t loud_full = 0;
        std::uint32_t loud_length = 0;
        std::uint32_t played = 0;
    };

    // A gun voice (play_guns), from the pool.
    struct GunRun {
        bool used = false;
        GunVoice voice;
    };

    // A hit stream (play_hits), from the pool, and its right side's muffle filter (the slot's is
    // its left's).
    struct HitRun {
        bool used = false;
        HitVoice voice;
        Svf right_muffle;
    };

    // A crash (play_crash), from the pool.
    struct CrashRun {
        bool used = false;
        CrashVoice voice;
    };

    // An engine-model voice's engines (play_engine), from the pool.
    struct EngineRun {
        bool used = false;
        int engines = 1;
        std::array<EngineModel, 2> model{};
        Ramp pitch;                                    // the time scale (Q16)
        std::int64_t fade = 0;                         // in and out, Q24
        bool releasing = false;                        // stopped: fading out
        std::array<std::int32_t, kModelAhead> ahead{}; // the models' sum from the read point
        int have = 0;                                  // samples in `ahead`
        std::uint32_t frac = 0;                        // the read point past ahead[0] (Q16)
    };

    // The voice a new one of `params` and `how` would take (start_slot), changing nothing: a free
    // one of its bus, else that bus's quietest by heard gain (heard_gain), never a kept one;
    // nullptr if it would be the quietest itself (unless it's kept).
    [[nodiscard]] Slot* pick_slot(const VoiceParams& params, const PlayOptions& how) noexcept;
    // A gain (Q16) times its type's volume target (none of a type: unity), as the drop order hears
    // it.
    [[nodiscard]] std::int64_t heard_gain(std::int64_t gain, SoundKind kind) const noexcept;
    // The same, by how loud it really is `played` frames in (PlayOptions::level).
    [[nodiscard]] std::int64_t heard_loud(std::int64_t gain, SoundKind kind, float level,
                                          std::uint32_t played, std::uint32_t full,
                                          std::uint32_t length) const noexcept;
    // Whether a new voice of `how` would be kept: it asks, on the effects bus, with fewer than
    // kMaxKept kept now.
    [[nodiscard]] bool keeps(const PlayOptions& how) const noexcept;
    VoiceId start_slot(bool continuous, const VoiceParams& params, const PlayOptions& how) noexcept;
    void apply(Slot& s, const VoiceParams& params, bool glide) noexcept;
    [[nodiscard]] Slot* find(VoiceId id) noexcept;
    [[nodiscard]] const Slot* find(VoiceId id) const noexcept;
    // An engine of the pool nobody has; -1 with all in use.
    [[nodiscard]] int spare_run() const noexcept;
    // An engine recipe's pops, from the pool, if there's one to spare.
    void start_pops(Slot& s, const Recipe& recipe, const VoiceParams& p) noexcept;
    // An engine recipe's faults, as `p` has them (VoiceParams::model).
    static void apply_faults(Slot& s, const VoiceParams& p, bool glide) noexcept;
    void mix_voice(Slot& s, std::int32_t* acc, int frames) noexcept;
    // The next `frames` frames (at most kMixChunk) of the whole mix, however loud, into wide_.
    void mix_wide(int frames) noexcept;
    // `frames` of an engine-model voice's engines, resampled and faded, into run_out_.
    void render_run(EngineRun& r, int frames) noexcept;
    // A voice gone: its engines back to the pool.
    void end(Slot& s) noexcept;

    // The effects' voices, then the music's, then the ears' two: the board's, and the game's last.
    std::vector<Slot> slots_;
    int effects_cap_ = 0;
    std::vector<std::int16_t> synth_buf_; // kMixChunk
    std::vector<EngineRun> runs_;         // kEngineModelVoices
    std::vector<std::int32_t> run_out_;   // kMixChunk
    std::vector<std::int16_t> run_tmp_;   // kModelAhead: one model's samples
    std::vector<GunRun> guns_;            // kGunVoices
    std::vector<std::int16_t> gun_buf_;   // kMixChunk
    std::vector<HitRun> hits_;            // kHitVoices
    std::vector<CrashRun> crashes_;       // kCrashVoices
    std::vector<std::int16_t> side_buf_;  // kMixChunk: a wide hit stream's right side
    VoiceId dropped_;                     // ended for the last start (take_dropped)
    // kMixChunk frames x 2 sides: for each SoundKind (None first), the effects that pause, then
    // those that don't; then the music, then the ears' voices, the one that pauses and the other
    std::vector<std::int32_t> acc_;
    std::vector<std::int32_t> wide_; // kMixChunk frames x 2 sides: the finished mix (mix_wide)
    FinalLimiter limiter_;
    std::uint32_t next_serial_ = 0;
    std::array<int, kVolumes> percent_{}; // Volume's order; all 100 to start
    std::array<Ramp, kVolumes> volume_{};
    bool muted_ = false;
    bool background_ = false;
    int fade_ = kFadeFrames; // kFadeFrames: fully heard; 0: silent in the background
    EffectsHold hold_ = EffectsHold::None;
    Ramp pause_;               // the pausing effects' share: kUnity playing, 0 held
    std::array<Ears, 2> ears_; // the world's, the sound board's
};

// ---- Commands ----

// What the game's main thread asks of the audio thread, which runs a Mixer (game/audio,
// design/sound.md, How the engine runs): plain values, so they go through a lock-free ring
// (core/spsc_ring.hpp). While the ring is full they wait on the main thread, in order.
struct MixerCommand {
    enum class Kind : std::uint8_t {
        Play,         // a sound from the bank, forgotten (one-shots)
        Start,        // a sound from the bank, its voice kept in `handle`'s place
        Set,          // `handle`'s voice: `params`
        Stop,         // `handle`'s voice
        StopAll,      // every voice
        Volumes,      // `values`: master, effects, music
        TypeVolumes,  // `values`: engines, guns, explosions, wind and cues (#407)
        Mute,         // `flag`
        Background,   // `flag`
        Pause,        // `values`: how the effects are held (EffectsHold), and the fade, frames
        Hearing,      // `params`' muffle and gain: your hearing (Mixer::set_hearing)
        BoardHearing, // the same, the sound board's
        Bank,         // `bank`: the new bank
        // A plane's engines on the engine model (#419), their voice kept in `handle`'s place: the
        // bank's build of family `sound` on `row`, `engines` of them seeded by `seeds`
        // (Mixer::play_engine)
        StartEngine,
        // A plane's guns (#408), their voice kept in `handle`'s place: `gun_count` slots
        // `gun_slots`, each on the bank's tables for its gun type and rate (GunSlotPlay::tables
        // left null: the audio thread finds them in the bank), seeded by `gun_seeds`, with
        // `gun` (Mixer::play_guns)
        StartGuns,
        // `handle`'s gun voice: `values`, each slot's new rounds (Mixer::fire)
        Fire,
        // The hits on a plane (#408 build plan D), their stream kept in `handle`'s place: on the
        // bank's hit tables, over `hit_body`, two-sided if `flag`, with `gun` (Mixer::play_hits)
        StartHits,
        // `handle`'s hit stream: `hit_count` of `hits` (Mixer::hit)
        Hits,
        // A bomb's blast (#409), its voice kept in `handle`'s place: the bank's blast of size
        // `sound`, variant `values[0]` (core/blast_model.hpp; Mixer::play)
        StartBlast,
        // A crash (#409 step 2), its voice kept in `handle`'s place: `crash` on the bank's crash
        // tables (Mixer::play_crash)
        StartCrash,
        StartFlak, // `sound` the shell, values[0] the variant, `flag` its gun's fire, not a burst
    };
    Kind kind = Kind::Play;
    std::uint16_t handle = 0;
    std::uint16_t gen = 0;   // a start's: its handle's generation, for game/audio's notices
    std::int32_t sound = -1; // Play and Start: its number in the bank; StartEngine: the family
    VoiceParams params;
    PlayOptions how;
    std::array<int, 4> values{};
    bool flag = false;
    const void* bank = nullptr; // the front end's own bank
    // StartEngine's.
    EngineRow row;
    int engines = 1;
    std::array<std::uint32_t, 2> seeds{};
    // StartGuns': each slot's gun type and one gun's rate (the bank's table set for that pair,
    // core/gun_listen.hpp find_gun_table) with its mix, guns and gain.
    std::array<GunSlotPlay, kMaxGunSlots> gun_slots{};
    std::array<GunType, kMaxGunSlots> gun_types{};
    int gun_count = 0;
    std::array<std::uint32_t, kMaxGunSlots> gun_seeds{};
    GunSoundParams gun; // and StartHits'
    // StartHits' and Hits'.
    HitBody hit_body = HitBody::None;
    std::array<HitShot, 8> hits{};
    int hit_count = 0;
    CrashPlan crash; // StartCrash's
};

// When too many commands wait (the audio thread isn't keeping up), the stale ones go, the rest
// keeping their order (design/sound.md, How the engine runs):
// - every Play and every Hits: a one-shot or a hit that late would sound at the wrong moment
//   anyway;
// - a Set followed by a later Set or Stop of the same handle;
// - Volumes, TypeVolumes, Mute, Background, Pause or a Hearing followed by a later one of its kind
//   (the latest of each always stays).
// A Start, a StartEngine, a StartGuns, a StartHits, a StartBlast, a StartCrash, a StartFlak, a
// Fire, a Stop, StopAll and a Bank are never dropped: a lost stop would leave a loop playing for
// good, a lost bank would never be freed, and a lost Fire would lose rounds the game fired
// (design/sound_guns.md, Exact shot counts). Main thread only (it allocates).
void thin_commands(std::vector<MixerCommand>& waiting);

} // namespace wof
