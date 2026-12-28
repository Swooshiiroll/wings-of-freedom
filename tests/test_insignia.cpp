#include "core/insignia.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/raster.hpp"
#include "core/view_xf.hpp"
#include "core/wireframe.hpp"

using namespace wof;
using namespace wof::insignia;

namespace {

enum class Line { Us, De, Uk, Jp }; // whose air force
struct Fighter {
    ModelId id;
    Line nation;
};
// The four lines' 48 fighters (design/aircraft_roster.md, design/japan.md).
constexpr std::array<Fighter, 48> kFighters{{
    {ModelId::P26, Line::Us},         {ModelId::P12, Line::Us},
    {ModelId::P36, Line::Us},         {ModelId::P40, Line::Us},
    {ModelId::P40E, Line::Us},        {ModelId::Wildcat, Line::Us},
    {ModelId::P38, Line::Us},         {ModelId::P47, Line::Us},
    {ModelId::Hellcat, Line::Us},     {ModelId::P51B, Line::Us},
    {ModelId::P51D, Line::Us},        {ModelId::Corsair, Line::Us},
    {ModelId::He51, Line::De},        {ModelId::Ar65, Line::De},
    {ModelId::Bf109, Line::De},       {ModelId::Bf109E, Line::De},
    {ModelId::Bf110, Line::De},       {ModelId::Bf109F, Line::De},
    {ModelId::Fw190, Line::De},       {ModelId::Ju87, Line::De},
    {ModelId::Bf109G, Line::De},      {ModelId::Fw190A8, Line::De},
    {ModelId::Fw190F8, Line::De},     {ModelId::Fw190D9, Line::De},
    {ModelId::Fury, Line::Uk},        {ModelId::Gauntlet, Line::Uk},
    {ModelId::Gladiator, Line::Uk},   {ModelId::Hurricane, Line::Uk},
    {ModelId::Spitfire, Line::Uk},    {ModelId::Beaufighter, Line::Uk},
    {ModelId::Hurricane2c, Line::Uk}, {ModelId::Spitfire5b, Line::Uk},
    {ModelId::Typhoon, Line::Uk},     {ModelId::Spitfire9, Line::Uk},
    {ModelId::Mosquito, Line::Uk},    {ModelId::Tempest5, Line::Uk},
    {ModelId::A2N, Line::Jp},         {ModelId::Ki10, Line::Jp},
    {ModelId::A5M, Line::Jp},         {ModelId::Ki27, Line::Jp},
    {ModelId::A6M2, Line::Jp},        {ModelId::Ki43, Line::Jp},
    {ModelId::Ki44, Line::Jp},        {ModelId::Ki45, Line::Jp},
    {ModelId::Ki61, Line::Jp},        {ModelId::A6M5, Line::Jp},
    {ModelId::Ki84, Line::Jp},        {ModelId::N1K2, Line::Jp},
}};
// The bombers (out of the game for now) and the secret planes: no insignia.
constexpr std::array<ModelId, 8> kUnmarked{ModelId::B6,    ModelId::Do23,    ModelId::B10,
                                           ModelId::He111, ModelId::Heyford, ModelId::Blenheim,
                                           ModelId::F22,   ModelId::XWing};

bool pre_war_uk(ModelId id) {
    return id == ModelId::Fury || id == ModelId::Gauntlet || id == ModelId::Gladiator;
}

std::vector<Rgb8> palette(const Fighter& f) {
    switch (f.nation) {
    case Line::Us:
        return {kUsBlue, kUsRed, kUsWhite};
    case Line::De:
        return {kDeBlack, kDeWhite, kDeRed};
    case Line::Jp:
        return {kJpRed, kJpWhite};
    case Line::Uk:
        break;
    }
    const RafColours& c = pre_war_uk(f.id) ? kRafBright : kRafDull;
    return {c.red, c.white, c.blue, c.yellow};
}

// The blocks plane_model() adds to the airframe: its insignia.
std::vector<Block> insignia_of(ModelId id) {
    const std::vector<Block> all = plane_model(id);
    const std::size_t n = airframe_model(id).size();
    return {all.begin() + static_cast<std::ptrdiff_t>(n), all.end()};
}

bool has_colour(const std::vector<Block>& blocks, Rgb8 c) {
    return std::any_of(blocks.begin(), blocks.end(), [c](const Block& b) { return b.colour == c; });
}

struct Box3 {
    Vec3 lo{};
    Vec3 hi{};
};
Box3 box_of(const Block& b) {
    Box3 k{b.corners[0], b.corners[0]};
    for (const Vec3& c : b.corners) {
        k.lo = {std::min(k.lo.x, c.x), std::min(k.lo.y, c.y), std::min(k.lo.z, c.z)};
        k.hi = {std::max(k.hi.x, c.x), std::max(k.hi.y, c.y), std::max(k.hi.z, c.z)};
    }
    return k;
}

// The model turned to show another side, for the straight-on views: upside down (its underside
// from above), or mirrored (its right side from the left).
std::vector<Block> turned(std::vector<Block> m, bool flip_x, bool flip_z) {
    for (Block& b : m) {
        for (Vec3& c : b.corners) {
            c = {flip_x ? -c.x : c.x, c.y, flip_z ? -c.z : c.z};
        }
    }
    return m;
}

// How many pixels of a straight-on view show the blocks from `first` on.
int shown(const std::vector<Block>& m, OrthoView view, std::size_t first) {
    const Sprite s = render_ortho(m, view, 480, 480, 240.0f, 240.0f, 8.0f);
    int n = 0;
    for (const auto block : s.block) {
        n += block >= 0 && static_cast<std::size_t>(block) >= first ? 1 : 0;
    }
    return n;
}

// The colours of a mark's pieces, and whether, colour by colour, they're mirrored onto themselves
// left to right (and top to bottom): a swastika never is.
bool mirrored(const Mark& m, bool top_bottom) {
    for (const Piece& p : m.pieces) {
        for (const Point& q : p.outline) {
            const Point want{top_bottom ? q.a : -q.a, top_bottom ? -q.b : q.b};
            // Some piece of the same colour has that corner (on its outline or a corner of it).
            const bool found = std::any_of(m.pieces.begin(), m.pieces.end(), [&](const Piece& o) {
                return o.colour == p.colour &&
                       std::any_of(o.outline.begin(), o.outline.end(), [&want](const Point& k) {
                           return std::abs(k.a - want.a) < 1e-4f && std::abs(k.b - want.b) < 1e-4f;
                       });
            });
            if (!found) {
                return false;
            }
        }
    }
    return true;
}

// The area of an outline (going round either way).
float area_of(const std::vector<Point>& p) {
    float s = 0.0f;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const Point& q = p[i];
        const Point& r = p[(i + 1) % p.size()];
        s += q.a * r.b - r.a * q.b;
    }
    return 0.5f * std::abs(s);
}

