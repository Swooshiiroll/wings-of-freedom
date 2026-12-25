#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/blast_model.hpp"
#include "core/crash_model.hpp"
#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/engine_spec.hpp"
#include "core/flak_model.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_spec.hpp"
#include "core/hit_model.hpp"
#include "core/hit_voice.hpp"
#include "core/mixer.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_space.hpp"

namespace wof::game {

// The audio engine (#210, design/sound.md): the recipes beside the game, read and re-read as
// they change, and SDL's audio device, whose own thread runs the mixer (core/mixer.hpp).
//
// The audio thread (src/game/CLAUDE.md): SDL calls Audio's callback from its own thread, which
// takes the main thread's commands from a lock-free ring (core/spsc_ring.hpp) and mixes. Nothing
// in it allocates, frees or locks. Recipes are rendered on the main thread into banks that never
// change once made; a new bank goes to the audio thread through the ring, and the one it replaces
// comes back on a second ring once no voice plays from it, to be freed here. So audio keeps
// playing through the main thread's stalls (a window drag on Windows).
//
// Tool modes (--shot, the sheets, the previews, --sound-sheet, --sound-board --shot) never make
// an Audio: nothing they do can sound on the owner's machine.

// ---- The recipes ----

// One recipe as the game has it.
struct SoundEntry {
    std::string name; // its file's name without .txt: "engine-default"
    std::string path; // the file read: custom/sound/ or assets/sound/
    bool custom = false;
    SDL_Time modified = 0;
    bool read = false; // the file could be read
    RecipeParse parse; // its recipe, and its mistakes by line
    // Rendered (core/synth.hpp, render): a one-shot whole, a loop's preview (its first `length`,
    // fading out at the end); none with mistakes.
    std::vector<std::int16_t> samples;

    [[nodiscard]] bool ok() const noexcept { return read && parse.ok(); }
};

// An engine family's spec as the game has it (#419, design/sound_engine_model.md, The spec
// files): custom/sound/engines/<family>.txt, or assets/sound/engines/'s if it has one (none since
// decided 58), read with the files it's `like`. A good one plays the family's planes on the engine
// model; none, or one with mistakes (logged by line), leaves them on its recipe (decided 2).
struct EngineSpecEntry {
    std::string path; // the file read; empty: the family has none
    bool custom = false;
    bool read = false; // there's a file, and it could be read
    EngineSpecParse parse;

    [[nodiscard]] bool ok() const noexcept { return read && parse.ok(); }
};

// A gun type's spec as the game has it (#408, design/sound_guns.md, The gun spec files):
// assets/sound/guns/<id>.txt (a custom/sound/guns/ file of the same name in its place), read with
// the files it's `like`. A type with none, or one with mistakes (logged by line), plays its
// calibre's generic spec (`generic`: rifle, heavy, cannon20 ...), so a gun always sounds; with
// that missing too, it's silent.
struct GunSpecEntry {
    std::string path; // the file read; empty: none at all
    bool custom = false;
    bool read = false;    // there's a file, and it could be read
    bool generic = false; // its own was missing or bad: its calibre's
    GunSpecParse parse;

    [[nodiscard]] bool ok() const noexcept { return read && parse.ok(); }
};
// Every gun type's spec from the game's folder `base` (its mistakes logged by line, `log`). For
// the library and the sound sheet.
[[nodiscard]] std::array<GunSpecEntry, kGunTypes> read_gun_specs(const std::string& base, bool log);

// Every recipe in assets/sound/ beside the game (a file of the same name in custom/sound/ taking
// its place), any engine family's spec in custom/sound/engines/ (#419), every gun type's in
// assets/sound/guns/ (#408) with its shot tables, and the tunes in assets/music/ (wof-music's,
// played from M1).
class SoundLibrary {
  public:
    // `base`: the game's folder (SDL_GetBasePath).
    explicit SoundLibrary(std::string base);

    // Reads every recipe and engine spec and lists the tunes. A recipe with mistakes is logged
    // with its line numbers and left silent; a spec with mistakes is logged so, its family on its
    // recipe.
    void load();
    // Reads only the engine specs (a shot's tachometer idles at its engine's spec idle, #419).
    void load_engines() { read_engines(false); }
    // Every kWatchNs: reads again any recipe whose file changed (or that came or went), every
    // engine spec if any of their files did (one may be another's like), and the lists. True if
    // anything changed.
    bool watch();

