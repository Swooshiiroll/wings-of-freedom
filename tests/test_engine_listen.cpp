#include "core/engine_listen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "core/iso.hpp"
#include "core/mixer.hpp"
#include "core/net_play.hpp"
#include "core/net_sync.hpp"
#include "core/seats.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// An engine loop written at 3,000 rpm (a jet's with an idle share), standing in for every
// family's recipe.
Recipe engine_recipe(std::int32_t idle = 0) {
    Recipe r;
    r.loop = true;
    r.length = kSampleRate;
    r.rpm = 3000;
    r.idle = idle;
    RecipeVoice v;
    v.wave = Wave::Noise;
    r.voices.push_back(v);
    return r;
}

// A plane in level flight.
Body flying(PlaneId type, float x, float y, float z, float heading_deg, float speed_u_s) {
    Body b;
    b.type = static_cast<std::uint8_t>(type);
    b.x = x;
    b.y = y;
    b.z = z;
    b.heading_deg = heading_deg;
    b.speed_u_s = speed_u_s;
    b.throttle = 1.0f;
    return b;
}

// The engines as a front end has them: the plan, carried out on a voice per slot.
struct Rig {
    Rules rules;
    std::vector<Body> bodies;
    Recipe recipe = engine_recipe();
    EngineRecipes recipes;
    SoundParams p;
    HearMode mode = HearMode::Arcade; // Options > Audio's Sound Mode
    EngineListen listen;
    std::array<bool, kEngineSlots> on{};
    std::array<int, kEngineSlots> body{};
    std::array<VoiceParams, kEngineSlots> heard{};
    std::array<EngineAction, kEngineSlots> started{}; // each voice's Start
    std::uint32_t tick = 0;                           // the world's, for the revs
    std::uint32_t own = 0;                            // your own, in a `joined` game
    bool joined = false;
    int room = 0; // the mixer's free voices
    RevsParams revs;

    Rig() {
        recipes.recipe.fill(&recipe);
        body.fill(-1);
    }

    // Your plane `you`, and the view following body `eye`, 640 view pixels wide.
    [[nodiscard]] Listener listener(int eye, int you = 0) const {
        const Body& b = bodies[static_cast<std::size_t>(eye)];
        Listener l;
        l.you = you;
        l.eye = eye;
        l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        l.mode = mode;
        return l;
    }

    std::vector<EngineAction> plan(const Listener& l) {
        std::vector<EngineAction> out;
        listen.plan(bodies, rules, l, recipes, p, out,
                    joined ? RevsClocks::client(own, tick) : RevsClocks::world(tick), revs, room);
        carry_out(out);
        return out;
    }

    // A frame with the view following `eye` (your plane, 0, unless you watch someone else).
    std::vector<EngineAction> frame(int eye = 0, int you = 0) { return plan(listener(eye, you)); }

    void carry_out(const std::vector<EngineAction>& out) {
        for (const EngineAction& a : out) {
            const auto s = static_cast<std::size_t>(a.slot);
            switch (a.kind) {
            case EngineAction::Kind::Start:
                CHECK_FALSE(on[s]); // never over a voice still playing
                on[s] = true;
                body[s] = a.body;
                heard[s] = a.params;
                started[s] = a;
                break;
            case EngineAction::Kind::Set:
                CHECK(on[s]);
                CHECK(body[s] == a.body);
                heard[s] = a.params;
                break;
            case EngineAction::Kind::Stop:
                CHECK(on[s]);
                on[s] = false;
                body[s] = -1;
                break;
            }
        }
    }

    // The slot playing body `b`'s engine, or -1.
    [[nodiscard]] int slot_of(int b) const {
        for (std::size_t s = 0; s < body.size(); ++s) {
            if (on[s] && body[s] == b) {
                return static_cast<int>(s);
            }
        }
        return -1;
    }

    [[nodiscard]] const VoiceParams& of(int b) const {
        return heard[static_cast<std::size_t>(slot_of(b))];
    }

    [[nodiscard]] int playing() const {
        return static_cast<int>(std::count(on.begin(), on.end(), true));
    }
};

int count_kind(const std::vector<EngineAction>& out, EngineAction::Kind k, int body = -1);

// Frames a tick apart until `body`'s voice is let go; how many, or -1 within `most`.
int until_let_go(Rig& rig, int body, int most = 600) {
    for (int t = 1; t <= most; ++t) {
        ++rig.tick;
        if (count_kind(rig.frame(), EngineAction::Kind::Stop, body) > 0) {
            return t;
        }
    }
    return -1;
}

int count_kind(const std::vector<EngineAction>& out, EngineAction::Kind k, int body) {
    return static_cast<int>(std::count_if(out.begin(), out.end(), [&](const EngineAction& a) {
        return a.kind == k && (body < 0 || a.body == body);
    }));
}

} // namespace

TEST_CASE("A plane is heard moving at its airspeed along its flight path") {
    const SoundParams p; // height_factor 20
    Body b = flying(PlaneId::Spitfire9, 10.0f, 20.0f, 100.0f, 90.0f, 300.0f);
    SoundPoint s = body_point(b, p);
    CHECK(s.x == 10.0f);
    CHECK(s.y == 20.0f);
    CHECK(s.z == 100.0f);
    CHECK(s.vx == doctest::Approx(300.0f));
    CHECK(s.vy == doctest::Approx(0.0f).epsilon(0.001));
    CHECK(s.vz == doctest::Approx(0.0f));

    // A climb: its airspeed's up part, given in u of height (each counts 20 across), so the
    // listener hears 150 u/s of it, not the squeezed height it gains.
    b.pitch_deg = 30.0f;
    s = body_point(b, p);
    CHECK(s.vx == doctest::Approx(300.0f * std::cos(30.0f * 3.14159265f / 180.0f)));
    CHECK(s.vz == doctest::Approx(150.0f / 20.0f));
    CHECK(s.vz * p.height_factor == doctest::Approx(150.0f));

    // Stalled and sinking: it falls at its own rate, wherever the nose is.
    b.sinking = true;
    b.climb_u_s = -50.0f;
    CHECK(body_point(b, p).vz == doctest::Approx(-50.0f / 20.0f));

    // Going down: along its course and dive, whatever it faces.
    Body down = flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 90.0f, 200.0f);
    down.damage.going_down = true;
    down.damage.course_deg = 180.0f;
    down.damage.dive_deg = -90.0f;
    s = body_point(down, p);
    CHECK(std::abs(s.vx) < 0.01f);
    CHECK(std::abs(s.vy) < 0.01f);
    CHECK(s.vz == doctest::Approx(-200.0f / 20.0f));

    // A plane on the ground is still.
    down.outcome = Outcome::Crashed;
    s = body_point(down, p);
    CHECK(s.vx == 0.0f);
    CHECK(s.vy == 0.0f);
    CHECK(s.vz == 0.0f);
}

TEST_CASE("An engine is heard while its plane flies with it running") {
    Body b = flying(PlaneId::Hurricane1, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f);
    CHECK(engine_running(b));
    b.damage.going_down = true; // a wing gone, the engine still turning
    CHECK(engine_running(b));
    b.engine_on = false; // shot out, burned out, out of fuel
    CHECK_FALSE(engine_running(b));
    b.engine_on = true;
    for (const Outcome o : {Outcome::Crashed, Outcome::LeftArea, Outcome::ReturnedHome,
                            Outcome::ShotDown, Outcome::PilotKilled}) {
        b.outcome = o;
        CHECK_FALSE(engine_running(b));
    }
}

TEST_CASE("A plane sounds with its own fit's engine, an enemy with its type's as built") {
    Rules rules;
    const int merlin66 = rules.add_fit(Fit{PlaneId::Spitfire9, outfit_with(FitPart::Engine, 1)});
    Body yours = new_plane(rules, PlaneId::Spitfire9, 0.0f, 0.0f, 0.0f, merlin66);
    CHECK(std::string(body_engine(yours, rules).engine) == "MERLIN 66");
    Body stock = new_plane(rules, PlaneId::Spitfire9, 0.0f, 0.0f, 0.0f);
    CHECK(std::string(body_engine(stock, rules).engine) == "MERLIN 61");
    // A fit of another type isn't this plane's: its own as built.
    Body other = new_plane(rules, PlaneId::Hurricane1, 0.0f, 0.0f, 0.0f);
    other.fit = static_cast<std::int8_t>(merlin66);
    CHECK(body_engine(other, rules) == engine_sound(PlaneId::Hurricane1, Outfit{}));
    // A twin's two engines.
    const Body mossie = new_plane(rules, PlaneId::Mosquito6, 0.0f, 0.0f, 0.0f);
    CHECK(body_engine(mossie, rules).engines == 2);
}

TEST_CASE("Your own engine is the bed: own_engine loud, centred, following the throttle") {
    const SoundParams p; // own_engine 0.4
    const Recipe piston = engine_recipe();
    Body b = flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 250.0f);
    const EngineTune tune = engine_tune(engine_sound(PlaneId::Spitfire9, Outfit{}), piston, 0.0f);
    VoiceParams v = own_engine_heard(b, tune, piston, p);
    CHECK(v.gain == doctest::Approx(0.4f));
    CHECK(v.pan == 0.0f);
    CHECK(v.pitch == 1.0f); // no Doppler from the cockpit
    CHECK(v.muffle_hz == kOpenHz);
    CHECK(v.engine == tune);
    CHECK(v.rpm == doctest::Approx(1.0f)); // full throttle: as written
    b.throttle = 0.0f;
    CHECK(own_engine_heard(b, tune, piston, p).rpm == doctest::Approx(500.0f / 3000.0f));
    b.throttle = 0.5f;
    CHECK(own_engine_heard(b, tune, piston, p).rpm == doctest::Approx(engine_share(0.5f, 0.0f)));
    // The jet idles at its recipe's share.
    const Recipe jet = engine_recipe(q16_of_micros(600'000));
    b.throttle = 0.0f;
    CHECK(own_engine_heard(b, tune, jet, p).rpm == doctest::Approx(0.6f).epsilon(0.001));
    SoundParams loud = p;
    loud.own_engine = 1.0f;
    CHECK(own_engine_heard(b, tune, piston, loud).gain == 1.0f);
}

TEST_CASE("Another plane pans by its place on the view, falls off with distance and height, "
          "and its pitch moves by Doppler") {
    const SoundParams p; // falloff 400, height_factor 20, pan_edge 0.8
    const Recipe r = engine_recipe();
    const EngineTune tune;
    const SoundPoint at{0.0f, 0.0f, 100.0f};
    const ViewXf xf = make_view(to_screen(0.0f, 0.0f, 100.0f), 100.0f, 600.0f, 0.25f, 640, 360);
    const auto heard = [&](float x, float y, float z, float heading, float speed) {
        return engine_heard(flying(PlaneId::Spitfire9, x, y, z, heading, speed), at, xf, 640.0f,
                            tune, r, p);
    };
    // 400 u east: half as loud, to the right; as far west, as far to the left.
    const VoiceParams east = heard(400.0f, 0.0f, 100.0f, 0.0f, 0.0f);
    const VoiceParams west = heard(-400.0f, 0.0f, 100.0f, 0.0f, 0.0f);
    CHECK(east.gain == doctest::Approx(0.5f));
    CHECK(east.pan > 0.5f);
    CHECK(west.pan == doctest::Approx(-east.pan).epsilon(0.02));
    CHECK(west.gain == doctest::Approx(0.5f));
    // 20 u above (400 u, height counting 20 times): as quiet, and in the middle across.
    const VoiceParams above = heard(0.0f, 0.0f, 120.0f, 0.0f, 0.0f);
    CHECK(above.gain == doctest::Approx(0.5f));
    CHECK(std::abs(above.pan) < 0.01f);
    // Out of range: nothing.
    CHECK(heard(7000.0f, 0.0f, 100.0f, 0.0f, 0.0f).gain == 0.0f);
    // Coming at you from the east (heading west) it's higher; going away, lower.
    CHECK(heard(400.0f, 0.0f, 100.0f, 270.0f, 250.0f).pitch > 1.1f);
    CHECK(heard(400.0f, 0.0f, 100.0f, 90.0f, 250.0f).pitch < 0.9f);
    CHECK(heard(400.0f, 0.0f, 100.0f, 0.0f, 250.0f).pitch == doctest::Approx(1.0f));
    // Its rpm share is its own throttle's.
    Body slow = flying(PlaneId::Spitfire9, 400.0f, 0.0f, 100.0f, 0.0f, 100.0f);
    slow.throttle = 0.0f;
    CHECK(engine_heard(slow, at, xf, 640.0f, tune, r, p).rpm == doctest::Approx(500.0f / 3000.0f));
}

TEST_CASE("A voice's settings are sent again only when they've moved enough") {
    VoiceParams a;
    a.gain = 0.5f;
    VoiceParams b = a;
    CHECK_FALSE(worth_sending(a, b));
    b.gain = 0.505f; // 1%
    CHECK_FALSE(worth_sending(a, b));
    b.gain = 0.52f; // 4%
    CHECK(worth_sending(a, b));
    b = a;
    b.pan = 0.005f;
    CHECK_FALSE(worth_sending(a, b));
    b.pan = 0.02f;
    CHECK(worth_sending(a, b));
    b = a;
    b.pitch = 1.0005f;
    CHECK_FALSE(worth_sending(a, b));
    b.pitch = 1.003f;
    CHECK(worth_sending(a, b));
    b = a;
    b.rpm = 0.99f;
    CHECK(worth_sending(a, b));
    b = a;
    b.engine.detune = 262;
    CHECK(worth_sending(a, b)); // any change of tune
    b = a;
    b.muffle_hz = 5000.0f;
    CHECK(worth_sending(a, b));
}

TEST_CASE("The planes heard are the nearest, at most a cap, the same every time") {
    SoundParams p; // range 6000
    std::vector<Body> bodies;
    bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    // Planes 1..12 at 900, 800, ... 100... u: in no particular order.
    for (const float d : {900.0f, 300.0f, 1200.0f, 100.0f, 700.0f, 500.0f, 1100.0f, 200.0f, 1000.0f,
                          400.0f, 600.0f, 800.0f}) {
        bodies.push_back(flying(PlaneId::Bf109E3, d, 0.0f, 100.0f, 0.0f, 200.0f));
    }
    std::vector<HeardRank> scratch;
    std::vector<int> out;
    const SoundPoint at{0.0f, 0.0f, 100.0f};
    choose_heard(bodies, 0, at, {}, 4, p, scratch, out);
    CHECK(out == std::vector<int>{4, 8, 2, 10}); // 100, 200, 300, 400 u
    choose_heard(bodies, 0, at, {}, 0, p, scratch, out);
    CHECK(out.empty());
    // The listener's own plane is never among them; nor a stopped engine, a crashed plane or one
    // out of range.
    bodies[4].engine_on = false;
    bodies[8].outcome = Outcome::Crashed;
    bodies[2].x = 6500.0f;
    choose_heard(bodies, 0, at, {}, 3, p, scratch, out);
    CHECK(out == std::vector<int>{10, 6, 11}); // 400, 500, 600 u
    // Two at the same distance: the lower body first.
    bodies[11].x = 500.0f;
    choose_heard(bodies, 0, at, {}, 3, p, scratch, out);
    CHECK(out == std::vector<int>{10, 6, 11});
    // A plane heard keeps its voice against one a little nearer, but not one much nearer.
    std::vector<Body> two;
    two.push_back(bodies[0]);
    two.push_back(flying(PlaneId::Bf109E3, 520.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    two.push_back(flying(PlaneId::Bf109E3, 500.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    const std::array<int, 1> was{1};
    choose_heard(two, 0, at, was, 1, p, scratch, out);
    CHECK(out == std::vector<int>{1});
    two[2].x = 300.0f;
    choose_heard(two, 0, at, was, 1, p, scratch, out);
    CHECK(out == std::vector<int>{2});
    // Never heard yet and barely audible: not started.
    p.falloff_u = 1.0f;
    two[1].x = 2000.0f; // 1 / 2001: under kStartGain
    two[2].x = 100.0f;  // 1 / 101: over it
    choose_heard(two, 0, at, {}, 1, p, scratch, out);
    CHECK(out == std::vector<int>{2});
    two[2].x = 3000.0f;
    choose_heard(two, 0, at, {}, 2, p, scratch, out);
    CHECK(out.empty());
    choose_heard(two, 0, at, was, 2, p, scratch, out); // a heard one is kept while it's in range
    CHECK(out == std::vector<int>{1});
}

TEST_CASE("A fly-past: its engine starts, pans left to right, swells and fades, and its Doppler "
          "falls as it passes; your own engine sits under it") {
    Rig rig;
    // You, holding still at 5,000 ft; a Bf 109 crossing your nose from left to right at 250 u/s
    // (390 mph), 40 u ahead, at your height.
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f));
    rig.bodies.push_back(flying(PlaneId::Bf109E3, -1500.0f, 40.0f, 100.0f, 90.0f, 250.0f));
    std::vector<EngineAction> out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Start) == 2);
    REQUIRE(rig.slot_of(0) >= 0);
    REQUIRE(rig.slot_of(1) >= 0);
    // Yours: the bed, from the cockpit, as its own engine plays the recipe.
    const VoiceParams bed = rig.of(0);
    CHECK(bed.gain == doctest::Approx(0.4f));
    CHECK(bed.pan == 0.0f);
    CHECK(bed.pitch == 1.0f);
    CHECK(bed.rpm == doctest::Approx(1.0f));
    CHECK(bed.engine ==
          engine_tune(engine_sound(PlaneId::Spitfire9, Outfit{}), rig.recipe, rig.p.twin_detune));
    // Its: far off to the left, coming closer.
    CHECK(rig.of(1).pan < -0.7f);
    CHECK(rig.of(1).pitch > 1.2f);
    CHECK(rig.of(1).gain == doctest::Approx(400.0f / (400.0f + 1500.5f)).epsilon(0.01));
    CHECK(rig.of(1).engine ==
          engine_tune(engine_sound(PlaneId::Bf109E3, Outfit{}), rig.recipe, rig.p.twin_detune));
    for (const EngineAction& a : out) {
        if (a.kind == EngineAction::Kind::Start) {
            const EngineFamily f =
                body_engine(rig.bodies[static_cast<std::size_t>(a.body)], rig.rules).family;
            CHECK(a.family == f);
            CHECK(a.recipe == rig.recipes.key_of(f));
        }
    }
    CHECK(out[0].seed != out[1].seed); // two engines don't hiss in step

    // 12 s at 60 frames a second, from 1,500 u left to 1,500 u right.
    float last_pan = rig.of(1).pan;
    float loudest = 0.0f;
    float loudest_x = 0.0f;
    int sets = 0;
    for (int f = 1; f <= 720; ++f) {
        rig.bodies[1].x += 250.0f / 60.0f;
        out = rig.frame();
        CHECK(count_kind(out, EngineAction::Kind::Start) == 0);
        CHECK(count_kind(out, EngineAction::Kind::Stop) == 0);
        CHECK(count_kind(out, EngineAction::Kind::Set, 0) == 0); // the bed hasn't moved
        sets += count_kind(out, EngineAction::Kind::Set);
        const VoiceParams& v = rig.of(1);
        CHECK(v.pan >= last_pan); // only ever further right
        last_pan = v.pan;
        if (v.gain > loudest) {
            loudest = v.gain;
            loudest_x = rig.bodies[1].x;
        }
        const float x = rig.bodies[1].x;
        if (x < -100.0f) {
            CHECK(v.pitch > 1.0f); // closing
        } else if (x > 100.0f) {
            CHECK(v.pitch < 1.0f); // parting
        }
    }
    CHECK(last_pan > 0.7f);
    CHECK(loudest == doctest::Approx(400.0f / 440.0f).epsilon(0.03)); // 40 u off at its closest
    CHECK(std::abs(loudest_x) < 60.0f);                               // (sent when it has moved 2%)
    CHECK(rig.of(1).gain < 0.25f);
    CHECK(rig.of(1).pitch < 0.85f);
    CHECK(sets <= 720); // at most one a frame for it, none for the bed

    // Nothing moves: nothing is sent.
    CHECK(rig.frame().empty());

    // Your throttle closed: the bed falls to the rev counter's idle, a sixth.
    rig.bodies[0].throttle = 0.0f;
    out = rig.frame();
    REQUIRE(count_kind(out, EngineAction::Kind::Set, 0) == 1);
    CHECK(rig.of(0).rpm == doctest::Approx(500.0f / 3000.0f));
    // Its throttle too.
    rig.bodies[1].throttle = 0.5f;
    out = rig.frame();
    REQUIRE(count_kind(out, EngineAction::Kind::Set, 1) == 1);
    CHECK(rig.of(1).rpm == doctest::Approx(engine_share(0.5f, 0.0f)));

    // Its engine shot out: heard dying (#410), on its recipe, and then its voice is let go, once.
    rig.bodies[1].engine_on = false;
    rig.bodies[1].damage.engine = 0.0f;
    ++rig.tick;
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 0);
    REQUIRE(count_kind(out, EngineAction::Kind::Set, 1) == 1);
    CHECK(rig.of(1).model[0].faults.end == EngineEnd::ShotOut);
    CHECK(rig.of(1).rpm == doctest::Approx(engine_share(0.5f, 0.0f))); // from the revs it had
    CHECK(until_let_go(rig, 1) == (1200 + kEndTailMs) * kTicksPerSecond / 1000 + 1);
    CHECK(rig.slot_of(1) < 0);
    CHECK(rig.frame().empty());

    // Your plane crashes: the bed goes too.
    rig.bodies[0].outcome = Outcome::Crashed;
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 0) == 1);
    CHECK(rig.playing() == 0);
}