struct Extent2 {
    float a0 = 1e9f;
    float a1 = -1e9f;
    float b0 = 1e9f;
    float b1 = -1e9f;
};
Extent2 extent(const Mark& m) {
    Extent2 e;
    for (const Piece& p : m.pieces) {
        for (const Point& q : p.outline) {
            e = {std::min(e.a0, q.a), std::max(e.a1, q.a), std::min(e.b0, q.b),
                 std::max(e.b1, q.b)};
        }
    }
    return e;
}

} // namespace

TEST_CASE("Every fighter's insignia are laid whole, as paint plates in its nation's colours") {
    for (const Fighter& f : kFighters) {
        CAPTURE(static_cast<int>(f.id));
        const InsigniaSet set = plain_insignia(f.id);
        REQUIRE(!set.empty());
        std::vector<Block> m = airframe_model(f.id);
        const std::size_t n = m.size();
        CHECK(lay(m, set) == 0); // every mark found its surface
        REQUIRE(m.size() > n);
        // plane_model() is exactly that: the airframe, then its insignia.
        const std::vector<Block> flown = plane_model(f.id);
        REQUIRE(flown.size() == m.size());
        for (std::size_t i = 0; i < m.size(); ++i) {
            CHECK(flown[i].colour == m[i].colour);
            CHECK(flown[i].corners[5].z == m[i].corners[5].z);
        }
        const std::vector<Rgb8> colours = palette(f);
        for (std::size_t i = n; i < m.size(); ++i) {
            const Block& b = m[i];
            CHECK(b.detail); // paint: off the damage wireframe
            CHECK(b.plate);
            CHECK_FALSE(b.spinner);
            CHECK(std::any_of(colours.begin(), colours.end(),
                              [&b](Rgb8 c) { return c == b.colour; }));
        }
        // Its dark colour (the blue, or Germany's black) and its white show on every one.
        const std::vector<Block> marks(m.begin() + static_cast<std::ptrdiff_t>(n), m.end());
        switch (f.nation) {
        case Line::Us:
            CHECK(has_colour(marks, kUsBlue));
            CHECK(has_colour(marks, kUsWhite));
            break;
        case Line::De:
            CHECK(has_colour(marks, kDeBlack));
            CHECK(has_colour(marks, kDeWhite));
            break;
        case Line::Uk:
            CHECK(has_colour(marks, colours[2]));
            CHECK(has_colour(marks, colours[1]));
            break;
        case Line::Jp:
            CHECK(has_colour(marks, kJpRed)); // the red disc, with a white border on some
            break;
        }
        // The damage wireframe doesn't see them.
        CHECK(top_wireframe(flown).size() == top_wireframe(airframe_model(f.id)).size());
        // Pure and repeatable: the baker's thread builds the same model.
        CHECK(plane_model(f.id).size() == flown.size());
    }
}

TEST_CASE("Each insignia lies on its surface: wing tops seen from above, undersides from below, "
          "each side of the body from that side") {
    for (const Fighter& f : kFighters) {
        CAPTURE(static_cast<int>(f.id));
        const std::vector<Block> airframe = airframe_model(f.id);
        const std::size_t n = airframe.size();
        for (const Insignia& whole : plain_insignia(f.id)) {
            CAPTURE(static_cast<int>(whole.on));
            std::vector<Sides> each{whole.sides};
            if (whole.sides == Sides::Both && whole.on != Surface::Fin) {
                each = {Sides::Left, Sides::Right};
            }
            for (const Sides side : each) {
                CAPTURE(static_cast<int>(side));
                Insignia one = whole;
                one.sides = side;
                std::vector<Block> m = airframe;
                REQUIRE(lay(m, {one}) == 0);
                REQUIRE(m.size() > n);
                const bool left = side == Sides::Left;
                // Laid whole: colour by colour, the plates' outer faces cover the mark's own area
                // (a hair more where two faces of the surface overlap). A fin's marks are cut to
                // the fin's outline (their bands and stripes run long), so there each colour shows.
                const bool on_wing = one.on == Surface::WingTop || one.on == Surface::WingUnder;
                const bool on_fin = one.on == Surface::Fin || one.on == Surface::FinFace;
                for (const Piece& colour : one.mark.pieces) {
                    float built = 0.0f;
                    for (const Piece& p : one.mark.pieces) {
                        built += p.colour == colour.colour ? area_of(p.outline) : 0.0f;
                    }
                    float laid = 0.0f;
                    for (std::size_t i = n; i < m.size(); ++i) {
                        if (m[i].colour == colour.colour) {
                            std::vector<Point> face;
                            for (std::size_t k = 4; k < 8; ++k) {
                                const Vec3 c = m[i].corners[k];
                                face.push_back(on_wing ? Point{c.x, c.y} : Point{c.y, c.z});
                            }
                            laid += area_of(face);
                        }
                    }
                    CAPTURE(laid / built);
                    if (on_fin) {
                        CHECK(laid > 0.0f);
                    } else {
                        CHECK(laid >= 0.95f * built);
                        CHECK(laid <= 1.15f * built);
                    }
                }
                for (std::size_t i = n; i < m.size(); ++i) {
                    const Part p = m[i].part;
                    switch (one.on) {
                    case Surface::WingTop:
                    case Surface::WingUnder:
                        CHECK(p == (left ? Part::LeftWing : Part::RightWing));
                        break;
                    case Surface::Side:
                        CHECK((p == Part::Fuselage || p == Part::Tail));
                        CHECK((left ? box_of(m[i]).hi.x < 0.0f : box_of(m[i]).lo.x > 0.0f));
                        break;
                    default:
                        CHECK(p == Part::Tail);
                        break;
                    }
                }
                const int above = shown(m, OrthoView::Top, n);
                const int below = shown(turned(m, true, true), OrthoView::Top, n);
                const int from_left = shown(m, OrthoView::Side, n);
                const int from_right = shown(turned(m, true, false), OrthoView::Side, n);
                switch (one.on) {
                case Surface::WingTop:
                    CHECK(above > 40);
                    CHECK(below == 0);
                    break;
                case Surface::WingUnder:
                    CHECK(below > 40);
                    CHECK(above == 0);
                    break;
                case Surface::Side:
                case Surface::OuterFin:
                    CHECK((left ? from_left : from_right) > 20);
                    CHECK((left ? from_right : from_left) == 0);
                    break;
                case Surface::Fin: // both faces alike
                    CHECK(from_left > 10);
                    CHECK(std::abs(from_right - from_left) * 10 <= from_left);
                    break;
                case Surface::FinFace:
                    CHECK((left ? from_left : from_right) > 10);
                    CHECK((left ? from_right : from_left) == 0);
                    break;
                }
            }
        }
    }
}

