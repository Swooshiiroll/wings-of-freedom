#include "game/balance_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/balance.hpp"
#include "core/damage.hpp"
#include "core/iso.hpp"
#include "core/loudness.hpp"
#include "core/sound_sheet.hpp"
#include "core/upgrades.hpp"
#include "core/wound_flight.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"
#include "game/sheet_scene.hpp"

namespace wof::game {
namespace {

// The limits (design/sound.md, Balance), dB, with what a measurement wanders by.
constexpr double kEnginesWithin = 0.5;
constexpr double kWander = 0.4;
constexpr double kHalfDb = -7.0;
constexpr double kHalfWithin = 1.5;
constexpr double kIdleDb = -26.0;
constexpr double kIdleWithin = 2.0;
constexpr double kHowlOver = 3.0;
constexpr double kGunsWithin = 3.0;
constexpr double kMostDb = -0.1;
constexpr double kMaxStep = 0.95;
constexpr double kMostMicros = 100.0; // of a frame, for both ceilings
constexpr double kMostSwing = 1.0;    // of a plane firing on, within a second
constexpr double kCameraWithin = 0.5;
constexpr double kCutWithin = 0.5; // of its own level, the nearest gun as the view cuts

// The planes a crowd is made of, in this order.
constexpr std::array<PlaneId, 8> kCrowd{PlaneId::Bf109E3, PlaneId::P40E, PlaneId::Fw190A8,
                                        PlaneId::A6M2,    PlaneId::P51B, PlaneId::Tempest5,
                                        PlaneId::Bf110C,  PlaneId::P26A};

double power(double db) {
    return std::pow(10.0, 0.1 * db);
}
double decibel(double p) {
    return 10.0 * std::log10(std::max(p, 1e-12));
}

// The quietest and the loudest of some, and whose each is.
struct Extreme {
    double low = 1e9;
    double high = -1e9;
    std::string lowest;
    std::string highest;

    void add(double v, const std::string& id) {
        if (v < low) {
            low = v;
            lowest = id;
        }
        if (v > high) {
            high = v;
            highest = id;
        }
    }
    [[nodiscard]] std::string says() const {
        return signed_db(low) + " (" + lowest + ") to " + signed_db(high) + " (" + highest + ")";
    }
};

// A little battle of its own: planes placed and flown by hand, never the game's. The first is you.
class Fight {
  public:
    explicit Fight(const Rules& rules) : rules_(rules) {}

    // A plane with those steps fitted, at `speed` of its top speed; its number.
    std::size_t add(PlaneId type, float x, float y, float throttle = 1.0f, int engine = 0,
                    int guns = 0, float speed = 1.0f) {
        Body b;
        b.type = static_cast<std::uint8_t>(type);
        b.fit = static_cast<std::int8_t>(rules_.fits.size());
        rules_.add_fit(
            Fit{type, outfit_with(FitPart::Guns, guns, outfit_with(FitPart::Engine, engine))});
        b.x = x;
        b.y = y;
        b.z = 100.0f;
        b.throttle = throttle;
        repair(b, plane_of(rules_, b).damage);
        b.speed_u_s = speed * top(b);
        world_.bodies.push_back(b);
        held_.push_back(0);
        return world_.bodies.size() - 1;
    }
    [[nodiscard]] Body& at(std::size_t i) { return world_.bodies[i]; }
    [[nodiscard]] float top(const Body& b) const {
        return plane_of(rules_, b).flight.max_level_u_s;
    }
    [[nodiscard]] float limit(const Body& b) const {
        return plane_of(rules_, b).flight.dive_limit_u_s;
    }
    // Its fixed guns, on each tick that says so.
    void fire(std::size_t body, bool firing) {
        if (!firing) {
            held_[body] = 0;
            return;
        }
        Body& b = world_.bodies[body];
        const int held = ++held_[body];
        const GunFit fit = gun_fit_of(plane_of(rules_, b));
        for (int s = 0; s < fit.count; ++s) {
            const auto k = static_cast<std::size_t>(s);
            if (!fit.slot[k].gunner) {
                const std::int32_t rpm = fit.slot[k].rpm * fit.slot[k].guns;
                b.loadout.guns[k].fired +=
                    static_cast<int>(rounds_by_tick(rpm, held - 1) - rounds_by_tick(rpm, held - 2));
            }
        }
    }
    // Shot down with a good engine, at its dive limit.
    void fall(std::size_t body) {
        Body& b = world_.bodies[body];
        b.engine_on = false;
        b.damage.going_down = true;
        b.damage.fall = Fall::Pilot;
        b.damage.course_deg = b.heading_deg;
        b.damage.dive_deg = -45.0f;
        b.speed_u_s = limit(b);
    }
    // Which plane the view follows.
    void watch(std::size_t eye) noexcept { eye_ = eye; }

    // `seconds` of it as `scene` hears it, `step` before each tick.
    template <typename Step>
    void hear(HeardScene& scene, HearMode mode, double seconds, Step step) {
        const auto ticks = static_cast<int>(std::lround(seconds * kSecond));
        for (int t = 0; t < ticks; ++t) {
            const std::vector<Body> before = world_.bodies;
            world_.events.clear();
            ++world_.tick;
            step(t);
            const Body& eye = world_.bodies[eye_];
            Listener l;
            l.you = 0;
            l.eye = static_cast<int>(eye_);
            l.xf = make_view(to_screen(eye.x, eye.y, eye.z), eye.z, 600.0f, 0.25f, 640, 360);
            l.view_w = 640.0f;
            l.mode = mode;
            scene.tick(world_, before, rules_, l, static_cast<std::uint32_t>(world_.tick));
        }
    }
    void hear(HeardScene& scene, HearMode mode, double seconds) {
        hear(scene, mode, seconds, [](int) {});
    }

