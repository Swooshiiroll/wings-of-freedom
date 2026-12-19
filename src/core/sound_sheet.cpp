#include "core/sound_sheet.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdio>
#include <numbers>

#include "core/colour.hpp"
#include "core/pixel_font.hpp"
#include "core/sound_recipe.hpp"

namespace wof {
namespace {

constexpr double kFullScale = 32768.0;
constexpr double kRate = kSampleRate;
constexpr std::size_t kSpectrumN = 4096;          // the whole sound's spectrum: 11.7 Hz a bin
constexpr std::size_t kSpectrogramN = 2048;       // over time: 23.4 Hz a bin, 43 ms a frame
constexpr std::size_t kBlock = kSampleRate / 200; // 5 ms, for when it's loudest
constexpr double kBlockS = 0.005;
constexpr double kLowHz = 20.0;
constexpr double kHighHz = 24000.0;

void put_u16(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xffu));
    out.push_back(static_cast<std::uint8_t>((v >> 8u) & 0xffu));
}

void put_u32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    put_u16(out, v & 0xffffu);
    put_u16(out, v >> 16u);
}

void put_tag(std::vector<std::uint8_t>& out, const char (&tag)[5]) {
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<std::uint8_t>(tag[i]));
    }
}

double db_of(double ratio) {
    return ratio <= 0.0 ? kSilentDb : std::max(kSilentDb, 20.0 * std::log10(ratio));
}

// An in-place radix-2 FFT (`a`'s size a power of two).
void fft(std::vector<std::complex<double>>& a) {
    const std::size_t n = a.size();
    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1u;
        for (; (j & bit) != 0; bit >>= 1u) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(a[i], a[j]);
        }
    }
    for (std::size_t len = 2; len <= n; len <<= 1u) {
        const double angle = -2.0 * std::numbers::pi / static_cast<double>(len);
        const std::complex<double> step(std::cos(angle), std::sin(angle));
        for (std::size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (std::size_t k = 0; k < len / 2; ++k) {
                const std::complex<double> u = a[i + k];
                const std::complex<double> v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= step;
            }
        }
    }
}

// The power of each bin (0 to n/2) of the n samples from `start` (outside the sound: silence),
// through a Hann window, scaled so a full-scale sine's bin reads 1.
std::vector<double> frame_power(const std::vector<std::int16_t>& s, std::ptrdiff_t start,
                                std::size_t n) {
    std::vector<std::complex<double>> a(n);
    const auto size = static_cast<std::ptrdiff_t>(s.size());
    for (std::size_t i = 0; i < n; ++i) {
        const std::ptrdiff_t at = start + static_cast<std::ptrdiff_t>(i);
        const double x = at >= 0 && at < size ? s[static_cast<std::size_t>(at)] : 0.0;
        const double w = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) /
                                              static_cast<double>(n - 1));
        a[i] = x * w;
    }
    fft(a);
    // A sine of amplitude A peaks at A n / 4 through a Hann window.
    const double full = kFullScale * static_cast<double>(n) / 4.0;
    std::vector<double> p(n / 2 + 1);
    for (std::size_t k = 0; k <= n / 2; ++k) {
        p[k] = std::norm(a[k]) / (full * full);
    }
    return p;
}

// The whole sound's spectrum: the frames' power, averaged.
std::vector<double> average_power(const std::vector<std::int16_t>& s) {
    std::vector<double> sum(kSpectrumN / 2 + 1, 0.0);
    int frames = 0;
    for (std::size_t start = 0; frames == 0 || start < s.size(); start += kSpectrumN / 2) {
        const std::vector<double> p =
            frame_power(s, static_cast<std::ptrdiff_t>(start), kSpectrumN);
        for (std::size_t k = 0; k < sum.size(); ++k) {
            sum[k] += p[k];
        }
        ++frames;
    }
    for (double& v : sum) {
        v /= frames;
    }
    return sum;
}

double bin_hz(double k, std::size_t n) {
    return k * kRate / static_cast<double>(n);
}

