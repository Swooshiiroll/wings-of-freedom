#include "core/engine_sound.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include "core/fit_data.hpp"
#include "core/planes.hpp"
#include "core/sound_recipe.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("Every plane has its engine as built in the engine sound table") {
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        const std::string model(model_name(plane));
        CAPTURE(model);
        const EngineEntry* e = engine_entry(plane, 0);
        REQUIRE(e != nullptr);
        CHECK(std::string(e->sound.engine).size() > 0);
        const bool jet = e->sound.family == EngineFamily::Jet;
        // A piston has its rated rpm and its prop; the jet neither.
        CHECK((e->sound.rpm > 0) == !jet);
        CHECK((e->sound.blades > 0) == !jet);
        CHECK((e->sound.reduction > 0) == !jet);
        if (!jet) {
            CHECK(e->sound.rpm >= 1500);
            CHECK(e->sound.rpm <= 4000);
            CHECK(e->sound.blades >= 2);
            CHECK(e->sound.blades <= 4);
            CHECK(e->sound.reduction >= 2500); // the Sabre's 0.274 is the most geared
            CHECK(e->sound.reduction <= 10000);
        }
    }
}

TEST_CASE("Every engine fit has its entry, and the table has nothing else") {
    std::set<std::pair<int, int>> steps;
    for (const LadderStep& s : all_fits()) {
        if (s.part != part_index(FitPart::Engine)) {
            continue;
        }
        const std::string model(model_name(s.plane));
        CAPTURE(model);
        CAPTURE(s.name);
        steps.insert({static_cast<int>(s.plane), s.step});
        CHECK(engine_entry(s.plane, s.step) != nullptr);
    }
    // Each plane's step 0 is in it too, ladder or not.
    for (int i = 0; i < kPlaneTypes; ++i) {
        steps.insert({i, 0});
    }
    std::set<std::pair<int, int>> table;
    for (const EngineEntry& e : engine_entries()) {
        const std::string model(model_name(e.plane));
        CAPTURE(model);
        CAPTURE(e.step);
        CHECK(table.insert({static_cast<int>(e.plane), e.step}).second); // once each
        CHECK(steps.count({static_cast<int>(e.plane), e.step}) == 1);    // none unused
        CHECK(e.sound.engines == 1); // the resolver sets it, from the plane
    }
    CHECK(table == steps);
}

TEST_CASE("Every plane has its cockpit, once, as it was built (Sound Mode)") {
    std::set<int> seen;
    for (const CockpitEntry& c : cockpit_entries()) {
        const std::string model(model_name(c.plane));
        CAPTURE(model);
        CHECK(seen.insert(static_cast<int>(c.plane)).second); // once each
        CHECK(cockpit_of(c.plane) == c.cockpit);
    }
    CHECK(seen.size() == static_cast<std::size_t>(kPlaneTypes)); // every plane
    // The researched ones (design/sound_engines.md, Each plane's cockpit): the open cockpits are
    // the biplanes but the Gladiator (the RAF's first fighter with an enclosed cockpit), the P-26A,
    // and the B-6A, Heyford and Do 23G's pilots; every other plane has a closed canopy. The A2N3's
    // is design/planes/a2n.md's.
    const std::set<PlaneId> open{PlaneId::P12E,  PlaneId::P26A,      PlaneId::B6A,
                                 PlaneId::He51B, PlaneId::Ar65E,     PlaneId::Do23G,
                                 PlaneId::Fury1, PlaneId::Gauntlet2, PlaneId::Heyford,
                                 PlaneId::A2N3,  PlaneId::Ki10,      PlaneId::A5M4};
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        const std::string model(model_name(plane));
        CAPTURE(model);
        CHECK((cockpit_of(plane) == Cockpit::Open) == (open.count(plane) == 1));
    }
    CHECK(cockpit_of(PlaneId::Gladiator1) == Cockpit::Closed);
    CHECK(std::string(cockpit_name(Cockpit::Open)) == "OPEN COCKPIT");
    CHECK(std::string(cockpit_name(Cockpit::Closed)) == "CLOSED CANOPY");
}