  private:
    Rules rules_;
    World world_;
    std::vector<int> held_;
    std::size_t eye_ = 0;
};

float seconds_of(int tick) {
    return static_cast<float>(tick) / static_cast<float>(kSecond);
}

// The last `seconds` of a scene, both sides.
double loud(const HeardScene& s, double seconds) {
    const Samples& all = s.stereo();
    const std::size_t n = std::min(all.size(), 2 * samples_at(seconds));
    return loudness_stereo_lufs(std::span(all).subspan(all.size() - n));
}

// What's measured: each on a scene of its own, no wounds.
struct Bench {
    const SceneTables& t;
    const SoundParams& p;

    [[nodiscard]] HeardScene scene(HearMode mode, bool before) const {
        return HeardScene(t, p, mode, HeardScene::How{false, before});
    }
    // Your own engine, steady, over some takes (each another place, so another noise).
    [[nodiscard]] double own(PlaneId plane, int step, float throttle, HearMode mode,
                             bool before = false, int takes = 2) const {
        double sum = 0.0;
        for (int k = 0; k < takes; ++k) {
            Fight f(t.kit.rules);
            f.add(plane, 0.0f, 0.0f, throttle, step);
            HeardScene s(t, p, mode, HeardScene::How{false, before, static_cast<std::uint32_t>(k)});
            f.hear(s, mode, 3.0);
            sum += power(loud(s, 2.0));
        }
        return decibel(sum / takes);
    }
    // Others all round you at `away`, your own engine stopped, steady.
    [[nodiscard]] double others(int n, float away, HearMode mode, bool before = false) const {
        Fight f(t.kit.rules);
        f.at(f.add(PlaneId::Hurricane1, 0.0f, 0.0f)).engine_on = false;
        for (int k = 0; k < n; ++k) {
            const float a = 6.2832f * static_cast<float>(k) / static_cast<float>(n);
            f.add(kCrowd[static_cast<std::size_t>(k) % kCrowd.size()], away * std::sin(a),
                  away * std::cos(a));
        }
        HeardScene s = scene(mode, before);
        f.hear(s, mode, 4.0);
        return loud(s, 2.5);
    }
    // The same many firing, engines off: Hurricane Is all on one tick, or, as a fight has it, a mix
    // of planes each on its own (`apart`).
    [[nodiscard]] double firing(int n, float away, bool apart, bool before = false) const {
        Fight f(t.kit.rules);
        f.at(f.add(PlaneId::Hurricane1, 0.0f, 0.0f)).engine_on = false;
        for (int k = 0; k < n; ++k) {
            const float a = 6.2832f * static_cast<float>(k) / static_cast<float>(n);
            const PlaneId plane = apart && k > 0
                                      ? kCrowd[static_cast<std::size_t>(k) % kCrowd.size()]
                                      : PlaneId::Hurricane1;
            f.at(f.add(plane, away * std::sin(a), away * std::cos(a))).engine_on = false;
        }
        HeardScene s = scene(HearMode::Arcade, before);
        f.hear(s, HearMode::Arcade, 5.0, [&](int tick) {
            for (int k = 1; k <= n; ++k) {
                f.fire(static_cast<std::size_t>(k), !apart || tick >= (k * 7) % 41);
            }
        });
        return loud(s, 3.5);
    }
    // How far a plane firing on is turned up or down within a second, dB, as `n` others beside it
    // fire bursts of 0.8 s every 1.8 s or so.
    [[nodiscard]] double swing(int n) const {
        Rules rules;
        std::vector<Body> bodies(static_cast<std::size_t>(n) + 2);
        for (std::size_t i = 0; i < bodies.size(); ++i) {
            bodies[i].type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
            bodies[i].x = 20.0f * static_cast<float>(i);
            repair(bodies[i], plane_of(rules, bodies[i]).damage);
        }
        OtherGuns guns;
        std::vector<GunVoiceAction> out;
        std::vector<double> level;
        Listener l;
        l.you = 0;
        l.eye = 0;
        l.view_w = 640.0f;
        for (int tick = 1; tick < 30 * kSecond; ++tick) {
            for (int k = 1; k <= n + 1; ++k) {
                const bool fires = k == 1 || (tick + 37 * k) % (108 + 5 * (k % 3)) < 48;
                for (GunState& g : bodies[static_cast<std::size_t>(k)].loadout.guns) {
                    g.fired += fires ? tick % 2 : 0;
                }
            }
            out.clear();
            guns.plan(GunScene{bodies, bodies, {}}, rules, l, p,
                      GunClocks::world(static_cast<std::uint32_t>(tick)), true, 40, false, out);
            for (const OtherGuns::Voice& v : guns.voices()) {
                if (v.on && v.body == 1 && tick > 5 * kSecond) {
                    level.push_back(20.0 * std::log10(static_cast<double>(v.sent.trim)));
                }
            }
        }
        double worst = 0.0;
        for (std::size_t i = 0; i + kSecond <= level.size(); ++i) {
            const auto [lo, hi] =
                std::minmax_element(level.begin() + static_cast<std::ptrdiff_t>(i),
                                    level.begin() + static_cast<std::ptrdiff_t>(i) + kSecond);
            worst = std::max(worst, *hi - *lo);
        }
        return worst;
    }
    // How far from its level the gun nearest a teammate is, dB, `after` ticks on from the view
    // cutting to them from your cockpit, six planes firing round you till then as it fires far off.
    [[nodiscard]] double after_cut(int after) const {
        Rules rules;
        std::vector<Body> bodies(9);
        for (std::size_t i = 0; i < bodies.size(); ++i) {
            bodies[i].type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
            bodies[i].x = i < 7 ? 20.0f * static_cast<float>(i) : 1'500.0f;
            repair(bodies[i], plane_of(rules, bodies[i]).damage);
        }
        bodies[8].x += 60.0f; // beside the teammate, 7
        OtherGuns guns;
        std::vector<GunVoiceAction> out;
        Listener l;
        l.you = 0;
        l.eye = 0;
        l.view_w = 640.0f;
        const auto run = [&](int from, int ticks) {
            for (int tick = from; tick < from + ticks; ++tick) {
                for (std::size_t k = 1; k < bodies.size(); ++k) {
                    for (GunState& g : bodies[k].loadout.guns) {
                        g.fired += k == 7 ? 0 : tick % 2;
                    }
                }
                out.clear();
                guns.plan(GunScene{bodies, bodies, {}}, rules, l, p,
                          GunClocks::world(static_cast<std::uint32_t>(tick)), true, 40, false, out);
            }
        };
        const auto level = [&] {
            for (const OtherGuns::Voice& v : guns.voices()) {
                if (v.on && v.body == 8) {
                    return 20.0 * std::log10(static_cast<double>(v.sent.trim));
                }
            }
            return kSilentLufs;
        };
        run(1, 600);
        bodies[0].outcome = Outcome::Crashed;
        l.eye = 7;
        run(601, after);
        const double now = level();
        run(601 + after, 1'800);
        return now - level();
    }
    // Another right beside you, your own engine stopped: level, at its dive limit, or falling.
    enum class Beside : std::uint8_t { Level, Diving, Howling };
    [[nodiscard]] double beside(PlaneId plane, Beside how, HearMode mode) const {
        Fight f(t.kit.rules);
        f.at(f.add(PlaneId::Hurricane1, 0.0f, 0.0f)).engine_on = false;
        const std::size_t b = f.add(plane, 1.0f, 1.0f);
        if (how == Beside::Diving) {
            f.at(b).speed_u_s = f.limit(f.at(b));
        } else if (how == Beside::Howling) {
            f.fall(b);
        }
        f.at(0).speed_u_s = f.at(b).speed_u_s; // (so next to no Doppler)
        HeardScene s = scene(mode, false);
        f.hear(s, mode, 4.0);
        return loud(s, 2.0);
    }
};

// A plane's fit of fixed guns through its voice, in one of the mixes: how loud its bursts seem,
// over six starts of its barrels.
double fit_loud(const GunTableSet& guns, const GunFit& fit, GunHeard how, const SoundParams& p) {
    std::array<GunSlotPlay, kMaxGunSlots> slots =
        how == GunHeard::Outside
            ? outside_slots(fit)
            : own_slots(fit, how == GunHeard::Cockpit ? HearMode::Simulation : HearMode::Arcade, p);
    for (int s = 0; s < fit.count; ++s) {
        const auto k = static_cast<std::size_t>(s);
        const int at = find_gun_table(guns.keys, fit.slot[k].type, fit.slot[k].rpm);
        slots[k].tables =
            at >= 0 && !fit.slot[k].gunner ? &guns.tables[static_cast<std::size_t>(at)] : nullptr;
    }
    constexpr int kStarts = 6;
    double sum = 0.0;
    for (int k = 0; k < kStarts; ++k) {
        Samples o = render_gun_voice(
            slots, fit.count, "level-" + std::to_string(k), kGunFitSamples, kGunFitSamples, true,
            how == GunHeard::Outside ? outside_gun_params(p) : gun_params_of(p));
        o.resize(static_cast<std::size_t>(kGunFitSamples));
        sum += power(shots_lufs(o));
    }
    return decibel(sum / kStarts);
}

// One flight to hear it by, in parts, one after another: as it is, or as it was.
struct Recording {
    bool before = false;
    Samples mono;
    Samples both;
    double lowest = 1.0; // the final limiter's
    int most = 0;
    std::int64_t cut = 0;

