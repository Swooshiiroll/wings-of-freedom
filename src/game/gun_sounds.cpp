#include "game/gun_sounds.hpp"

#include <array>
#include <cstddef>

namespace wof::game {

void GunSounds::run(Audio& audio) {
    for (const GunVoiceAction& a : actions_) {
        Voice& v = voices_[static_cast<std::size_t>(a.voice)];
        switch (a.kind) {
        case GunVoiceAction::Kind::Start: {
            std::array<GunType, kMaxGunSlots> types{};
            for (int s = 0; s < a.fit.count; ++s) {
                types[static_cast<std::size_t>(s)] = a.fit.slot[static_cast<std::size_t>(s)].type;
            }
            PlayOptions how;
            how.pauses = pauses_; // a world's sound: it pauses with the game
            how.keep = a.keep;    // your guns are never dropped for another voice
            audio.stop(v);
            v = audio.start_guns(a.slots, types, a.fit.count, a.seeds, a.gun, a.params, how);
            if (!v.valid()) {
                // Nothing came of it: the next rounds try again.
                if (a.voice == kOwnGuns) {
                    listen_.forget();
                } else {
                    others_.forget(a.voice);
                }
            }
            break;
        }
        case GunVoiceAction::Kind::Fire:
            audio.fire_guns(v, a.rounds);
            break;
        case GunVoiceAction::Kind::Set:
            audio.set(v, a.params);
            break;
        case GunVoiceAction::Kind::Stop:
            audio.stop(v);
            break;
        }
    }
    actions_.clear();
}

void GunSounds::update(Audio* audio, const GunScene& scene, const Rules& rules,
                       const Listener& listener, const SoundParams& p, SoundMode mode,
                       const GunClocks& clocks, int guns_volume, bool engines_waiting) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    // Refused or dropped on the audio thread (its notice): let go. Yours start again with your next
    // rounds, another plane's once there's room (core/gun_listen.hpp, OtherGuns::dropped).
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        if (voices_[i].valid() && audio->ended(voices_[i])) {
            audio->stop(voices_[i]);
            if (static_cast<int>(i) == kOwnGuns) {
                listen_.forget();
            } else {
                others_.dropped(static_cast<int>(i));
            }
        }
    }
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    const bool allowed = guns_volume > 0 && audio->has_guns();
    listen_.plan(scene.bodies, rules, heard_by, p, clocks, allowed, actions_);
    run(*audio); // yours first: the room left is after them
    others_.plan(scene, rules, heard_by, p, clocks, allowed, audio->room(), engines_waiting,
                 actions_);
    run(*audio);
}

void GunSounds::stop(Audio* audio) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    listen_.stop_all(actions_);
    others_.stop_all(actions_);
    run(*audio);
}

} // namespace wof::game
