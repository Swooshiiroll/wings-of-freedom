#include "core/waves.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include "core/ai.hpp"
#include "core/map.hpp"
#include "core/units.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

// The sides enemies come from: never the south, your way home.
enum class Side : std::uint8_t { North, East, West };
constexpr std::uint32_t kSides = 3;

constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;

// The nation an enemy fighter comes from (Enemy Nation(s), #361): in multiplayer one of those
// ticked at random, fighter by fighter (owner); otherwise, and with one ticked, the waves' own
// (singleplayer picks one nation for a run). No draw from the rng unless there's a choice.
Nation nation_for(World& w) {
    if (!seated(w)) {
        return w.waves.enemy;
    }
    const std::vector<Nation> ticked = ticked_nations(w.match.rules);
    if (ticked.size() == 1) {
        return ticked.front();
    }
    return ticked[w.rng.next_below(static_cast<std::uint32_t>(ticked.size()))];
}

// The type a fighter of wave n of `nation` flies: from that line's steps for it, either when there
// are two.
PlaneId fighter_of(World& w, const Rules& rules, int n, Nation nation) {
    const FighterLine line = fighter_line(nation);
    const TierSpan span = enemy_steps(n, rules.wave.tier_every, static_cast<int>(line.size()));
    const int step = span.lo == span.hi || w.rng.next_below(2) == 0 ? span.lo : span.hi;
    return line[static_cast<std::size_t>(step)];
}

// The same, its nation from the ticked ones (nation_for).
PlaneId fighter_for(World& w, const Rules& rules, int n) {
    return fighter_of(w, rules, n, nation_for(w));
}

// An enemy fighter's style (Enemy Fighting Style, #361): Mixed is today's random pick; any other
// is every fighter's, with no draw from the rng.
Style style_for(World& w) {
    switch (w.match.rules.style) {
    case FightStyle::TurnFight:
        return Style::Turn;
    case FightStyle::ClimbDive:
        return Style::DiveClimb;
    case FightStyle::HitRun:
        return Style::HeadOn;
    case FightStyle::Mixed:
        break;
    }
    return static_cast<Style>(w.rng.next_below(kStyles));
}

// Where waves are aimed: the player, or in multiplayer the flying players' middle at their average
// height (design/multiplayer.md).
struct Focus {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};
[[nodiscard]] Focus focus_of(const World& w) noexcept {
    if (seated(w)) {
        return {w.match.mid_x, w.match.mid_y, w.match.mid_z};
    }
    const Body& player = w.bodies.front();
    return {player.x, player.y, player.z};
}

// A side with room on the map for fighters to appear out_u from the player, at random.
Side pick_side(World& w, const Rules& rules) {
    const Focus player = focus_of(w);
    const float out = rules.wave.out_u;
    const float margin = rules.edge.warning_u;
    std::array<Side, kSides> room{};
    std::uint32_t n = 0;
    if (player.y + out <= static_cast<float>(kMapDepthU) - margin) {
        room[n++] = Side::North;
    }
    if (player.x + out <= static_cast<float>(kMapWidthU) - margin) {
        room[n++] = Side::East;
    }
    if (player.x - out >= margin) {
        room[n++] = Side::West;
    }
    // Nowhere (only with a huge out_u): any side, as far as the map goes.
    return n > 0 ? room[w.rng.next_below(n)] : static_cast<Side>(w.rng.next_below(kSides));
}

// One enemy fighter in from a side, out_u from the player and heading for them, near their height:
// abreast of the player or north of them (design/flight.md, Waves). Returns its height.
float arrive(World& w, const Rules& rules, Side side, int index) {
    const WaveParams& p = rules.wave;
    const Focus player = focus_of(w);
    const float margin = rules.edge.warning_u;
    const float along = static_cast<float>(index) * p.spread_u;
    // North: within 40 degrees either way. East and west: up to 30 degrees north of abreast.
    const float r = w.rng.next_float();
    const float from = side == Side::North  ? (r - 0.5f) * 80.0f
                       : side == Side::East ? 90.0f - r * 30.0f
                                            : 270.0f + r * 30.0f;
    float x = player.x + std::sin(from * kToRad) * p.out_u;
    float y = player.y + std::cos(from * kToRad) * p.out_u;
    (side == Side::North ? x : y) += along;
    x = std::clamp(x, margin, static_cast<float>(kMapWidthU) - margin);
    y = std::clamp(y, margin, static_cast<float>(kMapDepthU) - margin);
    const float toward = std::atan2(player.x - x, player.y - y) / kToRad;
    const float heading = toward < 0.0f ? toward + 360.0f : toward;
    const PlaneId type = fighter_for(w, rules, w.waves.current);
    const float offset = (w.rng.next_float() * 2.0f - 1.0f) * p.height_spread_u;
    const Style style = style_for(w);
    const float level = pilot_level(rules, type, w.waves.current, w.rng);
    spawn_wave_fighter(w, rules, type, style, enemy_skill(rules, level), x, y, player.z + offset,
                       heading);
    return w.bodies.back().z;
}

