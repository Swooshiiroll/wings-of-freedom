#include "core/engine_fault.hpp"

#include <algorithm>
#include <cstddef>

#include "core/hash.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

constexpr std::int64_t kQ30 = std::int64_t{1} << 30;
constexpr int kBlocksPerSecond2 = 375; // 48,000 / 256 = 187.5, doubled

constexpr int blocks_of(std::int32_t ms) noexcept {
    return static_cast<int>(std::int64_t{ms} * kBlocksPerSecond2 / 2000);
}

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
// e^(-1 / tau) a sample, Q30, for tau of 5 samples and more: 1 - 1/tau + 1/(2 tau^2).
std::int64_t decay_of(std::int64_t samples) noexcept {
    const std::int64_t inv = kQ30 / std::max<std::int64_t>(5, samples);
    return kQ30 - inv + ((inv * inv) >> 31);
}
// What a fault adds is all under some 4 kHz, so it's made at half the rate (metal), the samples
// between drawn straight: half the cost, and nothing of it to hear. So its times are in those, and
// its filters are set an octave up.
constexpr std::int64_t samples_of(std::int64_t us) noexcept {
    return us * (kSampleRate / 2) / 1'000'000;
}
constexpr std::int32_t cutoff_of(std::int32_t mhz) noexcept {
    return 2 * mhz;
}

// The knock's metal, and the grind's.
constexpr std::int32_t kKnockLow = 420'000; // milli-Hz
constexpr std::int32_t kKnockHigh = 2'300'000;
constexpr std::int32_t kGrindLow = 520'000;
constexpr std::int32_t kGrindHigh = 3'000'000;
// How loud each is (sample units at the noise's full scale, before its filters take most of it).
constexpr std::int32_t kKnockGain = 28'300;
constexpr std::int32_t kGrindGain = 17'000;
// (a noise at half the rate has the same power in half the width, so its bursts go 3 dB down)
constexpr std::int32_t kBurstGain = 46'341; // Q16
// The metal bites this many times a turn, each its own strength.
constexpr int kBites = 7;
// A backfire's thump, body and crack.
constexpr std::int32_t kBangThump = 98'000;
constexpr std::int32_t kBangBody = 100'000;
constexpr std::int32_t kBangCrack = 74'000;
// The most a recipe's pitch wavers, at the most firings missed (Q16: 5%), against its share missed.
constexpr std::int64_t kWaver = 13'107; // a fifth of the share
// How deep a recipe's dropout goes.
constexpr std::int32_t kDropTo = kUnity / 5;
// Two backfires are never called for nearer than this, but for a pair's (each then comes up to 60
// ms late, so two can sound some 55 ms apart); and how loud a cough's is.
constexpr int kBangApartMs = 110;
constexpr std::int32_t kCoughBang = kUnity * 50 / 100;

} // namespace

std::int32_t EngineFault::random() noexcept {
    return xorshift(rng_);
}
std::int32_t EngineFault::between(std::int32_t low, std::int32_t high) noexcept {
    return low + static_cast<std::int32_t>((std::int64_t{high - low} * random()) >> 16);
}
std::int32_t EngineFault::hiss() noexcept {
    return xorshift(noise_) - 32768;
}
std::int32_t EngineFault::luck() noexcept {
    return xorshift(bang_rng_);
}
std::int32_t EngineFault::luck(std::int32_t low, std::int32_t high) noexcept {
    return low + static_cast<std::int32_t>((std::int64_t{high - low} * luck()) >> 16);
}

