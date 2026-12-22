#include "core/sound_sheet.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/sound_recipe.hpp"
#include "core/synth.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

std::vector<std::int16_t> render_text(const char* text) {
    const RecipeParse p = parse_recipe(text);
    REQUIRE(p.ok());
    return render(p.recipe);
}

// A loop's first `length` samples as the game plays it, never let go (so no release changes its
// end, as one in a preview would).
std::vector<std::int16_t> steady_text(const char* text) {
    const RecipeParse p = parse_recipe(text);
    REQUIRE(p.ok());
    ContinuousVoice v;
    v.start(p.recipe);
    std::vector<std::int16_t> out(static_cast<std::size_t>(p.recipe.length));
    v.render(out.data(), p.recipe.length);
    return out;
}

std::uint32_t u32_at(const std::vector<std::uint8_t>& b, std::size_t at) {
    std::uint32_t v = 0;
    for (std::size_t i = 4; i > 0; --i) {
        v = (v << 8u) | b[at + i - 1];
    }
    return v;
}

void put16(std::vector<std::uint8_t>& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>(v & 0xffu));
    b.push_back(static_cast<std::uint8_t>((v >> 8u) & 0xffu));
}

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    put16(b, v & 0xffffu);
    put16(b, v >> 16u);
}

void put_tag(std::vector<std::uint8_t>& b, const char* tag) {
    for (int i = 0; i < 4; ++i) {
        b.push_back(static_cast<std::uint8_t>(tag[i]));
    }
}

// A chunk: its tag, its size (`size`, or the body's), its body, and a pad byte if it's odd.
std::vector<std::uint8_t> chunk(const char* tag, const std::vector<std::uint8_t>& body,
                                std::uint32_t size = 0) {
    std::vector<std::uint8_t> b;
    put_tag(b, tag);
    put32(b, size != 0 ? size : static_cast<std::uint32_t>(body.size()));
    b.insert(b.end(), body.begin(), body.end());
    if (body.size() % 2 != 0) {
        b.push_back(0);
    }
    return b;
}

std::vector<std::uint8_t> fmt_body(std::uint32_t format, std::uint32_t channels, std::uint32_t rate,
                                   std::uint32_t bits) {
    std::vector<std::uint8_t> b;
    put16(b, format);
    put16(b, channels);
    put32(b, rate);
    put32(b, rate * channels * bits / 8);
    put16(b, channels * bits / 8);
    put16(b, bits);
    return b;
}

std::vector<std::uint8_t> samples_body(const std::vector<std::int16_t>& s) {
    std::vector<std::uint8_t> b;
    for (const std::int16_t v : s) {
        put16(b, static_cast<std::uint16_t>(v));
    }
    return b;
}

// A RIFF/WAVE file of these chunks.
std::vector<std::uint8_t> riff(const std::vector<std::vector<std::uint8_t>>& chunks) {
    std::vector<std::uint8_t> inner;
    put_tag(inner, "WAVE");
    for (const auto& c : chunks) {
        inner.insert(inner.end(), c.begin(), c.end());
    }
    std::vector<std::uint8_t> b;
    put_tag(b, "RIFF");
    put32(b, static_cast<std::uint32_t>(inner.size()));
    b.insert(b.end(), inner.begin(), inner.end());
    return b;
}

WavRead read_bytes(const std::vector<std::uint8_t>& b) {
    return read_wav(b);
}

bool says(const WavRead& r, const char* what) {
    return !r.ok() && r.samples.empty() && r.error.find(what) != std::string::npos;
}

// Noise from a fixed generator, from -1 to 1.
struct Lcg {
    std::uint32_t state = 12345;
    double next() {
        state = state * 1664525u + 1013904223u;
        return static_cast<double>(state >> 8u) / static_cast<double>(1u << 23u) - 1.0;
    }
};

} // namespace

TEST_CASE("A WAV is the 44-byte header for 48 kHz mono 16-bit, then the samples low byte first") {
    const std::vector<std::int16_t> s{0, 1, -1, 32767, -32768};
    const std::vector<std::uint8_t> w = wav_bytes(s);
    REQUIRE(w.size() == 44 + 10);
    const std::vector<std::uint8_t> header{
        'R',  'I',  'F',  'F', 46,   0,    0,    0,   // the RIFF chunk: 36 + the data's 10 bytes
        'W',  'A',  'V',  'E', 'f',  'm',  't',  ' ', //
        16,   0,    0,    0,                          // the format chunk: 16 bytes
        1,    0,    1,    0,                          // PCM, mono
        0x80, 0xbb, 0,    0,                          // 48,000 samples a second
        0x00, 0x77, 0x01, 0,                          // 96,000 bytes a second
        2,    0,    16,   0,                          // 2 bytes a frame, 16 bits a sample
        'd',  'a',  't',  'a', 10,   0,    0,    0,   // the data: 10 bytes
        0,    0,    1,    0,   0xff, 0xff, 0xff, 0x7f, 0, 0x80, // the samples
    };
    CHECK(w == header);
    CHECK(u32_at(w, 24) == 48000);
    CHECK(wav_bytes({}).size() == 44);
}

