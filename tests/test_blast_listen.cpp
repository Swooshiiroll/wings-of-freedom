#include "core/blast_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <utility>
#include <vector>

#include "core/crash_sound.hpp"
#include "core/iso.hpp"
#include "core/net_play.hpp"
#include "core/seats.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using K = BlastAction::Kind;

// A battle as main.cpp has it: each tick the world's events collected, each frame a plan.
struct Battle {
    Rules rules;
    World w;
    SoundParams p;
    BlastListen listen;
    std::vector<BlastAction> out;
    HearMode mode = HearMode::Arcade;
    std::uint32_t tick = 100;
    std::uint32_t newest = 0; // a joined game's: 0 for a game on this PC
    bool allowed = true;
    int room = 40;
    bool engines_waiting = false;

    explicit Battle(HearMode m = HearMode::Arcade, float height_u = 20.0f) : mode(m) {
        Body b;
        b.type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
        b.z = height_u;
        b.speed_u_s = 200.0f;
        w.bodies.push_back(b);
    }
    [[nodiscard]] Body& you() { return w.bodies[0]; }

    void burst(float x, float y, float weight_lb = 500.0f) {
        Event e;
        e.kind = EventKind::Blast;
        e.by = 0;
        e.x = x;
        e.y = y;
        e.damage = blast_of(weight_lb, rules.weapon).radius_u;
        w.events.push_back(e);
    }
    // A bomb of `owner`'s in the air.
    Bomb& bomb(float x, float y, float z, float weight_lb = 500.0f, int owner = 0) {
        Bomb m;
        m.x = x;
        m.y = y;
        m.z = z;
        m.owner = owner;
        m.radius_u = blast_of(weight_lb, rules.weapon).radius_u;
        m.born = tick;
        w.bombs.push_back(m);
        return w.bombs.back();
    }
    [[nodiscard]] GunClocks clocks() const {
        return newest == 0 ? GunClocks::world(tick) : GunClocks::client(tick + 20, newest, tick);
    }
    // The planes as they were before the tick: those changed since, as it leaves them.
    std::vector<Body> before;
    int me = 0;
    void collect() {
        listen.collect(w, before, clocks(),
                       {me,
                        rules.weapon.blast_radius_u,
                        50.0f,
                        20.0f,
                        {rules.damage.collision_radius_u, rules.damage.collision_height_u}});
    }
    // One tick with the events given since the last, which are then gone.
    void step() {
        ++tick;
        w.tick = tick;
        collect();
        w.events.clear();
        before = w.bodies;
    }
    const std::vector<BlastAction>& plan() {
        out.clear();
        const Body& b = w.bodies[0];
        Listener l;
        l.you = 0;
        l.eye = 0;
        l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        l.mode = mode;
        listen.plan(w.bodies, w.bombs, clocks(), l, p,
                    {rules.flight.gravity, rules.scale.u_per_mph, rules.weapon.blast_radius_u},
                    allowed, room, engines_waiting, out);
        return out;
    }
    const std::vector<BlastAction>& frame() {
        step();
        return plan();
    }
    // Another plane, flying at (x, y), `z` u up; its body.
    int plane(PlaneId type, float x, float y, float z = 1.0f) {
        Body b;
        b.type = static_cast<std::uint8_t>(type);
        b.x = x;
        b.y = y;
        b.z = z;
        b.speed_u_s = 200.0f;
        b.pitch_deg = -70.0f;
        w.bodies.push_back(b);
        before = w.bodies;
        return static_cast<int>(w.bodies.size()) - 1;
    }
    // It reaches the ground on the next tick.
    void land(int body, Outcome how = Outcome::ShotDown) {
        Body& b = w.bodies[static_cast<std::size_t>(body)];
        b.outcome = how;
        b.z = 0.0f;
    }
    void collide(int who, int by) {
        const Body& a = w.bodies[static_cast<std::size_t>(std::max(who, by))];
        Event e;
        e.kind = EventKind::Collision;
        e.who = who;
        e.by = by;
        e.x = a.x;
        e.y = a.y;
        e.z = a.z;
        w.events.push_back(e);
    }
    [[nodiscard]] int count(K kind) const {
        return static_cast<int>(std::count_if(
            out.begin(), out.end(), [&](const BlastAction& a) { return a.kind == kind; }));
    }
    [[nodiscard]] const BlastAction* first(K kind) const {
        const auto it = std::find_if(out.begin(), out.end(),
                                     [&](const BlastAction& a) { return a.kind == kind; });
        return it != out.end() ? &*it : nullptr;
    }
    // Frames until a blast is heard, this one's counted; -1 if none is within `most`.
    int frames_to_blast(int most) {
        for (int i = 1; i <= most; ++i) {
            frame();
            if (count(K::Blast) > 0) {
                return i;
            }
        }
        return -1;
    }
};

double db(float gain) {
    return 20.0 * std::log10(static_cast<double>(gain));
}

} // namespace

TEST_CASE("A blast is as loud as its distance says, yours too: the spec's table, in both Sound "
          "Modes") {
    struct Row {
        float feet;
        double arcade_db;
        double sim_db;
    };
    for (const Row& r :
         {Row{500.0f, -4.0, -10.0}, Row{1000.0f, -6.0, -12.0}, Row{2000.0f, -10.0, -16.0},
          Row{5000.0f, -16.0, -22.0}, Row{10'000.0f, -21.0, -27.0}}) {
        CAPTURE(r.feet);
        for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
            Battle b(mode, r.feet / 50.0f);
            b.you().speed_u_s = 0.0f;
            b.burst(0.0f, 0.0f);
            REQUIRE(b.frames_to_blast(600) > 0);
            const BlastAction* a = b.first(K::Blast);
            const float own = blast_play(bomb_charge_g(500.0f)).gain * b.p.blasts;
            const double heard = db(a->params.gain / own);
            CHECK(std::abs(heard - (mode == HearMode::Arcade ? r.arcade_db : r.sim_db)) < 0.7);
        }
    }
    // From 15,000 ft, silence, and nothing kept waiting for ever.
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        Battle b(mode, 300.0f);
        b.burst(0.0f, 0.0f);
        CHECK(b.frames_to_blast(1000) == -1);
        CHECK(b.listen.waiting() == 0);
    }
}

