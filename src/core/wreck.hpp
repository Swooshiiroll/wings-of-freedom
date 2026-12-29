#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/fighter.hpp"
#include "core/iso.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

namespace wof {

// A crash site's wreck (design/crash_sites.md): the plane's own model in its own paint, with less
// of it left the harder it hit; the drag path it ploughed, the bits it shed, and the charring of
// its fire. Pure maths on blocks for the sprite baker's thread: no SDL, nothing shared. Every wreck
// is drawn from a seed, so no two match and a screenshot repeats. The wreck, its path and its bits
// all come from the same seed and agree: what tore off a Shallow wreck, and the skin panels torn
// out of it, lie along and beside its drag path.

// The crash angle (how steeply the nose pointed down at impact, in degrees) picks the look: Steep
// over kWreckSteepDeg, Shallow under kWreckShallowDeg, Middle between them with both ends
// included (exactly 50 and exactly 20 are Middle). These are the defaults of the tuning keys
// look.wreck_steep_deg and look.wreck_shallow_deg (core/tuning.hpp, LookParams).
inline constexpr float kWreckSteepDeg = 50.0f;   // (start)
inline constexpr float kWreckShallowDeg = 20.0f; // (start)

enum class WreckLook : std::uint8_t {
    Steep,   // a pile of scrap, with a few parts sticking out of it
    Middle,  // torn up: snapped in two behind the wing, both wings ripped off and lying beside
    Shallow, // scratched up: on its belly mostly whole, 1 to 3 parts torn off
};

// The look for a crash angle with the split tuned: Steep over `steep_deg`, Shallow under
// `shallow_deg`, Middle between them, both ends included.
[[nodiscard]] constexpr WreckLook wreck_look(float angle_deg, float steep_deg,
                                             float shallow_deg) noexcept {
    if (angle_deg > steep_deg) {
        return WreckLook::Steep;
    }
    return angle_deg < shallow_deg ? WreckLook::Shallow : WreckLook::Middle;
}

// The same with the default split.
[[nodiscard]] constexpr WreckLook wreck_look(float angle_deg) noexcept {
    return wreck_look(angle_deg, kWreckSteepDeg, kWreckShallowDeg);
}

// How many blades a plane's propeller has, as on the real one (owner, 2026-12-03), from each
// plane's research (design/planes/<id>.md): the version the game flies; a jet has none.
[[nodiscard]] constexpr int propeller_blades(PlaneId id) noexcept {
    switch (id) {
    case PlaneId::F22A:
    case PlaneId::XWing:
        return 0;
    case PlaneId::P26A:
    case PlaneId::He51B:
    case PlaneId::P12E:
    case PlaneId::Ar65E:
    case PlaneId::Bf109B:
    case PlaneId::B6A:
    case PlaneId::Do23G:
    case PlaneId::Fury1:      // the Watts wooden
    case PlaneId::Gladiator1: // the Mk I's Watts wooden
    case PlaneId::A2N3:       // the fixed-pitch metal two-blade
    case PlaneId::Ki27b:
    case PlaneId::Ki43:
        return 2;
    case PlaneId::P36A:
    case PlaneId::B10B:
    case PlaneId::He111B2:
    case PlaneId::Gauntlet2:  // the Fairey metal three-blade RAF Gauntlets got
    case PlaneId::Hurricane1: // the 1940 standard's Rotol
    case PlaneId::Spitfire1:  // early 1940's de Havilland two-pitch
    case PlaneId::Blenheim1:
    case PlaneId::Bf109E3:
    case PlaneId::Bf109F4:
    case PlaneId::Fw190A3:
    case PlaneId::Bf110C:
    case PlaneId::Ju87D:
    case PlaneId::P40B:
    case PlaneId::P40E:
    case PlaneId::F4F4:
    case PlaneId::P38F:
    case PlaneId::Beaufighter1:
    case PlaneId::Hurricane2c: // the Mk II's Rotol
    case PlaneId::Spitfire5b:
    case PlaneId::Bf109G6:
    case PlaneId::Fw190A8:
    case PlaneId::Fw190F8:
    case PlaneId::Fw190D9:
    case PlaneId::Typhoon1b: // the 1942 car-door Ib's de Havilland
    case PlaneId::Mosquito6:
    case PlaneId::F6F3:
    case PlaneId::F4U1D:
    case PlaneId::Ki10:
    case PlaneId::A5M4:
    case PlaneId::A6M2:
    case PlaneId::Ki44:
    case PlaneId::Ki45:
    case PlaneId::Ki61:
    case PlaneId::A6M5:
        return 3;
    case PlaneId::Heyford: // the Mk IA's
    case PlaneId::Spitfire9:
    case PlaneId::Tempest5:
    case PlaneId::P47D:
    case PlaneId::P51B:
    case PlaneId::P51D:
    case PlaneId::Ki84:
    case PlaneId::N1K2:
        return 4;
    }
    return 2;
}

// A wreck, lying on the ground. Its frame: y along the heading it crashed on, x to the right of it,
// z up from the ground (z = 0), the plane's own origin above (0, 0). Nothing of it is below the
// ground: what went in is cut away. Its drag path runs back from (0, 0) along -y (drag_path).
struct Wreck {
    std::vector<Block> blocks;
    // Where its fire starts (design/crash_sites.md, The fire): the middle of each engine, in the
    // same frame: both on a twin, the tail on a jet. Steep: the middle of the chunks the engine
    // broke into, at the front of the heap (a twin's to the left and right). Middle: a single's in
    // the front half's dug-in nose; a twin's engines stay on their wings, so its fires start on the
    // two wings lying beside the body. Shallow: in the nose (a twin's in its nacelles); a twin
    // whose whole wing tore off took that engine with it (it lies on the drag path, a bit, and
    // doesn't burn), so only the engine left on the wreck has a fire (fires is 1). A buried
    // engine's can be a little below the ground.
    std::array<Vec3, 2> fire{};
    int fires = 0;
    WreckLook look = WreckLook::Middle;
};

// What a Shallow crash tears off the plane in one piece (design/crash_sites.md, The wreck): 1 to 3
// of these, picked from the seed, among what it still has (never a part lost in the air). A twin's
// whole Wing takes the engine on it along (owner, 2026-12-03): the wreck keeps the other one, and
// that engine's propeller isn't also torn off on its own; a Wingtip tears off outboard of a twin's
// engine. A jet has no propeller or wheels to lose.
enum class TornPart : std::uint8_t { Wing, Wingtip, Wheels, Propeller, Tail };
struct Torn {
    TornPart what = TornPart::Tail;
    Part part = Part::Tail; // what of the model it was: the wing's side, the propeller's engine
                            // (Engine or Engine2); Fuselage for the wheels
    float from = 0.0f;      // a Wingtip: where it tore off, as a share of the half span
};
// None unless `look` is Shallow. The same for the same seed, so crumple and wreck_bits agree.
[[nodiscard]] std::vector<Torn> torn_parts(const std::vector<Block>& model, bool jet,
                                           WreckLook look, std::uint32_t parts, std::uint32_t seed);

// `model` (core/fighter.hpp) broken up into a wreck of `look`. Parts not in `parts` (part_bit),
// lost in the air, stay missing, so there is less scrap or fewer parts to tear off; a twin keeps
// both engines, unless a Shallow crash tore a whole wing off with its engine. `jet`: no
// propeller, and the fire starts at the tail. `blades`: the propeller's
// (propeller_blades), drawn a little longer than real so a bend shows at 1x.
//
// Steep: a low heap of chunks in the plane's colours (each block cut into 1 to 6 pieces each way,
// about a third of them gone into the ground, the rest tumbled and dropped within a small
// footprint roughly where they were on the plane, squeezed, each a shade lighter or darker, over
// a dark core of torn metal), with parts sticking out of it whole: the tail (fin and tailplane on
// the end of the tail cone) rising out of the back whenever it's there, and one or both of a wing
// stub out of one side and a bent propeller out of the front.
// Middle: snapped in two behind the wing; the front half (nose, engine, cockpit) dug in nose down,
// the tail half a little behind it along the drag path, turned aside at a kink; both wings ripped
// off and lying beside it, swept back, some flipped over (a twin's engines on them); its gear
// broken off. Shallow: on its belly, mostly whole: its skin scratched (bare-metal and sooty
// streaks, a sooty scraped band along the bottom of the body) with skin panels torn out (dark
// gaps), its wings a little bent, its propeller's blades bent; what torn_parts tore off is not on
// it (it lies along the drag path, wreck_bits). The model itself is not changed.
[[nodiscard]] Wreck crumple(const std::vector<Block>& model, WreckLook look, std::uint32_t parts,
                            std::uint32_t seed, bool jet = false, int blades = 2);

// A bent propeller's blades (detail blocks of the engine's part).
inline constexpr Rgb8 kBladeColour{132, 132, 126};
// The dark inside showing where a skin panel tore out of a Shallow wreck.
inline constexpr Rgb8 kSkinGapColour{30, 28, 25};

// The same for a plane of the roster, by its model, whether it's a jet and its blades.
[[nodiscard]] Wreck wreck_of(PlaneId id, WreckLook look, std::uint32_t parts, std::uint32_t seed);

// The pose to draw a wreck's blocks at: turned to the heading it crashed on. The breaking up is in
// the blocks, so pitch and bank are level.
[[nodiscard]] constexpr Pose wreck_pose(float heading_deg) noexcept {
    return {heading_deg, 0.0f, 0.0f};
}

// The wreck's blocks blackened by its fire (design/crash_sites.md, The fire): 0 is exactly its
// paint, 1 a burnt shell. The char spreads from the fire's start (Wreck::fire) outward, so the
// blocks nearest it go first; each block's colour only ever darkens, toward kSoot (a little ashen
// on some blocks, so the shell still shows its shape). The bits don't char.
[[nodiscard]] std::vector<Block> char_model(const Wreck& wreck, float char01);
// How charred one block of the wreck is at `char01`, 0..1 (char_model's blend).
[[nodiscard]] float block_char(const Wreck& wreck, const Block& block, float char01) noexcept;

// --- The drag path -------------------------------------------------------------------------------

// Very shallow (0 degrees) the drag path and the bits run back about three plane lengths; at
// kWreckSteepDeg about one (drag_path_length).
inline constexpr float kWreckTrailLengths = 3.0f;

// How far back a crash's drag path runs, in u, for a plane `model_length_u` long: none for Steep,
// one plane length at kWreckSteepDeg growing evenly to kWreckTrailLengths at 0 degrees.
[[nodiscard]] constexpr float drag_path_length(WreckLook look, float angle_deg,
                                               float model_length_u) noexcept {
    if (look == WreckLook::Steep) {
        return 0.0f;
    }
    const float t = angle_deg <= 0.0f             ? 0.0f
                    : angle_deg >= kWreckSteepDeg ? 1.0f
                                                  : angle_deg / kWreckSteepDeg;
    return model_length_u * (kWreckTrailLengths + (1.0f - kWreckTrailLengths) * t);
}

// The furrow a Middle or Shallow crash ploughed (design/crash_sites.md, The wreck), as pure
// geometry: wof-texture draws its look on the ground (a dark furrow of scraped soil with lighter
// raised dirt along both edges). `points`: its centreline in u on the ground (x east, y north,
// from the wreck's origin), from the origin (points.front() is (0, 0)) back the way it came,
// opposite the heading, a little wavy, every sixteenth of a plane length or so. `length_u`: how far
// back it runs (drag_path_length). `width_u`: how wide it is, the plane's body width (a third
// wider for Shallow, which slid on its belly), at least 2 u. Empty for Steep. The torn-off parts
// and the strewn bits (wreck_bits) lie along and beside this centreline, behind the wreck.
struct DragPath {
    std::vector<GroundPt> points;
    float length_u = 0.0f;
    float width_u = 0.0f;

