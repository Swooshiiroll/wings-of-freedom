#include "core/crash_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/crash_sound.hpp"
#include "core/hash.hpp"
#include "core/hit_sound.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "core/wreck_site.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using Samples = std::vector<std::int16_t>;

void add(Fnv1a& h, const std::int16_t* s, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        const auto u = static_cast<std::uint16_t>(s[i]);
        h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
        h.add_byte(static_cast<std::uint8_t>(u >> 8u));
    }
}

// The tables, built once for these tests.
const CrashTables& bank() {
    static const CrashTables t = build_crash_tables();
    return t;
}

// A plan as its voice plays it, in blocks of `block`.
Samples play(const CrashPlan& plan, int block = 256, std::int32_t pace = kUnity) {
    CrashVoice v;
    v.start(&bank(), plan);
    v.heard(pace);
    std::vector<std::int32_t> b(static_cast<std::size_t>(block));
    Samples s;
    while (!v.done()) {
        v.render(b.data(), block);
        for (const std::int32_t x : b) {
            s.push_back(static_cast<std::int16_t>(std::clamp(x, -32768, 32767)));
        }
    }
    return s;
}

double loudest_db(const Samples& s) {
    constexpr std::size_t kWindow = kSampleRate / 8;
    double most = 1.0;
    for (std::size_t i = 0; i + kWindow <= s.size(); i += kWindow / 8) {
        double sum = 0.0;
        for (std::size_t k = i; k < i + kWindow; ++k) {
            sum += static_cast<double>(s[k]) * s[k];
        }
        most = std::max(most, sum / kWindow);
    }
    return 10.0 * std::log10(most / (32768.0 * 32768.0));
}

Samples led(const Samples& s) {
    Samples l(4096, 0);
    l.insert(l.end(), s.begin(), s.end());
    return l;
}

constexpr std::array<CrashLook, kCrashLooks> kEvery{CrashLook::Steep, CrashLook::Middle,
                                                    CrashLook::Shallow, CrashLook::Collision};

constexpr std::array<PlaneId, kCrashLooks> kPlanesShown{PlaneId::P51D, PlaneId::Gladiator1,
                                                        PlaneId::Mosquito6, PlaneId::He111B2};

CrashKind of(CrashLook look, PlaneId plane, bool yours = false) {
    CrashKind k;
    k.look = look;
    k.angle_mdeg = look == CrashLook::Steep ? 75'000 : look == CrashLook::Middle ? 35'000 : 7'000;
    k.plane = crash_plane(plane);
    k.other = crash_plane(PlaneId::Bf109E3);
    k.yours = yours;
    return k;
}

double share(CrashLook look, PlaneId plane, double low, double high) {
    return band_share_db(led(play(crash_plan(of(look, plane), 0, 1))), low, high);
}

} // namespace

TEST_CASE("The crash tables: every layer, stuff and variant there, each from nothing to nothing") {
    int expected = 0;
    std::size_t samples = 0;
    for (int l = 0; l < kCrashLayers; ++l) {
        const auto layer = static_cast<CrashLayer>(l);
        for (int s = 0; s < (by_stuff(layer) ? kCrashStuffs : 1); ++s) {
            const auto stuff = static_cast<CrashStuff>(s);
            for (int v = 0; v < crash_variants(layer); ++v) {
                CAPTURE(l);
                CAPTURE(s);
                CAPTURE(v);
                CHECK(CrashTables::index(layer, stuff, v) == expected);
                ++expected;
                const CrashTables::Sound* at = bank().find(layer, stuff, v);
                REQUIRE(at != nullptr);
                CHECK(at->from == static_cast<std::int32_t>(samples));
                samples += static_cast<std::size_t>(at->length);
                const std::int16_t* x = bank().at(*at);
                CHECK(x[0] == 0);
                CHECK(x[at->length - 1] == 0);
                CHECK(Samples(x, x + at->length) == build_crash_layer(layer, stuff, v));
                for (int w = 0; w < v; ++w) { // none twice
                    const std::int16_t* y = bank().at(*bank().find(layer, stuff, w));
                    CHECK_FALSE(std::equal(x, x + at->length, y));
                }
            }
        }
    }
    CHECK(bank().sounds.size() == static_cast<std::size_t>(expected));
    CHECK(bank().samples.size() == samples + 1); // (and one after the last, for the voice)
    CHECK(samples * sizeof(std::int16_t) < 5'000'000);
    CHECK(CrashTables{}.find(CrashLayer::Thud, CrashStuff::Metal, 0) == nullptr);
}

