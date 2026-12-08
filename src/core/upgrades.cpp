#include "core/upgrades.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>

#include "core/fit_text.hpp"

namespace wof {
namespace {

// Each fighter's armour step until its researched ladder comes (design/aircraft_tree.md): its
// name, whether it was a real fit (else a field mod), and whether it sealed the tanks, so it halves
// a leak too.
struct ArmourFit {
    PlaneId plane;
    const char* name;
    bool real;
    bool sealed = false;
};
constexpr std::array<ArmourFit, 36> kArmour{{
    {PlaneId::P12E, "SEAT ARMOUR PLATE", false},
    {PlaneId::P26A, "SEAT ARMOUR PLATE", false},
    {PlaneId::P36A, "ARMOUR, SEALED TANK", true, true}, // owner, 2026-12-04
    {PlaneId::Ar65E, "SEAT ARMOUR PLATE", false},
    {PlaneId::He51B, "SEAT ARMOUR PLATE", false},
    {PlaneId::Bf109B, "SEAT ARMOUR PLATE", false},
    {PlaneId::Fury1, "SEAT ARMOUR PLATE", false},
    {PlaneId::Gauntlet2, "SEAT ARMOUR PLATE", false},
    {PlaneId::Gladiator1, "SEAT ARMOUR PLATE", false},
    {PlaneId::Hurricane1, "ARMOUR, ARMOURED SCREEN", true},
    {PlaneId::Spitfire1, "SEAT AND HEAD ARMOUR", true},
    {PlaneId::Bf109E3, "HEAD AND BACK ARMOUR", true},
    {PlaneId::Bf109F4, "ARMOUR GLASS, TANK PLATE", true},
    {PlaneId::Fw190A3, "EXTRA ARMOUR (A-3/U3)", true},
    {PlaneId::Bf110C, "CREW ARMOUR (C-4)", true},
    {PlaneId::Ju87D, "EXTRA ARMOUR (D-3)", true},
    {PlaneId::P40B, "SEALED TANKS (P-40C)", true, true}, // owner, 2026-12-04
    // From the factory (C6), with sealed tanks (owner, 2026-12-05).
    {PlaneId::P40E, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::F4F4, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::P38F, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::Beaufighter1, "SEAT ARMOUR PLATE", false},
    {PlaneId::Hurricane2c, "350 LB ARMOUR (MK IV)", true},
    {PlaneId::Spitfire5b, "UNDER-SEAT ARMOUR (VC)", true},
    // The fighters of 1943-45 (#247): none has factory armour in the game (owner, 2026-12-07), so
    // its real factory kit (its ladder's ARMOUR 0; the Fw 190A-8's ARMOUR 1) is the step to buy,
    // sealing the tanks where the kit did.
    {PlaneId::Bf109G6, "ARMOUR, SEALED TANK", true, true},
    {PlaneId::Fw190A8, "PILOT AND COWL ARMOUR", true, true},
    {PlaneId::Fw190F8, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::Fw190D9, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::Typhoon1b, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::Spitfire9, "PILOT ARMOUR PLATES", true}, // no sealed tanks
    {PlaneId::Mosquito6, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::Tempest5, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::P47D, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::F6F3, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::P51B, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::F4U1D, "ARMOUR, SEALED TANKS", true, true},
    {PlaneId::P51D, "ARMOUR, SEALED TANKS", true, true},
}};

[[nodiscard]] const ArmourFit* armour_fit(PlaneId plane) noexcept {
    for (const ArmourFit& a : kArmour) {
        if (a.plane == plane) {
            return &a;
        }
    }
    return nullptr;
}

// The parts with researched ladders (core/fit_data.hpp).
[[nodiscard]] bool researched(FitPart p) noexcept {
    return p == FitPart::Engine || p == FitPart::Guns || p == FitPart::Fuel ||
           p == FitPart::Bombs || p == FitPart::Flaps;
}

constexpr std::array<const char*, kFitParts> kPartKeys{
    "engine", "guns", "fuel", "armour", "bombs", "flaps", "ammo", "sight", "suppression", "gunner"};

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
           plane == PlaneId::P51B || plane == PlaneId::F4U1D || plane == PlaneId::P51D;
}

bool factory_armour(PlaneId plane) noexcept {
    return plane == PlaneId::P40E || plane == PlaneId::F4F4 || plane == PlaneId::P38F;
}

bool takes_flaps(PlaneId plane) noexcept {
    return plane == PlaneId::P12E || plane == PlaneId::P26A || plane == PlaneId::Ar65E ||
           plane == PlaneId::He51B || plane == PlaneId::Fury1 || plane == PlaneId::Gauntlet2;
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
        return factory_armour(plane) ? 1 : 2;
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
    switch (part) {
    case FitPart::Armour:
        if (const ArmourFit* a = armour_fit(plane);
            a != nullptr && (step >= 1 || factory_armour(plane))) {
            return a->name;
        }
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
    switch (part) {
    case FitPart::Armour: {
        const ArmourFit* a = armour_fit(plane);
        return a != nullptr && a->real;
    }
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
        l.set(p, std::min(s, ladder_steps(plane, p) - 1));
    }
    out = l;
    return ok;
}

Outfit clamp_outfit(PlaneId plane, Outfit l) noexcept {
    for (int i = 0; i < kFitParts; ++i) {
        const auto p = static_cast<FitPart>(i);
        l.set(p, std::clamp(l.at(p), 0, ladder_steps(plane, p) - 1));
    }
    return l;
}

bool armoured(PlaneId plane, const Outfit& l) noexcept {
    return l.at(FitPart::Armour) >= 1 || factory_armour(plane);
}

void armour_effect(PlaneId plane, DamageParams& d, const UpgradeParams& up) noexcept {
    // A wound takes more hitting.
    d.wound_damage /= std::max(0.1f, up.armour_pilot);
    // Sealed tanks halve a leak too (the P-36A's and P-40B's, owner 2026-12-04; the factory armour
    // of the P-40E, F4F-4 and P-38F came with them, owner 2026-12-05; the real kits of 1943-45 that
    // sealed them, #247).
    if (const ArmourFit* a = armour_fit(plane);
        (a != nullptr && a->sealed) || factory_armour(plane)) {
        d.leak_tank_s /= std::max(0.1f, up.sealed_leak);
    }
}

std::vector<PlaneRules> with_factory_fits(std::vector<PlaneRules> roster, const UpgradeParams& up) {
    for (PlaneRules& r : roster) {
        if (factory_armour(r.id)) {
            armour_effect(r.id, r.damage, up);
        }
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
                    out[static_cast<std::size_t>(n++)] = {
                        g.calibre, g.rpm, g.rounds, g.side_u, Mount::Fixed, g.barrels, g.tracer};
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
    if (armoured(plane, l)) {
        armour_effect(plane, d, up);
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
