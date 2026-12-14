#include "game/hangar_view.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/plane_rules.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f; // the debug font's character size
constexpr float kPanelW = 464.0f;
constexpr float kPanelH = 254.0f;
constexpr float kRowH = 14.0f;
constexpr float kStatRowH = 12.0f; // a stat's line, beside the list and on the fitting screen
constexpr float kLeftW = 188.0f;   // the planes' and buttons' column
constexpr float kRightX = 204.0f;
constexpr float kRightW = 252.0f; // the stats' column
// The fitting screen (#262): the parts or stats on the left, the fits on the right.
constexpr float kFitLeftW = 196.0f;
constexpr float kFitRightX = 212.0f;
constexpr float kFitRightW = 244.0f;
constexpr float kFitTop = 40.0f; // the columns' heads
constexpr float kFitRowH = 13.0f;

constexpr SDL_Color kTitle{255, 236, 170, 255};
constexpr SDL_Color kText{236, 232, 200, 255};
constexpr SDL_Color kDim{140, 140, 128, 255};
constexpr SDL_Color kGood{160, 220, 140, 255};
constexpr SDL_Color kWarn{240, 170, 90, 255};
constexpr SDL_Color kWorse{235, 110, 95, 255}; // a stat a fit makes worse (owner, 2026-12-07)

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    ui::text(r, x, y, s, c);
}

void right(SDL_Renderer* r, float x_end, float y, const std::string& s, SDL_Color c) {
    text(r, x_end - ui::width_of(s), y, s, c);
}

void centred(SDL_Renderer* r, int view_w, float y, const std::string& s, SDL_Color c) {
    text(r, (static_cast<float>(view_w) - ui::width_of(s)) * 0.5f, y, s, c);
}

[[nodiscard]] SDL_FPoint panel_origin(int view_w, int view_h) noexcept {
    return {std::floor((static_cast<float>(view_w) - kPanelW) * 0.5f),
            std::floor((static_cast<float>(view_h) - kPanelH) * 0.5f)};
}

// Where the left column's planes start: lower when the page tabs are above them.
[[nodiscard]] float list_top(const Hangar& h) {
    return line_pages(h.line).size() > 1 ? 53.0f : 48.0f;
}

// The page tabs, side by side under the nation tab, over the left column.
[[nodiscard]] SDL_FRect page_tab_rect(int view_w, int view_h, int i) noexcept {
    const SDL_FPoint o = panel_origin(view_w, view_h);
    return {o.x + 8.0f + static_cast<float>(i) * 63.0f, o.y + 38.0f, 62.0f, 13.0f};
}

// Where a row is; empty for one that isn't shown (a plane on another page, a lone page's tab).
[[nodiscard]] SDL_FRect row_rect(int view_w, int view_h, const Hangar& h, int row) {
    const SDL_FPoint o = panel_origin(view_w, view_h);
    const HangarRow kind = hangar_row(row);
    const std::vector<int> planes = page_steps(h.line, h.page);
    const auto count = static_cast<float>(planes.size());
    const float top = o.y + list_top(h);
    switch (kind.kind) {
    case HangarKind::Nation: // the tab, above both columns
        return {o.x + 8.0f, o.y + 22.0f, kPanelW - 16.0f, kRowH};
    case HangarKind::Page: {
        const auto tabs = static_cast<int>(line_pages(h.line).size());
        if (tabs < 2) {
            return {};
        }
        const SDL_FRect first = page_tab_rect(view_w, view_h, 0);
        const SDL_FRect last = page_tab_rect(view_w, view_h, tabs - 1);
        return {first.x, first.y, last.x + last.w - first.x, first.h};
    }
    case HangarKind::Plane:
        for (std::size_t i = 0; i < planes.size(); ++i) {
            if (planes[i] == kind.index) {
                return {o.x + 8.0f, top + static_cast<float>(i) * kRowH, kLeftW, kRowH};
            }
        }
        return {};
    case HangarKind::Secret: // under the page's planes
        return {o.x + 8.0f, top + count * kRowH, kLeftW, kRowH};
    case HangarKind::Fly:
    case HangarKind::Reset:
    case HangarKind::Quit:
        break;
    }
    const int slot = hangar_button_slot(h, row); // (multiplayer: PAINT above DONE)
    if (slot < 0) {
        return {};
    }
    const float rows = count + (h.secret ? 1.0f : 0.0f);
    const float buttons = std::max(106.0f, list_top(h) + rows * kRowH + 2.0f);
    return {o.x + 8.0f, o.y + buttons + static_cast<float>(slot) * kRowH, kLeftW, kRowH};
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
    return upper(model_name(id));
}

