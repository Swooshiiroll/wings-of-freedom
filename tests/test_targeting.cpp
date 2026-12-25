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

TEST_CASE(
    "Hard works the throttle to follow, and is ready to turn after one coming the other way") {
    Lined l;
    l.them().speed_u_s = l.me().speed_u_s;
    l.them().y = l.me().y + 260.0f; // further than it likes
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle > 0);
    l.them().y = l.me().y + 40.0f; // about to fly past
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle < 0);
    // Coming the other way there's no range to hold: it goes for your best turning speed.
    l.them().heading_deg = 180.0f;
    const float best = plane_of(l.r, l.me()).flight.best_turn_u_s;
    l.me().throttle = 0.5f;
    l.me().speed_u_s = best - 20.0f;
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle > 0);
    CHECK(l.state.holding);
    l.me().speed_u_s = best + 20.0f;
    l.off(0.0f);
    CHECK(l.ask(AutoTargeting::Hard).throttle < 0);
}

TEST_CASE("An enemy turning across your nose isn't taken for a stopped one: Hard keeps its speed "
          "up (#468)") {
    Lined l;
    const float best = plane_of(l.r, l.me()).flight.best_turn_u_s;
    l.me().throttle = 0.4f;
    l.me().speed_u_s = best - 15.0f; // slow for turning
    l.them().speed_u_s = l.me().speed_u_s;
    for (const float apart : {50.0f, 85.0f}) {
        l.them().heading_deg = apart; // hardly any of its speed is along your way
        l.off(0.0f);
        CAPTURE(apart);
        CHECK(l.ask(AutoTargeting::Hard).throttle > 0);
        CHECK(l.state.holding);
    }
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
    CHECK(slow.throttle == kAxisFull); // all the power there is (#468)
    CHECK(slow.level == AutoLevel::On);

    // Slow but short of the warning: still no climbing, and the nose stays where it put it.
    const FlightParams mine = plane_of(s.r, s.me()).flight;
    s.me().speed_u_s = mine.stall_u_s + mine.stall_warn_u_s + 0.2f;
    REQUIRE(s.me().speed_u_s < mine.stall_u_s * s.r.autotarget.stall_margin);
    const InputCommand easy = s.ask(AutoTargeting::Hard);
    CHECK(easy.pitch == 0);
    CHECK(easy.throttle == kAxisFull);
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
    // It stays off while you steer away, and a moment after; then takes hold again, though you're
    // steering back onto the target (#468: any key at all used to keep it off).
    const int wait = static_cast<int>(std::lround(l.r.autotarget.resume_s * kTicksPerSecond));
    for (int i = 0; i < 2 * wait; ++i) {
        l.off(10.0f);
        CHECK(l.ask(AutoTargeting::Hard, left) == left);
    }
    for (int i = 0; i < wait - 1; ++i) {
        l.off(10.0f);
        CHECK(l.ask(AutoTargeting::Hard, right) == right);
    }
    CHECK_FALSE(l.state.holding);
    for (int i = 0; i < 3; ++i) {
        l.off(10.0f);
        static_cast<void>(l.ask(AutoTargeting::Hard, right));
    }
    CHECK(l.state.holding);
}

namespace {

// One tick of a chase: `cmd` flies you, and the enemy circles right on a stick of `stick`.
void chase_tick(World& w, const Rules& r, int t, const InputCommand& cmd, std::int8_t stick) {
    InputCommand circle;
    circle.turn = stick;
    Body& them = w.bodies[static_cast<std::size_t>(t)];
    const PlaneRules mine = plane_of(r, w.bodies[0]);
    const PlaneRules theirs = plane_of(r, them);
    fly(w.bodies[0], cmd, mine.flight, mine.aero, kTickSeconds);
    fly(them, circle, theirs.flight, theirs.aero, kTickSeconds);
}

} // namespace

