#pragma once

#include <array>
#include <optional>
#include <string>

#include "core/engine_listen.hpp"
#include "core/engine_spec.hpp"
#include "core/sound_recipe.hpp"

namespace wof::game {

// What the sheets that fly planes past you play their engines from (game/fault_sheet, wound_sheet):
// every engine recipe and spec, and the two of gliding, as the game's own library has them.
// `recipes` points into `kept`, so it's filled in where it stays, and never copied.
struct Engines {
    Engines() = default;
    Engines(const Engines&) = delete;
    Engines& operator=(const Engines&) = delete;

    std::array<Recipe, kEngineFamilies + 1> kept{};
    std::array<std::optional<EngineSpec>, kEngineFamilies> specs{};
    EngineRecipes recipes;
    std::optional<Recipe> wind;
    std::optional<Recipe> prop;
};
void load_engines(const std::string& base, Engines& e);
// A loop's recipe beside the game (a custom one first); none if it's missing, bad or no loop.
[[nodiscard]] std::optional<Recipe> loop_of(const std::string& base, const std::string& name);

} // namespace wof::game
