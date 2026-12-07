#include "core/fitting.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "core/fit_text.hpp"

namespace wof {
namespace {

constexpr std::array<const char*, kFitParts> kPartNames{
    "ENGINE",     "GUNS",       "FUEL",       "ARMOUR",           "BOMBS",
    "WING FLAPS", "AMMUNITION", "BOMB SIGHT", "FIRE SUPPRESSION", "REAR GUNNER"};

[[nodiscard]] int fitted_at(const Outfit& l, int part) noexcept {
    return part >= 0 && part < kFitParts ? l.step[static_cast<std::size_t>(part)] : 0;
}

// An outfit with one part on `step`, the rest at the factory's.
[[nodiscard]] Outfit only(FitPart part, int step) noexcept {
    Outfit l;
    l.set(part, step);
    return l;
}

// A share of more: 0.1 for 10% above `was` (0 when there's nothing to compare).
[[nodiscard]] float more(float now, float was) noexcept {
    return was > 0.0f ? now / was - 1.0f : 0.0f;
}

// The nearest 100 (owner, 2026-12-07).
[[nodiscard]] int hundreds(float price) noexcept {
    return static_cast<int>(std::lround(std::min(1e9f, price) / 100.0f)) * 100;
}

} // namespace

int fit_parts(PlaneId plane) noexcept {
    return takes_rear_gunner(plane) ? kFitParts : kFitParts - 1;
}

const char* part_name(FitPart part) noexcept {
    return kPartNames[static_cast<std::size_t>(std::clamp(part_index(part), 0, kFitParts - 1))];
}

bool factory_part(PlaneId plane, FitPart part) noexcept {
    return ladder_steps(plane, part) <= 1;
}

std::string fit_note(PlaneId plane, FitPart part, int step) {
    if (const LadderStep* f = find_step(plane, part, step)) {
        return f->note;
    }
    if (const char* note = fit_text_note(plane, part_index(part), step)) {
        return note;
    }
    if (part == FitPart::Flaps && factory_flaps(plane)) {
        return factory_flaps_note();
    }
    if (part == FitPart::Armour && factory_armour(plane)) {
        return "FITTED AT THE FACTORY.";
    }
    return {}; // a part the factory left empty: its name says NONE, and no note claims more
}

float pilot_fire(const PlaneType& t, const WeaponParams& w) noexcept {
    float fire = 0.0f;
    for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
        const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
        if (gun.mount == Mount::Fixed && gun.rpm > 0.0f) {
            fire += gun.rpm / 60.0f * w.calibres[static_cast<std::size_t>(gun.calibre)].damage;
        }
    }
    return fire;
}

float fit_gain(PlaneId plane, FitPart part, int step, const WeaponParams& w) noexcept {
    if (step <= 0 || find_step(plane, part, step) == nullptr) {
        return 0.0f;
    }
    const PlaneType& was = plane_type(plane);
    // The fit alone: a measured cost on its speed or climb isn't counted against its gain.
    const PlaneType now = fitted_type(plane, only(part, step));
    switch (part) {
    case FitPart::Engine: {
        const LadderStep* f = find_step(plane, part, step);
        const float mph = f->mph > 0.0f ? f->mph : was.top_mph;
        const float fpm = f->climb_fpm > 0.0f ? f->climb_fpm : was.climb_fpm;
        return 0.5f * (more(mph, was.top_mph) + more(fpm, was.climb_fpm));
    }
    case FitPart::Guns:
        return more(pilot_fire(now, w), pilot_fire(was, w));
    case FitPart::Fuel:
        return more(now.endurance_h, was.endurance_h);
    case FitPart::Bombs:
        return static_cast<float>(now.bombs) * now.bomb_lb -
               static_cast<float>(was.bombs) * was.bomb_lb;
    default:
        return 0.0f;
    }
}

