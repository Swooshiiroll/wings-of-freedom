#include "core/seats.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/map.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

[[nodiscard]] std::size_t at(int s) noexcept {
    return static_cast<std::size_t>(s);
}

// A seat's plane in the fight: flying, and not falling (design/bots_and_rules.md's "players
// flying").
[[nodiscard]] bool fit_to_fly(const World& w, int s) noexcept {
    const Body& b = w.bodies[at(s)];
    return w.seats[at(s)].state == SeatState::Flying && b.outcome == Outcome::Flying &&
           !b.damage.going_down;
}

// A player's seat, not a bot's (#361 step 3).
[[nodiscard]] bool player(const World& w, int s) noexcept {
    return !w.seats[at(s)].bot;
}

// A player flying (bots aren't "the players flying": a bot keeps nobody's multiplier going, takes
// no share, and has no SOS vote yet, design/bots_and_rules.md).
[[nodiscard]] bool player_up(const World& w, int s) noexcept {
    return player(w, s) && fit_to_fly(w, s);
}

// A new sortie's score: nothing yet, earning as the last did (the secret plane's doesn't).
[[nodiscard]] RunScore fresh(const RunScore& old) noexcept {
    RunScore s;
    s.earns = old.earns;
    return s;
}

// An empty seat's plane: out of the battle (landed, as far as the world goes).
void park(Body& b) noexcept {
    b.outcome = Outcome::ReturnedHome;
    b.damage.going_down = false;
}

void add_hurt(Seat& seat, int by, float amount) {
    for (auto& [who, much] : seat.hurt_by) {
        if (who == by) {
            much += amount;
            return;
        }
    }
    seat.hurt_by.emplace_back(by, amount);
}

void say(World& w, EventKind kind, int who, float damage = 0.0f) {
    const Body& b = w.bodies[at(who)];
    w.events.push_back(Event{kind, who, -1, b.x, b.y, b.z, damage});
}

// The flying players' middle and average height; kept as it was while nobody is flying.
void update_middle(World& w) noexcept {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    int n = 0;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        if (fit_to_fly(w, s)) {
            const Body& b = w.bodies[at(s)];
            x += b.x;
            y += b.y;
            z += b.z;
            ++n;
        }
    }
    if (n > 0) {
        const auto count = static_cast<float>(n);
        w.match.mid_x = x / count;
        w.match.mid_y = y / count;
        w.match.mid_z = z / count;
    }
}

// Every seat's chain ends: the multiplier starts again.
void reset_chains(World& w) noexcept {
    for (Seat& seat : w.seats) {
        seat.score.chain = 0;
        seat.score.chain_s = 0.0f;
    }
}

