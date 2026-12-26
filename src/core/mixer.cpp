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

// The accumulators (kMixChunk frames x 2 sides each): for each SoundKind, the effects that pause
// then those that don't, so each type is scaled by its volume once a frame (not once a voice);
// then the music.
constexpr std::size_t kSide = 2 * kMixChunk;
constexpr std::size_t kFreeAcc = kSide; // past a kind's effects that pause, those that don't
constexpr std::size_t kKindAcc = 2 * kSide;
constexpr std::size_t kMusicAcc = kSoundKinds * kKindAcc;
constexpr std::size_t kEarsAcc = kMusicAcc + kSide; // the ears' voices: pausing, then not
constexpr int kEarsSlots = 2; // the last slots: the one that doesn't pause, then the one that does
constexpr std::size_t kAccSize = kEarsAcc + 2 * kSide;

// Where an effect of kind `k` adds itself: its kind's pair, the first (pausing) or the second.
constexpr std::size_t effects_acc(SoundKind k, bool pausing) noexcept {
    return static_cast<std::size_t>(k) * kKindAcc + (pausing ? 0 : kFreeAcc);
}

// An engine-model voice's fade, Q24: in over kModelAttack, out over kModelRelease.
constexpr std::int64_t kFadeUnity = std::int64_t{1} << 24;
constexpr std::int64_t kFadeIn = kFadeUnity / kModelAttack;
constexpr std::int64_t kFadeOut = kFadeUnity / kModelRelease;
// Its time scale (Doppler): a half to 2.
constexpr float kRunPitchLo = 0.5f;
constexpr float kRunPitchHi = 2.0f;

} // namespace

void Mixer::Ramp::jump(std::int32_t v) noexcept {
    fine = std::int64_t{v} * kRampFrames;
    target = v;
    step = 0;
    left = 0;
}

