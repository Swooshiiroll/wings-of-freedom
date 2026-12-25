#include "core/settings.hpp"

#include <cstddef>
#include <string>

#include <doctest/doctest.h>

using namespace wof;

namespace {
KeyPair keys_of(const Settings& s, Action a) {
    return s.keys[static_cast<std::size_t>(a)];
}
} // namespace

TEST_CASE("The default keys are the design's, auto-leveling On and both aims Forgiving") {
    const Settings s;
    CHECK(keys_of(s, Action::TurnLeft) == KeyPair{80, 0});  // Left
    CHECK(keys_of(s, Action::TurnRight) == KeyPair{79, 0}); // Right
    CHECK(keys_of(s, Action::Dive) == KeyPair{82, 0});      // Up: the stick forward
    CHECK(keys_of(s, Action::Climb) == KeyPair{81, 0});     // Down
    CHECK(keys_of(s, Action::ThrottleUp) == KeyPair{225, 229});
    CHECK(keys_of(s, Action::Guns) == KeyPair{29, 0});       // Z
    CHECK(keys_of(s, Action::Heavy) == KeyPair{27, 0});      // X
    CHECK(keys_of(s, Action::SwitchHeavy) == KeyPair{6, 0}); // C
    CHECK(keys_of(s, Action::NextWave) == KeyPair{17, 0});   // N
    CHECK(keys_of(s, Action::NextTarget) == KeyPair{23, 0}); // T
    CHECK(s.targeting);
    CHECK(s.auto_targeting == AutoTargeting::Off);
    CHECK(s.cockpit == CockpitMode::Full);
    CHECK(s.auto_level == AutoLevel::On);
    CHECK(s.your_aim == HeightRule::Forgiving);
    CHECK(s.enemy_aim == HeightRule::Forgiving);
    CHECK(s.collisions);
}

TEST_CASE("The settings file round-trips") {
    Settings s;
    s.auto_level = AutoLevel::AssistGlide;
    s.your_aim = HeightRule::Strict;
    s.collisions = false;
    s.targeting = false;
    s.auto_targeting = AutoTargeting::Hard;
    s.cockpit = CockpitMode::LooksOnly;
    s.enemy_aim = HeightRule::AutoAim;
    s.units = Units::Metric;
    CHECK(bind_key(s.keys, Action::Guns, 1, 13));
    clear_key(s.keys, Action::ThrottleUp, 1);
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(s), back, errors));
    CHECK(errors.empty());
    CHECK(back == s);
}

TEST_CASE("Japan is written and read back, as your nation and as the range's enemy") {
    Settings s;
    s.nation = Nation::Japan;
    s.range.enemy_nation = static_cast<int>(Nation::Japan);
    const std::string text = to_settings(s);
    CHECK(text.find("\nnation = jp\n") != std::string::npos);
    CHECK(text.find("training.enemy_nation = jp\n") != std::string::npos);
    Settings back;
    std::string errors;
    CHECK(from_settings(text, back, errors));
    CHECK(errors.empty());
    CHECK(back.nation == Nation::Japan);
    CHECK(back.range.enemy_nation == static_cast<int>(Nation::Japan));
}

TEST_CASE("A new action starts unbound if the settings already use its key") {
    Settings s;
    std::string errors;
    CHECK(from_settings("keys_version = 2\nkey.guns = 17 0\n", s,
                        errors)); // N, from before Next wave existed
    CHECK(keys_of(s, Action::Guns) == KeyPair{17, 0});
    CHECK(keys_of(s, Action::NextWave) == KeyPair{0, 0});
    Settings chosen;
    CHECK(
        from_settings("keys_version = 2\nkey.guns = 9 17\nkey.next_wave = 8 0\n", chosen, errors));
    CHECK(keys_of(chosen, Action::NextWave) == KeyPair{8, 0});
    CHECK(keys_of(chosen, Action::Guns) == KeyPair{9, 17});
}

TEST_CASE("Bad settings lines are reported and the rest still load") {
    Settings s;
    std::string errors;
    CHECK_FALSE(from_settings("auto_level = off\n"
                              "your_aim = sideways\n"
                              "key.guns = 41 0\n" // Esc is reserved
                              "key.nothing = 4\n"
                              "colour = red\n"
                              "just words\n"
                              "key.dive = 20\n"
                              "keys_version = 2\n",
                              s, errors));
    CHECK(s.auto_level == AutoLevel::Off);
    CHECK(s.your_aim == HeightRule::Forgiving);
    CHECK(keys_of(s, Action::Guns) == KeyPair{29, 0});
    CHECK(keys_of(s, Action::Dive) == KeyPair{20, 0});
    CHECK(errors.find("line 2: your_aim: bad value sideways") != std::string::npos);
    CHECK(errors.find("line 3: key.guns: bad value 41 0") != std::string::npos);
    CHECK(errors.find("line 4: unknown key key.nothing") != std::string::npos);
    CHECK(errors.find("line 5: unknown key colour") != std::string::npos);
    CHECK(errors.find("line 6: expected key = value") != std::string::npos);
}

