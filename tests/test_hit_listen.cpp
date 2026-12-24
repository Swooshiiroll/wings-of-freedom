#include "core/hit_listen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <utility>
#include <vector>

#include "core/iso.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using K = HitStreamAction::Kind;

// A battle as main.cpp has it: each tick the world's events collected, each frame a plan.
struct Fight {
    Rules rules;
    World w;
    SoundParams p;
    HitListen listen;
    std::vector<HitStreamAction> out;
    HearMode mode = HearMode::Arcade;
    int you = 0;
    int eye = 0;
    std::uint32_t tick = 100;
    std::uint32_t newest = 0; // a joined game's: 0 for a game on this PC
    bool allowed = true;
    int room = 40;
    bool engines_waiting = false;

    int add(PlaneId type, float y) {
        Body b;
        b.type = static_cast<std::uint8_t>(type);
        b.y = y;
        b.z = 100.0f;
        b.speed_u_s = 200.0f;
        w.bodies.push_back(b);
        return static_cast<int>(w.bodies.size()) - 1;
    }
    void hit(int who, int by, Part part = Part::Fuselage, int gun = 0) {
        Event e;
        e.kind = EventKind::RoundHitPlane;
        e.who = who;
        e.by = by;
        e.part = static_cast<std::int8_t>(part);
        e.gun = static_cast<std::int8_t>(gun);
        w.events.push_back(e);
    }
    [[nodiscard]] GunClocks clocks() const {
        return newest == 0 ? GunClocks::world(tick) : GunClocks::client(tick + 20, newest, tick);
    }
    // One tick with the events given since the last, which are then gone.
    void step() {
        ++tick;
        w.tick = tick;
        listen.collect(w, rules, you, eye, clocks());
        w.events.clear();
    }
    const std::vector<HitStreamAction>& plan() {
        out.clear();
        const Body& b = w.bodies[static_cast<std::size_t>(eye)];
        Listener l;
        l.you = you;
        l.eye = eye;
        l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        l.mode = mode;
        listen.plan(w.bodies, l, p, clocks(), allowed, room, engines_waiting, out);
        return out;
    }
    const std::vector<HitStreamAction>& frame() {
        step();
        return plan();
    }
    [[nodiscard]] int count(K kind, int body = -1) const {
        return static_cast<int>(
            std::count_if(out.begin(), out.end(), [&](const HitStreamAction& a) {
                return a.kind == kind && (body < 0 || a.body == body);
            }));
    }
    [[nodiscard]] const HitStreamAction* first(K kind, int body = -1) const {
        const auto it = std::find_if(out.begin(), out.end(), [&](const HitStreamAction& a) {
            return a.kind == kind && (body < 0 || a.body == body);
        });
        return it != out.end() ? &*it : nullptr;
    }
    // Every shot planned, in order.
    [[nodiscard]] std::vector<HitShot> shots(int body = -1) const {
        std::vector<HitShot> all;
        for (const HitStreamAction& a : out) {
            if (a.kind == K::Hits && (body < 0 || a.body == body)) {
                all.insert(all.end(), a.shots.begin(), a.shots.begin() + a.count);
            }
        }
        return all;
    }
    [[nodiscard]] int playing() const {
        return static_cast<int>(
            std::count_if(listen.streams().begin(), listen.streams().end(),
                          [](const HitListen::Stream& s) { return s.on && !s.cut; }));
    }
};

} // namespace

