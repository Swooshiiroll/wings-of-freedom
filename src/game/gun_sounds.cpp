#include "game/gun_sounds.hpp"

#include <array>
#include <cstddef>

namespace wof::game {

void GunSounds::run(Audio& audio) {
    for (const GunVoiceAction& a : actions_) {
        switch (a.kind) {
        case GunVoiceAction::Kind::Start: {
            std::array<GunType, kMaxGunSlots> types{};
            for (int s = 0; s < a.fit.count; ++s) {
                types[static_cast<std::size_t>(s)] = a.fit.slot[static_cast<std::size_t>(s)].type;
            }
            PlayOptions how; // a world's sound: it pauses with the game
            how.keep = true; // your guns are never dropped for another voice
            audio.stop(voice_);
            voice_ = audio.start_guns(a.slots, types, a.fit.count, a.seeds, a.gun, a.params, how);
            if (!voice_.valid()) {
                listen_.forget(); // nothing came of it: the next rounds try again
            }
            break;
        }
        case GunVoiceAction::Kind::Fire:
            audio.fire_guns(voice_, a.rounds);
            break;
        case GunVoiceAction::Kind::Set:
            audio.set(voice_, a.params);
            break;
        case GunVoiceAction::Kind::Stop:
            audio.stop(voice_);
            break;
        }
    }
    actions_.clear();
}

void GunSounds::update(Audio* audio, std::span<const Body> bodies, const Rules& rules,
                       const Listener& listener, const SoundParams& p, SoundMode mode,
                       const GunClocks& clocks, int guns_volume) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    // Refused or dropped on the audio thread (its notice): let go, and started again by the next
    // rounds.
    if (voice_.valid() && audio->ended(voice_)) {
        audio->stop(voice_);
        listen_.forget();
    }
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    listen_.plan(bodies, rules, heard_by, p, clocks, guns_volume > 0 && audio->has_guns(),
                 actions_);
    run(*audio);
}

void GunSounds::stop(Audio* audio) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    listen_.stop_all(actions_);
    run(*audio);
}

} // namespace wof::game
