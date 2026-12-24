#include "game/sound_board.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/blast_model.hpp"
#include "core/crash_model.hpp"
#include "core/crash_sound.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/engine_revs.hpp"
#include "core/engine_spec.hpp"
#include "core/fit_data.hpp"
#include "core/flak.hpp"
#include "core/flak_listen.hpp"
#include "core/flak_model.hpp"
#include "core/flak_sound.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_model.hpp"
#include "core/gun_spec.hpp"
#include "core/gun_voice.hpp"
#include "core/gunners.hpp"
#include "core/hit_listen.hpp"
#include "core/hit_model.hpp"
#include "core/hit_sound.hpp"
#include "core/hit_voice.hpp"
#include "core/pad_icons.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "core/tuning.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

constexpr float kLine = 10.0f; // a text line's height

constexpr SDL_Color kBox{16, 20, 28, 255};
constexpr SDL_Color kLit{70, 82, 104, 255};
constexpr SDL_Color kMid{52, 62, 80, 255};

std::string fixed(double v, int places) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

// Text cut to `chars` characters.
std::string cut(const std::string& s, std::size_t chars) {
    return s.size() <= chars ? s : s.substr(0, chars > 0 ? chars - 1 : 0) + "~";
}

// The key-hint lines, with the pad's X, Y, RT and LT for F, M, C and G while a pad is prompting
// (main.cpp maps X to the fly-by, Y to the muffle and RT to the mode on the board, and LT held
// fires as G does); ui::prompt swaps the rest. A GUNS row's: G held fires it, a HITS row's lands it
// (#408), and a BOMBS row's drops a stick (#409).
std::vector<std::string> hints(bool gun, bool hit, bool bomb, bool crash, bool heavy, bool flak,
                               bool engine, bool wounds) {
    const bool pad = ui::prompting().has_value();
    const std::string fly = pad ? std::string(1, pad_token(PadButton::X)) : "F";
    const std::string muffle = pad ? std::string(1, pad_token(PadButton::Y)) : "M";
    const std::string mode = pad ? std::string(1, pad_token(PadButton::RightTrigger)) : "C";
    const std::string fire = pad ? std::string(1, pad_token(PadButton::LeftTrigger)) : "G";
    if (flak) {
        return {ui::prompt(heavy ? "UP/DOWN PICK  ENTER BURST  " + fire + " ITS GUN  " + fly +
                                       " PAST A BATTERY"
                                 : "UP/DOWN PICK  ENTER 1 S  HOLD " + fire + " FIRE  " + fly +
                                       " PAST A BATTERY"),
                ui::prompt("Left/Right HOW FAR   " + mode + " MODE   ESC BACK")};
    }
    if (crash) {
        return {ui::prompt("UP/DOWN PICK   ENTER ONE   " + fire + " YOURS   " + fly + " PAST YOU"),
                ui::prompt("Left/Right HOW FAR   Q/E PLANE   " + mode + " MODE   ESC BACK")};
    }
    if (bomb) {
        return {ui::prompt("UP/DOWN PICK  ENTER ONE  HOLD " + fire + " A STICK  " + fly +
                           " ONE PAST YOU"),
                ui::prompt("Q/E FROM WHERE   " + mode + " MODE   ESC BACK")};
    }
    if (hit) {
        return {ui::prompt("UP/DOWN PICK   HOLD " + fire + " HIT   " + fly + " FLY-BY   " + muffle +
                           " MUFFLE"),
                ui::prompt("Q/E WHAT'S HIT   " + mode + " MODE   ESC BACK")};
    }
    if (gun) {
        return {ui::prompt("UP/DOWN PICK   HOLD " + fire + " FIRE   " + fly + " FLY-BY   " +
                           muffle + " MUFFLE"),
                ui::prompt("Q/E AS PLANE   " + mode + " MODE   ESC BACK")};
    }
    if (wounds) {
        return {ui::prompt("UP/DOWN PICK   ENTER THE RINGING   " + fire + " YOUR WOUNDS"),
                ui::prompt(mode + " MODE   ESC BACK")};
    }
    if (engine) {
        return {ui::prompt("UP/DOWN PICK  ENTER PLAY  " + fly + " FLY-BY  " + fire + " HURT  " +
                           muffle + " MUFFLE"),
                ui::prompt("Left/Right THROTTLE   Q/E AS PLANE   " + mode + " MODE   ESC BACK")};
    }
    return {ui::prompt("UP/DOWN PICK   ENTER PLAY   " + fly + " FLY-BY   " + muffle + " MUFFLE"),
            ui::prompt("Left/Right THROTTLE   Q/E AS PLANE   " + mode + " MODE   ESC BACK")};
}

// A board gun voice's seed for each slot (core/gun_voice.hpp: a name, never the clock).
constexpr const char* kBoardGuns = "sound-board";

// The kept time a gun voice plays at least (s), so a tap's first shot is heard before it's let go.
constexpr double kGunHoldS = 0.1;

// What a HITS row can strike, in the order Q and E go through them.
constexpr std::array<HitSurface, kHitSurfaces> kStruck{HitSurface::Metal, HitSurface::Fabric,
                                                       HitSurface::Engine, HitSurface::Armour,
                                                       HitSurface::Wood};

// The HITS rows, the smallest round first (Calibre's order is the one they came in).
constexpr std::array<Calibre, kCalibres> kHitRows{
    Calibre::Rifle,     Calibre::Heavy,    Calibre::Cannon20, Calibre::Cannon23, Calibre::Cannon30,
    Calibre::Cannon30L, Calibre::Cannon37, Calibre::Cannon40, Calibre::Cannon57};

// A HITS row's name: hit-cannon20.
std::string hit_name(Calibre c) {
    return std::string("hit-") + calibre_word(c);
}

// Where a BOMBS row's fall from, in the order Q and E go through them: from this high over the
// ground, or a stick with your guns firing over it.
struct BombFrom {
    const char* id;
    float feet;
    bool guns;
};
constexpr std::array<BombFrom, 6> kBombFrom{{{"1000ft", 1000.0f, false},
                                             {"2000ft", 2000.0f, false},
                                             {"5000ft", 5000.0f, false},
                                             {"10000ft", 10'000.0f, false},
                                             {"500ft", 500.0f, false},
                                             {"guns", 1000.0f, true}}};
const BombFrom& bomb_from(int as) noexcept {
    return kBombFrom[static_cast<std::size_t>(
        std::clamp(as, 0, static_cast<int>(kBombFrom.size()) - 1))];
}
constexpr float kPastYouFeet = 500.0f; // one falling past you: how high you are

// A BOMBS row's weight, "500" or "66.1", and its name: bomb-500lb.
std::string weight_text(float lb) {
    return fixed(lb, lb == std::floor(lb) ? 0 : 1);
}
std::string bomb_name(float lb) {
    return "bomb-" + weight_text(lb) + "lb";
}

// The CRASHES rows: each look, at an angle of its own; and how far off they're heard, feet below
// you (a collision, as far across).
struct CrashRow {
    const char* name;
    const char* title;
    CrashLook look;
    float angle_deg;
};
constexpr std::array<CrashRow, kCrashLooks> kCrashRows{
    {{"crash-steep", "STEEP CRASH, 75 DEGREES", CrashLook::Steep, 75.0f},
     {"crash-middle", "MIDDLE CRASH, 35 DEGREES", CrashLook::Middle, 35.0f},
     {"crash-shallow", "SHALLOW CRASH, 7 DEGREES", CrashLook::Shallow, 7.0f},
     {"crash-collision", "COLLISION WITH A BF 109E", CrashLook::Collision, 0.0f}}};
constexpr std::array<float, 5> kCrashFeet{500.0f, 1000.0f, 2000.0f, 5000.0f, 10'000.0f};
const CrashRow& crash_row(CrashLook look) noexcept {
    return kCrashRows[static_cast<std::size_t>(
        std::clamp(static_cast<int>(look), 0, kCrashLooks - 1))];
}

// The FLAK rows: each nation's heavy gun, light cannon and machine gun, and how far off, feet: a
// heavy shell's burst, and a light gun.
struct FlakRow {
    const char* name;
    Nation nation;
    FlakKind kind;
};
constexpr std::array<FlakRow, 12> kFlakRows{{{"flak-us-heavy", Nation::US, FlakKind::Heavy},
                                             {"flak-us-cannon", Nation::US, FlakKind::Cannon},
                                             {"flak-us-mg", Nation::US, FlakKind::MachineGun},
                                             {"flak-de-heavy", Nation::Germany, FlakKind::Heavy},
                                             {"flak-de-cannon", Nation::Germany, FlakKind::Cannon},
                                             {"flak-de-mg", Nation::Germany, FlakKind::MachineGun},
                                             {"flak-uk-heavy", Nation::UK, FlakKind::Heavy},
                                             {"flak-uk-cannon", Nation::UK, FlakKind::Cannon},
                                             {"flak-uk-mg", Nation::UK, FlakKind::MachineGun},
                                             {"flak-jp-heavy", Nation::Japan, FlakKind::Heavy},
                                             {"flak-jp-cannon", Nation::Japan, FlakKind::Cannon},
                                             {"flak-jp-mg", Nation::Japan, FlakKind::MachineGun}}};
constexpr int kFlakRowCount = static_cast<int>(kFlakRows.size());
constexpr std::array<float, 5> kBurstFeet{30.0f, 1000.0f, 2000.0f, 5000.0f, 10'000.0f};
constexpr std::array<float, 5> kLightFeet{500.0f, 1000.0f, 2000.0f, 3000.0f, 5000.0f};
constexpr float kHeavyGunFeet = 300.0f;        // its own fire, this far under you
constexpr float kHeavyPastFeet = 3000.0f;      // and how high you fly over a battery,
constexpr float kLightPastFeet = 500.0f;       // and over light guns
constexpr float kUPerFoot = 2304.0f / 5280.0f; // across (core/layout.hpp: a mile is 2,304 u)

// A row's name, kept as the lists change: a sound's, a tune's, a GUNS row's gun id, a HITS row's, a
// BOMBS row's, a CRASHES row's or a FLAK row's.
std::string row_name_of(const SoundLibrary& library, int row) {
    const std::vector<SoundEntry>& sounds = library.sounds();
    const std::vector<std::string>& music = library.music();
    const auto at = static_cast<std::size_t>(std::max(0, row));
    if (at < sounds.size()) {
        return sounds[at].name;
    }
    if (at - sounds.size() < music.size()) {
        return music[at - sounds.size()];
    }
    const std::size_t gun = at - sounds.size() - music.size();
    if (gun < static_cast<std::size_t>(kGunTypes)) {
        return gun_type_id(static_cast<GunType>(gun));
    }
    const std::size_t hit = gun - static_cast<std::size_t>(kGunTypes);
    if (hit < kHitRows.size()) {
        return hit_name(kHitRows[hit]);
    }
    const std::size_t bomb = hit - kHitRows.size();
    if (bomb < bomb_charges().size()) {
        return bomb_name(bomb_charges()[bomb].weight_lb);
    }
    const std::size_t crash = bomb - bomb_charges().size();
    if (crash < kCrashRows.size()) {
        return kCrashRows[crash].name;
    }
    const std::size_t flak = crash - kCrashRows.size();
    return flak < kFlakRows.size() ? kFlakRows[flak].name : std::string();
}

// A gain as decibels, signed: "-6.0 DB".
std::string decibels(float gain) {
    const double db = gain > 0.0f ? 20.0 * std::log10(static_cast<double>(gain)) : -99.0;
    return (db >= 0.05 ? "+" : "") + fixed(db, 1) + " DB";
}

std::string upper(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](char c) {
        return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    });
    return out;
}

// A sound's type as the board says it (#407), with its volume, which it plays at on top of
// Effects as in the game: "TYPE: ENGINES, VOLUME 80"; none, "TYPE: NONE, EFFECTS ALONE".
std::string type_line(SoundKind kind, const Settings& s) {
    switch (kind) {
    case SoundKind::Engines:
        return "TYPE: ENGINES, VOLUME " + std::to_string(s.engines_volume);
    case SoundKind::Guns:
        return "TYPE: GUNS, VOLUME " + std::to_string(s.guns_volume);
    case SoundKind::Explosions:
        return "TYPE: EXPLOSIONS, VOLUME " + std::to_string(s.explosions_volume);
    case SoundKind::WindCues:
        return "TYPE: WIND & CUES, VOLUME " + std::to_string(s.wind_cues_volume);
    case SoundKind::None:
        break;
    }
    return "TYPE: NONE, EFFECTS ALONE";
}

// The engine a board entry plays as: its plane with that engine step fitted.
EngineSound sound_of(const EngineEntry& x) {
    return engine_sound(x.plane, outfit_with(FitPart::Engine, x.step));
}

// The family's spec, when it plays the engine model (#419): good, and the engine has a rated rpm
// (not the jet). nullptr for its recipe.
const EngineSpec* model_spec(const SoundLibrary& library, const EngineSound& e) {
    const auto f = static_cast<std::size_t>(e.family);
    if (f >= library.engine_specs().size() || e.rpm <= 0 || e.family == EngineFamily::Jet) {
        return nullptr;
    }
    const EngineSpecEntry& s = library.engine_specs()[f];
    return s.ok() ? &s.parse.spec : nullptr;
}

// The speed a board plane flies at a throttle (decided 49): level, as the game's flight model flies
// that plane with that engine step (core/engine_listen.hpp, level_speed_u_s), u/s.
float flying_u_s(const EngineEntry& x, const Rules& rules, float throttle) {
    const PlaneRules plane = fit_plane(x.plane, outfit_with(FitPart::Engine, x.step), rules.flight,
                                       rules.damage, rules.scale, rules.upgrade);
    return level_speed_u_s(plane.aero, plane.flight, throttle);
}

// What a board plane's engine is turned to beside the others (#455), at full throttle and top
// speed.
float engine_trim(const EngineEntry& x, const EngineSound& e, bool model, const Rules& rules) {
    const auto top = static_cast<float>(airspeed_m_s(flying_u_s(x, rules, 1.0f), rules.scale));
    return (model ? model_balance(e, 1.0f, 1.0f, top, top) : recipe_balance(e, 1.0f)).trim;
}

// An engine's high-cut line (Engine high-cut): `written` (milli-Hz) times sound.engine_highcut, as
// a recipe's and the model's are heard (decided 50): `HIGH CUT 5500 HZ`, or with the key moved
// `HIGH CUT 5500 HZ X0.50: 2750 HZ`. `own` follows the plain one (the model's "(ITS SPEC)").
std::string highcut_line(std::int32_t written, const SoundParams& p, const std::string& own) {
    const std::int32_t q = highcut_q16(p.engine_highcut);
    const double hz = written / 1000.0;
    const double scale = static_cast<double>(q) / kUnity;
    const double heard_hz = std::clamp(hz * scale, kMinCutoffMhz / 1000.0, kMaxCutoffMhz / 1000.0);
    return q == kUnity ? "HIGH CUT " + fixed(hz, 0) + " HZ" + own
                       : "HIGH CUT " + fixed(hz, 0) + " HZ X" + fixed(scale, 2) + ": " +
                             fixed(heard_hz, 0) + " HZ";
}

} // namespace

