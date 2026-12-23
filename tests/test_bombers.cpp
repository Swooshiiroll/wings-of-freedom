#include "core/gunners.hpp"
#include "core/waves.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "core/fighter.hpp"
#include "core/map.hpp"
#include "core/tuning.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// Fighters that never fire and nothing that rams, so a circling player survives.
Rules quiet_rules() {
    Rules r;
    r.ai.fire_range_u = 0.0f;
    r.damage.collision_radius_u = 0.0f;
    r.wave.first_s = 0.0f;
    r.rederive();
    return r;
}

// A US player far to the west, circling, and a wave `n` of Germany's.
World raid_world(const Rules& r, int n) {
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P12E, 3000.0f, 8000.0f, 0.0f));
    w.waves = start_waves(r, Nation::Germany, n);
    return w;
}

// A raid of `count` bombers (and `escorts`) spawned straight in, as a wave's raid comes: from the
// north edge, on your base's line, heading for it. No waves, so it runs whether or not bombers are
// in the game (#283): the bomber code they test stays.
World direct_raid(const Rules& r, PlaneId bomber, int count, std::vector<PlaneId> escorts) {
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P12E, 3000.0f, 8000.0f, 0.0f));
    const float x = static_cast<float>(kMapWidthU) * 0.5f;
    const float y = static_cast<float>(kMapDepthU) - r.wave.edge_inset_u;
    spawn_raid(w, r, bomber, count, escorts, Skill{}, x, y, r.wave.raid_low_u, 180.0f);
    return w;
}

void run(World& w, const Rules& r, float seconds, int turn = 127) {
    InputCommand c;
    c.turn = static_cast<std::int8_t>(turn);
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{c}, r);
    }
}

std::vector<const Pilot*> with_duty(const World& w, Duty duty) {
    std::vector<const Pilot*> out;
    for (const Pilot& p : w.pilots) {
        if (p.duty == duty) {
            out.push_back(&p);
        }
    }
    return out;
}

const Body& body_of(const World& w, const Pilot& p) {
    return w.bodies[static_cast<std::size_t>(p.body)];
}

// A bomber heading north with a player beside it at (dx, dy, dz), both at cruise.
World gunnery_world(const Rules& r, float dx, float dy, float dz) {
    World w;
    Body player = new_plane(r, PlaneId::P26A, 5000.0f + dx, 5000.0f + dy, 0.0f);
    player.z = 200.0f + dz;
    player.speed_u_s = 84.0f;
    player.throttle = 0.36f; // holds that speed, so you stay where you start
    Body bomber = new_plane(r, PlaneId::He111B2, 5000.0f, 5000.0f, 0.0f);
    bomber.z = 200.0f;
    bomber.speed_u_s = 84.0f;
    w.bodies = {player, bomber};
    Pilot pilot = new_pilot(1, Style::Turn, Skill{0.0f, 0.15f}, w.rng);
    pilot.duty = Duty::Bomb;
    pilot.course_deg = 0.0f;
    pilot.height_u = 200.0f;
    pilot.cruise_u_s = 84.0f;
    w.pilots = {pilot};
    return w;
}

std::array<int, 3> fired(const World& w) {
    const auto& g = w.bodies[1].loadout.guns;
    return {g[0].fired, g[1].fired, g[2].fired};
}

// --- A fighter's rear gunner (design/flight.md, Your rear gunner) ---

// A player's fit of `type` that carries its rear gun: with the REAR GUNNER fitted.
int gunner_fit(Rules& r, PlaneId type) {
    // The REAR GUNNER fitted: without it the gun isn't carried (#246).
    return r.add_fit(Fit{type, outfit_with(FitPart::Gunner, 1)});
}

// Rules where nothing rams, so planes can be held close together.
Rules rear_rules() {
    Rules r;
    r.damage.collision_radius_u = 0.0f;
    r.rederive();
    return r;
}

// A plane at (5000, 5000, 200) heading north at 80% of its top speed: a player's (no pilot), or
// one flown by a pilot of `duty` (an enemy's, or `friendly` your escort). Returns its body.
std::size_t add_plane(World& w, const Rules& r, PlaneId type, bool piloted, bool friendly = false,
                      Skill skill = Skill{0.0f, 0.15f}, int fit = -1) {
    Body b = new_plane(r, type, 5000.0f, 5000.0f, 0.0f, fit);
    b.enemy = piloted && !friendly;
    repair(b, plane_of(r, b).damage);
    b.z = 200.0f;
    b.speed_u_s = plane_of(r, b).flight.max_level_u_s * 0.8f;
    b.throttle = 1.0f;
    const std::size_t i = w.bodies.size();
    if (piloted) {
        Pilot p = new_pilot(static_cast<int>(i), Style::Turn, skill, w.rng);
        p.duty = friendly ? Duty::Cover : Duty::Bomb; // a bomber's duty: it holds its course
        p.friendly = friendly;
        p.course_deg = 0.0f;
        p.height_u = 200.0f;
        p.cruise_u_s = b.speed_u_s;
        w.pilots.push_back(p);
    }
    w.bodies.push_back(b);
    return i;
}

// A plane held at an offset from another: right, ahead and up of it (u).
struct Placed {
    std::size_t body = 0;
    float right = 0.0f;
    float ahead = 0.0f;
    float up = 0.0f;
};

// Puts each placed plane at its offset from body `from`, flying as it does.
void place(World& w, std::size_t from, const std::vector<Placed>& placed) {
    const Body& s = w.bodies[from];
    const float h = s.heading_deg * 3.14159265f / 180.0f;
    for (const Placed& p : placed) {
        Body& o = w.bodies[p.body];
        o.x = s.x + std::sin(h) * p.ahead + std::cos(h) * p.right;
        o.y = s.y + std::cos(h) * p.ahead - std::sin(h) * p.right;
        o.z = s.z + p.up;
        o.heading_deg = s.heading_deg;
        o.pitch_deg = s.pitch_deg;
        o.speed_u_s = s.speed_u_s;
    }
}

