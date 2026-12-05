#include "core/menu.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include "core/dashboard.hpp"
#include "core/training.hpp"

namespace wof {
namespace {

// The next value of a small enum, going `dir` (+1 or -1) round and round.
template <typename E> [[nodiscard]] E cycled(E value, int count, int dir) noexcept {
    return static_cast<E>((static_cast<int>(value) + dir + count) % count);
}

// The planes training offers you, in order: every playable nation's line.
[[nodiscard]] std::vector<int> training_planes() {
    std::vector<int> out;
    for (const Nation n : kRosterNations) {
        for (const PlaneId id : fighter_line(n)) {
            out.push_back(static_cast<int>(id));
        }
    }
    return out;
}

// The value one step along `values` from `now` (from the first if it isn't there), going round.
[[nodiscard]] int stepped(const std::vector<int>& values, int now, int dir) noexcept {
    const auto n = static_cast<int>(values.size());
    if (n == 0) {
        return now;
    }
    int at = 0;
    for (int i = 0; i < n; ++i) {
        at = values[static_cast<std::size_t>(i)] == now ? i : at;
    }
    return values[static_cast<std::size_t>(((at + dir) % n + n) % n)];
}

// "Mixed" (-1) and then each of these planes.
[[nodiscard]] std::vector<int> mixed_or(const std::vector<PlaneId>& planes) {
    std::vector<int> out{-1};
    for (const PlaneId id : planes) {
        out.push_back(static_cast<int>(id));
    }
    return out;
}

void refresh_foes(Menu& m, const Settings& s) noexcept {
    m.foe_choice = range_foes(s.range, m.home).count > 1;
    // Training's upgrades page shows the range plane's rows; the shop's come with its labels
    // (fill_shop), for the plane you fly, so the base pages leave them be.
    if (m.page == MenuPage::Training || m.page == MenuPage::Upgrades) {
        m.rear_gunner = takes_rear_gunner(range_plane(s.range, m.home));
    }
}

// Whether a Training Options row shows.
[[nodiscard]] bool training_shown(const Menu& m, int item) noexcept {
    if (m.preflight && item <= kTrainUpgrades) {
        return false; // your plane and its upgrades were picked on the plane screen
    }
    return item != kTrainEnemyNation || m.foe_choice;
}

// A number from `lo` to `hi`, one step along, going round.
[[nodiscard]] int wrapped(int v, int lo, int hi, int dir) noexcept {
    const int span = hi - lo + 1;
    return lo + ((v - lo + dir) % span + span) % span;
}

// Changes a training row's value, if it has one.
[[nodiscard]] bool change_training(Menu& m, int row, int dir, Settings& s) {
    RangeSetup& r = s.range;
    const auto flip = [](bool& v) { v = !v; };
    switch (row) {
    case kTrainPlane:
        r.plane = stepped(training_planes(), static_cast<int>(range_plane(r, m.home)), dir);
        refresh_foes(m, s);
        return true;
    case kTrainFighters:
        r.fighters = wrapped(r.fighters, 0, kRangeMaxFighters, dir);
        return true;
    case kTrainEnemyNation: {
        const Foes foes = range_foes(r, m.home);
        std::vector<int> values{-1};
        for (int i = 0; i < foes.count; ++i) {
            values.push_back(static_cast<int>(foes.nations[static_cast<std::size_t>(i)]));
        }
        r.enemy_nation = stepped(values, r.enemy_nation, dir);
        // Their planes stay chosen only if the nation chosen has them.
        r.fighter_plane = range_choice(r.fighter_plane, range_fighters(r, m.home));
        r.bomber_plane = range_choice(r.bomber_plane, range_bombers(r, m.home));
        return true;
    }
    case kTrainFighterPlane: {
        const std::vector<PlaneId> offered = range_fighters(r, m.home);
        r.fighter_plane = stepped(mixed_or(offered), range_choice(r.fighter_plane, offered), dir);
        return true;
    }
    case kTrainBomberPlane: {
        const std::vector<PlaneId> offered = range_bombers(r, m.home);
        r.bomber_plane = stepped(mixed_or(offered), range_choice(r.bomber_plane, offered), dir);
        return true;
    }
    case kTrainStyle:
        r.style = wrapped(r.style, -1, 2, dir);
        return true;
    case kTrainSkill:
        r.skill = wrapped(r.skill, 0, kRangeSkills - 1, dir);
        return true;
    case kTrainShooting:
        flip(r.shooting);
        return true;
    case kTrainBombers:
        r.bombers = wrapped(r.bombers, 0, kRangeMaxBombers, dir);
        return true;
    case kTrainEscorts:
        flip(r.escorts);
        return true;
    case kTrainFlak:
        r.flak = wrapped(r.flak, 0, kRangeFlakKinds - 1, dir);
        return true;
    case kTrainDrones:
        flip(r.drones);
        return true;
    case kTrainGround:
        flip(r.ground_targets);
        return true;
    case kTrainDamage:
        flip(r.damage);
        return true;
    case kTrainSupplies:
        flip(r.unlimited);
        return true;
    default:
        return false;
    }
}

void show(Menu& m, MenuPage page, int row) noexcept {
    m.page = page;
    m.row = row;
    m.slot = 0;
    m.capturing = false;
}

// Changes the value on an Options row, if it has one.
[[nodiscard]] bool change(int row, int dir, Settings& s) noexcept {
    switch (row) {
    case kOptionsAutoLevel:
        s.auto_level = cycled(s.auto_level, kAutoLevels, dir);
        return true;
    case kOptionsYourAim:
        s.your_aim = cycled(s.your_aim, kHeightRules, dir);
        return true;
    case kOptionsEnemyAim:
        s.enemy_aim = cycled(s.enemy_aim, kHeightRules, dir);
        return true;
    case kOptionsCollisions:
        s.collisions = !s.collisions;
        return true;
    case kOptionsTargeting:
        s.targeting = !s.targeting;
        return true;
    case kOptionsAutoTargeting:
        if (!s.targeting) {
            return false; // it needs the gauge: your choice is kept for when that is on
        }
        s.auto_targeting = cycled(s.auto_targeting, kAutoTargetings, dir);
        return true;
    case kOptionsCockpit:
        s.cockpit = cycled(s.cockpit, kCockpitModes, dir);
        return true;
    default:
        return false;
    }
}

// Changes the value on a Display row, if it has one.
[[nodiscard]] bool change_display(int row, int dir, Settings& s) noexcept {
    switch (row) {
    case kDisplayZoom:
        s.zoom = cycled(s.zoom, kZooms, dir);
        return true;
    case kDisplayFullscreen:
        s.fullscreen = !s.fullscreen;
        return true;
    case kDisplayUnits:
        s.units = cycled(s.units, kUnits, dir);
        return true;
    case kDisplayFps:
        s.show_fps = !s.show_fps;
        return true;
    case kDisplayVsync:
        s.vsync = !s.vsync;
        return true;
    case kDisplayWag:
        s.needle_wag = !s.needle_wag;
        return true;
    default:
        return false;
    }
}

[[nodiscard]] MenuAction close(Menu& m, MenuAction action) noexcept {
    show(m, MenuPage::Closed, 0);
    return action;
}

// Back from the options: to whatever opened them (the title, the end menu or the pause page).
[[nodiscard]] MenuAction leave_options(Menu& m) noexcept {
    if (m.from_title) {
        return close(m, MenuAction::Resume);
    }
    if (m.from_end) {
        show(m, MenuPage::End, end_row(m.end_hangar, EndItem::Options));
    } else {
        show(m, MenuPage::Pause, pause_row(m.training, PauseItem::Options));
    }
    return MenuAction::None;
}

[[nodiscard]] MenuAction select(Menu& m, Settings& s) {
    switch (m.page) {
    case MenuPage::Pause:
        switch (pause_item(m.training, m.row)) {
        case PauseItem::MainMenu:
            if (!m.training && !m.confirm_main) {
                m.confirm_main = true; // the run's points are lost: press again
                return MenuAction::None;
            }
            return close(m, MenuAction::MainMenu);
        case PauseItem::Resume:
            return close(m, MenuAction::Resume);
        case PauseItem::Restart:
            return close(m, MenuAction::Restart);
        case PauseItem::Setup:
            m.preflight = false;
            show(m, MenuPage::Training, 0);
            return MenuAction::None;
        case PauseItem::Options:
            show(m, MenuPage::Options, 0);
            return MenuAction::None;
        case PauseItem::Leave:
            return close(m, MenuAction::LeaveTraining);
        case PauseItem::Quit:
            return MenuAction::Quit;
        }
        return MenuAction::None;
    case MenuPage::Training: {
        const int item = training_item(m, m.row);
        if (item == kTrainUpgrades) {
            if (!plane_type(range_plane(s.range, m.home)).secret) { // it takes none
                show(m, MenuPage::Upgrades, 0);
            }
        } else if (item == kTrainFly) {
            return close(m, m.preflight ? MenuAction::StartTraining : MenuAction::Resume);
        } else if (item == kTrainBack) {
            if (m.preflight) {
                return close(m, MenuAction::LeaveTraining);
            }
            show(m, MenuPage::Pause, pause_row(true, PauseItem::Setup));
        } else if (change_training(m, item, 1, s)) {
            return MenuAction::SettingsChanged;
        }
        return MenuAction::None;
    }
    case MenuPage::Upgrades:
        if (m.row == upgrades_back(m.rear_gunner)) {
            show(m, MenuPage::Training, kTrainUpgrades);
            return MenuAction::None;
        }
        s.range.upgrades = cycle_row(s.range.upgrades, m.row, 1);
        return MenuAction::SettingsChanged;
    case MenuPage::Options:
        if (m.row == kOptionsControls) {
            show(m, MenuPage::Controls, 0);
        } else if (m.row == kOptionsDisplay) {
            show(m, MenuPage::Display, 0);
        } else if (m.row == kOptionsBack) {
            return leave_options(m);
        } else if (change(m.row, 1, s)) {
            return MenuAction::SettingsChanged;
        }
        return MenuAction::None;
    case MenuPage::Display:
        if (m.row == kDisplayBack) {
            show(m, MenuPage::Options, kOptionsDisplay);
        } else if (change_display(m.row, 1, s)) {
            return MenuAction::SettingsChanged;
        }
        return MenuAction::None;
    case MenuPage::Base:
        if (m.row == kBaseTakeOff) {
            return close(m, MenuAction::TakeOff);
        }
        if (m.training) {
            return close(m, MenuAction::LeaveTraining);
        }
        if (m.row == kBaseShop) {
            if (!m.sos_landing) {
                show(m, MenuPage::Shop, 0);
            }
            return MenuAction::None;
        }
        return close(m, MenuAction::StandDown);
    case MenuPage::Shop:
        if (m.row == upgrades_back(m.rear_gunner)) {
            show(m, MenuPage::Base, kBaseShop);
            return MenuAction::None;
        }
        return MenuAction::Buy;
    case MenuPage::Controls:
        if (m.row == kControlsReset) {
            s.keys = default_keys();
            return MenuAction::SettingsChanged;
        }
        if (m.row == kControlsBack) {
            show(m, MenuPage::Options, kOptionsControls);
        } else {
            m.capturing = true;
        }
        return MenuAction::None;
    case MenuPage::End:
        switch (end_item(m.end_hangar, m.row)) {
        case EndItem::FlyAgain:
            return close(m, MenuAction::Restart);
        case EndItem::Hangar:
            return close(m, MenuAction::Hangar);
        case EndItem::Options:
            show(m, MenuPage::Options, 0); // Back comes back here (from_end)
            return MenuAction::None;
        case EndItem::MainMenu:
            return close(m, MenuAction::MainMenu); // the run is over: nothing left to lose
        case EndItem::Quit:
            return MenuAction::Quit;
        }
        return MenuAction::None;
    case MenuPage::Closed:
        break;
    }
    return MenuAction::None;
}

[[nodiscard]] MenuAction back(Menu& m) noexcept {
    switch (m.page) {
    case MenuPage::Pause:
        return close(m, MenuAction::Resume);
    case MenuPage::Options:
        return leave_options(m);
    case MenuPage::Training:
        if (m.preflight) {
            return close(m, MenuAction::LeaveTraining);
        }
        show(m, MenuPage::Pause, pause_row(true, PauseItem::Setup));
        break;
    case MenuPage::Upgrades:
        show(m, MenuPage::Training, kTrainUpgrades);
        break;
    case MenuPage::Display:
        show(m, MenuPage::Options, kOptionsDisplay);
        break;
    case MenuPage::Controls:
        show(m, MenuPage::Options, kOptionsControls);
        break;
    case MenuPage::Shop:
        show(m, MenuPage::Base, kBaseShop);
        break;
    case MenuPage::Base:
        break; // choose one: take off, or end it
    case MenuPage::End:
        break; // the end screen itself: Esc does nothing (#234)
    case MenuPage::Closed:
        break;
    }
    return MenuAction::None;
}

} // namespace

PauseItem pause_item(bool training, int row) noexcept {
    constexpr std::array<PauseItem, 5> kMission = {PauseItem::Resume, PauseItem::Restart,
                                                   PauseItem::Options, PauseItem::MainMenu,
                                                   PauseItem::Quit};
    constexpr std::array<PauseItem, 7> kRange = {
        PauseItem::Resume, PauseItem::Restart,  PauseItem::Setup, PauseItem::Options,
        PauseItem::Leave,  PauseItem::MainMenu, PauseItem::Quit};
    const auto i = static_cast<std::size_t>(row < 0 ? 0 : row);
    if (training) {
        return kRange[i < kRange.size() ? i : kRange.size() - 1];
    }
    return kMission[i < kMission.size() ? i : kMission.size() - 1];
}

int pause_row(bool training, PauseItem item) noexcept {
    for (int row = 0; row < menu_rows(MenuPage::Pause, training); ++row) {
        if (pause_item(training, row) == item) {
            return row;
        }
    }
    return 0;
}

namespace {

[[nodiscard]] int rows_of(MenuPage page, bool training, bool preflight, bool foe_choice,
                          bool end_hangar, bool rear_gunner) noexcept {
    switch (page) {
    case MenuPage::Pause:
        return training ? 7 : static_cast<int>(kPauseRows);
    case MenuPage::Training:
        return static_cast<int>(kTrainRows) - (preflight ? 2 : 0) - (foe_choice ? 0 : 1);
    case MenuPage::Upgrades:
        return upgrades_back(rear_gunner) + 1;
    case MenuPage::Options:
        return kOptionsRows;
    case MenuPage::Controls:
        return kControlsRows;
    case MenuPage::Display:
        return kDisplayRows;
    case MenuPage::Base:
        return training ? 2 : static_cast<int>(kBaseRows);
    case MenuPage::Shop:
        return upgrades_back(rear_gunner) + 1;
    case MenuPage::End:
        return end_hangar ? 5 : 4;
    case MenuPage::Closed:
        break;
    }
    return 0;
}

// The end menu (#234): as wide as the summary above it, with tighter rows, at the foot of the play
// area (the view above the dashboard), and its panel 6 px round the rows.
constexpr float kEndW = 324.0f;
constexpr float kEndRowH = 12.0f;
constexpr float kEndPad = 6.0f;

[[nodiscard]] MenuLayout layout_of(MenuPage page, int view_w, int view_h, int rows) noexcept {
    MenuLayout l;
    if (page == MenuPage::End) {
        l.w = kEndW;
        l.row_h = kEndRowH;
        l.x = static_cast<float>((view_w - static_cast<int>(l.w)) / 2);
        const int play_h = std::max(60, view_h - kPanelH);
        l.y = static_cast<float>(play_h) - static_cast<float>(rows) * l.row_h - kEndPad - 2.0f;
        return l;
    }
    l.w = page == MenuPage::Controls || page == MenuPage::Training || page == MenuPage::Shop
              ? 340.0f
              : 280.0f;
    if (page == MenuPage::Training) {
        l.row_h = 12.0f; // up to eighteen rows
    } else if (page == MenuPage::Controls) {
        l.row_h = 11.0f; // nineteen
    }
    l.x = static_cast<float>((view_w - static_cast<int>(l.w)) / 2);
    const float rows_h = static_cast<float>(rows) * l.row_h;
    // Centred, a little low to leave room for the title above (less so for the tall pages).
    const int low = page == MenuPage::Controls ? 4 : page == MenuPage::Training ? 3 : 8;
    l.y = static_cast<float>((view_h - static_cast<int>(rows_h)) / 2 + low);
    if (page == MenuPage::Base) {
        l.y += 30.0f; // room for the sortie's report above
    }
    l.slot_w = 90.0f;
    l.slot_x = {l.x + l.w - 2.0f * l.slot_w - 8.0f, l.x + l.w - l.slot_w - 4.0f};
    return l;
}

[[nodiscard]] MenuHit hit_of(MenuPage page, const MenuLayout& l, int rows, float px,
                             float py) noexcept {
    MenuHit hit;
    if (px < l.x || px >= l.x + l.w || py < l.y) {
        return hit;
    }
    const auto row = static_cast<int>((py - l.y) / l.row_h);
    if (row >= rows) {
        return hit;
    }
    hit.row = row;
    hit.slot = page == MenuPage::Controls && px >= l.slot_x[1] ? 1 : 0;
    return hit;
}

} // namespace

EndItem end_item(bool hangar, int row) noexcept {
    constexpr std::array<EndItem, 5> kAll = {EndItem::FlyAgain, EndItem::Hangar, EndItem::Options,
                                             EndItem::MainMenu, EndItem::Quit};
    constexpr std::array<EndItem, 4> kNoHangar = {EndItem::FlyAgain, EndItem::Options,
                                                  EndItem::MainMenu, EndItem::Quit};
    const auto i = static_cast<std::size_t>(row < 0 ? 0 : row);
    if (hangar) {
        return kAll[i < kAll.size() ? i : kAll.size() - 1];
    }
    return kNoHangar[i < kNoHangar.size() ? i : kNoHangar.size() - 1];
}

int end_row(bool hangar, EndItem item) noexcept {
    for (int row = 0; row < rows_of(MenuPage::End, false, false, false, hangar, false); ++row) {
        if (end_item(hangar, row) == item) {
            return row;
        }
    }
    return 0;
}

// The end menu's rows depend on the Menu (end_hangar): it takes the Menu overloads below. Asked by
// page alone, it has Hangar.
int menu_rows(MenuPage page, bool training, bool preflight, bool foe_choice,
              bool rear_gunner) noexcept {
    return rows_of(page, training, preflight, foe_choice, true, rear_gunner);
}

int menu_rows(const Menu& m) noexcept {
    return rows_of(m.page, m.training, m.preflight, m.foe_choice, m.end_hangar, m.rear_gunner);
}

void open_menu(Menu& m) noexcept {
    m.confirm_main = false;
    m.from_title = false;
    m.from_end = false;
    show(m, MenuPage::Pause, kPauseResume);
}

bool can_pause(const Body& me) noexcept {
    return in_the_fight(me); // flying and not going down
}

void open_end(Menu& m, bool hangar) noexcept {
    m.end_hangar = hangar;
    m.from_end = true;
    m.from_title = false;
    m.confirm_main = false;
    m.shop_confirm = -1;
    show(m, MenuPage::End, 0);
}

void open_base(Menu& m, bool sos_landing) {
    m.sos_landing = sos_landing;
    m.shop_confirm = -1;
    m.confirm_main = false;
    m.from_title = false;
    m.from_end = false;
    show(m, MenuPage::Base, kBaseTakeOff);
}

void open_options(Menu& m) noexcept {
    m.from_title = true;
    m.from_end = false;
    m.training = false;
    show(m, MenuPage::Options, kOptionsControls);
}

int training_item(const Menu& m, int row) noexcept {
    int line = -1;
    for (int item = 0; item < kTrainRows; ++item) {
        if (training_shown(m, item) && ++line == row) {
            return item;
        }
    }
    return kTrainBack;
}

int training_line(const Menu& m, int item) noexcept {
    int line = 0;
    for (int i = 0; i < item; ++i) {
        line += training_shown(m, i) ? 1 : 0;
    }
    return line;
}

void open_training(Menu& m, Nation home, const RangeSetup& range) noexcept {
    m.home = home;
    m.preflight = true;
    m.from_title = false;
    m.from_end = false;
    m.foe_choice = range_foes(range, home).count > 1;
    show(m, MenuPage::Training, 0); // on the first setting: it's the setup, not a step to fly
}

MenuAction menu_input(Menu& m, MenuInput in, Settings& s) {
    refresh_foes(m, s);
    const int rows = menu_rows(m);
    if (rows == 0) {
        return MenuAction::None;
    }
    const bool on_action = m.page == MenuPage::Controls && m.row < static_cast<int>(kActions);
    const auto action = static_cast<Action>(m.row);
    if (m.capturing) {
        if (in == MenuInput::Back) {
            m.capturing = false;
        } else if (in == MenuInput::Clear) {
            clear_key(s.keys, action, m.slot);
            m.capturing = false;
            return MenuAction::SettingsChanged;
        }
        return MenuAction::None;
    }
    switch (in) {
    case MenuInput::Up:
        m.row = (m.row + rows - 1) % rows;
        m.confirm_main = false;
        m.shop_confirm = -1;
        break;
    case MenuInput::Down:
        m.row = (m.row + 1) % rows;
        m.confirm_main = false;
        m.shop_confirm = -1;
        break;
    case MenuInput::Left:
    case MenuInput::Right: {
        if (m.page == MenuPage::Controls) {
            m.slot = in == MenuInput::Left ? 0 : 1;
        } else if (m.page == MenuPage::Options &&
                   change(m.row, in == MenuInput::Left ? -1 : 1, s)) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Display &&
                   change_display(m.row, in == MenuInput::Left ? -1 : 1, s)) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Training &&
                   change_training(m, training_item(m, m.row), in == MenuInput::Left ? -1 : 1, s)) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Upgrades && m.row < upgrades_back(m.rear_gunner)) {
            s.range.upgrades = cycle_row(s.range.upgrades, m.row, in == MenuInput::Left ? -1 : 1);
            return MenuAction::SettingsChanged;
        }
        break;
    }
    case MenuInput::Select:
        return select(m, s);
    case MenuInput::Back:
        return back(m);
    case MenuInput::Clear:
        if (on_action) {
            clear_key(s.keys, action, m.slot);
            return MenuAction::SettingsChanged;
        }
        break;
    }
    return MenuAction::None;
}