TEST_CASE("The numbers of a known tone: its length, peak, loudness and pitch") {
    // A 1 kHz sine at half scale for half a second, played steady.
    const std::vector<std::int16_t> tone =
        steady_text("sound 1\nloop\nlength 0.5\nvoice sine\npitch 1000\ngain 0.5\n");
    const SoundNumbers n = sound_numbers(tone);
    CHECK(n.seconds == doctest::Approx(0.5));
    CHECK(n.peak == doctest::Approx(16384).epsilon(0.001));
    CHECK(n.at_full == 0);
    CHECK(n.peak_db == doctest::Approx(-6.02).epsilon(0.01));
    CHECK(n.rms_db == doctest::Approx(-9.03).epsilon(0.01)); // a sine's RMS is 3 dB under its peak
    CHECK(n.pitch_hz == doctest::Approx(1000.0).epsilon(0.005));
    CHECK(n.centre_hz == doctest::Approx(1000.0).epsilon(0.02));
    CHECK(n.fallen_s < 0.0); // a steady tone never falls away

    // A pitch an octave lower reads an octave lower; a full-scale square clips and reads 0 dB.
    CHECK(
        sound_numbers(steady_text("sound 1\nloop\nlength 0.5\nvoice sine\npitch 220\n")).pitch_hz ==
        doctest::Approx(220.0).epsilon(0.01));
    const SoundNumbers square =
        sound_numbers(steady_text("sound 1\nloop\nlength 0.2\nvoice square\npitch 100\n"));
    CHECK(square.rms_db == doctest::Approx(0.0).epsilon(0.01));
    CHECK(square.at_full == 9600); // every sample at full scale, either way
    CHECK(square.pitch_hz == doctest::Approx(100.0).epsilon(0.02));
    CHECK(numbers_line("square", square, true).find("(9600 samples at full scale)") !=
          std::string::npos);

    // A hit that falls away: loudest at once, down 40 dB well before its end.
    const SoundNumbers hit = sound_numbers(
        render_text("sound 1\nlength 0.5\nvoice sine\npitch 500\nenvelope decay 0.1 sustain 0\n"));
    CHECK(hit.loudest_s < 0.01);
    CHECK(hit.fallen_s > 0.05);
    CHECK(hit.fallen_s < 0.11);

    // Silence: nothing at all.
    const SoundNumbers quiet = sound_numbers(std::vector<std::int16_t>(4800, 0));
    CHECK(quiet.peak == 0);
    CHECK(quiet.rms_db == doctest::Approx(kSilentDb));
    CHECK(quiet.pitch_hz == doctest::Approx(0.0));
    CHECK(sound_numbers({}).seconds == doctest::Approx(0.0));

    const std::string line = numbers_line("test-sine", n, true);
    CHECK(line.find("test-sine  loop (preview)  length 0.500 s  peak -6.0 dBFS  rms -9.0 dBFS"
                    "  pitch ") == 0);
    CHECK(line.find("never down 40 dB") != std::string::npos);
    CHECK(line.find("at full scale") == std::string::npos);
}

TEST_CASE("The waveform's columns are each column's lowest and highest sample") {
    std::vector<std::int16_t> s(100, 0);
    s[10] = 500;
    s[15] = -700;
    s[60] = 32767;
    const std::vector<WaveColumn> c = wave_columns(s, 10);
    REQUIRE(c.size() == 10);
    CHECK(c[1].high == 500);
    CHECK(c[1].low == -700);
    CHECK(c[6].high == 32767);
    CHECK(c[6].low == 0);
    CHECK(c[0].high == 0);
    // Fewer samples than columns: each column a sample.
    const std::vector<WaveColumn> wide = wave_columns({1, 2, 3}, 6);
    CHECK(wide[0].high == 1);
    CHECK(wide[5].high == 3);
    CHECK(wave_columns({}, 4).size() == 4);
}

TEST_CASE("The picture is the sheet's size, with the waveform drawn where the sound is") {
    // A cycle (48 samples) in each of the waveform's 1000 columns.
    const std::vector<std::int16_t> tone =
        steady_text("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\ngain 0.8\n");
    const Canvas c = sound_picture("TEST-SINE", tone, sound_numbers(tone));
    CHECK(c.width() == kSheetW);
    CHECK(c.height() == kSheetH);
    // The waveform's green fills its panel's middle 0.8 of the way to its top and bottom.
    const Colour wave = rgb(140, 210, 120);
    int lit = 0;
    for (int y = 66; y < 266; ++y) {
        lit += c.at(564, y) == wave ? 1 : 0;
    }
    CHECK(lit > 150);
}