TEST_CASE("Binding a key already in use moves it here; reserved keys are refused") {
    Settings s;
    CHECK(bind_key(s.keys, Action::Guns, 0, 80)); // Left, which turned left
    CHECK(keys_of(s, Action::Guns).main == 80);
    CHECK(keys_of(s, Action::TurnLeft).main == kNoKey);
    CHECK(bind_key(s.keys, Action::Guns, 1, 80)); // to the second slot of the same action
    CHECK(keys_of(s, Action::Guns) == KeyPair{0, 80});
    CHECK_FALSE(bind_key(s.keys, Action::Guns, 0, kScanEscape));
    CHECK_FALSE(bind_key(s.keys, Action::Guns, 0, kScanF1));
    CHECK_FALSE(bind_key(s.keys, Action::Guns, 0, kScanF12));
    CHECK(keys_of(s, Action::Guns) == KeyPair{0, 80});
    s.keys = default_keys();
    CHECK(s == Settings{});
}

TEST_CASE("A saved dashboard size from before is ignored without complaint") {
    Settings s;
    std::string errors;
    CHECK(from_settings("panel_size = 96", s, errors));
    CHECK(errors.empty());
}

TEST_CASE("Keys saved under the old scheme are replaced by the new ones, once") {
    Settings s;
    std::string errors;
    CHECK(from_settings("auto_level = off\nkey.turn_left = 4 0\nkey.guns = 9 0\n", s, errors));
    CHECK(errors.empty());
    CHECK(s.auto_level == AutoLevel::Off); // everything else is kept
    CHECK(s.keys == default_keys());
    // Saved again, they're the new scheme's and your rebinding stays.
    CHECK(bind_key(s.keys, Action::Guns, 0, 9));
    Settings back;
    CHECK(from_settings(to_settings(s), back, errors));
    CHECK(keys_of(back, Action::Guns).main == 9);
}

TEST_CASE("The display settings: medium zoom, a window, no counter, VSync, and + and - to zoom") {
    const Settings s;
    CHECK(s.zoom == Zoom::Medium);
    CHECK_FALSE(s.fullscreen);
    CHECK_FALSE(s.show_fps);
    CHECK(s.vsync);
    CHECK(keys_of(s, Action::ZoomIn) == KeyPair{46, 87});  // = (+) and keypad +
    CHECK(keys_of(s, Action::ZoomOut) == KeyPair{45, 86}); // - and keypad -

    Settings chosen;
    chosen.zoom = Zoom::Far;
    chosen.fullscreen = true;
    chosen.show_fps = true;
    chosen.vsync = false;
    CHECK(s.needle_wag);
    chosen.needle_wag = false;
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(chosen), back, errors));
    CHECK(back == chosen);
    Settings old; // a file from before the setting: it keeps its needles wagging
    CHECK(from_settings("vsync = off\n", old, errors));
    CHECK(old.needle_wag);
    CHECK_FALSE(from_settings("zoom = wide\nvsync = maybe\n", back, errors));
    CHECK(back == chosen);
}

TEST_CASE("Navigation Tips: on by default, saved, and on for a file from before it (#358)") {
    const Settings s;
    CHECK(s.nav_tips);
    CHECK(to_settings(s).find("navigation_tips = on\n") != std::string::npos);
    Settings off;
    off.nav_tips = false;
    const std::string text = to_settings(off);
    CHECK(text.find("navigation_tips = off\n") != std::string::npos);
    Settings back;
    std::string errors;
    CHECK(from_settings(text, back, errors));
    CHECK_FALSE(back.nav_tips);
    CHECK(back == off);
    Settings old; // no key: the tips show
    CHECK(from_settings("vsync = off\n", old, errors));
    CHECK(old.nav_tips);
    Settings bad;
    CHECK_FALSE(from_settings("navigation_tips = maybe\n", bad, errors));
    CHECK(bad.nav_tips);
}

