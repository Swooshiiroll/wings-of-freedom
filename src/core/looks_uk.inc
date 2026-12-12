// The unlockable looks of the UK's line: the Fury I to the Tempest V (#290, design/looks/uk.md):
// each fighter's Ace (Experte on German planes) and Tour Complete look, as the owner picked them
// (WingsOfFreedom-references\paint\unlocks\final-290.md), with their real spinners and national
// insignia (#294). Included by core/fighter.cpp inside its anonymous namespace, after the models'
// helpers; see the contract there.
//
// The paint is the approved pictures' code (paint\unlocks\uk-redo\looks-uk-redo-a.cpp and -b.cpp,
// the UK redo with the game's red, white and blue striping gone), ported to the contract: colours
// change block by block, marks are paint blocks a hair proud, and the spinner is found by its mark
// (Block::spinner). Where the pictures cut a block in pieces (Munich's bands, the Typhoon's
// two-colour spinner), the block stays whole and the pieces are laid over it as paint (kCover).
// The insignia are WingsOfFreedom-references\insignia\uk.md's, as approved in insignia\pics and
// with the owner's colours by era (design/insignia.md); the night Hurricanes' roundels, drawn as
// paint in the paint pictures, are core/insignia's now. Places are in model u (x out to the right
// wingtip, y forward, z up, 1.3 ft per u).

namespace uk_looks {

// ---- Colours ------------------------------------------------------------------------------------
// RGB screen values; BS 381C ones from W3Schools' unofficial table; est. = a screen estimate.

constexpr Rgb8 kBlack{30, 30, 30};             // a black mark's or spinner's black (est.)
constexpr Rgb8 kUnderWhite{230, 230, 225};     // the 1940 starboard underside (est.)
constexpr Rgb8 kMiddleStone{172, 124, 66};     // BS 381C 362
constexpr Rgb8 kAzure{96, 136, 180};           // Azure Blue (est.: not a BS 381C colour)
constexpr Rgb8 kExtraDarkSeaGrey{86, 97, 100}; // BS 381C 640
constexpr Rgb8 kDarkSlateGrey{76, 86, 72};     // est.: not a BS 381C colour
constexpr Rgb8 kMunichEarth{104, 84, 58};      // the biplanes' Munich camouflage (#250)
constexpr Rgb8 kMunichGreen{64, 76, 46};       // and its green
constexpr Rgb8 kMunichBlack{34, 34, 34};       // under the port wings
constexpr Rgb8 kMunichWhite{226, 226, 222};    // under the starboard wings
constexpr Rgb8 kFlightYellow{232, 190, 40};    // a flight's yellow (est.)
constexpr Rgb8 k17SqnBlue{36, 56, 140};        // No. 17 Squadron's blue wheel hubs (est.)
constexpr Rgb8 k72SqnRed{200, 36, 36};         // No. 72 Squadron's bars (gladiator1.md)
constexpr Rgb8 k72SqnBlue{36, 64, 160};        // and their blue
constexpr Rgb8 kSkyBlue{150, 186, 206};        // No. 3 Squadron RAAF's "Sky Blue" (est.)
constexpr Rgb8 kMarkYellow{224, 176, 48};      // the UK's yellow marks (est., owner-approved #247)

constexpr float kProud = 0.04f; // a mark's stand off what it's on
constexpr float kBelow = 0.08f; // and how far it reaches under a belly's coat
// A coat laid over a whole block (Munich's bands, the Typhoon's black spinner back) stands this
// far off it all round: enough to win over the block's own faces, and only a 350th of a pixel at
// full size, so the plane's outline stays the approved pictures' (0.02 u moved about a pixel and a
// half of outline a sprite).
constexpr float kCover = 0.002f;

// ---- Paint helpers ------------------------------------------------------------------------------

// Every block of colour `from`, but the spinner, painted `to`.
void recolour(std::vector<Block>& m, Rgb8 from, Rgb8 to) {
    for (Block& b : m) {
        if (b.colour == from && !b.spinner) {
            b.colour = to;
        }
    }
}

// The spinner (or the hub; both of a twin's) painted `colour`.
void paint_spinner(std::vector<Block>& m, Rgb8 colour) {
    for (Block& b : m) {
        if (b.spinner) {
            b.colour = colour;
        }
    }
}

// The middle of a block's corners.
Vec3 centre_of(const Block& b) {
    Vec3 s{};
    for (const Vec3& c : b.corners) {
        s = {s.x + c.x / 8.0f, s.y + c.y / 8.0f, s.z + c.z / 8.0f};
    }
    return s;
}

// `b` grown `e` all round: each corner moved `e` along each axis, away from the block's middle.
Block grown(const Block& b, float e) {
    const Vec3 c = centre_of(b);
    const auto out = [e](float at, float mid) { return at > mid ? e : (at < mid ? -e : 0.0f); };
    Block k = b;
    for (Vec3& p : k.corners) {
        p = {p.x + out(p.x, c.x), p.y + out(p.y, c.y), p.z + out(p.z, c.z)};
    }
    return k;
}

// A piece of a block along its first direction (corners 0-1, 3-2, 4-5, 7-6), from t0 to t1.
Block split_x(const Block& b, float t0, float t1) {
    Block k = b;
    const auto& c = b.corners;
    for (const auto& [lo, hi] :
         {std::pair{0, 1}, std::pair{3, 2}, std::pair{4, 5}, std::pair{7, 6}}) {
        const auto i = static_cast<std::size_t>(lo);
        const auto j = static_cast<std::size_t>(hi);
        k.corners[i] = mix(c[i], c[j], t0);
        k.corners[j] = mix(c[i], c[j], t1);
    }
    return k;
}

// A layer of a block from its bottom (0) to its top (1).
Block layer(const Block& b, float t0, float t1) {
    Block k = b;
    for (std::size_t i = 0; i < 4; ++i) {
        k.corners[i] = mix(b.corners[i], b.corners[i + 4], t0);
        k.corners[i + 4] = mix(b.corners[i], b.corners[i + 4], t1);
    }
    return k;
}

// A band round a fuselage from `front` back to `back` (`section(y)` gives the fuselage there), a
// hair proud and reaching under its belly's coat, in one piece for each taper it crosses (split at
// `joints`); the pieces behind `tail_from` are the tail's. The redo's lk_band / rb_band.
template <typename SectionAt>
void band(std::vector<Block>& m, const SectionAt& section, float front, float back, Rgb8 colour,
          float tail_from, std::initializer_list<float> joints = {}) {
    const auto piece = [&](float y0, float y1) {
        const Section a = section(y0);
        const Section b = section(y1);
        const Part part = (y0 + y1) * 0.5f < tail_from ? Part::Tail : Part::Fuselage;
        m.push_back(
            paint(taper_y(y0, a.half + kProud, a.bottom - kBelow, a.top + kProud, y1,
                          b.half + kProud, b.bottom - kBelow, b.top + kProud, colour, part)));
    };
    float at = front;
    for (const float joint : joints) {
        if (joint < at && joint > back) {
            piece(at, joint);
            at = joint;
        }
    }
    piece(at, back);
}

// A cap over a fuselage's upper `share` of its depth (its top and the sides down to there), a
// hair proud, from y0 to y1: a flight commander's or a squadron's coloured decking.
template <typename SectionAt>
void cap(std::vector<Block>& m, const SectionAt& section, float y0, float y1, float share,
         Rgb8 colour, Part part) {
    const Section a = section(y0);
    const Section b = section(y1);
    m.push_back(paint(taper_y(y0, a.half + kProud, a.top - share * (a.top - a.bottom),
                              a.top + kProud, y1, b.half + kProud,
                              b.top - share * (b.top - b.bottom), b.top + kProud, colour, part)));
}

// A bar along a fuselage's sides (a slab across it, proud of its sides), from y0 to y1, its lower
// and upper edges z0..z1 at y0 and z2..z3 at y1.
template <typename SectionAt>
void side_bar(std::vector<Block>& m, const SectionAt& section, float y0, float z0, float z1,
              float y1, float z2, float z3, Rgb8 colour, Part part) {
    const Section a = section(y0);
    const Section b = section(y1);
    m.push_back(
        paint(taper_y(y0, a.half + kProud, z0, z1, y1, b.half + kProud, z2, z3, colour, part)));
}

// A disc on each face of both wheels (each wheel x `in`..`out` out, y0..y1, z0..z1), 0.3 u inside
// its rim: a flight's wheel discs or hubs.
void wheel_discs(std::vector<Block>& m, float in, float out, float y0, float y1, float z0, float z1,
                 Rgb8 colour) {
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(paint(side_box(side, out, out + kProud, y0 + 0.3f, y1 - 0.3f, z0 + 0.3f,
                                   z1 - 0.3f, colour, Part::Fuselage)));
        m.push_back(paint(side_box(side, in - kProud, in, y0 + 0.3f, y1 - 0.3f, z0 + 0.3f,
                                   z1 - 0.3f, colour, Part::Fuselage)));
    }
}

