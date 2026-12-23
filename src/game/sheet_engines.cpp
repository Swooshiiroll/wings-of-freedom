#include "game/sheet_engines.hpp"

#include <cstddef>
#include <string_view>
#include <utility>

#include "core/engine_sound.hpp"
#include "game/asset_path.hpp"
#include "game/sheet_files.hpp"

namespace wof::game {
std::optional<Recipe> loop_of(const std::string& base, const std::string& name) {
    const auto text = read_text(asset_file(base, "sound", name + ".txt"));
    if (!text) {
        return std::nullopt;
    }
    RecipeParse parse = parse_recipe(*text);
    return parse.ok() && parse.recipe.loop ? std::optional(std::move(parse.recipe)) : std::nullopt;
}

Engines load_engines(const std::string& base) {
    Engines e;
    const EngineSpecSource source = [&base](std::string_view family) {
        return read_text(asset_file(base, "sound/engines", std::string(family) + ".txt"));
    };
    for (std::size_t k = 0; k < e.kept.size(); ++k) {
        const std::string name = k < static_cast<std::size_t>(kEngineFamilies)
                                     ? family_recipe(static_cast<EngineFamily>(k))
                                     : std::string(kDefaultEngineRecipe);
        if (auto r = loop_of(base, name)) {
            e.kept[k] = std::move(*r);
            e.recipes.recipe[k] = &e.kept[k];
        }
        if (k < e.specs.size()) {
            const auto text = source(family_id(static_cast<EngineFamily>(k)));
            const EngineSpecParse parse =
                text ? parse_engine_spec(*text, source) : EngineSpecParse{};
            if (text && parse.ok()) {
                e.specs[k] = parse.spec;
                e.recipes.model[k] = true;
                e.recipes.idle_rpm[k] = parse.spec.idle_rpm;
            }
        }
    }
    e.wind = loop_of(base, "glide-wind");
    e.prop = loop_of(base, "glide-prop");
    return e;
}

} // namespace wof::game