// Flies the world for `seconds` with the placed planes held at their offsets from `from` each
// tick, so a gunnery test's geometry stays put whatever the planes do. Returns the rounds fired
// by `from`'s rear gun (its first gunner's gun).
int held_fire(World& w, const Rules& r, std::size_t from, const std::vector<Placed>& placed,
              float seconds) {
    const PlaneRules& plane = plane_of(r, w.bodies[from]);
    std::size_t gun = 0;
    while (gun + 1 < static_cast<std::size_t>(plane.gun_count) &&
           plane.guns[gun].mount == Mount::Fixed) {
        ++gun;
    }
    REQUIRE(plane.guns[gun].mount != Mount::Fixed);
    const int before = w.bodies[from].loadout.guns[gun].fired;
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        place(w, from, placed);
        step(w, std::vector<InputCommand>(w.bodies.size()), r);
    }
    return w.bodies[from].loadout.guns[gun].fired - before;
}

// The rounds your rear gunner (body 0, flying `mine`) fires at an enemy He 51 held at an offset.
int yours_at(PlaneId mine, float right, float ahead, float up, float seconds = 2.0f) {
    Rules r = rear_rules();
    World w;
    add_plane(w, r, mine, false, false, {}, gunner_fit(r, mine));
    const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
    return held_fire(w, r, 0, {{enemy, right, ahead, up}}, seconds);
}

// Where a target `deg` off the tail and `elev` above level lies, at `dist` u.
Placed off_tail(std::size_t body, float deg, float elev, float dist) {
    const float a = deg * 3.14159265f / 180.0f;
    const float e = elev * 3.14159265f / 180.0f;
    const float across = dist * std::cos(e);
    return {body, across * std::sin(a), -across * std::cos(a), dist * std::sin(e)};
}

// A plane with a dorsal gunner: a player's, or an enemy's.
struct Gunned {
    PlaneId type = PlaneId::Bf110C;
    bool enemy = false;
};
// The MG 15 (1,000 rounds a minute) in three planes, and the Ju 87D's MG 81 (3,000).
constexpr Gunned kGunned[] = {{PlaneId::Bf110C, false},
                              {PlaneId::Ju87D, false},
                              {PlaneId::Bf110C, true},
                              {PlaneId::He111B2, true}};

float dorsal_rpm(PlaneId type) {
    Rules r = rear_rules();
    const bool fighter = plane_type(type).role != Role::Bomber;
    const Body b = new_plane(r, type, 0.0f, 0.0f, 0.0f, fighter ? gunner_fit(r, type) : -1);
    for (const GunSpec& g : plane_of(r, b).guns) {
        if (g.mount == Mount::Dorsal) {
            return g.rpm;
        }
    }
    return 0.0f;
}

// The ticks (from 1) at which its dorsal gunner fires over `ticks` at a plane held behind it, with
// one of its own side held in the way for `held` ticks after the first `from`.
std::vector<int> dorsal_shots(const Gunned& plane, int ticks, int from = 0, int held = 0) {
    Rules r = rear_rules();
    World w;
    const bool fighter = plane_type(plane.type).role != Role::Bomber;
    add_plane(w, r, plane.type, plane.enemy, false, Skill{0.0f, 0.15f},
              fighter ? gunner_fit(r, plane.type) : -1);
    const std::size_t target = add_plane(w, r, PlaneId::P36A, !plane.enemy);
    const std::size_t mate = add_plane(w, r, PlaneId::P36A, plane.enemy);
    const auto rounds = [&w, &r] {
        int n = 0;
        for (std::size_t g = 0; g < static_cast<std::size_t>(kGunSlots); ++g) {
            const bool dorsal = plane_of(r, w.bodies[0]).guns[g].mount == Mount::Dorsal;
            n += dorsal ? w.bodies[0].loadout.guns[g].fired : 0;
        }
        return n;
    };
    std::vector<int> at;
    for (int i = 1; i <= ticks; ++i) {
        const bool in_way = i > from && i <= from + held;
        place(w, 0,
              {{target, 0.0f, -130.0f, 20.0f}, {mate, in_way ? 0.0f : 3000.0f, -60.0f, 10.0f}});
        repair(w.bodies[target], plane_of(r, w.bodies[target]).damage); // it stays up
        const int before = rounds();
        step(w, std::vector<InputCommand>(w.bodies.size()), r);
        at.insert(at.end(), static_cast<std::size_t>(rounds() - before), i);
    }
    return at;
}

} // namespace

TEST_CASE("Raids come every third wave: a pair, then three, then five, escorted from the second") {
    CHECK(raid_size(1, 3) == 0);
    CHECK(raid_size(3, 3) == 2);
    CHECK(raid_size(6, 3) == 3);
    CHECK(raid_size(9, 3) == 5);
    CHECK(raid_size(15, 3) == 5);
    CHECK(raid_escorts(3, 3) == 0);
    CHECK(raid_escorts(6, 3) == 1);
    CHECK(raid_escorts(9, 3) == 2);
    CHECK(raid_size(6, 0) == 0);
}

// Raids come only while bombers are in the game (#283): skipped until then.
TEST_CASE("The first raid is the early bombers, in from the north and heading for your base" *
          doctest::skip(!kBombersInGame)) {
    const Rules r = quiet_rules();
    World w = raid_world(r, 3);
    run(w, r, kTickSeconds);
    const auto bombers = with_duty(w, Duty::Bomb);
    REQUIRE(bombers.size() == 2u);
    CHECK(with_duty(w, Duty::Escort).empty());
    for (const Pilot* p : bombers) {
        const Body& b = body_of(w, *p);
        CHECK(b.type == static_cast<std::uint8_t>(PlaneId::Do23G));
        CHECK(b.y > static_cast<float>(kMapDepthU) - r.wave.edge_inset_u - 100.0f);
        CHECK(b.z >= 160.0f);
        CHECK(b.z <= 240.0f); // the Do 23's 12,000 ft
        // On course for the middle of the south edge.
        const float to_base =
            std::atan2(static_cast<float>(kMapWidthU) * 0.5f - b.x, -b.y) * 57.2958f;
        CHECK(std::abs(std::remainder(p->course_deg - to_base, 360.0f)) < 3.0f);
    }
    CHECK(w.waves.raids == 1);
}

