#pragma once

#include <cstdint>
#include <vector>

#include "core/fighter.hpp"
#include "core/planes.hpp"

// National insignia (#294, design/insignia.md): every fighter's real insignia at its real size and
// place, laid on its model as paint. Pure: no SDL, no I/O, no shared state (the sprite baker's
// thread lays them as it builds a model).
//
// A mark is drawn flat in its own plane, as convex pieces in layers (a disc, the star on it, its
// centre on that). It's laid on one surface of the model: the top or underside of a wing, a side
// of the body, or the fin. Each piece is cut to the faces of the model's blocks under it (the
// structure and the paint on it), so a mark follows the dihedral, the taper and the paint's steps,
// stops at the surface's outline, and stands a hair proud of whatever is there. Every piece is a
// paint block (left off the damage wireframe) that goes with the part it lies on, and never
// reaches past that block's outline: hit zones, sizes and wreck chunking don't change.
namespace wof::insignia {

// ---- Colours ------------------------------------------------------------------------------------
// One set per nation (owner, 2026-12-09).

// The RAF's (and the Fleet Air Arm's) roundels and fin flashes.
struct RafColours {
    Rgb8 red;
    Rgb8 white;
    Rgb8 blue;
    Rgb8 yellow;
};
// 1938-45, the identification colours (dull): FS 595 20109 and 15050 (25050) cross-checked
// against FS 595C's Lab values, the chrome yellow FS 595 23538, the game's white (est.: no dull
// white was ordered).
inline constexpr RafColours kRafDull{{131, 62, 51}, {236, 236, 232}, {18, 48, 87}, {253, 168, 0}};
// Before 1938 and after the war, the bright colours (est., the UK report's: the 1930s red was
// bright; the post-war D's were the new bright ones).
inline constexpr RafColours kRafBright{
    {196, 36, 40}, {236, 236, 232}, {40, 62, 152}, {224, 176, 48}};
// Night looks: the dull set with a bright roundel red, so the centres stand out on black.
inline constexpr RafColours kRafNight{{196, 36, 40}, {236, 236, 232}, {18, 48, 87}, {253, 168, 0}};
// SEAC, 1943-45, no red: the dark blue is the RAF blue; the light blue the roundel blue mixed
// 50:50 with white (est., the screen average).
inline constexpr Rgb8 kSeacDarkBlue = kRafDull.blue;
inline constexpr Rgb8 kSeacLightBlue{127, 142, 160};

// The US's Insignia Blue (flat, FS 35044), Red (FS 11136) and White (FS 37875), Army and Navy.
inline constexpr Rgb8 kUsBlue{54, 56, 72};
inline constexpr Rgb8 kUsRed{155, 10, 24};
inline constexpr Rgb8 kUsWhite{241, 234, 238};

// Germany's black (RLM 22), white (RLM 21) and the pre-war tail band's red (RLM 23).
inline constexpr Rgb8 kDeBlack{30, 30, 28};
inline constexpr Rgb8 kDeWhite{230, 230, 222};
inline constexpr Rgb8 kDeRed{171, 37, 36};

// Japan's hinomaru red (design/planes/a2n.md): the Navy's, chip 5-1 of its 1945 colour standard as
// a screen colour. The A2N3's red fin and rudder wear it too. (Proposed: the owner's confirmation
// is pending.)
inline constexpr Rgb8 kJpRed{172, 58, 59};
inline constexpr Rgb8 kJpWhite{236, 236, 232}; // a hinomaru's white border (design/japan.md)

// China's blue sky and white sun (the AVG, #290): the US blue and white (est.: painted in the
// field). Spain's Nationalist black and white (the Legion Condor, #290): Germany's.
inline constexpr Rgb8 kRocBlue = kUsBlue;
inline constexpr Rgb8 kRocWhite = kUsWhite;

// Inches to u, at 1.3 ft (15.6 in) per u.
[[nodiscard]] constexpr float in(float inches) noexcept {
    return inches / 15.6f;
}

// ---- Marks --------------------------------------------------------------------------------------

// A point in a mark's own plane, in u: `a` across and `b` up. On a wing, a is the model's x and b
// its y (forward); on a side or a fin, a is y (forward) and b is z (up).
struct Point {
    float a = 0.0f;
    float b = 0.0f;
};

// A piece of a mark: a convex outline in one colour, `layer` coats up (0 lowest: each layer stands
// prouder than the one under it).
struct Piece {
    std::vector<Point> outline;
    Rgb8 colour{};
    int layer = 0;
};

struct Mark {
    std::vector<Piece> pieces;
};

// The RAF's roundels, by their rings' diameters (insignia\uk.md): A red : white : blue 1:3:5; A1
// 1:3:5:7 with yellow outermost; B red : blue 2:5; C 3:4:8; C1 3:4:8:9; D (1947) 1:2:3; SEAC light
// blue : dark blue 2:5. `d` is the outside diameter, in u; the mark is centred on (0, 0).
enum class Roundel : std::uint8_t { A, A1, B, C, C1, D, Seac };
[[nodiscard]] Mark raf_roundel(Roundel type, float d, const RafColours& c);

// A roundel given ring by ring, outermost first: each ring's outside diameter (u) and colour (the
// Hurricane's A1: a 35 in Type A in a 5 in yellow ring, 45 in in all).
struct Ring {
    float d = 0.0f;
    Rgb8 colour{};
};
[[nodiscard]] Mark rings(const std::vector<Ring>& rings);

// The RAF's fin flashes, on a fin (a is y, b is z): the rear edge on the rudder hinge at a = 0,
// the base at b = 0, the stripes forward of it, red (or light blue) forward. 1940: 27 in high,
// three 8 in stripes (A926/40); 1942: 24 in, red 11, white 2, blue 11 (A664/42); SEAC: 24 in, light
// and dark blue 8 in each; 1947: 24 in, three 8 in.
enum class Flash : std::uint8_t { F1940, F1942, Seac, F1947 };
[[nodiscard]] Mark raf_fin_flash(Flash type, const RafColours& c);

// The RAF's rudder stripes of 1930-34 (AMWO 349/1930): upright, red at the hinge (a = 0), white,
// blue at the trailing edge, each `width` u, filling the rudder (the outline cuts them).
[[nodiscard]] Mark raf_rudder_stripes(float width, const RafColours& c);

// The US star on its blue disc `d` u across, one point up (forward on a wing). A: 1919 to May 1942,
// the red centre; D: the star alone; E: June-August 1943, the bars with a red border; F: from
// August-September 1943, the bars with a blue border. The bars are R long and R/2 tall, their top
// edge level with the star's side points; the border R/8 (insignia\us.md).
enum class Star : std::uint8_t { A, D, E, F };
[[nodiscard]] Mark us_star(Star type, float d);

// The US Army's rudder stripes of 1926-41, on the rudder (a is y, b is z): the blue band `blue` u
// wide behind the hinge (a = 0), then horizontal stripes, red and white, red at the top and the
// bottom, `count` of them over `height` u from b = 0 (coarse: about 0.8 u each, owner 2026-12-09).
[[nodiscard]] Mark us_army_rudder(float blue, float height, int count);

// A Balkenkreuz (insignia\de.md, after Ullmann): a black plus `a` u end to end, its arms a/4 wide;
// white angles `white` x a wide hugging its inner corners out to the arm ends; a black outline
// `outline` x a round the white (0 for none). `core` false leaves the angles alone (late war), in
// `angles`; `white` 0 leaves the black plus alone.
struct Cross {
    float a = 2.0f;
    float white = 1.0f / 8.0f;
    float outline = 0.0f;
    bool core = true;
    Rgb8 angles = kDeWhite;
};
inline constexpr float kNarrow = 1.0f / 20.0f;     // upper wings from late 1939; all six before
inline constexpr float kWide = 1.0f / 8.0f;        // the fuselage and underneath from late 1939
inline constexpr float kOutlineTop = 1.0f / 30.0f; // the thin black line, upper wings
inline constexpr float kOutline = 1.0f / 32.0f;    // and elsewhere
[[nodiscard]] Mark balkenkreuz(const Cross& c);

// The pre-war tail flag, on the fin (a is y, b is z, centred on the disc): the red band from b
// `band_lo` to `band_hi` across the fin and rudder (the outline cuts it), the white disc `disc` u
// across, and in it, in place of the swastika, a narrow outlined Balkenkreuz 0.8 of the disc
// across. Never a swastika (design/insignia.md).
[[nodiscard]] Mark tail_flag(float band_lo, float band_hi, float disc);

// The 1933 black-white-red stripes (the starboard tail, to 1935): three equal horizontal stripes,
// black at the top, from b `band_lo` to `band_hi` across the fin and rudder.
[[nodiscard]] Mark reich_stripes(float band_lo, float band_hi);

// Japan's hinomaru, `d` u across: a plain red disc, with no border (none before 1942).
[[nodiscard]] Mark hinomaru(float d);
// The same with a white border, `outside` u across in all (design/japan.md).
[[nodiscard]] Mark bordered_hinomaru(float d, float outside);

// China's blue sky with a white sun, `d` u across: the blue disc, the sun's twelve rays, the blue
// ring round its white disc (proportions est.). For the AVG's look (#290).
[[nodiscard]] Mark roc_sun(float d);

// Spain's Nationalist roundel, `d` u across: a black disc with a white saltire reversed out of
// it, its bars 0.2 of the disc wide (est.). For the Legion Condor's looks (#290).
[[nodiscard]] Mark spanish_roundel(float d);

// ---- Where a mark goes --------------------------------------------------------------------------

enum class Surface : std::uint8_t {
    WingTop,   // a wing's top
    WingUnder, // a wing's underside
    Side,      // a side of the body (fuselage, tail cone, a boom)
    Fin,       // the middle-line fin and rudder, both faces at once
    FinFace,   // the middle-line fin and rudder, one face
    OuterFin,  // a twin's fin, its outer face
};
enum class Sides : std::uint8_t { Both, Left, Right };

// One insignia: its mark, the surface and side(s) it goes on, and where. `at` is on the right
// (starboard) side, mirrored for the left: its x the surface's distance out (a side's |x|) or the
// mark's x on a wing, its y and z the mark's centre (on a wing, z the surface's height). Where
// the mark's own (0, 0) is (the anchor) is the builder's: a roundel's centre, a fin flash's rear
// lower corner. On a fin, x is unused.
struct Insignia {
    Mark mark;
    Surface on = Surface::Side;
    Sides sides = Sides::Both;
    Vec3 at{};
};
using InsigniaSet = std::vector<Insignia>;

// Every fighter's plain look's insignia (design/insignia.md): its nation's, of its year. The
// bombers and the secret planes have none (empty).
[[nodiscard]] InsigniaSet plain_insignia(ModelId id);

// Lays `set` on `model`, adding its paint blocks at the end. Every mark is laid on the model as
// it was before any of them, so marks never pile on each other. Returns how many of the marks'
// placements (a mark on two wings is two) found no surface to lie on: 0 when all were laid.
int lay(std::vector<Block>& model, const InsigniaSet& set);

} // namespace wof::insignia
