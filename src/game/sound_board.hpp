#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/bomb_flight.hpp"
#include "core/crash_model.hpp"
#include "core/engine_revs.hpp"
#include "core/engine_sound.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_model.hpp"
#include "core/hurt_flight.hpp"
#include "core/menu.hpp"
#include "core/mixer.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "core/wound_flight.hpp"
#include "game/audio.hpp"
#include "game/blast_sounds.hpp"
#include "game/engine_sounds.hpp"
#include "game/glide_sounds.hpp"
#include "game/gun_sounds.hpp"
#include "game/hit_sounds.hpp"
#include "game/wound_sounds.hpp"

namespace wof {
struct Rules;
}

namespace wof::game {

// The sound board (#210, design/sound.md, The sound board): a developer screen of its own, not a
// menu page, over whatever shows. It lists every recipe in assets/sound/ and every tune in
// assets/music/, shows the picked one's waveform (or a bad recipe's mistakes by line), and plays
// it: Enter plays (a loop: Enter again stops it), F flies it past the listener (core/sound_space,
// fly_by_heard), M muffles what plays, Left and Right set a loop's throttle (its rpm share,
// core/sound_space.hpp engine_share), Esc goes back. An engine family's recipe
// (core/engine_sound.hpp) plays as written or as one of the planes and engine steps that use it,
// Q and E (the pad's LB and RB) going through them (#407): with that engine's rated rpm, its
// prop's beat and, on a twin, two engines beating. As a plane, C (the pad's RT) switches the
// preview between ARCADE and SIMULATION (Sound Mode, design/sound.md; it starts in ARCADE): Enter
// plays it as your engine at that mode's in-flight level (own_engine_gain: ARCADE's bed,
// own_engine, or SIMULATION's loud engine from that plane's cockpit, sim_own_engine, duller
// through it, own_engine_muffle), so C compares the two; as written it plays at full loudness. F
// flies it past in open air in ARCADE, and in SIMULATION heard through that plane's cockpit
// (core/sound_space.hpp, outside_muffle). M's muffle stacks on either. An engine plays through its
// recipe's high-cut times sound.engine_highcut (the panel says where), as in flight. As a plane
// whose family has a good engine spec (#419, build plan C), Enter and F play the engine model on
// that plane's row instead, and the panel says so (ENGINE MODEL) or why it plays the recipe; the
// waveform stays the recipe's. The model plays as heard in flight (decided 49): its rpm from its
// spec's idle to rated with the throttle, following it as the game's revs do (core/engine_revs.hpp,
// about a second to settle), at the speed that plane flies level at that throttle with that
// engine step (core/engine_listen.hpp level_speed_u_s: the game's rule, so no dive's overrun), and
// through its spec's high-cut times sound.engine_highcut (decided 50).
// G (the pad's LT) plays what goes wrong with it (#410,
// design/sound_blasts.md, Engines), a press at a time: as the plane picked (or the first that has
// it), yours rough at three stages, dying each way and gliding after, going down with it good and
// dead, and another plane's going down past you; all of it the game's own (game/engine_sounds and
// game/glide_sounds, on a little flight of the board's, core/hurt_flight), whole for a second and
// a half first, in the Sound Mode shown.
// On the row wound-ringing G plays your wounds instead (#410 step 5), a press at a time: the first,
// the second, what stays after one and after two, wounded under fire, and the last; on a little
// flight of its own (core/wound_flight), all of it the game's own again, in the Sound Mode C picks.
// Its GUNS rows (#408, design/sound_guns.md, Build plan: B as built) list every gun type,
// after the tunes: holding G (the pad's LT) fires it, alone at its sheet rate in its close mix at
// full loudness, or (Q and E) as each plane and GUNS step whose trigger fires it, and each plane's
// own gunner: that fit's guns as yours in flight, at the mode's level (C: ARCADE's close mix at
// own_guns, SIMULATION's cockpit mixes at sim_own_guns through that cockpit), on the gun voice with
// the tuning's numbers (sound.gun_*). Let go, its last shots ring out. The waveform is one shot's
// (the close mix, variant 0, at the sheet rate). Each bomber's gunners join those planes (build
// plan C): never yours, they fire as another plane's right beside you. F flies the gun, or the
// plane picked, past you firing as another plane does in flight (core/gun_listen.hpp,
// outside_guns_heard): the outside mix at other_guns of your guns' loudness, by its distance and
// Doppler, in SIMULATION through that plane's cockpit; gunners fire bursts, as they do.
// Its HITS rows (build plan D), a calibre each after the guns: Q and E pick what's struck (metal,
// fabric, an engine, armour, wood), and holding G lands that calibre's usual gun on you at its
// rate, every round, at hits_on_you of the mode's level (C). F flies a plane past you being hit so,
// as others' hits are heard (core/hit_listen.hpp, outside_hits_heard; in SIMULATION through a
// closed canopy). The waveform is one hit's, its first variant.
// Its BOMBS rows (#409 step 1, design/sound_blasts.md), each weight the roster drops after the
// hits: Enter drops one from your plane, flying level at the height Q and E pick, and holding G a
// stick, one every weapon.bomb_interval_s; the last pick is a stick from 1,000 ft with your eight
// Brownings firing over it. F has another plane's fall past you and burst close by. All of it is
// the game's own (game/blast_sounds, on a little flight of the board's, core/bomb_flight): the
// rush, the blast's loudness by its distance, and in SIMULATION (C) how late it comes. The waveform
// is one blast's, its plain variant. Its CRASHES rows (#409 step 2), the three
// looks and a collision after the bombs: Q and E pick the plane, any there is, so its weight and
// what it's made of, and Left and Right how far off. Enter is another plane's crash (a collision,
// with a Bf 109E), G yours, and F one you fly past at 500 ft; all of it the game's own, as the
// bombs' are. The waveform is one crash. Its FLAK rows (#409 step 3), each nation's heavy gun,
// light cannon and machine gun after the crashes: Left and Right how far off. A heavy gun's: Enter
// is a shell's burst level with you, G its gun's own fire 300 ft under you, and F you fly over
// three of them firing at you, by the game's own rule. A light gun's: Enter fires it for a second
// under you, G for as long as it's held, and F you fly over three of them at 500 ft. The waveform
// is one burst, or one shot of the gun it plays as. It follows the Master, Effects and Music
// volumes, the type volumes (#407: a sound plays at its recipe's type's, as in the game; the panel
// says which) and Quiet in Background (main.cpp sends them to the audio every frame they change,
// board open or not), and plays even with Mute on
// ("MUTED IN GAME" shows). `rules` are the game's (the tuning's), for a plane's flight.
//
// `audio` is null in a shot (--sound-board --shot): it only draws.
class SoundBoard {
  public:
    // Opening and closing: the mute ignored while it's open; what it plays stopped on closing.
    void open(Audio* audio);
    void close(Audio* audio);