TEST_CASE("How loud hits are: on you a share of your guns' in the Sound Mode, never muffled; on "
          "other planes, whoever fired, a share of ARCADE's in both, by distance, the air and your "
          "cockpit") {
    const SoundParams p;
    CHECK(hits_on_you_heard(HearMode::Arcade, p).gain == doctest::Approx(0.56f));
    CHECK(hits_on_you_heard(HearMode::Simulation, p).gain == doctest::Approx(0.882f));
    for (const HearMode m : {HearMode::Arcade, HearMode::Simulation}) {
        CHECK(hits_on_you_heard(m, p).muffle_hz == kOpenHz);
        CHECK(hits_on_you_heard(m, p).pitch == 1.0f);
    }
    CHECK(hits_on_you_body(HearMode::Arcade) == HitBody::None);
    CHECK(hits_on_you_body(HearMode::Simulation) == HitBody::Airframe);
    // On other planes: as those planes' guns are, at their own share; yours the louder.
    CHECK(p.your_hits > p.other_hits);
    for (const HitsBy by : {HitsBy::You, HitsBy::Others}) {
        const float share = by == HitsBy::You ? p.your_hits : p.other_hits;
        SoundParams same = p;
        same.other_guns = share;
        CHECK(outside_hits_heard(by, 0.0f, {}, p).gain == doctest::Approx(share * 0.4f));
        for (const Muffle& through :
             {Muffle{}, cockpit_muffle(Cockpit::Closed, p), cockpit_muffle(Cockpit::Open, p)}) {
            float last = 1.0f;
            for (const float u : {0.0f, 400.0f, 1500.0f, 5000.0f}) {
                const VoiceParams v = outside_hits_heard(by, u, through, p);
                CHECK(v == outside_guns_heard(u, through, same));
                CHECK(v.gain < last);
                last = v.gain;
            }
        }
    }
    // The keys, each kept within the mixer's.
    SoundParams loud = p;
    loud.hits_on_you = 2.0f;
    loud.own_guns = 2.0f;
    CHECK(hits_on_you_heard(HearMode::Arcade, loud).gain == 2.0f);
    // A wing's hit comes from its side.
    CHECK(hit_pan(Part::LeftWing, p) == -hit_pan(Part::RightWing, p));
    CHECK(hit_pan(Part::RightWing, p) == doctest::Approx(0.8 * kUnity).epsilon(0.001));
    CHECK(hit_pan(Part::Engine2, p) == 0);
    CHECK(hit_pan(Part::Fuselage, p) == 0);
}

TEST_CASE("A hit's shots: one, or armour's plate with the skin 6 dB under it at the same moment") {
    std::array<HitShot, 2> s{};
    CHECK(hit_shots(Calibre::Cannon20, HitSurface::Fabric, false, 2, 77, 300, 200, s) == 1);
    CHECK(s[0].calibre == static_cast<int>(Calibre::Cannon20));
    CHECK(s[0].surface == static_cast<int>(HitSurface::Fabric));
    CHECK(s[0].variant == 2);
    CHECK(s[0].gain == kUnity);
    CHECK(s[0].pan == 77);
    CHECK(s[0].delay == 300);
    CHECK(s[0].gap == 200);
    CHECK(hit_shots(Calibre::Rifle, HitSurface::Metal, true, 1, 0, 300, 200, s) == 2);
    CHECK(s[0].surface == static_cast<int>(HitSurface::Armour));
    CHECK(s[0].gain == kUnity);
    CHECK(s[1].surface == static_cast<int>(HitSurface::Metal));
    CHECK(s[1].gain == doctest::Approx(0.501 * kUnity).epsilon(0.002));
    CHECK(s[1].delay == 300);
    CHECK(s[1].gap == 0);
}

TEST_CASE("A stream's variants: every one, never the same twice running, the same every time") {
    std::set<int> seen;
    int last = -1;
    for (int k = 0; k < 60; ++k) {
        const int v = next_variant(3, 1, k, last);
        CHECK(v == next_variant(3, 1, k, last));
        CHECK(v >= 0);
        CHECK(v < kHitVariants);
        CHECK(v != last);
        seen.insert(v);
        last = v;
    }
    CHECK(seen.size() == static_cast<std::size_t>(kHitVariants));
}

