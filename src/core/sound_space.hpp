#pragma once

#include <cstdint>

namespace wof {

// Where a sound is heard (design/sound.md, How sounds are heard): its pan from where it is on
// screen, its loudness from how far away it is and how far above or below, its Doppler pitch from
// how fast it's closing, and the muffling of a damaged cockpit or a wounded pilot. The listener is
// the local player's view. Pure maths with floats: nothing here is hashed, and the front end turns
// what it gives into the mixer's voice settings (core/mixer.hpp).

// Open hearing: a muffle cutoff at or above it filters nothing.
inline constexpr float kOpenHz = 20000.0f;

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
    // The sound board's muffle (M): from this share, a low-pass falls from open hearing (kOpenHz)
    // by up to muffle_depth octaves (5: 625 Hz at the worst). Nothing in flight uses it: only
    // wounds dull your hearing (wound_*, below; design/sound_blasts.md, decided 27).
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
    // Sound Mode's SIMULATION (owner, 2026-12-19, #407; design/sound.md, Sound Mode), heard from
    // your cockpit. The outside comes through a closed canopy as a low-pass at canopy_hz, at
    // canopy_gain of its loudness (-6 dB); through an open cockpit (a windscreen, and the pilot's
    // helmet) less muffled, at open_cockpit_hz and open_cockpit_gain (-3 dB). Your own engine is
    // loud and close at sim_own_engine (0 dB, 8 dB over own_engine's bed).
    float canopy_hz = 1200.0f;
    float canopy_gain = 0.5f;
    float open_cockpit_hz = 3000.0f;
    float open_cockpit_gain = 0.7f;
    float sim_own_engine = 1.0f;
    // And your own engine through your cockpit (owner, 2026-12-19): lighter than the outside's
    // muffle, as it's right in front of you, so it's duller but still loud and the loudest, its
    // rumble kept and its top cut. A low-pass at sim_own_canopy_hz under a closed canopy, and at
    // sim_own_open_cockpit_hz in an open cockpit (its bark gets through), with no loss of its own
    // (sim_own_engine is its loudness).
    float sim_own_canopy_hz = 2000.0f;
    float sim_own_open_cockpit_hz = 4500.0f;
    // Every engine's high-cut (owner, 2026-12-19; design/sound.md, Engine high-cut): each engine
    // recipe's `highcut` line times this, all together, wherever an engine plays (yours, the
    // others', the sound board). 1: as each recipe has it; 2: an octave higher, brighter; 0.5: an
    // octave lower, duller; 0.125 to 8, and no cut goes past 20,000 Hz (8 is about as with none).
    float engine_highcut = 1.0f;
    // Your own guns (#408, design/sound_guns.md, How loud your guns play), each a gain on the gun
    // voice after its limiter: in ARCADE unmuffled, over your engine without burying it (own_guns,
    // -8 dB: eight Brownings about 6 dB over the bed, decided 39); in SIMULATION through your
    // cockpit as your engine is, about level with it (sim_own_guns, -4 dB, decided 24 and 40).
    // Your own gunner, from behind, is a share of your guns' loudness in both (own_gunner, -3 dB).
    float own_guns = 0.4f;
    float sim_own_guns = 0.63f;
    float own_gunner = 0.7f;
    // Others' guns (#408 build plan C; design/sound_guns.md, Others' guns are a share of yours, and
    // Distance, Doppler and pan): this share of your guns' loudness in ARCADE (own_guns), in either
    // Sound Mode, then by distance and through your cockpit as every outside sound (#463,
    // outside_muffle). And the air dulls them (air_muffle): open up to falloff_u, gun_far_hz at
    // range_u.
    float other_guns = 1.0f;
    // The balance (#455, design/sound.md, Balance; core/balance.hpp). Other planes' engines: one
    // right beside you is this share of your own engine's loudness in ARCADE (own_engine), in
    // either Sound Mode, and then through your cockpit (#463); and all of them together are never
    // louder than one so close by more than this (dB). The guns: how far apart the lightest fit and
    // the heaviest are (dB), the Hurricane I's eight Brownings where they were; and the others'
    // ceiling, as the engines'.
    float other_engines = 1.0f;
    float engine_crowd_db = 3.0f;
    float gun_range_db = 3.0f;
    float gun_crowd_db = 3.0f;
    float gun_far_hz = 1500.0f;
    // Hits (#408 build plan D; design/sound_guns.md, Levels), each a share of your guns' loudness.
    // On your own plane, the loudest (+3 dB, decided 48), in the Sound Mode's. On another plane
    // they're outside, yours too (#463): this share of ARCADE's in either mode, as other_guns is,
    // then by distance, through the air and your cockpit. Yours, and others' 3 dB under them.
    float hits_on_you = 1.4f;
    float your_hits = 0.25f;
    float other_hits = 0.18f;
    // The gun model and voice (core/gun_model.hpp, core/gun_voice.hpp; GunSoundParams): the share
    // of the real level spread between guns the reports and thumps keep (0.5: a 57 mm 13 dB over a
    // .303, not 26); a slot's other barrels up to this share faster or slower; each barrel's first
    // shot up to this late (ms). And the voice's limiter (decided 35): driven this many dB into a
    // look-ahead peak limiter held under this ceiling (dBFS), its gain coming down over this look-
    // ahead (ms) and back up over this release (ms). All est., set by ear.
    float gun_level_spread = 0.5f;
    float gun_detune = 0.02f;
    float gun_start_ms = 25.0f;
    float gun_drive_db = 9.0f;
    float gun_ceiling_db = -3.0f;
    float gun_attack_ms = 1.0f;
    float gun_release_ms = 40.0f;
    // Effects playing at once, at most; past it the quietest (and so the farthest) go first (#408
    // decided 20: 48, room for the guns and hits).
    int voice_cap = 48;
    // Other planes' engines heard at once (#407): the nearest, so the loudest, this many (up to
    // core/engine_listen.hpp's kMaxEngineVoices), with your own on top.
    int engine_voices = 8;
    // Other planes' guns heard at once (#408, decided 20): the nearest firing planes, so the
    // loudest, this many (up to core/gun_listen.hpp's kMaxOtherGuns), your own on top.
    int gun_voices = 8;
    // Planes struck by others heard at once (#408, decided 20): the nearest, this many (up to
    // core/hit_listen.hpp's kMaxOtherHits), with the hits on you and yours on others on top.
    int hit_voices = 6;
    // Bombs (#409, design/sound_blasts.md, Bombs): how loud every blast is (1: a 500 lb bomb 1,000
    // ft below you about as loud as eight Brownings of yours in ARCADE), and the rush of one
    // falling (1: a 500 lb bomb at 375 mph right beside you as loud as they are); each by distance
    // alone after, yours too. And how many are heard at once: the loudest blasts, up to
    // core/blast_listen.hpp's kMaxBlastVoices, and the nearest falling, up to its kMaxRushVoices.
    float blasts = 1.0f;
    float whistles = 1.0f;
    // The air's low-pass on them (core/blast_listen.hpp, blast_air): this at falloff_u, an octave
    // lower for each doubling of the distance, so a far blast only thuds.
    float blast_far_hz = 3500.0f;
    // Crashes (#409 step 2, design/sound_blasts.md, Crashes): how loud another plane's is (1: a big
    // bomber's about as loud as a 500 lb bomb's blast as far off, a fighter's 4 to 14 dB under it),
    // by distance as a blast; your own, the loudest thing you hear, never by distance; and the
    // same for two planes colliding in the air, and for one of them you. How long a shallow crash
    // slides, all but level and at look.wreck_shallow_deg; and how long the other effects take to
    // fade as the death screen comes up, after your crash or leaving the battle area.
    float crashes = 1.0f;
    float own_crash = 1.6f;
    float collisions = 1.0f;
    float own_collision = 1.5f;
    float slide_long_s = 2.5f;
    float slide_short_s = 1.5f;
    float death_fade_s = 1.0f;
    // Flak (#409 step 3, design/sound_blasts.md, Flak): how loud a heavy shell's burst is (1:
    // an 8.8 cm's as loud as a 500 lb bomb's blast as far off, a 75 mm's 1.7 dB under it); a heavy
    // gun's own fire, a thud from the ground (1: the same), fading to nothing at flak_near_u, so
    // only low and near (900: about 2,000 ft off, straight up or across); and the light guns' fire,
    // a share of own_guns in either Sound Mode, as other_guns is. The nearest light guns heard at
    // once, up to core/flak_listen.hpp's kMaxFlakGuns; bursts and thuds are among the blast_voices.
    float flak_bursts = 1.0f;
    float flak_fire = 0.5f;
    float flak_near_u = 900.0f;
    float flak_guns = 1.0f;
    int flak_voices = 4;
    // Engines that are hurt (#410, design/sound_blasts.md, Engines): the most of its firings one
    // misses, all but dead; how loud its metal knock is (1: as made); how long it takes to die shot
    // out and burnt out, and how long the last of its fuel, or a ruptured tank, sputters; how much
    // it backfires as it sputters and coughs (more of them and harder; 0: never); how far over its
    // rated revs a falling plane's good engine races in a full dive. And gliding: how loud the
    // propeller turning in the wind is and how fast it turns at 200 mph (rpm, as the airspeed), and
    // how loud the wind is.
    float engine_miss = 0.25f;
    float engine_knock = 1.0f;
    float shot_out_s = 1.2f;
    float burnt_out_s = 0.8f;
    float sputter_s = 3.0f;
    float backfire = 2.0f; // the owner's choice (decided 24)
    float howl_over = 0.25f;
    float glide_prop = 1.0f;
    float glide_prop_rpm = 130.0f;
    float glide_wind = 1.0f;
    // Your own wounds (#410, design/sound_blasts.md, Wounds). The shock as one lands: everything
    // you hear through a low-pass this low, this much quieter, clearing over so long after your
    // first and after your second (s). Then what stays till you're patched up: in ARCADE a low-pass
    // on everything, after one wound and after two; in SIMULATION your cockpit's own cutoffs this
    // many octaves lower for each. And how loud the ringing in your ears is (0: none).
    float wound_hz = 500.0f;
    float wound_loss_db = 8.0f;
    float wound_first_s = 4.0f;
    float wound_second_s = 5.0f;
    float wound_dull_hz = 7000.0f;
    float wound_dull_2_hz = 2500.0f;
    float wound_cockpit = 0.5f;
    float wound_ringing = 1.0f;
    int blast_voices = 12;
    int whistle_voices = 6;
    // The music's own voices on top, which effects never take (owner, 2026-12-19); past them the
    // music drops its own quietest note.
    int music_voices = 8;
    // Not a tuning key: what hits on you are heard through (Hz). Open, as it's your own plane
    // that's struck, but for your wounds in SIMULATION (WoundListen::heard_with).
    float own_hits_hz = kOpenHz;