TEST_CASE(
    "The air takes a far blast's crack off, and your canopy takes more; panned by where it is "
    "on the screen") {
    const SoundParams p;
    CHECK(blast_air(100.0f, p).hz > 10'000.0f);
    CHECK(blast_air(400.0f, p).hz == doctest::Approx(3500.0f));
    CHECK(blast_air(1600.0f, p).hz == doctest::Approx(875.0f));
    CHECK(blast_air(0.0f, p).hz == kOpenHz);
    CHECK(blast_air(1e9f, p).hz >= 100.0f);
    SoundParams dull = p; // the tuning's (sound.blast_far_hz)
    dull.blast_far_hz = 1750.0f;
    CHECK(blast_air(400.0f, dull).hz == doctest::Approx(1750.0f));
    CHECK(blast_air(1600.0f, dull).hz == doctest::Approx(437.5f));
    const auto heard = [](HearMode mode, float x, float y) {
        Battle b(mode, 20.0f);
        b.burst(x, y);
        REQUIRE(b.frames_to_blast(600) > 0);
        return b.first(K::Blast)->params;
    };
    CHECK(heard(HearMode::Simulation, 0.0f, 0.0f).muffle_hz <
          heard(HearMode::Arcade, 0.0f, 0.0f).muffle_hz);
    // Across the view: x and y both run down it, x to the right, y to the left (core/iso.hpp).
    CHECK(heard(HearMode::Arcade, 300.0f, -300.0f).pan > 0.3f);
    CHECK(heard(HearMode::Arcade, -300.0f, 300.0f).pan < -0.3f);
    CHECK(std::abs(heard(HearMode::Arcade, 0.0f, 0.0f).pan) < 0.05f);
}

TEST_CASE("In ARCADE a blast is heard with its flash; in SIMULATION as late as its sound takes") {
    Battle arcade(HearMode::Arcade, 100.0f);
    arcade.burst(0.0f, 0.0f);
    CHECK(arcade.frames_to_blast(1) == 1);

    // The spec's table: 5,000 ft below, 4.1 s; 1,000 ft, 0.8 s.
    for (const auto& [feet, seconds] :
         {std::pair{500.0f, 0.4}, std::pair{1000.0f, 0.8}, std::pair{2000.0f, 1.6},
          std::pair{5000.0f, 4.1}, std::pair{10'000.0f, 8.2}}) {
        CAPTURE(feet);
        Battle b(HearMode::Simulation, feet / 50.0f);
        b.you().speed_u_s = 0.0f;
        b.burst(0.0f, 0.0f);
        const int frames = b.frames_to_blast(900);
        CHECK(std::abs(frames / 60.0 - seconds) < 0.08);
    }
}

TEST_CASE("The delay is to where you are now: flying away you hear it later, flying back sooner") {
    const auto frames = [](float speed) {
        Battle b(HearMode::Simulation, 20.0f);
        b.burst(600.0f, 0.0f);
        for (int i = 1; i < 900; ++i) {
            b.you().x += speed / 60.0f;
            b.frame();
            if (b.count(K::Blast) > 0) {
                return i;
            }
        }
        return -1;
    };
    const int still = frames(0.0f);
    CHECK(still == doctest::Approx(60.0 * std::hypot(600.0, 400.0) / 488.0).epsilon(0.02));
    CHECK(frames(-200.0f) > still * 5 / 4);
    CHECK(frames(200.0f) < still * 4 / 5);
    // Faster than its sound, you never hear it, and it isn't kept for ever.
    Battle b(HearMode::Simulation, 20.0f);
    b.burst(0.0f, 0.0f);
    for (int i = 0; i < 1200; ++i) {
        b.you().x += 700.0f / 60.0f;
        b.frame();
        REQUIRE(b.count(K::Blast) == 0);
    }
    CHECK(b.listen.waiting() == 0);
}

TEST_CASE("Every blast is heard once: several in a tick, several ticks in a frame, a frame with "
          "no tick") {
    Battle b;
    b.p.blast_voices = 24;
    b.burst(0.0f, 0.0f);
    b.burst(50.0f, 0.0f);
    b.step();
    b.burst(100.0f, 0.0f);
    b.step();
    b.step();
    b.plan();
    CHECK(b.count(K::Blast) == 3);
    b.plan(); // no tick since
    CHECK(b.count(K::Blast) == 0);
    b.frame();
    CHECK(b.count(K::Blast) == 0);
    CHECK(b.listen.blasts_playing() == 3);
}

TEST_CASE("On a joined client the host's blasts are heard once, at the tick shown; news standing "
          "still or coming in a rush loses none") {
    Battle b;
    b.newest = 200;
    b.burst(0.0f, 0.0f);
    b.frame();
    CHECK(b.count(K::Blast) == 1);
    // The host's news stands still: the clock shown with it, no events.
    for (int i = 0; i < 30; ++i) {
        b.collect();
        b.plan();
        CHECK(b.count(K::Blast) == 0);
    }
    CHECK(b.listen.blasts_playing() == 1); // and nothing was started afresh
    // Then 40 ticks at once, one bomb in each of five.
    b.newest = 260;
    for (int i = 0; i < 40; ++i) {
        if (i % 8 == 0) {
            b.burst(10.0f * static_cast<float>(i), 0.0f);
        }
        b.step();
    }
    b.plan();
    CHECK(b.count(K::Blast) == 5);
}

TEST_CASE(
    "Paused, or held on the death screen, a blast on its way waits, and comes when the battle "
    "goes on") {
    Battle b(HearMode::Simulation, 100.0f);
    b.burst(0.0f, 0.0f);
    for (int i = 0; i < 100; ++i) {
        b.frame();
        REQUIRE(b.count(K::Blast) == 0);
    }
    // Held: frames go by with no tick, for far longer than its sound takes.
    for (int i = 0; i < 1000; ++i) {
        b.plan();
        REQUIRE(b.count(K::Blast) == 0);
    }
    CHECK(b.listen.waiting() == 1);
    // On again: the rest of its way.
    const int rest = b.frames_to_blast(600);
    CHECK((100 + rest) / 60.0 == doctest::Approx(4.1).epsilon(0.03));
}

TEST_CASE("From the death screen's camera a blast is heard as from any other place, not muffled by "
          "a cockpit") {
    Battle b(HearMode::Simulation, 20.0f);
    b.burst(0.0f, 0.0f);
    REQUIRE(b.frames_to_blast(100) > 0);
    const float cockpit = b.first(K::Blast)->params.gain;
    Battle down(HearMode::Simulation, 20.0f);
    down.you().damage.going_down = true;
    down.burst(0.0f, 0.0f);
    REQUIRE(down.frames_to_blast(100) > 0);
    CHECK(down.first(K::Blast)->params.gain > 1.8f * cockpit);
}

TEST_CASE("A new battle, or none, stops every blast and rush, and forgets those on their way") {
    Battle b(HearMode::Simulation, 100.0f);
    b.burst(0.0f, 0.0f);
    b.bomb(0.0f, 0.0f, 90.0f);
    b.frame();
    CHECK(b.listen.waiting() == 1);
    CHECK(b.listen.rushes_playing() == 1);
    SUBCASE("the clock starts again") {
        b.tick = 0;
        b.w.bombs.clear();
        b.burst(20.0f, 0.0f); // the new battle's first
        b.frame();
        CHECK(b.count(K::Stop) == 1);
        CHECK(b.listen.rushes_playing() == 0);
        CHECK(b.listen.waiting() == 1); // the new one, and only it
        CHECK(b.frames_to_blast(600) > 200);
        CHECK(b.frames_to_blast(600) == -1);
    }
    SUBCASE("the title or the hangar") {
        b.out.clear();
        b.listen.stop_all(b.out);
        CHECK(b.count(K::Stop) == 1);
        CHECK(b.listen.waiting() == 0);
        CHECK(b.listen.rushes_playing() == 0);
        b.out.clear();
        b.listen.stop_all(b.out); // again: nothing to do
        CHECK(b.out.empty());
    }
}

TEST_CASE(
    "Sound Mode switched: blasts on their way still come one by one in their own time, and new "
    "ones by the new mode") {
    Battle b(HearMode::Simulation, 100.0f);
    b.you().speed_u_s = 0.0f;
    for (int i = 0; i < 3; ++i) {
        b.burst(0.0f, 0.0f);
        for (int t = 0; t < 30; ++t) {
            b.frame();
            REQUIRE(b.count(K::Blast) == 0);
        }
    }
    CHECK(b.listen.waiting() == 3);
    b.mode = HearMode::Arcade;
    b.frame();
    CHECK(b.count(K::Blast) == 0); // not all at once
    b.burst(0.0f, 0.0f);
    b.frame();
    CHECK(b.count(K::Blast) == 1); // ARCADE's own, with its flash
    int heard = 0;
    for (int t = 0; t < 400; ++t) {
        b.frame();
        CHECK(b.count(K::Blast) <= 1);
        heard += b.count(K::Blast);
    }
    CHECK(heard == 3);

    // The other way: one heard in ARCADE isn't heard again.
    Battle c(HearMode::Arcade, 100.0f);
    c.burst(0.0f, 0.0f);
    c.frame();
    CHECK(c.count(K::Blast) == 1);
    c.mode = HearMode::Simulation;
    CHECK(c.frames_to_blast(400) == -1);
}

TEST_CASE(
    "Up to blast_voices blasts at once: a louder one takes the place of the one with the least "
    "left, a quieter one waits for none") {
    Battle b;
    b.p.blast_voices = 3;
    b.burst(1500.0f, 0.0f);
    b.burst(300.0f, 0.0f);
    b.burst(0.0f, 0.0f);
    b.frame();
    CHECK(b.count(K::Blast) == 3);
    const int quietest = b.first(K::Blast)->slot; // the first given, the furthest
    b.burst(0.0f, 100.0f);
    b.frame();
    REQUIRE(b.count(K::Blast) == 1);
    CHECK(b.count(K::Stop) == 1);
    CHECK(b.first(K::Blast)->slot == quietest);
    b.burst(3000.0f, 0.0f);
    b.frame();
    CHECK(b.count(K::Blast) == 0);
    CHECK(b.listen.blasts_playing() == 3);
    // Died away, each gives its voice back.
    for (int i = 0; i < 400; ++i) {
        b.frame();
    }
    CHECK(b.listen.blasts_playing() == 0);
    b.p.blast_voices = 0;
    b.burst(0.0f, 0.0f);
    CHECK(b.frames_to_blast(5) == -1);
}

TEST_CASE("Which blasts are the loudest goes by the bomb's size too, not only how far off it is") {
    // One voice, a 20 lb and a 3,968 lb bomb at one place: whichever comes first, the big one is
    // heard, though both are sent at about one gain.
    const auto size_of = [](float weight_lb) { return blast_play(bomb_charge_g(weight_lb)).size; };
    REQUIRE(size_of(20.0f) == 0);
    REQUIRE(size_of(3968.0f) == kBlastSizes - 1);
    SUBCASE("the big one after the small: it takes its place") {
        Battle b;
        b.p.blast_voices = 1;
        b.burst(0.0f, 0.0f, 20.0f);
        b.burst(0.0f, 0.0f, 3968.0f);
        b.frame();
        REQUIRE(b.count(K::Blast) == 2);
        CHECK(b.out.back().size == kBlastSizes - 1);
        CHECK(b.count(K::Stop) == 1);
    }
    SUBCASE("even from further off, sent at half the small one's gain") {
        Battle b;
        b.p.blast_voices = 1;
        b.burst(0.0f, 0.0f, 20.0f);
        b.frame();
        const float small = b.first(K::Blast)->params.gain;
        b.burst(900.0f, 0.0f, 3968.0f);
        b.frame();
        REQUIRE(b.count(K::Blast) == 1);
        CHECK(b.first(K::Blast)->size == kBlastSizes - 1);
        CHECK(b.first(K::Blast)->params.gain < 0.6f * small); // (what's sent is as it was)
    }
    SUBCASE("the small one after the big, still roaring: it isn't cut off") {
        Battle b;
        b.p.blast_voices = 1;
        b.burst(300.0f, 0.0f, 3968.0f);
        b.frame();
        const float big = b.first(K::Blast)->params.gain;
        for (int t = 0; t < 60; ++t) { // a second into its five and a half
            b.frame();
        }
        b.burst(0.0f, 0.0f, 20.0f);
        b.frame();
        CHECK(b.count(K::Blast) == 0);
        CHECK(b.listen.blasts_playing() == 1);
        // Though by gain alone the small one, nearer, would have had it.
        Battle alone;
        alone.burst(0.0f, 0.0f, 20.0f);
        alone.frame();
        CHECK(alone.first(K::Blast)->params.gain > big);
    }
    SUBCASE("twelve small ones don't keep a big one out") {
        Battle b;
        for (int i = 0; i < 12; ++i) {
            b.burst(10.0f * static_cast<float>(i), 0.0f, 20.0f);
        }
        b.burst(500.0f, 0.0f, 3968.0f);
        b.frame();
        CHECK(b.count(K::Blast) == 13);
        CHECK(b.out.back().size == kBlastSizes - 1);
        CHECK(b.listen.blasts_playing() == 12);
    }
}

TEST_CASE("A stick's blasts: never the same variant twice running, every one of the four in time") {
    Battle b;
    std::set<int> seen;
    int last = -1;
    for (int i = 0; i < 60; ++i) {
        b.burst(0.0f, 0.0f);
        b.frame();
        const BlastAction* a = b.first(K::Blast);
        if (a == nullptr) {
            continue; // every voice busy with one as loud
        }
        CHECK(a->variant != last);
        last = a->variant;
        seen.insert(last);
        for (int t = 0; t < 30; ++t) {
            b.frame();
        }
    }
    CHECK(seen.size() == static_cast<std::size_t>(kBlastVariants));
}

TEST_CASE("A blast already playing follows you: quieter as you fly off, by small steps") {
    Battle b;
    b.burst(0.0f, 0.0f, 2000.0f);
    b.frame();
    float gain = b.first(K::Blast)->params.gain;
    const float start = gain;
    for (int i = 0; i < 120; ++i) {
        b.you().x += 200.0f / 60.0f;
        b.frame();
        if (const BlastAction* a = b.first(K::Set)) {
            CHECK(a->params.gain < gain);
            CHECK(a->params.gain > 0.9f * gain);
            gain = a->params.gain;
        }
    }
    CHECK(gain < 0.85f * start);
}

TEST_CASE("With the Explosions volume at 0 nothing plays, and what burst meanwhile isn't heard "
          "after") {
    Battle b(HearMode::Arcade, 20.0f);
    b.allowed = false;
    b.burst(0.0f, 0.0f);
    b.bomb(0.0f, 0.0f, 90.0f);
    b.frame();
    CHECK(b.out.empty());
    b.allowed = true;
    b.frame();
    CHECK(b.count(K::Blast) == 0);
    CHECK(b.count(K::Rush) == 1); // still falling: it's heard from here on
    b.allowed = false;
    b.frame();
    CHECK(b.count(K::Stop) == 1);
}

// ---- The falling rush ----

TEST_CASE("The rush is louder and higher the faster a bomb falls, and lower the heavier it is") {
    CHECK(rush_gain(kRushSpeed) == doctest::Approx(1.0f));
    CHECK(rush_gain(120.0f) < 0.25f);
    CHECK(rush_gain(0.0f) == 0.0f);
    CHECK(rush_gain(1e6f) == 2.0f);
    CHECK(rush_pitch(kRushSpeed, 500.0f) == doctest::Approx(1.0f));
    CHECK(rush_pitch(330.0f, 500.0f) > rush_pitch(200.0f, 500.0f));
    CHECK(rush_pitch(kRushSpeed, 4000.0f) < 0.8f);
    CHECK(rush_pitch(kRushSpeed, 20.0f) > 1.5f);
    // Its airspeed is a real bomb's from that height: 5,000 ft (100 u) down at 90 u/s^2 is 134 u/s
    // of height, 567 ft/s of fall, 387 mph.
    Bomb m;
    m.vz = -std::sqrt(2.0f * 90.0f * 100.0f);
    CHECK(bomb_air(m, 90.0f, 0.641f).speed == doctest::Approx(387.0f * 0.641f).epsilon(0.01));
    m.vz = -1000.0f;
    CHECK(bomb_air(m, 90.0f, 0.641f).speed == doctest::Approx(kBombTopSpeed));
    m.vz = 0.0f;
    m.vx = 100.0f;
    CHECK(bomb_air(m, 90.0f, 0.641f).speed == doctest::Approx(100.0f));
}

TEST_CASE("A falling bomb's rush comes in over half a second, follows it down, and stops as it "
          "bursts") {
    Battle b(HearMode::Arcade, 100.0f);
    b.bomb(0.0f, 40.0f, 97.5f).vx = 200.0f;
    b.you().speed_u_s = 200.0f;
    b.frame();
    REQUIRE(b.count(K::Rush) == 1);
    const int slot = b.first(K::Rush)->slot;
    CHECK(slot >= kMaxBlastVoices);
    CHECK(b.first(K::Rush)->params.gain == doctest::Approx(0.0f));
    CHECK(b.first(K::Rush)->from >= 0);
    CHECK(b.first(K::Rush)->from < kRushFrom);
    float gain = 0.0f;
    float pitch = 0.0f;
    float most_step = 0.0f;
    int ticks = 0;
    while (!b.w.bombs.empty()) {
        float gx = 0.0f;
        float gy = 0.0f;
        if (bomb_fall(b.w.bombs[0], b.rules.flight.gravity, gx, gy)) {
            b.w.bombs.clear();
            b.burst(gx, gy);
        }
        b.you().x += 200.0f / 60.0f;
        b.frame();
        ++ticks;
        CHECK(b.count(K::Rush) == 0);
        for (const BlastAction& a : b.out) {
            if (a.kind == K::Set && a.slot == slot) {
                most_step = std::max(most_step, a.params.gain - gain);
                gain = a.params.gain;
                CHECK(a.params.pitch > 0.2f);
                pitch = a.params.pitch;
            }
        }
        if (ticks == 6) {
            CHECK(gain < 0.1f); // a tenth of a second in, hardly there
        }
    }
    CHECK(ticks > 80); // 5,000 ft: a second and a half
    CHECK(gain > 0.0f);
    CHECK(pitch > 0.0f);
    CHECK(most_step < 0.12f); // no jump at any frame
    CHECK(b.count(K::Stop) == 1);
    CHECK(b.first(K::Stop)->slot == slot);
    CHECK(b.count(K::Blast) == 1);
    CHECK(b.listen.rushes_playing() == 0);
}

TEST_CASE("Your own bomb's rush sinks away from you; one falling to you grows, and rises in pitch "
          "until it has passed") {
    const SoundParams p;
    const Rules rules;
    const auto heard = [&](float z, float vz, float ear_z) {
        Bomb m;
        m.z = z;
        m.vz = vz;
        m.y = 30.0f;
        Ear ear;
        ear.from = HearFrom::Cockpit;
        ear.at.z = ear_z;
        Listener l;
        l.view_w = 640.0f;
        l.xf = make_view(to_screen(0.0f, 0.0f, ear_z), ear_z, 600.0f, 0.25f, 640, 360);
        return rush_heard(m, 500.0f, rules.flight.gravity, rules.scale.u_per_mph, ear, l, p);
    };
    // Yours from 5,000 ft, 0.7 s and 1.4 s down: further, and its pitch drawn down by Doppler.
    const float g = rules.flight.gravity;
    const VoiceParams own = heard(100.0f - 0.5f * g * 1.4f * 1.4f, -g * 1.4f, 100.0f);
    const float own_air = rush_pitch(bomb_air({0, 0, 0, 0, 0, -g * 1.4f}, g, 0.641f).speed, 500.0f);
    CHECK(own.pitch < own_air);
    // One from 5,000 ft over you.
    const VoiceParams far = heard(110.0f - 0.5f * g * 0.7f * 0.7f, -g * 0.7f, 10.0f);
    const VoiceParams near = heard(110.0f - 0.5f * g * 1.4f * 1.4f, -g * 1.4f, 10.0f);
    CHECK(near.gain > 3.0f * far.gain);
    CHECK(near.gain > 3.0f * own.gain);
    CHECK(near.pitch > own_air);
}

TEST_CASE("The nearest whistle_voices bombs rush, each voice staying with its own bomb") {
    Battle b(HearMode::Arcade, 20.0f);
    for (int i = 0; i < 9; ++i) {
        Bomb& m = b.bomb(60.0f * static_cast<float>(i), 0.0f, 20.0f, 250.0f, i);
        m.vz = -60.0f;
    }
    b.frame();
    CHECK(b.count(K::Rush) == b.p.whistle_voices);
    std::set<int> from;
    for (const BlastAction& a : b.out) {
        from.insert(a.from);
    }
    CHECK(from.size() == 6); // each from its own place in the noise
    // The nearest burst: the next nearest come in.
    b.w.bombs.erase(b.w.bombs.begin(), b.w.bombs.begin() + 2);
    b.frame();
    CHECK(b.count(K::Stop) == 2);
    CHECK(b.count(K::Rush) == 2);
    CHECK(b.listen.rushes_playing() == 6);
    // Their order in the list means nothing.
    std::reverse(b.w.bombs.begin(), b.w.bombs.end());
    b.frame();
    CHECK(b.count(K::Stop) == 0);
    CHECK(b.count(K::Rush) == 0);
    b.p.whistle_voices = 0;
    b.frame();
    CHECK(b.count(K::Stop) == 6);
}

TEST_CASE("Two bombs of one plane dropped the same tick keep their own voices") {
    Battle b(HearMode::Arcade, 60.0f);
    b.bomb(0.0f, -30.0f, 50.0f);
    b.bomb(0.0f, 30.0f, 50.0f);
    b.frame();
    CHECK(b.count(K::Rush) == 2);
    const float first_pan = b.out[0].params.pan;
    for (int i = 0; i < 30; ++i) {
        for (Bomb& m : b.w.bombs) {
            m.z -= 0.5f;
            m.vz = -30.0f;
        }
        std::swap(b.w.bombs[0], b.w.bombs[1]);
        b.frame();
        CHECK(b.count(K::Rush) == 0);
        CHECK(b.count(K::Stop) == 0);
        for (const BlastAction& a : b.out) {
            if (a.slot == kMaxBlastVoices) {
                CHECK((a.params.pan > 0.0f) == (first_pan > 0.0f));
            }
        }
    }
    b.w.bombs.pop_back();
    b.frame();
    CHECK(b.count(K::Stop) == 1);
    CHECK(b.listen.rushes_playing() == 1);
}

TEST_CASE("A rush the mixer dropped comes back once there's room; a blast doesn't") {
    Battle b(HearMode::Arcade, 20.0f);
    b.bomb(0.0f, 0.0f, 15.0f).vz = -50.0f;
    b.burst(0.0f, 0.0f);
    b.frame();
    const int rush = b.first(K::Rush)->slot;
    const int blast = b.first(K::Blast)->slot;
    b.listen.dropped(rush);
    b.listen.dropped(blast);
    CHECK(b.listen.rushes_playing() == 0);
    CHECK(b.listen.blasts_playing() == 0);
    b.room = 0;
    for (int i = 0; i < 120; ++i) {
        b.frame();
        REQUIRE(b.out.empty());
    }
    b.room = 5;
    b.frame();
    CHECK(b.count(K::Rush) == 1);
    CHECK(b.count(K::Blast) == 0);
    // Dropped again: not again within a second of coming back.
    b.listen.dropped(rush);
    int frames = 0;
    do {
        b.frame();
        ++frames;
    } while (b.count(K::Rush) == 0 && frames < 200);
    CHECK(frames == static_cast<int>(kBackAgainTicks));
}

TEST_CASE("A rush that comes back comes in over half a second again, not in mid-noise at full "
          "loudness") {
    Battle b(HearMode::Arcade, 20.0f);
    b.bomb(0.0f, 0.0f, 15.0f).vz = -50.0f;
    b.frame();
    const int slot = b.first(K::Rush)->slot;
    float full = 0.0f;
    for (int i = 0; i < 40; ++i) {
        b.frame();
        for (const BlastAction& a : b.out) {
            full = a.params.gain;
        }
    }
    REQUIRE(full > 0.02f);
    b.listen.dropped(slot);
    b.room = 0;
    b.frame();
    REQUIRE(b.out.empty());
    b.room = 1;
    b.frame();
    REQUIRE(b.count(K::Rush) == 1);
    CHECK(b.first(K::Rush)->params.gain == doctest::Approx(0.0f));
    float gain = 0.0f;
    float most_step = 0.0f;
    for (int i = 1; i <= 40; ++i) {
        b.frame();
        for (const BlastAction& a : b.out) {
            CHECK(a.kind == K::Set);
            most_step = std::max(most_step, a.params.gain - gain);
            gain = a.params.gain;
        }
        if (i == 6) {
            CHECK(gain < 0.12f * full); // a tenth of a second on, hardly there
        }
    }
    CHECK(gain == doctest::Approx(full).epsilon(0.02)); // (the bomb hangs still: as loud as before)
    CHECK(most_step < 0.08f * full);
}

TEST_CASE(
    "Two dropped rushes and one free place: the nearest comes back, the other waits; and what "
    "starts that frame has the place first") {
    Battle b(HearMode::Arcade, 20.0f);
    b.bomb(300.0f, 0.0f, 15.0f, 500.0f, 1).vz = -50.0f;
    b.bomb(0.0f, 0.0f, 15.0f, 500.0f, 2).vz = -50.0f;
    b.frame();
    REQUIRE(b.count(K::Rush) == 2);
    const int near_slot = b.out[0].slot; // (the nearest first)
    const int far_slot = b.out[1].slot;
    b.listen.dropped(near_slot);
    b.listen.dropped(far_slot);
    SUBCASE("one place") {
        b.room = 1;
        b.frame();
        REQUIRE(b.count(K::Rush) == 1);
        CHECK(b.first(K::Rush)->slot == near_slot);
        // Its place taken, the mixer says none is left.
        b.room = 0;
        for (int i = 0; i < 30; ++i) {
            b.frame();
            REQUIRE(b.count(K::Rush) == 0);
        }
        b.room = 1;
        b.frame();
        REQUIRE(b.count(K::Rush) == 1);
        CHECK(b.first(K::Rush)->slot == far_slot);
    }
    SUBCASE("one place, and a blast") {
        b.room = 1;
        b.burst(0.0f, 0.0f);
        b.frame();
        CHECK(b.count(K::Blast) == 1);
        CHECK(b.count(K::Rush) == 0);
        CHECK(b.listen.rushes_playing() == 0);
    }
    SUBCASE("one place, and a bomb nearer still, just let go") {
        b.room = 1;
        for (Bomb& m : b.w.bombs) {
            m.z = 8.0f; // (a rush keeps a quarter's lead in the ranking, dropped or not)
        }
        b.bomb(0.0f, 0.0f, 19.0f, 500.0f, 3);
        b.frame();
        REQUIRE(b.count(K::Rush) == 1);
        CHECK(b.first(K::Rush)->slot != near_slot);
        CHECK(b.first(K::Rush)->slot != far_slot);
    }
    SUBCASE("room for both: one a tick, as the engines, guns and hits come back") {
        b.room = 10;
        b.frame();
        CHECK(b.count(K::Rush) == 1);
        b.plan(); // the same tick
        CHECK(b.count(K::Rush) == 0);
        b.frame();
        CHECK(b.count(K::Rush) == 1);
        CHECK(b.listen.rushes_playing() == 2);
    }
}

TEST_CASE(
    "While an engine waits for a voice no dropped rush comes back; a bomb just let go is still "
    "heard") {
    Battle b(HearMode::Arcade, 20.0f);
    b.bomb(0.0f, 0.0f, 15.0f, 500.0f, 1).vz = -50.0f;
    b.frame();
    b.listen.dropped(b.first(K::Rush)->slot);
    b.room = 10;
    b.engines_waiting = true;
    for (int i = 0; i < 90; ++i) {
        b.frame();
        REQUIRE(b.out.empty());
    }
    b.bomb(50.0f, 0.0f, 15.0f, 500.0f, 2);
    b.frame();
    CHECK(b.count(K::Rush) == 1);
    b.engines_waiting = false;
    b.frame();
    CHECK(b.count(K::Rush) == 1);
    CHECK(b.listen.rushes_playing() == 2);
}

TEST_CASE("Bombs never change the battle: the world is only read") {
    Battle b;
    b.bomb(0.0f, 0.0f, 15.0f);
    b.burst(0.0f, 0.0f);
    const World before = b.w;
    b.collect();
    b.plan();
    CHECK(b.w.bombs == before.bombs);
    CHECK(b.w.events.size() == before.events.size());
    CHECK(b.w.tick == before.tick);
}

// ---- Crashes (step 2) ----

TEST_CASE(
    "A plane reaching the ground is heard once, as its crash site appears, however it was lost; "
    "one that left or got home isn't") {
    for (const Outcome how : {Outcome::Crashed, Outcome::ShotDown, Outcome::PilotKilled}) {
        Battle b;
        const int i = b.plane(PlaneId::Bf109E3, 200.0f, 0.0f);
        b.frame();
        CHECK(b.count(K::Crash) == 0);
        b.land(i, how);
        b.frame();
        REQUIRE(b.count(K::Crash) == 1);
        CHECK(b.first(K::Crash)->slot < kMaxBlastVoices);
        CHECK(b.first(K::Crash)->plan.count > 0);
        for (int t = 0; t < 20; ++t) {
            b.frame();
            CHECK(b.count(K::Crash) == 0);
        }
    }
    for (const Outcome how : {Outcome::LeftArea, Outcome::ReturnedHome}) {
        Battle b;
        const int i = b.plane(PlaneId::Bf109E3, 200.0f, 0.0f);
        b.land(i, how);
        b.frame();
        CHECK(b.count(K::Crash) == 0);
    }
    // Lost in the air: no crash site, no crash.
    Battle b;
    const int i = b.plane(PlaneId::Bf109E3, 200.0f, 0.0f, 50.0f);
    b.w.bodies[static_cast<std::size_t>(i)].outcome = Outcome::ShotDown;
    b.frame();
    CHECK(b.count(K::Crash) == 0);
}

TEST_CASE("Several crashes in a tick, and several ticks in a frame, as a joined client catches up: "
          "each heard once") {
    Battle b;
    b.newest = 400;
    b.p.blast_voices = 24;
    std::vector<int> all;
    for (int i = 0; i < 6; ++i) {
        all.push_back(b.plane(PlaneId::Bf109E3, 60.0f * static_cast<float>(i), 100.0f));
    }
    b.frame();
    b.land(all[0]);
    b.land(all[1]);
    b.step();
    b.step();
    b.land(all[2]);
    b.step();
    for (int t = 0; t < 30; ++t) {
        if (t == 7) {
            b.land(all[3]);
        }
        b.step();
    }
    b.plan();
    CHECK(b.count(K::Crash) == 4);
    // A plane that joins the battle where one crashed isn't its crash again.
    b.w.bodies[static_cast<std::size_t>(all[0])].outcome = Outcome::Flying;
    b.w.bodies[static_cast<std::size_t>(all[0])].z = 80.0f;
    b.frame();
    CHECK(b.count(K::Crash) == 0);
}

TEST_CASE("Another plane's crash is as loud, as dull, as far across and as late as a blast there") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        Battle blast(mode, 60.0f);
        blast.burst(700.0f, -400.0f);
        const int as_blast = blast.frames_to_blast(900);
        const VoiceParams from = blast.first(K::Blast)->params;
        Battle crash(mode, 60.0f);
        const int i = crash.plane(PlaneId::He111B2, 700.0f, -400.0f);
        crash.land(i);
        int frames = 1;
        while (crash.frame(), crash.count(K::Crash) == 0) {
            REQUIRE(++frames < 900);
        }
        CHECK(frames == as_blast);
        const VoiceParams heard = crash.first(K::Crash)->params;
        CHECK(heard.pan == from.pan);
        CHECK(heard.muffle_hz == from.muffle_hz);
        const float own = blast_play(bomb_charge_g(500.0f)).gain;
        CHECK(heard.gain == doctest::Approx(from.gain / own * crash.p.crashes / crash.p.blasts));
    }
    // And never from 15,000 ft up.
    Battle high(HearMode::Arcade, 300.0f);
    high.land(high.plane(PlaneId::He111B2, 0.0f, 0.0f));
    high.frame();
    CHECK(high.count(K::Crash) == 0);
}

TEST_CASE(
    "Your own crash: at once in either Sound Mode, in the middle, clear, at one level wherever the "
    "view goes") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        Battle b(mode, 1.0f);
        const int mate = b.plane(PlaneId::Spitfire1, 3000.0f, 2000.0f, 80.0f);
        b.frame();
        b.land(0);
        b.frame();
        REQUIRE(b.count(K::Crash) == 1);
        const BlastAction a = *b.first(K::Crash);
        CHECK(a.slot == kOwnCrashSlot);
        CHECK(a.params.gain == b.p.own_crash);
        CHECK(a.params.pan == 0.0f);
        CHECK(a.params.muffle_hz == kOpenHz);
        CHECK(b.listen.own_crash_playing());
        // A game that goes on: the view leaves for a teammate far off. The crash plays on as it
        // was, to its end.
        std::swap(b.w.bodies[0], b.w.bodies[static_cast<std::size_t>(mate)]);
        b.before = b.w.bodies;
        b.me = mate;
        int ticks = 0;
        while (b.listen.own_crash_playing()) {
            b.frame();
            for (const BlastAction& x : b.out) {
                CHECK((x.slot != kOwnCrashSlot || x.kind == K::Stop));
            }
            REQUIRE(++ticks < 600);
        }
        CHECK(ticks == doctest::Approx(a.plan.frames / 800.0 + 15).epsilon(0.02));
    }
}

