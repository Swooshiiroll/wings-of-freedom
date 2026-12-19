#include "core/targeting.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "core/flight.hpp"
#include "core/iso.hpp"
#include "core/units.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kPi = 3.14159265f;

// You, a P-12E heading north at 120 u/s, at (5000, 5000) and 200 u.
World you(const Rules& r) {
    World w;
    Body b = new_plane(r, PlaneId::P12E, 5000.0f, 5000.0f, 0.0f);
    b.z = 200.0f;
    b.speed_u_s = 120.0f;
    w.bodies.push_back(b);
    return w;
}

// An enemy at an offset from you (east, north, up), flying a heading at a speed. Returns its body.
int enemy(World& w, const Rules& r, float east, float north, float up, float heading,
          float speed = 100.0f) {
    Body b = new_plane(r, PlaneId::He51B, w.bodies[0].x + east, w.bodies[0].y + north, heading);
    b.z = w.bodies[0].z + up;
    b.speed_u_s = speed;
    const int body = static_cast<int>(w.bodies.size());
    w.pilots.push_back(new_pilot(body, Style::Turn, Skill{}, w.rng));
    w.bodies.push_back(b);
    return body;
}

// Fires one burst's first rounds at once and flies them, the enemy flying straight: any hit?
bool shot_hits(World w, const Rules& r, int target) {
    InputCommand fire;
    fire.guns = true;
    fire_weapons(w, 0, fire, r);
    REQUIRE_FALSE(w.rounds.empty());
    Body& t = w.bodies[static_cast<std::size_t>(target)];
    const float h = t.heading_deg * kPi / 180.0f;
    for (int i = 0; i < 2 * kTicksPerSecond && !w.rounds.empty(); ++i) {
        t.x += std::sin(h) * t.speed_u_s * kTickSeconds;
        t.y += std::cos(h) * t.speed_u_s * kTickSeconds;
        w.events.clear();
        move_projectiles(w, r);
        if (std::any_of(w.events.begin(), w.events.end(), [target](const Event& e) {
                return e.kind == EventKind::RoundHitPlane && e.who == target;
            })) {
            return true;
        }
    }
    return false;
}

// Points you where the gauge says.
void follow(World& w, const AimSolution& s) {
    w.bodies[0].heading_deg = wrap_heading(w.bodies[0].heading_deg + s.turn_deg);
    w.bodies[0].pitch_deg += s.pitch_deg;
}

} // namespace

TEST_CASE("The lock takes the closest enemy, keeps it, and T steps further out, going round") {
    const Rules r;
    World w = you(r);
    const int side = enemy(w, r, 600.0f, 600.0f, 0.0f, 0.0f);  // 45 degrees off, 849 u
    const int ahead = enemy(w, r, 100.0f, 900.0f, 0.0f, 0.0f); // 6 degrees off, 906 u
    const int behind = enemy(w, r, 0.0f, -300.0f, 0.0f, 0.0f); // 180, 300 u
    TargetLock lock;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == behind); // nothing locked: the closest, not the one on the nose (#396)
    w.bodies[static_cast<std::size_t>(side)].y = w.bodies[0].y; // now closer still: still locked
    w.bodies[static_cast<std::size_t>(side)].x = w.bodies[0].x + 200.0f;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == behind);
    w.bodies[static_cast<std::size_t>(side)].x = w.bodies[0].x + 600.0f; // back, 849 u
    w.bodies[static_cast<std::size_t>(side)].y = w.bodies[0].y + 600.0f;
    update_lock(lock, w, 0, true); // T: the next further out
    CHECK(lock.body == side);
    update_lock(lock, w, 0, true);
    CHECK(lock.body == ahead); // the farthest
    update_lock(lock, w, 0, true);
    CHECK(lock.body == behind); // round again to the closest
    update_lock(lock, w, 0, true);
    update_lock(lock, w, 0, true);
    REQUIRE(lock.body == ahead);
    w.bodies[static_cast<std::size_t>(ahead)].damage.going_down = true;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == behind); // the closest, 300 u back, not the one nearer the nose
    w.bodies[static_cast<std::size_t>(side)].outcome = Outcome::ShotDown;
    w.bodies[static_cast<std::size_t>(behind)].outcome = Outcome::ShotDown;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == -1);
    CHECK_FALSE(aim_at(w, r, 0, lock.body).locked);
}

