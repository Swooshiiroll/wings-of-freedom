#include "game/inline_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/mixer.hpp"
#include "core/sound_sheet.hpp"
#include "game/sheet_fight.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"
#include "game/sheet_scene.hpp"

namespace wof::game {
namespace {

struct Inline {
    EngineFamily family;
    PlaneId plane;
    const char* word;
};
constexpr std::array<Inline, 7> kInline{{
    {EngineFamily::Allison, PlaneId::P40E, "P-40E, ALLISON"},
    {EngineFamily::AllisonTurbo, PlaneId::P38F, "P-38F, TWO TURBO ALLISONS"},
    {EngineFamily::Jumo, PlaneId::Ju87D, "JU 87D, JUMO 211"},
    {EngineFamily::Jumo213, PlaneId::Fw190D9, "FW 190D-9, JUMO 213"},
    {EngineFamily::Kestrel, PlaneId::Fury1, "FURY I, KESTREL"},
    {EngineFamily::BmwVI, PlaneId::He51B, "HE 51B, BMW VI"},
    {EngineFamily::Sabre, PlaneId::Tempest5, "TEMPEST V, SABRE"},
}};

// The limits: each as loud as the Merlin (the balance's 0.5 dB, and what a measurement wanders
// by), nothing past full scale, no click, nothing cut flat inside.
constexpr double kWithin = 0.9;
constexpr double kMostDb = -0.1;
constexpr double kMaxStep = 0.95;

// The throttle a script has it at.
float throttle_at(float s) {
    constexpr float kOpens = 2.5f;
    constexpr float kChops = 7.0f;
    constexpr float kHalf = 10.5f;
    if (s < kOpens) {
        return 0.0f;
    }
    if (s < kChops) {
        return std::min(1.0f, s - kOpens);
    }
    return s < kHalf ? 0.0f : std::min(0.5f, s - kHalf);
}
constexpr double kScriptS = 14.0;

// The busiest fight of them: your P-38F and the eight others heard (sound.engine_voices), three of
// them twins, at full throttle round you: a share of a core over three seconds, the fastest of
// three timings. On the model, or all on their recipes.
double busy_percent(SceneTables& t, const SoundParams& p, bool model) {
    constexpr std::array<PlaneId, 9> kPlanes{PlaneId::P38F,  PlaneId::P38F,     PlaneId::P40E,
                                             PlaneId::Ju87D, PlaneId::Fw190D9,  PlaneId::Fury1,
                                             PlaneId::He51B, PlaneId::Tempest5, PlaneId::Heyford};
    const EngineRecipes& recipes = t.engines.recipes;
    double best = 1e30;
    for (int run = 0; run < 3; ++run) {
        Mixer mixer(48, 8);
        for (std::size_t k = 0; k < kPlanes.size(); ++k) {
            const EngineSound e = engine_sound(kPlanes[k], Outfit{});
            const auto f = static_cast<std::size_t>(e.family);
            const auto seed = static_cast<std::uint32_t>(k + 1);
            VoiceParams v;
            v.gain = 0.4f;
            v.muffle_hz = 2'000.0f;
            if (model && t.engines.specs[f]) {
                const EngineRow row = engine_row(e);
                v.model = {EngineInputs{e.rpm * kUnity, kUnity, 0, 150},
                           EngineInputs{e.rpm * kUnity, kUnity, 0, 150, e.engines > 1}};
                (void)mixer.play_engine(build_engine(*t.engines.specs[f], row), row, e.engines,
                                        {seed, seed + 100}, v);
            } else if (recipes.recipe[f] != nullptr) {
                v.engine = engine_tune(e, *recipes.recipe[f], p.twin_detune);
                (void)mixer.play_continuous(*recipes.recipe[f], v);
            }
        }
        constexpr int kTicks = 3 * kSecond;
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int k = 0; k < kTicks; ++k) {
            mixer.play_out(stereo.data(), kTick);
        }
        best = std::min(best, static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                  static_cast<double>(SDL_GetPerformanceFrequency()) / 3.0);
    }
    return 100.0 * best;
}

} // namespace

