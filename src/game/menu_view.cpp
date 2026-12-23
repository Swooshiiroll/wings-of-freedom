#include "game/menu_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <utility>

#include "core/controls.hpp"
#include "core/planes.hpp"
#include "core/training.hpp"
#include "core/units.hpp"
#include "core/upgrades.hpp"
#include "game/pad_view.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f;        // the debug font's character size
constexpr std::size_t kKeyChars = 10; // a key name's room in its column

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    ui::text(r, x, y, s, c);
}

void centred(SDL_Renderer* r, int view_w, float y, const std::string& s, SDL_Color c) {
    text(r, (static_cast<float>(view_w) - ui::width_of(s)) * 0.5f, y, s, c);
}

[[nodiscard]] const char* aim_label(HeightRule h) noexcept {
    switch (h) {
    case HeightRule::Forgiving:
        return "Loose"; // the game rules' names (#361)
    case HeightRule::Strict:
        return "Tight";
    case HeightRule::AutoAim:
        return "Auto-aim";
    }
    return "?";
}

[[nodiscard]] const char* auto_targeting_label(const Settings& s) noexcept {
    if (!s.targeting) {
        return "Off (needs aid)";
    }
    switch (s.auto_targeting) {
    case AutoTargeting::Off:
        return "Off";
    case AutoTargeting::Slight:
        return "Slight";
    case AutoTargeting::Hard:
        return "Hard";
    }
    return "?";
}

[[nodiscard]] const char* level_label(AutoLevel level) noexcept {
    switch (level) {
    case AutoLevel::On:
        return "On";
    case AutoLevel::Assisted:
        return "Assisted";
    case AutoLevel::AssistGlide:
        return "Assist + Glide";
    case AutoLevel::Off:
        return "Off";
    case AutoLevel::Joystick:
        return "Joystick Rel."; // Joystick Relative, cut to fit the row (#325)
    }
    return "?";
}

[[nodiscard]] const char* units_label(Units u) noexcept {
    switch (u) {
    case Units::Nation:
        return "Nation";
    case Units::Imperial:
        return "Imperial";
    case Units::Metric:
        return "Metric";
    }
    return "?";
}

[[nodiscard]] std::string aim_hint(HeightRule h, const WeaponParams& w) {
    const float band = h == HeightRule::Strict ? w.band_strict_u : w.band_forgiving_u;
    if (h == HeightRule::AutoAim) {
        return "Rounds angle toward targets near the nose";
    }
    return "Hits within " + std::to_string(static_cast<int>(std::lround(band * kFeetPerU))) +
           " ft of the height";
}

// A plane's name without its maker: "P-12E", "He 51B".
[[nodiscard]] std::string short_name(PlaneId id) {
    if (plane_type(id).secret) {
        return "F-22A RAPTOR"; // "Lockheed Martin" is two words of maker
    }
    return std::string(model_name(id));
}

[[nodiscard]] const char* on_off(bool v) noexcept {
    return v ? "On" : "Off";
}

// A volume's bar as text, one character a block: '#' full, '.' empty (Options, Audio, #210). It's
// drawn as blocks (draw_volume); as text it keeps the value's width for the mouse's arrows.
[[nodiscard]] std::string volume_bar(int volume) {
    const int blocks = kVolumeMax / kVolumeStep;
    const int full = std::clamp(volume / kVolumeStep, 0, blocks);
    return std::string(static_cast<std::size_t>(full), '#') +
           std::string(static_cast<std::size_t>(blocks - full), '.');
}

// Draws a volume's bar (volume_bar) at `x`, `y` (the text's top): a block in each character's
// cell, filled for '#' and an outline for '.'.
void draw_volume(SDL_Renderer* r, float x, float y, const std::string& bar, SDL_Color c) {
    colour(r, c);
    for (std::size_t i = 0; i < bar.size(); ++i) {
        const SDL_FRect block{x + static_cast<float>(i) * kGlyph + 1.0f, y, kGlyph - 2.0f,
                              kGlyph - 1.0f};
        if (bar[i] == '#') {
            SDL_RenderFillRect(r, &block);
        } else {
            SDL_RenderRect(r, &block);
        }
    }
}

