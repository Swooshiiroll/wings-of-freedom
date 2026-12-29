#include "core/hangar.hpp"
#include "core/planes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <ostream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "core/camera.hpp"
#include "core/fighter.hpp"
#include "core/fitting.hpp"
#include "core/hitbox.hpp"
#include "core/look.hpp"
#include "core/plane_rules.hpp"
#include "core/tuning.hpp"
#include "core/units.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {
// A gun as the simulation sees it: without its sound's type and synchronised mark (#408), which
// test_weapons and test_fit_data check.
GunSpec sim(GunSpec g) {
    g.type = GunSpec{}.type;
    g.synced = false;
    return g;
}

// Flies a plane level at full throttle for long enough to settle at its top speed.
float settled_top_speed(const PlaneRules& pr) {
    Body b = start_body(pr.flight, 0.0f, 0.0f, 0.0f);
    b.z = 300.0f;
    b.throttle = 1.0f;
    b.speed_u_s = pr.flight.max_level_u_s * 0.6f;
    b.fuel = 1.0f;
    FlightParams long_tank = pr.flight;
    long_tank.tank_s = 1e6f; // so the fuel lasts the test
    for (int i = 0; i < 200 * kTicksPerSecond; ++i) {
        fly(b, InputCommand{}, long_tank, pr.aero, kTickSeconds);
    }
    return b.speed_u_s;
}
} // namespace

TEST_CASE("The roster holds the v0.1 planes, and each nation has its tree of fighters") {
    CHECK(plane_type(PlaneId::P26A).nation == Nation::US);
    CHECK(plane_type(PlaneId::He51B).nation == Nation::Germany);
    CHECK(plane_type(PlaneId::B10B).role == Role::Bomber);
    CHECK(plane_type(PlaneId::He111B2).engines == 2);
    PlaneId id = PlaneId::P26A;
    CHECK(find_plane("he51b", id));
    CHECK(id == PlaneId::He51B);
    CHECK_FALSE(find_plane("spitfire", id));
    const auto line = [](Nation n) {
        const FighterLine l = fighter_line(n);
        return std::vector<PlaneId>(l.begin(), l.end());
    };
    // With the fighters of 1943-45 (#247, design/aircraft_roster.md): every line 12 long.
    CHECK(line(Nation::US) == std::vector<PlaneId>{PlaneId::P12E, PlaneId::P26A, PlaneId::P36A,
                                                   PlaneId::P40B, PlaneId::P40E, PlaneId::F4F4,
                                                   PlaneId::P38F, PlaneId::P47D, PlaneId::F6F3,
                                                   PlaneId::P51B, PlaneId::F4U1D, PlaneId::P51D});
    CHECK(line(Nation::Germany) ==
          std::vector<PlaneId>{PlaneId::Ar65E, PlaneId::He51B, PlaneId::Bf109B, PlaneId::Bf109E3,
                               PlaneId::Bf110C, PlaneId::Bf109F4, PlaneId::Fw190A3, PlaneId::Ju87D,
                               PlaneId::Bf109G6, PlaneId::Fw190A8, PlaneId::Fw190F8,
                               PlaneId::Fw190D9});
    for (const Nation n : kRosterNations) {
        const FighterLine l = fighter_line(n);
        int year = 0;
        for (const PlaneId step : l) {
            CHECK(plane_type(step).nation == n);
            CHECK(plane_type(step).role == Role::Fighter);
            CHECK(plane_type(step).year >= year); // in service order
            year = plane_type(step).year;
        }
        // Not each step faster any more (the twins, the Navy's F4F-4 and the Ju 87D aren't), but
        // every plane of 1940-42 is faster than the line's first.
        for (const PlaneId step : l) {
            if (line_page(plane_type(step).year) > 0) {
                CHECK(plane_type(step).top_mph > plane_type(l.front()).top_mph);
            }
        }
    }
    // The P-26A starts with two .30s (owner, 2026-11-27); the .50 is an upgrade.
    const PlaneType& p26 = plane_type(PlaneId::P26A);
    REQUIRE(p26.gun_count == 2);
    CHECK(p26.guns[0].calibre == Calibre::Rifle);
    CHECK(p26.guns[1].calibre == Calibre::Rifle);
}

TEST_CASE("Each plane flies by its real stats, scaled: top speed, climb, stall, turn, dive, tank") {
    const Rules rules;
    const PlaneScale& s = rules.scale;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& t = plane_type(i);
        const PlaneRules& pr = rules.planes[static_cast<std::size_t>(i)];
        CAPTURE(std::string(t.id));
        CHECK(pr.flight.max_level_u_s == doctest::Approx(t.top_mph * s.u_per_mph));
        CHECK(settled_top_speed(pr) == doctest::Approx(t.top_mph * s.u_per_mph).epsilon(0.03));
        CHECK(best_climb(pr.flight) == doctest::Approx(t.climb_fpm * s.u_per_fpm).epsilon(0.03));
        CHECK(pr.flight.stall_u_s == doctest::Approx(t.stall_mph * s.u_per_mph));
        CHECK(pr.flight.turn_rate_deg_s == doctest::Approx(360.0f / t.turn_s * s.turn_factor));
        CHECK(pr.flight.dive_limit_u_s == doctest::Approx(pr.flight.max_level_u_s * 1.6f));
        CHECK(pr.flight.tank_s == doctest::Approx(t.endurance_h * s.tank_s_per_hour));
        // Each plane its own real ceiling, none above the game's 65,000 ft (#259).
        CHECK(t.ceiling_ft > 0.0f);
        CHECK(t.ceiling_ft <= 65000.0f);
        CHECK(pr.flight.ceiling_u == doctest::Approx(t.ceiling_ft / 50.0f));
    }
    // The design's game values (design/planes.md).
    CHECK(rules.planes[0].flight.max_level_u_s == doctest::Approx(150.0f).epsilon(0.01));
    CHECK(rules.planes[0].flight.turn_rate_deg_s == doctest::Approx(100.0f).epsilon(0.01));
    CHECK(rules.planes[1].flight.turn_rate_deg_s == doctest::Approx(123.0f).epsilon(0.01));
    CHECK(mph_of(rules.planes[0].flight.max_level_u_s, s) ==
          doctest::Approx(234.0f).epsilon(0.001));
}

TEST_CASE("Each plane carries its real guns and bombs, and its own HP") {
    const Rules rules;
    const Body p26 = new_plane(rules, PlaneId::P26A, 0.0f, 0.0f, 0.0f);
    CHECK(p26.loadout.guns[0].rounds == 500);
    CHECK(p26.loadout.guns[1].rounds == 500);
    CHECK(p26.loadout.bombs == 2);
    CHECK(p26.damage.engines == 1);
    const Body p12 = new_plane(rules, PlaneId::P12E, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(p12, plane_of(rules, p12), Calibre::Rifle) == 1200);
    CHECK(p12.loadout.bombs == 2);
    CHECK(plane_type(PlaneId::P12E).bomb_lb == doctest::Approx(122.0f)); // 244 lb in all
    const Body ar65 = new_plane(rules, PlaneId::Ar65E, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(ar65, plane_of(rules, ar65), Calibre::Rifle) == 1000);
    CHECK(ar65.loadout.bombs == 0);
    const Body p36 = new_plane(rules, PlaneId::P36A, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(p36, plane_of(rules, p36), Calibre::Heavy) == 200);
    CHECK(rounds_left(p36, plane_of(rules, p36), Calibre::Rifle) == 500);
    const Body bf = new_plane(rules, PlaneId::Bf109B, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(bf, plane_of(rules, bf), Calibre::Rifle) == 1000);
    CHECK(bf.loadout.bombs == 0);
    const Body he51 = new_plane(rules, PlaneId::He51B, 0.0f, 0.0f, 0.0f);
    CHECK(he51.loadout.bombs == 0); // none as built: the 10 kg bombs were the C-1's
    CHECK(rounds_left(he51, plane_of(rules, he51), Calibre::Rifle) == 1000);
    const Body b10 = new_plane(rules, PlaneId::B10B, 0.0f, 0.0f, 0.0f);
    CHECK(b10.damage.engines == 2);
    CHECK(b10.damage.engine == doctest::Approx(60.0f));
    CHECK(b10.damage.engine2 == doctest::Approx(60.0f));
    CHECK(b10.damage.fuselage == doctest::Approx(160.0f));
    CHECK(rounds_left(b10, plane_of(rules, b10), Calibre::Rifle) == 0); // gunners', not the pilot's
}

