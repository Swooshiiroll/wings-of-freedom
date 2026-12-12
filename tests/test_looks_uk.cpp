#include "core/look.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string_view>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/insignia.hpp"
#include "core/planes.hpp"
#include "core/raster.hpp"

// The UK line's looks, one by one (#290, design/looks/uk.md): what test_looks.cpp's shared checks
// don't cover (each look's colours, marks and spinner, and its insignia, as the owner approved
// them).

using namespace wof;

namespace {

// The models' colours (core/fighter.cpp) and the looks' (core/looks_uk.inc).
constexpr Rgb8 kSky{187, 201, 165};
constexpr Rgb8 kNight{40, 43, 47};
constexpr Rgb8 kDarkEarth{116, 95, 70};
constexpr Rgb8 kDarkGreen{72, 72, 55};
constexpr Rgb8 kOceanGrey{97, 106, 110};
constexpr Rgb8 kMediumSeaGrey{142, 155, 156};
constexpr Rgb8 kUkSilver{196, 200, 206};
constexpr Rgb8 kUkMetal{226, 229, 232};
constexpr Rgb8 kSilver{182, 186, 192};
constexpr Rgb8 kSilverDark{128, 132, 140};
constexpr Rgb8 kUkStrut{140, 144, 150};
constexpr Rgb8 kDark{44, 44, 42};
constexpr Rgb8 kWhite{236, 236, 232};
constexpr Rgb8 kBlack{30, 30, 30};
constexpr Rgb8 kUnderWhite{230, 230, 225};
constexpr Rgb8 kMiddleStone{172, 124, 66};
constexpr Rgb8 kAzure{96, 136, 180};
constexpr Rgb8 kExtraDarkSeaGrey{86, 97, 100};
constexpr Rgb8 kDarkSlateGrey{76, 86, 72};
constexpr Rgb8 kMunichEarth{104, 84, 58};
constexpr Rgb8 kMunichGreen{64, 76, 46};
constexpr Rgb8 kMunichBlack{34, 34, 34};
constexpr Rgb8 kMunichWhite{226, 226, 222};
constexpr Rgb8 kFlightYellow{232, 190, 40};
constexpr Rgb8 k17SqnBlue{36, 56, 140};
constexpr Rgb8 k72SqnRed{200, 36, 36};
constexpr Rgb8 k72SqnBlue{36, 64, 160};
constexpr Rgb8 kSkyBlue{150, 186, 206};
constexpr Rgb8 kMarkYellow{224, 176, 48};

// Each plane's looks: names, years and spinners.
struct Expected {
    PlaneId plane;
    ModelId model;
    std::string_view ace;
    int ace_year;
    Rgb8 ace_spinner;
    std::string_view tour;
    int tour_year;
    Rgb8 tour_spinner;
};
constexpr std::array<Expected, 12> kLine{{
    {PlaneId::Fury1, ModelId::Fury, "NO. 1 SQN FLIGHT COMMANDER", 1933, kFlightYellow, "MUNICH",
     1938, kUkMetal},
    {PlaneId::Gauntlet2, ModelId::Gauntlet, "NO. 17 SQN BLACK DECKING", 1936, kSilver, "MUNICH",
     1938, kSilver},
    {PlaneId::Gladiator1, ModelId::Gladiator, "NO. 72 SQN K6130", 1937, k72SqnRed, "MUNICH", 1938,
     kSilver},
    {PlaneId::Hurricane1, ModelId::Hurricane, "DESERT, NO. 3 SQN RAAF", 1941, kSkyBlue,
     "NO. 87 SQN NIGHT FIGHTER", 1940, kSpinnerColour},
    {PlaneId::Spitfire1, ModelId::Spitfire, "SKY BAND, WINTER", 1940, kSky,
     "BLACK-AND-WHITE UNDERSIDES", 1940, kNight},
    {PlaneId::Beaufighter1, ModelId::Beaufighter, "NIGHT FIGHTER", 1940, kNight,
     "COASTAL COMMAND T4800", 1942, kDark},
    {PlaneId::Hurricane2c, ModelId::Hurricane2c, "BURMA SEAC BANDS", 1945, kWhite,
     "NO. 87 SQN NIGHT INTRUDER", 1942, kSpinnerColour},
    {PlaneId::Spitfire5b, ModelId::Spitfire5b, "WESTERN DESERT", 1942, kMiddleStone,
     "D-DAY STRIPES", 1944, kSky},
    {PlaneId::Typhoon1b, ModelId::Typhoon, "RECOGNITION MARKS", 1943, kSky, "INVASION STRIPES",
     1944, kSky},
    {PlaneId::Spitfire9, ModelId::Spitfire9, "NO. 92 SQN TUNISIA", 1943, kBlack, "INVASION STRIPES",
     1944, kSky},
    {PlaneId::Mosquito6, ModelId::Mosquito, "COASTAL STRIKE WING", 1944, kOceanGrey,
     "INVASION STRIPES", 1944, kOceanGrey},
    {PlaneId::Tempest5, ModelId::Tempest5, "TT.5 TARGET TUG", 1948, kUkSilver,
     "INVASION STRIPES, YELLOW EDGES", 1944, kSky},
}};

bool wing(Part p) {
    return p == Part::LeftWing || p == Part::RightWing;
}

template <typename Pick> int count(const std::vector<Block>& m, Pick pick) {
    return static_cast<int>(std::count_if(m.begin(), m.end(), pick));
}

// How many blocks (not the spinner) are `c`.
int of_colour(const std::vector<Block>& m, Rgb8 c) {
    return count(m, [c](const Block& b) { return b.colour == c && !b.spinner; });
}

// How many paint blocks (not insignia) of `c` are on `part`.
int marks(const std::vector<Block>& m, Rgb8 c, Part part) {
    return count(m, [c, part](const Block& b) {
        return b.detail && !b.plate && b.colour == c && b.part == part;
    });
}

// The colours of a model's insignia plates.
std::vector<Rgb8> insignia_colours(const std::vector<Block>& m) {
    std::vector<Rgb8> out;
    for (const Block& b : m) {
        if (b.plate && std::find(out.begin(), out.end(), b.colour) == out.end()) {
            out.push_back(b.colour);
        }
    }
    return out;
}

bool among(const std::vector<Rgb8>& list, Rgb8 c) {
    return std::find(list.begin(), list.end(), c) != list.end();
}

// The model seen from below (upside down, level), in a double cell.
Sprite from_below(const std::vector<Block>& m) {
    return render_model(m, Pose{0.0f, 0.0f, 180.0f}, 96, 96, 48.0f, 48.0f);
}

// How many pixels of a sprite show blocks that pass `pick`.
template <typename Pick> int shown(const Sprite& s, const std::vector<Block>& m, Pick pick) {
    int n = 0;
    for (const auto id : s.block) {
        n += id >= 0 && pick(m[static_cast<std::size_t>(id)]) ? 1 : 0;
    }
    return n;
}

// How many pixels show a wing's insignia from below.
int under_wing_insignia(ModelId id, Look look) {
    const std::vector<Block> m = plane_model(id, look);
    return shown(from_below(m), m, [](const Block& b) { return b.plate && wing(b.part); });
}

} // namespace

