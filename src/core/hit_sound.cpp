#include "core/hit_sound.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "core/damage.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

using enum HitSurface;

// A plane of one covering all over, and one whose wings, fuselage and tail differ.
constexpr Construction all_of(PlaneId plane, HitSurface s) noexcept {
    return {plane, s, s, s, s, s, 0};
}
constexpr Construction parts_of(PlaneId plane, HitSurface wings, HitSurface fuselage,
                                HitSurface tail) noexcept {
    return {plane, wings, fuselage, tail, fuselage, fuselage, 0};
}

// design/sound_guns.md, Construction by part, with its sources and what's unconfirmed.
constexpr std::array<Construction, kPlaneTypes> kConstructions{{
    all_of(PlaneId::P26A, Metal),
    all_of(PlaneId::He51B, Fabric),
    all_of(PlaneId::B10B, Metal),
    all_of(PlaneId::He111B2, Metal),
    parts_of(PlaneId::P12E, Fabric, Metal, Metal), // a metal monocoque under fabric wings
    all_of(PlaneId::Ar65E, Fabric),
    all_of(PlaneId::P36A, Metal),
    all_of(PlaneId::Bf109B, Metal),
    all_of(PlaneId::B6A, Fabric),
    all_of(PlaneId::Do23G, Metal),
    all_of(PlaneId::F22A, Metal),
    all_of(PlaneId::Fury1, Fabric),
    all_of(PlaneId::Gauntlet2, Fabric),
    all_of(PlaneId::Gladiator1, Fabric),
    // Metal wings (the game's 1940 standard, decided 11), doped linen behind the cockpit.
    parts_of(PlaneId::Hurricane1, Metal, Fabric, Fabric),
    all_of(PlaneId::Spitfire1, Metal),
    // An aluminium nose to the cockpit, a fabric-covered frame behind it.
    {PlaneId::Heyford, Fabric, Fabric, Fabric, Metal, Fabric, 0},
    all_of(PlaneId::Blenheim1, Metal),
    all_of(PlaneId::Bf109E3, Metal),
    all_of(PlaneId::Bf109F4, Metal),
    all_of(PlaneId::Fw190A3, Metal),
    all_of(PlaneId::Bf110C, Metal),
    all_of(PlaneId::Ju87D, Metal),
    all_of(PlaneId::P40B, Metal),
    all_of(PlaneId::P40E, Metal),
    all_of(PlaneId::F4F4, Metal),
    all_of(PlaneId::P38F, Metal),
    all_of(PlaneId::Beaufighter1, Metal),
    parts_of(PlaneId::Hurricane2c, Metal, Fabric, Fabric), // as the Mk I
    all_of(PlaneId::Spitfire5b, Metal),
    all_of(PlaneId::Bf109G6, Metal),
    all_of(PlaneId::Fw190A8, Metal),
    all_of(PlaneId::Fw190F8, Metal),
    all_of(PlaneId::Fw190D9, Metal),
    all_of(PlaneId::Typhoon1b, Metal),
    all_of(PlaneId::Spitfire9, Metal),
    all_of(PlaneId::Mosquito6, Wood), // balsa and plywood (decided 12)
    all_of(PlaneId::Tempest5, Metal),
    all_of(PlaneId::P47D, Metal),
    all_of(PlaneId::F6F3, Metal),
    all_of(PlaneId::P51B, Metal),
    // Its outer wings fabric aft of the spar: every third hit on them (decided 13).
    {PlaneId::F4U1D, Metal, Metal, Metal, Metal, Metal, 3},
    all_of(PlaneId::P51D, Metal),
    all_of(PlaneId::A2N3, Fabric),
    all_of(PlaneId::Ki10, Fabric),
    all_of(PlaneId::A5M4, Metal),
    all_of(PlaneId::Ki27b, Metal),
    all_of(PlaneId::A6M2, Metal),
    all_of(PlaneId::Ki43, Metal),
    all_of(PlaneId::Ki44, Metal),
    all_of(PlaneId::Ki45, Metal),
    all_of(PlaneId::Ki61, Metal),
    all_of(PlaneId::A6M5, Metal),
    all_of(PlaneId::Ki84, Metal),
    all_of(PlaneId::N1K2, Metal),
    all_of(PlaneId::XWing, Metal), // its alloy hull and S-foils
}};

} // namespace