TEST_CASE("Where each nation's insignia go: the US layouts by year, Germany's six places and fin, "
          "the RAF's four, Japan's six") {
    for (const Fighter& f : kFighters) {
        CAPTURE(static_cast<int>(f.id));
        int tops = 0;
        int unders = 0;
        int sides = 0;
        int fins = 0;
        bool left_only = false;
        for (const Insignia& i : plain_insignia(f.id)) {
            tops += i.on == Surface::WingTop ? 1 : 0;
            unders += i.on == Surface::WingUnder ? 1 : 0;
            sides += i.on == Surface::Side ? 1 : 0;
            fins += i.on == Surface::Fin || i.on == Surface::FinFace || i.on == Surface::OuterFin
                        ? 1
                        : 0;
            left_only = left_only || (i.on == Surface::WingTop && i.sides == Sides::Left);
        }
        const ModelId id = f.id;
        if (id == ModelId::P12 || id == ModelId::P26 || id == ModelId::P36) {
            // The pre-war Army set: four wing stars, the rudder stripes, no fuselage star.
            CHECK((tops == 1 && unders == 1 && sides == 0 && fins == 1));
        } else if (id == ModelId::Wildcat) {
            // The Navy's 1942 layout: all four wing places and both sides.
            CHECK((tops == 1 && unders == 1 && sides == 1 && fins == 0 && !left_only));
        } else if (f.nation == Line::Us) {
            // Upper left, lower right and both sides (the P-38F's booms).
            CHECK((tops == 1 && unders == 1 && sides == 1 && fins == 0 && left_only));
        } else if (id == ModelId::Ar65) {
            CHECK((tops == 0 && unders == 0 && sides == 0 && fins == 2)); // 1933: the tail only
        } else if (f.nation == Line::De) {
            CHECK((tops == 1 && unders == 1 && sides == 1 && fins == 1));
        } else if (f.nation == Line::Jp) {
            // Both wings and both sides, none on the tail; the Army's Ki-10, Ki-27, Ki-43 and
            // Ki-45 none on the fuselage either (design/japan.md).
            const bool wings_only = id == ModelId::Ki10 || id == ModelId::Ki27 ||
                                    id == ModelId::Ki43 || id == ModelId::Ki45;
            CHECK((tops == 1 && unders == 1 && sides == (wings_only ? 0 : 1) && fins == 0 &&
                   !left_only));
        } else if (id == ModelId::Mosquito) {
            CHECK((tops == 1 && unders == 0 && sides == 1 && fins == 1)); // not a day fighter
        } else if (id == ModelId::Gauntlet || id == ModelId::Gladiator) {
            CHECK((tops == 1 && unders == 1 && sides == 1 && fins == 0)); // no rudder marks
        } else {
            CHECK((tops == 1 && unders == 1 && sides == 1 && fins == 1));
        }
    }
    // The F4F-4's fuselage stars are just ahead of the tailplane (its VF-4 forward star is #290's).
    for (const Block& b : insignia_of(ModelId::Wildcat)) {
        if (b.part != Part::LeftWing && b.part != Part::RightWing) {
            CHECK(box_of(b).hi.y < -3.0f);
        }
    }
}

TEST_CASE("No swastika anywhere: the pre-war tail flag is a red band, a white disc and a "
          "Balkenkreuz; the wartime tails carry a Balkenkreuz") {
    // Every German mark is its own mirror image left to right, colour by colour (a swastika never
    // is), and every cross top to bottom too.
    for (const Fighter& f : kFighters) {
        if (f.nation != Line::De) {
            continue;
        }
        CAPTURE(static_cast<int>(f.id));
        for (const Insignia& i : plain_insignia(f.id)) {
            CHECK(mirrored(i.mark, false));
        }
    }
    // The pre-war flag: one red band across the fin, a white disc on (0, 0), and in it a narrow,
    // outlined Balkenkreuz (black and white bars only, all within the disc).
    const Mark flag = tail_flag(-0.65f, 0.65f, 1.1f);
    int red = 0;
    int disc = 0;
    int bars = 0;
    for (const Piece& p : flag.pieces) {
        if (p.colour == kDeRed) {
            ++red;
            CHECK(p.layer == 0);
        } else if (p.outline.size() > 4) {
            CHECK(p.colour == kDeWhite);
            ++disc;
        } else {
            CHECK((p.colour == kDeBlack || p.colour == kDeWhite));
            CHECK(p.layer >= 2);
            for (const Point& q : p.outline) {
                CHECK(std::hypot(q.a, q.b) <= 0.55f);
            }
            ++bars;
        }
    }
    CHECK(red == 1);
    CHECK(disc == 1);
    CHECK(bars == 9); // the outline, the white and the black core: three crossed bars each
    Mark cross;
    for (const Piece& p : flag.pieces) {
        if (p.outline.size() == 4 && p.colour != kDeRed) {
            cross.pieces.push_back(p);
        }
    }
    CHECK(mirrored(cross, false));
    CHECK(mirrored(cross, true));
    // He 51B, Bf 109B (T2): the flag on both faces; the Ar 65E (1933): the flag to port, the
    // black-white-red stripes to starboard; the wartime planes: a Balkenkreuz on the fin.
    for (const ModelId id : {ModelId::He51, ModelId::Bf109}) {
        CAPTURE(static_cast<int>(id));
        bool flag_on_fin = false;
        for (const Insignia& i : plain_insignia(id)) {
            if (i.on == Surface::Fin) {
                flag_on_fin = std::any_of(i.mark.pieces.begin(), i.mark.pieces.end(),
                                          [](const Piece& p) { return p.colour == kDeRed; });
            }
        }
        CHECK(flag_on_fin);
    }
    const InsigniaSet ar65 = plain_insignia(ModelId::Ar65);
    REQUIRE(ar65.size() == 2u);
    for (const Insignia& i : ar65) {
        CHECK(i.on == Surface::FinFace);
        const bool port = i.sides == Sides::Left;
        int black = 0;
        int red_bits = 0;
        for (const Piece& p : i.mark.pieces) {
            black += p.colour == kDeBlack ? 1 : 0;
            red_bits += p.colour == kDeRed ? 1 : 0;
        }
        CHECK(red_bits == 1);
        CHECK(black == (port ? 6 : 1)); // the cross's outline and core, or the top stripe
        if (!port) {
            // Black at the top, white, red at the bottom.
            const auto mid_b = [](const Piece& p) {
                float s = 0.0f;
                for (const Point& q : p.outline) {
                    s += q.b / static_cast<float>(p.outline.size());
                }
                return s;
            };
            float black_b = 0.0f;
            float white_b = 0.0f;
            float red_b = 0.0f;
            for (const Piece& p : i.mark.pieces) {
                (p.colour == kDeBlack   ? black_b
                 : p.colour == kDeWhite ? white_b
                                        : red_b) = mid_b(p);
            }
            CHECK(black_b > white_b);
            CHECK(white_b > red_b);
        }
    }
    for (const ModelId id :
         {ModelId::Bf109E, ModelId::Bf110, ModelId::Bf109F, ModelId::Fw190, ModelId::Ju87,
          ModelId::Bf109G, ModelId::Fw190A8, ModelId::Fw190F8, ModelId::Fw190D9}) {
        CAPTURE(static_cast<int>(id));
        bool cross_on_fin = false;
        for (const Insignia& i : plain_insignia(id)) {
            if (i.on == Surface::Fin || i.on == Surface::OuterFin) {
                cross_on_fin = mirrored(i.mark, false) && mirrored(i.mark, true) &&
                               std::any_of(i.mark.pieces.begin(), i.mark.pieces.end(),
                                           [](const Piece& p) { return p.colour == kDeBlack; }) &&
                               std::none_of(i.mark.pieces.begin(), i.mark.pieces.end(),
                                            [](const Piece& p) { return p.colour == kDeRed; });
            }
        }
        CHECK(cross_on_fin);
    }
    // The Bf 109B's disc is centred in its band (owner), as laid: the band's plates run from 14 %
    // up the fin to the fin's top at the hinge (measured on the airframe), and the disc's middle is
    // halfway between.
    const std::vector<Block> bf109b = airframe_model(ModelId::Bf109);
    float fin_top = -1e9f; // the middle-line blades' top at the hinge, y -9.27
    for (const Block& b : bf109b) {
        const Box3 e = box_of(b);
        if (b.part == Part::Tail && !b.detail && std::abs(e.lo.x + e.hi.x) < 1e-4f &&
            e.hi.x - e.lo.x < 0.8f) {
            for (const Vec3& c : b.corners) {
                if (std::abs(c.y + 9.27f) < 1e-3f) {
                    fin_top = std::max(fin_top, c.z);
                }
            }
        }
    }
    CHECK(fin_top == doctest::Approx(3.95f));
    float band_lo = 1e9f;
    float band_hi = -1e9f;
    float disc_lo = 1e9f;
    float disc_hi = -1e9f;
    const std::vector<Block> flown = plane_model(ModelId::Bf109);
    for (std::size_t i = bf109b.size(); i < flown.size(); ++i) {
        const Box3 e = box_of(flown[i]);
        if (flown[i].part != Part::Tail || e.lo.x >= 0.0f || e.hi.x <= 0.0f) {
            continue; // not the fin's
        }
        if (flown[i].colour == kDeRed) {
            band_lo = std::min(band_lo, e.lo.z);
            band_hi = std::max(band_hi, e.hi.z);
        } else if (flown[i].colour == kDeWhite) { // the disc, and the cross's white inside it
            disc_lo = std::min(disc_lo, e.lo.z);
            disc_hi = std::max(disc_hi, e.hi.z);
        }
    }
    CHECK(band_lo == doctest::Approx(2.48f).epsilon(0.005));
    CHECK(band_hi == doctest::Approx(fin_top).epsilon(0.005));
    CHECK(0.5f * (disc_lo + disc_hi) == doctest::Approx(0.5f * (band_lo + band_hi)).epsilon(0.005));
}

