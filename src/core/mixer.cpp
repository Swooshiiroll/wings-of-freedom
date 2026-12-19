#include "core/mixer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace wof {
namespace {

// A float setting in Q16, kept within lo..hi.
std::int32_t to_q16(float v, float lo, float hi) noexcept {
    return static_cast<std::int32_t>(std::lround(std::clamp(v, lo, hi) * 65536.0f));
}

std::size_t index_of(Volume v) noexcept {
    return static_cast<std::size_t>(v);
}

// The accumulators' thirds (kMixChunk frames x 2 sides each).
constexpr std::size_t kHeldAcc = 0;              // the effects that pause
constexpr std::size_t kFreeAcc = 2 * kMixChunk;  // the effects that don't
constexpr std::size_t kMusicAcc = 4 * kMixChunk; // the music
constexpr std::size_t kAccSize = 6 * kMixChunk;

} // namespace

void Mixer::Ramp::jump(std::int32_t v) noexcept {
    fine = std::int64_t{v} * kRampFrames;
    target = v;
    step = 0;
    left = 0;
}

void Mixer::Ramp::to(std::int32_t v) noexcept {
    target = v;
    const std::int64_t want = std::int64_t{v} * kRampFrames;
    if (want == fine) {
        step = 0;
        left = 0;
        return;
    }
    step = (want - fine) / kRampFrames; // from a still value, exact
    left = kRampFrames;
}

std::int32_t Mixer::Ramp::value() const noexcept {
    return static_cast<std::int32_t>(fine / kRampFrames);
}

std::int32_t Mixer::Ramp::next() noexcept {
    if (left > 0) {
        --left;
        fine = left == 0 ? std::int64_t{target} * kRampFrames : fine + step;
    }
    return value();
}

Mixer::Mixer(int voice_cap, int music_voices)
    : slots_(static_cast<std::size_t>(std::clamp(voice_cap, 1, kMaxVoiceCap) +
                                      std::clamp(music_voices, 1, kMaxVoiceCap))),
      effects_cap_(std::clamp(voice_cap, 1, kMaxVoiceCap)),
      synth_buf_(static_cast<std::size_t>(kMixChunk)), acc_(kAccSize) {
    for (Ramp& r : volume_) {
        r.jump(kUnity);
    }
    pause_.jump(kUnity);
}

int Mixer::capacity(Bus bus) const noexcept {
    return bus == Bus::Effects ? effects_cap_ : static_cast<int>(slots_.size()) - effects_cap_;
}

int Mixer::active() const noexcept {
    return static_cast<int>(
        std::count_if(slots_.begin(), slots_.end(), [](const Slot& s) { return s.active; }));
}

Mixer::Slot* Mixer::find(VoiceId id) noexcept {
    if (!id.valid() || id.slot >= slots_.size()) {
        return nullptr;
    }
    Slot& s = slots_[id.slot];
    return s.active && s.serial == id.serial ? &s : nullptr;
}

const Mixer::Slot* Mixer::find(VoiceId id) const noexcept {
    if (!id.valid() || id.slot >= slots_.size()) {
        return nullptr;
    }
    const Slot& s = slots_[id.slot];
    return s.active && s.serial == id.serial ? &s : nullptr;
}

void Mixer::apply(Slot& s, const VoiceParams& p, bool glide) noexcept {
    s.gain = to_q16(p.gain, 0.0f, 2.0f);
    // Equal-power pan: each side the cosine and sine of a quarter turn's share, so a sound keeps
    // its loudness as it crosses (0.707 a side in the middle).
    const float share = (std::clamp(p.pan, -1.0f, 1.0f) + 1.0f) * 0.5f;
    const auto phase = static_cast<std::uint32_t>(std::lround(share * 1073741824.0f));
    const std::int64_t l = sine_q31(phase + (1u << 30u)) >> 15;
    const std::int64_t r = sine_q31(phase) >> 15;
    const auto lg = static_cast<std::int32_t>((s.gain * l) >> 16);
    const auto rg = static_cast<std::int32_t>((s.gain * r) >> 16);
    if (glide) {
        s.left.to(lg);
        s.right.to(rg);
    } else {
        s.left.jump(lg);
        s.right.jump(rg);
    }
    const std::int32_t pitch = to_q16(p.pitch, 0.125f, 8.0f);
    if (s.continuous) {
        if (glide) {
            s.synth.set_pitch(pitch);
        }
    } else {
        s.pitch = static_cast<std::uint32_t>(pitch);
    }
    if (p.muffle_hz >= kOpenHz) {
        s.muffled = false;
    } else {
        const auto mhz =
            static_cast<std::int32_t>(std::lround(std::max(10.0f, p.muffle_hz) * 1000.0f));
        if (!s.muffled) {
            s.muffled = true;
            s.settle = true;
        }
        if (mhz != s.muffle.cutoff()) {
            s.muffle.set_cutoff(mhz);
        }
    }
}