    // --board-sound NAME [--board-as ID[:STEP]] (#407): picks the sound by name and, for an
    // engine's, plays it as that plane (its step 0 without one). False if there's no such sound,
    // or the plane and step don't use it.
    // A gun type's id (browning-303) picks its GUNS row, and ID[:STEP] (or ID:gunner) plays it as
    // that plane's fit; hit-CALIBRE (hit-cannon20) its HITS row, on a surface (metal, fabric,
    // engine, armour or wood); bomb-WEIGHTlb (bomb-500lb) its BOMBS row, from a height (1000ft,
    // 2000ft, 5000ft, 10000ft, 500ft) or with your guns firing (guns).
    // crash-LOOK (crash-steep, -middle, -shallow, -collision) its CRASHES row, a plane's (p51d).
    // flak-NATION-GUN (flak-de-heavy, -cannon, -mg; us, uk, jp) its FLAK row, that far off
    // (2000ft).
    bool preselect(const SoundLibrary& library, std::string_view name, std::string_view as);
    // --board-mode arcade|simulation (#407): the preview's Sound Mode, heard as a plane.
    void preview_mode(HearMode mode) noexcept { mode_ = mode; }
    // --board-fly S (#408), in a shot: the picked sound shown `seconds` into its fly-by.
    void preview_fly(const SoundLibrary& library, float seconds) noexcept;