TEST_CASE(
    "Your crash takes one of the blast_voices, gives none back while it plays, and nothing takes "
    "its place") {
    Battle b(HearMode::Arcade, 1.0f);
    b.p.blast_voices = 4;
    for (int i = 0; i < 4; ++i) {
        b.burst(100.0f * static_cast<float>(i), 0.0f, 2000.0f);
    }
    b.frame();
    CHECK(b.listen.blasts_playing() == 4);
    b.land(0);
    b.frame();
    CHECK(b.count(K::Crash) == 1);
    CHECK(b.count(K::Stop) == 1); // the quietest of them, the furthest
    CHECK(b.listen.blasts_playing() == 3);
    // A dozen big bombs on top of you: they take each other's places, never your crash's.
    for (int i = 0; i < 12; ++i) {
        b.burst(0.0f, 0.0f, 3968.0f);
        b.frame();
        CHECK(b.listen.own_crash_playing());
        CHECK(b.listen.blasts_playing() <= 3);
        for (const BlastAction& a : b.out) {
            CHECK(a.slot != kOwnCrashSlot);
        }
    }
}

TEST_CASE("Which crashes and blasts are heard goes by how loud each really is") {
    Battle b;
    b.p.blast_voices = 1;
    b.burst(0.0f, 0.0f, 20.0f);
    b.frame();
    b.land(b.plane(PlaneId::He111B2, 300.0f, 0.0f)); // a big bomber over a 20 lb bomb
    b.frame();
    CHECK(b.count(K::Crash) == 1);
    CHECK(b.count(K::Stop) == 1);
    b.land(b.plane(PlaneId::P12E, 0.0f, 0.0f)); // and not the lightest fighter over the bomber
    b.frame();
    CHECK(b.count(K::Crash) == 0);
}

