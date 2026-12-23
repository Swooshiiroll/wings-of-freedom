#include "core/controls.hpp"
#include "core/menu.hpp"

#include <cstddef>

#include <doctest/doctest.h>

#include "core/dashboard.hpp"

using namespace wof;

namespace {
void press(Menu& m, Settings& s, MenuInput in, int times = 1) {
    for (int i = 0; i < times; ++i) {
        (void)menu_input(m, in, s);
    }
}
} // namespace

TEST_CASE("The pause page: resume, restart, options and quit, wrapping round") {
    Menu m;
    Settings s;
    open_menu(m);
    CHECK(m.page == MenuPage::Pause);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Resume);
    CHECK(m.page == MenuPage::Closed);
    open_menu(m);
    press(m, s, MenuInput::Down);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Restart);
    open_menu(m);
    press(m, s, MenuInput::Up); // wraps to Quit
    CHECK(m.row == kPauseQuit);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Quit);
    open_menu(m);
    CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::Resume); // Esc resumes
}

TEST_CASE("Gameplay settings: values change with left, right and select, and Back returns") {
    Menu m;
    Settings s;
    open_menu(m);
    press(m, s, MenuInput::Down, 2);
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Options);
    press(m, s, MenuInput::Down, 3); // past Audio and Controls, to Gameplay
    REQUIRE(m.row == kOptionsGameplay);
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Gameplay);
    CHECK(menu_rows(m.page) == kGameplayRows);
    REQUIRE(m.row == kGameplayAutoLevel);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK(s.auto_level == AutoLevel::Assisted);
    press(m, s, MenuInput::Right);
    CHECK(s.auto_level == AutoLevel::AssistGlide);
    press(m, s, MenuInput::Right);
    CHECK(s.auto_level == AutoLevel::Off);
    press(m, s, MenuInput::Right); // round again
    CHECK(s.auto_level == AutoLevel::On);
    press(m, s, MenuInput::Down);
    press(m, s, MenuInput::Left);
    CHECK(s.your_aim == HeightRule::AutoAim);
    // Enemy Aim and Collisions are the save slot's game rules now (#361): not here.
    CHECK(s.enemy_aim == HeightRule::Forgiving);
    CHECK(s.collisions);
    press(m, s, MenuInput::Down); // the targeting gauge
    REQUIRE(m.row == kGameplayTargeting);
    press(m, s, MenuInput::Right);
    CHECK_FALSE(s.targeting);
    press(m, s, MenuInput::Down); // auto-targeting: it needs the gauge, so it stays put
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::None);
    CHECK(s.auto_targeting == AutoTargeting::Off);
    press(m, s, MenuInput::Up);
    press(m, s, MenuInput::Right); // the gauge back on
    press(m, s, MenuInput::Down);
    press(m, s, MenuInput::Right);
    CHECK(s.auto_targeting == AutoTargeting::Slight);
    press(m, s, MenuInput::Right);
    CHECK(s.auto_targeting == AutoTargeting::Hard);
    press(m, s, MenuInput::Up);
    press(m, s, MenuInput::Right); // gauge off: the choice is kept, but nothing steers
    CHECK(s.auto_targeting == AutoTargeting::Hard);
    CHECK(auto_targeting_in_use(s) == AutoTargeting::Off);
    press(m, s, MenuInput::Down, 2); // cockpit damage
    REQUIRE(m.row == kGameplayCockpit);
    press(m, s, MenuInput::Right);
    CHECK(s.cockpit == CockpitMode::LooksOnly);
    press(m, s, MenuInput::Right);
    CHECK(s.cockpit == CockpitMode::Off);
    press(m, s, MenuInput::Right); // round again
    CHECK(s.cockpit == CockpitMode::Full);
    press(m, s, MenuInput::Down); // Navigation Tips: on until turned off
    REQUIRE(m.row == kGameplayTips);
    CHECK(s.nav_tips);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(s.nav_tips);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK(s.nav_tips);
    press(m, s, MenuInput::Down);
    REQUIRE(m.row == kGameplayBack);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Options); // back on Gameplay
    CHECK(m.row == kOptionsGameplay);
    press(m, s, MenuInput::Select);
    press(m, s, MenuInput::Back); // Esc from it does the same
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsGameplay);
    press(m, s, MenuInput::Back);
    CHECK(m.page == MenuPage::Pause);
    CHECK(m.row == kPauseOptions);
}

TEST_CASE("Options: Display, Audio, Controls, Gameplay and Back (#358, #210)") {
    Menu m;
    Settings s;
    open_options(m);
    CHECK(menu_rows(m.page) == kOptionsRows);
    CHECK(m.row == kOptionsDisplay);
    press(m, s, MenuInput::Down); // Audio can be chosen now (#210)
    CHECK(m.row == kOptionsAudio);
    press(m, s, MenuInput::Select);
    CHECK(m.page == MenuPage::Audio);
    CHECK(m.row == kAudioMaster);
    press(m, s, MenuInput::Back); // back on its own row
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsAudio);
    press(m, s, MenuInput::Up, 2); // round to Back
    CHECK(m.row == kOptionsBack);
    menu_hover(m, kOptionsAudio, 0); // and the mouse lights it and opens it
    CHECK(m.row == kOptionsAudio);
    CHECK(menu_click(m, kOptionsAudio, 0, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Audio);
}