TEST_CASE("Hits on you: one kept stream from your cockpit, each from its part's side, stopped half "
          "a second after the last has died away") {
    Fight f;
    f.add(PlaneId::Hurricane1, 0.0f);
    f.add(PlaneId::Bf109E3, -200.0f);
    CHECK(f.frame().empty());
    f.hit(0, 1, Part::LeftWing);
    f.frame();
    REQUIRE(f.out.size() == 2);
    const HitStreamAction& a = f.out[0];
    CHECK(a.kind == K::Start);
    CHECK(a.stream == kHitsOnYou);
    CHECK(a.keep);
    CHECK(a.wide);
    CHECK(a.under == HitBody::None);
    CHECK(a.params == hits_on_you_heard(HearMode::Arcade, f.p));
    CHECK(a.gun == gun_params_of(f.p));
    CHECK(f.out[1].kind == K::Hits);
    REQUIRE(f.shots().size() == 1);
    CHECK(f.shots()[0].pan == hit_pan(Part::LeftWing, f.p));
    CHECK(f.shots()[0].surface == static_cast<int>(HitSurface::Metal));
    // The next goes to the same stream.
    f.hit(0, 1, Part::Tail);
    f.frame();
    REQUIRE(f.out.size() == 1);
    CHECK(f.shots()[0].pan == 0);
    CHECK(f.shots()[0].surface == static_cast<int>(HitSurface::Fabric));
    // The wing's tail, the longer, and kHitStopTicks more.
    const int tail = hit_table_ms(Calibre::Rifle, HitSurface::Metal) * 60 / 1000 - 1;
    for (int t = 0; t < tail + kHitStopTicks; ++t) {
        CHECK(f.frame().empty());
    }
    f.frame();
    f.frame();
    CHECK(f.playing() == 0);
    // SIMULATION: over the airframe; and a change of mode starts it afresh.
    f.mode = HearMode::Simulation;
    f.hit(0, 1);
    f.frame();
    REQUIRE(f.first(K::Start) != nullptr);
    CHECK(f.first(K::Start)->under == HitBody::Airframe);
    CHECK(f.first(K::Start)->params.gain == doctest::Approx(0.882f));
    f.mode = HearMode::Arcade;
    f.hit(0, 1);
    f.frame();
    CHECK(f.count(K::Stop) == 1);
    CHECK(f.first(K::Start)->under == HitBody::None);
    // A flak gun's hit on you, with no plane behind it, joins the same stream.
    f.hit(0, -2, Part::Engine);
    f.frame();
    CHECK(f.shots()[0].surface == static_cast<int>(HitSurface::Engine));
    CHECK(f.count(K::Start) == 0);
}

TEST_CASE("Yours on others: by distance, Doppler and pan as any outside sound, in its own stream "
          "beside others' on the same plane") {
    Fight f;
    f.add(PlaneId::Hurricane1, 0.0f);
    const int foe = f.add(PlaneId::Bf109E3, 300.0f);
    const int mate = f.add(PlaneId::Spitfire1, 100.0f);
    f.hit(foe, 0);
    f.hit(foe, mate);
    f.frame();
    REQUIRE(f.count(K::Start, foe) == 2);
    const HitStreamAction yours = *f.first(K::Start, foe);
    CHECK(yours.stream >= 1);
    CHECK(yours.stream <= kMaxYourTargets);
    CHECK_FALSE(yours.keep);
    CHECK_FALSE(yours.wide);
    CHECK(yours.under == HitBody::Air);
    const float mine = f.p.your_hits * f.p.own_guns;
    const float others = f.p.other_hits * f.p.own_guns;
    CHECK(yours.params.gain == doctest::Approx(mine * distance_gain(300.0f, f.p)));
    const auto theirs = std::find_if(f.out.begin(), f.out.end(), [](const HitStreamAction& a) {
        return a.kind == K::Start && a.stream > kMaxYourTargets;
    });
    REQUIRE(theirs != f.out.end());
    CHECK(theirs->params.gain ==
          doctest::Approx(others * distance_gain(300.0f, f.p)).epsilon(0.001));
    CHECK(theirs->params.pitch == yours.params.pitch);
    // Far off, to a side and flying away from you: quieter, panned there, lower, and dulled by the
    // air, as the others' on it.
    f.w.bodies[static_cast<std::size_t>(foe)].y = 3000.0f;
    f.w.bodies[static_cast<std::size_t>(foe)].x = 200.0f;
    f.w.bodies[static_cast<std::size_t>(foe)].speed_u_s = 400.0f;
    f.hit(foe, 0);
    f.frame();
    const HitStreamAction* set = nullptr;
    for (const HitStreamAction& a : f.out) {
        set = a.kind == K::Set && a.stream == yours.stream ? &a : set;
    }
    REQUIRE(set != nullptr);
    CHECK(set->params.gain ==
          doctest::Approx(mine * distance_gain(std::hypot(200.0f, 3000.0f), f.p)));
    CHECK(set->params.pan > 0.1f);
    CHECK(set->params.pitch < 0.95f);
    CHECK(set->params.muffle_hz < kOpenHz);
    // In SIMULATION, through your canopy, set as it changes; and out of range, let go.
    f.mode = HearMode::Simulation;
    f.w.bodies[static_cast<std::size_t>(foe)].x = 0.0f;
    f.w.bodies[static_cast<std::size_t>(foe)].y = 400.0f;
    f.hit(foe, 0);
    f.frame();
    CHECK(f.count(K::Start) == 0);
    const auto through = std::find_if(f.out.begin(), f.out.end(), [&](const HitStreamAction& a) {
        return a.kind == K::Set && a.stream == yours.stream;
    });
    REQUIRE(through != f.out.end());
    CHECK(through->params.gain == doctest::Approx(mine * 0.5f * f.p.canopy_gain));
    CHECK(through->params.muffle_hz == doctest::Approx(f.p.canopy_hz));
    f.w.bodies[static_cast<std::size_t>(foe)].y = 9000.0f;
    f.hit(foe, 0);
    f.frame();
    CHECK(f.count(K::Stop, foe) == 2);
    CHECK(f.count(K::Hits) == 0);
    f.w.bodies[static_cast<std::size_t>(foe)].y = 400.0f;
    f.hit(foe, 0);
    f.frame();
    CHECK(f.count(K::Start, foe) == 1);
    // At most kMaxYourTargets planes at once; the rest of your hits go unheard, never past the end.
    std::vector<int> more;
    for (int k = 0; k < 6; ++k) {
        more.push_back(f.add(PlaneId::Bf109E3, 400.0f + 50.0f * static_cast<float>(k)));
    }
    for (const int m : more) {
        f.hit(m, 0);
    }
    f.frame();
    CHECK(f.count(K::Start) == kMaxYourTargets - 1);
}

