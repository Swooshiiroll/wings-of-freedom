// Wings of Freedom: SDL3 front end (design/flight.md). The world is drawn 1:1 in art pixels into a
// render target the size of the view, then shown at the largest whole-number scale that fits the
// window, so the pixels stay square and crisp. Screens that 270 doesn't divide evenly show more of
// the world.
//
//   WingsOfFreedom [--seed N] [--window WxH] [--shot FILE.png] [--ticks N] [--heading DEG]
//                  [--height U] [--pitch DEG] [--throttle PCT] [--at X,Y] [--overlay]
//                  [--height-rule loose|tight|auto] [--targets] [--wave N] [--fire] [--bomb]
//                  [--nation us|de|uk|jp] [--plane ID] [--sprite-sheet FILE.png] [--sprite-scale
//                  PCT]
//                  [--version]
//     --seed N        developer tool: the ground from seed N (decimal, or 0x hex)
//     --window WxH    developer tool: open the window at W x H
//     --shot FILE     developer tool: fly N ticks with no input (--ticks, default 120), save the
//                     view to FILE (PNG) and exit
//     --heading DEG   developer tool: the plane's starting heading (0 north, 90 east)
//     --height U      developer tool: the plane's starting height in u (default: tuning.txt)
//     --pitch DEG     developer tool: the plane's starting pitch (it eases back to level)
//     --throttle PCT  developer tool: the plane's starting throttle, 0-100
//     --at X,Y        developer tool: the plane's starting ground position in u (default: the
//                     middle of the battle area's south end, 1440,480)
//     --overlay       developer tool: start with the F1 overlay shown
//     --height-rule R your gun aim: loose, tight or auto (else settings.txt's)
//     --runway S      developer tool: start with the runway closed for S seconds
//     --intro S       developer tool: a shot keeps the mission intro (design/flight.md, A run's
//                     opening) and is taken S seconds into it; without it a shot skips the intro
//     --sos           developer tool: call the SOS at the start (the escort arrives in 20 s)
//     --burn S        developer tool: start with the engine on fire, S seconds into the fire
//     --wrecks AGE    developer tool: lay a crash site of your plane in each look (steep,
//                     middle, shallow) side by side across your path, ahead of where a --shot
//                     ends, landed AGE seconds before, its fire, charring and smoke that age's
//                     (design/crash_sites.md)
//     --wreck-plane ID  developer tool: --wrecks lays that plane's crash sites, any plane by
//                     its --plane id, bombers too (b10b, he111b, b6a, do23g)
//     --menu PAGE     developer tool: start with a menu page open (pause, options, display,
//     audio, gameplay, controls or controller: the Controls page's two tabs), or
//                     with --shot, hangar: the hangar; end: a run just ended (#234); slots: the
//                     save slots with a sample list (slots-pick has a slot lit; slots-name,
//                     -older, -newer or -delete have that dialog open)
//                     mp-name, mp, mp-host, mp-join, mp-password, mp-refused, mp-lobby,
//                     scoreboard, spectate, mp-base, mp-base-sos, mp-summary, mp-joining,
//                     mp-hangar, mp-hangar-base (opened at base, its clock),
//                     mp-hangar-vault (Banks Shared's VAULT), mp-hangar-refused (and
//                     INSUFFICIENT FUNDS), mp-give-save,
//                     mp-ip-list, mp-ip-add, mp-ip-pilots, mp-coop-saves (Host game's
//                     list), mp-server-add, mp-server-edit, mp-server-remove (Join's
//                     saved servers, #388) or players: multiplayer's
//                     screens from samples (design/multiplayer.md)
//     --game-dir DIR  developer tool: the save slots and settings.txt in DIR instead of the
//                     game directory (design/saves.md)
//     --fits LIST     developer tool: fly with fits (all, or part=step,...: engine=2,guns=1,
//                     ammo=2; parts engine guns fuel armour bombs flaps ammo sight
//                     suppression gunner); nothing is saved
//     --points N      developer tool: the hangar with N points; nothing is saved
//     --unlock-all    developer tool: the hangar with every plane, fit and paint look; nothing
//                     is saved
//     --raptor        developer tool: the F-22A secret plane already unlocked (nothing is saved)
//     --xwing         developer tool: the XF-77 Starling already unlocked (nothing is saved)
//     --look L        your plane's paint in a shot or sheet: plain, ace or tour (#290)
//     --units U       arrows and banners in nation, imperial or metric units (else settings.txt)
//     --zoom Z        the play area: close, medium or far (else settings.txt); a screenshot is
//                     composed as on a 1080p screen
//     --targets       developer tool: start with the practice targets
//     --auto-target M developer tool: auto-targeting off, slight or hard (else settings.txt)
//     --wave N        developer tool: the first wave is wave N
//     --seats N       developer tool, with --shot: a multiplayer game of N seats (2-8) on this PC,
//                     all flying your plane in formation, the others hands-off
//                     (design/multiplayer.md)
//     --seat S        with --seats: the seat you fly and the view follows (0 the leader)
//                     (each seat starts at its formation spot, so --at and --heading don't apply)
//     --bots          with --seats: the other seats are bots, on your wing; with --host --lobby:
//                     every free seat a bot as the lobby opens (#361, design/bots_and_rules.md)
//     --bot B         the bots' behaviour: hunter, wingman (the default) or wingman-hunter
//     --bot-skill S   their skill: rookie, seasoned (the default), veteran or ace
//     --host [PORT]   multiplayer from the command line (the title's Multiplayer has its screens):
//                     host a co-op game (port 47815, --players N seats, 2-8, default 4), its
//                     battle at once, or with --lobby its lobby first, in the co-op save --coop
//                     NAME ("Co-op 1" by default, made if it's new; design/coop_saves.md);
//                     --join ADDRESS[:PORT] joins one; --name NAME and --password P for either;
//                     --ready is Ready in the lobby at once. In it: Tab (pad Select) held shows
//                     the scoreboard; at base Enter,
//                     Space or A takes off; waiting to respawn, Left and Right (d-pad) switch the
//                     teammate you watch; once it's over Enter, Esc or A goes back to the lobby.
//                     With --shot it runs hidden in real time and saves at --ticks of the host's
//                     battle (give the host more --ticks than its players).
//     --fire, --bomb  developer tool: with --shot, hold the guns or the bomb release throughout
//     --hold NAME=S   developer tool: with --shot, the message strip as a held button shows it,
//                     its bar S full (0..1)
//     --sprite-sheet F  developer tool: save every baked pose of your fighter to F (PNG) and exit;
//                     with --damage, a lost wing or tail is left off
//     --sprite-scale PCT  developer tool: the sprite sheet's size, 25-150 (in steps of 1/8)
//     --model-views F developer tool: save your plane's model from the side, top and front on a
//                     u grid to F (PNG) and exit, to check against a reference (tools/plane-ref)
//     --views-scale N, --views-half U  developer tool: its px per u (1-32, 8) and how many u
//                     each panel reaches from the model's origin (10-200, 40)
//     --bomb-sheet F  developer tool: save the mock-up picture of the bomb look (each nation's
//                     bomb, its blast and its crater, design/bomb_effects.md) to F (PNG) and
//                     exit; needs no window
//     --crash-sheet F developer tool: save the mock-up picture of the crash sites (each plane's
//                     wreck in the three looks with its bits, lost parts, the charring,
//                     design/crash_sites.md) to F (PNG) and exit; needs no window
//     --layout-preview F  developer tool: save the annotated map of the layout --layout PATH
//                     names to F (PNG) and exit (design/map_layout.md); --preview-scale U sets
//                     its u per pixel (4-256, 32)
//     --kill-feed N   developer tool: with --shot and --seats, sample rows in multiplayer's
//                     kill feed (1 to 4, design/kill_feed.md) and points being added up
//     --sound-board   developer tool: start on the sound board (design/sound.md, The sound
//                     board): every recipe in assets/sound/ and tune in assets/music/, played
//                     with Enter, flown past with F, muffled with M, a loop's throttle on
//                     Left/Right, an engine's plane on Q/E, as a plane its Sound Mode on C; Esc
//                     quits. With --shot it draws the board (no audio device) to the PNG and
//                     exits. Options, Audio opens it in the game too. --board-sound NAME picks a
//                     sound on it, --board-as ID[:STEP] plays an engine's as that plane and engine
//                     step, and --board-mode arcade|simulation hears it in that Sound Mode (#407);
//                     with --shot, one it can't pick saves no shot (exit code 1). Its GUNS rows
//                     (#408) fire a gun type while G (the pad's LT) is held, alone or (Q/E) as a
//                     plane's fit: --board-sound GUN-ID picks one, and --board-as
//                     ID[:STEP|:gunner] plays that plane's fit or its rear gunner (a bomber's
//                     gunners); F flies it past you firing. Its HITS rows (#408), a calibre
//                     each, land that calibre's usual gun on you while G is held, on what Q/E
//                     pick: --board-sound hit-cannon20 --board-as fabric (metal, fabric, engine,
//                     armour or wood); or a bomb (#409), from a height or under your guns:
//                     --board-sound bomb-500lb --board-as 5000ft (or guns); or a
//                     crash: --board-sound crash-steep --board-as p51d (-middle, -shallow,
//                     -collision); or a flak gun, that far off: --board-sound flak-de-heavy
//                     --board-as 5000ft (-cannon, -mg). --board-fly S (with
//                     --shot) shows the picked sound S seconds into its fly-by
//     --sound-sheet DIR  developer tool: render every recipe in assets/sound/ (custom/sound/
//                     overrides) into DIR as NAME.wav (48 kHz mono 16-bit; a loop its length's
//                     preview) and NAME.png (waveform and spectrum), with numbers.txt (length,
//                     peak, RMS, pitch for each) and exit; needs no window and plays nothing. It
//                     also renders the engine model's specs (model-*.wav) and the gun model's
//                     29 guns and every fighter's fit at every GUNS step, ARCADE and SIMULATION,
//                     and guns, fits and bombers' gunners flown past you (gun-*.wav, #408), and
//                     each calibre's hits on each surface and in flight (hit-*.wav, hits-*.wav),
//                     and the bombs, crashes and flak (blast-*, rush-*, bomb*-*, crash*-*,
//                     collision-* and flak-*.wav, #409), and hits on other planes at three
//                     strengths and what's outside your plane before and since #463
//                     (hits-quiet-*, outside-*.wav), and the pops of the engines on recipes
//                     (pops-*.wav, #419), with their measures and guards
//     --ref-sheet DIR developer tool: picture every *.wav in DIR (48 kHz mono 16-bit, a real
//                     recording to match a recipe against) as NAME.png like the sound sheet's,
//                     with numbers.txt, and exit; --ref-from S and --ref-len S picture a stretch
//                     of each, --ref-mark HZ marks a frequency and its multiples (design/sound.md,
//                     The sound board, --ref-sheet); needs no window and plays nothing. Its
//                     numbers.txt has the engine measures (design/sound_engine_model.md,
//                     Validation): the firing line looked for near --ref-mark (else the pulse),
//                     and with --ref-cylinders N (firing events a cycle) the comb
//     --nation us|de|uk|jp  skip the nation screen
//     --plane ID      fly that fighter at once, without the hangar: p12e, p26a, p36a, p40b,
//                     p40e, f4f4, p38f (US), ar65, he51b, bf109b, bf109e3, bf110c, bf109f4,
//                     fw190a3, ju87d, bf109g6, fw190a8, fw190f8, fw190d9 (Germany), fury1,
//                     gauntlet2, gladiator1, hurricane1, spitfire1, beaufighter1, hurricane2c,
//                     spitfire5b, typhoon1b, spitfire9, mosquito6, tempest5 (UK), p47d, f6f3, p51b,
//                     f4u1d, p51d (US, 1943-45), a2n, ki10, a5m4, ki27b, a6m2,
//                     ki43, ki44, ki45, ki61, a6m5, ki84, n1k2 (Japan)
//     --version       print the version and exit
//
// Keys (design/flight.md, Controls; rebindable in the menu): Left/Right turn, Up dive, Down climb,
// Shift/Ctrl throttle up/down, Z guns, A cannons, X bombs (hold to ripple), C switch heavy weapon,
// T next target further out (held: the one nearest the nose), F and P held 1 s for the extinguisher
// and SOS, Esc the pause menu. Pads: design/controller.md. Developer keys: F1 overlay, F11
// fullscreen; in Training only, F4 bomb marker, F5/F6 take hits, F7 repair, the number pad damages
// single parts (9 starts a fire). When a run ends, Enter or R starts a new one.
// The tuning file (tuning.txt next to the executable) is reloaded when it changes, and so are the
// sound recipes (assets/sound/, custom/sound/).

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <future>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "core/body.hpp"
#include "core/bomb_sheet.hpp"
#include "core/bot_ai.hpp"
#include "core/camera.hpp"
#include "core/cockpit_damage.hpp"
#include "core/controls.hpp"
#include "core/coop_saves.hpp"
#include "core/crash_sheet.hpp"
#include "core/damage.hpp"
#include "core/dashboard.hpp"
#include "core/edge_arrows.hpp"
#include "core/engine_revs.hpp"
#include "core/fire.hpp"
#include "core/fixed_step.hpp"
#include "core/flight.hpp"
#include "core/ground.hpp"
#include "core/hangar.hpp"
#include "core/hash.hpp"
#include "core/height_aid.hpp"
#include "core/intro.hpp"
#include "core/iso.hpp"
#include "core/layout.hpp"
#include "core/map.hpp"
#include "core/menu.hpp"
#include "core/menu_nav.hpp"
#include "core/mp_files.hpp"
#include "core/mp_front.hpp"
#include "core/mp_screens.hpp"
#include "core/net_play.hpp"
#include "core/pad_echo.hpp"
#include "core/pad_icons.hpp"
#include "core/progress.hpp"
#include "core/radar.hpp"
#include "core/rng.hpp"
#include "core/rules_page.hpp"
#include "core/score.hpp"
#include "core/secret.hpp"
#include "core/settings.hpp"
#include "core/showcase.hpp"
#include "core/slot_list.hpp"
#include "core/slots.hpp"
#include "core/sound_sheet.hpp"
#include "core/synth.hpp"
#include "core/targeting.hpp"
#include "core/targets.hpp"
#include "core/text.hpp"
#include "core/training.hpp"
#include "core/tuning.hpp"
#include "core/units.hpp"
#include "core/unlocks.hpp"
#include "core/upgrades.hpp"
#include "core/version.hpp"
#include "core/view.hpp"
#include "core/view_xf.hpp"
#include "core/weapons.hpp"
#include "core/world.hpp"
#include "core/wreck.hpp"
#include "core/wreck_fx.hpp"
#include "core/wreck_site.hpp"
#include "game/asset_path.hpp"
#include "game/audio.hpp"
#include "game/balance_sheet.hpp"
#include "game/bindings.hpp"
#include "game/blast_sheet.hpp"
#include "game/blast_sounds.hpp"
#include "game/bomb_sprites.hpp"
#include "game/crash_sound_sheet.hpp"
#include "game/dashboard_view.hpp"
#include "game/effects.hpp"
#include "game/engine_sheet.hpp"
#include "game/engine_sounds.hpp"
#include "game/fault_sheet.hpp"
#include "game/feed_view.hpp"
#include "game/flak_sheet.hpp"
#include "game/front_view.hpp"
#include "game/game_dir.hpp"
#include "game/gamepad.hpp"
#include "game/glide_sounds.hpp"
#include "game/ground_view.hpp"
#include "game/gun_sheet.hpp"
#include "game/gun_sounds.hpp"
#include "game/hangar_view.hpp"
#include "game/hit_sheet.hpp"
#include "game/hit_sounds.hpp"
#include "game/menu_view.hpp"
#include "game/mp_view.hpp"
#include "game/outside_sheet.hpp"
#include "game/pad_view.hpp"
#include "game/plane_sprites.hpp"
#include "game/pops_sheet.hpp"
#include "game/rules_view.hpp"
#include "game/showcase_view.hpp"
#include "game/slots_view.hpp"
#include "game/sound_board.hpp"
#include "game/ui_draw.hpp"
#include "game/wound_sheet.hpp"
#include "game/wound_sounds.hpp"
#include "net/crypto.hpp"
#include "net/game_link.hpp"
#include "net/lan.hpp"

namespace {

using namespace wof;

constexpr std::int64_t kTickNs = 1'000'000'000 / kTicksPerSecond;
constexpr int kMaxTicksPerFrame = 8;
constexpr Uint64 kTuningCheckNs = 500'000'000; // the tuning file is checked this often
constexpr float kGlyph = 8.0f;                 // the debug font's character size
constexpr int kShotScale = 4;                  // --shot: the view at 1080p's size

// A saved server's host name looked up on a worker of its own (#388; net::lookup waits on DNS).
// The worker is detached and fills a promise, so dropping the future (or quitting) never waits for
// it, as a std::async's would. If no thread can be made, the name is simply not found.
std::future<std::string> lookup_async(const std::string& host) {
    auto found = std::make_shared<std::promise<std::string>>();
    std::future<std::string> answer = found->get_future();
    try {
        std::thread([found, host]() { found->set_value(wof::net::lookup(host)); }).detach();
    } catch (const std::system_error&) {
        found->set_value(std::string());
    }
    return answer;
}

struct Options {
    bool has_seed = false;
    std::uint64_t seed = 0;
    int window_w = 0; // 0: the largest 480x270 multiple that fits the screen
    int window_h = 0;
    const char* shot = nullptr;
    long ticks = 120;
    float heading = 0.0f;
    bool has_height = false;
    float height = 0.0f;
    bool has_pitch = false;
    float pitch = 0.0f;
    bool has_throttle = false;
    float throttle_pct = 0.0f;
    bool has_at = false;
    int at_x = 0;
    int at_y = 0;
    bool overlay = false;
    bool has_height_rule = false; // --height-rule: your gun aim, over settings.txt's
    HeightRule height_rule = HeightRule::Forgiving;
    MenuPage menu = MenuPage::Closed; // --menu: start with a menu page open (for screenshots)
    bool targets = false;             // practice targets (off since the enemies came)
    int wave = 1;                     // --wave N: the first wave's number
    int seats = 0;                    // --seats N: a multiplayer game of N seats (a shot)
    int seat = 0;                     // --seat S: yours in it
    // --bots: the other seats are bots (#361 step 3), a --seats shot's, or with --host --lobby
    // every free seat at the lobby's opening; --bot and --bot-skill set them up.
    bool bots = false;
    BotSetup bot{};
    // Multiplayer from the command line (#338; the title's Multiplayer has its screens): host a
    // co-op game, or join one.
    bool host = false;                 // --host [PORT]
    std::uint16_t port = kDefaultPort; // its port
    int players = 4;                   // --players N: the game's seats, yours with them
    bool lobby = false;                // --lobby: the host opens its lobby, not the battle at once
    std::string coop;   // --coop NAME: the co-op save --host plays (none: "Co-op 1"; made if new)
    bool ready = false; // --ready: Ready in the lobby at once (hidden tests)
    const char* join = nullptr;    // --join ADDRESS[:PORT]
    std::string pilot_name;        // --name NAME: yours in it
    std::string password;          // --password P
    float runway_s = 0.0f;         // --runway S: start with it closed
    bool runway_once = false;      // --runway once: shut until the wave's clear (#361 mock-up)
    bool tips_off = false;         // --tips off: Navigation Tips off, for a shot (#358)
    bool targeting_off = false;    // --targeting off: the Targeting Aid off, for a shot (#394)
    bool has_stick_layout = false; // --stick-layout classic|twin: the pad's (#399)
    StickLayout stick_layout = StickLayout::Classic;
    bool combined_fire = false;        // --combined-fire on: Combined fire on, for a shot (#444)
    int kill_feed = 0;                 // --kill-feed N: sample rows in the kill feed, for a shot
    float intro_s = -1.0f;             // --intro S: a shot S seconds into the mission intro
    bool sos = false;                  // --sos: call it at the start
    bool hold_fire = false;            // --shot: hold the guns
    bool hold_bomb = false;            // --shot: hold the bomb release
    std::optional<PadModel> pad_model; // --pad: show a pad's prompts, for shots
    std::string hold_name;             // --hold: the strip's held button
    float hold_share = 0.0f;
    bool has_auto_target = false; // --auto-target off|slight|hard
    AutoTargeting auto_target = AutoTargeting::Off;
    const char* damage = nullptr; // --damage engine=10,lwing=0,...
    float burn_s = -1.0f;         // --burn S: the engine on fire for S seconds already
    float wrecks_s = -1.0f;       // --wrecks AGE: a crash site in each look, AGE seconds old
    bool has_wreck_plane = false; // --wreck-plane ID: whose crash sites --wrecks lays
    PlaneId wreck_plane = PlaneId::P26A;
    bool has_nation = false;    // --nation us|de|uk|jp: skip the nation screen
    bool has_plane = false;     // --plane ID: the fighter, without the hangar
    bool show_hangar = false;   // --menu hangar: --shot the hangar
    bool show_front = false;    // --menu title|single|modes|slots: --shot those screens
    bool show_showcase = false; // --menu showcase (showcase-looks: its looks open): the Hangar
    bool showcase_looks = false;
    FrontPage front = FrontPage::Title;
    std::string slot_dialog; // --menu slots-pick|slots-name|slots-older|slots-newer|slots-delete
    // --menu mp-name, mp-lobby, scoreboard and the rest (core/mp_screens.hpp): a multiplayer
    // screen, from samples, for a shot (design/multiplayer.md)
    bool show_mp = false;
    MpScreen mp_screen = MpScreen::Menu;
    // --menu rules: a save slot's GAME RULES over the campaign plane screen, from a sample (#361's
    // mock-up; --nation de for a German pilot's)
    bool sp_rules = false;
    bool sp_rules_locked = false;   // ...of a slot that has flown
    bool mp_hangar = false;         // --menu mp-hangar: the Hangar as a multiplayer save shows it
    bool mp_hangar_base = false;    // --menu mp-hangar-base: opened at base, a sample clock
    bool mp_hangar_vault = false;   // --menu mp-hangar-vault: its points a co-op save's VAULT
    bool mp_hangar_refused = false; // --menu mp-hangar-refused: and a purchase just refused
    const char* game_dir = nullptr; // --game-dir DIR: the saves and settings there instead
    bool show_training_hangar = false; // --menu training-hangar (or training, upgrades)
    bool show_fitting = false; // --menu fitting, upgrades or shop: the fitting screen open (#262)
    bool fitting_fits = false; // --menu fits: and the cursor on the engine's next fit
    // --menu armour: ARMOUR's zones open (#315); armour-fits: PILOT's fits, on the next one.
    bool fitting_armour = false;
    bool fitting_armour_fits = false;
    bool has_fits = false;   // --fits LIST
    bool raptor = false;     // --raptor: the F-22A secret plane already unlocked
    bool xwing = false;      // --xwing: the XF-77 Starling easter egg already unlocked
    std::string fits;        // --fits LIST, read once the plane is known
    int points = -1;         // --points N: the hangar's points
    bool unlock_all = false; // --unlock-all
    PlaneId plane = PlaneId::P12E;
    Look look = Look::Plain; // --look plain|ace|tour: your plane's paint (#290)
    Nation nation = Nation::US;
    const char* sprite_sheet = nullptr;
    int sheet_step = kFullSizeStep; // --sprite-scale
    const char* model_views = nullptr;
    ViewsLayout views;                    // --views-scale, --views-half
    const char* bomb_sheet = nullptr;     // --bomb-sheet
    const char* crash_sheet = nullptr;    // --crash-sheet
    const char* sound_sheet = nullptr;    // --sound-sheet DIR
    const char* ref_sheet = nullptr;      // --ref-sheet DIR
    float ref_from = 0.0f;                // --ref-from S
    float ref_len = 0.0f;                 // --ref-len S (0: to the end)
    float ref_mark = 0.0f;                // --ref-mark HZ (0: none)
    int ref_cylinders = 0;                // --ref-cylinders N (0: no comb)
    bool has_ref_options = false;         // any of the four
    bool sound_board = false;             // --sound-board: start on the sound board
    const char* board_sound = nullptr;    // --board-sound NAME: the board's sound, picked
    const char* board_as = nullptr;       // --board-as ID[:STEP]: its engine as that plane
    const char* board_mode = nullptr;     // --board-mode arcade|simulation: heard as it (#407)
    float board_fly = -1.0f;              // --board-fly S: that far into its fly-by (#408)
    const char* layout_preview = nullptr; // --layout-preview
    const char* layout = nullptr;         // --layout: a layout file
    int preview_scale = 32;               // --preview-scale: u per pixel
    bool has_units = false;               // --units: for arrows and banners
    bool has_zoom = false;                // --zoom: the play area
    Zoom zoom = Zoom::Medium;
    Units units = Units::Nation;
    bool training = false;     // --training: straight to the range
    std::string range_choices; // --range name=value,...: over settings.txt's range
};

// Parses "A<sep>B" into two whole numbers. False on anything else.
bool parse_pair(const char* text, char sep, int& a, int& b) {
    char* end = nullptr;
    const long x = std::strtol(text, &end, 10);
    if (end == text || *end != sep) {
        return false;
    }
    const char* rest = end + 1;
    const long y = std::strtol(rest, &end, 10);
    if (end == rest || *end != '\0') {
        return false;
    }
    a = static_cast<int>(x);
    b = static_cast<int>(y);
    return true;
}

bool parse_number(const char* text, float& out) {
    char* end = nullptr;
    const double v = std::strtod(text, &end);
    if (end == text || *end != '\0' || !std::isfinite(v)) {
        return false;
    }
    out = static_cast<float>(v);
    return true;
}

// Every plane's command-line id (find_plane's), fighters and bombers in the roster's order; the
// secret planes' work too but aren't listed, as with --plane.
std::string plane_ids() {
    std::string out;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& t = plane_type(i);
        if (t.secret) {
            continue;
        }
        out += out.empty() ? "" : ", ";
        out += t.id;
    }
    return out;
}

// 0: carry on; 1: exit with success (--version); 2: bad arguments.
int parse_options(int argc, char** argv, Options& out) {
    for (int i = 1; i < argc; ++i) {
        const bool has_value = i + 1 < argc;
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("Wings of Freedom %s\n", WOF_BUILD);
            return 1;
        }
        if (std::strcmp(argv[i], "--seed") == 0 && has_value) {
            char* end = nullptr;
            out.seed = std::strtoull(argv[++i], &end, 0);
            out.has_seed = end != nullptr && *end == '\0';
            if (!out.has_seed) {
                std::fprintf(stderr, "--seed takes a number (decimal or 0x hex)\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--window") == 0 && has_value) {
            if (!parse_pair(argv[++i], 'x', out.window_w, out.window_h) || out.window_w < 1 ||
                out.window_h < 1) {
                std::fprintf(stderr, "--window takes a size as WxH\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--shot") == 0 && has_value) {
            out.shot = argv[++i];
        } else if (std::strcmp(argv[i], "--look") == 0 && has_value) {
            const std::string_view l = argv[++i];
            if (l == "plain") {
                out.look = Look::Plain;
            } else if (l == "ace") {
                out.look = Look::Ace;
            } else if (l == "tour") {
                out.look = Look::Tour;
            } else {
                std::fprintf(stderr, "--look takes plain, ace or tour\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--sprite-sheet") == 0 && has_value) {
            out.sprite_sheet = argv[++i];
        } else if (std::strcmp(argv[i], "--sprite-scale") == 0 && has_value) {
            float pct = 0.0f;
            if (!parse_number(argv[++i], pct) || pct < 25.0f || pct > 150.0f) {
                std::fprintf(stderr, "--sprite-scale takes a percentage, 25-150\n");
                return 2;
            }
            out.sheet_step = size_step(pct / 100.0f);
        } else if (std::strcmp(argv[i], "--model-views") == 0 && has_value) {
            out.model_views = argv[++i];
        } else if (std::strcmp(argv[i], "--views-scale") == 0 && has_value) {
            out.views.px_per_u = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
            if (out.views.px_per_u < 1 || out.views.px_per_u > 32) {
                std::fprintf(stderr, "--views-scale takes pixels per u, 1-32\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--views-half") == 0 && has_value) {
            out.views.half_u = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
            if (out.views.half_u < 10 || out.views.half_u > 200) {
                std::fprintf(stderr, "--views-half takes u, 10-200\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--bomb-sheet") == 0 && has_value) {
            out.bomb_sheet = argv[++i];
        } else if (std::strcmp(argv[i], "--crash-sheet") == 0 && has_value) {
            out.crash_sheet = argv[++i];
        } else if (std::strcmp(argv[i], "--sound-sheet") == 0 && has_value) {
            out.sound_sheet = argv[++i];
        } else if (std::strcmp(argv[i], "--ref-sheet") == 0 && has_value) {
            out.ref_sheet = argv[++i];
        } else if (std::strcmp(argv[i], "--ref-from") == 0 && has_value) {
            if (!parse_number(argv[++i], out.ref_from) || out.ref_from < 0.0f) {
                std::fprintf(stderr, "--ref-from takes seconds, 0 or more\n");
                return 2;
            }
            out.has_ref_options = true;
        } else if (std::strcmp(argv[i], "--ref-len") == 0 && has_value) {
            if (!parse_number(argv[++i], out.ref_len) || out.ref_len <= 0.0f) {
                std::fprintf(stderr, "--ref-len takes seconds, above 0\n");
                return 2;
            }
            out.has_ref_options = true;
        } else if (std::strcmp(argv[i], "--ref-mark") == 0 && has_value) {
            if (!parse_number(argv[++i], out.ref_mark) || out.ref_mark < 1.0f ||
                out.ref_mark > 20000.0f) {
                std::fprintf(stderr, "--ref-mark takes Hz, 1-20000\n");
                return 2;
            }
            out.has_ref_options = true;
        } else if (std::strcmp(argv[i], "--ref-cylinders") == 0 && has_value) {
            if (!parse_int(argv[++i], out.ref_cylinders) || out.ref_cylinders < 1 ||
                out.ref_cylinders > 24) {
                std::fprintf(stderr, "--ref-cylinders takes firing events a cycle, 1-24\n");
                return 2;
            }
            out.has_ref_options = true;
        } else if (std::strcmp(argv[i], "--sound-board") == 0) {
            out.sound_board = true;
        } else if (std::strcmp(argv[i], "--board-sound") == 0 && has_value) {
            out.board_sound = argv[++i];
        } else if (std::strcmp(argv[i], "--board-as") == 0 && has_value) {
            out.board_as = argv[++i];
        } else if (std::strcmp(argv[i], "--board-mode") == 0 && has_value) {
            out.board_mode = argv[++i];
            if (std::strcmp(out.board_mode, "arcade") != 0 &&
                std::strcmp(out.board_mode, "simulation") != 0) {
                std::fprintf(stderr, "--board-mode takes arcade or simulation\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--board-fly") == 0 && has_value) {
            char* end = nullptr;
            out.board_fly = std::strtof(argv[++i], &end);
            if (end == argv[i] || *end != '\0' ||
                !(out.board_fly >= 0.0f && out.board_fly <= kFlyBySeconds)) {
                std::fprintf(stderr, "--board-fly takes seconds into the fly-by, 0-6\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--layout-preview") == 0 && has_value) {
            out.layout_preview = argv[++i];
        } else if (std::strcmp(argv[i], "--layout") == 0 && has_value) {
            out.layout = argv[++i];
        } else if (std::strcmp(argv[i], "--preview-scale") == 0 && has_value) {
            out.preview_scale = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
            if (out.preview_scale < 4 || out.preview_scale > 256) {
                std::fprintf(stderr, "--preview-scale takes u per pixel, 4-256\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--host") == 0) {
            out.host = true;
            // An optional port: the next argument, if it's a number.
            if (has_value && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                const long p = std::strtol(argv[++i], nullptr, 10);
                if (p < 1 || p > 65535) {
                    std::fprintf(stderr, "--host takes a port, 1-65535\n");
                    return 2;
                }
                out.port = static_cast<std::uint16_t>(p);
            }
        } else if (std::strcmp(argv[i], "--coop") == 0 && has_value) {
            out.coop = argv[++i]; // (design/coop_saves.md)
        } else if (std::strcmp(argv[i], "--lobby") == 0) {
            out.lobby = true;
        } else if (std::strcmp(argv[i], "--ready") == 0) {
            out.ready = true;
        } else if (std::strcmp(argv[i], "--players") == 0 && has_value) {
            out.players = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
            if (out.players < 2 || out.players > kMaxSeats) {
                std::fprintf(stderr, "--players takes the game's seats, 2-8\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--join") == 0 && has_value) {
            out.join = argv[++i];
            if (!net::parse_address(out.join)) {
                std::fprintf(stderr, "--join takes an address: 192.168.0.20, or with :PORT\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--name") == 0 && has_value) {
            out.pilot_name = argv[++i];
            if (check_slot_name(out.pilot_name, {}) != NameProblem::None) {
                std::fprintf(stderr, "--name takes a pilot name: up to 24 letters, digits, "
                                     "spaces and - _ ' ( ) . !\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--password") == 0 && has_value) {
            out.password = argv[++i];
        } else if (std::strcmp(argv[i], "--ticks") == 0 && has_value) {
            out.ticks = std::strtol(argv[++i], nullptr, 10);
            if (out.ticks < 1) {
                std::fprintf(stderr, "--ticks takes a whole number above 0\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--heading") == 0 && has_value) {
            if (!parse_number(argv[++i], out.heading)) {
                std::fprintf(stderr, "--heading takes degrees (0 north, 90 east)\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--height") == 0 && has_value) {
            out.has_height = parse_number(argv[++i], out.height) && out.height >= 0.0f;
            if (!out.has_height) {
                std::fprintf(stderr, "--height takes a height in u, 0 or more\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--pitch") == 0 && has_value) {
            out.has_pitch = parse_number(argv[++i], out.pitch);
            if (!out.has_pitch) {
                std::fprintf(stderr, "--pitch takes degrees (nose up is positive)\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--throttle") == 0 && has_value) {
            out.has_throttle = parse_number(argv[++i], out.throttle_pct) &&
                               out.throttle_pct >= 0.0f && out.throttle_pct <= 100.0f;
            if (!out.has_throttle) {
                std::fprintf(stderr, "--throttle takes a percentage, 0-100\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--at") == 0 && has_value) {
            if (!parse_pair(argv[++i], ',', out.at_x, out.at_y)) {
                std::fprintf(stderr, "--at takes a ground position in u as X,Y\n");
                return 2;
            }
            out.has_at = true;
        } else if (std::strcmp(argv[i], "--overlay") == 0) {
            out.overlay = true;
        } else if (std::strcmp(argv[i], "--height-rule") == 0 && has_value) {
            if (!parse_height_rule(argv[++i], out.height_rule)) {
                std::fprintf(stderr, "--height-rule takes loose, tight or auto\n");
                return 2;
            }
            out.has_height_rule = true;
        } else if (std::strcmp(argv[i], "--training") == 0) {
            out.training = true;
        } else if (std::strcmp(argv[i], "--runway") == 0 && has_value) {
            ++i;
            out.runway_once = std::strcmp(argv[i], "once") == 0;
            // Once has no clock: shut past any shot's end.
            out.runway_s = out.runway_once ? 3600.0f : std::strtof(argv[i], nullptr);
        } else if (std::strcmp(argv[i], "--tips") == 0 && has_value) {
            ++i;
            if (std::strcmp(argv[i], "off") != 0 && std::strcmp(argv[i], "on") != 0) {
                std::fprintf(stderr, "--tips takes on or off\n");
                return 2;
            }
            out.tips_off = std::strcmp(argv[i], "off") == 0;
        } else if (std::strcmp(argv[i], "--targeting") == 0 && has_value) {
            ++i;
            if (std::strcmp(argv[i], "off") != 0 && std::strcmp(argv[i], "on") != 0) {
                std::fprintf(stderr, "--targeting takes on or off\n");
                return 2;
            }
            out.targeting_off = std::strcmp(argv[i], "off") == 0;
        } else if (std::strcmp(argv[i], "--stick-layout") == 0 && has_value) {
            ++i;
            if (std::strcmp(argv[i], "classic") != 0 && std::strcmp(argv[i], "twin") != 0) {
                std::fprintf(stderr, "--stick-layout takes classic or twin\n");
                return 2;
            }
            out.has_stick_layout = true;
            out.stick_layout =
                std::strcmp(argv[i], "twin") == 0 ? StickLayout::Twin : StickLayout::Classic;
        } else if (std::strcmp(argv[i], "--combined-fire") == 0 && has_value) {
            ++i;
            if (std::strcmp(argv[i], "on") != 0 && std::strcmp(argv[i], "off") != 0) {
                std::fprintf(stderr, "--combined-fire takes on or off\n");
                return 2;
            }
            out.combined_fire = std::strcmp(argv[i], "on") == 0;
        } else if (std::strcmp(argv[i], "--kill-feed") == 0 && has_value) {
            out.kill_feed = std::atoi(argv[++i]);
            if (out.kill_feed < 1 || out.kill_feed > kFeedSamples) {
                std::fprintf(stderr, "--kill-feed takes 1 to %d\n", kFeedSamples);
                return 2;
            }
        } else if (std::strcmp(argv[i], "--sos") == 0) {
            out.sos = true;
        } else if (std::strcmp(argv[i], "--range") == 0 && has_value) {
            out.range_choices = argv[++i];
        } else if (std::strcmp(argv[i], "--game-dir") == 0 && has_value) {
            out.game_dir = argv[++i];
        } else if (std::strcmp(argv[i], "--menu") == 0 && has_value) {
            const std::string page = argv[++i];
            // The training setup opens over the hangar.
            out.show_training_hangar =
                page == "training-hangar" || page == "training" || page == "upgrades";
            out.fitting_fits = page == "fits";
            // The Hangar on a multiplayer save (#338); -base: opened at base, its clock showing.
            out.mp_hangar_base = page == "mp-hangar-base";
            // (Banks Shared, design/coop_saves.md; -refused: INSUFFICIENT FUNDS showing)
            out.mp_hangar_refused = page == "mp-hangar-refused";
            out.mp_hangar_vault = page == "mp-hangar-vault" || out.mp_hangar_refused;
            out.mp_hangar = page == "mp-hangar" || out.mp_hangar_base || out.mp_hangar_vault;
            out.fitting_armour_fits = page == "armour-fits";
            out.fitting_armour = page == "armour" || out.fitting_armour_fits;
            out.sp_rules_locked = page == "rules-locked";
            out.sp_rules = page == "rules" || out.sp_rules_locked;
            out.show_hangar = page == "hangar" || page == "fitting" || out.fitting_fits ||
                              out.fitting_armour || out.show_training_hangar || out.mp_hangar ||
                              out.sp_rules;
            // The fitting screen: over the hangar, Training Options or the base (#262).
            out.show_fitting = page == "fitting" || out.fitting_fits || out.fitting_armour ||
                               page == "upgrades" || page == "shop";
            // The save slots, with a sample list (design/saves.md); slots-<dialog> opens one.
            const bool slots = page == "slots" || page.starts_with("slots-");
            out.show_showcase = page == "showcase" || page == "showcase-looks";
            out.showcase_looks = page == "showcase-looks";
            out.show_front = page == "title" || page == "single" || page == "modes" || slots ||
                             out.show_showcase;
            out.front = page == "modes"    ? FrontPage::Modes
                        : page == "single" ? FrontPage::Single
                        : slots            ? FrontPage::Slots
                                           : FrontPage::Title;
            out.slot_dialog = slots && page != "slots" ? page.substr(6) : "";
            MpScreen mp = MpScreen::Menu;
            out.show_mp = parse_mp_screen(page, mp);
            out.mp_screen = mp;
            out.show_front = out.show_front || (out.show_mp && !over_battle(mp));
            if (!out.slot_dialog.empty() && out.slot_dialog != "name" &&
                out.slot_dialog != "older" && out.slot_dialog != "newer" &&
                out.slot_dialog != "delete" && out.slot_dialog != "pick") {
                std::fprintf(stderr,
                             "--menu slots-WHAT takes pick, name, older, newer or delete\n");
                return 2;
            }
            out.menu = page == "pause"        ? MenuPage::Pause
                       : page == "options"    ? MenuPage::Options
                       : page == "controls"   ? MenuPage::Controls
                       : page == "controller" ? MenuPage::Controller
                       : page == "display"    ? MenuPage::Display
                       : page == "audio"      ? MenuPage::Audio
                       : page == "gameplay"   ? MenuPage::Gameplay
                       : page == "training"   ? MenuPage::Training
                       : page == "upgrades"   ? MenuPage::Training
                       : page == "base"       ? MenuPage::Base
                       : page == "shop"       ? MenuPage::Base
                       : page == "end"        ? MenuPage::End
                                              : MenuPage::Closed;
            if (out.menu == MenuPage::Closed && !out.show_hangar && !out.show_front &&
                !out.show_mp) {
                std::fprintf(stderr,
                             "--menu takes title, slots, single, modes, showcase, showcase-looks, "
                             "pause, options, display, audio, gameplay, controls, controller, "
                             "hangar, fitting, fits, training-hangar, training, upgrades, base, "
                             "shop, end, mp-name, mp, mp-host, mp-join, mp-password, "
                             "mp-refused, mp-lobby, scoreboard, spectate, mp-base, mp-base-sos, "
                             "mp-summary, mp-joining, mp-hangar, mp-hangar-base, "
                             "mp-hangar-vault, mp-hangar-refused, mp-give-save, "
                             "mp-ip-list, mp-ip-add, mp-ip-pilots, mp-coop-saves, players, "
                             "rules, rules-locked, mp-rules, mp-rules-locked, "
                             "mp-rules-mid, mp-rules-end, mp-rules-guest, mp-lobby-bots, "
                             "mp-lobby-ruled, mp-bot-fill, mp-bot-panel, mp-bot-edit, "
                             "scoreboard-bots, players-bots, mp-leave, mp-leave-host, "
                             "scoreboard-vault, scoreboard-left, mp-server-add, "
                             "mp-server-edit or mp-server-remove\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--fits") == 0 && has_value) {
            out.fits = argv[++i];
            out.has_fits = true;
            Outfit check;
            if (out.fits != "all" && !parse_outfit(out.fits, PlaneId::P26A, check)) {
                std::fprintf(stderr, "--fits takes all, or part=step,...: engine=2,guns=1 (parts "
                                     "engine guns fuel armour bombs flaps ammo sight suppression "
                                     "gunner)\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--points") == 0 && has_value) {
            if (!parse_int(argv[++i], out.points) || out.points < 0) {
                std::fprintf(stderr, "--points takes a number\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--unlock-all") == 0) {
            out.unlock_all = true;
        } else if (std::strcmp(argv[i], "--raptor") == 0) {
            out.raptor = true;
        } else if (std::strcmp(argv[i], "--xwing") == 0) {
            out.xwing = true;
        } else if (std::strcmp(argv[i], "--no-targets") == 0) {
            out.targets = false;
        } else if (std::strcmp(argv[i], "--targets") == 0) {
            out.targets = true;
        } else if (std::strcmp(argv[i], "--intro") == 0 && has_value) {
            if (!parse_number(argv[++i], out.intro_s) || out.intro_s < 0.0f ||
                out.intro_s > 60.0f) {
                std::fprintf(stderr, "--intro takes seconds into the intro, 0-60\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--wave") == 0 && has_value) {
            float n = 0.0f;
            if (!parse_number(argv[++i], n) || n < 1.0f || n > 99.0f) {
                std::fprintf(stderr, "--wave takes a wave number, 1-99\n");
                return 2;
            }
            out.wave = static_cast<int>(n);
        } else if (std::strcmp(argv[i], "--seats") == 0 && has_value) {
            float n = 0.0f;
            if (!parse_number(argv[++i], n) || n < 2.0f || n > static_cast<float>(kMaxSeats)) {
                std::fprintf(stderr, "--seats takes a number of seats, 2-8\n");
                return 2;
            }
            out.seats = static_cast<int>(n);
        } else if (std::strcmp(argv[i], "--seat") == 0 && has_value) {
            float n = 0.0f;
            if (!parse_number(argv[++i], n) || n < 0.0f || n >= static_cast<float>(kMaxSeats)) {
                std::fprintf(stderr, "--seat takes a seat, 0-7\n");
                return 2;
            }
            out.seat = static_cast<int>(n);
        } else if (std::strcmp(argv[i], "--bots") == 0) {
            out.bots = true;
        } else if (std::strcmp(argv[i], "--bot") == 0 && has_value) {
            const std::string_view v = argv[++i];
            out.bots = true;
            if (v == "hunter") {
                out.bot.behaviour = BotBehaviour::Hunter;
            } else if (v == "wingman") {
                out.bot.behaviour = BotBehaviour::Wingman;
            } else if (v == "wingman-hunter") {
                out.bot.behaviour = BotBehaviour::WingmanThenHunter;
            } else {
                std::fprintf(stderr, "--bot takes hunter, wingman or wingman-hunter\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--bot-skill") == 0 && has_value) {
            const std::string_view v = argv[++i];
            out.bots = true;
            if (v == "rookie") {
                out.bot.skill = BotSkill::Rookie;
            } else if (v == "seasoned") {
                out.bot.skill = BotSkill::Seasoned;
            } else if (v == "veteran") {
                out.bot.skill = BotSkill::Veteran;
            } else if (v == "ace") {
                out.bot.skill = BotSkill::Ace;
            } else {
                std::fprintf(stderr, "--bot-skill takes rookie, seasoned, veteran or ace\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--hold") == 0 && has_value) {
            const std::string value = argv[++i];
            const std::size_t eq = value.find('=');
            if (eq == std::string::npos) {
                std::fprintf(stderr, "--hold takes NAME=SHARE\n");
                return 2;
            }
            out.hold_name = value.substr(0, eq);
            out.hold_share = std::strtof(value.c_str() + eq + 1, nullptr);
        } else if (std::strcmp(argv[i], "--pad") == 0 && has_value) {
            const std::string pad = argv[++i];
            out.pad_model = pad == "ps"          ? PadModel::DualSense
                            : pad == "steam"     ? PadModel::SteamController
                            : pad == "steam2015" ? PadModel::SteamController2015
                            : pad == "deck"      ? PadModel::SteamDeck
                                                 : PadModel::Xbox;
        } else if (std::strcmp(argv[i], "--fire") == 0) {
            out.hold_fire = true;
        } else if (std::strcmp(argv[i], "--bomb") == 0) {
            out.hold_bomb = true;
        } else if (std::strcmp(argv[i], "--damage") == 0 && has_value) {
            out.damage = argv[++i];
        } else if (std::strcmp(argv[i], "--burn") == 0 && has_value) {
            out.burn_s = std::strtof(argv[++i], nullptr);
        } else if (std::strcmp(argv[i], "--wrecks") == 0 && has_value) {
            if (!parse_number(argv[++i], out.wrecks_s) || out.wrecks_s < 0.0f) {
                std::fprintf(stderr, "--wrecks takes their age in seconds, 0 or more\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--wreck-plane") == 0 && has_value) {
            // Any plane, bombers too, by the ids --plane reads.
            out.has_wreck_plane = find_plane(argv[++i], out.wreck_plane);
            if (!out.has_wreck_plane) {
                std::fprintf(stderr, "--wreck-plane takes a plane: %s\n", plane_ids().c_str());
                return 2;
            }
        } else if (std::strcmp(argv[i], "--nation") == 0 && has_value) {
            const std::string n = argv[++i];
            out.has_nation = n == "us" || n == "de" || n == "uk" || n == "jp";
            out.nation = n == "de"   ? Nation::Germany
                         : n == "uk" ? Nation::UK
                         : n == "jp" ? Nation::Japan
                                     : Nation::US;
            if (!out.has_nation) {
                std::fprintf(stderr, "--nation takes us, de, uk or jp\n");
                return 2;
            }
            if (!playable(out.nation)) {
                std::fprintf(stderr, "--nation %s: its planes aren't built yet\n", n.c_str());
                return 2;
            }
        } else if (std::strcmp(argv[i], "--plane") == 0 && has_value) {
            const char* id = argv[++i];
            out.has_plane = find_plane(id, out.plane);
            if (!out.has_plane) {
                std::fprintf(stderr, "--plane takes p12e, p26a, p36a, p40b, p40e, f4f4, p38f, "
                                     "ar65, he51b, bf109b, bf109e3, bf110c, bf109f4, fw190a3, "
                                     "ju87d, bf109g6, fw190a8, fw190f8, fw190d9, fury1, "
                                     "gauntlet2, gladiator1, hurricane1, "
                                     "spitfire1, beaufighter1, hurricane2c, spitfire5b, "
                                     "typhoon1b, spitfire9, mosquito6, tempest5, "
                                     "p47d, f6f3, p51b, f4u1d, p51d, a2n, ki10, a5m4, "
                                     "ki27b, a6m2, ki43, ki44, ki45, ki61, a6m5, ki84 or n1k2\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--auto-target") == 0 && has_value) {
            out.has_auto_target = parse_auto_targeting(argv[++i], out.auto_target);
            if (!out.has_auto_target) {
                std::fprintf(stderr, "--auto-target takes off, slight or hard\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--zoom") == 0 && has_value) {
            out.has_zoom = parse_zoom(argv[++i], out.zoom);
            if (!out.has_zoom) {
                std::fprintf(stderr, "--zoom takes close, medium or far\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--units") == 0 && has_value) {
            const std::string v = argv[++i];
            out.has_units = v == "nation" || v == "imperial" || v == "metric";
            out.units = v == "imperial" ? Units::Imperial
                        : v == "metric" ? Units::Metric
                                        : Units::Nation;
            if (!out.has_units) {
                std::fprintf(stderr, "--units takes nation, imperial or metric\n");
                return 2;
            }
        } else {
            std::fprintf(stderr,
                         "usage: WingsOfFreedom [--seed N] [--window WxH] [--shot FILE.png] "
                         "[--ticks N] [--heading DEG] [--height U] [--pitch DEG] [--throttle PCT] "
                         "[--at X,Y] [--overlay] [--height-rule loose|tight|auto] "
                         "[--targets] [--wave N] [--host [PORT] [--players N] [--lobby] [--coop "
                         "NAME] | --join "
                         "ADDRESS[:PORT]] [--ready] [--name NAME] "
                         "[--password P] [--menu pause|options|audio|controls|controller|gameplay] "
                         "[--fire] [--bomb] "
                         "[--wrecks AGE] [--wreck-plane ID] "
                         "[--nation us|de|uk|jp] [--plane ID] [--fits LIST] [--points N] "
                         "[--unlock-all] [--raptor] [--xwing] "
                         "[--units nation|imperial|metric] [--zoom close|medium|far] "
                         "[--auto-target off|slight|hard] "
                         "[--sprite-sheet FILE.png] "
                         "[--sprite-scale PCT] "
                         "[--model-views FILE.png] [--views-scale N] [--views-half U] "
                         "[--bomb-sheet FILE.png] [--crash-sheet FILE.png] "
                         "[--layout-preview FILE.png --layout PATH] [--preview-scale U] "
                         "[--sound-board [--board-sound NAME [--board-as ID[:STEP] "
                         "[--board-mode arcade|simulation]]] [--board-fly S]] "
                         "[--kill-feed N] "
                         "[--sound-sheet DIR] "
                         "[--ref-sheet DIR [--ref-from S] [--ref-len S] [--ref-mark HZ] "
                         "[--ref-cylinders N]] "
                         "[--game-dir DIR] "
                         "[--version]\n");
            return 2;
        }
    }
    if (out.has_ref_options && out.ref_sheet == nullptr) {
        std::fprintf(stderr, "--ref-from, --ref-len, --ref-mark and --ref-cylinders go with "
                             "--ref-sheet DIR\n");
        return 2;
    }
    // The board's sound and plane (#407) only open the sound board: never quietly ignored.
    if ((out.board_sound != nullptr || out.board_as != nullptr) && !out.sound_board) {
        std::fprintf(stderr, "--board-sound and --board-as go with --sound-board\n");
        return 2;
    }
    if (out.board_as != nullptr && out.board_sound == nullptr) {
        std::fprintf(stderr, "--board-as goes with --board-sound NAME\n");
        return 2;
    }
    if (out.board_mode != nullptr && out.board_as == nullptr) {
        std::fprintf(stderr, "--board-mode goes with --board-as ID[:STEP]\n");
        return 2;
    }
    if (out.board_fly >= 0.0f && (out.board_sound == nullptr || out.shot == nullptr)) {
        std::fprintf(stderr, "--board-fly goes with --board-sound NAME and --shot\n");
        return 2;
    }
    if (out.show_mp && out.shot == nullptr) {
        // The multiplayer screens are mock-ups from samples, only for a shot (#338).
        std::fprintf(stderr, "--menu %s needs --shot\n", mp_screen_name(out.mp_screen));
        return 2;
    }
    // A game of seats on one PC is for a shot until multiplayer is wired in (#338).
    if (out.seats > 0 && (out.shot == nullptr || out.training)) {
        std::fprintf(stderr, "--seats needs --shot (and no --training)\n");
        return 2;
    }
    // Multiplayer's base and end screens come with its wiring: singleplayer's don't fit a seat.
    if (out.seats > 0 && (out.menu == MenuPage::Base || out.menu == MenuPage::End)) {
        std::fprintf(stderr, "--seats can't show --menu base, shop or end\n");
        return 2;
    }
    if (out.seat > 0 && out.seat >= out.seats) {
        std::fprintf(stderr, "--seat needs --seats with more seats than that\n");
        return 2;
    }
    // A network game is flown (with --shot, hidden, for a test: it ends at --ticks of the host's
    // battle).
    if ((out.host || out.join != nullptr) &&
        (out.host == (out.join != nullptr) || out.training || out.seats > 0 || out.show_mp ||
         out.show_front || out.show_hangar || out.menu != MenuPage::Closed)) {
        std::fprintf(stderr, "--host and --join are one or the other, and never with "
                             "--training, --seats or --menu\n");
        return 2;
    }
    if (((out.lobby || !out.coop.empty()) && !out.host) ||
        (out.ready && !out.host && out.join == nullptr)) {
        std::fprintf(stderr,
                     "--lobby and --coop go with --host, and --ready with --host or --join\n");
        return 2;
    }
    return 0;
}

// Normal runs get a fresh random seed; the simulation itself never reads the clock.
std::uint64_t random_seed() {
    return splitmix64(SDL_GetPerformanceCounter() ^ (SDL_GetTicksNS() << 17u));
}

// The window's view: its scale and size, and its render targets. The play area (the world, above
// the dashboard) has its own at its zoom's scale; the dashboard, menus and text are drawn on the
// view's, see-through over the play area and laid on top. Recreated whenever the window's pixel
// size or the zoom changes a fit.
struct Screen {
    int out_w = 0;
    int out_h = 0;
    ViewFit fit{};
    SDL_Texture* target = nullptr;
    ViewFit world{}; // the play area's
    // The same with no dashboard under it: the mission intro lets the ground run down into the
    // dashboard's strip until the panel comes up (#233). The play target is this big.
    ViewFit full{};
    SDL_Texture* play = nullptr;
    // The zoomed-out ground is drawn here at full size first (4 times the view, for a quarter size
    // from 30,000 ft), then shrunk smoothly into the view, by halves below half size.
    SDL_Texture* ground = nullptr;
    SDL_Texture* ground_half = nullptr;
    int ground_w = 0;
    int ground_h = 0;
};

// `shot_scale`: the scale a screenshot is composed at, standing in for the window's (0: none).
bool refresh_screen(SDL_Renderer* r, Screen& s, Zoom zoom, int shot_scale) {
    int w = 0;
    int h = 0;
    SDL_GetRenderOutputSize(r, &w, &h);
    s.out_w = w;
    s.out_h = h;
    const ViewFit fit = fit_view(w, h);
    const int scale = shot_scale > 0 ? shot_scale : fit.scale;
    const ViewFit world =
        fit_world({scale, fit.w, fit.h}, shot_scale > 0 ? fit.w * shot_scale : w, kPanelH, zoom);
    const ViewFit full =
        fit_world({scale, fit.w, fit.h}, shot_scale > 0 ? fit.w * shot_scale : w, 0, zoom);
    if (s.target != nullptr && fit.w == s.fit.w && fit.h == s.fit.h && world == s.world &&
        full == s.full) {
        s.fit = fit;
        return true;
    }
    if (s.target != nullptr) {
        SDL_DestroyTexture(s.target);
    }
    s.fit = fit;
    s.world = world;
    s.full = full;
    s.target =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, fit.w, fit.h);
    if (s.target == nullptr) {
        SDL_Log("view target %dx%d failed: %s", fit.w, fit.h, SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(s.target, SDL_SCALEMODE_NEAREST);
    // What's drawn on it over a clear target comes out premultiplied.
    SDL_SetTextureBlendMode(s.target, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    if (s.play != nullptr) {
        SDL_DestroyTexture(s.play);
    }
    s.play =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, full.w, full.h);
    if (s.play == nullptr) {
        SDL_Log("play area target %dx%d failed: %s", full.w, full.h, SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(s.play, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(s.play, SDL_BLENDMODE_NONE);
    if (s.ground != nullptr) {
        SDL_DestroyTexture(s.ground);
    }
    if (s.ground_half != nullptr) {
        SDL_DestroyTexture(s.ground_half);
    }
    // Wide enough for the view at a quarter size, or from 65,000 ft at a tenth of it with every
    // other pixel (five times), with a margin so smoothing never reaches past what was drawn.
    const auto biggest = static_cast<int>(SDL_GetNumberProperty(
        SDL_GetRendererProperties(r), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 8192));
    // (From the play area above the dashboard: the opening's strip is drawn at the start height,
    // where the ground is nearly full size, so it needs no more.)
    s.ground_w = std::min(world.w * 5 + 12, biggest > 0 ? biggest : 8192);
    s.ground_h = std::min(world.h * 5 + 12, biggest > 0 ? biggest : 8192);
    s.ground = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, s.ground_w,
                                 s.ground_h);
    s.ground_half = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                      s.ground_w / 2, s.ground_h / 2);
    if (s.ground == nullptr || s.ground_half == nullptr) {
        SDL_Log("ground target %dx%d failed: %s", s.ground_w, s.ground_h, SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(s.ground, SDL_SCALEMODE_LINEAR);
    SDL_SetTextureScaleMode(s.ground_half, SDL_SCALEMODE_LINEAR);
    return true;
}

// The highest any plane goes: the ground goes on shrinking up to here.
float highest_ceiling(const Rules& rules) {
    float top = rules.flight.ceiling_u;
    for (const PlaneRules& p : rules.planes) {
        top = std::max(top, p.flight.ceiling_u);
    }
    return top;
}

// Tiles made ahead a frame while nearing 30,000 ft (draw_ground). A tile takes 2 to 10 ms, so one a
// frame keeps the frame short, and is plenty: the 230 or so tiles of the near ground take about 4 s
// at 60 frames a second, a good deal less than the 180 u of height they are made over take to dive.
constexpr int kWarmTilesPerFrame = 1;

// One level of the ground (the near one, or the far one from every other pixel) for a view, at
// `alpha` (255: opaque). At full size it's drawn straight in, pixel for pixel. Zoomed out (up
// high), it's drawn at full size into the ground target, then shrunk smoothly into the view. Below
// half size it's halved first (each pixel of the half the average of four), so it doesn't shimmer.
// `seen` is the ground's depth scale.
void draw_ground_level(SDL_Renderer* r, const Screen& s, game::GroundView& ground, const ViewXf& xf,
                       float seen, int view_w, int view_h, Uint8 alpha) {
    // The size one of its pixels is drawn, and the focus in its pixels.
    const auto step = static_cast<float>(ground.step());
    const float k = seen * step;
    const ScreenPt focus{xf.focus.x / step, xf.focus.y / step};
    if (ground.step() == 1 && k >= 0.999f && alpha == 255) {
        const PixelPt origin{static_cast<int>(std::lround(xf.focus.x - xf.cx)),
                             static_cast<int>(std::lround(xf.focus.y - xf.cy))};
        ground.draw(origin, view_w, view_h);
        return;
    }
    // Even sizes, so the halving averages exactly 2x2.
    const auto span = [k](int view, int limit) {
        const int n = static_cast<int>(std::ceil(static_cast<float>(view) / k)) + 8;
        return std::min(limit, n + n % 2);
    };
    const int w = span(view_w, s.ground_w);
    const int h = span(view_h, s.ground_h);
    // From the view's top-left: the focus needn't be drawn in the middle (core/camera.hpp).
    const PixelPt origin{static_cast<int>(std::floor(focus.x - xf.cx / k)) - 4,
                         static_cast<int>(std::floor(focus.y - xf.cy / k)) - 4};
    SDL_SetRenderTarget(r, s.ground);
    ground.draw(origin, w, h);
    SDL_Texture* source = s.ground;
    SDL_FRect src{0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)};
    if (k < 0.5f) {
        const SDL_FRect half{0.0f, 0.0f, static_cast<float>(w) * 0.5f,
                             static_cast<float>(h) * 0.5f};
        SDL_SetRenderTarget(r, s.ground_half);
        SDL_RenderTexture(r, s.ground, &src, &half);
        source = s.ground_half;
        src = half;
    }
    SDL_SetRenderTarget(r, s.play);
    const SDL_FRect dst{(static_cast<float>(origin.x) - focus.x) * k + xf.cx,
                        (static_cast<float>(origin.y) - focus.y) * k + xf.cy,
                        static_cast<float>(w) * k, static_cast<float>(h) * k};
    SDL_SetTextureAlphaMod(source, alpha);
    SDL_RenderTexture(r, source, &src, &dst);
    SDL_SetTextureAlphaMod(source, 255);
}

// The ground for a view. Up to 30,000 ft (`look.zoom_height_u`) it's the near ground, from every
// pixel; far above, the far ground, from every other pixel, which keeps the tiles to make about as
// many. The two are filtered differently, so at once they showed as a sudden blur as you passed
// 30,000 ft: instead they cross-fade over the 6,000 ft either side of it (core/view_xf.hpp,
// ground_blend), the far one drawn over the near at a rising opacity (#341).
void draw_ground(SDL_Renderer* r, const Screen& s, game::GroundView& near_ground,
                 game::GroundView& far_ground, const ViewXf& xf, int view_w, int view_h) {
    // Nearing the switch either way, the ground on the other side of it is made ahead, a little
    // each frame, so the change doesn't stall (#341): the far one for the climb, the near one for
    // the dive back.
    switch (ground_to_warm(xf.eye_z, xf.ceiling, xf.top)) {
    case GroundWarm::Far: {
        const WarmRect w = warm_rect(xf, view_w, view_h, far_ground.step());
        far_ground.warm({w.x, w.y}, w.w, w.h, kWarmTilesPerFrame);
        break;
    }
    case GroundWarm::Near: {
        const WarmRect w = warm_rect(xf, view_w, view_h, near_ground.step());
        near_ground.warm({w.x, w.y}, w.w, w.h, kWarmTilesPerFrame);
        break;
    }
    case GroundWarm::None:
        break;
    }
    const float seen = xf.scale_at(0.0f);
    // The far level's opacity: a level that wouldn't show (nothing of it, or all of it over the
    // other) isn't drawn, or its tiles made.
    const auto far_alpha =
        static_cast<Uint8>(std::lround(ground_blend(xf.eye_z, xf.ceiling, xf.top) * 255.0f));
    if (far_alpha < 255) {
        draw_ground_level(r, s, near_ground, xf, seen, view_w, view_h, 255);
    }
    if (far_alpha > 0) {
        draw_ground_level(r, s, far_ground, xf, seen, view_w, view_h, far_alpha);
    }
}

// Saves the current render target as a PNG.
bool save_png(SDL_Renderer* r, const char* path) {
    SDL_Surface* shot = SDL_RenderReadPixels(r, nullptr);
    if (shot == nullptr) {
        SDL_Log("reading pixels failed: %s", SDL_GetError());
        return false;
    }
    const bool ok = SDL_SavePNG(shot, path);
    if (!ok) {
        SDL_Log("saving %s failed: %s", path, SDL_GetError());
    } else {
        SDL_Log("saved %s (%dx%d)", path, shot->w, shot->h);
    }
    SDL_DestroySurface(shot);
    return ok;
}

// --bomb-sheet: saves the mock-up picture of the bomb look (core/bomb_sheet.hpp) as a PNG. 0 on
// success, as the process's exit code.
int save_bomb_sheet(const char* out_path) {
    const Canvas sheet = bomb_sheet();
    std::vector<Colour> pixels = sheet.pixels();
    SDL_Surface* s = SDL_CreateSurfaceFrom(sheet.width(), sheet.height(), SDL_PIXELFORMAT_ARGB8888,
                                           pixels.data(), sheet.width() * 4);
    if (s == nullptr) {
        SDL_Log("bomb sheet surface failed: %s", SDL_GetError());
        return 1;
    }
    const bool ok = SDL_SavePNG(s, out_path);
    if (ok) {
        SDL_Log("saved %s (%dx%d)", out_path, sheet.width(), sheet.height());
    } else {
        SDL_Log("saving %s failed: %s", out_path, SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok ? 0 : 1;
}

// --crash-sheet: saves the mock-up picture of the crash sites (core/crash_sheet.hpp) as a PNG. 0
// on success, as the process's exit code.
int save_crash_sheet(const char* out_path) {
    const Canvas sheet = crash_sheet();
    std::vector<Colour> pixels = sheet.pixels();
    SDL_Surface* s = SDL_CreateSurfaceFrom(sheet.width(), sheet.height(), SDL_PIXELFORMAT_ARGB8888,
                                           pixels.data(), sheet.width() * 4);
    if (s == nullptr) {
        SDL_Log("crash sheet surface failed: %s", SDL_GetError());
        return 1;
    }
    const bool ok = SDL_SavePNG(s, out_path);
    if (ok) {
        SDL_Log("saved %s (%dx%d)", out_path, sheet.width(), sheet.height());
    } else {
        SDL_Log("saving %s failed: %s", out_path, SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok ? 0 : 1;
}

// --sound-sheet: renders every recipe beside the game (assets/sound/, custom/sound/ taking a
// name's place) into `dir`: NAME.wav, NAME.png (its waveform and spectrum) and numbers.txt, a line
// for each (core/sound_sheet.hpp), then the engine model's renders (game/engine_sheet.hpp, #419),
// the gun model's (game/gun_sheet.hpp, #408), the hits' (game/hit_sheet.hpp) and the bombs'
// (game/blast_sheet.hpp, #409). Plays nothing. A recipe, engine spec or gun spec with mistakes is
// listed by line and left out. 0 if every recipe and spec was good, the guns', the hits' and the
// bombs' guards held and every file saved, as the process's exit code.
int save_sound_sheet(const char* dir) {
    const char* base = SDL_GetBasePath();
    game::SoundLibrary library(base != nullptr ? base : "");
    library.load();
    if (!SDL_CreateDirectory(dir)) {
        std::fprintf(stderr, "can't make %s: %s\n", dir, SDL_GetError());
        return 1;
    }
    std::string folder = dir;
    if (!folder.ends_with('/') && !folder.ends_with('\\')) {
        folder += '/';
    }
    int result = 0;
    std::string numbers;
    for (const game::SoundEntry& e : library.sounds()) {
        if (!e.ok()) {
            for (const RecipeError& err : e.parse.errors) {
                std::fprintf(stderr, "%s:%d: %s\n", e.path.c_str(), err.line, err.message.c_str());
            }
            numbers += e.name + "  MISTAKES, not rendered (" + e.path + ")\n";
            result = 1;
            continue;
        }
        const SoundNumbers n = sound_numbers(e.samples);
        numbers +=
            numbers_line(e.name, n, e.parse.recipe.loop) + (e.custom ? "  (custom)" : "") + "\n";
        // A loop (an engine) gets the engine measures (#419), its firing line looked for near
        // its pulse.
        if (e.parse.recipe.loop) {
            numbers += measures_lines(engine_measures(e.samples, n.pulse_hz, 0));
        }
        const std::vector<std::uint8_t> wav = wav_bytes(e.samples);
        const std::string wav_path = folder + e.name + ".wav";
        if (!SDL_SaveFile(wav_path.c_str(), wav.data(), wav.size())) {
            SDL_Log("saving %s failed: %s", wav_path.c_str(), SDL_GetError());
            result = 1;
        }
        std::string title = e.name;
        std::transform(title.begin(), title.end(), title.begin(), [](char c) {
            return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
        });
        title += e.parse.recipe.loop ? "  (LOOP, ITS PREVIEW)" : "  (ONE-SHOT)";
        const Canvas picture = sound_picture(title, e.samples, n);
        std::vector<Colour> pixels = picture.pixels();
        SDL_Surface* s =
            SDL_CreateSurfaceFrom(picture.width(), picture.height(), SDL_PIXELFORMAT_ARGB8888,
                                  pixels.data(), picture.width() * 4);
        const std::string png_path = folder + e.name + ".png";
        if (s == nullptr || !SDL_SavePNG(s, png_path.c_str())) {
            SDL_Log("saving %s failed: %s", png_path.c_str(), SDL_GetError());
            result = 1;
        }
        SDL_DestroySurface(s);
    }
    // The engine model's renders (#419, step 2): the Merlins' specs at idle, cruise, full, N1's
    // run-up and a chop.
    if (game::save_engine_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The pops of the engines on their recipes (#419, decided 57), beside the Merlin's.
    if (game::save_recipe_pops(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The gun model's renders (#408): the 29 guns, every fighter's fits, and others' flown past.
    if (game::save_gun_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The hit model's (#408 build plan D): every calibre on every surface, and hits in flight.
    if (game::save_hit_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The bombs' (#409 step 1): every size near and far, and bombs in flight.
    if (game::save_blast_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The crashes' (#409 step 2): each look of four planes, yours, and collisions.
    if (game::save_crash_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The flak's (#409 step 3): each nation's heavy bursts and light guns, and a barrage.
    if (game::save_flak_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The hurt engines' (#410): rough, dying by cause, gliding, going down, and the jet's.
    if (game::save_fault_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // The balance of the engines and the guns (#455): its measures, its limits, before and after.
    if (game::save_balance_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // What's outside your plane (#463): each kind of it in both Sound Modes, and hits on others.
    if (game::save_outside_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    // Your wounds' (#410 step 5): the shock, the ringing and what stays.
    if (game::save_wound_models(base != nullptr ? base : "", folder, numbers) != 0) {
        result = 1;
    }
    const std::string numbers_path = folder + "numbers.txt";
    if (!SDL_SaveFile(numbers_path.c_str(), numbers.data(), numbers.size())) {
        SDL_Log("saving %s failed: %s", numbers_path.c_str(), SDL_GetError());
        result = 1;
    }
    SDL_Log("sound sheet: %zu recipes into %s", library.sounds().size(), folder.c_str());
    return result;
}

// --layout-preview: reads the layout file, lists its mistakes (refusing it if it has any), and
// saves its annotated map (core/layout.hpp) as a PNG. 0 on success, as the process's exit code.
int save_layout_preview(const char* out_path, const char* layout_path, int u_per_px) {
    if (layout_path == nullptr) {
        std::fprintf(stderr, "--layout-preview needs --layout PATH, the layout file to draw\n");
        return 2;
    }
    std::size_t size = 0;
    void* data = SDL_LoadFile(layout_path, &size);
    if (data == nullptr) {
        std::fprintf(stderr, "can't read %s: %s\n", layout_path, SDL_GetError());
        return 1;
    }
    const LayoutParse parsed = parse_layout(std::string_view(static_cast<const char*>(data), size));
    SDL_free(data);
    for (const LayoutError& e : parsed.errors) {
        std::fprintf(stderr, "%s:%d: %s\n", layout_path, e.line, e.message.c_str());
    }
    if (!parsed.ok()) {
        return 1;
    }
    Canvas map = layout_preview(parsed.layout, u_per_px);
    std::vector<Colour> pixels = map.pixels();
    SDL_Surface* s = SDL_CreateSurfaceFrom(map.width(), map.height(), SDL_PIXELFORMAT_ARGB8888,
                                           pixels.data(), map.width() * 4);
    if (s == nullptr) {
        SDL_Log("layout preview surface failed: %s", SDL_GetError());
        return 1;
    }
    const bool ok = SDL_SavePNG(s, out_path);
    if (ok) {
        SDL_Log("saved %s (%dx%d, %d u a pixel)", out_path, map.width(), map.height(), u_per_px);
    } else {
        SDL_Log("saving %s failed: %s", out_path, SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok ? 0 : 1;
}

// The live-tuning file: every Tuning value, next to the executable.
struct TuningFile {
    std::string path;
    SDL_Time modified = 0;
    Uint64 last_check = 0;
};

// Reads the tuning file over the defaults (so the file is the whole truth).
void load_tuning(Tuning& tuning, const TuningFile& tf) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(tf.path.c_str(), &size);
    if (data == nullptr) {
        SDL_Log("can't read the tuning file: %s", SDL_GetError());
        return;
    }
    const std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    Tuning t;
    std::string errors;
    const bool ok = from_tuning(text, t, errors);
    tuning = t;
    if (ok) {
        SDL_Log("tuning file loaded");
    } else {
        SDL_Log("tuning file loaded with problems:\n%s", errors.c_str());
    }
}

// Loads the tuning file if it's there, or writes the defaults to it if not.
void open_tuning(Tuning& tuning, TuningFile& tf) {
    SDL_PathInfo info;
    bool have_file = SDL_GetPathInfo(tf.path.c_str(), &info);
    if (have_file) {
        // A file of an older format holds old numbers that would quietly win over the new defaults:
        // keep it as tuning-format<N>.txt (N its format) and start from the new defaults.
        std::size_t size = 0;
        void* data = SDL_LoadFile(tf.path.c_str(), &size);
        const int format =
            data != nullptr ? tuning_format(std::string_view(static_cast<const char*>(data), size))
                            : kTuningFormat;
        SDL_free(data);
        if (format < kTuningFormat) {
            const std::string old =
                tf.path.substr(0, tf.path.size() - 4) + "-format" + std::to_string(format) + ".txt";
            SDL_RemovePath(old.c_str());
            if (SDL_RenamePath(tf.path.c_str(), old.c_str())) {
                SDL_Log("tuning.txt was from an older version: kept as %s, defaults written",
                        old.c_str());
                have_file = false;
            } else {
                SDL_Log("can't set the old tuning file aside: %s", SDL_GetError());
            }
        }
    }
    if (have_file) {
        tf.modified = info.modify_time;
        load_tuning(tuning, tf);
    } else {
        const std::string text = to_tuning(tuning);
        if (SDL_SaveFile(tf.path.c_str(), text.data(), text.size())) {
            SDL_Log("wrote the defaults to %s", tf.path.c_str());
            if (SDL_GetPathInfo(tf.path.c_str(), &info)) {
                tf.modified = info.modify_time;
            }
        } else {
            SDL_Log("can't write %s: %s", tf.path.c_str(), SDL_GetError());
        }
    }
    tf.last_check = SDL_GetTicksNS();
}

// Reloads the tuning file when it has changed on disk. True if it was reloaded.
bool watch_tuning(Tuning& tuning, TuningFile& tf) {
    const Uint64 now = SDL_GetTicksNS();
    if (now - tf.last_check < kTuningCheckNs) {
        return false;
    }
    tf.last_check = now;
    SDL_PathInfo info;
    if (SDL_GetPathInfo(tf.path.c_str(), &info) && info.modify_time != tf.modified) {
        tf.modified = info.modify_time;
        load_tuning(tuning, tf);
        return true;
    }
    return false;
}

// settings.txt in the game directory: the options menu's choices, read at start.
void load_settings(Settings& s, const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return; // none yet: the defaults
    }
    std::string errors;
    if (!from_settings(std::string_view(static_cast<const char*>(data), size), s, errors)) {
        SDL_Log("settings file has problems:\n%s", errors.c_str());
    }
    SDL_free(data);
}

// --fits on a plane: `all` puts every part on its last step (armour zone by zone, a later kit
// taking the place of an earlier one, #315).
[[nodiscard]] Outfit cli_outfit(const std::string& text, PlaneId plane) {
    Outfit out;
    if (text == "all") {
        for (int p = 0; p < kFitParts; ++p) {
            const auto part = static_cast<FitPart>(p);
            if (is_zone(part)) {
                fit_armour(plane, out, part, ladder_steps(plane, part) - 1);
            } else {
                out.set(part, ladder_steps(plane, part) - 1);
            }
        }
        return clamp_outfit(plane, out);
    }
    (void)parse_outfit(text, plane, out); // checked as the command line was read
    return out;
}

// Every fit of an outfit owned, as a shot or --unlock-all has them.
void own_outfit(PlaneProgress& p, const Outfit& o) {
    for (int part = 0; part < kFitParts; ++part) {
        const int s = o.step[static_cast<std::size_t>(part)];
        if (s > 0) {
            p.fits[static_cast<std::size_t>(part)] |= static_cast<std::uint16_t>(1u << s);
        }
    }
}

// The sample slot list `--menu slots` shows (design/saves.md's own example), as if this were
// v0.2.0: a slot from this version, an older one and a newer one. Shots read no slots.
constexpr const char* kSampleVersion = "0.2.0";
std::vector<SlotInfo> sample_slots() {
    const auto row = [](const char* name, const char* version, const char* saved,
                        std::array<int, kRosterNations.size()> points) {
        SlotInfo s;
        s.name = name;
        s.version = version;
        s.saved = saved;
        s.points = points;
        return s;
    };
    return {row("My campaign", "0.2.0", "2026-12-05 14:32", {4500, 1200, 0, 800}),
            row("Hardcore UK", "0.1.0", "2026-11-30 21:10", {0, 0, 9000, 0}),
            row("Test", "0.2.1", "2026-12-07 10:02", {300, 0, 0, 0})};
}

void save_settings(const Settings& s, const std::string& path) {
    const std::string text = to_settings(s);
    if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
        SDL_Log("can't save %s: %s", path.c_str(), SDL_GetError());
    }
}

// What a key does in a menu.
std::optional<MenuInput> menu_input_of(SDL_Scancode key) {
    switch (key) {
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_W:
        return MenuInput::Up;
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_S:
        return MenuInput::Down;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_A:
        return MenuInput::Left;
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_D:
        return MenuInput::Right;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
        return MenuInput::Select;
    case SDL_SCANCODE_ESCAPE:
        return MenuInput::Back;
    case SDL_SCANCODE_DELETE:
        return MenuInput::Clear;
    default:
        return std::nullopt;
    }
}

// Key presses the game makes itself (#320): your pad's menu keys and a held direction's repeats.
// They go through the same handlers as real keys.
constexpr SDL_KeyboardID kGameKeys = 0x574F4600u; // "WOF"

// The key a pad's menu press stands for; none for the tabs, which act directly.
[[nodiscard]] SDL_Scancode key_of(NavKey k) noexcept {
    switch (k) {
    case NavKey::Up:
        return SDL_SCANCODE_UP;
    case NavKey::Down:
        return SDL_SCANCODE_DOWN;
    case NavKey::Left:
        return SDL_SCANCODE_LEFT;
    case NavKey::Right:
        return SDL_SCANCODE_RIGHT;
    case NavKey::Select:
        return SDL_SCANCODE_RETURN;
    case NavKey::Back:
        return SDL_SCANCODE_ESCAPE;
    case NavKey::Clear:
        return SDL_SCANCODE_DELETE;
    default:
        return SDL_SCANCODE_UNKNOWN;
    }
}

// The keys Steam's desktop layouts type for a pad (core/pad_echo.hpp).
[[nodiscard]] std::optional<EchoKey> echo_key(SDL_Scancode key) noexcept {
    switch (key) {
    case SDL_SCANCODE_UP:
        return EchoKey::Up;
    case SDL_SCANCODE_DOWN:
        return EchoKey::Down;
    case SDL_SCANCODE_LEFT:
        return EchoKey::Left;
    case SDL_SCANCODE_RIGHT:
        return EchoKey::Right;
    case SDL_SCANCODE_RETURN:
        return EchoKey::Enter;
    case SDL_SCANCODE_ESCAPE:
        return EchoKey::Escape;
    case SDL_SCANCODE_SPACE:
        return EchoKey::Space;
    case SDL_SCANCODE_TAB:
        return EchoKey::Tab;
    case SDL_SCANCODE_LCTRL:
        return EchoKey::LeftCtrl;
    case SDL_SCANCODE_LALT:
        return EchoKey::LeftAlt;
    case SDL_SCANCODE_LSHIFT:
        return EchoKey::LeftShift;
    case SDL_SCANCODE_PAGEUP:
        return EchoKey::PageUp;
    case SDL_SCANCODE_PAGEDOWN:
        return EchoKey::PageDown;
    default:
        return std::nullopt;
    }
}
[[nodiscard]] std::optional<EchoKey> echo_click(std::uint8_t button) noexcept {
    return button == SDL_BUTTON_LEFT    ? std::optional(EchoKey::LeftClick)
           : button == SDL_BUTTON_RIGHT ? std::optional(EchoKey::RightClick)
                                        : std::nullopt;
}

// The text boxes' keys (#456): Ctrl with A, C, X or V, by the keyboard's layout. AltGr counts as
// Ctrl and Alt on some systems, and types characters: not these.
enum class EditKey : std::uint8_t { None, SelectAll, Copy, Cut, Paste };
[[nodiscard]] EditKey edit_key(const SDL_KeyboardEvent& k) noexcept {
    if ((k.mod & SDL_KMOD_CTRL) == 0 || (k.mod & (SDL_KMOD_ALT | SDL_KMOD_MODE)) != 0) {
        return EditKey::None;
    }
    switch (k.key) {
    case SDLK_A:
        return EditKey::SelectAll;
    case SDLK_C:
        return EditKey::Copy;
    case SDLK_X:
        return EditKey::Cut;
    case SDLK_V:
        return EditKey::Paste;
    default:
        return EditKey::None;
    }
}

// The keys that would move a cursor: in a text box they only drop its highlight. (Not every key:
// a letter's press comes before the text it types, which replaces the highlighted text.)
[[nodiscard]] bool cursor_key(SDL_Scancode key) noexcept {
    switch (key) {
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_HOME:
    case SDL_SCANCODE_END:
    case SDL_SCANCODE_PAGEUP:
    case SDL_SCANCODE_PAGEDOWN:
    case SDL_SCANCODE_TAB:
        return true;
    default:
        return false;
    }
}

// The clipboard's text ("" when it has none), and putting some there: whether it went.
[[nodiscard]] std::string clipboard_text() {
    char* const held = SDL_GetClipboardText();
    std::string text = held != nullptr ? held : "";
    SDL_free(held);
    return text;
}
[[nodiscard]] bool to_clipboard(const std::string& text) {
    if (text.empty()) {
        return false; // an empty box, or a password: the clipboard keeps what it has
    }
    if (!SDL_SetClipboardText(text.c_str())) {
        SDL_Log("clipboard: %s", SDL_GetError());
        return false;
    }
    return true;
}

[[nodiscard]] SDL_Event game_key(SDL_Scancode key) noexcept {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.timestamp = SDL_GetTicksNS();
    e.key.which = kGameKeys;
    e.key.scancode = key;
    e.key.key = SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false);
    e.key.down = true;
    e.key.repeat = false;
    return e;
}

// The direction keys a menu repeats while held: the arrows always, W/A/S/D where they move (not
// while a slot's name is typed).
[[nodiscard]] bool repeats_held(SDL_Scancode key, bool typing) noexcept {
    switch (key) {
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RIGHT:
        return true;
    case SDL_SCANCODE_W:
    case SDL_SCANCODE_A:
    case SDL_SCANCODE_S:
    case SDL_SCANCODE_D:
        return !typing;
    default:
        return false;
    }
}

// The part a number pad key damages (a developer tool in training): the pad laid out like the
// plane, nose up.
[[nodiscard]] std::optional<Part> pad_part(SDL_Scancode key) noexcept {
    switch (key) {
    case SDL_SCANCODE_KP_8:
        return Part::Engine;
    case SDL_SCANCODE_KP_4:
        return Part::LeftWing;
    case SDL_SCANCODE_KP_6:
        return Part::RightWing;
    case SDL_SCANCODE_KP_5:
        return Part::Fuselage;
    case SDL_SCANCODE_KP_2:
        return Part::Tail;
    case SDL_SCANCODE_KP_0:
        return Part::Cockpit;
    default:
        return std::nullopt;
    }
}

// The shorter way round from angle a to angle b, in degrees.
float angle_between(float a, float b) {
    float d = b - a;
    if (d > 180.0f) {
        d -= 360.0f;
    } else if (d < -180.0f) {
        d += 360.0f;
    }
    return d;
}

// A body partway between two ticks, for smooth drawing.
Body between(const Body& a, const Body& b, float t) {
    Body out = b;
    out.x = a.x + (b.x - a.x) * t;
    out.y = a.y + (b.y - a.y) * t;
    out.z = a.z + (b.z - a.z) * t;
    out.heading_deg = wrap_heading(a.heading_deg + angle_between(a.heading_deg, b.heading_deg) * t);
    // The short way round: a falling plane rolls and tumbles past upside down.
    out.pitch_deg = a.pitch_deg + angle_between(a.pitch_deg, b.pitch_deg) * t;
    out.bank_deg = a.bank_deg + angle_between(a.bank_deg, b.bank_deg) * t;
    // A falling plane's drawn nose; on the tick the fall begins, from the nose it flew with.
    const float nose = a.damage.going_down ? a.damage.nose_deg : a.pitch_deg;
    out.damage.nose_deg = nose + angle_between(nose, b.damage.nose_deg) * t;
    return out;
}

std::string format(const char* fmt, ...) SDL_PRINTF_VARARG_FUNC(1);
std::string format(const char* fmt, ...) {
    char buf[160];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    return buf;
}

// What the banner says after such a key: the part and what's left of it.
[[nodiscard]] std::string part_report(const Body& b, Part part, const Rules& rules) {
    if (b.unhurt) {
        return "DEV: TRAINING DAMAGE IS OFF";
    }
    const DamageParams& d = plane_of(rules, b).damage;
    if (part == Part::Cockpit) {
        return format("DEV: PILOT WOUNDS %d OF %d", b.damage.wounds, d.pilot_wounds);
    }
    const char* name = part == Part::Engine      ? "ENGINE"
                       : part == Part::LeftWing  ? "LEFT WING"
                       : part == Part::RightWing ? "RIGHT WING"
                       : part == Part::Fuselage  ? "FUSELAGE"
                                                 : "TAIL";
    return format("DEV: %s %d%%", name,
                  static_cast<int>(std::lround(part_health(b, part, d) * 100.0f)));
}

// The widest of `lines` in view pixels, a pad button's token counted at its picture's width.
[[nodiscard]] float widest_line(const std::vector<std::string>& lines) {
    float widest = 0.0f;
    for (const std::string& l : lines) {
        widest = std::max(widest, game::ui::width_of(l));
    }
    return widest;
}

// Lines of text on a dark backing (`backing` its alpha), the block's top-left at (x, y). Drawn as
// the menus' text is (game::ui::text): in capitals (#381), and a pad button's token as the button's
// picture, not a raw byte the debug font can't draw (#403: the runway pop-up's HOLD <button>: SOS).
void draw_text_block(SDL_Renderer* r, float x, float y, const std::vector<std::string>& lines,
                     SDL_Color colour, Uint8 backing = 160) {
    // On whole pixels, so the backing and its text (which ui::text floors) snap together: the
    // runway pop-up's y is a quarter of the view's height.
    x = std::floor(x);
    y = std::floor(y);
    const SDL_FRect back{x, y, widest_line(lines) + 4.0f,
                         static_cast<float>(lines.size()) * 10.0f + 2.0f};
    SDL_SetRenderDrawColor(r, 0, 0, 0, backing);
    SDL_RenderFillRect(r, &back);
    float line_y = y + 2.0f;
    for (const std::string& l : lines) {
        game::ui::text(r, x + 2.0f, line_y, l, colour);
        line_y += 10.0f;
    }
}

// The same, centred across a view `view_w` pixels wide.
void draw_text_centred(SDL_Renderer* r, int view_w, float y, const std::vector<std::string>& lines,
                       SDL_Color colour, Uint8 backing = 160) {
    const float w = widest_line(lines) + 4.0f;
    draw_text_block(r, std::floor((static_cast<float>(view_w) - w) * 0.5f), y, lines, colour,
                    backing);
}

[[nodiscard]] SDL_FPoint on_view(const ViewXf& xf, float x, float y, float z) {
    const ScreenPt p = xf.at(x, y, z);
    return {p.x, p.y};
}

// A small mark sized for full size, `w` x `h` px, at a depth scale (never under 1 px).
[[nodiscard]] SDL_FRect scaled_mark(SDL_FPoint at, float w, float h, float k) {
    const float sw = std::max(1.0f, std::round(w * k));
    const float sh = std::max(1.0f, std::round(h * k));
    return {std::round(at.x - sw * 0.5f), std::round(at.y - sh * 0.5f), sw, sh};
}

SDL_Color sdl_colour(Colour c) {
    return {static_cast<Uint8>((c >> 16u) & 0xffu), static_cast<Uint8>((c >> 8u) & 0xffu),
            static_cast<Uint8>(c & 0xffu), static_cast<Uint8>((c >> 24u) & 0xffu)};
}

// Arrows at the view's edge toward the planes off screen (core/edge_arrows.hpp): each enemy's own,
// and one per direction for friends, side by side, with a "!" by its height for each friend close
// to the view (design/flight.md, Enemies; design/multiplayer.md, Edge arrows). `plane` is the one
// the view follows, `drawn` every plane as drawn this frame, by body, and `side` whose it is
// (arrow_sides); `view_h` is the world's rows, above the dashboard; `locked` the body the targeting
// gauge holds, whose arrow is white; `dt_s` the time since the last frame.
void draw_edge_arrows(SDL_Renderer* r, EdgeArrows& edge, const ViewXf& xf, const Body& plane,
                      const std::vector<Body>& drawn, const std::vector<int>& side, int view_w,
                      int view_h, int locked, float dt_s) {
    constexpr float kMargin = 12.0f;
    std::vector<OffScreen> seen;
    for (std::size_t i = 0; i < drawn.size() && i < side.size(); ++i) {
        const Body& b = drawn[i];
        if (!in_the_fight(b) || side[i] == kNoArrow) {
            continue; // yours, or shot down: no arrow while it falls
        }
        const SDL_FPoint at = on_view(xf, b.x, b.y, b.z);
        const EdgeArrow a = edge_arrow(at.x, at.y, view_w, view_h, kMargin);
        // A bomber partly in view needs no arrow over it: allow for its size.
        const bool bomber = plane_type(b.type).role == Role::Bomber;
        const float reach = bomber ? 30.0f * xf.scale_at(b.z) : 0.0f;
        if (a.on_screen || (at.x > -reach && at.x < static_cast<float>(view_w) + reach &&
                            at.y > -reach && at.y < static_cast<float>(view_h) + reach)) {
            continue;
        }
        seen.push_back({i, side[i], a, std::hypot(b.x - plane.x, b.y - plane.y), bomber,
                        static_cast<int>(i) == locked, screens_out(at.x, at.y, view_w, view_h),
                        b.z - plane.z});
    }
    const auto triangle = [r](SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, SDL_FColor colour) {
        const std::array<SDL_Vertex, 3> v{
            {{a, colour, {0.0f, 0.0f}}, {b, colour, {0.0f, 0.0f}}, {c, colour, {0.0f, 0.0f}}}};
        SDL_RenderGeometry(r, nullptr, v.data(), 3, nullptr, 0);
    };
    for (const PlacedArrow& a : edge.place(seen, view_w, view_h, kMargin, dt_s)) {
        const SDL_Color c = sdl_colour(a.colour);
        if (a.mark != EdgeMark::Arrow) {
            const auto fill = [&](SDL_Color with, int more) {
                SDL_SetRenderDrawColor(r, with.r, with.g, with.b, with.a);
                for (const MarkRect& m : mark_rects(a.mark)) {
                    const SDL_FRect box{std::round(a.x) + static_cast<float>(m.x - more),
                                        std::round(a.y) + static_cast<float>(m.y - more),
                                        static_cast<float>(m.w + 2 * more),
                                        static_cast<float>(m.h + 2 * more)};
                    SDL_RenderFillRect(r, &box);
                }
            };
            fill(sdl_colour(kMarkEdge), 1);
            fill(c, 0);
            continue;
        }
        const auto outline = arrow_outline(a.angle_rad, a.size);
        const auto at = [&](std::size_t i) {
            return SDL_FPoint{a.x + outline[i][0], a.y + outline[i][1]};
        };
        const SDL_FColor colour{static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f,
                                static_cast<float>(c.b) / 255.0f, 1.0f};
        triangle(at(0), at(1), at(2), colour);
        triangle(at(0), at(2), at(3), colour);
    }
}

// How far out from plane `b`'s middle the targeting aid's marks go: the bracket's corners, and
// the ends of the height chevrons' travel.
float bracket_half(const ViewXf& xf, const Body& b) {
    return std::max(8.0f, 18.0f * plane_type(b.type).size * xf.scale_at(b.z));
}

// Corner brackets round the targeting gauge's enemy: amber while auto-targeting holds it.
void draw_target_bracket(SDL_Renderer* r, const ViewXf& xf, const Body& b, bool holding) {
    const SDL_FPoint at = on_view(xf, b.x, b.y, b.z);
    const float half = bracket_half(xf, b);
    const float arm = std::max(3.0f, half * 0.4f);
    const SDL_Color c = sdl_colour(holding ? kTargetingGold : kTargetingWhite);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float sy : {-1.0f, 1.0f}) {
            const float x = std::round(at.x + sx * half);
            const float y = std::round(at.y + sy * half);
            SDL_RenderLine(r, x, y, x - sx * arm, y);
            SDL_RenderLine(r, x, y, x, y - sy * arm);
        }
    }
}

// The targeting aid's height chevrons on plane `b` (#394, core/height_aid.hpp): a `>` and a `<`
// either side, their tips just outside the bracket's sides, as far up them as `mark` says (where
// you are against it); level, a flat bar on each side at the middle. Whole pixels, the same size
// at any depth: 3 x 5 chevrons, 5 x 3 bars.
void draw_height_aid(SDL_Renderer* r, const ViewXf& xf, const Body& b, const ChevronPlace& mark,
                     SDL_Color c) {
    const SDL_FPoint at = on_view(xf, b.x, b.y, b.z);
    const float half = bracket_half(xf, b);
    // Rounded as the bracket's corners are, so the ends of the travel meet them exactly.
    const float cy = std::round(at.y - mark.share * half); // up the view is up its sides
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    for (const float sx : {-1.0f, 1.0f}) {
        // A pixel clear of the bracket's side.
        const float tip = std::round(at.x + sx * half) + sx * 2.0f;
        if (mark.level) {
            // 5 x 3, centred on the middle row as the chevrons are, its inner end at the tip, to
            // show up better (owner, 2026-12-20, #415: "3px, centered, slightly wider"; was 4 x 1).
            const SDL_FRect bar{sx < 0.0f ? tip - 4.0f : tip, cy - 1.0f, 5.0f, 3.0f};
            SDL_RenderFillRect(r, &bar);
            continue;
        }
        for (int i = -2; i <= 2; ++i) {
            SDL_RenderPoint(r, tip + sx * static_cast<float>(std::abs(i)),
                            cy + static_cast<float>(i));
        }
    }
}

// F1: each enemy's style and what it's doing, above its plane.
void draw_pilot_labels(SDL_Renderer* r, const ViewXf& xf, const World& world,
                       const std::vector<Body>& drawn) {
    for (const Pilot& p : world.pilots) {
        const auto i = static_cast<std::size_t>(p.body);
        if (i >= drawn.size() || drawn[i].outcome != Outcome::Flying) {
            continue;
        }
        const Body& b = drawn[i];
        const SDL_FPoint at = on_view(xf, b.x, b.y, b.z);
        // (A bot flying on off its seat is a bot, the host's alone, #375.)
        const char* who = p.bot                    ? "bot"
                          : p.duty == Duty::Bomb   ? "bomber"
                          : p.duty == Duty::Escort ? "escort"
                          : p.duty == Duty::Cover  ? "your escort"
                          : p.duty == Duty::Attack ? "attack plane"
                                                   : style_name(p.style);
        const std::string text = format("%s: %s", who, phase_name(p.doing));
        draw_text_block(r, std::round(at.x - static_cast<float>(text.size()) * kGlyph * 0.5f),
                        std::round(at.y - 34.0f), {text},
                        p.bot ? SDL_Color{160, 220, 255, 255} : SDL_Color{255, 190, 160, 255});
    }
    // The bots in seats too (#375): their pilots are kept in their seats, the host's alone.
    for (std::size_t s = 0; s < world.seats.size() && s < drawn.size(); ++s) {
        const Pilot& p = world.seats[s].brain;
        if (!world.seats[s].bot || !p.bot || drawn[s].outcome != Outcome::Flying) {
            continue;
        }
        const SDL_FPoint at = on_view(xf, drawn[s].x, drawn[s].y, drawn[s].z);
        const std::string text = format("bot: %s", phase_name(p.doing));
        draw_text_block(r, std::round(at.x - static_cast<float>(text.size()) * kGlyph * 0.5f),
                        std::round(at.y - 34.0f), {text}, SDL_Color{160, 220, 255, 255});
    }
}

// Multiplayer: a small name tag over each teammate's plane, in the teammates' green
// (design/multiplayer.md, Teammates). `names` by seat.
void draw_name_tags(SDL_Renderer* r, const ViewXf& xf, const World& world,
                    const std::vector<Body>& drawn, std::size_t you,
                    const std::vector<std::string>& names) {
    for (std::size_t s = 0; s < world.seats.size() && s < drawn.size(); ++s) {
        const Body& b = drawn[s];
        if (s == you || world.seats[s].state != SeatState::Flying || !in_the_fight(b)) {
            continue;
        }
        const std::string& name = s < names.size() ? names[s] : std::string();
        if (name.empty()) {
            continue;
        }
        const SDL_FPoint at = on_view(xf, b.x, b.y, b.z);
        const float lift = std::max(14.0f, 22.0f * plane_type(b.type).size * xf.scale_at(b.z));
        const float w = game::ui::width_of(name);
        const SDL_FRect back{std::round(at.x - w * 0.5f) - 2.0f, std::round(at.y - lift) - 2.0f,
                             w + 4.0f, 11.0f};
        game::ui::fill(r, back, SDL_Color{0, 0, 0, 130});
        game::ui::text(r, back.x + 2.0f, back.y + 2.0f, name, sdl_colour(kTeammateArrow));
    }
}

// A practice ground target: a white and red bullseye, glowing yellow just after a hit.
void draw_bullseye(SDL_Renderer* r, const ViewXf& xf, const Target& t, float radius) {
    const SDL_FColor white{0.94f, 0.93f, 0.88f, 1.0f};
    const SDL_FColor red{0.78f, 0.16f, 0.12f, 1.0f};
    game::fill_ground_disc(r, xf, t.x, t.y, 0.0f, radius, white);
    game::fill_ground_disc(r, xf, t.x, t.y, 0.0f, radius * 0.7f, red);
    game::fill_ground_disc(r, xf, t.x, t.y, 0.0f, radius * 0.42f, white);
    game::fill_ground_disc(r, xf, t.x, t.y, 0.0f, radius * 0.16f, red);
    if (t.since_hit_s < 0.15f) {
        game::fill_ground_disc(r, xf, t.x, t.y, 0.0f, radius * 1.15f,
                               SDL_FColor{1.0f, 0.9f, 0.3f, 0.7f});
    }
}

// The overlay's line on the run's opening (#233), blank once it's over: its phase, how far in,
// and how long the fly-in takes at this zoom.
std::string intro_line(const Intro& intro, const IntroParams& p) {
    if (intro_live(intro)) {
        return {};
    }
    constexpr std::array<const char*, 5> kPhases = {"waiting", "flying in", "gliding", "sliding in",
                                                    "swinging"};
    return format("intro %s  %.2f s  fly-in %.2f s",
                  kPhases[static_cast<std::size_t>(intro_phase(intro, p))],
                  static_cast<double>(intro.t_s), static_cast<double>(intro.fly_in_s));
}

// The overlay's flak line: how many guns, and the nearest one still working.
std::string flak_line(const World& world, const Body& plane) {
    int alive = 0;
    const FlakGun* nearest = nullptr;
    float best = 0.0f;
    for (const FlakGun& g : world.flak.guns) {
        if (!g.alive) {
            continue;
        }
        ++alive;
        const float d = std::hypot(g.x - plane.x, g.y - plane.y);
        if (nearest == nullptr || d < best) {
            nearest = &g;
            best = d;
        }
    }
    if (nearest == nullptr) {
        return "flak none";
    }
    return format("flak %d guns  nearest %.0f,%.0f (%.0f u)", alive,
                  static_cast<double>(nearest->x), static_cast<double>(nearest->y),
                  static_cast<double>(best));
}

// Feet across the ground in a u, at the scale the speeds are in (design/planes.md).
float ground_feet(const Rules& rules) {
    return 1.4667f / std::max(0.01f, rules.scale.u_per_mph);
}

// The training feedback box: gunnery, bombing, kills and the hits you've taken.
std::vector<std::string> range_report(const RangeStats& s, const Rules& rules, UnitSystem units,
                                      bool bombs) {
    const int accuracy = s.fired > 0 ? 100 * s.hits / s.fired : 0;
    std::vector<std::string> lines = {
        format("ROUNDS %d  HITS %d  %d%%", s.fired, s.hits, accuracy)};
    if (bombs) {
        const float feet = ground_feet(rules); // across the ground
        const auto distance = [&](float u) {
            return units == UnitSystem::Metric
                       ? format("%.0f M", static_cast<double>(u * feet * 0.3048f))
                       : format("%.0f FT", static_cast<double>(u * feet));
        };
        lines.push_back(s.last_miss_u < 0.0f ? std::string("BOMB MISS -")
                                             : "BOMB MISS " + distance(s.last_miss_u) + "  BEST " +
                                                   distance(s.best_miss_u));
    }
    std::string downed = format("DOWNED %d", s.downed);
    if (s.last_group_s >= 0.0f) {
        downed += format("  LAST LOT %.0f S", static_cast<double>(s.last_group_s));
    }
    lines.push_back(downed);
    lines.push_back(format("HITS TAKEN %d", s.taken));
    return lines;
}

// The flak guns on the ground: sandbagged emplacements with their barrels toward you, flashing as
// they fire; wrecks where they were destroyed.
void draw_flak(SDL_Renderer* r, const ViewXf& xf, const World& world, const Body& plane,
               float gun_radius) {
    const float k = xf.scale_at(0.0f);
    int out_w = 0;
    int out_h = 0;
    SDL_GetCurrentRenderOutputSize(r, &out_w, &out_h);
    for (const FlakGun& g : world.flak.guns) {
        const SDL_FPoint at = on_view(xf, g.x, g.y, 0.0f);
        if (at.x < -40.0f || at.y < -40.0f || at.x > static_cast<float>(out_w) + 40.0f ||
            at.y > static_cast<float>(out_h) + 40.0f) {
            continue;
        }
        const bool heavy = g.kind == FlakKind::Heavy;
        const float radius = heavy ? gun_radius * 1.4f : gun_radius;
        if (!g.alive) {
            game::fill_ground_disc(r, xf, g.x, g.y, 0.0f, radius,
                                   SDL_FColor{0.12f, 0.10f, 0.08f, 0.85f});
            game::fill_ground_disc(r, xf, g.x + 2.0f, g.y - 1.0f, 0.0f, radius * 0.35f,
                                   SDL_FColor{0.35f, 0.33f, 0.30f, 0.9f});
            continue;
        }
        game::fill_ground_disc(r, xf, g.x, g.y, 0.0f, radius,
                               SDL_FColor{0.60f, 0.50f, 0.32f, 1.0f}); // sandbags
        game::fill_ground_disc(r, xf, g.x, g.y, 0.0f, radius * 0.65f,
                               SDL_FColor{0.24f, 0.19f, 0.13f, 1.0f});
        // The gun and its barrel, trained on you.
        const SDL_FPoint to = on_view(xf, plane.x, plane.y, plane.z);
        const float dx = to.x - at.x;
        const float dy = to.y - at.y;
        const float len = std::max(1.0f, std::hypot(dx, dy));
        const float barrel = std::max(2.0f, (heavy ? 13.0f : 8.0f) * k);
        const SDL_FPoint tip{at.x + dx / len * barrel, at.y + dy / len * barrel};
        const SDL_FRect mount{std::round(at.x - 2.0f), std::round(at.y - 2.0f), 4.0f, 3.0f};
        SDL_SetRenderDrawColor(r, 40, 46, 40, 255);
        SDL_RenderFillRect(r, &mount);
        SDL_RenderLine(r, at.x, at.y - 1.0f, tip.x, tip.y);
        if (heavy) {
            SDL_RenderLine(r, at.x + 1.0f, at.y - 1.0f, tip.x + 1.0f, tip.y);
        }
        if (g.since_fired_s < 0.06f) {
            const SDL_FRect flash{std::round(tip.x - 2.0f), std::round(tip.y - 2.0f), 4.0f, 4.0f};
            SDL_SetRenderDrawColor(r, 255, 220, 110, 255);
            SDL_RenderFillRect(r, &flash);
        }
    }
}

// The holes in a plane's wings, as damaged as they are.
// The fire on a plane: flames on a burning engine, the scorch of one that's out. The flames
// change 12 times a second.
BurnLook burn_on(const Body& b, std::int64_t tick) {
    BurnLook look;
    for (std::size_t e = 0; e < look.engine.size(); ++e) {
        if (b.damage.burning[e]) {
            look.engine[e].stage = burn_stage(b.damage.burn_s[e]);
        } else if (b.damage.charred_s[e] > 0.0f) {
            look.engine[e].scorch = burn_stage(b.damage.charred_s[e]);
        }
    }
    look.frame = static_cast<std::uint8_t>((tick / 5) % kFlameFrames);
    return look;
}

WingWear wear_on(const Body& b, const Rules& rules) {
    const DamageParams& d = plane_of(rules, b).damage;
    return {wear_level(part_health(b, Part::LeftWing, d)),
            wear_level(part_health(b, Part::RightWing, d))};
}

// The bomb sight: a 1 px white ring lying on the ground round where a bomb would land, shrinking
// with the ground as you climb.
void draw_bomb_sight(SDL_Renderer* r, SDL_FPoint at, float ground_scale) {
    constexpr float kRadiusU = 6.0f;
    constexpr int kLeastHalfW = 5; // still an ellipse from the ceiling
    const RingSize size = ground_ring_size(kRadiusU, ground_scale, kLeastHalfW);
    const float cx = std::round(at.x);
    const float cy = std::round(at.y);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    for (const auto& [x, y] : ellipse_outline(size.half_w, size.half_h)) {
        SDL_RenderPoint(r, cx + static_cast<float>(x), cy + static_cast<float>(y));
    }
}

// The nation of the plane that dropped a bomb (the body it names), the US's if it names none.
Nation bomber_nation(const World& world, int owner) {
    if (owner < 0 || static_cast<std::size_t>(owner) >= world.bodies.size()) {
        return Nation::US;
    }
    return plane_type(world.bodies[static_cast<std::size_t>(owner)].type).nation;
}

// Everything above the ground, in order: craters and crash sites, ground targets, shadows, dust and
// blasts, bombs, tracers, then the drones and planes from the lowest (the farthest) up. Everything
// is sized by its depth (core/view_xf.hpp). `plane` is yours (body `you`) and `drawn` every plane
// by body, as drawn this frame; the bombs, tracers and drones are drawn `alpha` of the way from the
// last tick to this one, as they are.
void draw_scene(SDL_Renderer* r, const ViewXf& xf, const World& world, const Body& plane,
                const std::vector<Body>& drawn, std::size_t you, game::PlaneSprites& sprites,
                game::BombSprites& bomb_sprites, const game::Effects& effects, const Tuning& tuning,
                bool marker, float alpha) {
    effects.draw_ground(r, xf, tuning.look.wreck_fx);
    draw_flak(r, xf, world, plane, tuning.rules.flak.gun_radius_u);
    for (const Target& t : world.targets) {
        if (t.kind == TargetKind::Ground) {
            draw_bullseye(r, xf, t, tuning.rules.targets.ground_radius_u);
        }
    }

    // The fliers: the drones (orange-red, banking round their orbits) and the player's plane.
    struct Flier {
        Body body;
        bool drone = false;
        bool flash = false;
    };
    std::vector<Flier> fliers;
    std::vector<Target> targets; // where they are this frame, between ticks (target_between)
    targets.reserve(world.targets.size());
    for (const Target& t : world.targets) {
        targets.push_back(target_between(t, tuning.rules.targets, alpha));
    }
    for (const Target& t : targets) {
        if (t.kind != TargetKind::Drone) {
            continue;
        }
        Body d;
        d.x = t.x;
        d.y = t.y;
        d.z = t.z;
        d.heading_deg = t.heading_deg;
        d.bank_deg = t.clockwise ? 30.0f : -30.0f;
        fliers.push_back(Flier{d, true, t.since_hit_s < 0.12f});
    }
    // Yours, unless it has crashed into the ground: then it's the wreck there.
    if (!crashed_on_ground(world.bodies[you])) {
        fliers.push_back(Flier{plane, false, false});
    }
    for (std::size_t i = 0; i < drawn.size(); ++i) {
        if (i == you) {
            continue;
        }
        const Body& b = drawn[i];
        // A hit this tick: the plane flashes.
        const auto index = static_cast<int>(i);
        const bool hit = std::any_of(world.events.begin(), world.events.end(), [&](const Event& e) {
            return e.kind == EventKind::RoundHitPlane && e.who == index;
        });
        if (b.outcome == Outcome::Flying) {
            fliers.push_back(Flier{b, false, hit});
        }
    }
    for (const Flier& f : fliers) {
        sprites.draw(f.body, xf, true, {255, 255, 255, 255}, false,
                     f.drone ? WingWear{} : wear_on(f.body, tuning.rules));
    }
    std::vector<Bomb> bombs; // where they are this frame, between ticks (bomb_between)
    bombs.reserve(world.bombs.size());
    for (const Bomb& m : world.bombs) {
        bombs.push_back(bomb_between(m, alpha));
    }
    for (const Bomb& m : bombs) {
        const SDL_FRect shadow =
            scaled_mark(on_view(xf, m.x, m.y, 0.0f), 2.0f, 1.0f, xf.scale_at(0.0f));
        SDL_SetRenderDrawColor(r, 0, 0, 0, 90);
        SDL_RenderFillRect(r, &shadow);
    }
    effects.draw_air(r, xf, tuning.look.wreck_fx);
    // The bombs: each nation's own model, its nose along its path (design/bomb_effects.md).
    for (const Bomb& m : bombs) {
        bomb_sprites.draw(r, m, bomber_nation(world, m.owner), xf,
                          tuning.rules.weapon.blast_radius_u, tuning.look.bomb_px,
                          tuning.look.bomb_min_px);
    }
    // Tracers: a short streak behind each one, along its flight, between ticks (round_between).
    // The XF-77 Starling's laser bolts are a little longer (9 u against 7 u), bright red-orange
    // with a pale core and a small tip, so they read as bolts rather than yellow tracers.
    for (const Round& fired : world.rounds) {
        if (!fired.tracer) {
            continue;
        }
        const Round round = round_between(fired, alpha);
        const float len =
            std::sqrt(round.vx * round.vx + round.vy * round.vy + round.vz * round.vz);
        const bool laser = laser_round(world, fired);
        const float back = len > 0.0f ? (laser ? 9.0f : 7.0f) / len : 0.0f;
        // From the gun the sprite shows (#304): in closer across the ground, and above or below
        // the centre line, as the plane banked, the height at the plane's own drawn size.
        const float x = round.x + round.drawn_dx_u;
        const float y = round.y + round.drawn_dy_u;
        SDL_FPoint a = on_view(xf, x, y, round.z);
        SDL_FPoint b =
            on_view(xf, x - round.vx * back, y - round.vy * back, round.z - round.vz * back);
        const float lift = tracer_lift_px(round) * xf.scale_at(round.z);
        a.y -= lift;
        b.y -= lift;
        if (laser) {
            // A red-orange glow either side of the bolt and a pale core, with a small tip.
            const float dx = b.x - a.x;
            const float dy = b.y - a.y;
            const float n = std::hypot(dx, dy);
            const float nx = n > 0.0f ? -dy / n : 0.0f;
            const float ny = n > 0.0f ? dx / n : 0.0f;
            SDL_SetRenderDrawColor(r, 255, 64, 28, 255);
            for (const float off : {-1.0f, 0.0f, 1.0f}) {
                SDL_RenderLine(r, std::round(a.x + nx * off), std::round(a.y + ny * off),
                               std::round(b.x + nx * off), std::round(b.y + ny * off));
            }
            SDL_SetRenderDrawColor(r, 255, 228, 150, 255);
            SDL_RenderLine(r, std::round(a.x), std::round(a.y), std::round(b.x), std::round(b.y));
            const SDL_FRect tip{std::round(a.x) - 1.0f, std::round(a.y) - 1.0f, 2.0f, 2.0f};
            SDL_RenderFillRect(r, &tip);
        } else {
            SDL_SetRenderDrawColor(r, 255, 238, 150, 255);
            SDL_RenderLine(r, std::round(a.x), std::round(a.y), std::round(b.x), std::round(b.y));
        }
    }
    if (marker && plane.outcome == Outcome::Flying) {
        const GroundSpot spot = bomb_impact(plane, tuning.rules.weapon, tuning.rules.flight);
        draw_bomb_sight(r, on_view(xf, spot.x, spot.y, 0.0f), xf.scale_at(0.0f));
    }
    std::sort(fliers.begin(), fliers.end(), [](const Flier& a, const Flier& b) {
        if (a.body.z != b.body.z) {
            return a.body.z < b.body.z;
        }
        return to_screen(a.body.x, a.body.y).y < to_screen(b.body.x, b.body.y).y;
    });
    for (const Flier& f : fliers) {
        sprites.draw(f.body, xf, false,
                     f.drone ? SDL_Color{255, 120, 90, 255} : SDL_Color{255, 255, 255, 255},
                     f.flash, f.drone ? WingWear{} : wear_on(f.body, tuning.rules),
                     f.drone ? BurnLook{} : burn_on(f.body, world.tick));
    }
    // A target's hit count, for two seconds after a hit, over it as it's drawn.
    SDL_SetRenderDrawColor(r, 255, 244, 190, 255);
    for (const Target& t : targets) {
        if (t.since_hit_s < 2.0f) {
            const SDL_FPoint s = on_view(xf, t.x, t.y, t.z);
            const std::string n = std::to_string(t.hits);
            SDL_RenderDebugText(r, std::round(s.x) - static_cast<float>(n.size()) * 4.0f,
                                std::round(s.y - 22.0f * xf.scale_at(t.z)), n.c_str());
        }
    }
}

// A mouse event's position in art pixels (the view, shown at fit.scale from the window's corner).
SDL_FPoint mouse_view(SDL_Renderer* r, const SDL_Event& e, const ViewFit& fit) {
    SDL_Event c = e;
    SDL_ConvertEventToRenderCoordinates(r, &c);
    const float x = c.type == SDL_EVENT_MOUSE_MOTION ? c.motion.x : c.button.x;
    const float y = c.type == SDL_EVENT_MOUSE_MOTION ? c.motion.y : c.button.y;
    const auto scale = static_cast<float>(fit.scale);
    return {x / scale, y / scale};
}

// Developer tool (--wrecks AGE): a crash site of plane `id` (--wreck-plane, else yours) in each
// look, side by side across your path, shallow (5 degrees) on the left, middle (35) and steep (70)
// on the right, as on the crash sheet, round where you'll be looking when a --shot of `ticks`
// ends. Each came in heading 120 degrees round from yours (the sheet's east-south-east, flying
// north), so the furrows run back clear of each other; what you've lost in the air (--damage) is
// missing, and a fire you started with (--burn S) gives theirs its head start. They are `age_s`
// seconds old when the shot is saved, so the shot's own ticks count towards it (an age shorter
// than the shot starts them at 0): their fire, charring and smoke are that age's. No impact.
void place_wrecks(game::Effects& fx, const Body& plane, PlaneId id, long ticks, float age_s,
                  const LookParams& look) {
    constexpr float kDegToRad = 3.14159265f / 180.0f;
    constexpr std::array<float, 3> kAngles{5.0f, 35.0f, 70.0f};
    const float length = plane_length_u(id);
    const float h = plane.heading_deg * kDegToRad;
    // Where you'll be (flying on as you started), and a little way ahead of that.
    const float ahead = plane.speed_u_s * std::cos(plane.pitch_deg * kDegToRad) *
                            static_cast<float>(ticks) * kTickSeconds +
                        1.5f * length + 40.0f;
    const float apart = 3.0f * length; // past each one's furrow and bits
    for (std::size_t i = 0; i < kAngles.size(); ++i) {
        const float side = (static_cast<float>(i) - 1.0f) * apart; // to your right
        CrashSite s;
        s.plane = id;
        s.paint = static_cast<PlaneId>(plane.type) == id ? plane.look : Look::Plain; // --look
        s.x = plane.x + std::sin(h) * ahead + std::cos(h) * side;
        s.y = plane.y + std::cos(h) * ahead - std::sin(h) * side;
        s.heading_deg = wrap_heading(plane.heading_deg + 120.0f);
        s.angle_deg = kAngles[i];
        s.parts = kAllParts & ~lost_parts_mask(plane.damage);
        s.seed = crash_seed(s.x, s.y, 0);
        s.look = wreck_look(s.angle_deg, look.wreck_steep_deg, look.wreck_shallow_deg);
        s.age_s = std::max(0.0f, age_s - static_cast<float>(ticks) * kTickSeconds);
        s.fire_head_start_s = crash_fire_head_start_s(plane.damage);
        fx.place_wreck(s, static_cast<int>(std::lround(look.wreck_max)));
    }
}

// Developer tool (--damage): sets parts' HP (and the pilot's damage) from "engine=10,lwing=0,...",
// then lets the damage model react (a lost wing sends the plane down, and so on). False on a bad
// spec.
bool apply_damage_spec(const char* spec, Body& b, const DamageParams& d) {
    std::string s(spec);
    std::size_t at = 0;
    while (at < s.size()) {
        const std::size_t comma = s.find(',', at);
        const std::string item = s.substr(at, comma == std::string::npos ? comma : comma - at);
        at = comma == std::string::npos ? s.size() : comma + 1;
        const std::size_t eq = item.find('=');
        float v = 0.0f;
        if (eq == std::string::npos || !parse_number(item.substr(eq + 1).c_str(), v)) {
            return false;
        }
        const std::string key = item.substr(0, eq);
        if (key == "engine") {
            b.damage.engine = v;
            apply_hit(b, Part::Engine, 0.0f, d);
        } else if (key == "lwing") {
            b.damage.left_wing = v;
            apply_hit(b, Part::LeftWing, 0.0f, d);
        } else if (key == "rwing") {
            b.damage.right_wing = v;
            apply_hit(b, Part::RightWing, 0.0f, d);
        } else if (key == "fuselage") {
            b.damage.fuselage = std::max(0.001f, v);
            apply_hit(b, Part::Fuselage, v <= 0.0f ? 0.001f : 0.0f, d);
        } else if (key == "tail") {
            b.damage.tail = v;
            apply_hit(b, Part::Tail, 0.0f, d);
        } else if (key == "pilot") {
            apply_hit(b, Part::Cockpit, v, d);
        } else {
            return false;
        }
    }
    return true;
}

// What damaged planes leave behind each tick: engine smoke (grey at DANGER, black at CRITICAL or
// when it's gone), a fuel spray while the fuselage leaks, heavy black smoke while going down; a
// crash site where a plane hits the ground (design/crash_sites.md: every plane, yours too), and a
// fireball if one is lost in the air (a safety net: since #239 collisions break planes, which
// fall).
void emit_trails(const World& w, const std::vector<Body>& before, game::Effects& fx,
                 const Rules& rules, const LookParams& look) {
    using Trail = game::Effects::Trail;
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        const Body& b = w.bodies[i];
        if (i < before.size() && hit_the_ground(before[i], b)) {
            fx.crash(crash_site(before[i], b, w.tick, look.wreck_steep_deg, look.wreck_shallow_deg),
                     static_cast<int>(std::lround(look.wreck_max)));
        } else if (i < before.size() && before[i].outcome == Outcome::Flying &&
                   lost_plane(b.outcome)) {
            fx.explode(b.x, b.y, b.z, 16.0f * plane_type(b.type).size);
        }
        if (b.outcome != Outcome::Flying) {
            continue;
        }
        const DamageParams& d = plane_of(rules, b).damage;
        // Puffs come from just behind the nose (or a twin's engine on each wing), so they trail as
        // the plane flies on.
        const float h = b.heading_deg * 3.14159265f / 180.0f;
        const float size = plane_type(b.type).size;
        // A jet's trail from its tail, where its engines are.
        const float ahead = plane_type(b.type).jet ? -7.0f : 3.0f;
        const float x = b.x + std::sin(h) * ahead * size;
        const float y = b.y + std::cos(h) * ahead * size;
        const bool twin = b.damage.engines > 1;
        if (b.damage.going_down) {
            fx.trail(x, y, b.z, Trail::Black, 0.8f);
        }
        for (const Part engine_part : {Part::Engine, Part::Engine2}) {
            if (engine_part == Part::Engine2 && !twin) {
                continue;
            }
            // A twin's engines sit out on the wings, or close together in the body: left
            // (Engine) and right (Engine2).
            const float out = (d.engines_inboard ? 1.1f : 4.0f) * size;
            const float side = !twin ? 0.0f : (engine_part == Part::Engine ? -out : out);
            const float ex = x + std::cos(h) * side;
            const float ey = y - std::sin(h) * side;
            if (b.damage.burning[engine_part == Part::Engine ? 0 : 1]) {
                // The flames are painted on the plane (burn_on); black smoke trails them.
                fx.trail(ex - std::sin(h) * 6.0f, ey - std::cos(h) * 6.0f, b.z, Trail::Black, 1.0f);
                continue;
            }
            // A damaged engine smokes: thicker as it worsens, grey and then black.
            const float smoke = smoke_strength(b, engine_part, d);
            if (!b.damage.going_down && smoke > 0.0f) {
                const bool bad = part_health(b, engine_part, d) <= d.fire.ignite_share;
                fx.trail(ex, ey, b.z, bad ? Trail::Black : Trail::Grey, smoke);
            }
        }
        // Fuel leaking from the fuselage, more the worse it's holed: from one side, so it reads
        // apart from the engine's smoke.
        const float leak = leak_strength(b, d);
        if (leak > 0.0f) {
            const float side = 2.0f * size;
            fx.trail(b.x - std::sin(h) * 4.0f + std::cos(h) * side,
                     b.y - std::cos(h) * 4.0f - std::sin(h) * side, b.z - 1.0f, Trail::Spray, leak);
        }
    }
}

// The computer's time of day, for the cockpit clock.
struct ClockTime {
    int hour = 0;
    int minute = 0;
};
ClockTime local_time() {
    SDL_Time now = 0;
    SDL_DateTime date{};
    if (!SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now, &date, true)) {
        return {};
    }
    return {date.hour, date.minute};
}

// The dashboard's readings for the player's plane (`plane` is it as drawn, between `before` and
// now). The lamps and message the game adds itself.
PanelState panel_state(const World& w, std::size_t you, const Body& before, const Body& plane,
                       const Rules& rules, Nation nation) {
    PanelState s;
    const Body& now = w.bodies[you];
    const PlaneRules& pr = plane_of(rules, now);
    s.nation = nation;
    s.speed_mph = mph_of(plane.speed_u_s, rules.scale);
    s.stall_mph = mph_of(stall_speed(plane, pr.flight), rules.scale);
    s.stall_warn_mph = rules.scale.stall_warn_mph;
    s.height_u = plane.z;
    s.heading_deg = plane.heading_deg;
    s.turn_deg_s = angle_between(before.heading_deg, now.heading_deg) * kTicksPerSecond;
    s.vz_u_s = (now.z - before.z) * kTicksPerSecond;
    s.pitch_deg = plane.pitch_deg;
    s.assist_deg = rules.flight.assist_zone_deg;
    s.throttle = plane.throttle;
    s.engines = std::clamp(now.damage.engines, 1, 2);
    for (int e = 0; e < s.engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        const float hp = e == 0 ? now.damage.engine : now.damage.engine2;
        s.engine_share[i] =
            pr.damage.engine_hp > 0.0f ? std::clamp(hp / pr.damage.engine_hp, 0.0f, 1.0f) : 0.0f;
        s.engine_running[i] = now.engine_on && s.engine_share[i] > 0.0f;
    }
    s.fuel = now.fuel;
    s.run_s = static_cast<float>(w.tick) / static_cast<float>(kTicksPerSecond);
    // Rounds per gun calibre the pilot fires.
    for (int c = 0; c < kCalibres && s.ammo_count < static_cast<int>(s.ammo.size()); ++c) {
        const auto cal = static_cast<Calibre>(c);
        bool carried = false;
        GunType carried_type = GunType::Browning303;
        for (int g = 0; g < pr.gun_count; ++g) {
            const GunSpec& gun = pr.guns[static_cast<std::size_t>(g)];
            if (gun.mount == Mount::Fixed && gun.calibre == cal) {
                carried = true;
                carried_type = gun.type;
            }
        }
        if (carried) {
            // German panels name the rifle calibre in millimetres, British ones ".303".
            s.ammo[static_cast<std::size_t>(s.ammo_count++)] = {
                gun_display_label(carried_type, cal, nation, nation_units(nation)),
                rounds_left(now, pr, cal)};
        }
    }
    s.bombs = now.loadout.bombs;
    s.bombs_full = pr.bombs;
    s.bomb_lb = pr.bomb_lb;
    s.stall = now.stalled;
    s.stall_warning = stall_warning(now, pr.flight);
    s.engine_fire = on_fire(now) && now.outcome == Outcome::Flying;
    s.low_fuel = now.fuel < kLowFuelShare;
    s.edge = now.edge_warning || now.edge_countdown_s >= 0.0f;
    s.going_down = now.damage.going_down;
    for (int p = 0; p < kParts; ++p) {
        s.health[static_cast<std::size_t>(p)] = part_health(now, static_cast<Part>(p), pr.damage);
    }
    s.model = plane_type(now.type).model;
    s.panel = plane_type(now.type).panel;
    s.bank_deg = plane.bank_deg;
    for (int e = 0; e < s.engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        s.engine_burning[i] = now.damage.burning[i] && now.outcome == Outcome::Flying;
    }
    s.tick = static_cast<std::uint32_t>(w.tick);
    const RunwayDial dial = runway_dial(w); // (#361)
    s.runway_full_s = dial.full_s;
    s.runway_closed_s = dial.closed_s;
    s.runway_once = w.base.shut_for_wave;
    s.sos_used = !sos_available(w, static_cast<int>(you)); // the lamp: red with none to call
    (void)rules;
    return s;
}

// Whether the executable itself carries the app icon (set by CMake where it embeds one). SDL then
// shows it, with the right picture for each size.
#ifdef WOF_EXE_ICON
constexpr bool kExeCarriesIcon = true;
#else
constexpr bool kExeCarriesIcon = false;
#endif

// The window's icon, for a build whose executable carries none (assets/icon, drawn by
// tools/icon/make.ps1). Every size goes along for desktops that pick one. Never fatal: without it
// the window keeps the default icon.
void set_window_icon(SDL_Window* window) {
    const char* base = SDL_GetBasePath();
    const std::string folder = std::string(base != nullptr ? base : "") + "assets/icon/";
    SDL_Surface* icon = SDL_LoadPNG((folder + "icon-64.png").c_str());
    if (icon == nullptr) {
        SDL_Log("no window icon: %s", SDL_GetError());
        return;
    }
    for (const char* name :
         {"icon-16.png", "icon-32.png", "icon-48.png", "icon-128.png", "icon-256.png"}) {
        SDL_Surface* other = SDL_LoadPNG((folder + name).c_str());
        if (other != nullptr) {
            SDL_AddSurfaceAlternateImage(icon, other); // the icon keeps its own reference
            SDL_DestroySurface(other);
        }
    }
    if (!SDL_SetWindowIcon(window, icon)) {
        SDL_Log("window icon not set: %s", SDL_GetError());
    }
    SDL_DestroySurface(icon);
}

} // namespace

int main(int argc, char** argv) {
    Options opts;
    if (const int parsed = parse_options(argc, argv, opts); parsed != 0) {
        return parsed == 1 ? 0 : 2;
    }
    const bool shot_mode = opts.shot != nullptr;
    const bool tool_mode = shot_mode || opts.sprite_sheet != nullptr || opts.model_views != nullptr;
    // Bombers can only be looked at (--sprite-sheet, --model-views), not flown yet.
    if (opts.has_plane && opts.sprite_sheet == nullptr && opts.model_views == nullptr &&
        plane_type(opts.plane).role != Role::Fighter) {
        std::fprintf(stderr, "--plane takes a fighter (bombers only with --sprite-sheet or "
                             "--model-views)\n");
        return 2;
    }
    // The bomb sheet needs no window either.
    if (opts.bomb_sheet != nullptr) {
        return save_bomb_sheet(opts.bomb_sheet);
    }
    // Nor does the crash sheet.
    if (opts.crash_sheet != nullptr) {
        return save_crash_sheet(opts.crash_sheet);
    }
    // Nor the sound sheet, which plays nothing either.
    if (opts.sound_sheet != nullptr) {
        return save_sound_sheet(opts.sound_sheet);
    }
    // Nor the reference recordings' pictures (design/sound.md, The sound board, --ref-sheet).
    if (opts.ref_sheet != nullptr) {
        return game::save_ref_sheet(opts.ref_sheet, opts.ref_from, opts.ref_len, opts.ref_mark,
                                    opts.ref_cylinders);
    }
    // The annotated map needs no window: draw it and stop.
    if (opts.layout_preview != nullptr) {
        return save_layout_preview(opts.layout_preview, opts.layout, opts.preview_scale);
    }
    if (opts.layout != nullptr) {
        std::fprintf(stderr, "--layout only draws an annotated map (--layout-preview) so far; "
                             "flying over one comes with #203\n");
        return 2;
    }

    SDL_SetAppMetadata("Wings of Freedom", WOF_VERSION, "io.github.swooshiiroll.wingsoffreedom");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    game::ui::set_capitals(true); // the game's text, all in capitals (#381; not the launcher's)

    // The window opens at the largest 480x270 multiple that fits the screen (or --window).
    WindowSize size{opts.window_w, opts.window_h};
    if (size.w == 0) {
        SDL_Rect usable{0, 0, 1920, 1040};
        if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable)) {
            SDL_Log("no display bounds (%s): assuming 1080p", SDL_GetError());
        }
        size = start_window(usable.w, usable.h);
    }
    // Pads (design/controller.md): not for shots and sheets. Without them the keys still fly.
    if (!tool_mode && !SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        SDL_Log("no pads: %s", SDL_GetError());
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (tool_mode) {
        flags |= SDL_WINDOW_HIDDEN;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Wings of Freedom", size.w, size.h, flags, &window,
                                     &renderer)) {
        SDL_Log("window/renderer failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    if (!tool_mode) {
        SDL_SetRenderVSync(renderer, 1);
    }
    if constexpr (!kExeCarriesIcon) {
        if (!tool_mode) {
            set_window_icon(window);
        }
    }
    const char* backend = SDL_GetRendererName(renderer);
    SDL_Log("Wings of Freedom %s, SDL %d.%d.%d, renderer: %s", WOF_VERSION,
            SDL_VERSIONNUM_MAJOR(SDL_GetVersion()), SDL_VERSIONNUM_MINOR(SDL_GetVersion()),
            SDL_VERSIONNUM_MICRO(SDL_GetVersion()), backend);

    int exit_code = 0;
    {
        // The player's nation, and what they fly (design/aircraft_tree.md). Normally the hangar
        // chooses it; --plane and screenshots fly at once.
        const bool hangar_mode = !tool_mode && !opts.has_plane;
        // Developer options that change what you have are never saved.
        const bool keep_progress =
            hangar_mode && !opts.has_fits && opts.points < 0 && !opts.unlock_all && opts.wave == 1;
        Nation nation = opts.has_plane    ? plane_type(opts.plane).nation
                        : opts.has_nation ? opts.nation
                                          : Nation::US;
        // Who you're up against; an Escalation run picks it afresh (new_run).
        Nation enemy_nation = foes_of(nation).nations[0];
        PlaneId player_type = opts.has_plane ? opts.plane : fighter_line(nation).front();
        // Your plane's paint (#290): --look in a shot or sheet.
        Look player_look = opts.look;
        Outfit player_fits = cli_outfit(opts.fits, player_type);
        if (opts.sprite_sheet != nullptr || opts.model_views != nullptr) {
            const ModelId model = plane_type(player_type).model;
            // --damage leaves a lost wing or tail off the sheet (and what goes with it).
            std::uint32_t parts = kAllParts;
            if (opts.damage != nullptr) {
                const Rules rules;
                Body b = new_plane(rules, player_type, 0.0f, 0.0f, 0.0f);
                if (!apply_damage_spec(opts.damage, b, plane_of(rules, b).damage)) {
                    SDL_Log("--damage: expected engine=, lwing=, rwing=, fuselage=, tail= or "
                            "pilot= with numbers, separated by commas");
                }
                parts &= ~missing_parts(b);
            }
            const bool ok = opts.sprite_sheet != nullptr
                                ? game::PlaneSprites::save_sheet(opts.sprite_sheet, model,
                                                                 opts.sheet_step, parts, opts.look)
                                : game::PlaneSprites::save_views(opts.model_views, model,
                                                                 opts.views, opts.look);
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return ok ? 0 : 1;
        }
        // The planes' sprites: full size now, the other sizes in the background (in line for a
        // screenshot, so it's exact).
        game::PlaneSprites sprites(renderer, shot_mode);
        game::BombSprites bomb_sprites; // baked as first seen
        // Yours and the enemy's first fighter at every size; the enemy's later ones start with
        // their full size, in the background, and bake their other sizes as they're seen.
        const auto prepare_sprites = [&]() {
            const FighterLine enemy = fighter_line(enemy_nation);
            if (!sprites.bake(plane_type(player_type).model, player_look) ||
                !sprites.bake(plane_type(enemy.front()).model)) {
                return false;
            }
            for (std::size_t step = 1; step < enemy.size(); ++step) {
                sprites.queue(plane_type(enemy[step]).model);
            }
            // Your escort after an SOS (design/base.md).
            sprites.queue(plane_type(escort_type(player_type)).model);
            if (kBombersInGame) { // out for now (#283): no raids to draw
                const Bombers raiders = bombers_of(enemy_nation);
                sprites.queue(plane_type(raiders.early).model);
                sprites.queue(plane_type(raiders.later).model);
            }
            return true;
        };
        // A network game's other enemy nations (#361: with more than one ticked, each fighter is
        // one of them): their lines' fighters too, baked in the background.
        const auto queue_nations = [&](const GameRules& g) {
            for (const Nation n : ticked_nations(g)) {
                if (n == enemy_nation) {
                    continue;
                }
                for (const PlaneId id : fighter_line(n)) {
                    sprites.queue(plane_type(id).model);
                }
            }
        };
        // The practice drones are the P-26.
        if (!prepare_sprites() || (opts.targets && !sprites.bake(ModelId::P26))) {
            exit_code = 1;
        }

        Tuning tuning;
        TuningFile tuning_file;
        const char* base_path = SDL_GetBasePath();
        tuning_file.path = std::string(base_path != nullptr ? base_path : "") + "tuning.txt";
        open_tuning(tuning, tuning_file);

        const std::uint64_t seed = opts.has_seed ? opts.seed : random_seed();
        SDL_Log("ground seed 0x%016llx", static_cast<unsigned long long>(seed));
        game::GroundView ground(renderer);
        ground.reset(tuning.ground, seed);
        game::GroundView far_ground(renderer, 2); // from above 30,000 ft
        far_ground.reset(tuning.ground, seed);

        // Multiplayer (#338): a co-op game hosted or joined from its screens (the title's
        // Multiplayer, core/mp_front.hpp), or from the command line (--host, --join). Factory
        // planes (the host's first fighter) and nothing banked until the multiplayer saves.
        bool mp_host = false; // hosting: the battle is ours to run
        bool mp_join = false; // in someone else's game (or knocking)
        net::HostLink host_link;
        net::JoinLink join_link;
        bool joined = false;           // a player's game: the battle has started here
        bool net_ended = false;        // a player's game: the battle is over (the host said so)
        std::string net_notice;        // a player's news on the message strip
        float net_notice_s = 0.0f;     // how long it shows
        int watching = -1;             // the teammate watched while respawning or joining (a seat)
        int base_row = kMpBaseTakeOff; // the base panel's cursor
        std::optional<HeightRule> aim_sent; // a player's aim rule, as last sent to the host
        std::uint64_t mp_seed = seed;       // the battle's ground: the host's
        bool net_up = false;                // the network started (net::startup)
        // The host's battle: its seats, who's in them, and its enemy (from the lobby).
        int mp_seats = opts.players;
        std::uint32_t mp_occupied = 1u;
        std::optional<Nation> mp_enemy;
        // And its game rules (#361): the lobby's GAME RULES.
        std::optional<GameRules> mp_rules;
        std::vector<Fit> mp_fits;   // each seat's plane and fits (its save's); none: the host's
        std::vector<Look> mp_looks; // and its paint
        // Multiplayer saves (#338, PR 6b). The host keeps every player's (in the co-op save's
        // pilots/), its own too, and knows whose each seat is; a player's game has the host's copy
        // of its own.
        // The co-op save hosted (design/coop_saves.md): its name and its save.txt; the players'
        // files are its pilots/.
        std::string coop_name;
        CoopSave coop;
        bool host_vault_moved = false; // Banks Shared: the vault changed, the host's Hangar not yet
        std::vector<MpSave> host_saves;
        std::vector<int> seat_save;              // host: by seat, its save's place (-1: none)
        std::vector<std::optional<Fit>> due_fit; // host: by seat, a plane to fit once it's down
        int battle_cleared = 0;                  // host: the highest wave cleared this battle
        std::vector<int> waves_from;             // host: by seat, the waves cleared at its start
        std::vector<bool> seat_new_save;        // host: by seat, came in on a new save (SAVE, PR 7)
        std::optional<PublicKey> give_key;      // host: SAVE's pilot, as it opened
        SaveText save_sent;                     // your Hangar's last change, as sent (numbered)
        std::uint32_t changes_sent = 0;         // the Hangar's changes sent this game
        std::vector<std::uint32_t> seat_change; // host: by seat, the last change it took
        // Bots (#361 step 3), the host's: by seat, the plane a bot flies, its copied player's (kept
        // once that player has left, owner); and the dice its callsigns are drawn with.
        std::vector<Fit> bot_fit;
        Rng callsign_rng{splitmix64(seed ^ 0xb075ca11u)};
        SaveText my_save; // your save as the host last sent it
        bool my_save_known = false;
        // The Hangar on your multiplayer save: in the lobby, at base, or a late joiner's first.
        enum class MpHangarFrom : std::uint8_t { Lobby, Base, Joining };
        bool mp_hangar = false;
        MpHangarFrom mp_hangar_from = MpHangarFrom::Lobby;
        Progress sp_progress_kept; // singleplayer's progress, set aside while it shows
        Nation nation_kept = Nation::US;
        bool joiner_hangar_seen = false; // a late joiner's Hangar has opened this battle
        // The Multiplayer screens, and who you are there (multiplayer.txt).
        bool in_mp = false;
        MpFront mp;
        mp.version = WOF_BUILD;
        MpIdentity mp_id;
        bool mp_known = false; // multiplayer.txt has your name and key (or they were just made)
        // Join's saved servers (#388): each asked for its status every kServerAskS (the LAN list's
        // broadcast is hidden for now). A host name's address is looked up on a worker
        // (lookup_async), as net::lookup waits on DNS: one at a time for each name, kept while it
        // waits, and looked up afresh once done each time Join opens and on REFRESH. A join to a
        // host name waits for its lookup on the joining screen (`join_after`), never in a frame.
        net::LanSearch lan;
        bool lan_on = false;
        float lan_ask_s = 0.0f;
        bool was_on_join = false;
        struct Lookup {
            std::future<std::string> pending;
            std::string ip;     // "" until found, or if it can't be
            bool done = false;  // found, or not
            bool fresh = false; // done since the asking last looked: asked at once
        };
        std::map<std::string, Lookup> lookups;
        struct JoinAfter {
            std::string address; // as typed or saved
            std::string password;
            std::string host; // its host name, being looked up
            std::uint16_t port = kDefaultPort;
        };
        std::optional<JoinAfter> join_after;
        std::string lan_address;            // this PC's, for Host setup
        Uint64 lobby_at = SDL_GetTicksNS(); // the lobby's own clock (the countdown, the pings)
        // Your pilot from the command line: --name, or one of the defaults (or multiplayer.txt's).
        std::string pilot_name = !opts.pilot_name.empty() ? opts.pilot_name
                                 : opts.host ? std::string("HOST")
                                             : "PILOT-" + std::to_string(100 + random_seed() % 900);

        // A run: one player for now, in the air near the south edge heading north (or where the
        // options say). The world itself takes any number of planes.
        World world;
        std::vector<Body> previous;
        // The seat (and body) you fly and the view follows: 0, but for a multiplayer guest or a
        // --seat shot (design/multiplayer.md).
        std::size_t you = 0;
        // Each seat's name over its plane (multiplayer), by seat; and which seats are bots' (a
        // player's game, from the roster: their coming and going isn't news, #361 step 3).
        std::vector<std::string> seat_names;
        std::uint32_t seat_bots = 0;
        // The players' table (#380): its names and BANKED this frame, a pilot who left in the air
        // kept as they were (table_keep).
        TableKept table_kept;
        std::vector<std::string> table_names;
        Banked table_banked;
        // Whether looking away (the window losing focus, a pad unplugged) pauses the battle: never
        // in multiplayer (design/multiplayer.md), and not on the death and end screens.
        const auto pausable = [&]() { return !seated(world) && can_pause(world.bodies[you]); };
        // Your seat's state in a network game (Empty in any other).
        const auto my_state = [&]() {
            return (mp_host || mp_join) && you < world.seats.size() ? world.seats[you].state
                                                                    : SeatState::Empty;
        };
        // The next teammate flying from seat `from`, round the seats by `dir`; -1 for none.
        const auto next_watch = [&](int from, int dir) {
            const int n = static_cast<int>(std::min(world.seats.size(), world.bodies.size()));
            for (int k = 1; k <= n; ++k) {
                const int s = ((from + dir * k) % n + n) % n;
                if (s != static_cast<int>(you) &&
                    world.seats[static_cast<std::size_t>(s)].state == SeatState::Flying &&
                    world.bodies[static_cast<std::size_t>(s)].outcome == Outcome::Flying) {
                    return s;
                }
            }
            return -1;
        };
        // Whether you watch a teammate: while you wait to respawn, or to join at the wave's end
        // (design/multiplayer.md: Left and Right to switch).
        const auto spectating = [&]() {
            const SeatState s = my_state();
            return s == SeatState::Down || s == SeatState::Joining;
        };
        // The body the view follows: yours, or while you're spectating, the teammate you watch.
        const auto view_body = [&]() {
            if (spectating() && watching >= 0 &&
                static_cast<std::size_t>(watching) < world.bodies.size() &&
                world.bodies[static_cast<std::size_t>(watching)].outcome == Outcome::Flying) {
                return static_cast<std::size_t>(watching);
            }
            return you;
        };
        // At base: take off now, before the time there is up.
        const auto take_off_now = [&]() {
            if (mp_host) {
                request_take_off(world, static_cast<int>(you));
            } else if (mp_join) {
                join_link.request(Request::TakeOff);
            }
        };
        Camera camera;
        game::Effects effects;
        // The game directory (design/saves.md): the save slots and settings.txt, shared by every
        // installed version. Shots and sheets never touch it. If it can't be made, the game
        // carries on without saving progress (the slot list says so), and settings stay beside
        // the game as before.
        const std::string exe_dir = base_path != nullptr ? base_path : "";
        std::optional<game::GameDir> game_dir;
        if (!tool_mode) {
            game_dir.emplace(opts.game_dir != nullptr ? opts.game_dir : "");
            game_dir->copy_settings_once(exe_dir);
            game_dir->move_old_coop_saves();
        }
        // The player's choices (the options menu); screenshots use the defaults.
        const std::string settings_path =
            game_dir && game_dir->ok() ? game_dir->settings_path() : exe_dir + "settings.txt";
        Settings settings;
        if (!shot_mode) {
            load_settings(settings, settings_path);
        }
        if (hangar_mode && !opts.has_nation) {
            nation = settings.nation;
            enemy_nation = foes_of(nation).nations[0];
            player_type = fighter_line(nation).front();
        }
        if (opts.has_height_rule) {
            settings.your_aim = opts.height_rule;
        }
        if (opts.tips_off) {
            settings.nav_tips = false;
        }
        if (opts.targeting_off) {
            settings.targeting = false;
        }
        if (opts.has_stick_layout) {
            settings.pad.layout = opts.stick_layout;
        }
        // A test build (pre, alpha or dev) has the sound board on Options > Audio (#210); a stable
        // or a fix never does.
        const bool test_build = [] {
            Version v;
            return parse_version(WOF_BUILD, v) && release_type(v) == ReleaseType::Test;
        }();
        // The sound (#210, design/sound.md): the recipes beside the game, re-read as they change,
        // and the audio device, which shots and sheets never open (--sound-board --shot only
        // draws the board). No device: the game runs silent.
        const bool sound_wanted = !tool_mode || opts.sound_board;
        game::SoundLibrary sound_library(exe_dir);
        // The guns' shot tables at the tuning's level spread (#408), built as the library loads.
        sound_library.set_gun_params(gun_params_of(tuning.sound));
        if (sound_wanted) {
            sound_library.load();
        } else {
            sound_library.load_engines(); // the tachometer's idle in a shot (#419)
        }
        std::optional<game::Audio> audio;
        if (!tool_mode) {
            audio.emplace();
            audio->open(tuning.sound);
            audio->update(sound_library);
        }
        game::Audio* const sound_out = audio ? &*audio : nullptr;
        // What Options > Audio last sent it (each frame sends it again when it changes); the
        // first frame always sends.
        struct AudioSent {
            int master = -1;
            int effects = -1;
            int music = -1;
            // The type volumes (#407, design/sound.md, Type volumes)
            int engines = -1;
            int guns = -1;
            int explosions = -1;
            int wind_cues = -1;
            bool mute = false;
            bool quiet = false;
            bool operator==(const AudioSent&) const = default;
        };
        AudioSent audio_sent;
        // The sound board (design/sound.md, The sound board): --sound-board starts on it (Esc
        // quits), Options > Audio's SOUND BOARD opens it over whatever shows (Esc goes back).
        game::SoundBoard sound_board;
        bool board_open = opts.sound_board;
        if (board_open) {
            sound_board.open(sound_out);
            // --board-sound and --board-as (#407): a sound picked, an engine as a plane. One it
            // can't pick is said; in a shot that's a failure, and no shot is saved, so a shot of
            // the wrong sound can't pass unnoticed (opened to play, the board opens as it can).
            if (opts.board_sound != nullptr &&
                !sound_board.preselect(sound_library, opts.board_sound,
                                       opts.board_as != nullptr ? opts.board_as : "")) {
                std::fprintf(stderr,
                             "--board-sound %s%s%s: no such sound, or that plane and step (or a "
                             "hit's surface) don't play it%s\n",
                             opts.board_sound, opts.board_as != nullptr ? " --board-as " : "",
                             opts.board_as != nullptr ? opts.board_as : "",
                             shot_mode ? "; no shot saved" : "");
                if (shot_mode) {
                    exit_code = 1;
                }
            }
            // --board-mode (#407): the preview's Sound Mode, as a plane.
            if (opts.board_mode != nullptr && std::strcmp(opts.board_mode, "simulation") == 0) {
                sound_board.preview_mode(HearMode::Simulation);
            }
            // --board-fly (#408): a shot of it flying past.
            if (opts.board_fly >= 0.0f) {
                sound_board.preview_fly(sound_library, opts.board_fly);
            }
        }
        // The engines in flight (#407, design/sound.md, Engines in flight): every plane's, heard
        // from the plane the view follows; none with no flight under the screen.
        game::EngineSounds engine_sounds;
        // Your own wounds (#410): what they do to everything you hear, and the ringing.
        game::WoundSounds wound_sounds;
        // A plane with no engine left (#410): the wind over it, and its propeller turning in it.
        game::GlideSounds glide_sounds;
        // The guns in flight (#408 build plans B and C, design/sound_guns.md): your plane's shots,
        // heard from your cockpit, and every other's, from there or the camera; none with no
        // flight under the screen.
        game::GunSounds gun_sounds;
        // The hits in flight (#408 build plan D): taken each tick from the world's events, heard
        // each frame, on your plane, yours on others and others' on others.
        game::HitSounds hit_sounds;
        // The bombs in flight (#409): the blasts taken each tick from the world's events, and the
        // rush of the bombs falling, heard each frame.
        game::BlastSounds blast_sounds;
        // The ticks the guns' rounds and the hits are counted on (core/gun_listen.hpp, GunClocks):
        // the world's, or in a joined game your plane's own, the newest snapshot's and the tick
        // shown.
        const auto gun_clocks = [&]() {
            const ClientSync* sync = mp_join && joined ? &join_link.sync() : nullptr;
            return sync != nullptr
                       ? GunClocks::client(sync->sequence(), sync->newest(), sync->shown())
                       : GunClocks::world(static_cast<std::uint32_t>(world.tick));
        };
        // The world's sounds pause while the game does (a menu holding the battle, or a
        // singleplayer world waiting under the base panel or the end screens), and resume after
        // (Audio::hold_effects, sent only as it changes).
        // Over the death screen, after a crash of yours or leaving the battle area, they fade over
        // about a second instead, and the crash rings out (#409, decided 9 and 21).
        EffectsHold effects_held = EffectsHold::None;
        const auto hold_effects = [&](EffectsHold hold) {
            if (sound_out != nullptr && hold != effects_held) {
                sound_out->hold_effects(hold, tuning.sound.death_fade_s);
                effects_held = hold;
            }
        };
        if (opts.combined_fire) {
            settings.combined_fire = true;
        }
        Menu menu;
        menu.home = nation;
        menu.test_build = test_build;
        if (opts.menu != MenuPage::Closed) {
            open_menu(menu);
            menu.page = opts.menu;
            menu.preflight = opts.show_hangar && opts.menu == MenuPage::Training;
            menu.training = opts.training;
        }
        if (!opts.range_choices.empty()) {
            std::string_view rest = opts.range_choices;
            std::string errors;
            while (!rest.empty()) {
                const auto comma = rest.find(',');
                const std::string_view one = rest.substr(0, comma);
                const auto equals = one.find('=');
                if (equals != std::string_view::npos) {
                    from_settings("training." + std::string(one.substr(0, equals)) + " = " +
                                      std::string(one.substr(equals + 1)) + "\n",
                                  settings, errors);
                }
                rest =
                    comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
            }
            if (!errors.empty()) {
                SDL_Log("--range: %s", errors.c_str());
            }
        }
        // For a menu shot opened straight onto Training Options.
        menu.foe_choice = range_foes(settings.range, nation).count > 1;
        if (opts.has_units) {
            settings.units = opts.units;
        }
        if (opts.has_zoom) {
            settings.zoom = opts.zoom;
        }
        // The window and screen-sync as chosen (design/menus.md, Display).
        const auto apply_display = [&]() {
            if (tool_mode) {
                return;
            }
            const bool full = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
            if (full != settings.fullscreen) {
                SDL_SetWindowFullscreen(window, settings.fullscreen);
            }
            SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
        };
        apply_display();
        if (opts.has_auto_target) {
            settings.auto_targeting = opts.auto_target;
        }
        Screen screen;
        // The rows of the play area.
        const auto world_height = [&]() { return screen.world.h; };
        const auto refresh = [&]() {
            return refresh_screen(renderer, screen, settings.zoom, shot_mode ? kShotScale : 0);
        };
        // The ground's size seen from a height, for the camera.
        const auto ground_size = [&](float z) {
            return ground_zoom(z, tuning.look.zoom_height_u, tuning.look.zoom_at_ceiling,
                               highest_ceiling(tuning.rules), tuning.look.zoom_at_top);
        };
        int closed_by = 0;     // the key that closed the menu: not a flight key until let go
        std::string banner;    // a wave arriving, or an enemy down
        float banner_s = 0.0f; // how long it still shows
        bool marker = false;   // the bomb marker: the bomb sight (F4 in Training)
        int radar_range = kRadarStart; // the jet's scope (V); each flight starts on 5 miles
        // What you've earned (the save slot chosen on the slot list), and this run's score.
        Progress progress;
        // --points and --unlock-all, over whatever was loaded (nothing is saved with them).
        const auto dev_progress = [&]() {
            for (NationProgress& n : progress.nations) {
                if (opts.points >= 0) {
                    n.points = opts.points;
                }
                if (opts.unlock_all) {
                    for (PlaneProgress& plane : n.planes) {
                        plane = PlaneProgress{true};
                        plane.fits.fill(0xfffe); // every step past the factory's
                        plane.looks = 0xff;      // and every paint look (#290)
                    }
                }
            }
        };
        dev_progress();
        // A shot with --plane: that plane is owned and flown, with --fits bought and fitted,
        // so the fitting screen shows it (a shot never saves).
        if (shot_mode && opts.has_plane) {
            NationProgress& n =
                progress
                    .nations[static_cast<std::size_t>(nation_slot(plane_type(opts.plane).nation))];
            const FighterLine line = fighter_line(n.nation);
            for (std::size_t step = 0; step < line.size(); ++step) {
                if (line[step] == opts.plane) {
                    n.planes[step].owned = true;
                    if (opts.has_fits) {
                        own_outfit(n.planes[step], player_fits);
                        n.planes[step].fitted = player_fits;
                    }
                    n.flying = static_cast<int>(step);
                }
            }
        }
        const auto my_progress = [&]() -> NationProgress& {
            return progress.nations[static_cast<std::size_t>(nation_slot(nation))];
        };
        // The save slots (design/saves.md): the list Campaign opens, and the slot being played,
        // where the campaign's progress is saved (none chosen: nothing is).
        SlotList slot_list;
        std::string slot_name;
        // The slot's game rules (design/bots_and_rules.md, #361): saved with it, the defaults
        // outside a save (and in a shot).
        GameRules slot_rules = default_rules(RulesContext{false, false, false, false, false});
        // Whether they're fixed: since the slot's first campaign run (owner, 2026-12-15).
        bool slot_locked = false;
        // Its GAME RULES page, over the campaign plane screen while it's open.
        std::optional<RulesPage> rules_page;
        // Whose page it is: a pilot of the plane screen's nation.
        const auto slot_rules_ctx = [&]() {
            RulesContext c;
            c.multiplayer = false;
            c.allied_pilot = alliance_of(nation) != Alliance::Axis;
            c.read_only = slot_locked;    // fixed since its first campaign run, but the runway's
            c.fixed_later = !slot_locked; // until then, the yellow warning
            return c;
        };
        // Inside a save (#310): Training offers only its planes, fits and looks; you fly its looks.
        bool inside_save = false;
        // Training's view of what's yours (#310): the save's planes and fits inside a save; outside
        // one (a developer's --training) nothing is held back.
        const auto training_own = [&]() -> const NationProgress* {
            return inside_save ? &progress.nations[static_cast<std::size_t>(nation_slot(nation))]
                               : nullptr;
        };
        NationProgress all_mine; // training outside a save: every plane and fit, to draw
        const auto all_owned = [&](const NationProgress& n) -> const NationProgress& {
            all_mine = n;
            for (PlaneProgress& p : all_mine.planes) {
                p.owned = true;
                p.fits.fill(0xfffe);
            }
            return all_mine;
        };
        // The look the save has on a plane (#290): Plain outside a save or on a plane without
        // looks.
        const auto saved_look = [&](PlaneId id) {
            const int step = line_step(id);
            if (!inside_save || step < 0 || !has_looks(id)) {
                return Look::Plain;
            }
            const PlaneProgress& p =
                progress.nations[static_cast<std::size_t>(nation_slot(plane_type(id).nation))]
                    .planes[static_cast<std::size_t>(step)];
            return p.owned && owns_look(p, p.look) ? p.look : Look::Plain;
        };
        const auto save_slot = [&]() {
            if (keep_progress && game_dir && game_dir->ok() && !slot_name.empty() &&
                !game_dir->save(slot_name, progress, WOF_BUILD, slot_rules, slot_locked)) {
                SDL_Log("progress not saved: can't write %s", game_dir->root().c_str());
            }
        };
        // Before flying: the title and campaign modes, then the plane screen.
        // (--sound-board --shot: the board over the title, saved at once.)
        bool at_front = (hangar_mode && !opts.training && !opts.show_hangar && !opts.host &&
                         opts.join == nullptr) ||
                        opts.show_front || (opts.sound_board && shot_mode && !opts.has_plane);
        Front front{opts.front, 0};
        bool in_hangar = opts.show_hangar;
        // The Hangar showcase, over the front screens (#310).
        bool in_showcase = false;
        Showcase showcase;
        game::ShowcaseArt showcase_art(renderer);
        // Multiplayer's kill feed (#469), and the points the bar shows apart for a moment.
        KillFeed feed;
        PointsSum points_sum;
        game::FeedView feed_view(renderer);
        const auto feeding = [&]() { return seated(world) && settings.kill_feed; };
        if (opts.show_showcase) { // --menu showcase: the Hangar on your plane (its looks open)
            in_showcase = true;
            showcase = wof::open_showcase(progress, nation);
            if (opts.showcase_looks) {
                showcase_select(showcase, progress);
                showcase_move(showcase, progress, 1);
            }
        }
        bool training_hangar = opts.show_training_hangar;
        Hangar hangar = training_hangar
                            ? open_training_hangar(nation, settings.range, training_own())
                            : open_hangar(my_progress());
        // The fitting screen (#262): open over the hangar, the base, or Training Options.
        enum class FitFrom : std::uint8_t { Hangar, Base, Training };
        std::optional<Fitting> fitting;
        FitFrom fit_from = FitFrom::Hangar;
        // The secret planes: unlocked by typing their codes on the plane screen, until the game
        // closes. Nothing about them is saved (design/aircraft_tree.md).
        // A shot with --plane on a secret plane shows that plane in the hangar, unlocked and
        // chosen, as --raptor/--xwing do for the rows (dev options never save).
        const auto shot_plane = [&](PlaneId id) {
            return shot_mode && opts.has_plane && opts.plane == id;
        };
        bool raptor_unlocked = opts.raptor || shot_plane(PlaneId::F22A);
        bool xwing_unlocked = opts.xwing || shot_plane(PlaneId::XWing);
        bool raptor_chosen = shot_plane(PlaneId::F22A); // the campaign flies the F-22A
        bool xwing_chosen = shot_plane(PlaneId::XWing); // the campaign flies the XF-77 Starling
        CodeEntry secret_code;
        CodeEntry xwing_code;
        // The plane screen shows each once unlocked, on the US tab.
        const auto show_secret = [&]() {
            const bool us = nation == Nation::US;
            const auto chosen = [&](PlaneId id, bool campaign_chosen) {
                return training_hangar ? settings.range.plane == static_cast<int>(id)
                                       : campaign_chosen;
            };
            hangar_secret(hangar, PlaneId::F22A, raptor_unlocked && us,
                          chosen(PlaneId::F22A, raptor_chosen));
            hangar_secret(hangar, PlaneId::XWing, xwing_unlocked && us,
                          chosen(PlaneId::XWing, xwing_chosen));
        };
        hangar.multiplayer = opts.mp_hangar; // --menu mp-hangar: DONE and PAINT, no Quit
        hangar.vault = opts.mp_hangar_vault;
        show_secret();
        // How long the Hangar's INSUFFICIENT FUNDS has left (the host refused a purchase; owner).
        constexpr float kRefusedShowS = 3.0f;
        float refused_s = opts.mp_hangar_refused ? 1e6f : 0.0f;
        RunScore score;                       // this sortie's
        RunTally tally;                       // the run's, over every sortie
        std::vector<std::string> run_unlocks; // the paint looks unlocked this run (#290)
        std::deque<std::string> unlock_queue; // their strip messages, still to show
        float unlock_s = 0.0f;                // how long the one showing has left
        int cleared_wave = 0;                 // the highest wave cleared this run
        game::Summary summary;
        bool run_ended = false;
        float dying_s = 0.0f; // how long your plane has been down: the death screen waits (#239)
        bool at_base = false; // landed: the battle waits under the base panel
        float own_blast_s = 0.0f; // how long "OWN BLAST" still shows
        float own_blast_damage = 0.0f;
        std::uint64_t runs = 0;
        // Training (design/training.md): flying the range, its counts, and what's on it now.
        bool training = opts.training;
        Range range;
        RangeSetup flown;
        // The arrows toward the planes off screen (core/edge_arrows.hpp), and the plane they were
        // last measured from.
        EdgeArrows edge_arrows;
        std::size_t arrows_from = 0;
        TargetLock lock;       // the targeting gauge's enemy
        AssistState steering;  // auto-targeting's hold on it
        CockpitDamage cockpit; // the damage your panel shows
        NeedleWag wag;         // its needles' springs
        EngineRevs revs;       // your engines' revs, the tachometer's (#419)
        // What the targeting gauge and auto-targeting aim in (#391): the world, or in a player's
        // game the others where they are at your plane's time rather than where they're shown.
        World aim_view;
        const auto aim_in = [&]() -> const World& {
            if (!mp_join || !joined) {
                return world;
            }
            aim_view = join_link.sync().aim_world(tuning.rules);
            return aim_view;
        };
        // The run's opening (design/flight.md, A run's opening): the world waits, and your
        // controls with it, until it's over. A shot skips it unless --intro asks for it.
        Intro intro = intro_live_now();
        // A singleplayer battle's game rules (#361, core/rules_page.hpp run_rules).
        const auto sp_rules = [&](bool for_training) {
            return run_rules(slot_rules, inside_save, for_training);
        };
        // The next Escalation run's enemy (design/aircraft_roster.md): one of the slot's nations
        // ticked (#361), at random from the run's seed so it repeats.
        const auto run_enemy = [&]() {
            Rng pick(splitmix64(seed + runs) ^ 0x3e17u);
            return pick_run_enemy(plane_type(player_type).nation, sp_rules(false), pick);
        };
        const auto new_run = [&]() {
            const float x =
                opts.has_at ? static_cast<float>(opts.at_x) : static_cast<float>(kMapWidthU) * 0.5f;
            const float y = opts.has_at ? static_cast<float>(opts.at_y) : kRangeStartY;
            if (training) {
                player_type = range_plane(settings.range, nation);
                player_fits = settings.range.fits[static_cast<std::size_t>(player_type)];
                enemy_nation = range_enemy(settings.range, nation);
                // Inside a save, only its own planes and the fits bought for them (#310).
                const int step = line_step(player_type);
                if (inside_save && step >= 0) {
                    const NationProgress& n = progress.nations[static_cast<std::size_t>(
                        nation_slot(plane_type(player_type).nation))];
                    if (!n.planes[static_cast<std::size_t>(step)].owned) {
                        player_type = fighter_line(n.nation)[static_cast<std::size_t>(n.flying)];
                        player_fits = Outfit{};
                    }
                    const PlaneProgress& mine =
                        n.planes[static_cast<std::size_t>(line_step(player_type))];
                    for (int part = 0; part < kFitParts; ++part) {
                        const auto pt = static_cast<FitPart>(part);
                        if (!owns_fit(mine, pt, player_fits.at(pt)) &&
                            !free_fit(player_type, pt, player_fits.at(pt))) {
                            player_fits.set(pt, 0);
                        }
                    }
                    player_fits = clamp_outfit(player_type, player_fits); // whole kits only
                }
            }
            if (plane_type(player_type).secret) {
                player_fits = Outfit{}; // it takes none
            }
            // Your paint (#290): the look the save has on it (--look in a shot or sheet).
            player_look = opts.look != Look::Plain ? opts.look : saved_look(player_type);
            // Its look baked now, not mid-flight (a hitch) the first time it's drawn.
            if (!tool_mode || shot_mode) {
                static_cast<void>(sprites.bake(plane_type(player_type).model, player_look));
            }
            // Your fighter, with its real stats and your fits.
            tuning.rules.fits = {Fit{player_type, player_fits}};
            tuning.rules.rederive();
            Body b = new_plane(tuning.rules, player_type, x, y, opts.heading, 0);
            b.look = has_looks(player_type) ? player_look : Look::Plain;
            const PlaneRules& plane = plane_of(tuning.rules, b);
            if (opts.has_height) {
                b.z = std::fmin(opts.height, plane.flight.ceiling_u);
            }
            if (opts.has_pitch) {
                b.pitch_deg = opts.pitch;
            }
            if (opts.has_throttle) {
                b.throttle = opts.throttle_pct / 100.0f;
            }
            if (opts.damage != nullptr && !apply_damage_spec(opts.damage, b, plane.damage)) {
                SDL_Log("--damage: expected engine=, lwing=, rwing=, fuselage=, tail= or pilot= "
                        "with numbers, separated by commas");
            }
            if (opts.burn_s >= 0.0f) {
                b.damage.engine = std::min(b.damage.engine,
                                           plane.damage.engine_hp * plane.damage.fire.ignite_share);
                b.damage.burning[0] = true;
                b.damage.burn_s[0] = opts.burn_s;
            }
            // An Escalation run's enemy is kept for the run (a network game's, the lobby's).
            if (!training) {
                const Nation against = mp_host && mp_enemy ? *mp_enemy : run_enemy();
                if (against != enemy_nation) {
                    enemy_nation = against;
                    if (!prepare_sprites()) {
                        exit_code = 1;
                    }
                }
            }
            world = World{};
            world.rng = Rng(splitmix64(seed + runs++)); // where hits land, different each run
            if (mp_host && mp_rules) {
                world.match.rules = *mp_rules; // fixed for the battle (#361)
                queue_nations(world.match.rules);
            } else {
                world.match.rules = sp_rules(training); // the slot's (#361)
            }
            seat_names.clear();
            table_kept = TableKept{};
            if (mp_host) {
                // A network game's host: a seat for each player (the lobby's, or --players), each
                // in its player's save's plane (mp_fits; the host's plane, if none), you
                // flying seat 0, the lobby's players in formation, and the rest empty until
                // players join.
                if (mp_fits.size() == static_cast<std::size_t>(mp_seats)) {
                    tuning.rules.fits = mp_fits; // each seat's, from its save (#338, PR 6b)
                } else {
                    tuning.rules.fits.assign(static_cast<std::size_t>(mp_seats),
                                             Fit{player_type, Outfit{}});
                }
                tuning.rules.rederive();
                start_seats(world, tuning.rules, mp_seats, mp_occupied | 1u);
                you = 0;
            } else if (opts.seats > 0) {
                // A multiplayer game on this PC, for a shot (--seats): every seat in your plane, in
                // formation, the others flying hands-off; yours set up as the options say.
                tuning.rules.fits.assign(static_cast<std::size_t>(opts.seats),
                                         Fit{player_type, player_fits});
                tuning.rules.rederive();
                start_seats(world, tuning.rules, opts.seats, (1u << opts.seats) - 1u);
                // The run's enemy, as the game rules' one nation ticked (#361): a seated world's
                // fighters come from the ticked nations.
                if (const std::uint8_t bit = enemy_bit(enemy_nation); bit != 0) {
                    world.match.rules.enemy_nations = bit;
                }
                you = static_cast<std::size_t>(opts.seat);
                for (int s = 0; s < opts.seats; ++s) {
                    world.bodies[static_cast<std::size_t>(s)].look = b.look;
                    seat_names.push_back(format("PILOT %d", s + 1));
                }
                Body& mine = world.bodies[you];
                const Body spot = mine;
                mine = b;
                mine.x = spot.x;
                mine.y = spot.y;
                mine.heading_deg = spot.heading_deg;
                mine.fit = spot.fit;
                if (!opts.has_height) {
                    mine.z = spot.z;
                }
                // --bots: the others are bots (#361 step 3), on you, in the plain look, each
                // with a callsign of the owner's list.
                for (int s = 0; opts.bots && s < opts.seats; ++s) {
                    if (static_cast<std::size_t>(s) == you) {
                        continue;
                    }
                    BotSetup setup = opts.bot;
                    setup.copies = static_cast<int>(you);
                    seat_bot(world, tuning.rules, s, setup);
                    world.bodies[static_cast<std::size_t>(s)].look = Look::Plain;
                    seat_names[static_cast<std::size_t>(s)] =
                        kBotCallsigns[static_cast<std::size_t>(s)];
                }
            } else {
                you = 0;
                world.bodies.push_back(b);
            }
            banner_s = 0.0f;
            feed.clear();
            points_sum.reset(0);
            for (const FeedRow& r : feed_sample(opts.kill_feed)) {
                feed.add(r);
            }
            lock = TargetLock{};
            edge_arrows.clear();
            steering = AssistState{};
            cockpit = CockpitDamage(splitmix64(seed + runs) ^ 0xc0c4u);
            wag = NeedleWag{};
            revs = EngineRevs{};
            // A game of seats opens with the co-op opening, the formation's
            // (design/multiplayer.md), which never holds the world; a shot skips either unless
            // --intro asks for it.
            const bool co_op = mp_host || mp_join || opts.seats > 0;
            intro = shot_mode && opts.intro_s < 0.0f ? intro_live_now()
                    : co_op                          ? intro_co_op(tuning.intro)
                                                     : Intro{};
            marker = player_fits.at(FitPart::Sight) >= 1;
            radar_range = kRadarStart;
            score = RunScore{};
            score.earns = !plane_type(player_type).secret;
            tally = RunTally{};
            run_unlocks.clear();
            unlock_queue.clear();
            unlock_s = 0.0f;
            cleared_wave = 0;
            run_ended = false;
            dying_s = 0.0f;
            at_base = false;
            if (training) {
                range = Range{};
                range_start(range, world, tuning.rules, settings.range, nation);
                flown = settings.range;
            } else {
                world.waves = start_waves(tuning.rules, enemy_nation, opts.wave);
                // In a network game with more than one enemy nation ticked, each gun is one of
                // them (#361).
                world.flak = place_flak(enemy_nation, tuning.rules.flak, world.rng,
                                        seated(world) ? ticked_nations(world.match.rules)
                                                      : std::vector<Nation>{});
                if (opts.targets) {
                    world.targets = practice_targets(tuning.rules.targets);
                }
                if (intro.co_op && !intro_live(intro)) {
                    // The co-op opening's rules (core/seats.hpp): the first wave waits its
                    // length, and so does a late joiner out of the Hangar.
                    start_opening(world, intro_length_s(intro, tuning.intro));
                }
            }
            previous = world.bodies;
            const Body eye = opening_eye(intro, tuning.intro, world.bodies[0], world.bodies[you]);
            camera.snap_to(eye, tuning.camera, static_cast<float>(world_height()),
                           ground_size(eye.z));
            effects.clear();
            own_blast_s = 0.0f;
        };
        if (exit_code == 0 && !refresh()) {
            exit_code = 1;
        }

        // --- Multiplayer (#338): its screens, and its games hosted and joined ---------------
        // Who you are (multiplayer.txt): read when Multiplayer opens; written when it changes.
        const auto load_mp_id = [&]() {
            std::string text;
            std::string errors;
            if (game_dir && game_dir->ok() &&
                game_dir->read_file(game_dir->multiplayer_path(), text)) {
                mp_known = from_identity(text, mp_id, errors);
                if (!errors.empty()) {
                    SDL_Log("multiplayer.txt: %s", errors.c_str());
                }
            }
        };
        const auto save_mp_id = [&]() {
            if (mp_known && game_dir && game_dir->ok()) {
                (void)game_dir->write_file(game_dir->multiplayer_path(), to_identity(mp_id));
            }
        };
        const auto start_net = [&]() {
            if (!net_up) {
                net_up = net::startup();
                if (!net_up) {
                    SDL_Log("multiplayer: the network didn't start");
                }
            }
            return net_up;
        };
        // Singleplayer's plane and enemy, kept while a network game flies the host's, and put
        // back with your own tuning after it.
        struct Kept {
            Nation nation = Nation::US;
            PlaneId plane = PlaneId::P12E;
            Outfit fits{};
            Nation enemy = Nation::Germany;
        } kept;
        const auto keep_singleplayer = [&]() {
            kept = Kept{nation, player_type, player_fits, enemy_nation};
        };
        // Out of the network game (left, lost, refused, or closed by us): its link shut, and
        // singleplayer as it was.
        // A network battle is over: its end shows over it until BACK TO LOBBY (the host's world
        // says so; a player's, the host's word, never their copy of the world).
        const auto battle_over = [&]() {
            return (mp_host && world.match.over) || (mp_join && net_ended);
        };
        const auto end_network = [&]() {
            if (mp_host) {
                host_link.close();
            }
            host_vault_moved = false;
            if (mp_join) {
                join_link.leave();
            }
            const bool was = mp_host || mp_join;
            if (mp_hangar) { // its changes are the game's, gone with it; singleplayer's back
                progress = sp_progress_kept;
                fitting.reset();
                in_showcase = false;
                in_hangar = false;
                mp_hangar = false;
            }
            mp_host = false;
            mp_join = false;
            joined = false;
            net_ended = false;
            my_save_known = false;
            joiner_hangar_seen = false;
            seat_save.clear();
            waves_from.clear();
            seat_new_save.clear();
            give_key.reset();
            changes_sent = 0;
            seat_change.clear();
            due_fit.clear();
            host_saves.clear();
            mp_fits.clear();
            mp_looks.clear();
            watching = -1;
            base_row = kMpBaseTakeOff;
            aim_sent.reset();
            mp_enemy.reset();
            mp_rules.reset();
            net_notice_s = 0.0f;
            seat_names.clear();
            table_kept = TableKept{};
            if (!was) {
                return;
            }
            menu.page = MenuPage::Closed; // the pause menu, if the game went under it
            menu.capturing = false;
            open_tuning(tuning, tuning_file); // the host's numbers were the game's
            ground.reset(tuning.ground, seed);
            far_ground.reset(tuning.ground, seed);
            nation = kept.nation;
            player_type = kept.plane;
            player_fits = kept.fits;
            enemy_nation = kept.enemy;
            if (!prepare_sprites()) {
                SDL_Log("multiplayer: singleplayer's planes couldn't be drawn");
            }
            new_run(); // a world of one, as singleplayer expects
        };
        const auto timeout_ms = [&]() {
            return static_cast<std::uint32_t>(tuning.net.timeout_s * 1000.0f);
        };
        // The host's own key, which signs each join (design/multiplayer.md, The secure
        // connection): your multiplayer key, or without multiplayer.txt a new one for the game.
        const auto host_keys = [&]() {
            return net::key_pair(mp_known ? mp_id.seed : net::random_bytes());
        };

        // --- Multiplayer saves (#338, PR 6b; design/multiplayer.md, Players, names and saves) --
        // A save's progress from its text, over a new save's (what it doesn't say).
        const auto progress_from = [&](const std::string& text) {
            Progress p;
            std::string errors;
            (void)from_progress(text, p, errors, tuning.rules.price);
            return p;
        };
        // Banks Shared (design/coop_saves.md). A player: their copy of the lobby's rules. The host:
        // its co-op save's, kept as they change (RulesChanged) and set before hosting opens, so its
        // own first copy (built before the link is up) has the vault too.
        const auto banks_shared = [&]() {
            if (mp_join) {
                return join_link.has_lobby() &&
                       join_link.lobby().settings.rules.banks == BanksRule::Shared;
            }
            return coop.stamp.rules.banks == BanksRule::Shared;
        };
        // The players' table's BANKED (#380, owner 2026-12-17): what each player can spend, worked
        // out from their saves (under Banks Shared, the vault alone); a player's game has the
        // host's.
        const auto banked_now = [&]() {
            if (mp_join) {
                return join_link.banked();
            }
            return banked_points(host_saves, seat_save, host_link.names().size(),
                                 banks_shared() ? &coop.vault : nullptr);
        };
        // The copy of a save its player is sent: under Banks Shared, the vault on every tab.
        const auto text_of = [&](const MpSave& s) {
            return SaveText{
                s.nation,
                to_progress(banks_shared() ? vault_view(s.progress, coop.vault) : s.progress)};
        };
        // The paint looks a save change brought (earned in the battle): said on the strip, as
        // singleplayer says them (unlock_queue).
        const auto new_looks = [&](const Progress& before, const Progress& after) {
            for (std::size_t k = 0; k < after.nations.size(); ++k) {
                const FighterLine line = fighter_line(after.nations[k].nation);
                for (std::size_t s = 0; s < line.size(); ++s) {
                    const std::uint8_t gained =
                        after.nations[k].planes[s].looks &
                        static_cast<std::uint8_t>(~before.nations[k].planes[s].looks);
                    for (const Look look : {Look::Ace, Look::Tour}) {
                        if ((gained & (1u << static_cast<unsigned>(look))) != 0u) {
                            unlock_queue.push_back(unlock_message(line[s], look));
                        }
                    }
                }
            }
        };
        // The co-op save hosted (design/coop_saves.md): its players' files are in its pilots/.
        const auto pilots_dir = [&]() {
            return game_dir ? game_dir->coop_pilots(coop_name) : std::string();
        };
        // Its save.txt, written as it changes (nothing without a game directory).
        const auto keep_coop = [&]() {
            if (game_dir && game_dir->ok() && !coop_name.empty() &&
                !game_dir->save_coop(coop_name, coop, WOF_BUILD)) {
                SDL_Log("multiplayer: can't write co-op save %s (vault %d, best wave %d)",
                        coop_name.c_str(), coop.vault, coop.best_wave);
            }
        };
        // Its first battle fixes its rules, for the host too (owner, design/coop_saves.md).
        const auto lock_coop = [&]() {
            if (!coop.stamp.rules_locked) {
                coop.stamp.rules_locked = true;
                mp.rules_locked = true;
                keep_coop();
            }
        };
        // The host writes a save as it changes (with no game directory, a test's, it stays here).
        // Written stamped with now, and its copy here too (SAVE's list shows when it was last
        // played).
        const auto write_host_save = [&](MpSave& s) {
            s.stamp.version = WOF_BUILD;
            s.stamp.saved = game::now_stamp();
            if (game_dir && game_dir->ok()) {
                (void)game_dir->write_file(pilots_dir() + mp_save_file(s.key), to_mp_save(s));
            }
        };
        const auto load_host_saves = [&]() {
            host_saves.clear();
            if (!game_dir || !game_dir->ok()) {
                return;
            }
            for (const game::GameDir::MpSaveFile& f : game_dir->read_mp_saves(pilots_dir())) {
                MpSave s;
                std::string errors;
                const bool keyed = from_mp_save(f.text, s, errors, tuning.rules.price);
                if (!errors.empty()) { // kept as read, and a copy of it as it was (as slots)
                    game_dir->keep_bad_mp_save(pilots_dir(), f.file);
                    SDL_Log("pilots: %s has problems (a copy is kept as %s.bad):\n%s",
                            f.file.c_str(), f.file.c_str(), errors.c_str());
                }
                if (keyed) {
                    host_saves.push_back(std::move(s));
                }
            }
        };
        // Whose save a player's is (owner, 2026-12-12): by their key; a lost key's by the same name
        // from the same IP, handed to the new key; else a new one, as a new slot starts.
        const auto save_for = [&](const std::string& name, const PublicKey& key,
                                  const std::string& ip, Nation home) {
            const SaveMatch m = match_save(host_saves, name, key, ip);
            if (m.index < 0) {
                MpSave s;
                s.pilot = name;
                s.key = key;
                s.ip = ip;
                s.nation = home;
                // A file by that key that couldn't be read at all is kept aside, never written
                // over unseen.
                if (game_dir && game_dir->has_mp_save(pilots_dir(), mp_save_file(key))) {
                    game_dir->keep_bad_mp_save(pilots_dir(), mp_save_file(key));
                }
                host_saves.push_back(std::move(s));
                write_host_save(host_saves.back());
                return static_cast<int>(host_saves.size()) - 1;
            }
            MpSave& s = host_saves[static_cast<std::size_t>(m.index)];
            if (m.rekey && game_dir && game_dir->ok()) {
                (void)game_dir->remove_mp_save(pilots_dir(),
                                               mp_save_file(s.key)); // it moves to the new key
            }
            s.key = key;
            s.pilot = name;
            s.ip = ip;
            write_host_save(s);
            return m.index;
        };
        // Your own plane changed (a Hangar's, the battle's start): the dashboard's nation, the
        // escort and the bomb sight follow it (while the Hangar shows, its nation comes back with
        // you).
        const auto own_plane = [&](const Fit& fit) {
            player_type = fit.type;
            player_fits = fit.outfit;
            marker = fit.outfit.at(FitPart::Sight) >= 1;
            (mp_hangar ? nation_kept : nation) = plane_type(fit.type).nation;
        };
        // A seat's plane, for its next take-off, on every game: never one flying now. Its paint
        // goes on now unless it's a wreck (down: on at its take-off, host_ticked).
        const auto fit_seat = [&](int s, const Fit& fit, Look look) {
            const auto i = static_cast<std::size_t>(s);
            if (i >= tuning.rules.fits.size() || i >= world.bodies.size() ||
                i >= world.seats.size()) {
                return;
            }
            const bool wreck = world.seats[i].state == SeatState::Down;
            if (tuning.rules.fits[i] == fit && (wreck || world.bodies[i].look == look)) {
                return;
            }
            tuning.rules.set_fit(i, fit);
            if (!wreck) {
                world.bodies[i].look = look; // (a body at base, or parked: its paint flies out)
            }
            host_link.send_fit(s, fit);
            sprites.queue(plane_type(fit.type).model, look);
            if (s == 0) {
                own_plane(fit);
            }
        };
        // The bots copying seat `s`'s plane take its new one (#361 step 3): in the lobby at once,
        // in a battle at their next take-off (owner), always in the plain look.
        const auto bots_follow = [&](int s, const Fit& fit) {
            Lobby& l = host_link.lobby();
            for (std::size_t b = 0; b < l.seats.size() && b < bot_fit.size(); ++b) {
                if (!l.seats[b].bot || l.seats[b].setup.copies != s) {
                    continue;
                }
                bot_fit[b] = fit;
                l.seats[b].plane = fit.type;
                if (host_link.in_game() && b < world.seats.size() && world.seats[b].bot &&
                    b < due_fit.size()) {
                    if (world.seats[b].state == SeatState::Flying) {
                        due_fit[b] = fit;
                    } else {
                        fit_seat(static_cast<int>(b), fit, Look::Plain);
                    }
                }
            }
        };
        // A seat's save changed (its Hangar, a landing, a look earned): its plane in the lobby, or
        // for its next take-off; and its player told (the host's own: its copy). `refused`: the
        // answer to a Hangar change the host refused, so their Hangar says INSUFFICIENT FUNDS.
        const auto seat_save_changed = [&](int s, bool refused = false) {
            const auto i = static_cast<std::size_t>(s);
            if (i >= seat_save.size() || seat_save[i] < 0) {
                return;
            }
            const MpSave& save = host_saves[static_cast<std::size_t>(seat_save[i])];
            const Fit fit = save_fit(save.progress, save.nation);
            Lobby& l = host_link.lobby();
            if (i < l.seats.size() && l.seats[i].taken) {
                l.seats[i].plane = fit.type;
            }
            bots_follow(s, fit); // (#361 step 3)
            if (host_link.in_game() && i < world.seats.size()) {
                if (world.seats[i].state == SeatState::Flying) {
                    due_fit[i] = fit; // its next take-off
                } else {
                    fit_seat(s, fit, save_look(save.progress, save.nation));
                }
            }
            if (s == 0) {
                if (my_save_known) {
                    new_looks(progress_from(my_save.progress), save.progress);
                }
                my_save = text_of(save);
                my_save_known = true;
                refused_s = refused ? kRefusedShowS : refused_s;
            } else {
                SaveText t = text_of(save);
                t.change = i < seat_change.size() ? seat_change[i] : 0; // the last it took
                t.refused = refused;
                host_link.send_save(s, t);
            }
        };
        // The vault changed (Banks Shared: a landing, a purchase): kept in the co-op save, and
        // every player's copy sent again with it (each with the last change it took, so a Hangar
        // showing takes it); the host's own Hangar takes its copy next frame.
        const auto send_vault = [&]() {
            keep_coop();
            for (std::size_t i = 0; i < seat_save.size(); ++i) {
                if (seat_save[i] < 0) {
                    continue;
                }
                SaveText t = text_of(host_saves[static_cast<std::size_t>(seat_save[i])]);
                if (i == 0) {
                    my_save = t;
                    my_save_known = true;
                    host_vault_moved = true;
                } else {
                    t.change = i < seat_change.size() ? seat_change[i] : 0;
                    host_link.send_save(static_cast<int>(i), t);
                }
            }
        };
        // A Hangar's changes (a player's, or the host's own): what the save may have is kept
        // (core/mp_files.hpp, hangar_change; under Banks Shared paid from the vault), and the
        // player is told what it is now.
        const auto save_change = [&](int s, const SaveText& wanted) {
            const auto i = static_cast<std::size_t>(s);
            if (i >= seat_save.size() || seat_save[i] < 0) {
                return;
            }
            MpSave& save = host_saves[static_cast<std::size_t>(seat_save[i])];
            if (seat_change.size() <= i) {
                seat_change.resize(i + 1, 0);
            }
            seat_change[i] = wanted.change; // answered below, taken or not
            const Progress was = save.progress;
            const Nation was_nation = save.nation;
            const int vault_was = coop.vault;
            const Progress want = progress_from(wanted.progress);
            const bool shared = banks_shared();
            bool refused = false;
            if (shared
                    ? hangar_change_from_vault(save.progress, want, tuning.rules.price,
                                               tuning.rules.weapon, coop.vault)
                    : hangar_change(save.progress, want, tuning.rules.price, tuning.rules.weapon)) {
                save.nation = wanted.nation;
                if (!(save.progress == was) || save.nation != was_nation) {
                    write_host_save(save); // (nothing new: nothing written)
                }
            } else {
                SDL_Log(
                    "multiplayer: %s's Hangar changes didn't check out: the save stays as it was",
                    save.pilot.c_str());
                refused = true; // (from a game as made: the points or vault were spent first)
            }
            seat_save_changed(s, refused);
            if (coop.vault != vault_was) {
                send_vault(); // everyone's tabs show what's left
            }
        };
        // A player in: their save found (or made), and sent them.
        const auto seat_joined = [&](int s, const std::string& name, const PublicKey& key,
                                     const std::string& ip, Nation home) {
            const auto i = static_cast<std::size_t>(s);
            if (seat_save.size() <= i) {
                seat_save.resize(i + 1, -1);
                due_fit.resize(i + 1);
            }
            if (i < seat_change.size()) {
                seat_change[i] = 0; // a new pilot's game counts its own changes from 1
            }
            // A plane due to the seat for its last pilot's next take-off (a bot's whose seat they
            // took, say, #361 step 3C) isn't theirs.
            if (i < due_fit.size()) {
                due_fit[i].reset();
            }
            const std::size_t had = host_saves.size();
            seat_save[i] = save_for(name, key, ip, home);
            if (seat_new_save.size() <= i) {
                seat_new_save.resize(i + 1, false);
            }
            seat_new_save[i] = host_saves.size() > had; // a new pilot here (SAVE is for them)
            seat_save_changed(s);
            // A bot with their name takes another (owner): names are compared without case.
            const Lobby& l = host_link.lobby();
            for (std::size_t b = 0; b < l.seats.size(); ++b) {
                if (l.seats[b].bot && same_name(l.seats[b].name, name)) {
                    const std::string fresh = draw_callsign(host_link.names(), callsign_rng);
                    host_link.rename_bot(static_cast<int>(b), fresh);
                    if (mp.page == MpPage::BotPanel && mp.bot_seat == static_cast<int>(b)) {
                        mp.bot_name = fresh;
                    }
                }
            }
        };
        // --- Bots (#361 step 3; design/bots_and_rules.md, Bots), the host's ---
        // The plane a bot copying seat `s` flies: that player's, from their save (the host's
        // plane, before a save is found).
        const auto copied_fit = [&](int s) -> Fit {
            const auto i = static_cast<std::size_t>(s);
            if (s >= 0 && i < seat_save.size() && seat_save[i] >= 0) {
                const MpSave& save = host_saves[static_cast<std::size_t>(seat_save[i])];
                return save_fit(save.progress, save.nation);
            }
            const Lobby& l = host_link.lobby();
            return Fit{s >= 0 && i < l.seats.size() && l.seats[i].taken ? l.seats[i].plane
                                                                        : l.seats[0].plane,
                       Outfit{}};
        };
        // The player in seat `s` left: the bots copying them keep the plane they last copied, and
        // a wingman among them hunts (owner, in the lobby as in a battle, 2026-12-16).
        const auto lose = [](BotSetup& setup) {
            setup.copies = -1;
            if (flies_wing(setup.behaviour)) {
                setup.behaviour = BotBehaviour::Hunter;
            }
        };
        const auto bots_lose = [&](int s) {
            Lobby& l = host_link.lobby();
            for (std::size_t b = 0; b < l.seats.size(); ++b) {
                // A benched bot too (its seat a player's now, #361 step 3C): kept for its return.
                if (BotSetup* benched = host_link.benched_setup(static_cast<int>(b));
                    benched != nullptr && benched->copies == s) {
                    lose(*benched);
                }
                BotSetup& setup = l.seats[b].setup;
                if (!l.seats[b].bot || setup.copies != s) {
                    continue;
                }
                lose(setup);
                if (b < world.seats.size() && world.seats[b].bot && host_link.in_game()) {
                    world.seats[b].setup = setup;
                }
            }
            // The panel open on a bot (new or not) with that player picked, saved or not: the
            // same, its other changes kept. It keeps the plane it has (a new one: theirs).
            if (mp.page == MpPage::BotPanel && mp.bot_setup.copies == s) {
                lose(mp.bot_setup);
                const auto b = static_cast<std::size_t>(mp.bot_seat);
                if (mp.bot_new) {
                    if (b < bot_fit.size()) {
                        bot_fit[b] = copied_fit(s); // (their save, still known by the seat)
                    }
                    mp.bot_plane = copied_fit(s).type;
                } else if (b < l.seats.size()) {
                    mp.bot_plane = l.seats[b].plane;
                }
            }
        };
        // A bot back in its seat, its player gone (#361 step 3C; HostLink::take_returned): no
        // save of anyone's goes with the seat; a copied player gone meanwhile is lost to it (the
        // plane it kept, a wingman hunting); its plane its own again, plain; and a callsign a
        // player has taken meanwhile drawn anew.
        const auto bot_returned = [&](int s) {
            const auto i = static_cast<std::size_t>(s);
            Lobby& l = host_link.lobby();
            if (i >= l.seats.size() || !l.seats[i].bot) {
                return;
            }
            if (i < seat_save.size()) {
                seat_save[i] = -1;
            }
            if (i < due_fit.size()) {
                due_fit[i].reset();
            }
            if (i < seat_new_save.size()) {
                seat_new_save[i] = false;
            }
            BotSetup& setup = l.seats[i].setup;
            const auto c = static_cast<std::size_t>(setup.copies);
            if (setup.copies >= 0 && (c >= l.seats.size() || !l.seats[c].taken || l.seats[c].bot)) {
                lose(setup);
            } else if (setup.copies >= 0 && i < bot_fit.size()) {
                bot_fit[i] = copied_fit(setup.copies); // their plane as it is now
            }
            const bool in_battle =
                host_link.in_game() && i < world.seats.size() && world.seats[i].bot;
            if (in_battle) {
                world.seats[i].setup = setup;
                world.bodies[i].look = Look::Plain; // (never its seat's last pilot's paint)
            }
            if (i < bot_fit.size()) {
                l.seats[i].plane = bot_fit[i].type;
                if (in_battle) {
                    if (world.seats[i].state == SeatState::Flying && i < due_fit.size()) {
                        due_fit[i] = bot_fit[i]; // (its plane carries on: its own at its next)
                    } else {
                        fit_seat(s, bot_fit[i], Look::Plain);
                    }
                }
            }
            for (std::size_t o = 0; o < l.seats.size(); ++o) {
                if (o != i && l.seats[o].taken && same_name(l.seats[o].name, l.seats[i].name)) {
                    host_link.rename_bot(s, draw_callsign(host_link.names(), callsign_rng));
                    break;
                }
            }
        };
        // What the panel's setup flies: its copied player's plane, or the one it kept.
        const auto bot_plane_of = [&](const BotSetup& setup, int seat) -> Fit {
            if (setup.copies >= 0) {
                return copied_fit(setup.copies);
            }
            const auto b = static_cast<std::size_t>(seat);
            return b < bot_fit.size() ? bot_fit[b] : copied_fit(0);
        };
        // The panel's choices (MpAction::BotNew .. BotRemove): for seat mp.bot_seat.
        const auto bot_act = [&](MpAction a) {
            if (!mp_host) {
                return;
            }
            const int seat = mp.bot_seat;
            const auto b = static_cast<std::size_t>(seat);
            if (bot_fit.size() < host_link.lobby().seats.size()) {
                bot_fit.resize(host_link.lobby().seats.size(), copied_fit(0));
            }
            // A pick of a seat with no player in it (they've just left) is theirs no more.
            if (a == MpAction::BotAdd || a == MpAction::BotChange) {
                const Lobby& l = host_link.lobby();
                const auto c = static_cast<std::size_t>(mp.bot_setup.copies);
                if (mp.bot_setup.copies >= 0 &&
                    (c >= l.seats.size() || !l.seats[c].taken || l.seats[c].bot)) {
                    lose(mp.bot_setup);
                }
            }
            switch (a) {
            case MpAction::BotNew: // a callsign none in the game has (owner)
                mp.bot_name = draw_callsign(host_link.names(), callsign_rng);
                mp.bot_plane = copied_fit(mp.bot_setup.copies).type;
                break;
            case MpAction::BotOpen:
                if (b < host_link.lobby().seats.size()) {
                    const LobbySeat& l = host_link.lobby().seats[b];
                    mp.bot_name = l.name;
                    mp.bot_setup = l.setup;
                    mp.bot_plane = l.plane;
                }
                break;
            case MpAction::BotAdd: {
                if (b >= bot_fit.size()) {
                    break;
                }
                // (A player may have come in meanwhile with the name drawn.)
                const std::vector<std::string>& names = host_link.names();
                if (std::any_of(names.begin(), names.end(),
                                [&](const std::string& n) { return same_name(n, mp.bot_name); })) {
                    mp.bot_name = draw_callsign(names, callsign_rng);
                }
                const Fit fit = bot_plane_of(mp.bot_setup, seat);
                if (host_link.add_bot(seat, mp.bot_name, fit.type, mp.bot_setup)) {
                    bot_fit[b] = fit;
                    // No save of anyone's goes with the seat (a player's who left it, say).
                    if (b < seat_save.size()) {
                        seat_save[b] = -1;
                    }
                    if (b < due_fit.size()) {
                        due_fit[b].reset();
                    }
                    if (b < seat_new_save.size()) {
                        seat_new_save[b] = false;
                    }
                    SDL_Log("multiplayer: bot %s in seat %d", mp.bot_name.c_str(), seat);
                }
                break;
            }
            case MpAction::BotChange:
                if (b < bot_fit.size()) {
                    const Fit fit = bot_plane_of(mp.bot_setup, seat);
                    if (host_link.change_bot(seat, mp.bot_setup, fit.type)) {
                        bot_fit[b] = fit;
                    }
                }
                break;
            case MpAction::BotRemove:
                if (host_link.remove_bot(seat)) {
                    SDL_Log("multiplayer: bot in seat %d removed", seat);
                }
                break;
            default:
                break;
            }
        };
        // After each of the host's battle ticks: landings banked into their players' saves (as
        // singleplayer slots are), the paint looks earned (singleplayer's goals, owner 2026-12-13),
        // and the seats out of the air given the planes their Hangars picked.
        const auto host_ticked = [&]() {
            if (waves_from.size() < world.seats.size()) {
                waves_from.resize(world.seats.size(), 0);
            }
            for (const Event& ev : world.events) {
                if (ev.kind == EventKind::WaveCleared) {
                    battle_cleared = std::max(battle_cleared, ev.who);
                    if (ev.who > coop.best_wave) { // the co-op save's best (owner)
                        coop.best_wave = ev.who;
                        keep_coop();
                    }
                } else if (ev.kind == EventKind::SeatTookOff && ev.who >= 0 &&
                           static_cast<std::size_t>(ev.who) < waves_from.size()) {
                    const auto i = static_cast<std::size_t>(ev.who);
                    // A late joiner's Tour counts from their take-off (owner, 2026-12-13).
                    if (static_cast<TakeOff>(std::lround(ev.damage)) == TakeOff::Join) {
                        waves_from[i] = battle_cleared;
                    }
                    // Its paint on, if a wreck's kept it off (fit_seat); a bot's plain, whoever's
                    // paint its seat's last plane wore (#361 step 3C).
                    if (i < seat_save.size() && seat_save[i] >= 0) {
                        const MpSave& save = host_saves[static_cast<std::size_t>(seat_save[i])];
                        world.bodies[i].look = save_look(save.progress, save.nation);
                    } else if (i < world.seats.size() && world.seats[i].bot) {
                        world.bodies[i].look = Look::Plain;
                    }
                }
            }
            // Under Banks Shared the landings bank into the co-op save's vault (owner).
            const int vault_was = coop.vault;
            int* const vault = banks_shared() ? &coop.vault : nullptr;
            for (std::size_t i = 0; i < seat_save.size() && i < world.seats.size(); ++i) {
                if (seat_save[i] < 0) {
                    continue;
                }
                MpSave& save = host_saves[static_cast<std::size_t>(seat_save[i])];
                if (seat_save_tick(save.progress, world, static_cast<int>(i),
                                   battle_cleared - waves_from[i], vault)) {
                    write_host_save(save);
                    seat_save_changed(static_cast<int>(i));
                }
                if (due_fit[i] && world.seats[i].state != SeatState::Flying) {
                    fit_seat(static_cast<int>(i), *due_fit[i],
                             save_look(save.progress, save.nation));
                    due_fit[i].reset();
                }
            }
            // A bot's new plane (its player's, bots_follow), once it's off the air (#361 step 3).
            for (std::size_t i = 0; i < due_fit.size() && i < world.seats.size(); ++i) {
                if (world.seats[i].bot && due_fit[i] && world.seats[i].state != SeatState::Flying) {
                    fit_seat(static_cast<int>(i), *due_fit[i], Look::Plain);
                    due_fit[i].reset();
                }
            }
            if (coop.vault != vault_was) {
                send_vault(); // everyone's tabs show it
            }
        };
        // The Hangar on your multiplayer save (owner, 2026-12-12/13): the lobby's HANGAR, the base
        // panel's Hangar row, or a late joiner's first stop. Singleplayer's progress is set aside
        // while it shows. Each change goes to the host as it's made (at base the clock runs on, and
        // you take off with what you've picked); the host checks it (core/mp_files.hpp).
        // The host's copy came back other than the Hangar's (a change it refused, a landing's
        // points that hadn't reached it yet): the Hangar showing takes it, on the same row.
        const auto mp_hangar_resync = [&]() {
            if (!mp_hangar) {
                return;
            }
            const Nation was_nation = nation;
            const Hangar was = hangar;
            const Progress fresh = progress_from(my_save.progress);
            save_sent = my_save;
            // Only the figure moved (a landing, a teammate's purchase from the vault): taken as it
            // is, the Hangar left as it was (a purchase waiting on its second press too).
            Progress figures_aside = fresh;
            for (std::size_t k = 0; k < figures_aside.nations.size(); ++k) {
                figures_aside.nations[k].points = progress.nations[k].points;
            }
            if (my_save.nation == nation && figures_aside == progress) {
                progress = fresh;
                hangar.vault = banks_shared();
                return;
            }
            progress = fresh;
            nation = my_save.nation;
            hangar = open_hangar(my_progress());
            hangar.multiplayer = true;
            hangar.vault = banks_shared(); // VAULT for POINTS (Banks Shared)
            if (nation == was_nation) {    // the same tab: the same page, plane and row
                hangar.page = was.page;
                hangar.step = was.step;
                hangar.row = was.row;
            }
            // A plane the host didn't let it buy (the vault spent first): its fitting screen,
            // opened on buying it, closed.
            if (fitting &&
                (nation != was_nation ||
                 !my_progress().planes[static_cast<std::size_t>(fitting->line_step)].owned)) {
                fitting.reset();
            }
        };
        const auto send_mp_save = [&]() {
            if (!mp_hangar) {
                return;
            }
            if (hangar.vault) {
                (void)even_vault(progress); // a purchase on one tab spends the vault on them all
            }
            const SaveText t{nation, to_progress(progress), ++changes_sent};
            save_sent = t;
            if (mp_host) {
                save_change(0, t);
                if (!same_save(my_save, save_sent)) {
                    mp_hangar_resync(); // its own check refused some of it
                }
            } else if (mp_join) {
                join_link.send_save_change(t);
                my_save = t; // as sent: the host answers with its own
            }
        };
        const auto open_mp_hangar = [&](MpHangarFrom from) {
            if (!my_save_known || mp_hangar) {
                return;
            }
            sp_progress_kept = progress;
            nation_kept = nation;
            progress = progress_from(my_save.progress);
            nation = my_save.nation;
            hangar = open_hangar(my_progress());
            hangar.multiplayer = true;
            hangar.vault = banks_shared(); // VAULT for POINTS (Banks Shared)
            training_hangar = false;
            save_sent = my_save; // what it shows (a copy unlike it is the host's word)
            in_hangar = true;
            mp_hangar = true;
            mp_hangar_from = from;
            at_front = false;
            menu.page = MenuPage::Closed;
        };
        // DONE, Esc, the battle's start, the take-off at base, the battle's end: closed, its
        // changes sent, singleplayer's progress back. `to_battle`: a late joiner's DONE (off at the
        // wave's clear); not when the battle it was for is over.
        const auto close_mp_hangar = [&](bool to_battle = true) {
            if (!mp_hangar) {
                return;
            }
            send_mp_save();
            fitting.reset();
            refused_s = 0.0f; // INSUFFICIENT FUNDS is the Hangar's own
            in_showcase = false;
            showcase_art.clear();
            progress = sp_progress_kept;
            nation = nation_kept;
            in_hangar = false;
            mp_hangar = false;
            if (mp_hangar_from == MpHangarFrom::Lobby) {
                at_front = true;
            } else if (mp_hangar_from == MpHangarFrom::Joining && mp_join && to_battle) {
                join_link.request(Request::HangarDone); // to the battle, at the wave's clear
            }
            // A key held as it closed (the take-off at 0 can come mid-press) isn't a flight key
            // until it's let go.
            const bool* held = SDL_GetKeyboardState(nullptr);
            for (const SDL_Scancode k :
                 {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER, SDL_SCANCODE_SPACE}) {
                if (held != nullptr && held[k]) {
                    closed_by = static_cast<int>(k);
                }
            }
        };
        // Who may come in, once their key checks out (#338 PR 7): the IP list, then the name rule.
        // The host's own PC is always let in by the whitelist.
        const auto admit = [&](const net::PeerInfo& p) -> std::optional<RefuseReason> {
            const bool own = p.ip == "127.0.0.1" || (!lan_address.empty() && p.ip == lan_address);
            if (const auto why =
                    list_refuses(mp_id.lists, mp.settings.whitelist, p.key, p.ip, own)) {
                return why;
            }
            if (name_refused(host_saves, p.name, p.key, p.ip)) {
                return RefuseReason::Name;
            }
            return std::nullopt;
        };
        // Whom a status question (a saved server's, the LAN list's) is answered from (#388):
        // anyone, the internet too, but those the IP list keeps out; the host's own PC always.
        const auto answers = [&](std::string_view ip) {
            const bool own = ip == "127.0.0.1" || (!lan_address.empty() && ip == lan_address);
            return status_answered(mp_id.lists, mp.settings.whitelist, ip, own);
        };
        // Host setup's OPEN LOBBY (or --host --lobby): the game opens, the host in seat 0.
        const auto host_lobby = [&]() {
            if (!start_net()) {
                mp_notice(mp, "CAN'T HOST", "THE NETWORK DIDN'T START", "", MpPage::Host);
                return;
            }
            if (lan_address.empty()) {
                lan_address = net::local_address(); // (the whitelist lets this PC in)
            }
            // The saves kept here, and the host's own (by its key, as anyone's).
            load_host_saves();
            const net::KeyPair keys = host_keys();
            seat_save.assign(static_cast<std::size_t>(mp.settings.max_players), -1);
            due_fit.assign(static_cast<std::size_t>(mp.settings.max_players), std::nullopt);
            seat_save[0] = save_for(mp.pilot, keys.public_key, "", settings.nation);
            const MpSave& own = host_saves[static_cast<std::size_t>(seat_save[0])];
            const PlaneId plane = save_fit(own.progress, own.nation).type;
            my_save = text_of(own);
            my_save_known = true;
            net::HostOptions o;
            o.port = static_cast<std::uint16_t>(mp.settings.port);
            o.max_players = mp.settings.max_players;
            o.version = WOF_BUILD;
            o.password = mp.settings.password;
            o.name = mp.pilot;
            o.save = coop_name; // its status answer shows it (owner)
            o.mode = static_cast<std::uint8_t>(mp.settings.mode);
            o.timeout_ms = timeout_ms();
            o.tuning = to_tuning(tuning);
            o.keys = keys;
            o.admit = admit;     // the IP list and the name rule (#338 PR 7)
            o.answers = answers; // and who hears its status (#388)
            o.ping_limit_ms = mp.settings.ping_limit_ms;
            if (!host_link.open(o, open_lobby(mp.settings, mp.pilot, plane))) {
                SDL_Log("multiplayer: can't host on port %d", mp.settings.port);
                mp_notice(mp, "CAN'T HOST",
                          format("PORT %d IS IN USE, OR BLOCKED", mp.settings.port),
                          "Try another port.", MpPage::Host);
                // Not hosting after all: nothing of its saves stays about.
                host_saves.clear();
                seat_save.clear();
                due_fit.clear();
                my_save_known = false;
                return;
            }
            SDL_Log("multiplayer: hosting as %s on port %u, %d seats", mp.pilot.c_str(),
                    static_cast<unsigned>(host_link.port()), mp.settings.max_players);
            keep_singleplayer();
            player_type = plane;
            mp_host = true;
            pilot_name = mp.pilot;
            // No bots yet: the host fills seats with them in the lobby (#361 step 3; a co-op save
            // keeps none, owner). --bots fills every free seat now.
            bot_fit.assign(static_cast<std::size_t>(mp.settings.max_players), Fit{plane, Outfit{}});
            for (int s = 1; opts.bots && s < mp.settings.max_players; ++s) {
                BotSetup setup = opts.bot;
                setup.copies = 0;
                if (host_link.add_bot(s, draw_callsign(host_link.names(), callsign_rng), plane,
                                      setup)) {
                    bot_fit[static_cast<std::size_t>(s)] = copied_fit(0);
                }
            }
            seat_names = host_link.names();
            mp_to_lobby(mp);
            if (opts.ready) {
                lobby_ready(host_link.lobby(), 0, true);
            }
        };
        // Joining a game: the joining screen waits for the host's answer.
        // A join to `address` (`at`: where its host name was found, so the join doesn't wait on
        // DNS; #388).
        const auto join_game = [&](const std::string& address, const std::string& password,
                                   const std::optional<net::Address>& at = std::nullopt) {
            const std::optional<net::Address> to = at ? at : net::parse_address(address);
            if (!to) {
                mp_notice(mp, "CAN'T JOIN", "NOT AN ADDRESS: " + address, "", MpPage::Join);
                return;
            }
            if (!start_net()) {
                mp_notice(mp, "CAN'T JOIN", "THE NETWORK DIDN'T START", "", MpPage::Join);
                return;
            }
            if (!mp_known) { // from the command line, with no multiplayer.txt: a key for now
                mp_id.seed = net::random_bytes();
            }
            const net::Player me{mp.pilot, net::key_pair(mp_id.seed)};
            if (!join_link.join(*to, me, WOF_BUILD, password, timeout_ms())) {
                mp_notice(mp, "CAN'T JOIN", "CAN'T REACH " + address, "", MpPage::Join);
                return;
            }
            SDL_Log("multiplayer: joining %s:%u as %s", to->host.c_str(),
                    static_cast<unsigned>(to->port), mp.pilot.c_str());
            keep_singleplayer();
            mp_join = true;
            joined = false;
            pilot_name = mp.pilot;
            mp_joining(mp, address, mp.page == MpPage::Joining ? mp.joining_host : "");
        };
        // The battle starts: the countdown ran out, or the host's Start. Everyone in the lobby
        // takes off in formation, in seat order.
        const auto start_battle = [&]() {
            close_mp_hangar(); // the host's own, if it's open: its changes go in first
            const Lobby& l = host_link.lobby();
            mp_seats = static_cast<int>(l.seats.size());
            mp_occupied = lobby_taken(l);
            mp_rules = l.settings.rules;                         // the lobby's GAME RULES (#361)
            mp_enemy = ticked_nations(l.settings.rules).front(); // the waves' own (raids, flak)
            lock_coop(); // its first battle fixes its rules (owner)
            // Each seat's plane, fits and paint from its player's save; a bot's its copied
            // player's as they stand now (or the one it kept), plain (#361 step 3).
            mp_fits.assign(static_cast<std::size_t>(mp_seats), Fit{l.seats[0].plane, Outfit{}});
            mp_looks.assign(static_cast<std::size_t>(mp_seats), Look::Plain);
            for (std::size_t s = 0; s < mp_fits.size() && s < seat_save.size(); ++s) {
                if (s < l.seats.size() && l.seats[s].taken && l.seats[s].bot) {
                    if (bot_fit.size() <= s) {
                        bot_fit.resize(s + 1, mp_fits[s]);
                    }
                    bot_fit[s] = bot_plane_of(l.seats[s].setup, static_cast<int>(s));
                    mp_fits[s] = bot_fit[s];
                } else if (seat_save[s] >= 0) {
                    const MpSave& save = host_saves[static_cast<std::size_t>(seat_save[s])];
                    mp_fits[s] = save_fit(save.progress, save.nation);
                    mp_looks[s] = save_look(save.progress, save.nation);
                }
                due_fit[s].reset();
            }
            battle_cleared = 0;
            waves_from.assign(static_cast<std::size_t>(mp_seats), 0);
            own_plane(mp_fits[0]); // the dashboard, escort and bomb sight follow it
            new_run();
            for (std::size_t s = 0; s < mp_looks.size() && s < world.bodies.size(); ++s) {
                world.bodies[s].look = mp_looks[s];
                sprites.queue(plane_type(mp_fits[s].type).model, mp_looks[s]);
            }
            // The bots, each in its seat, flown here (core/bot_ai.hpp).
            for (std::size_t s = 0; s < l.seats.size() && s < world.seats.size(); ++s) {
                if (l.seats[s].taken && l.seats[s].bot) {
                    seat_bot(world, tuning.rules, static_cast<int>(s), l.seats[s].setup);
                }
            }
            // The game rules (#361): the lobby's GAME RULES; new_run placed the waves and flak for
            // them.
            GameStart g;
            g.seed = seed;
            g.enemy = enemy_nation;
            g.occupied = mp_occupied | 1u;
            g.rules = world.match.rules;
            g.opening = intro.co_op && !intro_live(intro); // everyone in it opens together
            g.fits = tuning.rules.fits;
            host_link.start(world, g);
            SDL_Log("multiplayer: the battle starts, %d in it", lobby_count(l));
            mp_battle_started(mp); // the leave prompt, if it's open, closes unanswered (#377)
            at_front = false;
            watching = -1;
            base_row = kMpBaseTakeOff;
        };
        // The game's end: BACK TO LOBBY (each on their own, owner 2026-12-13).
        const auto back_to_lobby = [&]() {
            at_front = true;
            in_mp = true;
            mp_to_lobby(mp);
            if (opts.ready) { // a hidden test: Ready again at once
                if (mp_host) {
                    lobby_ready(host_link.lobby(), 0, true);
                } else if (mp_join) {
                    join_link.request(Request::Ready);
                }
            }
        };
        // Out of the game, back to the Multiplayer menu: the lobby's Leave, or the pause menu's
        // Main menu (the host's closes the game for everyone).
        const auto leave_game = [&]() {
            end_network();
            at_front = true;
            in_mp = true;
            mp_to_menu(mp);
        };
        // What the lobby's buttons can do for you now.
        const auto the_lobby = [&]() -> const Lobby* {
            return mp_host                            ? &host_link.lobby()
                   : mp_join && join_link.has_lobby() ? &join_link.lobby()
                                                      : nullptr;
        };
        const auto my_lobby_seat = [&]() { return mp_host ? 0 : join_link.seat(); };
        const auto lobby_view = [&]() {
            LobbyView v = lobby_view_of(mp, the_lobby(), my_lobby_seat(), mp_host);
            const auto lit = static_cast<std::size_t>(v.pilot);
            v.pilot_new_save = v.pilot > 0 && lit < seat_new_save.size() && seat_new_save[lit];
            return v;
        };
        // PLAYERS over the battle, the pause menu under it (the host's, #338 PR 7).
        const auto players_up = [&]() {
            return mp_host && !at_front && mp.page == MpPage::Players;
        };
        // --- The host's powers (#338 PR 7; design/multiplayer.md, The host's powers) ---
        // KICK or BAN on the pilot lit (the lobby's, or PLAYERS'): a ban kept in multiplayer.txt,
        // by their key and IP, before they're sent away.
        const auto send_away = [&](bool ban) {
            const int seat = mp.page == MpPage::Players ? mp.players_seat : mp.lobby_pilot;
            const net::PeerInfo* who = mp_host ? host_link.peer(seat) : nullptr;
            if (who == nullptr) {
                return;
            }
            if (ban) {
                (void)add_entry(mp_id.lists.bans, IpEntry{who->ip, who->name, who->key});
                mp.lists = mp_id.lists;
                save_mp_id();
            }
            SDL_Log("multiplayer: %s %s", who->name.c_str(), ban ? "banned" : "kicked");
            host_link.remove(seat, ban);
            mp.lobby_pilot = -1;
            mp.lobby_in_list = false;
        };
        // Whether save `i` is a pilot's in the game now (other than seat `but`'s).
        const auto save_in_use = [&](int i, std::size_t but) {
            const Lobby& l = host_link.lobby();
            for (std::size_t s = 0; s < seat_save.size() && s < l.seats.size(); ++s) {
                if (s != but && l.seats[s].taken && seat_save[s] == i) {
                    return true;
                }
            }
            return false;
        };
        // SAVE: the saves kept here for the pilot lit (a new save's, owner 2026-12-13), the ones
        // whose pilots are in the game greyed (their own left out).
        const auto save_list = [&]() {
            const auto seat = static_cast<std::size_t>(mp.lobby_pilot);
            const net::PeerInfo* who = mp_host ? host_link.peer(mp.lobby_pilot) : nullptr;
            if (who == nullptr || seat >= seat_save.size() || seat_save[seat] < 0 ||
                seat >= seat_new_save.size() || !seat_new_save[seat]) {
                return;
            }
            give_key = who->key; // the pick goes to them, still them then
            mp.picks.clear();
            mp.pick_saves.clear();
            for (std::size_t i = 0; i < host_saves.size(); ++i) {
                if (static_cast<int>(i) == seat_save[seat]) {
                    continue;
                }
                const bool in_game = save_in_use(static_cast<int>(i), seat);
                const std::string& when = host_saves[i].stamp.saved; // "2026-12-11 14:32"
                mp.picks.push_back({host_saves[i].pilot, host_saves[i].ip,
                                    when.size() >= 10 ? when.substr(5, 5) : when, in_game});
                mp.pick_saves.push_back(static_cast<int>(i));
            }
            const Lobby& l = host_link.lobby();
            mp.pick_title =
                "GIVE " + fit_text(seat < l.seats.size() ? l.seats[seat].name : "", 16) + " A SAVE";
            mp.page = MpPage::GiveSave;
            mp.pick_row = -1;
            mp.pick_top = 0;
            mp_input(mp, MenuInput::Down, lobby_view()); // onto the first that can be given
        };
        // SAVE's pick: that save moves to the lit pilot's key and name, and the new one they came
        // in with goes (core/mp_files.hpp, hand_save).
        const auto give_save = [&]() {
            const auto seat = static_cast<std::size_t>(mp.lobby_pilot);
            const auto row = static_cast<std::size_t>(mp.pick_row);
            // Still the pilot SAVE opened for, still on their new save, and the pick nobody's in
            // the game now (all may have changed while the list showed).
            const net::PeerInfo* who = mp_host ? host_link.peer(mp.lobby_pilot) : nullptr;
            const bool same = who != nullptr && give_key && who->key == *give_key;
            give_key.reset();
            if (!same || seat >= seat_save.size() || seat_save[seat] < 0 ||
                seat >= seat_new_save.size() || !seat_new_save[seat] ||
                row >= mp.pick_saves.size() || save_in_use(mp.pick_saves[row], seat)) {
                SDL_Log("multiplayer: SAVE's pick no longer fits: nothing handed over");
                return;
            }
            const int to = seat_save[seat];
            const int from = mp.pick_saves[row];
            const std::string old_file =
                mp_save_file(host_saves[static_cast<std::size_t>(from)].key);
            const int moved = hand_save(host_saves, from, to);
            if (moved < 0) {
                return;
            }
            for (int& s : seat_save) {
                s = s == to ? moved : s > to ? s - 1 : s;
            }
            if (game_dir && game_dir->ok()) {
                (void)game_dir->remove_mp_save(pilots_dir(),
                                               old_file); // it lives under the new key now
            }
            write_host_save(host_saves[static_cast<std::size_t>(moved)]);
            SDL_Log("multiplayer: a save handed to %s",
                    host_saves[static_cast<std::size_t>(moved)].pilot.c_str());
            seat_new_save[seat] = false;               // theirs now, not a new one
            seat_save_changed(static_cast<int>(seat)); // their plane, and their copy
        };
        // ADD PILOT's list: who has played here, as their saves have them.
        const auto known_pilots = [&]() {
            std::vector<IpEntry> out;
            if (!game_dir || !game_dir->ok()) {
                return out;
            }
            // (Every co-op save's pilots: the IP list is the host's, not a save's. A pilot in
            // several is listed once, as their newest file has them.)
            std::vector<std::string> saved; // by entry: when that file was saved
            for (const SlotInfo& save : game_dir->list_coop()) {
                if (!save.readable) {
                    continue;
                }
                for (const game::GameDir::MpSaveFile& f :
                     game_dir->read_mp_saves(game_dir->coop_pilots(save.name))) {
                    MpSave s;
                    std::string errors;
                    if (!from_mp_save(f.text, s, errors, tuning.rules.price) || !ip_ok(s.ip)) {
                        continue;
                    }
                    const auto seen = std::find_if(out.begin(), out.end(), [&](const IpEntry& e) {
                        return e.key && *e.key == s.key;
                    });
                    if (seen == out.end()) {
                        out.push_back({s.ip, s.pilot, s.key});
                        saved.push_back(s.stamp.saved);
                    } else if (const auto at = static_cast<std::size_t>(seen - out.begin());
                               s.stamp.saved > saved[at]) {
                        *seen = {s.ip, s.pilot, s.key}; // (stamps sort as text: "2026-12-15 20:10")
                        saved[at] = s.stamp.saved;
                    }
                }
            }
            return out;
        };
        const auto toggle_ready = [&]() {
            const bool ready = lobby_view().ready;
            if (mp_host) {
                lobby_ready(host_link.lobby(), 0, !ready);
            } else if (mp_join) {
                join_link.request(ready ? Request::NotReady : Request::Ready);
            }
        };
        // A host name's address (#388): its lookup started if it isn't running or done, and its
        // answer read once it's ready (never waited for).
        const auto look_up = [&](const std::string& host) -> Lookup& {
            Lookup& l = lookups[host];
            if (!l.done && !l.pending.valid()) {
                l.pending = lookup_async(host);
            }
            if (l.pending.valid() &&
                l.pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                l.ip = l.pending.get();
                l.done = true;
                l.fresh = true;
            }
            return l;
        };
        // Join's host names looked up afresh: those done are forgotten; one still waiting is kept,
        // so there's never more than one lookup for a name.
        const auto forget_lookups = [&]() {
            std::erase_if(lookups, [](const auto& entry) { return entry.second.done; });
        };
        // REFRESH: every saved server asked again, at once (#388).
        const auto servers_refresh = [&]() {
            mp_servers_refresh(mp);
            forget_lookups();
            lan_ask_s = 0.0f;
        };
        // JOIN (#388): an IPv4 address joins at once; a host name already found joins its address;
        // else it's looked up first, the joining screen up meanwhile (`join_after`).
        const auto start_join = [&](const std::string& address, const std::string& password) {
            const std::optional<net::Address> to = net::parse_address(address);
            if (!to || ip_ok(to->host) || !start_net()) {
                join_game(address, password); // (which says why it can't, if it can't)
                return;
            }
            Lookup& l = look_up(to->host);
            if (l.done && !l.ip.empty()) {
                join_game(address, password, net::Address{l.ip, to->port});
                return;
            }
            if (l.done) { // not found last time: once more
                l = Lookup{};
                (void)look_up(to->host);
            }
            join_after = JoinAfter{address, password, to->host, to->port};
        };
        // Join's saved servers, from servers.txt (#388); and kept there.
        const auto load_servers = [&]() {
            std::string text;
            std::string errors;
            std::vector<SavedServer> servers;
            if (game_dir && game_dir->ok() && game_dir->read_file(game_dir->servers_path(), text)) {
                servers = from_servers(text, errors);
                if (!errors.empty()) {
                    SDL_Log("servers.txt: %s", errors.c_str());
                }
            }
            mp_set_servers(mp, servers);
        };
        const auto save_servers = [&]() {
            if (game_dir && game_dir->ok()) {
                (void)game_dir->write_file(game_dir->servers_path(),
                                           to_servers(mp_saved_servers(mp)));
            }
        };
        // The title's Multiplayer: the name screen the first time, else the menu.
        const auto open_multiplayer = [&]() {
            load_mp_id();
            mp.pilot = mp_known ? mp_id.name : std::string();
            mp.settings = mp_id.host;
            mp.lists = mp_id.lists;
            mp.address.text = mp_id.address;
            load_servers(); // Join's saved servers (#388)
            mp_open(mp, mp_known);
            in_mp = true;
            if (start_net()) {
                lan_address = net::local_address();
            }
        };
        // The Multiplayer menu's Back: the title, Multiplayer lit.
        const auto leave_multiplayer = [&]() {
            end_network();
            in_mp = false;
            front = Front{FrontPage::Title, kTitleMultiplayer};
            if (!tool_mode && SDL_TextInputActive(window)) {
                SDL_StopTextInput(window); // the name may have been being typed
            }
        };
        // Host game's co-op saves (design/coop_saves.md): the list read again, `lit` lit.
        const auto open_coop = [&](const std::string& lit) {
            mp.coop = open_slot_list(game_dir && game_dir->ok() ? game_dir->list_coop()
                                                                : std::vector<SlotInfo>{},
                                     WOF_BUILD);
            mp.coop.new_base = "Co-op"; // (owner)
            mp.coop.coop = true;
            slot_select(mp.coop, lit);
            if (!game_dir || !game_dir->ok()) {
                mp.coop.notice = "NO GAME DIRECTORY: NOTHING IS KEPT";
            }
        };
        // Hosts a co-op save: read (backed up first if it's from an older version, as a slot is),
        // stamped as played now, its rules the lobby's, on to Host setup. False if it can't be
        // read.
        const auto host_coop = [&](const std::string& name, bool backup) {
            CoopSave read;
            if (game_dir && game_dir->ok()) {
                if ((backup && !game_dir->backup_coop(name)) || !game_dir->load_coop(name, read)) {
                    return false;
                }
                (void)game_dir->save_coop(name, read, WOF_BUILD);
            }
            coop_name = name;
            coop = read;
            mp.settings.rules = coop.stamp.rules;
            mp.settings.save_name = name;
            mp.rules_locked = coop.stamp.rules_locked;
            mp_to_host(mp);
            return true;
        };
        // The list's action, as the slot list's slot_do.
        const auto coop_do = [&](const SlotAction& a) {
            const bool dir = game_dir && game_dir->ok();
            const auto redo = [&](bool ok, const std::string& lit, const char* failed) {
                open_coop(lit);
                if (!ok) {
                    mp.coop.notice = std::string(failed) + " " + a.name;
                }
            };
            switch (a.what) {
            case SlotDo::None:
            case SlotDo::Back:
                return;
            case SlotDo::Play:
                if (!host_coop(a.name, a.backup)) {
                    redo(false, a.name, "CAN'T OPEN");
                }
                return;
            case SlotDo::Create:
                if ((dir && !game_dir->create_coop(a.name, WOF_BUILD)) ||
                    !host_coop(a.name, false)) {
                    redo(false, a.name, "CAN'T MAKE");
                }
                return;
            case SlotDo::Rename: {
                const bool ok = dir && game_dir->rename_coop(a.name, a.to);
                redo(ok, ok ? a.to : a.name, "CAN'T RENAME");
                return;
            }
            case SlotDo::Copy: {
                const bool ok = dir && game_dir->copy_coop(a.name, a.to);
                redo(ok, ok ? a.to : a.name, "CAN'T COPY");
                return;
            }
            case SlotDo::Delete: {
                const bool ok = dir && game_dir->remove_coop(a.name);
                redo(ok, "", "CAN'T DELETE");
                return;
            }
            }
        };
        const auto mp_act = [&](MpAction a) {
            switch (a) {
            case MpAction::Title:
                leave_multiplayer();
                break;
            case MpAction::NameSaved:
                mp_id.name = mp.pilot;
                if (!mp_known) { // the first time: your key, kept with your name
                    mp_id.seed = net::random_bytes();
                    mp_known = true;
                }
                save_mp_id();
                break;
            case MpAction::Options:
                open_options(menu); // its Back comes back here
                break;
            case MpAction::RulesChanged:
                // The host changed a game rule (#361): to the lobby, which clears everyone's Ready
                // and the countdown and goes out to the players; and kept in the co-op save. Once
                // it has flown only the runway's change (design/coop_saves.md), and never during a
                // battle.
                if (coop.stamp.rules_locked) {
                    mp.settings.rules = with_runway(coop.stamp.rules, mp.settings.rules);
                }
                if (mp_host && !lobby_rules(host_link.lobby(), mp.settings.rules)) {
                    mp.settings.rules = coop.stamp.rules;
                    break;
                }
                coop.stamp.rules = mp.settings.rules;
                keep_coop();
                break;
            case MpAction::CoopSaves:
                open_coop(coop_name);
                break;
            case MpAction::CoopSave:
                coop_do(mp.coop_do);
                break;
            case MpAction::HostSaved:
                mp_id.host = mp.settings;
                mp_id.lists = mp.lists; // (the IP list's changes too)
                save_mp_id();
                break;
            case MpAction::OpenLobby:
                host_lobby();
                break;
            case MpAction::Join:
                if (mp.joining_host.empty()) { // typed: remembered for next time
                    mp_id.address = mp.joining;
                    save_mp_id();
                }
                start_join(mp.joining, mp.password.text); // (a host name looked up first)
                break;
            case MpAction::Refresh:
                servers_refresh();
                break;
            case MpAction::ServersSaved: // a saved server added, changed or removed (#388)
                save_servers();
                lan_ask_s = 0.0f; // a new or changed one asked at once
                break;
            case MpAction::CancelJoin:
                join_after.reset(); // (its lookup, if it's still going, is kept for next time)
                end_network();
                break;
            case MpAction::Ready:
                toggle_ready();
                break;
            case MpAction::Start:
                if (mp_host && !host_link.in_game() && lobby_all_ready(host_link.lobby())) {
                    start_battle();
                }
                break;
            case MpAction::Leave:
                leave_game();
                break;
            case MpAction::Hangar: // your multiplayer save's (#338 PR 6b)
                open_mp_hangar(MpHangarFrom::Lobby);
                break;
            case MpAction::Kick:
            case MpAction::Ban:
                send_away(a == MpAction::Ban);
                break;
            case MpAction::SaveList:
                save_list();
                break;
            case MpAction::GiveSave:
                give_save();
                break;
            case MpAction::IpList:
                mp.lists = mp_id.lists;
                mp.known = known_pilots();
                break;
            case MpAction::PlayersBack:
                mp.page = MpPage::Lobby; // the pause menu, still open under it
                break;
            case MpAction::BotNew:
            case MpAction::BotOpen:
            case MpAction::BotAdd:
            case MpAction::BotChange:
            case MpAction::BotRemove:
                bot_act(a); // (#361 step 3)
                break;
            case MpAction::None:
                break;
            }
        };

        new_run();
        // From the command line: the host opens with its battle under way (or with --lobby its
        // lobby); a player's game knocks, on the joining screen.
        if (opts.host && exit_code == 0) {
            load_mp_id();
            if (opts.pilot_name.empty() && mp_known) {
                pilot_name = mp_id.name; // as the menus would
            }
            mp.pilot = pilot_name;
            mp.address.text = mp_id.address;
            mp.settings = mp_id.host;
            mp.settings.max_players = opts.players;
            mp.settings.port = opts.port;
            mp.settings.password = opts.password;
            mp.lists = mp_id.lists;
            // Its co-op save (--coop, "Co-op 1" by default): made if it's new, and opened as Host
            // game's PLAY opens one (an older version's backed up first, a newer one's refused).
            const std::string coop_arg = opts.coop.empty() ? std::string("Co-op 1") : opts.coop;
            coop_name = coop_arg;
            coop = CoopSave{};
            SlotOpen verdict = SlotOpen::Open;
            if (check_slot_name(coop_arg, {}) != NameProblem::None) {
                SDL_Log("--coop: \"%s\" isn't a name a save can have", coop_arg.c_str());
                exit_code = 1;
            } else if (game_dir && game_dir->ok()) {
                if (!game_dir->has_coop(coop_arg)) {
                    (void)game_dir->create_coop(coop_arg, WOF_BUILD);
                }
                CoopSave found;
                if (game_dir->load_coop(coop_arg, found)) {
                    verdict = slot_open(WOF_BUILD, found.stamp.version);
                }
            }
            if (exit_code != 0) {
                // (a name it can't have)
            } else if (verdict == SlotOpen::Block) {
                SDL_Log("--coop: %s is from a newer version", coop_arg.c_str());
                exit_code = 1;
            } else if (!host_coop(coop_arg, verdict == SlotOpen::WarnOlder)) {
                SDL_Log("--coop: can't open %s", coop_arg.c_str());
                exit_code = 1;
            }
            if (exit_code != 0) {
                // (nothing hosted)
            } else if (opts.lobby) {
                at_front = true;
                in_mp = true;
                host_lobby();
                if (!mp_host) {
                    exit_code = 1;
                }
            } else if (!start_net()) {
                exit_code = 1;
            } else {
                keep_singleplayer();
                mp_host = true;
                mp_enemy = enemy_nation;
                {
                    // (--host, no lobby) the co-op save's rules (a new one's: the defaults, owner),
                    // against the run's enemy; the battle starts now, so they're fixed.
                    GameRules g = coop.stamp.rules;
                    if (enemy_bit(enemy_nation) != 0) {
                        g.enemy_nations = enemy_bit(enemy_nation);
                    }
                    mp_rules = g;
                }
                // The saves kept here, and the host's own, as Host setup's game has them: each seat
                // flies its save's plane (joiners' found as they come in).
                load_host_saves();
                const net::KeyPair keys = host_keys();
                seat_save.assign(static_cast<std::size_t>(opts.players), -1);
                due_fit.assign(static_cast<std::size_t>(opts.players), std::nullopt);
                waves_from.assign(static_cast<std::size_t>(opts.players), 0);
                seat_save[0] = save_for(pilot_name, keys.public_key, "", settings.nation);
                const MpSave& own = host_saves[static_cast<std::size_t>(seat_save[0])];
                my_save = text_of(own);
                my_save_known = true;
                mp_fits.assign(static_cast<std::size_t>(opts.players),
                               save_fit(own.progress, own.nation));
                own_plane(mp_fits[0]);
                new_run(); // seats: --players, you in seat 0
                world.bodies[0].look = save_look(own.progress, own.nation);
                GameStart g; // (the game rules are mp_rules', set as new_run made the world)
                g.seed = seed;
                g.enemy = enemy_nation;
                g.occupied = 1;
                g.rules = world.match.rules;
                g.fits = tuning.rules.fits;
                net::HostOptions o;
                o.port = opts.port;
                o.max_players = opts.players;
                o.version = WOF_BUILD;
                o.password = opts.password;
                o.name = pilot_name;
                o.save = coop_name;
                o.timeout_ms = timeout_ms();
                o.tuning = to_tuning(tuning);
                o.keys = keys;       // the key the host's own save is under
                o.admit = admit;     // the IP list and the name rule (#338 PR 7)
                o.answers = answers; // and who hears its status (#388)
                o.ping_limit_ms = mp.settings.ping_limit_ms;
                if (lan_address.empty()) {
                    lan_address = net::local_address(); // (the whitelist lets this PC in)
                }
                if (host_link.open(o, g)) {
                    SDL_Log("multiplayer: hosting as %s on port %u, %d seats", pilot_name.c_str(),
                            static_cast<unsigned>(host_link.port()), opts.players);
                    lock_coop(); // its battle is under way: its rules are fixed (owner)
                    net_notice =
                        format("HOSTING ON PORT %u", static_cast<unsigned>(host_link.port()));
                    net_notice_s = 6.0f;
                    seat_names = host_link.names();
                } else {
                    SDL_Log("multiplayer: can't host on port %u (in use?)",
                            static_cast<unsigned>(opts.port));
                    exit_code = 1;
                }
            }
        } else if (opts.join != nullptr && exit_code == 0) {
            load_mp_id();
            mp.pilot = !opts.pilot_name.empty() ? opts.pilot_name
                       : mp_known               ? mp_id.name
                                                : pilot_name;
            mp.address.text = mp_id.address;
            load_servers();                   // for Join, if the join doesn't work
            mp.password.text = opts.password; // so a wrong one is refused as wrong
            at_front = true;
            in_mp = true;
            mp_joining(mp, opts.join, "");
            join_game(opts.join, opts.password);
            if (!mp_join) {
                SDL_Log("multiplayer: can't reach %s", opts.join);
                exit_code = 1;
            }
        }
        if (training) {
            in_hangar = false;
            menu.training = true;
            if (!prepare_sprites() || !sprites.bake(ModelId::P26)) { // the drones are P-26s
                exit_code = 1;
            }
        }

        bool switch_pressed = false;
        bool next_pressed = false;   // the next-wave key, until a tick takes it
        bool target_pressed = false; // and the next-target key
        bool extinguish_pressed = false;
        bool sos_pressed = false;
        // Pads, and the buttons with a hold (core/controls.hpp). A button down as a menu closes
        // is no flight input until it's let go.
        game::Gamepads pads;
        std::uint32_t pad_prev = 0;
        PadGate pad_gate;
        // The mouse's buttons as keys (#445): the gate between the menus and flight, and the ones
        // pressed in flight this frame.
        PadGate mouse_gate;
        std::uint32_t mouse_new = 0;
        // Whether the pointer is kept in the window, hidden; and, once it's let go, the clicks that
        // wait for it to move: a menu that opens by itself mid-burst takes none unseen.
        bool pointer_kept = false;
        ClickWait clicks_wait;
        std::uint64_t wait_click_ns = 0; // the click that started a key slot's wait
        // Menus by pad, and the game's own repeat for a direction key held (#320): both reach
        // the screens as key presses from kGameKeys, through the same handlers as real keys.
        PadNav pad_menu;
        PadEcho pad_echo;       // the keys Steam types for your pad's presses, which don't count
        bool text_echo = false; // the last key down was one, Space: so is the text it types
        std::optional<PadButton> pad_bound; // what the Controller page last took, till it's let go
        std::uint64_t pad_bound_ns = 0;     // and when it was last held
        bool pad_menu_live = false;         // a menu was showing last frame
        bool pad_last = false;              // the pad was touched after the keyboard and mouse
        std::optional<SDL_JoystickID> offered; // USE THIS PAD? is up, for this one
        std::size_t pad_row_shown = 0;         // the Controller page's Pad row, last synced
        PadCode pad_code;
        PadCode xwing_pad(kPadCodeXwing);
        struct HeldKey {
            SDL_Scancode key = SDL_SCANCODE_UNKNOWN;
            RepeatTimer timer;
            bool fresh = false; // pressed this frame
        } held_key;
        Uint64 nav_at = SDL_GetTicksNS();
        std::array<bool, kActions> tapped{}; // pressed since the last tick
        struct Holds {
            HoldTimer target{.takes_s = kTargetHoldS};
            HoldTimer extinguish;
            HoldTimer sos;
        } holds;
        bool overlay = opts.overlay;
        game::DashboardView dashboard(renderer, base_path != nullptr ? base_path : "");

        FixedStep step(kTickNs, kMaxTicksPerFrame);
        Uint64 last = SDL_GetTicksNS();
        bool running = exit_code == 0;

        // Training's planes: yours, the enemy's, and the drones'.
        const auto training_sprites = [&]() {
            if (!prepare_sprites() || !sprites.bake(ModelId::P26)) {
                exit_code = 1;
                running = false;
            }
            // With their nation on Mixed, any of several nations' planes may come: have each one
            // baking in the background, not first baked when it appears.
            for (const PlaneId id : range_fighters(settings.range, nation)) {
                sprites.queue(plane_type(id).model);
            }
            for (const PlaneId id : range_bombers(settings.range, nation)) {
                sprites.queue(plane_type(id).model);
            }
        };
        const auto start_training = [&]() {
            training = true;
            in_hangar = false;
            menu.training = true;
            new_run();
            training_sprites();
            last = SDL_GetTicksNS();
        };
        const auto open_campaign_hangar = [&]() {
            at_front = false;
            in_hangar = true;
            training_hangar = false;
            hangar = open_hangar(my_progress());
            show_secret();
        };
        const auto open_training_screen = [&]() {
            at_front = false;
            in_hangar = true;
            training_hangar = true;
            // It shows the nation of the plane you practise in.
            nation = plane_type(range_plane(settings.range, nation)).nation;
            enemy_nation = range_enemy(settings.range, nation);
            menu.home = nation;
            hangar = open_training_hangar(nation, settings.range, training_own());
            show_secret();
        };
        // The Hangar (#310, design/paint_unlocks.md): the save's planes and their paint looks.
        const auto open_showcase = [&]() {
            in_showcase = true;
            showcase = wof::open_showcase(progress, nation);
        };
        const auto leave_training = [&]() {
            if (!training) {
                return; // Back from the options before flying: still on the plane screen
            }
            training = false;
            menu = Menu{};
            menu.home = nation;
            menu.test_build = test_build;
            open_training_screen();
        };
        const auto to_title = [&]() {
            at_front = true;
            in_hangar = false;
            training = false;
            menu = Menu{};
            menu.home = nation;
            menu.test_build = test_build;
            // Inside a save, Main menu and Quit come back to its Singleplayer Menu (#310).
            front = inside_save ? single_menu() : Front{};
        };
        // The slot list (design/saves.md), read afresh each time it opens, with `lit` lit (else
        // none: the buttons stay grey until a slot is picked). A shot shows the sample list.
        const auto open_slots = [&](const std::string& lit) {
            const bool can_save = game_dir && game_dir->ok();
            slot_list = shot_mode ? open_slot_list(sample_slots(), kSampleVersion)
                                  : open_slot_list(can_save ? game_dir->list_slots()
                                                            : std::vector<SlotInfo>{},
                                                   WOF_BUILD);
            slot_select(slot_list, lit);
            if (game_dir && !can_save) {
                slot_list.notice = "CAN'T WRITE " + game_dir->root() + ": NOTHING IS SAVED";
            }
        };
        // Plays a slot: backed up first if it's from an older version (nothing is opened if that
        // fails), read, then saved at once, stamped with this version and the time it was opened
        // (its "last played"); on to the campaign's modes.
        const auto play_slot = [&](const std::string& name, bool backup) {
            if (!game_dir || !game_dir->ok()) {
                return;
            }
            Progress loaded;
            SlotStamp stamp;
            if ((backup && !game_dir->backup(name)) ||
                !game_dir->load(name, loaded, tuning.rules.price, &stamp)) {
                open_slots(name);
                slot_list.notice = "CAN'T OPEN " + name;
                return;
            }
            progress = loaded;
            // Its game rules (#361). A slot from before them takes Enemy Aim and Collisions from
            // settings.txt, once (owner): the save just below writes them into it.
            slot_rules = slot_rules_from(stamp, settings.enemy_aim, settings.collisions);
            slot_locked = slot_rules_locked(stamp); // (a slot from before the rules: at once)
            dev_progress();
            slot_name = name;
            save_slot();
            inside_save = true;
            front = single_menu(); // the save chosen: its Singleplayer Menu (#310)
        };
        const auto slot_do = [&](const SlotAction& a) {
            if (!game_dir || !game_dir->ok()) {
                if (a.what == SlotDo::Back) {
                    front_back(front);
                } else if (a.what == SlotDo::Create && game_dir) {
                    // No game directory: the game carries on, with a campaign that isn't saved
                    // (the list says so).
                    progress = Progress{};
                    slot_rules = default_rules(RulesContext{false, false, false, false, false});
                    slot_locked = false;
                    dev_progress();
                    inside_save = true;
                    front = single_menu();
                }
                return; // a shot's list is a picture
            }
            const auto redo = [&](bool ok, const std::string& lit, const char* failed) {
                open_slots(lit);
                if (!ok) {
                    slot_list.notice = std::string(failed) + " " + a.name;
                }
            };
            switch (a.what) {
            case SlotDo::None:
                return;
            case SlotDo::Back:
                front_back(front); // to the title
                return;
            case SlotDo::Play:
                play_slot(a.name, a.backup);
                return;
            case SlotDo::Create:
                // A new slot goes on with an empty campaign at once.
                if (game_dir->create(a.name, WOF_BUILD)) {
                    play_slot(a.name, false);
                } else {
                    redo(false, a.name, "CAN'T MAKE");
                }
                return;
            case SlotDo::Rename: {
                const bool ok = game_dir->rename(a.name, a.to);
                redo(ok, ok ? a.to : a.name, "CAN'T RENAME");
                return;
            }
            case SlotDo::Copy: {
                const bool ok = game_dir->copy(a.name, a.to);
                redo(ok, ok ? a.to : a.name, "CAN'T COPY");
                return;
            }
            case SlotDo::Delete: {
                // Nothing is lit once it's gone; a slot that couldn't be deleted stays lit.
                const bool ok = game_dir->remove(a.name);
                redo(ok, ok ? "" : a.name, "CAN'T DELETE");
                return;
            }
            }
        };
        if (front.page == FrontPage::Slots) {
            // --menu slots (no slot lit, so the buttons are grey), slots-pick (one lit) and the
            // dialogs over its sample list.
            open_slots("");
            const std::string& dialog = opts.slot_dialog;
            if (dialog == "pick" || dialog == "delete") {
                slot_select(slot_list, "My campaign");
            } else if (dialog == "older" || dialog == "newer") {
                slot_select(slot_list, dialog == "older" ? "Hardcore UK" : "Test");
            }
            if (dialog == "name") {
                slot_begin_new(slot_list);
            } else if (dialog == "delete") {
                (void)slot_press(slot_list, kSlotDelete);
            } else if (dialog == "older" || dialog == "newer") {
                (void)slot_press(slot_list, kSlotPlay);
            }
        }
        // Base visits (design/base.md). The line step of the plane you're flying, or -1.
        const auto flown_step = [&]() {
            return plane_type(player_type).nation == nation ? line_step(player_type) : -1;
        };
        const auto points_line = [&]() {
            return std::string(nation_adjective(nation)) + " POINTS " +
                   grouped(static_cast<float>(my_progress().points), 1);
        };
        // The fitting screen (#262). In training (its hangar, or Training Options) it fits the
        // range's plane for free; in the campaign the plane's own progress, at its prices.
        const auto fit_free = [&]() {
            return fit_from == FitFrom::Training ||
                   (fit_from == FitFrom::Hangar && training_hangar);
        };
        const auto fit_fitted = [&]() -> Outfit {
            if (!fitting) {
                return {};
            }
            return fit_free()
                       ? settings.range.fits[static_cast<std::size_t>(fitting->plane)]
                       : my_progress().planes[static_cast<std::size_t>(fitting->line_step)].fitted;
        };
        const auto open_fit = [&](FitFrom from) {
            fit_from = from;
            if (fit_free()) {
                const PlaneId plane = range_plane(settings.range, nation);
                if (!plane_type(plane).secret) { // the secret planes take none
                    fitting =
                        open_fitting(plane, hangar.step,
                                     settings.range.fits[static_cast<std::size_t>(plane)], true);
                    fitting->left_closes = from == FitFrom::Hangar; // #298
                }
                return;
            }
            // The plane you fly: at base the one in the air, from the hangar the one just chosen.
            const int at = from == FitFrom::Base ? flown_step() : my_progress().flying;
            if (at < 0 || (from == FitFrom::Base && plane_type(player_type).secret)) {
                return;
            }
            const auto slot = static_cast<std::size_t>(at);
            if (slot >= fighter_line(nation).size()) {
                return; // no such step
            }
            fitting = open_fitting(fighter_line(nation)[slot], at,
                                   my_progress().planes[slot].fitted, false);
            fitting->at_base = from == FitFrom::Base;
            fitting->vault = mp_hangar && banks_shared();   // VAULT for POINTS (Banks Shared)
            fitting->left_closes = from == FitFrom::Hangar; // #298
        };
        // Closes the fitting screen. Back to the hangar the cursor goes on to Fly, or by Left
        // (`to_plane`, #298) onto the plane whose screen it was.
        const auto close_fit = [&](bool to_plane = false) {
            fitting.reset();
            if (fit_from == FitFrom::Hangar) {
                if (to_plane) {
                    hangar_back_to_plane(hangar);
                } else {
                    hangar_fitted(hangar); // the cursor on Fly
                }
            }
        };
        const auto fit_press = [&]() {
            if (!fitting) {
                return;
            }
            // Training inside a save: only the fits bought there for this plane (#310), whatever
            // nation it's from.
            const int fit_at = line_step(fitting->plane);
            const PlaneProgress* bought = inside_save && fit_at >= 0
                                              ? &progress
                                                     .nations[static_cast<std::size_t>(nation_slot(
                                                         plane_type(fitting->plane).nation))]
                                                     .planes[static_cast<std::size_t>(fit_at)]
                                              : nullptr;
            const FitAction did =
                fit_free()
                    ? fitting_select_training(
                          *fitting, settings.range.fits[static_cast<std::size_t>(fitting->plane)],
                          bought)
                    : fitting_select(*fitting, my_progress(), tuning.rules.price,
                                     tuning.rules.weapon);
            if (did == FitAction::Back) {
                close_fit();
                return;
            }
            if (fit_free()) {
                if (did == FitAction::Changed && !shot_mode) {
                    save_settings(settings, settings_path);
                }
                return;
            }
            if (did == FitAction::Changed) {
                if (fit_from == FitFrom::Base) {
                    player_fits = fit_fitted(); // it takes off with them
                }
                if (mp_hangar) {
                    send_mp_save(); // a multiplayer save: the host keeps it
                } else {
                    save_slot();
                }
            }
        };
        // Down at base: bank the sortie and show the panel.
        const auto arrive = [&]() {
            const bool sos = wof::land(world, static_cast<int>(you));
            const Body& me = world.bodies[you];
            at_base = true;
            const Payout got = payout(score, me, plane_of(tuning.rules, me).damage,
                                      tuning.rules.score, sos && !training);
            const auto percent = [](float share) {
                return "+" + std::to_string(static_cast<int>(std::lround(share * 100.0f))) + "%";
            };
            std::vector<std::string> report; // training's panel says only AT BASE
            if (!training) {
                report.push_back(std::string(tier_name(got.tier)) + "  " + percent(got.tier_share));
                report.push_back("KILL POINTS " + grouped(static_cast<float>(got.points), 1));
                report.push_back("WAVES FLOWN " + std::to_string(score.waves) + "  " +
                                 percent(got.wave_share));
                if (got.sos) {
                    report.emplace_back("SOS LANDING: HALF IS BANKED");
                }
                report.push_back((hangar_mode ? "BANKED " : "WOULD BANK ") +
                                 grouped(static_cast<float>(got.total), 1));
                add_sortie(tally, score, got);
                if (hangar_mode) {
                    my_progress().points += got.total;
                    save_slot();
                    report.push_back(points_line());
                }
            }
            score = RunScore{};
            score.earns = !plane_type(player_type).secret;
            open_base(menu, sos, plane_type(player_type).secret);
            menu.training = training;
            menu.report = report;
        };
        // Singleplayer's take-off from the base screen: your plane is body 0 there by
        // construction (multiplayer's take-offs are its seats', core/seats.hpp).
        const auto fly_out = [&]() {
            tuning.rules.fits = {Fit{player_type, player_fits}};
            tuning.rules.rederive();
            wof::take_off(world, tuning.rules, 0, training ? kTrainingRunwayS : 0.0f);
            marker = player_fits.at(FitPart::Sight) >= 1;
            radar_range = kRadarStart;
            at_base = false;
            previous = world.bodies;
            camera.snap_to(world.bodies[you], tuning.camera, static_cast<float>(world_height()),
                           ground_size(world.bodies[you].z));
            effects.clear();
            lock = TargetLock{};
            edge_arrows.clear();
            steering = AssistState{};
            cockpit = CockpitDamage(
                splitmix64(seed + runs + static_cast<std::uint64_t>(world.tick)) ^ 0xc0c4u);
            wag = NeedleWag{};
            revs = EngineRevs{};
            intro = intro_live_now(); // a take-off starts live
            own_blast_s = 0.0f;
            banner = escorts_flying(world) > 0 ? "YOUR ESCORT IS WITH YOU" : "BACK IN THE AIR";
            banner_s = 3.0f;
        };
        const auto stand_down = [&]() {
            at_base = false;
            run_ended = true;
            summary = game::Summary{Outcome::ReturnedHome,
                                    static_cast<long>(world.tick / kTicksPerSecond),
                                    world.waves.current,
                                    tally,
                                    Payout{},
                                    nation,
                                    hangar_mode,
                                    hangar_mode ? my_progress().points : 0,
                                    world.waves.through,
                                    world.flak.destroyed,
                                    true,
                                    /*reason=*/{}};
            summary.unlocks = run_unlocks;
            open_end(menu, hangar_mode);
        };
        // What a menu choice asks of the game.
        const auto apply_menu = [&](MenuAction action) {
            if (action == MenuAction::Players && mp_host) {
                // PLAYERS over the battle, the pause menu kept under it (#338 PR 7): on the first
                // pilot that isn't you, if there is one.
                mp.page = MpPage::Players;
                mp.players_seat = -1;
                mp.players_button = -1;
                mp.players_confirm = -1;
                const LobbyView v = lobby_view();
                for (int s = 1; s < 32 && mp.players_seat < 0; ++s) {
                    if ((v.taken & (1u << static_cast<unsigned>(s))) != 0) {
                        mp.players_seat = s;
                    }
                }
                if (mp.players_seat < 0) {
                    mp.players_seat = 0;
                    mp.players_button = kPlayersBack;
                }
                return;
            }
            if ((mp_host || mp_join) &&
                (action == MenuAction::Restart || action == MenuAction::MainMenu)) {
                // A network game can't start over; Main menu leaves it, for the Multiplayer menu
                // (the host's closes it for everyone).
                if (action == MenuAction::MainMenu) {
                    menu.page = MenuPage::Closed;
                    leave_game();
                }
            } else if (action == MenuAction::Restart) {
                new_run();
                if (training) {
                    training_sprites(); // the setup may have changed your plane
                }
            } else if (action == MenuAction::Quit) {
                running = false;
            } else if (action == MenuAction::SettingsChanged && !shot_mode) {
                save_settings(settings, settings_path);
                apply_display();
            } else if (action == MenuAction::StartTraining) {
                start_training();
            } else if (action == MenuAction::LeaveTraining) {
                leave_training();
            } else if (action == MenuAction::MainMenu) {
                to_title();
            } else if (action == MenuAction::Hangar) { // from the end menu
                if (training) {
                    leave_training();
                } else {
                    open_campaign_hangar();
                }
            } else if (action == MenuAction::TakeOff) {
                fly_out();
            } else if (action == MenuAction::StandDown) {
                stand_down();
            } else if (action == MenuAction::Fit) {
                open_fit(menu.page == MenuPage::Base ? FitFrom::Base : FitFrom::Training);
            } else if (action == MenuAction::SoundBoard && !board_open) {
                // The sound board, over whatever shows; Esc comes back to this Audio page as it
                // was (#210, design/sound.md).
                board_open = true;
                sound_board.open(sound_out);
            }
            // Changes to the range take effect as the menu closes: a new plane or fits start
            // the flight again.
            if (training && !in_hangar && menu.page == MenuPage::Closed &&
                !(settings.range == flown)) {
                if (range_plane(settings.range, nation) != range_plane(flown, nation) ||
                    !(settings.range.fits == flown.fits)) {
                    new_run();
                    training_sprites();
                } else {
                    range_start(range, world, tuning.rules, settings.range, nation);
                    lock = TargetLock{};
                    edge_arrows.clear();
                    steering = AssistState{};
                    flown = settings.range;
                    previous = world.bodies;
                    effects.clear();
                    if (range_enemy(settings.range, nation) != enemy_nation) {
                        enemy_nation = range_enemy(settings.range, nation);
                        training_sprites();
                    }
                }
            }
        };

        // Leaving the hangar to fly the chosen plane.
        const auto fly_from_hangar = [&]() {
            const NationProgress& n = my_progress();
            const auto step_index = static_cast<std::size_t>(n.flying);
            player_type = fighter_line(nation)[step_index];
            player_fits = n.planes[step_index].fitted;
            if (nation == Nation::US && raptor_unlocked && raptor_chosen) {
                player_type = PlaneId::F22A;
                player_fits = Outfit{};
            } else if (nation == Nation::US && xwing_unlocked && xwing_chosen) {
                player_type = PlaneId::XWing;
                player_fits = Outfit{};
            }
            // The refund notice was said on the way in (#267).
            for (NationProgress& each : progress.nations) {
                each.refunded = 0;
            }
            enemy_nation = run_enemy(); // so only this run's enemy is baked up front
            if (!prepare_sprites()) {
                exit_code = 1;
                running = false;
            } else if (inside_save && !slot_locked) {
                // The run starts: it fixes the slot's rules (owner, 2026-12-15; Training never
                // does).
                slot_locked = true;
                save_slot();
            }
            new_run();
            in_hangar = false;
            last = SDL_GetTicksNS();
        };
        const auto switch_nation = [&](int dir) {
            nation = next_playable(nation, dir);
            enemy_nation = foes_of(nation).nations[0];
            menu.home = nation;
            settings.nation = nation;
            if (training_hangar) {
                const FighterLine line = fighter_line(nation);
                const int at = std::min(hangar.step, static_cast<int>(line.size()) - 1);
                settings.range.plane = static_cast<int>(line[static_cast<std::size_t>(at)]);
                hangar = open_training_hangar(nation, settings.range, training_own());
            } else {
                hangar = open_hangar(my_progress());
            }
            show_secret();
            hangar_point(hangar, kHangarNation);
            if (!shot_mode) {
                save_settings(settings, settings_path);
            }
        };
        const auto hangar_do = [&](HangarAction action) {
            if (mp_hangar) { // on your multiplayer save (core/hangar.hpp, Hangar::multiplayer)
                if (action == HangarAction::Fly) {
                    close_mp_hangar(); // DONE
                } else if (action == HangarAction::Paint) {
                    // The flying plane's paint looks, the save's own (the Hangar showcase).
                    showcase = wof::open_showcase(progress, nation);
                    (void)showcase_select(showcase, progress);
                    in_showcase = true;
                } else if (action == HangarAction::NextNation ||
                           action == HangarAction::PrevNation) {
                    // The nation tab is the save's (not singleplayer's, in settings.txt).
                    nation = next_playable(nation, action == HangarAction::NextNation ? 1 : -1);
                    hangar = open_hangar(my_progress());
                    hangar.multiplayer = true;
                    hangar.vault = banks_shared(); // VAULT for POINTS (Banks Shared)
                    hangar_point(hangar, kHangarNation);
                    send_mp_save();
                } else if (action == HangarAction::Changed || action == HangarAction::Fit) {
                    send_mp_save();
                    if (action == HangarAction::Fit) {
                        open_fit(FitFrom::Hangar);
                    }
                }
                return;
            }
            if (action == HangarAction::Fly) {
                if (training_hangar) {
                    start_training(); // set up from Rules, if at all
                } else {
                    fly_from_hangar();
                }
            } else if (action == HangarAction::Rules) {
                open_training(menu, nation, settings.range); // the range's options; Back returns
            } else if (action == HangarAction::SlotRules) {
                rules_page = rules_open(slot_rules_ctx(), slot_rules); // the slot's GAME RULES
            } else if (action == HangarAction::Quit) {
                to_title();
            } else if (action == HangarAction::NextNation || action == HangarAction::PrevNation) {
                switch_nation(action == HangarAction::NextNation ? 1 : -1);
            } else if (action == HangarAction::Changed || action == HangarAction::Fit) {
                if (training_hangar && !shot_mode) {
                    save_settings(settings, settings_path);
                } else if (!training_hangar) {
                    save_slot();
                }
                if (action == HangarAction::Fit) {
                    open_fit(FitFrom::Hangar);
                }
            }
        };
        const auto toggle_fullscreen = [&]() {
            settings.fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == 0;
            apply_display();
            if (!shot_mode) {
                save_settings(settings, settings_path);
            }
        };
        // Enter, or Right (`right`, #298: on a plane you own, what Enter does; on the tabs, the
        // next nation or page).
        const auto hangar_press = [&](bool right = false) {
            const HangarAction action =
                training_hangar
                    ? (right ? hangar_right_training(hangar, settings.range, training_own())
                             : hangar_select_training(hangar, settings.range, training_own()))
                    : (right ? hangar_right(hangar, my_progress(), tuning.rules.price)
                             : hangar_select(hangar, my_progress(), tuning.rules.price));
            if (!training_hangar) {
                for (int i = 0; i < kSecretPlaneCount; ++i) {
                    if (hangar.secret_shown[static_cast<std::size_t>(i)]) {
                        (i == 0 ? raptor_chosen : xwing_chosen) =
                            hangar.secret_flying[static_cast<std::size_t>(i)];
                    }
                }
            }
            hangar_do(action);
        };
        const auto hangar_event = [&](const SDL_Event& e) {
            if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                const int row = game::hangar_row_at(screen.fit.w, screen.fit.h, hangar, at.x, at.y);
                // A row that isn't there: a hidden secret plane's.
                const bool absent =
                    row >= kHangarSecret && row < kHangarSecret + kSecretPlaneCount &&
                    !hangar.secret_shown[static_cast<std::size_t>(row - kHangarSecret)];
                if (row >= 0 && !absent) {
                    hangar_point(hangar, row);
                    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                        e.button.button == SDL_BUTTON_LEFT) {
                        if (row == kHangarNation) {
                            hangar_do(
                                hangar_side(hangar, game::hangar_tab_dir(screen.fit.w, at.x)));
                        } else if (row == kHangarPage) {
                            const int page = game::hangar_page_at(screen.fit.w, screen.fit.h,
                                                                  hangar, at.x, at.y);
                            if (page >= 0) {
                                hangar_page(hangar, page);
                            }
                        } else if (hangar.row == row) {
                            hangar_press();
                        }
                    }
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const SDL_Scancode key = e.key.scancode;
                // The code, typed: the letters keep their usual jobs too. The game's own keys
                // (the pad, a held key's repeats) aren't typing.
                if (e.key.which == kGameKeys) {
                    // neither part of the code nor a break in it
                } else if (e.key.key >= SDLK_A && e.key.key <= SDLK_Z) {
                    const auto letter = static_cast<char>('a' + (e.key.key - SDLK_A));
                    if (code_feed(secret_code, letter) && !raptor_unlocked) {
                        raptor_unlocked = true;
                        show_secret();
                    }
                    if (code_feed_xwing(xwing_code, letter) && !xwing_unlocked) {
                        xwing_unlocked = true;
                        show_secret();
                    }
                } else {
                    secret_code = CodeEntry{};
                    xwing_code = CodeEntry{};
                }
                if (key == SDL_SCANCODE_F11) {
                    toggle_fullscreen();
                } else if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_W) {
                    hangar_move(hangar, -1);
                } else if (key == SDL_SCANCODE_DOWN || key == SDL_SCANCODE_S) {
                    hangar_move(hangar, 1);
                } else if (key == SDL_SCANCODE_RIGHT || key == SDL_SCANCODE_D) {
                    hangar_press(true); // on a plane you own, into its fitting screen (#298)
                } else if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_A) {
                    hangar_do(hangar_side(hangar, -1));
                } else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER ||
                           key == SDL_SCANCODE_SPACE) {
                    closed_by = static_cast<int>(key); // not a flight key until let go
                    hangar_press();
                } else if (key == SDL_SCANCODE_ESCAPE && mp_hangar) {
                    close_mp_hangar(); // as DONE: back to the lobby, the base or the battle
                } else if (key == SDL_SCANCODE_ESCAPE) {
                    // Back a step: to the Campaign Menu, or from training to the Singleplayer Menu.
                    const bool was_training = training_hangar;
                    to_title();
                    if (!was_training) {
                        front = Front{FrontPage::Modes, kModeEscalation};
                    }
                }
            }
        };
        // The slot's GAME RULES page (#361): its keys, mouse and wheel (core/rules_page.hpp). A
        // change is saved at once; Esc or BACK closes it, back to the plane screen.
        const auto rules_event = [&](const SDL_Event& e) {
            const RulesContext ctx = slot_rules_ctx();
            const GameRules were = slot_rules;
            const int area = rules_area(settings.nav_tips);
            RulesDo did = RulesDo::None;
            if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                const std::vector<RuleLine> lines = rules_lines(ctx, slot_rules);
                const int line = rules_hit(*rules_page, lines, screen.fit.w, area, at.x, at.y);
                if (e.type == SDL_EVENT_MOUSE_MOTION) {
                    rules_hover(*rules_page, lines, line);
                } else if (e.button.button == SDL_BUTTON_LEFT && line >= 0) {
                    did = rules_click(*rules_page, ctx, slot_rules, line, at.x, screen.fit.w, area);
                }
            } else if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.integer_y != 0) {
                // Whole notches only (a touchpad's small moves add up to one).
                const int up = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.integer_y
                                                                           : e.wheel.integer_y;
                rules_wheel(*rules_page, ctx, slot_rules, -up, area);
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const SDL_Scancode key = e.key.scancode;
                if (key == SDL_SCANCODE_F11) {
                    toggle_fullscreen();
                    return;
                }
                std::optional<MenuInput> in;
                if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_W) {
                    in = MenuInput::Up;
                } else if (key == SDL_SCANCODE_DOWN || key == SDL_SCANCODE_S) {
                    in = MenuInput::Down;
                } else if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_A) {
                    in = MenuInput::Left;
                } else if (key == SDL_SCANCODE_RIGHT || key == SDL_SCANCODE_D) {
                    in = MenuInput::Right;
                } else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER ||
                           key == SDL_SCANCODE_SPACE) {
                    closed_by = static_cast<int>(key); // not a flight key until let go
                    in = MenuInput::Select;
                } else if (key == SDL_SCANCODE_ESCAPE) {
                    in = MenuInput::Back;
                }
                if (in) {
                    did = rules_input(*rules_page, ctx, slot_rules, *in, area);
                }
            }
            if (did == RulesDo::Changed) {
                if (slot_locked) { // a run has flown under them: only the runway's change
                    slot_rules = with_runway(were, slot_rules);
                }
                save_slot();
            } else if (did == RulesDo::Back) {
                rules_page.reset();
            }
        };
        // The fitting screen's keys and mouse (#262): up and down within a column, left and right
        // between the parts and the fits, Enter buys and fits (or fits an owned one), Esc goes
        // back.
        const auto fitting_event = [&](const SDL_Event& e) {
            if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                bool fits = false;
                int index = 0;
                if (!game::fitting_hit(screen.fit.w, screen.fit.h, *fitting, at.x, at.y, fits,
                                       index)) {
                    return;
                }
                const bool click =
                    e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT;
                // Picking a fit, the left side is the stats: only a click there goes back.
                if (!click && fitting->in_fits && !fits) {
                    return;
                }
                // On ARMOUR the right side is its zones (#315): a click goes in on that zone.
                if (fits && !fitting->in_zones && !fitting->in_fits &&
                    fitting_part(*fitting) == FitPart::Armour) {
                    if (click) {
                        fitting_side(*fitting, 1, fit_fitted());
                        fitting_point(*fitting, false, index, fit_fitted());
                    }
                    return;
                }
                fitting_point(*fitting, fits, index, fit_fitted());
                if (click && (fits || fitting_on_back(*fitting))) {
                    fit_press(); // a fit is bought and fitted, or fitted; BACK closes
                } else if (click && !fitting->in_zones &&
                           fitting_part(*fitting) == FitPart::Armour) {
                    fitting_side(*fitting, 1, fit_fitted()); // ARMOUR opens its zones (#315)
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const SDL_Scancode key = e.key.scancode;
                if (key == SDL_SCANCODE_F11) {
                    toggle_fullscreen();
                } else if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_W) {
                    fitting_move(*fitting, -1, fit_fitted());
                } else if (key == SDL_SCANCODE_DOWN || key == SDL_SCANCODE_S) {
                    fitting_move(*fitting, 1, fit_fitted());
                } else if (key == SDL_SCANCODE_RIGHT || key == SDL_SCANCODE_D) {
                    fitting_side(*fitting, 1, fit_fitted()); // on ARMOUR: its zones (#315)
                } else if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_A) {
                    if (fitting_side(*fitting, -1, fit_fitted()) == FitAction::Back) {
                        close_fit(true); // from a hangar's parts: back onto the plane (#298)
                    }
                } else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER ||
                           key == SDL_SCANCODE_SPACE) {
                    closed_by = static_cast<int>(key); // not a flight key until let go
                    fit_press();
                } else if (key == SDL_SCANCODE_ESCAPE) {
                    // Up one level from ARMOUR's zones or a zone's fits (owner, 2026-12-10).
                    if (!fitting_back(*fitting, fit_fitted())) {
                        close_fit();
                    }
                }
            }
        };
        // A multiplayer Hangar opened at base: the 30 s run on, so their clock shows in its title
        // row and its fitting screen's (owner, 2026-12-13). Empty for any other.
        const auto base_clock = [&]() -> std::string {
            std::optional<int> left; // seconds
            if (mp_hangar && mp_hangar_from == MpHangarFrom::Base && you < world.seats.size()) {
                left = static_cast<int>(std::ceil(std::max(0.0f, world.seats[you].timer_s)));
            } else if (opts.mp_hangar_base) {
                left = 17; // --menu mp-hangar-base's sample
            }
            return left ? format("BACK IN THE AIR IN %d:%02d", *left / 60, *left % 60)
                        : std::string();
        };
        // Draws the fitting screen over whatever is behind it, when it's open.
        const auto draw_fit = [&](int view_w, int view_h) {
            if (!fitting) {
                return;
            }
            // Training: free, from what the save owns of the plane's nation (all of it outside a
            // save, #310).
            const NationProgress& of_plane = progress.nations[static_cast<std::size_t>(
                nation_slot(plane_type(fitting->plane).nation))];
            const bool open = fit_free() && !inside_save;
            fitting->refused = refused_s > 0.0f; // INSUFFICIENT FUNDS (only multiplayer sets it)
            game::draw_fitting(renderer, *fitting, open ? all_owned(of_plane) : of_plane,
                               fit_fitted(), tuning.rules, units_of(settings.units, nation), view_w,
                               view_h, base_clock());
        };
        const auto front_do = [&](FrontAction action) {
            if (action == FrontAction::Slots) {
                // A slot must be picked again to play on: none is lit, not even the one just
                // played (it is still first in the list).
                slot_name.clear();
                inside_save = false;
                open_slots("");
            } else if (action == FrontAction::Escalation) {
                open_campaign_hangar();
            } else if (action == FrontAction::Training) {
                open_training_screen();
            } else if (action == FrontAction::Hangar) {
                open_showcase();
            } else if (action == FrontAction::Title) {
                slot_name.clear(); // out of the save: Singleplayer chooses one again
                inside_save = false;
            } else if (action == FrontAction::Options) {
                open_options(menu);
            } else if (action == FrontAction::Multiplayer) {
                open_multiplayer();
            } else if (action == FrontAction::Exit) {
                running = false;
            }
        };
        // The Multiplayer screens' keys, typing and mouse (core/mp_front.hpp). While a line is
        // typed into, letters are text: only the arrows, Enter, Esc, Tab, Backspace, Delete on a
        // highlighted line, and Ctrl with A, C, X and V (#456) are keys.
        const auto mp_event = [&](const SDL_Event& e) {
            const LobbyView v = lobby_view();
            mp.rules_area = rules_area(settings.nav_tips); // the GAME RULES page's list (#361)
            if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.integer_y != 0) {
                const int up = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.integer_y
                                                                           : e.wheel.integer_y;
                mp_wheel(mp, -up, v);
                return;
            }
            if (e.type == SDL_EVENT_TEXT_INPUT) {
                mp_act(mp_type(mp, e.text.text));
            } else if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const bool click =
                    e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && !click) {
                    return;
                }
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                mp_act(mp_point(mp, at.x, at.y, click, click ? e.button.clicks : 0, v, screen.fit.w,
                                screen.fit.h));
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Scancode key = e.key.scancode;
                if (key == SDL_SCANCODE_BACKSPACE || // held, it repeats
                    (key == SDL_SCANCODE_DELETE && mp_selected(mp))) {
                    mp_act(mp_backspace(mp));
                    return;
                }
                if (e.key.repeat) {
                    return;
                }
                if (const EditKey edit = edit_key(e.key);
                    edit != EditKey::None && mp_typing(mp)) { // copy and paste (#456)
                    if (edit == EditKey::SelectAll) {
                        mp_select_all(mp);
                    } else if (edit == EditKey::Paste) {
                        mp_act(mp_paste(mp, clipboard_text()));
                    } else if (to_clipboard(mp_copy(mp)) && edit == EditKey::Cut) {
                        mp_select_all(mp);
                        mp_act(mp_backspace(mp));
                    }
                    return;
                }
                if (mp_typing(mp) && cursor_key(key)) {
                    mp_deselect(mp);
                }
                std::optional<MenuInput> in;
                if (key == SDL_SCANCODE_F11) {
                    toggle_fullscreen();
                } else if (key == SDL_SCANCODE_TAB) {
                    mp_tab(mp);
                } else if (!mp_typing(mp)) {
                    in = menu_input_of(key);
                } else if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_DOWN ||
                           key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_RIGHT ||
                           key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER ||
                           key == SDL_SCANCODE_ESCAPE) {
                    in = menu_input_of(key);
                }
                if (in) {
                    if (*in == MenuInput::Select) {
                        closed_by = static_cast<int>(key);
                    }
                    mp_act(mp_input(mp, *in, v));
                }
            }
        };
        const auto front_event = [&](const SDL_Event& e) {
            if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                const int row = front_row_at(front.page, screen.fit.w, screen.fit.h, at.x, at.y);
                if (row >= 0 && front_enabled(front.page, row)) {
                    front_point(front, row);
                    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                        e.button.button == SDL_BUTTON_LEFT) {
                        front_do(front_select(front));
                    }
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const SDL_Scancode key = e.key.scancode;
                if (key == SDL_SCANCODE_F11) {
                    toggle_fullscreen();
                } else if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_W) {
                    front_move(front, -1);
                } else if (key == SDL_SCANCODE_DOWN || key == SDL_SCANCODE_S) {
                    front_move(front, 1);
                } else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER ||
                           key == SDL_SCANCODE_SPACE) {
                    closed_by = static_cast<int>(key);
                    front_do(front_select(front));
                } else if (key == SDL_SCANCODE_ESCAPE) {
                    front_do(front_back(front)); // the title stays: only Quit quits
                }
            }
        };
        // The Hangar's keys and mouse (core/showcase.hpp, #310): a look equipped is saved at once.
        const auto showcase_do = [&](ShowcaseAction a) {
            if (a == ShowcaseAction::Equipped) {
                if (mp_hangar) {
                    send_mp_save(); // a multiplayer save's look: the host keeps it
                } else {
                    save_slot();
                }
            } else if (a == ShowcaseAction::Back) {
                in_showcase = false;
                showcase_art.clear();
                if (!mp_hangar) {
                    front = single_menu();
                } else {
                    hangar = open_hangar(my_progress()); // back on the plane it flies
                    hangar.multiplayer = true;
                    hangar.vault = banks_shared(); // VAULT for POINTS (Banks Shared)
                    hangar_point(hangar, kHangarReset);
                }
            }
        };
        const auto showcase_event = [&](const SDL_Event& e) {
            if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                int index = 0;
                const game::ShowcaseHit hit = game::showcase_hit(showcase, progress, screen.fit.w,
                                                                 screen.fit.h, at.x, at.y, index);
                const bool click =
                    e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT;
                // Pointing lights what's under it, but never closes the looks: only a click
                // there does.
                const bool lights = !showcase.in_looks || click;
                switch (hit) {
                case game::ShowcaseHit::None:
                    break;
                case game::ShowcaseHit::Look:
                    showcase_point_look(showcase, progress, index);
                    if (click && showcase.in_looks) {
                        showcase_do(showcase_select(showcase, progress));
                    }
                    break;
                case game::ShowcaseHit::Plane: // lights one; a click opens its looks
                    if (lights) {
                        showcase_point_plane(showcase, progress, index);
                    }
                    if (click) {
                        showcase_do(showcase_select(showcase, progress));
                    }
                    break;
                case game::ShowcaseHit::Back: // BACK (#383): a click leaves
                    if (lights) {
                        showcase_point_row(showcase, ShowcaseRow::Back);
                    }
                    if (click) {
                        showcase_do(showcase_select(showcase, progress));
                    }
                    break;
                case game::ShowcaseHit::NationPrev: // the nation row (#383): a click steps it
                case game::ShowcaseHit::NationNext:
                    if (lights) {
                        showcase_point_row(showcase, ShowcaseRow::Nation);
                    }
                    if (click) {
                        showcase_nation(showcase, progress,
                                        hit == game::ShowcaseHit::NationNext ? 1 : -1);
                    }
                    break;
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const SDL_Scancode key = e.key.scancode;
                if (key == SDL_SCANCODE_F11) {
                    toggle_fullscreen();
                } else if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_W) {
                    showcase_move(showcase, progress, -1);
                } else if (key == SDL_SCANCODE_DOWN || key == SDL_SCANCODE_S) {
                    showcase_move(showcase, progress, 1);
                } else if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_A) {
                    showcase_do(showcase_side(showcase, progress, -1)); // as fitting's (#383)
                } else if (key == SDL_SCANCODE_RIGHT || key == SDL_SCANCODE_D) {
                    showcase_do(showcase_side(showcase, progress, 1));
                } else if (key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E) {
                    showcase_nation(showcase, progress, key == SDL_SCANCODE_E ? 1 : -1);
                } else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER ||
                           key == SDL_SCANCODE_SPACE) {
                    closed_by = static_cast<int>(key);
                    showcase_do(showcase_select(showcase, progress));
                } else if (key == SDL_SCANCODE_ESCAPE) {
                    showcase_do(showcase_back(showcase));
                }
            }
        };
        // The slot list's keys and mouse (core/slot_list.hpp). Names are typed as text; while one
        // is, only Enter, Esc, Backspace, Delete on a highlighted name, and Ctrl with A, C, X and V
        // (#456) are keys.
        const auto slots_event = [&](const SDL_Event& e) {
            const int w = screen.fit.w;
            const int h = screen.fit.h;
            const bool click =
                e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT;
            if (e.type == SDL_EVENT_TEXT_INPUT) {
                slot_type(slot_list, e.text.text);
            } else if (e.type == SDL_EVENT_MOUSE_MOTION || click) {
                const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                switch (slot_list.mode) {
                case SlotMode::Browse: {
                    // Pointing lights only a button; a click lights a slot, a double click plays
                    // it, and + NEW SLOT is a button (owner, 2026-12-11).
                    const int b = slot_button_at(w, h, at.x, at.y);
                    slot_mouse_moved(slot_list, b);
                    if (!click) {
                        break;
                    }
                    if (const int row = slot_row_at(slot_list, w, h, at.x, at.y); row >= 0) {
                        slot_do(slot_click_row(slot_list, row, e.button.clicks));
                    } else if (b >= 0) {
                        slot_do(slot_press(slot_list, b));
                    }
                    break;
                }
                case SlotMode::ConfirmDelete:
                case SlotMode::WarnOlder:
                    if (const int c = slot_choice_at(w, h, at.x, at.y); c >= 0) {
                        slot_point_choice(slot_list, c);
                        if (click) {
                            slot_do(slot_choose(slot_list, c));
                        }
                    }
                    break;
                case SlotMode::Blocked:
                    if (click) { // its one button: Back, staying with the mouse
                        slot_do(slot_choose(slot_list, 1));
                    }
                    break;
                case SlotMode::Naming: // Enter or Esc; a click only drops the highlight (#456)
                    slot_list.selected = slot_list.selected && !click;
                    break;
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                const SDL_Scancode key = e.key.scancode;
                if (key == SDL_SCANCODE_F11 && !e.key.repeat) {
                    toggle_fullscreen();
                } else if (slot_list.mode == SlotMode::Naming) {
                    const EditKey edit = e.key.repeat ? EditKey::None : edit_key(e.key);
                    if (key == SDL_SCANCODE_BACKSPACE || // held, it repeats
                        (key == SDL_SCANCODE_DELETE && slot_list.selected)) {
                        slot_backspace(slot_list);
                    } else if (cursor_key(key)) {
                        slot_list.selected = false;
                    } else if (edit == EditKey::SelectAll) { // copy and paste (#456)
                        slot_select_all(slot_list);
                    } else if (edit == EditKey::Paste) {
                        slot_type(slot_list, paste_line(clipboard_text()));
                    } else if (edit != EditKey::None) {
                        if (to_clipboard(slot_list.text) && edit == EditKey::Cut) {
                            slot_select_all(slot_list);
                            slot_backspace(slot_list);
                        }
                    } else if (!e.key.repeat &&
                               (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER)) {
                        closed_by = static_cast<int>(key);
                        slot_do(slot_input(slot_list, MenuInput::Select));
                    } else if (!e.key.repeat && key == SDL_SCANCODE_ESCAPE) {
                        slot_do(slot_input(slot_list, MenuInput::Back));
                    }
                } else if (const std::optional<MenuInput> in = menu_input_of(key);
                           in && !e.key.repeat) {
                    if (*in == MenuInput::Select) {
                        closed_by = static_cast<int>(key);
                    }
                    slot_do(slot_input(slot_list, *in));
                }
            }
            // Text input is on only while a name is typed (it brings up an on-screen keyboard
            // where there is one).
            const bool naming =
                at_front && front.page == FrontPage::Slots && slot_list.mode == SlotMode::Naming;
            if (naming != SDL_TextInputActive(window)) {
                if (naming) {
                    SDL_StartTextInput(window);
                } else {
                    SDL_StopTextInput(window);
                }
            }
        };
        // The paint looks earned flying this plane in the campaign (#290, design/paint_unlocks.md):
        // the planes shot down this sortie and the waves cleared this run, against its goals. A
        // look unlocks at once, says so on the message strip, and is saved straight away, as are
        // new bests. Never in training, and never in a shot.
        const auto note_unlocks = [&]() {
            const int line_at = line_step(player_type);
            // Under any game rules (Red-Settings removed, owner 2026-12-18, #389).
            if (shot_mode || line_at < 0 || !has_looks(player_type)) {
                return;
            }
            PlaneProgress& p =
                progress
                    .nations[static_cast<std::size_t>(nation_slot(plane_type(player_type).nation))]
                    .planes[static_cast<std::size_t>(line_at)];
            const int kills = score.fighters + score.bombers; // planes only
            const PlaneProgress before = p;
            for (const Unlocked& u : note_progress(p, player_type, kills, cleared_wave)) {
                const std::string said = unlock_message(u.plane, u.look);
                unlock_queue.push_back(said); // shown after this tick's other news
                run_unlocks.push_back(said);
            }
            if (!(p == before)) {
                save_slot();
            }
        };
        // The unlock messages take the strip in turn, 6 s each, over any other news.
        const auto show_unlocks = [&]() {
            if (unlock_queue.empty()) {
                return;
            }
            if (unlock_s <= 0.0f) {
                unlock_s = 6.0f; // the next one starts
            }
            banner = unlock_queue.front();
            banner_s = unlock_s;
            unlock_s -= kTickSeconds;
            if (unlock_s <= 0.0f) {
                unlock_queue.pop_front();
            }
        };
        // A run's end away from base: what you'd earned since your last landing is lost.
        const auto end_run = [&]() {
            run_ended = true;
            // The end screen's menu (#234). Training's hangar is always there to go back to.
            // A --menu end shot shows the whole menu.
            open_end(menu, training || hangar_mode || opts.menu == MenuPage::End);
            if (training) {
                return; // nothing earned or lost
            }
            const Body& me = world.bodies[you];
            const Payout lost =
                payout(score, me, plane_of(tuning.rules, me).damage, tuning.rules.score);
            add_sortie(tally, score, lost);
            summary = game::Summary{me.outcome,
                                    static_cast<long>(world.tick / kTicksPerSecond),
                                    world.waves.current,
                                    tally,
                                    lost,
                                    nation,
                                    hangar_mode,
                                    hangar_mode ? my_progress().points : 0,
                                    world.waves.through,
                                    world.flak.destroyed,
                                    false,
                                    loss_report(me)};
            summary.unlocks = run_unlocks;
        };
        // The view to the window (or a screenshot) at `scale`, from the top-left (the last partial
        // art pixel is cropped): the play area at its own scale first, when it's showing.
        bool playing = false;
        // The mission intro's first part (#233): the dashboard isn't all the way up, so the ground
        // runs down into its strip and the whole play target shows.
        bool strip_open = false;
        const auto compose = [&](SDL_Texture* into, int scale) {
            SDL_SetRenderTarget(renderer, into);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            if (playing) {
                const ViewFit& shown = strip_open ? screen.full : screen.world;
                const SDL_FRect from{0.0f, 0.0f, static_cast<float>(shown.w),
                                     static_cast<float>(shown.h)};
                const SDL_FRect area{0.0f, 0.0f, static_cast<float>(shown.w * shown.scale),
                                     static_cast<float>(shown.h * shown.scale)};
                SDL_RenderTexture(renderer, screen.play, &from, &area);
            }
            const SDL_FRect dst{0.0f, 0.0f, static_cast<float>(screen.fit.w * scale),
                                static_cast<float>(screen.fit.h * scale)};
            SDL_RenderTexture(renderer, screen.target, nullptr, &dst);
        };
        // Frames shown in the last second, and the counter at the top right.
        int fps = 0;
        int fps_frames = 0;
        Uint64 fps_since = SDL_GetTicksNS();
        const auto count_frame = [&]() {
            const Uint64 at = SDL_GetTicksNS();
            ++fps_frames;
            if (at - fps_since >= 1'000'000'000) {
                fps = fps_frames;
                fps_frames = 0;
                fps_since = at;
            }
            if (settings.show_fps) {
                const std::string text = format("%d FPS", fps);
                SDL_SetRenderTarget(renderer, screen.target);
                draw_text_block(
                    renderer,
                    static_cast<float>(screen.fit.w - 8 * static_cast<int>(text.size()) - 8), 0.0f,
                    {text}, SDL_Color{236, 232, 200, 255});
            }
        };
        // The sound board, over whatever shows (#210): drawn last into the view.
        const auto draw_board = [&]() {
            if (board_open) {
                SDL_SetRenderTarget(renderer, screen.target);
                sound_board.draw(renderer, sound_library, settings,
                                 sound_out != nullptr && sound_out->live(), tuning.sound,
                                 tuning.rules, screen.fit.w, screen.fit.h);
            }
        };
        Uint64 presented = 0;
        const auto present = [&]() {
            draw_board();
            count_frame();
            compose(nullptr, screen.fit.scale);
            SDL_RenderPresent(renderer);
            // Without screen-sync, no faster than 240 a second.
            if (!settings.vsync) {
                constexpr Uint64 kFrameNs = 1'000'000'000 / 240;
                const Uint64 taken = SDL_GetTicksNS() - presented;
                if (taken < kFrameNs) {
                    SDL_DelayPrecise(kFrameNs - taken);
                }
            }
            presented = SDL_GetTicksNS();
        };
        // --shot: the same at four times, 1920 x 1080 from the 480 x 270 view.
        const auto save_shot = [&]() {
            SDL_Texture* shot =
                SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                  screen.fit.w * kShotScale, screen.fit.h * kShotScale);
            if (shot == nullptr) {
                SDL_Log("screenshot target failed: %s", SDL_GetError());
                return false;
            }
            draw_board();
            compose(shot, kShotScale);
            const bool ok = save_png(renderer, opts.shot);
            SDL_SetRenderTarget(renderer, screen.target);
            SDL_DestroyTexture(shot);
            return ok;
        };

        world.base.closed_s = opts.runway_once ? 0.0f : opts.runway_s;
        world.base.shut_for_wave = opts.runway_once; // (--runway once: Runway Usage Once's shut)
        if (opts.wrecks_s >= 0.0f) {
            place_wrecks(effects, world.bodies[you],
                         opts.has_wreck_plane ? opts.wreck_plane
                                              : static_cast<PlaneId>(world.bodies[you].type),
                         opts.ticks, opts.wrecks_s, tuning.look);
        }
        if (opts.sos) {
            world.base.closed_s =
                std::max(world.base.closed_s, static_cast<float>(world.match.rules.cooldown_s));
            call_sos(world, tuning.rules, static_cast<int>(you));
        }
        // --menu fitting or upgrades: the fitting screen over the hangar or Training Options.
        if (opts.show_fitting && in_hangar) {
            open_fit(opts.menu == MenuPage::Training ? FitFrom::Training : FitFrom::Hangar);
            if (fitting && opts.fitting_fits) {
                fitting_side(*fitting, 1);
                fitting_move(*fitting, 1, fit_fitted());
            }
            if (fitting && opts.fitting_armour) {
                // ARMOUR's zones (#315), and with armour-fits PILOT's fits, on the next one.
                fitting_point(*fitting, false, part_index(FitPart::Armour), fit_fitted());
                fitting_side(*fitting, 1, fit_fitted());
                if (opts.fitting_armour_fits) {
                    fitting_side(*fitting, 1, fit_fitted());
                    fitting_move(*fitting, 1, fit_fitted());
                }
            }
        }
        if (opts.menu == MenuPage::Base) {
            world.bodies[you].outcome = Outcome::ReturnedHome;
            arrive();
            menu.page = opts.menu;
            if (opts.show_fitting) {
                open_fit(FitFrom::Base);
            }
        } else if (opts.menu == MenuPage::End) {
            world.bodies[you].outcome = Outcome::ShotDown; // a run that's just ended
            end_run();
        }

        const auto press = [&](Action a) {
            if (!intro_live(intro)) {
                return; // the run's opening: no key or button does anything yet (#233)
            }
            switch (a) {
            case Action::ZoomIn:
            case Action::ZoomOut:
                settings.zoom = zoom_step(settings.zoom, a == Action::ZoomIn ? -1 : 1);
                apply_menu(MenuAction::SettingsChanged);
                banner = settings.zoom == Zoom::Close ? "ZOOM: CLOSE"
                         : settings.zoom == Zoom::Far ? "ZOOM: FAR"
                                                      : "ZOOM: MEDIUM";
                banner_s = 2.0f;
                break;
            case Action::RadarRange:
                // Only the jet has a radar.
                if (glass_panel(plane_type(world.bodies[you].type).panel)) {
                    radar_range = (radar_range + 1) % static_cast<int>(kRadarMiles.size());
                    banner = format(
                        "RADAR: %d MILES",
                        static_cast<int>(kRadarMiles[static_cast<std::size_t>(radar_range)]));
                    banner_s = 2.0f;
                }
                break;
            case Action::SwitchHeavy:
                switch_pressed = true;
                break;
            case Action::NextWave:
                next_pressed = true;
                break;
            case Action::NextTarget: // a tap or a hold: the tick's timers decide
            case Action::Extinguish:
            case Action::Sos:
                tapped[static_cast<std::size_t>(a)] = true;
                break;
            default:
                break; // held: read each tick
            }
        };

        // Esc on the sound board: back to what was showing (the Audio page as it was), or with
        // --sound-board, out of the game.
        const auto close_board = [&]() {
            sound_board.close(sound_out);
            board_open = false;
            if (opts.sound_board) {
                running = false;
            }
        };

        while (running) {
            // Training inside a save offers only its own planes (#310), whichever menu is open.
            menu.own = inside_save ? &progress : nullptr;
            const bool run_over = world.bodies[you].outcome != Outcome::Flying;
            const bool paused = menu.page != MenuPage::Closed;
            const auto busy = [&]() {
                return at_front || in_hangar || fitting || menu.page != MenuPage::Closed ||
                       board_open;
            };
            // A slot's name being typed, or a line on the Multiplayer screens: letters are text,
            // not keys.
            const auto typing = [&]() {
                return at_front && menu.page == MenuPage::Closed &&
                       ((in_mp && mp_typing(mp)) || (!in_mp && front.page == FrontPage::Slots &&
                                                     slot_list.mode == SlotMode::Naming));
            };
            // Each event, real or the game's own (kGameKeys), goes to the screen showing.
            const auto on_event = [&](const SDL_Event& e) {
                const bool in_menu = menu.page != MenuPage::Closed;
                // As a menu takes over from flight, clicks wait for the pointer to move (#445). Not
                // on a key's slot that waits for one, nor a touch, which is aimed as it's made.
                if (e.type == SDL_EVENT_MOUSE_MOTION) {
                    clicks_wait.moved(e.motion.x, e.motion.y);
                } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           (clicks_wait.on || (pointer_kept && busy())) &&
                           e.button.which != SDL_TOUCH_MOUSEID &&
                           !(menu.capturing && menu.page == MenuPage::Controls)) {
                    return;
                }
                pads.handle(e);
                // The pointer hides while the keyboard or a pad is used, back when the mouse
                // moves (#320).
                if ((e.type == SDL_EVENT_KEY_DOWN && e.key.which != kGameKeys) ||
                    e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    pad_last = false;
                    menu.pad_last = opts.pad_model.has_value(); // before this press acts (#358)
                }
                if (e.type == SDL_EVENT_MOUSE_MOTION) {
                    if (!pointer_kept) { // flying with the mouse's buttons, it stays hidden (#445)
                        SDL_ShowCursor();
                    }
                } else if (e.type == SDL_EVENT_KEY_DOWN && e.key.which != kGameKeys &&
                           !(clicks_wait.on && e.key.repeat)) { // a key held from flight (#445)
                    SDL_HideCursor();
                }
                // A direction key pressed in a menu repeats while held, timed by the game.
                if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.which != kGameKeys) {
                    held_key = HeldKey{};
                    if (busy() && !menu.capturing && repeats_held(e.key.scancode, typing())) {
                        held_key.key = e.key.scancode;
                        held_key.fresh = true;
                        (void)held_key.timer.update(true, 0.0f); // the press: this event
                    }
                }
                if (e.type == SDL_EVENT_QUIT) {
                    running = false;
                } else if (board_open &&
                           (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_MOUSE_MOTION ||
                            e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                            e.type == SDL_EVENT_MOUSE_WHEEL || e.type == SDL_EVENT_TEXT_INPUT)) {
                    // The sound board takes the keys and the mouse while it's open (#210); the
                    // game's own presses (held keys, the pad) come this way too.
                    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                        if (e.key.key == SDLK_F11 && e.key.which != kGameKeys) {
                            toggle_fullscreen();
                        } else if (sound_board.key(menu_input_of(e.key.scancode), e.key.scancode,
                                                   sound_out, sound_library, tuning.sound,
                                                   tuning.rules)) {
                            close_board();
                        }
                    }
                } else if (offered && (e.type == SDL_EVENT_KEY_DOWN ||
                                       e.type == SDL_EVENT_MOUSE_BUTTON_DOWN)) {
                    if (e.type == SDL_EVENT_KEY_DOWN && e.key.which != kGameKeys) {
                        offered.reset(); // the keyboard says no, by carrying on
                    }
                } else if (e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN ||
                           e.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) {
                    const bool full = e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN;
                    if (!tool_mode && settings.fullscreen != full) {
                        settings.fullscreen = full;
                        save_settings(settings, settings_path);
                    }
                } else if (fitting) {
                    fitting_event(e); // over the hangar, the base or Training Options (#262)
                } else if ((at_front || mp_hangar) && in_showcase && !in_menu) {
                    showcase_event(e);
                } else if (players_up()) {
                    mp_event(e); // PLAYERS, over the pause menu (#338 PR 7)
                } else if (at_front && in_mp && !in_menu) {
                    mp_event(e);
                } else if (at_front && !in_menu && front.page == FrontPage::Slots) {
                    slots_event(e);
                } else if (at_front && !in_menu) {
                    front_event(e);
                } else if (in_hangar && !in_menu && rules_page) {
                    rules_event(e); // the slot's GAME RULES, over the plane screen (#361)
                } else if (in_hangar && !in_menu) {
                    hangar_event(e);
                } else if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                    // Pause when the player looks away, unless there's nothing to pause: the death
                    // and end screens (#234).
                    if (!in_menu && !tool_mode && !in_hangar && !at_front && pausable()) {
                        open_menu(menu);
                    }
                } else if (!in_menu && (mp_host || mp_join) && battle_over() && !at_front &&
                           e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           e.button.button == SDL_BUTTON_LEFT) {
                    // The game's end: its BACK TO LOBBY button (a row for each player in it).
                    const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                    const auto rows = static_cast<int>(
                        std::count_if(world.seats.begin(), world.seats.end(),
                                      [](const Seat& s) { return s.state != SeatState::Empty; }));
                    if (mp_summary_button(screen.fit.w, rows, banked_now().vault >= 0)
                            .contains(at.x, at.y)) {
                        back_to_lobby();
                    }
                } else if (in_menu && e.type == SDL_EVENT_MOUSE_MOTION) {
                    const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                    const MenuHit hit = menu_hit(menu, screen.fit.w, screen.fit.h, at.x, at.y);
                    menu_hover(menu, hit.row, hit.slot);
                } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && menu.capturing &&
                           menu.page == MenuPage::Controls) {
                    // A key's slot waiting takes any mouse button, wherever it's clicked (#445),
                    // but not the second click of a double-click on it.
                    const int code = mouse_code(e.button.button);
                    if (!double_click(code, wait_click_ns, e.button.timestamp)) {
                        apply_menu(menu_key(menu, code, settings));
                    }
                } else if (in_menu && e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           e.button.button == SDL_BUTTON_LEFT) {
                    const SDL_FPoint at = mouse_view(renderer, e, screen.fit);
                    if (const auto tab =
                            menu_tab_hit(menu, screen.fit.w, screen.fit.h, at.x, at.y)) {
                        menu_tab(menu, *tab, true); // a click on the Controls page's tabs (#358)
                    } else {
                        const MenuHit hit = menu_hit(menu, screen.fit.w, screen.fit.h, at.x, at.y);
                        const int dir =
                            arrow_dir(menu_layout(menu, screen.fit.w, screen.fit.h),
                                      game::menu_value_chars(menu, settings, hit.row), at.x,
                                      game::menu_value_tight(menu, settings, hit.row));
                        apply_menu(menu_click(menu, hit.row, hit.slot, settings, dir));
                        wait_click_ns = menu.capturing ? e.button.timestamp : 0;
                    }
                } else if (!in_menu && e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           mouse_code(e.button.button) != kNoKey) {
                    mouse_new |= SDL_BUTTON_MASK(e.button.button); // acts below, with the pad's
                } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    if (e.key.key == SDLK_F1) {
                        overlay = !overlay;
                    } else if (e.key.key == SDLK_F11) {
                        toggle_fullscreen();
                    } else if (in_menu) {
                        MenuAction action = MenuAction::None;
                        if (menu.capturing) {
                            action = menu_key(menu, static_cast<int>(e.key.scancode), settings);
                        } else if (controls_tab(menu) && (e.key.scancode == SDL_SCANCODE_Q ||
                                                          e.key.scancode == SDL_SCANCODE_E)) {
                            // The Controls page's tabs (#358): Q Keyboard, E Controller.
                            menu_tab(menu, e.key.scancode == SDL_SCANCODE_Q
                                               ? ControlsTab::Keyboard
                                               : ControlsTab::Controller);
                        } else if (const auto in = menu_input_of(e.key.scancode)) {
                            action = menu_input(menu, *in, settings);
                        }
                        if (menu.page == MenuPage::Closed) {
                            closed_by = static_cast<int>(e.key.scancode);
                        }
                        apply_menu(action);
                    } else if (battle_over() &&
                               (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER ||
                                e.key.key == SDLK_SPACE || e.key.key == SDLK_ESCAPE)) {
                        closed_by = static_cast<int>(e.key.scancode);
                        back_to_lobby(); // the battle's over (each on their own)
                    } else if (const auto in = menu_input_of(e.key.scancode);
                               my_state() == SeatState::AtBase && in &&
                               (*in == MenuInput::Up || *in == MenuInput::Down ||
                                *in == MenuInput::Select)) {
                        // The base panel: Up and Down choose a row (past greyed ones: the Hangar
                        // after an SOS landing), Enter takes it.
                        if (*in == MenuInput::Select) {
                            if (base_row == kMpBaseTakeOff) {
                                take_off_now();
                            } else if (base_row == kMpBaseHangar && !world.seats[you].sos_landing) {
                                open_mp_hangar(MpHangarFrom::Base); // the clock runs on
                            }
                        } else {
                            base_row = base_row_step(base_row, *in == MenuInput::Up ? -1 : 1,
                                                     world.seats[you].sos_landing, kMpHangarWired);
                        }
                    } else if (spectating() &&
                               (e.key.key == SDLK_LEFT || e.key.key == SDLK_RIGHT)) {
                        const int from = watching < 0 ? static_cast<int>(you) : watching;
                        const int next = next_watch(from, e.key.key == SDLK_LEFT ? -1 : 1);
                        watching = next >= 0 ? next : watching;
                    } else if (e.key.key == SDLK_ESCAPE) {
                        // Nothing to pause on the death screen: Esc does nothing there. (Once the
                        // run has ended, the end menu is open and takes the keys.) In multiplayer
                        // the menu opens over the battle, which goes on (held_still), whatever
                        // your plane is doing.
                        if (seated(world) || can_pause(world.bodies[you])) {
                            open_menu(menu);
                        }
                    } else if (training && intro_live(intro) && e.key.key == SDLK_F4) {
                        marker = !marker;
                    } else if (training && !run_over && intro_live(intro) && e.key.key == SDLK_F5) {
                        // Developer tool: a gun burst from a random side.
                        constexpr std::array<HitFrom, 4> kSides = {HitFrom::Ahead, HitFrom::Behind,
                                                                   HitFrom::Left, HitFrom::Right};
                        const HitFrom from = kSides[world.rng.next_below(4)];
                        debug_hits(world, you, from, tuning.rules.weapon.calibres[0].damage, 5,
                                   tuning.rules);
                        effects.add(world.events, tuning.rules.weapon.blast_radius_u,
                                    static_cast<int>(std::lround(tuning.look.crater_max)));
                    } else if (training && !run_over && intro_live(intro) && e.key.key == SDLK_F6) {
                        // Developer tool: a flak-sized hit (design/flight.md, Flak guns).
                        debug_hits(world, you, HitFrom::Burst, 12.0f, 1, tuning.rules);
                    } else if (training && !run_over && intro_live(intro) && e.key.key == SDLK_F7) {
                        repair(world.bodies[you], plane_of(tuning.rules, world.bodies[you]).damage);
                    } else if (training && !run_over && intro_live(intro) &&
                               e.key.scancode == SDL_SCANCODE_KP_9) {
                        // Developer tool: set the engine alight.
                        start_fire(world.bodies[you],
                                   plane_of(tuning.rules, world.bodies[you]).damage);
                        if (on_fire(world.bodies[you])) {
                            banner = "ENGINE SET ALIGHT";
                            banner_s = 2.0f;
                        }
                    } else if (const auto pad = pad_part(e.key.scancode);
                               pad && training && !run_over && intro_live(intro)) {
                        // Developer tool: damage one part, the pad laid out like the plane.
                        debug_damage(world, you, *pad, tuning.rules);
                        effects.add(world.events, tuning.rules.weapon.blast_radius_u,
                                    static_cast<int>(std::lround(tuning.look.crater_max)));
                        banner = part_report(world.bodies[you], *pad, tuning.rules);
                        banner_s = 2.0f;
                    } else {
                        for (std::size_t i = 0; i < kActions; ++i) {
                            const auto a = static_cast<Action>(i);
                            if (game::is_key(settings.keys, a, static_cast<int>(e.key.scancode))) {
                                press(a);
                            }
                        }
                    }
                }
            };
            // Whether the window has the keyboard: out of it, no mouse button is flight input, as
            // no key is (SDL lets the keys go, but may miss a button let go elsewhere).
            const auto has_focus = [&]() {
                return (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;
            };
            // The mouse's gate (#445): a button held as a menu closes, or as the window comes
            // back, waits to be let go, so the click that chose Resume doesn't fire.
            const auto gate_mouse = [&]() {
                if (!has_focus()) {
                    mouse_new = 0;
                }
                const std::uint32_t held = SDL_GetMouseState(nullptr, nullptr);
                mouse_gate.begin(held);
                mouse_gate.settle(busy() || !has_focus(), held, mouse_new);
            };
            // While you fly with a mouse button bound, the pointer stays in the window, hidden: a
            // click outside it would go to another window, and pause. In a network game that's the
            // whole battle, at base and waiting to respawn too (owner). As a menu takes over, the
            // pointer shows, and clicks wait for it to move.
            const auto keep_pointer = [&]() {
                const bool keep = !tool_mode && !busy() && !battle_over() && has_focus() &&
                                  mouse_bound(settings.keys);
                if (keep == pointer_kept) {
                    return;
                }
                pointer_kept = keep;
                SDL_SetWindowMouseGrab(window, keep);
                if (keep) {
                    clicks_wait.stop();
                    SDL_HideCursor();
                } else {
                    float x = 0.0f;
                    float y = 0.0f;
                    SDL_GetMouseState(&x, &y);
                    clicks_wait.start(x, y);
                    SDL_ShowCursor();
                }
            };
            // The Controller page's binding, waiting for a button or just given one.
            const auto pad_binding = [&]() {
                return menu.page == MenuPage::Controller &&
                       (menu.capturing || pad_bound || SDL_GetTicksNS() - pad_bound_ns < kEchoNs);
            };
            // At base and watching a teammate the stick has no job, so there the arrows Steam types
            // for it are the only press, and count.
            const auto stick_idle = [&]() {
                return !busy() && (my_state() == SeatState::AtBase || spectating());
            };
            // Your pad as its echoes see it. In the menus the right stick's click has no job, so
            // there Steam's click for it counts.
            const auto see_pad = [&](PadState pad, std::uint32_t pressed) {
                if (busy() && !pad_binding()) {
                    constexpr std::uint32_t kClick =
                        1u << static_cast<unsigned>(PadButton::RightStick);
                    pad.buttons &= ~kClick;
                    pressed &= ~kClick;
                }
                pad_echo.see(pad, pressed, SDL_GetTicksNS());
            };
            // The buttons pressed this frame, on any pad: Steam types keys for one that isn't yours
            // too, and its A would answer USE THIS PAD? for the keyboard.
            std::uint32_t pads_new = 0;
            pad_echo.new_frame();
            const auto pads_press = [&](const SDL_Event& ev) {
                if (ev.gbutton.button < static_cast<int>(PadButton::LeftTrigger)) {
                    pads_new |= 1u << ev.gbutton.button;
                }
            };
            // A key or click that only repeats what the pad did (core/pad_echo.hpp).
            const auto is_echo = [&](const SDL_Event& ev) {
                // The pad as it is now, with its presses still queued behind this event, and when
                // the event happened: its own time, as this frame may be slow, or now, if that
                // makes no sense.
                const auto look = [&](Uint64 at) {
                    std::array<SDL_Event, 32> queued{};
                    const int n = SDL_PeepEvents(queued.data(), static_cast<int>(queued.size()),
                                                 SDL_PEEKEVENT, SDL_EVENT_GAMEPAD_BUTTON_DOWN,
                                                 SDL_EVENT_GAMEPAD_BUTTON_DOWN);
                    for (int i = 0; i < n; ++i) {
                        pads_press(queued[static_cast<std::size_t>(i)]);
                    }
                    see_pad(pads.read(), pads_new);
                    const Uint64 now = SDL_GetTicksNS();
                    return at <= now && now - at < SDL_NS_PER_SECOND ? at : now;
                };
                switch (ev.type) {
                case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                    pads_press(ev);
                    return false;
                case SDL_EVENT_KEY_DOWN: {
                    const std::optional<EchoKey> k = echo_key(ev.key.scancode);
                    const bool echo =
                        k && (ev.key.repeat ? pad_echo.echoing(*k)
                                            : pad_echo.key_down(*k, look(ev.key.timestamp)));
                    text_echo = echo && k == EchoKey::Space;
                    return echo && !(stick_idle() && pad_echo.by_stick(*k));
                }
                case SDL_EVENT_KEY_UP:
                    if (const auto k = echo_key(ev.key.scancode)) {
                        pad_echo.key_up(*k);
                    }
                    return false;
                case SDL_EVENT_TEXT_INPUT:
                    return text_echo && std::string_view(ev.text.text) == " ";
                case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                    const std::optional<EchoKey> k = echo_click(ev.button.button);
                    if (!k || ev.button.which == SDL_TOUCH_MOUSEID) {
                        return false;
                    }
                    // The button just bound, still held: Steam may click only at the end of the
                    // pull.
                    if (pad_bound && menu.page == MenuPage::Controller &&
                        (k == EchoKey::RightClick ? pad_bound == PadButton::LeftTrigger
                                                  : pad_bound == PadButton::RightTrigger ||
                                                        pad_bound == PadButton::RightStick)) {
                        return true;
                    }
                    // Only where the triggers have a job of their own: in flight, on the plane
                    // screen and the Hangar (the nations), on the sound board and as a binding.
                    // Elsewhere Steam's click with a trigger, the pointer moved by a trackpad, is
                    // the only one, and the trigger mustn't then be what a binding was waiting for.
                    const bool job = (!busy() && !battle_over()) || board_open || pad_binding() ||
                                     (menu.page == MenuPage::Closed && !fitting && !rules_page &&
                                      (in_showcase || (in_hangar && !at_front)));
                    const Uint64 at = look(ev.button.timestamp);
                    if (job) {
                        return pad_echo.key_down(*k, at);
                    }
                    pad_echo.key_acts(*k, at);
                    return false;
                }
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (const auto k = echo_click(ev.button.button)) {
                        pad_echo.key_up(*k);
                    }
                    return false;
                default:
                    return false;
                }
            };
            keep_pointer(); // a menu that opened since the last frame, before its first click
            mouse_new = 0;
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (!is_echo(e)) {
                    on_event(e);
                }
            }
            // Your pad: Start pauses and resumes, its buttons act, and unplugged it pauses.
            const PadState pad_now = pads.read();
            const std::uint32_t pad_new = (pad_now.buttons | pads.take_pressed()) & ~pad_prev;
            pad_prev = pad_now.buttons;
            see_pad(pad_now, pad_new | pads_new);
            if (pad_bound) {
                pad_bound_ns = SDL_GetTicksNS();
                if (!pad_now.down(*pad_bound)) {
                    pad_bound.reset();
                }
            }
            pad_gate.begin(pad_now.buttons);
            const bool unplugged = pads.take_unplugged();
            if (pads.take_connected()) {
                pad_connected(settings); // auto-leveling: Joystick Relative (#325)
            }
            PadState pad_started;
            pad_started.buttons = pad_new;
            // A network game's pad, first: A or Start leaves once the battle is over; at base the
            // d-pad's Up and Down choose a row and A takes it; Left and Right switch the teammate
            // you watch while you wait to respawn or join. A button used here goes no further (not
            // to the pause menu, nor its flight binding).
            if ((mp_host || mp_join) && !at_front && !in_hangar && !fitting &&
                menu.page == MenuPage::Closed) { // (the Hangar takes its own pad presses)
                const auto use = [&](PadButton b) {
                    pad_started.buttons &= ~(1u << static_cast<unsigned>(b));
                };
                if (my_state() == SeatState::AtBase || spectating()) {
                    // Steam's arrow came first, and has acted.
                    constexpr std::array<std::pair<PadButton, EchoKey>, 4> kArrows = {{
                        {PadButton::DpadUp, EchoKey::Up},
                        {PadButton::DpadDown, EchoKey::Down},
                        {PadButton::DpadLeft, EchoKey::Left},
                        {PadButton::DpadRight, EchoKey::Right},
                    }};
                    for (const auto& [button, arrow] : kArrows) {
                        if (pad_started.down(button) && pad_echo.spent(arrow)) {
                            use(button);
                        }
                    }
                }
                if (battle_over() &&
                    (pad_started.down(PadButton::A) || pad_started.down(PadButton::Start))) {
                    back_to_lobby();
                    use(PadButton::A);
                    use(PadButton::Start);
                } else if (my_state() == SeatState::AtBase && pad_started.down(PadButton::A)) {
                    if (base_row == kMpBaseTakeOff) {
                        take_off_now();
                    } else if (base_row == kMpBaseHangar && !world.seats[you].sos_landing) {
                        open_mp_hangar(MpHangarFrom::Base); // the clock runs on
                    }
                    use(PadButton::A);
                } else if (my_state() == SeatState::AtBase &&
                           (pad_started.down(PadButton::DpadUp) ||
                            pad_started.down(PadButton::DpadDown))) {
                    base_row = base_row_step(base_row, pad_started.down(PadButton::DpadUp) ? -1 : 1,
                                             world.seats[you].sos_landing, kMpHangarWired);
                    use(PadButton::DpadUp);
                    use(PadButton::DpadDown);
                } else if (spectating() && (pad_started.down(PadButton::DpadLeft) ||
                                            pad_started.down(PadButton::DpadRight))) {
                    const int from = watching < 0 ? static_cast<int>(you) : watching;
                    const int next =
                        next_watch(from, pad_started.down(PadButton::DpadLeft) ? -1 : 1);
                    watching = next >= 0 ? next : watching;
                    use(PadButton::DpadLeft);
                    use(PadButton::DpadRight);
                }
            }
            if (pad_started.down(PadButton::Start) && !at_front && !in_hangar && !fitting &&
                !board_open && !pad_echo.spent(EchoKey::Escape)) {
                if (menu.page == MenuPage::Pause) {
                    apply_menu(menu_input(menu, MenuInput::Back, settings));
                } else if (menu.page == MenuPage::Closed &&
                           (seated(world) || can_pause(world.bodies[you]))) {
                    open_menu(menu); // over the battle in multiplayer, as Esc
                }
            } else if (unplugged && !busy() && pausable()) {
                open_menu(menu);
            }
            // Menus by pad (#320), and the keyboard's held direction repeating. A menu that has
            // just come up takes nothing already held on the pad until it's let go.
            const Uint64 nav_now = SDL_GetTicksNS();
            const float nav_dt = std::min(0.25f, static_cast<float>(nav_now - nav_at) / 1e9f);
            nav_at = nav_now;
            // Which pad is yours, and USE THIS PAD? for A on another one (menus only).
            pads.prefer(settings.pad.name);
            if (menu.page == MenuPage::Controller && menu.pad != static_cast<int>(pad_row_shown)) {
                pads.choose(static_cast<std::size_t>(menu.pad));
            }
            const std::optional<game::OtherPress> other = pads.take_other();
            bool answered = false; // this frame's A or B was the offer's, not the menu's
            if (offered) {
                const bool yes =
                    (other && other->button == PadButton::A) || pad_started.down(PadButton::A);
                const bool no =
                    (other && other->button == PadButton::B) || pad_started.down(PadButton::B);
                if (yes && !pads.name_of(*offered).empty()) {
                    settings.pad.name = pads.name_of(*offered);
                    pads.prefer(settings.pad.name);
                    pads.choose_id(*offered);
                    save_settings(settings, settings_path);
                }
                if (yes || no || !busy() || pads.name_of(*offered).empty()) {
                    offered.reset();
                    nav_hold_off(pad_menu, pads.read());
                    answered = true;
                }
            } else if (other && other->button == PadButton::A && busy() && !menu.capturing) {
                offered = other->id;
            }
            menu.pads = pads.names();
            pad_row_shown = menu.pads.empty() ? 0 : pads.yours();
            menu.pad = static_cast<int>(pad_row_shown);
            menu.pad_model = opts.pad_model.value_or(pads.model());
            // The pad touched now is the device used last before its presses act, so the Controls
            // page opens on its tab from the press that chooses it (#358).
            if (pad_touched(pad_now, pad_new)) {
                pad_last = true;
                menu.pad_last = true;
            }
            // A binding on the Controller page takes the next button pressed.
            const bool binding = menu.page == MenuPage::Controller && menu.capturing;
            if (binding && !offered) {
                // The trigger or stick whose click chose the row isn't the button it waits for.
                constexpr std::uint32_t kClicks =
                    (1u << static_cast<unsigned>(PadButton::RightTrigger)) |
                    (1u << static_cast<unsigned>(PadButton::RightStick));
                if ((pad_started.buttons & kClicks) != 0u && pad_echo.spent(EchoKey::LeftClick)) {
                    pad_started.buttons &= ~kClicks;
                }
                for (int b = 0; b < kPadButtons; ++b) {
                    if (pad_started.down(static_cast<PadButton>(b))) {
                        pad_bound = static_cast<PadButton>(b);
                        pad_bound_ns = SDL_GetTicksNS();
                        apply_menu(menu_pad(menu, static_cast<PadButton>(b), settings));
                        break;
                    }
                }
            }
            // The secret codes, with Select held on the plane screen: nothing else answers then.
            const bool coding = !fitting && !at_front && in_hangar && !rules_page &&
                                menu.page == MenuPage::Closed && pad_now.down(PadButton::Back);
            if (pad_code.feed(coding ? pad_now.buttons : 0u, pad_new) && !raptor_unlocked) {
                raptor_unlocked = true;
                show_secret();
            }
            if (xwing_pad.feed(coding ? pad_now.buttons : 0u, pad_new) && !xwing_unlocked) {
                xwing_unlocked = true;
                show_secret();
            }
            if (coding || offered || answered || binding) {
                nav_hold_off(pad_menu, pad_now);
            } else if (busy()) {
                const bool came_up = !pad_menu_live;
                if (came_up) {
                    nav_hold_off(pad_menu, pad_now);
                    pad_echo.forget_spent();
                }
                const std::vector<NavKey> nav =
                    pad_nav(pad_menu, pad_now, came_up ? 0u : pad_new, nav_dt);
                for (const NavKey k : nav) {
                    if (!busy()) {
                        break; // the last one closed the menu: the rest aren't flight input
                    }
                    if (const auto twin = echo_key(key_of(k)); twin && pad_echo.spent(*twin)) {
                        continue; // Steam's key for this press came first, and has acted
                    }
                    const bool plane_screen = !fitting && !at_front && in_hangar && !in_showcase &&
                                              !rules_page && menu.page == MenuPage::Closed;
                    // (not under the PAINT showcase or the GAME RULES page)
                    const SDL_Scancode key = key_of(k);
                    if (board_open) {
                        // The sound board (#210): the d-pad, A and B as ever, X the fly-by (and
                        // Y the muffle, below); LB and RB an engine's plane, as Q and E (#407);
                        // RT its Sound Mode as a plane, as C; LT held fires a GUNS row's gun, as G
                        // (#408: read each frame where the board's updated).
                        if (k == NavKey::Clear) {
                            on_event(game_key(SDL_SCANCODE_F));
                        } else if (k == NavKey::PrevPage || k == NavKey::NextPage) {
                            on_event(
                                game_key(k == NavKey::PrevPage ? SDL_SCANCODE_Q : SDL_SCANCODE_E));
                        } else if (k == NavKey::NextNation) {
                            on_event(game_key(SDL_SCANCODE_C));
                        } else if (k != NavKey::PrevNation) {
                            on_event(game_key(key));
                        }
                    } else if (k == NavKey::PrevNation || k == NavKey::NextNation) {
                        if (plane_screen) { // from anywhere on it, as Left/Right on its tab
                            hangar_do(k == NavKey::NextNation ? HangarAction::NextNation
                                                              : HangarAction::PrevNation);
                        } else if ((at_front || mp_hangar) && in_showcase &&
                                   menu.page == MenuPage::Closed) {
                            // The Hangar's nations too (owner, 2026-12-10, #310/#320).
                            showcase_nation(showcase, progress, k == NavKey::NextNation ? 1 : -1);
                        }
                    } else if (k == NavKey::PrevPage || k == NavKey::NextPage) {
                        if (plane_screen) {
                            hangar_page_step(hangar, k == NavKey::NextPage ? 1 : -1);
                        } else if (controls_tab(menu) && !menu.capturing) {
                            // The Controls page's tabs (#358): LB Keyboard, RB Controller.
                            menu_tab(menu, k == NavKey::NextPage ? ControlsTab::Controller
                                                                 : ControlsTab::Keyboard);
                        }
                    } else if (k == NavKey::Clear && menu.page != MenuPage::Controls) {
                        // X clears a key binding, and is nothing elsewhere (the slot list's
                        // Delete is a button to choose, not X).
                    } else if (!menu.capturing || k == NavKey::Back || k == NavKey::Clear) {
                        // A binding waiting for a key takes only Back (cancel) and Clear.
                        on_event(game_key(key));
                    }
                    if (menu.page == MenuPage::Controller && menu.capturing) {
                        break; // the next press is the binding
                    }
                }
                if (board_open && pad_started.down(PadButton::Y)) {
                    on_event(game_key(SDL_SCANCODE_M)); // the sound board's muffle (#210)
                }
            }
            pad_menu_live = busy();
            // The pointer hides while the pad is used, in a menu or in flight.
            const bool pad_used = pad_new != 0u || std::abs(pad_now.left_x) > kStickMenu ||
                                  std::abs(pad_now.left_y) > kStickMenu ||
                                  std::abs(pad_now.right_y) > kStickMenu;
            if (pad_used) {
                SDL_HideCursor();
            }
            game::ui::set_prompting(opts.pad_model ? std::optional(family_of(*opts.pad_model))
                                    : pad_last     ? std::optional(pads.family())
                                                   : std::nullopt);
            // The Controls page opens on the tab of the device used last, as the prompts follow
            // it; and Navigation Tips shows or hides the menus' key lines (#358).
            menu.pad_last = pad_last || opts.pad_model.has_value();
            game::ui::set_tips(settings.nav_tips);
            if (held_key.key != SDL_SCANCODE_UNKNOWN) {
                const bool* keys_down = SDL_GetKeyboardState(nullptr);
                const auto still = [&]() {
                    const std::optional<EchoKey> twin = echo_key(held_key.key);
                    return busy() && !menu.capturing && !(twin && pad_echo.echoing(*twin)) &&
                           keys_down[static_cast<std::size_t>(held_key.key)];
                };
                // The press's own frame: the time it covers began before the press.
                const float dt = held_key.fresh ? 0.0f : nav_dt;
                held_key.fresh = false;
                for (int n = held_key.timer.update(still(), dt); n > 0 && still(); --n) {
                    on_event(game_key(held_key.key));
                }
                if (!still()) {
                    held_key = HeldKey{};
                }
            }
            // A pad button that closed a menu this frame, or is held as it closes, waits to be
            // let go before it flies.
            pad_gate.settle(busy(), pad_now.buttons, pad_new);
            gate_mouse();
            keep_pointer();
            if (busy()) {
                holds = Holds{};
                tapped = {};
            } else {
                for (std::size_t i = 0; i < kActions; ++i) {
                    const auto a = static_cast<Action>(i);
                    const auto button = pad_button_of(settings.pad, a);
                    if (button && pad_started.down(*button) &&
                        pad_gate.flight(1u << static_cast<unsigned>(*button)) != 0u) {
                        press(a);
                    }
                    for (int b = 1; b <= kMouseButtons; ++b) {
                        if ((mouse_gate.flight(mouse_new) & SDL_BUTTON_MASK(b)) != 0u &&
                            game::is_key(settings.keys, a, mouse_code(b))) {
                            press(a);
                        }
                    }
                }
            }
            if (!refresh()) {
                exit_code = 1;
                break;
            }
            // The lobby's own clock: the countdown and the pings run on whatever screen shows.
            const Uint64 lobby_now = SDL_GetTicksNS();
            const float lobby_dt = std::min(0.25f, static_cast<float>(lobby_now - lobby_at) / 1e9f);
            lobby_at = lobby_now;
            // INSUFFICIENT FUNDS runs down on every screen, the Hangar's above all.
            refused_s = std::max(0.0f, refused_s - lobby_dt);
            // Why a network game didn't work, or ended: on the Multiplayer screens (a hidden
            // test run ends there, one that never reached its --ticks).
            const auto net_gone = [&](std::string title, std::string why, std::string advice,
                                      MpPage back) {
                SDL_Log("multiplayer: %s", why.c_str());
                end_network();
                at_front = true;
                in_mp = true;
                mp_notice(mp, std::move(title), std::move(why), std::move(advice), back);
                if (shot_mode) {
                    exit_code = 1;
                    running = false;
                }
            };
            // The network game, once a frame: players joining and leaving and their commands (the
            // host), or the host's news, snapshots and events (a player's game).
            if (mp_host) {
                host_link.service(world, tuning.rules);
                if (host_link.in_game() && !world.seats.empty()) {
                    world.seats[0].aim = settings.your_aim;
                }
                for (std::string& n : host_link.take_news()) {
                    net_notice = std::move(n);
                    net_notice_s = 4.0f;
                }
                seat_names = host_link.names();
                // Who came in (their save found and sent them), and their Hangars' changes.
                for (const int s : host_link.take_left()) {
                    bots_lose(s); // the bots copying them keep their planes (#361 step 3)
                }
                for (const net::PeerInfo& p : host_link.take_joined()) {
                    seat_joined(p.seat, p.name, p.key, p.ip, Nation::US);
                }
                for (const int s : host_link.take_returned()) {
                    bot_returned(s); // a bot back in its seat, its player gone (step 3C)
                }
                for (const net::HostLink::SaveWanted& w : host_link.take_save_changes()) {
                    save_change(w.seat, w.save);
                }
                // Banks Shared: another player's landing or purchase moved the vault; the host's
                // own Hangar, if it shows another figure, takes its copy (as a player's does).
                if (host_vault_moved) {
                    host_vault_moved = false;
                    if (mp_hangar && !same_save(my_save, save_sent)) {
                        mp_hangar_resync();
                    }
                }
                if (host_link.in_game() && world.match.over) {
                    host_link.end(); // everyone down: back to the lobby (each on their own)
                    if (mp_hangar && mp_hangar_from != MpHangarFrom::Lobby) {
                        close_mp_hangar(false); // the battle it was open in is over
                    }
                } else if (!host_link.in_game() &&
                           lobby_tick(host_link.lobby(), lobby_dt, tuning.rules.mp.countdown_s)) {
                    start_battle(); // the countdown ran out
                }
                host_link.lobby_frame(lobby_dt);
            } else if (mp_join) {
                for (net::JoinNews& n : join_link.service(tuning.rules)) {
                    if (n.kind == net::JoinNews::Kind::Ended) {
                        // The battle is over: its end shows over it, until you go back (a
                        // Hangar open for it, closed: it has no take-off to wait for now).
                        net_ended = true;
                        joined = false;
                        if (mp_hangar && mp_hangar_from != MpHangarFrom::Lobby) {
                            close_mp_hangar(false);
                        }
                    } else if (n.kind == net::JoinNews::Kind::Saved) {
                        // The host's copy of your save: the paint looks it earned said; a Hangar
                        // showing a copy it didn't keep takes the host's.
                        if (my_save_known) {
                            new_looks(progress_from(my_save.progress),
                                      progress_from(n.save.progress));
                        }
                        my_save = n.save;
                        my_save_known = true;
                        // A purchase the host refused (owner): only the answer to the last change
                        // sent says so, as below (a later one may have gone through since).
                        if (mp_hangar && n.save.refused && n.save.change == changes_sent) {
                            refused_s = kRefusedShowS;
                        }
                        if (mp_hangar) { // (the lobby's rules may have come after it opened)
                            hangar.vault = banks_shared();
                            if (fitting) {
                                fitting->vault = hangar.vault;
                            }
                        }
                        // Once it has taken the last change sent (n.save.change), a copy unlike
                        // the Hangar's is the host's word: some of it refused, or points banked.
                        // An earlier number is on its way there, not a refusal.
                        if (mp_hangar && n.save.change == changes_sent &&
                            !same_save(n.save, save_sent)) {
                            mp_hangar_resync();
                        }
                    } else if (n.kind == net::JoinNews::Kind::Fitted) {
                        // A seat's plane for its next take-off (a Hangar's): the rules every
                        // game flies it by, and its sprites in each paint look.
                        const auto s = static_cast<std::size_t>(n.fit.seat);
                        if (s < tuning.rules.fits.size()) {
                            tuning.rules.set_fit(s, n.fit.fit);
                        }
                        for (const Look look : {Look::Plain, Look::Ace, Look::Tour}) {
                            sprites.queue(plane_type(n.fit.fit.type).model, look);
                        }
                        if (s == you) {
                            own_plane(n.fit.fit); // the dashboard, escort and bomb sight too
                        }
                    } else if (n.kind == net::JoinNews::Kind::Refused) {
                        const bool password = n.refuse == RefuseReason::Password;
                        const std::string who =
                            fit_text(mp.joining_host.empty() ? mp.joining : mp.joining_host, 20);
                        if (password && mp.password.text.empty() && !shot_mode) {
                            // It has a password: ask for it, and try again.
                            end_network();
                            mp.joining_host = who;
                            mp.page = MpPage::Password;
                            mp.dialog_button = 0;
                        } else {
                            net_gone("CAN'T JOIN " + who, n.text, refuse_advice(n.refuse),
                                     password ? MpPage::Password : MpPage::Join);
                        }
                        break;
                    } else if (n.kind == net::JoinNews::Kind::Lost) {
                        const bool knocking = !join_link.has_lobby() && !joined;
                        net_gone(knocking ? "CAN'T JOIN " + fit_text(mp.joining, 20)
                                          : std::string("THE GAME IS OVER"),
                                 n.text, "", MpPage::Join);
                        break;
                    } else if (n.kind == net::JoinNews::Kind::Welcomed) {
                        // Everyone flies by the host's numbers. The fits stay until the battle's
                        // own come (the waiting world's plane flies one). The sound's numbers
                        // stay your own: sound is front-end only (owner, 2026-12-19, #407).
                        const std::vector<Fit> fits = tuning.rules.fits;
                        const SoundParams own_sound = tuning.sound;
                        std::string errors;
                        if (!from_tuning(n.tuning, tuning, errors)) {
                            SDL_Log("multiplayer: the host's tuning: %s", errors.c_str());
                        }
                        tuning.sound = own_sound;
                        tuning.rules.fits = fits;
                        tuning.rules.rederive();
                        SDL_Log("multiplayer: in, seat %d", n.seat);
                    } else if (n.kind == net::JoinNews::Kind::Started) {
                        close_mp_hangar(); // the lobby's, if it's open: its changes go first
                        joiner_hangar_seen = false;
                        add_fits(tuning.rules, n.start);
                        // Every seat's plane, in each paint look (the look comes with the body).
                        for (const Fit& f : n.start.fits) {
                            for (const Look look : {Look::Plain, Look::Ace, Look::Tour}) {
                                sprites.queue(plane_type(f.type).model, look);
                            }
                        }
                        join_link.start(n.start, tuning.rules);
                        feed.clear();
                        points_sum.reset(0);
                        mp_seed = n.start.seed;
                        ground.reset(tuning.ground, mp_seed);
                        far_ground.reset(tuning.ground, mp_seed);
                        // Your plane is your seat's fit, against the host's enemy: the
                        // dashboard, the sprites and the escort follow them.
                        if (static_cast<std::size_t>(n.seat) < n.start.fits.size()) {
                            own_plane(n.start.fits[static_cast<std::size_t>(n.seat)]);
                        }
                        enemy_nation = n.start.enemy;
                        if (!prepare_sprites()) {
                            SDL_Log("multiplayer: the battle's planes couldn't be drawn");
                        }
                        queue_nations(n.start.rules);
                        you = static_cast<std::size_t>(n.seat);
                        world = join_link.world();
                        previous = world.bodies;
                        effects.clear();
                        lock = TargetLock{};
                        edge_arrows.clear();
                        // The co-op opening for the players in from the battle's start; none for a
                        // late joiner (design/multiplayer.md). A shot skips it unless --intro.
                        intro = n.start.opening && !(shot_mode && opts.intro_s < 0.0f)
                                    ? intro_co_op(tuning.intro)
                                    : intro_live_now();
                        if (!world.bodies.empty() && you < world.bodies.size()) {
                            const Body eye = opening_eye(intro, tuning.intro, world.bodies[0],
                                                         world.bodies[you]);
                            camera.snap_to(eye, tuning.camera, static_cast<float>(world_height()),
                                           ground_size(eye.z));
                        }
                        joined = true;
                        net_ended = false;
                        aim_sent.reset(); // your aim rule goes to the host below
                        watching = -1;
                        base_row = kMpBaseTakeOff;
                        SDL_Log("multiplayer: the battle started, %zu planes", world.bodies.size());
                        net_notice = "YOU'RE IN";
                        net_notice_s = 3.0f;
                        mp_battle_started(mp); // the leave prompt closes unanswered (#377)
                        at_front = false;      // the battle shows
                        menu.page = MenuPage::Closed;
                    }
                }
                // In the game's lobby: from the joining screen (or the command line's join) to
                // the lobby screen. Back from a battle, you come to it from its end yourself.
                if (mp_join && !joined && join_link.in() && join_link.has_lobby() &&
                    !join_link.lobby().in_game && (!in_mp || mp.page == MpPage::Joining)) {
                    at_front = true;
                    in_mp = true;
                    mp_to_lobby(mp);
                    if (opts.ready) {
                        join_link.request(Request::Ready);
                    }
                }
                // The host changed the game rules (#361): a player whose Ready it cancelled is told
                // (owner), and their GAME RULES page keeps its place.
                if (mp_join && join_link.has_lobby()) {
                    const Lobby& seen = join_link.lobby();
                    const auto me = static_cast<std::size_t>(std::max(0, join_link.seat()));
                    mp_lobby_seen(mp, seen.settings.rules,
                                  me < seen.seats.size() && seen.seats[me].ready);
                }
                // Who came and went, from the host's roster (a bot coming, going or renamed isn't
                // news, #361 step 3).
                const std::vector<std::string>& now_names = join_link.names();
                const std::uint32_t now_bots = join_link.bots();
                for (std::size_t s = 0; joined && !seat_names.empty() && s < now_names.size();
                     ++s) {
                    const std::string was = s < seat_names.size() ? seat_names[s] : std::string();
                    const auto bot_in = [s](std::uint32_t mask) {
                        return s < 32 && ((mask >> s) & 1u) != 0;
                    };
                    const std::string said =
                        roster_notice(was, bot_in(seat_bots), now_names[s], bot_in(now_bots));
                    if (s != you && !said.empty()) {
                        net_notice = said;
                        net_notice_s = 4.0f;
                    }
                }
                seat_names = now_names;
                seat_bots = now_bots;
                // Your aim rule (Options) is how the host judges your rounds.
                if (joined && aim_sent != settings.your_aim) {
                    join_link.request(aim_request(settings.your_aim));
                    aim_sent = settings.your_aim;
                }
            }
            // The players' table this frame (#380): BANKED's figures, and a pilot who left in the
            // air kept with their name and figure while their plane falls (owner, 2026-12-18). The
            // host keeps them and sends them on, when they change; a player's game has the host's.
            if (mp_host) {
                table_banked = banked_now();
                table_names = seat_names;
                table_keep(table_kept, world, table_names, table_banked);
                host_link.bank(table_banked);
            } else if (mp_join) {
                table_banked = banked_now();
                table_names = seat_names;
                table_left(table_banked, table_names);
            }
            if (my_state() != SeatState::AtBase) {
                base_row = kMpBaseTakeOff; // each landing's panel opens on Take off
                // Back in the air (the 30 s ran out): the base's Hangar closes, its picks made.
                if (mp_hangar && mp_hangar_from == MpHangarFrom::Base) {
                    close_mp_hangar();
                }
            }
            // A late joiner's first stop is the Hangar (owner, 2026-12-13), once their save has
            // come; they take off at the wave's clear once out of it. (A hidden test leaves it.)
            if (mp_join && joined && !joiner_hangar_seen && you < world.seats.size() &&
                world.seats[you].state == SeatState::Joining && world.seats[you].hangar &&
                (my_save_known || shot_mode)) {
                joiner_hangar_seen = true;
                if (shot_mode) {
                    join_link.request(Request::HangarDone);
                } else {
                    open_mp_hangar(MpHangarFrom::Joining);
                }
            }
            // The host's tuning holds for the whole network game.
            if (!mp_host && !mp_join && watch_tuning(tuning, tuning_file)) {
                ground.reset(tuning.ground, seed);
                far_ground.reset(tuning.ground, seed);
                // Your fit again, one a seat in a game of seats (--seats: every seat flies yours).
                tuning.rules.fits.assign(std::max<std::size_t>(1, world.seats.size()),
                                         Fit{player_type, player_fits});
                tuning.rules.rederive();
            }
            // The sound (#210): the recipes re-read as they change and handed to the audio
            // thread; the sound board's fly-by and clock.
            if (sound_wanted && !shot_mode) {
                // The guns' tables built again if the tuning's level spread changed (#408).
                sound_library.set_gun_params(gun_params_of(tuning.sound));
                (void)sound_library.watch();
            }
            if (sound_out != nullptr) {
                // Options > Audio (#210), sent as it changes: the volumes, the type volumes
                // (#407), the mute, and Quiet in Background while the window isn't the one in use.
                // The sound board plays through the same audio, so it follows them too.
                const bool focused = (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;
                const AudioSent now{settings.master_volume,
                                    settings.effects_volume,
                                    settings.music_volume,
                                    settings.engines_volume,
                                    settings.guns_volume,
                                    settings.explosions_volume,
                                    settings.wind_cues_volume,
                                    settings.mute,
                                    settings.quiet_in_background && !focused};
                if (now != audio_sent) {
                    sound_out->set_volumes(now.master, now.effects, now.music);
                    sound_out->set_type_volumes(now.engines, now.guns, now.explosions,
                                                now.wind_cues);
                    sound_out->set_muted(now.mute);
                    sound_out->set_background(now.quiet);
                    audio_sent = now;
                }
                sound_out->update(sound_library);
            }
            if (board_open) {
                // G held, or the pad's LT, fires a GUNS row's gun (#408); not in a shot.
                const bool trigger = !shot_mode && (SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_G] ||
                                                    pad_now.down(PadButton::LeftTrigger));
                sound_board.update(nav_dt, sound_out, sound_library, tuning.sound, tuning.rules,
                                   tuning.revs, trigger);
            }

            // Join's saved servers (#388): each asked every kServerAskS at its IP and port (a host
            // name's looked up first, and asked as soon as it's found); silent for
            // kServerOfflineS, OFFLINE (without a network too).
            const bool on_join = in_mp && at_front &&
                                 (mp.page == MpPage::Join || mp.page == MpPage::ServerEdit ||
                                  mp.page == MpPage::ServerRemove || mp.page == MpPage::Password);
            if (on_join && !was_on_join) { // Join opened: host names looked up afresh
                forget_lookups();
                lan_ask_s = 0.0f;
                if (lan_on) {
                    (void)lan.found(); // an answer heard since leaving is old news
                }
            }
            was_on_join = on_join;
            if (on_join) {
                mp_servers_tick(mp, lobby_dt);
            }
            if (on_join && net_up) {
                if (!lan_on) {
                    lan_on = lan.start();
                }
                lan_ask_s -= lobby_dt;
                const bool ask_all = lan_on && lan_ask_s <= 0.0f;
                if (ask_all) {
                    lan_ask_s = kServerAskS;
                }
                std::vector<std::optional<ServerAt>> asked_at(mp.servers.size());
                for (std::size_t i = 0; i < mp.servers.size(); ++i) {
                    const std::optional<net::Address> a =
                        net::parse_address(mp.servers[i].server.address);
                    if (!a) {
                        continue; // never answers: OFFLINE
                    }
                    std::string ip = a->host;
                    bool found_now = false;
                    if (!ip_ok(ip)) {
                        Lookup& l = look_up(a->host);
                        found_now = l.fresh;
                        l.fresh = false;
                        ip = l.ip;
                    }
                    if (ip.empty()) {
                        continue; // still looking, or not found: OFFLINE in time
                    }
                    asked_at[i] = ServerAt{ip, a->port};
                    if (lan_on && (ask_all || found_now)) {
                        lan.ask(net::Address{ip, a->port});
                    }
                }
                for (const net::LanGame& g : lan.found()) {
                    LanGame seen;
                    seen.host = g.reply.host;
                    seen.players = g.reply.players;
                    seen.max_players = g.reply.max_players;
                    // Another message protocol is another version, whatever it says.
                    seen.version =
                        g.reply.protocol == kNetProtocol ? g.reply.version : g.reply.version + "?";
                    seen.locked = g.reply.password;
                    seen.save = g.reply.save; // its co-op save (design/coop_saves.md)
                    (void)mp_server_answer(mp, asked_at, ServerAt{g.ip, g.port}, seen);
                }
            }
            // A join to a host name waits for its lookup on the joining screen (#388); CANCEL, or
            // leaving that screen, drops it.
            if (join_after && (!in_mp || mp.page != MpPage::Joining)) {
                join_after.reset();
            } else if (join_after) {
                const Lookup& l = look_up(join_after->host);
                if (l.done) {
                    const JoinAfter j = *join_after;
                    join_after.reset();
                    if (l.ip.empty()) {
                        mp_notice(mp, "CAN'T JOIN", "CAN'T FIND " + j.host, "", MpPage::Join);
                    } else {
                        join_game(j.address, j.password, net::Address{l.ip, j.port});
                    }
                }
            }
            // The lobby: a button that can't be chosen now isn't left lit (nor a pilot gone).
            if ((in_mp || mp_host) && (mp.page == MpPage::Lobby || mp.page == MpPage::Players)) {
                mp_settle(mp, lobby_view());
            }
            // A network game's pause page: no Restart; the host's has Players (#338 PR 7).
            menu.network = mp_host ? 2 : mp_join ? 1 : 0;
            if (mp.page == MpPage::Players && (!players_up() || menu.page == MenuPage::Closed)) {
                mp.page = MpPage::Lobby; // the menu under it went (the battle's end, say)
            }
            // Text input is on while a Multiplayer line is typed into (an on-screen keyboard where
            // there is one).
            if (in_mp && !tool_mode) {
                const bool typing_now = at_front && menu.page == MenuPage::Closed && mp_typing(mp);
                if (typing_now != SDL_TextInputActive(window)) {
                    if (typing_now) {
                        SDL_StartTextInput(window);
                    } else {
                        SDL_StopTextInput(window);
                    }
                }
            }

            if (at_front || in_hangar) {
                playing = false;
                // No flight under these screens: no engines (#407) or guns (#408), and nothing
                // held.
                engine_sounds.stop(sound_out);
                glide_sounds.stop(sound_out);
                gun_sounds.stop(sound_out);
                hit_sounds.stop(sound_out);
                blast_sounds.stop(sound_out);
                wound_sounds.stop(sound_out);
                hold_effects(EffectsHold::None);
                SDL_SetRenderTarget(renderer, screen.target);
                if (at_front && opts.show_mp) {
                    // Multiplayer's screens, from samples: the mock-ups (#338).
                    game::draw_mp_screen(renderer, opts.mp_screen, mp_sample_for(opts.mp_screen),
                                         screen.fit.w, screen.fit.h, true);
                } else if (at_front && in_mp) {
                    // Multiplayer's screens, live (core/mp_front.hpp).
                    MpSample m = front_sample(mp, the_lobby(), my_lobby_seat());
                    m.lobby_pilot_new = lobby_view().pilot_new_save; // (SAVE: the game knows)
                    m.lan_address = lan_address.empty() ? "?" : lan_address;
                    const bool caret = shot_mode || (SDL_GetTicks() / 400) % 2 == 0;
                    game::draw_mp_screen(renderer, screen_of(mp.page), m, screen.fit.w,
                                         screen.fit.h, caret);
                } else if (at_front && in_showcase) {
                    game::draw_showcase(renderer, showcase_art, showcase, progress, screen.fit.w,
                                        screen.fit.h);
                } else if (at_front && front.page == FrontPage::Slots) {
                    // The name's cursor blinks (always on in a shot).
                    const bool caret = shot_mode || (SDL_GetTicks() / 400) % 2 == 0;
                    game::draw_slots(renderer, slot_list, screen.fit.w, screen.fit.h, caret);
                } else if (at_front) {
                    game::draw_front(renderer, front, screen.fit.w, screen.fit.h, WOF_BUILD,
                                     slot_name.c_str());
                } else if (mp_hangar && in_showcase) {
                    // The multiplayer Hangar's PAINT: the save's looks of its planes.
                    game::draw_showcase(renderer, showcase_art, showcase, progress, screen.fit.w,
                                        screen.fit.h);
                } else {
                    hangar.refused =
                        refused_s > 0.0f; // INSUFFICIENT FUNDS (only multiplayer sets it)
                    game::draw_hangar(
                        renderer, hangar,
                        training_hangar && !inside_save ? all_owned(my_progress()) : my_progress(),
                        nation, settings.range, tuning.rules, units_of(settings.units, nation),
                        screen.fit.w, screen.fit.h, base_clock());
                }
                game::draw_menu(renderer, menu, settings, tuning.rules.weapon, screen.fit.w,
                                screen.fit.h); // the options, or Training Options
                if (rules_page) { // the slot's GAME RULES (#361), over the plane screen
                    game::draw_rules_page(renderer, slot_rules_ctx(), slot_rules, *rules_page, "",
                                          screen.fit.w, screen.fit.h);
                }
                if (opts.sp_rules) { // #361's mock-up: the save slot's GAME RULES
                    game::draw_rules_sample(renderer, alliance_of(nation) != Alliance::Axis,
                                            opts.sp_rules_locked, screen.fit.w, screen.fit.h);
                }
                draw_fit(screen.fit.w, screen.fit.h);
                if (offered) {
                    game::draw_pad_offer(renderer, pads.family(), pads.name_of(*offered),
                                         screen.fit.w, screen.fit.h);
                }
                // (A network game's test run waits here, hidden, for its battle.)
                if (shot_mode && !opts.host && opts.join == nullptr) {
                    exit_code = save_shot() ? exit_code : 1;
                    break;
                }
                // A network battle goes on while you're in the Hangar (at base, or a late
                // joiner's): the host flies everyone's commands (its own neutral), a
                // player's game keeps up with the host's. In real time: the clock runs on from
                // where these ticks were counted, so the frame's drawing and present() go into the
                // next frame's ticks, as in flight. (Restarted after present() instead, the battle
                // lost that time every frame and ran slow for everyone, #424.)
                bool battle_timed = false;
                if ((mp_host && host_link.in_game()) || (mp_join && joined)) {
                    const Uint64 bg_now = SDL_GetTicksNS();
                    const int due = step.advance(static_cast<std::int64_t>(bg_now - last));
                    last = bg_now;
                    battle_timed = true;
                    for (int t = 0; t < due; ++t) {
                        previous = world.bodies;
                        // The co-op opening's clock goes on in here too: it never holds the world.
                        if (intro.co_op && !intro_live(intro)) {
                            static_cast<void>(intro_tick(intro, tuning.intro, kTickSeconds));
                        }
                        if (mp_host) {
                            std::vector<InputCommand> all = host_link.commands(InputCommand{});
                            fly_bots(world, tuning.rules, all); // (#361 step 3)
                            wof::step(world, all, tuning.rules);
                            host_link.stepped(world, static_cast<float>(tuning.net.snapshot_hz));
                            host_ticked();
                        } else {
                            join_link.tick(InputCommand{}, tuning.rules);
                            world = join_link.world();
                            world.bodies[you] = join_link.drawn_own();
                        }
                        // Its blasts, fires and trails go on too, there when you're back.
                        effects.add(world.events, tuning.rules.weapon.blast_radius_u,
                                    static_cast<int>(std::lround(tuning.look.crater_max)));
                        effects.tick(kTickSeconds);
                        emit_trails(world, previous, effects, tuning.rules, tuning.look);
                    }
                }
                if (mp_host || mp_join) { // the lobby's news goes now, not a frame on
                    if (mp_host) {
                        host_link.flush();
                    } else {
                        join_link.flush();
                    }
                }
                present();
                if (!battle_timed) {
                    last = SDL_GetTicksNS(); // nothing flies under these screens
                }
                continue;
            }

            // The simulation's ticks: real time normally, exactly one a frame for --shot (and with
            // no input), so a screenshot is the same every time. When the run is over, it waits,
            // and while a menu is open (a screenshot flies on under one).
            const Uint64 now = SDL_GetTicksNS();
            // The end menu doesn't hold it: the fire and smoke play out under it.
            // Nor in multiplayer, where the battle never pauses (design/multiplayer.md).
            const bool held_still =
                menu.page != MenuPage::Closed && !run_ended && !shot_mode && !seated(world);
            // A player's game waiting to join flies nothing yet, shot or not.
            // (A network game's shot keeps real time, as the other end does.)
            const bool network = mp_host || mp_join;
            const int ticks = mp_join && !joined      ? 0
                              : shot_mode && !network ? 1
                              : held_still ? 0
                                           : step.advance(static_cast<std::int64_t>(now - last));
            const float frame_s = std::min(0.25f, static_cast<float>(now - last) / 1e9f);
            // (Held while the opening has the dashboard, and its strip, still down.)
            if (net_notice_s > 0.0f && panel_shown(intro, tuning.intro)) {
                net_notice_s -= frame_s;
            }
            last = now;
            // The keys held, less the one that closed the menu until it's let go (so choosing
            // Resume with Space doesn't drop a bomb).
            std::array<bool, kKeyCodes> keys{};
            int key_count = 0;
            const bool* state = SDL_GetKeyboardState(&key_count);
            std::copy(state, state + std::min(key_count, kScancodes), keys.begin());
            // The mouse's buttons after them (#445), less one still held from a menu (gated again:
            // the Hangar at base may have closed since, its time up).
            gate_mouse();
            const std::uint32_t mouse_held =
                has_focus() ? mouse_gate.flight(SDL_GetMouseState(nullptr, nullptr)) : 0u;
            for (int b = 1; b <= kMouseButtons; ++b) {
                keys[static_cast<std::size_t>(mouse_code(b))] =
                    (mouse_held & SDL_BUTTON_MASK(b)) != 0u;
            }
            // Nor the ones Steam holds for your pad: LB's Left Ctrl would close the throttle.
            for (std::size_t k = 0; k < keys.size(); ++k) {
                const std::optional<EchoKey> twin = k < static_cast<std::size_t>(kScancodes)
                                                        ? echo_key(static_cast<SDL_Scancode>(k))
                                                        : std::nullopt;
                keys[k] = keys[k] && !(twin && pad_echo.echoing(*twin));
            }
            for (const int b : {SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT}) {
                if (pad_echo.echoing(*echo_click(static_cast<std::uint8_t>(b)))) {
                    keys[static_cast<std::size_t>(mouse_code(b))] = false;
                }
            }
            if (closed_by > 0 && closed_by < static_cast<int>(keys.size())) {
                if (keys[static_cast<std::size_t>(closed_by)]) {
                    keys[static_cast<std::size_t>(closed_by)] = false;
                } else {
                    closed_by = 0;
                }
            }
            if (paused) {
                switch_pressed = false;
                next_pressed = false;
                target_pressed = false;
                extinguish_pressed = false;
                sos_pressed = false;
            }
            // Your gauge goes by the rule your rounds do: the host's, or your own (#441).
            tuning.rules.height_rule = your_height_rule(world, settings.your_aim);
            InputCommand scripted;
            scripted.guns = opts.hold_fire;
            scripted.cannons = opts.hold_fire;
            scripted.heavy = opts.hold_bomb;
            // After a crash of yours the battle goes on a moment before the death screen
            // (look.death_wait_s), so you see your plane burning on the ground.
            // In multiplayer the battle goes on regardless: your seat respawns (core/seats.hpp).
            const auto stepping = [&]() {
                return seated(world) ||
                       (!run_ended &&
                        (world.bodies[you].outcome == Outcome::Flying ||
                         !death_screen_due(world.bodies[you], dying_s, tuning.look.death_wait_s)));
            };
            for (int t = 0; t < ticks && stepping(); ++t) {
                // The run's opening (#233): the world takes no tick, so nothing moves and nothing
                // is read, until your controls are live. From its arrival at its spot your plane
                // flies on, with no controls, while the dashboard slides in and the needles come
                // up; nothing else does. Pausing stops the clock too: a paused game has no ticks.
                // (Singleplayer and training: the co-op opening never holds the world, below.)
                if (!intro_tick(intro, tuning.intro, kTickSeconds) && intro_holds_world(intro)) {
                    if (intro_flying(intro, tuning.intro)) {
                        previous = world.bodies;
                        const std::array<InputCommand, 1> hands_off = {InputCommand{}};
                        fly_players(world, hands_off, tuning.rules);
                        camera.follow(world.bodies[you], tuning.camera,
                                      static_cast<float>(world_height()),
                                      ground_size(world.bodies[you].z));
                    }
                    holds = Holds{};
                    tapped = {};
                    switch_pressed = false;
                    next_pressed = false;
                    target_pressed = false;
                    extinguish_pressed = false;
                    sos_pressed = false;
                    continue;
                }
                // The co-op opening (design/multiplayer.md): the battle runs (a network game never
                // pauses), but your controls do nothing yet: your plane flies hands-off, as every
                // player's own game flies theirs (its rules are core's, start_opening).
                const bool hands_off = !intro_live(intro);
                if (hands_off) {
                    holds = Holds{};
                    tapped = {};
                    switch_pressed = false;
                    next_pressed = false;
                    target_pressed = false;
                    extinguish_pressed = false;
                    sos_pressed = false;
                }
                if (world.bodies[you].outcome != Outcome::Flying) {
                    dying_s += kTickSeconds;
                }
                previous = world.bodies;
                InputCommand asked = hands_off ? InputCommand{} : scripted;
                bool sighted_pressed = false;
                if (!shot_mode && !hands_off) {
                    PadState pad = pad_now;
                    pad.buttons = pad_gate.flight(pad.buttons);
                    const auto down = [&](Action a) {
                        const KeyPair& k = settings.keys[static_cast<std::size_t>(a)];
                        const auto button = pad_button_of(settings.pad, a);
                        return tapped[static_cast<std::size_t>(a)] ||
                               (k.main != kNoKey && keys[static_cast<std::size_t>(k.main)]) ||
                               (k.alt != kNoKey && keys[static_cast<std::size_t>(k.alt)]) ||
                               (button && pad.down(*button));
                    };
                    const auto target = holds.target.update(down(Action::NextTarget), kTickSeconds);
                    target_pressed = target_pressed || target.tap;
                    sighted_pressed = target.hold;
                    extinguish_pressed =
                        holds.extinguish.update(down(Action::Extinguish), kTickSeconds).hold;
                    sos_pressed = holds.sos.update(down(Action::Sos), kTickSeconds).hold;
                    tapped = {};
                    asked = combine_fire(
                        merge_commands(game::read_command(settings, keys.data(), switch_pressed,
                                                          next_pressed, extinguish_pressed,
                                                          sos_pressed, pads.any()),
                                       pad_command(pad, settings.pad)),
                        settings.combined_fire);
                }
                // Yours in your seat's place; in a --seats shot the others fly hands-off.
                std::vector<InputCommand> commands(std::max(world.seats.size(), you + 1));
                commands[you] = hands_off ? InputCommand{}
                                          : assist(steering, aim_in(), tuning.rules, you, lock.body,
                                                   auto_targeting_in_use(settings), asked);
                switch_pressed = false;
                next_pressed = false;
                extinguish_pressed = false;
                sos_pressed = false;
                if (mp_join) {
                    // A player's game: yours flown on now, the rest as the host has them.
                    if (joined) {
                        join_link.tick(commands[you], tuning.rules);
                        world = join_link.world();
                        world.bodies[you] = join_link.drawn_own();
                    }
                } else if (mp_host && host_link.in_game()) {
                    std::vector<InputCommand> all = host_link.commands(commands[0]);
                    fly_bots(world, tuning.rules, all); // the bots' seats (#361 step 3)
                    wof::step(world, all, tuning.rules);
                    host_link.stepped(world, static_cast<float>(tuning.net.snapshot_hz));
                    host_ticked(); // landings banked, looks earned, Hangar picks fitted
                } else {
                    // (A host's battle that's over plays out its fire and smoke under its end; a
                    // --seats shot's bots fly too.)
                    fly_bots(world, tuning.rules, commands);
                    wof::step(world, commands, tuning.rules);
                }
                // Waiting to respawn or join: the view follows a teammate (the next if they go
                // down).
                if (spectating() &&
                    (watching < 0 || static_cast<std::size_t>(watching) >= world.bodies.size() ||
                     world.bodies[static_cast<std::size_t>(watching)].outcome != Outcome::Flying)) {
                    watching = next_watch(watching < 0 ? static_cast<int>(you) : watching, 1);
                }
                // In the co-op opening the camera waits for the leader, then glides to you.
                const Body framed =
                    opening_eye(intro, tuning.intro, world.bodies[0], world.bodies[view_body()]);
                camera.follow(framed, tuning.camera, static_cast<float>(world_height()),
                              ground_size(framed.z));
                const int points_before = score.points;
                if (training) {
                    range_tick(range, world, tuning.rules, flown, nation);
                } else if (seated(world)) {
                    score = world.seats[you].score; // step() scored every seat (core/seats.hpp)
                } else {
                    score_tick(score, world, score_params(tuning.rules.score, world.match.rules),
                               kTickSeconds);
                }
                update_lock(lock, world, you, target_pressed, sighted_pressed);
                target_pressed = false;
                effects.add(world.events, tuning.rules.weapon.blast_radius_u,
                            static_cast<int>(std::lround(tuning.look.crater_max)));
                effects.tick(kTickSeconds);
                // The tick's hits, for their sound (#408).
                hit_sounds.collect(sound_out, world, tuning.rules, static_cast<int>(you),
                                   static_cast<int>(view_body()), gun_clocks());
                blast_sounds.collect(sound_out, world, previous, tuning.rules, tuning.look,
                                     static_cast<int>(you), gun_clocks());
                own_blast_s = std::max(0.0f, own_blast_s - kTickSeconds);
                for (const Event& ev : world.events) {
                    if (ev.kind == EventKind::BlastHitPlane && ev.who == static_cast<int>(you) &&
                        ev.by == static_cast<int>(you)) {
                        own_blast_s = 2.0f;
                        own_blast_damage = ev.damage;
                    }
                }
                emit_trails(world, previous, effects, tuning.rules, tuning.look);
                banner_s = std::max(0.0f, banner_s - kTickSeconds);
                if (opts.kill_feed == 0) { // (a shot's samples stay)
                    feed.tick(kTickSeconds);
                    points_sum.tick(score.points, kTickSeconds);
                }
                bool raid_now = false; // a raid's warning outranks its wave's
                for (const Event& ev : world.events) {
                    raid_now = raid_now || ev.kind == EventKind::RaidArrived;
                }
                for (const Event& ev : world.events) {
                    if (ev.kind == EventKind::RaidArrived) {
                        const Body& me = world.bodies[you];
                        const float bearing =
                            std::atan2(ev.x - me.x, ev.y - me.y) * 180.0f / 3.14159265f;
                        constexpr std::array<const char*, 8> kWays = {
                            "NORTH", "NORTH-EAST", "EAST", "SOUTH-EAST",
                            "SOUTH", "SOUTH-WEST", "WEST", "NORTH-WEST"};
                        const auto way = static_cast<std::size_t>(
                            std::lround(wrap_heading(bearing) / 45.0f) % 8);
                        banner = format("BOMBERS: %d AT %s, %s", static_cast<int>(ev.damage),
                                        height_text(ev.z, units_of(settings.units, nation)).c_str(),
                                        kWays[way]);
                        if (ev.by > 0) {
                            banner += format(", %d ESCORT%s", ev.by, ev.by == 1 ? "" : "S");
                        }
                        banner_s = 6.0f;
                    } else if (ev.kind == EventKind::FlakDown && ev.by == static_cast<int>(you)) {
                        banner = training || !score.earns ? std::string("FLAK GUN DESTROYED")
                                                          : format("FLAK GUN DESTROYED  +%d",
                                                                   score.points - points_before);
                        banner_s = 2.0f;
                    } else if (ev.kind == EventKind::BomberThrough && !training) {
                        banner = format("BOMBER REACHED YOUR BASE (%d)", world.waves.through);
                        if (world.base.closed_s > 0.0f &&
                            !world.base.pending) { // (as the core adds)
                            banner += format("   RUNWAY +%.0f S",
                                             static_cast<double>(tuning.rules.base.bomber_delay_s));
                        }
                        banner_s = 4.0f;
                    } else if (ev.kind == EventKind::SosRefused) {
                        // A bot said no to an SOS (#361 step 3B): the strip says so (owner),
                        // OSPREY CALLS SOS - ROBIN SAYS NO.
                        const auto named = [&](int s) {
                            const auto i = static_cast<std::size_t>(std::max(0, s));
                            return i < seat_names.size() && !seat_names[i].empty()
                                       ? seat_names[i]
                                       : "PILOT " + std::to_string(i + 1);
                        };
                        net_notice = sos_refused_message(named(ev.who), named(ev.by));
                        net_notice_s = 4.0f;
                    } else if (ev.kind == EventKind::SosCalled) {
                        banner = "SOS: RUNWAY OPEN, ESCORT ON THE WAY";
                        banner_s = 4.0f;
                    } else if (ev.kind == EventKind::RunwayOpened) {
                        // A wave's clear opening it (Runway Usage Once, #361): both on the line.
                        const bool cleared = std::any_of(
                            world.events.begin(), world.events.end(),
                            [](const Event& x) { return x.kind == EventKind::WaveCleared; });
                        banner =
                            cleared && banner_s > 0.0f ? banner + "   RUNWAY OPEN" : "RUNWAY OPEN";
                        banner_s = std::max(banner_s, 3.0f);
                    } else if (ev.kind == EventKind::EscortArrived) {
                        banner = "ESCORT ARRIVED";
                        banner_s = 3.0f;
                    } else if (ev.kind == EventKind::WaveArrived && !raid_now) {
                        const int count = static_cast<int>(ev.damage);
                        banner =
                            format("WAVE %d: %d ENEMY FIGHTER%s AT %s", ev.who, count,
                                   count == 1 ? "" : "S",
                                   height_text(ev.z, units_of(settings.units, nation)).c_str());
                        banner_s = 4.0f;
                    } else if (ev.kind == EventKind::PlaneLost) {
                        // A row of the kill feed (#469): the host's word in a network game.
                        if (const std::optional<Loss> loss = loss_of(ev)) {
                            feed.add(feed_row(*loss, world, static_cast<int>(you), seat_names));
                        }
                    } else if (ev.kind == EventKind::EnemyDown && feeding()) {
                        // The feed says it, and the bar adds up its points.
                    } else if (ev.kind == EventKind::EnemyDown && ev.who >= 0 &&
                               static_cast<std::size_t>(ev.who) < world.bodies.size()) {
                        // (In a network game the plane is the host's word: checked.)
                        const char* how = downed_by(world.bodies[static_cast<std::size_t>(ev.who)]);
                        const auto downs = std::count_if(
                            world.events.begin(), world.events.end(),
                            [](const Event& x) { return x.kind == EventKind::EnemyDown; });
                        const std::string what =
                            downs > 1 ? format("%d ENEMIES DOWN", static_cast<int>(downs))
                            : ev.by > 0 && seat_of(world, ev.by) < 0
                                ? std::string("YOUR ESCORT GOT ONE")
                                : std::string("ENEMY DOWN");
                        banner = training || !score.earns ? format("%s: %s", what.c_str(), how)
                                                          : format("%s: %s  +%d", what.c_str(), how,
                                                                   score.points - points_before);
                        banner_s = 2.0f;
                    } else if (ev.kind == EventKind::Fire && ev.who == static_cast<int>(you)) {
                        const auto change = static_cast<FireChange>(std::lround(ev.damage));
                        if (change != FireChange::Caught) {
                            banner = change == FireChange::BlownOut ? "FIRE BLOWN OUT"
                                     : change == FireChange::Limp ? "FIRE OUT: ENGINE IN LIMP MODE"
                                                                  : "FIRE OUT";
                            banner_s = 3.0f;
                        }
                    } else if (ev.kind == EventKind::WaveCleared) {
                        // After whatever finished it off, if that notice is still up.
                        const std::string done = format("WAVE %d CLEARED", ev.who);
                        banner = banner_s > 0.0f ? banner + "   " + done : done;
                        banner_s = 4.0f;
                        // Every wave up to it is down: the Tour Complete goals count these
                        // (#290), never a wave called early over a straggler.
                        cleared_wave = std::max(cleared_wave, ev.who);
                    }
                }
                // Unlocks are a save's: a network game's go to its multiplayer saves (host_ticked).
                if (!training && !mp_host && !mp_join) {
                    note_unlocks(); // after the tick's kills and clears
                }
                // The paint looks unlocked, on the strip in turn (a network game's earned into its
                // multiplayer save, as the host's copy says).
                show_unlocks();
                // Singleplayer's base and death screens; multiplayer's landings, respawns and base
                // panel are the seats' (core/seats.hpp, and its screens with the game's wiring).
                if (!run_ended && !at_base && !seated(world) &&
                    world.bodies[you].outcome != Outcome::Flying) {
                    if (got_home(world.bodies[you])) {
                        arrive();
                    } else if (death_screen_due(world.bodies[you], dying_s,
                                                tuning.look.death_wait_s)) {
                        end_run();
                    }
                }
            }
            // A network game sends what the ticks queued (commands, snapshots) now, not a frame on.
            if (mp_host) {
                host_link.flush();
            } else if (mp_join) {
                join_link.flush();
            }
            // The run is over and the world waits (the ticks above stop).
            const bool waiting = !stepping();
            if (waiting && !shot_mode && !held_still) {
                // But the fire and smoke play out on the death screen. A menu, the base's too,
                // holds them still (owner, 2026-12-04).
                effects.tick(frame_s);
            }
            // A waiting world is drawn as its last tick left it: between ticks, the view, planes
            // and bombs rocked by a tick's flight as the time went by (#324).
            // The run's opening (#233) holds it still until your plane flies on from its arrival.
            const bool opening = !intro_live(intro);
            // (The co-op opening never holds the world: it's drawn moving like any tick.)
            const bool held = intro_holds_world(intro);
            const float alpha = shot_mode || waiting || (held && !intro_flying(intro, tuning.intro))
                                    ? 1.0f
                                    : step.alpha();
            // The rest of the scene (the drones in training) holds still, drawn as it stands.
            const float scene_alpha = held ? 1.0f : alpha;

            // The world into the play area's target: 1:1 in its art pixels at your height, the
            // ground shrinking as you climb and everything else by its depth (design/planes.md).
            const ViewFit& fit = screen.fit;
            const ViewFit& area = screen.world;
            const int ui_h = std::max(60, fit.h - kPanelH); // the view above the dashboard
            const Body plane = between(previous[you], world.bodies[you], alpha);
            // The plane the view is framed from: yours, or the teammate you watch while you wait
            // to respawn or join (its height sizes the view, its shakes and jolts shake it, and the
            // edge arrows measure from it). The dashboard stays yours.
            const std::size_t eye_body = view_body();
            const Body eye = eye_body == you ? plane
                             : eye_body < previous.size()
                                 ? between(previous[eye_body], world.bodies[eye_body], alpha)
                                 : world.bodies[eye_body];
            ViewXf xf = make_view(camera.focus(alpha), eye.z, tuning.look.zoom_height_u,
                                  tuning.look.zoom_at_ceiling, area.w, area.h, camera.drop(alpha),
                                  highest_ceiling(tuning.rules), tuning.look.zoom_at_top);
            // Close to stalling, the view shakes by a pixel (design/flight.md, Stall speed).
            if (stall_warning(world.bodies[eye_body],
                              plane_of(tuning.rules, world.bodies[eye_body]).flight)) {
                xf.cx += (world.tick / 3) % 2 == 0 ? 1.0f : 0.0f;
                xf.cy += (world.tick / 4) % 2 == 0 ? 1.0f : 0.0f;
            }
            // A bomb going off near you jolts it too, a pixel or two (design/bomb_effects.md).
            const ShakePx jolt =
                effects.shake(world.bodies[eye_body].x, world.bodies[eye_body].y,
                              world.bodies[eye_body].z, static_cast<std::uint32_t>(world.tick / 2));
            xf.cx += static_cast<float>(jolt.x);
            xf.cy += static_cast<float>(jolt.y);
            // The run's opening (#233): until the dashboard is in, the ground runs down into its
            // strip. Your plane is drawn flying in from below the view to where it holds at the
            // start: south of there by the start speed times the time it has left, and the length
            // of that fly-in is how long the plane and its shadow need, at that speed, to get
            // from clear of the view's bottom to their places (core/intro.hpp). From there it
            // really flies, and the camera follows.
            // (In the co-op opening the formation really flies in: nothing is drawn out of place.)
            Body shown = plane;
            const IntroPhase opening_phase = intro_phase(intro, tuning.intro);
            if (!intro.co_op &&
                (opening_phase == IntroPhase::Wait || opening_phase == IntroPhase::FlyIn)) {
                const float away = intro_distance_u(xf, plane.x, plane.y, plane.z, screen.full.h);
                intro_set_fly_in(intro, tuning.intro, fly_in_seconds(away, plane.speed_u_s));
                float to_fly_s = fly_in_remaining_s(intro, tuning.intro);
                if (opening_phase == IntroPhase::FlyIn && !shot_mode) {
                    // Partway to the next tick, so it moves smoothly on a quicker screen.
                    to_fly_s = std::max(0.0f, to_fly_s - step.alpha() * kTickSeconds);
                }
                shown.y -= plane.speed_u_s * to_fly_s;
            }
            strip_open = panel_slide(intro, tuning.intro) > 0.0f;
            const ViewFit& ground_fit = strip_open ? screen.full : area;
            sprites.pump();
            SDL_SetRenderTarget(renderer, screen.play);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            draw_ground(renderer, screen, ground, far_ground, xf, ground_fit.w, ground_fit.h);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            // Every plane by body, partway between ticks like yours (yours is drawn as `plane`).
            std::vector<Body> drawn;
            drawn.reserve(world.bodies.size());
            for (std::size_t i = 0; i < world.bodies.size(); ++i) {
                drawn.push_back(i < previous.size() ? between(previous[i], world.bodies[i], alpha)
                                                    : world.bodies[i]);
            }
            // The engines (#407): heard from your cockpit while the view follows your plane flying
            // with its engine running; else from the camera, riding with the plane the view
            // follows (the teammate you watch, your plane where it fell or landed), with no bed.
            // As the view draws them; held while a menu holds the battle or a singleplayer world
            // waits (the base panel, the death and end screens).
            hold_effects(held_still                           ? EffectsHold::Paused
                         : !waiting                           ? EffectsHold::None
                         : sounds_fade_out(world.bodies[you]) ? EffectsHold::Ending
                                                              : EffectsHold::Paused);
            const Listener listener{static_cast<int>(you), static_cast<int>(eye_body), xf,
                                    static_cast<float>(area.w)};
            // A type volume at 0 takes no voices (#408, design/sound_guns.md, Type volumes in the
            // drop order): the engines stop, and start again as it comes back up.
            // In a joined game your plane flies on its own ticks, ahead of the world shown, so its
            // engine's revs and its guns' rounds run on those: late snapshots never hold them.
            const ClientSync* sync = mp_join && joined ? &join_link.sync() : nullptr;
            const auto world_tick = static_cast<std::uint32_t>(world.tick);
            const std::uint32_t own_tick = sync != nullptr ? sync->sequence() : world_tick;
            // What gun_clocks() goes with: in a joined game the planes as the link has them now, as
            // a snapshot can be in before the tick that copies it into `world`.
            const World& fired = sync != nullptr ? sync->world() : world;
            // Your own wounds first (#410): the shock and the dullness on everything below, and the
            // numbers it's all heard with (your cockpit's own cutoffs lower, in SIMULATION). Your
            // plane as the link has it, so a wound and how late its news is come together.
            const SoundParams heard_with =
                wound_sounds.update(sound_out, fired.bodies, listener, tuning.sound,
                                    settings.sound_mode, gun_clocks(), settings.wind_cues_volume);
            if (settings.engines_volume > 0) {
                engine_sounds.update(sound_out, sound_library, drawn, tuning.rules, listener,
                                     heard_with, settings.sound_mode,
                                     sync != nullptr ? RevsClocks::client(own_tick, world_tick)
                                                     : RevsClocks::world(world_tick),
                                     tuning.revs);
            } else {
                engine_sounds.stop(sound_out);
            }
            // And gliding or falling with none (#410): the wind at the Wind & Cues volume, your
            // propeller at the Engines'.
            glide_sounds.update(sound_out, drawn, tuning.rules, listener, heard_with,
                                settings.sound_mode, own_tick, settings.engines_volume,
                                settings.wind_cues_volume, engine_sounds.others(),
                                engine_sounds.waiting());
            // Your guns (#408): your plane's rounds each tick, from the world as it stands (each
            // GunState::fired difference), heard from your cockpit; every other firing plane's by
            // where the view draws it; none at a Guns volume of 0. In a joined game your gunner's
            // rounds come with the host's news of you, and the others' with the tick shown: the
            // planes and the clocks both as the link has them now (`fired`, above).
            gun_sounds.update(sound_out, GunScene{fired.bodies, drawn, fired.rounds}, tuning.rules,
                              listener, heard_with, settings.sound_mode, gun_clocks(),
                              settings.guns_volume, engine_sounds.waiting());
            // And the hits of the frame's ticks (#408), after the guns: on you, yours on others,
            // others' on others by where the view draws them.
            hit_sounds.update(sound_out, drawn, listener, heard_with, settings.sound_mode,
                              gun_clocks(), settings.guns_volume, engine_sounds.waiting());
            // And the bombs (#409): the blasts whose sound has reached you, and those falling.
            blast_sounds.update(sound_out, drawn, world, tuning.rules, gun_clocks(), listener,
                                heard_with, settings.sound_mode, settings.explosions_volume,
                                engine_sounds.waiting());
            draw_scene(renderer, xf, world, shown, drawn, you, sprites, bomb_sprites, effects,
                       tuning, marker && !opening, scene_alpha);
            if (overlay) {
                draw_pilot_labels(renderer, xf, world, drawn);
            }
            draw_name_tags(renderer, xf, world, drawn, you, seat_names);

            // The targeting aid: a bracket on the locked enemy, and its arrow white.
            const int locked = settings.targeting ? lock.body : -1;
            const bool auto_holding = steering.holding && steering.target == locked &&
                                      auto_targeting_in_use(settings) != AutoTargeting::Off &&
                                      plane.outcome == Outcome::Flying;
            if (!opening && locked >= 0 && static_cast<std::size_t>(locked) < drawn.size() &&
                static_cast<std::size_t>(locked) != you && plane.outcome == Outcome::Flying) {
                draw_target_bracket(renderer, xf, drawn[static_cast<std::size_t>(locked)],
                                    auto_holding);
            }
            // Its height chevrons (#394): on every plane and practice drone, near or far (#418),
            // where you are against each.
            if (settings.targeting && !opening && plane.outcome == Outcome::Flying) {
                const float margin = height_aid_margin_u(
                    tuning.rules.weapon, your_height_rule(world, settings.your_aim));
                const float full_u = tuning.look.height_aid_full_u;
                const std::vector<int> aid = height_aid_sides(world, you);
                for (std::size_t i = 0; i < aid.size() && i < drawn.size(); ++i) {
                    if (aid[i] == kNoArrow) {
                        continue;
                    }
                    const ChevronPlace mark = chevron_place(plane.z, drawn[i].z, margin, full_u);
                    draw_height_aid(renderer, xf, drawn[i], mark,
                                    sdl_colour(height_aid_colour(aid[i], mark.level)));
                }
                for (const Target& t : world.targets) {
                    if (!drone_aided(t)) {
                        continue;
                    }
                    const Target seen = target_between(t, tuning.rules.targets, scene_alpha);
                    Body d;
                    d.x = seen.x;
                    d.y = seen.y;
                    d.z = seen.z;
                    const ChevronPlace mark = chevron_place(plane.z, d.z, margin, full_u);
                    draw_height_aid(renderer, xf, d, mark,
                                    sdl_colour(height_aid_colour(kEnemyArrows, mark.level)));
                }
            }
            // No edge arrows while the run is opening (#233), and none sliding on from the view of
            // another plane.
            if (opening || eye_body != arrows_from) {
                edge_arrows.clear();
                arrows_from = eye_body;
            }
            if (!opening) {
                draw_edge_arrows(renderer, edge_arrows, xf, eye, drawn, arrow_sides(world, you),
                                 area.w, area.h, locked,
                                 shot_mode ? static_cast<float>(ticks) * kTickSeconds : frame_s);
            }

            // The view over it, clear above the dashboard.
            playing = true;
            SDL_SetRenderTarget(renderer, screen.target);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
            SDL_RenderClear(renderer);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

            // The dashboard: every gauge and warning (design/dashboard.md), in your plane's
            // nation's style (in training that can be the other one).
            const Nation flying_for = training ? plane_type(plane.type).nation : nation;
            PanelState gauges =
                panel_state(world, you, previous[you], plane, tuning.rules, flying_for);
            // Your engines' revs (core/engine_revs.hpp, #419), which the tachometer reads: on your
            // own ticks, as your engine's sound (#408, decided 43).
            const Body& turning = world.bodies[you];
            // Idling at its engine family's spec idle over its rated rpm, so the needle and the
            // sound idle together (#419, build plan C); a family on its recipe at revs.idle_share.
            RevsInput turning_in = revs_input(turning);
            const EngineSound turning_engine = body_engine(turning, tuning.rules);
            const game::EngineSpecEntry& turning_spec =
                sound_library.engine_specs()[static_cast<std::size_t>(turning_engine.family)];
            turning_in.idle_share =
                idle_share_of(turning_spec.ok() ? turning_spec.parse.spec.idle_rpm : 0,
                              turning_engine.rpm, tuning.revs.idle_share);
            revs.update(turning_in, own_tick, tuning.revs);
            gauges.revs = revs.all();
            const AutoLevel level_now = auto_level_in_use(settings, pads.any()); // #325
            gauges.assisted =
                level_now == AutoLevel::Assisted || level_now == AutoLevel::AssistGlide;
            gauges.own_blast = own_blast_s > 0.0f;
            // A fuel leak makes the FUEL lamp blink, faster the worse it is.
            const Body& leaking = world.bodies[you];
            gauges.leak_blink_hz =
                leak_blink_hz(leak_share(leaking, plane_of(tuning.rules, leaking).damage,
                                         tuning.rules.damage.leak_tank_s),
                              tuning.look.fuel_blink_slow_hz, tuning.look.fuel_blink_fast_hz);
            // Screenshots always read ten past ten, so they come out the same.
            const ClockTime clock = shot_mode ? ClockTime{10, 10} : local_time();
            gauges.clock_h = clock.hour;
            gauges.clock_m = clock.minute;
            gauges.targeting = settings.targeting;
            gauges.auto_holding = auto_holding;
            if (glass_panel(gauges.panel)) {
                gauges.radar = radar_picture(world, you, settings.targeting ? lock.body : -1,
                                             kRadarMiles[static_cast<std::size_t>(radar_range)],
                                             tuning.rules.scale);
            }
            if (settings.targeting && plane.outcome == Outcome::Flying) {
                const AimSolution aim = aim_at(aim_in(), tuning.rules, you, lock.body);
                gauges.locked = aim.locked;
                gauges.aim_turn_deg = aim.turn_deg;
                gauges.aim_pitch_deg = aim.pitch_deg;
                gauges.target_ft = aim.range_u * ground_feet(tuning.rules);
                gauges.lead = aim.lead;
                gauges.on_target = aim.on_target;
            }
            int hits = 0;
            for (const Target& t : world.targets) {
                hits += t.hits;
            }
            MessageInput said;
            said.edge_countdown_s =
                plane.outcome == Outcome::Flying ? plane.edge_countdown_s : -1.0f;
            said.own_blast_s = own_blast_s;
            said.own_blast_damage = own_blast_damage;
            said.going_down = plane.damage.going_down && plane.outcome == Outcome::Flying;
            if (said.going_down) {
                said.downed_by = downed_by(plane);
            }
            if (plane.outcome == Outcome::Flying) {
                said.engine_out = stop_reason(plane);
            }
            said.edge_warning = plane.edge_warning;
            // The runway: turned back, or flying toward the edge with it closed.
            const BaseState& base = world.base;
            if (plane.outcome == Outcome::Flying) {
                said.turning_back = world.bodies[you].turning_back;
                const float reach = std::max(plane.speed_u_s, 60.0f) * tuning.rules.base.warning_s;
                const bool southward = std::cos(plane.heading_deg * 3.14159265f / 180.0f) < 0.0f;
                if (runway_shut(base) && southward && plane.y <= reach) {
                    said.runway_warn_s = base.closed_s;
                    said.runway_once = base.shut_for_wave; // Once: until the wave's clear (#361)
                    const KeyPair& call = settings.keys[static_cast<std::size_t>(Action::Sos)];
                    const int code = call.main != kNoKey ? call.main : call.alt;
                    if (sos_available(world, static_cast<int>(you)) && code != kNoKey) {
                        said.sos_key = game::key_label(code);
                    }
                }
            }
            if (on_fire(world.bodies[you]) && plane.outcome == Outcome::Flying) {
                const KeyPair& pull = settings.keys[static_cast<std::size_t>(Action::Extinguish)];
                const int code = pull.main != kNoKey ? pull.main : pull.alt;
                said.fire = true;
                said.bottles = world.bodies[you].damage.bottles;
                said.extinguish_key = code != kNoKey ? game::key_label(code) : std::string{};
            }
            said.notice = banner;
            said.notice_s = banner_s;
            if (opts.kill_feed > 0) {
                points_sum.reset(1240);
                points_sum.tick(1360, 0.0f);
            }
            if (feeding() && points_sum.added() > 0) {
                said.status_accent = " + " + grouped(static_cast<float>(points_sum.added()), 1);
            }
            said.status =
                training
                    ? std::string("TRAINING RANGE")
                    : format("WAVE %d   KILLS %d   POINTS %s", world.waves.current,
                             world.waves.kills,
                             feeding() ? points_sum.text().c_str()
                                       : grouped(static_cast<float>(score.points), 1).c_str()) +
                          (score.chain > 1
                               ? format("   CHAIN x%.1f", static_cast<double>(chain_multiplier(
                                                              score.chain, tuning.rules.score)))
                               : std::string{}) +
                          (world.targets.empty() ? std::string{} : format("   HITS %d", hits));
            // A wave that's gone on too long: the next is yours to call.
            if (can_call_wave(world, tuning.rules)) {
                const KeyPair& keys_for = settings.keys[static_cast<std::size_t>(Action::NextWave)];
                const int code = keys_for.main != kNoKey ? keys_for.main : keys_for.alt;
                said.offer = code != kNoKey
                                 ? "PRESS " + game::key_label(code) + " FOR THE NEXT WAVE"
                                 : std::string("BIND A NEXT WAVE KEY (ESC, CONTROLS)");
                if (game::ui::prompting()) {
                    const auto button = pad_button_of(settings.pad, Action::NextWave);
                    said.offer =
                        button ? std::string("PRESS ") + pad_token(*button) + " FOR THE NEXT WAVE"
                               : std::string("BIND A NEXT WAVE BUTTON");
                }
            }
            const auto filling = [&](const HoldTimer& hold, const char* name, bool matters,
                                     Tone tone = Tone::Warning) {
                const auto share = hold.share();
                if (said.hold_name.empty() && matters && share) {
                    said.hold_name = name;
                    said.hold_share = *share;
                    said.hold_tone = tone;
                }
            };
            const Body& flown_now = world.bodies[you];
            filling(holds.extinguish, "EXTINGUISHER",
                    on_fire(flown_now) && flown_now.damage.bottles > 0);
            // Your own SOS, or confirming a teammate's call (even with your own spent under Once
            // per Player, #361).
            const SosRequest& asked_now = world.match.sos;
            const bool confirming = seated(world) && asked_now.caller >= 0 &&
                                    asked_now.caller != static_cast<int>(you) &&
                                    ((asked_now.confirmed >> you) & 1u) == 0u;
            filling(holds.sos, "SOS",
                    runway_shut(world.base) &&
                        (sos_available(world, static_cast<int>(you)) || confirming));
            constexpr const char* kSighting = "SIGHTING TARGET";
            filling(holds.target, kSighting, true, Tone::Notice); // no emergency (#472)
            if (shot_mode) {
                said.hold_name = opts.hold_name;
                said.hold_share = opts.hold_share;
                said.hold_tone = opts.hold_name == kSighting ? Tone::Notice : Tone::Warning;
            }
            // Touched the pad last: its buttons stand where the keys' names would.
            if (game::ui::prompting()) {
                const auto token = [&](Action a) {
                    const auto b = pad_button_of(settings.pad, a);
                    return b ? std::string(1, pad_token(*b)) : std::string{};
                };
                if (!said.sos_key.empty()) {
                    said.sos_key = token(Action::Sos);
                }
                said.extinguish_key = token(Action::Extinguish);
            }
            const Message message = panel_message(said);
            gauges.message = message.text;
            gauges.tone = message.tone;
            if (opts.show_mp && opts.mp_screen == MpScreen::Spectate) {
                // The respawn view's mock-up: its words on the strip (#338).
                const MpSample sample = mp_sample();
                gauges.message =
                    spectate_message(sample.scores[static_cast<std::size_t>(sample.watching)].name,
                                     sample.respawn_s);
                gauges.tone = Tone::Notice;
            }
            if (mp_host || mp_join) {
                // A network game's words on the strip: its news, the respawn view, a late joiner's
                // wait, and a teammate's SOS waiting for you to confirm it (design/multiplayer.md).
                const SeatState seat_state = my_state();
                const auto name_of = [&](std::size_t s) {
                    return s < seat_names.size() && !seat_names[s].empty()
                               ? seat_names[s]
                               : "PILOT " + std::to_string(s + 1);
                };
                const SosRequest& asked = world.match.sos;
                if (net_notice_s > 0.0f && !net_notice.empty()) {
                    gauges.message = net_notice;
                    gauges.tone = Tone::Notice;
                } else if (seat_state == SeatState::Down) {
                    const std::size_t seen = view_body();
                    gauges.message =
                        spectate_message(seen != you ? name_of(seen) : "NOBODY",
                                         world.seats[you].timer_s, world.match.rules.life);
                    gauges.tone = Tone::Notice;
                } else if (seat_state == SeatState::Joining) {
                    const std::size_t seen = view_body();
                    gauges.message = joining_message(seen != you ? name_of(seen) : "");
                    gauges.tone = Tone::Notice;
                } else if (seat_state == SeatState::Flying && asked.caller >= 0 &&
                           asked.caller != static_cast<int>(you) &&
                           ((asked.confirmed >> you) & 1u) == 0) {
                    const KeyPair& sos_keys = settings.keys[static_cast<std::size_t>(Action::Sos)];
                    const int code = sos_keys.main != kNoKey ? sos_keys.main : sos_keys.alt;
                    std::string key = code != kNoKey ? game::key_label(code) : "SOS";
                    if (game::ui::prompting()) {
                        const auto button = pad_button_of(settings.pad, Action::Sos);
                        key = button ? std::string(1, pad_token(*button)) : key;
                    }
                    gauges.message =
                        format("%s CALLS SOS - HOLD %s TO CONFIRM  %d",
                               name_of(static_cast<std::size_t>(asked.caller)).c_str(), key.c_str(),
                               static_cast<int>(std::ceil(std::max(0.0f, asked.timer_s))));
                    gauges.tone = Tone::Warning;
                }
            }
            gauges.accent = gauges.message == message.text ? message.accent : std::string{};
            gauges.hold = message.hold;
            gauges.pad_family = game::ui::prompting().value_or(PadFamily::Xbox);
            // The needles' wag (design/dashboard.md), before the damage, which holds stuck ones
            // still.
            wag.update(gauges, tuning.look.wag);
            wag.apply(gauges, tuning.look.wag, settings.needle_wag);
            // Cockpit damage (design/dashboard.md): the marks your damage leaves, and shot down,
            // the wreck, which keeps twitching under the run's summary.
            const Body& mine = world.bodies[you];
            // (Waiting to respawn or to join in a network game isn't the end: the strip says when
            // you're in and whom you watch, with no broken canopy over the teammate's view. A
            // joiner's seat may still hold its last pilot's wreck.)
            const bool shot_down = wrecked(mine) && !spectating();
            cockpit.update(mine, plane_of(tuning.rules, mine).damage, tuning.cockpit,
                           plane_type(mine.type).panel);
            cockpit.apply(gauges, tuning.cockpit, settings.cockpit, shot_down);
            gauges.shake = static_cast<std::uint32_t>(
                shot_mode ? static_cast<std::uint64_t>(world.tick) : SDL_GetTicks() / 16);
            if (shot_down && mine.outcome != Outcome::Flying) {
                // The broken strip still says what happened.
                gauges.message = mine.outcome == Outcome::LeftArea
                                     ? std::string("LEFT THE BATTLE AREA")
                                     : loss_report(mine);
                gauges.tone = Tone::Warning;
            }
            if (shot_down) {
                dashboard.draw_canopy(fit.w, ui_h); // under the dashboard, messages and menus
            }
            if (overlay) {
                const GroundCell cell_below = farmland_of(plane.x, plane.y);
                const GroundSample under =
                    sample_ground(tuning.ground, seed, cell_below.x, cell_below.y);
                const game::PlaneSprites::Cell cell = game::PlaneSprites::cell_of(plane);
                std::vector<std::string> lines = {
                    format("Wings of Freedom %s  %d fps  %s", WOF_VERSION, fps, backend),
                    format("window %dx%d  view %dx %dx%d  play %dx %dx%d", screen.out_w,
                           screen.out_h, fit.scale, fit.w, fit.h, area.scale, area.w, area.h),
                    format("camera %.0f,%.0f  ground %.2f  lead %.0f,%.0f u",
                           static_cast<double>(xf.focus.x), static_cast<double>(xf.focus.y),
                           static_cast<double>(xf.scale_at(0.0f)),
                           static_cast<double>(camera.lead().x),
                           static_cast<double>(camera.lead().y)),
                    format("%.*s  %.0f,%.0f  %.0f u  %.1f u/s",
                           static_cast<int>(plane_type(plane.type).name.size()),
                           plane_type(plane.type).name.data(), static_cast<double>(plane.x),
                           static_cast<double>(plane.y), static_cast<double>(plane.z),
                           static_cast<double>(plane.speed_u_s)),
                    format("heading %.0f  pitch %.0f  bank %.0f  pose %d,%d",
                           static_cast<double>(plane.heading_deg),
                           static_cast<double>(plane.pitch_deg),
                           static_cast<double>(plane.bank_deg), cell.column, cell.row),
                    format("throttle %.0f%%  fuel %.1f%%  %s%s",
                           static_cast<double>(plane.throttle * 100.0f),
                           static_cast<double>(plane.fuel * 100.0f),
                           plane.stalled ? "stalled " : "", plane.engine_on ? "" : "engine off"),
                    format("ground %s  tiles %d  tick %lld", ground_name(under.kind),
                           ground.cached(), static_cast<long long>(world.tick)),
                    format("sprites %.0f ms  ready %d  queued %d", sprites.bake_ms(),
                           sprites.ready(), sprites.queued()),
                    format("rounds in flight %zu  bombs falling %zu  targets %zu%s",
                           world.rounds.size(), world.bombs.size(), world.targets.size(),
                           marker ? "  marker on" : ""),
                    format("enemies %d  wave %d (%s %.0f s)  waiting %d", enemies_alive(world),
                           world.waves.current, wave_up(world) ? "up for" : "next in",
                           static_cast<double>(wave_up(world) ? world.waves.since_s
                                                              : world.waves.timer_s),
                           world.waves.waiting),
                    flak_line(world, plane)};
                // While the run is opening (#233), a line on it: none once it's over, so the box
                // is as it always was.
                if (std::string line = intro_line(intro, tuning.intro); !line.empty()) {
                    lines.push_back(std::move(line));
                }
                draw_text_block(renderer, 0.0f, 0.0f, lines, SDL_Color{236, 232, 200, 255});
            }
            // The kill feed (#469), top right, under the frame rate if that shows: not under the
            // scoreboard, a menu or the base's panel, where its rows still run out. Over the
            // battle, its edge arrows and the readout above, but under every alert and message
            // (#475): the strip, the title and the runway's pop-up are drawn after it.
            int feed_bottom = 0; // where its last row ends, 0 with none
            if (feeding() && !opening && !opts.show_mp && menu.page == MenuPage::Closed &&
                !players_up() && !battle_over() && my_state() != SeatState::AtBase &&
                !keys[SDL_SCANCODE_TAB] && !pad_now.down(PadButton::Back)) {
                feed_bottom = feed_view.draw(feed, fit.w, settings.show_fps ? 14 : 4);
            }
            // The run's opening (#233): the panel slides up from the bottom, lit, its needles at
            // zero and its damage diagram dark; the diagram flickers alive as the needles swing up.
            if (panel_shown(intro, tuning.intro)) {
                gauges.diagram_glow =
                    diagram_lit(intro, tuning.intro) ? 1.0f : tuning.intro.dark_share;
                // The needles always spring past their readings, whatever the Needle wag option.
                gauges.swing = needle_swing(intro, tuning.intro, tuning.look.wag.overshoot);
                dashboard.draw(gauges, fit.w, fit.h, panel_slide(intro, tuning.intro));
            }

            // The title, at the dead centre, until your controls are live and a moment after.
            if (const float shade = title_alpha(intro, tuning.intro); shade > 0.0f) {
                const auto fade = [shade](SDL_Color c) {
                    c.a = static_cast<Uint8>(std::lround(static_cast<float>(c.a) * shade));
                    return c;
                };
                // Only the mode's name: a wave shows when it begins (its banner on the strip).
                const std::string head = training      ? "TRAINING RANGE"
                                         : intro.co_op ? "CO-OP ESCALATION"
                                                       : "ESCALATION";
                const float top = std::floor(static_cast<float>(fit.h) * 0.5f) - 8.0f;
                const auto title = [&](float off, SDL_Color c) { // drawn `off` px right and down
                    game::ui::centred(renderer, off, static_cast<float>(fit.w), top + off, head,
                                      fade(c), 2.0f);
                };
                title(1.0f, SDL_Color{0, 0, 0, 255});       // a shadow, to read on any ground
                title(0.0f, SDL_Color{255, 236, 170, 255}); // the menus' title colour
            }

            // The runway warning pops up over the game as well as on the strip. Its backing is
            // solid if the kill feed comes down to it, so no name shows through its words (#475).
            if (!opening && !at_base && !run_ended &&
                (said.turning_back || said.runway_warn_s >= 0.0f)) {
                MessageInput runway;
                runway.turning_back = said.turning_back;
                runway.runway_warn_s = said.runway_warn_s;
                runway.runway_once = said.runway_once;
                runway.sos_key = said.sos_key;
                const float pop_y = std::floor(static_cast<float>(ui_h) * 0.25f);
                draw_text_centred(renderer, fit.w, pop_y, {panel_message(runway).text},
                                  SDL_Color{255, 96, 72, 255},
                                  static_cast<float>(feed_bottom) > pop_y ? Uint8{255}
                                                                          : Uint8{160});
            }

            if (training && !overlay && !opening) {
                draw_text_block(renderer, 4.0f, 4.0f,
                                range_report(range.stats, tuning.rules,
                                             units_of(settings.units, flying_for),
                                             plane_of(tuning.rules, plane).bombs > 0),
                                SDL_Color{236, 232, 200, 255});
            }

            // The end screen is one window (#348): the run's stats go into the menu's, above its
            // rows, fitted to the room above them (core/summary_layout.hpp).
            if (plane.outcome != Outcome::Flying && run_ended) {
                if (training) {
                    const std::string how = plane.outcome == Outcome::LeftArea
                                                ? std::string("LEFT THE BATTLE AREA")
                                                : loss_report(plane);
                    menu.end_rows = training_rows(how);
                } else {
                    menu.end_rows = fit_summary(summary, summary_chars(fit.w),
                                                end_menu_top(menu, fit.h) - 2.0f);
                }
            } else {
                menu.end_rows.clear();
            }

            if (opts.show_mp) { // a multiplayer screen over the battle, from samples (#338)
                game::draw_mp_screen(renderer, opts.mp_screen, mp_sample_for(opts.mp_screen), fit.w,
                                     fit.h, true);
            }
            if ((mp_host || mp_join) && seated(world) && you < world.seats.size()) {
                // A network game's screens over the battle (the approved mock-ups, #338): the
                // game's end, the scoreboard while Tab (pad: Select) is held, and your base
                // panel while you're down at base.
                std::vector<int> pings(world.seats.size(), 0);
                for (std::size_t s = 1; mp_host && s < pings.size(); ++s) {
                    pings[s] = std::max(0, host_link.ping_ms(static_cast<int>(s)));
                }
                if (mp_join) {
                    pings[you] = std::max(0, join_link.ping_ms());
                }
                // What each can spend, and who left in the air (#380; table_keep, above).
                MpSample live = live_sample(world, you, table_names, pings, watching,
                                            table_banked.seats, table_banked.vault);
                live.base_row = base_row;
                const bool board = keys[SDL_SCANCODE_TAB] || pad_now.down(PadButton::Back);
                const Seat& my_seat = world.seats[you];
                if (battle_over()) {
                    game::draw_mp_screen(renderer, MpScreen::Summary, live, fit.w, fit.h, false);
                } else if (board) {
                    game::draw_mp_screen(renderer, MpScreen::Scoreboard, live, fit.w, fit.h, false);
                } else if (my_seat.state == SeatState::AtBase && menu.page == MenuPage::Closed) {
                    game::draw_mp_screen(renderer,
                                         my_seat.sos_landing ? MpScreen::BaseSos : MpScreen::Base,
                                         live, fit.w, fit.h, false);
                }
                if (players_up()) { // PLAYERS, in the pause menu's place (#338 PR 7)
                    // The roster's names: each seat's pilot now, never one kept for a plane still
                    // falling (#380), so KICK and BAN name whom they act on.
                    MpSample roll = live_sample(world, you, seat_names, pings, watching);
                    players_onto(roll, mp, lobby_view());
                    game::draw_mp_screen(renderer, MpScreen::Players, roll, fit.w, fit.h, false);
                }
            }
            if (!players_up()) {
                game::draw_menu(renderer, menu, settings, tuning.rules.weapon, fit.w, fit.h);
            }
            draw_fit(fit.w, fit.h); // the shop at base, or training's upgrades (#262)
            if (offered) {
                game::draw_pad_offer(renderer, pads.family(), pads.name_of(*offered), fit.w, fit.h);
            }
            // A crash shot waits out the death screen's wait, as a run does, and shows the end
            // menu.
            // --intro S: the shot is S seconds into the run's opening instead (#233).
            const bool shot_due = opts.intro_s >= 0.0f ? intro_elapsed_s(intro) >= opts.intro_s
                                                       : world.tick >= opts.ticks;
            if (shot_mode && (shot_due || (plane.outcome != Outcome::Flying && !stepping()))) {
                if (!save_shot()) {
                    exit_code = 1;
                }
                running = false;
            }

            present();
        }
        if (screen.target != nullptr) {
            SDL_DestroyTexture(screen.target);
        }
        if (screen.play != nullptr) {
            SDL_DestroyTexture(screen.play);
        }
        if (screen.ground != nullptr) {
            SDL_DestroyTexture(screen.ground);
        }
        if (screen.ground_half != nullptr) {
            SDL_DestroyTexture(screen.ground_half);
        }
        sprites.shutdown();
        bomb_sprites.clear();
        effects.release();
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exit_code;
}