void EngineFault::start(std::uint32_t seed) noexcept {
    *this = EngineFault{};
    rng_ = seed_of(0x6661756c74ull ^ (std::uint64_t{seed} << 16u));
    noise_ = seed_of(0x6d6574616cull ^ (std::uint64_t{seed} << 24u));
    bang_rng_ = seed_of(0x6261636b66ull ^ (std::uint64_t{seed} << 20u));
    bang_noise_ = seed_of(0x69726562616eull ^ (std::uint64_t{seed} << 28u));
    knock_top_.set_cutoff(cutoff_of(kKnockHigh));
    knock_bottom_.set_cutoff(cutoff_of(kKnockLow));
    grind_top_.set_cutoff(cutoff_of(kGrindHigh));
    grind_bottom_.set_cutoff(cutoff_of(kGrindLow));
}

void EngineFault::set(const EngineFaults& f, bool running) noexcept {
    if (end_ != EngineEnd::None && running && f.end == EngineEnd::None) {
        end_ = EngineEnd::None;
        end_at_ = 0;
        end_len_ = 0;
        over_ = false;
        open_ = true;
        gate_left_ = 0;
        crank_ = kUnity;
        turns_ = kUnity;
        work_ = kUnity;
        miss_ = 0;
        fade_ = kUnity;
        grind_ = 0;
        knocks_ = 2;
        on_ = true; // (till it has settled)
    }
    if (f.bang != f_.bang) {
        // Twice as many are 3 dB louder too.
        const std::int64_t much = std::clamp(f.bang, 0, 4 * kUnity);
        bang_loud_ =
            static_cast<std::int32_t>(shot::isqrt(static_cast<std::uint64_t>(much) << 16u));
    }
    f_ = f;
    // Its last fuel: a hard one somewhere in it, and as often as not another.
    const bool last = f.starve > 0 || f.end == EngineEnd::Starved;
    if (last && !last_fuel_) {
        hard_in_ = luck(1, 4);
        hard_left_ = luck(1, 3);
        next_backfire(500);
    }
    last_fuel_ = last;
    on_ = on_ || f.any();
    if (end_ == EngineEnd::None && f.end != EngineEnd::None) {
        end_ = f.end;
        begin_end();
    }
}

template <std::size_t N, std::size_t M>
void EngineFault::strike_in(std::array<Burst, M>& pool, const std::array<Part, N>& parts,
                            std::int32_t share, int after) noexcept {
    for (const Part& p : parts) {
        const auto spare =
            std::min_element(pool.begin(), pool.end(), [](const Burst& a, const Burst& b) {
                return a.env < b.env; // one that's done, else the one nearest it
            });
        Burst b;
        b.wait = after / 2;
        b.rise = static_cast<std::int32_t>(std::max<std::int64_t>(2, samples_of(p.rise_us)));
        b.env = kQ30;
        b.decay = decay_of(samples_of(p.tau_us));
        b.gain =
            static_cast<std::int32_t>((((std::int64_t{p.gain} * share) >> 16) * kBurstGain) >> 16);
        b.top.set_cutoff(cutoff_of(p.high * 1000));
        b.bottom.set_cutoff(cutoff_of(p.low * 1000));
        *spare = b;
    }
}

template <std::size_t N>
void EngineFault::strike(const std::array<Part, N>& parts, std::int32_t share, int after) noexcept {
    strike_in(bursts_, parts, share, after);
}