TEST_CASE("A big wave: only the nearest engine_voices are heard, with your own") {
    Rig rig;
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    for (int i = 0; i < 30; ++i) {
        // 30 enemies from 3,100 u in to 200 u, each 100 u nearer.
        rig.bodies.push_back(flying(PlaneId::Bf109E3, 3100.0f - 100.0f * static_cast<float>(i),
                                    300.0f, 100.0f, 180.0f, 200.0f));
    }
    std::vector<EngineAction> out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Start) == 9);
    CHECK(rig.playing() == 9);
    CHECK(rig.slot_of(0) >= 0);
    for (int b = 23; b <= 30; ++b) {
        CHECK(rig.slot_of(b) >= 0); // the nearest 8
    }
    // Fewer heard: the farthest heard go.
    rig.p.engine_voices = 2;
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop) == 6);
    CHECK(rig.slot_of(29) >= 0);
    CHECK(rig.slot_of(30) >= 0);
    CHECK(rig.slot_of(28) < 0);
    // The same world planned again gives the same voices.
    Rig again;
    again.bodies = rig.bodies;
    again.p.engine_voices = 2;
    const std::vector<EngineAction> first = again.frame();
    REQUIRE(first.size() == 3);
    for (const EngineAction& a : first) {
        CHECK(again.slot_of(a.body) >= 0);
        CHECK((a.body == 0 || a.body == 29 || a.body == 30));
    }
}

TEST_CASE("A voice starts again when its plane's engine or recipe changes, and stops when the "
          "plane's gone") {
    Rig rig;
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Hurricane1, 300.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    (void)rig.frame();
    const int slot = rig.slot_of(1);
    REQUIRE(slot >= 0);
    // Another plane in that body (a respawn in another type): its engine, started afresh.
    rig.bodies[1].type = static_cast<std::uint8_t>(PlaneId::Bf109E3);
    std::vector<EngineAction> out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Start, 1) == 1);
    CHECK(rig.slot_of(1) >= 0);
    // Its family's recipe changed (read again): started on the new one.
    rig.recipes.generation[static_cast<std::size_t>(EngineFamily::Db60x)]++;
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Start, 1) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Stop, 0) == 0); // the Merlin plays on
    // Its family's recipe gone: engine-default plays it.
    rig.recipes.recipe[static_cast<std::size_t>(EngineFamily::Db60x)] = nullptr;
    out = rig.frame();
    REQUIRE(count_kind(out, EngineAction::Kind::Start, 1) == 1);
    for (const EngineAction& a : out) {
        if (a.kind == EngineAction::Kind::Start) {
            CHECK(a.recipe == kFallbackRecipe);
            CHECK(a.family == EngineFamily::Db60x);
        }
    }
    // No recipe at all: silent.
    rig.recipes.recipe[kFallbackRecipe] = nullptr;
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 1);
    CHECK(rig.slot_of(1) < 0);
    CHECK(rig.frame().empty());
    // The world made afresh with fewer planes: the one gone is let go.
    rig.recipes.recipe.fill(&rig.recipe);
    (void)rig.frame();
    REQUIRE(rig.slot_of(1) >= 0);
    rig.bodies.resize(1);
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 1);
    CHECK(rig.playing() == 1);
    // No flight: everything stops.
    out.clear();
    rig.listen.stop_all(out);
    rig.carry_out(out);
    CHECK(rig.playing() == 0);
    CHECK(rig.listen.voices()[0].on == false);
}

TEST_CASE("You hear from your cockpit while the view follows your plane flying, its engine the bed "
          "while it runs, and from the camera at any other time") {
    const SoundParams p;
    std::vector<Body> bodies;
    bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    bodies.push_back(flying(PlaneId::Hurricane1, 400.0f, 300.0f, 120.0f, 90.0f, 250.0f));
    const auto ear = [&](int eye) {
        Listener l;
        l.you = 0;
        l.eye = eye;
        return ear_of(bodies, l, p);
    };
    const auto hears_from = [](const Ear& e, const SoundPoint& s) {
        return e.at.x == s.x && e.at.y == s.y && e.at.z == s.z && e.at.vx == s.vx &&
               e.at.vy == s.vy && e.at.vz == s.vz;
    };

    // Flying with your engine running: your cockpit, your engine the bed.
    Ear e = ear(0);
    CHECK(e.from == HearFrom::Cockpit);
    CHECK(e.bed == 0);
    CHECK(hears_from(e, body_point(bodies[0], p)));
    // Your engine stopped while you still fly (out of fuel, shot out or burnt out): gliding, still
    // your cockpit (owner, 2026-12-19), with no bed; heard from your plane as before.
    bodies[0].engine_on = false;
    bodies[0].pitch_deg = -10.0f;
    e = ear(0);
    CHECK(e.from == HearFrom::Cockpit);
    CHECK(e.bed == -1);
    CHECK(hears_from(e, body_point(bodies[0], p)));
    // Going down (core/damage.cpp's go_down stops the engine with it): the camera, riding down
    // with your plane along its fall, and no bed.
    bodies[0].damage.going_down = true;
    bodies[0].damage.course_deg = 0.0f;
    bodies[0].damage.dive_deg = -45.0f;
    e = ear(0);
    CHECK(e.from == HearFrom::Camera);
    CHECK(e.bed == -1);
    CHECK(hears_from(e, body_point(bodies[0], p)));
    CHECK(e.at.vz < 0.0f);
    // The fall decides, not the engine: going down is the camera's even were it still turning.
    bodies[0].engine_on = true;
    CHECK(ear(0).from == HearFrom::Camera);
    CHECK(ear(0).bed == -1);
    bodies[0].engine_on = false;
    // Down in singleplayer: the camera on your plane where it fell, still.
    bodies[0].outcome = Outcome::Crashed;
    e = ear(0);
    CHECK(e.from == HearFrom::Camera);
    CHECK(e.bed == -1);
    CHECK(hears_from(e, SoundPoint{0.0f, 0.0f, 100.0f}));
    // Landed at base in co-op (home over the line, its engine still on): the camera on your plane
    // where it came home, still.
    bodies[0] = flying(PlaneId::Spitfire9, 50.0f, -4.0f, 30.0f, 180.0f, 200.0f);
    bodies[0].outcome = Outcome::ReturnedHome;
    e = ear(0);
    CHECK(e.from == HearFrom::Camera);
    CHECK(e.bed == -1);
    CHECK(hears_from(e, SoundPoint{50.0f, -4.0f, 30.0f}));
    // Down and watching a teammate: the camera riding with them, at their place and speed.
    bodies[0].outcome = Outcome::Crashed;
    e = ear(1);
    CHECK(e.from == HearFrom::Camera);
    CHECK(e.bed == -1);
    CHECK(hears_from(e, body_point(bodies[1], p)));
    CHECK(e.at.vx == doctest::Approx(250.0f));
    // The view on another plane is always the camera, whatever your own does.
    bodies[0].outcome = Outcome::Flying;
    bodies[0].engine_on = true;
    CHECK(ear(1).from == HearFrom::Camera);
    CHECK(ear(1).bed == -1);
    // The view following no plane: nothing is heard.
    CHECK(ear(-1).from == HearFrom::Nowhere);
    CHECK(ear(2).from == HearFrom::Nowhere);
}

TEST_CASE("Watching a teammate: no bed; their engine is heard from the camera at full loudness, "
          "and every other plane by its pan, falloff and Doppler from the camera") {
    Rig rig;
    rig.p.own_engine = 1.5f; // the bed's gain: not the watched plane's
    // You, down; your teammate 2,000 u east flying north at 200 u/s; an enemy 400 u ahead of them
    // coming at them head-on at 250 u/s; another 150 u west of them, near nothing of yours.
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies[0].outcome = Outcome::Crashed;
    rig.bodies.push_back(flying(PlaneId::Hurricane1, 2000.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Bf109E3, 2000.0f, 400.0f, 100.0f, 180.0f, 250.0f));
    rig.bodies.push_back(flying(PlaneId::Bf109E3, 1850.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    const Listener watching = rig.listener(1);
    std::vector<EngineAction> out = rig.plan(watching);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 3);
    CHECK(rig.slot_of(0) < 0); // your wreck: nothing
    REQUIRE(rig.slot_of(1) >= 0);
    REQUIRE(rig.slot_of(2) >= 0);
    REQUIRE(rig.slot_of(3) >= 0);
    const SoundPoint camera = body_point(rig.bodies[1], rig.p);

    // The teammate: like any other plane from the camera riding with them, so at full loudness
    // (not own_engine's), by its place on the view, and with no Doppler (they move together).
    const VoiceParams& mate = rig.of(1);
    CHECK(mate.gain == 1.0f);
    CHECK(mate.pitch == 1.0f);
    CHECK(mate.pan == doctest::Approx(sound_pan(watching.xf.at(2000.0f, 0.0f, 100.0f).x,
                                                watching.view_w, rig.p)));
    CHECK(std::abs(mate.pan) < 0.01f); // the view is on it
    CHECK(mate.engine ==
          engine_tune(engine_sound(PlaneId::Hurricane1, Outfit{}), rig.recipe, rig.p.twin_detune));

    // Head-on, 400 u from the camera: half as loud, and its pitch up by both closing speeds (the
    // camera's 200 u/s at the teammate's speed and its own 250), Doppler at half strength.
    const VoiceParams& ahead = rig.of(2);
    CHECK(ahead.gain == doctest::Approx(0.5f));
    CHECK(ahead.pitch == doctest::Approx((488.0f + 100.0f) / (488.0f - 125.0f)).epsilon(0.002));
    CHECK(ahead.pitch ==
          doctest::Approx(doppler_ratio(camera, body_point(rig.bodies[2], rig.p), rig.p)));
    // 150 u west of the camera (1,850 u from your wreck): measured from the camera, and to the
    // left on the view.
    const VoiceParams& west = rig.of(3);
    CHECK(west.gain == doctest::Approx(400.0f / 550.0f));
    CHECK(west.pan < -0.4f);
    CHECK(west.pan == doctest::Approx(sound_pan(watching.xf.at(1850.0f, 0.0f, 100.0f).x,
                                                watching.view_w, rig.p)));
    CHECK(west.pitch ==
          doctest::Approx(doppler_ratio(camera, body_point(rig.bodies[3], rig.p), rig.p)));

    // The watched plane pans by where the view draws it: with the view 100 u east of it, it's
    // heard to the left, still at full loudness.
    Listener shifted = watching;
    shifted.xf = make_view(to_screen(2100.0f, 0.0f, 100.0f), 100.0f, 600.0f, 0.25f, 640, 360);
    out = rig.plan(shifted);
    CHECK(count_kind(out, EngineAction::Kind::Set, 1) == 1);
    CHECK(rig.of(1).pan < -0.3f);
    CHECK(rig.of(1).pan == doctest::Approx(sound_pan(shifted.xf.at(2000.0f, 0.0f, 100.0f).x,
                                                     shifted.view_w, rig.p)));
    CHECK(rig.of(1).gain == 1.0f);

    // From the camera the watched plane is one of engine_voices, the loudest: with one, only it.
    rig.p.engine_voices = 1;
    out = rig.frame(1);
    CHECK(count_kind(out, EngineAction::Kind::Stop) == 2);
    CHECK(rig.playing() == 1);
    CHECK(rig.slot_of(1) >= 0);

    // No plane to listen from: nothing.
    Listener none;
    (void)rig.plan(none);
    CHECK(rig.playing() == 0);
}

TEST_CASE("In another seat (body 2), your own plane is the bed; body 0, another player's, is heard "
          "by distance like any other plane") {
    Rig rig;
    // The leader (another player) 400 u east of you, an enemy 800 u west, and you, body 2.
    rig.bodies.push_back(flying(PlaneId::Hurricane1, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Bf109E3, -800.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    const Ear e = ear_of(rig.bodies, rig.listener(2, 2), rig.p);
    CHECK(e.from == HearFrom::Cockpit);
    CHECK(e.bed == 2);
    CHECK(e.at.x == 0.0f);

    std::vector<EngineAction> out = rig.frame(2, 2);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 3);
    REQUIRE(rig.slot_of(0) >= 0);
    REQUIRE(rig.slot_of(1) >= 0);
    REQUIRE(rig.slot_of(2) >= 0);
    // Yours, body 2: the bed, own_engine loud, centred, your Spitfire IX's engine.
    CHECK(rig.of(2).gain == doctest::Approx(0.4f));
    CHECK(rig.of(2).pan == 0.0f);
    CHECK(rig.of(2).pitch == 1.0f);
    CHECK(rig.of(2).engine ==
          engine_tune(engine_sound(PlaneId::Spitfire9, Outfit{}), rig.recipe, rig.p.twin_detune));
    // Body 0, the other player's: not the bed, but 400 u off to the right, half as loud, its own
    // Hurricane's engine.
    const VoiceParams& leader = rig.of(0);
    CHECK(leader.gain == doctest::Approx(0.5f));
    CHECK(leader.pan > 0.5f);
    CHECK(leader.engine ==
          engine_tune(engine_sound(PlaneId::Hurricane1, Outfit{}), rig.recipe, rig.p.twin_detune));
    // The enemy too, from your seat: twice as far, to the left.
    CHECK(rig.of(1).gain == doctest::Approx(1.0f / 3.0f));
    CHECK(rig.of(1).pan < -0.5f);

    // Body 0's throttle moves its own voice, not the bed; yours moves the bed.
    rig.bodies[0].throttle = 0.0f;
    out = rig.frame(2, 2);
    CHECK(count_kind(out, EngineAction::Kind::Set, 0) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Set, 2) == 0);
    CHECK(rig.of(0).rpm == doctest::Approx(500.0f / 3000.0f));
    CHECK(rig.of(2).rpm == doctest::Approx(1.0f));
    rig.bodies[2].throttle = 0.0f;
    out = rig.frame(2, 2);
    CHECK(count_kind(out, EngineAction::Kind::Set, 2) == 1);
    CHECK(rig.of(2).rpm == doctest::Approx(500.0f / 3000.0f));
    CHECK(rig.of(2).gain == doctest::Approx(0.4f));

    // Body 0 shot down: only its voice goes; your bed plays on.
    rig.bodies[0].outcome = Outcome::ShotDown;
    out = rig.frame(2, 2);
    CHECK(count_kind(out, EngineAction::Kind::Stop) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Stop, 0) == 1);
    CHECK(rig.slot_of(2) >= 0);

    // You down, watching body 1 (as if a teammate): no bed, and body 1 at full loudness.
    rig.bodies[2].outcome = Outcome::Crashed;
    out = rig.frame(1, 2);
    CHECK(count_kind(out, EngineAction::Kind::Stop, 2) == 1);
    CHECK(rig.slot_of(2) < 0);
    CHECK(rig.of(1).gain == 1.0f);
    CHECK(rig.playing() == 1);
}