TEST_CASE("From wave 9 the later bombers come, with escorts of the wave's fighter types" *
          doctest::skip(!kBombersInGame)) {
    const Rules r = quiet_rules();
    World w = raid_world(r, 9);
    run(w, r, kTickSeconds);
    const auto bombers = with_duty(w, Duty::Bomb);
    const auto escorts = with_duty(w, Duty::Escort);
    REQUIRE(bombers.size() == 5u);
    REQUIRE(escorts.size() == 2u);
    for (const Pilot* p : bombers) {
        CHECK(body_of(w, *p).type == static_cast<std::uint8_t>(PlaneId::He111B2));
    }
    for (const Pilot* p : escorts) {
        const auto type = static_cast<PlaneId>(body_of(w, *p).type);
        CHECK((type == PlaneId::He51B || type == PlaneId::Bf109B));
        // The formation goes no faster than its escorts can.
        CHECK(p->cruise_u_s <= plane_of(r, body_of(w, *p)).flight.max_level_u_s * 0.9f + 0.1f);
    }
    // Neither counts toward the six wave fighters.
    CHECK(enemies_alive(w) == static_cast<int>(with_duty(w, Duty::Hunt).size()));
}

TEST_CASE("Bombers hold their course to your base, and each one through is counted") {
    const Rules r = quiet_rules();
    World w = direct_raid(r, PlaneId::Do23G, 2, {});
    int reached = 0;
    InputCommand circle;
    circle.turn = 127;
    for (int i = 0; i < 480 * kTicksPerSecond && w.waves.through < 2; ++i) {
        step(w, std::vector<InputCommand>{circle}, r);
        for (const Event& e : w.events) {
            reached += e.kind == EventKind::BomberThrough ? 1 : 0;
        }
    }
    CHECK(w.waves.through == 2);
    CHECK(reached == 2);
    for (const Pilot* p : with_duty(w, Duty::Bomb)) {
        const Body& b = body_of(w, *p);
        CHECK(b.outcome == Outcome::ReturnedHome);
        CHECK(std::abs(b.x - static_cast<float>(kMapWidthU) * 0.5f) < 400.0f);
    }
}

TEST_CASE("Escorts stay by their bombers until you come near, and go back when you leave") {
    const Rules r = quiet_rules();
    World w = direct_raid(r, PlaneId::Do23G, 3, {PlaneId::He51B});
    run(w, r, 20.0f);
    const auto escorts = with_duty(w, Duty::Escort);
    REQUIRE(escorts.size() == 1u);
    const std::size_t escort = static_cast<std::size_t>(escorts[0]->body);
    const auto formation = [&w] {
        float x = 0.0f;
        float y = 0.0f;
        int n = 0;
        for (const Pilot* p : with_duty(w, Duty::Bomb)) {
            x += body_of(w, *p).x;
            y += body_of(w, *p).y;
            ++n;
        }
        return std::pair{x / static_cast<float>(n), y / static_cast<float>(n)};
    };
    auto [fx, fy] = formation();
    CHECK(std::hypot(w.bodies[escort].x - fx, w.bodies[escort].y - fy) < 400.0f);
    CHECK_FALSE(escorts[0]->engaged);
    w.bodies[0].x = fx + 300.0f; // close by the bombers
    w.bodies[0].y = fy;
    run(w, r, 0.5f);
    CHECK(with_duty(w, Duty::Escort)[0]->engaged);
    std::tie(fx, fy) = formation();
    w.bodies[0].x = fx + 2000.0f; // away again
    run(w, r, 0.5f);
    CHECK_FALSE(with_duty(w, Duty::Escort)[0]->engaged);
}

TEST_CASE("Each gunner has its arc: nose ahead, dorsal behind and above, ventral behind below") {
    const GunnerParams p;
    // Heading north; targets at 100 u.
    CHECK(in_gunner_arc(0, 0.0f, 0.0f, 100.0f, 0.0f, p));
    CHECK_FALSE(in_gunner_arc(1, 0.0f, 0.0f, 100.0f, 0.0f, p));
    CHECK(in_gunner_arc(1, 0.0f, 0.0f, -100.0f, 20.0f, p));
    CHECK_FALSE(in_gunner_arc(2, 0.0f, 0.0f, -100.0f, 20.0f, p));
    CHECK(in_gunner_arc(2, 0.0f, 0.0f, -100.0f, -20.0f, p));
    CHECK_FALSE(in_gunner_arc(1, 0.0f, 0.0f, -100.0f, -20.0f, p));
    CHECK(in_gunner_arc(1, 0.0f, 100.0f, 0.0f, 20.0f, p));        // abeam: within the dorsal's 120
    CHECK_FALSE(in_gunner_arc(2, 0.0f, 100.0f, 0.0f, -20.0f, p)); // not the ventral's 60
    CHECK_FALSE(in_gunner_arc(0, 0.0f, 0.0f, 200.0f, 0.0f, p));   // out of range
}

TEST_CASE("Gunners fire at you in their arcs, in short bursts, until knocked out") {
    // The machine guns at their damage before #429: at 3.5 the dorsal gunner knocks your hands-off
    // P-26A down through the ventral's and the nose's arcs within the 6 s, and this is about arcs.
    Rules r;
    r.weapon.calibres[static_cast<std::size_t>(Calibre::Rifle)].damage = 1.0f;
    r.weapon.calibres[static_cast<std::size_t>(Calibre::Heavy)].damage = 2.5f;
    {
        World w = gunnery_world(r, 0.0f, -80.0f, 30.0f); // behind and above
        run(w, r, 6.0f, 0);
        const auto f = fired(w);
        CHECK(f[0] == 0);
        CHECK(f[2] == 0);
        CHECK(f[1] > 30);
        CHECK(f[1] < 70); // about half of 100: bursts
    }
    {
        World w = gunnery_world(r, 0.0f, 80.0f, 0.0f); // ahead
        run(w, r, 1.0f, 0);
        CHECK(fired(w)[0] > 0);
        CHECK(fired(w)[1] == 0);
    }
    {
        World w = gunnery_world(r, 0.0f, -80.0f, 30.0f);
        w.bodies[1].damage.gunner[1] = 15.0f; // three wounds
        run(w, r, 2.0f, 0);
        CHECK(fired(w)[1] == 0);
    }
}

