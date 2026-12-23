#include "game/flak_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/flak.hpp"
#include "core/flak_model.hpp"
#include "core/flak_sound.hpp"
#include "core/sound_sheet.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"

namespace wof::game {
namespace {

// Feet across, in u (core/layout.hpp: a mile is 2,304 u).
constexpr float kUPerFoot = 2304.0f / 5280.0f;
constexpr float kCloseU = 30.0f * kUPerFoot;
constexpr float kMiddleU = 1000.0f * kUPerFoot;
constexpr float kFarU = 5000.0f * kUPerFoot;
constexpr int kTimings = 3;
// The guards: the hits' click and tick limits (#408 decided 45 and 47), from 0.2 s on as the
// blasts', and theirs for a held note, over all of a gun's variants together, as one is only two or
// three of the measure's frames long.
constexpr double kMaxStep = 0.90;
constexpr double kMaxLateStep = 0.35;
constexpr std::size_t kLateSamples = kRate / 5;
constexpr double kMostTopDb = -12.0;
constexpr double kMaxHeldDb = 8.0;
// How loud against your eight Brownings: a burst right by you at least this over them, and one
// 1,000 ft off under them, by this at most.
constexpr double kCloseOverDb = 3.0;
constexpr double kMiddleUnderDb = 4.0;
// Of a core, bombs, crashes and flak at their busiest (decided 20).
constexpr double kMaxPercent = 1.5;

struct Country {
    const char* id;
    const char* word;
    Nation nation;
};
constexpr std::array<Country, kFlakShells> kCountries{{{"us", "US", Nation::US},
                                                       {"de", "GERMAN", Nation::Germany},
                                                       {"uk", "UK", Nation::UK},
                                                       {"jp", "JAPANESE", Nation::Japan}}};

std::string gun_word(Nation n, FlakKind k) {
    return upper(flak_stats(n, k).name);
}

// The last 60 ms down to nothing: these stop with an engine still running.
Samples faded(Samples s) {
    const std::size_t n = std::min(s.size(), samples_at(0.06));
    for (std::size_t i = 0; i < n; ++i) {
        std::int16_t& x = s[s.size() - 1 - i];
        x = static_cast<std::int16_t>(x * static_cast<double>(i) / static_cast<double>(n));
    }
    return s;
}

Samples render_bursts(const Kit& kit, const SoundParams& p, HearMode mode, Nation n) {
    Samples all;
    for (const float off : {kCloseU, kMiddleU, kFarU}) {
        Flight f(kit, p, mode, 100.0f, 0.0f);
        f.run_for(0.1);
        for (int k = 0; k < 2; ++k) {
            f.bombs().flak_burst(n, off, 0.0f, 0.0f);
            do {
                f.tick();
            } while (!f.quiet());
            f.run_for(0.15);
        }
        const Samples s = f.take();
        all.insert(all.end(), s.begin(), s.end());
    }
    return all;
}

// Three guns of a kind, as a group on the front line has, firing as you come to them, first off to
// your side and then right under you, at 500 ft.
Samples render_guns(const Kit& kit, const SoundParams& p, HearMode mode, Nation n, FlakKind kind) {
    Samples all;
    for (const float aside : {90.0f, 0.0f}) {
        Flight f(kit, p, mode, 500.0f / kFeetPerU, kCruise);
        const float reach = flak_stats(n, kind).range_u;
        f.bombs().flak_gun(n, kind, reach + 10.0f, aside);
        f.bombs().flak_gun(n, kind, reach + 45.0f, aside + 25.0f);
        f.bombs().flak_gun(n, kind, reach + 25.0f, aside - 30.0f);
        f.run_for((2.0f * reach + 40.0f) / kCruise + 0.6f);
        const Samples s = f.take();
        all.insert(all.end(), s.begin(), s.end());
    }
    return all;
}

Samples render_heavy_guns(const Kit& kit, const SoundParams& p) {
    Samples all;
    const auto shot = [&](Nation n, float feet) {
        Flight f(kit, p, HearMode::Arcade, feet / kFeetPerU, 0.0f);
        f.run_for(0.05);
        f.bombs().flak_fire(n, FlakKind::Heavy, 40.0f, 0.0f);
        do {
            f.tick();
        } while (!f.quiet());
        f.run_for(0.1);
        const Samples s = f.take();
        all.insert(all.end(), s.begin(), s.end());
    };
    for (const Country& c : kCountries) {
        shot(c.nation, 300.0f);
        shot(c.nation, 300.0f);
    }
    shot(Nation::Germany, 1000.0f);
    shot(Nation::Germany, 1500.0f);
    return all;
}

struct Fight {
    Samples samples;
    int bursts = 0;
    int rounds = 0;
    double lowest_db = 0.0;
    double limited_share = 0.0;
    double most_db = kSilentDb;
};

Fight fight_of(Flight& f) {
    Fight b;
    b.bursts = f.bursts();
    b.rounds = f.flak_rounds();
    b.lowest_db = 20.0 * std::log10(f.limiter().lowest_q24() / 16'777'216.0);
    b.most_db = 20.0 * std::log10(std::max(1, f.most()) / 32768.0);
    const auto limited_frames = static_cast<double>(f.limiter().limited());
    b.samples = faded(f.take());
    b.limited_share = limited_frames / static_cast<double>(b.samples.size());
    return b;
}

// Six 8.8 cm guns in three pairs along your way, two pairs within reach of you at a time, for ten
// seconds. `engine` and `guns_behind`: your own engine, and another plane firing at you from 150 u
// behind for the second half (or, for the measures, all the way).
Fight render_barrage(const Kit& kit, const SoundParams& p, HearMode mode, bool flak, bool engine,
                     bool guns_behind, bool all_the_way) {
    Flight f(kit, p, mode, 5000.0f / kFeetPerU, kCruise, {true, true});
    if (engine) {
        f.engine();
    }
    if (flak) {
        for (const float along : {250.0f, 750.0f, 1300.0f}) {
            f.bombs().flak_gun(Nation::Germany, FlakKind::Heavy, along, 60.0f);
            f.bombs().flak_gun(Nation::Germany, FlakKind::Heavy, along + 80.0f, -70.0f);
        }
    }
    for (int t = 0; t < 10 * kSecond; ++t) {
        if (guns_behind && t == (all_the_way ? 0 : 5 * kSecond)) {
            f.another(150.0f);
        }
        f.tick();
    }
    return fight_of(f);
}

// Your guns held over six 1,000 lb bombs from 700 ft, a plane coming down by you, a group each of
// machine guns and cannon under you, and four heavy guns bursting round you, all in five seconds.
Fight render_busy(const Kit& kit, const SoundParams& p, HearMode mode) {
    Flight f(kit, p, mode, 700.0f / kFeetPerU, kCruise, {true, true});
    f.engine();
    f.guns();
    const std::array<Nation, 2> foes{Nation::Germany, Nation::US};
    for (int k = 0; k < 3; ++k) {
        const auto u = static_cast<float>(k);
        f.bombs().flak_gun(Nation::Germany, FlakKind::MachineGun, 260.0f + 30.0f * u, 40.0f);
        f.bombs().flak_gun(Nation::UK, FlakKind::Cannon, 520.0f + 30.0f * u, -50.0f);
    }
    for (int k = 0; k < 4; ++k) {
        f.bombs().flak_gun(foes[static_cast<std::size_t>(k % 2)], FlakKind::Heavy,
                           200.0f + 180.0f * static_cast<float>(k), k % 2 == 0 ? 90.0f : -90.0f);
    }
    for (int t = 0; t < 5 * kSecond; ++t) {
        if (t >= 40 && t < 148 && (t - 40) % 18 == 0) {
            f.bombs().drop(kit.rules, 1000.0f);
        }
        if (t == 150) {
            f.bombs().crash(PlaneId::P47D, 60.0f, 90.0f, 60.0f);
        }
        f.tick(t >= 20);
    }
    return fight_of(f);
}

// ---- Measures ----

// A table alone, as the mixer reads it at its own loudness (each sample held for two).
Samples alone(const std::int16_t* from, std::int32_t length) {
    Samples s;
    s.reserve(static_cast<std::size_t>(length) * 2);
    for (std::int32_t i = 0; i < length; ++i) {
        s.push_back(from[i]);
        s.push_back(from[i]);
    }
    return s;
}

// The loudest 125 ms of a burst heard `off` u away on your level (or `up` u of height over you), or
// a gun's fire on the ground under you there, dBFS, the mean of eight.
double burst_db(const Kit& kit, const SoundParams& p, HearMode mode, Nation n, float off,
                float up) {
    Flight f(kit, p, mode, 100.0f, 0.0f);
    f.run_for(0.1);
    double all = 0.0;
    for (int k = 0; k < 8; ++k) {
        f.bombs().flak_burst(n, off, 0.0f, up);
        do {
            f.tick();
        } while (!f.quiet());
        const Samples s = f.take();
        all += loudest_125(s, 0, s.size()) / 8.0;
    }
    return all;
}
double fire_db(const Kit& kit, const SoundParams& p, Nation n, float feet) {
    Flight f(kit, p, HearMode::Arcade, feet / kFeetPerU, 0.0f);
    f.run_for(0.1);
    double all = 0.0;
    for (int k = 0; k < 6; ++k) {
        f.bombs().flak_fire(n, FlakKind::Heavy, 0.0f, 0.0f);
        do {
            f.tick();
        } while (!f.quiet());
        const Samples s = f.take();
        all += s.empty() ? kSilentDb / 6.0 : loudest_125(s, 0, s.size()) / 6.0;
    }
    return all;
}

// The share of 125 ms windows of `under` that `over` is at least `by_db` louder in.
double covered(const Samples& under, const Samples& over, double by_db) {
    const std::size_t w = samples_at(0.125);
    int all = 0;
    int lost = 0;
    for (std::size_t i = samples_at(1.0); i + w <= std::min(under.size(), over.size()); i += w) {
        ++all;
        lost += rms_db(over, i, i + w) > rms_db(under, i, i + w) + by_db ? 1 : 0;
    }
    return static_cast<double>(lost) / std::max(1, all);
}

// `bombs` 1,000 kg blasts and `bursts` bursts sounding at once, `guns` light flak guns firing and
// `rushes` rushes, out through the final limiter: a share of a core over two seconds, the fastest
// of kTimings.
double cost_percent(const Kit& kit, const SoundParams& p, int bombs, int bursts, int guns,
                    int rushes, bool limited) {
    constexpr int kTicks = 2 * kSecond;
    double best = 1e30;
    for (int run = 0; run < kTimings; ++run) {
        Mixer mixer(48, 8);
        VoiceParams v;
        v.muffle_hz = 900.0f;
        std::vector<VoiceId> firing;
        std::vector<GunFit> fits;
        for (int g = 0; g < guns; ++g) {
            const Country& c = kCountries[static_cast<std::size_t>(g % kFlakShells)];
            const GunFit fit = flak_gun_fit(c.nation, FlakKind::MachineGun);
            std::array<GunSlotPlay, kMaxGunSlots> slots = outside_slots(fit);
            const int at = find_gun_table(kit.guns.keys, fit.slot[0].type, fit.slot[0].rpm);
            slots[0].tables = at >= 0 ? &kit.guns.tables[static_cast<std::size_t>(at)] : nullptr;
            VoiceParams heard = v;
            heard.pitch = 1.03f;
            firing.push_back(mixer.play_guns(slots, 1, {}, outside_gun_params(p), heard));
            fits.push_back(fit);
        }
        for (int r = 0; r < rushes; ++r) {
            PlayOptions how;
            how.from = r * kRate / 4;
            (void)mixer.play(kit.rush.data(), static_cast<int>(kit.rush.size()), v, how);
        }
        v.pitch = kBlastStep;
        const BlastTables::Sound& bomb = *kit.blasts.find(kBlastSizes - 1, 0);
        for (int b = 0; b < bombs; ++b) {
            (void)mixer.play(kit.blasts.at(bomb), bomb.length, v, {});
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int t = 0; t < kTicks; ++t) {
            for (std::size_t g = 0; g < firing.size(); ++g) {
                const std::int32_t rpm = fits[g].slot[0].rpm;
                mixer.fire(firing[g],
                           {static_cast<int>(rounds_by_tick(rpm, t) - rounds_by_tick(rpm, t - 1))});
            }
            if (t % 30 == 0) { // (a burst is about half a second long)
                for (int b = 0; b < bursts; ++b) {
                    const FlakTables::Sound& s = *kit.flak.burst(b % kFlakShells, b % 5);
                    (void)mixer.play(kit.flak.at(s), s.length, v, {});
                }
            }
            if (limited) {
                mixer.play_out(stereo.data(), kTick);
            } else {
                mixer.mix(stereo.data(), kTick);
            }
        }
        best = std::min(best, static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                  static_cast<double>(SDL_GetPerformanceFrequency()));
    }
    return 100.0 * best / (static_cast<double>(kTicks) / kSecond);
}

} // namespace

int save_flak_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    const Kit kit = make_kit(base, p);
    const Uint64 from = SDL_GetTicksNS();
    const FlakTables timed = build_flak_tables(gun_params_of(p).level_spread);
    numbers += "\nflak tables (the game's, #409 step 3): " + std::to_string(timed.sounds.size()) +
               " bursts and guns, " +
               fixed(static_cast<double>(timed.samples.size()) * 2.0 / 1e6, 1) + " MB, built in " +
               fixed(static_cast<double>(SDL_GetTicksNS() - from) / 1e6, 0) + " ms\n";
    double mix_step = 0.0; // the most any of these steps between two samples, as it was mixed
    double most_db = kSilentDb;
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, const Samples& samples,
                          const std::string& more = {}) {
        mix_step = std::max(mix_step, biggest_step(samples));
        const SoundNumbers n = sound_numbers(samples);
        numbers += numbers_line(name, n, what) + more + "\n";
        result |= save_sound(folder, name, title, samples, n) ? 0 : 1;
    };
    const auto turned_down = [](const Fight& f) {
        return "  turned down " + fixed(100.0 * f.limited_share, 1) + "% of the time, by " +
               fixed(std::abs(f.lowest_db), 1) + " dB at most";
    };

    for (const Country& c : kCountries) {
        const std::string gun = gun_word(c.nation, FlakKind::Heavy);
        for (const HearMode mode : kModes) {
            keep(std::string("flak-burst-") + c.id + suffix(mode),
                 gun + " SHELLS BURSTING  (" + mode_word(mode) + ")",
                 mode_word(mode) + ": two bursts 30 ft from you, two 1,000 ft, two 5,000 ft",
                 render_bursts(kit, p, mode, c.nation));
        }
    }
    for (const Country& c : kCountries) {
        const std::string mg = gun_word(c.nation, FlakKind::MachineGun);
        const std::string cannon = gun_word(c.nation, FlakKind::Cannon);
        Samples all = render_guns(kit, p, HearMode::Arcade, c.nation, FlakKind::MachineGun);
        const double second = static_cast<double>(all.size()) / kRate;
        for (const HearMode mode : kModes) {
            const Samples more = render_guns(kit, p, mode, c.nation, FlakKind::Cannon);
            all.insert(all.end(), more.begin(), more.end());
        }
        const double each = (static_cast<double>(all.size()) / kRate - second) / 2.0;
        keep(std::string("flak-guns-") + c.id, mg + ", THEN " + cannon + ", FIRING AT YOU",
             "three guns as you fly past them and then over them at 500 ft: " + mg + "; from " +
                 fixed(second, 1) + " s " + cannon + "; from " + fixed(second + each, 1) +
                 " s the same in SIMULATION",
             all);
    }
    keep("flak-heavy-guns", "THE HEAVY GUNS' OWN FIRE  (ARCADE)",
         "ARCADE: under you as you fly low, twice each at 300 ft: 3-inch M3, 8.8 cm, 3-inch 20 "
         "cwt, 75 mm Type 88; then the 8.8 cm at 1,000 ft and 1,500 ft",
         render_heavy_guns(kit, p));
    for (const HearMode mode : kModes) {
        const Fight b = render_barrage(kit, p, mode, true, true, true, false);
        most_db = std::max(most_db, b.most_db);
        keep("flak-barrage" + suffix(mode), "THROUGH A BARRAGE  (" + mode_word(mode) + ")",
             mode_word(mode) + ": " + std::to_string(b.bursts) +
                 " bursts from six 8.8 cm guns as you fly through at 5,000 ft, your engine at full "
                 "throttle; from 5 s another plane fires from 150 u behind you",
             b.samples, turned_down(b));
    }
    const Fight busy = render_busy(kit, p, HearMode::Arcade);
    most_db = std::max(most_db, busy.most_db);
    keep("flak-busy", "BOMBS, GUNS, A CRASH AND FLAK  (ARCADE)",
         "ARCADE: your guns over six 1,000 lb bombs from 700 ft, a plane coming down by you, " +
             std::to_string(busy.bursts) + " heavy bursts and " + std::to_string(busy.rounds) +
             " light rounds fired at you, through the final limiter",
         busy.samples, turned_down(busy));

    // ---- Measures ----
    numbers += "\nflak measures (each alone at its own loudness; the steps and the top the worst "
               "of its variants, the held note over all of them together)\n  " +
               pad_to("", 8) + pad_to("gun", 17) + pad_to("charge", 10) + pad_to("length", 9) +
               pad_to("peak", 12) + pad_to("loudest 125 ms", 16) + pad_to("told", 12) +
               pad_to("under 60", 10) + pad_to("60-250", 9) + pad_to("250-1k", 9) +
               pad_to("1-6k", 9) + pad_to("over 6 kHz", 12) + pad_to("step", 7) +
               pad_to("late", 7) + "a held note\n";
    double most_step = 0.0;
    double late_step = 0.0;
    double top_db = kSilentDb;
    double held_db = 0.0;
    double told_off = 0.0;
    const auto measure = [&](bool burst, int shell) {
        const int variants = burst ? kBurstVariants : kFlakFireVariants;
        const FlakShellSpec& spec = flak_shell(shell);
        double step = 0.0;
        double late = 0.0;
        double over = kSilentDb;
        double loud = 0.0;
        double peak = kSilentDb;
        Samples all;
        Samples first;
        for (int v = 0; v < variants; ++v) {
            const FlakTables::Sound& at =
                burst ? *kit.flak.burst(shell, v) : *kit.flak.fire(shell, v);
            const Samples s = alone(kit.flak.at(at), at.length);
            step = std::max(step, biggest_step(s));
            late = std::max(late, biggest_step(s, kLateSamples));
            Samples led(4096, 0);
            led.insert(led.end(), s.begin(), s.end());
            over = std::max(over, band_share_db(led, 6000.0, kRate / 2.0 + 1.0));
            loud += loudest_125(s, 0, s.size()) / variants;
            peak = std::max(peak, sound_numbers(s).peak_db);
            all.insert(all.end(), s.begin() + static_cast<std::ptrdiff_t>(samples_at(0.02)),
                       s.end());
            first = v == 0 ? led : first;
        }
        const double held = held_note_db(all, 0.0);
        const std::int32_t spread = gun_params_of(p).level_spread;
        // (against a 500 lb bomb's blast, whose table's is at -16 dBFS)
        const double told =
            20.0 * std::log10(static_cast<double>(burst ? flak_burst_level(shell, spread)
                                                        : flak_fire_level(shell, spread))) -
            16.0;
        most_step = std::max(most_step, step);
        late_step = std::max(late_step, late);
        top_db = std::max(top_db, over);
        held_db = std::max(held_db, held);
        told_off = std::max(told_off, std::abs(told - loud));
        const auto band = [&first](double low, double high, std::size_t width) {
            return pad_to(fixed(band_share_db(first, low, high), 1) + " dB", width);
        };
        const Country& c = kCountries[static_cast<std::size_t>(shell)];
        const std::int32_t grams = burst ? spec.burst_g : flak_muzzle_g(spec);
        numbers += "  " + pad_to(burst ? "burst" : "fire", 8) +
                   pad_to(flak_stats(c.nation, FlakKind::Heavy).name, 17) +
                   pad_to(std::to_string(grams) + " g", 10) +
                   pad_to(fixed(static_cast<double>(burst ? flak_burst_length(shell)
                                                          : flak_fire_length(shell)) /
                                    kBlastRate,
                                2) +
                              " s",
                          9) +
                   pad_to(fixed(peak, 1) + " dBFS", 12) + pad_to(fixed(loud, 1) + " dBFS", 16) +
                   pad_to(fixed(told, 1) + " dBFS", 12) + band(0.0, 60.0, 10) +
                   band(60.0, 250.0, 9) + band(250.0, 1000.0, 9) + band(1000.0, 6000.0, 9) +
                   pad_to(fixed(over, 1) + " dB", 12) + pad_to(fixed(100.0 * step, 0) + "%", 7) +
                   pad_to(fixed(100.0 * late, 0) + "%", 7) + fixed(held, 1) + " dB\n";
    };
    for (int s = 0; s < kFlakShells; ++s) {
        measure(true, s);
    }
    for (int s = 0; s < kFlakShells; ++s) {
        measure(false, s);
    }

    // ---- How loud, against your guns ----
    Flight firing(kit, p, HearMode::Arcade, 100.0f, kCruise);
    firing.guns();
    for (int t = 0; t < 2 * kSecond; ++t) {
        firing.tick(true);
    }
    const double guns_db = rms_db(firing.take(), samples_at(0.5), samples_at(1.5));
    numbers += "\nflak's loudness in ARCADE (sound.flak_bursts " + fixed(p.flak_bursts, 2) +
               ", flak_fire " + fixed(p.flak_fire, 2) + ", flak_guns " + fixed(p.flak_guns, 2) +
               "), against your eight Brownings (" + fixed(guns_db, 1) +
               " dBFS): a burst's loudest 125 ms, the mean of eight\n  " + pad_to("gun", 17) +
               pad_to("30 ft off", 12) + pad_to("400 ft over you", 17) +
               pad_to("800 ft over you", 17) + pad_to("1,000 ft off", 14) +
               pad_to("5,000 ft off", 14) + "its own fire at 300 ft, 1,000 ft, 1,500 ft\n";
    bool close_ok = true;
    bool middle_ok = true;
    for (const Country& c : kCountries) {
        const auto at = [&](float off, float up) {
            return burst_db(kit, p, HearMode::Arcade, c.nation, off, up) - guns_db;
        };
        const double close = at(kCloseU, 0.0f);
        const double middle = at(kMiddleU, 0.0f);
        close_ok = close_ok && close >= kCloseOverDb;
        middle_ok = middle_ok && middle < 0.0 && middle >= -kMiddleUnderDb;
        numbers += "  " + pad_to(flak_stats(c.nation, FlakKind::Heavy).name, 17) +
                   pad_to(signed_db(close), 12) + pad_to(signed_db(at(0.0f, 8.0f)), 17) +
                   pad_to(signed_db(at(0.0f, 16.0f)), 17) + pad_to(signed_db(middle), 14) +
                   pad_to(signed_db(at(kFarU, 0.0f)), 14);
        for (const float feet : {300.0f, 1000.0f, 1500.0f}) {
            numbers += signed_db(fire_db(kit, p, c.nation, feet) - guns_db) +
                       (feet < 1400.0f ? ", " : "\n");
        }
    }
    numbers += "  the light guns, three of a kind firing at you, their loudest second as you fly "
               "over at 500 ft:";
    for (const Country& c : kCountries) {
        for (const FlakKind kind : {FlakKind::MachineGun, FlakKind::Cannon}) {
            const Samples s = render_guns(kit, p, HearMode::Arcade, c.nation, kind);
            double most = kSilentDb;
            for (std::size_t i = 0; i + kRate <= s.size(); i += kRate / 8) {
                most = std::max(most, rms_db(s, i, i + kRate));
            }
            numbers += std::string(" ") + flak_stats(c.nation, kind).name + " " +
                       signed_db(most - guns_db) + ";";
        }
    }
    // Whether an enemy's guns behind you are still heard through a barrage.
    const Fight flak_alone = render_barrage(kit, p, HearMode::Arcade, true, false, false, false);
    const Fight behind = render_barrage(kit, p, HearMode::Arcade, false, false, true, true);
    const double lost = covered(behind.samples, flak_alone.samples, 0.0);
    const double drowned = covered(behind.samples, flak_alone.samples, 6.0);
    numbers += "\n  a barrage (" + std::to_string(flak_alone.bursts) +
               " bursts in ten seconds) against another plane's engine and guns 150 u behind you: "
               "louder than them " +
               fixed(100.0 * lost, 0) + "% of the time, by 6 dB and more " +
               fixed(100.0 * drowned, 0) + "%\n";

    // ---- What it costs ----
    const double idle = cost_percent(kit, p, 0, 0, 0, 0, false);
    const double bursts = cost_percent(kit, p, 0, p.blast_voices, 0, 0, false) - idle;
    const double guns = cost_percent(kit, p, 0, 0, p.flak_voices, 0, false) - idle;
    const double all =
        cost_percent(kit, p, p.blast_voices, 0, p.flak_voices, p.whistle_voices, true) - idle;
    const double mixed = cost_percent(kit, p, p.blast_voices / 2, p.blast_voices / 2, p.flak_voices,
                                      p.whistle_voices, true) -
                         idle;
    numbers += "\nflak's cost (timed, this machine; over two seconds, less the mixer's own " +
               fixed(idle, 3) + "%): " + std::to_string(p.blast_voices) + " bursts " +
               fixed(bursts, 3) + "%; " + std::to_string(p.flak_voices) + " machine guns firing " +
               fixed(guns, 3) + "%; those with " + std::to_string(p.blast_voices) + " bombs, " +
               std::to_string(p.whistle_voices) + " rushes and the final limiter " + fixed(all, 3) +
               "%; half the bombs bursts, " + fixed(mixed, 3) + "%\n";

    // ---- The guards ----
    const auto pass = [](bool ok) { return std::string(ok ? "pass" : "FAIL"); };
    const bool tick_ok = most_step <= kMaxStep && late_step <= kMaxLateStep &&
                         top_db <= kMostTopDb && mix_step <= kMaxLateStep;
    const bool dry_ok = held_db <= kMaxHeldDb;
    const bool mix_ok = most_db <= 20.0 * std::log10(kFinalCeiling / 32768.0) + 0.001;
    const bool told_ok = told_off <= 1.5;
    const bool behind_ok = drowned <= 0.25;
    numbers += "flak's guards (#409 step 3)\n";
    numbers += "  every nation's burst 30 ft off at least " + fixed(kCloseOverDb, 0) +
               " dB over your guns: " + pass(close_ok) + "\n";
    numbers += "  and 1,000 ft off under them, by " + fixed(kMiddleUnderDb, 0) +
               " dB at most: " + pass(middle_ok) + "\n";
    numbers += "  a barrage 6 dB over the plane behind you no more than a quarter of the time: " +
               pass(behind_ok) + "\n";
    numbers += "  nothing ticks: no burst or gun steps more than " + fixed(100.0 * kMaxStep, 0) +
               "% of its peak between two samples, or " + fixed(100.0 * kMaxLateStep, 0) +
               "% from 0.2 s on, and over 6 kHz each is at least " + fixed(-kMostTopDb, 0) +
               " dB under the whole; and none of the WAVs steps more than " +
               fixed(100.0 * kMaxLateStep, 0) + "% anywhere: " + pass(tick_ok) + " (the most " +
               fixed(100.0 * most_step, 0) + "%; " + fixed(100.0 * late_step, 0) + "%; " +
               fixed(-top_db, 1) + " dB; " + fixed(100.0 * mix_step, 0) + "%)\n";
    numbers += "  dry, no note held: no line stands more than " + fixed(kMaxHeldDb, 0) +
               " dB over those round it: " + pass(dry_ok) + " (the most " + fixed(held_db, 1) +
               " dB)\n";
    numbers += "  the loudness it's ranked by is what's heard, within 1.5 dB: " + pass(told_ok) +
               " (the furthest " + fixed(told_off, 1) + " dB)\n";
    numbers += "  the mix through the final limiter never passes its ceiling: " + pass(mix_ok) +
               " (the most " + fixed(most_db, 2) + " dBFS)\n";
    const double most = std::max(all, mixed);
    numbers += "  bombs, crashes and flak at their busiest under " + fixed(kMaxPercent, 1) +
               "% of a core (timed, this machine): " + (most < kMaxPercent ? "pass" : "OVER") +
               " (" + fixed(most, 3) + "%)\n";
    if (!(close_ok && middle_ok && behind_ok && tick_ok && dry_ok && told_ok && mix_ok)) {
        result = 1;
    }
    SDL_Log("flak sheet: close %s, 1,000 ft %s, the plane behind %s, ticks %s, dry %s, told %s, "
            "final mix %.2f dBFS %s; %.3f%% of a core",
            close_ok ? "pass" : "FAIL", middle_ok ? "pass" : "FAIL", behind_ok ? "pass" : "FAIL",
            tick_ok ? "pass" : "FAIL", dry_ok ? "pass" : "FAIL", told_ok ? "pass" : "FAIL", most_db,
            mix_ok ? "pass" : "FAIL", most);
    return result;
}

} // namespace wof::game
