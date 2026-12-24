#include "core/mixer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "core/engine_model.hpp"
#include "core/engine_spec.hpp"
#include "core/hash.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_sheet.hpp"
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

// An effect of a type (#407, Type volumes).
PlayOptions of_kind(SoundKind kind, bool pauses = true) {
    PlayOptions how;
    how.kind = kind;
    how.pauses = pauses;
    return how;
}

constexpr std::array<SoundKind, kSoundKinds> kKinds{SoundKind::None, SoundKind::Engines,
                                                    SoundKind::Guns, SoundKind::Explosions,
                                                    SoundKind::WindCues};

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

TEST_CASE("Each type volume scales only its own type's effects; the music has no types") {
    const std::vector<std::int16_t> dc(48000, 20000);
    const auto n = static_cast<int>(dc.size());
    // Every volume starts at 100, and each is kept from 0 to 100.
    Mixer fresh(4, 4);
    for (int v = 0; v < kVolumes; ++v) {
        CHECK(fresh.volume(static_cast<Volume>(v)) == 100);
    }
    fresh.set_volume(Volume::Guns, 150);
    CHECK(fresh.volume(Volume::Guns) == 100);
    fresh.set_volume(Volume::WindCues, -20);
    CHECK(fresh.volume(Volume::WindCues) == 0);
    CHECK(type_volume(SoundKind::Engines) == Volume::Engines);
    CHECK(type_volume(SoundKind::Guns) == Volume::Guns);
    CHECK(type_volume(SoundKind::Explosions) == Volume::Explosions);
    CHECK(type_volume(SoundKind::WindCues) == Volume::WindCues);
    CHECK(type_volume(SoundKind::None) == Volume::Effects); // none: Effects alone

    // One type at 50: a quarter for its own effects only, every other kind at full.
    for (const SoundKind turned : kKinds) {
        if (turned == SoundKind::None) {
            continue;
        }
        for (const SoundKind kind : kKinds) {
            CAPTURE(kind_word(turned));
            CAPTURE(kind_word(kind));
            Mixer m(4, 4);
            m.set_volume(type_volume(turned), 50);
            CHECK(m.volume(type_volume(turned)) == 50);
            m.play(dc.data(), n, at(1.0f, -1.0f), of_kind(kind));
            const std::vector<std::int16_t> out = mix(m, kRampFrames + 10);
            CHECK(left(out, kRampFrames + 5) == (kind == turned ? 4999 : 19999));
        }
    }

    // Every kind at once in one mix: each voice at its own type's volume, summed (each 5000 hard
    // left is 4999 at full).
    const std::vector<std::int16_t> quiet(48000, 5000);
    Mixer all(8, 4);
    all.set_volume(Volume::Engines, 50);    // a quarter: 1249
    all.set_volume(Volume::Guns, 0);        // silent
    all.set_volume(Volume::Explosions, 10); // a hundredth: 49
    all.set_volume(Volume::WindCues, 100);  // full: 4999
    for (const SoundKind kind : kKinds) {
        all.play(quiet.data(), n, at(1.0f, -1.0f), of_kind(kind));
    }
    std::vector<std::int16_t> out = mix(all, kRampFrames + 10);
    // None's 4999 first; the four types' summed before their one rounding (#408, The pause fade),
    // so a sample over their four roundings.
    CHECK(left(out, kRampFrames + 5) == 4999 + 1249 + 0 + 49 + 4999 + 1);

    // The music has no types: a note given one plays at the music's volume alone.
    Mixer tunes(4, 4);
    for (const SoundKind kind : kKinds) {
        if (kind != SoundKind::None) {
            tunes.set_volume(type_volume(kind), 0);
        }
    }
    PlayOptions note = kMusic;
    note.kind = SoundKind::Engines;
    tunes.play(dc.data(), n, at(1.0f, 1.0f), note);
    out = mix(tunes, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 19999);
}

TEST_CASE("An effect of no type follows Effects alone; a typed one, Effects times its type") {
    const std::vector<std::int16_t> dc(48000, 20000);
    const auto n = static_cast<int>(dc.size());
    Mixer m(4, 4);
    for (const SoundKind kind : kKinds) {
        if (kind != SoundKind::None) {
            m.set_volume(type_volume(kind), 0); // every type silent
        }
    }
    m.set_volume(Volume::Effects, 50);
    m.play(dc.data(), n, at(1.0f, -1.0f));                             // no type, on the left
    m.play(dc.data(), n, at(1.0f, 1.0f), of_kind(SoundKind::Engines)); // an engine, right
    std::vector<std::int16_t> out = mix(m, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 4999); // Effects' quarter: the types don't touch it
    CHECK(right(out, kRampFrames + 5) == 0);   // its type at 0: silent whatever Effects is

    // Effects x type: each squared, so 50 and 50 are a sixteenth.
    m.set_volume(Volume::Engines, 50);
    out = mix(m, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 1249); // 19999 / 16
    CHECK(left(out, kRampFrames + 5) == 4999);
    // And Master on top: a sixty-fourth.
    m.set_volume(Volume::Master, 50);
    out = mix(m, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 312);
    CHECK(left(out, kRampFrames + 5) == 1249);
    // Effects at 0 silences every type, whatever its own volume.
    m.set_volume(Volume::Engines, 100);
    m.set_volume(Volume::Effects, 0);
    out = mix(m, kRampFrames + 10);
    CHECK(right(out, kRampFrames + 5) == 0);
    CHECK(left(out, kRampFrames + 5) == 0);

    // The mute holds a typed effect like any other, and lets it back at its type's volume.
    Mixer muted(4, 4);
    muted.set_volume(Volume::Guns, 50);
    muted.play(dc.data(), n, at(1.0f, -1.0f), of_kind(SoundKind::Guns));
    muted.set_muted(true);
    out = mix(muted, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 0);
    muted.set_muted(false);
    out = mix(muted, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 4999);

    // Pausing holds a typed effect that pauses; one that doesn't (the sound board's) plays on at
    // its type's volume.
    Mixer paused(4, 4);
    paused.set_volume(Volume::Engines, 50);
    paused.play(dc.data(), n, at(1.0f, -1.0f), of_kind(SoundKind::Engines));
    paused.play(dc.data(), n, at(1.0f, 1.0f), of_kind(SoundKind::Engines, false));
    paused.pause_effects(true);
    out = mix(paused, kRampFrames + 10);
    CHECK(left(out, kRampFrames + 5) == 0);
    CHECK(right(out, kRampFrames + 5) == 4999);
}

