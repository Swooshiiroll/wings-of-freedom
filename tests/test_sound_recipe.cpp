#include "core/sound_recipe.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

#include "core/engine_sound.hpp"
#include "core/synth.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// Whether any error is on `line` and mentions `words`.
bool has_error(const RecipeParse& p, int line, const std::string& words) {
    return std::any_of(p.errors.begin(), p.errors.end(), [&](const RecipeError& e) {
        return e.line == line && e.message.find(words) != std::string::npos;
    });
}

constexpr const char* kSketch = R"(sound 1
length 0.40
voice square
  pitch 440 -> 220 over 0.30
  duty 0.25
  envelope attack 0.005 decay 0.10 sustain 0.6 release 0.20
  gain 0.8
voice noise
  envelope attack 0 decay 0.15 sustain 0 release 0
  filter lowpass 2000 -> 400
  gain 0.5
)";

} // namespace

TEST_CASE("A recipe reads its voices, slides, envelopes and filters into the synth's units") {
    const RecipeParse p = parse_recipe(kSketch);
    REQUIRE(p.ok());
    const Recipe& r = p.recipe;
    CHECK(r.length == 19200); // 0.4 s at 48 kHz
    CHECK_FALSE(r.loop);
    REQUIRE(r.voices.size() == 2);

    const RecipeVoice& sq = r.voices[0];
    CHECK(sq.wave == Wave::Square);
    CHECK(sq.pitch == Slide{440'000, 220'000, 14400}); // milli-Hz, over 0.3 s
    CHECK(sq.duty == 16384);                           // 0.25 in Q16
    CHECK(sq.envelope == Envelope{240, 4800, 39322, 9600});
    CHECK(sq.gain == 52429); // 0.8, rounded
    CHECK(sq.start == 0);
    CHECK_FALSE(sq.lowpass.on);
    CHECK_FALSE(sq.highpass.on);

    const RecipeVoice& n = r.voices[1];
    CHECK(n.wave == Wave::Noise);
    CHECK(n.pitch == Slide{}); // no pitch: a new value every sample
    CHECK(n.envelope == Envelope{0, 7200, 0, 0});
    CHECK(n.lowpass.on);
    CHECK(n.lowpass.cutoff == Slide{2'000'000, 400'000, 19200}); // no "over": to the end
    CHECK_FALSE(n.highpass.on);
    CHECK(n.gain == kUnity / 2);
}

TEST_CASE("A recipe reads a loop, every wave, high-passes, starts and the defaults") {
    const RecipeParse p = parse_recipe("sound 1\n"
                                       "loop # a continuous sound\n"
                                       "length 2\n"
                                       "\n"
                                       "voice triangle\n"
                                       "pitch 110\n"
                                       "voice saw\n"
                                       "  pitch 55->82.5 over 1   # an arrow needs no spaces\n"
                                       "  start 0.5\n"
                                       "  filter highpass 200\n"
                                       "voice sine\n"
                                       "  pitch 1.5\n"
                                       "  filter lowpass 800 -> 3000 over 0.25\n"
                                       "  filter highpass 100\n"
                                       "voice noise\n"
                                       "  pitch 8000\n");
    REQUIRE(p.ok());
    const Recipe& r = p.recipe;
    CHECK(r.loop);
    CHECK(r.length == 96000);
    REQUIRE(r.voices.size() == 4);
    CHECK(r.voices[0].wave == Wave::Triangle);
    CHECK(r.voices[0].pitch == Slide{110'000, 110'000, 0});
    CHECK(r.voices[0].duty == kUnity / 2);
    CHECK(r.voices[0].envelope == Envelope{}); // full, all the while
    CHECK(r.voices[0].gain == kUnity);
    CHECK(r.voices[1].wave == Wave::Saw);
    CHECK(r.voices[1].pitch == Slide{55'000, 82'500, 48000});
    CHECK(r.voices[1].start == 24000);
    CHECK(r.voices[1].highpass.on);
    CHECK(r.voices[1].highpass.cutoff == Slide{200'000, 200'000, 0});
    CHECK(r.voices[2].wave == Wave::Sine);
    CHECK(r.voices[2].pitch.from == 1500); // milli-Hz
    CHECK(r.voices[2].lowpass.cutoff == Slide{800'000, 3'000'000, 12000});
    CHECK(r.voices[2].highpass.cutoff.from == 100'000);
    CHECK(r.voices[3].wave == Wave::Noise);
    CHECK(r.voices[3].pitch.from == 8'000'000);
}

TEST_CASE("A slide with no \"over\" takes from its voice's start to the sound's end") {
    const RecipeParse p = parse_recipe("sound 1\nlength 0.5\nvoice square\nstart 0.1\n"
                                       "pitch 100 -> 200\nfilter lowpass 400 -> 4000\n");
    REQUIRE(p.ok());
    CHECK(p.recipe.voices[0].pitch.over == 19200); // 0.4 s
    CHECK(p.recipe.voices[0].lowpass.cutoff.over == 19200);
}

TEST_CASE("Recipe numbers are plain decimals, read in millionths and rounded half up") {
    const RecipeParse p = parse_recipe("sound 1\nlength 1.\n"
                                       "voice square\npitch 440.0004\nduty 0.333\n"
                                       "gain 0.0000005\nstart 0.0000105\n"
                                       "voice square\npitch 440\nstart 0.0000104\n");
    REQUIRE(p.ok());
    const RecipeVoice& v = p.recipe.voices[0];
    CHECK(p.recipe.length == 48000);
    CHECK(v.pitch.from == 440'000); // 440,000.4 milli-Hz
    CHECK(v.duty == 21823);
    CHECK(v.gain == 0); // a millionth is nothing in Q16
    CHECK(v.start ==
          1); // 11 microseconds (the seventh decimal rounds up) is half a sample and more
    CHECK(p.recipe.voices[1].start == 0); // 10 is under half
}

TEST_CASE("Recipe mistakes are all reported, each with its line") {
    const RecipeParse p = parse_recipe("sound 1\n"                      // 1
                                       "length 0.5\n"                   // 2
                                       "pitch 440\n"                    // 3: before a voice
                                       "voice organ\n"                  // 4: unknown wave
                                       "voice square\n"                 // 5: (no pitch, below)
                                       "  pitch 30000\n"                // 6: too high
                                       "  duty 1.5\n"                   // 7: out of range
                                       "  envelope attack 0.1 boom 2\n" // 8: unknown stage
                                       "  filter bandpass 300\n"        // 9: unknown filter
                                       "  gain -1\n"                    // 10: no signs
                                       "  wobble 3\n"                   // 11: unknown word
                                       "  pitch 440 -> 220 under 0.2\n" // 12: bad slide
                                       "voice triangle\n"               // 13: needs its pitch
                                       "  duty 0.5\n"                   // 14: square only
                                       "voice sine\n"                   // 15: starts at the end
                                       "  pitch 220\n"                  // 16
                                       "  start 0.5\n"                  // 17
                                       "length 1\n"                     // 18: twice
                                       "loop forever\n"                 // 19: takes nothing
                                       "sound 1\n");                    // 20: twice
    CHECK_FALSE(p.ok());
    CHECK(has_error(p, 3, "belongs to a voice"));
    CHECK(has_error(p, 4, "square, triangle, saw, sine or noise"));
    CHECK(has_error(p, 5, "needs its pitch"));
    CHECK(has_error(p, 6, "1 to 20000"));
    CHECK(has_error(p, 7, "0.01 to 0.99"));
    CHECK(has_error(p, 8, "boom"));
    CHECK(has_error(p, 9, "lowpass or highpass"));
    CHECK(has_error(p, 10, "gain"));
    CHECK(has_error(p, 11, "wobble"));
    CHECK(has_error(p, 12, "440 -> 220 over"));
    CHECK(has_error(p, 13, "needs its pitch"));
    CHECK(has_error(p, 14, "square voices"));
    CHECK(has_error(p, 15, "starts at or after the sound's end"));
    CHECK(has_error(p, 18, "one length"));
    CHECK(has_error(p, 19, "loop takes nothing"));
    CHECK(has_error(p, 20, "once"));
    CHECK(p.errors.size() == 16);
    // In line order, and the good lines around them are still read.
    CHECK(
        std::is_sorted(p.errors.begin(), p.errors.end(),
                       [](const RecipeError& a, const RecipeError& b) { return a.line < b.line; }));
    CHECK(p.recipe.length == 24000);
    REQUIRE(p.recipe.voices.size() == 4);
    CHECK(p.recipe.voices[3].pitch.from == 220'000);
}

TEST_CASE("Each setting comes once, and a voice line's mistakes don't hide its settings' own") {
    const RecipeParse p = parse_recipe("sound 1\n"                          // 1
                                       "length 1\n"                         // 2
                                       "voice noise\n"                      // 3
                                       "pitch 100\n"                        // 4
                                       "pitch 200\n"                        // 5: twice
                                       "filter lowpass 300\n"               // 6
                                       "filter lowpass 400\n"               // 7: twice
                                       "filter highpass 5\n"                // 8: below 10 Hz
                                       "envelope release 0.1 release 0.2\n" // 9: stage twice
                                       "envelope attack\n"                  // 10: no number
                                       "gain 0.5\n"                         // 11
                                       "gain 0.6\n"                         // 12: twice
                                       "start 99\n"                         // 13: past 60 s
                                       "duty 0.5\n");                       // 14: square only
    CHECK(has_error(p, 5, "one pitch"));
    CHECK(has_error(p, 7, "one lowpass"));
    CHECK(has_error(p, 8, "10 to 20000"));
    CHECK(has_error(p, 9, "twice"));
    CHECK(has_error(p, 10, "envelope is written like"));
    CHECK(has_error(p, 12, "one gain"));
    CHECK(has_error(p, 13, "start"));
    CHECK(has_error(p, 14, "square voices"));
    CHECK(p.errors.size() == 8);
    CHECK(p.recipe.voices[0].gain == kUnity / 2);
}

TEST_CASE("An engine recipe reads its rpm, idle, bark, roughness, whine curve, swell and prop") {
    const RecipeParse p = parse_recipe("sound 1\n"
                                       "loop\n"
                                       "length 1\n"
                                       "rpm 2700\n"
                                       "idle 0.3\n"
                                       "voice noise\n"
                                       "  bark 135 width 0.4 depth 0.8\n"
                                       "  rough 0.25\n"
                                       "voice sine\n"
                                       "  pitch 900\n"
                                       "  follow 1.5\n"
                                       "  swell 2\n"
                                       "voice triangle\n"
                                       "  pitch 70\n"
                                       "  prop 2\n"
                                       "voice square\n"
                                       "  pitch 135\n"
                                       "  bark 67.5 depth 0.5\n");
    REQUIRE(p.ok());
    const Recipe& r = p.recipe;
    CHECK(r.rpm == 2700);
    CHECK(recipe_rpm(r) == 2700);
    CHECK(r.idle == 19661); // 0.3 in Q16
    REQUIRE(r.voices.size() == 4);
    CHECK(r.voices[0].bark == 135'000); // milli-Hz
    CHECK(r.voices[0].bark_width == 26214);
    CHECK(r.voices[0].bark_depth == 52429);
    CHECK(r.voices[0].rough == kUnity / 4);
    CHECK(r.voices[1].follow == kUnity * 3 / 2);
    CHECK(r.voices[1].swell == kUnity * 2);
    CHECK(r.voices[2].prop == kUnity * 2);
    CHECK(r.voices[3].bark == 67'500);
    CHECK(r.voices[3].bark_width == kUnity / 2); // the default
    CHECK(r.voices[3].bark_depth == kUnity / 2);

    // None of them: a recipe plays as written, at 3,000 rpm, the throttle's idle.
    const RecipeParse plain = parse_recipe("sound 1\nloop\nlength 1\nvoice sine\npitch 100\n");
    REQUIRE(plain.ok());
    CHECK(plain.recipe.rpm == 0);
    CHECK(recipe_rpm(plain.recipe) == kDefaultRecipeRpm);
    CHECK(plain.recipe.idle == 0);
    const RecipeVoice& v = plain.recipe.voices[0];
    CHECK(v.bark == 0);
    CHECK(v.rough == 0);
    CHECK(v.follow == kUnity);
    CHECK(v.swell == 0);
    CHECK(v.prop == 0);
}

TEST_CASE("An engine line's mistakes are reported by line") {
    const RecipeParse p = parse_recipe("sound 1\n"                      // 1
                                       "loop\n"                         // 2
                                       "length 1\n"                     // 3
                                       "rpm 50\n"                       // 4: too slow
                                       "rpm 3000\n"                     // 5
                                       "rpm 2700\n"                     // 6: twice
                                       "idle 0\n"                       // 7: above 0
                                       "voice noise\n"                  // 8
                                       "  rough 0.5\n"                  // 9: noise needs a bark
                                       "  prop 1\n"                     // 10: not on noise
                                       "voice square\n"                 // 11
                                       "  pitch 100\n"                  // 12
                                       "  bark 100 width 0.01\n"        // 13: too narrow
                                       "  bark 100 wide 0.5\n"          // 14: unknown word
                                       "  bark 100 depth 0.5 depth 1\n" // 15: depth twice
                                       "  bark 0\n"                     // 16: 1 to 20000 Hz
                                       "  follow 5\n"                   // 17: past 4
                                       "  swell 4.5\n"                  // 18: past 4
                                       "  prop 0.1\n"                   // 19: 0.25 to 8
                                       "  rough 1.5\n"                  // 20: a share
                                       "  bark 100\n"                   // 21
                                       "  bark 200\n"                   // 22: twice
                                       "  follow 1\n"                   // 23
                                       "  follow 2\n"                   // 24: twice
                                       "  rough 0.2\n"                  // 25
                                       "  rough 0.3\n");                // 26: twice
    CHECK(has_error(p, 4, "100 to 10000"));
    CHECK(has_error(p, 6, "one rpm"));
    CHECK(has_error(p, 7, "0.01 to 1"));
    CHECK(has_error(p, 9, "needs a bark"));
    CHECK(has_error(p, 10, "prop is for"));
    CHECK(has_error(p, 13, "0.05 to 1"));
    CHECK(has_error(p, 14, "bark 300 width"));
    CHECK(has_error(p, 15, "twice"));
    CHECK(has_error(p, 16, "1 to 20000"));
    CHECK(has_error(p, 17, "0 to 4"));
    CHECK(has_error(p, 18, "0 to 4"));
    CHECK(has_error(p, 19, "0.25 to 8"));
    CHECK(has_error(p, 20, "0 to 1"));
    CHECK(has_error(p, 22, "one bark"));
    CHECK(has_error(p, 24, "one follow"));
    CHECK(has_error(p, 26, "one rough"));
    CHECK(p.errors.size() == 16);
    // The good lines are read: the first rpm, and each voice's first good line.
    CHECK(p.recipe.rpm == 3000);
    REQUIRE(p.recipe.voices.size() == 2);
    CHECK(p.recipe.voices[1].bark == 100'000);
    CHECK(p.recipe.voices[1].follow == kUnity);
    CHECK(p.recipe.voices[1].rough == kUnity / 5);
}

TEST_CASE("A soft bark's rise and a tracked filter are read; without them a voice is as before") {
    // The warm engines (owner, 2026-12-20): `rise` on a bark, `track [POWER]` last on a filter.
    const RecipeParse p = parse_recipe("sound 1\n"
                                       "loop\n"
                                       "length 1\n"
                                       "voice noise\n"
                                       "  bark 300 width 0.45 depth 0.85 rise 0.1\n"
                                       "  filter lowpass 1200 track 0.35\n"
                                       "  filter highpass 180 track\n"
                                       "voice square\n"
                                       "  pitch 300\n"
                                       "  bark 150 rise 0.5 width 0.5\n"
                                       "  filter lowpass 800 -> 400 over 0.5 track 2\n"
                                       "  filter highpass 50 track 0.01\n");
    REQUIRE(p.ok());
    const RecipeVoice& a = p.recipe.voices[0];
    CHECK(a.bark_rise == 6554); // 0.1 in Q16
    CHECK(a.bark_width == 29491);
    CHECK(a.lowpass.cutoff.from == 1'200'000);
    CHECK(a.lowpass.track == 22938); // 0.35
    CHECK(a.highpass.cutoff.from == 180'000);
    CHECK(a.highpass.track == kUnity); // "track" alone: the pitch itself
    const RecipeVoice& b = p.recipe.voices[1];
    CHECK(b.bark_rise == kUnity / 2); // rise and width a whole cycle together: allowed
    CHECK(b.lowpass.cutoff.from == 800'000);
    CHECK(b.lowpass.cutoff.to == 400'000);
    CHECK(b.lowpass.track == kMaxTrackPower);  // 2, the most
    CHECK(b.highpass.track == kMinTrackPower); // 0.01, the least

    const RecipeParse plain = parse_recipe("sound 1\nloop\nlength 1\nvoice noise\n"
                                           "bark 300 width 0.4\nfilter lowpass 900\n");
    REQUIRE(plain.ok());
    CHECK(plain.recipe.voices[0].bark_rise == 0); // a sharp bark, as before
    CHECK(plain.recipe.voices[0].lowpass.track == 0);
}

TEST_CASE("A soft bark's and a tracked filter's mistakes are reported by line") {
    const RecipeParse p = parse_recipe("sound 1\n"                        // 1
                                       "loop\n"                           // 2
                                       "length 1\n"                       // 3
                                       "voice noise\n"                    // 4
                                       "  bark 300 rise 0\n"              // 5: from 0.01
                                       "  bark 300 rise 1.5\n"            // 6: to 1
                                       "  bark 300 width 0.8 rise 0.3\n"  // 7: past a cycle
                                       "  bark 300 rise 0.1 rise 0.2\n"   // 8: twice
                                       "  filter lowpass 600 track 0\n"   // 9: from 0.01
                                       "  filter lowpass 600 track 2.5\n" // 10: to 2
                                       "  filter lowpass track\n"         // 11: no cutoff
                                       "  filter highpass 600 track 0.5 track\n"); // 12: twice
    CHECK(has_error(p, 5, "rise is a share of its cycle, 0.01 to 1"));
    CHECK(has_error(p, 6, "rise is a share of its cycle, 0.01 to 1"));
    CHECK(has_error(p, 7, "a whole cycle at most"));
    CHECK(has_error(p, 8, "twice"));
    CHECK(has_error(p, 9, "track is a power of the voice's pitch, 0.01 to 2"));
    CHECK(has_error(p, 10, "track is a power of the voice's pitch, 0.01 to 2"));
    CHECK(has_error(p, 11, "cutoff"));
    CHECK(has_error(p, 12, "slide is written")); // the first "track" is read as the cutoff's
    CHECK(p.errors.size() == 8);
    CHECK(p.recipe.voices[0].bark == 0);
    CHECK_FALSE(p.recipe.voices[0].lowpass.on);
    CHECK_FALSE(p.recipe.voices[0].highpass.on);
}

TEST_CASE("A recipe's kind line gives its type; without one it has none, and no sample changes") {
    // Each of the four, anywhere at the top level (#407, Type volumes); still sound format 1.
    const struct {
        const char* word;
        SoundKind kind;
    } kinds[] = {{"engines", SoundKind::Engines},
                 {"guns", SoundKind::Guns},
                 {"explosions", SoundKind::Explosions},
                 {"wind-cues", SoundKind::WindCues}};
    for (const auto& k : kinds) {
        CAPTURE(k.word);
        const RecipeParse p = parse_recipe(std::string("sound 1\nkind ") + k.word +
                                           "  # its type\nlength 0.5\nvoice sine\npitch 440\n");
        REQUIRE(p.ok());
        CHECK(p.recipe.kind == k.kind);
        CHECK(std::string(kind_word(k.kind)) == k.word);
    }
    CHECK(std::string(kind_word(SoundKind::None)) == "none");
    // After the voices too, as rpm may be.
    const RecipeParse late =
        parse_recipe("sound 1\nloop\nlength 1\nvoice sine\npitch 100\nkind engines\n");
    REQUIRE(late.ok());
    CHECK(late.recipe.kind == SoundKind::Engines);
    CHECK(late.recipe.voices.size() == 1);
    // None without the line: the older recipes read as before, at Effects alone.
    const RecipeParse plain = parse_recipe(kSketch);
    REQUIRE(plain.ok());
    CHECK(plain.recipe.kind == SoundKind::None);
    // The synth never reads it: the same samples with it as without.
    const RecipeParse typed = parse_recipe(std::string(kSketch) + "kind explosions\n");
    REQUIRE(typed.ok());
    CHECK(typed.recipe.kind == SoundKind::Explosions);
    CHECK(render(typed.recipe) == render(plain.recipe));
    CHECK_FALSE(typed.recipe == plain.recipe); // but it's a change to the recipe
}

TEST_CASE("A kind line's mistakes are reported by line") {
    const RecipeParse p = parse_recipe("sound 1\n"              // 1
                                       "kind tanks\n"           // 2: no such type
                                       "kind none\n"            // 3: not written: leave it out
                                       "kind\n"                 // 4: needs its word
                                       "kind guns explosions\n" // 5: one word
                                       "kind Guns\n"            // 6: lower case only
                                       "kind guns\n"            // 7
                                       "kind engines\n"         // 8: twice
                                       "length 0.5\n"           // 9
                                       "voice sine\n"           // 10
                                       "  pitch 440\n");        // 11
    CHECK(has_error(p, 2, "engines, guns, explosions or wind-cues"));
    CHECK(has_error(p, 3, "engines, guns, explosions or wind-cues"));
    CHECK(has_error(p, 4, "engines, guns, explosions or wind-cues"));
    CHECK(has_error(p, 5, "engines, guns, explosions or wind-cues"));
    CHECK(has_error(p, 6, "engines, guns, explosions or wind-cues"));
    CHECK(has_error(p, 8, "one kind"));
    CHECK(p.errors.size() == 6);
    CHECK(p.recipe.kind == SoundKind::Guns); // the first good one
}

TEST_CASE("A highcut line is read in Hz, once, 10 to 20000; without it there's none") {
    const RecipeParse p = parse_recipe("sound 1\nloop\nlength 1\nhighcut 5500\nvoice noise\n");
    REQUIRE(p.ok());
    CHECK(p.recipe.highcut == 5'500'000); // milli-Hz
    CHECK(parse_recipe("sound 1\nlength 1\nhighcut 7250.5\nvoice noise\n").recipe.highcut ==
          7'250'500);
    CHECK(parse_recipe("sound 1\nlength 1\nhighcut 10\nvoice noise\n").recipe.highcut ==
          kMinCutoffMhz);
    CHECK(parse_recipe("sound 1\nlength 1\nhighcut 20000\nvoice noise\n").recipe.highcut ==
          kMaxCutoffMhz);
    CHECK(parse_recipe("sound 1\nlength 1\nvoice noise\n").recipe.highcut == 0);
    // After a voice too: it's the whole sound's, not the voice's.
    CHECK(parse_recipe("sound 1\nlength 1\nvoice noise\nhighcut 6000\n").recipe.highcut ==
          6'000'000);
    // It's a change to the recipe (a voice playing it starts again on it).
    CHECK_FALSE(p.recipe == parse_recipe("sound 1\nloop\nlength 1\nvoice noise\n").recipe);

    const RecipeParse bad = parse_recipe("sound 1\n"       // 1
                                         "highcut 9\n"     // 2: under 10
                                         "highcut 20001\n" // 3: over 20000
                                         "highcut\n"       // 4: needs its Hz
                                         "highcut 1 2\n"   // 5: one number
                                         "highcut lots\n"  // 6: a number
                                         "highcut 8000\n"  // 7
                                         "highcut 6000\n"  // 8: twice
                                         "length 1\n"      // 9
                                         "voice noise\n"); // 10
    CHECK(has_error(bad, 2, "a highcut is in Hz, 10 to 20000"));
    CHECK(has_error(bad, 3, "10 to 20000"));
    CHECK(has_error(bad, 4, "10 to 20000"));
    CHECK(has_error(bad, 5, "10 to 20000"));
    CHECK(has_error(bad, 6, "10 to 20000"));
    CHECK(has_error(bad, 8, "a sound has one highcut"));
    CHECK(bad.errors.size() == 6);
    CHECK(bad.recipe.highcut == 8'000'000); // the first good one
}

TEST_CASE("A one-shot's voice whose release doesn't fit before the sound's end is a mistake") {
    // It's let go its release before the end: at or before its start, it would be silent.
    const RecipeParse p = parse_recipe("sound 1\n"                  // 1
                                       "length 0.1\n"               // 2
                                       "voice sine\n"               // 3: release past the start
                                       "  pitch 440\n"              // 4
                                       "  envelope release 0.2\n"   // 5
                                       "voice sine\n"               // 6: release just fits
                                       "  pitch 440\n"              // 7
                                       "  envelope release 0.099\n" // 8
                                       "voice square\n"             // 9: in the last 2 ms
                                       "  pitch 440\n"              // 10
                                       "  start 0.099\n"            // 11
                                       "voice noise\n"              // 12: release ends it
                                       "  start 0.05\n"             // 13
                                       "  envelope release 0.05\n"  // 14
                                       "voice noise\n"              // 15: starts at the end
                                       "  start 0.1\n");            // 16
    CHECK(has_error(p, 3, "release (2 ms at least) doesn't fit between its start and the sound's"));
    CHECK(has_error(p, 9, "doesn't fit"));
    CHECK(has_error(p, 12, "doesn't fit"));
    CHECK(has_error(p, 15, "starts at or after the sound's end")); // that one only
    CHECK(p.errors.size() == 4);

    // 2 ms and a sample before the end: it fits.
    CHECK(parse_recipe("sound 1\nlength 0.1\nvoice sine\npitch 440\nstart 0.09798\n").ok());
    // A loop's voices are let go when the game stops them: no such mistake.
    CHECK(parse_recipe("sound 1\nloop\nlength 0.1\nvoice sine\npitch 440\n"
                       "envelope release 0.2\n")
              .ok());
}

TEST_CASE("A sound has at most 8 voices, a length and a voice") {
    std::string text = "sound 1\nlength 1\n";
    for (int i = 0; i < 9; ++i) {
        text += "voice sine\npitch 100\n";
    }
    const RecipeParse p = parse_recipe(text);
    CHECK(has_error(p, 19, "at most 8 voices"));
    CHECK(p.errors.size() == 1);
    CHECK(p.recipe.voices.size() == kMaxRecipeVoices);

    const RecipeParse bare = parse_recipe("sound 1\n");
    CHECK(has_error(bare, 1, "needs its length"));
    CHECK(has_error(bare, 1, "needs a voice"));
    CHECK(has_error(parse_recipe("sound 1\nlength 0\nvoice noise\n"), 2, "above 0"));
    CHECK(has_error(parse_recipe("sound 1\nlength 61\nvoice noise\n"), 2, "up to 60"));
}

TEST_CASE("A recipe must start with its format") {
    CHECK(has_error(parse_recipe("voice square\npitch 440\n"), 1, "sound 1"));
    CHECK(has_error(parse_recipe("# only a comment\n"), 1, "sound 1"));
    CHECK(has_error(parse_recipe(""), 1, "sound 1"));
    CHECK(has_error(parse_recipe("sound 2\nlength 1\nvoice noise\n"), 1, "format 1"));
    CHECK(parse_recipe("\n# hello\nsound 1\nlength 1\nvoice noise\n").ok());
}

TEST_CASE("Every recipe in assets/sound reads cleanly") {
    const std::filesystem::path dir = std::filesystem::path(WOF_ASSETS_DIR) / "sound";
    std::error_code ec;
    REQUIRE(std::filesystem::is_directory(dir, ec));
    int read = 0;
    int engines = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (entry.path().extension() != ".txt") {
            continue;
        }
        std::ifstream in(entry.path(), std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        const RecipeParse p = parse_recipe(s.str());
        const std::string name = entry.path().filename().string();
        CAPTURE(name);
        for (const RecipeError& e : p.errors) {
            CAPTURE(e.line);
            CAPTURE(e.message);
            CHECK(false);
        }
        // Every engine is a loop, each family's (#407) as much as the default: a family's recipe
        // that lost its `loop` would play engine-default in flight, with nothing said. And each
        // plays at the Engines volume (Type volumes), in flight and on the sound board alike.
        if (name.starts_with("engine-")) {
            CHECK(p.recipe.loop);
            CHECK(p.recipe.kind == SoundKind::Engines);
            ++engines;
        } else if (name.starts_with("test-")) {
            CHECK(p.recipe.kind == SoundKind::None); // Effects alone
        }
        ++read;
    }
    // The falling bombs' rush (#409) follows the Explosions volume, a one-shot long enough for the
    // longest fall. The board's drafts are gone: #408's gun and #409's explosion play from their
    // own models.
    const auto kind_of = [&dir](const char* file) {
        std::ifstream in(dir / file, std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        return parse_recipe(s.str()).recipe.kind;
    };
    CHECK(kind_of("bomb-rush.txt") == SoundKind::Explosions);
    CHECK_FALSE(std::filesystem::exists(dir / "draft-explosion.txt"));
    CHECK_FALSE(std::filesystem::exists(dir / "draft-gun-burst.txt"));
    // S1's: a test sound for each wave and shape, a draft and the default engine, a loop.
    CHECK(read >= 10);
    // Each engine family's (core/engine_sound.hpp) and engine-default.
    CHECK(engines == kEngineFamilies + 1);
}

TEST_CASE("Each wave is written with its own word") {
    CHECK(std::string(wave_word(Wave::Square)) == "square");
    CHECK(std::string(wave_word(Wave::Triangle)) == "triangle");
    CHECK(std::string(wave_word(Wave::Saw)) == "saw");
    CHECK(std::string(wave_word(Wave::Sine)) == "sine");
    CHECK(std::string(wave_word(Wave::Noise)) == "noise");
}
