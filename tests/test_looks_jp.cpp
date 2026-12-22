#include "core/look.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ostream>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/insignia.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

// Japan's looks, one by one (design/looks/jp.md): what test_looks.cpp's shared checks don't cover
// (each look's name, colours, marks, spinner and insignia, as the contributor's reviewer approved
// them; the owner's confirmation is pending).

using namespace wof;

namespace {

struct Expected {
    PlaneId plane;
    std::string_view ace;
    int ace_year;
    std::string_view tour;
    int tour_year;
};
constexpr std::array<Expected, 12> kLine{{
    {PlaneId::A2N3, "KAGA CAMOUFLAGE, CHINA", 1937, "KAGA LEADER, RED BAND", 1937},
    {PlaneId::Ki10, "2ND DAITAI, T. KATO", 1938, "YELLOW BANDS, MANCHURIA", 1939},
    {PlaneId::A5M4, "SORYU BLACK BANDS", 1940, "TRAINER ORANGE", 1944},
    {PlaneId::Ki27b, "11TH SENTAI, K. SHIMADA", 1939, "77TH SENTAI CAMOUFLAGE", 1941},
    {PlaneId::A6M2, "12TH KOKUTAI, M. SUZUKI", 1941, "JUNYO FIELD CAMOUFLAGE", 1943},
    {PlaneId::Ki43, "50TH SENTAI LEADER, BURMA", 1943, "LIGHT BLUE, CAPE GLOUCESTER", 1943},
    {PlaneId::Ki45, "4TH SENTAI, OZUKI", 1944, "27TH SENTAI NIGHT BROWN", 1944},
    {PlaneId::Ki44, "85TH SENTAI, Y. WAKAMATSU", 1943, "246TH SENTAI, OSAKA", 1944},
    {PlaneId::Ki61, "68TH SENTAI, NEW BRITAIN", 1943, "18TH TRAINING UNIT, JAVA", 1944},
    {PlaneId::A6M5, "203RD KOKUTAI, K. OKAJIMA", 1945, "352ND KOKUTAI, OMURA", 1945},
    {PlaneId::Ki84, "22ND SENTAI, J. IWAHASHI", 1944, "1ST SENTAI YELLOW TAIL", 1945},
    {PlaneId::N1K2, "343RD KOKUTAI, N. KANNO", 1945, "PROTOTYPE ORANGE", 1944},
}};

} // namespace

TEST_CASE("Japan's looks are a coat of paint: each keeps its plane's outline at game size") {
    for (const Expected& e : kLine) {
        CAPTURE(plane_type(e.plane).name);
        const ModelId id = plane_type(e.plane).model;
        const std::vector<Block> plain = airframe_model(id);
        for (const Look look : {Look::Ace, Look::Tour}) {
            CAPTURE(static_cast<int>(look));
            const std::vector<Block> m = airframe_model(id, look);
            for (int h = 0; h < 8; ++h) {
                CAPTURE(h);
                const Pose pose{45.0f * static_cast<float>(h), 0.0f, 0.0f};
                const Sprite a = render_model(plain, pose, 96, 96, 48.0f, 48.0f);
                const Sprite b = render_model(m, pose, 96, 96, 48.0f, 48.0f);
                int differ = 0;
                for (std::size_t i = 0; i < a.block.size(); ++i) {
                    differ += (a.block[i] >= 0) != (b.block[i] >= 0) ? 1 : 0;
                }
                CHECK(differ <= 12); // a pixel here and there, where a patch stands off the skin
            }
        }
    }
}

TEST_CASE("Japan's looks have their approved names and years") {
    for (const Expected& e : kLine) {
        CAPTURE(plane_type(e.plane).name);
        CHECK(look_info(e.plane, Look::Ace).name == e.ace);
        CHECK(look_info(e.plane, Look::Ace).year == e.ace_year);
        CHECK(look_info(e.plane, Look::Tour).name == e.tour);
        CHECK(look_info(e.plane, Look::Tour).year == e.tour_year);
    }
}

// ---- A2N3 ----

namespace {

// The first four planes' checks (the A2N3 to the Ki-27b): what is seen of a model at a place.

enum class A2nFrom : std::uint8_t { Left, Right, Above, Below };

// The model turned so that a look from the right is one from the left, or from below from above.
std::vector<Block> a2n_turned(std::vector<Block> m, A2nFrom from) {
    if (from == A2nFrom::Right || from == A2nFrom::Below) {
        for (Block& b : m) {
            for (Vec3& c : b.corners) {
                c = {-c.x, c.y, from == A2nFrom::Below ? -c.z : c.z};
            }
        }
    }
    return m;
}

constexpr int kA2nPx = 10;    // pixels per u
constexpr int kA2nHalf = 160; // and to either side of the origin

Sprite a2n_view(const std::vector<Block>& turned, A2nFrom from) {
    const bool side = from == A2nFrom::Left || from == A2nFrom::Right;
    return render_ortho(turned, side ? OrthoView::Side : OrthoView::Top, 2 * kA2nHalf, 2 * kA2nHalf,
                        kA2nHalf, kA2nHalf, kA2nPx);
}

struct A2nPlace {
    float a, b; // (y, z) from a side, (x, y) from above or below
    Rgb8 colour;
};

// Whether each place shows its colour, from both of `from` (the two sides, or both wings).
void a2n_check(const std::vector<Block>& m, A2nFrom from, const std::vector<A2nPlace>& places) {
    const bool side = from == A2nFrom::Left;
    for (const bool other : {false, true}) {
        const A2nFrom eye = side && other ? A2nFrom::Right : from;
        const std::vector<Block> turned = a2n_turned(m, eye);
        const Sprite s = a2n_view(turned, eye);
        for (const A2nPlace& p : places) {
            const float across = side ? -p.a : (other ? -p.a : p.a);
            const int px = kA2nHalf + static_cast<int>(std::floor(across * kA2nPx));
            const int py = kA2nHalf - 1 - static_cast<int>(std::floor(p.b * kA2nPx));
            const int id = s.block[static_cast<std::size_t>(py * s.w + px)];
            CAPTURE(static_cast<int>(eye));
            CAPTURE(other);
            CAPTURE(p.a);
            CAPTURE(p.b);
            REQUIRE(id >= 0);
            const Rgb8 c = turned[static_cast<std::size_t>(id)].colour;
            CAPTURE(static_cast<int>(c.r));
            CAPTURE(static_cast<int>(c.g));
            CAPTURE(static_cast<int>(c.b));
            CHECK(c == p.colour);
        }
    }
}

// How many blocks of the airframe, its spinner aside, are `c`.
int a2n_count(const std::vector<Block>& m, Rgb8 c) {
    return static_cast<int>(std::count_if(
        m.begin(), m.end(), [c](const Block& b) { return b.colour == c && !b.spinner; }));
}

void a2n_check_spinner(const std::vector<Block>& m, Rgb8 c) {
    for (const Block& b : m) {
        if (b.spinner) {
            CHECK(b.colour == c);
        }
    }
}

// The place and size of the disc of `colour` on one surface of a plane as it flies: the right
// wing's top or underside (seen in x and y) or the right side of the body (in y and z).
struct A2nDisc {
    float a = 0.0f, b = 0.0f; // its middle
    float d = 0.0f;           // across; 0 with none there
};
A2nDisc a2n_disc(ModelId id, Look look, insignia::Surface on, Rgb8 colour) {
    float a0 = 1e9f;
    float a1 = -1e9f;
    float b0 = 1e9f;
    float b1 = -1e9f;
    for (const Block& b : plane_model(id, look)) {
        // A plate's corners 4 to 7 are its outer face.
        const float rise = b.corners[4].z - b.corners[0].z;
        const bool wing = b.part == Part::RightWing;
        const bool here = on == insignia::Surface::WingTop     ? wing && rise > 0.0f
                          : on == insignia::Surface::WingUnder ? wing && rise < 0.0f
                                                               : !wing && b.corners[4].x > 0.0f;
        if (!b.plate || !(b.colour == colour) || !here) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            const float a = wing ? c.x : c.y;
            const float up = wing ? c.y : c.z;
            a0 = std::min(a0, a);
            a1 = std::max(a1, a);
            b0 = std::min(b0, up);
            b1 = std::max(b1, up);
        }
    }
    return a1 < a0 ? A2nDisc{} : A2nDisc{0.5f * (a0 + a1), 0.5f * (b0 + b1), a1 - a0};
}
void a2n_check_disc(ModelId id, Look look, insignia::Surface on, Rgb8 colour, A2nDisc want) {
    const A2nDisc have = a2n_disc(id, look, on, colour);
    CAPTURE(static_cast<int>(on));
    CHECK(have.d == doctest::Approx(want.d).epsilon(0.02));
    CHECK(have.a == doctest::Approx(want.a).epsilon(0.02));
    CHECK(have.b == doctest::Approx(want.b).epsilon(0.02));
}
// A look that wears the plain set: the same discs in the same places, none with a border.
void a2n_check_plain_discs(ModelId id, Look look) {
    for (const auto on :
         {insignia::Surface::WingTop, insignia::Surface::WingUnder, insignia::Surface::Side}) {
        const A2nDisc plain = a2n_disc(id, Look::Plain, on, insignia::kJpRed);
        CAPTURE(static_cast<int>(on));
        if (plain.d > 0.0f) {
            a2n_check_disc(id, look, on, insignia::kJpRed, plain);
        } else {
            CHECK(a2n_disc(id, look, on, insignia::kJpRed).d == 0.0f);
        }
        CHECK(a2n_disc(id, look, on, insignia::kJpWhite).d == 0.0f);
    }
}

