#include "core/hurt_flight.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/engine_spec.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/sound_recipe.hpp"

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

TEST_CASE("No engine is cut flat inside the model as it howls down: every plane, every engine "
          "step, yours and another's, on the specs kept for the tests") {
    // (the owner heard it: "The twin ends up peaking and causing audio crackles". No level after
    // the model shows it, so it's counted there)
    const EngineSpecSource kept = [](std::string_view family) -> std::optional<std::string> {
        std::ifstream in(std::filesystem::path(WOF_ENGINE_SPECS_DIR) /
                             (std::string(family) + ".txt"),
                         std::ios::binary);
        if (!in) {
            return std::nullopt;
        }
        std::ostringstream s;
        s << in.rdbuf();
        return s.str();
    };
    Recipe loop;
    loop.loop = true;
    loop.length = 48'000;
    EngineRecipes recipes;
    recipes.recipe.fill(&loop);
    std::array<std::optional<EngineSpec>, kEngineFamilies> specs{};
    for (std::size_t f = 0; f < specs.size(); ++f) {
        if (const auto text = kept(family_id(static_cast<EngineFamily>(f)))) {
            const EngineSpecParse parse = parse_engine_spec(*text, kept);
            REQUIRE(parse.ok());
            specs[f] = parse.spec;
            recipes.model[f] = true;
            recipes.idle_rpm[f] = parse.spec.idle_rpm;
        }
    }
    const Rules rules;
    int engines = 0;
    for (const EngineEntry& e : engine_entries()) {
        const std::optional<EngineSpec>& spec = specs[static_cast<std::size_t>(e.sound.family)];
        if (!spec || !recipes.on_model(e.sound)) {
            continue;
        }
        ++engines;
        const EngineBuild build = build_engine(*spec, engine_row(e.sound));
        for (const HurtFlight::From from : {HurtFlight::From::Yours, HurtFlight::From::Past}) {
            CAPTURE(static_cast<int>(e.plane));
            CAPTURE(e.step);
            CAPTURE(static_cast<int>(from));
            HurtFlight f(rules, e.plane, outfit_with(FitPart::Engine, e.step), Trouble::Howling,
                         from);
            EngineListen listen;
            const int body = static_cast<int>(f.bodies().size()) - 1;
            std::array<EngineModel, 2> model{};
            int playing = 0;
            std::array<std::int16_t, 800> block{};
            int most = 0;
            while (!f.over()) {
                f.tick();
                std::vector<EngineAction> out;
                listen.plan(f.bodies(), f.rules(), f.listener(HearMode::Arcade), recipes,
                            f.heard_with({}), out, RevsClocks::world(f.clock()), RevsParams{}, 40);
                for (const EngineAction& a : out) {
                    if (a.body != body) {
                        continue;
                    }
                    playing = a.kind == EngineAction::Kind::Start  ? a.engines
                              : a.kind == EngineAction::Kind::Stop ? 0
                                                                   : playing;
                    for (std::size_t k = 0; k < static_cast<std::size_t>(playing); ++k) {
                        if (a.kind == EngineAction::Kind::Start) {
                            model[k].start(build, a.seeds[k], a.params.model[k]);
                        } else {
                            model[k].set(a.params.model[k]);
                        }
                    }
                }
                for (std::size_t k = 0; k < static_cast<std::size_t>(playing); ++k) {
                    model[k].render(block.data(), 800);
                    for (const std::int16_t x : block) {
                        most = std::max(most, x < 0 ? -int{x} : int{x});
                    }
                }
            }
            CHECK(model[0].cut() + model[1].cut() == 0);
            CHECK(most > 3'000);  // (it does howl)
            CHECK(most < 29'000); // and with a decibel to spare
        }
    }
    CHECK(engines > 80);
}

TEST_CASE(
    "No engine is cut flat on its recipe, as the game plays it: whole and howling down, every "
    "plane and engine step, yours and another's; and nearly dead and shot out, every plane") {
    // (a howl cut there crackles: "The twin ends up peaking and causing audio crackles", the owner)
    std::array<Recipe, kEngineFamilies> kept{};
    EngineRecipes recipes;
    for (std::size_t f = 0; f < kept.size(); ++f) {
        std::ifstream in(std::filesystem::path(WOF_ASSETS_DIR) / "sound" /
                             (std::string(family_recipe(static_cast<EngineFamily>(f))) + ".txt"),
                         std::ios::binary);
        REQUIRE(in);
        std::ostringstream s;
        s << in.rdbuf();
        RecipeParse parse = parse_recipe(s.str());
        REQUIRE(parse.ok());
        kept[f] = std::move(parse.recipe);
        recipes.recipe[f] = &kept[f];
    }
    const Rules rules;
    for (const EngineEntry& e : engine_entries()) {
        // (each starts with a second and a half of it whole)
        for (const Trouble trouble : {Trouble::Howling, Trouble::NearlyDead, Trouble::ShotOut}) {
            for (const HurtFlight::From from : {HurtFlight::From::Yours, HurtFlight::From::Past}) {
                if (trouble != Trouble::Howling && (from == HurtFlight::From::Past || e.step > 0)) {
                    continue; // (held under a ceiling of their own: core/engine_fault.hpp)
                }
                CAPTURE(plane_type(e.plane).id);
                CAPTURE(e.step);
                CAPTURE(static_cast<int>(trouble));
                CAPTURE(static_cast<int>(from));
                HurtFlight f(rules, e.plane, outfit_with(FitPart::Engine, e.step), trouble, from);
                EngineListen listen;
                Mixer mixer(48, 8);
                std::array<VoiceId, kEngineSlots> voice{};
                std::array<std::int16_t, 2 * 800> out{};
                std::int64_t cut = 0;
                int most = 0;
                while (!f.over()) {
                    f.tick();
                    std::vector<EngineAction> actions;
                    listen.plan(f.bodies(), f.rules(), f.listener(HearMode::Arcade), recipes,
                                f.heard_with({}), actions, RevsClocks::world(f.clock()),
                                RevsParams{}, 40);
                    for (const EngineAction& a : actions) {
                        VoiceId& v = voice[static_cast<std::size_t>(a.slot)];
                        if (a.kind == EngineAction::Kind::Set) {
                            mixer.set(v, a.params);
                            continue;
                        }
                        mixer.stop(v);
                        if (a.kind == EngineAction::Kind::Start) {
                            PlayOptions how;
                            how.seed = a.seed;
                            v = mixer.play_continuous(
                                *recipes.recipe[static_cast<std::size_t>(a.recipe)], a.params, how);
                        }
                    }
                    mixer.mix(out.data(), 800);
                    cut = std::max(cut, mixer.engines_cut());
                    for (const std::int16_t x : out) {
                        most = std::max(most, x < 0 ? -int{x} : int{x});
                    }
                }
                CHECK(cut == 0);
                CHECK(most > 300); // (it was heard)
            }
        }
    }
}
