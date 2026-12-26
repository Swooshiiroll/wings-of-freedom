#include "game/fault_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/damage.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/engine_spec.hpp"
#include "core/glide_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hurt_flight.hpp"
#include "core/iso.hpp"
#include "core/mixer.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_sheet.hpp"
#include "core/view_xf.hpp"
#include "game/asset_path.hpp"
#include "game/sheet_engines.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"

namespace wof::game {
namespace {

using From = HurtFlight::From;

constexpr int kTimings = 3;
// The guards: nothing cut flat, no click, and the engines' cost over whole ones (the brief's 1%).
constexpr double kMostDb = -0.1;
// A click is a step near a file's own peak, however quiet it is; and in a loud one, a step past any
// backfire's crack (noise: up to 6,835 from one sample to the next as the owner approved them).
constexpr double kMaxShare = 0.95;
constexpr double kMaxStep = 7'000.0;
// A howl's share over 5 kHz over the same howl's at half the level inside, where nothing is cut (a
// clean one's is within 0.03 dB; with 1,344 samples cut over seven of them, 0.4 over).
constexpr double kMostHarsher = 0.1;
constexpr double kMostOver = 1.0;

struct Ship {
    const char* id;
    const char* word;
    PlaneId plane;
};
constexpr std::array<Ship, 4> kShips{{{"merlin", "SPITFIRE I, MERLIN", PlaneId::Spitfire1},
                                      {"bmw801", "FW 190A-8, BMW 801", PlaneId::Fw190A8},
                                      {"allison", "P-40E, ALLISON", PlaneId::P40E},
                                      {"twin", "BF 110C, THE RIGHT ENGINE", PlaneId::Bf110C}}};

// The engines of some planes heard and mixed as main.cpp has it, tick by tick.
class Hearing {
  public:
    Hearing(const Engines& engines, const SoundParams& p)
        : engines_(engines), p_(p), mixer_(48, 8) {}

    void tick(const std::vector<Body>& bodies, const Rules& rules, const Listener& l,
              std::uint32_t clock) {
        actions_.clear();
        listen_.plan(bodies, rules, l, engines_.recipes, p_, actions_, RevsClocks::world(clock),
                     RevsParams{}, 40);
        for (const EngineAction& a : actions_) {
            run(a);
        }
        glides_.clear();
        glide_.plan(bodies, rules, l, p_, clock, true, true,
                    std::max(0, p_.engine_voices - listen_.others()), 40, listen_.waiting(),
                    glides_);
        for (const GlideAction& a : glides_) {
            run(a);
        }
        voices_ = std::max(voices_, mixer_.active());
        cut_ = std::max(cut_, mixer_.engines_cut());
        std::array<std::int16_t, 2 * kTick> stereo{};
        mixer_.play_out(stereo.data(), kTick);
        for (int i = 0; i < kTick; ++i) {
            const auto at = static_cast<std::size_t>(2 * i);
            most_ = std::max({most_, std::abs(static_cast<int>(stereo[at])),
                              std::abs(static_cast<int>(stereo[at + 1]))});
            // (mono: the two sides together, as loud as a sound in the middle is on each)
            out_.push_back(static_cast<std::int16_t>((stereo[at] + stereo[at + 1]) / 2));
        }
    }
    // Your eight Brownings, firing while `fire`.
    void guns(const Kit& kit, HearMode mode) {
        fit_ = gun_fit_of(plane_type(PlaneId::Hurricane1));
        std::array<GunSlotPlay, kMaxGunSlots> slots = own_slots(fit_, mode, p_);
        std::array<std::uint32_t, kMaxGunSlots> seeds{};
        for (int s = 0; s < fit_.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const int at = find_gun_table(kit.guns.keys, fit_.slot[i].type, fit_.slot[i].rpm);
            slots[i].tables = at >= 0 ? &kit.guns.tables[static_cast<std::size_t>(at)] : nullptr;
            seeds[i] = gun_seed(0, s);
        }
        guns_ = mixer_.play_guns(slots, fit_.count, seeds, gun_params_of(p_),
                                 own_guns_heard(mode, Cockpit::Closed, p_));
    }
    void fire() {
        ++held_;
        std::array<int, kMaxGunSlots> rounds{};
        for (int s = 0; s < fit_.count; ++s) {
            const GunFitSlot& g = fit_.slot[static_cast<std::size_t>(s)];
            rounds[static_cast<std::size_t>(s)] =
                static_cast<int>(rounds_by_tick(g.rpm * g.guns, held_ - 1) -
                                 rounds_by_tick(g.rpm * g.guns, held_ - 2));
        }
        mixer_.fire(guns_, rounds);
    }