TEST_CASE("UK looks: each is named and dated, and wears its scheme's spinner") {
    for (const Expected& e : kLine) {
        CAPTURE(plane_type(e.plane).name);
        CHECK(plane_type(e.plane).model == e.model);
        CHECK(look_info(e.plane, Look::Ace).name == e.ace);
        CHECK(look_info(e.plane, Look::Ace).year == e.ace_year);
        CHECK(look_info(e.plane, Look::Tour).name == e.tour);
        CHECK(look_info(e.plane, Look::Tour).year == e.tour_year);
        for (const auto& [look, spinner] :
             {std::pair{Look::Ace, e.ace_spinner}, std::pair{Look::Tour, e.tour_spinner}}) {
            CAPTURE(static_cast<int>(look));
            int spinners = 0;
            for (const Block& b : airframe_model(e.model, look)) {
                if (b.spinner) {
                    ++spinners;
                    CHECK(b.colour == spinner);
                }
            }
            CHECK(spinners > 0);
        }
    }
}

TEST_CASE("UK looks: the biplanes' Ace looks are their squadrons' colours, the plain insignia "
          "in the bright pre-1938 colours") {
    // The Fury: No. 1 Squadron's flight commander in yellow: the decking, the headrest, the fin
    // and the wheel hubs.
    const auto fury = airframe_model(ModelId::Fury, Look::Ace);
    CHECK(marks(fury, kFlightYellow, Part::Fuselage) == 6); // the decking, headrest, four hubs
    CHECK(marks(fury, kFlightYellow, Part::Tail) == 2);     // the rear decking and the fin
    // The Gauntlet: No. 17's black decking and blue hubs, the hub bare metal.
    const auto gauntlet = airframe_model(ModelId::Gauntlet, Look::Ace);
    CHECK(marks(gauntlet, kBlack, Part::Fuselage) == 1);
    CHECK(marks(gauntlet, kBlack, Part::Tail) == 1);
    CHECK(marks(gauntlet, k17SqnBlue, Part::Fuselage) == 4);
    // The Gladiator: No. 72's blue and red bars along both sides and across the top wing, the red
    // fin and wheel discs; the plain look's silver-grey struts and natural metal cowling stay.
    const auto gladiator = airframe_model(ModelId::Gladiator, Look::Ace);
    CHECK(marks(gladiator, k72SqnBlue, Part::LeftWing) == 2);
    CHECK(marks(gladiator, k72SqnRed, Part::RightWing) == 1);
    CHECK(marks(gladiator, k72SqnRed, Part::Tail) == 2); // the bar's rear piece and the fin
    CHECK(of_colour(gladiator, kUkStrut) > 0);
    CHECK(of_colour(gladiator, kSilver) == 2);
    for (const ModelId id : {ModelId::Fury, ModelId::Gauntlet, ModelId::Gladiator}) {
        CAPTURE(static_cast<int>(id));
        // As plain: the 1930s Type A everywhere, under the lower wings too, bright.
        const auto colours = insignia_colours(plane_model(id, Look::Ace));
        CHECK(colours == insignia_colours(plane_model(id)));
        CHECK(among(colours, insignia::kRafBright.red));
        CHECK_FALSE(among(colours, insignia::kRafDull.blue));
        CHECK(under_wing_insignia(id, Look::Ace) > 0);
    }
}