TEST_CASE("Audio: volumes step by 10 and stop at the ends; mute and quiet flip (#210)") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsAudio;
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Audio);
    CHECK(menu_rows(m) == kAudioRows - 1); // a stable build: no Sound Board row
    // Master starts full: Right can't go past it, Left steps down.
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::None);
    CHECK(s.master_volume == 100);
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.master_volume == 90);
    press(m, s, MenuInput::Left, 12); // down to nothing, and no further
    CHECK(s.master_volume == 0);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged); // Select steps up
    CHECK(s.master_volume == 10);
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioEffects);
    press(m, s, MenuInput::Left, 3);
    CHECK(s.effects_volume == 70);
    // The types of effect under it (owner, 2026-12-19, #407): Engines steps like the others; the
    // ones whose sounds haven't landed are greyed and stay put, Left, Right or Select.
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioEngines);
    CHECK(s.engines_volume == 100);
    CHECK_FALSE(audio_coming(kAudioEngines));
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.engines_volume == 90);
    CHECK(s.effects_volume == 70); // its own setting, not Effects'
    // Guns steps like Engines now its sounds have landed (#408).
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioGuns);
    CHECK_FALSE(audio_coming(kAudioGuns));
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.guns_volume == 90);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.guns_volume == 100);
    // Explosions too, now the bombs have landed (#409).
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioExplosions);
    CHECK_FALSE(audio_coming(kAudioExplosions));
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.explosions_volume == 90);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioWindCues); // the cursor still lands on it
    CHECK(audio_volume(kAudioWindCues));
    CHECK(audio_coming(kAudioWindCues));
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::None);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::None);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(s.guns_volume == 100);
    CHECK(s.explosions_volume == 100);
    CHECK(s.wind_cues_volume == 100);
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioMusic);
    CHECK(s.music_volume == 70); // the owner's default
    press(m, s, MenuInput::Right);
    CHECK(s.music_volume == 80);
    press(m, s, MenuInput::Down);
    // Sound Mode (owner, 2026-12-19, #407): Arcade by default; either way flips it.
    REQUIRE(audio_item(m, m.row) == kAudioMode);
    CHECK(s.sound_mode == SoundMode::Arcade);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.sound_mode == SoundMode::Simulation);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.sound_mode == SoundMode::Arcade);
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.sound_mode == SoundMode::Simulation);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK(s.sound_mode == SoundMode::Arcade);
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioMute);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.mute);
    CHECK(volume_held(s, kAudioEngines)); // the type volumes are held too
    {
        Menu at_engines = m;
        at_engines.row = audio_line(m, kAudioEngines);
        CHECK(menu_input(at_engines, MenuInput::Right, s) == MenuAction::None);
        CHECK(s.engines_volume == 90);
    }
    // Muted, the volumes are held where they are; the mode isn't a volume, so it still changes.
    press(m, s, MenuInput::Up);
    REQUIRE(audio_item(m, m.row) == kAudioMode);
    CHECK_FALSE(volume_held(s, kAudioMode));
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.sound_mode == SoundMode::Simulation);
    press(m, s, MenuInput::Up);
    CHECK(volume_held(s, kAudioMusic));
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::None);
    CHECK(s.music_volume == 80);
    press(m, s, MenuInput::Down, 2);
    press(m, s, MenuInput::Select); // unmuted
    CHECK_FALSE(s.mute);
    CHECK_FALSE(volume_held(s, kAudioMusic));
    press(m, s, MenuInput::Down);
    REQUIRE(audio_item(m, m.row) == kAudioBackground);
    CHECK(s.quiet_in_background);
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(s.quiet_in_background);
    press(m, s, MenuInput::Down); // Back, straight after it in a stable build
    REQUIRE(audio_item(m, m.row) == kAudioBack);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsAudio);
}

TEST_CASE("Audio: a test build has the Sound Board row; a stable build doesn't (#210)") {
    Menu m;
    Settings s;
    m.page = MenuPage::Audio;
    CHECK(menu_rows(m) == kAudioRows - 1);
    CHECK(audio_item(m, kAudioBoard) == kAudioBack); // Back takes its line
    CHECK(audio_line(m, kAudioBack) == kAudioBoard);
    m.test_build = true;
    CHECK(menu_rows(m) == kAudioRows);
    CHECK(audio_item(m, kAudioBoard) == kAudioBoard);
    CHECK(audio_line(m, kAudioBack) == kAudioBack);
    m.row = audio_line(m, kAudioBoard);
    // It opens the board, and the menu stays where it is, to come back to.
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SoundBoard);
    CHECK(m.page == MenuPage::Audio);
    CHECK(m.row == kAudioBoard);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::None); // it has no value
    press(m, s, MenuInput::Down);
    CHECK(audio_item(m, m.row) == kAudioBack);
    press(m, s, MenuInput::Down); // round to Master
    CHECK(m.row == kAudioMaster);
}

TEST_CASE("Audio: clicking a volume's \"<\" steps it down (#210)") {
    Menu m;
    Settings s;
    m.page = MenuPage::Audio;
    CHECK(menu_click(m, kAudioEffects, 0, s, -1) == MenuAction::SettingsChanged);
    CHECK(s.effects_volume == 90);
    CHECK(menu_click(m, kAudioEffects, 0, s) == MenuAction::SettingsChanged); // ">": back up
    CHECK(s.effects_volume == 100);
    CHECK(menu_click(m, kAudioEffects, 0, s) == MenuAction::None); // at the top: nothing
    CHECK(s.effects_volume == 100);
}

TEST_CASE("Controls opens on the tab of the device used last (#358)") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    CHECK(m.page == MenuPage::Controls);
    CHECK(controls_tab(m) == ControlsTab::Keyboard);
    CHECK(m.row == 0);
    CHECK_FALSE(m.on_tabs);
    press(m, s, MenuInput::Back);
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsControls);
    m.pad_last = true;
    press(m, s, MenuInput::Select);
    CHECK(m.page == MenuPage::Controller);
    CHECK(controls_tab(m) == ControlsTab::Controller);
    press(m, s, MenuInput::Back); // Esc from either tab: Options, on Controls
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsControls);
    CHECK_FALSE(controls_tab(m).has_value());
}

TEST_CASE("The Controls tabs: Up and Down pass through them, Left and Right on them switch") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Controls);
    press(m, s, MenuInput::Up); // from the first row onto the tabs
    CHECK(m.on_tabs);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None); // nothing to choose there
    CHECK_FALSE(m.capturing);
    press(m, s, MenuInput::Right);
    CHECK(m.page == MenuPage::Controller);
    CHECK(m.on_tabs);              // still on the tabs
    press(m, s, MenuInput::Right); // already there
    CHECK(m.page == MenuPage::Controller);
    press(m, s, MenuInput::Down); // into the page, on its first row
    CHECK_FALSE(m.on_tabs);
    CHECK(m.row == 0);
    press(m, s, MenuInput::Up);
    REQUIRE(m.on_tabs);
    press(m, s, MenuInput::Up); // round to the last row
    CHECK_FALSE(m.on_tabs);
    CHECK(m.row == kPadBack);
    press(m, s, MenuInput::Down); // and from the last row onto the tabs
    CHECK(m.on_tabs);
    press(m, s, MenuInput::Left);
    CHECK(m.page == MenuPage::Controls);
    CHECK(m.on_tabs);
    CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::None); // Esc on the tabs: Options
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsControls);
    CHECK_FALSE(m.on_tabs);
}

