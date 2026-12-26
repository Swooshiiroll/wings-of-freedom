#include "game/audio.hpp"

#include <algorithm>
#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "core/spsc_ring.hpp"
#include "core/synth.hpp"
#include "game/asset_path.hpp"

namespace wof::game {
namespace {

using Command = MixerCommand;

constexpr int kFrameBytes = 4;     // a frame: left and right, 16 bits each
constexpr int kBlockFrames = 1024; // the callback mixes this many at a time
constexpr std::size_t kCommands = 2048;
constexpr std::size_t kReturns = 16;
constexpr std::size_t kNotices = 64;
constexpr std::size_t kRetiring = 8; // banks waiting for their last voice; also the most banks out

// A handle's next generation, never 0 (no voice).
constexpr std::uint16_t next_gen(std::uint16_t gen) noexcept {
    return gen == 0xffff ? std::uint16_t{1} : static_cast<std::uint16_t>(gen + 1);
}

// Whether a command starts a voice (Audio::room counts them, sent and run).
constexpr bool starts_voice(const Command& c) noexcept {
    return c.kind == Command::Kind::Play || c.kind == Command::Kind::Start ||
           c.kind == Command::Kind::StartEngine || c.kind == Command::Kind::StartGuns ||
           c.kind == Command::Kind::StartHits || c.kind == Command::Kind::StartBlast ||
           c.kind == Command::Kind::StartCrash || c.kind == Command::Kind::StartFlak;
}

// A voice the audio thread ended unasked (#408, design/sound_guns.md, The voice limit): its handle
// and generation, sent back to the main thread.
struct Ended {
    std::uint16_t handle = 0;
    std::uint16_t gen = 0;
};

} // namespace

// ---- The recipes ----

SoundLibrary::SoundLibrary(std::string base) : base_(std::move(base)) {}

void SoundLibrary::read(SoundEntry& e, bool again) {
    e.path = asset_file(base_, "sound", e.name + ".txt");
    e.custom = e.path.starts_with(base_ + "custom/");
    SDL_PathInfo info{};
    e.modified = SDL_GetPathInfo(e.path.c_str(), &info) ? info.modify_time : 0;
    e.samples.clear();
    std::size_t size = 0;
    void* data = SDL_LoadFile(e.path.c_str(), &size);
    e.read = data != nullptr;
    if (data == nullptr) {
        e.parse = RecipeParse{};
        SDL_Log("sound %s: can't read %s: %s", e.name.c_str(), e.path.c_str(), SDL_GetError());
        return;
    }
    e.parse = parse_recipe(std::string_view(static_cast<const char*>(data), size));
    SDL_free(data);
    if (!e.parse.ok()) {
        // Logged with its lines; silent until it's fixed (design/sound.md, Edge cases).
        SDL_Log("sound %s: %zu mistake(s), silent until fixed:", e.name.c_str(),
                e.parse.errors.size());
        for (const RecipeError& err : e.parse.errors) {
            SDL_Log("  %s:%d: %s", e.path.c_str(), err.line, err.message.c_str());
        }
        return;
    }
    e.samples = render(e.parse.recipe);
    if (again) {
        SDL_Log("sound %s: read again%s", e.name.c_str(), e.custom ? " (custom)" : "");
    }
}

namespace {

constexpr std::string_view kEngineSpecs = "sound/engines";
constexpr std::string_view kGunSpecs = "sound/guns";

std::optional<std::string> read_text(const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return std::nullopt;
    }
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

// A file's last change, 0 for none.
SDL_Time modified_at(const std::string& path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path.c_str(), &info) ? info.modify_time : 0;
}

} // namespace

std::string SoundLibrary::engines_stamp() const {
    // Each family's file, and every spec in assets/sound/engines/ if there is any (one may be only
    // another's like).
    std::vector<std::string> names = asset_names(base_, kEngineSpecs, ".txt");
    for (int f = 0; f < kEngineFamilies; ++f) {
        names.emplace_back(family_id(static_cast<EngineFamily>(f)));
    }
    std::string stamp;
    for (const std::string& name : names) {
        const std::string path = asset_file(base_, kEngineSpecs, name + ".txt");
        stamp += path + "@" + std::to_string(modified_at(path)) + "\n";
    }
    return stamp;
}