TEST_CASE(
    "Every plane's crash, each way it can come in: a sound, no clicks, no ticks, no note held, "
    "and as loud as it says") {
    for (const CrashLook look : kEvery) {
        for (int i = 0; i < kPlaneTypes; ++i) {
            const auto plane = static_cast<PlaneId>(i);
            CAPTURE(static_cast<int>(look));
            CAPTURE(std::string(plane_type(plane).id));
            const CrashPlan plan = crash_plan(of(look, plane), i, static_cast<std::uint32_t>(i));
            CHECK(plan.count >= 6);
            const Samples s = play(plan);
            CHECK(static_cast<double>(s.size()) / kSampleRate > 1.2);
            CHECK(static_cast<double>(s.size()) / kSampleRate < 7.5); // (the F-22's)
            CHECK(std::abs(static_cast<int>(s.size()) - plan.frames) < 600);
            CHECK(s.front() == 0);
            CHECK(std::abs(static_cast<int>(s.back())) < 40);
            CHECK(biggest_step(s) <= 0.90);
            CHECK(biggest_step(s, kSampleRate / 5) <= 0.35);
            CHECK(band_share_db(led(s), 6000.0, 24'000.0) < -12.0);
            CHECK(held_note_db(s, 0.02) < 8.0);
            const double told = 20.0 * std::log10(plan.level / static_cast<double>(kUnity)) - 16.0;
            CHECK(std::abs(loudest_db(s) - told) < 3.5); // (one alone: four's mean is within 1)
        }
    }
}

TEST_CASE("No two crashes running are the same, and one sounds the same every time") {
    for (const CrashLook look : kEvery) {
        CAPTURE(static_cast<int>(look));
        const CrashKind k = of(look, PlaneId::P51D);
        CrashPlan before = crash_plan(k, 0, 100);
        CHECK(before == crash_plan(k, 0, 100));
        for (int n = 1; n < 12; ++n) {
            const CrashPlan now = crash_plan(k, n, 100u + static_cast<std::uint32_t>(n));
            // The blow itself is another of its variants, not only its timing.
            CHECK(now.parts[0].sound != before.parts[0].sound);
            CHECK(now.parts[1].sound != before.parts[1].sound);
            before = now;
        }
    }
}

TEST_CASE("Heavier is deeper, longer and louder; yours is loud whatever you fly") {
    CHECK(crash_pace(3'000) == doctest::Approx(kUnity).epsilon(0.001));
    CHECK(crash_pace(10'000) < 0.8 * kUnity);
    CHECK(crash_pace(1'230) > 1.2 * kUnity);
    CHECK(crash_loudness(10'000) == doctest::Approx(kUnity).epsilon(0.001));
    CHECK(crash_loudness(1'000'000) == crash_loudness(15'000)); // (whatever it is, no louder)
    CHECK(crash_pace(0) > 0);
    CHECK(crash_pace(-5) > 0);
    for (const CrashLook look : {CrashLook::Steep, CrashLook::Middle}) {
        // Of the same stuff: a P-26A's 1.3 t, a P-47D's 6.1 and an He 111's 10.
        const Samples light = play(crash_plan(of(look, PlaneId::P26A), 0, 1));
        const Samples heavy = play(crash_plan(of(look, PlaneId::P47D), 0, 1));
        const Samples bomber = play(crash_plan(of(look, PlaneId::He111B2), 0, 1));
        CHECK(light.size() < heavy.size());
        CHECK(heavy.size() < bomber.size());
        CHECK(loudest_db(light) + 6.0 < loudest_db(heavy));
        CHECK(loudest_db(heavy) + 1.5 < loudest_db(bomber));
        CHECK(sound_numbers(light).centre_hz > 1.2 * sound_numbers(bomber).centre_hz);
        // Yours: within 6 dB of each other, and well over anyone else's.
        const double own_light = loudest_db(play(crash_plan(of(look, PlaneId::P26A, true), 0, 1)));
        const double own_heavy = loudest_db(play(crash_plan(of(look, PlaneId::P47D, true), 0, 1)));
        CHECK(own_heavy - own_light < 6.0);
        CHECK(own_light > loudest_db(light) + 8.0);
    }
}

TEST_CASE("Each stuff goes its own way: wood the brightest, metal with the most body") {
    // (planes of about one weight: the Ki-45 metal, and as if it were the others)
    const auto centre = [](CrashStuff s) {
        double sum = 0.0;
        for (int v = 0; v < 4; ++v) {
            CrashKind k = of(CrashLook::Middle, PlaneId::Ki45);
            k.plane.body = s;
            k.plane.wings = s;
            sum += sound_numbers(play(crash_plan(k, v, 9))).centre_hz / 4.0;
        }
        return sum;
    };
    CHECK(centre(CrashStuff::Wood) > 1.05 * centre(CrashStuff::Metal));
    CHECK(centre(CrashStuff::Fabric) != doctest::Approx(centre(CrashStuff::Metal)).epsilon(0.02));
    CHECK(std::string(stuff_word(CrashStuff::Wood)) == "wood");
}

TEST_CASE("Steep is one blow, middle breaks up after it, shallow slides on") {
    const auto gone_by = [](CrashLook look, double seconds) {
        const Samples s = play(crash_plan(of(look, PlaneId::P51D), 0, 1));
        double first = 0.0;
        double all = 0.0;
        for (std::size_t i = 0; i < s.size(); ++i) {
            const double e = static_cast<double>(s[i]) * s[i];
            all += e;
            first += static_cast<double>(i) < seconds * kSampleRate ? e : 0.0;
        }
        return first / all;
    };
    CHECK(gone_by(CrashLook::Steep, 0.5) > 0.7);
    CHECK(gone_by(CrashLook::Middle, 0.5) < 0.75);
    CHECK(gone_by(CrashLook::Shallow, 0.5) < 0.5);
    // The fuel is a whoomp: its own layer slow to come and all but nothing over 500 Hz.
    for (int v = 0; v < crash_variants(CrashLayer::Fuel); ++v) {
        Samples fuel;
        for (const std::int16_t x : build_crash_layer(CrashLayer::Fuel, CrashStuff::Metal, v)) {
            fuel.push_back(x); // (each held for two: the mixer's rate)
            fuel.push_back(x);
        }
        CHECK(band_share_db(led(fuel), 500.0, 24'000.0) < -10.0);
        int peak = 0;
        int early = 0;
        for (std::size_t i = 0; i < fuel.size(); ++i) {
            const int a = std::abs(static_cast<int>(fuel[i]));
            peak = std::max(peak, a);
            early = i < kSampleRate * 3 / 100 ? std::max(early, a) : early;
        }
        CHECK(early < peak / 2);
    }
    // A collision has no ground in it.
    CHECK(share(CrashLook::Collision, PlaneId::P51D, 0.0, 60.0) + 8.0 <
          share(CrashLook::Steep, PlaneId::P51D, 0.0, 60.0));
}

TEST_CASE("A shallow crash slides 1.5 to 2.5 s, longer the shallower it comes in") {
    const auto slide_s = [](std::int32_t angle_mdeg, PlaneId plane, const CrashSlide& how = {}) {
        CrashKind k = of(CrashLook::Shallow, plane);
        k.angle_mdeg = angle_mdeg;
        const CrashPlan p = crash_plan(k, 0, 1, how);
        for (int i = 0; i < p.count; ++i) {
            const CrashPart& part = p.parts[static_cast<std::size_t>(i)];
            if (part.sound >= CrashTables::index(CrashLayer::Slide, CrashStuff::Metal, 0) &&
                part.sound < CrashTables::index(CrashLayer::Bits, CrashStuff::Metal, 0)) {
                // (its table is long enough for it)
                CHECK(static_cast<double>(
                          bank().sounds[static_cast<std::size_t>(part.sound)].length) *
                          kUnity / part.step >=
                      0.92 * part.length);
                return static_cast<double>(part.length) / kSampleRate;
            }
        }
        return 0.0;
    };
    for (const PlaneId plane : {PlaneId::P12E, PlaneId::P51D, PlaneId::He111B2}) {
        CHECK(slide_s(0, plane) == doctest::Approx(2.5).epsilon(0.001));
        CHECK(slide_s(10'000, plane) == doctest::Approx(2.0).epsilon(0.001));
        CHECK(slide_s(20'000, plane) == doctest::Approx(1.5).epsilon(0.001));
    }
    CHECK(slide_s(0, PlaneId::P51D, {1'000, 500, 20'000}) == doctest::Approx(1.0).epsilon(0.001));
    CHECK(slide_s(0, PlaneId::P51D, {1'000, 500, 0}) > 0.0); // (a split of nothing)
}

TEST_CASE(
    "The crash voice: the same however it's cut into blocks, faster with its Doppler, and over "
    "when it's over") {
    const CrashPlan plan = crash_plan(of(CrashLook::Shallow, PlaneId::P51D), 3, 7);
    const Samples whole = play(plan, 256);
    for (const int block : {1, 7, 255, 1000}) {
        CAPTURE(block);
        const Samples cut = play(plan, block);
        const std::size_t n = std::min(whole.size(), cut.size());
        CHECK(
            std::equal(whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(n), cut.begin()));
    }
    const Samples fast = play(plan, 256, kUnity * 5 / 4);
    CHECK(static_cast<double>(fast.size()) ==
          doctest::Approx(static_cast<double>(whole.size()) / 1.25).epsilon(0.01));
    CrashVoice none;
    CHECK(none.done());
    none.start(nullptr, plan);
    CHECK(none.done());
    CrashPlan bad = plan; // a part there's no table for, or that never moves, is left out
    bad.parts[0].sound = 9999;
    bad.parts[1].sound = -1;
    bad.parts[2].step = 0;
    CHECK(play(bad).size() > 1000);
}

TEST_CASE("Every plane has a weight and its stuff, from the hits' construction table") {
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        CAPTURE(std::string(plane_type(plane).id));
        const auto rows = std::count_if(plane_weights().begin(), plane_weights().end(),
                                        [plane](const PlaneWeight& w) { return w.plane == plane; });
        CHECK(rows == 1);
        const CrashPlane p = crash_plane(plane);
        CHECK(p.mass_kg >= 1'000);
        CHECK(p.mass_kg <= 30'000);
        // A bomber's heavier than any single-engined fighter of its time.
        if (plane_type(plane).role == Role::Bomber) {
            CHECK(p.mass_kg > 5'000);
        }
        const Construction* c = construction_of(plane);
        REQUIRE(c != nullptr);
        CHECK((p.body == CrashStuff::Fabric) == (c->fuselage == HitSurface::Fabric));
        CHECK((p.wings == CrashStuff::Wood) == (c->wings == HitSurface::Wood));
    }
    CHECK(crash_plane(PlaneId::Mosquito6).body == CrashStuff::Wood);
    CHECK(crash_plane(PlaneId::Hurricane1).body == CrashStuff::Fabric);
    CHECK(crash_plane(PlaneId::Hurricane1).wings == CrashStuff::Metal);
}

TEST_CASE("A crash's look is its crash site's, by the same split") {
    for (const float angle : {3.0f, 19.0f, 21.0f, 49.0f, 51.0f, 85.0f}) {
        CAPTURE(angle);
        Body before;
        before.type = static_cast<std::uint8_t>(PlaneId::P51D);
        before.z = 2.0f;
        before.speed_u_s = 200.0f;
        before.pitch_deg = -angle;
        Body after = before;
        after.outcome = Outcome::Crashed;
        after.z = 0.0f;
        const CrashSite site = crash_site(before, after, 5, 50.0f, 20.0f);
        const CrashKind k = ground_crash(before, after, 50.0f, 20.0f);
        CHECK((k.look == CrashLook::Steep) == (site.look == WreckLook::Steep));
        CHECK((k.look == CrashLook::Shallow) == (site.look == WreckLook::Shallow));
        CHECK(static_cast<double>(k.angle_mdeg) / 1000.0 == doctest::Approx(angle).epsilon(0.01));
        CHECK(k.plane == crash_plane(PlaneId::P51D));
        CHECK_FALSE(k.yours);
    }
}

TEST_CASE("A collision's two planes, also when both broke and the event names one") {
    std::vector<Body> bodies(4);
    const std::array<PlaneId, 4> types{PlaneId::Spitfire1, PlaneId::Bf109E3, PlaneId::He111B2,
                                       PlaneId::Mosquito6};
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        bodies[i].type = static_cast<std::uint8_t>(types[i]);
        bodies[i].z = 100.0f;
        bodies[i].x = 400.0f * static_cast<float>(i);
    }
    bodies[3].x = bodies[1].x + 12.0f; // the Mosquito and the 109 meet
    Event e;
    e.kind = EventKind::Collision;
    e.who = 3;
    e.by = 1;
    e.x = bodies[1].x + 6.0f;
    e.z = 100.0f;
    CHECK(colliders_of(e, bodies).one == 3);
    CHECK(colliders_of(e, bodies).other == 1);
    e.who = -1; // both broke: `by` is one of them
    CHECK(colliders_of(e, bodies).one == 1);
    CHECK(colliders_of(e, bodies).other == 3);
    const CrashKind k = collision_crash(colliders_of(e, bodies), bodies);
    CHECK(k.look == CrashLook::Collision);
    CHECK(k.plane == crash_plane(PlaneId::Bf109E3));
    CHECK(k.other == crash_plane(PlaneId::Mosquito6));
    // Whatever a host sends: bodies there aren't any more.
    e.by = 77;
    CHECK(colliders_of(e, bodies).one == -1);
    e.who = 2;
    CHECK(collision_crash(colliders_of(e, bodies), bodies).other == crash_plane(PlaneId::He111B2));
    CHECK(collision_crash({-1, -1}, bodies).look == CrashLook::Collision);
}

TEST_CASE("Both broke, and the one the event doesn't name is far off by now: nobody else is taken "
          "for it") {
    std::vector<Body> bodies(3);
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        bodies[i].type = static_cast<std::uint8_t>(PlaneId::Bf109E3);
        bodies[i].z = 100.0f;
        bodies[i].speed_u_s = 200.0f;
    }
    Event e;
    e.kind = EventKind::Collision;
    e.who = -1;
    e.by = 0;
    e.z = 100.0f;
    bodies[0].x = -4.0f; // the one named, 4 u short of the place: the other was 4 past it
    const auto other_at = [&](float x, float z) {
        bodies[1].x = x;
        bodies[1].z = z;
        bodies[2].x = 5000.0f;
        return colliders_of(e, bodies).other;
    };
    CHECK(other_at(4.0f, 100.0f) == 1);  // where it was
    CHECK(other_at(20.0f, 101.0f) == 1); // flown on a few ticks
    CHECK(other_at(300.0f, 100.0f) == -1);
    CHECK(other_at(4.0f, 160.0f) == -1); // right over it, far up
    // A hitch: half a second on, the one named has gone 100 u, the other the other way.
    bodies[0].x = -104.0f;
    CHECK(other_at(-96.0f, 100.0f) == -1);
    // And whoever is where that would put the other now isn't it, nor who is right at the place.
    CHECK(other_at(104.0f, 100.0f) == -1);
    CHECK(other_at(4.0f, 100.0f) == -1);
    bodies[0].x = -4.0f;
    // What's left of the two is played, as two of the one there is.
    CHECK(other_at(300.0f, 100.0f) == -1);
    const CrashKind k = collision_crash(colliders_of(e, bodies), bodies);
    CHECK(k.plane == crash_plane(PlaneId::Bf109E3));
    CHECK(k.other == k.plane);
    // A tuned reach counts.
    CHECK(other_at(45.0f, 100.0f) == -1);
    CHECK(colliders_of(e, bodies, {30.0f, 6.0f}).other == 1);
}

TEST_CASE(
    "In a joined game your own plane has flown on: a collision's yours by where you've been, and "
    "only if it broke you") {
    // Two players collide head on at x = 0 and both break; the event names the other. By the time
    // it's shown to you your own plane is 36 ticks further on.
    std::vector<Body> bodies(3);
    for (Body& b : bodies) {
        b.type = static_cast<std::uint8_t>(PlaneId::Bf109E3);
        b.z = 100.0f;
        b.speed_u_s = 200.0f;
    }
    constexpr float kTickU = 200.0f / 60.0f;
    bodies[0].x = -4.0f;
    bodies[1].x = 4.0f + 36.0f * kTickU;
    bodies[1].damage.going_down = true;
    bodies[2].x = 5000.0f;
    Event e;
    e.kind = EventKind::Collision;
    e.who = -1;
    e.by = 0;
    e.z = 100.0f;
    std::vector<PathSpot> spots;
    const auto flown = [&](float aside, float up) {
        spots.clear();
        for (int t = 0; t < 60; ++t) {
            spots.push_back({bodies[1].x - static_cast<float>(t) * kTickU, aside, 100.0f + up});
        }
        return OwnPath{1, spots};
    };
    CHECK(colliders_of(e, bodies).other == -1); // as it stands, you're long gone
    CHECK(colliders_of(e, bodies, {}, flown(0.0f, 0.0f)).other == 1);
    // A little off, as a small correction can leave it; and well off, not you.
    CHECK(colliders_of(e, bodies, {}, flown(5.0f, 0.0f)).other == 1);
    CHECK(colliders_of(e, bodies, {}, flown(40.0f, 0.0f)).other == -1);
    CHECK(colliders_of(e, bodies, {}, flown(0.0f, 20.0f)).other == -1);
    // You flew through there, but nothing of yours is broken: somebody else's.
    bodies[1].damage.going_down = false;
    CHECK(colliders_of(e, bodies, {}, flown(0.0f, 0.0f)).other == -1);
    // An engine stopped for good, a twin's second too, or down already: broken.
    bodies[1].damage.engine = 0.0f;
    CHECK(colliders_of(e, bodies, {}, flown(0.0f, 0.0f)).other == 1);
    bodies[1].damage.engine = 40.0f;
    bodies[1].damage.engines = 2;
    bodies[1].damage.engine2 = 0.0f;
    CHECK(colliders_of(e, bodies, {}, flown(0.0f, 0.0f)).other == 1);
    bodies[1].damage.engine2 = 40.0f;
    bodies[1].outcome = Outcome::ShotDown;
    CHECK(colliders_of(e, bodies, {}, flown(0.0f, 0.0f)).other == 1);
    // The one that was really there is still taken, with you broken and passing 8 u aside.
    bodies[2].x = 4.0f;
    CHECK(colliders_of(e, bodies, {}, flown(8.0f, 0.0f)).other == 2);
    // And with you the one named, the other's found from where you were.
    e.by = 1;
    bodies[1].type = static_cast<std::uint8_t>(PlaneId::P51D);
    bodies[2].x = 5000.0f;
    CHECK(colliders_of(e, bodies).other == -1);
    const Colliders c = colliders_of(e, bodies, {}, flown(0.0f, 0.0f));
    CHECK(c.one == 1);
    CHECK(c.other == 0);
}

TEST_CASE("A crash is ranked by how loud it still is, never far under what's really heard") {
    for (const CrashLook look : kEvery) {
        for (int i = 0; i < kPlaneTypes; i += 3) {
            const auto plane = static_cast<PlaneId>(i);
            CAPTURE(static_cast<int>(look));
            CAPTURE(std::string(plane_type(plane).id));
            const CrashPlan plan = crash_plan(of(look, plane), i, static_cast<std::uint32_t>(i));
            CHECK(plan.full > 0);
            CHECK(plan.full < plan.frames);
            const Samples s = play(plan);
            // Each 125 ms against the loudest of them.
            constexpr std::size_t kWindow = kSampleRate / 8;
            std::vector<double> level;
            for (std::size_t at = 0; at + kWindow <= s.size(); at += kWindow / 4) {
                double sum = 1.0;
                for (std::size_t n = at; n < at + kWindow; ++n) {
                    sum += static_cast<double>(s[n]) * s[n];
                }
                level.push_back(10.0 * std::log10(sum));
            }
            const double top = *std::max_element(level.begin(), level.end());
            double under = 0.0; // while it's within 10 dB of its loudest
            for (std::size_t n = 0; n < level.size(); ++n) {
                const auto age = static_cast<std::uint32_t>(n * (kWindow / 4) / 800);
                const double ranked =
                    20.0 * std::log10(static_cast<double>(
                               still_loud(age, static_cast<std::uint32_t>(plan.full / 800),
                                          static_cast<std::uint32_t>(plan.frames / 800) + 15)));
                if (level[n] > top - 10.0) {
                    under = std::max(under, (level[n] - top) - ranked);
                }
            }
            CHECK(under < 3.0);
        }
    }
    // A blast's, as it was: evenly down to 40 dB from its start.
    CHECK(still_loud(0, 0, 100) == 1.0f);
    CHECK(still_loud(50, 0, 100) == doctest::Approx(0.1f));
    CHECK(still_loud(100, 0, 100) == doctest::Approx(0.01f));
    CHECK(still_loud(500, 0, 100) == doctest::Approx(0.01f));
    CHECK(still_loud(60, 60, 100) == 1.0f);
    CHECK(still_loud(80, 60, 100) == doctest::Approx(0.1f));
    CHECK(still_loud(5, 9, 9) == 1.0f); // (nothing left to fall over)
}

TEST_CASE("The crashes are the same samples on every compiler (golden hashes)") {
    // Every layer's variants together, in the tables' order (each stuff's), then four whole crashes
    // as their voice plays them.
    constexpr std::array<std::uint64_t, 17> kTables{
        0xb06e28f51560ea69ull, 0x1b8c4be1b40e5303ull, 0xacdc85dbb74cbe03ull, 0x2facbb9de27adb90ull,
        0x9b821d6d6a5cca7full, 0xf189b1179a40917aull, 0xfb039d741b2c88f3ull, 0x5da3396fa4fe3d75ull,
        0xa501b7687f4ae271ull, 0x86221dd0c666427eull, 0xa1e37c2494c66e6dull, 0x62fda374fe4e5d68ull,
        0xdf23c61a3fdcc3e7ull, 0x54615a99d972aab1ull, 0x9013db3de7f0252full, 0xcb8b2cd020fd8aa1ull,
        0x60ccdc48c7c0e379ull};
    constexpr std::array<std::uint64_t, kCrashLooks> kPlans{
        0x6dd9306863042606ull, 0x79fc6324417e853aull, 0x47ffea54e281bce8ull, 0x1eb5d0669a61240eull};
    std::size_t at = 0;
    for (int l = 0; l < kCrashLayers; ++l) {
        const auto layer = static_cast<CrashLayer>(l);
        for (int s = 0; s < (by_stuff(layer) ? kCrashStuffs : 1); ++s) {
            Fnv1a h;
            for (int v = 0; v < crash_variants(layer); ++v) {
                const CrashTables::Sound* one = bank().find(layer, static_cast<CrashStuff>(s), v);
                add(h, bank().at(*one), static_cast<std::size_t>(one->length));
            }
            CAPTURE(l);
            CAPTURE(s);
            CHECK(h.value() == kTables[at++]);
        }
    }
    CHECK(at == kTables.size());
    for (std::size_t i = 0; i < kEvery.size(); ++i) {
        CAPTURE(i);
        const Samples s = play(crash_plan(of(kEvery[i], kPlanesShown[i]), static_cast<int>(i), 42));
        Fnv1a h;
        add(h, s.data(), s.size());
        CHECK(h.value() == kPlans[i]);
    }
}
