#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/balance.hpp"
#include "core/body.hpp"
#include "core/engine_revs.hpp"
#include "core/engine_sound.hpp"
#include "core/flight.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_space.hpp"
#include "core/view_xf.hpp"

namespace wof {

struct Rules; // core/world.hpp

// The engines in flight (#407, the last part of S2.1; design/sound.md, Engines in flight): which
// planes' engines are heard and how, worked out each frame from the world as the view shows it.
// Pure: the front end (game/engine_sounds) turns the plan into Audio's voices. It reads the bodies
// and the fits, and never changes them.
//
// - The listener is the local player's view (ear_of). While the view follows your own plane and it
//   flies (not going down), you hear from its cockpit, and while its engine runs that engine is the
//   steady bed under the fight: own_engine loud, centred, no falloff and no Doppler. With the
//   engine stopped (a glide) it's still your cockpit, with silence where the bed was.
// - At any other time you hear from the camera, with no bed (owner, 2026-12-19): going down, down
//   and watching a teammate, down in singleplayer (your plane where it fell), landed at base in
//   co-op. The camera rides with the plane the view follows, at its place and speed, so a watched
//   teammate's engine is heard like any other plane's from there: with no falloff, by its place on
//   the view, and with no Doppler of its own.
// - Every other plane flying with its engine running is heard by its own engine's recipe, by its
//   own fit: panned by where it is on the view, quieter with distance and height apart, its pitch
//   moved by Doppler. Only the nearest (so the loudest) engine_voices are heard.
// - A family with a good engine spec plays the engine model instead (#419, build plan C;
//   EngineRecipes::on_model), each plane's engines on their own row and following their own revs
//   (model_inputs).
// - A hurt engine runs rough, by its health (#410; design/sound_blasts.md, Engines; engine_faults):
//   misfires from a third of it gone, a knock from two thirds, coughs near its end. Your own
//   coughs on the last of its fuel too. Each engine of a twin by itself.
// - One that stops in the air is heard dying by its cause (end_of), and then let go: every plane's,
//   once, as the news of it comes. One first seen dead is silent. Each machine works it out from
//   what every plane's state carries, so a joined game hears what its host does.
// - A plane going down with a good engine (engine_good) races and howls until it hits the ground,
//   and keeps its place among those heard. With none it's silent (core/glide_listen.hpp has the
//   wind).
// - A crashed or landed plane and a body that's gone are let go; on the model an engine still
//   running as it landed or crashed is first heard spinning down (plan).
// - Sound Mode (design/sound.md, Sound Mode): ARCADE is all of the above. SIMULATION, only while
//   you hear from your cockpit, plays your engine loud and close (sim_own_engine) and every other
//   plane through your plane's own cockpit (Ear::outside: a closed canopy muffles more than an open
//   cockpit). From the camera it's open air in either.
// - They're balanced (#455, core/balance.hpp; design/sound.md, Balance), all of it on the voices'
//   trims, which the voice limit doesn't count:
//   - every engine as loud as every other at full throttle, and a recipe's quieter as it's
//     throttled back, as the model's are;
//   - another plane right beside you no louder than your own at full throttle in ARCADE
//     (other_engines), whatever its dive; one falling past you with a good engine, up to 3 dB more;
//     in SIMULATION the same, and then through your cockpit (#463);
//   - all the others together never more than engine_crowd_db over one so close: the nearest gives
//     up the least, and one falling or dying nothing;
//   - the plane the camera rides with at your own engine's level in the Sound Mode, so changing the
//     view doesn't jump; shot down as you watch it rises to what your own fall is heard at;
//   - your own from there as it always was;
//   - and the others from there at ARCADE's level in either (outside_engine_gain).

// The most other planes' engines heard at once (SoundParams::engine_voices is kept within it), and
// the voices with the listener's own: kEngineSlots.
inline constexpr int kMaxEngineVoices = 32;
inline constexpr int kEngineSlots = kMaxEngineVoices + 1;
// A plane already heard ranks this much louder than it is when the heard planes are chosen, so two
// planes at nearly the same distance don't trade a voice back and forth (2 dB).
inline constexpr float kKeepHeard = 1.25f;
// A plane not heard yet is started only from this loud (-48 dB); one heard is kept until it's out
// of range.
inline constexpr float kStartGain = 1.0f / 256.0f;
// How much a voice's settings must move before they're sent again (worth_sending): the gain by
// this share (0.17 dB), the pan by this much, the pitch and the rpm share by this share (1.7
// cents).
inline constexpr float kGainStep = 0.02f;
inline constexpr float kPanStep = 0.01f;
inline constexpr float kPitchStep = 0.001f;

// The listener: your own plane and the plane the view follows (body indices: yours, or the teammate
// you watch while you wait to respawn or join), and the view, for the pan by screen place
// (core/view_xf.hpp; `view_w` its width in view pixels); and Sound Mode, Options > Audio's.
struct Listener {
    int you = -1;
    int eye = -1;
    ViewXf xf;
    float view_w = 0.0f;
    HearMode mode = HearMode::Arcade;
};

// A plane as sound hears it (core/sound_space.hpp): where it is (z in u of height) and its
// velocity, its airspeed along its flight path (a falling plane's course and dive, a sinking one's
// real fall). The climb is given in u of height as sound_space counts them, height_factor u across
// to one up, so a climb is heard at the plane's airspeed, not at the squeezed height it gains
// (design/planes.md, Height). A plane that isn't flying is still.
[[nodiscard]] SoundPoint body_point(const Body& b, const SoundParams& p) noexcept;

// Where the listener hears from (design/sound.md, Engines in flight):
// - Cockpit: the view follows your own plane, and it flies, not going down (in_the_fight). Its
//   engine is the bed while it runs (engine_running); stopped (out of fuel, shot out or burnt out,
//   gliding) there's no bed, but it's still your cockpit (owner, 2026-12-19). Every other plane is
//   heard from it, at its place and speed.
// - Camera: any other time the view follows a plane (your plane going down, or where it fell, or
//   landed at base; you're down and watch a teammate). No bed: every plane flying with its engine
//   running, the one the view follows too, is heard from the camera, which rides with the plane
//   the view follows (body_point: its place, and its speed through the air, falling along its
//   course and dive; still, for a wreck or a landed plane). The cockpit and the camera on your
//   plane both hear from its body_point, so a glide and a fall (each with your engine silent)
//   differ only in Ear::outside.
// - Nowhere: the view follows no plane. Nothing is heard.
// How the outside reaches you (`outside`, core/sound_space.hpp outside_muffle): through your
// plane's own cockpit (cockpit_of) in SIMULATION from the cockpit, else open air. Every sound from
// outside your plane goes through it: other planes' engines, and their guns (core/gun_listen.hpp).
enum class HearFrom : std::uint8_t { Nowhere, Cockpit, Camera };
struct Ear {
    HearFrom from = HearFrom::Nowhere;
    int bed = -1;  // Cockpit with your engine running: your plane, the bed; -1 otherwise
    SoundPoint at; // where the other planes are heard from: your cockpit, or the camera
    Muffle outside;
};
[[nodiscard]] Ear ear_of(std::span<const Body> bodies, const Listener& listener,
                         const SoundParams& p) noexcept;

// The engine a plane sounds with (core/engine_sound.hpp): its fit's (Rules::fits[b.fit], when it
// flies one of its own type), else its type's as built.
[[nodiscard]] EngineSound body_engine(const Body& b, const Rules& rules) noexcept;

// The engine recipes as the game has them: each family's (assets/sound/engine-<family>.txt), then
// engine-default's at kFallbackRecipe; nullptr where there's none to play (missing, with mistakes,
// or not a loop). Each has a generation, changed whenever its recipe does, so the voices playing
// it start again on the new one.
inline constexpr int kFallbackRecipe = kEngineFamilies;
struct EngineRecipes {
    std::array<const Recipe*, kEngineFamilies + 1> recipe{};
    std::array<std::uint32_t, kEngineFamilies + 1> generation{};
    // The families on the engine model (#419, build plan C): one whose spec file is good (a
    // custom/sound/engines/<family>.txt, read with its likes; none is shipped, decided 57 and 58)
    // plays it, its recipe only the fallback (decided 2); its spec's idle rpm (its engines' revs
    // idle there, idle_share_of); a generation as the recipes', changed whenever its spec does.
    std::array<bool, kEngineFamilies> model{};
    std::array<int, kEngineFamilies> idle_rpm{};
    std::array<std::uint32_t, kEngineFamilies> model_generation{};

