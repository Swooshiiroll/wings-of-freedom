#include "core/loudness.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/synth.hpp"

namespace wof {
namespace {

// BS.1770-4's pre-filter for 48 kHz, tables 1 and 2: a shelf (a head's), then a high-pass.
struct Stage {
    double b0, b1, b2, a1, a2;
    double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;

    double next(double x) noexcept {
        const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1;
        x1 = x;
        y2 = y1;
        y1 = y;
        return y;
    }
};
constexpr Stage kShelf{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241,
                       0.73248077421585};
constexpr Stage kHighPass{1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621};
static_assert(kSampleRate == 48'000, "the filters are 48 kHz's");

constexpr std::size_t kSettle = kSampleRate / 5;

double lufs(double mean_square) {
    return mean_square > 1e-12 ? std::max(kSilentLufs, -0.691 + 10.0 * std::log10(mean_square))
                               : kSilentLufs;
}

// Each sample's square, K-weighted.
std::vector<double> weighted(std::span<const std::int16_t> samples) {
    Stage shelf = kShelf;
    Stage high = kHighPass;
    std::vector<double> out(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const double y = high.next(shelf.next(samples[i] / 32768.0));
        out[i] = y * y;
    }
    return out;
}

} // namespace

double loudness_lufs(std::span<const std::int16_t> samples) {
    const std::vector<double> k = weighted(samples);
    const std::size_t from = k.size() > 2 * kSettle ? kSettle : 0;
    double sum = 0.0;
    for (std::size_t i = from; i < k.size(); ++i) {
        sum += k[i];
    }
    return k.empty() ? kSilentLufs : lufs(sum / static_cast<double>(k.size() - from));
}

double loudest_lufs(std::span<const std::int16_t> samples, double window_s) {
    const std::vector<double> k = weighted(samples);
    if (k.empty()) {
        return kSilentLufs;
    }
    const auto window =
        std::clamp<std::size_t>(static_cast<std::size_t>(window_s * kSampleRate), 1, k.size());
    constexpr std::size_t kStep = kSampleRate / 40;
    double most = 0.0;
    for (std::size_t at = 0; at + window <= k.size(); at += kStep) {
        double sum = 0.0;
        for (std::size_t i = at; i < at + window; ++i) {
            sum += k[i];
        }
        most = std::max(most, sum);
    }
    return lufs(most / static_cast<double>(window));
}

double loudness_stereo_lufs(std::span<const std::int16_t> interleaved) {
    double sum = 0.0;
    for (std::size_t side = 0; side < 2; ++side) {
        std::vector<std::int16_t> one(interleaved.size() / 2);
        for (std::size_t i = 0; i < one.size(); ++i) {
            one[i] = interleaved[2 * i + side];
        }
        sum += std::pow(10.0, 0.1 * loudness_lufs(one));
    }
    return std::max(kSilentLufs, 10.0 * std::log10(sum));
}

double shots_lufs(std::span<const std::int16_t> samples) {
    constexpr std::size_t kSecond = kSampleRate;
    if (samples.size() < kSecond) {
        return loudest_lufs(samples, 0.125);
    }
    double sum = 0.0;
    std::size_t n = 0;
    for (std::size_t at = 0; at + kSecond <= samples.size(); at += kSecond, ++n) {
        sum += std::pow(10.0, 0.1 * loudest_lufs(samples.subspan(at, kSecond), 0.125));
    }
    return 10.0 * std::log10(sum / static_cast<double>(n));
}

} // namespace wof