// A plate on a biplane's top wing on `side`, from x a to b out and y back to front, on its upper
// surface (z = at0 + slope * x).
Block top_plate(float side, float a, float b, float back, float front, float at0, float slope,
                Rgb8 colour) {
    const auto top_z = [at0, slope](float x) { return at0 + slope * x; };
    return paint(slab(side * a, side * b, back, front, top_z(a), 0.05f, top_z(b) - top_z(a),
                      wing_part(side), colour));
}

// A stripe chordwise across a wing (stations `w`, on `side`) from x0 to x1 out, one piece per
// panel, over its top or under its underside: the full chord, `depth` back from the leading edge,
// or (`from_back`) `depth` forward from the trailing edge; `over` a coat higher (over the wing's
// other stripes). The redo's rb_stripe.
template <std::size_t N>
void stripe(std::vector<Block>& m, float side, const std::array<WingStation, N>& w, float x0,
            float x1, Rgb8 colour, bool top, float depth = 100.0f, bool over = false,
            bool tail = false, bool from_back = false) {
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const float a = std::max(x0, w[i].x);
        const float b = std::min(x1, w[i + 1].x);
        if (b <= a || w[i + 1].x <= w[i].x) {
            continue;
        }
        const float span = w[i + 1].x - w[i].x;
        const WingStation sa = station_between(w[i], w[i + 1], (a - w[i].x) / span);
        const WingStation sb = station_between(w[i], w[i + 1], (b - w[i].x) / span);
        const auto at = [top, depth, over, from_back](const WingStation& s, bool front) {
            const float z = top ? s.top + kCoat * (over ? 2.0f : 1.0f) : s.bottom - kBelow;
            const float y = from_back ? (front ? std::min(s.front, s.back + depth) : s.back)
                                      : (front ? s.front : std::max(s.back, s.front - depth));
            return PlanPoint{s.x, y, z, z + kCoat};
        };
        m.push_back(
            paint(plan_block(side, {{at(sa, false), at(sb, false), at(sb, true), at(sa, true)}},
                             colour, tail ? Part::Tail : wing_part(side))));
    }
}

// The same both sides, top and bottom: a band round the wings (or the tailplane).
template <std::size_t N>
void wing_band(std::vector<Block>& m, const std::array<WingStation, N>& w, float x0, float x1,
               Rgb8 colour, bool tail = false) {
    for (const float side : {-1.0f, 1.0f}) {
        for (const bool top : {true, false}) {
            stripe(m, side, w, x0, x1, colour, top, 100.0f, false, tail);
        }
    }
}

// The invasion stripes of June 1944: five bands, white, black, white, black, white, `width` wide,
// round a fuselage from `front` back, and (with `wings`) round each wing, top and bottom, from x
// `in` out (Wikipedia, Invasion stripes: 18 in on single-engined aircraft, 24 in on twins).
template <typename SectionAt, std::size_t N>
void invasion(std::vector<Block>& m, const SectionAt& section, float front, float tail_from,
              std::initializer_list<float> joints, const std::array<WingStation, N>& wing, float in,
              float width, bool wings) {
    for (int i = 0; i < 5; ++i) {
        const Rgb8 colour = i % 2 == 0 ? kUkWhite : kBlack;
        const float f = front - width * static_cast<float>(i);
        band(m, section, f, f - width, colour, tail_from, joints);
        if (wings) {
            const float x = in + width * static_cast<float>(i);
            wing_band(m, wing, x, x + width, colour);
        }
    }
}

// The Desert Scheme (AMO A.664/42, July 1942): Middle Stone in the unshaded areas (Dark Green's
// place), Dark Earth in the shaded (Ocean Grey's), Azure Blue underneath.
void desert(std::vector<Block>& m) {
    recolour(m, kDarkGreen, kMiddleStone);
    recolour(m, kOceanGrey, kDarkEarth);
    recolour(m, kMediumSeaGrey, kAzure);
}

// One colour over everything a 1940 scheme's camouflage and undersides cover.
void overall_1940(std::vector<Block>& m, Rgb8 colour) {
    for (const Rgb8 c : {kDarkEarth, kDarkGreen, kSky}) {
        recolour(m, c, colour);
    }
}

// One colour over everything the Day Fighter Scheme's camouflage and undersides cover.
void overall_day(std::vector<Block>& m, Rgb8 colour) {
    for (const Rgb8 c : {kOceanGrey, kDarkGreen, kMediumSeaGrey}) {
        recolour(m, c, colour);
    }
}

// ---- Munich, September 1938 (the three biplanes' Tour Complete look) ---------------------------

// The Munich band at a point: Dark Earth and Dark Green in blocky bands 3.2 u wide, slanting
// across the plane, swapping sides at the middle line (paint-variants.inc's v_camo, #250).
Rgb8 munich_band(Vec3 c) {
    const int k = static_cast<int>(std::floor((c.x + 0.55f * c.y) / 3.2f)) + (c.x < 0.0f ? 1 : 0);
    return (k & 1) != 0 ? kMunichEarth : kMunichGreen;
}

// Munich, September 1938, as approved (paint-variants.inc's camouflage, #250): the silver, the
// polished and the natural metal painted in Munich's bands, the wings' lower 0.3 black to port and
// white to starboard. A silver block takes the band at its middle. A wing's block is cut as the
// pictures cut it, into its lower 0.3 and its upper part in pieces about 2.8 u along the span, and
// a body block across the middle line into its halves; the pieces whose colour differs from the
// block's are laid over it as paint, kCover proud of it, so the structure doesn't move. The
// spinner, the struts and the bronze collector rings keep theirs.
void munich(std::vector<Block>& m) {
    const auto silver = [](const Block& b) {
        return !b.spinner && (b.colour == kUkSilver || b.colour == kUkMetal ||
                              b.colour == kSilverDark || b.colour == kSilver);
    };
    std::vector<Block> coats;
    for (Block& b : m) {
        if (!silver(b)) {
            continue;
        }
        const Block whole = b;
        const Block big = grown(whole, kCover);
        b.colour = munich_band(centre_of(whole));
        // A piece of `big` coloured as the same piece of `whole`, over b where they differ.
        const auto lay = [&coats, &b](Block piece, Rgb8 colour) {
            if (!(colour == b.colour)) {
                piece.colour = colour;
                coats.push_back(paint(piece));
            }
        };
        if (whole.part == Part::LeftWing || whole.part == Part::RightWing) {
            lay(layer(big, 0.0f, 0.3f), whole.part == Part::LeftWing ? kMunichBlack : kMunichWhite);
            const float len = std::abs(whole.corners[1].x - whole.corners[0].x);
            const int n = std::max(1, static_cast<int>(std::lround(len / 2.8f)));
            for (int i = 0; i < n; ++i) {
                const float t0 = static_cast<float>(i) / static_cast<float>(n);
                const float t1 = static_cast<float>(i + 1) / static_cast<float>(n);
                lay(split_x(layer(big, 0.3f, 1.0f), t0, t1),
                    munich_band(centre_of(split_x(layer(whole, 0.3f, 1.0f), t0, t1))));
            }
            continue;
        }
        float lo = whole.corners[0].x;
        float hi = lo;
        for (const Vec3& c : whole.corners) {
            lo = std::min(lo, c.x);
            hi = std::max(hi, c.x);
        }
        if (lo < -0.05f && hi > 0.05f && hi - lo > 1.0f) {
            for (const auto& [t0, t1] : {std::pair{0.0f, 0.5f}, std::pair{0.5f, 1.0f}}) {
                lay(split_x(big, t0, t1), munich_band(centre_of(split_x(whole, t0, t1))));
            }
        }
    }
    m.insert(m.end(), coats.begin(), coats.end());
}

// ---- Fury I (fury1) -----------------------------------------------------------------------------
// Plain: aluminium dope {196, 200, 206}, the nose polished {226, 229, 232}, polished-metal boss.