// This tick's points (design/multiplayer.md; the game rules' Points and Multiplier, #361): a kill
// pays by the Points rule, into each player's own chain while a player is in the air, at x1
// otherwise; the kill itself counts for whoever did it the most damage; the escort's kills go into
// the SOS's pot. A bot is never paid: its kills pay the players (design/bots_and_rules.md, Points
// and scoring).
void score_seats(World& w, const Rules& rules) {
    const GameRules& g = w.match.rules;
    const ScoreParams p = score_params(rules.score, g);
    for (Seat& seat : w.seats) {
        RunScore& s = seat.score;
        if (s.chain_s > 0.0f) {
            s.chain_s -= kTickSeconds;
            if (s.chain_s <= 0.0f) {
                s.chain_s = 0.0f;
                s.chain = 0;
            }
        }
    }
    // The multiplier carries on only while a player is in the air (owner): with none, everyone's
    // resets, and kills pay x1 and build nothing. A bot in the air doesn't keep it going (owner).
    std::vector<int> flying;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        if (player_up(w, s)) {
            flying.push_back(s);
        }
    }
    const bool anyone_up = !flying.empty();
    if (!anyone_up) {
        reset_chains(w);
    }
    // Every player in the game: a joiner not yet off the ground (in the Hangar, or waiting for the
    // wave's clear) earns from their take-off (owner, 2026-12-13). Bots never earn.
    std::vector<int> playing;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        const SeatState st = w.seats[at(s)].state;
        if (player(w, s) && st != SeatState::Empty && st != SeatState::Joining) {
            playing.push_back(s);
        }
    }
    const auto pay = [&](int s, int points) {
        RunScore& score = w.seats[at(s)].score;
        if (anyone_up) {
            score_points(score, points, p);
        } else if (score.earns) {
            score.points += points; // x1, outside the chain
        }
    };
    // Among the players flying; with none, every player in the game (owner), each share rounded
    // half up.
    const auto pay_split = [&](int base) {
        const std::vector<int>& among = anyone_up ? flying : playing;
        if (!among.empty()) {
            const auto share = static_cast<int>(
                std::floor(static_cast<float>(base) / static_cast<float>(among.size()) + 0.5f));
            for (const int s : among) {
                pay(s, share);
            }
        }
    };
    // `base` by the Points rule; `by` the seat credited (-1: none).
    const auto pay_kill = [&](int base, int by) {
        switch (g.points) {
        case PointsRule::Shared:
            for (const int s : playing) {
                pay(s, base);
            }
            break;
        case PointsRule::Individual:
            if (by >= 0 && w.seats[at(by)].bot) {
                // A bot's (owner): a wingman's pay the player it's guarding; a hunter's are split
                // as Split's.
                const int to = w.seats[at(by)].pays;
                if (std::find(playing.begin(), playing.end(), to) != playing.end()) {
                    pay(to, base);
                } else {
                    pay_split(base);
                }
            } else if (by >= 0) {
                pay(by, base);
            }
            break;
        case PointsRule::Split:
            pay_split(base);
            break;
        }
    };
    for (const Event& e : w.events) {
        if (e.kind == EventKind::WaveArrived) {
            for (Seat& seat : w.seats) {
                seat.score.waves += seat.state == SeatState::Flying ? 1 : 0;
            }
        } else if (e.kind == EventKind::WaveCleared && p.chain_per_wave) {
            reset_chains(w); // the Multiplier's Per Wave
        } else if (e.kind == EventKind::EnemyDown) {
            const PlaneType& type = plane_type(w.bodies[at(e.who)].type);
            const int base = kill_points(type, p);
            if (e.by >= 0 && team_of(w, e.by) == Team::Escort) {
                w.match.escort_pot +=
                    static_cast<int>(std::lround(static_cast<float>(base) * p.escort_share));
                continue;
            }
            const int by = seat_of(w, e.by);
            pay_kill(base, by);
            if (by >= 0) {
                count_kill(w.seats[at(by)].score, type);
            }
        } else if (e.kind == EventKind::FlakDown) {
            if (const int by = seat_of(w, e.by); by >= 0) {
                pay_kill(e.damage > 0.5f ? p.flak_heavy : p.flak_light, by); // as a kill (owner)
                ++w.seats[at(by)].score.guns;
            }
        }
    }
}

// Seat `s` has landed: its sortie is banked (with the SOS's escort pot on an SOS landing).
void landed(World& w, const Rules& rules, int s) {
    Seat& seat = w.seats[at(s)];
    const Body& b = w.bodies[at(s)];
    const bool sos = land(w, s);
    // (The secret plane earns nothing, as in singleplayer; nor does a bot, #361.)
    if (sos && seat.score.earns && !seat.bot) {
        seat.score.points += w.match.escort_pot;
    }
    seat.last = payout(seat.score, b, plane_of(rules, b).damage, rules.score, sos);
    add_sortie(seat.tally, seat.score, seat.last);
    seat.sos_landing = sos;
    seat.state = SeatState::AtBase;
    seat.timer_s = static_cast<float>(w.match.rules.runway_time_s); // Runway Time (#361)
    seat.go_now = false;
    Event e{EventKind::SeatLanded, s, -1, b.x, b.y, b.z, static_cast<float>(seat.last.total)};
    e.part = sos ? 1 : 0;
    w.events.push_back(e);
    // A landing keeps your multiplier (owner, #361): it carries on while a player is in the air.
    const int chain = seat.score.chain;
    const float chain_s = seat.score.chain_s;
    seat.score = fresh(seat.score);
    seat.score.chain = chain;
    seat.score.chain_s = chain_s;
    seat.hurt_by.clear();
}

