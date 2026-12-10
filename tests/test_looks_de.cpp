#include "core/look.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <ostream>
#include <string_view>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/insignia.hpp"
#include "core/planes.hpp"

// The DE line's looks, one by one (#290, design/looks/de.md): what test_looks.cpp's shared checks
// don't cover (each look's colours, marks, spinner and insignia, as the owner approved them).

using namespace wof;

namespace {

// The looks' colours (design/looks/de.md).
constexpr Rgb8 kYellow{232, 172, 32}; // RLM 04
constexpr Rgb8 kJgRed{176, 40, 36};   // RLM 23
constexpr Rgb8 kWhite{236, 236, 232};
constexpr Rgb8 kBlack{30, 30, 30};
constexpr Rgb8 kBlack22{30, 30, 28};
constexpr Rgb8 kWinter{226, 228, 224};
constexpr Rgb8 kSand{192, 158, 104};
constexpr Rgb8 kSandMottle{151, 133, 86};
constexpr Rgb8 kRlm78{150, 178, 196};
constexpr Rgb8 kBlue24{40, 70, 140};
constexpr Rgb8 kCondorGreen{78, 98, 58};
// The plain finishes' (core/fighter.cpp).
constexpr Rgb8 kRlm02{118, 128, 104};
constexpr Rgb8 kRlm63{162, 166, 154};
constexpr Rgb8 kRlm65{146, 172, 196};
constexpr Rgb8 kRlm65Mottle{124, 138, 136};
constexpr Rgb8 kRlm70{40, 50, 38};
constexpr Rgb8 kRlm71{76, 86, 62};
constexpr Rgb8 kRlm74{72, 80, 76};
constexpr Rgb8 kRlm75{112, 110, 120};
constexpr Rgb8 kRlm76{178, 192, 198};
constexpr Rgb8 kRlm76Mottle{150, 160, 164};

struct Box {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
};
Box box_of(const Block& b) {
    Box k;
    for (const Vec3& c : b.corners) {
        k.x0 = std::min(k.x0, c.x);
        k.x1 = std::max(k.x1, c.x);
        k.y0 = std::min(k.y0, c.y);
        k.y1 = std::max(k.y1, c.y);
        k.z0 = std::min(k.z0, c.z);
        k.z1 = std::max(k.z1, c.z);
    }
    return k;
}

bool wing(const Block& b) {
    return b.part == Part::LeftWing || b.part == Part::RightWing;
}
bool engine(const Block& b) {
    return b.part == Part::Engine || b.part == Part::Engine2;
}

template <typename Pred> int count_if(const std::vector<Block>& m, Pred pred) {
    return static_cast<int>(std::count_if(m.begin(), m.end(), pred));
}
int count(const std::vector<Block>& m, Rgb8 c) {
    return count_if(m, [c](const Block& b) { return b.colour == c && !b.spinner; });
}
// Blocks in colour c that aren't the spinner, structure only.
int structure(const std::vector<Block>& m, Rgb8 c) {
    return count_if(m, [c](const Block& b) { return b.colour == c && !b.detail && !b.spinner; });
}

// The look's blocks that plane_model() adds to its airframe: its insignia.
std::vector<Block> insignia_of(ModelId id, Look look) {
    const std::vector<Block> all = plane_model(id, look);
    const std::size_t n = airframe_model(id, look).size();
    return {all.begin() + static_cast<std::ptrdiff_t>(n), all.end()};
}

// A rudder (a middle-line tail blade behind the hinge, not paint) in colour c.
bool rudder_in(const std::vector<Block>& m, float hinge, Rgb8 c) {
    return count_if(m, [&](const Block& b) {
               const Box k = box_of(b);
               return b.part == Part::Tail && !b.detail && b.colour == c &&
                      std::max(std::abs(k.x0), std::abs(k.x1)) <= 0.3f && k.y1 <= hinge + 0.01f &&
                      k.z1 - k.z0 > 0.3f;
           }) > 0;
}

// Whether a plate on a wing lies over it (else under it): above the middle of the wing panel
// (structure) nearest it in height, under its own middle.
bool on_top(const std::vector<Block>& model, const Block& p) {
    const Box k = box_of(p);
    const float x = (k.x0 + k.x1) * 0.5f;
    const float y = (k.y0 + k.y1) * 0.5f;
    const float z = (k.z0 + k.z1) * 0.5f;
    float best = 1e9f;
    bool top = z > 0.0f;
    for (const Block& b : model) {
        const Box w = box_of(b);
        if (b.detail || b.part != p.part || x < w.x0 || x > w.x1 || y < w.y0 || y > w.y1) {
            continue;
        }
        const float mid = (w.z0 + w.z1) * 0.5f;
        if (std::abs(z - mid) < best) {
            best = std::abs(z - mid);
            top = z > mid;
        }
    }
    return top;
}

// A band of paint in colour c round the body between y0 and y1 (both sides of the middle line).
bool band(const std::vector<Block>& m, Rgb8 c, float y0, float y1) {
    bool left = false;
    bool right = false;
    for (const Block& b : m) {
        const Box k = box_of(b);
        if (b.detail && b.colour == c && !wing(b) && k.y0 >= y0 - 0.02f && k.y1 <= y1 + 0.02f) {
            left = left || k.x0 < -0.1f;
            right = right || k.x1 > 0.1f;
        }
    }
    return left && right;
}

struct Name {
    PlaneId plane;
    std::string_view experte;
    int experte_year;
    std::string_view tour;
    int tour_year;
};

} // namespace