void Mixer::Ramp::to(std::int32_t v, int frames) noexcept {
    target = v;
    const std::int64_t want = std::int64_t{v} * kRampFrames;
    if (want == fine) {
        step = 0;
        left = 0;
        return;
    }
    // (from a still value over kRampFrames, exact; any other, its last frame lands on it)
    left = std::max(1, frames);
    step = (want - fine) / left;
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

void Mixer::Sweep::jump(std::int32_t mhz) noexcept {
    target = std::clamp(mhz, kMinCutoffMhz, kMaxCutoffMhz);
    fine = std::int64_t{target} << 8;
    ratio = std::int64_t{1} << 30;
    left = 0;
}

void Mixer::Sweep::to(std::int32_t mhz) noexcept {
    target = std::clamp(mhz, kMinCutoffMhz, kMaxCutoffMhz);
    const std::int64_t want = std::int64_t{target} << 8;
    if (want == fine || fine <= 0) {
        jump(target); // there already (or never set: no glide from nothing)
        return;
    }
    // The same ratio each frame: the kRampFrames-th root of the whole change (at most 2000 times
    // either way, so a frame's at most 1.03 times: fine x ratio stays well inside 64 bits).
    ratio = std::llround(
        std::pow(static_cast<double>(want) / static_cast<double>(fine), 1.0 / kRampFrames) *
        1073741824.0);
    left = kRampFrames;
}

std::int32_t Mixer::Sweep::next() noexcept {
    if (left > 0) {
        --left;
        fine = left == 0 ? std::int64_t{target} << 8 : (fine * ratio) >> 30;
    }
    return value();
}

Mixer::Mixer(int voice_cap, int music_voices)
    : slots_(static_cast<std::size_t>(std::clamp(voice_cap, 1, kMaxVoiceCap) +
                                      std::clamp(music_voices, 1, kMaxVoiceCap) + kEarsSlots)),
      effects_cap_(std::clamp(voice_cap, 1, kMaxVoiceCap)),
      synth_buf_(static_cast<std::size_t>(kMixChunk)),
      runs_(static_cast<std::size_t>(kEngineModelVoices)),
      run_out_(static_cast<std::size_t>(kMixChunk)),
      run_tmp_(static_cast<std::size_t>(kModelAhead)), guns_(static_cast<std::size_t>(kGunVoices)),
      gun_buf_(static_cast<std::size_t>(kMixChunk)), hits_(static_cast<std::size_t>(kHitVoices)),
      crashes_(static_cast<std::size_t>(kCrashVoices)),
      side_buf_(static_cast<std::size_t>(kMixChunk)), acc_(kAccSize),
      wide_(static_cast<std::size_t>(2 * kMixChunk)) {
    percent_.fill(100);
    for (Ramp& r : volume_) {
        r.jump(kUnity);
    }
    pause_.jump(kUnity);
}

int Mixer::capacity(Bus bus) const noexcept {
    return bus == Bus::Effects ? effects_cap_
                               : static_cast<int>(slots_.size()) - effects_cap_ - kEarsSlots;
}

int Mixer::active() const noexcept {
    return static_cast<int>(
        std::count_if(slots_.begin(), slots_.end(), [](const Slot& s) { return s.active; }));
}

int Mixer::free_voices(Bus bus) const noexcept {
    const auto from =
        slots_.begin() + static_cast<std::ptrdiff_t>(bus == Bus::Effects ? 0 : effects_cap_);
    const auto to = bus == Bus::Effects ? slots_.begin() + static_cast<std::ptrdiff_t>(effects_cap_)
                                        : slots_.end() - kEarsSlots;
    return static_cast<int>(std::count_if(from, to, [](const Slot& s) { return !s.active; }));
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
    if (s.pops >= 0) {
        EngineRun& run = runs_[static_cast<std::size_t>(s.pops)];
        for (int e = 0; e < run.engines; ++e) {
            run.model[static_cast<std::size_t>(e)].set(pops_inputs(p.pops, e, p.engine.highcut));
        }
        VoiceParams same = p;
        same.pops = s.asked.pops;
        const bool alone = same == s.asked && p.pops != s.asked.pops;
        s.asked = p;
        if (alone) {
            return; // nothing of the recipe's own: a glide it's on goes on as it was
        }
        run.pitch.to(to_q16(p.pitch, kRunPitchLo, kRunPitchHi));
    }
    s.gain = to_q16(p.gain, 0.0f, 2.0f);
    const std::int64_t gain = p.trim == 1.0f ? s.gain : to_q16(p.gain * p.trim, 0.0f, 4.0f);
    // Equal-power pan: each side the cosine and sine of a quarter turn's share, so a sound keeps
    // its loudness as it crosses (0.707 a side in the middle).
    const float share = (std::clamp(p.pan, -1.0f, 1.0f) + 1.0f) * 0.5f;
    const auto phase = static_cast<std::uint32_t>(std::lround(share * 1073741824.0f));
    const std::int64_t l = sine_q31(phase + (1u << 30u)) >> 15;
    const std::int64_t r = sine_q31(phase) >> 15;
    const auto lg = static_cast<std::int32_t>((gain * l) >> 16);
    const auto rg = static_cast<std::int32_t>((gain * r) >> 16);
    if (glide) {
        s.left.to(lg);
        s.right.to(rg);
    } else {
        s.left.jump(lg);
        s.right.jump(rg);
    }
    const std::int32_t pitch = to_q16(p.pitch, 0.125f, 8.0f);
    if (s.run >= 0) {
        // An engine-model voice: its time scale glides; its engines glide to their inputs.
        EngineRun& run = runs_[static_cast<std::size_t>(s.run)];
        const std::int32_t scale = to_q16(p.pitch, kRunPitchLo, kRunPitchHi);
        if (glide) {
            run.pitch.to(scale);
        } else {
            run.pitch.jump(scale);
        }
        for (int e = 0; e < run.engines; ++e) {
            run.model[static_cast<std::size_t>(e)].set(p.model[static_cast<std::size_t>(e)]);
        }
    } else if (s.gun >= 0) {
        // A gun voice: its Doppler.
        guns_[static_cast<std::size_t>(s.gun)].voice.heard(pitch);
    } else if (s.hit >= 0) {
        hits_[static_cast<std::size_t>(s.hit)].voice.heard(pitch);
    } else if (s.crash >= 0) {
        crashes_[static_cast<std::size_t>(s.crash)].voice.heard(pitch);
    } else if (s.continuous) {
        apply_faults(s, p, glide);
        if (glide) {
            s.synth.set_pitch(pitch);
            s.synth.set_rpm(to_q16(p.rpm, 0.125f, 8.0f));
            s.synth.set_tune(p.engine);
        }
    } else {
        s.pitch = static_cast<std::uint32_t>(pitch);
    }
    // The muffle, so neither way clicks: coming on, its cutoff sweeps down from open as the
    // filtered sound fades in over the plain one (so the filter's start is never heard); going
    // off, the cutoff sweeps up to open, then the plain sound fades back in before the filter goes
    // (mix_voice).
    const std::int32_t cut =
        p.muffle_hz >= kOpenHz
            ? kMaxCutoffMhz
            : std::min(kMaxCutoffMhz, static_cast<std::int32_t>(
                                          std::lround(std::max(10.0f, p.muffle_hz) * 1000.0f)));
    if (!s.muffled && cut < kMaxCutoffMhz) {
        s.muffled = true;
        s.settle = true;
        s.cut.jump(glide ? kMaxCutoffMhz : cut);
        s.plain.jump(glide ? kUnity : 0); // a voice started muffled is muffled from its start
    }
    if (s.muffled) {
        if (glide) {
            s.cut.to(cut);
        } else {
            s.cut.jump(cut);
        }
        if (cut < kMaxCutoffMhz) {
            s.plain.to(0); // the filtered sound (again, if it was going off)
        } else if (s.plain.target == 0) {
            s.plain.jump(s.plain.value()); // off before it was fully on: held till it's open
        }
    }
}

void Mixer::apply_faults(Slot& s, const VoiceParams& p, bool glide) noexcept {
    const bool any = p.model[0].faults.any() || p.model[1].faults.any();
    if (!s.hurt && !any && p.model[0].firing && p.model[1].firing) {
        return; // whole, as nearly every one is
    }
    if (!s.hurt) {
        s.hurt = true;
        for (std::size_t e = 0; e < s.faults.size(); ++e) {
            s.faults[e].start(s.seed * 2 + static_cast<std::uint32_t>(e));
            if (!glide && !p.model[e].firing && !p.model[e].faults.any()) {
                s.faults[e].hush();
            }
        }
    }
    s.dead = 0;
    for (std::size_t e = 0; e < s.faults.size(); ++e) {
        const EngineInputs& in = p.model[e];
        s.faults[e].set(in.faults, in.firing);
        s.turns[e] = std::int64_t{std::max(0, in.rpm)} * kUnity / 5'760'000;
        s.dead |= !in.firing && !in.faults.any() ? 1u << e : 0u;
    }
}

std::int64_t Mixer::heard_gain(std::int64_t gain, SoundKind kind) const noexcept {
    if (kind == SoundKind::None || static_cast<int>(kind) >= kSoundKinds) {
        return gain;
    }
    return (gain * volume_[index_of(type_volume(kind))].target) >> 16;
}

std::int64_t Mixer::heard_loud(std::int64_t gain, SoundKind kind, float level, std::uint32_t played,
                               std::uint32_t full, std::uint32_t length) const noexcept {
    const std::int64_t heard = heard_gain(gain, kind);
    if (level == 1.0f && length == 0) {
        return heard;
    }
    const float left = length > 0 ? still_loud(played, full, length) : 1.0f;
    return std::llround(static_cast<float>(heard) * std::clamp(level, 0.0f, 16.0f) * left);
}

bool Mixer::keeps(const PlayOptions& how) const noexcept {
    if (!how.keep || how.bus != Bus::Effects) {
        return false;
    }
    const auto kept_now = std::count_if(slots_.begin(), slots_.end(), [](const Slot& s) {
        return s.active && s.keep && !s.stopping;
    });
    return kept_now < kMaxKept;
}

Mixer::Slot* Mixer::pick_slot(const VoiceParams& params, const PlayOptions& how) noexcept {
    if (how.ears && how.bus == Bus::Effects) {
        return &slots_[slots_.size() - (how.pauses ? 1 : 2)]; // its own place, whatever's there
    }
    // Each bus picks from its own voices: the effects' first, then the music's.
    const auto from = static_cast<std::size_t>(how.bus == Bus::Effects ? 0 : effects_cap_);
    const auto to = how.bus == Bus::Effects ? static_cast<std::size_t>(effects_cap_)
                                            : slots_.size() - kEarsSlots;
    const SoundKind kind = how.bus == Bus::Effects ? how.kind : SoundKind::None;
    const std::int64_t mine = heard_loud(to_q16(params.gain, 0.0f, 2.0f), kind, how.level, 0, 0, 0);
    for (std::size_t i = from; i < to; ++i) {
        if (!slots_[i].active) {
            return &slots_[i];
        }
    }
    // Every voice is busy: the quietest as heard goes, the oldest of equals, never a kept one;
    // unless the new one would be the quietest and isn't kept itself. One heard at nothing (its
    // type at 0, or its own gain) goes first of all (#408, Type volumes in the drop order), then
    // one fading out, which its holder has let go of already.
    Slot* pick = nullptr;
    std::int64_t quietest = 0;
    bool pick_fading = false;
    for (std::size_t i = from; i < to; ++i) {
        Slot& s = slots_[i];
        if (s.keep && !s.stopping) {
            continue;
        }
        const std::int64_t heard =
            heard_loud(s.gain, s.kind, s.loud, s.played, s.loud_full, s.loud_length);
        const std::int64_t a = s.stopping ? 0 : heard;
        const bool fading = s.stopping && heard > 0; // still heard, for now
        if (pick == nullptr || a < quietest || (a == quietest && pick_fading && !fading) ||
            (a == quietest && fading == pick_fading &&
             static_cast<std::int32_t>(s.serial - pick->serial) < 0)) {
            pick = &s;
            quietest = a;
            pick_fading = fading;
        }
    }
    if (pick == nullptr) {
        return nullptr; // every voice kept (a cap under kMaxKept + 1)
    }
    return mine < quietest && !keeps(how) ? nullptr : pick;
}

VoiceId Mixer::start_slot(bool continuous, const VoiceParams& params,
                          const PlayOptions& how) noexcept {
    Slot* pick = pick_slot(params, how);
    if (pick == nullptr) {
        return {};
    }
    const bool keep = keeps(how);
    // One playing ended to make room is told (a voice already stopping has been let go).
    dropped_ = pick->active && !pick->stopping
                   ? VoiceId{static_cast<std::uint32_t>(pick - slots_.data()), pick->serial}
                   : VoiceId{};
    end(*pick); // its engines back, if it had any
    *pick = Slot{};
    pick->active = true;
    pick->keep = keep;
    pick->continuous = continuous;
    pick->bus = how.bus;
    pick->ears = how.ears && how.bus == Bus::Effects;
    pick->pauses = how.pauses;
    pick->loud = how.level;
    pick->loud_full = static_cast<std::uint32_t>(std::max(0, how.full));
    pick->loud_length = static_cast<std::uint32_t>(std::max(0, how.length));
    // One that rings has a share of its own while the effects are held: none under a menu.
    pick->rings = how.rings && how.bus == Bus::Effects && how.pauses;
    pick->hold.jump(hold_ == EffectsHold::Paused ? 0 : kUnity);
    // The music has no types; a kind past SoundKind's is none.
    pick->kind = how.bus == Bus::Effects && static_cast<int>(how.kind) < kSoundKinds
                     ? how.kind
                     : SoundKind::None;
    if (++next_serial_ == 0) {
        ++next_serial_; // 0 is no voice
    }
    pick->serial = next_serial_;
    pick->seed = how.seed;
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
        s->pos = static_cast<std::uint64_t>(std::clamp(how.from, 0, length - 1)) << 16u;
        s->owner = how.owner;
    }
    return id;
}

