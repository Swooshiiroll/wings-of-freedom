#include "core/bot_ai.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "core/damage.hpp"
#include "core/map.hpp"

namespace wof {
namespace {

[[nodiscard]] std::size_t at(int s) noexcept {
    return static_cast<std::size_t>(s);
}

[[nodiscard]] bool fit(const Body& b) noexcept {
    return b.outcome == Outcome::Flying && !b.damage.going_down;
}

// A player (not a bot) flying, in the fight.
[[nodiscard]] bool player_up(const World& w, int s) noexcept {
    const Seat& seat = w.seats[at(s)];
    return !seat.bot && seat.state == SeatState::Flying && fit(w.bodies[at(s)]);
}

// The nearest player flying to `self` (-1: none).
[[nodiscard]] int nearest_player(const World& w, const Body& self) noexcept {
    int pick = -1;
    float best = 1e12f;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        if (!player_up(w, s)) {
            continue;
        }
        const Body& o = w.bodies[at(s)];
        const float d = std::hypot(o.x - self.x, o.y - self.y);
        if (d < best) {
            best = d;
            pick = s;
        }
    }
    return pick;
}

// An enemy plane in the fight (an AI pilot's, not the escort's).
[[nodiscard]] bool enemy_up(const World& w, int body) noexcept {
    if (body < 0 || at(body) >= w.bodies.size() || !fit(w.bodies[at(body)])) {
        return false;
    }
    return std::any_of(w.pilots.begin(), w.pilots.end(),
                       [body](const Pilot& p) { return p.body == body && !p.friendly; });
}

// The nearest enemy plane to `self` (-1: none).
[[nodiscard]] int nearest_enemy(const World& w, const Body& self) noexcept {
    int pick = -1;
    float best = 1e12f;
    for (const Pilot& p : w.pilots) {
        const Body& o = w.bodies[at(p.body)];
        if (p.friendly || !fit(o)) {
            continue;
        }
        const float d = std::hypot(o.x - self.x, o.y - self.y);
        if (d < best) {
            best = d;
            pick = p.body;
        }
    }
    return pick;
}

// What bot `s` is to do this tick (fly_bots), and whom its kills pay under Individual.
// `on_wing`: the wingmen given each player so far this tick, for their stations.
BotOrder order_for(World& w, const Rules& rules, int s, std::array<int, kMaxSeats>& on_wing) {
    Seat& seat = w.seats[at(s)];
    const Body& self = w.bodies[at(s)];
    seat.pays = -1;
    if (bot_low(w, rules, s) && !runway_shut(w.base)) {
        return {BotDo::Home, s};
    }
    const int nearest = nearest_player(w, self);
    const BotParams& p = rules.bots;
    const auto guard = [&](int ward) {
        // Several on one player take turns either side, each a place further out.
        const int k = on_wing[at(ward)]++;
        const float side = static_cast<float>(k / 2 + 1) * (k % 2 == 0 ? 1.0f : -1.0f);
        seat.brain.station_right_u = side * p.wing_right_u;
        seat.brain.station_ahead_u = -p.wing_back_u - p.wing_back_step_u * std::abs(side);
        return BotOrder{BotDo::Guard, ward};
    };
    const BotOrder over_base{BotDo::Circle, s, static_cast<float>(kMapWidthU) * 0.5f,
                             p.base_circle_u, w.match.mid_z};
    if (seat.brain.hold_fire) { // out of rounds, the runway shut: by a player, guns cold
        return nearest >= 0 ? guard(nearest) : over_base;
    }
    const BotSetup& b = seat.setup;
    const bool own_up = b.copies >= 0 && at(b.copies) < w.seats.size() && player_up(w, b.copies);
    const bool wing = flies_wing(b.behaviour) && b.copies >= 0 &&
                      (b.behaviour == BotBehaviour::Wingman || own_up);
    if (wing) {
        // Its player's wing; while they're off the air, the nearest other player's (owner).
        const int ward = own_up ? b.copies : nearest;
        if (ward < 0) {
            return over_base;
        }
        seat.pays = ward; // its kills pay the player it guards (owner)
        return guard(ward);
    }
    // A hunter: its target kept until its next look, then the nearest enemy.
    const Pilot& brain = seat.brain;
    if (brain.duty == Duty::Hunt && brain.look_s > kTickSeconds && enemy_up(w, brain.target)) {
        return {BotDo::Hunt, brain.target};
    }
    if (const int prey = nearest_enemy(w, self); prey >= 0) {
        return {BotDo::Hunt, prey};
    }
    return nearest >= 0 ? guard(nearest) : over_base; // none up: forms up (owner, 2026-12-16)
}

} // namespace

