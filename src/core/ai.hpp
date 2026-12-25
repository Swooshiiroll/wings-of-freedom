#pragma once

#include <array>
#include <cstdint>

#include "core/body.hpp"
#include "core/bots.hpp"
#include "core/gunners.hpp"
#include "core/input.hpp"
#include "core/rng.hpp"
#include "core/skill.hpp"

namespace wof {

struct World;
struct Rules;

// Enemy pilots (design/flight.md, Enemies). They fly the same planes under the same rules as the
// player, asking for what they want through ordinary input commands, so a host runs them for
// every client in co-op later. Everything random comes from the world's generator.

// How a fighter attacks; each one gets a style at random.
enum class Style : std::uint8_t {
    Turn,      // gets on your tail and stays there
    DiveClimb, // climbs above you, dives through, climbs away
    HeadOn,    // lines up passes from the front
};
inline constexpr int kStyles = 3;
[[nodiscard]] const char* style_name(Style s) noexcept;

// What it's doing now (also the F1 overlay's label).
enum class Phase : std::uint8_t {
    Pursue,  // turn-fighter after its target
    Climb,   // dive-and-climb: gaining height
    Line,    // head-on: getting out in front
    Attack,  // diving or head-on at the target
    Extend,  // flying clear before coming back
    Break,   // evading a collision with another plane
    Recover, // pulling up from the ground
    Return,  // turning back inside the battle area
    Course,  // a bomber holding its course
    Guard,   // an escort with its bombers
    Douse,   // diving to blow out its engine fire
    Defend,  // a bot breaking from an enemy on its tail (#375)
};

// What a pilot is for.
enum class Duty : std::uint8_t {
    Hunt,   // a wave's fighter, after you
    Bomb,   // a bomber making for your base
    Escort, // a fighter guarding bombers
    Cover,  // your escort after an SOS, on your side (design/base.md)
    Attack, // a wave's attack plane (the Ju 87D) making for your base until provoked; then it
            // hunts for good (design/flight.md, Enemy attack planes)
};

// Whose side a plane is on: a player's (no AI pilot), a player's escort, or the enemy.
enum class Team : std::uint8_t { Player, Escort, Enemy };
// Body `body`'s team; a shooter that's no plane (flak: negative) is the enemy's.
[[nodiscard]] Team team_of(const World& w, int body) noexcept;
// Whether `shooter`'s fire passes harmlessly by `body`: your escort can't hurt you or itself, and
// your own fire passes through it (design/base.md).
[[nodiscard]] bool spared(const World& w, int shooter, int body) noexcept;
// Whether bodies `a` and `b` are on opposite sides: the enemy's against the players' and their
// escorts'. Gunners fire only at the other side.
[[nodiscard]] bool opposed(const World& w, int a, int b) noexcept;

// Whether planes `a` and `b` can run into each other at all, by who they are and the game rules
// (#361): not your escort and you or itself, nothing training keeps unhurt; enemies with each other
// unless Collisions is Off, an enemy with a player or the SOS escort only under On, teammates by
// Friendly Fire. collide() (core/world.cpp) uses it too, so pilots evade exactly what can hit them.
[[nodiscard]] bool can_collide(const World& w, const Rules& rules, int a, int b) noexcept;
[[nodiscard]] const char* phase_name(Phase p) noexcept;

// The pilots' numbers (tuning.txt `ai.*`), all (start) values.
struct AiParams {
    float aim_error_first_deg = 8.0f; // wave 1's
    float aim_error_best_deg = 2.0f;  // never better than this
    float aim_error_step_deg = 1.0f;  // sharper by this each wave
    float reaction_first_s = 0.5f;    // how often it looks again
    float reaction_best_s = 0.15f;
    float reaction_step_s = 0.07f;
    float fire_range_u = 220.0f;
    float fire_cone_deg = 5.0f; // fires with its nose this close to where it's aiming
    // Evading collisions. avoid_u = 0 switches it off; avoid_s = 0 (or a pilot's share at 0)
    // leaves only a plane already inside the zone to evade, with no look ahead.
    float avoid_s = 1.5f;             // looks this far ahead for a collision with any plane
    float avoid_u = 60.0f;            // and evades if their paths would pass this close (x size)
    float avoid_first_frac = 0.5f;    // the share of avoid_s wave 1's rookies see,
    float avoid_best_frac = 1.0f;     // never more than this,
    float avoid_step_frac = 0.1f;     // more by this each wave
    float escape_pitch_deg = 30.0f;   // an evading climb or dive, as steep as a pull-up
    float dogfight_u = 350.0f;        // closer than this there's no setting up: it fights
    float climb_max_s = 8.0f;         // a climb or a head-on line-up lasts at most this long
    float floor_u = 40.0f;            // pulls up so as never to go below this
    float edge_margin_u = 250.0f;     // turns back this far inside the soft edges
    float dive_height_u = 80.0f;      // dive-and-climb: climbs to this far above you first
    float head_on_run_u = 400.0f;     // head-on: lines up from this far in front
    float extend_s = 1.5f;            // flies clear this long after a pass
    float escort_break_u = 600.0f;    // escorts fight you within this of their bombers
    float escort_return_u = 1200.0f;  // and go back to them beyond this
    float attack_break_u = 350.0f;    // an attack plane breaks off its run for a player or escort
                                      // this close (or when hit); it flies its run at its own
                                      // height (PlaneType::attack_ft, #247)
    float attack_climb_floor = 0.85f; // a climb on its run eases off nearing this share of its
    float attack_climb_ease = 0.15f;  // run speed, over this share above it