std::span<const Construction> constructions() noexcept {
    return kConstructions;
}

const Construction* construction_of(PlaneId plane) noexcept {
    const auto it = std::find_if(kConstructions.begin(), kConstructions.end(),
                                 [plane](const Construction& c) { return c.plane == plane; });
    return it != kConstructions.end() ? &*it : nullptr;
}

HitSurface struck_surface(PlaneId plane, Part part, int wing_hits) noexcept {
    if (part == Part::Engine || part == Part::Engine2) {
        return Engine;
    }
    const Construction* c = construction_of(plane);
    if (c == nullptr) {
        return Metal;
    }
    switch (part) {
    case Part::LeftWing:
    case Part::RightWing:
        // The third, the sixth...
        return c->fabric_wing_every > 0 &&
                       std::max(0, wing_hits) % c->fabric_wing_every == c->fabric_wing_every - 1
                   ? Fabric
                   : c->wings;
    case Part::Tail:
        return c->tail;
    case Part::Cockpit:
    case Part::NoseGunner:
        return c->forward;
    case Part::DorsalGunner:
    case Part::VentralGunner:
        return c->aft;
    case Part::Fuselage:
    case Part::Engine:
    case Part::Engine2:
        break;
    }
    return c->fuselage;
}

Calibre flak_calibre(Nation nation, FlakKind kind) noexcept {
    if (kind == FlakKind::MachineGun) {
        return nation == Nation::US || nation == Nation::Japan ? Calibre::Heavy : Calibre::Rifle;
    }
    if (kind == FlakKind::Cannon) {
        return nation == Nation::US || nation == Nation::UK ? Calibre::Cannon37 : Calibre::Cannon20;
    }
    return Calibre::Cannon37;
}

GunType usual_gun(Calibre c) noexcept {
    switch (c) {
    case Calibre::Rifle:
        return GunType::Browning303;
    case Calibre::Heavy:
        return GunType::Browning50;
    case Calibre::Cannon20:
        return GunType::HispanoII;
    case Calibre::Cannon23:
        return GunType::Madsen23;
    case Calibre::Cannon30:
        return GunType::Mk108;
    case Calibre::Cannon30L:
        return GunType::Mk101;
    case Calibre::Cannon37:
        return GunType::Bk37;
    case Calibre::Cannon40:
        return GunType::VickersS;
    case Calibre::Cannon57:
        return GunType::Molins57;
    }
    return GunType::Browning303;
}

Calibre hit_calibre(const World& world, const Rules& rules, int by, int gun) noexcept {
    if (by <= -2) {
        // (in 64 bits: a host's number can be anything)
        const std::int64_t at = -2 - std::int64_t{by};
        if (at < static_cast<std::int64_t>(world.flak.guns.size())) {
            const FlakGun& f = world.flak.guns[static_cast<std::size_t>(at)];
            return flak_calibre(f.nation, f.kind);
        }
        return Calibre::Rifle;
    }
    if (by < 0 || static_cast<std::size_t>(by) >= world.bodies.size() || gun < 0) {
        return Calibre::Rifle;
    }
    const PlaneRules& plane = plane_of(rules, world.bodies[static_cast<std::size_t>(by)]);
    return gun < std::min(plane.gun_count, kMaxGuns)
               ? plane.guns[static_cast<std::size_t>(gun)].calibre
               : Calibre::Rifle;
}

std::optional<PlaneHit> plane_hit_of(const Event& e, const World& world, const Rules& rules,
                                     int wing_hits) noexcept {
    if (e.kind != EventKind::RoundHitPlane || e.gun < 0 || e.by == -1 || e.who < 0 ||
        static_cast<std::size_t>(e.who) >= world.bodies.size() || e.part < 0 || e.part >= kParts) {
        return std::nullopt;
    }
    const Body& b = world.bodies[static_cast<std::size_t>(e.who)];
    PlaneHit h;
    h.body = e.who;
    h.by = e.by;
    h.part = static_cast<Part>(e.part);
    h.calibre = hit_calibre(world, rules, e.by, e.gun);
    h.surface = struck_surface(static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1)), h.part,
                               wing_hits);
    h.armour = armour_share(h.part, plane_of(rules, b).damage) < 1.0f;
    return h;
}

} // namespace wof
