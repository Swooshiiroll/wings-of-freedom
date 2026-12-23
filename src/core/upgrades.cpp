#include "core/upgrades.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>

#include "core/fit_text.hpp"

namespace wof {
namespace {

// The armour step each fighter had before armour by zone (#315), as an old save or settings.txt
// names it (`armour = 1`): the kit it becomes, by its PILOT zone's name, and whether it sealed the
// tanks (design/armour_old_saves.md). The P-40E, F4F-4 and P-38F had factory armour, so have
// nothing to convert.
struct OldArmour {
    PlaneId plane;
    const char* kit;
    bool sealed;
};
constexpr std::array<OldArmour, 33> kOldArmour{{
    {PlaneId::P12E, "SEAT ARMOUR PLATE", false},
    {PlaneId::P26A, "SEAT ARMOUR PLATE", false},
    {PlaneId::P36A, "SEAT ARMOUR PLATE", true},
    {PlaneId::Ar65E, "SEAT ARMOUR PLATE", false},
    {PlaneId::He51B, "SEAT ARMOUR PLATE", false},
    {PlaneId::Bf109B, "SEAT ARMOUR PLATE", false},
    {PlaneId::Fury1, "SEAT ARMOUR PLATE", false},
    {PlaneId::Gauntlet2, "SEAT ARMOUR PLATE", false},
    {PlaneId::Gladiator1, "SEAT ARMOUR PLATE", false},
    {PlaneId::Hurricane1, "ARMOUR AND SCREEN", false},
    {PlaneId::Spitfire1, "SEAT AND HEAD ARMOUR", false},
    {PlaneId::Bf109E3, "HEAD AND BACK ARMOUR", false},
    {PlaneId::Bf109F4, "ARMOUR GLASS, PLATES", false},
    {PlaneId::Fw190A3, "GROUND-ATTACK ARMOUR", false},
    {PlaneId::Bf110C, "CREW ARMOUR", false},
    {PlaneId::Ju87D, "GROUND-ATTACK ARMOUR", false},
    {PlaneId::P40B, "PILOT ARMOUR PLATES", true},
    {PlaneId::Beaufighter1, "ARMOUR DOORS, SCREEN", false},
    {PlaneId::Hurricane2c, "350 LB EXTRA ARMOUR", false},
    {PlaneId::Spitfire5b, "UNDER-SEAT ARMOUR", false},
    {PlaneId::Bf109G6, "SEAT, RADIATOR ARMOUR", true},
    {PlaneId::Fw190A8, "PILOT AND COWL ARMOUR", true},
    {PlaneId::Fw190F8, "GROUND-ATTACK ARMOUR", true},
    {PlaneId::Fw190D9, "PILOT AND RING ARMOUR", true},
    {PlaneId::Typhoon1b, "SEAT ARMOUR, SCREEN", true},
    {PlaneId::Spitfire9, "PILOT ARMOUR PLATES", false},
    {PlaneId::Mosquito6, "ARMOURED SCREEN", true},
    {PlaneId::Tempest5, "HEAD AND BACK ARMOUR", true},
    {PlaneId::P47D, "PILOT ARMOUR, GLASS", true},
    {PlaneId::F6F3, "COCKPIT, OIL ARMOUR", true},
    {PlaneId::P51B, "SEAT AND HEAD ARMOUR", true},
    {PlaneId::F4U1D, "PILOT ARMOUR, GLASS", true},
    {PlaneId::P51D, "HEAD AND BACK ARMOUR", true},
}};

// The step of a named fit in a plane's zone; -1 if it has none of that name.
[[nodiscard]] int armour_step_named(PlaneId plane, FitPart zone, std::string_view name) noexcept {
    for (int s = 0; s < armour_steps(plane, zone); ++s) {
        if (const ArmourStep* a = armour_step(plane, zone, s); a != nullptr && name == a->name) {
            return s;
        }
    }
    return -1;
}

// How many zones a set covers.
[[nodiscard]] int zones_in(std::uint8_t covers) noexcept {
    int n = 0;
    for (int z = 0; z < kArmourZones; ++z) {
        n += (covers >> z) & 1;
    }
    return n;
}

// The parts with researched ladders (core/fit_data.hpp).
[[nodiscard]] bool researched(FitPart p) noexcept {
    return p == FitPart::Engine || p == FitPart::Guns || p == FitPart::Fuel ||
           p == FitPart::Bombs || p == FitPart::Flaps;
}

constexpr std::array<const char*, kFitParts> kPartKeys{
    "engine",       "guns",          "fuel",         "armour",      "bombs",
    "flaps",        "ammo",          "sight",        "suppression", "gunner",
    "armour_pilot", "armour_engine", "armour_wings", "armour_tail", "armour_fuselage",
    "tanks"};

} // namespace

bool factory_flaps(PlaneId plane) noexcept {
    return plane == PlaneId::P36A || plane == PlaneId::Bf109B || plane == PlaneId::Gladiator1 ||
           plane == PlaneId::Hurricane1 || plane == PlaneId::Spitfire1 ||
           plane == PlaneId::Bf109E3 || plane == PlaneId::Bf109F4 || plane == PlaneId::Fw190A3 ||
           plane == PlaneId::Bf110C || plane == PlaneId::Ju87D ||
           // The US fighters of 1940-42 (#246).
           plane == PlaneId::P40B || plane == PlaneId::P40E || plane == PlaneId::F4F4 ||
           plane == PlaneId::P38F || plane == PlaneId::Beaufighter1 ||
           plane == PlaneId::Hurricane2c || plane == PlaneId::Spitfire5b ||
           // The fighters of 1943-45 (#247): their approved stall figures count their flaps.
           plane == PlaneId::Bf109G6 || plane == PlaneId::Fw190A8 || plane == PlaneId::Fw190F8 ||
           plane == PlaneId::Fw190D9 || plane == PlaneId::Typhoon1b ||
           plane == PlaneId::Spitfire9 || plane == PlaneId::Mosquito6 ||
           plane == PlaneId::Tempest5 || plane == PlaneId::P47D || plane == PlaneId::F6F3 ||
           plane == PlaneId::P51B || plane == PlaneId::F4U1D || plane == PlaneId::P51D ||
           // Japan's, but its two biplanes (design/japan.md).
           plane == PlaneId::A5M4 || plane == PlaneId::Ki27b || plane == PlaneId::A6M2 ||
           plane == PlaneId::Ki43 || plane == PlaneId::Ki44 || plane == PlaneId::Ki45 ||
           plane == PlaneId::Ki61 || plane == PlaneId::A6M5 || plane == PlaneId::Ki84 ||
           plane == PlaneId::N1K2;
}

bool factory_armour(PlaneId plane) noexcept {
    for (int z = 0; z < kArmourZones; ++z) {
        if (factory_fit(plane, zone_part(z), 0)) {
            return true;
        }
    }
    return false;
}

bool factory_fit(PlaneId plane, FitPart part, int step) noexcept {
    if (!is_zone(part)) {
        return false;
    }
    const ArmourStep* a = armour_step(plane, part, step);
    return a != nullptr && a->factory;
}

bool takes_flaps(PlaneId plane) noexcept {
    return plane == PlaneId::P12E || plane == PlaneId::P26A || plane == PlaneId::Ar65E ||
           plane == PlaneId::He51B || plane == PlaneId::Fury1 || plane == PlaneId::Gauntlet2 ||
           plane == PlaneId::A2N3 || plane == PlaneId::Ki10;
}

bool takes_rear_gunner(PlaneId plane) noexcept {
    const PlaneType& t = plane_type(plane);
    if (t.role != Role::Fighter || t.secret) {
        return false;
    }
    for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
        if (t.guns[static_cast<std::size_t>(g)].mount != Mount::Fixed) {
            return true;
        }
    }
    return false;
}

