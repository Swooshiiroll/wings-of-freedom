#include "core/settings.hpp"

#include "core/planes.hpp"
#include "core/text.hpp"

namespace wof {
namespace {

// The actions' names in the file, in Action order.
constexpr std::array<const char*, kActions> kFileNames = {
    "turn_left",  "turn_right", "dive",     "climb",        "throttle_up", "throttle_down",
    "guns",       "cannons",    "heavy",    "switch_heavy", "next_wave",   "next_target",
    "extinguish", "zoom_in",    "zoom_out", "sos",          "tight_turn",  "radar_range",
};

// The aiming buttons, gone since #433 (an accidental press changed how you aim): an older file's
// bindings for them are left behind, so their keys are free.
[[nodiscard]] bool retired_action(std::string_view name) noexcept {
    return name == "aim_forgiveness" || name == "auto_targeting";
}

constexpr int kMaxKey = kKeyCodes - 1; // a mouse button's (#445)

// The buttons' names in the file, in PadButton order.
constexpr std::array<const char*, kPadButtons> kPadWords = {
    "a",  "b",  "x",  "y",    "back", "guide", "start", "ls", "rs",
    "lb", "rb", "up", "down", "left", "right", "lt",    "rt"};

// A saved word keeps its name at the new sizes (owner, 2026-12-11).
constexpr std::array<const char*, kDeadZones> kDeadZoneWords = {"none", "small", "medium", "large"};
constexpr std::array<const char*, 2> kResponseWords = {"curved", "straight"};
constexpr std::array<const char*, kStickLayouts> kLayoutWords = {"classic", "twin"}; // (#399)
constexpr std::array<const char*, kSoundModes> kSoundModeWords = {"arcade", "simulation"};

constexpr std::array<const char*, 4> kStyleWords = {"mixed", "turn", "dive", "head-on"};
constexpr std::array<const char*, kRangeSkills> kSkillWords = {"rookie", "regular", "veteran",
                                                               "ace"};
constexpr std::array<const char*, kRangeFlakKinds> kFlakWords = {"off", "mg", "cannon", "heavy"};

[[nodiscard]] const char* on_off(bool v) noexcept {
    return v ? "on" : "off";
}

// A roster nation as the settings spell it.
[[nodiscard]] const char* nation_word(Nation n) noexcept {
    return n == Nation::Germany ? "de" : n == Nation::UK ? "uk" : n == Nation::Japan ? "jp" : "us";
}

[[nodiscard]] bool parse_nation(std::string_view value, Nation& out) noexcept {
    for (const Nation n : kRosterNations) {
        if (value == nation_word(n)) {
            out = n;
            return true;
        }
    }
    return false;
}

// A chosen plane as the settings spell it: its id, or "mixed" (-1).
[[nodiscard]] std::string plane_word(int plane) {
    return plane < 0 || plane_type(plane).secret ? std::string("mixed")
                                                 : std::string(plane_type(plane).id);
}

// "mixed", or the id of a plane of `role`. A number is a choice from before the lines (the tree
// step), which falls back to mixed.
[[nodiscard]] bool parse_enemy_plane(std::string_view value, Role role, int& out) {
    if (value == "mixed") {
        out = -1;
        return true;
    }
    int step = 0;
    if (parse_int(value, step)) {
        out = -1;
        return true;
    }
    PlaneId id{};
    if (!find_plane(value, id) || plane_type(id).role != role || plane_type(id).secret) {
        return false;
    }
    out = static_cast<int>(id);
    return true;
}

// The training range's choices, one `training.name = value` line each.
[[nodiscard]] std::string range_lines(const RangeSetup& r) {
    std::string out = "training.plane = ";
    // The secret plane is never saved: it isn't unlocked when the game next starts.
    out += r.plane < 0 || plane_type(r.plane).secret ? std::string("first")
                                                     : std::string(plane_type(r.plane).id);
    // What each plane is fitted with (#267): a line for each plane off its factory fits.
    for (int p = 0; p < kPlaneTypes; ++p) {
        const std::string fits = outfit_text(r.fits[static_cast<std::size_t>(p)]);
        if (!fits.empty() && !plane_type(p).secret) {
            out += "\ntraining.fits." + std::string(plane_type(p).id) + " = " + fits;
        }
    }
    out += "\ntraining.fighters = " + std::to_string(r.fighters);
    out += "\ntraining.enemy_nation = " +
           std::string(r.enemy_nation < 0 ? "mixed"
                                          : nation_word(static_cast<Nation>(r.enemy_nation)));
    out += "\ntraining.fighter_plane = " + plane_word(r.fighter_plane);
    out += "\ntraining.bomber_plane = " + plane_word(r.bomber_plane);
    out += std::string("\ntraining.style = ") + kStyleWords[static_cast<std::size_t>(r.style + 1)];
    out += std::string("\ntraining.skill = ") + kSkillWords[static_cast<std::size_t>(r.skill)];
    out += std::string("\ntraining.shooting = ") + on_off(r.shooting);
    out += "\ntraining.bombers = " + std::to_string(r.bombers);
    out += std::string("\ntraining.escorts = ") + on_off(r.escorts);
    out += std::string("\ntraining.flak = ") + kFlakWords[static_cast<std::size_t>(r.flak)];
    out += std::string("\ntraining.drones = ") + on_off(r.drones);
    out += std::string("\ntraining.ground_targets = ") + on_off(r.ground_targets);
    out += std::string("\ntraining.damage = ") + on_off(r.damage);
    out += std::string("\ntraining.unlimited = ") + on_off(r.unlimited) + "\n";
    return out;
}

template <std::size_t N>
[[nodiscard]] bool parse_word(std::string_view value, const std::array<const char*, N>& words,
                              int& out) noexcept {
    for (std::size_t i = 0; i < N; ++i) {
        if (value == words[i]) {
            out = static_cast<int>(i);
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool parse_count(std::string_view value, int most, int& out) {
    int v = 0;
    if (!parse_int(value, v) || v < 0 || v > most) {
        return false;
    }
    out = v;
    return true;
}

[[nodiscard]] bool parse_switch(std::string_view value, bool& out) noexcept {
    if (value != "on" && value != "off") {
        return false;
    }
    out = value == "on";
    return true;
}

// One `training.name` setting; false for a bad value or an unknown name (`known` then false).
[[nodiscard]] bool parse_range(std::string_view name, std::string_view value, RangeSetup& r,
                               bool& known) {
    known = true;
    if (name == "plane") {
        if (value == "first") {
            r.plane = -1;
            return true;
        }
        PlaneId id{};
        if (!find_plane(value, id) || plane_type(id).role != Role::Fighter ||
            plane_type(id).secret) {
            return false;
        }
        r.plane = static_cast<int>(id);
        return true;
    }
    if (name == "upgrades") {
        return true; // the upgrades before the researched fits (#267): dropped
    }
    if (name.starts_with("fits.")) {
        PlaneId id{};
        if (!find_plane(name.substr(5), id) || plane_type(id).role != Role::Fighter ||
            plane_type(id).secret) {
            known = false;
            return false;
        }
        return parse_outfit(value, id, r.fits[static_cast<std::size_t>(id)]);
    }
    if (name == "fighters") {
        return parse_count(value, kRangeMaxFighters, r.fighters);
    }
    if (name == "enemy_nation") {
        if (value == "mixed") {
            r.enemy_nation = -1;
            return true;
        }
        Nation n{};
        if (!parse_nation(value, n)) {
            return false;
        }
        r.enemy_nation = static_cast<int>(n);
        return true;
    }
    if (name == "fighter_plane") {
        return parse_enemy_plane(value, Role::Fighter, r.fighter_plane);
    }
    if (name == "bomber_plane") {
        return parse_enemy_plane(value, Role::Bomber, r.bomber_plane);
    }
    if (name == "style") {
        int word = 0;
        if (!parse_word(value, kStyleWords, word)) {
            return false;
        }
        r.style = word - 1;
        return true;
    }
    if (name == "skill") {
        return parse_word(value, kSkillWords, r.skill);
    }
    if (name == "bombers") {
        return parse_count(value, kRangeMaxBombers, r.bombers);
    }
    if (name == "flak") {
        return parse_word(value, kFlakWords, r.flak);
    }
    const std::array<std::pair<const char*, bool RangeSetup::*>, 6> switches = {{
        {"shooting", &RangeSetup::shooting},
        {"escorts", &RangeSetup::escorts},
        {"drones", &RangeSetup::drones},
        {"ground_targets", &RangeSetup::ground_targets},
        {"damage", &RangeSetup::damage},
        {"unlimited", &RangeSetup::unlimited},
    }};
    for (const auto& [word, member] : switches) {
        if (name == word) {
            return parse_switch(value, r.*member);
        }
    }
    known = false;
    return false;
}

[[nodiscard]] int& slot_of(KeyPair& pair, int slot) noexcept {
    return slot == 0 ? pair.main : pair.alt;
}

// "4 0" into a pair of scancodes (or mouse buttons' codes).
[[nodiscard]] bool parse_pair(std::string_view value, KeyPair& out) {
    const std::string_view v = trim(value);
    const auto space = v.find_first_of(" \t");
    int main = 0;
    int alt = 0;
    if (!parse_int(v.substr(0, space), main) ||
        (space != std::string_view::npos && !parse_int(v.substr(space), alt))) {
        return false;
    }
    if (main < 0 || main > kMaxKey || alt < 0 || alt > kMaxKey || reserved_key(main) ||
        reserved_key(alt)) {
        return false;
    }
    out = {main, alt};
    return true;
}

} // namespace

const char* action_name(Action a) noexcept {
    switch (a) {
    case Action::TurnLeft:
        return "Turn left";
    case Action::TurnRight:
        return "Turn right";
    case Action::Dive:
        return "Dive";
    case Action::Climb:
        return "Climb";
    case Action::ThrottleUp:
        return "Throttle up";
    case Action::ThrottleDown:
        return "Throttle down";
    case Action::Guns:
        return "Fire guns";
    case Action::Heavy:
        return "Heavy weapon";
    case Action::SwitchHeavy:
        return "Switch heavy";
    case Action::NextWave:
        return "Next wave";
    case Action::NextTarget:
        return "Next / sighted target";
    case Action::Cannons:
        return "Cannons";
    case Action::Extinguish:
        return "Extinguisher";
    case Action::ZoomIn:
        return "Zoom in";
    case Action::ZoomOut:
        return "Zoom out";
    case Action::Sos:
        return "SOS";
    case Action::TightTurn:
        return "Maneuver";
    case Action::RadarRange:
        return "Radar range";
    }
    return "?";
}

PadBindings default_pad_buttons() noexcept {
    PadBindings p{};
    p.fill(-1);
    const auto set = [&p](Action a, PadButton b) {
        p[static_cast<std::size_t>(a)] = static_cast<std::int8_t>(b);
    };
    set(Action::Guns, PadButton::RightShoulder);
    set(Action::Cannons, PadButton::RightTrigger);
    set(Action::Heavy, PadButton::X);
    set(Action::SwitchHeavy, PadButton::A);
    set(Action::TightTurn, PadButton::LeftShoulder);
    set(Action::NextTarget, PadButton::B);
    set(Action::ZoomIn, PadButton::DpadUp);
    set(Action::ZoomOut, PadButton::DpadDown);
    set(Action::Extinguish, PadButton::LeftTrigger);
    set(Action::Sos, PadButton::Y);
    set(Action::NextWave, PadButton::LeftStick);
    set(Action::RadarRange, PadButton::RightStick);
    return p;
}

bool pad_bindable(Action a) noexcept {
    return a >= Action::Guns && static_cast<std::size_t>(a) < kActions;
}

bool bind_pad(PadSettings& pad, Action a, PadButton b) noexcept {
    if (!pad_bindable(a) || b == PadButton::Start || b == PadButton::Guide) {
        return false;
    }
    for (std::int8_t& other : pad.buttons) {
        if (other == static_cast<std::int8_t>(b)) {
            other = -1;
        }
    }
    pad.buttons[static_cast<std::size_t>(a)] = static_cast<std::int8_t>(b);
    return true;
}

void clear_pad(PadSettings& pad, Action a) noexcept {
    pad.buttons[static_cast<std::size_t>(a)] = -1;
}

KeyBindings default_keys() noexcept {
    KeyBindings k{};
    k[static_cast<std::size_t>(Action::TurnLeft)] = {80, kNoKey};   // Left
    k[static_cast<std::size_t>(Action::TurnRight)] = {79, kNoKey};  // Right
    k[static_cast<std::size_t>(Action::Dive)] = {82, kNoKey};       // Up: stick forward
    k[static_cast<std::size_t>(Action::Climb)] = {81, kNoKey};      // Down
    k[static_cast<std::size_t>(Action::ThrottleUp)] = {225, 229};   // the Shifts
    k[static_cast<std::size_t>(Action::ThrottleDown)] = {224, 228}; // the Ctrls
    k[static_cast<std::size_t>(Action::Guns)] = {29, kNoKey};       // Z
    k[static_cast<std::size_t>(Action::Cannons)] = {4, kNoKey};     // A
    k[static_cast<std::size_t>(Action::Heavy)] = {27, kNoKey};      // X
    k[static_cast<std::size_t>(Action::SwitchHeavy)] = {6, kNoKey}; // C
    k[static_cast<std::size_t>(Action::NextWave)] = {17, kNoKey};   // N
    k[static_cast<std::size_t>(Action::NextTarget)] = {23, kNoKey}; // T
    k[static_cast<std::size_t>(Action::Extinguish)] = {9, kNoKey};  // F
    k[static_cast<std::size_t>(Action::ZoomIn)] = {46, 87};         // = (+) and keypad +
    k[static_cast<std::size_t>(Action::ZoomOut)] = {45, 86};        // - and keypad -
    k[static_cast<std::size_t>(Action::Sos)] = {19, kNoKey};        // P
    k[static_cast<std::size_t>(Action::TightTurn)] = {44, kNoKey};  // Space
    k[static_cast<std::size_t>(Action::RadarRange)] = {25, kNoKey}; // V
    return k;
}

bool reserved_key(int key) noexcept {
    return key == kScanEscape || (key >= kScanF1 && key <= kScanF12);
}

bool bind_key(KeyBindings& keys, Action a, int slot, int key) noexcept {
    if (key <= kNoKey || key > kMaxKey || reserved_key(key)) {
        return false;
    }
    for (KeyPair& pair : keys) {
        if (pair.main == key) {
            pair.main = kNoKey;
        }
        if (pair.alt == key) {
            pair.alt = kNoKey;
        }
    }
    slot_of(keys[static_cast<std::size_t>(a)], slot) = key;
    return true;
}

void clear_key(KeyBindings& keys, Action a, int slot) noexcept {
    slot_of(keys[static_cast<std::size_t>(a)], slot) = kNoKey;
}

const char* mouse_name(int code) noexcept {
    // The owner's names (2026-12-22), in SDL's order.
    constexpr std::array<const char*, kMouseButtons> kNames = {"LMB", "MMB", "RMB", "MB4", "MB5"};
    return code >= kScancodes && code < kKeyCodes
               ? kNames[static_cast<std::size_t>(code - kScancodes)]
               : "";
}

bool mouse_bound(const KeyBindings& keys) noexcept {
    return std::any_of(keys.begin(), keys.end(), [](const KeyPair& pair) {
        return pair.main >= kScancodes || pair.alt >= kScancodes;
    });
}

const char* auto_level_name(AutoLevel level) noexcept {
    switch (level) {
    case AutoLevel::On:
        return "on";
    case AutoLevel::Assisted:
        return "assisted";
    case AutoLevel::AssistGlide:
        return "assist_glide";
    case AutoLevel::Off:
        return "off";
    case AutoLevel::Joystick:
        return "joystick"; // never saved, nor read (#325)
    }
    return "?";
}

AutoLevel auto_level_in_use(const Settings& s, bool pad) noexcept {
    return pad ? s.pad_level : s.auto_level;
}

void pad_connected(Settings& s) noexcept {
    s.pad_level = AutoLevel::Joystick;
}

bool parse_auto_level(std::string_view text, AutoLevel& out) noexcept {
    for (int i = 0; i < kAutoLevels; ++i) {
        const auto level = static_cast<AutoLevel>(i);
        if (text == auto_level_name(level)) {
            out = level;
            return true;
        }
    }
    return false;
}

const char* units_name(Units u) noexcept {
    switch (u) {
    case Units::Nation:
        return "nation";
    case Units::Imperial:
        return "imperial";
    case Units::Metric:
        return "metric";
    }
    return "?";
}

const char* auto_targeting_name(AutoTargeting a) noexcept {
    switch (a) {
    case AutoTargeting::Off:
        return "off";
    case AutoTargeting::Slight:
        return "slight";
    case AutoTargeting::Hard:
        return "hard";
    }
    return "?";
}

bool parse_auto_targeting(std::string_view text, AutoTargeting& out) noexcept {
    for (int i = 0; i < kAutoTargetings; ++i) {
        const auto a = static_cast<AutoTargeting>(i);
        if (text == auto_targeting_name(a)) {
            out = a;
            return true;
        }
    }
    return false;
}

const char* cockpit_mode_name(CockpitMode m) noexcept {
    switch (m) {
    case CockpitMode::Full:
        return "full";
    case CockpitMode::LooksOnly:
        return "looks";
    case CockpitMode::Off:
        return "off";
    }
    return "?";
}

bool parse_cockpit_mode(std::string_view text, CockpitMode& out) noexcept {
    for (int i = 0; i < kCockpitModes; ++i) {
        const auto m = static_cast<CockpitMode>(i);
        if (text == cockpit_mode_name(m)) {
            out = m;
            return true;
        }
    }
    return false;
}

std::string to_settings(const Settings& s) {
    std::string out = "# Wings of Freedom settings: written by the options menu.\n";
    out += std::string("auto_level = ") + auto_level_name(s.auto_level) + "\n";
    out += std::string("your_aim = ") + height_rule_name(s.your_aim) + "\n";
    out += std::string("enemy_aim = ") + height_rule_name(s.enemy_aim) + "\n";
    out += std::string("mid_air_collisions = ") + (s.collisions ? "on" : "off") + "\n";
    out += std::string("targeting_gauge = ") + (s.targeting ? "on" : "off") + "\n";
    out += std::string("auto_targeting = ") + auto_targeting_name(s.auto_targeting) + "\n";
    out += std::string("cockpit_damage = ") + cockpit_mode_name(s.cockpit) + "\n";
    out += std::string("units = ") + units_name(s.units) + "\n";
    out += std::string("zoom = ") + zoom_name(s.zoom) + "\n";
    out += std::string("fullscreen = ") + (s.fullscreen ? "on" : "off") + "\n";
    out += std::string("frame_rate = ") + (s.show_fps ? "on" : "off") + "\n";
    out += std::string("vsync = ") + (s.vsync ? "on" : "off") + "\n";
    out += std::string("needle_wag = ") + (s.needle_wag ? "on" : "off") + "\n";
    out += std::string("navigation_tips = ") + (s.nav_tips ? "on" : "off") + "\n";
    out += std::string("kill_feed = ") + (s.kill_feed ? "on" : "off") + "\n";
    out += "master_volume = " + std::to_string(s.master_volume) + "\n";
    out += "effects_volume = " + std::to_string(s.effects_volume) + "\n";
    out += "engines_volume = " + std::to_string(s.engines_volume) + "\n";
    out += "guns_volume = " + std::to_string(s.guns_volume) + "\n";
    out += "explosions_volume = " + std::to_string(s.explosions_volume) + "\n";
    out += "wind_cues_volume = " + std::to_string(s.wind_cues_volume) + "\n";
    out += "music_volume = " + std::to_string(s.music_volume) + "\n";
    out += std::string("mute = ") + (s.mute ? "on" : "off") + "\n";
    out += std::string("quiet_in_background = ") + (s.quiet_in_background ? "on" : "off") + "\n";
    out += std::string("sound_mode = ") + kSoundModeWords[static_cast<std::size_t>(s.sound_mode)] +
           "\n";
    out += std::string("nation = ") + nation_word(s.nation) + "\n";
    out += range_lines(s.range);
    out += std::string("pad_invert = ") + (s.pad.invert ? "on" : "off") + "\n";
    out += std::string("pad_dead_zone = ") +
           kDeadZoneWords[static_cast<std::size_t>(s.pad.dead_zone)] + "\n";
    out += std::string("pad_response = ") +
           kResponseWords[static_cast<std::size_t>(s.pad.response)] + "\n";
    out +=
        std::string("pad_layout = ") + kLayoutWords[static_cast<std::size_t>(s.pad.layout)] + "\n";
    out += "pad = " + s.pad.name + "\n";
    for (std::size_t i = 0; i < kActions; ++i) {
        if (!pad_bindable(static_cast<Action>(i))) {
            continue;
        }
        const int b = s.pad.buttons[i];
        out += std::string("pad.") + kFileNames[i] + " = " +
               (b < 0 || b >= kPadButtons ? "none" : kPadWords[static_cast<std::size_t>(b)]) + "\n";
    }
    out += std::string("combined_fire = ") + (s.combined_fire ? "on" : "off") + "\n";
    out += "keys_version = " + std::to_string(kKeysVersion) + "\n";
    out +=
        "# Keys: SDL scancode numbers, main and second (0 = none; 512 to 516 = the mouse's left, "
        "middle, right and side buttons)\n";
    for (std::size_t i = 0; i < kActions; ++i) {
        out += std::string("key.") + kFileNames[i] + " = " + std::to_string(s.keys[i].main) + " " +
               std::to_string(s.keys[i].alt) + "\n";
    }
    return out;
}

bool from_settings(std::string_view text, Settings& s, std::string& errors) {
    const std::size_t errors_before = errors.size();
    std::array<bool, kActions> given{};     // actions the text sets
    std::array<bool, kActions> pad_given{}; // and their pad buttons
    // Keys saved under an older scheme are left behind, once: everyone gets the new ones.
    bool old_keys = true;
    for (KeyValueLines look(text); look.next();) {
        if (!look.bad() && look.key() == "keys_version") {
            int v = 0;
            old_keys = !parse_int(look.value(), v) || v < kKeysVersion;
        }
    }
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "expected key = value");
            continue;
        }
        const std::string_view key = lines.key();
        const std::string_view value = lines.value();
        bool ok = false;
        if (key == "auto_level") {
            ok = parse_auto_level(value, s.auto_level);
        } else if (key == "your_aim") {
            ok = parse_height_rule(value, s.your_aim);
        } else if (key == "enemy_aim") {
            ok = parse_height_rule(value, s.enemy_aim);
        } else if (key == "mid_air_collisions") {
            ok = value == "on" || value == "off";
            if (ok) {
                s.collisions = value == "on";
            }
        } else if (key == "targeting_gauge") {
            ok = parse_switch(value, s.targeting);
        } else if (key == "auto_targeting") {
            ok = parse_auto_targeting(value, s.auto_targeting);
        } else if (key == "cockpit_damage") {
            ok = parse_cockpit_mode(value, s.cockpit);
        } else if (key == "needle_wag") {
            ok = parse_switch(value, s.needle_wag);
        } else if (key == "navigation_tips") {
            ok = parse_switch(value, s.nav_tips);
        } else if (key == "kill_feed") {
            ok = parse_switch(value, s.kill_feed);
        } else if (key == "master_volume" || key == "effects_volume" || key == "music_volume" ||
                   key == "engines_volume" || key == "guns_volume" || key == "explosions_volume" ||
                   key == "wind_cues_volume") {
            int& set = key == "master_volume"       ? s.master_volume
                       : key == "effects_volume"    ? s.effects_volume
                       : key == "engines_volume"    ? s.engines_volume
                       : key == "guns_volume"       ? s.guns_volume
                       : key == "explosions_volume" ? s.explosions_volume
                       : key == "wind_cues_volume"  ? s.wind_cues_volume
                                                    : s.music_volume;
            ok = parse_count(value, kVolumeMax, set);
            set = (set + kVolumeStep / 2) / kVolumeStep * kVolumeStep; // onto the bar's steps
        } else if (key == "mute") {
            ok = parse_switch(value, s.mute);
        } else if (key == "quiet_in_background") {
            ok = parse_switch(value, s.quiet_in_background);
        } else if (key == "sound_mode") {
            for (std::size_t i = 0; i < kSoundModeWords.size(); ++i) {
                if (value == kSoundModeWords[i]) {
                    s.sound_mode = static_cast<SoundMode>(i);
                    ok = true;
                }
            }
        } else if (key == "combined_fire") {
            ok = parse_switch(value, s.combined_fire);
        } else if (key == "panel_size") {
            ok = true; // the size option of before the pixel dashboard: ignored
        } else if (key == "nation") {
            Nation n{};
            ok = parse_nation(value, n);
            if (ok) {
                s.nation = playable(n) ? n : Nation::US; // a nation with no planes yet
            }
        } else if (key == "pad_invert") {
            ok = parse_switch(value, s.pad.invert);
        } else if (key == "pad_dead_zone") {
            for (std::size_t i = 0; i < kDeadZoneWords.size(); ++i) {
                if (value == kDeadZoneWords[i]) {
                    s.pad.dead_zone = static_cast<DeadZone>(i);
                    ok = true;
                }
            }
        } else if (key == "pad_response") {
            for (std::size_t i = 0; i < kResponseWords.size(); ++i) {
                if (value == kResponseWords[i]) {
                    s.pad.response = static_cast<StickResponse>(i);
                    ok = true;
                }
            }
        } else if (key == "pad_layout") {
            for (std::size_t i = 0; i < kLayoutWords.size(); ++i) {
                if (value == kLayoutWords[i]) {
                    s.pad.layout = static_cast<StickLayout>(i);
                    ok = true;
                }
            }
        } else if (key == "pad") {
            s.pad.name = std::string(value);
            ok = true;
        } else if ((key.substr(0, 4) == "pad." || key.substr(0, 4) == "key.") &&
                   retired_action(key.substr(4))) {
            continue;
        } else if (key.substr(0, 4) == "pad.") {
            std::size_t i = 0;
            while (i < kActions && key.substr(4) != kFileNames[i]) {
                ++i;
            }
            if (i == kActions || !pad_bindable(static_cast<Action>(i))) {
                report_line(errors, lines.line(), "unknown key " + std::string(key));
                continue;
            }
            if (value == "none") {
                clear_pad(s.pad, static_cast<Action>(i));
                ok = true;
            }
            for (int b = 0; b < kPadButtons; ++b) {
                if (value == kPadWords[static_cast<std::size_t>(b)]) {
                    ok = bind_pad(s.pad, static_cast<Action>(i), static_cast<PadButton>(b));
                }
            }
            pad_given[i] = pad_given[i] || ok;
        } else if (key == "zoom") {
            ok = parse_zoom(value, s.zoom);
        } else if (key == "fullscreen" || key == "frame_rate" || key == "vsync") {
            ok = value == "on" || value == "off";
            if (ok) {
                bool& set = key == "fullscreen"   ? s.fullscreen
                            : key == "frame_rate" ? s.show_fps
                                                  : s.vsync;
                set = value == "on";
            }
        } else if (key == "units") {
            for (int i = 0; i < kUnits; ++i) {
                const auto u = static_cast<Units>(i);
                if (value == units_name(u)) {
                    s.units = u;
                    ok = true;
                }
            }
        } else if (key.substr(0, 9) == "training.") {
            bool known = false;
            ok = parse_range(key.substr(9), value, s.range, known);
            if (!known) {
                report_line(errors, lines.line(), "unknown key " + std::string(key));
                continue;
            }
        } else if (key == "keys_version") {
            int v = 0;
            ok = parse_int(value, v);
        } else if (key.substr(0, 4) == "key." && old_keys) {
            continue;
        } else if (key.substr(0, 4) == "key.") {
            std::size_t i = 0;
            while (i < kActions && key.substr(4) != kFileNames[i]) {
                ++i;
            }
            if (i == kActions) {
                report_line(errors, lines.line(), "unknown key " + std::string(key));
                continue;
            }
            ok = parse_pair(value, s.keys[i]);
            given[i] = given[i] || ok;
        } else {
            report_line(errors, lines.line(), "unknown key " + std::string(key));
            continue;
        }
        if (!ok) {
            report_line(errors, lines.line(),
                        std::string(key) + ": bad value " + std::string(value));
        }
    }
    // A key the text gives to one action doesn't stay on another it says nothing about.
    const auto taken = [&](int code) {
        for (std::size_t j = 0; j < kActions; ++j) {
            if (given[j] && (s.keys[j].main == code || s.keys[j].alt == code)) {
                return true;
            }
        }
        return false;
    };
    for (std::size_t i = 0; i < kActions; ++i) {
        for (int slot = 0; slot < kKeySlots; ++slot) {
            int& code = slot_of(s.keys[i], slot);
            if (!given[i] && code != kNoKey && taken(code)) {
                code = kNoKey;
            }
        }
    }
    // And a button: not left on an action the text says nothing about.
    for (std::size_t i = 0; i < kActions; ++i) {
        for (std::size_t j = 0; j < kActions && !pad_given[i]; ++j) {
            if (pad_given[j] && s.pad.buttons[j] == s.pad.buttons[i]) {
                s.pad.buttons[i] = -1;
            }
        }
    }
    return errors.size() == errors_before;
}

} // namespace wof
