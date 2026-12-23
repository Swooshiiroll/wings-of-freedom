#include "game/blast_sounds.hpp"

#include <cstddef>

#include "core/world.hpp"

namespace wof::game {

void BlastSounds::run(Audio& audio) {
    for (const BlastAction& a : actions_) {
        Voice& v = voices_[static_cast<std::size_t>(a.slot)];
        switch (a.kind) {
        case BlastAction::Kind::Blast:
        case BlastAction::Kind::Rush: {
            PlayOptions how;
            how.pauses = pauses_;
            how.from = a.from;
            audio.stop(v);
            v = a.kind == BlastAction::Kind::Blast
                    ? audio.start_blast(a.size, a.variant, a.params, how)
                    : audio.start(audio.sound("bomb-rush"), a.params, how);
            if (!v.valid()) {
                listen_.dropped(a.slot);
            }
            break;
        }
        case BlastAction::Kind::Set:
            audio.set(v, a.params);
            break;
        case BlastAction::Kind::Stop:
            audio.stop(v);
            break;
        }
    }
    actions_.clear();
}

void BlastSounds::collect(const Audio* audio, const World& world, const Rules& rules,
                          const GunClocks& clocks) {
    if (audio != nullptr && audio->live()) {
        listen_.collect(world, clocks, rules.weapon.blast_radius_u);
    }
}

void BlastSounds::update(Audio* audio, std::span<const Body> drawn, const World& world,
                         const Rules& rules, const Listener& listener, const SoundParams& p,
                         SoundMode mode, int explosions_volume, bool engines_waiting) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    // Refused or dropped on the audio thread (its notice): a blast is gone, a rush waits for room.
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        if (voices_[i].valid() && audio->ended(voices_[i])) {
            audio->stop(voices_[i]);
            listen_.dropped(static_cast<int>(i));
        }
    }
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    listen_.plan(drawn, world.bombs, heard_by, p,
                 {rules.flight.gravity, rules.scale.u_per_mph, rules.weapon.blast_radius_u},
                 explosions_volume > 0 && audio->has_blasts(), audio->room(), engines_waiting,
                 actions_);
    run(*audio);
}

void BlastSounds::stop(Audio* audio) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    listen_.stop_all(actions_);
    run(*audio);
}

} // namespace wof::game
