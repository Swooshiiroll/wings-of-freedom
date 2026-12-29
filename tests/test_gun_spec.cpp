#include "core/gun_spec.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

#include "core/gun_model.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// A gun with only what it needs.
constexpr const char* kPlain = "gun 1\n"
                               "name TEST GUN\n"
                               "calibre rifle\n"
                               "energy 3.0\n"
                               "action open-bolt\n"
                               "weight 10\n"
                               "impulse 10\n";

GunSpecParse parse(std::string_view text, const GunSpecSource& source = {}) {
    return parse_gun_spec(text, source);
}

// The first mistake's line and message ("" when it read cleanly).
std::string first_error(std::string_view text, const GunSpecSource& source = {}) {
    const GunSpecParse p = parse(text, source);
    return p.errors.empty()
               ? std::string()
               : std::to_string(p.errors.front().line) + ": " + p.errors.front().message;
}

std::optional<std::string> shipped_text(std::string_view id) {
    const std::filesystem::path path =
        std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "guns" / (std::string(id) + ".txt");
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

} // namespace

TEST_CASE("A plain gun file reads, with the defaults for what it leaves out") {
    const GunSpecParse p = parse(kPlain);
    REQUIRE(p.ok());
    const GunSoundSpec& s = p.spec;
    CHECK(s.name == "TEST GUN");
    CHECK(s.calibre == Calibre::Rifle);
    CHECK(s.energy_j == 3000);
    CHECK(s.report_mhz == 0);
    CHECK(s.blast_cdb == 0);
    CHECK(s.action == GunAction::OpenBolt);
    CHECK_FALSE(s.custom_events);
    CHECK(s.event_count == 0);
    CHECK(s.weight_g == 10'000);
    CHECK(s.impulse_mns == 10'000);
    CHECK(s.ring_mhz == 0);
    CHECK(s.ring_ms == kDefaultRingMs);
    CHECK(s.variants == kDefaultGunVariants);
    CHECK(s.jitter == kDefaultGunJitter);
    CHECK(s.spin_ms == 0);
    CHECK_FALSE(s.laser);
    CHECK(s.laser_from_mhz == 0);
    CHECK(s.laser_to_mhz == 0);
    CHECK(s.laser_over_ms == 0);
    CHECK(gun_laser_table_ms(s) == 0);
}

TEST_CASE("Every setting reads into its plain number") {
    const std::string text = std::string(kPlain) + "report 1250.5\n"
                                                   "blast -1.5\n"
                                                   "event -0.06 3200 -2 2\n"
                                                   "event 0.5 5200.25 -12.5 0.25\n"
                                                   "ring 2400 25\n"
                                                   "variants 6\n"
                                                   "jitter 0.02\n"
                                                   "spin 0.4\n";
    const GunSpecParse p = parse(text);
    REQUIRE(p.ok());
    const GunSoundSpec& s = p.spec;
    CHECK(s.report_mhz == 1'250'500);
    CHECK(s.blast_cdb == -150);
    REQUIRE(s.custom_events);
    REQUIRE(s.event_count == 2);
    CHECK(s.events[0] == GunEvent{-3932, 3'200'000, -200, 2000});
    CHECK(s.events[1] == GunEvent{kUnity / 2, 5'200'250, -1250, 250});
    CHECK(s.ring_mhz == 2'400'000);
    CHECK(s.ring_ms == 25);
    CHECK(s.variants == 6);
    CHECK(s.jitter == 1311);
    CHECK(s.spin_ms == 400);
}

TEST_CASE("A laser spec: a falling chirp instead of a firearm, with no action, weight or recoil") {
    const GunSpecParse p = parse("gun 1\nname L-7 LASER CANNON\ncalibre cannon20\nenergy 55.1\n"
                                 "laser 2400 500 0.11\n");
    REQUIRE(p.ok());
    const GunSoundSpec& s = p.spec;
    CHECK(s.laser);
    CHECK(s.laser_from_mhz == 2'400'000);
    CHECK(s.laser_to_mhz == 500'000);
    CHECK(s.laser_over_ms == 110);
    CHECK(s.calibre == Calibre::Cannon20);
    CHECK(s.energy_j == 55'100);
    CHECK(s.action == GunAction::ClosedBolt); // the default, never read for a laser
    CHECK(s.weight_g == 0);
    CHECK(s.impulse_mns == 0);
    // Its table is its chirp and a tail, half as long again plus 20 ms.
    CHECK(gun_laser_table_ms(s) == 110 * 3 / 2 + 20);
    // A firearm still needs its action, weight and impulse; a laser doesn't.
    CHECK(parse("gun 1\nname X\ncalibre rifle\nenergy 3\nlaser 2400 500 0.11\n").ok());
    CHECK(first_error("gun 1\nname X\ncalibre rifle\nenergy 3\n") ==
          "4: a gun needs its action (action open-bolt)");
}

TEST_CASE("Each calibre and action has its word, and reads back from it") {
    for (const Calibre c :
         {Calibre::Rifle, Calibre::Heavy, Calibre::Cannon20, Calibre::Cannon23, Calibre::Cannon30,
          Calibre::Cannon30L, Calibre::Cannon37, Calibre::Cannon40, Calibre::Cannon57}) {
        std::string text = kPlain;
        text.replace(text.find("calibre rifle"), 13, std::string("calibre ") + calibre_word(c));
        const GunSpecParse p = parse(text);
        CAPTURE(calibre_word(c));
        REQUIRE(p.ok());
        CHECK(p.spec.calibre == c);
    }
    for (int a = 0; a < kGunActions; ++a) {
        const auto action = static_cast<GunAction>(a);
        std::string text = kPlain;
        text.replace(text.find("action open-bolt"), 16,
                     std::string("action ") + action_word(action));
        const GunSpecParse p = parse(text);
        CAPTURE(action_word(action));
        REQUIRE(p.ok());
        CHECK(p.spec.action == action);
    }
}

TEST_CASE("The tables' length follows the calibre (design/sound_guns.md, The shot tables)") {
    CHECK(gun_table_ms(Calibre::Rifle, GunAction::OpenBolt) == 60);
    CHECK(gun_table_ms(Calibre::Heavy, GunAction::ClosedBolt) == 80);
    CHECK(gun_table_ms(Calibre::Cannon20, GunAction::DelayedBlowback) == 150);
    CHECK(gun_table_ms(Calibre::Cannon23, GunAction::Recoil) == 150);
    CHECK(gun_table_ms(Calibre::Cannon30, GunAction::Blowback) == 200);
    CHECK(gun_table_ms(Calibre::Cannon30L, GunAction::Recoil) == 200);
    CHECK(gun_table_ms(Calibre::Cannon37, GunAction::Recoil) == 300);
    CHECK(gun_table_ms(Calibre::Cannon40, GunAction::Recoil) == 300);
    CHECK(gun_table_ms(Calibre::Cannon57, GunAction::Loader) == 450);
    CHECK(gun_table_ms(Calibre::Cannon20, GunAction::Rotary) == 60); // the M61A2
}

TEST_CASE("Mistakes are listed by line") {
    // The format line.
    CHECK(first_error("") == "1: a gun file starts with its format: gun 1");
    CHECK(first_error("# only a comment\n") == "1: a gun file starts with its format: gun 1");
    CHECK(first_error("gun 2\nname X\n").rfind("1: a gun file starts with its format", 0) == 0);
    CHECK(first_error(std::string(kPlain) + "gun 1\n") == "8: gun 1 is the first setting, once");
    // An unknown key, a key twice.
    CHECK(first_error(std::string(kPlain) + "barrels 2\n") == "8: unknown setting \"barrels\"");
    CHECK(first_error(std::string(kPlain) + "energy 4\n") ==
          "8: energy is given twice (line 4 too)");
    // Numbers out of range or badly written.
    const auto with = [](std::string_view line) { return std::string(kPlain) + std::string(line); };
    CHECK(first_error(with("report 99\n")).rfind("8: report is", 0) == 0);
    CHECK(first_error(with("report 8001\n")).rfind("8: report is", 0) == 0);
    CHECK(first_error(with("blast 13\n")).rfind("8: blast is", 0) == 0);
    CHECK(first_error(with("blast -1.5.0\n")).rfind("8: blast is", 0) == 0);
    CHECK(first_error(with("event 1.1 3000 0 2\n")).rfind("8: event is written like", 0) == 0);
    CHECK(first_error(with("event -0.6 3000 0 2\n")).rfind("8: event is written like", 0) == 0);
    CHECK(first_error(with("event 0 50 0 2\n")).rfind("8: event is written like", 0) == 0);
    CHECK(first_error(with("event 0 3000 -41 2\n")).rfind("8: event is written like", 0) == 0);
    CHECK(first_error(with("event 0 3000 0 0.1\n")).rfind("8: event is written like", 0) == 0);
    CHECK(first_error(with("event 0 3000 0\n")).rfind("8: event is written like", 0) == 0);
    CHECK(first_error(with("ring 2400\n")).rfind("8: ring is written like", 0) == 0);
    CHECK(first_error(with("ring 2400 1.5\n")).rfind("8: ring is written like", 0) == 0);
    CHECK(first_error(with("ring 9000 25\n")).rfind("8: ring is written like", 0) == 0);
    CHECK(first_error(with("variants 0\n")).rfind("8: variants is", 0) == 0);
    CHECK(first_error(with("variants 9\n")).rfind("8: variants is", 0) == 0);
    CHECK(first_error(with("jitter 0.2\n")).rfind("8: jitter is", 0) == 0);
    CHECK(first_error(with("jitter -0.01\n")).rfind("8: jitter is", 0) == 0);
    CHECK(first_error(with("spin 6\n")).rfind("8: spin is", 0) == 0);
    CHECK(first_error(with("laser 100 500 0.1\n")).rfind("8: laser is written like", 0) == 0);
    CHECK(first_error(with("laser 2400 50 0.1\n")).rfind("8: laser is written like", 0) == 0);
    CHECK(first_error(with("laser 2400 500 0.01\n")).rfind("8: laser is written like", 0) == 0);
    CHECK(first_error(with("laser 2400 500\n")).rfind("8: laser is written like", 0) == 0);
    // Words a key doesn't know.
    CHECK(
        first_error("gun 1\nname X\ncalibre 20mm\nenergy 3\naction gas\nweight 10\nimpulse 10\n") ==
        "3: calibre is one of rifle, heavy, cannon20, cannon23, cannon30, cannon30l, cannon37, "
        "cannon40 or cannon57");
    CHECK(first_error("gun 1\nname X\ncalibre rifle\nenergy 3\naction gatling\nweight 10\n"
                      "impulse 10\n")
              .rfind("5: action is one of", 0) == 0);
    CHECK(first_error("gun 1\nname x_y\ncalibre rifle\nenergy 3\naction gas\nweight 10\n"
                      "impulse 10\n") == "2: a name is 1-24 letters, digits, spaces, - . , / ( )");
    CHECK(first_error("gun 1\nname A NAME FAR TOO LONG FOR IT\ncalibre rifle\nenergy 3\n"
                      "action gas\nweight 10\nimpulse 10\n")
              .rfind("2: a name is", 0) == 0);
    CHECK(first_error("gun 1\nname X\ncalibre rifle\nenergy 0.4\naction gas\nweight 10\n"
                      "impulse 10\n")
              .rfind("4: energy is", 0) == 0);
    CHECK(first_error("gun 1\nname X\ncalibre rifle\nenergy 3\naction gas\nweight 0.5\n"
                      "impulse 10\n")
              .rfind("6: weight is", 0) == 0);
    CHECK(first_error("gun 1\nname X\ncalibre rifle\nenergy 3\naction gas\nweight 10\n"
                      "impulse 0\n")
              .rfind("7: impulse is", 0) == 0);
    // Too many events.
    std::string many = kPlain;
    for (int e = 0; e < kMaxGunEvents + 1; ++e) {
        many += "event 0.1 3000 0 1\n";
    }
    CHECK(first_error(many) == "16: at most 8 events");
}

TEST_CASE("A gun needs its name, calibre, energy, action, weight and impulse, said at its last "
          "line") {
    const GunSpecParse p = parse("gun 1\nname X\n\n# nothing else\n");
    REQUIRE(p.errors.size() == 5);
    CHECK(p.errors[0].line == 2);
    CHECK(p.errors[0].message == "a gun needs its calibre (calibre rifle)");
    CHECK(p.errors[1].message == "a gun needs its muzzle energy (energy 3.0)");
    CHECK(p.errors[2].message == "a gun needs its action (action open-bolt)");
    CHECK(p.errors[3].message == "a gun needs its weight (weight 10)");
    CHECK(p.errors[4].message == "a gun needs its recoil's impulse (impulse 10)");
    CHECK(first_error("gun 1\n") == "1: a gun needs a name (name BROWNING .303 MK II)");
}

TEST_CASE("Every mistake is listed, in line order") {
    const GunSpecParse p = parse("gun 1\nname X\ncalibre rifle\nenergy 3\naction gas\nweight 10\n"
                                 "impulse 10\nvariants 0\nwobble 1\njitter 1\n");
    REQUIRE(p.errors.size() == 3);
    CHECK(p.errors[0].line == 8);
    CHECK(p.errors[1].line == 9);
    CHECK(p.errors[2].line == 10);
}

TEST_CASE("like starts from another gun's file; each key given here replaces its") {
    const std::map<std::string, std::string, std::less<>> files{
        {"base", std::string(kPlain) + "event 0.2 2000 -3 1.5\nring 2000 30\n"},
        {"loop-a", "gun 1\nlike loop-b\n"},
        {"loop-b", "gun 1\nlike loop-a\n"},
        {"broken", "gun 1\nname X\nwobble\n"},
    };
    const GunSpecSource source = [&files](std::string_view id) -> std::optional<std::string> {
        const auto it = files.find(id);
        if (it == files.end()) {
            return std::nullopt;
        }
        return it->second;
    };
    // Its own name and energy; the rest the base's, its events too.
    {
        const GunSpecParse p = parse("gun 1\nlike base\nname OTHER\nenergy 5\n", source);
        REQUIRE(p.ok());
        CHECK(p.spec.name == "OTHER");
        CHECK(p.spec.energy_j == 5000);
        CHECK(p.spec.weight_g == 10'000);
        CHECK(p.spec.ring_ms == 30);
        REQUIRE(p.spec.custom_events);
        CHECK(p.spec.event_count == 1);
    }
    // Its own first event replaces the base's; the next adds.
    {
        const GunSpecParse p =
            parse("gun 1\nlike base\nevent 0.4 900 0 3\nevent 0.6 4000 -6 1\n", source);
        REQUIRE(p.ok());
        REQUIRE(p.spec.event_count == 2);
        CHECK(p.spec.events[0].mhz == 900'000);
        CHECK(p.spec.events[1].mhz == 4'000'000);
    }
    // A new action plays its own events, not the base's.
    {
        const GunSpecParse p = parse("gun 1\nlike base\naction recoil\n", source);
        REQUIRE(p.ok());
        CHECK(p.spec.action == GunAction::Recoil);
        CHECK_FALSE(p.spec.custom_events);
        CHECK(p.spec.event_count == 0);
    }
    // Its mistakes.
    CHECK(first_error("gun 1\nlike nowhere\n", source) == "2: like nowhere: no such gun file");
    CHECK(first_error("gun 1\nlike base\n") == "2: like base: no such gun file"); // no source
    CHECK(first_error("gun 1\nlike broken\n", source)
              .rfind("2: like broken: its file has mistakes (line 3: unknown setting", 0) == 0);
    CHECK(first_error("gun 1\nlike loop-a\n", source).find("more than 4 files deep") !=
          std::string::npos);
    CHECK(first_error("gun 1\nname X\nlike base\n", source) ==
          "3: like comes right after gun 1, before any other setting");
    CHECK(first_error("gun 1\nlike Base\n", source).rfind("2: like names a gun", 0) == 0);
    CHECK(first_error("gun 1\nlike base extra\n", source) ==
          "2: like is written like: like browning-303");
}

TEST_CASE("Every gun type's shipped spec reads cleanly, with the figures the spec gives") {
    struct Shipped {
        const char* id;
        const char* name;
        Calibre calibre;
        std::int32_t energy_j;
        GunAction action;
        std::int32_t weight_g;
        std::int32_t impulse_mns;
        bool laser = false;
    };
    // design/sound_guns.md, The guns in the game (S14: the rounds' masses and speeds, the guns'
    // weights; the impulse 1.3 x the momentum), in GunType's order: the five named guns of build
    // plan A, the other 17 of build plan B (decided 32: the MG FF its own).
    constexpr Shipped kShipped[] = {
        {"browning-303", "BROWNING .303 MK II", Calibre::Rifle, 3000, GunAction::OpenBolt, 10'000,
         10'000},
        {"vickers-303", "VICKERS .303", Calibre::Rifle, 3100, GunAction::ClosedBolt, 13'600,
         10'900},
        {"lewis-303", "LEWIS .303", Calibre::Rifle, 3100, GunAction::Gas, 13'000, 10'900},
        {"vickers-k", "VICKERS K", Calibre::Rifle, 3300, GunAction::Gas, 13'400, 11'200},
        {"browning-30", ".30 BROWNING M2", Calibre::Rifle, 4000, GunAction::ClosedBolt, 9'500,
         11'900},
        {"browning-50", ".50 BROWNING AN/M2", Calibre::Heavy, 16'800, GunAction::ClosedBolt, 29'000,
         50'000},
        {"mg17", "MG 17", Calibre::Rifle, 3200, GunAction::ClosedBolt, 12'600, 10'900},
        {"mg15", "MG 15", Calibre::Rifle, 3100, GunAction::OpenBolt, 8'100, 10'600},
        {"mg81", "MG 81", Calibre::Rifle, 3000, GunAction::OpenBolt, 6'300, 10'500},
        {"mg131", "MG 131", Calibre::Heavy, 9'600, GunAction::OpenBolt, 17'000, 34'400},
        {"mg-ff", "MG FF", Calibre::Cannon20, 24'100, GunAction::Blowback, 26'300, 105'000},
        {"mg151-20", "MG 151/20", Calibre::Cannon20, 27'600, GunAction::OpenBolt, 42'000, 99'000},
        {"hispano-ii", "HISPANO MK II", Calibre::Cannon20, 50'300, GunAction::DelayedBlowback,
         50'000, 149'000},
        {"hispano-v", "HISPANO MK V", Calibre::Cannon20, 45'900, GunAction::DelayedBlowback, 42'000,
         142'000},
        {"an-m2-20", "AN/M2 20 MM", Calibre::Cannon20, 49'200, GunAction::DelayedBlowback, 51'000,
         147'000},
        {"madsen-23", "MADSEN 23 MM", Calibre::Cannon23, 46'600, GunAction::Recoil, 55'000,
         166'000},
        {"mk108", "MK 108", Calibre::Cannon30, 42'100, GunAction::Blowback, 60'000, 217'000},
        {"mk101", "MK 101", Calibre::Cannon30L, 139'700, GunAction::Recoil, 180'000, 395'000},
        {"bk37", "BK 3,7", Calibre::Cannon37, 216'500, GunAction::Recoil, 295'000, 695'000},
        {"vickers-s", "VICKERS S 40 MM", Calibre::Cannon40, 221'100, GunAction::Recoil, 150'000,
         1'010'000},
        {"molins-57", "MOLINS 57 MM", Calibre::Cannon57, 1'138'000, GunAction::Loader, 350'000,
         3'300'000},
        {"m61a2", "M61A2", Calibre::Cannon20, 55'100, GunAction::Rotary, 92'000, 137'000},
        // Japan's guns (design/sound_guns.md, Japan's guns).
        {"type89", "TYPE 89 7.7 MM", Calibre::Rifle, 3400, GunAction::ClosedBolt, 12'700, 11'100},
        {"ho103", "HO-103 12.7 MM", Calibre::Heavy, 10'000, GunAction::ClosedBolt, 23'000, 34'000},
        {"type3-13", "TYPE 3 13.2 MM", Calibre::Heavy, 15'600, GunAction::ClosedBolt, 28'000,
         51'200},
        {"type99-2", "TYPE 99 MK 2 20 MM", Calibre::Cannon20, 36'000, GunAction::Blowback, 37'000,
         125'000},
        {"ho5", "HO-5 20 MM", Calibre::Cannon20, 24'500, GunAction::ClosedBolt, 37'000, 89'200},
        {"ho3", "HO-3 20 MM", Calibre::Cannon20, 46'700, GunAction::Gas, 45'000, 151'000},
        // The XF-77 Starling's laser: a 20 mm-equivalent bolt, its calibre and energy standing in
        // for the gun's, and no firearm's action, weight or impulse (the default action, zeros).
        {"xwing-laser", "L-7 LASER CANNON", Calibre::Cannon20, 55'100, GunAction::ClosedBolt, 0, 0,
         true},
    };
    REQUIRE(std::size(kShipped) == static_cast<std::size_t>(kGunTypes));
    for (std::size_t i = 0; i < std::size(kShipped); ++i) {
        const Shipped& s = kShipped[i];
        CAPTURE(s.id);
        CHECK(std::string_view(gun_type_id(static_cast<GunType>(i))) == s.id);
        const std::optional<std::string> text = shipped_text(s.id);
        REQUIRE(text.has_value());
        const GunSpecParse p = parse(*text, shipped_text);
        CAPTURE(p.errors.empty() ? std::string() : p.errors.front().message);
        REQUIRE(p.ok());
        CHECK(p.spec.name == s.name);
        CHECK(p.spec.calibre == s.calibre);
        CHECK(p.spec.energy_j == s.energy_j);
        CHECK(p.spec.laser == s.laser);
        if (s.laser) {
            CHECK(p.spec.action == GunAction::ClosedBolt);
            CHECK(p.spec.weight_g == 0);
            CHECK(p.spec.impulse_mns == 0);
            CHECK(p.spec.laser_from_mhz == 2'400'000);
            CHECK(p.spec.laser_to_mhz == 500'000);
            CHECK(p.spec.laser_over_ms == 110);
            CHECK(p.spec.jitter == 0); // a laser has no mechanism to jitter
        } else {
            CHECK(p.spec.action == s.action);
            CHECK(p.spec.weight_g == s.weight_g);
            CHECK(p.spec.impulse_mns == s.impulse_mns);
        }
        // Nothing set by hand but the M61A2's feed and its electric drive: the model's own figures
        // (design/sound_guns.md, The gun spec files: the optional lines are for tuning by ear).
        CHECK(p.spec.report_mhz == 0);
        CHECK(p.spec.ring_mhz == 0);
        CHECK(p.spec.custom_events == (std::string_view(s.id) == "m61a2"));
    }
}

TEST_CASE("Every gun file shipped reads cleanly") {
    const std::filesystem::path folder = std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "guns";
    int read = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() != ".txt") {
            continue;
        }
        const std::string id = entry.path().stem().string();
        CAPTURE(id);
        const std::optional<std::string> text = shipped_text(id);
        REQUIRE(text.has_value());
        const GunSpecParse p = parse(*text, shipped_text);
        CAPTURE(p.errors.empty() ? std::string() : p.errors.front().message);
        CHECK(p.ok());
        ++read;
    }
    CHECK(read >= 5);
}
