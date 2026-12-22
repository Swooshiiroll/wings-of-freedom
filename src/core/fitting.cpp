#include "core/fitting.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "core/fit_text.hpp"

namespace wof {
namespace {

constexpr std::array<const char*, kFitParts> kPartNames{
    "ENGINE",      "GUNS",       "FUEL",
    "ARMOUR",      "BOMBS",      "WING FLAPS",
    "AMMUNITION",  "BOMB SIGHT", "FIRE SUPPRESSION",
    "REAR GUNNER", "PILOT",      "ENGINE",
    "WINGS",       "TAIL",       "FUSELAGE",
    "TANKS"};

// The row of the screen's ladder the fitted step of `part` is on.
[[nodiscard]] int fitted_row(PlaneId plane, const Outfit& l, int part) noexcept {
    if (part < 0 || part >= kFitParts) {
        return 0;
    }
    const auto pt = static_cast<FitPart>(part);
    return fit_row_of(plane, pt, l.at(pt));
}

// The highlighted part's or zone's fitted row, or 0 on BACK.
[[nodiscard]] int highlighted_row(const Fitting& f, const Outfit& l) noexcept {
    return fitting_on_back(f) ? 0 : fitted_row(f.plane, l, part_index(fitting_part(f)));
}

// Into ARMOUR's zones, on PILOT; and back out onto ARMOUR.
void open_zones(Fitting& f, const Outfit& l) noexcept {
    f.in_zones = true;
    f.in_fits = false;
    f.zone = 0;
    f.fit = highlighted_row(f, l);
}
void close_zones(Fitting& f, const Outfit& l) noexcept {
    f.in_zones = false;
    f.in_fits = false;
    f.part = part_index(FitPart::Armour);
    f.fit = highlighted_row(f, l);
}

// Whether the cursor is on ARMOUR in the parts list.
[[nodiscard]] bool on_armour(const Fitting& f) noexcept {
    return !f.in_zones && !f.in_fits && f.part == part_index(FitPart::Armour);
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
    return takes_rear_gunner(plane) ? kListParts : kListParts - 1;
}

const char* part_name(FitPart part) noexcept {
    return kPartNames[static_cast<std::size_t>(std::clamp(part_index(part), 0, kFitParts - 1))];
}

bool factory_part(PlaneId plane, FitPart part) noexcept {
    if (part == FitPart::Armour) {
        return false; // it opens the zones
    }
    return ladder_steps(plane, part) <= 1;
}

std::string armour_summary(std::uint8_t zones) {
    const bool sealed = (zones & zone_bit(FitPart::Tanks)) != 0;
    int n = 0;
    for (int z = 0; z < kArmourZones; ++z) {
        n += zone_part(z) != FitPart::Tanks && ((zones >> z) & 1) != 0 ? 1 : 0;
    }
    if (n == 0) {
        return sealed ? "SEALED" : "NONE";
    }
    std::string out = std::to_string(n) + (n == 1 ? " ZONE" : " ZONES");
    return sealed ? out + ", SEALED" : out;
}

std::string fit_note(PlaneId plane, FitPart part, int step) {
    if (const LadderStep* f = find_step(plane, part, step)) {
        return f->note;
    }
    if (is_zone(part)) {
        const ArmourStep* a = armour_step(plane, part, step);
        return a != nullptr ? a->note : "";
    }
    if (const char* note = fit_text_note(plane, part_index(part), step)) {
        return note;
    }
    if (part == FitPart::Flaps && factory_flaps(plane)) {
        return factory_flaps_note();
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

WeaponParams priced_weapons(WeaponParams w, const Prices& p) noexcept {
    w.calibres[static_cast<std::size_t>(Calibre::Rifle)].damage = p.priced_rifle_damage;
    w.calibres[static_cast<std::size_t>(Calibre::Heavy)].damage = p.priced_heavy_damage;
    return w;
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
    if (is_zone(part)) {
        // Armour by zone (#315): each zone a fit covers, and sealed tanks; NONE and factory armour
        // free.
        const ArmourStep* a = armour_step(plane, part, step);
        if (a == nullptr || a->covers == 0 || a->factory) {
            return 0;
        }
        if (part == FitPart::Tanks) {
            return p.sealed_tanks;
        }
        int zones = 0;
        for (int z = 0; z < kArmourZones; ++z) {
            zones += (a->covers >> z) & 1;
        }
        return p.armour_zone * zones;
    }
    if (step <= 0) {
        return 0;
    }
    // A researched part (owner, 2026-12-07): its base price for each of its set gains, never
    // under the floor. Guns at the machine guns' priced damage (#429).
    const WeaponParams at = priced_weapons(w, p);
    const auto by_gain = [&](int base, float unit) {
        const float gain = fit_gain(plane, part, step, at);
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
    case FitPart::ArmourPilot:
    case FitPart::ArmourEngine:
    case FitPart::ArmourWings:
    case FitPart::ArmourTail:
    case FitPart::ArmourFuselage:
    case FitPart::Tanks:
        return 0; // ARMOUR opens the zones, priced above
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

LadderOrder ladder_order(PlaneId plane, FitPart part) noexcept {
    LadderOrder o;
    o.count = std::clamp(ladder_steps(plane, part), 1, kMaxSteps);
    for (int s = 0; s < o.count; ++s) {
        o.step[static_cast<std::size_t>(s)] = s;
    }
    if (is_zone(part) && armour_steps(plane, part) == o.count) {
        // An armour zone: the order of its table (NONE, the factory kit, then lightest first).
        int row = 0;
        for (const ArmourStep& a : all_armour()) {
            if (a.plane == plane && a.part == part_index(part) && row < o.count) {
                o.step[static_cast<std::size_t>(row++)] = a.step;
            }
        }
        return o;
    }
    if (find_step(plane, part, 1) == nullptr) {
        return o; // a generic part: its steps already go up
    }
    // Least to most benefit (owner, 2026-12-07), at the default calibres so the order never moves
    // with the tuning, and the machine guns at their priced damage (#429), so the owner's balance
    // tune didn't move it either; a tie goes to the higher ceiling, then the research's order.
    const WeaponParams standard = priced_weapons(WeaponParams{}, Prices{});
    std::array<float, kMaxSteps> gain{};
    std::array<float, kMaxSteps> ceiling{};
    for (int s = 1; s < o.count; ++s) {
        gain[static_cast<std::size_t>(s)] = fit_gain(plane, part, s, standard);
        ceiling[static_cast<std::size_t>(s)] = fitted_type(plane, only(part, s)).ceiling_ft;
    }
    std::stable_sort(o.step.begin() + 1, o.step.begin() + o.count, [&](int a, int b) {
        const auto i = static_cast<std::size_t>(a);
        const auto j = static_cast<std::size_t>(b);
        return gain[i] != gain[j] ? gain[i] < gain[j] : ceiling[i] < ceiling[j];
    });
    return o;
}

int fit_step_at(PlaneId plane, FitPart part, int row) noexcept {
    const LadderOrder o = ladder_order(plane, part);
    return o.step[static_cast<std::size_t>(std::clamp(row, 0, o.count - 1))];
}

int fit_row_of(PlaneId plane, FitPart part, int step) noexcept {
    const LadderOrder o = ladder_order(plane, part);
    for (int r = 0; r < o.count; ++r) {
        if (o.step[static_cast<std::size_t>(r)] == step) {
            return r;
        }
    }
    return 0;
}

int fitting_step(const Fitting& f) noexcept {
    return fit_step_at(f.plane, fitting_part(f), f.fit);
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

int fitting_rows(const Fitting& f) noexcept {
    return f.in_zones ? kArmourZones : fit_parts(f.plane);
}

int fitting_row(const Fitting& f) noexcept {
    return f.in_zones ? f.zone : f.part;
}

bool fitting_on_back(const Fitting& f) noexcept {
    return !f.in_fits && fitting_row(f) >= fitting_rows(f);
}

Fitting open_fitting(PlaneId plane, int line_step, const Outfit& fitted, bool training) noexcept {
    Fitting f;
    f.plane = plane;
    f.line_step = line_step;
    f.training = training;
    f.fit = fitted_row(plane, fitted, 0);
    return f;
}

void fitting_move(Fitting& f, int by, const Outfit& fitted) noexcept {
    f.confirm = false;
    if (f.in_fits) {
        f.fit = std::clamp(f.fit + by, 0, ladder_steps(f.plane, fitting_part(f)) - 1);
        return;
    }
    int& row = f.in_zones ? f.zone : f.part;
    const int to = std::clamp(row + by, 0, fitting_rows(f)); // the last is BACK
    if (to != row) {
        row = to;
        f.fit = highlighted_row(f, fitted);
    }
}

FitAction fitting_side(Fitting& f, int dir, const Outfit& fitted) noexcept {
    f.confirm = false;
    if (dir < 0 && !f.in_fits && f.in_zones) {
        close_zones(f, fitted); // up one level, onto ARMOUR (owner, 2026-12-10)
        return FitAction::None;
    }
    if (dir < 0 && !f.in_fits && f.left_closes) { // on the parts or BACK (#298)
        return FitAction::Back;
    }
    if (dir > 0 && on_armour(f)) {
        open_zones(f, fitted);
        return FitAction::None;
    }
    if (!fitting_on_back(f)) {
        f.in_fits = dir > 0;
    }
    return FitAction::None;
}

bool fitting_back(Fitting& f, const Outfit& fitted) noexcept {
    if (!f.in_zones) {
        return false;
    }
    f.confirm = false;
    if (f.in_fits) {
        f.in_fits = false; // a zone's fits: back to the zones
    } else {
        close_zones(f, fitted);
    }
    return true;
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
    if (index < 0 || index > fitting_rows(f)) {
        return;
    }
    int& row = f.in_zones ? f.zone : f.part;
    if (f.in_fits || index != row) {
        f.confirm = false;
    }
    f.in_fits = false;
    if (index != row) {
        row = index;
        f.fit = highlighted_row(f, fitted);
    }
}

Outfit fitting_preview(const Fitting& f, const Outfit& fitted) noexcept {
    Outfit next = fitted;
    if (fitting_on_back(f)) {
        return next;
    }
    const FitPart part = fitting_part(f);
    if (is_zone(part)) {
        fit_armour(f.plane, next, part, fitting_step(f));
    } else if (part != FitPart::Armour) {
        next.set(part, fitting_step(f));
    }
    return next;
}

FitAction fitting_select(Fitting& f, NationProgress& n, const Prices& prices,
                         const WeaponParams& w) {
    PlaneProgress& p = n.planes[static_cast<std::size_t>(f.line_step)];
    if (fitting_on_back(f)) {
        if (f.in_zones) {
            close_zones(f, p.fitted); // the zones' BACK: back to the parts (owner, 2026-12-10)
            return FitAction::None;
        }
        return FitAction::Back;
    }
    if (!f.in_fits) {
        fitting_side(f, 1, p.fitted);
        return FitAction::None;
    }
    const FitPart part = fitting_part(f);
    const int step = fitting_step(f);
    const int price = fit_price(f.plane, part, step, prices, w);
    const auto fit_it = [&] {
        if (is_zone(part)) {
            fit_armour(f.plane, p.fitted, part, step); // a kit into every zone it covers
        } else {
            p.fitted.set(part, step);
        }
    };
    switch (fit_state(n, f.line_step, part, step, price)) {
    case FitState::Owned:
        fit_it();
        f.confirm = false;
        return FitAction::Changed;
    case FitState::Open:
        if (!f.confirm) {
            f.confirm = true;
            return FitAction::None;
        }
        f.confirm = false;
        if (!buy_fit(n, f.line_step, part, step, price)) {
            return FitAction::None;
        }
        fit_it(); // bought and on at once (owner, 2026-12-20, #414)
        return FitAction::Changed;
    case FitState::Fitted:
    case FitState::TooDear:
    case FitState::Locked:
        break;
    }
    return FitAction::None;
}

FitAction fitting_select_training(Fitting& f, Outfit& fitted, const PlaneProgress* bought) {
    if (fitting_on_back(f)) {
        if (f.in_zones) {
            close_zones(f, fitted);
            return FitAction::None;
        }
        return FitAction::Back;
    }
    if (!f.in_fits) {
        fitting_side(f, 1, fitted);
        return FitAction::None;
    }
    const FitPart part = fitting_part(f);
    const int step = fitting_step(f);
    if (fitted.at(part) == step ||
        (bought != nullptr && !owns_fit(*bought, part, step) && !free_fit(f.plane, part, step))) {
        return FitAction::None; // on already, or not bought in this save (#310)
    }
    if (is_zone(part)) {
        fit_armour(f.plane, fitted, part, step);
    } else {
        fitted.set(part, step);
    }
    return FitAction::Changed;
}

PlaneStats plane_stats(const PlaneRules& pr, std::uint8_t armour, const PlaneScale& s,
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