    // Which recipe a family plays: its own, else engine-default's (design/sound.md, Engines); -1
    // for none at all.
    [[nodiscard]] int key_of(EngineFamily f) const noexcept;
    // Whether an engine plays the engine model: its family's spec is good, and it has a rated rpm
    // (the jet keeps its recipe).
    [[nodiscard]] bool on_model(const EngineSound& e) const noexcept;
};

// Whether engine `e` of a plane (0 the left or only one, 1 the right) is good: neither shot nor
// burnt out, with fuel, in the air. A plane going down has its power cut whatever hit it
// (Body::engine_on), so there it's told by the engine's health and the fuel.
[[nodiscard]] bool engine_good(const Body& b, int e) noexcept;
// Whether a plane's engines sound: running (engine_running), or going down with a good one.
[[nodiscard]] bool engines_sound(const Body& b) noexcept;
// How far a good engine races as its plane goes down (RevsInput::race): its rating, and up to
// howl_over past it as the plane nears its dive limit. 0 for a plane not going down.
[[nodiscard]] float race_of(const Body& b, const FlightParams& f, const SoundParams& p) noexcept;
// How many seconds of fuel a plane has at this throttle, leaking as it is (core/flight.cpp, fly).
[[nodiscard]] float fuel_left_s(const Body& b, const Rules& rules) noexcept;
// What's wrong with a good engine: its misfires from FireParams::smoke_share of its health down,
// a few at first, to engine_miss of its firings; its knock from ignite_share down; its coughs near
// the end. By its health alone, which limp mode never mends. And with `left_s` of fuel (yours; the
// rest's isn't known so well), the last sputter_s of it.
[[nodiscard]] EngineFaults engine_faults(const Body& b, int e, const DamageParams& d,
                                         const SoundParams& p, float left_s) noexcept;
// How an engine that has just stopped in the air dies: shot out or burnt out if its health has
// gone, else for want of fuel. `health` is what it had when last seen running (HP): a burning
// engine that had next to nothing left burnt out, one that had more was shot.
[[nodiscard]] EngineEnd end_of(const Body& b, int e, bool jet, float health) noexcept;
// How long that takes, ms: shot_out_s, burnt_out_s, sputter_s (or as it fades, for one whose last
// fuel was heard: `starved`), the jet's its own; and how much longer it's heard ringing out.
[[nodiscard]] std::int32_t end_ms(EngineEnd end, bool starved, const SoundParams& p) noexcept;
inline constexpr std::int32_t kEndTailMs = 900;
// News of an engine's end later than this (0.5 s of the plane's own clock since it was last seen
// running) isn't played: it's over by then, or another battle.
inline constexpr std::uint32_t kEndLateTicks = 30;
// An engine that comes back while it dies goes on dying till it has run this long (0.25 s): in a
// joined game a host's correction can bring yours back for a few ticks as its fuel runs out.
inline constexpr std::uint32_t kBackToLifeTicks = 15;
// A twin's engine gone without a death to hear (its end came in a gap) runs down over this many
// ticks (0.4 s) on the model, nothing firing: stopped at once its propeller would click.
inline constexpr std::uint32_t kGoneTicks = 24;

// A stopped engine's revs (core/engine_revs.hpp) below this share of its rated rpm have spun down:
// its voice is let go.
inline constexpr float kSpunDown = 0.01f;

// The speed a plane settles at with a throttle (0..1), u/s, by the flight model's own thrust and
// drag (core/flight.hpp: `a` and `f` as it flies, core/world.hpp aero_now): level, at the faster
// speed where the two balance, where the throttle can hold it above the stall's margin
// (stall_u_s + stall_margin_u_s, wings level); else that margin's speed, which the nose eases
// down to hold (sink_pitch_deg). Full throttle levels off at the plane's top speed
// (max_level_u_s). "Faster than level flight" (decided 47) is faster than this.
[[nodiscard]] float level_speed_u_s(const Aero& a, const FlightParams& f, float throttle) noexcept;

// A dive's afterfire (decided 47): pops keep coming while the throttle is back and the plane flies
// faster than level flight at that throttle, more of each bringing more. Start values, set by ear
// (decided 32; design/sound_engine_model.md, Generic families as built):
// - the throttle is back below kOverrunThrottle, all the way at a closed throttle;
// - the dive counts from kOverrunFrom of the plane's top speed (max_level_u_s) over its level
//   speed at that throttle, all the way at its dive limit (dive_limit_u_s).
inline constexpr float kOverrunThrottle = 0.3f;
inline constexpr float kOverrunFrom = 0.05f;
// The overrun (EngineInputs::overrun, 0..1) at `throttle` and `speed_u_s`, for a plane whose level
// speed at that throttle is `level_u_s` (level_speed_u_s): the throttle's share times the dive's,
// so 0 in level flight at any throttle and at any speed from kOverrunThrottle up.
[[nodiscard]] float overrun_of(float throttle, float speed_u_s, float level_u_s,
                               const FlightParams& f) noexcept;
// A plane's overrun as it flies now: its own rules (plane_of), its engine's power as damaged
// (aero_now), its throttle and airspeed. 0 for a plane not flying.
[[nodiscard]] float body_overrun(const Body& b, const Rules& rules) noexcept;

// An airspeed (u/s) as the engine model takes it (EngineInputs::airspeed): m/s at the game's scale.
[[nodiscard]] std::int32_t airspeed_m_s(float speed_u_s, const PlaneScale& s) noexcept;

// A plane's engines as the engine model takes them (build plan C; core/engine_model.hpp,
// EngineInputs), the left or only one first: each one's rpm its revs (`revs`, followed from `in`)
// times its row's rated rpm (a twin's right engine twin_detune higher, decided 19; 0 once a
// stopped one has spun down, kSpunDown), its load the throttle while it runs (engine_load), firing
// while it runs (a dead engine fires nothing, note 7), the plane's airspeed (m/s, its prop tips';
// 0 once it has stopped flying), a running engine's overrun (body_overrun: a dive's afterfire,
// decided 47) and the tuning's high-cut scale (sound.engine_highcut, decided 50).
[[nodiscard]] std::array<EngineInputs, 2> model_inputs(const Body& b, const EngineSound& e,
                                                       const EngineRevs& revs, const RevsInput& in,
                                                       const Rules& rules,
                                                       const SoundParams& p) noexcept;

// The rpm share a recipe plays at for a throttle (engine_share, with its `idle` line).
[[nodiscard]] float recipe_rpm_share(float throttle, const Recipe& recipe) noexcept;

// How the listener's own engine is heard: centred, from the cockpit (no falloff, no Doppler), at
// its throttle's rpm share, as its engine plays the recipe (`tune`); own_engine loud in ARCADE,
// sim_own_engine in SIMULATION (own_engine_gain), and in SIMULATION through its own plane's
// cockpit's lighter muffle (own_engine_muffle: a closed canopy's or an open cockpit's).
[[nodiscard]] VoiceParams own_engine_heard(const Body& b, const EngineTune& tune,
                                           const Recipe& recipe, const SoundParams& p,
                                           HearMode mode = HearMode::Arcade) noexcept;
// How another plane's engine is heard from `at` (Ear::at: your cockpit, or the camera): panned by
// where it is on the view, quieter by its distance and height apart, its pitch moved by Doppler,
// at its throttle's rpm share, and through `outside` (Ear::outside: your cockpit's muffle and loss
// in SIMULATION, else open air). The plane the camera rides with is heard at a full gain (no
// distance) and with no Doppler (they move together).
[[nodiscard]] VoiceParams engine_heard(const Body& b, const SoundPoint& at, const ViewXf& xf,
                                       float view_w, const EngineTune& tune, const Recipe& recipe,
                                       const SoundParams& p,
                                       const Muffle& outside = Muffle{}) noexcept;

// Whether a voice's settings have moved enough from those last sent to send them again (the gain,
// pan, pitch, rpm and muffle by the steps above; the engine's tune at any change; an engine-model
// voice's inputs: each engine's rpm by kPitchStep, its load and overrun by kLoadStep (an overrun
// coming or ending at any change, so a dive's pops stop when it does), its airspeed by 2 m/s, its
// firing and high-cut scale at any change, its faults and its level as its load, and its end at
// any).
inline constexpr std::int32_t kLoadStep = 655; // Q16: 1%
[[nodiscard]] bool worth_sending(const VoiceParams& sent, const VoiceParams& now) noexcept;
// The same of an engine recipe's pops (VoiceParams::pops), apart from all the rest: sent alone,
// with everything else as it was last sent, so the recipe is set just when it always was.
[[nodiscard]] bool pops_worth_sending(const PopsHeard& sent, const PopsHeard& now) noexcept;

// The other planes heard (not the bed, `bed`; -1 for none): of those flying with their engines
// running and in range of `at`, the `cap` loudest (so the nearest by heard distance), each already
// heard (`before`) ranked kKeepHeard louder, and one not heard yet only from kStartGain; equals by
// body index. Loudest first into `out`; `scratch` is working room, kept between calls so nothing
// allocates once it has grown.
struct HeardRank {
    int body = -1;
    float rank = 0.0f;
};
// The `cap` loudest of `ranked` (sorted as it goes), loudest first, equals by body index, into
// `out` (choose_heard's last step, and core/gun_listen.hpp's).
void take_loudest(std::vector<HeardRank>& ranked, int cap, std::vector<int>& out);
void choose_heard(std::span<const Body> bodies, int bed, const SoundPoint& at,
                  std::span<const int> before, int cap, const SoundParams& p,
                  std::vector<HeardRank>& scratch, std::vector<int>& out);

// The clocks the engines' revs follow, in ticks: each plane's the one it moves by
// (design/sound_guns.md, Multiplayer, decided 43; as core/gun_listen.hpp's GunClocks). In a game on
// this PC, and a host's, the world's tick for all. In a player's game, joined to a host's, your own
// plane flies on its own ticks (ClientSync::sequence), so late snapshots never hold its revs still;
// the others are at the tick shown (ClientSync::shown).
struct RevsClocks {
    std::uint32_t own = 0;
    std::uint32_t shown = 0;

