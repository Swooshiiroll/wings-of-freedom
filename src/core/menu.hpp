#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/body.hpp"
#include "core/pad_family.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"
#include "core/settings.hpp"
#include "core/summary_layout.hpp"

namespace wof {

// The pause and options menus (design/flight.md, Menus) and the training setup
// (design/training.md): which page, which row is highlighted, and what keys and the mouse do. No
// SDL; the front end draws it (game/menu_view.hpp).

enum class MenuPage : std::uint8_t {
    Closed,
    Pause,
    Options,
    Controls,   // the Controls page's Keyboard tab (#358)
    Controller, // its Controller tab: your pad, its options and buttons (design/controller.md)
    Training,
    Display,
    Gameplay, // Gameplay settings (#358): the flying and menu options
    Base,     // landed: take off, shop (the fitting screen, #262) or stand down (design/base.md)
    End,      // the run's end screen: fly again, the hangar, options, main menu, quit (#234)
    Audio     // Options, Audio (#210): the volumes, mute, quiet in background, the sound board
};

enum class MenuInput : std::uint8_t {
    Up,
    Down,
    Left,
    Right,
    Select,
    Back,
    Clear, // Delete: take a key off an action
};

// What the front end has to do after an input.
enum class MenuAction : std::uint8_t {
    None,
    Resume,
    Restart,
    Quit,
    SettingsChanged,
    StartTraining, // fly the range
    LeaveTraining, // back to the plane screen
    MainMenu,      // to the Singleplayer Menu (#310), or the title outside a save
    TakeOff,       // fly out again from base
    StandDown,     // end the run at base
    Hangar,        // the end menu: back to the plane screen (training's, in training)
    // Open the fitting screen for the plane (#262): the Shop row at base, or training's Upgrades
    // row. The menu stays on its page, to come back to.
    Fit,
    Players, // a network game's host: the PLAYERS page over the battle and the pause menu,
             // which stays open under it (kick, ban; #338 PR 7)
    // Open the sound board (#210, a test build's Audio page). The menu stays on its page, to come
    // back to.
    SoundBoard,
};

// The rows of each page. The pause page's are for a mission; in training it has more (PauseItem).
enum PauseRow : int {
    kPauseResume,
    kPauseRestart,
    kPauseOptions,
    kPauseMain,
    kPauseQuit,
    kPauseRows
};
// A network game (#338 PR 7) has no Restart; the host's has Players (kick and ban in a battle).
enum class PauseItem : std::uint8_t {
    Resume,
    Restart,
    Setup,
    Options,
    Leave,
    MainMenu,
    Quit,
    Players
};
// The end menu, under the run's summary (#234). Hangar is left out when the run didn't come from
// the plane screen (a developer's --plane run).
enum class EndItem : std::uint8_t { FlyAgain, Hangar, Options, MainMenu, Quit };
// Training Options (design/training.md): the range's choices, then Fly (or Resume mid-flight) and
// Back. Before flying, your plane and upgrades were picked on the plane screen, so their two rows
// are left out, and "their nation" shows only when there's more than one to fight
// (training_item). The bomber rows (bombers, their bomber, escorts) are left out while bombers are
// out of the game (kBombersInGame, #283).
enum TrainingRow : int {
    kTrainPlane,
    kTrainUpgrades,
    kTrainFighters,
    kTrainEnemyNation,
    kTrainFighterPlane,
    kTrainStyle,
    kTrainSkill,
    kTrainShooting,
    kTrainBombers,
    kTrainBomberPlane,
    kTrainEscorts,
    kTrainFlak,
    kTrainDrones,
    kTrainGround,
    kTrainDamage,
    kTrainSupplies,
    kTrainFly,
    kTrainBack,
    kTrainRows
};
// Options, Display (design/menus.md).
enum DisplayRow : int {
    kDisplayZoom,
    kDisplayFullscreen,
    kDisplayUnits,
    kDisplayFps,
    kDisplayVsync,
    kDisplayWag,
    kDisplayBack,
    kDisplayRows
};
// Options: its groups (owner, 2026-12-13, #358).
enum OptionsRow : int {
    kOptionsDisplay,
    kOptionsAudio,
    kOptionsControls,
    kOptionsGameplay,
    kOptionsBack,
    kOptionsRows
};
// Gameplay settings (#358), in the owner's order.
enum GameplayRow : int {
    kGameplayAutoLevel,
    kGameplayAim, // Aiming Tolerance: your gun aim's height rule
    // (Enemy Aim and Collisions moved to the save slot's GAME RULES, #361.)
    kGameplayTargeting,  // Targeting Aid
    kGameplayAssistance, // Target Assistance: auto-targeting
    kGameplayCockpit,    // Cockpit Damage
    kGameplayTips,       // Navigation Tips
    kGameplayBack,
    kGameplayRows
};
// Options, Audio (#210, owner 2026-12-19). The Sound Board row is only in a test build
// (Menu::test_build); without it, Back takes its line (audio_item).
enum AudioRow : int {
    kAudioMaster,
    kAudioEffects,
    kAudioEngines, // the types of effect, each a share of Effects (owner, 2026-12-19, #407)
    kAudioGuns,
    kAudioExplosions,
    kAudioWindCues, // Wind & Cues
    kAudioMusic,
    kAudioMode, // Sound Mode: Arcade or Simulation (owner, 2026-12-19, #407)
    kAudioMute,
    kAudioBackground, // Quiet in Background
    kAudioBoard,      // Sound Board..., test builds only
    kAudioBack,
    kAudioRows
};
// The Controls page's tabs (#358).
enum class ControlsTab : std::uint8_t { Keyboard, Controller };
// At base: a campaign run's rows. In training: Take off, then Leave training.
enum BaseRow : int { kBaseTakeOff, kBaseShop, kBaseStandDown, kBaseRows };
// A left click this soon after the one that started a key slot's wait is a double-click's second,
// not a binding (#445, owner 2026-12-22): "about a third of a second". Times in ns, SDL's; no
// click started it, 0.
inline constexpr std::uint64_t kDoubleClickNs = 333'000'000;
[[nodiscard]] constexpr bool double_click(int code, std::uint64_t started_ns,
                                          std::uint64_t now_ns) noexcept {
    return code == mouse_code(1) && started_ns != 0 && now_ns - started_ns < kDoubleClickNs;
}
// Controls: one row per action, then Combined fire (#444), reset and back.
inline constexpr int kControlsCombined = static_cast<int>(kActions);
inline constexpr int kControlsReset = kControlsCombined + 1;
inline constexpr int kControlsBack = kControlsReset + 1;
inline constexpr int kControlsRows = kControlsBack + 1;

// Controller: the pad, its options, the flying actions with their buttons, then reset and back.
// Rumble joins the options with the rumble itself (phase 4).
inline constexpr std::array<Action, 12> kPadActions{
    Action::Guns,       Action::Cannons,    Action::Heavy,    Action::SwitchHeavy,
    Action::TightTurn,  Action::NextTarget, Action::ZoomIn,   Action::ZoomOut,
    Action::Extinguish, Action::Sos,        Action::NextWave, Action::RadarRange};
// The stick layout's row sits just below the pad's (#399), and Combined fire's just above Fire guns
// (#444: the Keyboard tab's setting too).
enum ControllerRow : int {
    kPadRow,
    kPadLayout,
    kPadInvert,
    kPadDeadZone,
    kPadResponse,
    kPadCombined,
    kPadFirstAction
};
inline constexpr int kPadReset = kPadFirstAction + static_cast<int>(kPadActions.size());
inline constexpr int kPadBack = kPadReset + 1;
inline constexpr int kPadRows = kPadBack + 1;

[[nodiscard]] int menu_rows(MenuPage page, bool training = false, bool preflight = false,
                            bool foe_choice = false) noexcept;

struct Menu {
    MenuPage page = MenuPage::Closed;
    int row = 0;
    int slot = 0;              // Controls: the main key (0) or the second (1)
    bool capturing = false;    // Controls: waiting for the key to bind
    bool training = false;     // in training: the pause page has Training setup and Leave training
    bool preflight = false;    // the setup page, opened from the plane screen before flying
    bool foe_choice = false;   // training: more than one nation to fight, so you may choose
    bool from_title = false;   // the options, opened from the title screen
    bool from_end = false;     // the options, opened from the end menu: Back goes back to it
    bool end_hangar = true;    // the end menu has Hangar: the run came from the plane screen
    bool confirm_main = false; // Main menu pressed once in a campaign run: its points are lost
    Nation home = Nation::US;  // the hangar's nation: whose first fighter training starts with
    bool sos_landing = false;  // at base after an SOS: no shop
    bool secret_plane = false; // at base in the secret F-22: it takes no upgrades, so no shop
    // A network game (#338): 0 none, 1 a player's, 2 the host's. Its pause page has no Restart,
    // and the host's has Players.
    int network = 0;
    std::vector<std::string> report; // at base: what the sortie earned
    // The end menu's stats, above its rows in the same window (#348): the run's summary, or
    // training's one line. Set each frame from the room the view has (core/summary_layout.hpp).
    std::vector<SummaryRow> end_rows;
    // Training inside a save (#310): its progress, so the Plane row offers only the planes it owns.
    const Progress* own = nullptr;
    std::vector<std::string> pads;       // the connected pads' names: Controller, and Gameplay's
                                         // auto-leveling (Joystick Relative only with one, #325)
    int pad = 0;                         // and which of them is yours
    PadModel pad_model = PadModel::Xbox; // Controller: whose buttons it shows
    // The Controls page (#358): the cursor on its tab row; and whether the pad was used last,
    // which the page opens on (set by the front end, as the prompts follow it).
    bool on_tabs = false;
    bool pad_last = false;
    // A test build (pre, alpha or dev; never a stable or a fix): Audio has the Sound Board row
    // (#210). Set by the front end from its version.
    bool test_build = false;
};

// The Audio row (AudioRow) shown on line `row`, and the line a row is shown on.
[[nodiscard]] int audio_item(const Menu& m, int row) noexcept;
[[nodiscard]] int audio_line(const Menu& m, int item) noexcept;
// Whether an Audio row is a volume, and one that can't be changed just now (muted: the volumes
// keep their places for when sound comes back).
[[nodiscard]] bool audio_volume(int item) noexcept;
[[nodiscard]] bool volume_held(const Settings& s, int item) noexcept;
// A type volume whose sounds haven't landed yet (owner, 2026-12-19): greyed out, it can't be
// changed (design/menus.md, Audio).
[[nodiscard]] bool audio_coming(int item) noexcept;
// The Controls page's tab now shown, or none on another page.
[[nodiscard]] std::optional<ControlsTab> controls_tab(const Menu& m) noexcept;
// Switches the Controls page to a tab (Q/E, the pad's bumpers, a click on it, or Left/Right on the
// tab row): the other tab opens on its first row, and the tab already shown stays as it is. The
// cursor stays on the tab row if it was there; `onto_tabs` puts it there (a click on a tab).
void menu_tab(Menu& m, ControlsTab tab, bool onto_tabs = false) noexcept;

// What a pause row does, and the row of an item.
[[nodiscard]] PauseItem pause_item(bool training, int row, int network = 0) noexcept;
[[nodiscard]] int pause_row(bool training, PauseItem item, int network = 0) noexcept;
// The same for the end menu (`hangar`: it has the Hangar row).
[[nodiscard]] EndItem end_item(bool hangar, int row) noexcept;
[[nodiscard]] int end_row(bool hangar, EndItem item) noexcept;

// The pause page.
void open_menu(Menu& m) noexcept;
// Whether Esc (or the window losing focus) may open the pause page for a player flying `me`: only
// while it's flying and not going down. On the death screen there's nothing to pause, so Esc does
// nothing there; once the run has ended, the end menu is the screen (owner, 2026-12-03, #234).
[[nodiscard]] bool can_pause(const Body& me) noexcept;
// The end menu, as the run's end screen comes up. `hangar`: it has the Hangar row.
void open_end(Menu& m, bool hangar) noexcept;
// The base panel, after landing (in the secret plane, `secret`: no shop).
void open_base(Menu& m, bool sos_landing, bool secret = false);
// Training Options before flying, from the training hangar's Rules (#234): Back returns there.
void open_training(Menu& m, Nation home, const RangeSetup& range = {}) noexcept;
// The options, from the title screen: Back closes them.
void open_options(Menu& m) noexcept;
// The Training Options row (TrainingRow) shown on line `row`, and the line a row is shown on.
[[nodiscard]] int training_item(const Menu& m, int row) noexcept;
[[nodiscard]] int training_line(const Menu& m, int item) noexcept;

MenuAction menu_input(Menu& m, MenuInput in, Settings& s);
// A key pressed, or a mouse button (mouse_code, #445), while capturing: it's bound (Esc cancels,
// Delete clears, reserved keys are ignored).
MenuAction menu_key(Menu& m, int scancode, Settings& s);
// A pad button pressed while the Controller page waits for one: it's bound (Start cancels).
MenuAction menu_pad(Menu& m, PadButton b, Settings& s);
// The mouse: pointing highlights, clicking selects.
void menu_hover(Menu& m, int row, int slot) noexcept;
MenuAction menu_click(Menu& m, int row, int slot, Settings& s, int dir = 1);

// Where a page's rows are in the view, in art pixels.
struct MenuLayout {
    float x = 0.0f; // the panel's left
    float y = 0.0f; // the first row's top
    float w = 0.0f;
    float row_h = 14.0f;
    std::array<float, kKeySlots> slot_x{}; // Controls: the key columns
    float slot_w = 0.0f;
};
[[nodiscard]] MenuLayout menu_layout(MenuPage page, int view_w, int view_h, bool training = false,
                                     bool preflight = false, bool foe_choice = false) noexcept;

// A row's value is shown as "< value >" at its right end, in 8 px characters, or "<value>" when
// `tight` (value_tight). The way a click at `px` steps it: back (-1) on the "<", else on (1).
// `value_chars` is the value's length, 0 for a row with none.
[[nodiscard]] int arrow_dir(const MenuLayout& l, int value_chars, float px,
                            bool tight = false) noexcept;

// Whether a Controller row's "< value >" would run into its label, both `*_chars` long in 8 px
// characters, on a row `row_w` wide with 4 px in at each end and a character's gap between: then
// it's drawn "<value>", the spaces inside its arrows dropped (owner, 2026-12-18, #399).
[[nodiscard]] bool value_tight(int label_chars, int value_chars, float row_w) noexcept;

// The row (and key column) under a view position; row -1 if none.
struct MenuHit {
    int row = -1;
    int slot = 0;
};
[[nodiscard]] MenuHit menu_hit(MenuPage page, int view_w, int view_h, float px, float py,
                               bool training = false, bool preflight = false,
                               bool foe_choice = false) noexcept;

// The Controls page's tab row (#358): where it is (the page's title line), and the tab under a view
// position (none if none).
struct MenuTabs {
    float y = 0.0f; // the labels' top
    float h = 12.0f;
    std::array<float, 2> x{}; // each tab's left, Keyboard then Controller
    std::array<float, 2> w{};
};
[[nodiscard]] MenuTabs menu_tabs(const Menu& m, int view_w, int view_h) noexcept;
[[nodiscard]] std::optional<ControlsTab> menu_tab_hit(const Menu& m, int view_w, int view_h,
                                                      float px, float py) noexcept;

// The same for the menu as it is: its page, with that page's rows (Pause and Base in training, the
// end menu with or without Hangar).
[[nodiscard]] int menu_rows(const Menu& m) noexcept;
[[nodiscard]] MenuLayout menu_layout(const Menu& m, int view_w, int view_h) noexcept;
[[nodiscard]] MenuHit menu_hit(const Menu& m, int view_w, int view_h, float px, float py) noexcept;
// The top of the end menu's panel in a view `view_h` tall: the run's stats sit above it, in the
// same window (#348). The room for them is from 2 px down to here.
[[nodiscard]] float end_menu_top(const Menu& m, int view_h) noexcept;

// The end screen's one window in a view `view_w` x `view_h`: the stats (`m.end_rows`) over the
// menu's panel, which stays where it always was, with a divider between them.
struct EndWindow {
    float x = 0.0f; // the window's left and top,
    float y = 0.0f;
    float w = 0.0f; // and its size
    float h = 0.0f;
    float divider_y = 0.0f; // the line between the stats and the menu (the menu panel's top)
    float stats_x = 0.0f;   // the stats' columns: a frame centred, where they always were,
    float frame_w = 0.0f;   // this wide (340 px)
};
[[nodiscard]] EndWindow end_window(const Menu& m, int view_w, int view_h) noexcept;

} // namespace wof
