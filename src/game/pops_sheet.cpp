#include "game/pops_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "core/engine_sound.hpp"
#include "core/mixer.hpp"
#include "core/sound_sheet.hpp"
#include "game/sheet_fight.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"
#include "game/sheet_scene.hpp"

namespace wof::game {
namespace {

// The limits: a pop as far over its engine as the Merlin's, each by its line's size, and as many of
// them, within what so few seconds wander by.
constexpr double kLoudWithin = 4.0;
constexpr double kManyWithin = 0.35;
constexpr double kMostDb = -0.1;
constexpr double kMostOverCost = 1.5; // % of a core, nine recipes all popping over nine without

constexpr std::array<std::pair<EngineFamily, PlaneId>, 7> kPlanes{
    {{EngineFamily::Allison, PlaneId::P40E},
     {EngineFamily::AllisonTurbo, PlaneId::P38F},
     {EngineFamily::Jumo, PlaneId::Ju87D},
     {EngineFamily::Jumo213, PlaneId::Fw190D9},
     {EngineFamily::Kestrel, PlaneId::Fury1},
     {EngineFamily::BmwVI, PlaneId::He51B},
     {EngineFamily::Sabre, PlaneId::Tempest5}}};

// The chop's take: its throttle at `s`.
constexpr float kChopAt = 7.0f;
constexpr float kChopS = 14.0f;
float chop_throttle(float s) {
    if (s < kChopAt) {
        return std::clamp(s - 2.5f, 0.0f, 1.0f);
    }
    return std::clamp(s - 10.5f, 0.0f, 0.5f);
}
// The dive's: full, shut at 1 s, and from there to the dive limit in 5 s, held 2 s.
constexpr float kShutAt = 1.0f;
constexpr float kDiveS = 8.0f;

// 10 ms pieces' peaks.
std::vector<int> peaks(const Samples& s, double from, double to) {
    const std::size_t piece = samples_at(0.01);
    std::vector<int> out;
    for (std::size_t at = samples_at(from); at + piece <= std::min(s.size(), samples_at(to));
         at += piece) {
        int most = 0;
        for (std::size_t i = 0; i < piece; ++i) {
            most = std::max(most, std::abs(static_cast<int>(s[at + i])));
        }
        out.push_back(most);
    }
    return out;
}
int middle(std::vector<int> v) {
    const auto half = v.begin() + static_cast<std::ptrdiff_t>(v.size() / 2);
    std::nth_element(v.begin(), half, v.end());
    return *half;
}
// What stands out of the closed engine there: how many (twice the middle piece's peak at least, 30
// ms or more apart), and the loudest's peak.
struct Pops {
    double many = 0.0;
    double seconds = 0.0;
    int most = 0;

