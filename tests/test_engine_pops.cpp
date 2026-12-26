#include "core/engine_pops.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/balance.hpp"
#include "core/damage.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_sound.hpp"
#include "core/engine_spec.hpp"
#include "core/hash.hpp"
#include "core/iso.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr int kFrame = kSampleRate / 60; // a tick's samples

std::optional<std::string> asset(const std::string& file) {
    std::ifstream in(std::filesystem::path(WOF_ASSETS_DIR) / "sound" / file, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(in), {});
}

// The game's own engines, every one on its recipe; and the engine model's, as its specs are kept in
// tests/engines/.
struct Engines {
    std::array<Recipe, kEngineFamilies> kept{};
    std::array<std::optional<EngineSpec>, kEngineFamilies> specs{};
    EngineRecipes recipes;

    Engines() {
        const EngineSpecSource source = [](std::string_view f) -> std::optional<std::string> {
            std::ifstream in(std::filesystem::path(WOF_ENGINE_SPECS_DIR) /
                                 (std::string(f) + ".txt"),
                             std::ios::binary);
            if (!in) {
                return std::nullopt;
            }
            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        for (std::size_t i = 0; i < kept.size(); ++i) {
            const auto family = static_cast<EngineFamily>(i);
            const auto text = asset(family_recipe(family) + ".txt");
            REQUIRE(text);
            RecipeParse parse = parse_recipe(*text);
            REQUIRE(parse.ok());
            kept[i] = std::move(parse.recipe);
            recipes.recipe[i] = &kept[i];
            if (const auto spec = source(family_id(family))) {
                const EngineSpecParse read = parse_engine_spec(*spec, source);
                REQUIRE(read.ok());
                specs[i] = read.spec;
            }
        }
    }
    Engines(const Engines&) = delete;
    Engines& operator=(const Engines&) = delete;
};
const Engines& engines() {
    static const Engines all;
    return all;
}

// Every piston family, each on a plane of its own and the engine step it has it at.
struct Popping {
    EngineFamily family;
    PlaneId plane;
    int step = 0;
};
constexpr std::array<Popping, 23> kPop{
    {{EngineFamily::Merlin, PlaneId::Spitfire1},   {EngineFamily::Merlin2Stage, PlaneId::Spitfire9},
     {EngineFamily::Db60x, PlaneId::Bf109G6},      {EngineFamily::Bmw801, PlaneId::Fw190A8},
     {EngineFamily::DoubleWasp, PlaneId::F6F3},    {EngineFamily::DoubleWaspTurbo, PlaneId::P47D},
     {EngineFamily::Kotobuki, PlaneId::Ki27b},     {EngineFamily::Sakae, PlaneId::A6M2},
     {EngineFamily::SakaeStacks, PlaneId::A6M5},   {EngineFamily::Ha109, PlaneId::Ki44},
     {EngineFamily::Homare, PlaneId::Ki84},        {EngineFamily::Wasp, PlaneId::P26A},
     {EngineFamily::TwinWasp, PlaneId::F4F4},      {EngineFamily::Cyclone, PlaneId::P36A, 3},
     {EngineFamily::Mercury, PlaneId::Gladiator1}, {EngineFamily::Hercules, PlaneId::Beaufighter1},
     {EngineFamily::Allison, PlaneId::P40E},       {EngineFamily::AllisonTurbo, PlaneId::P38F},
     {EngineFamily::Jumo, PlaneId::Ju87D},         {EngineFamily::Jumo213, PlaneId::Fw190D9},
     {EngineFamily::Kestrel, PlaneId::Fury1},      {EngineFamily::BmwVI, PlaneId::He51B},
     {EngineFamily::Sabre, PlaneId::Tempest5}}};
static_assert(kPop.size() + 1 == static_cast<std::size_t>(kEngineFamilies),
              "every family but the jet");

// Planes heard by the game's planner and played by its mixer; with `lines` off, the recipes as they
// were before they popped.
struct Sky {
    Rules rules;
    std::vector<Body> bodies;
    SoundParams p;
    HearMode mode = HearMode::Arcade;
    int you = 0;
    int eye = 0;
    std::uint32_t tick = 0;
    std::uint32_t own = 0; // your own ticks ahead, in a `joined` game
    bool joined = false;
    std::array<Recipe, kEngineFamilies> kept = engines().kept;
    EngineRecipes recipes = engines().recipes;
    EngineListen listen;
    Mixer mixer{48, 8};
    std::array<VoiceId, kEngineSlots> voice{};
    std::array<int, kEngineSlots> body{};
    std::vector<VoiceParams> sent = std::vector<VoiceParams>(kEngineSlots);
    int sets = 0;
    int most_voices = 0;
    std::vector<std::int16_t> out; // both sides