    [[nodiscard]] Samples take() { return std::move(out_); }
    [[nodiscard]] int most() const noexcept { return most_; }
    // Samples cut flat inside its engines, where no level after can show it.
    [[nodiscard]] std::int64_t cut() const noexcept { return cut_; }
    [[nodiscard]] int voices() const noexcept { return voices_; }
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return mixer_.limiter(); }

  private:
    void run(const EngineAction& a) {
        VoiceId& v = voice_[static_cast<std::size_t>(a.slot)];
        if (a.kind == EngineAction::Kind::Set) {
            mixer_.set(v, a.params);
            return;
        }
        mixer_.stop(v);
        v = VoiceId{};
        if (a.kind == EngineAction::Kind::Stop) {
            return;
        }
        PlayOptions how;
        how.seed = a.seed;
        how.keep = a.keep;
        const auto family = static_cast<std::size_t>(a.family);
        if (a.model && engines_.specs[family]) {
            v = mixer_.play_engine(build_engine(*engines_.specs[family], a.row), a.row, a.engines,
                                   a.seeds, a.params, how);
        } else if (!a.model && a.recipe >= 0) {
            v = mixer_.play_continuous(*engines_.recipes.recipe[static_cast<std::size_t>(a.recipe)],
                                       a.params, how);
        }
    }
    void run(const GlideAction& a) {
        VoiceId& v = glide_voice_[static_cast<std::size_t>(a.slot)];
        if (a.kind == GlideAction::Kind::Set) {
            mixer_.set(v, a.params);
            return;
        }
        mixer_.stop(v);
        v = VoiceId{};
        const std::optional<Recipe>& r = a.prop ? engines_.prop : engines_.wind;
        if (a.kind == GlideAction::Kind::Start && r) {
            PlayOptions how;
            how.seed = a.seed;
            v = mixer_.play_continuous(*r, a.params, how);
        }
    }