TEST_CASE(
    "A WAV's bytes read back: the sound sheet's own, ffmpeg's with a LIST chunk, extensible") {
    const std::vector<std::int16_t> s{0, 1, -1, 32767, -32768, 1234};
    const WavRead own = read_bytes(wav_bytes(s));
    REQUIRE(own.ok());
    CHECK(own.samples == s);
    CHECK(read_bytes(wav_bytes({})).ok());
    CHECK(read_bytes(wav_bytes({})).samples.empty());

    // ffmpeg's: a LIST chunk (odd-sized here, so padded) before fmt and data is skipped.
    const std::vector<std::uint8_t> list{'I', 'N', 'F', 'O', 'I', 'S', 'F', 'T', 1, 0, 0, 0, 'x'};
    const WavRead listed =
        read_bytes(riff({chunk("LIST", list), chunk("fmt ", fmt_body(1, 1, 48000, 16)),
                         chunk("data", samples_body(s))}));
    REQUIRE(listed.ok());
    CHECK(listed.samples == s);

    // WAVE_FORMAT_EXTENSIBLE with the PCM sub-format is PCM; with the float one it isn't.
    const auto extensible = [](std::uint32_t sub) {
        std::vector<std::uint8_t> f = fmt_body(0xfffe, 1, 48000, 16);
        put16(f, 22);  // the extension's size
        put16(f, 16);  // valid bits
        put32(f, 4);   // the channel mask: front centre
        put16(f, sub); // the sub-format GUID: its first two bytes, then the standard rest
        const std::vector<std::uint8_t> rest{0, 0, 0,    0, 0x10, 0,    0x80,
                                             0, 0, 0xaa, 0, 0x38, 0x9b, 0x71};
        f.insert(f.end(), rest.begin(), rest.end());
        return f;
    };
    const WavRead ext =
        read_bytes(riff({chunk("fmt ", extensible(1)), chunk("data", samples_body(s))}));
    REQUIRE(ext.ok());
    CHECK(ext.samples == s);
    CHECK(says(read_bytes(riff({chunk("fmt ", extensible(3)), chunk("data", samples_body(s))})),
               "floating-point"));

    // A streamed WAV's data size (0xffffffff): to the file's end.
    const WavRead streamed = read_bytes(riff(
        {chunk("fmt ", fmt_body(1, 1, 48000, 16)), chunk("data", samples_body(s), 0xffffffffu)}));
    REQUIRE(streamed.ok());
    CHECK(streamed.samples == s);
}

TEST_CASE("A WAV that isn't 16-bit PCM mono at 48 kHz is refused, saying what it is") {
    const std::vector<std::uint8_t> data = chunk("data", samples_body({1, 2, 3, 4}));
    const auto with_fmt = [&data](std::uint32_t format, std::uint32_t channels, std::uint32_t rate,
                                  std::uint32_t bits) {
        return read_bytes(riff({chunk("fmt ", fmt_body(format, channels, rate, bits)), data}));
    };
    CHECK(says(read_bytes({}), "not a WAV file"));
    CHECK(says(read_bytes({'R', 'I', 'F', 'F', 4, 0, 0, 0, 'A', 'V', 'I', ' '}), "not a WAV file"));
    CHECK(
        says(read_bytes({'R', 'F', '6', '4', 0xff, 0xff, 0xff, 0xff, 'W', 'A', 'V', 'E'}), "RF64"));
    // A CD's stereo at 44.1 kHz: both said at once, with how to convert it.
    const WavRead cd = with_fmt(1, 2, 44100, 16);
    CHECK(says(cd, "2 channels, 44100 samples a second"));
    CHECK(says(cd, "ffmpeg -i IN -ac 1 -ar 48000 -sample_fmt s16 OUT.wav"));
    CHECK(says(with_fmt(1, 1, 48000, 24), "24-bit samples"));
    CHECK(says(with_fmt(3, 1, 48000, 32), "floating-point samples"));
    CHECK(says(with_fmt(85, 1, 48000, 16), "not PCM (format 85)"));
    CHECK(with_fmt(1, 1, 48000, 16).ok());

    CHECK(says(read_bytes(riff({data})), "no fmt chunk"));
    CHECK(says(read_bytes(riff({chunk("fmt ", fmt_body(1, 1, 48000, 16))})), "no data chunk"));
    CHECK(says(read_bytes(riff({chunk("fmt ", {1, 0, 1, 0})})), "fmt chunk is too short"));
    // Cut short: the data says more than there is, or an odd number of bytes.
    CHECK(says(read_bytes(riff({chunk("fmt ", fmt_body(1, 1, 48000, 16)),
                                chunk("data", samples_body({1, 2}), 40)})),
               "past the file's end"));
    CHECK(
        says(read_bytes(riff({chunk("fmt ", fmt_body(1, 1, 48000, 16)), chunk("data", {1, 2, 3})})),
             "odd number of bytes"));
    CHECK(says(read_bytes(riff({chunk("LIST", {1, 2}, 100), data})), "past the file's end"));
}