TEST_CASE("Two planes colliding in the air are heard from there; you and one, at once and clear") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        Battle b(mode, 100.0f);
        b.you().speed_u_s = 0.0f;
        const int one = b.plane(PlaneId::Bf109E3, 976.0f, 0.0f, 100.0f);
        const int two = b.plane(PlaneId::Spitfire1, 980.0f, 0.0f, 100.0f);
        b.frame();
        b.collide(one, two);
        int frames = 1;
        while (b.frame(), b.count(K::Crash) == 0) {
            REQUIRE(++frames < 300);
        }
        // Level with you: 980 u, 2 s in SIMULATION.
        CHECK(std::abs(frames - (mode == HearMode::Simulation ? 121 : 1)) <= 1);
        CHECK(b.first(K::Crash)->params.gain < 0.5f * b.p.collisions);
        CHECK(b.first(K::Crash)->slot != kOwnCrashSlot);
        for (const auto& [who, by] : {std::pair{0, two}, std::pair{two, 0}}) {
            b.collide(who, by);
            b.frame();
            REQUIRE(b.count(K::Crash) == 1);
            CHECK(b.first(K::Crash)->params.gain == b.p.own_collision);
            CHECK(b.first(K::Crash)->params.muffle_hz == kOpenHz);
        }
        // Both broken: the event names one, you're the other.
        b.w.bodies[static_cast<std::size_t>(one)].x = 5.0f;
        b.before = b.w.bodies;
        Event e;
        e.kind = EventKind::Collision;
        e.who = -1;
        e.by = one;
        e.x = 2.5f;
        e.z = 100.0f;
        b.w.events.push_back(e);
        b.frame();
        REQUIRE(b.count(K::Crash) == 1);
        CHECK(b.first(K::Crash)->params.gain == b.p.own_collision);
    }
}

