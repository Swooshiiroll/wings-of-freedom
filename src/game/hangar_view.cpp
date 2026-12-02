#include "game/hangar_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/plane_rules.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f; // the debug font's character size
constexpr float kPanelW = 464.0f;
constexpr float kPanelH = 254.0f;
constexpr float kRowH = 14.0f;
constexpr float kUpgradeRowH = 13.0f; // nine rows of them
constexpr float kLeftW = 188.0f;      // the planes' and buttons' column
constexpr float kRightX = 204.0f;
constexpr float kRightW = 252.0f; // the upgrades' column
constexpr float kMarksX = 146.0f; // a tiered upgrade's marks, along its row

constexpr SDL_Color kTitle{255, 236, 170, 255};
constexpr SDL_Color kText{236, 232, 200, 255};
constexpr SDL_Color kDim{140, 140, 128, 255};
constexpr SDL_Color kGood{160, 220, 140, 255};
constexpr SDL_Color kWarn{240, 170, 90, 255};

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x), std::floor(y), s.c_str());
}

void right(SDL_Renderer* r, float x_end, float y, const std::string& s, SDL_Color c) {
    text(r, x_end - static_cast<float>(s.size()) * kGlyph, y, s, c);
}

void centred(SDL_Renderer* r, int view_w, float y, const std::string& s, SDL_Color c) {
    text(r, (static_cast<float>(view_w) - static_cast<float>(s.size()) * kGlyph) * 0.5f, y, s, c);
}

[[nodiscard]] SDL_FPoint panel_origin(int view_w, int view_h) noexcept {
    return {std::floor((static_cast<float>(view_w) - kPanelW) * 0.5f),
            std::floor((static_cast<float>(view_h) - kPanelH) * 0.5f)};
}

[[nodiscard]] SDL_FRect row_rect(int view_w, int view_h, int row) noexcept {
    const SDL_FPoint o = panel_origin(view_w, view_h);
    const HangarRow h = hangar_row(row);
    switch (h.kind) {
    case HangarKind::Nation: // the tab, above both columns
        return {o.x + 8.0f, o.y + 22.0f, kPanelW - 16.0f, kRowH};
    case HangarKind::Plane:
        return {o.x + 8.0f, o.y + 48.0f + static_cast<float>(h.index) * kRowH, kLeftW, kRowH};
    case HangarKind::Secret: // under the three planes
        return {o.x + 8.0f, o.y + 48.0f + static_cast<float>(kTreeSteps) * kRowH, kLeftW, kRowH};
    case HangarKind::Upgrade:
        return {o.x + kRightX, o.y + 80.0f + static_cast<float>(h.index) * kUpgradeRowH, kRightW,
                kUpgradeRowH};
    case HangarKind::Fly:
    case HangarKind::Reset:
    case HangarKind::Quit:
        break;
    }
    return {o.x + 8.0f, o.y + 106.0f + static_cast<float>(row - kHangarFly) * kRowH, kLeftW, kRowH};
}

[[nodiscard]] std::string upper(std::string_view s) {
    std::string out(s);
    for (char& c : out) {
        c = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    }
    return out;
}

// The plane's name without its maker: "P-12E", "HE 51B".
[[nodiscard]] std::string short_name(PlaneId id) {
    if (plane_type(id).secret) {
        return "F-22A RAPTOR"; // "Lockheed Martin" is two words of maker
    }
    const std::string_view name = plane_type(id).name;
    const auto space = name.find(' ');
    return upper(space == std::string_view::npos ? name : name.substr(space + 1));
}

// "2 x .30 + 1 x .50" (7.9 for the German rifle calibre).
[[nodiscard]] std::string guns_text(const PlaneRules& pr, UnitSystem units) {
    std::array<int, kCalibres> count{};
    for (int g = 0; g < pr.gun_count; ++g) {
        const GunSpec& spec = pr.guns[static_cast<std::size_t>(g)];
        if (spec.mount == Mount::Fixed) {
            ++count[static_cast<std::size_t>(spec.calibre)];
        }
    }
    std::string out;
    for (int c = 0; c < kCalibres; ++c) {
        const int n = count[static_cast<std::size_t>(c)];
        if (n == 0) {
            continue;
        }
        const auto cal = static_cast<Calibre>(c);
        const char* name =
            cal == Calibre::Rifle && units == UnitSystem::Metric ? "7.9" : calibre_name(cal);
        out += (out.empty() ? "" : " + ") + std::to_string(n) + " x " + name;
    }
    return out;
}