TEST_CASE("The crosses by year: narrow and outlined before the war, wide underneath and on the "
          "fuselage from 1939, the outline gone in late 1943, angles only in 1944-45") {
    const auto pieces_of = [](ModelId id, Surface on, Rgb8 c) {
        for (const Insignia& i : plain_insignia(id)) {
            if (i.on == on) {
                return static_cast<int>(
                    std::count_if(i.mark.pieces.begin(), i.mark.pieces.end(),
                                  [c](const Piece& p) { return p.colour == c; }));
            }
        }
        return -1;
    };
    // T2/T3: an outline (3 black bars), the white (3) and the black core (3).
    CHECK(pieces_of(ModelId::He51, Surface::Side, kDeBlack) == 6);
    CHECK(pieces_of(ModelId::Bf109E, Surface::Side, kDeBlack) == 6);
    CHECK(pieces_of(ModelId::Bf109E, Surface::WingUnder, kDeWhite) == 3);
    // The G-6 (late 1943): no outline.
    CHECK(pieces_of(ModelId::Bf109G, Surface::Side, kDeBlack) == 3);
    // The A-8 and F-8 (1944): the upper wings white angles only (eight strips), no black.
    CHECK(pieces_of(ModelId::Fw190A8, Surface::WingTop, kDeBlack) == 0);
    CHECK(pieces_of(ModelId::Fw190A8, Surface::WingTop, kDeWhite) == 8);
    CHECK(pieces_of(ModelId::Fw190F8, Surface::WingTop, kDeWhite) == 8);
    CHECK(pieces_of(ModelId::Fw190A8, Surface::Side, kDeBlack) == 3);
    // The D-9 (1944-45): white angles on the fuselage and on top, black angles underneath, a plain
    // black cross on the fin.
    CHECK(pieces_of(ModelId::Fw190D9, Surface::Side, kDeBlack) == 0);
    CHECK(pieces_of(ModelId::Fw190D9, Surface::Side, kDeWhite) == 8);
    CHECK(pieces_of(ModelId::Fw190D9, Surface::WingUnder, kDeBlack) == 8);
    CHECK(pieces_of(ModelId::Fw190D9, Surface::WingUnder, kDeWhite) == 0);
    CHECK(pieces_of(ModelId::Fw190D9, Surface::Fin, kDeBlack) == 3);
    CHECK(pieces_of(ModelId::Fw190D9, Surface::Fin, kDeWhite) == 0);
    // The arms, a = 2 u end to end: the black core a/4 wide; the white a/20 (narrow) or a/8 (wide)
    // either side of it; the across arm the whole length.
    for (const auto& [white, across] :
         {std::pair{kNarrow, 0.5f + 2.0f * 0.1f}, std::pair{kWide, 0.5f + 2.0f * 0.25f}}) {
        CAPTURE(white);
        const Mark cross = balkenkreuz({2.0f, white, 0.0f});
        CHECK(extent(cross).a1 - extent(cross).a0 == doctest::Approx(2.0f));
        int arms = 0;
        for (const Piece& p : cross.pieces) {
            Mark one;
            one.pieces.push_back(p);
            const Extent2 e = extent(one);
            if (std::abs(e.a1 - e.a0 - 2.0f) < 1e-4f) { // an across arm
                CHECK(e.b1 - e.b0 == doctest::Approx(p.colour == kDeBlack ? 0.5f : across));
                ++arms;
            }
        }
        CHECK(arms == 2); // the white's and the core's
    }
}

TEST_CASE("The RAF's colours by era: bright before 1938, dull for 1938-45, the night looks' bright "
          "red") {
    // The approved values (owner, 2026-12-09).
    CHECK(kRafDull.red == Rgb8{131, 62, 51});
    CHECK(kRafDull.blue == Rgb8{18, 48, 87});
    CHECK(kRafDull.white == Rgb8{236, 236, 232});
    CHECK(kRafDull.yellow == Rgb8{253, 168, 0});
    CHECK(kRafNight.red == kRafBright.red);
    CHECK(kRafNight.blue == kRafDull.blue);
    CHECK(kRafNight.white == kRafDull.white);
    CHECK(kRafNight.yellow == kRafDull.yellow);
    CHECK(kRafBright.red != kRafDull.red);
    CHECK(kRafBright.blue != kRafDull.blue);
    CHECK(kSeacDarkBlue == kRafDull.blue);
    for (const Fighter& f : kFighters) {
        if (f.nation != Line::Uk) {
            continue;
        }
        CAPTURE(static_cast<int>(f.id));
        const RafColours& era = pre_war_uk(f.id) ? kRafBright : kRafDull;
        const RafColours& other = pre_war_uk(f.id) ? kRafDull : kRafBright;
        const std::vector<Block> marks = insignia_of(f.id);
        CHECK(has_colour(marks, era.red));
        CHECK(has_colour(marks, era.blue));
        CHECK(has_colour(marks, era.white));
        CHECK_FALSE(has_colour(marks, other.red));
        CHECK_FALSE(has_colour(marks, other.blue));
        // The yellow ring: the A1 (1940-41) and the C1 (1942-45) on the fuselage; none before.
        CHECK(has_colour(marks, era.yellow) == !pre_war_uk(f.id));
    }
}