TEST_CASE("Each row is its ladder step's engine, so a step reordered or changing engine fails") {
    // A fit's name as the fitting screen shows it, a twin's "2 x " left off.
    const auto fit_of = [](const LadderStep& s) {
        std::string_view name = s.name;
        if (name.starts_with("2 x ")) {
            name.remove_prefix(4);
        }
        return name;
    };
    // Whether a fit names `engine` in its first words: "DB 601N WITH GM-1" and "BMW 801D-2, 1.42
    // ATA" do DB 601N's and BMW 801D-2's; "DB 601AA" doesn't name the DB 601A, nor "R-2800-10W" the
    // R-2800-10.
    const auto names = [](std::string_view fit, std::string_view engine) {
        return fit.starts_with(engine) && (fit.size() == engine.size() ||
                                           fit[engine.size()] == ' ' || fit[engine.size()] == ',');
    };
    int checked = 0;
    for (const EngineEntry& e : engine_entries()) {
        const std::string model(model_name(e.plane));
        CAPTURE(model);
        CAPTURE(e.step);
        CAPTURE(e.sound.engine);
        const LadderStep* step = find_step(e.plane, FitPart::Engine, e.step);
        if (step == nullptr) {
            // A plane with no engine ladder (the bombers, the jet): its as-built row alone.
            CHECK(e.step == 0);
            CHECK(researched_steps(e.plane, FitPart::Engine) == 0);
            continue;
        }
        ++checked;
        const std::string_view fit = fit_of(*step);
        CAPTURE(step->name);
        if (names(fit, e.sound.engine)) {
            continue; // the step names this row's engine
        }
        // Otherwise it's a boost, fuel or prop step (owner, 2026-12-19): it names no engine at
        // all...
        bool names_one = false;
        for (const EngineEntry& any : engine_entries()) {
            names_one = names_one || fit.find(any.sound.engine) != std::string_view::npos;
        }
        CHECK_FALSE(names_one);
        // ...and repeats the engine of an earlier step that names it: its figures, but a prop
        // step's own blades.
        bool repeats = false;
        for (const EngineEntry& o : engine_entries()) {
            const LadderStep* before = find_step(o.plane, FitPart::Engine, o.step);
            repeats = repeats || (o.plane == e.plane && o.step < e.step && before != nullptr &&
                                  names(fit_of(*before), e.sound.engine) &&
                                  std::string_view(o.sound.engine) == e.sound.engine &&
                                  o.sound.family == e.sound.family && o.sound.rpm == e.sound.rpm &&
                                  o.sound.reduction == e.sound.reduction);
        }
        CHECK(repeats);
    }
    // Every engine step was looked at.
    const std::span<const LadderStep> fits = all_fits();
    CHECK(checked == std::count_if(fits.begin(), fits.end(), [](const LadderStep& s) {
              return s.part == part_index(FitPart::Engine);
          }));
}

TEST_CASE("Every engine family has its recipe in assets/sound, and every engine recipe a family") {
    const std::filesystem::path dir = std::filesystem::path(WOF_ASSETS_DIR) / "sound";
    std::set<int> used;
    for (const EngineEntry& e : engine_entries()) {
        used.insert(static_cast<int>(e.sound.family));
    }
    for (int i = 0; i < kEngineFamilies; ++i) {
        const auto f = static_cast<EngineFamily>(i);
        const std::string id(family_id(f));
        CAPTURE(id);
        CHECK(used.count(i) == 1); // every family is some engine's
        CHECK(std::filesystem::exists(dir / (family_recipe(f) + ".txt")));
        EngineFamily back = EngineFamily::Jet;
        REQUIRE(family_of_recipe(family_recipe(f), back));
        CHECK(back == f);
        CHECK(std::string(family_name(f)).size() > 0);
    }
    for (const auto& file : std::filesystem::directory_iterator(dir)) {
        const std::string name = file.path().stem().string();
        if (file.path().extension() != ".txt" || !name.starts_with("engine-") ||
            name == kDefaultEngineRecipe) {
            continue;
        }
        CAPTURE(name);
        EngineFamily f = EngineFamily::Jet;
        CHECK(family_of_recipe(name, f));
    }
    EngineFamily none = EngineFamily::Jet;
    CHECK_FALSE(family_of_recipe("engine-default", none));
    CHECK_FALSE(family_of_recipe("gun-browning", none));
    CHECK_FALSE(family_of_recipe("merlin", none));
}