// A training row's label and value.
void training_row(const Menu& m, const Settings& s, int row, std::string& label,
                  std::string& value) {
    const RangeSetup& r = s.range;
    constexpr std::array<const char*, 4> kStyleLabels = {"Mixed", "Turn-fighter", "Dive & climb",
                                                         "Head-on"};
    constexpr std::array<const char*, kRangeSkills> kSkillLabels = {"Rookie", "Regular", "Veteran",
                                                                    "Ace"};
    constexpr std::array<const char*, kRangeFlakKinds> kFlakLabels = {"Off", "Machine guns",
                                                                      "Cannon", "Heavy"};
    switch (row) {
    case kTrainPlane:
        label = "Plane";
        value = short_name(range_plane(r, m.home));
        break;
    case kTrainUpgrades: {
        label = "Upgrades...";
        // The parts off their factory fit, out of those with a choice (#267).
        const PlaneId plane = range_plane(r, m.home);
        const Outfit& fits = r.fits[static_cast<std::size_t>(plane)];
        int n = 0;
        int of = 0;
        for (int p = 0; p < kListParts; ++p) {
            const auto part = static_cast<FitPart>(p);
            if (part == FitPart::Armour) {
                // ARMOUR counts once, as its one row (owner, 2026-12-12): off the factory's if
                // any zone or TANKS is (#315).
                bool zones = false;
                bool changed = false;
                for (int z = 0; z < kArmourZones; ++z) {
                    zones = zones || ladder_steps(plane, zone_part(z)) > 1;
                    changed = changed || fits.at(zone_part(z)) != 0;
                }
                of += zones ? 1 : 0;
                n += zones && changed ? 1 : 0;
            } else if (ladder_steps(plane, part) > 1) {
                ++of;
                n += fits.at(part) > 0 ? 1 : 0;
            }
        }
        value = std::to_string(n) + " of " + std::to_string(of);
        break;
    }
    case kTrainFighters:
        label = "Enemy fighters";
        value = r.fighters == 0 ? "Off" : std::to_string(r.fighters);
        break;
    case kTrainEnemyNation: {
        const Nation n = range_enemy(r, m.home);
        label = "  their nation";
        value = r.enemy_nation == static_cast<int>(n) ? nation_name(n) : "Mixed";
        break;
    }
    case kTrainFighterPlane: {
        const int one = range_choice(r.fighter_plane, range_fighters(r, m.home));
        label = "  their plane";
        value = one < 0 ? "Mixed" : short_name(static_cast<PlaneId>(one));
        break;
    }
    case kTrainStyle:
        label = "  their style";
        value = kStyleLabels[static_cast<std::size_t>(r.style + 1)];
        break;
    case kTrainSkill:
        label = "  their skill";
        value = kSkillLabels[static_cast<std::size_t>(r.skill)];
        break;
    case kTrainShooting:
        label = "  they shoot";
        value = on_off(r.shooting);
        break;
    case kTrainBombers:
        label = "Bombers";
        value = r.bombers == 0 ? "Off" : std::to_string(r.bombers);
        break;
    case kTrainBomberPlane: {
        const int one = range_choice(r.bomber_plane, range_bombers(r, m.home));
        label = "  their bomber";
        value = one < 0 ? "Mixed" : short_name(static_cast<PlaneId>(one));
        break;
    }
    case kTrainEscorts:
        label = "  with escorts";
        value = on_off(r.escorts);
        break;
    case kTrainFlak:
        label = "Flak";
        value = kFlakLabels[static_cast<std::size_t>(r.flak)];
        break;
    case kTrainDrones:
        label = "Target drones";
        value = on_off(r.drones);
        break;
    case kTrainGround:
        label = "Ground targets";
        value = on_off(r.ground_targets);
        break;
    case kTrainDamage:
        label = "Damage";
        value = on_off(r.damage);
        break;
    case kTrainSupplies:
        label = "Supplies";
        value = r.unlimited ? "Unlimited" : "Real";
        break;
    case kTrainFly:
        label = m.preflight ? "Fly" : "Resume";
        break;
    case kTrainBack:
        label = m.preflight ? "Back" : "Back";
        break;
    default:
        break;
    }
}