int ladder_steps(PlaneId plane, FitPart part) noexcept {
    const PlaneType& t = plane_type(plane);
    if (t.secret || t.role != Role::Fighter) {
        return 1; // the secret plane takes no fits
    }
    switch (part) {
    case FitPart::Engine:
    case FitPart::Guns:
    case FitPart::Fuel:
    case FitPart::Bombs:
        return std::max(1, researched_steps(plane, part));
    case FitPart::Flaps:
        return takes_flaps(plane) ? std::max(2, researched_steps(plane, part)) : 1;
    case FitPart::Armour:
        return 1; // the ARMOUR row: its zones are the parts below
    case FitPart::ArmourPilot:
    case FitPart::ArmourEngine:
    case FitPart::ArmourWings:
    case FitPart::ArmourTail:
    case FitPart::ArmourFuselage:
    case FitPart::Tanks:
        return std::max(1, armour_steps(plane, part));
    case FitPart::Ammo:
    case FitPart::Suppression:
        return 3;
    case FitPart::Sight:
        return 2;
    case FitPart::Gunner:
        return takes_rear_gunner(plane) ? 2 : 1;
    }
    return 1;
}

std::string fit_name(PlaneId plane, FitPart part, int step) {
    if (researched(part)) {
        if (const LadderStep* f = find_step(plane, part, step)) {
            return f->name;
        }
    }
    if (is_zone(part)) {
        const ArmourStep* a = armour_step(plane, part, step);
        return a != nullptr ? a->name : "NONE";
    }
    switch (part) {
    case FitPart::Armour:
        break;
    case FitPart::Flaps:
        if (factory_flaps(plane) || step >= 1) {
            return "WING FLAPS";
        }
        break;
    case FitPart::Ammo:
        if (step >= 1) {
            return step == 1 ? "LARGER AMMO BOXES" : "EXTRA AMMO BOXES";
        }
        break;
    case FitPart::Sight:
        if (step >= 1) {
            return "BOMB SIGHT";
        }
        break;
    case FitPart::Suppression:
        if (step >= 1) {
            return step == 1 ? "FIRE SUPPRESSION" : "SECOND BOTTLE";
        }
        break;
    case FitPart::Gunner:
        if (step >= 1) {
            // The real radio operator's gun (design/planes/<id>.md, owner 2026-12-04).
            return plane == PlaneId::Ju87D ? "REAR GUNNER (MG 81Z)" : "REAR GUNNER";
        }
        break;
    case FitPart::Engine:
    case FitPart::Guns:
    case FitPart::Fuel:
    case FitPart::Bombs:
    case FitPart::ArmourPilot:
    case FitPart::ArmourEngine:
    case FitPart::ArmourWings:
    case FitPart::ArmourTail:
    case FitPart::ArmourFuselage:
    case FitPart::Tanks:
        break;
    }
    // The plane as it left the factory: the real part it carried (owner, 2026-12-06), or nothing.
    const char* name = factory_part_name(plane, part_index(part));
    return name != nullptr ? name : "NONE";
}