TEST_CASE("A twin keeps flying on one engine, at about 79% of its top speed") {
    const Rules rules;
    Body b = new_plane(rules, PlaneId::He111B2, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(rules, b).damage;
    apply_hit(b, Part::Engine, 60.0f, d);
    CHECK(b.engine_on);
    CHECK(part_stage(b, Part::Engine, d) == Stage::Destroyed);
    CHECK(part_stage(b, Part::Engine2, d) == Stage::Ok);
    CHECK(handling_of(b, d).top_speed_share == doctest::Approx(std::cbrt(0.5f)).epsilon(0.01));
    apply_hit(b, Part::Engine2, 60.0f, d);
    CHECK_FALSE(b.engine_on); // both gone: it glides
}

TEST_CASE("A twin's engines are hit on their own wing, not along its body") {
    const Rules rules;
    const Body b = new_plane(rules, PlaneId::B10B, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(rules, b).damage;
    Rng rng(9);
    std::array<int, kParts> ahead{};
    std::array<int, kParts> wing{};
    for (int i = 0; i < 20000; ++i) {
        ++ahead[static_cast<std::size_t>(
            strike_part(b, {Zone::Body, false}, HitFrom::Ahead, d, rng))];
        ++wing[static_cast<std::size_t>(
            strike_part(b, {Zone::Wing, true}, HitFrom::Behind, d, rng))];
    }
    const auto at = [](const std::array<int, kParts>& c, Part p) {
        return static_cast<float>(c[static_cast<std::size_t>(p)]) / 200.0f; // percent
    };
    // What would be a nose engine's is fuselage, and the nose gunner takes his 10% out of it.
    CHECK(ahead[static_cast<std::size_t>(Part::Engine)] == 0);
    CHECK(ahead[static_cast<std::size_t>(Part::Engine2)] == 0);
    CHECK(at(ahead, Part::NoseGunner) == doctest::Approx(10.0f).epsilon(0.08));
    CHECK(at(ahead, Part::Fuselage) == doctest::Approx(70.0f).epsilon(0.03));
    // A miss of the right wing may find the right engine.
    CHECK(wing[static_cast<std::size_t>(Part::Engine)] == 0);
    CHECK(at(wing, Part::Engine2) == doctest::Approx(20.0f).epsilon(0.08));
    CHECK(strike_part(b, {Zone::Engine, false}, HitFrom::Behind, d, rng) == Part::Engine);
    CHECK(strike_part(b, {Zone::Engine, true}, HitFrom::Behind, d, rng) == Part::Engine2);
}

TEST_CASE("The ground zooms out as you climb: full size on the deck, half at 30,000 ft") {
    CHECK(ground_zoom(0.0f, 600.0f, 0.5f) == doctest::Approx(1.0f));
    CHECK(ground_zoom(300.0f, 600.0f, 0.5f) == doctest::Approx(0.75f));
    CHECK(ground_zoom(600.0f, 600.0f, 0.5f) == doctest::Approx(0.5f));
    CHECK(ground_zoom(900.0f, 600.0f, 0.5f) == doctest::Approx(0.5f));
    CHECK(ground_zoom(-5.0f, 600.0f, 0.5f) == doctest::Approx(1.0f));
}

TEST_CASE("Changing the scale in the tuning file re-derives every plane") {
    Tuning t;
    std::string errors;
    CHECK(from_tuning("scale.u_per_mph = 0.5\n", t, errors));
    CHECK(t.rules.planes[0].flight.max_level_u_s == doctest::Approx(117.0f)); // 234 x 0.5
    CHECK(from_tuning("damage.wound_damage = 7\n", t, errors));
    CHECK(t.rules.planes[1].damage.wound_damage == doctest::Approx(7.0f));
}

namespace {
// Seconds of climbing a 30,000 ft climb takes from the deck at the plane's best climbing speed,
// kept clear of the stall (a stall loses height: design/flight.md). Each plane climbs up to where
// its climb starts to fade (#259), and the time is scaled to 30,000 ft, so every plane's pace
// compares on one footing whatever its ceiling.
float climb_seconds(const PlaneRules& pr) {
    const FlightParams& f = pr.flight;
    const float flying = f.stall_u_s + f.stall_margin_u_s;
    float best_v = flying;
    float best = 0.0f;
    for (float v = flying; v <= f.max_level_u_s; v += 0.5f) {
        const float climb = v * (thrust(pr.aero, v, 1.0f) - drag(pr.aero, f, v)) / f.gravity;
        if (climb > best) {
            best = climb;
            best_v = v;
        }
    }
    FlightParams long_tank = f;
    long_tank.tank_s = 1e6f; // so the fuel lasts the test
    Body b = start_body(long_tank, 0.0f, 0.0f, 0.0f);
    b.z = 0.0f;
    b.speed_u_s = best_v;
    b.throttle = 1.0f;
    InputCommand nudge;
    nudge.pitch = 1; // the smallest hold, so the nose doesn't ease back
    int ticks = 0;
    const float to_u = f.climb_fade_from * f.ceiling_u;
    while (b.z < to_u - 0.5f && ticks < 1000 * kTicksPerSecond) {
        // Hold the steady climb angle for the current speed.
        const float excess = thrust(pr.aero, b.speed_u_s, 1.0f) - drag(pr.aero, f, b.speed_u_s);
        const float held = std::asin(std::clamp(excess / f.gravity, 0.0f, 0.9f));
        b.pitch_deg = held * 180.0f / 3.14159265f;
        fly(b, nudge, long_tank, pr.aero, kTickSeconds);
        ++ticks;
    }
    return static_cast<float>(ticks) / static_cast<float>(kTicksPerSecond) * 600.0f / to_u;
}
} // namespace

TEST_CASE(
    "Each plane climbs to its own real service ceiling, the picks in design/planes.md (#259)") {
    const Rules rules;
    for (const auto& [id, feet] :
         std::initializer_list<std::pair<PlaneId, float>>{{PlaneId::P12E, 26300.0f},
                                                          {PlaneId::P26A, 27400.0f},
                                                          {PlaneId::P36A, 32700.0f},
                                                          {PlaneId::P40B, 32400.0f},
                                                          {PlaneId::P40E, 30000.0f},
                                                          {PlaneId::F4F4, 34000.0f},
                                                          {PlaneId::P38F, 39000.0f},
                                                          {PlaneId::Ar65E, 24935.0f},
                                                          {PlaneId::He51B, 25300.0f},
                                                          {PlaneId::Bf109B, 26575.0f},
                                                          {PlaneId::Bf109E3, 34100.0f},
                                                          {PlaneId::Bf110C, 32810.0f},
                                                          {PlaneId::Bf109F4, 38060.0f},
                                                          {PlaneId::Fw190A3, 34450.0f},
                                                          {PlaneId::Ju87D, 24000.0f},
                                                          {PlaneId::Fury1, 28000.0f},
                                                          {PlaneId::Gauntlet2, 33500.0f},
                                                          {PlaneId::Gladiator1, 32800.0f},
                                                          {PlaneId::Hurricane1, 33500.0f},
                                                          {PlaneId::Spitfire1, 34700.0f},
                                                          {PlaneId::Beaufighter1, 28900.0f},
                                                          {PlaneId::Hurricane2c, 35600.0f},
                                                          {PlaneId::Spitfire5b, 37500.0f},
                                                          {PlaneId::B6A, 14100.0f},
                                                          {PlaneId::B10B, 24200.0f},
                                                          {PlaneId::Do23G, 13800.0f},
                                                          {PlaneId::He111B2, 22965.0f},
                                                          {PlaneId::Heyford, 21000.0f},
                                                          {PlaneId::Blenheim1, 27280.0f},
                                                          {PlaneId::F22A, 65000.0f},
                                                          {PlaneId::XWing, 65000.0f},
                                                          // The US fighters of 1943-45 (#247).
                                                          {PlaneId::P47D, 40500.0f},
                                                          {PlaneId::F6F3, 37000.0f},
                                                          {PlaneId::P51B, 42000.0f},
                                                          {PlaneId::F4U1D, 39300.0f},
                                                          {PlaneId::P51D, 41600.0f},
                                                          {PlaneId::Bf109G6, 36700.0f},
                                                          {PlaneId::Fw190A8, 33800.0f},
                                                          {PlaneId::Fw190F8, 32800.0f},
                                                          {PlaneId::Fw190D9, 36400.0f},
                                                          {PlaneId::Typhoon1b, 32200.0f},
                                                          {PlaneId::Spitfire9, 43400.0f},
                                                          {PlaneId::Mosquito6, 33000.0f},
                                                          {PlaneId::Tempest5, 34000.0f},
                                                          {PlaneId::A2N3, 29500.0f},
                                                          {PlaneId::Ki10, 32800.0f},
                                                          {PlaneId::A5M4, 32150.0f},
                                                          {PlaneId::Ki27b, 32900.0f},
                                                          {PlaneId::A6M2, 38500.0f},
                                                          {PlaneId::Ki43, 38500.0f},
                                                          {PlaneId::Ki44, 36745.0f},
                                                          {PlaneId::Ki45, 35200.0f},
                                                          {PlaneId::Ki61, 35100.0f},
                                                          {PlaneId::A6M5, 38500.0f},
                                                          {PlaneId::Ki84, 36100.0f},
                                                          {PlaneId::N1K2, 35300.0f}}) {
        const std::string key(plane_type(id).id);
        CAPTURE(key);
        CHECK(plane_type(id).ceiling_ft == doctest::Approx(feet));
        CHECK(rules.planes[static_cast<std::size_t>(id)].flight.ceiling_u ==
              doctest::Approx(feet / 50.0f));
    }
    // A plane's own ceiling never passes the game's, whatever its data says.
    PlaneType high = plane_type(PlaneId::P26A);
    high.ceiling_ft = 90000.0f;
    CHECK(derive_flight(high, rules.flight, rules.scale).ceiling_u ==
          doctest::Approx(rules.flight.ceiling_u));
}

TEST_CASE("Japan's other eleven fighters carry their reviewed figures (design/japan.md)") {
    struct Row {
        PlaneId id;
        const char* name; // short
        int year;
        float mph;
        float fpm;
        float stall;
        float turn_s;
        float hours;
        float ceiling;
        float damage_s; // its fixed guns', at the damage the shop prices them by (#429)
    };
    const Rules r;
    const WeaponParams priced = priced_weapons(r.weapon, r.price);
    for (const Row& row : std::initializer_list<Row>{
             {PlaneId::Ki10, "Ki-10-II", 1937, 249.0f, 2600.0f, 63.0f, 15.0f, 3.2f, 32800.0f,
              28.3f},
             {PlaneId::A5M4, "A5M4", 1938, 270.0f, 2790.0f, 63.0f, 14.0f, 2.7f, 32150.0f, 28.3f},
             {PlaneId::Ki27b, "Ki-27b", 1939, 292.0f, 3300.0f, 65.0f, 12.0f, 1.8f, 32900.0f, 28.3f},
             {PlaneId::A6M2, "A6M2", 1940, 331.0f, 3000.0f, 69.0f, 14.0f, 5.5f, 38500.0f, 167.0f},
             {PlaneId::Ki43, "Ki-43-I", 1941, 308.0f, 3200.0f, 61.0f, 13.0f, 5.1f, 38500.0f, 42.3f},
             {PlaneId::Ki44, "Ki-44-II", 1942, 376.0f, 3940.0f, 93.0f, 19.0f, 2.3f, 36745.0f,
              103.3f},
             {PlaneId::Ki45, "Ki-45 KAI", 1942, 340.0f, 2500.0f, 78.0f, 20.0f, 4.7f, 35200.0f,
              128.3f},
             {PlaneId::Ki61, "Ki-61-I", 1943, 367.0f, 2440.0f, 76.0f, 18.0f, 3.65f, 35100.0f,
              131.2f},
             {PlaneId::A6M5, "A6M5", 1943, 351.0f, 3140.0f, 71.0f, 15.0f, 5.5f, 38500.0f, 156.3f},
             {PlaneId::Ki84, "Ki-84-I", 1944, 388.0f, 3000.0f, 92.0f, 18.5f, 3.1f, 36100.0f,
              256.2f},
             {PlaneId::N1K2, "N1K2-J", 1945, 380.0f, 3470.0f, 90.0f, 18.0f, 3.5f, 35300.0f, 266.7f},
         }) {
        const PlaneType& t = plane_type(row.id);
        CAPTURE(std::string(t.name));
        CHECK(model_name(row.id) == row.name);
        CHECK(t.nation == Nation::Japan);
        CHECK(t.year == row.year);
        CHECK(t.top_mph == doctest::Approx(row.mph));
        CHECK(t.climb_fpm == doctest::Approx(row.fpm));
        CHECK(t.stall_mph == doctest::Approx(row.stall));
        CHECK(t.turn_s == doctest::Approx(row.turn_s));
        CHECK(t.endurance_h == doctest::Approx(row.hours));
        CHECK(t.ceiling_ft == doctest::Approx(row.ceiling));
        CHECK(t.bombs == 0); // only the A2N3 has them from the start
        float damage = 0.0f;
        for (int g = 0; g < t.gun_count; ++g) {
            const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            if (gun.mount == Mount::Fixed) {
                const float hit = priced.calibres[static_cast<std::size_t>(gun.calibre)].damage;
                damage += gun.rpm / 60.0f * hit;
            }
        }
        CHECK(damage == doctest::Approx(row.damage_s).epsilon(0.01));
    }
}

TEST_CASE("Climbing 30,000 ft takes about two minutes in a fighter, longer in a bomber") {
    const Rules rules;
    const float p26 = climb_seconds(rules.planes[0]);
    const float he51 = climb_seconds(rules.planes[1]);
    const float b10 = climb_seconds(rules.planes[2]);
    const float he111 = climb_seconds(rules.planes[3]);
    // The tree's others: every fighter climbs the whole way in a couple of minutes or so.
    for (const PlaneId id :
         {PlaneId::P12E, PlaneId::Ar65E, PlaneId::P36A, PlaneId::Bf109B, PlaneId::Fury1,
          PlaneId::Gauntlet2, PlaneId::Gladiator1, PlaneId::Hurricane1, PlaneId::Spitfire1,
          PlaneId::Bf109E3, PlaneId::Bf109F4, PlaneId::Fw190A3, PlaneId::Bf110C,
          // The US fighters of 1940-42 (#246).
          PlaneId::P40B, PlaneId::P40E, PlaneId::F4F4, PlaneId::P38F,
          // The UK's (#246).
          PlaneId::Beaufighter1, PlaneId::Hurricane2c, PlaneId::Spitfire5b,
          // Germany's of 1943-45, batch 1 (#247), the Fw 190F-8 among them.
          PlaneId::Bf109G6, PlaneId::Fw190A8, PlaneId::Fw190F8, PlaneId::Fw190D9,
          // The UK's fighters of 1942-43, batch 1 (#247).
          PlaneId::Typhoon1b, PlaneId::Spitfire9, PlaneId::Mosquito6, PlaneId::Tempest5,
          // The US fighters of 1943-45 (#247).
          PlaneId::P47D, PlaneId::F6F3, PlaneId::P51B, PlaneId::F4U1D, PlaneId::P51D,
          // Japan's first (design/planes/a2n.md).
          PlaneId::A2N3, PlaneId::Ki10, PlaneId::A5M4, PlaneId::Ki27b, PlaneId::A6M2, PlaneId::Ki43,
          PlaneId::Ki44, PlaneId::Ki45, PlaneId::Ki61, PlaneId::A6M5, PlaneId::Ki84,
          PlaneId::N1K2}) {
        const float s = climb_seconds(rules.planes[static_cast<std::size_t>(id)]);
        CAPTURE(static_cast<int>(id));
        CAPTURE(s);
        // The Tempest V's 4,380 ft/min, the best climb in the game, takes about 65 s (#247).
        CHECK(s > 60.0f);
        CHECK(s < 170.0f);
    }
    // The Ju 87D, an attack plane at its real 1,500 ft/min, takes longer than the fighters and
    // less than a bomber.
    const float ju87 = climb_seconds(rules.planes[static_cast<std::size_t>(PlaneId::Ju87D)]);
    CAPTURE(ju87);
    CHECK(ju87 > 170.0f);
    CHECK(ju87 < 240.0f);
    CAPTURE(p26);
    CAPTURE(he51);
    CAPTURE(b10);
    CAPTURE(he111);
    CHECK(p26 > 110.0f);
    CHECK(p26 < 130.0f);
    CHECK(he51 > 110.0f);
    CHECK(he51 < 130.0f);
    CHECK(b10 > 190.0f);
    CHECK(b10 < 225.0f);
    CHECK(he111 > 260.0f);
    CHECK(he111 < 300.0f);
}

TEST_CASE("Stalled with no power, every plane falls, picks up speed and recovers") {
    const Rules r;
    for (const PlaneId id :
         {PlaneId::P12E, PlaneId::P26A, PlaneId::P36A, PlaneId::Ar65E, PlaneId::He51B,
          PlaneId::Bf109B, PlaneId::Fury1, PlaneId::Gauntlet2, PlaneId::Gladiator1,
          PlaneId::Hurricane1, PlaneId::Spitfire1, PlaneId::Bf109E3, PlaneId::Bf109F4,
          PlaneId::Fw190A3, PlaneId::Bf110C, PlaneId::Ju87D, PlaneId::P40B, PlaneId::P40E,
          PlaneId::F4F4, PlaneId::P38F, PlaneId::Beaufighter1, PlaneId::Hurricane2c,
          PlaneId::Spitfire5b, PlaneId::Bf109G6, PlaneId::Fw190A8, PlaneId::Fw190F8,
          PlaneId::Fw190D9,
          // The UK's fighters of 1942-43, batch 1 (#247).
          PlaneId::Typhoon1b, PlaneId::Spitfire9, PlaneId::Mosquito6, PlaneId::Tempest5,
          // The US fighters of 1943-45 (#247).
          PlaneId::P47D, PlaneId::F6F3, PlaneId::P51B, PlaneId::F4U1D, PlaneId::P51D}) {
        for (const bool dead : {true, false}) { // engine off, or throttled right back
            CAPTURE(static_cast<int>(id));
            CAPTURE(dead);
            World w;
            Body b = new_plane(r, id, 1000.0f, 1000.0f, 0.0f);
            const FlightParams& f = plane_of(r, b).flight;
            b.z = 300.0f;
            b.speed_u_s = 0.0f; // as slow as it gets
            b.pitch_deg = 30.0f;
            b.throttle = 0.0f;
            if (dead) {
                b.fuel = 0.0f;
            }
            w.bodies.push_back(b);
            float fastest = 0.0f;
            bool recovered = false;
            for (int i = 0; i < 8 * kTicksPerSecond; ++i) {
                step(w, std::vector<InputCommand>{InputCommand{}}, r);
                fastest = std::max(fastest, w.bodies[0].speed_u_s);
                recovered = recovered || (i > kTicksPerSecond && !w.bodies[0].stalled);
            }
            CHECK(recovered);
            CHECK(fastest > f.stall_u_s + f.stall_margin_u_s);
            CHECK(w.bodies[0].z < 300.0f - 20.0f);
        }
    }
}

TEST_CASE("Every propeller plane stays level on a third of full power, and no less") {
    const Rules rules;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& t = plane_type(i);
        if (t.jet) {
            continue;
        }
        const PlaneRules& pr = rules.planes[static_cast<std::size_t>(i)];
        CAPTURE(std::string(t.id));
        float least = 1.0f;
        for (float v = pr.flight.stall_u_s; v <= pr.flight.max_level_u_s; v += 0.25f) {
            least = std::min(least, drag(pr.aero, pr.flight, v) / thrust(pr.aero, v, 1.0f));
        }
        CHECK(least == doctest::Approx(1.0f / 3.0f).epsilon(0.02));
        // Engine stopped, it glides 12 forward for 1 down at its best glide speed.
        const float sink =
            pr.flight.glide_drag * drag(pr.aero, pr.flight, pr.flight.best_glide_u_s);
        const float sin_glide = sink / pr.flight.gravity;
        CHECK(std::sqrt(1.0f - sin_glide * sin_glide) / sin_glide ==
              doctest::Approx(12.0f).epsilon(0.02));
    }
}

TEST_CASE("Guns are named by nation and units: .303 on British planes, 7.9 in metric") {
    CHECK(std::string(gun_label(Calibre::Rifle, Nation::US, UnitSystem::Imperial)) == ".30");
    CHECK(std::string(gun_label(Calibre::Rifle, Nation::UK, UnitSystem::Imperial)) == ".303");
    CHECK(std::string(gun_label(Calibre::Rifle, Nation::Germany, UnitSystem::Metric)) == "7.9");
    CHECK(std::string(gun_label(Calibre::Rifle, Nation::UK, UnitSystem::Metric)) == "7.7");
    CHECK(std::string(gun_label(Calibre::Rifle, Nation::Japan, UnitSystem::Metric)) == "7.7");
    CHECK(std::string(gun_label(Calibre::Rifle, Nation::US, UnitSystem::Metric)) == "7.9");
    CHECK(std::string(gun_label(Calibre::Heavy, Nation::UK, UnitSystem::Imperial)) == ".50");
    // The German MG 131 reads "13" in metric, as their 7.92 mm guns read "7.9" (owner, #247 X4).
    CHECK(std::string(gun_label(Calibre::Heavy, Nation::Germany, UnitSystem::Metric)) == "13");
    CHECK(std::string(gun_label(Calibre::Heavy, Nation::Germany, UnitSystem::Imperial)) == ".50");
    CHECK(std::string(gun_label(Calibre::Heavy, Nation::US, UnitSystem::Metric)) == ".50");
    CHECK(std::string(gun_label(Calibre::Heavy, Nation::Japan, UnitSystem::Metric)) == "12.7");
    CHECK(std::string(gun_label(Calibre::Heavy, Nation::Japan, UnitSystem::Imperial)) == ".50");
    // The XF-77 Starling's laser is named by its gun, not by its 20 mm-equivalent calibre.
    CHECK(std::string(gun_display_label(GunType::XWingLaser, Calibre::Cannon20, Nation::US,
                                        UnitSystem::Imperial)) == "L-7");
    CHECK(std::string(gun_display_label(GunType::M61a2, Calibre::Cannon20, Nation::US,
                                        UnitSystem::Imperial)) == "20mm");
    CHECK(GunSpec{}.barrels == 1); // one gun an entry, unless it stands for a pair
}

TEST_CASE("The UK's first three fighters carry the owner's approved figures (#250)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float endurance_h;
    };
    for (const Approved& a : {Approved{PlaneId::Fury1, "fury1", "Hawker Fury I", ModelId::Fury,
                                       1931, 207.0f, 2260.0f, 60.0f, 1.7f},
                              Approved{PlaneId::Gauntlet2, "gauntlet2", "Gloster Gauntlet II",
                                       ModelId::Gauntlet, 1936, 230.0f, 2300.0f, 55.0f, 2.3f},
                              Approved{PlaneId::Gladiator1, "gladiator1", "Gloster Gladiator I",
                                       ModelId::Gladiator, 1937, 253.0f, 2300.0f, 53.0f, 2.0f}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(t.nation == Nation::UK);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph));
        CHECK(t.turn_s == doctest::Approx(13.0f)); // every one: a full circle in 13 s
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.engines == 1);
        CHECK(t.size == doctest::Approx(1.0f));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f));
        CHECK(t.tail_hp == doctest::Approx(30.0f));
        CHECK(t.bombs == 0); // bombs are their upgrade
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        // Two synchronised Vickers .303s at 850 rounds a minute, 600 rounds each.
        REQUIRE(t.gun_count >= 2);
        for (int g = 0; g < 2; ++g) {
            const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            CHECK(gun.calibre == Calibre::Rifle);
            CHECK(gun.rpm == doctest::Approx(850.0f));
            CHECK(gun.rounds == 600);
            CHECK(gun.mount == Mount::Fixed);
            CHECK(gun.barrels == 1);
        }
    }
    const auto sides = [](PlaneId id, int g) {
        return plane_type(id).guns[static_cast<std::size_t>(g)].side_u;
    };
    CHECK(plane_type(PlaneId::Fury1).gun_count == 2);
    CHECK(sides(PlaneId::Fury1, 0) == doctest::Approx(-0.5f));
    CHECK(sides(PlaneId::Fury1, 1) == doctest::Approx(0.5f));
    CHECK(plane_type(PlaneId::Gauntlet2).gun_count == 2);
    CHECK(sides(PlaneId::Gauntlet2, 0) == doctest::Approx(-1.0f));
    CHECK(sides(PlaneId::Gauntlet2, 1) == doctest::Approx(1.0f));
    // The Gladiator as No. 72 Squadron got its first: the Vickers in the fuselage sides and a
    // Lewis under each lower wing with one 97-round drum.
    const PlaneType& glad = plane_type(PlaneId::Gladiator1);
    REQUIRE(glad.gun_count == 4);
    CHECK(sides(PlaneId::Gladiator1, 0) == doctest::Approx(-1.1f));
    CHECK(sides(PlaneId::Gladiator1, 1) == doctest::Approx(1.1f));
    for (int g = 2; g < 4; ++g) {
        const GunSpec& lewis = glad.guns[static_cast<std::size_t>(g)];
        CHECK(lewis.calibre == Calibre::Rifle);
        CHECK(lewis.rpm == doctest::Approx(800.0f));
        CHECK(lewis.rounds == 97);
        CHECK(std::abs(lewis.side_u) == doctest::Approx(4.84f));
    }
    // In the air: two .303s on the Fury and Gauntlet, four on the Gladiator.
    const Rules rules;
    const Body fury = new_plane(rules, PlaneId::Fury1, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(fury, plane_of(rules, fury), Calibre::Rifle) == 1200);
    CHECK(fury.loadout.bombs == 0);
    CHECK(fury.damage.engines == 1);
    const Body glad_body = new_plane(rules, PlaneId::Gladiator1, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(glad_body, plane_of(rules, glad_body), Calibre::Rifle) == 1394);
    // Their game values (design/planes/<id>.md, from the scale): the Fury's 133 u/s, the
    // Gauntlet's 147 and the Gladiator's 162; each turns at 123 degrees a second.
    for (const auto& [id, top] :
         {std::pair{PlaneId::Fury1, 133.0f}, std::pair{PlaneId::Gauntlet2, 147.0f},
          std::pair{PlaneId::Gladiator1, 162.0f}}) {
        const FlightParams& f = rules.planes[static_cast<std::size_t>(id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(top).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(123.0f).epsilon(0.01));
    }
}

