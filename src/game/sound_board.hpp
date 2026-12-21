#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/engine_revs.hpp"
#include "core/engine_sound.hpp"
#include "core/menu.hpp"
#include "core/mixer.hpp"
#include "core/settings.hpp"
#include "core/sound_space.hpp"
#include "game/audio.hpp"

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
// It follows the Master, Effects and Music volumes, the type volumes (#407: a sound plays at its
// recipe's type's, as in the game; the panel says which) and Quiet in Background (main.cpp sends
// them to the audio every frame they change, board open or not), and plays even with Mute on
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
    bool preselect(const SoundLibrary& library, std::string_view name, std::string_view as);
    // --board-mode arcade|simulation (#407): the preview's Sound Mode, heard as a plane.
    void preview_mode(HearMode mode) noexcept { mode_ = mode; }

    // A key: `nav` what the menus make of it (main.cpp's menu_input_of: the arrows or W/A/S/D,
    // Enter or Space, Esc), else the key itself (F, M, Q, E, C). True for Back (Esc): close the
    // board.
    bool key(std::optional<MenuInput> nav, SDL_Scancode key, Audio* audio,
             const SoundLibrary& library, const SoundParams& p, const Rules& rules);
    // Each frame: the fly-by and the play clock, the model's revs following the throttle (`revs`,
    // the tuning's), and a recipe or spec that has just changed (a loop playing starts again with
    // it, once the audio has it: Audio::has_version).
    void update(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                const Rules& rules, const RevsParams& revs);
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

    int row_ = 0;            // the picked row: the sounds, then the tunes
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
    EngineRevs revs_;
    double clock_s_ = 0.0;
    RevsParams revs_params_;
    float played_s_ = 0.0f; // since it started
    float length_s_ = 0.0f; // a one-shot's, at its pitch
    bool fly_ = false;      // flying past
    float fly_s_ = 0.0f;
    bool muffle_ = false;
    int throttle_ = 100; // percent: a loop sounds as written at full throttle
    int as_ = 0;         // an engine's: 0 as written, else its users' as_ - 1
    // As a plane, the preview's Sound Mode (C): it starts in ARCADE, never the game's Sound Mode
    // (owner, 2026-12-19; --board-mode may say SIMULATION), and is kept as the sound or plane
    // changes, heard only as a plane.
    HearMode mode_ = HearMode::Arcade;
    // The tuning's sound numbers what plays was last set by: a reload sets it anew (the engines'
    // high-cut, sound.engine_highcut, among them).
    SoundParams tuned_;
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