    friend constexpr bool operator==(const SoundParams&, const SoundParams&) = default;
};

// Sound Mode as the sound maths takes it (design/sound.md, Sound Mode): Options > Audio's setting
// (core/settings.hpp, SoundMode), passed in by the front end, so the sound needn't know the menus.
enum class HearMode : std::uint8_t { Arcade, Simulation };

// A plane's cockpit as it was built (core/engine_sound.hpp, cockpit_of): an open cockpit behind a
// windscreen, or a closed canopy. A bomber's is its pilot's.
enum class Cockpit : std::uint8_t { Open, Closed };

// What a sound goes through on its way to you: a low-pass (its cutoff in Hz; kOpenHz and above,
// none) and a loss (a gain, as a share: 1, none). The default is open air.
struct Muffle {
    float hz = kOpenHz;
    float gain = 1.0f;

    friend constexpr bool operator==(const Muffle&, const Muffle&) = default;
};

// Two muffles one after the other (the cockpit's, and in S2.4 #410 damage's: in SIMULATION they
// stack). The losses multiply. The two low-passes in a row (the mixer's, Butterworth, 12 dB an
// octave) are heard as one at the pair's own -3 dB point, a little under the lower cutoff: two at
// one cutoff make one 20% under it, and one far above the other changes it little. Open air
// passes the other through as it is.
[[nodiscard]] Muffle stack_muffles(const Muffle& a, const Muffle& b) noexcept;

