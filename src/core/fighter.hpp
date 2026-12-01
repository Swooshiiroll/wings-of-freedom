#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/planes.hpp"

namespace wof {

// A point in a plane's own frame, in u: x toward the right wingtip, y forward (the nose), z up.
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Rgb8 {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    friend constexpr bool operator==(Rgb8, Rgb8) = default;
};

// A shape painted on upper faces (camouflage, panel lines): a convex outline of four points in the
// model's (x, y), in u, going round either way.
struct Patch {
    std::array<std::array<float, 2>, 4> at{};
    Rgb8 colour{};
};

// One solid block of a model: a six-sided shape given by its 8 corners. Corners 0-3 are one end
// (x0y0, x1y0, x1y1, x0y1 going round), 4-7 the other end in the same order, so boxes, tapers and
// skews are all the same thing.
struct Block {
    std::array<Vec3, 8> corners{};
    Rgb8 colour{};
    Part part = Part::Fuselage;
    // Painted on its upper faces, later patches over earlier ones.
    std::span<const Patch> paint{};
    float scale = 1.0f;  // how much scaled_model has grown it: the patches are in unscaled u
    bool detail = false; // only for looks: left off the dashboard's damage wireframe
};

// An upright box.
[[nodiscard]] Block box(float x0, float x1, float y0, float y1, float z0, float z1, Rgb8 colour,
                        Part part) noexcept;

// The placeholder fighter (design/flight.md, Look), a blocky original model in the shape of the
// Boeing P-26 "Peashooter": low wing with a little dihedral, a big round radial cowling, wheel
// spats under the wings, an open cockpit with a headrest. Olive drab fuselage, yellow wings and
// tail, no markings. About 22 u across and 18 u long. Real art replaces it in v0.3.
[[nodiscard]] std::vector<Block> fighter_model();

// The Heinkel He 51 (design/planes.md): a blocky original biplane model. Long pointed nose (an
// inline engine) with a radiator underneath, upper and lower wings with struts, open cockpit and
// fixed landing gear, all in pre-war light grey. About 28 u across and 22 u long.
[[nodiscard]] std::vector<Block> he51_model();

// The other fighters of the aircraft tree (design/aircraft_tree.md), blocky original models in
// pre-war colours with no markings: the P-12E and Ar 65 biplanes, the P-36A and Bf 109B
// monoplanes.
[[nodiscard]] std::vector<Block> p12_model();
[[nodiscard]] std::vector<Block> ar65_model();
[[nodiscard]] std::vector<Block> p36_model();
[[nodiscard]] std::vector<Block> bf109_model();

// The Lockheed Martin F-22A (the secret plane): clipped diamond wings, a chined nose, slanted
// intakes, a gold bubble canopy, twin fins canted outward, big tailplanes past two flat nozzles,
// and its two-tone greys painted in angles. About 34 u across and 49 u long.
[[nodiscard]] std::vector<Block> f22_model();

// The bombers (design/flight.md, Bombers), twin-engined and about twice a fighter across: the B-6A
// biplane, the Do 23G with its spatted gear, the B-10B and the He 111B with its rounded wings.
[[nodiscard]] std::vector<Block> b6_model();
[[nodiscard]] std::vector<Block> do23_model();
[[nodiscard]] std::vector<Block> b10_model();
[[nodiscard]] std::vector<Block> he111_model();

// A model's sprite cell, in fighter cells: bombers need twice the width.
[[nodiscard]] constexpr int model_cells(ModelId id) noexcept {
    return id == ModelId::B6 || id == ModelId::Do23 || id == ModelId::B10 || id == ModelId::He111 ||
                   id == ModelId::F22
               ? 2
               : 1;
}

// A plane's model by its id (core/planes.hpp).
[[nodiscard]] std::vector<Block> plane_model(ModelId id);

// A model made `s` times as big, every corner scaled about its origin: the sprite baker draws the
// plane sizes of design/planes.md (Height) from it.
[[nodiscard]] std::vector<Block> scaled_model(std::vector<Block> model, float s);

// The colour of the propeller spinner, the nose's very front (tests find the nose by it).
inline constexpr Rgb8 kSpinnerColour{196, 60, 44};

} // namespace wof
