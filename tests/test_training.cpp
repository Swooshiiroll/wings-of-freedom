#include "core/training.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "core/map.hpp"
#include "core/settings.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// Your plane where a flight starts, and the range round it.
World on_range(const Rules& r, const RangeSetup& s, Range& range) {
    World w;
    w.bodies.push_back(new_plane(r, range_plane(s, Nation::US),
                                 static_cast<float>(kMapWidthU) * 0.5f, kRangeStartY, 0.0f));
    range_start(range, w, r, s, Nation::US);
    return w;
}

void run(Range& range, World& w, const Rules& r, const RangeSetup& s, float seconds,
         const InputCommand& c = {}) {
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{c}, r);
        range_tick(range, w, r, s, Nation::US);
    }
}

int count(const World& w, Duty duty) {
    return static_cast<int>(std::count_if(w.pilots.begin(), w.pilots.end(),
                                          [duty](const Pilot& p) { return p.duty == duty; }));
}

void down_all(World& w) {
    for (std::size_t i = 1; i < w.bodies.size(); ++i) {
        w.bodies[i].damage.going_down = true;
    }
}

} // namespace

TEST_CASE("The range flies the chosen plane, or your hangar's first, against the other nation") {
    RangeSetup s;
    CHECK(range_plane(s, Nation::US) == PlaneId::P12E);
    CHECK(range_plane(s, Nation::Germany) == PlaneId::Ar65E);
    CHECK(range_enemy(s, Nation::US) == Nation::Germany);
    s.plane = static_cast<int>(PlaneId::Bf109B);
    CHECK(range_plane(s, Nation::US) == PlaneId::Bf109B);
    CHECK(range_enemy(s, Nation::US) == Nation::US);
    s.plane = static_cast<int>(PlaneId::B10B); // not a fighter
    CHECK(range_plane(s, Nation::US) == PlaneId::P12E);
}

TEST_CASE("Each choice shapes the range") {
    const Rules r;
    RangeSetup s;
    s.fighters = 3;
    s.fighter_plane = static_cast<int>(PlaneId::He51B);
    s.bomber_plane = static_cast<int>(PlaneId::He111B2);
    s.style = static_cast<int>(Style::HeadOn);
    s.skill = 3;
    s.bombers = 3;
    s.escorts = true;
    s.flak = 2;
    s.drones = false;
    Range range;
    const World w = on_range(r, s, range);
    CHECK(count(w, Duty::Hunt) == 3);
    CHECK(count(w, Duty::Bomb) == (kBombersInGame ? 3 : 0)); // bombers are out for now (#283)
    CHECK(count(w, Duty::Escort) == (kBombersInGame ? 1 : 0));
    const Body& me = w.bodies[0];
    for (const Pilot& p : w.pilots) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        if (p.duty != Duty::Bomb) {
            CHECK(b.type == static_cast<std::uint8_t>(PlaneId::He51B));
        } else {
            CHECK(b.type == static_cast<std::uint8_t>(PlaneId::He111B2));
        }
        if (p.duty == Duty::Hunt) {
            CHECK(p.style == Style::HeadOn);
            CHECK(b.y == doctest::Approx(me.y + kRangeSpawnAheadU).epsilon(0.01));
            CHECK(p.skill.aim_error_deg == doctest::Approx(r.ai.aim_error_best_deg));
        }
    }
    REQUIRE(w.flak.guns.size() == 4u);
    CHECK(w.flak.guns[0].kind == FlakKind::Cannon);
    CHECK(w.flak.nation == Nation::Germany);
    CHECK(w.targets.size() == 8u); // ground targets only
    CHECK_FALSE(w.waves.enabled);
    CHECK(me.unhurt);
    CHECK(me.endless);
}

TEST_CASE("A bare range has targets and nothing hostile, and your switches follow the setup") {
    const Rules r;
    RangeSetup s;
    s.damage = true;
    s.unlimited = false;
    Range range;
    World w = on_range(r, s, range);
    CHECK(w.pilots.empty());
    CHECK(w.flak.guns.empty());
    CHECK(w.targets.size() == 12u); // 4 drones, 8 ground targets
    CHECK_FALSE(w.bodies[0].unhurt);
    CHECK_FALSE(w.bodies[0].endless);
    run(range, w, r, s, 30.0f);
    CHECK(w.pilots.empty());
}