TEST_CASE("Only enemy planes are locked, never your own") {
    const Rules r;
    World w = you(r);
    Body other = w.bodies[0]; // a second player's plane: no pilot
    other.y += 100.0f;
    w.bodies.push_back(other);
    TargetLock lock;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == -1);
}

TEST_CASE("The needles say which way to turn and whether to climb, and centre when lined up") {
    const Rules r;
    World w = you(r);
    const int right_high = enemy(w, r, 800.0f, 800.0f, 60.0f, 0.0f);
    AimSolution s = aim_at(w, r, 0, right_high);
    REQUIRE(s.locked);
    CHECK(s.turn_deg == doctest::Approx(45.0f).epsilon(0.05));
    CHECK(s.pitch_deg > 1.0f);
    CHECK(s.range_u == doctest::Approx(std::hypot(800.0f, 800.0f)));
    CHECK_FALSE(s.lead); // far out: pointing at the plane
    CHECK_FALSE(s.on_target);
    follow(w, s);
    s = aim_at(w, r, 0, right_high);
    CHECK(s.turn_deg == doctest::Approx(0.0f).epsilon(0.05));
    CHECK(s.pitch_deg == doctest::Approx(0.0f).epsilon(0.05));
    const int left_low = enemy(w, r, -900.0f, 100.0f, -80.0f, 0.0f);
    w.bodies[0].heading_deg = 0.0f;
    w.bodies[0].pitch_deg = 0.0f;
    s = aim_at(w, r, 0, left_low);
    CHECK(s.turn_deg < -60.0f);
    CHECK(s.pitch_deg < -1.0f);
}

TEST_CASE("In gun reach it shows where to shoot, ahead of a crossing plane, and that hits") {
    const Rules r;
    World w = you(r);
    const int crossing = enemy(w, r, 0.0f, 220.0f, 8.0f, 90.0f, 110.0f); // flying east
    AimSolution s = aim_at(w, r, 0, crossing);
    REQUIRE(s.lead);
    CHECK(s.turn_deg > 8.0f); // ahead of it, not at it
    CHECK_FALSE(s.on_target); // nose still straight
    CHECK_FALSE(shot_hits(w, r, crossing));
    follow(w, s);
    s = aim_at(w, r, 0, crossing);
    CHECK(s.on_target);
    CHECK(shot_hits(w, r, crossing));
}

TEST_CASE("The light agrees with the rounds as you swing across a target") {
    Rules r;
    for (const HeightRule rule : {HeightRule::Forgiving, HeightRule::Strict}) {
        r.height_rule = rule;
        World w = you(r);
        const int t = enemy(w, r, 0.0f, 200.0f, 5.0f, 40.0f, 90.0f);
        follow(w, aim_at(w, r, 0, t));
        const float heading = w.bodies[0].heading_deg;
        int agreed = 0;
        int tried = 0;
        for (float off = -8.0f; off <= 8.0f; off += 1.0f) {
            World turned = w;
            turned.bodies[0].heading_deg = wrap_heading(heading + off);
            const bool lit = aim_at(turned, r, 0, t).on_target;
            agreed += lit == shot_hits(turned, r, t) ? 1 : 0;
            ++tried;
        }
        CAPTURE(height_rule_name(rule));
        CHECK(agreed >= tried - 2); // only at the very edges may they differ
    }
}

TEST_CASE("Beyond its reach, or off to one side, the light stays out") {
    const Rules r;
    World w = you(r);
    const int far = enemy(w, r, 0.0f, 900.0f, 0.0f, 0.0f);
    AimSolution s = aim_at(w, r, 0, far);
    CHECK_FALSE(s.lead);
    CHECK_FALSE(s.on_target);
    const int close = enemy(w, r, 60.0f, 150.0f, 0.0f, 0.0f);
    CHECK_FALSE(aim_at(w, r, 0, close).on_target);
}

namespace {

// You, and an enemy 150 u dead ahead flying your way, with your nose on the aim point.
struct Lined {
    Rules r;
    World w = you(r);
    int t = enemy(w, r, 0.0f, 150.0f, 0.0f, 0.0f);
    AssistState state;

