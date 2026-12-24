#include "core/engine_spec.hpp"

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "core/engine_sound.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// A whole spec, every built key on a line of its own (line numbers in the comments).
constexpr const char* kFull = "# a test engine\n"                                       // 1
                              "name TEST V12\n"                                         // 2
                              "layout vee 12 60\n"                                      // 3
                              "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"             // 4
                              "rpm idle 600\n"                                          // 5
                              "supercharger 2 gears 5.79 7.06 vanes 16 15 level -28\n"  // 6
                              "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n" // 7
                              "pulse rise 0.4 decay 0.9 dip 0.6   # ms\n"               // 8
                              "stub 0.17 q 1.5 level -2\n"                              // 9
                              "formant 270 1.4 -2\n"                                    // 10
                              "formant 1300 2 -5\n"                                     // 11
                              "direct -40\n"                                            // 12
                              "flow 0.25\n"                                             // 13
                              "jitter 0.15 timing 0.13 wander 0.011 1.5\n"              // 14
                              "trim 2 -5 2 2 -5 2 2 -5 2 2 -5 2\n"                      // 15
                              "afterfire 0.5 rate 6 for 2\n"                            // 16
                              "highcut 9000\n";                                         // 17

constexpr const char* kHead = "name TEST\n"
                              "layout vee 12 60\n"
                              "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                              "rpm idle 600\n"
                              "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
                              "pulse rise 0.4 decay 0.9 dip 0.6\n";

// The mistakes of `text` (after kHead when `head`), each "line: message".
std::string mistakes(const std::string& text, const EngineSpecSource& source = {}) {
    const EngineSpecParse p = parse_engine_spec(text, source);
    std::string out;
    for (const RecipeError& e : p.errors) {
        out += std::to_string(e.line) + ": " + e.message + "\n";
    }
    return out;
}

// The one mistake of kHead and then `line` (line 7), checked to say `what`.
void one_mistake(const std::string& line, const char* what) {
    const EngineSpecParse p = parse_engine_spec(std::string(kHead) + line + "\n");
    CAPTURE(line);
    CAPTURE(mistakes(std::string(kHead) + line + "\n"));
    REQUIRE(p.errors.size() == 1);
    CHECK(p.errors[0].line == 7);
    CHECK(p.errors[0].message.find(what) != std::string::npos);
}

std::optional<std::string> shipped(std::string_view variant) {
    const std::filesystem::path path = std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "engines" /
                                       (std::string(variant) + ".txt");
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

} // namespace

