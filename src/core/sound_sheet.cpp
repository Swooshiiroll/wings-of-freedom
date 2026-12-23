#include "core/sound_sheet.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <utility>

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
constexpr std::size_t kPulseN = 65536; // the pulse spectrum: 0.73 Hz a bin, 1.37 s a frame
constexpr double kPulseShowHz = 1600.0;
constexpr double kPulseCapDb = 30.0;   // a line's clearness counts up to this
constexpr double kPulseTieDb = 3.0;    // lines this near the clearest are ranked by strength
constexpr std::size_t kPulseNear = 16; // a line's neighbourhood: at least this many bins each way

std::uint32_t get_u16(std::span<const std::uint8_t> b, std::size_t at) {
    return static_cast<std::uint32_t>(b[at]) | (static_cast<std::uint32_t>(b[at + 1]) << 8u);
}

std::uint32_t get_u32(std::span<const std::uint8_t> b, std::size_t at) {
    return get_u16(b, at) | (get_u16(b, at + 2) << 16u);
}

bool tag_at(std::span<const std::uint8_t> b, std::size_t at, std::string_view tag) {
    if (at + tag.size() > b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < tag.size(); ++i) {
        if (b[at + i] != static_cast<std::uint8_t>(tag[i])) {
            return false;
        }
    }
    return true;
}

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

// A Hann window's weight at sample i of n.
double hann(std::size_t i, std::size_t n) {
    return n < 2 ? 1.0
                 : 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) /
                                        static_cast<double>(n - 1));
}

// The median of p's bins from `from` to `to` (both in), `scratch` reused between calls.
double median_of(const std::vector<double>& p, std::size_t from, std::size_t to,
                 std::vector<double>& scratch) {
    scratch.assign(p.begin() + static_cast<std::ptrdiff_t>(from),
                   p.begin() + static_cast<std::ptrdiff_t>(to) + 1);
    const auto middle = scratch.begin() + static_cast<std::ptrdiff_t>(scratch.size() / 2);
    std::nth_element(scratch.begin(), middle, scratch.end());
    return *middle;
}

// ---- The engine measures ----
// Kept to the definitions of the scratch analysis behind design/sound_engine_model.md (its table
// of recordings against pre.6), so the same window of the same recording gives its numbers.

constexpr double kMeasureMaxSeconds = 30.0; // a longer stretch is measured over its start
constexpr std::size_t kMeasureSpectrumN = 8192;
constexpr std::size_t kMeasureEnvelopeN = 65536;
constexpr double kNan = std::numeric_limits<double>::quiet_NaN();

std::size_t pow2_at_least(std::size_t n) {
    std::size_t m = 1;
    while (m < n) {
        m <<= 1u;
    }
    return m;
}

void inverse_fft(std::vector<std::complex<double>>& a) {
    for (std::complex<double>& v : a) {
        v = std::conj(v);
    }
    fft(a);
    const auto n = static_cast<double>(a.size());
    for (std::complex<double>& v : a) {
        v = std::conj(v) / n;
    }
}

// A periodic Hann window's weight at i of n.
double hann_periodic(std::size_t i, std::size_t n) {
    return 0.5 -
           0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(n));
}

// The averaged power spectrum of x in frames of n (periodic Hann, half overlapping, whole frames
// only); a stretch shorter than a frame is windowed over its own length and padded with silence.
std::vector<double> psd(const std::vector<double>& x, std::size_t n) {
    std::vector<double> acc(n / 2 + 1, 0.0);
    std::vector<std::complex<double>> a(n);
    std::vector<double> w(n);
    for (std::size_t i = 0; i < n; ++i) {
        w[i] = hann_periodic(i, n);
    }
    int frames = 0;
    for (std::size_t s = 0; s + n <= x.size(); s += n / 2) {
        for (std::size_t i = 0; i < n; ++i) {
            a[i] = x[s + i] * w[i];
        }
        fft(a);
        for (std::size_t k = 0; k < acc.size(); ++k) {
            acc[k] += std::norm(a[k]);
        }
        ++frames;
    }
    if (frames == 0) {
        for (std::size_t i = 0; i < n; ++i) {
            a[i] = i < x.size() ? x[i] * hann_periodic(i, x.size()) : 0.0;
        }
        fft(a);
        for (std::size_t k = 0; k < acc.size(); ++k) {
            acc[k] += std::norm(a[k]);
        }
        frames = 1;
    }
    for (double& v : acc) {
        v /= frames;
    }
    return acc;
}

// x through a band-pass from lo to hi Hz (raised-cosine edges 10% wide), by a mask on its whole
// spectrum; `envelope`: the size of the band's analytic signal (its loudness over time).
std::vector<double> band(const std::vector<double>& x, double lo, double hi, bool envelope) {
    if (x.empty()) {
        return {};
    }
    const std::size_t n = pow2_at_least(x.size());
    std::vector<std::complex<double>> a(n);
    for (std::size_t i = 0; i < x.size(); ++i) {
        a[i] = x[i];
    }
    fft(a);
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t kk = k <= n / 2 ? k : n - k;
        const double f = static_cast<double>(kk) * kRate / static_cast<double>(n);
        double g = 0.0;
        if (f >= lo && f <= hi) {
            g = 1.0;
        } else if (f < lo && f > lo * 0.9) {
            g = 0.5 - 0.5 * std::cos(std::numbers::pi * (f - lo * 0.9) / (lo * 0.1));
        } else if (f > hi && f < hi * 1.1) {
            g = 0.5 + 0.5 * std::cos(std::numbers::pi * (f - hi) / (hi * 0.1));
        }
        if (envelope) {
            if (k > n / 2) {
                g = 0.0;
            } else if (k > 0 && k < n / 2) {
                g *= 2.0;
            }
        }
        a[k] *= g;
    }
    inverse_fft(a);
    std::vector<double> y(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        y[i] = envelope ? std::abs(a[i]) : a[i].real();
    }
    return y;
}