TEST_CASE("Going down and back: the bed stops, the teammate watched carries on from the camera, "
          "and the cockpit comes back with the respawn") {
    Rig rig;
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));    // you
    rig.bodies.push_back(flying(PlaneId::Hurricane1, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // mate
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 800.0f, 0.0f, 100.0f, 0.0f, 200.0f));  // mate
    (void)rig.frame();
    REQUIRE(rig.slot_of(0) >= 0);
    CHECK(rig.of(0).gain == doctest::Approx(0.4f)); // the bed
    CHECK(rig.of(1).gain == doctest::Approx(0.5f)); // 400 u east, to the right
    CHECK(rig.of(1).pan > 0.5f);
    const int mate_slot = rig.slot_of(1);

    // You crash, and the view goes to the nearer teammate: your bed stops, theirs carries on in
    // its voice, now at full loudness from the camera; the other is heard 400 u from it.
    rig.bodies[0].outcome = Outcome::Crashed;
    std::vector<EngineAction> out = rig.frame(1);
    CHECK(count_kind(out, EngineAction::Kind::Stop, 0) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 0);
    CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 0);
    CHECK(count_kind(out, EngineAction::Kind::Set, 1) == 1);
    CHECK(rig.slot_of(0) < 0);
    CHECK(rig.slot_of(1) == mate_slot);
    CHECK(rig.of(1).gain == 1.0f);
    CHECK(std::abs(rig.of(1).pan) < 0.01f);
    CHECK(rig.of(2).gain == doctest::Approx(0.5f));
    CHECK(rig.of(2).pan > 0.5f);

    // Watching the other (Left and Right): each heard from the camera on it.
    out = rig.frame(2);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 0);
    CHECK(count_kind(out, EngineAction::Kind::Stop) == 0);
    CHECK(rig.of(2).gain == 1.0f);
    CHECK(rig.of(1).gain == doctest::Approx(0.5f));
    CHECK(rig.of(1).pan < -0.5f); // west of it

    // Respawned, the view back on your plane: your cockpit and the bed again; theirs by distance.
    rig.bodies[0].outcome = Outcome::Flying;
    out = rig.frame(0);
    CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 1);
    CHECK(rig.of(0).gain == doctest::Approx(0.4f));
    CHECK(rig.of(0).pan == 0.0f);
    CHECK(rig.of(1).gain == doctest::Approx(0.5f));
    CHECK(rig.of(2).gain == doctest::Approx(400.0f / 1200.0f));
}

TEST_CASE("Sound Mode: ARCADE is open air under the bed; SIMULATION plays your engine loud and "
          "close and every other plane through your canopy") {
    // You in a Spitfire IX (a closed canopy), a Bf 109 400 u east coming at you, another 800 u
    // west at a lower throttle.
    const auto world = [](Rig& rig) {
        rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 270.0f, 250.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, -800.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        rig.bodies[2].throttle = 0.4f;
    };
    Rig arcade;
    world(arcade);
    (void)arcade.frame();
    REQUIRE(arcade.playing() == 3);
    // ARCADE, as S2.1: the bed at own_engine, nothing muffled.
    CHECK(arcade.of(0).gain == doctest::Approx(0.4f));
    CHECK(arcade.of(1).gain == doctest::Approx(0.5f));
    CHECK(arcade.of(2).gain == doctest::Approx(1.0f / 3.0f));
    for (const int b : {0, 1, 2}) {
        CHECK(arcade.of(b).muffle_hz == kOpenHz);
    }
    CHECK(ear_of(arcade.bodies, arcade.listener(0), arcade.p).outside == Muffle{});

    Rig sim;
    sim.mode = HearMode::Simulation;
    world(sim);
    const std::vector<EngineAction> out = sim.frame();
    CHECK(count_kind(out, EngineAction::Kind::Start) == 3);
    REQUIRE(sim.playing() == 3);
    const Ear ear = ear_of(sim.bodies, sim.listener(0), sim.p);
    CHECK(ear.from == HearFrom::Cockpit);
    CHECK(ear.outside == Muffle{1200.0f, 0.5f}); // the Spitfire's canopy
    // Your engine: loud and close (sim_own_engine), centred, duller through your canopy (owner,
    // 2026-12-19: a low-pass at 2,000 Hz, lighter than the outside's, and no quieter for it).
    CHECK(sim.of(0).gain == doctest::Approx(1.0f));
    CHECK(sim.of(0).pan == 0.0f);
    CHECK(sim.of(0).pitch == 1.0f);
    CHECK(sim.of(0).muffle_hz == 2000.0f);
    CHECK(sim.of(0).muffle_hz > ear.outside.hz);
    CHECK(sim.of(0).rpm == arcade.of(0).rpm);
    CHECK(sim.of(0).engine == arcade.of(0).engine);
    // The others: through the canopy, started muffled (a low-pass at 1,200 Hz and half as loud
    // again), their pan, Doppler, rpm and engine as in ARCADE.
    for (const int b : {1, 2}) {
        CAPTURE(b);
        const VoiceParams& s = sim.of(b);
        const VoiceParams& a = arcade.of(b);
        CHECK(s.muffle_hz == 1200.0f);
        CHECK(s.gain == doctest::Approx(a.gain * 0.5f));
        CHECK(s.pan == a.pan);
        CHECK(s.pitch == a.pitch);
        CHECK(s.rpm == a.rpm);
        CHECK(s.engine == a.engine);
    }
    CHECK(sim.of(1).pitch > 1.1f); // still closing
    // So your engine dominates: 12 dB over the plane 400 u off, where ARCADE has it 2 dB under.
    CHECK(sim.of(0).gain / sim.of(1).gain == doctest::Approx(4.0f));
    CHECK(arcade.of(0).gain / arcade.of(1).gain == doctest::Approx(0.8f));
    // The numbers are the tuning's.
    sim.p.canopy_hz = 800.0f;
    sim.p.canopy_gain = 0.25f;
    sim.p.sim_own_engine = 1.5f;
    sim.p.sim_own_canopy_hz = 1600.0f;
    (void)sim.frame();
    CHECK(sim.of(0).gain == doctest::Approx(1.5f));
    CHECK(sim.of(0).muffle_hz == 1600.0f);
    CHECK(sim.of(1).muffle_hz == 800.0f);
    CHECK(sim.of(1).gain == doctest::Approx(0.5f * 0.25f));
}

TEST_CASE("Sound Mode: each plane is heard from by its own cockpit, an open one muffling the "
          "outside less than a closed canopy") {
    const auto heard_from = [](PlaneId yours) {
        Rig rig;
        rig.mode = HearMode::Simulation;
        rig.bodies.push_back(flying(yours, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        (void)rig.frame();
        REQUIRE(rig.playing() == 2);
        // Yours through your own cockpit (owner, 2026-12-19): 2,000 Hz under a closed canopy,
        // 4,500 Hz in an open cockpit (its bark gets through), no quieter, and always lighter than
        // the outside's muffle.
        const bool open = cockpit_of(yours) == Cockpit::Open;
        CHECK(rig.of(0).muffle_hz == (open ? 4500.0f : 2000.0f));
        CHECK(rig.of(0).gain == doctest::Approx(1.0f));
        CHECK(rig.of(0).muffle_hz > rig.of(1).muffle_hz);
        return rig.of(1);
    };
    // Open cockpits: 3,000 Hz at 0.7.
    for (const PlaneId open : {PlaneId::P26A, PlaneId::P12E, PlaneId::He51B, PlaneId::Ar65E,
                               PlaneId::Fury1, PlaneId::Gauntlet2}) {
        const std::string model(model_name(open));
        CAPTURE(model);
        CHECK(cockpit_of(open) == Cockpit::Open);
        const VoiceParams v = heard_from(open);
        CHECK(v.muffle_hz == 3000.0f);
        CHECK(v.gain == doctest::Approx(0.5f * 0.7f));
    }
    // Closed canopies: 1,200 Hz at 0.5; the Gladiator's enclosed one too.
    for (const PlaneId closed : {PlaneId::Gladiator1, PlaneId::Bf109B, PlaneId::P36A,
                                 PlaneId::Spitfire9, PlaneId::P51D, PlaneId::F22A}) {
        const std::string model(model_name(closed));
        CAPTURE(model);
        CHECK(cockpit_of(closed) == Cockpit::Closed);
        const VoiceParams v = heard_from(closed);
        CHECK(v.muffle_hz == 1200.0f);
        CHECK(v.gain == doctest::Approx(0.5f * 0.5f));
    }
    // The open one lets more through, duller less.
    CHECK(heard_from(PlaneId::Fury1).gain > heard_from(PlaneId::Gladiator1).gain);
    CHECK(heard_from(PlaneId::Fury1).muffle_hz > heard_from(PlaneId::Gladiator1).muffle_hz);
    // A cockpit is your plane's: the one you hear is not.
    Rig rig;
    rig.mode = HearMode::Simulation;
    rig.bodies.push_back(flying(PlaneId::Gladiator1, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::He51B, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    (void)rig.frame();
    CHECK(rig.of(1).muffle_hz == 1200.0f);
}

// How `body` is heard from the camera is the same in either Sound Mode, the others at ARCADE's
// level
// (#455); but for a teammate the camera rides with (`watched`), at your own engine's in that mode.
void same_from_camera(const Rig& sim, const Rig& arcade, int body, bool watched) {
    VoiceParams s = sim.of(body);
    const VoiceParams a = arcade.of(body);
    const float more = watched ? sim.p.sim_own_engine / sim.p.own_engine : 1.0f;
    CHECK(s.trim == doctest::Approx(a.trim * more).epsilon(0.001));
    s.trim = a.trim;
    CHECK(s == a);
}

TEST_CASE("Sound Mode: from the camera there's no cockpit, so SIMULATION is open air as ARCADE") {
    // You down, watching a teammate; an enemy 400 u from them; another plane 900 u off.
    const auto world = [](Rig& rig) {
        rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        rig.bodies[0].outcome = Outcome::Crashed;
        rig.bodies.push_back(flying(PlaneId::Hurricane1, 2000.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, 2000.0f, 400.0f, 100.0f, 180.0f, 250.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, 1100.0f, 0.0f, 100.0f, 90.0f, 250.0f));
    };
    Rig arcade;
    world(arcade);
    Rig sim;
    sim.mode = HearMode::Simulation;
    world(sim);
    const std::vector<EngineAction> a = arcade.frame(1);
    const std::vector<EngineAction> s = sim.frame(1);
    CHECK(ear_of(sim.bodies, sim.listener(1), sim.p).from == HearFrom::Camera);
    CHECK(ear_of(sim.bodies, sim.listener(1), sim.p).outside == Muffle{});
    REQUIRE(a.size() == s.size());
    REQUIRE(sim.playing() == 3);
    for (const int b : {1, 2, 3}) {
        CAPTURE(b);
        same_from_camera(sim, arcade, b, b == 1);
        CHECK(sim.of(b).muffle_hz == kOpenHz);
    }
    CHECK(sim.of(1).gain == 1.0f); // the teammate the camera rides with: full loudness
    // Switching the mode while you watch changes nothing but the watched plane's level, once.
    sim.mode = HearMode::Arcade;
    ++sim.tick;
    CHECK(count_kind(sim.frame(1), EngineAction::Kind::Set, 2) == 0);
    sim.tick += 300; // (it glides there)
    CHECK(sim.of(1).gain == 1.0f);
    (void)sim.frame(1);
    CHECK(sim.frame(1).empty());
    same_from_camera(arcade, sim, 2, false);
    // Going down (shot down, your engine gone): the camera, riding down with you, open air too.
    Rig falling;
    falling.mode = HearMode::Simulation;
    falling.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    falling.bodies[0].engine_on = false;
    falling.bodies[0].damage.engine = 0.0f;
    falling.bodies[0].damage.going_down = true;
    falling.bodies[0].damage.dive_deg = -30.0f;
    falling.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    (void)falling.frame();
    CHECK(ear_of(falling.bodies, falling.listener(0), falling.p).from == HearFrom::Camera);
    CHECK(falling.slot_of(0) < 0); // no bed
    CHECK(falling.of(1).muffle_hz == kOpenHz);
    CHECK(falling.of(1).gain == doctest::Approx(0.5f));
}

TEST_CASE("Sound Mode: gliding with your engine stopped you're still in your cockpit, the outside "
          "muffled through it and no bed; going down opens it to the air") {
    // You in a Spitfire IX (a closed canopy), a Bf 109 400 u east and another 800 u west.
    const auto world = [](Rig& rig) {
        rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 270.0f, 250.0f));
        rig.bodies.push_back(flying(PlaneId::Bf109E3, -800.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    };
    Rig sim;
    sim.mode = HearMode::Simulation;
    world(sim);
    Rig arcade;
    world(arcade);
    (void)sim.frame();
    (void)arcade.frame();
    REQUIRE(sim.playing() == 3);
    const VoiceParams east = sim.of(1);
    const VoiceParams west = sim.of(2);

    // The engine stops, out of fuel, and you glide on: it's heard dying from your cockpit (#410),
    // then the bed stops, and nothing else is sent, as the outside stays muffled through your
    // canopy.
    for (Rig* rig : {&sim, &arcade}) {
        rig->bodies[0].engine_on = false;
        rig->bodies[0].fuel = 0.0f;
    }
    const float bed = sim.of(0).gain;
    ++sim.tick;
    std::vector<EngineAction> out = sim.frame();
    CHECK(out.size() == 1);
    CHECK(count_kind(out, EngineAction::Kind::Set, 0) == 1);
    CHECK(sim.of(0).gain == bed);
    CHECK(sim.of(0).model[0].faults.end == EngineEnd::Starved);
    CHECK(until_let_go(sim, 0) > 60);
    const Ear ear = ear_of(sim.bodies, sim.listener(0), sim.p);
    CHECK(ear.from == HearFrom::Cockpit);
    CHECK(ear.bed == -1);
    CHECK(ear.outside == Muffle{1200.0f, 0.5f});
    CHECK(sim.slot_of(0) < 0); // silence where your engine was
    CHECK(sim.of(1) == east);
    CHECK(sim.of(2) == west);
    CHECK(sim.of(1).muffle_hz == 1200.0f);
    CHECK(sim.of(1).gain == doctest::Approx(0.5f * 0.5f));
    // ARCADE's glide is open air, as ever: the bed stops and the others play on as they were.
    ++arcade.tick;
    CHECK(arcade.frame().size() == 1);
    CHECK(until_let_go(arcade, 0) > 60);
    CHECK(arcade.of(1).muffle_hz == kOpenHz);
    CHECK(arcade.of(1).gain == doctest::Approx(0.5f));
    CHECK(arcade.of(2).gain == doctest::Approx(1.0f / 3.0f));
    // A glide in an open cockpit: the outside through it, less muffled.
    Rig open;
    open.mode = HearMode::Simulation;
    world(open);
    open.bodies[0].type = static_cast<std::uint8_t>(PlaneId::He51B);
    open.bodies[0].engine_on = false;
    (void)open.frame();
    CHECK(open.playing() == 2);
    CHECK(open.of(1).muffle_hz == 3000.0f);
    CHECK(open.of(1).gain == doctest::Approx(0.5f * 0.7f));

    // Going down: the camera, riding down with you; each other plane set once to open air, as
    // ARCADE hears it, its voice kept.
    for (Rig* rig : {&sim, &arcade}) {
        rig->bodies[0].damage.going_down = true;
        rig->bodies[0].damage.course_deg = 0.0f;
        rig->bodies[0].damage.dive_deg = -30.0f;
    }
    out = sim.frame();
    (void)arcade.frame();
    CHECK(out.size() == 2);
    CHECK(count_kind(out, EngineAction::Kind::Set, 1) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Set, 2) == 1);
    CHECK(ear_of(sim.bodies, sim.listener(0), sim.p).from == HearFrom::Camera);
    CHECK(ear_of(sim.bodies, sim.listener(0), sim.p).outside == Muffle{});
    for (const int b : {1, 2}) {
        CAPTURE(b);
        same_from_camera(sim, arcade, b, false);
        CHECK(sim.of(b).muffle_hz == kOpenHz);
    }
    CHECK(sim.of(1).gain == doctest::Approx(0.5f));
    // On the ground: still the camera, open air.
    sim.bodies[0].outcome = Outcome::Crashed;
    (void)sim.frame();
    CHECK(sim.of(1).muffle_hz == kOpenHz);
    CHECK(sim.of(1).gain == doctest::Approx(0.5f));
}

TEST_CASE("Switching Sound Mode mid-flight sets each voice once, and the mixer glides it") {
    Rig rig;
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    rig.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Bf110C, -600.0f, 300.0f, 110.0f, 90.0f, 220.0f));
    rig.bodies.push_back(flying(PlaneId::Hurricane1, 0.0f, 900.0f, 90.0f, 180.0f, 230.0f));
    (void)rig.frame();
    REQUIRE(rig.playing() == 4);
    const std::array<VoiceParams, 4> arcade{rig.of(0), rig.of(1), rig.of(2), rig.of(3)};
    // To SIMULATION: one set for each voice (yours louder, the rest through the canopy), no
    // voice started again; then nothing until something moves.
    rig.mode = HearMode::Simulation;
    std::vector<EngineAction> out = rig.frame();
    CHECK(out.size() == 4);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 0);
    CHECK(count_kind(out, EngineAction::Kind::Stop) == 0);
    for (const int b : {0, 1, 2, 3}) {
        CAPTURE(b);
        CHECK(count_kind(out, EngineAction::Kind::Set, b) == 1);
    }
    // Yours, in that one set: louder and duller through the canopy (the mixer glides both).
    CHECK(rig.of(0).gain == doctest::Approx(1.0f));
    CHECK(rig.of(0).muffle_hz == 2000.0f);
    CHECK(rig.of(0).engine == arcade[0].engine);
    for (const int b : {1, 2, 3}) {
        CHECK(rig.of(b).muffle_hz == 1200.0f);
        CHECK(rig.of(b).gain == doctest::Approx(arcade[static_cast<std::size_t>(b)].gain * 0.5f));
    }
    CHECK(rig.frame().empty());
    // Back to ARCADE: one set each again, open and as loud as before.
    rig.mode = HearMode::Arcade;
    out = rig.frame();
    CHECK(out.size() == 4);
    CHECK(count_kind(out, EngineAction::Kind::Set) == 4);
    for (const int b : {0, 1, 2, 3}) {
        CHECK(rig.of(b) == arcade[static_cast<std::size_t>(b)]);
    }
    CHECK(rig.of(0).muffle_hz == kOpenHz); // your bed open again
    CHECK(rig.frame().empty());
}