TEST_CASE("The pulse rate: a tone's pitch, a noise's swell, and none for steady noise or silence") {
    // A square at 300 Hz (a firing note) pulses at 300 Hz, not twice that.
    const SoundNumbers square =
        sound_numbers(steady_text("sound 1\nloop\nlength 2\nvoice square\npitch 300\ngain 0.5\n"));
    CHECK(square.pulse_hz == doctest::Approx(300.0).epsilon(0.002));
    CHECK(square.pulse_db >= kPulseLineDb);
    // A sine at 1 kHz: its own pitch.
    CHECK(
        sound_numbers(steady_text("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\n")).pulse_hz ==
        doctest::Approx(1000.0).epsilon(0.002));

    // A hiss swelling and falling 170 times a second (a radial's exhaust): 170 Hz, though its
    // spectrum's own pitch is anywhere.
    Lcg lcg;
    std::vector<std::int16_t> swell(4 * 48000);
    for (std::size_t i = 0; i < swell.size(); ++i) {
        const double env =
            0.5 + 0.5 * std::cos(2.0 * 3.14159265358979 * 170.0 * static_cast<double>(i) / 48000.0);
        swell[i] = static_cast<std::int16_t>(std::lround(lcg.next() * env * 12000.0));
    }
    const SoundNumbers sw = sound_numbers(swell);
    CHECK(sw.pulse_hz == doctest::Approx(170.0).epsilon(0.003));

    // Steady hiss and silence have none.
    std::vector<std::int16_t> hiss(8 * 48000);
    for (std::int16_t& v : hiss) {
        v = static_cast<std::int16_t>(std::lround(lcg.next() * 12000.0));
    }
    CHECK(sound_numbers(hiss).pulse_hz == doctest::Approx(0.0));
    CHECK(sound_numbers(std::vector<std::int16_t>(48000, 0)).pulse_hz == doctest::Approx(0.0));
    CHECK(sound_numbers({}).pulse_hz == doctest::Approx(0.0));

    // A hiss swelling 5 times a second, below the pulse's 20 Hz (as a fly-by swells): none.
    std::vector<std::int16_t> slow(8 * 48000);
    for (std::size_t i = 0; i < slow.size(); ++i) {
        const double env =
            0.5 + 0.5 * std::cos(2.0 * 3.14159265358979 * 5.0 * static_cast<double>(i) / 48000.0);
        slow[i] = static_cast<std::int16_t>(std::lround(lcg.next() * env * 12000.0));
    }
    CHECK(sound_numbers(slow).pulse_hz == doctest::Approx(0.0));

    // The spectrum's bins and its size.
    CHECK(pulse_bin_hz() == doctest::Approx(48000.0 / 65536.0));
    CHECK(pulse_spectrum(swell).size() == 65536 / 2 + 1);
    CHECK(pulse_line({}).hz == doctest::Approx(0.0));
}

TEST_CASE("numbers.txt names what each is, a recording's stretch too, and its pulse") {
    const SoundNumbers square =
        sound_numbers(steady_text("sound 1\nloop\nlength 1\nvoice square\npitch 300\ngain 0.5\n"));
    const std::string loop = numbers_line("engine", square, true);
    CHECK(loop.find("engine  loop (preview)  length 1.000 s") == 0);
    CHECK(loop.find("  pulse 300.0 Hz (+") != std::string::npos);
    const std::string rec = numbers_line("merlin", square, "recording 2.000-3.000 s of 9.000 s");
    CHECK(rec.find("merlin  recording 2.000-3.000 s of 9.000 s  length 1.000 s  peak ") == 0);
    CHECK(numbers_line("quiet", sound_numbers(std::vector<std::int16_t>(4800, 0)), false)
              .find("one-shot  length 0.100 s") != std::string::npos);
    CHECK(numbers_line("quiet", sound_numbers(std::vector<std::int16_t>(4800, 0)), false)
              .ends_with("  pulse none"));
}

