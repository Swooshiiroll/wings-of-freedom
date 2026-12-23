#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_sound.hpp"
#include "core/hit_voice.hpp"
#include "core/mixer.hpp"
#include "core/sound_space.hpp"

namespace wof {

struct World; // core/world.hpp
struct Rules;

// The hits in flight (#408 build plan D; design/sound_guns.md, Levels, and Many hits: hit streams):
// whose hit each is, how it's heard and which streams play. Pure: the front end (game/hit_sounds)
// carries the plan out on Audio's hit streams. It reads the world, its events and the fits, and
// never changes them.
//
// Each tick, collect takes that tick's hits, once: a frame can run several ticks, and in a joined
// game they come as the host's events, at the tick shown (decided 25: a little after you fire).
// Then, once a frame, plan has them heard:
// - On your plane, while you hear from its cockpit (ear_of): hits_on_you of your guns' loudness,
//   the loudest there is, each from the side of the part it struck, muffled by nothing but your
//   wounds (core/wound_listen); in SIMULATION over the airframe's thud. One stream, kept
//   (PlayOptions::keep).
// - Yours on others, your own gunner's too: your_hits, whatever the distance, panned by where the
//   view draws the plane, with no Doppler and no muffle but your wounds', a cue. One stream for
//   each plane you're hitting.
// - Others' on others, and every hit from the camera (the plane it follows at full loudness):
//   other_hits, then as those planes' guns are heard (core/gun_listen.hpp, outside_shots_heard):
//   distance, pan, Doppler, the air and your cockpit. The nearest hit_voices planes.
// - The hits up to the one that brings you down are heard from your cockpit, though the view has
//   left it by then.
// So a plane both you and others are hitting has two streams, heard each its own way.
//
// A tick's hits on a plane are spread evenly over the tick. Armour behind the part (PlaneHit::
// armour) is struck over a softer hit on its skin. A stream stops kHitStopTicks after its last hit
// has died away; one the mixer drops comes back as a plane's guns do (design/sound_guns.md, The
// voice limit, A way back). With the Guns volume at 0 none starts.

// Streams: on you, on the planes you're hitting, on others.
inline constexpr int kHitsOnYou = 0;
inline constexpr int kMaxYourTargets = 4;
inline constexpr int kMaxOtherHits = 16; // SoundParams::hit_voices is kept within it
inline constexpr int kHitStreams = 1 + kMaxYourTargets + kMaxOtherHits;
static_assert(kHitStreams < kHitVoices, "the mixer has a hit stream for every one heard");
// A stream plays at most this many hits a tick (720 a second), the first to come.
inline constexpr int kMaxHitsATick = 12;
// A stream stops this long after its last hit's tail (0.5 s).
inline constexpr int kHitStopTicks = 30;
// The skin's hit under armour's (hundredths of a dB).
inline constexpr std::int32_t kArmourSkinCdb = -600;

// How hits on you are heard, how yours on another plane are (but for their pan: where the view
// draws that plane), and what's under a stream of hits on you.
[[nodiscard]] VoiceParams hits_on_you_heard(HearMode mode, const SoundParams& p) noexcept;
[[nodiscard]] VoiceParams your_hits_heard(HearMode mode, const SoundParams& p) noexcept;
[[nodiscard]] HitBody hits_on_you_body(HearMode mode) noexcept;
// The side a hit on your own plane comes from (Q16, HitShot::pan): a wing's, pan_edge of the way
// over; the rest in the middle.
[[nodiscard]] std::int32_t hit_pan(Part part, const SoundParams& p) noexcept;
// How others' hits `distance_u` away are heard, but for their pan and Doppler
// (outside_guns_heard's, at other_hits).
[[nodiscard]] VoiceParams outside_hits_heard(float distance_u, HearMode mode, bool from_cockpit,
                                             const Muffle& outside, const SoundParams& p) noexcept;

// One hit's shots for its stream (one, or armour's and the skin's under it): returns how many.
[[nodiscard]] int hit_shots(Calibre calibre, HitSurface surface, bool armour, int variant,
                            std::int32_t pan, std::int32_t delay, std::int32_t gap,
                            std::array<HitShot, 2>& out) noexcept;
// Which variant a stream's `count`th hit plays (0 to kHitVariants - 1), by the plane and the part
// struck, never the one before it (`last`; -1 for none).
[[nodiscard]] int next_variant(int body, int part, int count, int last) noexcept;

// One change to a hit stream, for the front end to carry out (game/hit_sounds).
struct HitStreamAction {
    enum class Kind : std::uint8_t {
        Start, // the stream over `under`, two-sided if `wide`, heard as `params`, its limiter the
               // guns' numbers `gun`; `keep`: never dropped
        Hits,  // `count` of `shots`
        Set,   // heard as `params`
        Stop,  // let go: no more hits, its last ring out
    };
    Kind kind = Kind::Start;
    int stream = kHitsOnYou;
    int body = -1; // the plane struck
    bool keep = false;
    bool wide = false;
    HitBody under = HitBody::None;
    VoiceParams params;
    GunSoundParams gun;
    std::array<HitShot, 8> shots{};
    int count = 0;
};

class HitListen {
  public:
    struct Stream {
        bool on = false;
        int body = -1;
        HearMode mode = HearMode::Arcade; // as it started (hits on you: what's under them)
        VoiceParams sent;
        std::uint32_t until = 0; // it stops after this, by your own clock
        int count = 0;           // its hits so far, and the last one's variant
        int last = -1;
        bool cut = false;  // gone (dropped): silent, waiting for room
        bool back = false; // it has come back from that, last at `back_at`
        std::uint32_t back_at = 0;
    };