    friend constexpr bool operator==(const AiParams&, const AiParams&) = default;
};

// How good this wave's flak, bombers' gunners and your SOS escort are, at their best by wave 7. (An
// enemy fighter's skill is its plane type's: enemy_skill, core/waves.hpp, #432.)
[[nodiscard]] Skill skill_of(const AiParams& p, int wave) noexcept;
// How well a player's rear gunner aims, whatever the wave or settings: halfway between the
// enemy's first and best aim, and the same for reaction (design/flight.md, Your rear gunner).
[[nodiscard]] Skill gunner_skill(const AiParams& p) noexcept;

// The ways out of a collision a pilot tries (design/flight.md, Enemies: Evading collisions).
enum class Escape : std::uint8_t {
    Left,  // a hard turn left, level
    Right, // a hard turn right, level
    Climb,
    Dive,
};

// The most players in one game (design/multiplayer.md): seat s flies body s (core/seats.hpp).
inline constexpr int kMaxSeats = 8;

// One enemy pilot.
struct Pilot {
    int body = -1;  // the plane it flies (World::bodies)
    int target = 0; // the plane it hunts
    Duty duty = Duty::Hunt;
    int raid = 0;                 // a bomber's or escort's raid
    float course_deg = 180.0f;    // a bomber's heading, held
    float height_u = 0.0f;        // and height (an attack plane's on its run too)
    float cruise_u_s = 0.0f;      // and speed (escorts keep station at it; attack planes run at it)
    float station_right_u = 0.0f; // an escort's place, from the formation
    float station_ahead_u = 0.0f;
    bool engaged = false; // an escort that has broken off to fight
    bool through = false; // a bomber or attack plane counted as reaching your base
    std::array<GunnerState, kGunners> gunners{};
    Style style = Style::Turn;
    Phase phase = Phase::Pursue; // its style's own step
    Phase doing = Phase::Pursue; // what it's doing this tick (the step, or pulling up and so on)
    Skill skill{};
    float phase_s = 0.0f;    // time left in a timed phase
    bool fighting = false;   // it has closed with its target: no setting up until they've parted
    bool set_up = false;     // this climb or line-up has started (its timer and height are set)
    float climb_to_u = 0.0f; // dive-and-climb: the height this climb is for, fixed at its start
    float dodge_s = 0.0f;    // still evading a collision for this long,
    Escape escape = Escape::Left; // this way,
    int dodge_from = -1;          // from this plane,
    float dodge_apart = 0.0f;     // whose pass looked this near (a share of the zone) then
    float look_s = 0.0f;          // until it looks at its target again
    // What it saw last: its target's position and velocity.
    float seen_x = 0.0f;
    float seen_y = 0.0f;
    float seen_z = 0.0f;
    float seen_vx = 0.0f;
    float seen_vy = 0.0f;
    float seen_vz = 0.0f;
    float seen_age_s = 0.0f;
    // (A bot's: how fast it was turning, by its heading at the look before.)
    float seen_turn_deg_s = 0.0f;
    float seen_heading_deg = 0.0f;
    int seen_body = -1;
    float aim_off_deg = 0.0f; // its current error, across and up or down
    float aim_off_pitch_deg = 0.0f;
    float side = 1.0f;      // which way it breaks
    bool hold_fire = false; // training: its guns stay cold
    bool hurt = false;      // the player has damaged or rammed it
    bool counted = false;   // already counted as a kill
    bool friendly = false;  // your escort, not an enemy
    bool leaving = false;   // the escort heading home (a bot: home to land)
    // A bot's pilot (#361 step 3, core/bot_ai.hpp). A seat's is kept in its seat, never in
    // World::pilots, so its plane is a teammate's; its orders (bot_command) pick its target and
    // ward, and it holds fire with a teammate in line its rounds could hit. (A loose bot's, below,
    // is in World::pilots.)
    bool bot = false;
    // A bot flying on off its seat (step 3C): a player joined into seat `bot_seat` and waits in
    // the Hangar. It's in World::pilots, `friendly`, flown as the escort is (its orders
    // fly_bots's); `leaving` once that player takes off (neutral: home, and no enemy's target).
    int bot_seat = -1;
    // A bot's fight (#375, core/bot_fight.hpp), the host's alone and never sent: the enemy on its
    // tail, how long it's been there, and whether it has noticed it (and acted); what's left of
    // its break, and the enemy it breaks from; and, on a wing, the enemy seen attacking the player
    // it guards (`wing_ward`), that player's attacker till it's down or gone.
    int attacker = -1;
    float attacker_s = 0.0f;
    bool noticed = false;
    float break_s = 0.0f;
    int break_from = -1;
    int wing_threat = -1;
    int wing_ward = -1;
    // By its skill (#432): whether it reads its shot right this look (Skill::judge); how long it
    // has been after its target without firing; and how long an enemy has been attacking the player
    // it guards.
    bool reads_shot = true;
    float dry_s = 0.0f;
    float help_wait_s = 0.0f;
    float stale_s = 0.0f; // circling it, near, without a shot
    // An enemy's (#432): whether it picks the biggest threat or just the nearest (Skill::choice,
    // settled as it arrives); how long it has pressed this attack, near; and what's left of flying
    // clear after breaking it off.
    bool picks_well = true;
    float press_s = 0.0f;
    float clear_s = 0.0f;
    int escort_by = -1; // an escort plane that has damaged or rammed it
    // Multiplayer (core/seats.hpp): the player an escort covers, and how much damage each player
    // has done to this plane (its kill goes to whoever did the most).
    int ward = 0;
    std::array<float, kMaxSeats> damage_by{};
    // For the kill feed (core/kill_feed.hpp), the host's alone and never sent: what last hit this
    // plane (a body, -2 flak, -1 nothing), what it last ran into with a blow that finished it (or
    // stopped its engine), and whether its loss has been told.
    int last_hit = -1;
    int rammed_by = -1;
    bool told = false;
};

// A new pilot for the body, hunting body 0 (the player), starting its style's first phase.
[[nodiscard]] Pilot new_pilot(int body, Style style, Skill skill, Rng& rng) noexcept;

// What the pilot asks of its plane this tick.
[[nodiscard]] InputCommand ai_command(Pilot& p, const World& world, const Rules& rules,
                                      Rng& rng) noexcept;

// A bot's orders for a tick (core/bot_ai.hpp, #361 step 3): what its pilot is to do.
enum class BotDo : std::uint8_t {
    Hunt,   // go after plane `body`, as an enemy fighter goes after you
    Guard,  // keep station on plane `body`'s wing (Pilot::station_*), fighting what comes near it
    Home,   // fly south, to land over the edge
    Circle, // circle over (x, y) at height z, fighting what comes near
};
struct BotOrder {
    BotDo what = BotDo::Guard;
    int body = 0;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};
// What a bot's pilot asks of its plane this tick, on its orders: on a Hunt, the fight a player
// would fly (bot_fight, core/bot_fight.hpp, #375); on station, home or circling, the escort's
// flying (ai_command). Its Turn-Fight style and skill are its own. With `hold_fire` (out of
// rounds) it stays by the one it guards, whatever comes.
[[nodiscard]] InputCommand bot_command(Pilot& p, const BotOrder& o, const World& world,
                                       const Rules& rules, Rng& rng) noexcept;
// Body `body` is a bot gone neutral (#361 step 3C): on its way home, and no target of the enemy's
// (fighters, flak or gunners), though stray rounds can hit it (owner).
[[nodiscard]] bool neutral_bot(const World& w, int body) noexcept;

// After a tick's moves and hits: an attack plane on its run that a player's or an escort's round
// hit this tick (not a bomb's blast), or with a player or escort within attack_break_u of it, is
// provoked: it breaks off for good and hunts like any wave fighter.
void provoke_attackers(World& w, const Rules& rules) noexcept;

} // namespace wof
