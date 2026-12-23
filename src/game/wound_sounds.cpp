#include "game/wound_sounds.hpp"

#include <cmath>

namespace wof::game {

SoundParams WoundSounds::update(Audio* audio, std::span<const Body> bodies,
                                const Listener& listener, const SoundParams& p, SoundMode mode,
                                const GunClocks& clocks, int wind_volume) {
    if (audio == nullptr || !audio->live()) {
        return p;
    }
    Listener heard_by = listener;
    heard_by.mode = mode == SoundMode::Simulation ? HearMode::Simulation : HearMode::Arcade;
    const WoundHearing now = listen_.plan(bodies, heard_by, p, clocks);
    audio->set_hearing(now.ears, board_);
    if (ringing_.valid() && audio->ended(ringing_)) {
        audio->stop(ringing_); // another took the ears' place
    }
    const float ring = wind_volume > 0 ? now.ringing : 0.0f;
    if (ring <= 0.0f) {
        audio->stop(ringing_);
        sent_ = 0.0f;
    } else {
        VoiceParams heard;
        heard.gain = ring;
        if (!ringing_.valid()) {
            PlayOptions how;
            how.pauses = !board_;
            how.ears = true;
            ringing_ = audio->start(audio->sound("wound-ringing"), heard, how);
            sent_ = ring;
        } else if (std::abs(ring - sent_) > 0.005f * sent_) {
            audio->set(ringing_, heard);
            sent_ = ring;
        }
    }
    return listen_.heard_with(p, heard_by.mode);
}

void WoundSounds::stop(Audio* audio) {
    listen_.reset();
    if (audio == nullptr || !audio->live()) {
        return;
    }
    audio->set_hearing({}, board_);
    audio->stop(ringing_);
    sent_ = 0.0f;
}

} // namespace wof::game