// A frequency's place across `span` pixels on the log scale from kLowHz to kHighHz, and back.
double log_place(double hz, double span) {
    return std::log(hz / kLowHz) / std::log(kHighHz / kLowHz) * span;
}
double hz_at(double place, double span) {
    return kLowHz * std::exp(place / span * std::log(kHighHz / kLowHz));
}

// The loudest power among the bins from lo_hz to hi_hz (at least the nearest bin).
double band_power(const std::vector<double>& p, std::size_t n, double lo_hz, double hi_hz) {
    const double per = kRate / static_cast<double>(n);
    auto lo = static_cast<std::size_t>(std::max(0.0, std::floor(lo_hz / per)));
    auto hi = static_cast<std::size_t>(std::max(0.0, std::ceil(hi_hz / per)));
    lo = std::min(lo, p.size() - 1);
    hi = std::clamp(hi, lo, p.size() - 1);
    double most = 0.0;
    for (std::size_t k = lo; k <= hi; ++k) {
        most = std::max(most, p[k]);
    }
    return most;
}

// ---- Drawing ----

constexpr Colour kBack = rgb(18, 24, 32);
constexpr Colour kPanel = rgb(28, 36, 48);
constexpr Colour kGrid = rgb(52, 62, 80);
constexpr Colour kInk = rgb(236, 232, 200);
constexpr Colour kDim = rgb(140, 140, 128);
constexpr Colour kTitle = rgb(255, 236, 170);
constexpr Colour kWave = rgb(140, 210, 120);
constexpr Colour kMark = rgb(255, 220, 120);
constexpr Colour kWarn = rgb(240, 180, 90);

// Text in the pixel font, each of its pixels k x k.
void text(Canvas& c, int x, int y, std::string_view s, Colour colour, int k = 2) {
    for (const char ch : s) {
        const Glyph g = glyph_of(ch);
        for (int row = 0; row < kGlyphH; ++row) {
            for (int col = 0; col < kGlyphW; ++col) {
                if (glyph_pixel(g, col, row)) {
                    c.fill({x + col * k, y + row * k, k, k}, colour);
                }
            }
        }
        x += kGlyphAdvance * k;
    }
}

int text_w(std::string_view s, int k = 2) {
    return text_width(s) * k;
}

std::string fixed(double v, int places) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

std::string hz_label(double hz) {
    if (hz >= 1000.0) {
        const double k = hz / 1000.0;
        return (std::abs(k - std::round(k)) < 0.05 ? fixed(k, 0) : fixed(k, 1)) + "K";
    }
    return fixed(hz, 0);
}

// The heat of a level from -90 dB (dark) to 0 (bright).
Colour heat(double db) {
    struct Stop {
        double at;
        int r, g, b;
    };
    constexpr std::array<Stop, 5> kStops{{{0.0, 10, 12, 20},
                                          {0.3, 40, 60, 160},
                                          {0.55, 170, 60, 160},
                                          {0.8, 240, 150, 50},
                                          {1.0, 255, 240, 180}}};
    const double t = std::clamp((db + 90.0) / 90.0, 0.0, 1.0);
    for (std::size_t i = 1; i < kStops.size(); ++i) {
        if (t <= kStops[i].at) {
            const Stop& a = kStops[i - 1];
            const Stop& b = kStops[i];
            const double u = (t - a.at) / (b.at - a.at);
            const auto mixc = [u](int x, int y) {
                return static_cast<int>(std::lround(x + (y - x) * u));
            };
            return rgb(mixc(a.r, b.r), mixc(a.g, b.g), mixc(a.b, b.b));
        }
    }
    return rgb(255, 240, 180);
}

constexpr std::array<double, 9> kHzMarks{50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000};

} // namespace

