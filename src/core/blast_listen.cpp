#include "core/blast_listen.hpp"

#include <algorithm>
#include <cmath>

#include "core/bomb_model.hpp"
#include "core/hash.hpp"
#include "core/world.hpp"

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

VoiceParams blast_heard(float x, float y, const BlastPlay& play, const Ear& ear,
                        const Listener& listener, const SoundParams& p) noexcept {
    const float away = away_from(ear, x, y, 0.0f, p);
    const Muffle through = stack_muffles(blast_air(away, p), ear.outside);
    VoiceParams v;
    v.gain = std::clamp(p.blasts * play.gain * distance_gain(away, p) * through.gain, 0.0f, 2.0f);
    v.muffle_hz = through.hz;
    v.pan = sound_pan(listener.xf.at(x, y, 0.0f).x, listener.view_w, p);
    v.pitch = play.pitch;
    return v;
}

bool blast_arrived(float x, float y, std::uint32_t age_ticks, const Ear& ear,
                   const SoundParams& p) noexcept {
    return ticks_s(age_ticks) * std::max(1.0f, p.sound_speed_u_s) >= away_from(ear, x, y, 0.0f, p);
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
}

void BlastListen::collect(const World& world, const GunClocks& clocks, float radius_100lb_u) {
    // A clock that starts again (a new battle) or changes (a game joined or left): afresh.
    if (started_ && (clocks_.joined != clocks.joined || clocks.own < clocks_.own ||
                     clocks.shown < clocks_.shown)) {
        forget_all();
        afresh_ = true;
    }
    started_ = true;
    clocks_ = clocks;
    ++now_;
    // (Every one, even when a joined game catches up on many ticks at once: the craters and the
    // flashes come at once then too.)
    for (const Event& e : world.events) {
        if (e.kind != EventKind::Blast) {
            continue;
        }
        if (late_.size() >= kMaxLateBlasts) {
            late_.erase(late_.begin());
        }
        Late b;
        b.x = e.x;
        b.y = e.y;
        b.tnt_g = bomb_charge_g(bomb_weight_lb(e.damage, radius_100lb_u));
        b.at = now_;
        late_.push_back(b);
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
    forget_all();
    afresh_ = false;
}

void BlastListen::dropped(int slot) noexcept {
    if (slot >= 0 && slot < kMaxBlastVoices) {
        blasts_[static_cast<std::size_t>(slot)] = BlastVoice{}; // gone for good
    } else if (slot >= kMaxBlastVoices && slot < kBlastSlots) {
        RushVoice& v = rushes_[static_cast<std::size_t>(slot - kMaxBlastVoices)];
        v.cut = v.on;
    }
}

float BlastListen::left_of(const BlastVoice& v) const noexcept {
    // About 40 dB down by its end, evenly (core/blast_model.hpp).
    const float share =
        static_cast<float>(now_ - v.from) / static_cast<float>(std::max(1u, v.length));
    return std::pow(0.01f, std::clamp(share, 0.0f, 1.0f));
}

bool BlastListen::start_blast(const Late& b, const BlastPlay& play, float level,
                              const VoiceParams& heard, int cap, std::vector<BlastAction>& out) {
    // A free voice, else the one with the least left in it, if this is louder.
    int at = -1;
    // By how loud each is: its gain, and its table's own loudness, which the gain doesn't say.
    float least = heard.gain * level;
    for (int i = 0; i < cap; ++i) {
        const BlastVoice& v = blasts_[static_cast<std::size_t>(i)];
        if (!v.on) {
            at = i;
            break;
        }
        const float left = v.sent.gain * v.level * left_of(v);
        if (left < least) {
            least = left;
            at = i;
        }
    }
    if (at < 0) {
        return false;
    }
    stop_blast(at, out);
    const auto r = static_cast<std::uint32_t>(
        hash2(0x626c617374ull, static_cast<int>(heard_ % 65536), play.size, 7));
    ++heard_;
    last_variant_ =
        last_variant_ < 0
            ? static_cast<int>(r % kBlastVariants)
            : (last_variant_ + 1 + static_cast<int>(r % (kBlastVariants - 1))) % kBlastVariants;
    BlastVoice& v = blasts_[static_cast<std::size_t>(at)];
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
    out.push_back(a);
    return true;
}

void BlastListen::plan(std::span<const Body> drawn, std::span<const Bomb> bombs,
                       const Listener& listener, const SoundParams& p, const Fall& fall,
                       bool allowed, int room, bool engines_waiting,
                       std::vector<BlastAction>& out) {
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
        const VoiceParams heard = blast_heard(v.x, v.y, v.play, ear, listener, p);
        if (worth_sending(v.sent, heard)) {
            BlastAction a;
            a.kind = BlastAction::Kind::Set;
            a.slot = i;
            a.params = heard;
            out.push_back(a);
            v.sent = heard;
        }
    }

    // Those whose sound has come.
    int left = room; // less those started here
    const std::int32_t spread = gun_params_of(p).level_spread;
    std::erase_if(late_, [&](Late& b) {
        if (!b.ruled) {
            b.ruled = true;
            b.delayed = listener.mode == HearMode::Simulation;
        }
        if (ear.from == HearFrom::Nowhere) {
            return true;
        }
        const std::uint32_t age = now_ - b.at;
        if (b.delayed && !blast_arrived(b.x, b.y, age, ear, p)) {
            // (past sound.range_u there's nothing left of it to hear)
            return ticks_s(age) * std::max(1.0f, p.sound_speed_u_s) >= std::max(1.0f, p.range_u);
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