TEST_CASE("The gauge leads a turning plane round its turn; the enemies' and the bots' aim doesn't "
          "(#468)") {
    const Rules r;
    World w = you(r);
    const int t = enemy(w, r, 0.0f, 170.0f, 0.0f, 0.0f, 110.0f);
    w.bodies[static_cast<std::size_t>(t)].bank_deg = 30.0f; // a full turn to the right
    const Body them = w.bodies[static_cast<std::size_t>(t)];
    REQUIRE(turning_deg_s(r, them) > 30.0f);
    const Lead straight = lead_on(r, w.bodies[0], them);
    const Lead round = lead_on(r, w.bodies[0], them, LeadBy::Turn);
    // Flown on, it's where the second says: the first is well off.
    Body on = them;
    InputCommand right;
    right.turn = kAxisFull;
    const PlaneRules& theirs = plane_of(r, on);
    for (int i = 0; i < static_cast<int>(std::lround(round.flight_s * kTicksPerSecond)); ++i) {
        fly(on, right, theirs.flight, theirs.aero, kTickSeconds);
    }
    CHECK(std::hypot(on.x - round.x, on.y - round.y) < 3.0f);
    CHECK(std::hypot(on.x - straight.x, on.y - straight.y) > 6.0f);
    // Yours goes round; a bot's (its own height rule) and an enemy's (aim_on) go straight.
    const float yours = aim_at(w, r, 0, t).turn_deg;
    CHECK(yours == aim_on(r, w.bodies[0], them, r.height_rule, LeadBy::Turn).turn_deg);
    const float bots = aim_at(w, r, 0, t, r.height_rule).turn_deg;
    CHECK(bots == aim_on(r, w.bodies[0], them, r.height_rule).turn_deg);
    CHECK(std::abs(yours - bots) > 1.0f);
    // Flying straight, both are the same.
    w.bodies[static_cast<std::size_t>(t)].bank_deg = 0.0f;
    CHECK(aim_at(w, r, 0, t).turn_deg == aim_at(w, r, 0, t, r.height_rule).turn_deg);
}

TEST_CASE("Behind a hard-turning enemy Hard stays on the aim point, up to speed, whatever you hold "
          "(#468)") {
    const Rules r;
    InputCommand right; // the way you're both turning
    right.turn = kAxisFull;
    InputCommand tight = right; // and with Maneuver
    tight.tight = true;
    for (const InputCommand& held : {InputCommand{}, right, tight}) {
        World w = you(r);
        w.bodies[0].throttle = 1.0f;
        const int t = enemy(w, r, 10.0f, 120.0f, 0.0f, 10.0f, 110.0f);
        AssistState state;
        int holding = 0;
        int stalled = 0;
        int on = 0;
        float off = 0.0f;
        const int ticks = 15 * kTicksPerSecond;
        for (int i = 0; i < ticks; ++i) {
            const InputCommand cmd = assist(state, w, r, 0, t, AutoTargeting::Hard, held);
            chase_tick(w, r, t, cmd, 100);
            const AimSolution aim = aim_at(w, r, 0, t);
            holding += state.holding ? 1 : 0;
            stalled += w.bodies[0].stalled ? 1 : 0;
            on += aim.on_target ? 1 : 0;
            off += i >= kTicksPerSecond ? std::abs(aim.turn_deg) : 0.0f; // once it's settled
        }
        CAPTURE(static_cast<int>(held.turn));
        CAPTURE(held.tight);
        MESSAGE("of ", ticks, ": holding ", holding, ", on target ", on, ", stalled ", stalled,
                "; off by ", off / static_cast<float>(ticks - kTicksPerSecond), " deg");
        CHECK(holding > ticks * 95 / 100);
        CHECK(on > ticks * 80 / 100);
        CHECK(stalled == 0);
        CHECK(off / static_cast<float>(ticks - kTicksPerSecond) < 3.0f);
    }
}

