#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "core/cockpit_damage.hpp"
#include "core/dashboard.hpp"
#include "core/input.hpp"
#include "core/pad_button.hpp"
#include "core/range_setup.hpp"
#include "core/targeting.hpp"
#include "core/units.hpp"
#include "core/view.hpp"
#include "core/weapons.hpp"

namespace wof {

// The player's choices, saved in settings.txt next to the game (design/flight.md, Menus). Keys are
// SDL scancode numbers (physical key positions, whatever the layout); the front end names them.

enum class Action : std::uint8_t {
    TurnLeft,
    TurnRight,
    Dive,
    Climb,
    ThrottleUp,
    ThrottleDown,
    Guns,    // the machine guns (all the guns of a plane with one kind)
    Cannons, // 20 mm and up
    Heavy,
    SwitchHeavy,
    NextWave,   // call the next wave, once it can be
    NextTarget, // the gauge's lock to the next further out; held, the one nearest the nose
    Extinguish, // the fire extinguisher (design/damage.md)
    ZoomIn,     // the play area closer
    ZoomOut,
    Sos,        // open a closed runway and call the escort (design/base.md)
    TightTurn,  // held with a turn: turn tighter
    RadarRange, // the jet's radar: its next range (design/jet_panel.md)
};
inline constexpr std::size_t kActions = 18;
[[nodiscard]] const char* action_name(Action a) noexcept; // "Turn left"

inline constexpr int kNoKey = 0;
// The scancodes the menus use or keep for themselves (SDL's values).
inline constexpr int kScanEscape = 41;
inline constexpr int kScanDelete = 76;
inline constexpr int kScanF1 = 58;
inline constexpr int kScanF12 = 69;

// Mouse buttons bind as keys do (#445, owner 2026-12-22). Their codes follow SDL's scancodes, in
// SDL's order: left, middle, right and the two side buttons.
inline constexpr int kScancodes = 512; // SDL_SCANCODE_COUNT: every key's code is below it
inline constexpr int kMouseButtons = 5;
inline constexpr int kKeyCodes = kScancodes + kMouseButtons; // keys and mouse buttons
// The code of SDL's mouse button `button` (1 left ... 5), kNoKey for any other.
[[nodiscard]] constexpr int mouse_code(int button) noexcept {
    return button >= 1 && button <= kMouseButtons ? kScancodes + button - 1 : kNoKey;
}
[[nodiscard]] const char* mouse_name(int code) noexcept; // "LMB"; "" for a key

// An action's keys: a main one and a second one, either may be none, or a mouse button.
struct KeyPair {
    int main = kNoKey;
    int alt = kNoKey;

    friend constexpr bool operator==(const KeyPair&, const KeyPair&) = default;
};
using KeyBindings = std::array<KeyPair, kActions>;
// The key scheme: saved keys of an older one are replaced by the defaults (2: arrows, Z, X, C).
inline constexpr int kKeysVersion = 2;
inline constexpr int kKeySlots = 2;

// Left/Right turn, Up dive, Down climb, Shift/Ctrl throttle (left and right), Z guns, X heavy,
// C switch heavy, F extinguisher, N next wave, T next target, = and - (and the keypad's + and -)
// zoom, V the radar's range, A cannons.
[[nodiscard]] KeyBindings default_keys() noexcept;

// Esc and F1-F12 belong to the menus and developer tools.
[[nodiscard]] bool reserved_key(int key) noexcept;

// Puts `key` (or a mouse button's code) in the action's slot (0 main, 1 second), taking it from
// wherever else it was. False (and nothing changes) for a reserved key or none.
bool bind_key(KeyBindings& keys, Action a, int slot, int key) noexcept;
void clear_key(KeyBindings& keys, Action a, int slot) noexcept;
// Whether a mouse button is bound to anything: while you fly, the pointer then stays inside the
// window (#445).
[[nodiscard]] bool mouse_bound(const KeyBindings& keys) noexcept;

[[nodiscard]] const char*
auto_level_name(AutoLevel level) noexcept; // "on", "assisted", "assist_glide", "off" (and
                                           // "joystick", never saved)
bool parse_auto_level(std::string_view text, AutoLevel& out) noexcept; // a saved one only
struct Settings;
// The auto-leveling in use (#325): with your pad connected, the pad's (`pad_level`: Joystick
// Relative from each connect), else the keyboard's (`auto_level`, the one saved).
[[nodiscard]] AutoLevel auto_level_in_use(const Settings& s, bool pad) noexcept;
// Your pad connected (at start too): auto-leveling turns to Joystick Relative (#325).
void pad_connected(Settings& s) noexcept;
[[nodiscard]] const char* units_name(Units u) noexcept; // "nation", "imperial", "metric"
[[nodiscard]] const char* auto_targeting_name(AutoTargeting a) noexcept; // "off", "slight", "hard"
bool parse_auto_targeting(std::string_view text, AutoTargeting& out) noexcept;
[[nodiscard]] const char* cockpit_mode_name(CockpitMode m) noexcept; // "full", "looks", "off"
bool parse_cockpit_mode(std::string_view text, CockpitMode& out) noexcept;

// A pad's buttons for the actions, a PadButton each, -1 for none. The sticks keep their jobs, in
// one of two layouts (StickLayout, #399).
using PadBindings = std::array<std::int8_t, kActions>;
[[nodiscard]] PadBindings default_pad_buttons() noexcept;
// Whether an action takes a pad button (the stick actions don't).
[[nodiscard]] bool pad_bindable(Action a) noexcept;

// A pad's options (design/controller.md), set on the Controller page.
// Dead zones (owner, 2026-12-11): None is a small one, just enough to catch drift.
enum class DeadZone : std::uint8_t { None, Small, Medium, Large };
inline constexpr int kDeadZones = 4;
enum class StickResponse : std::uint8_t { Curved, Straight };
// Which stick does what (#399, owner 2026-12-18). Classic: the left stick turns and dives and
// climbs, the right stick's forward/back is the throttle. Twin stick: the left stick turns and
// its forward/back is the throttle (forward opens it); the right stick's forward/back dives and
// climbs, and its left/right does nothing.
enum class StickLayout : std::uint8_t { Classic, Twin };
inline constexpr int kStickLayouts = 2;

struct PadSettings {
    bool invert = false; // forward climbs
    DeadZone dead_zone = DeadZone::Small;
    StickResponse response = StickResponse::Curved;
    StickLayout layout = StickLayout::Classic;
    std::string name; // which pad is yours; empty: the first one connected
    PadBindings buttons = default_pad_buttons();

