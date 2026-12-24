#include "game/engine_sounds.hpp"

#include <cstddef>

namespace wof::game {

EngineSounds::EngineSounds(bool pauses) : pauses_(pauses) {
    for (int k = 0; k < kEngineFamilies; ++k) {
        names_[static_cast<std::size_t>(k)] = family_recipe(static_cast<EngineFamily>(k));
    }
    names_[kFallbackRecipe] = std::string(kDefaultEngineRecipe);
    actions_.reserve(2 * kEngineSlots);
}

void EngineSounds::read_recipes(const SoundLibrary& library) {
    for (std::size_t k = 0; k < names_.size(); ++k) {
        const int at = library.find(names_[k]);
        const SoundEntry* e = at >= 0 ? &library.sounds()[static_cast<std::size_t>(at)] : nullptr;
        // Only a loop plays as an engine; one with mistakes stays silent until it's fixed.
        if (e == nullptr || !e->ok() || !e->parse.recipe.loop) {
            if (recipes_.recipe[k] != nullptr) {
                ++recipes_.generation[k];
            }
            recipes_.recipe[k] = nullptr;
            continue;
        }
        // A changed recipe: the engines playing it start again on it.
        if (recipes_.recipe[k] == nullptr || !(kept_[k] == e->parse.recipe)) {
            kept_[k] = e->parse.recipe;
            ++recipes_.generation[k];
            // Engines play at the Engines volume by their recipe's `kind engines` (#407, Type
            // volumes); one without it (an old custom copy) follows Effects alone, said as read.
            if (e->parse.recipe.kind != SoundKind::Engines) {
                SDL_Log("sound: %s has no \"kind engines\" line; it plays at %s", e->name.c_str(),
                        e->parse.recipe.kind == SoundKind::None
                            ? "Effects alone, not the Engines volume"
                            : "another type's volume, not the Engines volume");
            }
        }
        recipes_.recipe[k] = &kept_[k];
    }
    // The engine specs (#419): a family with a good one plays the engine model, its recipe the
    // fallback (decided 2; a spec's mistakes are logged by line as it's read). A changed spec (or
    // one that comes or goes) starts its engines again.
    for (std::size_t f = 0; f < library.engine_specs().size(); ++f) {
        const EngineSpecEntry& e = library.engine_specs()[f];
        const bool model = e.ok();
        const int idle = model ? e.parse.spec.idle_rpm : 0;
        if (model != recipes_.model[f] || (model && !(specs_[f] == e.parse.spec))) {
            ++recipes_.model_generation[f];
            if (!model && e.read) {
                SDL_Log("sound: %s plays its recipe: its spec has mistakes",
                        family_id(static_cast<EngineFamily>(f)));
            }
        }
        recipes_.model[f] = model;
        recipes_.idle_rpm[f] = idle;
        specs_[f] = model ? e.parse.spec : EngineSpec{};
    }
}

void EngineSounds::run(Audio& audio) {
    for (const EngineAction& a : actions_) {
        Voice& v = voices_[static_cast<std::size_t>(a.slot)];
        switch (a.kind) {
        case EngineAction::Kind::Start: {
            const auto family = static_cast<std::size_t>(a.family);
            if (a.recipe == kFallbackRecipe && family < said_.size() && !said_[family]) {
                SDL_Log("sound: no %s recipe to play; its engines play %s", names_[family].c_str(),
                        names_[kFallbackRecipe].c_str());
                said_[family] = true;
            }
            PlayOptions how;
            how.seed = a.seed;
            how.pauses = pauses_; // a world's sound: it pauses with the game
            how.keep = a.keep;    // your own engine, never dropped for another voice (#408)
            if (a.model) {
                // On the engine model (#419): its family's spec on its own row.
                v = audio.start_engine(a.family, a.row, a.engines, a.seeds, a.params, how);
            } else {
                v = audio.start(audio.sound(names_[static_cast<std::size_t>(a.recipe)]), a.params,
                                how);
            }
            if (!v.valid()) {
                listen_.forget(a.slot); // nothing came of it: started again next frame
            }
            break;
        }
        case EngineAction::Kind::Set:
            audio.set(v, a.params);
            break;
        case EngineAction::Kind::Stop:
            audio.stop(v);
            break;
        }
    }
    actions_.clear();
}

void EngineSounds::update(Audio* audio, const SoundLibrary& library, std::span<const Body> bodies,
                          const Rules& rules, const Listener& listener, const SoundParams& p,
                          SoundMode mode, const RevsClocks& clocks, const RevsParams& revs) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    // The recipes and specs as the audio plays them: a library read again only once its bank is
    // handed over (Audio::update holds a new bank back while old ones still wait to be freed), so
    // a family goes onto the model, or a changed spec starts its engines again, only with its
    // build there to start them on, never on the bank before.
    if ((!read_ || library.version() != library_seen_) && audio->has_version(library.version())) {
        read_recipes(library);
        library_seen_ = library.version();
        read_ = true;
    }
    // An engine dropped or refused on the audio thread (its notice, #408): its handle given back,
    // and the listener told (core/engine_listen.hpp, dropped: it starts again once there's room).
    for (std::size_t s = 0; s < voices_.size(); ++s) {
        if (voices_[s].valid() && audio->ended(voices_[s])) {
            audio->stop(voices_[s]);
            listen_.dropped(static_cast<int>(s));
        }
    }
    // Sound Mode, as the core's sound maths takes it (core/sound_space.hpp, HearMode).
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    listen_.plan(bodies, rules, heard_by, recipes_, p, actions_, clocks, revs, audio->room());
    run(*audio);
}

void EngineSounds::stop(Audio* audio) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    listen_.stop_all(actions_);
    run(*audio);
}

} // namespace wof::game