TEST_CASE(
    "The pulse spectrum is pictured, with the pulse and a given frequency's multiples marked") {
    // A square at 320 Hz: its half-wave pulses have only odd harmonics (320, 960, 1,600 Hz).
    const std::vector<std::int16_t> square =
        steady_text("sound 1\nloop\nlength 2\nvoice square\npitch 320\ngain 0.5\n");
    const SoundNumbers n = sound_numbers(square);
    const Canvas plain = sound_picture("SQUARE", square, n);
    const Canvas marked = sound_picture("SQUARE", square, n, 400.0);
    REQUIRE(marked.height() == kSheetH);
    // The panel runs 0 to 1,600 Hz across 1,000 pixels from x 64 (1.6 Hz a pixel), and from y 806
    // down 160 pixels, 0 dB to -60.
    const Colour pulse_mark = rgb(255, 220, 120);
    const Colour ref = rgb(110, 200, 255);
    const Colour wave = rgb(140, 210, 120);
    const int x320 = 64 + 200;
    const int x480 = 64 + 300;
    const int x800 = 64 + 500;
    CHECK(plain.at(x320, 900) == pulse_mark);
    // 400's second multiple, dashed (2 pixels of every 4 from the top: 898 is on a dash).
    CHECK(marked.at(x800, 898) == ref);
    CHECK(plain.at(x800, 898) != ref);
    // The bar beside the line stands well above the middle (-30 dB); none where nothing pulses.
    CHECK(plain.at(x320 - 1, 886) == wave);
    CHECK(plain.at(x480, 886) != wave);
}

namespace {

// A train of decaying bursts of a 1.5 kHz tone, one each `period` samples (each moved by `shift`
// samples, its height `heights` in turn), `seconds` long: a firing note with nothing else.
std::vector<std::int16_t> burst_train(double period, const std::vector<double>& heights,
                                      double jitter, double seconds) {
    constexpr double kPi = 3.14159265358979323846;
    std::vector<std::int16_t> out(static_cast<std::size_t>(seconds * 48000.0));
    std::vector<double> mix(out.size(), 0.0);
    Lcg rng;
    std::size_t k = 0;
    for (double at = 0.0; at < static_cast<double>(out.size()); at += period, ++k) {
        const double start = at + jitter * period * rng.next();
        const double h = heights[k % heights.size()];
        for (int i = 0; i < 160; ++i) {
            const auto j = static_cast<std::ptrdiff_t>(start) + i;
            if (j >= 0 && j < static_cast<std::ptrdiff_t>(mix.size())) {
                mix[static_cast<std::size_t>(j)] +=
                    h * std::exp(-i / 25.0) * std::sin(2.0 * kPi * 1500.0 * i / 48000.0);
            }
        }
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<std::int16_t>(std::lround(12000.0 * mix[i]));
    }
    return out;
}

} // namespace

TEST_CASE("The third octaves run from 20 Hz to 20 kHz, 1 kHz the 18th") {
    CHECK(third_octave_hz(17) == doctest::Approx(1000.0));
    CHECK(third_octave_hz(0) == doctest::Approx(19.84).epsilon(0.01));
    CHECK(third_octave_hz(30) == doctest::Approx(20159.0).epsilon(0.01));
}

TEST_CASE("Engine measures: an even firing note stands out, steady, the same each firing") {
    const std::vector<std::int16_t> s = burst_train(200.0, {1.0}, 0.0, 2.0); // 240 Hz
    const EngineMeasures m = engine_measures(s, 245.0, 12);
    CHECK(m.firing_hz == doctest::Approx(240.0).epsilon(0.005));
    CHECK(m.pulse_db > 10.0);
    CHECK(m.r_firing > 0.8);
    CHECK(m.wander < 0.005);
    CHECK(m.pulse_cv < 0.05);
    CHECK(m.interval_sd < 0.05);
    REQUIRE(m.comb.size() == 24);
    // With nothing but the firing, the cycle's orders have no lines of their own.
    CHECK(m.comb_mean < 3.0);
    const std::string lines = measures_lines(m);
    CHECK(lines.find("  measures: firing 240.0 Hz") == 0);
    CHECK(lines.find("  spectrum: ") != std::string::npos);
    CHECK(lines.find("  comb") != std::string::npos);
    CHECK(lines.find("  bands (dB of the whole):") != std::string::npos);
    // No guess, no envelope measures (not a number: unmeasured); no cylinders, no comb.
    CHECK(std::isnan(engine_measures(s, 0.0, 0).firing_hz));
    CHECK(measures_lines(engine_measures(s, 245.0, 0)).find("  comb") == std::string::npos);
}

TEST_CASE("Engine measures: each cylinder's own size shows as the fixed part and as a comb") {
    // Three cylinders a cycle, one louder: the cycle (80 Hz) and its orders stand out.
    const EngineMeasures m =
        engine_measures(burst_train(200.0, {1.0, 0.5, 0.5}, 0.0, 2.0), 240.0, 3);
    CHECK(m.cv_fixed > 0.2);
    CHECK(m.cv_random < 0.05);
    CHECK(m.r_cycle > m.r_firing);
    REQUIRE(m.comb.size() == 6);
    CHECK(m.comb[0] > 6.0); // the cycle's own line
}