bool fit_real(PlaneId plane, FitPart part, int step) noexcept {
    if (researched(part)) {
        if (const LadderStep* f = find_step(plane, part, step)) {
            return f->real;
        }
    }
    if (is_zone(part)) {
        const ArmourStep* a = armour_step(plane, part, step);
        return a != nullptr && a->real;
    }
    switch (part) {
    case FitPart::Gunner:
        return true;
    default:
        return step == 0;
    }
}

bool fit_stacks(FitPart part) noexcept {
    return part == FitPart::Ammo || part == FitPart::Suppression;
}

const char* part_key(FitPart part) noexcept {
    return kPartKeys[static_cast<std::size_t>(std::clamp(part_index(part), 0, kFitParts - 1))];
}

bool parse_part(std::string_view text, FitPart& out) noexcept {
    for (int i = 0; i < kFitParts; ++i) {
        if (text == kPartKeys[static_cast<std::size_t>(i)]) {
            out = static_cast<FitPart>(i);
            return true;
        }
    }
    return false;
}

std::string outfit_text(const Outfit& l) {
    std::string out;
    for (int i = 0; i < kFitParts; ++i) {
        const int s = l.step[static_cast<std::size_t>(i)];
        if (s != 0) {
            out += (out.empty() ? "" : " ") + std::string(kPartKeys[static_cast<std::size_t>(i)]) +
                   "=" + std::to_string(s);
        }
    }
    return out;
}

