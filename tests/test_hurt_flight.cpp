#include "core/hurt_flight.hpp"

#include <vector>

#include "core/engine_listen.hpp"

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("The hurt flight: each trouble as the game leaves a plane, heard in its own way") {
    const Rules rules;
    Recipe loop;
    loop.loop = true;
    loop.length = 48'000;
    EngineRecipes recipes;
    recipes.recipe.fill(&loop);
    for (const PlaneId plane : {PlaneId::Spitfire1, PlaneId::Bf110C, PlaneId::P40E}) {
        for (const HurtFlight::From from :
             {HurtFlight::From::Yours, HurtFlight::From::Beside, HurtFlight::From::Past}) {
            for (int k = 0; k < kTroubles; ++k) {
                const auto trouble = static_cast<Trouble>(k);
                CAPTURE(static_cast<int>(plane));
                CAPTURE(static_cast<int>(from));
                CAPTURE(k);
                HurtFlight f(rules, plane, Outfit{}, trouble, from);
                EngineListen listen;
                const int body = static_cast<int>(f.bodies().size()) - 1;
                const bool twin = f.bodies().back().damage.engines > 1;
                const std::size_t e = twin ? 1 : 0;
                EngineEnd end = EngineEnd::None;
                bool rough = false;
                float fastest = 0.0f;
                while (!f.over()) {
                    f.tick();
                    std::vector<EngineAction> out;
                    listen.plan(f.bodies(), f.rules(), f.listener(HearMode::Arcade), recipes,
                                f.heard_with({}), out, RevsClocks::world(f.clock()), RevsParams{},
                                40);
                    for (const EngineAction& a : out) {
                        if (a.body != body || a.kind == EngineAction::Kind::Stop) {
                            continue;
                        }
                        const EngineFaults& now = a.params.model[e].faults;
                        end = now.end != EngineEnd::None ? now.end : end;
                        rough = rough || now.miss > 0 || now.starve > 0;
                        fastest = std::max(fastest, a.params.rpm);
                        if (twin && trouble < Trouble::OutOfFuel) {
                            CHECK(a.params.model[0].faults == EngineFaults{}); // only the right one
                        }
                    }
                }
                const bool falls = trouble >= Trouble::Howling;
                CHECK((f.bodies().back().outcome != Outcome::Flying) == falls);
                // (an engine on fire is rough till it seizes)
                CHECK(rough ==
                      (trouble < Trouble::ShotOut || trouble == Trouble::BurntOut ||
                       (trouble == Trouble::OutOfFuel && from == HurtFlight::From::Yours)));
                CHECK((fastest > 1.05f) == (trouble == Trouble::Howling));
                const EngineEnd due =
                    trouble == Trouble::ShotOut || trouble == Trouble::FallingDead
                        ? EngineEnd::ShotOut
                    : trouble == Trouble::BurntOut ? EngineEnd::BurntOut
                    : trouble == Trouble::OutOfFuel || trouble == Trouble::TankRuptured
                        ? EngineEnd::Starved
                        : EngineEnd::None;
                CHECK(end == due);
            }
        }
    }
}