int fit_price(PlaneId plane, FitPart part, int step, const Prices& p,
              const WeaponParams& w) noexcept {
    if (step <= 0) {
        return 0;
    }
    // A researched part (owner, 2026-12-07): its base price for each of its set gains, never
    // under the floor.
    const auto by_gain = [&](int base, float unit) {
        const float gain = fit_gain(plane, part, step, w);
        const float raw = unit > 0.0f ? static_cast<float>(base) * gain / unit : 0.0f;
        return hundreds(std::max(raw, static_cast<float>(base) * p.fit_floor));
    };
    switch (part) {
    case FitPart::Engine:
        return by_gain(p.engine, p.gain_engine);
    case FitPart::Guns:
        return by_gain(p.guns, p.gain_guns);
    case FitPart::Fuel:
        return by_gain(p.fuel, p.gain_fuel);
    case FitPart::Bombs:
        return by_gain(p.bombs, p.gain_bombs_lb);
    case FitPart::Armour:
        return p.armour;
    case FitPart::Flaps:
        return p.flaps;
    case FitPart::Ammo:
        return step == 1 ? p.ammo : p.ammo2;
    case FitPart::Sight:
        return p.sight;
    case FitPart::Suppression:
        return step == 1 ? p.suppression : p.bottle;
    case FitPart::Gunner:
        return p.gunner;
    }
    return 0;
}

FitState fit_state(const NationProgress& n, int line_step, FitPart part, int step,
                   int price) noexcept {
    if (line_step < 0 || line_step >= kMaxLine) {
        return FitState::Locked;
    }
    const PlaneProgress& p = n.planes[static_cast<std::size_t>(line_step)];
    if (p.owned && p.fitted.at(part) == step) {
        return FitState::Fitted;
    }
    switch (fit_buy_state(n, line_step, part, step, price)) {
    case BuyState::Owned:
        return FitState::Owned;
    case BuyState::Open:
        return FitState::Open;
    case BuyState::TooDear:
        return FitState::TooDear;
    case BuyState::Locked:
        break;
    }
    return FitState::Locked;
}

bool fitting_on_back(const Fitting& f) noexcept {
    return !f.in_fits && f.part >= fit_parts(f.plane);
}

Fitting open_fitting(PlaneId plane, int line_step, const Outfit& fitted, bool training) noexcept {
    Fitting f;
    f.plane = plane;
    f.line_step = line_step;
    f.training = training;
    f.fit = fitted_at(fitted, 0);
    return f;
}

void fitting_move(Fitting& f, int by, const Outfit& fitted) noexcept {
    f.confirm = false;
    if (f.in_fits) {
        f.fit = std::clamp(f.fit + by, 0, ladder_steps(f.plane, fitting_part(f)) - 1);
        return;
    }
    const int part = std::clamp(f.part + by, 0, fit_parts(f.plane)); // the last is BACK
    if (part != f.part) {
        f.part = part;
        f.fit = fitting_on_back(f) ? 0 : fitted_at(fitted, part);
    }
}

void fitting_side(Fitting& f, int dir) noexcept {
    f.confirm = false;
    if (!fitting_on_back(f)) {
        f.in_fits = dir > 0;
    }
}

void fitting_point(Fitting& f, bool in_fits, int index, const Outfit& fitted) noexcept {
    if (in_fits) {
        if (index < 0 || index >= ladder_steps(f.plane, fitting_part(f))) {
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
        f.fit = fitting_on_back(f) ? 0 : fitted_at(fitted, index);
    }
}

FitAction fitting_select(Fitting& f, NationProgress& n, const Prices& prices,
                         const WeaponParams& w) {
    if (fitting_on_back(f)) {
        return FitAction::Back;
    }
    if (!f.in_fits) {
        fitting_side(f, 1);
        return FitAction::None;
    }
    const FitPart part = fitting_part(f);
    const int price = fit_price(f.plane, part, f.fit, prices, w);
    PlaneProgress& p = n.planes[static_cast<std::size_t>(f.line_step)];
    switch (fit_state(n, f.line_step, part, f.fit, price)) {
    case FitState::Owned:
        p.fitted.set(part, f.fit);
        f.confirm = false;
        return FitAction::Changed;
    case FitState::Open:
        if (!f.confirm) {
            f.confirm = true;
            return FitAction::None;
        }
        f.confirm = false;
        // Bought, not yet on: another press fits it (the approved mock-up).
        return buy_fit(n, f.line_step, part, f.fit, price) ? FitAction::Changed : FitAction::None;
    case FitState::Fitted:
    case FitState::TooDear:
    case FitState::Locked:
        break;
    }
    return FitAction::None;
}

FitAction fitting_select_training(Fitting& f, Outfit& fitted) {
    if (fitting_on_back(f)) {
        return FitAction::Back;
    }
    if (!f.in_fits) {
        fitting_side(f, 1);
        return FitAction::None;
    }
    const FitPart part = fitting_part(f);
    if (fitted.at(part) == f.fit) {
        return FitAction::None;
    }
    fitted.set(part, f.fit);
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

} // namespace wof
