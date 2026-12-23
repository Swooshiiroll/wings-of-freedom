#include "core/hit_model.hpp"

#include <algorithm>
#include <future>
#include <span>

#include "core/engine_model.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

using namespace shot;

// The rounds (design/sound_guns.md, The calibres' numbers), by Calibre.
constexpr std::array<HitRound, kCalibres> kRounds{{
    {108, 760, 0, false, 0},       // Rifle
    {400, 800, 0, false, 0},       // Heavy: armour-piercing incendiary
    {1'200, 800, 120, false, 88},  // Cannon20
    {13'610, 570, 0, true, 181},   // Cannon40: the Vickers S's solid shot
    {1'750, 730, 100, false, 93},  // Cannon23
    {3'300, 505, 850, false, 154}, // Cannon30: the MK 108's mine shell
    {3'300, 920, 200, false, 126}, // Cannon30L: the MK 101
    {6'600, 810, 200, false, 143}, // Cannon37
    {28'600, 892, 0, true, 214},   // Cannon57: the 6-pounder's solid shot
}};

// How long each table is, ms, by Calibre and HitSurface: past where the sound has died away.
constexpr std::array<std::array<std::int16_t, kHitSurfaces>, kCalibres> kTableMs{{
    // fabric, metal, engine, armour, wood
    {120, 170, 140, 220, 130}, // Rifle
    {130, 190, 150, 240, 140}, // Heavy
    {190, 240, 200, 280, 200}, // Cannon20
    {340, 400, 360, 420, 340}, // Cannon40
    {200, 250, 210, 290, 210}, // Cannon23
    {320, 340, 310, 360, 320}, // Cannon30
    {240, 280, 250, 320, 250}, // Cannon30L
    {260, 300, 260, 340, 270}, // Cannon37
    {420, 480, 430, 500, 420}, // Cannon57
}};

// A rifle round's hit: its energy as an RMS over 10 ms, sample units. 3 dB under the .303
// Browning's own shot, close (2,370), so that a cannon's hit on its own, 7 to 13 dB over it, is
// hardly held back by the stream's limiter, and a bigger round stays the louder.
constexpr std::int64_t kHitLevel = 1'680;
// No hit peaks past this over its own level (8 dB): it's turned down round its sharpest samples
// (ease), so a spiky hit isn't turned down by the stream's limiter where a smooth one of the same
// energy isn't, and a bigger round is always the louder.
constexpr std::int64_t kCrest = kUnity * 5 / 2;
// How far either side of a peak it's turned down (1 ms).
constexpr std::size_t kEaseReach = kSampleRate / 1000;
// Each part's level before the surface's dB (any will do: the whole is brought to its level after).
constexpr std::int64_t kPart = 4'096;
// Each struck mode's, before its part is levelled.
constexpr std::int64_t kStruck = 3'000;
// A fragment, a splinter or a thread rises over this (0.4 ms).
constexpr int kGrainRise = 19;
// How slowly the slowest of a burst x its scale dies (core/shot_parts.hpp), us.
constexpr std::int64_t kBurstUs = 10'000;
// Bursts made for each shell, its five hits taking them in turn (so the first and the fourth share
// one, and the second and the fifth): they're a good share of what the bank costs to build, and the
// rest of a hit tells two with the same one apart.
constexpr int kBursts = 3;

// How a kind's five hits differ, as real ones do by where they land: a plain one, one lighter and
// shorter, three duller, two of those heavier. None is given a higher top than the plain one's,
// but the light one, with less thud under it, can still be a little the sharper: a rifle round's on
// metal is.
struct Character {
    std::int32_t cdb;             // its level, hundredths of a dB
    std::int32_t bright_permille; // the tops of its impact and its plate, x
    std::int32_t long_permille;   // how long they and its thud last, x
    std::int32_t impact_cdb;      // and each part's level against the plain one's
    std::int32_t thud_cdb;
    std::int32_t trace_cdb;
    std::int32_t burst_cdb;
};
constexpr std::array<Character, kHitVariants> kCharacter{{{0, 1000, 1000, 0, 0, 0, 0},
                                                          {210, 560, 1350, -350, 450, -400, 200},
                                                          {-230, 1000, 680, 0, -200, 0, -250},
                                                          {110, 850, 1200, -200, -200, 300, -150},
                                                          {-120, 440, 850, -150, 400, -800, 250}}};

// A struck plate or block: modes at random spacings, so close that they run together, each struck
// and heard by where it is, so some are all but missing. Real sheet has some 40 a kHz, where three
// or five rang as a cartoon's clang does. How long they last is most_us, whatever their pitch: the
// loss the metal itself has, by which the higher die sooner, is set next to nothing. Past kDenseMhz
// they're noise that dies the same way.
struct Plate {
    std::int32_t per_khz;    // modes in 1 kHz
    std::int32_t low_mhz;    // the lowest
    std::int32_t corner_mhz; // the blow's own top: past it they fall away
    std::int32_t tilt_low;   // how steeply they rise to it and fall from it (Q16 powers)
    std::int32_t tilt_high;
    std::int32_t loss_ppb; // the metal's own loss, x 10^-9: too little to matter beside most_us
    std::int32_t most_us;  // how long they last (1/e), before each one's own share by chance
};
constexpr std::int64_t kDenseMhz = 5'000'000;

// Noise or modes between two pitches, dying over `tau_us` (1/e), at a level (hundredths of a dB).
struct Band {
    std::int32_t low_mhz;
    std::int32_t high_mhz;
    std::int32_t tau_us;
    std::int32_t cdb;
};
// What a surface answers with.
struct Surface {
    Band impact; // its pitches over s^(2/3), the blow's scale, and dying over as much longer
    Band thud;   // the airframe's lowest modes, under it: its pitches over s^(1/3)
    std::int32_t plate_cdb;
    Plate plate;
};
constexpr std::array<Surface, kHitSurfaces> kSurface{{
    // Fabric: a snap, over the slack of a doped skin and the frame under it.
    {{600'000, 6'800'000, 900, 0},
     {90'000, 420'000, 13'000, -250},
     -250,
     {30, 220'000, 900'000, kUnity / 4, kUnity * 13 / 10, 130'000, 9'000}},
    // Metal: sheet, 1-2 mm.
    {{900'000, 7'200'000, 1'000, -300},
     {85'000, 420'000, 17'000, -250},
     0,
     {40, 230'000, 1'500'000, kUnity / 4, kUnity * 9 / 10, 26'000, 26'000}},
    // Engine: a cast block, heavy and soon dead.
    {{500'000, 5'200'000, 1'100, -300},
     {65'000, 330'000, 18'000, 0},
     -100,
     {22, 200'000, 800'000, kUnity / 5, kUnity * 13 / 10, 50'000, 14'000}},
    // Armour: thick plate, bolted down, a tack.
    {{1'200'000, 7'000'000, 900, -200},
     {90'000, 400'000, 12'000, -500},
     0,
     {14, 450'000, 2'600'000, kUnity / 2, kUnity, 24'000, 14'000}},
    // Wood: stressed ply over balsa.
    {{700'000, 5'400'000, 900, -200},
     {110'000, 480'000, 12'000, -200},
     0,
     {18, 210'000, 800'000, kUnity / 5, kUnity * 13 / 10, 75'000, 11'000}},
}};
// The trace of armour's ring under its tack: this many modes between these (over the hit's size).
constexpr int kTraceModes = 7;
constexpr std::int64_t kTraceLowMhz = 1'600'000;
constexpr std::int64_t kTraceHighMhz = 4'400'000;
constexpr std::int32_t kTraceUs = 32'000;
constexpr std::int32_t kTraceCdb = -900;

using Samples = std::vector<std::int64_t>;

std::int64_t samples_of(std::int64_t us) noexcept {
    return us * kSampleRate / 1'000'000;
}
// How long for, in samples, Q8 (decay_of's).
std::int64_t tau_q8(std::int64_t us) noexcept {
    return us * kSampleRate * 256 / 1'000'000;
}
// A number squared, and a number's smooth step (0 to 1, Q16).
std::int64_t squared(std::int64_t x) noexcept {
    return (x * x) >> 16;
}
std::int64_t smooth(std::int64_t w) noexcept {
    return (squared(w) * (3 * kUnity - 2 * w)) >> 16;
}
Svf cut_at(std::int64_t mhz) noexcept {
    Svf f;
    f.set_cutoff(static_cast<std::int32_t>(mhz));
    return f;
}

// x's last `tail` samples down to nothing, a smooth step.
void fade_out(Samples& x, std::size_t tail) noexcept {
    for (std::size_t i = 0; i < tail; ++i) {
        std::int64_t& v = x[x.size() - 1 - i];
        v = (v * smooth(static_cast<std::int64_t>(i) * kUnity / static_cast<std::int64_t>(tail))) >>
            16;
    }
}

// `part` (which may end sooner, faded out) into `out` at `gain` (Q16) of a full part, by energy.
void add_at(Samples& out, Samples& part, std::int64_t gain) {
    if (part.size() < out.size()) {
        fade_out(part, part.size() / 8);
    }
    normalise(part, (kPart * gain) >> 16);
    for (std::size_t i = 0; i < part.size(); ++i) {
        out[i] += part[i];
    }
}
void add(Samples& out, Samples& part, std::int32_t cdb) {
    add_at(out, part, gain_of_cdb(std::clamp(cdb, -6000, 2400)));
}

// x's peaks eased down under `most`: as they are up to half of it, then closing on it. The sound is
// turned down round each, for kEaseReach either side, and its wave never bent: bending it put a
// tick's highs in (decided 47).
void ease(Samples& x, std::int64_t most) {
    const std::int64_t knee = std::max<std::int64_t>(1, most / 2);
    const std::size_t n = x.size();
    // The least gain any sample within reach needs, least[i + kEaseReach] for x[i] on (Q16); then
    // each sample's is the mean of those within reach of it, so never more than its own needs.
    std::vector<std::int64_t> least(n + kEaseReach, kUnity);
    for (std::size_t i = 0; i < n; ++i) {
        const std::int64_t a = x[i] < 0 ? -x[i] : x[i];
        if (a > knee) {
            const std::int64_t over = a - knee;
            const std::int64_t need = (knee + over * knee / (over + knee)) * kUnity / a;
            for (std::size_t k = i; k <= i + kEaseReach && k < least.size(); ++k) {
                least[k] = std::min(least[k], need);
            }
        }
    }
    std::int64_t sum = 0;
    for (std::size_t k = 0; k < kEaseReach; ++k) {
        sum += least[k];
    }
    for (std::size_t i = 0; i < n; ++i) {
        sum += least[i + kEaseReach];
        x[i] = (x[i] * (sum / static_cast<std::int64_t>(kEaseReach + 1))) >> 16;
        sum -= least[i];
    }
}

// Struck modes, each a pitch that rises from nothing and dies away: y = 2 r cos(w) y' - r^2 y'', at
// 16 fraction bits. Four at a time, as each one's next sample waits on its last.
class Modes {
  public:
    explicit Modes(Samples& out) : out_(out) {}
    // One at `mhz`, dying over `tau_us`, `amp` high to start with.
    void add(std::int64_t mhz, std::int64_t tau_us, std::int64_t amp) {
        const std::int64_t step = phase_step(mhz);
        const std::int64_t half = sine_q31(static_cast<std::uint32_t>(step / 2)) >> 1; // sin(w/2)
        const std::int64_t cosine = kQ30 - ((half * half) >> 29);
        const std::int64_t r = decay_of(tau_q8(tau_us));
        Mode& m = modes_[count_];
        m.a1 = (r * cosine) >> 29;
        m.a2 = (r * r) >> 30;
        m.y1 = 0;
        m.y2 = -amp * (sine_q31(static_cast<std::uint32_t>(step)) >> 15);
        longest_ = std::max(longest_, tau_us * 6 * kSampleRate / 1'000'000 + 1);
        if (++count_ == modes_.size()) {
            finish();
        }
    }
    // Those not yet in `out`.
    void finish() {
        const std::size_t n = std::min(out_.size(), static_cast<std::size_t>(longest_));
        std::array<Mode, 4> m = modes_;
        const auto next = [](Mode& x) {
            const std::int64_t y = (x.a1 * x.y1 - x.a2 * x.y2) >> 30;
            x.y2 = x.y1;
            x.y1 = y;
            return y;
        };
        for (std::size_t i = 0; i < n; ++i) {
            out_[i] += (next(m[0]) + next(m[1]) + next(m[2]) + next(m[3])) >> 16;
        }
        modes_ = {};
        count_ = 0;
        longest_ = 0;
    }

  private:
    struct Mode {
        std::int64_t a1 = 0; // Q30
        std::int64_t a2 = 0;
        std::int64_t y1 = 0;
        std::int64_t y2 = 0;
    };
    Samples& out_;
    std::array<Mode, 4> modes_{};
    std::size_t count_ = 0;
    std::int64_t longest_ = 0; // samples
};

// How well a mode is struck, or heard, by where: 1 - u^2 (Q16), most of them well.
std::int64_t place(std::uint32_t& rng) noexcept {
    return kUnity - squared(xorshift(rng));
}
// Either way up, by chance.
std::int64_t sign(std::uint32_t& rng) noexcept {
    return (xorshift(rng) & 1) != 0 ? 1 : -1;
}

void render_plate(Samples& out, const Plate& p, std::int64_t longer, std::uint32_t& rng) {
    const std::int64_t gap = 1'000'000 / p.per_khz; // milli-Hz
    const auto level = [&p](std::int64_t mhz) {
        return mhz < p.corner_mhz ? ratio_pow(mhz, p.corner_mhz, p.tilt_low)
                                  : ratio_pow(p.corner_mhz, mhz, p.tilt_high);
    };
    // most_us and the metal's own 1 / (pi x mhz x loss) together: within 5% of most_us, the second
    // being a quarter of a second and more.
    const auto tau_us = [&p, longer](std::int64_t mhz) {
        const std::int64_t t = 318'310'000'000'000LL / (mhz * p.loss_ppb / 1000);
        return std::max<std::int64_t>(300, ((t * p.most_us / (t + p.most_us)) * longer) >> 16);
    };
    Modes modes(out);
    for (std::int64_t f = p.low_mhz; f < kDenseMhz;) {
        const std::int64_t struck = (level(f) * place(rng)) >> 16;
        const std::int64_t heard = (struck * place(rng)) >> 16;
        const std::int64_t own = kUnity * 6 / 10 + xorshift(rng) * 8 / 10; // how long it lasts, x
        const std::int64_t way = sign(rng);
        modes.add(f, (tau_us(f) * own) >> 16, way * ((heard * kStruck) >> 16));
        f += gap * 3 / 10 + ((gap * 14 / 10 * xorshift(rng)) >> 16);
    }
    modes.finish();
    // Over them two bands of noise, each with the energy of the modes there'd be in it, and 12 dB
    // an octave less: a blow is too soft to strike those hard.
    for (const std::int64_t mhz : {std::int64_t{6'300'000}, std::int64_t{10'500'000}}) {
        Resonator band;
        band.set(static_cast<std::int32_t>(mhz), kUnity * 3 / 2);
        const std::int64_t d = decay_of(tau_q8(tau_us(mhz)));
        const std::int64_t count = p.per_khz * (mhz / 1'000'000) * 7 / 10;
        const auto many =
            static_cast<std::int64_t>(isqrt(static_cast<std::uint64_t>(count) << 16u) << 8u); // Q16
        const std::int64_t soft = (level(mhz) * ratio_pow(kDenseMhz, mhz, 2 * kUnity)) >> 16;
        const std::int64_t amp = (soft * many) >> 16;
        std::int64_t env = kQ30;
        for (std::int64_t& x : out) {
            const std::int64_t n = band.band(static_cast<std::int32_t>((noise(rng) * env) >> 30));
            x += (((n * kStruck) >> 15) * amp) >> 16;
            env = (env * d) >> 30;
            if (env < (kQ30 >> 11)) {
                break;
            }
        }
    }
}

// What's left of a plate's ring once its bolts and backing have had the rest: a few close, uneven
// modes, from `low` to `high`.
void render_trace(Samples& out, std::int64_t low, std::int64_t high, std::int64_t tau_us,
                  std::uint32_t& rng) {
    Modes modes(out);
    for (int k = 0; k < kTraceModes; ++k) {
        const std::int64_t f =
            low + (((high - low) * (k * std::int64_t{kUnity} + xorshift(rng)) / kTraceModes) >> 16);
        const std::int64_t amp = ((kUnity / 4 + xorshift(rng) * 3 / 4) * kStruck) >> 16;
        const std::int64_t own = kUnity * 4 / 10 + xorshift(rng) * 9 / 10;
        modes.add(f, (tau_us * own) >> 16, amp);
    }
    modes.finish();
}

// Noise between `low` and `high` (24 dB an octave at the top: a blow lasts a while, so there's
// little over 1 / that in it), dying over `tau_us`.
void render_impact(Samples& out, std::int64_t low, std::int64_t high, std::int64_t tau_us,
                   std::uint32_t& rng) {
    std::array<Svf, 2> top{cut_at(std::min<std::int64_t>(high, 18'000'000)),
                           cut_at(std::min<std::int64_t>(high, 18'000'000))};
    Svf bottom = cut_at(std::max<std::int64_t>(low, 40'000));
    const std::int64_t d = decay_of(tau_q8(tau_us));
    std::int64_t env = kQ30;
    for (std::int64_t& x : out) {
        const auto n = static_cast<std::int32_t>((noise(rng) * env) >> 30);
        x = bottom.high(top[1].low(top[0].low(n)));
        env = (env * d) >> 30;
    }
}

// The airframe's thud: its lowest modes run together, with no one pitch and no glide (a knock that
// fell in pitch was half the cartoon), and its noise under them.
void render_thud(Samples& out, std::int64_t low, std::int64_t high, std::int64_t tau_us,
                 std::uint32_t& rng) {
    constexpr int kModes = 9;
    Modes modes(out);
    for (int k = 0; k < kModes; ++k) {
        // Even by octaves, moved about: low x (high / low)^((k + u) / kModes); the higher, the
        // quieter and the sooner gone.
        const std::int64_t w = (k * std::int64_t{kUnity} + xorshift(rng)) / kModes;
        const std::int64_t f = (low * ratio_pow(high, low, static_cast<std::int32_t>(w))) >> 16;
        const std::int64_t amp = (place(rng) * (kUnity - w / 2)) >> 16;
        const std::int64_t own = kUnity * 7 / 10 + xorshift(rng) * 6 / 10;
        const std::int64_t way = sign(rng);
        modes.add(f, (((tau_us * own) >> 16) * (kUnity - w / 2)) >> 16,
                  way * ((amp * kStruck) >> 16));
    }
    modes.finish();
    Samples body(out.size(), 0);
    render_impact(body, low, high * 3 / 2, tau_us * 6 / 10, rng);
    rise(body, 0, kSampleRate / 1000);
    normalise(out, kPart);
    normalise(body, kPart * 7 / 10);
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] += body[i];
    }
}

// One fragment, splinter or thread: noise band-passed at `mhz` (Q 0.7), rising smoothly over
// kGrainRise and dying over `tau` samples, `amp` high (Q16).
void add_grain(Samples& out, std::int64_t at, std::int32_t mhz, std::int64_t tau, std::int64_t amp,
               std::uint32_t& rng) {
    Resonator band;
    band.set(mhz, kUnity * 7 / 10);
    const std::int64_t d = decay_of(tau * 256);
    std::int64_t env = kQ30;
    const auto count = static_cast<std::int64_t>(out.size()) - at;
    // (the first samples low, so the band-pass's own start is under the rise too)
    for (std::int64_t i = 0; i < std::min<std::int64_t>(count, tau * 7 + kGrainRise); ++i) {
        const std::int64_t up = smooth(std::min<std::int64_t>(kUnity, i * kUnity / kGrainRise));
        const std::int64_t y = band.band(noise(rng));
        out[static_cast<std::size_t>(at + i)] += (((y * env) >> 30) * ((up * amp) >> 16)) >> 16;
        env = (env * d) >> 30;
    }
}

// `count` fragments, splinters or threads: at random from `from` samples in, `mean` later on
// average and thinning out, each at a pitch of its own between the two and about `tau_us` long,
// most of them small and the later the smaller, so they're buried in what made them.
struct Bits {
    int count;
    std::int64_t from;
    std::int64_t mean;
    std::int64_t low_mhz;
    std::int64_t high_mhz;
    std::int64_t tau_us;
};
void render_bits(Samples& out, const Bits& b, std::uint32_t& rng) {
    for (int k = 0; k < b.count; ++k) {
        const std::int64_t u = xorshift(rng);
        const std::int64_t cube = (squared(u) * u) >> 16;
        const std::int64_t at = b.from + ((cube * b.mean * 4) >> 16);
        const std::int64_t mhz =
            b.low_mhz + (((b.high_mhz - b.low_mhz) * squared(xorshift(rng))) >> 16);
        const std::int64_t tau =
            samples_of(b.tau_us / 3) + ((samples_of(b.tau_us * 2) * xorshift(rng)) >> 16);
        const std::int64_t size = xorshift(rng);
        const std::int64_t most = kUnity / 12 + ((squared(size) * size) >> 16) * 11 / 12;
        const std::int64_t amp = (most * squared(kUnity - u * 9 / 10)) >> 16;
        if (at < static_cast<std::int64_t>(out.size())) {
            add_grain(out, at, static_cast<std::int32_t>(mhz), std::max<std::int64_t>(4, tau), amp,
                      rng);
        }
    }
}

// A shell tearing a ragged hole in fabric: broad noise in jerks at random over `ms`, dark ones and
// bright ones each at their own times, so its colour jumps about and never sweeps, as a zip's does.
void render_rip(Samples& out, std::int64_t ms, std::int64_t bright, std::uint32_t& rng) {
    const std::int64_t length = ms * kSampleRate / 1000;
    const std::int64_t down = decay_of(length * 256 / 3); // the whole's
    struct Side {
        std::int64_t low_mhz;
        std::int64_t high_mhz;
    };
    for (const Side side : {Side{280'000, 1'500'000}, Side{1'100'000, 4'000'000}}) {
        std::array<Svf, 2> top{cut_at((side.high_mhz * bright) >> 16),
                               cut_at((side.high_mhz * bright) >> 16)};
        Svf bottom = cut_at(side.low_mhz);
        std::int64_t next = 0;    // the next jerk
        std::int64_t goal = 0;    // this one's height, Q30: it rises to it, then falls
        std::int64_t now = 0;     // where it is
        std::int64_t fall = kQ30; // its fall
        std::int64_t whole = kQ30;
        for (std::size_t i = 0; i < out.size(); ++i) {
            if (static_cast<std::int64_t>(i) >= next) {
                // 1.2-14 ms on, most of them soon.
                next = static_cast<std::int64_t>(i) + 60 + ((squared(xorshift(rng)) * 620) >> 16);
                goal = std::max(now, (kUnity / 8 + squared(xorshift(rng)) * 7 / 8) << 14);
                fall =
                    decay_of((samples_of(700) + ((samples_of(5'000) * xorshift(rng)) >> 16)) * 256);
            }
            if (now < goal) {
                now += (goal - now) / 12 + 1;
                if (goal - now < (goal >> 5)) {
                    goal = 0;
                }
            } else {
                now = (now * fall) >> 30;
            }
            const std::int64_t env = (whole * (now + (kQ30 >> 5))) >> 30;
            whole = (whole * down) >> 30;
            const std::int64_t n = bottom.high(top[1].low(top[0].low(noise(rng))));
            out[i] += (n * (env >> 14)) >> 16;
        }
    }
}

// Solid shot's crash: structure going a piece at a time, noise from 110 Hz to 2.2 kHz in lumps at
// random heights, dying over `tau_us`.
void render_crash(Samples& out, std::int64_t tau_us, std::uint32_t& rng) {
    Svf top = cut_at(2'200'000);
    Svf bottom = cut_at(110'000);
    const std::int64_t d = decay_of(tau_q8(tau_us));
    std::int64_t env = kQ30;
    std::int64_t piece = 0; // samples of this one left
    std::int64_t height = kUnity;
    std::int64_t now = kUnity;
    for (std::int64_t& x : out) {
        if (piece-- == 0) {
            piece = samples_of(2'000) + ((samples_of(22'000) * squared(xorshift(rng))) >> 16);
            height = kUnity / 8 + squared(xorshift(rng)) * 7 / 8;
        }
        now += (height - now) >> 6; // (glides there over about 1.3 ms)
        const std::int64_t n = (noise(rng) * env) >> 30;
        x = bottom.high(top.low(static_cast<std::int32_t>((n * now) >> 16)));
        env = (env * d) >> 30;
    }
}

// A shell's burst (core/shot_parts.hpp's report, sized by its charge), the same whatever it
// strikes.
Samples burst_of(Calibre c, int k) {
    const HitRound& round = hit_round(c);
    if (round.filler_dg == 0) {
        return {};
    }
    const std::int64_t charge = scale_of(round.burst_j());
    Samples burst(static_cast<std::size_t>(samples_of((kBurstUs * charge * 7) >> 16)) + 1, 0);
    render_report(burst, 0, static_cast<std::int32_t>(kRefCentreMhz * kUnity / charge), charge,
                  seed_of(0x6275727374ull ^ (static_cast<std::uint64_t>(c) << 40u) ^
                          (static_cast<std::uint64_t>(k) << 48u)));
    return burst;
}

// One hit, `burst` its shell's (burst_of; empty for a round with no explosive).
std::vector<std::int16_t> hit_of(Calibre c, HitSurface surface, int variant,
                                 std::int32_t level_spread, const Samples& burst) {
    const auto si = static_cast<std::size_t>(surface);
    if (si >= kSurface.size()) {
        return {};
    }
    const HitRound& round = hit_round(c);
    const Surface& s = kSurface[si];
    const Character& own = kCharacter[static_cast<std::size_t>(variant)];
    const auto count = static_cast<std::size_t>(hit_table_ms(c, surface)) *
                       static_cast<std::size_t>(kSampleRate / 1000);
    const bool cannon = c != Calibre::Rifle && c != Calibre::Heavy;
    // Its noise, and everything that's by chance, its own.
    std::uint32_t rng = seed_of(0x7265616cull ^ (static_cast<std::uint64_t>(c) << 32u) ^
                                (static_cast<std::uint64_t>(si) << 40u) ^
                                (static_cast<std::uint64_t>(variant) << 48u));
    const auto about = [&rng](std::int64_t permille) { // x 0.92-1.08, Q16
        return permille * kUnity / 1000 * (920 + (160 * xorshift(rng) >> 16)) / 1000;
    };
    const std::int64_t bright = about(own.bright_permille);
    const std::int64_t longer = about(own.long_permille);
    // The blow's scale (and to the powers the parts go by), and the whole's, its burst's with it.
    const std::int64_t blow = scale_of(round.blow_j());
    const std::int64_t blow_13 = pow_q16(blow, kUnity / 3);
    const std::int64_t blow_23 = pow_q16(blow, kUnity * 2 / 3);
    const std::int64_t size_13 = pow_q16(scale_of(round.energy_j()), kUnity / 3);
    Samples out(count, 0);
    // One part at a time, silent, long enough for what dies over `tau_us` to be gone (60 dB down).
    Samples part;
    const auto fresh = [&](std::int64_t tau_us) {
        part.assign(std::min(count, static_cast<std::size_t>(samples_of(tau_us * 7)) + 1), 0);
    };
    const auto whole = [&]() { part.assign(count, 0); };

    // The impact.
    const std::int64_t impact_us = (((s.impact.tau_us * blow_23) >> 16) * longer) >> 16;
    fresh(impact_us);
    render_impact(part, s.impact.low_mhz * bright / blow_23, s.impact.high_mhz * bright / blow_23,
                  impact_us, rng);
    add(out, part, s.impact.cdb + own.impact_cdb);
    // The thud under it.
    const std::int64_t thud_us = (((s.thud.tau_us * size_13) >> 16) * longer) >> 16;
    fresh(thud_us);
    render_thud(part,
                std::max<std::int64_t>(38'000, s.thud.low_mhz * std::int64_t{kUnity} / blow_13),
                s.thud.high_mhz * std::int64_t{kUnity} / blow_13, thud_us, rng);
    add(out, part, s.thud.cdb + own.thud_cdb + (cannon ? 100 : 0));
    // The plate it struck.
    Plate plate = s.plate;
    plate.low_mhz = static_cast<std::int32_t>(plate.low_mhz * std::int64_t{kUnity} / size_13);
    plate.corner_mhz = static_cast<std::int32_t>(plate.corner_mhz * bright / blow_13);
    whole();
    render_plate(part, plate, (longer * size_13) >> 16, rng);
    add(out, part, s.plate_cdb);
    // The surface's own.
    if (surface == HitSurface::Armour) {
        whole();
        render_trace(part, kTraceLowMhz * bright / size_13,
                     kTraceHighMhz * std::min<std::int64_t>(bright, kUnity * 5 / 4) / size_13,
                     (kTraceUs * longer) >> 16, rng);
        add(out, part, kTraceCdb + own.trace_cdb);
    } else if (surface == HitSurface::Fabric && cannon) {
        whole();
        render_rip(part, round.rip_ms, bright, rng);
        add(out, part, 200);
    } else if (surface == HitSurface::Fabric) {
        whole();
        render_bits(part, {7, samples_of(1'500), samples_of(9'000), 600'000, 2'700'000, 600},
                    rng); // threads
        add(out, part, -900);
    } else if (surface == HitSurface::Wood) {
        whole();
        const std::int64_t mean = samples_of(cannon ? 14'000 : 8'000);
        render_bits(part, {cannon ? 45 : 12, samples_of(1'000), mean, 500'000, 2'300'000, 800},
                    rng);
        add(out, part, cannon ? -300 : -500);
    }
    // A shell's burst and its fragments, or solid shot's crash and its debris.
    if (round.filler_dg > 0) {
        const std::int64_t charge = scale_of(round.burst_j());
        part.assign(burst.begin(),
                    burst.begin() + static_cast<std::ptrdiff_t>(std::min(count, burst.size())));
        // Over the impact by the half spread of its energy against the blow's, and 3 dB. In dB:
        // half of 10 log10 of the energies' ratio, as a gain sqrt(sqrt(ratio)).
        const std::int64_t over = ratio_pow(round.burst_j(), round.blow_j(), kUnity / 4);
        add_at(out, part, (gain_of_cdb(300 + own.burst_cdb) * over) >> 16);
        whole();
        render_bits(
            part,
            {40, samples_of(1'500), (samples_of(9'000) * charge) >> 16, 700'000, 3'600'000, 450},
            rng);
        add(out, part, -800 - own.burst_cdb / 2);
    }
    if (round.solid) {
        const std::int64_t crash_us = (36'000 * blow_13) >> 16;
        fresh(crash_us);
        render_crash(part, crash_us, rng);
        add(out, part, 200);
        whole();
        render_bits(part, {40, samples_of(6'000), samples_of(40'000), 400'000, 3'200'000, 900},
                    rng);
        add(out, part, -900);
    }

    // To its level, the round's energy and its burst's, at the spread, over a rifle round's, its
    // peaks eased; up from nothing over 0.6 ms x s (decided 45) and away to nothing over the
    // table's last eighth; and what that took from its level given back.
    const std::int32_t spread = std::clamp(level_spread, 0, 2 * kUnity) / 2;
    const std::int64_t level =
        ratio_pow(round.energy_j(), hit_round(Calibre::Rifle).energy_j(), spread);
    const std::int64_t loud = (((kHitLevel * level) >> 16) * gain_of_cdb(own.cdb)) >> 16;
    const auto to_level = [&]() {
        normalise(out, loud);
        ease(out, (loud * kCrest) >> 16);
    };
    to_level();
    rise(out, 0, rise_samples(blow) * 3 / 2);
    fade_out(out, count / 8);
    to_level();
    normalise(out, loud);
    std::vector<std::int16_t> samples(count);
    std::transform(out.begin(), out.end(), samples.begin(),
                   [](std::int64_t x) { return saturate16(x); });
    return samples;
}

} // namespace
const char* surface_word(HitSurface s) noexcept {
    switch (s) {
    case HitSurface::Fabric:
        return "fabric";
    case HitSurface::Metal:
        return "metal";
    case HitSurface::Engine:
        return "engine";
    case HitSurface::Armour:
        return "armour";
    case HitSurface::Wood:
        return "wood";
    }
    return "?";
}

bool parse_surface(std::string_view word, HitSurface& out) noexcept {
    for (int s = 0; s < kHitSurfaces; ++s) {
        if (word == surface_word(static_cast<HitSurface>(s))) {
            out = static_cast<HitSurface>(s);
            return true;
        }
    }
    return false;
}

const HitRound& hit_round(Calibre c) noexcept {
    const auto i = static_cast<std::size_t>(c);
    return kRounds[i < kRounds.size() ? i : 0];
}

int hit_table_ms(Calibre c, HitSurface s) noexcept {
    const auto i = static_cast<std::size_t>(c);
    const auto k = static_cast<std::size_t>(s);
    return i < kTableMs.size() && k < kTableMs[i].size() ? kTableMs[i][k] : 0;
}

std::vector<std::int16_t> build_hit(Calibre c, HitSurface surface, int variant,
                                    std::int32_t level_spread) {
    const int v = std::clamp(variant, 0, kHitVariants - 1);
    return hit_of(c, surface, v, level_spread, burst_of(c, v % kBursts));
}

HitTables build_hit_tables(std::int32_t level_spread) {
    HitTables t;
    t.level_spread = level_spread;
    std::int32_t at = 0;
    for (int c = 0; c < kCalibres; ++c) {
        for (int s = 0; s < kHitSurfaces; ++s) {
            for (int v = 0; v < kHitVariants; ++v) {
                const int ms = hit_table_ms(static_cast<Calibre>(c), static_cast<HitSurface>(s));
                t.sounds.push_back({at, ms * (kSampleRate / 1000)});
                at += t.sounds.back().length;
            }
        }
    }
    t.samples.resize(static_cast<std::size_t>(at));
    const auto build = [&t, level_spread](int c) {
        std::array<Samples, kBursts> bursts;
        for (int k = 0; k < kBursts; ++k) {
            bursts[static_cast<std::size_t>(k)] = burst_of(static_cast<Calibre>(c), k);
        }
        for (int s = 0; s < kHitSurfaces; ++s) {
            for (int v = 0; v < kHitVariants; ++v) {
                const std::vector<std::int16_t> hit =
                    hit_of(static_cast<Calibre>(c), static_cast<HitSurface>(s), v, level_spread,
                           bursts[static_cast<std::size_t>(v % kBursts)]);
                std::copy(hit.begin(), hit.end(), t.samples.begin() + t.find(c, s, v)->from);
            }
        }
    };
    // Each calibre on a thread of its own (or here, if there's none to be had): they share nothing.
    std::array<std::future<void>, kCalibres> built;
    for (int c = 0; c < kCalibres; ++c) {
        built[static_cast<std::size_t>(c)] = std::async(build, c);
    }
    for (std::future<void>& b : built) {
        b.get();
    }
    return t;
}

} // namespace wof