    // A scene's sound from `from` seconds in, onto the end.
    void part(HeardScene& s, double from = 0.0) {
        most = std::max(most, s.most());
        cut += s.cut();
        lowest = std::min(lowest, s.limiter().lowest_q24() / 16'777'216.0);
        Samples one = s.take();
        one.erase(one.begin(), one.begin() + static_cast<std::ptrdiff_t>(samples_at(from)));
        fade_ends(one);
        mono.insert(mono.end(), one.begin(), one.end());
        both.insert(both.end(),
                    s.stereo().begin() + static_cast<std::ptrdiff_t>(2 * samples_at(from)),
                    s.stereo().end());
    }
    // Its loudest 0.4 s, both sides: what startles.
    [[nodiscard]] double loudest() const {
        const std::size_t window = 2 * samples_at(0.4);
        double most_lufs = kSilentLufs;
        for (std::size_t at = 0; at + window <= both.size(); at += 2 * samples_at(0.1)) {
            most_lufs =
                std::max(most_lufs, loudness_stereo_lufs(std::span(both).subspan(at, window)));
        }
        return most_lufs;
    }
};

} // namespace

int save_balance_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    SceneTables t{make_kit(base, p), {}, build_hit_tables(gun_params_of(p).level_spread), {}};
    load_engines(base, t.engines);
    const Bench bench{t, p};
    numbers += "\nthe balance (#455), by loudness: LUFS, K-weighted (BS.1770), both sides\n";
    const auto guard = [&](const std::string& what, bool held) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: the balance's limit failed: %s", what.c_str());
            result = 1;
        }
    };

    // ---- Every engine, every step, as yours ----
    std::array<double, 2> merlin{};
    std::array<Extreme, 2> now;
    std::array<Extreme, 2> then;
    Extreme half;
    Extreme idle;
    for (const HearMode mode : kModes) {
        const auto m = static_cast<std::size_t>(mode == HearMode::Simulation ? 1 : 0);
        merlin[m] = bench.own(PlaneId::Hurricane1, 0, 1.0f, mode, false, 4);
        std::vector<std::pair<EngineSound, PlaneId>> done;
        for (const EngineEntry& e : engine_entries()) {
            const EngineSound sound = engine_sound(e.plane, outfit_with(FitPart::Engine, e.step));
            const std::pair<EngineSound, PlaneId> it{sound, e.plane};
            if (std::find(done.begin(), done.end(), it) != done.end()) {
                continue; // a boost's: the same engine
            }
            done.push_back(it);
            const std::string id =
                std::string(plane_type(e.plane).id) + "-" + std::to_string(e.step);
            const double full = bench.own(e.plane, e.step, 1.0f, mode, false, 3);
            now[m].add(full - merlin[m], id);
            then[m].add(bench.own(e.plane, e.step, 1.0f, mode, true, 1) - merlin[m], id);
            if (m == 0 && !t.engines.recipes.on_model(sound)) {
                half.add(bench.own(e.plane, e.step, 0.5f, mode, false, 1) - full, id);
                idle.add(bench.own(e.plane, e.step, 0.0f, mode, false, 1) - full, id);
            }
        }
        numbers += "  " + mode_word(mode) + ": your Merlin at full throttle " +
                   fixed(merlin[m], 1) + "; every plane and engine step against it " +
                   now[m].says() + "; before, " + then[m].says() + "\n";
    }
    numbers +=
        "  the recipes throttled back: at half " + half.says() + ", at idle " + idle.says() + "\n";
    guard("every engine within " + fixed(kEnginesWithin, 1) + " dB of the Merlin, as yours",
          std::min(now[0].low, now[1].low) > -kEnginesWithin - kWander &&
              std::max(now[0].high, now[1].high) < kEnginesWithin + kWander);
    guard("the recipes fall as the model does: 7 dB at half throttle, 26 at idle",
          half.low > kHalfDb - kHalfWithin && half.high < kHalfDb + kHalfWithin &&
              idle.low > kIdleDb - kIdleWithin && idle.high < kIdleDb + kIdleWithin);

    // ---- Another right beside you: level, at its dive limit, and falling ----
    for (const HearMode mode : kModes) {
        const double own = merlin[mode == HearMode::Simulation ? 1 : 0];
        Extreme level;
        Extreme diving;
        Extreme howling;
        for (int i = 0; i < kPlaneTypes; ++i) {
            const auto plane = static_cast<PlaneId>(i);
            const std::string id(plane_type(plane).id);
            level.add(bench.beside(plane, Bench::Beside::Level, mode) - own, id);
            diving.add(bench.beside(plane, Bench::Beside::Diving, mode) - own, id);
            howling.add(bench.beside(plane, Bench::Beside::Howling, mode) - own, id);
        }
        numbers += "  " + mode_word(mode) +
                   ", another right beside you against your own: " + level.says() +
                   "; at its dive limit " + diving.says() + "; falling, howling " + howling.says() +
                   "\n";
        guard("one plane beside you no louder than your own engine, its dive included",
              std::max(level.high, diving.high) < kEnginesWithin + kWander);
        guard("and howling down, up to 3 dB over it", howling.high < kHowlOver + kWander);
    }

    // ---- A crowd ----
    constexpr std::array<int, 8> kMany{1, 2, 3, 4, 6, 8, 12, 16};
    for (const HearMode mode : kModes) {
        const double one = bench.others(1, 1.0f, mode);
        for (const float away : {1.0f, 150.0f}) {
            double most = -1e9;
            std::string line = "  " + mode_word(mode) + ", others " + fixed(away, 0) + " u off:";
            for (const int n : kMany) {
                const double v = bench.others(n, away, mode);
                most = std::max(most, v);
                line += " " + std::to_string(n) + " " + fixed(v, 1) + ",";
            }
            numbers += line + " before: 1 " + fixed(bench.others(1, away, mode, true), 1) + ", 8 " +
                       fixed(bench.others(8, away, mode, true), 1) + "\n";
            guard("all of them never more than " +
                      fixed(static_cast<double>(p.engine_crowd_db), 0) +
                      " dB over one close by: " + signed_db(most - one),
                  most - one < static_cast<double>(p.engine_crowd_db) + kWander);
        }
    }
    {
        const double one = bench.firing(1, 1.0f, true);
        double most = -1e9;
        std::string line = "  others firing right by you:";
        for (const int n : kMany) {
            const double v = bench.firing(n, 1.0f, true);
            most = std::max(most, v);
            line += " " + std::to_string(n) + " " + fixed(v, 1) + ",";
        }
        // (The same guns all pressed on one tick land their first rounds together, and add up to
        // more than so many apart; no fight does that.)
        numbers += line + " before: 8 " + fixed(bench.firing(8, 1.0f, true, true), 1) +
                   "; eight of the same all from one tick " +
                   fixed(bench.firing(8, 1.0f, false), 1) + "\n";
        guard("their guns never more than " + fixed(static_cast<double>(p.gun_crowd_db), 0) +
                  " dB over one's: " + signed_db(most - one),
              most - one < static_cast<double>(p.gun_crowd_db) + kWander);
    }

    // ---- Every fit of guns ----
    constexpr std::array<GunHeard, 3> kHeard{GunHeard::Close, GunHeard::Cockpit, GunHeard::Outside};
    constexpr std::array<const char*, 3> kHeardWords{"yours in ARCADE", "yours in SIMULATION",
                                                     "another plane's"};
    const auto fit_of = [](PlaneId plane, int step) {
        return gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, step)));
    };
    const GunLevel* eight = gun_level(PlaneId::Hurricane1, 0);
    std::array<double, 3> brownings{};
    for (std::size_t h = 0; h < kHeard.size(); ++h) {
        brownings[h] = fit_loud(t.kit.guns, fit_of(PlaneId::Hurricane1, 0), kHeard[h], p);
    }
    std::array<Extreme, 3> raw;
    std::array<Extreme, 3> balanced;
    double off = 0.0;
    std::string rows;
    std::vector<std::pair<GunFit, std::array<double, 3>>> known; // (many fly the same guns)
    for (const GunLevel& g : gun_levels()) {
        const GunFit fit = fit_of(g.plane, g.step);
        auto it =
            std::find_if(known.begin(), known.end(), [&](const auto& k) { return k.first == fit; });
        if (it == known.end()) {
            std::array<double, 3> l{};
            for (std::size_t h = 0; h < kHeard.size(); ++h) {
                l[h] = fit_loud(t.kit.guns, fit, kHeard[h], p) - brownings[h];
            }
            known.emplace_back(fit, l);
            it = known.end() - 1;
        }
        const std::string id = std::string(plane_type(g.plane).id) + "-" + std::to_string(g.step);
        const std::array<float, 3> table{g.close, g.cockpit, g.outside};
        rows += "    " + pad_to(id, 16) + pad_to(std::to_string(g.power_kw) + " kW", 10);
        for (std::size_t h = 0; h < kHeard.size(); ++h) {
            const double v = it->second[h];
            const auto trim = static_cast<double>(gun_trim(&g, kHeard[h], p));
            raw[h].add(v, id);
            balanced[h].add(v + 20.0 * std::log10(trim), id);
            off = std::max(off, std::abs(v - static_cast<double>(table[h])));
            rows += fixed(v, 1) + (h < 2 ? "f, " : "f\n");
        }
    }
    for (std::size_t h = 0; h < kHeard.size(); ++h) {
        numbers += "  guns, " + std::string(kHeardWords[h]) +
                   ", every fit against the eight Brownings: " + balanced[h].says() + "; before, " +
                   raw[h].says() + "\n";
        guard("every fit within about " + fixed(kGunsWithin, 0) + " dB",
              balanced[h].high - balanced[h].low < kGunsWithin + kWander);
    }
    guard("the eight Brownings exactly as they were",
          gun_trim(eight, GunHeard::Close, p) == 1.0f &&
              gun_trim(eight, GunHeard::Cockpit, p) == 1.0f &&
              gun_trim(eight, GunHeard::Outside, p) == 1.0f);
    guard("core/balance's table of fits is what they measure: " + fixed(off, 2) + " dB off at most",
          off < kWander);
    numbers +=
        "  each fit as measured (core/balance.cpp's rows: close, cockpit, outside):\n" + rows;

    // ---- Dives: nothing cut flat ----
    std::int64_t cut = 0;
    std::int64_t cut_before = 0;
    int cutters = 0;
    for (const EngineEntry& e : engine_entries()) {
        for (const bool before : {false, true}) {
            Fight f(t.kit.rules);
            f.add(e.plane, 0.0f, 0.0f, 1.0f, e.step);
            const float top = f.top(f.at(0));
            const float limit = f.limit(f.at(0));
            HeardScene s = bench.scene(HearMode::Simulation, before);
            f.hear(s, HearMode::Simulation, 3.0, [&](int tick) {
                f.at(0).speed_u_s = top + (limit - top) * std::min(1.0f, seconds_of(tick) / 2.0f);
            });
            (before ? cut_before : cut) += s.cut();
            cutters += before && s.cut() > 0 ? 1 : 0;
        }
    }
    numbers += "  every plane and step dived to its limit: " + std::to_string(cutters) +
               " cut flat inside before (" + std::to_string(cut_before) + " samples)\n";
    guard("no whole engine cut flat inside, in any dive: " + std::to_string(cut), cut == 0);

    // From your cockpit to the camera on a teammate, and what the others are from there.
    for (const HearMode mode : kModes) {
        const auto watching = [&](bool beside) {
            Fight f(t.kit.rules);
            f.at(f.add(PlaneId::Hurricane1, 0.0f, 0.0f)).outcome = Outcome::Crashed;
            f.watch(f.add(PlaneId::Hurricane1, 500.0f, 0.0f));
            if (beside) {
                f.at(1).engine_on = false; // (the other alone)
                f.add(PlaneId::Hurricane1, 501.0f, 1.0f);
            }
            HeardScene s = bench.scene(mode, false);
            f.hear(s, mode, 3.0);
            return loud(s, 2.0) - merlin[mode == HearMode::Simulation ? 1 : 0];
        };
        const double ridden = watching(false);
        numbers +=
            "  " + mode_word(mode) +
            ", from your cockpit to the camera on a teammate: " + signed_db(ridden) +
            "; one right beside it from there " + signed_db(watching(true)) +
            ", from your cockpit " +
            signed_db(bench.others(1, 1.0f, mode) - merlin[mode == HearMode::Simulation ? 1 : 0]) +
            "\n";
        guard("no jump from your cockpit to a teammate", std::abs(ridden) < kCameraWithin);
    }

    // Pumping: one plane firing on among others' short bursts, out of step.
    {
        double worst = 0.0;
        std::string line = "  a plane firing on as others fire bursts of 0.8 s, out of step:";
        for (const int others : {1, 3, 7}) {
            const double swing = bench.swing(others);
            worst = std::max(worst, swing);
            line += " " + std::to_string(others) + " others " + fixed(swing, 1) + " dB,";
        }
        numbers += line + " at most, within a second\n";
        guard("its level isn't pulled up and down", worst < kMostSwing);
        const double at_once = bench.after_cut(2);
        numbers +=
            "  a gun far off, held down, that's the nearest once the view cuts to a teammate: " +
            signed_db(at_once) + " from its level at once, " + signed_db(bench.after_cut(60)) +
            " after 1 s\n";
        guard("a gun is at its level as the view cuts", std::abs(at_once) < kCutWithin);
    }

    // What a ceiling costs.
    {
        constexpr int kTimes = 2000;
        std::array<CrowdOne, 16> crowd{};
        float sink = 0.0f;
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int k = 0; k < kTimes; ++k) {
            for (std::size_t i = 0; i < crowd.size(); ++i) {
                crowd[i].power = 0.05f * static_cast<float>(i + 1) + 1e-4f * static_cast<float>(k);
            }
            crowd_ceiling(crowd, 3.0f);
            sink += crowd[3].gain;
        }
        const double micros = 1e6 * static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                              static_cast<double>(SDL_GetPerformanceFrequency()) / kTimes;
        numbers += "  a ceiling on 16 planes costs " + fixed(micros, 1) + " us a frame\n";
        guard("next to nothing", 2.0 * micros < kMostMicros && sink > 0.0f);
    }

    // ---- To hear it by ----
    double step = 0.0;
    int most = 0;
    std::int64_t cut_heard = 0;
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, const auto& render) {
        for (const bool before : {true, false}) {
            Recording take;
            take.before = before;
            render(take);
            const SoundNumbers n = sound_numbers(take.mono);
            if (!before) {
                step = std::max(step, biggest_step(take.mono));
                most = std::max(most, take.most);
                cut_heard += take.cut;
            }
            const std::string id = "balance-" + name + (before ? "-before" : "");
            numbers += numbers_line(id, n, std::string_view(what)) + "  loudness " +
                       fixed(loudness_stereo_lufs(take.both), 1) + " LUFS, its loudest moment " +
                       fixed(take.loudest(), 1) + "; turned down by " +
                       fixed(std::abs(20.0 * std::log10(take.lowest)), 1) + " dB at most\n";
            if (!save_sound(folder, id, title + (before ? "  (BEFORE)" : ""), take.mono, n)) {
                result = 1;
            }
        }
    };
    // Every family in turn, on its first plane.
    const auto families = [&](Recording& take, float throttle) {
        for (int k = 0; k < kEngineFamilies; ++k) {
            const auto all = engine_entries();
            const auto e = std::find_if(all.begin(), all.end(), [k](const EngineEntry& x) {
                return static_cast<int>(x.sound.family) == k;
            });
            if (e != all.end()) {
                Fight f(t.kit.rules);
                f.add(e->plane, 0.0f, 0.0f, throttle, e->step);
                HeardScene s = bench.scene(HearMode::Arcade, take.before);
                f.hear(s, HearMode::Arcade, 2.0);
                take.part(s, 0.5);
            }
        }
    };
    keep("engines", "EVERY ENGINE FAMILY, YOURS, AT FULL THROTTLE",
         "ARCADE: 1.5 s of each of the 24 families, on the first plane that has it",
         [&](Recording& take) { families(take, 1.0f); });
    keep("engines-half", "EVERY ENGINE FAMILY, YOURS, AT HALF THROTTLE",
         "ARCADE: 1.5 s of each of the 24 families, on the first plane that has it",
         [&](Recording& take) { families(take, 0.5f); });
    keep("throttle", "THE THROTTLE CLOSED AND OPENED: AN ALLISON, THEN A MERLIN",
         "ARCADE: 7 s each: full, closed over 1.2 s, opened again", [&](Recording& take) {
             for (const PlaneId plane : {PlaneId::P40E, PlaneId::Spitfire1}) {
                 Fight f(t.kit.rules);
                 f.add(plane, 0.0f, 0.0f, 1.0f, 0, 0, 0.5f);
                 HeardScene s = bench.scene(HearMode::Arcade, take.before);
                 f.hear(s, HearMode::Arcade, 7.0, [&](int tick) {
                     const float at = seconds_of(tick);
                     const float open = at < 3.5f ? 1.0f - (at - 1.5f) / 1.2f : (at - 3.8f) / 1.2f;
                     f.at(0).throttle = std::clamp(open, 0.0f, 1.0f);
                 });
                 take.part(s);
             }
         });
    for (const HearMode mode : kModes) {
        const std::string in = "  (" + mode_word(mode) + ")";
        const std::string at = mode_word(mode) + ": ";
        keep("passes" + suffix(mode), "ONE PLANE PAST YOU, THEN FOUR, THEN EIGHT" + in,
             at + "your Hurricane I, and others coming past it", [&](Recording& take) {
                 for (const std::size_t n : {std::size_t{1}, std::size_t{4}, std::size_t{8}}) {
                     Fight f(t.kit.rules);
                     f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
                     for (std::size_t k = 0; k < n; ++k) {
                         const float aside = 15.0f + 14.0f * static_cast<float>(k);
                         f.add(kCrowd[k], k % 2 == 0 ? aside : -aside, 0.0f);
                     }
                     HeardScene s = bench.scene(mode, take.before);
                     f.hear(s, mode, 5.0, [&](int tick) {
                         constexpr float kFaster = 200.0f; // u/s
                         const float since = seconds_of(tick) - 2.5f;
                         for (std::size_t k = 1; k <= n; ++k) {
                             Body& b = f.at(k);
                             b.speed_u_s = f.at(0).speed_u_s + kFaster;
                             b.y = kFaster * (since - 0.08f * static_cast<float>(k - 1));
                         }
                     });
                     take.part(s);
                 }
             });
        keep("arriving" + suffix(mode), "A FIGHT ARRIVING" + in,
             at + "planes joining your Hurricane I one by one, a new one every 1.5 s, to eight",
             [&](Recording& take) {
                 Fight f(t.kit.rules);
                 f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
                 for (const PlaneId plane : kCrowd) {
                     f.add(plane, 0.0f, 5000.0f);
                 }
                 HeardScene s = bench.scene(mode, take.before);
                 f.hear(s, mode, 15.0, [&](int tick) {
                     for (std::size_t k = 1; k <= kCrowd.size(); ++k) {
                         const float here = seconds_of(tick) - 1.5f * static_cast<float>(k - 1);
                         const float far = std::max(0.0f, 1.0f - here / 2.0f);
                         const float aside = 30.0f + 12.0f * static_cast<float>(k);
                         Body& b = f.at(k);
                         b.speed_u_s = f.at(0).speed_u_s;
                         b.x = k % 2 == 0 ? aside : -aside;
                         b.y = std::min(5'900.0f, 20.0f + 3'000.0f * far * far);
                     }
                 });
                 take.part(s);
             });
    }
    struct Fitted {
        PlaneId plane;
        int step;
    };
    constexpr std::array<Fitted, 11> kFits{{{PlaneId::A5M4, 0},
                                            {PlaneId::He51B, 1},
                                            {PlaneId::Gladiator1, 0},
                                            {PlaneId::Hurricane1, 0},
                                            {PlaneId::A6M2, 0},
                                            {PlaneId::P40E, 0},
                                            {PlaneId::Ju87D, 3},
                                            {PlaneId::Spitfire5b, 0},
                                            {PlaneId::P47D, 0},
                                            {PlaneId::Beaufighter1, 0},
                                            {PlaneId::F22A, 0}}};
    keep("guns", "GUNS, FROM THE LIGHTEST FIT TO THE HEAVIEST",
         "ARCADE, yours, 1.3 s of each: the A5M4, He 51B, Gladiator, Hurricane I (the eight "
         "Brownings), A6M2, P-40E, the Ju 87D's two BK 37s, Spitfire V, P-47D, Beaufighter, F-22A",
         [&](Recording& take) {
             for (const Fitted& g : kFits) {
                 Fight f(t.kit.rules);
                 f.at(f.add(g.plane, 0.0f, 0.0f, 1.0f, 0, g.step)).engine_on = false;
                 HeardScene s = bench.scene(HearMode::Arcade, take.before);
                 f.hear(s, HearMode::Arcade, 1.9, [&](int tick) { f.fire(0, tick < 78); });
                 take.part(s);
             }
         });
    keep("other-guns", "ONE PLANE FIRING NEAR YOU, THEN FOUR",
         "ARCADE: over your own engine, 60 to 150 u off, bursts of 2 s", [&](Recording& take) {
             for (const std::size_t n : {std::size_t{1}, std::size_t{4}}) {
                 Fight f(t.kit.rules);
                 f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
                 for (std::size_t k = 0; k < n; ++k) {
                     const float aside = 60.0f + 30.0f * static_cast<float>(k);
                     f.at(f.add(kCrowd[k], k % 2 == 0 ? aside : -aside, 20.0f)).speed_u_s =
                         f.at(0).speed_u_s;
                 }
                 HeardScene s = bench.scene(HearMode::Arcade, take.before);
                 f.hear(s, HearMode::Arcade, 4.0, [&](int tick) {
                     for (std::size_t k = 1; k <= n; ++k) {
                         const int from = 30 + 12 * static_cast<int>(k - 1);
                         f.fire(k, tick >= from && tick < from + 120);
                     }
                 });
                 take.part(s);
             }
         });
    keep("bursts", "ONE PLANE FIRING ON, FIVE MORE IN SHORT BURSTS",
         "ARCADE: over your own engine, 40 to 140 u off, bursts of 0.8 s out of step",
         [&](Recording& take) {
             Fight f(t.kit.rules);
             f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
             for (std::size_t k = 1; k <= 6; ++k) {
                 const float aside = 20.0f + 20.0f * static_cast<float>(k);
                 f.at(f.add(k == 1 ? PlaneId::Hurricane1 : kCrowd[k], k % 2 == 0 ? aside : -aside,
                            20.0f))
                     .speed_u_s = f.at(0).speed_u_s;
             }
             HeardScene s = bench.scene(HearMode::Arcade, take.before);
             f.hear(s, HearMode::Arcade, 10.0, [&](int tick) {
                 for (std::size_t k = 1; k <= 6; ++k) {
                     const int at = tick + 37 * static_cast<int>(k);
                     f.fire(k,
                            tick > 30 && (k == 1 || at % (108 + 5 * static_cast<int>(k % 3)) < 48));
                 }
             });
             take.part(s);
         });
    for (const HearMode mode : kModes) {
        keep("watching" + suffix(mode),
             "FROM YOUR COCKPIT TO THE CAMERA AND BACK  (" + mode_word(mode) + ")",
             mode_word(mode) +
                 ": your Hurricane I, your fall from 2.5 s and crash, the camera on a "
                 "Spitfire from 7.5 s and on a P-40E from 11 s, a Bf 109E and an Fw 190 "
                 "beside them, and back in your cockpit from 14.5 s",
             [&](Recording& take) {
                 Fight f(t.kit.rules);
                 f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
                 f.add(PlaneId::Spitfire1, 300.0f, 0.0f);
                 f.add(PlaneId::P40E, -350.0f, 0.0f);
                 f.add(PlaneId::Bf109E3, 360.0f, 30.0f);
                 f.add(PlaneId::Fw190A8, -430.0f, -20.0f);
                 for (std::size_t k = 0; k < 5; ++k) {
                     f.at(k).speed_u_s = 200.0f;
                 }
                 const Body whole = f.at(0);
                 HeardScene s(t, p, mode, HeardScene::How{false, false, 0, take.before});
                 f.hear(s, mode, 17.5, [&](int tick) {
                     const float at = seconds_of(tick);
                     Body& you = f.at(0);
                     if (tick == 150) {
                         f.fall(0);
                         you.speed_u_s = 200.0f;
                     }
                     if (at >= 2.5f && at < 6.0f) {
                         you.speed_u_s = std::min(f.limit(you), you.speed_u_s + 0.7f);
                         you.z = 100.0f * (1.0f - (at - 2.5f) / 3.5f);
                     }
                     if (tick == 360) {
                         you.z = 0.0f;
                         you.outcome = Outcome::ShotDown;
                     }
                     if (tick == 450) {
                         f.watch(1);
                     } else if (tick == 660) {
                         f.watch(2);
                     } else if (tick == 870) {
                         you = whole;
                         f.watch(0);
                     }
                     f.fire(0, (at > 0.8f && at < 1.6f) || (at > 15.5f && at < 16.3f));
                     f.fire(1, at > 8.5f && at < 9.5f);
                     f.fire(2, at > 12.0f && at < 13.0f);
                 });
                 take.part(s);
             });
    }
    keep("watching-guns", "THE CAMERA AMONG FIRING PLANES, AND BACK",
         "ARCADE: your Hurricane I, five firing round you and two more far off; from 4 s the "
         "camera on "
         "a teammate those two are firing beside; and back in your cockpit from 8 s",
         [&](Recording& take) {
             Fight f(t.kit.rules);
             f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
             f.add(PlaneId::Spitfire1, 1'500.0f, 0.0f);
             f.add(PlaneId::Bf109E3, 1'560.0f, 20.0f);
             f.add(PlaneId::Fw190A8, 1'420.0f, -20.0f);
             for (std::size_t k = 0; k < 5; ++k) {
                 const float aside = 40.0f + 20.0f * static_cast<float>(k);
                 f.add(kCrowd[k], k % 2 == 0 ? aside : -aside, 20.0f);
             }
             for (std::size_t k = 0; k < 9; ++k) {
                 f.at(k).speed_u_s = 200.0f;
             }
             const Body whole = f.at(0);
             HeardScene s = bench.scene(HearMode::Arcade, take.before);
             f.hear(s, HearMode::Arcade, 11.0, [&](int tick) {
                 if (tick == 240) {
                     f.at(0).outcome = Outcome::LeftArea;
                     f.watch(1);
                 } else if (tick == 480) {
                     f.at(0) = whole;
                     f.watch(0);
                 }
                 for (std::size_t k = 2; k < 9; ++k) {
                     f.fire(k, tick > 20 + 7 * static_cast<int>(k));
                 }
             });
             take.part(s);
         });
    for (const Fitted& d : {Fitted{PlaneId::P51B, 3}, Fitted{PlaneId::P47D, 1}}) {
        for (const HearMode mode : kModes) {
            const std::string id =
                std::string(plane_type(d.plane).id) + "-" + std::to_string(d.step) + suffix(mode);
            keep("dive-" + id, "DIVED TO THE LIMIT: " + upper(id),
                 mode_word(mode) + ": yours, whole, from its top speed to its dive limit in 5 s, "
                                   "and held there 2 s",
                 [&](Recording& take) {
                     Fight f(t.kit.rules);
                     f.add(d.plane, 0.0f, 0.0f, 1.0f, d.step);
                     const float top = f.top(f.at(0));
                     const float limit = f.limit(f.at(0));
                     HeardScene s = bench.scene(mode, take.before);
                     f.hear(s, mode, 7.0, [&](int tick) {
                         f.at(0).speed_u_s =
                             top + (limit - top) * std::min(1.0f, seconds_of(tick) / 5.0f);
                     });
                     take.part(s);
                 });
        }
    }
    for (const HearMode mode : kModes) {
        keep("busy" + suffix(mode), "THE THICK OF A FIGHT  (" + mode_word(mode) + ")",
             mode_word(mode) + ": eight planes firing round you, hits on you and bombs bursting",
             [&](Recording& take) {
                 WoundFlight f(t.kit.rules, WoundScene::Busy);
                 HeardScene s = bench.scene(mode, take.before);
                 while (f.seconds() < 7.0f) {
                     f.tick();
                     s.tick(f.world(), f.before(), f.rules(), f.listener(mode), f.clock());
                 }
                 take.part(s);
             });
    }
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    guard("no click: the biggest step " + fixed(100.0 * step, 0) + "% of a peak", step <= kMaxStep);
    guard("nothing cut flat inside an engine: " + std::to_string(cut_heard), cut_heard == 0);
    return result;
}

} // namespace wof::game