void EngineFault::next_backfire(int ms) noexcept {
    // Anything from half as long to twice: never a beat.
    const std::int64_t much = std::max(f_.bang, kUnity / 16);
    const std::int64_t wait = (std::int64_t{ms} * luck(29'000, 118'000)) / much;
    next_bang_ = blocks_of(static_cast<std::int32_t>(std::min<std::int64_t>(wait, 60'000)));
}

void EngineFault::maybe_backfire(std::int32_t chance, std::int32_t share, int late_ms,
                                 bool fuel) noexcept {
    const std::int64_t likely =
        std::min<std::int64_t>((std::int64_t{chance} * f_.bang) >> 16, kUnity * 97 / 100);
    if (luck() < likely) {
        backfire(share, late_ms, fuel);
    }
}

void EngineFault::backfire(std::int32_t share, int late_ms, bool fuel) noexcept {
    if (f_.bang <= 0 || since_bang_ < blocks_of(kBangApartMs)) {
        return;
    }
    since_bang_ = 0;
    // A hard one: half as loud again, and deeper.
    bool hard = false;
    if (fuel && hard_left_ > 0 && --hard_in_ <= 0) {
        hard = true;
        --hard_left_;
        hard_in_ = luck(2, 5);
    }
    std::int64_t loud = (std::int64_t{share} * bang_loud_) >> 16;
    loud = (loud * (hard ? luck(92'000, 104'000) : luck(36'000, 62'000))) >> 16;
    int after = static_cast<int>(samples_of(1'000 * std::int64_t{luck(0, late_ms + 1)})) * 2;
    for (int k = fuel && !hard && luck() < 14'000 ? 2 : 1; k > 0; --k) {
        // Its pitch, how long it lasts, and how much of each part there is, each its own.
        const std::int64_t deep = hard ? luck(46'000, 58'000) : luck(54'000, 82'000);
        const auto hz = [deep](std::int32_t v) {
            return static_cast<std::int32_t>((v * deep) >> 16);
        };
        const auto of = [this](std::int32_t v, std::int32_t least) {
            return static_cast<std::int32_t>((std::int64_t{v} * luck(least, kUnity)) >> 16);
        };
        const std::array<Part, 3> report{
            {{hz(62), hz(230), 500, of(40'000, 44'000), of(kBangThump, 36'000)},
             {hz(230), hz(1'000), 200, of(28'000, 42'000), of(kBangBody, 46'000)},
             {hz(1'050), hz(4'100), 120, of(10'000, 36'000), of(kBangCrack, 40'000)}}};
        strike_in(bangs_, report, static_cast<std::int32_t>(loud), after);
        // The second of a pair: softer, and soon.
        after += static_cast<int>(samples_of(1'000 * std::int64_t{luck(55, 125)})) * 2;
        loud = (loud * luck(26'000, 48'000)) >> 16;
    }
    banging_ = true;
}

void EngineFault::begin_end() noexcept {
    end_at_ = 0;
    end_len_ = std::max(8, blocks_of(std::clamp(f_.end_ms, 50, 20'000)));
    stage_ = 0;
    due_ = {};
    catches_ = {};
    open_ = true;
    gate_left_ = 0;
    const auto at = [this](int permille) { return end_len_ * permille / 1000; };
    switch (end_) {
    case EngineEnd::ShotOut:
        // (a piece of it breaks loose somewhere in the grinding)
        due_ = {0, at(between(280, 520)), end_len_};
        break;
    case EngineEnd::BurntOut:
        due_ = {end_len_, 0, 0};
        break;
    case EngineEnd::Starved: {
        // It catches twice, or once when there's only time for one, each shorter than the last.
        const bool twice = end_len_ >= blocks_of(1800);
        const int first = at(between(twice ? 180 : 330, twice ? 270 : 450));
        catches_[0] = first;
        catches_[1] = first + blocks_of(between(230, 380));
        if (twice) {
            catches_[2] = at(between(520, 640));
            catches_[3] = catches_[2] + blocks_of(between(130, 230));
        }
        break;
    }
    case EngineEnd::JetShotOut:
        due_ = {0, blocks_of(between(190, 270)), blocks_of(between(480, 640))};
        break;
    case EngineEnd::JetStarved:
    case EngineEnd::None:
        break;
    }
}

void EngineFault::run_end() noexcept {
    constexpr std::array<Part, 3> kBang{{{70, 300, 600, 60'000, 74'000},
                                         {260, 1'500, 300, 38'000, 50'000},
                                         {1'300, 4'200, 250, 14'000, 21'000}}};
    constexpr std::array<Part, 3> kClunk{{{95, 330, 500, 36'000, 62'000},
                                          {330, 1'250, 300, 16'000, 42'000},
                                          {1'200, 3'200, 250, 5'000, 16'000}}};
    constexpr std::array<Part, 2> kThump{
        {{45, 140, 4'000, 95'000, 150'000}, {120, 480, 2'500, 50'000, 62'000}}};
    constexpr std::array<Part, 2> kPop{
        {{130, 620, 900, 19'000, 26'000}, {600, 2'300, 500, 7'000, 12'000}}};

    const std::int64_t x = std::int64_t{std::min(end_at_, end_len_)} * kUnity / end_len_; // 0..1
    const std::int64_t xx = (x * x) >> 16;
    const bool stopped = end_at_ >= end_len_;
    knocks_ = 2;
    grind_ = 0;
    switch (end_) {
    case EngineEnd::ShotOut:
        // The revs collapse to a fifth and then stop dead, the metal grinding all the way down.
        crank_ = stopped ? 0 : kUnity - ((x * 19'661 + xx * 32'768) >> 16);
        open_ = x < kUnity / 8;
        miss_ = kUnity * 4 / 10;
        grind_ = stopped ? 0
                         : static_cast<std::int32_t>(
                               std::min<std::int64_t>(kUnity, std::int64_t{end_at_} * kUnity / 8) *
                                   (kUnity - x / 4) >>
                               16);
        fade_ = stopped ? 0 : static_cast<std::int32_t>(kUnity - ((x * 45'875) >> 16));
        if (stage_ == 0) {
            strike(kBang, kUnity, 0);
            ++stage_;
        } else if (stage_ == 1 && end_at_ >= due_[1]) {
            strike(kClunk, kUnity * 45 / 100, 0);
            ++stage_;
        } else if (stage_ == 2 && stopped) {
            strike(kClunk, kUnity, 0);
            strike(kClunk, kUnity * 55 / 100, between(2'600, 3'900)); // and settles
            ++stage_;
        }
        break;
    case EngineEnd::BurntOut:
        // The knocks come faster and harder, five to a turn at the last, and it seizes.
        crank_ = stopped ? 0 : kUnity - ((x * 22'938 + xx * 22'938) >> 16);
        open_ = x < kUnity * 45 / 100;
        miss_ = kUnity * 4 / 10;
        knocks_ = 2 * (1 + static_cast<int>((x * 9 / 2) >> 16));
        grind_ = stopped || x < kUnity * 6 / 10
                     ? 0
                     : static_cast<std::int32_t>((x - kUnity * 6 / 10) * 3 / 2);
        fade_ = stopped ? 0 : static_cast<std::int32_t>(kUnity - ((x * 39'321) >> 16));
        if (stage_ == 0 && stopped) {
            strike(kClunk, kUnity * 9 / 10, 0);
            strike(kClunk, kUnity * 35 / 100, between(1'900, 2'600));
            ++stage_;
        }
        break;
    case EngineEnd::Starved: {
        const bool ragged = end_at_ < blocks_of(110);
        const bool caught = open_ && miss_ < kUnity / 2;
        const bool first = end_at_ >= catches_[0] && end_at_ < catches_[1];
        const bool second = end_at_ >= catches_[2] && end_at_ < catches_[3];
        const bool now = ragged || first || second;
        if (now && !caught) {
            strike(kPop, second ? kUnity * 7 / 10 : kUnity, 0); // what had gathered goes at once
        }
        // Between them it sputters: a firing here and there, fewer and fewer, till there are none.
        open_ = end_at_ < end_len_ * 9 / 10;
        if (open_) {
            // Its backfires: as it catches, as it cuts out, and at odd times between, fewer and
            // softer as its revs fall. Once nothing fires any more, none.
            const auto left = static_cast<std::int32_t>(kUnity - x * 4 / 10);
            if (now && !caught) {
                maybe_backfire(kUnity * 90 / 100, left, 30, true);
            } else if (!now && caught) {
                maybe_backfire(kUnity * 80 / 100, left, 60, true);
            } else if (!now && --next_bang_ <= 0) {
                backfire(left, 5, true);
                next_backfire(280 + static_cast<int>((x * 620) >> 16));
            }
        }
        miss_ =
            static_cast<std::int32_t>(now ? kUnity / 7 : kUnity * 74 / 100 + ((x * 15'000) >> 16));
        work_ = now ? kUnity : kUnity / 3;
        // The crank runs down between them, and for good after: to a quarter, then to nothing.
        const std::int64_t to = now ? kUnity * 9 / 10 - x / 4 : stopped ? 0 : kUnity / 4;
        crank_ += (to - crank_) / (now ? 40 : stopped ? 36 : 90);
        if (stopped && crank_ < kUnity / 60) {
            crank_ = 0;
        }
        fade_ = now ? kUnity : static_cast<std::int32_t>((crank_ * crank_) >> 18);
        if (!now && open_ && random() < miss_ / 9) { // (a recipe's sputter: a pop now and then)
            strike(kPop, between(kUnity / 6, kUnity / 2), 0);
        }
        break;
    }
    case EngineEnd::JetShotOut:
        // It thumps as its blades let go, and its whine falls away.
        crank_ = stopped ? 0 : kUnity - ((x * 98'304 - xx * 42'598) >> 16);
        open_ = !stopped;
        fade_ = static_cast<std::int32_t>(((kUnity - x) * (kUnity - x)) >> 16);
        if (stage_ < 3 && end_at_ >= due_[static_cast<std::size_t>(stage_)]) {
            strike(kThump, kUnity - stage_ * kUnity / 5, 0);
            ++stage_;
        }
        break;
    case EngineEnd::JetStarved:
        crank_ = stopped ? 0 : kUnity - ((x * 91'750 - xx * 32'768) >> 16);
        open_ = !stopped;
        fade_ = static_cast<std::int32_t>(((kUnity - x) * (kUnity - x)) >> 16);
        break;
    case EngineEnd::None:
        break;
    }
    ++end_at_;
}

void EngineFault::run_gate() noexcept {
    constexpr std::array<Part, 2> kCatch{
        {{130, 620, 900, 17'000, 17'000}, {600, 2'000, 500, 6'000, 7'000}}};
    if (gate_left_ > 0) {
        --gate_left_;
    } else if (f_.starve > 0) {
        // The last of the fuel: it cuts out more and longer, and catches again for less and less.
        const std::int64_t s = std::clamp(f_.starve, 0, kUnity);
        open_ = !open_;
        const std::int64_t ms = open_ ? 850 - ((620 * s) >> 16) : 60 + ((230 * s) >> 16);
        gate_left_ = blocks_of(static_cast<std::int32_t>((ms * between(39'321, 91'750)) >> 16));
        if (open_) {
            strike(kCatch, kUnity, 0);
        }
        maybe_backfire(kUnity * 62 / 100, kUnity, open_ ? 15 : 50, true);
    } else if (!open_) {
        open_ = true;
        strike(kCatch, kUnity * 7 / 10, 0);
        if (cough_bang_) {
            cough_bang_ = false;
            backfire(kCoughBang, 15, false);
        }
    } else if (f_.cough > 0) {
        // A cough: cut for a tenth of a second or so, every three seconds to every one.
        const std::int64_t c = std::clamp(f_.cough, 0, kUnity);
        const std::int64_t mean = blocks_of(static_cast<std::int32_t>(3'000 - ((2'100 * c) >> 16)));
        if (random() < kUnity / std::max<std::int64_t>(1, mean)) {
            open_ = false;
            gate_left_ = blocks_of(between(70, 190));
            // Now and then it backfires, as it cuts out or as it catches: more often the nearer it
            // is to dead, and the more coughs have gone by without.
            const std::int64_t once = kUnity * 6 / 100 + ((c * 21'000) >> 16);
            const std::int64_t chance = once + once * coughs_ * 6 / 10;
            const bool cut = luck() < kUnity * 55 / 100;
            cough_bang_ = false;
            if (luck() < std::min<std::int64_t>((chance * f_.bang) >> 16, kUnity * 97 / 100)) {
                coughs_ = 0;
                cough_bang_ = !cut;
                if (cut) {
                    backfire(kCoughBang, 40, false);
                }
            } else {
                coughs_ = std::min(coughs_ + 1, 8);
            }
        }
    }
    if (f_.starve > 0 && --next_bang_ <= 0) {
        // And at odd times between, on what little fuel comes.
        backfire(kUnity * 85 / 100, 5, true);
        next_backfire(1'500 - static_cast<int>((std::int64_t{f_.starve} * 700) >> 16));
    }
    // (a cut engine slows a little, and picks up again)
    work_ = open_ ? kUnity : 0;
    miss_ = f_.miss;
    crank_ += ((open_ ? kUnity : kUnity * 88 / 100) - crank_) / 24;
    if (open_ && crank_ > kUnity - 200) {
        crank_ = kUnity;
    }
    fade_ = open_ ? kUnity : kDropTo;
}

void EngineFault::control() noexcept {
    if (!on_) {
        return;
    }
    since_bang_ = std::min(since_bang_ + 1, 1'000);
    if (end_ != EngineEnd::None) {
        run_end();
    } else {
        run_gate();
    }
    // How its speed wavers with the firings missed: a new aim five times a second or so.
    if (++waver_at_ >= waver_len_) {
        waver_from_ = waver_to_;
        waver_to_ = random() - 32'768;
        waver_at_ = 0;
        waver_len_ = blocks_of(between(120, 300)) + 1;
    }
    const std::int64_t part = std::int64_t{waver_at_} * kUnity / waver_len_;
    const std::int64_t swing =
        waver_from_ + ((std::int64_t{waver_to_ - waver_from_} * part) >> 16); // -0.5..0.5 Q16
    const std::int64_t most = (std::int64_t{std::clamp(f_.miss, 0, kUnity)} * kWaver) >> 16;
    turns_ = crank_ + ((crank_ * ((swing * most) >> 16)) >> 16);
    // A recipe's dropouts: as many as the firings missed make worth hearing.
    if (drop_left_ <= 0 && open_ && end_ == EngineEnd::None && f_.miss > 0 &&
        random() < (std::int64_t{f_.miss} * 24 * 2) / kBlocksPerSecond2) {
        drop_left_ = between(480, 1'700); // 10 to 35 ms
    }
    // Whether it's all over: nothing wrong and nothing sounding, or dead and rung out.
    bool sounding = grind_ > 0 || knock_env_ > kQ30 / 4096;
    for (const Burst& b : bursts_) {
        sounding = sounding || b.env > kQ30 / 4096;
    }
    if (banging_) {
        banging_ =
            std::any_of(bangs_.begin(), bangs_.end(), [](const Burst& b) { return b.env > 0; });
        sounding = sounding || banging_;
    }
    quiet_ = sounding ? 0 : quiet_ + 1;
    if (end_ != EngineEnd::None) {
        over_ = end_at_ > end_len_ && crank_ == 0 && quiet_ > 8;
    } else if (!f_.any() && quiet_ > 8 && open_ && turns_ == kUnity && level_ == kUnity) {
        on_ = false; // whole again (patched up)
        drop_left_ = 0;
    }
}

bool EngineFault::misses() noexcept {
    if (!open_) {
        return true;
    }
    return miss_ > 0 && random() < miss_;
}

std::int32_t EngineFault::level(bool dead) noexcept {
    if (drop_left_ > 0) {
        --drop_left_;
    }
    const std::int32_t to = dead ? 0 : drop_left_ > 0 ? std::min(fade_, kDropTo) : fade_;
    // Down in 4 ms, up in 8: an edge would click.
    if (level_ > to) {
        level_ = std::max(to, level_ - kUnity / 192);
    } else if (level_ < to) {
        level_ = std::min(to, level_ + kUnity / 384);
    }
    return level_;
}

std::int32_t EngineFault::next(std::int64_t inc) noexcept {
    between_ = !between_;
    if (!between_) {
        return now_;
    }
    const std::int32_t was = now_;
    now_ = metal(2 * inc);
    return (was + now_) / 2;
}

template <std::size_t M>
std::int64_t EngineFault::sound(std::array<Burst, M>& pool, std::uint32_t& noise) noexcept {
    std::int64_t out = 0;
    for (Burst& b : pool) {
        if (b.env <= 0) {
            continue;
        }
        if (b.wait > 0) {
            --b.wait;
            continue;
        }
        std::int64_t e = b.env >> 14; // Q16
        if (b.at < b.rise) {
            e = e * ++b.at / b.rise;
        } else {
            b.env = (b.env * b.decay) >> 30;
            b.env = b.env < kQ30 / 65'536 ? 0 : b.env;
        }
        const std::int64_t n = ((std::int64_t{xorshift(noise) - 32768} * e) >> 16) * b.gain;
        out += b.bottom.high(b.top.low(static_cast<std::int32_t>(n >> 15)));
    }
    return out;
}

std::int32_t EngineFault::metal(std::int64_t inc) noexcept {
    std::int64_t out = 0;
    // The knock: as the crank comes round, each its own strength.
    const std::uint32_t was = phase_;
    phase_ += static_cast<std::uint32_t>(std::clamp<std::int64_t>(inc, 0, 0x7fffffff));
    const auto turn = [this](std::uint32_t p) {
        return (std::uint64_t{p} * static_cast<std::uint32_t>(knocks_)) >> 32u;
    };
    const std::int32_t loud = end_ == EngineEnd::BurntOut
                                  ? std::max(f_.knock, kUnity / 2) + (kUnity / 8) * (knocks_ - 2)
                                  : f_.knock;
    if (loud > 0 && inc > 0 && (phase_ < was || turn(phase_) != turn(was)) && end_at_ <= end_len_ &&
        end_ != EngineEnd::ShotOut) {
        knock_env_ = kQ30;
        knock_gain_ = static_cast<std::int32_t>(
            (((std::int64_t{kKnockGain} * std::min(loud, 2 * kUnity)) >> 16) *
             between(36'000, kUnity)) >>
            16);
    }
    if (knock_env_ > kQ30 / 16'384) {
        constexpr std::int64_t kDies = kQ30 - kQ30 / 115; // 4.8 ms
        const std::int64_t n = ((std::int64_t{hiss()} * (knock_env_ >> 14)) >> 16) * knock_gain_;
        out += knock_bottom_.high(knock_top_.low(static_cast<std::int32_t>(n >> 15)));
        knock_env_ = (knock_env_ * kDies) >> 30;
    } else {
        knock_env_ = 0;
    }
    // The grinding: the metal bites and lets go, some bites far harder than others.
    if (grind_ > 0 || bite_ > 64) {
        const auto bites = [](std::uint32_t p) {
            return (std::uint64_t{p} * static_cast<std::uint32_t>(2 * kBites)) >> 32u;
        };
        if (grind_ == 0) {
            bite_to_ = 0;
        } else if (bites(phase_) != bites(was)) {
            const std::int64_t r = random();
            bite_to_ = ((kUnity / 5 + ((r * r) >> 16)) * grind_) >> 16;
        }
        bite_ += (bite_to_ - bite_) / 24;
        const std::int64_t n = ((std::int64_t{hiss()} * bite_) >> 16) * kGrindGain;
        out += grind_bottom_.high(grind_top_.low(static_cast<std::int32_t>(n >> 15)));
    }
    out += sound(bursts_, noise_);
    if (banging_) {
        out += sound(bangs_, bang_noise_);
    }
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(out, -(1 << 20), 1 << 20));
}

} // namespace wof