    void add(const Samples& s, double from, double to) {
        const std::vector<int> p = peaks(s, from, to);
        const int over = 2 * middle(p);
        int since = 3;
        for (const int v : p) {
            many += v > over && since >= 3 ? 1.0 : 0.0;
            since = v > over ? 0 : since + 1;
            most = std::max(most, v);
        }
        seconds += to - from;
    }
    [[nodiscard]] double rate() const { return many / seconds; }
};
double over_db(double a, double b) {
    return 20.0 * std::log10(std::max(a, 1.0) / std::max(b, 1.0));
}

} // namespace

int save_recipe_pops(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    SceneTables t{make_kit(base, p), {}, build_hit_tables(gun_params_of(p).level_spread), {}};
    load_engines(base, t.engines);
    numbers += "\nthe pops of the engines on their recipes (#419, decided 57), as the game hears "
               "them, beside the Merlin's\n";
    int most = 0;
    std::int64_t cut = 0;
    const auto guard = [&](const std::string& what, bool held, bool counts = true) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: the pops' limit failed: %s", what.c_str());
            result = counts ? 1 : result;
        }
    };
    const auto keep = [&](const std::string& id, const std::string& title, const std::string& what,
                          const Samples& s) {
        const SoundNumbers n = sound_numbers(s);
        numbers += numbers_line(id, n, what) + "\n";
        result |= save_sound(folder, id, title, s, n) ? 0 : 1;
    };
    // Yours in ARCADE, `take` another draw of the pops.
    const auto fly = [&](PlaneId plane, bool dive, std::uint32_t take, bool fades) {
        SheetFight f(t.kit.rules);
        f.add(plane, 0.0f, 0.0f, dive ? 1.0f : 0.0f, 0, 0, dive ? 1.0f : 0.6f);
        HeardScene s(t, p, HearMode::Arcade, HeardScene::How{false, false, take});
        const float top = f.top(f.at(0));
        const float limit = f.limit(f.at(0));
        f.hear(s, HearMode::Arcade, dive ? kDiveS : kChopS, [&](int tick) {
            const float at = seconds_of(tick);
            f.at(0).throttle = dive ? (at < kShutAt ? 1.0f : 0.0f) : chop_throttle(at);
            if (dive) {
                f.at(0).speed_u_s =
                    top + (limit - top) * std::clamp((at - kShutAt) / 5.0f, 0.0f, 1.0f);
            }
        });
        most = std::max(most, s.most());
        cut += s.cut();
        Samples out = s.take();
        if (fades) {
            fade_ends(out);
        }
        return out;
    };

    struct Family {
        std::string id;
        PlaneId plane;
        double size;
        std::size_t at;
    };
    const auto entries = engine_entries();
    std::vector<Family> families{{"merlin", PlaneId::Spitfire1, 0.0, 0}};
    if (const auto& merlin = t.engines.specs[static_cast<std::size_t>(EngineFamily::Merlin)]) {
        families[0].size = static_cast<double>(merlin->afterfire) / kUnity;
    }
    for (std::size_t f = 0; f < static_cast<std::size_t>(kEngineFamilies); ++f) {
        const auto family = static_cast<EngineFamily>(f);
        const Recipe* r = t.engines.recipes.recipe[f];
        if (r == nullptr || r->afterfire.size == 0 || t.engines.recipes.model[f]) {
            continue;
        }
        // The plane it was first compared on, or for any other its first fighter as built.
        const auto known = std::find_if(kPlanes.begin(), kPlanes.end(),
                                        [family](const auto& k) { return k.first == family; });
        const auto e = std::find_if(entries.begin(), entries.end(), [&](const EngineEntry& x) {
            return x.sound.family == family && x.step == 0 &&
                   plane_type(x.plane).role == Role::Fighter;
        });
        if (known != kPlanes.end() || e != entries.end()) {
            families.push_back({family_id(family),
                                known != kPlanes.end() ? known->second : e->plane,
                                static_cast<double>(r->afterfire.size) / kUnity, f});
        }
    }

    constexpr std::uint32_t kTakes = 12;
    double merlin_chop = 0.0;
    double merlin_dive = 0.0;
    double merlin_full = 0.0;
    double merlin_dive_full = 0.0;
    double worst_loud = 0.0;
    double worst_many = 0.0;
    double turbo = 0.0;
    double softest = 1e9;
    bool same = true;
    std::string table =
        "    family          pops a second: chop, dive   loudest pop over its engine at full "
        "throttle: chop, dive   over it at idle: chop, dive\n";
    for (const Family& f : families) {
        const bool merlin = f.id == "merlin";
        const std::string word = upper(std::string(plane_type(f.plane).id)) + ", " + upper(f.id);
        const Samples with = fly(f.plane, false, 0, false);
        if (!merlin) {
            RecipeAfterfire& line = t.engines.kept[f.at].afterfire;
            const RecipeAfterfire was = std::exchange(line, RecipeAfterfire{});
            const Samples before = fly(f.plane, false, 0, false);
            line = was;
            // At full throttle, and at half once the last has rung out: not a sample of it moved.
            const auto alike = [&](double from, double to) {
                return std::equal(with.begin() + static_cast<std::ptrdiff_t>(samples_at(from)),
                                  with.begin() + static_cast<std::ptrdiff_t>(samples_at(to)),
                                  before.begin() + static_cast<std::ptrdiff_t>(samples_at(from)));
            };
            same = same && alike(3.6, 7.0) && alike(11.5, 14.0) &&
                   !std::equal(with.begin(), with.end(), before.begin());
            Samples out = before;
            fade_ends(out);
            keep("pops-" + f.id + "-before", word + ", WITHOUT ITS POPS  (BEFORE)",
                 "ARCADE, yours: idling at speed, opened to full over 1 s from 2.5 s, chopped at 7 "
                 "s, at half from 10.5 s; its recipe as it was",
                 out);
        }
        Samples out = with;
        fade_ends(out);
        keep("pops-" + f.id, word + "  (ARCADE)",
             "ARCADE, yours: idling at speed, opened to full over 1 s from 2.5 s, chopped at 7 s, "
             "at half from 10.5 s",
             out);
        keep("pops-" + f.id + "-dive", word + ", DIVED WITH ITS THROTTLE SHUT  (ARCADE)",
             "ARCADE, yours: full, the throttle shut at 1 s, to the dive limit by 6 s and held",
             fly(f.plane, true, 0, true));

        // Over some takes: how many, and how loud. The chop's while its revs fall; and its engine
        // at full throttle and closed, by its 10 ms peaks.
        Pops chop;
        Pops dive;
        double full = 0.0;
        double idle = 0.0;
        for (std::uint32_t k = 0; k < kTakes; ++k) {
            const Samples c = fly(f.plane, false, 1 + k, false);
            const Samples d = fly(f.plane, true, 1 + k, false);
            chop.add(c, 7.4, 8.4);
            dive.add(d, 3.0, 8.0);
            full += static_cast<double>(middle(peaks(c, 4.0, 7.0))) / kTakes;
            idle += static_cast<double>(middle(peaks(c, 8.5, 10.4))) / kTakes;
        }
        const double chop_full = over_db(chop.most, full);
        const double dive_full = over_db(dive.most, full);
        table += "    " + pad_to(f.id, 16) + fixed(chop.rate(), 1) + ", " + fixed(dive.rate(), 1) +
                 "   " + signed_db(chop_full) + ", " + signed_db(dive_full) + "   " +
                 signed_db(over_db(chop.most, idle)) + ", " + signed_db(over_db(dive.most, idle)) +
                 "\n";
        if (merlin) {
            merlin_chop = chop.rate();
            merlin_dive = dive.rate();
            merlin_full = chop_full;
            merlin_dive_full = dive_full;
            continue;
        }
        const RecipeAfterfire& line = t.engines.kept[f.at].afterfire;
        const double share = 20.0 * std::log10(f.size / families[0].size);
        if (line.muffle_mhz == 0) {
            worst_loud = std::max({worst_loud, std::abs(chop_full - merlin_full - share),
                                   std::abs(dive_full - merlin_dive_full - share)});
            worst_many = std::max({worst_many, std::abs(chop.rate() / merlin_chop - 1.0),
                                   std::abs(dive.rate() / merlin_dive - 1.0)});
            softest = std::min(softest, dive_full);
        } else {
            turbo = dive_full;
        }
    }
    numbers += table;

    // What they cost: nine recipes silent between pops, and all of them popping.
    const auto cost = [&](bool line, std::int32_t overrun) {
        double best = 1e30;
        for (int run = 0; run < 3; ++run) {
            Mixer mixer(48, 8);
            for (std::uint32_t k = 0; k < 9 && families.size() > 1; ++k) {
                const Family& f = families[1 + k % (families.size() - 1)];
                Recipe r = t.engines.kept[f.at];
                r.afterfire = line ? r.afterfire : RecipeAfterfire{};
                const EngineSound e = engine_sound(f.plane, Outfit{});
                VoiceParams v;
                v.gain = 0.4f;
                v.engine = engine_tune(e, r, p.twin_detune);
                v.pops = {e.rpm * kUnity / 6, 0, overrun, e.engines > 1 ? 3u : 1u};
                PlayOptions how;
                how.seed = k + 1;
                (void)mixer.play_continuous(r, v, how);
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
    };
    const double none = cost(false, 0);
    const double quiet = cost(true, 0);
    const double all = cost(true, kUnity);
    numbers += "  nine engines on recipes, mixed: without the line " + fixed(none, 2) +
               "% of a core; with it, none popping " + fixed(quiet, 2) + "%, all popping " +
               fixed(all, 2) + "%\n";
    guard("between pops each recipe is sample for sample as without them", same);
    guard("each pops as far over its engine as the Merlin's over it, by its line: " +
              fixed(worst_loud, 1) + " dB off at most",
          worst_loud < kLoudWithin);
    guard("and as often: " + fixed(100.0 * worst_many, 0) + "% off at most",
          worst_many < kManyWithin);
    guard("the turbo's are the softest: " + signed_db(turbo) + " against " + signed_db(softest),
          turbo < softest);
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    guard("nothing cut flat: " + std::to_string(cut), cut == 0);
    guard("nine popping at once cost at most " + fixed(kMostOverCost, 1) +
              "% more: " + fixed(all - none, 2) + "%",
          all - none <= kMostOverCost, false);
    return result;
}

} // namespace wof::game