TEST_CASE(
    "A new battle that hasn't ticked yet stops your crash, and forgets the crashes on their way") {
    Battle b(HearMode::Simulation, 1.0f);
    const int far = b.plane(PlaneId::Bf109E3, 1500.0f, 0.0f);
    b.land(0);
    b.land(far);
    b.frame();
    CHECK(b.listen.own_crash_playing());
    CHECK(b.listen.waiting() == 1);
    // The death screen: frames with no tick. It plays on, and what's on its way waits.
    for (int i = 0; i < 300; ++i) {
        b.plan();
        REQUIRE(b.out.empty());
    }
    CHECK(b.listen.waiting() == 1);
    // The new battle's opening: its clock from the start, no tick yet.
    b.tick = 0;
    b.plan();
    REQUIRE(b.count(K::Stop) == 1);
    CHECK(b.first(K::Stop)->slot == kOwnCrashSlot);
    CHECK(b.listen.waiting() == 0);
    CHECK_FALSE(b.listen.own_crash_playing());
}

TEST_CASE("With the Explosions volume at 0 no crash plays, yours neither; dropped, yours is gone") {
    Battle b(HearMode::Arcade, 1.0f);
    b.allowed = false;
    b.frame();
    b.land(0);
    b.frame();
    CHECK(b.out.empty());
    Battle c(HearMode::Arcade, 1.0f);
    c.frame();
    c.land(0);
    c.frame();
    CHECK(c.listen.own_crash_playing());
    c.listen.dropped(kOwnCrashSlot);
    CHECK_FALSE(c.listen.own_crash_playing());
    c.frame();
    CHECK(c.out.empty());
}