    // This tick's hits: `world` just stepped (or as a joined game shows it), `you` your plane and
    // `eye` the one the view follows, `clocks` its ticks (GunClocks: its gunner's is the newest
    // snapshot's). Call it once a tick, after the step.
    void collect(const World& world, const Rules& rules, int you, int eye, const GunClocks& clocks);
    // This frame's changes, appended to `out`: `drawn` the planes where the view draws them,
    // whether hits may start (`allowed`: the Guns volume over 0), the mixer's free voices (`room`)
    // and whether an engine waits for one, as OtherGuns::plan has them. The hits collected are
    // used up.
    void plan(std::span<const Body> drawn, const Listener& listener, const SoundParams& p,
              const GunClocks& clocks, bool allowed, int room, bool engines_waiting,
              std::vector<HitStreamAction>& out);
    // No flight (the title, the hangar): every stream stops, and what was collected goes.
    void stop_all(std::vector<HitStreamAction>& out);
    // A Start the front end couldn't carry out: the next hits try again.
    void forget(int stream) noexcept;
    // `stream` is gone, by the audio thread's notice: hits on you start it again at once, another
    // once there's room.
    void dropped(int stream) noexcept;

    [[nodiscard]] std::span<const Stream> streams() const noexcept { return streams_; }

  private:
    enum class Lane : std::uint8_t { OnYou, Yours, Others };
    struct Struck {
        Lane lane = Lane::Others;
        int tick = 0; // of those since the last plan
        PlaneHit hit;
    };

    void start_over() noexcept; // what's been collected, and where you were, forgotten
    [[nodiscard]] bool struck(Lane lane, int body) const noexcept;
    // A stream for a plane in `lane`: its own, else a free one if `fresh`; -1 for none.
    [[nodiscard]] int stream_of(Lane lane, int body, bool fresh) const noexcept;
    void stop(int stream, std::vector<HitStreamAction>& out);
    void send_hits(int stream, Lane lane, std::uint32_t own, const SoundParams& p,
                   std::vector<HitStreamAction>& out);

    std::array<Stream, kHitStreams> streams_{};
    std::vector<Struck> struck_; // since the last plan
    int ticks_ = 0;
    std::vector<int> wing_hits_; // each body's so far (the F4U's every third)
    GunClocks clocks_;
    bool started_ = false;
    bool afresh_ = false;  // the clock started again: every stream stops
    bool cockpit_ = false; // you were in your cockpit as of the last tick
    bool left_ = false;    // and have left it: hits by this tick shown are still heard from there
    std::uint32_t left_at_ = 0;
    bool came_back_ = false; // one came back, last at `back_at_` (one a tick)
    std::uint32_t back_at_ = 0;
    std::vector<HeardRank> ranked_;
    std::vector<int> heard_;
};

} // namespace wof