TEST_CASE("The US star by year: the red centre only before May 1942, the star alone in 1942, the "
          "star and bars with a blue border from late 1943") {
    for (const Fighter& f : kFighters) {
        if (f.nation != Line::Us) {
            continue;
        }
        CAPTURE(static_cast<int>(f.id));
        const ModelId id = f.id;
        const bool red_centre = id == ModelId::P12 || id == ModelId::P26 || id == ModelId::P36 ||
                                id == ModelId::P40 || id == ModelId::P40E;
        CHECK(has_colour(insignia_of(id), kUsRed) == red_centre);
        // The star and bars (type F) is twice as wide as its disc with the bars; the others round.
        for (const Insignia& i : plain_insignia(id)) {
            if (i.on != Surface::Side) {
                continue;
            }
            const Extent2 e = extent(i.mark);
            const bool bars = id == ModelId::P47 || id == ModelId::Hellcat || id == ModelId::P51B ||
                              id == ModelId::Corsair || id == ModelId::P51D;
            CHECK((e.a1 - e.a0 > 1.8f * (e.b1 - e.b0)) == bars);
        }
    }
    // The types: A the red centre 0.31 of the disc across; D the star alone; E and F the bars with
    // a red or blue border.
    const auto colours = [](Star t) {
        std::vector<Rgb8> out;
        for (const Piece& p : us_star(t, 2.0f).pieces) {
            if (std::none_of(out.begin(), out.end(), [&p](Rgb8 c) { return c == p.colour; })) {
                out.push_back(p.colour);
            }
        }
        return out;
    };
    CHECK(colours(Star::A).size() == 3u);
    CHECK(colours(Star::D).size() == 2u);
    const Extent2 d = extent(us_star(Star::D, 2.0f));
    CHECK(d.a1 - d.a0 <= 2.0f + 1e-3f);
    const Extent2 bar = extent(us_star(Star::F, 2.0f));
    CHECK(bar.a1 - bar.a0 == doctest::Approx(4.0f + 2.0f / 8.0f)); // 2R either side, the border
    for (const auto& [type, border] : {std::pair{Star::E, kUsRed}, std::pair{Star::F, kUsBlue}}) {
        int borders = 0;
        int bars = 0;
        for (const Piece& p : us_star(type, 2.0f).pieces) {
            if (p.layer == 0) {
                CHECK(p.colour == border);
                ++borders;
            }
            bars += p.layer == 1 && p.colour == kUsWhite ? 1 : 0;
        }
        CHECK(borders == 2); // round the disc and the bars
        CHECK(bars == 2);
    }
    // The pre-war Army rudder: the blue band at the hinge, then red and white stripes about
    // 0.8 u, red at the top and the bottom.
    for (const ModelId id : {ModelId::P12, ModelId::P26, ModelId::P36}) {
        CAPTURE(static_cast<int>(id));
        for (const Insignia& i : plain_insignia(id)) {
            if (i.on != Surface::Fin) {
                continue;
            }
            int red = 0;
            int white = 0;
            for (const Piece& p : i.mark.pieces) {
                red += p.colour == kUsRed ? 1 : 0;
                white += p.colour == kUsWhite ? 1 : 0;
            }
            CHECK(red == white + 1);
            const float height = extent(i.mark).b1 - extent(i.mark).b0;
            CHECK(height / static_cast<float>(red + white) == doctest::Approx(0.8f).epsilon(0.15));
        }
    }
}

TEST_CASE("Real size, nothing enlarged: the marks are the researched sizes") {
    // The Spitfire I's upper wing B, 56 in, and fuselage A1, 35 in; the P-47D's wing star 45 in;
    // the Bf 109E-3's fuselage cross 0.9 m (2.27 u).
    const auto widest = [](ModelId id, Surface on) {
        for (const Insignia& i : plain_insignia(id)) {
            if (i.on == on) {
                const Extent2 e = extent(i.mark);
                return std::max(e.a1 - e.a0, e.b1 - e.b0);
            }
        }
        return 0.0f;
    };
    // (A disc is a polygon of the disc's area: across its corners up to 4 % wider.)
    CHECK(widest(ModelId::Spitfire, Surface::WingTop) == doctest::Approx(in(56.0f)).epsilon(0.04));
    CHECK(widest(ModelId::Spitfire, Surface::Side) == doctest::Approx(in(35.0f)).epsilon(0.04));
    CHECK(widest(ModelId::P47, Surface::WingTop) ==
          doctest::Approx(in(45.0f) * (2.0f + 0.125f)).epsilon(0.01)); // its bars and border
    CHECK(widest(ModelId::Bf109E, Surface::Side) ==
          doctest::Approx(2.27f * (1.0f + 2.0f / 32.0f)).epsilon(0.01)); // and its outline
    // The 1940 fin flash: 27 by 24 in, three 8 in stripes, red forward; 1942: 24 by 24, 11-2-11.
    const Extent2 f40 = extent(raf_fin_flash(Flash::F1940, kRafDull));
    CHECK(f40.a1 - f40.a0 == doctest::Approx(in(24.0f)));
    CHECK(f40.b1 - f40.b0 == doctest::Approx(in(27.0f)));
    const Mark f42 = raf_fin_flash(Flash::F1942, kRafDull);
    CHECK(extent(f42).b1 - extent(f42).b0 == doctest::Approx(in(24.0f)));
    REQUIRE(f42.pieces.size() == 3u);
    CHECK(f42.pieces[0].colour == kRafDull.blue); // at the hinge
    CHECK(f42.pieces[2].colour == kRafDull.red);  // forward
    // The roundels' rings by diameter: A1 1:3:5:7, C1 3:4:8:9.
    const auto rings_of = [](const Mark& m) {
        std::vector<float> d;
        for (const Piece& p : m.pieces) {
            float r = 0.0f;
            for (const Point& q : p.outline) {
                r = std::max(r, std::hypot(q.a, q.b));
            }
            d.push_back(r);
        }
        return d;
    };
    const std::vector<float> a1 = rings_of(raf_roundel(Roundel::A1, 7.0f, kRafDull));
    REQUIRE(a1.size() == 4u);
    CHECK(a1[1] / a1[0] == doctest::Approx(5.0f / 7.0f).epsilon(0.01));
    CHECK(a1[3] / a1[0] == doctest::Approx(1.0f / 7.0f).epsilon(0.05));
    const std::vector<float> c1 = rings_of(raf_roundel(Roundel::C1, 9.0f, kRafDull));
    REQUIRE(c1.size() == 4u);
    CHECK(c1[2] / c1[0] == doctest::Approx(4.0f / 9.0f).epsilon(0.01));
    CHECK(raf_roundel(Roundel::B, 1.0f, kRafDull).pieces.size() == 2u);
    CHECK(raf_roundel(Roundel::D, 1.0f, kRafBright).pieces.size() == 3u);
    const Mark seac = raf_roundel(Roundel::Seac, 1.0f, kRafDull);
    REQUIRE(seac.pieces.size() == 2u);
    CHECK(seac.pieces[1].colour == kSeacLightBlue);
}

