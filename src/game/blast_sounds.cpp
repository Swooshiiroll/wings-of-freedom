#include "game/blast_sounds.hpp"

#include <cstddef>

#include "core/tuning.hpp"
#include "core/world.hpp"

namespace wof::game {

void BlastSounds::run(Audio& audio) {
    for (const BlastAction& a : actions_) {
        Voice& v = voices_[static_cast<std::size_t>(a.slot)];
        switch (a.kind) {
        case BlastAction::Kind::Blast:
        case BlastAction::Kind::Crash:
        case BlastAction::Kind::Rush: {
            PlayOptions how;
            how.pauses = pauses_;
            how.from = a.from;
            audio.stop(v);
            if (a.kind == BlastAction::Kind::Blast) {
                v = audio.start_blast(a.size, a.variant, a.params, how);
            } else if (a.kind == BlastAction::Kind::Crash) {
                how.keep = a.slot == kOwnCrashSlot; // yours: never dropped, and it rings out over
                how.rings = how.keep;               // the death screen
                v = audio.start_crash(a.plan, a.params, how);
            } else {
                v = audio.start(audio.sound("bomb-rush"), a.params, how);
            }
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

void BlastSounds::collect(const Audio* audio, const World& world, std::span<const Body> before,
                          const Rules& rules, const LookParams& look, int you,
                          const GunClocks& clocks) {
    if (audio != nullptr && audio->live()) {
        listen_.collect(world, before, clocks,
                        {you,
                         rules.weapon.blast_radius_u,
                         look.wreck_steep_deg,
                         look.wreck_shallow_deg,
                         {rules.damage.collision_radius_u, rules.damage.collision_height_u}});
    }
}

void BlastSounds::update(Audio* audio, std::span<const Body> drawn, const World& world,
                         const Rules& rules, const GunClocks& clocks, const Listener& listener,
                         const SoundParams& p, SoundMode mode, int explosions_volume,
                         bool engines_waiting) {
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
    listen_.plan(drawn, world.bombs, clocks, heard_by, p,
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