TEST_CASE("Enemies come back 5 s after the last of them is gone, with the time they took") {
    const Rules r;
    RangeSetup s;
    s.fighters = 2;
    s.shooting = false;
    Range range;
    World w = on_range(r, s, range);
    run(range, w, r, s, 12.0f);
    CHECK(w.pilots.size() == 2u);
    down_all(w);
    run(range, w, r, s, 4.9f);
    CHECK(range.stats.last_group_s == doctest::Approx(12.0f).epsilon(0.02));
    CHECK(w.pilots.size() == 2u);
    run(range, w, r, s, 0.3f);
    CHECK(w.pilots.size() == 4u);
    CHECK(range.stats.group_s > 0.0f);
}

TEST_CASE("With shooting off, enemy fighters never fire") {
    const Rules r;
    RangeSetup s;
    s.fighters = 6;
    s.shooting = false;
    Range range;
    World w = on_range(r, s, range);
    run(range, w, r, s, 60.0f);
    CHECK(range.stats.taken == 0);
}

TEST_CASE("Can't be hurt: hits count but do nothing, and nothing collides with you") {
    const Rules r;
    RangeSetup s;
    s.fighters = 6;
    s.skill = 3;
    Range range;
    World w = on_range(r, s, range);
    const Damage whole = w.bodies[0].damage;
    run(range, w, r, s, 60.0f);
    CHECK(range.stats.taken > 0);
    CHECK(w.bodies[0].damage == whole);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    w.bodies[1] = w.bodies[0];
    w.bodies[1].unhurt = false;
    collide(w, r);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(w.bodies[1].outcome == Outcome::Flying);
}

TEST_CASE("Endless supplies: guns, bombs and fuel stay full, and your rounds are counted") {
    const Rules r;
    RangeSetup s;
    Range range;
    World w = on_range(r, s, range);
    const Loadout full = w.bodies[0].loadout;
    InputCommand c;
    c.guns = true;
    c.heavy = true;
    run(range, w, r, s, 20.0f, c);
    const PlaneRules& plane = plane_of(r, w.bodies[0]);
    CHECK(w.bodies[0].loadout.guns[0].rounds >= full.guns[0].rounds - 1);
    CHECK(w.bodies[0].loadout.bombs >= plane.bombs - 1);
    CHECK(w.bodies[0].fuel > 0.99f);
    CHECK(range.stats.fired > full.guns[0].rounds); // more than one load
}

TEST_CASE("Your hits, kills and bomb misses are counted; others' aren't yours") {
    const Rules r;
    RangeSetup s;
    Range range;
    World w = on_range(r, s, range);
    const auto ground = std::find_if(w.targets.begin(), w.targets.end(),
                                     [](const Target& t) { return t.kind == TargetKind::Ground; });
    REQUIRE(ground != w.targets.end());
    const float gx = ground->x;
    const float gy = ground->y;
    w.events = {
        Event{EventKind::RoundHitTarget, 0, 0, 0.0f, 0.0f, 0.0f, 1.0f},
        Event{EventKind::RoundHitPlane, 2, 0, 0.0f, 0.0f, 0.0f, 1.0f},
        Event{EventKind::RoundHitPlane, 0, 2, 0.0f, 0.0f, 0.0f, 1.0f},  // on you
        Event{EventKind::RoundHitPlane, 3, 2, 0.0f, 0.0f, 0.0f, 1.0f},  // theirs on theirs
        Event{EventKind::BlastHitPlane, 0, -2, 0.0f, 0.0f, 0.0f, 5.0f}, // flak on you
        Event{EventKind::EnemyDown, 2, 0, 0.0f, 0.0f, 0.0f, 0.0f},
        Event{EventKind::Blast, -1, 0, gx + 30.0f, gy, 0.0f, 20.0f},
        Event{EventKind::Blast, -1, 0, gx + 4.0f, gy, 0.0f, 20.0f},
        Event{EventKind::Blast, -1, 0, gx + 12.0f, gy, 0.0f, 20.0f},
    };
    range_tick(range, w, r, s, Nation::US);
    CHECK(range.stats.hits == 2);
    CHECK(range.stats.taken == 2);
    CHECK(range.stats.downed == 1);
    CHECK(range.stats.last_miss_u == doctest::Approx(12.0f));
    CHECK(range.stats.best_miss_u == doctest::Approx(4.0f));
}