[[nodiscard]] std::string bombs_text(const PlaneRules& pr, UnitSystem units) {
    if (pr.bombs <= 0) {
        return "NONE";
    }
    const bool metric = units == UnitSystem::Metric;
    const float weight = metric ? pr.bomb_lb * 0.45359237f : pr.bomb_lb;
    return std::to_string(pr.bombs) + " x " + grouped(weight, 1) + (metric ? " KG" : " LB");
}

[[nodiscard]] std::string speed_text(const PlaneRules& pr, const PlaneScale& s, UnitSystem units) {
    const float mph = mph_of(pr.flight.max_level_u_s, s);
    return units == UnitSystem::Imperial ? grouped(mph, 1) + " MPH"
                                         : grouped(mph * kKmhPerMph, 1) + " KM/H";
}

[[nodiscard]] std::string climb_text(const PlaneRules& pr, const PlaneScale& s, UnitSystem units) {
    const float fpm = best_climb(pr.flight) / s.u_per_fpm;
    return units == UnitSystem::Imperial
               ? grouped(fpm, 10) + " FT/MIN"
               : std::to_string(static_cast<int>(std::lround(fpm * kMetresPerFoot / 60.0f))) +
                     " M/S";
}

// The status after a plane or upgrade: what it is or costs.
[[nodiscard]] std::string status(BuyState state, int price, SDL_Color& c) {
    switch (state) {
    case BuyState::Owned:
        c = kGood;
        return "OWNED";
    case BuyState::Locked:
        c = kDim;
        return grouped(static_cast<float>(price), 1);
    case BuyState::TooDear:
        c = kDim;
        return grouped(static_cast<float>(price), 1);
    case BuyState::Open:
        c = kTitle;
        return grouped(static_cast<float>(price), 1);
    }
    return "";
}

// What the highlighted row does.
[[nodiscard]] std::string hint(const Hangar& h, const NationProgress& n, Nation nation,
                               const Prices& p, float ammo_step) {
    const HangarRow row = hangar_row(h.row);
    const FighterTree tree = fighter_tree(nation);
    const auto need = [&](int price) {
        return "NEED " + grouped(static_cast<float>(price - n.points), 1) + " MORE POINTS";
    };
    switch (row.kind) {
    case HangarKind::Plane: {
        const int price = plane_price(row.index, p);
        switch (plane_state(n, row.index, p)) {
        case BuyState::Owned:
            return n.flying == row.index ? "YOUR PLANE" : "ENTER: FLY THIS PLANE";
        case BuyState::Locked:
            return "BUY THE " + short_name(tree[static_cast<std::size_t>(row.index - 1)]) +
                   " FIRST";
        case BuyState::TooDear:
            return need(price);
        case BuyState::Open:
            return h.confirm ? "PRESS ENTER AGAIN TO BUY"
                             : "ENTER: BUY FOR " + grouped(static_cast<float>(price), 1);
        }
        return "";
    }
    case HangarKind::Upgrade: {
        if (upgrade_row(row.index).tiers[0] == Upgrade::Flaps &&
            factory_flaps(tree[static_cast<std::size_t>(h.step)])) {
            return "FITTED AT THE FACTORY";
        }
        const Upgrade u = next_tier(n.planes[static_cast<std::size_t>(h.step)].upgrades, row.index);
        const UpgradeInfo info = upgrade_info(tree[static_cast<std::size_t>(h.step)], u);
        // A tiered row says what its next tier gives; the others where they come from.
        const std::string tier = tier_text(u, ammo_step);
        const std::string kind = !tier.empty()         ? tier + " "
                                 : u == Upgrade::Sight ? "SHOWS WHERE BOMBS LAND. "
                                 : u == Upgrade::Flaps ? "STALLS SLOWER. "
                                 : info.real           ? "A REAL FIT. "
                                                       : "A FIELD MOD. ";
        const int price = upgrade_price(u, p);
        switch (upgrade_state(n, h.step, u, p)) {
        case BuyState::Owned:
            return kind + "FITTED";
        case BuyState::Locked:
            return "BUY THE PLANE FIRST";
        case BuyState::TooDear:
            return kind + need(price);
        case BuyState::Open:
            return h.confirm ? "PRESS ENTER AGAIN TO BUY" : kind + "ENTER: BUY";
        }
        return "";
    }
    case HangarKind::Nation:
        return "LEFT/RIGHT: CHOOSE YOUR NATION";
    case HangarKind::Secret:
        return "FREE. NO POINTS ARE EARNED IN IT";
    case HangarKind::Fly:
        return "FLY THE " + short_name(h.secret_flying ? PlaneId::F22A
                                                       : tree[static_cast<std::size_t>(n.flying)]);
    case HangarKind::Reset:
        return h.confirm ? "PRESS ENTER AGAIN TO ERASE THIS NATION"
                         : "ERASE THIS NATION'S POINTS AND PLANES";
    case HangarKind::Quit:
        return "BACK TO THE TITLE SCREEN";
    }
    return "";
}

