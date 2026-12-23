#include "core/hit_voice.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/gun_voice.hpp"
#include "core/hash.hpp"
#include "core/hit_model.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using Samples = std::vector<std::int16_t>;

// Two samples ahead of what's read, and the limiter's look-ahead of one.
constexpr int kLatency = 3;

// A bank of one calibre: its fabric `value` for `length` samples, a step at each end, so what a
// stream does to a hit's level shows. (Its other surfaces the same.)
HitTables flat(int length, std::int16_t value = 1000) {
    HitTables t;
    t.sounds.assign(static_cast<std::size_t>(kCalibres * kHitSurfaces * kHitVariants), {0, length});
    t.samples.assign(static_cast<std::size_t>(length), value);
    return t;
}

// The limiter out of the way: no drive, its ceiling full scale and its look-ahead a sample.
GunSoundParams dry() {
    GunSoundParams p;
    p.drive_cdb = 0;
    p.ceiling_cdb = 0;
    p.attack_us = 0;
    return p;
}

HitShot shot(std::int32_t delay = 0, std::int32_t gap = 0, std::int32_t gain = kUnity) {
    HitShot h;
    h.delay = delay;
    h.gap = gap;
    h.gain = gain;
    return h;
}

Samples render(HitVoice& v, int count) {
    Samples out(static_cast<std::size_t>(count));
    v.render(out.data(), nullptr, count);
    return out;
}

// Where each sound begins: a sample that isn't nothing after one that is, less the latency.
std::vector<int> starts(const Samples& s) {
    std::vector<int> at;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != 0 && (i == 0 || s[i - 1] == 0)) {
            at.push_back(static_cast<int>(i) - kLatency);
        }
    }
    return at;
}

} // namespace