TEST_CASE("The A2N3 carries its proposed figures, the first of Japan's line") {
    // design/planes/a2n.md: approved by the contributor, 2026-12-22; the owner's confirmation is
    // pending.
    PlaneId found = PlaneId::P26A;
    CHECK(find_plane("a2n", found));
    CHECK(found == PlaneId::A2N3);
    CHECK(static_cast<int>(PlaneId::A2N3) == 43); // after the others: no plane's number moved
    const PlaneType& t = plane_type(PlaneId::A2N3);
    CHECK(std::string(t.name) == "Nakajima A2N3");
    CHECK(std::string(model_name(PlaneId::A2N3)) == "A2N3");
    CHECK(t.nation == Nation::Japan);
    CHECK(t.role == Role::Fighter);
    CHECK(t.model == ModelId::A2N);
    CHECK(t.year == 1933);
    CHECK(t.top_mph == doctest::Approx(182.0f));
    CHECK(t.climb_fpm == doctest::Approx(1900.0f));
    CHECK(t.stall_mph == doctest::Approx(60.0f));
    CHECK(t.turn_s == doctest::Approx(12.0f));
    CHECK(t.endurance_h == doctest::Approx(3.0f));
    CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f));
    CHECK(t.engines == 1);
    CHECK(t.size == doctest::Approx(1.0f));
    CHECK(t.engine_hp == doctest::Approx(40.0f));
    CHECK(t.wing_hp == doctest::Approx(40.0f));
    CHECK(t.fuselage_hp == doctest::Approx(60.0f));
    CHECK(t.tail_hp == doctest::Approx(30.0f));
    CHECK_FALSE(t.jet);
    CHECK_FALSE(t.secret);
    CHECK_FALSE(t.attacker);
    // Two synchronised 7.7 mm Vickers at 850 rounds a minute, 500 rounds each, and two 30 kg bombs.
    REQUIRE(t.gun_count == 2);
    for (int g = 0; g < 2; ++g) {
        const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
        CHECK(gun.calibre == Calibre::Rifle);
        CHECK(gun.rpm == doctest::Approx(850.0f));
        CHECK(gun.rounds == 500);
        CHECK(gun.mount == Mount::Fixed);
        CHECK(gun.barrels == 1);
        CHECK(gun.side_u == doctest::Approx(g == 0 ? -0.45f : 0.45f));
    }
    CHECK(t.bombs == 2);
    CHECK(t.bomb_lb == doctest::Approx(66.0f));
    const Rules rules;
    const Body b = new_plane(rules, PlaneId::A2N3, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(b, plane_of(rules, b), Calibre::Rifle) == 1000);
    CHECK(b.loadout.bombs == 2);
    CHECK(b.damage.engines == 1);
    // Its game values, from the scale: 117 u/s, 133 degrees a second, an 800 s tank.
    const FlightParams& f = rules.planes[static_cast<std::size_t>(PlaneId::A2N3)].flight;
    CHECK(f.max_level_u_s == doctest::Approx(117.0f).epsilon(0.01));
    CHECK(f.turn_rate_deg_s == doctest::Approx(133.0f).epsilon(0.01));
    CHECK(f.tank_s == doctest::Approx(800.0f).epsilon(0.01));
    // The first of its line. Its fits are researched, two steps each.
    CHECK(line_step(PlaneId::A2N3) == 0);
    CHECK(has_looks(PlaneId::A2N3));
    for (const FitPart part :
         {FitPart::Engine, FitPart::Guns, FitPart::Fuel, FitPart::Bombs, FitPart::Flaps}) {
        CHECK(ladder_steps(PlaneId::A2N3, part) == 2);
    }
}

TEST_CASE("The redone pre-war German fighters carry the owner's approved figures (#184, #186, "
          "#188)") {
    // design/planes/he51b.md, ar65.md, bf109b.md (owner, 2026-12-08): the He 51B's stall is its
    // 95 km/h landing speed, and each pair of MG 17s sits at its real troughs on the cowl top.
    struct Approved {
        PlaneId id;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        float side_u;
    };
    for (const Approved& a :
         {Approved{PlaneId::He51B, 1935, 205.0f, 2340.0f, 59.0f, 13.0f, 2.0f, 0.4f},
          Approved{PlaneId::Ar65E, 1933, 186.0f, 2086.0f, 60.0f, 13.0f, 2.3f, 0.5f},
          Approved{PlaneId::Bf109B, 1937, 292.0f, 2200.0f, 75.0f, 18.0f, 1.5f, 0.27f}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(static_cast<int>(a.id));
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph));
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.size == doctest::Approx(1.0f));
        REQUIRE(t.gun_count == 2);
        CHECK(t.guns[0].side_u == doctest::Approx(-a.side_u));
        CHECK(t.guns[1].side_u == doctest::Approx(a.side_u));
        for (int g = 0; g < 2; ++g) {
            const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            CHECK(gun.calibre == Calibre::Rifle);
            CHECK(gun.rpm == doctest::Approx(1000.0f));
            CHECK(gun.rounds == 500);
            CHECK(gun.mount == Mount::Fixed);
        }
    }
}

TEST_CASE("The redone pre-war US fighters carry the owner's approved figures (#183, #185, #187)") {
    // design/planes/p26a.md, p12e.md, p36a.md (owner, 2026-12-08): the P-12E's printed initial
    // climb, and each cowl pair at its real place (the P-26A's guns in the fuselage sides).
    struct Approved {
        PlaneId id;
        float top_mph;
        float climb_fpm;
        float endurance_h;
        float side_u;
    };
    for (const Approved& a : {Approved{PlaneId::P26A, 234.0f, 2360.0f, 1.8f, 1.0f},
                              Approved{PlaneId::P12E, 189.0f, 1920.0f, 3.5f, 0.35f},
                              Approved{PlaneId::P36A, 313.0f, 3400.0f, 2.3f, 0.4f}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(static_cast<int>(a.id));
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.size == doctest::Approx(1.0f));
        REQUIRE(t.gun_count == 2);
        CHECK(t.guns[0].side_u == doctest::Approx(-a.side_u));
        CHECK(t.guns[1].side_u == doctest::Approx(a.side_u));
    }
    // The P-36A's .30 on the left, its .50 on the right.
    CHECK(plane_type(PlaneId::P36A).guns[0].calibre == Calibre::Rifle);
    CHECK(plane_type(PlaneId::P36A).guns[1].calibre == Calibre::Heavy);
}