TEST_CASE("DE looks: the names and years, in the owner's words (final-290.md)") {
    constexpr std::array<Name, 12> kNames{{
        {PlaneId::Ar65E, "YELLOW COWL AND RUDDER", 1940, "GLIDER TUG", 1942},
        {PlaneId::He51B, "YELLOW COWL AND RUDDER", 1940, "LEGION CONDOR", 1937},
        {PlaneId::Bf109B, "2.J/88 SPAIN", 1937, "LEGION CONDOR", 1937},
        {PlaneId::Bf109E3, "YELLOW NOSE AND WINGTIPS", 1940, "FRANZISKETS E-7 TROP", 1941},
        {PlaneId::Bf110C, "9./ZG 26 SICILY", 1941, "NIGHT FIGHTER", 1940},
        {PlaneId::Bf109F4, "YELLOW MOTOR-NOSE", 1941, "KATHS WINTER F-4", 1941},
        {PlaneId::Fw190A3, "YELLOW COWLING", 1942, "JG 54 WINTER WHITE", 1942},
        {PlaneId::Ju87D, "EASTERN FRONT", 1942, "WINTER WHITE", 1942},
        {PlaneId::Bf109G6, "YELLOW NOSE AND RUDDER", 1943, "HARTMANNS BLACK TULIP", 1945},
        {PlaneId::Fw190A8, "YELLOW COWLING", 1944, "12./JG 5 NORWAY", 1945},
        {PlaneId::Fw190F8, "YELLOW COWLING", 1944, "SG 2 WINTER, HUNGARY", 1944},
        {PlaneId::Fw190D9, "YELLOW COWLING", 1944, "JV 44 PARROT FLIGHT", 1945},
    }};
    for (const Name& n : kNames) {
        CAPTURE(plane_type(n.plane).name);
        CHECK(plane_type(n.plane).nation == Nation::Germany);
        CHECK(look_info(n.plane, Look::Ace).name == n.experte);
        CHECK(look_info(n.plane, Look::Ace).year == n.experte_year);
        CHECK(look_info(n.plane, Look::Tour).name == n.tour);
        CHECK(look_info(n.plane, Look::Tour).year == n.tour_year);
        // The strip's message fits the 3x5 letters: no apostrophe or ampersand.
        for (const std::string_view s : {n.experte, n.tour}) {
            CHECK(s.find('\'') == std::string_view::npos);
            CHECK(s.find('&') == std::string_view::npos);
        }
    }
}