TEST_CASE("Your own engine in SIMULATION through your cockpit, duller and as loud; ARCADE's bed "
          "open; the numbers the tuning's") {
    const SoundParams p; // yours: 2000 Hz closed, 4500 Hz open; sim_own_engine 1, own_engine 0.4
    const Recipe piston = engine_recipe();
    const EngineTune tune;
    const Body spit = flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 250.0f);
    const Body he51 = flying(PlaneId::He51B, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f);
    REQUIRE(cockpit_of(PlaneId::Spitfire9) == Cockpit::Closed);
    REQUIRE(cockpit_of(PlaneId::He51B) == Cockpit::Open);
    // ARCADE: the bed as ever, open, whatever the cockpit.
    for (const Body& b : {spit, he51}) {
        const VoiceParams a = own_engine_heard(b, tune, piston, p, HearMode::Arcade);
        CHECK(a.muffle_hz == kOpenHz);
        CHECK(a.gain == doctest::Approx(0.4f));
    }
    // SIMULATION: a closed canopy's 2,000 Hz, an open cockpit's 4,500 Hz, at sim_own_engine.
    const VoiceParams closed = own_engine_heard(spit, tune, piston, p, HearMode::Simulation);
    const VoiceParams open = own_engine_heard(he51, tune, piston, p, HearMode::Simulation);
    CHECK(closed.muffle_hz == 2000.0f);
    CHECK(open.muffle_hz == 4500.0f);
    CHECK(closed.gain == doctest::Approx(1.0f));
    CHECK(open.gain == doctest::Approx(1.0f));
    CHECK(open.muffle_hz > closed.muffle_hz); // the open cockpit's bark gets through
    // Everything else as in ARCADE: centred, no Doppler, its rpm and tune.
    const VoiceParams arcade = own_engine_heard(spit, tune, piston, p, HearMode::Arcade);
    CHECK(closed.pan == arcade.pan);
    CHECK(closed.pitch == arcade.pitch);
    CHECK(closed.rpm == arcade.rpm);
    CHECK(closed.engine == arcade.engine);
    // The keys move it.
    SoundParams q = p;
    q.sim_own_canopy_hz = 1500.0f;
    q.sim_own_open_cockpit_hz = 6000.0f;
    CHECK(own_engine_heard(spit, tune, piston, q, HearMode::Simulation).muffle_hz == 1500.0f);
    CHECK(own_engine_heard(he51, tune, piston, q, HearMode::Simulation).muffle_hz == 6000.0f);
    // In flight: a reload of the key sends the bed one set, and the rest nothing.
    Rig rig;
    rig.mode = HearMode::Simulation;
    rig.bodies.push_back(spit);
    rig.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    (void)rig.frame();
    REQUIRE(rig.playing() == 2);
    CHECK(rig.of(0).muffle_hz == 2000.0f);
    rig.p.sim_own_canopy_hz = 1500.0f;
    const std::vector<EngineAction> out = rig.frame();
    CHECK(out.size() == 1);
    CHECK(count_kind(out, EngineAction::Kind::Set, 0) == 1);
    CHECK(rig.of(0).muffle_hz == 1500.0f);
}

TEST_CASE("The engines' high-cut: each engine plays its recipe's times sound.engine_highcut, and "
          "a new value sets every voice once") {
    Rig rig;
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    rig.bodies.push_back(flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Bf110C, -600.0f, 300.0f, 110.0f, 90.0f, 220.0f));
    (void)rig.frame();
    REQUIRE(rig.playing() == 3);
    for (const int b : {0, 1, 2}) {
        CHECK(rig.of(b).engine.highcut == kUnity); // 1: each recipe's own
    }
    // Duller by an octave: one set each (the tune changed), the synth gliding there; then nothing.
    rig.p.engine_highcut = 0.5f;
    std::vector<EngineAction> out = rig.frame();
    CHECK(out.size() == 3);
    CHECK(count_kind(out, EngineAction::Kind::Set) == 3);
    CHECK(count_kind(out, EngineAction::Kind::Start) == 0);
    for (const int b : {0, 1, 2}) {
        CAPTURE(b);
        CHECK(rig.of(b).engine.highcut == kUnity / 2);
    }
    CHECK(rig.frame().empty());
    // In SIMULATION it's under the cockpit's muffles, which it doesn't change.
    rig.mode = HearMode::Simulation;
    (void)rig.frame();
    CHECK(rig.of(0).engine.highcut == kUnity / 2);
    CHECK(rig.of(0).muffle_hz == 2000.0f);
    CHECK(rig.of(1).engine.highcut == kUnity / 2);
    CHECK(rig.of(1).muffle_hz == 1200.0f);
    // The scale as the synth takes it: an eighth to eight times.
    CHECK(highcut_q16(1.0f) == kUnity);
    CHECK(highcut_q16(2.0f) == 2 * kUnity);
    CHECK(highcut_q16(0.01f) == kMinHighcutScale);
    CHECK(highcut_q16(100.0f) == kMaxHighcutScale);
}

TEST_CASE("In another seat (body 2) in SIMULATION: your own plane's engine and its open cockpit; "
          "body 0's canopy doesn't count") {
    Rig rig;
    rig.mode = HearMode::Simulation;
    // The leader (another player) in a Spitfire IX, closed, 400 u east; an enemy 800 u west; you,
    // body 2, in an He 51B: an open cockpit.
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::Bf109E3, -800.0f, 0.0f, 100.0f, 0.0f, 200.0f));
    rig.bodies.push_back(flying(PlaneId::He51B, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    const Ear ear = ear_of(rig.bodies, rig.listener(2, 2), rig.p);
    CHECK(ear.from == HearFrom::Cockpit);
    CHECK(ear.bed == 2);
    CHECK(ear.outside == Muffle{3000.0f, 0.7f});
    (void)rig.frame(2, 2);
    REQUIRE(rig.playing() == 3);
    // Yours, body 2: loud and close, your He 51's engine, through its open cockpit.
    CHECK(rig.of(2).gain == doctest::Approx(1.0f));
    CHECK(rig.of(2).muffle_hz == 4500.0f);
    CHECK(rig.of(2).engine ==
          engine_tune(engine_sound(PlaneId::He51B, Outfit{}), rig.recipe, rig.p.twin_detune));
    // Body 0 and the enemy: through your open cockpit, not body 0's canopy.
    CHECK(rig.of(0).muffle_hz == 3000.0f);
    CHECK(rig.of(0).gain == doctest::Approx(0.5f * 0.7f));
    CHECK(rig.of(1).muffle_hz == 3000.0f);
    CHECK(rig.of(1).gain == doctest::Approx(0.7f / 3.0f));
    // Body 0, flown by its own player, hears from its own canopy (body 2's open cockpit heard
    // through it).
    Rig theirs;
    theirs.mode = HearMode::Simulation;
    theirs.bodies = rig.bodies;
    (void)theirs.frame(0, 0);
    CHECK(theirs.of(0).gain == doctest::Approx(1.0f));
    CHECK(theirs.of(0).muffle_hz == 2000.0f); // their own engine through their own canopy
    CHECK(theirs.of(2).muffle_hz == 1200.0f);
    CHECK(theirs.of(2).gain == doctest::Approx(0.5f * 0.5f));
    // You down, watching body 0: the camera, open air.
    rig.bodies[2].outcome = Outcome::Crashed;
    std::vector<EngineAction> out = rig.frame(0, 2);
    CHECK(count_kind(out, EngineAction::Kind::Stop, 2) == 1);
    CHECK(rig.of(0).gain == 1.0f);
    CHECK(rig.of(0).muffle_hz == kOpenHz);
    CHECK(rig.of(1).muffle_hz == kOpenHz);
}

// ---- The engine model in the game (#419, build plan C) ----

namespace {

// The rig with these families' specs good (on the engine model), idling at `idle` rpm.
void on_model(Rig& rig, std::initializer_list<EngineFamily> families, int idle = 600) {
    for (const EngineFamily f : families) {
        const auto i = static_cast<std::size_t>(f);
        rig.recipes.model[i] = true;
        rig.recipes.idle_rpm[i] = idle;
    }
}

// The Start that began body `b`'s voice.
const EngineAction& start_of(const Rig& rig, int b) {
    return rig.started[static_cast<std::size_t>(rig.slot_of(b))];
}

double rpm_of(const EngineInputs& in) {
    return static_cast<double>(in.rpm) / kUnity;
}

} // namespace

TEST_CASE("Model: a family with a good spec plays the engine model on each plane's own row; the "
          "rest their recipes, the jet always") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Bmw801, EngineFamily::Jet});
    rig.bodies = {
        flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),    // a Merlin 61
        flying(PlaneId::Fw190A8, 60.0f, 0.0f, 100.0f, 0.0f, 300.0f),     // BMW 801D-2
        flying(PlaneId::Hurricane1, -60.0f, 0.0f, 100.0f, 0.0f, 300.0f), // Merlin: no spec here
        flying(PlaneId::F22A, 0.0f, 60.0f, 100.0f, 0.0f, 300.0f),        // the jet
    };
    (void)rig.frame();
    REQUIRE(rig.playing() == 4);
    const EngineAction& spit = start_of(rig, 0);
    const EngineSound spit_engine = engine_sound(PlaneId::Spitfire9, Outfit{});
    CHECK(spit.model);
    CHECK(spit.recipe == -1);
    CHECK(spit.family == EngineFamily::Merlin2Stage);
    CHECK(spit.row == engine_row(spit_engine));
    CHECK(spit.row.prop_mm == spit_engine.prop_mm);
    CHECK(spit.engines == 1);
    const EngineAction& fw = start_of(rig, 1);
    CHECK(fw.model);
    CHECK(fw.row == engine_row(engine_sound(PlaneId::Fw190A8, Outfit{})));
    // Its own randomness from its family, engine and plane: two planes differ, and its two
    // engines would.
    CHECK(fw.seeds[0] != spit.seeds[0]);
    CHECK(fw.seeds[0] != fw.seeds[1]);
    CHECK_FALSE(start_of(rig, 2).model);
    CHECK(start_of(rig, 2).recipe == static_cast<int>(EngineFamily::Merlin));
    CHECK_FALSE(start_of(rig, 3).model); // the jet keeps its recipe
    // A plane on another engine step plays that step's row: the Spitfire IX's Merlin 66.
    rig.rules.fits.push_back({PlaneId::Spitfire9, outfit_with(FitPart::Engine, 1)});
    rig.bodies[0].fit = 0;
    std::vector<EngineAction> out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 0) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    CHECK(start_of(rig, 0).row ==
          engine_row(engine_sound(PlaneId::Spitfire9, outfit_with(FitPart::Engine, 1))));
}

TEST_CASE(
    "Model: each engine's rpm is its revs times its rated rpm, from its spec's idle; its load "
    "the throttle") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage}, 600);
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    rig.bodies[0].throttle = 0.0f;
    (void)rig.frame();
    // At a closed throttle: its spec's 600 rpm idle, no load, firing; the plane's airspeed in m/s.
    const EngineInputs idle = rig.of(0).model[0];
    CHECK(rpm_of(idle) == doctest::Approx(600.0).epsilon(0.001));
    CHECK(idle.load == 0);
    CHECK(idle.firing);
    const double mps = mph_of(300.0f, rig.rules.scale) * 0.44704;
    CHECK(idle.airspeed == static_cast<std::int32_t>(std::lround(mps)));
    CHECK_FALSE(rig.of(0).model[1].firing); // a single engine
    CHECK(rig.of(0).model[1].rpm == 0);
    // Full throttle: the load at once, the rpm following over about a second (revs.settle_s) to
    // its rated 3,000.
    rig.bodies[0].throttle = 1.0f;
    rig.tick = 6; // a tenth of a second
    (void)rig.frame();
    CHECK(rig.of(0).model[0].load == kUnity);
    const double early = rpm_of(rig.of(0).model[0]);
    CHECK(early > 700.0);
    CHECK(early < 2000.0);
    rig.tick = 120;
    (void)rig.frame();
    CHECK(rpm_of(rig.of(0).model[0]) == doctest::Approx(3000.0).epsilon(0.01));
    // Half throttle: halfway from idle to rated (decided 30).
    rig.bodies[0].throttle = 0.5f;
    rig.tick = 600;
    (void)rig.frame();
    CHECK(rpm_of(rig.of(0).model[0]) == doctest::Approx(1800.0).epsilon(0.01));
    CHECK(rig.of(0).model[0].load == kUnity / 2);
    // The same tick again: nothing moves, nothing is sent.
    CHECK(rig.frame().empty());
}