TEST_CASE("The Hurricane and Spitfire carry the owner's approved figures (#250)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float endurance_h;
        int rounds; // each pair's
        std::array<float, 4> sides;
    };
    // The Hurricane flown to its 1940 standard, the Spitfire to early 1940's
    // (design/planes/<id>.md, owner 2026-12-04).
    for (const Approved& a : {Approved{PlaneId::Hurricane1,
                                       "hurricane1",
                                       "Hawker Hurricane I",
                                       ModelId::Hurricane,
                                       1938,
                                       316.0f,
                                       2610.0f,
                                       70.0f,
                                       2.8f,
                                       668,
                                       {-5.0f, 5.0f, -5.9f, 5.9f}},
                              Approved{PlaneId::Spitfire1,
                                       "spitfire1",
                                       "Supermarine Spitfire I",
                                       ModelId::Spitfire,
                                       1939,
                                       354.0f,
                                       2895.0f,
                                       64.0f,
                                       1.5f,
                                       600,
                                       {-6.1f, 6.1f, -8.7f, 8.7f}}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(t.nation == Nation::UK);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(17.0f));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.engines == 1);
        CHECK(t.size == doctest::Approx(1.0f));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f));
        CHECK(t.tail_hp == doctest::Approx(30.0f));
        CHECK(t.bombs == 0); // bombs are their upgrade
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        // Eight Browning .303s as four pairs, each twice one gun's 1,150 rounds a minute and
        // rounds; the hangar counts the barrels.
        REQUIRE(t.gun_count == 4);
        int barrels = 0;
        for (int g = 0; g < t.gun_count; ++g) {
            const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            CAPTURE(g);
            CHECK(gun.calibre == Calibre::Rifle);
            CHECK(gun.rpm == doctest::Approx(2300.0f));
            CHECK(gun.rounds == a.rounds);
            CHECK(gun.mount == Mount::Fixed);
            CHECK(gun.barrels == 2);
            CHECK(gun.side_u == doctest::Approx(a.sides[static_cast<std::size_t>(g)]));
            barrels += gun.barrels;
        }
        CHECK(barrels == 8);
        // In the air: every round of the eight, no bombs, one engine; and their game values
        // from the scale, each turning at 94 degrees a second.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        CHECK(rounds_left(b, plane_of(rules, b), Calibre::Rifle) == 4 * a.rounds);
        CHECK(b.loadout.bombs == 0);
        CHECK(b.damage.engines == 1);
        const FlightParams& f = rules.planes[static_cast<std::size_t>(a.id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(94.0f).epsilon(0.01));
    }
    // The fourth and fifth steps of the UK's line.
    CHECK(line_step(PlaneId::Hurricane1) == 3);
    CHECK(line_step(PlaneId::Spitfire1) == 4);
}

TEST_CASE("Germany's fighters of 1939-42 carry the owner's approved figures (#246)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* model_name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float endurance_h;
        int gun_count;
        std::array<GunSpec, kMaxGuns> guns;
        int barrels; // the real guns, as the hangar counts them
        int rifle_rounds;
        int cannon_rounds;
    };
    using C = Calibre;
    constexpr Mount kFixed = Mount::Fixed;
    // design/planes/<id>.md, owner 2026-12-04: the Bf 109E-3 of 1940 (on the 1931-39 page), the
    // Bf 109F-4 at 1.3 ata as delivered in 1941, the Fw 190A-3 de-rated as measured in mid-1942;
    // its six guns in four entries, each gun type at its own rate and rounds.
    for (const Approved& a : {Approved{PlaneId::Bf109E3,
                                       "bf109e3",
                                       "Messerschmitt Bf 109E-3",
                                       "Bf 109E-3",
                                       ModelId::Bf109E,
                                       1939,
                                       345.0f,
                                       2840.0f,
                                       72.0f,
                                       1.5f,
                                       4,
                                       {{{C::Rifle, 1000.0f, 1000, -0.27f, kFixed, 1},
                                         {C::Rifle, 1000.0f, 1000, 0.27f, kFixed, 1},
                                         {C::Cannon20, 520.0f, 60, -5.38f, kFixed, 1},
                                         {C::Cannon20, 520.0f, 60, 5.38f, kFixed, 1}}},
                                       4,
                                       2000,
                                       120},
                              Approved{PlaneId::Bf109F4,
                                       "bf109f4",
                                       "Messerschmitt Bf 109F-4",
                                       "Bf 109F-4",
                                       ModelId::Bf109F,
                                       1941,
                                       395.0f,
                                       3650.0f,
                                       77.0f,
                                       1.5f,
                                       3,
                                       {{{C::Cannon20, 700.0f, 200, 0.0f, kFixed, 1},
                                         {C::Rifle, 1000.0f, 500, -0.28f, kFixed, 1},
                                         {C::Rifle, 1000.0f, 500, 0.28f, kFixed, 1}}},
                                       3,
                                       1000,
                                       200},
                              Approved{PlaneId::Fw190A3,
                                       "fw190a3",
                                       "Focke-Wulf Fw 190A-3",
                                       "Fw 190A-3",
                                       ModelId::Fw190,
                                       1942,
                                       375.0f,
                                       3050.0f,
                                       105.0f,
                                       1.7f,
                                       4,
                                       {{{C::Rifle, 2000.0f, 1800, 0.0f, kFixed, 2},
                                         {C::Cannon20, 1400.0f, 500, 0.0f, kFixed, 2},
                                         {C::Cannon20, 520.0f, 60, -6.2f, kFixed, 1},
                                         {C::Cannon20, 520.0f, 60, 6.2f, kFixed, 1}}},
                                       6,
                                       1800,
                                       620}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.model_name);
        CHECK(t.nation == Nation::Germany);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(21.0f));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.engines == 1);
        CHECK(t.size == doctest::Approx(1.0f));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f));
        CHECK(t.tail_hp == doctest::Approx(30.0f));
        CHECK(t.bombs == 0); // the bomb is their upgrade
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        REQUIRE(t.gun_count == a.gun_count);
        int barrels = 0;
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
            barrels += t.guns[static_cast<std::size_t>(g)].barrels;
        }
        CHECK(barrels == a.barrels);
        // In the air: every round, no bombs, one engine; and their game values from the scale,
        // each turning at 76 degrees a second.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        CHECK(rounds_left(b, plane_of(rules, b), Calibre::Rifle) == a.rifle_rounds);
        CHECK(rounds_left(b, plane_of(rules, b), Calibre::Cannon20) == a.cannon_rounds);
        CHECK(b.loadout.bombs == 0);
        CHECK(b.damage.engines == 1);
        const FlightParams& f = rules.planes[static_cast<std::size_t>(a.id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(76.0f).epsilon(0.01));
    }
    // The Fw 190A-3 stalls highest of the fighters: its measured 105 mph is 67 u/s.
    const Rules rules;
    CHECK(rules.planes[static_cast<std::size_t>(PlaneId::Fw190A3)].flight.stall_u_s ==
          doctest::Approx(67.3f).epsilon(0.01));
}