TEST_CASE("A gunner takes three wounds, and its share of hits goes back once it's out") {
    const Rules r;
    Body b = new_plane(r, PlaneId::He111B2, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(r, b).damage;
    REQUIRE(d.gunners == 3);
    Rng rng(3);
    std::array<int, kParts> behind{};
    for (int i = 0; i < 20000; ++i) {
        ++behind[static_cast<std::size_t>(
            strike_part(b, {Zone::Body, false}, HitFrom::Behind, d, rng))];
    }
    const auto share = [&behind](Part p) {
        return static_cast<float>(behind[static_cast<std::size_t>(p)]) / 200.0f;
    };
    CHECK(share(Part::DorsalGunner) == doctest::Approx(8.0f).epsilon(0.1));
    CHECK(share(Part::VentralGunner) == doctest::Approx(8.0f).epsilon(0.1));
    CHECK(share(Part::Fuselage) == doctest::Approx(49.0f).epsilon(0.05));
    for (int i = 0; i < 3; ++i) {
        CHECK_FALSE(gunner_out(b, 1, d));
        apply_hit(b, Part::DorsalGunner, 5.0f, d);
    }
    CHECK(gunner_out(b, 1, d));
    CHECK(part_stage(b, Part::DorsalGunner, d) == Stage::Destroyed);
    for (int i = 0; i < 2000; ++i) {
        CHECK(strike_part(b, {Zone::Body, false}, HitFrom::Behind, d, rng) != Part::DorsalGunner);
    }
}

TEST_CASE("Hits go only to the gunners a bomber carries") {
    const Rules r;
    Body b = new_plane(r, PlaneId::He111B2, 0.0f, 0.0f, 0.0f);
    DamageParams d = plane_of(r, b).damage;
    CHECK(d.gunner_at == 0b111);
    d.gunners = 1;
    d.gunner_at = 0b010; // a dorsal gunner only, as on the Blenheim I
    Rng rng(5);
    std::array<int, kParts> hits{};
    for (int i = 0; i < 4000; ++i) {
        for (const HitFrom from : {HitFrom::Ahead, HitFrom::Behind}) {
            ++hits[static_cast<std::size_t>(strike_part(b, {Zone::Body, false}, from, d, rng))];
        }
    }
    CHECK(hits[static_cast<std::size_t>(Part::NoseGunner)] == 0);
    CHECK(hits[static_cast<std::size_t>(Part::VentralGunner)] == 0);
    CHECK(hits[static_cast<std::size_t>(Part::DorsalGunner)] > 0);
}

TEST_CASE("A bomber is a bigger mark: rounds hit it where they'd miss a fighter") {
    const Rules r;
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He111B2}) {
        World w;
        w.bodies.push_back(new_plane(r, PlaneId::P12E, 100.0f, 100.0f, 0.0f));
        Body target = new_plane(r, id, 100.0f + 12.0f, 200.0f, 0.0f);
        target.z = w.bodies[0].z;
        target.speed_u_s = 0.0f;
        w.bodies.push_back(target);
        Round round;
        round.x = 100.0f;
        round.y = 195.0f;
        round.z = target.z;
        round.vy = 600.0f;
        round.life_s = 1.0f;
        round.owner = 0;
        w.rounds.push_back(round);
        move_projectiles(w, r);
        const bool hit = std::any_of(w.events.begin(), w.events.end(), [](const Event& e) {
            return e.kind == EventKind::RoundHitPlane;
        });
        CHECK(hit == (id == PlaneId::He111B2));
    }
}

TEST_CASE("Raids, gunners and escorts are in the tuning file") {
    Tuning t;
    std::string errors;
    CHECK(from_tuning("wave.raid_every = 4\ngunner.range_u = 200\nai.escort_break_u = 700\n"
                      "damage.nose_gunner_pct = 12\n",
                      t, errors));
    CHECK(t.rules.wave.raid_every == 4);
    CHECK(t.rules.gunner.range_u == doctest::Approx(200.0f));
    CHECK(t.rules.ai.escort_break_u == doctest::Approx(700.0f));
    CHECK(t.rules.damage.nose_gunner_pct == 12);
}

TEST_CASE("A fighter's rear gunner has its plane's real arc: the Ju 87D's and the Bf 110C's") {
    const GunnerParams p;
    const PlaneType& ju = plane_type(PlaneId::Ju87D);
    const PlaneType& bf = plane_type(PlaneId::Bf110C);
    const auto in = [&p](const PlaneType& t, float deg, float elev, float dist) {
        const Placed at = off_tail(0, deg, elev, dist);
        return in_gunner_arc(1, t, 0.0f, at.right, at.ahead, at.up, p);
    };
    // The Ju 87D: 45 degrees either side of the tail, up to 60 above level and 15 below.
    CHECK(in(ju, 0.0f, 0.0f, 100.0f));
    CHECK(in(ju, 40.0f, 0.0f, 100.0f));
    CHECK(in(ju, -40.0f, 0.0f, 100.0f));
    CHECK_FALSE(in(ju, 50.0f, 0.0f, 100.0f));
    CHECK_FALSE(in(ju, -50.0f, 0.0f, 100.0f));
    CHECK(in(ju, 0.0f, 55.0f, 100.0f));
    CHECK_FALSE(in(ju, 0.0f, 65.0f, 100.0f));
    CHECK(in(ju, 0.0f, -10.0f, 100.0f));
    CHECK_FALSE(in(ju, 0.0f, -20.0f, 100.0f));
    CHECK_FALSE(in(ju, 0.0f, 0.0f, 170.0f)); // beyond the gunners' 160 u
    // The Bf 110C: 60 degrees either side, level or above (within level_u counts as level).
    CHECK(in(bf, 55.0f, 10.0f, 100.0f));
    CHECK_FALSE(in(bf, 65.0f, 10.0f, 100.0f));
    CHECK(in(bf, 0.0f, 80.0f, 100.0f));
    CHECK_FALSE(in(bf, 0.0f, -10.0f, 100.0f));
    CHECK(in_gunner_arc(1, bf, 0.0f, 0.0f, -100.0f, -4.0f, p)); // a touch low is still level
    CHECK_FALSE(in(bf, 90.0f, 10.0f, 100.0f)); // abeam: a bomber's dorsal gunner's 120, not its
    CHECK(in_gunner_arc(1, 0.0f, 100.0f, 0.0f, 17.0f, p));
}

TEST_CASE("Bombers keep their gunners' arcs") {
    const GunnerParams p;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& t = plane_type(i);
        if (t.role != Role::Bomber) {
            continue;
        }
        CAPTURE(i);
        CHECK(t.gunner_arc_deg == 0.0f);
        for (int g = 0; g < kGunners; ++g) {
            for (float deg = -180.0f; deg < 180.0f; deg += 15.0f) {
                for (const float elev : {-60.0f, -20.0f, -2.0f, 0.0f, 2.0f, 20.0f, 60.0f}) {
                    const Placed at = off_tail(0, deg, elev, 120.0f);
                    CHECK(in_gunner_arc(g, t, 30.0f, at.right, at.ahead, at.up, p) ==
                          in_gunner_arc(g, 30.0f, at.right, at.ahead, at.up, p));
                }
            }
        }
    }
}