TEST_CASE("The A2N3's hinomaru: six plain red discs with no border, at their real sizes") {
    // design/planes/a2n.md: 1.0 m on the top of the upper wing, 0.87 m under the lower one and
    // 0.70 m on the fuselage sides, at 0.39624 m per u.
    const Mark disc = hinomaru(2.0f);
    REQUIRE_FALSE(disc.pieces.empty());
    float reach = 0.0f;
    for (const Piece& p : disc.pieces) {
        CHECK(p.colour == kJpRed); // nothing round it: no white border
        CHECK(p.layer == 0);
        for (const Point& q : p.outline) {
            reach = std::max(reach, std::hypot(q.a, q.b));
        }
    }
    CHECK(reach == doctest::Approx(1.0f).epsilon(0.05));
    CHECK(mirrored(disc, false));
    // Three marks, each on both sides.
    const InsigniaSet set = plain_insignia(ModelId::A2N);
    REQUIRE(set.size() == 3u);
    for (const Insignia& i : set) {
        CHECK(i.sides == Sides::Both);
        float half = 0.0f;
        for (const Piece& p : i.mark.pieces) {
            for (const Point& q : p.outline) {
                half = std::max(half, std::hypot(q.a, q.b));
            }
        }
        const float metres = i.on == Surface::WingTop     ? 1.0f
                             : i.on == Surface::WingUnder ? 0.87f
                                                          : 0.70f;
        CHECK(2.0f * half * 0.39624f == doctest::Approx(metres).epsilon(0.05));
        if (i.on == Surface::WingTop) {
            CHECK(i.at.z > 2.5f); // the upper wing
        } else if (i.on == Surface::WingUnder) {
            CHECK(i.at.z < 0.0f); // the lower one, not the upper's underside
        }
    }
    std::vector<Block> m = airframe_model(ModelId::A2N);
    CHECK(lay(m, set) == 0); // every one found its surface
}

TEST_CASE("Each fighter's real spinner on its plain look; the bombers and the F-22 keep the red") {
    constexpr Rgb8 kSilver{182, 186, 192};
    constexpr Rgb8 kPolished{226, 229, 232};
    constexpr Rgb8 kOliveDrab{81, 76, 64};
    constexpr Rgb8 kNight{40, 43, 47};
    constexpr Rgb8 kSky{187, 201, 165};
    constexpr Rgb8 kOceanGrey{97, 106, 110};
    constexpr Rgb8 kRlm02{118, 128, 104};
    constexpr Rgb8 kRlm70{40, 50, 38};
    constexpr Rgb8 kBlackHub{30, 30, 30};
    struct Spinner {
        ModelId id;
        Rgb8 colour;
    };
    constexpr std::array<Spinner, 37> kSpinners{{
        {ModelId::P12, kSilver},       {ModelId::P26, kSilver},
        {ModelId::P36, kSilver},       {ModelId::P40, kOliveDrab},
        {ModelId::P40E, kOliveDrab},   {ModelId::Wildcat, kSilver},
        {ModelId::P38, kOliveDrab},    {ModelId::P47, kOliveDrab},
        {ModelId::Hellcat, kSilver},   {ModelId::P51B, kOliveDrab},
        {ModelId::Corsair, kBlackHub}, {ModelId::P51D, kSilver},
        {ModelId::Ar65, kRlm02},       {ModelId::He51, kRlm02},
        {ModelId::Bf109, kRlm70},      {ModelId::Bf109E, kRlm70},
        {ModelId::Bf110, kRlm70},      {ModelId::Bf109F, kRlm70},
        {ModelId::Fw190, kRlm70},      {ModelId::Ju87, kRlm70},
        {ModelId::Bf109G, kRlm70},     {ModelId::Fw190A8, kRlm70},
        {ModelId::Fw190F8, kRlm70},    {ModelId::Fw190D9, kRlm70},
        {ModelId::Fury, kPolished},    {ModelId::Gauntlet, kSilver},
        {ModelId::Gladiator, kSilver}, {ModelId::Hurricane, kNight},
        {ModelId::Spitfire, kNight},   {ModelId::Beaufighter, kNight},
        {ModelId::Hurricane2c, kSky},  {ModelId::Spitfire5b, kSky},
        {ModelId::Typhoon, kSky},      {ModelId::Spitfire9, kSky},
        {ModelId::Tempest5, kSky},     {ModelId::Mosquito, kOceanGrey},
        {ModelId::A2N, kSilver},
    }};
    for (const Spinner& s : kSpinners) {
        CAPTURE(static_cast<int>(s.id));
        int spinners = 0;
        for (const Block& b : plane_model(s.id)) {
            if (b.spinner) {
                ++spinners;
                CHECK(b.colour == s.colour);
                CHECK((b.part == Part::Engine || b.part == Part::Engine2));
                CHECK_FALSE(b.detail);
            }
            CHECK(b.colour != kSpinnerColour); // the game's red is gone from every fighter
        }
        CHECK(spinners >= 1);
    }
    for (const ModelId id : kUnmarked) {
        CAPTURE(static_cast<int>(id));
        int red = 0;
        for (const Block& b : plane_model(id)) {
            red += b.spinner && b.colour == kSpinnerColour && !b.detail ? 1 : 0;
            // The structure in the red; not the F-22's nozzle glow, which is paint.
            CHECK(b.spinner == (b.colour == kSpinnerColour && !b.detail));
        }
        // The bombers' two; the secret planes' glows are paint.
        CHECK(red == (id == ModelId::F22 || id == ModelId::XWing ? 0 : 2));
    }
}

TEST_CASE(
    "The bombers and the F-22 are unchanged: no insignia, their rings and red spinners kept") {
    for (const ModelId id : kUnmarked) {
        CAPTURE(static_cast<int>(id));
        CHECK(plain_insignia(id).empty());
        const std::vector<Block> a = airframe_model(id);
        const std::vector<Block> m = plane_model(id);
        REQUIRE(m.size() == a.size());
        for (std::size_t i = 0; i < m.size(); ++i) {
            CHECK(m[i].colour == a[i].colour);
            CHECK_FALSE(m[i].plate);
        }
    }
    // The UK bombers keep their red, white and blue rings.
    for (const ModelId id : {ModelId::Heyford, ModelId::Blenheim}) {
        CHECK(has_colour(plane_model(id), Rgb8{196, 36, 40}));
        CHECK(has_colour(plane_model(id), Rgb8{40, 62, 152}));
    }
}