TEST_CASE("Model: a twin's two engines, the right one detuned; one shot out dies while the other "
          "plays on") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin});
    Body mossie = flying(PlaneId::Mosquito6, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f);
    mossie.damage.engines = 2;
    mossie.damage.engine2 = 40.0f;
    rig.bodies = {mossie};
    (void)rig.frame();
    const EngineAction& start = start_of(rig, 0);
    REQUIRE(start.model);
    CHECK(start.engines == 2);
    // The Mosquito's flame-damping shrouds go with its row (decided 44): a plane's, not its
    // family's.
    CHECK(start.row.shroud);
    CHECK(start.row.prop_mm == 3658);
    const EngineInputs left = rig.of(0).model[0];
    const EngineInputs right = rig.of(0).model[1];
    CHECK(left.firing);
    CHECK(right.firing);
    CHECK(rpm_of(right) == doctest::Approx(rpm_of(left) * (1.0 + rig.p.twin_detune)));
    // Its right engine shot out: it dies as one does (#410), from the revs and the throttle it had;
    // the left plays on, whole.
    rig.bodies[0].damage.engine2 = 0.0f;
    rig.tick = 30;
    (void)rig.frame();
    CHECK_FALSE(rig.of(0).model[1].firing);
    CHECK(rig.of(0).model[1].faults.end == EngineEnd::ShotOut);
    CHECK(rig.of(0).model[1].faults.end_ms == 1200);
    CHECK(rig.of(0).model[1].load == right.load);
    CHECK(rpm_of(rig.of(0).model[1]) == doctest::Approx(rpm_of(right)));
    CHECK(rig.of(0).model[0].firing);
    CHECK(rig.of(0).model[0].faults == EngineFaults{});
    for (rig.tick = 31; rig.tick < 300; rig.tick += 5) {
        (void)rig.frame();
    }
    rig.tick = 300;
    (void)rig.frame();
    CHECK(rig.of(0).model[1].rpm == 0); // stopped, and silent
    CHECK(rig.of(0).model[1].faults == EngineFaults{});
    CHECK(rpm_of(rig.of(0).model[0]) == doctest::Approx(3000.0).epsilon(0.01));
    // An unshrouded twin's row isn't.
    Rig beau;
    on_model(beau, {EngineFamily::Hercules});
    beau.bodies = {flying(PlaneId::Beaufighter1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)beau.frame();
    CHECK_FALSE(start_of(beau, 0).row.shroud);
}

TEST_CASE("Model: an engine still running as its plane lands or crashes is heard spinning down, "
          "firing nothing, then let go") {
    for (const bool crash : {false, true}) {
        CAPTURE(crash);
        Rig rig;
        on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
        rig.bodies = {
            flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
            flying(PlaneId::Bf109G6, 80.0f, 0.0f, 100.0f, 0.0f, 300.0f),
        };
        (void)rig.frame();
        REQUIRE(rig.playing() == 2);
        // The Bf 109 lands, or crashes: its engine stops firing at once and its revs fall over
        // about a second, heard all the while; then its voice goes.
        rig.bodies[1].outcome = crash ? Outcome::Crashed : Outcome::ReturnedHome;
        rig.tick = 6;
        std::vector<EngineAction> out = rig.frame();
        CHECK(count_kind(out, EngineAction::Kind::Stop, 1) == 0);
        REQUIRE(rig.slot_of(1) >= 0);
        CHECK_FALSE(rig.of(1).model[0].firing);
        CHECK(rig.of(1).model[0].load == 0);
        const double falling = rpm_of(rig.of(1).model[0]);
        CHECK(falling > 0.0);
        CHECK(falling < 2800.0);
        int stopped_at = -1;
        for (std::uint32_t t = 12; t <= 240 && stopped_at < 0; t += 6) {
            rig.tick = t;
            out = rig.frame();
            if (count_kind(out, EngineAction::Kind::Stop, 1) == 1) {
                stopped_at = static_cast<int>(t);
            }
        }
        // Let go once its revs are down to kSpunDown: 1% is about 1.5 s at settle_s 1.
        CHECK(stopped_at >= 60);
        CHECK(stopped_at <= 150);
        CHECK(rig.slot_of(1) < 0);
        CHECK(rig.slot_of(0) >= 0); // the Spitfire plays on
    }
    // Your own engine stops in the air: from your cockpit, still yours (centred, at your engine's
    // loudness), dying.
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage});
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)rig.frame();
    const float bed = rig.of(0).gain;
    rig.bodies[0].engine_on = false;
    rig.tick = 6;
    (void)rig.frame();
    REQUIRE(rig.slot_of(0) >= 0);
    CHECK(rig.of(0).gain == bed);
    CHECK(rig.of(0).pan == 0.0f);
    CHECK_FALSE(rig.of(0).model[0].firing);
    CHECK(rig.of(0).model[0].faults.end == EngineEnd::Starved);
    // A body that's gone is let go at once.
    Rig gone;
    on_model(gone, {EngineFamily::Merlin2Stage});
    gone.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                   flying(PlaneId::Spitfire9, 50.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)gone.frame();
    gone.bodies.pop_back();
    CHECK(count_kind(gone.frame(), EngineAction::Kind::Stop, 1) == 1);
}

TEST_CASE("Model: a spec that comes good, changes or goes bad starts the engines again on what "
          "plays now") {
    Rig rig;
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)rig.frame();
    CHECK_FALSE(start_of(rig, 0).model); // no spec: its recipe
    // The spec read good: on the model.
    on_model(rig, {EngineFamily::Merlin2Stage});
    ++rig.recipes.model_generation[static_cast<std::size_t>(EngineFamily::Merlin2Stage)];
    std::vector<EngineAction> out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Stop, 0) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    CHECK(start_of(rig, 0).model);
    // Read again, changed: started again on it.
    ++rig.recipes.model_generation[static_cast<std::size_t>(EngineFamily::Merlin2Stage)];
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    CHECK(start_of(rig, 0).model);
    // A mistake in it: back on its recipe (decided 2).
    rig.recipes.model[static_cast<std::size_t>(EngineFamily::Merlin2Stage)] = false;
    ++rig.recipes.model_generation[static_cast<std::size_t>(EngineFamily::Merlin2Stage)];
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    CHECK_FALSE(start_of(rig, 0).model);
    CHECK(start_of(rig, 0).recipe == static_cast<int>(EngineFamily::Merlin2Stage));
}

TEST_CASE("Model: a voice is sent again only when its inputs move enough") {
    VoiceParams a;
    a.model[0] = {3000 * kUnity, kUnity, 0, 150, true};
    VoiceParams b = a;
    b.model[0].rpm = 3001 * kUnity; // 0.03%
    CHECK_FALSE(worth_sending(a, b));
    b.model[0].rpm = 3010 * kUnity; // 0.3%
    CHECK(worth_sending(a, b));
    b = a;
    b.model[0].load = kUnity - kLoadStep;
    CHECK_FALSE(worth_sending(a, b));
    b.model[0].load = kUnity - 2 * kLoadStep;
    CHECK(worth_sending(a, b));
    b = a;
    b.model[0].airspeed = 151;
    CHECK_FALSE(worth_sending(a, b));
    b.model[0].airspeed = 152;
    CHECK(worth_sending(a, b));
    b = a;
    b.model[0].firing = false; // stopped
    CHECK(worth_sending(a, b));
    b = a;
    b.model[0].rpm = 0; // spun down: always sent
    CHECK(worth_sending(a, b));
    // The overrun by kLoadStep, but coming or ending at any change, so a dive's pops stop with it.
    b = a;
    b.model[0].overrun = kLoadStep;
    CHECK(worth_sending(a, b));
    a.model[0].overrun = kUnity / 2;
    b = a;
    b.model[0].overrun = kUnity / 2 + kLoadStep;
    CHECK_FALSE(worth_sending(a, b));
    b.model[0].overrun = kUnity / 2 + 2 * kLoadStep;
    CHECK(worth_sending(a, b));
    // The high-cut's scale (sound.engine_highcut) at any change.
    b = a;
    b.model[0].highcut = kUnity - 1;
    CHECK(worth_sending(a, b));
}

// ---- A dive's afterfire (decided 47) ----

TEST_CASE("Level speed: where the flight model settles hands-off at a throttle, its top speed at "
          "full, the stall's margin where it can't fly level") {
    const Rules rules;
    for (const PlaneId id : {PlaneId::Spitfire9, PlaneId::Bf110C, PlaneId::P47D, PlaneId::Fw190A8,
                             PlaneId::Hurricane1}) {
        CAPTURE(static_cast<int>(id));
        const PlaneRules& plane = rules.planes[static_cast<std::size_t>(id)];
        const FlightParams& f = plane.flight;
        const float hold = stall_speed_at(f, 0.0f) + f.stall_margin_u_s;
        CHECK(level_speed_u_s(plane.aero, f, 1.0f) ==
              doctest::Approx(f.max_level_u_s).epsilon(0.005));
        CHECK(level_speed_u_s(plane.aero, f, 0.0f) == doctest::Approx(hold));
        float last = 0.0f;
        for (int pct = 0; pct <= 100; pct += 5) {
            const float t = static_cast<float>(pct) / 100.0f;
            const float level = level_speed_u_s(plane.aero, f, t);
            CHECK(level >= last); // more throttle, never slower
            last = level;
            if (level > hold + 1.0f) {
                // Where the thrust meets the drag.
                CHECK(thrust(plane.aero, level, t) ==
                      doctest::Approx(drag(plane.aero, f, level)).epsilon(0.001));
            }
        }
        // Flown hands-off for two minutes from a dive's speed, the flight model settles there.
        for (const float t : {0.2f, 0.5f, 0.75f, 1.0f}) {
            CAPTURE(t);
            Body b = start_body(f, 0.0f, 0.0f, 0.0f);
            b.z = 600.0f;
            b.speed_u_s = 1.3f * f.max_level_u_s;
            b.throttle = t;
            for (int i = 0; i < 120 * kTicksPerSecond; ++i) {
                fly(b, InputCommand{}, f, plane.aero, kTickSeconds);
            }
            CHECK(b.speed_u_s == doctest::Approx(level_speed_u_s(plane.aero, f, t)).epsilon(0.02));
        }
    }
}

TEST_CASE("Overrun: none in level flight at any throttle, none at kOverrunThrottle and up in any "
          "dive, rising as the throttle comes back and the dive gets faster") {
    const Rules rules;
    for (const PlaneId id : {PlaneId::Spitfire9, PlaneId::Bf110C, PlaneId::P47D}) {
        CAPTURE(static_cast<int>(id));
        const PlaneRules& plane = rules.planes[static_cast<std::size_t>(id)];
        const FlightParams& f = plane.flight;
        const auto at = [&](float t, float v) {
            return overrun_of(t, v, level_speed_u_s(plane.aero, f, t), f);
        };
        for (int pct = 0; pct <= 100; pct += 5) {
            const float t = static_cast<float>(pct) / 100.0f;
            CAPTURE(t);
            const float level = level_speed_u_s(plane.aero, f, t);
            // Level flight, and a little over it (kOverrunFrom of its top speed): nothing.
            CHECK(at(t, level) == 0.0f);
            CHECK(at(t, level + 0.9f * kOverrunFrom * f.max_level_u_s) == 0.0f);
            // The throttle up at kOverrunThrottle or more: nothing, however fast the dive.
            if (t >= kOverrunThrottle) {
                for (float v = level; v <= f.dive_limit_u_s; v += 10.0f) {
                    CHECK(at(t, v) == 0.0f);
                }
                CHECK(at(t, f.dive_limit_u_s) == 0.0f);
            }
        }
        // Rising with both: a faster dive at a throttle back, and a throttle further back in a
        // dive.
        float last = 0.0f;
        for (float v = f.max_level_u_s * 0.5f; v <= f.dive_limit_u_s; v += 10.0f) {
            const float o = at(0.1f, v);
            CHECK(o >= last);
            last = o;
        }
        CHECK(last > 0.6f);
        last = 0.0f;
        for (int pct = 30; pct >= 0; pct -= 2) {
            const float o = at(static_cast<float>(pct) / 100.0f, 1.2f * f.max_level_u_s);
            CHECK(o >= last);
            last = o;
        }
        CHECK(last > 0.4f);
        // All of it: a closed throttle at the dive limit.
        CHECK(at(0.0f, f.dive_limit_u_s) == doctest::Approx(1.0f));
        CHECK(at(0.0f, f.dive_limit_u_s + 50.0f) == doctest::Approx(1.0f));
        CHECK(at(0.15f, 1.2f * f.max_level_u_s) < at(0.0f, 1.2f * f.max_level_u_s));
        CHECK(at(0.15f, 1.2f * f.max_level_u_s) > 0.0f);
    }
}

TEST_CASE("Overrun: a plane's is the whole sum's exactly, though one slow enough is given 0 before "
          "its level speed is looked for") {
    // body_overrun's early-out (the review of C's fixes): no faster than the stall's margin plus
    // kOverrunFrom of its top speed, it can't be past where overrun_of's dive starts.
    const Rules rules;
    for (int type = 0; type < kPlaneTypes; ++type) {
        CAPTURE(type);
        Body b = flying(static_cast<PlaneId>(type), 0.0f, 0.0f, 100.0f, 0.0f, 0.0f);
        const PlaneRules& plane = plane_of(rules, b);
        const FlightParams& f = plane.flight;
        const Aero a = aero_now(b, plane, handling_of(b, plane.damage));
        const float early = stall_speed_at(f, 0.0f) + f.stall_margin_u_s +
                            kOverrunFrom * f.max_level_u_s; // about where it ends
        for (const float t : {0.0f, 0.1f, 0.2f, 0.29f}) {
            CAPTURE(t);
            b.throttle = t;
            const float level = level_speed_u_s(a, f, t);
            const auto same = [&](float v) {
                CAPTURE(v);
                b.speed_u_s = v;
                CHECK(body_overrun(b, rules) == overrun_of(t, v, level, f));
            };
            for (float v = 0.0f; v <= 1.1f * f.dive_limit_u_s; v += 2.0f) {
                same(v);
            }
            // Each side of the early-out's edge and of the dive's start, a float step apart.
            for (const float edge : {early, level + kOverrunFrom * f.max_level_u_s}) {
                float v = edge;
                for (int k = 0; k < 4; ++k) {
                    v = std::nextafter(v, 0.0f);
                }
                for (int k = 0; k < 8; ++k, v = std::nextafter(v, 1e9f)) {
                    same(v);
                }
            }
        }
    }
}

TEST_CASE("Model: a dive with the throttle back sends each running engine's overrun; none level, "
          "at full throttle, or from a dead engine") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Merlin});
    const PlaneRules& spit = rig.rules.planes[static_cast<std::size_t>(PlaneId::Spitfire9)];
    const float level = level_speed_u_s(spit.aero, spit.flight, 0.6f);
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, level)};
    rig.bodies[0].throttle = 0.6f;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].overrun == 0); // level
    // Throttle shut, diving at its dive limit: all of it.
    rig.bodies[0].throttle = 0.0f;
    rig.bodies[0].speed_u_s = spit.flight.dive_limit_u_s;
    rig.tick = 6;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].overrun == kUnity);
    CHECK(rig.of(0).model[0].overrun ==
          std::lround(body_overrun(rig.bodies[0], rig.rules) * kUnity));
    // Full throttle in the same dive: none.
    rig.bodies[0].throttle = 1.0f;
    rig.tick = 12;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].overrun == 0);
    // Its engine stopped (out of fuel): spinning down, it fires nothing and pops nothing.
    rig.bodies[0].throttle = 0.0f;
    rig.bodies[0].engine_on = false;
    rig.tick = 18;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].overrun == 0);
    // A twin with one engine shot out: the other's overrun only.
    Rig twin;
    on_model(twin, {EngineFamily::Merlin});
    Body mossie = flying(PlaneId::Mosquito6, 0.0f, 0.0f, 100.0f, 0.0f, 380.0f);
    mossie.throttle = 0.0f;
    mossie.damage.engines = 2;
    mossie.damage.engine2 = 0.0f;
    twin.bodies = {mossie};
    (void)twin.frame();
    CHECK(twin.of(0).model[0].overrun > kUnity / 2);
    CHECK(twin.of(0).model[1].overrun == 0);
    // Not flying: none.
    Body down = rig.bodies[0];
    down.engine_on = true;
    down.outcome = Outcome::Crashed;
    CHECK(body_overrun(down, rig.rules) == 0.0f);
}