VoiceId Mixer::start_slot(bool continuous, const VoiceParams& params,
                          const PlayOptions& how) noexcept {
    // Each bus picks from its own voices: the effects' first, then the music's.
    const auto from = static_cast<std::size_t>(how.bus == Bus::Effects ? 0 : effects_cap_);
    const auto to =
        how.bus == Bus::Effects ? static_cast<std::size_t>(effects_cap_) : slots_.size();
    const std::int64_t mine = to_q16(params.gain, 0.0f, 2.0f);
    Slot* pick = nullptr;
    for (std::size_t i = from; i < to; ++i) {
        if (!slots_[i].active) {
            pick = &slots_[i];
            break;
        }
    }
    if (pick == nullptr) {
        // Every voice is busy: the quietest goes (one fading out first), the oldest of equals;
        // unless the new one would be the quietest.
        std::int64_t quietest = 0;
        for (std::size_t i = from; i < to; ++i) {
            Slot& s = slots_[i];
            const std::int64_t a = s.stopping ? 0 : s.gain;
            if (pick == nullptr || a < quietest ||
                (a == quietest && static_cast<std::int32_t>(s.serial - pick->serial) < 0)) {
                pick = &s;
                quietest = a;
            }
        }
        if (mine < quietest) {
            return {};
        }
    }
    *pick = Slot{};
    pick->active = true;
    pick->continuous = continuous;
    pick->bus = how.bus;
    pick->pauses = how.pauses;
    if (++next_serial_ == 0) {
        ++next_serial_; // 0 is no voice
    }
    pick->serial = next_serial_;
    apply(*pick, params, false);
    return {static_cast<std::uint32_t>(pick - slots_.data()), pick->serial};
}

VoiceId Mixer::play(const std::int16_t* samples, int length, const VoiceParams& params,
                    const PlayOptions& how) noexcept {
    if (samples == nullptr || length <= 0) {
        return {};
    }
    const VoiceId id = start_slot(false, params, how);
    if (Slot* s = find(id)) {
        s->samples = samples;
        s->length = length;
        s->owner = how.owner;
    }
    return id;
}

VoiceId Mixer::play_continuous(const Recipe& recipe, const VoiceParams& params,
                               const PlayOptions& how) noexcept {
    const VoiceId id = start_slot(true, params, how);
    if (Slot* s = find(id)) {
        s->synth.start(recipe, how.seed, to_q16(params.pitch, 0.125f, 8.0f));
    }
    return id;
}

void Mixer::set(VoiceId id, const VoiceParams& params) noexcept {
    Slot* s = find(id);
    if (s == nullptr || (s->stopping && !s->continuous)) {
        return; // gone, or fading out
    }
    apply(*s, params, true);
}

void Mixer::stop(VoiceId id) noexcept {
    Slot* s = find(id);
    if (s == nullptr || s->stopping) {
        return;
    }
    s->stopping = true;
    if (s->continuous) {
        s->synth.release();
    } else {
        s->left.to(0);
        s->right.to(0);
    }
}

void Mixer::stop_all() noexcept {
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        const Slot& s = slots_[i];
        if (s.active) {
            stop({static_cast<std::uint32_t>(i), s.serial});
        }
    }
}

bool Mixer::playing(VoiceId id) const noexcept {
    return find(id) != nullptr;
}

bool Mixer::uses(const void* owner) const noexcept {
    return owner != nullptr && std::any_of(slots_.begin(), slots_.end(), [owner](const Slot& s) {
               return s.active && s.owner == owner;
           });
}

void Mixer::set_volume(Volume which, int percent) noexcept {
    const std::size_t i = index_of(which);
    percent_[i] = std::clamp(percent, 0, 100);
    volume_[i].to(which == Volume::Master && muted_ ? 0 : volume_gain(percent_[i]));
}

