#include "core/score.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/game_rules.hpp"
#include "core/world.hpp"

namespace wof {

float chain_multiplier(int chain, const ScoreParams& p) noexcept {
    if (chain <= 1) {
        return 1.0f;
    }
    return std::min(p.chain_max, 1.0f + p.chain_step * static_cast<float>(chain - 1));
}

namespace {

// A kill worth `base`, adding to the chain: within chain_window_s of the last, or with no time
// limit when it's 0 (the Multiplier rule's Per Wave and Persistent, #361).
void chain_add(RunScore& s, int base, const ScoreParams& p) noexcept {
    if (!s.earns) {
        return;
    }
    const bool timed = p.chain_window_s > 0.0f;
    s.chain = (timed ? s.chain_s > 0.0f : s.chain > 0) ? s.chain + 1 : 1;
    s.chain_s = timed ? p.chain_window_s : 0.0f;
    s.points +=
        static_cast<int>(std::lround(static_cast<float>(base) * chain_multiplier(s.chain, p)));
}

} // namespace

void score_kill(RunScore& s, Role role, const ScoreParams& p) noexcept {
    chain_add(s, role == Role::Bomber ? p.bomber_points : p.fighter_points, p);
    ++(role == Role::Bomber ? s.bombers : s.fighters);
}

int kill_points(const PlaneType& t, const ScoreParams& p) noexcept {
    return t.role == Role::Bomber || t.attacker ? p.bomber_points : p.fighter_points;
}

void score_kill(RunScore& s, const PlaneType& t, const ScoreParams& p) noexcept {
    chain_add(s, kill_points(t, p), p);
    ++(t.role == Role::Bomber || t.attacker ? s.bombers : s.fighters);
}

void score_gun(RunScore& s, bool heavy, const ScoreParams& p) noexcept {
    chain_add(s, heavy ? p.flak_heavy : p.flak_light, p);
    ++s.guns;
}

void score_points(RunScore& s, int base, const ScoreParams& p) noexcept {
    chain_add(s, base, p);
}

void count_kill(RunScore& s, const PlaneType& t) noexcept {
    ++(t.role == Role::Bomber || t.attacker ? s.bombers : s.fighters);
}

void score_tick(RunScore& s, const World& w, const ScoreParams& p, float dt) noexcept {
    if (s.chain_s > 0.0f) {
        s.chain_s -= dt;
        if (s.chain_s <= 0.0f) {
            s.chain_s = 0.0f;
            s.chain = 0;
        }
    }
    for (const Event& e : w.events) {
        if (e.kind == EventKind::WaveArrived) {
            ++s.waves;
        } else if (e.kind == EventKind::WaveCleared && p.chain_per_wave) {
            s.chain = 0; // the Multiplier's Per Wave: it starts again
            s.chain_s = 0.0f;
        } else if (e.kind == EventKind::EnemyDown) {
            const PlaneType& type = plane_type(w.bodies[static_cast<std::size_t>(e.who)].type);
            if (e.by == 0) { // yours, your rear gunner's included
                score_kill(s, type, p);
            } else if (s.earns) { // your escort's: a share, and no part of your chain or tally
                const int base = kill_points(type, p);
                s.points +=
                    static_cast<int>(std::lround(static_cast<float>(base) * p.escort_share));
            }
        } else if (e.kind == EventKind::FlakDown && e.by == 0) {
            score_gun(s, e.damage > 0.5f, p);
        }
    }
}

ScoreParams score_params(const ScoreParams& base, const GameRules& g) noexcept {
    ScoreParams p = base;
    p.chain_window_s =
        g.multiplier == MultiplierRule::Timed ? static_cast<float>(g.mult_timer_s) : 0.0f;
    p.chain_per_wave = g.multiplier == MultiplierRule::PerWave;
    return p;
}

DamageTier tier_of(float share) noexcept {
    if (share <= 0.0005f) {
        return DamageTier::Untouchable;
    }
    return share < 0.2f   ? DamageTier::Scratch
           : share < 0.4f ? DamageTier::Torn
           : share < 0.6f ? DamageTier::Pieces
                          : DamageTier::Beyond;
}

const char* tier_name(DamageTier t) noexcept {
    switch (t) {
    case DamageTier::Untouchable:
        return "UNTOUCHABLE";
    case DamageTier::Scratch:
        return "JUST A SCRATCH";
    case DamageTier::Torn:
        return "BATTLE TORN";
    case DamageTier::Pieces:
        return "SHOT TO PIECES";
    case DamageTier::Beyond:
        return "BEYOND REPAIR";
    }
    return "?";
}

float tier_bonus(DamageTier t, const ScoreParams& p) noexcept {
    switch (t) {
    case DamageTier::Untouchable:
        return p.tier_untouched;
    case DamageTier::Scratch:
        return p.tier_scratch;
    case DamageTier::Torn:
        return p.tier_torn;
    case DamageTier::Pieces:
        return p.tier_pieces;
    case DamageTier::Beyond:
        return p.tier_beyond;
    }
    return 0.0f;
}

bool got_home(const Body& b) noexcept {
    return b.outcome == Outcome::ReturnedHome && !b.damage.going_down;
}

bool death_screen_waits(const Body& b) noexcept {
    return b.outcome == Outcome::Crashed || b.outcome == Outcome::ShotDown ||
           b.outcome == Outcome::PilotKilled;
}

bool death_screen_due(const Body& b, float waited_s, float wait_s) noexcept {
    return b.outcome != Outcome::Flying && (!death_screen_waits(b) || waited_s >= wait_s);
}

Payout payout(const RunScore& s, const Body& b, const DamageParams& d, const ScoreParams& p,
              bool sos) noexcept {
    Payout r;
    r.banked = got_home(b);
    r.sos = sos;
    r.points = s.points;
    r.tier = tier_of(bonus_share(b, d));
    r.tier_share = tier_bonus(r.tier, p);
    r.wave_share = p.wave_bonus * static_cast<float>(s.waves);
    if (r.banked) {
        const float whole = static_cast<float>(s.points) * (1.0f + r.tier_share + r.wave_share);
        r.total = static_cast<int>(std::lround(whole * (sos ? p.sos_share : 1.0f)));
    }
    return r;
}

void add_sortie(RunTally& t, const RunScore& s, const Payout& p) noexcept {
    t.fighters += s.fighters;
    t.bombers += s.bombers;
    if (p.banked) {
        ++t.landings;
        t.banked += p.total;
    }
}

} // namespace wof