// The fuselage steps in at y -0.4, where the polished front box (1.22 u either side) meets the
// narrower rear fuselage (1.12 u), so each piece of paint takes its own side's section: given the
// front's at the joint, the rear decking stood 0.14 u off the fuselage there, tapering to 0.04 u at
// the fin, and the roundel's blue ring sank under it (#329).
Section fury_front(float /*y*/) {
    return {1.22f, -1.38f, 1.5f};
}
Section fury_rear(float y) {
    return section_at(-0.4f, {1.12f, -1.35f, 1.5f}, -8.4f, {0.26f, -0.64f, 0.81f}, y);
}

// ACE: No. 1 Squadron, a flight commander in yellow (N2). Air of Authority's No. 1 Squadron
// profile: "upper fuselage, fin and wheel hubs painted yellow to indicate flight commander": the
// decking down to 0.4 of the depth from the cockpit back to the fin, with the headrest fairing,
// the fin, the wheel hubs and the boss in yellow {232, 190, 40} (est.). No. 1's red bars (4 in,
// 0.27 u) are left off: under a pixel. Spinner yellow.
void fury_ace(std::vector<Block>& m) {
    cap(m, fury_front, 0.0f, -0.4f, 0.4f, kFlightYellow, Part::Fuselage);
    cap(m, fury_rear, -0.4f, -8.4f, 0.4f, kFlightYellow, Part::Tail);
    m.push_back(paint(taper_y(-0.3f, 0.45f + kProud, 1.45f, 1.65f + kProud, -2.7f, 0.2f + kProud,
                              1.3f, 1.36f + kProud, kFlightYellow, Part::Fuselage)));
    m.push_back(paint(taper_y(-8.4f, 0.24f, 0.81f, 3.51f, -6.35f, 0.24f, 0.81f, 0.94f,
                              kFlightYellow, Part::Tail)));
    wheel_discs(m, 2.05f, 2.46f, 3.92f, 5.5f, -4.55f, -2.97f, kFlightYellow);
    paint_spinner(m, kFlightYellow);
}

// TOUR COMPLETE: Munich 1938 (b). Dinger (fury1.md [U]). Spinner polished metal (est.).
void fury_tour(std::vector<Block>& m) {
    munich(m);
    paint_spinner(m, kUkMetal);
}

// ---- Gauntlet II (gauntlet2) --------------------------------------------------------------------
// Plain: aluminium dope, the natural-metal cowling and nose panels {128, 132, 140}, the bronze
// collector ring, a bare-metal hub.

// The front box to y 0.6 and the tail cone from there, a little lower on top (1.64 to its 1.66):
// each piece of paint takes its own side's section at the joint, as the Fury's (#329).
Section gauntlet_front(float /*y*/) {
    return {1.27f, -1.78f, 1.66f};
}
Section gauntlet_rear(float y) {
    return section_at(0.6f, {1.27f, -1.75f, 1.64f}, -7.8f, {0.3f, -0.95f, 0.6f}, y);
}

// ACE: No. 17 Squadron, 1936-38 (N2). Air of Authority, No. 17 Squadron markings, "Gauntlet II of
// No 17 Squadron (pre 1938 markings)": the upper fuselage black {30, 30, 30} from behind the
// cockpit to the fin, the top and the sides' upper 0.35, and blue wheel hubs {36, 56, 140} (est.).
// The squadron's black zigzag on the sides is under a pixel and left off. Spinner (hub) bare metal,
// as the profile's.
void gauntlet_ace(std::vector<Block>& m) {
    cap(m, gauntlet_front, 1.5f, 0.6f, 0.35f, kBlack, Part::Fuselage);
    cap(m, gauntlet_rear, 0.6f, -7.6f, 0.35f, kBlack, Part::Tail);
    wheel_discs(m, 2.25f, 2.75f, 5.11f, 7.19f, -5.0f, -2.92f, k17SqnBlue);
    paint_spinner(m, kSilver);
}

// TOUR COMPLETE: Munich 1938 (b), as the Fury's (gauntlet2.md [28]). Spinner (hub) bare metal (Air
// of Authority's camouflaged No. 17 Squadron Gauntlet II).
void gauntlet_tour(std::vector<Block>& m) {
    munich(m);
    paint_spinner(m, kSilver);
}

// ---- Gladiator I (gladiator1) -------------------------------------------------------------------
// Plain: aluminium dope, the natural-metal cowling {182, 186, 192}, silver-grey struts and legs,
// the bronze collector ring, a bare-metal spinner.

// The fuselage forward of y -1.0, and the rear fuselage and tail cone from there, a hair narrower
// (1.2 u to its 1.22): each piece of paint takes its own side's section at the joint, as the
// Fury's (#329).
Section gladiator_front(float y) {
    return section_at(-1.0f, {1.22f, -1.55f, 1.67f}, 7.4f, {1.37f, -1.55f, 1.45f}, y);
}
Section gladiator_rear(float y) {
    if (y >= -6.2f) {
        return section_at(-1.0f, {1.2f, -1.45f, 1.62f}, -6.2f, {0.76f, -0.76f, 1.02f}, y);
    }
    return section_at(-6.2f, {0.76f, -0.76f, 1.02f}, -9.0f, {0.2f, -0.45f, 0.8f}, y);
}

// No. 72 Squadron's bars, blue outside and a red centre a third of their depth, along the fuselage
// (y 4.1..-1.0 at z -0.4..0.6, then narrowing to y -4.0, z 0.05..0.15) and across the top wing (x
// 0..7.5, y 4.4..5.6), as Rick Kent's profile of K6130 (gladiator1.md [12]).
void gladiator_bars(std::vector<Block>& m) {
    constexpr float kTop = 3.03f;            // the top wing's upper surface at the root
    constexpr float kSlope = 0.42f / 12.35f; // and its rise
    const auto cut = [](float lo, float hi, float t) { return lo + (hi - lo) * t; };
    struct Run {
        float ya, lo_a, hi_a, yb, lo_b, hi_b;
        Part part;
        Section (*section)(float);
    };
    for (const Run& r :
         {Run{4.1f, -0.4f, 0.6f, -1.0f, -0.4f, 0.6f, Part::Fuselage, gladiator_front},
          Run{-1.0f, -0.4f, 0.6f, -4.0f, 0.05f, 0.15f, Part::Tail, gladiator_rear}}) {
        const auto at_a = [&r, &cut](float t) { return cut(r.lo_a, r.hi_a, t); };
        const auto at_b = [&r, &cut](float t) { return cut(r.lo_b, r.hi_b, t); };
        side_bar(m, r.section, r.ya, at_a(0.0f), at_a(1.0f / 3.0f), r.yb, at_b(0.0f),
                 at_b(1.0f / 3.0f), k72SqnBlue, r.part);
        side_bar(m, r.section, r.ya, at_a(1.0f / 3.0f), at_a(2.0f / 3.0f), r.yb, at_b(1.0f / 3.0f),
                 at_b(2.0f / 3.0f), k72SqnRed, r.part);
        side_bar(m, r.section, r.ya, at_a(2.0f / 3.0f), at_a(1.0f), r.yb, at_b(2.0f / 3.0f),
                 at_b(1.0f), k72SqnBlue, r.part);
    }
    constexpr float kBack = 4.4f;
    constexpr float kFront = 5.6f;
    const float c0 = cut(kBack, kFront, 1.0f / 3.0f);
    const float c1 = cut(kBack, kFront, 2.0f / 3.0f);
    for (const float s : {-1.0f, 1.0f}) {
        m.push_back(top_plate(s, 0.0f, 7.5f, kBack, c0, kTop, kSlope, k72SqnBlue));
        m.push_back(top_plate(s, 0.0f, 7.5f, c0, c1, kTop, kSlope, k72SqnRed));
        m.push_back(top_plate(s, 0.0f, 7.5f, c1, kFront, kTop, kSlope, k72SqnBlue));
    }
}

// ACE: No. 72 Squadron, K6130, the A Flight commander, Church Fenton, June 1937 (N2): the plain
// look (its struts and cowling as corrected); No. 72's bars; the red fin, y -8.3..-6.2, and red
// wheel discs (gladiator1.md [12][15]). Spinner red (est.: the flight colour, as the discs).
void gladiator_ace(std::vector<Block>& m) {
    gladiator_bars(m);
    wheel_discs(m, 2.5f, 3.08f, 5.17f, 7.05f, -4.89f, -3.01f, k72SqnRed);
    m.push_back(paint(
        taper_y(-8.3f, 0.24f, 0.8f, 3.73f, -6.2f, 0.24f, 0.8f, 1.04f, k72SqnRed, Part::Tail)));
    paint_spinner(m, k72SqnRed);
}