int Mixer::volume(Volume which) const noexcept {
    return percent_[index_of(which)];
}

void Mixer::set_muted(bool muted) noexcept {
    muted_ = muted;
    const std::size_t i = index_of(Volume::Master);
    volume_[i].to(muted ? 0 : volume_gain(percent_[i]));
}

void Mixer::set_background(bool background) noexcept {
    background_ = background;
}

void Mixer::pause_effects(bool paused) noexcept {
    if (paused != paused_) {
        paused_ = paused;
        pause_.to(paused ? 0 : kUnity);
    }
}

void Mixer::mix_voice(Slot& s, std::int32_t* acc, int frames) noexcept {
    if (s.continuous) {
        s.synth.render(synth_buf_.data(), frames);
    }
    for (int i = 0; i < frames; ++i) {
        std::int32_t x = 0;
        if (s.continuous) {
            x = synth_buf_[static_cast<std::size_t>(i)];
        } else {
            // A one-shot resampled by its pitch: between its samples, a straight line.
            const std::uint64_t at = s.pos >> 16u;
            const auto length = static_cast<std::uint64_t>(s.length);
            if (at >= length) {
                s.active = false;
                return;
            }
            const std::int32_t a = s.samples[at];
            const std::int32_t b = at + 1 < length ? s.samples[at + 1] : 0;
            const auto frac = static_cast<std::int64_t>(s.pos & 0xffffu);
            x = a + static_cast<std::int32_t>((std::int64_t{b - a} * frac) >> 16);
            s.pos += s.pitch;
        }
        if (s.muffled) {
            if (s.settle) {
                s.muffle.settle(x);
                s.settle = false;
            }
            x = s.muffle.low(x);
        }
        const std::int64_t l = s.left.next();
        const std::int64_t r = s.right.next();
        acc[2 * i] += static_cast<std::int32_t>((x * l) >> 16);
        acc[2 * i + 1] += static_cast<std::int32_t>((x * r) >> 16);
    }
    if (s.continuous ? s.synth.finished() : s.stopping && s.left.still() && s.right.still()) {
        s.active = false;
    }
}

void Mixer::mix(std::int16_t* out, int frames) noexcept {
    const std::int32_t* held = acc_.data() + kHeldAcc;
    const std::int32_t* unheld = acc_.data() + kFreeAcc;
    const std::int32_t* music = acc_.data() + kMusicAcc;
    int done = 0;
    while (done < frames) {
        const int n = std::min(kMixChunk, frames - done);
        std::fill(acc_.begin(), acc_.end(), 0);
        // Paused and faded right out: the effects that pause hold their place (unplayed), and one
        // stopped meanwhile is gone at once (it's silent anyway).
        const bool holding = paused_ && pause_.still() && pause_.value() == 0;
        for (Slot& s : slots_) {
            if (!s.active) {
                continue;
            }
            const bool pausing = s.bus == Bus::Effects && s.pauses;
            if (pausing && holding) {
                if (s.stopping) {
                    s.active = false;
                }
                continue;
            }
            const std::size_t at = s.bus == Bus::Music ? kMusicAcc : pausing ? kHeldAcc : kFreeAcc;
            mix_voice(s, acc_.data() + at, n);
        }
        for (int i = 0; i < n; ++i) {
            const std::int64_t master = volume_[index_of(Volume::Master)].next();
            const std::int64_t ve = volume_[index_of(Volume::Effects)].next();
            const std::int64_t vm = volume_[index_of(Volume::Music)].next();
            const std::int64_t share = pause_.next();
            if (background_ && fade_ > 0) {
                --fade_;
            } else if (!background_ && fade_ < kFadeFrames) {
                ++fade_;
            }
            const std::int64_t all = (master * (std::int64_t{fade_} * kUnity / kFadeFrames)) >> 16;
            for (int side = 0; side < 2; ++side) {
                const auto k = static_cast<std::size_t>(2 * i + side);
                const std::int64_t fx = ((held[k] * share) >> 16) + unheld[k];
                const std::int64_t mixed = (fx * ve + music[k] * vm) >> 16;
                out[2 * (done + i) + side] = saturate16((mixed * all) >> 16);
            }
        }
        done += n;
    }
}

} // namespace wof