TEST_CASE("Someone else's collision is never yours, however late its news and wherever you are") {
    Battle b(HearMode::Arcade, 100.0f);
    const int one = b.plane(PlaneId::Bf109E3, 900.0f, 0.0f, 100.0f);
    b.frame();
    // Both broke; the other has gone from the battle, and you're the only one else flying.
    Event e;
    e.kind = EventKind::Collision;
    e.who = -1;
    e.by = one;
    e.x = 903.0f;
    e.z = 100.0f;
    b.w.events.push_back(e);
    b.frame();
    REQUIRE(b.count(K::Crash) == 1);
    CHECK(b.first(K::Crash)->params.gain < 0.5f * b.p.own_collision); // 900 u off, as it is
    CHECK(b.first(K::Crash)->params.muffle_hz < kOpenHz);
    // Nor when a hitch let the one named fly on, so the other would have been where you are now.
    b.w.bodies[static_cast<std::size_t>(one)].x = 1806.0f;
    b.before = b.w.bodies;
    b.w.events.push_back(e);
    b.frame();
    if (const BlastAction* c = b.first(K::Crash)) {
        CHECK(c->params.gain < 0.5f * b.p.own_collision);
    }
    // And yours, when it's you that was there.
    b.w.bodies[static_cast<std::size_t>(one)].x = 5.0f;
    b.before = b.w.bodies;
    e.x = 2.5f;
    b.w.events.push_back(e);
    b.frame();
    REQUIRE(b.count(K::Crash) == 1);
    CHECK(b.first(K::Crash)->params.gain == b.p.own_collision);
}