TEST_CASE("Your rear gunner fires on its own at an enemy in its arc, in bursts, never outside it") {
    const auto at = [](PlaneId mine, float deg, float elev, float seconds = 2.0f) {
        const Placed o = off_tail(1, deg, elev, 90.0f);
        return yours_at(mine, o.right, o.ahead, o.up, seconds);
    };
    // The Bf 110C's MG 15, 1,000 rounds a minute: in 6 s about half of 100, in bursts.
    const int bursts = at(PlaneId::Bf110C, 0.0f, 15.0f, 6.0f);
    CHECK(bursts > 30);
    CHECK(bursts < 70);
    CHECK(at(PlaneId::Bf110C, 50.0f, 15.0f) > 0);
    CHECK(at(PlaneId::Bf110C, 70.0f, 15.0f) == 0); // past its 60
    CHECK(at(PlaneId::Bf110C, 0.0f, -15.0f) == 0); // below level
    CHECK(at(PlaneId::Bf110C, 180.0f, 0.0f) == 0); // ahead
    CHECK(at(PlaneId::Ju87D, 0.0f, -10.0f) > 0);   // the Ju 87D's 15 below
    CHECK(at(PlaneId::Ju87D, 0.0f, -25.0f) == 0);  // but not 25
    CHECK(at(PlaneId::Ju87D, 0.0f, 50.0f) > 0);    // its 60 above
    CHECK(at(PlaneId::Ju87D, 0.0f, 70.0f) == 0);   // but not 70
    CHECK(at(PlaneId::Ju87D, -40.0f, 0.0f) > 0);   // its 45 either side
    CHECK(at(PlaneId::Ju87D, -50.0f, 0.0f) == 0);  // but not 50
    // Fighters without a rear gunner have no crew to fire.
    Rules r = rear_rules();
    World w;
    add_plane(w, r, PlaneId::Bf109E3, false);
    const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
    for (int i = 0; i < 60; ++i) {
        place(w, 0, {off_tail(enemy, 0.0f, 10.0f, 90.0f)});
        step(w, std::vector<InputCommand>(w.bodies.size()), r);
    }
    CHECK(w.rounds.empty());
    CHECK(w.crews.empty());
}

TEST_CASE("Your rear gunner never fires at your side, and holds fire for another player") {
    Rules r = rear_rules();
    const int fit = gunner_fit(r, PlaneId::Bf110C);
    {
        // Your escort behind you, in the arc.
        World w;
        add_plane(w, r, PlaneId::Bf110C, false, false, {}, fit);
        const std::size_t escort = add_plane(w, r, PlaneId::P36A, true, true);
        CHECK(held_fire(w, r, 0, {off_tail(escort, 0.0f, 15.0f, 80.0f)}, 2.0f) == 0);
    }
    {
        // Another player behind you (co-op).
        World w;
        add_plane(w, r, PlaneId::Bf110C, false, false, {}, fit);
        const std::size_t other = add_plane(w, r, PlaneId::P36A, false);
        CHECK(held_fire(w, r, 0, {off_tail(other, 0.0f, 15.0f, 80.0f)}, 2.0f) == 0);
    }
    {
        // An enemy behind, and another player between: it holds fire rather than hit them.
        World w;
        add_plane(w, r, PlaneId::Bf110C, false, false, {}, fit);
        const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
        const std::size_t other = add_plane(w, r, PlaneId::P36A, false);
        CHECK(held_fire(w, r, 0, {{enemy, 0.0f, -130.0f, 20.0f}, {other, 0.0f, -60.0f, 10.0f}},
                        2.0f) == 0);
    }
    {
        // Your escort between: your rounds pass through it, so it fires.
        World w;
        add_plane(w, r, PlaneId::Bf110C, false, false, {}, fit);
        const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
        const std::size_t escort = add_plane(w, r, PlaneId::P36A, true, true);
        CHECK(held_fire(w, r, 0, {{enemy, 0.0f, -130.0f, 20.0f}, {escort, 0.0f, -60.0f, 10.0f}},
                        2.0f) > 0);
    }
}

TEST_CASE("A gunner that never holds its fire keeps its gun's real rate, burst after burst") {
    const GunnerParams p;
    const auto ticks_in = [](float s) {
        return static_cast<int>(std::lround(s * kTicksPerSecond));
    };
    const int burst = ticks_in(p.burst_s);
    const int cycle = burst + ticks_in(p.pause_s);
    for (const Gunned& plane : kGunned) {
        CAPTURE(static_cast<int>(plane.type));
        CAPTURE(plane.enemy);
        const float gap = 60.0f / dorsal_rpm(plane.type) * static_cast<float>(kTicksPerSecond);
        // Five bursts, each from its first shot: a new one starts after half a pause without any.
        std::vector<std::vector<int>> bursts;
        int last = -cycle;
        for (const int t : dorsal_shots(plane, 5 * cycle - 10)) {
            if (t - last > (cycle - burst) / 2) {
                bursts.emplace_back();
            }
            bursts.back().push_back(t);
            last = t;
        }
        REQUIRE(bursts.size() == 5);
        for (std::size_t n = 0; n < bursts.size(); ++n) {
            CAPTURE(n);
            const std::vector<int>& shots = bursts[n];
            CHECK(std::abs(shots.front() - static_cast<int>(n) * cycle) <= 1);
            CHECK(shots.back() - shots.front() < burst);
            CHECK(std::abs(static_cast<float>(shots.size()) - static_cast<float>(burst) / gap) <=
                  1.0f);
            float worst = 0.0f; // how far a shot is from its time, in ticks
            for (std::size_t k = 0; k < shots.size(); ++k) {
                worst = std::max(worst, std::abs(static_cast<float>(shots[k] - shots.front()) -
                                                 static_cast<float>(k) * gap));
            }
            CHECK(worst <= 1.5f);
        }
    }
}

