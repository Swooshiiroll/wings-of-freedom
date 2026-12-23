#include "core/blast_parts.hpp"

#include <algorithm>
#include <array>

#include "core/engine_model.hpp"

namespace wof::shot {

Svf cut_there(std::int64_t mhz) noexcept {
    return cut_at(std::clamp<std::int64_t>(mhz * (kSampleRate / kLayerRate), 20'000, 19'000'000));
}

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

void add_push(Samples& out, std::int64_t mhz, std::int64_t rise_us, std::int32_t cdb) {
    const std::int64_t t_q8 = 1'000'000'000LL * 159 / mhz * kLayerRate / 1'000'000 * 256 / 1'000;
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

void add_earth(Samples& out, int count, std::int64_t from, std::int64_t mean, std::int64_t high_mhz,
               std::int32_t cdb, std::uint32_t& rng) {
    Samples part(out.size(), 0);
    constexpr std::int64_t kUp = kLayerRate / 500; // 2 ms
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
        band.set(static_cast<std::int32_t>(mhz * (kSampleRate / kLayerRate)), kUnity * 6 / 10);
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

} // namespace wof::shot