// Wave n's raid: bombers in a V from the north edge, straight for your base, with their escorts.
void raid(World& w, const Rules& rules, int n) {
    const WaveParams& p = rules.wave;
    const int count = raid_size(n, p.raid_every);
    const int escorts = raid_escorts(n, p.raid_every);
    // One nation per raid: at random among those ticked in a network game (owner, #361).
    const Nation nation = nation_for(w);
    const Bombers fleet = bombers_of(nation);
    const PlaneId type = n >= p.raid_later ? fleet.later : fleet.early;
    const PlaneType& t = plane_type(type);

    const auto width = static_cast<float>(kMapWidthU);
    const float base_x = width * 0.5f;
    const float wide = p.raid_spacing_u * 2.0f;
    const float x = std::clamp(base_x + (w.rng.next_float() * 2.0f - 1.0f) * p.raid_x_u,
                               wide + rules.edge.warning_u, width - wide - rules.edge.warning_u);
    const float y = static_cast<float>(kMapDepthU) - p.edge_inset_u;
    const float course = std::atan2(base_x - x, -y) / kToRad;
    const float heading = course < 0.0f ? course + 360.0f : course;
    const float top = std::max(p.raid_low_u, t.raid_top_ft / kFeetPerU);
    const float z = p.raid_low_u + w.rng.next_float() * (top - p.raid_low_u);

    std::vector<PlaneId> guard;
    for (int e = 0; e < escorts; ++e) {
        guard.push_back(fighter_of(w, rules, n, nation)); // the raid's nation
    }
    // The bombers' gunners go by the wave; each escort by its own type, as the wave's fighters.
    const std::size_t before = w.pilots.size() + static_cast<std::size_t>(count);
    spawn_raid(w, rules, type, count, guard, skill_of(rules.ai, n), x, y, z, heading);
    for (std::size_t e = 0; e < guard.size(); ++e) {
        Pilot& pilot = w.pilots[before + e];
        pilot.skill = enemy_skill(rules, pilot_level(rules, guard[e], n, w.rng));
        pilot.picks_well = w.rng.next_float() < pilot.skill.choice;
    }
    // who: the wave; by: its escorts; damage: its bombers; x, y, z: the formation.
    w.events.push_back(
        Event{EventKind::RaidArrived, n, escorts, x, y, z, static_cast<float>(count)});
}

// An enemy's plane, with its weaker engines.
void make_enemy(Body& b, const Rules& rules) noexcept {
    b.enemy = true;
    repair(b, plane_of(rules, b).damage);
}

} // namespace

float type_level(const SkillParams& p, PlaneId type, int n, int every) noexcept {
    const int first = std::max(0, line_step(type)) * std::max(1, every) + 1;
    const auto waves = static_cast<float>(std::max(0, n - first));
    return std::clamp(kWorstLevel + p.wave_step * waves, kWorstLevel, kBestLevel);
}

float pilot_level(const Rules& rules, PlaneId type, int n, Rng& rng) noexcept {
    const float mix = (rng.next_float() * 2.0f - 1.0f) * rules.skill.wave_mix;
    return std::clamp(type_level(rules.skill, type, n, rules.wave.tier_every) + mix, kWorstLevel,
                      kBestLevel);
}

Skill enemy_skill(const Rules& rules, float level) noexcept {
    const AiParams& a = rules.ai;
    const float ahead =
        a.avoid_first_frac + a.avoid_step_frac * (std::max(kWorstLevel, level) - kWorstLevel);
    return skill_at(rules.skill, level, std::min(a.avoid_best_frac, ahead));
}