TEST_CASE("The owner's splits: each fit step sounds as its own real engine") {
    const auto fam = [](PlaneId p, int step) { return engine_entry(p, step)->sound.family; };
    // The Merlin in two: single-stage and two-stage.
    CHECK(fam(PlaneId::Hurricane1, 0) == EngineFamily::Merlin);
    CHECK(fam(PlaneId::Spitfire5b, 0) == EngineFamily::Merlin);
    CHECK(fam(PlaneId::Spitfire9, 0) == EngineFamily::Merlin2Stage);
    CHECK(fam(PlaneId::P51B, 0) == EngineFamily::Merlin2Stage);
    CHECK(fam(PlaneId::P51D, 0) == EngineFamily::Merlin2Stage);
    // The P-40E's V-1650-1 is single-stage; from step 2 it's an Allison again.
    CHECK(fam(PlaneId::P40E, 0) == EngineFamily::Allison);
    CHECK(fam(PlaneId::P40E, 1) == EngineFamily::Merlin);
    CHECK(fam(PlaneId::P40E, 2) == EngineFamily::Allison);
    // The Mosquito's Merlin 25, its MERLIN 72, then its Merlin 25 at +25 lb.
    CHECK(fam(PlaneId::Mosquito6, 0) == EngineFamily::Merlin);
    CHECK(fam(PlaneId::Mosquito6, 1) == EngineFamily::Merlin2Stage);
    CHECK(fam(PlaneId::Mosquito6, 2) == EngineFamily::Merlin);
    // The Jumo 213 its own; the Bf 109B and Ju 87 the 210/211.
    CHECK(fam(PlaneId::Fw190D9, 0) == EngineFamily::Jumo213);
    CHECK(fam(PlaneId::Bf109B, 0) == EngineFamily::Jumo);
    CHECK(fam(PlaneId::Ju87D, 0) == EngineFamily::Jumo);
    CHECK(fam(PlaneId::Bf109B, 1) == EngineFamily::Kestrel);
    // The turbos.
    CHECK(fam(PlaneId::P38F, 0) == EngineFamily::AllisonTurbo);
    CHECK(fam(PlaneId::P36A, 1) == EngineFamily::AllisonTurbo);
    CHECK(fam(PlaneId::P47D, 0) == EngineFamily::DoubleWaspTurbo);
    CHECK(fam(PlaneId::P47D, 3) == EngineFamily::DoubleWaspTurbo);
    CHECK(fam(PlaneId::F6F3, 0) == EngineFamily::DoubleWasp);
    // The Fw 190A-3's DB 603A trial.
    CHECK(fam(PlaneId::Fw190A3, 2) == EngineFamily::Db60x);
    // Its step 1, cleared to 1.42 ata, at its take-off and emergency 2,700 rpm against step 0's
    // de-rated 2,450 (owner, 2026-12-19).
    CHECK(engine_entry(PlaneId::Fw190A3, 0)->sound.rpm == 2450);
    CHECK(engine_entry(PlaneId::Fw190A3, 1)->sound.rpm == 2700);
    CHECK(fam(PlaneId::F22A, 0) == EngineFamily::Jet);
}