// TOUR COMPLETE: Munich 1938 (b), as approved: on the plain look as it was built then, its struts,
// cabane and legs dark {44, 44, 42} and its cowling camouflaged with the rest (gladiator1.md
// [24]). Spinner bare metal (est.).
void gladiator_tour(std::vector<Block>& m) {
    for (Block& b : m) {
        if (b.detail && b.colour == kUkStrut) {
            b.colour = kDark;
        }
    }
    munich(m);
    paint_spinner(m, kSilver);
}

// ---- Hurricane I (hurricane1) -------------------------------------------------------------------
// Plain: Dark Earth {116, 95, 70} and Dark Green {72, 72, 55} over Sky {187, 201, 165}; black
// spinner.

// ACE: the desert, No. 3 Squadron RAAF, 1941 (N2). 3 Sqn RAAF Association, Hurricane page 2: P3822,
// Benina, 26 February 1941, "Dark Earth and Midstone upper surfaces with Sky below": Dark Green's
// blocks Middle Stone {172, 124, 66}. Spinner Sky Blue {150, 186, 206} (est. colour): the same
// page, "the Sky Blue is swept up over the nose and wing leading edges ... and the spinner".
void hurricane1_ace(std::vector<Block>& m) {
    recolour(m, kDarkGreen, kMiddleStone);
    paint_spinner(m, kSkyBlue);
}

// TOUR COMPLETE: night fighter, No. 87 Squadron, winter 1940-41 (N3): every camouflage and
// underside block Special Night {40, 43, 47} (Gleed's P2798 "was painted all black for its night
// fighter role", WW2 in Review); its roundels and fin flash are the insignia (below). Spinner the
// game's red {196, 60, 44} (the owner's; "many intruder Hurricanes were painted matt black all
// over (except for the red spinner)", ww2aircraft.net; IWM's BE500 of No. 87).
void hurricane1_tour(std::vector<Block>& m) {
    overall_1940(m, kNight);
    paint_spinner(m, kSpinnerColour);
}

// ---- Spitfire I (spitfire1) ---------------------------------------------------------------------
// Plain: Dark Earth and Dark Green over Sky; black spinner.

Section spitfire_section(float y) {
    if (y >= -2.0f) {
        return {1.0f, -1.5f, 1.89f};
    }
    if (y >= -6.2f) {
        return section_at(-2.0f, {1.0f, -1.5f, 1.89f}, -6.2f, {0.67f, -0.95f, 1.52f}, y);
    }
    return section_at(-6.2f, {0.67f, -0.95f, 1.52f}, -10.4f, {0.25f, -0.43f, 1.3f}, y);
}

// ACE: winter 1940-41, the Sky band (N1): the 18 in Sky band round the rear fuselage, y
// -6.69..-7.84, and the port wing's underside Night (27 November 1940). Spinner Sky, ordered with
// the band (Dinger; Eduard Info 11/2025).
void spitfire1_ace(std::vector<Block>& m) {
    band(m, spitfire_section, -6.69f, -7.84f, kSky, -2.0f, {-6.2f});
    for (Block& b : m) {
        if (b.colour == kSky && b.part == Part::LeftWing) {
            b.colour = kNight;
        }
    }
    paint_spinner(m, kSky);
}

// TOUR COMPLETE: 1940, the black and white undersides (a): every Sky block Night to port and white
// {230, 230, 225} to starboard (spitfire1.md [10][11]); a coat across the middle line cut there.
// The Spitfire's undersides are all coats; a block of its structure in Sky would take the colour of
// its middle's side. Spinner black.
void spitfire1_tour(std::vector<Block>& m) {
    std::vector<Block> out;
    out.reserve(m.size() + 8);
    for (Block b : m) {
        if (!(b.colour == kSky) || b.spinner) {
            out.push_back(b);
            continue;
        }
        float lo = b.corners[0].x;
        float hi = lo;
        for (const Vec3& c : b.corners) {
            lo = std::min(lo, c.x);
            hi = std::max(hi, c.x);
        }
        if (hi <= 0.01f || lo >= -0.01f || !b.detail) {
            const bool to_port = hi <= 0.01f || (lo < -0.01f && hi > 0.01f && lo + hi < 0.0f);
            b.colour = to_port ? kNight : kUnderWhite;
            out.push_back(b);
            continue;
        }
        Block port = b;
        Block starboard = b;
        for (std::size_t i = 0; i < 8; ++i) {
            port.corners[i].x = std::min(port.corners[i].x, 0.0f);
            starboard.corners[i].x = std::max(starboard.corners[i].x, 0.0f);
        }
        port.colour = kNight;
        starboard.colour = kUnderWhite;
        out.push_back(port);
        out.push_back(starboard);
    }
    m = out;
    paint_spinner(m, kNight);
}

// ---- Beaufighter IF (beaufighter1) --------------------------------------------------------------
// Plain: Dark Earth and Dark Green over Sky (No. 252 Squadron, 1941); black spinners.

// ACE: night fighter, winter 1940-41 (N1): every camouflage and underside block Special Night.
// Dinger: the night fighter squadrons "adopted an all-over finish of black 'night' paint"; BAE
// Systems Heritage; US Naval Aviation News, 15 December 1943 (a No. 29 Squadron Mk IF). Spinners
// black.
void beaufighter_ace(std::vector<Block>& m) {
    overall_1940(m, kNight);
    paint_spinner(m, kNight);
}

// TOUR COMPLETE: Coastal Command, No. 236 Squadron's Mk IC T4800 'ND-C', Paris, 12 June 1942 (N2):
// the Temperate Sea Scheme, Dark Earth's blocks Extra Dark Sea Grey {86, 97, 100} and Dark Green's
// Dark Slate Grey {76, 86, 72} (est.), Sky below (iModeler, Gatward's aircraft: "the standard
// Coastal Command camouflage of Extra Dark Sea Grey, Dark Slate Grey and Sky"). Its spinners were
// "removed": the bare hubs dark {44, 44, 42} (est.).
void beaufighter_tour(std::vector<Block>& m) {
    recolour(m, kDarkEarth, kExtraDarkSeaGrey);
    recolour(m, kDarkGreen, kDarkSlateGrey);
    paint_spinner(m, kDark);
}

// ---- Hurricane IIc (hurricane2c) ----------------------------------------------------------------
// Plain: the Day Fighter Scheme, Ocean Grey {97, 106, 110} and Dark Green over Medium Sea Grey
// {142, 155, 156}; Sky spinner.

constexpr std::array<WingStation, 5> kHurricaneWing{{{1.33f, 0.33f, 6.83f, -1.62f, -0.67f},
                                                     {8.0f, 1.53f, 6.26f, -1.39f, -0.44f},
                                                     {8.0f, 1.53f, 6.26f, -1.24f, -0.64f},
                                                     {14.1f, 2.64f, 5.74f, -0.92f, -0.32f},
                                                     {15.38f, 3.9f, 4.9f, -0.85f, -0.25f}}};
constexpr std::array<WingStation, 3> kHurricaneTail{{{0.2f, -11.0f, -7.9f, 0.53f, 0.78f},
                                                     {3.4f, -10.65f, -8.42f, 0.53f, 0.78f},
                                                     {4.17f, -10.1f, -9.0f, 0.53f, 0.78f}}};

// A band across the Hurricane's fin and rudder from z0 to z1, in pieces either side of the fin's
// step at z 2.21, a hair proud of its 0.22 u half-thickness.
void hurricane_fin_band(std::vector<Block>& m, float z0, float z1, Rgb8 colour) {
    const auto lead_a = [](float z) { return -7.33f - 0.78f * (z - 0.93f) / 1.28f; };
    const auto trail_a = [](float z) { return -12.03f + 0.13f * (z - 0.55f) / 1.66f; };
    const auto lead_b = [](float z) { return -8.11f - 1.33f * (z - 2.21f) / 1.27f; };
    const auto trail_b = [](float z) { return -11.9f + 0.6f * (z - 2.21f) / 1.27f; };
    constexpr float kHalf = 0.22f + kProud;
    const float a1 = std::min(z1, 2.21f);
    m.push_back(paint(
        profile(kHalf, {{{trail_a(z0), z0}, {lead_a(z0), z0}, {lead_a(a1), a1}, {trail_a(a1), a1}}},
                colour, Part::Tail)));
    if (z1 > 2.21f) {
        m.push_back(paint(profile(kHalf,
                                  {{{trail_b(2.21f), 2.21f},
                                    {lead_b(2.21f), 2.21f},
                                    {lead_b(z1), z1},
                                    {trail_b(z1), z1}}},
                                  colour, Part::Tail)));
    }
}

