#include "core/bot_ai.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/ai_parts.hpp"
#include "core/bot_fight.hpp"
#include "core/damage.hpp"
#include "core/map.hpp"
#include "core/targeting.hpp"

namespace wof {
namespace {

constexpr float kToDeg = 180.0f / std::numbers::pi_v<float>;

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

[[nodiscard]] float apart(const Body& a, const Body& b) noexcept {
    return std::hypot(a.x - b.x, a.y - b.y);
}

// A plane on the players' side for an enemy to be attacking (#375): a seat's flying (a player's
// or a bot's), or a bot flying on off its seat, not yet neutral.
[[nodiscard]] bool teammate_up(const World& w, int body) noexcept {
    if (body < 0 || at(body) >= w.bodies.size() || !fit(w.bodies[at(body)])) {
        return false;
    }
    if (at(body) < w.seats.size()) {
        return w.seats[at(body)].state == SeatState::Flying;
    }
    return std::any_of(w.pilots.begin(), w.pilots.end(),
                       [body](const Pilot& p) { return p.body == body && p.bot && !p.leaving; });
}

// Each enemy plane in the fight, by body.
template <typename F> void each_enemy(const World& w, F&& f) {
    for (const Pilot& p : w.pilots) {
        if (!p.friendly && fit(w.bodies[at(p.body)])) {
            f(p.body, w.bodies[at(p.body)]);
        }
    }
}

// An enemy attacking a player or a bot (any of the players' side flying).
[[nodiscard]] bool attacking_any(const World& w, const Rules& rules, int enemy) noexcept {
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        // (The cheap test first: the pilots' scan only for a plane it's attacking.)
        if (attacking(w, rules, enemy, static_cast<int>(i)) &&
            teammate_up(w, static_cast<int>(i))) {
            return true;
        }
    }
    return false;
}

// A bot leaves off defending: no enemy on its tail, no break.
void forget_attacker(Pilot& p) noexcept {
    p.attacker = -1;
    p.attacker_s = 0.0f;
    p.noticed = false;
    p.break_s = 0.0f;
    p.break_from = -1;
}

// A bot on its shot (#375, owner): its own target within its guns' reach and within bots.shot_deg
// of its nose (by the lead, straight on), so it finishes that first.
[[nodiscard]] bool on_its_shot(const Pilot& p, const World& w, const Rules& rules) noexcept {
    if (p.duty != Duty::Hunt || !enemy_up(w, p.target)) {
        return false;
    }
    const AimSolution aim =
        aim_at(w, rules, at(p.body), p.target, enemy_height_rule(w.match.rules));
    return aim.locked && aim.lead && std::abs(aim.turn_deg) <= rules.bots.shot_deg;
}

// Defending (#375): the nearest enemy behind the bot (within bots.tail_deg of its tail) and
// attacking it. Once that one has been there the bot's notice time (its skill's; 0: at once),
// it's the bot's target until it isn't on its tail any more, and the moment it's noticed the bot
// breaks from it (Pilot::break_s, break_from). On its shot at another (on_its_shot) it finishes
// that first, its notice clock still running, and breaks the moment the shot is over if that enemy
// is still on its tail. -1: nothing noticed on its tail (or not yet acted on).
[[nodiscard]] int defend(Pilot& p, const World& w, const Rules& rules, const Body& self) noexcept {
    int foe = -1;
    float best = 1e12f;
    each_enemy(w, [&](int body, const Body& o) {
        const float off = std::atan2(o.x - self.x, o.y - self.y) * kToDeg - self.heading_deg;
        const float behind = std::abs(std::remainder(off, 360.0f));
        const float d = apart(o, self);
        if (behind >= 180.0f - rules.bots.tail_deg && d < best &&
            attacking(w, rules, body, p.body)) {
            best = d;
            foe = body;
        }
    });
    if (foe < 0) {
        p.attacker = -1;
        p.attacker_s = 0.0f;
        p.noticed = false;
        return -1;
    }
    if (foe != p.attacker) {
        p.attacker = foe;
        p.attacker_s = 0.0f;
        p.noticed = false;
    }
    p.attacker_s += kTickSeconds;
    if (p.attacker_s < p.skill.notice_s) {
        return -1;
    }
    if (!p.noticed) {
        if (p.target != foe && on_its_shot(p, w, rules)) {
            return -1; // it has seen it, and acts the moment the shot is over
        }
        p.noticed = true; // just noticed: it breaks
        p.break_s = rules.bots.break_s;
        p.break_from = foe;
    }
    return foe;
}

// A Hunter's target (and a loose bot's, #375): the one it has, kept while it's up and within
// bots.drop_u, and it isn't tired of chasing it without a shot (its skill's chase_s) with another
// up; else the nearest enemy attacking a player or a bot; else the best shot, the lowest distance
// plus bots.pick_turn_u for each degree off its nose. A pick its skill makes badly (Skill::choice)
// is just the nearest enemy. -1: no enemy up.
[[nodiscard]] int hunt_pick(const World& w, const Rules& rules, const Pilot& p, const Body& self,
                            Rng& rng) noexcept {
    const BotParams& b = rules.bots;
    const bool has = p.duty == Duty::Hunt && enemy_up(w, p.target) &&
                     apart(w.bodies[at(p.target)], self) <= b.drop_u;
    if (has && p.dry_s < p.skill.chase_s) {
        return p.target;
    }
    int threat = -1;
    float nearest = 1e12f;
    int close = -1;
    float close_d = 1e12f;
    int shot = -1;
    float best = 1e12f;
    each_enemy(w, [&](int body, const Body& o) {
        if (has && body == p.target) {
            return; // tired of this one
        }
        const float d = apart(o, self);
        if (d < close_d) {
            close_d = d;
            close = body;
        }
        if (d < nearest && attacking_any(w, rules, body)) {
            nearest = d;
            threat = body;
        }
        const float off = std::atan2(o.x - self.x, o.y - self.y) * kToDeg - self.heading_deg;
        const float score = d + b.pick_turn_u * std::abs(std::remainder(off, 360.0f));
        if (score < best) {
            best = score;
            shot = body;
        }
    });
    if (close < 0) {
        return has ? p.target : -1;
    }
    const float choice = p.skill.choice;
    if (choice < 1.0f && rng.next_float() >= choice) {
        return close;
    }
    return threat >= 0 ? threat : shot;
}

// A Wingman's target (#375): the enemy attacking the plane it guards (`ward`) nearest it, else the
// enemy nearest it within the cover range. The one it has is kept while it's up and within
// bots.wing_drop_share of the cover range of that plane, unless it isn't one of that plane's
// attackers and another enemy is attacking it now: then it goes for that one (owner). An enemy
// seen attacking that plane is remembered as its attacker (Pilot::wing_threat), and kept as the
// target while its nose swings off it in the fight; it's forgotten once down or gone, or when the
// bot's ward changes. (After defending itself, a bot fights on with the enemy it turned on, owner:
// the one remembered doesn't call it back.) A less skilled one is late to see that its player is
// under attack (Skill::help_s). -1: none, back to the wing.
[[nodiscard]] int wing_pick(const World& w, const Rules& rules, Pilot& p, int ward) noexcept {
    const Body& guarded = w.bodies[at(ward)];
    const float range = rules.base.cover_range_u;
    const auto about = [&](int e) {
        return enemy_up(w, e) &&
               apart(w.bodies[at(e)], guarded) <= range * rules.bots.wing_drop_share;
    };
    if (p.wing_ward != ward || (p.wing_threat >= 0 && !about(p.wing_threat))) {
        p.wing_threat = -1; // another player now, or that attacker down or gone
        p.wing_ward = ward;
    }
    const bool kept = p.duty == Duty::Hunt && about(p.target);
    if (kept && attacking(w, rules, p.target, ward)) {
        p.wing_threat = p.target;
    }
    if (kept && p.wing_threat == p.target) {
        return p.target; // on one of its player's attackers: kept till it's down or gone
    }
    int threat = -1;
    float threat_d = 1e12f;
    int near = -1;
    float near_d = range;
    each_enemy(w, [&](int body, const Body& o) {
        const float d = apart(o, guarded);
        if (d < threat_d && attacking(w, rules, body, ward)) {
            threat_d = d;
            threat = body;
        }
        if (d < near_d) {
            near_d = d;
            near = body;
        }
    });
    p.help_wait_s = threat >= 0 ? p.help_wait_s + kTickSeconds : 0.0f;
    if (threat >= 0) {
        if (p.help_wait_s <= p.skill.help_s) {
            return kept ? p.target : -1; // it hasn't seen it yet
        }
        p.wing_threat = threat;
        return threat;
    }
    return kept ? p.target : near;
}

// Bot `s` flies on a wing (a Wingman, or a Wingman, then hunter, while its player flies).
[[nodiscard]] bool flies_on_wing(const World& w, int s) noexcept {
    const BotSetup& b = w.seats[at(s)].setup;
    const bool own_up = b.copies >= 0 && at(b.copies) < w.seats.size() && player_up(w, b.copies);
    return flies_wing(b.behaviour) && b.copies >= 0 &&
           (b.behaviour == BotBehaviour::Wingman || own_up);
}

// The player whose wing bot `s` flies on: its own while they fly, else the nearest other player
// flying (owner). -1: it flies on no wing, or no player is flying.
[[nodiscard]] int wing_ward(const World& w, int s) noexcept {
    if (!flies_on_wing(w, s)) {
        return -1;
    }
    const int copies = w.seats[at(s)].setup.copies;
    const bool own_up = at(copies) < w.seats.size() && player_up(w, copies);
    return own_up ? copies : nearest_player(w, w.bodies[at(s)]);
}

// The places on the players' wings this tick (fly_bots): each player's Wingmen first, in seat
// order, counted before any bot is given its orders, so each keeps its own place whatever it's
// doing; then any other bot forming up on that player (a Hunter with no enemy up, or one out of
// rounds), after them, so its coming and going moves no Wingman.
struct WingPlaces {
    std::array<int, kMaxSeats> wingmen{}; // each player's Wingmen
    std::array<int, kMaxSeats> others{};  // the others given a place on each so far
    std::array<int, kMaxSeats> own{};     // each Wingman's own place (by its seat); -1: none
};

// What bot `s` is to do this tick (fly_bots), and whom its kills pay under Individual.
BotOrder order_for(World& w, const Rules& rules, int s, WingPlaces& places) {
    Seat& seat = w.seats[at(s)];
    const Body& self = w.bodies[at(s)];
    Pilot& brain = seat.brain;
    seat.pays = -1;
    if (bot_low(w, rules, s) && !runway_shut(w.base)) {
        forget_attacker(brain);
        return {BotDo::Home, s};
    }
    const int nearest = nearest_player(w, self);
    const BotParams& p = rules.bots;
    // Its player's wing; while they're off the air, the nearest other player's (owner); with no
    // player flying, round the base, fighting what comes near it.
    const bool wing = flies_on_wing(w, s);
    const int ward = wing_ward(w, s);
    // Place k on a player's wing: several on one player take turns either side, each a place
    // further out.
    const auto take_place = [&](int k) {
        const float side = static_cast<float>(k / 2 + 1) * (k % 2 == 0 ? 1.0f : -1.0f);
        brain.station_right_u = side * p.wing_right_u;
        brain.station_ahead_u = -p.wing_back_u - p.wing_back_step_u * std::abs(side);
    };
    // Its place on `player`'s wing: its own as their Wingman, else one after their Wingmen.
    const auto place_on = [&](int player) {
        const std::size_t i = at(player);
        return player == ward && places.own[at(s)] >= 0 ? places.own[at(s)]
                                                        : places.wingmen[i] + places.others[i]++;
    };
    const auto guard = [&](int player) {
        take_place(place_on(player));
        return BotOrder{BotDo::Guard, player};
    };
    const BotOrder over_base{BotDo::Circle, s, static_cast<float>(kMapWidthU) * 0.5f,
                             p.base_circle_u, w.match.mid_z};
    if (brain.hold_fire) { // out of rounds, the runway shut: by a player, guns cold
        forget_attacker(brain);
        return nearest >= 0 ? guard(nearest) : over_base;
    }
    if (ward >= 0) {
        seat.pays = ward;           // its kills pay the player it guards (owner)
        take_place(place_on(ward)); // its own place, kept while it's off fighting
    }
    // An enemy on its tail, noticed: it defends itself first, whatever it does (#375).
    if (const int foe = defend(brain, w, rules, self); foe >= 0) {
        return {BotDo::Hunt, foe};
    }
    if (wing) {
        if (const int foe = wing_pick(w, rules, brain, ward >= 0 ? ward : s); foe >= 0) {
            return {BotDo::Hunt, foe};
        }
        return ward >= 0 ? BotOrder{BotDo::Guard, ward} : over_base;
    }
    if (const int prey = hunt_pick(w, rules, brain, self, w.rng); prey >= 0) {
        return {BotDo::Hunt, prey};
    }
    return nearest >= 0 ? guard(nearest) : over_base; // none up: forms up (owner, 2026-12-16)
}

} // namespace