double median_value(std::vector<double> v) {
    if (v.empty()) {
        return 1e-30;
    }
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

double mean_of(const std::vector<double>& v) {
    double sum = 0.0;
    for (const double a : v) {
        sum += a;
    }
    return v.empty() ? kNan : sum / static_cast<double>(v.size());
}

// The strongest bin within two of frequency f in spectrum s (bins d Hz apart).
double peak_near(const std::vector<double>& s, double f, double d) {
    const long k = std::lround(f / d);
    double pk = 0.0;
    for (long j = k - 2; j <= k + 2; ++j) {
        if (j > 0 && j < static_cast<long>(s.size())) {
            pk = std::max(pk, s[static_cast<std::size_t>(j)]);
        }
    }
    return pk;
}

// How far the line at f stands above the median of its neighbourhood (8% of f each way, 6 Hz at
// least, leaving out the three bins either side of it), dB.
double line_db(const std::vector<double>& s, double f, double d) {
    const long k = std::lround(f / d);
    const double pk = peak_near(s, f, d);
    std::vector<double> nb;
    const double span = std::max(f * 0.08, 6.0);
    const auto from = static_cast<long>((f - span) / d);
    const auto to = static_cast<long>((f + span) / d);
    for (long j = from; j <= to; ++j) {
        if (j > 0 && j < static_cast<long>(s.size()) && std::abs(j - k) > 3) {
            nb.push_back(s[static_cast<std::size_t>(j)]);
        }
    }
    return 10.0 * std::log10(pk / median_value(std::move(nb)));
}

// v to `places`, never "-0"; "-" for what wasn't measured. `sign`: "+7" for 7.
std::string measured(double v, int places, bool sign = false) {
    if (!std::isfinite(v)) {
        return "-";
    }
    if (std::abs(v) < 0.5 * std::pow(10.0, -places)) {
        v = 0.0;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, sign ? "%+.*f" : "%.*f", places, v);
    return buf;
}

std::string signed_measured(double v, int places) {
    return measured(v, places, true);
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
constexpr Colour kRef = rgb(110, 200, 255); // mark_hz and its multiples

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

WavRead read_wav(std::span<const std::uint8_t> b) {
    WavRead out;
    const auto refuse = [&out](const std::string& why) {
        out.samples.clear();
        out.error = why;
        return out;
    };
    if (tag_at(b, 0, "RF64")) {
        return refuse("an RF64 WAV (over 4 GB): cut it shorter");
    }
    if (b.size() < 12 || !tag_at(b, 0, "RIFF") || !tag_at(b, 8, "WAVE")) {
        return refuse("not a WAV file (no RIFF/WAVE header)");
    }
    bool have_fmt = false;
    bool have_data = false;
    std::uint32_t format = 0;
    std::uint32_t channels = 0;
    std::uint32_t rate = 0;
    std::uint32_t align = 0;
    std::uint32_t bits = 0;
    std::size_t data_at = 0;
    std::size_t data_size = 0;
    std::size_t at = 12;
    while (at + 8 <= b.size()) {
        std::size_t size = get_u32(b, at + 4);
        const std::size_t body = at + 8;
        const std::size_t left = b.size() - body;
        if (tag_at(b, at, "data")) {
            // A streamed WAV (ffmpeg writing to a pipe) says 0xffffffff: the data runs to the end.
            if (size == 0xffffffffu) {
                size = left;
            }
            if (size > left) {
                return refuse("its data runs past the file's end (cut short?)");
            }
            data_at = body;
            data_size = size;
            have_data = true;
        } else if (size > left) {
            return refuse("a chunk runs past the file's end (cut short?)");
        } else if (tag_at(b, at, "fmt ")) {
            if (size < 16) {
                return refuse("its fmt chunk is too short");
            }
            format = get_u16(b, body);
            channels = get_u16(b, body + 2);
            rate = get_u32(b, body + 4);
            align = get_u16(b, body + 12);
            bits = get_u16(b, body + 14);
            if (format == 0xfffeu) {
                // WAVE_FORMAT_EXTENSIBLE: the real format is its sub-format GUID's first two bytes.
                if (size < 40) {
                    return refuse("its extensible fmt chunk is too short");
                }
                format = get_u16(b, body + 24);
            }
            have_fmt = true;
        }
        at = body + size + (size & 1u); // chunks are padded to an even size
    }
    if (!have_fmt) {
        return refuse("no fmt chunk");
    }
    if (!have_data) {
        return refuse("no data chunk");
    }
    // Every way it isn't 16-bit PCM mono at 48 kHz, in one message.
    std::string wrong;
    const auto add = [&wrong](const std::string& what) {
        wrong += (wrong.empty() ? "" : ", ") + what;
    };
    if (format == 3) {
        add("floating-point samples");
    } else if (format != 1) {
        add("not PCM (format " + std::to_string(format) + ")");
    } else if (bits != 16) {
        add(std::to_string(bits) + "-bit samples");
    }
    if (channels != 1) {
        add(std::to_string(channels) + " channels");
    }
    if (rate != 48000) {
        add(std::to_string(rate) + " samples a second");
    }
    if (wrong.empty() && align != 2) {
        add(std::to_string(align) + " bytes a frame");
    }
    if (!wrong.empty()) {
        return refuse("it has " + wrong +
                      "; needs 16-bit PCM, mono, 48000 samples a second (ffmpeg -i IN -ac 1 "
                      "-ar 48000 -sample_fmt s16 OUT.wav)");
    }
    if (data_size % 2 != 0) {
        return refuse("its data has an odd number of bytes (cut short?)");
    }
    out.samples.resize(data_size / 2);
    for (std::size_t i = 0; i < out.samples.size(); ++i) {
        out.samples[i] = static_cast<std::int16_t>(get_u16(b, data_at + 2 * i));
    }
    return out;
}

double pulse_bin_hz() noexcept {
    return kRate / static_cast<double>(kPulseN);
}

std::vector<double> pulse_spectrum(const std::vector<std::int16_t>& s) {
    std::vector<double> sum(kPulseN / 2 + 1, 0.0);
    if (s.empty()) {
        return sum;
    }
    std::vector<std::complex<double>> a(kPulseN);
    int frames = 0;
    for (std::size_t start = 0;; start += kPulseN / 2) {
        const std::size_t len = std::min(kPulseN, s.size() - start);
        double mean = 0.0;
        for (std::size_t i = 0; i < len; ++i) {
            mean += std::max(0, static_cast<int>(s[start + i]));
        }
        mean /= static_cast<double>(len);
        for (std::size_t i = 0; i < kPulseN; ++i) {
            a[i] =
                i < len ? (std::max(0, static_cast<int>(s[start + i])) - mean) * hann(i, len) : 0.0;
        }
        fft(a);
        for (std::size_t k = 0; k < sum.size(); ++k) {
            sum[k] += std::norm(a[k]);
        }
        ++frames;
        if (start + kPulseN >= s.size()) {
            break;
        }
    }
    for (double& v : sum) {
        v /= frames;
    }
    return sum;
}

PulseLine pulse_line(const std::vector<double>& p) {
    PulseLine line;
    if (p.size() < 3) {
        return line;
    }
    const double per = pulse_bin_hz();
    const auto lo =
        std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(kPulseLowHz / per)));
    const std::size_t hi =
        std::min(p.size() - 2, static_cast<std::size_t>(std::floor(kPulseHighHz / per)));
    double most = 0.0;
    for (std::size_t k = lo; k <= hi; ++k) {
        most = std::max(most, p[k]);
    }
    if (most <= 0.0) {
        return line;
    }
    // Each local peak's clearness: how far it stands above its neighbourhood's median.
    struct Peak {
        std::size_t k;
        double db;
    };
    std::vector<Peak> peaks;
    std::vector<double> scratch;
    for (std::size_t k = lo; k <= hi; ++k) {
        if (!(p[k] > p[k - 1] && p[k] >= p[k + 1])) {
            continue;
        }
        const std::size_t near = std::max(kPulseNear, k / 8);
        const double floor =
            median_of(p, k > near ? k - near : 0, std::min(p.size() - 1, k + near), scratch);
        const double db = 10.0 * std::log10(p[k] / std::max(floor, most * 1e-15));
        if (db >= kPulseLineDb) {
            peaks.push_back({k, db});
        }
    }
    if (peaks.empty()) {
        return line;
    }
    double clearest = 0.0;
    for (const Peak& pk : peaks) {
        clearest = std::max(clearest, std::min(pk.db, kPulseCapDb));
    }
    const Peak* best = nullptr;
    for (const Peak& pk : peaks) {
        if (std::min(pk.db, kPulseCapDb) >= clearest - kPulseTieDb &&
            (best == nullptr || p[pk.k] > p[best->k])) {
            best = &pk;
        }
    }
    // Between its bins, from the curve through the three at the top.
    const double a = std::log(std::max(p[best->k - 1], most * 1e-30));
    const double b = std::log(p[best->k]);
    const double c = std::log(std::max(p[best->k + 1], most * 1e-30));
    const double den = a - 2.0 * b + c;
    const double shift = den < 0.0 ? std::clamp(0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
    line.hz = (static_cast<double>(best->k) + shift) * per;
    line.db = best->db;
    return line;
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

    const PulseLine pulse = pulse_line(pulse_spectrum(samples));
    n.pulse_hz = pulse.hz;
    n.pulse_db = pulse.db;
    return n;
}

double band_share_db(const std::vector<std::int16_t>& s, double lo_hz, double hi_hz) {
    const std::vector<double> p = average_power(s);
    double total = 0.0;
    double band = 0.0;
    for (std::size_t k = 0; k < p.size(); ++k) {
        const double f = bin_hz(static_cast<double>(k), kSpectrumN);
        if (f >= kLowHz) {
            total += p[k];
            band += f >= lo_hz && f < hi_hz ? p[k] : 0.0;
        }
    }
    return total > 0.0 && band > 0.0 ? 10.0 * std::log10(band / total) : kSilentDb;
}

double shot_centre_hz(const std::vector<std::int16_t>& s, std::size_t at) {
    // The shot's start 5 ms before the frame's middle, where the window is near 1 for its first
    // 10 ms (a frame starting at the sound's start would weigh its front at nearly nothing).
    constexpr auto kBefore = static_cast<std::ptrdiff_t>(kSpectrumN / 2 - kSampleRate / 200);
    const std::vector<double> p =
        frame_power(s, static_cast<std::ptrdiff_t>(at) - kBefore, kSpectrumN);
    double total = 0.0;
    double weighted = 0.0;
    for (std::size_t k = 0; k < p.size(); ++k) {
        const double f = bin_hz(static_cast<double>(k), kSpectrumN);
        if (f >= kLowHz) {
            total += p[k];
            weighted += p[k] * f;
        }
    }
    return total > 0.0 ? weighted / total : 0.0;
}

Ringing ringing(const std::vector<std::int16_t>& s, double from_s) {
    const std::vector<double> p =
        frame_power(s, static_cast<std::ptrdiff_t>(std::lround(from_s * kSampleRate)), kSpectrumN);
    Ringing r;
    double sum = 0.0;
    double logs = 0.0;
    double strongest = 0.0;
    int bins = 0;
    for (std::size_t k = 0; k < p.size(); ++k) {
        const double f = bin_hz(static_cast<double>(k), kSpectrumN);
        if (f < 300.0) {
            continue;
        }
        if (p[k] > strongest) {
            strongest = p[k];
            r.hz = f;
        }
        if (f < 4000.0) {
            // (a floor far under a sample's last bit, so silence has a logarithm)
            sum += p[k] + 1e-12;
            logs += std::log10(p[k] + 1e-12);
            ++bins;
        }
    }
    r.db = bins > 0 ? 10.0 * (std::log10(sum / bins) - logs / bins) : 0.0;
    return r;
}

double lines_share(const std::vector<std::int16_t>& s, double from_s) {
    constexpr int kLines = 5;
    constexpr std::size_t kReach = 2; // bins either side of a line's own
    std::vector<double> p =
        frame_power(s, static_cast<std::ptrdiff_t>(std::lround(from_s * kSampleRate)), kSpectrumN);
    const auto bin = [](double hz) {
        return static_cast<std::size_t>(std::lround(hz * static_cast<double>(kSpectrumN) / kRate));
    };
    const std::size_t lo = bin(300.0);
    const std::size_t hi = bin(10'000.0);
    double all = 0.0;
    for (std::size_t k = lo; k < hi; ++k) {
        all += p[k];
    }
    double held = 0.0;
    for (int n = 0; n < kLines; ++n) {
        const auto first = p.begin() + static_cast<std::ptrdiff_t>(lo);
        const auto last = p.begin() + static_cast<std::ptrdiff_t>(hi);
        const auto at = static_cast<std::size_t>(std::max_element(first, last) - p.begin());
        for (std::size_t k = std::max(lo, at - kReach); k <= std::min(hi - 1, at + kReach); ++k) {
            held += p[k];
            p[k] = 0.0;
        }
    }
    return all > 0.0 ? held / all : 0.0;
}

double held_note_db(const std::vector<std::int16_t>& s, double from_s) {
    const auto bin = [](double hz) {
        return static_cast<std::size_t>(std::lround(hz * static_cast<double>(kSpectrumN) / kRate));
    };
    std::vector<double> mean;
    double first = 0.0;
    for (auto at = static_cast<std::ptrdiff_t>(std::lround(from_s * kSampleRate));
         at + static_cast<std::ptrdiff_t>(kSpectrumN) <= static_cast<std::ptrdiff_t>(s.size());
         at += static_cast<std::ptrdiff_t>(kSpectrumN / 2)) {
        const std::vector<double> p = frame_power(s, at, kSpectrumN);
        double all = 0.0;
        for (const double v : p) {
            all += v;
        }
        if (all <= 0.0 || all < first * 1e-5) {
            break;
        }
        first = first > 0.0 ? first : all;
        mean.resize(p.size(), 0.0);
        for (std::size_t k = 0; k < p.size(); ++k) {
            mean[k] += p[k] / all;
        }
    }
    double most = 0.0;
    for (std::size_t k = bin(80.0); k < bin(5000.0) && k < mean.size(); ++k) {
        const auto near = static_cast<std::size_t>(std::lround(static_cast<double>(k) * 0.26));
        const std::size_t reach = std::max<std::size_t>(3, near);
        const std::size_t lo = k > reach ? k - reach : 1;
        const std::size_t hi = std::min(mean.size(), k + reach + 1);
        std::vector<double> round(mean.begin() + static_cast<std::ptrdiff_t>(lo),
                                  mean.begin() + static_cast<std::ptrdiff_t>(hi));
        const auto middle = round.begin() + static_cast<std::ptrdiff_t>(round.size() / 2);
        std::nth_element(round.begin(), middle, round.end());
        most = *middle > 0.0 ? std::max(most, mean[k] / *middle) : most;
    }
    return most > 0.0 ? 10.0 * std::log10(most) : 0.0;
}

double biggest_step(const std::vector<std::int16_t>& s, std::size_t from) {
    int peak = 0;
    int step = 0;
    int before = 0; // (silence before its first)
    for (std::size_t i = 0; i < s.size(); ++i) {
        const int x = s[i];
        peak = std::max(peak, std::abs(x));
        step = i >= from ? std::max(step, std::abs(x - before)) : step;
        before = x;
    }
    return peak > 0 ? static_cast<double>(step) / peak : 0.0;
}

double shot_rate_hz(const std::vector<std::int16_t>& s, double lo_hz, double hi_hz) {
    constexpr std::size_t kStep = kSampleRate / 2000; // half a millisecond
    const std::size_t n = s.size() / kStep;
    if (n < 16 || lo_hz <= 0.0 || hi_hz <= lo_hz) {
        return 0.0;
    }
    std::vector<double> env(n);
    double mean = 0.0;
    for (std::size_t k = 0; k < n; ++k) {
        double sum = 0.0;
        for (std::size_t i = k * kStep; i < (k + 1) * kStep; ++i) {
            sum += static_cast<double>(s[i]) * s[i];
        }
        env[k] = std::sqrt(sum / static_cast<double>(kStep));
        mean += env[k];
    }
    mean /= static_cast<double>(n);
    for (double& e : env) {
        e -= mean;
    }
    const double per_s = kRate / static_cast<double>(kStep);
    const std::size_t most = n / 2;
    const auto lag_lo = std::max<std::size_t>(2, static_cast<std::size_t>(per_s / hi_hz));
    const std::size_t lag_hi =
        std::min(most - 1, static_cast<std::size_t>(std::ceil(per_s / lo_hz)));
    if (lag_hi <= lag_lo + 2) {
        return 0.0;
    }
    // The envelope against itself, each lag's sum over the overlap it has.
    std::vector<double> r(most + 1, 0.0);
    for (std::size_t lag = 0; lag <= most; ++lag) {
        double sum = 0.0;
        for (std::size_t i = 0; i + lag < n; ++i) {
            sum += env[i] * env[i + lag];
        }
        r[lag] = sum / static_cast<double>(n - lag);
    }
    double best = 0.0;
    for (std::size_t lag = lag_lo; lag <= lag_hi; ++lag) {
        best = std::max(best, r[lag]);
    }
    if (r[0] <= 0.0 || best < 0.3 * r[0]) {
        return 0.0;
    }
    std::size_t first = 0;
    for (std::size_t lag = lag_lo; lag <= lag_hi && first == 0; ++lag) {
        if (r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1] && r[lag] >= 0.85 * best) {
            first = lag;
        }
    }
    if (first == 0) {
        return 0.0;
    }
    // Between its steps, from the curve through the three at the top.
    const auto refined = [&r](std::size_t lag) {
        const double a = r[lag - 1];
        const double b = r[lag];
        const double c = r[lag + 1];
        const double den = a - 2.0 * b + c;
        const double shift = den < 0.0 ? std::clamp(0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
        return static_cast<double>(lag) + shift;
    };
    // Along its multiples: each one's peak near k times the period, the period the best line
    // through them all and 0.
    double period = refined(first);
    double num = 0.0;
    double den = 0.0;
    for (int k = 1;; ++k) {
        const double at = period * k;
        const auto reach = static_cast<std::size_t>(0.1 * period) + 2;
        const auto centre = static_cast<std::size_t>(std::lround(at));
        if (centre + reach + 1 > most || centre < reach + 1) {
            break;
        }
        std::size_t peak = centre - reach;
        for (std::size_t lag = centre - reach; lag <= centre + reach; ++lag) {
            peak = r[lag] > r[peak] ? lag : peak;
        }
        if (peak == centre - reach || peak == centre + reach) {
            break; // no peak there: the multiples have blurred away
        }
        num += k * refined(peak);
        den += static_cast<double>(k) * k;
        if (k == 1) {
            period = num / den;
        }
    }
    return den > 0.0 ? per_s * den / num : per_s / period;
}

std::string numbers_line(std::string_view name, const SoundNumbers& n, bool loop) {
    // A string_view, so it isn't taken for a bool.
    return numbers_line(name, n, std::string_view(loop ? "loop (preview)" : "one-shot"));
}

std::string numbers_line(std::string_view name, const SoundNumbers& n, std::string_view kind) {
    std::string line(name);
    line += "  ";
    line += kind;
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
    line += n.pulse_hz > 0.0
                ? "  pulse " + fixed(n.pulse_hz, 1) + " Hz (+" + fixed(n.pulse_db, 0) + " dB)"
                : std::string("  pulse none");
    return line;
}

double third_octave_hz(int band_index) noexcept {
    return 1000.0 * std::pow(2.0, static_cast<double>(band_index - 17) / 3.0);
}

EngineMeasures engine_measures(const std::vector<std::int16_t>& samples, double guess_hz,
                               int cylinders) {
    EngineMeasures m;
    m.guess_hz = guess_hz;
    m.cylinders = cylinders;
    for (double* v :
         {&m.firing_hz,   &m.pulse_db,     &m.r_firing,         &m.r_two,        &m.r_half,
          &m.r_cycle,     &m.wander,       &m.pulse_cv,         &m.cv_fixed,     &m.cv_random,
          &m.interval_sd, &m.comb_mean,    &m.comb_max,         &m.rms_db,       &m.centre_hz,
          &m.above_2k_db, &m.above_4k_db,  &m.from_2k_to_5k_db, &m.below_150_db, &m.slope_db,
          &m.flat_low_db, &m.flat_high_db, &m.crest_db,         &m.kurtosis}) {
        *v = kNan;
    }
    m.roughness.fill(kNan);
    m.bands_db.fill(kNan);
    const std::size_t count =
        std::min(samples.size(), static_cast<std::size_t>(kMeasureMaxSeconds * kRate));
    if (count < static_cast<std::size_t>(kSampleRate / 10)) {
        return m;
    }
    std::vector<double> x(count);
    double square = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        x[i] = samples[i] / kFullScale;
        square += x[i] * x[i];
    }
    m.rms_db = 20.0 * std::log10(std::sqrt(square / static_cast<double>(count)));

    // The spectrum: its centre, shares, third octaves, flatness and slope.
    const std::vector<double> p = psd(x, kMeasureSpectrumN);
    const double df = kRate / static_cast<double>(kMeasureSpectrumN);
    double tot = 0.0;
    double mom = 0.0;
    double a2 = 0.0;
    double a4 = 0.0;
    double a25 = 0.0;
    double b150 = 0.0;
    for (std::size_t k = 1; k < p.size(); ++k) {
        const double f = static_cast<double>(k) * df;
        if (f < 20.0) {
            continue;
        }
        tot += p[k];
        mom += p[k] * f;
        a2 += f > 2000.0 ? p[k] : 0.0;
        a4 += f > 4000.0 ? p[k] : 0.0;
        a25 += f > 2000.0 && f <= 5000.0 ? p[k] : 0.0;
        b150 += f < 150.0 ? p[k] : 0.0;
    }
    if (tot > 0.0) {
        m.centre_hz = mom / tot;
        m.above_2k_db = 10.0 * std::log10(a2 / tot);
        m.above_4k_db = 10.0 * std::log10(a4 / tot);
        m.from_2k_to_5k_db = 10.0 * std::log10(a25 / tot);
        m.below_150_db = 10.0 * std::log10(b150 / tot);
        const double sixth = std::pow(2.0, 1.0 / 6.0);
        for (int b = 0; b < kThirdOctaves; ++b) {
            const double c = third_octave_hz(b);
            double s = 0.0;
            for (std::size_t k = 1; k < p.size(); ++k) {
                const double f = static_cast<double>(k) * df;
                s += f >= c / sixth && f < c * sixth ? p[k] : 0.0;
            }
            m.bands_db[static_cast<std::size_t>(b)] = 10.0 * std::log10(s / tot + 1e-20);
        }
        const auto flatness = [&p, df](double lo, double hi) {
            double logs = 0.0;
            double sum = 0.0;
            int n = 0;
            for (std::size_t k = 1; k < p.size(); ++k) {
                const double f = static_cast<double>(k) * df;
                if (f >= lo && f < hi) {
                    logs += std::log(p[k] + 1e-30);
                    sum += p[k];
                    ++n;
                }
            }
            return 10.0 * std::log10(std::exp(logs / n) / (sum / n));
        };
        m.flat_low_db = flatness(100.0, 1000.0);
        m.flat_high_db = flatness(1000.0, 4000.0);
        double sx = 0.0;
        double sy = 0.0;
        double sxx = 0.0;
        double sxy = 0.0;
        int sn = 0;
        for (int b = 0; b < kThirdOctaves; ++b) {
            const double c = third_octave_hz(b);
            if (c < std::max(2.0 * guess_hz, 250.0) || c > 4000.0) {
                continue;
            }
            const double lx = std::log2(c);
            const double ly = m.bands_db[static_cast<std::size_t>(b)];
            sx += lx;
            sy += ly;
            sxx += lx * lx;
            sxy += lx * ly;
            ++sn;
        }
        if (sn > 2) {
            m.slope_db = (sn * sxy - sx * sy) / (sn * sxx - sx * sx);
        }
    }

    // How spiky: the 100-5,000 Hz band's crest and kurtosis.
    {
        const std::vector<double> bp = band(x, 100.0, 5000.0, false);
        double s2 = 0.0;
        double s4 = 0.0;
        double most = 0.0;
        for (const double v : bp) {
            s2 += v * v;
            s4 += v * v * v * v;
            most = std::max(most, std::abs(v));
        }
        const double brms = std::sqrt(s2 / static_cast<double>(bp.size()));
        m.kurtosis = s4 / static_cast<double>(bp.size()) / std::pow(brms, 4.0);
        m.crest_db = 20.0 * std::log10(most / brms);
    }

    // Roughness: each third octave's envelope, chopped at 20-300 Hz (weighted towards 70 Hz).
    constexpr std::array<double, 4> kRoughHz{500.0, 1000.0, 2000.0, 4000.0};
    for (std::size_t i = 0; i < kRoughHz.size(); ++i) {
        const double fc = kRoughHz[i];
        const double sixth = std::pow(2.0, 1.0 / 6.0);
        std::vector<double> ev = band(x, fc / sixth, fc * sixth, true);
        const double mu = mean_of(ev);
        double var = 0.0;
        for (double& v : ev) {
            v -= mu;
            var += v * v;
        }
        var /= static_cast<double>(ev.size());
        const std::vector<double> pm = psd(ev, 16384);
        const double dm = kRate / 16384.0;
        double acc = 0.0;
        double totm = 0.0;
        for (std::size_t k = 1; k < pm.size(); ++k) {
            const double f = static_cast<double>(k) * dm;
            totm += pm[k];
            if (f >= 20.0 && f <= 300.0) {
                acc += (f / 70.0) * std::exp(1.0 - f / 70.0) * pm[k];
            }
        }
        m.roughness[i] = std::sqrt(2.0 * var * acc / (totm + 1e-30)) / (mu + 1e-30);
    }

    if (guess_hz <= 0.0) {
        return m;
    }
    // The envelope (the 100-4,000 Hz band's loudness), its mean taken off, and its spectrum.
    std::vector<double> e0 = band(x, 100.0, 4000.0, true);
    const double emean = mean_of(e0);
    for (double& v : e0) {
        v -= emean;
    }
    const std::vector<double> pe = psd(e0, kMeasureEnvelopeN);
    const double dfe = kRate / static_cast<double>(kMeasureEnvelopeN);
    double f1 = guess_hz;
    {
        double best = -1.0;
        const auto from = static_cast<std::size_t>(guess_hz * 0.85 / dfe);
        const auto to = std::min(pe.size() - 2, static_cast<std::size_t>(guess_hz * 1.15 / dfe));
        for (std::size_t k = std::max<std::size_t>(from, 1); k <= to; ++k) {
            if (pe[k] > best) {
                best = pe[k];
                f1 = static_cast<double>(k) * dfe;
            }
        }
        const auto k = static_cast<std::size_t>(std::lround(f1 / dfe));
        if (k >= 1 && k + 1 < pe.size()) {
            const double a = std::log(pe[k - 1] + 1e-30);
            const double b = std::log(pe[k] + 1e-30);
            const double c = std::log(pe[k + 1] + 1e-30);
            const double d = 0.5 * (a - c) / (a - 2.0 * b + c);
            if (std::isfinite(d) && std::abs(d) < 1.0) {
                f1 += d * dfe;
            }
        }
    }
    m.firing_hz = f1;
    m.pulse_db = line_db(pe, f1, dfe);

    // The comb: the envelope's (and the sound's) lines at every order k x firing / cylinders.
    if (cylinders > 0) {
        const std::vector<double> ps = psd(x, kMeasureEnvelopeN);
        const double h = f1 / cylinders;
        const double firing_peak = peak_near(pe, f1, dfe);
        double non_firing = 0.0;
        int non_firing_n = 0;
        double most = -99.0;
        for (int k = 1; k <= 2 * cylinders; ++k) {
            const double f = k * h;
            if (f < 15.0) {
                m.comb.push_back(kNan);
                m.comb_signal.push_back(kNan);
                m.comb_re_firing.push_back(kNan);
                continue;
            }
            const double db = line_db(pe, f, dfe);
            m.comb.push_back(db);
            m.comb_signal.push_back(line_db(ps, f, dfe));
            m.comb_re_firing.push_back(10.0 * std::log10(peak_near(pe, f, dfe) / firing_peak));
            if (k % cylinders != 0) {
                non_firing += db;
                ++non_firing_n;
                most = std::max(most, db);
            }
        }
        if (non_firing_n > 0) {
            m.comb_mean = non_firing / non_firing_n;
            m.comb_max = most;
        }
    }

    // How alike the envelope is a firing, two, half a cycle and a cycle later: its correlation,
    // low-passed at 1.5 kHz and taken at 6 kHz, the best within 5% of each lag.
    {
        const std::vector<double> low = band(e0, 1.0, 1500.0, false);
        constexpr std::size_t kDec = 8;
        const std::size_t n6 = low.size() / kDec;
        std::vector<double> d6(n6);
        double var0 = 0.0;
        for (std::size_t i = 0; i < n6; ++i) {
            d6[i] = low[i * kDec];
            var0 += d6[i] * d6[i];
        }
        var0 /= static_cast<double>(n6);
        const auto r_at = [&d6, n6, var0](double lag_s) {
            double best = -1.0;
            const long c = std::lround(lag_s * kRate / kDec);
            for (long lag = static_cast<long>(static_cast<double>(c) * 0.95) - 1;
                 lag <= static_cast<long>(static_cast<double>(c) * 1.05) + 1; ++lag) {
                if (lag <= 0 || lag >= static_cast<long>(n6 / 2)) {
                    continue;
                }
                const auto l = static_cast<std::size_t>(lag);
                double s = 0.0;
                for (std::size_t i = 0; i + l < n6; ++i) {
                    s += d6[i] * d6[i + l];
                }
                best = std::max(best, s / static_cast<double>(n6 - l) / var0);
            }
            return best;
        };
        const double t1 = 1.0 / f1;
        m.r_firing = r_at(t1);
        m.r_two = r_at(2.0 * t1);
        if (cylinders > 0) {
            m.r_cycle = r_at(cylinders * t1);
            m.r_half = r_at(cylinders * t1 / 2.0);
        }
    }

    // Each firing's height and interval: the envelope smoothed (to 2.5 x firing), its peak near
    // each period after the last.
    {
        const std::vector<double> sm = band(e0, 1.0, std::min(2.5 * f1, 3000.0), false);
        const long per = std::lround(kRate / f1);
        std::vector<double> heights;
        std::vector<double> intervals;
        long pos = 0;
        double most = -1e9;
        for (long i = 0; i < per && i < static_cast<long>(sm.size()); ++i) {
            if (sm[static_cast<std::size_t>(i)] > most) {
                most = sm[static_cast<std::size_t>(i)];
                pos = i;
            }
        }
        heights.push_back(sm[static_cast<std::size_t>(pos)] + emean);
        long last = pos;
        while (true) {
            const long c = last + per;
            const long lo = c - per / 3;
            const long hi = c + per / 3;
            if (hi >= static_cast<long>(sm.size())) {
                break;
            }
            double mx = -1e9;
            long at = c;
            for (long i = lo; i <= hi; ++i) {
                if (sm[static_cast<std::size_t>(i)] > mx) {
                    mx = sm[static_cast<std::size_t>(i)];
                    at = i;
                }
            }
            heights.push_back(mx + emean);
            intervals.push_back(static_cast<double>(at - last) / static_cast<double>(per));
            last = at;
        }
        const double hm = mean_of(heights);
        double hv = 0.0;
        for (const double v : heights) {
            hv += (v - hm) * (v - hm);
        }
        m.pulse_cv = std::sqrt(hv / static_cast<double>(heights.size())) / hm;
        if (!intervals.empty()) {
            const double im = mean_of(intervals);
            double iv = 0.0;
            for (const double v : intervals) {
                iv += (v - im) * (v - im);
            }
            m.interval_sd = std::sqrt(iv / static_cast<double>(intervals.size()));
        }
        const auto cyl = static_cast<std::size_t>(std::max(cylinders, 0));
        if (cyl > 0 && heights.size() > 4 * cyl) {
            std::vector<double> gm(cyl, 0.0);
            std::vector<double> gv(cyl, 0.0);
            std::vector<int> gc(cyl, 0);
            for (std::size_t i = 0; i < heights.size(); ++i) {
                gm[i % cyl] += heights[i];
                ++gc[i % cyl];
            }
            for (std::size_t j = 0; j < cyl; ++j) {
                gm[j] /= gc[j];
            }
            for (std::size_t i = 0; i < heights.size(); ++i) {
                gv[i % cyl] += (heights[i] - gm[i % cyl]) * (heights[i] - gm[i % cyl]);
            }
            double within = 0.0;
            for (std::size_t j = 0; j < cyl; ++j) {
                within += gv[j] / gc[j];
            }
            within /= static_cast<double>(cyl);
            const double gmm = mean_of(gm);
            double between = 0.0;
            for (const double v : gm) {
                between += (v - gmm) * (v - gmm);
            }
            between /= static_cast<double>(cyl);
            // The groups' spread has a share within / count of the random part in it.
            const double per_group = static_cast<double>(heights.size()) / static_cast<double>(cyl);
            m.cv_fixed = std::sqrt(std::max(0.0, between - within / per_group)) / hm;
            m.cv_random = std::sqrt(within) / hm;
        }
    }

    // Wander: the firing line found in each half second (half-overlapping), its spread.
    {
        std::vector<double> lines;
        constexpr auto kFrame = static_cast<std::size_t>(kSampleRate / 2);
        const double d32 = kRate / 32768.0;
        std::vector<double> seg(kFrame);
        for (std::size_t s = 0; s + kFrame <= e0.size(); s += kFrame / 2) {
            std::copy(e0.begin() + static_cast<std::ptrdiff_t>(s),
                      e0.begin() + static_cast<std::ptrdiff_t>(s + kFrame), seg.begin());
            const std::vector<double> ps = psd(seg, 32768);
            double best = -1.0;
            double at = f1;
            const auto to = std::min(ps.size() - 1, static_cast<std::size_t>(f1 * 1.08 / d32));
            for (auto k = static_cast<std::size_t>(f1 * 0.92 / d32); k <= to; ++k) {
                if (ps[k] > best) {
                    best = ps[k];
                    at = static_cast<double>(k) * d32;
                }
            }
            lines.push_back(at);
        }
        if (lines.size() >= 2) {
            const double fm = mean_of(lines);
            double fv = 0.0;
            for (const double v : lines) {
                fv += (v - fm) * (v - fm);
            }
            m.wander = std::sqrt(fv / static_cast<double>(lines.size())) / fm;
        }
    }
    return m;
}

std::string measures_lines(const EngineMeasures& m) {
    std::string out;
    if (m.guess_hz > 0.0) {
        out += "  measures: firing " + measured(m.firing_hz, 1) + " Hz (near " +
               measured(m.guess_hz, 1) + ")  pulse " + signed_measured(m.pulse_db, 0) +
               " dB  r(T) " + measured(m.r_firing, 2) + "  r(2T) " + measured(m.r_two, 2) +
               "  r(half) " + measured(m.r_half, 2) + "  r(cycle) " + measured(m.r_cycle, 2) +
               "  wander " + measured(m.wander * 100.0, 2) + "%  heights cv " +
               measured(m.pulse_cv, 2) + " (fixed " + measured(m.cv_fixed, 2) + ", random " +
               measured(m.cv_random, 2) + ")  interval sd " + measured(m.interval_sd, 3) + "\n";
    } else {
        out += "  measures: no firing frequency to measure by\n";
    }
    out += "  spectrum: rms " + measured(m.rms_db, 1) + " dBFS  centre " +
           measured(m.centre_hz, 0) + " Hz  >2k " + measured(m.above_2k_db, 1) + " dB  2-5k " +
           measured(m.from_2k_to_5k_db, 1) + " dB  >4k " + measured(m.above_4k_db, 1) +
           " dB  <150 " + measured(m.below_150_db, 1) + " dB  slope " + measured(m.slope_db, 1) +
           " dB/oct  flat " + measured(m.flat_low_db, 1) + "/" + measured(m.flat_high_db, 1) +
           " dB  crest " + measured(m.crest_db, 1) + " dB  kurtosis " + measured(m.kurtosis, 1) +
           "  rough " + measured(m.roughness[0], 2) + "/" + measured(m.roughness[1], 2) + "/" +
           measured(m.roughness[2], 2) + "/" + measured(m.roughness[3], 2) + " (500/1k/2k/4k)\n";
    if (!m.comb.empty()) {
        const auto list = [](const std::vector<double>& v) {
            std::string s;
            for (std::size_t k = 0; k < v.size(); ++k) {
                s += " " + std::to_string(k + 1) + ":" + measured(v[k], 0);
            }
            return s;
        };
        out += "  comb (" + std::to_string(m.cylinders) + " a cycle): mean " +
               measured(m.comb_mean, 1) + " dB  max " + measured(m.comb_max, 1) + " dB  envelope" +
               list(m.comb) + "\n";
        out += "  comb in the sound:" + list(m.comb_signal) + "\n";
        out += "  comb against the firing line:" + list(m.comb_re_firing) + "\n";
    }
    out += "  bands (dB of the whole):";
    for (int b = 0; b < kThirdOctaves; ++b) {
        out += " " + measured(third_octave_hz(b), 0) + ":" +
               measured(m.bands_db[static_cast<std::size_t>(b)], 0);
    }
    out += "\n";
    return out;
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
                     const SoundNumbers& n, double mark_hz) {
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
    const std::string pulse_sum = n.pulse_hz > 0.0 ? "PULSE " + fixed(n.pulse_hz, 1) + " HZ (+" +
                                                         fixed(n.pulse_db, 0) + " DB)"
                                                   : std::string("PULSE NONE");
    text(c, kLeft + kWidth - text_w(pulse_sum), 50, pulse_sum, kMark);
    // A dashed upright line at x from top to bottom (both in).
    const auto dashed = [&c](int x, int top, int bottom, Colour colour) {
        for (int y = top; y <= bottom; y += 4) {
            c.fill({x, y, 1, std::min(2, bottom - y + 1)}, colour);
        }
    };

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
    if (mark_hz >= kLowHz && mark_hz <= kHighHz) {
        const int x = kLeft + static_cast<int>(std::lround(log_place(mark_hz, kWidth)));
        dashed(x, kSpecTop, kSpecTop + kSpecH - 1, kRef);
    }
    if (n.pitch_hz >= kLowHz) {
        const int x = kLeft + static_cast<int>(std::lround(log_place(n.pitch_hz, kWidth)));
        c.fill({x, kSpecTop, 1, kSpecH}, kMark);
        text(c, std::min(x + 4, kLeft + kWidth - 60), kSpecTop + 4, hz_label(n.pitch_hz), kMark);
    }
    text(c, kLeft + kWidth - text_w("SPECTRUM (DB)"), kSpecTop - 14, "SPECTRUM (DB)", kDim);

    // The pulse spectrum: 0 to kPulseShowHz evenly across, so a firing note's harmonics stand
    // evenly spaced; 0 dB its strongest line above kPulseLowHz, -60 at the bottom.
    constexpr int kPulseTop = 806;
    constexpr int kPulseH = 160;
    constexpr double kPulseRangeDb = 60.0;
    c.fill({kLeft, kPulseTop, kWidth, kPulseH}, kPanel);
    for (int db = 0; db >= -60; db -= 20) {
        const int y = kPulseTop + static_cast<int>(-db / kPulseRangeDb * (kPulseH - 1));
        for (int x = kLeft; x < kLeft + kWidth; x += 4) {
            c.put(x, y, kGrid);
        }
        const std::string label = std::to_string(db);
        text(c, kLeft - 6 - text_w(label), y - 4, label, kDim);
    }
    const auto pulse_x = [](double hz) {
        return kLeft + static_cast<int>(std::lround(hz / kPulseShowHz * kWidth));
    };
    if (!samples.empty()) {
        const std::vector<double> p = pulse_spectrum(samples);
        const double per = pulse_bin_hz();
        double most = 0.0;
        for (std::size_t k = static_cast<std::size_t>(std::ceil(kPulseLowHz / per));
             k < p.size() && static_cast<double>(k) * per <= kPulseShowHz; ++k) {
            most = std::max(most, p[k]);
        }
        if (most > 0.0) {
            for (int x = 0; x < kWidth; ++x) {
                const double lo = x * kPulseShowHz / kWidth;
                const double hi = (x + 1) * kPulseShowHz / kWidth;
                const auto from = static_cast<std::size_t>(std::floor(lo / per));
                const auto to = std::max(from, static_cast<std::size_t>(std::ceil(hi / per)) - 1);
                double band = 0.0;
                for (std::size_t k = from; k <= to && k < p.size(); ++k) {
                    band = std::max(band, p[k]);
                }
                const double db = 10.0 * std::log10(std::max(band / most, 1e-12));
                const int h = static_cast<int>(std::lround(
                    std::clamp((db + kPulseRangeDb) / kPulseRangeDb, 0.0, 1.0) * (kPulseH - 1)));
                if (h > 0) {
                    // Below kPulseLowHz (a fly-by's swell, not a pulse) greyed.
                    c.fill({kLeft + x, kPulseTop + kPulseH - h, 1, h},
                           hi <= kPulseLowHz ? kGrid : kWave);
                }
            }
        }
    }
    if (mark_hz > 0.0) {
        for (double hz = mark_hz; hz <= kPulseShowHz; hz += mark_hz) {
            dashed(pulse_x(hz), kPulseTop, kPulseTop + kPulseH - 1, kRef);
        }
        text(c, kLeft, kPulseTop - 14, "MARKED: " + fixed(mark_hz, 1) + " HZ AND ITS MULTIPLES",
             kRef);
    }
    if (n.pulse_hz > 0.0) {
        const int x = pulse_x(n.pulse_hz);
        c.fill({x, kPulseTop, 1, kPulseH}, kMark);
        text(c, std::min(x + 4, kLeft + kWidth - 60), kPulseTop + 20, fixed(n.pulse_hz, 1), kMark);
    }
    for (int hz = 0; hz <= static_cast<int>(kPulseShowHz); hz += 100) {
        const int x = std::min(pulse_x(hz), kLeft + kWidth - 1);
        c.fill({x, kPulseTop + kPulseH, 1, hz % 200 == 0 ? 4 : 2}, kDim);
        if (hz % 200 == 0) {
            const std::string label = std::to_string(hz);
            text(c, std::clamp(x - text_w(label) / 2, kLeft, kLeft + kWidth - text_w(label)),
                 kPulseTop + kPulseH + 8, label, kDim);
        }
    }
    const std::string pulse_title = "PULSE SPECTRUM: THE ENVELOPE'S PERIODICITIES (DB, HZ)";
    text(c, kLeft + kWidth - text_w(pulse_title), kPulseTop - 14, pulse_title, kDim);
    return c;
}

} // namespace wof
