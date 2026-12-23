#include "core/training.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "core/map.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;
constexpr int kBatteryGuns = 4;
constexpr float kBatterySpreadU = 60.0f;
constexpr float kSpacingU = 120.0f; // between the fighters of a lot

// Each skill's level on the ladder (#432): rookie, regular, veteran, ace.
constexpr std::array<float, kRangeSkills> kSkillLevel = {1.0f, 4.0f, 7.0f, 10.0f};

// A point `ahead` of body 0 along its heading and `right` of that, kept on the map.
void ahead_of(const Rules& rules, const Body& me, float ahead, float right, float& x, float& y) {
    const float h = me.heading_deg * kToRad;
    const float margin = rules.edge.warning_u + 100.0f;
    x = std::clamp(me.x + std::sin(h) * ahead + std::cos(h) * right, margin,
                   static_cast<float>(kMapWidthU) - margin);
    y = std::clamp(me.y + std::cos(h) * ahead - std::sin(h) * right, margin,
                   static_cast<float>(kMapDepthU) - margin);
}

// The chosen plane, or one of those offered at random.
[[nodiscard]] PlaneId pick_plane(World& w, int chosen, const std::vector<PlaneId>& offered) {
    const int one = range_choice(chosen, offered);
    if (one >= 0) {
        return static_cast<PlaneId>(one);
    }
    return offered[w.rng.next_below(static_cast<std::uint32_t>(offered.size()))];
}

[[nodiscard]] Skill range_skill(const Rules& rules, const RangeSetup& s) noexcept {
    const int level = std::clamp(s.skill, 0, kRangeSkills - 1);
    return enemy_skill(rules, kSkillLevel[static_cast<std::size_t>(level)]);
}

// The chosen enemies, ahead of you: fighters coming at you, bombers flying your way.
void send_enemies(World& w, const Rules& rules, const RangeSetup& s, Nation home) {
    const Body me = w.bodies.front(); // a copy: the vector grows
    const Skill skill = range_skill(rules, s);
    const std::size_t first_pilot = w.pilots.size();
    const std::vector<PlaneId> offered = range_fighters(s, home);
    const int fighters = offered.empty() ? 0 : std::clamp(s.fighters, 0, kRangeMaxFighters);
    for (int i = 0; i < fighters; ++i) {
        float x = 0.0f;
        float y = 0.0f;
        const float side = static_cast<float>(i) - static_cast<float>(fighters - 1) * 0.5f;
        ahead_of(rules, me, kRangeSpawnAheadU, side * kSpacingU, x, y);
        const PlaneId type = pick_plane(w, s.fighter_plane, offered);
        const Style style = s.style >= 0 && s.style < kStyles
                                ? static_cast<Style>(s.style)
                                : static_cast<Style>(w.rng.next_below(kStyles));
        const float back = std::fmod(me.heading_deg + 180.0f, 360.0f);
        spawn_fighter(w, rules, type, style, skill, x, y, me.z, back);
    }
    const std::vector<PlaneId> fleet = range_bombers(s, home);
    const int bombers = fleet.empty() ? 0 : std::clamp(s.bombers, 0, kRangeMaxBombers);
    if (bombers > 0) {
        const PlaneId type = pick_plane(w, s.bomber_plane, fleet);
        std::vector<PlaneId> guard;
        for (int e = 0; s.escorts && !offered.empty() && e < std::max(1, bombers / 2); ++e) {
            guard.push_back(pick_plane(w, s.fighter_plane, offered));
        }
        float x = 0.0f;
        float y = 0.0f;
        // Off to one side of the fighters, flying your way.
        ahead_of(rules, me, kRangeSpawnAheadU * 0.75f, 400.0f, x, y);
        spawn_raid(w, rules, type, bombers, guard, skill, x, y, me.z, me.heading_deg);
    }
    for (std::size_t i = first_pilot; i < w.pilots.size(); ++i) {
        w.pilots[i].hold_fire = !s.shooting && w.pilots[i].duty != Duty::Bomb;
    }
}