void SoundLibrary::read_engines(bool again) {
    const EngineSpecSource source = [this](std::string_view family) {
        return read_text(asset_file(base_, kEngineSpecs, std::string(family) + ".txt"));
    };
    std::string on;
    int bad = 0;
    for (std::size_t f = 0; f < specs_.size(); ++f) {
        const auto family = static_cast<EngineFamily>(f);
        EngineSpecEntry& e = specs_[f];
        e = EngineSpecEntry{};
        if (family == EngineFamily::Jet) {
            continue; // the jet keeps its recipe (no piston engine to model)
        }
        const std::string path =
            asset_file(base_, kEngineSpecs, std::string(family_id(family)) + ".txt");
        const std::optional<std::string> text = read_text(path);
        if (!text) {
            continue; // no spec, as shipped (decided 58): its recipe
        }
        e.path = path;
        e.custom = path.starts_with(base_ + "custom/");
        e.read = true;
        e.parse = parse_engine_spec(*text, source);
        if (!e.parse.ok()) {
            // Logged with its lines; the family plays its recipe until it's fixed (decided 2).
            SDL_Log("engine spec %s: %zu mistake(s), its engines play their recipe until fixed:",
                    family_id(family), e.parse.errors.size());
            for (const RecipeError& err : e.parse.errors) {
                SDL_Log("  %s:%d: %s", path.c_str(), err.line, err.message.c_str());
            }
            ++bad;
            continue;
        }
        on += std::string(on.empty() ? "" : ", ") + family_id(family) + (e.custom ? "*" : "");
    }
    SDL_Log("engine specs%s: on the engine model: %s; %d with mistakes", again ? " read again" : "",
            on.empty() ? "none" : on.c_str(), bad);
    specs_stamp_ = engines_stamp();
}

std::array<GunSpecEntry, kGunTypes> read_gun_specs(const std::string& base, bool log) {
    const GunSpecSource source = [&base](std::string_view id) {
        return read_text(asset_file(base, kGunSpecs, std::string(id) + ".txt"));
    };
    std::array<GunSpecEntry, kGunTypes> specs{};
    // A file and what came of it: false if there's none to read.
    const auto read_one = [&](GunSpecEntry& e, std::string_view id) {
        const std::string path = asset_file(base, kGunSpecs, std::string(id) + ".txt");
        const std::optional<std::string> text = read_text(path);
        if (!text) {
            return false;
        }
        e.path = path;
        e.custom = path.starts_with(base + "custom/");
        e.read = true;
        e.parse = parse_gun_spec(*text, source);
        if (!e.parse.ok() && log) {
            SDL_Log("gun spec %s: %zu mistake(s):", std::string(id).c_str(), e.parse.errors.size());
            for (const RecipeError& err : e.parse.errors) {
                SDL_Log("  %s:%d: %s", path.c_str(), err.line, err.message.c_str());
            }
        }
        return true;
    };
    for (int t = 0; t < kGunTypes; ++t) {
        const auto type = static_cast<GunType>(t);
        GunSpecEntry& e = specs[static_cast<std::size_t>(t)];
        if (read_one(e, gun_type_id(type)) && e.ok()) {
            continue;
        }
        // Its calibre's generic spec, so a gun always sounds (a test fails a type with none).
        const char* generic = calibre_word(gun_type_calibre(type));
        GunSpecEntry g;
        if (read_one(g, generic) && g.ok()) {
            g.generic = true;
            if (log) {
                SDL_Log("gun spec %s: %s; it plays %s's", gun_type_id(type),
                        e.read ? "with mistakes" : "none", generic);
            }
            e = std::move(g);
        } else if (log) {
            SDL_Log("gun spec %s: none to play (nor %s's): its guns are silent", gun_type_id(type),
                    generic);
        }
    }
    return specs;
}

std::string SoundLibrary::guns_stamp() const {
    std::string stamp;
    for (const std::string& name : asset_names(base_, kGunSpecs, ".txt")) {
        const std::string path = asset_file(base_, kGunSpecs, name + ".txt");
        stamp += path + "@" + std::to_string(modified_at(path)) + "\n";
    }
    return stamp;
}

void SoundLibrary::read_guns(bool again) {
    guns_ = read_gun_specs(base_, true);
    const auto good =
        std::count_if(guns_.begin(), guns_.end(), [](const GunSpecEntry& e) { return e.ok(); });
    SDL_Log("gun specs%s: %d of %d gun types", again ? " read again" : "", static_cast<int>(good),
            kGunTypes);
    guns_stamp_ = guns_stamp();
    build_guns();
}

void SoundLibrary::build_guns() {
    std::array<const GunSoundSpec*, kGunTypes> specs{};
    for (std::size_t t = 0; t < guns_.size(); ++t) {
        specs[t] = guns_[t].ok() ? &guns_[t].parse.spec : nullptr;
    }
    const Uint64 from = SDL_GetTicksNS();
    auto set =
        std::make_shared<GunTableSet>(build_gun_table_set(specs, gun_table_keys(), gun_params_));
    std::size_t samples = 0;
    for (const GunTables& t : set->tables) {
        samples += t.samples.size();
    }
    SDL_Log("gun tables: %zu gun types and rates, %.1f MB, built in %.0f ms", set->keys.size(),
            static_cast<double>(samples) * 2.0 / 1e6,
            static_cast<double>(SDL_GetTicksNS() - from) / 1e6);
    gun_tables_ = std::move(set);
}

void SoundLibrary::build_hits() {
    const Uint64 from = SDL_GetTicksNS();
    auto hits = std::make_shared<HitTables>(build_hit_tables(gun_params_.level_spread));
    SDL_Log("hit tables: %zu hits, %.1f MB, built in %.0f ms", hits->sounds.size(),
            static_cast<double>(hits->samples.size()) * 2.0 / 1e6,
            static_cast<double>(SDL_GetTicksNS() - from) / 1e6);
    hit_tables_ = std::move(hits);
}