TEST_CASE("Model: each engine plays at sound.engine_highcut's scale (decided 50), sent again when "
          "it's changed") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage});
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)rig.frame();
    CHECK(rig.of(0).model[0].highcut == kUnity);
    rig.p.engine_highcut = 0.5f;
    const std::vector<EngineAction> out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Set, 0) == 1);
    CHECK(rig.of(0).model[0].highcut == highcut_q16(0.5f));
}

TEST_CASE("Model: a Start the front end had no voice for (its bank not handed over yet) is "
          "started again next frame") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage});
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    std::vector<EngineAction> out = rig.frame();
    REQUIRE(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    // The front end had no voice for it (game/audio's start_engine before its bank had the
    // family's build): it lets the slot go.
    const int slot = rig.slot_of(0);
    rig.listen.forget(slot);
    rig.on[static_cast<std::size_t>(slot)] = false;
    rig.body[static_cast<std::size_t>(slot)] = -1;
    rig.tick = 6;
    out = rig.frame();
    CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
    CHECK(count_kind(out, EngineAction::Kind::Stop) == 0);
    CHECK(rig.slot_of(0) >= 0);
    // Then it's kept as any other: nothing more while nothing moves.
    CHECK(rig.frame().empty());
    // A slot out of range is let alone.
    rig.listen.forget(-1);
    rig.listen.forget(kEngineSlots);
    CHECK(rig.frame().empty());
}

// ---- The voice limit (#408, design/sound_guns.md) ----

namespace {

// The audio thread's notice that `body`'s voice is gone, as game/engine_sounds passes it on.
void drop(Rig& rig, int body) {
    const int slot = rig.slot_of(body);
    REQUIRE(slot >= 0);
    rig.on[static_cast<std::size_t>(slot)] = false; // a Set or a Stop for it now would fail
    rig.body[static_cast<std::size_t>(slot)] = -1;
    rig.listen.dropped(slot);
}

} // namespace

TEST_CASE("Your own engine starts kept, on its recipe or the model; no other plane's does") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig rig;
        if (model) {
            on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
        }
        rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                      flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                      flying(PlaneId::Bf110C, -600.0f, 300.0f, 110.0f, 90.0f, 220.0f)};
        (void)rig.frame();
        REQUIRE(rig.playing() == 3);
        CHECK(start_of(rig, 0).keep);
        CHECK_FALSE(start_of(rig, 1).keep);
        CHECK_FALSE(start_of(rig, 2).keep);
        // In another seat, yours is the kept one.
        Rig seat;
        seat.bodies = rig.bodies;
        (void)seat.frame(2, 2);
        REQUIRE(seat.playing() == 3);
        CHECK_FALSE(start_of(seat, 0).keep);
        CHECK(start_of(seat, 2).keep);
        // Shot down and watching a teammate, from the camera: no one's.
        Rig down;
        down.bodies = rig.bodies;
        down.bodies[0].outcome = Outcome::Crashed;
        (void)down.frame(1, 0);
        REQUIRE(down.playing() == 2);
        CHECK_FALSE(start_of(down, 1).keep);
        CHECK_FALSE(start_of(down, 2).keep);
    }
}

TEST_CASE(
    "In a joined game your own engine's revs run on your own ticks and every other plane's on "
    "the tick shown, so late snapshots hold the others' alone (decided 43)") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
    rig.joined = true;
    rig.tick = 5000;
    rig.own = 40;
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                  flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f)};
    (void)rig.frame();
    const double yours = rpm_of(rig.of(0).model[0]);
    const double theirs = rpm_of(rig.of(1).model[0]);
    // Both throttles close; the tick shown stands still for half a second while you fly on.
    rig.bodies[0].throttle = 0.0f;
    rig.bodies[1].throttle = 0.0f;
    for (int t = 0; t < 30; ++t) {
        ++rig.own;
        (void)rig.frame();
    }
    CHECK(rpm_of(rig.of(0).model[0]) < 0.5 * yours);
    CHECK(rpm_of(rig.of(1).model[0]) == doctest::Approx(theirs));
    // It moves on, two ticks at a time: theirs fall as they would have.
    for (int t = 0; t < 30; ++t) {
        ++rig.own;
        rig.tick += 2;
        (void)rig.frame();
    }
    CHECK(rpm_of(rig.of(1).model[0]) < 0.4 * theirs);
    // On this PC, or hosting, one clock for all.
    CHECK(RevsClocks::world(7).own == 7);
    CHECK(RevsClocks::world(7).shown == 7);
}

TEST_CASE("Engines dropped come back once there's room, the nearest first, one a tick; your own "
          "never waits") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig rig;
        if (model) {
            on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
        }
        rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
        for (const float x : {900.0f, 300.0f, 600.0f}) {
            rig.bodies.push_back(flying(PlaneId::Bf109E3, x, 0.0f, 100.0f, 0.0f, 200.0f));
        }
        (void)rig.frame();
        REQUIRE(rig.playing() == 4);
        CHECK_FALSE(rig.listen.waiting());
        drop(rig, 1);
        drop(rig, 2);
        drop(rig, 3);
        // No room: nothing, however long.
        for (int t = 0; t < 100; ++t) {
            ++rig.tick;
            CHECK(count_kind(rig.frame(), EngineAction::Kind::Start) == 0);
            CHECK(rig.listen.waiting());
        }
        // Room for them all: the nearest (body 2, 300 u off), and no other in the same tick,
        // however many frames it's drawn for.
        rig.room = 5;
        ++rig.tick;
        std::vector<EngineAction> out = rig.frame();
        CHECK(count_kind(out, EngineAction::Kind::Start) == 1);
        CHECK(count_kind(out, EngineAction::Kind::Start, 2) == 1);
        CHECK_FALSE(start_of(rig, 2).keep);
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start) == 0);
        // The next tick the next nearest, then the last; then none waits.
        ++rig.tick;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start, 3) == 1);
        CHECK(rig.listen.waiting());
        ++rig.tick;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start, 1) == 1);
        CHECK_FALSE(rig.listen.waiting());
        CHECK(rig.playing() == 4);
        // Dropped again right after coming back: not before kBackAgainTicks have gone by, though
        // there's room all along. One that hasn't come back lately isn't held up by it.
        drop(rig, 1);
        const std::uint32_t from = rig.tick;
        while (rig.tick - from < kBackAgainTicks - 1) {
            ++rig.tick;
            CHECK(count_kind(rig.frame(), EngineAction::Kind::Start) == 0);
        }
        ++rig.tick;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start, 1) == 1);
        // Your own: at once, with no room at all, kept.
        rig.room = 0;
        drop(rig, 0);
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start, 0) == 1);
        CHECK(start_of(rig, 0).keep);
    }
}

TEST_CASE("Your own engine, dropped while you watch from the camera and silent there with no room, "
          "comes back as soon as you hear from your cockpit, with no room still, kept") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig rig;
        if (model) {
            on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
        }
        rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f), // you
                      flying(PlaneId::Bf109E3, 300.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                      flying(PlaneId::Bf109E3, 600.0f, 0.0f, 100.0f, 0.0f, 200.0f)};
        // The view on another plane while yours flies: heard from the camera, yours is one of the
        // others, so not kept.
        (void)rig.frame(1);
        REQUIRE(rig.playing() == 3);
        CHECK_FALSE(start_of(rig, 0).keep);
        drop(rig, 0);
        for (int t = 0; t < 100; ++t) {
            ++rig.tick;
            CHECK(count_kind(rig.frame(1), EngineAction::Kind::Start) == 0);
        }
        CHECK(rig.listen.waiting());
        // Back in your cockpit: the bed at once, with no room, kept and as loud as ever.
        ++rig.tick;
        std::vector<EngineAction> out = rig.frame(0);
        CHECK(count_kind(out, EngineAction::Kind::Start) == 1);
        REQUIRE(count_kind(out, EngineAction::Kind::Start, 0) == 1);
        CHECK(start_of(rig, 0).keep);
        CHECK(rig.of(0).gain == doctest::Approx(0.4f));
        CHECK_FALSE(rig.listen.waiting());
        // Once: nothing more for it while nothing moves.
        CHECK(count_kind(rig.frame(0), EngineAction::Kind::Start) == 0);

        // Nor does it wait its turn: back from the camera a moment before and dropped again, with
        // another back this very tick.
        Rig turn;
        turn.recipes = rig.recipes;
        turn.recipes.recipe.fill(&turn.recipe);
        turn.bodies = rig.bodies;
        (void)turn.frame(1);
        drop(turn, 0);
        turn.room = 1;
        ++turn.tick;
        REQUIRE(count_kind(turn.frame(1), EngineAction::Kind::Start, 0) == 1);
        CHECK_FALSE(start_of(turn, 0).keep);
        drop(turn, 0);
        drop(turn, 2);
        ++turn.tick;
        REQUIRE(count_kind(turn.frame(1), EngineAction::Kind::Start, 2) == 1);
        turn.room = 0;
        out = turn.frame(0);
        CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
        CHECK(start_of(turn, 0).keep);
    }
}

TEST_CASE("An engine back from being dropped is on its revs as they are now, not started over") {
    Rig rig;
    on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
    rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                  flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f)};
    (void)rig.frame();
    const double full = rpm_of(rig.of(1).model[0]);
    drop(rig, 1);
    rig.bodies[1].throttle = 0.0f;
    for (int t = 0; t < 12; ++t) {
        ++rig.tick;
        (void)rig.frame();
    }
    rig.room = 1;
    ++rig.tick;
    REQUIRE(count_kind(rig.frame(), EngineAction::Kind::Start, 1) == 1);
    const double now = rpm_of(rig.of(1).model[0]);
    CHECK(now < full * 0.9); // on their way down,
    CHECK(now > full * 0.3); // not there yet
}

TEST_CASE(
    "An engine whose voice was dropped is let go: silent while it's heard with no room, started "
    "again once it's heard afresh; your own, at once") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig rig;
        if (model) {
            on_model(rig, {EngineFamily::Merlin2Stage, EngineFamily::Db60x});
        }
        rig.bodies = {flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                      flying(PlaneId::Bf109E3, 400.0f, 0.0f, 100.0f, 0.0f, 200.0f),
                      flying(PlaneId::Bf109E3, 900.0f, 0.0f, 100.0f, 0.0f, 200.0f)};
        (void)rig.frame();
        REQUIRE(rig.playing() == 3);
        drop(rig, 1);
        // Nothing for it, however it moves; the others carry on.
        for (int k = 0; k < 200; ++k) {
            ++rig.tick;
            rig.bodies[1].x -= 1.5f;
            rig.bodies[2].x -= 1.5f;
            const std::vector<EngineAction> out = rig.frame();
            CHECK(count_kind(out, EngineAction::Kind::Start) == 0);
            CHECK(count_kind(out, EngineAction::Kind::Stop) == 0);
        }
        CHECK(rig.playing() == 2);
        // Out of range: let go with no Stop. Back in range: started again, once.
        rig.bodies[1].x = 50'000.0f;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Stop) == 0);
        rig.bodies[1].x = 300.0f;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start, 1) == 1);
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start) == 0);
        CHECK(rig.playing() == 3);

        // Its engine stopped while it's silent: gone with no spinning down; running again, heard
        // afresh.
        drop(rig, 1);
        rig.bodies[1].outcome = Outcome::Crashed;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Stop) == 0);
        rig.bodies[1].outcome = Outcome::Flying;
        CHECK(count_kind(rig.frame(), EngineAction::Kind::Start, 1) == 1);

        // Your own: started again by the next plan, kept.
        drop(rig, 0);
        const std::vector<EngineAction> out = rig.frame();
        CHECK(count_kind(out, EngineAction::Kind::Start) == 1);
        CHECK(count_kind(out, EngineAction::Kind::Start, 0) == 1);
        CHECK(start_of(rig, 0).keep);

        // No flight: only what plays is stopped, and nothing stays silent after it.
        drop(rig, 2);
        std::vector<EngineAction> stop;
        rig.listen.stop_all(stop);
        rig.carry_out(stop);
        CHECK(count_kind(stop, EngineAction::Kind::Stop) == 2);
        CHECK(rig.playing() == 0);
        (void)rig.frame();
        CHECK(rig.playing() == 3);
        // A slot out of range is let alone.
        rig.listen.dropped(-1);
        rig.listen.dropped(kEngineSlots);
        CHECK(rig.frame().empty());
    }
}

TEST_CASE(
    "With the effects full of engines, none is started and dropped over and over; your own is "
    "never cut; and room lets one back") {
    Rig rig;
    rig.bodies.push_back(flying(PlaneId::Spitfire9, 0.0f, 0.0f, 100.0f, 0.0f, 200.0f)); // you
    for (int k = 1; k <= 8; ++k) {
        rig.bodies.push_back(
            flying(PlaneId::Bf109E3, 150.0f * static_cast<float>(k), 0.0f, 100.0f, 0.0f, 200.0f));
    }
    Mixer m(4, 1); // room for yours and three more
    std::array<VoiceId, kEngineSlots> ids{};
    std::array<int, 9> starts{};
    std::vector<std::int16_t> out(256 * 2);
    for (int t = 0; t < 1200; ++t) {
        ++rig.tick;
        // They weave in and out, so the loudest three keep changing.
        for (std::size_t b = 1; b < rig.bodies.size(); ++b) {
            const auto k = static_cast<float>(b);
            rig.bodies[b].x = 150.0f * k + 140.0f * std::sin(static_cast<float>(t) * 0.02f * k);
        }
        std::vector<int> gone;                  // the slots the mixer's notices name
        rig.room = m.free_voices(Bus::Effects); // none, all along
        for (const EngineAction& a : rig.frame()) {
            VoiceId& id = ids[static_cast<std::size_t>(a.slot)];
            if (a.kind == EngineAction::Kind::Set) {
                m.set(id, a.params);
            } else if (a.kind == EngineAction::Kind::Stop) {
                m.stop(id);
                id = VoiceId{};
            } else {
                PlayOptions how;
                how.keep = a.keep;
                ++starts[static_cast<std::size_t>(a.body)];
                id = m.play_continuous(rig.recipe, a.params, how);
                if (!id.valid()) {
                    gone.push_back(a.slot); // refused
                }
                const VoiceId d = m.take_dropped();
                for (std::size_t s = 0; s < ids.size() && d.valid(); ++s) {
                    if (ids[s] == d) {
                        gone.push_back(static_cast<int>(s));
                    }
                }
            }
        }
        for (const int s : gone) {
            const auto i = static_cast<std::size_t>(s);
            REQUIRE(rig.body[i] != 0); // never yours
            ids[i] = VoiceId{};
            drop(rig, rig.body[i]);
        }
        m.mix(out.data(), 256);
    }
    CHECK(starts[0] == 1);
    CHECK(m.kept(ids[static_cast<std::size_t>(rig.slot_of(0))]));
    for (std::size_t b = 1; b < starts.size(); ++b) {
        CAPTURE(b);
        CHECK(starts[b] == 1); // heard throughout: once each, and those with no voice left silent
    }
    CHECK(rig.playing() == 4);
    // One of those playing gone for good: its voice free once it's faded, one that was waiting
    // takes it, and only one.
    int left = 1;
    while (rig.slot_of(left) < 0) {
        ++left;
    }
    rig.bodies[static_cast<std::size_t>(left)].outcome = Outcome::Crashed;
    int back = 0;
    for (int t = 0; t < 240; ++t) {
        ++rig.tick;
        rig.room = m.free_voices(Bus::Effects);
        for (const EngineAction& a : rig.frame()) {
            VoiceId& id = ids[static_cast<std::size_t>(a.slot)];
            if (a.kind == EngineAction::Kind::Set) {
                m.set(id, a.params);
            } else if (a.kind == EngineAction::Kind::Stop) {
                m.stop(id);
                id = VoiceId{};
            } else {
                id = m.play_continuous(rig.recipe, a.params);
                REQUIRE(id.valid());
                CHECK_FALSE(m.take_dropped().valid()); // nothing ended for it
                ++back;
            }
        }
        m.mix(out.data(), 256);
    }
    CHECK(back == 1);
    CHECK(rig.playing() == 4);
}

// ---- Hurt, dying and racing (#410) ----