    explicit Sky(bool lines = true) {
        body.fill(-1);
        for (std::size_t i = 0; i < kept.size(); ++i) {
            if (!lines) {
                kept[i].afterfire = {};
            }
            recipes.recipe[i] = &kept[i];
        }
    }
    Sky(const Sky&) = delete;
    Sky& operator=(const Sky&) = delete;

    std::size_t add(PlaneId plane, float x = 0.0f, float throttle = 1.0f, int step = 0) {
        Body b;
        b.type = static_cast<std::uint8_t>(plane);
        if (step > 0) {
            b.fit = static_cast<std::int8_t>(rules.fits.size());
            rules.add_fit(Fit{plane, outfit_with(FitPart::Engine, step)});
        }
        b.x = x;
        b.z = 100.0f;
        b.throttle = throttle;
        repair(b, plane_of(rules, b).damage);
        b.speed_u_s = level(b, throttle);
        bodies.push_back(b);
        return bodies.size() - 1;
    }
    [[nodiscard]] float level(const Body& b, float throttle) const {
        const PlaneRules& plane = plane_of(rules, b);
        return level_speed_u_s(plane.aero, plane.flight, throttle);
    }
    void frame() {
        ++tick;
        const Body& e = bodies[static_cast<std::size_t>(eye)];
        Listener l;
        l.you = you;
        l.eye = eye;
        l.xf = make_view(to_screen(e.x, e.y, e.z), e.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        l.mode = mode;
        std::vector<EngineAction> actions;
        listen.plan(bodies, rules, l, recipes, p, actions,
                    joined ? RevsClocks::client(tick + own, tick) : RevsClocks::world(tick),
                    RevsParams{}, 40);
        for (const EngineAction& a : actions) {
            const auto s = static_cast<std::size_t>(a.slot);
            if (a.kind == EngineAction::Kind::Stop) {
                body[s] = -1;
                mixer.stop(voice[s]);
                continue;
            }
            body[s] = a.body;
            sent[s] = a.params;
            if (a.kind == EngineAction::Kind::Set) {
                ++sets;
                mixer.set(voice[s], a.params);
                continue;
            }
            PlayOptions how;
            how.seed = a.seed;
            const auto f = static_cast<std::size_t>(a.family);
            voice[s] = a.model ? mixer.play_engine(build_engine(*engines().specs[f], a.row), a.row,
                                                   a.engines, a.seeds, a.params, how)
                               : mixer.play_continuous(*recipes.recipe[f], a.params, how);
        }
        const std::size_t at = out.size();
        out.resize(at + 2 * kFrame);
        mixer.mix(out.data() + at, kFrame);
        most_voices = std::max(most_voices, mixer.active());
    }
    // `seconds` of it, `step` before each tick with the seconds so far.
    void run(double seconds, const std::function<void(double)>& step = {}) {
        const int from = static_cast<int>(tick);
        for (int t = 0; t < static_cast<int>(std::lround(seconds * 60.0)); ++t) {
            if (step) {
                step(static_cast<double>(static_cast<int>(tick) - from) / 60.0);
            }
            frame();
        }
    }
    [[nodiscard]] const VoiceParams& of(int b) const {
        const auto it = std::find(body.begin(), body.end(), b);
        REQUIRE(it != body.end());
        return sent[static_cast<std::size_t>(it - body.begin())];
    }
};

// What the lines add to a flight: the same one with them less without. Flown by `fly` in both.
struct Added {
    std::vector<int> pops; // a side each, as mixed
    int sets_with = 0;
    int sets_without = 0;
    int voices_with = 0;
    int voices_without = 0;

