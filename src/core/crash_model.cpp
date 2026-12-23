#include "core/crash_model.hpp"

#include <algorithm>
#include <future>

#include "core/blast_parts.hpp"
#include "core/engine_model.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

using namespace shot;

// Each layer's table, us.
constexpr std::int64_t layer_us(CrashLayer l) noexcept {
    switch (l) {
    case CrashLayer::Thud:
        return 700'000;
    case CrashLayer::Slam:
        return 1'000'000;
    case CrashLayer::Tear:
        return 1'500'000;
    case CrashLayer::Slide:
        return 3'300'000;
    case CrashLayer::Bits:
        return 1'300'000;
    case CrashLayer::Fuel:
        return 2'600'000;
    case CrashLayer::Crunch:
        return 800'000;
    }
    return 0;
}

// Every layer's loudest 50 ms, RMS in sample units (-15 dBFS): the plans set what each plays at.
constexpr std::int64_t kLayerLevel = 5'827;
// And no layer peaks past this over it (11 dB), eased round its peaks.
constexpr std::int64_t kLayerCrest = kUnity * 355 / 100;

// Things breaking: `count` small, broad bursts at random, thickest at `from` and thinning over
// `spread_us`, each of its own pitch (evenly by octaves between `low` and `high`), size (many
// small, few big, the bright ones small) and length. Noise through a band an octave and more wide:
// a crack or a crunch, never a clink.
struct Breaking {
    int count;
    std::int64_t from_us;
    std::int64_t spread_us;
    std::int64_t low_mhz;
    std::int64_t high_mhz;
    std::int64_t short_us; // each dies away over this, 1/e,
    std::int64_t long_us;  // up to this, the low ones longest
    std::int64_t rise_us;
    bool even = false;                  // as thick all the way
    std::int64_t dull = kUnity * 4 / 5; // how much smaller the brightest are than the lowest
};
void add_breaking(Samples& out, const Breaking& b, std::int32_t cdb, std::uint32_t& rng) {
    Samples part(out.size(), 0);
    const std::int64_t up = std::max<std::int64_t>(2, at_rate(b.rise_us));
    for (int k = 0; k < b.count; ++k) {
        const std::int64_t u = xorshift(rng);
        const std::int64_t late = b.even ? u : (squared(u) + squared(squared(u))) / 2;
        const std::int64_t at = at_rate(b.from_us) + ((at_rate(b.spread_us) * late) >> 16);
        const std::int64_t pitch = xorshift(rng);
        const std::int64_t mhz =
            (b.low_mhz * ratio_pow(b.high_mhz, b.low_mhz, static_cast<std::int32_t>(pitch))) >> 16;
        const std::int64_t tau =
            at_rate(b.long_us) - ((at_rate(b.long_us - b.short_us) * pitch) >> 16);
        // (cubed: a few big ones among many small; and smaller as they thin out)
        const std::int64_t r = xorshift(rng);
        const std::int64_t size =
            (kUnity / 12 + ((squared(r) * r) >> 16)) * (kUnity - (b.even ? 0 : late * 3 / 5)) >> 16;
        const std::int64_t big = (size * (kUnity - ((b.dull * pitch) >> 16))) >> 16;
        const std::int64_t n =
            std::min<std::int64_t>(static_cast<std::int64_t>(out.size()) - at, up + tau * 7);
        if (n <= up) {
            continue;
        }
        Resonator band;
        band.set(static_cast<std::int32_t>(mhz * (kSampleRate / kLayerRate)), kUnity * 7 / 10);
        const std::int64_t d = decay_of(tau * 256);
        std::int64_t env = kQ30;
        for (std::int64_t i = 0; i < n; ++i) {
            const std::int64_t w = i < up ? smooth(i * kUnity / up) : kUnity;
            const std::int64_t y = band.band(noise(rng));
            part[static_cast<std::size_t>(at + i)] += (((y * env) >> 30) * ((w * big) >> 16)) >> 16;
            if (i >= up) {
                env = (env * d) >> 30;
            }
        }
    }
    to_level(part, (kPart * gain_of_cdb(cdb)) >> 16, at_rate(50'000));
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] += part[i];
    }
}

