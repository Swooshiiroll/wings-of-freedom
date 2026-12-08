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
    // What it hangs from, and goes with when that's lost: the body, which never is, or a wing. A
    // twin's engine out on a wing, and the gear under it, hang from that wing, so a lost wing takes
    // them with it (owner, 2026-12-05).
    Part mount = Part::Fuselage;
};

// Whether a block shows on a plane drawn with `parts` (part_bit()s): its own part is there, and so
// is what it hangs from.
[[nodiscard]] constexpr bool shows(const Block& b, std::uint32_t parts) noexcept {
    return (part_bit(b.part) & parts) != 0 &&
           (b.mount == Part::Fuselage || (part_bit(b.mount) & parts) != 0);
}

// An upright box.
[[nodiscard]] Block box(float x0, float x1, float y0, float y1, float z0, float z1, Rgb8 colour,
                        Part part) noexcept;

// The Boeing P-26A "Peashooter" (design/planes/p26a.md), built from its reference drawing at 1.3 ft
// per u (#183): a low wing with elliptical tips, the radial in a Townend ring, trousered gear with
// wheel pants, an open cockpit with the raised headrest. Olive drab with chrome yellow wings and
// tail, no markings. 21.5 u across, 18.15 u long. The game's first fighter, so tests use it.
[[nodiscard]] std::vector<Block> fighter_model();

// The Heinkel He 51B-1 (design/planes/he51b.md), built from its reference drawing at 1.3 ft per u
// (#184): a pointed inline nose with a radiator under it, a flat upper wing over a smaller lower
// one joined by N struts, an open cockpit and spatted fixed gear, in RLM 02. 27.8 u
// across and 21.2 u long.
[[nodiscard]] std::vector<Block> he51_model();

// The other fighters of the aircraft tree (design/aircraft_tree.md), blocky original models in
// pre-war colours with no markings: the P-12E and Ar 65 biplanes, the P-36A and Bf 109B
// monoplanes. The P-12E and P-36A are built from their reference drawings at 1.3 ft per u
// (design/planes/p12e.md, p36a.md; #185, #187): the P-12E in olive drab with chrome yellow wings
// and tail, the P-36A in natural metal.
// The Ar 65E (in RLM 02) and Bf 109B-1 (in RLM 70 and 71 over 65) are built from their
// reference drawings at 1.3 ft per u (design/planes/ar65.md, bf109b.md; #186, #188).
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

// Germany's fighters of 1939-42 (#246), each built from its reference drawing at 1.3 ft per u
// (design/planes/<id>.md), in its period camouflage with Germany's real ID marks, a yellow nose and
// rudder, and no national insignia: the Messerschmitt Bf 109E-3 (RLM 71 and 02 over 65), the Bf
// 109F-4 and the Focke-Wulf Fw 190A-3 (RLM 74 and 75 over 76).
[[nodiscard]] std::vector<Block> bf109e_model();
[[nodiscard]] std::vector<Block> bf109f_model();
[[nodiscard]] std::vector<Block> fw190_model();

// The Lockheed Martin F-22A (the secret plane), shaped from a three-view of the real one at its
// true size: swept diamond wings, six-sided tailplanes, canted fins, a chined nose, a gold bubble
// canopy, a deep body with parallelogram intakes, and two glowing nozzles. Flat greys with a dark
// belly, like the other fighters. About 35 u across and 49 u long.
[[nodiscard]] std::vector<Block> f22_model();

// The bombers (design/flight.md, Bombers), twin-engined and about twice a fighter across: the B-6A
// biplane, the Do 23G with its spatted gear, the B-10B and the He 111B with its rounded wings.
// Every twin here, and the Bf 110C, P-38F and Beaufighter below, has its engines out on its wings:
// each engine (Engine the left, Engine2 the right) hangs from its wing, and goes with it.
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

// Germany's fighters of 1940-42, the second batch (#246), each built from its reference drawing at
// 1.3 ft per u (design/planes/<id>.md), with Germany's yellow ID marks and no national insignia:
// the Messerschmitt Bf 110C twin in RLM 71 and 02 over 65, and the Junkers Ju 87D in RLM 70 and
// 71 over 65.
[[nodiscard]] std::vector<Block> bf110_model();
[[nodiscard]] std::vector<Block> ju87_model();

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

// The UK's fighters of 1940-42 (#246), each built from its reference drawing at 1.3 ft per u
// (design/planes/<id>.md), with no national markings and the UK's red, white and blue bands round
// the rear fuselage: the Bristol Beaufighter IF twin in the 1940 camouflage over Sky, and the
// Hawker Hurricane IIc and Supermarine Spitfire Vb in the 1941 day fighters' grey and green over
// Medium Sea Grey.
[[nodiscard]] std::vector<Block> beaufighter_model();
[[nodiscard]] std::vector<Block> hurricane2c_model();
[[nodiscard]] std::vector<Block> spitfire5b_model();