TEST_CASE(
    "Rough: an engine is whole down to two thirds of its health, then misses more and more, to a "
    "quarter; it knocks from a third, and coughs near its end") {
    const SoundParams p;
    DamageParams d;
    Body b;
    const auto at = [&](float health) {
        b.damage.engine = d.engine_hp * health;
        return engine_faults(b, 0, d, p, -1.0f);
    };
    CHECK(at(1.0f) == EngineFaults{});
    CHECK(at(0.67f) == EngineFaults{});
    const EngineFaults first = at(0.66f); // as the smoke starts: now and then
    CHECK(first.miss > 0);
    CHECK(first.miss < kUnity / 50);
    CHECK(first.knock == 0);
    CHECK(first.cough == 0);
    std::int32_t last = first.miss;
    for (float h = 0.6f; h > 0.0f; h -= 0.05f) {
        CAPTURE(h);
        const EngineFaults f = at(h);
        CHECK(f.miss > last);
        CHECK((f.knock > 0) == (h <= d.fire.ignite_share));
        last = f.miss;
    }
    const EngineFaults worst = at(0.001f);
    CHECK(worst.miss == doctest::Approx(kUnity / 4).epsilon(0.02));
    CHECK(worst.cough > kUnity * 9 / 10);
    CHECK(worst.knock == doctest::Approx(kUnity).epsilon(0.02));
    // The last three seconds of fuel; and more of it than that, or not known, says nothing.
    b.damage.engine = d.engine_hp;
    CHECK(engine_faults(b, 0, d, p, 3.1f) == EngineFaults{});
    CHECK(engine_faults(b, 0, d, p, 1.5f).starve == doctest::Approx(kUnity / 2).epsilon(0.01));
    CHECK(engine_faults(b, 0, d, p, 0.0f).starve == kUnity);
}

TEST_CASE(
    "Rough by its health alone: limp mode says nothing more, so a joined game, which isn't told of "
    "another plane's, hears the same") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig host;
        if (model) {
            on_model(host, {EngineFamily::Db60x});
        }
        host.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                       flying(PlaneId::Bf109G6, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
        host.bodies[1].damage.engine = 9.0f;
        host.bodies[1].damage.limp = true;
        host.bodies[1].damage.put_out[0] = true;
        Rig joined;
        joined.recipes = host.recipes;
        joined.recipes.recipe.fill(&joined.recipe);
        joined.bodies = {host.bodies[0], seen_body(host.bodies[1])};
        CHECK_FALSE(joined.bodies[1].damage.limp);
        (void)host.frame();
        (void)joined.frame();
        CHECK(host.of(1).model[0].faults.miss > 0);
        CHECK(host.of(1).model[0].faults.knock > 0);
        CHECK(host.of(1).model[0].faults == joined.of(1).model[0].faults);
        CHECK(host.of(0).model[0].faults == EngineFaults{}); // yours is whole
    }
}

TEST_CASE("An engine getting worse is told as it goes, and only when there's something to tell") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig rig;
        if (model) {
            on_model(rig, {EngineFamily::Merlin});
        }
        rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
        const float full = plane_of(rig.rules, rig.bodies[0]).damage.engine_hp;
        (void)rig.frame();
        std::int32_t miss = 0;
        std::int32_t knock = 0;
        for (const float health : {0.5f, 0.3f, 0.1f}) {
            CAPTURE(health);
            rig.bodies[0].damage.engine = health * full;
            CHECK(count_kind(rig.frame(), EngineAction::Kind::Set, 0) == 1);
            CHECK(rig.of(0).model[0].faults.miss > miss);
            CHECK((rig.of(0).model[0].faults.knock > knock) == (health < 0.34f));
            miss = rig.of(0).model[0].faults.miss;
            knock = rig.of(0).model[0].faults.knock;
            CHECK(rig.frame().empty()); // no news
        }
    }
}