// A cockpit's own muffle: a closed canopy's (canopy_hz, canopy_gain) or an open cockpit's
// (open_cockpit_hz, open_cockpit_gain).
[[nodiscard]] Muffle cockpit_muffle(Cockpit c, const SoundParams& p) noexcept;

// How the outside reaches you (design/sound.md, Sound Mode), the one rule for every sound from
// outside your plane: other planes' engines, guns and hits, bombs, crashes and flak (#409). In
// SIMULATION while you hear from your cockpit (`from_cockpit`), through it (cockpit_muffle); in
// ARCADE, and from the camera in either mode, open air. Damage muffling (#410) stacks on it
// (stack_muffles).
//
// The standard for every sound (#463, owner, 2026-12-23; design/sound.md): what's outside plays at
// one level, the same in both Sound Modes and never one of SIMULATION's own (sim_*), fades with
// distance (distance_gain), and goes through this. So in SIMULATION it's never louder than in
// ARCADE. Only what's yours may be: your engine, your guns, hits on you, your crash; and, while you
// ride with it, the plane you watch from the camera, whose engine and gliding wind keep your own
// engine's level in each mode (own_engine_gain), as the owner approved (#455). A test holds every
// planner (core/*_listen) to it (tests/test_sound_standard.cpp).
[[nodiscard]] Muffle outside_muffle(HearMode mode, bool from_cockpit, Cockpit c,
                                    const SoundParams& p) noexcept;