// The battery: a few guns of one kind north of the start.
void place_battery(World& w, const RangeSetup& s, Nation enemy) {
    w.flak = FlakField{};
    if (s.flak <= 0 || s.flak >= kRangeFlakKinds) {
        return;
    }
    const auto kind = static_cast<FlakKind>(s.flak - 1);
    const float x = static_cast<float>(kMapWidthU) * 0.5f;
    const float y = static_cast<float>(kRangeStartY) + kRangeFlakAheadU;
    w.flak.nation = enemy;
    w.flak.places.push_back(FlakPlace{x, y, true, false});
    for (int i = 0; i < kBatteryGuns; ++i) {
        FlakGun g;
        g.kind = kind;
        g.x = x + (w.rng.next_float() * 2.0f - 1.0f) * kBatterySpreadU +
              static_cast<float>(i - kBatteryGuns / 2) * kBatterySpreadU;
        g.y = y + (w.rng.next_float() * 2.0f - 1.0f) * kBatterySpreadU;
        g.nation = enemy;
        g.hp = flak_stats(enemy, kind).hp;
        w.flak.guns.push_back(g);
    }
}

[[nodiscard]] bool guns_left(const FlakField& f) noexcept {
    return std::any_of(f.guns.begin(), f.guns.end(), [](const FlakGun& g) { return g.alive; });
}

void count_miss(RangeStats& st, const World& w, float x, float y) {
    float miss = -1.0f;
    for (const Target& t : w.targets) {
        if (t.kind != TargetKind::Ground) {
            continue;
        }
        const float d = std::hypot(t.x - x, t.y - y);
        miss = miss < 0.0f ? d : std::min(miss, d);
    }
    if (miss >= 0.0f) {
        st.last_miss_u = miss;
        st.best_miss_u = st.best_miss_u < 0.0f ? miss : std::min(st.best_miss_u, miss);
    }
}

} // namespace

PlaneId range_plane(const RangeSetup& s, Nation home) noexcept {
    if (s.plane >= 0 && s.plane < kPlaneTypes &&
        plane_type(static_cast<PlaneId>(s.plane)).role == Role::Fighter) {
        return static_cast<PlaneId>(s.plane);
    }
    const FighterLine line = fighter_line(home);
    return line.empty() ? PlaneId::P12E : line.front();
}

Foes range_foes(const RangeSetup& s, Nation home) noexcept {
    return foes_of(plane_type(range_plane(s, home)).nation);
}

namespace {

// Whether "their nation" is one of the foes: chosen, and still there to choose.
[[nodiscard]] bool chosen_foe(const RangeSetup& s, const Foes& foes) noexcept {
    for (int i = 0; i < foes.count; ++i) {
        if (static_cast<int>(foes.nations[static_cast<std::size_t>(i)]) == s.enemy_nation) {
            return true;
        }
    }
    return false;
}

// The planes `line_of` gives for the chosen foe, or for every foe.
template <typename LineOf>
[[nodiscard]] std::vector<PlaneId> offered_by(const RangeSetup& s, Nation home, LineOf line_of) {
    const Foes foes = range_foes(s, home);
    const bool one = chosen_foe(s, foes);
    std::vector<PlaneId> out;
    for (int i = 0; i < foes.count; ++i) {
        const Nation n = foes.nations[static_cast<std::size_t>(i)];
        if (one && static_cast<int>(n) != s.enemy_nation) {
            continue;
        }
        for (const PlaneId id : line_of(n)) {
            out.push_back(id);
        }
    }
    return out;
}

} // namespace

Nation range_enemy(const RangeSetup& s, Nation home) noexcept {
    const Foes foes = range_foes(s, home);
    if (chosen_foe(s, foes)) {
        return static_cast<Nation>(s.enemy_nation);
    }
    return foes.count > 0 ? foes.nations[0] : Nation::Germany;
}