VoiceId Mixer::play_continuous(const Recipe& recipe, const VoiceParams& params,
                               const PlayOptions& how) noexcept {
    const VoiceId id = start_slot(true, params, how);
    if (Slot* s = find(id)) {
        s->synth.start(recipe, how.seed, to_q16(params.pitch, 0.125f, 8.0f), kUnity, params.engine,
                       to_q16(params.rpm, 0.125f, 8.0f));
        if (recipe.afterfire.size > 0) {
            start_pops(*s, recipe, params);
        }
    }
    return id;
}

int Mixer::spare_run() const noexcept {
    const auto spare =
        std::find_if(runs_.begin(), runs_.end(), [](const EngineRun& r) { return !r.used; });
    return spare != runs_.end() ? static_cast<int>(spare - runs_.begin()) : -1;
}

void Mixer::start_pops(Slot& s, const Recipe& recipe, const VoiceParams& p) noexcept {
    const int at = spare_run();
    if (at < 0) {
        return;
    }
    EngineRun& r = runs_[static_cast<std::size_t>(at)];
    r.used = true;
    r.engines = std::clamp(p.engine.engines, 1, 2);
    const auto rated =
        static_cast<int>((std::int64_t{recipe_rpm(recipe)} * p.engine.rpm_factor) >> 16);
    const EngineBuild build = pops_build(recipe, rated);
    for (int e = 0; e < r.engines; ++e) {
        r.model[static_cast<std::size_t>(e)].start(
            build, engine_seed("pops", e, static_cast<int>(s.seed & 0x7fffffffu)),
            pops_inputs(p.pops, e, p.engine.highcut));
    }
    r.pitch.jump(to_q16(p.pitch, kRunPitchLo, kRunPitchHi));
    r.fade = 0;
    r.releasing = false;
    r.have = 0;
    r.frac = 0;
    s.pops = at;
    s.asked = p;
}

