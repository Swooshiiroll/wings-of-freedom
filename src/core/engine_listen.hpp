#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_sound.hpp"
#include "core/mixer.hpp"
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
//   teammate's engine is heard like any other plane's from there: at full loudness, by its place on
//   the view, and with no Doppler of its own.
// - Every other plane flying with its engine running is heard by its own engine's recipe, by its
//   own fit: panned by where it is on the view, quieter with distance and height apart, its pitch
//   moved by Doppler. Only the nearest (so the loudest) engine_voices are heard.
// - A stopped engine, a crashed or landed plane and a body that's gone are let go.
// - Sound Mode (design/sound.md, Sound Mode): ARCADE is all of the above. SIMULATION, only while
//   you hear from your cockpit, plays your engine loud and close (sim_own_engine) and every other
//   plane through your plane's own cockpit (Ear::outside: a closed canopy muffles more than an open
//   cockpit). From the camera it's open air in either.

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

// Whether a plane's engine is heard: flying (not crashed, landed or gone) with its engine running.
[[nodiscard]] bool engine_running(const Body& b) noexcept;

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
// outside your plane goes through it.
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

    // Which recipe a family plays: its own, else engine-default's (design/sound.md, Engines); -1
    // for none at all.
    [[nodiscard]] int key_of(EngineFamily f) const noexcept;
};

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
// in SIMULATION, else open air). The plane the camera rides with is heard at full loudness (no
// distance) and with no Doppler (they move together).
[[nodiscard]] VoiceParams engine_heard(const Body& b, const SoundPoint& at, const ViewXf& xf,
                                       float view_w, const EngineTune& tune, const Recipe& recipe,
                                       const SoundParams& p,
                                       const Muffle& outside = Muffle{}) noexcept;

// Whether a voice's settings have moved enough from those last sent to send them again (the gain,
// pan, pitch, rpm and muffle by the steps above; the engine's tune at any change).
[[nodiscard]] bool worth_sending(const VoiceParams& sent, const VoiceParams& now) noexcept;

// The other planes heard (not the bed, `bed`; -1 for none): of those flying with their engines
// running and in range of `at`, the `cap` loudest (so the nearest by heard distance), each already
// heard (`before`) ranked kKeepHeard louder, and one not heard yet only from kStartGain; equals by
// body index. Loudest first into `out`; `scratch` is working room, kept between calls so nothing
// allocates once it has grown.
struct HeardRank {
    int body = -1;
    float rank = 0.0f;
};
void choose_heard(std::span<const Body> bodies, int bed, const SoundPoint& at,
                  std::span<const int> before, int cap, const SoundParams& p,
                  std::vector<HeardRank>& scratch, std::vector<int>& out);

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
    int recipe = -1;                            // Start: what it plays
    std::uint32_t seed = 0;
    VoiceParams params;
};

// The engines' voices from frame to frame: one for each body heard, in a fixed set of slots.
class EngineListen {
  public:
    struct Voice {
        bool on = false;
        int body = -1;
        EngineSound engine; // as it started
        int recipe = -1;
        std::uint32_t generation = 0;
        VoiceParams sent; // the settings last sent
    };

    EngineListen();

    // This frame's changes, appended to `out`: voices stopped for bodies no longer heard (gone,
    // crashed, landed, engine stopped, out of range or out-ranked) or whose engine or recipe
    // changed (started again), started for those newly heard, and set where they've moved enough.
    // A plane heard before and after the listener moves (cockpit to camera, or one watched
    // teammate to the next) keeps its voice, set to how it's heard now; so does every voice when
    // Sound Mode changes (one set each, which the mixer glides). `bodies` are the world's, as the
    // view draws them.
    void plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
              const EngineRecipes& recipes, const SoundParams& p, std::vector<EngineAction>& out);
    // No flight (the title, the hangar): every voice stops.
    void stop_all(std::vector<EngineAction>& out);

    [[nodiscard]] std::span<const Voice> voices() const noexcept { return voices_; }

  private:
    std::array<Voice, kEngineSlots> voices_{};
    std::vector<int> before_;
    std::vector<int> heard_;
    std::vector<HeardRank> ranked_;
};

} // namespace wof