// "2 x .30 + 1 x .50" (7.9 for the German rifle calibre, .303 for the British), counting each
// gun an entry stands for.
[[nodiscard]] std::string guns_text(const PlaneRules& pr, Nation nation, UnitSystem units) {
    const std::array<int, kCalibres> count = pilot_guns(pr);
    std::string out;
    for (int c = 0; c < kCalibres; ++c) {
        const int n = count[static_cast<std::size_t>(c)];
        if (n == 0) {
            continue;
        }
        const char* name = gun_label(static_cast<Calibre>(c), nation, units);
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

// "1.7": a figure to a tenth.
[[nodiscard]] std::string tenths(float v) {
    const long t = std::lround(std::max(0.0f, v) * 10.0f);
    return std::to_string(t / 10) + "." + std::to_string(t % 10);
}

// A plane's stats as the screens list them, label and value (#262): the hangar beside its list,
// and the fitting screen while picking a fit.
// Each line has a score, higher for better (a lower stall speed or turn time scores higher), so a
// change can be shown green for better and red for worse (owner, 2026-12-07).
struct StatLine {
    std::string label;
    std::string value;
    float score = 0.0f;
};
using StatLines = std::vector<StatLine>;

// "34,100 FT", or in metres.
[[nodiscard]] std::string ceiling_text(const PlaneRules& pr, UnitSystem units) {
    const float ft = pr.flight.ceiling_u * kFeetPerU;
    return units == UnitSystem::Imperial ? grouped(ft, 100) + " FT"
                                         : grouped(ft * kMetresPerFoot, 10) + " M";
}

[[nodiscard]] StatLines stat_lines(PlaneId id, const Outfit& fitted, const Rules& rules,
                                   UnitSystem units) {
    const PlaneRules pr =
        fit_plane(id, fitted, rules.flight, rules.damage, rules.scale, rules.upgrade);
    const PlaneStats s = plane_stats(pr, armour_zones(id, fitted), rules.scale, rules.weapon);
    const bool imperial = units == UnitSystem::Imperial;
    const std::string guns = guns_text(pr, plane_type(id).nation, units);
    StatLines out;
    // Each engine's power, as researched (owner, 2026-12-07): POWER 1,150 HP, a twin's
    // POWER 2 x 1,085 HP. Shown for every plane with researched engines, whatever is fitted, so
    // the lists with and without a fit always line up.
    if (find_step(id, FitPart::Engine, 0) != nullptr) {
        const float hp = fitted_hp(id, fitted);
        const int engines = plane_type(id).engines;
        out.push_back({"POWER",
                       (engines > 1 ? std::to_string(engines) + " x " : std::string()) +
                           grouped(hp, 1) + " HP",
                       hp});
    }
    const float bombs = static_cast<float>(pr.bombs) * pr.bomb_lb;
    StatLines rest{
        {"SPEED", speed_text(pr, rules.scale, units), s.mph},
        {"CLIMB", climb_text(pr, rules.scale, units), s.climb_fpm},
        // Its own ceiling, which an engine fit can raise (owner, 2026-12-07).
        {"CEILING", ceiling_text(pr, units), pr.flight.ceiling_u},
        {"STALL",
         imperial ? grouped(s.stall_mph, 1) + " MPH"
                  : grouped(s.stall_mph * kKmhPerMph, 1) + " KM/H",
         -s.stall_mph},
        {"TURN", std::to_string(std::lround(s.turn_s)) + " S", -s.turn_s},
        {"ENDURANCE", tenths(s.endurance_h) + " H", s.endurance_h},
        {"GUNS", guns.empty() ? std::string("NONE") : guns, s.fire},
        {"FIRE", grouped(s.fire, 1) + " A SECOND", s.fire},
        {"FIRING TIME", std::to_string(std::lround(s.fire_s)) + " S", s.fire_s},
        // The zones armoured, and sealed tanks (#315).
        {"ARMOUR", armour_summary(s.armour), static_cast<float>(std::popcount(s.armour))},
        {"BOMBS", bombs_text(pr, units), bombs},
    };
    out.insert(out.end(), rest.begin(), rest.end());
    return out;
}

// The status after a plane: what it is or costs.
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
[[nodiscard]] std::string hint(const Hangar& h, const NationProgress& n, const Prices& p) {
    const HangarRow row = hangar_row(h.row);
    const FighterLine tree = h.line;
    const auto need = [&](int price) {
        return "NEED " + grouped(static_cast<float>(price - n.points), 1) + " MORE POINTS";
    };
    switch (row.kind) {
    case HangarKind::Plane: {
        const int price = plane_price(row.index, p);
        switch (plane_state(n, row.index, p)) {
        case BuyState::Owned:
            return n.flying == row.index && !h.secret_flying ? "YOUR PLANE. ENTER: FIT IT OUT"
                                                             : "ENTER: FLY AND FIT OUT THIS PLANE";
        case BuyState::Locked: // not in the line: can't happen
            return "";
        case BuyState::TooDear:
            return need(price);
        case BuyState::Open:
            return h.confirm ? "PRESS ENTER AGAIN TO BUY"
                             : "ENTER: BUY FOR " + grouped(static_cast<float>(price), 1);
        }
        return "";
    }
    case HangarKind::Nation:
        return "LEFT/RIGHT: CHOOSE YOUR NATION";
    case HangarKind::Page:
        return "LEFT/RIGHT: CHOOSE THE YEARS";
    case HangarKind::Secret:
        return "FREE. NO POINTS ARE EARNED IN IT";
    case HangarKind::Fly:
        if (h.multiplayer) {
            return "DONE: FLY THE " + short_name(tree[static_cast<std::size_t>(n.flying)]);
        }
        return "FLY THE " + short_name(h.secret_flying ? PlaneId::F22A
                                                       : tree[static_cast<std::size_t>(n.flying)]);
    case HangarKind::Reset:
        if (h.multiplayer) {
            return "ITS PAINT LOOKS";
        }
        return h.confirm ? "PRESS ENTER AGAIN TO ERASE THIS NATION"
                         : "ERASE THIS NATION'S POINTS AND PLANES";
    case HangarKind::Quit:
        return "BACK TO THE SINGLEPLAYER MENU";
    }
    return "";
}

// What the highlighted row does in training.
[[nodiscard]] std::string training_hangar_hint(const Hangar& h, const NationProgress& n) {
    const FighterLine tree = h.line;
    switch (hangar_row(h.row).kind) {
    case HangarKind::Nation:
        return "LEFT/RIGHT: CHOOSE THE NATION";
    case HangarKind::Page:
        return "LEFT/RIGHT: CHOOSE THE YEARS";
    case HangarKind::Plane:
        if (!n.planes[static_cast<std::size_t>(h.step)].owned) {
            return "NOT OWNED IN THIS SAVE: BUY IT IN THE CAMPAIGN";
        }
        return "ENTER: FIT OUT THE " + short_name(tree[static_cast<std::size_t>(h.step)]);
    case HangarKind::Secret:
        return "ENTER: PRACTISE IN THE F-22A";
    case HangarKind::Fly:
        return "ENTER: FLY THE RANGE";
    case HangarKind::Reset: // Rules
        return "ENTER: SET UP THE RANGE";
    case HangarKind::Quit:
        return "BACK TO THE SINGLEPLAYER MENU";
    }
    return "";
}

} // namespace

int hangar_tab_dir(int view_w, float x) noexcept {
    return x < static_cast<float>(view_w) * 0.5f ? -1 : 1; // the < half, or the > half
}

namespace {

[[nodiscard]] bool inside(const SDL_FRect& rc, float x, float y) noexcept {
    return x >= rc.x && x < rc.x + rc.w && y >= rc.y && y < rc.y + rc.h;
}

} // namespace

int hangar_row_at(int view_w, int view_h, const Hangar& h, float x, float y) {
    for (int row = 0; row < kHangarRows; ++row) {
        if (inside(row_rect(view_w, view_h, h, row), x, y)) {
            return row;
        }
    }
    return -1;
}

int hangar_page_at(int view_w, int view_h, const Hangar& h, float x, float y) {
    const std::vector<int> pages = line_pages(h.line);
    for (std::size_t i = 0; pages.size() > 1 && i < pages.size(); ++i) {
        if (inside(page_tab_rect(view_w, view_h, static_cast<int>(i)), x, y)) {
            return pages[i];
        }
    }
    return -1;
}

void draw_hangar(SDL_Renderer* r, const Hangar& h, const NationProgress& n, Nation nation,
                 const RangeSetup& range, const Rules& rules, UnitSystem units, int view_w,
                 int view_h, const std::string& clock) {
    SDL_SetRenderDrawColor(r, 22, 30, 40, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const SDL_FPoint o = panel_origin(view_w, view_h);
    const SDL_FRect panel{o.x, o.y, kPanelW, kPanelH};
    SDL_SetRenderDrawColor(r, 10, 14, 18, 255);
    SDL_RenderFillRect(r, &panel);
    if (!clock.empty()) { // opened at base: the title row is its clock
        text(r, o.x + 8.0f, o.y + 8.0f, "AT BASE: " + clock, kWarn);
    } else {
        text(r, o.x + 8.0f, o.y + 8.0f,
             h.training      ? "TRAINING HANGAR"
             : h.multiplayer ? "MULTIPLAYER HANGAR" // your save on this host (#338, PR 6b)
                             : "HANGAR",
             kTitle);
    }
    right(r, o.x + kPanelW - 8.0f, o.y + 8.0f,
          h.training ? std::string("NOTHING AT STAKE")
                     : "POINTS " + grouped(static_cast<float>(n.points), 1),
          kTitle);

    // The cursor (the tab is drawn lit by its own colour too).
    const SDL_FRect at = row_rect(view_w, view_h, h, h.row);
    SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
    SDL_RenderFillRect(r, &at);
    const SDL_FRect tab = row_rect(view_w, view_h, h, kHangarNation);
    SDL_SetRenderDrawColor(r, 80, 90, 104, 255);
    SDL_RenderRect(r, &tab);
    centred(r, view_w, tab.y + 3.0f, "<   " + upper(nation_name(nation)) + "   >",
            h.row == kHangarNation ? kTitle : kText);
    // The page tabs, when the line spans more than one: the page shown lit.
    const std::vector<int> pages = line_pages(h.line);
    for (std::size_t i = 0; pages.size() > 1 && i < pages.size(); ++i) {
        const SDL_FRect rc = page_tab_rect(view_w, view_h, static_cast<int>(i));
        const bool on = pages[i] == h.page;
        if (on) {
            SDL_SetRenderDrawColor(r, 80, 90, 104, 255);
            SDL_RenderRect(r, &rc);
        }
        text(r, rc.x + 3.0f, rc.y + 3.0f, page_name(pages[i]), on ? kTitle : kDim);
    }

    const FighterLine tree = h.line;
    // Training: the plane the range flies, or the first until one is picked.
    int chosen = 0;
    for (std::size_t step = 0; step < tree.size(); ++step) {
        if (static_cast<int>(tree[step]) == range.plane) {
            chosen = static_cast<int>(step);
        }
    }
    for (const int step : page_steps(tree, h.page)) {
        const SDL_FRect rc = row_rect(view_w, view_h, h, step);
        const PlaneId id = tree[static_cast<std::size_t>(step)];
        // Training too has only the save's own planes (#310).
        const bool owned = n.planes[static_cast<std::size_t>(step)].owned;
        // The plane whose stats show, marked.
        if (step == h.step && !h.showing_secret) {
            text(r, rc.x, rc.y + 3.0f, ">", kTitle);
        }
        text(r, rc.x + 10.0f, rc.y + 3.0f, short_name(id), owned ? kText : kDim);
        SDL_Color c = kText;
        std::string s;
        if (h.training) {
            s = !owned ? "NOT OWNED" : step == chosen && !h.secret_flying ? "CHOSEN" : "";
            c = owned ? kGood : kDim;
        } else {
            s = status(plane_state(n, step, rules.price), plane_price(step, rules.price), c);
            if (owned && n.flying == step) {
                s = h.secret_flying ? "OWNED" : "FLYING";
            }
        }
        right(r, rc.x + rc.w - 4.0f, rc.y + 3.0f, s, c);
    }
    if (h.secret) {
        const SDL_FRect rc = row_rect(view_w, view_h, h, kHangarSecret);
        if (h.showing_secret) {
            text(r, rc.x, rc.y + 3.0f, ">", kTitle);
        }
        text(r, rc.x + 10.0f, rc.y + 3.0f, short_name(PlaneId::F22A), kText);
        const char* s =
            h.secret_flying ? (h.training ? "CHOSEN" : "FLYING") : (h.training ? "" : "FREE");
        right(r, rc.x + rc.w - 4.0f, rc.y + 3.0f, s, kGood);
    }
    // Training has Rules in Reset's place (#234); a multiplayer save PAINT above DONE, no Quit
    // (#338, PR 6b).
    const std::array<const char*, 3> buttons{h.multiplayer ? "DONE" : "FLY",
                                             h.multiplayer ? "PAINT"
                                             : h.training  ? "RULES"
                                                           : "RESET PROGRESS",
                                             "QUIT"};
    for (int i = 0; i < (h.multiplayer ? 2 : 3); ++i) {
        const SDL_FRect rc = row_rect(view_w, view_h, h, kHangarFly + i);
        text(r, rc.x + 10.0f, rc.y + 3.0f, buttons[static_cast<std::size_t>(i)],
             i == 0 ? kTitle : kText);
    }

    // The shown plane's stats as fitted (#262): factory for one you don't own; in training what the
    // range flies it with.
    const PlaneId shown = h.showing_secret ? PlaneId::F22A : tree[static_cast<std::size_t>(h.step)];
    const PlaneProgress& mine = n.planes[static_cast<std::size_t>(h.step)];
    const Outfit fitted = h.showing_secret ? Outfit{}
                          : h.training     ? range.fits[static_cast<std::size_t>(shown)]
                          : mine.owned     ? mine.fitted
                                           : Outfit{};
    const float rx = o.x + kRightX;
    text(r, rx, o.y + 40.0f, upper(plane_type(shown).name), kTitle);
    float y = o.y + 56.0f;
    for (const StatLine& line : stat_lines(shown, fitted, rules, units)) {
        text(r, rx, y, line.label, kDim);
        right(r, rx + kRightW, y, line.value, kText);
        y += kStatRowH;
    }
    if (!h.training && !h.showing_secret && !mine.owned) {
        y += 4.0f;
        text(r, rx, y, "PRICE", kDim);
        right(r, rx + kRightW, y, grouped(static_cast<float>(plane_price(h.step, rules.price)), 1),
              kTitle);
    }
    centred(r, view_w, o.y + kPanelH - 36.0f,
            ui::prompt(h.training ? training_hangar_hint(h, n) : hint(h, n, rules.price)),
            h.confirm ? kWarn : kText);
    // An old save's upgrades came back as points (owner, 2026-12-07): said once, on the way in.
    if (!h.training && n.refunded > 0) {
        centred(r, view_w, o.y + kPanelH - 26.0f,
                "NEW FITS: YOUR OLD UPGRADES WERE REFUNDED, " +
                    grouped(static_cast<float>(n.refunded), 1) + " POINTS",
                kGood);
    }
    centred(r, view_w, o.y + kPanelH - 16.0f,
            ui::prompt("ARROWS OR MOUSE   ENTER: CHOOSE   ESC: BACK"), kDim);
}

namespace {

// The fitting screen's rows: the parts on the left, the shown ladder's fits on the right.
[[nodiscard]] SDL_FRect part_rect(int view_w, int view_h, int part) noexcept {
    const SDL_FPoint o = panel_origin(view_w, view_h);
    return {o.x + 8.0f, o.y + kFitTop + 12.0f + static_cast<float>(part) * kFitRowH, kFitLeftW,
            kFitRowH};
}

// BACK, under the last part (owner, 2026-12-06), or the last of ARMOUR's zones.
[[nodiscard]] SDL_FRect back_rect(int view_w, int view_h, const Fitting& f) noexcept {
    SDL_FRect rc = part_rect(view_w, view_h, fitting_rows(f));
    rc.y += 4.0f;
    return rc;
}

[[nodiscard]] SDL_FRect fit_rect(int view_w, int view_h, int step) noexcept {
    const SDL_FPoint o = panel_origin(view_w, view_h);
    return {o.x + kFitRightX, o.y + kFitTop + 12.0f + static_cast<float>(step) * kFitRowH,
            kFitRightW, kFitRowH};
}

// `s` cut to `chars` characters, a "." marking the cut (no space before it).
[[nodiscard]] std::string fit_to(const std::string& s, std::size_t chars) {
    if (s.size() <= chars || chars == 0) {
        return s.size() <= chars ? s : std::string();
    }
    std::string cut = s.substr(0, chars - 1);
    while (!cut.empty() && cut.back() == ' ') {
        cut.pop_back();
    }
    return cut + ".";
}

// A changed stat on one line, its unit dropped (owner, 2026-12-06): "207 MPH" to "228 MPH" reads
// "207 > 228". The words both end in are the unit; what's left of each is shown.
[[nodiscard]] std::string change_text(const std::string& was, const std::string& now) {
    std::size_t same = 0; // the shared ending, from a space
    for (std::size_t i = 1; i <= std::min(was.size(), now.size()); ++i) {
        if (was[was.size() - i] != now[now.size() - i]) {
            break;
        }
        if (was[was.size() - i] == ' ') {
            same = i;
        }
    }
    return was.substr(0, was.size() - same) + " > " + now.substr(0, now.size() - same);
}

// A sentence broken into lines of at most `chars`, at spaces.
[[nodiscard]] std::vector<std::string> wrapped(const std::string& s, std::size_t chars) {
    std::vector<std::string> out;
    std::string line;
    std::size_t at = 0;
    while (at < s.size()) {
        const std::size_t space = s.find(' ', at);
        const std::string word = s.substr(at, space == std::string::npos ? s.npos : space - at);
        at = space == std::string::npos ? s.size() : space + 1;
        if (!line.empty() && line.size() + 1 + word.size() > chars) {
            out.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) {
        out.push_back(line);
    }
    return out;
}

// A fit's price on the shown part.
[[nodiscard]] int price_of(const Fitting& f, int step, const Rules& rules) noexcept {
    return fit_price(f.plane, fitting_part(f), step, rules.price, rules.weapon);
}

// What a fit's state says after its name.
[[nodiscard]] std::string fit_status(const Fitting& f, int step, FitState state, int price,
                                     SDL_Color& c) {
    const FitPart part = fitting_part(f);
    if (factory_part(f.plane, part) || factory_fit(f.plane, part, step)) {
        c = kGood;
        return "FACTORY"; // armour it left the factory with, free (#315)
    }
    if (state != FitState::Fitted && free_fit(f.plane, part, step)) {
        c = kText;
        return "FREE"; // an armour zone's NONE
    }
    switch (state) {
    case FitState::Fitted:
        c = kGood;
        return "FITTED";
    case FitState::Owned:
        c = kText;
        return f.training ? "" : "OWNED";
    case FitState::Open:
        c = kTitle;
        return f.training ? "" : grouped(static_cast<float>(price), 1);
    case FitState::TooDear:
    case FitState::Locked:
        c = kDim;
        return f.training ? "NOT BOUGHT" : grouped(static_cast<float>(price), 1);
    }
    return "";
}

// What Enter does on the highlighted fit.
[[nodiscard]] std::string fit_action(const Fitting& f, int step, FitState state, int price,
                                     int points) {
    const FitPart part = fitting_part(f);
    if (factory_part(f.plane, part) ||
        (state == FitState::Fitted && factory_fit(f.plane, part, step))) {
        return "FITTED AT THE FACTORY";
    }
    if (state != FitState::Fitted && free_fit(f.plane, part, step)) {
        return "ENTER: FIT, FREE";
    }
    switch (state) {
    case FitState::Fitted:
        return "FITTED";
    case FitState::Owned:
        return f.training ? "ENTER: FIT, FREE" : "ENTER: FIT";
    case FitState::Open:
        if (f.training) {
            return "ENTER: FIT, FREE";
        }
        return f.confirm ? "PRESS ENTER AGAIN TO BUY"
                         : "ENTER TWICE: BUY " + grouped(static_cast<float>(price), 1) +
                               ", THEN ENTER: FIT";
    case FitState::TooDear:
        return f.training ? "ENTER: FIT, FREE"
                          : "COSTS " + grouped(static_cast<float>(price), 1) + ": NEED " +
                                grouped(static_cast<float>(price - points), 1) + " MORE POINTS";
    case FitState::Locked:
        return f.training ? "NOT BOUGHT IN THIS SAVE: BUY IT IN THE CAMPAIGN"
                          : "COSTS " + grouped(static_cast<float>(price), 1) +
                                ": IT GOES ON THE ONE BEFORE IT";
    }
    return "";
}

} // namespace

void draw_fitting(SDL_Renderer* r, const Fitting& f, const NationProgress& n, const Outfit& fitted,
                  const Rules& rules, UnitSystem units, int view_w, int view_h,
                  const std::string& clock) {
    const int points = n.points;
    const FitPart shown = fitting_part(f);
    // A fit's state on the shown part: in training, fitted, or free if bought in the save (#310).
    const auto state_of = [&](int step) {
        if (f.training) {
            // `n` is the plane's own nation's: its step in that line, not the hangar's.
            const int at = line_step(f.plane);
            const bool bought =
                free_fit(f.plane, shown, step) ||
                (at >= 0 && owns_fit(n.planes[static_cast<std::size_t>(at)], shown, step));
            return fitted.at(shown) == step ? FitState::Fitted
                   : bought                 ? FitState::Open
                                            : FitState::Locked;
        }
        return fit_state(n, f.line_step, shown, step, price_of(f, step, rules));
    };
    SDL_SetRenderDrawColor(r, 22, 30, 40, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const SDL_FPoint o = panel_origin(view_w, view_h);
    const SDL_FRect panel{o.x, o.y, kPanelW, kPanelH};
    SDL_SetRenderDrawColor(r, 10, 14, 18, 255);
    SDL_RenderFillRect(r, &panel);
    if (!clock.empty()) { // as the Hangar's
        text(r, o.x + 8.0f, o.y + 8.0f, "AT BASE: " + clock, kWarn);
    } else {
        text(r, o.x + 8.0f, o.y + 8.0f,
             f.training  ? "TRAINING: FITTING"
             : f.at_base ? "AT BASE: FITTING"
                         : "HANGAR: FITTING",
             kTitle);
    }
    right(r, o.x + kPanelW - 8.0f, o.y + 8.0f,
          f.training ? std::string("YOUR OWN FITS, FREE")
                     : "POINTS " + grouped(static_cast<float>(points), 1),
          kTitle);
    // The plane's name and key figures, as fitted now.
    const PlaneRules now =
        fit_plane(f.plane, fitted, rules.flight, rules.damage, rules.scale, rules.upgrade);
    std::string name = upper(plane_type(f.plane).name) + "  " + speed_text(now, rules.scale, units);
    const std::string guns = guns_text(now, plane_type(f.plane).nation, units);
    if (name.size() + 2 + guns.size() <= 56) {
        name += "  " + guns;
    }
    text(r, o.x + 8.0f, o.y + 22.0f, name, kText);

    // The cursor.
    const SDL_FRect at = f.in_fits            ? fit_rect(view_w, view_h, f.fit)
                         : fitting_on_back(f) ? back_rect(view_w, view_h, f)
                                              : part_rect(view_w, view_h, fitting_row(f));
    SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
    SDL_RenderFillRect(r, &at);

    // What a part or zone has on it, by name: the factory part, or the fit chosen (owner,
    // 2026-12-06); ARMOUR, how many zones are armoured (#315).
    const auto on_it = [&](FitPart pt) {
        return pt == FitPart::Armour ? armour_summary(armour_zones(f.plane, fitted))
                                     : fit_name(f.plane, pt, fitted.at(pt));
    };
    // Left: the parts (or ARMOUR's zones), each with its fit; or, while picking a fit, the stats
    // with it.
    const float lx = o.x + 8.0f;
    if (!f.in_fits) {
        text(r, lx + 2.0f, o.y + kFitTop, f.in_zones ? "ARMOUR: ITS ZONES" : "PARTS", kDim);
        for (int row = 0; row < fitting_rows(f); ++row) {
            const SDL_FRect rc = part_rect(view_w, view_h, row);
            const FitPart pt = f.in_zones ? zone_part(row) : static_cast<FitPart>(row);
            const std::string label = part_name(pt);
            const bool on = row == fitting_row(f);
            text(r, rc.x + 2.0f, rc.y + 3.0f, label, on ? kTitle : kText);
            const std::size_t room =
                static_cast<std::size_t>(kFitLeftW / kGlyph) - label.size() - 2;
            right(r, rc.x + rc.w - 2.0f, rc.y + 3.0f, fit_to(on_it(pt), room), on ? kText : kDim);
        }
        const SDL_FRect back = back_rect(view_w, view_h, f);
        text(r, back.x + 2.0f, back.y + 3.0f, "BACK", fitting_on_back(f) ? kTitle : kText);
    } else {
        text(r, lx + 2.0f, o.y + kFitTop, "WITH THIS FIT", kDim);
        const StatLines was = stat_lines(f.plane, fitted, rules, units);
        // The fit on (an armour kit in every zone it covers).
        const Outfit next = fitting_preview(f, fitted);
        const StatLines with = stat_lines(f.plane, next, rules, units);
        float y = o.y + kFitTop + 14.0f;
        for (std::size_t i = 0; i < with.size() && i < was.size(); ++i) {
            const bool changed = with[i].value != was[i].value;
            text(r, lx + 2.0f, y, with[i].label, kDim);
            // A change on one line, units dropped: what's fitted now > with this fit. Too long
            // for the line, the new figure alone. Green if it's better, red if it's worse (owner,
            // 2026-12-07); a change that's neither (the same fire from other guns) stays plain.
            const std::string change = change_text(was[i].value, with[i].value);
            const std::size_t room =
                static_cast<std::size_t>(kFitLeftW / kGlyph) - with[i].label.size() - 1;
            const SDL_Color c = !changed                       ? kText
                                : with[i].score > was[i].score ? kGood
                                : with[i].score < was[i].score ? kWorse
                                                               : kText;
            right(r, lx + kFitLeftW - 2.0f, y,
                  changed && change.size() <= room ? change : with[i].value, c);
            y += kStatRowH;
        }
    }

    if (fitting_on_back(f)) {
        centred(r, view_w, o.y + kPanelH - 16.0f,
                ui::prompt(f.in_zones ? "UP: ZONES  ENTER OR ESC: PARTS"
                                      : "UP: PARTS  ENTER OR ESC: BACK"),
                kDim);
        return;
    }
    const float rx = o.x + kFitRightX;
    if (shown == FitPart::Armour) {
        // ARMOUR: its zones and what each has on (#315); Right or Enter goes in.
        text(r, rx + 2.0f, o.y + kFitTop, "ARMOUR: ITS ZONES", kDim);
        for (int z = 0; z < kArmourZones; ++z) {
            const SDL_FRect rc = fit_rect(view_w, view_h, z);
            const std::string label = part_name(zone_part(z));
            const std::size_t room =
                static_cast<std::size_t>(kFitRightW / kGlyph) - label.size() - 2;
            text(r, rc.x + 2.0f, rc.y + 3.0f, label, kText);
            right(r, rc.x + rc.w - 2.0f, rc.y + 3.0f, fit_to(on_it(zone_part(z)), room), kDim);
        }
        centred(r, view_w, o.y + kPanelH - 16.0f,
                ui::prompt("UP/DOWN: PART  RIGHT: ITS ZONES  ESC: BACK"), kDim);
        return;
    }
    // Right: the part's fits, then the highlighted fit's details.
    text(r, rx + 2.0f, o.y + kFitTop, std::string(part_name(shown)) + ": ITS FITS", kDim);
    const int steps = ladder_steps(f.plane, shown);
    // Least to most beneficial, the factory fit first (owner, 2026-12-07).
    for (int row = 0; row < steps; ++row) {
        const SDL_FRect rc = fit_rect(view_w, view_h, row);
        const int step = fit_step_at(f.plane, shown, row);
        const FitState state = state_of(step);
        SDL_Color c = kText;
        const std::string s = fit_status(f, step, state, price_of(f, step, rules), c);
        const std::size_t room = static_cast<std::size_t>(kFitRightW / kGlyph) - s.size() - 2;
        text(r, rc.x + 2.0f, rc.y + 3.0f, fit_to(fit_name(f.plane, shown, step), room),
             state == FitState::Locked ? kDim : kText);
        right(r, rc.x + rc.w - 2.0f, rc.y + 3.0f, s, c);
    }
    const SDL_FRect last = fit_rect(view_w, view_h, steps - 1);
    const SDL_FRect box{rx, last.y + last.h + 6.0f, kFitRightW, 0.0f};
    const int picked = fitting_step(f);
    const FitState state = state_of(picked);
    const auto chars = static_cast<std::size_t>((kFitRightW - 12.0f) / kGlyph);
    std::vector<std::pair<std::string, SDL_Color>> lines;
    for (const std::string& l : wrapped(fit_name(f.plane, shown, picked), chars)) {
        lines.emplace_back(l, kTitle);
    }
    for (const std::string& l : wrapped(fit_note(f.plane, shown, picked), chars)) {
        lines.emplace_back(l, kDim);
    }
    // An armour kit covering more than one zone says which: fitting it fills them all (#315).
    if (const ArmourStep* a = is_zone(shown) ? armour_step(f.plane, shown, picked) : nullptr;
        a != nullptr && std::popcount(a->covers) > 1) {
        std::string zones;
        for (int z = 0; z < kArmourZones; ++z) {
            if (((a->covers >> z) & 1) != 0) {
                zones += (zones.empty() ? "" : ", ") + std::string(part_name(zone_part(z)));
            }
        }
        for (const std::string& l : wrapped("COVERS " + zones, chars)) {
            lines.emplace_back(l, kText);
        }
    }
    for (const std::string& l : wrapped(
             ui::prompt(fit_action(f, picked, state, price_of(f, picked, rules), points)), chars)) {
        lines.emplace_back(l, f.confirm ? kWarn : kText);
    }
    const SDL_FRect frame{box.x, box.y, box.w, 8.0f + static_cast<float>(lines.size()) * 10.0f};
    SDL_SetRenderDrawColor(r, 80, 90, 104, 255);
    SDL_RenderRect(r, &frame);
    float y = frame.y + 5.0f;
    for (const auto& [l, c] : lines) {
        text(r, frame.x + 6.0f, y, l, c);
        y += 10.0f;
    }
    const char* prompt = nullptr;
    if (f.in_zones) {
        prompt = f.in_fits ? "UP/DOWN: FIT  LEFT: ZONES  ENTER: BUY OR FIT  ESC: ZONES"
                           : "UP/DOWN: ZONE  RIGHT: ITS FITS  LEFT OR ESC: PARTS";
    } else {
        prompt = f.in_fits ? "UP/DOWN: FIT  LEFT: PARTS  ENTER: BUY OR FIT  ESC: BACK"
                           : "UP/DOWN: PART  RIGHT: ITS FITS  ESC: BACK";
    }
    centred(r, view_w, o.y + kPanelH - 16.0f, ui::prompt(prompt), kDim);
}

bool fitting_hit(int view_w, int view_h, const Fitting& f, float x, float y, bool& in_fits,
                 int& index) {
    // On ARMOUR the right side lists its zones, not fits: a hit there is reported as one of its
    // rows (in_fits, the zone's index), for the front end to go in on that zone with a click.
    const bool zones_shown = fitting_part(f) == FitPart::Armour && !f.in_zones && !f.in_fits;
    const int rows = zones_shown ? kArmourZones : ladder_steps(f.plane, fitting_part(f));
    for (int row = 0; row < rows; ++row) {
        if (inside(fit_rect(view_w, view_h, row), x, y)) {
            in_fits = true;
            index = row;
            return true;
        }
    }
    if (inside(back_rect(view_w, view_h, f), x, y)) {
        in_fits = false;
        index = f.in_fits ? fitting_row(f) : fitting_rows(f);
        return true;
    }
    for (int row = 0; row < fitting_rows(f); ++row) {
        if (inside(part_rect(view_w, view_h, row), x, y)) {
            // Picking a fit, the left side is the stats: a click there goes back to the column.
            in_fits = false;
            index = f.in_fits ? fitting_row(f) : row;
            return true;
        }
    }
    return false;
}

void draw_summary(SDL_Renderer* r, const Summary& s, int view_w, float bottom) {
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
    // The paint looks unlocked this run (#290): "ACE ACHIEVED -" over "<LOOK> UNLOCKED".
    for (const std::string& u : s.unlocks) {
        const std::size_t dash = u.find(" - ");
        rows.emplace_back("", "");
        rows.emplace_back(dash == std::string::npos ? u : u.substr(0, dash + 2), "");
        if (dash != std::string::npos) {
            rows.emplace_back(u.substr(dash + 3), "");
        }
    }
    rows.emplace_back("", "");
    if (!s.stood_down) { // what you'd earned since your last landing is gone
        rows.emplace_back("NOT HOME: LOST", number(s.payout.points));
    }
    rows.emplace_back("LANDINGS", number(s.tally.landings));
    rows.emplace_back(s.kept ? "BANKED" : "WOULD BANK", number(s.tally.banked));
    if (s.kept) {
        rows.emplace_back(std::string(nation_adjective(s.nation)) + " POINTS",
                          number(s.points_now));
    }

    constexpr float kW = 340.0f;
    const float height = static_cast<float>(rows.size()) * 10.0f + 8.0f;
    const float x = std::floor((static_cast<float>(view_w) - kW) * 0.5f);
    const float y = std::max(2.0f, std::floor(bottom - height)); // the end menu is under it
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