// What the highlighted row does in training.
[[nodiscard]] std::string training_hangar_hint(const Hangar& h, const FighterTree& tree) {
    switch (hangar_row(h.row).kind) {
    case HangarKind::Nation:
        return "LEFT/RIGHT: CHOOSE THE NATION";
    case HangarKind::Plane:
        return "ENTER: PRACTISE IN THE " + short_name(tree[static_cast<std::size_t>(h.step)]);
    case HangarKind::Upgrade:
        if (upgrade_row(hangar_row(h.row).index).tiers[0] == Upgrade::Flaps &&
            factory_flaps(tree[static_cast<std::size_t>(h.step)])) {
            return "FITTED AT THE FACTORY";
        }
        return upgrade_row(hangar_row(h.row).index).count > 1 ? "ENTER: NONE, TIER 1, TIER 2"
                                                              : "ENTER: FIT OR REMOVE";
    case HangarKind::Secret:
        return "ENTER: PRACTISE IN THE F-22A";
    case HangarKind::Fly:
        return "NEXT: THE RANGE'S OPTIONS";
    case HangarKind::Reset:
        break;
    case HangarKind::Quit:
        return "BACK TO THE TITLE SCREEN";
    }
    return "";
}

} // namespace

int hangar_tab_dir(int view_w, float x) noexcept {
    return x < static_cast<float>(view_w) * 0.5f ? -1 : 1; // the < half, or the > half
}

int hangar_row_at(int view_w, int view_h, float x, float y) noexcept {
    for (int row = 0; row < kHangarRows; ++row) {
        const SDL_FRect rc = row_rect(view_w, view_h, row);
        if (x >= rc.x && x < rc.x + rc.w && y >= rc.y && y < rc.y + rc.h) {
            return row;
        }
    }
    return -1;
}