TEST_CASE(
    "Others' on others: the nearest hit_voices planes, by distance, Doppler and your cockpit") {
    Fight f;
    f.p.hit_voices = 2;
    f.add(PlaneId::Spitfire1, 0.0f);
    const int by = f.add(PlaneId::Hurricane1, 50.0f);
    const int near = f.add(PlaneId::Bf109E3, 300.0f);
    const int mid = f.add(PlaneId::Bf109E3, 600.0f);
    const int far = f.add(PlaneId::Bf109E3, 1500.0f);
    const int gone = f.add(PlaneId::Bf109E3, 9000.0f); // out of range
    for (const int b : {gone, far, mid, near}) {
        f.hit(b, by);
    }
    f.frame();
    CHECK(f.count(K::Start) == 2);
    CHECK(f.count(K::Start, near) == 1);
    CHECK(f.count(K::Start, mid) == 1);
    CHECK(f.first(K::Start, near)->params.gain > f.first(K::Start, mid)->params.gain);
    // One nearer takes the furthest's place.
    const int new_one = f.add(PlaneId::Bf109E3, 100.0f);
    f.hit(new_one, by);
    f.frame();
    CHECK(f.count(K::Start, new_one) == 1);
    CHECK(f.count(K::Stop, mid) == 1);
    // SIMULATION: through your canopy, set as it changes, not started again.
    f.mode = HearMode::Simulation;
    f.hit(near, by);
    f.frame();
    CHECK(f.count(K::Start) == 0);
    REQUIRE(f.first(K::Set, near) != nullptr);
    CHECK(f.first(K::Set, near)->params.muffle_hz <= f.p.canopy_hz);
    // None at 0.
    f.p.hit_voices = 0;
    f.hit(near, by);
    f.frame();
    CHECK(f.count(K::Stop) == 2);
    CHECK(f.count(K::Hits) == 0);
}

TEST_CASE("From the camera every hit is by distance, the followed plane's at full loudness") {
    Fight f;
    f.add(PlaneId::Hurricane1, 0.0f);
    const int mate = f.add(PlaneId::Spitfire1, 100.0f);
    const int foe = f.add(PlaneId::Bf109E3, 500.0f);
    f.eye = mate;
    f.w.bodies[0].outcome = Outcome::Crashed;
    f.hit(mate, foe);
    f.hit(foe, 0); // yours, still in the air as you fell
    f.frame();
    REQUIRE(f.count(K::Start) == 2);
    for (const HitStreamAction& a : f.out) {
        CHECK(a.stream > kMaxYourTargets);
        CHECK_FALSE(a.keep);
        CHECK_FALSE(a.wide);
    }
    const float full = f.p.other_hits * f.p.own_guns;
    CHECK(f.first(K::Start, mate)->params.gain == doctest::Approx(full));
    CHECK(f.first(K::Start, mate)->params.pitch == doctest::Approx(1.0f));
    CHECK(f.first(K::Start, foe)->params.gain ==
          doctest::Approx(full * distance_gain(400.0f, f.p)));
}