    Lined() { follow(w, aim_at(w, r, 0, t)); }
    // Leaves the aim point this far right of the nose and above it.
    void off(float turn, float pitch = 0.0f) {
        Body& b = me();
        b.heading_deg = 0.0f;
        b.pitch_deg = 0.0f;
        follow(w, aim_at(w, r, 0, t));
        b.heading_deg = wrap_heading(b.heading_deg - turn);
        b.pitch_deg -= pitch;
    }
    InputCommand ask(AutoTargeting mode, InputCommand in = {}) {
        return assist(state, w, r, 0, t, mode, in);
    }
    Body& me() { return w.bodies[0]; }
    Body& them() { return w.bodies[static_cast<std::size_t>(t)]; }
};

} // namespace

TEST_CASE("Auto-targeting does nothing when Off, unlocked or out of gun reach") {
    Lined l;
    InputCommand in;
    in.turn = 40;
    in.guns = true;
    l.off(5.0f);
    CHECK(l.ask(AutoTargeting::Off, in) == in);
    CHECK_FALSE(l.state.holding);
    CHECK(assist(l.state, l.w, l.r, 0, -1, AutoTargeting::Hard, in) == in);
    CHECK_FALSE(l.state.holding);
    l.them().y += 900.0f; // far out of reach
    l.off(5.0f);
    CHECK(l.ask(AutoTargeting::Hard, in) == in);
    CHECK_FALSE(l.state.holding);
}

TEST_CASE("It takes hold nearly lined up, and Slight lets go sooner than Hard") {
    for (const AutoTargeting mode : {AutoTargeting::Slight, AutoTargeting::Hard}) {
        const float release = mode == AutoTargeting::Hard ? 45.0f : 20.0f;
        CAPTURE(release);
        Lined l;
        for (const float side : {-1.0f, 1.0f}) {
            l.state = AssistState{};
            l.off(side * 16.0f); // not near enough to take hold
            static_cast<void>(l.ask(mode));
            CHECK_FALSE(l.state.holding);
            l.off(side * 14.0f);
            CHECK((l.ask(mode).turn > 0) == (side > 0.0f)); // toward the aim point
            CHECK(l.state.holding);
            l.off(side * (release - 1.0f)); // it keeps hold further out
            static_cast<void>(l.ask(mode));
            CHECK(l.state.holding);
            l.off(side * (release + 1.0f));
            CHECK(l.ask(mode) == InputCommand{});
            CHECK_FALSE(l.state.holding);
            l.off(side * 14.0f); // back in line: straight away
            static_cast<void>(l.ask(mode));
            CHECK(l.state.holding);
        }
        l.state = AssistState{};
        l.off(0.0f, 11.0f); // pitch takes hold within 10
        static_cast<void>(l.ask(mode));
        CHECK_FALSE(l.state.holding);
        l.off(0.0f, 9.0f);
        CHECK(l.ask(mode).pitch > 0);
        l.off(0.0f, release + 1.0f);
        static_cast<void>(l.ask(mode));
        CHECK_FALSE(l.state.holding);
    }
}

TEST_CASE("Slight adds a quarter of the stick, on top of your own; Hard uses all of it") {
    Lined l;
    l.off(14.0f, 9.0f);
    const InputCommand slight = l.ask(AutoTargeting::Slight);
    CHECK(slight.turn == 32);
    CHECK(slight.pitch == 32);
    CHECK(slight.throttle == 0);           // Slight never touches the throttle
    CHECK(slight.level == AutoLevel::Off); // the nose stays put between corrections
    const InputCommand hard = l.ask(AutoTargeting::Hard);
    CHECK(hard.turn == kAxisFull);
    CHECK(hard.pitch == kAxisFull);
    InputCommand in;
    in.turn = -kAxisFull; // you fight it
    CHECK(l.ask(AutoTargeting::Slight, in).turn == -95);
    in.turn = kAxisFull; // you help it: no more than full
    CHECK(l.ask(AutoTargeting::Slight, in).turn == kAxisFull);
}

TEST_CASE("Another enemy has to be lined up afresh") {
    Lined l;
    l.off(5.0f);
    static_cast<void>(l.ask(AutoTargeting::Hard));
    REQUIRE(l.state.holding);
    const int other = enemy(l.w, l.r, 60.0f, 140.0f, 0.0f, 0.0f); // about 25 degrees off
    static_cast<void>(assist(l.state, l.w, l.r, 0, other, AutoTargeting::Hard, {}));
    CHECK_FALSE(l.state.holding); // within Hard's release, but not near enough to take hold
}

