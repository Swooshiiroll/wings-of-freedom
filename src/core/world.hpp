#pragma once

#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "core/ai.hpp"
#include "core/base.hpp"
#include "core/body.hpp"
#include "core/damage.hpp"
#include "core/flak.hpp"
#include "core/flight.hpp"
#include "core/gunners.hpp"
#include "core/input.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"
#include "core/rng.hpp"
#include "core/score.hpp"
#include "core/seats.hpp"
#include "core/targeting.hpp"
#include "core/targets.hpp"
#include "core/upgrades.hpp"
#include "core/waves.hpp"
#include "core/weapons.hpp"

namespace wof {

inline constexpr int kTicksPerSecond = 60;
inline constexpr float kTickSeconds = 1.0f / static_cast<float>(kTicksPerSecond);

// The battle area's edges (design/flight.md, World and view; tuning.txt `edge.*`).
struct EdgeParams {
    float warning_u = 200.0f;  // a warning shows this close to the east, west or north edge
    float countdown_s = 10.0f; // past one of them, this long to fly back in

    friend constexpr bool operator==(const EdgeParams&, const EdgeParams&) = default;
};

// A fitted plane: a type and what's on each of its parts (design/hangar_parts.md).
struct Fit {
    PlaneId type = PlaneId::P12E;
    Outfit outfit{};

    friend constexpr bool operator==(const Fit&, const Fit&) = default;
};

// Everything step() needs to know about the rules.
// - `flight` and `damage` are the base: what every plane shares (gravity, the ceiling, the hit
//   table...).
// - `planes` holds each plane type's own rules, worked out from its real stats with `scale`
//   (core/plane_rules.hpp). Call rederive() after changing the base or the scale.
// - `fitted` holds the rules of each plane with upgrades in `fits`, which a body flies by its
//   `fit` (players' planes; add_fit() adds one).
struct Rules {
    FlightParams flight;
    EdgeParams edge;
    WeaponParams weapon;
    TargetParams targets;
    DamageParams damage;
    PlaneScale scale;
    AiParams ai;
    WaveParams wave;
    GunnerParams gunner;
    FlakParams flak;
    UpgradeParams upgrade;
    ScoreParams score;
    Prices price;
    AutoTargetParams autotarget;
    BaseParams base;
    MpParams mp;
    // Game options (settings.txt), not tuning: how the players' and the AI pilots' rounds judge
    // height.
    HeightRule height_rule = HeightRule::Forgiving;
    HeightRule enemy_height_rule = HeightRule::Forgiving;
    // Off: nothing collides with a player's plane in mid-air. Singleplayer's; multiplayer has the
    // lobby's Match::enemy_collisions, and friendly fire for teammates (core/seats.hpp).
    bool player_collisions = true;
    std::vector<PlaneRules> planes =
        with_factory_fits(derive_roster(flight, damage, scale), upgrade);
    // The same planes as enemies fly them: weaker engines.
    std::vector<PlaneRules> enemy_planes = weaken_engines(planes, damage.enemy_engine_share);
    std::vector<Fit> fits;
    std::vector<PlaneRules> fitted;

    void rederive() {
        planes = with_factory_fits(derive_roster(flight, damage, scale), upgrade);
        enemy_planes = weaken_engines(planes, damage.enemy_engine_share);
        fitted.clear();
        for (const Fit& f : fits) {
            fitted.push_back(fit_plane(f.type, f.outfit, flight, damage, scale, upgrade));
        }
    }
    // Adds a fitted plane; returns the index bodies fly it by.
    int add_fit(const Fit& f) {
        fits.push_back(f);
        fitted.push_back(fit_plane(f.type, f.outfit, flight, damage, scale, upgrade));
        return static_cast<int>(fits.size()) - 1;
    }
    // Puts another plane in fit `i` (a multiplayer seat's, from its Hangar): for the next body
    // made with it, never one flying it now.
    void set_fit(std::size_t i, const Fit& f) {
        if (i < fits.size() && i < fitted.size()) {
            fits[i] = f;
            fitted[i] = fit_plane(f.type, f.outfit, flight, damage, scale, upgrade);
        }
    }