TEST_CASE("Insignia change no hit zone, size or wireframe: each plate lies within the block under "
          "it, for every model") {
    for (int i = 0; i < kModels; ++i) {
        const auto id = static_cast<ModelId>(i);
        CAPTURE(i);
        const std::vector<Block> airframe = airframe_model(id);
        const std::vector<Block> m = plane_model(id);
        CHECK(top_wireframe(m).size() == top_wireframe(airframe).size());
        for (std::size_t k = airframe.size(); k < m.size(); ++k) {
            const Block& b = m[k];
            const Box3 e = box_of(b);
            const float mid = 0.5f * (e.lo.x + e.hi.x);
            const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
            const bool engine = b.part == Part::Engine || b.part == Part::Engine2;
            // A block of the same part and mount covers it along the body (hit zones, the nose
            // and tail) and, on a wing or an engine, across it (the span, the nacelles), on the
            // same side of the body's reach.
            const bool hosted = std::any_of(airframe.begin(), airframe.end(), [&](const Block& a) {
                if (a.part != b.part || a.mount != b.mount) {
                    return false;
                }
                const Box3 h = box_of(a);
                constexpr float kEps = 1e-3f;
                const bool along = e.lo.y >= h.lo.y - kEps && e.hi.y <= h.hi.y + kEps;
                const bool across =
                    !(wing || engine) || (e.lo.x >= h.lo.x - kEps && e.hi.x <= h.hi.x + kEps);
                const bool reach =
                    (std::abs(mid) > 3.0f) == (std::abs(0.5f * (h.lo.x + h.hi.x)) > 3.0f);
                return along && across && reach;
            });
            CHECK(hosted);
        }
    }
}

TEST_CASE("Fin marks go with their fin at every size: the baker nudges a mark on the middle line "
          "exactly as it nudges the blade under it") {
    int checked = 0;
    for (const Fighter& f : kFighters) {
        CAPTURE(static_cast<int>(f.id));
        const std::vector<Block> airframe = airframe_model(f.id);
        const std::vector<Block> flown = plane_model(f.id);
        for (std::size_t i = airframe.size(); i < flown.size(); ++i) {
            const Block& mark = flown[i];
            const Box3 e = box_of(mark);
            if (mark.part != Part::Tail || e.lo.x >= 0.0f || e.hi.x <= 0.0f) {
                continue; // a mark on one side: the body's, the Bf 110C's twin fins
            }
            // Through the middle line: a fin's mark, both faces at once (or the Ar 65E's one face,
            // its other buried in the fin), knowing its blade's width.
            REQUIRE(mark.blade > 0.0f);
            CHECK(std::max(-e.lo.x, e.hi.x) <= 0.5f * mark.blade + 0.25f);
            // The blade it lies on: on the middle line, that wide, round its middle (the fin, or
            // the paint that rounds its top off, as the Bf 109E's).
            const float my = 0.5f * (e.lo.y + e.hi.y);
            const float mz = 0.5f * (e.lo.z + e.hi.z);
            const Block* blade = nullptr;
            for (const Block& b : airframe) {
                const Box3 h = box_of(b);
                if (b.part == Part::Tail && std::abs(h.lo.x + h.hi.x) < 1e-5f &&
                    std::abs(h.hi.x - h.lo.x - mark.blade) < 1e-6f && my >= h.lo.y - 0.01f &&
                    my <= h.hi.y + 0.01f && mz >= h.lo.z - 0.01f && mz <= h.hi.z + 0.01f) {
                    blade = &b;
                }
            }
            REQUIRE(blade != nullptr);
            // At every size from the smallest to past full (×1.5): both nudged, or neither.
            for (int step = 2; step <= 12; ++step) {
                CAPTURE(step);
                const std::vector<Block> both = scaled_model(
                    {mark, *blade}, static_cast<float>(step) / static_cast<float>(kFullSizeStep));
                CHECK(centre_sliver(both[0]) == centre_sliver(both[1]));
            }
            ++checked;
        }
    }
    CHECK(checked > 100);
}

TEST_CASE("A worn wing's marks are worn as the wing: gaps in the Hurricane I's roundels where its "
          "wings have them, holes where they're holed") {
    // Seen as the atlas draws it, level at every heading, both wings at their worst. The marks
    // lie a hair (0.02-0.06 u) above the wing, so at the edge of a hole a pixel can fall either
    // way: about one in ten.
    for (const ModelId id : {ModelId::Hurricane, ModelId::Gladiator, ModelId::Bf109E}) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> airframe = airframe_model(id);
        const std::vector<Block> flown = plane_model(id);
        const int n = static_cast<int>(airframe.size());
        const int cell = 6 * kFullSizeStep * model_cells(id);
        const float mid = 0.5f * static_cast<float>(cell);
        const WingWear worst{3, 3};
        const auto wing = [](Part p) { return p == Part::LeftWing || p == Part::RightWing; };
        int marked = 0;  // a mark's pixels on the whole plane
        int lost = 0;    // of those, gone where the worn wing is whole
        int over = 0;    // the mark shown where the worn wing has a hole or a gap
        int holes = 0;   // the wing's holes under the marks
        int unholed = 0; // of those, not holed in the mark
        for (int h = 0; h < 32; ++h) {
            const Pose pose{static_cast<float>(h) * 11.25f, 0.0f, 0.0f};
            const Sprite bare =
                render_model(airframe, pose, cell, cell, mid, mid, kAllParts, worst);
            const Sprite worn = render_model(flown, pose, cell, cell, mid, mid, kAllParts, worst);
            const Sprite whole = render_model(flown, pose, cell, cell, mid, mid);
            for (int y = 0; y < cell; ++y) {
                for (int x = 0; x < cell; ++x) {
                    const int a = bare.block_at(x, y);
                    const int w = worn.block_at(x, y);
                    const int u = whole.block_at(x, y);
                    const bool skin = a >= 0 && wing(airframe[static_cast<std::size_t>(a)].part) &&
                                      bare.at(x, y) != kHole;
                    const bool shown = w >= n && wing(flown[static_cast<std::size_t>(w)].part) &&
                                       worn.at(x, y) != kHole;
                    if (shown && !skin) {
                        ++over;
                    }
                    if (u < n || !wing(flown[static_cast<std::size_t>(u)].part)) {
                        continue;
                    }
                    ++marked;
                    if (skin && !shown) {
                        ++lost;
                    }
                    if (bare.at(x, y) == kHole) {
                        ++holes;
                        unholed += worn.at(x, y) != kHole ? 1 : 0;
                    }
                }
            }
        }
        CAPTURE(marked);
        CAPTURE(lost);
        CAPTURE(over);
        CAPTURE(holes);
        CAPTURE(unholed);
        // Enough of the marks to measure (the Bf 109E's crosses about 290 pixels, since a plate
        // is drawn by its broad faces only, #329).
        REQUIRE(marked > 250);
        REQUIRE(holes > 40);
        // Torn by their own chord, a third to a half of them went where the wing was whole.
        CHECK(lost * 100 <= 13 * marked);
        CHECK(over * 100 <= 13 * marked);
        CHECK(unholed * 100 <= 20 * holes);
    }
}