TEST_CASE("DE looks: each look's spinner is its scheme's real one, and a tip is paint over it") {
    struct Spinner {
        ModelId id;
        Look look;
        Rgb8 hub;
    };
    constexpr std::array<Spinner, 24> kSpinners{{
        {ModelId::Ar65, Look::Ace, kRlm70},    {ModelId::Ar65, Look::Tour, kRlm70},
        {ModelId::He51, Look::Ace, kRlm70},    {ModelId::He51, Look::Tour, kRlm02},
        {ModelId::Bf109, Look::Ace, kRlm70},   {ModelId::Bf109, Look::Tour, kRlm70},
        {ModelId::Bf109E, Look::Ace, kRlm70},  {ModelId::Bf109E, Look::Tour, kYellow},
        {ModelId::Bf110, Look::Ace, kRlm70},   {ModelId::Bf110, Look::Tour, kRlm70},
        {ModelId::Bf109F, Look::Ace, kRlm70},  {ModelId::Bf109F, Look::Tour, kRlm70},
        {ModelId::Fw190, Look::Ace, kRlm70},   {ModelId::Fw190, Look::Tour, kRlm70},
        {ModelId::Ju87, Look::Ace, kRlm70},    {ModelId::Ju87, Look::Tour, kRlm70},
        {ModelId::Bf109G, Look::Ace, kRlm70},  {ModelId::Bf109G, Look::Tour, kRlm70},
        {ModelId::Fw190A8, Look::Ace, kRlm70}, {ModelId::Fw190A8, Look::Tour, kBlue24},
        {ModelId::Fw190F8, Look::Ace, kRlm70}, {ModelId::Fw190F8, Look::Tour, kRlm70},
        {ModelId::Fw190D9, Look::Ace, kRlm70}, {ModelId::Fw190D9, Look::Tour, kRlm70},
    }};
    for (const Spinner& s : kSpinners) {
        CAPTURE(static_cast<int>(s.id));
        CAPTURE(static_cast<int>(s.look));
        const std::vector<Block> m = airframe_model(s.id, s.look);
        int spinners = 0;
        for (const Block& b : m) {
            if (b.spinner) {
                ++spinners;
                CHECK(b.colour == s.hub);
                CHECK_FALSE(b.detail);
            }
        }
        CHECK(spinners == (s.id == ModelId::Bf110 ? 2 : 1));
    }
    // The tipped spinners: the Bf 110C night fighter's white tips (from y 12.3, each spinner 11.62
    // to 12.68) and JV 44's yellow front half on the D-9; the tip is paint, not a spinner.
    struct Tip {
        ModelId id;
        Rgb8 colour;
        float share;
    };
    for (const Tip& t : {Tip{ModelId::Bf110, kWhite, (12.3f - 11.62f) / (12.68f - 11.62f)},
                         Tip{ModelId::Fw190D9, kYellow, 0.5f}}) {
        CAPTURE(static_cast<int>(t.id));
        const std::vector<Block> m = airframe_model(t.id, Look::Tour);
        int tips = 0;
        for (const Block& s : m) {
            if (!s.spinner) {
                continue;
            }
            const Box k = box_of(s);
            const float from = k.y0 + (k.y1 - k.y0) * t.share;
            tips += count_if(m, [&](const Block& b) {
                const Box p = box_of(b);
                return b.detail && !b.spinner && engine(b) && b.colour == t.colour &&
                       std::abs(p.y0 - from) < 0.05f && p.y1 >= k.y1 && p.y1 <= k.y1 + 0.05f &&
                       p.x0 < k.x1 && p.x1 > k.x0;
            });
        }
        CHECK(tips == (t.id == ModelId::Bf110 ? 2 : 1));
    }
}