    friend bool operator==(const PadSettings&, const PadSettings&) = default;
};

// Binds the button to the action, taking it from wherever else it was (one button an action).
// False for an action or a button that can't be bound (Start pauses, whatever else).
bool bind_pad(PadSettings& pad, Action a, PadButton b) noexcept;
void clear_pad(PadSettings& pad, Action a) noexcept;

// A volume's step and its top (Options, Audio: a 10-block bar, owner 2026-12-19).
inline constexpr int kVolumeStep = 10;
inline constexpr int kVolumeMax = 100;

// Options, Audio, Sound Mode (owner, 2026-12-19, #407; design/sound.md, Sound Mode). Arcade: open
// air and clear, your engine a steady bed under the fight. Simulation: heard from the cockpit
// (only while you fly; from the camera it's open air): the outside muffled through the canopy (less
// in an open cockpit), your engine loud and close.
enum class SoundMode : std::uint8_t { Arcade, Simulation };
inline constexpr int kSoundModes = 2;

struct Settings {
    AutoLevel auto_level = AutoLevel::On; // the keyboard's choice, the one saved
    // With your pad connected, the auto-leveling in use (#325): Joystick Relative from each
    // connect, or what was picked since on Options. Never saved.
    AutoLevel pad_level = AutoLevel::Joystick;
    HeightRule your_aim = HeightRule::Forgiving;
    HeightRule enemy_aim = HeightRule::Forgiving;
    bool collisions = true; // whether planes can collide with yours in mid-air
    bool targeting = true;  // the targeting gauge, its bracket and the height chevrons (#394)
    AutoTargeting auto_targeting = AutoTargeting::Off; // your choice; needs the gauge
    CockpitMode cockpit = CockpitMode::Full;           // cockpit damage in flight
    RangeSetup range;                                  // what the training range has on it
    Units units = Units::Nation;                       // for arrows and banners
    Nation nation = Nation::US;                        // last chosen on the plane screen
    // Options, Display (design/menus.md).
    Zoom zoom = Zoom::Medium; // the play area
    bool fullscreen = false;
    bool show_fps = false;
    bool vsync = true;
    bool needle_wag = true; // the dashboard's needles wag (design/dashboard.md)
    bool nav_tips = true;   // the menus' key-prompt lines (Navigation Tips, #358)
    bool kill_feed = true;  // multiplayer's kill feed (#469, design/kill_feed.md)
    // Options, Audio (#210, design/sound.md): each volume 0 to 100 in steps of kVolumeStep (owner,
    // 2026-12-19).
    int master_volume = 100;
    int effects_volume = 100;
    // Each type of effect's share of Effects (owner, 2026-12-19, #407; design/sound.md, Type
    // volumes): a sound plays at Master x Effects x its type's.
    int engines_volume = 100;
    int guns_volume = 100;
    int explosions_volume = 100;
    int wind_cues_volume = 100; // wind, bracing wires, cockpit noise and the cues
    int music_volume = 70;
    bool mute = false;
    bool quiet_in_background = true; // silent while the game's window isn't focused
    SoundMode sound_mode = SoundMode::Arcade;
    // Combined fire (#444, owner 2026-12-22): either fire button, key or pad, fires the machine
    // guns and the cannons. One setting for both, on both of the Controls page's tabs.
    bool combined_fire = false;
    KeyBindings keys = default_keys();
    PadSettings pad;

    friend bool operator==(const Settings&, const Settings&) = default;
};

// The auto-targeting that flies: your choice, or Off while the targeting gauge is off.
[[nodiscard]] constexpr AutoTargeting auto_targeting_in_use(const Settings& s) noexcept {
    return s.targeting ? s.auto_targeting : AutoTargeting::Off;
}

// settings.txt: `key = value` lines.
[[nodiscard]] std::string to_settings(const Settings& s);
// Reads a settings text over `s`: what it doesn't mention keeps its value, except a key the text
// gives to another action (a new action whose default key was already in use starts unbound).
// Each unknown line or bad value adds a line to `errors`. True if there were none.
bool from_settings(std::string_view text, Settings& s, std::string& errors);

} // namespace wof