TEST_CASE("A gunner held by its own side saves no rounds up (#451)") {
    const int burst = static_cast<int>(std::lround(GunnerParams{}.burst_s * kTicksPerSecond));
    for (const Gunned& plane : kGunned) {
        CAPTURE(static_cast<int>(plane.type));
        CAPTURE(plane.enemy);
        const float a_tick = dorsal_rpm(plane.type) / 60.0f / static_cast<float>(kTicksPerSecond);
        const std::vector<int> never = dorsal_shots(plane, burst);
        // A shot a few into the burst with a reload after it (the MG 81 mostly fires every tick).
        std::size_t shot = 2;
        while (shot + 1 < never.size() && never[shot + 1] - never[shot] < 2) {
            ++shot;
        }
        REQUIRE(shot + 1 < never.size());
        // Held from the burst's start, and from the middle of that reload till after it.
        for (const int from : {0, never[shot]}) {
            for (const int held : {6, 12, 18}) {
                CAPTURE(from);
                CAPTURE(held);
                const int cleared = from + held;
                const int left = burst - cleared; // of the burst, once the way clears
                std::vector<int> after;
                int while_held = 0;
                for (const int t : dorsal_shots(plane, burst + 10, from, held)) {
                    while_held += t > from && t <= cleared ? 1 : 0;
                    if (t > cleared) {
                        after.push_back(t - cleared);
                    }
                }
                CHECK(while_held == 0);
                // The shot it had ready, at once, then its real rate: as a burst just starting.
                REQUIRE_FALSE(after.empty());
                CHECK(after.front() == 1);
                CHECK(static_cast<float>(after.size()) <= static_cast<float>(left) * a_tick + 1.0f);
                const bool as_if_never_held = after.size() <= never.size() &&
                                              std::equal(after.begin(), after.end(), never.begin());
                CHECK(as_if_never_held);
                const auto due =
                    std::count_if(never.begin(), never.end(), [left](int t) { return t < left; });
                CHECK(static_cast<std::ptrdiff_t>(after.size()) >= due); // and no fewer
            }
        }
    }
}

TEST_CASE("Your rear gunner aims at a fixed middling skill, whatever the wave") {
    const AiParams a;
    const Skill s = gunner_skill(a);
    CHECK(s.aim_error_deg == doctest::Approx(5.0f)); // halfway from 8 to 2 degrees
    CHECK(s.reaction_s == doctest::Approx(0.325f));  // and from 0.5 to 0.15 s
    AiParams b;
    b.aim_error_first_deg = 10.0f;
    b.aim_error_best_deg = 4.0f;
    b.reaction_first_s = 0.9f;
    b.reaction_best_s = 0.3f;
    CHECK(gunner_skill(b).aim_error_deg == doctest::Approx(7.0f));
    CHECK(gunner_skill(b).reaction_s == doctest::Approx(0.6f));

    // In flight: at wave 1 and at wave 20 alike, its aim is off by up to 5 degrees, and it looks
    // again every 0.325 s.
    std::vector<GunnerState> seen[2];
    for (int k = 0; k < 2; ++k) {
        Rules r = rear_rules();
        World w;
        w.waves.current = k == 0 ? 1 : 20;
        add_plane(w, r, PlaneId::Bf110C, false, false, {}, gunner_fit(r, PlaneId::Bf110C));
        const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
        w.bodies[enemy].unhurt = true; // it stays to be aimed at
        float worst = 0.0f;
        float longest = 0.0f;
        for (int i = 0; i < 20 * kTicksPerSecond; ++i) {
            place(w, 0, {off_tail(enemy, 0.0f, 15.0f, 90.0f)});
            step(w, std::vector<InputCommand>(w.bodies.size()), r);
            REQUIRE(w.crews.size() == 1u);
            const GunnerState& g = w.crews[0].gunners[1];
            worst = std::max(worst, std::abs(g.off_deg));
            longest = std::max(longest, g.look_s);
            seen[k].push_back(g);
        }
        CHECK(w.crews[0].body == 0);
        CHECK(worst <= 5.0f + 1e-4f);
        CHECK(worst > 3.0f); // not the best pilots' 2 degrees
        CHECK(longest == doctest::Approx(0.325f));
    }
    CHECK(seen[0] == seen[1]);
}

TEST_CASE("Your rear gunner's kills are yours, with their points") {
    Rules r = rear_rules();
    World w;
    add_plane(w, r, PlaneId::Bf110C, false, false, {}, gunner_fit(r, PlaneId::Bf110C));
    const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
    // One that any hit sends down.
    Damage& d = w.bodies[enemy].damage;
    d.engine = d.left_wing = d.right_wing = d.fuselage = d.tail = 0.1f;
    d.pilot = 14.9f;
    RunScore score;
    bool down = false;
    for (int i = 0; i < 6 * kTicksPerSecond && !down; ++i) {
        place(w, 0, {off_tail(enemy, 0.0f, 15.0f, 90.0f)});
        step(w, std::vector<InputCommand>(w.bodies.size()), r);
        CHECK(std::all_of(w.rounds.begin(), w.rounds.end(),
                          [](const Round& round) { return round.owner == 0; }));
        score_tick(score, w, r.score, kTickSeconds);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::EnemyDown) {
                down = true;
                CHECK(e.who == static_cast<int>(enemy));
                CHECK(e.by == 0); // yours
            }
        }
    }
    REQUIRE(down);
    CHECK(w.waves.kills == 1);
    CHECK(score.fighters == 1);
    CHECK(score.points == r.score.fighter_points);
}

TEST_CASE("Your rear gunner can be wounded and knocked out, and then stops firing") {
    Rules r = rear_rules();
    const int fit = gunner_fit(r, PlaneId::Bf110C);
    // Its share of hits from behind, out of the fuselage's, as a bomber's dorsal gunner's.
    Body b = new_plane(r, PlaneId::Bf110C, 0.0f, 0.0f, 0.0f, fit);
    const DamageParams& d = plane_of(r, b).damage;
    REQUIRE(d.gunners == 1);
    REQUIRE(d.gunner_at == 0b010);
    Rng rng(7);
    int hits = 0;
    for (int i = 0; i < 20000; ++i) {
        hits += strike_part(b, {Zone::Body, false}, HitFrom::Behind, d, rng) == Part::DorsalGunner
                    ? 1
                    : 0;
    }
    CHECK(static_cast<float>(hits) / 200.0f == doctest::Approx(8.0f).epsilon(0.1));
    for (int i = 0; i < 3; ++i) {
        CHECK_FALSE(gunner_out(b, 1, d));
        apply_hit(b, Part::DorsalGunner, 5.0f, d);
    }
    CHECK(gunner_out(b, 1, d));
    CHECK(part_stage(b, Part::DorsalGunner, d) == Stage::Destroyed);

    // In the air: two wounds and it still fires; the third and it's silent.
    for (const float taken : {10.0f, 15.0f}) {
        World w;
        add_plane(w, r, PlaneId::Bf110C, false, false, {}, fit);
        w.bodies[0].damage.gunner[1] = taken;
        const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
        const int f = held_fire(w, r, 0, {off_tail(enemy, 0.0f, 15.0f, 90.0f)}, 2.0f);
        CHECK((f > 0) == (taken < 15.0f));
    }
}

