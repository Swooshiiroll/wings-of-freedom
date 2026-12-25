#pragma once

#include <string>
#include <string_view>

#include "core/camera.hpp"
#include "core/cockpit_damage.hpp"
#include "core/engine_revs.hpp"
#include "core/ground.hpp"
#include "core/intro.hpp"
#include "core/needle_wag.hpp"
#include "core/sound_space.hpp"
#include "core/world.hpp"
#include "core/wreck.hpp"
#include "core/wreck_site.hpp"

namespace wof {

// Numbers for how things look rather than how they play (tuning.txt, `look.*`).
struct LookParams {
    float zoom_at_ceiling = 0.25f;   // the ground's size seen from zoom_height_u (design/planes.md)
    float zoom_at_top = 0.1f;        // and from the game's ceiling, 65,000 ft
    float zoom_height_u = 600.0f;    // 30,000 ft: where the ground is zoom_at_ceiling, and how far
                                     // above you a plane is drawn its biggest (#259)
    WagParams wag;                   // the dashboard's needle wag (look.wag_*)
    float fuel_blink_slow_hz = 1.0f; // the FUEL lamp blinks this often for the smallest fuel leak
    float fuel_blink_fast_hz = 6.0f; // and this often for the worst
    float crater_max = 60.0f;        // craters a sortie keeps at once; past it the oldest fade away
    float bomb_px = 4.5f;            // a 100 lb bomb is drawn this many pixels long (real is 3.5)
    float bomb_min_px = 3.0f;        // and no bomb shorter than this, at any size step (#305)
    // Crash sites (design/crash_sites.md): how many a sortie keeps at once (past it the oldest
    // fade away), and the crash angles that split the wrecks' three looks: steeper than
    // wreck_steep_deg a scrap pile, shallower than wreck_shallow_deg scratched up, torn up between.
    float wreck_max = static_cast<float>(kWreckMax);
    float wreck_steep_deg = kWreckSteepDeg;
    float wreck_shallow_deg = kWreckShallowDeg;
    // Their fire, charring and smoke column (look.wreck_fire_s, wreck_dying_s, wreck_smoke_s,
    // wreck_smoke_late_share, wreck_smoke_lower_s; core/wreck_fx.hpp's constants by default).
    WreckFxParams wreck_fx;
    // After a crash of yours the death screen waits this long, the battle going on, so you see your
    // plane burning on the ground (design/crash_sites.md, Your crash and the death screen).
    float death_wait_s = 1.5f;
    // The height chevrons (#394, core/height_aid.hpp) reach the ends of a plane's sides at this
    // height apart: about 5,000 ft.
    float height_aid_full_u = 100.0f;

    friend constexpr bool operator==(const LookParams&, const LookParams&) = default;
};

// Multiplayer's network numbers (design/multiplayer.md, The network), (start) values.
struct NetParams {
    int snapshot_hz = 30;    // the host sends the world this many times a second
    float timeout_s = 20.0f; // a player silent this long drops out

    friend constexpr bool operator==(const NetParams&, const NetParams&) = default;
};

// Every gameplay number that playtesting tunes, as (start) values (design/flight.md). The game
// keeps them in tuning.txt next to the executable and reloads that file whenever it changes.
struct Tuning {
    CameraParams camera;
    Rules rules; // flight, edges, weapons, practice targets (the height rule isn't in the file)
    GroundParams ground;
    LookParams look;
    CockpitParams cockpit;
    NetParams net;
    IntroParams intro; // the mission intro (intro.*)
    SoundParams sound; // where sounds are heard (sound.*)
    RevsParams revs;   // how fast engines turn: the tachometer and the engines' sound (revs.*)