TEST_CASE(
    "Hard turns along with a moving aim point; going only by how far off it is, it trails (#468)") {
    const auto trails = [](float share) {
        Rules r;
        r.autotarget.follow_share = share;
        World w = you(r);
        w.bodies[0].throttle = 1.0f;
        const int t = enemy(w, r, 10.0f, 120.0f, 0.0f, 10.0f, 110.0f);
        AssistState state;
        float off = 0.0f;
        for (int i = 0; i < 6 * kTicksPerSecond; ++i) {
            chase_tick(w, r, t, assist(state, w, r, 0, t, AutoTargeting::Hard, {}), 60);
            off += i >= kTicksPerSecond ? std::abs(aim_at(w, r, 0, t).turn_deg) : 0.0f;
        }
        return off / static_cast<float>(5 * kTicksPerSecond);
    };
    const float with = trails(1.0f);
    const float without = trails(0.0f);
    MESSAGE("off by ", with, " deg; without following, ", without);
    CHECK(with < 1.0f);
    CHECK(without > 3.0f * with);
}

TEST_CASE("Turning after an enemy, a key against the turn still takes the plane from Hard at once "
          "(#468)") {
    const Rules r;
    World w = you(r);
    const int t = enemy(w, r, 10.0f, 120.0f, 0.0f, 10.0f, 110.0f);
    AssistState state;
    InputCommand right;
    right.turn = kAxisFull;
    for (int i = 0; i < 2 * kTicksPerSecond; ++i) {
        chase_tick(w, r, t, assist(state, w, r, 0, t, AutoTargeting::Hard, right), 100);
    }
    REQUIRE(state.holding);
    InputCommand left;
    left.turn = -kAxisFull;
    const InputCommand out = assist(state, w, r, 0, t, AutoTargeting::Hard, left);
    CHECK_FALSE(state.holding);
    CHECK(out.turn == left.turn);
}

TEST_CASE("A key that goes with the chase adds nothing; Maneuver with it turns Hard's turn tight "
          "(#468)") {
    // Both turning right, settled on the aim point.
    const Rules r;
    World w = you(r);
    w.bodies[0].throttle = 1.0f;
    const int t = enemy(w, r, 10.0f, 120.0f, 0.0f, 10.0f, 110.0f);
    AssistState state;
    for (int i = 0; i < 2 * kTicksPerSecond; ++i) {
        chase_tick(w, r, t, assist(state, w, r, 0, t, AutoTargeting::Hard, {}), 60);
    }
    REQUIRE(state.holding);
    const auto with = [&](InputCommand in) { // the same tick, asked otherwise
        AssistState copy = state;
        return assist(copy, w, r, 0, t, AutoTargeting::Hard, in);
    };
    const InputCommand alone = with({});
    REQUIRE(alone.turn > 0);
    REQUIRE(alone.turn < kAxisFull);
    CHECK_FALSE(alone.tight);
    InputCommand right;
    right.turn = kAxisFull;
    CHECK(with(right) == alone);
    // Tight, a stick is a share of the deeper bank: less of it for the same turn.
    right.tight = true;
    const InputCommand tight = with(right);
    CHECK(tight.tight);
    const FlightParams f = plane_of(r, w.bodies[0]).flight;
    CHECK(static_cast<float>(tight.turn) * f.tight_bank_deg ==
          doctest::Approx(static_cast<float>(alone.turn) * f.bank_deg).epsilon(0.05));
    // Maneuver with no turn of your own does nothing, as ever.
    InputCommand space;
    space.tight = true;
    CHECK_FALSE(with(space).tight);

    // With the dive brakes out Maneuver is the brakes, and the turn an ordinary one (fly()).
    Rules braked = r;
    for (PlaneRules& p : braked.planes) {
        p.flight.dive_brake_u_s = 200.0f;
    }
    w.bodies[0].pitch_deg = -braked.planes[0].flight.dive_brake_pitch_deg - 1.0f;
    w.bodies[static_cast<std::size_t>(t)].z = w.bodies[0].z - 50.0f;
    AssistState a = state;
    AssistState b = state;
    const InputCommand level = assist(a, w, braked, 0, t, AutoTargeting::Hard, {});
    const InputCommand brakes = assist(b, w, braked, 0, t, AutoTargeting::Hard, right);
    REQUIRE(a.holding);
    REQUIRE(b.holding);
    CHECK(brakes.turn == level.turn);
}