TEST_CASE("Q/E, the bumpers and a click switch the Controls tab, wherever the cursor is") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    m.row = static_cast<int>(Action::Guns);
    menu_tab(m, ControlsTab::Controller); // E or RB from a row: the other tab, on its first row
    CHECK(m.page == MenuPage::Controller);
    CHECK(m.row == 0);
    CHECK_FALSE(m.on_tabs);
    menu_tab(m, ControlsTab::Controller); // already shown: nothing moves
    CHECK(m.page == MenuPage::Controller);
    m.row = kPadInvert;
    menu_tab(m, ControlsTab::Controller);
    CHECK(m.row == kPadInvert);
    menu_tab(m, ControlsTab::Keyboard, true); // a click puts the cursor on the tabs
    CHECK(m.page == MenuPage::Controls);
    CHECK(m.on_tabs);
    // Not on any other page.
    open_options(m);
    menu_tab(m, ControlsTab::Controller);
    CHECK(m.page == MenuPage::Options);

    // Where the tabs are: the title line, Keyboard to the left of Controller.
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    for (const MenuPage page : {MenuPage::Controls, MenuPage::Controller}) {
        m.page = page;
        const MenuTabs t = menu_tabs(m, 480, 270);
        CHECK(t.y >= 0.0f);
        CHECK(t.x[0] + t.w[0] < t.x[1]);
        CHECK(menu_tab_hit(m, 480, 270, t.x[0] + 2.0f, t.y + 2.0f) == ControlsTab::Keyboard);
        CHECK(menu_tab_hit(m, 480, 270, t.x[1] + t.w[1] - 2.0f, t.y + t.h - 1.0f) ==
              ControlsTab::Controller);
        CHECK_FALSE(menu_tab_hit(m, 480, 270, t.x[1] + 2.0f, t.y + t.h + 1.0f).has_value());
        CHECK_FALSE(menu_tab_hit(m, 480, 270, t.x[0] + t.w[0] + 1.0f, t.y + 2.0f).has_value());
    }
    // Above the Keyboard tab's first row, and clear of it.
    m.page = MenuPage::Controls;
    CHECK(menu_tabs(m, 480, 270).y + 12.0f <= menu_layout(MenuPage::Controls, 480, 270).y);
    m.page = MenuPage::Options;
    CHECK_FALSE(menu_tab_hit(m, 480, 270, 240.0f, 20.0f).has_value());
}

TEST_CASE("Pointing at a row takes the cursor off the Controls tabs") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    press(m, s, MenuInput::Up);
    REQUIRE(m.on_tabs);
    menu_hover(m, 3, 0);
    CHECK_FALSE(m.on_tabs);
    CHECK(m.row == 3);
}

TEST_CASE("Controls: select captures a key; Esc cancels, Delete clears, reserved are ignored") {
    Menu m;
    Settings s;
    open_menu(m);
    m.page = MenuPage::Controls;
    m.row = static_cast<int>(Action::Guns);
    press(m, s, MenuInput::Right); // the second slot
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    REQUIRE(m.capturing);
    CHECK(menu_key(m, kScanF1, s) == MenuAction::None); // reserved: still waiting
    CHECK(m.capturing);
    CHECK(menu_key(m, 13, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(m.capturing);
    CHECK(s.keys[static_cast<std::size_t>(Action::Guns)] == KeyPair{29, 13});
    press(m, s, MenuInput::Select);
    CHECK(menu_key(m, kScanEscape, s) == MenuAction::None);
    CHECK_FALSE(m.capturing);
    CHECK(s.keys[static_cast<std::size_t>(Action::Guns)].alt == 13);
    press(m, s, MenuInput::Select);
    CHECK(menu_key(m, kScanDelete, s) == MenuAction::SettingsChanged);
    CHECK(s.keys[static_cast<std::size_t>(Action::Guns)].alt == kNoKey);
    m.row = kControlsReset;
    press(m, s, MenuInput::Select);
    CHECK(s.keys == default_keys());
    press(m, s, MenuInput::Back);
    CHECK(m.page == MenuPage::Options);
}

TEST_CASE("Controls: a slot waiting for a key takes a mouse button, and Reset removes it (#445)") {
    Menu m;
    Settings s;
    open_menu(m);
    m.page = MenuPage::Controls;
    m.row = static_cast<int>(Action::Guns);
    m.slot = 1;
    press(m, s, MenuInput::Select);
    REQUIRE(m.capturing);
    CHECK(menu_key(m, mouse_code(6), s) == MenuAction::None); // no such button: still waiting
    CHECK(m.capturing);
    CHECK(menu_key(m, mouse_code(1), s) == MenuAction::SettingsChanged);
    CHECK_FALSE(m.capturing);
    CHECK(s.keys[static_cast<std::size_t>(Action::Guns)] == KeyPair{29, mouse_code(1)});
    CHECK(menu_input(m, MenuInput::Clear, s) == MenuAction::SettingsChanged); // Delete
    CHECK(s.keys[static_cast<std::size_t>(Action::Guns)].alt == kNoKey);
    press(m, s, MenuInput::Select);
    CHECK(menu_key(m, mouse_code(4), s) == MenuAction::SettingsChanged);
    m.row = kControlsReset;
    press(m, s, MenuInput::Select);
    CHECK(s.keys == default_keys());
    // A double-click on a slot starts its wait and doesn't bind LMB (owner): its second click comes
    // within a third of a second. Other buttons, a later click and a wait a key started all count.
    constexpr std::uint64_t kAt = 5'000'000'000;
    CHECK(double_click(mouse_code(1), kAt, kAt + 100'000'000));
    CHECK(double_click(mouse_code(1), kAt, kAt + 332'000'000));
    CHECK_FALSE(double_click(mouse_code(1), kAt, kAt + 334'000'000));
    CHECK_FALSE(double_click(mouse_code(3), kAt, kAt + 100'000'000));
    CHECK_FALSE(double_click(mouse_code(1), 0, 100'000'000));
    // Not a pad's binding: the Controller tab waits for a pad button.
    m.page = MenuPage::Controller;
    m.row = kPadFirstAction;
    press(m, s, MenuInput::Select);
    REQUIRE(m.capturing);
    CHECK(menu_key(m, mouse_code(1), s) == MenuAction::None);
    CHECK(m.capturing);
}

TEST_CASE("In training, the pause page has the setup and a way out") {
    Menu m;
    Settings s;
    m.training = true;
    CHECK(menu_rows(MenuPage::Pause, true) == 7);
    open_menu(m);
    press(m, s, MenuInput::Down, 2); // training options
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Training);
    CHECK_FALSE(m.preflight);
    press(m, s, MenuInput::Back); // to the pause page, on Training setup
    CHECK(m.page == MenuPage::Pause);
    CHECK(pause_item(true, m.row) == PauseItem::Setup);
    press(m, s, MenuInput::Down); // options, and back to it
    press(m, s, MenuInput::Select);
    press(m, s, MenuInput::Back);
    CHECK(pause_item(true, m.row) == PauseItem::Options);
    press(m, s, MenuInput::Down); // leave
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::LeaveTraining);
    CHECK(m.page == MenuPage::Closed);
}

