#include "core/blast_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <future>

#include "core/engine_model.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

using namespace shot;

// design/sound_blasts.md, The bombs' charges, has where each comes from.
constexpr std::array<BombCharge, 23> kCharges{{
    {20.0f, 1'400},       // UK 20 lb F, US 20 lb M41
    {22.0f, 900},         // SC 10
    {24.2f, 1'000},       // the 11 kg incendiary: a burster and a flash (est.)
    {26.5f, 1'800},       // Sweden's 12 kg (est.)
    {30.0f, 2'000},       // US 30 lb M5
    {55.1f, 8'800},       // Japan's 25 kg (est.)
    {66.0f, 13'000},      // Japan's 30 kg (Type 99)
    {66.1f, 13'000},      //
    {100.0f, 25'000},     // US AN-M30
    {110.2f, 23'000},     // SC 50, Japan's 50 kg (Type 94)
    {122.0f, 29'000},     // the P-12E's 122 lb (est. from the Navy's 116 lb)
    {132.3f, 25'000},     // Japan's 60 kg (Type 97 No. 6)
    {220.5f, 45'000},     // Japan's 100 kg (Type 94)
    {250.0f, 46'000},     // US AN-M57, UK 250 lb GP and MC
    {500.0f, 110'000},    // US AN-M64, UK 500 lb MC
    {551.0f, 118'000},    // SC 250, Japan's 250 kg (Type 92, Type 98)
    {1000.0f, 235'000},   // US AN-M65, UK 1,000 lb MC
    {1102.0f, 220'000},   // SC 500
    {1600.0f, 97'000},    // US AN-Mk 1, armour-piercing
    {2000.0f, 485'000},   // US AN-M66
    {2205.0f, 590'000},   // SC 1000
    {3527.0f, 300'000},   // PC 1600, armour-piercing
    {3968.0f, 1'000'000}, // SC 1800 (est.)
}};

// The tables' charges, grams of TNT: near the ones above, no bomb more than a seventh off its
// table's size (the cube root): the furthest is the SC 10, 14% under the smallest's.
constexpr std::array<std::int32_t, kBlastSizes> kSizes{
    {1'400, 10'700, 26'000, 45'500, 110'000, 240'000, 530'000, 1'000'000}};
// The 500 lb bomb's, which the levels are against.
constexpr std::int64_t kRefGrams = 110'000;
// Its level: its loudest 125 ms (as a sound meter set to fast hears it) at this RMS, sample units
// (-16 dBFS), so that the biggest, 5 dB over it at half the spread, peaks under full scale.
constexpr std::int64_t kRefLevel = 5'190;
constexpr std::size_t kFast = kBlastRate / 8;
// No blast peaks past this over its own level (10 dB): it's turned down round its peaks, for this
// long either side (4 ms: under a cycle of its body).
constexpr std::int64_t kCrest = kUnity * 316 / 100;
constexpr int kEaseReach = kBlastRate / 250;
// A layer's level, before its own dB.
constexpr std::int64_t kPart = 4'096;

// How a size's variants differ.
struct Character {
    std::int32_t cdb;             // its level, hundredths of a dB
    std::int32_t bright_permille; // its layers' tops, x
    std::int32_t long_permille;   // how long they last, x
    std::int32_t crack_cdb;       // and each layer's level against the plain one's
    std::int32_t whump_cdb;
    std::int32_t tail_cdb;
};
constexpr std::array<Character, kBlastVariants> kCharacter{{{0, 1000, 1000, 0, 0, 0},
                                                            {60, 760, 1120, -450, 200, 100},
                                                            {-40, 1250, 800, 250, -150, -200},
                                                            {-20, 900, 1180, -200, -100, 350}}};

// At the tables' rate: a time in samples, and as decay_of takes it; and a filter there.
constexpr std::int64_t at_rate(std::int64_t us) noexcept {
    return us * kBlastRate / 1'000'000;
}
constexpr std::int64_t tau_at_rate(std::int64_t us) noexcept {
    return us * kBlastRate * 256 / 1'000'000;
}
Svf cut_there(std::int64_t mhz) noexcept {
    return cut_at(std::clamp<std::int64_t>(mhz * (kSampleRate / kBlastRate), 20'000, 19'000'000));
}

// The RMS of x's loudest `window` samples (stepped by a quarter of it).
std::int64_t loudest(const Samples& x, std::size_t window) {
    std::uint64_t most = 0;
    const std::size_t w = std::min(window, x.size());
    for (std::size_t from = 0; from + w <= x.size(); from += std::max<std::size_t>(1, w / 4)) {
        std::uint64_t sum = 0;
        for (std::size_t i = from; i < from + w; ++i) {
            const std::int64_t v = std::min<std::int64_t>(x[i] < 0 ? -x[i] : x[i], 1 << 22);
            sum += static_cast<std::uint64_t>(v * v);
        }
        most = std::max(most, sum);
    }
    return w > 0 ? static_cast<std::int64_t>(isqrt(most / w)) : 0;
}
void to_level(Samples& x, std::int64_t level, std::size_t window) {
    const std::int64_t is = loudest(x, window);
    if (is > 0) {
        for (std::int64_t& v : x) {
            v = v * level / is;
        }
    }
}

// A layer: noise between two pitches, up over `rise_us` and dying over `tau_us` (1/e). With
// `lump_us` it comes in lumps about that long, each at a height of its own from `floor` (Q16) up:
// a blast's sound coming back off the ground a piece at a time.
struct Layer {
    std::int64_t low_mhz;
    std::int64_t high_mhz;
    std::int64_t rise_us;
    std::int64_t tau_us;
    std::int64_t lump_us = 0;
    std::int64_t floor = kUnity;
};
void add_layer(Samples& out, const Layer& l, std::int32_t cdb, std::uint32_t& rng) {
    const std::int64_t up = std::max<std::int64_t>(1, at_rate(l.rise_us));
    // (seven times its dying: 60 dB down)
    const auto count =
        std::min(out.size(), static_cast<std::size_t>(up + at_rate(l.tau_us) * 7 + 1));
    Samples part(count, 0);
    std::array<Svf, 2> top{cut_there(l.high_mhz), cut_there(l.high_mhz)};
    std::array<Svf, 2> bottom{cut_there(l.low_mhz), cut_there(l.low_mhz)};
    const std::int64_t d = decay_of(tau_at_rate(l.tau_us));
    std::int64_t env = kQ30;
    const std::int64_t lump = at_rate(l.lump_us);
    std::int64_t left = 0;      // samples of this lump
    std::int64_t goal = kUnity; // its height
    std::int64_t now = kUnity;  // where it is, Q16, gliding there over a fifth of a lump
    std::int64_t glide = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto n = static_cast<std::int32_t>((noise(rng) * env) >> 30);
        std::int64_t x = bottom[1].high(bottom[0].high(top[1].low(top[0].low(n))));
        const auto at = static_cast<std::int64_t>(i);
        if (at < up) {
            x = (x * smooth(at * kUnity / up)) >> 16;
        } else {
            env = (env * d) >> 30;
        }
        if (lump > 0) {
            if (left-- <= 0) {
                left = lump / 2 + ((lump * xorshift(rng)) >> 16);
                goal = l.floor + (((kUnity - l.floor) * xorshift(rng)) >> 16);
                glide = std::max<std::int64_t>(1, lump / 5);
            }
            now += (goal - now) / glide;
            x = (x * now) >> 16;
        }
        part[i] = x;
    }
    to_level(part, (kPart * gain_of_cdb(cdb)) >> 16, at_rate(50'000));
    fade_out(part, count / 8);
    for (std::size_t i = 0; i < count; ++i) {
        out[i] += part[i];
    }
}

// The push of pressure itself: up, and over into a longer, shallower pull, once, at `mhz` (the
// Friedlander wave's shape: (1 - t / T) e^(-t / T), T = 1 / (2 pi f)), its front over `rise_us`.
void add_push(Samples& out, std::int64_t mhz, std::int64_t rise_us, std::int32_t cdb) {
    const std::int64_t t_q8 = 1'000'000'000LL * 159 / mhz * kBlastRate / 1'000'000 * 256 / 1'000;
    const std::int64_t d = decay_of(t_q8);
    const std::int64_t high = (kPart * gain_of_cdb(cdb)) >> 16;
    std::int64_t env = kQ30;
    const std::int64_t up = std::max<std::int64_t>(1, at_rate(rise_us));
    const auto count = std::min<std::int64_t>(static_cast<std::int64_t>(out.size()),
                                              std::max<std::int64_t>(1, 14 * t_q8 / 256));
    for (std::int64_t i = 0; i < count; ++i) {
        const std::int64_t x = kQ30 - i * 256 * kQ30 / t_q8;
        std::int64_t v = (((x >> 8) * (env >> 8)) >> 14) * high >> 30;
        if (i < up) {
            v = (v * smooth(i * kUnity / up)) >> 16;
        }
        out[static_cast<std::size_t>(i)] += v;
        env = (env * d) >> 30;
    }
}

// Earth and stones falling back: `count` of them at random round `mean` samples after `from`, few
// at first, then many, then fewer and smaller, each a soft, broad patter of its own pitch, size and
// length.
void add_earth(Samples& out, int count, std::int64_t from, std::int64_t mean, std::int64_t high_mhz,
               std::int32_t cdb, std::uint32_t& rng) {
    Samples part(out.size(), 0);
    constexpr std::int64_t kUp = kBlastRate / 500; // 2 ms
    for (int k = 0; k < count; ++k) {
        // (two by chance added, the first drawn out: a hump with a long tail, half by `mean`)
        const std::int64_t u = xorshift(rng);
        const std::int64_t late = ((squared(u) * 5 / 2) + xorshift(rng)) / 2;
        const std::int64_t at = from + ((mean * late * 5 / 4) >> 16);
        const std::int64_t mhz = 220'000 + (((high_mhz - 220'000) * squared(xorshift(rng))) >> 16);
        const std::int64_t tau = at_rate(4'000) + ((at_rate(16'000) * xorshift(rng)) >> 16);
        const std::int64_t size =
            ((kUnity / 10 + squared(xorshift(rng)) * 9 / 10) * (kUnity - late / 2)) >> 16;
        if (at + kUp >= static_cast<std::int64_t>(out.size())) {
            continue;
        }
        Resonator band;
        band.set(static_cast<std::int32_t>(mhz * (kSampleRate / kBlastRate)), kUnity * 6 / 10);
        const std::int64_t d = decay_of(tau * 256);
        std::int64_t env = kQ30;
        const std::int64_t n =
            std::min<std::int64_t>(static_cast<std::int64_t>(out.size()) - at, kUp + tau * 7);
        for (std::int64_t i = 0; i < n; ++i) {
            const std::int64_t up = smooth(std::min<std::int64_t>(kUnity, i * kUnity / kUp));
            const std::int64_t y = band.band(noise(rng));
            part[static_cast<std::size_t>(at + i)] +=
                (((y * env) >> 30) * ((up * size) >> 16)) >> 16;
            env = (env * d) >> 30;
        }
    }
    // (what's over its pitches is a hiss, not earth)
    std::array<Svf, 2> top{cut_there(high_mhz * 5 / 4), cut_there(high_mhz * 5 / 4)};
    for (std::int64_t& v : part) {
        v = top[1].low(top[0].low(
            static_cast<std::int32_t>(std::clamp<std::int64_t>(v, -(1 << 22), 1 << 22))));
    }
    to_level(part, (kPart * gain_of_cdb(cdb)) >> 16, at_rate(50'000));
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] += part[i];
    }
}

// A charge's cube root (1 for 1 kg of TNT), Q16.
std::int64_t scale_of_g(std::int64_t grams) noexcept {
    // (against 50 kg, as a ratio past 64 is out of pow_q16's reach)
    return (ratio_pow(grams, 50'000, kUnity / 3) * 241'436) >> 16; // 50^(1/3) = 3.684
}
// Its blast's pitch, milli-Hz: 45 Hz at 1,000 kg to 160 at 0.9.
std::int64_t pitch_of(std::int64_t scale) noexcept {
    return (45'000 * ratio_pow(10 * kUnity, scale, kUnity * 543 / 1000)) >> 16;
}
// How long its table is, us: 0.55 s x its scale, and 0.1.
std::int64_t length_us(std::int64_t scale) noexcept {
    return 100'000 + ((550'000 * scale) >> 16);
}

std::vector<std::int16_t> blast_of_size(int size, int variant, std::int32_t level_spread) {
    const std::int64_t grams = blast_size_g(size);
    const std::int64_t s = scale_of_g(grams);
    const Character& own = kCharacter[static_cast<std::size_t>(variant)];
    std::uint32_t rng = seed_of(0x626c617374ull ^ (static_cast<std::uint64_t>(size) << 40u) ^
                                (static_cast<std::uint64_t>(variant) << 48u));
    const auto lasts = [&own](std::int64_t us) { return us * own.long_permille / 1000; };
    const auto bright = [&own](std::int64_t mhz) { return mhz * own.bright_permille / 1000; };
    const std::int64_t root = pow_q16(s, kUnity / 2);
    const auto by = [](std::int64_t us, std::int64_t x) { return (us * x) >> 16; };
    const std::int64_t f = pitch_of(s);
    const auto count = static_cast<std::size_t>(blast_table_length(size));
    Samples out(count, 0);

    // The crack, and the whump: the push, its body and the roar round it.
    add_layer(out, {700'000, bright(5'200'000), 700, lasts(by(11'000, root))}, -900 + own.crack_cdb,
              rng);
    add_push(out, f, 1'500, 700 + own.whump_cdb);
    add_layer(
        out,
        {f * 6 / 10, f * 24 / 10, by(5'000, root), lasts(by(60'000, pow_q16(s, kUnity * 7 / 10)))},
        own.whump_cdb, rng);
    add_layer(
        out,
        {110'000, bright(360'000), by(3'000, root), lasts(by(65'000, pow_q16(s, kUnity * 7 / 10)))},
        -100 + own.whump_cdb, rng);
    add_layer(out,
              {300'000, bright(1'500'000), 1'500, lasts(by(50'000, pow_q16(s, kUnity * 6 / 10)))},
              -450 + own.crack_cdb / 2, rng);
    // (and the air torn rough over it: without it a blast is a dull boom, 4 to 13 dB darker from 1
    // to 4 kHz than any recorded)
    add_layer(out,
              {900'000, bright(4'200'000), 2'000, lasts(by(48'000, pow_q16(s, kUnity * 6 / 10)))},
              -1050 + own.crack_cdb / 2, rng);
    // The tail.
    const std::int64_t lump = by(70'000, root);
    add_layer(out,
              {f * 7 / 10, std::max<std::int64_t>(f * 32 / 10, 280'000), by(30'000, root),
               lasts(by(115'000, s)), lump, kUnity / 4},
              -500 + own.tail_cdb, rng);
    add_layer(out,
              {260'000, bright(1'500'000), by(40'000, root), lasts(by(95'000, s)), lump * 7 / 10,
               kUnity / 6},
              -1250 + own.tail_cdb, rng);
    add_layer(out,
              {800'000, bright(3'200'000), by(40'000, root), lasts(by(80'000, s)), lump * 6 / 10,
               kUnity / 6},
              -1950 + own.tail_cdb, rng);
    add_earth(out, 30 + static_cast<int>((22 * s) >> 16), at_rate(by(150'000, root)),
              at_rate(by(130'000, s)), bright(2'000'000), -2500 + own.tail_cdb, rng);

    // To its level, its peaks eased, up from nothing and away to nothing.
    const std::int32_t spread = std::clamp(level_spread, 0, 2 * kUnity) / 2;
    std::int64_t level = (kRefLevel * ratio_pow(grams, kRefGrams, spread)) >> 16;
    level = (level * gain_of_cdb(own.cdb)) >> 16;
    to_level(out, level, kFast);
    ease(out, (level * kCrest) >> 16, kEaseReach);
    rise(out, 0, at_rate(1'000));
    fade_out(out, count / 5);
    to_level(out, level, kFast);
    // (never cut flat at full scale, whatever the spread)
    const std::int64_t top = peak_of(out);
    constexpr std::int64_t kFull = 32'000;
    std::vector<std::int16_t> samples(count);
    std::transform(out.begin(), out.end(), samples.begin(),
                   [top](std::int64_t x) { return saturate16(top > kFull ? x * kFull / top : x); });
    samples.back() = 0;
    return samples;
}

} // namespace

std::span<const BombCharge> bomb_charges() noexcept {
    return kCharges;
}

std::int32_t bomb_charge_g(float weight_lb) noexcept {
    // (a host's news could hold any radius: held to a believable bomb, 1 lb to 22,000)
    const float w = std::min(22'000.0f, std::max(1.0f, weight_lb));
    const BombCharge* best = &kCharges[0];
    for (const BombCharge& c : kCharges) {
        if (std::abs(std::log(w / c.weight_lb)) < std::abs(std::log(w / best->weight_lb))) {
            best = &c;
        }
    }
    const float share = w / best->weight_lb;
    // (a listed weight is its own charge, however its blast's radius rounded it)
    return std::abs(share - 1.0f) < 0.005f
               ? best->tnt_g
               : static_cast<std::int32_t>(std::lround(static_cast<float>(best->tnt_g) * share));
}

std::int32_t blast_size_g(int size) noexcept {
    return kSizes[static_cast<std::size_t>(std::clamp(size, 0, kBlastSizes - 1))];
}

int blast_table_length(int size) noexcept {
    return static_cast<int>(at_rate(length_us(scale_of_g(blast_size_g(size)))));
}

BlastPlay blast_play(std::int32_t tnt_g, std::int32_t level_spread) noexcept {
    const std::int64_t grams = std::clamp(tnt_g, 100, 4'000'000);
    const auto off = [grams](int size) {
        return std::abs(
            std::log(static_cast<float>(grams) / static_cast<float>(blast_size_g(size))));
    };
    BlastPlay b;
    for (int s = 1; s < kBlastSizes; ++s) {
        if (off(s) < off(b.size)) {
            b.size = s;
        }
    }
    const auto unity = static_cast<float>(kUnity);
    const std::int64_t table = blast_size_g(b.size);
    b.pitch = kBlastStep * static_cast<float>(pitch_of(scale_of_g(grams))) /
              static_cast<float>(pitch_of(scale_of_g(table)));
    b.gain =
        static_cast<float>(ratio_pow(grams, table, std::clamp(level_spread, 0, 2 * kUnity) / 2)) /
        unity;
    return b;
}

float blast_level(int size, std::int32_t level_spread) noexcept {
    // (as blast_of_size has it)
    return static_cast<float>(ratio_pow(blast_size_g(size), kRefGrams,
                                        std::clamp(level_spread, 0, 2 * kUnity) / 2)) /
           static_cast<float>(kUnity);
}

float blast_seconds(const BlastPlay& b) noexcept {
    return static_cast<float>(blast_table_length(b.size)) / static_cast<float>(kSampleRate) /
           std::max(0.01f, b.pitch);
}

std::vector<std::int16_t> build_blast(int size, int variant, std::int32_t level_spread) {
    return blast_of_size(std::clamp(size, 0, kBlastSizes - 1),
                         std::clamp(variant, 0, kBlastVariants - 1), level_spread);
}

BlastTables build_blast_tables(std::int32_t level_spread) {
    BlastTables t;
    t.level_spread = level_spread;
    std::int32_t at = 0;
    for (int s = 0; s < kBlastSizes; ++s) {
        for (int v = 0; v < kBlastVariants; ++v) {
            t.sounds.push_back({at, blast_table_length(s)});
            at += t.sounds.back().length;
        }
    }
    t.samples.resize(static_cast<std::size_t>(at));
    const auto build = [&t, level_spread](int size, int variant) {
        const std::vector<std::int16_t> blast = blast_of_size(size, variant, level_spread);
        std::copy(blast.begin(), blast.end(), t.samples.begin() + t.find(size, variant)->from);
    };
    // Each on a thread of its own (or here, if there's none to be had): they share nothing.
    std::vector<std::future<void>> built;
    for (int s = 0; s < kBlastSizes; ++s) {
        for (int v = 0; v < kBlastVariants; ++v) {
            built.push_back(std::async(build, s, v));
        }
    }
    for (std::future<void>& b : built) {
        b.get();
    }
    return t;
}

} // namespace wof
