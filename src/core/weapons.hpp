#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/body.hpp"
#include "core/input.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"

namespace wof {

struct World;
struct Rules;

// How guns judge height against other planes (design/flight.md, Weapons): a game option.
enum class HeightRule : std::uint8_t {
    Forgiving, // a round hits a plane within ±band_forgiving_u of its height (the default)
    Strict,    // within ±band_strict_u
    AutoAim,   // rounds angle toward a target near the nose and near your height
};
inline constexpr int kHeightRules = 3;

// A rule's name in settings.txt and on the command line: loose, tight or auto (#361; it was
// forgiving and strict, which still read).
[[nodiscard]] const char* height_rule_name(HeightRule r) noexcept;
bool parse_height_rule(std::string_view text, HeightRule& out) noexcept;
// The rule your own rounds are judged by, for your gauge and height bars to go by (#441): in a
// multiplayer battle the host's Player Aiming Tolerance, else (and under User) `yours`, your own
// Aiming Tolerance.
[[nodiscard]] HeightRule your_height_rule(const World& w, HeightRule yours) noexcept;

// What a round of each calibre does (design/planes.md, Guns by calibre). The cannons' damage keeps
// the real calibres' proportions, and the machine guns' is the owner's balance tune (#429); speed
// and life are game values (real muzzle velocities would make rounds near instant).
struct CalibreParams {
    float damage = 1.0f;
    float speed_u_s = 360.0f; // on top of the plane's own speed
    float life_s = 0.8f;
    bool all_tracers = false; // every round a tracer (the slow-firing 37 and 57 mm, #265)

    friend constexpr bool operator==(const CalibreParams&, const CalibreParams&) = default;
};

// The weapons' numbers that aren't a plane's own (tuning.txt `weapon.*`, `calibre.*`), all (start)
// values. Each plane's guns and bombs are its real ones (core/planes.hpp).
struct WeaponParams {
    // Rifle calibre (.30 / 7.92 mm), heavy machine gun (.50 / 12.7 mm), 20 mm cannon, and the
    // Hurricane IID's 40 mm (#246): about 18 a hit, the 20 mm's scaled by the cube root of the 3 lb
    // shot's weight; a slow round (1,870 ft/s against the Hispano's 2,880), strong against the
    // ground, hard to hit a plane with.
    std::array<CalibreParams, kCalibres> calibres{{
        // The machine guns hit harder (owner's balance tune, #429, v0.1.1-3): 3.5 and 6, from 1
        // and 2.5.
        {3.5f, 360.0f, 0.8f},
        {6.0f, 380.0f, 0.9f},
        {8.0f, 340.0f, 0.8f},
        {18.0f, 221.0f, 1.0f},
        // #265 (design/calibres.md): damage by the cube root of the shell's weight against the 20
        // mm's 8 at 0.12 kg (the MK 108 by its mine shell's explosive), speed by muzzle velocity
        // against the Hispano's 2,880 ft/s.
        {9.0f, 283.0f, 0.8f}, // Madsen 23 mm (est.: 175 g, 730 m/s)
        {13.0f, 196.0f,
         1.0f}, // MK 108: by its mine shell's 85 g of explosive (the weight rule gives 11); 505 m/s
        {11.0f, 356.0f, 0.8f},       // MK 101: 330 g, 920 m/s
        {14.0f, 314.0f, 0.8f, true}, // BK 3,7 (HE/AP)
        {23.0f, 346.0f, 0.8f, true}, // Molins 6-pdr: 2.86 kg shot, 2,930 ft/s
    }};
    int tracer_every = 3;         // one round in this many, per gun, is a tracer
    float muzzle_u = 9.0f;        // rounds start this far ahead of the plane's centre
    float hit_radius_u = 8.0f;    // a plane's body, for rounds; its wings reach further
    float body_half_u = 4.0f;     // passing further out than this, a round strikes a wing
    float strafe_radius_u = 6.0f; // rounds landing this close to a ground target's edge hit it
    float band_forgiving_u = 10.0f;
    float band_strict_u = 3.0f;
    float autoaim_cone_deg = 12.0f;
    float autoaim_height_u = 40.0f;
    float bomb_interval_s = 0.3f; // holding Space drops one this often
    float bomb_drop_u = 2.5f;     // bombs leave this far below the plane
    // A 100 lb bomb's blast; other weights scale with the cube root of the weight.
    float blast_radius_u = 20.0f;
    float blast_damage = 40.0f; // at the centre, falling to 0 at the edge

