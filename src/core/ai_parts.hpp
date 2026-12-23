#pragma once

#include <cstdint>

#include "core/ai.hpp"
#include "core/fire.hpp"
#include "core/input.hpp"

namespace wof {

struct World;
struct Rules;
struct Body;
struct PlaneRules;
struct FlightParams;

// The enemy pilots' own pieces (core/ai.cpp), shared with the bots' fighting (core/bot_fight.hpp,
// #375) so a bot steers, keeps clear of collisions, the ground and the stall, and holds fire with a
// teammate in line just as they do. Internal to core: nothing outside the pilots uses them.
// (on_fire, a burning engine, is core/fire.hpp's.)
namespace ai_parts {

// What a pilot wants to do this tick.
struct Wish {
    float heading = 0.0f;
    float pitch = 0.0f;
    bool shoot = false;
    bool slow = false;
};

// An angle in degrees as -180..180.
[[nodiscard]] float wrap180(float deg) noexcept;
// The compass bearing of a ground offset.
[[nodiscard]] float bearing(float dx, float dy) noexcept;
// A pilot turns as hard as it can for a heading this far off (degrees), and less nearer it.
inline constexpr float kFullTurnDeg = 8.0f;
// -1..1 as an axis of an input command.
[[nodiscard]] std::int8_t to_axis(float v) noexcept;
// The nose angle for gaining or losing `dz` of height.
[[nodiscard]] float climb_pitch(float dz) noexcept;
// The throttle to hold a speed: up when slow, back when fast.
[[nodiscard]] std::int8_t throttle_for(float speed, float want) noexcept;
// The controls for a wish: the stick toward its heading and pitch, and the throttle.
void steer(InputCommand& c, const Wish& w, const Body& self, const FlightParams& f,
           std::int8_t throttle) noexcept;
// The flying every duty shares at the end: not into the ground (a pull-up, Phase::Recover) or a
// stall.
void keep_flying(Pilot& p, const Body& self, const PlaneRules& plane, const AiParams& a,
                 Wish& w) noexcept;
// Evading collisions (design/flight.md, Enemies): true while it's evading (Phase::Break), its
// wish's heading and pitch the escape's.
bool evade(Pilot& p, const World& world, const Rules& rules, const Body& self, Wish& w) noexcept;
// A bot goes after another enemy, or one it had left: a look at it now, its turn not yet known,
// and its chase afresh.
void new_target(Pilot& p) noexcept;
// A tick of watching its target: a look at it now and then (its skill's reaction), its aim off by
// up to its skill's error and its shot read right or not (Skill::judge). Between looks the target
// is where it was heading: Pilot::seen_*, seen_age_s.
void watch(Pilot& p, const Rules& rules, const Body& target, Rng& rng) noexcept;
// On its shot, a good pilot turns with its target instead of after it: nosing toward where the aim
// is alone leaves it trailing a turning enemy for good. Sets the turn to hold the aim point
// (ax, ay), a round's `flight_s` away, by its skill (Skill::track), and returns the share of its
// full turn this takes, right positive.
float turn_with(InputCommand& c, const Pilot& p, const Wish& w, const Body& self,
                const FlightParams& f, float ax, float ay, float flight_s) noexcept;
// A clumsy pilot never turns as hard as its plane can (Skill::turn).
void turn_by_skill(InputCommand& c, const Skill& s) noexcept;
// Another plane close enough in front to be in the way of this pilot's rounds: for a bot, a
// teammate its rounds could hit.
[[nodiscard]] bool friend_in_line(const World& w, const Pilot& p, const Body& self,
                                  float range) noexcept;

} // namespace ai_parts
} // namespace wof