// What the air does to a sound that far away (heard_distance; #408 decided 17, guns and hits only
// for now): a low-pass, open up to falloff_u, then falling evenly by octaves to gun_far_hz at
// range_u and beyond, so a far gun is a thud. No loss of its own (distance_gain has it). It stacks
// with the cockpit's (stack_muffles).
[[nodiscard]] Muffle air_muffle(float distance_u, const SoundParams& p) noexcept;

// Your own engine's loudness from your cockpit: own_engine's bed in ARCADE, sim_own_engine in
// SIMULATION (0 to 2).
[[nodiscard]] float own_engine_gain(HearMode mode, const SoundParams& p) noexcept;
// What your own engine goes through to you, from your cockpit (owner, 2026-12-19): in SIMULATION
// your cockpit's lighter muffle, a low-pass at sim_own_canopy_hz (a closed canopy) or
// sim_own_open_cockpit_hz (an open cockpit) with no loss; in ARCADE open air. Damage muffling
// (#410) stacks on it (stack_muffles), and all of it sits on top of the engine recipe's own
// high-cut (in the synth).
[[nodiscard]] Muffle own_engine_muffle(HearMode mode, Cockpit c, const SoundParams& p) noexcept;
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

// How much of its loudness a sound that dies away has left, `age` into its `length` (both in ticks,
// or both in frames): all of it up to `full` (a blast's 0, a crash's CrashPlan::full), then evenly
// in dB to 40 dB down at its end. For which voice gives way to another (core/blast_listen.hpp, and
// the mixer's, PlayOptions::level).
[[nodiscard]] float still_loud(std::uint32_t age, std::uint32_t full,
                               std::uint32_t length) noexcept;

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
// engine recipe sounds as written at full throttle, kRecipeRpm (the top of the throttle's 500-3000
// line, engine_rpm), and its pitch follows that line (core/dashboard.hpp, engine_rpm): a sixth of
// it at idle.
inline constexpr float kRecipeRpm = 3000.0f;
[[nodiscard]] float throttle_pitch(float throttle) noexcept;

// An engine recipe's rpm share at a throttle (0 to 1; design/sound.md, Engine lines), as a
// continuous voice takes it (VoiceParams::rpm): a piston's follows the throttle's 500-3000 line
// (engine_rpm, throttle_pitch, a sixth at idle); a jet's, a recipe with an `idle` line
// (`idle_share` above 0), rises in a straight line from that share at idle to 1 at full throttle
// (owner, 2026-12-19: a jet idles at a realistic share of its full spool).
[[nodiscard]] float engine_share(float throttle, float idle_share) noexcept;

// The sound board's fly-by: a sound flown past the listener at kFlyBySpeedUS (390 mph), from
// kFlyByHalfU off to the left (on screen) to as far to the right, kFlyByPassU in front at its
// closest, at the listener's height: kFlyBySeconds in all.
inline constexpr float kFlyBySpeedUS = 250.0f;
inline constexpr float kFlyByHalfU = 750.0f;
inline constexpr float kFlyByPassU = 40.0f;
inline constexpr float kFlyBySeconds = 2.0f * kFlyByHalfU / kFlyBySpeedUS;

// How a sound is heard: its loudness (0 to 1), pan (-1 to 1) and pitch ratio, and how far away it
// is (heard_distance).
struct Heard {
    float gain = 1.0f;
    float pan = 0.0f;
    float pitch = 1.0f;
    float distance_u = 0.0f;
};
// The fly-by `t` seconds in (0 to kFlyBySeconds, held there): its pan by where it is across the
// screen (the screen's edges at kFlyByHalfU), its loudness by its distance and its Doppler pitch,
// all as the game works them out.
[[nodiscard]] Heard fly_by_heard(float t, const SoundParams& p) noexcept;

} // namespace wof
