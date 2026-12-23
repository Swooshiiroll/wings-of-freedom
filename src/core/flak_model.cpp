#include "core/flak_model.hpp"

#include <algorithm>
#include <future>

#include "core/blast_model.hpp"
#include "core/blast_parts.hpp"
#include "core/engine_model.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

using namespace shot;

// design/sound_blasts.md, The flak shells, has where each comes from.
constexpr std::array<FlakShellSpec, kFlakShells> kShells{{
    {76'200, 390, 5'800, 853'000}, // US 3-inch M3: the M42's 0.86 lb of TNT, 12.8 lb at 2,800 ft/s
    {88'000, 860, 9'200, 820'000}, // 8.8 cm Flak 18: the L/4.5's 0.86 kg of amatol
    {76'200, 500, 7'300, 610'000}, // UK 3-inch 20 cwt: about 0.5 kg (est.), 16 lb at 2,000 ft/s
    {75'000, 385, 6'500, 720'000}, // Japan's 75 mm Type 88: the Type 90's 0.385 kg
}};
// What the levels are against: the 8.8 cm's.
constexpr const FlakShellSpec& kRef = kShells[1];
// Its level: the blasts' (its loudest 125 ms at this RMS, -16 dBFS), so a burst is as loud as a 500
// lb bomb's blast as far off, and its peaks at most this over it (11 dB: a harder bang than a
// bomb's 10), eased round.
constexpr std::int64_t kRefLevel = 5'190;
constexpr std::int64_t kBurstCrest = kUnity * 355 / 100;
constexpr std::int64_t kFireCrest = kUnity * 316 / 100;
constexpr std::size_t kFast = kBlastRate / 8;
constexpr int kEaseReach = kBlastRate / 250;

struct Character {
    std::int32_t cdb;             // its level, hundredths of a dB
    std::int32_t bright_permille; // its layers' tops, x
    std::int32_t long_permille;   // how long they last, x
    std::int32_t bang_cdb;        // and each layer's level against the plain one's
    std::int32_t whump_cdb;
    std::int32_t tail_cdb;
};
constexpr std::array<Character, kBurstVariants> kBursts{{{0, 1000, 1000, 0, 0, 0},
                                                         {40, 800, 1100, -350, 200, 50},
                                                         {-30, 1130, 850, 150, -150, -200},
                                                         {-20, 920, 1150, -150, 50, 300},
                                                         {20, 1080, 930, 100, 100, -350}}};
constexpr std::array<Character, kFlakFireVariants> kFires{
    {{0, 1000, 1000, 0, 0, 0}, {30, 860, 1120, 0, 150, 100}, {-30, 1120, 880, 0, -150, -150}}};

// A charge's cube root (1 for 1 kg of TNT), Q16; and the blasts' pitch (milli-Hz) and length (us)
// by it (core/blast_model.cpp, pitch_of and length_us).
std::int64_t charge_scale(std::int64_t grams) noexcept {
    return ratio_pow(grams, 1'000, kUnity / 3);
}
std::int64_t pitch_of(std::int64_t scale) noexcept {
    return (45'000 * ratio_pow(10 * kUnity, scale, kUnity * 543 / 1000)) >> 16;
}
int length_of(std::int64_t grams) noexcept {
    return static_cast<int>(at_rate(100'000 + ((550'000 * charge_scale(grams)) >> 16)));
}

int held(int shell) noexcept {
    return std::clamp(shell, 0, kFlakShells - 1);
}

std::int64_t by(std::int64_t us, std::int64_t x) noexcept {
    return (us * x) >> 16;
}

// To its level, its peaks eased, up from nothing and away to nothing.
std::vector<std::int16_t> finished(Samples& out, std::int64_t level, std::int64_t crest,
                                   std::int64_t rise_us) {
    to_level(out, level, kFast);
    ease(out, (level * crest) >> 16, kEaseReach);
    rise(out, 0, at_rate(rise_us));
    fade_out(out, out.size() / 5);
    to_level(out, level, kFast);
    const std::int64_t top = peak_of(out);
    constexpr std::int64_t kFull = 32'000;
    std::vector<std::int16_t> samples(out.size());
    std::transform(out.begin(), out.end(), samples.begin(),
                   [top](std::int64_t x) { return saturate16(top > kFull ? x * kFull / top : x); });
    samples.back() = 0;
    return samples;
}

std::int64_t level_of(std::int64_t mine, std::int64_t reference, std::int32_t level_spread,
                      std::int32_t cdb) noexcept {
    const std::int32_t spread = std::clamp(level_spread, 0, 2 * kUnity) / 2;
    return (((kRefLevel * ratio_pow(mine, reference, spread)) >> 16) * gain_of_cdb(cdb)) >> 16;
}

} // namespace

const FlakShellSpec& flak_shell(int shell) noexcept {
    return kShells[static_cast<std::size_t>(held(shell))];
}

int flak_shell_of(Nation n) noexcept {
    return n == Nation::Germany ? 1 : n == Nation::UK ? 2 : n == Nation::Japan ? 3 : 0;
}

std::int32_t flak_muzzle_g(const FlakShellSpec& s) noexcept {
    // Half its weight by its speed squared, at 4,184 J a gram.
    const std::int64_t m_s = s.muzzle_mm_s / 1000;
    return static_cast<std::int32_t>(std::int64_t{s.shell_g} * m_s * m_s / 2 / 1000 / 4'184);
}

int flak_burst_length(int shell) noexcept {
    return length_of(flak_shell(shell).burst_g);
}

int flak_fire_length(int shell) noexcept {
    return length_of(flak_muzzle_g(flak_shell(shell)));
}

float flak_burst_level(int shell, std::int32_t level_spread) noexcept {
    return static_cast<float>(ratio_pow(flak_shell(shell).burst_g, kRef.burst_g,
                                        std::clamp(level_spread, 0, 2 * kUnity) / 2)) /
           static_cast<float>(kUnity);
}

float flak_fire_level(int shell, std::int32_t level_spread) noexcept {
    return static_cast<float>(ratio_pow(flak_muzzle_g(flak_shell(shell)), flak_muzzle_g(kRef),
                                        std::clamp(level_spread, 0, 2 * kUnity) / 2)) /
           static_cast<float>(kUnity);
}

std::vector<std::int16_t> build_flak_burst(int shell, int variant, std::int32_t level_spread) {
    const FlakShellSpec& spec = flak_shell(shell);
    const int v = std::clamp(variant, 0, kBurstVariants - 1);
    const Character& own = kBursts[static_cast<std::size_t>(v)];
    std::uint32_t rng = seed_of(0x666c616bull ^ (static_cast<std::uint64_t>(held(shell)) << 40u) ^
                                (static_cast<std::uint64_t>(v) << 48u));
    const std::int64_t s = charge_scale(spec.burst_g);
    const std::int64_t root = pow_q16(s, kUnity / 2);
    const std::int64_t f = pitch_of(s);
    // (a thicker case, and what it's torn into, is duller: 1 for a 76 mm's)
    const std::int64_t case_q16 = ratio_pow(76'200, spec.calibre_um, kUnity / 2);
    const auto lasts = [&own](std::int64_t us) { return us * own.long_permille / 1000; };
    const auto bright = [&own, case_q16](std::int64_t mhz) {
        return (mhz * own.bright_permille / 1000 * case_q16) >> 16;
    };
    Samples out(static_cast<std::size_t>(flak_burst_length(shell)), 0);

    // The bang: the shock wave, and the case tearing in it.
    add_layer(out, {600'000, bright(3'900'000), 700, lasts(by(9'500, root))}, -200 + own.bang_cdb,
              rng);
    add_layer(out, {900'000, bright(2'700'000), 1'000, lasts(by(22'000, root))},
              -750 + own.bang_cdb, rng);
    // The whump, a little behind it.
    add_push(out, f * 7 / 10, 1'800, 500 + own.whump_cdb);
    add_layer(out, {f * 3 / 10, f * 23 / 10, by(9'000, root), lasts(by(60'000, root))},
              150 + own.whump_cdb, rng);
    add_layer(out, {110'000, bright(620'000), by(5'000, root), lasts(by(50'000, root))},
              -150 + own.whump_cdb, rng);
    add_layer(out, {350'000, bright(1'500'000), 2'500, lasts(by(36'000, root))},
              -600 + own.whump_cdb / 2, rng);
    // The last of it.
    add_layer(out, {f * 4 / 10, 420'000, by(35'000, root), lasts(by(80'000, root))},
              -700 + own.tail_cdb, rng);
    add_layer(out, {300'000, bright(1'300'000), by(35'000, root), lasts(by(62'000, root))},
              -1500 + own.tail_cdb, rng);
    return finished(out, level_of(spec.burst_g, kRef.burst_g, level_spread, own.cdb), kBurstCrest,
                    500);
}

std::vector<std::int16_t> build_flak_fire(int shell, int variant, std::int32_t level_spread) {
    const FlakShellSpec& spec = flak_shell(shell);
    const int v = std::clamp(variant, 0, kFlakFireVariants - 1);
    const Character& own = kFires[static_cast<std::size_t>(v)];
    std::uint32_t rng =
        seed_of(0x666c616b67756eull ^ (static_cast<std::uint64_t>(held(shell)) << 40u) ^
                (static_cast<std::uint64_t>(v) << 48u));
    const std::int64_t grams = flak_muzzle_g(spec);
    const std::int64_t s = charge_scale(grams);
    const std::int64_t root = pow_q16(s, kUnity / 2);
    // (a barrel empties slower than a shell bursts, so it's a good deal lower)
    const std::int64_t f = pitch_of(s) * 58 / 100;
    const auto lasts = [&own](std::int64_t us) { return us * own.long_permille / 1000; };
    const auto bright = [&own](std::int64_t mhz) { return mhz * own.bright_permille / 1000; };
    Samples out(static_cast<std::size_t>(flak_fire_length(shell)), 0);
    add_push(out, f, 4'000, 400 + own.whump_cdb);
    add_layer(out, {f * 4 / 10, f * 28 / 10, by(8'000, root), lasts(by(55'000, root))},
              200 + own.whump_cdb, rng);
    add_layer(out, {120'000, bright(420'000), by(7'000, root), lasts(by(40'000, root))}, -350, rng);
    add_layer(out, {f * 6 / 10, 260'000, by(40'000, root), lasts(by(75'000, root))},
              -800 + own.tail_cdb, rng);
    return finished(out, level_of(grams, flak_muzzle_g(kRef), level_spread, own.cdb), kFireCrest,
                    3'000);
}

FlakTables build_flak_tables(std::int32_t level_spread) {
    FlakTables t;
    std::int32_t at = 0;
    const auto room = [&t, &at](int variants, int length) {
        for (int v = 0; v < variants; ++v) {
            t.sounds.push_back({at, length});
            at += length;
        }
    };
    for (int s = 0; s < kFlakShells; ++s) {
        room(kBurstVariants, flak_burst_length(s));
    }
    for (int s = 0; s < kFlakShells; ++s) {
        room(kFlakFireVariants, flak_fire_length(s));
    }
    t.samples.resize(static_cast<std::size_t>(at));
    const auto put = [&t](const FlakTables::Sound& to, const std::vector<std::int16_t>& made) {
        std::copy(made.begin(), made.end(), t.samples.begin() + to.from);
    };
    // Each on a thread of its own (or here, if there's none to be had): they share nothing.
    std::vector<std::future<void>> built;
    for (int s = 0; s < kFlakShells; ++s) {
        for (int v = 0; v < kBurstVariants; ++v) {
            built.push_back(std::async([&t, &put, s, v, level_spread] {
                put(*t.burst(s, v), build_flak_burst(s, v, level_spread));
            }));
        }
        for (int v = 0; v < kFlakFireVariants; ++v) {
            built.push_back(std::async([&t, &put, s, v, level_spread] {
                put(*t.fire(s, v), build_flak_fire(s, v, level_spread));
            }));
        }
    }
    for (std::future<void>& b : built) {
        b.get();
    }
    return t;
}

} // namespace wof
