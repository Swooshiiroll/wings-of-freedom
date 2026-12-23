#include "core/blast_listen.hpp"

#include <algorithm>
#include <cmath>

#include "core/bomb_model.hpp"
#include "core/crash_sound.hpp"
#include "core/flak_sound.hpp"
#include "core/hash.hpp"
#include "core/world.hpp"
#include "core/wreck_site.hpp"

namespace wof {
namespace {

// A blast's voice is given back this long after its end (0.25 s): it's a tick late starting.
constexpr std::uint32_t kAfterTicks = 15;
// A real fall: ft/s^2, and the game's u of height, ft.
constexpr float kRealGravity = 32.174f;
constexpr float kFeetPerU = 50.0f;
constexpr float kMphPerFtS = 0.681818f;

float ticks_s(std::uint32_t ticks) noexcept {
    return static_cast<float>(ticks) / static_cast<float>(kTicksPerSecond);
}

float away_from(const Ear& ear, float x, float y, float z, const SoundParams& p) noexcept {
    return heard_distance(x - ear.at.x, y - ear.at.y, z - ear.at.z, p);
}

} // namespace

Muffle blast_air(float distance_u, const SoundParams& p) noexcept {
    Muffle m;
    m.hz = std::clamp(p.blast_far_hz * std::max(1.0f, p.falloff_u) / std::max(1.0f, distance_u),
                      100.0f, kOpenHz);
    return m;
}

namespace {

// A sound made at (x, y, z), at `share` of its own loudness.
VoiceParams heard_from(float x, float y, float z, float share, float pitch, const Ear& ear,
                       const Listener& listener, const SoundParams& p) noexcept {
    const float away = away_from(ear, x, y, z, p);
    const Muffle through = stack_muffles(blast_air(away, p), ear.outside);
    VoiceParams v;
    v.gain = std::clamp(share * distance_gain(away, p) * through.gain, 0.0f, 2.0f);
    v.muffle_hz = through.hz;
    v.pan = sound_pan(listener.xf.at(x, y, z).x, listener.view_w, p);
    v.pitch = pitch;
    return v;
}

} // namespace

VoiceParams blast_heard(float x, float y, const BlastPlay& play, const Ear& ear,
                        const Listener& listener, const SoundParams& p) noexcept {
    return heard_from(x, y, 0.0f, p.blasts * play.gain, play.pitch, ear, listener, p);
}

VoiceParams crash_heard(float x, float y, float z, float share, const Ear& ear,
                        const Listener& listener, const SoundParams& p) noexcept {
    return heard_from(x, y, z, share, 1.0f, ear, listener, p);
}

VoiceParams burst_heard(float x, float y, float z, const BlastPlay& play, const Ear& ear,
                        const Listener& listener, const SoundParams& p) noexcept {
    return heard_from(x, y, z, p.flak_bursts * play.gain, play.pitch, ear, listener, p);
}

float flak_near(float distance_u, const SoundParams& p) noexcept {
    const float half = std::max(1.0f, p.flak_near_u) * 0.5f;
    return std::clamp((2.0f * half - distance_u) / half, 0.0f, 1.0f);
}

VoiceParams flak_fire_heard(float x, float y, const BlastPlay& play, const Ear& ear,
                            const Listener& listener, const SoundParams& p) noexcept {
    const float near = flak_near(away_from(ear, x, y, 0.0f, p), p);
    return heard_from(x, y, 0.0f, p.flak_fire * near * play.gain, play.pitch, ear, listener, p);
}

bool blast_arrived(float x, float y, std::uint32_t age_ticks, const Ear& ear, const SoundParams& p,
                   float z) noexcept {
    return ticks_s(age_ticks) * std::max(1.0f, p.sound_speed_u_s) >= away_from(ear, x, y, z, p);
}

BombAir bomb_air(const Bomb& b, float gravity, float u_per_mph) noexcept {
    // Falling h u of height, the game's bomb has v^2 = 2 g h, a real one 2 x 32.2 ft/s^2 x 50 h ft.
    const float u_per_ft_s = kMphPerFtS * u_per_mph;
    const float real = u_per_ft_s * std::sqrt(kRealGravity * kFeetPerU / std::max(1.0f, gravity));
    const float down = -b.vz * real;
    const float across = std::hypot(b.vx, b.vy);
    const float speed = std::hypot(across, down);
    const float k = speed > kBombTopSpeed ? kBombTopSpeed / speed : 1.0f;
    return {speed * k, down * k};
}

float rush_gain(float speed) noexcept {
    const float s = std::max(0.0f, speed) / kRushSpeed;
    return std::min(2.0f, s * s * std::sqrt(s));
}

float rush_pitch(float speed, float weight_lb) noexcept {
    // (a real wake's pitch goes as the speed over the bomb's width, its weight's cube root; each
    // eased, so the lightest and slowest stay a rush and don't hiss or rumble)
    const float s = std::clamp(speed / kRushSpeed, 0.1f, 2.0f);
    const float w = std::clamp(weight_lb / 500.0f, 0.02f, 20.0f);
    return std::clamp(std::pow(s, 0.7f) * std::pow(w, -0.2f), 0.2f, 4.0f);
}

VoiceParams rush_heard(const Bomb& b, float weight_lb, float gravity, float u_per_mph,
                       const Ear& ear, const Listener& listener, const SoundParams& p) noexcept {
    const float away = away_from(ear, b.x, b.y, b.z, p);
    const Muffle through = stack_muffles(blast_air(away, p), ear.outside);
    const BombAir air = bomb_air(b, gravity, u_per_mph);
    // (its fall in u of height as sound_space counts them, so its Doppler is its airspeed's)
    const SoundPoint at{b.x,  b.y,  b.z,
                        b.vx, b.vy, p.height_factor > 0.0f ? -air.down / p.height_factor : 0.0f};
    VoiceParams v;
    v.gain = std::clamp(p.whistles * rush_gain(air.speed) * distance_gain(away, p) * through.gain,
                        0.0f, 2.0f);
    v.muffle_hz = through.hz;
    v.pan = sound_pan(listener.xf.at(b.x, b.y, b.z).x, listener.view_w, p);
    v.pitch = rush_pitch(air.speed, weight_lb) * doppler_ratio(ear.at, at, p);
    return v;
}

// ---- The ticks ----

void BlastListen::forget_all() noexcept {
    late_.clear();
    started_ = false;
    collecting_ = false;
    path_.fill({});
}

void BlastListen::see(const GunClocks& clocks) noexcept {
    // A clock that starts again (a new battle) or changes (a game joined or left): afresh.
    if (started_ && (clocks_.joined != clocks.joined || clocks.own < clocks_.own ||
                     clocks.shown < clocks_.shown)) {
        forget_all();
        afresh_ = true;
    }
    started_ = true;
    clocks_ = clocks;
}

void BlastListen::collect(const World& world, std::span<const Body> before, const GunClocks& clocks,
                          const Tick& tick) {
    see(clocks);
    ++now_;
    shallow_deg_ = tick.shallow_deg;
    const auto add = [this](const Late& b) {
        if (late_.size() >= kMaxLateBlasts) {
            late_.erase(late_.begin());
        }
        late_.push_back(b);
        late_.back().at = now_;
    };
    // Your own plane in a joined game, where it is this tick.
    const bool has_you = tick.you >= 0 && static_cast<std::size_t>(tick.you) < world.bodies.size();
    if (clocks.joined && has_you) {
        const Body& you = world.bodies[static_cast<std::size_t>(tick.you)];
        path_[now_ % kOwnPathTicks] = {you.outcome == Outcome::Flying, now_, {you.x, you.y, you.z}};
    }
    const auto path = [this] {
        std::vector<PathSpot> spots;
        for (const Flown& f : path_) {
            if (f.on && now_ - f.at < kOwnPathTicks) {
                spots.push_back(f.spot);
            }
        }
        return spots;
    };
    // (Every one, even when a joined game catches up on many ticks at once: the craters, the
    // flashes and the wrecks come at once then too.)
    for (const Event& e : world.events) {
        Late b;
        b.x = e.x;
        b.y = e.y;
        if (e.kind == EventKind::Blast) {
            b.tnt_g = bomb_charge_g(bomb_weight_lb(e.damage, tick.radius_100lb_u));
            add(b);
        } else if (e.kind == EventKind::Collision) {
            const std::vector<PathSpot> flown = path();
            const Colliders who = colliders_of(e, world.bodies, tick.reach, {tick.you, flown});
            if (who.one < 0 && who.other < 0) {
                continue;
            }
            b.z = e.z;
            b.kind = What::Crash;
            b.what = collision_crash(who, world.bodies);
            b.what.yours = tick.you >= 0 && (who.one == tick.you || who.other == tick.you);
            add(b);
        } else if (e.kind == EventKind::FlakBurst) {
            b.z = e.z;
            b.kind = What::Burst;
            b.shell = flak_shell_of(flak_nation(world.flak, e.who));
            add(b);
        }
    }
    // The heavy guns that have fired since the last tick collected.
    const std::uint32_t passed = collecting_ ? clocks.shown - collected_ : 1;
    collected_ = clocks.shown;
    collecting_ = true;
    for (const FlakGun& g : world.flak.guns) {
        if (g.kind == FlakKind::Heavy && flak_fired(g, passed)) {
            Late b;
            b.x = g.x;
            b.y = g.y;
            b.kind = What::Fire;
            b.shell = flak_shell_of(g.nation);
            add(b);
        }
    }
    // The planes that reached the ground, as their crash sites appear (main.cpp, emit_trails).
    for (std::size_t i = 0; i < std::min(before.size(), world.bodies.size()); ++i) {
        const Body& after = world.bodies[i];
        if (!hit_the_ground(before[i], after)) {
            continue;
        }
        Late b;
        b.x = after.x;
        b.y = after.y;
        b.kind = What::Crash;
        b.what = ground_crash(before[i], after, tick.steep_deg, tick.shallow_deg);
        b.what.yours = static_cast<int>(i) == tick.you;
        add(b);
    }
}

// ---- The frame ----

int BlastListen::blasts_playing() const noexcept {
    return static_cast<int>(
        std::count_if(blasts_.begin(), blasts_.end(), [](const BlastVoice& v) { return v.on; }));
}

int BlastListen::rushes_playing() const noexcept {
    return static_cast<int>(std::count_if(rushes_.begin(), rushes_.end(),
                                          [](const RushVoice& v) { return v.on && !v.cut; }));
}

void BlastListen::stop_blast(int i, std::vector<BlastAction>& out) {
    BlastVoice& v = blasts_[static_cast<std::size_t>(i)];
    if (v.on) {
        BlastAction a;
        a.kind = BlastAction::Kind::Stop;
        a.slot = i;
        out.push_back(a);
    }
    v = BlastVoice{};
}

void BlastListen::stop_rush(int i, std::vector<BlastAction>& out) {
    RushVoice& v = rushes_[static_cast<std::size_t>(i)];
    if (v.on && !v.cut) {
        BlastAction a;
        a.kind = BlastAction::Kind::Stop;
        a.slot = kMaxBlastVoices + i;
        out.push_back(a);
    }
    v = RushVoice{};
}

void BlastListen::stop_all(std::vector<BlastAction>& out) {
    for (int i = 0; i < kMaxBlastVoices; ++i) {
        stop_blast(i, out);
    }
    for (int i = 0; i < kMaxRushVoices; ++i) {
        stop_rush(i, out);
    }
    if (own_.on) {
        BlastAction a;
        a.kind = BlastAction::Kind::Stop;
        a.slot = kOwnCrashSlot;
        out.push_back(a);
    }
    own_ = BlastVoice{};
    forget_all();
    afresh_ = false;
}

void BlastListen::dropped(int slot) noexcept {
    if (slot >= 0 && slot < kMaxBlastVoices) {
        blasts_[static_cast<std::size_t>(slot)] = BlastVoice{}; // gone for good
    } else if (slot >= kMaxBlastVoices && slot < kOwnCrashSlot) {
        RushVoice& v = rushes_[static_cast<std::size_t>(slot - kMaxBlastVoices)];
        v.cut = v.on;
    } else if (slot == kOwnCrashSlot) {
        own_ = BlastVoice{};
    }
}

float BlastListen::left_of(const BlastVoice& v) const noexcept {
    return still_loud(now_ - v.from, v.full, v.length);
}

int BlastListen::take_voice(float loud, int cap, int most, bool anyway,
                            std::vector<BlastAction>& out) {
    // By how loud each is: its gain, and its table's own loudness, which the gain doesn't say.
    int free = -1;
    int least_at = -1;
    int playing = 0;
    float least = anyway ? 1e30f : loud;
    for (int i = 0; i < cap; ++i) {
        const BlastVoice& v = blasts_[static_cast<std::size_t>(i)];
        if (!v.on) {
            free = free < 0 ? i : free;
            continue;
        }
        ++playing;
        const float left = v.sent.gain * v.level * left_of(v);
        if (left < least) {
            least = left;
            least_at = i;
        }
    }
    if (playing < most) {
        return free;
    }
    if (least_at >= 0) {
        stop_blast(least_at, out);
    }
    return least_at;
}

VoiceParams BlastListen::heard_now(const BlastVoice& v, const Ear& ear, const Listener& listener,
                                   const SoundParams& p) noexcept {
    if (v.kind == What::Bomb) {
        return blast_heard(v.x, v.y, v.play, ear, listener, p);
    }
    if (v.kind == What::Burst) {
        return burst_heard(v.x, v.y, v.z, v.play, ear, listener, p);
    }
    if (v.kind == What::Fire) {
        return flak_fire_heard(v.x, v.y, v.play, ear, listener, p);
    }
    if (v.yours) {
        VoiceParams at; // in the middle, clear, wherever the view goes
        at.gain = std::clamp(v.collision ? p.own_collision : p.own_crash, 0.0f, 2.0f);
        return at;
    }
    return crash_heard(v.x, v.y, v.z, v.collision ? p.collisions : p.crashes, ear, listener, p);
}

bool BlastListen::start_crash(const Late& b, const VoiceParams& heard, int cap,
                              const SoundParams& p, float shallow_deg,
                              std::vector<BlastAction>& out) {
    // No two running are the same: the variants go round, and each has its own small differences.
    const auto seed = static_cast<std::uint32_t>(
        hash2(0x6372617368ull, crashes_ % 65536, static_cast<int>(b.what.look), 11));
    CrashSlide slide;
    slide.long_ms = static_cast<std::int32_t>(std::lround(p.slide_long_s * 1000.0f));
    slide.short_ms = static_cast<std::int32_t>(std::lround(p.slide_short_s * 1000.0f));
    slide.from_mdeg =
        static_cast<std::int32_t>(std::lround(std::max(0.001f, shallow_deg) * 1000.0f));
    const CrashPlan plan = crash_plan(b.what, crashes_, seed, slide);
    const float level = static_cast<float>(plan.level) / static_cast<float>(kUnity);
    const bool collision = b.what.look == CrashLook::Collision;
    const bool own = b.what.yours && !collision;
    int slot = kOwnCrashSlot;
    if (own) {
        // Its own place, one of the `cap`: the quietest of the rest gives way if they're all busy.
        if (blasts_playing() >= cap && cap > 0) {
            (void)take_voice(0.0f, cap, cap, true, out);
        }
        if (own_.on) { // (one you had before, in a game that goes on)
            BlastAction a;
            a.kind = BlastAction::Kind::Stop;
            a.slot = kOwnCrashSlot;
            out.push_back(a);
        }
    } else {
        slot = take_voice(heard.gain * level, cap, cap - (own_.on ? 1 : 0), false, out);
        if (slot < 0) {
            return false;
        }
    }
    crashes_ = (crashes_ + 1) % 65536;
    BlastVoice& v = own ? own_ : blasts_[static_cast<std::size_t>(slot)];
    v = BlastVoice{};
    v.on = true;
    v.x = b.x;
    v.y = b.y;
    v.z = b.z;
    v.kind = What::Crash;
    v.yours = b.what.yours;
    v.collision = collision;
    v.level = level;
    v.from = now_;
    v.full = static_cast<std::uint32_t>(plan.full / (kSampleRate / kTicksPerSecond));
    v.length =
        static_cast<std::uint32_t>(plan.frames / (kSampleRate / kTicksPerSecond)) + kAfterTicks;
    v.sent = heard;
    BlastAction a;
    a.kind = BlastAction::Kind::Crash;
    a.slot = slot;
    a.plan = plan;
    a.params = heard;
    a.level = level;
    a.full = plan.full;
    a.length = plan.frames;
    out.push_back(a);
    return true;
}

bool BlastListen::start_blast(const Late& b, const BlastPlay& play, float level,
                              const VoiceParams& heard, int cap, std::vector<BlastAction>& out) {
    const int at = take_voice(heard.gain * level, cap, cap - (own_.on ? 1 : 0), false, out);
    if (at < 0) {
        return false;
    }
    const auto r = static_cast<std::uint32_t>(
        hash2(0x626c617374ull, static_cast<int>(heard_ % 65536), play.size, 7));
    ++heard_;
    last_variant_ =
        last_variant_ < 0
            ? static_cast<int>(r % kBlastVariants)
            : (last_variant_ + 1 + static_cast<int>(r % (kBlastVariants - 1))) % kBlastVariants;
    BlastVoice& v = blasts_[static_cast<std::size_t>(at)];
    v = BlastVoice{};
    v.on = true;
    v.x = b.x;
    v.y = b.y;
    v.play = play;
    v.level = level;
    v.from = now_;
    v.length = static_cast<std::uint32_t>(
                   std::ceil(blast_seconds(play) * static_cast<float>(kTicksPerSecond))) +
               kAfterTicks;
    v.sent = heard;
    BlastAction a;
    a.kind = BlastAction::Kind::Blast;
    a.slot = at;
    a.size = play.size;
    a.variant = last_variant_;
    a.params = heard;
    a.level = level;
    a.length = static_cast<std::int32_t>(blast_seconds(play) * static_cast<float>(kSampleRate));
    out.push_back(a);
    return true;
}

BlastPlay BlastListen::flak_play(const Late& b) const noexcept {
    const bool burst = b.kind == What::Burst;
    const auto r = static_cast<std::uint32_t>(
        hash2(burst ? 0x6275727374ull : 0x66697265ull,
              static_cast<int>((burst ? bursts_ : fires_) % 65536), b.shell, 13));
    const auto share = [](std::uint32_t bits) {
        return static_cast<float>(bits & 0xffu) / 127.5f - 1.0f;
    };
    BlastPlay play;
    play.size = b.shell;
    play.pitch = kBlastStep * (1.0f + 0.05f * share(r));
    play.gain = std::exp2(0.166f * share(r >> 8u)); // 1 dB either way
    return play;
}

bool BlastListen::start_flak(const Late& b, const BlastPlay& play, float level,
                             const VoiceParams& heard, int cap, std::vector<BlastAction>& out) {
    const int at = take_voice(heard.gain * level, cap, cap - (own_.on ? 1 : 0), false, out);
    if (at < 0) {
        return false;
    }
    const bool burst = b.kind == What::Burst;
    std::uint32_t& count = burst ? bursts_ : fires_;
    const int variants = burst ? kBurstVariants : kFlakFireVariants;
    const int table = burst ? flak_burst_length(b.shell) : flak_fire_length(b.shell);
    const float frames = static_cast<float>(table) / std::max(0.01f, play.pitch);
    BlastVoice& v = blasts_[static_cast<std::size_t>(at)];
    v = BlastVoice{};
    v.on = true;
    v.x = b.x;
    v.y = b.y;
    v.z = b.z;
    v.play = play;
    v.kind = b.kind;
    v.level = level;
    v.from = now_;
    v.length = static_cast<std::uint32_t>(std::ceil(frames * static_cast<float>(kTicksPerSecond) /
                                                    static_cast<float>(kSampleRate))) +
               kAfterTicks;
    v.sent = heard;
    BlastAction a;
    a.kind = burst ? BlastAction::Kind::Burst : BlastAction::Kind::Fire;
    a.slot = at;
    a.size = b.shell;
    a.variant = static_cast<int>(count % static_cast<std::uint32_t>(variants));
    a.params = heard;
    a.level = level;
    a.length = static_cast<std::int32_t>(frames);
    out.push_back(a);
    // (never the same twice running: the variants go round by one, now and then two)
    count += 1 + (count % 7 == 6 ? 1 : 0);
    return true;
}

void BlastListen::plan(std::span<const Body> drawn, std::span<const Bomb> bombs,
                       const GunClocks& clocks, const Listener& listener, const SoundParams& p,
                       const Fall& fall, bool allowed, int room, bool engines_waiting,
                       std::vector<BlastAction>& out) {
    see(clocks);
    if (afresh_) {
        // (stop_all forgets the new battle's first blasts too: kept)
        std::vector<Late> kept;
        kept.swap(late_);
        const bool started = started_;
        stop_all(out);
        late_.swap(kept);
        started_ = started;
    }
    const Ear ear = ear_of(drawn, listener, p);
    const int cap = std::clamp(p.blast_voices, 0, kMaxBlastVoices);

    // Those playing: given back once they've died away, and set where they're heard from now.
    for (int i = 0; i < kMaxBlastVoices; ++i) {
        BlastVoice& v = blasts_[static_cast<std::size_t>(i)];
        if (!v.on) {
            continue;
        }
        if (now_ - v.from >= v.length || i >= cap || !allowed || ear.from == HearFrom::Nowhere) {
            stop_blast(i, out);
            continue;
        }
        const VoiceParams heard = heard_now(v, ear, listener, p);
        if (worth_sending(v.sent, heard)) {
            BlastAction a;
            a.kind = BlastAction::Kind::Set;
            a.slot = i;
            a.params = heard;
            out.push_back(a);
            v.sent = heard;
        }
    }

    if (own_.on && (now_ - own_.from >= own_.length || !allowed)) {
        BlastAction a;
        a.kind = BlastAction::Kind::Stop;
        a.slot = kOwnCrashSlot;
        out.push_back(a);
        own_ = BlastVoice{};
    }

    // Those whose sound has come.
    int left = room; // less those started here
    const std::int32_t spread = gun_params_of(p).level_spread;
    std::erase_if(late_, [&](Late& b) {
        if (!b.ruled) {
            b.ruled = true;
            b.delayed =
                listener.mode == HearMode::Simulation && !b.what.yours && b.kind != What::Fire;
        }
        if (ear.from == HearFrom::Nowhere && !b.what.yours) {
            return true;
        }
        const std::uint32_t age = now_ - b.at;
        if (b.delayed && !blast_arrived(b.x, b.y, age, ear, p, b.z)) {
            // (past sound.range_u there's nothing left of it to hear)
            return ticks_s(age) * std::max(1.0f, p.sound_speed_u_s) >= std::max(1.0f, p.range_u);
        }
        if (b.kind == What::Crash) {
            BlastVoice as;
            as.x = b.x;
            as.y = b.y;
            as.z = b.z;
            as.kind = What::Crash;
            as.yours = b.what.yours;
            as.collision = b.what.look == CrashLook::Collision;
            const VoiceParams heard = heard_now(as, ear, listener, p);
            if (allowed && heard.gain >= kStartGain &&
                start_crash(b, heard, cap, p, shallow_deg_, out)) {
                --left;
            }
            return true;
        }
        if (b.kind != What::Bomb) {
            const bool burst = b.kind == What::Burst;
            BlastVoice as;
            as.x = b.x;
            as.y = b.y;
            as.z = b.z;
            as.kind = b.kind;
            as.play = flak_play(b);
            const VoiceParams heard = heard_now(as, ear, listener, p);
            const float level =
                burst ? flak_burst_level(b.shell, spread) : flak_fire_level(b.shell, spread);
            if (allowed && heard.gain >= kStartGain &&
                start_flak(b, as.play, level, heard, cap, out)) {
                --left;
            }
            return true;
        }
        const BlastPlay play = blast_play(b.tnt_g, spread);
        const VoiceParams heard = blast_heard(b.x, b.y, play, ear, listener, p);
        if (allowed && heard.gain >= kStartGain &&
            start_blast(b, play, blast_level(play.size, spread), heard, cap, out)) {
            --left;
        }
        return true;
    });

    plan_rushes(bombs, ear, listener, p, fall, allowed && ear.from != HearFrom::Nowhere, left,
                engines_waiting, out);
}

void BlastListen::plan_rushes(std::span<const Bomb> bombs, const Ear& ear, const Listener& listener,
                              const SoundParams& p, const Fall& fall, bool allowed, int room,
                              bool engines_waiting, std::vector<BlastAction>& out) {
    // Which bomb each voice is on: its owner's, dropped that tick, of that size. A player's own two
    // in a joined game can share all three, when the host's news stands still: the nearer to where
    // it was.
    std::array<int, kMaxRushVoices> bomb_of{};
    bomb_of.fill(-1);
    for (int i = 0; i < kMaxRushVoices; ++i) {
        const RushVoice& v = rushes_[static_cast<std::size_t>(i)];
        if (!v.on) {
            continue;
        }
        float nearest = 1e30f;
        for (std::size_t b = 0; b < bombs.size(); ++b) {
            const Bomb& m = bombs[b];
            const float off = std::hypot(m.x - v.x, m.y - v.y, (m.z - v.z) * 20.0f);
            if (m.owner == v.owner && m.born == v.born && m.radius_u == v.radius && off < nearest &&
                std::find(bomb_of.begin(), bomb_of.end(), static_cast<int>(b)) == bomb_of.end()) {
                nearest = off;
                bomb_of[static_cast<std::size_t>(i)] = static_cast<int>(b);
            }
        }
        if (bomb_of[static_cast<std::size_t>(i)] < 0) {
            stop_rush(i, out); // it has burst
        }
    }

    // The nearest, by how they're heard: one already heard keeps its place against one as near.
    ranked_.clear();
    if (allowed) {
        for (std::size_t b = 0; b < bombs.size(); ++b) {
            const Bomb& m = bombs[b];
            const float gain = distance_gain(away_from(ear, m.x, m.y, m.z, p), p);
            const bool on =
                std::find(bomb_of.begin(), bomb_of.end(), static_cast<int>(b)) != bomb_of.end();
            if (gain > 0.0f && (on || gain >= kStartGain)) {
                ranked_.push_back({static_cast<int>(b), on ? gain * kKeepHeard : gain});
            }
        }
    }
    take_loudest(ranked_, std::clamp(p.whistle_voices, 0, kMaxRushVoices), chosen_);
    for (int i = 0; i < kMaxRushVoices; ++i) {
        if (rushes_[static_cast<std::size_t>(i)].on &&
            std::find(chosen_.begin(), chosen_.end(), bomb_of[static_cast<std::size_t>(i)]) ==
                chosen_.end()) {
            stop_rush(i, out);
            bomb_of[static_cast<std::size_t>(i)] = -1;
        }
    }

    int left = room; // less those started here
    for (const int b : chosen_) {
        const Bomb& m = bombs[static_cast<std::size_t>(b)];
        const auto has = std::find(bomb_of.begin(), bomb_of.end(), b);
        int i = has != bomb_of.end() ? static_cast<int>(has - bomb_of.begin()) : -1;
        bool starts = i < 0;
        if (starts) {
            const auto free = std::find_if(rushes_.begin(), rushes_.end(),
                                           [](const RushVoice& v) { return !v.on; });
            if (free == rushes_.end()) {
                continue;
            }
            i = static_cast<int>(free - rushes_.begin());
            bomb_of[static_cast<std::size_t>(i)] = b;
            *free = RushVoice{};
            free->on = true;
            free->owner = m.owner;
            free->born = m.born;
            free->radius = m.radius_u;
        }
        RushVoice& v = rushes_[static_cast<std::size_t>(i)];
        v.x = m.x;
        v.y = m.y;
        v.z = m.z;
        if (v.cut) {
            // Dropped by the mixer: back once there's room and no engine waits for it, the nearest
            // first (they come nearest first), one a tick.
            const bool again = v.back && now_ - v.back_at < kBackAgainTicks;
            if (left <= 0 || engines_waiting || again || (came_back_ && back_at_ == now_)) {
                continue;
            }
            came_back_ = true;
            back_at_ = now_;
            v.cut = false;
            v.back = true;
            v.back_at = now_;
            starts = true;
        }
        if (starts) {
            v.from = now_;
            --left;
        }
        // In over half a second, from nothing: a bomb just let go, or one come back in mid-noise.
        VoiceParams heard = rush_heard(m, bomb_weight_lb(m.radius_u, fall.radius_100lb_u),
                                       fall.gravity, fall.u_per_mph, ear, listener, p);
        const float w = std::clamp(ticks_s(now_ - v.from) / kRushInS, 0.0f, 1.0f);
        heard.gain *= w * w * (3.0f - 2.0f * w);
        if (!starts) {
            if (worth_sending(v.sent, heard)) {
                BlastAction a;
                a.kind = BlastAction::Kind::Set;
                a.slot = kMaxBlastVoices + i;
                a.params = heard;
                out.push_back(a);
                v.sent = heard;
            }
            continue;
        }
        BlastAction a;
        a.kind = BlastAction::Kind::Rush;
        a.slot = kMaxBlastVoices + i;
        a.from = static_cast<int>(
            hash2(0x72757368ull, m.owner, static_cast<int>(m.born), static_cast<std::uint64_t>(i)) %
            static_cast<std::uint64_t>(kRushFrom));
        a.params = heard;
        out.push_back(a);
        v.sent = heard;
    }
}

} // namespace wof