void SoundBoard::open(Audio* audio) {
    // Every opening starts in ARCADE, whatever it was left in (owner, 2026-12-19); --board-mode is
    // applied after this.
    mode_ = HearMode::Arcade;
    // It plays even with Mute on ("MUTED IN GAME" shows); the volumes and Quiet in Background are
    // main.cpp's to send, board open or not.
    if (audio != nullptr) {
        audio->ignore_mute(true);
    }
}

void SoundBoard::close(Audio* audio) {
    stop(audio);
    if (audio != nullptr) {
        audio->ignore_mute(false);
    }
}

int SoundBoard::rows(const SoundLibrary& library) const noexcept {
    return static_cast<int>(library.sounds().size() + library.music().size()) + kGunTypes +
           kCalibres + static_cast<int>(bomb_charges().size()) + kCrashLooks + kFlakRowCount;
}

std::optional<GunType> SoundBoard::picked_gun(const SoundLibrary& library) const noexcept {
    const int at = row_ - static_cast<int>(library.sounds().size() + library.music().size());
    return at >= 0 && at < kGunTypes ? std::optional(static_cast<GunType>(at)) : std::nullopt;
}

std::vector<SoundBoard::GunUser> SoundBoard::gun_users(GunType type) {
    // The planes you fly, as the sound sheet renders them: each GUNS step whose trigger fires it,
    // then the plane's own gunner, if it fires it; and the bombers with a gunner who does.
    std::vector<GunUser> out;
    for (int pi = 0; pi < kPlaneTypes; ++pi) {
        const auto plane = static_cast<PlaneId>(pi);
        const bool bomber = plane_type(plane).role == Role::Bomber;
        const int steps = bomber ? 0 : std::max(1, ladder_steps(plane, FitPart::Guns));
        for (int step = 0; step <= steps; ++step) {
            const bool gunner = step == steps;
            if (gunner && !bomber && !takes_rear_gunner(plane)) {
                break;
            }
            const GunFit fit =
                gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, gunner ? 0 : step)));
            for (int s = 0; s < fit.count; ++s) {
                const GunFitSlot& g = fit.slot[static_cast<std::size_t>(s)];
                if (g.gunner == gunner && g.rpm > 0 && g.type == type) {
                    out.push_back({plane, gunner ? 0 : step, gunner});
                    break;
                }
            }
        }
    }
    return out;
}

std::optional<SoundBoard::GunUser> SoundBoard::gun_as(const SoundLibrary& library) const {
    if (bomb_guns(library)) {
        return GunUser{PlaneId::Hurricane1, 0, false}; // your eight Brownings, over the bombs
    }
    const std::optional<GunType> gun = picked_gun(library);
    if (!gun || as_ <= 0) {
        return std::nullopt;
    }
    const std::vector<GunUser> u = gun_users(*gun);
    return as_ <= static_cast<int>(u.size()) ? std::optional(u[static_cast<std::size_t>(as_ - 1)])
                                             : std::nullopt;
}

SoundBoard::GunPlay SoundBoard::gun_play(const SoundLibrary& library) const {
    GunPlay play;
    const std::optional<GunType> gun = picked_gun(library);
    const std::optional<GunUser> as = gun_as(library);
    if (!gun && !as) {
        return play;
    }
    if (!as) {
        // Alone: one gun at its sheet rate (the sound sheet's gun-ID-burst).
        play.fit.count = 1;
        play.fit.slot[0] = {*gun, 1, gun_sheet_rpm(*gun), GunMix::Close, false};
        play.fires[0] = true;
        return play;
    }
    // That plane's fit: its trigger's guns at that step, or its gunner's alone.
    play.fit = gun_fit_of(fitted_type(as->plane, outfit_with(FitPart::Guns, as->step)));
    for (int s = 0; s < play.fit.count; ++s) {
        const GunFitSlot& g = play.fit.slot[static_cast<std::size_t>(s)];
        play.fires[static_cast<std::size_t>(s)] = g.gunner == as->gunner && g.rpm > 0;
    }
    return play;
}

bool SoundBoard::guns_outside(const SoundLibrary& library) const {
    const std::optional<GunUser> as = gun_as(library);
    return gun_fly_ || (as && plane_type(as->plane).role == Role::Bomber);
}

VoiceParams SoundBoard::gun_heard(const SoundLibrary& library, const SoundParams& p) const {
    // Alone, at full loudness in the open; as a plane, yours at the mode's level through its
    // cockpit as in flight (core/gun_listen.hpp, own_guns_heard); another plane's, flown past or
    // right beside you, as others' are heard, in SIMULATION through that plane's cockpit. M's
    // muffle stacks on any.
    VoiceParams v;
    Muffle through{muffle_ ? muffle_hz(1.0f, 0.0f, p) : kOpenHz, 1.0f};
    const std::optional<GunUser> as = gun_as(library);
    if (guns_outside(library)) {
        const HearMode mode = as ? mode_ : HearMode::Arcade;
        const Cockpit cockpit = as ? cockpit_of(as->plane) : Cockpit::Closed;
        const Heard h = gun_fly_ ? fly_by_heard(fly_s_, p) : Heard{};
        v = outside_guns_heard(h.distance_u, mode, true, outside_muffle(mode, true, cockpit, p), p);
        v.pan = h.pan;
        v.pitch = h.pitch;
        through = stack_muffles(Muffle{v.muffle_hz, 1.0f}, through);
    } else if (as) {
        const VoiceParams own = own_guns_heard(mode_, cockpit_of(as->plane), p);
        v.gain = own.gain;
        through = stack_muffles(Muffle{own.muffle_hz, 1.0f}, through);
    }
    v.gain *= through.gain;
    v.muffle_hz = through.hz;
    if (as && !as->gunner && plane_type(as->plane).role != Role::Bomber) {
        // That plane's fit, balanced as in flight (#455).
        v.trim = gun_trim(gun_level(as->plane, as->step),
                          guns_outside(library)           ? GunHeard::Outside
                          : mode_ == HearMode::Simulation ? GunHeard::Cockpit
                                                          : GunHeard::Close,
                          p);
    }
    return v;
}

void SoundBoard::stop_guns(Audio* audio) {
    if (audio != nullptr) {
        audio->stop(guns_); // its last shots ring out
    }
    guns_ = Voice{};
    firing_ = false;
    gun_fly_ = false;
}

void SoundBoard::start_guns(Audio* audio, const SoundLibrary& library, const SoundParams& p,
                            bool fly) {
    if (bomb_guns(library)) {
        stop_guns(audio); // over the bombs in the air, which fall on
    } else {
        stop(audio);
    }
    if (audio == nullptr || !audio->has_guns()) {
        return;
    }
    gun_fly_ = fly;
    fly_s_ = 0.0f;
    fired_play_ = gun_play(library);
    const GunFit& fit = fired_play_.fit;
    const bool outside = guns_outside(library);
    const HearMode mode = gun_as(library) ? mode_ : HearMode::Arcade;
    std::array<GunType, kMaxGunSlots> types{};
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < fit.count; ++s) {
        types[static_cast<std::size_t>(s)] = fit.slot[static_cast<std::size_t>(s)].type;
        seeds[static_cast<std::size_t>(s)] = gun_seed(kBoardGuns, s);
    }
    PlayOptions how;
    how.pauses = false;  // the board plays on over a paused game
    how.keep = !outside; // your guns, as in flight
    const VoiceParams heard = gun_heard(library, p);
    guns_ =
        audio->start_guns(outside ? outside_slots(fit) : own_slots(fit, mode, p), types, fit.count,
                          seeds, outside ? outside_gun_params(p) : gun_params_of(p), heard, how);
    firing_ = guns_.valid();
    gun_fly_ = gun_fly_ && firing_;
    refused_ = !firing_;
    sent_ = {};
    rounds_ = 0;
    held_s_ = 0.0;
    age_s_ = 0.0;
}

void SoundBoard::preview_fly(const SoundLibrary& library, float seconds) noexcept {
    fly_s_ = std::clamp(seconds, 0.0f, kFlyBySeconds);
    (picked_gun(library) ? gun_fly_ : picked_hit(library) ? hit_fly_ : fly_) = true;
}

// ---- The HITS rows (#408 build plan D) ----

std::optional<Calibre> SoundBoard::picked_hit(const SoundLibrary& library) const noexcept {
    const int at =
        row_ - static_cast<int>(library.sounds().size() + library.music().size()) - kGunTypes;
    return at >= 0 && at < kCalibres ? std::optional(kHitRows[static_cast<std::size_t>(at)])
                                     : std::nullopt;
}

HitSurface SoundBoard::hit_surface() const noexcept {
    return kStruck[static_cast<std::size_t>(std::clamp(as_, 0, kHitSurfaces - 1))];
}

VoiceParams SoundBoard::hits_heard(const SoundParams& p) const {
    // On you, at the mode's level; flown past, as others' hits are heard, in SIMULATION through a
    // closed canopy. M's muffle stacks on either.
    VoiceParams v = hits_on_you_heard(mode_, p);
    if (hit_fly_) {
        const Heard h = fly_by_heard(fly_s_, p);
        v = outside_hits_heard(h.distance_u, mode_, true,
                               outside_muffle(mode_, true, Cockpit::Closed, p), p);
        v.pan = h.pan;
        v.pitch = h.pitch;
    }
    const Muffle through = stack_muffles(
        Muffle{v.muffle_hz, 1.0f}, Muffle{muffle_ ? muffle_hz(1.0f, 0.0f, p) : kOpenHz, 1.0f});
    v.muffle_hz = through.hz;
    return v;
}

void SoundBoard::stop_hits(Audio* audio) {
    if (audio != nullptr) {
        audio->stop(hits_); // its last hits ring out
    }
    hits_ = Voice{};
    hitting_ = false;
    hit_fly_ = false;
}

void SoundBoard::start_hits(Audio* audio, const SoundLibrary& library, const SoundParams& p,
                            bool fly) {
    stop(audio);
    if (audio == nullptr || !audio->has_hits() || !picked_hit(library)) {
        return;
    }
    hit_fly_ = fly;
    fly_s_ = 0.0f;
    PlayOptions how;
    how.pauses = false; // the board plays on over a paused game
    how.keep = !fly;    // the hits on you, as in flight
    hits_ = audio->start_hits(fly ? HitBody::Air : hits_on_you_body(mode_), !fly, gun_params_of(p),
                              hits_heard(p), how);
    hitting_ = hits_.valid();
    hit_fly_ = hit_fly_ && hitting_;
    hits_refused_ = !hitting_;
    landed_ = 0;
    struck_s_ = 0.0;
    last_variant_ = -1;
}

void SoundBoard::strike(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                        bool trigger) {
    if (audio == nullptr) {
        return;
    }
    // Refused, or dropped for another voice (its notice): not asked for again until G is let go.
    if (hits_.valid() && audio->ended(hits_)) {
        stop_hits(audio);
        hits_refused_ = true;
    }
    hits_refused_ = hits_refused_ && trigger;
    const std::optional<Calibre> calibre = picked_hit(library);
    if (trigger && calibre && !hits_refused_ && (!hitting_ || hit_fly_)) {
        start_hits(audio, library, p, false); // (G held ends a fly-by)
    }
    if (!hitting_ || !calibre) {
        return;
    }
    if (hit_fly_) {
        fly_s_ += dt;
        if (fly_s_ >= kFlyBySeconds) {
            stop_hits(audio);
            return;
        }
        audio->set(hits_, hits_heard(p));
    } else if (!trigger) {
        stop_hits(audio);
        return;
    }
    // The usual gun's rounds by this tick, every one landing, spread over the tick as in flight.
    const auto tick = static_cast<std::int64_t>(struck_s_ * kTicksPerSecond);
    const std::int64_t due = rounds_by_tick(gun_sheet_rpm(usual_gun(*calibre)), tick);
    const auto n = static_cast<int>(std::min<std::int64_t>(due - landed_, kMaxHitsATick));
    landed_ = due - n;
    const bool armour = hit_surface() == HitSurface::Armour;
    for (int k = 0; k < n; ++k) {
        last_variant_ = next_variant(0, 0, static_cast<int>(landed_ % 65536), last_variant_);
        ++landed_;
        std::array<HitShot, 2> shots{};
        const std::int32_t gap = kGunTickSamples / n;
        const int layers = hit_shots(*calibre, armour ? HitSurface::Metal : hit_surface(), armour,
                                     last_variant_, 0, k * gap, gap, shots);
        audio->hit(hits_, std::span(shots).first(static_cast<std::size_t>(layers)));
    }
    struck_s_ += std::min(static_cast<double>(dt), 0.1); // a stalled frame isn't a burst
}

// ---- An engine's troubles (#410) ----

namespace {

// Every trouble as yours, then a good engine's plane going down past you.
constexpr int kBoardTroubles = kTroubles + 1;
Trouble board_trouble(int k) noexcept {
    return k < kTroubles ? static_cast<Trouble>(k) : Trouble::Howling;
}
std::string board_trouble_word(int k) {
    return k < kTroubles ? trouble_word(static_cast<Trouble>(k)) : "ANOTHER FALLING BY YOU";
}

} // namespace

void SoundBoard::start_trouble(Audio* audio, const SoundLibrary& library, const Rules& rules) {
    const std::vector<const EngineEntry*> u = users(library);
    if (audio == nullptr || u.empty()) {
        return;
    }
    as_ = std::max(as_, 1); // as written: the first plane that has it
    const EngineEntry* x = as_plane(library);
    if (x == nullptr) {
        return;
    }
    stop(audio);
    trouble_ = (trouble_ + 1) % kBoardTroubles;
    hurt_.emplace(rules, x->plane, outfit_with(FitPart::Engine, x->step), board_trouble(trouble_),
                  trouble_ < kTroubles ? HurtFlight::From::Yours : HurtFlight::From::Past,
                  static_cast<float>(throttle_) / 100.0f);
    hurt_s_ = 0.0;
}

void SoundBoard::fly_trouble(float dt, Audio* audio, const SoundLibrary& library,
                             const SoundParams& p) {
    if (!hurt_ || audio == nullptr) {
        return;
    }
    // The board's clock in the game's ticks, a stalled frame no more than a tenth of a second.
    hurt_s_ += std::min(static_cast<double>(dt), 0.1);
    for (const double due = hurt_s_ * kTicksPerSecond; hurt_->clock() + 1.0 <= due;) {
        hurt_->tick();
    }
    const SoundMode mode =
        mode_ == HearMode::Simulation ? SoundMode::Simulation : SoundMode::Arcade;
    const SoundParams heard_with = hurt_->heard_with(p);
    const Listener l = hurt_->listener(mode_);
    hurt_engines_.update(audio, library, hurt_->bodies(), hurt_->rules(), l, heard_with, mode,
                         RevsClocks::world(hurt_->clock()), revs_params_);
    hurt_glides_.update(audio, hurt_->bodies(), hurt_->rules(), l, heard_with, mode, hurt_->clock(),
                        100, 100, hurt_engines_.others(), hurt_engines_.waiting());
    if (hurt_->over()) {
        stop_trouble(audio);
    }
}