VoiceId Mixer::play_engine(const EngineBuild& build, const EngineRow& row, int engines,
                           const std::array<std::uint32_t, 2>& seeds, const VoiceParams& params,
                           const PlayOptions& how) noexcept {
    // A voice for it first: none (its bus full of louder voices), and nothing is ended for it.
    if (pick_slot(params, how) == nullptr) {
        return {};
    }
    // Its engines from the pool; all in use, one fading out gives its own up, or a recipe its pops.
    int spare = spare_run();
    for (Slot& s : slots_) {
        if (spare < 0 && s.active && s.run >= 0 && s.stopping) {
            spare = s.run;
            end(s);
        }
    }
    for (Slot& s : slots_) {
        if (spare < 0 && s.active && s.pops >= 0) {
            spare = s.pops;
            s.pops = -1;
        }
    }
    if (spare < 0) {
        return {};
    }
    const VoiceId id = start_slot(false, params, how);
    Slot* s = find(id);
    if (s == nullptr) {
        return {};
    }
    EngineRun& r = runs_[static_cast<std::size_t>(spare)];
    r.used = true;
    r.engines = std::clamp(engines, 1, 2);
    for (int e = 0; e < r.engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        r.model[i].start(build, row, seeds[i], params.model[i]);
    }
    r.pitch.jump(to_q16(params.pitch, kRunPitchLo, kRunPitchHi));
    r.fade = 0;
    r.releasing = false;
    r.have = 0;
    r.frac = 0;
    s->run = spare;
    return id;
}

int Mixer::engines_playing() const noexcept {
    return static_cast<int>(std::count_if(slots_.begin(), slots_.end(),
                                          [](const Slot& s) { return s.active && s.run >= 0; }));
}

VoiceId Mixer::play_guns(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
                         const std::array<std::uint32_t, kMaxGunSlots>& seeds,
                         const GunSoundParams& gun, const VoiceParams& params,
                         const PlayOptions& how) noexcept {
    // A voice for it first: none (its bus full of louder voices), and nothing is ended for it.
    if (pick_slot(params, how) == nullptr) {
        return {};
    }
    // Its state from the pool; all in use, one ringing out gives its own up.
    auto spare = std::find_if(guns_.begin(), guns_.end(), [](const GunRun& g) { return !g.used; });
    if (spare == guns_.end()) {
        for (Slot& s : slots_) {
            if (s.active && s.gun >= 0 && s.stopping) {
                const int at = s.gun;
                end(s);
                spare = guns_.begin() + at;
                break;
            }
        }
    }
    if (spare == guns_.end()) {
        return {};
    }
    const VoiceId id = start_slot(false, params, how);
    Slot* s = find(id);
    if (s == nullptr) {
        return {};
    }
    s->owner = how.owner;
    spare->used = true;
    spare->voice.start(slots, slot_count, seeds, gun);
    spare->voice.heard(to_q16(params.pitch, 0.125f, 8.0f));
    s->gun = static_cast<int>(spare - guns_.begin());
    return id;
}

void Mixer::fire(VoiceId id, const std::array<int, kMaxGunSlots>& rounds) noexcept {
    Slot* s = find(id);
    if (s != nullptr && s->gun >= 0 && !s->stopping) {
        guns_[static_cast<std::size_t>(s->gun)].voice.fire(rounds);
    }
}

int Mixer::guns_playing() const noexcept {
    return static_cast<int>(
        std::count_if(guns_.begin(), guns_.end(), [](const GunRun& g) { return g.used; }));
}

const GunVoice* Mixer::gun_voice(VoiceId id) const noexcept {
    const Slot* s = find(id);
    return s != nullptr && s->gun >= 0 ? &guns_[static_cast<std::size_t>(s->gun)].voice : nullptr;
}

VoiceId Mixer::play_hits(const HitTables* tables, const GunSoundParams& gun, HitBody body,
                         bool wide, const VoiceParams& params, const PlayOptions& how) noexcept {
    // As a gun voice: a voice for it first, then its state from the pool, one ringing out giving
    // its own up.
    if (tables == nullptr || pick_slot(params, how) == nullptr) {
        return {};
    }
    auto spare = std::find_if(hits_.begin(), hits_.end(), [](const HitRun& h) { return !h.used; });
    if (spare == hits_.end()) {
        for (Slot& s : slots_) {
            if (s.active && s.hit >= 0 && s.stopping) {
                const int at = s.hit;
                end(s);
                spare = hits_.begin() + at;
                break;
            }
        }
    }
    if (spare == hits_.end()) {
        return {};
    }
    const VoiceId id = start_slot(false, params, how);
    Slot* s = find(id);
    if (s == nullptr) {
        return {};
    }
    s->owner = how.owner;
    spare->used = true;
    spare->voice.start(tables, gun, body, wide);
    spare->voice.heard(to_q16(params.pitch, 0.125f, 8.0f));
    spare->right_muffle = Svf{};
    s->hit = static_cast<int>(spare - hits_.begin());
    return id;
}

void Mixer::hit(VoiceId id, const HitShot& h) noexcept {
    Slot* s = find(id);
    if (s != nullptr && s->hit >= 0 && !s->stopping) {
        hits_[static_cast<std::size_t>(s->hit)].voice.hit(h);
    }
}

int Mixer::hits_playing() const noexcept {
    return static_cast<int>(
        std::count_if(hits_.begin(), hits_.end(), [](const HitRun& h) { return h.used; }));
}

const HitVoice* Mixer::hit_voice(VoiceId id) const noexcept {
    const Slot* s = find(id);
    return s != nullptr && s->hit >= 0 ? &hits_[static_cast<std::size_t>(s->hit)].voice : nullptr;
}

VoiceId Mixer::take_dropped() noexcept {
    const VoiceId d = dropped_;
    dropped_ = VoiceId{};
    return d;
}

bool Mixer::kept(VoiceId id) const noexcept {
    const Slot* s = find(id);
    return s != nullptr && s->keep;
}