bool parse_outfit(std::string_view text, PlaneId plane, Outfit& out) noexcept {
    Outfit l;
    bool ok = true;
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t end = text.find_first_of(" ,", at);
        const std::string_view word =
            text.substr(at, end == std::string_view::npos ? text.npos : end - at);
        at = end == std::string_view::npos ? text.size() : end + 1;
        if (word.empty()) {
            continue;
        }
        const std::size_t eq = word.find('=');
        FitPart p{};
        int s = 0;
        const std::string_view num = eq == std::string_view::npos ? "" : word.substr(eq + 1);
        const auto [ptr, ec] = std::from_chars(num.data(), num.data() + num.size(), s);
        if (eq == std::string_view::npos || !parse_part(word.substr(0, eq), p) ||
            ec != std::errc{} || ptr != num.data() + num.size() || s < 0) {
            ok = false;
            continue;
        }
        if (p == FitPart::Armour) {
            // An outfit from before armour by zone (#315): its armour step becomes its kit.
            if (s >= 1) {
                old_armour(plane, l);
            }
            continue;
        }
        const int step = std::min(s, ladder_steps(plane, p) - 1);
        if (is_zone(p)) {
            fit_armour(plane, l, p, step);
        } else {
            l.set(p, step);
        }
    }
    out = clamp_outfit(plane, l);
    return ok;
}

Outfit clamp_outfit(PlaneId plane, Outfit l) noexcept {
    for (int i = 0; i < kFitParts; ++i) {
        const auto p = static_cast<FitPart>(i);
        l.set(p, std::clamp(l.at(p), 0, ladder_steps(plane, p) - 1));
    }
    // A kit covering more than one zone is in all of them or none.
    for (int z = 0; z < kArmourZones; ++z) {
        const FitPart p = zone_part(z);
        const ArmourStep* a = armour_step(plane, p, l.at(p));
        if (a == nullptr || zones_in(a->covers) < 2) {
            continue;
        }
        bool whole = true;
        for (int k = 0; k < kArmourZones; ++k) {
            if (((a->covers >> k) & 1) != 0 &&
                kit_step_in(plane, p, l.at(p), zone_part(k)) != l.at(zone_part(k))) {
                whole = false;
            }
        }
        if (whole) {
            continue;
        }
        const int held = l.at(p);
        for (int k = 0; k < kArmourZones; ++k) {
            const FitPart q = zone_part(k);
            if (((a->covers >> k) & 1) != 0 && kit_step_in(plane, p, held, q) == l.at(q)) {
                l.set(q, armour_none_step(plane, q));
            }
        }
    }
    return l;
}

void fit_armour(PlaneId plane, Outfit& l, FitPart zone, int step) noexcept {
    const ArmourStep* a = is_zone(zone) ? armour_step(plane, zone, step) : nullptr;
    if (a == nullptr) {
        return;
    }
    const std::uint8_t covers = a->covers != 0 ? a->covers : zone_bit(zone);
    // A kit that held any of these zones comes off whole (owner, 2026-12-10).
    for (int z = 0; z < kArmourZones; ++z) {
        if (((covers >> z) & 1) == 0) {
            continue;
        }
        const ArmourStep* held = armour_step(plane, zone_part(z), l.at(zone_part(z)));
        if (held == nullptr || zones_in(held->covers) < 2) {
            continue;
        }
        for (int k = 0; k < kArmourZones; ++k) {
            if (((held->covers >> k) & 1) != 0) {
                l.set(zone_part(k), armour_none_step(plane, zone_part(k)));
            }
        }
    }
    if (a->covers == 0) {
        l.set(zone, step); // NONE: this zone alone
        return;
    }
    for (int z = 0; z < kArmourZones; ++z) {
        if (((a->covers >> z) & 1) != 0) {
            const int s = kit_step_in(plane, zone, step, zone_part(z));
            l.set(zone_part(z), s >= 0 ? s : 0);
        }
    }
}

std::uint8_t armour_zones(PlaneId plane, const Outfit& l) noexcept {
    std::uint8_t bits = 0;
    for (int z = 0; z < kArmourZones; ++z) {
        const FitPart p = zone_part(z);
        const ArmourStep* a = armour_step(plane, p, l.at(p));
        if (a != nullptr && a->covers != 0) {
            bits = static_cast<std::uint8_t>(bits | zone_bit(p));
        }
    }
    return bits;
}

namespace {

// The weight of an outfit's armour, each kit once (in the first zone it covers).
[[nodiscard]] float armour_lb(PlaneId plane, const Outfit& l) noexcept {
    float lb = 0.0f;
    for (int z = 0; z < kArmourZones; ++z) {
        const FitPart p = zone_part(z);
        const ArmourStep* a = armour_step(plane, p, l.at(p));
        if (a != nullptr && a->covers != 0 &&
            (a->covers & static_cast<std::uint8_t>(-a->covers)) == zone_bit(p)) {
            lb += a->weight_lb;
        }
    }
    return lb;
}

} // namespace