    [[nodiscard]] static constexpr RevsClocks world(std::uint32_t tick) noexcept {
        return {tick, tick};
    }
    [[nodiscard]] static constexpr RevsClocks client(std::uint32_t sequence,
                                                     std::uint32_t shown) noexcept {
        return {sequence, shown};
    }
};

// The way back for a voice the mixer dropped or refused (#408; design/sound_guns.md, The voice
// limit, 3): it starts again as soon as there's room, but one that came back and was gone again
// waits this long after (1 s), so a full mixer never has one started and dropped over and over.
inline constexpr std::uint32_t kBackAgainTicks = 60;

// One change to the engines' voices, for the front end to carry out (game/engine_sounds).
struct EngineAction {
    enum class Kind : std::uint8_t {
        Start, // a voice in `slot` for `body`: the recipe `recipe` (EngineRecipes, a family or
               // kFallbackRecipe), its noise seeded by `seed`, heard as `params`
        Set,   // `slot`'s voice: `params`
        Stop,  // `slot`'s voice, let go
    };
    Kind kind = Kind::Start;
    int slot = 0;
    int body = -1;
    EngineFamily family = EngineFamily::Merlin; // Start: the engine's own family
    int recipe = -1;                            // Start: what it plays (-1 on the model)
    std::uint32_t seed = 0;
    VoiceParams params;
    // Start on the engine model (EngineRecipes::on_model; `family`'s spec): its row (engine_row),
    // its engines, and each one's seed (engine_seed: its family, which engine, the plane's seed).
    bool model = false;
    EngineRow row;
    int engines = 1;
    std::array<std::uint32_t, 2> seeds{};
    // Start: your own engine from your cockpit (the bed), kept (#408, design/sound_guns.md, The
    // voice limit: PlayOptions::keep, your own engine never cut).
    bool keep = false;
};

// The engines' voices from frame to frame: one for each body heard, in a fixed set of slots.
class EngineListen {
  public:
    struct Voice {
        bool on = false;
        int body = -1;
        EngineSound engine; // as it started
        int recipe = -1;    // -1 on the model
        std::uint32_t generation = 0;
        VoiceParams sent;   // the settings last sent
        bool model = false; // on the engine model (EngineRecipes::on_model)
        EngineRevs revs;    // its plane's revs, followed while it's heard (cosmetic, decided 26)
        // Each engine as last seen: good, or how it's dying, since when and from what revs and
        // throttle (None: dead and silent).
        struct Life {
            bool good = false;
            EngineEnd end = EngineEnd::None;
            std::int32_t ms = 0;
            std::uint32_t at = 0;
            float revs = 0.0f;
            float throttle = 0.0f;
            float health = 0.0f;
            bool starved = false; // yours, its last fuel heard
            bool back = false;    // running again as it dies, since `back_at`
            std::uint32_t back_at = 0;
            bool fading = false; // on the model, gone without a death to hear: running down
        };
        std::array<Life, 2> life{};
        std::uint32_t seen = 0; // when, by its plane's clock
        bool racing = false;    // its plane was going down with a good engine
        bool twin_fall = false; // both a twin's engines have raced in this fall
        bool struck = false;    // it was down before its engine was done dying: it stops there
        bool keep = false;      // started kept: your own engine (EngineAction::keep)
        bool cut = false;       // its voice is gone (dropped): silent, waiting for room
        bool back = false;      // it has come back from that, last at `back_at` (your own clock)
        std::uint32_t back_at = 0;
        // How far the ceilings turn it down, dB (another plane's), or how far under its fall's
        // level it is (the plane the camera rides with), gliding; when that was, by your own clock;
        // and which of the two.
        float turned_db = 0.0f;
        std::uint32_t turned_at = 0;
        bool watched = false;
        bool dies = false; // it was dying in the air as last heard
    };

