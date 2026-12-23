#include "core/hit_sound.hpp"

#include <array>
#include <cstddef>
#include <limits>
#include <optional>

#include "core/gun_listen.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

Body flying(PlaneId type) {
    Body b;
    b.type = static_cast<std::uint8_t>(type);
    b.z = 100.0f;
    return b;
}

// A round's hit by `by`'s gun slot `gun` on `part` of body `who`.
Event hit(int who, int by, Part part, int gun = 0) {
    Event e;
    e.kind = EventKind::RoundHitPlane;
    e.who = who;
    e.by = by;
    e.part = static_cast<std::int8_t>(part);
    e.gun = static_cast<std::int8_t>(gun);
    e.damage = 1.0f;
    return e;
}

constexpr std::array<Part, kParts> kAll{
    Part::Engine,  Part::LeftWing, Part::RightWing,  Part::Fuselage,     Part::Tail,
    Part::Cockpit, Part::Engine2,  Part::NoseGunner, Part::DorsalGunner, Part::VentralGunner};

} // namespace

TEST_CASE("Every plane has its construction, in the planes' order (a new one gets its row with its "
          "engine's)") {
    REQUIRE(constructions().size() == static_cast<std::size_t>(kPlaneTypes));
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        CAPTURE(i);
        CHECK(constructions()[static_cast<std::size_t>(i)].plane == plane);
        REQUIRE(construction_of(plane) != nullptr);
        for (const Part part : kAll) {
            // A part's skin is never armour, which lies behind it; its engines, always the engine.
            const HitSurface s = struck_surface(plane, part);
            CHECK(s != HitSurface::Armour);
            CHECK((s == HitSurface::Engine) == (part == Part::Engine || part == Part::Engine2));
        }
    }
    CHECK(construction_of(static_cast<PlaneId>(kPlaneTypes)) == nullptr);
    CHECK(struck_surface(static_cast<PlaneId>(200), Part::Tail) == HitSurface::Metal);
}

TEST_CASE(
    "The parts the owner settled: the Hurricanes' metal wings and linen behind, the Mosquito's "
    "wood, the Heyford's gunners by position, the F4U's every third wing hit") {
    using S = HitSurface;
    for (const PlaneId p : {PlaneId::Hurricane1, PlaneId::Hurricane2c}) {
        CHECK(struck_surface(p, Part::LeftWing) == S::Metal);
        CHECK(struck_surface(p, Part::Fuselage) == S::Fabric);
        CHECK(struck_surface(p, Part::Tail) == S::Fabric);
        CHECK(struck_surface(p, Part::Cockpit) == S::Fabric); // the pilot, in the fuselage
    }
    for (const Part part : {Part::LeftWing, Part::Fuselage, Part::Tail, Part::Cockpit}) {
        CHECK(struck_surface(PlaneId::Mosquito6, part) == S::Wood);
        CHECK(struck_surface(PlaneId::Spitfire9, part) == S::Metal);
        CHECK(struck_surface(PlaneId::Gladiator1, part) == S::Fabric);
    }
    CHECK(struck_surface(PlaneId::P12E, Part::RightWing) == S::Fabric);
    CHECK(struck_surface(PlaneId::P12E, Part::Fuselage) == S::Metal);
    CHECK(struck_surface(PlaneId::Heyford, Part::Cockpit) == S::Metal);
    CHECK(struck_surface(PlaneId::Heyford, Part::NoseGunner) == S::Metal);
    CHECK(struck_surface(PlaneId::Heyford, Part::DorsalGunner) == S::Fabric);
    CHECK(struck_surface(PlaneId::Heyford, Part::VentralGunner) == S::Fabric);
    CHECK(struck_surface(PlaneId::Heyford, Part::Fuselage) == S::Fabric);
    int fabric = 0;
    for (int k = 0; k < 30; ++k) {
        const S s =
            struck_surface(PlaneId::F4U1D, k % 2 == 0 ? Part::LeftWing : Part::RightWing, k);
        CHECK((s == S::Fabric) == (k % 3 == 2));
        fabric += s == S::Fabric ? 1 : 0;
        CHECK(struck_surface(PlaneId::F4U1D, Part::Fuselage, k) == S::Metal);
        CHECK(struck_surface(PlaneId::P51D, Part::LeftWing, k) == S::Metal);
    }
    CHECK(fabric == 10);
}