constexpr Rgb8 kA2nSilver{191, 194, 194};
constexpr Rgb8 kA2nBareHub{182, 186, 192};
constexpr Rgb8 kA2nBlack{65, 65, 64};
constexpr Rgb8 kA2nRed{172, 58, 59};
constexpr Rgb8 kA2nWhite{236, 236, 232};
constexpr Rgb8 kA2nYellow{224, 182, 46};
constexpr Rgb8 kA2nGreyGreen{177, 196, 177};

} // namespace

TEST_CASE("Japan's looks: the A2N3's Ace is Kaga's green and brown over silver") {
    constexpr Rgb8 kGreen{64, 80, 60};
    constexpr Rgb8 kBrown{104, 74, 54};
    const auto m = airframe_model(ModelId::A2N, Look::Ace);
    a2n_check_spinner(m, kA2nBareHub);
    CHECK(a2n_count(m, kA2nRed) == 0); // the plain look's red fin and rudder are gone
    a2n_check(m, A2nFrom::Left,
              {{6.8f, 0.0f, kGreen},      // the ring, its lowest third silver
               {6.8f, -1.2f, kA2nSilver}, //
               {5.55f, 0.0f, kGreen},     // the nose, then brown, green, brown and green
               {1.5f, 0.2f, kBrown},      //
               {-1.7f, 0.3f, kGreen},     //
               {-3.2f, 0.0f, kBrown},     //
               {-5.6f, 0.0f, kGreen},     //
               {-2.1f, 0.9f, kGreen},     // a joint leans, its top aft
               {-2.1f, -0.7f, kBrown},    //
               {-6.0f, 2.0f, kGreen},     // the fin and the rudder
               {-7.2f, 1.5f, kGreen},     //
               {5.0f, -3.3f, kBrown}});   // the wheel discs
    a2n_check(m, A2nFrom::Above,
              {{1.5f, 3.0f, kBrown},    // the upper wing: brown, green, brown, green, brown
               {3.5f, 3.0f, kGreen},    //
               {5.8f, 3.0f, kBrown},    //
               {8.0f, 3.0f, kGreen},    //
               {11.4f, 4.2f, kBrown},   //
               {4.9f, 5.0f, kGreen},    // each edge runs outward going forward
               {4.9f, 2.5f, kBrown},    //
               {3.0f, 1.0f, kGreen},    // the lower one behind it, the same
               {5.0f, 1.0f, kBrown},    //
               {2.0f, -6.5f, kGreen}}); // the tailplane
    a2n_check(m, A2nFrom::Below,
              {{4.0f, 2.0f, kA2nSilver}, // the lower wing, the upper ahead of it, the tailplane
               {5.0f, 4.8f, kA2nSilver},
               {2.0f, -6.5f, kA2nSilver}});
    a2n_check_plain_discs(ModelId::A2N, Look::Ace);
}

TEST_CASE("Japan's looks: the A2N3's Tour Complete is silver with a red band and an all-red "
          "tailplane") {
    const auto m = airframe_model(ModelId::A2N, Look::Tour);
    a2n_check_spinner(m, kA2nBareHub);
    a2n_check(m, A2nFrom::Left,
              {{5.55f, 0.0f, kA2nBlack},  // behind the ring
               {-3.4f, 0.0f, kA2nSilver}, // the band, over the joint at y -4.15
               {-3.8f, 0.0f, kA2nRed},    //
               {-4.6f, 0.0f, kA2nRed},    //
               {-5.0f, 0.0f, kA2nSilver}, //
               {-6.0f, 2.0f, kA2nRed},    // the fin; the white band down the rudder's front
               {-6.7f, 2.9f, kA2nWhite},  //
               {-6.7f, 0.0f, kA2nWhite},  //
               {-7.3f, 2.0f, kA2nRed}});
    for (const A2nFrom from : {A2nFrom::Above, A2nFrom::Below}) {
        a2n_check(m, from,
                  {{1.5f, -6.5f, kA2nRed}, {4.1f, -6.2f, kA2nRed}, {5.0f, 2.5f, kA2nSilver}});
    }
    a2n_check_plain_discs(ModelId::A2N, Look::Tour);
}

// ---- Ki10 ----

TEST_CASE("Japan's looks: the Ki-10's Ace is plain but for a red band, wheels and spinner") {
    const auto plain = airframe_model(ModelId::Ki10);
    const auto m = airframe_model(ModelId::Ki10, Look::Ace);
    a2n_check_spinner(m, kA2nRed);
    CHECK(m.size() == plain.size() + 1);  // the band
    CHECK(a2n_count(m, kA2nRed) == 3);    // and the two wheel discs
    CHECK(a2n_count(m, kA2nYellow) == 0); // the band's red, not the rival profile's yellow
    a2n_check(m, A2nFrom::Left,
              {{-1.1f, 0.4f, kA2nGreyGreen},
               {-1.4f, 0.4f, kA2nRed},
               {-2.4f, 0.4f, kA2nRed},
               {-2.7f, 0.4f, kA2nGreyGreen},
               {5.2f, -3.4f, kA2nRed}});
    a2n_check_plain_discs(ModelId::Ki10, Look::Ace);
}

TEST_CASE("Japan's looks: the Ki-10's Tour Complete is dark green with three yellow bands and a "
          "white one") {
    constexpr Rgb8 kDarkGreen{50, 63, 51};
    const auto plain = airframe_model(ModelId::Ki10);
    const auto m = airframe_model(ModelId::Ki10, Look::Tour);
    a2n_check_spinner(m, kA2nYellow);
    a2n_check(m, A2nFrom::Left,
              {{6.5f, 0.0f, kDarkGreen},
               {-1.8f, 0.0f, kA2nYellow},
               {-2.2f, 0.0f, kDarkGreen},
               {-2.65f, 0.0f, kA2nYellow},
               {-3.05f, 0.0f, kDarkGreen},
               {-3.5f, 0.0f, kA2nYellow},
               {-4.3f, 0.0f, kDarkGreen},
               {-5.1f, 0.0f, kA2nWhite},
               {-7.2f, 2.4f, kDarkGreen},      // the fin
               {-8.3f, 3.0f, kA2nGreyGreen},   // the whole rudder
               {-8.8f, 0.4f, kA2nGreyGreen}}); //
    a2n_check(m, A2nFrom::Above,
              {{6.0f, 4.0f, kDarkGreen}, {6.0f, 1.4f, kDarkGreen}, {2.0f, -7.0f, kDarkGreen}});
    a2n_check(
        m, A2nFrom::Below,
        {{5.0f, 2.5f, kA2nGreyGreen}, {6.0f, 5.0f, kA2nGreyGreen}, {2.0f, -7.0f, kA2nGreyGreen}});
    // The struts and the gear keep the grey-green.
    int struts = 0;
    for (std::size_t i = 0; i < plain.size(); ++i) {
        if (plain[i].detail && plain[i].colour == kA2nGreyGreen) {
            ++struts;
            CHECK(m[i].colour == kA2nGreyGreen);
        }
    }
    CHECK(struts > 10);
    // The wings' discs as plain, and one with a white border on each side of the body.
    using insignia::Surface;
    for (const Surface on : {Surface::WingTop, Surface::WingUnder}) {
        a2n_check_disc(ModelId::Ki10, Look::Tour, on, kA2nRed,
                       a2n_disc(ModelId::Ki10, Look::Plain, on, kA2nRed));
        CHECK(a2n_disc(ModelId::Ki10, Look::Tour, on, kA2nWhite).d == 0.0f);
    }
    const A2nDisc red = a2n_disc(ModelId::Ki10, Look::Tour, Surface::Side, kA2nRed);
    const A2nDisc white = a2n_disc(ModelId::Ki10, Look::Tour, Surface::Side, kA2nWhite);
    CHECK(red.d == doctest::Approx(1.45f).epsilon(0.02));
    CHECK(white.d == doctest::Approx(1.85f).epsilon(0.02));
    CHECK(white.a == doctest::Approx(0.45f).epsilon(0.05));
    CHECK(a2n_disc(ModelId::Ki10, Look::Plain, Surface::Side, kA2nRed).d == 0.0f);
}

// ---- A5M4 ----