TEST_CASE("The hit that brings a plane down is heard as the ones before it") {
    SUBCASE("you, on this PC") {
        Fight f;
        f.add(PlaneId::Hurricane1, 0.0f);
        f.add(PlaneId::Bf109E3, -200.0f);
        f.hit(0, 1);
        f.frame();
        CHECK(f.count(K::Start) == 1);
        // This tick's hit has already sent you down as its event is read.
        f.w.bodies[0].damage.going_down = true;
        f.hit(0, 1, Part::RightWing);
        f.frame();
        CHECK(f.count(K::Start) == 0);
        REQUIRE(f.count(K::Hits) == 1);
        CHECK(f.first(K::Hits)->stream == kHitsOnYou);
        CHECK(f.shots()[0].pan > 0);
        // Falling, you hear from the camera: the next are by distance, on another stream.
        f.hit(0, 1);
        f.frame();
        REQUIRE(f.count(K::Start) == 1);
        CHECK(f.first(K::Start)->stream > kMaxYourTargets);
        CHECK(f.first(K::Hits)->stream > kMaxYourTargets);
    }
    SUBCASE("you, in a joined game: the host's word of your plane is ahead of its hits") {
        Fight f;
        f.add(PlaneId::Hurricane1, 0.0f);
        f.add(PlaneId::Bf109E3, -200.0f);
        f.newest = 107;
        f.frame(); // tick 101 shown
        f.newest = 108;
        f.w.bodies[0].damage.going_down = true; // by a hit in tick 107 or 108
        for (std::uint32_t shown = 102; shown <= 108; ++shown) {
            f.hit(0, 1);
            f.newest = shown + 6;
            f.frame();
            CAPTURE(shown);
            CHECK(f.first(K::Hits)->stream == kHitsOnYou);
        }
        f.hit(0, 1);
        f.newest = 115;
        f.frame();
        CHECK(f.first(K::Hits)->stream > kMaxYourTargets);
    }
    SUBCASE("another plane, by you") {
        Fight f;
        f.add(PlaneId::Hurricane1, 0.0f);
        const int foe = f.add(PlaneId::Bf109E3, 200.0f);
        f.w.bodies[static_cast<std::size_t>(foe)].damage.going_down = true;
        f.hit(foe, 0);
        f.frame();
        CHECK(f.first(K::Start)->stream == 1);
        CHECK(f.first(K::Start)->params.gain ==
              doctest::Approx(f.p.your_hits * f.p.own_guns * distance_gain(200.0f, f.p)));
    }
}

TEST_CASE("Each tick's hits are spread evenly over it, the frame's ticks one after another, and "
          "none is played twice or late") {
    Fight f;
    f.add(PlaneId::Spitfire9, 0.0f);
    f.add(PlaneId::Bf109E3, -200.0f);
    for (int k = 0; k < 4; ++k) {
        f.hit(0, 1, Part::Fuselage);
    }
    f.step();
    f.step(); // a tick with none
    f.hit(0, 1);
    f.hit(0, 1);
    f.step();
    f.plan();
    const std::vector<HitShot> s = f.shots();
    REQUIRE(s.size() == 6);
    const std::array<int, 6> want{0, 200, 400, 600, 1600, 2000};
    for (std::size_t i = 0; i < s.size(); ++i) {
        CHECK(s[i].delay == want[i]);
        CHECK(s[i].gap == (i < 4 ? 200 : 400));
    }
    // A frame with no tick: nothing more.
    CHECK(f.plan().empty());
    // Never more than kMaxHitsATick of one tick's, in lots of eight at most.
    for (int k = 0; k < 40; ++k) {
        f.hit(0, 1);
    }
    f.frame();
    CHECK(f.shots().size() == static_cast<std::size_t>(kMaxHitsATick));
    for (const HitStreamAction& a : f.out) {
        CHECK(a.count <= 8);
    }
    // An armoured pilot's: a plate and its skin never parted.
    f.w.bodies[0].fit = static_cast<std::int8_t>(f.rules.add_fit({PlaneId::Spitfire9, Outfit{}}));
    f.rules.fitted.back().damage.armour = kArmourPilot;
    for (int k = 0; k < 9; ++k) {
        f.hit(0, 1, Part::Cockpit);
    }
    f.frame();
    CHECK(f.shots().size() == 18);
    for (const HitStreamAction& a : f.out) {
        CHECK(a.count % 2 == 0);
    }
    // A long gap in the ticks shown brings many old hits at once: let go.
    f.hit(0, 1);
    f.tick += kGunJumpTicks + 1;
    f.frame();
    CHECK(f.shots().empty());
    // A battle begun afresh (the clock back at its start) stops every stream.
    f.hit(0, 1);
    f.frame();
    CHECK(f.playing() == 1);
    f.tick = 0;
    f.frame();
    CHECK(f.count(K::Stop) == 1);
    CHECK(f.playing() == 0);
}