TEST_CASE("Training Options before flying leaves out your plane, and flies the range") {
    Menu m;
    Settings s;
    open_training(m, Nation::Germany);
    REQUIRE(m.page == MenuPage::Training);
    CHECK(m.preflight);
    // No "their nation" row, and no bomber rows while bombers are out (#283).
    CHECK(menu_rows(m.page, false, true) == kTrainRows - 3 - (kBombersInGame ? 0 : 3));
    // From the hangar's Rules (#234) it opens on the first setting, enemy fighters, not on Fly.
    CHECK(m.row == 0);
    CHECK(training_item(m, m.row) == kTrainFighters);
    m.row = training_line(m, kTrainFly);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::StartTraining);

    open_training(m, Nation::Germany);
    CHECK(training_item(m, m.row) == kTrainFighters);
    press(m, s, MenuInput::Left); // from off round to six
    CHECK(s.range.fighters == kRangeMaxFighters);
    CHECK(s.range.plane == -1); // the plane was picked on the plane screen
    CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::LeaveTraining);
}

TEST_CASE("Mid-flight, Training Options changes everything and goes back to the pause page") {
    Menu m;
    Settings s;
    m.training = true;
    m.home = Nation::Germany;
    open_menu(m);
    press(m, s, MenuInput::Down, 2);
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Training);
    CHECK_FALSE(m.preflight);
    m.row = kTrainPlane; // from your hangar's first, the Ar 65E, on round every line
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.range.plane == static_cast<int>(PlaneId::He51B));
    press(m, s, MenuInput::Left, 13); // back past the Ar 65E to the US line's first
    CHECK(s.range.plane == static_cast<int>(PlaneId::P12E));
    m.row = training_line(m, kTrainStyle);
    press(m, s, MenuInput::Right);
    CHECK(s.range.style == 0);
    m.row = training_line(m, kTrainDamage);
    press(m, s, MenuInput::Select);
    CHECK(s.range.damage);
    m.row = kTrainUpgrades;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Fit); // the fitting screen (#262)
    CHECK(m.page == MenuPage::Training);
    m.row = training_line(m, kTrainFly);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Resume);
}

TEST_CASE("Main menu asks twice in a campaign run, once in training") {
    Menu m;
    Settings s;
    open_menu(m);
    m.row = kPauseMain;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(m.confirm_main);
    press(m, s, MenuInput::Down); // moving away takes the question back
    press(m, s, MenuInput::Up);
    CHECK_FALSE(m.confirm_main);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::MainMenu);
    CHECK(m.page == MenuPage::Closed);
    m.training = true;
    open_menu(m);
    m.row = pause_row(true, PauseItem::MainMenu);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::MainMenu);
}

TEST_CASE("The options opened from the title close back to it") {
    Menu m;
    Settings s;
    open_options(m);
    CHECK(m.page == MenuPage::Options);
    CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::Resume);
    CHECK(m.page == MenuPage::Closed);
    open_options(m);
    m.row = kOptionsBack;
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Resume);
    open_menu(m); // from a flight again, Back goes to the pause page
    m.row = kPauseOptions;
    press(m, s, MenuInput::Select);
    press(m, s, MenuInput::Back);
    CHECK(m.page == MenuPage::Pause);
}

TEST_CASE("Training Options fits the view") {
    const MenuLayout l = menu_layout(MenuPage::Training, 480, 270);
    CHECK(l.y - 20.0f >= 0.0f);
    CHECK(l.y + static_cast<float>(menu_rows(MenuPage::Training)) * l.row_h + 18.0f <= 270.0f);
    // With "their nation", the longest: its whole panel (28 above the rows, 24 below).
    const MenuLayout full = menu_layout(MenuPage::Training, 480, 270, true, false, true);
    const int rows = menu_rows(MenuPage::Training, true, false, true);
    CHECK(rows == kTrainRows - (kBombersInGame ? 0 : 3)); // the bomber rows, out for now (#283)
    CHECK(full.y - 28.0f >= 0.0f);
    CHECK(full.y + static_cast<float>(rows) * full.row_h + 24.0f <= 270.0f);
}

TEST_CASE("The mouse: pointing highlights a row and key column, clicking selects it") {
    Menu m;
    Settings s;
    open_menu(m);
    const MenuLayout l = menu_layout(MenuPage::Pause, 480, 270);
    const MenuHit quit = menu_hit(MenuPage::Pause, 480, 270, l.x + 10.0f,
                                  l.y + l.row_h * (static_cast<float>(kPauseQuit) + 0.5f));
    CHECK(quit.row == kPauseQuit);
    menu_hover(m, quit.row, quit.slot);
    CHECK(m.row == kPauseQuit);
    CHECK(menu_click(m, quit.row, quit.slot, s) == MenuAction::Quit);
    CHECK(menu_hit(MenuPage::Pause, 480, 270, 2.0f, l.y + 1.0f).row == -1);
    CHECK(menu_hit(MenuPage::Pause, 480, 270, l.x + 10.0f, l.y - 1.0f).row == -1);

    const MenuLayout c = menu_layout(MenuPage::Controls, 480, 270);
    CHECK(c.y >= 28.0f);                                                // room for the title
    CHECK(c.y + static_cast<float>(kControlsRows) * c.row_h <= 250.0f); // and the hint
    const MenuHit second =
        menu_hit(MenuPage::Controls, 480, 270, c.slot_x[1] + 5.0f, c.y + c.row_h * 6.5f);
    CHECK(second.row == static_cast<int>(Action::Guns));
    CHECK(second.slot == 1);
    open_menu(m);
    m.page = MenuPage::Controls;
    CHECK(menu_click(m, second.row, second.slot, s) == MenuAction::None);
    CHECK(m.capturing);
    CHECK(m.slot == 1);
}