    friend bool operator==(const Tuning&, const Tuning&) = default;
};

// The tuning file's format. 2 (alpha.5, real planes): each plane's flight comes from its real
// stats, so the old per-plane flight keys are gone and the ceiling is 30,000 ft. 3 (alpha.6): the
// tanks are doubled and the ground is a quarter size from the ceiling. 4 (alpha.10): the bigger
// map, with waves from its edges (wave.north_inset_u replaced). 5 (v0.1.0-pre.2): waves wait until
// cleared (wave.every_s and along_u replaced), a higher start and a steadier camera. 6
// (v0.1.0-pre.4): enemy pilots dodge and stay in the fight (ai.break_range_u replaced, a shorter
// extend_s). A file of an older format is set aside rather than read, so its old numbers don't
// quietly win. 7 (v0.1.0-pre.10): the crash styles (damage.fall_* replaces damage.spin_*). 8
// (v0.1.0-pre.19): auto-targeting's numbers (autotarget.*). 9 (v0.1.0-pre.26): cockpit damage
// (cockpit.*). 10 (v0.1.0-pre.28): base visits (base.*), and damage tiers in place of
// score.condition_bonus. 11: bigger ammunition tiers (upgrade.ammo_step). 12: a stronger engine
// upgrade (upgrade.engine_speed, engine_climb). 13: hits by where they strike (hit.*, with
// damage.enemy_engine_share). 14: engines catch by chance, fires reach the wings, a stronger limp
// mode and more wing damage from wing hits (damage.fire_*, hit.wing.*). 15: limp mode at half
// power (damage.fire_limp_power). 16: gauge faults start earlier (cockpit.second_share,
// third_share). 17: the ground's size from 65,000 ft (look.zoom_at_top). 18: a stall tips the nose
// forward twice as fast (flight.stall_nose_rate_deg_s). 19: less drag (flight.level_power and
// engine_off_glide replace glide_ratio and glide_drag) and a limp mode of the healthy engine. 20:
// crash falls arc under their own momentum and spin up gently (damage.fall_*). 21: flying built
// around stall speed (flight.sink_hold_deg and sink_max_deg replace glide_hold_deg and
// glide_max_deg), and a softer stall (stall_nose_rate_deg_s, stall_ease_s, stall_fall_share)
// with a warning (scale.stall_warn_mph). 22: a lost wing drifts instead of spiralling
// (damage.fall_wing_turn_deg_s).
// 23: Maneuver rolls faster (flight.maneuver_roll). 24: the dashboard's needles wag
// (look.wag_*). 25: the FUEL lamp blinks for a fuel leak (look.fuel_blink_*). 26: a calmer needle
// sway (look.wag_quiver_hz, and a smaller look.wag_quiver_px). 27: bombs are drawn as models
// (look.bomb_px). 28: bomb craters stay for the sortie (look.crater_max). 29 and 30 are the crash
// sites', on their own branches. 31: long lines of planes (price.step_growth). 32 (#198): enemies
// look 1.5 s ahead within 60 u, rookies see half of it (ai.avoid_s, ai.avoid_u, ai.avoid_*_frac),
// and they climb or dive 30° out of the way (ai.escape_pitch_deg).
// 33: the fighters of 1940-42 (#246): the enemy climbs its line every 3 waves (wave.tier_every),
// dive brakes (flight.dive_brake_*), the rear gunner's price (price.gunner), the 40 mm calibre
// (calibre.cannon40.*), and enemy attack planes, which break off their run to fight within
// ai.attack_break_u and fly it at ai.attack_height_u (ai.attack_climb_*).
// 34 was the higher ceiling's on its own branch, before the calibres took 35. 35: the 23, 30 (MK
// 108, MK 101), 37 and 57 mm calibres (calibre.cannon23/30/30l/37/57.*, #265). 36 (#259): the
// game's ceiling is 65,000 ft (flight.ceiling_u 1300), each plane's climb fading out at its own
// real ceiling from flight.climb_fade_from of it, and the ground's zoom measured from 30,000 ft
// (look.zoom_height_u) rather than the ceiling.
// 37 (#267): the researched fits set each plane's figures, so upgrade.engine_speed, engine_climb
// and fuel_endurance go; fits are priced by their gain (price.gain_engine, gain_guns, gain_fuel,
// gain_bombs_lb) with a floor (price.fit_floor).
// 38 (#247): ai.attack_height_u goes, each attack plane flying its run at its own researched
// height (PlaneType::attack_ft).
// 39 (#237): crash sites: wrecks stay, at most look.wreck_max; look.wreck_steep_deg and
// look.wreck_shallow_deg split the three looks; look.scorch_fade_s is gone. 40 (#238): crash sites
// B: the wreck's fire, charring and smoke (look.wreck_fire_s, wreck_dying_s, wreck_smoke_s,
// wreck_smoke_late_share, wreck_smoke_lower_s).
// 41 (#239): the death screen waits look.death_wait_s after a crash of yours.
// 42 (#305): bombs a little bigger than their real size (look.bomb_px 8 to 4.5, down to 2), never
// shorter than look.bomb_min_px.
// 43 (#338): multiplayer's numbers (mp.base_s, respawn_s, wave_per_player, sos_confirm_s,
// formation_right_u, formation_back_u, countdown_s; net.snapshot_hz, net.timeout_s).
// 46 (#342): the land at about real size (ground.field_min_u 144, field_max_u 576, block_u 2048,
// road_u 8, river_u 96, river_bank_u 6, river_step_u 1024, river_swing_u 512, front_depth_u 800).
// 47 (#315): armour by zone: upgrade.armour_share (an armoured zone's share of a round or
// burst) replaces upgrade.armour_pilot; armour's weight costs climb, speed and stall
// (upgrade.weight_*); price.armour_zone (each zone a fit covers) and price.sealed_tanks replace
// price.armour.
// 48 (#233): the mission intro (intro.delay_s, flicker_s, swing_s, slide_s, title_fade_s,
// dark_share), built on its own branch as 43 to 45: the dashboard slides up, the damage diagram
// flickers alive at half brightness, and the needles come up slowly; and the co-op opening's
// formation fly-in and camera glide (intro.co_op_fly_in_s, co_op_glide_s).
// (44 and 45 were never used on main.)
// 49 (#361): the game rules set what mp.base_s, mp.respawn_s, mp.sos_confirm_s, base.closed_s
// and score.chain_window_s did (Runway Time, Delay, Vote Timer, Runway Cooldown, Mult. Timer), so
// those keys go.
// 50 (#361): the bots' skills, "low" and flying (bots.rookie_wave, seasoned_wave, veteran_wave,
// ace_aim_deg, ace_reaction_s, low_fuel, low_hp, wing_right_u, wing_back_u, wing_back_step_u,
// base_circle_u, circle_round_u, circle_speed).
// 51 (#361 step 3B): a bot's wait before calling an SOS again (bots.sos_retry_s).
// 52 (#375): bots fly and fight like players: by skill, Maneuver, speed and noticing an enemy on
// its tail (bots.<level>_maneuver_deg, _speed_margin, _regain_pitch_deg, _notice_s); and picking
// and keeping targets and the break (bots.attack_u, attack_deg, drop_u, wing_drop_share,
// pick_turn_u, break_s); and the bots' own collision look-ahead, the same at every level
// (bots.avoid_share); finishing their shot before a break (bots.shot_deg); and the cone of their
// tail (bots.tail_deg).
// 53 (#394): the targeting aid's height chevrons reach the ends of a plane's sides at
// look.height_aid_full_u apart.
// 54 (#210): where sounds are heard (sound.falloff_u, range_u, height_factor, doppler, speed_u_s,
// muffle_from, muffle_depth, pan_edge), the effects' cap on voices (voice_cap) and the music's own
// voices on top (music_voices).
// 55 (#407): a twin's two engines apart in rpm, so they beat (sound.twin_detune).
// 56 (#407): the engines in flight: your own engine's loudness (sound.own_engine) and how many
// other planes' engines are heard at once (sound.engine_voices).
// 57 (#407): Sound Mode's SIMULATION, heard from your cockpit: the outside through a closed canopy
// (sound.canopy_hz, canopy_gain) or an open cockpit (open_cockpit_hz, open_cockpit_gain), and your
// own engine's loudness (sim_own_engine).
// 58 (#407): in SIMULATION your own engine through your cockpit, duller and as loud
// (sound.sim_own_canopy_hz, sim_own_open_cockpit_hz); and every engine recipe's high-cut moved
// together (sound.engine_highcut).
// 59 (#419): how fast engines turn, for the tachometer and the engines' sound, scaling with the
// throttle from idle to rated (revs.idle_share, settle_s).
// 60 (#408): your own guns in flight, their loudness (sound.own_guns, sim_own_guns, own_gunner),
// the gun model's and voice's numbers (sound.gun_level_spread, gun_detune, gun_start_ms) and the
// gun voice's limiter (gun_drive_db, gun_ceiling_db, gun_attack_ms, gun_release_ms); and the
// effects' voice cap raised from 32 to 48 (sound.voice_cap, decided 20).
// 61 (#408): your own guns turned down against your engine (decided 39 and 40): sound.own_guns
// from 1 to 0.4, sim_own_guns from 1 to 0.63; and own_gunner is now a share of them, not a
// loudness of its own.
// 62 (#429, v0.1.1-3; 54 on release/0.1.1): the machine guns hit harder, the owner's balance tune:
// calibre.rifle.damage 3.5 (was 1) and calibre.heavy.damage 6 (was 2.5); GUNS fits stay priced
// and ordered at the old damage (price.priced_rifle_damage, priced_heavy_damage).
// 63 (#432): the skill ladder: every bot's shooting, flying and choosing by its level, 1 to 10
// (skill.*), in place of the bots' own per-skill numbers (bots.*_wave, ace_*, *_maneuver_deg,
// *_speed_margin, *_regain_pitch_deg and *_notice_s); each bot skill's level (bots.*_level).
// 64 (#432): the enemies on it too: a new plane type starts at level 1 (skill.wave_step, wave_mix);
// how long they press an attack and fly clear (skill.press_s_*, clear_s) and how near they need to
// think they are to fire (skill.enemy_cone_deg).
// 65 (#408): other planes' guns in flight: their loudness as a share of yours (sound.other_guns),
// how many are heard at once (gun_voices) and the air's low-pass far away (gun_far_hz). (Test
// builds v0.1.2-pre.10 to 13 had these as 62 to 64, before main's skill ladder took 63 and 64; the
// first two with sound.gun_merge_u, gone by decided 46: other planes' barrels keep their own
// clocks however far off.)
// 66 (#408): hits on planes: their loudness as a share of your guns', on you, yours on others and
// others' on others (sound.hits_on_you 1.4, your_hits 1, decided 48 and 49; other_hits 0.7), and
// how many planes others are hitting are heard at once (hit_voices).
// 67 (#409): bombs: how loud every blast is and the rush of one falling (sound.blasts, whistles),
// the air's low-pass on them (blast_far_hz), and how many of each are heard at once (blast_voices,
// whistle_voices).
// 68 (#409): crashes: how loud another plane's and yours are, and a collision in the air
// (sound.crashes, own_crash, collisions, own_collision), a shallow one's slide (slide_long_s,
// slide_short_s), and the other effects' fade into the death screen (death_fade_s).
// 69 (#409): flak: how loud a heavy shell's burst is, its gun's thud and how near it's heard, and
// the light guns' fire (sound.flak_bursts, flak_fire, flak_near_u, flak_guns), and how many light
// guns are heard at once (flak_voices).
// 70 (#410): hurt and dying engines: the most firings one misses and its knock (sound.engine_miss,
// engine_knock), how long it takes to die (shot_out_s, burnt_out_s, sputter_s), how much it
// backfires (backfire), how far over its revs a falling plane's races (howl_over); and gliding: the
// propeller in the wind and the wind (glide_prop, glide_prop_rpm, glide_wind).
// 71 (#410): your wounds: the shock's low-pass, loss and length (sound.wound_hz, wound_loss_db,
// wound_first_s, wound_second_s), what stays (wound_dull_hz, wound_dull_2_hz, wound_cockpit) and
// the ringing (wound_ringing).
// 72 (#455): the balance: other planes' engines as a share of your own (sound.other_engines), the
// ceilings on theirs and on their guns (engine_crowd_db, gun_crowd_db), and how far apart the
// lightest guns and the heaviest are (gun_range_db).
// 73 (#468): Hard target assistance: its throttle's new sums (autotarget.full_throttle_u_s, now 20,
// fight_heading_deg, fight_turn_deg_s, tight_stall_margin), its hold up close (near_u,
// near_release_share) and its steering (follow_share).
// 74 (#463): hits on other planes far quieter, yours (sound.your_hits from 1 to 0.25) and others'
// (other_hits from 0.7 to 0.18), and yours by distance too. What's outside is a share of ARCADE's
// levels in both Sound Modes: other planes' guns, hits and light flak of own_guns, no longer
// sim_own_guns, and their engines of own_engine, no longer sim_own_engine.
inline constexpr int kTuningFormat = 74;

// The format a tuning text says it is (its `format = N` line), or 1 if it doesn't say: files from
// before the line existed.
[[nodiscard]] int tuning_format(std::string_view text);

// The tuning file's text: the format line, then every value as `key = value`, one per line, in a
// fixed order, with a comment line per section.
//
//   format = 3
//   camera.lead_u = 40
//   flight.ceiling_u = 600
//   ground.field_max_u = 160
[[nodiscard]] std::string to_tuning(const Tuning& t);

// Reads a tuning text over `t`: keys it doesn't mention keep their current values. Each unknown
// key, bad value or value that had to be clamped into range adds a line to `errors`. Returns
// true if there were none.
bool from_tuning(std::string_view text, Tuning& t, std::string& errors);

} // namespace wof
