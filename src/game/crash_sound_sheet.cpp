#include "game/crash_sound_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/crash_model.hpp"
#include "core/crash_sound.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "core/tuning.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"

namespace wof::game {
namespace {

constexpr float kNearU = 1000.0f / kFeetPerU;
constexpr float kFarU = 5000.0f / kFeetPerU;
constexpr int kTimings = 3;
// The guards: the hits' click and tick limits (#408 decided 45 and 47), from 0.2 s on as the
// blasts', and the blasts' for a held note.
constexpr double kMaxStep = 0.90;
constexpr double kMaxLateStep = 0.35;
constexpr std::size_t kLateSamples = kRate / 5;
constexpr double kMostTopDb = -12.0;
constexpr double kMaxHeldDb = 8.0;
// How loud: a big bomber's within this of a 500 lb bomb's blast, a fighter's at least this under
// it.
constexpr double kBomberWithinDb = 1.5;
constexpr double kFighterUnderDb = 3.0;
constexpr double kMaxPercent = 1.5; // of a core, bombs and crashes at their busiest (decided 20)

struct Look {
    const char* id;
    const char* title;
    CrashLook look;
    float angle_deg;
};
constexpr std::array<Look, 3> kLooks{{{"steep", "STEEP, 75 DEGREES", CrashLook::Steep, 75.0f},
                                      {"middle", "MIDDLE, 35 DEGREES", CrashLook::Middle, 35.0f},
                                      {"shallow", "SHALLOW, 7 DEGREES", CrashLook::Shallow, 7.0f}}};
constexpr std::array<PlaneId, 4> kPlanes{PlaneId::Gladiator1, PlaneId::P51D, PlaneId::Mosquito6,
                                         PlaneId::He111B2};

std::string made_of(PlaneId plane) {
    const CrashPlane p = crash_plane(plane);
    return p.body == p.wings
               ? std::string(stuff_word(p.body))
               : std::string(stuff_word(p.body)) + ", " + stuff_word(p.wings) + " wings";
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

// One of `plane`'s crashes straight below you, from `height_u`, you still, until it has died away.
void one_below(Flight& f, PlaneId plane, float angle_deg) {
    f.bombs().crash(plane, angle_deg, 0.0f, 0.0f);
    do {
        f.tick();
    } while (!f.quiet());
    f.run_for(0.25);
}

Samples render_look(const Kit& kit, const SoundParams& p, PlaneId plane, float angle_deg) {
    Samples all;
    for (const HearMode mode : kModes) {
        for (const float height : {kNearU, kFarU}) {
            Flight f(kit, p, mode, height, 0.0f);
            f.run_for(0.1);
            one_below(f, plane, angle_deg);
            if (mode == HearMode::Arcade && height == kNearU) {
                one_below(f, plane, angle_deg);
            }
            const Samples s = f.take();
            all.insert(all.end(), s.begin(), s.end());
        }
    }
    return all;
}

// Your crash: at full throttle, your guns firing and another plane firing 300 u off, you go in
// 1.5 s on; the death screen look.death_wait_s after that. `leave_s`: left that long into it
// (negative: not).
Samples render_yours(const Kit& kit, const SoundParams& p, HearMode mode, float angle_deg,
                     double leave_s) {
    Flight f(kit, p, mode, 6.0f, kCruise, {true, true});
    f.engine();
    f.guns();
    f.another(300.0f);
    for (int t = 0; t < kSecond * 3 / 2; ++t) {
        f.tick(t < kSecond);
    }
    f.bombs().crash_you(angle_deg);
    // (your engine and your guns stop with your plane, as the game's own listeners stop them)
    f.stop_engine();
    f.stop_guns();
    const LookParams look;
    f.run_for(look.death_wait_s);
    f.hold(EffectsHold::Ending);
    if (leave_s >= 0.0) {
        f.run_for(leave_s);
        f.leave();
        f.run_for(0.6);
    } else {
        // (held, its time stands still: on until it has rung out)
        f.run_for(3.4);
    }
    return faded(f.take());
}

Samples render_collision(const Kit& kit, const SoundParams& p, HearMode mode, bool yours) {
    Flight f(kit, p, mode, 100.0f, kCruise, {true, true});
    f.engine();
    f.run_for(0.6);
    if (yours) {
        f.bombs().collide_you(PlaneId::Bf109E3);
    } else {
        f.bombs().collide(PlaneId::Spitfire1, PlaneId::Bf109E3, 240.0f, 180.0f, 0.0f);
    }
    f.run_for(3.0);
    return faded(f.take());
}

struct Busy {
    Samples samples;
    double lowest_db = 0.0;
    double limited_share = 0.0;
    double most_db = kSilentDb;
    std::int64_t cut = 0;
};
// Your guns held over a stick of 1,000 lb bombs at 500 ft, a collision by you and five planes
// coming down round you, all within three seconds.
Busy render_busy(const Kit& kit, const SoundParams& p, HearMode mode, bool limited) {
    Flight f(kit, p, mode, 500.0f / kFeetPerU, kCruise, {true, limited});
    f.engine();
    f.guns();
    f.run_for(0.4);
    for (int t = 0; t < 4 * kSecond; ++t) {
        if (t >= 30 && t < 138 && (t - 30) % 18 == 0) {
            f.bombs().drop(kit.rules, 1000.0f);
        }
        switch (t) {
        case 50:
            f.bombs().collide(PlaneId::P51D, PlaneId::Bf109G6, 80.0f, 60.0f, 2.0f);
            break;
        case 70:
            f.bombs().crash(PlaneId::He111B2, 60.0f, 60.0f, -80.0f);
            break;
        case 88:
            f.bombs().crash(PlaneId::P47D, 70.0f, 120.0f, 60.0f);
            break;
        case 104:
            f.bombs().crash(PlaneId::Bf109G6, 30.0f, -60.0f, 90.0f);
            break;
        case 120:
            f.bombs().crash(PlaneId::Mosquito6, 12.0f, 40.0f, 50.0f);
            break;
        case 140:
            f.bombs().crash(PlaneId::P51D, 65.0f, 90.0f, -40.0f);
            break;
        default:
            break;
        }
        f.tick(true);
    }
    f.run_out();
    Busy b;
    b.lowest_db = 20.0 * std::log10(f.limiter().lowest_q24() / 16'777'216.0);
    b.most_db = 20.0 * std::log10(std::max(1, f.most()) / 32768.0);
    b.cut = f.cut();
    const auto limited_frames = static_cast<double>(f.limiter().limited());
    b.samples = faded(f.take());
    b.limited_share = limited_frames / static_cast<double>(b.samples.size());
    return b;
}

// ---- Measures ----

// A plan played alone at its own loudness (the mixer's rate, one side).
Samples alone(const Kit& kit, const CrashPlan& plan) {
    CrashVoice v;
    v.start(&kit.crashes, plan);
    std::vector<std::int32_t> block(static_cast<std::size_t>(kMixChunk));
    Samples s;
    while (!v.done()) {
        v.render(block.data(), kMixChunk);
        for (const std::int32_t x : block) {
            s.push_back(static_cast<std::int16_t>(std::clamp(x, -32768, 32767)));
        }
    }
    return s;
}

// The loudest 125 ms of what's 1,000 ft below you in ARCADE, dBFS, the mean of four: a plane's
// crash, or (no plane) a 500 lb bomb's blast.
double heard_db(const Kit& kit, const SoundParams& p, const PlaneId* plane, float angle_deg) {
    Flight f(kit, p, HearMode::Arcade, kNearU, 0.0f);
    f.run_for(0.1);
    double all = 0.0;
    for (int k = 0; k < 4; ++k) {
        if (plane != nullptr) {
            f.bombs().crash(*plane, angle_deg, 0.0f, 0.0f);
        } else {
            f.in_variant(k);
            f.bombs().burst(kit.rules, 500.0f);
        }
        do {
            f.tick();
        } while (!f.quiet());
        const Samples s = f.take();
        all += loudest_125(s, 0, s.size()) / 4.0;
    }
    return all;
}

// `crashes` crashes (a third of each look) or blasts, and `rushes` rushes, all at once, out through
// the final limiter: a share of a core over their first two seconds, the fastest of kTimings.
double cost_percent(const Kit& kit, int crashes, int blasts, int rushes, bool limited) {
    constexpr int kTicks = 120;
    double best = 1e30;
    for (int run = 0; run < kTimings; ++run) {
        Mixer mixer(48, 8);
        VoiceParams v;
        v.muffle_hz = 900.0f;
        for (int c = 0; c < crashes; ++c) {
            CrashKind k;
            k.look = kLooks[static_cast<std::size_t>(c % 3)].look;
            k.angle_mdeg = 7'000;
            k.plane = crash_plane(kPlanes[static_cast<std::size_t>(c % 4)]);
            (void)mixer.play_crash(&kit.crashes, crash_plan(k, c, static_cast<std::uint32_t>(c)),
                                   v);
        }
        for (int r = 0; r < rushes; ++r) {
            PlayOptions how;
            how.from = r * kRate / 4;
            (void)mixer.play(kit.rush.data(), static_cast<int>(kit.rush.size()), v, how);
        }
        v.pitch = kBlastStep;
        const BlastTables::Sound& s = *kit.blasts.find(kBlastSizes - 1, 0);
        for (int b = 0; b < blasts; ++b) {
            (void)mixer.play(kit.blasts.at(s), s.length, v, {});
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int t = 0; t < kTicks; ++t) {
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

int save_crash_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    const Kit kit = make_kit(base, p);
    const Uint64 from = SDL_GetTicksNS();
    const CrashTables timed = build_crash_tables();
    numbers += "\ncrash tables (the game's, #409 step 2): " + std::to_string(timed.sounds.size()) +
               " layers, " + fixed(static_cast<double>(timed.samples.size()) * 2.0 / 1e6, 1) +
               " MB, built in " + fixed(static_cast<double>(SDL_GetTicksNS() - from) / 1e6, 0) +
               " ms\n";
    double mix_step = 0.0; // the most any of these steps between two samples, as it was mixed
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, const Samples& samples,
                          const std::string& more = {}) {
        mix_step = std::max(mix_step, biggest_step(samples));
        const SoundNumbers n = sound_numbers(samples);
        numbers += numbers_line(name, n, what) + more + "\n";
        result |= save_sound(folder, name, title, samples, n) ? 0 : 1;
    };

    // ---- Each look, of four planes ----
    for (const Look& look : kLooks) {
        for (const PlaneId plane : kPlanes) {
            const PlaneType& t = plane_type(plane);
            const std::string kg = std::to_string(crash_plane(plane).mass_kg);
            keep(std::string("crash-") + look.id + "-" + std::string(t.id),
                 upper(std::string(t.name)) + ", " + look.title,
                 std::string(look.id) + ", " + kg + " kg of " + made_of(plane) +
                     ": ARCADE, two 1,000 ft below you and one 5,000 ft; then SIMULATION, one of "
                     "each",
                 render_look(kit, p, plane, look.angle_deg));
        }
    }

    // ---- Yours ----
    for (const HearMode mode : kModes) {
        keep("crash-yours" + suffix(mode), "YOUR CRASH, STEEP  (" + mode_word(mode) + ")",
             mode_word(mode) +
                 ": your engine and guns, another plane firing 300 u off; you go in at "
                 "1.5 s; the death screen from 3 s, all but your crash fading",
             render_yours(kit, p, mode, 70.0f, -1.0));
    }
    keep("crash-yours-shallow", "YOUR CRASH, SHALLOW  (ARCADE)",
         "ARCADE: the same, but on your belly at 7 degrees",
         render_yours(kit, p, HearMode::Arcade, 7.0f, -1.0));
    keep("crash-yours-leaving", "YOUR CRASH, THE DEATH SCREEN LEFT EARLY  (ARCADE)",
         "ARCADE: the shallow one, the death screen left 0.4 s after it comes up",
         render_yours(kit, p, HearMode::Arcade, 7.0f, 0.4));

    // ---- In the air, and everything at once ----
    for (const HearMode mode : kModes) {
        keep("collision-yours" + suffix(mode),
             "YOU AND A BF 109E COLLIDE  (" + mode_word(mode) + ")",
             mode_word(mode) +
                 ": your engine at full throttle, and a Bf 109E into your Hurricane at "
                 "0.6 s",
             render_collision(kit, p, mode, true));
    }
    Samples others = render_collision(kit, p, HearMode::Arcade, false);
    const Samples others_sim = render_collision(kit, p, HearMode::Simulation, false);
    others.insert(others.end(), others_sim.begin(), others_sim.end());
    keep("collision-others", "TWO OTHERS COLLIDE, 300 U OFF  (ARCADE, THEN SIMULATION)",
         "a Spitfire I and a Bf 109E 300 u off, your engine at full throttle: ARCADE, then from "
         "3.6 s "
         "SIMULATION",
         others);
    double most_db = kSilentDb;
    for (const HearMode mode : kModes) {
        const Busy with = render_busy(kit, p, mode, true);
        const Busy without = render_busy(kit, p, mode, false);
        most_db = std::max(most_db, with.most_db);
        keep("crashes-busy" + suffix(mode), "BOMBS, GUNS AND CRASHES  (" + mode_word(mode) + ")",
             mode_word(mode) +
                 ": your guns held over six 1,000 lb bombs from 500 ft, a collision by "
                 "you and five planes coming down round you, through the final limiter",
             with.samples,
             "  turned down " + fixed(100.0 * with.limited_share, 1) + "% of the time, by " +
                 fixed(std::abs(with.lowest_db), 1) + " dB at most; without it " +
                 std::to_string(without.cut) + " samples cut flat");
    }

    // ---- Measures ----
    numbers += "\ncrash measures (each alone at its own loudness, the first of four variants; the "
               "steps, the top and the held note the worst of the four): how soon the energy left "
               "falls 20 dB, and where it lies\n  " +
               pad_to("look", 11) + pad_to("plane", 12) + pad_to("weight", 10) +
               pad_to("length", 9) + pad_to("peak", 13) + pad_to("loudest 125 ms", 16) +
               pad_to("told", 12) + pad_to("centre", 9) + pad_to("under 60", 10) +
               pad_to("60-250", 9) + pad_to("250-1k", 9) + pad_to("1-6k", 9) +
               pad_to("over 6 kHz", 12) + pad_to("step", 7) + pad_to("late", 7) + "a held note\n";
    double most_step = 0.0;
    double late_step = 0.0;
    double top_db = kSilentDb;
    double held_db = 0.0;
    double told_off = 0.0;
    const auto measure = [&](const char* id, const std::string& name, const CrashKind& k,
                             bool say) {
        double step = 0.0;
        double late = 0.0;
        double over = kSilentDb;
        double held = 0.0;
        double loud = 0.0;
        double told = 0.0;
        Samples first;
        for (int v = 0; v < 4; ++v) {
            const CrashPlan plan = crash_plan(k, v, static_cast<std::uint32_t>(100 + v));
            const Samples s = alone(kit, plan);
            step = std::max(step, biggest_step(s));
            late = std::max(late, biggest_step(s, kLateSamples));
            Samples led(4096, 0);
            led.insert(led.end(), s.begin(), s.end());
            over = std::max(over, band_share_db(led, 6000.0, kRate / 2.0 + 1.0));
            held = std::max(held, held_note_db(s, 0.02));
            loud += loudest_125(s, 0, s.size()) / 4.0;
            // (against a 500 lb bomb's blast, whose table's is at -16 dBFS)
            told += (20.0 * std::log10(plan.level / static_cast<double>(kUnity)) - 16.0) / 4.0;
            first = v == 0 ? s : first;
        }
        most_step = std::max(most_step, step);
        late_step = std::max(late_step, late);
        top_db = std::max(top_db, over);
        held_db = std::max(held_db, held);
        told_off = std::max(told_off, std::abs(told - loud));
        if (!say) {
            return;
        }
        const SoundNumbers n = sound_numbers(first);
        Samples led(4096, 0);
        led.insert(led.end(), first.begin(), first.end());
        const auto band = [&led](double low, double high, std::size_t width) {
            return pad_to(fixed(band_share_db(led, low, high), 1) + " dB", width);
        };
        numbers += "  " + pad_to(id, 11) + pad_to(name, 12) +
                   pad_to(std::to_string(k.plane.mass_kg) + " kg", 10) +
                   pad_to(fixed(static_cast<double>(first.size()) / kRate, 2) + " s", 9) +
                   pad_to(fixed(n.peak_db, 1) + " dBFS", 13) +
                   pad_to(fixed(loud, 1) + " dBFS", 16) + pad_to(fixed(told, 1) + " dBFS", 12) +
                   pad_to(fixed(n.centre_hz, 0) + " Hz", 9) + band(0.0, 60.0, 10) +
                   band(60.0, 250.0, 9) + band(250.0, 1000.0, 9) + band(1000.0, 6000.0, 9) +
                   pad_to(fixed(over, 1) + " dB", 12) + pad_to(fixed(100.0 * step, 0) + "%", 7) +
                   pad_to(fixed(100.0 * late, 0) + "%", 7) + fixed(held, 1) + " dB\n";
    };
    const auto kind = [](CrashLook look, float angle_deg, PlaneId plane) {
        CrashKind k;
        k.look = look;
        k.angle_mdeg = static_cast<std::int32_t>(std::lround(angle_deg * 1000.0f));
        k.plane = crash_plane(plane);
        k.other = crash_plane(PlaneId::Bf109E3);
        return k;
    };
    // (every plane there is held to the limits; the four shown are listed)
    for (const Look& look : kLooks) {
        for (int i = 0; i < kPlaneTypes; ++i) {
            const auto plane = static_cast<PlaneId>(i);
            const bool say = std::find(kPlanes.begin(), kPlanes.end(), plane) != kPlanes.end();
            measure(look.id, std::string(plane_type(plane).id),
                    kind(look.look, look.angle_deg, plane), say);
        }
    }
    for (const PlaneId plane : kPlanes) {
        measure("collision", std::string(plane_type(plane).id),
                kind(CrashLook::Collision, 0.0f, plane), true);
    }

    // ---- How loud ----
    Flight firing(kit, p, HearMode::Arcade, kNearU, kCruise);
    firing.guns();
    for (int t = 0; t < 2 * kSecond; ++t) {
        firing.tick(true);
    }
    const double guns_db = rms_db(firing.take(), samples_at(0.5), samples_at(1.5));
    const double bomb_db = heard_db(kit, p, nullptr, 0.0f);
    numbers += "\ncrashes' loudness in ARCADE (sound.crashes " + fixed(p.crashes, 2) +
               ", own_crash " + fixed(p.own_crash, 2) +
               "): the loudest 125 ms, the mean of four, 1,000 ft below you, against a 500 lb "
               "bomb's blast there, " +
               fixed(bomb_db, 1) + " dBFS\n";
    bool bomber_ok = true;
    bool fighter_ok = true;
    for (const Look& look : kLooks) {
        numbers += "  " + pad_to(look.id, 9);
        for (const PlaneId plane : kPlanes) {
            const double db = heard_db(kit, p, &plane, look.angle_deg) - bomb_db;
            if (look.look == CrashLook::Steep && plane == PlaneId::He111B2) {
                bomber_ok = std::abs(db) <= kBomberWithinDb;
            }
            fighter_ok = fighter_ok && ((plane != PlaneId::P51D && plane != PlaneId::Gladiator1) ||
                                        db <= -kFighterUnderDb);
            numbers += pad_to(std::string(plane_type(plane).id) + " " + signed_db(db), 22);
        }
        numbers += "\n";
    }
    numbers += "  yours, against your eight Brownings (" + fixed(guns_db, 1) +
               " dBFS), your engine in SIMULATION (-19.5) and the hits on you:";
    bool yours_ok = true;
    for (const Look& look : kLooks) {
        double least = 0.0;
        double most = kSilentDb;
        for (int i = 0; i < kPlaneTypes; ++i) {
            CrashKind k = kind(look.look, look.angle_deg, static_cast<PlaneId>(i));
            k.yours = true;
            double db = 0.0;
            for (int v = 0; v < 4; ++v) {
                const Samples s = alone(kit, crash_plan(k, v, static_cast<std::uint32_t>(v)));
                db += loudest_125(s, 0, s.size()) / 4.0;
            }
            db += 20.0 * std::log10(static_cast<double>(p.own_crash));
            least = std::min(least, db);
            most = std::max(most, db);
        }
        yours_ok = yours_ok && least > guns_db;
        numbers += std::string(look.look == CrashLook::Steep ? " " : "; ") + look.id + " " +
                   fixed(least, 1) + " to " + fixed(most, 1) + " dBFS by plane";
    }
    numbers += "\n";

    // ---- What they cost ----
    const double idle = cost_percent(kit, 0, 0, 0, false);
    const double crashes = cost_percent(kit, p.blast_voices, 0, 0, false) - idle;
    const double mixed =
        cost_percent(kit, p.blast_voices / 2, p.blast_voices / 2, p.whistle_voices, true) - idle;
    const double all = cost_percent(kit, p.blast_voices, 0, p.whistle_voices, true) - idle;
    numbers += "\ncrashes' cost (timed, this machine; over their first 2 s, less the mixer's own " +
               fixed(idle, 3) + "%): " + std::to_string(p.blast_voices) + " crashes " +
               fixed(crashes, 3) + "%; half of them blasts, with " +
               std::to_string(p.whistle_voices) + " rushes and the final limiter " +
               fixed(mixed, 3) + "%; all crashes, with those, " + fixed(all, 3) + "%\n";

    // ---- The guards ----
    const auto pass = [](bool ok) { return std::string(ok ? "pass" : "FAIL"); };
    const bool tick_ok = most_step <= kMaxStep && late_step <= kMaxLateStep &&
                         top_db <= kMostTopDb && mix_step <= kMaxLateStep;
    const bool dry_ok = held_db <= kMaxHeldDb;
    const bool mix_ok = most_db <= 20.0 * std::log10(kFinalCeiling / 32768.0) + 0.001;
    const bool told_ok = told_off <= 1.5;
    numbers += "crashes' guards (#409 step 2)\n";
    numbers += "  a big bomber's steep crash within " + fixed(kBomberWithinDb, 1) +
               " dB of a 500 lb bomb's blast as far off: " + pass(bomber_ok) + "\n";
    numbers += "  a fighter's at least " + fixed(kFighterUnderDb, 0) +
               " dB under it: " + pass(fighter_ok) + "\n";
    numbers += "  yours louder than your guns in every plane and look: " + pass(yours_ok) + "\n";
    numbers += "  no crash ticks, in any plane or look: none steps more than " +
               fixed(100.0 * kMaxStep, 0) + "% of its peak between two samples, or " +
               fixed(100.0 * kMaxLateStep, 0) +
               "% from 0.2 s on, and over 6 kHz each is at least " + fixed(-kMostTopDb, 0) +
               " dB under the whole; and none of the WAVs steps more than " +
               fixed(100.0 * kMaxLateStep, 0) + "% anywhere: " + pass(tick_ok) + " (the most " +
               fixed(100.0 * most_step, 0) + "%; " + fixed(100.0 * late_step, 0) + "%; " +
               fixed(-top_db, 1) + " dB; " + fixed(100.0 * mix_step, 0) + "%)\n";
    numbers += "  dry, no note held: no line stands more than " + fixed(kMaxHeldDb, 0) +
               " dB over those round it through one: " + pass(dry_ok) + " (the most " +
               fixed(held_db, 1) + " dB)\n";
    numbers += "  the loudness it's ranked by is what's heard, within 1.5 dB: " + pass(told_ok) +
               " (the furthest " + fixed(told_off, 1) + " dB)\n";
    numbers += "  the mix through the final limiter never passes its ceiling: " + pass(mix_ok) +
               " (the most " + fixed(most_db, 2) + " dBFS)\n";
    numbers += "  bombs and crashes at their busiest under " + fixed(kMaxPercent, 1) +
               "% of a core (timed, this machine): " + (all < kMaxPercent ? "pass" : "OVER") +
               " (" + fixed(all, 3) + "%)\n";
    if (!(bomber_ok && fighter_ok && yours_ok && tick_ok && dry_ok && told_ok && mix_ok)) {
        result = 1;
    }
    SDL_Log("crash sheet: bomber %s, fighter %s, yours %s, ticks %s, dry %s, told %s, final mix "
            "%.2f dBFS %s; %.3f%% of a core",
            bomber_ok ? "pass" : "FAIL", fighter_ok ? "pass" : "FAIL", yours_ok ? "pass" : "FAIL",
            tick_ok ? "pass" : "FAIL", dry_ok ? "pass" : "FAIL", told_ok ? "pass" : "FAIL", most_db,
            mix_ok ? "pass" : "FAIL", all);
    return result;
}

} // namespace wof::game