float armour_weight_lb(PlaneId plane, const Outfit& l) noexcept {
    return armour_lb(plane, l) - armour_lb(plane, Outfit{});
}

bool old_armour(PlaneId plane, Outfit& l) noexcept {
    for (const OldArmour& o : kOldArmour) {
        if (o.plane != plane) {
            continue;
        }
        if (const int s = armour_step_named(plane, FitPart::ArmourPilot, o.kit); s >= 0) {
            fit_armour(plane, l, FitPart::ArmourPilot, s);
        }
        if (o.sealed) {
            if (const int s = armour_step_named(plane, FitPart::Tanks, "SEALED TANKS"); s >= 0) {
                fit_armour(plane, l, FitPart::Tanks, s);
            }
        }
        return true;
    }
    return false;
}

void armour_effect(PlaneId plane, const Outfit& l, DamageParams& d,
                   const UpgradeParams& up) noexcept {
    const std::uint8_t zones = armour_zones(plane, l);
    // Rounds and bursts on an armoured zone do armour_share of their damage (core/damage.cpp).
    d.armour = static_cast<std::uint8_t>(zones & ~zone_bit(FitPart::Tanks));
    d.armour_share = up.armour_share;
    // Sealed tanks halve a leak.
    if ((zones & zone_bit(FitPart::Tanks)) != 0) {
        d.leak_tank_s /= std::max(0.1f, up.sealed_leak);
    }
}

std::vector<PlaneRules> with_factory_fits(std::vector<PlaneRules> roster, const UpgradeParams& up) {
    for (PlaneRules& r : roster) {
        armour_effect(r.id, Outfit{}, r.damage, up);
    }
    return roster;
}

PlaneType fitted_type(PlaneId plane, const Outfit& l) noexcept {
    PlaneType t = plane_type(plane);
    if (t.secret) {
        return t; // the secret plane takes no fits
    }
    float speed_share = 1.0f;
    float climb_share = 1.0f;
    if (const LadderStep* f = l.at(FitPart::Engine) > 0
                                  ? find_step(plane, FitPart::Engine, l.at(FitPart::Engine))
                                  : nullptr) {
        t.top_mph = f->mph > 0.0f ? f->mph : t.top_mph;
        t.climb_fpm = f->climb_fpm > 0.0f ? f->climb_fpm : t.climb_fpm;
        t.ceiling_ft = f->ceiling_ft > 0.0f ? f->ceiling_ft : t.ceiling_ft;
    }
    if (const LadderStep* f = l.at(FitPart::Guns) > 0
                                  ? find_step(plane, FitPart::Guns, l.at(FitPart::Guns))
                                  : nullptr) {
        const std::span<const FitGun> guns = fit_guns(*f);
        if (!guns.empty()) {
            // The fit's guns, then the gunner's as the plane has it.
            std::array<GunSpec, kMaxGuns> out{};
            int n = 0;
            for (const FitGun& g : guns) {
                if (n < kMaxGuns) {
                    out[static_cast<std::size_t>(n++)] = {g.calibre, g.rpm,        g.rounds,
                                                          g.side_u,  Mount::Fixed, g.barrels,
                                                          g.tracer,  g.type,       g.synced};
                }
            }
            for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
                const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
                if (gun.mount != Mount::Fixed && n < kMaxGuns) {
                    out[static_cast<std::size_t>(n++)] = gun;
                }
            }
            t.guns = out;
            t.gun_count = n;
        }
        speed_share *= f->speed_share;
        climb_share *= f->climb_share;
    }
    if (const LadderStep* f = l.at(FitPart::Fuel) > 0
                                  ? find_step(plane, FitPart::Fuel, l.at(FitPart::Fuel))
                                  : nullptr) {
        t.endurance_h = f->endurance_h > 0.0f ? f->endurance_h : t.endurance_h;
        speed_share *= f->speed_share;
        climb_share *= f->climb_share;
    }
    if (const LadderStep* f = l.at(FitPart::Bombs) > 0
                                  ? find_step(plane, FitPart::Bombs, l.at(FitPart::Bombs))
                                  : nullptr) {
        if (f->bombs >= 0) {
            t.bombs = f->bombs;
            t.bomb_lb = f->bomb_lb;
        }
    }
    // A measured cost (owner, 2026-12-07): a share of the speed and climb.
    t.top_mph *= speed_share;
    t.climb_fpm *= climb_share;
    return t;
}

