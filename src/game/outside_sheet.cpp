#include "game/outside_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "core/loudness.hpp"
#include "core/sound_sheet.hpp"
#include "core/wound_flight.hpp"
#include "game/sheet_fight.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"
#include "game/sheet_scene.hpp"

namespace wof::game {
namespace {

// The limits (design/sound.md, The standard for every sound), dB, with what a measurement wanders
// by: in SIMULATION at least the cockpit's own loss under ARCADE, and from 100 u to 800 u at least
// this much quieter (by distance_gain alone it's 7.6).
constexpr double kWander = 0.5;
constexpr double kFartherBy = 6.0;
constexpr double kMostDb = -0.1;
// As short as the ear hears a hit.
constexpr double kMoment = 0.125;

constexpr float kNearU = 100.0f;
constexpr float kFarU = 800.0f;

// How loud the hits on other planes are, for the owner to choose from.
struct Strength {
    const char* id;
    float yours;
    float others;
    bool before = false;
};
constexpr std::array<Strength, 4> kStrengths{
    {{"before", 1.0f, 0.7f, true}, {"a", 0.5f, 0.35f}, {"b", 0.25f, 0.18f}, {"c", 0.125f, 0.09f}}};

SoundParams at_strength(const Strength& s) {
    SoundParams p;
    if (!s.before) { // (as it was, HeardScene::How has it)
        p.your_hits = s.yours;
        p.other_hits = s.others;
    }
    return p;
}
HeardScene::How how_of(bool before) {
    HeardScene::How how;
    how.wounds = false;
    how.outside_before = before;
    return how;
}

double loudest_moment(const Samples& s) {
    return loudest_lufs(s, kMoment);
}

// ---- Each kind of outside sound, one at a time ----

enum class Kind : std::uint8_t { Engine, Howl, Guns, YourHits, OtherHits, Bomb, Crash, Burst };
struct KindRow {
    Kind kind;
    const char* what;
};
constexpr std::array<KindRow, 8> kKinds{{{Kind::Engine, "a Bf 109E's engine at full throttle"},
                                         {Kind::Howl, "a Bf 109E howling down"},
                                         {Kind::Guns, "a Hurricane I's eight Brownings"},
                                         {Kind::YourHits, "your rifle rounds hitting"},
                                         {Kind::OtherHits, "others' rifle rounds hitting"},
                                         {Kind::Bomb, "a 500 lb bomb"},
                                         {Kind::Crash, "a Bf 109E's crash"},
                                         {Kind::Burst, "a heavy flak burst"}}};

constexpr std::array<Part, 5> kParts5{Part::Fuselage, Part::LeftWing, Part::Tail, Part::Engine,
                                      Part::RightWing};

// One of them alone, `away` u from you as it's heard, from `you`'s cockpit: your engine stopped.
Samples alone(const SceneTables& t, const SoundParams& p, Kind kind, PlaneId you, float away,
              HearMode mode) {
    SheetFight f(t.kit.rules);
    f.at(f.add(you, 0.0f, 0.0f)).engine_on = false;
    const bool grounded = kind == Kind::Bomb || kind == Kind::Crash;
    const std::size_t b =
        f.add(kind == Kind::Guns ? PlaneId::Hurricane1 : PlaneId::Bf109E3, 0.0f, away);
    f.at(b).engine_on = kind == Kind::Engine;
    if (grounded) { // (right under you: height counts height_factor times)
        f.at(0).z = away / p.height_factor;
        f.at(b).y = 0.0f;
        f.at(b).z = kind == Kind::Crash ? 0.0f : 100.0f;
    }
    if (kind == Kind::Howl) {
        f.fall(b);
    }
    const std::size_t mate = f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
    f.at(mate).engine_on = false;
    for (std::size_t k : {std::size_t{0}, mate}) { // (no Doppler)
        f.at(k).speed_u_s = f.at(b).speed_u_s;
    }
    HeardScene s(t, p, mode, how_of(false));
    f.hear(s, mode, 5.0, [&](int tick) {
        switch (kind) {
        case Kind::Engine:
        case Kind::Howl:
            break;
        case Kind::Guns:
            f.fire(b, tick > 6);
            break;
        case Kind::YourHits:
        case Kind::OtherHits:
            if (tick % 3 == 0) {
                f.hit(b, kind == Kind::YourHits ? 0 : mate,
                      kParts5[static_cast<std::size_t>(tick / 3) % kParts5.size()]);
            }
            break;
        case Kind::Bomb:
            if (tick == 30) {
                Event e{EventKind::Blast, -1, 0, 0.0f, 0.0f, 0.0f, 0.0f};
                e.damage = blast_of(500.0f, t.kit.rules.weapon).radius_u;
                f.event(e);
            }
            break;
        case Kind::Crash:
            if (tick == 30) {
                f.at(b).outcome = Outcome::ShotDown;
            }
            break;
        case Kind::Burst:
            if (tick == 30) {
                f.event(Event{EventKind::FlakBurst, -1, -1, 0.0f, away, f.at(0).z, 0.0f});
            }
            break;
        }
    });
    return s.take();
}

// Your own engine at full throttle, its loudest moment too (0.6 dB over its average).
double own_engine(const SceneTables& t, const SoundParams& p, PlaneId you, HearMode mode) {
    SheetFight f(t.kit.rules);
    f.add(you, 0.0f, 0.0f);
    HeardScene s(t, p, mode, how_of(false));
    f.hear(s, mode, 4.0);
    const Samples all = s.take();
    return loudest_lufs(std::span(all).subspan(samples_at(1.0)), kMoment);
}

// ---- The hits, in a mix ----

constexpr std::array<float, 3> kHitsAt{100.0f, 300.0f, 800.0f};
constexpr std::array<PlaneId, 2> kShooters{PlaneId::Hurricane1, PlaneId::Tempest5};
constexpr double kPartSeconds = 4.2;
constexpr int kBurstFrom = 24; // each part's two bursts of 0.8 s, 1.6 s apart
constexpr int kBurstEvery = 96;
constexpr int kBurstTicks = 48;

// What it's made of, each on its own when it's measured.
struct Stems {
    bool engine = false;
    bool guns = false;
    bool theirs = false; // the engine of the plane it lands on
    bool hits = false;
};

// You behind a Bf 109E, `away` u off, firing at it: two rounds in five hit it, a flight later
// (never over a second, so the 800 u ones are heard in time).
void shooting(const SceneTables& t, HeardScene& s, PlaneId you, float away, HearMode mode,
              const Stems& in) {
    SheetFight f(t.kit.rules);
    f.at(f.add(you, 0.0f, 0.0f)).engine_on = in.engine;
    f.at(f.add(PlaneId::Bf109E3, 0.0f, away)).engine_on = in.theirs;
    f.at(1).speed_u_s = f.at(0).speed_u_s;
    // The rounds are counted on a plane of their own when your guns aren't to be heard.
    SheetFight unheard(t.kit.rules);
    unheard.add(you, 0.0f, 0.0f);
    const auto calibre = static_cast<std::size_t>(plane_type(you).guns[0].calibre);
    const int flight = std::min(
        kSecond, static_cast<int>(std::lround(
                     away / t.kit.rules.weapon.calibres[calibre].speed_u_s * float{kSecond})));
    std::vector<int> due(static_cast<std::size_t>(kPartSeconds * kSecond) + kSecond + 1, 0);
    int fired = 0;
    int landed = 0;
    f.hear(s, mode, kPartSeconds, [&](int tick) {
        const int at = tick - kBurstFrom;
        const bool firing = at >= 0 && at < 2 * kBurstEvery && at % kBurstEvery < kBurstTicks;
        const int rounds = in.guns ? f.fire(0, firing) : unheard.fire(0, firing);
        for (int k = 0; k < rounds; ++k) {
            due[static_cast<std::size_t>(tick + flight)] += (fired++ * 2) % 5 < 2 ? 1 : 0;
        }
        for (int k = 0; k < due[static_cast<std::size_t>(tick)] && in.hits; ++k) {
            f.hit(1, 0, kParts5[static_cast<std::size_t>(landed++) % kParts5.size()]);
        }
    });
}

} // namespace

int save_outside_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    SceneTables t{make_kit(base, p), {}, build_hit_tables(gun_params_of(p).level_spread), {}};
    load_engines(base, t.engines);
    const auto guard = [&](const std::string& what, bool held) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: an outside sound's limit failed: %s", what.c_str());
            result = 1;
        }
    };
    numbers += "\nthe standard for every outside sound (#463, design/sound.md): the loudest " +
               fixed(1000.0 * kMoment, 0) + " ms, LUFS (K-weighted, BS.1770, one side)\n";

    // ---- ARCADE against SIMULATION, near and far ----
    // A closed canopy (the Hurricane I's) and an open cockpit (the Fury I's).
    struct Seat {
        const char* name;
        PlaneId you;
        HearMode mode;
        double loss; // the cockpit's own, dB
    };
    const std::array<Seat, 3> seats{
        {{"ARCADE", PlaneId::Hurricane1, HearMode::Arcade, 0.0},
         {"SIMULATION, canopy", PlaneId::Hurricane1, HearMode::Simulation,
          -20.0 * std::log10(static_cast<double>(p.canopy_gain))},
         {"SIMULATION, open", PlaneId::Fury1, HearMode::Simulation,
          -20.0 * std::log10(static_cast<double>(p.open_cockpit_gain))}}};
    std::array<double, 3> engine{};
    numbers += "  " + pad_to("", 48);
    for (std::size_t i = 0; i < seats.size(); ++i) {
        engine[i] = own_engine(t, p, seats[i].you, seats[i].mode);
        numbers += pad_to(seats[i].name, 44);
    }
    numbers += "\n  " + pad_to("your own engine at full throttle", 48);
    for (const double e : engine) {
        numbers += pad_to(fixed(e, 1), 44);
    }
    numbers += "\n";
    double least_loss = 1e9; // over the cockpit's own
    double least_fall = 1e9;
    for (const KindRow& row : kKinds) {
        std::array<double, 3> near_by{};
        for (const float away : {1.0f, kNearU, kFarU}) {
            numbers += "  " + pad_to(std::string(row.what) + ", " + fixed(away, 0) + " u off", 48);
            double arcade = 0.0;
            for (std::size_t i = 0; i < seats.size(); ++i) {
                const Seat& seat = seats[i];
                const double v = loudest_moment(alone(t, p, row.kind, seat.you, away, seat.mode));
                arcade = i == 0 ? v : arcade;
                std::string says = fixed(v, 1) + " (your engine " + signed_db(v - engine[i]) + ")";
                if (i > 0) {
                    says += ", ARCADE " + signed_db(v - arcade);
                    least_loss = std::min(least_loss, arcade - v - seat.loss);
                }
                numbers += pad_to(says, 44);
                if (away == kNearU) {
                    near_by[i] = v;
                } else if (away == kFarU) {
                    least_fall = std::min(least_fall, near_by[i] - v);
                }
            }
            numbers += "\n";
        }
    }
    guard("in SIMULATION each is quieter than in ARCADE by all its cockpit takes, or more: " +
              signed_db(least_loss) + " past it at least",
          least_loss > -kWander);
    guard("each is quieter the farther it is: from 100 u to 800 u by " + fixed(least_fall, 1) +
              " dB at least",
          least_fall > kFartherBy);

    // ---- The hits on other planes, at each strength ----
    numbers += "  hits on a Bf 109E in bursts, two rounds in five hitting: the loudest " +
               fixed(1000.0 * kMoment, 0) +
               " ms against your own engine at full throttle / against the Bf 109E's engine as you "
               "hear it there\n";
    double most_near = -1e9;
    for (const HearMode mode : kModes) {
        for (const PlaneId you : kShooters) {
            const double mine = own_engine(t, p, you, mode);
            std::array<double, kHitsAt.size()> theirs{};
            for (std::size_t d = 0; d < kHitsAt.size(); ++d) {
                HeardScene s(t, p, mode, how_of(false));
                shooting(t, s, you, kHitsAt[d], mode, {false, false, true, false});
                theirs[d] = loudest_moment(s.take());
            }
            for (const Strength& strength : kStrengths) {
                const SoundParams q = at_strength(strength);
                numbers +=
                    "    " + pad_to(mode_word(mode), 12) +
                    pad_to(you == PlaneId::Hurricane1 ? "eight Brownings" : "four Hispanos", 17) +
                    pad_to(strength.id, 8);
                for (std::size_t d = 0; d < kHitsAt.size(); ++d) {
                    HeardScene s(t, q, mode, how_of(strength.before));
                    shooting(t, s, you, kHitsAt[d], mode, {false, false, false, true});
                    const double v = loudest_moment(s.take());
                    // (as it was, its engine was louder in SIMULATION too: against today's)
                    numbers += pad_to(fixed(kHitsAt[d], 0) + " u: " + signed_db(v - mine) + " / " +
                                          signed_db(v - theirs[d]),
                                      32);
                    if (q == p && !strength.before && d == 0) {
                        most_near = std::max(most_near, v - mine);
                    }
                }
                numbers += "\n";
            }
        }
    }
    guard("a burst hitting a plane " + fixed(static_cast<double>(kHitsAt[0]), 0) +
              " u off stays under your own engine: " + signed_db(most_near),
          most_near < 0.0);

    // ---- To hear it by ----
    int most = 0;
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, Samples mono) {
        fade_ends(mono);
        const SoundNumbers n = sound_numbers(mono);
        numbers += numbers_line(name, n, what) + "  loudness " + fixed(loudness_lufs(mono), 1) +
                   " LUFS, its loudest moment " + fixed(loudest_lufs(mono), 1) + "\n";
        if (!save_sound(folder, name, title, mono, n)) {
            result = 1;
        }
    };
    for (const Strength& strength : kStrengths) {
        const SoundParams q = at_strength(strength);
        for (const HearMode mode : kModes) {
            Samples all;
            for (const PlaneId you : kShooters) {
                for (const float away : kHitsAt) {
                    HeardScene s(t, q, mode, how_of(strength.before));
                    shooting(t, s, you, away, mode, {true, true, true, true});
                    most = std::max(most, s.most());
                    Samples one = s.take();
                    fade_ends(one);
                    all.insert(all.end(), one.begin(), one.end());
                }
            }
            const std::string in = mode == HearMode::Simulation ? "sim" : "arcade";
            keep("hits-quiet-" + std::string(strength.id) + "-" + in,
                 "YOUR HITS ON A BF 109E AT 100, 300 AND 800 U: " + upper(strength.id) + "  (" +
                     mode_word(mode) + ")",
                 mode_word(mode) + ", sound.your_hits " +
                     fixed(static_cast<double>(strength.yours), 3) +
                     ": your engine at full throttle, your guns in bursts; a Hurricane I's eight "
                     "Brownings at 100 u, 300 u from 4.2 s and 800 u from 8.4 s, then a Tempest "
                     "V's four Hispanos the same from 12.6 s",
                 std::move(all));
        }
    }
    constexpr HearMode kSim = HearMode::Simulation;
    constexpr std::array<PlaneId, 8> kCrowd{PlaneId::Bf109E3, PlaneId::P40E, PlaneId::Fw190A8,
                                            PlaneId::A6M2,    PlaneId::P51B, PlaneId::Tempest5,
                                            PlaneId::Bf110C,  PlaneId::P26A};
    for (const bool before : {true, false}) {
        const std::string as = before ? "-before-sim" : "-now-sim";
        const std::string in = before ? "  (SIMULATION, BEFORE)" : "  (SIMULATION)";
        Samples passes;
        for (const std::size_t n : {std::size_t{1}, std::size_t{4}, std::size_t{8}}) {
            SheetFight f(t.kit.rules);
            f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
            for (std::size_t k = 0; k < n; ++k) {
                const float aside = 15.0f + 14.0f * static_cast<float>(k);
                f.add(kCrowd[k], k % 2 == 0 ? aside : -aside, 0.0f);
            }
            HeardScene s(t, p, kSim, how_of(before));
            f.hear(s, kSim, 5.0, [&](int tick) {
                constexpr float kFaster = 200.0f; // u/s
                const float since = seconds_of(tick) - 2.5f;
                for (std::size_t k = 1; k <= n; ++k) {
                    Body& b = f.at(k);
                    b.speed_u_s = f.at(0).speed_u_s + kFaster;
                    b.y = kFaster * (since - 0.08f * static_cast<float>(k - 1));
                }
            });
            most = std::max(most, s.most());
            const Samples one = s.take();
            passes.insert(passes.end(), one.begin(), one.end());
        }
        keep("outside-engines" + as, "ONE PLANE PAST YOU, THEN FOUR, THEN EIGHT" + in,
             "SIMULATION: your Hurricane I at full throttle, one plane coming past it at 2.5 s, "
             "four at 7.5 s and eight at 12.5 s",
             std::move(passes));
        Samples guns;
        for (const std::size_t n : {std::size_t{1}, std::size_t{4}}) {
            SheetFight f(t.kit.rules);
            f.add(PlaneId::Hurricane1, 0.0f, 0.0f);
            for (std::size_t k = 0; k < n; ++k) {
                const float aside = 60.0f + 30.0f * static_cast<float>(k);
                f.at(f.add(kCrowd[k], k % 2 == 0 ? aside : -aside, 20.0f)).speed_u_s =
                    f.at(0).speed_u_s;
            }
            HeardScene s(t, p, kSim, how_of(before));
            f.hear(s, kSim, 4.0, [&](int tick) {
                for (std::size_t k = 1; k <= n; ++k) {
                    const int from = 30 + 12 * static_cast<int>(k - 1);
                    f.fire(k, tick >= from && tick < from + 120);
                }
            });
            most = std::max(most, s.most());
            const Samples one = s.take();
            guns.insert(guns.end(), one.begin(), one.end());
        }
        keep("outside-guns" + as, "ONE PLANE FIRING NEAR YOU, THEN FOUR" + in,
             "SIMULATION: over your own engine, 60 to 150 u off, bursts of 2 s from 0.5 s and "
             "from 4.5 s",
             std::move(guns));
        WoundFlight busy(t.kit.rules, WoundScene::Busy);
        HeardScene s(t, p, kSim, how_of(before));
        while (busy.seconds() < 7.0f) {
            busy.tick();
            s.tick(busy.world(), busy.before(), busy.rules(), busy.listener(kSim), busy.clock());
        }
        most = std::max(most, s.most());
        keep("outside-busy" + as, "THE THICK OF A FIGHT" + in,
             "SIMULATION: eight planes firing round you, hits on you and bombs bursting", s.take());
    }
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    return result;
}

} // namespace wof::game