TEST_CASE("Engine measures: random timing shows as the intervals' spread") {
    const EngineMeasures steady = engine_measures(burst_train(200.0, {1.0}, 0.0, 2.0), 240.0, 12);
    const EngineMeasures shaky = engine_measures(burst_train(200.0, {1.0}, 0.3, 2.0), 240.0, 12);
    CHECK(shaky.interval_sd > steady.interval_sd + 0.1);
    CHECK(shaky.pulse_db < steady.pulse_db);
}

TEST_CASE("Engine measures: noise is flat and noise-like, a sine is neither, a buzz is rough") {
    constexpr double kPi = 3.14159265358979323846;
    std::vector<std::int16_t> noise(96000);
    std::vector<std::int16_t> buzz(96000);
    std::vector<std::int16_t> sine(96000);
    Lcg rng;
    for (std::size_t i = 0; i < noise.size(); ++i) {
        const double n = rng.next();
        const double t = static_cast<double>(i) / 48000.0;
        noise[i] = static_cast<std::int16_t>(std::lround(8000.0 * n));
        // The same noise chopped right down 70 times a second.
        buzz[i] = static_cast<std::int16_t>(
            std::lround(8000.0 * n * (0.5 + 0.5 * std::cos(2.0 * kPi * 70.0 * t))));
        sine[i] = static_cast<std::int16_t>(std::lround(8000.0 * std::sin(2.0 * kPi * 1000.0 * t)));
    }
    const EngineMeasures n = engine_measures(noise, 0.0, 0);
    const EngineMeasures b = engine_measures(buzz, 0.0, 0);
    const EngineMeasures s = engine_measures(sine, 0.0, 0);
    CHECK(n.flat_low_db > -2.0);
    CHECK(n.flat_high_db > -2.0);
    CHECK(n.kurtosis == doctest::Approx(3.0).epsilon(0.15));
    CHECK(n.centre_hz > 5000.0); // white: its centre high up
    CHECK(s.kurtosis == doctest::Approx(1.5).epsilon(0.05));
    CHECK(s.crest_db == doctest::Approx(3.0).epsilon(0.1));
    CHECK(s.centre_hz == doctest::Approx(1000.0).epsilon(0.05));
    CHECK(s.flat_high_db < -20.0);
    // (From 1 kHz up: at 500 Hz a third octave is so narrow that noise beats in it by itself.)
    for (std::size_t i = 1; i < 4; ++i) {
        CAPTURE(i);
        CHECK(b.roughness[i] > n.roughness[i] + 0.2);
    }
    // White noise has as much in each hertz: an octave up, 3 dB more.
    CHECK(n.bands_db[20] - n.bands_db[17] == doctest::Approx(3.0).epsilon(0.5));
}

TEST_CASE("Engine measures: the shares above 2 kHz and from 2 to 5 kHz, and the slope") {
    // White noise has as much in each hertz, so its shares are their bands' widths of the
    // 20 Hz-24 kHz whole: above 2 kHz 22,000 / 23,980 (-0.4 dB), 2-5 kHz 3,000 / 23,980 (-9.0
    // dB); and each third octave a third of an octave wider than the last: +3 dB an octave.
    Lcg rng;
    std::vector<std::int16_t> white(4 * 48000);
    for (std::int16_t& v : white) {
        v = static_cast<std::int16_t>(std::lround(8000.0 * rng.next()));
    }
    const EngineMeasures w = engine_measures(white, 0.0, 0);
    CHECK(w.above_2k_db == doctest::Approx(-0.37).epsilon(0.3));
    CHECK(w.from_2k_to_5k_db == doctest::Approx(-9.03).epsilon(0.03));
    CHECK(w.slope_db == doctest::Approx(3.0).epsilon(0.2));
    // The same noise summed up (falling 6 dB an octave in each hertz above about 40 Hz, so 3 dB an
    // octave in third octaves): its slope -3, and far less of it above 2 kHz (about -18 dB, and
    // -20 from 2 to 5 kHz).
    std::vector<std::int16_t> dark(white.size());
    double acc = 0.0;
    for (std::size_t i = 0; i < white.size(); ++i) {
        acc = 0.995 * acc + 0.1 * white[i];
        dark[i] = static_cast<std::int16_t>(std::lround(std::clamp(acc, -32767.0, 32767.0)));
    }
    const EngineMeasures d = engine_measures(dark, 0.0, 0);
    CHECK(d.slope_db == doctest::Approx(-3.0).epsilon(0.2));
    CHECK(d.above_2k_db < w.above_2k_db - 15.0);
    CHECK(d.from_2k_to_5k_db < w.from_2k_to_5k_db - 9.0);
    CHECK(d.from_2k_to_5k_db < d.above_2k_db);
    // A 1 kHz tone has nothing above 2 kHz but its window's leak.
    std::vector<std::int16_t> tone(2 * 48000);
    for (std::size_t i = 0; i < tone.size(); ++i) {
        tone[i] = static_cast<std::int16_t>(
            std::lround(8000.0 * std::sin(2.0 * 3.14159265358979323846 * 1000.0 *
                                          static_cast<double>(i) / 48000.0)));
    }
    CHECK(engine_measures(tone, 0.0, 0).above_2k_db < -60.0);
}