TEST_CASE("UK looks: Munich 1938 paints the biplanes' silver in its bands, black to port and white "
          "to starboard underneath, with Type B roundels on top only") {
    for (const ModelId id : {ModelId::Fury, ModelId::Gauntlet, ModelId::Gladiator}) {
        CAPTURE(static_cast<int>(id));
        const auto m = airframe_model(id, Look::Tour);
        // No silver left but the spinner.
        for (const Rgb8 c : {kUkSilver, kUkMetal, kSilverDark, kSilver}) {
            CHECK(of_colour(m, c) == 0);
        }
        CHECK(of_colour(m, kMunichEarth) > 4);
        CHECK(of_colour(m, kMunichGreen) > 4);
        // The wings' lower 0.3: black on the port wings, white on the starboard.
        CHECK(marks(m, kMunichBlack, Part::LeftWing) >= 2);
        CHECK(marks(m, kMunichWhite, Part::RightWing) >= 2);
        CHECK(marks(m, kMunichBlack, Part::RightWing) == 0);
        CHECK(marks(m, kMunichWhite, Part::LeftWing) == 0);
        // From below, both show.
        const Sprite below = from_below(m);
        CHECK(shown(below, m, [](const Block& b) { return b.colour == kMunichBlack; }) > 20);
        CHECK(shown(below, m, [](const Block& b) { return b.colour == kMunichWhite; }) > 20);
        // Type B in the dull colours, on the top wing and the fuselage only.
        const auto colours = insignia_colours(plane_model(id, Look::Tour));
        CHECK(colours.size() == 2u);
        CHECK(among(colours, insignia::kRafDull.blue));
        CHECK(among(colours, insignia::kRafDull.red));
        CHECK(under_wing_insignia(id, Look::Tour) == 0);
    }
    // The Gladiator's as approved: its struts and legs dark, its cowling in the bands.
    const auto gladiator = airframe_model(ModelId::Gladiator, Look::Tour);
    CHECK(of_colour(gladiator, kUkStrut) == 0);
    CHECK(count(gladiator, [](const Block& b) { return b.detail && b.colour == kDark; }) >= 6);
}

