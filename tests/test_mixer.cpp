#include "core/mixer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "core/sound_recipe.hpp"
#include "core/synth.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

std::vector<std::int16_t> mix(Mixer& m, int frames) {
    std::vector<std::int16_t> out(static_cast<std::size_t>(frames) * 2);
    m.mix(out.data(), frames);
    return out;
}

std::int16_t left(const std::vector<std::int16_t>& out, int frame) {
    return out[static_cast<std::size_t>(frame) * 2];
}

std::int16_t right(const std::vector<std::int16_t>& out, int frame) {
    return out[static_cast<std::size_t>(frame) * 2 + 1];
}

VoiceParams at(float gain, float pan = 0.0f) {
    VoiceParams p;
    p.gain = gain;
    p.pan = pan;
    return p;
}

// A voice on the music bus.
const PlayOptions kMusic{Bus::Music};

Recipe recipe_of(const char* text) {
    const RecipeParse p = parse_recipe(text);
    REQUIRE(p.ok());
    return p.recipe;
}

double rms_left(const std::vector<std::int16_t>& out, int from, int to) {
    double sum = 0.0;
    for (int i = from; i < to; ++i) {
        sum += static_cast<double>(left(out, i)) * left(out, i);
    }
    return std::sqrt(sum / static_cast<double>(to - from));
}

// 0, 1, 2, ...: where in a one-shot a sample came from.
std::vector<std::int16_t> counting(std::size_t n) {
    std::vector<std::int16_t> ramp(n);
    for (std::size_t i = 0; i < n; ++i) {
        ramp[i] = static_cast<std::int16_t>(i);
    }
    return ramp;
}

} // namespace

TEST_CASE("A centred one-shot plays at 0.707 a side; panned hard over, all on that side") {
    const std::vector<std::int16_t> dc(1000, 20000);
    Mixer m(8, 8);
    m.play(dc.data(), static_cast<int>(dc.size()), at(1.0f));
    std::vector<std::int16_t> out = mix(m, 10);
    CHECK(left(out, 5) == 14141); // 20000 x 0.70709
    CHECK(right(out, 5) == 14141);

    Mixer hard(8, 8);
    hard.play(dc.data(), static_cast<int>(dc.size()), at(1.0f, -1.0f));
    out = mix(hard, 10);
    CHECK(left(out, 5) == 19999);
    CHECK(right(out, 5) == 0);
    Mixer other(8, 8);
    other.play(dc.data(), static_cast<int>(dc.size()), at(1.0f, 1.0f));
    out = mix(other, 10);
    CHECK(left(out, 5) == 0);
    CHECK(right(out, 5) == 19999);
    // Equal power all the way across.
    for (float pan = -1.0f; pan <= 1.0f; pan += 0.25f) {
        Mixer p(8, 8);
        p.play(dc.data(), static_cast<int>(dc.size()), at(1.0f, pan));
        out = mix(p, 4);
        const double l = left(out, 2);
        const double r = right(out, 2);
        CAPTURE(pan);
        CHECK(std::sqrt(l * l + r * r) == doctest::Approx(20000.0).epsilon(0.001));
    }
}

TEST_CASE("A one-shot plays to its last sample, then frees its voice") {
    std::vector<std::int16_t> ramp(1000);
    for (std::size_t i = 0; i < ramp.size(); ++i) {
        ramp[i] = static_cast<std::int16_t>(i * 10);
    }
    Mixer m(4, 4);
    const VoiceId id = m.play(ramp.data(), 1000, at(1.0f, -1.0f));
    CHECK(id.valid());
    CHECK(m.playing(id));
    CHECK(m.active() == 1);
    const std::vector<std::int16_t> out = mix(m, 1200);
    CHECK(left(out, 999) == 9989); // 9990 x 0.99997
    CHECK(left(out, 1000) == 0);
    CHECK_FALSE(m.playing(id));
    CHECK(m.active() == 0);
    // Nothing to play: no voice.
    CHECK_FALSE(m.play(nullptr, 10, at(1.0f)).valid());
    CHECK_FALSE(m.play(ramp.data(), 0, at(1.0f)).valid());
}

