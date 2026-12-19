#pragma once

namespace wof {

// Where a sound is heard (design/sound.md, How sounds are heard): its pan from where it is on
// screen, its loudness from how far away it is and how far above or below, its Doppler pitch from
// how fast it's closing, and the muffling of a damaged cockpit or a wounded pilot. The listener is
// the local player's view. Pure maths with floats: nothing here is hashed, and the front end turns
// what it gives into the mixer's voice settings (core/mixer.hpp).

// tuning.txt `sound.*`, all (start) values (design/sound.md, The numbers).
struct SoundParams {
    // A sound this far away (u) is heard at half its loudness, falling as the distance grows (as
    // sound does in the open, about 1 / distance), and fading out to nothing over the last quarter
    // of range_u. A mile is 2,304 u (core/layout.hpp, kMileU).
    float falloff_u = 400.0f;
    float range_u = 6000.0f;
    // Each u of height apart counts as this many u of distance. A u of height is 50 ft (the
    // 65,000 ft ceiling is flight.ceiling_u 1300) and a u across about 2.3 ft (core/layout.hpp,
    // kMileU), so 20 is about as far as it really is.
    float height_factor = 20.0f;
    // Doppler: 1 shifts the pitch as much as it really would, 0 not at all. The real shift of a
    // head-on pass is wild (nearly 3 times up, then down), so it starts at half.
    float doppler = 0.5f;
    // The speed of sound, u/s: 761 mph at scale.u_per_mph 0.641.
    float sound_speed_u_s = 488.0f;
    // Damage muffles what you hear: from this much cockpit damage or pilot wounds (a share, the
    // worse of the two), a low-pass falls from open hearing (kOpenHz) by up to muffle_depth octaves
    // (5: 625 Hz at the worst).
    float muffle_from = 0.3f;
    float muffle_depth = 5.0f;
    // A sound at the screen's edge is panned this share of the way to that side; further out, more,
    // up to fully.
    float pan_edge = 0.8f;
    // A twin's second engine runs this share faster than its first (owner, 2026-12-19, #407), so
    // the two beat as unsynchronised twins do: 0.004 beats 1.2 times a second on a 300 Hz firing
    // note at full throttle, and slower as the throttle falls.
    float twin_detune = 0.004f;
    // Your own engine in flight (#407): a steady bed under the fight, heard from the cockpit at
    // this gain (0.4, -8 dB), so guns, hits and planes passing close cut through it.
    float own_engine = 0.4f;
    // Effects playing at once, at most; past it the quietest (and so the farthest) go first.
    int voice_cap = 32;
    // Other planes' engines heard at once (#407): the nearest, so the loudest, this many (up to
    // core/engine_listen.hpp's kMaxEngineVoices), with your own on top.
    int engine_voices = 8;
    // The music's own voices on top, which effects never take (owner, 2026-12-19); past them the
    // music drops its own quietest note.
    int music_voices = 8;

    friend constexpr bool operator==(const SoundParams&, const SoundParams&) = default;
};

// Open hearing: a muffle cutoff at or above it filters nothing.
inline constexpr float kOpenHz = 20000.0f;
// The Doppler ratio's range.
inline constexpr float kMinDoppler = 0.5f;
inline constexpr float kMaxDoppler = 2.0f;

// A point in the world (u: x east, y north, z up) and its velocity (u/s).
struct SoundPoint {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
};

// The pan, -1 (left) to 1 (right), of a sound at `view_x` pixels across a view `view_w` wide (the
// game projects world to view with ViewXf::at, core/view_xf.hpp): 0 in the middle, pan_edge at an
// edge, and on out to fully past it.
[[nodiscard]] float sound_pan(float view_x, float view_w, const SoundParams& p) noexcept;

// How far a sound `dx`, `dy` across and `dz` up from the listener is, with height counting
// height_factor times (u).
[[nodiscard]] float heard_distance(float dx, float dy, float dz, const SoundParams& p) noexcept;

// The loudness, 0 to 1, of a sound that far away (heard_distance): 1 at the listener, half at
// falloff_u, and nothing from range_u.
[[nodiscard]] float distance_gain(float distance_u, const SoundParams& p) noexcept;

// The same, from the listener to the source.
[[nodiscard]] float sound_gain(const SoundPoint& listener, const SoundPoint& source,
                               const SoundParams& p) noexcept;

// The Doppler pitch ratio of `source` heard by `listener` (both moving, the air still): above 1
// while they close, below while they part, 1 passing abreast; scaled by `doppler`, kept within
// kMinDoppler..kMaxDoppler. Height counts height_factor times, as for the distance.
[[nodiscard]] float doppler_ratio(const SoundPoint& listener, const SoundPoint& source,
                                  const SoundParams& p) noexcept;

// The muffling low-pass's cutoff (Hz) for the cockpit's damage and the pilot's wounds, each a
// share from 0 to 1 (the worse of the two counts): kOpenHz up to muffle_from, then falling by
// octaves evenly with the damage past it, to muffle_depth octaves down at 1.
[[nodiscard]] float muffle_hz(float cockpit_share, float wound_share,
                              const SoundParams& p) noexcept;

// An engine's pitch from its throttle (0 to 1; design/sound.md, The sound board): a continuous
// engine recipe sounds as written at full throttle, kRecipeRpm (the rev counter's top), and its
// pitch follows the rpm (core/dashboard.hpp, engine_rpm): a sixth of it at idle.
inline constexpr float kRecipeRpm = 3000.0f;
[[nodiscard]] float throttle_pitch(float throttle) noexcept;

// An engine recipe's rpm share at a throttle (0 to 1; design/sound.md, Engine lines), as a
// continuous voice takes it (VoiceParams::rpm): a piston's follows the rev counter (throttle_pitch,
// a sixth at idle); a jet's, a recipe with an `idle` line (`idle_share` above 0), rises in a
// straight line from that share at idle to 1 at full throttle (owner, 2026-12-19: a jet idles at a
// realistic share of its full spool).
[[nodiscard]] float engine_share(float throttle, float idle_share) noexcept;

// The sound board's fly-by: a sound flown past the listener at kFlyBySpeedUS (390 mph), from
// kFlyByHalfU off to the left (on screen) to as far to the right, kFlyByPassU in front at its
// closest, at the listener's height: kFlyBySeconds in all.
inline constexpr float kFlyBySpeedUS = 250.0f;
inline constexpr float kFlyByHalfU = 750.0f;
inline constexpr float kFlyByPassU = 40.0f;
inline constexpr float kFlyBySeconds = 2.0f * kFlyByHalfU / kFlyBySpeedUS;

// How a sound is heard: its loudness (0 to 1), pan (-1 to 1) and pitch ratio.
struct Heard {
    float gain = 1.0f;
    float pan = 0.0f;
    float pitch = 1.0f;
};
// The fly-by `t` seconds in (0 to kFlyBySeconds, held there): its pan by where it is across the
// screen (the screen's edges at kFlyByHalfU), its loudness by its distance and its Doppler pitch,
// all as the game works them out.
[[nodiscard]] Heard fly_by_heard(float t, const SoundParams& p) noexcept;

} // namespace wof