[[nodiscard]] const char* training_hint(int row) noexcept {
    switch (row) {
    case kTrainPlane:
        return "Any fighter, any nation";
    case kTrainUpgrades:
        return "Try upgrades before buying them";
    case kTrainBombers:
        return "A formation flying your way, with gunners";
    case kTrainFlak:
        return "A battery north of the start";
    case kTrainDamage:
        return "Off: hits count but can't hurt you";
    case kTrainSupplies:
        return "Ammunition, bombs and fuel";
    default:
        return nullptr; // the keys (hint)
    }
}

// A line that only says which keys to press: none with Navigation Tips off (#358). A row's own
// hint (what a setting does) stays.
[[nodiscard]] std::string nav(const char* keys) {
    return ui::tips() ? std::string(keys) : std::string();
}

// Combined fire's hint (#444), on both of the Controls page's tabs.
[[nodiscard]] const char* combined_hint(const Settings& s) noexcept {
    return s.combined_fire ? "Either button fires guns and cannons"
                           : "Guns and cannons have their own buttons";
}

// The line under the menu: what the highlighted row means, or how to use the page.
[[nodiscard]] std::string hint(const Menu& m, const Settings& s, const WeaponParams& w) {
    if (m.page == MenuPage::End) {
        return ""; // the summary above says it all
    }
    if (m.capturing) {
        return "Press a key or mouse button (Esc: cancel)"; // its row is lit (#445)
    }
    if (m.page == MenuPage::Options) {
        return nav("Enter: open   Esc: back");
    }
    if (m.page == MenuPage::Audio) {
        const int item = audio_item(m, m.row);
        switch (item) { // a type whose sounds haven't landed says when they come, muted or not
        case kAudioExplosions:
            return "Bombs, blasts and flak: coming with the explosions";
        case kAudioWindCues:
            return "Wind, SOS, low fuel, stall buffet: coming with the wind";
        default:
            break;
        }
        if (volume_held(s, item)) {
            return "Muted: turn Mute off to change it";
        }
        switch (item) {
        case kAudioMaster:
            return "All of the game's sound";
        case kAudioEffects:
            return "Every sound effect: each type below is a share of it";
        case kAudioEngines:
            return "Every engine: yours and the other planes'";
        case kAudioGuns:
            return "Your guns: other planes' and hits come next";
        case kAudioMusic:
            return "The music: coming after the effects";
        case kAudioMode:
            return s.sound_mode == SoundMode::Arcade
                       ? "Open air: every sound clear, your engine under the fight"
                       : "From the cockpit: the outside muffled, your engine loud";
        case kAudioMute:
            return s.mute ? "Every sound off; the volumes are kept" : "Sound is on";
        case kAudioBackground:
            return s.quiet_in_background ? "Silent while you're in another window"
                                         : "Keeps playing behind other windows";
        case kAudioBoard:
            return "Hear every sound (test builds only)";
        default:
            break;
        }
        return nav("Left/Right: change   Esc: back");
    }
    if (m.page == MenuPage::Gameplay) {
        switch (m.row) {
        case kGameplayAutoLevel: {
            const AutoLevel level = auto_level_in_use(s, !m.pads.empty());
            return level == AutoLevel::On            ? "The nose levels when you let go"
                   : level == AutoLevel::Assisted    ? "Levels when let go near level"
                   : level == AutoLevel::AssistGlide ? "Assisted, and glides when slow"
                   : level == AutoLevel::Joystick    ? "Follows the stick, levels when centred"
                                                     : "The nose stays where you leave it";
        }
        case kGameplayAim:
            return aim_hint(s.your_aim, w);
        case kGameplayTargeting: {
            const std::optional<PadButton> next = pad_button_of(s.pad, Action::NextTarget);
            // The dial, and the height chevrons on every plane in view (#394, #418).
            if (!ui::prompting()) {
                return "A dial and height chevrons (T: next)";
            }
            return next ? std::string("A dial and height chevrons (") + pad_token(*next) + ": next)"
                        : std::string("A dial and height chevrons");
        }
        case kGameplayAssistance:
            return !s.targeting ? "Turn the targeting aid on to use it"
                   : s.auto_targeting == AutoTargeting::Slight
                       ? "A gentle pull onto a lined-up enemy"
                   : s.auto_targeting == AutoTargeting::Hard ? "Holds your aim; steer to take over"
                                                             : "You do all the aiming";
        case kGameplayCockpit:
            return s.cockpit == CockpitMode::Full        ? "Hits mark the panel and upset gauges"
                   : s.cockpit == CockpitMode::LooksOnly ? "Marks only: gauges read true"
                                                         : "No marks (shot down still shows)";
        case kGameplayTips:
            return s.nav_tips ? "Key hints along the bottom of the menus"
                              : "No key hints in the menus";
        default:
            break;
        }
        return nav("Left/Right: change   Esc: back");
    }
    if (m.page == MenuPage::Controls && m.row == kControlsCombined && !m.on_tabs) {
        return combined_hint(s);
    }
    if (m.page == MenuPage::Controls) {
        return m.on_tabs ? nav("Left/Right: Keyboard or Controller   Esc: back")
                         : nav("Enter: rebind   Delete: clear   Q/E: tabs   Esc: back");
    }
    if (m.page == MenuPage::Display) {
        switch (m.row) {
        case kDisplayZoom:
            return ui::prompting() ? "The play area (zoom in flight too)"
                                   : "The play area (+ and - in flight)";
        case kDisplayFullscreen:
            return ui::prompting() ? nav("Left/Right: change   Esc: back") : "F11 does the same";
        case kDisplayUnits:
            return "Arrows and banners (gauges keep theirs)";
        case kDisplayVsync:
            return "Off: less input lag, may tear";
        case kDisplayWag:
            return "Springy, quivering dashboard needles";
        default:
            return nav("Left/Right: change   Esc: back");
        }
    }
    if (m.page == MenuPage::Pause && m.confirm_main) {
        return "Unbanked points are lost. Press again";
    }
    if (m.page == MenuPage::Base) {
        return m.training       ? ""
               : m.sos_landing  ? "SOS landing: service only, no shop"
               : m.secret_plane ? "The F-22 takes no upgrades"
                                : "The battle waits for you";
    }
    if (m.page == MenuPage::Training) {
        const char* about = training_hint(training_item(m, m.row));
        return about != nullptr ? std::string(about) : nav("Left/Right: change   Esc: back");
    }
    return nav("Esc: resume");
}

