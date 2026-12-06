#include "core/progress.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/text.hpp"

namespace wof {
namespace {

[[nodiscard]] const char* nation_key(Nation n) noexcept {
    return n == Nation::Germany ? "de" : n == Nation::UK ? "uk" : "us";
}

[[nodiscard]] bool valid_step(const NationProgress& n, int step) noexcept {
    return step >= 0 && step < static_cast<int>(fighter_line(n.nation).size());
}

// " guns engine ammo": a set's keys, each after a space.
[[nodiscard]] std::string upgrade_list(UpgradeSet set) {
    std::string out;
    for (int u = 0; u < kUpgrades; ++u) {
        if (has_upgrade(set, static_cast<Upgrade>(u))) {
            out.append(" ").append(upgrade_key(static_cast<Upgrade>(u)));
        }
    }
    return out;
}

// Reads a list of keys into `set`; false if one isn't an upgrade (the rest still count).
bool parse_upgrade_list(std::string_view value, UpgradeSet& set) {
    bool ok = true;
    set = 0;
    std::string_view rest = value;
    while (!(rest = trim(rest)).empty()) {
        const auto space = rest.find(' ');
        Upgrade u{};
        if (parse_upgrade(rest.substr(0, space), u)) {
            set = static_cast<UpgradeSet>(set | upgrade_bit(u));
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
        return p.armour;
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

BuyState upgrade_state(const NationProgress& n, int step, Upgrade u, const Prices& p) noexcept {
    if (!valid_step(n, step) || !n.planes[static_cast<std::size_t>(step)].owned) {
        return BuyState::Locked;
    }
    const PlaneId plane = fighter_line(n.nation)[static_cast<std::size_t>(step)];
    // What a fighter left the factory with (flaps, armour, the P-40E's guns) has none to buy.
    if (factory_fit(plane, u)) {
        return BuyState::Owned;
    }
    // A rear gunner only for a plane that carried one (#246).
    if (u == Upgrade::RearGunner && !takes_rear_gunner(plane)) {
        return BuyState::Locked;
    }
    if (has_upgrade(n.planes[static_cast<std::size_t>(step)].upgrades, u)) {
        return BuyState::Owned;
    }
    Upgrade first{};
    if (upgrade_needs(u, first) &&
        !has_upgrade(n.planes[static_cast<std::size_t>(step)].upgrades, first)) {
        return BuyState::Locked; // it goes on top of another
    }
    return n.points >= upgrade_price(u, p) ? BuyState::Open : BuyState::TooDear;
}

bool buy_plane(NationProgress& n, int step, const Prices& p) noexcept {
    if (plane_state(n, step, p) != BuyState::Open) {
        return false;
    }
    n.points -= plane_price(step, p);
    n.planes[static_cast<std::size_t>(step)].owned = true;
    return true;
}

bool buy_upgrade(NationProgress& n, int step, Upgrade u, const Prices& p) noexcept {
    if (upgrade_state(n, step, u, p) != BuyState::Open) {
        return false;
    }
    n.points -= upgrade_price(u, p);
    PlaneProgress& plane = n.planes[static_cast<std::size_t>(step)];
    plane.upgrades = static_cast<UpgradeSet>(plane.upgrades | upgrade_bit(u));
    return true;
}

std::string to_progress(const Progress& g) {
    std::string out = "# Wings of Freedom progress: points, planes and upgrades, per nation.\n";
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
            const std::string id(plane_type(line[step]).id);
            out += id + ".owned = " + (n.planes[step].owned ? "1" : "0") + "\n";
            out += id + ".upgrades =" + upgrade_list(n.planes[step].upgrades) + "\n";
            // Only a plane with something taken off says so (#262).
            if (n.planes[step].unfitted != 0) {
                out += id + ".unfitted =" + upgrade_list(n.planes[step].unfitted) + "\n";
            }
        }
    }
    return out;
}

bool from_progress(std::string_view text, Progress& g, std::string& errors) {
    const std::size_t errors_before = errors.size();
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "expected key = value");
            continue;
        }
        const std::string_view key = lines.key();
        const std::string_view value = lines.value();
        const auto dot = key.find('.');
        const std::string_view who = key.substr(0, dot);
        const std::string_view what =
            dot == std::string_view::npos ? std::string_view{} : key.substr(dot + 1);
        bool known = false;
        for (const Nation nation : kRosterNations) {
            NationProgress& n = g.nations[static_cast<std::size_t>(nation_slot(nation))];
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
                if (what == "owned") {
                    known = value == "0" || value == "1";
                    if (known) {
                        n.planes[step].owned = step == 0 || value == "1";
                    }
                } else if (what == "upgrades") {
                    known = parse_upgrade_list(value, n.planes[step].upgrades);
                } else if (what == "unfitted") {
                    known = parse_upgrade_list(value, n.planes[step].unfitted);
                }
            }
        }
        if (!known) {
            report_line(errors, lines.line(), "not understood: " + std::string(key));
        }
    }
    // The plane chosen to fly has to be one you own, and the first is always yours.
    for (NationProgress& n : g.nations) {
        n.planes[0].owned = true;
        for (PlaneProgress& plane : n.planes) {
            plane.unfitted =
                static_cast<UpgradeSet>(plane.unfitted & plane.upgrades); // only bought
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