TEST_CASE("DE looks: the yellow noses and rudders of the Experte looks") {
    struct Yellow {
        ModelId id;
        float hinge;     // the rudder's (the late Fw 190s': their tail cones' ends, -9.0 or aft)
        float nose_from; // the yellow cowling from this y forward
    };
    for (const Yellow& y :
         {Yellow{ModelId::Ar65, -9.27f, 6.4f}, Yellow{ModelId::He51, -8.4f, 6.4f},
          Yellow{ModelId::Bf109E, -9.27f, -99.0f}, Yellow{ModelId::Bf109F, -9.29f, -99.0f},
          Yellow{ModelId::Fw190, -9.62f, -99.0f}, Yellow{ModelId::Ju87, -12.3f, 6.89f},
          Yellow{ModelId::Bf109G, -9.29f, -99.0f}, Yellow{ModelId::Fw190A8, -9.0f, -99.0f},
          Yellow{ModelId::Fw190F8, -9.0f, -99.0f}, Yellow{ModelId::Fw190D9, -9.0f, -99.0f}}) {
        CAPTURE(static_cast<int>(y.id));
        const std::vector<Block> plain = airframe_model(y.id);
        const std::vector<Block> m = airframe_model(y.id, Look::Ace);
        CHECK(count(plain, kYellow) == 0);
        CHECK(rudder_in(m, y.hinge, kYellow));
        // Every cowling block is yellow, but its dark parts, the spinner and the G-6's bulges.
        for (std::size_t i = 0; i < m.size(); ++i) {
            const Block& b = m[i];
            const Box k = box_of(b);
            const bool kept = b.spinner || b.colour == Rgb8{44, 44, 42} ||
                              b.colour == Rgb8{46, 46, 42} || b.colour == Rgb8{140, 143, 136} ||
                              (y.id == ModelId::Bf109G && b.colour == kRlm74 && k.y1 <= 6.15f);
            if (engine(b) && !kept && i < plain.size() && k.y0 >= y.nose_from &&
                std::min(b.corners[0].y, b.corners[3].y) >= y.nose_from) {
                CHECK(b.colour == kYellow);
            }
        }
    }
    // The Bf 109E-3's mid-August 1940: its wingtips yellow, top and bottom, too.
    const std::vector<Block> e3 = airframe_model(ModelId::Bf109E, Look::Ace);
    CHECK(count_if(e3, [](const Block& b) {
              return wing(b) && !b.detail && b.colour == kYellow &&
                     std::min(std::abs(box_of(b).x0), std::abs(box_of(b).x1)) > 11.5f;
          }) >= 2);
    CHECK(count_if(e3, [&e3](const Block& b) {
              return wing(b) && b.detail && b.colour == kYellow && !on_top(e3, b);
          }) >= 2);
    // The Ju 87D's 1942 Eastern Front: the band and the wingtip undersides.
    const std::vector<Block> ju = airframe_model(ModelId::Ju87, Look::Ace);
    CHECK(band(ju, kYellow, -8.4f, -7.6f));
    CHECK(count_if(ju, [&ju](const Block& b) {
              return wing(b) && b.detail && b.colour == kYellow && !on_top(ju, b) &&
                     std::abs(box_of(b).x0) >= 15.4f && std::abs(box_of(b).x1) >= 15.4f;
          }) >= 2);
}

TEST_CASE("DE looks: the glider tug, the Legion Condor and Spain") {
    // Ar 65E N1: 70/71 over 65 plates, a yellow band and the lower wingtips' undersides.
    const std::vector<Block> tug = airframe_model(ModelId::Ar65, Look::Tour);
    CHECK(structure(tug, kRlm02) == 0);
    CHECK(structure(tug, kRlm70) > 0);
    CHECK(structure(tug, kRlm71) > 0);
    CHECK(count_if(tug, [](const Block& b) { return b.detail && b.colour == kRlm65; }) > 10);
    CHECK(band(tug, kYellow, -6.9f, -5.7f));
    CHECK(count_if(tug, [&tug](const Block& b) {
              return wing(b) && b.detail && b.colour == kYellow && !on_top(tug, b);
          }) >= 2);

    // He 51B (b2): green blotches (three on each side's wings, three on each side of the body,
    // one on the fuselage top), a white rudder and wingtips, still RLM 02.
    const std::vector<Block> he = airframe_model(ModelId::He51, Look::Tour);
    CHECK(count(he, kCondorGreen) == 2 * (3 + 3) + 1);
    CHECK(rudder_in(he, -8.4f, kWhite));
    CHECK(count_if(he, [](const Block& b) { return wing(b) && !b.detail && b.colour == kWhite; }) >=
          4);
    CHECK(structure(he, kRlm02) > 0);

    // Bf 109B N1 (2.J/88): the splinter kept, white tips top and bottom, the rudder white, the
    // black exhaust panels.
    const std::vector<Block> spain = airframe_model(ModelId::Bf109, Look::Ace);
    CHECK(structure(spain, kRlm70) > 0);
    CHECK(rudder_in(spain, -9.27f, kWhite));
    CHECK(count_if(spain, [&spain](const Block& b) {
              return wing(b) && b.detail && b.colour == kWhite && on_top(spain, b);
          }) >= 2);
    CHECK(count_if(spain, [&spain](const Block& b) {
              return wing(b) && b.detail && b.colour == kWhite && !on_top(spain, b);
          }) >= 2);
    CHECK(count_if(spain, [](const Block& b) {
              return b.detail && b.colour == kBlack22 && b.part == Part::Engine;
          }) == 2);
    // Bf 109B (b2): RLM 63 over 65, no 70 or 71 left but the spinner.
    const std::vector<Block> condor = airframe_model(ModelId::Bf109, Look::Tour);
    CHECK(count(condor, kRlm70) == 0);
    CHECK(count(condor, kRlm71) == 0);
    CHECK(structure(condor, kRlm63) > 0);
    CHECK(rudder_in(condor, -9.27f, kWhite));
}