TEST_CASE(
    "UK looks: the Hurricane I in the desert and in No. 87's black, with the night roundels") {
    const auto desert = airframe_model(ModelId::Hurricane, Look::Ace);
    CHECK(of_colour(desert, kDarkGreen) == 0);
    CHECK(of_colour(desert, kMiddleStone) > 4);
    CHECK(of_colour(desert, kDarkEarth) > 4);
    CHECK(of_colour(desert, kSky) > 4);
    CHECK(insignia_colours(plane_model(ModelId::Hurricane, Look::Ace)) ==
          insignia_colours(plane_model(ModelId::Hurricane)));

    const auto night = airframe_model(ModelId::Hurricane, Look::Tour);
    for (const Rgb8 c : {kDarkEarth, kDarkGreen, kSky}) {
        CHECK(of_colour(night, c) == 0);
    }
    CHECK(of_colour(night, kNight) > 10);
    // B on top, A1 on the fuselage, the fin flash; the bright red (owner); nothing underneath.
    const auto colours = insignia_colours(plane_model(ModelId::Hurricane, Look::Tour));
    CHECK(among(colours, insignia::kRafNight.red));
    CHECK_FALSE(among(colours, insignia::kRafDull.red));
    CHECK(among(colours, insignia::kRafNight.yellow));
    CHECK(among(colours, insignia::kRafNight.white));
    CHECK(under_wing_insignia(ModelId::Hurricane, Look::Tour) == 0);
    CHECK(under_wing_insignia(ModelId::Hurricane, Look::Plain) > 0);
}

TEST_CASE("UK looks: the Spitfire I's Sky band and 1940 black and white undersides, the black "
          "port underside's roundel ringed yellow") {
    const auto band = airframe_model(ModelId::Spitfire, Look::Ace);
    // The band, beside the tail cone's own Sky underside.
    CHECK(marks(band, kSky, Part::Tail) ==
          marks(airframe_model(ModelId::Spitfire), kSky, Part::Tail) + 1);
    CHECK(count(band,
                [](const Block& b) { return b.part == Part::LeftWing && b.colour == kSky; }) == 0);
    CHECK(count(band,
                [](const Block& b) { return b.part == Part::LeftWing && b.colour == kNight; }) > 0);
    CHECK(count(band,
                [](const Block& b) { return b.part == Part::RightWing && b.colour == kSky; }) > 0);

    const auto bw = airframe_model(ModelId::Spitfire, Look::Tour);
    CHECK(of_colour(bw, kSky) == 0);
    for (const Block& b : bw) {
        float lo = b.corners[0].x;
        float hi = lo;
        for (const Vec3& c : b.corners) {
            lo = std::min(lo, c.x);
            hi = std::max(hi, c.x);
        }
        if (b.colour == kNight && !b.spinner) {
            CHECK(hi <= 0.011f); // Night to port only
        }
        if (b.colour == kUnderWhite) {
            CHECK(lo >= -0.011f); // white to starboard only
        }
    }
    for (const Look look : {Look::Ace, Look::Tour}) {
        CAPTURE(static_cast<int>(look));
        // Under the port wing the ringed Type A, under the starboard a plain one.
        const auto m = plane_model(ModelId::Spitfire, look);
        const Sprite below = from_below(m);
        const auto yellow_under = [&](Part part) {
            return shown(below, m, [part](const Block& b) {
                return b.plate && b.part == part && b.colour == insignia::kRafDull.yellow;
            });
        };
        CHECK(yellow_under(Part::LeftWing) > 0);
        CHECK(yellow_under(Part::RightWing) == 0);
        CHECK(under_wing_insignia(ModelId::Spitfire, look) > 0);
    }
}