TEST_CASE("Clicking a value's < steps back; anywhere else on the row steps on") {
    Settings s;
    Menu m;
    open_menu(m);
    m.page = MenuPage::Gameplay;
    const MenuLayout l = menu_layout(MenuPage::Gameplay, 480, 270);
    const int chars = 8;                                                        // as "Assisted"
    const float left = l.x + l.w - static_cast<float>(chars + 4) * 8.0f - 6.0f; // the "<"
    const float right = l.x + l.w - 10.0f;                                      // the ">"
    CHECK(arrow_dir(l, chars, left + 3.0f) == -1);
    CHECK(arrow_dir(l, chars, right) == 1);
    CHECK(arrow_dir(l, chars, l.x + 10.0f) == 1); // on the name
    CHECK(arrow_dir(l, 0, left + 3.0f) == 1);     // no value, no arrows

    // A tight value, "<value>" (#399): its "<" sits two characters further right.
    const MenuLayout pad = menu_layout(MenuPage::Controller, 480, 270);
    const int twin = 10; // "TWIN STICK"
    const float tight_left = pad.x + pad.w - static_cast<float>(twin + 2) * 8.0f - 6.0f; // the "<"
    CHECK(arrow_dir(pad, twin, tight_left + 3.0f, true) == -1);
    CHECK(arrow_dir(pad, twin, tight_left + 3.0f) == 1);        // taken for spaced, it'd step on
    CHECK(arrow_dir(pad, twin, tight_left + 12.0f, true) == 1); // the value itself steps on

    const AutoLevel start = s.auto_level;
    CHECK(menu_click(m, kGameplayAutoLevel, 0, s, 1) == MenuAction::SettingsChanged);
    const AutoLevel next = s.auto_level;
    CHECK(next != start);
    CHECK(menu_click(m, kGameplayAutoLevel, 0, s, -1) == MenuAction::SettingsChanged);
    CHECK(s.auto_level == start);
    CHECK(menu_click(m, kGameplayAutoLevel, 0, s, -1) == MenuAction::SettingsChanged);
    CHECK(s.auto_level != next); // more than two choices: back is not on
}

TEST_CASE("Options, Display: zoom, fullscreen, units, frame rate, VSync, needle wag, and back") {
    Menu m;
    Settings s;
    open_options(m);
    REQUIRE(m.row == kOptionsDisplay); // the first row (#358)
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
    REQUIRE(m.page == MenuPage::Display);
    CHECK(menu_rows(m.page) == kDisplayRows);

    CHECK(s.zoom == Zoom::Medium);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.zoom == Zoom::Far);
    press(m, s, MenuInput::Right); // round again
    CHECK(s.zoom == Zoom::Close);
    press(m, s, MenuInput::Left);
    CHECK(s.zoom == Zoom::Far);

    press(m, s, MenuInput::Down);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK(s.fullscreen);
    press(m, s, MenuInput::Down);
    press(m, s, MenuInput::Left);
    CHECK(s.units == Units::Metric);
    press(m, s, MenuInput::Down);
    press(m, s, MenuInput::Right);
    CHECK(s.show_fps);
    press(m, s, MenuInput::Down);
    press(m, s, MenuInput::Right);
    CHECK_FALSE(s.vsync);
    press(m, s, MenuInput::Down);
    REQUIRE(m.row == kDisplayWag);
    CHECK(s.needle_wag);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(s.needle_wag);
    // The mouse on a "<" steps back.
    CHECK(menu_click(m, kDisplayZoom, 0, s, -1) == MenuAction::SettingsChanged);
    CHECK(s.zoom == Zoom::Medium);

    CHECK(menu_click(m, kDisplayBack, 0, s) == MenuAction::None);
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsDisplay);
    press(m, s, MenuInput::Select);
    press(m, s, MenuInput::Back);
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsDisplay);
}

TEST_CASE("Esc pauses only while flying: never on the death screen or after the run (#234)") {
    Body b;
    b.outcome = Outcome::Flying;
    CHECK(can_pause(b));
    b.damage.going_down = true; // shot down and falling: the death screen is up
    CHECK_FALSE(can_pause(b));
    b.damage.going_down = false;
    for (const Outcome ended : {Outcome::Crashed, Outcome::LeftArea, Outcome::ReturnedHome,
                                Outcome::ShotDown, Outcome::PilotKilled}) {
        b.outcome = ended;
        CHECK_FALSE(can_pause(b));
    }
}

TEST_CASE("The end menu: its rows, with Hangar only when the run came from the plane screen") {
    Settings s;
    Menu m;
    open_end(m, true);
    CHECK(m.page == MenuPage::End);
    CHECK(m.row == 0); // Fly again, highlighted as it comes up
    CHECK(menu_rows(m) == 5);
    CHECK(end_item(true, 0) == EndItem::FlyAgain);
    CHECK(end_item(true, 1) == EndItem::Hangar);
    CHECK(end_item(true, 2) == EndItem::Options);
    CHECK(end_item(true, 3) == EndItem::MainMenu);
    CHECK(end_item(true, 4) == EndItem::Quit);
    m.training = true; // training's has the same rows
    CHECK(menu_rows(m) == 5);

    open_end(m, false); // a developer's --plane run: no hangar to go back to
    CHECK(menu_rows(m) == 4);
    CHECK(end_item(false, 0) == EndItem::FlyAgain);
    CHECK(end_item(false, 1) == EndItem::Options);
    CHECK(end_item(false, 2) == EndItem::MainMenu);
    CHECK(end_item(false, 3) == EndItem::Quit);
    CHECK(end_row(false, EndItem::Quit) == 3);
    // Down wraps round the four.
    for (int i = 0; i < 4; ++i) {
        (void)menu_input(m, MenuInput::Down, s);
    }
    CHECK(m.row == 0);
}

TEST_CASE("The end menu's rows: fly again, the hangar, main menu and quit act at once") {
    Settings s;
    for (const bool training : {false, true}) {
        Menu m;
        m.training = training;
        open_end(m, true);
        CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Restart);
        CHECK(m.page == MenuPage::Closed);

        open_end(m, true);
        m.row = end_row(true, EndItem::Hangar);
        CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Hangar);
        CHECK(m.page == MenuPage::Closed);

        // No "press again" as the pause page asks in a campaign: the run is already over.
        open_end(m, true);
        m.row = end_row(true, EndItem::MainMenu);
        CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::MainMenu);
        CHECK(m.page == MenuPage::Closed);

        open_end(m, true);
        m.row = end_row(true, EndItem::Quit);
        CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::Quit);

        // The mouse too.
        open_end(m, true);
        CHECK(menu_click(m, end_row(true, EndItem::FlyAgain), 0, s) == MenuAction::Restart);
    }
}

TEST_CASE("Esc, Left and Right do nothing on the end menu: it is the end screen (#234)") {
    Settings s;
    Menu m;
    open_end(m, true);
    m.row = 2;
    for (const MenuInput in : {MenuInput::Back, MenuInput::Left, MenuInput::Right}) {
        CHECK(menu_input(m, in, s) == MenuAction::None);
        CHECK(m.page == MenuPage::End);
        CHECK(m.row == 2);
    }
    // A key press while not capturing a binding does nothing either.
    CHECK(menu_key(m, kScanEscape, s) == MenuAction::None);
    CHECK(m.page == MenuPage::End);
}

