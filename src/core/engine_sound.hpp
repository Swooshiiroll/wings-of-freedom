#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "core/engine_model.hpp"
#include "core/fit_data.hpp"
#include "core/planes.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_space.hpp"
#include "core/synth.hpp"
#include "core/upgrades.hpp"

namespace wof {

struct Fit; // core/world.hpp

// Which engine every plane and engine fit sounds with (#407, for S2 #211; design/sound_engines.md).
// One recipe per real engine family, assets/sound/engine-<family id>.txt, written at full throttle
// at the family's reference rpm (its `rpm` line); each engine plays it a little higher or lower by
// its own rated rpm, under its own prop's beat, and a twin's two engines a little apart (owner,
// 2026-12-19). A pure table of its own, kept beside core/fit_data's engine ladders (not read from
// them) and tested against them: every plane and every engine step has its entry and nothing else
// does, and each entry is its ladder step's engine (a step that names an engine names the entry's;
// a boost, fuel or prop step repeats an earlier step's engine).

enum class EngineFamily : std::uint8_t {
    Kestrel,
    Merlin, // single-stage
    Merlin2Stage,
    Mercury,
    Hercules,
    Sabre,
    BmwVI,
    Jumo, // 210 and 211
    Jumo213,
    Db60x,
    Bmw801,
    Allison,
    AllisonTurbo,
    Wasp,
    TwinWasp,
    DoubleWasp,
    DoubleWaspTurbo,
    Cyclone,
    // Japan's (2026-12-22).
    Kotobuki, // and the Ha-1
    Sakae,    // and the Ha-25, with a collector ring; the Ha-102 too
    SakaeStacks,
    Ha109,
    Homare, // the Ha-45
    Jet,
};
inline constexpr int kEngineFamilies = 24;

// Its id, the recipe's name after "engine-": "merlin-2stage".
[[nodiscard]] const char* family_id(EngineFamily f) noexcept;
// Its recipe's name: "engine-merlin-2stage".
[[nodiscard]] std::string family_recipe(EngineFamily f);
// As the sound board shows it: "MERLIN TWO-STAGE".
[[nodiscard]] const char* family_name(EngineFamily f) noexcept;
// The family a recipe's name is ("engine-merlin-2stage"); false for any other (engine-default, a
// gun).
bool family_of_recipe(std::string_view recipe, EngineFamily& out) noexcept;
// What a family with no recipe yet plays.
inline constexpr std::string_view kDefaultEngineRecipe = "engine-default";

// One engine as its sound needs it.
struct EngineSound {
    // The real engine: "MERLIN 66". A boost or prop step's is the engine it's fitted to.
    const char* engine = "";
    EngineFamily family = EngineFamily::Merlin;
    int rpm = 0;    // its rated rpm (take-off or combat); 0: none, played as written (the jet)
    int blades = 0; // its prop's blades; 0: no prop (the jet)
    // The prop's turns for each crank turn, in ten-thousandths: 0.477:1 is 4770, direct drive
    // 10000.
    int reduction = 0;
    int engines = 1; // the plane's (PlaneType::engines), set by the resolver
    // The prop's diameter, mm (#419, decided 9: a hidden figure, never an in-game stat): its plane
    // doc's where it gives one for this prop, else a typical one for its blades (typical_prop_mm);
    // 0 with no prop. The engine model's prop tips (core/engine_model.hpp).
    int prop_mm = 0;
    // Flame-damping shrouds over its exhausts (the Mosquito's, decided 44): the engine model plays
    // its family's `shroud` muffle on them. A plane's, not its family's.
    bool shroud = false;

    friend constexpr bool operator==(const EngineSound& a, const EngineSound& b) noexcept {
        return std::string_view(a.engine) == std::string_view(b.engine) && a.family == b.family &&
               a.rpm == b.rpm && a.blades == b.blades && a.reduction == b.reduction &&
               a.engines == b.engines && a.prop_mm == b.prop_mm && a.shroud == b.shroud;
    }
};

// A typical prop's diameter for its blades, mm, for a plane whose doc gives none (decided 9; start
// values, set by ear): two blades 3.0 m, three 3.28 m, four 3.4 m. 0 for none.
[[nodiscard]] constexpr int typical_prop_mm(int blades) noexcept {
    return blades <= 0 ? 0 : blades == 2 ? 3000 : blades == 3 ? 3280 : 3400;
}

// The engine model's row for an engine (core/engine_model.hpp, EngineRow): its rated rpm, prop and
// shrouds.
[[nodiscard]] EngineRow engine_row(const EngineSound& e) noexcept;

// The table: each plane's engine as built (step 0, its engine ladder's first step where it has
// one) and each step of its engine ladder (core/fit_data.hpp, FitPart::Engine).
struct EngineEntry {
    PlaneId plane = PlaneId::P26A;
    int step = 0;
    EngineSound sound;
};
[[nodiscard]] std::span<const EngineEntry> engine_entries() noexcept;
// A plane's step's entry; nullptr if the table has none.
[[nodiscard]] const EngineEntry* engine_entry(PlaneId plane, int step) noexcept;

// The engine a plane sounds with as fitted: its engine step's (Outfit::at(FitPart::Engine)), or as
// built for a step the table hasn't; with the plane's number of engines.
[[nodiscard]] EngineSound engine_sound(PlaneId plane, const Outfit& outfit) noexcept;
[[nodiscard]] EngineSound engine_sound(const Fit& fit) noexcept;

// The prop's blade-pass at the rated rpm, milli-Hz: rpm / 60 x the reduction x the blades (0 with
// no prop).
[[nodiscard]] std::int32_t blade_pass_mhz(const EngineSound& e) noexcept;
// The engine's rated rpm over the recipe's (recipe_rpm), Q16; kUnity for an engine with none.
[[nodiscard]] std::int32_t rpm_factor(const EngineSound& e, const Recipe& recipe) noexcept;
// The high-cut scale as the synth takes it (EngineTune::highcut, Q16): SoundParams::engine_highcut
// (1: each recipe's `highcut` as written), kept within an eighth to eight times.
[[nodiscard]] std::int32_t highcut_q16(float scale) noexcept;
// How `recipe` plays for this engine (core/synth.hpp, EngineTune): its rpm factor, its prop's
// beat, a twin's two engines `detune` apart (a share, SoundParams::twin_detune), and its recipe's
// high-cut times `highcut` (SoundParams::engine_highcut).
[[nodiscard]] EngineTune engine_tune(const EngineSound& e, const Recipe& recipe, float detune,
                                     float highcut = 1.0f) noexcept;

// Each plane's cockpit as it was built (Sound Mode, owner 2026-12-19, #407;
// design/sound_engines.md, Each plane's cockpit): an open cockpit behind a windscreen, or a closed
// canopy; a bomber's is its pilot's place. In SIMULATION the outside is heard through it
// (core/sound_space.hpp, cockpit_muffle). A table of its own beside the engines', with a test that
// every plane has its row, once.
struct CockpitEntry {
    PlaneId plane = PlaneId::P26A;
    Cockpit cockpit = Cockpit::Closed;
};
[[nodiscard]] std::span<const CockpitEntry> cockpit_entries() noexcept;
// A plane's cockpit; a closed canopy for one the table hasn't (none: the test sees to it).
[[nodiscard]] Cockpit cockpit_of(PlaneId plane) noexcept;
// As the sound board shows it: "OPEN COCKPIT", "CLOSED CANOPY".
[[nodiscard]] const char* cockpit_name(Cockpit c) noexcept;

} // namespace wof