void SoundBoard::stop_trouble(Audio* audio) {
    if (hurt_) {
        hurt_engines_.stop(audio);
        hurt_glides_.stop(audio);
    }
    hurt_.reset();
}

// ---- Your wounds (#410 step 5) ----

bool SoundBoard::picked_wounds(const SoundLibrary& library) const noexcept {
    const SoundEntry* e = picked(library);
    return e != nullptr && e->name == "wound-ringing";
}

void SoundBoard::start_wound(Audio* audio, const Rules& rules) {
    if (audio == nullptr) {
        return;
    }
    stop(audio);
    wound_scene_ = (wound_scene_ + 1) % kWoundScenes;
    wound_.emplace(rules, static_cast<WoundScene>(wound_scene_));
    wound_s_ = 0.0;
}

void SoundBoard::fly_wound(float dt, Audio* audio, const SoundLibrary& library,
                           const SoundParams& p) {
    if (!wound_ || audio == nullptr) {
        return;
    }
    // The board's clock in the game's ticks, a stalled frame no more than a tenth of a second.
    wound_s_ += std::min(static_cast<double>(dt), 0.1);
    const Rules& rules = wound_->rules();
    for (const double due = wound_s_ * kTicksPerSecond; wound_->clock() + 1.0 <= due;) {
        wound_->tick();
        const GunClocks clocks = GunClocks::world(wound_->clock());
        wound_hits_.collect(audio, wound_->world(), rules, 0, 0, clocks);
        wound_blasts_.collect(audio, wound_->world(), wound_->before(), rules, LookParams{}, 0,
                              clocks);
    }
    const SoundMode mode =
        mode_ == HearMode::Simulation ? SoundMode::Simulation : SoundMode::Arcade;
    const World& w = wound_->world();
    const GunClocks clocks = GunClocks::world(wound_->clock());
    const Listener l = wound_->listener(mode_);
    // As main.cpp: the wounds first, then everything by what they leave.
    const SoundParams heard = wounds_.update(audio, w.bodies, l, p, mode, clocks, 100);
    wound_engines_.update(audio, library, w.bodies, rules, l, heard, mode,
                          RevsClocks::world(wound_->clock()), revs_params_);
    wound_guns_.update(audio, GunScene{w.bodies, w.bodies, w.rounds}, rules, l, heard, mode, clocks,
                       100, wound_engines_.waiting());
    wound_hits_.update(audio, w.bodies, l, heard, mode, clocks, 100, wound_engines_.waiting());
    wound_blasts_.update(audio, w.bodies, w, rules, clocks, l, heard, mode, 100,
                         wound_engines_.waiting());
    if (wound_->seconds() >= wound_->length_s(p)) {
        stop_wound(audio);
    }
}

void SoundBoard::stop_wound(Audio* audio) {
    if (wound_) {
        wound_engines_.stop(audio);
        wound_guns_.stop(audio);
        wound_hits_.stop(audio);
        wound_blasts_.stop(audio);
        wounds_.stop(audio);
    }
    wound_.reset();
}

// ---- The BOMBS rows (#409 step 1) ----

std::optional<float> SoundBoard::picked_bomb(const SoundLibrary& library) const noexcept {
    const int at = row_ - static_cast<int>(library.sounds().size() + library.music().size()) -
                   kGunTypes - kCalibres;
    const std::span<const BombCharge> all = bomb_charges();
    return at >= 0 && at < static_cast<int>(all.size())
               ? std::optional(all[static_cast<std::size_t>(at)].weight_lb)
               : std::nullopt;
}

bool SoundBoard::bomb_guns(const SoundLibrary& library) const noexcept {
    return picked_bomb(library).has_value() && bomb_from(as_).guns;
}

void SoundBoard::stop_bombs(Audio* audio) {
    if (flight_) {
        bomb_sounds_.stop(audio);
    }
    flight_.reset();
    past_ = false;
    flak_left_ = 0;
    battery_left_ = 0;
}

void SoundBoard::start_bombs(Audio* audio, const SoundLibrary& library, const Rules& rules,
                             bool past) {
    const std::optional<float> weight = picked_bomb(library);
    if (audio == nullptr || !audio->has_blasts() || !weight) {
        return;
    }
    if (past || past_) {
        stop_bombs(audio); // another flight
    }
    if (past) {
        stop_guns(audio);
    }
    if (!flight_) {
        const float feet = past ? kPastYouFeet : bomb_from(as_).feet;
        flight_.emplace(feet / BombFlight::kFeetPerU, BombFlight::kCruise);
        flown_s_ = 0.0;
        flown_ticks_ = 0;
        next_bomb_ = 0;
        dropped_ = 0;
    }
    past_ = past;
    if (past) {
        flight_->drop_past(rules, *weight, 4000.0f);
        ++dropped_;
    }
}

void SoundBoard::drop_bombs(float dt, Audio* audio, const SoundLibrary& library,
                            const SoundParams& p, const Rules& rules, bool trigger) {
    const std::optional<float> weight = picked_bomb(library);
    if (audio == nullptr || !weight) {
        return;
    }
    if (trigger && (!flight_ || past_)) {
        start_bombs(audio, library, rules, false);
    }
    fly(dt, audio, p, rules, trigger ? *weight : 0.0f);
}

void SoundBoard::fly(float dt, Audio* audio, const SoundParams& p, const Rules& rules,
                     float bomb_lb, const FlakPick* light) {
    if (!flight_) {
        return;
    }
    // The board's clock in the game's ticks, a stalled frame no more than a tenth of a second.
    flown_s_ += std::min(static_cast<double>(dt), 0.1);
    const auto due = static_cast<int>(flown_s_ * kTicksPerSecond);
    for (; flown_ticks_ < due; ++flown_ticks_) {
        next_bomb_ = std::max(0, next_bomb_ - 1);
        if (bomb_lb > 0.0f && next_bomb_ == 0) {
            flight_->drop(rules, bomb_lb);
            ++dropped_;
            next_bomb_ = static_cast<int>(
                std::lround(rules.weapon.bomb_interval_s * static_cast<float>(kTicksPerSecond)));
        }
        if (light != nullptr && flak_left_ > 0) {
            // A round on each tick that the light gun's rate has one.
            const auto rpm =
                static_cast<std::int32_t>(std::lround(flak_stats(light->nation, light->kind).rpm));
            if (rounds_by_tick(rpm, flak_fired_) > rounds_by_tick(rpm, flak_fired_ - 1)) {
                flight_->flak_fire(light->nation, light->kind, 0.0f, 0.0f);
                ++dropped_;
            }
            ++flak_fired_;
            --flak_left_;
        }
        if (battery_left_ > 0 && --battery_left_ == 0) {
            flight_->clear_flak(); // you're past them
        }
        flight_->tick(rules);
        bomb_sounds_.collect(audio, flight_->world(), flight_->before(), rules, LookParams{}, 0,
                             flight_->clocks());
    }
    const World& w = flight_->world();
    bomb_sounds_.update(audio, w.bodies, w, rules, flight_->clocks(), flight_->listener(mode_), p,
                        mode_ == HearMode::Simulation ? SoundMode::Simulation : SoundMode::Arcade,
                        100, false);
    if (bomb_lb <= 0.0f && w.bombs.empty() && flown_ticks_ > 1 && bomb_sounds_.waiting() == 0 &&
        bomb_sounds_.playing() == 0 && !bomb_sounds_.own_crash() && flak_left_ == 0 &&
        battery_left_ == 0 && bomb_sounds_.flak_guns() == 0) {
        stop_bombs(audio);
    }
}

// ---- The CRASHES rows (#409 step 2) ----

std::optional<CrashLook> SoundBoard::picked_crash(const SoundLibrary& library) const noexcept {
    const int at = row_ - static_cast<int>(library.sounds().size() + library.music().size()) -
                   kGunTypes - kCalibres - static_cast<int>(bomb_charges().size());
    return at >= 0 && at < kCrashLooks
               ? std::optional(kCrashRows[static_cast<std::size_t>(at)].look)
               : std::nullopt;
}

PlaneId SoundBoard::crash_as() const noexcept {
    return static_cast<PlaneId>(std::clamp(as_, 0, kPlaneTypes - 1));
}

CrashKind SoundBoard::crash_kind(CrashLook look) const noexcept {
    CrashKind k;
    k.look = look;
    k.angle_mdeg = static_cast<std::int32_t>(std::lround(crash_row(look).angle_deg * 1000.0f));
    k.plane = crash_plane(crash_as());
    k.other = crash_plane(PlaneId::Bf109E3);
    return k;
}

void SoundBoard::start_crash(Audio* audio, const SoundLibrary& library, CrashHow how) {
    const std::optional<CrashLook> look = picked_crash(library);
    if (audio == nullptr || !audio->has_blasts() || !look) {
        return;
    }
    // Yours ends the flight it's on, and one you fly past needs its own height; another plane's
    // joins those still sounding.
    if (how != CrashHow::Other || past_ || bomb_sounds_.own_crash()) {
        stop_bombs(audio);
    }
    const float feet = kCrashFeet[static_cast<std::size_t>(crash_far_)];
    const bool air = *look == CrashLook::Collision;
    if (!flight_) {
        // (still over it, so only how far off it is changes it; a collision is level with you)
        flight_.emplace((how == CrashHow::Past ? kPastYouFeet : feet) / BombFlight::kFeetPerU,
                        how == CrashHow::Past ? BombFlight::kCruise : 0.0f, crash_as());
        flown_s_ = 0.0;
        flown_ticks_ = 0;
        next_bomb_ = 0;
        dropped_ = 0;
    }
    past_ = how == CrashHow::Past;
    ++dropped_;
    const float angle = crash_row(*look).angle_deg;
    constexpr float kAhead = 160.0f; // under a second's flight
    constexpr float kAside = 60.0f;
    if (how == CrashHow::Yours) {
        if (air) {
            flight_->collide_you(PlaneId::Bf109E3);
        } else {
            flight_->crash_you(angle);
        }
    } else if (air) {
        // (a u of height counts as 20 across: core/sound_space.hpp, height_factor)
        const float off = feet / BombFlight::kFeetPerU * SoundParams{}.height_factor;
        flight_->collide(crash_as(), PlaneId::Bf109E3, past_ ? kAhead : 0.0f, past_ ? kAside : off,
                         0.0f);
    } else {
        flight_->crash(crash_as(), angle, past_ ? kAhead : 0.0f, past_ ? kAside : 0.0f);
    }
}

// ---- The FLAK rows (#409 step 3) ----

std::optional<SoundBoard::FlakPick>
SoundBoard::picked_flak(const SoundLibrary& library) const noexcept {
    const int at = row_ - static_cast<int>(library.sounds().size() + library.music().size()) -
                   kGunTypes - kCalibres - static_cast<int>(bomb_charges().size()) - kCrashLooks;
    if (at < 0 || at >= kFlakRowCount) {
        return std::nullopt;
    }
    const FlakRow& row = kFlakRows[static_cast<std::size_t>(at)];
    return FlakPick{row.nation, row.kind};
}

float SoundBoard::flak_feet(FlakKind kind) const noexcept {
    const auto i = static_cast<std::size_t>(flak_far_);
    return kind == FlakKind::Heavy ? kBurstFeet[i] : kLightFeet[i];
}

void SoundBoard::start_flak(Audio* audio, const SoundLibrary& library, FlakHow how) {
    const std::optional<FlakPick> pick = picked_flak(library);
    if (audio == nullptr || !audio->has_blasts() || !pick) {
        return;
    }
    const bool heavy = pick->kind == FlakKind::Heavy;
    // (its gun is heard from low over it, its bursts from as high as you like: a flight each)
    const float feet = how == FlakHow::Past  ? (heavy ? kHeavyPastFeet : kLightPastFeet)
                       : !heavy              ? flak_feet(pick->kind)
                       : how == FlakHow::Gun ? kHeavyGunFeet
                                             : kHeavyPastFeet;
    const float height = feet / BombFlight::kFeetPerU;
    if (how == FlakHow::Past || past_ || (flight_ && flight_->world().bodies[0].z != height)) {
        stop_bombs(audio);
    }
    if (!flight_) {
        flight_.emplace(height, how == FlakHow::Past ? BombFlight::kCruise : 0.0f);
        flown_s_ = 0.0;
        flown_ticks_ = 0;
        next_bomb_ = 0;
        dropped_ = 0;
    }
    past_ = how == FlakHow::Past;
    if (past_) {
        // Three of them, as a group on the front line has, until you're out of their range.
        const float range = flak_stats(pick->nation, pick->kind).range_u;
        flight_->flak_gun(pick->nation, pick->kind, range + 10.0f, 30.0f);
        flight_->flak_gun(pick->nation, pick->kind, range + 45.0f, 55.0f);
        flight_->flak_gun(pick->nation, pick->kind, range + 25.0f, -40.0f);
        battery_left_ = static_cast<int>((2.0f * range + 60.0f) / BombFlight::kCruise *
                                         static_cast<float>(kTicksPerSecond));
    } else if (!heavy) {
        flak_left_ = std::max(flak_left_, kTicksPerSecond);
    } else if (how == FlakHow::Gun) {
        flight_->flak_fire(pick->nation, FlakKind::Heavy, 0.0f, 0.0f);
        ++dropped_;
    } else {
        flight_->flak_burst(pick->nation, flak_feet(FlakKind::Heavy) * kUPerFoot, 0.0f, 0.0f);
        ++dropped_;
    }
}

void SoundBoard::fire_flak(float dt, Audio* audio, const SoundLibrary& library,
                           const SoundParams& p, const Rules& rules, bool trigger) {
    const std::optional<FlakPick> pick = picked_flak(library);
    if (!pick || audio == nullptr) {
        return;
    }
    if (pick->kind == FlakKind::Heavy) {
        if (trigger && !crash_held_) { // once a press
            start_flak(audio, library, FlakHow::Gun);
        }
        fly(dt, audio, p, rules, 0.0f);
        return;
    }
    if (trigger && (!flight_ || past_)) {
        start_flak(audio, library, FlakHow::Gun);
    }
    if (trigger) {
        flak_left_ = std::max(flak_left_, 1);
    }
    flak_fired_ = flak_left_ > 0 ? flak_fired_ : 0;
    fly(dt, audio, p, rules, 0.0f, &*pick);
}