TEST_CASE("Japan's looks: the A5M4's Ace has a white rear body with two black bands, black legs "
          "and red wing stripes") {
    const auto m = airframe_model(ModelId::A5M, Look::Ace);
    a2n_check_spinner(m, kA2nBareHub);
    a2n_check(m, A2nFrom::Left,
              {{2.2f, 0.9f, kA2nSilver},  // silver ahead of the thin black line, white behind
               {1.85f, 0.9f, kA2nBlack},  //
               {1.6f, 1.05f, kA2nWhite},  //
               {0.0f, 0.2f, kA2nWhite},   //
               {-0.4f, 0.0f, kA2nBlack},  // the upright band
               {-2.0f, 0.0f, kA2nBlack},  //
               {-2.6f, 0.0f, kA2nWhite},  //
               {-3.7f, 0.5f, kA2nWhite},  // the second leans back
               {-3.7f, -0.6f, kA2nBlack}, //
               {-5.1f, 0.5f, kA2nBlack},  //
               {-5.1f, -0.6f, kA2nWhite}, //
               {0.0f, 1.6f, kA2nWhite},   // the headrest and spine take them too
               {-1.0f, 1.6f, kA2nBlack},  //
               {-3.0f, 1.2f, kA2nWhite},  //
               {-5.2f, 1.1f, kA2nBlack},  //
               {-6.5f, 1.5f, kA2nRed},    // to the red tail
               {8.0f, 0.0f, kA2nBlack},   // the cowl, the leg and the spat
               {5.8f, -2.0f, kA2nBlack},  //
               {5.8f, -3.3f, kA2nBlack}});
    a2n_check(m, A2nFrom::Above,
              {{2.0f, 5.53f, kA2nRed}, // the stripe, over the wing's bend at x 3.5
               {4.4f, 2.87f, kA2nRed},
               {3.0f + 0.28f, 4.42f + 0.25f, kA2nYellow}, // its yellow edges
               {3.0f - 0.28f, 4.42f - 0.25f, kA2nYellow},
               {3.7f, 5.1f, kA2nSilver},
               {5.6f, 1.95f, kA2nSilver},
               {2.0f, -7.0f, kA2nRed}});
    a2n_check_plain_discs(ModelId::A5M, Look::Ace);
}

TEST_CASE("Japan's looks: the A5M4's Tour Complete is a trainer, orange-yellow all over, every "
          "disc bordered") {
    constexpr Rgb8 kOrange{222, 127, 50};
    const auto plain = airframe_model(ModelId::A5M);
    const auto m = airframe_model(ModelId::A5M, Look::Tour);
    a2n_check_spinner(m, kA2nBareHub);
    CHECK(m.size() == plain.size()); // colours only
    CHECK(a2n_count(m, kA2nSilver) == 0);
    CHECK(a2n_count(m, kA2nRed) == 0); // no red tail
    CHECK(a2n_count(m, kOrange) == a2n_count(plain, kA2nSilver) + a2n_count(plain, kA2nRed));
    CHECK(a2n_count(m, kA2nBlack) == a2n_count(plain, kA2nBlack)); // the cowl
    using insignia::Surface;
    for (const auto& [on, red, border] :
         {std::tuple{Surface::WingTop, 2.25f, 2.63f}, std::tuple{Surface::WingUnder, 2.25f, 2.63f},
          std::tuple{Surface::Side, 1.77f, 2.15f}}) {
        const A2nDisc place = a2n_disc(ModelId::A5M, Look::Plain, on, kA2nRed);
        a2n_check_disc(ModelId::A5M, Look::Tour, on, kA2nRed, {place.a, place.b, red});
        CHECK(a2n_disc(ModelId::A5M, Look::Tour, on, kA2nWhite).d ==
              doctest::Approx(border).epsilon(0.02));
    }
}

// ---- Ki27b ----

TEST_CASE("Japan's looks: the Ki-27b's Ace has a red cowl ring and band and a white flash on the "
          "tail") {
    const auto m = airframe_model(ModelId::Ki27, Look::Ace);
    a2n_check_spinner(m, kA2nBareHub);
    a2n_check(m, A2nFrom::Left,
              {{8.2f, 0.0f, kA2nRed}, // the ring, right round
               {7.8f, 0.0f, kA2nRed},
               {7.8f, 1.3f, kA2nRed},
               {7.8f, -1.3f, kA2nRed},
               {7.5f, 0.0f, kA2nGreyGreen},
               {-3.9f, 0.0f, kA2nGreyGreen}, // the band
               {-4.5f, 0.0f, kA2nRed},
               {-5.1f, 0.0f, kA2nGreyGreen},
               {-6.3f, 1.45f, kA2nWhite}, // the flash, from the fin's front up to the rudder's back
               {-8.5f, 3.0f, kA2nWhite},
               {-7.4f, 2.0f, kA2nWhite}, // with a step up at y -7.5
               {-7.4f, 2.55f, kA2nGreyGreen},
               {-7.7f, 2.0f, kA2nGreyGreen},
               {-7.7f, 2.6f, kA2nWhite},
               {-8.6f, 1.6f, kA2nGreyGreen}});
    a2n_check_plain_discs(ModelId::Ki27, Look::Ace);
}

TEST_CASE("Japan's looks: the Ki-27b's Tour Complete is green, brown and black over grey-green") {
    constexpr Rgb8 kGreen{64, 74, 54};
    constexpr Rgb8 kBrown{112, 82, 56};
    const auto m = airframe_model(ModelId::Ki27, Look::Tour);
    a2n_check_spinner(m, kA2nBareHub);
    a2n_check(m, A2nFrom::Left,
              {{7.5f, 0.3f, kA2nBlack}, // from the nose back
               {6.7f, 1.0f, kA2nBlack},
               {5.2f, 1.0f, kGreen},
               {3.8f, 1.0f, kBrown},
               {1.8f, 1.0f, kGreen},
               {0.2f, 1.0f, kBrown},
               {-1.8f, 0.0f, kA2nBlack},
               {-3.4f, 0.0f, kA2nYellow},
               {-4.1f, 0.0f, kA2nWhite},
               {-5.5f, 0.3f, kGreen},
               {-7.6f, 2.45f, kA2nYellow}, // the stripes across the fin and the rudder
               {-8.8f, 2.45f, kA2nYellow},
               {-6.5f, 1.15f, kA2nYellow},
               {-9.0f, 1.15f, kA2nYellow},
               {-7.6f, 1.8f, kGreen},
               {-8.6f, 2.0f, kGreen},
               {5.8f, -2.9f, kA2nGreyGreen}}); // the spat
    a2n_check(m, A2nFrom::Above,
              {{1.5f, 3.0f, kA2nBlack}, // the wing, from the middle outwards
               {3.2f, 3.0f, kGreen},
               {5.3f, 3.0f, kBrown},
               {7.2f, 3.0f, kA2nBlack},
               {9.3f, 3.0f, kGreen},
               {11.3f, 5.9f, kBrown},
               {13.2f, 5.0f, kA2nBlack},
               {1.2f, -8.2f, kA2nBlack}, // and the tailplane
               {3.0f, -8.2f, kGreen},
               {4.8f, -8.3f, kBrown}});
    a2n_check(m, A2nFrom::Below,
              {{2.5f, 3.0f, kA2nGreyGreen},
               {9.0f, 4.0f, kA2nGreyGreen},
               {13.2f, 5.0f, kA2nGreyGreen},
               {2.0f, -8.2f, kA2nGreyGreen},
               {0.4f, -3.45f, kA2nYellow}, // the band goes right round
               {0.4f, -2.0f, kA2nGreyGreen}});
    a2n_check_plain_discs(ModelId::Ki27, Look::Tour);
}

// ---- A6M2 ----

namespace {

// Which way a model is looked at, square on (for the A6M2's, Ki-43's, Ki-45's and Ki-44's cases).
enum class A6m2Eye { Above, Below, Left, Right };

// The block showing at a point of that view, or null: (x, y) from above and below, (y, z) from the
// sides.
const Block* a6m2_seen(const std::vector<Block>& m, A6m2Eye eye, float u, float v) {
    const bool side = eye == A6m2Eye::Left || eye == A6m2Eye::Right;
    const float toward = eye == A6m2Eye::Below || eye == A6m2Eye::Left ? -1.0f : 1.0f;
    const auto flat = [side, toward](const Vec3& c) { // the view's two axes, and toward the eye
        return side ? Vec3{c.y, c.z, toward * c.x} : Vec3{c.x, c.y, toward * c.z};
    };
    constexpr std::array<std::array<std::size_t, 4>, 6> kFaces{
        {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}}};
    const Block* seen = nullptr;
    float nearest = 0.0f;
    for (const Block& b : m) {
        for (const auto& f : kFaces) {
            for (const std::size_t k : {std::size_t{1}, std::size_t{2}}) {
                const Vec3 p = flat(b.corners[f[0]]);
                const Vec3 q = flat(b.corners[f[k]]);
                const Vec3 r = flat(b.corners[f[k + 1]]);
                const float area = (q.x - p.x) * (r.y - p.y) - (r.x - p.x) * (q.y - p.y);
                if (area > -1e-6f && area < 1e-6f) {
                    continue; // edge on
                }
                const float s = ((u - p.x) * (r.y - p.y) - (r.x - p.x) * (v - p.y)) / area;
                const float t = ((q.x - p.x) * (v - p.y) - (u - p.x) * (q.y - p.y)) / area;
                const float near = p.z + (q.z - p.z) * s + (r.z - p.z) * t;
                if (s >= 0.0f && t >= 0.0f && s + t <= 1.0f && (!seen || near > nearest)) {
                    seen = &b;
                    nearest = near;
                }
            }
        }
    }
    return seen;
}

