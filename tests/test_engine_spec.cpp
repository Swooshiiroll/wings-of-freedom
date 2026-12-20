#include "core/engine_spec.hpp"

#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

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
    one_mistake("like merlin-66", "like comes first");
    one_mistake("valves 0.3", "isn't built yet");
    one_mistake("fan 12 1.72", "isn't built yet");
    one_mistake("cockpit 1", "step 3");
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
    const EngineSpecParse hp = parse_engine_spec(h + "outlets stubs 12 side spacing 0.1 from 0.5 "
                                                     "height 0\n");
    CHECK(hp.spec.events == 12);
    CHECK(hp.spec.event_cylinders[0][1] >= 0);
    // ... but its outlets come with its step.
    CHECK(mistakes(h + "outlets stubs 12 side spacing 0.1 from 0.5 height 0\n").find("(6, 7)") !=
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
    // A new layout needs its order again; a new order drops the trims.
    CHECK(mistakes("like base\nlayout vee 8 90\n", source).find("its order given again") !=
          std::string::npos);
    const EngineSpecParse reordered =
        parse_engine_spec("like base\norder 1 12 4 9 2 11 6 7 3 10 5 8\n", source);
    REQUIRE(reordered.ok());
    CHECK(reordered.spec.trim_cdb[1] == 0);
}

TEST_CASE("The shipped Merlin specs read cleanly, the III through its like") {
    for (const char* variant : {"merlin-66", "merlin-iii"}) {
        CAPTURE(variant);
        const std::optional<std::string> text = shipped(variant);
        REQUIRE(text.has_value());
        const EngineSpecParse p = parse_engine_spec(*text, shipped);
        INFO(mistakes(*text, shipped));
        REQUIRE(p.ok());
        CHECK(p.spec.cylinders == 12);
        CHECK(p.spec.events == 12);
        // No whine on either Merlin (decided 17, 24).
        CHECK(p.spec.vanes[0] == 0);
    }
    const EngineSpecParse iii = parse_engine_spec(*shipped("merlin-iii"), shipped);
    CHECK(iii.spec.name == "MERLIN III");
    CHECK(iii.spec.stages == 1);
    CHECK(iii.spec.outlets == OutletKind::Pairs); // its likely triple ejectors (decided 22)
    const EngineSpecParse m66 = parse_engine_spec(*shipped("merlin-66"), shipped);
    CHECK(m66.spec.name == "MERLIN 66");
    CHECK(m66.spec.stages == 2);
    CHECK(m66.spec.outlets == OutletKind::Stubs);
}