TEST_CASE(
    "Enemy Bf 110C, Ju 87D and Ki-45 rear gunners fire at you, aiming as well as their pilot") {
    for (const PlaneId type : {PlaneId::Bf110C, PlaneId::Ju87D, PlaneId::Ki45}) {
        for (const float error : {3.0f, 30.0f}) {
            CAPTURE(static_cast<int>(type));
            CAPTURE(error);
            const Rules r = rear_rules();
            World w;
            add_plane(w, r, PlaneId::P36A, false); // you
            const std::size_t enemy = add_plane(w, r, type, true, false, Skill{error, 0.2f});
            w.pilots[0].duty = Duty::Hunt; // a wave's fighter, after you
            w.bodies[0].unhurt = true;
            float worst = 0.0f;
            float longest = 0.0f;
            int shots = 0;
            for (int i = 0; i < 10; ++i) {
                shots += held_fire(w, r, enemy, {off_tail(0, 0.0f, 15.0f, 90.0f)}, 1.0f);
                const GunnerState& g = w.pilots[0].gunners[1];
                worst = std::max(worst, std::abs(g.off_deg));
                longest = std::max(longest, g.look_s);
            }
            CHECK(shots > 0);
            CHECK(worst <= error + 1e-4f);
            CHECK(longest <= 0.2f + 1e-4f);
            if (error > 10.0f) {
                CHECK(worst > 5.0f); // its pilot's aim, not your gunner's fixed one
            }
            CHECK(w.crews.empty()); // nothing kept for you: a P-36A has no gunner
        }
    }
}

TEST_CASE("An escort's Bf 110C gunner fires at the enemy, never at you") {
    const Rules r = rear_rules();
    {
        World w;
        add_plane(w, r, PlaneId::P36A, false); // you
        const std::size_t escort = add_plane(w, r, PlaneId::Bf110C, true, true);
        CHECK(held_fire(w, r, escort, {off_tail(0, 0.0f, 15.0f, 90.0f)}, 3.0f) == 0);
    }
    {
        World w;
        add_plane(w, r, PlaneId::P36A, false);
        w.bodies[0].x = 9000.0f; // you, far away
        const std::size_t escort = add_plane(w, r, PlaneId::Bf110C, true, true);
        const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
        CHECK(held_fire(w, r, escort, {off_tail(enemy, 0.0f, 15.0f, 90.0f)}, 3.0f) > 0);
    }
}

TEST_CASE("A pilot holding fire (training) holds its rear gunner's too") {
    const Rules r = rear_rules();
    for (const bool hold : {false, true}) {
        World w;
        add_plane(w, r, PlaneId::P36A, false);
        const std::size_t enemy = add_plane(w, r, PlaneId::Bf110C, true);
        w.pilots[0].hold_fire = hold;
        CHECK((held_fire(w, r, enemy, {off_tail(0, 0.0f, 15.0f, 90.0f)}, 2.0f) > 0) == !hold);
    }
}

namespace {

// A straight line flown at a steady speed, from (x, y, z) at time 0 moving (vx, vy, vz) u/s.
struct Line {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
};

// Puts body `b` on its line at time t, facing and flying along it (its climb at the height share).
void on_line(Body& b, const Rules& r, const Line& l, float t) {
    b.x = l.x + l.vx * t;
    b.y = l.y + l.vy * t;
    b.z = l.z + l.vz * t;
    const float across = std::hypot(l.vx, l.vy);
    const float climb = l.vz / plane_of(r, b).flight.height_share;
    const float heading = std::atan2(l.vx, l.vy) * 180.0f / 3.14159265f;
    b.heading_deg = heading < 0.0f ? heading + 360.0f : heading;
    b.pitch_deg = std::atan2(climb, across) * 180.0f / 3.14159265f;
    b.speed_u_s = std::hypot(across, climb);
    b.stalled = false;
    b.sinking = false;
    b.climb_u_s = 0.0f;
}

// Body `shooter` flying `from`, its gunners firing for `seconds` at body `target` flying `to`:
// the share of their rounds that hit. Then the gunners are put out of action, and the rounds still
// on their way are flown in.
float share_hit(World& w, const Rules& r, std::size_t shooter, std::size_t target, const Line& from,
                const Line& to, float seconds) {
    const auto fired_by = [&w, shooter] {
        int n = 0;
        for (const GunState& g : w.bodies[shooter].loadout.guns) {
            n += g.fired;
        }
        return n;
    };
    const int before = fired_by();
    int hits = 0;
    int fired = 0;
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks + kTicksPerSecond; ++i) {
        if (i == ticks) {
            fired = fired_by() - before;
            w.bodies[shooter].damage.gunner = {15.0f, 15.0f, 15.0f}; // out: no more rounds
        }
        const float t = static_cast<float>(i) * kTickSeconds;
        on_line(w.bodies[shooter], r, from, t);
        on_line(w.bodies[target], r, to, t);
        step(w, std::vector<InputCommand>(w.bodies.size()), r);
        for (const Event& e : w.events) {
            hits += e.kind == EventKind::RoundHitPlane && e.by == static_cast<int>(shooter) &&
                            e.who == static_cast<int>(target)
                        ? 1
                        : 0;
        }
    }
    REQUIRE(fired > 0);
    return static_cast<float>(hits) / static_cast<float>(fired);
}

