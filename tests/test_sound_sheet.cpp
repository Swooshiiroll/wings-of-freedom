#include "core/sound_sheet.hpp"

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
