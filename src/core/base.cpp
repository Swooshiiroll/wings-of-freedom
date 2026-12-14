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
    // then the first of the wards of each other nation, in the same order.
    std::vector<int> by_nation{caller};
    for (const int s : wards) {
        const Nation n = plane_type(w.bodies[static_cast<std::size_t>(s)].type).nation;
        if (std::none_of(by_nation.begin(), by_nation.end(), [&](int other) {
                return plane_type(w.bodies[static_cast<std::size_t>(other)].type).nation == n;
            })) {
            by_nation.push_back(s);
        }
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
        if (p.friendly) {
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

} // namespace

bool call_sos(World& w, const Rules& rules, int caller) {
    BaseState& s = w.base;
    if (caller < 0 || static_cast<std::size_t>(caller) >= w.bodies.size() ||
        w.bodies[static_cast<std::size_t>(caller)].outcome != Outcome::Flying ||
        s.closed_s <= 0.0f || s.sos_used) {
        return false;
    }
    s.closed_s = 0.0f;
    s.sos_used = true;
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
    if (s.closed_s > 0.0f) {
        s.closed_s -= dt;
        if (s.closed_s <= 0.0f) {
            s.closed_s = 0.0f;
            say(w, EventKind::RunwayOpened, at);
        }
    }
    if (s.escort_in_s >= 0.0f && (!seats || players_flying(w) > 0)) {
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
    (void)body; // whose landing: one base for everyone; the seat keeps its own SOS landing
    BaseState& s = w.base;
    if (!seated(w) && s.escort_in_s >= 0.0f) {
        s.escort_in_s = -1.0f;
        s.escort_waiting = true;
    }
    return s.sos_open;
}

void take_off(World& w, const Rules& rules, int fit) {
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
    s.sos_open = false;
    s.closed_s = rules.base.closed_s;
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
    if (kind == TakeOff::Landing) {
        BaseState& s = w.base;
        s.closed_s = rules.base.closed_s;
        if (s.sos_open) { // the take-off that ends the SOS: the escort stays a while longer
            s.sos_open = false;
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
        n += p.friendly && !p.leaving && b.outcome == Outcome::Flying && !b.damage.going_down ? 1
                                                                                              : 0;
    }
    return n;
}

} // namespace wof