TEST_CASE("A pitch ratio resamples a one-shot: 1.5 times as fast, between its samples") {
    std::vector<std::int16_t> ramp(1000);
    for (std::size_t i = 0; i < ramp.size(); ++i) {
        ramp[i] = static_cast<std::int16_t>(i * 10);
    }
    Mixer m(4, 4);
    VoiceParams p = at(1.0f, -1.0f);
    p.pitch = 1.5f;
    const VoiceId id = m.play(ramp.data(), 1000, p);
    const std::vector<std::int16_t> out = mix(m, 800);
    CHECK(left(out, 3) == 44);     // sample 4.5: 45, times the side's 0.99997
    CHECK(left(out, 100) == 1499); // sample 150
    CHECK(left(out, 666) == 9989); // sample 999
    CHECK(left(out, 667) == 0);    // past its end
    CHECK_FALSE(m.playing(id));
}

TEST_CASE("Over the voice cap the quietest goes first, and a quieter newcomer isn't started") {
    const std::vector<std::int16_t> dc(48000, 1000);
    const auto n = static_cast<int>(dc.size());
    Mixer m(3, 1);
    CHECK(m.capacity(Bus::Effects) == 3);
    CHECK(m.capacity(Bus::Music) == 1);
    const VoiceId a = m.play(dc.data(), n, at(0.9f));
    const VoiceId b = m.play(dc.data(), n, at(0.2f));
    const VoiceId c = m.play(dc.data(), n, at(0.5f));
    CHECK(m.active() == 3);
    const VoiceId d = m.play(dc.data(), n, at(0.6f));
    CHECK(d.valid());
    CHECK_FALSE(m.playing(b)); // the quietest made way
    CHECK(m.playing(a));
    CHECK(m.playing(c));
    CHECK(m.playing(d));
    const VoiceId e = m.play(dc.data(), n, at(0.1f));
    CHECK_FALSE(e.valid()); // quieter than every voice playing
    CHECK(m.active() == 3);
    // Of equals, the oldest goes.
    const VoiceId f = m.play(dc.data(), n, at(0.5f));
    CHECK(f.valid());
    CHECK_FALSE(m.playing(c));
    CHECK(m.playing(f));
    // A stale id is ignored, even with its slot reused.
    m.set(b, at(1.0f));
    m.stop(b);
    CHECK(m.playing(f));
    CHECK(m.playing(d));
    // A voice fading out is the first to go.
    Mixer fading(2, 1);
    const VoiceId x = fading.play(dc.data(), n, at(1.0f));
    const VoiceId y = fading.play(dc.data(), n, at(0.1f));
    fading.stop(x);
    CHECK(fading.play(dc.data(), n, at(0.2f)).valid());
    CHECK_FALSE(fading.playing(x));
    CHECK(fading.playing(y));
}

TEST_CASE("The music keeps its own voices: effects never take them, nor music the effects'") {
    const std::vector<std::int16_t> dc(48000, 1000);
    const auto n = static_cast<int>(dc.size());
    Mixer m(2, 2);
    CHECK(m.capacity(Bus::Effects) == 2);
    CHECK(m.capacity(Bus::Music) == 2);
    const VoiceId fx1 = m.play(dc.data(), n, at(0.9f));
    const VoiceId fx2 = m.play(dc.data(), n, at(0.2f));
    // The effects are full; the music still has both its voices, however quiet.
    const VoiceId tune1 = m.play(dc.data(), n, at(0.05f), kMusic);
    const VoiceId tune2 = m.play(dc.data(), n, at(0.3f), kMusic);
    CHECK(tune1.valid());
    CHECK(tune2.valid());
    CHECK(m.active() == 4);
    // A loud effect drops the quietest effect, never a quieter note.
    const VoiceId fx3 = m.play(dc.data(), n, at(1.0f));
    CHECK(fx3.valid());
    CHECK_FALSE(m.playing(fx2));
    CHECK(m.playing(fx1));
    CHECK(m.playing(tune1));
    CHECK(m.playing(tune2));
    // Over its reserve the music drops its own quietest note, and leaves the effects alone.
    const VoiceId tune3 = m.play(dc.data(), n, at(0.2f), kMusic);
    CHECK(tune3.valid());
    CHECK_FALSE(m.playing(tune1));
    CHECK(m.playing(tune2));
    CHECK(m.playing(fx1));
    CHECK(m.playing(fx3));
    // A note quieter than every note playing isn't started.
    CHECK_FALSE(m.play(dc.data(), n, at(0.1f), kMusic).valid());
    // Out of range: at least one voice each, at most kMaxVoiceCap.
    Mixer tiny(0, -3);
    CHECK(tiny.capacity(Bus::Effects) == 1);
    CHECK(tiny.capacity(Bus::Music) == 1);
    Mixer huge(1000, 1000);
    CHECK(huge.capacity(Bus::Effects) == kMaxVoiceCap);
    CHECK(huge.capacity(Bus::Music) == kMaxVoiceCap);
}