void SoundBoard::fire(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                      bool trigger) {
    if (audio == nullptr) {
        return;
    }
    // Refused, or dropped for another voice (its notice): not asked for again until G is let go.
    if (guns_.valid() && audio->ended(guns_)) {
        stop_guns(audio);
        refused_ = true;
    }
    refused_ = refused_ && trigger;
    if (trigger && !refused_ && (!firing_ || gun_fly_) &&
        (picked_gun(library) || bomb_guns(library))) {
        start_guns(audio, library, p, false); // (G held ends a fly-by)
    }
    if (!firing_) {
        return;
    }
    if (gun_fly_) {
        fly_s_ += dt;
        if (fly_s_ >= kFlyBySeconds) {
            stop_guns(audio);
            return;
        }
        audio->set(guns_, gun_heard(library, p));
        // A gunner's bursts, as the game's are timed (core/gunners.hpp), the middle one as it's
        // closest; the trigger's guns fire all the way past.
        const std::optional<GunUser> as = gun_as(library);
        const GunnerParams g;
        const float into = std::fmod(fly_s_ - kFlyBySeconds / 2.0f + g.burst_s / 2.0f +
                                         10.0f * (g.burst_s + g.pause_s),
                                     g.burst_s + g.pause_s);
        trigger = !as || !as->gunner || into < g.burst_s;
        if (!trigger) {
            held_s_ = 0.0; // the next burst's first round at its start
            sent_ = {};
        }
    }
    if (trigger) {
        // Each slot's rounds by this tick of the hold, as the game's ticks fire them (the first
        // at the press: core/gun_voice.hpp, rounds_by_tick).
        const auto tick = static_cast<std::int64_t>(held_s_ * kTicksPerSecond);
        std::array<int, kMaxGunSlots> rounds{};
        bool any = false;
        for (int s = 0; s < fired_play_.fit.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            if (!fired_play_.fires[i]) {
                continue;
            }
            const GunFitSlot& g = fired_play_.fit.slot[i];
            const std::int64_t due = rounds_by_tick(g.rpm * g.guns, tick);
            rounds[i] = static_cast<int>(due - sent_[i]);
            sent_[i] = due;
            rounds_ += rounds[i];
            any = any || rounds[i] > 0;
        }
        if (any) {
            audio->fire_guns(guns_, rounds);
        }
        held_s_ += std::min(static_cast<double>(dt), 0.1); // a stalled frame isn't a burst
    } else if (!gun_fly_ && age_s_ >= kGunHoldS) {
        stop_guns(audio);
        return;
    }
    age_s_ += static_cast<double>(dt);
}

const SoundEntry* SoundBoard::picked(const SoundLibrary& library) const noexcept {
    const auto at = static_cast<std::size_t>(row_);
    return row_ >= 0 && at < library.sounds().size() ? &library.sounds()[at] : nullptr;
}

std::vector<const EngineEntry*> SoundBoard::users(const SoundLibrary& library) const {
    std::vector<const EngineEntry*> out;
    const SoundEntry* e = picked(library);
    EngineFamily family = EngineFamily::Merlin;
    if (e == nullptr || !family_of_recipe(e->name, family)) {
        return out;
    }
    for (const EngineEntry& x : engine_entries()) {
        if (x.sound.family == family) {
            out.push_back(&x);
        }
    }
    return out;
}

const EngineEntry* SoundBoard::as_plane(const SoundLibrary& library) const {
    const std::vector<const EngineEntry*> u = users(library);
    return as_ > 0 && as_ <= static_cast<int>(u.size()) ? u[static_cast<std::size_t>(as_ - 1)]
                                                        : nullptr;
}

bool SoundBoard::preselect(const SoundLibrary& library, std::string_view name,
                           std::string_view as) {
    const std::vector<SoundEntry>& sounds = library.sounds();
    const auto it = std::find_if(sounds.begin(), sounds.end(),
                                 [&](const SoundEntry& e) { return e.name == name; });
    if (it == sounds.end()) {
        return preselect_gun(library, name, as);
    }
    row_ = static_cast<int>(it - sounds.begin());
    row_name_ = it->name;
    as_ = 0;
    if (as.empty()) {
        return true;
    }
    // ID or ID:STEP.
    const std::size_t colon = as.find(':');
    PlaneId plane = PlaneId::P26A;
    if (!find_plane(as.substr(0, colon), plane)) {
        return false;
    }
    int step = 0;
    if (colon != std::string_view::npos) {
        const std::string digits(as.substr(colon + 1));
        if (digits.empty() || digits.size() > 2 ||
            !std::all_of(digits.begin(), digits.end(),
                         [](char c) { return c >= '0' && c <= '9'; })) {
            return false;
        }
        step = std::stoi(digits);
    }
    const std::vector<const EngineEntry*> u = users(library);
    for (std::size_t i = 0; i < u.size(); ++i) {
        if (u[i]->plane == plane && u[i]->step == step) {
            as_ = static_cast<int>(i) + 1;
            return true;
        }
    }
    return false;
}

bool SoundBoard::preselect_gun(const SoundLibrary& library, std::string_view name,
                               std::string_view as) {
    for (int c = 0; c < kCalibres; ++c) {
        if (name == hit_name(kHitRows[static_cast<std::size_t>(c)])) {
            // A HITS row (build plan D), on the surface it's played as.
            row_ =
                static_cast<int>(library.sounds().size() + library.music().size()) + kGunTypes + c;
            row_name_ = std::string(name);
            as_ = 0;
            HitSurface surface = kStruck[0];
            if (!as.empty() && !parse_surface(as, surface)) {
                return false;
            }
            as_ = static_cast<int>(std::find(kStruck.begin(), kStruck.end(), surface) -
                                   kStruck.begin());
            return true;
        }
    }
    for (std::size_t b = 0; b < bomb_charges().size(); ++b) {
        if (name == bomb_name(bomb_charges()[b].weight_lb)) {
            // A BOMBS row (#409), from the height it's dropped from.
            row_ = static_cast<int>(library.sounds().size() + library.music().size() + b) +
                   kGunTypes + kCalibres;
            row_name_ = std::string(name);
            as_ = 0;
            const auto from = std::find_if(kBombFrom.begin(), kBombFrom.end(),
                                           [as](const BombFrom& f) { return as == f.id; });
            as_ = from != kBombFrom.end() ? static_cast<int>(from - kBombFrom.begin()) : 0;
            return as.empty() || from != kBombFrom.end();
        }
    }
    for (std::size_t r = 0; r < kCrashRows.size(); ++r) {
        if (name == kCrashRows[r].name) {
            // A CRASHES row (#409), of the plane it's played as.
            row_ = static_cast<int>(library.sounds().size() + library.music().size() +
                                    bomb_charges().size() + r) +
                   kGunTypes + kCalibres;
            row_name_ = std::string(name);
            PlaneId plane = PlaneId::P26A;
            const bool found = as.empty() || find_plane(as, plane);
            as_ = static_cast<int>(plane);
            return found;
        }
    }
    for (std::size_t r = 0; r < kFlakRows.size(); ++r) {
        if (name == kFlakRows[r].name) {
            // A FLAK row (#409), that far off.
            row_ = static_cast<int>(library.sounds().size() + library.music().size() +
                                    bomb_charges().size() + r) +
                   kGunTypes + kCalibres + kCrashLooks;
            row_name_ = std::string(name);
            as_ = 0;
            const std::array<float, 5>& feet =
                kFlakRows[r].kind == FlakKind::Heavy ? kBurstFeet : kLightFeet;
            const auto at = std::find_if(feet.begin(), feet.end(),
                                         [as](float off) { return as == fixed(off, 0) + "ft"; });
            flak_far_ = at != feet.end() ? static_cast<int>(at - feet.begin()) : flak_far_;
            return as.empty() || at != feet.end();
        }
    }
    int gun = -1;
    for (int t = 0; t < kGunTypes; ++t) {
        gun = name == gun_type_id(static_cast<GunType>(t)) ? t : gun;
    }
    if (gun < 0) {
        return false;
    }
    row_ = static_cast<int>(library.sounds().size() + library.music().size()) + gun;
    row_name_ = std::string(name);
    as_ = 0;
    if (as.empty()) {
        return true;
    }
    // ID, ID:STEP or ID:gunner.
    const std::size_t colon = as.find(':');
    PlaneId plane = PlaneId::P26A;
    if (!find_plane(as.substr(0, colon), plane)) {
        return false;
    }
    const std::string_view after =
        colon != std::string_view::npos ? as.substr(colon + 1) : std::string_view("0");
    const bool gunner = after == "gunner";
    int step = 0;
    if (!gunner) {
        if (after.empty() || after.size() > 2 ||
            !std::all_of(after.begin(), after.end(), [](char c) { return c >= '0' && c <= '9'; })) {
            return false;
        }
        step = std::stoi(std::string(after));
    }
    const std::vector<GunUser> u = gun_users(static_cast<GunType>(gun));
    for (std::size_t i = 0; i < u.size(); ++i) {
        if (u[i].plane == plane && u[i].gunner == gunner && (gunner || u[i].step == step)) {
            as_ = static_cast<int>(i) + 1;
            return true;
        }
    }
    return false;
}

RevsInput SoundBoard::revs_in(const SoundLibrary& library) const {
    RevsInput in;
    in.throttle = static_cast<float>(throttle_) / 100.0f;
    const EngineEntry* x = as_plane(library);
    if (x == nullptr) {
        return in;
    }
    // Idling at its spec's idle over its rated rpm, as in flight (build plan C).
    const EngineSound engine = sound_of(*x);
    const EngineSpec* spec = model_spec(library, engine);
    in.running = {true, engine.engines > 1};
    in.idle_share =
        idle_share_of(spec != nullptr ? spec->idle_rpm : 0, engine.rpm, revs_params_.idle_share);
    return in;
}

VoiceParams SoundBoard::heard(const SoundLibrary& library, const SoundParams& p,
                              const Rules& rules) const {
    VoiceParams v;
    const SoundEntry* e = picked(library);
    const EngineEntry* x = nullptr;
    if (loop_ && e != nullptr && e->ok()) {
        // A loop at the throttle's rpm share; an engine's as its plane's engine (#407). The live
        // pitch is left for the fly-by's Doppler.
        const Recipe& rec = e->parse.recipe;
        v.rpm = engine_share(static_cast<float>(throttle_) / 100.0f,
                             static_cast<float>(rec.idle) / static_cast<float>(kUnity));
        x = as_plane(library);
        // Its high-cut (a recipe's `highcut` line) times the tuning's, as written too.
        if (x != nullptr) {
            const EngineSound engine = sound_of(*x);
            v.engine = engine_tune(engine, rec, p.twin_detune, p.engine_highcut);
            // On the engine model (#419), as heard in flight (decided 49): its revs (following
            // the throttle while it plays, else where they aim) times its rated rpm, a twin's
            // right engine twin_detune higher; its load the throttle, firing; at the speed it
            // flies level at that throttle (so no overrun), through its spec's high-cut times
            // the tuning's (decided 50).
            if (model_spec(library, engine) != nullptr) {
                const float t = static_cast<float>(throttle_) / 100.0f;
                const RevsInput aim = revs_in(library);
                const std::int32_t air = airspeed_m_s(flying_u_s(*x, rules, t), rules.scale);
                for (int k = 0; k < std::clamp(engine.engines, 1, 2); ++k) {
                    EngineInputs& in = v.model[static_cast<std::size_t>(k)];
                    const float share = model_ ? revs_.revs(k) : revs_aim(aim, true, revs_params_);
                    const float detune = k == 1 ? 1.0f + p.twin_detune : 1.0f;
                    in.rpm = static_cast<std::int32_t>(
                        std::lround(share * static_cast<float>(engine.rpm) * detune * kUnity));
                    in.load = static_cast<std::int32_t>(std::lround(t * kUnity));
                    in.firing = true;
                    in.airspeed = air;
                    in.highcut = highcut_q16(p.engine_highcut);
                }
                // (balanced as in flight, #455)
                v.trim = model_balance(engine, t,
                                       static_cast<float>(v.model[0].rpm) /
                                           static_cast<float>(kUnity * std::max(1, engine.rpm)),
                                       static_cast<float>(air),
                                       static_cast<float>(
                                           airspeed_m_s(flying_u_s(*x, rules, 1.0f), rules.scale)))
                             .trim;
            } else {
                const float t = static_cast<float>(throttle_) / 100.0f;
                v.trim = recipe_balance(engine, t).trim;
                v.engine.level = recipe_level(engine.family, t);
                if (pops_) {
                    // Its pops as the throttle is shut (its `afterfire` line), its revs following;
                    // flown level, so none of a dive's.
                    v.pops.firing = engine.engines > 1 ? 3u : 1u;
                    v.pops.load = static_cast<std::int32_t>(std::lround(t * kUnity));
                    v.pops.rpm = static_cast<std::int32_t>(
                        std::lround(std::max(revs_.revs(0), revs_.revs(1)) *
                                    static_cast<float>(engine.rpm) * kUnity));
                }
            }
        } else {
            v.engine.highcut = highcut_q16(p.engine_highcut);
        }
    }
    // M: damage's muffle at its worst; as a plane in SIMULATION the fly-by also comes through
    // that plane's cockpit, and Enter's engine (yours) through its lighter muffle, each stacked
    // with M's as they will be in flight (#410).
    Muffle through{muffle_ ? muffle_hz(1.0f, 0.0f, p) : kOpenHz, 1.0f};
    const HearMode mode = x != nullptr ? mode_ : HearMode::Arcade;
    if (fly_) {
        const Heard h = fly_by_heard(fly_s_, p);
        v.gain = h.gain;
        v.pan = h.pan;
        v.pitch *= h.pitch;
        if (x != nullptr) {
            v.trim *= own_engine_gain(mode, p) * std::max(0.0f, p.other_engines);
            through = stack_muffles(outside_muffle(mode, true, cockpit_of(x->plane), p), through);
        }
    } else if (x != nullptr) {
        // Your engine at the mode's in-flight level (owner, 2026-12-19): ARCADE's bed
        // (own_engine) or SIMULATION's loud engine from that plane's cockpit (sim_own_engine),
        // duller through it (own_engine_muffle), so C compares the two. As written it plays at
        // full loudness.
        v.gain = own_engine_gain(mode, p);
        through = stack_muffles(own_engine_muffle(mode, cockpit_of(x->plane), p), through);
    }
    v.gain *= through.gain;
    v.muffle_hz = through.hz;
    return v;
}

void SoundBoard::stop(Audio* audio) {
    if (audio != nullptr) {
        audio->stop(voice_);
    }
    voice_ = Voice{};
    playing_ = false;
    fly_ = false;
    model_ = false;
    pops_ = false;
    stop_guns(audio);
    stop_hits(audio);
    stop_bombs(audio);
    stop_trouble(audio);
    stop_wound(audio);
}