TEST_CASE("UK looks: the Beaufighter as a night fighter and in Coastal Command's sea greys, with "
          "nothing under its wings") {
    const auto night = airframe_model(ModelId::Beaufighter, Look::Ace);
    for (const Rgb8 c : {kDarkEarth, kDarkGreen, kSky}) {
        CHECK(of_colour(night, c) == 0);
    }
    const auto coastal = airframe_model(ModelId::Beaufighter, Look::Tour);
    CHECK(of_colour(coastal, kDarkEarth) == 0);
    CHECK(of_colour(coastal, kDarkGreen) == 0);
    CHECK(of_colour(coastal, kExtraDarkSeaGrey) > 4);
    CHECK(of_colour(coastal, kDarkSlateGrey) > 4);
    CHECK(of_colour(coastal, kSky) > 4);
    CHECK(among(insignia_colours(plane_model(ModelId::Beaufighter, Look::Ace)),
                insignia::kRafNight.red));
    CHECK(among(insignia_colours(plane_model(ModelId::Beaufighter, Look::Tour)),
                insignia::kRafDull.red));
    for (const Look look : {Look::Ace, Look::Tour}) {
        CHECK(under_wing_insignia(ModelId::Beaufighter, look) == 0);
    }
    CHECK(under_wing_insignia(ModelId::Beaufighter, Look::Plain) > 0);
}

TEST_CASE("UK looks: the Hurricane IIc's SEAC bands and SEAC roundels, and No. 87's black") {
    const auto seac = airframe_model(ModelId::Hurricane2c, Look::Ace);
    CHECK(of_colour(seac, kOceanGrey) == 0);
    CHECK(of_colour(seac, kDarkEarth) > 4);
    for (const Part part : {Part::LeftWing, Part::RightWing}) {
        CHECK(marks(seac, kWhite, part) >= 4); // round the wing, top and bottom
    }
    CHECK(marks(seac, kWhite, Part::Tail) >= 5); // the tailplanes' and the fin's
    // SEAC: no red, the two blues.
    const auto colours = insignia_colours(plane_model(ModelId::Hurricane2c, Look::Ace));
    CHECK(colours.size() == 2u);
    CHECK(among(colours, insignia::kSeacDarkBlue));
    CHECK(among(colours, insignia::kSeacLightBlue));

    const auto night = airframe_model(ModelId::Hurricane2c, Look::Tour);
    for (const Rgb8 c : {kOceanGrey, kDarkGreen, kMediumSeaGrey}) {
        CHECK(of_colour(night, c) == 0);
    }
    CHECK(among(insignia_colours(plane_model(ModelId::Hurricane2c, Look::Tour)),
                insignia::kRafNight.red));
    CHECK(under_wing_insignia(ModelId::Hurricane2c, Look::Tour) == 0);
}

TEST_CASE("UK looks: the desert looks are Middle Stone and Dark Earth over Azure") {
    for (const ModelId id : {ModelId::Spitfire5b, ModelId::Spitfire9}) {
        CAPTURE(static_cast<int>(id));
        const auto m = airframe_model(id, Look::Ace);
        for (const Rgb8 c : {kOceanGrey, kDarkGreen, kMediumSeaGrey}) {
            CHECK(of_colour(m, c) == 0);
        }
        for (const Rgb8 c : {kMiddleStone, kDarkEarth, kAzure}) {
            CHECK(of_colour(m, c) > 4);
        }
        // The July 1942 set: C under the wings.
        CHECK(under_wing_insignia(id, Look::Ace) > 0);
        CHECK(among(insignia_colours(plane_model(id, Look::Ace)), insignia::kRafDull.yellow));
    }
}