Skill bot_skill(const BotParams& b, const AiParams& ai, BotSkill s) noexcept {
    const auto wave = [](float w) { return static_cast<int>(std::lround(w)); };
    switch (s) {
    case BotSkill::Rookie:
        return skill_of(ai, wave(b.rookie_wave));
    case BotSkill::Seasoned:
        return skill_of(ai, wave(b.seasoned_wave));
    case BotSkill::Veteran:
        return skill_of(ai, wave(b.veteran_wave));
    case BotSkill::Ace:
        return {b.ace_aim_deg, b.ace_reaction_s, ai.avoid_best_frac};
    }
    return skill_of(ai, 1);
}

bool guns_empty(const Body& b) noexcept {
    return std::all_of(b.loadout.guns.begin(), b.loadout.guns.end(),
                       [](const GunState& g) { return g.rounds <= 0; });
}

bool bot_low(const World& w, const Rules& rules, int s) noexcept {
    const Body& b = w.bodies[at(s)];
    const float hp = 1.0f - damage_share(b, plane_of(rules, b).damage);
    return guns_empty(b) || b.fuel < rules.bots.low_fuel || hp < rules.bots.low_hp;
}

void seat_bot(World& w, const Rules& rules, int s, const BotSetup& setup) {
    if (s < 0 || at(s) >= w.seats.size()) {
        return;
    }
    Seat& seat = w.seats[at(s)];
    seat.bot = true;
    seat.setup = setup;
    seat.pays = -1;
    Pilot p;
    p.body = s;
    p.bot = true;
    p.style = Style::Turn; // (owner, 2026-12-16)
    p.phase = Phase::Pursue;
    p.doing = Phase::Pursue;
    p.skill = bot_skill(rules.bots, rules.ai, setup.skill);
    p.side = s % 2 == 0 ? 1.0f : -1.0f; // which way it breaks (no draw from the world's dice)
    seat.brain = p;
}

void fly_bots(World& w, const Rules& rules, std::span<InputCommand> commands) {
    std::array<int, kMaxSeats> on_wing{};
    for (int s = 0; s < static_cast<int>(w.seats.size()) && at(s) < commands.size(); ++s) {
        Seat& seat = w.seats[at(s)];
        if (!seat.bot || seat.state != SeatState::Flying || at(s) >= w.bodies.size()) {
            continue;
        }
        InputCommand& c = commands[at(s)];
        c = InputCommand{};
        // Hands-off in the co-op opening, as everyone is; and once the game is over, under its
        // end (bots don't keep it going, nor fight on).
        if (opening_now(w) || w.match.over || !fit(w.bodies[at(s)])) {
            continue;
        }
        seat.brain.body = s;
        seat.brain.hold_fire = guns_empty(w.bodies[at(s)]);
        const BotOrder o = order_for(w, rules, s, on_wing);
        c = bot_command(seat.brain, o, w, rules, w.rng);
        // Low with the runway shut: an SOS, if there's one it can call (owner; #361 step 3B).
        // seats_sos asks the others, and the bots among them vote at once.
        const SosRule sos = w.match.rules.sos;
        if (bot_low(w, rules, s) && runway_shut(w.base) && w.match.sos.caller < 0 &&
            seat.sos_wait_s <= 0.0f && sos != SosRule::Disabled && sos != SosRule::OncePerPlayer &&
            sos_available(w, s)) {
            c.sos = true;
        }
    }
    // The loose bots flying on off their seats (step 3C): a Hunter's orders, for step()'s
    // ai_command (they're pilots in the world). Once neutral they're on their way home.
    for (Pilot& p : w.pilots) {
        if (!p.bot || p.leaving || w.match.over || at(p.body) >= w.bodies.size() ||
            !fit(w.bodies[at(p.body)])) {
            continue;
        }
        const Body& self = w.bodies[at(p.body)];
        if (p.duty == Duty::Hunt && p.look_s > kTickSeconds && enemy_up(w, p.target)) {
            continue; // its target kept until its next look
        }
        if (const int prey = nearest_enemy(w, self); prey >= 0) {
            if (p.duty != Duty::Hunt || p.target != prey) {
                p.look_s = 0.0f;
            }
            p.duty = Duty::Hunt;
            p.target = prey;
        } else if (const int ward = nearest_player(w, self); ward >= 0) {
            // None up: on a player's wing (owner), out of a seat's wingmen's first places.
            p.duty = Duty::Cover;
            p.ward = ward;
            p.station_right_u = -2.0f * rules.bots.wing_right_u;
            p.station_ahead_u = -rules.bots.wing_back_u - 2.0f * rules.bots.wing_back_step_u;
        } else {
            p.duty = Duty::Hunt; // nobody to hunt or guard: over the base (ai_command)
            p.target = p.body;
        }
    }
}