    EngineListen();

    // This frame's changes, appended to `out`: voices stopped for bodies no longer heard (gone,
    // crashed, landed, engine stopped, out of range or out-ranked) or whose engine, recipe or spec
    // changed (started again), started for those newly heard, and set where they've moved enough.
    // A plane heard before and after the listener moves (cockpit to camera, or one watched
    // teammate to the next) keeps its voice, set to how it's heard now; so does every voice when
    // Sound Mode changes (one set each, which the mixer glides). `bodies` are the world's, as the
    // view draws them.
    // On the engine model (build plan C), each plane heard follows its own revs (EngineRevs, on its
    // clock of `clocks` with the tuning's `revs`, each engine idling at its spec's idle) and plays
    // them (model_inputs). An engine that stops while it's heard in the air (out of fuel, shot out,
    // burnt out) dies as its cause has it (#410, end_of) and is then let go, a twin's other playing
    // on; one still running as its plane lands or crashes stops firing and spins down until its
    // revs have (kSpunDown), but for one racing to the ground, which stops there.
    // With `room` in the mixer (its free effects voices, game/audio's Audio::room), the nearest of
    // the planes heard whose voice was dropped starts again (dropped), one a tick of your own
    // clock.
    void plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
              const EngineRecipes& recipes, const SoundParams& p, std::vector<EngineAction>& out,
              const RevsClocks& clocks = {}, const RevsParams& revs = {}, int room = 0);
    // No flight (the title, the hangar): every voice stops.
    void stop_all(std::vector<EngineAction>& out);
    // A Start the front end couldn't carry out (no voice came of it: game/audio's start_engine
    // before its bank has the family's build, or every handle out): `slot` is let go with no Stop,
    // so the next plan starts it again if its plane is still heard.
    void forget(int slot) noexcept;
    // `slot`'s voice is gone, by the audio thread's notice (#408, design/sound_guns.md, The voice
    // limit; game/audio's Audio::ended): ended to make room for another, or refused as it started
    // (the effects bus full of louder voices, or every engine-model voice in use with none fading
    // out). Nothing more is sent for it, no Stop either. Your own engine, never cut, is started
    // again by the next plan. Another plane's stays silent while it's still heard, until there's
    // room for it (plan: the nearest first, one a tick, none again within kBackAgainTicks of coming
    // back): with the bus still full it'd only be refused or dropped again, frame after frame. One
    // heard afresh (it had gone out of range or been out-ranked, or its engine had stopped), or
    // whose engine, recipe or spec changes, starts like any other.
    void dropped(int slot) noexcept;
    // Whether an engine waits for room, as the last plan left it: the guns' way back comes after
    // the engines' (design/sound_guns.md, The voice limit).
    [[nodiscard]] bool waiting() const noexcept;