bool a6m2_shows(const std::vector<Block>& m, A6m2Eye eye, float u, float v, Rgb8 colour) {
    const Block* b = a6m2_seen(m, eye, u, v);
    return b != nullptr && b->colour == colour;
}

// The same at x and -x, from above and below.
bool a6m2_both_wings(const std::vector<Block>& m, A6m2Eye eye, float x, float y, Rgb8 colour) {
    return a6m2_shows(m, eye, x, y, colour) && a6m2_shows(m, eye, -x, y, colour);
}

// The same on both sides of the body or the fin.
bool a6m2_both_sides(const std::vector<Block>& m, float y, float z, Rgb8 colour) {
    return a6m2_shows(m, A6m2Eye::Left, y, z, colour) &&
           a6m2_shows(m, A6m2Eye::Right, y, z, colour);
}

// Right round the rear body at y: both sides at height z, the top and the underside.
bool a6m2_all_round(const std::vector<Block>& m, float y, float z, Rgb8 colour) {
    return a6m2_both_sides(m, y, z, colour) && a6m2_shows(m, A6m2Eye::Above, 0.0f, y, colour) &&
           a6m2_shows(m, A6m2Eye::Below, 0.0f, y, colour);
}

// The share of `part` between x0 and x1 (y0 and y1 deep) showing `colour`, on a 0.1 u grid.
float a6m2_cover(const std::vector<Block>& m, A6m2Eye eye, Part part, float x0, float x1, float y0,
                 float y1, Rgb8 colour) {
    int all = 0;
    int hits = 0;
    for (int i = 0; x0 + 0.1f * static_cast<float>(i) < x1; ++i) {
        for (int k = 0; y0 + 0.1f * static_cast<float>(k) < y1; ++k) {
            const Block* b = a6m2_seen(m, eye, x0 + 0.1f * static_cast<float>(i),
                                       y0 + 0.1f * static_cast<float>(k));
            if (b != nullptr && b->part == part) {
                ++all;
                hits += b->colour == colour ? 1 : 0;
            }
        }
    }
    return all > 0 ? static_cast<float>(hits) / static_cast<float>(all) : 0.0f;
}

int a6m2_blocks(const std::vector<Block>& m, Rgb8 colour) {
    return static_cast<int>(std::count_if(
        m.begin(), m.end(), [colour](const Block& b) { return b.colour == colour && !b.spinner; }));
}

// How many spinners are `colour`, or -1 if any isn't.
int a6m2_spinners(const std::vector<Block>& m, Rgb8 colour) {
    int n = 0;
    for (const Block& b : m) {
        if (b.spinner && !(b.colour == colour)) {
            return -1;
        }
        n += b.spinner ? 1 : 0;
    }
    return n;
}

// Insignia plates of `colour` on `part`.
int a6m2_plates(const std::vector<Block>& m, Rgb8 colour, Part part) {
    return static_cast<int>(std::count_if(m.begin(), m.end(), [colour, part](const Block& b) {
        return b.plate && b.colour == colour && b.part == part;
    }));
}

// Whether a look wears the plain look's insignia: the same discs at the same places, seen on both
// wings, above and below, and on both sides.
bool a6m2_plain_discs(ModelId id, Look look) {
    const auto plates = [](const std::vector<Block>& m) {
        std::vector<Block> out;
        std::copy_if(m.begin(), m.end(), std::back_inserter(out),
                     [](const Block& b) { return b.plate; });
        return out;
    };
    const std::vector<Block> a = plates(plane_model(id));
    const std::vector<Block> b = plates(plane_model(id, look));
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const Block& p, const Block& q) {
        // (A coat under it lifts a disc a hair.)
        return p.colour == q.colour && p.part == q.part &&
               std::equal(p.corners.begin(), p.corners.end(), q.corners.begin(),
                          [](const Vec3& c, const Vec3& d) {
                              const auto near = [](float e, float f) {
                                  return e - f < 0.11f && f - e < 0.11f;
                              };
                              return near(c.x, d.x) && near(c.y, d.y) && near(c.z, d.z);
                          });
    });
}

} // namespace

TEST_CASE("Japan's looks: the A6M2's two blue bands and yellow fin stripes, and the Junyo's green "
          "speckle over the plain grey") {
    constexpr Rgb8 kOliveGrey{144, 136, 111};
    constexpr Rgb8 kNavyGreen{70, 77, 68};
    constexpr Rgb8 kBlue{44, 82, 148};
    constexpr Rgb8 kYellow{224, 182, 46};
    constexpr Rgb8 kEdgeYellow{222, 127, 50};
    constexpr Rgb8 kMetal{182, 186, 192};
    const auto plain = airframe_model(ModelId::A6M2);

    const auto ace = airframe_model(ModelId::A6M2, Look::Ace);
    for (const float y : {-2.35f, -2.6f, -2.85f, -3.5f, -3.75f, -4.0f}) {
        CAPTURE(y);
        CHECK(a6m2_all_round(ace, y, 0.0f, kBlue));
    }
    for (const float y : {-2.2f, -3.2f, -4.2f}) {
        CAPTURE(y);
        CHECK(a6m2_all_round(ace, y, 0.0f, kOliveGrey));
    }
    for (const float y : {-7.8f, -9.0f, -10.0f}) { // across the fin and the rudder
        CAPTURE(y);
        CHECK(a6m2_both_sides(ace, y, 1.95f, kYellow));
        CHECK(a6m2_both_sides(ace, y, 2.2f, kYellow));
        CHECK(a6m2_both_sides(ace, y, 2.4f, kOliveGrey));
        CHECK(a6m2_both_sides(ace, y, 2.6f, kYellow));
        CHECK(a6m2_both_sides(ace, y, 2.95f, kOliveGrey));
    }
    CHECK(a6m2_blocks(ace, kOliveGrey) == a6m2_blocks(plain, kOliveGrey)); // nothing else changes
    CHECK(a6m2_spinners(ace, kMetal) == 1);
    CHECK(a6m2_plain_discs(ModelId::A6M2, Look::Ace));

    const auto tour = airframe_model(ModelId::A6M2, Look::Tour);
    for (const auto& [part, x] :
         {std::pair{Part::LeftWing, -15.0f}, std::pair{Part::RightWing, 1.5f}}) {
        CAPTURE(x);
        const float green =
            a6m2_cover(tour, A6m2Eye::Above, part, x, x + 13.5f, 0.7f, 6.4f, kNavyGreen);
        CHECK(green > 0.55f);
        CHECK(green < 0.75f);
        CHECK(a6m2_cover(tour, A6m2Eye::Below, part, x, x + 13.5f, 0.7f, 7.1f, kNavyGreen) == 0.0f);
    }
    // Green down the sides, over a grey belly.
    CHECK(a6m2_both_sides(tour, -1.5f, -0.6f, kNavyGreen));
    CHECK(a6m2_both_sides(tour, -1.5f, -0.9f, kOliveGrey));
    CHECK(a6m2_shows(tour, A6m2Eye::Below, 0.0f, -3.0f, kOliveGrey));
    // The leading edges, x 1.6 to 7.05, top and under.
    for (const A6m2Eye eye : {A6m2Eye::Above, A6m2Eye::Below}) {
        CHECK(a6m2_both_wings(tour, eye, 1.8f, 6.8f, kEdgeYellow));
        CHECK(a6m2_both_wings(tour, eye, 6.9f, 6.5f, kEdgeYellow));
        CHECK_FALSE(a6m2_shows(tour, eye, 7.3f, 6.5f, kEdgeYellow));
    }
    constexpr Rgb8 kCowlBlack{65, 65, 64};
    CHECK(a6m2_blocks(tour, kCowlBlack) == a6m2_blocks(plain, kCowlBlack));
    CHECK(a6m2_spinners(tour, kMetal) == 1);
    CHECK(a6m2_plain_discs(ModelId::A6M2, Look::Tour));
}

// ---- Ki43 ----

