#include "game/wound_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/glide_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_listen.hpp"
#include "core/hit_model.hpp"
#include "core/mixer.hpp"
#include "core/sound_sheet.hpp"
#include "core/tuning.hpp"
#include "core/wound_flight.hpp"
#include "core/wound_listen.hpp"
#include "game/sheet_engines.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"
#include "game/sheet_scene.hpp"

namespace wof::game {
namespace {

constexpr int kTimings = 3;
// The guards.
constexpr double kMostDb = -0.1;
constexpr double kMaxStep = 0.90;
constexpr double kMostPercent = 1.0; // of a core: the hearing and the ringing

// The little flight heard as main.cpp hears the game, tick by tick, every planner of it.
class Scene {
  public:
    Scene(const SceneTables& t, const SoundParams& p, WoundScene scene, HearMode mode,
          bool wounds = true)
        : p_(p), mode_(mode), flight_(t.kit.rules, scene),
          heard_(t, p, mode, HeardScene::How{wounds, false, 0}) {}

    [[nodiscard]] bool over() const noexcept { return flight_.seconds() >= flight_.length_s(p_); }
    void tick() {
        flight_.tick();
        heard_.tick(flight_.world(), flight_.before(), flight_.rules(), flight_.listener(mode_),
                    flight_.clock());
    }
    [[nodiscard]] Samples all() {
        while (!over()) {
            tick();
        }
        return heard_.take();
    }
    [[nodiscard]] int most() const noexcept { return heard_.most(); }
    [[nodiscard]] std::int64_t cut() const noexcept { return heard_.cut(); }
    [[nodiscard]] int voices() const noexcept { return heard_.voices(); }
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return heard_.limiter(); }