    // A key: `nav` what the menus make of it (main.cpp's menu_input_of: the arrows or W/A/S/D,
    // Enter or Space, Esc), else the key itself (F, M, Q, E, C). True for Back (Esc): close the
    // board.
    bool key(std::optional<MenuInput> nav, SDL_Scancode key, Audio* audio,
             const SoundLibrary& library, const SoundParams& p, const Rules& rules);
    // Each frame: the fly-by and the play clock, the model's revs following the throttle (`revs`,
    // the tuning's), and a recipe or spec that has just changed (a loop playing starts again with
    // it, once the audio has it: Audio::has_version).
    // `trigger`: G or the pad's LT held, firing a GUNS row's gun.
    void update(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                const Rules& rules, const RevsParams& revs, bool trigger);
    void draw(SDL_Renderer* r, const SoundLibrary& library, const Settings& s, bool has_audio,
              const SoundParams& p, const Rules& rules, int view_w, int view_h) const;

  private:
    [[nodiscard]] int rows(const SoundLibrary& library) const noexcept;
    [[nodiscard]] const SoundEntry* picked(const SoundLibrary& library) const noexcept;
    // The planes and steps the picked sound's engine family plays as (empty for any other).
    [[nodiscard]] std::vector<const EngineEntry*> users(const SoundLibrary& library) const;
    // The engine it plays as: nullptr as written.
    [[nodiscard]] const EngineEntry* as_plane(const SoundLibrary& library) const;
    [[nodiscard]] VoiceParams heard(const SoundLibrary& library, const SoundParams& p,
                                    const Rules& rules) const;
    // As a plane on the model: what its revs follow at the throttle.
    [[nodiscard]] RevsInput revs_in(const SoundLibrary& library) const;
    void start(Audio* audio, const SoundLibrary& library, const SoundParams& p, const Rules& rules,
               bool fly);
    void stop(Audio* audio);
    // The board's clock in the world's ticks (kTicksPerSecond), for the revs.
    [[nodiscard]] std::uint32_t ticks() const noexcept;

    // An engine's troubles (#410): the next one (`trouble_`), on a flight of its own; each frame,
    // its ticks by the board's clock, heard as the game hears them.
    void start_trouble(Audio* audio, const SoundLibrary& library, const Rules& rules);
    void fly_trouble(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p);
    void stop_trouble(Audio* audio);

    // Your wounds (#410 step 5): whether their row is picked, the next scene on a flight of its
    // own, and each frame its ticks by the board's clock, heard as the game hears them.
    [[nodiscard]] bool picked_wounds(const SoundLibrary& library) const noexcept;
    void start_wound(Audio* audio, const Rules& rules);
    void fly_wound(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p);
    void stop_wound(Audio* audio);

    // The GUNS rows (#408): the gun type picked, if a GUNS row is.
    [[nodiscard]] std::optional<GunType> picked_gun(const SoundLibrary& library) const noexcept;
    // preselect's for a GUNS row.
    bool preselect_gun(const SoundLibrary& library, std::string_view name, std::string_view as);
    // A plane that fires a gun type: at a GUNS step, its trigger's guns; or its own gunner alone;
    // or a bomber's gunners, all of them.
    struct GunUser {
        PlaneId plane = PlaneId::P26A;
        int step = 0;
        bool gunner = false;
    };
    [[nodiscard]] static std::vector<GunUser> gun_users(GunType type);
    // The plane the picked gun plays as: none, alone.
    [[nodiscard]] std::optional<GunUser> gun_as(const SoundLibrary& library) const;
    // What G fires: the fit (alone, one gun at its sheet rate), and which of its slots fire.
    struct GunPlay {
        GunFit fit;
        std::array<bool, kMaxGunSlots> fires{};
    };
    [[nodiscard]] GunPlay gun_play(const SoundLibrary& library) const;
    [[nodiscard]] VoiceParams gun_heard(const SoundLibrary& library, const SoundParams& p) const;
    // Whether what fires is another plane's, not yours: flown past, or a bomber's gunners.
    [[nodiscard]] bool guns_outside(const SoundLibrary& library) const;
    void start_guns(Audio* audio, const SoundLibrary& library, const SoundParams& p, bool fly);
    // Holding G: started on the press, fed rounds by the board's clock as the game's ticks would
    // fire them, stopped (ringing out) once let go. Flown past (F), it fires all the way, or in a
    // gunner's bursts.
    void fire(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
              bool trigger);
    void stop_guns(Audio* audio);