TEST_CASE("On a pad, Hard's pitch is a rate, not the angle a stick asks for (#468)") {
    Lined l;
    l.them().z = l.me().z + 40.0f; // well above you
    l.me().throttle = 1.0f;
    InputCommand stick; // held a little up, toward it
    stick.pitch = 30;
    stick.pitch_follows = true;
    l.off(0.0f, 6.0f);
    const InputCommand out = l.ask(AutoTargeting::Hard, stick);
    REQUIRE(l.state.holding);
    CHECK(out.pitch > 0);
    CHECK_FALSE(out.pitch_follows);
    // Flown on, the nose comes onto the aim point.
    for (int i = 0; i < 2 * kTicksPerSecond; ++i) {
        const InputCommand cmd = l.ask(AutoTargeting::Hard, stick);
        const PlaneRules mine = plane_of(l.r, l.me());
        const float y = l.me().y;
        const float z = l.me().z;
        fly(l.me(), cmd, mine.flight, mine.aero, kTickSeconds);
        l.them().y += l.me().y - y; // kept as far ahead and above
        l.them().z += l.me().z - z;
        stick.pitch = aim_at(l.w, l.r, 0, l.t).pitch_deg > 1.0f ? std::int8_t{30} : std::int8_t{0};
        stick.pitch_follows = stick.pitch != 0;
    }
    CHECK(l.state.holding);
    CHECK(std::abs(aim_at(l.w, l.r, 0, l.t).pitch_deg) < 0.7f);
    // Lined up in that climb, the stick held at its angle goes with it, however long;
    const float climbing = l.me().pitch_deg;
    REQUIRE(climbing > 5.0f);
    const auto at_angle = [&](float deg) {
        InputCommand in;
        in.pitch_follows = true;
        in.pitch = static_cast<std::int8_t>(
            std::lround(deg / plane_of(l.r, l.me()).flight.pitch_limit_deg * 127.0f));
        return in;
    };
    for (int i = 0; i < kTicksPerSecond; ++i) {
        static_cast<void>(l.ask(AutoTargeting::Hard, at_angle(climbing + 3.0f)));
    }
    CHECK(l.state.holding);
    // held well past it, it takes the plane back after the moment a held key has.
    for (int i = 0; i < kTicksPerSecond; ++i) {
        static_cast<void>(l.ask(AutoTargeting::Hard, at_angle(climbing + 20.0f)));
    }
    CHECK_FALSE(l.state.holding);
    for (int i = 0; i < 2 * kTicksPerSecond; ++i) {
        static_cast<void>(l.ask(AutoTargeting::Hard));
    }
    REQUIRE(l.state.holding);
    // Pushed away from it, the stick is yours at once, angle and all.
    InputCommand down;
    down.pitch = -kAxisFull;
    down.pitch_follows = true;
    const InputCommand yours = l.ask(AutoTargeting::Hard, down);
    CHECK_FALSE(l.state.holding);
    CHECK(yours.pitch == down.pitch);
    CHECK(yours.pitch_follows);
}

TEST_CASE("Up close Hard goes by how far beside the nose it is, not only the angle (#468)") {
    Lined l;
    const auto takes = [&](AutoTargeting mode, float range, float turn, float pitch) {
        l.state = AssistState{};
        l.them().y = l.me().y + range;
        l.off(turn, pitch);
        static_cast<void>(l.ask(mode));
        return l.state.holding;
    };
    CHECK(takes(AutoTargeting::Hard, 40.0f, 28.0f, 0.0f));
    CHECK(takes(AutoTargeting::Hard, 40.0f, 0.0f, 25.0f));
    CHECK_FALSE(takes(AutoTargeting::Hard, 40.0f, 50.0f, 0.0f));
    CHECK_FALSE(takes(AutoTargeting::Hard, 150.0f, 20.0f, 0.0f)); // further off, as it was
    CHECK_FALSE(takes(AutoTargeting::Hard, 150.0f, 0.0f, 13.0f));
    CHECK_FALSE(takes(AutoTargeting::Slight, 40.0f, 28.0f, 0.0f)); // and Slight's is as it was
    // And it keeps hold past 45 degrees there, but not further off.
    REQUIRE(takes(AutoTargeting::Hard, 40.0f, 0.0f, 0.0f));
    l.off(48.0f);
    static_cast<void>(l.ask(AutoTargeting::Hard));
    CHECK(l.state.holding);
    REQUIRE(takes(AutoTargeting::Hard, 150.0f, 0.0f, 0.0f));
    l.off(48.0f);
    static_cast<void>(l.ask(AutoTargeting::Hard));
    CHECK_FALSE(l.state.holding);
}

