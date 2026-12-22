#include "core/gun_voice.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>

#include "core/hash.hpp"

namespace wof {
namespace {

constexpr std::int64_t kQ24 = std::int64_t{1} << 24;
constexpr std::int64_t kQ30 = std::int64_t{1} << 30;
// A cycle at 1 rpm, in samples: 60 s.
constexpr std::int64_t kSamplesPerMinute = std::int64_t{60} * kSampleRate;
// A gain this far under unity (0.1 dB) counts as limiting.
constexpr std::int64_t kLimitedQ24 = kQ24 * 9886 / 10000;

// xorshift32: the next state, its top 16 bits the number (0..65535).
std::int32_t xorshift(std::uint32_t& s) noexcept {
    s ^= s << 13u;
    s ^= s >> 17u;
    s ^= s << 5u;
    return static_cast<std::int32_t>(s >> 16u);
}
std::uint32_t seed_of(std::uint64_t x) noexcept {
    const auto s = static_cast<std::uint32_t>(splitmix64(x));
    return s == 0 ? 1u : s;
}

} // namespace

// ---- The limiter ----

void GunLimiter::set(const GunSoundParams& p) noexcept {
    *this = GunLimiter{};
    drive_ = gain_of_cdb(std::clamp(p.drive_cdb, -2400, 2400));
    ceiling_ = std::max<std::int64_t>(
        1, (std::int64_t{32767} * gain_of_cdb(std::clamp(p.ceiling_cdb, -2400, 0))) >> 16);
    look_ = std::clamp(
        static_cast<int>(std::int64_t{std::max(0, p.attack_us)} * kSampleRate / 1'000'000), 1,
        kMaxGunLook);
    const std::int64_t release =
        std::int64_t{std::clamp(p.release_ms, 1, 2000)} * kSampleRate / 1000;
    release_ = kQ30 / release; // 1 - e^(-1 / release), to within 1% from 1 ms up
    smooth_.fill(static_cast<std::int32_t>(kQ24));
    smooth_sum_ = kQ24 * look_;
}

std::int16_t GunLimiter::next(std::int32_t x) noexcept {
    const std::int64_t driven = (std::int64_t{x} * drive_) >> 16;
    const std::int64_t ax = driven < 0 ? -driven : driven;
    const auto need = static_cast<std::int32_t>(ax > ceiling_ ? (ceiling_ << 24) / ax : kQ24);
    // The running minimum over the last look + 1 needs: let the oldest go once it's out of the
    // window (first, so there's always room for this one: the arrays hold a whole window), drop
    // the older ones no lower than this, and add this.
    constexpr int kCap = kMaxGunLook + 1;
    while (min_count_ > 0 && min_at_[static_cast<std::size_t>(min_head_)] < n_ - look_) {
        min_head_ = (min_head_ + 1) % kCap;
        --min_count_;
    }
    while (min_count_ > 0) {
        const int back = (min_head_ + min_count_ - 1) % kCap;
        if (min_gain_[static_cast<std::size_t>(back)] < need) {
            break;
        }
        --min_count_;
    }
    const int at = (min_head_ + min_count_) % kCap;
    min_at_[static_cast<std::size_t>(at)] = n_;
    min_gain_[static_cast<std::size_t>(at)] = need;
    ++min_count_;
    const std::int64_t least = min_gain_[static_cast<std::size_t>(min_head_)];
    // Back up towards unity over the release, never over the least needed.
    std::int64_t r = released_;
    r += ((kQ24 - r) * release_) >> 30;
    released_ = static_cast<std::int32_t>(std::min(r, least));
    // Averaged over the look-ahead: each of the last `look` is no more than what the sample going
    // out now needs (it's in each one's window), so neither is their average.
    const auto slot = static_cast<std::size_t>(smooth_in_);
    smooth_in_ = smooth_in_ + 1 == look_ ? 0 : smooth_in_ + 1;
    smooth_sum_ += released_ - smooth_[slot];
    smooth_[slot] = released_;
    // (Below unity it's below 2^24 x 256, so 32 bits hold it: a 64-bit division a sample was most
    // of what a voice cost.)
    held_ = smooth_sum_ >= kQ24 * look_
                ? static_cast<std::int32_t>(kQ24)
                : static_cast<std::int32_t>(static_cast<std::uint32_t>(smooth_sum_) /
                                            static_cast<std::uint32_t>(look_));
    lowest_ = std::min(lowest_, held_);
    if (held_ < kLimitedQ24) {
        ++limited_;
    }
    // The sound `look` samples back.
    const int out = in_ >= look_ ? in_ - look_ : in_ + kCap - look_;
    delay_[static_cast<std::size_t>(in_)] =
        static_cast<std::int32_t>(std::clamp<std::int64_t>(driven, -(1 << 30), 1 << 30));
    const std::int64_t y = (std::int64_t{delay_[static_cast<std::size_t>(out)]} * held_) >> 24;
    in_ = in_ + 1 == kCap ? 0 : in_ + 1;
    ++n_;
    return saturate16(y);
}

// ---- The voice ----

std::uint32_t gun_seed(std::string_view who, int slot) noexcept {
    Fnv1a h;
    for (const char c : who) {
        h.add_byte(static_cast<std::uint8_t>(c));
    }
    h.add_int(slot);
    return static_cast<std::uint32_t>(splitmix64(h.value()));
}

std::uint32_t gun_seed(int body, int slot) noexcept {
    Fnv1a h;
    h.add_int(body);
    h.add_int(slot);
    return static_cast<std::uint32_t>(splitmix64(h.value() ^ 0x67756e73ull)); // "guns"
}

std::int64_t rounds_by_tick(std::int32_t rpm, std::int64_t tick) noexcept {
    if (tick < 0 || rpm <= 0) {
        return 0;
    }
    // Each tick takes 1/60 s off the wait and fires while it's run out, each round adding 60 /
    // rpm s: by the end of tick k, every round due within its k + 1 sixtieths.
    constexpr std::int64_t kTickRpm = 60 * 60;
    return ((tick + 1) * rpm + kTickRpm - 1) / kTickRpm;
}

std::int32_t GunVoice::next_random(int slot) noexcept {
    return xorshift(rng_[static_cast<std::size_t>(slot)]);
}

void GunVoice::start(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
                     const std::array<std::uint32_t, kMaxGunSlots>& seeds,
                     const GunSoundParams& p) noexcept {
    slots_ = slots;
    slot_count_ = std::clamp(slot_count, 0, kMaxGunSlots);
    budget_.fill(0);
    now_ = 0;
    rounds_ = 0;
    shots_ = 0;
    dropped_ = 0;
    quiet_ = kGunTailSamples;
    ceased_ = false;
    pace_ = kUnity;
    merged_ = false;
    head_count_ = 0;
    barrel_count_ = 0;
    delay_most_ = std::int64_t{std::clamp(p.start_ms, 0, 500)} * kSampleRate / 1000;
    const std::int64_t detune = std::clamp(p.detune, 0, kUnity / 4);
    for (int s = 0; s < slot_count_; ++s) {
        GunSlotPlay& sp = slots_[static_cast<std::size_t>(s)];
        rng_[static_cast<std::size_t>(s)] = seed_of(seeds[static_cast<std::size_t>(s)]);
        if (sp.tables == nullptr || sp.tables->samples.empty() || sp.rpm <= 0) {
            sp.tables = nullptr; // an empty slot: its rounds are let go
            continue;
        }
        const int guns = std::clamp(sp.guns, 1, kMaxGunsPerSlot);
        sp.guns = guns;
        const std::int64_t period_q16 = (kSamplesPerMinute << 16) / std::clamp(sp.rpm, 20, 7000);
        // Gun 0 at the game's rate. The others spread evenly from -detune to +detune, summing to
        // nothing, in an order the seed shuffles; a lone other is detune off, faster or slower by
        // the seed (design/sound_guns.md, Barrels out of step: two Brownings 2% apart).
        std::array<std::int64_t, kMaxGunsPerSlot> off{};
        const int others = guns - 1;
        if (others == 1) {
            off[0] = (next_random(s) & 1) != 0 ? detune : -detune;
        } else {
            for (int k = 0; k < others; ++k) {
                off[static_cast<std::size_t>(k)] = detune * (2 * k - (others - 1)) / (others - 1);
            }
            for (int k = others - 1; k > 0; --k) {
                const int j = next_random(s) % (k + 1);
                std::swap(off[static_cast<std::size_t>(k)], off[static_cast<std::size_t>(j)]);
            }
        }
        for (int g = 0; g < guns; ++g) {
            Barrel& b = barrels_[static_cast<std::size_t>(barrel_count_++)];
            b = Barrel{};
            b.slot = static_cast<std::uint8_t>(s);
            b.gun = static_cast<std::uint8_t>(g);
            b.detune = g == 0 ? 0 : static_cast<std::int32_t>(off[static_cast<std::size_t>(g - 1)]);
            b.period_q16 = period_q16 * kUnity / (kUnity + b.detune);
            b.jitter = sp.tables->jitter;
        }
    }
    body_ = p.body;
    const std::array<GunBodyMode, kGunBody.size()>& body = p.air ? kGunAir : kGunBody;
    for (std::size_t m = 0; m < body.size(); ++m) {
        modes_[m] = Resonator{};
        modes_[m].set(body[m].mhz, body[m].q);
        mode_gain_[m] = gain_of_cdb(body[m].cdb);
    }
    limiter_.set(p);
}

std::int64_t GunVoice::cycle_q16(const Barrel& b) const noexcept {
    return merged_ && b.gun == 0 ? b.period_q16 / slots_[b.slot].guns : b.period_q16;
}

void GunVoice::heard(std::int32_t pace, bool merged) noexcept {
    pace_ = std::clamp(pace, kMinGunPace, kMaxGunPace);
    if (merged == merged_) {
        return;
    }
    merged_ = merged;
    for (int s = 0; s < slot_count_; ++s) {
        Barrel* zero = nullptr;
        const Barrel* next = nullptr; // the slot's next to fire
        for (int i = 0; i < barrel_count_; ++i) {
            Barrel& b = barrels_[static_cast<std::size_t>(i)];
            if (b.slot != s) {
                continue;
            }
            zero = b.gun == 0 ? &b : zero;
            if (b.running && (next == nullptr || b.due < next->due)) {
                next = &b;
            }
        }
        if (zero == nullptr || next == nullptr) {
            continue; // not firing: the next rounds start it as it is now
        }
        zero->nominal_q16 = next->nominal_q16;
        zero->lag_q16 = next->lag_q16;
        zero->due = next->due;
        zero->fresh = next->fresh;
        zero->running = true;
        const std::int64_t cycle = cycle_q16(*zero);
        for (int i = 0; i < barrel_count_; ++i) {
            Barrel& b = barrels_[static_cast<std::size_t>(i)];
            if (b.slot != s || b.gun == 0) {
                continue;
            }
            b.running = !merged;
            b.fresh = b.running;
            if (b.running) {
                b.nominal_q16 =
                    zero->nominal_q16 + cycle * b.gun / slots_[static_cast<std::size_t>(s)].guns;
                b.lag_q16 = zero->lag_q16;
                b.due = (b.nominal_q16 + b.lag_q16) >> 16;
            }
        }
    }
}

void GunVoice::restart(int slot) noexcept {
    // The burst's first barrel (no barrel firing anywhere) at once (decided 29); the rest up to
    // start_ms late, from the slot's own stream.
    bool any = false;
    for (int i = 0; i < barrel_count_; ++i) {
        any = any || barrels_[static_cast<std::size_t>(i)].running;
    }
    for (int i = 0; i < barrel_count_; ++i) {
        Barrel& b = barrels_[static_cast<std::size_t>(i)];
        if (b.slot != slot || b.running || (merged_ && b.gun != 0)) {
            continue;
        }
        const bool first = !any && b.gun == 0;
        const std::int64_t delay = first ? 0 : (next_random(slot) * delay_most_) >> 16;
        b.running = true;
        b.fresh = true;
        b.nominal_q16 = (now_ + delay) << 16;
        b.lag_q16 = 0;
        b.due = now_ + delay;
        any = true;
    }
}

void GunVoice::fire(const std::array<int, kMaxGunSlots>& rounds) noexcept {
    if (ceased_) {
        return;
    }
    for (int s = 0; s < slot_count_; ++s) {
        const int r = rounds[static_cast<std::size_t>(s)];
        if (r <= 0 || slots_[static_cast<std::size_t>(s)].tables == nullptr) {
            continue;
        }
        std::int32_t& budget = budget_[static_cast<std::size_t>(s)];
        budget =
            static_cast<std::int32_t>(std::min<std::int64_t>(std::int64_t{budget} + r, 1 << 20));
        rounds_ += r;
        restart(s);
    }
}

void GunVoice::cease() noexcept {
    ceased_ = true;
    budget_.fill(0);
    for (int i = 0; i < barrel_count_; ++i) {
        barrels_[static_cast<std::size_t>(i)].running = false;
    }
}

int GunVoice::budget(int slot) const noexcept {
    return slot >= 0 && slot < kMaxGunSlots ? budget_[static_cast<std::size_t>(slot)] : 0;
}

bool GunVoice::idle() const noexcept {
    for (int i = 0; i < barrel_count_; ++i) {
        if (barrels_[static_cast<std::size_t>(i)].running) {
            return false;
        }
    }
    return head_count_ == 0 &&
           std::all_of(budget_.begin(), budget_.end(), [](std::int32_t b) { return b == 0; });
}

GunVoiceStats GunVoice::stats() const noexcept {
    return {rounds_, shots_, dropped_, limiter_.lowest_q24(), limiter_.limited()};
}

std::int32_t GunVoice::detune(int slot, int gun) const noexcept {
    for (int i = 0; i < barrel_count_; ++i) {
        const Barrel& b = barrels_[static_cast<std::size_t>(i)];
        if (b.slot == slot && b.gun == gun) {
            return b.detune;
        }
    }
    return 0;
}

std::int64_t GunVoice::first_shot(int slot, int gun) const noexcept {
    for (int i = 0; i < barrel_count_; ++i) {
        const Barrel& b = barrels_[static_cast<std::size_t>(i)];
        if (b.slot == slot && b.gun == gun) {
            return b.first;
        }
    }
    return -1;
}

void GunVoice::shoot(Barrel& b, std::int64_t at, std::int64_t block_start) noexcept {
    const GunSlotPlay& sp = slots_[b.slot];
    const GunTables& t = *sp.tables;
    const int variant = t.variants > 1 ? next_random(b.slot) % t.variants : 0;
    if (head_count_ == kMaxGunPlayheads) {
        // The oldest goes: its tail is the quietest.
        std::copy(heads_.begin() + 1, heads_.end(), heads_.begin());
        --head_count_;
        ++dropped_;
    }
    heads_[static_cast<std::size_t>(head_count_++)] = {
        t.table(sp.mix, variant), (block_start - at) * pace_, t.length, sp.gain};
    ++shots_;
    --budget_[b.slot];
    if (b.fresh) {
        b.first = at + (std::int64_t{t.pre} << 16) / pace_;
        b.fresh = false;
    }
    // The next: a cycle on along its clock (from this shot, if it came late), jittered either way
    // by up to `jitter` of it.
    if (at > b.due) {
        b.nominal_q16 = at << 16;
        b.lag_q16 = 0;
    }
    const std::int64_t cycle = cycle_q16(b);
    b.nominal_q16 += cycle;
    if (pace_ != kUnity) {
        b.lag_q16 = std::clamp<std::int64_t>(b.lag_q16 + cycle * kUnity / pace_ - cycle, 0,
                                             std::int64_t{kGunLagSamples} << 16);
    }
    std::int64_t jit = 0;
    if (b.jitter > 0) {
        const std::int64_t u = std::int64_t{next_random(b.slot)} * 2 - 65535; // -1..1, Q16
        jit = (((u * b.jitter) >> 16) * cycle) >> 32;
    }
    b.due = std::max(at + 1, ((b.nominal_q16 + b.lag_q16) >> 16) + jit);
}

void GunVoice::settle_block() noexcept {
    for (int s = 0; s < slot_count_; ++s) {
        const std::int32_t budget = budget_[static_cast<std::size_t>(s)];
        // A barrel due with nothing to fire waits up to kGunLateSamples, then stops.
        if (budget == 0) {
            for (int i = 0; i < barrel_count_; ++i) {
                Barrel& b = barrels_[static_cast<std::size_t>(i)];
                if (b.slot == s && b.running && b.due + kGunLateSamples <= now_) {
                    b.running = false;
                }
            }
            continue;
        }
        // Rounds beyond what the slot's barrels fire within kGunLateSamples on their clocks: the
        // earliest fires early, at once.
        const std::int64_t until = now_ + kGunLateSamples;
        std::int64_t coming = 0;
        Barrel* earliest = nullptr;
        for (int i = 0; i < barrel_count_; ++i) {
            Barrel& b = barrels_[static_cast<std::size_t>(i)];
            if (b.slot != s || !b.running) {
                continue;
            }
            if (b.due < until) {
                coming +=
                    1 + (((until - 1 - b.due) << 16) / std::max<std::int64_t>(1, cycle_q16(b)));
            }
            if (earliest == nullptr || b.due < earliest->due) {
                earliest = &b;
            }
        }
        if (earliest != nullptr && budget > coming) {
            earliest->due = now_;
            earliest->nominal_q16 = now_ << 16;
            earliest->lag_q16 = 0;
        }
    }
}

void GunVoice::add_paced(const Playhead& ph, int n) noexcept {
    // Doppler: read `pace_` samples a sample, between two of the table's a straight line (past its
    // last, silence).
    const auto pace = static_cast<std::uint32_t>(pace_);
    int i = 0;
    std::int64_t from = ph.pos_q16;
    if (from < 0) {
        i = static_cast<int>(std::min<std::int64_t>(n, (-from + pace_ - 1) / pace_));
        from += std::int64_t{pace_} * i;
    }
    if (i == n || (from >> 16) >= ph.length) {
        return;
    }
    static_assert((std::int64_t{kMaxGunTableSamples} + kGunBlock * 2) << 16 <
                      (std::int64_t{1} << 32),
                  "a place in a table fits 32 bits, Q16");
    auto pos = static_cast<std::uint32_t>(from);
    const auto add = [&](std::int32_t a, std::int32_t b) {
        // (15 bits of the way: with 16-bit samples it all stays within 32)
        const std::int32_t x =
            a + (((b - a) * static_cast<std::int32_t>((pos & 0xffffu) >> 1u)) >> 15);
        acc_[static_cast<std::size_t>(i)] +=
            ph.gain == kUnity ? x : static_cast<std::int32_t>((std::int64_t{x} * ph.gain) >> 16);
        pos += pace;
    };
    const std::uint32_t last = static_cast<std::uint32_t>(ph.length - 1) << 16u;
    const int whole = // as many as have a sample after them
        pos < last ? static_cast<int>(std::min<std::uint32_t>(static_cast<std::uint32_t>(n - i),
                                                              (last - pos + pace - 1) / pace))
                   : 0;
    for (const int to = i + whole; i < to; ++i) {
        const std::int16_t* at = ph.table + (pos >> 16u);
        add(at[0], at[1]);
    }
    for (; i < n && (pos >> 16u) < static_cast<std::uint32_t>(ph.length); ++i) {
        add(ph.table[pos >> 16u], 0);
    }
}

void GunVoice::render(std::int16_t* out, int count) noexcept {
    while (count > 0) {
        // Blocks on a fixed grid from the start, so it plays the same however it's called.
        const int n = std::min(count, kGunBlock - static_cast<int>(now_ % kGunBlock));
        const std::int64_t end = now_ + n;
        // The shots due in this block with rounds to fire, in the order they come (a tie: the
        // earlier barrel); a barrel kept waiting fires as its rounds come, at the block's start.
        for (;;) {
            Barrel* next = nullptr;
            for (int i = 0; i < barrel_count_; ++i) {
                Barrel& b = barrels_[static_cast<std::size_t>(i)];
                if (b.running && b.due < end && budget_[b.slot] > 0 &&
                    (next == nullptr || b.due < next->due)) {
                    next = &b;
                }
            }
            if (next == nullptr) {
                break;
            }
            shoot(*next, std::max(next->due, now_), now_);
        }
        std::fill(acc_.begin(), acc_.begin() + n, 0);
        int kept = 0;
        for (int h = 0; h < head_count_; ++h) {
            Playhead& ph = heads_[static_cast<std::size_t>(h)];
            if (pace_ == kUnity && (ph.pos_q16 & 0xffff) == 0) {
                // As the table has it, sample for sample.
                const auto pos = static_cast<int>(ph.pos_q16 >> 16);
                const int from = std::max(0, -pos);
                const int to = std::min(n, ph.length - pos);
                if (ph.gain == kUnity) {
                    for (int i = from; i < to; ++i) {
                        acc_[static_cast<std::size_t>(i)] += ph.table[pos + i];
                    }
                } else {
                    for (int i = from; i < to; ++i) {
                        acc_[static_cast<std::size_t>(i)] += static_cast<std::int32_t>(
                            (std::int64_t{ph.table[pos + i]} * ph.gain) >> 16);
                    }
                }
            } else {
                add_paced(ph, n);
            }
            ph.pos_q16 += std::int64_t{pace_} * n;
            if ((ph.pos_q16 >> 16) < ph.length) {
                heads_[static_cast<std::size_t>(kept++)] = ph;
            }
        }
        head_count_ = kept;
        for (int i = 0; i < n; ++i) {
            std::int32_t x = acc_[static_cast<std::size_t>(i)];
            quiet_ = x != 0 ? 0 : quiet_ + 1;
            if (body_) {
                std::int64_t body = 0;
                for (std::size_t m = 0; m < modes_.size(); ++m) {
                    body += std::int64_t{modes_[m].band(x)} * mode_gain_[m];
                }
                x += static_cast<std::int32_t>(body >> 16);
            }
            out[i] = limiter_.next(x);
        }
        now_ = end;
        out += n;
        count -= n;
        if (now_ % kGunBlock == 0) {
            settle_block();
        }
    }
}

std::vector<std::int16_t> render_gun_voice(const std::array<GunSlotPlay, kMaxGunSlots>& slots,
                                           int slot_count, std::string_view who, int held,
                                           int total, bool pad, const GunSoundParams& p,
                                           GunVoiceStats* stats) {
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < kMaxGunSlots; ++s) {
        seeds[static_cast<std::size_t>(s)] = gun_seed(who, s);
    }
    GunVoice voice;
    voice.start(slots, slot_count, seeds, p);
    std::vector<std::int16_t> out;
    out.reserve(static_cast<std::size_t>(std::max(0, total)));
    std::array<std::int16_t, kGunTickSamples> block{};
    std::array<std::int64_t, kMaxGunSlots> given{};
    for (std::int64_t tick = 0; static_cast<int>(out.size()) < total; ++tick) {
        const std::int64_t at = tick * kGunTickSamples;
        if (at < held) {
            std::array<int, kMaxGunSlots> rounds{};
            for (int s = 0; s < slot_count; ++s) {
                const auto i = static_cast<std::size_t>(s);
                if (slots[i].tables == nullptr) {
                    continue; // an empty slot fires nothing
                }
                const std::int64_t by = rounds_by_tick(slots[i].rpm * slots[i].guns, tick);
                rounds[i] = static_cast<int>(by - given[i]);
                given[i] = by;
            }
            voice.fire(rounds);
        } else if (!pad && voice.idle() && voice.position() >= held) {
            // Every round fired and rung out: on through the tail, then done.
            if (at >= held + kGunTailSamples &&
                std::all_of(block.begin(), block.end(), [](std::int16_t v) { return v == 0; })) {
                break;
            }
        }
        const int n = std::min(kGunTickSamples, total - static_cast<int>(out.size()));
        voice.render(block.data(), n);
        out.insert(out.end(), block.begin(), block.begin() + n);
    }
    if (stats != nullptr) {
        *stats = voice.stats();
    }
    return out;
}

} // namespace wof
