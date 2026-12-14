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

// A seat's plane in the fight: flying, and not falling.
[[nodiscard]] bool fit_to_fly(const World& w, int s) noexcept {
    const Body& b = w.bodies[at(s)];
    return w.seats[at(s)].state == SeatState::Flying && b.outcome == Outcome::Flying &&
           !b.damage.going_down;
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

// This tick's points (design/multiplayer.md): every kill pays every player in the game, into
// their own sortie and chain; the kill itself counts for whoever did it the most damage; the
// escort's kills go into the SOS's pot.
void score_seats(World& w, const Rules& rules) {
    const ScoreParams& p = rules.score;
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
    // Everyone in the fight; a joiner not yet off the ground (in the Hangar, or waiting for the
    // wave's clear) earns from their take-off (owner, 2026-12-13).
    const auto pay_all = [&](int base) {
        for (Seat& seat : w.seats) {
            if (seat.state != SeatState::Empty && seat.state != SeatState::Joining) {
                score_points(seat.score, base, p);
            }
        }
    };
    for (const Event& e : w.events) {
        if (e.kind == EventKind::WaveArrived) {
            for (Seat& seat : w.seats) {
                seat.score.waves += seat.state == SeatState::Flying ? 1 : 0;
            }
        } else if (e.kind == EventKind::EnemyDown) {
            const PlaneType& type = plane_type(w.bodies[at(e.who)].type);
            const int base = kill_points(type, p);
            if (e.by >= 0 && team_of(w, e.by) == Team::Escort) {
                w.match.escort_pot +=
                    static_cast<int>(std::lround(static_cast<float>(base) * p.escort_share));
                continue;
            }
            pay_all(base);
            if (const int by = seat_of(w, e.by); by >= 0) {
                count_kill(w.seats[at(by)].score, type);
            }
        } else if (e.kind == EventKind::FlakDown) {
            if (const int by = seat_of(w, e.by); by >= 0) {
                pay_all(e.damage > 0.5f ? p.flak_heavy : p.flak_light);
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
    if (sos && seat.score.earns) { // the secret plane earns nothing, as in singleplayer
        seat.score.points += w.match.escort_pot;
    }
    seat.last = payout(seat.score, b, plane_of(rules, b).damage, rules.score, sos);
    add_sortie(seat.tally, seat.score, seat.last);
    seat.sos_landing = sos;
    seat.state = SeatState::AtBase;
    seat.timer_s = rules.mp.base_s;
    seat.go_now = false;
    Event e{EventKind::SeatLanded, s, -1, b.x, b.y, b.z, static_cast<float>(seat.last.total)};
    e.part = sos ? 1 : 0;
    w.events.push_back(e);
    seat.score = fresh(seat.score);
    seat.hurt_by.clear();
}

// Seat `s` has crashed: its unbanked points are lost, and a teamkill is counted (and paid for,
// with the penalty on) when a teammate did its plane the most damage.
void crashed(World& w, const Rules& rules, int s) {
    Seat& seat = w.seats[at(s)];
    const Body& b = w.bodies[at(s)];
    seat.state = SeatState::Down;
    seat.timer_s = rules.mp.respawn_s;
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
    if (teamkill) {
        Seat& k = w.seats[at(killer)];
        ++k.teamkills;
        if (w.match.teamkill_penalty) {
            k.score.points =
                std::max(0, k.score.points - kill_points(plane_type(b.type), rules.score));
        }
    }
    w.events.push_back(Event{EventKind::PlayerDown, s, top, b.x, b.y, b.z, teamkill ? 1.0f : 0.0f});
    seat.score = fresh(seat.score);
    seat.hurt_by.clear();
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

void join_seat(World& w, int s, bool hangar) {
    if (seat_of(w, s) < 0 || w.seats[at(s)].state != SeatState::Empty) {
        return;
    }
    w.seats[at(s)] = Seat{};
    w.seats[at(s)].state = SeatState::Joining;
    w.seats[at(s)].hangar = hangar;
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
    const bool open_to_call = base.closed_s > 0.0f && !base.sos_used;
    const auto pressed = [&](int s) {
        return at(s) < commands.size() && commands[at(s)].sos && fit_to_fly(w, s);
    };
    const auto all_confirmed = [&] {
        for (int s = 0; s < seats; ++s) {
            if (fit_to_fly(w, s) && ((m.sos.confirmed >> s) & 1u) == 0u) {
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
        if (by < 0 || !call_sos(w, rules, by)) {
            say(w, EventKind::SosLapsed, asked); // nobody left flying to call it
        }
    };
    if (m.sos.caller < 0) {
        if (!open_to_call) {
            return;
        }
        int caller = -1;
        for (int s = 0; s < seats && caller < 0; ++s) {
            caller = pressed(s) ? s : -1;
        }
        if (caller < 0) {
            return;
        }
        if (players_flying(w) <= 1) {
            call_sos(w, rules, caller); // nobody else flying: called at once
            return;
        }
        m.sos = SosRequest{caller, rules.mp.sos_confirm_s, 1u << caller};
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
        case SeatState::Down:
            seat.timer_s -= kTickSeconds;
            if (seat.timer_s <= 0.0f && !w.match.over) {
                lift_off(w, rules, s, TakeOff::Respawn);
            }
            break;
        }
    }
    // The game ends when every player in the fight is down at once (joiners still waiting to take
    // off aren't in it yet).
    bool any = false;
    bool all_down = true;
    for (const Seat& seat : w.seats) {
        if (seat.state == SeatState::Empty || seat.state == SeatState::Joining) {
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