void spawn_fighter(World& w, const Rules& rules, PlaneId type, Style style, Skill skill, float x,
                   float y, float z, float heading_deg) {
    Body b = new_plane(rules, type, x, y, heading_deg);
    make_enemy(b, rules);
    const PlaneRules& plane = plane_of(rules, b);
    b.z = std::clamp(z, rules.ai.floor_u + 20.0f, plane.flight.ceiling_u - 20.0f);
    b.speed_u_s = plane.flight.max_level_u_s * 0.8f;
    b.throttle = 1.0f;
    w.pilots.push_back(new_pilot(static_cast<int>(w.bodies.size()), style, skill, w.rng));
    w.bodies.push_back(b);
}

void spawn_wave_fighter(World& w, const Rules& rules, PlaneId type, Style style, Skill skill,
                        float x, float y, float z, float heading_deg) {
    spawn_fighter(w, rules, type, style, skill, x, y, z, heading_deg);
    if (!plane_type(type).attacker) {
        return;
    }
    const Body& b = w.bodies.back();
    Pilot& pilot = w.pilots.back();
    pilot.duty = Duty::Attack;
    pilot.height_u = std::clamp(plane_type(type).attack_ft / kFeetPerU, rules.ai.floor_u + 20.0f,
                                plane_of(rules, b).flight.ceiling_u - 20.0f);
    pilot.cruise_u_s = b.speed_u_s;
}

void spawn_raid(World& w, const Rules& rules, PlaneId bomber, int count,
                std::span<const PlaneId> escorts, Skill skill, float x, float y, float z,
                float heading_deg) {
    const WaveParams& p = rules.wave;
    float cruise = plane_type(bomber).cruise_mph * rules.scale.u_per_mph;
    for (const PlaneId type : escorts) {
        // An escorted formation flies no faster than its escorts can hold.
        const Body probe = new_plane(rules, type, 0.0f, 0.0f, 0.0f);
        cruise = std::min(cruise, plane_of(rules, probe).flight.max_level_u_s * 0.9f);
    }

    const int id = ++w.waves.raids;
    const float fx = std::sin(heading_deg * kToRad); // forward
    const float fy = std::cos(heading_deg * kToRad);
    const float rx = fy; // right
    const float ry = -fx;
    const auto place = [&](float right, float ahead) {
        return std::pair{x + rx * right + fx * ahead, y + ry * right + fy * ahead};
    };
    for (int i = 0; i < count; ++i) {
        // A pair abreast; larger formations a V behind the leader.
        const int rank = (i + 1) / 2;
        const float side = i % 2 == 1 ? -1.0f : 1.0f;
        const float right = count == 2 ? (i == 0 ? -0.5f : 0.5f) * p.raid_spacing_u
                                       : side * static_cast<float>(rank) * p.raid_spacing_u;
        const float ahead = count == 2 ? 0.0f : -static_cast<float>(rank) * p.raid_back_u;
        const auto [bx, by] = place(right, ahead);
        Body b = new_plane(rules, bomber, bx, by, heading_deg);
        make_enemy(b, rules);
        b.z = z;
        b.speed_u_s = cruise;
        b.throttle = 0.8f;
        Pilot pilot = new_pilot(static_cast<int>(w.bodies.size()), Style::Turn, skill, w.rng);
        pilot.duty = Duty::Bomb;
        pilot.raid = id;
        pilot.course_deg = heading_deg;
        pilot.height_u = z;
        pilot.cruise_u_s = cruise;
        w.pilots.push_back(pilot);
        w.bodies.push_back(b);
    }
    for (std::size_t e = 0; e < escorts.size(); ++e) {
        const float side = e % 2 == 0 ? 1.0f : -1.0f;
        const float right = side * (static_cast<float>(count / 2 + 1) * p.raid_spacing_u);
        const auto [ex, ey] = place(right, 60.0f);
        Body b = new_plane(rules, escorts[e], ex, ey, heading_deg);
        make_enemy(b, rules);
        b.z = z + 20.0f;
        b.speed_u_s = cruise;
        b.throttle = 0.8f;
        const Style style = style_for(w);
        Pilot pilot = new_pilot(static_cast<int>(w.bodies.size()), style, skill, w.rng);
        pilot.duty = Duty::Escort;
        pilot.raid = id;
        pilot.cruise_u_s = cruise;
        pilot.station_right_u = right;
        pilot.station_ahead_u = 60.0f;
        w.pilots.push_back(pilot);
        w.bodies.push_back(b);
    }
}

WaveState start_waves(const Rules& rules, Nation enemy, int first) noexcept {
    WaveState s;
    s.enabled = true;
    s.enemy = enemy;
    s.next = std::max(1, first);
    s.timer_s = rules.wave.first_s;
    return s;
}