std::vector<std::uint8_t> wav_bytes(const std::vector<std::int16_t>& samples) {
    const auto data = static_cast<std::uint32_t>(samples.size() * 2);
    std::vector<std::uint8_t> out;
    out.reserve(44 + data);
    put_tag(out, "RIFF");
    put_u32(out, 36 + data);
    put_tag(out, "WAVE");
    put_tag(out, "fmt ");
    constexpr auto kRateU = static_cast<std::uint32_t>(kSampleRate);
    put_u32(out, 16);         // the format chunk's size
    put_u16(out, 1);          // PCM
    put_u16(out, 1);          // mono
    put_u32(out, kRateU);     // samples a second
    put_u32(out, kRateU * 2); // bytes a second
    put_u16(out, 2);          // bytes a frame
    put_u16(out, 16);         // bits a sample
    put_tag(out, "data");
    put_u32(out, data);
    for (const std::int16_t s : samples) {
        put_u16(out, static_cast<std::uint16_t>(s));
    }
    return out;
}

SoundNumbers sound_numbers(const std::vector<std::int16_t>& samples) {
    SoundNumbers n;
    n.seconds = static_cast<double>(samples.size()) / kRate;
    if (samples.empty()) {
        return n;
    }
    double sum = 0.0;
    for (const std::int16_t s : samples) {
        const int a = std::abs(static_cast<int>(s));
        n.peak = std::max(n.peak, a);
        n.at_full += a >= 32767 ? 1 : 0;
        sum += static_cast<double>(s) * s;
    }
    n.peak_db = db_of(n.peak / kFullScale);
    const double rms = std::sqrt(sum / static_cast<double>(samples.size()));
    n.rms_db = db_of(rms / kFullScale);

    // The spectrum's strongest frequency (between its bins, from the curve through the three at
    // the top) and its middle, both above 20 Hz.
    const std::vector<double> p = average_power(samples);
    const auto first =
        static_cast<std::size_t>(std::ceil(kLowHz * static_cast<double>(kSpectrumN) / kRate));
    std::size_t best = first;
    double total = 0.0;
    double weighted = 0.0;
    for (std::size_t k = first; k < p.size(); ++k) {
        if (p[k] > p[best]) {
            best = k;
        }
        total += p[k];
        weighted += p[k] * bin_hz(static_cast<double>(k), kSpectrumN);
    }
    if (total > 0.0 && p[best] > 0.0) {
        double shift = 0.0;
        if (best > first && best + 1 < p.size()) {
            const double a = std::log(std::max(p[best - 1], 1e-30));
            const double b = std::log(p[best]);
            const double c = std::log(std::max(p[best + 1], 1e-30));
            const double den = a - 2.0 * b + c;
            shift = den < 0.0 ? std::clamp(0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
        }
        n.pitch_hz = bin_hz(static_cast<double>(best) + shift, kSpectrumN);
        n.centre_hz = weighted / total;
    }

    // When it's loudest, and when it has fallen 40 dB from that.
    std::vector<double> blocks;
    for (std::size_t at = 0; at < samples.size(); at += kBlock) {
        const std::size_t end = std::min(samples.size(), at + kBlock);
        double b = 0.0;
        for (std::size_t i = at; i < end; ++i) {
            b += static_cast<double>(samples[i]) * samples[i];
        }
        blocks.push_back(std::sqrt(b / static_cast<double>(end - at)));
    }
    const auto loudest =
        static_cast<std::size_t>(std::max_element(blocks.begin(), blocks.end()) - blocks.begin());
    n.loudest_s = (static_cast<double>(loudest) + 0.5) * kBlockS;
    for (std::size_t b = loudest + 1; b < blocks.size(); ++b) {
        if (blocks[b] < blocks[loudest] / 100.0) {
            n.fallen_s = static_cast<double>(b) * kBlockS;
            break;
        }
    }
    return n;
}

std::string numbers_line(std::string_view name, const SoundNumbers& n, bool loop) {
    std::string line(name);
    line += loop ? "  loop (preview)" : "  one-shot";
    line += "  length " + fixed(n.seconds, 3) + " s";
    line += "  peak " + fixed(n.peak_db, 1) + " dBFS";
    if (n.at_full > 0) {
        line += " (" + std::to_string(n.at_full) + " samples at full scale)";
    }
    line += "  rms " + fixed(n.rms_db, 1) + " dBFS";
    line += "  pitch " + fixed(n.pitch_hz, 0) + " Hz";
    line += "  centre " + fixed(n.centre_hz, 0) + " Hz";
    line += "  loudest at " + fixed(n.loudest_s, 3) + " s";
    line += n.fallen_s >= 0.0 ? "  down 40 dB by " + fixed(n.fallen_s, 3) + " s"
                              : std::string("  never down 40 dB");
    return line;
}

std::vector<WaveColumn> wave_columns(const std::vector<std::int16_t>& samples, int columns) {
    std::vector<WaveColumn> out(static_cast<std::size_t>(std::max(0, columns)));
    if (samples.empty()) {
        return out;
    }
    const std::size_t n = samples.size();
    for (std::size_t c = 0; c < out.size(); ++c) {
        const std::size_t from = c * n / out.size();
        const std::size_t to = std::max(from + 1, (c + 1) * n / out.size());
        WaveColumn w{samples[std::min(from, n - 1)], samples[std::min(from, n - 1)]};
        for (std::size_t i = from; i < to && i < n; ++i) {
            w.low = std::min(w.low, samples[i]);
            w.high = std::max(w.high, samples[i]);
        }
        out[c] = w;
    }
    return out;
}

Canvas sound_picture(std::string_view title, const std::vector<std::int16_t>& samples,
                     const SoundNumbers& n) {
    Canvas c(kSheetW, kSheetH);
    c.clear(kBack);
    constexpr int kLeft = 64;
    constexpr int kWidth = 1000;
    text(c, kLeft, 12, title, kTitle, 3);
    std::string sums = fixed(n.seconds, 3) + " S   PEAK " + fixed(n.peak_db, 1) + " DBFS   RMS " +
                       fixed(n.rms_db, 1) + " DBFS   PITCH " + fixed(n.pitch_hz, 0) +
                       " HZ   CENTRE " + fixed(n.centre_hz, 0) + " HZ   LOUDEST " +
                       fixed(n.loudest_s, 3) + " S   -40 DB " +
                       (n.fallen_s >= 0.0 ? "BY " + fixed(n.fallen_s, 3) + " S" : "NEVER");
    text(c, kLeft, 36, sums, kInk);
    if (n.at_full > 0) {
        text(c, kLeft, 50, std::to_string(n.at_full) + " SAMPLES AT FULL SCALE", kWarn);
    }

    // The waveform: full scale at the panel's top and bottom, its middle the zero line.
    constexpr int kWaveTop = 66;
    constexpr int kWaveH = 200;
    c.fill({kLeft, kWaveTop, kWidth, kWaveH}, kPanel);
    const auto y_of = [](int s) {
        return kWaveTop + kWaveH / 2 -
               static_cast<int>(std::lround(static_cast<double>(s) / kFullScale * (kWaveH / 2)));
    };
    for (const double share : {0.5, -0.5}) {
        const int y = y_of(static_cast<int>(share * kFullScale));
        for (int x = kLeft; x < kLeft + kWidth; x += 4) {
            c.put(x, y, kGrid);
        }
    }
    c.fill({kLeft, kWaveTop + kWaveH / 2, kWidth, 1}, kGrid);
    const std::vector<WaveColumn> cols = wave_columns(samples, kWidth);
    for (std::size_t i = 0; i < cols.size(); ++i) {
        const int x = kLeft + static_cast<int>(i);
        const int top = std::clamp(y_of(cols[i].high), kWaveTop, kWaveTop + kWaveH - 1);
        const int bottom = std::clamp(y_of(cols[i].low), kWaveTop, kWaveTop + kWaveH - 1);
        c.fill({x, top, 1, bottom - top + 1}, kWave);
    }
    text(c, 8, kWaveTop - 4, "FULL", kDim);
    text(c, 8, kWaveTop + kWaveH / 2 - 4, "0", kDim);
    // Seconds along it.
    for (int tick = 0; tick <= 4; ++tick) {
        const int x = kLeft + tick * (kWidth - 1) / 4;
        c.fill({x, kWaveTop + kWaveH, 1, 4}, kDim);
        const std::string label = fixed(n.seconds * tick / 4.0, 3) + " S";
        const int w = text_w(label);
        text(c, std::clamp(x - w / 2, kLeft, kLeft + kWidth - w), kWaveTop + kWaveH + 8, label,
             kDim);
    }

    // The spectrum over time.
    constexpr int kGramTop = 302;
    constexpr int kGramH = 240;
    if (!samples.empty()) {
        const double length = static_cast<double>(samples.size());
        for (int x = 0; x < kWidth; ++x) {
            const double middle = (x + 0.5) / kWidth * length;
            const std::vector<double> p =
                frame_power(samples,
                            static_cast<std::ptrdiff_t>(std::lround(middle)) -
                                static_cast<std::ptrdiff_t>(kSpectrogramN / 2),
                            kSpectrogramN);
            for (int row = 0; row < kGramH; ++row) {
                const double lo = hz_at(kGramH - 1 - row, kGramH);
                const double hi = hz_at(kGramH - row, kGramH);
                const double db =
                    10.0 * std::log10(std::max(1e-12, band_power(p, kSpectrogramN, lo, hi)));
                c.put(kLeft + x, kGramTop + row, heat(db));
            }
        }
    } else {
        c.fill({kLeft, kGramTop, kWidth, kGramH}, kPanel);
    }
    for (const double hz : kHzMarks) {
        const int y = kGramTop + kGramH - 1 - static_cast<int>(std::lround(log_place(hz, kGramH)));
        c.fill({kLeft - 4, y, 4, 1}, kDim);
        const std::string label = hz_label(hz);
        text(c, kLeft - 6 - text_w(label), y - 4, label, kDim);
    }
    text(c, kLeft, kGramTop + kGramH + 6, "SPECTRUM OVER TIME (BRIGHTER IS LOUDER, -90 DB TO 0)",
         kDim);

    // The spectrum as a whole.
    constexpr int kSpecTop = 580;
    constexpr int kSpecH = 180;
    c.fill({kLeft, kSpecTop, kWidth, kSpecH}, kPanel);
    for (int db = 0; db >= -100; db -= 20) {
        const int y = kSpecTop + (-db) * (kSpecH - 1) / 100;
        for (int x = kLeft; x < kLeft + kWidth; x += 4) {
            c.put(x, y, kGrid);
        }
        const std::string label = std::to_string(db);
        text(c, kLeft - 6 - text_w(label), y - 4, label, kDim);
    }
    if (!samples.empty()) {
        const std::vector<double> p = average_power(samples);
        for (int x = 0; x < kWidth; ++x) {
            const double lo = hz_at(x, kWidth);
            const double hi = hz_at(x + 1, kWidth);
            const double db = 10.0 * std::log10(std::max(1e-12, band_power(p, kSpectrumN, lo, hi)));
            const int h = static_cast<int>(
                std::lround(std::clamp((db + 100.0) / 100.0, 0.0, 1.0) * (kSpecH - 1)));
            if (h > 0) {
                c.fill({kLeft + x, kSpecTop + kSpecH - h, 1, h}, kWave);
            }
        }
    }
    for (const double hz : kHzMarks) {
        const int x = kLeft + static_cast<int>(std::lround(log_place(hz, kWidth)));
        c.fill({x, kSpecTop + kSpecH, 1, 4}, kDim);
        const std::string label = hz_label(hz);
        text(c, x - text_w(label) / 2, kSpecTop + kSpecH + 8, label, kDim);
    }
    if (n.pitch_hz >= kLowHz) {
        const int x = kLeft + static_cast<int>(std::lround(log_place(n.pitch_hz, kWidth)));
        c.fill({x, kSpecTop, 1, kSpecH}, kMark);
        text(c, std::min(x + 4, kLeft + kWidth - 60), kSpecTop + 4, hz_label(n.pitch_hz), kMark);
    }
    text(c, kLeft + kWidth - text_w("SPECTRUM (DB)"), kSpecTop - 14, "SPECTRUM (DB)", kDim);
    return c;
}

} // namespace wof