// Seat `s` has crashed: its unbanked points are lost, and a teamkill is counted (and paid for by
// the Penalty rule) when a teammate did its plane the most damage. The Life Rule says when it's
// back (seats_tick).
void crashed(World& w, const Rules& /*rules*/, int s) {
    Seat& seat = w.seats[at(s)];
    const Body& b = w.bodies[at(s)];
    const GameRules& g = w.match.rules;
    seat.state = SeatState::Down;
    seat.timer_s = g.life == LifeRule::TimeDelay ? static_cast<float>(g.delay_s) : 0.0f;
    ++seat.deaths;
    add_sortie(seat.tally, seat.score, Payout{});
    int top = -1;
    float most = 0.0f;
    for (const auto& [who, much] : seat.hurt_by) {
        if (much > most) {
            most = much;
            top = who;
        }
    }
    const int killer = seat_of(w, top);
    // (Leaving the game sends a plane down: that's nobody's teamkill.)
    const bool teamkill = killer >= 0 && killer != s && !seat.leaving;
    int kept = 0; // the victim's unbanked points carried into the next life (+1:-1)
    if (teamkill && (seat.bot || w.seats[at(killer)].bot)) {
        // A bot's teamkill, or a bot's down (owner): counted, but nothing taken from a bot or
        // paid by one; a player downed by a bot loses or keeps their own as a victim does.
        ++w.seats[at(killer)].teamkills;
        if (!seat.bot && g.penalty == Penalty::PlusMinus) {
            kept = seat.score.points;
        }
    } else if (teamkill) {
        Seat& k = w.seats[at(killer)];
        ++k.teamkills;
        // The Penalty (owner): only unbanked points move, never below 0.
        const int lost = seat.score.points;
        switch (g.penalty) {
        case Penalty::OneOne: // the guilty party is docked what the victim lost
            k.score.points = std::max(0, k.score.points - lost);
            break;
        case Penalty::PlusMinus: { // the victim keeps theirs, and takes as much again, if there is
            const int taken = std::min(lost, k.score.points);
            k.score.points -= taken;
            kept = lost + taken;
            break;
        }
        case Penalty::None:
            break;
        }
    }
    w.events.push_back(Event{EventKind::PlayerDown, s, top, b.x, b.y, b.z, teamkill ? 1.0f : 0.0f});
    seat.score = fresh(seat.score); // your own multiplier resets (Timed and Per Wave)
    seat.score.points = kept;
    seat.hurt_by.clear();
    if (g.multiplier == MultiplierRule::Persistent && !seat.leaving && !seat.bot) {
        // A player shot down resets everyone's (owner); leaving isn't that, nor is a bot down.
        reset_chains(w);
    }
    if (seat.leaving) {
        seat = Seat{};
    }
}

void lift_off(World& w, const Rules& rules, int s, TakeOff kind) {
    Seat& seat = w.seats[at(s)];
    seat.state = SeatState::Flying; // first: an escort meeting this take-off counts it as flying
    take_off(w, rules, s, kind);
    seat.go_now = false;
    seat.hurt_by.clear();
}

} // namespace

bool seated(const World& w) noexcept {
    return !w.seats.empty();
}

int seat_of(const World& w, int body) noexcept {
    return body >= 0 && at(body) < w.seats.size() ? body : -1;
}

int players_in_game(const World& w) noexcept {
    return static_cast<int>(std::count_if(
        w.seats.begin(), w.seats.end(), [](const Seat& s) { return s.state != SeatState::Empty; }));
}

int players_flying(const World& w) noexcept {
    int n = 0;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        n += player_up(w, s) ? 1 : 0;
    }
    return n;
}

int seats_flying(const World& w) noexcept {
    int n = 0;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        n += fit_to_fly(w, s) ? 1 : 0;
    }
    return n;
}

int scaled_for_players(int n, int players, float per_player) noexcept {
    if (players <= 1) {
        return n;
    }
    const float grown =
        static_cast<float>(n) * (1.0f + per_player * static_cast<float>(players - 1));
    return static_cast<int>(std::floor(grown + 0.5f));
}

std::pair<float, float> formation_spot(const Rules& rules, int s) noexcept {
    const int rank = (s + 1) / 2;
    const float side = s == 0 ? 0.0f : (s % 2 == 1 ? 1.0f : -1.0f);
    const float x = static_cast<float>(kMapWidthU) * 0.5f +
                    side * static_cast<float>(rank) * rules.mp.formation_right_u;
    const float y = std::max(20.0f, rules.base.takeoff_u -
                                        static_cast<float>(rank) * rules.mp.formation_back_u);
    return {x, y};
}

void start_seats(World& w, const Rules& rules, int count, std::uint32_t occupied) {
    count = std::clamp(count, 1, kMaxSeats);
    w.seats.assign(at(count), Seat{});
    if (w.bodies.size() < at(count)) {
        w.bodies.resize(at(count));
    }
    for (int s = 0; s < count; ++s) {
        take_off(w, rules, s, TakeOff::Start);
        if (((occupied >> s) & 1u) != 0u) {
            w.seats[at(s)].state = SeatState::Flying;
        } else {
            park(w.bodies[at(s)]);
        }
    }
    const auto [x, y] = formation_spot(rules, 0);
    w.match.mid_x = x;
    w.match.mid_y = y;
    w.match.mid_z = w.bodies.front().z;
    update_middle(w);
}