TEST_CASE("DE looks: the desert, Sicily and the night") {
    // Bf 109E-3 N2: sand and the olive-mottled sand over 78, no European colour left; the
    // yellow nose and rudder; a white band.
    const std::vector<Block> desert = airframe_model(ModelId::Bf109E, Look::Tour);
    for (const Rgb8 c : {kRlm71, kRlm02, kRlm65, kRlm65Mottle}) {
        CHECK(count(desert, c) == 0);
    }
    CHECK(structure(desert, kSand) > 0);
    CHECK(count(desert, kSandMottle) > 0);
    CHECK(count(desert, kRlm78) > 0);
    CHECK(rudder_in(desert, -9.27f, kYellow));
    CHECK(band(desert, kWhite, -7.4f, -6.2f));

    // Bf 110C N4: 74/75 over 76, the nose yellow all round, a white band, the rudder stripes.
    const std::vector<Block> sicily = airframe_model(ModelId::Bf110, Look::Ace);
    for (const Rgb8 c : {kRlm71, kRlm02, kRlm65, kRlm65Mottle}) {
        CHECK(count(sicily, c) == 0);
    }
    CHECK(structure(sicily, kRlm74) > 0);
    CHECK(structure(sicily, kRlm75) > 0);
    CHECK(count(sicily, kRlm76Mottle) > 0);
    CHECK(count_if(sicily, [](const Block& b) {
              return b.part == Part::Fuselage && b.colour == kYellow && box_of(b).y0 >= 10.59f;
          }) >= 2);
    CHECK(band(sicily, kWhite, -11.2f, -9.7f));
    CHECK(count_if(sicily, [](const Block& b) {
              return b.part == Part::Tail && b.detail && b.colour == kYellow &&
                     std::abs(box_of(b).x0) >= 5.3f;
          }) == 2);

    // Bf 110C N3: black all over, a white band over the top of the rear fuselage.
    const std::vector<Block> night = airframe_model(ModelId::Bf110, Look::Tour);
    for (const Rgb8 c : {kRlm71, kRlm02, kRlm65, kRlm65Mottle}) {
        CHECK(count(night, c) == 0);
    }
    CHECK(structure(night, kBlack) > 0);
    CHECK(band(night, kWhite, -10.4f, -8.9f));
}