TEST_CASE("Japan's fighters each sound as their own real engine") {
    // design/sound_engines.md, Japan's engines (2026-12-22): the ratings, gears and props from the
    // engines' and planes' manuals and data sheets named there.
    struct Row {
        PlaneId plane;
        const char* engine;
        EngineFamily family;
        int rpm, blades;
        double firing_hz; // its cylinders' firings a second at its rated rpm
        double blade_hz;  // its prop's blade-pass
        int cylinders;
    };
    const Row rows[] = {
        {PlaneId::A2N3, "KOTOBUKI 2", EngineFamily::Kotobuki, 2300, 2, 172.5, 76.67, 9},
        {PlaneId::Ki10, "HA-9-II", EngineFamily::BmwVI, 2000, 3, 200.0, 100.0, 12},
        {PlaneId::A5M4, "KOTOBUKI 41", EngineFamily::Kotobuki, 2600, 3, 195.0, 89.38, 9},
        {PlaneId::Ki27b, "HA-1B", EngineFamily::Kotobuki, 2600, 2, 195.0, 59.58, 9},
        {PlaneId::A6M2, "SAKAE 12", EngineFamily::Sakae, 2550, 3, 297.5, 87.66, 14},
        {PlaneId::Ki43, "HA-25", EngineFamily::Sakae, 2700, 2, 315.0, 61.88, 14},
        {PlaneId::Ki44, "HA-109", EngineFamily::Ha109, 2650, 3, 309.17, 91.09, 14},
        {PlaneId::Ki45, "HA-102", EngineFamily::Sakae, 2700, 3, 315.0, 92.81, 14},
        {PlaneId::Ki61, "HA-40", EngineFamily::Db60x, 2500, 3, 250.0, 80.63, 12},
        {PlaneId::A6M5, "SAKAE 21", EngineFamily::SakaeStacks, 2750, 3, 320.83, 80.2, 14},
        {PlaneId::Ki84, "HA-45-21", EngineFamily::Homare, 2900, 4, 435.0, 96.67, 18},
        {PlaneId::N1K2, "HOMARE 21", EngineFamily::Homare, 2900, 4, 435.0, 96.67, 18},
    };
    for (const Row& r : rows) {
        const std::string model(model_name(r.plane));
        CAPTURE(model);
        const EngineSound s = engine_sound(r.plane, Outfit{});
        CHECK(std::string(s.engine) == r.engine);
        CHECK(s.family == r.family);
        CHECK(s.rpm == r.rpm);
        CHECK(s.blades == r.blades);
        CHECK(s.rpm / 60.0 * r.cylinders / 2.0 == doctest::Approx(r.firing_hz).epsilon(0.001));
        CHECK(blade_pass_mhz(s) / 1000.0 == doctest::Approx(r.blade_hz).epsilon(0.001));
        // No prop's tips past the speed of sound standing still (340 m/s).
        const double tip = 3.14159265 * s.prop_mm / 1000.0 * s.rpm * s.reduction / 10000.0 / 60.0;
        CHECK(tip < 340.0);
        CHECK(s.engines == (r.plane == PlaneId::Ki45 ? 2 : 1));
    }
    // Planes on one engine family still differ: by rpm, or by their prop's beat.
    CHECK(blade_pass_mhz(engine_sound(PlaneId::A5M4, Outfit{})) !=
          blade_pass_mhz(engine_sound(PlaneId::Ki27b, Outfit{})));
    CHECK(engine_sound(PlaneId::Ki84, Outfit{}).prop_mm <
          engine_sound(PlaneId::N1K2, Outfit{}).prop_mm);
}

TEST_CASE("The resolver reads the fitted engine step, with the plane's engines") {
    const Fit as_built{PlaneId::Spitfire9, Outfit{}};
    const EngineSound a = engine_sound(as_built);
    CHECK(std::string(a.engine) == "MERLIN 61");
    CHECK(a.engines == 1);

    const Fit merlin66{PlaneId::Spitfire9, outfit_with(FitPart::Engine, 1)};
    CHECK(std::string(engine_sound(merlin66).engine) == "MERLIN 66");
    // Another part's fit leaves the engine as it is.
    const Fit guns{PlaneId::Spitfire9, outfit_with(FitPart::Guns, 1)};
    CHECK(engine_sound(guns) == a);

    // A twin's engine count is the plane's.
    const EngineSound mossie = engine_sound(PlaneId::Mosquito6, outfit_with(FitPart::Engine, 1));
    CHECK(mossie.family == EngineFamily::Merlin2Stage);
    CHECK(mossie.engines == 2);
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        const std::string model(model_name(plane));
        CAPTURE(model);
        CHECK(engine_sound(plane, Outfit{}).engines == std::max(1, plane_type(plane).engines));
    }
    // A step the table hasn't (none past a ladder's end): as built.
    CHECK(engine_sound(PlaneId::P26A, outfit_with(FitPart::Engine, 9)) ==
          engine_sound(PlaneId::P26A, Outfit{}));
}