// The Controller page's rows (design/controller.md).
void controller_row(const Menu& m, const Settings& s, int i, std::string& label,
                    std::string& value) {
    constexpr std::array<const char*, kDeadZones> kZones = {"None", "Small", "Medium", "Large"};
    switch (i) {
    case kPadRow:
        label = "Pad";
        value = m.pads.empty() ? "NO PAD CONNECTED"
                               : m.pads[static_cast<std::size_t>(m.pad)].substr(0, 18);
        break;
    case kPadLayout: // (#399)
        label = "Stick layout";
        value = s.pad.layout == StickLayout::Twin ? "Twin stick" : "Classic";
        break;
    case kPadInvert:
        label = "Invert dive/climb";
        value = s.pad.invert ? "On" : "Off";
        break;
    case kPadDeadZone:
        label = "Dead zone";
        value = kZones[static_cast<std::size_t>(s.pad.dead_zone)];
        break;
    case kPadResponse:
        label = "Stick response";
        value = s.pad.response == StickResponse::Curved ? "Curved" : "Straight";
        break;
    case kPadCombined: // (#444)
        label = "Combined fire";
        value = on_off(s.combined_fire);
        break;
    case kPadReset:
        label = "Reset buttons";
        break;
    case kPadBack:
        label = "Back";
        break;
    default:
        label = action_name(kPadActions[static_cast<std::size_t>(i - kPadFirstAction)]);
        break;
    }
}

// The Controls page's tab row (#358), where its title would be: KEYBOARD and CONTROLLER, the
// shown one lit (in the row colour while the cursor is on the tabs).
void draw_tabs(SDL_Renderer* r, const Menu& m, int view_w, int view_h) {
    const MenuTabs t = menu_tabs(m, view_w, view_h);
    const std::optional<ControlsTab> shown = controls_tab(m);
    constexpr std::array<const char*, 2> kNames = {"KEYBOARD", "CONTROLLER"};
    for (std::size_t i = 0; i < kNames.size(); ++i) {
        const bool on = shown && static_cast<std::size_t>(*shown) == i;
        const SDL_FRect box{t.x[i], t.y, t.w[i], t.h};
        if (on) {
            colour(r, m.on_tabs ? SDL_Color{70, 82, 104, 255} : SDL_Color{40, 48, 62, 255});
            SDL_RenderFillRect(r, &box);
        }
        text(r, t.x[i] + 4.0f, t.y + 2.0f, kNames[i],
             on ? SDL_Color{255, 236, 170, 255} : SDL_Color{150, 150, 135, 255});
    }
}