TEST_CASE("What no gun fired isn't a hit, whatever a host sends; and with the Guns volume at 0, or "
          "no flight, nothing plays") {
    Fight f;
    f.add(PlaneId::Hurricane1, 0.0f);
    f.add(PlaneId::Bf109E3, -200.0f);
    f.hit(0, -1, Part::Fuselage, -1); // a test key's
    f.hit(0, 1, Part::Fuselage, -1);
    f.hit(-1, 1);
    f.hit(50, 1);
    f.hit(0, 1, static_cast<Part>(99));
    Event e;
    e.kind = EventKind::BlastHitPlane;
    e.who = 0;
    e.by = 1;
    e.part = 3;
    f.w.events.push_back(e);
    e.kind = EventKind::Collision;
    f.w.events.push_back(e);
    CHECK(f.frame().empty());
    f.hit(0, 1000); // a shooter there isn't: heard all the same
    f.frame();
    CHECK(f.count(K::Start) == 1);
    f.allowed = false;
    f.hit(0, 1);
    f.frame();
    CHECK(f.count(K::Stop) == 1);
    CHECK(f.count(K::Start) == 0);
    f.allowed = true;
    CHECK(f.frame().empty()); // nothing kept from then
    f.hit(0, 1);
    f.frame();
    CHECK(f.count(K::Start) == 1);
    f.hit(0, 1);
    f.step();
    std::vector<HitStreamAction> stop;
    f.listen.stop_all(stop);
    REQUIRE(stop.size() == 1);
    CHECK(stop[0].kind == K::Stop);
    CHECK(f.plan().empty());
}

TEST_CASE("The F4U's every third wing hit is fabric, each plane counted on its own") {
    Fight f;
    f.add(PlaneId::F4U1D, 0.0f);
    f.add(PlaneId::Bf109E3, -200.0f);
    const int other = f.add(PlaneId::F4U1D, 300.0f);
    int fabric = 0;
    for (int k = 0; k < 9; ++k) {
        f.hit(0, 1, k % 2 == 0 ? Part::LeftWing : Part::RightWing);
        f.hit(other, 1, Part::LeftWing);
        f.hit(0, 1, Part::Fuselage); // not a wing's
        f.frame();
        for (const HitShot& s : f.shots(0)) {
            fabric += s.surface == static_cast<int>(HitSurface::Fabric) ? 1 : 0;
        }
        CHECK(f.shots(other).at(0).surface ==
              static_cast<int>(k % 3 == 2 ? HitSurface::Fabric : HitSurface::Metal));
    }
    CHECK(fabric == 3);
}

TEST_CASE("A stream dropped: hits on you start it again at once; another's waits for room, after "
          "any engine, one a tick, and not again within a second") {
    Fight f;
    f.add(PlaneId::Hurricane1, 0.0f);
    const int by = f.add(PlaneId::Spitfire1, 50.0f);
    const int near = f.add(PlaneId::Bf109E3, 300.0f);
    const int mid = f.add(PlaneId::Bf109E3, 600.0f);
    const auto stream = [&](int body) {
        const auto s = f.listen.streams();
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (s[i].on && s[i].body == body) {
                return static_cast<int>(i);
            }
        }
        return -1;
    };
    const auto all = [&]() {
        f.hit(0, near);
        f.hit(near, by);
        f.hit(mid, by);
        f.frame();
    };
    all();
    REQUIRE(f.playing() == 3);
    f.listen.dropped(kHitsOnYou);
    f.listen.dropped(stream(near));
    f.listen.dropped(stream(mid));
    f.room = 0;
    all();
    CHECK(f.count(K::Start) == 1);
    CHECK(f.count(K::Start, 0) == 1);
    CHECK(f.shots(near).empty());
    f.room = 3;
    f.engines_waiting = true;
    all();
    CHECK(f.count(K::Start) == 0);
    f.engines_waiting = false;
    f.frame();
    CHECK(f.count(K::Start) == 0); // no hit: it waits for its next
    all();
    CHECK(f.count(K::Start) == 1);
    CHECK(f.count(K::Start, near) == 1); // the nearest first
    all();
    CHECK(f.count(K::Start, mid) == 1);
    f.listen.dropped(stream(mid));
    const std::uint32_t from = f.tick;
    while (f.tick - from < kBackAgainTicks - 1) {
        all();
        CHECK(f.count(K::Start) == 0);
    }
    all();
    CHECK(f.count(K::Start, mid) == 1);
    // A Start nothing came of: the next hits try again.
    f.listen.forget(stream(near));
    all();
    CHECK(f.count(K::Start, near) == 1);
    f.listen.dropped(-1);
    f.listen.dropped(kHitStreams);
    f.listen.forget(kHitStreams);
}