// ACE: ACSEA 1945, the white bands (se). The Far East's Temperate Land Scheme over Medium Sea Grey
// (Dark Earth in Ocean Grey's place; Air Force Order (India), April 1944) with Air Command South
// East Asia's identification markings from 1 February 1945: "a White spinner with a 28 inch wide
// band around the main planes and 18 inch wide bands around the tailplanes and fin"
// (ww2aircraft.net, "Frank Carey's Hurricanes in Burma", after Bridgewater). White {236, 236, 232}:
// the wing bands x 6.9..8.7, the tailplane bands x 1.6..2.75, the fin band z 1.3..2.45 (places
// est.). Spinner white.
void hurricane2c_ace(std::vector<Block>& m) {
    recolour(m, kOceanGrey, kDarkEarth);
    wing_band(m, kHurricaneWing, 6.9f, 8.7f, kUkWhite);
    wing_band(m, kHurricaneTail, 1.6f, 2.75f, kUkWhite, true);
    hurricane_fin_band(m, 1.3f, 2.45f, kUkWhite);
    paint_spinner(m, kUkWhite);
}

// TOUR COMPLETE: night intruder, No. 87 Squadron, 1942 (nf): Special Night over everything (IWM
// COL 186, BE500 'LK-A', "an all-black scheme known in the RAF as 'Special Night'"; IWM CH 6937);
// the gun metal cannon stay; its roundels and fin flash are the insignia (below). Spinner the
// game's red (the owner's; red in COL 186, "dull red" on No. 87's night Hurricanes,
// ww2aircraft.net).
void hurricane2c_tour(std::vector<Block>& m) {
    overall_day(m, kNight);
    paint_spinner(m, kSpinnerColour);
}

// ---- Spitfire Vb (spitfire5b) -------------------------------------------------------------------
// Plain: the Day Fighter Scheme; Sky spinner.

constexpr std::array<WingStation, 5> kSpitfireWing{{{1.2f, 0.55f, 6.85f, -1.63f, -0.82f},
                                                    {6.2f, 0.82f, 6.66f, -1.05f, -0.35f},
                                                    {10.5f, 1.8f, 6.15f, -0.54f, 0.05f},
                                                    {12.7f, 2.84f, 5.59f, -0.28f, 0.25f},
                                                    {14.15f, 4.25f, 4.65f, -0.11f, 0.39f}}};

// ACE: Western Desert, 1942 (ds): the Vb (trop) in the Desert Scheme (AMO A.664/42), Middle Stone
// and Dark Earth over Azure Blue (est.); the Desert Air Force's Vbs of Nos. 92, 145 and 601
// Squadrons. Spinner Middle Stone (the order's; "Dull Red" the alternative).
void spitfire5b_ace(std::vector<Block>& m) {
    desert(m);
    paint_spinner(m, kMiddleStone);
}

// TOUR COMPLETE: D-Day, June 1944 (dd): five 18 in (1.154 u) invasion stripes round the rear
// fuselage, y -1.98 back to -7.75, and round each wing, x 1.45..7.22 (est.: 6 in inboard of the
// roundels), on the Day Fighter Scheme (US Navy 80-G-302108, a VCS-7 Spitfire at Lee-on-Solent;
// No. 402 Squadron's BL547). Spinner Sky (AP 2656A). The model keeps its full span (many 1944 Vbs
// were clipped LF Vbs).
void spitfire5b_tour(std::vector<Block>& m) {
    invasion(m, spitfire_section, -1.98f, -2.0f, {-2.0f, -6.2f}, kSpitfireWing, 1.45f, 1.154f,
             true);
    paint_spinner(m, kSky);
}

// ---- Typhoon Ib (typhoon1b) ---------------------------------------------------------------------
// Plain: the Day Fighter Scheme; Sky spinner.

Section typhoon_section(float y) {
    return y >= -4.6f
               ? section_at(0.2f, {1.25f, -1.97f, 1.74f}, -4.6f, {0.82f, -1.56f, 1.34f}, y)
               : section_at(-4.6f, {0.82f, -1.56f, 1.34f}, -10.67f, {0.35f, -1.36f, 1.0f}, y);
}
constexpr std::array<WingStation, 6> kTyphoonWing{{{1.45f, 1.42f, 8.24f, -1.82f, -0.76f},
                                                   {5.8f, 2.16f, 7.94f, -1.82f, -0.76f},
                                                   {10.66f, 2.99f, 7.6f, -1.12f, -0.42f},
                                                   {14.6f, 3.66f, 7.32f, -0.55f, -0.13f},
                                                   {15.5f, 4.05f, 6.95f, -0.42f, -0.12f},
                                                   {15.98f, 4.9f, 5.9f, -0.3f, -0.18f}}};

// ACE: its 1943 marks (m43), February 1943 to D-Day (Bob Pearson, Painting Up a Storm;
// typhoon1b.md, Look (b)): the 18 in Sky band y -6.2..-7.35; a yellow {224, 176, 48} stripe over
// each inner cannon from the leading to the trailing edge, x 5.82..6.98 (18 in); yellow along the
// outer leading edges x 8.6..14.5, 0.3 u deep; and underneath, four 12 in black stripes 24 in
// apart from the root, white between. Spinner Sky in front and black behind ("paint the rear of
// the spinner in black, leaving the front in Sky", Pearson, DN317, March 1943; the split est. half
// way): the spinner Sky, its back half a coat of black over it, kCover proud.
void typhoon_ace(std::vector<Block>& m) {
    for (const float side : {-1.0f, 1.0f}) {
        stripe(m, side, kTyphoonWing, 5.82f, 6.98f, kMarkYellow, true);
        stripe(m, side, kTyphoonWing, 8.6f, 14.5f, kMarkYellow, true, 0.3f);
        constexpr std::array<float, 8> kUnder{1.45f, 2.22f, 3.76f, 4.53f,
                                              6.06f, 6.83f, 8.37f, 9.14f};
        for (std::size_t i = 0; i + 1 < kUnder.size(); ++i) {
            stripe(m, side, kTyphoonWing, kUnder[i], kUnder[i + 1], i % 2 == 0 ? kBlack : kUkWhite,
                   false);
        }
    }
    band(m, typhoon_section, -6.2f, -7.35f, kSky, -4.6f);
    std::vector<Block> coats;
    for (Block& b : m) {
        if (!b.spinner) {
            continue;
        }
        b.colour = kSky;
        // Its back half (corners 0, 1, 4, 5 are its back, 3, 2, 7, 6 its front).
        const Block big = grown(b, kCover);
        Block rear = big;
        for (const auto& [back, front] :
             {std::pair{0, 3}, std::pair{1, 2}, std::pair{4, 7}, std::pair{5, 6}}) {
            rear.corners[static_cast<std::size_t>(front)] =
                mix(big.corners[static_cast<std::size_t>(back)],
                    big.corners[static_cast<std::size_t>(front)], 0.5f);
        }
        rear.colour = kBlack;
        rear.spinner = false;
        coats.push_back(paint(rear));
    }
    m.insert(m.end(), coats.begin(), coats.end());
}

// TOUR COMPLETE: June 1944, the invasion stripes (ns): five 18 in stripes round the rear fuselage
// y -0.45 back to -6.22 and round each wing from x 2.85 out (est.: 6 in inboard of the roundels),
// the Sky band y -6.2..-7.35 behind them (Wikipedia, Invasion stripes; typhoon1b.md). Spinner Sky
// (AP 2656A; est. for June 1944). The model keeps its car doors (most June 1944 Typhoons had the
// bubble hood).
void typhoon_tour(std::vector<Block>& m) {
    band(m, typhoon_section, -6.2f, -7.35f, kSky, -4.6f, {-4.6f});
    invasion(m, typhoon_section, -0.45f, -4.6f, {-4.6f}, kTyphoonWing, 2.85f, 1.154f, true);
    paint_spinner(m, kSky);
}

// ---- Spitfire IX (spitfire9) --------------------------------------------------------------------
// Plain: the Day Fighter Scheme; Sky spinner. Its fuselage and wing are the Vb's, 0.43 u aft.