    [[nodiscard]] const std::vector<SoundEntry>& sounds() const noexcept { return sounds_; }
    // Each family's spec, by EngineFamily (the jet's always none: it keeps its recipe).
    [[nodiscard]] const std::array<EngineSpecEntry, kEngineFamilies>&
    engine_specs() const noexcept {
        return specs_;
    }
    // Each gun type's spec, by GunType, and the shot tables built from them (#408) for every gun
    // type and rate the planes fly with (core/gun_listen.hpp, gun_table_keys); null before load.
    [[nodiscard]] const std::array<GunSpecEntry, kGunTypes>& gun_specs() const noexcept {
        return guns_;
    }
    [[nodiscard]] const std::shared_ptr<const GunTableSet>& gun_tables() const noexcept {
        return gun_tables_;
    }
    // Every hit's samples (#408 build plan D, core/hit_model.hpp), built beside them; null before
    // load.
    [[nodiscard]] const std::shared_ptr<const HitTables>& hit_tables() const noexcept {
        return hit_tables_;
    }
    // Every bomb's blast (#409, core/blast_model.hpp), the same way.
    [[nodiscard]] const std::shared_ptr<const BlastTables>& blast_tables() const noexcept {
        return blast_tables_;
    }
    // The heavy flak's bursts and guns (#409 step 3, core/flak_model.hpp).
    [[nodiscard]] const std::shared_ptr<const FlakTables>& flak_tables() const noexcept {
        return flak_tables_;
    }
    // And every crash's layers (#409 step 2, core/crash_model.hpp).
    [[nodiscard]] const std::shared_ptr<const CrashTables>& crash_tables() const noexcept {
        return crash_tables_;
    }
    // The tables' lead and level spread (the tuning's, core/gun_listen.hpp gun_params_of; the hits,
    // the blasts and the flak have the spread too): a change builds them again, and the version
    // goes up.
    void set_gun_params(const GunSoundParams& p);
    [[nodiscard]] const std::vector<std::string>& music() const noexcept { return music_; }
    // A sound's place in sounds(), or -1.
    [[nodiscard]] int find(std::string_view name) const noexcept;
    // Goes up with every change (load and watch), so a user knows to look again.
    [[nodiscard]] std::uint64_t version() const noexcept { return version_; }
    [[nodiscard]] const std::string& base() const noexcept { return base_; }

    static constexpr Uint64 kWatchNs = 500'000'000; // as often as the tuning file

  private:
    void read(SoundEntry& e, bool again);
    void read_engines(bool again);
    void read_guns(bool again);
    void build_guns();
    void build_hits();
    void build_blasts();
    void build_crashes();
    void build_flak();
    // The engine specs' files as they stand: each one's path and time, so a change is seen.
    [[nodiscard]] std::string engines_stamp() const;
    [[nodiscard]] std::string guns_stamp() const;

    std::string base_;
    std::vector<SoundEntry> sounds_;
    std::array<EngineSpecEntry, kEngineFamilies> specs_{};
    std::string specs_stamp_;
    std::array<GunSpecEntry, kGunTypes> guns_{};
    std::string guns_stamp_;
    std::shared_ptr<const GunTableSet> gun_tables_;
    std::shared_ptr<const HitTables> hit_tables_;
    std::shared_ptr<const BlastTables> blast_tables_;
    std::shared_ptr<const CrashTables> crash_tables_;
    std::shared_ptr<const FlakTables> flak_tables_;
    GunSoundParams gun_params_;
    std::vector<std::string> music_;
    std::uint64_t version_ = 0;
    Uint64 last_check_ = 0;
};

// ---- The engine ----

// A voice the caller controls (Audio::start): change it with set, and stop it when done with it
// (a one-shot that has ended needs stopping too, to give its handle back).
struct Voice {
    std::uint16_t slot = 0;
    std::uint16_t gen = 0; // 0: no voice

    [[nodiscard]] constexpr bool valid() const noexcept { return gen != 0; }
};

class Audio {
  public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // Opens the default playback device (48 kHz stereo 16-bit; SDL converts for the device) with
    // the voice caps in `params`, and starts mixing on SDL's audio thread. False if there's no
    // device or SDL fails: the game runs silent, and it's logged once. Every call below does
    // nothing until it's open.
    bool open(const SoundParams& params);
    [[nodiscard]] bool live() const noexcept { return stream_ != nullptr; }