TEST_CASE("Volumes are loudness-shaped: the share squared, 50 a quarter (-12 dB), 0 silence") {
    CHECK(volume_gain(100) == kUnity);
    CHECK(volume_gain(50) == kUnity / 4);
    CHECK(volume_gain(0) == 0);
    CHECK(volume_gain(10) == 655); // a hundredth: -40 dB
    CHECK(volume_gain(150) == kUnity);
    CHECK(volume_gain(-5) == 0);
    // In dB, twice the bar's share: 40 log10(share).
    for (int p = 10; p <= 100; p += 10) {
        CAPTURE(p);
        const double db = 20.0 * std::log10(static_cast<double>(volume_gain(p)) / kUnity);
        CHECK(db == doctest::Approx(40.0 * std::log10(p / 100.0)).epsilon(0.01));
    }
}

TEST_CASE("The bus and master volumes scale their voices, and the mute silences all") {
    const std::vector<std::int16_t> dc(48000, 20000);
    const auto n = static_cast<int>(dc.size());
    Mixer m(4, 4);
    m.play(dc.data(), n, at(1.0f, -1.0f));
    m.play(dc.data(), n, at(1.0f, 1.0f), kMusic);
    std::vector<std::int16_t> out = mix(m, 10);
    CHECK(left(out, 9) == 19999);  // effects on the left
    CHECK(right(out, 9) == 19999); // music on the right

    m.set_volume(Volume::Effects, 50);
    CHECK(m.volume(Volume::Effects) == 50);
    out = mix(m, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 4999); // a quarter: 19999 x 0.25
    CHECK(right(out, kRampFrames + 5) == 19999);
    // It glided there: no step bigger than its share of the change.
    for (int i = 1; i < kRampFrames; ++i) {
        CHECK(std::abs(left(out, i) - left(out, i - 1)) <= 15000 / kRampFrames + 2);
    }

    m.set_volume(Volume::Master, 50);
    out = mix(m, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 1249);  // a quarter of a quarter
    CHECK(right(out, kRampFrames + 5) == 4999); // a quarter

    m.set_muted(true);
    CHECK(m.muted());
    out = mix(m, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 0);
    CHECK(right(out, kRampFrames + 5) == 0);
    m.set_volume(Volume::Master, 80); // kept, but still muted
    out = mix(m, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 0);
    m.set_muted(false);
    out = mix(m, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 12799); // 19999 x 0.64

    m.set_volume(Volume::Music, 150);
    CHECK(m.volume(Volume::Music) == 100);
    m.set_volume(Volume::Music, -20);
    CHECK(m.volume(Volume::Music) == 0);
    out = mix(m, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 0);
}

TEST_CASE("In the background everything fades out over 0.1 s, and back, without a jump") {
    const std::vector<std::int16_t> dc(48000, 20000);
    Mixer m(4, 4);
    m.play(dc.data(), static_cast<int>(dc.size()), at(1.0f, -1.0f));
    std::vector<std::int16_t> out = mix(m, 10);
    CHECK(left(out, 9) == 19999);

    m.set_background(true);
    out = mix(m, kFadeFrames + 100);
    for (int i = 1; i < kFadeFrames + 100; ++i) {
        CAPTURE(i);
        CHECK(left(out, i) <= left(out, i - 1));
        CHECK(left(out, i - 1) - left(out, i) <= 6); // 20000 over 4800 frames
    }
    CHECK(left(out, kFadeFrames / 2) == doctest::Approx(10000).epsilon(0.01));
    CHECK(left(out, kFadeFrames) == 0);

    m.set_background(false);
    out = mix(m, kFadeFrames + 100);
    for (int i = 1; i < kFadeFrames + 100; ++i) {
        CHECK(left(out, i) >= left(out, i - 1));
        CHECK(left(out, i) - left(out, i - 1) <= 6);
    }
    CHECK(left(out, kFadeFrames + 50) == 19999);
}