    friend constexpr bool operator==(const WeaponParams&, const WeaponParams&) = default;
};

// A round in flight.
struct Round {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    float life_s = 0.0f;
    int owner = -1; // the body that fired it
    bool tracer = false;
    float damage = 1.0f; // by its calibre
    // How far above (below, if negative) the plane's centre line its gun sat as the plane banked,
    // in the model's own u (#304), including a gun's own height (GunSpec::height_u). Looks only:
    // the round flies as if the plane were level, at its height and the guns' own spacing, as
    // banking only changes how the guns are seen (owner, 2026-12-09). Its tracer is drawn from the
    // gun the sprite shows and keeps that offset its whole flight, so the streaks stay as far
    // apart as the barrels look (owner, 2026-12-09).
    float lift_u = 0.0f;
    // And how far across the ground from the round its gun sat (u): a banked wing's gun is seen
    // closer in. Looks only too: the round keeps the guns' own spacing.
    float drawn_dx_u = 0.0f;
    float drawn_dy_u = 0.0f;
    // Multiplayer: the tick it was fired (World::tick), so a snapshot sends only new ones, and
    // whether a gunner fired it (a client predicts its own guns, not its gunner's).
    std::uint32_t born = 0;
    bool gunner = false;
    // The owner plane's gun slot it came from (0-3; 0 for flak), for its sound only: a near miss's
    // and a hit's calibre, on a client too, where a round's damage isn't sent (#408, E2).
    std::uint8_t gun = 0;

    friend constexpr bool operator==(const Round&, const Round&) = default;
};

// How far above its round's place a tracer is drawn, in view pixels at full size: its gun's lift,
// at the model's own height scale (core/iso.hpp's kModelHeightPxPerU, taller than altitude), as the
// sprite draws the gun (#304).
[[nodiscard]] float tracer_lift_px(const Round& r) noexcept;
// Whether a round is a laser bolt (its owner's gun is a laser, the XF-77 Starling's L-7s): drawn as
// a bright red bolt and every round a tracer.
[[nodiscard]] bool laser_round(const World& w, const Round& r) noexcept;

// A bomb falling.
struct Bomb {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    int owner = -1;
    float radius_u = 20.0f; // its blast, by its weight
    float damage = 40.0f;
    std::uint32_t born = 0; // multiplayer: the tick it was dropped (World::tick)

