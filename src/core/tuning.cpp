#include "core/tuning.hpp"

#include <algorithm>
#include <array>
#include <string>

#include "core/text.hpp"

namespace wof {
namespace {

struct FloatKey {
    const char* section; // the comment line it starts, or nullptr
    const char* key;
    float& (*field)(Tuning&);
    float lo;
    float hi;
};

struct IntKey {
    const char* section;
    const char* key;
    int& (*field)(Tuning&);
    int lo;
    int hi;
};

// Every value, in the file's order. The int ranges match validate(GroundParams&).
constexpr std::array<FloatKey, 425> kFloats = {{
    {"Camera: how far ahead it looks (u), and how fast that swings round after a turn (per s)",
     "camera.lead_u", [](Tuning& t) -> float& { return t.camera.lead_u; }, 0.0f, 400.0f},
    {nullptr, "camera.lead_ease", [](Tuning& t) -> float& { return t.camera.lead_ease; }, 0.1f,
     60.0f},
    {"Flight, for every plane (each plane's speeds, climb, stall, turn, pitch rate and tank come "
     "from its real stats, below): u/s, degrees and seconds (design/flight.md, Flight)",
     "flight.gravity", [](Tuning& t) -> float& { return t.rules.flight.gravity; }, 1.0f, 1000.0f},
    {nullptr, "flight.level_power", [](Tuning& t) -> float& { return t.rules.flight.level_power; },
     0.05f, 0.9f},
    {nullptr, "flight.engine_off_glide",
     [](Tuning& t) -> float& { return t.rules.flight.engine_off_glide; }, 3.0f, 40.0f},
    {nullptr, "flight.engine_off_slow_glide",
     [](Tuning& t) -> float& { return t.rules.flight.engine_off_slow_glide; }, 1.0f, 40.0f},
    {nullptr, "flight.sink_hold_deg",
     [](Tuning& t) -> float& { return t.rules.flight.sink_hold_deg; }, 0.0f, 400.0f},
    {nullptr, "flight.sink_max_deg",
     [](Tuning& t) -> float& { return t.rules.flight.sink_max_deg; }, 0.0f, 60.0f},
    {nullptr, "flight.pitch_limit_deg",
     [](Tuning& t) -> float& { return t.rules.flight.pitch_limit_deg; }, 0.0f, 89.0f},
    {nullptr, "flight.assist_zone_deg",
     [](Tuning& t) -> float& { return t.rules.flight.assist_zone_deg; }, 0.0f, 40.0f},
    {nullptr, "flight.throttle_per_s",
     [](Tuning& t) -> float& { return t.rules.flight.throttle_per_s; }, 0.01f, 10.0f},
    {nullptr, "flight.stall_nose_deg",
     [](Tuning& t) -> float& { return t.rules.flight.stall_nose_deg; }, -89.0f, 0.0f},
    {nullptr, "flight.stall_nose_rate_deg_s",
     [](Tuning& t) -> float& { return t.rules.flight.stall_nose_rate_deg_s; }, 0.0f, 720.0f},
    {nullptr, "flight.stall_ease_s",
     [](Tuning& t) -> float& { return t.rules.flight.stall_ease_s; }, 0.0f, 10.0f},
    {nullptr, "flight.stall_fall_share",
     [](Tuning& t) -> float& { return t.rules.flight.stall_fall_share; }, 0.05f, 4.0f},
    {nullptr, "flight.stall_control",
     [](Tuning& t) -> float& { return t.rules.flight.stall_control; }, 0.0f, 1.0f},
    {nullptr, "flight.ceiling_u", [](Tuning& t) -> float& { return t.rules.flight.ceiling_u; },
     1.0f, 2000.0f},
    {nullptr, "flight.climb_fade_from",
     [](Tuning& t) -> float& { return t.rules.flight.climb_fade_from; }, 0.1f, 1.0f},
    {nullptr, "flight.height_share",
     [](Tuning& t) -> float& { return t.rules.flight.height_share; }, 0.05f, 2.0f},
    {nullptr, "flight.idle_burn", [](Tuning& t) -> float& { return t.rules.flight.idle_burn; },
     0.0f, 1.0f},
    {nullptr, "flight.bank_deg", [](Tuning& t) -> float& { return t.rules.flight.bank_deg; }, 1.0f,
     89.0f},
    {nullptr, "flight.bank_rate_deg_s",
     [](Tuning& t) -> float& { return t.rules.flight.bank_rate_deg_s; }, 1.0f, 1440.0f},
    {"Maneuver (a tight turn): turn rate times this, bank (degrees), share of speed bled off a "
     "second, roll rate times this",
     "flight.tight_turn", [](Tuning& t) -> float& { return t.rules.flight.tight_turn; }, 1.0f,
     4.0f},
    {nullptr, "flight.tight_bank_deg",
     [](Tuning& t) -> float& { return t.rules.flight.tight_bank_deg; }, 0.0f, 90.0f},
    {nullptr, "flight.tight_drag", [](Tuning& t) -> float& { return t.rules.flight.tight_drag; },
     0.0f, 2.0f},
    {nullptr, "flight.maneuver_roll",
     [](Tuning& t) -> float& { return t.rules.flight.maneuver_roll; }, 1.0f, 6.0f},
    {"Dive brakes (planes that had them): Maneuver held this far nose down locks the dive, and "
     "speed above the brakes' hold is shed at this rate",
     "flight.dive_brake_pitch_deg",
     [](Tuning& t) -> float& { return t.rules.flight.dive_brake_pitch_deg; }, 5.0f, 40.0f},
    {nullptr, "flight.dive_brake_decel",
     [](Tuning& t) -> float& { return t.rules.flight.dive_brake_decel; }, 1.0f, 500.0f},
    {"A new run starts in the air: height (u), speed (u/s), throttle (0-1)",
     "flight.start_height_u", [](Tuning& t) -> float& { return t.rules.flight.start_height_u; },
     0.0f, 2000.0f},
    {nullptr, "flight.start_speed_u_s",
     [](Tuning& t) -> float& { return t.rules.flight.start_speed_u_s; }, 0.0f, 1000.0f},
    {nullptr, "flight.start_throttle",
     [](Tuning& t) -> float& { return t.rules.flight.start_throttle; }, 0.0f, 1.0f},
    {"Edges: the warning distance from the east, west and north edges (u), and the countdown past "
     "one (s)",
     "edge.warning_u", [](Tuning& t) -> float& { return t.rules.edge.warning_u; }, 0.0f, 2000.0f},
    {nullptr, "edge.countdown_s", [](Tuning& t) -> float& { return t.rules.edge.countdown_s; },
     0.1f, 600.0f},
    {"The scale from real stats to game values (design/planes.md): u/s per mph, turn factor, u/s "
     "per ft/min of climb, dive limit and best turn speed as shares of top speed, tank s per hour "
     "of endurance, stall margin (u/s), stall warning (mph above the stall speed)",
     "scale.u_per_mph", [](Tuning& t) -> float& { return t.rules.scale.u_per_mph; }, 0.01f, 10.0f},
    {nullptr, "scale.turn_factor", [](Tuning& t) -> float& { return t.rules.scale.turn_factor; },
     0.1f, 50.0f},
    {nullptr, "scale.u_per_fpm", [](Tuning& t) -> float& { return t.rules.scale.u_per_fpm; },
     0.0001f, 1.0f},
    {nullptr, "scale.dive_factor", [](Tuning& t) -> float& { return t.rules.scale.dive_factor; },
     1.0f, 5.0f},
    {nullptr, "scale.best_turn_share",
     [](Tuning& t) -> float& { return t.rules.scale.best_turn_share; }, 0.1f, 1.0f},
    {nullptr, "scale.tank_s_per_hour",
     [](Tuning& t) -> float& { return t.rules.scale.tank_s_per_hour; }, 1.0f, 100000.0f},
    {nullptr, "scale.stall_margin_u_s",
     [](Tuning& t) -> float& { return t.rules.scale.stall_margin_u_s; }, 0.0f, 100.0f},
    {nullptr, "scale.stall_warn_mph",
     [](Tuning& t) -> float& { return t.rules.scale.stall_warn_mph; }, 0.0f, 100.0f},
    {"Calibres: damage per hit, round speed (u/s on top of the plane's), round life (s)",
     "calibre.rifle.damage", [](Tuning& t) -> float& { return t.rules.weapon.calibres[0].damage; },
     0.0f, 1000.0f},
    {nullptr, "calibre.rifle.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[0].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.rifle.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[0].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.heavy.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[1].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.heavy.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[1].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.heavy.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[1].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[2].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[2].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[2].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon40.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[3].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon40.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[3].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon40.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[3].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon23.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[4].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon23.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[4].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon23.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[4].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon30.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[5].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon30.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[5].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon30.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[5].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon30l.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[6].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon30l.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[6].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon30l.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[6].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon37.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[7].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon37.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[7].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon37.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[7].life_s; }, 0.05f, 10.0f},
    {nullptr, "calibre.cannon57.damage",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[8].damage; }, 0.0f, 1000.0f},
    {nullptr, "calibre.cannon57.speed_u_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[8].speed_u_s; }, 1.0f, 3000.0f},
    {nullptr, "calibre.cannon57.life_s",
     [](Tuning& t) -> float& { return t.rules.weapon.calibres[8].life_s; }, 0.05f, 10.0f},
    {"Weapons: where rounds start (u), plane size for hits (u), strafing reach (u), height bands "
     "(u, degrees), bombs (ripple s, drop u), a 100 lb bomb's blast (u, damage); body_half_u: a "
     "round passing further out than this strikes a wing",
     "weapon.muzzle_u", [](Tuning& t) -> float& { return t.rules.weapon.muzzle_u; }, 0.0f, 40.0f},
    {nullptr, "weapon.hit_radius_u",
     [](Tuning& t) -> float& { return t.rules.weapon.hit_radius_u; }, 0.5f, 100.0f},
    {nullptr, "weapon.body_half_u", [](Tuning& t) -> float& { return t.rules.weapon.body_half_u; },
     0.0f, 100.0f},
    {nullptr, "weapon.strafe_radius_u",
     [](Tuning& t) -> float& { return t.rules.weapon.strafe_radius_u; }, 0.0f, 100.0f},
    {nullptr, "weapon.band_forgiving_u",
     [](Tuning& t) -> float& { return t.rules.weapon.band_forgiving_u; }, 0.0f, 200.0f},
    {nullptr, "weapon.band_strict_u",
     [](Tuning& t) -> float& { return t.rules.weapon.band_strict_u; }, 0.0f, 200.0f},
    {nullptr, "weapon.autoaim_cone_deg",
     [](Tuning& t) -> float& { return t.rules.weapon.autoaim_cone_deg; }, 0.0f, 90.0f},
    {nullptr, "weapon.autoaim_height_u",
     [](Tuning& t) -> float& { return t.rules.weapon.autoaim_height_u; }, 0.0f, 500.0f},
    {nullptr, "weapon.bomb_interval_s",
     [](Tuning& t) -> float& { return t.rules.weapon.bomb_interval_s; }, 0.02f, 10.0f},
    {nullptr, "weapon.bomb_drop_u", [](Tuning& t) -> float& { return t.rules.weapon.bomb_drop_u; },
     0.0f, 20.0f},
    {nullptr, "weapon.blast_radius_u",
     [](Tuning& t) -> float& { return t.rules.weapon.blast_radius_u; }, 0.0f, 500.0f},
    {nullptr, "weapon.blast_damage",
     [](Tuning& t) -> float& { return t.rules.weapon.blast_damage; }, 0.0f, 10000.0f},
    {"Practice targets: drone speed (u/s), ground target size (u)", "targets.drone_speed_u_s",
     [](Tuning& t) -> float& { return t.rules.targets.drone_speed_u_s; }, 0.0f, 600.0f},
    {nullptr, "targets.ground_radius_u",
     [](Tuning& t) -> float& { return t.rules.targets.ground_radius_u; }, 1.0f, 200.0f},
    {"Looks: the ground's zoom at 30,000 ft (look.zoom_height_u) and at the top",
     "look.zoom_at_ceiling", [](Tuning& t) -> float& { return t.look.zoom_at_ceiling; }, 0.1f,
     1.0f},
    {nullptr, "look.zoom_height_u", [](Tuning& t) -> float& { return t.look.zoom_height_u; }, 1.0f,
     2000.0f},
    {nullptr, "look.zoom_at_top", [](Tuning& t) -> float& { return t.look.zoom_at_top; }, 0.1f,
     1.0f},
    {"The dashboard's needle wag: the sway's width at a needle's tip flat out (pixels) and its "
     "main "
     "wave (times a second), how much of it comes from the engine's revs (the rest from airspeed) "
     "and the speed that gives airspeed's whole share (mph); how far a needle swings past a new "
     "reading (share of the change) and how soon it settles (s); the slip ball's slide while the "
     "turn changes (s of the turn needle's travel)",
     "look.wag_quiver_px", [](Tuning& t) -> float& { return t.look.wag.quiver_px; }, 0.0f, 6.0f},
    {nullptr, "look.wag_quiver_hz", [](Tuning& t) -> float& { return t.look.wag.quiver_hz; }, 0.1f,
     20.0f},
    {nullptr, "look.wag_rpm_share", [](Tuning& t) -> float& { return t.look.wag.rpm_share; }, 0.0f,
     1.0f},
    {nullptr, "look.wag_full_mph", [](Tuning& t) -> float& { return t.look.wag.full_mph; }, 1.0f,
     2000.0f},
    {nullptr, "look.wag_overshoot", [](Tuning& t) -> float& { return t.look.wag.overshoot; }, 0.0f,
     0.9f},
    {nullptr, "look.wag_settle_s", [](Tuning& t) -> float& { return t.look.wag.settle_s; }, 0.05f,
     5.0f},
    {nullptr, "look.wag_ball_kick", [](Tuning& t) -> float& { return t.look.wag.ball_kick; }, 0.0f,
     2.0f},
    {"The FUEL lamp's blink for a fuel leak (times a second): at the smallest leak, and at the "
     "worst",
     "look.fuel_blink_slow_hz", [](Tuning& t) -> float& { return t.look.fuel_blink_slow_hz; }, 0.1f,
     30.0f},
    {nullptr, "look.fuel_blink_fast_hz",
     [](Tuning& t) -> float& { return t.look.fuel_blink_fast_hz; }, 0.1f, 30.0f},
    {"How long a 100 lb bomb is drawn (pixels): its real size against the planes is 3.5. Heavier "
     "ones scale with the cube root of their weight. No bomb is drawn shorter than the second, at "
     "any size, so small and far ones stay visible",
     "look.bomb_px", [](Tuning& t) -> float& { return t.look.bomb_px; }, 2.0f, 24.0f},
    {nullptr, "look.bomb_min_px", [](Tuning& t) -> float& { return t.look.bomb_min_px; }, 1.0f,
     12.0f},
    {"How many bomb craters a sortie keeps at once; past it the oldest fade away",
     "look.crater_max", [](Tuning& t) -> float& { return t.look.crater_max; }, 1.0f, 500.0f},
    {"Crash sites: how many a sortie keeps at once (past it the oldest fade away); the crash "
     "angles (degrees nose-down) that split the wrecks' looks: steeper than the first a scrap "
     "pile, shallower than the second scratched up, torn up between (the second is kept below "
     "the first)",
     "look.wreck_max", [](Tuning& t) -> float& { return t.look.wreck_max; }, 1.0f, 200.0f},
    {nullptr, "look.wreck_steep_deg", [](Tuning& t) -> float& { return t.look.wreck_steep_deg; },
     20.0f, 89.0f},
    {nullptr, "look.wreck_shallow_deg",
     [](Tuning& t) -> float& { return t.look.wreck_shallow_deg; }, 1.0f, 45.0f},
    {"A wreck's fire and smoke: how long it burns (s, charring to a burnt shell meanwhile), the "
     "last part of that in which the flames die down (s, kept within the burn); how long its "
     "smoke column stands (s), the share of its height it lowers to once the fire is out, and "
     "how long it takes to come down (s)",
     "look.wreck_fire_s", [](Tuning& t) -> float& { return t.look.wreck_fx.fire_s; }, 10.0f,
     900.0f},
    {nullptr, "look.wreck_dying_s", [](Tuning& t) -> float& { return t.look.wreck_fx.dying_s; },
     1.0f, 600.0f},
    {nullptr, "look.wreck_smoke_s", [](Tuning& t) -> float& { return t.look.wreck_fx.smoke_s; },
     10.0f, 1800.0f},
    {nullptr, "look.wreck_smoke_late_share",
     [](Tuning& t) -> float& { return t.look.wreck_fx.smoke_late_share; }, 0.1f, 1.0f},
    {nullptr, "look.wreck_smoke_lower_s",
     [](Tuning& t) -> float& { return t.look.wreck_fx.smoke_lower_s; }, 0.5f, 120.0f},
    {"The death screen waits this long after a crash of yours (s), the battle going on, so you see "
     "your plane burning on the ground",
     "look.death_wait_s", [](Tuning& t) -> float& { return t.look.death_wait_s; }, 0.0f, 10.0f},
    {"The targeting aid's height chevrons reach the ends of a plane's sides at this height apart "
     "(u; 100 is about 5,000 ft)",
     "look.height_aid_full_u", [](Tuning& t) -> float& { return t.look.height_aid_full_u; }, 10.0f,
     1300.0f},
    {"Base visits (the runway's cooldown is a game rule): each bomber through adds this to a "
     "closed runway (s); the strip warns this many seconds' flying out; the SOS escort arrives "
     "after (s) and stays after an SOS take-off (s), appearing this far south (u), and goes for "
     "enemies this near you (u); you take off this far north of the edge (u)",
     "base.bomber_delay_s", [](Tuning& t) -> float& { return t.rules.base.bomber_delay_s; }, 0.0f,
     600.0f},
    {nullptr, "base.warning_s", [](Tuning& t) -> float& { return t.rules.base.warning_s; }, 0.0f,
     600.0f},
    {nullptr, "base.sos_escort_s", [](Tuning& t) -> float& { return t.rules.base.sos_escort_s; },
     0.0f, 600.0f},
    {nullptr, "base.escort_after_s",
     [](Tuning& t) -> float& { return t.rules.base.escort_after_s; }, 0.0f, 600.0f},
    {nullptr, "base.escort_behind_u",
     [](Tuning& t) -> float& { return t.rules.base.escort_behind_u; }, 0.0f, 5000.0f},
    {nullptr, "base.cover_range_u", [](Tuning& t) -> float& { return t.rules.base.cover_range_u; },
     0.0f, 10000.0f},
    {nullptr, "base.takeoff_u", [](Tuning& t) -> float& { return t.rules.base.takeoff_u; }, 10.0f,
     5000.0f},
    {"Multiplayer (design/multiplayer.md; the time at base, the respawn and the SOS vote are game "
     "rules): each player after the first adds this share to a wave, take-off spots this far "
     "apart across and back (u), and the lobby's countdown (s)",
     "mp.wave_per_player", [](Tuning& t) -> float& { return t.rules.mp.wave_per_player; }, 0.0f,
     4.0f},
    {nullptr, "mp.formation_right_u",
     [](Tuning& t) -> float& { return t.rules.mp.formation_right_u; }, 20.0f, 500.0f},
    {nullptr, "mp.formation_back_u",
     [](Tuning& t) -> float& { return t.rules.mp.formation_back_u; }, 0.0f, 500.0f},
    {nullptr, "mp.countdown_s", [](Tuning& t) -> float& { return t.rules.mp.countdown_s; }, 0.0f,
     60.0f},
    {"The skill ladder (#432, design/skill.md), at levels 1, 4, 7 and 10, in a straight line "
     "between: "
     "shooting: how far off its aim can be (degrees)",
     "skill.aim_deg_1", [](Tuning& t) -> float& { return t.rules.skill.aim_deg[0]; }, 0.0f, 45.0f},
    {nullptr, "skill.aim_deg_4", [](Tuning& t) -> float& { return t.rules.skill.aim_deg[1]; }, 0.0f,
     45.0f},
    {nullptr, "skill.aim_deg_7", [](Tuning& t) -> float& { return t.rules.skill.aim_deg[2]; }, 0.0f,
     45.0f},
    {nullptr, "skill.aim_deg_10", [](Tuning& t) -> float& { return t.rules.skill.aim_deg[3]; },
     0.0f, 45.0f},
    {"Skill: how often it looks at its target again (s)", "skill.reaction_s_1",
     [](Tuning& t) -> float& { return t.rules.skill.reaction_s[0]; }, 0.02f, 2.0f},
    {nullptr, "skill.reaction_s_4", [](Tuning& t) -> float& { return t.rules.skill.reaction_s[1]; },
     0.02f, 2.0f},
    {nullptr, "skill.reaction_s_7", [](Tuning& t) -> float& { return t.rules.skill.reaction_s[2]; },
     0.02f, 2.0f},
    {nullptr, "skill.reaction_s_10",
     [](Tuning& t) -> float& { return t.rules.skill.reaction_s[3]; }, 0.02f, 2.0f},
    {"Skill: the share of its looks in which it reads its shot right, firing only when it would "
     "hit",
     "skill.judge_1", [](Tuning& t) -> float& { return t.rules.skill.judge[0]; }, 0.0f, 1.0f},
    {nullptr, "skill.judge_4", [](Tuning& t) -> float& { return t.rules.skill.judge[1]; }, 0.0f,
     1.0f},
    {nullptr, "skill.judge_7", [](Tuning& t) -> float& { return t.rules.skill.judge[2]; }, 0.0f,
     1.0f},
    {nullptr, "skill.judge_10", [](Tuning& t) -> float& { return t.rules.skill.judge[3]; }, 0.0f,
     1.0f},
    {"Skill: misreading its shot, it fires with its nose within this of where its own aim says "
     "(degrees)",
     "skill.think_deg", [](Tuning& t) -> float& { return t.rules.skill.think_deg; }, 0.0f, 45.0f},
    {"Skill: flying: the share of a full turn it dares", "skill.turn_1",
     [](Tuning& t) -> float& { return t.rules.skill.turn[0]; }, 0.1f, 1.0f},
    {nullptr, "skill.turn_4", [](Tuning& t) -> float& { return t.rules.skill.turn[1]; }, 0.1f,
     1.0f},
    {nullptr, "skill.turn_7", [](Tuning& t) -> float& { return t.rules.skill.turn[2]; }, 0.1f,
     1.0f},
    {nullptr, "skill.turn_10", [](Tuning& t) -> float& { return t.rules.skill.turn[3]; }, 0.1f,
     1.0f},
    {"Skill: how far behind its target it starts to ease off, rather than overshoot (u)",
     "skill.ease_u_1", [](Tuning& t) -> float& { return t.rules.skill.ease_u[0]; }, 0.0f, 1000.0f},
    {nullptr, "skill.ease_u_4", [](Tuning& t) -> float& { return t.rules.skill.ease_u[1]; }, 0.0f,
     1000.0f},
    {nullptr, "skill.ease_u_7", [](Tuning& t) -> float& { return t.rules.skill.ease_u[2]; }, 0.0f,
     1000.0f},
    {nullptr, "skill.ease_u_10", [](Tuning& t) -> float& { return t.rules.skill.ease_u[3]; }, 0.0f,
     1000.0f},
    {"Skill: how well it turns with a target in its guns' reach, rather than after it (0 to 1)",
     "skill.track_1", [](Tuning& t) -> float& { return t.rules.skill.track[0]; }, 0.0f, 1.0f},
    {nullptr, "skill.track_4", [](Tuning& t) -> float& { return t.rules.skill.track[1]; }, 0.0f,
     1.0f},
    {nullptr, "skill.track_7", [](Tuning& t) -> float& { return t.rules.skill.track[2]; }, 0.0f,
     1.0f},
    {nullptr, "skill.track_10", [](Tuning& t) -> float& { return t.rules.skill.track[3]; }, 0.0f,
     1.0f},
    {"Skill: bots' Maneuver, held while the turn wanted is past this (degrees)",
     "skill.maneuver_deg_1", [](Tuning& t) -> float& { return t.rules.skill.maneuver_deg[0]; },
     0.0f, 180.0f},
    {nullptr, "skill.maneuver_deg_4",
     [](Tuning& t) -> float& { return t.rules.skill.maneuver_deg[1]; }, 0.0f, 180.0f},
    {nullptr, "skill.maneuver_deg_7",
     [](Tuning& t) -> float& { return t.rules.skill.maneuver_deg[2]; }, 0.0f, 180.0f},
    {nullptr, "skill.maneuver_deg_10",
     [](Tuning& t) -> float& { return t.rules.skill.maneuver_deg[3]; }, 0.0f, 180.0f},
    {"Skill: Maneuver let go below this times the stall speed in a full Maneuver turn",
     "skill.speed_margin_1", [](Tuning& t) -> float& { return t.rules.skill.speed_margin[0]; },
     0.5f, 3.0f},
    {nullptr, "skill.speed_margin_4",
     [](Tuning& t) -> float& { return t.rules.skill.speed_margin[1]; }, 0.5f, 3.0f},
    {nullptr, "skill.speed_margin_7",
     [](Tuning& t) -> float& { return t.rules.skill.speed_margin[2]; }, 0.5f, 3.0f},
    {nullptr, "skill.speed_margin_10",
     [](Tuning& t) -> float& { return t.rules.skill.speed_margin[3]; }, 0.5f, 3.0f},
    {"Skill: so slow, the nose at least this far down to win speed back (degrees)",
     "skill.regain_deg_1", [](Tuning& t) -> float& { return t.rules.skill.regain_deg[0]; }, 0.0f,
     30.0f},
    {nullptr, "skill.regain_deg_4", [](Tuning& t) -> float& { return t.rules.skill.regain_deg[1]; },
     0.0f, 30.0f},
    {nullptr, "skill.regain_deg_7", [](Tuning& t) -> float& { return t.rules.skill.regain_deg[2]; },
     0.0f, 30.0f},
    {nullptr, "skill.regain_deg_10",
     [](Tuning& t) -> float& { return t.rules.skill.regain_deg[3]; }, 0.0f, 30.0f},
    {"Skill: a stalemate, circling its target this long without a shot, and it gets out (s): "
     "slowing "
     "and pulling past this (degrees) for this long to cut inside, then nose this far down "
     "(degrees) "
     "for this long to win speed back, by turns",
     "skill.stale_s_1", [](Tuning& t) -> float& { return t.rules.skill.stale_s[0]; }, 0.0f, 600.0f},
    {nullptr, "skill.stale_s_4", [](Tuning& t) -> float& { return t.rules.skill.stale_s[1]; }, 0.0f,
     600.0f},
    {nullptr, "skill.stale_s_7", [](Tuning& t) -> float& { return t.rules.skill.stale_s[2]; }, 0.0f,
     600.0f},
    {nullptr, "skill.stale_s_10", [](Tuning& t) -> float& { return t.rules.skill.stale_s[3]; },
     0.0f, 600.0f},
    {nullptr, "skill.cut_in_deg", [](Tuning& t) -> float& { return t.rules.skill.cut_in_deg; },
     0.0f, 90.0f},
    {nullptr, "skill.cut_in_s", [](Tuning& t) -> float& { return t.rules.skill.cut_in_s; }, 0.0f,
     30.0f},
    {nullptr, "skill.speed_up_deg", [](Tuning& t) -> float& { return t.rules.skill.speed_up_deg; },
     0.0f, 45.0f},
    {nullptr, "skill.speed_up_s", [](Tuning& t) -> float& { return t.rules.skill.speed_up_s; },
     0.0f, 30.0f},
    {"Skill: choosing: the share of its picks made well, else it takes the nearest enemy",
     "skill.choice_1", [](Tuning& t) -> float& { return t.rules.skill.choice[0]; }, 0.0f, 1.0f},
    {nullptr, "skill.choice_4", [](Tuning& t) -> float& { return t.rules.skill.choice[1]; }, 0.0f,
     1.0f},
    {nullptr, "skill.choice_7", [](Tuning& t) -> float& { return t.rules.skill.choice[2]; }, 0.0f,
     1.0f},
    {nullptr, "skill.choice_10", [](Tuning& t) -> float& { return t.rules.skill.choice[3]; }, 0.0f,
     1.0f},
    {"Skill: how long it chases without a shot before it tries another enemy (s)",
     "skill.chase_s_1", [](Tuning& t) -> float& { return t.rules.skill.chase_s[0]; }, 0.0f, 600.0f},
    {nullptr, "skill.chase_s_4", [](Tuning& t) -> float& { return t.rules.skill.chase_s[1]; }, 0.0f,
     600.0f},
    {nullptr, "skill.chase_s_7", [](Tuning& t) -> float& { return t.rules.skill.chase_s[2]; }, 0.0f,
     600.0f},
    {nullptr, "skill.chase_s_10", [](Tuning& t) -> float& { return t.rules.skill.chase_s[3]; },
     0.0f, 600.0f},
    {"Skill: how long an enemy attacks the player it guards before it goes to help (s)",
     "skill.help_s_1", [](Tuning& t) -> float& { return t.rules.skill.help_s[0]; }, 0.0f, 30.0f},
    {nullptr, "skill.help_s_4", [](Tuning& t) -> float& { return t.rules.skill.help_s[1]; }, 0.0f,
     30.0f},
    {nullptr, "skill.help_s_7", [](Tuning& t) -> float& { return t.rules.skill.help_s[2]; }, 0.0f,
     30.0f},
    {nullptr, "skill.help_s_10", [](Tuning& t) -> float& { return t.rules.skill.help_s[3]; }, 0.0f,
     30.0f},
    {"Skill: how long an enemy is on its own tail before it notices (s)", "skill.notice_s_1",
     [](Tuning& t) -> float& { return t.rules.skill.notice_s[0]; }, 0.0f, 10.0f},
    {nullptr, "skill.notice_s_4", [](Tuning& t) -> float& { return t.rules.skill.notice_s[1]; },
     0.0f, 10.0f},
    {nullptr, "skill.notice_s_7", [](Tuning& t) -> float& { return t.rules.skill.notice_s[2]; },
     0.0f, 10.0f},
    {nullptr, "skill.notice_s_10", [](Tuning& t) -> float& { return t.rules.skill.notice_s[3]; },
     0.0f, 10.0f},
    {"Skill: how long an enemy presses an attack before it breaks off (s), and flies clear "
     "for (s); and misreading its shot, it fires with its nose within this of its own aim "
     "(degrees)",
     "skill.press_s_1", [](Tuning& t) -> float& { return t.rules.skill.press_s[0]; }, 0.0f, 600.0f},
    {nullptr, "skill.press_s_4", [](Tuning& t) -> float& { return t.rules.skill.press_s[1]; }, 0.0f,
     600.0f},
    {nullptr, "skill.press_s_7", [](Tuning& t) -> float& { return t.rules.skill.press_s[2]; }, 0.0f,
     600.0f},
    {nullptr, "skill.press_s_10", [](Tuning& t) -> float& { return t.rules.skill.press_s[3]; },
     0.0f, 600.0f},
    {nullptr, "skill.clear_s", [](Tuning& t) -> float& { return t.rules.skill.clear_s; }, 0.0f,
     60.0f},
    {nullptr, "skill.enemy_cone_deg",
     [](Tuning& t) -> float& { return t.rules.skill.enemy_cone_deg; }, 0.0f, 45.0f},
    {"Skill: an enemy plane type's pilots start at level 1 and rise this much a wave, each up to "
     "this "
     "much above or below that",
     "skill.wave_step", [](Tuning& t) -> float& { return t.rules.skill.wave_step; }, 0.0f, 9.0f},
    {nullptr, "skill.wave_mix", [](Tuning& t) -> float& { return t.rules.skill.wave_mix; }, 0.0f,
     9.0f},
    {"Bots (#361, design/bots_and_rules.md): each skill's level on the skill ladder (#432), 1 to "
     "10; and \"low\", when a bot goes home to land: fuel under this share, or hit points under "
     "this "
     "share",
     "bots.rookie_level", [](Tuning& t) -> float& { return t.rules.bots.level[0]; }, 1.0f, 10.0f},
    {nullptr, "bots.seasoned_level", [](Tuning& t) -> float& { return t.rules.bots.level[1]; },
     1.0f, 10.0f},
    {nullptr, "bots.veteran_level", [](Tuning& t) -> float& { return t.rules.bots.level[2]; }, 1.0f,
     10.0f},
    {nullptr, "bots.ace_level", [](Tuning& t) -> float& { return t.rules.bots.level[3]; }, 1.0f,
     10.0f},
    {nullptr, "bots.low_fuel", [](Tuning& t) -> float& { return t.rules.bots.low_fuel; }, 0.0f,
     1.0f},
    {nullptr, "bots.low_hp", [](Tuning& t) -> float& { return t.rules.bots.low_hp; }, 0.0f, 1.0f},
    {"Bots' flying: a wingman's station, this far out per place, this far behind and this much "
     "further behind per place out (u); with no player flying, circling over the base this far "
     "north of the south edge (u), round it within this (u), at this share of top level speed",
     "bots.wing_right_u", [](Tuning& t) -> float& { return t.rules.bots.wing_right_u; }, 20.0f,
     500.0f},
    {nullptr, "bots.wing_back_u", [](Tuning& t) -> float& { return t.rules.bots.wing_back_u; },
     0.0f, 500.0f},
    {nullptr, "bots.wing_back_step_u",
     [](Tuning& t) -> float& { return t.rules.bots.wing_back_step_u; }, 0.0f, 500.0f},
    {nullptr, "bots.base_circle_u", [](Tuning& t) -> float& { return t.rules.bots.base_circle_u; },
     100.0f, 10000.0f},
    {nullptr, "bots.circle_round_u",
     [](Tuning& t) -> float& { return t.rules.bots.circle_round_u; }, 50.0f, 5000.0f},
    {nullptr, "bots.circle_speed", [](Tuning& t) -> float& { return t.rules.bots.circle_speed; },
     0.3f, 1.0f},
    {"Bots' SOS: a bot's call that lapsed or was turned down, and it waits this long to call again "
     "(s)",
     "bots.sos_retry_s", [](Tuning& t) -> float& { return t.rules.bots.sos_retry_s; }, 0.0f,
     600.0f},
    {"Bots' targets (#375): an enemy is attacking a plane within this of it (u), its nose within "
     "this of it (degrees); a Hunter lets its target go past this (u), a Wingman past this share "
     "of the cover range from its player; each degree off the nose counts this far when picking "
     "the best shot (u); a break from an enemy on its tail lasts this long (s)",
     "bots.attack_u", [](Tuning& t) -> float& { return t.rules.bots.attack_u; }, 50.0f, 5000.0f},
    {nullptr, "bots.attack_deg", [](Tuning& t) -> float& { return t.rules.bots.attack_deg; }, 1.0f,
     90.0f},
    {nullptr, "bots.drop_u", [](Tuning& t) -> float& { return t.rules.bots.drop_u; }, 100.0f,
     20000.0f},
    {nullptr, "bots.wing_drop_share",
     [](Tuning& t) -> float& { return t.rules.bots.wing_drop_share; }, 1.0f, 5.0f},
    {nullptr, "bots.pick_turn_u", [](Tuning& t) -> float& { return t.rules.bots.pick_turn_u; },
     0.0f, 100.0f},
    {nullptr, "bots.break_s", [](Tuning& t) -> float& { return t.rules.bots.break_s; }, 0.0f,
     10.0f},
    {"Bots' tail (#375): an enemy attacking a bot from within this of its tail is on its tail "
     "(degrees)",
     "bots.tail_deg", [](Tuning& t) -> float& { return t.rules.bots.tail_deg; }, 10.0f, 120.0f},
    {"Bots finish their shot (#375): with their target in reach and within this of the nose "
     "(degrees), they break from an enemy on their tail only once the shot is over",
     "bots.shot_deg", [](Tuning& t) -> float& { return t.rules.bots.shot_deg; }, 0.0f, 90.0f},
    {"Bots' collisions (#375): every bot looks this share of ai.avoid_s ahead, whatever its skill",
     "bots.avoid_share", [](Tuning& t) -> float& { return t.rules.bots.avoid_share; }, 0.0f, 1.0f},
    {"Network: a player silent this long drops out (s)", "net.timeout_s",
     [](Tuning& t) -> float& { return t.net.timeout_s; }, 1.0f, 120.0f},
    {"Cockpit damage: a mark for each of this share of your hit points lost; the share of marks "
     "that crack a gauge; from this damage the panel tears rather than holes; a cracked gauge's "
     "faults worsen at these two",
     "cockpit.mark_step", [](Tuning& t) -> float& { return t.cockpit.mark_step; }, 0.01f, 1.0f},
    {nullptr, "cockpit.gauge_share", [](Tuning& t) -> float& { return t.cockpit.gauge_share; },
     0.0f, 1.0f},
    {nullptr, "cockpit.tear_share", [](Tuning& t) -> float& { return t.cockpit.tear_share; }, 0.0f,
     1.0f},
    {nullptr, "cockpit.second_share", [](Tuning& t) -> float& { return t.cockpit.second_share; },
     0.0f, 1.0f},
    {nullptr, "cockpit.third_share", [](Tuning& t) -> float& { return t.cockpit.third_share; },
     0.0f, 1.0f},
    {nullptr, "cockpit.diagram_share", [](Tuning& t) -> float& { return t.cockpit.diagram_share; },
     0.0f, 1.0f},
    {"Mission intro (#233): the wait before your plane appears (s), the dashboard's slide up (s), "
     "the damage diagram's flicker and the needles' swing (s), the title's fade (s), and how "
     "bright "
     "the diagram is while dark",
     "intro.delay_s", [](Tuning& t) -> float& { return t.intro.delay_s; }, 0.0f, 10.0f},
    {nullptr, "intro.slide_s", [](Tuning& t) -> float& { return t.intro.slide_s; }, 0.0f, 5.0f},
    {nullptr, "intro.flicker_s", [](Tuning& t) -> float& { return t.intro.flicker_s; }, 0.0f, 5.0f},
    {nullptr, "intro.swing_s", [](Tuning& t) -> float& { return t.intro.swing_s; }, 0.0f, 5.0f},
    {nullptr, "intro.title_fade_s", [](Tuning& t) -> float& { return t.intro.title_fade_s; }, 0.0f,
     5.0f},
    {nullptr, "intro.dark_share", [](Tuning& t) -> float& { return t.intro.dark_share; }, 0.0f,
     1.0f},
    {"The co-op opening (design/multiplayer.md): the formation's fly-in (s, timed for the "
     "furthest view) and the camera's glide from the leader to your plane (s)",
     "intro.co_op_fly_in_s", [](Tuning& t) -> float& { return t.intro.co_op_fly_in_s; }, 0.0f,
     20.0f},
    {nullptr, "intro.co_op_glide_s", [](Tuning& t) -> float& { return t.intro.co_op_glide_s; },
     0.0f, 5.0f},
    {"Sound (#210, design/sound.md): a sound this far away is half as loud (u), and none is heard "
     "from this far (u); each u of height apart counts as this many u of distance; Doppler's "
     "strength (1 as real) and the speed of sound (u/s); the sound board's muffle starts at this "
     "share and takes up to this many octaves off; a sound at the screen's edge pans this share of "
     "the way",
     "sound.falloff_u", [](Tuning& t) -> float& { return t.sound.falloff_u; }, 10.0f, 20000.0f},
    {nullptr, "sound.range_u", [](Tuning& t) -> float& { return t.sound.range_u; }, 100.0f,
     40000.0f},
    {nullptr, "sound.height_factor", [](Tuning& t) -> float& { return t.sound.height_factor; },
     0.0f, 50.0f},
    {nullptr, "sound.doppler", [](Tuning& t) -> float& { return t.sound.doppler; }, 0.0f, 2.0f},
    {nullptr, "sound.speed_u_s", [](Tuning& t) -> float& { return t.sound.sound_speed_u_s; }, 50.0f,
     5000.0f},
    {nullptr, "sound.muffle_from", [](Tuning& t) -> float& { return t.sound.muffle_from; }, 0.0f,
     0.95f},
    {nullptr, "sound.muffle_depth", [](Tuning& t) -> float& { return t.sound.muffle_depth; }, 0.0f,
     10.0f},
    {nullptr, "sound.pan_edge", [](Tuning& t) -> float& { return t.sound.pan_edge; }, 0.0f, 1.0f},
    {"A twin's second engine runs this share faster than its first, so the two beat (#407)",
     "sound.twin_detune", [](Tuning& t) -> float& { return t.sound.twin_detune; }, 0.0f, 0.05f},
    {"Your own engine in flight: the steady bed under the fight, heard from the cockpit at this "
     "gain (#407)",
     "sound.own_engine", [](Tuning& t) -> float& { return t.sound.own_engine; }, 0.0f, 2.0f},
    {"Sound Mode's SIMULATION, from your cockpit (#407): the outside through a closed canopy, a "
     "low-pass at this cutoff (Hz) and at this share of its loudness; through an open cockpit, the "
     "same; your own engine's gain",
     "sound.canopy_hz", [](Tuning& t) -> float& { return t.sound.canopy_hz; }, 100.0f, 20000.0f},
    {nullptr, "sound.canopy_gain", [](Tuning& t) -> float& { return t.sound.canopy_gain; }, 0.0f,
     1.0f},
    {nullptr, "sound.open_cockpit_hz", [](Tuning& t) -> float& { return t.sound.open_cockpit_hz; },
     100.0f, 20000.0f},
    {nullptr, "sound.open_cockpit_gain",
     [](Tuning& t) -> float& { return t.sound.open_cockpit_gain; }, 0.0f, 1.0f},
    {nullptr, "sound.sim_own_engine", [](Tuning& t) -> float& { return t.sound.sim_own_engine; },
     0.0f, 2.0f},
    {"And your own engine through your cockpit in SIMULATION, as loud: a low-pass at this cutoff "
     "(Hz) under a closed canopy, and at this one in an open cockpit",
     "sound.sim_own_canopy_hz", [](Tuning& t) -> float& { return t.sound.sim_own_canopy_hz; },
     100.0f, 20000.0f},
    {nullptr, "sound.sim_own_open_cockpit_hz",
     [](Tuning& t) -> float& { return t.sound.sim_own_open_cockpit_hz; }, 100.0f, 20000.0f},
    {"Every engine's high-cut, all together: each engine recipe's `highcut` times this (1 as "
     "written, 2 an octave brighter, 0.5 an octave duller; none past 20000 Hz)",
     "sound.engine_highcut", [](Tuning& t) -> float& { return t.sound.engine_highcut; }, 0.125f,
     8.0f},
    {"Your own guns (#408): their loudness in ARCADE, unmuffled, and in SIMULATION, through your "
     "cockpit; your own gunner's, as a share of theirs in either",
     "sound.own_guns", [](Tuning& t) -> float& { return t.sound.own_guns; }, 0.0f, 2.0f},
    {nullptr, "sound.sim_own_guns", [](Tuning& t) -> float& { return t.sound.sim_own_guns; }, 0.0f,
     2.0f},
    {nullptr, "sound.own_gunner", [](Tuning& t) -> float& { return t.sound.own_gunner; }, 0.0f,
     2.0f},
    {"Other planes' guns (#408): their loudness as a share of sound.own_guns, in either Sound "
     "Mode; and the air's low-pass (Hz) at sound.range_u, open up to sound.falloff_u, so a far gun "
     "is a thud",
     "sound.other_guns", [](Tuning& t) -> float& { return t.sound.other_guns; }, 0.0f, 2.0f},
    {"The balance (#455, design/sound.md): another plane's engine right beside you, as a share of "
     "sound.own_engine, in either Sound Mode; how much louder than that all of theirs together can "
     "be (dB; 20: no ceiling to speak of); how far apart the lightest guns and the heaviest are "
     "(dB; the Hurricane I's stay as they are); and how much louder than one plane's all the "
     "others' guns together can be (dB)",
     "sound.other_engines", [](Tuning& t) -> float& { return t.sound.other_engines; }, 0.0f, 3.0f},
    {nullptr, "sound.engine_crowd_db", [](Tuning& t) -> float& { return t.sound.engine_crowd_db; },
     0.0f, 20.0f},
    {nullptr, "sound.gun_range_db", [](Tuning& t) -> float& { return t.sound.gun_range_db; }, 0.0f,
     12.0f},
    {nullptr, "sound.gun_crowd_db", [](Tuning& t) -> float& { return t.sound.gun_crowd_db; }, 0.0f,
     20.0f},
    {nullptr, "sound.gun_far_hz", [](Tuning& t) -> float& { return t.sound.gun_far_hz; }, 100.0f,
     20000.0f},
    {"Hits (#408): on your plane, their loudness as a share of your own guns' in the Sound Mode; "
     "yours on another plane, and others', as a share of sound.own_guns in either, then by "
     "distance",
     "sound.hits_on_you", [](Tuning& t) -> float& { return t.sound.hits_on_you; }, 0.0f, 2.0f},
    {nullptr, "sound.your_hits", [](Tuning& t) -> float& { return t.sound.your_hits; }, 0.0f, 2.0f},
    {nullptr, "sound.other_hits", [](Tuning& t) -> float& { return t.sound.other_hits; }, 0.0f,
     2.0f},
    {"Bombs (#409), yours too, each then by distance alone: how loud a blast is (1: a 500 lb bomb "
     "1,000 ft below you about as loud as eight Brownings of yours in ARCADE); and the rush of "
     "air over one falling",
     "sound.blasts", [](Tuning& t) -> float& { return t.sound.blasts; }, 0.0f, 2.0f},
    {nullptr, "sound.whistles", [](Tuning& t) -> float& { return t.sound.whistles; }, 0.0f, 2.0f},
    {"The air's low-pass on bombs (Hz) at sound.falloff_u, an octave lower for each doubling of "
     "the "
     "distance, so a far blast only thuds",
     "sound.blast_far_hz", [](Tuning& t) -> float& { return t.sound.blast_far_hz; }, 100.0f,
     20000.0f},
    {"Crashes (#409): how loud another plane's is, by its weight and its distance (1: a big "
     "bomber's "
     "about as loud as a 500 lb bomb as far off), and your own, never by distance; two planes "
     "colliding in the air, and you with one; how long a shallow crash slides (s), all but level "
     "and at look.wreck_shallow_deg; and how long the other effects take to fade as the death "
     "screen comes up, after your crash or leaving the battle area (s)",
     "sound.crashes", [](Tuning& t) -> float& { return t.sound.crashes; }, 0.0f, 2.0f},
    {nullptr, "sound.own_crash", [](Tuning& t) -> float& { return t.sound.own_crash; }, 0.0f, 2.0f},
    {nullptr, "sound.collisions", [](Tuning& t) -> float& { return t.sound.collisions; }, 0.0f,
     2.0f},
    {nullptr, "sound.own_collision", [](Tuning& t) -> float& { return t.sound.own_collision; },
     0.0f, 2.0f},
    {nullptr, "sound.slide_long_s", [](Tuning& t) -> float& { return t.sound.slide_long_s; }, 0.3f,
     3.0f},
    {nullptr, "sound.slide_short_s", [](Tuning& t) -> float& { return t.sound.slide_short_s; },
     0.3f, 3.0f},
    {nullptr, "sound.death_fade_s", [](Tuning& t) -> float& { return t.sound.death_fade_s; }, 0.0f,
     5.0f},
    {"Hurt engines (#410, design/sound_blasts.md, Engines): the share of its firings one all but "
     "dead misses; how loud its metal knock is (1: as made); how long it takes to die shot out and "
     "burnt out, and how long the last of its fuel or a ruptured tank sputters (s); how much it "
     "backfires as it sputters and coughs (2: as made; 1: a third fewer, 3 dB softer; 0: "
     "never); and how far over its rated revs a falling plane's good engine races in a full dive "
     "(a share)",
     "sound.engine_miss", [](Tuning& t) -> float& { return t.sound.engine_miss; }, 0.0f, 0.9f},
    {nullptr, "sound.engine_knock", [](Tuning& t) -> float& { return t.sound.engine_knock; }, 0.0f,
     2.0f},
    {nullptr, "sound.shot_out_s", [](Tuning& t) -> float& { return t.sound.shot_out_s; }, 0.2f,
     10.0f},
    {nullptr, "sound.burnt_out_s", [](Tuning& t) -> float& { return t.sound.burnt_out_s; }, 0.2f,
     10.0f},
    {nullptr, "sound.sputter_s", [](Tuning& t) -> float& { return t.sound.sputter_s; }, 0.2f,
     10.0f},
    {nullptr, "sound.backfire", [](Tuning& t) -> float& { return t.sound.backfire; }, 0.0f, 3.0f},
    {nullptr, "sound.howl_over", [](Tuning& t) -> float& { return t.sound.howl_over; }, 0.0f, 0.5f},
    {"Gliding with no engine (#410): how loud the propeller turning in the wind is, and how fast "
     "it turns at 200 mph (rpm; it follows the airspeed); and how loud the wind is",
     "sound.glide_prop", [](Tuning& t) -> float& { return t.sound.glide_prop; }, 0.0f, 3.0f},
    {nullptr, "sound.glide_prop_rpm", [](Tuning& t) -> float& { return t.sound.glide_prop_rpm; },
     10.0f, 1000.0f},
    {nullptr, "sound.glide_wind", [](Tuning& t) -> float& { return t.sound.glide_wind; }, 0.0f,
     3.0f},
    {"Your wounds (#410, design/sound_blasts.md, Wounds): the shock as one lands, a low-pass on "
     "everything you hear (Hz) and how much quieter it gets (dB), and how long it takes to clear "
     "after your first wound and your second (s)",
     "sound.wound_hz", [](Tuning& t) -> float& { return t.sound.wound_hz; }, 100.0f, 20'000.0f},
    {nullptr, "sound.wound_loss_db", [](Tuning& t) -> float& { return t.sound.wound_loss_db; },
     0.0f, 40.0f},
    {nullptr, "sound.wound_first_s", [](Tuning& t) -> float& { return t.sound.wound_first_s; },
     0.1f, 20.0f},
    {nullptr, "sound.wound_second_s", [](Tuning& t) -> float& { return t.sound.wound_second_s; },
     0.1f, 20.0f},
    {"What stays till you're patched up: in ARCADE a low-pass after one wound and after two (Hz; "
     "20000: none); in SIMULATION your cockpit's own cutoffs this many octaves lower for each. And "
     "how loud the ringing in your ears is as the shock clears (0: none)",
     "sound.wound_dull_hz", [](Tuning& t) -> float& { return t.sound.wound_dull_hz; }, 100.0f,
     20'000.0f},
    {nullptr, "sound.wound_dull_2_hz", [](Tuning& t) -> float& { return t.sound.wound_dull_2_hz; },
     100.0f, 20'000.0f},
    {nullptr, "sound.wound_cockpit", [](Tuning& t) -> float& { return t.sound.wound_cockpit; },
     0.0f, 3.0f},
    {nullptr, "sound.wound_ringing", [](Tuning& t) -> float& { return t.sound.wound_ringing; },
     0.0f, 4.0f},
    {"Flak (#409, design/sound_blasts.md): how loud a heavy shell's burst is (1: an 8.8 cm's as "
     "loud as a 500 lb bomb as far off); a heavy gun's own thud from the ground, and how far off "
     "it fades to nothing (u; height counts sound.height_factor times); and the light guns' fire, "
     "a share of sound.own_guns, in either Sound Mode",
     "sound.flak_bursts", [](Tuning& t) -> float& { return t.sound.flak_bursts; }, 0.0f, 2.0f},
    {nullptr, "sound.flak_fire", [](Tuning& t) -> float& { return t.sound.flak_fire; }, 0.0f, 2.0f},
    {nullptr, "sound.flak_near_u", [](Tuning& t) -> float& { return t.sound.flak_near_u; }, 0.0f,
     6000.0f},
    {nullptr, "sound.flak_guns", [](Tuning& t) -> float& { return t.sound.flak_guns; }, 0.0f, 2.0f},
    {"The guns' sound (#408, design/sound_guns.md): the share of the real level spread between "
     "guns kept (0.5: a 57 mm 13 dB over a .303); a gun's barrels up to this share faster or "
     "slower than its rate; each barrel's first shot up to this late (ms); the gun voice's "
     "limiter: driven this many dB, held under this ceiling (dBFS), its gain down over this "
     "look-ahead (ms) and back up over this release (ms)",
     "sound.gun_level_spread", [](Tuning& t) -> float& { return t.sound.gun_level_spread; }, 0.0f,
     2.0f},
    {nullptr, "sound.gun_detune", [](Tuning& t) -> float& { return t.sound.gun_detune; }, 0.0f,
     0.25f},
    {nullptr, "sound.gun_start_ms", [](Tuning& t) -> float& { return t.sound.gun_start_ms; }, 0.0f,
     500.0f},
    {nullptr, "sound.gun_drive_db", [](Tuning& t) -> float& { return t.sound.gun_drive_db; },
     -24.0f, 24.0f},
    {nullptr, "sound.gun_ceiling_db", [](Tuning& t) -> float& { return t.sound.gun_ceiling_db; },
     -24.0f, 0.0f},
    {nullptr, "sound.gun_attack_ms", [](Tuning& t) -> float& { return t.sound.gun_attack_ms; },
     0.02f, 5.0f},
    {nullptr, "sound.gun_release_ms", [](Tuning& t) -> float& { return t.sound.gun_release_ms; },
     1.0f, 2000.0f},
    {"How fast engines turn (the tachometer and the engines' sound), as a share of each engine's "
     "rated rpm, full throttle 1: at a closed throttle; the revs reach a new aim in about this "
     "long (s)",
     "revs.idle_share", [](Tuning& t) -> float& { return t.revs.idle_share; }, 0.0f, 1.0f},
    {nullptr, "revs.settle_s", [](Tuning& t) -> float& { return t.revs.settle_s; }, 0.05f, 10.0f},
    {"Damage (each plane's HP is its own, design/planes.md): the pilot's wound size, what's left "
     "at 1 HP (shares), the leak (s for a tank), collisions (u), going down (degrees/s, degrees)",
     "damage.wound_damage", [](Tuning& t) -> float& { return t.rules.damage.wound_damage; }, 0.1f,
     10000.0f},
    {nullptr, "damage.enemy_engine_share",
     [](Tuning& t) -> float& { return t.rules.damage.enemy_engine_share; }, 0.05f, 2.0f},
    {nullptr, "damage.engine_min_share",
     [](Tuning& t) -> float& { return t.rules.damage.engine_min_share; }, 0.0f, 1.0f},
    {nullptr, "damage.wing_min_share",
     [](Tuning& t) -> float& { return t.rules.damage.wing_min_share; }, 0.0f, 1.0f},
    {nullptr, "damage.leak_tank_s", [](Tuning& t) -> float& { return t.rules.damage.leak_tank_s; },
     1.0f, 36000.0f},
    {"Engine fire: catches and smokes below these shares of engine HP, seconds to burn out, "
     "chance of catching, seconds until it spreads, fuselage, wing and pilot damage a second then, "
     "chance a hit relights it, "
     "dive speed (share of the dive limit) and seconds to blow it out, limp-mode power",
     "damage.fire_ignite_share",
     [](Tuning& t) -> float& { return t.rules.damage.fire.ignite_share; }, 0.0f, 1.0f},
    {nullptr, "damage.fire_smoke_share",
     [](Tuning& t) -> float& { return t.rules.damage.fire.smoke_share; }, 0.0f, 1.0f},
    {nullptr, "damage.fire_burn_s", [](Tuning& t) -> float& { return t.rules.damage.fire.burn_s; },
     1.0f, 600.0f},
    {nullptr, "damage.fire_first_chance",
     [](Tuning& t) -> float& { return t.rules.damage.fire.first_chance; }, 0.0f, 1.0f},
    {nullptr, "damage.fire_spread_after_s",
     [](Tuning& t) -> float& { return t.rules.damage.fire.spread_after_s; }, 0.0f, 600.0f},
    {nullptr, "damage.fire_spread_fuselage",
     [](Tuning& t) -> float& { return t.rules.damage.fire.spread_fuselage; }, 0.0f, 100.0f},
    {nullptr, "damage.fire_spread_wing",
     [](Tuning& t) -> float& { return t.rules.damage.fire.spread_wing; }, 0.0f, 100.0f},
    {nullptr, "damage.fire_spread_pilot",
     [](Tuning& t) -> float& { return t.rules.damage.fire.spread_pilot; }, 0.0f, 100.0f},
    {nullptr, "damage.fire_relight_chance",
     [](Tuning& t) -> float& { return t.rules.damage.fire.relight_chance; }, 0.0f, 1.0f},
    {nullptr, "damage.fire_blow_share",
     [](Tuning& t) -> float& { return t.rules.damage.fire.blow_share; }, 0.0f, 2.0f},
    {nullptr, "damage.fire_blow_s", [](Tuning& t) -> float& { return t.rules.damage.fire.blow_s; },
     0.0f, 60.0f},
    {nullptr, "damage.fire_limp_power",
     [](Tuning& t) -> float& { return t.rules.damage.fire.limp_power; }, 0.0f, 1.0f},
    {nullptr, "damage.collision_radius_u",
     [](Tuning& t) -> float& { return t.rules.damage.collision_radius_u; }, 0.0f, 100.0f},
    {nullptr, "damage.collision_height_u",
     [](Tuning& t) -> float& { return t.rules.damage.collision_height_u; }, 0.0f, 100.0f},
    {"Going down: the lift left by cause (1 never bends the path), the steepest path, the seconds "
     "every rotation winds up over, the drawn nose's rate, a killed pilot's roll, a lost wing's "
     "roll and turn, a lost tail's flip, roll and swing (all deg/s)",
     "damage.fall_engine_lift", [](Tuning& t) -> float& { return t.rules.damage.fall.engine_lift; },
     0.0f, 1.0f},
    {nullptr, "damage.fall_pilot_lift",
     [](Tuning& t) -> float& { return t.rules.damage.fall.pilot_lift; }, 0.0f, 1.0f},
    {nullptr, "damage.fall_wing_lift",
     [](Tuning& t) -> float& { return t.rules.damage.fall.wing_lift; }, 0.0f, 1.0f},
    {nullptr, "damage.fall_tail_lift",
     [](Tuning& t) -> float& { return t.rules.damage.fall.tail_lift; }, 0.0f, 1.0f},
    {nullptr, "damage.fall_steepest_deg",
     [](Tuning& t) -> float& { return t.rules.damage.fall.steepest_deg; }, -89.0f, 0.0f},
    {nullptr, "damage.fall_spin_up_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.spin_up_s; }, 0.0f, 30.0f},
    {nullptr, "damage.fall_nose_rate_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.nose_rate_deg_s; }, 0.0f, 1440.0f},
    {nullptr, "damage.fall_pilot_roll_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.pilot_roll_deg_s; }, 0.0f, 1440.0f},
    {nullptr, "damage.fall_wing_roll_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.wing_roll_deg_s; }, 0.0f, 1440.0f},
    {nullptr, "damage.fall_wing_turn_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.wing_turn_deg_s; }, 0.0f, 360.0f},
    {nullptr, "damage.fall_tail_flip_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.tail_flip_deg_s; }, 0.0f, 1440.0f},
    {nullptr, "damage.fall_tail_roll_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.tail_roll_deg_s; }, 0.0f, 1440.0f},
    {nullptr, "damage.fall_tail_yaw_deg_s",
     [](Tuning& t) -> float& { return t.rules.damage.fall.tail_yaw_deg_s; }, 0.0f, 360.0f},
    {"Pilots: flak's, the bombers' gunners' and your escort's aim error (degrees, wave 1, the "
     "best, "
     "sharper each wave) and reaction (s, same; the enemy fighters' are skill.*); firing range (u) "
     "and your escort's cone (deg), the collision look-ahead (s) and width (u, times "
     "size), the dogfight range (u), the longest climb or line-up (s), the floor they keep above, "
     "how far inside the edges they turn back, the dive-and-climb height, the head-on run, extend "
     "time (s); the share of the look-ahead pilots see (wave 1, the best, more each wave); the "
     "evading climb or dive (deg)",
     "ai.aim_error_first_deg", [](Tuning& t) -> float& { return t.rules.ai.aim_error_first_deg; },
     0.0f, 45.0f},
    {nullptr, "ai.aim_error_best_deg",
     [](Tuning& t) -> float& { return t.rules.ai.aim_error_best_deg; }, 0.0f, 45.0f},
    {nullptr, "ai.aim_error_step_deg",
     [](Tuning& t) -> float& { return t.rules.ai.aim_error_step_deg; }, 0.0f, 45.0f},
    {nullptr, "ai.reaction_first_s",
     [](Tuning& t) -> float& { return t.rules.ai.reaction_first_s; }, 0.02f, 5.0f},
    {nullptr, "ai.reaction_best_s", [](Tuning& t) -> float& { return t.rules.ai.reaction_best_s; },
     0.02f, 5.0f},
    {nullptr, "ai.reaction_step_s", [](Tuning& t) -> float& { return t.rules.ai.reaction_step_s; },
     0.0f, 5.0f},
    {nullptr, "ai.fire_range_u", [](Tuning& t) -> float& { return t.rules.ai.fire_range_u; }, 10.0f,
     1000.0f},
    {nullptr, "ai.fire_cone_deg", [](Tuning& t) -> float& { return t.rules.ai.fire_cone_deg; },
     0.5f, 45.0f},
    {nullptr, "ai.avoid_s", [](Tuning& t) -> float& { return t.rules.ai.avoid_s; }, 0.0f, 3.0f},
    {nullptr, "ai.avoid_u", [](Tuning& t) -> float& { return t.rules.ai.avoid_u; }, 0.0f, 200.0f},
    {nullptr, "ai.dogfight_u", [](Tuning& t) -> float& { return t.rules.ai.dogfight_u; }, 0.0f,
     2000.0f},
    {nullptr, "ai.climb_max_s", [](Tuning& t) -> float& { return t.rules.ai.climb_max_s; }, 0.5f,
     60.0f},
    {nullptr, "ai.floor_u", [](Tuning& t) -> float& { return t.rules.ai.floor_u; }, 0.0f, 500.0f},
    {nullptr, "ai.edge_margin_u", [](Tuning& t) -> float& { return t.rules.ai.edge_margin_u; },
     0.0f, 1000.0f},
    {nullptr, "ai.dive_height_u", [](Tuning& t) -> float& { return t.rules.ai.dive_height_u; },
     0.0f, 500.0f},
    {nullptr, "ai.head_on_run_u", [](Tuning& t) -> float& { return t.rules.ai.head_on_run_u; },
     50.0f, 2000.0f},
    {nullptr, "ai.extend_s", [](Tuning& t) -> float& { return t.rules.ai.extend_s; }, 0.1f, 30.0f},
    {nullptr, "ai.avoid_first_frac",
     [](Tuning& t) -> float& { return t.rules.ai.avoid_first_frac; }, 0.0f, 1.0f},
    {nullptr, "ai.avoid_best_frac", [](Tuning& t) -> float& { return t.rules.ai.avoid_best_frac; },
     0.0f, 1.0f},
    {nullptr, "ai.avoid_step_frac", [](Tuning& t) -> float& { return t.rules.ai.avoid_step_frac; },
     0.0f, 1.0f},
    {nullptr, "ai.escape_pitch_deg",
     [](Tuning& t) -> float& { return t.rules.ai.escape_pitch_deg; }, 10.0f, 60.0f},
    {"Waves: the first after (s); once everything's down the next after a break (s), or call it "
     "once a wave has been up this long (s). Fighters appear this far from you (u), within this of "
     "your height (u), this far apart (u); raids come in this far inside the north edge (u); at "
     "most wave.max_alive fighters in the air",
     "wave.first_s", [](Tuning& t) -> float& { return t.rules.wave.first_s; }, 0.0f, 600.0f},
    {nullptr, "wave.break_s", [](Tuning& t) -> float& { return t.rules.wave.break_s; }, 0.0f,
     600.0f},
    {nullptr, "wave.call_after_s", [](Tuning& t) -> float& { return t.rules.wave.call_after_s; },
     1.0f, 3600.0f},
    {nullptr, "wave.out_u", [](Tuning& t) -> float& { return t.rules.wave.out_u; }, 500.0f,
     20000.0f},
    {nullptr, "wave.height_spread_u",
     [](Tuning& t) -> float& { return t.rules.wave.height_spread_u; }, 0.0f, 500.0f},
    {nullptr, "wave.spread_u", [](Tuning& t) -> float& { return t.rules.wave.spread_u; }, 0.0f,
     1000.0f},
    {nullptr, "wave.edge_inset_u", [](Tuning& t) -> float& { return t.rules.wave.edge_inset_u; },
     0.0f, 2000.0f},
    {"Points (the chain's window is the Multiplier game rule's): each kill in the chain raises the "
     "multiplier by the step up to the most; getting home adds up to the condition share, plus "
     "the wave share per wave",
     "score.chain_step", [](Tuning& t) -> float& { return t.rules.score.chain_step; }, 0.0f, 10.0f},
    {nullptr, "score.chain_max", [](Tuning& t) -> float& { return t.rules.score.chain_max; }, 1.0f,
     100.0f},
    {nullptr, "score.tier_untouched",
     [](Tuning& t) -> float& { return t.rules.score.tier_untouched; }, 0.0f, 10.0f},
    {nullptr, "score.tier_scratch", [](Tuning& t) -> float& { return t.rules.score.tier_scratch; },
     0.0f, 10.0f},
    {nullptr, "score.tier_torn", [](Tuning& t) -> float& { return t.rules.score.tier_torn; }, 0.0f,
     10.0f},
    {nullptr, "score.tier_pieces", [](Tuning& t) -> float& { return t.rules.score.tier_pieces; },
     0.0f, 10.0f},
    {nullptr, "score.tier_beyond", [](Tuning& t) -> float& { return t.rules.score.tier_beyond; },
     0.0f, 10.0f},
    {nullptr, "score.sos_share", [](Tuning& t) -> float& { return t.rules.score.sos_share; }, 0.0f,
     1.0f},
    {nullptr, "score.escort_share", [](Tuning& t) -> float& { return t.rules.score.escort_share; },
     0.0f, 1.0f},
    {nullptr, "score.wave_bonus", [](Tuning& t) -> float& { return t.rules.score.wave_bonus; },
     0.0f, 10.0f},
    {"Upgrades: the shares of a round or burst an armoured zone, and of a fuel leak sealed tanks, "
     "let through; and for each 1% of the plane's weight armour adds, the percent off its climb "
     "and top speed and on its stall speed",
     "upgrade.armour_share", [](Tuning& t) -> float& { return t.rules.upgrade.armour_share; }, 0.1f,
     1.0f},
    {nullptr, "upgrade.sealed_leak",
     [](Tuning& t) -> float& { return t.rules.upgrade.sealed_leak; }, 0.1f, 1.0f},
    {nullptr, "upgrade.weight_climb",
     [](Tuning& t) -> float& { return t.rules.upgrade.weight_climb; }, 0.0f, 5.0f},
    {nullptr, "upgrade.weight_speed",
     [](Tuning& t) -> float& { return t.rules.upgrade.weight_speed; }, 0.0f, 5.0f},
    {nullptr, "upgrade.weight_stall",
     [](Tuning& t) -> float& { return t.rules.upgrade.weight_stall; }, 0.0f, 5.0f},
    {nullptr, "upgrade.ammo_step", [](Tuning& t) -> float& { return t.rules.upgrade.ammo_step; },
     0.0f, 3.0f},
    {nullptr, "upgrade.flap_stall", [](Tuning& t) -> float& { return t.rules.upgrade.flap_stall; },
     0.5f, 1.0f},
    {"Gunners: a bomber's fire at planes within the range (u), a burst and a pause (s) at a time, "
     "each in its arc (degrees from the nose, or from the tail); within level_u above or below "
     "counts as level",
     "gunner.range_u", [](Tuning& t) -> float& { return t.rules.gunner.range_u; }, 0.0f, 1000.0f},
    {nullptr, "gunner.burst_s", [](Tuning& t) -> float& { return t.rules.gunner.burst_s; }, 0.05f,
     60.0f},
    {nullptr, "gunner.pause_s", [](Tuning& t) -> float& { return t.rules.gunner.pause_s; }, 0.05f,
     60.0f},
    {nullptr, "gunner.nose_arc_deg",
     [](Tuning& t) -> float& { return t.rules.gunner.nose_arc_deg; }, 0.0f, 180.0f},
    {nullptr, "gunner.dorsal_arc_deg",
     [](Tuning& t) -> float& { return t.rules.gunner.dorsal_arc_deg; }, 0.0f, 180.0f},
    {nullptr, "gunner.ventral_arc_deg",
     [](Tuning& t) -> float& { return t.rules.gunner.ventral_arc_deg; }, 0.0f, 180.0f},
    {nullptr, "gunner.level_u", [](Tuning& t) -> float& { return t.rules.gunner.level_u; }, 0.0f,
     100.0f},
    {"Bomber raids: from this height (u) up to the plane's top, in within this of your base's "
     "line, spaced across and back (u)",
     "wave.raid_low_u", [](Tuning& t) -> float& { return t.rules.wave.raid_low_u; }, 20.0f, 500.0f},
    {nullptr, "wave.raid_x_u", [](Tuning& t) -> float& { return t.rules.wave.raid_x_u; }, 0.0f,
     14000.0f},
    {nullptr, "wave.raid_spacing_u",
     [](Tuning& t) -> float& { return t.rules.wave.raid_spacing_u; }, 40.0f, 1000.0f},
    {nullptr, "wave.raid_back_u", [](Tuning& t) -> float& { return t.rules.wave.raid_back_u; },
     0.0f, 1000.0f},
    {"Escorts: fight you within the first distance of their bombers, back to them beyond the "
     "second (u)",
     "ai.escort_break_u", [](Tuning& t) -> float& { return t.rules.ai.escort_break_u; }, 0.0f,
     30000.0f},
    {nullptr, "ai.escort_return_u", [](Tuning& t) -> float& { return t.rules.ai.escort_return_u; },
     0.0f, 30000.0f},
    {"Attack planes: an enemy's on its run to your base breaks off to fight a player or escort "
     "within this (u), or once your rounds hit it; it flies its run at its own researched height "
     "(each plane's data, #247)",
     "ai.attack_break_u", [](Tuning& t) -> float& { return t.rules.ai.attack_break_u; }, 0.0f,
     30000.0f},
    {nullptr, "ai.attack_climb_floor",
     [](Tuning& t) -> float& { return t.rules.ai.attack_climb_floor; }, 0.0f, 1.0f},
    {nullptr, "ai.attack_climb_ease",
     [](Tuning& t) -> float& { return t.rules.ai.attack_climb_ease; }, 0.01f, 1.0f},
    {"Flak: guns spread round their group's middle (u); sites between these far beyond the front "
     "line (u); a gun's size for strafing and bombs (u); heavy bursts scatter this (u), plus this "
     "per u of your height",
     "flak.spread_u", [](Tuning& t) -> float& { return t.rules.flak.spread_u; }, 0.0f, 1000.0f},
    {nullptr, "flak.site_near_u", [](Tuning& t) -> float& { return t.rules.flak.site_near_u; },
     0.0f, 14000.0f},
    {nullptr, "flak.site_far_u", [](Tuning& t) -> float& { return t.rules.flak.site_far_u; }, 0.0f,
     14000.0f},
    {nullptr, "flak.gun_radius_u", [](Tuning& t) -> float& { return t.rules.flak.gun_radius_u; },
     1.0f, 100.0f},
    {nullptr, "flak.scatter_u", [](Tuning& t) -> float& { return t.rules.flak.scatter_u; }, 0.0f,
     200.0f},
    {nullptr, "flak.scatter_per_u", [](Tuning& t) -> float& { return t.rules.flak.scatter_per_u; },
     0.0f, 5.0f},
    {"Auto-targeting: takes hold with the aim point within these of the nose (degrees), lets go "
     "past these, the share of full turn and pitch it adds, how far off it uses all of that "
     "(degrees). Up close Hard also takes hold this near the line of the nose (u), and lets go "
     "past this many times that angle. Hard follows at this share of your gun's reach, wants this "
     "closing speed "
     "(u/s) per u further, uses all of the throttle this far off that speed (u/s), and follows "
     "only an enemy heading within this of your way (degrees). With the enemy heading this far "
     "off your way (degrees), or turning this fast (degrees a second), it never slows below your "
     "best turning speed. Below the floor (ft) it never pushes the nose down; below the stall "
     "speed times the margin it opens the throttle and won't climb. It leads the aim point's "
     "movement by turn_lead_s, and turns along with this share of it (follow_share)",
     "autotarget.engage_turn_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.engage_turn_deg; }, 0.0f, 90.0f},
    {nullptr, "autotarget.engage_pitch_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.engage_pitch_deg; }, 0.0f, 90.0f},
    {nullptr, "autotarget.slight_release_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.slight_release_deg; }, 0.0f, 90.0f},
    {nullptr, "autotarget.hard_release_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.hard_release_deg; }, 0.0f, 90.0f},
    {nullptr, "autotarget.near_u", [](Tuning& t) -> float& { return t.rules.autotarget.near_u; },
     0.0f, 200.0f},
    {nullptr, "autotarget.near_release_share",
     [](Tuning& t) -> float& { return t.rules.autotarget.near_release_share; }, 1.0f, 10.0f},
    {nullptr, "autotarget.slight_strength",
     [](Tuning& t) -> float& { return t.rules.autotarget.slight_strength; }, 0.0f, 1.0f},
    {nullptr, "autotarget.hard_strength",
     [](Tuning& t) -> float& { return t.rules.autotarget.hard_strength; }, 0.0f, 1.0f},
    {nullptr, "autotarget.full_turn_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.full_turn_deg; }, 0.1f, 90.0f},
    {nullptr, "autotarget.full_pitch_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.full_pitch_deg; }, 0.1f, 90.0f},
    {nullptr, "autotarget.hold_range_share",
     [](Tuning& t) -> float& { return t.rules.autotarget.hold_range_share; }, 0.05f, 1.0f},
    {nullptr, "autotarget.closing_per_s",
     [](Tuning& t) -> float& { return t.rules.autotarget.closing_per_s; }, 0.0f, 10.0f},
    {nullptr, "autotarget.full_throttle_u_s",
     [](Tuning& t) -> float& { return t.rules.autotarget.full_throttle_u_s; }, 0.1f, 200.0f},
    {nullptr, "autotarget.throttle_heading_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.throttle_heading_deg; }, 0.0f, 180.0f},
    {nullptr, "autotarget.fight_heading_deg",
     [](Tuning& t) -> float& { return t.rules.autotarget.fight_heading_deg; }, 1.0f, 180.0f},
    {nullptr, "autotarget.fight_turn_deg_s",
     [](Tuning& t) -> float& { return t.rules.autotarget.fight_turn_deg_s; }, 1.0f, 360.0f},
    {nullptr, "autotarget.floor_ft",
     [](Tuning& t) -> float& { return t.rules.autotarget.floor_ft; }, 0.0f, 30000.0f},
    {nullptr, "autotarget.stall_margin",
     [](Tuning& t) -> float& { return t.rules.autotarget.stall_margin; }, 1.0f, 3.0f},
    {nullptr, "autotarget.tight_stall_margin",
     [](Tuning& t) -> float& { return t.rules.autotarget.tight_stall_margin; }, 1.0f, 3.0f},
    {nullptr, "autotarget.turn_lead_s",
     [](Tuning& t) -> float& { return t.rules.autotarget.turn_lead_s; }, 0.0f, 2.0f},
    {nullptr, "autotarget.follow_share",
     [](Tuning& t) -> float& { return t.rules.autotarget.follow_share; }, 0.0f, 2.0f},
    {nullptr, "autotarget.takeover_s",
     [](Tuning& t) -> float& { return t.rules.autotarget.takeover_s; }, 0.0f, 5.0f},
    {nullptr, "autotarget.resume_s",
     [](Tuning& t) -> float& { return t.rules.autotarget.resume_s; }, 0.0f, 10.0f},
    {"Prices: from the fourth fighter of a line, each step costs the one before's times this",
     "price.step_growth", [](Tuning& t) -> float& { return t.rules.price.step_growth; }, 1.0f,
     3.0f},
    {"Fit prices (#267): the gain each part's base price buys over the factory fit (engine, guns "
     "and fuel as shares, bombs in lb), and the least a fit costs, as a share of its base price",
     "price.gain_engine", [](Tuning& t) -> float& { return t.rules.price.gain_engine; }, 0.01f,
     5.0f},
    {nullptr, "price.gain_guns", [](Tuning& t) -> float& { return t.rules.price.gain_guns; }, 0.01f,
     5.0f},
    {nullptr, "price.gain_fuel", [](Tuning& t) -> float& { return t.rules.price.gain_fuel; }, 0.01f,
     5.0f},
    {nullptr, "price.gain_bombs_lb",
     [](Tuning& t) -> float& { return t.rules.price.gain_bombs_lb; }, 1.0f, 10000.0f},
    {nullptr, "price.fit_floor", [](Tuning& t) -> float& { return t.rules.price.fit_floor; }, 0.0f,
     5.0f},
    {nullptr, "price.priced_rifle_damage",
     [](Tuning& t) -> float& { return t.rules.price.priced_rifle_damage; }, 0.0f, 1000.0f},
    {nullptr, "price.priced_heavy_damage",
     [](Tuning& t) -> float& { return t.rules.price.priced_heavy_damage; }, 0.0f, 1000.0f},
}};

constexpr std::array<IntKey, 81> kInts = {{
    {"The SOS escort's fighters", "base.escorts",
     [](Tuning& t) -> int& { return t.rules.base.escorts; }, 0, 8},
    {"Network: the host sends the world this many times a second", "net.snapshot_hz",
     [](Tuning& t) -> int& { return t.net.snapshot_hz; }, 5, 60},
    {"Waves: enemy fighters in the air at once, at most", "wave.max_alive",
     [](Tuning& t) -> int& { return t.rules.wave.max_alive; }, 1, 64},
    {"Waves: the enemy's fighters move up a stage of its aircraft tree every this many waves",
     "wave.tier_every", [](Tuning& t) -> int& { return t.rules.wave.tier_every; }, 1, 100},
    {"Weapons: one round in N, per gun, is a tracer", "weapon.tracer_every",
     [](Tuning& t) -> int& { return t.rules.weapon.tracer_every; }, 1, 100},
    {"Damage: the pilot's wounds (the last kills); where hits land, in percent: along the body "
     "from "
     "ahead and astern, out on a wing, through the cockpit from a side, and from blasts",
     "damage.pilot_wounds", [](Tuning& t) -> int& { return t.rules.damage.pilot_wounds; }, 1, 100},
    {nullptr, "hit.ahead.engine", [](Tuning& t) -> int& { return t.rules.damage.ahead[0]; }, 0,
     100},
    {nullptr, "hit.ahead.pilot", [](Tuning& t) -> int& { return t.rules.damage.ahead[1]; }, 0, 100},
    {nullptr, "hit.ahead.fuselage", [](Tuning& t) -> int& { return t.rules.damage.ahead[2]; }, 0,
     100},
    {nullptr, "hit.ahead.tail", [](Tuning& t) -> int& { return t.rules.damage.ahead[3]; }, 0, 100},
    {nullptr, "hit.behind.engine", [](Tuning& t) -> int& { return t.rules.damage.astern[0]; }, 0,
     100},
    {nullptr, "hit.behind.pilot", [](Tuning& t) -> int& { return t.rules.damage.astern[1]; }, 0,
     100},
    {nullptr, "hit.behind.fuselage", [](Tuning& t) -> int& { return t.rules.damage.astern[2]; }, 0,
     100},
    {nullptr, "hit.behind.tail", [](Tuning& t) -> int& { return t.rules.damage.astern[3]; }, 0,
     100},
    {nullptr, "hit.wing.wing", [](Tuning& t) -> int& { return t.rules.damage.wing[0]; }, 0, 100},
    {nullptr, "hit.wing.fuselage", [](Tuning& t) -> int& { return t.rules.damage.wing[1]; }, 0,
     100},
    {nullptr, "hit.wing.engine", [](Tuning& t) -> int& { return t.rules.damage.wing[2]; }, 0, 100},
    {nullptr, "hit.side.cockpit_pilot",
     [](Tuning& t) -> int& { return t.rules.damage.side_cockpit_pilot_pct; }, 0, 100},
    {nullptr, "hit.burst.engine", [](Tuning& t) -> int& { return t.rules.damage.burst[0]; }, 0,
     100},
    {nullptr, "hit.burst.pilot", [](Tuning& t) -> int& { return t.rules.damage.burst[1]; }, 0, 100},
    {nullptr, "hit.burst.wings", [](Tuning& t) -> int& { return t.rules.damage.burst[2]; }, 0, 100},
    {nullptr, "hit.burst.fuselage", [](Tuning& t) -> int& { return t.rules.damage.burst[3]; }, 0,
     100},
    {"Ground (the farmland, in u; a change redraws it)", "ground.block_u",
     [](Tuning& t) -> int& { return t.ground.block_u; }, 64, 4096},
    {nullptr, "ground.road_u", [](Tuning& t) -> int& { return t.ground.road_u; }, 0, 32},
    {nullptr, "ground.road_skip_pct", [](Tuning& t) -> int& { return t.ground.road_skip_pct; }, 0,
     100},
    {nullptr, "ground.field_min_u", [](Tuning& t) -> int& { return t.ground.field_min_u; }, 8,
     1024},
    {nullptr, "ground.field_max_u", [](Tuning& t) -> int& { return t.ground.field_max_u; }, 16,
     4096},
    {nullptr, "ground.hedge_u", [](Tuning& t) -> int& { return t.ground.hedge_u; }, 0, 16},
    {nullptr, "ground.hedge_missing_pct",
     [](Tuning& t) -> int& { return t.ground.hedge_missing_pct; }, 0, 100},
    {nullptr, "ground.row_u", [](Tuning& t) -> int& { return t.ground.row_u; }, 1, 64},
    {nullptr, "ground.river_u", [](Tuning& t) -> int& { return t.ground.river_u; }, 0, 400},
    {nullptr, "ground.river_bank_u", [](Tuning& t) -> int& { return t.ground.river_bank_u; }, 0,
     64},
    {nullptr, "ground.river_step_u", [](Tuning& t) -> int& { return t.ground.river_step_u; }, 32,
     1024},
    {nullptr, "ground.river_swing_u", [](Tuning& t) -> int& { return t.ground.river_swing_u; }, 0,
     1024},
    {"Field kinds: how often each comes up, relative to the others", "ground.weight.wheat",
     [](Tuning& t) -> int& { return t.ground.weights[0]; }, 0, 1000},
    {nullptr, "ground.weight.barley", [](Tuning& t) -> int& { return t.ground.weights[1]; }, 0,
     1000},
    {nullptr, "ground.weight.ploughed", [](Tuning& t) -> int& { return t.ground.weights[2]; }, 0,
     1000},
    {nullptr, "ground.weight.pasture", [](Tuning& t) -> int& { return t.ground.weights[3]; }, 0,
     1000},
    {nullptr, "ground.weight.meadow", [](Tuning& t) -> int& { return t.ground.weights[4]; }, 0,
     1000},
    {nullptr, "ground.weight.woods", [](Tuning& t) -> int& { return t.ground.weights[5]; }, 0,
     1000},
    {"Points for a kill", "score.fighter_points",
     [](Tuning& t) -> int& { return t.rules.score.fighter_points; }, 0, 100000},
    {nullptr, "score.bomber_points", [](Tuning& t) -> int& { return t.rules.score.bomber_points; },
     0, 100000},
    {"Prices: the second and third fighters of a line, then each part's base price", "price.step2",
     [](Tuning& t) -> int& { return t.rules.price.step2; }, 0, 1000000},
    {nullptr, "price.step3", [](Tuning& t) -> int& { return t.rules.price.step3; }, 0, 1000000},
    {nullptr, "price.suppression", [](Tuning& t) -> int& { return t.rules.price.suppression; }, 0,
     1000000},
    {nullptr, "price.bottle", [](Tuning& t) -> int& { return t.rules.price.bottle; }, 0, 1000000},
    {nullptr, "price.ammo", [](Tuning& t) -> int& { return t.rules.price.ammo; }, 0, 1000000},
    {nullptr, "price.ammo2", [](Tuning& t) -> int& { return t.rules.price.ammo2; }, 0, 1000000},
    {nullptr, "price.flaps", [](Tuning& t) -> int& { return t.rules.price.flaps; }, 0, 1000000},
    {nullptr, "price.gunner", [](Tuning& t) -> int& { return t.rules.price.gunner; }, 0, 1000000},
    {nullptr, "price.guns", [](Tuning& t) -> int& { return t.rules.price.guns; }, 0, 1000000},
    {nullptr, "price.engine", [](Tuning& t) -> int& { return t.rules.price.engine; }, 0, 1000000},
    {nullptr, "price.fuel", [](Tuning& t) -> int& { return t.rules.price.fuel; }, 0, 1000000},
    {nullptr, "price.bombs", [](Tuning& t) -> int& { return t.rules.price.bombs; }, 0, 1000000},
    {nullptr, "price.armour_zone", [](Tuning& t) -> int& { return t.rules.price.armour_zone; }, 0,
     1000000},
    {nullptr, "price.sealed_tanks", [](Tuning& t) -> int& { return t.rules.price.sealed_tanks; }, 0,
     1000000},
    {nullptr, "price.sight", [](Tuning& t) -> int& { return t.rules.price.sight; }, 0, 1000000},
    {"Bomber raids: every this many waves (0: none), the later bombers from this wave; and the "
     "gunners' shares of hits (percent) from ahead and, each, from behind",
     "wave.raid_every", [](Tuning& t) -> int& { return t.rules.wave.raid_every; }, 0, 1000},
    {nullptr, "wave.raid_later", [](Tuning& t) -> int& { return t.rules.wave.raid_later; }, 1,
     1000},
    {nullptr, "damage.nose_gunner_pct",
     [](Tuning& t) -> int& { return t.rules.damage.nose_gunner_pct; }, 0, 100},
    {nullptr, "damage.rear_gunner_pct",
     [](Tuning& t) -> int& { return t.rules.damage.rear_gunner_pct; }, 0, 50},
    {"Flak: groups on the front line and guns in each, the strongpoints among them, sites beyond "
     "and guns in each; machine guns become cannon at one wave and heavy guns arrive at another; a "
     "gun added every this many waves, up to a most",
     "flak.front_groups", [](Tuning& t) -> int& { return t.rules.flak.front_groups; }, 0, 200},
    {nullptr, "flak.guns_per_group", [](Tuning& t) -> int& { return t.rules.flak.guns_per_group; },
     0, 20},
    {nullptr, "flak.strongpoints", [](Tuning& t) -> int& { return t.rules.flak.strongpoints; }, 0,
     200},
    {nullptr, "flak.sites", [](Tuning& t) -> int& { return t.rules.flak.sites; }, 0, 100},
    {nullptr, "flak.guns_per_site", [](Tuning& t) -> int& { return t.rules.flak.guns_per_site; }, 0,
     20},
    {nullptr, "flak.cannon_wave", [](Tuning& t) -> int& { return t.rules.flak.cannon_wave; }, 1,
     1000},
    {nullptr, "flak.heavy_wave", [](Tuning& t) -> int& { return t.rules.flak.heavy_wave; }, 1,
     1000},
    {nullptr, "flak.reinforce_every",
     [](Tuning& t) -> int& { return t.rules.flak.reinforce_every; }, 0, 1000},
    {nullptr, "flak.reinforce_max", [](Tuning& t) -> int& { return t.rules.flak.reinforce_max; }, 0,
     200},
    {"Points for destroying a flak gun", "score.flak_light",
     [](Tuning& t) -> int& { return t.rules.score.flak_light; }, 0, 100000},
    {nullptr, "score.flak_heavy", [](Tuning& t) -> int& { return t.rules.score.flak_heavy; }, 0,
     100000},
    {"The front line's band of trenches across the map (u; 0: none)", "ground.front_depth_u",
     [](Tuning& t) -> int& { return t.ground.front_depth_u; }, 0, 4000},
    {"Sound: effects playing at once, at most (past it the quietest go first), and the music's "
     "own voices on top, which effects never take",
     "sound.voice_cap", [](Tuning& t) -> int& { return t.sound.voice_cap; }, 4, 256},
    {nullptr, "sound.music_voices", [](Tuning& t) -> int& { return t.sound.music_voices; }, 1, 64},
    {"Sound: other planes' engines heard at once, the nearest first (#407)", "sound.engine_voices",
     [](Tuning& t) -> int& { return t.sound.engine_voices; }, 0, 32},
    {"Sound: other planes' guns heard at once, the nearest firing planes first (#408)",
     "sound.gun_voices", [](Tuning& t) -> int& { return t.sound.gun_voices; }, 0, 16},
    {"Sound: planes struck by others heard at once, the nearest first (#408)", "sound.hit_voices",
     [](Tuning& t) -> int& { return t.sound.hit_voices; }, 0, 16},
    {"Sound: bombs' blasts heard at once, the loudest first; and falling bombs, the nearest first "
     "(#409)",
     "sound.blast_voices", [](Tuning& t) -> int& { return t.sound.blast_voices; }, 0, 24},
    {nullptr, "sound.whistle_voices", [](Tuning& t) -> int& { return t.sound.whistle_voices; }, 0,
     16},
    {"Sound: light flak guns heard at once, the nearest first (#409)", "sound.flak_voices",
     [](Tuning& t) -> int& { return t.sound.flak_voices; }, 0, 8},
}};

void section(std::string& out, const char* name) {
    if (name != nullptr) {
        out.append("\n# ").append(name).append("\n");
    }
}

} // namespace

std::string to_tuning(const Tuning& t) {
    Tuning copy = t; // the table's accessors take a non-const Tuning
    std::string out =
        "# Wings of Freedom live tuning: the game reloads this file when it changes.\n";
    out += "# Every number is a (start) value; see design/flight.md and design/planes.md.\n";
    out += "format = " + std::to_string(kTuningFormat) + "\n";
    for (const FloatKey& k : kFloats) {
        section(out, k.section);
        out.append(k.key).append(" = ").append(format_float(k.field(copy))).append("\n");
    }
    for (const IntKey& k : kInts) {
        section(out, k.section);
        out.append(k.key).append(" = ").append(std::to_string(k.field(copy))).append("\n");
    }
    return out;
}

int tuning_format(std::string_view text) {
    KeyValueLines lines(text);
    while (lines.next()) {
        int v = 0;
        if (!lines.bad() && lines.key() == "format" && parse_int(std::string(lines.value()), v)) {
            return v;
        }
    }
    return 1;
}

bool from_tuning(std::string_view text, Tuning& t, std::string& errors) {
    const std::size_t errors_before = errors.size();
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "expected key = value");
            continue;
        }
        const std::string_view key = lines.key();
        const std::string value(lines.value());
        if (key == "format") {
            continue; // which version wrote the file: see tuning_format()
        }
        const auto f = std::find_if(kFloats.begin(), kFloats.end(),
                                    [&](const FloatKey& k) { return key == k.key; });
        if (f != kFloats.end()) {
            float v = 0.0f;
            if (!parse_float(value, v)) {
                report_line(errors, lines.line(), std::string(key) + ": not a number: " + value);
                continue;
            }
            const float c = std::clamp(v, f->lo, f->hi);
            if (c != v) {
                report_line(errors, lines.line(),
                            std::string(key) + ": clamped to " + format_float(c));
            }
            f->field(t) = c;
            continue;
        }
        const auto i =
            std::find_if(kInts.begin(), kInts.end(), [&](const IntKey& k) { return key == k.key; });
        if (i != kInts.end()) {
            int v = 0;
            if (!parse_int(value, v)) {
                report_line(errors, lines.line(),
                            std::string(key) + ": not a whole number: " + value);
                continue;
            }
            const int c = std::clamp(v, i->lo, i->hi);
            if (c != v) {
                report_line(errors, lines.line(),
                            std::string(key) + ": clamped to " + std::to_string(c));
            }
            i->field(t) = c;
            continue;
        }
        report_line(errors, lines.line(), "unknown key " + std::string(key));
    }
    if (!validate(t.ground)) {
        errors += "ground: adjusted to stay usable (field_max_u at least twice field_min_u, and "
                  "at least one field weight above 0)\n";
    }
    if (t.look.wreck_shallow_deg >= t.look.wreck_steep_deg) {
        t.look.wreck_shallow_deg = std::max(1.0f, t.look.wreck_steep_deg - 1.0f);
        errors += "look: adjusted wreck_shallow_deg to " + format_float(t.look.wreck_shallow_deg) +
                  ", below wreck_steep_deg\n";
    }
    if (t.look.wreck_fx.dying_s > t.look.wreck_fx.fire_s) {
        t.look.wreck_fx.dying_s = t.look.wreck_fx.fire_s;
        errors += "look: adjusted wreck_dying_s to " + format_float(t.look.wreck_fx.dying_s) +
                  ", within wreck_fire_s\n";
    }
    t.rules.rederive(); // each plane's rules follow the base and the scale
    return errors.size() == errors_before;
}

} // namespace wof