TEST_CASE("The Beaufighter I, Hurricane IIc and Spitfire Vb carry the owner's approved figures "
          "(#246)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* short_name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        int engines;
        float size;
        std::array<float, 4> hp; // each engine, each wing, fuselage, tail
        std::array<GunSpec, 4> guns;
        std::array<int, kCalibres> barrels; // the hangar's count: .303s, .50s, 20 mm
    };
    constexpr auto kFixed = Mount::Fixed;
    // design/planes/<id>.md, owner 2026-12-04: the Beaufighter IF the day fighter without radar,
    // its HP a fighter's times its 1.5 hit size but each engine a fighter's (C1); the Hurricane
    // IIc as its 1941 data sheet; the Spitfire Vb as A&AEE tried W3134.
    for (const Approved& a : {Approved{PlaneId::Beaufighter1,
                                       "beaufighter1",
                                       "Bristol Beaufighter I",
                                       "Beaufighter I",
                                       ModelId::Beaufighter,
                                       1940,
                                       323.0f,
                                       1850.0f,
                                       78.0f,
                                       24.0f,
                                       6.4f,
                                       2,
                                       1.5f,
                                       {40.0f, 60.0f, 90.0f, 45.0f},
                                       {{{Calibre::Cannon20, 1300.0f, 120, -1.13f, kFixed, 2},
                                         {Calibre::Cannon20, 1300.0f, 120, 1.13f, kFixed, 2},
                                         {Calibre::Rifle, 4600.0f, 4000, 13.74f, kFixed, 4},
                                         {Calibre::Rifle, 2300.0f, 2000, -13.36f, kFixed, 2}}},
                                       {6, 0, 4}},
                              Approved{PlaneId::Hurricane2c,
                                       "hurricane2c",
                                       "Hawker Hurricane IIc",
                                       "Hurricane IIc",
                                       ModelId::Hurricane2c,
                                       1941,
                                       327.0f,
                                       2490.0f,
                                       71.0f,
                                       18.0f,
                                       2.2f,
                                       1,
                                       1.0f,
                                       {40.0f, 40.0f, 60.0f, 30.0f},
                                       {{{Calibre::Cannon20, 650.0f, 90, -4.7f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 90, 4.7f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 90, -6.3f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 90, 6.3f, kFixed, 1}}},
                                       {0, 0, 4}},
                              Approved{PlaneId::Spitfire5b,
                                       "spitfire5b",
                                       "Supermarine Spitfire Vb",
                                       "Spitfire Vb",
                                       ModelId::Spitfire5b,
                                       1941,
                                       371.0f,
                                       3250.0f,
                                       65.0f,
                                       17.0f,
                                       1.5f,
                                       1,
                                       1.0f,
                                       {40.0f, 40.0f, 60.0f, 30.0f},
                                       {{{Calibre::Cannon20, 650.0f, 60, -5.2f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 60, 5.2f, kFixed, 1},
                                         {Calibre::Rifle, 2300.0f, 700, -8.7f, kFixed, 2},
                                         {Calibre::Rifle, 2300.0f, 700, 8.7f, kFixed, 2}}},
                                       {4, 0, 2}}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name);
        CHECK(t.nation == Nation::UK);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f)); // a fighter's, the twin's too
        CHECK(t.engines == a.engines);
        CHECK(t.size == doctest::Approx(a.size));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(a.hp[0]));
        CHECK(t.wing_hp == doctest::Approx(a.hp[1]));
        CHECK(t.fuselage_hp == doctest::Approx(a.hp[2]));
        CHECK(t.tail_hp == doctest::Approx(a.hp[3]));
        CHECK(t.bombs == 0); // bombs are their upgrade
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        // Four entries, each standing for its guns at their combined rate and rounds; none a
        // gunner's (the Beaufighter IF's observer had no gun).
        REQUIRE(t.gun_count == 4);
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
        }
        // In the air: every round, no bombs, its engines and HP, no gunners; the hangar counts
        // every barrel.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        const PlaneRules& pr = plane_of(rules, b);
        CHECK(pilot_guns(pr) == a.barrels);
        for (const Calibre c : {Calibre::Rifle, Calibre::Cannon20}) {
            int rounds = 0;
            for (const GunSpec& g : a.guns) {
                rounds += g.calibre == c ? g.rounds : 0;
            }
            CHECK(rounds_left(b, pr, c) == rounds);
        }
        CHECK(b.loadout.bombs == 0);
        CHECK(b.damage.engines == a.engines);
        CHECK(b.damage.engine == doctest::Approx(a.hp[0]));
        CHECK(b.damage.engine2 == doctest::Approx(a.engines > 1 ? a.hp[0] : 0.0f));
        CHECK(b.damage.left_wing == doctest::Approx(a.hp[1]));
        CHECK(b.damage.fuselage == doctest::Approx(a.hp[2]));
        CHECK(pr.damage.gunners == 0);
        CHECK_FALSE(pr.damage.engines_inboard); // the twin's are out on its wings
        // Its game values from the scale.
        CHECK(pr.flight.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(pr.flight.turn_rate_deg_s ==
              doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
        CHECK(pr.flight.pitch_rate_deg_s == doctest::Approx(60.0f));
        // In the UK's line, after the Spitfire I (#246).
        CHECK(line_step(a.id) >= 5);
    }
    // The design's game values: the Beaufighter 207 u/s and a 1,707 s tank, the Hurricane IIc 210
    // u/s and 587 s, the Spitfire Vb 238 u/s and 400 s.
    const Rules rules;
    for (const auto& [id, top, tank] : {std::tuple{PlaneId::Beaufighter1, 207.0f, 1707.0f},
                                        std::tuple{PlaneId::Hurricane2c, 210.0f, 587.0f},
                                        std::tuple{PlaneId::Spitfire5b, 238.0f, 400.0f}}) {
        const FlightParams& f = rules.planes[static_cast<std::size_t>(id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(top).epsilon(0.005));
        CHECK(f.tank_s == doctest::Approx(tank).epsilon(0.005));
    }
}

TEST_CASE("The P-47D, F6F-3 and P-51B carry the owner's approved figures (#247)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* short_name;
        ModelId model;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        float ceiling_ft;
        std::array<GunSpec, 4> guns;
        int fifties; // the hangar's count of .50s
    };
    constexpr auto kFixed = Mount::Fixed;
    constexpr auto kHeavy = Calibre::Heavy;
    // design/planes/<id>.md, owner 2026-12-07: the P-47D-10/-11 at war emergency power with 267
    // rounds a gun (T1-T3); the F6F-3 at full load (N1); the P-51B-1/-5 (M1). Each a fighter's
    // hit size and HP (X1); the guns' places from the reference drawings.
    for (const Approved& a : {Approved{PlaneId::P47D,
                                       "p47d",
                                       "Republic P-47D Thunderbolt",
                                       "P-47D",
                                       ModelId::P47,
                                       433.0f,
                                       2750.0f,
                                       100.0f,
                                       21.0f,
                                       3.6f,
                                       40500.0f,
                                       {{{kHeavy, 1600.0f, 534, -7.07f, kFixed, 2},
                                         {kHeavy, 1600.0f, 534, 7.07f, kFixed, 2},
                                         {kHeavy, 1600.0f, 534, -7.85f, kFixed, 2},
                                         {kHeavy, 1600.0f, 534, 7.85f, kFixed, 2}}},
                                       8},
                              Approved{PlaneId::F6F3,
                                       "f6f3",
                                       "Grumman F6F-3 Hellcat",
                                       "F6F-3",
                                       ModelId::Hellcat,
                                       380.0f,
                                       2900.0f,
                                       86.0f,
                                       19.0f,
                                       6.0f,
                                       37000.0f,
                                       {{{kHeavy, 1600.0f, 800, -6.17f, kFixed, 2},
                                         {kHeavy, 1600.0f, 800, 6.17f, kFixed, 2},
                                         {kHeavy, 800.0f, 400, -6.88f, kFixed, 1},
                                         {kHeavy, 800.0f, 400, 6.88f, kFixed, 1}}},
                                       6},
                              Approved{PlaneId::P51B,
                                       "p51b",
                                       "North American P-51B Mustang",
                                       "P-51B",
                                       ModelId::P51B,
                                       441.0f,
                                       3600.0f,
                                       89.0f,
                                       21.0f,
                                       2.8f,
                                       42000.0f,
                                       {{{kHeavy, 800.0f, 350, -5.22f, kFixed, 1},
                                         {kHeavy, 800.0f, 350, 5.22f, kFixed, 1},
                                         {kHeavy, 800.0f, 280, -5.67f, kFixed, 1},
                                         {kHeavy, 800.0f, 280, 5.67f, kFixed, 1}}},
                                       4}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name);
        CHECK(t.nation == Nation::US);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == 1943);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.ceiling_ft == doctest::Approx(a.ceiling_ft));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f));
        CHECK(t.engines == 1);
        CHECK(t.size == doctest::Approx(1.0f));
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f));
        CHECK(t.tail_hp == doctest::Approx(30.0f));
        CHECK(t.bombs == 0);                              // bombs are their upgrade
        CHECK(t.dive_brake_mph == doctest::Approx(0.0f)); // none of them had any
        CHECK_FALSE(t.attacker);
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        REQUIRE(t.gun_count == 4);
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
        }
        // In the air: every round, no bombs, one engine, no gunners; the hangar counts every
        // barrel; its game values from the scale.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        const PlaneRules& pr = plane_of(rules, b);
        CHECK(pilot_guns(pr) == std::array<int, kCalibres>{0, a.fifties});
        int rounds = 0;
        for (const GunSpec& g : a.guns) {
            rounds += g.rounds;
        }
        CHECK(rounds_left(b, pr, Calibre::Heavy) == rounds);
        CHECK(b.loadout.bombs == 0);
        CHECK(b.damage.engines == 1);
        CHECK(pr.damage.gunners == 0);
        CHECK(pr.flight.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(pr.flight.turn_rate_deg_s ==
              doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
        CHECK(pr.flight.ceiling_u == doctest::Approx(a.ceiling_ft / 50.0f));
    }
    // The design's game values: the P-47D 278 u/s and a 960 s tank, the F6F-3 244 u/s and 1,600
    // s, the P-51B 283 u/s and 747 s.
    const Rules rules;
    for (const auto& [id, top, tank] :
         {std::tuple{PlaneId::P47D, 277.6f, 960.0f}, std::tuple{PlaneId::F6F3, 243.6f, 1600.0f},
          std::tuple{PlaneId::P51B, 282.7f, 746.7f}}) {
        const FlightParams& f = rules.planes[static_cast<std::size_t>(id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(top).epsilon(0.005));
        CHECK(f.tank_s == doctest::Approx(tank).epsilon(0.005));
    }
}

TEST_CASE("The F4U-1D and P-51D carry the owner's approved figures (#247)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* short_name;
        ModelId model;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        float ceiling_ft;
        float dive_brake_mph;
        std::array<GunSpec, 4> guns;
        float top_u_s;
        float tank_s;
    };
    constexpr auto kFixed = Mount::Fixed;
    constexpr auto kHeavy = Calibre::Heavy;
    // design/planes/<id>.md, owner 2026-12-07: the F4U-1D at combat power with its pylons (K2),
    // its ceiling at normal power (H3), its lowered wheels as dive brakes at 325 mph (K1); the
    // P-51D-15/-20 with its measured flaps-down stall (D1). Each a fighter's hit size and HP (X1).
    for (const Approved& a : {Approved{PlaneId::F4U1D,
                                       "f4u1d",
                                       "Vought F4U-1D Corsair",
                                       "F4U-1D",
                                       ModelId::Corsair,
                                       409.0f,
                                       3370.0f,
                                       87.5f,
                                       19.0f,
                                       5.4f,
                                       39300.0f,
                                       325.0f,
                                       {{{kHeavy, 1600.0f, 800, -6.5f, kFixed, 2},
                                         {kHeavy, 1600.0f, 800, 6.5f, kFixed, 2},
                                         {kHeavy, 800.0f, 400, -7.16f, kFixed, 1},
                                         {kHeavy, 800.0f, 400, 7.16f, kFixed, 1}}},
                                       262.2f,
                                       1440.0f},
                              Approved{PlaneId::P51D,
                                       "p51d",
                                       "North American P-51D Mustang",
                                       "P-51D",
                                       ModelId::P51D,
                                       437.0f,
                                       3600.0f,
                                       93.0f,
                                       21.0f,
                                       3.6f,
                                       41600.0f,
                                       0.0f,
                                       {{{kHeavy, 800.0f, 400, -5.19f, kFixed, 1},
                                         {kHeavy, 800.0f, 400, 5.19f, kFixed, 1},
                                         {kHeavy, 1600.0f, 540, -5.89f, kFixed, 2},
                                         {kHeavy, 1600.0f, 540, 5.89f, kFixed, 2}}},
                                       280.1f,
                                       960.0f}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name);
        CHECK(t.nation == Nation::US);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == 1944);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.ceiling_ft == doctest::Approx(a.ceiling_ft));
        CHECK(t.dive_brake_mph == doctest::Approx(a.dive_brake_mph));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f));
        CHECK(t.engines == 1);
        CHECK(t.size == doctest::Approx(1.0f));
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f));
        CHECK(t.tail_hp == doctest::Approx(30.0f));
        CHECK(t.bombs == 0); // none as built: bombs are their upgrade
        CHECK_FALSE(t.attacker);
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        CHECK(t.gunner_arc_deg == doctest::Approx(0.0f)); // no rear gunner
        REQUIRE(t.gun_count == 4);
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
        }
        // In the air: every round, no bombs, one engine, no gunners; the hangar counts six .50s;
        // its game values from the scale, and the Corsair's braked dive.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        const PlaneRules& pr = plane_of(rules, b);
        CHECK(pilot_guns(pr) == std::array<int, kCalibres>{0, 6});
        int rounds = 0;
        for (const GunSpec& g : a.guns) {
            rounds += g.rounds;
        }
        CHECK(rounds_left(b, pr, Calibre::Heavy) == rounds);
        CHECK(b.loadout.bombs == 0);
        CHECK(b.damage.engines == 1);
        CHECK(pr.damage.gunners == 0);
        CHECK(pr.flight.max_level_u_s == doctest::Approx(a.top_u_s).epsilon(0.005));
        CHECK(pr.flight.tank_s == doctest::Approx(a.tank_s).epsilon(0.005));
        CHECK(pr.flight.turn_rate_deg_s ==
              doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
        CHECK(pr.flight.ceiling_u == doctest::Approx(a.ceiling_ft / 50.0f));
        CHECK(pr.flight.dive_brake_u_s == doctest::Approx(a.dive_brake_mph * 0.641f));
    }
}

TEST_CASE("The UK's bombers carry the owner's approved figures (#250)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        ModelId model;
        int year;
        float top_mph;
        float cruise_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        float raid_top_ft;
        std::array<float, 4> hp; // engine, each wing, fuselage, tail
        int bombs;               // of 250 lb
        int gunners;
        int gunner_at; // which: bit 0 nose, 1 dorsal, 2 ventral
    };
    // design/planes/heyford.md and blenheim1.md, owner 2026-12-04: the Heyford IA of 1933 with the
    // early bombers' toughness, the Blenheim I with the later ones'.
    for (const Approved& a : {Approved{PlaneId::Heyford,
                                       "heyford",
                                       "Handley Page Heyford",
                                       ModelId::Heyford,
                                       1933,
                                       142.0f,
                                       115.0f,
                                       700.0f,
                                       55.0f,
                                       28.0f,
                                       8.0f,
                                       12000.0f,
                                       {45.0f, 75.0f, 120.0f, 45.0f},
                                       10,
                                       3,
                                       0b111},
                              Approved{PlaneId::Blenheim1,
                                       "blenheim1",
                                       "Bristol Blenheim I",
                                       ModelId::Blenheim,
                                       1937,
                                       285.0f,
                                       200.0f,
                                       1540.0f,
                                       85.0f,
                                       30.0f,
                                       5.6f,
                                       15000.0f,
                                       {60.0f, 100.0f, 160.0f, 60.0f},
                                       4,
                                       1,
                                       0b010}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(t.nation == Nation::UK);
        CHECK(t.role == Role::Bomber);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.cruise_mph == doctest::Approx(a.cruise_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph));
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(30.0f)); // every bomber's
        CHECK(t.engines == 2);
        CHECK(t.size == doctest::Approx(2.0f));
        CHECK(t.raid_top_ft == doctest::Approx(a.raid_top_ft));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(a.hp[0]));
        CHECK(t.wing_hp == doctest::Approx(a.hp[1]));
        CHECK(t.fuselage_hp == doctest::Approx(a.hp[2]));
        CHECK(t.tail_hp == doctest::Approx(a.hp[3]));
        CHECK(t.bomb_lb == doctest::Approx(250.0f));
        CHECK(t.bombs == a.bombs);
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        // In the air: both engines, its HP and bombs, and only the gunners it carries.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        const DamageParams& d = plane_of(rules, b).damage;
        CHECK(b.damage.engines == 2);
        CHECK(b.damage.engine == doctest::Approx(a.hp[0]));
        CHECK(b.damage.engine2 == doctest::Approx(a.hp[0]));
        CHECK(b.damage.fuselage == doctest::Approx(a.hp[2]));
        CHECK(b.loadout.bombs == a.bombs);
        CHECK(d.gunners == a.gunners);
        CHECK(d.gunner_at == a.gunner_at);
        CHECK_FALSE(d.engines_inboard); // out on the wings
        // Its game values from the scale.
        const FlightParams& f = rules.planes[static_cast<std::size_t>(a.id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
        CHECK(f.pitch_rate_deg_s == doctest::Approx(30.0f));
    }
    // The Heyford's three Lewis guns, 700 rounds a minute, six 97-round drums each (est.).
    const PlaneType& heyford = plane_type(PlaneId::Heyford);
    REQUIRE(heyford.gun_count == 3);
    const std::array<Mount, 3> mounts{Mount::Nose, Mount::Dorsal, Mount::Ventral};
    for (int g = 0; g < 3; ++g) {
        CHECK(sim(heyford.guns[static_cast<std::size_t>(g)]) ==
              GunSpec{Calibre::Rifle, 700.0f, 582, 0.0f, mounts[static_cast<std::size_t>(g)], 1});
    }
    // The Blenheim I's Vickers K in the dorsal turret, and the pilot's fixed Browning in the port
    // wing, carried as data only.
    const PlaneType& blenheim = plane_type(PlaneId::Blenheim1);
    REQUIRE(blenheim.gun_count == 2);
    CHECK(sim(blenheim.guns[0]) == GunSpec{Calibre::Rifle, 1140.0f, 400, -9.5f, Mount::Fixed, 1});
    CHECK(sim(blenheim.guns[1]) == GunSpec{Calibre::Rifle, 950.0f, 400, 0.0f, Mount::Dorsal, 1});
    // The UK's raiders: the Heyford first, the Blenheim I later.
    CHECK(bombers_of(Nation::UK) == Bombers{PlaneId::Heyford, PlaneId::Blenheim1});
    CHECK(bomber_line(Nation::UK).size() == 2);
}