    [[nodiscard]] bool empty() const noexcept { return points.empty(); }
};
[[nodiscard]] DragPath drag_path(const std::vector<Block>& model, WreckLook look, float angle_deg,
                                 float heading_deg, std::uint32_t seed);

// The point `d_u` u along the path from the wreck (clamped to its ends), and the unit direction
// across it there (to its right, going back), both in u on the ground, x east, y north.
void drag_path_at(const DragPath& path, float d_u, GroundPt& at, GroundPt& across) noexcept;

// How far a ground point (u east and north of the wreck's origin) lies from the path's centreline.
[[nodiscard]] float drag_path_distance(const DragPath& path, float x, float y) noexcept;

// --- The bits ------------------------------------------------------------------------------------

// What lies along and beside the drag path (design/crash_sites.md, The wreck): on a Shallow crash
// the parts torn off it (Wing, Tail, and its own Wheel and Propeller pieces), then for Middle and
// Shallow the strewn bits: more and farther the shallower. Big strewn bits (one at most) are a
// wheel or a piece of wing; on a jet, a tail fin. The rest are panels (on a Shallow crash the skin
// panels torn out of it first, in their own colours) and fragments in the plane's colours, and on
// a jet an intake lip. A Steep crash has none: its scrap is the heap.
enum class BitKind : std::uint8_t {
    Panel,
    Fragment,
    Wheel,
    Propeller,
    WingPiece,
    TailFin,
    IntakeLip,
    Wing, // a wing or a wingtip torn off, its own blocks (a twin's whole wing with its engine and
          // bent propeller)
    Tail  // the tail torn off: tail cone, tailplane and fin
};

[[nodiscard]] constexpr bool big_bit(BitKind k) noexcept {
    switch (k) {
    case BitKind::Wheel:
    case BitKind::Propeller:
    case BitKind::WingPiece:
    case BitKind::TailFin:
    case BitKind::Wing:
    case BitKind::Tail:
        return true;
    case BitKind::Panel:
    case BitKind::Fragment:
    case BitKind::IntakeLip:
        return false;
    }
    return false;
}

// Whether a bit is drawn with the baker's dark outline (render_model) or without it
// (render_model_plain): the big pieces of the plane with it; the small ones without, where it would
// eat the shape, and the wheel, which is dark already.
[[nodiscard]] constexpr bool outlined_bit(BitKind k) noexcept {
    return big_bit(k) && k != BitKind::Wheel;
}

struct WreckBit {
    BitKind kind = BitKind::Panel;
    float dx = 0.0f; // where it lies from the wreck's origin, in u on the ground: x east, y north
    float dy = 0.0f;
    std::vector<Block> blocks;  // its own small model, lying on the ground (z = 0 under it)
    Pose pose;                  // to draw it at: the heading it came to rest at, level
    bool torn = false;          // one of the parts torn off a Shallow wreck (torn_parts)
    Part part = Part::Fuselage; // what of the plane it came from (a torn part's Torn::part)
};

// The bits of a wreck of `model` (for its colours, its length and its gear) that crashed at
// `angle_deg` with the look `look` (wreck_look of the angle) on `heading_deg`, with `parts` left
// (as crumple's) and a propeller of `blades`: along and beside its drag_path, the same seed's. The
// torn-off parts lie on it, from four fifths of a plane length behind the wreck (a little more
// past a stubby plane's wide wings, so they lie clear of its burnt patch); the strewn
// bits from there to the path's end, spreading wider the farther out: 9 or 10 at 0 degrees, 6 or 7
// at kWreckShallowDeg, 3 or 4 at 35, 1 or 2 at kWreckSteepDeg; none for Steep. They keep their
// paint: they don't char.
[[nodiscard]] std::vector<WreckBit> wreck_bits(const std::vector<Block>& model, bool jet,
                                               WreckLook look, float angle_deg, float heading_deg,
                                               std::uint32_t seed, std::uint32_t parts = kAllParts,
                                               int blades = 2);

// A plane's length along y (nose to tail), in u.
[[nodiscard]] float model_length(const std::vector<Block>& model) noexcept;

// Everything a crash of a roster plane leaves, from one seed: its wreck, its drag path and its
// bits, all agreeing.
struct CrashWreck {
    Wreck wreck;
    DragPath path;
    std::vector<WreckBit> bits;
};
[[nodiscard]] CrashWreck crash_wreck(PlaneId id, float angle_deg, float heading_deg,
                                     std::uint32_t parts, std::uint32_t seed);
// The same with the look already picked (the game's, from the tuned split: wreck_look's three
// numbers).
// `paint`: the plane's paint look, which its wreck keeps (#290; insignia stay off wrecks).
[[nodiscard]] CrashWreck crash_wreck(PlaneId id, WreckLook look, float angle_deg, float heading_deg,
                                     std::uint32_t parts, std::uint32_t seed,
                                     Look paint = Look::Plain);

} // namespace wof