    friend constexpr bool operator==(const Bomb&, const Bomb&) = default;
};

// A bomb's blast by its weight: the 100 lb blast scaled by the cube root of the weight.
struct Blast {
    float radius_u = 0.0f;
    float damage = 0.0f;
};
[[nodiscard]] Blast blast_of(float weight_lb, const WeaponParams& p) noexcept;

// Something that happened this tick, for the front end's effects and for damage (PR 4).
enum class EventKind : std::uint8_t {
    RoundHitPlane,  // who: the body hit; by: the shooter
    RoundHitTarget, // who: the target hit
    RoundGround,    // a round reached the ground at (x, y)
    Blast,          // a bomb burst at (x, y)
    BlastHitPlane,  // who: the body caught; damage: how much
    BlastHitTarget, // who: the target caught
    Collision,      // who: the plane broken (-1: both); by: the other
    WaveArrived,    // who: the wave's number; damage: how many planes; z: about their height
    EnemyDown,      // who: the enemy plane counted as a kill
    RaidArrived,    // who: the wave; by: escorts; damage: bombers; x, y, z: the formation
    BomberThrough,  // who: a bomber that reached your base
    FlakBurst,      // a heavy shell bursting at (x, y, z); damage: its radius
    FlakDown,       // who: the gun destroyed; by: the player; damage: 1 if heavy
    WaveCleared,    // who: the wave's number: everything of it is down or gone
    Fire,           // who: a plane whose fire changed; damage: the FireChange
    SosCalled,      // who: the player, or the seat whose plane called it (a player's or a bot's)
    EscortArrived,  // the escort is here
    RunwayOpened,   // the runway's closed time ran out
    // Multiplayer (core/seats.hpp); `who` is a seat.
    SeatLanded,   // damage: what the landing banked; part: 1 for an SOS landing
    SeatTookOff,  // damage: the TakeOff kind
    PlayerDown,   // by: what sent it down, its last hit then (a body, -2 flak, -1 nothing, or not
                  // sent down by damage, #423); damage: 1 for a teamkill
    SosAsked,     // who: the seat (a player or a bot) asking the others to confirm the SOS
    SosConfirmed, // who: a seat confirming it (a player holding SOS, or a bot's yes)
    SosLapsed,    // who: the seat that asked: not confirmed in time
    GameOver,     // every player was down at once
    SosRefused,   // who: the seat that asked; by: the bot that said no, ending it (#361 step 3B)
    PlaneLost,    // a row of the kill feed: written and read by core/kill_feed (#469)
};

struct Event {
    EventKind kind = EventKind::Blast;
    int who = -1;
    int by = -1;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float damage = 0.0f;
    std::int8_t part = -1; // a hit on a plane: the Part it landed on
    // A round's hit on a plane: the shooter's gun slot it came from (its Round::gun), for the
    // hit's sound (#408, E3); -1 for any other hit.
    std::int8_t gun = -1;

    friend constexpr bool operator==(const Event&, const Event&) = default;
};

// Fills a plane's guns and bomb racks with its real loads.
void arm(Body& b, const PlaneRules& plane) noexcept;

// A blast's damage at a distance from the burst: full at the centre, 0 at the edge and beyond.
[[nodiscard]] float blast_damage_at(const Blast& blast, float distance) noexcept;

// Rounds left in a plane's guns of one calibre.
[[nodiscard]] int rounds_left(const Body& b, const PlaneRules& plane, Calibre c) noexcept;

// Where a bomb released now would land (the bomb marker), worked out with the same steps the
// simulation uses, so it's exact.
struct GroundSpot {
    float x = 0.0f;
    float y = 0.0f;
};
[[nodiscard]] GroundSpot bomb_impact(const Body& b, const WeaponParams& p,
                                     const FlightParams& flight) noexcept;

// A falling bomb `alpha` (0..1) of the way from the last tick to this one, where it's drawn, as the
// planes are (#324). Each tick's fall moves it by its velocity, so a tick back it was exactly that
// far behind. Drawn at the tick itself, it jumped ahead of the view, which glides between ticks, by
// up to a tick's flight (6 px at 400 mph), so it jittered.
[[nodiscard]] Bomb bomb_between(const Bomb& m, float alpha) noexcept;
// A round in flight `alpha` of the way from the last tick to this one, where its tracer is drawn,
// the same way (owner, 2026-12-11). Rounds fly straight, so a tick back it was exactly its velocity
// behind. Every round is fired before the tick's move (`fire_weapons`, the gunners and flak run
// before `move_projectiles`), so a new one never steps back behind the point it was fired from.
[[nodiscard]] Round round_between(const Round& r, float alpha) noexcept;

// One tick of a bomb's fall, as the simulation moves it. True when it reaches the ground, with
// (gx, gy) where. A multiplayer client moves the bombs it's shown with it (core/net_play.hpp).
bool bomb_fall(Bomb& m, float gravity, float& gx, float& gy) noexcept;

// One tick of a body's weapons: guns while held, bombs while held (one every bomb_interval_s), and
// switching the heavy weapon. New rounds and bombs go into the world.
void fire_weapons(World& w, std::size_t body, const InputCommand& cmd, const Rules& rules);

// One tick of every round and bomb in the world: movement, hits, ground impacts and blasts, each
// recorded as an event.
void move_projectiles(World& w, const Rules& rules);

} // namespace wof