TEST_CASE("A same-engine boost repeats its engine; a prop fit changes only the blades") {
    const auto& boost = engine_entry(PlaneId::Hurricane2c, 1)->sound;
    CHECK(boost == engine_entry(PlaneId::Hurricane2c, 0)->sound);
    const auto& three = engine_entry(PlaneId::Gauntlet2, 1)->sound;
    const auto& two = engine_entry(PlaneId::Gauntlet2, 0)->sound;
    CHECK(two.blades == 2);
    CHECK(three.blades == 3);
    CHECK(std::string(three.engine) == two.engine);
    CHECK(three.rpm == two.rpm);
    CHECK(three.reduction == two.reduction);
    // So the blade-pass goes up by half (to the milli-Hz, as each is rounded).
    CHECK(std::abs(blade_pass_mhz(three) * 2 - blade_pass_mhz(two) * 3) <= 3);
}

TEST_CASE("Every row with a prop has its diameter; only the Mosquito's are shrouded") {
    // #419, decided 9: a hidden figure, its plane doc's where it gives one, else a typical one for
    // its blades; decided 44: the Mosquito's flame-damping shrouds, a plane's.
    for (const EngineEntry& x : engine_entries()) {
        CAPTURE(model_name(x.plane));
        CAPTURE(x.step);
        if (x.sound.blades > 0) {
            CHECK(x.sound.prop_mm >= 2'500);
            CHECK(x.sound.prop_mm <= 4'500);
        } else {
            CHECK(x.sound.prop_mm == 0); // the jet
        }
        CHECK(x.sound.shroud == (x.plane == PlaneId::Mosquito6));
        // Its model row.
        const EngineRow row = engine_row(x.sound);
        CHECK(row.rated_rpm == x.sound.rpm);
        CHECK(row.blades == x.sound.blades);
        CHECK(row.reduction == x.sound.reduction);
        CHECK(row.prop_mm == x.sound.prop_mm);
        CHECK(row.shroud == x.sound.shroud);
    }
    // From the plane docs: the Spitfire IX's Rotol 10 ft 9 in, the Fw 190A-8's VDM 3.3 m, the
    // P-47D's Curtiss 12 ft 2 in and then its 13 ft paddle blades, the Mosquito's 12 ft.
    CHECK(engine_entry(PlaneId::Spitfire9, 1)->sound.prop_mm == 3'277);
    CHECK(engine_entry(PlaneId::Fw190A8, 0)->sound.prop_mm == 3'300);
    CHECK(engine_entry(PlaneId::P47D, 0)->sound.prop_mm == 3'708);
    CHECK(engine_entry(PlaneId::P47D, 1)->sound.prop_mm == 3'962);
    CHECK(engine_entry(PlaneId::Mosquito6, 0)->sound.prop_mm == 3'658);
    // Typical where the doc gives none: the Spitfire I's three blades.
    CHECK(engine_entry(PlaneId::Spitfire1, 0)->sound.prop_mm == typical_prop_mm(3));
    CHECK(typical_prop_mm(0) == 0);
    CHECK(typical_prop_mm(2) < typical_prop_mm(3));
    CHECK(typical_prop_mm(3) < typical_prop_mm(4));
}

TEST_CASE("An engine plays its recipe by its rated rpm, under its own prop's beat") {
    // A Merlin III: 3,000 rpm, 0.477:1, 3 blades: 3000 / 60 x 0.477 x 3 = 71.55 Hz.
    const EngineSound merlin = engine_entry(PlaneId::Hurricane1, 0)->sound;
    CHECK(blade_pass_mhz(merlin) == 71'550);
    Recipe r;
    r.rpm = 3000;
    CHECK(rpm_factor(merlin, r) == kUnity);
    r.rpm = 2400;
    CHECK(rpm_factor(merlin, r) == kUnity * 5 / 4);
    r.rpm = 0; // no rpm line: 3,000
    CHECK(rpm_factor(merlin, r) == kUnity);
    // A Sabre at 3,700 on a 4,000 recipe.
    const EngineSound sabre = engine_entry(PlaneId::Typhoon1b, 0)->sound;
    r.rpm = 4000;
    CHECK(rpm_factor(sabre, r) == (3700 * kUnity + 2000) / 4000);

    const EngineTune one = engine_tune(merlin, r, 0.004f);
    CHECK(one.engines == 1);
    CHECK(one.detune == 0); // one engine: nothing to beat with
    CHECK(one.prop_mhz == 71'550);

    EngineSound twin = merlin;
    twin.engines = 2;
    const EngineTune two = engine_tune(twin, r, 0.004f);
    CHECK(two.engines == 2);
    CHECK(two.detune == 262); // 0.004 in Q16

    // The jet: as written, no prop.
    const EngineSound jet = engine_entry(PlaneId::F22A, 0)->sound;
    const EngineTune j = engine_tune(jet, r, 0.004f);
    CHECK(j.rpm_factor == kUnity);
    CHECK(j.prop_mhz == 0);

    // The high-cut's scale (sound.engine_highcut): 1, the recipe's own, unless the tuning moves it.
    CHECK(one.highcut == kUnity);
    CHECK(engine_tune(merlin, r, 0.004f, 0.5f).highcut == kUnity / 2);
    CHECK(engine_tune(twin, r, 0.004f, 2.0f).highcut == kUnity * 2);
    CHECK(engine_tune(merlin, r, 0.004f, 50.0f).highcut == kMaxHighcutScale);
}

TEST_CASE("Every engine recipe has its own high-cut, the scratchiest cut hardest; no other sound "
          "has one") {
    // Owner, 2026-12-19: "Engines like the BMW801 have a lot of scratchy noise at the high end."
    // Each cut was set where its top above 8 kHz sat about 32 dB under the whole at full throttle,
    // measured on the recipes as they were then (design/sound_engines.md, The high-cut). The warm
    // rework (2026-12-20) has since darkened every recipe and kept the cuts as they were.
    const std::filesystem::path dir = std::filesystem::path(WOF_ASSETS_DIR) / "sound";
    const auto read = [&dir](const std::string& name) {
        std::ifstream in(dir / (name + ".txt"), std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        return parse_recipe(s.str()).recipe;
    };
    int engines = 0;
    for (const auto& file : std::filesystem::directory_iterator(dir)) {
        if (file.path().extension() != ".txt") {
            continue;
        }
        const std::string name = file.path().stem().string();
        CAPTURE(name);
        const Recipe r = read(name);
        if (name.starts_with("engine-")) {
            CHECK(r.highcut >= 4'000'000); // a cut, never a muffle: the body stays
            CHECK(r.highcut <= kMaxCutoffMhz);
            ++engines;
        } else {
            CHECK(r.highcut == 0); // guns, blasts, the test sounds: as they were
        }
    }
    CHECK(engines == kEngineFamilies + 1);
    // The BMW 801, the one the owner named and the brightest bark when the cuts were set, is cut
    // hardest; the ones that were clean then are barely touched.
    const std::int32_t bmw801 = read("engine-bmw801").highcut;
    CHECK(bmw801 == 5'500'000);
    for (int i = 0; i < kEngineFamilies; ++i) {
        const auto f = static_cast<EngineFamily>(i);
        if (f == EngineFamily::Bmw801) {
            continue;
        }
        const std::string name = family_recipe(f);
        CAPTURE(name);
        CHECK(read(name).highcut > bmw801);
    }
    for (const char* clean : {"engine-mercury", "engine-hercules", "engine-bmw6"}) {
        CAPTURE(clean);
        CHECK(read(clean).highcut >= 16'000'000);
    }
}