float fitted_hp(PlaneId plane, const Outfit& l) noexcept {
    if (const LadderStep* f = find_step(plane, FitPart::Engine, l.at(FitPart::Engine))) {
        return f->hp;
    }
    return 0.0f;
}

PlaneRules fit_plane(PlaneId plane, const Outfit& outfit, const FlightParams& base,
                     const DamageParams& damage, const PlaneScale& scale, const UpgradeParams& up) {
    const Outfit l = plane_type(plane).secret ? Outfit{} : clamp_outfit(plane, outfit);
    PlaneType t = fitted_type(plane, l);
    DamageParams d = damage;
    // Armour bought, or fitted at the factory (owner, C6): it's in effect either way.
    armour_effect(plane, l, d, up);
    // Armour's weight against the factory's (owner, 2026-12-10, design/armour.md): each 1% of the
    // plane's weight costs climb and top speed, and raises the stall speed.
    if (const float gross = gross_lb(plane); gross > 0.0f) {
        const float pct = 100.0f * armour_weight_lb(plane, l) / gross;
        t.top_mph *= std::max(0.1f, 1.0f - up.weight_speed * pct / 100.0f);
        t.climb_fpm *= std::max(0.1f, 1.0f - up.weight_climb * pct / 100.0f);
        t.stall_mph *= std::max(0.1f, 1.0f + up.weight_stall * pct / 100.0f);
    }
    // Bigger ammunition boxes for every gun, whichever the guns part has: the rear gunner's too
    // (owner, C5).
    const int boxes = l.at(FitPart::Ammo);
    if (boxes > 0) {
        const float more = 1.0f + up.ammo_step * static_cast<float>(boxes);
        for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
            GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            gun.rounds = static_cast<int>(std::lround(static_cast<float>(gun.rounds) * more));
        }
    }
    // A rear gunner flies only once fitted (owner, #246): without it its gun isn't carried, so it
    // never fires and takes no hits.
    if (l.at(FitPart::Gunner) == 0) {
        int kept = 0;
        for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
            const GunSpec gun = t.guns[static_cast<std::size_t>(g)];
            if (gun.mount == Mount::Fixed) {
                t.guns[static_cast<std::size_t>(kept++)] = gun;
            }
        }
        for (int g = kept; g < kMaxGuns; ++g) {
            t.guns[static_cast<std::size_t>(g)] = GunSpec{};
        }
        t.gun_count = kept;
    }
    // Fire suppression spares the engine; the second bottle, with it, gives another use.
    d.clean_extinguish = l.at(FitPart::Suppression) >= 1;
    d.bottles = 1 + (l.at(FitPart::Suppression) >= 2 ? 1 : 0);
    PlaneRules r = derive_plane(t, base, d, scale);
    r.id = plane;
    if (l.at(FitPart::Flaps) >= 1 && takes_flaps(plane)) {
        r.flight.flap_stall_share = up.flap_stall;
    }
    return r;
}

const char* upgrade_key(Upgrade u) noexcept {
    switch (u) {
    case Upgrade::Guns:
        return "guns";
    case Upgrade::Engine:
        return "engine";
    case Upgrade::Fuel:
        return "fuel";
    case Upgrade::Armour:
        return "armour";
    case Upgrade::Bombs:
        return "bombs";
    case Upgrade::Sight:
        return "sight";
    case Upgrade::Suppression:
        return "suppression";
    case Upgrade::Bottle:
        return "bottle";
    case Upgrade::Ammo:
        return "ammo";
    case Upgrade::Ammo2:
        return "ammo2";
    case Upgrade::Flaps:
        return "flaps";
    case Upgrade::RearGunner:
        return "gunner";
    }
    return "?";
}

bool parse_upgrade(std::string_view text, Upgrade& out) noexcept {
    for (int i = 0; i < kUpgrades; ++i) {
        const auto u = static_cast<Upgrade>(i);
        if (text == upgrade_key(u)) {
            out = u;
            return true;
        }
    }
    return false;
}

} // namespace wof