int save_inline_engines(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    SceneTables t{make_kit(base, p), {}, build_hit_tables(gun_params_of(p).level_spread), {}};
    load_engines(base, t.engines);
    numbers += "\nthe inline engines (#419, build plan E), as the game hears them; loudness: LUFS, "
               "K-weighted, both sides\n";
    double step = 0.0;
    int most = 0;
    std::int64_t cut = 0;
    const auto keep = [&](const std::string& id, const std::string& title, const std::string& what,
                          const Recording& take) {
        step = std::max(step, biggest_step(take.mono));
        most = std::max(most, take.most);
        cut += take.cut;
        const SoundNumbers n = sound_numbers(take.mono);
        numbers += numbers_line(id, n, what) + "  loudness " +
                   fixed(loudness_stereo_lufs(take.both), 1) + " LUFS, its loudest moment " +
                   fixed(take.loudest(), 1) + "\n";
        result |= save_sound(folder, id, title, take.mono, n) ? 0 : 1;
    };
    const auto guard = [&](const std::string& what, bool held) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: the inline engines' limit failed: %s", what.c_str());
            result = 1;
        }
    };
    const HeardScene::How quiet{.wounds = false}; // your own ears, whole
    // Yours at full throttle and top speed, 2 s of it.
    const auto full = [&](PlaneId plane, Recording& take) {
        Fight f(t.kit.rules);
        f.add(plane, 0.0f, 0.0f);
        HeardScene s(t, p, HearMode::Arcade, quiet);
        f.hear(s, HearMode::Arcade, 2.5);
        take.part(s, 0.5);
        return loud(s, 2.0);
    };

    Recording all;
    const double merlin = full(PlaneId::Hurricane1, all);
    double furthest = 0.0;
    for (const Inline& e : kInline) {
        const auto family = static_cast<std::size_t>(e.family);
        const std::string id = std::string("inline-") + family_id(e.family);
        if (!t.engines.recipes.model[family]) {
            numbers += id + "  NOT RENDERED: its spec is missing or has mistakes\n";
            result = 1;
            continue;
        }
        furthest = std::max(furthest, std::abs(full(e.plane, all) - merlin));
        for (const bool before : {true, false}) {
            t.engines.recipes.model[family] = !before;
            Fight f(t.kit.rules);
            f.add(e.plane, 0.0f, 0.0f, 0.0f, 0, 0, 0.6f);
            HeardScene s(t, p, HearMode::Arcade, quiet);
            f.hear(s, HearMode::Arcade, kScriptS,
                   [&](int tick) { f.at(0).throttle = throttle_at(seconds_of(tick)); });
            Recording take;
            take.part(s);
            keep(id + (before ? "-before" : ""),
                 std::string(e.word) + (before ? ", ON ITS RECIPE  (BEFORE)" : "  (ARCADE)"),
                 "ARCADE, yours: idling, opened to full over 1 s from 2.5 s, chopped at 7 s, "
                 "at half from 10.5 s",
                 take);
        }
        Fight f(t.kit.rules);
        f.at(f.add(PlaneId::Hurricane1, 0.0f, 0.0f)).engine_on = false;
        f.add(e.plane, 15.0f, 0.0f);
        HeardScene s(t, p, HearMode::Arcade, quiet);
        f.hear(s, HearMode::Arcade, 6.0, [&](int tick) {
            constexpr float kFaster = 200.0f; // u/s
            f.at(1).speed_u_s = f.at(0).speed_u_s + kFaster;
            f.at(1).y = kFaster * (seconds_of(tick) - 3.0f);
        });
        Recording take;
        take.part(s);
        keep(id + "-past", std::string(e.word) + ", PAST YOU  (ARCADE)",
             "ARCADE: another's at full throttle past you at 3 s, your own engine stopped", take);
    }
    keep("inline-all", "A MERLIN, THEN THE SEVEN INLINE ENGINES, AT FULL THROTTLE",
         "ARCADE, yours, 2 s each: Merlin; Allison, Allison Turbo (two), Jumo 211, Jumo 213, "
         "Kestrel, BMW VI, Sabre",
         all);
    numbers += "  your P-38F and eight others heard, twelve engines and the mixer: " +
               fixed(busy_percent(t, p, true), 2) + "% of a core; on their recipes, as before, " +
               fixed(busy_percent(t, p, false), 2) + "%\n";
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    guard("each as loud as the Merlin at full throttle: " + fixed(furthest, 1) + " dB off at most",
          furthest < kWithin);
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    guard("no click: the biggest step " + fixed(100.0 * step, 0) + "% of a peak", step <= kMaxStep);
    guard("nothing cut flat inside an engine: " + std::to_string(cut), cut == 0);
    return result;
}

} // namespace wof::game