TEST_CASE("A hit's calibre is its shooter's gun's, its fit's own; a flak gun's by its kind; and "
          "whatever a host says, never past the ends") {
    Rules rules;
    World w;
    w.bodies = {flying(PlaneId::Beaufighter1), flying(PlaneId::Bf109E3)};
    // Every plane's every slot, as it stands.
    for (int i = 0; i < kPlaneTypes; ++i) {
        w.bodies[1] = flying(static_cast<PlaneId>(i));
        const PlaneType& t = plane_type(static_cast<PlaneId>(i));
        for (int g = 0; g < t.gun_count; ++g) {
            CHECK(hit_calibre(w, rules, 1, g) == t.guns[static_cast<std::size_t>(g)].calibre);
        }
        CHECK(hit_calibre(w, rules, 1, t.gun_count) == Calibre::Rifle); // no such gun
    }
    // By its fit: the Hurricane IIc's 40 mm step.
    w.bodies[1] = flying(PlaneId::Hurricane2c);
    CHECK(hit_calibre(w, rules, 1, 0) == Calibre::Cannon20);
    w.bodies[1].fit = static_cast<std::int8_t>(
        rules.add_fit({PlaneId::Hurricane2c, outfit_with(FitPart::Guns, 2)}));
    bool forty = false;
    for (int g = 0; g < kMaxGuns; ++g) {
        forty = forty || hit_calibre(w, rules, 1, g) == Calibre::Cannon40;
    }
    CHECK(forty);
    // Flak: by the gun's kind and whose it is.
    FlakGun f;
    f.kind = FlakKind::MachineGun;
    f.nation = Nation::US;
    w.flak.guns.push_back(f);
    f.kind = FlakKind::Cannon;
    f.nation = Nation::Germany;
    w.flak.guns.push_back(f);
    CHECK(hit_calibre(w, rules, -2, 0) == Calibre::Heavy);
    CHECK(hit_calibre(w, rules, -3, 0) == Calibre::Cannon20);
    CHECK(flak_calibre(Nation::Germany, FlakKind::MachineGun) == Calibre::Rifle);
    CHECK(flak_calibre(Nation::UK, FlakKind::MachineGun) == Calibre::Rifle);
    CHECK(flak_calibre(Nation::Japan, FlakKind::MachineGun) == Calibre::Heavy);
    CHECK(flak_calibre(Nation::US, FlakKind::Cannon) == Calibre::Cannon37);
    CHECK(flak_calibre(Nation::UK, FlakKind::Cannon) == Calibre::Cannon37); // it bursts
    CHECK(flak_calibre(Nation::Japan, FlakKind::Cannon) == Calibre::Cannon20);
    // Nobody there: a rifle round.
    constexpr int kLeast = std::numeric_limits<int>::min();
    constexpr int kMost = std::numeric_limits<int>::max();
    for (const int by : {-1, -4, -1000, kLeast, 2, 1000, kMost}) {
        CAPTURE(by);
        CHECK(hit_calibre(w, rules, by, 0) == Calibre::Rifle);
    }
    for (const int gun : {-1, 4, 127, kLeast, kMost}) {
        CAPTURE(gun);
        CHECK(hit_calibre(w, rules, 0, gun) == Calibre::Rifle);
    }
}

TEST_CASE("The usual gun of each calibre is one of it") {
    for (int c = 0; c < kCalibres; ++c) {
        CHECK(gun_type_calibre(usual_gun(static_cast<Calibre>(c))) == static_cast<Calibre>(c));
    }
}

TEST_CASE(
    "An event is a hit when a gun's round struck a plane there is, and pings where the game's "
    "armour covers the part") {
    Rules rules;
    World w;
    w.bodies = {flying(PlaneId::Hurricane1), flying(PlaneId::Bf109E3)};
    const std::optional<PlaneHit> h = plane_hit_of(hit(0, 1, Part::Fuselage), w, rules);
    REQUIRE(h.has_value());
    CHECK(h->body == 0);
    CHECK(h->by == 1);
    CHECK(h->part == Part::Fuselage);
    CHECK(h->calibre == Calibre::Rifle);
    CHECK(h->surface == HitSurface::Fabric);
    CHECK_FALSE(h->armour);
    // Not a gun's: a test key's damage, a blast, a hit with no part or no plane.
    CHECK_FALSE(plane_hit_of(hit(0, -1, Part::Fuselage, -1), w, rules).has_value());
    CHECK_FALSE(plane_hit_of(hit(0, 1, Part::Fuselage, -1), w, rules).has_value());
    Event e = hit(0, 1, Part::Fuselage);
    e.kind = EventKind::BlastHitPlane;
    CHECK_FALSE(plane_hit_of(e, w, rules).has_value());
    e.kind = EventKind::RoundHitTarget;
    CHECK_FALSE(plane_hit_of(e, w, rules).has_value());
    for (const int part : {-1, kParts, 127, -128}) {
        e = hit(0, 1, Part::Fuselage);
        e.part = static_cast<std::int8_t>(part);
        CHECK_FALSE(plane_hit_of(e, w, rules).has_value());
    }
    for (const int who : {-1, 2, 1'000'000, std::numeric_limits<int>::min()}) {
        CHECK_FALSE(plane_hit_of(hit(who, 1, Part::Fuselage), w, rules).has_value());
    }
    // A shooter long gone still hits.
    CHECK(plane_hit_of(hit(0, 77, Part::Tail), w, rules)->calibre == Calibre::Rifle);
    // Armour, zone by zone, as the damage is cut (decided 14).
    w.bodies[0].fit = static_cast<std::int8_t>(rules.add_fit({PlaneId::Hurricane1, Outfit{}}));
    PlaneRules& mine = rules.fitted[static_cast<std::size_t>(w.bodies[0].fit)];
    for (const Part part : kAll) {
        mine.damage.armour = 0;
        CHECK_FALSE(plane_hit_of(hit(0, 1, part), w, rules)->armour);
        mine.damage.armour =
            kArmourPilot | kArmourEngine | kArmourWings | kArmourTail | kArmourFuselage;
        CHECK(plane_hit_of(hit(0, 1, part), w, rules)->armour);
        mine.damage.armour_share = 1.0f; // armour that lets everything through is no armour
        CHECK_FALSE(plane_hit_of(hit(0, 1, part), w, rules)->armour);
        mine.damage.armour_share = 0.5f;
    }
    mine.damage.armour = kArmourPilot;
    CHECK(plane_hit_of(hit(0, 1, Part::Cockpit), w, rules)->armour);
    CHECK_FALSE(plane_hit_of(hit(0, 1, Part::LeftWing), w, rules)->armour);
}