void draw_hangar(SDL_Renderer* r, const Hangar& h, const NationProgress& n, Nation nation,
                 const RangeSetup& range, const Rules& rules, UnitSystem units, int view_w,
                 int view_h) {
    SDL_SetRenderDrawColor(r, 22, 30, 40, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const SDL_FPoint o = panel_origin(view_w, view_h);
    const SDL_FRect panel{o.x, o.y, kPanelW, kPanelH};
    SDL_SetRenderDrawColor(r, 10, 14, 18, 255);
    SDL_RenderFillRect(r, &panel);
    text(r, o.x + 8.0f, o.y + 8.0f, h.training ? "TRAINING HANGAR" : "HANGAR", kTitle);
    right(r, o.x + kPanelW - 8.0f, o.y + 8.0f,
          h.training ? std::string("NOTHING AT STAKE")
                     : "POINTS " + grouped(static_cast<float>(n.points), 1),
          kTitle);

    // The cursor (the tab is drawn lit by its own colour too).
    const SDL_FRect at = row_rect(view_w, view_h, h.row);
    SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
    SDL_RenderFillRect(r, &at);
    const SDL_FRect tab = row_rect(view_w, view_h, kHangarNation);
    SDL_SetRenderDrawColor(r, 80, 90, 104, 255);
    SDL_RenderRect(r, &tab);
    centred(r, view_w, tab.y + 3.0f,
            std::string("<   ") + (nation == Nation::Germany ? "GERMANY" : "UNITED STATES") +
                "   >",
            h.row == kHangarNation ? kTitle : kText);

    const FighterTree tree = fighter_tree(nation);
    // Training: the plane the range flies, or the first until one is picked.
    int chosen = 0;
    for (int step = 0; step < kTreeSteps; ++step) {
        if (static_cast<int>(tree[static_cast<std::size_t>(step)]) == range.plane) {
            chosen = step;
        }
    }
    for (int step = 0; step < kTreeSteps; ++step) {
        const SDL_FRect rc = row_rect(view_w, view_h, step);
        const PlaneId id = tree[static_cast<std::size_t>(step)];
        const bool owned = h.training || n.planes[static_cast<std::size_t>(step)].owned;
        // The plane whose upgrades show, marked.
        if (step == h.step && !h.showing_secret) {
            text(r, rc.x, rc.y + 3.0f, ">", kTitle);
        }
        text(r, rc.x + 10.0f, rc.y + 3.0f, short_name(id), owned ? kText : kDim);
        SDL_Color c = kText;
        std::string s;
        if (h.training) {
            s = step == chosen && !h.secret_flying ? "CHOSEN" : "";
            c = kGood;
        } else {
            s = status(plane_state(n, step, rules.price), plane_price(step, rules.price), c);
            if (owned && n.flying == step) {
                s = h.secret_flying ? "OWNED" : "FLYING";
            }
        }
        right(r, rc.x + rc.w - 4.0f, rc.y + 3.0f, s, c);
    }
    if (h.secret) {
        const SDL_FRect rc = row_rect(view_w, view_h, kHangarSecret);
        if (h.showing_secret) {
            text(r, rc.x, rc.y + 3.0f, ">", kTitle);
        }
        text(r, rc.x + 10.0f, rc.y + 3.0f, short_name(PlaneId::F22A), kText);
        const char* s =
            h.secret_flying ? (h.training ? "CHOSEN" : "FLYING") : (h.training ? "" : "FREE");
        right(r, rc.x + rc.w - 4.0f, rc.y + 3.0f, s, kGood);
    }
    constexpr std::array<const char*, 3> kButtons{"FLY", "RESET PROGRESS", "QUIT"};
    for (int i = 0; i < 3; ++i) {
        if (h.training && kHangarFly + i == kHangarReset) {
            continue;
        }
        const SDL_FRect rc = row_rect(view_w, view_h, kHangarFly + i);
        text(r, rc.x + 10.0f, rc.y + 3.0f, kButtons[static_cast<std::size_t>(i)],
             i == 0 ? kTitle : kText);
    }

    // The shown plane as fitted, and its upgrades.
    const PlaneId shown = h.showing_secret ? PlaneId::F22A : tree[static_cast<std::size_t>(h.step)];
    const UpgradeSet fitted = h.showing_secret ? UpgradeSet{0}
                              : h.training ? range.upgrades
                                           : n.planes[static_cast<std::size_t>(h.step)].upgrades;
    const PlaneRules pr =
        fit_plane(shown, fitted, rules.flight, rules.damage, rules.scale, rules.upgrade);
    const float rx = o.x + kRightX;
    text(r, rx, o.y + 40.0f, upper(plane_type(shown).name), kTitle);
    text(r, rx, o.y + 52.0f,
         speed_text(pr, rules.scale, units) + "  " + climb_text(pr, rules.scale, units), kText);
    text(r, rx, o.y + 64.0f, guns_text(pr, units) + "  BOMBS " + bombs_text(pr, units), kText);
    if (h.showing_secret) {
        const SDL_FRect first = row_rect(view_w, view_h, kTreeSteps);
        text(r, first.x + 2.0f, first.y + 3.0f, "NO UPGRADES", kDim);
    }
    for (int i = 0; !h.showing_secret && i < kUpgradeRows; ++i) {
        const Upgrade u = next_tier(fitted, i);
        const SDL_FRect rc = row_rect(view_w, view_h, kTreeSteps + i);
        const bool all = tiers_fitted(fitted, i) == upgrade_row(i).count;
        const BuyState state = h.training ? (all ? BuyState::Owned : BuyState::Open)
                                          : upgrade_state(n, h.step, u, rules.price);
        text(r, rc.x + 2.0f, rc.y + 3.0f, upgrade_row_name(shown, i),
             state == BuyState::Locked ? kDim : kText);
        // A tiered row's marks, in their own column.
        text(r, rc.x + kMarksX, rc.y + 3.0f, tier_marks(fitted, i),
             state == BuyState::Locked ? kDim : kText);
        SDL_Color c = kText;
        std::string s =
            h.training ? std::string() : status(state, upgrade_price(u, rules.price), c);
        if (state == BuyState::Owned) {
            s = "FITTED";
            c = kGood;
        }
        if (u == Upgrade::Flaps && factory_flaps(shown)) {
            s = "FACTORY";
            c = kGood;
        }
        right(r, rc.x + rc.w - 2.0f, rc.y + 3.0f, s, c);
    }
    centred(r, view_w, o.y + kPanelH - 36.0f,
            h.training ? training_hangar_hint(h, tree)
                       : hint(h, n, nation, rules.price, rules.upgrade.ammo_step),
            h.confirm ? kWarn : kText);
    centred(r, view_w, o.y + kPanelH - 16.0f, "ARROWS OR MOUSE   ENTER: CHOOSE   ESC: BACK", kDim);
}

void draw_summary(SDL_Renderer* r, const Summary& s, int view_w, int view_h) {
    std::string how;
    switch (s.outcome) {
    case Outcome::Crashed:
        how = "CRASHED";
        break;
    case Outcome::LeftArea:
        how = "LEFT THE BATTLE AREA";
        break;
    case Outcome::ReturnedHome:
        how = s.stood_down ? "STOOD DOWN" : "RETURNED TO BASE";
        break;
    case Outcome::ShotDown:
        how = "SHOT DOWN";
        break;
    case Outcome::PilotKilled:
        how = "PILOT KILLED";
        break;
    case Outcome::Flying:
        return;
    }
    if (!s.reason.empty() && s.outcome != Outcome::ReturnedHome && s.outcome != Outcome::LeftArea) {
        how = s.reason;
    }
    const auto number = [](int v) { return grouped(static_cast<float>(v), 1); };
    // Rows of label and value; an empty value centres the label.
    std::vector<std::pair<std::string, std::string>> rows;
    rows.emplace_back(how, "");
    rows.emplace_back("TIME " + std::to_string(s.seconds / 60) + ":" +
                          (s.seconds % 60 < 10 ? "0" : "") + std::to_string(s.seconds % 60) +
                          "   WAVE " + std::to_string(s.wave),
                      "");
    rows.emplace_back("SHOT DOWN: " + std::to_string(s.tally.fighters) + " FIGHTERS, " +
                          std::to_string(s.tally.bombers) + " BOMBERS",
                      "");
    rows.emplace_back("BOMBERS THROUGH TO YOUR BASE: " + std::to_string(s.through), "");
    rows.emplace_back("FLAK GUNS DESTROYED: " + std::to_string(s.guns), "");
    rows.emplace_back("", "");
    if (!s.stood_down) { // what you'd earned since your last landing is gone
        rows.emplace_back("NOT HOME: LOST", number(s.payout.points));
    }
    rows.emplace_back("LANDINGS", number(s.tally.landings));
    rows.emplace_back(s.kept ? "BANKED" : "WOULD BANK", number(s.tally.banked));
    if (s.kept) {
        rows.emplace_back(s.nation == Nation::Germany ? "GERMAN POINTS" : "US POINTS",
                          number(s.points_now));
    }
    rows.emplace_back("", "");
    rows.emplace_back(s.kept ? "ENTER: HANGAR   R: FLY AGAIN   ESC: MENU"
                             : "ENTER OR R: NEW RUN   ESC: MENU",
                      "");

    constexpr float kW = 340.0f;
    const float height = static_cast<float>(rows.size()) * 10.0f + 8.0f;
    const float x = std::floor((static_cast<float>(view_w) - kW) * 0.5f);
    const float y = std::max(2.0f, std::floor((static_cast<float>(view_h) - height) * 0.5f));
    const SDL_FRect back{x, y, kW, height};
    SDL_SetRenderDrawColor(r, 0, 0, 0, 190);
    SDL_RenderFillRect(r, &back);
    float line = y + 5.0f;
    for (const auto& [label, value] : rows) {
        const bool total = label == "BANKED" || label == "WOULD BANK";
        const bool lost = label == "NOT HOME: LOST";
        const SDL_Color c = total ? kGood : lost ? kWarn : kTitle;
        if (value.empty()) {
            centred(r, view_w, line, label, c);
        } else {
            text(r, x + 60.0f, line, label, c);
            right(r, x + kW - 60.0f, line, value, c);
        }
        line += 10.0f;
    }
}

} // namespace wof::game