    const Engines& engines_;
    SoundParams p_;
    Mixer mixer_;
    EngineListen listen_;
    GlideListen glide_;
    std::vector<EngineAction> actions_;
    std::vector<GlideAction> glides_;
    std::array<VoiceId, kEngineSlots> voice_{};
    std::array<VoiceId, kGlideSlots> glide_voice_{};
    GunFit fit_;
    VoiceId guns_;
    int held_ = 0;
    Samples out_;
    int most_ = 0;
    int voices_ = 0;
    std::int64_t cut_ = 0;
};

double loudest_sample(const Samples& s) {
    int most = 0;
    for (const std::int16_t x : s) {
        most = std::max(most, std::abs(static_cast<int>(x)));
    }
    return most;
}

// The ends of a render faded over 20 ms: it starts and stops with an engine running.
void fade_ends(Samples& s) {
    const std::size_t n = std::min(s.size() / 2, samples_at(0.02));
    for (std::size_t i = 0; i < n; ++i) {
        const double share = static_cast<double>(i) / static_cast<double>(n);
        s[i] = static_cast<std::int16_t>(s[i] * share);
        std::int16_t& last = s[s.size() - 1 - i];
        last = static_cast<std::int16_t>(last * share);
    }
}

// Nine planes round you for ten seconds: yours nearly dead, and the others whole, rough, dying in
// turn and going down; or, for the measures, all whole.
struct Busy {
    std::vector<Body> bodies;
    Rules rules;
};
Busy busy_planes() {
    Busy b;
    constexpr std::array<PlaneId, 9> kPlanes{
        PlaneId::Hurricane1, PlaneId::Bf109E3, PlaneId::Fw190A8, PlaneId::P40E,   PlaneId::P51D,
        PlaneId::Bf110C,     PlaneId::A6M2,    PlaneId::P47D,    PlaneId::Bf109G6};
    for (std::size_t i = 0; i < kPlanes.size(); ++i) {
        Body p;
        p.type = static_cast<std::uint8_t>(kPlanes[i]);
        p.heading_deg = 90.0f;
        p.throttle = 1.0f;
        p.z = 160.0f;
        p.x = i == 0 ? 0.0f : 120.0f * std::cos(static_cast<float>(i));
        p.y = i == 0 ? 0.0f : 60.0f + 35.0f * static_cast<float>(i) * (i % 2 == 0 ? 1.0f : -1.0f);
        p.speed_u_s = kCruise;
        repair(p, plane_of(b.rules, p).damage);
        b.bodies.push_back(p);
    }
    return b;
}
void busy_trouble(Busy& b, int t) {
    const auto down = [&](std::size_t i, bool dead) {
        Body& p = b.bodies[i];
        p.engine_on = false;
        p.damage.engine = dead ? 0.0f : p.damage.engine;
        p.damage.going_down = true;
        p.damage.fall = dead ? Fall::Engine : Fall::Pilot;
        p.damage.course_deg = 90.0f;
        p.damage.dive_deg = -45.0f;
    };
    if (t == 0) {
        b.bodies[0].damage.engine *= 0.05f;
        b.bodies[1].damage.engine *= 0.2f;
        b.bodies[5].damage.engine2 *= 0.1f;
    } else if (t == 2 * kSecond) {
        down(2, false);
    } else if (t == 3 * kSecond) {
        down(3, true);
    } else if (t == 4 * kSecond) {
        b.bodies[4].fuel = 0.0f;
        b.bodies[4].engine_on = false;
    } else if (t == 5 * kSecond) {
        down(6, false);
        b.bodies[5].damage.engine2 = 0.0f;
    } else if (t == 6 * kSecond) {
        down(1, true);
    }
    for (Body& p : b.bodies) {
        p.x += p.speed_u_s / static_cast<float>(kSecond);
        if (p.damage.going_down && p.outcome == Outcome::Flying) {
            p.speed_u_s = std::min(plane_of(b.rules, p).flight.dive_limit_u_s, p.speed_u_s + 0.7f);
            p.z -= 0.6f;
            p.outcome = p.z <= 0.0f ? Outcome::ShotDown : p.outcome;
        }
    }
}
Listener over(const Body& you, HearMode mode) {
    Listener l;
    l.you = 0;
    l.eye = 0;
    l.xf = make_view(to_screen(you.x, you.y, you.z), you.z, 600.0f, 0.25f, 640, 360);
    l.view_w = 640.0f;
    l.mode = mode;
    return l;
}

// Engines at full throttle through the final mix, one for each of `each`'s faults: a share of a
// core over four seconds, the fastest of kTimings. On the model, or on their recipe.
double cost_percent(const Engines& engines, const std::vector<EngineFaults>& each, bool model) {
    constexpr int kTicks = 4 * kSecond;
    double best = 1e30;
    for (int run = 0; run < kTimings; ++run) {
        Mixer mixer(48, 8);
        std::vector<VoiceId> ids;
        VoiceParams v;
        v.gain = 0.4f;
        v.muffle_hz = 2'000.0f;
        for (std::size_t k = 0; k < each.size(); ++k) {
            const EngineFaults& f = each[k];
            const EngineSound e =
                engine_sound(model ? PlaneId::Spitfire1 : PlaneId::P40E, Outfit{});
            const auto family = static_cast<std::size_t>(e.family);
            v.model[0] = {e.rpm * kUnity, kUnity, 0, 150, f.end == EngineEnd::None};
            v.model[0].faults = f;
            const auto seed = static_cast<std::uint32_t>(k + 1);
            if (model && engines.specs[family]) {
                const EngineRow row = engine_row(e);
                ids.push_back(mixer.play_engine(build_engine(*engines.specs[family], row), row, 1,
                                                {seed, seed}, v));
            } else if (engines.recipes.recipe[family] != nullptr) {
                PlayOptions how;
                how.seed = seed;
                ids.push_back(mixer.play_continuous(*engines.recipes.recipe[family], v, how));
                mixer.set(ids.back(), v);
            }
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int t = 0; t < kTicks; ++t) {
            mixer.play_out(stereo.data(), kTick);
        }
        best = std::min(best, static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                  static_cast<double>(SDL_GetPerformanceFrequency()));
    }
    return 100.0 * best / (static_cast<double>(kTicks) / kSecond);
}

double glide_cost(const Engines& engines, int winds, bool prop) {
    constexpr int kTicks = 4 * kSecond;
    double best = 1e30;
    for (int run = 0; run < kTimings; ++run) {
        Mixer mixer(48, 8);
        VoiceParams v;
        v.gain = 0.4f;
        v.muffle_hz = 2'000.0f;
        for (int k = 0; k < winds && engines.wind; ++k) {
            (void)mixer.play_continuous(*engines.wind, v);
        }
        if (prop && engines.prop) {
            (void)mixer.play_continuous(*engines.prop, v);
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int t = 0; t < kTicks; ++t) {
            mixer.play_out(stereo.data(), kTick);
        }
        best = std::min(best, static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                  static_cast<double>(SDL_GetPerformanceFrequency()));
    }
    return 100.0 * best / (static_cast<double>(kTicks) / kSecond);
}

} // namespace