Section spitfire9_section(float y) {
    return y >= -6.63f
               ? section_at(-2.43f, {1.0f, -1.5f, 1.89f}, -6.63f, {0.67f, -0.95f, 1.52f}, y)
               : section_at(-6.63f, {0.67f, -0.95f, 1.52f}, -10.83f, {0.25f, -0.43f, 1.3f}, y);
}
constexpr std::array<WingStation, 5> kSpitfire9Wing{{{1.2f, 0.12f, 6.42f, -1.63f, -0.82f},
                                                     {6.2f, 0.39f, 6.23f, -1.05f, -0.35f},
                                                     {10.5f, 1.37f, 5.72f, -0.54f, 0.05f},
                                                     {12.7f, 2.41f, 5.16f, -0.28f, 0.25f},
                                                     {14.15f, 3.82f, 4.22f, -0.11f, 0.39f}}};

// ACE: Tunisia, No. 92 Squadron, spring 1943 (ds): the Desert Scheme, Middle Stone and Dark Earth
// over Azure Blue (est.): Spitfire IXc EN152 'QJ-3' of No. 92 (East India) Squadron, Desert Air
// Force, at Bou Goubrine (aerialcombat.co.uk, from the photographs). Spinner black (est.: "almost
// certainly" black or Night, the same page).
void spitfire9_ace(std::vector<Block>& m) {
    desert(m);
    paint_spinner(m, kBlack);
}

// TOUR COMPLETE: June 1944, the invasion stripes (ns): five 18 in stripes round the rear fuselage
// from y -2.41 back to -8.18 (the aft white over the Sky band's place) and round each wing x
// 1.45..7.22 (est.) (spitfire9.md, look b2; IWM, W/C Page's IXE at Longues, June 1944). Spinner Sky
// (AP 2656A).
void spitfire9_tour(std::vector<Block>& m) {
    invasion(m, spitfire9_section, -2.41f, -2.43f, {-2.43f, -6.63f}, kSpitfire9Wing, 1.45f, 1.154f,
             true);
    paint_spinner(m, kSky);
}

// ---- Mosquito FB.VI (mosquito6) -----------------------------------------------------------------
// Plain: the Day Fighter Scheme; Ocean Grey spinners {97, 106, 110}.

Section mosquito_section(float y) {
    if (y >= -4.0f) {
        return section_at(4.3f, {1.5f, -2.35f, 1.93f}, -4.0f, {1.39f, -1.15f, 1.82f}, y);
    }
    if (y >= -9.67f) {
        return section_at(-4.0f, {1.39f, -1.15f, 1.82f}, -9.67f, {0.87f, -0.32f, 1.74f}, y);
    }
    return section_at(-9.67f, {0.87f, -0.32f, 1.74f}, -14.0f, {0.6f, 0.43f, 1.44f}, y);
}
constexpr std::array<WingStation, 6> kMosquitoWing{{{7.36f, 1.36f, 9.0f, -0.15f, 1.05f},
                                                    {12.41f, 2.99f, 8.72f, 0.28f, 1.07f},
                                                    {17.07f, 4.49f, 8.46f, 0.7f, 1.2f},
                                                    {19.6f, 5.36f, 8.33f, 0.93f, 1.25f},
                                                    {20.4f, 6.05f, 8.12f, 1.05f, 1.24f},
                                                    {20.84f, 6.95f, 7.45f, 1.12f, 1.2f}}};

// The stripes of June 1944 on a twin: five 24 in (1.538 u) bands round the fuselage from y -2.13
// back to -9.82 and (with `wings`) round each wing, top and bottom, x 8.90..16.59 (24 in outboard
// of the nacelles), as No. 613 Squadron's NS898 at Lasham wore them (mosquito6.md, look b).
void mosquito_stripes(std::vector<Block>& m, bool wings) {
    invasion(m, mosquito_section, -2.13f, -4.0f, {-4.0f, -9.67f}, kMosquitoWing, 8.9f, 1.538f,
             wings);
}

// ACE: coastal strike wing, autumn 1944 (cs): "AEAF invasion stripes [were applied] around the
// wings and fuselage of all coastal strike Mosquitoes. By September 1944, the invasion stripes
// were limited to the fuselage" (worldwarphotos.info, RS625): the fuselage's stripes, none on the
// wings. Spinners Ocean Grey (est.).
void mosquito_ace(std::vector<Block>& m) {
    mosquito_stripes(m, false);
    paint_spinner(m, kOceanGrey);
}

// TOUR COMPLETE: June 1944, the invasion stripes (ns), round the fuselage and the wings. Spinners
// Ocean Grey (est., the plain look's).
void mosquito_tour(std::vector<Block>& m) {
    mosquito_stripes(m, true);
    paint_spinner(m, kOceanGrey);
}

// ---- Tempest V (tempest5) -----------------------------------------------------------------------
// Plain: the Day Fighter Scheme; Sky spinner.

Section tempest_section(float y) {
    if (y >= -2.0f) {
        return section_at(0.4f, {1.32f, -1.64f, 1.88f}, -2.0f, {1.11f, -1.55f, 1.75f}, y);
    }
    if (y >= -6.0f) {
        return section_at(-2.0f, {1.11f, -1.55f, 1.75f}, -6.0f, {0.73f, -1.22f, 1.47f}, y);
    }
    return section_at(-6.0f, {0.73f, -1.22f, 1.47f}, -11.33f, {0.3f, -0.98f, 1.4f}, y);
}
constexpr std::array<WingStation, 7> kTempestWing{{{1.38f, 0.76f, 7.68f, -1.78f, -0.98f},
                                                   {6.0f, 1.21f, 7.65f, -1.73f, -0.91f},
                                                   {10.0f, 2.01f, 7.51f, -1.31f, -0.75f},
                                                   {13.0f, 3.23f, 7.23f, -1.01f, -0.59f},
                                                   {14.8f, 3.85f, 6.9f, -0.62f, -0.36f},
                                                   {15.4f, 4.25f, 6.75f, -0.6f, -0.33f},
                                                   {15.77f, 5.1f, 6.05f, -0.5f, -0.38f}}};
constexpr std::array<WingStation, 3> kTempestTail{{{0.5f, -11.33f, -7.57f, 0.6f, 1.1f},
                                                   {2.6f, -10.89f, -7.85f, 0.68f, 1.02f},
                                                   {4.6f, -10.39f, -8.21f, 0.75f, 0.95f}}};

// ACE: the TT.5 target tug, post-war (tt): the Tempest V's own target-tug conversion, "finished in
// Aluminium" with "the elevators and ailerons yellow" (The Hawker Tempest Page, Colours and
// markings): aluminium {196, 200, 206} over everything, yellow {224, 176, 48} ailerons
// (x 9.6..14.6, 1.0 u forward of the trailing edge, est.) and elevators (x 0.6..4.4, 1.3 u, est.),
// top and bottom. Its diagonal black and yellow stripes under the wings are left off (underneath,
// and they'd need diagonal blocks). Spinner aluminium (est.).
void tempest_ace(std::vector<Block>& m) {
    overall_day(m, kUkSilver);
    for (const float side : {-1.0f, 1.0f}) {
        for (const bool top : {true, false}) {
            stripe(m, side, kTempestWing, 9.6f, 14.6f, kMarkYellow, top, 1.0f, false, false, true);
            stripe(m, side, kTempestTail, 0.6f, 4.4f, kMarkYellow, top, 1.3f, false, true, true);
        }
    }
    paint_spinner(m, kUkSilver);
}

// TOUR COMPLETE: June to August 1944, the Newchurch Wing (jn): the 18 in Sky band y -6.42..-7.57;
// five 18 in stripes round the rear fuselage ahead of it (y -0.65..-6.42, white first and last) and
// round each wing, top and bottom, x 2.85..8.62 ("6 inches inboard of the upper wing roundels");
// the yellow outer leading edges x 7.2..15.6, 0.3 u deep, over the stripes ("from the outboard
// cannon to the wingtip"; The Hawker Tempest Page; IWM CH 14095, No. 3 Squadron's JF-Z). Spinner
// Sky.
void tempest_tour(std::vector<Block>& m) {
    constexpr float kStripe = 1.154f;
    band(m, tempest_section, -6.42f, -7.57f, kSky, -2.0f, {-2.0f, -6.0f});
    for (int i = 0; i < 5; ++i) {
        const Rgb8 colour = i % 2 == 0 ? kUkWhite : kBlack;
        const float back = -6.42f + kStripe * static_cast<float>(4 - i);
        band(m, tempest_section, back + kStripe, back, colour, -2.0f, {-2.0f, -6.0f});
        const float in = 2.85f + kStripe * static_cast<float>(i);
        wing_band(m, kTempestWing, in, in + kStripe, colour);
    }
    for (const float side : {-1.0f, 1.0f}) {
        stripe(m, side, kTempestWing, 7.2f, 15.6f, kMarkYellow, true, 0.3f, true);
    }
    paint_spinner(m, kSky);
}

