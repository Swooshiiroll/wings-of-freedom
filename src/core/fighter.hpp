#pragma once

#include <array>
#include <cstdint>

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

// One solid block of a model: a six-sided shape given by its 8 corners. Corners 0-3 are one end
// (x0y0, x1y0, x1y1, x0y1 going round), 4-7 the other end in the same order, so boxes, tapers and
// skews are all the same thing.
struct Block {
    std::array<Vec3, 8> corners{};
    Rgb8 colour{};
    Part part = Part::Fuselage;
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

// The UK's first fighters (#250), each built from its reference drawing at 1.3 ft per u
// (design/planes/<id>.md), with no national markings: the Hawker Fury I, Gloster Gauntlet II and
// Gloster Gladiator I biplanes in silver; the Hawker Hurricane I and Supermarine Spitfire I in the
// RAF's camouflage of 1940 over Sky; each with red, white and blue bands round the rear fuselage.
[[nodiscard]] std::vector<Block> fury_model();
[[nodiscard]] std::vector<Block> gauntlet_model();
[[nodiscard]] std::vector<Block> gladiator_model();
[[nodiscard]] std::vector<Block> hurricane_model();
[[nodiscard]] std::vector<Block> spitfire_model();

// The Lockheed Martin F-22A (the secret plane), shaped from a three-view of the real one at its
// true size: swept diamond wings, six-sided tailplanes, canted fins, a chined nose, a gold bubble
// canopy, a deep body with parallelogram intakes, and two glowing nozzles. Flat greys with a dark
// belly, like the other fighters. About 35 u across and 49 u long.
[[nodiscard]] std::vector<Block> f22_model();

// The bombers (design/flight.md, Bombers), twin-engined and about twice a fighter across: the B-6A
// biplane, the Do 23G with its spatted gear, the B-10B and the He 111B with its rounded wings.
[[nodiscard]] std::vector<Block> b6_model();
[[nodiscard]] std::vector<Block> do23_model();
[[nodiscard]] std::vector<Block> b10_model();
[[nodiscard]] std::vector<Block> he111_model();

// The UK's bombers (#250), each built from its reference drawing at 1.3 ft per u
// (design/planes/<id>.md), with no national markings: the Handley Page Heyford biplane in NIVO
// dark grey-green, and the Bristol Blenheim I in Dark Earth and Dark Green over Night, both with
// the UK's red, white and blue bands round the rear fuselage.
[[nodiscard]] std::vector<Block> heyford_model();
[[nodiscard]] std::vector<Block> blenheim_model();

// The US fighters of 1940-42 (#246), each built from its reference drawing at 1.3 ft per u
// (design/planes/<id>.md), with no national insignia: the Curtiss P-40B and P-40E in olive drab
// over neutral grey and the Navy's Grumman F4F-4 Wildcat in Blue Gray over Light Gray, each with
// the US's white ID bands round the nose and across the fin and tailplane.
[[nodiscard]] std::vector<Block> p40b_model();
[[nodiscard]] std::vector<Block> p40e_model();
[[nodiscard]] std::vector<Block> f4f4_model();
// The Lockheed P-38F Lightning, a twin: its gondola, two booms and twin fins in olive drab over
// neutral grey, with the white ID marks on the gondola's nose and across the fins and tailplane.
[[nodiscard]] std::vector<Block> p38f_model();

// A model's sprite cell, in fighter cells: bombers need twice the width, and so do the F-22, the
// Hurricane and the P-38F at their true sizes (the Hurricane's rounded wingtips reach 16.1 u from
// its middle, past what a fighter's cell holds at the smallest sizes, a quarter and 3/8; the P-38F
// is 40 u across).
[[nodiscard]] constexpr int model_cells(ModelId id) noexcept {
    return id == ModelId::B6 || id == ModelId::Do23 || id == ModelId::B10 || id == ModelId::He111 ||
                   id == ModelId::Heyford || id == ModelId::Blenheim || id == ModelId::F22 ||
                   id == ModelId::Hurricane ||
                   // The US fighters of 1940-42 (#246).
                   id == ModelId::P38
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