TEST_CASE(
    "Japan's looks: the Ki-43 of the 50th Sentai's leader in dark green with white tail edges "
    "and a blue flash, and the light blue one with red tail edges") {
    constexpr Rgb8 kGreen{50, 63, 51};
    constexpr Rgb8 kLightBlue{126, 156, 184};
    constexpr Rgb8 kMetal{182, 186, 192};
    constexpr Rgb8 kFabric{177, 196, 177};
    constexpr Rgb8 kWhite{236, 236, 232};
    constexpr Rgb8 kBlue{44, 82, 148};
    constexpr Rgb8 kEdgeYellow{222, 127, 50};
    using Eye = A6m2Eye;

    const auto ace = airframe_model(ModelId::Ki43, Look::Ace);
    const auto tour = airframe_model(ModelId::Ki43, Look::Tour);
    for (const auto& [m, top, edges] :
         {std::tuple{&ace, kGreen, kWhite}, std::tuple{&tour, kLightBlue, insignia::kJpRed}}) {
        CAPTURE(static_cast<int>(top.r));
        // The colour on top, ailerons too, over bare metal.
        for (const auto& [x, y] : {std::pair{3.0f, 4.0f}, std::pair{8.0f, 5.0f},
                                   std::pair{10.5f, 3.4f}, std::pair{13.0f, 5.5f}}) {
            CAPTURE(x);
            CHECK(a6m2_both_wings(*m, Eye::Above, x, y, top));
            CHECK(a6m2_both_wings(*m, Eye::Below, x, y, kMetal));
        }
        CHECK(a6m2_both_sides(*m, -3.0f, 0.3f, top));
        CHECK(a6m2_shows(*m, Eye::Below, 0.0f, -3.0f, kMetal));
        CHECK(a6m2_both_wings(*m, Eye::Above, 3.0f, -8.5f, top));
        // The whole rudder and both elevators.
        CHECK(a6m2_both_sides(*m, -10.2f, 1.5f, edges));
        CHECK_FALSE(a6m2_both_sides(*m, -9.2f, 1.5f, edges));
        CHECK(a6m2_both_wings(*m, Eye::Above, 3.0f, -9.6f, edges));
        CHECK(a6m2_both_wings(*m, Eye::Below, 3.0f, -9.6f, edges));
        CHECK(a6m2_blocks(*m, kFabric) == 0);
    }
    // The band, and the flash on the fin and along the body, on both sides.
    CHECK(a6m2_both_sides(ace, -6.0f, 0.4f, kWhite));
    CHECK(a6m2_shows(ace, Eye::Above, 0.0f, -6.0f, kWhite));
    CHECK(a6m2_both_sides(ace, -5.2f, 0.4f, kGreen));
    CHECK(a6m2_both_sides(ace, -8.8f, 2.2f, kBlue));
    CHECK(a6m2_both_sides(ace, -7.5f, 0.2f, kBlue));
    for (const Eye eye : {Eye::Above, Eye::Below}) {
        CHECK(a6m2_both_wings(ace, eye, 2.5f, 6.8f, kEdgeYellow));
        CHECK(a6m2_both_wings(ace, eye, 5.4f, 6.8f, kEdgeYellow));
        CHECK_FALSE(a6m2_shows(ace, eye, 5.9f, 6.8f, kEdgeYellow));
    }
    CHECK(a6m2_spinners(ace, kBlue) == 1);
    CHECK(a6m2_blocks(tour, kEdgeYellow) == 0);
    CHECK(a6m2_blocks(tour, kWhite) == 0);
    CHECK(a6m2_spinners(tour, kMetal) == 1);

    // The plain wing discs, and only the Ace has one on each side of the body too, without a
    // border.
    CHECK(a6m2_plain_discs(ModelId::Ki43, Look::Tour));
    const auto full = plane_model(ModelId::Ki43, Look::Ace);
    CHECK(a6m2_both_sides(full, -1.7f, 0.0f, insignia::kJpRed));
    CHECK_FALSE(a6m2_both_sides(plane_model(ModelId::Ki43), -1.7f, 0.0f, insignia::kJpRed));
    for (const Part part : {Part::Fuselage, Part::Tail, Part::LeftWing}) {
        CHECK(a6m2_plates(full, insignia::kJpWhite, part) == 0);
    }
}

// ---- Ki45 ----

TEST_CASE(
    "Japan's looks: the Ki-45 with green blotches and white home-defence panels, and all over "
    "in night brown") {
    constexpr Rgb8 kGreyGreen{177, 196, 177};
    constexpr Rgb8 kGreen{50, 63, 51};
    constexpr Rgb8 kBrown{88, 66, 52};
    constexpr Rgb8 kWhite{236, 236, 232};
    constexpr Rgb8 kEdgeYellow{222, 127, 50};
    constexpr Rgb8 kPropBrown{79, 58, 53};
    constexpr Rgb8 kRedBrown{74, 65, 63};
    using Eye = A6m2Eye;

    const auto ace = airframe_model(ModelId::Ki45, Look::Ace);
    // About 45% green on the wings inboard and outboard of the panels, and on the tailplane.
    for (const auto& [part, x0, x1, y0] : {std::tuple{Part::LeftWing, -9.5f, -1.4f, 0.9f},
                                           std::tuple{Part::RightWing, 1.4f, 9.5f, 0.9f},
                                           std::tuple{Part::LeftWing, -17.4f, -13.7f, 3.5f},
                                           std::tuple{Part::RightWing, 13.7f, 17.4f, 3.5f},
                                           std::tuple{Part::Tail, -6.4f, -0.5f, -12.4f},
                                           std::tuple{Part::Tail, 0.5f, 6.4f, -12.4f}}) {
        CAPTURE(x0);
        const float green = a6m2_cover(ace, Eye::Above, part, x0, x1, y0,
                                       part == Part::Tail ? -8.7f : 7.4f, kGreen);
        CHECK(green > 0.3f);
        CHECK(green < 0.6f);
    }
    CHECK(a6m2_shows(ace, Eye::Below, 0.0f, 3.0f, kGreyGreen));
    CHECK(a6m2_both_wings(ace, Eye::Below, 15.0f, 5.0f, kGreyGreen));
    // The panels, right round each wing and the body, and the three bands.
    for (const Eye eye : {Eye::Above, Eye::Below}) {
        for (const float x : {9.7f, 11.0f, 13.5f}) {
            CHECK(a6m2_both_wings(ace, eye, x, 5.5f, kWhite));
        }
        CHECK_FALSE(a6m2_shows(ace, eye, 9.5f, 5.5f, kWhite));
        CHECK_FALSE(a6m2_shows(ace, eye, 13.7f, 5.5f, kWhite));
    }
    for (const float y : {-4.5f, -5.5f, -6.6f, -7.35f, -7.95f}) {
        CAPTURE(y);
        CHECK(a6m2_all_round(ace, y, 0.4f, kWhite));
    }
    CHECK(a6m2_both_sides(ace, -8.6f, 0.4f, kWhite)); // (the fin stands on the last one)
    CHECK(a6m2_shows(ace, Eye::Below, 0.0f, -8.6f, kWhite));
    for (const float y : {-6.9f, -7.65f, -8.25f}) {
        CAPTURE(y);
        CHECK(a6m2_all_round(ace, y, 0.4f, kGreyGreen));
    }
    CHECK(a6m2_spinners(ace, kPropBrown) == 2);
    // The engines' paint is on the engines, and goes with their wings.
    for (const Block& b : ace) {
        if (b.part == Part::Engine || b.part == Part::Engine2) {
            CHECK(b.mount == (b.part == Part::Engine ? Part::LeftWing : Part::RightWing));
        }
    }

    const auto tour = airframe_model(ModelId::Ki45, Look::Tour);
    CHECK(a6m2_blocks(tour, kGreyGreen) == 0);
    CHECK(a6m2_blocks(tour, kPropBrown) == 0); // the sleeves round the spinners too
    CHECK(a6m2_spinners(tour, kRedBrown) == 2);
    CHECK(a6m2_all_round(tour, -7.35f, 0.4f, kWhite));
    CHECK(a6m2_all_round(tour, -6.9f, 0.4f, kBrown));
    CHECK(a6m2_all_round(tour, -7.8f, 0.4f, kBrown));
    CHECK(a6m2_both_wings(tour, Eye::Below, 5.0f, 5.0f, kBrown));

    // Both have yellow leading edges from the body to x 9.0, broken by the engines.
    for (const auto* m : {&ace, &tour}) {
        for (const Eye eye : {Eye::Above, Eye::Below}) {
            CHECK(a6m2_both_wings(*m, eye, 1.5f, 7.95f, kEdgeYellow));
            CHECK(a6m2_both_wings(*m, eye, 3.4f, 7.9f, kEdgeYellow));
            CHECK_FALSE(a6m2_shows(*m, eye, 5.0f, 7.8f, kEdgeYellow));
            CHECK(a6m2_both_wings(*m, eye, 8.8f, 7.6f, kEdgeYellow));
            CHECK_FALSE(a6m2_shows(*m, eye, 9.2f, 7.6f, kEdgeYellow));
        }
    }

    // The Ace's discs have no borders; the Tour's have, but for those under the wings. Both have
    // the body's, which the plain look hasn't.
    const auto full_ace = plane_model(ModelId::Ki45, Look::Ace);
    const auto full_tour = plane_model(ModelId::Ki45, Look::Tour);
    CHECK(a6m2_both_sides(full_ace, -5.55f, 0.2f, insignia::kJpRed));
    CHECK(a6m2_both_sides(full_tour, -5.9f, 0.2f, insignia::kJpRed));
    CHECK_FALSE(a6m2_both_sides(plane_model(ModelId::Ki45), -5.7f, 0.2f, insignia::kJpRed));
    for (const Part part : {Part::LeftWing, Part::RightWing, Part::Tail}) {
        CAPTURE(static_cast<int>(part));
        CHECK(a6m2_plates(full_ace, insignia::kJpWhite, part) == 0);
        CHECK(a6m2_plates(full_tour, insignia::kJpWhite, part) > 0);
    }
    // (1.75 u out from the middle of the disc: inside the border's ring.)
    CHECK(a6m2_both_wings(full_tour, Eye::Above, 9.85f, 5.5f, insignia::kJpWhite));
    CHECK(a6m2_both_wings(full_tour, Eye::Below, 9.85f, 5.5f, kBrown));
    CHECK(a6m2_both_wings(full_tour, Eye::Below, 11.6f, 5.5f, insignia::kJpRed));
}

// ---- Ki44 ----