TEST_CASE("Engine measures: r(half) sees a pattern that repeats each half cycle, r(cycle) each "
          "cycle") {
    // Twelve firings a cycle (240 Hz firing, 20 Hz cycle). One loud firing every six: the
    // envelope repeats each half cycle. One every twelve: only each cycle.
    const std::vector<double> half_pattern{1.0, 0.1, 0.1, 0.1, 0.1, 0.1};
    std::vector<double> cycle_pattern(12, 0.1);
    cycle_pattern[0] = 1.0;
    const EngineMeasures half =
        engine_measures(burst_train(200.0, half_pattern, 0.0, 3.0), 240.0, 12);
    const EngineMeasures cycle =
        engine_measures(burst_train(200.0, cycle_pattern, 0.0, 3.0), 240.0, 12);
    CHECK(half.r_half > half.r_firing + 0.3);
    CHECK(half.r_half == doctest::Approx(half.r_cycle).epsilon(0.1));
    CHECK(cycle.r_cycle > cycle.r_firing + 0.3);
    CHECK(cycle.r_cycle > cycle.r_half + 0.3);
    // No cylinders, no half cycle or cycle to look at.
    CHECK(std::isnan(engine_measures(burst_train(200.0, half_pattern, 0.0, 3.0), 240.0, 0).r_half));
}

TEST_CASE("Engine measures: r(2T) sees a pattern that repeats every second firing") {
    // Every firing alike: alike one and two firings later. Every second one weaker: alike only two
    // later.
    const EngineMeasures even = engine_measures(burst_train(200.0, {1.0}, 0.0, 2.0), 240.0, 12);
    const EngineMeasures pairs =
        engine_measures(burst_train(200.0, {1.0, 0.3}, 0.0, 2.0), 240.0, 12);
    CHECK(even.r_two > 0.8);
    CHECK(pairs.r_two > pairs.r_firing + 0.3);
    CHECK(pairs.r_two > 0.8);
}

TEST_CASE("Engine measures: the shares above 4 kHz and below 150 Hz") {
    // White noise: above 4 kHz 20,000 / 23,980 of the 20 Hz-24 kHz whole (-0.8 dB), below 150 Hz
    // 130 / 23,980 (-22.7 dB).
    Lcg rng;
    std::vector<std::int16_t> white(4 * 48000);
    for (std::int16_t& v : white) {
        v = static_cast<std::int16_t>(std::lround(8000.0 * rng.next()));
    }
    const EngineMeasures w = engine_measures(white, 0.0, 0);
    CHECK(w.above_4k_db == doctest::Approx(-0.79).epsilon(0.3));
    CHECK(w.below_150_db == doctest::Approx(-22.66).epsilon(0.05));
    // A tone is all on its own side of each: 100 Hz all below 150 and none above 4 kHz, 5 kHz the
    // other way round.
    constexpr double kPi = 3.14159265358979323846;
    const auto tone = [](double hz) {
        std::vector<std::int16_t> s(2 * 48000);
        for (std::size_t i = 0; i < s.size(); ++i) {
            s[i] = static_cast<std::int16_t>(
                std::lround(8000.0 * std::sin(2.0 * kPi * hz * static_cast<double>(i) / 48000.0)));
        }
        return engine_measures(s, 0.0, 0);
    };
    const EngineMeasures low = tone(100.0);
    const EngineMeasures high = tone(5000.0);
    CHECK(low.below_150_db > -0.1);
    CHECK(low.above_4k_db < -60.0);
    CHECK(high.above_4k_db > -0.1);
    CHECK(high.below_150_db < -60.0);
}