void join_seat(World& w, int s, bool hangar, bool out_for_good, bool sos_used) {
    if (seat_of(w, s) < 0 || w.seats[at(s)].state != SeatState::Empty) {
        return;
    }
    Seat& seat = w.seats[at(s)];
    seat = Seat{};
    seat.sos_used = sos_used; // Once per Player: theirs, by their key (#361, owner)
    if (out_for_good) {
        seat.state = SeatState::Down; // Permadeath: they watch until the game ends (owner)
        return;
    }
    seat.state = SeatState::Joining;
    seat.hangar = hangar;
}

void start_opening(World& w, float opening_s) noexcept {
    const float s = std::max(0.0f, opening_s);
    w.waves.timer_s += s;
    w.match.opening_until = w.tick + static_cast<std::int64_t>(std::lround(s / kTickSeconds));
}

bool opening_now(const World& w) noexcept {
    return w.tick < w.match.opening_until;
}

void leave_hangar(World& w, int s) noexcept {
    if (seat_of(w, s) >= 0) {
        w.seats[at(s)].hangar = false;
    }
}

void leave_seat(World& w, const Rules& rules, int s) {
    if (seat_of(w, s) < 0) {
        return;
    }
    Seat& seat = w.seats[at(s)];
    Body& b = w.bodies[at(s)];
    if (seat.state == SeatState::Flying && b.outcome == Outcome::Flying) {
        seat.leaving = true;  // it goes down, and the seat empties when it has crashed
        seat.hurt_by.clear(); // nobody's teamkill
        if (!b.damage.going_down) {
            break_part(b, Part::Cockpit, plane_of(rules, b).damage);
        }
        return;
    }
    if (seat.state == SeatState::AtBase || seat.state == SeatState::Joining) {
        park(b);
    }
    seat = Seat{};
}

void request_take_off(World& w, int s) noexcept {
    if (seat_of(w, s) >= 0 && w.seats[at(s)].state == SeatState::AtBase) {
        w.seats[at(s)].go_now = true;
    }
}

void seats_sos(World& w, const Rules& rules, std::span<const InputCommand> commands) {
    Match& m = w.match;
    const BaseState& base = w.base;
    const int seats = static_cast<int>(w.seats.size());
    // The SOS rule says whose SOS there is to call (#361): the runway must be shut.
    const bool open_to_call = runway_shut(base) && w.match.rules.sos != SosRule::Disabled;
    // (Bots neither call nor confirm an SOS yet: #361 step 3B gives them their vote.)
    const auto pressed = [&](int s) {
        return at(s) < commands.size() && commands[at(s)].sos && player_up(w, s);
    };
    const auto all_confirmed = [&] {
        for (int s = 0; s < seats; ++s) {
            if (player_up(w, s) && ((m.sos.confirmed >> s) & 1u) == 0u) {
                return false;
            }
        }
        return true;
    };
    const auto call = [&] {
        // The caller's plane, or the first confirming one still flying, calls it.
        const int asked = m.sos.caller;
        int by = fit_to_fly(w, asked) ? asked : -1;
        for (int s = 0; s < seats && by < 0; ++s) {
            by = fit_to_fly(w, s) && ((m.sos.confirmed >> s) & 1u) != 0u ? s : -1;
        }
        m.sos = SosRequest{};
        if (by < 0 || !call_sos(w, rules, by, asked)) {
            say(w, EventKind::SosLapsed, asked); // nobody left flying to call it
        }
    };
    if (m.sos.caller < 0) {
        if (!open_to_call) {
            return;
        }
        int caller = -1;
        for (int s = 0; s < seats && caller < 0; ++s) {
            caller = pressed(s) && sos_available(w, s) ? s : -1;
        }
        if (caller < 0) {
            return;
        }
        // SOS Voting Open: called at once by anyone (owner); Democratic: as before, unless nobody
        // else is flying.
        if (w.match.rules.voting == SosVoting::Open || players_flying(w) <= 1) {
            call_sos(w, rules, caller);
            return;
        }
        m.sos = SosRequest{caller, static_cast<float>(w.match.rules.vote_s), 1u << caller};
        say(w, EventKind::SosAsked, caller);
    } else if (!open_to_call) {
        // The runway opened by itself, or another way: nothing left to ask.
        say(w, EventKind::SosLapsed, m.sos.caller);
        m.sos = SosRequest{};
        return;
    }
    for (int s = 0; s < seats; ++s) {
        if (pressed(s) && ((m.sos.confirmed >> s) & 1u) == 0u) {
            m.sos.confirmed |= 1u << s;
            say(w, EventKind::SosConfirmed, s);
        }
    }
    if (all_confirmed()) {
        call();
        return;
    }
    m.sos.timer_s -= kTickSeconds;
    if (m.sos.timer_s <= 0.0f) {
        say(w, EventKind::SosLapsed, m.sos.caller);
        m.sos = SosRequest{};
    }
}

