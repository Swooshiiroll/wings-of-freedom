#include "core/menu.hpp"

#include <algorithm>
#include <array>
#include <cmath>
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

// The planes training offers you, in order: every playable nation's line; inside a save (`own`,
// #310), only the planes it owns.
[[nodiscard]] std::vector<int> training_planes(const Progress* own) {
    std::vector<int> out;
    for (const Nation n : kRosterNations) {
        const FighterLine line = fighter_line(n);
        for (std::size_t step = 0; step < line.size(); ++step) {
            if (own == nullptr ||
                own->nations[static_cast<std::size_t>(nation_slot(n))].planes[step].owned) {
                out.push_back(static_cast<int>(line[step]));
            }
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
}

// Whether a Training Options row shows.
[[nodiscard]] bool training_shown(const Menu& m, int item) noexcept {
    if (m.preflight && item <= kTrainUpgrades) {
        return false; // your plane and its upgrades were picked on the plane screen
    }
    if (!kBombersInGame &&
        (item == kTrainBombers || item == kTrainBomberPlane || item == kTrainEscorts)) {
        return false; // bombers are out for now (#283)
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
        r.plane = stepped(training_planes(m.own), static_cast<int>(range_plane(r, m.home)), dir);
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
        if (kBombersInGame) { // while they're out (#283), a saved bomber choice is kept as it is
            r.bomber_plane = range_choice(r.bomber_plane, range_bombers(r, m.home));
        }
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
    m.on_tabs = false;
}

// Whether a page is one of the Controls page's tabs (#358).
[[nodiscard]] bool tabbed(MenuPage page) noexcept {
    return page == MenuPage::Controls || page == MenuPage::Controller;
}

// Changes the value on a Controller row, if it has one.
[[nodiscard]] bool change_pad(Menu& m, int row, int dir, Settings& s) {
    switch (row) {
    case kPadRow: {
        const int n = static_cast<int>(m.pads.size());
        if (n < 2) {
            return false;
        }
        m.pad = (m.pad + dir + n) % n;
        s.pad.name = m.pads[static_cast<std::size_t>(m.pad)];
        return true;
    }
    case kPadLayout:
        s.pad.layout = cycled(s.pad.layout, kStickLayouts, dir);
        return true;
    case kPadInvert:
        s.pad.invert = !s.pad.invert;
        return true;
    case kPadDeadZone:
        s.pad.dead_zone = cycled(s.pad.dead_zone, kDeadZones, dir);
        return true;
    case kPadResponse:
        s.pad.response = cycled(s.pad.response, 2, dir);
        return true;
    case kPadCombined:
        s.combined_fire = !s.combined_fire;
        return true;
    default:
        return false;
    }
}

[[nodiscard]] bool pad_action_row(int row) noexcept {
    return row >= kPadFirstAction && row < kPadReset;
}

[[nodiscard]] Action pad_row_action(int row) noexcept {
    return kPadActions[static_cast<std::size_t>(row - kPadFirstAction)];
}

// Changes the value on a Gameplay settings row, if it has one (#358). With your pad connected
// (`pad`), the auto-leveling row changes the pad's choice, Joystick Relative among them (#325).
[[nodiscard]] bool change(int row, int dir, Settings& s, bool pad) noexcept {
    switch (row) {
    case kGameplayAutoLevel:
        if (pad) {
            s.pad_level = cycled(s.pad_level, kPadAutoLevels, dir);
        } else {
            s.auto_level = cycled(s.auto_level, kAutoLevels, dir);
        }
        return true;
    case kGameplayAim:
        s.your_aim = cycled(s.your_aim, kHeightRules, dir);
        return true;
    case kGameplayTargeting:
        s.targeting = !s.targeting;
        return true;
    case kGameplayAssistance:
        if (!s.targeting) {
            return false; // it needs the gauge: your choice is kept for when that is on
        }
        s.auto_targeting = cycled(s.auto_targeting, kAutoTargetings, dir);
        return true;
    case kGameplayCockpit:
        s.cockpit = cycled(s.cockpit, kCockpitModes, dir);
        return true;
    case kGameplayTips:
        s.nav_tips = !s.nav_tips;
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

// Changes the value on an Audio row (AudioRow), if it has one (#210). A volume steps along its bar
// and stops at either end; while muted, or greyed until its sounds land, it stays put.
[[nodiscard]] bool change_audio(int item, int dir, Settings& s) noexcept {
    if (audio_volume(item)) {
        if (s.mute || audio_coming(item)) {
            return false;
        }
        int& v = item == kAudioMaster       ? s.master_volume
                 : item == kAudioEffects    ? s.effects_volume
                 : item == kAudioEngines    ? s.engines_volume
                 : item == kAudioGuns       ? s.guns_volume
                 : item == kAudioExplosions ? s.explosions_volume
                 : item == kAudioWindCues   ? s.wind_cues_volume
                                            : s.music_volume;
        const int next = std::clamp(v + dir * kVolumeStep, 0, kVolumeMax);
        if (next == v) {
            return false;
        }
        v = next;
        return true;
    }
    if (item == kAudioMode) { // two values: either way flips it
        s.sound_mode =
            s.sound_mode == SoundMode::Arcade ? SoundMode::Simulation : SoundMode::Arcade;
        return true;
    }
    if (item == kAudioMute) {
        s.mute = !s.mute;
        return true;
    }
    if (item == kAudioBackground) {
        s.quiet_in_background = !s.quiet_in_background;
        return true;
    }
    return false;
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
        show(m, MenuPage::Pause, pause_row(m.training, PauseItem::Options, m.network));
    }
    return MenuAction::None;
}

[[nodiscard]] MenuAction select(Menu& m, Settings& s) {
    switch (m.page) {
    case MenuPage::Pause:
        switch (pause_item(m.training, m.row, m.network)) {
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
        case PauseItem::Players:
            return MenuAction::Players; // the PLAYERS page, over the battle and this menu
        }
        return MenuAction::None;
    case MenuPage::Training: {
        const int item = training_item(m, m.row);
        if (item == kTrainUpgrades) {
            if (!plane_type(range_plane(s.range, m.home)).secret) { // it takes none
                return MenuAction::Fit;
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
    case MenuPage::Options:
        if (m.row == kOptionsDisplay) {
            show(m, MenuPage::Display, 0);
        } else if (m.row == kOptionsAudio) {
            show(m, MenuPage::Audio, 0);
        } else if (m.row == kOptionsControls) {
            // On the tab of the device used last (owner, 2026-12-13, #358).
            show(m, m.pad_last ? MenuPage::Controller : MenuPage::Controls, 0);
        } else if (m.row == kOptionsGameplay) {
            show(m, MenuPage::Gameplay, 0);
        } else if (m.row == kOptionsBack) {
            return leave_options(m);
        }
        return MenuAction::None;
    case MenuPage::Audio: {
        const int item = audio_item(m, m.row);
        if (item == kAudioBoard) {
            return MenuAction::SoundBoard;
        }
        if (item == kAudioBack) {
            show(m, MenuPage::Options, kOptionsAudio);
        } else if (change_audio(item, 1, s)) {
            return MenuAction::SettingsChanged;
        }
        return MenuAction::None;
    }
    case MenuPage::Gameplay:
        if (m.row == kGameplayBack) {
            show(m, MenuPage::Options, kOptionsGameplay);
        } else if (change(m.row, 1, s, !m.pads.empty())) {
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
            return m.sos_landing || m.secret_plane ? MenuAction::None : MenuAction::Fit;
        }
        return close(m, MenuAction::StandDown);
    case MenuPage::Controls:
        if (m.row == kControlsCombined) {
            s.combined_fire = !s.combined_fire;
            return MenuAction::SettingsChanged;
        }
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
    case MenuPage::Controller:
        if (m.row == kPadReset) {
            s.pad.buttons = default_pad_buttons();
            return MenuAction::SettingsChanged;
        }
        if (m.row == kPadBack) {
            show(m, MenuPage::Options, kOptionsControls);
        } else if (pad_action_row(m.row)) {
            m.capturing = true;
        } else if (change_pad(m, m.row, 1, s)) {
            return MenuAction::SettingsChanged;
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
    case MenuPage::Display:
        show(m, MenuPage::Options, kOptionsDisplay);
        break;
    case MenuPage::Audio:
        show(m, MenuPage::Options, kOptionsAudio);
        break;
    case MenuPage::Gameplay:
        show(m, MenuPage::Options, kOptionsGameplay);
        break;
    case MenuPage::Controls:
    case MenuPage::Controller:
        show(m, MenuPage::Options, kOptionsControls); // either tab (#358)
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

PauseItem pause_item(bool training, int row, int network) noexcept {
    constexpr std::array<PauseItem, 5> kMission = {PauseItem::Resume, PauseItem::Restart,
                                                   PauseItem::Options, PauseItem::MainMenu,
                                                   PauseItem::Quit};
    constexpr std::array<PauseItem, 7> kRange = {
        PauseItem::Resume, PauseItem::Restart,  PauseItem::Setup, PauseItem::Options,
        PauseItem::Leave,  PauseItem::MainMenu, PauseItem::Quit};
    // A network game can't start over (#338 PR 7); its host can send players away.
    constexpr std::array<PauseItem, 4> kPlayer = {PauseItem::Resume, PauseItem::Options,
                                                  PauseItem::MainMenu, PauseItem::Quit};
    constexpr std::array<PauseItem, 5> kHost = {PauseItem::Resume, PauseItem::Players,
                                                PauseItem::Options, PauseItem::MainMenu,
                                                PauseItem::Quit};
    const auto i = static_cast<std::size_t>(row < 0 ? 0 : row);
    const auto pick = [i](const auto& items) { return items[std::min(i, items.size() - 1)]; };
    if (training) {
        return pick(kRange);
    }
    return network == 2 ? pick(kHost) : network == 1 ? pick(kPlayer) : pick(kMission);
}

int pause_row(bool training, PauseItem item, int network) noexcept {
    Menu m;
    m.page = MenuPage::Pause;
    m.training = training;
    m.network = network;
    for (int row = 0; row < menu_rows(m); ++row) {
        if (pause_item(training, row, network) == item) {
            return row;
        }
    }
    return 0;
}

namespace {

// `board`: a test build's Audio page, with the Sound Board row.
[[nodiscard]] int rows_of(MenuPage page, bool training, bool preflight, bool foe_choice,
                          bool end_hangar, int network = 0, bool board = false) noexcept {
    switch (page) {
    case MenuPage::Audio:
        return static_cast<int>(kAudioRows) - (board ? 0 : 1);
    case MenuPage::Pause:
        // A network game: no Restart (#338 PR 7); the host's has Players in its place.
        return training ? 7 : network == 1 ? 4 : static_cast<int>(kPauseRows);
    case MenuPage::Training:
        return static_cast<int>(kTrainRows) - (preflight ? 2 : 0) - (foe_choice ? 0 : 1) -
               (kBombersInGame ? 0 : 3); // the bomber rows, out for now (#283)
    case MenuPage::Options:
        return kOptionsRows;
    case MenuPage::Controls:
        return kControlsRows;
    case MenuPage::Controller:
        return kPadRows;
    case MenuPage::Display:
        return kDisplayRows;
    case MenuPage::Gameplay:
        return kGameplayRows;
    case MenuPage::Base:
        return training ? 2 : static_cast<int>(kBaseRows);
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
    if (page == MenuPage::Controller) {
        // A list down the left, with the pad's picture beside it (game/pad_view.hpp).
        l.x = 10.0f + static_cast<float>(std::max(0, view_w - 480) / 2);
        l.y = static_cast<float>(std::max(0, view_h - 270) / 2) + 25.0f;
        l.w = 212.0f;
        l.row_h = 11.0f;
        return l;
    }
    l.w = page == MenuPage::Controls ? 400.0f : page == MenuPage::Training ? 340.0f : 280.0f;
    if (page == MenuPage::Training) {
        l.row_h = 12.0f; // up to eighteen rows
    } else if (page == MenuPage::Controls) {
        l.row_h = 9.0f; // twenty-two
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
    for (int row = 0; row < rows_of(MenuPage::End, false, false, false, hangar); ++row) {
        if (end_item(hangar, row) == item) {
            return row;
        }
    }
    return 0;
}

// The end menu's rows depend on the Menu (end_hangar): it takes the Menu overloads below. Asked by
// page alone, it has Hangar.
int menu_rows(MenuPage page, bool training, bool preflight, bool foe_choice) noexcept {
    return rows_of(page, training, preflight, foe_choice, true);
}

int menu_rows(const Menu& m) noexcept {
    return rows_of(m.page, m.training, m.preflight, m.foe_choice, m.end_hangar, m.network,
                   m.test_build);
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
    show(m, MenuPage::End, 0);
}

void open_base(Menu& m, bool sos_landing, bool secret) {
    m.sos_landing = sos_landing;
    m.secret_plane = secret;
    m.confirm_main = false;
    m.from_title = false;
    m.from_end = false;
    show(m, MenuPage::Base, kBaseTakeOff);
}

void open_options(Menu& m) noexcept {
    m.from_title = true;
    m.from_end = false;
    m.training = false;
    show(m, MenuPage::Options, kOptionsDisplay);
}

int audio_item(const Menu& m, int row) noexcept {
    return !m.test_build && row >= kAudioBoard ? row + 1 : row; // no Sound Board: Back moves up
}

int audio_line(const Menu& m, int item) noexcept {
    return !m.test_build && item > kAudioBoard ? item - 1 : item;
}

bool audio_volume(int item) noexcept {
    return item == kAudioMaster || item == kAudioEffects || item == kAudioMusic ||
           (item >= kAudioEngines && item <= kAudioWindCues);
}

bool audio_coming(int item) noexcept {
    // Explosions come with #409, Wind & Cues with #410: each phase drops its row from here, as
    // Guns did with #408.
    return item == kAudioExplosions || item == kAudioWindCues;
}

bool volume_held(const Settings& s, int item) noexcept {
    return s.mute && audio_volume(item);
}

std::optional<ControlsTab> controls_tab(const Menu& m) noexcept {
    if (m.page == MenuPage::Controls) {
        return ControlsTab::Keyboard;
    }
    if (m.page == MenuPage::Controller) {
        return ControlsTab::Controller;
    }
    return std::nullopt;
}

void menu_tab(Menu& m, ControlsTab tab, bool onto_tabs) noexcept {
    if (!tabbed(m.page)) {
        return;
    }
    const bool tabs = m.on_tabs || onto_tabs;
    if (controls_tab(m) != tab) {
        show(m, tab == ControlsTab::Keyboard ? MenuPage::Controls : MenuPage::Controller, 0);
    }
    m.capturing = false;
    m.on_tabs = tabs;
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
    const bool on_pad = m.page == MenuPage::Controller && pad_action_row(m.row);
    if (m.capturing) {
        if (in == MenuInput::Back) {
            m.capturing = false;
        } else if (in == MenuInput::Clear) {
            if (on_pad) {
                clear_pad(s.pad, pad_row_action(m.row));
            } else {
                clear_key(s.keys, action, m.slot);
            }
            m.capturing = false;
            return MenuAction::SettingsChanged;
        }
        return MenuAction::None;
    }
    // The Controls page's tab row (#358), above its first row: Up and Down pass through it, Left
    // and Right on it change the tab.
    if (tabbed(m.page) && m.on_tabs) {
        switch (in) {
        case MenuInput::Up:
            m.on_tabs = false;
            m.row = rows - 1;
            return MenuAction::None;
        case MenuInput::Down:
            m.on_tabs = false;
            m.row = 0;
            return MenuAction::None;
        case MenuInput::Left:
        case MenuInput::Right:
            menu_tab(m, in == MenuInput::Left ? ControlsTab::Keyboard : ControlsTab::Controller);
            return MenuAction::None;
        case MenuInput::Back:
            return back(m);
        case MenuInput::Select:
        case MenuInput::Clear:
            return MenuAction::None;
        }
    }
    if (tabbed(m.page) &&
        ((in == MenuInput::Up && m.row == 0) || (in == MenuInput::Down && m.row == rows - 1))) {
        m.on_tabs = true;
        return MenuAction::None;
    }
    switch (in) {
    case MenuInput::Up:
    case MenuInput::Down:
        m.row = (m.row + (in == MenuInput::Up ? rows - 1 : 1)) % rows;
        m.confirm_main = false;
        break;
    case MenuInput::Left:
    case MenuInput::Right: {
        if (m.page == MenuPage::Controls && m.row == kControlsCombined) {
            return select(m, s); // a setting among the keys (#444): On or Off, either way
        }
        if (m.page == MenuPage::Controls) {
            m.slot = in == MenuInput::Left ? 0 : 1;
        } else if (m.page == MenuPage::Controller &&
                   change_pad(m, m.row, in == MenuInput::Left ? -1 : 1, s)) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Gameplay &&
                   change(m.row, in == MenuInput::Left ? -1 : 1, s, !m.pads.empty())) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Display &&
                   change_display(m.row, in == MenuInput::Left ? -1 : 1, s)) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Audio &&
                   change_audio(audio_item(m, m.row), in == MenuInput::Left ? -1 : 1, s)) {
            return MenuAction::SettingsChanged;
        } else if (m.page == MenuPage::Training &&
                   change_training(m, training_item(m, m.row), in == MenuInput::Left ? -1 : 1, s)) {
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
        if (on_pad) {
            clear_pad(s.pad, pad_row_action(m.row));
            return MenuAction::SettingsChanged;
        }
        break;
    }
    return MenuAction::None;
}

MenuAction menu_pad(Menu& m, PadButton b, Settings& s) {
    if (!m.capturing || m.page != MenuPage::Controller || !pad_action_row(m.row)) {
        return MenuAction::None;
    }
    if (b == PadButton::Start) {
        m.capturing = false;
        return MenuAction::None;
    }
    if (!bind_pad(s.pad, pad_row_action(m.row), b)) {
        return MenuAction::None;
    }
    m.capturing = false;
    return MenuAction::SettingsChanged;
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
    if (m.page == MenuPage::Controller) {
        return MenuAction::None; // it waits for a pad button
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
    }
    m.row = row;
    m.slot = slot;
    m.on_tabs = false;
}

MenuAction menu_click(Menu& m, int row, int slot, Settings& s, int dir) {
    refresh_foes(m, s);
    if (row < 0 || row >= menu_rows(m)) {
        return MenuAction::None;
    }
    m.capturing = false;
    menu_hover(m, row, slot);
    if (dir < 0 &&
        (m.page == MenuPage::Gameplay || m.page == MenuPage::Display || m.page == MenuPage::Audio ||
         m.page == MenuPage::Controller || m.page == MenuPage::Training)) {
        return menu_input(m, MenuInput::Left, s); // the "<": the value before
    }
    return select(m, s);
}

int arrow_dir(const MenuLayout& l, int value_chars, float px, bool tight) noexcept {
    constexpr float kChar = 8.0f;
    if (value_chars <= 0) {
        return 1;
    }
    // "< " and " >" round the value, or "<" and ">" when tight, 6 px in from the row's end (the
    // front end draws it so).
    const int arrows = tight ? 2 : 4;
    const float left = l.x + l.w - static_cast<float>(value_chars + arrows) * kChar - 6.0f;
    const float reach = tight ? kChar : 2.0f * kChar;
    return px >= left - kChar && px < left + reach ? -1 : 1;
}

bool value_tight(int label_chars, int value_chars, float row_w) noexcept {
    constexpr float kChar = 8.0f;
    // The label, a character's gap, and "< value >", inside the row's 4 px at each end.
    return static_cast<float>(label_chars + 1 + value_chars + 4) * kChar > row_w - 8.0f;
}

MenuLayout menu_layout(MenuPage page, int view_w, int view_h, bool training, bool preflight,
                       bool foe_choice) noexcept {
    return layout_of(page, view_w, view_h, menu_rows(page, training, preflight, foe_choice));
}

MenuLayout menu_layout(const Menu& m, int view_w, int view_h) noexcept {
    return layout_of(m.page, view_w, view_h, menu_rows(m));
}

MenuHit menu_hit(MenuPage page, int view_w, int view_h, float px, float py, bool training,
                 bool preflight, bool foe_choice) noexcept {
    const int rows = menu_rows(page, training, preflight, foe_choice);
    return hit_of(page, layout_of(page, view_w, view_h, rows), rows, px, py);
}

MenuHit menu_hit(const Menu& m, int view_w, int view_h, float px, float py) noexcept {
    const int rows = menu_rows(m);
    return hit_of(m.page, layout_of(m.page, view_w, view_h, rows), rows, px, py);
}

MenuTabs menu_tabs(const Menu& m, int view_w, int view_h) noexcept {
    // On the page's title line (#358): the Keyboard tab's list has its title 20 px over its rows;
    // the Controller tab's, 10 px into its panel (game/pad_view.cpp).
    MenuTabs t;
    t.y = m.page == MenuPage::Controller
              ? static_cast<float>(std::max(0, view_h - 270) / 2) + 10.0f
              : layout_of(MenuPage::Controls, view_w, view_h, kControlsRows).y - 20.0f;
    constexpr float kChar = 8.0f;
    constexpr float kGap = 32.0f;
    constexpr std::array<float, 2> kWords{8.0f * kChar, 10.0f * kChar}; // KEYBOARD, CONTROLLER
    const float left =
        std::floor((static_cast<float>(view_w) - kWords[0] - kGap - kWords[1]) * 0.5f);
    t.x = {left - 4.0f, left + kWords[0] + kGap - 4.0f};
    t.w = {kWords[0] + 8.0f, kWords[1] + 8.0f};
    t.y -= 2.0f;
    return t;
}

std::optional<ControlsTab> menu_tab_hit(const Menu& m, int view_w, int view_h, float px,
                                        float py) noexcept {
    if (!tabbed(m.page)) {
        return std::nullopt;
    }
    const MenuTabs t = menu_tabs(m, view_w, view_h);
    if (py < t.y || py >= t.y + t.h) {
        return std::nullopt;
    }
    for (std::size_t i = 0; i < 2; ++i) {
        if (px >= t.x[i] && px < t.x[i] + t.w[i]) {
            return static_cast<ControlsTab>(i);
        }
    }
    return std::nullopt;
}

float end_menu_top(const Menu& m, int view_h) noexcept {
    const int rows = rows_of(MenuPage::End, m.training, m.preflight, m.foe_choice, m.end_hangar);
    return layout_of(MenuPage::End, 0, view_h, rows).y - kEndPad;
}

EndWindow end_window(const Menu& m, int view_w, int view_h) noexcept {
    constexpr float kFrameW = kEndW + 16.0f; // the menu's panel, and the stats' columns' frame
    const int rows = rows_of(MenuPage::End, m.training, m.preflight, m.foe_choice, m.end_hangar);
    const float top = end_menu_top(m, view_h);
    const float stats_h = m.end_rows.empty() ? 0.0f : summary_height(m.end_rows.size());
    EndWindow w;
    w.w = m.end_rows.empty()
              ? kFrameW
              : summary_width(m.end_rows, kFrameW, static_cast<float>(view_w) - 4.0f);
    w.x = std::floor((static_cast<float>(view_w) - w.w) * 0.5f);
    w.y = top - stats_h;
    w.h = stats_h + static_cast<float>(rows) * kEndRowH + 2.0f * kEndPad;
    w.divider_y = top;
    w.stats_x = std::floor((static_cast<float>(view_w) - kFrameW) * 0.5f);
    w.frame_w = kFrameW;
    return w;
}

} // namespace wof