std::int64_t Mixer::engines_cut() const noexcept {
    std::int64_t all = 0;
    for (const EngineRun& r : runs_) {
        for (const EngineModel& m : r.model) {
            all += m.cut();
        }
    }
    for (const Slot& s : slots_) {
        all += s.synth.cut_flat();
    }
    return all;
}

void Mixer::end(Slot& s) noexcept {
    if (s.run >= 0) {
        runs_[static_cast<std::size_t>(s.run)].used = false;
        s.run = -1;
    }
    if (s.pops >= 0) {
        runs_[static_cast<std::size_t>(s.pops)].used = false;
        s.pops = -1;
    }
    if (s.gun >= 0) {
        guns_[static_cast<std::size_t>(s.gun)].used = false;
        s.gun = -1;
    }
    if (s.hit >= 0) {
        hits_[static_cast<std::size_t>(s.hit)].used = false;
        s.hit = -1;
    }
    if (s.crash >= 0) {
        crashes_[static_cast<std::size_t>(s.crash)].used = false;
        s.crash = -1;
    }
    s.active = false;
}

void Mixer::render_run(EngineRun& r, int frames) noexcept {
    // Enough of the models ahead for this chunk at its fastest (the pitch glides between where it
    // is and where it's going), and the one after for the straight line between.
    const std::int64_t fastest = std::max<std::int64_t>(r.pitch.value(), r.pitch.target);
    const auto need = static_cast<int>(
        std::min<std::int64_t>(kModelAhead, ((r.frac + fastest * frames) >> 16) + 2));
    if (need > r.have) {
        const int count = need - r.have;
        std::fill_n(r.ahead.begin() + r.have, count, 0);
        for (int e = 0; e < r.engines; ++e) {
            EngineModel& m = r.model[static_cast<std::size_t>(e)];
            if (m.silent()) {
                continue; // stopped turning (a twin's shot-out engine): nothing to add
            }
            m.render(run_tmp_.data(), count);
            for (int i = 0; i < count; ++i) {
                r.ahead[static_cast<std::size_t>(r.have + i)] +=
                    run_tmp_[static_cast<std::size_t>(i)];
            }
        }
        r.have = need;
    }
    for (int i = 0; i < frames; ++i) {
        const auto at = static_cast<std::size_t>(r.frac >> 16u);
        const std::int64_t a = r.ahead[at];
        const std::int64_t b = r.ahead[at + 1];
        const std::int64_t x = a + (((b - a) * static_cast<std::int64_t>(r.frac & 0xffffu)) >> 16);
        if (r.releasing) {
            r.fade = std::max<std::int64_t>(0, r.fade - kFadeOut);
        } else if (r.fade < kFadeUnity) {
            r.fade = std::min(kFadeUnity, r.fade + kFadeIn);
        }
        run_out_[static_cast<std::size_t>(i)] = static_cast<std::int32_t>((x * r.fade) >> 24);
        r.frac += static_cast<std::uint32_t>(r.pitch.next());
    }
    // What's been read past goes.
    const auto used = static_cast<int>(
        std::min<std::uint32_t>(r.frac >> 16u, static_cast<std::uint32_t>(r.have)));
    std::copy(r.ahead.begin() + used, r.ahead.begin() + r.have, r.ahead.begin());
    r.have -= used;
    r.frac -= static_cast<std::uint32_t>(used) << 16u;
}

void Mixer::set(VoiceId id, const VoiceParams& params) noexcept {
    Slot* s = find(id);
    if (s == nullptr || (s->stopping && !s->continuous && s->gun < 0 && s->hit < 0)) {
        return; // gone, or fading out (a gun voice or hit stream ringing out is still heard as set)
    }
    apply(*s, params, true);
}