void SoundLibrary::build_blasts() {
    const Uint64 from = SDL_GetTicksNS();
    auto blasts = std::make_shared<BlastTables>(build_blast_tables(gun_params_.level_spread));
    SDL_Log("blast tables: %zu blasts, %.1f MB, built in %.0f ms", blasts->sounds.size(),
            static_cast<double>(blasts->samples.size()) * 2.0 / 1e6,
            static_cast<double>(SDL_GetTicksNS() - from) / 1e6);
    blast_tables_ = std::move(blasts);
}

void SoundLibrary::build_crashes() {
    const Uint64 from = SDL_GetTicksNS();
    auto crashes = std::make_shared<CrashTables>(build_crash_tables());
    SDL_Log("crash tables: %zu layers, %.1f MB, built in %.0f ms", crashes->sounds.size(),
            static_cast<double>(crashes->samples.size()) * 2.0 / 1e6,
            static_cast<double>(SDL_GetTicksNS() - from) / 1e6);
    crash_tables_ = std::move(crashes);
}

void SoundLibrary::build_flak() {
    const Uint64 from = SDL_GetTicksNS();
    auto flak = std::make_shared<FlakTables>(build_flak_tables(gun_params_.level_spread));
    SDL_Log("flak tables: %zu bursts and guns, %.1f MB, built in %.0f ms", flak->sounds.size(),
            static_cast<double>(flak->samples.size()) * 2.0 / 1e6,
            static_cast<double>(SDL_GetTicksNS() - from) / 1e6);
    flak_tables_ = std::move(flak);
}

void SoundLibrary::set_gun_params(const GunSoundParams& p) {
    if (p.lead == gun_params_.lead && p.level_spread == gun_params_.level_spread) {
        return;
    }
    const bool spread = p.level_spread != gun_params_.level_spread;
    gun_params_.lead = p.lead;
    gun_params_.level_spread = p.level_spread;
    if (gun_tables_ != nullptr) {
        build_guns();
        if (spread) {
            build_hits();
            build_blasts();
            build_flak();
        }
        ++version_;
    }
}

void SoundLibrary::load() {
    sounds_.clear();
    for (const std::string& name : asset_names(base_, "sound", ".txt")) {
        SoundEntry e;
        e.name = name;
        read(e, false);
        sounds_.push_back(std::move(e));
    }
    read_engines(false);
    read_guns(false);
    build_hits();
    build_blasts();
    build_crashes();
    build_flak();
    music_ = asset_names(base_, "music", ".txt");
    const auto bad =
        std::count_if(sounds_.begin(), sounds_.end(), [](const SoundEntry& e) { return !e.ok(); });
    SDL_Log("sounds: %zu read, %d with mistakes; %zu tunes", sounds_.size(), static_cast<int>(bad),
            music_.size());
    last_check_ = SDL_GetTicksNS();
    ++version_;
}

bool SoundLibrary::watch() {
    const Uint64 now = SDL_GetTicksNS();
    if (now - last_check_ < kWatchNs) {
        return false;
    }
    last_check_ = now;
    bool changed = false;
    // The list: a recipe added or taken away.
    const std::vector<std::string> names = asset_names(base_, "sound", ".txt");
    const bool same_list =
        names.size() == sounds_.size() &&
        std::equal(names.begin(), names.end(), sounds_.begin(),
                   [](const std::string& n, const SoundEntry& e) { return n == e.name; });
    if (!same_list) {
        std::vector<SoundEntry> next;
        for (const std::string& name : names) {
            const auto was = std::find_if(sounds_.begin(), sounds_.end(),
                                          [&name](const SoundEntry& e) { return e.name == name; });
            if (was != sounds_.end()) {
                next.push_back(std::move(*was));
            } else {
                SoundEntry e;
                e.name = name;
                read(e, true);
                next.push_back(std::move(e));
            }
        }
        sounds_ = std::move(next);
        changed = true;
    }
    // Each recipe: its file changed, or a custom one came or went.
    for (SoundEntry& e : sounds_) {
        const std::string path = asset_file(base_, "sound", e.name + ".txt");
        SDL_PathInfo info{};
        const SDL_Time modified = SDL_GetPathInfo(path.c_str(), &info) ? info.modify_time : 0;
        if (path != e.path || modified != e.modified) {
            read(e, true);
            changed = true;
        }
    }
    // The engine specs: all read again if any changed, as one may be another's like.
    if (engines_stamp() != specs_stamp_) {
        read_engines(true);
        changed = true;
    }
    // The gun specs the same way (#408), their tables built again.
    if (guns_stamp() != guns_stamp_) {
        read_guns(true);
        changed = true;
    }
    std::vector<std::string> tunes = asset_names(base_, "music", ".txt");
    if (tunes != music_) {
        music_ = std::move(tunes);
        changed = true;
    }
    if (changed) {
        ++version_;
    }
    return changed;
}

