#include "core/look.hpp"

#include <algorithm>
#include <cstddef>
#include <ostream>
#include <string_view>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/insignia.hpp"
#include "core/planes.hpp"

// The US line's looks, one by one (#290, design/looks/us.md): what test_looks.cpp's shared checks
// don't cover. Each look's name and year, its spinner, the colours of its paint, and where its
// insignia go and in whose colours, as the owner approved them.

using namespace wof;

namespace {

// The looks' colours (design/looks/us.md), as the paint and insignia use them.
constexpr Rgb8 kOliveDrab{81, 76, 64};
constexpr Rgb8 kOliveDrabLifted{101, 94, 76};
constexpr Rgb8 kNeutralGrey{112, 120, 127};
constexpr Rgb8 kArmyYellow{224, 182, 46};
constexpr Rgb8 kSilver{182, 186, 192};
constexpr Rgb8 kBlue{44, 82, 148};
constexpr Rgb8 kRed{196, 36, 40};
constexpr Rgb8 kWhite{236, 236, 232};
constexpr Rgb8 kBlack{30, 30, 30};
constexpr Rgb8 kStripeBlack{34, 34, 32};
constexpr Rgb8 kP51dBlack{32, 32, 32};
constexpr Rgb8 kDarkEarth{116, 95, 70};
constexpr Rgb8 kDarkGreen{72, 72, 55};
constexpr Rgb8 kSky{187, 201, 165};
constexpr Rgb8 kLightGray{176, 174, 170};
constexpr Rgb8 kBlueGray{99, 125, 139};
constexpr Rgb8 kSeaBlue{58, 64, 72};
constexpr Rgb8 kIntermediateBlue{100, 112, 129};
constexpr Rgb8 kNavyWhite{236, 232, 224};
constexpr Rgb8 kGlossySeaBlue{30, 42, 62};
constexpr Rgb8 kMiddleStone{176, 142, 86};
constexpr Rgb8 kAzure{104, 138, 176};
constexpr Rgb8 kWillowGreen{96, 140, 90};
constexpr Rgb8 kHazeTop{88, 112, 150};
constexpr Rgb8 kHazeUnder{132, 156, 184};
constexpr Rgb8 kExtraDarkSeaGrey{72, 82, 92};
constexpr Rgb8 kDarkSlateGrey{78, 90, 76};

// Where an insignia's plates lie.
struct Places {
    int left_wing = 0;
    int right_wing = 0;
    int left_side = 0;  // the body's left side (x < 0)
    int right_side = 0; // and its right
    int fin = 0;        // a middle-line fin (the baker nudges these as the blade)
};

// One look: its name and year, its spinner, colours its paint must and mustn't have, and its
// insignia: colours they must and mustn't have, where they must be, and whether the fin has any.
struct Expect {
    PlaneId plane;
    Look look;
    std::string_view name;
    int year;
    Rgb8 spinner;
    std::vector<Rgb8> paint;
    std::vector<Rgb8> no_paint;
    std::vector<Rgb8> marks;
    std::vector<Rgb8> no_marks;
    bool body;   // insignia on both sides of the body
    bool both;   // on both wings
    bool on_fin; // on the fin (rudder stripes, a fin flash)
};

const insignia::RafColours& kRaf = insignia::kRafDull;

const std::vector<Expect>& expected() {
    using insignia::kUsBlue;
    using insignia::kUsRed;
    using insignia::kUsWhite;
    static const std::vector<Expect> k{
        // P-12E: the pre-war Army set; the Navy's without its rudder stripes.
        {PlaneId::P12E,
         Look::Ace,
         "6TH PURSUIT SQN",
         1934,
         kSilver,
         {kRed, kWhite},
         {},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         false,
         true,
         true},
        {PlaneId::P12E,
         Look::Tour,
         "NAVY F4B-4, VF-3B",
         1934,
         kSilver,
         {kSilver, kArmyYellow, kRed, kBlack},
         {},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         false,
         true,
         false},
        // P-26A: as plain.
        {PlaneId::P26A,
         Look::Ace,
         "34TH ATTACK SQN",
         1935,
         kSilver,
         {kWhite, kStripeBlack},
         {},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         false,
         true,
         true},
        {PlaneId::P26A,
         Look::Tour,
         "AIR CORPS BLUE/YELLOW 1934",
         1934,
         kSilver,
         {kBlue, kArmyYellow},
         {},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         false,
         true,
         true},
        // P-36A: as plain; Pearl Harbor's 1941 set, no stripes.
        {PlaneId::P36A,
         Look::Ace,
         "20TH PG COMMANDER",
         1938,
         kSilver,
         {kRed, kArmyYellow, kBlue, kStripeBlack},
         {},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         false,
         true,
         true},
        {PlaneId::P36A,
         Look::Tour,
         "PEARL HARBOR 1941",
         1941,
         kOliveDrab,
         {kOliveDrab, kNeutralGrey},
         {kSilver},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         true,
         true,
         false},
        // P-40B: China's sun on both wings, nothing else; (c) as plain.
        {PlaneId::P40B,
         Look::Ace,
         "FLYING TIGERS",
         1942,
         kDarkGreen,
         {kDarkEarth, kDarkGreen, kLightGray, kRed, kWhite, kBlack},
         {kOliveDrab},
         {insignia::kRocBlue, insignia::kRocWhite},
         {kUsRed},
         false,
         true,
         false},
        {PlaneId::P40B,
         Look::Tour,
         "WHITE BANDS, LIFTED OLIVE DRAB",
         1941,
         kOliveDrabLifted,
         {kOliveDrabLifted, kWhite},
         {kOliveDrab},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         true,
         true,
         false},
        // P-40E: the star alone; No. 112 Squadron's RAF set.
        {PlaneId::P40E,
         Look::Ace,
         "ALEUTIAN TIGERS",
         1942,
         kOliveDrab,
         {kArmyYellow, kBlack},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::P40E,
         Look::Tour,
         "NO. 112 SQN KITTYHAWK",
         1942,
         kRed,
         {kMiddleStone, kAzure, kDarkEarth, kRed, kWhite, kBlack},
         {kOliveDrab},
         {kRaf.red, kRaf.white, kRaf.blue, kRaf.yellow},
         {kUsBlue, kUsRed},
         true,
         true,
         true},
        // F4F-4: the 1943 star and bar; the pre-war type A in all four wing places, and the
        // Neutrality Patrol's on the forward fuselage, at its real place under the wing's root.
        {PlaneId::F4F4,
         Look::Ace,
         "1943 TRI-COLOUR",
         1943,
         kSilver,
         {kSeaBlue, kIntermediateBlue, kNavyWhite},
         {kBlueGray, kLightGray},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::F4F4,
         Look::Tour,
         "PRE-WAR YELLOW WINGS, VF-4",
         1940,
         kSilver,
         {kSilver, kArmyYellow, kWillowGreen, kRed},
         {kBlueGray, kLightGray},
         {kUsBlue, kUsWhite, kUsRed},
         {},
         true,
         true,
         false},
        // P-38F: Marge's star and bar; the F-5A as plain.
        {PlaneId::P38F,
         Look::Ace,
         "MARGE, R.I. BONG",
         1944,
         kRed,
         {kSilver, kRed},
         {kOliveDrab, kNeutralGrey},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::P38F,
         Look::Tour,
         "F-5A PHOTO LIGHTNING",
         1943,
         kHazeTop,
         {kHazeTop, kHazeUnder},
         {kOliveDrab, kNeutralGrey},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        // P-47D: as plain.
        {PlaneId::P47D,
         Look::Ace,
         "348TH FG, NEW GUINEA",
         1943,
         kOliveDrab,
         {kWhite},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::P47D,
         Look::Tour,
         "1943 ETO WHITE BANDS",
         1943,
         kOliveDrab,
         {kWhite},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        // F6F-3: the Fleet Air Arm's RAF set; Glossy Sea Blue as plain.
        {PlaneId::F6F3,
         Look::Ace,
         "FAA HELLCAT I, 800 SQN",
         1944,
         kSilver,
         {kExtraDarkSeaGrey, kDarkSlateGrey, kSky, kWhite, kBlack},
         {kSeaBlue, kIntermediateBlue},
         {kRaf.red, kRaf.white, kRaf.blue, kRaf.yellow},
         {kUsBlue, kUsWhite},
         true,
         true,
         true},
        {PlaneId::F6F3,
         Look::Tour,
         "GLOSSY SEA BLUE",
         1945,
         kSilver,
         {kGlossySeaBlue},
         {kSeaBlue, kIntermediateBlue, kNavyWhite},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        // P-51B: as plain.
        {PlaneId::P51B,
         Look::Ace,
         "RED TAILS P-51C",
         1944,
         kRed,
         {kRed, kArmyYellow, kOliveDrab},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::P51B,
         Look::Tour,
         "4TH FG NATURAL METAL",
         1944,
         kRed,
         {kSilver, kRed, kOliveDrab},
         {kNeutralGrey},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        // F4U-1D: as plain.
        {PlaneId::F4U1D,
         Look::Ace,
         "VMF-312 CHECKERBOARDS",
         1945,
         kBlack,
         {kGlossySeaBlue, kRed, kWhite},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::F4U1D,
         Look::Tour,
         "WHITE BANDS ON TRI-COLOUR",
         1944,
         kBlack,
         {kSeaBlue, kIntermediateBlue, kNavyWhite, kWhite},
         {kGlossySeaBlue},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        // P-51D: as plain.
        {PlaneId::P51D,
         Look::Ace,
         "JUNE 1944 STRIPES",
         1944,
         kSilver,
         {kWhite, kP51dBlack},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
        {PlaneId::P51D,
         Look::Tour,
         "RED TAILS",
         1944,
         kRed,
         {kRed, kArmyYellow},
         {},
         {kUsBlue, kUsWhite},
         {kUsRed},
         true,
         true,
         false},
    };
    return k;
}

bool has(const std::vector<Block>& m, Rgb8 c) {
    return std::any_of(m.begin(), m.end(), [c](const Block& b) { return b.colour == c; });
}

// The blocks plane_model() adds to the look's airframe: its insignia.
std::vector<Block> marks_of(ModelId id, Look look) {
    const std::vector<Block> all = plane_model(id, look);
    const std::size_t n = airframe_model(id, look).size();
    return {all.begin() + static_cast<std::ptrdiff_t>(n), all.end()};
}

Places places_of(const std::vector<Block>& marks) {
    Places p;
    for (const Block& b : marks) {
        float x = 0.0f;
        for (const Vec3& c : b.corners) {
            x += c.x / 8.0f;
        }
        if (b.blade > 0.0f) {
            ++p.fin;
        } else if (b.part == Part::LeftWing) {
            ++p.left_wing;
        } else if (b.part == Part::RightWing) {
            ++p.right_wing;
        } else if (x < 0.0f) {
            ++p.left_side;
        } else {
            ++p.right_side;
        }
    }
    return p;
}

} // namespace

TEST_CASE("US looks: each look's name and year, as the owner named them (#290)") {
    for (const Expect& e : expected()) {
        CAPTURE(e.name);
        const LookInfo info = look_info(e.plane, e.look);
        CHECK(info.name == e.name);
        CHECK(info.year == e.year);
    }
    // No apostrophes or ampersands: the 3x5 letters have neither.
    for (const Expect& e : expected()) {
        CHECK(e.name.find_first_of("'&") == std::string_view::npos);
    }
}

TEST_CASE("US looks: each look's real spinner, on the spinner alone (#294)") {
    for (const Expect& e : expected()) {
        CAPTURE(e.name);
        const ModelId id = plane_type(e.plane).model;
        int spinners = 0;
        for (const Block& b : airframe_model(id, e.look)) {
            if (b.spinner) {
                ++spinners;
                CHECK(b.colour == e.spinner);
            }
        }
        CHECK(spinners > 0);
    }
}

TEST_CASE("US looks: each look's paint, in its scheme's colours (#290)") {
    for (const Expect& e : expected()) {
        CAPTURE(e.name);
        const std::vector<Block> m = airframe_model(plane_type(e.plane).model, e.look);
        for (const Rgb8 c : e.paint) {
            CAPTURE(static_cast<int>(c.r));
            CAPTURE(static_cast<int>(c.g));
            CAPTURE(static_cast<int>(c.b));
            CHECK(has(m, c));
        }
        for (const Rgb8 c : e.no_paint) {
            CAPTURE(static_cast<int>(c.r));
            CAPTURE(static_cast<int>(c.g));
            CAPTURE(static_cast<int>(c.b));
            CHECK_FALSE(has(m, c));
        }
    }
}

TEST_CASE("US looks: each look wears its real insignia: its air force's, of its year, in their "
          "places (#294)") {
    for (const Expect& e : expected()) {
        CAPTURE(e.name);
        const std::vector<Block> marks = marks_of(plane_type(e.plane).model, e.look);
        REQUIRE_FALSE(marks.empty());
        for (const Block& b : marks) {
            CHECK(b.plate);
            CHECK(b.detail);
            CHECK_FALSE(b.spinner);
        }
        for (const Rgb8 c : e.marks) {
            CHECK(has(marks, c));
        }
        for (const Rgb8 c : e.no_marks) {
            CHECK_FALSE(has(marks, c));
        }
        const Places p = places_of(marks);
        CHECK((p.left_side > 0 && p.right_side > 0) == e.body);
        if (!e.body) {
            CHECK(p.left_side + p.right_side == 0);
        }
        CHECK(p.left_wing > 0);
        CHECK(p.right_wing > 0);
        CHECK((p.fin > 0) == e.on_fin);
    }
}

TEST_CASE("US looks: the looks that wear their plain look's insignia lay every one of them") {
    const std::vector<Expect>& all = expected();
    for (const Expect& e : all) {
        const ModelId id = plane_type(e.plane).model;
        const bool as_plain = e.plane == PlaneId::P26A || e.plane == PlaneId::P47D ||
                              e.plane == PlaneId::P51B || e.plane == PlaneId::F4U1D ||
                              e.plane == PlaneId::P51D ||
                              (e.plane == PlaneId::P12E && e.look == Look::Ace) ||
                              (e.plane == PlaneId::P36A && e.look == Look::Ace) ||
                              (e.plane == PlaneId::P40B && e.look == Look::Tour) ||
                              (e.plane == PlaneId::P38F && e.look == Look::Tour) ||
                              (e.plane == PlaneId::F6F3 && e.look == Look::Tour);
        if (!as_plain) {
            continue;
        }
        CAPTURE(e.name);
        std::vector<Block> m = airframe_model(id, e.look);
        const std::size_t n = m.size();
        CHECK(insignia::lay(m, insignia::plain_insignia(id)) == 0);
        // plane_model() lays exactly that set.
        const std::vector<Block> flown = plane_model(id, e.look);
        REQUIRE(flown.size() == m.size());
        for (std::size_t i = n; i < m.size(); ++i) {
            CHECK(flown[i].colour == m[i].colour);
            CHECK(flown[i].corners == m[i].corners);
        }
    }
}

TEST_CASE("US looks: the Navy F4B-4 without the Army's rudder stripes, Marge's bars, the "
          "Corsair's tri-colour coats") {
    // The P-12E's Navy look: no Army rudder stripes on the fin, and the top wing still yellow.
    CHECK(places_of(marks_of(ModelId::P12, Look::Tour)).fin == 0);
    CHECK(places_of(marks_of(ModelId::P12, Look::Plain)).fin > 0);
    CHECK(has(airframe_model(ModelId::P12, Look::Tour), kArmyYellow));
    // The P-38F's Marge: the star and bar adds the bars to the plain look's stars.
    CHECK(marks_of(ModelId::P38, Look::Ace).size() > marks_of(ModelId::P38, Look::Plain).size());
    // The F4U-1D's tri-colour look keeps its plain airframe's structure and adds the scheme's
    // coats: more blocks than plain, none of them structure.
    const std::vector<Block> plain = airframe_model(ModelId::Corsair);
    const std::vector<Block> tri = airframe_model(ModelId::Corsair, Look::Tour);
    CHECK(tri.size() > plain.size());
    const auto structure = [](const std::vector<Block>& m) {
        return std::count_if(m.begin(), m.end(),
                             [](const Block& b) { return !b.detail && !b.plate; });
    };
    CHECK(structure(tri) == structure(plain));
}