    [[nodiscard]] int most(double from, double to) const {
        int v = 0;
        for (auto i = static_cast<std::size_t>(from * 2 * kSampleRate);
             i < std::min(pops.size(), static_cast<std::size_t>(to * 2 * kSampleRate)); ++i) {
            v = std::max(v, std::abs(pops[i]));
        }
        return v;
    }
    // All of it, as an energy.
    [[nodiscard]] double energy() const {
        double e = 0.0;
        for (const int v : pops) {
            e += static_cast<double>(v) * v;
        }
        return e;
    }
    // How many start in there: something after 20 ms of nothing.
    [[nodiscard]] int many(double from, double to) const {
        int n = 0;
        int quiet = 1 << 20;
        for (auto i = static_cast<std::size_t>(from * 2 * kSampleRate);
             i < std::min(pops.size(), static_cast<std::size_t>(to * 2 * kSampleRate)); ++i) {
            if (pops[i] != 0) {
                n += quiet > 2 * kSampleRate / 50 ? 1 : 0;
                quiet = 0;
            } else {
                ++quiet;
            }
        }
        return n;
    }
};
Added added(const std::function<void(Sky&)>& fly) {
    Sky with(true);
    Sky without(false);
    fly(with);
    fly(without);
    REQUIRE(with.out.size() == without.out.size());
    Added a;
    a.pops.resize(with.out.size());
    for (std::size_t i = 0; i < with.out.size(); ++i) {
        a.pops[i] = with.out[i] - without.out[i];
    }
    a.sets_with = with.sets;
    a.sets_without = without.sets;
    a.voices_with = with.most_voices;
    a.voices_without = without.most_voices;
    return a;
}

double db(double ratio) {
    return 20.0 * std::log10(std::max(ratio, 1e-9));
}

} // namespace

TEST_CASE(
    "An afterfire line gives a recipe its pops, as a spec's does; every piston family has one, "
    "and the jet and the fallback recipe don't") {
    const auto line = [](const std::string& text) {
        return parse_recipe("sound 1\nlength 1\nloop\n" + text + "\nvoice sine\npitch 100\n");
    };
    const RecipeParse whole = line("afterfire 0.3 rate 6 for 2 muffle 720");
    REQUIRE(whole.ok());
    CHECK(whole.recipe.afterfire == RecipeAfterfire{19661, 6'000, 2'000, 720'000});
    const RecipeParse plain = line("afterfire 0.5");
    REQUIRE(plain.ok());
    CHECK(plain.recipe.afterfire == RecipeAfterfire{kUnity / 2, 4'000, 1'500, 0});
    CHECK(line("").recipe.afterfire == RecipeAfterfire{});
    CHECK(line("afterfire 0.3 muffle 100 rate 1").ok()); // in any order
    for (const auto& [text, said] : std::vector<std::pair<std::string, std::string>>{
             {"afterfire", "size is a share"},
             {"afterfire 1.1", "size is a share"},
             {"afterfire 0.3 rate 21", "1 to 20"},
             {"afterfire 0.3 for 0.1", "0.2 to 5"},
             {"afterfire 0.3 muffle 5000", "100 to 4000"},
             {"afterfire 0.3 rate", "is written like"},
             {"afterfire 0.3 often 4", "is written like"},
             {"afterfire 0.3 rate 4 rate 5", "\"rate\" twice"},
             {"afterfire 0.3\nafterfire 0.4", "one afterfire"}}) {
        CAPTURE(text);
        const RecipeParse bad = line(text);
        REQUIRE(bad.errors.size() == 1);
        CHECK(bad.errors[0].message.find(said) != std::string::npos);
    }
    // A one-shot has no throttle.
    const RecipeParse shot = parse_recipe("sound 1\nlength 1\nafterfire 0.3\nvoice noise\n");
    REQUIRE(shot.errors.size() == 1);
    CHECK(shot.errors[0].line == 3);

    for (std::size_t i = 0; i < engines().kept.size(); ++i) {
        const auto family = static_cast<EngineFamily>(i);
        CAPTURE(family_id(family));
        CHECK((engines().kept[i].afterfire.size > 0) == (family != EngineFamily::Jet));
        CHECK_FALSE(engines().recipes.model[i]); // on its recipe
        // Those there was a spec for pop by its line.
        if (const std::optional<EngineSpec>& spec = engines().specs[i]) {
            const RecipeAfterfire& a = engines().kept[i].afterfire;
            CHECK(a.size == spec->afterfire);
            CHECK(a.rate_mhz == spec->afterfire_mhz);
            CHECK(a.ms == spec->afterfire_ms);
            CHECK(a.muffle_mhz == spec->turbo_mhz);
        }
    }
    const auto fallback = asset(std::string(kDefaultEngineRecipe) + ".txt");
    REQUIRE(fallback);
    CHECK(parse_recipe(*fallback).recipe.afterfire == RecipeAfterfire{});
    // The turbos' alone go through their turbines, and the turbo Allison's are the smallest.
    const auto of = [](EngineFamily f) {
        return engines().kept[static_cast<std::size_t>(f)].afterfire;
    };
    for (const auto& [family, plane, step] : kPop) {
        CHECK((of(family).muffle_mhz > 0) ==
              (family == EngineFamily::AllisonTurbo || family == EngineFamily::DoubleWaspTurbo));
        CHECK((family == EngineFamily::AllisonTurbo ||
               of(family).size > of(EngineFamily::AllisonTurbo).size));
    }
}

TEST_CASE("With no pop sounding a recipe engine is sample for sample as without its line: at any "
          "steady throttle, and again once a pop has rung out") {
    for (const auto& [family, plane, step] : kPop) {
        for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
            CAPTURE(family_id(family));
            CAPTURE(static_cast<int>(mode));
            const Added a = added([&](Sky& s) {
                s.mode = mode;
                s.add(plane, 0.0f, 1.0f, step);
                s.run(3.0);
                s.run(5.0, [&](double) { s.bodies[0].throttle = 0.0f; }); // chopped, at speed
                s.bodies[0].speed_u_s = s.level(s.bodies[0], 0.0f);
                s.run(1.0);
                s.run(3.0, [&](double at) {
                    s.bodies[0].throttle = static_cast<float>(std::min(1.0, at));
                });
            });
            CHECK(a.most(0.0, 3.0) == 0); // full throttle
            CHECK(a.most(3.0, 8.0) > 100);
            CHECK(a.most(8.5, 12.0) == 0); // level again, idling, and opened up: not a sample
            CHECK(a.voices_with == a.voices_without);
        }
    }
}

TEST_CASE("They pop when the Merlin does: after a chop, in a dive with the throttle back, and "
          "slowing from cruise with it shut; not otherwise") {
    for (const auto& [family, plane, step] : kPop) {
        CAPTURE(family_id(family));
        const auto many = [&, plane = plane, step = step](const std::function<void(Sky&)>& fly) {
            int n = 0;
            const Added a = added([&](Sky& s) {
                s.add(plane, 0.0f, 1.0f, step);
                fly(s);
            });
            n = a.many(0.0, 60.0);
            return n;
        };
        const auto hold = [](Sky& s, float throttle, float share, double seconds) {
            s.bodies[0].throttle = throttle;
            const FlightParams& f = plane_of(s.rules, s.bodies[0]).flight;
            const float level = s.level(s.bodies[0], throttle);
            s.bodies[0].speed_u_s = level + share * (f.dive_limit_u_s - level);
            s.run(seconds);
        };
        // A chop to idle, at the speed it settles to: only the chop's, over in a second and a half.
        const Added chop = added([&](Sky& s) {
            s.add(plane, 0.0f, 1.0f, step);
            s.run(1.0);
            hold(s, 0.0f, 0.0f, 6.0);
        });
        CHECK(chop.many(1.0, 3.0) >= 1);
        CHECK(chop.many(3.2, 7.0) == 0);
        // Dived with it shut: all the way down, more of them the faster.
        CHECK(many([&](Sky& s) { hold(s, 0.0f, 1.0f, 6.0); }) >= 8);
        // Slowing from its top speed with it shut (decided 51): once the chop's own are over (1.5 s
        // after it's shut), the slowing's. (A Spitfire IX takes 19 s to slow; 12 here.)
        const Added slowing = added([&](Sky& s) {
            s.add(plane, 0.0f, 1.0f, step);
            s.run(0.5);
            const float top = s.bodies[0].speed_u_s;
            const float slow = s.level(s.bodies[0], 0.0f);
            s.run(12.0, [&](double at) {
                s.bodies[0].throttle = 0.0f;
                s.bodies[0].speed_u_s = top + (slow - top) * static_cast<float>(at / 12.0);
            });
        });
        CHECK(slowing.many(0.5 + 1.6, 12.5) >= 1);
        // Not at any steady throttle flown level, in a dive with it open, or eased back slowly.
        for (const float throttle : {0.0f, 0.3f, 0.6f, 1.0f}) {
            CAPTURE(throttle);
            CHECK(many([&](Sky& s) {
                      s.bodies[0].throttle = throttle;
                      hold(s, throttle, 0.0f, 4.0);
                  }) == 0);
        }
        CHECK(many([&](Sky& s) { hold(s, 0.5f, 1.0f, 4.0); }) == 0);
        CHECK(many([&](Sky& s) {
                  s.run(5.0, [&](double at) {
                      s.bodies[0].throttle = static_cast<float>(1.0 - 0.5 * at / 5.0);
                      s.bodies[0].speed_u_s = s.level(s.bodies[0], s.bodies[0].throttle);
                  });
              }) == 0);
    }
}

TEST_CASE("Their pops are the Merlin's own: as many, and as loud over their engine, each by its "
          "line's size") {
    // The two layers alone, twenty seconds of a dive: a recipe's against a Merlin's model with its
    // cylinders still.
    const EngineSpec& merlin = *engines().specs[static_cast<std::size_t>(EngineFamily::Merlin)];
    EngineBuild still = build_engine(merlin, EngineRow{3000, 0, 0, 0});
    still.events = 0;
    const EngineInputs dive{600 * kUnity, 0, kUnity, 200};
    const auto layer = [&](const EngineBuild& b, const EngineInputs& in) {
        EngineModel m;
        m.start(b, 7, in);
        std::vector<std::int16_t> out(20 * kSampleRate);
        m.render(out.data(), static_cast<int>(out.size()));
        CHECK(m.cut() == 0);
        return out;
    };
    // By their energy. All are drawn alike here (one seed, one rate), so they're the same pops at
    // the same moments, and within 0.3 dB of their size's share. Their loudest one's peak isn't: up
    // to 1.7 dB off here and 3.6 over a dozen seeds, by the turbulence that happens to lie under
    // it.
    const auto energy = [](const std::vector<std::int16_t>& s) {
        double e = 0.0;
        for (const std::int16_t x : s) {
            e += static_cast<double>(x) * x;
        }
        return std::sqrt(e / static_cast<double>(s.size()));
    };
    const double theirs = energy(layer(still, dive));
    for (const auto& [family, plane, step] : kPop) {
        CAPTURE(family_id(family));
        const Recipe& r = engines().kept[static_cast<std::size_t>(family)];
        const EngineSound e = engine_sound(plane, outfit_with(FitPart::Engine, step));
        const EngineBuild b = pops_build(r, e.rpm);
        CHECK(b.events == 0);
        CHECK(b.rated_rpm == e.rpm);
        const double mine =
            energy(layer(b, pops_inputs({e.rpm / 5 * kUnity, 0, kUnity, 1}, 0, kUnity)));
        const double share = db(static_cast<double>(r.afterfire.size) / merlin.afterfire);
        if (r.afterfire.muffle_mhz == 0) {
            CHECK(std::abs(db(mine / theirs) - share) < 0.5);
        } else {
            CHECK(db(mine / theirs) < share - 1.0); // behind its turbine
        }
        // (then up by what the balance takes off a recipe)
        CHECK(std::abs(db(static_cast<double>(kPopsOver) / kUnity) -
                       -db(static_cast<double>(recipe_balance(e, 1.0f).trim))) < 0.7);
    }
}

TEST_CASE(
    "Between its pops a recipe's layer is exactly nothing, and one with no plane never pops") {
    const Recipe& r = engines().kept[static_cast<std::size_t>(EngineFamily::Kestrel)];
    EngineModel m;
    m.start(pops_build(r, 2750), 3, pops_inputs({2750 * kUnity, kUnity, 0, 1}, 0, kUnity));
    std::vector<std::int16_t> s(2 * kSampleRate, 1);
    m.render(s.data(), static_cast<int>(s.size()));
    CHECK(std::all_of(s.begin(), s.end(), [](std::int16_t x) { return x == 0; }));
    // Chopped, then quiet again: exactly 0 once each has rung out.
    m.set(pops_inputs({1200 * kUnity, 0, 0, 1}, 0, kUnity));
    m.render(s.data(), static_cast<int>(s.size()));
    CHECK(std::any_of(s.begin(), s.end(), [](std::int16_t x) { return std::abs(x) > 500; }));
    std::vector<std::int16_t> after(kSampleRate, 1);
    m.render(after.data(), static_cast<int>(after.size()));
    CHECK(std::all_of(after.begin(), after.end(), [](std::int16_t x) { return x == 0; }));
    // As written, on the sheet or the board: no engine fires, so nothing pops.
    Mixer with(2, 1);
    Mixer without(2, 1);
    Recipe none = r;
    none.afterfire = {};
    VoiceParams v;
    const VoiceId a = with.play_continuous(r, v);
    const VoiceId b = without.play_continuous(none, v);
    std::vector<std::int16_t> x(2 * kSampleRate);
    std::vector<std::int16_t> y(2 * kSampleRate);
    v.rpm = 0.3f;
    with.set(a, v);
    without.set(b, v);
    with.mix(x.data(), kSampleRate);
    without.mix(y.data(), kSampleRate);
    CHECK(x == y);
}

TEST_CASE("A change in what it pops by alone leaves the recipe's glides as they were") {
    const Recipe& r = engines().kept[static_cast<std::size_t>(EngineFamily::Allison)];
    Recipe none = r;
    none.afterfire = {};
    Mixer with(2, 1);
    Mixer without(2, 1);
    VoiceParams v;
    v.muffle_hz = 1'500.0f;
    v.pops = {3000 * kUnity, kUnity, 0, 1};
    const VoiceId a = with.play_continuous(r, v);
    const VoiceId b = without.play_continuous(none, v);
    const auto both = [&](int frames) {
        std::vector<std::int16_t> x(static_cast<std::size_t>(2 * frames));
        std::vector<std::int16_t> y = x;
        with.mix(x.data(), frames);
        without.mix(y.data(), frames);
        return x == y;
    };
    CHECK(both(5'000));
    for (int k = 0; k < 40; ++k) {
        CAPTURE(k);
        // Everything of the recipe's glides somewhere new; and a few samples on, its revs move.
        v.pitch = k % 2 == 0 ? 1.1f : 0.95f;
        v.rpm = k % 3 == 0 ? 0.8f : 0.9f;
        v.gain = k % 2 == 0 ? 0.5f : 0.9f;
        v.pan = k % 2 == 0 ? -0.4f : 0.6f;
        v.muffle_hz = k % 2 == 0 ? 900.0f : 4'000.0f;
        with.set(a, v);
        without.set(b, v);
        CHECK(both(37 + 5 * k));
        v.pops.rpm -= 20 * kUnity;
        with.set(a, v);
        CHECK(both(700));
    }
}

TEST_CASE("A plane drifting past is sent the same of all but its pops, on the same ticks, as if it "
          "had none") {
    // Its pan, distance and Doppler creep by less than is worth sending most ticks, as its revs
    // fall and its overrun moves: sent early beside those, they'd start the recipe's glides early
    // too.
    const auto told = [](bool lines) {
        Sky s(lines);
        s.add(PlaneId::Hurricane1);
        s.add(PlaneId::P40E, 80.0f);
        std::vector<std::pair<std::uint32_t, VoiceParams>> all;
        const FlightParams& f = plane_of(s.rules, s.bodies[1]).flight;
        s.run(6.0, [&](double at) {
            if (at > 0.0) {
                VoiceParams v = s.of(1);
                v.pops = {};
                if (all.empty() || !(all.back().second == v)) {
                    all.emplace_back(s.tick, v);
                }
            }
            Body& b = s.bodies[1];
            b.x += 0.03f;
            b.y += 0.21f;
            b.throttle = at < 1.0 ? 1.0f : 0.0f;
            b.speed_u_s = f.dive_limit_u_s - 12.0f * static_cast<float>(at);
        });
        CHECK(s.sets > 20);
        return all;
    };
    const auto with = told(true);
    const auto without = told(false);
    REQUIRE(with.size() == without.size());
    CHECK(std::equal(with.begin(), with.end(), without.begin()));
}

TEST_CASE("Heard as their engine is: through its gain, pan, muffle and Doppler, over 16 bits "
          "whole, and in no voice of their own") {
    const Recipe& full = engines().kept[static_cast<std::size_t>(EngineFamily::BmwVI)];
    const auto alone = [&](VoiceParams v, bool loud) {
        Recipe r = full;
        r.afterfire.size = loud ? kUnity : r.afterfire.size;
        Recipe none = r;
        none.afterfire = {};
        v.pops = {340 * kUnity, 0, kUnity, 1};
        Mixer with(2, 1);
        Mixer without(2, 1);
        (void)with.play_continuous(r, v);
        (void)without.play_continuous(none, v);
        CHECK(with.active() == without.active());
        CHECK(with.engines_playing() == 0); // (none on the model)
        std::vector<std::int16_t> x(2 * 4 * kSampleRate);
        std::vector<std::int16_t> y = x;
        with.mix(x.data(), 4 * kSampleRate);
        without.mix(y.data(), 4 * kSampleRate);
        CHECK(with.engines_cut() == 0);
        std::vector<int> pops(x.size());
        for (std::size_t i = 0; i < x.size(); ++i) {
            pops[i] = x[i] - y[i];
        }
        return pops;
    };
    const auto most = [](const std::vector<int>& s, std::size_t side) {
        int v = 0;
        for (std::size_t i = side; i < s.size(); i += 2) {
            v = std::max(v, std::abs(s[i]));
        }
        return static_cast<double>(v);
    };
    VoiceParams v;
    const std::vector<int> plain = alone(v, false);
    CHECK(most(plain, 0) > 2'000);
    v.gain = 0.5f;
    CHECK(most(alone(v, false), 0) == doctest::Approx(most(plain, 0) / 2).epsilon(0.01));
    v.gain = 1.0f;
    v.pan = 1.0f;
    CHECK(most(alone(v, false), 0) < 5.0);
    v.pan = 0.0f;
    v.muffle_hz = 200.0f;
    CHECK(most(alone(v, false), 0) < 0.7 * most(plain, 0));
    v.muffle_hz = kOpenHz;
    // As big as a line allows, over its engine at full throttle, more than 16 bits hold: turned
    // down after, it comes out as it went in, nothing held flat.
    v.gain = 0.25f;
    const double small = most(alone(v, false), 0);
    CHECK(most(alone(v, true), 0) ==
          doctest::Approx(small * kUnity / full.afterfire.size).epsilon(0.05));
    // Doppler: higher, so over sooner.
    v.pitch = 1.5f;
    VoiceParams still;
    still.gain = 0.25f;
    CHECK(alone(v, false) != alone(still, false));
}

TEST_CASE("One that's stopped, dead or gliding never pops; a hurt one keeps its own coughs, and "
          "pops too") {
    for (const auto& [family, plane, step] : kPop) {
        CAPTURE(family_id(family));
        const auto dive = [&, plane = plane, step = step](const std::function<void(Body&)>& hurt) {
            return added([&](Sky& s) {
                s.add(plane, 0.0f, 1.0f, step);
                s.run(1.0);
                hurt(s.bodies[0]);
                s.bodies[0].throttle = 0.0f;
                s.bodies[0].speed_u_s = plane_of(s.rules, s.bodies[0]).flight.dive_limit_u_s;
                s.run(5.0);
            });
        };
        CHECK(dive([](Body&) {}).many(1.0, 6.0) >= 6);
        // Switched off, out of fuel, shot out (both of a twin's), and going down with a good
        // engine.
        CHECK(dive([](Body& b) { b.engine_on = false; }).many(0.0, 6.0) == 0);
        CHECK(dive([](Body& b) {
                  b.fuel = 0.0f;
                  b.engine_on = false;
              }).many(0.0, 6.0) == 0);
        CHECK(dive([](Body& b) {
                  b.damage.engine = 0.0f;
                  b.damage.engine2 = 0.0f;
                  b.engine_on = false;
              }).many(0.0, 6.0) == 0);
        CHECK(dive([](Body& b) {
                  b.engine_on = false;
                  b.damage.going_down = true;
                  b.damage.fall = Fall::Pilot;
              }).many(0.0, 6.0) == 0);
        // Hurt: what the line adds is only pops, so its misses and backfires are as they were.
        const Added rough = dive([](Body& b) { b.damage.engine *= 0.2f; });
        CHECK(rough.many(1.0, 6.0) >= 6);
        CHECK(rough.most(0.0, 1.0) == 0);
    }
    // One of a twin's gone: the other's pops alone.
    const auto left = [](bool both) {
        return added([&](Sky& s) {
                   s.add(PlaneId::P38F);
                   s.bodies[0].damage.engine2 = both ? s.bodies[0].damage.engine2 : 0.0f;
                   s.bodies[0].throttle = 0.0f;
                   s.bodies[0].speed_u_s = plane_of(s.rules, s.bodies[0]).flight.dive_limit_u_s;
                   s.run(12.0);
               })
            .energy();
    };
    CHECK(left(false) > 0.0);
    CHECK(left(true) > 1.3 * left(false));
}

TEST_CASE("Another plane's pops are heard by the same rules, and a joined game's as the host's") {
    const auto beside = [](float away) {
        return added([&](Sky& s) {
            s.add(PlaneId::Hurricane1);
            s.bodies[0].engine_on = false;
            s.add(PlaneId::Tempest5, away);
            s.run(1.0);
            s.bodies[1].throttle = 0.0f;
            s.bodies[1].speed_u_s = plane_of(s.rules, s.bodies[1]).flight.dive_limit_u_s;
            s.run(5.0);
        });
    };
    const int near = beside(20.0f).most(1.0, 6.0);
    const int far = beside(600.0f).most(1.0, 6.0);
    CHECK(near > 200);
    CHECK(far < near * 7 / 10);
    CHECK(far > 0);
    // Joined, your own clock runs ahead: what each plane pops by is the same, tick by tick.
    const auto flown = [](bool joined) {
        Sky s;
        s.joined = joined;
        s.own = joined ? 40 : 0;
        s.add(PlaneId::P40E);
        s.add(PlaneId::Fury1, 60.0f);
        std::vector<PopsHeard> all;
        s.run(6.0, [&](double at) {
            if (at > 0.0) {
                all.push_back(s.of(0).pops);
                all.push_back(s.of(1).pops);
            }
            for (Body& b : s.bodies) {
                b.throttle = at < 2.0 ? 1.0f : 0.0f;
            }
        });
        return all;
    };
    CHECK(flown(false) == flown(true));
}

TEST_CASE("With every engine of the pool in use one on the model has its place, and a recipe plays "
          "on without its pops") {
    const Recipe& r = engines().kept[static_cast<std::size_t>(EngineFamily::Sabre)];
    const EngineSpec& merlin = *engines().specs[static_cast<std::size_t>(EngineFamily::Merlin)];
    const EngineRow row{3000, 3, 4770, 3280};
    Mixer m(kEngineModelVoices + 10, 1);
    VoiceParams v;
    v.gain = 0.01f;
    v.pops = {740 * kUnity, 0, kUnity, 1};
    v.model[0] = {3000 * kUnity, kUnity, 0, 150};
    const VoiceId first = m.play_continuous(r, v);
    for (int k = 0; k < kEngineModelVoices; ++k) {
        CAPTURE(k);
        CHECK(m.play_engine(build_engine(merlin, row), row, 1, {1, 2}, v).valid());
    }
    CHECK(m.engines_playing() == kEngineModelVoices);
    CHECK(m.playing(first)); // its pops given up, not its voice
    const VoiceId last = m.play_continuous(r, v);
    CHECK(last.valid()); // none to spare for its pops
    std::vector<std::int16_t> out(2 * 4'096);
    m.mix(out.data(), 4'096);
    CHECK(m.playing(first));
    CHECK(m.playing(last));
    // Let go, it gives them back.
    Mixer one(2, 1);
    const VoiceId id = one.play_continuous(r, v);
    one.stop(id);
    std::vector<std::int16_t> tail(2 * kSampleRate);
    one.mix(tail.data(), kSampleRate);
    CHECK_FALSE(one.playing(id));
    for (int k = 0; k < 2 * kEngineModelVoices; ++k) {
        const VoiceId next = one.play_continuous(r, v);
        REQUIRE(next.valid());
        one.stop(next);
        one.mix(tail.data(), kSampleRate);
    }
}

TEST_CASE(
    "An engine upgrade that changes family plays the new family's recipe at once, and pops by "
    "its line") {
    int changes = 0;
    for (const EngineEntry& e : engine_entries()) {
        const EngineFamily was = engine_sound(e.plane, Outfit{}).family;
        const EngineFamily now = engine_sound(e.plane, outfit_with(FitPart::Engine, e.step)).family;
        if (now == was || now == EngineFamily::Jet || was == EngineFamily::Jet) {
            continue;
        }
        ++changes;
        CAPTURE(plane_type(e.plane).id);
        CAPTURE(e.step);
        // Refitted a second in, chopped a second later; with `silent`'s line taken away.
        const auto chop = [&](EngineFamily silent) {
            return added([&, plane = e.plane, step = e.step](Sky& s) {
                s.kept[static_cast<std::size_t>(silent)].afterfire = {};
                s.add(plane);
                s.run(1.0);
                s.bodies[0].fit = static_cast<std::int8_t>(s.rules.fits.size());
                s.rules.add_fit(Fit{plane, outfit_with(FitPart::Engine, step)});
                s.run(1.0);
                s.bodies[0].throttle = 0.0f;
                s.bodies[0].speed_u_s = s.level(s.bodies[0], 0.0f);
                s.run(3.5);
            });
        };
        const Added by_new = chop(was);
        CHECK(by_new.many(0.0, 2.0) == 0);
        CHECK(by_new.many(2.0, 5.5) >= 1);
        CHECK(by_new.many(5.2, 5.5) == 0);
        CHECK(chop(now).many(0.0, 5.5) == 0); // none by the old family's
    }
    CHECK(changes >= 5);
}

TEST_CASE("The pops are the same samples on every compiler (golden hashes)") {
    // Two seconds of each family's layer: chopped at a fifth of a second, then dived.
    constexpr std::array<std::uint64_t, 23> kHashes{
        5320656999365593108ull,  5320656999365593108ull,  6105947660948441816ull,
        254684685256307781ull,   15332610966645221377ull, 3662558916438132258ull,
        11102783526610506588ull, 16001109924169243238ull, 3906704301245895943ull,
        15173741682253481930ull, 1644581358561592226ull,  17803614107260192035ull,
        13248065968599296190ull, 16066736151807200331ull, 10468288793394741596ull,
        8916585848655651761ull,  764599839659638233ull,   13549318216866895091ull,
        3608449935578410046ull,  13249331673555055524ull, 15883727026676209085ull,
        9212340056387571177ull,  17759764772991260831ull};
    for (std::size_t k = 0; k < kPop.size(); ++k) {
        const auto& [family, plane, step] = kPop[k];
        CAPTURE(family_id(family));
        const EngineSound e = engine_sound(plane, outfit_with(FitPart::Engine, step));
        EngineModel m;
        m.start(pops_build(engines().kept[static_cast<std::size_t>(family)], e.rpm),
                engine_seed("pops", 0, 1), pops_inputs({e.rpm * kUnity, kUnity, 0, 1}, 0, kUnity));
        std::vector<std::int16_t> s(2 * kSampleRate);
        m.render(s.data(), kSampleRate / 5);
        m.set(pops_inputs({e.rpm / 2 * kUnity, 0, 0, 1}, 0, kUnity));
        m.render(s.data() + kSampleRate / 5, kSampleRate);
        m.set(pops_inputs({e.rpm / 6 * kUnity, 0, kUnity, 1}, 0, kUnity));
        m.render(s.data() + kSampleRate * 6 / 5, kSampleRate * 4 / 5);
        Fnv1a h;
        for (const std::int16_t x : s) {
            const auto u = static_cast<std::uint16_t>(x);
            h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
            h.add_byte(static_cast<std::uint8_t>(u >> 8u));
        }
        CHECK(h.value() == kHashes[k]);
    }
}