MenuAction menu_key(Menu& m, int scancode, Settings& s) {
    if (!m.capturing) {
        return MenuAction::None;
    }
    if (scancode == kScanEscape) {
        return menu_input(m, MenuInput::Back, s);
    }
    if (scancode == kScanDelete) {
        return menu_input(m, MenuInput::Clear, s);
    }
    if (!bind_key(s.keys, static_cast<Action>(m.row), m.slot, scancode)) {
        return MenuAction::None; // reserved: keep waiting
    }
    m.capturing = false;
    return MenuAction::SettingsChanged;
}

void menu_hover(Menu& m, int row, int slot) noexcept {
    if (m.capturing || row < 0 || row >= menu_rows(m)) {
        return;
    }
    if (row != m.row) {
        m.confirm_main = false;
        m.shop_confirm = -1;
    }
    m.row = row;
    m.slot = slot;
}

MenuAction menu_click(Menu& m, int row, int slot, Settings& s, int dir) {
    refresh_foes(m, s);
    if (row < 0 || row >= menu_rows(m)) {
        return MenuAction::None;
    }
    m.capturing = false;
    menu_hover(m, row, slot);
    if (dir < 0 && (m.page == MenuPage::Options || m.page == MenuPage::Display ||
                    m.page == MenuPage::Training || m.page == MenuPage::Upgrades)) {
        return menu_input(m, MenuInput::Left, s); // the "<": the value before
    }
    return select(m, s);
}

