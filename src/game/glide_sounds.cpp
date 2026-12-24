#include "game/glide_sounds.hpp"

#include <algorithm>
#include <cstddef>

namespace wof::game {

void GlideSounds::run(Audio& audio) {
    for (const GlideAction& a : actions_) {
        Voice& v = voices_[static_cast<std::size_t>(a.slot)];
        switch (a.kind) {
        case GlideAction::Kind::Start: {
            PlayOptions how;
            how.pauses = pauses_;
            how.seed = a.seed;
            audio.stop(v);
            v = audio.start(audio.sound(a.prop ? "glide-prop" : "glide-wind"), a.params, how);
            if (!v.valid()) {
                listen_.dropped(a.slot);
            }
            break;
        }
        case GlideAction::Kind::Set:
            audio.set(v, a.params);
            break;
        case GlideAction::Kind::Stop:
            audio.stop(v);
            break;
        }
    }
    actions_.clear();
}

void GlideSounds::update(Audio* audio, std::span<const Body> bodies, const Rules& rules,
                         const Listener& listener, const SoundParams& p, SoundMode mode,
                         std::uint32_t tick, int engines_volume, int wind_volume, int engines_heard,
                         bool engines_waiting) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    for (std::size_t s = 0; s < voices_.size(); ++s) {
        if (voices_[s].valid() && audio->ended(voices_[s])) {
            audio->stop(voices_[s]);
            listen_.dropped(static_cast<int>(s));
        }
    }
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    listen_.plan(bodies, rules, heard_by, p, tick, wind_volume > 0, engines_volume > 0,
                 std::max(0, p.engine_voices - engines_heard), audio->room(), engines_waiting,
                 actions_);
    run(*audio);
}

void GlideSounds::stop(Audio* audio) {
    if (audio == nullptr || !audio->live()) {
        return;
    }
    listen_.stop_all(actions_);
    run(*audio);
}

} // namespace wof::game