TEST_CASE("Options from the end menu come back to it, by Back or Esc, through Display too") {
    Settings s;
    for (const bool hangar : {true, false}) {
        Menu m;
        open_end(m, hangar);
        m.row = end_row(hangar, EndItem::Options);
        CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
        CHECK(m.page == MenuPage::Options);
        CHECK(menu_input(m, MenuInput::Back, s) == MenuAction::None); // Esc
        CHECK(m.page == MenuPage::End);
        CHECK(m.row == end_row(hangar, EndItem::Options));

        (void)menu_input(m, MenuInput::Select, s);
        m.row = kOptionsDisplay;
        (void)menu_input(m, MenuInput::Select, s);
        CHECK(m.page == MenuPage::Display);
        (void)menu_input(m, MenuInput::Back, s);
        CHECK(m.page == MenuPage::Options);
        m.row = kOptionsBack; // the Back row
        CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::None);
        CHECK(m.page == MenuPage::End);
        CHECK(menu_rows(m) == (hangar ? 5 : 4));
    }
    // Pausing a later run: Options go back to the pause page again.
    Menu m;
    open_end(m, true);
    (void)menu_input(m, MenuInput::Select, s); // fly again
    open_menu(m);
    m.row = kPauseOptions;
    (void)menu_input(m, MenuInput::Select, s);
    (void)menu_input(m, MenuInput::Back, s);
    CHECK(m.page == MenuPage::Pause);
}

TEST_CASE("The end menu sits under the summary, above the dashboard, and the mouse finds it") {
    Settings s;
    for (const bool hangar : {true, false}) {
        Menu m;
        open_end(m, hangar);
        const MenuLayout l = menu_layout(m, 480, 270);
        const int rows = menu_rows(m);
        const float play_h = 270.0f - static_cast<float>(kPanelH);
        // The panel, 6 px round the rows, ends inside the play area.
        CHECK(end_menu_top(m, 270) == doctest::Approx(l.y - 6.0f));
        CHECK(l.y + static_cast<float>(rows) * l.row_h + 6.0f <= play_h);
        // Room above it, in the one window, for the plain summary (ten lines, 108 px): from 2 px
        // down to the top of the menu part (an unlock's blank lines go to keep it there, #348).
        CHECK(end_menu_top(m, 270) - 2.0f >= 108.0f);
        // As wide as the plain summary (340 px) with its panel, centred.
        CHECK(l.w + 16.0f == doctest::Approx(340.0f));
        CHECK(l.x == doctest::Approx((480.0f - l.w) * 0.5f));

        const MenuHit last =
            menu_hit(m, 480, 270, l.x + 10.0f, l.y + l.row_h * (static_cast<float>(rows) - 0.5f));
        CHECK(last.row == rows - 1);
        CHECK(menu_hit(m, 480, 270, l.x + 10.0f, l.y + l.row_h * static_cast<float>(rows)).row ==
              -1);
        CHECK(menu_hit(m, 480, 270, l.x - 2.0f, l.y + 1.0f).row == -1);
        menu_hover(m, last.row, 0);
        CHECK(m.row == rows - 1);
        CHECK(menu_click(m, last.row, 0, s) == MenuAction::Quit);
    }
}

TEST_CASE("Training's rows: every shown row is a real one, Back last, none of the bombers' while "
          "they're out (#283)") {
    for (const bool preflight : {true, false}) {
        for (const bool foes : {true, false}) {
            CAPTURE(preflight);
            CAPTURE(foes);
            Menu m;
            m.page = MenuPage::Training;
            m.preflight = preflight;
            m.foe_choice = foes;
            const int rows = menu_rows(m);
            REQUIRE(rows > 0);
            for (int row = 0; row < rows; ++row) {
                const int item = training_item(m, row);
                CHECK(training_line(m, item) == row);
                if (!kBombersInGame) {
                    CHECK(item != kTrainBombers);
                    CHECK(item != kTrainBomberPlane);
                    CHECK(item != kTrainEscorts);
                }
            }
            CHECK(training_item(m, rows - 1) == kTrainBack);
        }
    }
}

TEST_CASE("Changing their nation keeps a saved bomber choice while bombers are out (#283)") {
    if (kBombersInGame) {
        return; // with bombers in, the choice follows the nation (its own test)
    }
    Menu m;
    Settings s;
    s.range.bomber_plane = static_cast<int>(PlaneId::Heyford);
    open_training(m, Nation::Germany, s.range);
    REQUIRE(m.foe_choice);
    m.row = training_line(m, kTrainEnemyNation);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.range.bomber_plane == static_cast<int>(PlaneId::Heyford));
}

TEST_CASE("The end screen is one window: the stats over the menu, which doesn't move") {
    for (const int view_h : {270, 288}) {
        CAPTURE(view_h);
        Menu m;
        open_end(m, true);
        const MenuLayout l = menu_layout(m, 480, view_h);
        const float top = end_menu_top(m, view_h);
        const int menu_rows_n = menu_rows(m);

        // With no stats it is the menu's own panel, as it always was.
        const EndWindow bare = end_window(m, 480, view_h);
        CHECK(bare.w == 340.0f);
        CHECK(bare.x == 70.0f);
        CHECK(bare.y == doctest::Approx(top));
        CHECK(bare.h == doctest::Approx(static_cast<float>(menu_rows_n) * l.row_h + 12.0f));

        // Ten stats rows (a plain summary) grow it upward from the same bottom.
        for (int n = 0; n < 10; ++n) {
            m.end_rows.push_back(SummaryRow{"A STATS ROW", ""});
        }
        const EndWindow win = end_window(m, 480, view_h);
        CHECK(win.w == 340.0f);
        CHECK(win.divider_y == doctest::Approx(top)); // the menu's own panel starts here
        CHECK(win.y == doctest::Approx(top - 108.0f));
        CHECK(win.y + win.h == doctest::Approx(bare.y + bare.h)); // the bottom hasn't moved
        CHECK(win.stats_x == 70.0f);
        CHECK(win.y >= 2.0f); // it fits under the top of the screen, with room to spare
        // And the menu's own rows are exactly where they were: the mouse still finds them.
        const MenuLayout after = menu_layout(m, 480, view_h);
        CHECK(after.y == doctest::Approx(l.y));
        CHECK(after.row_h == doctest::Approx(l.row_h));
        CHECK(win.y + win.h <= static_cast<float>(view_h) - static_cast<float>(kPanelH));
    }
}