TEST_CASE(
    "In a joined game your hits, the host's events at the tick shown, are heard as in a game on "
    "this PC") {
    Fight here;
    Fight joined;
    for (Fight* f : {&here, &joined}) {
        f->add(PlaneId::Hurricane1, 0.0f);
        const int foe = f->add(PlaneId::Bf109E3, 250.0f);
        f->newest = f == &joined ? 107 : 0;
        f->frame();
        f->hit(foe, 0);
        f->newest = f == &joined ? 108 : 0;
        f->frame();
        REQUIRE(f->count(K::Start) == 1);
        CHECK(f->first(K::Start)->stream == 1);
        CHECK(f->shots().size() == 1);
    }
    CHECK(joined.first(K::Start)->params == here.first(K::Start)->params);
}

TEST_CASE("With every voice busy a hit on another plane gives way and no engine does; and one that "
          "comes back and is dropped again doesn't flicker") {
    // The mixer full of far engines, each louder than a hit beside you.
    Mixer mixer(8, 2);
    const HitTables none;
    std::vector<std::int16_t> noise(48'000, 100);
    std::vector<VoiceId> engines;
    const auto engine = [&] {
        VoiceParams v;
        v.gain = 0.3f;
        engines.push_back(mixer.play(noise.data(), static_cast<int>(noise.size()), v, {}));
    };
    Fight f;
    f.add(PlaneId::Hurricane1, 0.0f);
    const int foe = f.add(PlaneId::Bf109E3, 50.0f);
    std::array<VoiceId, kHitStreams> voice{};
    int starts = 0;
    int refused = 0;
    int cut = 0; // by an engine
    std::vector<std::int16_t> out(1600);
    const auto tick = [&] {
        f.room = 8 - mixer.active();
        f.hit(foe, 0);
        for (const HitStreamAction& a : f.frame()) {
            VoiceId& v = voice[static_cast<std::size_t>(a.stream)];
            if (a.kind == K::Start) {
                ++starts;
                v = mixer.play_hits(&none, a.gun, a.under, a.wide, a.params, {});
                (void)mixer.take_dropped();
                if (!v.valid()) {
                    ++refused;
                    f.listen.dropped(a.stream);
                }
            }
        }
        mixer.mix(out.data(), 800);
    };
    while (mixer.active() < 8) {
        engine();
    }
    // Ten seconds of hits with no room: it asks once, and every engine plays on.
    for (int t = 0; t < 600; ++t) {
        for (VoiceId& e : engines) { // (kept going)
            if (!mixer.playing(e)) {
                VoiceParams v;
                v.gain = 0.3f;
                e = mixer.play(noise.data(), static_cast<int>(noise.size()), v, {});
            }
        }
        tick();
    }
    CHECK(starts == 1);
    CHECK(refused == 1);
    CHECK(mixer.hits_playing() == 0);
    // Room comes and goes ten times a second: it's never back more than once a second.
    starts = 0;
    for (int t = 0; t < 600; ++t) {
        if (t % 6 == 0) {
            mixer.stop(engines.back());
        } else if (t % 6 == 3) {
            VoiceParams v;
            v.gain = 0.3f;
            engines.back() = mixer.play(noise.data(), static_cast<int>(noise.size()), v, {});
            if (const VoiceId gone = mixer.take_dropped(); gone.valid() && gone == voice[1]) {
                ++cut;
                f.listen.dropped(1);
            }
        }
        tick();
    }
    CHECK(starts <= 11);
    CHECK(starts >= 1);
    CHECK(cut <= starts);
}