TEST_CASE("Japan's looks: the Ki-44 in Wakamatsu's green lines over metal with a red band, and the "
          "246th's bare metal with a red fin and cowl flaps") {
    constexpr Rgb8 kGreen{50, 63, 51};
    constexpr Rgb8 kMetal{182, 186, 192};
    constexpr Rgb8 kFabric{177, 196, 177};
    constexpr Rgb8 kWhite{236, 236, 232};
    constexpr Rgb8 kEdgeYellow{222, 127, 50};
    constexpr Rgb8 kYellow{224, 182, 46};
    constexpr Rgb8 kPanel{65, 65, 64};
    constexpr Rgb8 kRed = insignia::kJpRed;
    using Eye = A6m2Eye;

    const auto ace = airframe_model(ModelId::Ki44, Look::Ace);
    for (const auto& [part, x] :
         {std::pair{Part::LeftWing, -11.6f}, std::pair{Part::RightWing, 1.8f}}) {
        CAPTURE(x);
        const float green = a6m2_cover(ace, Eye::Above, part, x, x + 9.8f, 1.7f, 6.0f, kGreen);
        CHECK(green > 0.55f);
        CHECK(green < 0.75f);
        const float metal = a6m2_cover(ace, Eye::Above, part, x, x + 9.8f, 1.7f, 6.0f, kMetal);
        CHECK(green + metal > 0.97f); // over the ailerons too (the rest is the yellow edge)
        CHECK(a6m2_cover(ace, Eye::Below, part, x, x + 9.8f, 1.5f, 6.6f, kGreen) < 0.01f);
    }
    CHECK(a6m2_shows(ace, Eye::Below, 0.0f, -3.0f, kMetal));
    // The tailplanes stay in primer; the fin and the rudder are green.
    for (const Eye eye : {Eye::Above, Eye::Below}) {
        CHECK(a6m2_both_wings(ace, eye, 2.0f, -7.0f, kFabric));
        CHECK(a6m2_both_wings(ace, eye, 2.0f, -8.3f, kFabric));
    }
    CHECK(a6m2_both_sides(ace, -11.1f, 0.5f, kGreen));
    // The red band edged white.
    CHECK(a6m2_all_round(ace, -4.32f, 0.0f, kWhite));
    CHECK(a6m2_all_round(ace, -4.5f, 0.0f, kRed));
    CHECK(a6m2_all_round(ace, -5.4f, 0.0f, kRed));
    CHECK(a6m2_all_round(ace, -5.58f, 0.0f, kWhite));
    CHECK(a6m2_spinners(ace, kRed) == 1);

    const auto plain = airframe_model(ModelId::Ki44);
    const auto tour = airframe_model(ModelId::Ki44, Look::Tour);
    CHECK(a6m2_blocks(tour, kGreen) == 0);
    CHECK(a6m2_blocks(tour, kFabric) == a6m2_blocks(plain, kFabric));
    CHECK(a6m2_both_sides(tour, -9.0f, 1.8f, kRed)); // the whole fin
    CHECK(a6m2_both_sides(tour, -9.9f, 2.9f, kRed));
    CHECK(a6m2_both_sides(tour, -10.2f, 2.0f, kFabric)); // not the rudder
    for (const float y : {7.2f, 7.65f}) {                // the flaps, under the black panel
        CAPTURE(y);
        CHECK(a6m2_both_sides(tour, y, 0.2f, kRed));
        CHECK(a6m2_both_wings(tour, Eye::Above, 1.4f, y, kRed));
        CHECK(a6m2_both_wings(tour, Eye::Below, 0.6f, y, kRed));
        CHECK(a6m2_shows(tour, Eye::Above, 0.0f, y, kPanel));
    }
    CHECK(a6m2_both_sides(tour, 7.8f, 0.2f, kMetal));
    CHECK(a6m2_all_round(tour, -5.3f, 0.0f, kRed));
    CHECK(a6m2_all_round(tour, -5.8f, 0.0f, kRed));
    CHECK(a6m2_all_round(tour, -5.1f, 0.0f, kMetal));
    CHECK(a6m2_both_wings(tour, Eye::Below, 2.5f, 6.0f, kRed)); // the doors, underneath only
    CHECK(a6m2_shows(tour, Eye::Below, 0.0f, 6.2f, kRed));
    CHECK(a6m2_both_wings(tour, Eye::Above, 2.5f, 6.0f, kMetal));
    CHECK(a6m2_spinners(tour, kYellow) == 1);

    for (const auto* m : {&ace, &tour}) { // the leading edges, x 1.3 to 5.0
        for (const Eye eye : {Eye::Above, Eye::Below}) {
            CHECK(a6m2_both_wings(*m, eye, 2.0f, 6.9f, kEdgeYellow));
            CHECK(a6m2_both_wings(*m, eye, 4.8f, 6.3f, kEdgeYellow));
            CHECK_FALSE(a6m2_shows(*m, eye, 5.2f, 6.3f, kEdgeYellow));
        }
    }

    // The Ace's discs are bordered but for those under the wings; the Tour's are the plain look's.
    const auto full = plane_model(ModelId::Ki44, Look::Ace);
    CHECK(a6m2_both_wings(full, Eye::Above, 8.0f, 4.75f, kRed));
    CHECK(a6m2_both_wings(full, Eye::Above, 6.53f, 4.75f, insignia::kJpWhite));
    CHECK(a6m2_both_wings(full, Eye::Below, 8.0f, 4.75f, kRed));
    CHECK_FALSE(a6m2_both_wings(full, Eye::Below, 6.53f, 4.75f, insignia::kJpWhite));
    CHECK(a6m2_both_sides(full, -2.8f, 0.0f, kRed));
    CHECK(a6m2_both_sides(full, -1.63f, 0.0f, insignia::kJpWhite));
    CHECK(a6m2_plain_discs(ModelId::Ki44, Look::Tour));
}

// ---- Ki61 ----

namespace {

// The colours of this plane's looks and the three after it (design/looks/jp.md, Colours).
constexpr Rgb8 kKi61Metal{182, 186, 192};
constexpr Rgb8 kKi61GreyGreen{177, 196, 177};
constexpr Rgb8 kKi61DarkGreen{50, 63, 51};
constexpr Rgb8 kKi61Black{65, 65, 64};
constexpr Rgb8 kKi61PropBrown{79, 58, 53};
constexpr Rgb8 kKi61Red{172, 58, 59};
constexpr Rgb8 kKi61White{236, 236, 232};
constexpr Rgb8 kKi61Orange{222, 127, 50};
constexpr Rgb8 kKi61Yellow{224, 182, 46};
constexpr Rgb8 kKi61NavyGreen{70, 77, 68};
constexpr Rgb8 kKi61NavyGrey{139, 136, 127};

// A plane seen straight on, 20 pixels to the u: which colour shows at a place on it.
struct Ki61Seen {
    static constexpr int kPx = 20;
    static constexpr int kHalf = 340; // 17 u
    std::vector<Block> m;
    Sprite side;
    Sprite top;

    explicit Ki61Seen(std::vector<Block> model)
        : m(std::move(model)),
          side(render_ortho(m, OrthoView::Side, 2 * kHalf, 2 * kHalf, 340.0f, 340.0f, 20.0f)),
          top(render_ortho(m, OrthoView::Top, 2 * kHalf, 2 * kHalf, 340.0f, 340.0f, 20.0f)) {}