TEST_CASE("Engine measures: the comb's strongest line, and its lines in the sound and against the "
          "firing line") {
    // Twelve a cycle (240 Hz firing, its orders every 20 Hz). Every third firing louder: the
    // envelope's lines every third of the firing stand out (k = 4 at 80 Hz), the comb's strongest
    // bar the firing's own.
    const EngineMeasures even = engine_measures(burst_train(200.0, {1.0}, 0.0, 3.0), 240.0, 12);
    const EngineMeasures thirds =
        engine_measures(burst_train(200.0, {1.0, 0.5, 0.5}, 0.0, 3.0), 240.0, 12);
    REQUIRE(thirds.comb.size() == 24);
    REQUIRE(thirds.comb_re_firing.size() == 24);
    REQUIRE(thirds.comb_signal.size() == 24);
    double most = -99.0;
    for (std::size_t k = 1; k <= thirds.comb.size(); ++k) {
        if (k % 12 != 0 && std::isfinite(thirds.comb[k - 1])) {
            most = std::max(most, thirds.comb[k - 1]);
        }
    }
    CHECK(thirds.comb_max == doctest::Approx(most));
    CHECK(thirds.comb_max >= thirds.comb[3]);
    // (Its lines every third of the firing: k = 4, 8, 16 and 20.)
    CHECK(std::max({thirds.comb[3], thirds.comb[7], thirds.comb[15], thirds.comb[19]}) ==
          doctest::Approx(thirds.comb_max));
    CHECK(thirds.comb_max > even.comb_max + 10.0);
    // Against the firing line: the firing's own 0 dB; the k = 4 line below it but there, and far
    // further below it with every firing alike.
    CHECK(thirds.comb_re_firing[11] == doctest::Approx(0.0));
    CHECK(thirds.comb_re_firing[3] < 0.0);
    CHECK(thirds.comb_re_firing[3] > even.comb_re_firing[3] + 20.0);
    // In the sound itself: a 120 Hz tone (k = 6) under the firing stands out at k = 6 and not at
    // its neighbours.
    std::vector<std::int16_t> with_tone = burst_train(200.0, {1.0}, 0.0, 3.0);
    Lcg rng;
    for (std::size_t i = 0; i < with_tone.size(); ++i) {
        const double t = static_cast<double>(i) / 48000.0;
        with_tone[i] = static_cast<std::int16_t>(std::clamp(
            std::lround(with_tone[i] + 3000.0 * std::sin(2.0 * 3.14159265358979323846 * 120.0 * t) +
                        100.0 * rng.next()),
            -32767L, 32767L));
    }
    const EngineMeasures toned = engine_measures(with_tone, 240.0, 12);
    REQUIRE(toned.comb_signal.size() == 24);
    CHECK(toned.comb_signal[5] > toned.comb_signal[4] + 20.0);
    CHECK(toned.comb_signal[5] > toned.comb_signal[6] + 20.0);
}

TEST_CASE("A level-matched copy (#408 decided 34): at the RMS asked for, or at the ceiling's peak, "
          "never over it") {
    const auto rms_of = [](const std::vector<std::int16_t>& s) {
        double sum = 0.0;
        for (const std::int16_t v : s) {
            sum += static_cast<double>(v) * v;
        }
        return 20.0 * std::log10(std::sqrt(sum / static_cast<double>(s.size())) / 32768.0);
    };
    const auto peak_of = [](const std::vector<std::int16_t>& s) {
        int top = 0;
        for (const std::int16_t v : s) {
            top = std::max(top, std::abs(static_cast<int>(v)));
        }
        return 20.0 * std::log10(top / 32768.0);
    };
    // A quiet tone brought up 6 dB: matched, with room under the ceiling.
    std::vector<std::int16_t> tone(4800);
    for (std::size_t i = 0; i < tone.size(); ++i) {
        const double turns = 440.0 * static_cast<double>(i) / 48000.0;
        tone[i] = static_cast<std::int16_t>(
            std::lround(2000.0 * std::sin(2.0 * 3.14159265358979323846 * turns)));
    }
    const double tone_rms = rms_of(tone);
    const LevelMatch up = level_matched(tone, tone_rms + 6.0, -1.0);
    CHECK(rms_of(up.samples) == doctest::Approx(tone_rms + 6.0).epsilon(0.002));
    CHECK(up.gain_db == doctest::Approx(6.0).epsilon(0.001));
    CHECK(up.short_db == 0.0);
    // Clicks with a high peak for their RMS: brought up only to a -1 dBFS peak, the shortfall
    // told.
    std::vector<std::int16_t> clicks(4800, 0);
    clicks[100] = 4000;
    clicks[2000] = -3000;
    const LevelMatch capped = level_matched(clicks, -10.0, -1.0);
    CHECK(peak_of(capped.samples) <= -1.0);
    CHECK(peak_of(capped.samples) > -1.001);
    CHECK(capped.short_db > 0.0);
    CHECK(rms_of(capped.samples) + capped.short_db == doctest::Approx(-10.0).epsilon(0.002));
    // Silence stays silence.
    const LevelMatch quiet = level_matched(std::vector<std::int16_t>(100, 0), -20.0, -1.0);
    CHECK(quiet.gain_db == 0.0);
    CHECK(std::all_of(quiet.samples.begin(), quiet.samples.end(),
                      [](std::int16_t v) { return v == 0; }));
}