    friend bool operator==(const Rules&, const Rules&) = default;
};

// A plane's own rules: with its upgrades if it flies a fit of its type, else the stock plane's
// (an enemy's with its weaker engines).
[[nodiscard]] const PlaneRules& plane_of(const Rules& rules, const Body& b) noexcept;

// The engine a plane flies on now: limp mode's share of the healthy power, or a damaged engine's
// lower top speed and thrust, else its own. step() flies with it, and so do the pilots' looks
// ahead (core/ai), so a damaged plane isn't expected to climb like a healthy one.
[[nodiscard]] Aero aero_now(const Body& b, const PlaneRules& plane, const Handling& h) noexcept;

// Everything that flies, and what it fires. Any number of planes; nothing here assumes there is
// only one player.
struct World {
    std::vector<Body> bodies;
    std::vector<Round> rounds;
    std::vector<Bomb> bombs;
    std::vector<Target> targets; // practice targets
    std::vector<Event> events;   // what happened in the last tick
    std::vector<Pilot> pilots;   // the enemy planes' AI pilots
    std::vector<Crew> crews;     // players' planes' gunners, by body (a pilot keeps its own)
    WaveState waves;             // when enemies arrive, and the kill count
    FlakField flak;              // the enemy's guns on the ground
    BaseState base;              // the runway, the SOS and the escort (design/base.md)
    // The pairs of planes (body indices, the lower first) that have collided and still overlap: a
    // broken plane flies on, falling, so the same collision isn't counted again each tick (#239).
    std::vector<std::pair<int, int>> touching;
    Rng rng{0x5eedu}; // where hits land; seed it per run
    std::int64_t tick = 0;
    // Multiplayer (core/seats.hpp): a seat per player, seat s flying body s, at most kMaxSeats
    // (start_seats keeps to it). Empty in singleplayer, which then plays exactly as it always has.
    std::vector<Seat> seats;
    Match match;
};

// A plane of a type, ready for a run: in the air with the start values, armed with its guns and
// bombs, and undamaged. `fit` is its upgrades (Rules::add_fit), or -1 for the stock plane.
[[nodiscard]] Body new_plane(const Rules& rules, PlaneId type, float x, float y, float heading_deg,
                             int fit = -1) noexcept;

// Plane-to-plane collisions (design/flight.md, Collisions): two flying planes within twice the
// collision radius across and the collision height of each other touch. The one with less total
// HP breaks: it loses the part nearest the other plane (collision_part) and falls by that part's
// rule (design/crash_sites.md, Mid-air collisions); the other takes damage equal to what it had
// left, spread evenly over its parts. Equal totals break both. A pair collides once while it
// overlaps (World::touching). Practice drones don't collide. With player_collisions off,
// pairs with a player's plane in them pass through each other; enemies still collide
// (multiplayer: can_collide's lobby settings). In multiplayer each plane's loss counts against the
// other (note_hurt).
void collide(World& w, const Rules& rules);

// The part of `b` nearest `other` (design/crash_sites.md, Mid-air collisions): the line from the
// other plane's middle through this one's, run through its hit zones (core/hitbox.hpp); the first
// zone it touches. A wing, an engine, the cockpit, the body (Fuselage) or the tail; a twin's nose,
// with its engines out on the wings, is body. No random odds.
[[nodiscard]] Part collision_part(const Body& b, const Body& other, const Rules& rules) noexcept;

// Breaks a part outright, so the plane falls by its rule: a wing spins, the tail (and the body,
// which breaks behind the wing) flips, the pilot is killed, an engine stops (and the glide rules
// follow).
void break_part(Body& b, Part p, const DamageParams& d) noexcept;

// Developer tool (F5, F6): `count` hits of `damage` on a plane from `from`, placed as real ones
// are: rounds at random points across it, or a blast's pieces for HitFrom::Burst.
void debug_hits(World& w, std::size_t body, HitFrom from, float damage, int count,
                const Rules& rules);

// Developer tool (the number pad): one hit on a chosen part, a quarter of its full health, or one
// wound for the pilot.
void debug_damage(World& w, std::size_t body, Part part, const Rules& rules);

// The ground and the edges, after a plane has moved:
// - touching the ground is a crash;
// - crossing the south edge is a landing at base, or, with the runway `closed`, starts the plane
//   turning itself back;
// - near the east, west or north edge a warning shows, and past one a countdown runs: flying
//   back in stops it (it starts from the top next time), and at 0 the plane self-destructs.
void apply_edges(Body& b, const EdgeParams& e, float dt, bool closed = false) noexcept;

// One flying plane's tick on its command, as step() runs it: it flies, fires its guns and bombs
// (its gunners too, unless `gunners` is false), and meets the edges. A multiplayer client runs it
// for its own plane, ahead of the host (core/net_play.hpp), without the gunners, whose aim is
// the host's.
void fly_body(World& world, const Rules& rules, std::size_t i, InputCommand cmd,
              bool gunners = true);

// Advances the world one tick (1/60 s): the targets move, each plane flies and fires, then the
// rounds and bombs move and hit. commands[i] drives bodies[i]; a body without a command gets no
// input. Bodies whose flight has ended stay where they are. `events` holds this tick's events.
void step(World& world, std::span<const InputCommand> commands, const Rules& rules);

// One tick of flight for the players' planes only (commands[i] drives bodies[i], a body with an AI
// pilot is left alone), by the same rules step() flies them by, and nothing else: the targets,
// waves, flak, AI pilots, rounds, hits, fires and edges all wait, and the world's tick doesn't
// count. The mission intro (design/flight.md, A run's opening) flies your plane on, with no
// controls, while everything else holds still.
void fly_players(World& world, std::span<const InputCommand> commands, const Rules& rules);

} // namespace wof