TEST_CASE("The Bf 110C and Ju 87D carry the owner's approved figures (#246)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* short_name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float endurance_h;
        int engines;
        float size;
        std::array<float, 4> hp; // each engine, each wing, fuselage, tail
        float bomb_lb;
        int bombs;
    };
    // design/planes/<id>.md, owner 2026-12-04: the Bf 110C as the C-4 of summer 1940 without its
    // crew armour, with the DB 601A; hit size by its area against the P-36A, and a fighter's HP
    // times that, each engine a fighter's. The Ju 87D-1 with one SC 500, a fighter's hit size and
    // HP.
    for (const Approved& a : {Approved{PlaneId::Bf110C,
                                       "bf110c",
                                       "Messerschmitt Bf 110C",
                                       "Bf 110C",
                                       ModelId::Bf110,
                                       1940,
                                       336.0f,
                                       2165.0f,
                                       80.0f,
                                       3.1f,
                                       2,
                                       1.4f,
                                       {40.0f, 56.0f, 84.0f, 42.0f},
                                       0.0f,
                                       0},
                              Approved{PlaneId::Ju87D,
                                       "ju87d",
                                       "Junkers Ju 87D",
                                       "Ju 87D",
                                       ModelId::Ju87,
                                       1942,
                                       255.0f,
                                       1500.0f,
                                       76.0f,
                                       2.25f,
                                       1,
                                       1.0f,
                                       {40.0f, 40.0f, 60.0f, 30.0f},
                                       1102.0f,
                                       1}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name);
        CHECK(t.nation == Nation::Germany);
        CHECK(t.role == Role::Fighter); // the Ju 87D, an attack plane, flies like a fighter
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(22.0f));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f)); // a fighter's
        CHECK(t.engines == a.engines);
        CHECK(t.size == doctest::Approx(a.size));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(a.hp[0]));
        CHECK(t.wing_hp == doctest::Approx(a.hp[1]));
        CHECK(t.fuselage_hp == doctest::Approx(a.hp[2]));
        CHECK(t.tail_hp == doctest::Approx(a.hp[3]));
        CHECK(t.bomb_lb == doctest::Approx(a.bomb_lb));
        CHECK(t.bombs == a.bombs);
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        // In the German line (#246): the Bf 110C its fifth step, the Ju 87D its eighth.
        CHECK(line_step(a.id) == (a.id == PlaneId::Bf110C ? 4 : 7));
        // In the air: its engines and HP, its bombs, its rear gunner's place; its game values
        // from the scale, a full circle of 22 s at 73 degrees a second.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        const DamageParams& d = plane_of(rules, b).damage;
        CHECK(b.damage.engines == a.engines);
        CHECK(b.damage.engine == doctest::Approx(a.hp[0]));
        CHECK(b.damage.left_wing == doctest::Approx(a.hp[1]));
        CHECK(b.damage.fuselage == doctest::Approx(a.hp[2]));
        CHECK(b.damage.tail == doctest::Approx(a.hp[3]));
        CHECK(b.loadout.bombs == a.bombs);
        CHECK(d.gunners == 1);
        CHECK(d.gunner_at == 0b010); // the dorsal place
        const FlightParams& f = rules.planes[static_cast<std::size_t>(a.id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(72.65f).epsilon(0.01));
        CHECK(f.pitch_rate_deg_s == doctest::Approx(60.0f));
    }

    // The Bf 110C's guns: the four MG 17s as two pairs, each twice one gun's 1,200 rounds a minute
    // and 1,000 rounds; the MG FF pair, 2 x 530 rounds a minute and 2 x 180 rounds; the radio
    // operator's MG 15 aft. The hangar counts 4 x 7.92 mm and 2 x 20 mm.
    const PlaneType& bf110 = plane_type(PlaneId::Bf110C);
    REQUIRE(bf110.gun_count == 4);
    CHECK(sim(bf110.guns[0]) == GunSpec{Calibre::Rifle, 2400.0f, 2000, -0.4f, Mount::Fixed, 2});
    CHECK(sim(bf110.guns[1]) == GunSpec{Calibre::Rifle, 2400.0f, 2000, 0.4f, Mount::Fixed, 2});
    CHECK(sim(bf110.guns[2]) == GunSpec{Calibre::Cannon20, 1060.0f, 360, 0.0f, Mount::Fixed, 2});
    CHECK(sim(bf110.guns[3]) == GunSpec{Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Dorsal, 1});
    const Rules rules;
    const PlaneRules& bf110_rules = rules.planes[static_cast<std::size_t>(PlaneId::Bf110C)];
    const auto rifle = static_cast<std::size_t>(Calibre::Rifle);
    const auto cannon = static_cast<std::size_t>(Calibre::Cannon20);
    CHECK(pilot_guns(bf110_rules)[rifle] == 4);
    CHECK(pilot_guns(bf110_rules)[cannon] == 2);
    const Body bf = new_plane(rules, PlaneId::Bf110C, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(bf, bf110_rules, Calibre::Rifle) == 4000); // the pilot's, not the MG 15's
    CHECK(rounds_left(bf, bf110_rules, Calibre::Cannon20) == 360);
    // Two engines out on the wings, each a fighter's 40 HP.
    CHECK(bf.damage.engine2 == doctest::Approx(40.0f));
    CHECK_FALSE(bf110_rules.damage.engines_inboard);

    // The Ju 87D's: an MG 17 in each wing at 1,200 rounds a minute, 1,000 rounds each, and the
    // radio operator's MG 81Z, a twin gun, 3,000 rounds a minute for the pair and 2,000 rounds.
    const PlaneType& ju87 = plane_type(PlaneId::Ju87D);
    REQUIRE(ju87.gun_count == 3);
    CHECK(sim(ju87.guns[0]) == GunSpec{Calibre::Rifle, 1200.0f, 1000, -5.0f, Mount::Fixed, 1});
    CHECK(sim(ju87.guns[1]) == GunSpec{Calibre::Rifle, 1200.0f, 1000, 5.0f, Mount::Fixed, 1});
    CHECK(sim(ju87.guns[2]) == GunSpec{Calibre::Rifle, 3000.0f, 2000, 0.0f, Mount::Dorsal, 2});
    const PlaneRules& ju87_rules = rules.planes[static_cast<std::size_t>(PlaneId::Ju87D)];
    CHECK(pilot_guns(ju87_rules)[rifle] == 2);
    const Body ju = new_plane(rules, PlaneId::Ju87D, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(ju, ju87_rules, Calibre::Rifle) == 2000);
}

namespace {
// A raider heading north, holding its course, with a player beside it at (dx, dy, dz).
World raid_with(const Rules& r, PlaneId bomber, float dx, float dy, float dz) {
    World w;
    Body player = new_plane(r, PlaneId::P26A, 5000.0f + dx, 5000.0f + dy, 0.0f);
    player.z = 200.0f + dz;
    player.speed_u_s = 84.0f;
    player.throttle = 0.36f;
    Body raider = new_plane(r, bomber, 5000.0f, 5000.0f, 0.0f);
    raider.z = 200.0f;
    raider.speed_u_s = 84.0f;
    w.bodies = {player, raider};
    Pilot pilot = new_pilot(1, Style::Turn, Skill{0.0f, 0.15f}, w.rng);
    pilot.duty = Duty::Bomb;
    pilot.course_deg = 0.0f;
    pilot.height_u = 200.0f;
    pilot.cruise_u_s = 84.0f;
    w.pilots = {pilot};
    return w;
}

std::array<int, 3> fired_after(World& w, const Rules& r, float seconds) {
    for (int i = 0; i < static_cast<int>(std::lround(seconds * kTicksPerSecond)); ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
    }
    const auto& g = w.bodies[1].loadout.guns;
    return {g[0].fired, g[1].fired, g[2].fired};
}
} // namespace

TEST_CASE("The Heyford's three gunners each fire in their own arc") {
    const Rules r;
    {
        World w = raid_with(r, PlaneId::Heyford, 0.0f, 80.0f, 0.0f); // ahead: the nose gun
        const auto f = fired_after(w, r, 1.0f);
        CHECK(f[0] > 0);
        CHECK(f[1] == 0);
        CHECK(f[2] == 0);
    }
    {
        World w = raid_with(r, PlaneId::Heyford, 0.0f, -80.0f, 30.0f); // behind, above: dorsal
        const auto f = fired_after(w, r, 2.0f);
        CHECK(f[0] == 0);
        CHECK(f[1] > 0);
        CHECK(f[2] == 0);
    }
    {
        World w = raid_with(r, PlaneId::Heyford, 0.0f, -80.0f, -30.0f); // behind, below: ventral
        const auto f = fired_after(w, r, 2.0f);
        CHECK(f[0] == 0);
        CHECK(f[1] == 0);
        CHECK(f[2] > 0);
    }
}

TEST_CASE("A Blenheim I raider never fires its fixed wing gun; its one gunner fires aft") {
    const Rules r;
    for (const float dz : {0.0f, 30.0f}) {
        // Dead ahead and in range of the fixed gun, level or a little above: nothing fires, as a
        // raider holds its course and never presses fire, and it has no nose gunner.
        CAPTURE(dz);
        World w = raid_with(r, PlaneId::Blenheim1, -9.5f, 60.0f, dz); // in line with it
        const auto f = fired_after(w, r, 3.0f);
        CHECK(f[0] == 0);
        CHECK(f[1] == 0);
        CHECK(w.bodies[1].loadout.guns[0].rounds == 400);
        CHECK(std::none_of(w.rounds.begin(), w.rounds.end(),
                           [](const Round& round) { return round.owner == 1; }));
    }
    // Behind and above: the dorsal gunner's Vickers K, and still never the fixed gun.
    World w = raid_with(r, PlaneId::Blenheim1, 0.0f, -80.0f, 30.0f);
    const auto f = fired_after(w, r, 2.0f);
    CHECK(f[0] == 0);
    CHECK(f[1] > 0);
}

TEST_CASE("Hits on a Blenheim I go to its dorsal gunner only, never a nose or ventral one") {
    const Rules r;
    const Body b = new_plane(r, PlaneId::Blenheim1, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(r, b).damage;
    REQUIRE(d.gunners == 1);
    Rng rng(11);
    std::array<int, kParts> hits{};
    for (int i = 0; i < 20000; ++i) {
        for (const HitFrom from : {HitFrom::Ahead, HitFrom::Behind}) {
            ++hits[static_cast<std::size_t>(strike_part(b, {Zone::Body, false}, from, d, rng))];
        }
    }
    CHECK(hits[static_cast<std::size_t>(Part::NoseGunner)] == 0);
    CHECK(hits[static_cast<std::size_t>(Part::VentralGunner)] == 0);
    CHECK(static_cast<float>(hits[static_cast<std::size_t>(Part::DorsalGunner)]) / 200.0f ==
          doctest::Approx(8.0f).epsilon(0.1)); // of the hits from behind
}

namespace {
// The US fighters of 1940-42 as the owner approved them (#246, design/planes/<id>.md,
// 2026-12-04).
struct UsApproved {
    PlaneId id;
    const char* key;
    const char* name;
    const char* short_name; // as the hangar names it
    ModelId model;
    int year;
    float top_mph;
    float climb_fpm;
    float stall_mph; // with its factory flaps
    float turn_s;
    float endurance_h;
    int engines;
    float size;
    std::array<float, 4> hp; // each engine, each wing, fuselage, tail
    std::array<GunSpec, kMaxGuns> guns;
    int gun_count;
    std::array<int, kCalibres> barrels; // the real guns by calibre: .30, .50, 20 mm
};
constexpr std::array<float, 4> kFighterHp{40.0f, 40.0f, 60.0f, 30.0f};
// The P-40B's two synchronised cowl .50s and its two wing pairs of .30s; the P-40E's and F4F-4's
// six wing .50s as each wing's inner pair and its outer gun; the P-38F's 20 mm and four .50s in
// the nose, the .50s as two pairs, with its hit size and HP by area (owner, C1).
constexpr std::array<UsApproved, 4> kUsApproved{
    {{PlaneId::P40B,
      "p40b",
      "Curtiss P-40B",
      "P-40B",
      ModelId::P40,
      1941,
      352.0f,
      2860.0f,
      73.0f,
      18.0f,
      2.7f,
      1,
      1.0f,
      kFighterHp,
      {{{Calibre::Heavy, 600.0f, 380, -0.35f, Mount::Fixed, 1},
        {Calibre::Heavy, 600.0f, 380, 0.35f, Mount::Fixed, 1},
        {Calibre::Rifle, 2400.0f, 1000, -5.3f, Mount::Fixed, 2},
        {Calibre::Rifle, 2400.0f, 1000, 5.3f, Mount::Fixed, 2}}},
      4,
      {4, 2, 0}},
     {PlaneId::P40E,
      "p40e",
      "Curtiss P-40E Warhawk",
      "P-40E",
      ModelId::P40E,
      1941,
      362.0f,
      2400.0f,
      80.0f,
      20.0f,
      2.3f,
      1,
      1.0f,
      kFighterHp,
      {{{Calibre::Heavy, 1600.0f, 470, -5.18f, Mount::Fixed, 2},
        {Calibre::Heavy, 1600.0f, 470, 5.18f, Mount::Fixed, 2},
        {Calibre::Heavy, 800.0f, 235, -6.09f, Mount::Fixed, 1},
        {Calibre::Heavy, 800.0f, 235, 6.09f, Mount::Fixed, 1}}},
      4,
      {0, 6, 0}},
     {PlaneId::F4F4,
      "f4f4",
      "Grumman F4F-4 Wildcat",
      "F4F-4",
      ModelId::Wildcat,
      1942,
      318.0f,
      1820.0f,
      81.0f,
      18.0f,
      4.8f,
      1,
      1.0f,
      kFighterHp,
      {{{Calibre::Heavy, 1600.0f, 480, -5.3f, Mount::Fixed, 2},
        {Calibre::Heavy, 1600.0f, 480, 5.3f, Mount::Fixed, 2},
        {Calibre::Heavy, 800.0f, 240, -7.8f, Mount::Fixed, 1},
        {Calibre::Heavy, 800.0f, 240, 7.8f, Mount::Fixed, 1}}},
      4,
      {0, 6, 0}},
     {PlaneId::P38F,
      "p38f",
      "Lockheed P-38F Lightning",
      "P-38F",
      ModelId::P38,
      1942,
      395.0f,
      3000.0f,
      100.0f,
      21.0f,
      4.1f,
      2,
      1.35f,
      {40.0f, 54.0f, 81.0f, 40.5f},
      {{{Calibre::Cannon20, 650.0f, 150, 0.0f, Mount::Fixed, 1},
        {Calibre::Heavy, 1700.0f, 1000, -0.56f, Mount::Fixed, 2},
        {Calibre::Heavy, 1700.0f, 1000, 0.56f, Mount::Fixed, 2}}},
      3,
      {0, 4, 1}}}};
} // namespace

TEST_CASE("The US fighters of 1940-42 carry the owner's approved figures (#246)") {
    const Rules rules;
    for (const UsApproved& a : kUsApproved) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name); // its nickname left off too
        CHECK(t.nation == Nation::US);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph));
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f));
        CHECK(t.engines == a.engines);
        CHECK(t.size == doctest::Approx(a.size));
        CHECK(t.ceiling_ft > 0.0f); // its own real ceiling (#259; every one is pinned below)
        CHECK(t.engine_hp == doctest::Approx(a.hp[0]));
        CHECK(t.wing_hp == doctest::Approx(a.hp[1]));
        CHECK(t.fuselage_hp == doctest::Approx(a.hp[2]));
        CHECK(t.tail_hp == doctest::Approx(a.hp[3]));
        CHECK(t.bombs == 0); // bombs are their upgrade
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        // Its guns, an entry standing for a pair where it has more guns than entries (owner,
        // #250); the hangar counts every real gun.
        REQUIRE(t.gun_count == a.gun_count);
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
        }
        const PlaneRules& pr = rules.planes[static_cast<std::size_t>(a.id)];
        CHECK(pilot_guns(pr) == a.barrels);
        // In the air: every round of each calibre, no bombs, its engines and HP.
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        for (int c = 0; c < kCalibres; ++c) {
            int rounds = 0;
            for (int g = 0; g < t.gun_count; ++g) {
                const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
                rounds += static_cast<int>(gun.calibre) == c ? gun.rounds : 0;
            }
            CAPTURE(c);
            CHECK(rounds_left(b, plane_of(rules, b), static_cast<Calibre>(c)) == rounds);
        }
        CHECK(b.loadout.bombs == 0);
        CHECK(b.damage.engines == a.engines);
        CHECK(b.damage.engine == doctest::Approx(a.hp[0]));
        CHECK(b.damage.engine2 == doctest::Approx(a.engines > 1 ? a.hp[0] : 0.0f));
        CHECK(b.damage.left_wing == doctest::Approx(a.hp[1]));
        CHECK(b.damage.right_wing == doctest::Approx(a.hp[1]));
        CHECK(b.damage.fuselage == doctest::Approx(a.hp[2]));
        CHECK(b.damage.tail == doctest::Approx(a.hp[3]));
        // Its game values from the scale.
        const FlightParams& f = pr.flight;
        CHECK(f.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
        CHECK(f.stall_u_s == doctest::Approx(a.stall_mph * 0.641f).epsilon(0.01));
    }
}