TEST_CASE("UK looks: the invasion stripes go round the fuselage, and round the wings but on the "
          "coastal strike Mosquito") {
    for (const auto& [id, wings] :
         {std::pair{ModelId::Spitfire5b, true}, std::pair{ModelId::Typhoon, true},
          std::pair{ModelId::Spitfire9, true}, std::pair{ModelId::Mosquito, true},
          std::pair{ModelId::Tempest5, true}}) {
        CAPTURE(static_cast<int>(id));
        const auto m = airframe_model(id, Look::Tour);
        // Three white bands and two black round the fuselage, each in a piece or two.
        const int body_white = marks(m, kWhite, Part::Tail) + marks(m, kWhite, Part::Fuselage);
        const int body_black = marks(m, kBlack, Part::Tail) + marks(m, kBlack, Part::Fuselage);
        CHECK(body_white >= 3);
        CHECK(body_black >= 2);
        for (const Part part : {Part::LeftWing, Part::RightWing}) {
            CHECK((marks(m, kWhite, part) >= 6) == wings); // three, top and bottom
            CHECK((marks(m, kBlack, part) >= 4) == wings);
        }
    }
    const auto strike = airframe_model(ModelId::Mosquito, Look::Ace);
    CHECK(marks(strike, kWhite, Part::Tail) + marks(strike, kWhite, Part::Fuselage) >= 3);
    for (const Part part : {Part::LeftWing, Part::RightWing}) {
        CHECK(marks(strike, kWhite, part) == 0);
        CHECK(marks(strike, kBlack, part) == 0);
    }
    // The Tempest's June set: the Sky band and the yellow outer leading edges over the stripes.
    const auto tempest = airframe_model(ModelId::Tempest5, Look::Tour);
    CHECK(marks(tempest, kSky, Part::Tail) >= 1);
    CHECK(marks(tempest, kMarkYellow, Part::LeftWing) >= 3);
    CHECK(marks(tempest, kMarkYellow, Part::RightWing) >= 3);
}

TEST_CASE("UK looks: the Typhoon's 1943 marks, its spinner Sky in front and black behind") {
    const auto m = airframe_model(ModelId::Typhoon, Look::Ace);
    for (const Part part : {Part::LeftWing, Part::RightWing}) {
        CHECK(marks(m, kMarkYellow, part) == 3); // the cannon stripe; the leading edge, in two
        CHECK(marks(m, kBlack, part) == 4);      // four black stripes underneath
        CHECK(marks(m, kWhite, part) == 4);      // white between them (one across a joint)
    }
    CHECK(marks(m, kSky, Part::Tail) == 1); // the band
    // The spinner is one block, Sky, and a coat of black over its back half.
    const Block* spinner = nullptr;
    for (const Block& b : m) {
        if (b.spinner) {
            spinner = &b;
        }
    }
    REQUIRE(spinner != nullptr);
    CHECK(spinner->colour == kSky);
    const float back = spinner->corners[0].y;
    const float front = spinner->corners[3].y;
    int coats = 0;
    for (const Block& b : m) {
        if (b.detail && b.colour == kBlack && b.part == Part::Engine) {
            ++coats;
            float hi = -1e9f;
            for (const Vec3& c : b.corners) {
                hi = std::max(hi, c.y);
            }
            CHECK(hi == doctest::Approx((back + front) * 0.5f).epsilon(0.01));
        }
    }
    CHECK(coats == 1);
}

TEST_CASE("UK looks: the Tempest TT.5 in aluminium with yellow ailerons and elevators and the "
          "post-war Type D") {
    const auto m = airframe_model(ModelId::Tempest5, Look::Ace);
    for (const Rgb8 c : {kOceanGrey, kDarkGreen, kMediumSeaGrey}) {
        CHECK(of_colour(m, c) == 0);
    }
    CHECK(of_colour(m, kUkSilver) > 10);
    for (const Part part : {Part::LeftWing, Part::RightWing}) {
        CHECK(marks(m, kMarkYellow, part) >= 2); // the aileron, top and bottom
    }
    CHECK(marks(m, kMarkYellow, Part::Tail) >= 4); // both elevators, top and bottom
    // Type D everywhere, under the wings too, in the bright post-war colours.
    const auto colours = insignia_colours(plane_model(ModelId::Tempest5, Look::Ace));
    CHECK(among(colours, insignia::kRafBright.red));
    CHECK(among(colours, insignia::kRafBright.white));
    CHECK(among(colours, insignia::kRafBright.blue));
    CHECK_FALSE(among(colours, insignia::kRafDull.blue));
    CHECK_FALSE(among(colours, insignia::kRafBright.yellow)); // no C1's ring
    CHECK(under_wing_insignia(ModelId::Tempest5, Look::Ace) > 0);
}