TEST_CASE("A spec file reads into its engine, every number in its unit") {
    const EngineSpecParse p = parse_engine_spec(kFull);
    INFO(mistakes(kFull));
    REQUIRE(p.ok());
    const EngineSpec& s = p.spec;
    CHECK(s.name == "TEST V12");
    CHECK(s.layout == EngineLayout::Vee);
    CHECK(s.cylinders == 12);
    CHECK(s.bank_angle == 60);
    CHECK(s.events == 12);
    CHECK(s.even);
    for (int e = 0; e < 12; ++e) {
        CHECK(s.event_angle[static_cast<std::size_t>(e)] == e * 60'000);
    }
    // 1A is the A bank's first, 6B the B bank's sixth; one cylinder an event.
    CHECK(s.event_cylinders[0][1] == -1);
    const int first = s.event_cylinders[0][0];
    const int second = s.event_cylinders[1][0];
    CHECK(s.bank[static_cast<std::size_t>(first)] == 0);
    CHECK(s.place[static_cast<std::size_t>(first)] == 1);
    CHECK(s.bank[static_cast<std::size_t>(second)] == 1);
    CHECK(s.place[static_cast<std::size_t>(second)] == 6);
    CHECK(s.idle_rpm == 600);
    CHECK(s.stages == 2);
    CHECK(s.gear_count == 2);
    CHECK(s.gears[0] == 379'453); // 5.79 x 65,536
    CHECK(s.gears[1] == 462'684);
    CHECK(s.vanes[0] == 16);
    CHECK(s.vanes[1] == 15);
    CHECK(s.super_level_cdb == -2800);
    CHECK(s.outlets == OutletKind::Stubs);
    CHECK(s.outlet_count == 6);
    CHECK(s.outlet_spacing_mm == 150);
    CHECK(s.outlet_from_mm == 600);
    CHECK(s.outlet_height_mm == 300);
    CHECK(s.rise_us == 400);
    CHECK(s.decay_us == 900);
    CHECK(s.dip == 39'322);
    CHECK(s.stub_mm == 170);
    CHECK(s.stub_q == 98'304);
    CHECK(s.stub_level_cdb == -200);
    REQUIRE(s.formant_count == 2);
    CHECK(s.formants[0].mhz == 270'000);
    CHECK(s.formants[0].q == 91'750);
    CHECK(s.formants[0].level_cdb == -200);
    CHECK(s.formants[1].mhz == 1'300'000);
    CHECK(s.direct_cdb == -4000);
    CHECK(s.flow == 16'384);
    CHECK(s.jitter == 9'830);
    CHECK(s.timing == 8'520);
    CHECK(s.wander == 721);
    CHECK(s.wander_mhz == 1'500);
    CHECK(s.trim_cdb[0] == 200);
    CHECK(s.trim_cdb[1] == -500);
    CHECK(s.trim_cdb[11] == 200);
    CHECK(s.afterfire == 32'768);
    CHECK(s.afterfire_mhz == 6'000);
    CHECK(s.afterfire_ms == 2'000);
    CHECK(s.highcut_mhz == 9'000'000);
}

TEST_CASE("Left out, the optional parts take their defaults") {
    const EngineSpecParse p = parse_engine_spec(kHead);
    INFO(mistakes(kHead));
    REQUIRE(p.ok());
    const EngineSpec& s = p.spec;
    CHECK(s.stages == 0);
    CHECK(s.vanes[0] == 0);
    CHECK(s.stub_mm == 0);
    CHECK(s.formant_count == 0);
    CHECK(s.direct_cdb == 0);
    CHECK(s.flow == 0);
    CHECK(s.jitter == 0);
    CHECK(s.trim_cdb[0] == 0);
    CHECK(s.afterfire == 0);
    CHECK(s.afterfire_mhz == 4'000);
    CHECK(s.afterfire_ms == 1'500);
    CHECK(s.highcut_mhz == 0);
    // A supercharger with no vanes has no whine (decided 17, 24).
    const EngineSpecParse no_vanes =
        parse_engine_spec(std::string(kHead) + "supercharger 1 gears 8.588\n");
    REQUIRE(no_vanes.ok());
    CHECK(no_vanes.spec.stages == 1);
    CHECK(no_vanes.spec.vanes[0] == 0);
}

TEST_CASE("Explicit angles: one for each event, rising") {
    const EngineSpecParse p =
        parse_engine_spec(std::string(kHead) + "angles 0 30 120 180 240 300 360 390 480 540 600 "
                                               "659.5\n");
    INFO(mistakes(std::string(kHead) + "angles 0 30 120 180 240 300 360 390 480 540 600 659.5\n"));
    REQUIRE(p.ok());
    CHECK_FALSE(p.spec.even);
    CHECK(p.spec.event_angle[1] == 30'000);
    CHECK(p.spec.event_angle[11] == 659'500);
    one_mistake("angles 0 60 120", "one for each event");
    one_mistake("angles 0 60 50 180 240 300 360 420 480 540 600 660", "each above the last");
    one_mistake("angles 0 60 120 180 240 300 360 420 480 540 600 720", "each above the last");
    // The limit is the rounded angle's: 719.9995 is 720.000, the next cycle's 0 (with a first
    // angle of 0 the engine would see no gap and fire a whole cycle late).
    one_mistake("angles 0 60 120 180 240 300 360 420 480 540 600 719.9995", "each above the last");
    const EngineSpecParse last = parse_engine_spec(
        std::string(kHead) + "angles 0 60 120 180 240 300 360 420 480 540 600 719.9994\n");
    REQUIRE(last.ok());
    CHECK(last.spec.event_angle[11] == 719'999);
}

TEST_CASE("A pulse is at most 42.6 ms long, its dip and all") {
    // rise + decay + (rise + 6 x decay) / dip: 1.3 + 5.8 / 0.6 = 11 ms, the Merlin 66's.
    CHECK(parse_engine_spec(kHead).ok());
    // 0.5 + 3 + 18.5 / 0.6 = 34.3 ms.
    std::string slow = kHead;
    slow.replace(slow.find("pulse rise 0.4 decay 0.9 dip 0.6"), 32,
                 "pulse rise 0.5 decay 3 dip 0.6");
    CHECK(parse_engine_spec(slow).ok());
    // 0.5 + 3 + 18.5 / 0.4 = 49.8 ms, and every range's far end: too long.
    for (const char* line : {"pulse rise 0.5 decay 3 dip 0.4", "pulse rise 2 decay 8 dip 0.05",
                             "pulse rise 2 decay 8 dip 1", "pulse rise 0.05 decay 0.5 dip 0.05"}) {
        CAPTURE(line);
        std::string text = kHead;
        text.replace(text.find("pulse rise 0.4 decay 0.9 dip 0.6"), 32, line);
        const EngineSpecParse p = parse_engine_spec(text);
        REQUIRE(p.errors.size() == 1);
        CHECK(p.errors[0].line == 6);
        CHECK(p.errors[0].message.find("at most 42.6 ms") != std::string::npos);
    }
    // ... and the shortest pulse fits, with the deepest or the shallowest dip (25.3 ms).
    for (const char* line :
         {"pulse rise 0.05 decay 0.2 dip 1", "pulse rise 0.05 decay 0.2 dip 0.05"}) {
        CAPTURE(line);
        std::string quick = kHead;
        quick.replace(quick.find("pulse rise 0.4 decay 0.9 dip 0.6"), 32, line);
        CHECK(parse_engine_spec(quick).ok());
    }
}

TEST_CASE("Each mistake is listed by its line") {
    one_mistake("blower 2", "unknown setting");
    one_mistake("name TWICE", "name is given twice (line 1 too)");
    one_mistake("supercharger 3 gears 5", "supercharger is written like");
    one_mistake("supercharger 1 gears 5 vanes 2", "supercharger is written like");
    one_mistake("pulse rise 3 decay 1 dip 0.5", "pulse is given twice");
    one_mistake("stub 2", "stub is written like");
    one_mistake("stub 0.2 q 40", "stub is written like");
    one_mistake("formant 9000 1 -3", "formant is written like");
    one_mistake("formant 200 1", "formant is written like");
    one_mistake("direct 20", "direct is written like");
    one_mistake("flow 1.5", "flow is a share");
    one_mistake("jitter 0.2 timing 0.5", "jitter is written like");
    one_mistake("jitter 0.2 wander 0.03", "jitter is written like");
    one_mistake("trim 1 2 3", "one for each event");
    one_mistake("trim 1 2 3 4 5 6 7 8 9 10 11 13", "-12 to 12");
    one_mistake("afterfire 2", "afterfire is written like");
    one_mistake("afterfire 0.3 rate 40", "afterfire is written like");
    one_mistake("highcut 50", "highcut is Hz");
    one_mistake("like merlin-2stage", "like comes first");
    one_mistake("valves 0.3", "isn't built yet");
    one_mistake("gear 0.477", "isn't built yet");
    one_mistake("cockpit 1", "build plan D");
    one_mistake("closed 0", "closed is a share");
    one_mistake("closed 1.5", "closed is a share");
    one_mistake("closed", "closed is a share");
    one_mistake("fan 12", "fan is written like");
    one_mistake("fan 1 1.72", "fan is written like");
    one_mistake("fan 12 20", "fan is written like");
    one_mistake("fan 12 1.72 level 3", "fan is written like");
    one_mistake("fan 12 1.72 loud -3", "fan is written like");
    one_mistake("turbo muffle 50", "turbo is written like");
    one_mistake("turbo whine 600", "turbo is written like");
    one_mistake("turbo muffle 600 level -50", "turbo is written like");
    one_mistake("pipe middle 0.5", "pipe is written like");
    one_mistake("pipe left 2", "pipe is written like");
    one_mistake("pipe left 0.5 q 50", "pipe is written like");
    one_mistake("pipe under 0.5", "pipe under: the outlets have no under group");
    // A range broken, on the line of its own key.
    std::string slow = kHead;
    slow.replace(slow.find("rpm idle 600"), 12, "rpm idle 100");
    CHECK(mistakes(slow).find("4: rpm is written like") == 0);
    slow.replace(slow.find("rpm idle 100"), 12, "rpm idle 600 fast");
    CHECK(mistakes(slow).find("4: rpm is written like") == 0);
    // A fifth formant: the mistake is its line.
    CHECK(mistakes(std::string(kHead) + "formant 100 1 0\nformant 200 1 0\nformant 300 1 0\n"
                                        "formant 400 1 0\nformant 500 1 0\n")
              .find("11: at most 4 formants") == 0);
}

TEST_CASE("Every mistake is found, in line order, and a file with any is refused") {
    const std::string text = "name BAD\n"                       // 1
                             "layout vee 13 60\n"               // 2
                             "order 1A 1A\n"                    // 3
                             "rpm idle 600\n"                   // 4
                             "pulse rise 0.3 decay 1 dip 0.4\n" // 5
                             "flow lots\n"                      // 6
                             "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n";
    const EngineSpecParse p = parse_engine_spec(text);
    INFO(mistakes(text));
    CHECK_FALSE(p.ok());
    REQUIRE(p.errors.size() >= 2);
    CHECK(p.errors[0].line == 2);
    for (std::size_t i = 1; i < p.errors.size(); ++i) {
        CHECK(p.errors[i - 1].line <= p.errors[i].line);
    }
    CHECK(mistakes(text).find("6: flow is a share") != std::string::npos);
}

TEST_CASE("A firing order fires each cylinder once, written as its layout names them") {
    const auto with_order = [](const std::string& order) {
        return std::string("name T\nlayout vee 12 60\n") + order +
               "\nrpm idle 600\noutlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
               "pulse rise 0.4 decay 0.9 dip 0.6\n";
    };
    CHECK(mistakes(with_order("order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 1A")).find("3: ") == 0);
    CHECK(mistakes(with_order("order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 1A")).find("twice") !=
          std::string::npos);
    CHECK(mistakes(with_order("order 1A 6B 4A 3B 2A 5B")).find("the order fires 6") !=
          std::string::npos);
    CHECK(mistakes(with_order("order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 7B")).find("on a vee") !=
          std::string::npos);
    // L and R for the banks, or 1 to 12 straight through.
    CHECK(mistakes(with_order("order 1L 6R 4L 3R 2L 5R 6L 1R 3L 4R 5L 2R")).empty());
    CHECK(mistakes(with_order("order 1 12 4 9 2 11 6 7 3 10 5 8")).empty());
    // Pairs are an h's.
    CHECK(mistakes(with_order("order 1A/6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B")).find("3: ") == 0);
    // An h fires its cylinders in pairs: 24 cylinders, 12 events.
    const std::string h = "name SABRE\nlayout h 24\n"
                          "order T1/B1 T2/B2 T3/B3 T4/B4 T5/B5 T6/B6 T7/B7 T8/B8 T9/B9 T10/B10 "
                          "T11/B11 T12/B12\nrpm idle 600\n"
                          "pulse rise 0.4 decay 0.9 dip 0.6\n";
    const std::string stacks = "outlets pairs 6 side spacing 0.1 from 0.5 height 0\n";
    const EngineSpecParse hp = parse_engine_spec(h + stacks);
    CHECK(hp.ok());
    CHECK(hp.spec.events == 12);
    CHECK(hp.spec.event_cylinders[0][1] >= 0);
    // Its outlets are its events' stacks, two cylinders each, six a side on an h 24.
    CHECK(mistakes(h).find("an engine needs its outlets (outlets pairs 6 side") !=
          std::string::npos);
    for (const char* wrong : {"outlets stubs 12 side", "outlets stubs 6 side",
                              "outlets pairs 3 side", "outlets pairs 12 side"}) {
        CAPTURE(wrong);
        CHECK(mistakes(h + wrong + " spacing 0.1 from 0.5 height 0\n")
                  .find("an h's outlets are its events' stacks, two cylinders each: pairs 6") !=
              std::string::npos);
    }
    // Each crankshaft's first half is the left side, its second the right.
    CHECK(outlet_group_of(hp.spec, 0) == kGroupLeft);        // T1
    CHECK(outlet_group_of(hp.spec, 5) == kGroupLeft);        // T6
    CHECK(outlet_group_of(hp.spec, 6) == kGroupRight);       // T7
    CHECK(outlet_group_of(hp.spec, 12) == kGroupLeft);       // B1
    CHECK(outlet_group_of(hp.spec, 12 + 11) == kGroupRight); // B12
    // An event's two share a stack, so they're on one side: said at the order's line.
    std::string across = h;
    across.replace(across.find("T6/B6 T7/B7"), 11, "T6/B7 T7/B6");
    CHECK(mistakes(across + stacks).find("3: event 6 fires a cylinder on each side") == 0);
    // Its sides' own pipes; it has none under.
    CHECK(mistakes(h + stacks + "pipe left 0.3\npipe right 0.4\n").empty());
    CHECK(mistakes(h + stacks + "pipe under 0.3\n").find("the outlets have no under group") !=
          std::string::npos);
    // Each pair is one cylinder on each crankshaft: a T and a B, either way round.
    for (const char* pair : {"T1/T2", "B1/B2", "T1/T1"}) {
        CAPTURE(pair);
        std::string bad = h;
        bad.replace(bad.find("T1/B1"), 5, pair);
        const std::string said = mistakes(bad);
        CHECK(said.find("3: \"" + std::string(pair) + "\": an h's event is one T and one B") == 0);
    }
    std::string flipped = h;
    flipped.replace(flipped.find("T1/B1"), 5, "B1/T1");
    CHECK(mistakes(flipped).find("3: ") == std::string::npos);
}

TEST_CASE("A layout line with a mistake is one mistake, not the order's and its angles' too") {
    const std::string text = "name T\n"                                    // 1
                             "layout vee 13 60\n"                          // 2
                             "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n" // 3
                             "angles 0 60 120 180 240 300 360 420 480 540 600 660\n"
                             "trim 0 0 0 0 0 0 0 0 0 0 0 0\n"
                             "rpm idle 600\n"
                             "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
                             "pulse rise 0.4 decay 0.9 dip 0.6\n";
    const EngineSpecParse p = parse_engine_spec(text);
    INFO(mistakes(text));
    REQUIRE(p.errors.size() == 1);
    CHECK(p.errors[0].line == 2);
    CHECK(p.errors[0].message.find("a vee is") == 0);
    // The same over a like: the base's order isn't read against the bad layout either.
    const EngineSpecSource source = [](std::string_view v) -> std::optional<std::string> {
        return v == "base" ? std::optional<std::string>(kFull) : std::nullopt;
    };
    CHECK(mistakes("like base\nlayout radial 9 9\n", source) == "2: a radial is ROWS (1-4) and "
                                                                "CYLINDERS (3-24)\n");
    // An order with no layout at all is the order's mistake; its angles and trims add none.
    const std::string no_layout = "name T\n"
                                  "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                                  "angles 0 60 120 180 240 300 360 420 480 540 600 660\n"
                                  "trim 0 0 0 0 0 0 0 0 0 0 0 0\n";
    const std::string said = mistakes(no_layout);
    CHECK(said.find("2: the order needs a layout") == 0);
    CHECK(said.find("angles need") == std::string::npos);
    CHECK(said.find("trim needs") == std::string::npos);
    // ... and the missing layout is said once, there, not again as a part the engine needs.
    CHECK(said.find("an engine needs a layout") == std::string::npos);
    CHECK(said.find("an engine needs an idle rpm") != std::string::npos);
    // With no order anywhere, angles and trims say so.
    CHECK(mistakes("name T\nangles 0 60\n").find("2: angles need the order first") !=
          std::string::npos);
}

TEST_CASE("A spec needs its name, layout, order, idle, outlets and pulse; outlets fit the vee") {
    CHECK(mistakes("name T\n").find("an engine needs a layout") != std::string::npos);
    CHECK(mistakes("").find("a name") != std::string::npos);
    const std::string head = "name T\nlayout vee 12 60\norder 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                             "rpm idle 600\npulse rise 0.4 decay 0.9 dip 0.6\n";
    CHECK(mistakes(head).find("its outlets") != std::string::npos);
    CHECK(mistakes(head + "outlets stubs 5 side spacing 0.15 from 0.6 height 0.3\n")
              .find("this vee has 6 a side") != std::string::npos);
    CHECK(mistakes(head + "outlets pairs 3 side spacing 0.3 from 0.6 height 0.3\n").empty());
    CHECK(mistakes(head + "outlets pairs 6 side spacing 0.3 from 0.6 height 0.3\n")
              .find("this vee has 3 a side") != std::string::npos);
    CHECK(mistakes(head + "outlets ring 1 side spacing 0.3 from 0.6 height 0.3\n")
              .find("isn't built yet") != std::string::npos);
    // A vee's outlets are stubs or pairs, never a radial's groups.
    CHECK(mistakes(head + "outlets groups left 1 2 3 4 5 6 right 7 8 9 10 11 12\n")
              .find("groups are a radial's outlets") != std::string::npos);
}

TEST_CASE("A radial's outlets are its groups: left, right and under, each cylinder in one") {
    const std::string head = "name R\nlayout radial 2 14\norder 1 10 5 14 9 4 13 8 3 12 7 2 11 6\n"
                             "rpm idle 550\npulse rise 0.45 decay 1 dip 0.6\n";
    const std::string grouped =
        head + "outlets groups left 12 13 14 1 right 2 3 4 5 under 6 7 8 9 10 11\n";
    const EngineSpecParse p = parse_engine_spec(grouped);
    INFO(mistakes(grouped));
    REQUIRE(p.ok());
    CHECK(p.spec.outlets == OutletKind::Groups);
    CHECK(p.spec.outlet_group[0] == kGroupLeft);  // cylinder 1
    CHECK(p.spec.outlet_group[1] == kGroupRight); // 2
    CHECK(p.spec.outlet_group[5] == kGroupUnder); // 6
    CHECK(p.spec.outlet_group[13] == kGroupLeft); // 14
    CHECK(p.spec.outlet_group[14] == -1);         // none: the layout has 14
    // In any order, and two groups will do.
    CHECK(mistakes(head + "outlets groups under 6 7 8 9 10 11 12 13 14 left 1 2 3 4 5\n").empty());
    // Each cylinder in one group, each group named once and given cylinders.
    CHECK(mistakes(head + "outlets groups left 1 2 3 4 5 6 right 7 8 9 10 11 12 13\n")
              .find("6: cylinder 14 is in no outlet group") == 0);
    CHECK(mistakes(head + "outlets groups left 1 2 3 4 5 6 7 right 7 8 9 10 11 12 13 14\n")
              .find("cylinder 7 is in two groups") != std::string::npos);
    CHECK(mistakes(head + "outlets groups left 1 2 3 4 5 6 7 left 8 9 10 11 12 13 14\n")
              .find("comes twice") != std::string::npos);
    CHECK(mistakes(head + "outlets groups left 1 2 3 4 5 6 7 8 9 10 11 12 13 14 right\n")
              .find("has no cylinders") != std::string::npos);
    CHECK(mistakes(head + "outlets groups left 1 2 3 4 5 6 7 right 8 9 10 11 12 13 15\n")
              .find("1 to 14") != std::string::npos);
    CHECK(mistakes(head + "outlets groups 1 2 3 4 5 6 7 right 8 9 10 11 12 13 14\n")
              .find("the groups are left, right or under") != std::string::npos);
    CHECK(mistakes(head + "outlets groups ahead 1 2 3 4 5 6 7 right 8 9 10 11 12 13 14\n")
              .find("the groups are left, right or under") != std::string::npos);
    // A radial's aren't stubs or pairs.
    CHECK(mistakes(head + "outlets stubs 7 side spacing 0.15 from 0.6 height 0.3\n")
              .find("stubs and pairs are a vee's") != std::string::npos);
    // A pipe for a group the outlets have; none for one they haven't.
    const EngineSpecParse piped = parse_engine_spec(grouped + "stub 0.3\npipe under 0.7 q 1.2\n");
    REQUIRE(piped.ok());
    CHECK(piped.spec.pipes[kGroupUnder].mm == 700);
    CHECK(piped.spec.pipes[kGroupUnder].q == 78'643);
    CHECK(piped.spec.pipes[kGroupUnder].level_cdb == -600);
    CHECK(piped.spec.pipes[kGroupLeft].mm == 0);
    const std::string two = head + "outlets groups left 1 2 3 4 5 6 7 right 8 9 10 11 12 13 14\n";
    CHECK(mistakes(two + "pipe under 0.7\n").find("7: pipe under: the outlets have no under") == 0);
    CHECK(mistakes(two + "pipe left 0.7\npipe left 0.5\n")
              .find("8: pipe left is given twice (line 7 too)") == 0);
}

TEST_CASE("closed, fan and turbo read into their units; left out, an eighth and none") {
    const EngineSpecParse plain = parse_engine_spec(kHead);
    REQUIRE(plain.ok());
    CHECK(plain.spec.closed == kUnity / 8); // decided 39
    CHECK(plain.spec.fan_blades == 0);
    CHECK(plain.spec.turbo_mhz == 0);
    const std::string text =
        std::string(kHead) + "closed 0.25\nfan 12 1.72 level -24\nturbo muffle 700 level -2\n";
    const EngineSpecParse p = parse_engine_spec(text);
    INFO(mistakes(text));
    REQUIRE(p.ok());
    CHECK(p.spec.closed == kUnity / 4);
    CHECK(p.spec.fan_blades == 12);
    CHECK(p.spec.fan_ratio == 112'722); // 1.72 in Q16
    CHECK(p.spec.fan_level_cdb == -2400);
    CHECK(p.spec.turbo_mhz == 700'000);
    CHECK(p.spec.turbo_level_cdb == -200);
    // Their levels' defaults: the fan -30 dB, the turbo -6.
    const EngineSpecParse quiet =
        parse_engine_spec(std::string(kHead) + "fan 10 1.72\nturbo muffle 700\n");
    REQUIRE(quiet.ok());
    CHECK(quiet.spec.fan_level_cdb == -3000);
    CHECK(quiet.spec.turbo_level_cdb == -600);
}

TEST_CASE("shroud: how a shrouded plane hears the engine; left out, the start values") {
    // decided 44: the shrouds are the Mosquito's, a plane's, so the spec only says how they sound.
    const EngineSpecParse plain = parse_engine_spec(kHead);
    REQUIRE(plain.ok());
    CHECK(plain.spec.shroud_mhz == kDefaultShroudMhz);
    CHECK(plain.spec.shroud_level_cdb == kDefaultShroudCdb);
    const EngineSpecParse p =
        parse_engine_spec(std::string(kHead) + "shroud muffle 900 level -5\n");
    INFO(mistakes(std::string(kHead) + "shroud muffle 900 level -5\n"));
    REQUIRE(p.ok());
    CHECK(p.spec.shroud_mhz == 900'000);
    CHECK(p.spec.shroud_level_cdb == -500);
    const EngineSpecParse level = parse_engine_spec(std::string(kHead) + "shroud muffle 900\n");
    REQUIRE(level.ok());
    CHECK(level.spec.shroud_level_cdb == kDefaultShroudCdb);
    one_mistake("shroud muffle 50", "shroud is written like");
    one_mistake("shroud dull 900", "shroud is written like");
    one_mistake("shroud muffle 900 level 3", "shroud is written like");
    // Outlets shroud isn't a family's: its message says where the shrouds are.
    std::string shrouded = kHead;
    shrouded.replace(shrouded.find("outlets stubs 6 side spacing 0.15 from 0.6 height 0.3"), 53,
                     "outlets shroud 2 side length 1.2");
    CHECK(mistakes(shrouded).find("5: outlets shroud: shrouds are a plane's") == 0);
}

TEST_CASE("like takes another variant's spec and changes what follows it") {
    std::map<std::string, std::string, std::less<>> files{
        {"base", kFull},
        {"loop-a", "like loop-b\nname A\n"},
        {"loop-b", "like loop-a\nname B\n"},
        {"bad", std::string(kHead) + "flow 7\n"},
    };
    const EngineSpecSource source = [&files](std::string_view v) -> std::optional<std::string> {
        const auto it = files.find(v);
        if (it == files.end()) {
            return std::nullopt;
        }
        return it->second;
    };
    const EngineSpecParse p = parse_engine_spec("like base\n"
                                                "name CHILD\n"
                                                "supercharger 1 gears 8.588\n"
                                                "formant 600 2 -3\n"
                                                "outlets pairs 3 side spacing 0.3 from 0.65 "
                                                "height 0.3\n",
                                                source);
    INFO(mistakes("like base\nname CHILD\n", source));
    REQUIRE(p.ok());
    CHECK(p.spec.name == "CHILD");
    CHECK(p.spec.stages == 1);
    CHECK(p.spec.vanes[0] == 0); // a new supercharger line replaces the whole of the old one
    CHECK(p.spec.outlets == OutletKind::Pairs);
    CHECK(p.spec.outlet_count == 3);
    // A formant replaces the inherited ones; what isn't given is the base's.
    REQUIRE(p.spec.formant_count == 1);
    CHECK(p.spec.formants[0].mhz == 600'000);
    CHECK(p.spec.decay_us == 900);
    CHECK(p.spec.trim_cdb[1] == -500);
    CHECK(p.spec.highcut_mhz == 9'000'000);

    // A child's own line may not come twice either, but may change one the base gave.
    CHECK(mistakes("like base\nflow 0.5\nflow 0.6\n", source).find("3: ") == 0);
    CHECK(mistakes("like base\nflow 0.5\n", source).empty());
    // The base's mistakes, a missing base and a loop are mistakes at the like line.
    CHECK(mistakes("like bad\n", source).find("1: ") == 0);
    CHECK(mistakes("like nowhere\n", source).find("1: like nowhere: no such engine file") == 0);
    CHECK(mistakes("like loop-a\n", source).find("files deep") != std::string::npos);
    // With no source at all, like finds nothing.
    CHECK(mistakes("like base\n").find("no such engine file") != std::string::npos);
    // A variant's name is lower-case letters, digits and -: nothing that reaches another folder,
    // and the source isn't even asked.
    int asked = 0;
    const EngineSpecSource counting = [&asked, &source](std::string_view v) {
        ++asked;
        return source(v);
    };
    for (const char* name :
         {"../../x", "..", "merlin/66", "merlin\\66", "Merlin-66", "c:x", ".x"}) {
        CAPTURE(name);
        CHECK(mistakes(std::string("like ") + name + "\n", counting)
                  .find("1: like names a family: lower-case letters, digits and -") == 0);
    }
    CHECK(asked == 0);
    CHECK(mistakes("like base\n", counting).empty());
    CHECK(asked == 1);
    // A new layout needs its order again; a new order drops the trims.
    CHECK(mistakes("like base\nlayout vee 8 90\n", source).find("its order given again") !=
          std::string::npos);
    const EngineSpecParse reordered =
        parse_engine_spec("like base\norder 1 12 4 9 2 11 6 7 3 10 5 8\n", source);
    REQUIRE(reordered.ok());
    CHECK(reordered.spec.trim_cdb[1] == 0);
}

TEST_CASE("like over a radial: its pipes, its groups, and the lines a child gives again") {
    const std::string radial =
        "name R\nlayout radial 2 14\norder 1 10 5 14 9 4 13 8 3 12 7 2 11 6\n"
        "rpm idle 550\npulse rise 0.45 decay 1 dip 0.6\n"
        "outlets groups left 12 13 14 1 right 2 3 4 5 under 6 7 8 9 10 11\n"
        "stub 0.3\n";
    std::map<std::string, std::string, std::less<>> files{
        {"piped", radial + "pipe under 0.7 q 1.2\npipe right 0.5\n"},
        {"plain", radial},
        {"parts", radial + "closed 0.25\nfan 12 1.72 level -24\nturbo muffle 700 level -2\n"
                           "shroud muffle 1000 level -4\n"},
    };
    const EngineSpecSource source = [&files](std::string_view v) -> std::optional<std::string> {
        const auto it = files.find(v);
        return it == files.end() ? std::nullopt : std::optional<std::string>(it->second);
    };
    const EngineSpecParse base = parse_engine_spec(files.at("piped"), source);
    REQUIRE(base.ok());

    // Its groups and pipes carry through like.
    const EngineSpecParse same = parse_engine_spec("like piped\nname SAME\n", source);
    INFO(mistakes("like piped\nname SAME\n", source));
    REQUIRE(same.ok());
    CHECK(same.spec.outlets == OutletKind::Groups);
    CHECK(same.spec.outlet_group == base.spec.outlet_group);
    CHECK(same.spec.pipes[kGroupUnder].mm == 700);
    CHECK(same.spec.pipes[kGroupRight].mm == 500);

    // The first pipe in a file replaces the base's pipes; the ones after it add.
    const EngineSpecParse repiped =
        parse_engine_spec("like piped\npipe left 0.4\npipe under 0.9\n", source);
    REQUIRE(repiped.ok());
    CHECK(repiped.spec.pipes[kGroupLeft].mm == 400);
    CHECK(repiped.spec.pipes[kGroupUnder].mm == 900);
    CHECK(repiped.spec.pipes[kGroupRight].mm == 0); // the base's right pipe is gone

    // A new layout over a base's groups needs its outlets again (the groups name its cylinders),
    // said at the layout line; given again, it's good.
    const std::string bigger = "like plain\nlayout radial 2 18\n"
                               "order 1 12 5 16 9 2 13 6 17 10 3 14 7 18 11 4 15 8\n";
    CHECK(mistakes(bigger, source).find("2: a new layout needs its outlets given again") == 0);
    const std::string regrouped =
        bigger + "outlets groups left 1 2 3 4 5 6 right 7 8 9 10 11 12 under 13 14 15 16 17 18\n";
    const EngineSpecParse grown = parse_engine_spec(regrouped, source);
    INFO(mistakes(regrouped, source));
    REQUIRE(grown.ok());
    CHECK(grown.spec.outlet_group[17] == kGroupUnder);

    // Stubs over a radial base (with a vee's layout) clear its groups.
    const std::string vee =
        "like plain\nlayout vee 12 60\norder 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
        "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n";
    const EngineSpecParse stubs = parse_engine_spec(vee, source);
    INFO(mistakes(vee, source));
    REQUIRE(stubs.ok());
    CHECK(stubs.spec.outlets == OutletKind::Stubs);
    CHECK(stubs.spec.outlet_group == no_groups());
    // ... and a base's pipe for a group the new outlets haven't is said at the outlets' line, not
    // the file's last.
    std::string piped_vee = vee;
    piped_vee.replace(piped_vee.find("plain"), 5, "piped");
    CHECK(mistakes(piped_vee + "flow 0.2\n", source)
              .find("4: pipe under (its like's): the outlets have no under group") == 0);

    // A child's closed, fan, turbo and shroud lines replace the base's.
    const EngineSpecParse kept = parse_engine_spec("like parts\n", source);
    REQUIRE(kept.ok());
    CHECK(kept.spec.closed == kUnity / 4);
    CHECK(kept.spec.fan_blades == 12);
    CHECK(kept.spec.turbo_mhz == 700'000);
    CHECK(kept.spec.shroud_mhz == 1'000'000);
    const std::string over = "like parts\nclosed 0.5\nfan 10 2 level -30\nturbo muffle 900\n"
                             "shroud muffle 1500 level -6\n";
    const EngineSpecParse child = parse_engine_spec(over, source);
    INFO(mistakes(over, source));
    REQUIRE(child.ok());
    CHECK(child.spec.closed == kUnity / 2);
    CHECK(child.spec.fan_blades == 10);
    CHECK(child.spec.fan_ratio == 2 * kUnity);
    CHECK(child.spec.fan_level_cdb == -3000);
    CHECK(child.spec.turbo_mhz == 900'000);
    CHECK(child.spec.turbo_level_cdb == -600); // its own line's default, not the base's -2
    CHECK(child.spec.shroud_mhz == 1'500'000);
    CHECK(child.spec.shroud_level_cdb == -600);
}

TEST_CASE("A radial missing its outlets is shown a radial's") {
    const std::string head = "name R\nlayout radial 2 14\norder 1 10 5 14 9 4 13 8 3 12 7 2 11 6\n"
                             "rpm idle 550\npulse rise 0.45 decay 1 dip 0.6\n";
    const std::string said = mistakes(head);
    CHECK(said.find("an engine needs its outlets (outlets groups left") != std::string::npos);
    CHECK(said.find("outlets stubs") == std::string::npos);
}

TEST_CASE("Every shipped engine spec is a family's, and reads cleanly; the first six, Japan's five "
          "and the seven inline engines are there") {
    // design/sound_engine_model.md, Generic engines (decided 31-35): one spec a family, named by
    // its id (core/engine_sound.hpp).
    const std::filesystem::path folder =
        std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "engines";
    int read = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        const std::string file = entry.path().filename().string();
        CAPTURE(file);
        REQUIRE(entry.path().extension() == ".txt");
        const std::string id = entry.path().stem().string();
        bool family = false;
        for (int f = 0; f < kEngineFamilies; ++f) {
            family = family || id == family_id(static_cast<EngineFamily>(f));
        }
        CHECK(family);
        const std::optional<std::string> text = shipped(id);
        REQUIRE(text.has_value());
        const EngineSpecParse p = parse_engine_spec(*text, shipped);
        INFO(mistakes(*text, shipped));
        CHECK(p.ok());
        // No whine on any engine (decided 38): no spec gives vanes.
        CHECK(p.spec.vanes[0] == 0);
        ++read;
    }
    CHECK(read >= 18);
    const auto spec = [](const char* id) {
        const std::optional<std::string> text = shipped(id);
        REQUIRE(text.has_value());
        return parse_engine_spec(*text, shipped).spec;
    };
    // Each from its family's real engine: layout, order and outlets.
    const EngineSpec merlin = spec("merlin");
    CHECK(merlin.layout == EngineLayout::Vee);
    CHECK(merlin.outlets == OutletKind::Pairs); // the early Merlins' ejectors, three a side
    const EngineSpec two_stage = spec("merlin-2stage");
    CHECK(two_stage.layout == EngineLayout::Vee);
    CHECK(two_stage.outlets == OutletKind::Stubs);
    const EngineSpec db = spec("db60x");
    CHECK(db.layout == EngineLayout::InvertedVee);
    CHECK(db.cylinders == 12);
    const EngineSpec bmw = spec("bmw801");
    CHECK(bmw.layout == EngineLayout::Radial);
    CHECK(bmw.cylinders == 14);
    CHECK(bmw.outlets == OutletKind::Groups);
    CHECK(bmw.fan_blades == 12); // its fan, 12 blades at 1.72 x crank [17]
    CHECK(bmw.fan_ratio == 112'722);
    const EngineSpec wasp = spec("double-wasp");
    CHECK(wasp.layout == EngineLayout::Radial);
    CHECK(wasp.cylinders == 18);
    CHECK(wasp.turbo_mhz == 0);
    const EngineSpec turbo = spec("double-wasp-turbo");
    CHECK(turbo.cylinders == 18);
    CHECK(turbo.event_cylinders == wasp.event_cylinders); // the Double Wasp's order
    CHECK(turbo.turbo_mhz > 0);
}

TEST_CASE("The inline engines' specs are their real engines': layout, firing order and outlets") {
    // design/sound_engine_model.md, The inline engines as built.
    const auto spec = [](const char* id) {
        const std::optional<std::string> text = shipped(id);
        REQUIRE(text.has_value());
        const EngineSpecParse p = parse_engine_spec(*text, shipped);
        INFO(mistakes(*text, shipped));
        REQUIRE(p.ok());
        return p.spec;
    };
    const auto fires = [](const EngineSpec& s, const std::vector<int>& order) {
        REQUIRE(s.events == static_cast<int>(order.size()));
        CHECK(s.even);
        for (std::size_t i = 0; i < order.size(); ++i) {
            CAPTURE(i);
            CHECK(static_cast<int>(s.event_cylinders[i][0]) == order[i] - 1);
        }
    };
    // The banks take turns, every 60 degrees, on every V12 of them.
    const auto turns = [](const EngineSpec& s) {
        for (int e = 0; e < s.events; ++e) {
            CAPTURE(e);
            const int now = s.event_cylinders[static_cast<std::size_t>(e)][0];
            const int next = s.event_cylinders[static_cast<std::size_t>((e + 1) % s.events)][0];
            CHECK(outlet_group_of(s, now) != outlet_group_of(s, next));
        }
    };
    // The V-1710's right-hand order [S6][S10]: 1L 2R 5L 4R 3L 1R 6L 5R 2L 3R 4L 6R (R from 7).
    const std::vector<int> allison_order{1, 8, 5, 10, 3, 7, 6, 11, 2, 9, 4, 12};
    const EngineSpec allison = spec("allison");
    CHECK(allison.layout == EngineLayout::Vee);
    CHECK(allison.outlets == OutletKind::Stubs);
    CHECK(allison.turbo_mhz == 0);
    fires(allison, allison_order);
    const EngineSpec turbo = spec("allison-turbo");
    fires(turbo, allison_order);
    CHECK(turbo.turbo_mhz > 0);
    CHECK(turbo.afterfire < allison.afterfire);
    // The Jumo 210, 211 and 213A's [S10].
    const std::vector<int> jumo_order{1, 9, 4, 11, 2, 7, 6, 10, 3, 8, 5, 12};
    for (const char* id : {"jumo", "jumo-213"}) {
        CAPTURE(id);
        const EngineSpec s = spec(id);
        CHECK(s.layout == EngineLayout::InvertedVee);
        CHECK(s.outlet_height_mm < 0); // hanging: its stubs below the crank
        fires(s, jumo_order);
        turns(s);
    }
    // The Kestrel's likely the Merlin's; the BMW VI's not found.
    const EngineSpec kestrel = spec("kestrel");
    CHECK(kestrel.event_cylinders == spec("merlin").event_cylinders);
    const EngineSpec bmw6 = spec("bmw6");
    CHECK(bmw6.layout == EngineLayout::Vee);
    CHECK(bmw6.idle_rpm < 400); // the slowest
    for (const EngineSpec& s : {allison, turbo, kestrel, bmw6}) {
        CAPTURE(s.name);
        CHECK(s.cylinders == 12);
        CHECK(s.bank_angle == 60);
        turns(s);
    }
    // The Sabre's pairs [S3], and each pair's two cylinders at one stack: one place on one side.
    const EngineSpec sabre = spec("sabre");
    CHECK(sabre.layout == EngineLayout::H);
    CHECK(sabre.cylinders == 24);
    CHECK(sabre.outlet_count == 6);
    fires(sabre, {1, 9, 5, 12, 3, 8, 6, 10, 2, 7, 4, 11});
    turns(sabre);
    for (int e = 0; e < sabre.events; ++e) {
        CAPTURE(e);
        const auto& two = sabre.event_cylinders[static_cast<std::size_t>(e)];
        const int top = (sabre.place[static_cast<std::size_t>(two[0])] - 1) % 6;
        const int bottom = (sabre.place[static_cast<std::size_t>(two[1])] - 1) % 6;
        CHECK(top + bottom == 5); // (the two crankshafts' cylinders are numbered opposite ways)
        CHECK(outlet_group_of(sabre, two[0]) == outlet_group_of(sabre, two[1]));
    }
}

TEST_CASE("Japan's engine specs fire as their manuals say, their exhausts by their collector rings "
          "or thrust stacks") {
    // design/sound_engines.md, Japan's engines (2026-12-22).
    const auto spec = [](const char* id) {
        const std::optional<std::string> text = shipped(id);
        REQUIRE(text.has_value());
        const EngineSpecParse p = parse_engine_spec(*text, shipped);
        REQUIRE(p.ok());
        return p.spec;
    };
    // A manual's order as these specs number it: the front row from 1, the rear row after it.
    struct Fired {
        char row; // f or r
        int cylinder;
    };
    const auto fires = [](const EngineSpec& s, const std::vector<Fired>& order) {
        const int a_row = s.cylinders / 2;
        CHECK(s.events == static_cast<int>(order.size()));
        for (std::size_t i = 0; i < order.size(); ++i) {
            CAPTURE(i);
            const int number = order[i].cylinder + (order[i].row == 'r' ? a_row : 0);
            CHECK(static_cast<int>(s.event_cylinders[i][0]) == number - 1);
        }
    };
    const auto groups = [](const EngineSpec& s) {
        std::array<int, kMaxOutletGroups> n{};
        for (int c = 0; c < s.cylinders; ++c) {
            ++n[static_cast<std::size_t>(s.outlet_group[static_cast<std::size_t>(c)])];
        }
        return n;
    };
    // The Ha-1b's manual, section 63: a nine, every other cylinder. A collector's two outlets.
    const EngineSpec kotobuki = spec("kotobuki");
    CHECK(kotobuki.layout == EngineLayout::Radial);
    CHECK(kotobuki.cylinders == 9);
    const int nine[] = {1, 3, 5, 7, 9, 2, 4, 6, 8};
    for (std::size_t i = 0; i < std::size(nine); ++i) {
        CHECK(static_cast<int>(kotobuki.event_cylinders[i][0]) == nine[i] - 1);
    }
    CHECK(groups(kotobuki)[kGroupUnder] == 0);
    // The Ha-115's manual (a Sakae's), and the Ha-26's (the Ha-102's line) the same.
    const std::vector<Fired> fourteen{{'r', 3}, {'f', 4}, {'r', 5}, {'f', 6}, {'r', 7},
                                      {'f', 1}, {'r', 2}, {'f', 3}, {'r', 4}, {'f', 5},
                                      {'r', 6}, {'f', 7}, {'r', 1}, {'f', 2}};
    const EngineSpec sakae = spec("sakae");
    CHECK(sakae.cylinders == 14);
    fires(sakae, fourteen);
    CHECK(groups(sakae) == std::array<int, kMaxOutletGroups>{7, 7, 0});
    // The A6M5's: the same engine, its exhausts straight out, on the sides and under.
    const EngineSpec stacks = spec("sakae-stacks");
    fires(stacks, fourteen);
    CHECK(groups(stacks)[kGroupUnder] > 0);
    // The Ha-5's manual, for the Ha-109: the same round, from rear 1.
    std::vector<Fired> from_one(fourteen.begin() + 12, fourteen.end());
    from_one.insert(from_one.end(), fourteen.begin(), fourteen.begin() + 12);
    const EngineSpec ha109 = spec("ha109");
    CHECK(ha109.cylinders == 14);
    fires(ha109, from_one);
    CHECK(groups(ha109)[kGroupUnder] == 0);
    // The captured Ki-84's manual: 4r, 5f, 6r, ...
    const EngineSpec homare = spec("homare");
    CHECK(homare.cylinders == 18);
    fires(homare, {{'r', 4},
                   {'f', 5},
                   {'r', 6},
                   {'f', 7},
                   {'r', 8},
                   {'f', 9},
                   {'r', 1},
                   {'f', 2},
                   {'r', 3},
                   {'f', 4},
                   {'r', 5},
                   {'f', 6},
                   {'r', 7},
                   {'f', 8},
                   {'r', 9},
                   {'f', 1},
                   {'r', 2},
                   {'f', 3}});
    CHECK(groups(homare)[kGroupUnder] > 0);
}

TEST_CASE("Every shipped engine spec has a highcut line of its own, as every engine recipe has "
          "(decided 52)") {
    // So sound.engine_highcut scales each family's top as it does each recipe's (decided 50): a
    // spec with none would cut nothing whatever the key (the format still takes one without, a
    // custom/ file's). Its own line, not only its like's, so each family's cut is set in its file.
    const std::filesystem::path folder =
        std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "engines";
    int read = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        const std::string id = entry.path().stem().string();
        CAPTURE(id);
        const std::optional<std::string> text = shipped(id);
        REQUIRE(text.has_value());
        bool own = false;
        std::istringstream lines(*text);
        for (std::string line; std::getline(lines, line);) {
            std::istringstream words(line.substr(0, line.find('#')));
            std::string key;
            own = own || (words >> key && key == "highcut");
        }
        CHECK(own);
        const EngineSpecParse p = parse_engine_spec(*text, shipped);
        REQUIRE(p.ok());
        CHECK(p.spec.highcut_mhz >= 4'000'000); // a cut, never a muffle (as the recipes')
        CHECK(p.spec.highcut_mhz <= 20'000'000);
        ++read;
    }
    CHECK(read >= 18);
}