void SoundBoard::start(Audio* audio, const SoundLibrary& library, const SoundParams& p,
                       const Rules& rules, bool fly) {
    stop(audio);
    const SoundEntry* e = picked(library);
    if (e == nullptr || !e->ok() || audio == nullptr) {
        return;
    }
    loop_ = e->parse.recipe.loop;
    fly_ = fly;
    fly_s_ = 0.0f;
    played_s_ = 0.0f;
    length_s_ = static_cast<float>(e->samples.size()) / static_cast<float>(kSampleRate);
    PlayOptions how;
    how.pauses = false; // the board plays on over a paused game
    // As a plane whose family has a good spec, the engine model on that plane's row (#419), its
    // revs starting on their aim; else the recipe.
    const EngineEntry* x = loop_ ? as_plane(library) : nullptr;
    const EngineSound engine = x != nullptr ? sound_of(*x) : EngineSound{};
    model_ =
        x != nullptr && model_spec(library, engine) != nullptr && audio->has_engine(engine.family);
    if (model_) {
        revs_ = EngineRevs{};
        revs_.update(revs_in(library), ticks(), revs_params_);
        const char* id = family_id(engine.family);
        voice_ = audio->start_engine(
            engine.family, engine_row(engine), std::clamp(engine.engines, 1, 2),
            {engine_seed(id, 0, 0), engine_seed(id, 1, 0)}, heard(library, p, rules), how);
    } else {
        pops_ = x != nullptr && e->parse.recipe.afterfire.size > 0;
        if (pops_) {
            revs_ = EngineRevs{};
            revs_.update(revs_in(library), ticks(), revs_params_);
        }
        voice_ = audio->start(audio->sound(e->name), heard(library, p, rules), how);
    }
    tuned_ = p;
    playing_ = voice_.valid();
    model_ = model_ && playing_;
    pops_ = pops_ && playing_;
    fly_ = fly_ && playing_;
    // Started on a bank before the library's (a new one still waiting, Audio::update): a loop
    // starts again once it's there (update).
    restart_ = playing_ && loop_ && !fly_ && !audio->has_version(library.version());
}

std::uint32_t SoundBoard::ticks() const noexcept {
    return static_cast<std::uint32_t>(clock_s_ * kTicksPerSecond);
}

bool SoundBoard::key(std::optional<MenuInput> nav, SDL_Scancode key, Audio* audio,
                     const SoundLibrary& library, const SoundParams& p, const Rules& rules) {
    const int n = rows(library);
    const auto pick = [&](int dir) {
        const int to = std::clamp(row_ + dir, 0, std::max(0, n - 1));
        if (to != row_) {
            stop(audio);
            row_ = to;
            as_ = 0; // another sound: as written
            trouble_ = -1;
            wound_scene_ = -1;
            row_name_ = row_name_of(library, row_);
        }
    };
    // On the model the load moves at once and the revs follow over the next frames (update).
    const auto set_throttle = [&](int by) {
        if (picked_crash(library)) {
            // A CRASHES row: how far off the next one is.
            crash_far_ = std::clamp(crash_far_ + (by > 0 ? 1 : -1), 0,
                                    static_cast<int>(kCrashFeet.size()) - 1);
            stop(audio);
            return;
        }
        if (picked_flak(library)) {
            // A FLAK row: the same.
            flak_far_ = std::clamp(flak_far_ + (by > 0 ? 1 : -1), 0,
                                   static_cast<int>(kBurstFeet.size()) - 1);
            stop(audio);
            return;
        }
        throttle_ = std::clamp(throttle_ + by, 0, 100);
        if (playing_ && loop_ && audio != nullptr) {
            audio->set(voice_, heard(library, p, rules));
        }
    };
    if (nav) {
        switch (*nav) {
        case MenuInput::Up:
            pick(-1);
            break;
        case MenuInput::Down:
            pick(1);
            break;
        case MenuInput::Left:
            set_throttle(-10);
            break;
        case MenuInput::Right:
            set_throttle(10);
            break;
        case MenuInput::Select:
            if (picked_crash(library)) {
                start_crash(audio, library, CrashHow::Other);
            } else if (picked_flak(library)) {
                start_flak(audio, library, FlakHow::One);
            } else if (picked_bomb(library)) {
                // A BOMBS row: one from your plane, on the flight it's on.
                start_bombs(audio, library, rules, false);
                if (flight_) {
                    flight_->drop(rules, *picked_bomb(library));
                    ++dropped_;
                }
            } else if (playing_ && loop_ && !fly_) {
                stop(audio); // a loop: Enter again stops it
            } else {
                start(audio, library, p, rules, false);
            }
            break;
        case MenuInput::Back:
            return true;
        default:
            break;
        }
        return false;
    }
    if (key == SDL_SCANCODE_F) {
        if (picked_gun(library)) {
            start_guns(audio, library, p, true);
        } else if (picked_hit(library)) {
            start_hits(audio, library, p, true);
        } else if (picked_bomb(library)) {
            start_bombs(audio, library, rules, true);
        } else if (picked_crash(library)) {
            start_crash(audio, library, CrashHow::Past);
        } else if (picked_flak(library)) {
            start_flak(audio, library, FlakHow::Past);
        } else {
            start(audio, library, p, rules, true);
        }
    } else if (key == SDL_SCANCODE_M) {
        muffle_ = !muffle_;
        if (playing_ && audio != nullptr) {
            audio->set(voice_, heard(library, p, rules));
        }
        if (firing_ && audio != nullptr) {
            audio->set(guns_, gun_heard(library, p));
        }
        if (hitting_ && audio != nullptr) {
            audio->set(hits_, hits_heard(p));
        }
    } else if (picked_flak(library) &&
               (key == SDL_SCANCODE_C || key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E)) {
        // A FLAK row: C its Sound Mode.
        if (key == SDL_SCANCODE_C) {
            mode_ = mode_ == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
        }
    } else if (picked_crash(library) &&
               (key == SDL_SCANCODE_C || key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E)) {
        // A CRASHES row: C its Sound Mode, those on their way coming as they'd have come; Q and E
        // the plane.
        if (key == SDL_SCANCODE_C) {
            mode_ = mode_ == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
        } else {
            as_ = (as_ + (key == SDL_SCANCODE_E ? 1 : kPlaneTypes - 1)) % kPlaneTypes;
            stop(audio);
        }
    } else if (picked_bomb(library) &&
               (key == SDL_SCANCODE_C || key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E)) {
        // A BOMBS row: C its Sound Mode, the bombs in the air falling on and the blasts on their
        // way coming as they'd have come, as in flight; Q and E where they fall from, a new flight.
        if (key == SDL_SCANCODE_C) {
            mode_ = mode_ == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
            if (firing_) {
                stop_guns(audio); // (its slots' mixes change; G still held fires anew)
            }
        } else {
            const auto places = static_cast<int>(kBombFrom.size());
            as_ = (as_ + (key == SDL_SCANCODE_E ? 1 : places - 1)) % places;
            stop(audio);
        }
    } else if (picked_hit(library) &&
               (key == SDL_SCANCODE_C || key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E)) {
        // A HITS row: C its Sound Mode, what's under the hits on you with it, so it stops them (G
        // still held lands them anew; flying past, it's set as it goes); Q and E what's struck,
        // from the next hit.
        if (key == SDL_SCANCODE_C) {
            mode_ = mode_ == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
            if (!hit_fly_) {
                stop_hits(audio);
            }
        } else {
            as_ = (as_ + (key == SDL_SCANCODE_E ? 1 : kHitSurfaces - 1)) % kHitSurfaces;
        }
    } else if (const std::optional<GunType> gun = picked_gun(library);
               gun && (key == SDL_SCANCODE_C || key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E)) {
        // A GUNS row (#408): C its Sound Mode as a plane; Q and E alone, then each plane that
        // fires it. Each stops what fires (its slots' mixes change), G still held firing anew;
        // flying past, C sets it as it goes (one mix for both), and another plane flies past again.
        const bool flying = gun_fly_;
        if (key == SDL_SCANCODE_C) {
            if (gun_as(library)) {
                mode_ = mode_ == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
                if (!flying) {
                    stop_guns(audio);
                }
            }
        } else {
            const int planes = static_cast<int>(gun_users(*gun).size());
            if (planes > 0) {
                as_ = (as_ + (key == SDL_SCANCODE_E ? 1 : planes)) % (planes + 1);
                stop_guns(audio);
                if (flying) {
                    start_guns(audio, library, p, true);
                }
            }
        }
    } else if (key == SDL_SCANCODE_C) {
        // As a plane, Sound Mode for the preview (#407): ARCADE or SIMULATION, gliding as in
        // flight.
        if (as_plane(library) != nullptr || picked_wounds(library)) {
            mode_ = mode_ == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
            if (playing_ && audio != nullptr) {
                audio->set(voice_, heard(library, p, rules));
            }
        }
    } else if (key == SDL_SCANCODE_Q || key == SDL_SCANCODE_E) {
        // An engine's planes (#407): as written, then each plane and step that uses it, round.
        const int planes = static_cast<int>(users(library).size());
        if (planes > 0) {
            as_ = (as_ + (key == SDL_SCANCODE_E ? 1 : planes)) % (planes + 1);
            stop_trouble(audio); // (another plane's starts over)
            trouble_ = -1;
            if (playing_ && loop_ && !fly_) {
                // A twin's second engine comes in at its start.
                start(audio, library, p, rules, false);
            } else if (playing_ && loop_ && fly_) {
                // Flying past: as another plane on the model, or between the model and the
                // recipe, it flies past again.
                start(audio, library, p, rules, true);
            } else if (playing_ && audio != nullptr) {
                audio->set(voice_, heard(library, p, rules));
            }
        }
    }
    return false;
}

void SoundBoard::update(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                        const Rules& rules, const RevsParams& revs, bool trigger) {
    clock_s_ += static_cast<double>(dt);
    revs_params_ = revs;
    // The lists changed (a recipe read again, one added): the same row by name.
    if (library.version() != seen_) {
        seen_ = library.version();
        int found = -1;
        for (int i = 0; i < rows(library) && found < 0; ++i) {
            found = row_name_of(library, i) == row_name_ ? i : -1;
        }
        row_ = found >= 0 ? found : std::clamp(row_, 0, std::max(0, rows(library) - 1));
        row_name_ = row_name_of(library, row_);
        // The same engine's plane kept (#407), if it's still the same sound; a gun's too.
        const std::optional<GunType> gun = picked_gun(library);
        const int planes = picked_crash(library)  ? kPlaneTypes - 1
                           : picked_bomb(library) ? static_cast<int>(kBombFrom.size()) - 1
                           : picked_hit(library)  ? kHitSurfaces - 1
                                                  : static_cast<int>(gun ? gun_users(*gun).size()
                                                                         : users(library).size());
        as_ = found >= 0 ? std::min(as_, planes) : 0;
        restart_ = restart_ || (playing_ && loop_ && !fly_);
    }
    // A GUNS row: G held fires it (#408); a HITS row, lands it; a BOMBS row, drops a stick (#409).
    fire(dt, audio, library, p, trigger);
    strike(dt, audio, library, p, trigger);
    drop_bombs(dt, audio, library, p, rules, trigger);
    if (picked_crash(library) && audio != nullptr) {
        // A CRASHES row: G is yours, once a press.
        if (trigger && !crash_held_) {
            start_crash(audio, library, CrashHow::Yours);
        }
        fly(dt, audio, p, rules, 0.0f);
    }
    fire_flak(dt, audio, library, p, rules, trigger);
    if (trigger && !crash_held_ && !users(library).empty()) {
        start_trouble(audio, library, rules); // an engine's: G is its next trouble, once a press
    }
    if (trigger && !crash_held_ && picked_wounds(library)) {
        start_wound(audio, rules); // your wounds': the next, once a press
    }
    fly_trouble(dt, audio, library, p);
    fly_wound(dt, audio, library, p);
    crash_held_ = trigger;
    // A loop playing starts again with its new recipe or spec once the audio has them (a new bank
    // can wait a while: Audio::update), so it never starts on the old.
    if (restart_ && audio != nullptr && audio->has_version(library.version())) {
        restart_ = false;
        if (playing_ && loop_ && !fly_) {
            start(audio, library, p, rules, false);
        }
    }
    if (!playing_ || audio == nullptr) {
        return;
    }
    // On the model, its revs follow the throttle (the world's ticks, by the board's clock); and for
    // a recipe's pops.
    const std::array<float, 2> was = revs_.all();
    if (model_ || pops_) {
        revs_.update(revs_in(library), ticks(), revs_params_);
    }
    const bool revving = (model_ || pops_) && revs_.all() != was;
    const VoiceParams now = heard(library, p, rules);
    played_s_ += dt * (loop_ ? 1.0f : now.pitch); // a one-shot's place in its samples
    // The tuning reloaded while it plays (its sound.* keys; sound.engine_highcut moves an
    // engine's high-cut, which the synth and the model glide to): heard anew.
    const bool retuned = p != tuned_;
    tuned_ = p;
    if (fly_) {
        fly_s_ += dt;
        if (fly_s_ >= kFlyBySeconds) {
            stop(audio);
            return;
        }
        if (!loop_ && played_s_ >= length_s_) {
            // A one-shot flies past again and again, back to back.
            audio->stop(voice_);
            PlayOptions how;
            how.pauses = false;
            const SoundEntry* e = picked(library);
            voice_ = e != nullptr ? audio->start(audio->sound(e->name), now, how) : Voice{};
            played_s_ = 0.0f;
            playing_ = voice_.valid();
            fly_ = playing_;
        } else {
            audio->set(voice_, now);
        }
    } else if (!loop_ && played_s_ >= length_s_) {
        stop(audio); // it has ended: its handle back
    } else if (retuned || revving) {
        audio->set(voice_, now);
    }
}