TEST_CASE("Each engine of a twin runs rough by itself, on the model or its recipe") {
    for (const bool model : {false, true}) {
        CAPTURE(model);
        Rig rig;
        if (model) {
            on_model(rig, {EngineFamily::Db60x});
        }
        rig.bodies = {flying(PlaneId::Bf110C, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
        rig.bodies[0].damage.engines = 2;
        rig.bodies[0].damage.engine2 = 5.0f;
        (void)rig.frame();
        CHECK(rig.of(0).model[0].faults == EngineFaults{});
        CHECK(rig.of(0).model[0].firing);
        CHECK(rig.of(0).model[1].faults.miss > 0);
        CHECK(rpm_of(rig.of(0).model[1]) > 2000.0); // (its knock's, on the recipe too)
    }
}

TEST_CASE(
    "Each EngineStop has its own way to die: shot out, burnt out, out of fuel, the tank ruptured; "
    "and the jet's") {
    struct Way {
        EngineStop stop;
        PlaneId plane;
        EngineEnd end;
        std::int32_t ms;
    };
    for (const Way& w : {Way{EngineStop::ShotOut, PlaneId::Bf109E3, EngineEnd::ShotOut, 1200},
                         Way{EngineStop::BurnedOut, PlaneId::Bf109E3, EngineEnd::BurntOut, 800},
                         Way{EngineStop::OutOfFuel, PlaneId::Bf109E3, EngineEnd::Starved, 3000},
                         Way{EngineStop::TankRuptured, PlaneId::Bf109E3, EngineEnd::Starved, 3000},
                         Way{EngineStop::ShotOut, PlaneId::F22A, EngineEnd::JetShotOut, 2200},
                         Way{EngineStop::BurnedOut, PlaneId::F22A, EngineEnd::JetShotOut, 2200},
                         Way{EngineStop::OutOfFuel, PlaneId::F22A, EngineEnd::JetStarved, 4000}}) {
        CAPTURE(static_cast<int>(w.stop));
        CAPTURE(static_cast<int>(w.plane));
        Rig rig;
        rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                      flying(w.plane, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
        Damage& d = rig.bodies[1].damage;
        d.engine = 0.2f;
        d.burning[0] = w.stop == EngineStop::BurnedOut;
        (void)rig.frame();
        rig.bodies[1].engine_on = false;
        d.stopped = w.stop;
        if (w.stop == EngineStop::ShotOut || w.stop == EngineStop::BurnedOut) {
            d.engine = 0.0f;
            d.burned = d.burning[0];
        } else {
            rig.bodies[1].fuel = 0.0f;
            d.fuselage = w.stop == EngineStop::TankRuptured ? 0.0f : d.fuselage;
        }
        ++rig.tick;
        (void)rig.frame();
        CHECK(rig.of(1).model[0].faults.end == w.end);
        CHECK(rig.of(1).model[0].faults.end_ms == w.ms);
        CHECK(until_let_go(rig, 1) > 0);
        // Once: it's never heard again.
        for (int t = 0; t < 60; ++t) {
            ++rig.tick;
            CHECK(rig.frame().empty());
        }
    }
    // An enemy falls the tick its engine goes (core/damage.hpp, start_engine_fall), so nothing
    // records why: by the fire's own flag.
    Body b;
    b.damage.engine = 0.0f;
    b.damage.going_down = true;
    b.damage.fall = Fall::Engine;
    CHECK(end_of(b, 0, false, 10.0f) == EngineEnd::ShotOut);
    b.damage.burned = true;
    CHECK(end_of(b, 0, false, 10.0f) == EngineEnd::BurntOut);
    // One of a twin's, the other running on: by its own fire and what it had left.
    Body t;
    t.damage.engines = 2;
    t.damage.engine2 = 0.0f;
    t.damage.burning[1] = true;
    CHECK(end_of(t, 1, false, 0.2f) == EngineEnd::BurntOut);
    CHECK(end_of(t, 1, false, 12.0f) == EngineEnd::ShotOut); // burning, but a hit took the rest
}

TEST_CASE(
    "Your own fuel is known: it coughs over the last three seconds, and then only fades; another's "
    "sputters from when it stops") {
    Rig rig;
    rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                  flying(PlaneId::Spitfire1, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    const PlaneRules& plane = plane_of(rig.rules, rig.bodies[0]);
    const float second = 1.0f / plane.flight.tank_s; // at full throttle
    CHECK(fuel_left_s(rig.bodies[0], rig.rules) == doctest::Approx(plane.flight.tank_s));
    for (Body& b : rig.bodies) {
        b.fuel = 5.0f * second;
    }
    (void)rig.frame();
    CHECK(rig.of(0).model[0].faults == EngineFaults{});
    for (Body& b : rig.bodies) {
        b.fuel = 1.0f * second;
    }
    ++rig.tick;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].faults.starve == doctest::Approx(kUnity * 2 / 3).epsilon(0.02));
    CHECK(rig.of(1).model[0].faults == EngineFaults{});
    for (Body& b : rig.bodies) {
        b.fuel = 0.0f;
        b.engine_on = false;
    }
    ++rig.tick;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].faults.end == EngineEnd::Starved);
    CHECK(rig.of(0).model[0].faults.end_ms == 900);
    CHECK(rig.of(1).model[0].faults.end_ms == 3000);
    // The F-22's jet has nothing to cough: it spools down when the fuel is gone.
    Rig jet;
    jet.bodies = {flying(PlaneId::F22A, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    jet.bodies[0].fuel = 1.0f / plane_of(jet.rules, jet.bodies[0]).flight.tank_s;
    CHECK(fuel_left_s(jet.bodies[0], jet.rules) < jet.p.sputter_s);
    (void)jet.frame();
    CHECK(jet.of(0).model[0].faults.starve == 0);
    // A tank that ruptures gives no warning, yours neither.
    Rig burst;
    burst.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)burst.frame();
    burst.bodies[0].fuel = 0.0f;
    burst.bodies[0].engine_on = false;
    burst.bodies[0].damage.fuselage = 0.0f;
    ++burst.tick;
    (void)burst.frame();
    CHECK(burst.of(0).model[0].faults.end_ms == 3000);
    // At idle the same fuel lasts longer; leaking, less.
    Body b = rig.bodies[0];
    b.fuel = 0.1f;
    const float full = fuel_left_s(b, rig.rules);
    b.throttle = 0.0f;
    CHECK(fuel_left_s(b, rig.rules) > 2.0f * full);
    b.damage.fuselage = 1.0f;
    CHECK(fuel_left_s(b, rig.rules) < full);
}

TEST_CASE(
    "Going down with a good engine, a plane races and howls till it hits the ground, and keeps its "
    "place among those heard") {
    for (const bool model : {false, true}) {
        for (const Fall fall : {Fall::Wing, Fall::Tail, Fall::Pilot}) {
            CAPTURE(model);
            CAPTURE(static_cast<int>(fall));
            Rig rig;
            if (model) {
                on_model(rig, {EngineFamily::Db60x});
            }
            rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                          flying(PlaneId::Bf109G6, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
            rig.bodies[1].throttle = 0.4f;
            (void)rig.frame();
            Body& b = rig.bodies[1];
            const FlightParams& f = plane_of(rig.rules, b).flight;
            b.engine_on = false; // (core/damage.cpp, go_down)
            b.damage.going_down = true;
            b.damage.fall = fall;
            b.speed_u_s = f.dive_limit_u_s;
            CHECK(engines_sound(b));
            CHECK_FALSE(engine_running(b)); // the tachometer's: 0, as ever
            for (int t = 0; t < 240; ++t) {
                ++rig.tick;
                CHECK(count_kind(rig.frame(), EngineAction::Kind::Stop) == 0);
            }
            REQUIRE(rig.slot_of(1) >= 0);
            if (model) {
                CHECK(rig.of(1).model[0].firing);
                CHECK(rig.of(1).model[0].load == kUnity);
                CHECK(rpm_of(rig.of(1).model[0]) == doctest::Approx(1.25 * 2800.0).epsilon(0.01));
            } else {
                CHECK(rig.of(1).rpm == doctest::Approx(1.25f).epsilon(0.01));
            }
            // It hits the ground: there it stops, with no spinning down.
            b.outcome = Outcome::ShotDown;
            ++rig.tick;
            CHECK(count_kind(rig.frame(), EngineAction::Kind::Stop, 1) == 1);
        }
    }
    // Slower, less; and never for a plane that isn't falling.
    const SoundParams p;
    Body b = flying(PlaneId::Bf109G6, 0.0f, 0.0f, 100.0f, 0.0f, 1.0f);
    const Rules rules;
    const FlightParams& f = plane_of(rules, b).flight;
    CHECK(race_of(b, f, p) == 0.0f);
    b.damage.going_down = true;
    CHECK(race_of(b, f, p) == 1.0f);
    b.speed_u_s = 10.0f * f.dive_limit_u_s;
    CHECK(race_of(b, f, p) == 1.25f);
    // The nearest eight, and one falling that's heard already among them, however near the rest.
    Rig crowd;
    crowd.p.engine_voices = 2;
    crowd.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                    flying(PlaneId::Bf109E3, 300.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)crowd.frame();
    crowd.bodies[1].engine_on = false;
    crowd.bodies[1].damage.going_down = true;
    for (int k = 0; k < 4; ++k) {
        crowd.bodies.push_back(
            flying(PlaneId::Bf109E3, 30.0f, 20.0f * static_cast<float>(k), 100.0f, 0.0f, 300.0f));
    }
    ++crowd.tick;
    (void)crowd.frame();
    CHECK(crowd.slot_of(1) >= 0);
    CHECK(crowd.playing() == 3);
}

TEST_CASE("Going down with no engine left, a plane's is silent: none starts, and one dying dies") {
    for (const bool fuel : {false, true}) {
        CAPTURE(fuel);
        Rig rig;
        rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                      flying(PlaneId::Bf109E3, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
        Body& b = rig.bodies[1];
        b.engine_on = false;
        b.damage.going_down = true;
        (fuel ? b.damage.engine : b.fuel) = 0.0f; // shot out, or the tank's gone
        (void)rig.frame();                        // first seen so
        CHECK(rig.slot_of(1) < 0);
        CHECK_FALSE(engines_sound(b));
    }
}

TEST_CASE("Late news: a death is heard once, when it comes; one that happened in a long gap, or in "
          "another battle, isn't") {
    const auto battle = [](Rig& rig) {
        rig.joined = true;
        rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                      flying(PlaneId::Bf109E3, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    };
    const auto kill = [](Rig& rig) {
        rig.bodies[1].engine_on = false;
        rig.bodies[1].damage.engine = 0.0f;
    };
    // The shown clock stands still and then moves on two at a time.
    Rig late;
    battle(late);
    late.tick = 1000;
    late.own = 50;
    (void)late.frame();
    for (int t = 0; t < 20; ++t) {
        ++late.own;
        (void)late.frame();
    }
    late.tick += 2;
    kill(late);
    (void)late.frame();
    CHECK(late.of(1).model[0].faults.end == EngineEnd::ShotOut);
    // A gap of a second: it's over by now.
    Rig gap;
    battle(gap);
    gap.tick = 1000;
    (void)gap.frame();
    gap.tick += 60;
    kill(gap);
    CHECK(count_kind(gap.frame(), EngineAction::Kind::Stop, 1) == 1);
    // A second game after the first, its clock starting again: the plane in that place was dead
    // before you came, and dies on nobody.
    Rig second;
    battle(second);
    second.tick = 9000;
    second.own = 8000;
    (void)second.frame();
    second.tick = 40;
    second.own = 3;
    kill(second);
    CHECK(count_kind(second.frame(), EngineAction::Kind::Stop, 1) == 1);
    // And one that lives in it is heard, and dies in its turn.
    battle(second);
    second.tick = 41;
    (void)second.frame();
    REQUIRE(second.slot_of(1) >= 0);
    CHECK(second.of(1).model[0].faults == EngineFaults{});
    second.tick = 42;
    kill(second);
    (void)second.frame();
    CHECK(second.of(1).model[0].faults.end == EngineEnd::ShotOut);
    // Its voice dropped as it died: it doesn't die again when there's room.
    Rig cut;
    battle(cut);
    (void)cut.frame();
    ++cut.tick;
    kill(cut);
    (void)cut.frame();
    cut.listen.dropped(cut.slot_of(1));
    cut.on[static_cast<std::size_t>(cut.slot_of(1))] = false;
    cut.room = 10;
    for (int t = 0; t < 120; ++t) {
        ++cut.tick;
        ++cut.own;
        CHECK(count_kind(cut.frame(), EngineAction::Kind::Start) == 0);
    }
}

namespace {

// The ends a listener has played by body: each once, as it began.
struct Ends {
    std::map<int, std::vector<EngineEnd>> of;
    std::map<int, EngineEnd> last;

    void take(const std::vector<EngineAction>& out) {
        for (const EngineAction& a : out) {
            if (a.kind == EngineAction::Kind::Stop) {
                last[a.body] = EngineEnd::None;
                continue;
            }
            const EngineEnd now = a.params.model[0].faults.end;
            if (now != EngineEnd::None && last[a.body] != now) {
                of[a.body].push_back(now);
            }
            last[a.body] = now;
        }
    }
};

} // namespace

TEST_CASE("A joined game hears every engine's trouble as its host does, through lost and late "
          "snapshots, and nothing of it again in a second game") {
    // The host's battle of six players, each with its own trouble by the game's own rules, and what
    // player 1 makes of it from the messages alone, encoded and decoded.
    Rules rules;
    World w;
    for (int s = 0; s < 6; ++s) {
        rules.add_fit(Fit{PlaneId::Spitfire1, Outfit{}});
    }
    start_seats(w, rules, 6, 0b111111u);
    for (Body& b : w.bodies) {
        b.z = 150.0f;
    }
    HostSync host(6);
    ClientSync player;
    GameStart start;
    start.seed = 5;
    start.occupied = 0b111111u;
    start.rules = w.match.rules;
    start.fits = rules.fits;
    Rules theirs;
    add_fits(theirs, start);
    player.start(start, 1, theirs);

    Recipe recipe = engine_recipe();
    EngineRecipes recipes;
    recipes.recipe.fill(&recipe);
    SoundParams p;
    p.range_u = 1e6f;
    EngineListen at_host;
    EngineListen at_player;
    Ends host_ends;
    Ends player_ends;
    std::map<int, std::int32_t> rough_host;
    std::map<int, std::int32_t> rough_player;
    std::map<int, float> raced_host;
    std::map<int, float> raced_player;
    std::vector<std::pair<int, std::vector<std::uint8_t>>> on_way;
    const auto feed = [&](ClientSync& to, int now) {
        for (std::size_t i = 0; i < on_way.size();) {
            if (on_way[i].first > now) {
                ++i;
                continue;
            }
            Snapshot s;
            if (decode(on_way[i].second, s)) {
                to.on_snapshot(s, theirs);
            }
            on_way.erase(on_way.begin() + static_cast<std::ptrdiff_t>(i));
        }
    };
    const auto hear = [&](EngineListen& listen, const std::vector<Body>& bodies, const Rules& by,
                          const RevsClocks& clocks, Ends& ends) {
        Listener l;
        l.you = 1;
        l.eye = 1;
        const Body& b = bodies[1];
        l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        std::vector<EngineAction> out;
        listen.plan(bodies, by, l, recipes, p, out, clocks, RevsParams{}, 40);
        ends.take(out);
        return out;
    };
    int sent = 0;
    const auto run = [&](ClientSync& to, int from, int until, const auto& happens) {
        for (int t = from; t < until; ++t) {
            happens(t);
            host.inputs(1, to.tick(InputCommand{}, theirs));
            step(w, host.commands(InputCommand{}), rules);
            host.stepped(w);
            if (HostSync::snapshot_tick(w.tick, 30.0f) && ++sent % 5 != 0) { // every fifth lost,
                on_way.push_back(
                    {t + 3 + (sent % 3), encode(host.snapshot(w, 1))}); // the rest late
            }
            feed(to, t);
            for (const EngineAction& a :
                 hear(at_host, w.bodies, rules,
                      RevsClocks::world(static_cast<std::uint32_t>(w.tick)), host_ends)) {
                rough_host[a.body] = std::max(rough_host[a.body], a.params.model[0].faults.miss);
                raced_host[a.body] = std::max(raced_host[a.body], a.params.rpm);
            }
            const World& seen = to.world();
            for (const EngineAction& a :
                 hear(at_player, seen.bodies, theirs, RevsClocks::client(to.sequence(), to.shown()),
                      player_ends)) {
                rough_player[a.body] =
                    std::max(rough_player[a.body], a.params.model[0].faults.miss);
                raced_player[a.body] = std::max(raced_player[a.body], a.params.rpm);
            }
        }
    };
    const float full = plane_of(rules, w.bodies[0]).damage.engine_hp;
    const float tick_of_fuel = 1.0f / (plane_of(rules, w.bodies[1]).flight.tank_s * 60.0f);
    bool given = false;
    run(player, 0, 700, [&](int t) {
        if (t == 100) {
            w.bodies[4].damage.engine = 0.2f * full; // rough
        } else if (t == 150) {
            w.bodies[0].damage.engine = 0.0f; // shot out
            w.bodies[0].engine_on = false;
        } else if (t == 180) {
            w.bodies[2].damage.engine = 1.0f; // burning, by the fire's own rules
            w.bodies[2].damage.burning[0] = true;
            w.bodies[2].damage.bottles = 0;
        } else if (t == 200) {
            w.bodies[3].fuel = 0.001f; // the last of it, by the flight's
        } else if (t == 440) {
            w.bodies[1].fuel = 0.0005f; // and yours
        } else if (w.bodies[1].fuel > 0.0f && w.bodies[1].fuel < 3.0f * tick_of_fuel && !given) {
            // As it runs out the host finds you a few ticks' more: you've flown on ahead of it on
            // your own reckoning, so your engine has died, and comes back, and dies.
            given = true;
            w.bodies[1].fuel += 5.0f * tick_of_fuel;
        } else if (t == 300) {
            Damage& d = w.bodies[5].damage; // going down, its engine good
            d.going_down = true;
            d.fall = Fall::Pilot;
            d.course_deg = w.bodies[5].heading_deg;
            d.dive_deg = -20.0f;
            w.bodies[5].engine_on = false;
        }
    });
    CHECK(given);
    const std::map<int, std::vector<EngineEnd>> all{{0, {EngineEnd::ShotOut}},
                                                    {1, {EngineEnd::Starved}},
                                                    {2, {EngineEnd::BurntOut}},
                                                    {3, {EngineEnd::Starved}}};
    CHECK(host_ends.of == all);
    CHECK(player_ends.of == all);
    CHECK(rough_host[4] > 0);
    CHECK(rough_player[4] == doctest::Approx(rough_host[4]).epsilon(0.02));
    CHECK(raced_host[5] > 1.02f);
    CHECK(raced_player[5] == doctest::Approx(raced_host[5]).epsilon(0.03));

    // Joining late: the dead are silent, and none of them dies again.
    ClientSync late;
    late.start(start, 1, theirs);
    on_way.clear();
    at_player = EngineListen{};
    player_ends = Ends{};
    run(late, 700, 900, [](int) {});
    CHECK(player_ends.of.empty());
    // A second game after it, the listener as the first left it, clocks from the start: everyone
    // whole again, then one shot out.
    World again;
    start_seats(again, rules, 6, 0b111111u);
    for (Body& b : again.bodies) {
        b.z = 150.0f;
    }
    w = again;
    host = HostSync(6);
    ClientSync second;
    second.start(start, 1, theirs);
    on_way.clear();
    at_host = EngineListen{};
    host_ends = Ends{};
    run(second, 0, 300, [&](int t) {
        if (t == 200) {
            w.bodies[0].damage.engine = 0.0f;
            w.bodies[0].engine_on = false;
        } else if (t == 230) { // and yours, by the host's word alone
            w.bodies[1].damage.engine = 0.0f;
            w.bodies[1].engine_on = false;
        }
    });
    CHECK(host_ends.of == std::map<int, std::vector<EngineEnd>>{{0, {EngineEnd::ShotOut}},
                                                                {1, {EngineEnd::ShotOut}}});
    CHECK(player_ends.of == host_ends.of);
}

TEST_CASE(
    "An engine that comes back for a few ticks as it dies goes on dying; for good, it's whole") {
    Rig rig;
    rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)rig.frame();
    const auto fuel = [&rig](float left) {
        rig.bodies[0].fuel = left;
        rig.bodies[0].engine_on = left > 0.0f;
        ++rig.tick;
        (void)rig.frame();
    };
    fuel(0.0f);
    REQUIRE(rig.of(0).model[0].faults.end == EngineEnd::Starved);
    for (int t = 0; t < 6; ++t) {
        fuel(1.0f);
        CHECK(rig.of(0).model[0].faults.end == EngineEnd::Starved);
        CHECK_FALSE(rig.of(0).model[0].firing);
    }
    fuel(0.0f);
    CHECK(rig.of(0).model[0].faults.end == EngineEnd::Starved);
    for (std::uint32_t t = 0; t <= kBackToLifeTicks; ++t) {
        fuel(1.0f);
    }
    CHECK(rig.of(0).model[0].faults == EngineFaults{});
    CHECK(rig.of(0).model[0].firing);
}

TEST_CASE("It backfires as it coughs and on its last fuel, by the tuning: never in the other "
          "deaths, whole, or the jet") {
    Rig rig;
    rig.bodies = {flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                  flying(PlaneId::Bf109E3, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                  flying(PlaneId::Bf109E3, 200.0f, 0.0f, 100.0f, 0.0f, 300.0f),
                  flying(PlaneId::F22A, 300.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    (void)rig.frame();
    CHECK(rig.of(0).model[0].faults.bang == 0);
    rig.bodies[0].damage.engine = 2.0f;
    ++rig.tick;
    (void)rig.frame();
    REQUIRE(rig.of(0).model[0].faults.cough > 0);
    CHECK(rig.of(0).model[0].faults.bang == static_cast<std::int32_t>(rig.p.backfire * kUnity));
    for (std::size_t k = 1; k < 4; ++k) { // the tank, a shot, and the jet's tank
        rig.bodies[k].engine_on = false;
        (k == 2 ? rig.bodies[k].damage.engine : rig.bodies[k].fuel) = 0.0f;
    }
    ++rig.tick;
    (void)rig.frame();
    CHECK(rig.of(1).model[0].faults.end == EngineEnd::Starved);
    CHECK(rig.of(1).model[0].faults.bang == static_cast<std::int32_t>(rig.p.backfire * kUnity));
    CHECK(rig.of(2).model[0].faults.end == EngineEnd::ShotOut);
    CHECK(rig.of(2).model[0].faults.bang == 0);
    CHECK(rig.of(3).model[0].faults.end == EngineEnd::JetStarved);
    CHECK(rig.of(3).model[0].faults.bang == 0);
    rig.p.backfire = 0.0f; // and turned off, heard at once
    ++rig.tick;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].faults.bang == 0);
    CHECK(rig.of(1).model[0].faults.bang == 0);
}

TEST_CASE(
    "Voices: an engine that dies is heard on top of the eight till it has rung out, as the ninth "
    "nearest takes its place at once") {
    // (what design/sound_guns.md, Voices in a 16-plane dogfight, counts)
    Rig rig;
    for (int k = 0; k < 16; ++k) {
        rig.bodies.push_back(
            flying(PlaneId::Spitfire1, 40.0f * static_cast<float>(k), 0.0f, 100.0f, 0.0f, 300.0f));
    }
    (void)rig.frame();
    CHECK(rig.playing() == 1 + 8);
    CHECK(rig.listen.others() == 8);
    for (const std::size_t shot : {std::size_t{1}, std::size_t{2}, std::size_t{3}}) {
        rig.bodies[shot].damage.engine = 0.0f;
        rig.bodies[shot].engine_on = false;
    }
    ++rig.tick;
    (void)rig.frame();
    CHECK(rig.playing() == 1 + 8 + 3);
    CHECK(until_let_go(rig, 3) == (1200 + kEndTailMs) * kTicksPerSecond / 1000 + 1); // 2.1 s
    CHECK(rig.playing() == 1 + 8);
}

TEST_CASE(
    "On the model, a twin's engine gone in a gap runs down without firing: never stopped at once") {
    Rig rig;
    on_model(rig, {EngineFamily::Db60x});
    rig.bodies = {flying(PlaneId::Bf110C, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    rig.bodies[0].damage.engines = 2;
    rig.bodies[0].damage.engine2 = 40.0f;
    (void)rig.frame();
    double last = rpm_of(rig.of(0).model[1]);
    const double full = last;
    REQUIRE(full > 2000.0);
    rig.bodies[0].damage.engine2 = 0.0f;
    rig.tick += 2 * kEndLateTicks;
    for (std::uint32_t t = 0; t <= kGoneTicks; ++t) {
        (void)rig.frame();
        CHECK(rig.of(0).model[1].faults == EngineFaults{}); // no death: it's long over
        CHECK_FALSE(rig.of(0).model[1].firing);
        const double now = rpm_of(rig.of(0).model[1]);
        CHECK(now <= last);
        CHECK(last - now < full / 20.0);
        last = now;
        ++rig.tick;
    }
    CHECK(last == 0.0);
    CHECK(rig.of(0).model[0].firing); // the other plays on
}

TEST_CASE(
    "A twin falling with you is held down inside its engines, and isn't louder for losing one on "
    "the way") {
    Rig rig;
    on_model(rig, {EngineFamily::Db60x});
    rig.bodies = {flying(PlaneId::Bf110C, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
    Body& b = rig.bodies[0];
    b.damage.engines = 2;
    b.damage.engine2 = 40.0f;
    (void)rig.frame();
    CHECK(rig.of(0).model[0].level == kUnity); // whole: nothing's taken off
    b.engine_on = false;
    b.damage.going_down = true;
    b.damage.fall = Fall::Pilot;
    b.speed_u_s = plane_of(rig.rules, b).flight.dive_limit_u_s;
    ++rig.tick;
    (void)rig.frame();
    const auto loud = [](const VoiceParams& v) {
        return v.gain * static_cast<float>(v.model[0].level) / static_cast<float>(kUnity);
    };
    const float both = loud(rig.of(0));
    CHECK(rig.of(0).gain >= 1.0f); // (the voice's gain takes nothing off: that would crackle)
    CHECK(rig.of(0).model[1].level == rig.of(0).model[0].level);
    b.damage.engine2 = 0.0f;
    for (int t = 0; t < 200; ++t) {
        ++rig.tick;
        (void)rig.frame();
        CHECK(loud(rig.of(0)) == both);
    }
    // One that falls with only one good engine is a single's howl from the start.
    Rig one;
    one.recipes = rig.recipes;
    one.recipes.recipe.fill(&one.recipe);
    one.bodies = {b};
    (void)one.frame();
    CHECK(loud(one.of(0)) > 1.5f * both);
}

TEST_CASE(
    "A howl never jumps as its engine dies or is patched up on the way down: what's held of it "
    "goes by the revs it really has") {
    const auto loud = [](const VoiceParams& v) {
        return v.gain * v.trim * static_cast<float>(v.model[0].level) / static_cast<float>(kUnity);
    };
    for (const bool twin : {false, true}) {
        CAPTURE(twin);
        Rig rig;
        on_model(rig, {EngineFamily::Db60x});
        rig.bodies = {
            flying(PlaneId::Spitfire1, 0.0f, 0.0f, 100.0f, 0.0f, 300.0f),
            flying(twin ? PlaneId::Bf110C : PlaneId::Bf109G6, 100.0f, 0.0f, 100.0f, 0.0f, 300.0f)};
        Body& b = rig.bodies[1];
        if (twin) {
            b.damage.engines = 2;
            b.damage.engine2 = 40.0f;
        }
        const Body whole = b;
        // (from the camera riding with it)
        (void)rig.frame(1);
        b.engine_on = false;
        b.damage.going_down = true;
        b.damage.fall = Fall::Pilot;
        b.speed_u_s = plane_of(rig.rules, b).flight.dive_limit_u_s;
        for (int t = 0; t < 240; ++t) {
            ++rig.tick;
            (void)rig.frame(1);
        }
        const float howl = loud(rig.of(1));
        Rig dies = rig;
        for (float* hp : {&dies.bodies[1].damage.engine, &dies.bodies[1].damage.engine2}) {
            *hp = 0.0f; // one after the other: the last leaves it dying
            ++dies.tick;
            (void)dies.frame(1);
            REQUIRE(dies.slot_of(1) >= 0);
            CHECK(loud(dies.of(1)) == doctest::Approx(howl).epsilon(0.01));
        }
        // Patched up in the air (F7): back to its own loudness as its revs settle, not at once.
        const float speed = b.speed_u_s;
        rig.bodies[1] = whole;
        rig.bodies[1].speed_u_s = speed;
        float last = howl;
        for (int t = 0; t < 300; ++t) {
            ++rig.tick;
            (void)rig.frame(1);
            const float now = loud(rig.of(1));
            CHECK(now < 1.04f * last);
            last = now;
        }
        // ... exactly as one that was never hurt, diving as fast.
        Rig never;
        on_model(never, {EngineFamily::Db60x});
        never.bodies = rig.bodies;
        (void)never.frame(1);
        CHECK(last == doctest::Approx(loud(never.of(1))).epsilon(0.01));
        // (as last sent: worth_sending)
        CHECK(std::abs(rig.of(1).model[0].level - never.of(1).model[0].level) <= kLoadStep);
        CHECK(rig.of(1).model[0].faults == EngineFaults{});
    }
}