  private:
    SoundParams p_;
    HearMode mode_;
    WoundFlight flight_;
    HeardScene heard_;
};

// The ringing by itself, as `wound`'s shock fades it.
Samples ringing_alone(const SceneTables& t, const SoundParams& p, HearMode mode, int wound) {
    WoundListen listen;
    Mixer mixer(4, 1);
    WoundFlight f(t.kit.rules, wound == 1 ? WoundScene::First : WoundScene::Second);
    VoiceId v;
    Samples out;
    while (f.seconds() < WoundFlight::kWoundAt + p.wound_second_s + 0.5f) {
        f.tick();
        VoiceParams heard;
        heard.gain =
            listen.plan(f.world().bodies, f.listener(mode), p, GunClocks::world(f.clock())).ringing;
        if (heard.gain > 0.0f && !v.valid() && t.ringing) {
            PlayOptions how;
            how.ears = true;
            v = mixer.play_continuous(*t.ringing, heard, how);
        } else if (heard.gain > 0.0f) {
            mixer.set(v, heard);
        } else {
            mixer.stop(v);
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        mixer.mix(stereo.data(), kTick);
        for (std::size_t i = 0; i < stereo.size() && f.seconds() > WoundFlight::kWoundAt - 0.3f;
             i += 2) {
            out.push_back(stereo[i]);
        }
    }
    return out;
}

// The hearing's own cost, on a mix of four engines: with it less without, a share of a core.
double hearing_percent(const SceneTables& t) {
    double best[2] = {1e30, 1e30};
    for (int run = 0; run < 2 * kTimings; ++run) {
        Mixer mixer(48, 8);
        VoiceParams v;
        v.gain = 0.3f;
        for (int k = 0; k < 4; ++k) {
            (void)mixer.play_continuous(t.engines.kept[0], v);
        }
        if (run % 2 == 1) {
            mixer.set_hearing({500.0f, 0.4f});
            PlayOptions how;
            how.ears = true;
            if (t.ringing) {
                (void)mixer.play_continuous(*t.ringing, v, how);
            }
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int k = 0; k < 4 * kSecond; ++k) {
            if (run % 2 == 1) { // clearing, a step a tick, as in the game
                mixer.set_hearing({500.0f + 20.0f * static_cast<float>(k), 0.4f});
            }
            mixer.play_out(stereo.data(), kTick);
        }
        double& b = best[run % 2];
        b = std::min(b, 100.0 * static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                            static_cast<double>(SDL_GetPerformanceFrequency()) / 4.0);
    }
    return best[1] - best[0];
}

} // namespace

int save_wound_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    SceneTables t{make_kit(base, p),
                  {},
                  build_hit_tables(gun_params_of(p).level_spread),
                  loop_of(base, "wound-ringing")};
    load_engines(base, t.engines);
    if (!t.ringing) {
        numbers += "\nwound-*  NOT RENDERED: wound-ringing is missing or bad\n";
        return 1;
    }
    numbers += "\nwounds (#410 step 5), as the game hears them, by the final mix\n";
    double step = 0.0;
    int most = 0;
    std::int64_t cut = 0;
    int busiest = 0;
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, Samples samples, const std::string& more = {}) {
        fade_ends(samples);
        step = std::max(step, biggest_step(samples));
        const SoundNumbers n = sound_numbers(samples);
        numbers += numbers_line(name, n, what) + more + "\n";
        result |= save_sound(folder, name, title, samples, n) ? 0 : 1;
    };
    std::string turned;
    const auto play = [&](WoundScene scene, HearMode mode, bool wounds = true) {
        Scene s(t, p, scene, mode, wounds);
        Samples out = s.all();
        most = std::max(most, s.most());
        cut += s.cut();
        busiest = std::max(busiest, s.voices());
        turned = "  turned down by " +
                 fixed(std::abs(20.0 * std::log10(s.limiter().lowest_q24() / 16'777'216.0)), 1) +
                 " dB at most, " + std::to_string(s.voices()) + " voices at most";
        return out;
    };
    const auto word = [](HearMode m) { return "  (" + mode_word(m) + ")"; };
    std::array<double, 2> drop{}; // dB: how far the first shock brings the scene down,
    std::array<double, 2> left{}; // and what's left of that a second after it has cleared
    for (const HearMode mode : kModes) {
        const auto m = static_cast<std::size_t>(mode == HearMode::Simulation ? 1 : 0);
        const std::string at = mode_word(mode) + ": ";
        const Samples first = play(WoundScene::First, mode);
        const Samples clear = play(WoundScene::First, mode, false); // the same, never wounded
        const auto under = [&](double from, double to) {
            return rms_db(clear, samples_at(from), samples_at(to)) -
                   rms_db(first, samples_at(from), samples_at(to));
        };
        drop[m] = under(2.1, 2.6);
        left[m] = under(7.0, 7.9);
        keep("wound-first" + suffix(mode), "YOUR FIRST WOUND" + word(mode),
             at +
                 "your engine and guns, a Bf 109E past you firing every 6 s; the wound at 2 s, "
                 "clearing over " +
                 fixed(p.wound_first_s, 0) + " s",
             first);
        keep("wound-second" + suffix(mode), "YOUR SECOND WOUND" + word(mode),
             at + "the same, wounded once already; the second at 2 s, clearing over " +
                 fixed(p.wound_second_s, 0) + " s",
             play(WoundScene::Second, mode));
        keep("wound-on-you" + suffix(mode), "WOUNDED UNDER FIRE" + word(mode),
             at + "the first wound at 2 s, hits landing on you from 1 s to the end",
             play(WoundScene::OnYou, mode));
        Samples dull;
        for (const WoundScene s :
             {WoundScene::Unhurt, WoundScene::AfterOne, WoundScene::AfterTwo}) {
            Samples part = play(s, mode);
            fade_ends(part);
            dull.insert(dull.end(), part.begin(), part.end());
        }
        keep("wound-dull" + suffix(mode), "WHAT STAYS: UNHURT, ONE WOUND, TWO" + word(mode),
             at + "the same 6 s three times: unhurt, after one wound, after two", dull);
        keep("wound-busy" + suffix(mode), "WOUNDED IN THE THICK OF IT" + word(mode),
             at + "eight planes firing round you, hits on you and bombs bursting; the wound at 2 s",
             play(WoundScene::Busy, mode), turned);
    }
    keep("wound-fatal", "YOUR LAST WOUND  (ARCADE, THEN THE CAMERA)",
         "wounded twice already; the third at 2 s, and your plane howls down into the ground",
         play(WoundScene::Fatal, HearMode::Arcade), turned);
    Samples ring;
    for (const HearMode mode : kModes) {
        for (const int wound : {1, 2}) {
            const Samples s = ringing_alone(t, p, mode, wound);
            ring.insert(ring.end(), s.begin(), s.end());
        }
    }
    keep("wound-ringing-fading", "THE RINGING ALONE, AS IT FADES",
         "a first wound's and a second's in ARCADE, then both in SIMULATION, where it's louder as "
         "everything is",
         ring);

    // ---- Measures ----
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    // Unhurt, the scene with the wounds' planner and without it: the same samples.
    bool same = true;
    for (const HearMode mode : kModes) {
        same = same && play(WoundScene::Unhurt, mode) == play(WoundScene::Unhurt, mode, false);
    }
    const double cost = hearing_percent(t);
    numbers += "  the first shock brings the scene down " + fixed(drop[0], 1) +
               " dB in ARCADE and " + fixed(drop[1], 1) +
               " dB in SIMULATION; a second after it has cleared " + fixed(left[0], 1) + " and " +
               fixed(left[1], 1) + " dB of that are left\n" +
               "  the hearing and the ringing cost " + fixed(cost, 2) + "% of a core; " +
               std::to_string(busiest) +
               " voices at most, the ringing one of them, in a place of its "
               "own\n";
    const auto guard = [&](const std::string& what, bool held) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: the wounds' guard failed: %s", what.c_str());
            result = 1;
        }
    };
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    guard("no sample is cut flat inside an engine: " + std::to_string(cut), cut == 0);
    guard("no click: the biggest step " + fixed(100.0 * step, 0) + "% of a peak", step <= kMaxStep);
    guard("unhurt, sample for sample as with no wounds at all", same);
    guard("the shock is a murmur, and clears",
          drop[0] > 8.0 && drop[1] > 8.0 && left[0] < 1.5 && left[1] < 1.5);
    guard("under " + fixed(kMostPercent, 1) + "% of a core: " + fixed(cost, 2) + "%",
          cost <= kMostPercent);
    return result;
}

} // namespace wof::game