void Mixer::stop(VoiceId id) noexcept {
    Slot* s = find(id);
    if (s == nullptr || s->stopping) {
        return;
    }
    s->stopping = true;
    if (s->gun >= 0) {
        // No more shots; the last ring out (mix_voice ends it once they have).
        guns_[static_cast<std::size_t>(s->gun)].voice.cease();
    } else if (s->hit >= 0) {
        hits_[static_cast<std::size_t>(s->hit)].voice.cease();
    } else if (s->run >= 0) {
        // It fades out as it was (a plane out of range or out-ranked still runs; a dead engine has
        // already stopped firing by its inputs, note 7).
        runs_[static_cast<std::size_t>(s->run)].releasing = true;
    } else if (s->continuous) {
        s->synth.release();
        if (s->pops >= 0) {
            runs_[static_cast<std::size_t>(s->pops)].releasing = true;
        }
    } else {
        const int frames = s->rings ? kRingStopFrames : kRampFrames;
        s->left.to(0, frames);
        s->right.to(0, frames);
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

VoiceId Mixer::play_crash(const CrashTables* tables, const CrashPlan& plan,
                          const VoiceParams& params, const PlayOptions& how) noexcept {
    if (tables == nullptr || plan.count <= 0 || pick_slot(params, how) == nullptr) {
        return {};
    }
    const auto spare =
        std::find_if(crashes_.begin(), crashes_.end(), [](const CrashRun& r) { return !r.used; });
    if (spare == crashes_.end()) {
        return {};
    }
    const VoiceId id = start_slot(false, params, how);
    if (Slot* s = find(id)) {
        s->crash = static_cast<int>(spare - crashes_.begin());
        s->owner = how.owner;
        spare->used = true;
        spare->voice.start(tables, plan);
        spare->voice.heard(to_q16(params.pitch, 0.125f, 8.0f));
    }
    return id;
}

void Mixer::set_hearing(const Muffle& m, bool board) noexcept {
    const std::int32_t mhz =
        m.hz >= kOpenHz
            ? kMaxCutoffMhz
            : std::min(kMaxCutoffMhz,
                       static_cast<std::int32_t>(std::lround(std::max(10.0f, m.hz) * 1000.0f)));
    ears_[board ? 1 : 0].to(mhz, to_q16(m.gain, 0.0f, 1.0f));
}

void Mixer::Ears::to(std::int32_t mhz, std::int32_t gain) noexcept {
    const bool open = mhz >= kMaxCutoffMhz;
    if (!on) {
        if (open && gain == kUnity) {
            return;
        }
        // From open hearing down, the filtered sound fading in over the plain, as a voice's muffle:
        // its filters' start is never heard.
        on = true;
        settle = true;
        cut.jump(kMaxCutoffMhz);
        plain.jump(kUnity);
        loss.jump(kUnity);
    }
    if (mhz != cut.target) {
        cut.to(mhz);
    }
    if (gain != loss.target) {
        loss.to(gain);
    }
    if (!open) {
        if (plain.target != 0) {
            plain.to(0);
        }
    } else if (plain.target == 0 && !plain.still()) {
        plain.jump(plain.value()); // open again before it was fully on: held till it is
    }
}

void Mixer::Ears::next(std::int64_t& l, std::int64_t& r) noexcept {
    const auto fit = [](std::int64_t v) {
        return static_cast<std::int32_t>(std::clamp<std::int64_t>(v, -(1 << 24), 1 << 24));
    };
    const std::int32_t at = cut.next();
    if (settle) {
        left.settle(fit(l));
        right.settle(fit(r));
        settle = false;
    }
    if (at != left.cutoff()) {
        left.set_cutoff(at);
        right.set_cutoff(at);
    }
    const std::int64_t dull_l = left.low(fit(l));
    const std::int64_t dull_r = right.low(fit(r));
    const bool open = at >= kMaxCutoffMhz && cut.still();
    if (open && plain.target != kUnity) {
        plain.to(kUnity);
    }
    const std::int64_t clear = plain.next();
    const std::int64_t gain = loss.next();
    l = ((dull_l + (((l - dull_l) * clear) >> 16)) * gain) >> 16;
    r = ((dull_r + (((r - dull_r) * clear) >> 16)) * gain) >> 16;
    if (open && plain.still() && clear == kUnity && loss.still() && gain == kUnity) {
        on = false; // open hearing again: not run at all
    }
}

void Mixer::hold_effects(EffectsHold hold, int fade) noexcept {
    if (hold == hold_) {
        return;
    }
    hold_ = hold;
    pause_.to(hold == EffectsHold::None ? kUnity : 0,
              hold == EffectsHold::Ending ? std::max(1, fade) : kRampFrames);
    for (Slot& s : slots_) {
        if (s.active && s.rings) {
            s.hold.to(hold == EffectsHold::Paused ? 0 : kUnity);
        }
    }
}

void Mixer::mix_voice(Slot& s, std::int32_t* acc, int frames) noexcept {
    s.played += static_cast<std::uint32_t>(frames);
    EngineRun* run = s.run >= 0 ? &runs_[static_cast<std::size_t>(s.run)] : nullptr;
    GunVoice* gun = s.gun >= 0 ? &guns_[static_cast<std::size_t>(s.gun)].voice : nullptr;
    HitRun* hit = s.hit >= 0 ? &hits_[static_cast<std::size_t>(s.hit)] : nullptr;
    CrashVoice* crash = s.crash >= 0 ? &crashes_[static_cast<std::size_t>(s.crash)].voice : nullptr;
    const bool wide = hit != nullptr && hit->voice.wide(); // its right side has a sound of its own
    if (hit != nullptr) {
        hit->voice.render(gun_buf_.data(), wide ? side_buf_.data() : nullptr, frames);
    } else if (crash != nullptr) {
        crash->render(run_out_.data(), frames);
    } else if (run != nullptr) {
        render_run(*run, frames);
    } else if (gun != nullptr) {
        gun->render(gun_buf_.data(), frames);
    } else if (s.continuous) {
        if (s.hurt) {
            s.synth.render_hurt(synth_buf_.data(), frames, s.faults, s.turns, s.dead, s.fault_at);
        } else {
            s.synth.render(synth_buf_.data(), frames);
        }
        if (s.pops >= 0) {
            render_run(runs_[static_cast<std::size_t>(s.pops)], frames);
        }
    }
    for (int i = 0; i < frames; ++i) {
        std::int32_t x = 0;
        if (run != nullptr || crash != nullptr) {
            x = run_out_[static_cast<std::size_t>(i)];
        } else if (gun != nullptr || hit != nullptr) {
            x = gun_buf_[static_cast<std::size_t>(i)];
        } else if (s.continuous) {
            x = synth_buf_[static_cast<std::size_t>(i)];
            if (s.pops >= 0) {
                // (more than 16 bits: nothing is cut flat here)
                x += static_cast<std::int32_t>(
                    (run_out_[static_cast<std::size_t>(i)] * kPopsOver) >> 16);
            }
        } else {
            // A one-shot resampled by its pitch: between its samples, a straight line.
            const std::uint64_t at = s.pos >> 16u;
            const auto length = static_cast<std::uint64_t>(s.length);
            if (at >= length) {
                end(s);
                return;
            }
            const std::int32_t a = s.samples[at];
            const std::int32_t b = at + 1 < length ? s.samples[at + 1] : 0;
            const auto frac = static_cast<std::int64_t>(s.pos & 0xffffu);
            x = a + static_cast<std::int32_t>((std::int64_t{b - a} * frac) >> 16);
            s.pos += s.pitch;
        }
        std::int32_t side = wide ? side_buf_[static_cast<std::size_t>(i)] : 0;
        if (s.muffled) {
            const std::int32_t cut = s.cut.next();
            if (s.settle) {
                s.muffle.settle(x);
                if (wide) {
                    hit->right_muffle.settle(side);
                }
                s.settle = false;
            }
            if (cut != s.muffle.cutoff()) {
                s.muffle.set_cutoff(cut);
            }
            if (wide && cut != hit->right_muffle.cutoff()) {
                hit->right_muffle.set_cutoff(cut);
            }
            const std::int32_t filtered = s.muffle.low(x);
            // Glided open, the filter still lags the plain sound a little (a tenth of a radian at
            // 4 kHz), so the plain sound fades in over kRampFrames before the filter goes.
            const bool open = cut >= kMaxCutoffMhz && s.cut.still();
            if (open && s.plain.target != kUnity) {
                s.plain.to(kUnity);
            }
            const std::int32_t plain = s.plain.next();
            x = filtered + static_cast<std::int32_t>(((std::int64_t{x} - filtered) * plain) >> 16);
            if (wide) {
                const std::int32_t dull = hit->right_muffle.low(side);
                side =
                    dull + static_cast<std::int32_t>(((std::int64_t{side} - dull) * plain) >> 16);
            }
            if (open && plain == kUnity && s.plain.still()) {
                s.muffled = false; // the plain sound: the filter goes
            }
        }
        std::int64_t l = s.left.next();
        std::int64_t r = s.right.next();
        if (s.rings) {
            const std::int64_t share = s.hold.next();
            l = (l * share) >> 16;
            r = (r * share) >> 16;
        }
        acc[2 * i] += static_cast<std::int32_t>((x * l) >> 16);
        acc[2 * i + 1] += static_cast<std::int32_t>(((wide ? side : x) * r) >> 16);
    }
    if (run != nullptr) {
        // Let go: gone once faded out, or sooner once every engine has stopped turning.
        bool turning = false;
        for (int e = 0; e < run->engines; ++e) {
            turning = turning || !run->model[static_cast<std::size_t>(e)].silent();
        }
        if (s.stopping && (run->fade == 0 || !turning)) {
            end(s);
        }
    } else if (crash != nullptr) {
        // Gone once its last layer has died away, or it has faded out.
        if (crash->done() || (s.stopping && s.left.still() && s.right.still())) {
            end(s);
        }
    } else if (gun != nullptr || hit != nullptr) {
        // Stopped: gone once its last shots, or hits, have rung out.
        if (gun != nullptr ? gun->done() : hit->voice.done()) {
            end(s);
        }
    } else if (s.hurt && s.dead == 0 && s.faults[0].whole() && s.faults[1].whole() &&
               !s.synth.finished()) {
        s.hurt = false; // whole again: it plays as it did
    } else if (s.continuous ? s.synth.finished()
                            : s.stopping && s.left.still() && s.right.still()) {
        end(s);
    }
}

void FinalLimiter::next(std::int32_t& left, std::int32_t& right) noexcept {
    const auto high = [](std::int32_t v) {
        return std::max<std::int64_t>(std::int64_t{v}, -std::int64_t{v});
    };
    const std::int64_t most = std::max(high(left), high(right));
    const auto need = static_cast<std::int32_t>(
        most > kFinalCeiling ? (std::int64_t{kFinalCeiling} << 24) / most : kOpen);
    Frame& slot = frames_[static_cast<std::size_t>(at_)];
    const Frame out = slot;
    slot = {left, right};
    needs_[static_cast<std::size_t>(need_at_)] = need;
    need_at_ = need_at_ == kFinalLook ? 0 : need_at_ + 1;
    open_ = need < kOpen ? 0 : std::min(open_ + 1, kFinalLook + 1);
    if (open_ <= kFinalLook || held_ < kOpen || released_ < kOpen) {
        // The least any frame from the one going out to the one just in needs; back up from it at
        // the release, evenly over its last 0.2 dB, so it does get there and is exactly unity
        // after; and the last kFinalLook of those averaged, each no more than the frame going out
        // needs, so nor is their mean.
        const std::int32_t least =
            open_ > kFinalLook ? kOpen : *std::min_element(needs_.begin(), needs_.end());
        // The share of the way back to unity it makes each frame: one in the 120 ms's 5,760, Q32.
        constexpr std::int64_t kBack =
            (std::int64_t{1} << 32) / (std::int64_t{kFinalReleaseMs} * kSampleRate / 1000);
        constexpr std::int64_t kLast = kOpen / 262'144; // a frame: 0.2 dB in 120 ms
        const std::int64_t up = std::max<std::int64_t>(kLast, ((kOpen - released_) * kBack) >> 32);
        released_ = static_cast<std::int32_t>(std::min<std::int64_t>(
            {std::int64_t{kOpen}, std::int64_t{released_} + up, std::int64_t{least}}));
        std::int32_t& oldest = gains_[static_cast<std::size_t>(at_)];
        gain_sum_ += released_ - oldest;
        oldest = released_;
        held_ = static_cast<std::int32_t>(gain_sum_ / kFinalLook);
    }
    at_ = at_ + 1 == kFinalLook ? 0 : at_ + 1;
    if (held_ == kOpen) {
        left = out.left;
        right = out.right;
        return;
    }
    lowest_ = std::min(lowest_, held_);
    ++limited_;
    left = static_cast<std::int32_t>((std::int64_t{out.left} * held_) >> 24);
    right = static_cast<std::int32_t>((std::int64_t{out.right} * held_) >> 24);
}

void Mixer::mix(std::int16_t* out, int frames) noexcept {
    for (int done = 0; done < frames;) {
        const int n = std::min(kMixChunk, frames - done);
        mix_wide(n);
        std::transform(wide_.begin(), wide_.begin() + 2 * n, out + 2 * done,
                       [](std::int32_t v) { return saturate16(v); });
        done += n;
    }
}

void Mixer::play_out(std::int16_t* out, int frames) noexcept {
    for (int done = 0; done < frames;) {
        const int n = std::min(kMixChunk, frames - done);
        mix_wide(n);
        for (int i = 0; i < n; ++i) {
            std::int32_t* frame = wide_.data() + 2 * i;
            limiter_.next(frame[0], frame[1]);
            out[2 * (done + i)] = saturate16(frame[0]);
            out[2 * (done + i) + 1] = saturate16(frame[1]);
        }
        done += n;
    }
}

void Mixer::mix_wide(int n) noexcept {
    const std::int32_t* acc = acc_.data();
    const std::int32_t* music = acc_.data() + kMusicAcc;
    std::fill(acc_.begin(), acc_.end(), 0);
    // Paused and faded right out: the effects that pause hold their place (unplayed), and one
    // stopped meanwhile is gone at once (it's silent anyway).
    const bool holding = effects_paused() && pause_.still() && pause_.value() == 0;
    for (Slot& s : slots_) {
        if (!s.active) {
            continue;
        }
        // One that rings goes by its own share, held only under a menu.
        const bool pausing = s.bus == Bus::Effects && s.pauses && !s.rings;
        const bool held = s.rings ? hold_ == EffectsHold::Paused && s.hold.still() : holding;
        if ((pausing || s.rings) && held) {
            if (s.stopping) {
                end(s);
            }
            continue;
        }
        const std::size_t at = s.ears                ? kEarsAcc + (pausing ? 0 : kSide)
                               : s.bus == Bus::Music ? kMusicAcc
                                                     : effects_acc(s.kind, pausing);
        mix_voice(s, acc_.data() + at, n);
    }
    // The ears' voices, each at its own type's volume.
    const auto kind_of = [](const Slot& s) {
        return static_cast<std::size_t>(s.active ? s.kind : SoundKind::None);
    };
    const std::size_t in_world = kind_of(slots_.back());
    const std::size_t in_other = kind_of(slots_[slots_.size() - 2]);
    for (int i = 0; i < n; ++i) {
        const std::int64_t master = volume_[index_of(Volume::Master)].next();
        const std::int64_t ve = volume_[index_of(Volume::Effects)].next();
        const std::int64_t vm = volume_[index_of(Volume::Music)].next();
        // Each type's volume, on top of the effects' (#407); none of a type, Effects alone.
        std::array<std::int64_t, kSoundKinds> type{};
        type[0] = kUnity;
        for (std::size_t k = 1; k < type.size(); ++k) {
            type[k] = volume_[index_of(type_volume(static_cast<SoundKind>(k)))].next();
        }
        const std::int64_t share = pause_.next();
        if (background_ && fade_ > 0) {
            --fade_;
        } else if (!background_ && fade_ < kFadeFrames) {
            ++fade_;
        }
        const std::int64_t all = (master * (std::int64_t{fade_} * kUnity / kFadeFrames)) >> 16;
        std::array<std::int64_t, 2> world{}; // each side: the effects that pause, and the others
        std::array<std::int64_t, 2> other{};
        for (std::size_t side = 0; side < 2; ++side) {
            const std::size_t k = 2 * static_cast<std::size_t>(i) + side;
            // Each type at its volume, the held (pausing) and free sums apart; the pause's
            // share then once, on the held sum (#408, The pause fade): so at full share and
            // every type at 100 it's the plain sum, exactly, however many types sound.
            std::int64_t held = 0;
            std::int64_t unheld = 0;
            for (std::size_t kind = 0; kind < type.size(); ++kind) {
                const std::size_t at = kind * kKindAcc + k;
                held += acc[at] * type[kind];
                unheld += acc[at + kFreeAcc] * type[kind];
            }
            world[side] = held >> 16;
            other[side] = unheld >> 16;
        }
        // Your hearing, on the world's sum, and the board's on its own; then what's in your ears
        // past them.
        if (ears_[0].on) {
            ears_[0].next(world[0], world[1]);
        }
        if (ears_[1].on) {
            ears_[1].next(other[0], other[1]);
        }
        for (std::size_t side = 0; side < 2; ++side) {
            const std::size_t k = 2 * static_cast<std::size_t>(i) + side;
            world[side] += (acc[kEarsAcc + k] * type[in_world]) >> 16;
            other[side] += (acc[kEarsAcc + kSide + k] * type[in_other]) >> 16;
            const std::int64_t fx = ((world[side] * share) >> 16) + other[side];
            const std::int64_t mixed = (fx * ve + music[k] * vm) >> 16;
            wide_[k] = static_cast<std::int32_t>((mixed * all) >> 16);
        }
    }
}

void thin_commands(std::vector<MixerCommand>& waiting) {
    using Kind = MixerCommand::Kind;
    static_assert(static_cast<int>(Kind::BoardHearing) - static_cast<int>(Kind::Volumes) == 6,
                  "the seven settings kinds come together, Volumes first");
    // From the back, so each command knows what comes after it.
    std::vector<bool> handle_later(std::size_t{1} << 16u, false); // a later Set or Stop
    // A later Volumes, TypeVolumes, Mute, Background, Pause, Hearing, BoardHearing
    std::array<bool, 7> kind_later{};
    std::vector<bool> drop(waiting.size(), false);
    for (std::size_t i = waiting.size(); i-- > 0;) {
        const MixerCommand& c = waiting[i];
        switch (c.kind) {
        case Kind::Play:
        case Kind::Hits:
            drop[i] = true;
            break;
        case Kind::Set:
            drop[i] = handle_later[c.handle];
            handle_later[c.handle] = true;
            break;
        case Kind::Stop:
            handle_later[c.handle] = true;
            break;
        case Kind::Volumes:
        case Kind::TypeVolumes:
        case Kind::Mute:
        case Kind::Background:
        case Kind::Pause:
        case Kind::Hearing:
        case Kind::BoardHearing: {
            const auto k =
                static_cast<std::size_t>(c.kind) - static_cast<std::size_t>(Kind::Volumes);
            drop[i] = kind_later[k];
            kind_later[k] = true;
            break;
        }
        case Kind::Start:
        case Kind::StartEngine:
        case Kind::StartGuns:
        case Kind::StartHits:
        case Kind::StartBlast:
        case Kind::StartCrash:
        case Kind::StartFlak:
        case Kind::Fire:
        case Kind::StopAll:
        case Kind::Bank:
            break; // never dropped
        }
    }
    std::size_t kept = 0;
    for (std::size_t i = 0; i < waiting.size(); ++i) {
        if (!drop[i]) {
            waiting[kept++] = waiting[i];
        }
    }
    waiting.resize(kept);
}

} // namespace wof