// A row's name and its value ("" for none).
void row_text(const Menu& m, const Settings& s, int i, std::string& label, std::string& value) {
    const bool action = m.page == MenuPage::Controls && i < static_cast<int>(kActions);
    if (m.page == MenuPage::End) {
        switch (end_item(m.end_hangar, i)) {
        case EndItem::FlyAgain:
            label = "Fly again";
            break;
        case EndItem::Hangar:
            label = "Hangar";
            break;
        case EndItem::Options:
            label = "Options";
            break;
        case EndItem::MainMenu:
            label = "Main menu";
            break;
        case EndItem::Quit:
            label = "Quit game";
            break;
        }
    } else if (m.page == MenuPage::Pause) {
        switch (pause_item(m.training, i, m.network)) {
        case PauseItem::Resume:
            label = "Resume";
            break;
        case PauseItem::Restart:
            label = m.training ? "Restart flight" : "Restart run";
            break;
        case PauseItem::Setup:
            label = "Training Options";
            break;
        case PauseItem::Options:
            label = "Options";
            break;
        case PauseItem::Leave:
            label = "Leave training";
            break;
        case PauseItem::Players:
            label = "Players";
            break;
        case PauseItem::MainMenu:
            label = "Main menu";
            break;
        case PauseItem::Quit:
            label = "Quit game";
            break;
        }
    } else if (m.page == MenuPage::Base) {
        label = i == kBaseTakeOff ? "Take off"
                : m.training      ? "Leave training"
                : i == kBaseShop  ? (m.sos_landing    ? "Shop (closed after an SOS)"
                                     : m.secret_plane ? "Shop (none for the F-22)"
                                                      : "Shop")
                                  : "Stand down";
    } else if (m.page == MenuPage::Training) {
        training_row(m, s, training_item(m, i), label, value);
    } else if (m.page == MenuPage::Display) {
        constexpr std::array<const char*, kDisplayRows> kLabels = {
            "Zoom", "Fullscreen", "Units", "Frame rate", "VSync", "Needle wag", "Back"};
        constexpr std::array<const char*, kZooms> kZoomLabels = {"Close", "Medium", "Far"};
        label = kLabels[static_cast<std::size_t>(i)];
        value = i == kDisplayZoom         ? kZoomLabels[static_cast<std::size_t>(s.zoom)]
                : i == kDisplayFullscreen ? on_off(s.fullscreen)
                : i == kDisplayUnits      ? units_label(s.units)
                : i == kDisplayFps        ? on_off(s.show_fps)
                : i == kDisplayVsync      ? on_off(s.vsync)
                : i == kDisplayWag        ? on_off(s.needle_wag)
                                          : "";
    } else if (m.page == MenuPage::Options) {
        // Its groups (owner, 2026-12-13, #358).
        constexpr std::array<const char*, kOptionsRows> kLabels = {
            "Display...", "Audio...", "Controls...", "Gameplay...", "Back"};
        label = kLabels[static_cast<std::size_t>(i)];
    } else if (m.page == MenuPage::Audio) {
        // The types of effect are indented under Effects (owner, 2026-12-19).
        constexpr std::array<const char*, kAudioRows> kLabels = {
            "Master",         "Effects", "  Engines",  "  Guns", "  Explosions",
            "  Wind & Cues",  "Music",   "Sound Mode", "Mute",   "Quiet in Background",
            "Sound Board...", "Back"};
        const int item = audio_item(m, i);
        label = kLabels[static_cast<std::size_t>(item)];
        value = item == kAudioMaster       ? volume_bar(s.master_volume)
                : item == kAudioEffects    ? volume_bar(s.effects_volume)
                : item == kAudioEngines    ? volume_bar(s.engines_volume)
                : item == kAudioGuns       ? volume_bar(s.guns_volume)
                : item == kAudioExplosions ? volume_bar(s.explosions_volume)
                : item == kAudioWindCues   ? volume_bar(s.wind_cues_volume)
                : item == kAudioMusic      ? volume_bar(s.music_volume)
                : item == kAudioMode
                    ? std::string(s.sound_mode == SoundMode::Arcade ? "Arcade" : "Simulation")
                : item == kAudioMute       ? on_off(s.mute)
                : item == kAudioBackground ? on_off(s.quiet_in_background)
                                           : "";
    } else if (m.page == MenuPage::Gameplay) {
        // The owner's names (#358).
        constexpr std::array<const char*, kGameplayRows> kLabels = {
            "Auto-Leveling",  "Aiming Tolerance", "Targeting Aid", "Target Assistance",
            "Cockpit Damage", "Navigation Tips",  "Back"};
        label = kLabels[static_cast<std::size_t>(i)];
        constexpr std::array<const char*, kCockpitModes> kCockpitLabels = {"Full", "Looks only",
                                                                           "Off"};
        value = i == kGameplayCockpit      ? kCockpitLabels[static_cast<std::size_t>(s.cockpit)]
                : i == kGameplayAutoLevel  ? level_label(auto_level_in_use(s, !m.pads.empty()))
                : i == kGameplayAim        ? aim_label(s.your_aim)
                : i == kGameplayTargeting  ? on_off(s.targeting)
                : i == kGameplayAssistance ? auto_targeting_label(s)
                : i == kGameplayTips       ? on_off(s.nav_tips)
                                           : "";
    } else if (m.page == MenuPage::Controller) {
        controller_row(m, s, i, label, value);
    } else {
        label = action                   ? action_name(static_cast<Action>(i))
                : i == kControlsCombined ? "Combined fire" // a setting among the keys (#444)
                : i == kControlsReset    ? "Reset to defaults"
                                         : "Back";
        value = i == kControlsCombined ? on_off(s.combined_fire) : "";
    }
}

} // namespace