TEST_CASE("Hard works the throttle to follow; not against one coming the other way") {
    Lined l;
    l.them().speed_u_s = l.me().speed_u_s;
    l.them().y = l.me().y + 260.0f; // further than it likes
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle > 0);
    l.them().y = l.me().y + 40.0f; // about to fly past
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle < 0);
    l.them().heading_deg = 180.0f;
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle == 0);
    CHECK(l.state.holding);
}

TEST_CASE("Auto-targeting's safety: the floor, the stall and the area's edge") {
    Lined l;
    const float floor_u = 1000.0f / kFeetPerU;
    // Below the floor with the aim point above it but under the nose: it won't push down.
    l.me().z = floor_u - 1.0f;
    l.them().z = floor_u + 1.0f;
    l.off(0.0f, -6.0f);
    CHECK(l.ask(AutoTargeting::Hard).pitch == 0);
    CHECK(l.state.holding);
    l.them().z = floor_u - 2.0f; // the aim point itself below the floor: it lets go
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard) == InputCommand{});
    CHECK_FALSE(l.state.holding);

    // Near the stall: no climbing and no throttling back; your auto-leveling stands.
    Lined s;
    s.me().speed_u_s = plane_of(s.r, s.me()).flight.stall_u_s * 1.1f;
    s.them().speed_u_s = 0.0f;
    s.them().y = s.me().y + 40.0f;
    s.off(0.0f, 8.0f);
    const InputCommand slow = s.ask(AutoTargeting::Hard);
    CHECK(s.state.holding);
    CHECK(slow.pitch == 0);
    CHECK(slow.throttle >= 0);
    CHECK(slow.level == AutoLevel::On);

    // Slow but short of the warning: still no climbing, and the nose stays where it put it.
    const FlightParams mine = plane_of(s.r, s.me()).flight;
    s.me().speed_u_s = mine.stall_u_s + mine.stall_warn_u_s + 0.2f;
    REQUIRE(s.me().speed_u_s < mine.stall_u_s * s.r.autotarget.stall_margin);
    const InputCommand easy = s.ask(AutoTargeting::Hard);
    CHECK(easy.pitch == 0);
    CHECK(easy.throttle >= 0);
    CHECK(easy.level == AutoLevel::Off);

    Lined e;
    e.off(3.0f);
    e.me().edge_countdown_s = 6.0f;
    CHECK(e.ask(AutoTargeting::Hard) == InputCommand{});
    CHECK_FALSE(e.state.holding);

    Lined d;
    d.off(3.0f);
    d.me().damage.going_down = true;
    static_cast<void>(d.ask(AutoTargeting::Hard));
    CHECK_FALSE(d.state.holding);
}

namespace {

struct Chase {
    int on_target = 0;
    int holding = 0;
    float range_u = 0.0f; // at the end
};

// Twelve seconds behind an enemy that turns gently and climbs a little, hands off the keys.
Chase chase(AutoTargeting mode) {
    Rules r;
    World w = you(r);
    const int t = enemy(w, r, 15.0f, 220.0f, 6.0f, 0.0f, 100.0f);
    AssistState state;
    Chase out;
    for (int i = 0; i < 12 * kTicksPerSecond; ++i) {
        Body& them = w.bodies[static_cast<std::size_t>(t)];
        them.heading_deg = wrap_heading(them.heading_deg + 8.0f * kTickSeconds);
        const float h = them.heading_deg * kPi / 180.0f;
        them.x += std::sin(h) * them.speed_u_s * kTickSeconds;
        them.y += std::cos(h) * them.speed_u_s * kTickSeconds;
        them.z += 1.0f * kTickSeconds;
        const InputCommand cmd = assist(state, w, r, 0, t, mode, {});
        const PlaneRules& mine = plane_of(r, w.bodies[0]);
        fly(w.bodies[0], cmd, mine.flight, mine.aero, kTickSeconds);
        const AimSolution s = aim_at(w, r, 0, t);
        out.on_target += s.on_target ? 1 : 0;
        out.holding += state.holding ? 1 : 0;
        out.range_u = s.range_u;
    }
    return out;
}

} // namespace