TEST_CASE("DE looks: the winter whites, painted round the markings") {
    // Bf 109F-4 N2: white over 74, 75 and the mottle; the yellow band, tips and rudder.
    const std::vector<Block> kath = airframe_model(ModelId::Bf109F, Look::Tour);
    for (const Rgb8 c : {kRlm74, kRlm75, kRlm76Mottle}) {
        CHECK(count(kath, c) == 0);
    }
    CHECK(band(kath, kYellow, -7.0f, -5.7f));
    CHECK(rudder_in(kath, -9.29f, kYellow));

    // Fw 190A-3 N2: white above and the fuselage's 76 coats white from 40 % of their height up,
    // as paint over them (the coats stay where they were); the fin and rudder white.
    const std::vector<Block> plain = airframe_model(ModelId::Fw190);
    const std::vector<Block> jg54 = airframe_model(ModelId::Fw190, Look::Tour);
    for (const Rgb8 c : {kRlm74, kRlm75}) {
        CHECK(count(jg54, c) == 0);
    }
    int sides = 0;
    for (const Block& b : plain) {
        if (b.colour != kRlm76 || b.detail || (b.part != Part::Fuselage && b.part != Part::Tail) ||
            std::abs(b.corners[0].x + b.corners[1].x) > 1e-3f || b.corners[0].y == b.corners[3].y) {
            continue;
        }
        const Box k = box_of(b);
        if (std::max(std::abs(k.x0), std::abs(k.x1)) < 0.3f) {
            continue; // the fin and rudder, recoloured
        }
        const float cut = k.z0 + (k.z1 - k.z0) * 0.4f;
        sides += count_if(jg54, [&](const Block& p) {
            const Box q = box_of(p);
            return p.detail && p.colour == kWinter && std::abs(q.y0 - k.y0) < 1e-3f &&
                   std::abs(q.y1 - k.y1) < 1e-3f && q.z1 <= k.z1 + 1e-3f && q.z0 >= cut - 0.3f &&
                   q.x1 > k.x1;
        });
    }
    CHECK(sides == 6);
    CHECK(rudder_in(jg54, -9.62f, kWinter));
    CHECK(band(jg54, kYellow, -7.1f, -5.9f));

    // Ju 87D N1: white over all the splinter, the spinner left RLM 70.
    const std::vector<Block> stuka = airframe_model(ModelId::Ju87, Look::Tour);
    CHECK(count(stuka, kRlm70) == 0);
    CHECK(count(stuka, kRlm71) == 0);
    CHECK(band(stuka, kYellow, -8.4f, -7.6f));

    // Fw 190F-8 N1: white over 74 and 75; the 1944 East's yellow band.
    const std::vector<Block> sg2 = airframe_model(ModelId::Fw190F8, Look::Tour);
    CHECK(count(sg2, kRlm74) == 0);
    CHECK(count(sg2, kRlm75) == 0);
    CHECK(band(sg2, kYellow, -7.25f, -6.25f));
}

TEST_CASE("DE looks: the black tulip, the Norway band and the parrot undersides") {
    // Bf 109G-6 N3: white above, the black nose and petals outlined white.
    const std::vector<Block> tulip = airframe_model(ModelId::Bf109G, Look::Tour);
    CHECK(count(tulip, kRlm74) == 0);
    CHECK(count(tulip, kRlm75) == 0);
    // Five petals each, two a side and one on top, reaching back past the band's edge.
    CHECK(count_if(tulip, [](const Block& b) {
              return engine(b) && b.detail && b.colour == kBlack && box_of(b).y0 < 8.0f;
          }) == 5);
    CHECK(count_if(tulip, [](const Block& b) {
              return engine(b) && b.detail && b.colour == kWhite && box_of(b).y0 < 7.5f;
          }) == 5);
    CHECK(band(tulip, kBlack, 8.2f, 10.09f));

    // Fw 190A-8 N3: the yellow and black band, the yellow forward; the blue lip ring.
    const std::vector<Block> norway = airframe_model(ModelId::Fw190A8, Look::Tour);
    CHECK(band(norway, kYellow, -6.085f, -4.95f));
    CHECK(band(norway, kBlack, -7.22f, -6.085f));
    CHECK(band(norway, kBlue24, 9.26f, 9.76f));

    // Fw 190D-9 N1: red under the wings, the tailplanes and the body, white stripes across them.
    const std::vector<Block> parrot = airframe_model(ModelId::Fw190D9, Look::Tour);
    CHECK(count_if(parrot,
                   [](const Block& b) { return wing(b) && b.detail && b.colour == kRlm76; }) == 0);
    CHECK(count_if(parrot,
                   [](const Block& b) { return wing(b) && b.detail && b.colour == kJgRed; }) >= 8);
    CHECK(count_if(parrot, [&parrot](const Block& b) {
              return wing(b) && b.detail && b.colour == kWhite && !on_top(parrot, b);
          }) >= 12);
    CHECK(count_if(parrot,
                   [](const Block& b) { return !wing(b) && b.detail && b.colour == kWhite; }) >= 4);
}