int displace_bot(World& w, const Rules& /*rules*/, int s) {
    if (s < 0 || at(s) >= w.seats.size() || at(s) >= w.bodies.size() || !w.seats[at(s)].bot) {
        return -1;
    }
    Seat& seat = w.seats[at(s)];
    int loose = -1;
    // (A plane going down falls on as the loose one: it was the bot's.)
    if (seat.state == SeatState::Flying && w.bodies[at(s)].outcome == Outcome::Flying) {
        loose = static_cast<int>(w.bodies.size());
        Body flying = w.bodies[at(s)]; // (a copy: the vector grows)
        flying.fit = -1; // its fits were the seat's, the new player's now: its plane stock
        w.bodies.push_back(flying);
        Pilot p = seat.brain; // its skill and what it was doing
        p.body = loose;
        p.bot = true;
        p.bot_seat = s;
        p.friendly = true; // flown as the escort is: a teammate, never a kill
        p.leaving = false;
        p.hold_fire = false;
        p.style = Style::Turn;
        p.duty = Duty::Hunt;
        p.target = loose; // (fly_bots gives it its orders before it flies)
        p.look_s = 0.0f;
        w.pilots.push_back(p);
        // The seat's own plane parked off the battle (a wreck, or one at base, stays as it is).
        Body& parked = w.bodies[at(s)];
        parked.outcome = Outcome::ReturnedHome;
        parked.damage.going_down = false;
    }
    seat = Seat{}; // empty for its new player
    return loose;
}

void bots_neutral(World& w, int s) noexcept {
    for (Pilot& p : w.pilots) {
        if (p.bot && p.bot_seat == s) {
            p.leaving = true; // home over the south edge, and gone (as the escort leaves)
            p.duty = Duty::Cover;
            p.ward = p.body;
            p.hold_fire = true;
        }
    }
}

void bot_back(World& w, const Rules& rules, int s, const BotSetup& setup, const Seat& kept,
              bool took_off) {
    if (s < 0 || at(s) >= w.seats.size() || at(s) >= w.bodies.size() ||
        w.seats[at(s)].state != SeatState::Empty) {
        return;
    }
    // Its row comes back as it was: its kills, deaths and teamkills.
    const auto back_in = [&](SeatState state, float timer_s) {
        seat_bot(w, rules, s, setup);
        Seat& seat = w.seats[at(s)];
        seat.state = state;
        seat.timer_s = timer_s;
        seat.score = kept.score;
        seat.tally = kept.tally;
        seat.deaths = kept.deaths;
        seat.teamkills = kept.teamkills;
    };
    if (!took_off) {
        // Its player never took off: it simply carries on (owner). Flying on, back in its seat
        // where it is (the loose plane gone off the battle; its pilot kept, leaving, so rounds
        // it fired are still a teammate's).
        for (Pilot& p : w.pilots) {
            if (!p.bot || p.bot_seat != s || p.leaving || at(p.body) >= w.bodies.size() ||
                !fit(w.bodies[at(p.body)])) {
                continue;
            }
            Body& loose = w.bodies[at(p.body)];
            w.bodies[at(s)] = loose; // (stock, fit -1, until its next take-off)
            loose.outcome = Outcome::ReturnedHome;
            loose.damage.going_down = false;
            p.leaving = true;
            back_in(SeatState::Flying, 0.0f);
            return;
        }
        // At base or down when they came: as it was.
        if (kept.state == SeatState::AtBase || kept.state == SeatState::Down) {
            back_in(kept.state, kept.timer_s);
            return;
        }
    }
    // Otherwise as if it had just been shot down (owner): back by the Life Rule.
    const GameRules& g = w.match.rules;
    back_in(SeatState::Down, g.life == LifeRule::TimeDelay ? static_cast<float>(g.delay_s) : 0.0f);
}

} // namespace wof
