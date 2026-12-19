#include "core/base.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

#include "core/map.hpp"
#include "core/world.hpp"

namespace wof {

PlaneId escort_type(PlaneId mine) noexcept {
    const FighterLine line = fighter_line(plane_type(mine).nation);
    if (line.empty()) {
        return mine; // a nation with no line sends its own (none can be flown yet)
    }
    const auto last = static_cast<int>(line.size()) - 1;
    const int step = line_step(mine);
    return line[static_cast<std::size_t>(step < 0 ? last : std::min(step + 2, last))];
}

namespace {

constexpr float kSpacingU = 60.0f; // between the escort's places

// The escort's `i`th fighter (of rules.base.escorts), a `type`, covering body `ward`: from the
// south of it, in its place across the line.
void escort_fighter(World& w, const Rules& rules, PlaneId type, int ward, int i, Skill skill) {
    const Body me = w.bodies[static_cast<std::size_t>(ward)]; // a copy: the vector grows
    const BaseParams& p = rules.base;
    const float y = std::max(50.0f, me.y - p.escort_behind_u); // from the south
    const float side = static_cast<float>(i) - static_cast<float>(p.escorts - 1) * 0.5f;
    const float x = me.x + side * kSpacingU;
    const float heading = std::atan2(me.x - x, me.y - y) * 180.0f / std::numbers::pi_v<float>;
    spawn_fighter(w, rules, type, Style::Turn, skill, x, y, me.z,
                  std::fmod(heading + 360.0f, 360.0f));
    Body& flown = w.bodies.back(); // spawned as an enemy: yours has a full engine
    flown.enemy = false;
    repair(flown, plane_of(rules, flown).damage);
    Pilot& pilot = w.pilots.back();
    pilot.friendly = true;
    pilot.duty = Duty::Cover;
    pilot.ward = ward;
    pilot.station_right_u = side * kSpacingU * 1.5f;
    pilot.station_ahead_u = -40.0f - 30.0f * std::abs(side);
}

// Four escorts (design/base.md, design/aircraft_roster.md). In multiplayer they're shared out
// over the players flying, the SOS's caller first, each covering one; and their planes over the
// players' nations, the caller's first (owner, 2026-12-12).
void spawn_escort(World& w, const Rules& rules) {
    const Skill skill = skill_of(rules.ai, std::max(1, w.waves.current));
    const int escorts = rules.base.escorts;
    if (!seated(w)) {
        const PlaneId type = escort_type(static_cast<PlaneId>(w.bodies.front().type));
        for (int i = 0; i < escorts; ++i) {
            escort_fighter(w, rules, type, 0, i, skill);
        }
        return;
    }
    const int seats = static_cast<int>(w.seats.size());
    const int caller = std::clamp(w.match.sos_caller, 0, seats - 1);
    std::vector<int> wards; // the players flying, from the caller round
    for (int k = 0; k < seats; ++k) {
        const int s = (caller + k) % seats;
        if (w.seats[static_cast<std::size_t>(s)].state == SeatState::Flying &&
            w.bodies[static_cast<std::size_t>(s)].outcome == Outcome::Flying) {
            wards.push_back(s);
        }
    }
    if (wards.empty()) {
        return;
    }
    // A plane of each nation to take the escort's planes from: the caller's first, flying or not,
    // then the first of the wards of each other nation, in the same order. A bot's plane isn't
    // one (#361: the escort's fighters are the players' nations only, owner).
    std::vector<int> by_nation;
    if (!w.seats[static_cast<std::size_t>(caller)].bot) { // (a bot's call: #361 step 3B)
        by_nation.push_back(caller);
    }
    for (const int s : wards) {
        if (w.seats[static_cast<std::size_t>(s)].bot) {
            continue;
        }
        const Nation n = plane_type(w.bodies[static_cast<std::size_t>(s)].type).nation;
        if (std::none_of(by_nation.begin(), by_nation.end(), [&](int other) {
                return plane_type(w.bodies[static_cast<std::size_t>(other)].type).nation == n;
            })) {
            by_nation.push_back(s);
        }
    }
    // A bot called it with no player flying: the first player in the game's nation.
    for (int s = 0; s < seats && by_nation.empty(); ++s) {
        const Seat& seat = w.seats[static_cast<std::size_t>(s)];
        if (!seat.bot && seat.state != SeatState::Empty) {
            by_nation.push_back(s);
        }
    }
    if (by_nation.empty()) {
        by_nation.push_back(caller);
    }
    for (int i = 0; i < escorts; ++i) {
        const int ward = wards[static_cast<std::size_t>(i) % wards.size()];
        const int of = by_nation[static_cast<std::size_t>(i) % by_nation.size()];
        const PlaneId type =
            escort_type(static_cast<PlaneId>(w.bodies[static_cast<std::size_t>(of)].type));
        escort_fighter(w, rules, type, ward, i, skill);
    }
}

void dismiss_escort(World& w) noexcept {
    for (Pilot& p : w.pilots) {
        if (p.friendly && !p.bot) { // (a bot flying on off its seat isn't the escort, #361 3C)
            p.leaving = true;
        }
    }
}

// A base event, at body `who` (singleplayer's: body 0, yours); in multiplayer -1 puts it at the
// players' middle.
void say(World& w, EventKind kind, int who = 0) {
    if (who < 0) {
        w.events.push_back(Event{kind, -1, -1, w.match.mid_x, w.match.mid_y, w.match.mid_z, 0.0f});
        return;
    }
    const Body& me = w.bodies[static_cast<std::size_t>(who)];
    w.events.push_back(Event{kind, who, -1, me.x, me.y, me.z, 0.0f});
}

// The runway opens: what shut it, and any window or wait, is over.
void open_runway(BaseState& s) noexcept {
    s.closed_s = 0.0f;
    s.shut_for_wave = false;
    s.pending = false;
    s.window_s = -1.0f;
    s.window_sos = false;
    s.landers = 0;
    s.landed = 0;
    s.out_s = -1.0f;
    s.window_cleared = false;
}

// Multiplayer: the Return or SOS Window is over: run out, or closed with nobody left to land in it
// (base_tick). The SOS ends with its own (owner), and the runway shuts by Runway Usage: until the
// next wave's clear (Once; a clear while the window ran counts, and leaves it open, owner), or for
// the cooldown from its landers' last take-off (Cooldown), `since_out` seconds ago.
void end_window(World& w, float since_out = 0.0f) {
    BaseState& s = w.base;
    const GameRules& g = w.match.rules;
    const bool cleared = s.window_cleared;
    s.window_s = -1.0f;
    s.landed = 0;
    s.out_s = -1.0f;
    s.window_cleared = false;
    if (s.window_sos) {
        s.sos_open = false;
        s.window_sos = false;
    }
    switch (g.runway) {
    case RunwayUsage::Once:
        s.shut_for_wave = !cleared;
        s.landers = 0;
        break;
    case RunwayUsage::Cooldown:
        if (s.landers == 0) {
            s.closed_s = std::max(0.0f, static_cast<float>(g.cooldown_s) - since_out);
        } else {
            s.pending = true;
        }
        break;
    case RunwayUsage::Open:
        s.landers = 0;
        break;
    }
}

// Whether a player is flying who hasn't landed in the window: someone who can still land in it.
[[nodiscard]] bool someone_to_land(const World& w) noexcept {
    for (std::size_t i = 0; i < w.seats.size() && i < 32; ++i) {
        const Body& b = w.bodies[i];
        if (w.seats[i].state == SeatState::Flying && b.outcome == Outcome::Flying &&
            !b.damage.going_down && ((w.base.landed >> i) & 1u) == 0u) {
            return true;
        }
    }
    return false;
}

} // namespace

bool runway_shut(const BaseState& s) noexcept {
    return s.closed_s > 0.0f || s.shut_for_wave || s.pending;
}

RunwayDial runway_dial(const World& w) noexcept {
    RunwayDial d;
    d.full_s = std::max(static_cast<float>(w.match.rules.cooldown_s), w.base.closed_s);
    d.closed_s = w.base.shut_for_wave ? d.full_s : w.base.closed_s;
    return d;
}

bool sos_available(const World& w, int seat) noexcept {
    switch (w.match.rules.sos) {
    case SosRule::Disabled:
        return false;
    case SosRule::Unlimited:
        return true;
    case SosRule::OncePerPlayer:
        if (seated(w)) {
            return seat >= 0 && static_cast<std::size_t>(seat) < w.seats.size() &&
                   !w.seats[static_cast<std::size_t>(seat)].sos_used;
        }
        return !w.base.sos_used; // (not offered in singleplayer: one pilot, one SOS)
    case SosRule::OncePerGame:
    case SosRule::EveryWave:
        return !w.base.sos_used;
    }
    return false;
}

bool call_sos(World& w, const Rules& rules, int caller, int user) {
    BaseState& s = w.base;
    const int whose = user >= 0 ? user : caller;
    if (caller < 0 || static_cast<std::size_t>(caller) >= w.bodies.size() ||
        w.bodies[static_cast<std::size_t>(caller)].outcome != Outcome::Flying || !runway_shut(s) ||
        !sos_available(w, whose)) {
        return false;
    }
    open_runway(s);
    if (w.match.rules.sos == SosRule::OncePerPlayer && seated(w)) {
        w.seats[static_cast<std::size_t>(whose)].sos_used = true;
    } else if (w.match.rules.sos != SosRule::Unlimited) {
        s.sos_used = true;
    }
    s.sos_open = true;
    s.escort_in_s = rules.base.sos_escort_s;
    if (seated(w)) {
        w.match.sos_caller = caller;
        w.match.escort_pot = 0;   // this SOS's escort starts with nothing earned
        s.escort_leave_s = -1.0f; // a last SOS's escort leaves with this one's, not before it
    }
    say(w, EventKind::SosCalled, caller);
    return true;
}

void base_tick(World& w, const Rules& rules, float dt) {
    const bool seats = seated(w);
    if (!seats && (w.bodies.empty() || w.bodies.front().outcome != Outcome::Flying)) {
        return;
    }
    const int at = seats ? -1 : 0; // where its events are
    BaseState& s = w.base;
    const GameRules& g = w.match.rules;
    // Once: a wave's clear opens it (owner).
    if (s.shut_for_wave && std::any_of(w.events.begin(), w.events.end(), [](const Event& e) {
            return e.kind == EventKind::WaveCleared;
        })) {
        s.shut_for_wave = false;
        say(w, EventKind::RunwayOpened, at);
    }
    if (seats) {
        if (s.window_s >= 0.0f && std::any_of(w.events.begin(), w.events.end(), [](const Event& e) {
                return e.kind == EventKind::WaveCleared;
            })) {
            s.window_cleared = true;
        }
        for (std::size_t i = 0; i < w.seats.size() && i < 32; ++i) {
            if (w.seats[i].state != SeatState::AtBase) {
                s.landers &= ~(1u << i);
            }
        }
        // The Return or SOS Window runs its full time while someone can still land in it (owner):
        // once every lander is off again and nobody flying is left who hasn't landed, it closes,
        // its cooldown from the last take-off.
        if (s.window_s >= 0.0f) {
            if (s.landers != 0u) {
                s.out_s = -1.0f;
            } else {
                s.out_s = s.out_s < 0.0f ? 0.0f : s.out_s + dt;
            }
            s.window_s -= dt;
            if (s.window_s <= 0.0f) {
                end_window(w);
            } else if (s.landers == 0u && s.landed != 0u && !someone_to_land(w)) {
                end_window(w, s.out_s);
            }
        }
        // Its landers still at base: shut, for the longest the wait can still be, until the last
        // takes off and the cooldown starts (owner).
        if (s.pending) {
            if (s.landers == 0) {
                s.pending = false;
                s.closed_s = static_cast<float>(g.cooldown_s);
            } else {
                float longest = 0.0f;
                for (std::size_t i = 0; i < w.seats.size(); ++i) {
                    if (((s.landers >> i) & 1u) != 0u) {
                        longest = std::max(longest, w.seats[i].timer_s);
                    }
                }
                s.closed_s = longest + static_cast<float>(g.cooldown_s);
            }
        }
    }
    if (s.closed_s > 0.0f && !s.pending) {
        s.closed_s -= dt;
        if (s.closed_s <= 0.0f) {
            s.closed_s = 0.0f;
            say(w, EventKind::RunwayOpened, at);
        }
    }
    // (It covers bots as it covers players, #361: it comes for either.)
    if (s.escort_in_s >= 0.0f && (!seats || seats_flying(w) > 0)) {
        s.escort_in_s -= dt;
        if (s.escort_in_s <= 0.0f) {
            s.escort_in_s = -1.0f;
            spawn_escort(w, rules);
            say(w, EventKind::EscortArrived, at);
        }
    }
    if (s.escort_leave_s >= 0.0f) {
        s.escort_leave_s -= dt;
        if (s.escort_leave_s <= 0.0f) {
            s.escort_leave_s = -1.0f;
            dismiss_escort(w);
        }
    }
}

bool land(World& w, int body) noexcept {
    BaseState& s = w.base;
    if (!seated(w)) {
        if (s.escort_in_s >= 0.0f) {
            s.escort_in_s = -1.0f;
            s.escort_waiting = true;
        }
        return s.sos_open;
    }
    // Multiplayer: the first landing while the runway is open starts its window, the SOS's under
    // the SOS (owner); everyone landing before it ends lands the same way.
    if (w.match.rules.runway != RunwayUsage::Open && s.window_s < 0.0f && !runway_shut(s)) {
        s.window_sos = s.sos_open;
        s.window_s = static_cast<float>(s.sos_open ? w.match.rules.sos_window_s
                                                   : w.match.rules.return_window_s);
        s.landed = 0;
        s.out_s = -1.0f;
        s.window_cleared = false;
    }
    if (s.window_s >= 0.0f && body >= 0 && body < 32) {
        s.landers |= 1u << static_cast<unsigned>(body);
        s.landed |= 1u << static_cast<unsigned>(body);
    }
    return s.sos_open;
}

void take_off(World& w, const Rules& rules, int fit, float training_s) {
    if (w.bodies.empty()) {
        return;
    }
    Body& me = w.bodies.front();
    const bool unhurt = me.unhurt;
    const bool endless = me.endless;
    const Look look = me.look; // its paint (#290) flies out again with it
    const float x = std::clamp(me.x, 100.0f, static_cast<float>(kMapWidthU) - 100.0f);
    me = new_plane(rules, static_cast<PlaneId>(me.type), x, rules.base.takeoff_u, 0.0f, fit);
    me.unhurt = unhurt;
    me.endless = endless;
    me.look = look;
    w.rounds.clear();
    w.bombs.clear();

    BaseState& s = w.base;
    const bool sos_landing = s.sos_open;
    s.sos_open = false; // singleplayer's SOS opens the runway until you land (owner)
    // Runway Usage (#361); Training keeps today's runway (training_s).
    open_runway(s);
    if (training_s > 0.0f) {
        s.closed_s = training_s;
    } else {
        switch (w.match.rules.runway) {
        case RunwayUsage::Cooldown:
            s.closed_s = static_cast<float>(w.match.rules.cooldown_s);
            break;
        case RunwayUsage::Once:
            s.shut_for_wave = true;
            break;
        case RunwayUsage::Open:
            break;
        }
    }
    if (!w.waves.enabled) {
        s.sos_used = false; // the training range has no waves: one SOS a flight out
    }
    if (s.escort_waiting) {
        s.escort_waiting = false;
        spawn_escort(w, rules);
        say(w, EventKind::EscortArrived);
    }
    s.escort_leave_s = sos_landing ? rules.base.escort_after_s : -1.0f;
    if (!sos_landing) {
        dismiss_escort(w);
    }
}

void take_off(World& w, const Rules& rules, int body, TakeOff kind) {
    if (body < 0 || static_cast<std::size_t>(body) >= w.bodies.size()) {
        return;
    }
    Body& me = w.bodies[static_cast<std::size_t>(body)];
    const Look look = me.look; // its paint flies out again with it
    const PlaneId type = static_cast<std::size_t>(body) < rules.fits.size()
                             ? rules.fits[static_cast<std::size_t>(body)].type
                             : static_cast<PlaneId>(me.type);
    const auto [x, y] = formation_spot(rules, body);
    me = new_plane(rules, type, x, y, 0.0f, body);
    me.look = look;
    w.events.push_back(
        Event{EventKind::SeatTookOff, body, -1, me.x, me.y, me.z, static_cast<float>(kind)});
    const bool from_sos = static_cast<std::size_t>(body) < w.seats.size() &&
                          w.seats[static_cast<std::size_t>(body)].sos_landing;
    if (kind == TakeOff::Landing && from_sos) {
        // The windows run their full time (owner): no take-off shuts the runway or ends the SOS.
        // The first from an SOS landing sends the escort home a while later, as before.
        BaseState& s = w.base;
        if (s.escort_leave_s < 0.0f) {
            s.escort_leave_s = rules.base.escort_after_s;
            if (s.escort_in_s >= 0.0f) {
                // Not here yet: it meets this take-off, as singleplayer's waits for yours, so it
                // is flying before its time to leave comes.
                s.escort_in_s = -1.0f;
                spawn_escort(w, rules);
                say(w, EventKind::EscortArrived, -1);
            }
        }
    }
}

int escorts_flying(const World& w) noexcept {
    int n = 0;
    for (const Pilot& p : w.pilots) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        n += p.friendly && !p.bot && !p.leaving && b.outcome == Outcome::Flying &&
                     !b.damage.going_down
                 ? 1
                 : 0;
    }
    return n;
}

} // namespace wof
