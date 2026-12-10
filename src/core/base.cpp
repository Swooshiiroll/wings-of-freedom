#include "core/base.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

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

// Four escorts (design/base.md, design/aircraft_roster.md).
void spawn_escort(World& w, const Rules& rules) {
    const Body me = w.bodies.front(); // a copy: the vector grows
    const PlaneId type = escort_type(static_cast<PlaneId>(me.type));
    const Skill skill = skill_of(rules.ai, std::max(1, w.waves.current));
    const BaseParams& p = rules.base;
    const float y = std::max(50.0f, me.y - p.escort_behind_u); // from the south
    for (int i = 0; i < p.escorts; ++i) {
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
        pilot.station_right_u = side * kSpacingU * 1.5f;
        pilot.station_ahead_u = -40.0f - 30.0f * std::abs(side);
    }
}

void dismiss_escort(World& w) noexcept {
    for (Pilot& p : w.pilots) {
        if (p.friendly) {
            p.leaving = true;
        }
    }
}

void say(World& w, EventKind kind) {
    const Body& me = w.bodies.front();
    w.events.push_back(Event{kind, 0, -1, me.x, me.y, me.z, 0.0f});
}

} // namespace

bool call_sos(World& w, const Rules& rules) {
    BaseState& s = w.base;
    if (w.bodies.empty() || w.bodies.front().outcome != Outcome::Flying || s.closed_s <= 0.0f ||
        s.sos_used) {
        return false;
    }
    s.closed_s = 0.0f;
    s.sos_used = true;
    s.sos_open = true;
    s.escort_in_s = rules.base.sos_escort_s;
    say(w, EventKind::SosCalled);
    return true;
}

void base_tick(World& w, const Rules& rules, float dt) {
    if (w.bodies.empty() || w.bodies.front().outcome != Outcome::Flying) {
        return;
    }
    BaseState& s = w.base;
    if (s.closed_s > 0.0f) {
        s.closed_s -= dt;
        if (s.closed_s <= 0.0f) {
            s.closed_s = 0.0f;
            say(w, EventKind::RunwayOpened);
        }
    }
    if (s.escort_in_s >= 0.0f) {
        s.escort_in_s -= dt;
        if (s.escort_in_s <= 0.0f) {
            s.escort_in_s = -1.0f;
            spawn_escort(w, rules);
            say(w, EventKind::EscortArrived);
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

bool land(World& w) noexcept {
    BaseState& s = w.base;
    if (s.escort_in_s >= 0.0f) {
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