TEST_CASE("Kill Feed: on by default, saved, and on for a file from before it (#469)") {
    const Settings s;
    CHECK(s.kill_feed);
    CHECK(to_settings(s).find("kill_feed = on\n") != std::string::npos);
    Settings off;
    off.kill_feed = false;
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(off), back, errors));
    CHECK_FALSE(back.kill_feed);
    CHECK(back == off);
    Settings old; // no key
    CHECK(from_settings("vsync = off\n", old, errors));
    CHECK(old.kill_feed);
    Settings bad;
    CHECK_FALSE(from_settings("kill_feed = maybe\n", bad, errors));
    CHECK(bad.kill_feed);
}

TEST_CASE("Audio: the owner's defaults, saved, and kept for a file from before it (#210)") {
    const Settings s;
    CHECK(s.master_volume == 100);
    CHECK(s.effects_volume == 100);
    CHECK(s.music_volume == 70);
    CHECK_FALSE(s.mute);
    CHECK(s.quiet_in_background);
    const std::string text = to_settings(s);
    CHECK(text.find("master_volume = 100\n") != std::string::npos);
    CHECK(text.find("music_volume = 70\n") != std::string::npos);
    CHECK(text.find("mute = off\n") != std::string::npos);
    CHECK(text.find("quiet_in_background = on\n") != std::string::npos);
    Settings chosen;
    chosen.master_volume = 40;
    chosen.effects_volume = 0;
    chosen.music_volume = 100;
    chosen.mute = true;
    chosen.quiet_in_background = false;
    chosen.sound_mode = SoundMode::Simulation;
    chosen.engines_volume = 60; // the type volumes (#407)
    chosen.guns_volume = 0;
    chosen.explosions_volume = 30;
    chosen.wind_cues_volume = 90;
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(chosen), back, errors));
    CHECK(errors.empty());
    CHECK(back == chosen);
    CHECK(to_settings(chosen).find("sound_mode = simulation\n") != std::string::npos);
    Settings old; // no audio keys: the defaults
    CHECK(from_settings("vsync = off\n", old, errors));
    CHECK(old.master_volume == 100);
    CHECK(old.music_volume == 70);
    CHECK(old.quiet_in_background);
    CHECK(old.sound_mode == SoundMode::Arcade); // the owner's default (#407)
    CHECK(old.engines_volume == 100);           // and the type volumes' (#407)
    CHECK(old.guns_volume == 100);
    CHECK(old.explosions_volume == 100);
    CHECK(old.wind_cues_volume == 100);
}

TEST_CASE("The type volumes read onto the bar's steps; a bad one is reported (#407)") {
    Settings s;
    std::string errors;
    CHECK(from_settings("engines_volume = 44\nguns_volume = 0\nexplosions_volume = 100\n"
                        "wind_cues_volume = 55\n",
                        s, errors));
    CHECK(s.engines_volume == 40);
    CHECK(s.guns_volume == 0);
    CHECK(s.explosions_volume == 100);
    CHECK(s.wind_cues_volume == 60);
    Settings bad;
    CHECK_FALSE(from_settings("guns_volume = 120\n", bad, errors));
    CHECK(bad.guns_volume == 100);
    CHECK(errors.find("guns_volume: bad value 120") != std::string::npos);
}

TEST_CASE("Sound Mode reads arcade and simulation; anything else is reported (#407)") {
    Settings s;
    std::string errors;
    CHECK(from_settings("sound_mode = simulation\n", s, errors));
    CHECK(s.sound_mode == SoundMode::Simulation);
    CHECK(from_settings("sound_mode = arcade\n", s, errors));
    CHECK(s.sound_mode == SoundMode::Arcade);
    Settings bad;
    CHECK_FALSE(from_settings("sound_mode = cockpit\n", bad, errors));
    CHECK(bad.sound_mode == SoundMode::Arcade);
    CHECK(errors.find("sound_mode") != std::string::npos);
}

TEST_CASE("Audio: a volume off the bar's steps goes to the nearest; a bad one is reported") {
    Settings s;
    std::string errors;
    CHECK(from_settings("master_volume = 44\neffects_volume = 45\nmusic_volume = 5\n", s, errors));
    CHECK(s.master_volume == 40);
    CHECK(s.effects_volume == 50);
    CHECK(s.music_volume == 10);
    Settings bad;
    CHECK_FALSE(
        from_settings("master_volume = 101\nmusic_volume = loud\nmute = maybe\n", bad, errors));
    CHECK(bad.master_volume == 100);
    CHECK(bad.music_volume == 70);
    CHECK_FALSE(bad.mute);
    CHECK(errors.find("master_volume: bad value 101") != std::string::npos);
    CHECK(errors.find("music_volume: bad value loud") != std::string::npos);
}