// Germany's fighters of 1943-45, batch 1 (#247), each built from its reference drawing at 1.3 ft
// per u (design/planes/<id>.md) in RLM 74 and 75 over 76, with no national insignia: the
// Messerschmitt Bf 109G-6 (the Bf 109F-4's airframe with the MG 131 bulges) and the Focke-Wulf Fw
// 190A-8 with Germany's 1940-42 ID marks, a yellow nose and rudder, and the Fw 190F-8, the A-8's
// attack version, with its own 1944 Eastern Front marks.
[[nodiscard]] std::vector<Block> bf109g6_model();
[[nodiscard]] std::vector<Block> fw190a8_model();
[[nodiscard]] std::vector<Block> fw190f8_model();
// Germany's fighters of 1943-45, batch 2 (#247): the Focke-Wulf Fw 190D-9, the long-nosed Fw 190
// with the Jumo 213, in RLM 81 and 82 over 76, with the yellow cowling and rudder of 1940-42.
[[nodiscard]] std::vector<Block> fw190d9_model();

// The UK's fighters of 1942-43, batch 1 (#247), each built from its reference drawing at 1.3 ft
// per u (design/planes/<id>.md) in the Day Fighter Scheme, Ocean Grey and Dark Green over Medium
// Sea Grey, each with its own period ID marks and no national insignia: the Hawker Typhoon Ib (its
// 1943 set: the Sky band, yellow wing stripes and leading edges, black-and-white underwing
// stripes), the Supermarine Spitfire IX (the Sky band) and the de Havilland Mosquito FB.VI twin
// (the June 1944 invasion stripes).
[[nodiscard]] std::vector<Block> typhoon1b_model();
[[nodiscard]] std::vector<Block> spitfire9_model();
[[nodiscard]] std::vector<Block> mosquito6_model();

// The UK's fighters of 1943-45, batch 2 (#247): the Hawker Tempest V Series 1, built from its
// reference drawing at 1.3 ft per u (design/planes/tempest5.md) in the Day Fighter Scheme, with its
// June-August 1944 ID marks (the Sky band, invasion stripes on the fuselage and wings, yellow outer
// leading edges) and no national insignia.
[[nodiscard]] std::vector<Block> tempest5_model();

// The US fighters of 1943-45, the first batch (#247), each built from its reference drawing at 1.3
// ft per u (design/planes/<id>.md), in its period colours with no national insignia: the Republic
// P-47D Thunderbolt in olive drab over neutral grey with the US's white ID bands and the invasion
// stripes of June 1944; the Navy's Grumman F6F-3 Hellcat in its 1943 tri-colour with the white ID
// bands; and the North American P-51B Mustang in olive drab over neutral grey with the ETO's white
// bands of early 1944.
[[nodiscard]] std::vector<Block> p47d_model();
[[nodiscard]] std::vector<Block> f6f3_model();
[[nodiscard]] std::vector<Block> p51b_model();
// The second batch (#247): the Navy's Vought F4U-1D Corsair, wings spread, with its inverted gull
// wing and the raised frameless hood, in Glossy Sea Blue overall with no marks; and the
// North American P-51D Mustang with its bubble canopy, dorsal fin fillet and kinked wing root, in
// natural metal with an olive drab anti-glare panel and the invasion stripes of June 1944. No
// national insignia.
[[nodiscard]] std::vector<Block> f4u1d_model();
[[nodiscard]] std::vector<Block> p51d_model();

// A model's sprite cell, in fighter cells: bombers need twice the width, and so do the F-22, the
// Hurricanes, the Bf 110C, the Ju 87D, the P-38F, the Beaufighter, the Typhoon, the Mosquito, the
// Tempest, the P-47D, the F6F-3 and the F4U-1D at their true sizes (the Hurricane's rounded
// wingtips reach 16.1 u from its middle, past what a fighter's cell holds at the smallest sizes, a
// quarter and 3/8; the Ju 87D's 17.4 u, the Bf 110C's 20.5 u, the P-38F's 20 u, the Typhoon's
// 16.0 u, the Mosquito's 20.8 u, the Tempest's 15.8 u, the P-47D's 16.5 u, the F6F-3's 16.5 u and
// the F4U-1D's 15.8 u).
[[nodiscard]] constexpr int model_cells(ModelId id) noexcept {
    return id == ModelId::B6 || id == ModelId::Do23 || id == ModelId::B10 || id == ModelId::He111 ||
                   id == ModelId::Heyford || id == ModelId::Blenheim || id == ModelId::F22 ||
                   id == ModelId::Hurricane || id == ModelId::Bf110 || id == ModelId::Ju87 ||
                   id == ModelId::P38 || id == ModelId::Beaufighter || id == ModelId::Hurricane2c ||
                   id == ModelId::Typhoon || id == ModelId::Mosquito || id == ModelId::Tempest5 ||
                   id == ModelId::P47 || id == ModelId::Hellcat || id == ModelId::Corsair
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