int save_fault_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    const Kit kit = make_kit(base, p);
    Engines engines;
    load_engines(base, engines);
    if (!engines.wind || !engines.prop) {
        numbers += "\nhurt-*  NOT RENDERED: glide-wind or glide-prop is missing or bad\n";
        return 1;
    }
    numbers += "\nhurt engines (#410), as the game hears them, by the final mix\n";
    double share = 0.0; // the biggest step, of its file's peak; and the biggest of all
    double step = 0.0;
    int most = 0;
    std::int64_t cut = 0; // inside the engines
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, Samples samples, const std::string& more = {}) {
        fade_ends(samples);
        const SoundNumbers n = sound_numbers(samples);
        const double of_peak = biggest_step(samples);
        share = std::max(share, of_peak);
        step = std::max(step, of_peak * loudest_sample(samples));
        numbers += numbers_line(name, n, what) + more + "\n";
        result |= save_sound(folder, name, title, samples, n) ? 0 : 1;
    };
    const auto fly_on = [&](const Engines& on, PlaneId plane, Trouble trouble, From from,
                            HearMode mode) {
        HurtFlight f(kit.rules, plane, Outfit{}, trouble, from);
        Hearing hear(on, f.heard_with(p));
        while (!f.over()) {
            f.tick();
            hear.tick(f.bodies(), f.rules(), f.listener(mode), f.clock());
        }
        most = std::max(most, hear.most());
        cut += hear.cut();
        return hear.take();
    };
    const auto fly = [&](PlaneId plane, Trouble trouble, From from, HearMode mode) {
        return fly_on(engines, plane, trouble, from, mode);
    };
    const auto join = [](Samples& all, Samples more) {
        fade_ends(more);
        all.insert(all.end(), more.begin(), more.end());
    };
    const auto each_s = [](PlaneId plane, Trouble t, From from) {
        return HurtFlight(Rules{}, plane, Outfit{}, t, from).length_s();
    };

    struct Death {
        const char* id;
        Trouble trouble;
        const char* after;
    };
    constexpr std::array<Death, 4> kDeaths{
        {{"shot-out", Trouble::ShotOut, "then gliding: the wind"},
         {"burnt-out", Trouble::BurntOut, "then gliding: the wind"},
         {"out-of-fuel", Trouble::OutOfFuel,
          "its last fuel, then gliding: the wind, its propeller"},
         {"tank", Trouble::TankRuptured, "its tank, then gliding: the wind, its propeller"}}};
    for (const Ship& s : kShips) {
        for (const HearMode mode : kModes) {
            Samples all;
            for (const Trouble t : {Trouble::Rough, Trouble::Knocking, Trouble::NearlyDead}) {
                join(all, fly(s.plane, t, From::Yours, mode));
            }
            keep(std::string("hurt-rough-") + s.id + suffix(mode),
                 std::string(s.word) + ", ROUGH  (" + mode_word(mode) + ")",
                 mode_word(mode) +
                     ": yours, three times whole for 1.5 s and then hurt: half its health "
                     "and a quarter for 5 s, next to none for 10 s",
                 all);
            for (const Death& d : kDeaths) {
                keep(std::string("hurt-") + d.id + "-" + s.id + suffix(mode),
                     std::string(s.word) + ", " + trouble_word(d.trouble) + "  (" +
                         mode_word(mode) + ")",
                     mode_word(mode) + ": yours, from 1.5 s " + d.after,
                     fly(s.plane, d.trouble, From::Yours, mode));
            }
        }
        keep(std::string("hurt-howl-past-") + s.id,
             std::string(s.word) + ", GOING DOWN PAST YOU  (ARCADE)",
             "ARCADE: another plane's, its engine good, from 1.5 s, into the ground",
             fly(s.plane, Trouble::Howling, From::Past, HearMode::Arcade));
        keep(std::string("hurt-howl-yours-") + s.id,
             std::string(s.word) + ", GOING DOWN, YOURS  (THE CAMERA)",
             "from the camera: yours, its engine good, from 1.5 s, into the ground",
             fly(s.plane, Trouble::Howling, From::Yours, HearMode::Arcade));
    }
    {
        Samples all = fly(PlaneId::Spitfire1, Trouble::FallingDead, From::Yours, HearMode::Arcade);
        fade_ends(all);
        join(all, fly(PlaneId::Spitfire1, Trouble::FallingDead, From::Past, HearMode::Arcade));
        keep("hurt-fall-dead", "SPITFIRE I, GOING DOWN, ENGINE SHOT OUT",
             "yours from the camera, then another's past you: the engine's end, and the wind", all);
        Samples beside;
        for (const Death& d : kDeaths) {
            join(beside, fly(PlaneId::Spitfire1, d.trouble, From::Beside, HearMode::Arcade));
        }
        keep("hurt-dying-beside", "ANOTHER SPITFIRE'S ENGINE, 40 U OFF  (ARCADE)",
             "ARCADE: shot out; from " +
                 fixed(each_s(PlaneId::Spitfire1, Trouble::ShotOut, From::Beside), 1) +
                 " s burnt out; then out of fuel; then its tank ruptured",
             beside);
        keep("hurt-glide-open-sim", "FURY I, OUT OF FUEL, OPEN COCKPIT  (SIMULATION)",
             "SIMULATION: the wind and the propeller through an open cockpit",
             fly(PlaneId::Fury1, Trouble::OutOfFuel, From::Yours, HearMode::Simulation));
        Samples jet;
        for (const Trouble t : {Trouble::NearlyDead, Trouble::ShotOut, Trouble::OutOfFuel}) {
            join(jet, fly(PlaneId::F22A, t, From::Yours, HearMode::Arcade));
        }
        keep("hurt-jet", "F-22A: HURT, SHOT OUT, OUT OF FUEL  (ARCADE)",
             "ARCADE: next to no health left; from " +
                 fixed(each_s(PlaneId::F22A, Trouble::NearlyDead, From::Yours), 1) +
                 " s shot out; then out of fuel",
             jet);
    }
    {
        Busy b = busy_planes();
        Hearing hear(engines, p);
        hear.guns(kit, HearMode::Arcade);
        for (int t = 0; t < 10 * kSecond; ++t) {
            busy_trouble(b, t);
            if (t % 150 >= 60) {
                hear.fire();
            }
            hear.tick(b.bodies, b.rules, over(b.bodies[0], HearMode::Arcade),
                      static_cast<std::uint32_t>(t));
        }
        most = std::max(most, hear.most());
        cut += hear.cut();
        const double turned = 20.0 * std::log10(hear.limiter().lowest_q24() / 16'777'216.0);
        keep("hurt-busy", "NINE PLANES, YOUR GUNS, TROUBLE ALL ROUND  (ARCADE)",
             "ARCADE: yours nearly dead and your guns, eight others whole, rough, dying and "
             "howling down, " +
                 std::to_string(hear.voices()) + " voices at most",
             hear.take(), "  turned down by " + fixed(std::abs(turned), 1) + " dB at most");
    }

    // ---- Measures ----
    EngineFaults worst;
    worst.miss = kUnity / 4;
    worst.cough = kUnity;
    worst.knock = kUnity;
    worst.bang = static_cast<std::int32_t>(std::lround(p.backfire * kUnity));
    EngineFaults dying;
    dying.end = EngineEnd::ShotOut;
    dying.end_ms = 5'000;
    double over_by = 0.0;
    // A hard fight: two nearly dead, two dying, five whole.
    const std::vector<EngineFaults> hard{{}, {}, {}, {}, {}, worst, worst, dying, dying};
    const auto nine = [](const EngineFaults& f) { return std::vector<EngineFaults>(9, f); };
    for (const bool model : {true, false}) {
        // (on the model only with a custom spec for the Merlin: every engine plays its recipe)
        if (model && !engines.specs[static_cast<std::size_t>(EngineFamily::Merlin)]) {
            continue;
        }
        const double whole = cost_percent(engines, nine({}), model);
        const double some = cost_percent(engines, hard, model);
        const double rough = cost_percent(engines, nine(worst), model);
        const double dead = cost_percent(engines, nine(dying), model);
        over_by = std::max(over_by, some - whole);
        numbers += std::string("  nine engines on ") + (model ? "the model" : "their recipes") +
                   ", mixed: whole " + fixed(whole, 2) +
                   "% of a core, two nearly dead and two dying " + fixed(some, 2) +
                   "%, all nearly dead " + fixed(rough, 2) + "%, all dying " + fixed(dead, 2) +
                   "%\n";
    }
    numbers += "  gliding: the wind and the propeller " + fixed(glide_cost(engines, 1, true), 2) +
               "% of a core; eight falling planes' winds " +
               fixed(glide_cost(engines, 8, false), 2) + "%\n";
    // Your howl against your own crash, the softest look of it: the loudest 125 ms of each, for the
    // twins and the loudest singles.
    // And how harsh each howl is, its share over 5 kHz as it races. On the engine model, against
    // before it did (-55 dB at least, a muffled engine's being next to nothing): a crackle's is 6
    // to 14 dB over it. A recipe's own top rises with its revs (the P-38's turbos by 8.5 dB), so on
    // its recipe it's against the same howl made at half the level, which nothing could cut.
    Engines soft;
    load_engines(base, soft);
    for (Recipe& r : soft.kept) {
        for (RecipeVoice& v : r.voices) {
            v.gain /= 2;
        }
    }
    double howl_over_crash = -99.0;
    double harsher = -99.0;
    double harsher_recipe = -99.0;
    double single_over_crash = -99.0;
    for (const PlaneId plane : {PlaneId::Bf110C, PlaneId::Ki45, PlaneId::Mosquito6, PlaneId::P38F,
                                PlaneId::Beaufighter1, PlaneId::P51B, PlaneId::Spitfire9}) {
        const Samples howl = fly(plane, Trouble::Howling, From::Yours, HearMode::Arcade);
        const double loud = loudest_125(howl, 0, howl.size());
        const auto over_5k = [](const Samples& of, double from, double to) {
            Samples s(of.begin() + static_cast<std::ptrdiff_t>(samples_at(from)),
                      of.begin() + static_cast<std::ptrdiff_t>(samples_at(to)));
            // Its ends eased over 0.1 s: cut square they would be all the harshness there is.
            const std::size_t n = samples_at(0.1);
            for (std::size_t i = 0; i < n; ++i) {
                const double share = 0.5 - 0.5 * std::cos(3.14159265 * static_cast<double>(i) /
                                                          static_cast<double>(n));
                s[i] = static_cast<std::int16_t>(s[i] * share);
                std::int16_t& last = s[s.size() - 1 - i];
                last = static_cast<std::int16_t>(last * share);
            }
            return band_share_db(s, 5'000.0, 24'001.0);
        };
        if (engines.recipes.on_model(engine_sound(plane, Outfit{}))) {
            harsher = std::max(harsher,
                               over_5k(howl, 4.5, 6.0) - std::max(-55.0, over_5k(howl, 0.3, 1.4)));
        } else {
            const Samples half =
                fly_on(soft, plane, Trouble::Howling, From::Yours, HearMode::Arcade);
            harsher_recipe =
                std::max(harsher_recipe, over_5k(howl, 4.5, 6.0) - over_5k(half, 4.5, 6.0));
        }
        for (const float angle : {60.0f, 30.0f, 7.0f}) {
            Flight f(kit, p, HearMode::Arcade, 20.0f, 0.0f, {true, true}, plane);
            f.run_for(0.2);
            f.bombs().crash_you(angle);
            do {
                f.tick();
            } while (!f.quiet());
            const Samples crash = f.take();
            double& most_over = plane_type(plane).engines > 1 ? howl_over_crash : single_over_crash;
            most_over = std::max(most_over, loud - loudest_125(crash, 0, crash.size()));
        }
    }
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    const auto guard = [&](const std::string& what, bool held, bool counts = true) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: the hurt engines' guard failed: %s", what.c_str());
            result = counts ? 1 : result;
        }
    };
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    guard("no click: the biggest step " + fixed(100.0 * share, 0) + "% of its file's peak",
          share <= kMaxShare);
    guard("and none sharper than a backfire's crack: a step of " + fixed(step, 0) + " at most",
          step <= kMaxStep);
    guard("no sample is cut flat inside an engine: " + std::to_string(cut), cut == 0);
    if (harsher > -99.0) { // (one on the model)
        guard("a howl is no harsher than the engine was: " + signed_db(harsher) +
                  " over 5 kHz at most",
              harsher <= 3.0);
    }
    if (harsher_recipe > -99.0) { // (one on its recipe)
        guard("a howl is no harsher than at half the level inside: " + fixed(harsher_recipe, 2) +
                  " dB over 5 kHz at most",
              harsher_recipe <= kMostHarsher);
    }
    guard("a twin's howl stays under its own crash: " + fixed(howl_over_crash, 1) + " dB at most",
          howl_over_crash < 0.0);
    numbers += "        (a single's, as approved: " + signed_db(single_over_crash) + " at most)\n";
    guard("two nearly dead and two dying of nine cost at most " + fixed(kMostOver, 0) +
              "% of a core over nine whole: " + fixed(over_by, 2) + "%",
          over_by <= kMostOver, false);
    return result;
}

} // namespace wof::game