std::string key_label(int scancode) {
    if (scancode == kNoKey) {
        return "-";
    }
    if (const std::string button = mouse_name(scancode); !button.empty()) {
        return button; // a mouse button (#445)
    }
    const auto code = static_cast<SDL_Scancode>(scancode);
    std::string name = SDL_GetKeyName(SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false));
    if (name.empty()) {
        name = SDL_GetScancodeName(code);
    }
    if (name.empty()) {
        name = "key " + std::to_string(scancode);
    }
    // "Left Shift" and "Right Ctrl" as "L Shift" and "R Ctrl", so they fit their column.
    for (const char* side : {"Left ", "Right "}) {
        if (name.rfind(side, 0) == 0) {
            name = std::string(1, side[0]) + " " + name.substr(std::string(side).size());
        }
    }
    return name.substr(0, kKeyChars);
}

int menu_value_chars(const Menu& m, const Settings& s, int row) {
    if (row < 0 || row >= menu_rows(m)) {
        return 0;
    }
    std::string label;
    std::string value;
    row_text(m, s, row, label, value);
    return static_cast<int>(value.size());
}

bool menu_value_tight(const Menu& m, const Settings& s, int row) {
    if (m.page != MenuPage::Controller || row < 0 || row >= menu_rows(m)) {
        return false; // only the Controller page's rows tighten (#399)
    }
    std::string label;
    std::string value;
    row_text(m, s, row, label, value);
    return !value.empty() &&
           value_tight(static_cast<int>(label.size()), static_cast<int>(value.size()),
                       menu_layout(m, 480, 270).w);
}