// ---- Insignia (insignia\uk.md, approved in insignia\pics; colours by era, design/insignia.md) ---
//
// Where a look's insignia are its plain look's (the same year and air force), it wears those:
// insignia::plain_insignia. The others are built here, at the plain sets' places (insignia.cpp's
// uk_plain, copied) unless said.

// A UK plane's places: the upper wing's roundel, the under wing's, the fuselage's (its centre and
// the side's distance out), and the fin flash's rear edge (the rudder hinge) and base.
struct Places {
    Vec3 upper;
    Vec3 under;
    float body_y = 0.0f;
    float body_z = 0.0f;
    float body_x = 0.0f;
    float hinge = 0.0f;
    float base = 0.0f;
};
// The biplanes carry no fin flash (hinge and base unused).
constexpr Places kFuryPlaces{
    {9.0f, 4.0f, 3.1f}, {7.9f, 1.95f, -1.14f}, -2.2f, 0.1f, 0.93f, 0.0f, 0.0f};
constexpr Places kGauntletPlaces{
    {10.9f, 4.7f, 3.44f}, {10.9f, 3.25f, -1.39f}, -1.3f, 0.0f, 1.05f, 0.0f, 0.0f};
constexpr Places kGladiatorPlaces{
    {10.6f, 5.0f, 3.39f}, {10.6f, 3.2f, -1.25f}, -0.9f, 0.1f, 1.2f, 0.0f, 0.0f};
constexpr Places kHurricanePlaces{
    {10.5f, 4.0f, -0.51f}, {10.5f, 4.0f, -1.1f}, -2.1f, 0.1f, 1.24f, -10.9f, 0.8f};
constexpr Places kSpitfirePlaces{
    {9.4f, 3.9f, -0.05f}, {9.4f, 3.9f, -0.6f}, -2.12f, 0.5f, 1.0f, -10.3f, 1.35f};
constexpr Places kBeaufighterPlaces{
    {19.5f, 6.4f, 1.05f}, {19.5f, 6.4f, 0.7f}, -5.0f, 0.2f, 1.3f, -13.29f, 1.66f};
// The No. 87 night Hurricane IIc's own (uk-redo-b, kept as approved): the upper B centred x 9.6,
// mid-chord (IWM CH 3507, BD867 from above; moved out so the whole disc is on the outer panel), the
// fuselage A1 at y -2.5, z 0.0 (IWM COL 186, BE500).
constexpr Places kNightIIcPlaces{
    {9.6f, 3.97f, -0.56f}, {9.6f, 3.97f, -1.15f}, -2.5f, 0.0f, 1.2f, -10.9f, 0.8f};
constexpr Places kTempestPlaces{
    {10.54f, 4.85f, -0.72f}, {10.54f, 4.85f, -1.2f}, -1.8f, 0.1f, 1.13f, -11.33f, 1.45f};

insignia::Insignia put(insignia::Mark mark, insignia::Surface on, insignia::Sides sides, Vec3 at) {
    return {std::move(mark), on, sides, at};
}

// A roundel of a type, `inches` across.
insignia::Mark roundel(insignia::Roundel type, float inches, const insignia::RafColours& c) {
    return insignia::raf_roundel(type, insignia::in(inches), c);
}

// A roundel given ring by ring (outside diameters in inches, outermost first).
insignia::Mark ringed(std::initializer_list<std::pair<float, Rgb8>> list) {
    std::vector<insignia::Ring> out;
    for (const auto& [inches, colour] : list) {
        out.push_back({insignia::in(inches), colour});
    }
    return insignia::rings(out);
}

// A set: `upper` on both upper wings, `under` under both (none if empty), `body` on both sides of
// the fuselage, and `fin` on the fin (none if empty).
insignia::InsigniaSet raf_set(const Places& p, const insignia::Mark& upper,
                              const insignia::Mark& under, const insignia::Mark& body,
                              const insignia::Mark& fin) {
    insignia::InsigniaSet s;
    s.push_back(put(upper, insignia::Surface::WingTop, insignia::Sides::Both, p.upper));
    if (!under.pieces.empty()) {
        s.push_back(put(under, insignia::Surface::WingUnder, insignia::Sides::Both, p.under));
    }
    s.push_back(
        put(body, insignia::Surface::Side, insignia::Sides::Both, {p.body_x, p.body_y, p.body_z}));
    if (!fin.pieces.empty()) {
        s.push_back(
            put(fin, insignia::Surface::Fin, insignia::Sides::Both, {0.0f, p.hinge, p.base}));
    }
    return s;
}

// Munich, September 1938 (the biplanes' Tour Complete): Type B on the top of the upper wing and on
// the fuselage, at the plain set's places and sizes; nothing underneath (the June 1938 signal,
// Dinger) and no rudder stripes (gone by 1934). The 1938-45 dull colours.
insignia::InsigniaSet munich_set(const Places& p, float upper, float body) {
    using insignia::Roundel;
    return raf_set(p, roundel(Roundel::B, upper, insignia::kRafDull), {},
                   roundel(Roundel::B, body, insignia::kRafDull), {});
}

// The night fighters' and Coastal aircraft's set of 1940-42 (A926/40, A513/41): Type B on the
// upper wings, A1 on the fuselage, the 1940 fin flash, nothing underneath.
insignia::InsigniaSet no_under_set(const Places& p, float upper, const insignia::Mark& body,
                                   const insignia::RafColours& c) {
    return raf_set(p, roundel(insignia::Roundel::B, upper, c), {}, body,
                   insignia::raf_fin_flash(insignia::Flash::F1940, c));
}

// The Hurricane's fuselage A1, Hawker's: a 35 in Type A (red 7, white 21) in a 5 in yellow ring.
insignia::Mark hawker_a1(const insignia::RafColours& c) {
    return ringed({{45.0f, c.yellow}, {35.0f, c.blue}, {21.0f, c.white}, {7.0f, c.red}});
}

// The Spitfire I's 1940 sets (both its looks, uk.md 5): B 56 in on the upper wings, A1 35 in on the
// fuselage, the 1940 flash; under the wings Type A 50 in, the one on the black port underside
// ringed yellow (A926/40 1(d); from 4 June 1940 on the black and white undersides, Dinger): a 36 in
// Type A in a 7 in ring, 50 in in all (est., as the Whirlwind's).
insignia::InsigniaSet spitfire1_set() {
    using insignia::Roundel;
    const insignia::RafColours& c = insignia::kRafDull;
    insignia::InsigniaSet s =
        raf_set(kSpitfirePlaces, roundel(Roundel::B, 56.0f, c), {}, roundel(Roundel::A1, 35.0f, c),
                insignia::raf_fin_flash(insignia::Flash::F1940, c));
    s.push_back(put(ringed({{50.0f, c.yellow}, {36.0f, c.blue}, {21.6f, c.white}, {7.2f, c.red}}),
                    insignia::Surface::WingUnder, insignia::Sides::Left, kSpitfirePlaces.under));
    s.push_back(put(roundel(Roundel::A, 50.0f, c), insignia::Surface::WingUnder,
                    insignia::Sides::Right, kSpitfirePlaces.under));
    return s;
}

// ---- Each plane's looks -------------------------------------------------------------------------

using Painter = void (*)(std::vector<Block>&);
struct Painters {
    Painter ace;
    Painter tour;
};

std::optional<Painters> painters_of(ModelId id) {
    switch (id) {
    case ModelId::Fury:
        return Painters{fury_ace, fury_tour};
    case ModelId::Gauntlet:
        return Painters{gauntlet_ace, gauntlet_tour};
    case ModelId::Gladiator:
        return Painters{gladiator_ace, gladiator_tour};
    case ModelId::Hurricane:
        return Painters{hurricane1_ace, hurricane1_tour};
    case ModelId::Spitfire:
        return Painters{spitfire1_ace, spitfire1_tour};
    case ModelId::Beaufighter:
        return Painters{beaufighter_ace, beaufighter_tour};
    case ModelId::Hurricane2c:
        return Painters{hurricane2c_ace, hurricane2c_tour};
    case ModelId::Spitfire5b:
        return Painters{spitfire5b_ace, spitfire5b_tour};
    case ModelId::Typhoon:
        return Painters{typhoon_ace, typhoon_tour};
    case ModelId::Spitfire9:
        return Painters{spitfire9_ace, spitfire9_tour};
    case ModelId::Mosquito:
        return Painters{mosquito_ace, mosquito_tour};
    case ModelId::Tempest5:
        return Painters{tempest_ace, tempest_tour};
    default:
        return std::nullopt;
    }
}