int enemies_alive(const World& w) noexcept {
    int n = 0;
    for (const Pilot& p : w.pilots) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        // (Not a bot flying on off its seat, a friendly one: #361 step 3C.)
        const bool wave_plane = !p.friendly && (p.duty == Duty::Hunt || p.duty == Duty::Attack);
        n += wave_plane && b.outcome == Outcome::Flying && !b.damage.going_down ? 1 : 0;
    }
    return n;
}

bool wave_up(const World& w) noexcept {
    if (w.waves.waiting > 0) {
        return true;
    }
    return std::any_of(w.pilots.begin(), w.pilots.end(), [&w](const Pilot& p) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        return !p.friendly && b.outcome == Outcome::Flying && !b.damage.going_down;
    });
}

bool can_call_wave(const World& w, const Rules& rules) noexcept {
    const WaveState& s = w.waves;
    // Multiplayer never calls a wave early (owner, 2026-12-12).
    return s.enabled && s.current > 0 && !w.bodies.empty() && !seated(w) &&
           w.bodies.front().outcome == Outcome::Flying && s.since_s >= rules.wave.call_after_s &&
           wave_up(w);
}

void update_waves(World& w, const Rules& rules, bool called) {
    WaveState& s = w.waves;
    if (seated(w)) {
        // Multiplayer's waves carry on while anyone's in the game, whoever is flying.
        if (!s.enabled || players_in_game(w) == 0 || w.match.over) {
            return;
        }
        called = false;
    } else if (!s.enabled || w.bodies.empty() || w.bodies.front().outcome != Outcome::Flying) {
        return;
    }
    // More enemies for more players: a wave and the most in the air grow by mp.wave_per_player
    // for each player in the game after the first (singleplayer's stay as they are).
    const int players = players_in_game(w);
    // Then Wave Scaling, on the whole wave after every player's add, rounded half up once and
    // never below 1; the most in the air too (owner, #361). 1:1 is today's sum.
    const float factor = wave_factor(w.match.rules.waves);
    const auto grown = [&](int n) {
        if (factor == 1.0f) {
            return scaled_for_players(n, players, rules.mp.wave_per_player);
        }
        const float share =
            players <= 1 ? 1.0f : 1.0f + rules.mp.wave_per_player * static_cast<float>(players - 1);
        return std::max(
            1, static_cast<int>(std::floor(static_cast<float>(n) * share * factor + 0.5f)));
    };
    const int max_alive = grown(rules.wave.max_alive);
    bool new_wave = false;
    if (s.current == 0 || !wave_up(w)) {
        // The first wave's delay, or the break after everything's down.
        if (s.current > 0 && !s.cleared) {
            s.cleared = true;
            s.timer_s = rules.wave.break_s;
            const Focus player = focus_of(w);
            w.events.push_back(
                Event{EventKind::WaveCleared, s.current, -1, player.x, player.y, player.z, 0.0f});
        }
        s.timer_s -= kTickSeconds;
        new_wave = s.timer_s <= 0.0f;
    } else {
        new_wave = called && can_call_wave(w, rules);
        s.since_s += kTickSeconds;
    }
    if (new_wave) {
        s.current = s.next++;
        s.waiting += grown(wave_fighters(s.current, rules.wave.raid_every));
        s.since_s = 0.0f;
        s.cleared = false;
        if (w.match.rules.sos == SosRule::EveryWave) {
            w.base.sos_used = false; // an SOS for each wave (design/base.md; the SOS rule, #361)
        }
    }
    int arrived = 0;
    float height = focus_of(w).z;
    int alive = enemies_alive(w);
    // Those arriving together come in from one side.
    const Side side = s.waiting > 0 && alive < max_alive ? pick_side(w, rules) : Side::North;
    while (s.waiting > 0 && alive < max_alive) {
        const float z = arrive(w, rules, side, arrived);
        if (arrived == 0) {
            height = z;
        }
        ++arrived;
        ++alive;
        --s.waiting;
    }
    if (new_wave) {
        if (kBombersInGame && raid_size(s.current, rules.wave.raid_every) > 0) {
            raid(w, rules, s.current);
        }
        // who: the wave's number; damage: how many it brings; z: about their height.
        const Focus player = focus_of(w);
        w.events.push_back(
            Event{EventKind::WaveArrived, s.current, -1, player.x, player.y, height,
                  static_cast<float>(grown(wave_fighters(s.current, rules.wave.raid_every)))});
    }
}

} // namespace wof
