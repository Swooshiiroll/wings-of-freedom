#include "game/sheet_engines.hpp"

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>

#include "core/balance.hpp"
#include "core/engine_model.hpp"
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

void load_engines(const std::string& base, Engines& e) {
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
}

VoiceId play_at_full(Mixer& mixer, const Engines& engines, PlaneId plane, const SoundParams& p,
                     VoiceParams v, std::uint32_t seed) {
    const EngineSound e = engine_sound(plane, Outfit{});
    const auto family = static_cast<std::size_t>(e.family);
    const int count = std::clamp(e.engines, 1, 2);
    if (engines.recipes.on_model(e)) {
        for (int k = 0; k < count; ++k) {
            const float rpm = static_cast<float>(e.rpm) * (k == 1 ? 1.0f + p.twin_detune : 1.0f);
            v.model[static_cast<std::size_t>(k)] = {static_cast<std::int32_t>(rpm * kUnity),
                                                    kUnity,
                                                    0,
                                                    150,
                                                    true,
                                                    highcut_q16(p.engine_highcut)};
        }
        v.trim *= model_balance(e, 1.0f, 1.0f, 150.0f, 150.0f).trim;
        const EngineRow row = engine_row(e);
        const char* id = family_id(e.family);
        const auto voice = static_cast<int>(seed);
        return mixer.play_engine(build_engine(*engines.specs[family], row), row, count,
                                 {engine_seed(id, 0, voice), engine_seed(id, 1, voice)}, v);
    }
    const Recipe* recipe = engines.recipes.recipe[family];
    if (recipe == nullptr) {
        return {};
    }
    v.engine = engine_tune(e, *recipe, p.twin_detune, p.engine_highcut);
    v.trim *= recipe_balance(e, 1.0f).trim;
    PlayOptions how;
    how.seed = seed;
    return mixer.play_continuous(*recipe, v, how);
}

} // namespace wof::game