// Rules for judging the gunners' lead: the Strict height rule for every round, and no aim error
// at the middling skill.
Rules strict_rules() {
    Rules r = rear_rules();
    r.height_rule = HeightRule::Strict; // (the enemy's is the world's game rule: Tight)
    r.ai.aim_error_first_deg = 0.0f;
    r.ai.aim_error_best_deg = 0.0f;
    return r;
}

} // namespace

TEST_CASE("A bomber's gunners lead a steady target well enough to hit under the Strict rule") {
    const Rules r = strict_rules();
    // An He 111B-2 at its 229 mph cruise, and you closing on it.
    const Line bomber{5000.0f, 5000.0f, 200.0f, 0.0f, 147.0f, 0.0f};
    struct Case {
        Line target;
        float seconds;
    };
    const std::array<Case, 5> cases{{
        {{5000.0f, 4900.0f, 235.0f, 0.0f, 160.0f, 0.0f}, 3.0f},   // behind and above
        {{5000.0f, 4900.0f, 165.0f, 0.0f, 160.0f, 0.0f}, 3.0f},   // behind and below
        {{4890.0f, 4910.0f, 220.0f, 130.0f, 147.0f, 0.0f}, 1.6f}, // crossing behind
        {{5000.0f, 4890.0f, 150.0f, 0.0f, 160.0f, 15.0f}, 3.0f},  // climbing behind
        {{5000.0f, 4890.0f, 250.0f, 0.0f, 160.0f, -15.0f}, 3.0f}, // diving behind
    }};
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const Case& c = cases[i];
        CAPTURE(i);
        World w;
        w.match.rules.enemy_aim = EnemyAim::Tight; // the Strict band for the gunners
        add_plane(w, r, PlaneId::P36A, false);     // you
        w.bodies[0].unhurt = true;
        const std::size_t he = add_plane(w, r, PlaneId::He111B2, true, false,
                                         Skill{0.0f, gunner_skill(r.ai).reaction_s});
        const float share = share_hit(w, r, he, 0, bomber, c.target, c.seconds);
        CHECK(share > 0.8f);
    }
}

TEST_CASE("Your rear gunner leads a steady target well enough to hit under the Strict rule") {
    Rules r = strict_rules();
    struct Case {
        PlaneId mine;
        Line me;
        Line target;
        float seconds;
    };
    const Line bf{5000.0f, 5000.0f, 200.0f, 0.0f, 170.0f, 0.0f};
    const Line ju{5000.0f, 5000.0f, 200.0f, 0.0f, 131.0f, 0.0f};
    const std::array<Case, 5> cases{{
        // Behind and above, crossing behind, climbing behind (the Bf 110C: level or above).
        {PlaneId::Bf110C, bf, {5000.0f, 4880.0f, 230.0f, 0.0f, 185.0f, 0.0f}, 3.0f},
        {PlaneId::Bf110C, bf, {4920.0f, 4900.0f, 215.0f, 110.0f, 170.0f, 0.0f}, 1.4f},
        {PlaneId::Bf110C, bf, {5000.0f, 4880.0f, 205.0f, 0.0f, 180.0f, 12.0f}, 3.0f},
        // Behind and below, diving behind (the Ju 87D: down to 15 degrees).
        {PlaneId::Ju87D, ju, {5000.0f, 4900.0f, 180.0f, 0.0f, 145.0f, 0.0f}, 3.0f},
        {PlaneId::Ju87D, ju, {5000.0f, 4900.0f, 245.0f, 0.0f, 145.0f, -15.0f}, 3.0f},
    }};
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const Case& c = cases[i];
        CAPTURE(i);
        World w;
        w.match.rules.enemy_aim = EnemyAim::Tight;
        add_plane(w, r, c.mine, false, false, {}, gunner_fit(r, c.mine));
        const std::size_t enemy = add_plane(w, r, PlaneId::He51B, true);
        w.bodies[enemy].unhurt = true;
        CHECK(gunner_skill(r.ai).reaction_s == doctest::Approx(0.325f)); // the middling skill
        const float share = share_hit(w, r, 0, enemy, c.me, c.target, c.seconds);
        CHECK(share > 0.8f);
    }
}

// Bombers out for now (#283, owner 2026-12-07): no raids; raid waves bring extra fighters.

TEST_CASE("While bombers are out, a raid wave brings extra fighters instead, under the limit") {
    if (kBombersInGame) {
        return; // the raids are back: their own tests cover them
    }
    // As many more fighters as the raid would have had bombers: 2, 3, then 5.
    CHECK(wave_fighters(1, 3) == wave_size(1));
    CHECK(wave_fighters(3, 3) == wave_size(3) + 2);
    CHECK(wave_fighters(6, 3) == wave_size(6) + 3);
    CHECK(wave_fighters(9, 3) == wave_size(9) + 5);
    CHECK(wave_fighters(12, 3) == wave_size(12) + 5);
    CHECK(wave_fighters(9, 0) == wave_size(9)); // raids off altogether
    const Rules r = quiet_rules();
    for (const int n : {3, 6, 9}) {
        CAPTURE(n);
        World w = raid_world(r, n);
        run(w, r, kTickSeconds);
        CHECK(with_duty(w, Duty::Bomb).empty()); // no bomber anywhere
        CHECK(with_duty(w, Duty::Escort).empty());
        for (std::size_t i = 1; i < w.bodies.size(); ++i) {
            CHECK(plane_type(w.bodies[i].type).role == Role::Fighter);
        }
        // Every one of them is a wave fighter, at most max_alive up at once.
        const int up = static_cast<int>(w.bodies.size()) - 1;
        CHECK(up == std::min(wave_fighters(n, r.wave.raid_every), r.wave.max_alive));
        CHECK(up + w.waves.waiting == wave_fighters(n, r.wave.raid_every));
        // The wave says how many fighters it brings, all of them, and no raid comes.
        int arrived = 0;
        for (const Event& e : w.events) {
            CHECK(e.kind != EventKind::RaidArrived);
            if (e.kind == EventKind::WaveArrived) {
                ++arrived;
                CHECK(e.who == n);
                CHECK(e.damage ==
                      doctest::Approx(static_cast<float>(wave_fighters(n, r.wave.raid_every))));
            }
        }
        CHECK(arrived == 1);
    }
    // Their models stay, for the developer tools and their return (#248).
    for (const Nation n : kRosterNations) {
        for (const PlaneId id : bomber_line(n)) {
            CHECK_FALSE(plane_model(plane_type(id).model).empty());
        }
    }
}