    // The HITS rows (#408 build plan D): the calibre picked, if a HITS row is, and what it strikes.
    [[nodiscard]] std::optional<Calibre> picked_hit(const SoundLibrary& library) const noexcept;
    [[nodiscard]] HitSurface hit_surface() const noexcept;
    [[nodiscard]] VoiceParams hits_heard(const SoundParams& p) const;
    void start_hits(Audio* audio, const SoundLibrary& library, const SoundParams& p, bool fly);
    // Holding G, or flown past: that calibre's usual gun landing by the board's clock.
    void strike(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                bool trigger);
    void stop_hits(Audio* audio);

    // The BOMBS rows (#409 step 1): the weight picked, if one is, and whether your guns fire over
    // its stick.
    [[nodiscard]] std::optional<float> picked_bomb(const SoundLibrary& library) const noexcept;
    [[nodiscard]] bool bomb_guns(const SoundLibrary& library) const noexcept;
    // A flight of its own at the height picked, or low, one falling past you.
    void start_bombs(Audio* audio, const SoundLibrary& library, const Rules& rules, bool past);
    // Each frame: the flight's ticks by the board's clock, holding G a bomb every interval.
    void drop_bombs(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                    const Rules& rules, bool trigger);
    void stop_bombs(Audio* audio);

    // The CRASHES rows (#409 step 2): the look picked, if one is, and the plane (`as_`).
    [[nodiscard]] std::optional<CrashLook> picked_crash(const SoundLibrary& library) const noexcept;
    [[nodiscard]] PlaneId crash_as() const noexcept;
    [[nodiscard]] CrashKind crash_kind(CrashLook look) const noexcept;
    enum class CrashHow { Other, Yours, Past };
    void start_crash(Audio* audio, const SoundLibrary& library, CrashHow how);
    // The FLAK rows (#409 step 3): whose gun, and which, if one is picked.
    struct FlakPick {
        Nation nation = Nation::US;
        FlakKind kind = FlakKind::Heavy;
    };
    [[nodiscard]] std::optional<FlakPick> picked_flak(const SoundLibrary& library) const noexcept;
    // How far off, feet: a heavy shell's burst level with you, a light gun under you.
    [[nodiscard]] float flak_feet(FlakKind kind) const noexcept;
    enum class FlakHow { One, Gun, Past };
    void start_flak(Audio* audio, const SoundLibrary& library, FlakHow how);
    // Each frame: a light gun firing while `trigger`'s held or its second lasts.
    void fire_flak(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                   const Rules& rules, bool trigger);
    // The board's flight's ticks, heard as the game hears them: with `bomb_lb` over 0 dropping a
    // stick of those, and `light` the light flak gun firing while it has ticks left (flak_left_).
    void fly(float dt, Audio* audio, const SoundParams& p, const Rules& rules, float bomb_lb,
             const FlakPick* light = nullptr);

    // The picked row: the sounds, the tunes, the guns, the hits, the bombs, the crashes, the flak.
    int row_ = 0;
    std::string row_name_;   // its name, kept as the list changes
    std::uint64_t seen_ = 0; // the library's version last looked at
    // A loop playing when the library changed: started again once the audio has that library.
    bool restart_ = false;
    Voice voice_; // what plays
    bool playing_ = false;
    bool loop_ = false;
    // What plays is the engine model (#419): its revs (core/engine_revs.hpp) follow the throttle
    // by the board's own clock in the world's ticks, as the game's do, started on their aim.
    bool model_ = false;
    bool pops_ = false; // on a recipe that pops (its `afterfire` line), as a plane
    EngineRevs revs_;
    double clock_s_ = 0.0;
    RevsParams revs_params_;
    float played_s_ = 0.0f; // since it started
    float length_s_ = 0.0f; // a one-shot's, at its pitch
    bool fly_ = false;      // flying past
    float fly_s_ = 0.0f;
    bool muffle_ = false;
    int throttle_ = 100; // percent: a loop sounds as written at full throttle
    int as_ = 0;         // an engine's: 0 as written, else its users' as_ - 1; a HITS row's: what's
                         // struck (hit_surface)
    // As a plane, the preview's Sound Mode (C): it starts in ARCADE, never the game's Sound Mode
    // (owner, 2026-12-19; --board-mode may say SIMULATION), and is kept as the sound or plane
    // changes, heard only as a plane.
    HearMode mode_ = HearMode::Arcade;
    // The tuning's sound numbers what plays was last set by: a reload sets it anew (the engines'
    // high-cut, sound.engine_highcut, among them).
    SoundParams tuned_;