TEST_CASE("Hands off behind a turning enemy: Hard keeps it in the sights and keeps its distance") {
    const Chase off = chase(AutoTargeting::Off);
    const Chase slight = chase(AutoTargeting::Slight);
    const Chase hard = chase(AutoTargeting::Hard);
    const Rules r;
    const CalibreParams& gun = r.weapon.calibres[0];
    MESSAGE("on target ticks of 720: off ", off.on_target, ", slight ", slight.on_target, ", hard ",
            hard.on_target);
    MESSAGE("holding ticks: slight ", slight.holding, ", hard ", hard.holding);
    MESSAGE("end range: off ", off.range_u, ", slight ", slight.range_u, ", hard ", hard.range_u,
            "; gun reach ", (gun.speed_u_s + 100.0f) * gun.life_s);
    CHECK(off.on_target < 120);
    CHECK(slight.on_target > off.on_target);
    CHECK(hard.on_target > 600);
    CHECK(hard.holding > 700);
    const float hold = (gun.speed_u_s + 100.0f) * gun.life_s * r.autotarget.hold_range_share;
    CHECK(hard.range_u == doctest::Approx(hold).epsilon(0.25));
}

TEST_CASE("A plane shot down is out of the fight while it is still falling") {
    const Rules r;
    Body b = new_plane(r, PlaneId::He51B, 0.0f, 0.0f, 0.0f);
    b.z = 300.0f;
    CHECK(in_the_fight(b));
    apply_hit(b, Part::LeftWing, 1000.0f, plane_of(r, b).damage);
    CHECK(b.outcome == Outcome::Flying); // still in the air
    CHECK(b.damage.going_down);
    CHECK_FALSE(in_the_fight(b));
}

TEST_CASE("Hard takes hold while you steer onto the target; steering away takes the plane back") {
    Lined l;
    const int ticks = static_cast<int>(std::lround(l.r.autotarget.takeover_s * kTicksPerSecond));
    InputCommand right;
    right.turn = kAxisFull;
    InputCommand left;
    left.turn = -kAxisFull;
    // The target is off to the right and you're turning toward it: it takes hold and stays.
    for (int i = 0; i < 3 * ticks; ++i) {
        l.off(10.0f);
        static_cast<void>(l.ask(AutoTargeting::Hard, right));
        CHECK(l.state.holding);
    }
    // Carried past it with that key still held: a moment's grace, then the plane is yours.
    for (int i = 0; i < ticks / 2; ++i) {
        l.off(-10.0f);
        static_cast<void>(l.ask(AutoTargeting::Hard, right));
        CHECK(l.state.holding);
    }
    l.off(10.0f);
    static_cast<void>(l.ask(AutoTargeting::Hard)); // let go of the key: still holding
    CHECK(l.state.holding);
    // A key pressed away from it takes the plane at once, exactly as you ask.
    l.off(10.0f);
    CHECK(l.ask(AutoTargeting::Hard, left) == left);
    CHECK_FALSE(l.state.holding);
    l.off(10.0f);
    CHECK(l.ask(AutoTargeting::Hard, left) == left);
    // It stays off while you steer, any way, and a moment after; then takes hold again.
    l.off(10.0f);
    CHECK(l.ask(AutoTargeting::Hard, right) == right);
    const int wait = static_cast<int>(std::lround(l.r.autotarget.resume_s * kTicksPerSecond));
    for (int i = 0; i < wait - 1; ++i) {
        l.off(10.0f);
        static_cast<void>(l.ask(AutoTargeting::Hard));
    }
    CHECK_FALSE(l.state.holding);
    for (int i = 0; i < 3; ++i) {
        l.off(10.0f);
        static_cast<void>(l.ask(AutoTargeting::Hard));
    }
    CHECK(l.state.holding);
}

TEST_CASE("Lined up dead ahead, a held key still takes the plane back; Slight never does") {
    InputCommand climb;
    climb.pitch = kAxisFull;
    for (const AutoTargeting mode : {AutoTargeting::Hard, AutoTargeting::Slight}) {
        Lined l;
        for (int i = 0; i < kTicksPerSecond; ++i) {
            l.off(0.0f);
            static_cast<void>(l.ask(mode, climb));
        }
        CHECK(l.state.holding == (mode == AutoTargeting::Slight));
    }
}

