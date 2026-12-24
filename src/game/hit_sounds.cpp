#include "game/hit_sounds.hpp"

#include <cstddef>

namespace wof::game {

void HitSounds::run(Audio& audio) {
    for (const HitStreamAction& a : actions_) {
        Voice& v = voices_[static_cast<std::size_t>(a.stream)];
        switch (a.kind) {
        case HitStreamAction::Kind::Start: {
            PlayOptions how;
            how.pauses = pauses_; // a world's sound: it pauses with the game
            how.keep = a.keep;    // the hits on you are never dropped for another voice
            audio.stop(v);
            v = audio.start_hits(a.under, a.wide, a.gun, a.params, how);
            if (!v.valid()) {
                listen_.forget(a.stream); // nothing came of it: the next hits try again
            }
            break;
        }
        case HitStreamAction::Kind::Hits:
            audio.hit(v, std::span(a.shots).first(static_cast<std::size_t>(a.count)));
            break;
        case HitStreamAction::Kind::Set:
            audio.set(v, a.params);
            break;
        case HitStreamAction::Kind::Stop:
            audio.stop(v); // its last hits ring out
            break;
        }
    }
    actions_.clear();
}

void HitSounds::collect(const Audio* audio, const World& world, const Rules& rules, int you,
                        int eye, const GunClocks& clocks) {
    if (audio != nullptr && audio->live()) {
        listen_.collect(world, rules, you, eye, clocks);
    }
}

void HitSounds::update(Audio* audio, std::span<const Body> drawn, const Listener& listener,
                       const SoundParams& p, SoundMode mode, const GunClocks& clocks,
                       int guns_volume, bool engines_waiting) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    // Refused or dropped on the audio thread (its notice): let go, as a plane's guns are.
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        if (voices_[i].valid() && audio->ended(voices_[i])) {
            audio->stop(voices_[i]);
            listen_.dropped(static_cast<int>(i));
        }
    }
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    listen_.plan(drawn, heard_by, p, clocks, guns_volume > 0 && audio->has_hits(), audio->room(),
                 engines_waiting, actions_);
    run(*audio);
}

void HitSounds::stop(Audio* audio) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    listen_.stop_all(actions_);
    run(*audio);
}

} // namespace wof::game