TEST_CASE("Pausing the effects fades them out and holds their place; the music plays on") {
    const std::vector<std::int16_t> where = counting(20000);
    const std::vector<std::int16_t> dc(48000, 10000);
    Mixer m(4, 4);
    const VoiceId fx = m.play(where.data(), 20000, at(1.0f, -1.0f));
    const VoiceId tune = m.play(dc.data(), 48000, at(1.0f, 1.0f), kMusic);
    std::vector<std::int16_t> out = mix(m, 1000);
    CHECK(left(out, 999) == 998); // sample 999 (x 0.99997)
    CHECK(right(out, 999) == 9999);

    m.pause_effects(true);
    CHECK(m.effects_paused());
    out = mix(m, 2000);
    // A fade over kRampFrames, never a jump, then silence while the music plays on.
    for (int i = 1; i < kRampFrames; ++i) {
        CHECK(left(out, i) <= left(out, i - 1) + 1);
    }
    CHECK(left(out, kRampFrames + 1) == 0);
    CHECK(left(out, 1999) == 0);
    CHECK(right(out, 1999) == 9999);
    CHECK(m.playing(fx)); // held, not gone
    CHECK(m.playing(tune));

    // Resumed: on from where it was held (it moved on only through the fade), fading back in.
    m.pause_effects(false);
    CHECK_FALSE(m.effects_paused());
    out = mix(m, 1000);
    CHECK(left(out, 0) < 100);
    CHECK(left(out, 500) == doctest::Approx(1000 + kRampFrames + 500).epsilon(0.002));

    // A one-shot started while paused holds at its start; one stopped while held is gone at once.
    m.pause_effects(true);
    mix(m, kRampFrames * 2);
    const VoiceId fresh = m.play(where.data(), 20000, at(1.0f, -1.0f));
    out = mix(m, 1000);
    CHECK(left(out, 999) == 0);
    m.stop(fx);
    mix(m, 10);
    CHECK_FALSE(m.playing(fx));
    m.pause_effects(false);
    out = mix(m, 1000);
    CHECK(left(out, 500) == doctest::Approx(500).epsilon(0.01)); // from its start

    // A voice that doesn't pause (the sound board's) plays on through it.
    Mixer board(4, 4);
    PlayOptions on;
    on.pauses = false;
    board.pause_effects(true);
    board.play(dc.data(), 48000, at(1.0f, -1.0f), on);
    out = mix(board, 1000);
    CHECK(left(out, 999) == 9999);
    CHECK(fresh.valid());
}

TEST_CASE("Past full scale the mix is held there, never wrapped round") {
    const std::vector<std::int16_t> dc(1000, 30000);
    const std::vector<std::int16_t> low(1000, -30000);
    Mixer m(4, 4);
    m.play(dc.data(), 1000, at(1.0f, -1.0f));
    m.play(dc.data(), 1000, at(1.0f, -1.0f), kMusic);
    m.play(low.data(), 1000, at(1.0f, 1.0f));
    m.play(low.data(), 1000, at(1.0f, 1.0f));
    const std::vector<std::int16_t> out = mix(m, 10);
    CHECK(left(out, 5) == 32767);
    CHECK(right(out, 5) == -32768);
}

TEST_CASE("A gain or pan change glides; a stopped one-shot fades out and frees its voice") {
    const std::vector<std::int16_t> dc(48000, 20000);
    Mixer m(4, 4);
    const VoiceId id = m.play(dc.data(), static_cast<int>(dc.size()), at(1.0f, -1.0f));
    mix(m, 10);
    m.set(id, at(0.5f, -1.0f));
    std::vector<std::int16_t> out = mix(m, kRampFrames + 10);
    for (int i = 1; i < kRampFrames + 10; ++i) {
        CHECK(std::abs(left(out, i) - left(out, i - 1)) <= 10000 / kRampFrames + 2);
    }
    CHECK(left(out, kRampFrames + 5) == 9999);
    // Over to the right.
    m.set(id, at(0.5f, 1.0f));
    out = mix(m, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 0);
    CHECK(right(out, kRampFrames + 5) == 9999);

    m.stop(id);
    CHECK(m.playing(id)); // fading out
    m.set(id, at(1.0f));  // ignored while it fades
    out = mix(m, kRampFrames + 10);
    for (int i = 1; i < kRampFrames; ++i) {
        CHECK(right(out, i) <= right(out, i - 1));
    }
    CHECK(right(out, kRampFrames + 5) == 0);
    CHECK_FALSE(m.playing(id));
    CHECK(m.active() == 0);
}