bool attacking(const World& w, const Rules& rules, int enemy, int plane) noexcept {
    if (enemy < 0 || plane < 0 || enemy == plane || at(enemy) >= w.bodies.size() ||
        at(plane) >= w.bodies.size()) {
        return false;
    }
    const Body& e = w.bodies[at(enemy)];
    const Body& o = w.bodies[at(plane)];
    if (std::hypot(o.x - e.x, o.y - e.y) > rules.bots.attack_u) {
        return false;
    }
    const float off = std::atan2(o.x - e.x, o.y - e.y) * kToDeg - e.heading_deg;
    return std::abs(std::remainder(off, 360.0f)) <= rules.bots.attack_deg;
}

Skill bot_skill(const Rules& rules, BotSkill s) noexcept {
    const BotParams& b = rules.bots;
    // Its collision look-ahead is the bots' own, the same at every level (owner, #375).
    return skill_at(rules.skill, b.level[std::min(at(static_cast<int>(s)), b.level.size() - 1)],
                    b.avoid_share);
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
    p.skill = bot_skill(rules, setup.skill);
    p.side = s % 2 == 0 ? 1.0f : -1.0f; // which way it breaks (no draw from the world's dice)
    seat.brain = p;
}

void fly_bots(World& w, const Rules& rules, std::span<InputCommand> commands) {
    const int seats = std::min(static_cast<int>(w.seats.size()), static_cast<int>(commands.size()));
    // Which bots fly this tick: not in the co-op opening, as nobody does; nor once the game is
    // over, under its end (bots don't keep it going, nor fight on).
    const auto flies = [&](int s) {
        const Seat& seat = w.seats[at(s)];
        return seat.bot && seat.state == SeatState::Flying && at(s) < w.bodies.size() &&
               !opening_now(w) && !w.match.over && fit(w.bodies[at(s)]);
    };
    // The Wingmen's places first (WingPlaces).
    WingPlaces places;
    places.own.fill(-1);
    for (int s = 0; s < seats; ++s) {
        if (flies(s)) {
            if (const int ward = wing_ward(w, s); ward >= 0) {
                places.own[at(s)] = places.wingmen[at(ward)]++;
            }
        }
    }
    for (int s = 0; s < seats; ++s) {
        Seat& seat = w.seats[at(s)];
        if (!seat.bot || seat.state != SeatState::Flying || at(s) >= w.bodies.size()) {
            continue;
        }
        InputCommand& c = commands[at(s)];
        c = InputCommand{}; // (hands-off while it doesn't fly, flies())
        if (!flies(s)) {
            continue;
        }
        seat.brain.body = s;
        seat.brain.hold_fire = guns_empty(w.bodies[at(s)]);
        const BotOrder o = order_for(w, rules, s, places);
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
    // ai_command (they're pilots in the world), picked as a seated Hunter picks (#375): an enemy
    // on its tail, its target kept, a threat, the best shot. Once neutral they're on their way
    // home.
    for (Pilot& p : w.pilots) {
        if (!p.bot || p.leaving || w.match.over || at(p.body) >= w.bodies.size() ||
            !fit(w.bodies[at(p.body)])) {
            continue;
        }
        const Body& self = w.bodies[at(p.body)];
        int prey = defend(p, w, rules, self);
        if (prey < 0) {
            prey = hunt_pick(w, rules, p, self, w.rng);
        }
        if (prey >= 0) {
            if (p.duty != Duty::Hunt || p.target != prey) {
                ai_parts::new_target(p);
            }
            p.duty = Duty::Hunt;
            p.target = prey;
        } else if (const int ward = nearest_player(w, self); ward >= 0) {
            // None up: on a player's wing (owner), out of a seat's wingmen's first places.
            p.duty = Duty::Cover;
            p.ward = ward;
            p.station_right_u = -2.0f * rules.bots.wing_right_u;
            p.station_ahead_u = -rules.bots.wing_back_u - 2.0f * rules.bots.wing_back_step_u;
            p.break_s = 0.0f; // (no break carried into its next fight)
        } else {
            p.duty = Duty::Hunt; // nobody to hunt or guard: over the base (ai_command)
            p.target = p.body;
            p.break_s = 0.0f;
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