TEST_CASE("The P-38F's two engines are in its booms: hit over them from a side or astern, and the "
          "gondola's hits are fuselage") {
    const Rules r;
    Body b = new_plane(r, PlaneId::P38F, 1000.0f, 1000.0f, 0.0f); // heading north
    const DamageParams& d = plane_of(r, b).damage;
    CHECK(d.engines == 2);
    CHECK_FALSE(d.engines_inboard); // out on the wings, as the twins'
    // From a side, the near boom's engine is in the way while that wing stands.
    const BodyShape& s = body_shape(ModelId::P38);
    const float v = (s.nacelle.back + s.nacelle.front) * 0.5f;
    const auto from_east = [&] {
        return plane_hit(b, r.weapon, 1060.0f, 1000.0f + v, 940.0f, 1000.0f + v);
    };
    REQUIRE(from_east());
    CHECK(from_east()->strike.zone == Zone::Engine);
    CHECK(from_east()->strike.right);
    // Astern, along the left boom: the left engine.
    const auto astern = plane_hit(b, r.weapon, 1000.0f - 6.15f, 960.0f, 1000.0f - 6.15f, 1040.0f);
    REQUIRE(astern);
    CHECK(astern->strike.zone == Zone::Engine);
    CHECK_FALSE(astern->strike.right);
    // Hits along the gondola, from ahead, are never an engine's.
    Rng rng(7);
    for (int i = 0; i < 2000; ++i) {
        const Part p = strike_part(b, {Zone::Body, false}, HitFrom::Ahead, d, rng);
        CHECK(p != Part::Engine);
        CHECK(p != Part::Engine2);
    }
    // With its right wing gone, the right engine goes with it.
    b.damage.right_wing = 0.0f;
    REQUIRE(from_east());
    CHECK(from_east()->strike.zone != Zone::Engine);
}

TEST_CASE("The fighters' rear gunners have their real arcs; the Ju 87D is an attack plane (#246)") {
    // design/planes/<id>.md, owner C3: the Ju 87D's GSL-K 81 45 degrees each side of the tail, up
    // to 60 and down to 15; the Bf 110C's MG 15 about 60 each side, level or above (est.).
    const PlaneType& ju = plane_type(PlaneId::Ju87D);
    CHECK(ju.gunner_arc_deg == doctest::Approx(45.0f));
    CHECK(ju.gunner_up_deg == doctest::Approx(60.0f));
    CHECK(ju.gunner_down_deg == doctest::Approx(15.0f));
    CHECK(ju.attacker);
    const PlaneType& bf = plane_type(PlaneId::Bf110C);
    CHECK(bf.gunner_arc_deg == doctest::Approx(60.0f));
    CHECK(bf.gunner_up_deg == doctest::Approx(90.0f));
    CHECK(bf.gunner_down_deg == doctest::Approx(0.0f));
    CHECK_FALSE(bf.attacker);
    // The only other attack planes are the Fw 190F-8 and the Typhoon Ib (#247), and only the two
    // and Japan's Ki-45 carry a fighter's rear gunner.
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        const PlaneType& t = plane_type(id);
        CAPTURE(std::string(t.id));
        CHECK(t.attacker ==
              (id == PlaneId::Ju87D || id == PlaneId::Fw190F8 || id == PlaneId::Typhoon1b));
        bool rear = false;
        for (int g = 0; g < t.gun_count; ++g) {
            rear = rear || t.guns[static_cast<std::size_t>(g)].mount != Mount::Fixed;
        }
        if (t.role == Role::Fighter) {
            CHECK(rear == (id == PlaneId::Ju87D || id == PlaneId::Bf110C || id == PlaneId::Ki45));
            CHECK((t.gunner_arc_deg > 0.0f) == rear);
        }
    }
}

TEST_CASE("Every plane with its engines out on its wings loses an engine with a wing") {
    // The owner's rule (2026-12-05): on every twin whose engines are out on its wings, each engine
    // hangs from its wing in the model (Engine the left, Engine2 the right), so a lost wing takes
    // it; single-engined planes and the twins with their engines in the body hang nothing.
    const Rules rules;
    int twins = 0;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& t = plane_type(i);
        const PlaneRules& pr = rules.planes[static_cast<std::size_t>(i)];
        CAPTURE(std::string(t.id));
        const bool out_on_wings = t.engines > 1 && !pr.damage.engines_inboard;
        twins += out_on_wings ? 1 : 0;
        bool hung = false;
        for (const Block& b : plane_model(t.model)) {
            if (b.part == Part::Engine || b.part == Part::Engine2) {
                const Part wing = b.part == Part::Engine ? Part::LeftWing : Part::RightWing;
                CHECK(b.mount == (out_on_wings ? wing : Part::Fuselage));
            }
            hung = hung || b.mount != Part::Fuselage;
        }
        CHECK(hung == out_on_wings);
    }
    // The B-10B, He 111B-2, B-6A, Do 23G, Heyford, Blenheim I, Bf 110C, P-38F, Beaufighter I,
    // Mosquito FB.VI, Ki-45 and the XF-77 Starling's wing-pair engines.
    CHECK(twins == 12);
}

TEST_CASE("Germany's fighters of 1943-45, batch 1, carry the owner's approved figures (#247)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* short_name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        float ceiling_ft;
        int gun_count;
        std::array<GunSpec, kMaxGuns> guns;
        int barrels; // the real guns, as the hangar counts them
        int heavy_rounds;
        int cannon_rounds;
        float bomb_lb;
        int bombs;
        bool attacker;
    };
    using C = Calibre;
    constexpr Mount kFixed = Mount::Fixed;
    // design/planes/<id>.md, owner 2026-12-07 (every Proposed figure and these picks): the G-6
    // of late 1943 at 1.42 ata (G1), the hub cannon and the two MG 131s at their traced places;
    // the A-8 at its raised boost (A1), six guns in four entries as on the A-3; the F-8 clean at
    // 395 mph (F2) with one SC 500 (F3), each gun in its own entry at its traced place.
    for (const Approved& a : {Approved{PlaneId::Bf109G6,
                                       "bf109g6",
                                       "Messerschmitt Bf 109G-6",
                                       "Bf 109G-6",
                                       ModelId::Bf109G,
                                       1943,
                                       398.0f,
                                       3350.0f,
                                       80.0f,
                                       22.0f,
                                       1.4f,
                                       36700.0f,
                                       3,
                                       {{{C::Cannon20, 700.0f, 200, 0.0f, kFixed, 1},
                                         {C::Heavy, 750.0f, 300, -0.27f, kFixed, 1},
                                         {C::Heavy, 750.0f, 300, 0.27f, kFixed, 1}}},
                                       3,
                                       600,
                                       200,
                                       0.0f,
                                       0,
                                       false},
                              Approved{PlaneId::Fw190A8,
                                       "fw190a8",
                                       "Focke-Wulf Fw 190A-8",
                                       "Fw 190A-8",
                                       ModelId::Fw190A8,
                                       1944,
                                       405.0f,
                                       3500.0f,
                                       110.0f,
                                       22.0f,
                                       2.1f,
                                       33800.0f,
                                       4,
                                       {{{C::Heavy, 1500.0f, 950, 0.0f, kFixed, 2},
                                         {C::Cannon20, 1400.0f, 500, 0.0f, kFixed, 2},
                                         {C::Cannon20, 700.0f, 140, -5.87f, kFixed, 1},
                                         {C::Cannon20, 700.0f, 140, 5.87f, kFixed, 1}}},
                                       6,
                                       950,
                                       780,
                                       0.0f,
                                       0,
                                       false},
                              Approved{PlaneId::Fw190F8,
                                       "fw190f8",
                                       "Focke-Wulf Fw 190F-8",
                                       "Fw 190F-8",
                                       ModelId::Fw190F8,
                                       1944,
                                       395.0f,
                                       2350.0f,
                                       105.0f,
                                       24.0f,
                                       1.8f,
                                       32800.0f,
                                       4,
                                       {{{C::Heavy, 750.0f, 475, -0.28f, kFixed, 1},
                                         {C::Heavy, 750.0f, 475, 0.28f, kFixed, 1},
                                         {C::Cannon20, 700.0f, 250, -2.33f, kFixed, 1},
                                         {C::Cannon20, 700.0f, 250, 2.33f, kFixed, 1}}},
                                       4,
                                       950,
                                       500,
                                       1102.0f,
                                       1,
                                       true}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name);
        CHECK(t.nation == Nation::Germany);
        CHECK(t.role == Role::Fighter); // the F-8, an attack plane, flies like a fighter
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.ceiling_ft == doctest::Approx(a.ceiling_ft));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f));
        CHECK(t.engines == 1);
        CHECK(t.size == doctest::Approx(1.0f)); // X1
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f));
        CHECK(t.tail_hp == doctest::Approx(30.0f));
        CHECK(t.bomb_lb == doctest::Approx(a.bomb_lb));
        CHECK(t.bombs == a.bombs);
        CHECK(t.attacker == a.attacker);
        CHECK(t.dive_brake_mph == doctest::Approx(0.0f)); // none had them
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        // In the German line, after the Ju 87D, the A-8 before the F-8 (#247, owner X7).
        CHECK(line_step(a.id) >= 8);
        REQUIRE(t.gun_count == a.gun_count);
        int barrels = 0;
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
            barrels += t.guns[static_cast<std::size_t>(g)].barrels;
        }
        CHECK(barrels == a.barrels);
        // In the air: every round and its bombs, one engine; its game values from the scale.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        CHECK(rounds_left(b, plane_of(rules, b), Calibre::Heavy) == a.heavy_rounds);
        CHECK(rounds_left(b, plane_of(rules, b), Calibre::Cannon20) == a.cannon_rounds);
        CHECK(b.loadout.bombs == a.bombs);
        CHECK(b.damage.engines == 1);
        const FlightParams& f = rules.planes[static_cast<std::size_t>(a.id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(f.turn_rate_deg_s == doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
    }
    // The F-8's bomb is the Ju 87D's: one SC 500 (owner, F3).
    CHECK(plane_type(PlaneId::Fw190F8).bomb_lb ==
          doctest::Approx(plane_type(PlaneId::Ju87D).bomb_lb));
    CHECK(plane_type(PlaneId::Fw190F8).bombs == plane_type(PlaneId::Ju87D).bombs);
}

TEST_CASE("The Fw 190D-9 carries the owner's approved figures (#247, batch 2)") {
    // design/planes/fw190d9.md, owner 2026-12-07: as delivered in late 1944, measured (W1), every
    // other Proposed figure; its four guns one an entry at their traced places; no bombs as built.
    const PlaneType& t = plane_type(PlaneId::Fw190D9);
    PlaneId found = PlaneId::P26A;
    CHECK(find_plane("fw190d9", found));
    CHECK(found == PlaneId::Fw190D9);
    CHECK(std::string(t.name) == "Focke-Wulf Fw 190D-9");
    CHECK(std::string(model_name(PlaneId::Fw190D9)) == "Fw 190D-9");
    CHECK(t.nation == Nation::Germany);
    CHECK(t.role == Role::Fighter);
    CHECK(t.model == ModelId::Fw190D9);
    CHECK(t.year == 1944);
    CHECK(t.top_mph == doctest::Approx(407.0f));
    CHECK(t.climb_fpm == doctest::Approx(3350.0f));
    CHECK(t.stall_mph == doctest::Approx(110.0f));
    CHECK(t.turn_s == doctest::Approx(22.0f));
    CHECK(t.endurance_h == doctest::Approx(1.8f));
    CHECK(t.ceiling_ft == doctest::Approx(36400.0f));
    CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f));
    CHECK(t.engines == 1);
    CHECK(t.size == doctest::Approx(1.0f)); // X1
    CHECK(t.engine_hp == doctest::Approx(40.0f));
    CHECK(t.wing_hp == doctest::Approx(40.0f));
    CHECK(t.fuselage_hp == doctest::Approx(60.0f));
    CHECK(t.tail_hp == doctest::Approx(30.0f));
    CHECK(t.bombs == 0);
    CHECK_FALSE(t.attacker);
    CHECK(t.dive_brake_mph == doctest::Approx(0.0f));
    CHECK_FALSE(t.jet);
    CHECK_FALSE(t.secret);
    CHECK(line_step(PlaneId::Fw190D9) == 11); // the German line's last (#247)
    REQUIRE(t.gun_count == 4);
    CHECK(sim(t.guns[0]) == GunSpec{Calibre::Heavy, 750.0f, 475, -0.33f, Mount::Fixed, 1});
    CHECK(sim(t.guns[1]) == GunSpec{Calibre::Heavy, 750.0f, 475, 0.33f, Mount::Fixed, 1});
    CHECK(sim(t.guns[2]) == GunSpec{Calibre::Cannon20, 700.0f, 250, -2.35f, Mount::Fixed, 1});
    CHECK(sim(t.guns[3]) == GunSpec{Calibre::Cannon20, 700.0f, 250, 2.35f, Mount::Fixed, 1});
    const Rules rules;
    const Body b = new_plane(rules, PlaneId::Fw190D9, 0.0f, 0.0f, 0.0f);
    CHECK(rounds_left(b, plane_of(rules, b), Calibre::Heavy) == 950);
    CHECK(rounds_left(b, plane_of(rules, b), Calibre::Cannon20) == 500);
    CHECK(b.loadout.bombs == 0);
    const FlightParams& f = rules.planes[static_cast<std::size_t>(PlaneId::Fw190D9)].flight;
    CHECK(f.max_level_u_s == doctest::Approx(407.0f * 0.641f).epsilon(0.01));
    CHECK(f.turn_rate_deg_s == doctest::Approx(72.65f).epsilon(0.01));
    CHECK(f.ceiling_u == doctest::Approx(728.0f));
}

