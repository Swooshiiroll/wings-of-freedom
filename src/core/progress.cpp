#include "core/progress.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/text.hpp"

namespace wof {
namespace {

[[nodiscard]] const char* nation_key(Nation n) noexcept {
    return n == Nation::Germany ? "de" : n == Nation::UK ? "uk" : n == Nation::Japan ? "jp" : "us";
}

[[nodiscard]] bool valid_step(const NationProgress& n, int step) noexcept {
    return step >= 0 && step < static_cast<int>(fighter_line(n.nation).size());
}

// A paint look as progress.txt names it (#290).
[[nodiscard]] const char* look_key(Look look) noexcept {
    return look == Look::Ace ? "ace" : look == Look::Tour ? "tour" : "plain";
}

bool parse_look(std::string_view value, Look& out) noexcept {
    for (const Look look : {Look::Plain, Look::Ace, Look::Tour}) {
        if (value == look_key(look)) {
            out = look;
            return true;
        }
    }
    return false;
}

// "ace tour": the looks unlocked past Plain; false if a word isn't one (the rest count).
bool parse_looks(std::string_view value, std::uint8_t& out) noexcept {
    bool ok = true;
    std::size_t at = 0;
    while (at < value.size()) {
        const std::size_t space = value.find(' ', at);
        const std::string_view word =
            value.substr(at, space == std::string_view::npos ? std::string_view::npos : space - at);
        at = space == std::string_view::npos ? value.size() : space + 1;
        if (word.empty()) {
            continue;
        }
        Look look = Look::Plain;
        if (parse_look(word, look) && look != Look::Plain) {
            out = static_cast<std::uint8_t>(out | (1u << static_cast<unsigned>(look)));
        } else {
            ok = false;
        }
    }
    return ok;
}

// " 1 3": the steps of a part owned past the factory's, each after a space.
[[nodiscard]] std::string owned_list(const PlaneProgress& p, FitPart part) {
    std::string out;
    for (int s = 1; s < kMaxSteps; ++s) {
        if (owns_fit(p, part, s)) {
            out += " " + std::to_string(s);
        }
    }
    return out;
}

// Reads a part's owned steps; false if one isn't a step of the plane's ladder (the rest count).
bool parse_owned_list(std::string_view value, PlaneId plane, FitPart part, PlaneProgress& p) {
    bool ok = true;
    std::uint16_t set = 0;
    std::string_view rest = value;
    while (!(rest = trim(rest)).empty()) {
        const auto space = rest.find(' ');
        int s = 0;
        if (parse_int(rest.substr(0, space), s) && s >= 1 && s < ladder_steps(plane, part)) {
            set = static_cast<std::uint16_t>(set | (1u << static_cast<unsigned>(s)));
        } else {
            ok = false;
        }
        rest = space == std::string_view::npos ? std::string_view{} : rest.substr(space);
    }
    p.fits[static_cast<std::size_t>(part_index(part))] = set;
    return ok;
}

// What a format-1 list of upgrades cost; false if one isn't an upgrade (the rest still count).
bool upgrade_list_price(std::string_view value, const Prices& prices, int& paid) {
    bool ok = true;
    paid = 0;
    std::string_view rest = value;
    while (!(rest = trim(rest)).empty()) {
        const auto space = rest.find(' ');
        Upgrade u{};
        if (parse_upgrade(rest.substr(0, space), u)) {
            paid += upgrade_price(u, prices);
        } else {
            ok = false;
        }
        rest = space == std::string_view::npos ? std::string_view{} : rest.substr(space);
    }
    return ok;
}
} // namespace

int plane_price(int step, const Prices& p) noexcept {
    if (step <= 2) {
        return step <= 0 ? 0 : step == 1 ? p.step2 : p.step3;
    }
    // Capped well inside an int, whatever the tuning.
    const float price = std::min(1e9f, static_cast<float>(p.step3) *
                                           std::pow(p.step_growth, static_cast<float>(step - 2)));
    return static_cast<int>(std::lround(price / 500.0f)) * 500;
}

int upgrade_price(Upgrade u, const Prices& p) noexcept {
    switch (u) {
    case Upgrade::Guns:
        return p.guns;
    case Upgrade::Engine:
        return p.engine;
    case Upgrade::Fuel:
        return p.fuel;
    case Upgrade::Armour:
        return kOldArmourPrice;
    case Upgrade::Bombs:
        return p.bombs;
    case Upgrade::Suppression:
        return p.suppression;
    case Upgrade::Bottle:
        return p.bottle;
    case Upgrade::Ammo:
        return p.ammo;
    case Upgrade::Ammo2:
        return p.ammo2;
    case Upgrade::Sight:
        return p.sight;
    case Upgrade::Flaps:
        return p.flaps;
    case Upgrade::RearGunner:
        return p.gunner;
    }
    return 0;
}

BuyState plane_state(const NationProgress& n, int step, const Prices& p) noexcept {
    if (!valid_step(n, step)) {
        return BuyState::Locked;
    }
    if (n.planes[static_cast<std::size_t>(step)].owned) {
        return BuyState::Owned;
    }
    return n.points >= plane_price(step, p) ? BuyState::Open : BuyState::TooDear;
}

bool buy_plane(NationProgress& n, int step, const Prices& p) noexcept {
    if (plane_state(n, step, p) != BuyState::Open) {
        return false;
    }
    n.points -= plane_price(step, p);
    n.planes[static_cast<std::size_t>(step)].owned = true;
    return true;
}

bool owns_look(const PlaneProgress& p, Look look) noexcept {
    return look == Look::Plain || (p.looks & (1u << static_cast<unsigned>(look))) != 0u;
}

bool owns_fit(const PlaneProgress& p, FitPart part, int step) noexcept {
    if (step == 0) {
        return true;
    }
    if (step < 0 || step >= kMaxSteps) {
        return false;
    }
    return (p.fits[static_cast<std::size_t>(part_index(part))] &
            (1u << static_cast<unsigned>(step))) != 0;
}

bool free_fit(PlaneId plane, FitPart part, int step) noexcept {
    if (!is_zone(part)) {
        return false;
    }
    return step == armour_none_step(plane, part) || factory_fit(plane, part, step);
}

BuyState fit_buy_state(const NationProgress& n, int step, FitPart part, int fit,
                       int price) noexcept {
    if (!valid_step(n, step) || !n.planes[static_cast<std::size_t>(step)].owned) {
        return BuyState::Locked;
    }
    const PlaneProgress& p = n.planes[static_cast<std::size_t>(step)];
    const PlaneId plane = fighter_line(n.nation)[static_cast<std::size_t>(step)];
    if (fit < 0 || fit >= ladder_steps(plane, part)) {
        return BuyState::Locked;
    }
    if (owns_fit(p, part, fit) || free_fit(plane, part, fit)) {
        return BuyState::Owned;
    }
    if (fit_stacks(part) && !owns_fit(p, part, fit - 1)) {
        return BuyState::Locked; // it goes on top of the step below
    }
    return n.points >= price ? BuyState::Open : BuyState::TooDear;
}

bool buy_fit(NationProgress& n, int step, FitPart part, int fit, int price) noexcept {
    if (fit_buy_state(n, step, part, fit, price) != BuyState::Open) {
        return false;
    }
    n.points -= price;
    PlaneProgress& p = n.planes[static_cast<std::size_t>(step)];
    const auto own = [&p](FitPart pt, int s) {
        std::uint16_t& owned = p.fits[static_cast<std::size_t>(part_index(pt))];
        owned = static_cast<std::uint16_t>(owned | (1u << static_cast<unsigned>(s)));
    };
    if (is_zone(part)) {
        // An armour kit is owned in every zone it covers (#315).
        const PlaneId plane = fighter_line(n.nation)[static_cast<std::size_t>(step)];
        for (int z = 0; z < kArmourZones; ++z) {
            if (const int s = kit_step_in(plane, part, fit, zone_part(z)); s > 0) {
                own(zone_part(z), s);
            }
        }
    } else {
        own(part, fit);
    }
    return true;
}

std::string to_progress(const Progress& g) {
    std::string out =
        "# Wings of Freedom progress: points, planes, their fits and their paint, per "
        "nation.\nformat = 4\n";
    for (const Nation nation : kRosterNations) {
        const NationProgress& n = g.nations[static_cast<std::size_t>(nation_slot(nation))];
        const FighterLine line = fighter_line(nation);
        if (line.empty()) {
            continue; // not yet playable: nothing to keep
        }
        const std::string who = nation_key(nation);
        out += who + ".points = " + std::to_string(n.points) + "\n";
        out += who + ".flying = ";
        out.append(plane_type(line[static_cast<std::size_t>(n.flying)]).id).append("\n");
        for (std::size_t step = 0; step < line.size(); ++step) {
            const PlaneProgress& p = n.planes[step];
            const std::string id(plane_type(line[step]).id);
            out += id + ".owned = " + (p.owned ? "1" : "0") + "\n";
            // The fits bought, a part at a time; then the ones on (#267).
            for (int part = 0; part < kFitParts; ++part) {
                const std::string steps = owned_list(p, static_cast<FitPart>(part));
                if (!steps.empty()) {
                    out += id + "." + part_key(static_cast<FitPart>(part)) + " =" + steps + "\n";
                }
            }
            const std::string fitted = outfit_text(p.fitted);
            if (!fitted.empty()) {
                out += id + ".fitted = " + fitted + "\n";
            }
            // Its paint (#290): the looks unlocked, the one it wears, and the bests.
            std::string looks;
            for (const Look look : {Look::Ace, Look::Tour}) {
                if (owns_look(p, look)) {
                    looks.append(" ").append(look_key(look));
                }
            }
            if (!looks.empty()) {
                out += id + ".looks =" + looks + "\n";
            }
            if (p.look != Look::Plain) {
                out += id + ".look = " + std::string(look_key(p.look)) + "\n";
            }
            if (p.best_kills > 0) {
                out += id + ".best_kills = " + std::to_string(p.best_kills) + "\n";
            }
            if (p.best_wave > 0) {
                out += id + ".best_wave = " + std::to_string(p.best_wave) + "\n";
            }
        }
    }
    return out;
}

bool from_progress(std::string_view text, Progress& g, std::string& errors, const Prices& prices) {
    const std::size_t errors_before = errors.size();
    std::array<int, kRosterNations.size()> refund{};
    // The planes with an armour step from before armour by zone (#315), converted once read.
    std::array<std::array<bool, kMaxLine>, kRosterNations.size()> old_armour_step{};
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "expected key = value");
            continue;
        }
        const std::string_view key = lines.key();
        const std::string_view value = lines.value();
        if (key == "format") {
            continue; // format 2 to 4's line; a file without one is format 1, upgrades refunded
        }
        const auto dot = key.find('.');
        const std::string_view who = key.substr(0, dot);
        const std::string_view what =
            dot == std::string_view::npos ? std::string_view{} : key.substr(dot + 1);
        bool known = false;
        for (const Nation nation : kRosterNations) {
            const auto slot = static_cast<std::size_t>(nation_slot(nation));
            NationProgress& n = g.nations[slot];
            const FighterLine line = fighter_line(nation);
            if (who == nation_key(nation) && what == "points") {
                int v = 0;
                known = parse_int(value, v) && v >= 0;
                n.points = known ? v : n.points;
            }
            for (std::size_t step = 0; step < line.size(); ++step) {
                const std::string_view id = plane_type(line[step]).id;
                if (who == nation_key(nation) && what == "flying" && value == id) {
                    n.flying = static_cast<int>(step);
                    known = true;
                }
                if (who != id) {
                    continue;
                }
                PlaneProgress& p = n.planes[step];
                FitPart part{};
                if (what == "owned") {
                    known = value == "0" || value == "1";
                    if (known) {
                        p.owned = step == 0 || value == "1";
                    }
                } else if (what == "upgrades") {
                    // Format 1's upgrades: refunded at their price (owner, 2026-12-07), every
                    // part back to its factory fit.
                    int paid = 0;
                    known = upgrade_list_price(value, prices, paid);
                    refund[slot] += paid;
                    p.fits = {};
                    p.fitted = {};
                } else if (what == "unfitted") {
                    known = true; // format 1's, refunded with its upgrades
                } else if (what == "fitted") {
                    known = parse_outfit(value, line[step], p.fitted);
                } else if (what == "looks") {
                    known = parse_looks(value, p.looks);
                } else if (what == "look") {
                    Look look = Look::Plain;
                    known = parse_look(value, look);
                    p.look = known ? look : p.look;
                } else if (what == "best_kills" || what == "best_wave") {
                    int v = 0;
                    known = parse_int(value, v) && v >= 0;
                    if (known) {
                        (what == "best_kills" ? p.best_kills : p.best_wave) = v;
                    }
                } else if (what == "armour") {
                    // Format 2 and 3's one armour step (#315): its kit, owned and fitted, below.
                    known = value == "1" || trim(value).empty();
                    old_armour_step[slot][step] = known && value == "1";
                } else if (parse_part(what, part)) {
                    known = parse_owned_list(value, line[step], part, p);
                }
            }
        }
        if (!known) {
            report_line(errors, lines.line(), "not understood: " + std::string(key));
        }
    }
    // The plane chosen to fly has to be one you own, and the first is always yours; a fit on has
    // to be one you own.
    for (std::size_t slot = 0; slot < g.nations.size(); ++slot) {
        NationProgress& n = g.nations[slot];
        n.points += refund[slot];
        n.refunded += refund[slot];
        n.planes[0].owned = true;
        const FighterLine line = fighter_line(n.nation);
        for (std::size_t step = 0; step < n.planes.size(); ++step) {
            PlaneProgress& p = n.planes[step];
            const PlaneId plane = step < line.size() ? line[step] : PlaneId::P26A;
            if (step < line.size() && old_armour_step[slot][step]) {
                // An armour step from before armour by zone: its kit, and sealed tanks if it sealed
                // them, owned and fitted whether or not it was on (owner, 2026-12-10).
                Outfit kit;
                old_armour(plane, kit);
                for (int z = 0; z < kArmourZones; ++z) {
                    const FitPart zp = zone_part(z);
                    if (kit.at(zp) != 0 && !free_fit(plane, zp, kit.at(zp))) {
                        std::uint16_t& owned = p.fits[static_cast<std::size_t>(part_index(zp))];
                        owned = static_cast<std::uint16_t>(
                            owned | (1u << static_cast<unsigned>(kit.at(zp))));
                    }
                }
                old_armour(plane, p.fitted);
            }
            for (int part = 0; part < kFitParts; ++part) {
                const auto pt = static_cast<FitPart>(part);
                if (!owns_fit(p, pt, p.fitted.at(pt)) &&
                    !(step < line.size() && free_fit(plane, pt, p.fitted.at(pt)))) {
                    p.fitted.set(pt, 0);
                }
            }
            if (step < line.size()) {
                p.fitted = clamp_outfit(plane, p.fitted);
            }
            if (!owns_look(p, p.look)) {
                p.look = Look::Plain; // a look worn has to be one unlocked
            }
        }
        const int last = std::max(0, static_cast<int>(fighter_line(n.nation).size()) - 1);
        n.flying = std::clamp(n.flying, 0, last);
        if (!n.planes[static_cast<std::size_t>(n.flying)].owned) {
            n.flying = 0;
        }
    }
    return errors.size() == errors_before;
}

} // namespace wof