    [[nodiscard]] std::span<const Voice> voices() const noexcept { return voices_; }
    // How many other planes' engines have a voice now: yours isn't one of engine_voices.
    [[nodiscard]] int others() const noexcept;

  private:
    // What `v`'s engines have come to since they were last seen, `tick` its plane's clock.
    void watch(Voice& v, const Body& b, bool yours, std::uint32_t tick,
               const SoundParams& p) noexcept;
    // How loud each of `heard_` is beside the others, and what their ceiling leaves of it
    // (`crowd_`).
    void crowd(std::span<const Body> bodies, const Ear& ear, const Listener& listener,
               const SoundParams& p);
    std::array<Voice, kEngineSlots> voices_{};
    std::vector<CrowdOne> crowd_; // as heard_
    // Where you heard them from last: the plane the view follows, and your cockpit or the camera.
    int eye_ = -1;
    HearFrom from_ = HearFrom::Nowhere;
    std::vector<int> before_;
    std::vector<int> heard_;
    std::vector<HeardRank> ranked_;
    bool came_back_ = false; // one came back, last at `back_at_` (one a tick)
    std::uint32_t back_at_ = 0;
};
static_assert(kEngineSlots <= kEngineModelVoices,
              "the mixer has an engine-model voice for every engine slot");

} // namespace wof