    // The settings (Options, Audio; the main session wires them): the volumes, 0 to 100 (played
    // loudness-shaped, core/mixer.hpp volume_gain), the mute, the game in the background (Quiet
    // in Background with the window unfocused: everything fades out), and pausing the effects.
    void set_volumes(int master, int effects, int music);
    // The type volumes (#407, design/sound.md, Type volumes), 0 to 100 as set_volumes': each
    // scales the effects of its type on top of Effects (an effect's type is its recipe's `kind`;
    // one with none follows Effects alone). They glide, and the mute holds them like the rest.
    void set_type_volumes(int engines, int guns, int explosions, int wind_cues);
    void set_muted(bool muted);
    void set_background(bool background);
    // The effects held (core/mixer.hpp, EffectsHold): under a menu they fade out at once and wait;
    // over the death screen (Ending) they fade over `fade_s`, and one that rings
    // (PlayOptions::rings) plays on.
    void hold_effects(EffectsHold hold, float fade_s = 0.0f);
    // Your hearing (#410, core/mixer.hpp set_hearing): what every sound of the world comes through
    // last, or (`board`) the sound board's own. Sent only as it changes.
    void set_hearing(const Muffle& m, bool board = false);
    // The sound board plays even with Mute on ("MUTED IN GAME" shows; design/sound.md, The sound
    // board): the mute is ignored while it's open.
    void ignore_mute(bool ignore);

    // Once a frame on the main thread: hands the audio thread the library's sounds afresh when
    // they've changed (a new bank), frees the banks it's done with, and sends what's waiting. A
    // new bank waits while kRetiring (8) banks are out, the latest and 7 old ones (their last
    // voices playing), so the latest handed over can be an older library's for a while
    // (has_version).
    void update(const SoundLibrary& library);
    // Whether the latest bank handed over was made from the library at `version`
    // (SoundLibrary::version): what starts from now on plays that library's recipes and engine
    // builds. A user of the library's specs (game/engine_sounds, the sound board) waits for it
    // before acting on a change, so nothing starts on the bank before.
    [[nodiscard]] bool has_version(std::uint64_t version) const noexcept {
        return have_published_ && published_version_ == version;
    }