int arrow_dir(const MenuLayout& l, int value_chars, float px) noexcept {
    constexpr float kChar = 8.0f;
    if (value_chars <= 0) {
        return 1;
    }
    // "< " and " >" round the value, 6 px in from the row's end (the front end draws it so).
    const float left = l.x + l.w - static_cast<float>(value_chars + 4) * kChar - 6.0f;
    return px >= left - kChar && px < left + 2.0f * kChar ? -1 : 1;
}

MenuLayout menu_layout(MenuPage page, int view_w, int view_h, bool training, bool preflight,
                       bool foe_choice, bool rear_gunner) noexcept {
    return layout_of(page, view_w, view_h,
                     menu_rows(page, training, preflight, foe_choice, rear_gunner));
}

MenuLayout menu_layout(const Menu& m, int view_w, int view_h) noexcept {
    return layout_of(m.page, view_w, view_h, menu_rows(m));
}

MenuHit menu_hit(MenuPage page, int view_w, int view_h, float px, float py, bool training,
                 bool preflight, bool foe_choice, bool rear_gunner) noexcept {
    const int rows = menu_rows(page, training, preflight, foe_choice, rear_gunner);
    return hit_of(page, layout_of(page, view_w, view_h, rows), rows, px, py);
}

MenuHit menu_hit(const Menu& m, int view_w, int view_h, float px, float py) noexcept {
    const int rows = menu_rows(m);
    return hit_of(m.page, layout_of(m.page, view_w, view_h, rows), rows, px, py);
}

float end_menu_top(const Menu& m, int view_h) noexcept {
    const int rows =
        rows_of(MenuPage::End, m.training, m.preflight, m.foe_choice, m.end_hangar, false);
    return layout_of(MenuPage::End, 0, view_h, rows).y - kEndPad;
}

} // namespace wof
