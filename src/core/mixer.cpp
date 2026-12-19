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

std::int32_t percent_q16(int percent) noexcept {
    return percent * kUnity / 100;
}

std::size_t index_of(Volume v) noexcept {
    return static_cast<std::size_t>(v);
}

// The volume a bus's voices go through.
Volume volume_of(Bus b) noexcept {
    return b == Bus::Music ? Volume::Music : Volume::Effects;
}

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

Mixer::Mixer(int voice_cap)
    : slots_(static_cast<std::size_t>(std::clamp(voice_cap, 1, kMaxVoiceCap))),
      synth_buf_(static_cast<std::size_t>(kMixChunk)),
      acc_(static_cast<std::size_t>(4 * kMixChunk)) {
    for (Ramp& r : volume_) {
        r.jump(kUnity);
    }
}

int Mixer::active() const noexcept {
    return static_cast<int>(
        std::count_if(slots_.begin(), slots_.end(), [](const Slot& s) { return s.active; }));
}

std::int64_t Mixer::audibility(const Slot& s) const noexcept {
    if (s.stopping) {
        return 0;
    }
    return std::int64_t{s.gain} * percent_[index_of(volume_of(s.bus))];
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

VoiceId Mixer::start_slot(Bus bus, bool continuous, const VoiceParams& params) noexcept {
    const std::int64_t mine =
        std::int64_t{to_q16(params.gain, 0.0f, 2.0f)} * percent_[index_of(volume_of(bus))];
    Slot* pick = nullptr;
    for (Slot& s : slots_) {
        if (!s.active) {
            pick = &s;
            break;
        }
    }
    if (pick == nullptr) {
        // Every voice is busy: the quietest goes, the oldest of equals; unless the new one would
        // be the quietest.
        std::int64_t quietest = 0;
        for (Slot& s : slots_) {
            const std::int64_t a = audibility(s);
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
    pick->bus = bus;
    if (++next_serial_ == 0) {
        ++next_serial_; // 0 is no voice
    }
    pick->serial = next_serial_;
    apply(*pick, params, false);
    return {static_cast<std::uint32_t>(pick - slots_.data()), pick->serial};
}

VoiceId Mixer::play(const std::int16_t* samples, int length, Bus bus,
                    const VoiceParams& params) noexcept {
    if (samples == nullptr || length <= 0) {
        return {};
    }
    const VoiceId id = start_slot(bus, false, params);
    if (Slot* s = find(id)) {
        s->samples = samples;
        s->length = length;
    }
    return id;
}

VoiceId Mixer::play_continuous(const Recipe& recipe, Bus bus, const VoiceParams& params,
                               std::uint32_t seed) noexcept {
    const VoiceId id = start_slot(bus, true, params);
    if (Slot* s = find(id)) {
        s->synth.start(recipe, seed, to_q16(params.pitch, 0.125f, 8.0f));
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

bool Mixer::playing(VoiceId id) const noexcept {
    return find(id) != nullptr;
}

void Mixer::set_volume(Volume which, int percent) noexcept {
    const std::size_t i = index_of(which);
    percent_[i] = std::clamp(percent, 0, 100);
    volume_[i].to(which == Volume::Master && muted_ ? 0 : percent_q16(percent_[i]));
}

int Mixer::volume(Volume which) const noexcept {
    return percent_[index_of(which)];
}

void Mixer::set_muted(bool muted) noexcept {
    muted_ = muted;
    const std::size_t i = index_of(Volume::Master);
    volume_[i].to(muted ? 0 : percent_q16(percent_[i]));
}

void Mixer::set_background(bool background) noexcept {
    background_ = background;
}

void Mixer::mix_voice(Slot& s, int frames) noexcept {
    std::int32_t* acc = acc_.data() + (s.bus == Bus::Music ? 2 * kMixChunk : 0);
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
    const std::int32_t* fx = acc_.data();
    const std::int32_t* music = acc_.data() + 2 * kMixChunk;
    int done = 0;
    while (done < frames) {
        const int n = std::min(kMixChunk, frames - done);
        std::fill(acc_.begin(), acc_.end(), 0);
        for (Slot& s : slots_) {
            if (s.active) {
                mix_voice(s, n);
            }
        }
        for (int i = 0; i < n; ++i) {
            const std::int64_t master = volume_[index_of(Volume::Master)].next();
            const std::int64_t ve = volume_[index_of(Volume::Effects)].next();
            const std::int64_t vm = volume_[index_of(Volume::Music)].next();
            if (background_ && fade_ > 0) {
                --fade_;
            } else if (!background_ && fade_ < kFadeFrames) {
                ++fade_;
            }
            const std::int64_t all = (master * (std::int64_t{fade_} * kUnity / kFadeFrames)) >> 16;
            for (int side = 0; side < 2; ++side) {
                const auto k = static_cast<std::size_t>(2 * i + side);
                const std::int64_t mixed = (fx[k] * ve + music[k] * vm) >> 16;
                out[2 * (done + i) + side] = saturate16((mixed * all) >> 16);
            }
        }
        done += n;
    }
}

} // namespace wof
