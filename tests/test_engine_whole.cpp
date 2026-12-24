#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/damage.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/iso.hpp"
#include "core/mixer.hpp"
#include "core/view_xf.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Made whole again (#410): whatever was wrong with an engine, a repair, a Restart and a new battle
// each leave it as if nothing had been, heard through the listener and the mixer as the game has
// them, on the engine model and on a recipe, for a single and a twin.

namespace {

EngineSpec twelve() {
    EngineSpec spec;
    spec.events = 12;
    for (std::size_t e = 0; e < 12; ++e) {
        spec.event_angle[e] = static_cast<std::int32_t>(e) * 60'000;
        spec.event_cylinders[e][0] = static_cast<std::int8_t>(e);
    }
    return spec;
}

// Your own engine, from your cockpit: the listener's plan on a real mixer.
struct Hearing {
    Rules rules;
    Recipe recipe;
    EngineRecipes recipes;
    Mixer mixer{8, 1};
    EngineListen listen;
    std::array<VoiceId, kEngineSlots> voices{};
    std::vector<Body> bodies;
    std::uint32_t tick = 0;
    int refused = 0;

    Hearing(PlaneId plane, bool model) {
        recipe.loop = true;
        recipe.length = 48'000;
        recipe.rpm = 3000;
        RecipeVoice v;
        v.wave = Wave::Noise; // (a tone's two engines would beat, and their level with it)
        v.pitch = {150'000, 150'000, 0};
        v.gain = kUnity / 4;
        recipe.voices.push_back(v);
        recipes.recipe.fill(&recipe);
        if (model) {
            recipes.model.fill(true);
            recipes.idle_rpm.fill(600);
        }
        bodies.push_back(whole(plane));
    }
    [[nodiscard]] Body whole(PlaneId plane) const {
        Body b;
        b.type = static_cast<std::uint8_t>(plane);
        b.z = 100.0f;
        b.speed_u_s = 150.0f;
        b.throttle = 1.0f;
        repair(b, plane_of(rules, b).damage);
        return b;
    }
    // Frames a tick apart, and what the left side played, dBFS over the last second of them.
    double run(int ticks) {
        double sum = 1e-9;
        int count = 0;
        for (int t = 0; t < ticks; ++t) {
            ++tick;
            std::vector<EngineAction> out;
            Listener l;
            l.you = 0;
            l.eye = 0;
            l.xf = make_view(to_screen(bodies[0].x, bodies[0].y, bodies[0].z), bodies[0].z, 600.0f,
                             0.25f, 640, 360);
            l.view_w = 640.0f;
            listen.plan(bodies, rules, l, recipes, {}, out, RevsClocks::world(tick), RevsParams{},
                        8);
            for (const EngineAction& a : out) {
                VoiceId& v = voices[static_cast<std::size_t>(a.slot)];
                if (a.kind == EngineAction::Kind::Set) {
                    mixer.set(v, a.params);
                } else if (a.kind == EngineAction::Kind::Stop) {
                    mixer.stop(v);
                } else if (a.model) {
                    v = mixer.play_engine(build_engine(twelve(), a.row), a.row, a.engines, a.seeds,
                                          a.params);
                } else {
                    v = mixer.play_continuous(recipe, a.params);
                }
            }
            std::array<std::int16_t, 1600> block{};
            mixer.mix(block.data(), 800);
            if (t >= ticks - 60) {
                for (std::size_t i = 0; i < block.size(); i += 2) {
                    sum += static_cast<double>(block[i]) * block[i];
                    ++count;
                }
            }
        }
        return 10.0 * std::log10(sum / count / (32768.0 * 32768.0));
    }
};

enum class Wrong { Rough, LastFuel, ShotOut, BurntOut, Tank, Racing };
enum class Then { Repaired, Landed, Restart, NewBattle };

void go_wrong(Body& b, Wrong w) {
    Damage& d = b.damage;
    float& engine = d.engines > 1 ? d.engine2 : d.engine;
    switch (w) {
    case Wrong::Rough:
        engine *= 0.03f;
        break;
    case Wrong::LastFuel:
        b.fuel = 0.002f;
        break;
    case Wrong::ShotOut:
    case Wrong::BurntOut:
        engine = w == Wrong::BurntOut ? 0.0f : engine * 0.0f;
        d.burning[d.engines > 1 ? 1 : 0] = w == Wrong::BurntOut;
        d.burned = w == Wrong::BurntOut && d.engines < 2;
        b.engine_on = d.engines > 1;
        break;
    case Wrong::Tank:
        d.fuselage = 0.0f;
        b.fuel = 0.0f;
        b.engine_on = false;
        break;
    case Wrong::Racing:
        d.going_down = true;
        d.fall = Fall::Tail;
        b.engine_on = false;
        break;
    }
}

} // namespace

TEST_CASE(
    "A repair, a landing, a Restart and a new battle each leave an engine whole: every trouble, on "
    "the model and a recipe, a single and a twin") {
    struct Pair {
        PlaneId plane;
        PlaneId other; // the next battle's, on the same engine
    };
    for (const bool model : {true, false}) {
        for (const Pair pair : {Pair{PlaneId::Spitfire1, PlaneId::Hurricane1},
                                Pair{PlaneId::Bf110C, PlaneId::Bf110C}}) {
            for (const Wrong wrong : {Wrong::Rough, Wrong::LastFuel, Wrong::ShotOut,
                                      Wrong::BurntOut, Wrong::Tank, Wrong::Racing}) {
                for (const Then then :
                     {Then::Repaired, Then::Landed, Then::Restart, Then::NewBattle}) {
                    // Caught in the middle of it, and long after.
                    for (const int into : {20, 300}) {
                        CAPTURE(model);
                        CAPTURE(static_cast<int>(pair.plane));
                        CAPTURE(static_cast<int>(wrong));
                        CAPTURE(static_cast<int>(then));
                        CAPTURE(into);
                        Hearing h(pair.plane, model);
                        const double before = h.run(180);
                        REQUIRE(before > -60.0);
                        go_wrong(h.bodies[0], wrong);
                        (void)h.run(into);
                        if (then == Then::Landed) {
                            // The world stops as it lands (and its clock with it), then it takes
                            // off patched up.
                            h.bodies[0].outcome = Outcome::ReturnedHome;
                            for (int t = 0; t < 90; ++t) {
                                --h.tick;
                                (void)h.run(1);
                            }
                        } else if (then != Then::Repaired) {
                            h.tick = 0;
                        }
                        h.bodies[0] = h.whole(then == Then::NewBattle ? pair.other : pair.plane);
                        const double after = h.run(240);
                        CHECK(after == doctest::Approx(before).epsilon(0.03)); // (0.6 dB or so)
                        // And it is told of no fault any more.
                        CHECK(h.listen.voices()[0].sent.model[0].faults == EngineFaults{});
                        CHECK(h.listen.voices()[0].sent.model[1].faults == EngineFaults{});
                        CHECK(h.listen.voices()[0].sent.model[0].firing);
                        if (h.bodies[0].damage.engines > 1) {
                            CHECK(h.listen.voices()[0].sent.model[1].firing);
                        }
                    }
                }
            }
        }
    }
}