    // The gun voice G fires (#408): its fit, the rounds sent each slot, how long the trigger's
    // been held this burst and how long the voice has played (it's let go no sooner than
    // kGunHoldS, so a tap's first shot is heard), and a refused voice not asked for again until G
    // is let go.
    Voice guns_;
    bool firing_ = false;
    GunPlay fired_play_;
    std::array<std::int64_t, kMaxGunSlots> sent_{};
    std::int64_t rounds_ = 0;
    double held_s_ = 0.0;
    double age_s_ = 0.0;
    bool refused_ = false;
    bool gun_fly_ = false; // flown past, `fly_s_` in

    // The hit stream G lands on (build plan D): as the guns' above.
    Voice hits_;
    bool hitting_ = false;
    bool hit_fly_ = false;
    std::int64_t landed_ = 0; // hits sent
    double struck_s_ = 0.0;
    int last_variant_ = -1;
    bool hits_refused_ = false;

    // The BOMBS rows' flight, while anything of it is heard, and its sounds.
    std::optional<BombFlight> flight_;
    BlastSounds bomb_sounds_{false};
    double flown_s_ = 0.0;
    int flown_ticks_ = 0;
    int next_bomb_ = 0; // ticks until the stick's next
    int dropped_ = 0;
    bool past_ = false; // one falling past you, or a crash you fly past
    // An engine's troubles: the one last played (-1: none yet), its flight while it's heard, and
    // its sounds.
    int trouble_ = -1;
    std::optional<HurtFlight> hurt_;
    double hurt_s_ = 0.0;
    EngineSounds hurt_engines_{false};
    GlideSounds hurt_glides_{false};
    // Your wounds': the scene last played (-1: none yet), its flight while it's heard, and its
    // sounds.
    int wound_scene_ = -1;
    std::optional<WoundFlight> wound_;
    double wound_s_ = 0.0;
    EngineSounds wound_engines_{false};
    GunSounds wound_guns_{false};
    HitSounds wound_hits_{false};
    BlastSounds wound_blasts_{false};
    WoundSounds wounds_{true};
    // The CRASHES rows': how far off (kCrashFeet), whether G was down, and the picked one's samples
    // for its waveform, kept while it's shown.
    int crash_far_ = 1;
    bool crash_held_ = false;
    mutable std::vector<std::int16_t> crash_shown_;
    mutable int crash_shown_as_ = -1;
    // The FLAK rows': how far off (its place in their list), a light gun's ticks firing so far and
    // still to come, and the ticks a battery you fly over has left.
    int flak_far_ = 1;
    int flak_fired_ = 0;
    int flak_left_ = 0;
    int battery_left_ = 0;
};

// --ref-sheet DIR (design/sound.md, The sound board, its --ref-sheet item): every *.wav in `dir`
// (48 kHz mono 16-bit, as ffmpeg makes them) pictured as NAME.png beside it, as the sound sheet
// pictures a sound (core/sound_sheet.hpp), with numbers.txt in the sound sheet's layout. `from_s`
// and `len_s` (0: to its end) pick the stretch of each to picture, a steady run at full power;
// `mark_hz` (0: none) marks a frequency and its multiples, the firing frequency worked out from
// the engine's rpm. Each file's numbers.txt lines carry the engine measures (#419,
// core/sound_sheet.hpp, engine_measures): the firing line looked for near `mark_hz` (0: near the
// pulse), and the comb with `cylinders` (firing events a cycle; 0: none). Needs no SDL_Init, so no
// window and no audio device. 0 if every file was read and pictured, else 1 (each bad file's
// reason on stderr and in numbers.txt): the exit code.
[[nodiscard]] int save_ref_sheet(const char* dir, double from_s, double len_s, double mark_hz,
                                 int cylinders);

} // namespace wof::game