void SoundBoard::draw(SDL_Renderer* r, const SoundLibrary& library, const Settings& s,
                      bool has_audio, const SoundParams& p, const Rules& rules, int view_w,
                      int view_h) const {
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    ui::fill(r, {0.0f, 0.0f, w, h}, ui::kBackground);
    ui::centred(r, 0.0f, w, 6.0f, "SOUND BOARD", ui::kTitle);
    if (s.mute) {
        ui::text_right(r, w - 8.0f, 6.0f, "MUTED IN GAME", ui::kWarn);
    }

    // The list: the sounds, then the tunes.
    const float list_x = 8.0f;
    const float top = 22.0f;
    const float list_w = 148.0f;
    const float bottom = h - 26.0f;
    ui::fill(r, {list_x, top, list_w, bottom - top}, ui::kPanel);
    struct Line {
        std::string text;
        SDL_Color colour;
        int row; // -1: a heading
    };
    std::vector<Line> lines;
    const std::vector<SoundEntry>& sounds = library.sounds();
    const std::vector<std::string>& music = library.music();
    const std::size_t chars = static_cast<std::size_t>((list_w - 12.0f) / ui::kGlyph);
    lines.push_back({"SOUNDS (" + std::to_string(sounds.size()) + ")", ui::kDim, -1});
    if (sounds.empty()) {
        lines.push_back({"NONE FOUND", ui::kOff, -1});
    }
    for (std::size_t i = 0; i < sounds.size(); ++i) {
        const SoundEntry& e = sounds[i];
        const std::string name = (e.custom ? "*" : "") + e.name;
        lines.push_back({cut(name, chars), e.ok() ? ui::kText : ui::kBad, static_cast<int>(i)});
    }
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"MUSIC (" + std::to_string(music.size()) + ")", ui::kDim, -1});
    if (music.empty()) {
        // (the list is 17 characters wide)
        lines.push_back({"NONE YET: THE", ui::kOff, -1});
        lines.push_back({"TUNES COME WITH", ui::kOff, -1});
        lines.push_back({"M1 (#213)", ui::kOff, -1});
    }
    for (std::size_t i = 0; i < music.size(); ++i) {
        lines.push_back({cut(music[i], chars), ui::kText, static_cast<int>(sounds.size() + i)});
    }
    // The GUNS rows (#408): each gun type by its id; * a custom spec, amber one playing its
    // calibre's generic spec, red one with none to play.
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"GUNS (" + std::to_string(kGunTypes) + ")", ui::kDim, -1});
    const int gun_row = static_cast<int>(sounds.size() + music.size());
    for (int t = 0; t < kGunTypes; ++t) {
        const GunSpecEntry& g = library.gun_specs()[static_cast<std::size_t>(t)];
        const std::string name =
            (g.custom ? "*" : "") + std::string(gun_type_id(static_cast<GunType>(t)));
        lines.push_back({cut(name, chars),
                         !g.ok()     ? ui::kBad
                         : g.generic ? ui::kWarn
                                     : ui::kText,
                         gun_row + t});
    }
    // The HITS rows (build plan D): each calibre.
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"HITS (" + std::to_string(kCalibres) + ")", ui::kDim, -1});
    for (int c = 0; c < kCalibres; ++c) {
        lines.push_back({cut(hit_name(kHitRows[static_cast<std::size_t>(c)]), chars), ui::kText,
                         gun_row + kGunTypes + c});
    }
    // The BOMBS rows (#409): each weight the roster drops.
    const std::span<const BombCharge> bombs = bomb_charges();
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"BOMBS (" + std::to_string(bombs.size()) + ")", ui::kDim, -1});
    for (std::size_t b = 0; b < bombs.size(); ++b) {
        lines.push_back({cut(bomb_name(bombs[b].weight_lb), chars), ui::kText,
                         gun_row + kGunTypes + kCalibres + static_cast<int>(b)});
    }
    // The CRASHES rows (#409 step 2): each look, and a collision.
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"CRASHES (" + std::to_string(kCrashLooks) + ")", ui::kDim, -1});
    for (int k = 0; k < kCrashLooks; ++k) {
        lines.push_back({kCrashRows[static_cast<std::size_t>(k)].name, ui::kText,
                         gun_row + kGunTypes + kCalibres + static_cast<int>(bombs.size()) + k});
    }
    // The FLAK rows (#409 step 3): each nation's three guns.
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"FLAK (" + std::to_string(kFlakRowCount) + ")", ui::kDim, -1});
    for (int k = 0; k < kFlakRowCount; ++k) {
        lines.push_back(
            {kFlakRows[static_cast<std::size_t>(k)].name, ui::kText,
             gun_row + kGunTypes + kCalibres + static_cast<int>(bombs.size()) + kCrashLooks + k});
    }
    const int shown = std::max(1, static_cast<int>((bottom - top - 4.0f) / kLine));
    int lit_line = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        lit_line = lines[i].row == row_ ? static_cast<int>(i) : lit_line;
    }
    const int first =
        std::clamp(lit_line - shown / 2, 0, std::max(0, static_cast<int>(lines.size()) - shown));
    for (int i = first; i < static_cast<int>(lines.size()) && i < first + shown; ++i) {
        const Line& line = lines[static_cast<std::size_t>(i)];
        const float y = top + 2.0f + static_cast<float>(i - first) * kLine;
        const bool lit = line.row >= 0 && line.row == row_;
        if (lit) {
            ui::fill(r, {list_x + 2.0f, y, list_w - 4.0f, kLine - 1.0f}, kLit);
        }
        ui::text(r, list_x + 6.0f, y + 1.0f, line.text,
                 lit && line.colour.r == ui::kText.r ? ui::kTitle : line.colour);
    }

    // The picked one.
    const float px = list_x + list_w + 8.0f;
    const float pw = w - px - 8.0f;
    ui::fill(r, {px, top, pw, bottom - top}, ui::kPanel);
    const std::size_t wide = static_cast<std::size_t>((pw - 12.0f) / ui::kGlyph);
    const SoundEntry* e = picked(library);
    const auto at = static_cast<std::size_t>(row_);
    const bool tune = e == nullptr && at >= sounds.size() && at - sounds.size() < music.size();
    const std::optional<GunType> gun = picked_gun(library);
    const std::optional<Calibre> hit = picked_hit(library);
    const std::optional<float> bomb = picked_bomb(library);
    const std::optional<CrashLook> crash = picked_crash(library);
    const std::optional<FlakPick> flak = picked_flak(library);
    const bool heavy = flak && flak->kind == FlakKind::Heavy;
    float y = top + 4.0f;
    const auto say = [&](const std::string& text, SDL_Color c) {
        ui::text(r, px + 6.0f, y, cut(text, wide), c);
        y += kLine;
    };
    if (e != nullptr) {
        say(e->name + (e->custom ? " (CUSTOM)" : ""), ui::kTitle);
        const Recipe& rec = e->parse.recipe;
        const double secs = static_cast<double>(rec.length) / kSampleRate;
        // (the panel is 37 characters wide at 1080p's 480 x 270 view)
        say(rec.loop ? "LOOP (SHOWN: ITS " + fixed(secs, 2) + " S PREVIEW)"
                     : "ONE-SHOT: " + fixed(secs, 2) + " S",
            ui::kDim);
    } else if (tune) {
        say(music[at - sounds.size()], ui::kTitle);
        say("TUNE: PLAYS FROM M1 (#213)", ui::kDim);
    } else if (gun) {
        // A gun type (#408): its spec's name, and which spec plays.
        const GunSpecEntry& g = library.gun_specs()[static_cast<std::size_t>(*gun)];
        say(g.ok() ? g.parse.spec.name + (g.custom ? " (CUSTOM)" : "") : upper(gun_type_id(*gun)),
            ui::kTitle);
        say(!g.ok() ? std::string("GUN: NO SPEC TO PLAY: SILENT")
            : g.generic
                ? "GUN: PLAYS THE " + upper(calibre_word(g.parse.spec.calibre)) + " GENERIC SPEC"
                : "GUN: " + upper(gun_type_id(*gun)) + ", ITS OWN SPEC",
            g.ok() && !g.generic ? ui::kDim : ui::kWarn);
    } else if (hit) {
        const HitRound& round = hit_round(*hit);
        say(upper(calibre_word(*hit)) + " HITS", ui::kTitle);
        say(round.solid ? std::string("SOLID SHOT: A CRASH, NO BURST")
            : round.filler_dg == 0
                ? std::string("NO EXPLOSIVE: NO BURST")
                : fixed(round.filler_dg / 10.0, 0) + " G OF EXPLOSIVE: IT BURSTS",
            ui::kDim);
    } else if (crash) {
        const CrashPlane plane = crash_plane(crash_as());
        say(crash_row(*crash).title, ui::kTitle);
        say(std::to_string(plane.mass_kg) + " KG OF " + upper(stuff_word(plane.body)) +
                (plane.wings != plane.body ? ", " + upper(stuff_word(plane.wings)) + " WINGS"
                                           : std::string()),
            ui::kDim);
    } else if (flak) {
        // Whose gun, its shell or what it plays as.
        say(std::string(nation_adjective(flak->nation)) + " " +
                upper(flak_stats(flak->nation, flak->kind).name),
            ui::kTitle);
        const FlakShellSpec& shell = flak_shell(flak_shell_of(flak->nation));
        const GunFit fit = flak_gun_fit(flak->nation, flak->kind);
        say(heavy ? weight_text(static_cast<float>(shell.calibre_um) / 1000.0f) + " MM SHELL, " +
                        fixed(shell.burst_g / 1000.0, 2) + " KG OF TNT"
                  : "PLAYS THE " + upper(gun_type_id(fit.slot[0].type)) + ", " +
                        std::to_string(fit.slot[0].rpm) + " RPM",
            ui::kDim);
    } else if (bomb) {
        say(weight_text(*bomb) + " LB BOMB", ui::kTitle);
        say("ITS REAL CHARGE: " + fixed(bomb_charge_g(*bomb) / 1000.0, 1) + " KG OF TNT", ui::kDim);
    } else {
        say("NOTHING TO PICK", ui::kDim);
    }
    // How it plays, under the waveform: its lines first, so the waveform leaves them room.
    std::vector<std::pair<std::string, SDL_Color>> info;
    const auto note = [&](std::string text, SDL_Color c) { info.emplace_back(std::move(text), c); };
    const float cut_hz = muffle_hz(1.0f, 0.0f, p);
    if (!bomb && !crash && !flak) { // (M is not for the bombs, crashes or flak: the cockpit is)
        note(muffle_ ? "MUFFLE: ON, " + fixed(cut_hz, 0) + " HZ" : "MUFFLE: OFF",
             muffle_ ? ui::kWarn : ui::kText);
    }
    if (e != nullptr && e->parse.recipe.loop) {
        // The throttle's rpm (#407): the engine's own as a plane, else the recipe's; a jet's
        // spool share from its idle.
        const Recipe& rec = e->parse.recipe;
        const float share = engine_share(static_cast<float>(throttle_) / 100.0f,
                                         static_cast<float>(rec.idle) / static_cast<float>(kUnity));
        const EngineEntry* x = as_plane(library);
        const EngineSound engine = x != nullptr ? sound_of(*x) : EngineSound{};
        const EngineSpec* spec = x != nullptr ? model_spec(library, engine) : nullptr;
        const std::string throttle = "THROTTLE " + std::to_string(throttle_) + "%: ";
        if (spec != nullptr) {
            // On the engine model: where its revs head, from its spec's idle to rated, and the
            // speed it flies level at (decided 49).
            const float t = static_cast<float>(throttle_) / 100.0f;
            const float aim = revs_aim(revs_in(library), true, revs_params_);
            note(throttle + fixed(aim * static_cast<float>(engine.rpm), 0) + " RPM AT " +
                     fixed(mph_of(flying_u_s(*x, rules, t), rules.scale), 0) + " MPH",
                 ui::kText);
        } else if (rec.idle > 0) {
            note(throttle + "SPOOL " + fixed(share * 100.0f, 0) + "%", ui::kText);
        } else {
            const int rated = engine.rpm > 0 ? engine.rpm : recipe_rpm(rec);
            note(throttle + fixed(share * static_cast<float>(rated), 0) + " RPM", ui::kText);
        }
        if (spec != nullptr) {
            // The model's own (its spec's `highcut` line), not the recipe's, times
            // sound.engine_highcut as a recipe's (decided 50); none, nothing cut, as a recipe.
            note(spec->highcut_mhz > 0 ? highcut_line(spec->highcut_mhz, p, " (ITS SPEC)")
                                       : std::string("NO HIGH CUT (ITS SPEC)"),
                 ui::kText);
        } else if (rec.highcut > 0) {
            // The engine's high-cut (owner, 2026-12-19): its recipe's, times sound.engine_highcut.
            note(highcut_line(rec.highcut, p, ""), ui::kText);
        }
        // An engine family's: as written, or as which plane, its engine, and its prop.
        const std::vector<const EngineEntry*> planes = users(library);
        if (!planes.empty() && x == nullptr) {
            note("AS WRITTEN" + (rec.rpm > 0 ? ", AT " + std::to_string(rec.rpm) + " RPM" : ""),
                 ui::kText);
            note(planes.size() == 1 ? std::string("1 PLANE PLAYS IT")
                                    : std::to_string(planes.size()) + " PLANES AND STEPS PLAY IT",
                 ui::kDim);
        } else if (x != nullptr) {
            const bool ladder = find_step(x->plane, FitPart::Engine, x->step) != nullptr;
            note("AS " + std::to_string(as_) + "/" + std::to_string(planes.size()) + ": " +
                     upper(model_name(x->plane)) +
                     (ladder ? " STEP " + std::to_string(x->step) : ""),
                 ui::kTitle);
            // What it plays (#419): its family's engine model, else its recipe and why.
            const auto f = static_cast<std::size_t>(engine.family);
            const EngineSpecEntry* entry =
                f < library.engine_specs().size() ? &library.engine_specs()[f] : nullptr;
            if (spec != nullptr) {
                note("ENGINE MODEL: " + upper(family_id(engine.family)) +
                         (entry->custom ? " (CUSTOM)" : "") + (engine.shroud ? ", SHROUDS" : ""),
                     ui::kGood);
            } else if (entry != nullptr && entry->read) {
                note("RECIPE: ITS SPEC HAS MISTAKES", ui::kWarn);
            } else {
                note("RECIPE: NO ENGINE SPEC", ui::kText);
            }
            const std::string twin = engine.engines > 1 ? ", TWIN" : "";
            if (engine.rpm > 0) {
                const double factor =
                    static_cast<double>(rpm_factor(engine, rec)) / static_cast<double>(kUnity);
                // (the recipe's pitch factor; the model plays the rpm itself)
                note(std::string(engine.engine) + ": " + std::to_string(engine.rpm) + " RPM" +
                         (spec != nullptr ? std::string() : " X" + fixed(factor, 2)),
                     ui::kText);
                note(std::to_string(engine.blades) + " BLADES X " +
                         (engine.reduction == 10000 ? std::string("1 (DIRECT)")
                                                    : fixed(engine.reduction / 10000.0, 3)) +
                         ": " + fixed(blade_pass_mhz(engine) / 1000.0, 1) + " HZ" + twin,
                     ui::kText);
            } else {
                note(std::string(engine.engine) + ": AS WRITTEN", ui::kText);
                note("NO PROP" + twin, ui::kText);
            }
            // Sound Mode for the preview (C), and that plane's cockpit: your engine at the mode's
            // in-flight level (Enter), and the outside through the cockpit in SIMULATION, else
            // open air (F).
            const Cockpit cockpit = cockpit_of(x->plane);
            const bool sim = mode_ == HearMode::Simulation;
            note(std::string(sim ? "SIMULATION, " : "ARCADE, ") + cockpit_name(cockpit),
                 sim ? ui::kWarn : ui::kText);
            // (the mode's level, and what its balance turns this engine to, #455)
            const std::string you =
                "YOU " + decibels(own_engine_gain(mode_, p) *
                                  engine_trim(*x, engine, spec != nullptr, rules));
            if (sim) {
                // Yours through the cockpit's lighter muffle, as loud (owner, 2026-12-19); the
                // outside through it. Two lines: one wouldn't fit the panel's 37 characters.
                const Muffle own = own_engine_muffle(mode_, cockpit, p);
                const Muffle outside = cockpit_muffle(cockpit, p);
                note(you + " " + fixed(own.hz, 0) + " HZ", ui::kText);
                note("OUTSIDE " + fixed(outside.hz, 0) + " HZ " + decibels(outside.gain),
                     ui::kText);
            } else {
                note(you + ", OUTSIDE OPEN AIR", ui::kText);
            }
        }
    }
    const GunSpecEntry* gun_spec =
        gun ? &library.gun_specs()[static_cast<std::size_t>(*gun)] : nullptr;
    if (gun_spec != nullptr && gun_spec->ok()) {
        // A gun type (#408): the figures you hear and what the model makes of them (its energy its
        // report's, its impulse its thump's), then what G fires. Its action, weight and ring set
        // the mechanism, so they're shown only while a mix has it (decided 45: none does).
        const GunSoundSpec& g = gun_spec->parse.spec;
        const bool mechanism = mechanism_heard();
        note(upper(calibre_word(g.calibre)) + ", " + fixed(g.energy_j / 1000.0, 1) + " KJ, " +
                 fixed(g.impulse_mns / 1000.0, 0) + " N S",
             ui::kText);
        if (mechanism) {
            note(upper(action_word(g.action)) + ", " + fixed(g.weight_g / 1000.0, 1) + " KG",
                 ui::kText);
        }
        note("REPORT " + fixed(report_mhz_of(g) / 1000.0, 0) +
                 (mechanism ? "  RING " + fixed(ring_mhz_of(g) / 1000.0, 0) : std::string()) +
                 "  KNOCK " + fixed(knock_mhz_of(g) / 1000.0, 0) + " HZ",
             ui::kText);
        const GunPlay play = gun_play(library);
        const std::optional<GunUser> as = gun_as(library);
        const bool bomber = as && plane_type(as->plane).role == Role::Bomber;
        const bool outside = guns_outside(library);
        const int planes = static_cast<int>(gun_users(*gun).size());
        if (!as) {
            note("ALONE: 1 GUN AT " + std::to_string(gun_sheet_rpm(*gun)) +
                     (gun_fly_ ? " RPM, OUTSIDE" : " RPM, CLOSE MIX"),
                 ui::kText);
            note(planes == 0   ? std::string("NO PLANE FIRES IT")
                 : planes == 1 ? std::string("1 PLANE FIRES IT")
                               : std::to_string(planes) + " PLANES AND STEPS FIRE IT",
                 ui::kDim);
        } else {
            note("AS " + std::to_string(as_) + "/" + std::to_string(planes) + ": " +
                     upper(model_name(as->plane)) +
                     (bomber       ? std::string(" GUNNERS")
                      : as->gunner ? std::string(" GUNNER")
                                   : " STEP " + std::to_string(as->step)),
                 ui::kTitle);
            // The guns that fire, in the mode's mix: slots alike (type, rate and mix) on one line.
            const std::array<GunSlotPlay, kMaxGunSlots> slots =
                outside ? outside_slots(play.fit) : own_slots(play.fit, mode_, p);
            static constexpr std::array<const char*, kGunMixes> kMix{"CLOSE", "COWL", "WING",
                                                                     "GUNNER", "OUTSIDE"};
            std::array<bool, kMaxGunSlots> told{};
            for (int k = 0; k < play.fit.count; ++k) {
                const auto i = static_cast<std::size_t>(k);
                if (!play.fires[i] || told[i]) {
                    continue;
                }
                const GunFitSlot& f = play.fit.slot[i];
                int guns = 0;
                for (int o = k; o < play.fit.count; ++o) {
                    const auto j = static_cast<std::size_t>(o);
                    const GunFitSlot& other = play.fit.slot[j];
                    if (play.fires[j] && other.type == f.type && other.rpm == f.rpm &&
                        slots[j].mix == slots[i].mix) {
                        guns += other.guns;
                        told[j] = true;
                    }
                }
                note(std::to_string(guns) + " X " + upper(gun_type_id(f.type)) + ", " +
                         std::to_string(f.rpm) + " RPM, " +
                         kMix[static_cast<std::size_t>(slots[i].mix)] +
                         // your gunner's under your guns (own_gunner)
                         (slots[i].gain != kUnity
                              ? " " + decibels(static_cast<float>(slots[i].gain) / kUnity)
                              : std::string()),
                     ui::kText);
            }
            // Yours at the mode's level, through that cockpit in SIMULATION; a bomber's beside
            // you, as another plane's (flown past, the line below says).
            if (!gun_fly_) {
                const VoiceParams own =
                    bomber
                        ? outside_guns_heard(0.0f, mode_, true,
                                             outside_muffle(mode_, true, cockpit_of(as->plane), p),
                                             p)
                        : own_guns_heard(mode_, cockpit_of(as->plane), p);
                const bool sim = mode_ == HearMode::Simulation;
                note(std::string(sim ? "SIMULATION, " : "ARCADE, ") +
                         (bomber ? "BESIDE YOU " : "YOU ") +
                         decibels(own.gain * (gun_fly_ ? 1.0f : gun_heard(library, p).trim)) +
                         (own.muffle_hz < kOpenHz ? " " + fixed(own.muffle_hz, 0) + " HZ" : ""),
                     sim ? ui::kWarn : ui::kText);
            }
        }
        if (gun_fly_) {
            // Another plane's, where it is in its fly-by: how far off, how loud and how dull.
            const VoiceParams heard_now = gun_heard(library, p);
            const bool sim = as && mode_ == HearMode::Simulation;
            note(std::string(sim ? "SIMULATION: " : "ARCADE: ") +
                     fixed(fly_by_heard(fly_s_, p).distance_u, 0) + " U, " +
                     decibels(heard_now.gain * heard_now.trim) +
                     (heard_now.muffle_hz < kOpenHz ? ", " + fixed(heard_now.muffle_hz, 0) + " HZ"
                                                    : ", OPEN"),
                 sim ? ui::kWarn : ui::kText);
        }
        const GunSoundParams gp = gun_params_of(p);
        const std::shared_ptr<const GunTableSet>& set = library.gun_tables();
        note(upper(lead_word(set != nullptr ? set->params.lead : gp.lead)) + "-LED, DRIVE " +
                 fixed(gp.drive_cdb / 100.0, 1) + " DB TO " + fixed(gp.ceiling_cdb / 100.0, 1) +
                 " DBFS",
             ui::kDim);
    }
    if (flak) {
        // A FLAK row (#409 step 3): how far off it is, and how it's heard from there.
        const bool sim = mode_ == HearMode::Simulation;
        const float feet = flak_feet(flak->kind);
        const BombFlight still((heavy ? kHeavyPastFeet : feet) / BombFlight::kFeetPerU, 0.0f);
        const Listener l = still.listener(mode_);
        const Ear ear = ear_of(still.world().bodies, l, p);
        const float across = heavy ? feet * kUPerFoot : 0.0f;
        const VoiceParams now = heavy ? burst_heard(across, 0.0f, ear.at.z, BlastPlay{}, ear, l, p)
                                      : flak_gun_heard(0.0f, 0.0f, ear, l, p);
        note(fixed(feet, 0) + (heavy ? " FT OFF: " : " FT BELOW: ") + decibels(now.gain) +
                 (now.muffle_hz < kOpenHz ? ", " + fixed(now.muffle_hz, 0) + " HZ" : ", OPEN"),
             ui::kTitle);
        note(!sim    ? std::string("ARCADE: HEARD AT ONCE")
             : heavy ? "SIMULATION: HEARD " + fixed(across / std::max(1.0f, p.sound_speed_u_s), 1) +
                           " S LATE"
                     : std::string("SIMULATION: THROUGH YOUR CANOPY"),
             sim ? ui::kWarn : ui::kText);
        if (heavy) {
            const BombFlight low(kHeavyGunFeet / BombFlight::kFeetPerU, 0.0f);
            const Listener under = low.listener(mode_);
            const VoiceParams gun_now = flak_fire_heard(
                0.0f, 0.0f, BlastPlay{}, ear_of(low.world().bodies, under, p), under, p);
            note("ITS GUN, 300 FT BELOW: " + decibels(gun_now.gain), ui::kText);
            note("AND NOTHING FROM " +
                     fixed(p.flak_near_u / std::max(1.0f, p.height_factor) * BombFlight::kFeetPerU,
                           0) +
                     " FT",
                 ui::kText);
        } else {
            note("AS OTHER PLANES' GUNS " + decibels(p.flak_guns), ui::kText);
        }
        note(!flight_ ? std::string("NOTHING FIRING")
             : past_
                 ? "THREE FIRING AT YOU: " +
                       std::to_string(heavy ? bomb_sounds_.playing() : bomb_sounds_.flak_guns()) +
                       " HEARD"
                 : std::to_string(dropped_) + " SO FAR, ON THEIR WAY " +
                       std::to_string(bomb_sounds_.waiting()),
             flight_ ? ui::kGood : ui::kDim);
    } else if (crash) {
        // A CRASHES row (#409 step 2): whose, how far off, and how it's heard from there.
        const bool sim = mode_ == HearMode::Simulation;
        const bool air = *crash == CrashLook::Collision;
        const float feet = kCrashFeet[static_cast<std::size_t>(crash_far_)];
        note("AS " + std::to_string(as_ + 1) + "/" + std::to_string(kPlaneTypes) + ": " +
                 upper(model_name(crash_as())),
             ui::kTitle);
        const BombFlight still(feet / BombFlight::kFeetPerU, 0.0f, crash_as());
        const Listener l = still.listener(mode_);
        const Ear ear = ear_of(still.world().bodies, l, p);
        const float off = feet / BombFlight::kFeetPerU * p.height_factor;
        const VoiceParams now = air ? crash_heard(0.0f, off, ear.at.z, p.collisions, ear, l, p)
                                    : crash_heard(0.0f, 0.0f, 0.0f, p.crashes, ear, l, p);
        note(fixed(feet, 0) + (air ? " FT OFF: " : " FT BELOW: ") + decibels(now.gain) + ", " +
                 fixed(now.muffle_hz, 0) + " HZ",
             ui::kText);
        note(sim ? "SIMULATION: HEARD " + fixed(off / std::max(1.0f, p.sound_speed_u_s), 1) +
                       " S LATE"
                 : std::string("ARCADE: HEARD AT ONCE"),
             sim ? ui::kWarn : ui::kText);
        note("YOURS " + decibels(air ? p.own_collision : p.own_crash) + ", AT ONCE", ui::kText);
        note(flight_ ? std::to_string(dropped_) + " SO FAR, ON THEIR WAY " +
                           std::to_string(bomb_sounds_.waiting())
                     : std::string("NOTHING HEARD"),
             flight_ ? ui::kGood : ui::kDim);
    } else if (bomb) {
        // A BOMBS row (#409): where it falls from, and how its blast is heard straight below you.
        const BombFrom& from = bomb_from(as_);
        const bool sim = mode_ == HearMode::Simulation;
        note("FROM " + std::to_string(as_ + 1) + "/" + std::to_string(kBombFrom.size()) + ": " +
                 fixed(from.feet, 0) + " FT" + (from.guns ? ", YOUR GUNS FIRING" : ""),
             ui::kTitle);
        const BombFlight still(from.feet / BombFlight::kFeetPerU, 0.0f);
        const Listener l = still.listener(mode_);
        const Ear ear = ear_of(still.world().bodies, l, p);
        const BlastPlay play = blast_play(bomb_charge_g(*bomb), gun_params_of(p).level_spread);
        const VoiceParams now = blast_heard(0.0f, 0.0f, play, ear, l, p);
        const float away = heard_distance(0.0f, 0.0f, ear.at.z, p);
        note((sim ? "SIMULATION: " : "ARCADE: ") + decibels(now.gain) + ", " +
                 fixed(now.muffle_hz, 0) + " HZ",
             sim ? ui::kWarn : ui::kText);
        note(sim ? "HEARD " + fixed(away / std::max(1.0f, p.sound_speed_u_s), 1) + " S LATE"
                 : std::string("HEARD WITH ITS FLASH"),
             sim ? ui::kWarn : ui::kText);
        note("IT RINGS OUT IN " + fixed(blast_seconds(play), 1) + " S", ui::kText);
        note(flight_ ? "DROPPED " + std::to_string(dropped_) + ", FALLING " +
                           std::to_string(flight_->world().bombs.size()) + ", ON ITS WAY " +
                           std::to_string(bomb_sounds_.waiting())
                     : std::string("NOTHING IN THE AIR"),
             flight_ ? ui::kGood : ui::kDim);
    } else if (hit) {
        // A HITS row (build plan D): the round, what it strikes, and how it's heard.
        const HitRound& round = hit_round(*hit);
        const HitSurface struck = hit_surface();
        note(fixed(round.mass_dg / 10.0, 0) + " G AT " + std::to_string(round.speed_m_s) +
                 " M/S: " + fixed(round.blow_j() / 1000.0, 1) + " KJ" +
                 (round.filler_dg > 0 ? " + " + fixed(round.burst_j() / 1000.0, 0) + " KJ"
                                      : std::string()),
             ui::kText);
        note("STRIKING " + std::to_string(as_ + 1) + "/" + std::to_string(kHitSurfaces) + ": " +
                 (struck == HitSurface::Armour
                      ? std::string("ARMOUR, METAL ") +
                            decibels(static_cast<float>(gain_of_cdb(kArmourSkinCdb)) / kUnity)
                      : upper(surface_word(struck))),
             ui::kTitle);
        const GunType from = usual_gun(*hit);
        note(upper(gun_type_id(from)) + " AT " + std::to_string(gun_sheet_rpm(from)) + " RPM",
             ui::kText);
        const bool sim = mode_ == HearMode::Simulation;
        const VoiceParams now = hits_heard(p);
        const std::string mode = sim ? "SIMULATION" : "ARCADE";
        if (hit_fly_) {
            note(mode + ": " + fixed(fly_by_heard(fly_s_, p).distance_u, 0) + " U, " +
                     decibels(now.gain) +
                     (now.muffle_hz < kOpenHz ? ", " + fixed(now.muffle_hz, 0) + " HZ" : ", OPEN"),
                 sim ? ui::kWarn : ui::kText);
        } else {
            note(mode + ", ON YOU " + decibels(now.gain) + (sim ? ", AIRFRAME" : ""),
                 sim ? ui::kWarn : ui::kText);
        }
        const std::string hit_key =
            ui::prompting() ? std::string(1, pad_token(PadButton::LeftTrigger)) : "G";
        note(hit_fly_   ? "FLY-BY: " + fixed(fly_s_, 1) + " OF " + fixed(kFlyBySeconds, 1) +
                              " S, PITCH X" + fixed(fly_by_heard(fly_s_, p).pitch, 2)
             : hitting_ ? "HITTING YOU: " + std::to_string(landed_) + " HITS"
                        : "HOLD " + hit_key + " TO BE HIT",
             hit_fly_ || hitting_ ? ui::kGood : ui::kDim);
    } else if (gun) {
        const std::string fire_key =
            ui::prompting() ? std::string(1, pad_token(PadButton::LeftTrigger)) : "G";
        note(gun_fly_  ? "FLY-BY: " + fixed(fly_s_, 1) + " OF " + fixed(kFlyBySeconds, 1) +
                             " S, PITCH X" + fixed(fly_by_heard(fly_s_, p).pitch, 2)
             : firing_ ? "FIRING: " + std::to_string(rounds_) + " ROUNDS"
                       : "HOLD " + fire_key + " TO FIRE",
             gun_fly_ || firing_ ? ui::kGood : ui::kDim);
    } else if (wound_) {
        note(std::string(wound_scene_word(static_cast<WoundScene>(wound_scene_))) + ": " +
                 fixed(wound_->seconds(), 1) + "/" + fixed(wound_->length_s(p), 1) + " S",
             ui::kGood);
    } else if (hurt_) {
        note(board_trouble_word(trouble_) + ": " + fixed(hurt_->seconds(), 1) + "/" +
                 fixed(hurt_->length_s(), 1) + " S",
             ui::kGood);
    } else if (fly_) {
        note("FLY-BY: " + fixed(fly_s_, 1) + " OF " + fixed(kFlyBySeconds, 1) + " S", ui::kGood);
    } else if (playing_) {
        note(loop_ ? "PLAYING (ENTER STOPS IT)" : "PLAYING", ui::kGood);
    } else {
        note("NOT PLAYING", ui::kDim);
    }
    if (!users(library).empty()) {
        const std::string key =
            ui::prompting() ? std::string(1, pad_token(PadButton::LeftTrigger)) : "G";
        note("HURT (" + key + "): " + board_trouble_word((trouble_ + 1) % kBoardTroubles) + " NEXT",
             ui::kDim);
    }
    if (picked_wounds(library)) {
        const std::string key =
            ui::prompting() ? std::string(1, pad_token(PadButton::LeftTrigger)) : "G";
        note("WOUNDS (" + key + "): " +
                 wound_scene_word(static_cast<WoundScene>((wound_scene_ + 1) % kWoundScenes)) +
                 " NEXT",
             ui::kDim);
        note(mode_ == HearMode::Arcade ? "HEARD IN ARCADE" : "HEARD IN SIMULATION", ui::kDim);
    }
    note("MASTER " + std::to_string(s.master_volume) + "  EFFECTS " +
             std::to_string(s.effects_volume) + "  MUSIC " + std::to_string(s.music_volume),
         ui::kDim);
    if (e != nullptr && e->ok()) {
        note(type_line(e->parse.recipe.kind, s), ui::kDim); // the type volume it plays at too
    } else if (gun || hit) {
        note(type_line(SoundKind::Guns, s), ui::kDim);
    } else if (bomb || crash || flak) {
        note(type_line(SoundKind::Explosions, s), ui::kDim);
    }
    note(std::string("QUIET IN BACKGROUND: ") + (s.quiet_in_background ? "ON" : "OFF"), ui::kDim);
    if (!has_audio) {
        note("NO AUDIO DEVICE OPEN: NOTHING PLAYS", ui::kWarn);
    }

    // The waveform, or why there's none: 42% of the panel, less if the lines need the room.
    const float bx = px + 6.0f;
    const float by = y + 4.0f;
    const float bw = pw - 12.0f;
    const float room = bottom - by - 6.0f - static_cast<float>(info.size()) * kLine;
    const float bh =
        std::max(40.0f, std::min(std::floor((bottom - top) * 0.42f), std::floor(room)));
    ui::fill(r, {bx, by, bw, bh}, kBox);
    // A gun's: one shot, its close mix's first variant at its sheet rate, as the bank has it,
    // scaled to its peak to be seen (its table is quieter than the voice that drives it).
    std::vector<std::int16_t> shot;
    double shot_scale = 1.0;
    const std::shared_ptr<const GunTableSet>& set = library.gun_tables();
    const std::shared_ptr<const HitTables>& hits = library.hit_tables();
    const std::shared_ptr<const BlastTables>& blasts = library.blast_tables();
    if (gun && set != nullptr) {
        const int k = find_gun_table(set->keys, *gun, gun_sheet_rpm(*gun));
        const GunTables* t = k >= 0 ? &set->tables[static_cast<std::size_t>(k)] : nullptr;
        if (t != nullptr && t->length > 0 && t->variants > 0) {
            const std::int16_t* from = t->table(GunMix::Close, 0);
            shot.assign(from, from + t->length);
        }
    } else if (hit && hits != nullptr) {
        // A hit's: its first variant (armour's, the plate alone).
        if (const HitTables::Sound* one =
                hits->find(static_cast<int>(*hit), static_cast<int>(hit_surface()), 0)) {
            shot.assign(hits->at(*one), hits->at(*one) + one->length);
        }
    } else if (heavy && library.flak_tables() != nullptr) {
        // A burst's: its plain variant (at the blasts' rate).
        const FlakTables& t = *library.flak_tables();
        if (const FlakTables::Sound* one = t.burst(flak_shell_of(flak->nation), 0)) {
            shot.assign(t.at(*one), t.at(*one) + one->length);
        }
    } else if (flak && set != nullptr) {
        // A light gun's: one shot of the gun it plays as, as heard from outside.
        const GunFitSlot plays = flak_gun_fit(flak->nation, flak->kind).slot[0];
        const int k = find_gun_table(set->keys, plays.type, plays.rpm);
        const GunTables* t = k >= 0 ? &set->tables[static_cast<std::size_t>(k)] : nullptr;
        if (t != nullptr && t->length > 0 && t->variants > 0) {
            const std::int16_t* from = t->table(GunMix::Outside, 0);
            shot.assign(from, from + t->length);
        }
    } else if (crash && library.crash_tables() != nullptr) {
        // A crash's, one of them, as its voice plays it: made once, and kept while it's shown.
        const int key = static_cast<int>(*crash) * kPlaneTypes + as_;
        if (crash_shown_as_ != key) {
            crash_shown_as_ = key;
            crash_shown_.clear();
            CrashVoice voice;
            voice.start(library.crash_tables().get(), crash_plan(crash_kind(*crash), 0, 1));
            std::array<std::int32_t, 256> block{};
            while (!voice.done()) {
                voice.render(block.data(), static_cast<int>(block.size()));
                for (const std::int32_t x : block) {
                    crash_shown_.push_back(static_cast<std::int16_t>(std::clamp(x, -32768, 32767)));
                }
            }
        }
        shot = crash_shown_;
    } else if (bomb && blasts != nullptr) {
        // A blast's: its table's plain variant (at its own rate, half the mixer's).
        const BlastPlay play = blast_play(bomb_charge_g(*bomb), blasts->level_spread);
        if (const BlastTables::Sound* one = blasts->find(play.size, 0)) {
            shot.assign(blasts->at(*one), blasts->at(*one) + one->length);
        }
    }
    if (!shot.empty()) {
        int peak = 1;
        for (const std::int16_t v : shot) {
            peak = std::max(peak, std::abs(static_cast<int>(v)));
        }
        shot_scale = 32767.0 / peak;
        for (std::int16_t& v : shot) {
            v = static_cast<std::int16_t>(std::lround(v * shot_scale));
        }
    }
    const std::vector<std::int16_t>* wave = e != nullptr && e->ok() ? &e->samples
                                            : !shot.empty()         ? &shot
                                                                    : nullptr;
    if (wave != nullptr) {
        ui::fill(r, {bx, by + std::floor(bh * 0.5f), bw, 1.0f}, kMid);
        const std::vector<WaveColumn> cols = wave_columns(*wave, static_cast<int>(bw));
        const float half = std::floor(bh * 0.5f) - 1.0f;
        for (std::size_t i = 0; i < cols.size(); ++i) {
            const float hi = std::round(static_cast<float>(cols[i].high) / 32768.0f * half);
            const float lo = std::round(static_cast<float>(cols[i].low) / 32768.0f * half);
            const float mid = by + std::floor(bh * 0.5f);
            ui::fill(r,
                     {bx + static_cast<float>(i), mid - hi, 1.0f, std::max(1.0f, hi - lo + 1.0f)},
                     ui::kGood);
        }
        if (playing_ && !loop_ && !fly_ && length_s_ > 0.0f) {
            const float x = bx + std::floor(std::min(1.0f, played_s_ / length_s_) * (bw - 1.0f));
            ui::fill(r, {x, by, 1.0f, bh}, ui::kTitle);
        }
        if (wave == &shot) {
            ui::text_right(r, bx + bw - 4.0f, by + 3.0f,
                           (heavy   ? "ONE BURST, "
                            : flak  ? "ONE SHOT, "
                            : crash ? "ONE CRASH, "
                            : bomb  ? "ONE BLAST, "
                            : hit   ? "ONE HIT, "
                                    : "ONE SHOT, CLOSE, ") +
                               fixed(static_cast<double>(shot.size()) /
                                         (bomb || heavy ? kBlastRate : kSampleRate),
                                     2) +
                               " S, X" + fixed(shot_scale, 1),
                           ui::kDim);
        }
    } else if (gun || hit || bomb || crash || flak) {
        ui::text(r, bx + 4.0f, by + 4.0f, "NO SHOT TO SHOW: NO TABLES FOR IT", ui::kWarn);
    } else if (e != nullptr && !e->read) {
        float ey = by + 4.0f;
        for (const std::string& part : ui::wrap("CAN'T READ " + e->path, wide - 1)) {
            ui::text(r, bx + 4.0f, ey, part, ui::kBad);
            ey += kLine;
        }
    } else if (e != nullptr) {
        // A bad recipe: its mistakes by line, in place of the waveform; silent until fixed.
        float ey = by + 4.0f;
        ui::text(r, bx + 4.0f, ey, "MISTAKES (SILENT UNTIL FIXED):", ui::kBad);
        ey += kLine;
        std::size_t told = 0;
        for (const RecipeError& err : e->parse.errors) {
            for (const std::string& part :
                 ui::wrap("LINE " + std::to_string(err.line) + ": " + err.message, wide - 1)) {
                if (ey + kLine > by + bh - kLine) {
                    break;
                }
                ui::text(r, bx + 4.0f, ey, part, ui::kText);
                ey += kLine;
            }
            if (ey + kLine > by + bh - kLine) {
                break;
            }
            ++told;
        }
        if (told < e->parse.errors.size()) {
            ui::text(r, bx + 4.0f, by + bh - kLine,
                     "AND " + std::to_string(e->parse.errors.size() - told) + " MORE (SEE THE LOG)",
                     ui::kDim);
        }
    }
    // How it plays.
    y = by + bh + 6.0f;
    for (const auto& [text, colour] : info) {
        say(text, colour);
    }

    // The keys, as the menus show theirs (Navigation Tips).
    if (ui::tips()) {
        const std::vector<std::string> keys =
            hints(gun.has_value(), hit.has_value(), bomb.has_value(), crash.has_value(), heavy,
                  flak.has_value(), !users(library).empty(), picked_wounds(library));
        ui::centred(r, 0.0f, w, h - 22.0f, keys[0], ui::kDim);
        ui::centred(r, 0.0f, w, h - 12.0f, keys[1], ui::kDim);
    }
}