void note_hurt(World& w, int body, int by, float amount) {
    if (!seated(w) || amount <= 0.0f) {
        return;
    }
    if (const int s = seat_of(w, body); s >= 0) {
        add_hurt(w.seats[at(s)], by < 0 ? -2 : by, amount);
        return;
    }
    if (const int s = seat_of(w, by); s >= 0) {
        for (Pilot& p : w.pilots) {
            if (p.body == body) {
                p.damage_by[at(s)] += amount;
            }
        }
    }
}

// The points of this tick's events, for seats_tick (and the tests).
void seats_score(World& w, const Rules& rules) {
    score_seats(w, rules);
}

void seats_tick(World& w, const Rules& rules) {
    if (!seated(w)) {
        return;
    }
    // Over (every player was down at once): the seats stay as they were, so the end's scoreboard
    // is final; a bot still flying changes nothing under it (#361 step 3).
    if (w.match.over) {
        return;
    }
    for (const Event& e : w.events) {
        if ((e.kind == EventKind::RoundHitPlane || e.kind == EventKind::BlastHitPlane) &&
            seat_of(w, e.who) >= 0) {
            add_hurt(w.seats[at(e.who)], e.by < 0 ? -2 : e.by, e.damage);
        }
    }
    score_seats(w, rules);
    // Not while the co-op opening plays: a late joiner takes off once it's over.
    const bool join_now =
        !opening_now(w) && (!w.waves.enabled || w.waves.current == 0 || w.waves.cleared);
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        Seat& seat = w.seats[at(s)];
        const Body& b = w.bodies[at(s)];
        switch (seat.state) {
        case SeatState::Empty:
            break;
        case SeatState::Joining:
            if (join_now && !w.match.over && !seat.hangar) {
                lift_off(w, rules, s, TakeOff::Join);
            }
            break;
        case SeatState::Flying:
            if (b.outcome == Outcome::ReturnedHome) {
                landed(w, rules, s);
                if (seat.leaving) {
                    park(w.bodies[at(s)]);
                    seat = Seat{};
                }
            } else if (b.outcome != Outcome::Flying) {
                crashed(w, rules, s);
            }
            break;
        case SeatState::AtBase:
            seat.timer_s -= kTickSeconds;
            if (seat.timer_s <= 0.0f || seat.go_now) {
                lift_off(w, rules, s, TakeOff::Landing);
            }
            break;
        case SeatState::Down: {
            // The Life Rule (design/bots_and_rules.md).
            const LifeRule life = w.match.rules.life;
            if (life == LifeRule::Permadeath || w.match.over) {
                break; // out until the game ends
            }
            if (life == LifeRule::WaveClear) {
                // When the wave is cleared; in the break between waves, at once.
                if (!w.waves.enabled || w.waves.current == 0 || w.waves.cleared) {
                    lift_off(w, rules, s, TakeOff::Respawn);
                }
                break;
            }
            seat.timer_s -= kTickSeconds;
            if (seat.timer_s <= 0.0f) {
                lift_off(w, rules, s, TakeOff::Respawn);
            }
            break;
        }
        }
    }
    // The game ends when every player in the fight is down at once (joiners still waiting to take
    // off aren't in it yet). Bots don't keep it going (owner).
    bool any = false;
    bool all_down = true;
    for (const Seat& seat : w.seats) {
        if (seat.bot || seat.state == SeatState::Empty || seat.state == SeatState::Joining) {
            continue;
        }
        any = true;
        all_down = all_down && seat.state == SeatState::Down;
    }
    if (any && all_down && !w.match.over) {
        w.match.over = true;
        w.events.push_back(
            Event{EventKind::GameOver, -1, -1, w.match.mid_x, w.match.mid_y, w.match.mid_z, 0.0f});
    }
    update_middle(w);
}

} // namespace wof