TEST_CASE("Your throttle keys take the throttle from Hard, and its aim stays") {
    Lined l;
    l.them().speed_u_s = l.me().speed_u_s;
    l.them().y = l.me().y + 260.0f; // further than it likes: it would open up
    l.off(5.0f);
    InputCommand slower;
    slower.throttle = -kAxisFull;
    const InputCommand out = l.ask(AutoTargeting::Hard, slower);
    CHECK(out.throttle == -kAxisFull);
    CHECK(out.turn > 0);
    CHECK(l.state.holding);
}

TEST_CASE("Shoot down the locked enemy and the closest one takes the lock") {
    const Rules r;
    World w = you(r);
    const int target = enemy(w, r, 0.0f, 400.0f, 0.0f, 0.0f);
    const int far_ahead = enemy(w, r, 30.0f, 1500.0f, 0.0f, 0.0f); // almost on the nose
    const int close_wide = enemy(w, r, 500.0f, 0.0f, 0.0f, 0.0f);  // 90 degrees off, nearer
    TargetLock lock;
    update_lock(lock, w, 0, false);
    REQUIRE(lock.body == target);
    apply_hit(w.bodies[static_cast<std::size_t>(target)], Part::LeftWing, 1000.0f,
              plane_of(r, w.bodies[static_cast<std::size_t>(target)]).damage);
    update_lock(lock, w, 0, false);
    CHECK(lock.body == close_wide);
    // With nothing locked before, the closest too (#396); held, T takes the one on the nose.
    TargetLock fresh;
    update_lock(fresh, w, 0, false);
    CHECK(fresh.body == close_wide);
    update_lock(fresh, w, 0, false, true);
    CHECK(fresh.body == far_ahead);
}

TEST_CASE("Steering onto a turning enemy as a pilot would, Hard takes hold and keeps it") {
    const Rules r;
    for (const int react : {1, 9, 18}) { // looking again every tick, 0.15 s, 0.3 s
        World w = you(r);
        const int t = enemy(w, r, 60.0f, 220.0f, 5.0f, 20.0f, 100.0f);
        AssistState state;
        int holding = 0;
        InputCommand held;
        for (int tick = 0; tick < 12 * kTicksPerSecond; ++tick) {
            const AimSolution aim = aim_at(w, r, 0, t);
            if (tick % react == 0) {
                held = InputCommand{};
                if (std::abs(aim.turn_deg) > 4.0f) {
                    held.turn = static_cast<std::int8_t>(aim.turn_deg > 0.0f ? 127 : -127);
                }
                if (std::abs(aim.pitch_deg) > 4.0f) {
                    held.pitch = static_cast<std::int8_t>(aim.pitch_deg > 0.0f ? 127 : -127);
                }
            }
            const InputCommand out = assist(state, w, r, 0, t, AutoTargeting::Hard, held);
            holding += state.holding ? 1 : 0;
            Body& me = w.bodies[0];
            Body& them = w.bodies[static_cast<std::size_t>(t)];
            const PlaneRules& mine = r.planes[static_cast<std::size_t>(me.type)];
            const PlaneRules& theirs = r.planes[static_cast<std::size_t>(them.type)];
            fly(me, out, mine.flight, mine.aero, kTickSeconds);
            InputCommand circle;
            circle.turn = 70;
            fly(them, circle, theirs.flight, theirs.aero, kTickSeconds);
        }
        CAPTURE(react);
        MESSAGE("holding ", holding, " of ", 12 * kTicksPerSecond);
        CHECK(holding > 9 * kTicksPerSecond);
    }
}

TEST_CASE("Held, the target button jumps to the enemy nearest the nose, not the closest (#396)") {
    const Rules r;
    World w = you(r);
    const int ahead = enemy(w, r, 0.0f, 600.0f, 0.0f, 0.0f);
    const int behind = enemy(w, r, 0.0f, -200.0f, 0.0f, 0.0f);
    const int wide = enemy(w, r, 400.0f, 400.0f, 0.0f, 0.0f); // 45 degrees off, 566 u
    TargetLock lock;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == behind); // the closest
    update_lock(lock, w, 0, false, true);
    CHECK(lock.body == ahead);
    update_lock(lock, w, 0, false, true); // held again: it stays
    CHECK(lock.body == ahead);
    update_lock(lock, w, 0, true); // a tap goes on by distance: from the farthest, round
    CHECK(lock.body == behind);
    update_lock(lock, w, 0, true);
    CHECK(lock.body == wide);
}