TEST_CASE("Combined fire is off, saved, and off in a file from before it (#444)") {
    const Settings s;
    CHECK_FALSE(s.combined_fire);
    CHECK(to_settings(s).find("combined_fire = off\n") != std::string::npos);
    Settings on;
    on.combined_fire = true;
    const std::string text = to_settings(on);
    CHECK(text.find("combined_fire = on\n") != std::string::npos);
    Settings back;
    std::string errors;
    CHECK(from_settings(text, back, errors));
    CHECK(back.combined_fire);
    CHECK(back == on);
    Settings old;
    CHECK(from_settings("navigation_tips = on\n", old, errors));
    CHECK_FALSE(old.combined_fire);
    Settings bad;
    CHECK_FALSE(from_settings("combined_fire = maybe\n", bad, errors));
    CHECK_FALSE(bad.combined_fire);
}

TEST_CASE("Mouse buttons have codes past the keys', under the owner's names (#445)") {
    CHECK(mouse_code(1) == 512); // SDL's order: left, middle, right and the two side buttons
    CHECK(mouse_code(5) == 516);
    CHECK(mouse_code(5) < kKeyCodes);
    CHECK(mouse_code(0) == kNoKey);
    CHECK(mouse_code(6) == kNoKey);
    CHECK(std::string(mouse_name(mouse_code(1))) == "LMB");
    CHECK(std::string(mouse_name(mouse_code(2))) == "MMB");
    CHECK(std::string(mouse_name(mouse_code(3))) == "RMB");
    CHECK(std::string(mouse_name(mouse_code(4))) == "MB4");
    CHECK(std::string(mouse_name(mouse_code(5))) == "MB5");
    CHECK(std::string(mouse_name(29)).empty()); // Z
    CHECK(std::string(mouse_name(kNoKey)).empty());
    CHECK(std::string(mouse_name(kKeyCodes)).empty());
}

TEST_CASE("Mouse buttons bind as keys do: none at first, one an action, saved and read (#445)") {
    Settings s;
    CHECK_FALSE(mouse_bound(s.keys));
    const int left = mouse_code(1);
    const int side = mouse_code(5);
    CHECK(bind_key(s.keys, Action::Guns, 1, left));
    CHECK(keys_of(s, Action::Guns) == KeyPair{29, left}); // Z stays
    CHECK(mouse_bound(s.keys));
    CHECK(bind_key(s.keys, Action::Heavy, 0, left)); // moved, as a key is
    CHECK(keys_of(s, Action::Guns) == KeyPair{29, kNoKey});
    CHECK(keys_of(s, Action::Heavy).main == left);
    CHECK_FALSE(bind_key(s.keys, Action::Guns, 1, kKeyCodes)); // past the last button
    CHECK(bind_key(s.keys, Action::Sos, 1, side));
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(s), back, errors));
    CHECK(errors.empty());
    CHECK(back == s);
    clear_key(s.keys, Action::Heavy, 0);
    CHECK(mouse_bound(s.keys)); // SOS's
    clear_key(s.keys, Action::Sos, 1);
    CHECK_FALSE(mouse_bound(s.keys));
    // A code past the last button isn't read, and the action keeps its default key. So a build from
    // before mouse buttons, whose last code was 511, does for theirs.
    Settings bad;
    CHECK_FALSE(from_settings("keys_version = 2\nkey.guns = 517 0\n", bad, errors));
    CHECK(keys_of(bad, Action::Guns) == KeyPair{29, kNoKey});
}

TEST_CASE("The target button carries the owner's name (#396)") {
    CHECK(std::string(action_name(Action::NextTarget)) == "Next / sighted target");
}

TEST_CASE("No button changes how you aim: G, H and the d-pad's left and right are free (#433)") {
    const Settings s;
    for (std::size_t i = 0; i < kActions; ++i) {
        const auto a = static_cast<Action>(i);
        INFO(action_name(a));
        for (const int key : {10, 11}) { // G and H
            CHECK(keys_of(s, a).main != key);
            CHECK(keys_of(s, a).alt != key);
        }
        CHECK(s.pad.buttons[i] != static_cast<std::int8_t>(PadButton::DpadLeft));
        CHECK(s.pad.buttons[i] != static_cast<std::int8_t>(PadButton::DpadRight));
    }
    const std::string saved = to_settings(s);
    for (const char* gone : {"key.aim_forgiveness", "key.auto_targeting", "pad.aim_forgiveness",
                             "pad.auto_targeting"}) {
        INFO(gone);
        CHECK(saved.find(gone) == std::string::npos);
    }
}