struct Names {
    LookInfo ace;
    LookInfo tour;
};

std::optional<Names> names_of(PlaneId id) {
    switch (id) {
    case PlaneId::Fury1:
        return Names{{"NO. 1 SQN FLIGHT COMMANDER", 1933}, {"MUNICH", 1938}};
    case PlaneId::Gauntlet2:
        return Names{{"NO. 17 SQN BLACK DECKING", 1936}, {"MUNICH", 1938}};
    case PlaneId::Gladiator1:
        return Names{{"NO. 72 SQN K6130", 1937}, {"MUNICH", 1938}};
    case PlaneId::Hurricane1:
        return Names{{"DESERT, NO. 3 SQN RAAF", 1941}, {"NO. 87 SQN NIGHT FIGHTER", 1940}};
    case PlaneId::Spitfire1:
        return Names{{"SKY BAND, WINTER", 1940}, {"BLACK-AND-WHITE UNDERSIDES", 1940}};
    case PlaneId::Beaufighter1:
        return Names{{"NIGHT FIGHTER", 1940}, {"COASTAL COMMAND T4800", 1942}};
    case PlaneId::Hurricane2c:
        return Names{{"BURMA SEAC BANDS", 1945}, {"NO. 87 SQN NIGHT INTRUDER", 1942}};
    case PlaneId::Spitfire5b:
        return Names{{"WESTERN DESERT", 1942}, {"D-DAY STRIPES", 1944}};
    case PlaneId::Typhoon1b:
        return Names{{"RECOGNITION MARKS", 1943}, {"INVASION STRIPES", 1944}};
    case PlaneId::Spitfire9:
        return Names{{"NO. 92 SQN TUNISIA", 1943}, {"INVASION STRIPES", 1944}};
    case PlaneId::Mosquito6:
        return Names{{"COASTAL STRIKE WING", 1944}, {"INVASION STRIPES", 1944}};
    case PlaneId::Tempest5:
        // The TT.5 conversions flew 1948-55 (The Hawker Tempest Page; uk-redo-b's question 6).
        return Names{{"TT.5 TARGET TUG", 1948}, {"INVASION STRIPES, YELLOW EDGES", 1944}};
    default:
        return std::nullopt;
    }
}

} // namespace uk_looks

bool paint_look_uk(ModelId id, Look look, std::vector<Block>& m) {
    const std::optional<uk_looks::Painters> p = uk_looks::painters_of(id);
    if (look == Look::Plain || !p) {
        return false;
    }
    (look == Look::Ace ? p->ace : p->tour)(m);
    return true;
}

std::optional<insignia::InsigniaSet> look_insignia_uk(ModelId id, Look look) {
    using insignia::Flash;
    using insignia::Roundel;
    using uk_looks::kBeaufighterPlaces;
    using uk_looks::kFuryPlaces;
    using uk_looks::kGauntletPlaces;
    using uk_looks::kGladiatorPlaces;
    using uk_looks::kHurricanePlaces;
    using uk_looks::kNightIIcPlaces;
    using uk_looks::kSpitfirePlaces;
    using uk_looks::kTempestPlaces;
    using uk_looks::munich_set;
    using uk_looks::no_under_set;
    using uk_looks::raf_set;
    using uk_looks::ringed;
    using uk_looks::roundel;
    if (look == Look::Plain) {
        return std::nullopt;
    }
    const bool ace = look == Look::Ace;
    const insignia::RafColours& dull = insignia::kRafDull;
    const insignia::RafColours& night = insignia::kRafNight;
    switch (id) {
    case ModelId::Fury:
        // Ace: No. 1 Squadron about 1933, as plain (the 1930-34 set, bright; the yellow fin ahead
        // of the striped rudder). Tour Complete: Munich, B 48 in and 28 in.
        return ace ? insignia::plain_insignia(id) : munich_set(kFuryPlaces, 48.0f, 28.0f);
    case ModelId::Gauntlet:
        // Ace: No. 17 Squadron 1936-38, as plain (bright). Tour Complete: Munich, B 44 and 24 in.
        return ace ? insignia::plain_insignia(id) : munich_set(kGauntletPlaces, 44.0f, 24.0f);
    case ModelId::Gladiator:
        // Ace: K6130 in 1937, as plain (bright). Tour Complete: Munich, B 44 and 24 in.
        return ace ? insignia::plain_insignia(id) : munich_set(kGladiatorPlaces, 44.0f, 24.0f);
    case ModelId::Hurricane:
        // Ace: the desert in 1941, as plain (the day fighters' set). Tour Complete: the night set,
        // B 49 in upper, Hawker's 45 in A1, the 1940 flash (A926/40 1(c); BE500), none underneath,
        // the red bright (owner).
        return ace ? insignia::plain_insignia(id)
                   : no_under_set(kHurricanePlaces, 49.0f, uk_looks::hawker_a1(night), night);
    case ModelId::Spitfire:
        return uk_looks::spitfire1_set();
    case ModelId::Beaufighter:
        // B 50 in upper, A1 35 in, the 1940 flash, none underneath: the night fighter's (A926/40,
        // the red bright) and Coastal Command's (A513/41).
        return no_under_set(kBeaufighterPlaces, 50.0f,
                            roundel(Roundel::A1, 35.0f, ace ? night : dull), ace ? night : dull);
    case ModelId::Hurricane2c:
        if (ace) {
            // SEAC, no red: 32 in roundels (light blue 12.8 in) on and under the wings, a 16 in one
            // (light blue 7 in) on the fuselage, the 24 x 16 in two-blue flash (uk.md 7; the
            // Spitfire VIII's sizes, est. for the Hurricane).
            return raf_set(
                kHurricanePlaces, roundel(Roundel::Seac, 32.0f, dull),
                roundel(Roundel::Seac, 32.0f, dull),
                ringed({{16.0f, insignia::kSeacDarkBlue}, {7.0f, insignia::kSeacLightBlue}}),
                insignia::raf_fin_flash(Flash::Seac, dull));
        }
        // The night set at the IIc's own places: B 49 in, A1 35 in, the 1940 flash, none under.
        return no_under_set(kNightIIcPlaces, 49.0f, roundel(Roundel::A1, 35.0f, night), night);
    case ModelId::Spitfire5b:
        // Both 1942 and later: the July 1942 set (A664/42), B 56, C 32 under, C1 36, the 1942
        // flash, at the plain set's places.
        return raf_set(kSpitfirePlaces, roundel(Roundel::B, 56.0f, dull),
                       roundel(Roundel::C, 32.0f, dull), roundel(Roundel::C1, 36.0f, dull),
                       insignia::raf_fin_flash(Flash::F1942, dull));
    case ModelId::Typhoon:
    case ModelId::Spitfire9:
    case ModelId::Mosquito:
        // Every look as plain: the July 1942 set (the Mosquito's with nothing underneath).
        return insignia::plain_insignia(id);
    case ModelId::Tempest5:
        if (ace) {
            // The TT.5: Type D on all six surfaces from May 1947, 48 in on and under the wings and
            // 36 in on the fuselage (est.), the three equal stripes on the fin; the post-war bright
            // colours (owner).
            const insignia::RafColours& bright = insignia::kRafBright;
            return raf_set(kTempestPlaces, roundel(Roundel::D, 48.0f, bright),
                           roundel(Roundel::D, 48.0f, bright), roundel(Roundel::D, 36.0f, bright),
                           insignia::raf_fin_flash(Flash::F1947, bright));
        }
        return insignia::plain_insignia(id);
    default:
        return std::nullopt;
    }
}

std::optional<LookInfo> look_info_uk(PlaneId id, Look look) {
    if (look == Look::Plain) {
        return std::nullopt;
    }
    const std::optional<uk_looks::Names> names = uk_looks::names_of(id);
    if (!names) {
        return std::nullopt;
    }
    return look == Look::Ace ? names->ace : names->tour;
}