    [[nodiscard]] const Block* block(const Sprite& s, float right, float up) const {
        const int id = s.block_at(kHalf + static_cast<int>(std::floor(right * kPx)),
                                  kHalf - 1 - static_cast<int>(std::floor(up * kPx)));
        return id >= 0 ? &m[static_cast<std::size_t>(id)] : nullptr;
    }
    // On the left side at (y, z).
    [[nodiscard]] Rgb8 at_side(float y, float z) const {
        const Block* b = block(side, -y, z);
        return b != nullptr ? b->colour : Rgb8{};
    }
    // From above at (x, y).
    [[nodiscard]] Rgb8 at_top(float x, float y) const {
        const Block* b = block(top, x, y);
        return b != nullptr ? b->colour : Rgb8{};
    }
    // Where along the left side at height z, from y `from` back to `to`, runs of `c` begin.
    [[nodiscard]] std::vector<float> runs(Rgb8 c, float z, float from, float to) const {
        std::vector<float> out;
        bool in = false;
        for (float y = from; y > to; y -= 0.05f) {
            const bool now = at_side(y, z) == c;
            if (now && !in) {
                out.push_back(y);
            }
            in = now;
        }
        return out;
    }
    // The share of the wings seen from above in `c`, marks and all.
    [[nodiscard]] float wing_share(Rgb8 c) const {
        int all = 0;
        int in = 0;
        for (const auto id : top.block) {
            if (id < 0) {
                continue;
            }
            const Block& b = m[static_cast<std::size_t>(id)];
            if (b.part == Part::LeftWing || b.part == Part::RightWing) {
                ++all;
                in += b.colour == c ? 1 : 0;
            }
        }
        return static_cast<float>(in) / static_cast<float>(std::max(1, all));
    }
};

// How many blocks, but for the spinner and the insignia, are `c`.
int ki61_count(const std::vector<Block>& m, Rgb8 c) {
    return static_cast<int>(std::count_if(m.begin(), m.end(), [c](const Block& b) {
        return b.colour == c && !b.spinner && !b.plate;
    }));
}

// How many pixels of `c` the wings' insignia show from above, or from below, over eight headings.
int ki61_wing_marks(const std::vector<Block>& m, Rgb8 c, bool below) {
    int n = 0;
    for (int h = 0; h < 8; ++h) {
        const Pose pose{45.0f * static_cast<float>(h), 0.0f, below ? 180.0f : 0.0f};
        const Sprite s = render_model(m, pose, 96, 96, 48.0f, 48.0f);
        for (const auto id : s.block) {
            if (id >= 0) {
                const Block& b = m[static_cast<std::size_t>(id)];
                const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
                n += b.plate && b.colour == c && wing ? 1 : 0;
            }
        }
    }
    return n;
}

void ki61_check_spinner(ModelId id, Look look, Rgb8 colour) {
    int spinners = 0;
    for (const Block& b : airframe_model(id, look)) {
        if (b.spinner) {
            ++spinners;
            CHECK(b.colour == colour);
        }
    }
    CHECK(spinners == 1);
}

// The look is a coat on the plain plane: its outline is the same, but for a pixel here and there,
// and it isn't many more blocks.
void ki61_check_coat(ModelId id, Look look) {
    CAPTURE(static_cast<int>(look));
    const std::vector<Block> plain = airframe_model(id);
    const std::vector<Block> m = airframe_model(id, look);
    CHECK(m.size() <= 2 * plain.size());
    for (int h = 0; h < 8; ++h) {
        CAPTURE(h);
        const Pose pose{45.0f * static_cast<float>(h), 0.0f, 0.0f};
        const Sprite a = render_model(plain, pose, 96, 96, 48.0f, 48.0f);
        const Sprite b = render_model(m, pose, 96, 96, 48.0f, 48.0f);
        int differ = 0;
        for (std::size_t i = 0; i < a.block.size(); ++i) {
            differ += (a.block[i] >= 0) != (b.block[i] >= 0) ? 1 : 0;
        }
        CHECK(differ <= 6);
    }
}

// The yellow leading edges: on both wings alike, from x `in` to `out`, half a u deep behind the
// edge, at y `front` half way along.
void ki61_check_leading_edges(const Ki61Seen& v, float in, float out, float front) {
    const float mid = 0.5f * (in + out);
    for (const float side : {-1.0f, 1.0f}) {
        CAPTURE(side);
        CHECK(v.at_top(side * mid, front - 0.1f) == kKi61Orange);
        CHECK(v.at_top(side * mid, front - 0.4f) == kKi61Orange);
        CHECK_FALSE(v.at_top(side * mid, front - 0.7f) == kKi61Orange);
    }
    for (const Block& b : v.m) {
        if (b.colour == kKi61Orange && !b.plate) {
            for (const Vec3& c : b.corners) {
                CHECK(std::abs(c.x) >= in - 0.01f);
                CHECK(std::abs(c.x) <= out + 0.01f);
            }
        }
    }
}

} // namespace

TEST_CASE("Japan's looks: the Ki-61's Ace is rough green over bare metal with a wide white band") {
    const Ki61Seen v(plane_model(ModelId::Ki61, Look::Ace));
    ki61_check_coat(ModelId::Ki61, Look::Ace);
    ki61_check_spinner(ModelId::Ki61, Look::Ace, kKi61PropBrown);
    // Mostly green on top, bare metal showing through it, on both wings; none of the grey-green.
    CHECK(ki61_count(v.m, kKi61GreyGreen) == 0);
    CHECK(v.wing_share(kKi61DarkGreen) > 0.6f);
    CHECK(v.wing_share(kKi61Metal) > 0.1f);
    CHECK(v.wing_share(kKi61Metal) < 0.3f);
    // Underneath, bare metal: the belly and the radiator.
    CHECK(v.at_side(3.8f, 0.5f) == kKi61DarkGreen);
    CHECK(v.at_side(7.0f, -1.1f) == kKi61Metal);
    CHECK(v.at_side(0.5f, -1.6f) == kKi61Metal);
    // The wide band behind the cockpit, edged red, over the spine too, and the thin one behind the
    // disc.
    for (const float z : {-0.2f, 0.6f, 1.8f}) {
        CAPTURE(z);
        CHECK(v.at_side(-0.6f, z) == kKi61White);
        CHECK(v.at_side(-1.4f, z) == kKi61White);
        CHECK(v.at_side(-1.58f, z) == kKi61Red);
        CHECK_FALSE(v.at_side(-1.75f, z) == kKi61Red);
    }
    CHECK(v.at_side(-5.75f, 0.3f) == kKi61White);
    CHECK_FALSE(v.at_side(-5.45f, 0.0f) == kKi61White);
    ki61_check_leading_edges(v, 1.3f, 5.5f, 5.56f);
    // The discs bordered on the body and the wings' tops, not underneath.
    CHECK(v.at_side(-3.8f, 0.35f) == kKi61Red);
    CHECK(ki61_wing_marks(v.m, kKi61White, false) > 0);
    CHECK(ki61_wing_marks(v.m, kKi61White, true) == 0);
    CHECK(ki61_wing_marks(v.m, kKi61Red, true) > 0);
}

TEST_CASE("Japan's looks: the Ki-61's Tour Complete is dark green all over with one white band") {
    const Ki61Seen v(plane_model(ModelId::Ki61, Look::Tour));
    ki61_check_coat(ModelId::Ki61, Look::Tour);
    ki61_check_spinner(ModelId::Ki61, Look::Tour, kKi61PropBrown);
    // Nothing of the plain paint left: no metal, no grey-green, no anti-glare panel.
    for (const Rgb8 c : {kKi61Metal, kKi61GreyGreen, kKi61Black}) {
        CHECK(ki61_count(v.m, c) == 0);
    }
    CHECK(v.at_top(0.0f, 7.0f) == kKi61DarkGreen);
    CHECK(v.runs(kKi61White, 0.0f, -4.95f, -9.0f).size() == 1u);
    CHECK(v.at_side(-5.9f, 0.3f) == kKi61White);
    CHECK_FALSE(v.at_side(-0.8f, 0.3f) == kKi61White); // not the Ace's
    ki61_check_leading_edges(v, 1.3f, 5.5f, 5.56f);
    CHECK(ki61_wing_marks(v.m, kKi61White, false) > 0);
    CHECK(ki61_wing_marks(v.m, kKi61White, true) == 0);
}

// ---- A6M5 ----

TEST_CASE("Japan's looks: the A6M5's Ace has three yellow slashes behind a plain disc") {
    const Ki61Seen v(plane_model(ModelId::A6M5, Look::Ace));
    ki61_check_coat(ModelId::A6M5, Look::Ace);
    ki61_check_spinner(ModelId::A6M5, Look::Ace, kKi61NavyGreen);
    // The plain green over grey stays.
    CHECK(ki61_count(v.m, kKi61NavyGreen) ==
          ki61_count(airframe_model(ModelId::A6M5), kKi61NavyGreen));
    // Three slashes at any height, all behind the disc, leaning forward at the top.
    const auto low = v.runs(kKi61Yellow, -0.6f, 0.0f, -7.0f);
    const auto high = v.runs(kKi61Yellow, 0.9f, 0.0f, -7.0f);
    REQUIRE(low.size() == 3u);
    REQUIRE(high.size() == 3u);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(high[i] < -2.3f);
        CHECK(high[i] - low[i] > 0.4f);
        CHECK(high[i] - low[i] < 0.9f);
    }
    CHECK(v.at_side(-1.35f, 0.0f) == kKi61Red);
    ki61_check_leading_edges(v, 1.6f, 7.0f, 6.88f);
    // No white borders anywhere: every plate of the insignia is red.
    CHECK(std::all_of(v.m.begin(), v.m.end(),
                      [](const Block& b) { return !b.plate || b.colour == insignia::kJpRed; }));
    CHECK(ki61_wing_marks(v.m, kKi61Red, false) > 0);
    CHECK(ki61_wing_marks(v.m, kKi61Red, true) > 0);
}

TEST_CASE("Japan's looks: the A6M5's Tour Complete has two white bands across its tail") {
    const Ki61Seen v(plane_model(ModelId::A6M5, Look::Tour));
    ki61_check_coat(ModelId::A6M5, Look::Tour);
    ki61_check_spinner(ModelId::A6M5, Look::Tour, kKi61NavyGreen);
    CHECK(ki61_count(v.m, kKi61Yellow) == 0);
    // Across the fin and the rudder, with green over, between and under them.
    for (const float y : {-8.2f, -9.5f, -10.2f}) {
        CAPTURE(y);
        CHECK(v.at_side(y, 1.4f) == kKi61White);
        CHECK(v.at_side(y, 2.1f) == kKi61NavyGreen);
        CHECK(v.at_side(y, 2.6f) == kKi61White);
    }
    CHECK(v.at_side(-9.0f, 3.0f) == kKi61White);
    CHECK(v.at_side(-9.0f, 3.4f) == kKi61NavyGreen);
    ki61_check_leading_edges(v, 1.6f, 7.0f, 6.88f);
    // The plain insignia, plate for plate.
    const auto plates = [](const std::vector<Block>& m) {
        std::vector<Rgb8> out;
        for (const Block& b : m) {
            if (b.plate) {
                out.push_back(b.colour);
            }
        }
        return out;
    };
    CHECK(plates(v.m) == plates(plane_model(ModelId::A6M5)));
}