void draw_menu(SDL_Renderer* r, const Menu& m, const Settings& s, const WeaponParams& weapons,
               int view_w, int view_h) {
    if (m.page == MenuPage::Closed) {
        return;
    }
    const SDL_Color title{255, 236, 170, 255};
    const SDL_Color plain{236, 232, 200, 255};
    const SDL_Color dim{150, 150, 135, 255};
    const MenuLayout l = menu_layout(m, view_w, view_h);
    const int rows = menu_rows(m);
    const bool end = m.page == MenuPage::End;

    if (m.page == MenuPage::Controller) {
        ControllerPage page;
        page.model = m.pad_model;
        page.lit = m.on_tabs ? -1 : m.row;
        page.capturing = m.capturing;
        page.buttons = s.pad.buttons;
        page.tabs = true; // the Controls page's tab (#358): the tabs are its title
        page.on_tabs = m.on_tabs;
        // The stick layout (#399): the sticks' captions, and its row's hint while it's lit.
        page.layout = s.pad.layout;
        if (!m.on_tabs && !m.capturing && m.row == kPadLayout) {
            page.row_hint = s.pad.layout == StickLayout::Twin
                                ? "Left turns and throttles, right pitches"
                                : "Left stick flies, right stick throttle";
        }
        // Combined fire (#444): its row's hint, and both fire buttons' words.
        page.combined_fire = s.combined_fire;
        if (!m.on_tabs && !m.capturing && m.row == kPadCombined) {
            page.row_hint = combined_hint(s);
        }
        for (int i = 0; i < rows; ++i) {
            ControllerRow row;
            row_text(m, s, i, row.label, row.value);
            if (i >= kPadFirstAction && i < kPadReset) {
                const Action a = kPadActions[static_cast<std::size_t>(i - kPadFirstAction)];
                row.button = s.pad.buttons[static_cast<std::size_t>(a)];
            }
            page.rows.push_back(std::move(row));
        }
        draw_controller_page(r, page, view_w, view_h);
        draw_tabs(r, m, view_w, view_h);
        return;
    }

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (end) {
        // The end screen's one window (#348): the run's stats over its menu, no shade, title or
        // hint (#234). The menu's rows stay where they were; the stats sit above them.
        const EndWindow win = end_window(m, view_w, view_h);
        const SDL_FRect panel{win.x, win.y, win.w, win.h};
        colour(r, SDL_Color{18, 24, 32, 232});
        SDL_RenderFillRect(r, &panel);
        if (!m.end_rows.empty()) {
            const SDL_Color good{160, 220, 140, 255};
            const SDL_Color warn{240, 170, 90, 255};
            float line = win.y + 5.0f;
            for (const SummaryRow& row : m.end_rows) {
                const bool total = row.label == "BANKED" || row.label == "WOULD BANK";
                const bool lost = row.label == "NOT HOME: LOST";
                const SDL_Color c = total ? good : lost ? warn : title;
                if (row.value.empty()) {
                    centred(r, view_w, line, row.label, c);
                } else {
                    text(r, win.stats_x + 60.0f, line, row.label, c);
                    ui::text_right(r, win.stats_x + win.frame_w - 60.0f, line, row.value, c);
                }
                line += kSummaryRowH;
            }
            // A thin line between the stats and the menu.
            const SDL_FRect divider{win.x + 8.0f, win.divider_y, win.w - 16.0f, 1.0f};
            colour(r, SDL_Color{70, 82, 104, 255});
            SDL_RenderFillRect(r, &divider);
        }
    } else {
        const SDL_FRect shade{0.0f, 0.0f, static_cast<float>(view_w), static_cast<float>(view_h)};
        colour(r, SDL_Color{0, 0, 0, 130});
        SDL_RenderFillRect(r, &shade);
        // At base the sortie's report sits between the title and the rows.
        const float above =
            m.page == MenuPage::Base ? static_cast<float>(m.report.size()) * 10.0f + 4.0f : 0.0f;
        const SDL_FRect panel{l.x - 8.0f, l.y - 28.0f - above, l.w + 16.0f,
                              static_cast<float>(rows) * l.row_h + 52.0f + above};
        colour(r, SDL_Color{18, 24, 32, 232});
        SDL_RenderFillRect(r, &panel);
        if (m.page == MenuPage::Base) {
            float line = l.y - above;
            for (const std::string& said : m.report) {
                centred(r, view_w, line, said, plain);
                line += 10.0f;
            }
        }
        if (m.page == MenuPage::Controls) {
            draw_tabs(r, m, view_w, view_h); // the Controls page's tabs are its title (#358)
        } else {
            centred(r, view_w, l.y - 20.0f - above,
                    m.page == MenuPage::Pause      ? (m.training ? "TRAINING - PAUSED" : "PAUSED")
                    : m.page == MenuPage::Options  ? "OPTIONS"
                    : m.page == MenuPage::Display  ? "DISPLAY"
                    : m.page == MenuPage::Audio    ? "AUDIO"
                    : m.page == MenuPage::Gameplay ? "GAMEPLAY SETTINGS"
                    : m.page == MenuPage::Training
                        ? "TRAINING OPTIONS"
                        : (m.sos_landing && !m.training ? "SOS LANDING" : "AT BASE"),
                    title);
        }
    }

    for (int i = 0; i < rows; ++i) {
        const float y = l.y + static_cast<float>(i) * l.row_h;
        const bool lit = i == m.row && !m.on_tabs;
        const bool action = m.page == MenuPage::Controls && i < static_cast<int>(kActions);
        if (lit) {
            const SDL_FRect bar{l.x, y, l.w, l.row_h - 1.0f};
            colour(r, SDL_Color{70, 82, 104, 255});
            SDL_RenderFillRect(r, &bar);
        }
        // A row that can't be chosen is dimmed: the base's shop after an SOS or in the F-22, and a
        // type volume whose sounds haven't landed yet (#407).
        const bool shut = (m.page == MenuPage::Base && (m.sos_landing || m.secret_plane) &&
                           !m.training && i == kBaseShop) ||
                          (m.page == MenuPage::Audio && audio_coming(audio_item(m, i)));
        const SDL_Color c = shut ? dim : lit ? title : plain;
        const float ty = y + (l.row_h < 10.0f   ? 1.0f
                              : l.row_h < 12.0f ? 2.0f
                                                : 3.0f); // centred in a tight row
        std::string label;
        std::string value;
        row_text(m, s, i, label, value);
        text(r, l.x + 6.0f, ty, label, c);
        if (!value.empty()) {
            // A row that can't be changed just now has no arrows and is dimmed: Target
            // Assistance with the targeting aid off, a volume while muted.
            const bool audio = m.page == MenuPage::Audio;
            const bool fixed =
                (m.page == MenuPage::Gameplay && i == kGameplayAssistance && !s.targeting) ||
                (audio && (volume_held(s, audio_item(m, i)) || audio_coming(audio_item(m, i))));
            const std::string shown = fixed ? value : "< " + value + " >";
            const float vx = l.x + l.w - static_cast<float>(shown.size()) * kGlyph - 6.0f;
            if (audio && audio_volume(audio_item(m, i))) {
                // A volume's bar is drawn as blocks between its arrows (#210). Without them (muted,
                // or greyed until its sounds land) it stays where it was, in line with the others.
                const float ax =
                    l.x + l.w - (static_cast<float>(value.size()) + 4.0f) * kGlyph - 6.0f;
                const float bar_x = ax + 2.0f * kGlyph;
                if (!fixed) {
                    text(r, ax, ty, "<", c);
                    text(r, bar_x + (static_cast<float>(value.size()) + 1.0f) * kGlyph, ty, ">", c);
                }
                draw_volume(r, bar_x, ty, value, fixed ? dim : c);
            } else {
                text(r, vx, ty, shown, fixed ? dim : c);
            }
        }
        if (action) {
            const KeyPair& keys = s.keys[static_cast<std::size_t>(i)];
            for (int slot = 0; slot < kKeySlots; ++slot) {
                const float x = l.slot_x[static_cast<std::size_t>(slot)];
                const int code = slot == 0 ? keys.main : keys.alt;
                const bool here = lit && slot == m.slot;
                if (here) {
                    const SDL_FRect box{x, y, l.slot_w - 4.0f, l.row_h - 1.0f};
                    colour(r, m.capturing ? SDL_Color{150, 90, 40, 255}
                                          : SDL_Color{104, 118, 146, 255});
                    SDL_RenderFillRect(r, &box);
                }
                const std::string name = here && m.capturing ? "..." : key_label(code);
                text(r, x + 3.0f, ty, name, code == kNoKey && !here ? dim : c);
            }
        }
    }
    if (!end) {
        centred(r, view_w, l.y + static_cast<float>(rows) * l.row_h + 10.0f,
                ui::prompt(hint(m, s, weapons)), dim);
    }
}

} // namespace wof::game