// A layer that holds on: noise between two pitches for its whole table, in lumps, as add_layer's.
void add_scrape(Samples& out, std::int64_t low, std::int64_t high, std::int64_t lump_us,
                std::int64_t floor, std::int32_t cdb, std::uint32_t& rng) {
    add_layer(out, {low, high, 30'000, 60'000'000, lump_us, floor}, cdb, rng);
}

// The whole of it rising and falling, unevenly: a height between `floor` and full about every
// `every_us`, gliding from one to the next.
void heave(Samples& out, std::int64_t every_us, std::int64_t floor, std::uint32_t& rng) {
    std::int64_t was = kUnity;
    std::size_t at = 0;
    while (at < out.size()) {
        const std::int64_t n = at_rate(every_us) / 2 + ((at_rate(every_us) * xorshift(rng)) >> 16);
        const std::int64_t to = floor + (((kUnity - floor) * xorshift(rng)) >> 16);
        for (std::int64_t i = 0; i < n && at < out.size(); ++i, ++at) {
            const std::int64_t now = was + (((to - was) * smooth(i * kUnity / n)) >> 16);
            out[at] = (out[at] * now) >> 16;
        }
        was = to;
    }
}

// ---- The layers ----

void thud(Samples& out, std::uint32_t& rng) {
    add_push(out, 58'000, 3'000, 300);
    add_layer(out, {38'000, 150'000, 5'000, 85'000}, 0, rng);
    add_layer(out, {110'000, 420'000, 4'000, 60'000}, -350, rng);
    add_layer(out, {300'000, 1'500'000, 3'000, 40'000}, -1100, rng); // dirt thrown up
    add_earth(out, 26, at_rate(110'000), at_rate(190'000), 1'500'000, -1700, rng);
}

void slam(Samples& out, CrashStuff s, std::uint32_t& rng) {
    // (its engine is metal whatever the rest is)
    add_layer(out, {80'000, 380'000, 3'000, 60'000}, s == CrashStuff::Metal ? -50 : -150, rng);
    add_breaking(out, {10, 0, 170'000, 150'000, 800'000, 14'000, 45'000, 1'200}, -350, rng);
    switch (s) {
    case CrashStuff::Metal: // crumpling: dense, dull to bright, a long way down
        add_breaking(out, {170, 0, 640'000, 150'000, 2'800'000, 3'000, 34'000, 900}, 0, rng);
        add_layer(out, {230'000, 1'100'000, 2'500, 150'000, 11'000, kUnity / 5}, -350, rng);
        add_layer(out, {900'000, 3'200'000, 2'500, 90'000, 7'000, kUnity / 6}, -1250, rng);
        break;
    case CrashStuff::Fabric: // tubes snapping, few and hard, and cloth going
        add_breaking(out, {56, 0, 540'000, 230'000, 1'900'000, 4'000, 20'000, 1'400}, -100, rng);
        add_layer(out, {900'000, 4'000'000, 4'000, 90'000, 6'000, kUnity / 8}, -1250, rng);
        break;
    case CrashStuff::Wood: // splintering: a crowd of short, bright cracks over a boxy body
        add_breaking(out, {230, 0, 560'000, 420'000, 4'800'000, 1'500, 12'000, 700}, -100, rng);
        add_layer(out, {200'000, 720'000, 2'500, 65'000}, -250, rng);
        break;
    }
}

void tear(Samples& out, CrashStuff s, std::uint32_t& rng) {
    switch (s) {
    case CrashStuff::Metal: // rending: rough and broad, catching and letting go
        add_layer(out, {170'000, 1'000'000, 45'000, 360'000, 26'000, kUnity / 7}, 0, rng);
        add_layer(out, {700'000, 3'000'000, 60'000, 280'000, 14'000, kUnity / 10}, -950, rng);
        add_breaking(out, {110, 20'000, 1'200'000, 150'000, 2'600'000, 4'000, 36'000, 1'000}, -100,
                     rng);
        break;
    case CrashStuff::Fabric: // ripping, high and dry, and a tube or two
        add_layer(out, {600'000, 3'800'000, 30'000, 300'000, 9'000, kUnity / 9}, -550, rng);
        add_layer(out, {190'000, 800'000, 30'000, 280'000, 30'000, kUnity / 6}, -250, rng);
        add_breaking(out, {44, 0, 1'150'000, 220'000, 1'600'000, 5'000, 22'000, 1'600}, -100, rng);
        break;
    case CrashStuff::Wood: // cracking along
        add_breaking(out, {190, 0, 1'200'000, 380'000, 4'400'000, 1'500, 14'000, 700}, 0, rng);
        add_layer(out, {200'000, 900'000, 25'000, 300'000, 18'000, kUnity / 8}, -450, rng);
        break;
    }
}

void slide(Samples& out, CrashStuff s, std::uint32_t& rng) {
    // The ground under it, whatever it is: a rumble, and earth ploughed aside.
    add_scrape(out, 50'000, 210'000, 70'000, kUnity / 3, -300, rng);
    add_scrape(out, 170'000, 800'000, 45'000, kUnity / 4, -250, rng);
    switch (s) {
    case CrashStuff::Metal:
        add_scrape(out, 550'000, 2'600'000, 28'000, kUnity / 5, -900, rng);
        add_breaking(out, {160, 0, 3'100'000, 170'000, 2'600'000, 4'000, 34'000, 1'000, true}, -350,
                     rng);
        break;
    case CrashStuff::Fabric:
        add_scrape(out, 700'000, 3'600'000, 14'000, kUnity / 8, -1200, rng);
        add_breaking(out, {80, 0, 3'100'000, 240'000, 2'000'000, 3'000, 24'000, 1'000, true}, -500,
                     rng);
        break;
    case CrashStuff::Wood:
        add_scrape(out, 450'000, 2'600'000, 22'000, kUnity / 6, -950, rng);
        add_breaking(out, {260, 0, 3'100'000, 400'000, 4'200'000, 1'500, 13'000, 800, true}, -300,
                     rng);
        break;
    }
    // It catches and skips along: never one steady scrape.
    heave(out, 210'000, kUnity * 3 / 10, rng);
}

void bits(Samples& out, CrashStuff s, std::uint32_t& rng) {
    // Pieces landing: each a soft knock on the ground, with its own stuff over it.
    add_breaking(out, {18, 0, 1'050'000, 110'000, 460'000, 12'000, 36'000, 1'800, true}, -150, rng);
    switch (s) {
    case CrashStuff::Metal:
        add_breaking(out, {48, 0, 1'100'000, 230'000, 2'700'000, 3'000, 26'000, 1'000, true}, 0,
                     rng);
        break;
    case CrashStuff::Fabric:
        add_breaking(out, {34, 0, 1'100'000, 220'000, 1'500'000, 5'000, 20'000, 1'500, true}, -200,
                     rng);
        break;
    case CrashStuff::Wood:
        add_breaking(out, {64, 0, 1'100'000, 420'000, 4'000'000, 1'500, 12'000, 800, true}, 0, rng);
        break;
    }
}

void fuel(Samples& out, std::uint32_t& rng) {
    // Up over a tenth of a second and rolling away: nothing sharp anywhere in it.
    add_layer(out, {36'000, 170'000, 90'000, 330'000, 90'000, kUnity / 3}, 0, rng);
    add_layer(out, {90'000, 330'000, 110'000, 300'000, 70'000, kUnity / 3}, -250, rng);
    add_layer(out, {240'000, 1'000'000, 130'000, 280'000, 50'000, kUnity / 4}, -1250, rng);
    add_layer(out, {700'000, 2'600'000, 150'000, 260'000, 40'000, kUnity / 4}, -2300, rng);
}

void crunch(Samples& out, CrashStuff s, std::uint32_t& rng) {
    // Two airframes meeting: a hard blow, no ground, and it all giving way at once.
    add_push(out, 95'000, 2'500, -100);
    add_layer(out, {80'000, 380'000, 3'000, 75'000}, 50, rng);
    add_breaking(out, {18, 0, 280'000, 140'000, 700'000, 12'000, 42'000, 1'300}, -150, rng);
    switch (s) {
    case CrashStuff::Metal:
        add_breaking(out, {150, 0, 500'000, 170'000, 2'800'000, 3'000, 32'000, 900}, 0, rng);
        add_layer(out, {250'000, 1'200'000, 3'000, 120'000, 10'000, kUnity / 6}, -400, rng);
        break;
    case CrashStuff::Fabric:
        add_breaking(out, {56, 0, 460'000, 230'000, 1'900'000, 4'000, 20'000, 1'400}, -50, rng);
        add_layer(out, {800'000, 3'800'000, 5'000, 80'000, 6'000, kUnity / 8}, -1200, rng);
        break;
    case CrashStuff::Wood:
        add_breaking(out, {210, 0, 480'000, 420'000, 4'600'000, 1'500, 12'000, 700}, 0, rng);
        add_layer(out, {200'000, 750'000, 3'000, 70'000}, -300, rng);
        break;
    }
}

} // namespace

const char* stuff_word(CrashStuff s) noexcept {
    switch (s) {
    case CrashStuff::Metal:
        return "metal";
    case CrashStuff::Fabric:
        return "fabric";
    case CrashStuff::Wood:
        return "wood";
    }
    return "metal";
}

int CrashTables::index(CrashLayer l, CrashStuff s, int variant) noexcept {
    int at = 0;
    for (int k = 0; k < static_cast<int>(l); ++k) {
        const auto before = static_cast<CrashLayer>(k);
        at += crash_variants(before) * (by_stuff(before) ? kCrashStuffs : 1);
    }
    const int stuff = by_stuff(l) ? std::clamp(static_cast<int>(s), 0, kCrashStuffs - 1) : 0;
    return at + stuff * crash_variants(l) + std::clamp(variant, 0, crash_variants(l) - 1);
}

std::vector<std::int16_t> build_crash_layer(CrashLayer l, CrashStuff s, int variant) {
    const int at = CrashTables::index(l, s, variant);
    std::uint32_t rng = seed_of(0x6372617368ull ^ (static_cast<std::uint64_t>(at) << 40u));
    Samples out(static_cast<std::size_t>(at_rate(layer_us(l))), 0);
    switch (l) {
    case CrashLayer::Thud:
        thud(out, rng);
        break;
    case CrashLayer::Slam:
        slam(out, s, rng);
        break;
    case CrashLayer::Tear:
        tear(out, s, rng);
        break;
    case CrashLayer::Slide:
        slide(out, s, rng);
        break;
    case CrashLayer::Bits:
        bits(out, s, rng);
        break;
    case CrashLayer::Fuel:
        fuel(out, rng);
        break;
    case CrashLayer::Crunch:
        crunch(out, s, rng);
        break;
    }
    const auto window = static_cast<std::size_t>(at_rate(50'000));
    to_level(out, kLayerLevel, window);
    ease(out, (kLayerLevel * kLayerCrest) >> 16, kLayerRate / 400);
    rise(out, 0, at_rate(1'200));
    fade_out(out, out.size() / 5);
    to_level(out, kLayerLevel, window);
    std::vector<std::int16_t> samples(out.size());
    std::transform(out.begin(), out.end(), samples.begin(),
                   [](std::int64_t x) { return saturate16(x); });
    samples.back() = 0;
    return samples;
}

CrashTables build_crash_tables() {
    std::vector<std::future<std::vector<std::int16_t>>> built;
    for (int l = 0; l < kCrashLayers; ++l) {
        const auto layer = static_cast<CrashLayer>(l);
        for (int s = 0; s < (by_stuff(layer) ? kCrashStuffs : 1); ++s) {
            for (int v = 0; v < crash_variants(layer); ++v) {
                built.push_back(
                    std::async(build_crash_layer, layer, static_cast<CrashStuff>(s), v));
            }
        }
    }
    CrashTables t;
    for (std::future<std::vector<std::int16_t>>& b : built) {
        const std::vector<std::int16_t> one = b.get();
        t.sounds.push_back(
            {static_cast<std::int32_t>(t.samples.size()), static_cast<std::int32_t>(one.size())});
        t.samples.insert(t.samples.end(), one.begin(), one.end());
    }
    t.samples.push_back(0); // (each starts and ends at nothing, so the one after any end is 0)
    return t;
}

// ---- Plans ----

std::int32_t crash_pace(std::int32_t mass_kg) noexcept {
    // The weight's cube root is its size; its pitch goes most of the way with it.
    const std::int64_t kg = std::clamp(mass_kg, 500, 40'000);
    return static_cast<std::int32_t>(ratio_pow(3'000, kg, kUnity * 23 / 100));
}

std::int32_t crash_loudness(std::int32_t mass_kg, bool yours) noexcept {
    const std::int64_t kg = std::clamp(mass_kg, 500, 15'000);
    return static_cast<std::int32_t>(ratio_pow(kg, 10'000, kUnity * (yours ? 20 : 70) / 100));
}

namespace {

constexpr std::int32_t frames_of(std::int64_t ms) noexcept {
    return static_cast<std::int32_t>(ms * kSampleRate / 1000);
}

// How long a layer's table stays within about 10 dB of its loudest, us (measured); the slide, all
// it plays; the bits never lead.
constexpr std::int64_t loud_us(CrashLayer l) noexcept {
    switch (l) {
    case CrashLayer::Thud:
        return 250'000;
    case CrashLayer::Slam:
        return 470'000;
    case CrashLayer::Tear:
        return 1'020'000;
    case CrashLayer::Slide:
        return layer_us(CrashLayer::Slide);
    case CrashLayer::Bits:
        return 0;
    case CrashLayer::Fuel:
        return 580'000;
    case CrashLayer::Crunch:
        return 380'000;
    }
    return 0;
}

// A plan being written: each part jittered a little by the seed.
class Writer {
  public:
    // `base_cdb` on every part.
    Writer(int variant, std::uint32_t seed, bool yours, std::int32_t base_cdb) noexcept
        : variant_(variant & 0xffff), rng_(seed_of(seed)), yours_(yours), base_cdb_(base_cdb) {}

    // `ms` after the crash, as heavy as `plane`; `turn` picks another of its variants.
    void add(CrashLayer l, CrashStuff s, const CrashPlane& plane, std::int64_t ms, std::int32_t cdb,
             int turn = 0, std::int64_t length_ms = 0) noexcept {
        if (plan_.count == kMaxCrashParts) {
            return;
        }
        CrashPart& p = plan_.parts[static_cast<std::size_t>(plan_.count++)];
        p.sound = static_cast<std::int16_t>(
            CrashTables::index(l, s, (variant_ + turn) % crash_variants(l)));
        // Up to a tenth later or sooner, but for what comes with the blow itself; 1.5 dB either
        // way.
        const std::int64_t late = ms + ((ms * (xorshift(rng_) - 32'768)) >> 16) / 5;
        p.at = frames_of(late);
        p.length = frames_of(length_ms);
        const std::int32_t off = ((xorshift(rng_) - 32'768) * 300) >> 16;
        const std::int64_t gain = (std::int64_t{gain_of_cdb(base_cdb_ + cdb + off)} *
                                   crash_loudness(plane.mass_kg, yours_)) >>
                                  16;
        p.gain = static_cast<std::int32_t>(gain);
        // (and read up to 5% faster or slower, so even one variant is never quite the same)
        const std::int64_t own = kUnity + ((xorshift(rng_) - 32'768) / 10);
        p.step = static_cast<std::int32_t>(
            (((std::int64_t{crash_pace(plane.mass_kg)} * own) >> 16) * (kCrashRate * 2 / 1000)) /
            (kSampleRate * 2 / 1000));
        const std::int64_t whole = (layer_us(l) * kCrashRate / 1'000'000 * kUnity) / p.step;
        const std::int64_t plays = p.length > 0 ? std::min<std::int64_t>(p.length, whole) : whole;
        plan_.frames = std::max(plan_.frames, p.at + static_cast<std::int32_t>(plays));
        const std::int64_t loud = (loud_us(l) * kCrashRate / 1'000'000 * kUnity) / p.step;
        const std::size_t at = static_cast<std::size_t>(plan_.count) - 1;
        cdb_[at] = cdb;
        loud_until_[at] = loud > 0 ? p.at + static_cast<std::int32_t>(std::min(loud, plays)) : 0;
    }
    [[nodiscard]] std::int64_t between(std::int64_t low, std::int64_t high) noexcept {
        return low + (((high - low) * xorshift(rng_)) >> 16);
    }
    [[nodiscard]] CrashPlan done(std::int32_t level_cdb, std::int32_t loudness) noexcept {
        plan_.level =
            static_cast<std::int32_t>((std::int64_t{gain_of_cdb(level_cdb)} * loudness) >> 16);
        // Its main layers: those within 10 dB of the one it plays the loudest.
        const auto count = static_cast<std::size_t>(plan_.count);
        const std::int32_t top =
            *std::max_element(cdb_.begin(), cdb_.begin() + static_cast<std::ptrdiff_t>(count));
        for (std::size_t i = 0; i < count; ++i) {
            if (cdb_[i] >= top - 1'000) {
                plan_.full = std::max(plan_.full, loud_until_[i]);
            }
        }
        return plan_;
    }

  private:
    CrashPlan plan_;
    std::array<std::int32_t, kMaxCrashParts> cdb_{};
    std::array<std::int32_t, kMaxCrashParts> loud_until_{};
    int variant_;
    std::uint32_t rng_;
    bool yours_;
    std::int32_t base_cdb_;
};

} // namespace

CrashPlan crash_plan(const CrashKind& what, int variant, std::uint32_t seed,
                     const CrashSlide& slide) noexcept {
    using enum CrashLayer;
    // Each look's parts together, so the level told (done) is what's heard.
    constexpr std::array<std::int32_t, kCrashLooks> kBase{-340, -230, -300, -140};
    // And yours, the loudest thing you hear, nearly as loud on its belly as going straight in.
    constexpr std::array<std::int32_t, kCrashLooks> kYours{200, 260, 480, 200};
    const auto look =
        static_cast<std::size_t>(std::clamp(static_cast<int>(what.look), 0, kCrashLooks - 1));
    const std::int32_t own_cdb = what.yours ? kYours[look] : 0;
    Writer w(variant, seed, what.yours, kBase[look] + own_cdb);
    const auto loud = [&what](const CrashPlane& p) {
        return crash_loudness(p.mass_kg, what.yours);
    };
    const CrashPlane& a = what.plane;
    // A heavier plane's crash takes longer all through: its later parts by its size.
    const std::int64_t s = (std::int64_t{kUnity} * kUnity) / crash_pace(a.mass_kg);
    const auto by = [s](std::int64_t ms) { return (ms * s) >> 16; };
    switch (what.look) {
    case CrashLook::Steep: // one huge slam, and the fuel going up with it
        w.add(Thud, a.body, a, 0, 100);
        w.add(Slam, a.body, a, 0, 100);
        w.add(Slam, a.wings, a, by(55), -550, 1);
        w.add(Fuel, a.body, a, by(35), 50);
        w.add(Tear, a.wings, a, by(130), -1150);
        w.add(Bits, a.wings, a, by(520), -1250);
        w.add(Bits, a.body, a, by(1150), -1800, 1);
        return w.done(own_cdb + 50, loud(a));
    case CrashLook::Middle: // a slam, then tearing as it breaks up, then the fuel
        w.add(Thud, a.body, a, 0, -150);
        w.add(Slam, a.body, a, 0, -100);
        w.add(Tear, a.body, a, by(140), -100);
        w.add(Slam, a.wings, a, by(430), -550, 1);
        w.add(Thud, a.body, a, by(440), -900, 1);
        w.add(Tear, a.wings, a, by(560), -450, 1);
        w.add(Fuel, a.body, a, by(780), -150);
        w.add(Bits, a.wings, a, by(900), -950);
        w.add(Bits, a.body, a, by(1500), -1450, 1);
        return w.done(own_cdb - 100, loud(a));
    case CrashLook::Shallow: { // a long slide, bits breaking off, and a smaller burst of fire
        const std::int64_t from = std::max(1, slide.from_mdeg);
        const std::int64_t steep = std::clamp<std::int64_t>(what.angle_mdeg, 0, from);
        const std::int64_t t = slide.long_ms + (slide.short_ms - slide.long_ms) * steep / from;
        w.add(Thud, a.body, a, 0, -750);
        w.add(Slam, a.body, a, 0, -800);
        w.add(Slide, a.body, a, 25, -250, 0, t);
        w.add(Bits, a.wings, a, t * 15 / 100, -850);
        w.add(Tear, a.wings, a, t * w.between(25, 45) / 100, -750, 1);
        w.add(Bits, a.wings, a, t * 55 / 100, -900, 1);
        w.add(Fuel, a.body, a, t * 72 / 100, -700);
        w.add(Slam, a.wings, a, t * w.between(66, 84) / 100, -1150, 2);
        w.add(Thud, a.body, a, t * 96 / 100, -1250, 1);
        w.add(Bits, a.body, a, t * 102 / 100, -1500, 2);
        return w.done(own_cdb - 450, loud(a));
    }
    case CrashLook::Collision: { // two planes giving way, each as heavy and as made as it is
        const CrashPlane& b = what.other;
        w.add(Crunch, a.body, a, 0, 0);
        w.add(Crunch, b.body, b, 9, -100, 1);
        w.add(Tear, a.wings, a, 70, -350);
        w.add(Tear, b.wings, b, 190, -500, 2);
        w.add(Bits, a.wings, a, 420, -1100);
        w.add(Bits, b.wings, b, 640, -1300, 1);
        return w.done(own_cdb, std::max(loud(a), loud(b)));
    }
    }
    return CrashPlan{};
}

// ---- The voice ----

void CrashVoice::start(const CrashTables* tables, const CrashPlan& plan) noexcept {
    *this = CrashVoice{};
    if (tables == nullptr) {
        return;
    }
    for (int i = 0; i < std::clamp(plan.count, 0, kMaxCrashParts); ++i) {
        const CrashPart& how = plan.parts[static_cast<std::size_t>(i)];
        if (how.sound < 0 || static_cast<std::size_t>(how.sound) >= tables->sounds.size() ||
            how.step <= 0) {
            continue;
        }
        const CrashTables::Sound& sound = tables->sounds[static_cast<std::size_t>(how.sound)];
        Part& p = parts_[static_cast<std::size_t>(count_++)];
        p.samples = tables->at(sound);
        p.size = sound.length;
        p.how = how;
        p.over = false;
        ++left_;
    }
}

void CrashVoice::render(std::int32_t* out, int count) noexcept {
    std::array<std::int32_t, kHalfBlock> half{};
    for (int done = 0; done < count;) {
        // Every other frame needs the next of them; between two, a straight line.
        const int n = std::min(count - done, 2 * kHalfBlock);
        const int need = (n + (odd_ ? 1 : 0)) / 2;
        add_layers(half.data(), need);
        int used = 0;
        for (int i = 0; i < n; ++i) {
            if (odd_) {
                const std::int32_t to = half[static_cast<std::size_t>(used++)];
                out[done + i] = (last_ + to) / 2;
                last_ = to;
            } else {
                out[done + i] = last_;
            }
            odd_ = !odd_;
        }
        done += n;
    }
}

void CrashVoice::add_layers(std::int32_t* out, int count) noexcept {
    std::fill(out, out + count, 0);
    // Its time goes by at its Doppler's pace, its parts' times and pitches with it.
    const std::int64_t pace = std::max(1, pace_);
    const auto frames_to = [pace](std::int64_t q16) { return (q16 + pace - 1) / pace; };
    for (int k = 0; k < count_; ++k) {
        Part& p = parts_[static_cast<std::size_t>(k)];
        const std::int64_t from = std::int64_t{p.how.at / 2} << 16;
        const std::int64_t first = from > now_ ? frames_to(from - now_) : 0;
        if (p.over || first >= count) {
            continue;
        }
        // How many of this block's frames it plays: to its table's end, or to where it's cut short,
        // faded over its last third.
        const auto step = static_cast<std::uint64_t>((std::int64_t{p.how.step} * 2 * pace) >> 16);
        const std::uint64_t end = static_cast<std::uint64_t>(p.size) << 16u;
        auto n =
            static_cast<std::int64_t>((end - p.pos + step - 1) / std::max<std::uint64_t>(1, step));
        const std::int64_t length = p.how.length / 2;
        const std::int64_t start = now_ + pace * first - from; // into the part, Q16
        if (length > 0) {
            n = std::min(n, frames_to(std::max<std::int64_t>(0, (length << 16) - start)));
        }
        const bool ends = n <= count - first;
        n = std::min(n, count - first);
        const std::int64_t fade = length / 3;
        const std::int64_t whole =
            length > 0 ? std::clamp<std::int64_t>(frames_to(((length - fade) << 16) - start), 0, n)
                       : n;
        const std::int64_t gain = p.how.gain;
        const auto next = [&p, step]() {
            const auto at = static_cast<std::size_t>(p.pos >> 16u);
            const std::int32_t a = p.samples[at];
            const std::int32_t b = p.samples[at + 1];
            const auto frac = static_cast<std::int64_t>(p.pos & 0xffffu);
            p.pos += step;
            return a + ((std::int64_t{b - a} * frac) >> 16);
        };
        std::int32_t* to = out + first;
        for (std::int64_t i = 0; i < whole; ++i) {
            to[i] += static_cast<std::int32_t>((next() * gain) >> 16);
        }
        for (std::int64_t i = whole; i < n; ++i) {
            const std::int64_t left = (length << 16) - (start + pace * i);
            const std::int64_t w = smooth(std::clamp<std::int64_t>(left / fade, 0, kUnity));
            to[i] += static_cast<std::int32_t>((((next() * w) >> 16) * gain) >> 16);
        }
        if (ends) {
            p.over = true;
            --left_;
        }
    }
    now_ += pace * count;
}

} // namespace wof