TEST_CASE("When Hard lets go, the throttle goes back to where you had it (#468, owner)") {
    // Held close behind a slow enemy till it has throttled back, from your 0.8.
    const auto throttled_back = [] {
        Lined l;
        l.me().throttle = 0.8f;
        l.them().speed_u_s = 80.0f;
        for (int i = 0; i < kTicksPerSecond; ++i) {
            l.them().y = l.me().y + 60.0f;
            l.off(0.0f);
            const InputCommand cmd = l.ask(AutoTargeting::Hard);
            const FlightParams& f = plane_of(l.r, l.me()).flight;
            l.me().throttle +=
                static_cast<float>(cmd.throttle) / 127.0f * f.throttle_per_s * kTickSeconds;
        }
        REQUIRE(l.state.holding);
        REQUIRE(l.me().throttle < 0.5f);
        return l;
    };
    // Your plane's throttle after `ticks` more, moved only by what comes back.
    const auto after = [](Lined& l, AutoTargeting mode, InputCommand in, int ticks) {
        for (int i = 0; i < ticks; ++i) {
            const InputCommand cmd = l.ask(mode, in);
            const FlightParams& f = plane_of(l.r, l.me()).flight;
            l.me().throttle +=
                static_cast<float>(cmd.throttle) / 127.0f * f.throttle_per_s * kTickSeconds;
        }
        return l.me().throttle;
    };
    SUBCASE("the enemy goes down") {
        Lined l = throttled_back();
        l.them().damage.going_down = true;
        CHECK(after(l, AutoTargeting::Hard, {}, 2 * kTicksPerSecond) == doctest::Approx(0.8f));
        CHECK(l.ask(AutoTargeting::Hard) == InputCommand{}); // there, it's all yours
    }
    SUBCASE("you turn it off") {
        Lined l = throttled_back();
        CHECK(after(l, AutoTargeting::Off, {}, 2 * kTicksPerSecond) == doctest::Approx(0.8f));
    }
    SUBCASE("you turn it down to Slight, which goes on holding") {
        Lined l = throttled_back();
        CHECK(after(l, AutoTargeting::Slight, {}, 2 * kTicksPerSecond) == doctest::Approx(0.8f));
        CHECK(l.state.holding);
    }
    SUBCASE("you moved it while Hard held on: it goes back to where you put it") {
        Lined l = throttled_back();
        InputCommand more;
        more.throttle = kAxisFull;
        const float put = after(l, AutoTargeting::Hard, more, 12);
        for (int i = 0; i < kTicksPerSecond; ++i) { // let go, Hard has it again
            l.them().y = l.me().y + 60.0f;
            l.off(0.0f);
            static_cast<void>(after(l, AutoTargeting::Hard, {}, 1));
        }
        REQUIRE(l.state.holding);
        REQUIRE(l.me().throttle < put - 0.05f);
        l.them().damage.going_down = true;
        CHECK(after(l, AutoTargeting::Hard, {}, 2 * kTicksPerSecond) == doctest::Approx(put));
    }
    SUBCASE("you steer away") {
        Lined l = throttled_back();
        InputCommand left;
        left.turn = -kAxisFull;
        CHECK(after(l, AutoTargeting::Hard, left, 2 * kTicksPerSecond) == doctest::Approx(0.8f));
    }
    SUBCASE("you move the throttle yourself: it stays where you put it") {
        Lined l = throttled_back();
        l.them().damage.going_down = true;
        const float was = l.me().throttle;
        InputCommand more;
        more.throttle = kAxisFull;
        const float put = after(l, AutoTargeting::Hard, more, 6);
        CHECK(put > was);
        CHECK(after(l, AutoTargeting::Hard, {}, kTicksPerSecond) == put);
    }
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
