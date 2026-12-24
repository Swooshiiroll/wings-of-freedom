#pragma once

#include <cstdint>
#include <span>

#include "core/body.hpp"
#include "core/engine_sound.hpp"
#include "core/sound_space.hpp"

namespace wof {

struct Rules; // core/world.hpp

// The balance of the engines, and of the guns apart from them (#455, design/sound.md, Balance): how
// much louder or quieter each plane's play than they come out of their models and recipes, so none
// startles beside another; and the ceilings that hold a crowd of them. Pure numbers for the
// planners (core/engine_listen, core/gun_listen), which put them on a voice as VoiceParams::trim:
// the audio thread has nothing new to do, and the voice limit ranks the voices as it did.
//
// Loudness is core/loudness's: BS.1770's K-weighting, in dB.

// ---- Engines ----

// How much louder an engine is than the Merlin (0), at full throttle, as its model plays it
// standing still, or as its recipe does (on which a family with a broken or missing spec falls
// back): a twin's two as one. Measured, a family at a time (its rows are within 0.4 dB of one
// another); the sheet and a test measure every plane and step against it.
[[nodiscard]] float engine_over_db(const EngineSound& e) noexcept;
[[nodiscard]] float recipe_over_db(const EngineSound& e) noexcept;
// How an engine's loudness falls as it's throttled back, dB under full: the engine model's own, 7
// at half throttle and 26 at idle.
[[nodiscard]] float throttle_fall_db(float throttle) noexcept;
// What a recipe is turned down to, to fall so too (Q16, EngineTune::level): by itself it hardly
// does.
[[nodiscard]] std::int32_t recipe_level(EngineFamily f, float throttle) noexcept;

// The speed of an engine's propeller's tips as they turn and fly forward, over sound's: its crank
// at `share` of its rated rpm, its plane at `airspeed_m_s`. 0 with no propeller.
[[nodiscard]] float tip_mach(const EngineSound& e, float share, float airspeed_m_s) noexcept;
// The room an engine on the model needs inside it as its tips near sound's speed, near its dive
// limit (#454): it gets so loud there that its samples would be cut flat. It's turned down inside
// by this (EngineInputs::level) and up again after (VoiceParams::trim), so it's as loud, and whole.
// 1 below kRoomFrom, which nothing in level flight reaches.
inline constexpr float kRoomFrom = 1.10f;
[[nodiscard]] float dive_room(float mach) noexcept;

// An engine balanced: the gain that brings it level with the others, and how loud it is then, dB
// over your own at full throttle in level flight.
struct EngineBalance {
    float trim = 1.0f;
    float over_db = 0.0f;
};
// On its recipe, at that throttle.
[[nodiscard]] EngineBalance recipe_balance(const EngineSound& e, float throttle) noexcept;
// On the engine model: its crank at `share` of its rated rpm, its plane at `airspeed_m_s` and with
// a top speed of `top_m_s`, where it's level with the others. Its propeller, which level flight
// hardly hears, is nearly all there is near the dive limit, and every family's is about as loud
// there. So the trim, which levels the engines, is let go as the propeller takes over: a dive is as
// loud as it was.
[[nodiscard]] EngineBalance model_balance(const EngineSound& e, float throttle, float share,
                                          float airspeed_m_s, float top_m_s) noexcept;

// ---- Guns ----

// A plane's own fixed guns at a GUNS step, as it's heard with them. Each loudness is over the
// Hurricane I's eight Brownings' (0) in the same mix, dB: as short as the ear hears a shot
// (shots_lufs), since a slow cannon's average is mostly the silence between its shots.
struct GunLevel {
    PlaneId plane = PlaneId::P26A;
    int step = 0;
    int power_kw = 0;  // its weight of fire: the muzzle energy it fires a second
    float close = 0;   // yours in ARCADE
    float cockpit = 0; // yours in SIMULATION
    float outside = 0; // another plane's
};
[[nodiscard]] std::span<const GunLevel> gun_levels() noexcept;
[[nodiscard]] const GunLevel* gun_level(PlaneId plane, int step) noexcept;
// Which a plane flies with (its fit's GUNS step, or as built); null for a bomber's, whose guns are
// its gunners'.
[[nodiscard]] const GunLevel* body_guns(const Body& b, const Rules& rules) noexcept;

// How much louder than the eight Brownings a fit should be, dB: the lightest fit there is and the
// heaviest are gun_range_db apart, the rest between them by their weight of fire (its logarithm).
[[nodiscard]] float gun_target_db(const GunLevel& g, const SoundParams& p) noexcept;
enum class GunHeard : std::uint8_t { Close, Cockpit, Outside };
// The gain that takes it there: exactly 1 for the eight Brownings, which the bombs, the hits and
// the flak are set against. 1 for none.
[[nodiscard]] float gun_trim(const GunLevel* g, GunHeard how, const SoundParams& p) noexcept;

// ---- A crowd's ceiling ----

// One of a crowd: how loud it is, as a power, 1 one plane right beside you (0: it isn't in the
// crowd, and is left alone); whether it stands out (falling or dying), so it's counted but never
// turned down; and whether it's silent just now (between two bursts, or its voice dropped), so it
// isn't counted, but is turned to what it needs once it sounds among the rest.
struct CrowdOne {
    float power = 0.0f;
    bool stands_out = false;
    bool silent = false;
    float gain = 1.0f; // what's left of it: crowd_ceiling's answer
};
// All of `crowd` together no louder than `over_db` over one plane right beside you. Up to that one
// plane's loudness nothing is touched; past it the whole grows ever more slowly towards the
// ceiling. The nearest gives up the least and the farther ones the more (12 dB at most), each by
// its own loudness alone: so nothing jumps as two change places, and one coming from afar comes in
// at nothing.
void crowd_ceiling(std::span<CrowdOne> crowd, float over_db) noexcept;
// A gain gliding to where the ceiling wants it, so the others don't pump as a plane starts or
// stops: from `now_db`, `ticks` on. Down over about a quarter of a second, and back up over that
// too or, with `up_ticks` (kGunsUpTicks), more slowly.
inline constexpr float kGlideTicks = 15.0f; // (to 63% of the way)
// Guns fire in short bursts, so what they turn down comes back over about two seconds: a plane
// firing on isn't pulled up and down by the others' bursts.
inline constexpr float kGunsUpTicks = 120.0f;
[[nodiscard]] float glide_db(float now_db, float to_db, std::uint32_t ticks,
                             float up_ticks = kGlideTicks) noexcept;

[[nodiscard]] float gain_of_db(float db) noexcept;

// What another plane's engine is a share of (SoundParams::other_engines): your own engine's
// loudness in the Sound Mode, from your cockpit; from the camera ARCADE's in either, as its guns
// are, so nothing outside is louder there than it was through your canopy.
[[nodiscard]] float outside_engine_gain(HearMode mode, bool from_cockpit,
                                        const SoundParams& p) noexcept;

} // namespace wof