TEST_CASE("The Typhoon Ib, Spitfire IX, Mosquito FB.VI and Tempest V carry the owner's approved "
          "figures (#247)") {
    struct Approved {
        PlaneId id;
        const char* key;
        const char* name;
        const char* short_name;
        ModelId model;
        int year;
        float top_mph;
        float climb_fpm;
        float stall_mph;
        float turn_s;
        float endurance_h;
        float ceiling_ft;
        int engines;
        float size;
        std::array<float, 4> hp; // each engine, each wing, fuselage, tail
        std::array<GunSpec, 4> guns;
        std::array<int, kCalibres> barrels; // the hangar's count: .303s, .50s, 20 mm
        float bomb_lb;                      // each bomb's, as built
        int bombs;
        bool attacker;
    };
    constexpr auto kFixed = Mount::Fixed;
    // design/planes/<id>.md, approved 2026-12-07: the Typhoon Ib as A&AEE tried R.7700 in 1942,
    // with its two 500 lb bombs as built (X1: a fighter's hit size); the F IX as A&AEE tried BF274
    // at the combat rating (S1, S2); the Mosquito FB.VI Series 2 at +18 lb (Q1), its bay's two
    // 500 lb bombs as built (Q3), hit size 1.4 and a fighter's HP times that, each engine a
    // fighter's (Q2).
    for (const Approved& a : {Approved{PlaneId::Typhoon1b,
                                       "typhoon1b",
                                       "Hawker Typhoon Ib",
                                       "Typhoon Ib",
                                       ModelId::Typhoon,
                                       1942,
                                       394.0f,
                                       2790.0f,
                                       78.0f,
                                       21.0f,
                                       2.4f,
                                       32200.0f,
                                       1,
                                       1.0f,
                                       {40.0f, 40.0f, 60.0f, 30.0f},
                                       {{{Calibre::Cannon20, 650.0f, 140, -6.4f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 140, 6.4f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 140, -8.4f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 140, 8.4f, kFixed, 1}}},
                                       {0, 0, 4},
                                       500.0f,
                                       2,
                                       true},
                              Approved{PlaneId::Spitfire9,
                                       "spitfire9",
                                       "Supermarine Spitfire IX",
                                       "Spitfire IX",
                                       ModelId::Spitfire9,
                                       1942,
                                       403.0f,
                                       3860.0f,
                                       70.0f,
                                       17.0f,
                                       1.6f,
                                       43400.0f,
                                       1,
                                       1.0f,
                                       {40.0f, 40.0f, 60.0f, 30.0f},
                                       {{{Calibre::Cannon20, 650.0f, 120, -5.2f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 120, 5.2f, kFixed, 1},
                                         {Calibre::Rifle, 2300.0f, 700, -9.1f, kFixed, 2},
                                         {Calibre::Rifle, 2300.0f, 700, 9.1f, kFixed, 2}}},
                                       {4, 0, 2},
                                       0.0f,
                                       0,
                                       false},
                              Approved{PlaneId::Mosquito6,
                                       "mosquito6",
                                       "de Havilland Mosquito FB.VI",
                                       "Mosquito FB.VI",
                                       ModelId::Mosquito,
                                       1943,
                                       378.0f,
                                       2850.0f,
                                       121.0f,
                                       24.0f,
                                       4.3f,
                                       33000.0f,
                                       2,
                                       1.4f,
                                       {40.0f, 56.0f, 84.0f, 42.0f},
                                       {{{Calibre::Cannon20, 1300.0f, 300, -0.55f, kFixed, 2},
                                         {Calibre::Cannon20, 1300.0f, 300, 0.55f, kFixed, 2},
                                         {Calibre::Rifle, 2300.0f, 1000, -0.48f, kFixed, 2},
                                         {Calibre::Rifle, 2300.0f, 1000, 0.48f, kFixed, 2}}},
                                       {4, 0, 4},
                                       500.0f,
                                       2,
                                       false},
                              // The Tempest V Series 1 as A&AEE tried JN731 (V1, H4), batch 2.
                              Approved{PlaneId::Tempest5,
                                       "tempest5",
                                       "Hawker Tempest V",
                                       "Tempest V",
                                       ModelId::Tempest5,
                                       1944,
                                       432.0f,
                                       4380.0f,
                                       75.0f,
                                       21.0f,
                                       2.2f,
                                       34000.0f,
                                       1,
                                       1.0f,
                                       {40.0f, 40.0f, 60.0f, 30.0f},
                                       {{{Calibre::Cannon20, 650.0f, 150, -6.3f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 150, 6.3f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 140, -7.0f, kFixed, 1},
                                         {Calibre::Cannon20, 650.0f, 140, 7.0f, kFixed, 1}}},
                                       {0, 0, 4},
                                       0.0f,
                                       0,
                                       false}}) {
        const PlaneType& t = plane_type(a.id);
        CAPTURE(a.key);
        PlaneId found = PlaneId::P26A;
        CHECK(find_plane(a.key, found));
        CHECK(found == a.id);
        CHECK(std::string(t.name) == a.name);
        CHECK(std::string(model_name(a.id)) == a.short_name);
        CHECK(t.nation == Nation::UK);
        CHECK(t.role == Role::Fighter);
        CHECK(t.model == a.model);
        CHECK(t.year == a.year);
        CHECK(t.top_mph == doctest::Approx(a.top_mph));
        CHECK(t.climb_fpm == doctest::Approx(a.climb_fpm));
        CHECK(t.stall_mph == doctest::Approx(a.stall_mph)); // with their factory flaps
        CHECK(t.turn_s == doctest::Approx(a.turn_s));
        CHECK(t.endurance_h == doctest::Approx(a.endurance_h));
        CHECK(t.ceiling_ft == doctest::Approx(a.ceiling_ft));
        CHECK(t.pitch_rate_deg_s == doctest::Approx(60.0f)); // a fighter's, the twin's too
        CHECK(t.engines == a.engines);
        CHECK(t.size == doctest::Approx(a.size));
        CHECK(t.engine_hp == doctest::Approx(a.hp[0]));
        CHECK(t.wing_hp == doctest::Approx(a.hp[1]));
        CHECK(t.fuselage_hp == doctest::Approx(a.hp[2]));
        CHECK(t.tail_hp == doctest::Approx(a.hp[3]));
        CHECK(t.bomb_lb == doctest::Approx(a.bomb_lb));
        CHECK(t.bombs == a.bombs);
        CHECK(t.attacker == a.attacker);
        CHECK(t.dive_brake_mph == doctest::Approx(0.0f)); // none of them had any
        CHECK_FALSE(t.jet);
        CHECK_FALSE(t.secret);
        CHECK(t.panel == PanelKind::PreWar);
        // Four entries, each standing for its guns at their combined rate and rounds; none a
        // gunner's (the Mosquito's navigator had no gun).
        REQUIRE(t.gun_count == 4);
        for (int g = 0; g < t.gun_count; ++g) {
            CAPTURE(g);
            CHECK(sim(t.guns[static_cast<std::size_t>(g)]) == a.guns[static_cast<std::size_t>(g)]);
        }
        // In the air: every round, its bombs as built, its engines and HP, no gunners; the hangar
        // counts every barrel.
        const Rules rules;
        const Body b = new_plane(rules, a.id, 0.0f, 0.0f, 0.0f);
        const PlaneRules& pr = plane_of(rules, b);
        CHECK(pilot_guns(pr) == a.barrels);
        for (const Calibre c : {Calibre::Rifle, Calibre::Cannon20}) {
            int rounds = 0;
            for (const GunSpec& g : a.guns) {
                rounds += g.calibre == c ? g.rounds : 0;
            }
            CHECK(rounds_left(b, pr, c) == rounds);
        }
        CHECK(b.loadout.bombs == a.bombs);
        CHECK(b.damage.engines == a.engines);
        CHECK(b.damage.engine == doctest::Approx(a.hp[0]));
        CHECK(b.damage.engine2 == doctest::Approx(a.engines > 1 ? a.hp[0] : 0.0f));
        CHECK(b.damage.left_wing == doctest::Approx(a.hp[1]));
        CHECK(b.damage.fuselage == doctest::Approx(a.hp[2]));
        CHECK(pr.damage.gunners == 0);
        CHECK_FALSE(pr.damage.engines_inboard); // the twin's are out on its wings
        // Its game values from the scale.
        CHECK(pr.flight.max_level_u_s == doctest::Approx(a.top_mph * 0.641f).epsilon(0.01));
        CHECK(pr.flight.turn_rate_deg_s ==
              doctest::Approx(360.0f / a.turn_s * 4.44f).epsilon(0.01));
        CHECK(pr.flight.ceiling_u == doctest::Approx(a.ceiling_ft / 50.0f));
        // In the UK line, after the Spitfire Vb (#247).
        CHECK(line_step(a.id) >= 8);
    }
    // The design's game values: the Typhoon Ib 253 u/s and a 640 s tank, the Spitfire IX 258 u/s
    // and 427 s, the Mosquito FB.VI 242 u/s and 1,147 s, the Tempest V 277 u/s and 587 s.
    const Rules rules;
    for (const auto& [id, top, tank] : {std::tuple{PlaneId::Typhoon1b, 253.0f, 640.0f},
                                        std::tuple{PlaneId::Spitfire9, 258.0f, 427.0f},
                                        std::tuple{PlaneId::Mosquito6, 242.0f, 1147.0f},
                                        std::tuple{PlaneId::Tempest5, 277.0f, 587.0f}}) {
        const FlightParams& f = rules.planes[static_cast<std::size_t>(id)].flight;
        CHECK(f.max_level_u_s == doctest::Approx(top).epsilon(0.005));
        CHECK(f.tank_s == doctest::Approx(tank).epsilon(0.005));
    }
}

TEST_CASE(
    "Japan's lightly built planes have less health, but not in their engines (design/japan.md)") {
    struct Row {
        PlaneId plane;
        float share;
    };
    // The share of a fighter's health, by its size for the twin.
    for (const Row& row :
         {Row{PlaneId::A2N3, 1.0f}, Row{PlaneId::Ki10, 1.0f}, Row{PlaneId::A5M4, 0.95f},
          Row{PlaneId::Ki27b, 0.9f}, Row{PlaneId::A6M2, 0.85f}, Row{PlaneId::Ki43, 0.9f},
          Row{PlaneId::Ki45, 0.9f}, Row{PlaneId::Ki44, 1.0f}, Row{PlaneId::Ki61, 0.9f},
          Row{PlaneId::A6M5, 0.8f}, Row{PlaneId::Ki84, 0.9f}, Row{PlaneId::N1K2, 0.85f}}) {
        const PlaneType& t = plane_type(row.plane);
        CAPTURE(t.name);
        CHECK(t.engine_hp == doctest::Approx(40.0f));
        CHECK(t.wing_hp == doctest::Approx(40.0f * t.size * row.share));
        CHECK(t.fuselage_hp == doctest::Approx(60.0f * t.size * row.share));
        CHECK(t.tail_hp == doctest::Approx(30.0f * t.size * row.share));
    }
    // Other nations' fighters keep the owner's one health (X1).
    CHECK(plane_type(PlaneId::P51D).wing_hp == doctest::Approx(40.0f));
}