int save_ref_sheet(const char* dir, double from_s, double len_s, double mark_hz, int cylinders) {
    int count = 0;
    char** found = SDL_GlobDirectory(dir, "*.wav", SDL_GLOB_CASEINSENSITIVE, &count);
    if (found == nullptr) {
        std::fprintf(stderr, "can't read %s: %s\n", dir, SDL_GetError());
        return 1;
    }
    std::vector<std::string> files(found, found + count);
    SDL_free(found);
    std::sort(files.begin(), files.end());
    if (files.empty()) {
        std::fprintf(stderr, "no .wav files in %s\n", dir);
        return 1;
    }
    std::string folder = dir;
    if (!folder.ends_with('/') && !folder.ends_with('\\')) {
        folder += '/';
    }
    constexpr double kRate = 48000.0;
    int result = 0;
    std::string numbers;
    for (const std::string& file : files) {
        const std::string path = folder + file;
        const std::string name = file.substr(0, file.size() - 4);
        const auto refuse = [&](const std::string& why) {
            std::fprintf(stderr, "%s: %s\n", path.c_str(), why.c_str());
            numbers += name + "  NOT PICTURED: " + why + "\n";
            result = 1;
        };
        std::size_t size = 0;
        void* data = SDL_LoadFile(path.c_str(), &size);
        if (data == nullptr) {
            refuse(std::string("can't read it: ") + SDL_GetError());
            continue;
        }
        const WavRead wav = read_wav({static_cast<const std::uint8_t*>(data), size});
        SDL_free(data);
        if (!wav.ok()) {
            refuse(wav.error);
            continue;
        }
        const std::size_t total = wav.samples.size();
        const auto first = static_cast<std::size_t>(std::llround(from_s * kRate));
        if (first >= total) {
            refuse("--ref-from " + fixed(from_s, 3) + " s is past its end (" +
                   fixed(static_cast<double>(total) / kRate, 3) + " s long)");
            continue;
        }
        const std::size_t last =
            len_s > 0.0
                ? std::min(total, first + static_cast<std::size_t>(std::llround(len_s * kRate)))
                : total;
        const std::vector<std::int16_t> stretch(
            wav.samples.begin() + static_cast<std::ptrdiff_t>(first),
            wav.samples.begin() + static_cast<std::ptrdiff_t>(last));
        const std::string span = fixed(static_cast<double>(first) / kRate, 3) + "-" +
                                 fixed(static_cast<double>(last) / kRate, 3) + " s";
        const SoundNumbers n = sound_numbers(stretch);
        numbers += numbers_line(name, n,
                                "recording " + span + " of " +
                                    fixed(static_cast<double>(total) / kRate, 3) + " s") +
                   "\n";
        // The engine measures, the firing line looked for near the marked frequency (else the
        // pulse): the same code measures a render on the sound sheet.
        numbers += measures_lines(
            engine_measures(stretch, mark_hz > 0.0 ? mark_hz : n.pulse_hz, cylinders));
        std::string title = name;
        std::transform(title.begin(), title.end(), title.begin(), [](char c) {
            return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
        });
        std::string upper_span = span;
        std::transform(upper_span.begin(), upper_span.end(), upper_span.begin(),
                       [](char c) { return c == 's' ? 'S' : c; });
        title = cut(title, 50) + "  (RECORDING, " + upper_span + ")";
        const Canvas picture = sound_picture(title, stretch, n, mark_hz);
        std::vector<Colour> pixels = picture.pixels();
        SDL_Surface* s =
            SDL_CreateSurfaceFrom(picture.width(), picture.height(), SDL_PIXELFORMAT_ARGB8888,
                                  pixels.data(), picture.width() * 4);
        const std::string png_path = folder + name + ".png";
        if (s == nullptr || !SDL_SavePNG(s, png_path.c_str())) {
            SDL_Log("saving %s failed: %s", png_path.c_str(), SDL_GetError());
            result = 1;
        }
        SDL_DestroySurface(s);
    }
    const std::string numbers_path = folder + "numbers.txt";
    if (!SDL_SaveFile(numbers_path.c_str(), numbers.data(), numbers.size())) {
        SDL_Log("saving %s failed: %s", numbers_path.c_str(), SDL_GetError());
        result = 1;
    }
    SDL_Log("ref sheet: %zu recordings in %s", files.size(), folder.c_str());
    return result;
}

} // namespace wof::game