int SoundLibrary::find(std::string_view name) const noexcept {
    for (std::size_t i = 0; i < sounds_.size(); ++i) {
        if (sounds_[i].name == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ---- The engine ----

// The sounds as the audio thread plays them: made on the main thread, never changed after.
struct Audio::Bank {
    struct Sound {
        std::string name;
        bool ok = false;
        bool loop = false;
        Recipe recipe;
        std::vector<std::int16_t> samples;
    };
    std::vector<Sound> sounds;
    // Each engine family's spec built for the engine model (#419), each plane's row set as it
    // starts; `engine_ok` where its spec is good.
    std::array<EngineBuild, kEngineFamilies> engines{};
    std::array<bool, kEngineFamilies> engine_ok{};
    // Every gun's shot tables (#408): the library's, shared with the banks after it until a spec
    // changes; a gun voice holds its bank (PlayOptions::owner) while it plays.
    std::shared_ptr<const GunTableSet> guns;
    // Every hit's samples, and every bomb's blast (#409), the same way.
    std::shared_ptr<const HitTables> hits;
    std::shared_ptr<const BlastTables> blasts;
    std::shared_ptr<const CrashTables> crashes;
    std::shared_ptr<const FlakTables> flak;
};

// The audio thread's side. Everything is set aside up front; nothing here allocates.
struct Audio::Engine {
    Engine(int voice_cap, int music_voices) : mixer(voice_cap, music_voices) {}

    void run(const Command& c) noexcept;
    void retire() noexcept;
    // After a start: the voice it got (not valid: refused), and the one ended for it, told back.
    void started(const Command& c, VoiceId id) noexcept;
    void notify(std::uint16_t handle) noexcept;
    // The room there is, for the main thread (Audio::room).
    void tell_room() noexcept;

    Mixer mixer;
    SpscRing<Command, kCommands> commands;    // main -> audio
    SpscRing<const Bank*, kReturns> returned; // audio -> main: banks done with
    SpscRing<Ended, kNotices> notices;        // audio -> main: voices ended unasked
    const Bank* bank = nullptr;
    std::array<const Bank*, kRetiring> retiring{};
    std::array<VoiceId, kHandles> voices{};
    std::array<std::uint16_t, kHandles> gens{}; // each handle's as started
    std::array<std::int16_t, 2 * kBlockFrames> block{};
    // The effects voices free after the last block mixed (the low 16 bits), and the starts run by
    // then (the high 16, wrapping): one word, so the two are always of the same moment. Relaxed:
    // nothing else hangs on it.
    std::atomic<std::uint32_t> room{0};
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
    std::uint16_t starts = 0;
};

void Audio::Engine::tell_room() noexcept {
    const auto free = static_cast<std::uint32_t>(std::max(0, mixer.free_voices(Bus::Effects)));
    room.store((std::uint32_t{starts} << 16u) | free, std::memory_order_relaxed);
}

void Audio::Engine::notify(std::uint16_t handle) noexcept {
    // A full ring loses the notice: its holder hears no more of that voice either way.
    (void)notices.push(Ended{handle, gens[handle]});
}

void Audio::Engine::started(const Command& c, VoiceId id) noexcept {
    const VoiceId dropped = mixer.take_dropped();
    if (dropped.valid()) {
        for (std::size_t h = 0; h < voices.size(); ++h) {
            if (voices[h] == dropped) {
                voices[h] = VoiceId{};
                notify(static_cast<std::uint16_t>(h));
            }
        }
    }
    if (c.kind == Command::Kind::Play) {
        return;
    }
    voices[c.handle] = id;
    gens[c.handle] = c.gen;
    if (!id.valid()) {
        notify(c.handle); // refused
    }
}

void Audio::Engine::run(const Command& c) noexcept {
    starts = static_cast<std::uint16_t>(starts + (starts_voice(c) ? 1 : 0));
    switch (c.kind) {
    case Command::Kind::Play:
    case Command::Kind::Start: {
        if (bank == nullptr || c.sound < 0 ||
            static_cast<std::size_t>(c.sound) >= bank->sounds.size() ||
            !bank->sounds[static_cast<std::size_t>(c.sound)].ok) {
            started(c, VoiceId{});
            break;
        }
        const Bank::Sound& s = bank->sounds[static_cast<std::size_t>(c.sound)];
        PlayOptions how = c.how;
        how.owner = bank;
        how.kind = s.recipe.kind; // its type volume: the recipe's (#407)
        const VoiceId id = s.loop ? mixer.play_continuous(s.recipe, c.params, how)
                                  : mixer.play(s.samples.data(), static_cast<int>(s.samples.size()),
                                               c.params, how);
        started(c, id);
        break;
    }
    case Command::Kind::StartEngine: {
        const auto family = static_cast<std::size_t>(c.sound);
        if (bank == nullptr || c.sound < 0 || family >= bank->engines.size() ||
            !bank->engine_ok[family]) {
            started(c, VoiceId{});
            break;
        }
        // The build is copied into the voice: the bank isn't held.
        PlayOptions how = c.how;
        how.owner = nullptr;
        how.kind = SoundKind::Engines;
        started(c,
                mixer.play_engine(bank->engines[family], c.row, c.engines, c.seeds, c.params, how));
        break;
    }
    case Command::Kind::StartGuns: {
        if (bank == nullptr || bank->guns == nullptr) {
            started(c, VoiceId{});
            break;
        }
        // Each slot on the bank's tables for its gun type and rate (the nearest it has).
        const GunTableSet& set = *bank->guns;
        std::array<GunSlotPlay, kMaxGunSlots> slots = c.gun_slots;
        const int count = std::clamp(c.gun_count, 0, kMaxGunSlots);
        for (int s = 0; s < count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const int at = find_gun_table(set.keys, c.gun_types[i], slots[i].rpm);
            const GunTables* t = at >= 0 ? &set.tables[static_cast<std::size_t>(at)] : nullptr;
            slots[i].tables = t != nullptr && !t->samples.empty() ? t : nullptr;
        }
        PlayOptions how = c.how;
        how.owner = bank;
        // (a flak gun's fire goes with the flak: #409)
        how.kind = c.how.kind == SoundKind::Explosions ? SoundKind::Explosions : SoundKind::Guns;
        started(c, mixer.play_guns(slots, count, c.gun_seeds, c.gun, c.params, how));
        break;
    }
    case Command::Kind::Fire:
        mixer.fire(voices[c.handle], c.values);
        break;
    case Command::Kind::StartHits: {
        PlayOptions how = c.how;
        how.owner = bank;
        how.kind = SoundKind::Guns;
        started(c, bank != nullptr
                       ? mixer.play_hits(bank->hits.get(), c.gun, c.hit_body, c.flag, c.params, how)
                       : VoiceId{});
        break;
    }
    case Command::Kind::StartBlast: {
        const BlastTables* blasts = bank != nullptr ? bank->blasts.get() : nullptr;
        const BlastTables::Sound* b =
            blasts != nullptr ? blasts->find(c.sound, c.values[0]) : nullptr;
        PlayOptions how = c.how;
        how.owner = bank;
        how.kind = SoundKind::Explosions;
        started(c, b != nullptr ? mixer.play(blasts->at(*b), b->length, c.params, how) : VoiceId{});
        break;
    }
    case Command::Kind::StartFlak: {
        const FlakTables* flak = bank != nullptr ? bank->flak.get() : nullptr;
        const FlakTables::Sound* f = flak == nullptr ? nullptr
                                     : c.flag        ? flak->fire(c.sound, c.values[0])
                                                     : flak->burst(c.sound, c.values[0]);
        PlayOptions how = c.how;
        how.owner = bank;
        how.kind = SoundKind::Explosions;
        started(c, f != nullptr ? mixer.play(flak->at(*f), f->length, c.params, how) : VoiceId{});
        break;
    }
    case Command::Kind::StartCrash: {
        PlayOptions how = c.how;
        how.owner = bank;
        how.kind = SoundKind::Explosions;
        started(c, bank != nullptr ? mixer.play_crash(bank->crashes.get(), c.crash, c.params, how)
                                   : VoiceId{});
        break;
    }
    case Command::Kind::Hits:
        for (int h = 0; h < std::min(c.hit_count, static_cast<int>(c.hits.size())); ++h) {
            mixer.hit(voices[c.handle], c.hits[static_cast<std::size_t>(h)]);
        }
        break;
    case Command::Kind::Set:
        mixer.set(voices[c.handle], c.params);
        break;
    case Command::Kind::Stop:
        mixer.stop(voices[c.handle]);
        voices[c.handle] = VoiceId{};
        break;
    case Command::Kind::StopAll:
        mixer.stop_all();
        break;
    case Command::Kind::Volumes:
        mixer.set_volume(Volume::Master, c.values[0]);
        mixer.set_volume(Volume::Effects, c.values[1]);
        mixer.set_volume(Volume::Music, c.values[2]);
        break;
    case Command::Kind::TypeVolumes:
        mixer.set_volume(Volume::Engines, c.values[0]);
        mixer.set_volume(Volume::Guns, c.values[1]);
        mixer.set_volume(Volume::Explosions, c.values[2]);
        mixer.set_volume(Volume::WindCues, c.values[3]);
        break;
    case Command::Kind::Mute:
        mixer.set_muted(c.flag);
        break;
    case Command::Kind::Background:
        mixer.set_background(c.flag);
        break;
    case Command::Kind::Pause:
        mixer.hold_effects(static_cast<EffectsHold>(c.values[0]), c.values[1]);
        break;
    case Command::Kind::Hearing:
    case Command::Kind::BoardHearing:
        mixer.set_hearing({c.params.muffle_hz, c.params.gain},
                          c.kind == Command::Kind::BoardHearing);
        break;
    case Command::Kind::Bank:
        // The old bank waits until nothing plays from it (the main thread never has more out
        // than there is room for here).
        for (const Bank*& slot : retiring) {
            if (bank != nullptr && slot == nullptr) {
                slot = bank;
                bank = nullptr;
            }
        }
        bank = static_cast<const Bank*>(c.bank);
        break;
    }
}

void Audio::Engine::retire() noexcept {
    for (const Bank*& slot : retiring) {
        if (slot != nullptr && !mixer.uses(slot) && returned.push(slot)) {
            slot = nullptr;
        }
    }
}

void SDLCALL Audio::feed(void* user, SDL_AudioStream* stream, int additional, int /*total*/) {
    auto* e = static_cast<Engine*>(user);
    Command c;
    while (e->commands.pop(c)) {
        e->run(c);
    }
    e->retire();
    int frames = (additional + kFrameBytes - 1) / kFrameBytes;
    while (frames > 0) {
        const int n = std::min(frames, kBlockFrames);
        e->mixer.play_out(e->block.data(), n); // through the final limiter (#409)
        e->tell_room();
        SDL_PutAudioStreamData(stream, e->block.data(), n * kFrameBytes);
        frames -= n;
    }
}

Audio::Audio() {
    free_.reserve(kHandles);
    for (int i = kHandles - 1; i >= 0; --i) {
        free_.push_back(static_cast<std::uint16_t>(i));
    }
}

Audio::~Audio() {
    if (stream_ != nullptr) {
        // The callback has stopped once the stream is gone: every bank can go.
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
        engine_.reset();
        banks_.clear();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

bool Audio::open(const SoundParams& params) {
    if (stream_ != nullptr) {
        return true;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("no sound: SDL's audio didn't start (%s); the game runs silent", SDL_GetError());
        return false;
    }
    engine_ = std::make_unique<Engine>(params.voice_cap, params.music_voices);
    const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, kSampleRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Audio::feed,
                                        engine_.get());
    if (stream_ == nullptr) {
        SDL_Log("no sound: no audio device (%s); the game runs silent", SDL_GetError());
        engine_.reset();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }
    if (!SDL_ResumeAudioStreamDevice(stream_)) {
        SDL_Log("sound: the device didn't start (%s)", SDL_GetError());
    }
    SDL_Log("sound: on (%d effect voices, %d for the music; voice caps change on a restart)",
            params.voice_cap, params.music_voices);
    return true;
}

void Audio::send(const Command& c) {
    if (!live()) {
        return;
    }
    starts_sent_ = static_cast<std::uint16_t>(starts_sent_ + (starts_voice(c) ? 1 : 0));
    if (backlog_.empty() && engine_->commands.push(c)) {
        return;
    }
    // The ring's full: it waits here, in order, and goes next frame (flush). Past kBacklogMax
    // waiting, the stale ones go: plays and settings a later one replaces, never a start, a stop
    // or a bank (design/sound.md, How the engine runs).
    if (backlog_.size() >= thin_at_) {
        const std::size_t was = backlog_.size();
        const auto starting = std::count_if(backlog_.begin(), backlog_.end(), starts_voice);
        thin_commands(backlog_);
        // The plays thinned out will never be run: not still to come (room).
        starts_sent_ = static_cast<std::uint16_t>(
            starts_sent_ -
            (starting - std::count_if(backlog_.begin(), backlog_.end(), starts_voice)));
        thin_at_ = std::max(kBacklogMax, 2 * backlog_.size());
        if (!thinned_said_) {
            SDL_Log("sound: the audio thread isn't keeping up; %zu stale commands dropped (plays "
                    "and old settings; never a start, a stop or a bank)",
                    was - backlog_.size());
            thinned_said_ = true;
        }
    }
    backlog_.push_back(c);
}

void Audio::flush() {
    std::size_t sent = 0;
    while (sent < backlog_.size() && engine_->commands.push(backlog_[sent])) {
        ++sent;
    }
    backlog_.erase(backlog_.begin(), backlog_.begin() + static_cast<std::ptrdiff_t>(sent));
    if (backlog_.empty()) {
        thin_at_ = kBacklogMax;
    }
}

void Audio::update(const SoundLibrary& library) {
    if (!live()) {
        return;
    }
    // Banks the audio thread is done with.
    const Bank* back = nullptr;
    while (engine_->returned.pop(back)) {
        const auto it = std::find_if(banks_.begin(), banks_.end(),
                                     [back](const auto& b) { return b.get() == back; });
        if (it != banks_.end()) {
            banks_.erase(it);
        }
    }
    // Voices the audio thread ended unasked (#408): their holders see it (ended) until they stop
    // them; a handle since given back and started again has another generation.
    Ended gone;
    while (engine_->notices.pop(gone)) {
        if (gone.handle < kHandles && gens_[gone.handle] == gone.gen) {
            ended_[gone.handle] = gone.gen;
        }
    }
    flush();
    // The library changed: a new bank, while there's room for the old ones to wait.
    if ((!have_published_ || library.version() != published_version_) &&
        banks_.size() < kRetiring) {
        auto bank = std::make_unique<Bank>();
        for (const SoundEntry& e : library.sounds()) {
            Bank::Sound s;
            s.name = e.name;
            s.ok = e.ok() && !e.samples.empty();
            s.loop = e.parse.recipe.loop;
            if (s.ok) {
                s.recipe = e.parse.recipe;
                s.samples = e.samples;
            }
            bank->sounds.push_back(std::move(s));
        }
        // The engine specs, built once a family (each plane's row is set as its voice starts).
        for (std::size_t f = 0; f < library.engine_specs().size(); ++f) {
            const EngineSpecEntry& spec = library.engine_specs()[f];
            bank->engine_ok[f] = spec.ok();
            if (spec.ok()) {
                bank->engines[f] = build_engine(spec.parse.spec, EngineRow{});
            }
        }
        bank->guns = library.gun_tables();
        bank->hits = library.hit_tables();
        bank->blasts = library.blast_tables();
        bank->crashes = library.crash_tables();
        bank->flak = library.flak_tables();
        Command c;
        c.kind = Command::Kind::Bank;
        c.bank = bank.get();
        published_ = bank.get();
        published_version_ = library.version();
        have_published_ = true;
        banks_.push_back(std::move(bank));
        send(c);
    }
}

int Audio::sound(std::string_view name) const noexcept {
    if (published_ == nullptr) {
        return -1;
    }
    for (std::size_t i = 0; i < published_->sounds.size(); ++i) {
        if (published_->sounds[i].name == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void Audio::play(int sound, const VoiceParams& params, const PlayOptions& how) {
    Command c;
    c.kind = Command::Kind::Play;
    c.sound = sound;
    c.params = params;
    c.how = how;
    send(c);
}

Voice Audio::take_handle() {
    if (!live() || free_.empty()) {
        return {};
    }
    const std::uint16_t slot = free_.back();
    free_.pop_back();
    std::uint16_t& gen = gens_[slot];
    gen = next_gen(gen);
    return {slot, gen};
}

Voice Audio::start(int sound, const VoiceParams& params, const PlayOptions& how) {
    if (!live() || sound < 0) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::Start;
    c.handle = v.slot;
    c.gen = v.gen;
    c.sound = sound;
    c.params = params;
    c.how = how;
    send(c);
    return v;
}

bool Audio::has_guns() const noexcept {
    return published_ != nullptr && published_->guns != nullptr;
}

Voice Audio::start_guns(const std::array<GunSlotPlay, kMaxGunSlots>& slots,
                        const std::array<GunType, kMaxGunSlots>& types, int count,
                        const std::array<std::uint32_t, kMaxGunSlots>& seeds,
                        const GunSoundParams& gun, const VoiceParams& params,
                        const PlayOptions& how) {
    if (!live() || !has_guns()) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::StartGuns;
    c.handle = v.slot;
    c.gen = v.gen;
    c.params = params;
    c.how = how;
    c.gun_slots = slots;
    for (GunSlotPlay& s : c.gun_slots) {
        s.tables = nullptr; // the audio thread's to find, in its bank
    }
    c.gun_types = types;
    c.gun_count = count;
    c.gun_seeds = seeds;
    c.gun = gun;
    send(c);
    return v;
}

void Audio::fire_guns(Voice voice, const std::array<int, kMaxGunSlots>& rounds) {
    if (!voice.valid() || voice.slot >= kHandles || gens_[voice.slot] != voice.gen) {
        return;
    }
    Command c;
    c.kind = Command::Kind::Fire;
    c.handle = voice.slot;
    c.values = rounds;
    send(c);
}

bool Audio::has_hits() const noexcept {
    return published_ != nullptr && published_->hits != nullptr;
}

Voice Audio::start_hits(HitBody under, bool wide, const GunSoundParams& gun,
                        const VoiceParams& params, const PlayOptions& how) {
    if (!live() || !has_hits()) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::StartHits;
    c.handle = v.slot;
    c.gen = v.gen;
    c.params = params;
    c.how = how;
    c.gun = gun;
    c.hit_body = under;
    c.flag = wide;
    send(c);
    return v;
}

void Audio::hit(Voice voice, std::span<const HitShot> shots) {
    if (!voice.valid() || voice.slot >= kHandles || gens_[voice.slot] != voice.gen) {
        return;
    }
    Command c;
    c.kind = Command::Kind::Hits;
    c.handle = voice.slot;
    while (!shots.empty()) {
        const std::size_t n = std::min(shots.size(), c.hits.size());
        std::copy_n(shots.begin(), n, c.hits.begin());
        c.hit_count = static_cast<int>(n);
        send(c);
        shots = shots.subspan(n);
    }
}

bool Audio::has_blasts() const noexcept {
    return published_ != nullptr && published_->blasts != nullptr;
}

Voice Audio::start_blast(int size, int variant, const VoiceParams& params, const PlayOptions& how) {
    if (!live() || !has_blasts()) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::StartBlast;
    c.handle = v.slot;
    c.gen = v.gen;
    c.sound = size;
    c.values[0] = variant;
    c.params = params;
    c.how = how;
    send(c);
    return v;
}

Voice Audio::start_flak(int shell, int variant, bool fire, const VoiceParams& params,
                        const PlayOptions& how) {
    if (!live() || published_ == nullptr || published_->flak == nullptr) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::StartFlak;
    c.handle = v.slot;
    c.gen = v.gen;
    c.sound = shell;
    c.values[0] = variant;
    c.flag = fire;
    c.params = params;
    c.how = how;
    send(c);
    return v;
}

Voice Audio::start_burst(int shell, int variant, const VoiceParams& params,
                         const PlayOptions& how) {
    return start_flak(shell, variant, false, params, how);
}

Voice Audio::start_flak_fire(int shell, int variant, const VoiceParams& params,
                             const PlayOptions& how) {
    return start_flak(shell, variant, true, params, how);
}

Voice Audio::start_crash(const CrashPlan& plan, const VoiceParams& params, const PlayOptions& how) {
    if (!live() || published_ == nullptr || published_->crashes == nullptr) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::StartCrash;
    c.handle = v.slot;
    c.gen = v.gen;
    c.crash = plan;
    c.params = params;
    c.how = how;
    send(c);
    return v;
}

bool Audio::ended(Voice voice) const noexcept {
    return voice.valid() && voice.slot < kHandles && gens_[voice.slot] == voice.gen &&
           ended_[voice.slot] == voice.gen;
}

int Audio::room() const noexcept {
    if (!live()) {
        return 0;
    }
    const std::uint32_t told = engine_->room.load(std::memory_order_relaxed);
    const auto run = static_cast<std::uint16_t>(told >> 16u);
    const auto to_come = static_cast<std::uint16_t>(starts_sent_ - run);
    return std::max(0, static_cast<int>(told & 0xffffu) - static_cast<int>(to_come));
}

bool Audio::has_engine(EngineFamily family) const noexcept {
    const auto f = static_cast<std::size_t>(family);
    return published_ != nullptr && f < published_->engine_ok.size() && published_->engine_ok[f];
}

Voice Audio::start_engine(EngineFamily family, const EngineRow& row, int engines,
                          const std::array<std::uint32_t, 2>& seeds, const VoiceParams& params,
                          const PlayOptions& how) {
    if (!live() || !has_engine(family)) {
        return {};
    }
    const Voice v = take_handle();
    if (!v.valid()) {
        return {};
    }
    Command c;
    c.kind = Command::Kind::StartEngine;
    c.handle = v.slot;
    c.gen = v.gen;
    c.sound = static_cast<std::int32_t>(family);
    c.params = params;
    c.how = how;
    c.row = row;
    c.engines = engines;
    c.seeds = seeds;
    send(c);
    return v;
}

void Audio::set(Voice voice, const VoiceParams& params) {
    if (!voice.valid() || voice.slot >= kHandles || gens_[voice.slot] != voice.gen) {
        return;
    }
    Command c;
    c.kind = Command::Kind::Set;
    c.handle = voice.slot;
    c.params = params;
    send(c);
}

void Audio::stop(Voice& voice) {
    if (voice.valid() && voice.slot < kHandles && gens_[voice.slot] == voice.gen) {
        Command c;
        c.kind = Command::Kind::Stop;
        c.handle = voice.slot;
        send(c);
        // A later start may reuse the handle: its command comes after this stop.
        gens_[voice.slot] = next_gen(voice.gen);
        free_.push_back(voice.slot);
    }
    voice = Voice{};
}

void Audio::stop_all() {
    Command c;
    c.kind = Command::Kind::StopAll;
    send(c);
}

void Audio::set_volumes(int master, int effects, int music) {
    Command c;
    c.kind = Command::Kind::Volumes;
    c.values = {master, effects, music, 0};
    send(c);
}

void Audio::set_type_volumes(int engines, int guns, int explosions, int wind_cues) {
    Command c;
    c.kind = Command::Kind::TypeVolumes;
    c.values = {engines, guns, explosions, wind_cues};
    send(c);
}

void Audio::mute() {
    Command c;
    c.kind = Command::Kind::Mute;
    c.flag = muted_ && !ignore_mute_;
    send(c);
}

void Audio::set_muted(bool muted) {
    muted_ = muted;
    mute();
}

void Audio::ignore_mute(bool ignore) {
    ignore_mute_ = ignore;
    mute();
}

void Audio::set_background(bool background) {
    Command c;
    c.kind = Command::Kind::Background;
    c.flag = background;
    send(c);
}

void Audio::set_hearing(const Muffle& m, bool board) {
    if (stream_ == nullptr || hearing_[board ? 1 : 0] == m) {
        return;
    }
    hearing_[board ? 1 : 0] = m;
    Command c;
    c.kind = board ? Command::Kind::BoardHearing : Command::Kind::Hearing;
    c.params.muffle_hz = m.hz;
    c.params.gain = m.gain;
    send(c);
}

void Audio::hold_effects(EffectsHold hold, float fade_s) {
    Command c;
    c.kind = Command::Kind::Pause;
    c.values[0] = static_cast<int>(hold);
    c.values[1] = static_cast<int>(std::lround(std::clamp(fade_s, 0.0f, 60.0f) * kSampleRate));
    send(c);
}

} // namespace wof::game