    // A sound's number in the latest bank (as update last handed it over), or -1.
    [[nodiscard]] int sound(std::string_view name) const noexcept;
    // Plays a sound and forgets it (a one-shot); a loop played this way never stops, so start
    // those. Its bank and its type are set here: its type is its recipe's `kind` line, so a sound
    // plays at the same type volume wherever it plays, the sound board too (PlayOptions::owner
    // and ::kind are ignored).
    void play(int sound, const VoiceParams& params, const PlayOptions& how = {});
    // Starts a sound the caller controls, its bank and type set as play's. No voice (not valid)
    // if it isn't open, the sound isn't there, or every handle is out.
    [[nodiscard]] Voice start(int sound, const VoiceParams& params, const PlayOptions& how = {});
    // Whether the latest bank has `family`'s engine model (its spec good as update last read it).
    [[nodiscard]] bool has_engine(EngineFamily family) const noexcept;
    // Starts a plane's engines on the engine model (#419, core/mixer.hpp play_engine): the latest
    // bank's build of `family`'s spec on `row`, `engines` of them seeded by `seeds`, at the
    // Engines type volume. No voice (not valid) as start's, or if the bank hasn't the family's.
    [[nodiscard]] Voice start_engine(EngineFamily family, const EngineRow& row, int engines,
                                     const std::array<std::uint32_t, 2>& seeds,
                                     const VoiceParams& params, const PlayOptions& how = {});
    // Whether the latest bank has gun tables (#408).
    [[nodiscard]] bool has_guns() const noexcept;
    // Starts a plane's guns (#408, core/mixer.hpp play_guns): `count` slots `slots`, each on the
    // latest bank's tables for its gun type (`types`) and rate (GunSlotPlay::rpm, the nearest the
    // bank has; its `tables` ignored), seeded by `seeds`, with the voice's numbers `gun`, at the
    // Guns type volume, or the Explosions' for a flak gun's (`how.kind` Explosions). No voice (not
    // valid) as start's, or if the bank has no gun tables.
    [[nodiscard]] Voice start_guns(const std::array<GunSlotPlay, kMaxGunSlots>& slots,
                                   const std::array<GunType, kMaxGunSlots>& types, int count,
                                   const std::array<std::uint32_t, kMaxGunSlots>& seeds,
                                   const GunSoundParams& gun, const VoiceParams& params,
                                   const PlayOptions& how = {});
    // A gun voice's new rounds, each slot's (core/gun_voice.hpp: the budget).
    void fire_guns(Voice voice, const std::array<int, kMaxGunSlots>& rounds);
    // Whether the latest bank has the hits (#408 build plan D).
    [[nodiscard]] bool has_hits() const noexcept;
    // Starts a struck plane's hit stream (core/mixer.hpp play_hits) on the latest bank's hits, over
    // `under`, two-sided if `wide`, its limiter the guns' numbers `gun`, at the Guns type volume.
    // No voice (not valid) as start's, or if the bank has no hits.
    [[nodiscard]] Voice start_hits(HitBody under, bool wide, const GunSoundParams& gun,
                                   const VoiceParams& params, const PlayOptions& how = {});
    // Hits for a stream, each landing when it says (core/hit_voice.hpp, HitShot).
    void hit(Voice voice, std::span<const HitShot> shots);
    // Whether the latest bank has the bombs' blasts (#409).
    [[nodiscard]] bool has_blasts() const noexcept;
    // Starts a bomb's blast: the latest bank's of that size and variant (core/blast_model.hpp), a
    // one-shot, at the Explosions type volume. No voice (not valid) as start's, or if the bank has
    // no blasts.
    [[nodiscard]] Voice start_blast(int size, int variant, const VoiceParams& params,
                                    const PlayOptions& how = {});
    // A heavy flak shell's burst, or its gun's fire (#409 step 3), the same way.
    [[nodiscard]] Voice start_burst(int shell, int variant, const VoiceParams& params,
                                    const PlayOptions& how = {});
    [[nodiscard]] Voice start_flak_fire(int shell, int variant, const VoiceParams& params,
                                        const PlayOptions& how = {});
    // Starts a crash (#409 step 2) the same way: `plan` on the latest bank's layers.
    [[nodiscard]] Voice start_crash(const CrashPlan& plan, const VoiceParams& params,
                                    const PlayOptions& how = {});
    void set(Voice voice, const VoiceParams& params);
    // Whether the audio thread has said the voice is gone though it wasn't stopped (#408, The voice
    // limit: its notices): refused as it started (every voice louder, or no gun voice free), or
    // ended to make room for another. Its holder stops it (giving the handle back) and starts
    // again when it wants. Read each frame by update.
    [[nodiscard]] bool ended(Voice voice) const noexcept;
    // Effects voices free (#408, The voice limit, A way back), by the audio thread's last word,
    // less the starts sent since that it hadn't run yet: more than 0, and one more starts with
    // nothing ended for it. 0 until it's open and mixing.
    [[nodiscard]] int room() const noexcept;
    // Stops it (a one-shot fades out, a loop is let go) and gives its handle back; `voice` is
    // left not valid.
    void stop(Voice& voice);
    // Stops everything playing; handles still out stay the callers' to stop.
    void stop_all();

    static constexpr int kHandles = 256; // controlled voices at once

  private:
    struct Bank;
    struct Engine;

    // Commands waiting for room in the ring: past this many, the stale ones are thinned out
    // (core/mixer.hpp, thin_commands), never a start, a stop or a bank.
    static constexpr std::size_t kBacklogMax = 8192;

    static void SDLCALL feed(void* user, SDL_AudioStream* stream, int additional, int total);
    [[nodiscard]] Voice start_flak(int shell, int variant, bool fire, const VoiceParams& params,
                                   const PlayOptions& how);
    // A handle for a start, its generation moved on (none: every handle out).
    [[nodiscard]] Voice take_handle();
    void send(const MixerCommand& c);
    void flush();
    void mute();

    std::unique_ptr<Engine> engine_;
    SDL_AudioStream* stream_ = nullptr;
    std::vector<std::unique_ptr<Bank>> banks_; // every bank made and not yet back for good
    const Bank* published_ = nullptr;          // the latest handed over
    std::uint64_t published_version_ = 0;
    bool have_published_ = false;
    std::vector<MixerCommand> backlog_; // commands that didn't fit in the ring yet, in order
    // Thinned again at this many (twice what was left, so a backlog of only keepers isn't thinned
    // on every command); back to kBacklogMax once the backlog has gone.
    std::size_t thin_at_ = kBacklogMax;
    bool thinned_said_ = false;
    std::array<std::uint16_t, kHandles> gens_{};
    std::array<std::uint16_t, kHandles> ended_{}; // the generation the audio thread said is gone
    std::uint16_t starts_sent_ = 0;               // starts of any kind sent, for room (wraps)
    std::vector<std::uint16_t> free_;
    bool muted_ = false;
    bool ignore_mute_ = false;
    std::array<Muffle, 2> hearing_{}; // as last sent: the world's, the board's
};

} // namespace wof::game