TEST_CASE("Stopping all fades every voice out; a bank is in use while a one-shot plays from it") {
    const std::vector<std::int16_t> dc(48000, 20000);
    const int bank_a = 0;
    const int bank_b = 0;
    Mixer m(4, 4);
    PlayOptions from_a;
    from_a.owner = &bank_a;
    const VoiceId a = m.play(dc.data(), 2000, at(1.0f), from_a);
    PlayOptions from_b = kMusic;
    from_b.owner = &bank_b;
    m.play(dc.data(), 48000, at(1.0f), from_b);
    CHECK(m.uses(&bank_a));
    CHECK(m.uses(&bank_b));
    CHECK_FALSE(m.uses(nullptr));
    mix(m, 2100); // a's one-shot has ended
    CHECK_FALSE(m.playing(a));
    CHECK_FALSE(m.uses(&bank_a));
    CHECK(m.uses(&bank_b));
    m.stop_all();
    const std::vector<std::int16_t> out = mix(m, kRampFrames + 10);
    CHECK(std::abs(right(out, 0)) > 10000); // faded, not cut
    CHECK(right(out, kRampFrames + 5) == 0);
    CHECK(m.active() == 0);
    CHECK_FALSE(m.uses(&bank_b));
}

TEST_CASE("A continuous voice plays until it's stopped, then its release, then frees its voice") {
    const Recipe hum = recipe_of(
        "sound 1\nloop\nlength 1\nvoice square\npitch 100\nenvelope release 0.01\ngain 0.5\n");
    Mixer m(4, 4);
    const VoiceId id = m.play_continuous(hum, at(1.0f, -1.0f));
    CHECK(id.valid());
    std::vector<std::int16_t> out = mix(m, 48000);
    CHECK(std::abs(left(out, 47999)) > 16000); // still going after a second
    CHECK(m.playing(id));
    // The mixer's copy plays as the synth does.
    ContinuousVoice same;
    same.start(hum);
    std::vector<std::int16_t> direct(1000);
    same.render(direct.data(), 1000);
    Mixer again(4, 4);
    again.play_continuous(hum, at(1.0f, -1.0f));
    out = mix(again, 1000);
    for (int i = 0; i < 1000; ++i) {
        CHECK(left(out, i) ==
              static_cast<std::int16_t>(
                  (direct[static_cast<std::size_t>(i)] * std::int64_t{65534}) >> 16));
    }

    m.stop(id);
    CHECK(m.playing(id));
    out = mix(m, 1000);
    CHECK(std::abs(left(out, 240)) == doctest::Approx(8191).epsilon(0.01)); // half its release
    CHECK(left(out, 600) == 0);
    CHECK_FALSE(m.playing(id));

    // Its pitch follows: twice the pitch, twice the cycles.
    const Recipe tone = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 500\n");
    Mixer p(4, 4);
    const VoiceId t = p.play_continuous(tone, at(1.0f, -1.0f));
    VoiceParams twice = at(1.0f, -1.0f);
    twice.pitch = 2.0f;
    p.set(t, twice);
    mix(p, 1000);
    out = mix(p, 4800);
    int ups = 0;
    for (int i = 1; i < 4800; ++i) {
        ups += left(out, i - 1) < 0 && left(out, i) >= 0 ? 1 : 0;
    }
    CHECK(ups == doctest::Approx(100).epsilon(0.02));
}

TEST_CASE("Muffling quietens high sounds, and an open cutoff leaves a sound as it was") {
    const std::vector<std::int16_t> high =
        render(recipe_of("sound 1\nlength 1\nvoice sine\npitch 6000\ngain 0.5\n"));
    const auto n = static_cast<int>(high.size());
    Mixer open(4, 4);
    open.play(high.data(), n, at(1.0f, -1.0f));
    const std::vector<std::int16_t> clear = mix(open, 4800);
    for (int i = 0; i < 4800; ++i) {
        CHECK(left(clear, i) ==
              static_cast<std::int16_t>((high[static_cast<std::size_t>(i)] * std::int64_t{65534}) >>
                                        16));
    }
    Mixer muffled(4, 4);
    VoiceParams p = at(1.0f, -1.0f);
    p.muffle_hz = 600.0f;
    muffled.play(high.data(), n, p);
    const std::vector<std::int16_t> dull = mix(muffled, 4800);
    CHECK(rms_left(dull, 1000, 4800) < 0.03 * rms_left(clear, 1000, 4800));
    // A low sound passes the muffle.
    const std::vector<std::int16_t> low =
        render(recipe_of("sound 1\nlength 1\nvoice sine\npitch 100\ngain 0.5\n"));
    Mixer low_open(4, 4);
    low_open.play(low.data(), n, at(1.0f, -1.0f));
    Mixer low_muffled(4, 4);
    low_muffled.play(low.data(), n, p);
    CHECK(rms_left(mix(low_muffled, 4800), 1000, 4800) ==
          doctest::Approx(rms_left(mix(low_open, 4800), 1000, 4800)).epsilon(0.03));
}