TEST_CASE("A type volume plays through the same curve as the others, and glides to a change") {
    const std::vector<std::int16_t> dc(48000, 20000);
    const auto n = static_cast<int>(dc.size());
    // The curve: (P / 100) squared, as volume_gain, for each type.
    for (const SoundKind kind : kKinds) {
        if (kind == SoundKind::None) {
            continue;
        }
        for (int p = 0; p <= 100; p += 10) {
            CAPTURE(kind_word(kind));
            CAPTURE(p);
            Mixer m(4, 4);
            m.set_volume(type_volume(kind), p);
            m.play(dc.data(), n, at(1.0f, -1.0f), of_kind(kind));
            const std::vector<std::int16_t> out = mix(m, kRampFrames + 10);
            const int heard = left(out, kRampFrames + 5);
            CHECK(heard == static_cast<int>((std::int64_t{19999} * volume_gain(p)) >> 16));
            if (p > 0) {
                const double db = 20.0 * std::log10(heard / 19999.0);
                CHECK(db == doctest::Approx(40.0 * std::log10(p / 100.0)).epsilon(0.01));
            }
        }
    }

    // A change glides over kRampFrames, down and back up, with no jump.
    Mixer m(4, 4);
    m.play(dc.data(), n, at(1.0f, -1.0f), of_kind(SoundKind::WindCues));
    std::vector<std::int16_t> out = mix(m, 10);
    CHECK(left(out, 9) == 19999);
    m.set_volume(Volume::WindCues, 50);
    out = mix(m, kRampFrames + 10);
    CHECK(left(out, 0) > 19000); // it starts where it was
    for (int i = 1; i < kRampFrames + 10; ++i) {
        CAPTURE(i);
        CHECK(left(out, i) <= left(out, i - 1));
        CHECK(left(out, i - 1) - left(out, i) <= 15000 / kRampFrames + 2);
    }
    CHECK(left(out, kRampFrames / 2) == doctest::Approx(12499).epsilon(0.01)); // halfway
    CHECK(left(out, kRampFrames + 5) == 4999);
    m.set_volume(Volume::WindCues, 100);
    out = mix(m, kRampFrames + 10);
    for (int i = 1; i < kRampFrames + 10; ++i) {
        CHECK(left(out, i) >= left(out, i - 1));
        CHECK(left(out, i) - left(out, i - 1) <= 15000 / kRampFrames + 2);
    }
    CHECK(left(out, kRampFrames + 5) == 19999);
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

TEST_CASE("An engine loop plays at its rpm share and as a twin; a set glides the rpm and keeps the "
          "twin") {
    // A plain 1000 Hz sine as an engine. Its pitch through the mixer is the recipe's x the live
    // pitch (Doppler) x the engine's rpm factor x the rpm share: 1000 x 1.5 x 0.8 x 0.5 = 600 Hz.
    const Recipe tone = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\ngain 0.5\n");
    VoiceParams p = at(1.0f, -1.0f);
    p.pitch = 1.5f;
    p.rpm = 0.5f;
    p.engine.rpm_factor = kUnity * 4 / 5;
    p.engine.engines = 2; // a twin, in step (no detune), so its height shows it: sqrt 2 times one
    Mixer m(4, 4);
    const VoiceId id = m.play_continuous(tone, p);
    REQUIRE(id.valid());
    // The same as the synth plays it with those settings, sample for sample (the side's 0.99997).
    ContinuousVoice same;
    same.start(tone, 0, kUnity * 3 / 2, kUnity, p.engine, kUnity / 2);
    // The first frame where the mixer's left side isn't the synth's, or -1.
    const auto unlike_synth = [&](const std::vector<std::int16_t>& out, int frames) {
        std::vector<std::int16_t> direct(static_cast<std::size_t>(frames));
        same.render(direct.data(), frames);
        for (int i = 0; i < frames; ++i) {
            if (left(out, i) !=
                static_cast<std::int16_t>(
                    (direct[static_cast<std::size_t>(i)] * std::int64_t{65534}) >> 16)) {
                return i;
            }
        }
        return -1;
    };
    // Where the left side crosses zero going up, from `from` to `to`.
    const auto rising = [](const std::vector<std::int16_t>& out, int from, int to) {
        std::vector<int> ups;
        for (int i = from + 1; i < to; ++i) {
            if (left(out, i - 1) < 0 && left(out, i) >= 0) {
                ups.push_back(i);
            }
        }
        return ups;
    };
    const auto cycles = [&](const std::vector<std::int16_t>& out, int from, int to) {
        return static_cast<double>(rising(out, from, to).size());
    };
    const auto peak = [](const std::vector<std::int16_t>& out, int from, int to) {
        int most = 0;
        for (int i = from; i < to; ++i) {
            most = std::max(most, static_cast<int>(left(out, i)));
        }
        return static_cast<double>(most);
    };
    // One engine at gain 0.5 peaks at 16383; two in step at 0.707 each, sqrt 2 times that (to
    // within a sample's step either side of a crest, 0.3% at 1200 Hz).
    const double twin = 2.0 * 16383.0 * kTwinGain / 65536.0;

    std::vector<std::int16_t> out = mix(m, 48000);
    CHECK(unlike_synth(out, 48000) == -1);
    CHECK(cycles(out, 0, 48000) == doctest::Approx(600).epsilon(0.005));
    CHECK(peak(out, 0, 48000) == doctest::Approx(twin).epsilon(0.005));

    // Full throttle: the rpm glides from 600 Hz to 1200 over kGlideSamples (10 ms), with no jump:
    // the cycles in between, each no longer than the one before (to the sample).
    VoiceParams full = p;
    full.rpm = 1.0f;
    m.set(id, full);
    same.set_pitch(kUnity * 3 / 2); // what the mixer passes on, in its order
    same.set_rpm(kUnity);
    same.set_tune(p.engine);
    out = mix(m, 48000);
    CHECK(unlike_synth(out, 48000) == -1);
    const std::vector<int> ups = rising(out, 0, kGlideSamples + 200);
    REQUIRE(ups.size() >= 8);
    int between = 0;
    int last = 81;
    for (std::size_t k = 1; k < ups.size(); ++k) {
        const int period = ups[k] - ups[k - 1]; // 80 samples at 600 Hz, 40 at 1200
        CAPTURE(k);
        CHECK(period <= last + 1);
        CHECK(period >= 39);
        between += period > 44 && period < 76 ? 1 : 0;
        last = period;
    }
    CHECK(between >= 3); // gliding, not jumping
    CHECK(cycles(out, kGlideSamples, kGlideSamples + 24000) ==
          doctest::Approx(600).epsilon(0.005)); // 1200 Hz for half a second
    CHECK(peak(out, kGlideSamples, 48000) == doctest::Approx(twin).epsilon(0.005));

    // A later set that says one engine keeps the two it started with: the count is fixed when a
    // voice starts.
    VoiceParams one = full;
    one.engine.engines = 1;
    m.set(id, one);
    same.set_pitch(kUnity * 3 / 2);
    same.set_rpm(kUnity);
    same.set_tune(one.engine);
    out = mix(m, 4800);
    CHECK(unlike_synth(out, 4800) == -1);
    CHECK(peak(out, 0, 4800) == doctest::Approx(twin).epsilon(0.005));
    CHECK(peak(out, 0, 4800) > 22000.0); // one engine alone peaks at 16383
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

TEST_CASE("The muffle glides on and off without a jump, and once off leaves the sound as it was") {
    // A 4 kHz tone: 12 samples a cycle, at its peak on the 3rd of each 12. Muffled at 600 Hz it's
    // almost gone, so switching it straight off at a peak would jump nearly its whole height.
    const std::vector<std::int16_t> tone =
        render(recipe_of("sound 1\nlength 1\nvoice sine\npitch 4000\ngain 0.5\n"));
    const auto n = static_cast<int>(tone.size());
    Mixer clear(4, 4);
    clear.play(tone.data(), n, at(1.0f, -1.0f));
    const std::vector<std::int16_t> open = mix(clear, 4800);
    // A jump shows as a sample far from where the tone would carry on from the two before it (a
    // sine's x[n] is 2 cos(w) x[n-1] - x[n-2]). The muffle changing the tone's height and phase
    // moves it a little; a click moves it by the click's height.
    const auto jumpiest = [](const std::vector<std::int16_t>& out) {
        const double c = 2.0 * std::cos(2.0 * 3.14159265358979 * 4000.0 / 48000.0);
        const auto frames = static_cast<int>(out.size() / 2);
        double most = 0.0;
        for (int i = 2; i < frames; ++i) {
            most =
                std::max(most, std::abs(left(out, i) - (c * left(out, i - 1) - left(out, i - 2))));
        }
        return most;
    };
    CHECK(jumpiest(open) < 4.0); // the tone itself: only rounding
    // Under a sixteenth of its height (it's about a fiftieth; dropping the filter at once, even
    // after sweeping it open, jumps about a tenth, and switching it straight off nearly all of it).
    const double most = 16383.0 / 16.0;
    const auto run = [](Mixer& m, std::vector<std::int16_t>& into, int frames) {
        const std::vector<std::int16_t> more = mix(m, frames);
        into.insert(into.end(), more.begin(), more.end());
    };

    // Off: the cutoff sweeps up to open over kRampFrames, the plain sound fades back in over
    // another, then the filter goes.
    Mixer m(4, 4);
    VoiceParams dull = at(1.0f, -1.0f);
    dull.muffle_hz = 600.0f;
    const VoiceId id = m.play(tone.data(), n, dull);
    std::vector<std::int16_t> off = mix(m, 1203); // the next frame is a peak
    CHECK(rms_left(off, 600, 1200) < 0.05 * rms_left(open, 600, 1200));
    m.set(id, at(1.0f, -1.0f));
    run(m, off, 1200);
    CHECK(jumpiest(off) < most);
    for (int i = 1203 + 2 * kRampFrames; i < 2403; ++i) {
        CAPTURE(i);
        CHECK(left(off, i) == left(open, i)); // the filter has gone: exactly as clear
    }

    // On again: its cutoff sweeps down from open as the filtered sound fades in, no jump either.
    std::vector<std::int16_t> on(off.end() - 4, off.end()); // the two frames before
    m.set(id, dull);
    run(m, on, 1200);
    CHECK(jumpiest(on) < most);
    CHECK(rms_left(on, kRampFrames + 300, 1200) < 0.05 * rms_left(open, 600, 1200));

    // On, then off again before it has got there: still no jump, and back to the plain sound.
    Mixer quick(4, 4);
    const VoiceId q = quick.play(tone.data(), n, at(1.0f, -1.0f));
    std::vector<std::int16_t> both = mix(quick, 1203);
    quick.set(q, dull);
    run(quick, both, kRampFrames / 2);
    quick.set(q, at(1.0f, -1.0f));
    run(quick, both, 1200);
    CHECK(jumpiest(both) < most);
    CHECK(left(both, 2400) == left(open, 2400));
}

TEST_CASE("Thinning waiting commands drops plays and stale settings, never a start, stop or bank") {
    using Kind = MixerCommand::Kind;
    const auto cmd = [](Kind kind, std::uint16_t handle = 0, int value = 0) {
        MixerCommand c;
        c.kind = kind;
        c.handle = handle;
        c.values = {value, value, value, value};
        c.flag = value != 0;
        return c;
    };
    std::vector<MixerCommand> waiting{
        cmd(Kind::Play),               // dropped: a one-shot that late
        cmd(Kind::Set, 1, 10),         // dropped: its voice's stop follows
        cmd(Kind::Volumes, 0, 30),     // dropped: later volumes follow
        cmd(Kind::TypeVolumes, 0, 70), // dropped: later type volumes follow
        cmd(Kind::Stop, 1),            // kept
        cmd(Kind::Start, 1),           // kept: the handle again, a new voice
        cmd(Kind::Set, 2, 20),         // dropped: a later setting of 2 follows
        cmd(Kind::Mute, 0, 1),         // dropped: a later mute follows
        cmd(Kind::Set, 1, 40),         // kept: the new voice's latest
        cmd(Kind::Bank),               // kept
        cmd(Kind::Set, 2, 50),         // kept
        cmd(Kind::Volumes, 0, 60),     // kept: the latest volumes, a type volume after it
        cmd(Kind::TypeVolumes, 0, 80), // kept: the latest type volumes
        cmd(Kind::StopAll),            // kept
        cmd(Kind::Play),               // dropped
        cmd(Kind::StartHits, 3),       // kept: a hit stream
        cmd(Kind::Hits, 3),            // dropped: hits that late
        cmd(Kind::StartBlast, 4),      // kept: a bomb's blast, its handle taken
        cmd(Kind::StartCrash, 5),      // kept: a crash
        cmd(Kind::Mute, 0, 0),         // kept
        cmd(Kind::Pause, 0, 1),        // kept
        cmd(Kind::Background, 0, 1),   // kept
    };
    thin_commands(waiting);
    struct Want {
        Kind kind;
        std::uint16_t handle;
        int value;
    };
    const std::vector<Want> want{
        {Kind::Stop, 1, 0},         {Kind::Start, 1, 0},      {Kind::Set, 1, 40},
        {Kind::Bank, 0, 0},         {Kind::Set, 2, 50},       {Kind::Volumes, 0, 60},
        {Kind::TypeVolumes, 0, 80}, {Kind::StopAll, 0, 0},    {Kind::StartHits, 3, 0},
        {Kind::StartBlast, 4, 0},   {Kind::StartCrash, 5, 0}, {Kind::Mute, 0, 0},
        {Kind::Pause, 0, 1},        {Kind::Background, 0, 1},
    };
    REQUIRE(waiting.size() == want.size());
    for (std::size_t i = 0; i < want.size(); ++i) {
        CAPTURE(i);
        CHECK(waiting[i].kind == want[i].kind);
        CHECK(waiting[i].handle == want[i].handle);
        CHECK(waiting[i].values[0] == want[i].value);
        CHECK(waiting[i].values[3] == want[i].value); // all four type volumes come through
    }
    // However many type volume changes wait, the latest always stays: a later one of another
    // kind (the volumes, the mute) never drops it.
    std::vector<MixerCommand> types;
    for (int i = 0; i <= 100; i += 10) {
        types.push_back(cmd(Kind::TypeVolumes, 0, i));
        types.push_back(cmd(Kind::Volumes, 0, 100 - i));
        types.push_back(cmd(Kind::Mute, 0, i % 20));
    }
    thin_commands(types);
    REQUIRE(types.size() == 3);
    CHECK(types[0].kind == Kind::TypeVolumes);
    const std::array<int, 4> latest{100, 100, 100, 100};
    CHECK(types[0].values == latest);
    CHECK(types[1].kind == Kind::Volumes);
    CHECK(types[1].values[0] == 0);
    CHECK(types[2].kind == Kind::Mute);

    // However many wait, a start (an engine model's, #419, and a plane's guns', #408, too), a gun
    // voice's rounds (each frame's are new ones: one dropped would be shots never heard), a stop,
    // stop all and a bank all stay, in order.
    const std::array<Kind, 7> kept{Kind::Start, Kind::StartEngine, Kind::StartGuns, Kind::Fire,
                                   Kind::Stop,  Kind::StopAll,     Kind::Bank};
    std::vector<MixerCommand> keepers;
    for (int i = 0; i < 10000; ++i) {
        keepers.push_back(cmd(kept[static_cast<std::size_t>(i) % kept.size()],
                              static_cast<std::uint16_t>(i % 4), i));
    }
    thin_commands(keepers);
    REQUIRE(keepers.size() == 10000);
    for (int i = 0; i < 10000; ++i) {
        const MixerCommand& c = keepers[static_cast<std::size_t>(i)];
        REQUIRE(c.kind == kept[static_cast<std::size_t>(i) % kept.size()]);
        REQUIRE(c.values[0] == i);
    }
    // A gun voice's settings still thin round its rounds: only the latest stays.
    std::vector<MixerCommand> guns{
        cmd(Kind::StartGuns, 7, 1), cmd(Kind::Fire, 7, 2), cmd(Kind::Set, 7, 3),
        cmd(Kind::Fire, 7, 4),      cmd(Kind::Set, 7, 5),  cmd(Kind::Fire, 7, 6),
    };
    thin_commands(guns);
    REQUIRE(guns.size() == 5);
    CHECK(guns[0].kind == Kind::StartGuns);
    CHECK(guns[1].values[0] == 2);
    CHECK(guns[2].values[0] == 4);
    CHECK(guns[3].kind == Kind::Set);
    CHECK(guns[3].values[0] == 5);
    CHECK(guns[4].values[0] == 6);
    std::vector<MixerCommand> none;
    thin_commands(none);
    CHECK(none.empty());
}

// ---- Engine-model voices (#419, build plan C) ----

namespace {

// A small V12, on a Spitfire's row.
EngineBuild engine_build() {
    const EngineSpecParse p =
        parse_engine_spec("name V12\n"
                          "layout vee 12 60\n"
                          "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                          "rpm idle 600\n"
                          "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
                          "pulse rise 0.3 decay 1.0 dip 0.5\n"
                          "stub 0.1\n"
                          "jitter 0.25 timing 0.1 wander 0.03 1.0\n"
                          "flow 0.4\n");
    REQUIRE(p.ok());
    return build_engine(p.spec, EngineRow{});
}

constexpr EngineRow kRow{3000, 3, 4770, 3280, false};

VoiceParams engine_at(int rpm, double load, float pitch = 1.0f) {
    VoiceParams v;
    v.pitch = pitch;
    v.model[0] = {rpm * kUnity, static_cast<std::int32_t>(std::lround(load * kUnity)), 0, 150,
                  true};
    return v;
}

} // namespace

TEST_CASE("An engine-model voice plays its engine on its plane's row, fading in over 0.3 s") {
    Mixer m(8, 2);
    const EngineBuild build = engine_build();
    const VoiceId id = m.play_engine(build, kRow, 1, {11u, 22u}, engine_at(3000, 1.0));
    REQUIRE(id.valid());
    CHECK(m.engines_playing() == 1);
    const std::vector<std::int16_t> out = mix(m, kSampleRate);
    // The model as rendered on its own (set to the row), at 0.707 a side, once faded in.
    EngineBuild on_row = build;
    set_row(on_row, kRow);
    const std::vector<std::int16_t> model =
        render_engine(on_row, 11u, engine_at(3000, 1.0).model[0], kSampleRate);
    for (int i = kModelAttack + kRampFrames; i < kSampleRate; i += 97) {
        CAPTURE(i);
        CHECK(std::abs(left(out, i) - model[static_cast<std::size_t>(i)] * 46341 / 65536) <= 2);
        CHECK(left(out, i) == right(out, i));
    }
    // Quieter while it fades in.
    CHECK(rms_left(out, 0, kSampleRate / 20) < 0.5 * rms_left(out, kSampleRate / 2, kSampleRate));
    CHECK(m.playing(id));
}

TEST_CASE("An engine-model voice's pitch is a time scale: at 2, every other sample of it at 1") {
    const EngineBuild build = engine_build();
    Mixer one(8, 2);
    Mixer two(8, 2);
    (void)one.play_engine(build, kRow, 1, {5u, 6u}, engine_at(2400, 0.8, 1.0f));
    (void)two.play_engine(build, kRow, 1, {5u, 6u}, engine_at(2400, 0.8, 2.0f));
    const std::vector<std::int16_t> a = mix(one, 2 * kSampleRate);
    const std::vector<std::int16_t> b = mix(two, kSampleRate);
    for (int i = kModelAttack + kRampFrames; i < kSampleRate; i += 31) {
        CAPTURE(i);
        CHECK(left(b, i) == left(a, 2 * i));
    }
    // Past 2 it's held there: Doppler never takes it further.
    Mixer three(8, 2);
    (void)three.play_engine(build, kRow, 1, {5u, 6u}, engine_at(2400, 0.8, 3.0f));
    const std::vector<std::int16_t> c = mix(three, kSampleRate);
    for (int i = kModelAttack + kRampFrames; i < kSampleRate; i += 31) {
        CHECK(left(c, i) == left(b, i));
    }
}

TEST_CASE("A stopped engine-model voice fades out over 0.4 s and gives its engines back; one whose "
          "engines have stopped turning goes sooner") {
    const EngineBuild build = engine_build();
    Mixer m(8, 2);
    const VoiceId id = m.play_engine(build, kRow, 2, {1u, 2u}, engine_at(3000, 1.0));
    (void)mix(m, kSampleRate / 2);
    m.stop(id);
    CHECK(m.playing(id));
    const std::vector<std::int16_t> out = mix(m, kModelRelease + 2 * kMixChunk);
    CHECK_FALSE(m.playing(id));
    CHECK(m.engines_playing() == 0);
    CHECK(m.active() == 0);
    // It faded: the last tenth of a second before the end far quieter than the first.
    CHECK(rms_left(out, kModelRelease - kSampleRate / 10, kModelRelease) <
          0.3 * rms_left(out, 0, kSampleRate / 10));
    // Spun down first (the revs at 0, firing nothing): once its engines are still, it goes
    // before the fade would end.
    const VoiceId still = m.play_engine(build, kRow, 1, {3u, 4u}, engine_at(3000, 1.0));
    (void)mix(m, kSampleRate / 2);
    VoiceParams stopped = engine_at(0, 0.0);
    stopped.model[0].firing = false;
    m.set(still, stopped);
    (void)mix(m, kSampleRate / 10); // its last pulses ring out
    m.stop(still);
    (void)mix(m, kMixChunk);
    CHECK_FALSE(m.playing(still));
    CHECK(m.engines_playing() == 0);
}

TEST_CASE(
    "Engine-model voices come from a fixed pool: one fading out gives way, none playing does") {
    const EngineBuild build = engine_build();
    Mixer m(kEngineModelVoices + 8, 2);
    std::vector<VoiceId> ids;
    for (int i = 0; i < kEngineModelVoices; ++i) {
        ids.push_back(m.play_engine(build, kRow, 1, {static_cast<std::uint32_t>(i), 0u},
                                    engine_at(3000, 1.0)));
        REQUIRE(ids.back().valid());
    }
    CHECK(m.engines_playing() == kEngineModelVoices);
    // All playing: no more.
    CHECK_FALSE(m.play_engine(build, kRow, 1, {99u, 0u}, engine_at(3000, 1.0)).valid());
    // One let go: the next takes its engines at once.
    m.stop(ids[3]);
    const VoiceId next = m.play_engine(build, kRow, 1, {99u, 0u}, engine_at(3000, 1.0));
    CHECK(next.valid());
    CHECK_FALSE(m.playing(ids[3]));
    CHECK(m.engines_playing() == kEngineModelVoices);
    // A voice taken by the voice cap gives its engines back too.
    Mixer tight(2, 2);
    (void)tight.play_engine(build, kRow, 1, {1u, 0u}, engine_at(3000, 1.0));
    (void)tight.play_engine(build, kRow, 1, {2u, 0u}, engine_at(3000, 1.0));
    CHECK(tight.engines_playing() == 2);
    const Recipe loop = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 500\n");
    (void)tight.play_continuous(loop, at(2.0f));
    CHECK(tight.engines_playing() == 1);
    // Paused and held, one stopped is gone at once, its engines back.
    Mixer held(8, 2);
    const VoiceId h = held.play_engine(build, kRow, 1, {1u, 0u}, engine_at(3000, 1.0));
    held.pause_effects(true);
    (void)mix(held, kRampFrames * 2);
    held.stop(h);
    (void)mix(held, kMixChunk);
    CHECK(held.engines_playing() == 0);
}

TEST_CASE("An engine-model voice that can't have a voice ends nothing: one fading out plays on") {
    const EngineBuild build = engine_build();
    // Every engine on the music's voices, the effects' one voice taken by something louder.
    Mixer m(1, kEngineModelVoices);
    PlayOptions music;
    music.bus = Bus::Music;
    std::vector<VoiceId> ids;
    for (int i = 0; i < kEngineModelVoices; ++i) {
        ids.push_back(m.play_engine(build, kRow, 1, {static_cast<std::uint32_t>(i), 0u},
                                    engine_at(3000, 1.0), music));
        REQUIRE(ids.back().valid());
    }
    const Recipe loop = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 500\n");
    REQUIRE(m.play_continuous(loop, at(2.0f)).valid());
    (void)mix(m, kModelAttack); // faded in
    m.stop(ids[5]);             // fading out: its engines could be given up
    (void)mix(m, kMixChunk);
    REQUIRE(m.playing(ids[5]));
    // A quieter engine on the effects: no voice for it, so no engines are taken either.
    VoiceParams quiet = engine_at(3000, 1.0);
    quiet.gain = 0.5f;
    CHECK_FALSE(m.play_engine(build, kRow, 1, {99u, 0u}, quiet).valid());
    CHECK(m.playing(ids[5]));
    CHECK(m.engines_playing() == kEngineModelVoices);
    // On the music's, where the fading one is the quietest, it takes that one's voice and engines.
    const VoiceId next = m.play_engine(build, kRow, 1, {99u, 0u}, quiet, music);
    CHECK(next.valid());
    CHECK_FALSE(m.playing(ids[5]));
    CHECK(m.engines_playing() == kEngineModelVoices);
}

namespace {

// An effect kept (#408, The voice limit).
PlayOptions kept_effect() {
    PlayOptions how;
    how.keep = true;
    return how;
}

// A gun table one sample long, `value` in every mix: each shot a single click.
GunTables gun_click(std::int16_t value = 1000) {
    GunTables t;
    t.rpm = 1200;
    t.length = 1;
    t.variants = 1;
    t.samples.assign(kGunMixes, value);
    return t;
}

} // namespace

TEST_CASE("A kept voice is never dropped for another; at most kMaxKept are kept; with every voice "
          "kept a new one is refused") {
    const std::vector<std::int16_t> dc(48000, 1000);
    const auto n = static_cast<int>(dc.size());
    Mixer m(3, 1);
    const VoiceId bed = m.play(dc.data(), n, at(0.1f), kept_effect());
    CHECK(m.kept(bed));
    const VoiceId a = m.play(dc.data(), n, at(0.5f));
    const VoiceId b = m.play(dc.data(), n, at(0.6f));
    CHECK_FALSE(m.kept(a));
    CHECK_FALSE(m.take_dropped().valid()); // none ended for those
    // Full: the quietest that isn't kept goes, and is told.
    const VoiceId c = m.play(dc.data(), n, at(0.9f));
    CHECK(c.valid());
    CHECK(m.playing(bed));
    CHECK_FALSE(m.playing(a));
    CHECK(m.take_dropped() == a);
    CHECK_FALSE(m.take_dropped().valid()); // told once
    // A kept newcomer starts even quieter than every voice playing.
    const VoiceId guns = m.play(dc.data(), n, at(0.05f), kept_effect());
    CHECK(guns.valid());
    CHECK(m.kept(guns));
    CHECK(m.take_dropped() == b);
    // An unkept quieter one is refused, as ever, and ends nothing.
    CHECK_FALSE(m.play(dc.data(), n, at(0.01f)).valid());
    CHECK_FALSE(m.take_dropped().valid());

    // At most kMaxKept at once: one more asked for isn't kept.
    Mixer many(6, 1);
    for (int k = 0; k < kMaxKept; ++k) {
        CHECK(many.kept(many.play(dc.data(), n, at(0.5f), kept_effect())));
    }
    const VoiceId fourth = many.play(dc.data(), n, at(0.5f), kept_effect());
    CHECK(fourth.valid());
    CHECK_FALSE(many.kept(fourth));

    // Every voice kept (a cap under kMaxKept + 1): nothing more starts.
    Mixer small(2, 1);
    const VoiceId x = small.play(dc.data(), n, at(0.2f), kept_effect());
    const VoiceId y = small.play(dc.data(), n, at(0.2f), kept_effect());
    CHECK_FALSE(small.play(dc.data(), n, at(2.0f)).valid());
    CHECK_FALSE(small.play(dc.data(), n, at(2.0f), kept_effect()).valid());
    CHECK(small.playing(x));
    CHECK(small.playing(y));
    // A kept voice stopped is let go like any other: it fades, and the next can take it.
    small.stop(x);
    CHECK(small.play(dc.data(), n, at(0.5f)).valid());
    CHECK_FALSE(small.playing(x));
}

TEST_CASE("The drop order is by heard gain: a voice's gain times its type's volume, so a type at 0 "
          "goes first") {
    const std::vector<std::int16_t> dc(48000, 1000);
    const auto n = static_cast<int>(dc.size());
    Mixer m(2, 1);
    const VoiceId engine = m.play(dc.data(), n, at(1.0f), of_kind(SoundKind::Engines));
    const VoiceId gun = m.play(dc.data(), n, at(0.2f), of_kind(SoundKind::Guns));
    // At full, the quieter goes.
    Mixer same(2, 1);
    const VoiceId e2 = same.play(dc.data(), n, at(1.0f), of_kind(SoundKind::Engines));
    const VoiceId g2 = same.play(dc.data(), n, at(0.2f), of_kind(SoundKind::Guns));
    CHECK(same.play(dc.data(), n, at(0.5f)).valid());
    CHECK(same.playing(e2));
    CHECK_FALSE(same.playing(g2));
    // The engines at 0: theirs is heard at nothing, and goes first.
    m.set_volume(Volume::Engines, 0);
    CHECK(m.play(dc.data(), n, at(0.5f)).valid());
    CHECK_FALSE(m.playing(engine));
    CHECK(m.playing(gun));
    CHECK(m.take_dropped() == engine);
    // A newcomer of a type at 0 is heard at nothing: refused while every voice is louder.
    m.set_volume(Volume::Explosions, 0);
    CHECK_FALSE(m.play(dc.data(), n, at(2.0f), of_kind(SoundKind::Explosions)).valid());
    // The type at half (a quarter's gain): a 0.2 gun is heard at 0.05.
    Mixer half(2, 1);
    half.set_volume(Volume::Guns, 50);
    const VoiceId g3 = half.play(dc.data(), n, at(0.8f), of_kind(SoundKind::Guns));
    const VoiceId h = half.play(dc.data(), n, at(0.3f));
    CHECK(half.play(dc.data(), n, at(0.25f)).valid());
    CHECK_FALSE(half.playing(g3)); // 0.8 x 0.25 = 0.2: the quietest as heard
    CHECK(half.playing(h));
    // A type at 0 is the first to go, before an older voice still heard fading out; that one goes
    // next, before any still playing.
    Mixer both(3, 1);
    const VoiceId fading = both.play(dc.data(), n, at(1.0f));
    const VoiceId muted = both.play(dc.data(), n, at(1.0f), of_kind(SoundKind::Engines));
    const VoiceId quiet = both.play(dc.data(), n, at(0.1f));
    both.set_volume(Volume::Engines, 0);
    both.stop(fading);
    CHECK(both.play(dc.data(), n, at(0.5f)).valid());
    CHECK(both.playing(fading));
    CHECK_FALSE(both.playing(muted));
    CHECK(both.take_dropped() == muted);
    CHECK(both.play(dc.data(), n, at(0.5f)).valid());
    CHECK_FALSE(both.playing(fading));
    CHECK_FALSE(both.take_dropped().valid()); // it had been let go already
    CHECK(both.playing(quiet));
}

TEST_CASE("The pause fade applies the share once: at 100 and every type at 100 the mix is the "
          "single sum, exactly") {
    // Odd levels in every kind, so any per-type rounding would show.
    std::vector<std::int16_t> a(4800);
    std::vector<std::int16_t> b(4800);
    for (std::size_t i = 0; i < a.size(); ++i) {
        a[i] = static_cast<std::int16_t>((i * 7919u) % 20011u) - 10005;
        b[i] = static_cast<std::int16_t>((i * 104729u) % 13007u) - 6503;
    }
    Mixer typed(8, 4);
    Mixer plain(8, 4);
    PlayOptions free_engine = of_kind(SoundKind::Engines, false);
    typed.play(a.data(), 4800, at(0.731f, -0.3f), of_kind(SoundKind::Engines));
    typed.play(b.data(), 4800, at(0.577f, 0.6f), of_kind(SoundKind::Guns));
    typed.play(a.data(), 4800, at(0.333f, 0.1f), of_kind(SoundKind::WindCues));
    typed.play(b.data(), 4800, at(0.9f, -0.8f), free_engine);
    plain.play(a.data(), 4800, at(0.731f, -0.3f));
    plain.play(b.data(), 4800, at(0.577f, 0.6f));
    plain.play(a.data(), 4800, at(0.333f, 0.1f));
    PlayOptions free_plain;
    free_plain.pauses = false;
    plain.play(b.data(), 4800, at(0.9f, -0.8f), free_plain);
    CHECK(mix(typed, 4800) == mix(plain, 4800));
}

TEST_CASE("The effects' free voices: those not in use, one ringing out not yet among them; the "
          "music's are its own") {
    const std::vector<std::int16_t> dc(48000, 1000);
    Mixer m(3, 2);
    CHECK(m.free_voices(Bus::Effects) == 3);
    CHECK(m.free_voices(Bus::Music) == 2);
    const VoiceId a = m.play(dc.data(), 48000, at(1.0f));
    m.play(dc.data(), 48000, at(1.0f));
    m.play(dc.data(), 48000, at(1.0f), kMusic);
    CHECK(m.free_voices(Bus::Effects) == 1);
    CHECK(m.free_voices(Bus::Music) == 1);
    m.stop(a);
    CHECK(m.free_voices(Bus::Effects) == 1); // fading out
    (void)mix(m, 2 * kRampFrames);
    CHECK(m.free_voices(Bus::Effects) == 2);
}

TEST_CASE("A gun voice's pitch is its Doppler ratio, from its start and as it's set; no other "
          "voice's") {
    const GunTables t = gun_click();
    const std::array<GunSlotPlay, kMaxGunSlots> slots{{{&t, GunMix::Outside, 1200, 4}}};
    GunSoundParams p;
    p.body = false;
    Mixer m(8, 2);
    VoiceParams heard = at(0.5f);
    heard.pitch = 1.25f;
    const VoiceId id = m.play_guns(slots, 1, {3}, p, heard);
    REQUIRE(m.gun_voice(id) != nullptr);
    CHECK(m.gun_voice(id)->pace() == kUnity * 5 / 4);
    heard.pitch = 0.75f;
    m.set(id, heard);
    CHECK(m.gun_voice(id)->pace() == kUnity * 3 / 4);
    // Your own, at the defaults.
    const VoiceId yours = m.play_guns(slots, 1, {3}, p, at(0.4f));
    CHECK(m.gun_voice(yours)->pace() == kUnity);
}

TEST_CASE("A gun voice fires the rounds it's given; stopped, its shots ring out and it's gone; the "
          "pool's last free voice") {
    const GunTables t = gun_click();
    std::array<GunSlotPlay, kMaxGunSlots> slots{{{&t, GunMix::Close, 1200, 1}}};
    GunSoundParams p;
    p.body = false;
    Mixer m(48, 4);
    const VoiceId id = m.play_guns(slots, 1, {3}, p, at(1.0f), of_kind(SoundKind::Guns));
    REQUIRE(id.valid());
    CHECK(m.guns_playing() == 1);
    REQUIRE(m.gun_voice(id) != nullptr);
    CHECK(m.gun_voice(id)->stats().rounds == 0);
    mix(m, 2400);
    CHECK(m.gun_voice(id)->stats().shots == 0); // nothing until its rounds
    m.fire(id, {3});
    std::vector<std::int16_t> out = mix(m, kSampleRate / 2);
    CHECK(m.gun_voice(id)->stats().shots == 3);
    CHECK(std::any_of(out.begin(), out.end(), [](std::int16_t v) { return v != 0; }));
    // Stopped: no more shots, even given rounds; gone once rung out.
    m.fire(id, {2});
    m.stop(id);
    m.fire(id, {5});
    CHECK(m.playing(id));
    mix(m, kSampleRate / 2);
    CHECK_FALSE(m.playing(id));
    CHECK(m.guns_playing() == 0);
    // Only a gun voice takes rounds.
    const std::vector<std::int16_t> dc(48000, 1000);
    const VoiceId other = m.play(dc.data(), 48000, at(1.0f));
    m.fire(other, {1});
    CHECK(m.gun_voice(other) == nullptr);

    // The pool: kGunVoices at once; full, one ringing out gives its own up, else none starts.
    Mixer pool(64, 4);
    std::vector<VoiceId> ids;
    for (int k = 0; k < kGunVoices; ++k) {
        ids.push_back(pool.play_guns(slots, 1, {static_cast<std::uint32_t>(k + 1)}, p, at(1.0f)));
        CHECK(ids.back().valid());
    }
    CHECK(pool.guns_playing() == kGunVoices);
    CHECK_FALSE(pool.play_guns(slots, 1, {99}, p, at(1.0f)).valid());
    pool.stop(ids[5]);
    const VoiceId next = pool.play_guns(slots, 1, {99}, p, at(1.0f));
    CHECK(next.valid());
    CHECK_FALSE(pool.playing(ids[5]));
    CHECK(pool.guns_playing() == kGunVoices);
}

TEST_CASE(
    "A hit stream plays the hits it's given; stopped, they ring out and it's gone; hits on you "
    "keep their sides, muffled or not; the pool's last free stream") {
    HitTables t;
    t.sounds.assign(static_cast<std::size_t>(kCalibres * kHitSurfaces * kHitVariants), {0, 4800});
    t.samples.assign(4800, 1000);
    GunSoundParams p;
    p.drive_cdb = 0;
    p.ceiling_cdb = 0;
    Mixer m(48, 4);
    const VoiceId id = m.play_hits(&t, p, HitBody::None, true, at(1.0f), of_kind(SoundKind::Guns));
    REQUIRE(id.valid());
    CHECK(m.hits_playing() == 1);
    REQUIRE(m.hit_voice(id) != nullptr);
    CHECK(m.gun_voice(id) == nullptr);
    std::vector<std::int16_t> out = mix(m, 1024);
    CHECK(std::all_of(out.begin(), out.end(), [](std::int16_t v) { return v == 0; }));
    // One in the middle: alike on both sides, at 0.707. One hard left: 1.41 of that there, nothing
    // on the right.
    HitShot h;
    m.hit(id, h);
    out = mix(m, 4096);
    CHECK(left(out, 2000) == doctest::Approx(707).epsilon(0.005));
    CHECK(left(out, 2000) == right(out, 2000));
    mix(m, 4096);
    h.pan = -kUnity;
    m.hit(id, h);
    out = mix(m, 2048);
    CHECK(left(out, 1500) == doctest::Approx(1000).epsilon(0.005));
    CHECK(std::abs(static_cast<int>(right(out, 1500))) <= 1);
    // Muffled (damage's, one day), each side through its own filter.
    VoiceParams dull = at(1.0f);
    dull.muffle_hz = 600.0f;
    m.set(id, dull);
    mix(m, 1024);
    out = mix(m, 256);
    CHECK(left(out, 100) == doctest::Approx(1000).epsilon(0.02));
    CHECK(std::abs(static_cast<int>(right(out, 100))) <= 2);
    // Its pitch is its Doppler ratio.
    dull.pitch = 1.5f;
    m.set(id, dull);
    CHECK(m.hit_voice(id)->pace() == kUnity * 3 / 2);
    // Stopped: no more, and gone once rung out.
    m.stop(id);
    m.hit(id, h);
    CHECK(m.playing(id));
    mix(m, kSampleRate / 2);
    CHECK_FALSE(m.playing(id));
    CHECK(m.hits_playing() == 0);
    // No tables, no stream; and only a stream takes hits.
    CHECK_FALSE(m.play_hits(nullptr, p, HitBody::Air, false, at(1.0f)).valid());
    const VoiceId other = m.play(t.samples.data(), 4800, at(1.0f));
    m.hit(other, h);
    CHECK(m.hit_voice(other) == nullptr);

    Mixer pool(64, 4);
    std::vector<VoiceId> ids;
    for (int k = 0; k < kHitVoices; ++k) {
        ids.push_back(pool.play_hits(&t, p, HitBody::Air, false, at(1.0f)));
        CHECK(ids.back().valid());
    }
    CHECK_FALSE(pool.play_hits(&t, p, HitBody::Air, false, at(1.0f)).valid());
    pool.stop(ids[3]);
    CHECK(pool.play_hits(&t, p, HitBody::Air, false, at(1.0f)).valid());
    CHECK_FALSE(pool.playing(ids[3]));
    CHECK(pool.hits_playing() == kHitVoices);
}

TEST_CASE("A gun voice and a hit stream hold their banks: in use while they play and ring out, and "
          "free once they're gone") {
    const int guns = 0;
    const int hits = 0;
    const GunTables shots = gun_click();
    const std::array<GunSlotPlay, kMaxGunSlots> slots{{{&shots, GunMix::Close, 1200, 1}}};
    HitTables t;
    t.sounds.assign(static_cast<std::size_t>(kCalibres * kHitSurfaces * kHitVariants), {0, 4800});
    t.samples.assign(4800, 1000);
    Mixer m(48, 4);
    PlayOptions how = of_kind(SoundKind::Guns);
    how.owner = &guns;
    const VoiceId gun = m.play_guns(slots, 1, {3}, {}, at(1.0f), how);
    how.owner = &hits;
    const VoiceId hit = m.play_hits(&t, {}, HitBody::Air, false, at(1.0f), how);
    REQUIRE(gun.valid());
    REQUIRE(hit.valid());
    m.fire(gun, {3});
    m.hit(hit, {});
    mix(m, 1024);
    CHECK(m.uses(&guns));
    CHECK(m.uses(&hits));
    // Stopped, they still read their tables until the last shot and hit have rung out.
    m.stop(gun);
    m.stop(hit);
    mix(m, 256);
    CHECK(m.playing(gun));
    CHECK(m.playing(hit));
    CHECK(m.uses(&guns));
    CHECK(m.uses(&hits));
    mix(m, kSampleRate / 2);
    CHECK_FALSE(m.playing(gun));
    CHECK_FALSE(m.playing(hit));
    CHECK_FALSE(m.uses(&guns));
    CHECK_FALSE(m.uses(&hits));
}

TEST_CASE("Your engine, guns and hits are all kept, and a hit stream follows the Guns volume") {
    HitTables t;
    t.sounds.assign(static_cast<std::size_t>(kCalibres * kHitSurfaces * kHitVariants), {0, 48000});
    t.samples.assign(48000, 1000);
    Mixer m(4, 1);
    const std::vector<std::int16_t> dc(48000, 1000);
    PlayOptions keep = of_kind(SoundKind::Guns);
    keep.keep = true;
    std::array<VoiceId, 3> kept{m.play(dc.data(), 48000, at(0.01f), keep),
                                m.play(dc.data(), 48000, at(0.01f), keep),
                                m.play_hits(&t, {}, HitBody::None, true, at(0.01f), keep)};
    for (int k = 0; k < 10; ++k) {
        m.play(dc.data(), 48000, at(1.0f));
    }
    for (const VoiceId id : kept) {
        CHECK(m.kept(id));
        CHECK(m.playing(id));
    }
    Mixer quiet(4, 1);
    const VoiceId id =
        quiet.play_hits(&t, {}, HitBody::Air, false, at(1.0f), of_kind(SoundKind::Guns));
    quiet.hit(id, {});
    quiet.set_volume(Volume::Guns, 0);
    mix(quiet, 1024);
    const std::vector<std::int16_t> out = mix(quiet, 1024);
    CHECK(std::all_of(out.begin(), out.end(), [](std::int16_t v) { return v == 0; }));
}

// ---- The final limiter (#409, design/sound_blasts.md, The mix) ----

namespace {

// Noise as a constant sound, at `peak` of full scale.
std::vector<std::int16_t> noise(int length, int peak, std::uint32_t seed) {
    std::vector<std::int16_t> s;
    std::uint32_t x = seed;
    for (int i = 0; i < length; ++i) {
        x ^= x << 13u;
        x ^= x >> 17u;
        x ^= x << 5u;
        s.push_back(static_cast<std::int16_t>(static_cast<int>(x % 65536u) * peak / 32768 - peak));
    }
    return s;
}

} // namespace

TEST_CASE("The final limiter leaves a mix under its ceiling sample for sample unchanged, 1 ms "
          "later") {
    const std::vector<std::int16_t> a = noise(48'000, 15'000, 1);
    const std::vector<std::int16_t> b = noise(48'000, 15'000, 2);
    Mixer plain(8, 2);
    Mixer played(8, 2);
    for (Mixer* m : {&plain, &played}) {
        (void)m->play(a.data(), static_cast<int>(a.size()), at(1.0f, -0.4f));
        (void)m->play(b.data(), static_cast<int>(b.size()), at(0.9f, 0.7f), kMusic);
    }
    constexpr int kFrames = 40'000;
    const std::vector<std::int16_t> want = mix(plain, kFrames);
    std::vector<std::int16_t> got(static_cast<std::size_t>(kFrames) * 2);
    // (in blocks of any size, as a device asks)
    for (int done = 0, n = 1; done < kFrames; done += n, n = n * 7 % 997 + 1) {
        n = std::min(n, kFrames - done);
        played.play_out(got.data() + 2 * done, n);
    }
    for (int i = 0; i < 2 * kFinalLook; ++i) {
        REQUIRE(got[static_cast<std::size_t>(i)] == 0);
    }
    const auto look = static_cast<std::ptrdiff_t>(2 * kFinalLook);
    CHECK(std::equal(got.begin() + look, got.end(), want.begin()));
    CHECK(played.limiter().limited() == 0);
    CHECK(played.limiter().gain_q24() == 1 << 24);
    CHECK(kFinalLook * 1000 / kSampleRate == 1); // all the lateness it adds, ms
}

TEST_CASE(
    "The final limiter holds any mix under its ceiling, both sides by one gain, and is out of "
    "the way again soon after") {
    FinalLimiter l;
    std::vector<std::array<std::int32_t, 2>> in;
    const auto frame = [&](std::int32_t left, std::int32_t right) { in.push_back({left, right}); };
    std::uint32_t x = 7;
    const auto random = [&x](int most) {
        x ^= x << 13u;
        x ^= x >> 17u;
        x ^= x << 5u;
        return static_cast<std::int32_t>(x % static_cast<std::uint32_t>(2 * most)) - most;
    };
    for (int i = 0; i < 5000; ++i) {
        frame(random(20'000), random(20'000));
    }
    const std::size_t loud = in.size();
    for (int i = 0; i < 20'000; ++i) { // twelve blasts at once: three times full scale
        frame(random(100'000), random(30'000));
    }
    frame(2'000'000'000, -2'000'000'000); // and one far past anything a mix makes
    const std::size_t quiet = in.size();
    for (int i = 0; i < 48'000; ++i) {
        frame(random(20'000), random(20'000));
    }
    std::vector<std::array<std::int32_t, 2>> out;
    std::int32_t last_gain = l.gain_q24();
    std::int32_t biggest_up = 0;
    for (const auto& f : in) {
        std::int32_t a = f[0];
        std::int32_t b = f[1];
        l.next(a, b);
        out.push_back({a, b});
        biggest_up = std::max(biggest_up, l.gain_q24() - last_gain);
        last_gain = l.gain_q24();
        REQUIRE(std::abs(a) <= kFinalCeiling);
        REQUIRE(std::abs(b) <= kFinalCeiling);
    }
    // Before the loud part, and a second after it: exactly as it went in.
    const auto same = [&](std::size_t from, std::size_t to) {
        for (std::size_t i = from; i < to; ++i) {
            if (out[i + kFinalLook] != in[i]) {
                return false;
            }
        }
        return true;
    };
    CHECK(same(0, loud - kFinalLook));
    CHECK_FALSE(same(loud, loud + 1000));
    CHECK(l.gain_q24() == 1 << 24);
    CHECK(same(quiet + 46'000, in.size() - kFinalLook));
    CHECK(l.limited() > 20'000);
    CHECK(l.lowest_q24() < (1 << 24) / 3);
    // It lets go slowly: no more than a thousandth of its way a frame.
    CHECK(biggest_up < (1 << 24) / 1000);
    // One gain for both sides: nothing moves across.
    for (std::size_t i = loud + 1000; i < loud + 2000; ++i) {
        const auto& f = in[i];
        const auto& g = out[i + kFinalLook];
        if (std::abs(f[0]) > 10'000 && std::abs(f[1]) > 10'000) {
            const double left_gain = static_cast<double>(g[0]) / f[0];
            const double right_gain = static_cast<double>(g[1]) / f[1];
            REQUIRE(left_gain == doctest::Approx(right_gain).epsilon(0.002));
        }
    }
}

TEST_CASE("Its gain doesn't follow a big bomb's 45 Hz: held steady through each cycle") {
    FinalLimiter l;
    // A 45 Hz sine half as loud again as the ceiling, for a second.
    std::int32_t least = 1 << 24;
    std::int32_t most = 0;
    for (int i = 0; i < kSampleRate; ++i) {
        const auto v = static_cast<std::int32_t>(
            std::lround(47'000.0 * std::sin(2.0 * 3.14159265358979 * 45.0 * i / kSampleRate)));
        std::int32_t a = v;
        std::int32_t b = v;
        l.next(a, b);
        if (i > kSampleRate / 2) {
            least = std::min(least, l.gain_q24());
            most = std::max(most, l.gain_q24());
        }
    }
    CHECK(20.0 * std::log10(static_cast<double>(most) / least) < 0.4); // dB
}

TEST_CASE("A one-shot can start part of the way in, held within its samples") {
    std::vector<std::int16_t> steps;
    for (int i = 0; i < 1000; ++i) {
        steps.push_back(static_cast<std::int16_t>(i * 10));
    }
    const auto first = [&](std::int32_t from) {
        Mixer m(4, 1);
        PlayOptions how;
        how.from = from;
        (void)m.play(steps.data(), static_cast<int>(steps.size()), at(1.0f, -1.0f), how);
        return left(mix(m, 1), 0);
    };
    CHECK(first(0) == 0);
    CHECK(first(500) == doctest::Approx(5000).epsilon(0.001));
    CHECK(first(-5) == 0);
    CHECK(first(100'000) == doctest::Approx(9990).epsilon(0.001));
}

// ---- Crashes, and the death screen (#409 step 2, design/sound_blasts.md, Your own crash) ----

namespace {

const CrashTables& crash_bank() {
    static const CrashTables t = build_crash_tables();
    return t;
}
CrashPlan your_crash() {
    CrashKind k;
    k.look = CrashLook::Shallow; // the longest
    k.angle_mdeg = 5'000;
    k.yours = true;
    return crash_plan(k, 0, 1);
}
PlayOptions ringing() {
    PlayOptions how;
    how.kind = SoundKind::Explosions;
    how.keep = true;
    how.rings = true;
    return how;
}
double level(const std::vector<std::int16_t>& s, int from, int to) {
    double sum = 0.0;
    for (int i = 2 * from; i < 2 * to; ++i) {
        const double v = s[static_cast<std::size_t>(i)];
        sum += v * v;
    }
    return std::sqrt(sum / (2.0 * (to - from)));
}

} // namespace

TEST_CASE(
    "Over the death screen the effects fade over a second and hold; your crash plays on, sample "
    "for sample as if nothing were held") {
    const std::vector<std::int16_t> steady = noise(kSampleRate * 8, 8'000, 5);
    Mixer both(8, 2);
    Mixer alone(8, 2);
    const VoiceId other = both.play(steady.data(), static_cast<int>(steady.size()), at(1.0f));
    for (Mixer* m : {&both, &alone}) {
        (void)m->play_crash(&crash_bank(), your_crash(), at(0.5f), ringing());
    }
    (void)mix(both, kSampleRate);
    (void)mix(alone, kSampleRate);
    both.hold_effects(EffectsHold::Ending, kSampleRate);
    CHECK(both.effects_paused());
    const std::vector<std::int16_t> a = mix(both, 2 * kSampleRate);
    const std::vector<std::int16_t> b = mix(alone, 2 * kSampleRate);
    // What's left once the crash is taken out: the other, evenly down to nothing over the second.
    std::vector<std::int16_t> rest(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        rest[i] = static_cast<std::int16_t>(a[i] - b[i]);
    }
    const double start = level(rest, 0, 480);
    CHECK(level(rest, 23'760, 24'240) == doctest::Approx(start / 2).epsilon(0.1));
    CHECK(level(rest, 47'000, 48'000) < 0.03 * start);
    CHECK(level(rest, 48'100, 96'000) == 0.0); // and then only the crash, exactly
    CHECK(level(b, 48'100, 96'000) > 0.0);
    CHECK(both.playing(other)); // held, not gone
    // It ends by itself, and the other goes on from where it was when the hold ends.
    (void)mix(both, 4 * kSampleRate);
    CHECK(both.active() == 1);
    both.hold_effects(EffectsHold::None);
    CHECK(level(mix(both, 4800), 480, 4800) > 0.5 * start);
}

TEST_CASE(
    "A menu's pause holds your crash with everything else, at once, and it goes on from there") {
    Mixer held(8, 2);
    Mixer on(8, 2);
    for (Mixer* m : {&held, &on}) {
        (void)m->play_crash(&crash_bank(), your_crash(), at(0.5f), ringing());
    }
    (void)mix(held, 20'000);
    (void)mix(on, 20'000);
    held.pause_effects(true);
    const std::vector<std::int16_t> out = mix(held, 10'000);
    CHECK(level(out, kMixChunk + kRampFrames, 10'000) == 0.0);
    held.pause_effects(false);
    (void)mix(held, 2 * kMixChunk); // back in
    // It lost no more than the block it faded out in.
    (void)mix(on, 3 * kMixChunk);
    const std::vector<std::int16_t> a = mix(held, 4000);
    bool same = false;
    for (int late = 0; late <= 2 && !same; ++late) {
        Mixer again(8, 2);
        (void)again.play_crash(&crash_bank(), your_crash(), at(0.5f), ringing());
        (void)mix(again, 20'000 + (2 + late) * kMixChunk);
        same = mix(again, 4000) == a;
    }
    CHECK(same);
    // One started under the menu waits for it to close; over the death screen it's heard at once.
    Mixer menu(8, 2);
    menu.pause_effects(true);
    (void)mix(menu, 1000);
    (void)menu.play_crash(&crash_bank(), your_crash(), at(0.5f), ringing());
    CHECK(level(mix(menu, 5000), 0, 5000) == 0.0);
    menu.hold_effects(EffectsHold::Ending, 100);
    CHECK(level(mix(menu, 5000), 1000, 5000) > 0.0);
}

TEST_CASE(
    "Your crash stopped early fades out over a quarter of a second; any other sound at once") {
    const auto after_stop = [](const PlayOptions& how) {
        Mixer m(8, 2);
        const VoiceId id = m.play_crash(&crash_bank(), your_crash(), at(1.0f), how);
        (void)mix(m, 12'000);
        m.stop(id);
        const std::vector<std::int16_t> out = mix(m, 14'000);
        CHECK_FALSE(m.playing(id));
        CHECK(level(out, 13'000, 14'000) == 0.0);
        return level(out, 5'000, 7'000);
    };
    CHECK(after_stop(ringing()) > 50.0);
    PlayOptions plain = ringing();
    plain.rings = false;
    CHECK(after_stop(plain) == 0.0);
    CHECK(kRingStopFrames == kSampleRate / 4);
}

TEST_CASE("Your engine, guns, hits and crash are all kept; a full mixer drops anything but them") {
    Mixer m(6, 2);
    const std::vector<std::int16_t> steady = noise(kSampleRate, 8'000, 5);
    const auto play = [&](float gain, bool keep) {
        PlayOptions how;
        how.keep = keep;
        return m.play(steady.data(), static_cast<int>(steady.size()), at(gain), how);
    };
    std::vector<VoiceId> kept;
    for (int i = 0; i < 3; ++i) {
        kept.push_back(play(0.01f, true));
    }
    kept.push_back(m.play_crash(&crash_bank(), your_crash(), at(0.01f), ringing()));
    CHECK(m.kept(kept.back()));
    for (int i = 0; i < 20; ++i) {
        (void)play(1.0f, false);
    }
    for (const VoiceId id : kept) {
        CHECK(m.playing(id));
    }
    CHECK(kMaxKept == 4);
}

TEST_CASE(
    "Crash voices: from a pool given back, holding their bank, and none without tables or a plan") {
    Mixer m(48, 2);
    const int bank = 0;
    PlayOptions how;
    how.owner = &bank;
    CHECK_FALSE(m.play_crash(nullptr, your_crash(), at(1.0f), how).valid());
    CHECK_FALSE(m.play_crash(&crash_bank(), CrashPlan{}, at(1.0f), how).valid());
    std::vector<VoiceId> all;
    for (int i = 0; i < kCrashVoices; ++i) {
        all.push_back(m.play_crash(&crash_bank(), your_crash(), at(0.1f), how));
        REQUIRE(all.back().valid());
    }
    CHECK_FALSE(m.play_crash(&crash_bank(), your_crash(), at(1.0f), how).valid());
    CHECK(m.uses(&bank));
    m.stop_all();
    (void)mix(m, 1000);
    CHECK_FALSE(m.uses(&bank));
    CHECK(m.active() == 0);
    CHECK(m.play_crash(&crash_bank(), your_crash(), at(1.0f), how).valid());
}

TEST_CASE("A crash through the mixer is its voice's own samples, from nothing") {
    Mixer m(8, 2);
    (void)mix(m, 777); // (a mixer that has been running)
    (void)m.play_crash(&crash_bank(), your_crash(), at(1.0f, -1.0f), ringing());
    CrashVoice v;
    v.start(&crash_bank(), your_crash());
    constexpr int kFrames = 60'000;
    std::vector<std::int32_t> own(kFrames);
    v.render(own.data(), kFrames);
    const std::vector<std::int16_t> out = mix(m, kFrames);
    CHECK(left(out, 0) == 0);
    int most = 0;
    for (int i = 0; i < kFrames; ++i) {
        most = std::max(most, std::abs(left(out, i) - std::clamp(own[static_cast<std::size_t>(i)],
                                                                 -32768, 32767)));
    }
    CHECK(most <= 2); // (its gain's last bit)
}

TEST_CASE("A second crash of yours is kept while the first fades out under it, your engine, guns "
          "and hits "
          "kept too") {
    Mixer m(5, 2);
    const std::vector<std::int16_t> steady = noise(kSampleRate, 8'000, 5);
    PlayOptions keep;
    keep.keep = true;
    std::vector<VoiceId> kept;
    for (int i = 0; i < 3; ++i) {
        kept.push_back(m.play(steady.data(), static_cast<int>(steady.size()), at(0.01f), keep));
    }
    const VoiceId first = m.play_crash(&crash_bank(), your_crash(), at(0.5f), ringing());
    (void)mix(m, 12'000);
    m.stop(first); // as the front end does: the first let go, then the second
    const VoiceId second = m.play_crash(&crash_bank(), your_crash(), at(0.5f), ringing());
    kept.push_back(second);
    CHECK(m.playing(first));
    CHECK(m.kept(second));
    // Every other voice comes and goes: the first, let go, may be taken; those kept never are.
    for (int i = 0; i < 10; ++i) {
        (void)m.play(steady.data(), static_cast<int>(steady.size()), at(1.0f));
        (void)mix(m, 100);
    }
    for (const VoiceId id : kept) {
        CHECK(m.playing(id));
    }
    (void)mix(m, kRingStopFrames);
    CHECK_FALSE(m.playing(first));
    CHECK(m.playing(second));
}

TEST_CASE("With every voice busy a blast that has all but died away gives way before a quieter-set "
          "engine, "
          "and everything else is ranked as it was") {
    const std::vector<std::int16_t> steady = noise(4 * kSampleRate, 8'000, 7);
    const auto n = static_cast<int>(steady.size());
    PlayOptions blast;
    blast.kind = SoundKind::Explosions;
    blast.length = 2 * kSampleRate;
    PlayOptions engine;
    engine.kind = SoundKind::Engines;
    // A blast near you (gain 0.8) and 47 engines from 0.2 up: as it starts, the quietest engine
    // goes for a newcomer; 1.6 s on, it's 32 dB down (0.02), and it goes, and no engine.
    const auto dropped_after = [&](int frames, const PlayOptions& how) {
        Mixer m(48, 2);
        const VoiceId b = m.play(steady.data(), n, at(0.8f), how);
        std::vector<VoiceId> engines;
        for (int i = 0; i < 47; ++i) {
            engines.push_back(
                m.play(steady.data(), n, at(0.2f + 0.01f * static_cast<float>(i)), engine));
        }
        (void)mix(m, frames);
        CHECK(m.play(steady.data(), n, at(0.3f), engine).valid());
        if (!m.playing(b)) {
            return -1; // the blast
        }
        for (int i = 0; i < 47; ++i) {
            if (!m.playing(engines[static_cast<std::size_t>(i)])) {
                return i;
            }
        }
        return 99;
    };
    CHECK(dropped_after(0, blast) == 0);
    CHECK(dropped_after(kSampleRate / 4, blast) == 0); // 5 dB down: still louder than any
    CHECK(dropped_after(kSampleRate * 8 / 5, blast) == -1);
    // One that doesn't say, as every other sound, is ranked by its gain to its end, as before.
    PlayOptions plain;
    plain.kind = SoundKind::Explosions;
    CHECK(dropped_after(kSampleRate * 8 / 5, plain) == 0);
    // A crash's slide counts as at its loudest until it's done (its `full`).
    PlayOptions slide = blast;
    slide.full = kSampleRate * 19 / 10;
    CHECK(dropped_after(kSampleRate * 8 / 5, slide) == 0);
    // And by its own loudness: a small bomb's far under a big one's at the same distance.
    PlayOptions small = blast;
    small.level = 0.2f;
    CHECK(dropped_after(0, small) == -1);
}

TEST_CASE("A newcomer is ranked by its own loudness too, and a battle held holds what's left of a "
          "blast") {
    const std::vector<std::int16_t> steady = noise(4 * kSampleRate, 8'000, 7);
    const auto n = static_cast<int>(steady.size());
    Mixer m(4, 2);
    for (int i = 0; i < 4; ++i) {
        (void)m.play(steady.data(), n, at(0.5f));
    }
    PlayOptions quiet;
    quiet.level = 0.5f; // 0.8 x 0.5: under every voice
    quiet.length = kSampleRate;
    CHECK_FALSE(m.play(steady.data(), n, at(0.8f), quiet).valid());
    PlayOptions loud = quiet;
    loud.level = 1.5f;
    CHECK(m.play(steady.data(), n, at(0.4f), loud).valid());
    // Paused half a second in, it has half its time left however long the menu's open.
    Mixer held(2, 2);
    PlayOptions how;
    how.length = kSampleRate;
    const VoiceId b = held.play(steady.data(), n, at(1.0f), how);
    PlayOptions board;
    board.pauses = false;
    const VoiceId other = held.play(steady.data(), n, at(0.05f), board);
    (void)mix(held, kSampleRate / 2); // 20 dB down: 0.1
    held.pause_effects(true);
    (void)mix(held, 3 * kSampleRate);
    held.pause_effects(false);
    CHECK(held.play(steady.data(), n, at(0.5f)).valid());
    CHECK(held.playing(b));
    CHECK_FALSE(held.playing(other));
}

// ---- Your hearing (#410 step 5) ----

namespace {

// A busy little mix of the world's: a noise loop, and one-shots starting every 100 ms.
struct Worldly {
    Mixer m{8, 1};
    std::vector<std::int16_t> click;
    std::vector<std::int16_t> out;
    int at = 0;

    explicit Worldly(bool pauses = true) : click(4'800) {
        Recipe r;
        r.loop = true;
        r.length = 48'000;
        RecipeVoice v;
        v.wave = Wave::Noise;
        v.gain = kUnity / 8;
        r.voices.push_back(v);
        PlayOptions how;
        how.pauses = pauses;
        (void)m.play_continuous(r, {}, how);
        std::uint32_t x = 7;
        for (std::size_t i = 0; i < click.size(); ++i) {
            x = x * 1'664'525u + 1'013'904'223u;
            click[i] = static_cast<std::int16_t>(static_cast<int>(x >> 17u) - 16'384);
            click[i] = static_cast<std::int16_t>(click[i] * static_cast<int>(click.size() - i) /
                                                 static_cast<int>(click.size()));
        }
        pauses_ = pauses;
    }
    void run(int frames) {
        for (int done = 0; done < frames; done += 480) {
            if (at % 4'800 == 0) {
                PlayOptions how;
                how.pauses = pauses_;
                VoiceParams p;
                p.gain = 0.5f;
                (void)m.play(click.data(), static_cast<int>(click.size()), p, how);
            }
            std::vector<std::int16_t> block(960);
            m.mix(block.data(), 480);
            for (std::size_t i = 0; i < block.size(); i += 2) {
                out.push_back(block[i]);
            }
            at += 480;
        }
    }

  private:
    bool pauses_ = true;
};

Recipe tone(std::int32_t mhz, std::int32_t gain) {
    Recipe r;
    r.loop = true;
    r.length = 48'000;
    RecipeVoice v;
    v.wave = Wave::Sine;
    v.pitch = {mhz, mhz, 0};
    v.gain = gain;
    r.voices.push_back(v);
    return r;
}

double loud_db(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to) {
    double sum = 1e-9;
    for (std::size_t i = from; i < to; ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    return 10.0 * std::log10(sum / static_cast<double>(to - from) / (32768.0 * 32768.0));
}

} // namespace

TEST_CASE("Your hearing, open, isn't there: the mix is sample for sample as without it, and again "
          "once it has cleared") {
    Worldly plain;
    Worldly hurt;
    plain.run(48'000);
    hurt.m.set_hearing({});
    CHECK_FALSE(hurt.m.hearing());
    hurt.run(48'000);
    CHECK(plain.out == hurt.out);
    hurt.m.set_hearing({500.0f, 0.4f});
    CHECK(hurt.m.hearing());
    hurt.run(48'000);
    plain.run(48'000);
    CHECK(loud_db(hurt.out, 50'000, 96'000) < loud_db(plain.out, 50'000, 96'000) - 14.0);
    hurt.m.set_hearing({});
    hurt.run(48'000);
    plain.run(48'000);
    CHECK_FALSE(hurt.m.hearing());
    CHECK(std::equal(plain.out.end() - 47'000, plain.out.end(), hurt.out.end() - 47'000));
}

TEST_CASE("The shock is on every sound of the world from its first sample, and nothing clicks as "
          "it lands or clears") {
    Worldly a;
    a.run(9'600);
    a.m.set_hearing({500.0f, 0.4f});
    a.run(24'000); // (five of the one-shots start under it)
    const std::vector<std::int16_t> under(a.out.begin() + 9'600 + 480, a.out.end());
    CHECK(band_share_db(under, 2'000.0, 24'001.0) < -18.0);
    // A steady tone, so a click would stand out: no step bigger than its own.
    Mixer m(4, 1);
    (void)m.play_continuous(tone(200'000, kUnity / 2), {});
    std::vector<std::int16_t> out;
    const auto run = [&](int frames) {
        std::vector<std::int16_t> block(static_cast<std::size_t>(2 * frames));
        m.mix(block.data(), frames);
        for (std::size_t i = 0; i < block.size(); i += 2) {
            out.push_back(block[i]);
        }
    };
    run(12'060); // (the tone at its peak as the shock lands)
    const double own = biggest_step(out, 4'000);
    m.set_hearing({500.0f, 0.4f});
    run(12'000);
    for (int t = 0; t < 60; ++t) { // clearing, a step a tick
        m.set_hearing({500.0f * std::exp2(static_cast<float>(t) / 12.0f),
                       0.4f + 0.01f * static_cast<float>(t)});
        run(800);
    }
    m.set_hearing({});
    run(12'000);
    CHECK_FALSE(m.hearing());
    CHECK(biggest_step(out) < 1.3 * own);
}

TEST_CASE("Your hearing is the world's alone: not the music's, nor the sound board's, which has "
          "its own") {
    for (const bool board : {false, true}) {
        CAPTURE(board);
        Worldly world(true);
        Worldly shown(false); // the board's, which doesn't pause
        world.m.set_hearing({500.0f, 0.4f}, board);
        shown.m.set_hearing({500.0f, 0.4f}, board);
        Worldly plain;
        world.run(48'000);
        shown.run(48'000);
        plain.run(48'000);
        CHECK((world.out == plain.out) == board);
        CHECK((shown.out == plain.out) == !board);
    }
    Mixer m(4, 2);
    PlayOptions music;
    music.bus = Bus::Music;
    (void)m.play_continuous(tone(3'000'000, kUnity / 4), {}, music);
    std::vector<std::int16_t> a(2 * 9'600);
    std::vector<std::int16_t> b(2 * 9'600);
    m.mix(a.data(), 9'600);
    m.set_hearing({500.0f, 0.4f});
    m.mix(b.data(), 9'600);
    CHECK(biggest_step(a) == doctest::Approx(biggest_step(b)).epsilon(0.05));
}

TEST_CASE(
    "The ears' own voice: past the hearing, in a place of its own that takes no other's, one at a "
    "time, at its type's volume, and held with the game") {
    Mixer m(2, 1);
    PlayOptions kept;
    kept.keep = true;
    const VoiceId engine = m.play_continuous(tone(100'000, kUnity / 4), {}, {});
    const VoiceId guns = m.play_continuous(tone(120'000, kUnity / 4), {}, {});
    CHECK(m.free_voices(Bus::Effects) == 0);
    CHECK(m.capacity(Bus::Effects) == 2);
    CHECK(m.capacity(Bus::Music) == 1);
    PlayOptions ears;
    ears.ears = true;
    ears.kind = SoundKind::WindCues;
    VoiceParams faint;
    faint.gain = 0.01f; // the quietest of all
    const VoiceId ring = m.play_continuous(tone(5'000'000, kUnity / 2), faint, ears);
    REQUIRE(ring.valid());
    CHECK(m.playing(engine));
    CHECK(m.playing(guns));
    CHECK_FALSE(m.take_dropped().valid());
    CHECK(m.active() == 3);
    // A flood of others never takes it.
    for (int k = 0; k < 20; ++k) {
        (void)m.play_continuous(tone(300'000, kUnity / 4), {}, {});
    }
    CHECK(m.playing(ring));
    // Another in the ears takes its place, and says so.
    const VoiceId again = m.play_continuous(tone(5'000'000, kUnity / 2), faint, ears);
    CHECK_FALSE(m.playing(ring));
    CHECK(m.playing(again));
    CHECK(m.take_dropped() == ring);

    // Alone: as loud through a shock as without, silent at its volume 0, and held under a menu.
    const auto level = [&](bool shocked, int volume, bool held) {
        Mixer a(2, 1);
        VoiceParams p;
        p.gain = 0.5f;
        (void)a.play_continuous(tone(5'000'000, kUnity / 2), p, ears);
        if (shocked) {
            a.set_hearing({500.0f, 0.4f});
        }
        a.set_volume(Volume::WindCues, volume);
        a.pause_effects(held);
        std::vector<std::int16_t> out(2 * 9'600);
        a.mix(out.data(), 9'600);
        return loud_db(out, 9'600, 19'200);
    };
    CHECK(level(true, 100, false) == doctest::Approx(level(false, 100, false)).epsilon(0.001));
    CHECK(level(true, 0, false) < -80.0);
    CHECK(level(true, 100, true) < -80.0);
}

TEST_CASE("The sound board's ringing and the game's have a place each: neither takes the other's, "
          "and the game's is still there after") {
    Mixer m(2, 1);
    PlayOptions game;
    game.ears = true;
    game.kind = SoundKind::WindCues;
    PlayOptions board = game;
    board.pauses = false;
    VoiceParams v;
    v.gain = 0.5f;
    const auto level = [&] {
        std::vector<std::int16_t> out(2 * 9'600);
        m.mix(out.data(), 9'600);
        return loud_db(out, 9'600, 19'200);
    };
    const VoiceId mine = m.play_continuous(tone(5'000'000, kUnity / 4), v, game);
    const double alone = level();
    m.pause_effects(true); // a menu, in the middle of a shock
    CHECK(level() < -80.0);
    const VoiceId theirs = m.play_continuous(tone(5'000'000, kUnity / 4), v, board);
    CHECK(m.playing(mine));
    CHECK(m.playing(theirs));
    CHECK_FALSE(m.take_dropped().valid());
    CHECK(level() == doctest::Approx(alone).epsilon(0.01));
    CHECK(m.free_voices(Bus::Effects) == 2);
    CHECK(m.free_voices(Bus::Music) == 1);
    m.stop(theirs);
    CHECK(m.playing(mine));
    m.pause_effects(false);
    (void)level();
    CHECK(level() == doctest::Approx(alone).epsilon(0.01));
}

TEST_CASE("Under a menu the shock holds with the game's sounds, and they come back under it") {
    Worldly a;
    a.run(9'600);
    a.m.set_hearing({500.0f, 0.4f});
    a.run(9'600);
    a.m.pause_effects(true);
    a.run(24'000);
    CHECK(loud_db(a.out, 30'000, 43'000) < -80.0);
    a.m.pause_effects(false);
    a.run(24'000);
    const std::vector<std::int16_t> after(a.out.begin() + 45'000, a.out.end());
    CHECK(loud_db(after, 0, after.size()) > -60.0);
    CHECK(band_share_db(after, 2'000.0, 24'001.0) < -18.0);
}

TEST_CASE("Stale hearings waiting are thinned to the latest of each kind") {
    std::vector<MixerCommand> waiting;
    for (int k = 0; k < 5; ++k) {
        MixerCommand c;
        c.kind = k == 1 ? MixerCommand::Kind::BoardHearing : MixerCommand::Kind::Hearing;
        c.params.muffle_hz = 500.0f + static_cast<float>(k);
        waiting.push_back(c);
    }
    thin_commands(waiting);
    REQUIRE(waiting.size() == 2);
    CHECK(waiting[0].params.muffle_hz == 501.0f);
    CHECK(waiting[1].params.muffle_hz == 504.0f);
}

TEST_CASE("The shock's mix is the same samples on every compiler (golden hash)") {
    Worldly a;
    a.run(9'600);
    a.m.set_hearing({500.0f, 0.398107f});
    PlayOptions ears;
    ears.ears = true;
    ears.seed = 3;
    (void)a.m.play_continuous(tone(5'180'000, kUnity / 64), {}, ears);
    a.run(9'600);
    a.m.set_hearing({7'000.0f, 1.0f});
    a.run(9'600);
    Fnv1a h;
    for (const std::int16_t s : a.out) {
        const auto u = static_cast<std::uint16_t>(s);
        h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
        h.add_byte(static_cast<std::uint8_t>(u >> 8u));
    }
    CHECK(h.value() == 0xdd12050b1e2cfbafull);
}
