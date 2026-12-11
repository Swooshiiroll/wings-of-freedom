#include "core/flight.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/iso.hpp"

namespace wof {
namespace {

constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;

// Moves `value` toward `target` by at most `step`.
[[nodiscard]] float approach(float value, float target, float step) noexcept {
    return value < target ? std::min(value + step, target) : std::max(value - step, target);
}

// Into -180..180.
[[nodiscard]] float half_turn(float deg) noexcept {
    return wrap_heading(deg + 180.0f) - 180.0f;
}

// Going down, the controls do nothing. Every fall is an arc: the plane keeps the speed and
// direction it had, and gravity bends its path down, less whatever lift it has left; each cause
// turns it its own way. The path (course, speed and dive) is flown apart from the attitude, so a
// tumbling plane still travels sensibly.
void fall(Body& b, const FlightParams& p, const Aero& a, float dt, const FallParams& f) noexcept {
    Damage& m = b.damage;
    b.stalled = false;
    m.fall_s += dt;
    const float wind = std::min(1.0f, m.fall_s / std::max(0.01f, f.spin_up_s));
    const float turned = m.spin * wind * dt; // seconds of full rotation this tick, either way

    float lift = f.engine_lift;
    float roll_deg_s = 0.0f;
    switch (m.fall) {
    case Fall::None:
    case Fall::Engine:
        break;
    case Fall::Pilot:
        lift = f.pilot_lift;
        roll_deg_s = f.pilot_roll_deg_s;
        break;
    case Fall::Wing:
        // Toward the lost wing: that side drops (bank is right wing down) and the path follows.
        lift = f.wing_lift;
        roll_deg_s = f.wing_roll_deg_s;
        m.course_deg = wrap_heading(m.course_deg + f.wing_turn_deg_s * turned);
        break;
    case Fall::Tail:
        lift = f.tail_lift;
        roll_deg_s = f.tail_roll_deg_s;
        break;
    }

    const float accel = -drag(a, p, b.speed_u_s) - p.gravity * std::sin(m.dive_deg * kDegToRad);
    b.speed_u_s = std::clamp(b.speed_u_s + accel * dt, 0.0f, p.dive_limit_u_s);
    // The slower it is, the sooner gravity bends the path.
    const float bend_deg_s = (1.0f - lift) * p.gravity * std::cos(m.dive_deg * kDegToRad) /
                             std::max({1.0f, p.stall_u_s, b.speed_u_s}) / kDegToRad;
    m.dive_deg = approach(m.dive_deg, f.steepest_deg, bend_deg_s * dt);

    if (m.fall == Fall::Tail) {
        // No elevator or rudder: it flips end over end, nose going under first, and swings round
        // one way; the ailerons still let it roll.
        b.pitch_deg = half_turn(b.pitch_deg - f.tail_flip_deg_s * wind * dt);
        b.heading_deg = wrap_heading(b.heading_deg + f.tail_yaw_deg_s * turned);
        b.bank_deg = half_turn(b.bank_deg + roll_deg_s * turned);
        m.nose_deg = b.pitch_deg;
    } else {
        b.heading_deg = m.course_deg;
        b.pitch_deg = m.dive_deg;
        // A dead engine's goes over wings level.
        b.bank_deg = m.fall == Fall::Engine
                         ? approach(half_turn(b.bank_deg), 0.0f, p.bank_rate_deg_s * dt)
                         : half_turn(b.bank_deg + roll_deg_s * turned);
        m.nose_deg = approach(m.nose_deg, seen_pitch_deg(m.dive_deg, p.height_share),
                              f.nose_rate_deg_s * dt);
    }

    const float dive = m.dive_deg * kDegToRad;
    const float course = m.course_deg * kDegToRad;
    const float across = b.speed_u_s * std::cos(dive) * dt;
    b.x += std::sin(course) * across;
    b.y += std::cos(course) * across;
    b.z = std::min(b.z + b.speed_u_s * std::sin(dive) * p.height_share * dt, p.ceiling_u);
}

} // namespace

float seen_pitch_deg(float path_deg, float height_share) noexcept {
    const float seen =
        std::tan(path_deg * kDegToRad) * height_share * kHeightPxPerU / kModelHeightPxPerU;
    return std::atan(seen) / kDegToRad;
}

Aero aero_of(const FlightParams& p) noexcept {
    Aero a;
    // At the best glide speed the two drags are equal, and drag / g is the glide path's sine.
    const float sin_glide = 1.0f / std::sqrt(1.0f + p.glide_ratio * p.glide_ratio);
    const float v2 = p.best_glide_u_s * p.best_glide_u_s;
    a.k1 = p.gravity * sin_glide / (2.0f * v2);
    a.k2 = a.k1 * v2 * v2;
    a.full_below = std::max(1.0f, p.full_thrust_below_u_s);
    const float top = std::max(1.0f, p.max_level_u_s);
    a.power = drag(a, p, top) * std::max(top, a.full_below);
    return a;
}

float drag(const Aero& a, const FlightParams& p, float v) noexcept {
    const float lift_v = std::max(v, std::max(1.0f, p.stall_u_s));
    // Never so strong that a stalled, nose-down plane can't pick up speed: 80% of what gravity
    // gives along that nose. Without this, a plane with no power could hang at a standstill.
    const float nose = std::max(15.0f, std::abs(p.stall_nose_deg)) * kDegToRad;
    const float induced = std::min(a.k2 / (lift_v * lift_v), 0.8f * p.gravity * std::sin(nose));
    return a.k1 * v * v + induced;
}

float glide_drag(const Aero& a, const FlightParams& p, float v) noexcept {
    const float resist = p.glide_drag * drag(a, p, v);
    if (v >= p.best_glide_u_s) {
        return resist;
    }
    const float most =
        p.gravity / std::sqrt(1.0f + p.engine_off_slow_glide * p.engine_off_slow_glide);
    return std::min(resist, most);
}

float stall_speed_at(const FlightParams& p, float bank_deg) noexcept {
    // A level turn at this bank loads the wings 1 / cos(bank): the stall speed rises by the
    // square root of that. No turn here is steeper than a tight one's bank. Fitted flaps lower it
    // at any speed.
    const float most = std::clamp(p.tight_bank_deg, 0.0f, 75.0f);
    const float bank = std::min(std::abs(bank_deg), most) * kDegToRad;
    return p.stall_u_s * std::min(1.0f, p.flap_stall_share) / std::sqrt(std::cos(bank));
}

float stall_speed(const Body& b, const FlightParams& p) noexcept {
    return stall_speed_at(p, b.bank_deg);
}

bool stall_warning(const Body& b, const FlightParams& p) noexcept {
    return b.outcome == Outcome::Flying && !b.damage.going_down && !b.stalled &&
           b.speed_u_s < stall_speed(b, p) + p.stall_warn_u_s;
}

float sink_pitch_deg(const Aero& a, const FlightParams& p, const Body& b) noexcept {
    const float hold = stall_speed(b, p) + p.stall_margin_u_s;
    // The angle at which thrust, drag and gravity balance at the speed to hold.
    const float push = b.engine_on ? thrust(a, hold, b.throttle) : 0.0f;
    const float resist = b.engine_on ? drag(a, p, hold) : glide_drag(a, p, hold);
    const float sine = std::clamp((push - resist) / std::max(1.0f, p.gravity), -1.0f, 1.0f);
    const float steady = std::asin(sine) / kDegToRad;
    const float over = (b.speed_u_s - hold) / std::max(1.0f, hold); // negative when short of it
    return std::clamp(steady + p.sink_hold_deg * over, -p.sink_max_deg, 0.0f);
}

float turn_lean(float bank_deg, const FlightParams& p) noexcept {
    const float bank = std::abs(bank_deg);
    const float full = std::max(1.0f, p.bank_deg);
    float share = std::min(bank, full) / full;
    const float more = p.tight_bank_deg - full;
    if (bank > full && more > 0.0f) {
        share += (p.tight_turn - 1.0f) * std::min(1.0f, (bank - full) / more);
    }
    return std::copysign(share, bank_deg);
}

float thrust(const Aero& a, float v, float throttle) noexcept {
    return throttle * a.power / std::max(v, a.full_below);
}

float turn_rate(const FlightParams& p, float v) noexcept {
    const float best = std::max(1.0f, p.best_turn_u_s);
    const float share = v <= best ? v / best : best / v;
    return p.turn_rate_deg_s * std::max(0.0f, share);
}

float ceiling_fade(float z, const FlightParams& p) noexcept {
    const float from = p.climb_fade_from * p.ceiling_u;
    if (z <= from) {
        return 1.0f;
    }
    const float band = p.ceiling_u - from;
    return band > 0.0f ? std::clamp((p.ceiling_u - z) / band, 0.0f, 1.0f) : 0.0f;
}

Body start_body(const FlightParams& p, float x, float y, float heading_deg) noexcept {
    Body b;
    b.x = x;
    b.y = y;
    b.z = std::clamp(p.start_height_u, 0.0f, p.ceiling_u);
    b.heading_deg = wrap_heading(heading_deg);
    b.speed_u_s = p.start_speed_u_s;
    b.throttle = std::clamp(p.start_throttle, 0.0f, 1.0f);
    return b;
}

void fly(Body& b, const InputCommand& in, const FlightParams& p, const Aero& a, float dt,
         const Handling& h) noexcept {
    const bool falling = b.damage.going_down;
    const InputCommand cmd = falling ? InputCommand{} : in;

    // Throttle, then fuel: burn follows the throttle, down to idle_burn at idle, plus any leak.
    b.throttle = std::clamp(b.throttle + axis(cmd.throttle) * p.throttle_per_s * dt, 0.0f, 1.0f);
    b.fuel = std::max(0.0f, b.fuel - h.leak_per_s * dt);
    if (b.engine_on) {
        const float burn =
            (p.idle_burn + (1.0f - p.idle_burn) * b.throttle) * dt / std::max(1.0f, p.tank_s);
        b.fuel = std::max(0.0f, b.fuel - burn);
    }
    if (b.fuel <= 0.0f) {
        b.engine_on = false; // the plane glides from here
    }
    note_engine_stop(b);

    if (falling) {
        b.sinking = false;
        fall(b, p, a, dt, h.fall);
        return;
    }

    // Stall: below the stall speed (higher in a turn) until back above it by the margin. The
    // nose drops on its own and the controls go soft.
    const float stalls_at = stall_speed(b, p);
    if (!b.stalled && b.speed_u_s < stalls_at) {
        b.stalled = true;
        b.stall_s = 0.0f;
    } else if (b.stalled && b.speed_u_s > stalls_at + p.stall_margin_u_s) {
        b.stalled = false;
        b.stall_s = 0.0f;
    }
    if (b.stalled) {
        b.stall_s += dt;
    }
    const float control = b.stalled ? p.stall_control : 1.0f;

    // Dive brakes (design/flight.md): on a plane that had them, Maneuver held with the nose
    // dive_brake_pitch_deg or more down locks the dive angle and holds the plane's dive speed. It
    // still banks and turns; letting go gives the nose back. Above that angle Space is Maneuver.
    const bool braking = p.dive_brake_u_s > 0.0f && cmd.tight && !b.stalled &&
                         b.pitch_deg <= -p.dive_brake_pitch_deg;

    // Pitch: Up/Down move it; the pad's stick puts it at the angle the stick is held at. Let go,
    // and by the player's auto-leveling it eases to where it rests: level, or when slow the
    // nose-down angle that keeps off the stall. Assisted does that near level or near that angle,
    // and takes hold of a nose left higher once you're slow. Assist + Glide also takes it from any
    // angle when you're slow or the engine's stopped, and holds on until the nose is home. Off
    // leaves the nose where you put it. A stall pulls the nose down.
    const float rest_deg = sink_pitch_deg(a, p, b);
    const bool near_rest = std::abs(b.pitch_deg) <= p.assist_zone_deg ||
                           std::abs(b.pitch_deg - rest_deg) <= p.assist_zone_deg;
    const bool left_high = rest_deg < 0.0f && b.pitch_deg > rest_deg;
    const float pitch_in = axis(cmd.pitch) * control;
    const bool glides = cmd.level == AutoLevel::AssistGlide;
    if (!glides || b.stalled || pitch_in != 0.0f) {
        b.nose_taken = false;
    } else if (rest_deg < 0.0f || !b.engine_on) {
        b.nose_taken = true;
    }
    const bool assisted = cmd.level == AutoLevel::Assisted || glides;
    // Joystick Relative (#325) flies as On: a centred stick levels, or flies the glide.
    const bool always = cmd.level == AutoLevel::On || cmd.level == AutoLevel::Joystick;
    const bool levels = always || (assisted && (near_rest || left_high)) || b.nose_taken;
    const float pitch_step = p.pitch_rate_deg_s * dt;
    if (braking) {
        // The dive angle is locked: neither the stick nor the leveling moves the nose.
    } else if (pitch_in != 0.0f && cmd.pitch_follows) {
        // The pad's stick: the nose goes to the angle the stick is held at, full stick the pitch
        // limit, at the pitch rate (slower in a stall, as the keys are).
        b.pitch_deg =
            approach(b.pitch_deg, axis(cmd.pitch) * p.pitch_limit_deg, pitch_step * control);
    } else if (pitch_in != 0.0f) {
        b.pitch_deg += pitch_in * pitch_step;
    } else if (!b.stalled && levels) {
        b.pitch_deg = approach(b.pitch_deg, rest_deg, pitch_step);
        if (std::abs(b.pitch_deg - rest_deg) <= p.assist_zone_deg) {
            b.nose_taken = false; // home: Assisted's own reach holds it from here
        }
    }
    if (b.stalled && b.pitch_deg > p.stall_nose_deg) {
        const float eased =
            p.stall_ease_s > 0.0f ? std::min(1.0f, b.stall_s / p.stall_ease_s) : 1.0f;
        b.pitch_deg =
            std::max(p.stall_nose_deg, b.pitch_deg - p.stall_nose_rate_deg_s * eased * dt);
    }
    if (b.z >= p.ceiling_u && b.pitch_deg > 0.0f) {
        b.pitch_deg = approach(b.pitch_deg, 0.0f, pitch_step); // nothing to climb into
    }
    b.pitch_deg = std::clamp(b.pitch_deg, -p.pitch_limit_deg, p.pitch_limit_deg);

    // Turning: the stick rolls the plane, and it turns as far as it's banked (slower with a
    // damaged wing), so reversing a turn passes through level first. Held tight, it banks harder
    // and turns sharper, and the wing's drag bleeds speed off; a stalled wing can't do it.
    const float turn_in = axis(cmd.turn) * control;
    // With the dive brakes out, Space is the brakes, not a tight turn: it turns as usual.
    const bool tight = cmd.tight && cmd.turn != 0 && !b.stalled && !braking;
    const float bank = tight ? p.tight_bank_deg : p.bank_deg;
    // Held, Maneuver rolls faster too, turning or levelling out.
    const float roll =
        p.bank_rate_deg_s * (cmd.tight && !b.stalled && !braking ? p.maneuver_roll : 1.0f);
    b.bank_deg = approach(b.bank_deg, axis(cmd.turn) * bank, roll * dt);
    b.heading_deg = wrap_heading(b.heading_deg + turn_lean(b.bank_deg, p) * control *
                                                     turn_rate(p, b.speed_u_s) * h.turn_share * dt);

    // Speed along the flight path: thrust, drag, and gravity along the climb or dive.
    const float pitch = b.pitch_deg * kDegToRad;
    const float push = b.engine_on ? thrust(a, b.speed_u_s, b.throttle) : 0.0f;
    const float bleed = tight ? p.tight_drag * std::abs(turn_in) * b.speed_u_s : 0.0f;
    // A stopped engine's plane is given less drag, so it glides.
    const float resist = b.engine_on ? drag(a, p, b.speed_u_s) : glide_drag(a, p, b.speed_u_s);
    const float accel = push - resist - p.gravity * std::sin(pitch) - bleed;
    float speed = std::clamp(b.speed_u_s + accel * dt, 0.0f, p.dive_limit_u_s);
    if (braking && speed > p.dive_brake_u_s) {
        // The brakes hold the dive speed, shedding any speed above it at dive_brake_decel.
        speed = std::max(p.dive_brake_u_s, std::min(speed, b.speed_u_s - p.dive_brake_decel * dt));
    }
    b.speed_u_s = speed;

    // The climb rate is where the nose points, except in a stall: then it falls, at a share of
    // gravity's pull, wherever the nose is, as far as a stalled plane's with its nose
    // stall_nose_deg down; and flying again, it eases back.
    const float pointed = b.speed_u_s * std::sin(pitch);
    float climb = pointed;
    if (b.stalled) {
        const float floor = -p.stall_u_s * std::sin(std::abs(p.stall_nose_deg) * kDegToRad);
        const float from = b.sinking ? b.climb_u_s : pointed;
        climb = std::min(pointed, std::max(floor, from - p.stall_fall_share * p.gravity * dt));
    } else if (b.sinking) {
        climb = approach(b.climb_u_s, pointed, p.gravity * dt);
    }
    b.sinking = b.stalled || (b.sinking && climb != pointed);
    b.climb_u_s = b.sinking ? climb : 0.0f;

    // Position: along the heading at v·cos(pitch), up or down at the climb rate times the height
    // share (design/planes.md, Height). Speeds and energy are as they are; only height is slower.
    // Near its ceiling a climb gains less and less height, though it costs the speed it did.
    const float heading = b.heading_deg * kDegToRad;
    const float across = b.speed_u_s * std::cos(pitch) * dt;
    b.x += std::sin(heading) * across;
    b.y += std::cos(heading) * across;
    const float rise = climb * p.height_share * (climb > 0.0f ? ceiling_fade(b.z, p) : 1.0f);
    b.z = std::min(b.z + rise * dt, p.ceiling_u);
}

} // namespace wof