TEST_CASE("An older file's aiming buttons are dropped quietly, its aiming settings kept (#433)") {
    Settings s;
    std::string errors;
    CHECK(from_settings("your_aim = tight\n"
                        "targeting_gauge = off\n"
                        "auto_targeting = hard\n"
                        "pad.aim_forgiveness = b\n" // moved from the d-pad to B
                        "pad.auto_targeting = right\n"
                        "keys_version = 2\n"
                        "key.aim_forgiveness = 23 0\n" // and from G to T
                        "key.auto_targeting = 11 0\n",
                        s, errors));
    CHECK(errors.empty());
    CHECK(s.your_aim == HeightRule::Strict);
    CHECK_FALSE(s.targeting);
    CHECK(s.auto_targeting == AutoTargeting::Hard);
    // They take no key or button from the actions that have them now.
    CHECK(keys_of(s, Action::NextTarget) == KeyPair{23, 0});
    CHECK(s.keys == default_keys());
    CHECK(s.pad.buttons == default_pad_buttons());
}

TEST_CASE("Space is the tight turn, and gives way to a key you've already put there") {
    const Settings s;
    CHECK(keys_of(s, Action::TightTurn) == KeyPair{44, 0});
    Settings old;
    std::string errors;
    CHECK(from_settings("keys_version = 2\nkey.guns = 44 0\n", old, errors));
    CHECK(keys_of(old, Action::Guns) == KeyPair{44, 0});
    CHECK(keys_of(old, Action::TightTurn) == KeyPair{0, 0});
}

TEST_CASE("V steps the radar's range, unless an older file already gave V to something else") {
    const Settings fresh;
    CHECK(keys_of(fresh, Action::RadarRange) == KeyPair{25, 0}); // V
    Settings old;
    std::string errors;
    CHECK(from_settings("keys_version = 2\nkey.guns = 25 0\n", old, errors));
    CHECK(keys_of(old, Action::Guns) == KeyPair{25, 0});
    CHECK(keys_of(old, Action::RadarRange) == KeyPair{0, 0});
}

TEST_CASE("The pad's name and buttons are saved, and one the file gives away isn't kept twice") {
    Settings s;
    s.pad.name = "DualSense Wireless Controller";
    CHECK(bind_pad(s.pad, Action::Cannons, PadButton::Y));
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(s), back, errors));
    CHECK(back.pad == s.pad);

    Settings partial;
    CHECK(from_settings("pad.guns = x\n", partial, errors));
    CHECK(partial.pad.buttons[static_cast<std::size_t>(Action::Guns)] ==
          static_cast<std::int8_t>(PadButton::X));
    CHECK(partial.pad.buttons[static_cast<std::size_t>(Action::Heavy)] == -1);
    CHECK_FALSE(from_settings("pad.guns = start\n", partial, errors));
}

TEST_CASE("Only the keyboard's auto-leveling is saved; Joystick Relative never is (#325)") {
    Settings s;
    s.auto_level = AutoLevel::Assisted;
    s.pad_level = AutoLevel::Off;
    const std::string text = to_settings(s);
    CHECK(text.find("auto_level = assisted\n") != std::string::npos);
    CHECK(text.find("joystick") == std::string::npos);
    Settings read;
    std::string errors;
    CHECK(from_settings(text, read, errors));
    CHECK(read.auto_level == AutoLevel::Assisted);
    CHECK(read.pad_level == AutoLevel::Joystick); // each start (and connect) begins there
    // A hand-written "joystick" isn't a keyboard choice.
    AutoLevel out = AutoLevel::On;
    CHECK_FALSE(parse_auto_level("joystick", out));
    CHECK(out == AutoLevel::On);
}

TEST_CASE(
    "Your pad connecting turns auto-leveling to Joystick Relative; unplugged, the keys' (#325)") {
    Settings s;
    s.auto_level = AutoLevel::Assisted;
    s.pad_level = AutoLevel::Off; // picked with the pad last time
    pad_connected(s);
    CHECK(auto_level_in_use(s, true) == AutoLevel::Joystick);
    CHECK(auto_level_in_use(s, false) == AutoLevel::Assisted); // unplugged: the keyboard's again
    CHECK(s.auto_level == AutoLevel::Assisted);
}