TEST_CASE("UK looks: the looks the plain insignia suit wear them") {
    for (const auto& [id, look] :
         {std::pair{ModelId::Typhoon, Look::Ace}, std::pair{ModelId::Typhoon, Look::Tour},
          std::pair{ModelId::Spitfire9, Look::Ace}, std::pair{ModelId::Spitfire9, Look::Tour},
          std::pair{ModelId::Mosquito, Look::Ace}, std::pair{ModelId::Mosquito, Look::Tour},
          std::pair{ModelId::Tempest5, Look::Tour}}) {
        CAPTURE(static_cast<int>(id));
        CAPTURE(static_cast<int>(look));
        CHECK(insignia_colours(plane_model(id, look)) == insignia_colours(plane_model(id)));
    }
    // The Mosquito is no day fighter: nothing under its wings on any look.
    for (const Look look : {Look::Plain, Look::Ace, Look::Tour}) {
        CHECK(under_wing_insignia(ModelId::Mosquito, look) == 0);
    }
}

TEST_CASE("UK looks: the biplanes' Ace fuselage roundels show whole over their decking and bars, "
          "as on plain, in the Hangar's side view (#329)") {
    // The owner's Hangar picture of the Fury's Ace: its yellow decking hid the top of the roundel's
    // blue ring, with the white over the yellow. Each colour of the fuselage roundel (its plates on
    // the body, not the rudder stripes on the fin's blade) shows as many pixels side-on as on
    // plain.
    const auto roundel = [](ModelId id, Look look) {
        const std::vector<Block> m = plane_model(id, look);
        const Sprite s = render_ortho(m, OrthoView::Side, 480, 240, 240.0f, 120.0f, 16.0f);
        std::array<int, 3> n{}; // red, white, blue
        for (const std::int16_t b : s.block) {
            if (b < 0) {
                continue;
            }
            const Block& k = m[static_cast<std::size_t>(b)];
            if (!k.plate || k.blade > 0.0f || k.part == Part::LeftWing ||
                k.part == Part::RightWing) {
                continue;
            }
            const Rgb8 c = k.colour;
            n[0] += c == insignia::kRafBright.red ? 1 : 0;
            n[1] += c == insignia::kRafBright.white ? 1 : 0;
            n[2] += c == insignia::kRafBright.blue ? 1 : 0;
        }
        return n;
    };
    for (const ModelId id : {ModelId::Fury, ModelId::Gauntlet, ModelId::Gladiator}) {
        CAPTURE(static_cast<int>(id));
        const std::array<int, 3> plain = roundel(id, Look::Plain);
        CHECK(plain[2] > 100); // the blue ring, side-on at 16 px per u
        CHECK(roundel(id, Look::Ace) == plain);
    }
}

TEST_CASE("UK looks: the biplanes' Ace decking and bars stand a hair off the rear fuselage, at "
          "its joint with the front too (#329)") {
    // Each piece of paint takes its own side's section where the fuselage steps: the Fury's rear
    // decking took the polished front's width at y -0.4 (1.22 u, the rear 1.12) and stood 0.14 u
    // off there. Measured on the paint of the tail (Part::Tail), against the rear fuselage's
    // section at the joint plus the looks' 0.04 u stand-off.
    const auto widest = [](ModelId id, Rgb8 c) {
        float x = 0.0f;
        float z = -1e9f;
        for (const Block& b : airframe_model(id, Look::Ace)) {
            if (b.detail && !b.plate && b.colour == c && b.part == Part::Tail) {
                for (const Vec3& p : b.corners) {
                    x = std::max(x, std::abs(p.x));
                    z = std::max(z, p.z);
                }
            }
        }
        return std::pair{x, z};
    };
    constexpr float kHair = 0.04f + 1e-3f;
    CHECK(widest(ModelId::Fury, kFlightYellow).first <= 1.12f + kHair);
    CHECK(widest(ModelId::Gauntlet, kBlack).second <= 1.64f + kHair); // its top, at y 0.6
    CHECK(widest(ModelId::Gladiator, k72SqnBlue).first <= 1.2f + kHair);
}