// ---- Ki84 ----

TEST_CASE("Japan's looks: the Ki-84's Ace is a green and brown mottle over bare metal") {
    constexpr Rgb8 kOlive{89, 84, 75};
    constexpr Rgb8 kMottleBrown{98, 78, 58};
    const Ki61Seen v(plane_model(ModelId::Ki84, Look::Ace));
    ki61_check_coat(ModelId::Ki84, Look::Ace);
    ki61_check_spinner(ModelId::Ki84, Look::Ace, {83, 86, 64});
    CHECK(ki61_count(v.m, kOlive) == 0);
    CHECK(ki61_count(v.m, kKi61NavyGrey) == 0); // its undersides bare metal
    // Of the paint seen from above, about half is green and a quarter each brown and metal.
    const auto seen = [&v](Rgb8 c) {
        return static_cast<float>(
            std::count_if(v.top.block.begin(), v.top.block.end(), [&v, c](auto id) {
                return id >= 0 && !v.m[static_cast<std::size_t>(id)].plate &&
                       v.m[static_cast<std::size_t>(id)].colour == c;
            }));
    };
    const float all = seen(kKi61DarkGreen) + seen(kMottleBrown) + seen(kKi61Metal);
    CHECK(seen(kKi61DarkGreen) / all == doctest::Approx(0.525).epsilon(0.06));
    CHECK(seen(kMottleBrown) / all == doctest::Approx(0.225).epsilon(0.12));
    CHECK(seen(kKi61Metal) / all == doctest::Approx(0.225).epsilon(0.12));
    // The mottle's on the body, the fin and the tailplane too.
    for (const Part part : {Part::Engine, Part::Fuselage, Part::Tail}) {
        for (const Rgb8 c : {kMottleBrown, kKi61Metal}) {
            CHECK(std::any_of(v.m.begin(), v.m.end(), [part, c](const Block& b) {
                return b.detail && b.part == part && b.colour == c;
            }));
        }
    }
    // Along the spine no patch lies square across the top, from shoulder to shoulder: ahead of the
    // hood, and behind it to the fin.
    for (float y = 10.0f; y > -7.5f; y -= 0.1f) {
        if (y > -1.6f && y < 4.2f) {
            continue; // the hood
        }
        CAPTURE(y);
        const float half = y > 0.0f ? 1.6f : 0.8f;
        int patch = 0;
        int at = 0;
        for (float x = -half; x <= half; x += 0.1f) {
            const Rgb8 c = v.at_top(x, y);
            patch += c == kMottleBrown || c == kKi61Metal ? 1 : 0;
            ++at;
        }
        CHECK(patch < at);
    }
    ki61_check_leading_edges(v, 1.9f, 7.0f, 6.99f);
    // As plain: borders on top, none underneath, and every bit of the discs clear of the mottle.
    const Ki61Seen plain(plane_model(ModelId::Ki84));
    const auto marks = [](const Ki61Seen& p, const Sprite& s, Rgb8 c) {
        return static_cast<int>(std::count_if(s.block.begin(), s.block.end(), [&p, c](auto id) {
            return id >= 0 && p.m[static_cast<std::size_t>(id)].plate &&
                   p.m[static_cast<std::size_t>(id)].colour == c;
        }));
    };
    for (const Rgb8 c : {kKi61Red, kKi61White}) {
        CHECK(marks(v, v.top, c) == doctest::Approx(marks(plain, plain.top, c)).epsilon(0.02));
        CHECK(marks(v, v.side, c) == doctest::Approx(marks(plain, plain.side, c)).epsilon(0.02));
    }
    CHECK(ki61_wing_marks(v.m, kKi61White, false) > 0);
    CHECK(ki61_wing_marks(v.m, kKi61White, true) == 0);
}

TEST_CASE("Japan's looks: the Ki-84's Tour Complete has a yellow tail, sweep and spinner") {
    constexpr Rgb8 kOlive{89, 84, 75};
    const Ki61Seen v(plane_model(ModelId::Ki84, Look::Tour));
    ki61_check_coat(ModelId::Ki84, Look::Tour);
    ki61_check_spinner(ModelId::Ki84, Look::Tour, kKi61Yellow);
    // The whole rudder, the fin's front edge and its round top; the fin's middle stays olive.
    CHECK(v.at_side(-11.5f, 0.9f) == kKi61Yellow);
    CHECK(v.at_side(-11.5f, 2.2f) == kKi61Yellow);
    CHECK(v.at_side(-11.2f, 3.4f) == kKi61Yellow);
    CHECK(v.at_side(-10.4f, 4.0f) == kKi61Yellow);
    CHECK(v.at_side(-9.0f, 2.5f) == kKi61Yellow);
    CHECK(v.at_side(-10.4f, 2.4f) == kOlive);
    // The sweep: a point behind the disc, wider and wider to the rudder.
    const auto depth = [&v](float y) {
        int n = 0;
        for (float z = -1.5f; z < 1.45f; z += 0.05f) {
            n += v.at_side(y, z) == kKi61Yellow ? 1 : 0;
        }
        return n;
    };
    CHECK(depth(-3.0f) == 0);
    CHECK(depth(-4.5f) > 0);
    CHECK(depth(-6.2f) > depth(-4.5f));
    CHECK(depth(-10.7f) > depth(-6.2f));
    CHECK(v.at_side(-10.7f, 0.3f) == kKi61Yellow); // down to the belly there
    CHECK(v.at_side(-6.2f, 0.1f) == kOlive);
    ki61_check_leading_edges(v, 1.9f, 7.0f, 6.99f);
    CHECK(ki61_wing_marks(v.m, kKi61White, false) > 0);
    CHECK(ki61_wing_marks(v.m, kKi61White, true) == 0);
}

// ---- N1K2 ----

TEST_CASE("Japan's looks: the N1K2-J's Ace has two yellow slashes ahead of its ringed disc") {
    const Ki61Seen v(plane_model(ModelId::N1K2, Look::Ace));
    ki61_check_coat(ModelId::N1K2, Look::Ace);
    ki61_check_spinner(ModelId::N1K2, Look::Ace, kKi61NavyGreen);
    CHECK(ki61_count(v.m, kKi61NavyGreen) ==
          ki61_count(airframe_model(ModelId::N1K2), kKi61NavyGreen));
    // Two at the top, further back at the bottom, right round the belly.
    const auto high = v.runs(kKi61Yellow, 1.7f, 0.0f, -8.0f);
    REQUIRE(high.size() == 2u);
    CHECK(high[0] == doctest::Approx(-1.38f).epsilon(0.08));
    CHECK(high[1] == doctest::Approx(-2.33f).epsilon(0.08));
    const auto low = v.runs(kKi61Yellow, -1.2f, -2.7f, -8.0f);
    REQUIRE(low.size() == 2u);
    CHECK(low[0] < high[0] - 1.2f);
    CHECK(low[1] < high[1] - 1.2f);
    // The second passes under the disc's front edge: the disc is whole.
    CHECK(v.at_side(-3.4f, 0.25f) == kKi61Red);
    CHECK(v.at_side(-3.25f, 0.25f) == kKi61White);
    ki61_check_leading_edges(v, 1.7f, 8.4f, 6.58f);
    // As plain: the border on the body only.
    CHECK(ki61_wing_marks(v.m, kKi61White, false) == 0);
    CHECK(ki61_wing_marks(v.m, kKi61Red, false) > 0);
}

TEST_CASE("Japan's looks: the N1K2-J's Tour Complete is orange with a black panel on its nose") {
    const Ki61Seen v(plane_model(ModelId::N1K2, Look::Tour));
    ki61_check_coat(ModelId::N1K2, Look::Tour);
    ki61_check_spinner(ModelId::N1K2, Look::Tour, kKi61Orange);
    for (const Rgb8 c : {kKi61NavyGreen, kKi61Metal}) {
        CHECK(ki61_count(v.m, c) == 0);
    }
    // The panel, from the cowling's lip to the windscreen, 0.9 u to each side.
    for (const float y : {9.9f, 8.5f, 7.0f, 4.7f}) {
        CAPTURE(y);
        CHECK(v.at_top(0.0f, y) == kKi61Black);
        CHECK(v.at_top(-0.8f, y) == kKi61Black);
        CHECK(v.at_top(0.8f, y) == kKi61Black);
        CHECK(v.at_top(1.05f, y) == kKi61Orange);
    }
    CHECK(v.at_top(0.0f, -3.0f) == kKi61Orange);
    // Bordered discs in all six places.
    CHECK(v.at_side(-4.5f, 0.25f) == kKi61Red);
    CHECK(v.at_side(-3.25f, 0.25f) == kKi61White);
    CHECK(ki61_wing_marks(v.m, kKi61White, false) > 0);
    CHECK(ki61_wing_marks(v.m, kKi61White, true) > 0);
}