TEST_CASE(
    "With every voice busy a long slide keeps its voice through its loudest, and gives it up once "
    "it's dying away") {
    // The Gladiator's shallow crash is at its loudest up to 1.6 s in. A blast half as loud as it is
    // (6 dB down), by where it bursts:
    const auto loud_of = [](const BlastAction& a, float level) { return a.params.gain * level; };
    const auto small_at = [&](float x) {
        Battle r;
        r.burst(x, 0.0f, 20.0f);
        r.frame();
        REQUIRE(r.count(K::Blast) == 1);
        const BlastAction& a = *r.first(K::Blast);
        return loud_of(a, blast_level(a.size));
    };
    const auto battle = [&](int ticks_in) {
        Battle b;
        REQUIRE(b.p.blast_voices == 12);
        const int i = b.plane(PlaneId::Gladiator1, 300.0f, 0.0f);
        b.w.bodies[static_cast<std::size_t>(i)].pitch_deg = -5.0f;
        b.before = b.w.bodies;
        b.land(i);
        b.frame();
        REQUIRE(b.count(K::Crash) == 1);
        const int slot = b.first(K::Crash)->slot;
        const float crash = loud_of(*b.first(K::Crash),
                                    static_cast<float>(b.first(K::Crash)->plan.level) / 65'536.0f);
        float x = 100.0f;
        while (x < 1500.0f && small_at(x) > crash * 0.5f) {
            x += 10.0f;
        }
        REQUIRE(small_at(x) > crash * 0.4f);
        for (int t = 1; t < ticks_in; ++t) {
            b.frame();
        }
        // Eleven big bombs right by you, then that one more.
        for (int k = 0; k < 11; ++k) {
            b.burst(0.0f, 0.0f, 3968.0f);
        }
        b.frame();
        REQUIRE(b.listen.blasts_playing() == 12);
        b.burst(x, 0.0f, 20.0f);
        b.frame();
        for (const BlastAction& a : b.out) {
            if (a.kind == K::Stop && a.slot == slot) {
                return false;
            }
        }
        return true;
    };
    CHECK(battle(30));
    CHECK(battle(96));        // 1.6 s in
    CHECK(battle(120));       // 2 s, still sliding
    CHECK_FALSE(battle(225)); // only the last bits left
}

TEST_CASE(
    "A second crash of yours while the first still rings: the first fades, the second plays, and "
    "nothing takes its place either") {
    Battle b(HearMode::Arcade, 1.0f);
    b.newest = 400; // a game that goes on
    b.frame();
    b.land(0);
    b.frame();
    REQUIRE(b.count(K::Crash) == 1);
    const CrashPlan first = b.first(K::Crash)->plan;
    for (int t = 0; t < 40; ++t) {
        b.frame();
    }
    // Back in the air, and down again.
    b.you().outcome = Outcome::Flying;
    b.you().z = 1.0f;
    b.frame();
    CHECK(b.listen.own_crash_playing());
    b.land(0);
    b.frame();
    REQUIRE(b.count(K::Crash) == 1);
    REQUIRE(b.count(K::Stop) == 1);
    CHECK(b.out[0].kind == K::Stop); // in that order, in the one place
    CHECK(b.out[0].slot == kOwnCrashSlot);
    CHECK(b.first(K::Crash)->slot == kOwnCrashSlot);
    CHECK_FALSE(b.first(K::Crash)->plan == first);
    // Its own length from here, whatever was left of the first's.
    const int length = b.first(K::Crash)->plan.frames / 800;
    for (int t = 0; t < length; ++t) {
        if (t % 5 == 0) {
            b.burst(0.0f, 0.0f, 3968.0f);
        }
        b.frame();
        REQUIRE(b.listen.own_crash_playing());
    }
}

namespace {

// A heavy flak gun of `n`'s in the battle, `u` along and across from you; and one of its shells
// bursting.
int heavy_gun(Battle& b, Nation n, float x, float y) {
    FlakGun g;
    g.kind = FlakKind::Heavy;
    g.nation = n;
    g.x = x;
    g.y = y;
    b.w.flak.guns.push_back(g);
    return static_cast<int>(b.w.flak.guns.size()) - 1;
}
void shell_bursts(Battle& b, int gun, float x, float y, float z) {
    Event e;
    e.kind = EventKind::FlakBurst;
    e.who = gun;
    e.x = x;
    e.y = y;
    e.z = z;
    e.damage = 16.0f;
    b.w.events.push_back(e);
}

} // namespace

TEST_CASE(
    "A heavy flak shell's burst is heard from where it is in the air, by whose gun fired it") {
    Battle b(HearMode::Arcade, 100.0f);
    const int de = heavy_gun(b, Nation::Germany, 0.0f, 100.0f);
    const int uk = heavy_gun(b, Nation::UK, 0.0f, 100.0f);
    shell_bursts(b, de, 0.0f, 0.0f, 100.0f);
    b.frame();
    REQUIRE(b.count(K::Burst) == 1);
    const BlastAction close = *b.first(K::Burst);
    CHECK(close.size == flak_shell_of(Nation::Germany));
    CHECK(close.params.gain > 0.85f); // right by you, a decibel either way
    CHECK(close.params.gain < 1.15f);
    CHECK(close.params.muffle_hz >= kOpenHz); // and it cracks
    CHECK(close.level == 1.0f);
    CHECK(close.length > kSampleRate / 2);
    CHECK(close.length < kSampleRate * 7 / 10);
    // 8 u of height over you is 400 ft: 160 u off, as its events are drawn.
    shell_bursts(b, uk, 0.0f, 0.0f, 108.0f);
    b.frame();
    REQUIRE(b.count(K::Burst) == 1);
    CHECK(b.first(K::Burst)->size == flak_shell_of(Nation::UK));
    CHECK(b.first(K::Burst)->params.gain == doctest::Approx(400.0f / 560.0f).epsilon(0.13));
    CHECK(b.first(K::Burst)->level < 1.0f);
    // A mile off it only thuds.
    shell_bursts(b, de, 2304.0f, 0.0f, 100.0f);
    b.frame();
    REQUIRE(b.count(K::Burst) == 1);
    CHECK(b.first(K::Burst)->params.muffle_hz < 700.0f);
    CHECK(b.first(K::Burst)->params.pan > 0.5f);
    // A gun that's not there any more: the field's nation, never a wild shell.
    b.w.flak.nation = Nation::Japan;
    shell_bursts(b, 999, 0.0f, 0.0f, 100.0f);
    b.frame();
    REQUIRE(b.count(K::Burst) == 1);
    CHECK(b.first(K::Burst)->size == flak_shell_of(Nation::Japan));
    // None with the volume at 0, and none kept for later.
    b.allowed = false;
    shell_bursts(b, de, 0.0f, 0.0f, 100.0f);
    b.frame();
    b.allowed = true;
    b.frame();
    CHECK(b.count(K::Burst) == 0);
}

TEST_CASE(
    "In SIMULATION a flak burst comes when its sound does; its gun's fire, a gun's, at once") {
    Battle b(HearMode::Simulation, 20.0f);
    const int gun = heavy_gun(b, Nation::Germany, 300.0f, 0.0f);
    shell_bursts(b, gun, 976.0f, 0.0f, 20.0f); // two seconds away at 488 u/s
    b.w.flak.guns[0].since_fired_s = 0.0f;
    b.frame();
    CHECK(b.count(K::Fire) == 1);
    CHECK(b.count(K::Burst) == 0);
    b.w.flak.guns[0].since_fired_s = 1.0f;
    int frames = 1;
    while (b.count(K::Burst) == 0 && frames < 300) {
        b.frame();
        ++frames;
    }
    CHECK(frames >= 119);
    CHECK(frames <= 122);
    CHECK(b.first(K::Burst)->params.muffle_hz < 1200.0f); // through the canopy too
}

TEST_CASE(
    "A heavy gun's own fire is heard only low and near, once a shot, and never the same twice "
    "running") {
    const auto at = [](float height_u, float x) {
        Battle b(HearMode::Arcade, height_u);
        heavy_gun(b, Nation::US, x, 0.0f);
        b.w.flak.guns[0].since_fired_s = 0.0f;
        b.frame();
        const BlastAction* a = b.first(K::Fire);
        return a != nullptr ? a->params.gain : 0.0f;
    };
    CHECK(at(2.0f, 0.0f) > 0.35f);
    CHECK(at(20.0f, 0.0f) > 0.15f); // 1,000 ft up
    CHECK(at(20.0f, 0.0f) < at(10.0f, 0.0f));
    CHECK(at(46.0f, 0.0f) == 0.0f);   // 2,300 ft up
    CHECK(at(2.0f, 1000.0f) == 0.0f); // or as far across
    CHECK(flak_near(0.0f, SoundParams{}) == 1.0f);
    CHECK(flak_near(450.0f, SoundParams{}) == 1.0f);
    CHECK(flak_near(675.0f, SoundParams{}) == doctest::Approx(0.5f));
    CHECK(flak_near(900.0f, SoundParams{}) == 0.0f);

    Battle b(HearMode::Arcade, 4.0f);
    heavy_gun(b, Nation::US, 30.0f, 0.0f);
    int last = -1;
    int last_burst = -1;
    for (int shot = 0; shot < 30; ++shot) {
        shell_bursts(b, 0, 40.0f, 0.0f, 4.0f);
        b.w.flak.guns[0].since_fired_s = 0.0f;
        b.frame();
        REQUIRE(b.count(K::Fire) == 1);
        REQUIRE(b.count(K::Burst) == 1);
        CHECK(b.first(K::Fire)->variant != last);
        CHECK(b.first(K::Burst)->variant != last_burst);
        CHECK(b.first(K::Fire)->variant < kFlakFireVariants);
        CHECK(b.first(K::Burst)->variant < kBurstVariants);
        last = b.first(K::Fire)->variant;
        last_burst = b.first(K::Burst)->variant;
        for (int t = 1; t < 60; ++t) {
            b.w.flak.guns[0].since_fired_s = static_cast<float>(t) * kTickSeconds;
            b.frame();
            CHECK(b.count(K::Fire) == 0); // once a shot
        }
        CHECK(b.listen.blasts_playing() == 0); // each gives its voice back
    }
    // A light gun's fire isn't this listener's.
    b.w.flak.guns[0].kind = FlakKind::Cannon;
    b.w.flak.guns[0].since_fired_s = 0.0f;
    b.frame();
    CHECK(b.count(K::Fire) == 0);
}

TEST_CASE("Flak bursts are among the twelve blasts, the loudest first by how loud each still is") {
    Battle b(HearMode::Arcade, 20.0f);
    const int gun = heavy_gun(b, Nation::Germany, 4000.0f, 0.0f);
    for (int k = 0; k < 12; ++k) {
        b.burst(0.0f, 0.0f, 2000.0f);
    }
    b.frame();
    CHECK(b.listen.blasts_playing() == 12);
    // A mile off: under every bomb's. By you: over the ones dying away, one gives way.
    shell_bursts(b, gun, 2304.0f, 0.0f, 20.0f);
    b.frame();
    CHECK(b.count(K::Burst) == 0);
    for (int t = 0; t < 120; ++t) {
        b.frame();
    }
    shell_bursts(b, gun, 20.0f, 0.0f, 20.0f);
    b.frame();
    CHECK(b.count(K::Burst) == 1);
    CHECK(b.count(K::Stop) == 1);
    CHECK(b.listen.blasts_playing() == 12);
    // And each tells the mixer how loud it is: a big bomb's more than the shell's.
    Battle c;
    c.burst(0.0f, 0.0f, 2000.0f);
    c.frame();
    REQUIRE(c.count(K::Blast) == 1);
    CHECK(c.first(K::Blast)->level > 1.3f);
    CHECK(c.first(K::Blast)->full == 0);
    CHECK(c.first(K::Blast)->length > 3 * kSampleRate);
    c.land(c.plane(PlaneId::P51D, 50.0f, 0.0f));
    c.frame();
    REQUIRE(c.count(K::Crash) == 1);
    CHECK(c.first(K::Crash)->full > 0);
    CHECK(c.first(K::Crash)->length == c.first(K::Crash)->plan.frames);
    CHECK(c.first(K::Crash)->level < 1.0f);
}

namespace {

// Two or three players' planes on a host, each in level flight, and what the last of them hears of
// the first two seats' collision (or of seats `one` and `other`), with the news `delay` ticks each
// way: how loud each collision is, and whose plane they're told apart by.
std::vector<float> collisions_heard(int seats, int one, int other, int delay, bool lose) {
    Rules rules;
    World w;
    for (int s = 0; s < seats; ++s) {
        rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    const std::uint32_t all = (1u << static_cast<unsigned>(seats)) - 1u;
    start_seats(w, rules, seats, all);
    w.match.rules.friendly_fire = FriendlyFire::All;
    for (int s = 0; s < seats; ++s) {
        Body& b = w.bodies[static_cast<std::size_t>(s)];
        b.x = 3000.0f + 900.0f * static_cast<float>(s);
        b.y = 3000.0f;
        b.z = 60.0f;
        b.heading_deg = 0.0f;
    }
    const int you = seats - 1;
    HostSync host(seats);
    ClientSync player;
    GameStart start;
    start.seed = 5;
    start.occupied = all;
    start.rules = w.match.rules;
    start.fits = rules.fits;
    Rules theirs;
    add_fits(theirs, start);
    player.start(start, you, theirs);
    BlastListen listen;
    const SoundParams p;
    std::vector<std::pair<int, std::vector<std::uint8_t>>> down;
    std::vector<std::pair<int, std::vector<std::uint8_t>>> up;
    std::vector<float> heard;
    int collided = 0;
    int sent = 0;
    std::vector<Body> before;
    const auto arrive = [](auto& way, int now, auto&& take) {
        for (std::size_t i = 0; i < way.size();) {
            if (way[i].first > now) {
                ++i;
                continue;
            }
            const std::vector<std::uint8_t> m = way[i].second;
            way.erase(way.begin() + static_cast<std::ptrdiff_t>(i));
            take(m);
        }
    };
    for (int t = 0; t < 420; ++t) {
        if (t == 150) { // head on, half a second apart
            Body& a = w.bodies[static_cast<std::size_t>(one)];
            Body& b = w.bodies[static_cast<std::size_t>(other)];
            a.heading_deg = 90.0f;
            b = a;
            b.heading_deg = 270.0f;
            b.x = a.x + 2.0f * a.speed_u_s;
            b.y = a.y + 2.0f;
        }
        const Inputs in = player.tick(InputCommand{}, theirs);
        up.push_back({t + delay, encode(in)});
        arrive(up, t, [&](const std::vector<std::uint8_t>& m) {
            Inputs got;
            REQUIRE(decode(m, got));
            host.inputs(you, got);
        });
        step(w, host.commands(InputCommand{}), rules);
        host.stepped(w);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::Collision) {
                ++collided;
                CHECK(e.who == -1); // both broke: the event names the lower seat
                CHECK(e.by == one);
            }
        }
        if (!w.events.empty()) {
            down.push_back({t + delay, encode(HostSync::events(w))});
        }
        if (HostSync::snapshot_tick(w.tick, 30.0f)) {
            const auto m = encode(host.snapshot(w, you));
            if (!lose || ++sent % 5 != 0) {
                down.push_back({t + delay + (lose ? sent % 3 : 0), m});
            }
        }
        arrive(down, t, [&](const std::vector<std::uint8_t>& m) {
            Snapshot s;
            TickEvents e;
            if (msg_kind(m) == MsgKind::Snapshot && decode(m, s)) {
                player.on_snapshot(s, theirs);
            } else if (msg_kind(m) == MsgKind::Events && decode(m, e)) {
                player.on_events(e);
            }
        });
        World seen = player.world();
        const auto mine = static_cast<std::size_t>(you);
        seen.bodies[mine] = player.drawn_own(); // as main.cpp has it
        const GunClocks clocks =
            GunClocks::client(player.sequence(), player.newest(), player.shown());
        listen.collect(seen, before, clocks, {you, 20.0f, 50.0f, 20.0f, {}});
        before = seen.bodies;
        Listener l;
        l.you = you;
        l.eye = you;
        const Body& b = seen.bodies[mine];
        l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        std::vector<BlastAction> out;
        listen.plan(seen.bodies, {}, clocks, l, p, {}, true, 40, false, out);
        for (const BlastAction& a : out) {
            if (a.kind == K::Crash && a.slot != kOwnCrashSlot) {
                heard.push_back(a.params.gain);
            }
        }
    }
    CHECK(collided == 1);
    return heard;
}

} // namespace

TEST_CASE(
    "Two players collide and both break: the higher seat, on another PC, hears it as its own") {
    const SoundParams p;
    for (const int delay : {1, 5, 9, 15}) { // up to half a second there and back
        for (const bool lose : {false, true}) {
            CAPTURE(delay);
            CAPTURE(lose);
            const std::vector<float> heard = collisions_heard(2, 0, 1, delay, lose);
            REQUIRE(heard.size() == 1);
            CHECK(heard[0] == p.own_collision);
        }
    }
}

TEST_CASE("Two others collide and both break: a third player doesn't hear it as theirs") {
    const SoundParams p;
    for (const int delay : {1, 9}) {
        CAPTURE(delay);
        const std::vector<float> heard = collisions_heard(3, 0, 1, delay, true);
        REQUIRE(heard.size() == 1);
        CHECK(heard[0] < p.own_collision);
        CHECK(heard[0] < p.collisions); // as far off as it was
    }
    // The higher of two seats, neither the host's: named or not, it's the player's own.
    const std::vector<float> heard = collisions_heard(3, 1, 2, 9, true);
    REQUIRE(heard.size() == 1);
    CHECK(heard[0] == p.own_collision);
}