TEST_CASE("A hit stream is plain fixed-size data: it allocates nothing, so the audio thread can "
          "run it") {
    CHECK(std::is_trivially_copyable_v<HitVoice>);
    CHECK(std::is_trivially_copyable_v<HitShot>);
    CHECK(sizeof(HitVoice) < 24'000);
}

TEST_CASE("Each hit lands when it's due, as its table has it, at its gain; hits spread over a tick "
          "stay spread when two ticks' come together") {
    const HitTables t = flat(20);
    HitVoice v;
    v.start(&t, dry(), HitBody::None, false);
    CHECK(render(v, 100) == Samples(100, 0)); // nothing until one lands
    v.hit(shot(50));
    v.hit(shot(200, 0, kUnity / 2));
    const Samples s = render(v, 400);
    CHECK(starts(s) == std::vector<int>{50, 200});
    CHECK(s[60 + kLatency] == 1000);
    CHECK(s[210 + kLatency] == 500);
    CHECK(std::count_if(s.begin(), s.end(), [](std::int16_t x) { return x != 0; }) == 40);
    CHECK(v.stats().landed == 2);

    // Four a tick, 200 samples apart, and the next tick's four in the same block of audio: the
    // second lot follows the first at the same spacing, not on top of it.
    HitVoice w;
    w.start(&t, dry(), HitBody::None, false);
    for (int tick = 0; tick < 2; ++tick) {
        for (int k = 0; k < 4; ++k) {
            w.hit(shot(k * 200, 200));
        }
    }
    CHECK(starts(render(w, 2000)) == std::vector<int>{0, 200, 400, 600, 800, 1000, 1200, 1400});
    // But no hit is held up past two ticks: a crowd lands on itself rather than ever later.
    HitVoice x;
    x.start(&t, dry(), HitBody::None, false);
    for (int k = 0; k < 6; ++k) {
        x.hit(shot(0, 800));
    }
    CHECK(starts(render(x, 6000)) == std::vector<int>{0, 800, 1600});
    CHECK(x.stats().landed == 6);
}

TEST_CASE("Past twelve at once the oldest fades away over 3 ms, never stopping short") {
    const HitTables t = flat(20'000, 100);
    HitVoice v;
    v.start(&t, dry(), HitBody::None, false);
    for (int k = 0; k < 13; ++k) {
        v.hit(shot(100 * k));
    }
    const Samples s = render(v, 4000);
    // Twelve, then the thirteenth coming as the first goes: 1,300 and down to 1,200 in a straight
    // line over 144 samples.
    CHECK(s[1190 + kLatency] == 1200);
    CHECK(s[1200 + kLatency] == 1300);
    CHECK(s[1272 + kLatency] == doctest::Approx(1250).epsilon(0.002));
    CHECK(s[1344 + kLatency] == 1200);
    for (int i = 1201; i < 2000; ++i) {
        CHECK(std::abs(s[static_cast<std::size_t>(i + kLatency)] -
                       s[static_cast<std::size_t>(i - 1 + kLatency)]) <= 1);
    }
    CHECK(v.stats().cut == 1);
    CHECK(v.stats().landed == 13);
    CHECK(v.playing() == 12);

    // Ten seconds of 60 armoured hits a second on the real bank (two sounds each): none is lost,
    // the oldest giving way each time.
    const HitTables bank = build_hit_tables();
    HitVoice w;
    w.start(&bank, GunSoundParams{}, HitBody::Air, false);
    int most = 0;
    for (int k = 0; k < 600; ++k) {
        HitShot h = shot(0, kGunTickSamples);
        h.variant = static_cast<std::uint8_t>(k % kHitVariants);
        h.surface = static_cast<std::uint8_t>(HitSurface::Armour);
        w.hit(h);
        h.surface = static_cast<std::uint8_t>(HitSurface::Metal);
        h.gap = 0;
        w.hit(h);
        (void)render(w, kGunTickSamples);
        most = std::max(most, w.playing());
    }
    CHECK(w.stats().landed == 1200);
    CHECK(w.stats().dropped == 0);
    CHECK(w.stats().cut > 500);
    CHECK(most <= 2 * kMaxHitHeads);
}

TEST_CASE("A stream has room for so many still to land; a hit there's no table for is ignored") {
    const HitTables t = flat(10);
    HitVoice v;
    v.start(&t, dry(), HitBody::None, false);
    for (int k = 0; k < kMaxHitsWaiting + 5; ++k) {
        v.hit(shot(1000 + 20 * k));
    }
    CHECK(v.waiting() == kMaxHitsWaiting);
    CHECK(v.stats().dropped == 5);
    HitShot bad = shot();
    bad.calibre = kCalibres;
    v.hit(bad);
    bad = shot();
    bad.variant = 200;
    v.hit(bad);
    CHECK(v.stats().hits == kMaxHitsWaiting + 5);
    HitVoice none; // no tables at all
    none.start(nullptr, dry(), HitBody::None, false);
    none.hit(shot());
    CHECK(render(none, 100) == Samples(100, 0));
}

TEST_CASE("However it's cut into blocks, a stream plays the same samples, at any Doppler") {
    const HitTables bank = build_hit_tables();
    for (const std::int32_t pace : {kUnity, kUnity * 5 / 4, kUnity * 7 / 10}) {
        CAPTURE(pace);
        const auto play = [&](int block) {
            HitVoice v;
            v.start(&bank, GunSoundParams{}, HitBody::Airframe, true);
            v.heard(pace);
            Samples left(24'000);
            Samples right(24'000);
            for (int tick = 0; tick < 30; ++tick) {
                for (int k = 0; k < 3 && tick < 20; ++k) {
                    HitShot h = shot(k * 266, 266);
                    h.calibre = static_cast<std::uint8_t>((tick + k) % kCalibres);
                    h.surface = static_cast<std::uint8_t>(tick % kHitSurfaces);
                    h.variant = static_cast<std::uint8_t>(k);
                    h.pan = (k - 1) * kUnity / 2;
                    v.hit(h);
                }
                for (int at = 0; at < 800; at += block) {
                    const auto from = static_cast<std::ptrdiff_t>(tick) * 800 + at;
                    v.render(left.data() + from, right.data() + from, std::min(block, 800 - at));
                }
            }
            left.insert(left.end(), right.begin(), right.end());
            return left;
        };
        const Samples whole = play(800);
        CHECK(play(256) == whole);
        CHECK(play(37) == whole);
        CHECK(play(1) == whole);
        CHECK(std::any_of(whole.begin(), whole.end(), [](std::int16_t x) { return x != 0; }));
    }
}

TEST_CASE("Heard at a Doppler ratio, a hit plays that much faster or slower") {
    const HitTables t = flat(4800);
    for (const auto& [pace, length] : {std::pair{kUnity, 4800}, std::pair{kUnity * 2, 2400},
                                       std::pair{kUnity / 2, 9600}, std::pair{kUnity * 8, 2400}}) {
        HitVoice v;
        v.start(&t, dry(), HitBody::None, false);
        v.heard(pace); // (kept within a half and 2)
        v.hit(shot());
        const Samples s = render(v, 12'000);
        const auto sounding =
            std::count_if(s.begin(), s.end(), [](std::int16_t x) { return x != 0; });
        CHECK(std::abs(static_cast<int>(sounding) - length) <= 2);
    }
}

TEST_CASE("Two sides: a hit in the middle on both alike, one to a side as loud there, and the "
          "limiter turns both down together") {
    const HitTables t = flat(400);
    const auto play = [&](std::int32_t pan, const GunSoundParams& p, std::int32_t gain) {
        HitVoice v;
        v.start(&t, p, HitBody::None, true);
        HitShot h = shot(0, 0, gain);
        h.pan = pan;
        v.hit(h);
        std::pair<Samples, Samples> out{Samples(400), Samples(400)};
        v.render(out.first.data(), out.second.data(), 400);
        return out;
    };
    const auto [ml, mr] = play(0, dry(), kUnity);
    CHECK(ml == mr);
    CHECK(ml[200] == 1000);
    const auto [ll, lr] = play(-kUnity, dry(), kUnity);
    CHECK(ll[200] == doctest::Approx(1414).epsilon(0.002));
    CHECK(std::abs(static_cast<int>(lr[200])) <= 1);
    // Part of the way: as much power as in the middle.
    const auto [pl, pr] = play(kUnity / 2, dry(), kUnity);
    CHECK(pr[200] > pl[200]);
    CHECK(std::hypot(static_cast<double>(pl[200]), static_cast<double>(pr[200])) ==
          doctest::Approx(1414).epsilon(0.003));
    // Driven past the ceiling: both sides by one gain, the louder at the ceiling.
    GunSoundParams hard = dry();
    hard.drive_cdb = 2400;
    hard.ceiling_cdb = -600;
    const auto [hl, hr] = play(kUnity / 2, hard, 2 * kUnity);
    CHECK(hr[200] <= 16'423);
    CHECK(hr[200] > 16'300);
    CHECK(static_cast<double>(hl[200]) / hr[200] ==
          doctest::Approx(static_cast<double>(pl[200]) / pr[200]).epsilon(0.005));
}

TEST_CASE("The body: a hit on you in SIMULATION rings the airframe louder than your guns do; on "
          "others the air's; in ARCADE none on you") {
    const HitTables bank = build_hit_tables();
    const auto energy = [&](HitBody body) {
        HitVoice v;
        v.start(&bank, dry(), body, false);
        HitShot h = shot();
        h.surface = static_cast<std::uint8_t>(HitSurface::Metal);
        v.hit(h);
        const Samples s = render(v, 12'000);
        double sum = 0.0;
        for (const std::int16_t x : s) {
            sum += static_cast<double>(x) * x;
        }
        return sum;
    };
    CHECK(energy(HitBody::Airframe) > energy(HitBody::Air));
    CHECK(energy(HitBody::Air) > energy(HitBody::None));
}

TEST_CASE("Fifty hits a second thicken instead of clipping: a stream never passes the guns' "
          "ceiling") {
    const HitTables bank = build_hit_tables();
    HitVoice v;
    v.start(&bank, GunSoundParams{}, HitBody::Airframe, true);
    Samples left(kGunTickSamples);
    Samples right(kGunTickSamples);
    int top = 0;
    for (int tick = 0; tick < 240; ++tick) {
        HitShot h = shot(0, kGunTickSamples);
        h.calibre = static_cast<std::uint8_t>(Calibre::Cannon57);
        h.surface = static_cast<std::uint8_t>(tick % kHitSurfaces);
        h.variant = static_cast<std::uint8_t>(tick % kHitVariants);
        h.pan = tick % 2 == 0 ? kUnity : -kUnity;
        v.hit(h);
        v.render(left.data(), right.data(), kGunTickSamples);
        for (int i = 0; i < kGunTickSamples; ++i) {
            const auto k = static_cast<std::size_t>(i);
            top = std::max(
                {top, std::abs(static_cast<int>(left[k])), std::abs(static_cast<int>(right[k]))});
        }
    }
    CHECK(top <= 23'198); // -3 dBFS
    CHECK(top > 20'000);
    CHECK(v.stats().lowest_q24 < (1 << 24) / 2);
}

TEST_CASE(
    "Ceased, nothing more lands; what's sounding rings out, then it's done; and a stream gone "
    "quiet starts its next hit as its first") {
    const HitTables bank = build_hit_tables();
    HitVoice v;
    v.start(&bank, GunSoundParams{}, HitBody::Air, false);
    v.hit(shot());
    const Samples first = render(v, 24'000);
    CHECK(v.playing() == 0);
    CHECK_FALSE(v.done()); // quiet, but not let go
    // After a long quiet, the same hit is the same samples: nothing of the last is left in it.
    (void)render(v, 48'000);
    v.hit(shot());
    CHECK(render(v, 24'000) == first);
    v.hit(shot());
    v.hit(shot(20'000));
    (void)render(v, 800);
    v.cease();
    CHECK(v.waiting() == 0);
    v.hit(shot());
    CHECK(v.waiting() == 0);
    CHECK(v.playing() == 1);
    CHECK_FALSE(v.done());
    (void)render(v, 24'000);
    CHECK(v.done());
}

TEST_CASE("A hit stream gives the same samples on every compiler (golden hash)") {
    // A second on your plane as the game sends it: rifle rounds, then 20 mm, on each surface and on
    // armour, from both sides, over your airframe; and one of another plane's, passing.
    const HitTables bank = build_hit_tables();
    Fnv1a h;
    const auto add = [&h](const Samples& s) {
        for (const std::int16_t x : s) {
            h.add_int(x);
        }
    };
    HitVoice you;
    you.start(&bank, GunSoundParams{}, HitBody::Airframe, true);
    HitVoice other;
    other.start(&bank, GunSoundParams{}, HitBody::Air, false);
    Samples left(kGunTickSamples);
    Samples right(kGunTickSamples);
    for (int tick = 0; tick < 60; ++tick) {
        other.heard(kUnity * 6 / 5 - tick * kUnity / 150);
        for (int k = 0; k < 2; ++k) {
            HitShot s = shot(k * 400, 400);
            s.calibre = static_cast<std::uint8_t>(tick < 30 ? Calibre::Rifle : Calibre::Cannon20);
            s.surface = static_cast<std::uint8_t>((tick / 3 + k) % kHitSurfaces);
            s.variant = static_cast<std::uint8_t>((tick + k) % kHitVariants);
            s.pan = (tick % 3 - 1) * kUnity * 4 / 5;
            you.hit(s);
            if (tick % 2 == 0) {
                other.hit(s);
            }
        }
        you.render(left.data(), right.data(), kGunTickSamples);
        add(left);
        add(right);
        other.render(left.data(), nullptr, kGunTickSamples);
        add(left);
    }
    // (Changed with decided 47: the bank it plays was made anew.)
    CHECK(h.value() == 0x1abc8af24029b294ull);
}