TEST_CASE("DE looks' insignia: no tail flag; the Spanish marks on the Legion Condor's; the crosses "
          "of their year elsewhere; never a swastika") {
    using namespace wof::insignia;
    const auto on_fin = [](const Block& b) { return b.blade > 0.0f; };
    const auto on_side = [](const Block& b) { return !wing(b) && b.blade == 0.0f; };
    for (const ModelId id :
         {ModelId::Ar65, ModelId::He51, ModelId::Bf109, ModelId::Bf109E, ModelId::Bf110,
          ModelId::Bf109F, ModelId::Fw190, ModelId::Ju87, ModelId::Bf109G, ModelId::Fw190A8,
          ModelId::Fw190F8, ModelId::Fw190D9}) {
        for (const Look look : {Look::Ace, Look::Tour}) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(static_cast<int>(look));
            const std::vector<Block> ins = insignia_of(id, look);
            REQUIRE_FALSE(ins.empty());
            // Plates only, in the German set's colours, and no red: no look is pre-1939's.
            for (const Block& b : ins) {
                CHECK(b.plate);
                CHECK(b.detail);
                CHECK((b.colour == kDeBlack || b.colour == kDeWhite));
            }
            // On every surface: the fuselage, the wings (top and bottom) and the tail.
            const std::vector<Block> m = airframe_model(id, look);
            CHECK(count_if(ins, on_side) > 0);
            CHECK(count_if(ins, [&m](const Block& b) { return wing(b) && on_top(m, b); }) > 0);
            CHECK(count_if(ins, [&m](const Block& b) { return wing(b) && !on_top(m, b); }) > 0);
            CHECK(count_if(ins, [](const Block& b) { return b.part == Part::Tail; }) > 0);
        }
    }
    // The Legion Condor's (He 51B (b2), Bf 109B N1 and (b2)): a black disc on the fuselage, black
    // roundels with a white saltire on the wings, a black saltire on the white rudder alone.
    struct Spanish {
        ModelId id;
        Look look;
        float hinge;
    };
    for (const Spanish& s :
         {Spanish{ModelId::He51, Look::Tour, -8.4f}, Spanish{ModelId::Bf109, Look::Ace, -9.27f},
          Spanish{ModelId::Bf109, Look::Tour, -9.27f}}) {
        CAPTURE(static_cast<int>(s.id));
        CAPTURE(static_cast<int>(s.look));
        const std::vector<Block> ins = insignia_of(s.id, s.look);
        CHECK(count_if(ins, [&](const Block& b) { return on_side(b) && b.colour == kDeWhite; }) ==
              0);
        CHECK(count_if(ins, [&](const Block& b) { return on_side(b) && b.colour == kDeBlack; }) >
              0);
        CHECK(count_if(ins, [](const Block& b) { return wing(b) && b.colour == kDeWhite; }) > 0);
        CHECK(count_if(ins, [](const Block& b) { return wing(b) && b.colour == kDeBlack; }) > 0);
        const int fin = count_if(ins, on_fin);
        CHECK(fin > 0);
        CHECK(count_if(ins, [&](const Block& b) {
                  return on_fin(b) && b.colour == kDeBlack && box_of(b).y1 <= s.hinge + 0.02f;
              }) == fin);
    }
    // The pre-war biplanes' Experte looks wear the 1940-41 crosses: on the fin ahead of the hinge.
    for (const auto& [id, hinge] :
         {std::pair{ModelId::Ar65, -9.27f}, std::pair{ModelId::He51, -8.4f}}) {
        const std::vector<Block> ins = insignia_of(id, Look::Ace);
        const int fin = count_if(ins, on_fin);
        CHECK(fin > 0);
        CHECK(count_if(ins, [&](const Block& b) { return on_fin(b) && box_of(b).y0 > hinge; }) ==
              fin);
        CHECK(count_if(ins, [&](const Block& b) { return on_side(b) && b.colour == kDeWhite; }) >
              0);
    }
    // Hartmann's G-6 (T4 late): white angles alone on the fuselage, a plain black fin cross; its
    // Experte look keeps the plain T3 late crosses, black and white.
    const std::vector<Block> tulip = insignia_of(ModelId::Bf109G, Look::Tour);
    CHECK(count_if(tulip, [&](const Block& b) { return on_side(b) && b.colour == kDeBlack; }) == 0);
    CHECK(count_if(tulip, [&](const Block& b) { return on_fin(b) && b.colour == kDeWhite; }) == 0);
    const std::vector<Block> g6 = insignia_of(ModelId::Bf109G, Look::Ace);
    CHECK(count_if(g6, [&](const Block& b) { return on_side(b) && b.colour == kDeBlack; }) > 0);
    CHECK(count_if(g6, [&](const Block& b) { return on_fin(b) && b.colour == kDeWhite; }) > 0);
}