std::vector<PlaneId> range_fighters(const RangeSetup& s, Nation home) {
    return offered_by(s, home, [](Nation n) { return fighter_line(n); });
}

std::vector<PlaneId> range_bombers(const RangeSetup& s, Nation home) {
    if (!kBombersInGame) {
        return {}; // bombers are out for now (#283): training offers none
    }
    return offered_by(s, home, [](Nation n) { return bomber_line(n); });
}

int range_choice(int chosen, const std::vector<PlaneId>& offered) noexcept {
    for (const PlaneId id : offered) {
        if (static_cast<int>(id) == chosen) {
            return chosen;
        }
    }
    return -1;
}

void range_start(Range& range, World& w, const Rules& rules, const RangeSetup& s, Nation home) {
    if (w.bodies.empty()) {
        return;
    }
    const Nation enemy = range_enemy(s, home);
    w.bodies.resize(1);
    w.touching.clear();
    w.pilots.clear();
    w.rounds.clear();
    w.bombs.clear();
    w.waves = WaveState{}; // no waves of its own
    w.base = BaseState{};
    w.bodies[0].turning_back = false;
    w.bodies[0].unhurt = !s.damage;
    w.bodies[0].endless = s.unlimited;
    w.targets.clear();
    for (const Target& t : practice_targets(rules.targets)) {
        if (t.kind == TargetKind::Drone ? s.drones : s.ground_targets) {
            w.targets.push_back(t);
        }
    }
    place_battery(w, s, enemy);
    send_enemies(w, rules, s, home);
    range.enemy_wait_s = kRangeReturnS;
    range.flak_wait_s = kRangeReturnS;
    range.stats.group_s = 0.0f;
}

void range_tick(Range& range, World& w, const Rules& rules, const RangeSetup& s, Nation home) {
    if (w.bodies.empty()) {
        return;
    }
    RangeStats& st = range.stats;
    for (const Event& e : w.events) {
        switch (e.kind) {
        case EventKind::RoundHitPlane:
            st.taken += e.who == 0 ? 1 : 0;
            st.hits += e.by == 0 && e.who != 0 ? 1 : 0;
            break;
        case EventKind::RoundHitTarget:
            st.hits += e.by == 0 ? 1 : 0;
            break;
        case EventKind::BlastHitPlane:
            st.taken += e.who == 0 ? 1 : 0;
            break;
        case EventKind::EnemyDown:
            st.downed += e.by == 0 ? 1 : 0; // your escort's kills aren't yours
            break;
        case EventKind::Blast:
            if (e.by == 0) {
                count_miss(st, w, e.x, e.y);
            }
            break;
        default:
            break;
        }
    }
    int fired = 0;
    for (const GunState& g : w.bodies[0].loadout.guns) {
        fired += g.fired;
    }
    st.fired = fired;

    if (w.bodies[0].outcome != Outcome::Flying) {
        return;
    }
    // Enemies, and the time the lot up now takes.
    if (s.fighters > 0 || (kBombersInGame && s.bombers > 0)) {
        if (wave_up(w)) {
            st.group_s += kTickSeconds;
            range.enemy_wait_s = kRangeReturnS;
        } else {
            if (st.group_s > 0.0f) {
                st.last_group_s = st.group_s;
                st.group_s = 0.0f;
            }
            range.enemy_wait_s -= kTickSeconds;
            if (range.enemy_wait_s <= 0.0f) {
                send_enemies(w, rules, s, home);
                range.enemy_wait_s = kRangeReturnS;
            }
        }
    }
    // And the battery.
    if (s.flak > 0 && !guns_left(w.flak)) {
        range.flak_wait_s -= kTickSeconds;
        if (range.flak_wait_s <= 0.0f) {
            place_battery(w, s, range_enemy(s, home));
            range.flak_wait_s = kRangeReturnS;
        }
    }
}

} // namespace wof