TEST_CASE("The room the game gives the stats, and what fits in it, at the two windows we know") {
    // main.cpp fits the stats into `end_menu_top - 2`: the room from 2 px down to the menu part.
    Menu m;
    open_end(m, true);
    CHECK(end_menu_top(m, 270) - 2.0f == 112.0f); // a 1080p window, the smallest view
    CHECK(end_menu_top(m, 288) - 2.0f == 130.0f); // the owner's window

    const auto window_of = [&m](int unlocks, bool at_base, int view_h) {
        Summary s;
        s.outcome = at_base ? Outcome::ReturnedHome : Outcome::ShotDown;
        s.stood_down = at_base;
        s.kept = true; // a saved game: the nation's points row
        s.nation = Nation::UK;
        s.reason = at_base ? "" : "TAIL CUT LOOSE";
        const std::vector<std::string> notices = {
            "TOUR COMPLETE - NO. 87 SQN NIGHT FIGHTER UNLOCKED", "ACE ACHIEVED - P-26A UNLOCKED"};
        s.unlocks.assign(notices.begin(), notices.begin() + unlocks);
        m.end_rows = fit_summary(s, summary_chars(480), end_menu_top(m, view_h) - 2.0f);
        return end_window(m, 480, view_h);
    };
    for (const int view_h : {270, 288}) {
        CAPTURE(view_h);
        CHECK(window_of(0, false, view_h).y >= 2.0f); // a plain run
        CHECK(window_of(1, false, view_h).y >= 2.0f); // the owner's screenshot
        CHECK(window_of(2, true, view_h).y >= 2.0f);  // two unlocks, ending at base
    }
    CHECK(window_of(2, false, 288).y >= 2.0f);
    // The documented limit: two unlocks, not at base, at the smallest view, 6 px over: the window
    // runs 4 px off the top of the screen, which its 5 px of padding hides, never under the menu.
    const EndWindow tight = window_of(2, false, 270);
    CHECK(tight.y == doctest::Approx(-4.0f));
    CHECK(tight.y + 5.0f >= 0.0f);
    CHECK(tight.divider_y == doctest::Approx(end_menu_top(m, 270)));
}

TEST_CASE("The end window widens for a long notice, and the menu stays centred in it") {
    Menu m;
    open_end(m, true);
    m.end_rows.push_back(SummaryRow{"TOUR COMPLETE - NO. 87 SQN NIGHT FIGHTER UNLOCKED", ""});
    const EndWindow win = end_window(m, 480, 270);
    CHECK(win.w == doctest::Approx(49.0f * 8.0f + 16.0f));  // 408
    CHECK(win.x + win.w * 0.5f == doctest::Approx(240.0f)); // centred, as the menu is
    CHECK(win.stats_x == 70.0f); // the label and value columns keep their 340 px frame
    // Never wider than the view.
    const EndWindow narrow = end_window(m, 300, 270);
    CHECK(narrow.w <= 296.0f);
}

TEST_CASE("The Controller tab: pick your pad, bind a button, clear one, reset and back") {
    Menu m;
    Settings s;
    open_options(m);
    press(m, s, MenuInput::Down, 2); // past Audio
    CHECK(m.row == kOptionsControls);
    m.pad_last = true; // a pad touched last: Controls opens on its Controller tab (#358)
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Controller);
    CHECK(menu_rows(m) == kPadRows);
    m.pads = {"DualSense", "Xbox"};
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(m.pad == 1);
    CHECK(s.pad.name == "Xbox");
    m.row = kPadFirstAction; // Guns
    press(m, s, MenuInput::Select);
    REQUIRE(m.capturing);
    CHECK(menu_key(m, 4, s) == MenuAction::None); // a key isn't a button
    CHECK(menu_pad(m, PadButton::B, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(m.capturing);
    CHECK(pad_button_of(s.pad, Action::Guns) == PadButton::B);
    press(m, s, MenuInput::Select);
    CHECK(menu_pad(m, PadButton::Start, s) == MenuAction::None); // cancels
    CHECK_FALSE(m.capturing);
    CHECK(pad_button_of(s.pad, Action::Guns) == PadButton::B);
    CHECK(menu_input(m, MenuInput::Clear, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(pad_button_of(s.pad, Action::Guns));
    m.row = kPadReset;
    press(m, s, MenuInput::Select);
    CHECK(s.pad.buttons == default_pad_buttons());
    m.row = kPadBack;
    press(m, s, MenuInput::Select);
    CHECK(m.page == MenuPage::Options);
    CHECK(m.row == kOptionsControls);
}

TEST_CASE("The Controller tab's dead zone goes round all four, from Small") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    menu_tab(m, ControlsTab::Controller); // E or RB
    REQUIRE(m.page == MenuPage::Controller);
    m.row = kPadDeadZone;
    CHECK(s.pad.dead_zone == DeadZone::Small);
    press(m, s, MenuInput::Right);
    CHECK(s.pad.dead_zone == DeadZone::Medium);
    press(m, s, MenuInput::Right);
    CHECK(s.pad.dead_zone == DeadZone::Large);
    press(m, s, MenuInput::Right);
    CHECK(s.pad.dead_zone == DeadZone::None);
    press(m, s, MenuInput::Right);
    CHECK(s.pad.dead_zone == DeadZone::Small);
    press(m, s, MenuInput::Left);
    CHECK(s.pad.dead_zone == DeadZone::None);
}

TEST_CASE("The Controller tab's stick layout, below the pad: Classic and Twin stick either way, "
          "kept by Reset (#399)") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    menu_tab(m, ControlsTab::Controller);
    REQUIRE(m.page == MenuPage::Controller);
    CHECK(kPadLayout == kPadRow + 1); // just below the pad choice
    press(m, s, MenuInput::Down);
    REQUIRE(m.row == kPadLayout);
    CHECK(s.pad.layout == StickLayout::Classic);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.pad.layout == StickLayout::Twin);
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.pad.layout == StickLayout::Classic); // round again
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK(s.pad.layout == StickLayout::Twin);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged); // Enter steps on
    CHECK(s.pad.layout == StickLayout::Classic);
    press(m, s, MenuInput::Right);
    REQUIRE(s.pad.layout == StickLayout::Twin);
    // Reset buttons puts back only the buttons.
    m.row = kPadReset;
    press(m, s, MenuInput::Select);
    CHECK(s.pad.layout == StickLayout::Twin);
}