TEST_CASE("The Gladiator's silver-grey struts, cabane and legs, and its natural metal cowling") {
    constexpr Rgb8 kStrut{140, 144, 150};
    constexpr Rgb8 kNaturalMetal{182, 186, 192};
    constexpr Rgb8 kSilverDark{128, 132, 140};
    int struts = 0;
    int cowling = 0;
    for (const Block& b : airframe_model(ModelId::Gladiator)) {
        CHECK(b.colour != kSilverDark);
        const Box3 e = box_of(b);
        // The leaning struts and legs: paint-flagged blocks standing over a u tall.
        if (b.detail && e.hi.z - e.lo.z > 1.0f) {
            CHECK(b.colour == kStrut);
            ++struts;
        }
        if (b.part == Part::Engine && !b.detail && e.hi.x - e.lo.x > 2.0f && e.lo.y < 7.5f) {
            CHECK(b.colour == kNaturalMetal);
            ++cowling;
        }
    }
    CHECK(struts == 8); // two N-strut legs, the cabane and the main leg a side
    CHECK(cowling == 2);
}

TEST_CASE("China's sun and Spain's saltire roundel, for the looks to come (#290)") {
    const Mark sun = roc_sun(2.0f);
    int rays = 0;
    for (const Piece& p : sun.pieces) {
        CHECK((p.colour == kRocBlue || p.colour == kRocWhite));
        rays += p.outline.size() == 4 && p.colour == kRocWhite ? 1 : 0;
        // (A disc is a polygon of the disc's area: its corners up to 6 % out.)
        for (const Point& q : p.outline) {
            CHECK(std::hypot(q.a, q.b) <= 1.06f);
        }
    }
    CHECK(rays == 12);
    CHECK(mirrored(sun, false));
    const Mark spain = spanish_roundel(2.0f);
    REQUIRE(spain.pieces.size() == 3u);
    CHECK(spain.pieces[0].colour == kDeBlack);
    CHECK(spain.pieces[1].colour == kDeWhite);
    CHECK(spain.pieces[2].colour == kDeWhite);
    for (const Piece& p : spain.pieces) {
        for (const Point& q : p.outline) {
            CHECK(std::hypot(q.a, q.b) <= 1.06f); // the saltire cut to the disc
        }
    }
    // Both lie whole on a wing, as the #290 looks will lay them.
    for (const Mark& m : {sun, spain}) {
        std::vector<Block> model = airframe_model(ModelId::P40);
        const std::size_t n = model.size();
        CHECK(lay(model, {{m, Surface::WingTop, Sides::Both, {9.96f, 2.75f, -0.45f}}}) == 0);
        CHECK(model.size() > n);
    }
}

TEST_CASE("A mark lies over a coat as thick as the coat is under it, not at its middle (#329)") {
    // A fuselage 2 u across, and on its left side a coat of paint that isn't even: 0.02 u thick at
    // the back (y -4) and 0.18 u at the front (y 4), as a decking that tapers apart from the
    // fuselage. A roundel near the front lies where the coat is about 0.16 u thick, though at the
    // coat's middle it's 0.10: lifted by that, the roundel sank under the coat (the Fury's Ace).
    constexpr Rgb8 kSilver{196, 200, 206};
    constexpr Rgb8 kYellow{232, 190, 40};
    const Block body = box(-1.0f, 1.0f, -4.0f, 4.0f, -1.0f, 1.0f, kSilver, Part::Fuselage);
    Block coat = box(-1.02f, -0.9f, -4.0f, 4.0f, -1.0f, 1.0f, kYellow, Part::Fuselage);
    coat.detail = true; // paint
    // Corners 0 and 4 are its outer side at the back (x0, y0), 3 and 7 at the front (x0, y1).
    coat.corners[3].x = -1.18f;
    coat.corners[7].x = -1.18f;
    const Mark roundel = raf_roundel(Roundel::A, 1.6f, kRafBright);
    const Insignia on_side{roundel, Surface::Side, Sides::Left, {1.0f, 3.0f, 0.0f}};
    // Seen from the left at 16 px per u, the roundel shows whole over the coat: as many of its
    // pixels as on the bare fuselage.
    const auto seen = [&](std::vector<Block> model) {
        const std::size_t n = model.size();
        REQUIRE(lay(model, {on_side}) == 0);
        const Sprite s = render_ortho(model, OrthoView::Side, 160, 80, 80.0f, 40.0f, 16.0f);
        return static_cast<int>(std::count_if(s.block.begin(), s.block.end(), [n](std::int16_t b) {
            return b >= 0 && static_cast<std::size_t>(b) >= n;
        }));
    };
    const int bare = seen({body});
    const int coated = seen({body, coat});
    CHECK(bare > 400); // a 1.6 u disc, about 510 pixels
    CHECK(coated == bare);
}

TEST_CASE("Only a mark through a fin keeps edges, those on the fin's outline (#329)") {
    // On every fighter's every look, a plate keeping edges is a fin mark: on the tail, on a
    // middle-line blade (Block::blade).
    for (const Fighter& f : kFighters) {
        for (const Look look : {Look::Plain, Look::Ace, Look::Tour}) {
            for (const Block& b : plane_model(f.id, look)) {
                if (b.plate && b.edges != 0) {
                    CAPTURE(static_cast<int>(f.id));
                    CHECK(b.part == Part::Tail);
                    CHECK(b.blade > 0.0f);
                }
            }
        }
    }
    // Seen from above in the Hangar, how many pixels of a model's marks on its tail show.
    const auto from_above = [](const std::vector<Block>& m, float px_per_u) {
        const Sprite s = render_ortho(m, OrthoView::Top, 480, 480, 240.0f, 240.0f, px_per_u);
        return static_cast<int>(std::count_if(s.block.begin(), s.block.end(), [&m](std::int16_t b) {
            return b >= 0 && m[static_cast<std::size_t>(b)].plate &&
                   m[static_cast<std::size_t>(b)].part == Part::Tail;
        }));
    };
    // A fin 0.4 u thick, 3 u long and 3 u tall, and a disc on it: wholly inside its outline, none
    // of it shows from above (its edges drew a tick either side of the fin); cut by the fin's top,
    // its paint over the top shows. At 64 px per u, so a tick's 0.02 u would show.
    constexpr Rgb8 kSilver{196, 200, 206};
    const Block fin = box(-0.2f, 0.2f, -3.0f, 0.0f, 0.0f, 3.0f, kSilver, Part::Tail);
    const Mark disc = raf_roundel(Roundel::A, 1.0f, kRafBright);
    const auto on_fin = [&](float z) {
        std::vector<Block> m{fin};
        REQUIRE(lay(m, {{disc, Surface::Fin, Sides::Both, {0.0f, -1.5f, z}}}) == 0);
        return m;
    };
    CHECK(from_above(on_fin(1.5f), 64.0f) == 0);
    CHECK(from_above(on_fin(2.8f), 64.0f) > 20);
    // The Fury's rudder stripes fill its rudder: their paint over its top shows from above.
    CHECK(from_above(plane_model(ModelId::Fury), 16.0f) > 20);
}