TEST_CASE("A destroyed battery comes back") {
    const Rules r;
    RangeSetup s;
    s.flak = 1;
    Range range;
    World w = on_range(r, s, range);
    REQUIRE(w.flak.guns.size() == 4u);
    for (std::size_t i = 0; i < w.flak.guns.size(); ++i) {
        hit_flak(w, i, 1000.0f, 0);
    }
    run(range, w, r, s, 5.2f);
    CHECK(std::count_if(w.flak.guns.begin(), w.flak.guns.end(),
                        [](const FlakGun& g) { return g.alive; }) == 4);
}

TEST_CASE("Applying a new setup mid-flight keeps your plane and counts, and replaces the rest") {
    const Rules r;
    RangeSetup s;
    s.fighters = 4;
    Range range;
    World w = on_range(r, s, range);
    run(range, w, r, s, 3.0f);
    range.stats.hits = 7;
    const float y = w.bodies[0].y;
    s.fighters = 0;
    s.drones = false;
    range_start(range, w, r, s, Nation::US);
    CHECK(w.bodies.size() == 1u);
    CHECK(w.pilots.empty());
    CHECK(w.targets.size() == 8u);
    CHECK(w.bodies[0].y == y);
    CHECK(range.stats.hits == 7);
}

TEST_CASE("The range's choices are saved in the settings, and bad ones reported") {
    Settings s;
    s.range.plane = static_cast<int>(PlaneId::He51B);
    s.range.fits[static_cast<std::size_t>(PlaneId::He51B)] =
        outfit_with(FitPart::Guns, 1, outfit_with(FitPart::Sight, 1));
    s.range.fits[static_cast<std::size_t>(PlaneId::P40E)] = outfit_with(FitPart::Engine, 4);
    s.range.fighters = 5;
    s.range.enemy_nation = static_cast<int>(Nation::Germany);
    s.range.fighter_plane = static_cast<int>(PlaneId::Bf109B);
    s.range.bomber_plane = static_cast<int>(PlaneId::Do23G);
    s.range.style = 1;
    s.range.skill = 2;
    s.range.shooting = false;
    s.range.bombers = 3;
    s.range.escorts = true;
    s.range.flak = 3;
    s.range.drones = false;
    s.range.ground_targets = false;
    s.range.damage = true;
    s.range.unlimited = false;
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(s), back, errors));
    CHECK(errors.empty());
    CHECK(back == s);
    CHECK(to_settings(s).find("training.fits.p40e = engine=4") != std::string::npos);
    // An old file's upgrades line is dropped quietly: the fits replaced them (#267).
    Settings old;
    errors.clear();
    CHECK(from_settings("training.upgrades = guns sight\n", old, errors));
    CHECK(errors.empty());
    CHECK(old.range == RangeSetup{});
    Settings bad;
    CHECK_FALSE(from_settings("training.fighters = 9\ntraining.flak = lots\ntraining.moon = on\n",
                              bad, errors));
    CHECK(bad.range == RangeSetup{});
    CHECK(errors.find("line 1: training.fighters: bad value 9") != std::string::npos);
    CHECK(errors.find("line 3: unknown key training.moon") != std::string::npos);
}

TEST_CASE("The range's stats count your rear gunner's rounds too (owner, 2026-12-05)") {
    Rules r;
    const int fit = r.add_fit(Fit{PlaneId::Bf110C, outfit_with(FitPart::Gunner, 1)});
    RangeSetup s;
    s.fighters = 0;
    Range range;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::Bf110C, static_cast<float>(kMapWidthU) * 0.5f,
                                 kRangeStartY, 0.0f, fit));
    range_start(range, w, r, s, Nation::Germany);
    // The gunner's gun is the last: say it has fired a burst, and the pilot's guns some too.
    const PlaneRules& plane = plane_of(r, w.bodies[0]);
    REQUIRE(plane.guns[static_cast<std::size_t>(plane.gun_count - 1)].mount == Mount::Dorsal);
    w.bodies[0].loadout.guns[static_cast<std::size_t>(plane.gun_count - 1)].fired = 7;
    w.bodies[0].loadout.guns[0].fired = 5;
    range_tick(range, w, r, s, Nation::Germany);
    CHECK(range.stats.fired == 12);
}
