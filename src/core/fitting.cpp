#include "core/fitting.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "core/upgrades.hpp"

namespace wof {
namespace {

// The parts' upgrade rows, in the screen's order (the approved mock-up): engine, guns, fuel,
// armour, bombs, flaps, ammunition, bomb sight, fire suppression, rear gunner.
constexpr std::array<int, kFitParts> kPartRows{1, 0, 2, 3, 4, 8, 7, 5, 6, 9};
constexpr std::array<const char*, kFitParts> kPartNames{
    "ENGINE",     "GUNS",       "FUEL",       "ARMOUR",           "BOMBS",
    "WING FLAPS", "AMMUNITION", "BOMB SIGHT", "FIRE SUPPRESSION", "REAR GUNNER"};

[[nodiscard]] int clamp_part(int part) noexcept {
    return std::clamp(part, 0, kFitParts - 1);
}

} // namespace

int part_row(int part) noexcept {
    return kPartRows[static_cast<std::size_t>(clamp_part(part))];
}

int fit_parts(PlaneId plane) noexcept {
    return takes_rear_gunner(plane) ? kFitParts : kFitParts - 1;
}

const char* part_name(int part) noexcept {
    return kPartNames[static_cast<std::size_t>(clamp_part(part))];
}

bool factory_part(PlaneId plane, int part) noexcept {
    return factory_fit(plane, upgrade_row(part_row(part)).tiers[0]);
}

int ladder_steps(PlaneId plane, int part) noexcept {
    return factory_part(plane, part) ? 1 : 1 + upgrade_row(part_row(part)).count;
}

Upgrade step_upgrade(int part, int step) noexcept {
    const UpgradeRow r = upgrade_row(part_row(part));
    return r.tiers[static_cast<std::size_t>(std::clamp(step - 1, 0, r.count - 1))];
}

std::string fit_name(PlaneId plane, int part, int step) {
    if (factory_part(plane, part)) {
        return upgrade_row_name(plane, part_row(part));
    }
    if (step >= 1) {
        return upgrade_info(plane, step_upgrade(part, step)).label;
    }
    // The plane as it left the factory: what it carried, or nothing.
    switch (step_upgrade(part, 1)) {
    case Upgrade::Engine:
    case Upgrade::Guns:
    case Upgrade::Fuel:
    case Upgrade::Bombs:
        return "AS BUILT";
    case Upgrade::Ammo:
        return "STANDARD";
    default:
        return "NONE";
    }
}

std::string fit_note(PlaneId plane, int part, int step, float ammo_step) {
    if (factory_part(plane, part)) {
        return "FITTED AT THE FACTORY.";
    }
    if (step <= 0) {
        return "THE PLANE AS IT LEFT THE FACTORY.";
    }
    const Upgrade u = step_upgrade(part, step);
    std::string tier = tier_text(u, ammo_step);
    if (!tier.empty()) {
        return tier.substr(tier.find(':') + 2); // "+50% ROUNDS.", without its "TIER 1: "
    }
    if (u == Upgrade::Sight) {
        return "SHOWS WHERE BOMBS LAND.";
    }
    if (u == Upgrade::Flaps) {
        return "STALLS SLOWER.";
    }
    if (u == Upgrade::RearGunner) {
        return "A REAR GUN MANNED TO FIRE ON ITS OWN AT ANYTHING BEHIND.";
    }
    return upgrade_info(plane, u).real ? "A REAL FIT OF THE TYPE OR A CLOSE VARIANT."
                                       : "A FIELD MOD: PILOTS REFITTED THEIR OWN PLANES.";
}

int fitted_step(PlaneId plane, UpgradeSet fitted, int part) noexcept {
    return factory_part(plane, part) ? 0 : tiers_fitted(fitted, part_row(part));
}

int owned_steps(PlaneId plane, UpgradeSet bought, int part) noexcept {
    return factory_part(plane, part) ? 1 : 1 + tiers_fitted(bought, part_row(part));
}

UpgradeSet with_step(UpgradeSet fitted, int part, int step) noexcept {
    const UpgradeRow r = upgrade_row(part_row(part));
    auto out = static_cast<unsigned>(fitted);
    for (int i = 0; i < r.count; ++i) {
        const unsigned bit = upgrade_bit(r.tiers[static_cast<std::size_t>(i)]);
        out = i < step ? (out | bit) : (out & ~bit);
    }
    return static_cast<UpgradeSet>(out);
}

FitState fit_state(PlaneId plane, const PlaneProgress& p, int points, int part, int step,
                   const Prices& prices) noexcept {
    if (fitted_step(plane, fitted_upgrades(p), part) == step) {
        return FitState::Fitted;
    }
    const int owned = owned_steps(plane, p.upgrades, part);
    if (step < owned) {
        return FitState::Owned;
    }
    if (!p.owned || step > owned) {
        return FitState::Locked; // buy the plane, or the step below, first
    }
    return points >= fit_price(part, step, prices) ? FitState::Open : FitState::TooDear;
}

int fit_price(int part, int step, const Prices& prices) noexcept {
    return step <= 0 ? 0 : upgrade_price(step_upgrade(part, step), prices);
}

bool fitting_on_back(const Fitting& f) noexcept {
    return !f.in_fits && f.part >= fit_parts(f.plane);
}

Fitting open_fitting(PlaneId plane, int line_step, UpgradeSet fitted, bool training) noexcept {
    Fitting f;
    f.plane = plane;
    f.line_step = line_step;
    f.training = training;
    f.fit = fitted_step(plane, fitted, 0);
    return f;
}

void fitting_move(Fitting& f, int by, UpgradeSet fitted) noexcept {
    f.confirm = false;
    if (f.in_fits) {
        f.fit = std::clamp(f.fit + by, 0, ladder_steps(f.plane, f.part) - 1);
        return;
    }
    const int part = std::clamp(f.part + by, 0, fit_parts(f.plane)); // the last is BACK
    if (part != f.part) {
        f.part = part;
        f.fit = fitting_on_back(f) ? 0 : fitted_step(f.plane, fitted, part);
    }
}

void fitting_side(Fitting& f, int dir) noexcept {
    f.confirm = false;
    if (!fitting_on_back(f)) {
        f.in_fits = dir > 0;
    }
}

void fitting_point(Fitting& f, bool in_fits, int index, UpgradeSet fitted) noexcept {
    if (in_fits) {
        if (index < 0 || index >= ladder_steps(f.plane, f.part)) {
            return;
        }
        if (!f.in_fits || index != f.fit) {
            f.confirm = false;
        }
        f.in_fits = true;
        f.fit = index;
        return;
    }
    if (index < 0 || index > fit_parts(f.plane)) {
        return;
    }
    if (f.in_fits || index != f.part) {
        f.confirm = false;
    }
    f.in_fits = false;
    if (index != f.part) {
        f.part = index;
        f.fit = fitting_on_back(f) ? 0 : fitted_step(f.plane, fitted, index);
    }
}

FitAction fitting_select(Fitting& f, NationProgress& n, const Prices& prices) {
    if (fitting_on_back(f)) {
        return FitAction::Back;
    }
    if (!f.in_fits) {
        fitting_side(f, 1);
        return FitAction::None;
    }
    PlaneProgress& p = n.planes[static_cast<std::size_t>(f.line_step)];
    switch (fit_state(f.plane, p, n.points, f.part, f.fit, prices)) {
    case FitState::Owned: {
        const UpgradeSet fitted = with_step(fitted_upgrades(p), f.part, f.fit);
        p.unfitted = static_cast<UpgradeSet>(p.upgrades & ~fitted);
        f.confirm = false;
        return FitAction::Changed;
    }
    case FitState::Open:
        if (!f.confirm) {
            f.confirm = true;
            return FitAction::None;
        }
        f.confirm = false;
        if (!buy_upgrade(n, f.line_step, step_upgrade(f.part, f.fit), prices)) {
            return FitAction::None;
        }
        // Bought, not yet on: another press fits it (the approved mock-up).
        p.unfitted = static_cast<UpgradeSet>(p.unfitted | upgrade_bit(step_upgrade(f.part, f.fit)));
        return FitAction::Changed;
    case FitState::Fitted:
    case FitState::TooDear:
    case FitState::Locked:
        break;
    }
    return FitAction::None;
}

FitAction fitting_select_training(Fitting& f, UpgradeSet& fitted) {
    if (fitting_on_back(f)) {
        return FitAction::Back;
    }
    if (!f.in_fits) {
        fitting_side(f, 1);
        return FitAction::None;
    }
    // A factory fit is there already; the range's one set mustn't lose another plane's row.
    if (factory_part(f.plane, f.part)) {
        return FitAction::None;
    }
    const UpgradeSet next = with_step(fitted, f.part, f.fit);
    if (next == fitted) {
        return FitAction::None;
    }
    fitted = next;
    return FitAction::Changed;
}

PlaneStats plane_stats(const PlaneRules& pr, bool armour, const PlaneScale& s,
                       const WeaponParams& w) noexcept {
    PlaneStats out;
    out.mph = mph_of(pr.flight.max_level_u_s, s);
    out.climb_fpm = s.u_per_fpm > 0.0f ? best_climb(pr.flight) / s.u_per_fpm : 0.0f;
    out.stall_mph = mph_of(pr.flight.stall_u_s * pr.flight.flap_stall_share, s);
    out.turn_s = pr.flight.turn_rate_deg_s > 0.0f
                     ? 360.0f * s.turn_factor / pr.flight.turn_rate_deg_s
                     : 0.0f;
    out.endurance_h = s.tank_s_per_hour > 0.0f ? pr.flight.tank_s / s.tank_s_per_hour : 0.0f;
    for (int g = 0; g < std::min(pr.gun_count, kMaxGuns); ++g) {
        const GunSpec& gun = pr.guns[static_cast<std::size_t>(g)];
        if (gun.mount != Mount::Fixed || gun.rpm <= 0.0f) {
            continue; // the pilot's guns
        }
        const float per_s = gun.rpm / 60.0f;
        out.fire += per_s * w.calibres[static_cast<std::size_t>(gun.calibre)].damage;
        out.fire_s = std::max(out.fire_s, static_cast<float>(gun.rounds) / per_s);
    }
    out.armour = armour;
    out.bombs = pr.bombs;
    out.bomb_lb = pr.bomb_lb;
    return out;
}

bool armoured(PlaneId plane, UpgradeSet fitted) noexcept {
    return has_upgrade(fitted, Upgrade::Armour) || factory_armour(plane);
}

} // namespace wof