TEST_CASE("Combined fire is one setting on both Controls tabs, kept by their resets (#444)") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsControls;
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Controls);
    // The Keyboard tab: below the keys, above Reset.
    CHECK(kControlsCombined == static_cast<int>(kActions));
    CHECK(kControlsReset == kControlsCombined + 1);
    m.row = static_cast<int>(kActions) - 1;
    press(m, s, MenuInput::Down);
    REQUIRE(m.row == kControlsCombined);
    CHECK_FALSE(s.combined_fire);
    const int slot = m.slot;
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK(s.combined_fire);
    CHECK(menu_input(m, MenuInput::Left, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(s.combined_fire);
    CHECK(m.slot == slot); // not the keys' two columns
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK(s.combined_fire);
    CHECK_FALSE(m.capturing); // a setting, not a key to bind
    CHECK(menu_input(m, MenuInput::Clear, s) == MenuAction::None);
    CHECK(s.combined_fire);
    CHECK(s.keys == default_keys());
    // A click changes it too, on either arrow.
    CHECK(menu_click(m, kControlsCombined, 1, s, -1) == MenuAction::SettingsChanged);
    CHECK_FALSE(s.combined_fire);
    CHECK(menu_click(m, kControlsCombined, 1, s, 1) == MenuAction::SettingsChanged);
    CHECK(s.combined_fire);
    m.row = kControlsReset;
    press(m, s, MenuInput::Select);
    CHECK(s.combined_fire);
    // The Controller tab: the same setting, just above Fire guns.
    menu_tab(m, ControlsTab::Controller);
    REQUIRE(m.page == MenuPage::Controller);
    CHECK(kPadCombined + 1 == kPadFirstAction);
    CHECK(kPadActions[0] == Action::Guns);
    m.row = kPadCombined;
    CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
    CHECK_FALSE(s.combined_fire);
    CHECK(menu_input(m, MenuInput::Select, s) == MenuAction::SettingsChanged);
    CHECK(s.combined_fire);
    CHECK_FALSE(m.capturing);
    m.row = kPadReset;
    press(m, s, MenuInput::Select);
    CHECK(s.combined_fire);
    CHECK(s.pad.buttons == default_pad_buttons());
}

TEST_CASE("The Controls tabs' rows and hints fit the smallest view (#444)") {
    const MenuLayout keys = menu_layout(MenuPage::Controls, 480, 270);
    CHECK(keys.y + static_cast<float>(kControlsRows) * keys.row_h + 18.0f <= 270.0f);
    // The Controller tab's rows end above its hint line, 257 px down (game/pad_view.cpp).
    const MenuLayout pad = menu_layout(MenuPage::Controller, 480, 270);
    CHECK(pad.y + static_cast<float>(kPadRows) * pad.row_h <= 257.0f);
}

TEST_CASE("A Controller row's value too wide for its label drops its arrows' spaces (#399)") {
    const float w = menu_layout(MenuPage::Controller, 480, 270).w;
    CHECK(value_tight(12, 10, w));      // STICK LAYOUT <TWIN STICK>
    CHECK_FALSE(value_tight(12, 7, w)); // STICK LAYOUT < CLASSIC >
    CHECK(value_tight(14, 8, w));       // STICK RESPONSE <STRAIGHT>, which overlapped before
    CHECK_FALSE(value_tight(14, 6, w)); // STICK RESPONSE < CURVED >
    CHECK_FALSE(value_tight(3, 16, w)); // PAD < NO PAD CONNECTED >
    CHECK(value_tight(3, 18, w));       // PAD <an 18-character pad name>
    CHECK_FALSE(value_tight(17, 3, w)); // INVERT DIVE/CLIMB < OFF >
}

TEST_CASE("Auto-leveling offers Joystick Relative only with a pad, and changes the pad's choice "
          "(#325)") {
    Menu m;
    Settings s;
    open_options(m);
    m.row = kOptionsGameplay;
    press(m, s, MenuInput::Select);
    REQUIRE(m.page == MenuPage::Gameplay);
    REQUIRE(m.row == kGameplayAutoLevel);
    // No pad: the keyboard's four, round and round; the pad's choice is untouched.
    for (int i = 0; i < 8; ++i) {
        CHECK(menu_input(m, MenuInput::Right, s) == MenuAction::SettingsChanged);
        CHECK(s.auto_level != AutoLevel::Joystick);
    }
    CHECK(s.auto_level == AutoLevel::On); // eight steps round four choices
    CHECK(s.pad_level == AutoLevel::Joystick);
    // A pad: the pad's five, starting from Joystick Relative; the keyboard's stays as it was.
    m.pads = {"DualSense"};
    CHECK(auto_level_in_use(s, true) == AutoLevel::Joystick);
    menu_input(m, MenuInput::Right, s);
    CHECK(s.pad_level == AutoLevel::On); // round from the last to the first
    menu_input(m, MenuInput::Left, s);
    CHECK(s.pad_level == AutoLevel::Joystick);
    menu_input(m, MenuInput::Left, s);
    CHECK(s.pad_level == AutoLevel::Off);
    CHECK(s.auto_level == AutoLevel::On);
    CHECK(auto_level_in_use(s, true) == AutoLevel::Off);
    CHECK(auto_level_in_use(s, false) == AutoLevel::On);
}

TEST_CASE("A network game's pause page has no Restart; the host's has Players (#338 PR 7)") {
    Settings s;
    Menu player;
    player.network = 1;
    open_menu(player);
    CHECK(menu_rows(player) == 4);
    CHECK(pause_item(false, 0, 1) == PauseItem::Resume);
    CHECK(pause_item(false, 1, 1) == PauseItem::Options);
    CHECK(pause_item(false, 2, 1) == PauseItem::MainMenu);
    CHECK(pause_item(false, 3, 1) == PauseItem::Quit);
    for (int row = 0; row < menu_rows(player); ++row) {
        CHECK(pause_item(false, row, 1) != PauseItem::Restart);
        CHECK(pause_item(false, row, 1) != PauseItem::Players);
    }
    Menu host;
    host.network = 2;
    open_menu(host);
    CHECK(menu_rows(host) == 5);
    press(host, s, MenuInput::Down);
    CHECK(pause_item(false, host.row, 2) == PauseItem::Players);
    // Players keeps the menu open under its page.
    CHECK(menu_input(host, MenuInput::Select, s) == MenuAction::Players);
    CHECK(host.page == MenuPage::Pause);
    // Options' Back comes back to Options' row on the host's page.
    host.row = pause_row(false, PauseItem::Options, 2);
    CHECK(host.row == 2);
    (void)menu_input(host, MenuInput::Select, s);
    REQUIRE(host.page == MenuPage::Options);
    (void)menu_input(host, MenuInput::Back, s);
    CHECK(host.page == MenuPage::Pause);
    CHECK(host.row == 2);
    // Singleplayer's is as it was.
    Menu solo;
    open_menu(solo);
    CHECK(menu_rows(solo) == kPauseRows);
    CHECK(pause_item(false, 1) == PauseItem::Restart);
}
