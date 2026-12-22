// The unlockable looks of Japan's line: the A2N3 to the N1K2-J (design/looks/jp.md): each fighter's
// Ace and Tour Complete look, with their real spinners and national insignia, approved by the
// contributor's reviewer (2026-12-22; the owner's confirmation pending). Included by
// core/fighter.cpp inside its anonymous namespace, after the models' helpers and the UK's looks,
// whose paint helpers it uses; see the contract there.
//
// Colours change block by block and marks are paint blocks a hair proud; the spinner is found by
// its mark (Block::spinner). A camouflage or a mottle keeps each block whole and lays its patches
// over it as paint. Places are in model u (x out to the right wingtip, y forward, z up, 1.3 ft per
// u).

namespace jp_looks {

using uk_looks::paint_spinner;
using uk_looks::recolour;

// ---- Colours (design/looks/jp.md, Colours; the looks' own are all est.)
// --------------------------

constexpr Rgb8 kSilverHub{182, 186, 192};   // a bare-metal hub or spinner, and bare metal
constexpr Rgb8 kArmyDarkGreen{50, 63, 51};  // Munsell 10GY 2.5/2, a Ki-43 relic
constexpr Rgb8 kBlack{65, 65, 64};          // the line's black
constexpr Rgb8 kRedBrown{74, 65, 63};       // chip 3-1
constexpr Rgb8 kRed{172, 58, 59};           // the hinomaru's, chip 5-1
constexpr Rgb8 kWhite{236, 236, 232};       // the hinomaru's border's
constexpr Rgb8 kOrangeYellow{222, 127, 50}; // chip 4-1: leading edges, the orange aircraft
constexpr Rgb8 kBandYellow{224, 182, 46};   // the game's chrome yellow
constexpr Rgb8 kBandBlue{44, 82, 148};      // the game's 1934 blue

// ---- A2N3 ----

// The paint helpers of the first four (the A2N3 to the Ki-27b), after the shapes of
// core/looks_us.inc: a shape is a convex outline, (y, z) seen from the side or (x, y) from above
// (x out from the middle), cut to the block it's painted on.

// A coat that covers a block's own faces: far too thin to move the plane's outline.
constexpr float kA2nCoat = 0.01f;

// A length of a body, from `front` back to `back`.
struct A2nHull {
    float front;
    Section at_front;
    float back;
    Section at_back;
    Part part;
};

// The convex outline `p` with every edge moved `e` out.
us_looks::Poly a2n_grown(const us_looks::Poly& p, float e) {
    const float sense = us_looks::area_of(p) >= 0.0f ? 1.0f : -1.0f;
    const auto n = p.size();
    const auto normal = [&](std::size_t i) { // out of the edge from corner i to the next
        const float dy = p[(i + 1) % n][0] - p[i][0];
        const float dz = p[(i + 1) % n][1] - p[i][1];
        const float len = std::hypot(dy, dz);
        return us_looks::Pt{sense * dz / len, -sense * dy / len};
    };
    us_looks::Poly out;
    for (std::size_t i = 0; i < n; ++i) {
        const us_looks::Pt a = normal((i + n - 1) % n);
        const us_looks::Pt b = normal(i);
        const float k = e / (1.0f + a[0] * b[0] + a[1] * b[1]);
        out.push_back({p[i][0] + k * (a[0] + b[0]), p[i][1] + k * (a[1] + b[1])});
    }
    return out;
}

// `shape` painted on both sides of a body and over its top, `proud` of it and down to its
// underside (not onto it), or `below` under that (right round).
void a2n_side_coat(std::vector<Block>& m, const A2nHull& h, const us_looks::Poly& shape,
                   Rgb8 colour, float proud = kA2nCoat, float below = -0.02f) {
    const us_looks::Poly outline{{h.back - kA2nCoat, h.at_back.bottom - below},
                                 {h.front + kA2nCoat, h.at_front.bottom - below},
                                 {h.front + kA2nCoat, h.at_front.top + proud},
                                 {h.back - kA2nCoat, h.at_back.top + proud}};
    const auto half = [&h, proud](float y, float /*z*/) {
        return section_at(h.back, h.at_back, h.front, h.at_front, y).half + proud;
    };
    us_looks::skin(m, us_looks::clip_to(shape, outline), half, colour, h.part);
}

// The underside of a body in `colour`: a plate under it, short of its edges.
void a2n_belly(std::vector<Block>& m, const A2nHull& h, Rgb8 colour) {
    const auto in = [](Section s) { return std::max(0.05f, s.half - kUnderInset); };
    m.push_back(paint(taper_y(h.back, in(h.at_back), h.at_back.bottom - kCoat, h.at_back.bottom,
                              h.front, in(h.at_front), h.at_front.bottom - kCoat, h.at_front.bottom,
                              colour, h.part)));
}

// `shape` painted on the top of a wing's (or tailplane's) panel, from station a to b on `side`,
// and round its leading and trailing edges.
void a2n_top_coat(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                  const us_looks::Poly& shape, Rgb8 colour, Part part) {
    const us_looks::Poly p = us_looks::clip_to(shape, {{a.x - kA2nCoat, a.back - kA2nCoat},
                                                       {b.x + kA2nCoat, b.back - kA2nCoat},
                                                       {b.x + kA2nCoat, b.front + kA2nCoat},
                                                       {a.x - kA2nCoat, a.front + kA2nCoat}});
    const auto at = [&](std::size_t i) {
        const us_looks::Pt& q = p[std::min(i, p.size() - 1)];
        const WingStation s = station_between(a, b, (q[0] - a.x) / (b.x - a.x));
        return PlanPoint{q[0], q[1], s.bottom + 0.02f, s.top + kA2nCoat};
    };
    for (std::size_t i = 1; i + 1 < p.size(); i += 2) {
        m.push_back(paint(plan_block(side, {{at(0), at(i), at(i + 1), at(i + 2)}}, colour, part)));
    }
}

// The underside between stations a and b in `colour`: a plate under it, short of the leading and
// trailing edges, and of station b's end (a wing's joint or its tip) by `end`.
void a2n_under_coat(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                    Rgb8 colour, Part part, float end = 0.0f) {
    const WingStation o = station_between(a, b, 1.0f - end / (b.x - a.x));
    const auto at = [](const WingStation& s, bool front) {
        return PlanPoint{s.x, front ? s.front - kUnderInset : s.back + kUnderInset,
                         s.bottom - kCoat, s.bottom};
    };
    m.push_back(paint(
        plan_block(side, {{at(a, false), at(o, false), at(o, true), at(a, true)}}, colour, part)));
}

// `shape` painted on both faces of a fin's blade (its outline and half its width) and over its
// edges.
void a2n_fin_coat(std::vector<Block>& m, const us_looks::Poly& blade, float half,
                  const us_looks::Poly& shape, Rgb8 colour) {
    us_looks::fin_skin(m, us_looks::clip_to(shape, a2n_grown(blade, kA2nCoat)), half + kA2nCoat,
                       colour);
}

// Whether a block is the airframe's own (not paint, a strut or a leg) in the plain look's
// `colour`.
bool a2n_skin(const Block& b, Rgb8 colour) {
    return !b.detail && !b.spinner && b.colour == colour;
}

constexpr Rgb8 kA2nGreen{64, 80, 60};  // China green (est.)
constexpr Rgb8 kA2nBrown{104, 74, 54}; // China brown (est.)

// The body's lengths, the nose to the tail cone, and the deck ahead of the cockpit.
constexpr A2nHull kA2nNose{
    6.3f, {1.15f, -1.08f, 1.16f}, 5.35f, {1.3f, -1.27f, 1.42f}, Part::Engine};
constexpr A2nHull kA2nBox{
    5.35f, {1.33f, -1.28f, 1.15f}, 0.7f, {1.33f, -1.28f, 1.15f}, Part::Fuselage};
constexpr A2nHull kA2nDeck{
    5.35f, {0.95f, 1.15f, 1.42f}, 2.85f, {0.95f, 1.15f, 1.6f}, Part::Fuselage};
constexpr A2nHull kA2nRear{0.7f, {1.25f, -1.28f, 1.5f}, -4.15f, {0.66f, -0.81f, 1.1f}, Part::Tail};
constexpr A2nHull kA2nCone{
    -4.15f, {0.66f, -0.81f, 1.1f}, -6.4f, {0.17f, -0.46f, 0.84f}, Part::Tail};
constexpr std::array<WingStation, 5> kA2nUpper{{{0.0f, 2.05f, 5.43f, 1.97f, 2.77f},
                                                {2.0f, 2.05f, 5.43f, 1.97f, 2.77f},
                                                {8.6f, 2.12f, 5.43f, 2.43f, 3.23f},
                                                {10.7f, 2.74f, 5.17f, 2.58f, 3.38f},
                                                {11.82f, 3.75f, 4.65f, 2.86f, 3.26f}}};
constexpr std::array<WingStation, 4> kA2nLower{{{1.33f, 0.3f, 3.65f, -1.4f, -0.7f},
                                                {6.7f, 0.4f, 3.64f, -1.19f, -0.49f},
                                                {8.7f, 1.03f, 3.29f, -1.11f, -0.41f},
                                                {9.74f, 2.1f, 2.7f, -0.895f, -0.545f}}};
constexpr std::array<WingStation, 3> kA2nTailplane{{{0.3f, -7.25f, -4.2f, 0.52f, 0.82f},
                                                    {3.8f, -7.25f, -5.6f, 0.52f, 0.82f},
                                                    {4.28f, -6.35f, -5.95f, 0.52f, 0.82f}}};

// ACE: Kaga's fighters in camouflage, Shanghai, August 1937: China green and brown in large
// hard-edged patches over the body and both wings' tops, silver underneath, the whole fin and
// rudder green, the struts black as plain, brown wheel discs and a bare hub.
void a2n_ace(std::vector<Block>& m) {
    for (Block& b : m) {
        const us_looks::Extent e = us_looks::extent(b);
        const float ax = std::max(e.x1, -e.x0); // how far out it reaches
        if (b.colour == kJpBlack && b.part == Part::Engine) {
            b.colour = e.z1 < 0.0f ? kJpSilver : kA2nGreen; // the ring, its lowest third silver
        } else if (b.colour == insignia::kJpRed) {
            b.colour = kA2nGreen; // the fin and rudder
        } else if (a2n_skin(b, kJpSilver)) {
            // All green but the pieces of wing that are brown right across: the upper wing's
            // middle and both wings' tips.
            const bool brown =
                us_looks::is_wing(b) && (ax < 2.1f || ax > 11.0f || (e.z1 < 0.0f && ax > 9.0f));
            b.colour = brown ? kA2nBrown : kA2nGreen;
        } else if (b.colour == kJpSilver && b.detail && ax > 2.5f) {
            b.colour = kA2nBrown; // the wheel discs
        }
    }
    // The body's brown, each joint leaning about 1 u, its top aft; its underside silver.
    for (const auto& [front, back] : {std::pair{4.2f, 1.3f}, std::pair{-2.0f, -4.8f}}) {
        const auto lean_back = [](float y, float z) { return us_looks::Pt{y - 0.36f * z, z}; };
        const us_looks::Poly patch{lean_back(back, -2.0f), lean_back(front, -2.0f),
                                   lean_back(front, 2.0f), lean_back(back, 2.0f)};
        for (const A2nHull& h : {kA2nBox, kA2nDeck, kA2nRear, kA2nCone}) {
            a2n_side_coat(m, h, patch, kA2nBrown);
        }
    }
    for (const A2nHull& h : {kA2nNose, kA2nBox, kA2nRear, kA2nCone}) {
        a2n_belly(m, h, kJpSilver);
    }
    // The wings' brown, from x `in` to `out` at y 3, its edges running 0.35 u out for every 1 u
    // forward; silver under both wings and the tailplane.
    const auto patch = [](float in, float out) {
        const auto at = [](float x, float y) { return us_looks::Pt{x + 0.35f * (y - 3.0f), y}; };
        return us_looks::Poly{at(in, 0.0f), at(out, 0.0f), at(out, 6.0f), at(in, 6.0f)};
    };
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (const auto& [in, out] :
             {std::pair{0.0f, 2.4f}, std::pair{4.6f, 7.0f}, std::pair{9.2f, 14.0f}}) {
            for (const std::size_t i : {1u, 2u}) {
                a2n_top_coat(m, side, kA2nUpper[i], kA2nUpper[i + 1], patch(in, out), kA2nBrown,
                             wing);
            }
            for (const std::size_t i : {0u, 1u}) {
                a2n_top_coat(m, side, kA2nLower[i], kA2nLower[i + 1], patch(in, out), kA2nBrown,
                             wing);
            }
        }
        for (std::size_t i = 0; i + 1 < kA2nUpper.size(); ++i) {
            a2n_under_coat(m, side, kA2nUpper[i], kA2nUpper[i + 1], kJpSilver, wing,
                           i == 3 ? 0.1f : 0.0f);
        }
        // The lower wing's first two panels and the tailplane's two run straight on underneath.
        a2n_under_coat(m, side, kA2nLower[0], kA2nLower[2], kJpSilver, wing);
        a2n_under_coat(m, side, kA2nLower[2], kA2nLower[3], kJpSilver, wing, 0.1f);
        a2n_under_coat(m, side, kA2nTailplane[0], kA2nTailplane[2], kJpSilver, Part::Tail, 0.1f);
    }
    paint_spinner(m, kSilverHub);
}

// TOUR COMPLETE: a leader's aircraft aboard Kaga, May 1937, before the camouflage: the plain
// silver, black ring and struts; a white upright band down the front of the red rudder, the whole
// tailplane red, a red band round the rear body, and the body behind the ring dark grey.
void a2n_tour(std::vector<Block>& m) {
    for (Block& b : m) {
        const us_looks::Extent e = us_looks::extent(b);
        if (a2n_skin(b, kJpSilver) && b.part == Part::Engine) {
            b.colour = kBlack;
        } else if (a2n_skin(b, kJpSilver) && b.part == Part::Tail && e.x0 * e.x1 > 0.0f) {
            b.colour = kRed; // the tailplane's panels: all the tail that lies off the middle line
        }
    }
    const auto body = [](float y) {
        const A2nHull& h = y > -4.15f ? kA2nRear : kA2nCone;
        return section_at(h.back, h.at_back, h.front, h.at_front, y);
    };
    uk_looks::band(m, body, -3.65f, -4.75f, kRed, 0.0f, {-4.15f});
    a2n_fin_coat(m, {{-7.81f, 0.09f}, {-6.4f, -0.46f}, {-6.4f, 3.26f}, {-7.81f, 2.84f}}, 0.2f,
                 us_looks::rect(-7.05f, -6.39f, -1.0f, 4.0f), kWhite);
    paint_spinner(m, kSilverHub);
}

// Both wear the plain set, unbordered.
std::optional<insignia::InsigniaSet> a2n_insignia(bool /*ace*/) {
    return std::nullopt;
}

// ---- Ki10 ----

constexpr A2nHull kKi10Nose{
    8.8f, {0.62f, -0.62f, 0.66f}, 7.95f, {1.08f, -0.87f, 1.66f}, Part::Engine};
constexpr A2nHull kKi10Body{
    5.05f, {1.08f, -1.45f, 1.35f}, -0.1f, {0.98f, -1.3f, 1.35f}, Part::Fuselage};
constexpr A2nHull kKi10Rear{
    -0.1f, {0.98f, -1.3f, 1.84f}, -5.85f, {0.58f, -0.63f, 1.34f}, Part::Tail};
constexpr A2nHull kKi10Cone{
    -5.85f, {0.58f, -0.63f, 1.34f}, -8.2f, {0.12f, -0.4f, 1.0f}, Part::Tail};

// A band right round the rear body.
void ki10_band(std::vector<Block>& m, float front, float back, Rgb8 colour) {
    const auto body = [](float y) {
        return section_at(kKi10Rear.back, kKi10Rear.at_back, kKi10Rear.front, kKi10Rear.at_front,
                          y);
    };
    uk_looks::band(m, body, front, back, colour, 0.0f);
}

// ACE: Captain Tateo Kato's, the 1st Chutai, 2nd Hiko Daitai, north China, 1937-38: the plain
// grey-green, one red band round the rear body, red wheel discs and spinner.
void ki10_ace(std::vector<Block>& m) {
    ki10_band(m, -1.3f, -2.5f, kRed);
    for (Block& b : m) {
        const us_looks::Extent e = us_looks::extent(b);
        if (b.detail && b.colour == kJpArmyGreyGreen && std::max(e.x1, -e.x0) > 2.64f &&
            e.z1 < -2.8f) {
            b.colour = kRed; // the wheel discs
        }
    }
    paint_spinner(m, kRed);
}

// TOUR COMPLETE: a dark green Type 95 in Manchuria, 1939: dark green over grey-green undersides,
// struts and rudder, three yellow bands and a white one round the rear body, a yellow spinner.
void ki10_tour(std::vector<Block>& m) {
    for (Block& b : m) {
        const us_looks::Extent e = us_looks::extent(b);
        const bool radiator = b.part == Part::Engine && e.z0 < -1.9f;
        const bool rudder = us_looks::is_fin(b, e, 0.2f) && e.y0 < -8.5f;
        if (a2n_skin(b, kJpArmyGreyGreen) && !radiator && !rudder) {
            b.colour = kArmyDarkGreen;
        }
    }
    // The fin once more over itself: its back edge overlaps the grey-green rudder's front.
    const us_looks::Poly fin{{-8.02f, 1.0f}, {-5.9f, 1.32f}, {-7.45f, 3.22f}, {-7.72f, 3.4f}};
    a2n_fin_coat(m, fin, 0.2f, fin, kArmyDarkGreen);
    for (const A2nHull& h : {kKi10Nose, kKi10Body, kKi10Rear, kKi10Cone}) {
        a2n_belly(m, h, kJpArmyGreyGreen);
    }
    // Under the wings and the tailplane: the upper wing either side of the cut-out's corner, to
    // the tip's two pieces; the lower wing's straight length and its tip's two; the tailplane's
    // two pieces as one.
    constexpr std::array<WingStation, 5> kUpper{{{0.0f, 2.4f, 5.84f, 2.68f, 3.48f},
                                                 {2.1f, 1.8f, 5.84f, 2.68f, 3.48f},
                                                 {11.0f, 2.37f, 5.84f, 2.68f, 3.48f},
                                                 {12.05f, 3.06f, 5.66f, 2.68f, 3.48f},
                                                 {12.644f, 4.2f, 5.2f, 2.88f, 3.28f}}};
    constexpr std::array<WingStation, 4> kLower{{{0.95f, 0.74f, 3.89f, -1.716f, -1.016f},
                                                 {9.05f, 1.33f, 3.89f, -1.22f, -0.52f},
                                                 {9.85f, 1.88f, 3.77f, -1.171f, -0.471f},
                                                 {10.335f, 2.75f, 3.35f, -0.967f, -0.617f}}};
    constexpr WingStation kTailRoot{0.15f, -8.23f, -5.62f, 0.47f, 0.79f};
    constexpr WingStation kTailTip{4.22f, -7.25f, -6.75f, 0.47f, 0.79f};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kUpper.size(); ++i) {
            a2n_under_coat(m, side, kUpper[i], kUpper[i + 1], kJpArmyGreyGreen, wing_part(side),
                           i == 3 ? 0.1f : 0.0f);
        }
        for (std::size_t i = 0; i + 1 < kLower.size(); ++i) {
            a2n_under_coat(m, side, kLower[i], kLower[i + 1], kJpArmyGreyGreen, wing_part(side),
                           i == 2 ? 0.1f : 0.0f);
        }
        a2n_under_coat(m, side, kTailRoot, kTailTip, kJpArmyGreyGreen, Part::Tail, 0.1f);
    }
    ki10_band(m, -1.6f, -2.0f, kBandYellow);
    ki10_band(m, -2.45f, -2.85f, kBandYellow);
    ki10_band(m, -3.3f, -3.7f, kBandYellow);
    ki10_band(m, -4.8f, -5.4f, kWhite);
    paint_spinner(m, kBandYellow);
}

// The Ace wears the plain set; the Tour Complete look the same and a bordered disc on the body.
std::optional<insignia::InsigniaSet> ki10_insignia(bool ace) {
    if (ace) {
        return std::nullopt;
    }
    insignia::InsigniaSet s = insignia::plain_insignia(ModelId::Ki10);
    s.push_back({insignia::bordered_hinomaru(1.45f, 1.85f),
                 insignia::Surface::Side,
                 insignia::Sides::Both,
                 {0.99f, 0.45f, 0.0f}});
    return s;
}

// ---- A5M4 ----

// The body from the seat back to the red tail, and the headrest and spine over it.
constexpr A2nHull kA5m4Waist{
    2.6f, {1.2f, -1.33f, 1.3f}, -0.6f, {1.0f, -1.11f, 1.13f}, Part::Fuselage};
constexpr A2nHull kA5m4Rear{-0.6f, {1.0f, -1.11f, 1.13f}, -5.4f, {0.6f, -0.76f, 0.66f}, Part::Tail};
constexpr A2nHull kA5m4Spine{
    2.3f, {0.55f, 1.2f, 2.32f}, -0.6f, {0.45f, 1.05f, 1.87f}, Part::Fuselage};
constexpr A2nHull kA5m4SpineRear{
    -0.6f, {0.45f, 1.05f, 1.87f}, -4.4f, {0.3f, 0.7f, 1.28f}, Part::Tail};

// ACE: a flight commander's aircraft of the carrier Soryu, 1939-40: the plain silver, black cowl
// and red tail; behind a thin black line the rear body white with two black bands, the second
// leaning back into the red; black legs and spats; a red stripe, thinly edged yellow, slanting
// across each wing's top.
void a5m4_ace(std::vector<Block>& m) {
    for (Block& b : m) {
        const us_looks::Extent e = us_looks::extent(b);
        if (!a2n_skin(b, kJpSilver) || us_looks::is_wing(b)) {
            continue;
        }
        if (e.x0 > 2.8f || e.x1 < -2.8f) {
            b.colour = kBlack; // the legs and the spats
        } else if (us_looks::is_fin(b, e, 0.2f)) {
            b.colour = kBlack; // the fin's foot, all under the second band
        } else if (e.y1 < 2.7f && e.x1 < 1.5f && e.x0 < 0.0f) {
            b.colour = kWhite; // the body, headrest and spine from y 2.6 back
        }
    }
    const auto right_round = [&m](std::initializer_list<A2nHull> hulls, const us_looks::Poly& shape,
                                  Rgb8 colour, float proud) {
        for (const A2nHull& h : hulls) {
            a2n_side_coat(m, h, shape, colour, proud, 2.0f * proud);
        }
    };
    const auto upright = [](float front, float back) {
        return us_looks::rect(back, front, -3.0f, 3.0f);
    };
    // Silver ahead of the line, over the white; the line; the two bands.
    right_round({kA5m4Waist, kA5m4Spine}, upright(3.0f, 1.91f), kJpSilver, kA2nCoat);
    right_round({kA5m4Waist, kA5m4Spine}, upright(1.91f, 1.79f), kBlack, uk_looks::kProud);
    right_round({kA5m4Waist, kA5m4Rear, kA5m4Spine, kA5m4SpineRear}, upright(-0.25f, -2.15f),
                kBlack, uk_looks::kProud);
    right_round({kA5m4Rear, kA5m4SpineRear},
                {{-4.5f, -0.9f}, {-3.3f, -0.9f}, {-4.2f, 1.1f}, {-5.7f, 1.1f}}, kBlack,
                uk_looks::kProud);
    // The wing stripes, from (x 1.4, y 6.2) to (5.0, 2.2), over the wing's bend at x 3.5: the
    // yellow first, a little wider, then the red a coat higher.
    constexpr std::array<WingStation, 3> kWing{{{1.0f, 1.53f, 6.64f, -1.35f, -0.6f},
                                                {3.5f, 1.53f, 6.64f, -1.35f, -0.6f},
                                                {8.6f, 2.2f, 6.35f, -0.63f, -0.15f}}};
    const float len = std::hypot(3.6f, 4.0f);
    struct Coat {
        float half, end, up; // half its width, how far past the ends, and off the wing
        Rgb8 colour;
    };
    for (const auto& [half, end, up, colour] :
         {Coat{0.42f, 0.02f, 0.02f, kBandYellow}, Coat{0.3f, 0.0f, 0.04f, kRed}}) {
        // A corner `along` past an end of the stripe's middle line and `across` to a side of it.
        const auto at_end = [len](float x, float y, float along, float across) {
            return us_looks::Pt{x + (along * 3.6f + across * 4.0f) / len,
                                y + (across * 3.6f - along * 4.0f) / len};
        };
        const us_looks::Poly stripe{at_end(1.4f, 6.2f, -end, -half), at_end(5.0f, 2.2f, end, -half),
                                    at_end(5.0f, 2.2f, end, half), at_end(1.4f, 6.2f, -end, half)};
        for (const float side : {-1.0f, 1.0f}) {
            for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
                const WingStation& a = kWing[i];
                const WingStation& b = kWing[i + 1];
                const us_looks::Poly p = us_looks::clip_to(
                    stripe, {{a.x, a.back}, {b.x, b.back}, {b.x, b.front}, {a.x, a.front}});
                const auto at = [&, lift = up](std::size_t k) {
                    const us_looks::Pt& q = p[std::min(k, p.size() - 1)];
                    const float z = station_between(a, b, (q[0] - a.x) / (b.x - a.x)).top;
                    return PlanPoint{q[0], q[1], z - 0.01f, z + lift};
                };
                for (std::size_t k = 1; k + 1 < p.size(); k += 2) {
                    m.push_back(paint(plan_block(side, {{at(0), at(k), at(k + 1), at(k + 2)}},
                                                 colour, wing_part(side))));
                }
            }
        }
    }
    paint_spinner(m, kSilverHub);
}

// TOUR COMPLETE: a trainer of the Kasumigaura Kokutai, January 1944: the Navy's orange-yellow all
// over, the whole tail, legs and spats too; the cowl black.
void a5m4_tour(std::vector<Block>& m) {
    recolour(m, kJpSilver, kOrangeYellow);
    recolour(m, insignia::kJpRed, kOrangeYellow);
    paint_spinner(m, kSilverHub);
}

// The Ace wears the plain set; the trainer the same six places, every disc bordered.
std::optional<insignia::InsigniaSet> a5m4_insignia(bool ace) {
    if (ace) {
        return std::nullopt;
    }
    insignia::InsigniaSet s = insignia::plain_insignia(ModelId::A5M);
    for (insignia::Insignia& i : s) {
        i.mark = i.on == insignia::Surface::Side ? insignia::bordered_hinomaru(1.77f, 2.15f)
                                                 : insignia::bordered_hinomaru(2.25f, 2.63f);
    }
    return s;
}

// ---- Ki27b ----

constexpr Rgb8 kKi27bGreen{64, 74, 54};  // Army green, 1941 (est.)
constexpr Rgb8 kKi27bBrown{112, 82, 56}; // Army brown, 1941 (est.)

// The body's lengths behind the cowl.
constexpr A2nHull kKi27bBay{
    6.99f, {1.52f, -1.61f, 1.6f}, 5.58f, {1.2f, -1.6f, 1.59f}, Part::Fuselage};
constexpr A2nHull kKi27bFront{
    5.58f, {1.2f, -1.6f, 1.59f}, 4.0f, {1.1f, -1.56f, 1.36f}, Part::Fuselage};
constexpr A2nHull kKi27bSeat{
    4.0f, {1.1f, -1.56f, 1.3f}, -1.09f, {0.94f, -1.33f, 1.36f}, Part::Fuselage};
constexpr A2nHull kKi27bRear{
    -1.09f, {0.94f, -1.33f, 1.37f}, -5.06f, {0.58f, -0.91f, 0.97f}, Part::Tail};
constexpr A2nHull kKi27bCone{
    -5.06f, {0.58f, -0.91f, 0.97f}, -9.35f, {0.1f, -0.25f, 0.83f}, Part::Tail};

// `shape` painted across the fin and the rudder, whose two pieces are one outline, on both sides.
void ki27b_tail_coat(std::vector<Block>& m, const us_looks::Poly& shape, Rgb8 colour) {
    a2n_fin_coat(m, {{-8.1f, 0.83f}, {-5.35f, 0.97f}, {-7.36f, 3.33f}, {-8.1f, 3.78f}}, 0.2f, shape,
                 colour);
    a2n_fin_coat(m,
                 {{-9.5f, 0.83f}, {-8.1f, 0.83f}, {-8.1f, 3.78f}, {-8.8f, 3.42f}, {-9.33f, 2.3f}},
                 0.19f, shape, colour);
}

// A band right round the rear body.
void ki27b_band(std::vector<Block>& m, float front, float back, Rgb8 colour) {
    const auto body = [](float y) {
        return section_at(kKi27bRear.back, kKi27bRear.at_back, kKi27bRear.front,
                          kKi27bRear.at_front, y);
    };
    uk_looks::band(m, body, front, back, colour, 0.0f);
}

// ACE: Captain Kenji Shimada's, the 1st Chutai, 11th Sentai, Nomonhan, 1939: the plain
// grey-green, the cowl's front ring and a band round the rear body red, and the Sentai's
// lightning flash in white, climbing back across the fin and rudder with one step.
void ki27b_ace(std::vector<Block>& m) {
    for (Block& b : m) {
        if (b.colour == kJpArmyGreyGreen && b.part == Part::Engine &&
            us_looks::extent(b).y0 > 8.0f) {
            b.colour = kRed; // the cowl's lip
        }
    }
    us_looks::v_nose_band(m, 7.7f, 8.04f, 1.61f + 0.02f, 0.0f, kRed);
    ki27b_band(m, -4.1f, -4.9f, kRed);
    // Two bars 0.7 u deep, rising 0.54 u for every 1 u aft, the rear one a step higher.
    const auto bar = [](float front, float back, float step) {
        const auto at = [step](float y, float off) {
            return us_looks::Pt{y, 1.3f - 0.54f * (y + 5.7f) + step + off};
        };
        return us_looks::Poly{at(back, -0.35f), at(front, -0.35f), at(front, 0.35f),
                              at(back, 0.35f)};
    };
    ki27b_tail_coat(m, bar(-5.0f, -7.5f, -0.2f), kWhite);
    ki27b_tail_coat(m, bar(-7.5f, -10.0f, 0.2f), kWhite);
    paint_spinner(m, kSilverHub);
}

// TOUR COMPLETE: the 3rd Chutai, 77th Sentai, December 1941: green, brown and black in wavy
// upright patches over the body, tail, wings and tailplane, grey-green underneath with the legs
// and spats; a yellow band and a thin white one round the rear body, two level yellow stripes
// across the fin and rudder.
void ki27b_tour(std::vector<Block>& m) {
    for (Block& b : m) {
        if (b.colour != kJpArmyGreyGreen || b.spinner) {
            continue;
        }
        const us_looks::Extent e = us_looks::extent(b);
        const float ax = std::max(e.x1, -e.x0); // how far out it reaches
        if (b.part == Part::Engine) {
            if (e.z1 > 0.0f) {
                b.colour = kBlack; // the cowl, but for its underside
            }
        } else if (us_looks::is_wing(b)) {
            // Each panel in the colour most of its edge has, the rest laid over it.
            b.colour = ax > 7.0f && ax < 12.1f ? kKi27bGreen : kBlack;
        } else if (e.z1 < -0.9f) {
            if (ax < 2.0f) {
                b.colour = kBlack; // the fillets behind the wing's roots
            }
        } else if (ax < 3.0f || e.y0 < -7.0f) {
            const bool tip = us_looks::is_tailplane(b, e) && ax > 4.0f;
            b.colour = tip ? kKi27bBrown : e.y1 > 6.0f ? kBlack : kKi27bGreen;
        }
    }
    // The body's sides and top: each patch from y `front` to `back`, at its foot and at its top.
    struct Patch {
        float front_low, front_high, back_low, back_high;
        Rgb8 colour;
    };
    const auto lay = [&m](const A2nHull& h, const Patch& p) {
        a2n_side_coat(
            m, h,
            {{p.back_low, -1.6f}, {p.front_low, -1.6f}, {p.front_high, 1.6f}, {p.back_high, 1.6f}},
            p.colour);
    };
    lay(kKi27bBay, {6.45f, 5.95f, 5.0f, 5.0f, kKi27bGreen});
    const Patch brown{4.15f, 4.65f, 3.25f, 2.75f, kKi27bBrown};
    lay(kKi27bFront, brown);
    lay(kKi27bSeat, brown);
    lay(kKi27bSeat, {0.55f, 1.05f, -0.15f, -0.65f, kKi27bBrown});
    const Patch black{-0.15f, -0.65f, -3.2f, -3.2f, kBlack}; // to under the yellow band
    lay(kKi27bSeat, black);
    lay(kKi27bRear, black);
    for (const A2nHull& h : {kKi27bSeat, kKi27bRear, kKi27bCone}) {
        a2n_belly(m, h, kJpArmyGreyGreen);
    }
    a2n_belly(m, {6.99f, kKi27bBay.at_front, 4.0f, kKi27bFront.at_back, Part::Fuselage},
              kJpArmyGreyGreen);

    // The tops of the wings and the tailplane.
    constexpr std::array<WingStation, 5> kWing{{{1.0f, 0.84f, 6.22f, -1.47f, -0.65f},
                                                {7.0f, 1.9f, 6.2f, -0.6f, -0.05f},
                                                {12.0f, 2.8f, 6.17f, 0.11f, 0.47f},
                                                {13.4f, 3.47f, 6.05f, 0.29f, 0.59f},
                                                {14.25f, 4.65f, 5.35f, 0.43f, 0.63f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.1f, -9.41f, -7.04f, -0.12f, 0.12f},
                                                     {3.6f, -9.13f, -7.4f, -0.12f, 0.12f},
                                                     {4.98f, -8.55f, -8.05f, -0.12f, 0.12f}}};
    // A joint between two patches: how far out it runs at the trailing edge, at y 3.8 and at the
    // leading edge, about 0.5 u between them; the outer panel's and the tailplane's run straight.
    struct Joint {
        float back, middle, front;
    };
    constexpr Joint kBlackGreen{2.2f, 1.75f, 2.15f};
    constexpr Joint kGreenBrown{4.15f, 4.65f, 4.2f};
    constexpr Joint kBrownBlack{6.4f, 5.95f, 6.3f};
    constexpr Joint kBlackGreen2{7.95f, 8.45f, 8.0f};
    for (const float side : {-1.0f, 1.0f}) {
        const auto patch = [&](std::size_t i, const Joint& in, const Joint& out, Rgb8 colour) {
            const auto half = [&](float back, float in0, float out0, float front, float in1,
                                  float out1) {
                a2n_top_coat(m, side, kWing[i], kWing[i + 1],
                             {{in0, back}, {out0, back}, {out1, front}, {in1, front}}, colour,
                             wing_part(side));
            };
            half(0.5f, in.back, out.back, 3.8f, in.middle, out.middle);
            half(3.8f, in.middle, out.middle, 6.4f, in.front, out.front);
        };
        patch(0, kBlackGreen, kGreenBrown, kKi27bGreen);
        patch(0, kGreenBrown, kBrownBlack, kKi27bBrown);
        patch(1, {6.5f, 6.5f, 6.5f}, kBlackGreen2, kBlack);
        for (const std::size_t i : {1u, 2u}) {
            a2n_top_coat(m, side, kWing[i], kWing[i + 1],
                         {{10.85f, 2.0f}, {12.15f, 2.0f}, {12.65f, 6.4f}, {10.35f, 6.4f}},
                         kKi27bBrown, wing_part(side));
        }
        a2n_top_coat(m, side, kTailplane[0], kTailplane[1],
                     {{0.0f, -9.6f}, {2.25f, -9.6f}, {1.75f, -7.0f}, {0.0f, -7.0f}}, kBlack,
                     Part::Tail);
        a2n_top_coat(m, side, kTailplane[1], kTailplane[2],
                     {{3.0f, -9.6f}, {4.15f, -9.6f}, {4.65f, -7.0f}, {3.0f, -7.0f}}, kKi27bGreen,
                     Part::Tail);
        a2n_under_coat(m, side, kWing[0], kWing[1], kJpArmyGreyGreen, wing_part(side));
        a2n_under_coat(m, side, kWing[1], kWing[2], kJpArmyGreyGreen, wing_part(side));
        a2n_under_coat(m, side, kWing[2], kWing[4], kJpArmyGreyGreen, wing_part(side), 0.15f);
        a2n_under_coat(m, side, kTailplane[0], kTailplane[2], kJpArmyGreyGreen, Part::Tail, 0.15f);
    }
    ki27b_band(m, -3.1f, -3.8f, kBandYellow);
    ki27b_band(m, -3.95f, -4.25f, kWhite);
    ki27b_tail_coat(m, us_looks::rect(-10.0f, -5.0f, 2.25f, 2.65f), kBandYellow);
    ki27b_tail_coat(m, us_looks::rect(-10.0f, -5.0f, 1.0f, 1.3f), kBandYellow);
    paint_spinner(m, kSilverHub);
}

// Both wear the plain set: the wings' four discs, none on the body.
std::optional<insignia::InsigniaSet> ki27b_insignia(bool /*ace*/) {
    return std::nullopt;
}

// ---- A6M2 ----

// Plain: olive-grey all over, a black cowl.

// How far off the skin a mottle stands: its coat, the dabs over the coat, and a mark over both. A
// wing's are thinner than the body's (a6m2_top).
constexpr float kA6m2Coat = 0.03f;
constexpr float kA6m2Dab = 0.055f;
constexpr float kA6m2WingCoat = 0.003f;
constexpr float kA6m2WingDab = 0.006f;
constexpr float kA6m2Mark = 0.04f;

// A point of a surface seen flat: (x, y) from above, (y, z) from the side.
using A6m2Point = std::array<float, 2>;
using A6m2Quad = std::array<A6m2Point, 4>;

// One dab of a mottle, seen flat on its surface: its middle, its length and width, how far its
// length is turned from the surface's first axis, and which of four uneven shapes it is. (The
// Ki-45's and the Ki-44's mottles use these helpers too.)
struct A6m2Dab {
    float a = 0.0f;
    float b = 0.0f;
    float len = 0.0f;
    float wide = 0.0f;
    float deg = 0.0f;
    int shape = 0;
};

// Its corners, going round: a blunt patch, a leaf, a wedge or a bent one, filling its length and
// width.
A6m2Quad a6m2_corners(const A6m2Dab& d) {
    constexpr std::array<A6m2Quad, 4> kShapes{{
        {{{-0.5f, -0.3f}, {0.28f, -0.5f}, {0.5f, 0.42f}, {-0.34f, 0.5f}}},
        {{{-0.5f, -0.12f}, {0.2f, -0.5f}, {0.5f, 0.06f}, {-0.12f, 0.5f}}},
        {{{-0.5f, -0.5f}, {0.5f, -0.16f}, {0.3f, 0.5f}, {-0.24f, 0.28f}}},
        {{{-0.06f, -0.04f}, {0.5f, -0.5f}, {0.22f, 0.5f}, {-0.5f, 0.2f}}},
    }};
    const A6m2Quad& shape = kShapes[static_cast<std::size_t>(d.shape)];
    const float turn = d.deg * std::numbers::pi_v<float> / 180.0f;
    A6m2Quad q;
    for (std::size_t i = 0; i < q.size(); ++i) {
        const float u = shape[i][0] * d.len;
        const float v = shape[i][1] * d.wide;
        q[i] = {d.a + u * std::cos(turn) - v * std::sin(turn),
                d.b + u * std::sin(turn) + v * std::cos(turn)};
    }
    return q;
}

// How wide a block is across the plane, and its lowest and highest points.
struct A6m2Span {
    float wide = 0.0f;
    float low = 0.0f;
    float high = 0.0f;
};
A6m2Span a6m2_span(const Block& b) {
    Vec3 lo = b.corners[0];
    Vec3 hi = lo;
    for (const Vec3& c : b.corners) {
        lo = {std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)};
        hi = {std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)};
    }
    return {hi.x - lo.x, lo.z, hi.z};
}

// Two dabs, one on each side of a body or a fin.
struct A6m2DabPair {
    A6m2Dab port;
    A6m2Dab starboard;
};

// A wing's or a tailplane's section `x` out.
template <std::size_t N> WingStation a6m2_station(const std::array<WingStation, N>& w, float x) {
    std::size_t i = 0;
    while (i + 2 < N && x > w[i + 1].x) {
        ++i;
    }
    return station_between(w[i], w[i + 1], (x - w[i].x) / (w[i + 1].x - w[i].x));
}

// A coat on the top of a wing (or a tailplane) on `side`, over the four points `q` as (x out, y),
// `lift` off the skin: each corner on the skin, and kept inside the wing's outline. Its foot is
// inside the wing, out of sight, and reaches in to the root end of the panel it's on, so the block
// has that panel's chord: a worn wing's holes and tears, placed by each block's own chord
// (core/raster.cpp), then fall on the coat where they fall on the wing. (Hence the thin `lift`: the
// slope down to the foot is under the skin at once.) It stops short of the wing's own edges, or the
// two speckle seen from ahead.
template <std::size_t N>
void a6m2_top(std::vector<Block>& m, float side, const std::array<WingStation, N>& w,
              const A6m2Quad& q, float lift, Rgb8 colour, Part part) {
    constexpr float kShort = 0.05f;
    const auto foot = [end = w.back().x - kShort, side](const WingStation& s, float y) {
        return Vec3{side * std::min(s.x, end), std::clamp(y, s.back + kShort, s.front - kShort),
                    s.top - 0.4f * (s.top - s.bottom)};
    };
    const float mid = (q[0][0] + q[1][0] + q[2][0] + q[3][0]) * 0.25f;
    std::size_t panel = 0;
    while (panel + 2 < N && mid > w[panel + 1].x) {
        ++panel;
    }
    // Where the wing's top bends down at the panel's end, the coat stops there, or its middle would
    // sink in.
    const auto bends = [&w](std::size_t joint) {
        const auto rise = [&w](std::size_t i) {
            return (w[i + 1].top - w[i].top) / (w[i + 1].x - w[i].x);
        };
        return joint == 0 || joint + 1 == N || rise(joint - 1) - rise(joint) > 0.01f;
    };
    const float in = bends(panel) ? w[panel].x : w.front().x;
    const float out = bends(panel + 1) ? w[panel + 1].x : w.back().x;
    Block k;
    std::array<std::size_t, 4> inboard{0, 1, 2, 3};
    for (std::size_t i = 0; i < 4; ++i) {
        const float x = std::clamp(q[i][0], in, out);
        const WingStation s = a6m2_station(w, x);
        k.corners[i] = foot(s, q[i][1]);
        k.corners[i + 4] = {side * x, std::clamp(q[i][1], s.back, s.front), s.top + lift};
    }
    std::sort(inboard.begin(), inboard.end(), [&k, side](std::size_t i, std::size_t j) {
        return side * k.corners[i].x < side * k.corners[j].x;
    });
    if (k.corners[inboard[0]].y > k.corners[inboard[1]].y) {
        std::swap(inboard[0], inboard[1]);
    }
    const WingStation& s = w[panel];
    k.corners[inboard[0]] = foot(s, s.back);
    k.corners[inboard[1]] = foot(s, s.front);
    k.colour = colour;
    k.part = part;
    m.push_back(paint(k));
}

// The same, its points as (x, y) on the plane: on the left wing where x is negative.
template <std::size_t N>
void a6m2_on_top(std::vector<Block>& m, const std::array<WingStation, N>& w, A6m2Quad q, float lift,
                 Rgb8 colour, Part part) {
    const float side = q[0][0] < 0.0f ? -1.0f : 1.0f;
    for (A6m2Point& p : q) {
        p[0] *= side;
    }
    a6m2_top(m, side, w, q, lift, colour, part);
}

// A strip `deep` u back from a wing's leading edge, x0 to x1 out, wrapping it: the top, the edge
// and the underside, `lift` off the skin.
template <std::size_t N>
void a6m2_edge(std::vector<Block>& m, float side, const std::array<WingStation, N>& w, float x0,
               float x1, float deep, Rgb8 colour, float lift = kA6m2Mark) {
    const auto at = [&w, deep, lift](float x, bool front) {
        const WingStation s = a6m2_station(w, x);
        return PlanPoint{x, front ? s.front + uk_looks::kCover : s.front - deep, s.bottom - lift,
                         s.top + lift};
    };
    m.push_back(paint(plan_block(side, {{at(x0, false), at(x1, false), at(x1, true), at(x0, true)}},
                                 colour, wing_part(side))));
}

// A coat on each side of a body in one block: `port` and `starboard` as (y, z), each corner `lift`
// off the skin, which is `skin(y, z)` out from the middle. Between them the block runs through the
// body, out of sight.
template <typename Skin>
void a6m2_sides(std::vector<Block>& m, const Skin& skin, const A6m2Quad& port,
                const A6m2Quad& starboard, float lift, Rgb8 colour, Part part) {
    Block k;
    for (std::size_t i = 0; i < 4; ++i) {
        k.corners[i] = {-skin(port[i][0], port[i][1]) - lift, port[i][0], port[i][1]};
        k.corners[i + 4] = {skin(starboard[i][0], starboard[i][1]) + lift, starboard[i][0],
                            starboard[i][1]};
    }
    k.colour = colour;
    k.part = part;
    m.push_back(paint(k));
}

constexpr std::array<WingStation, 6> kA6m2Wing{{{1.2f, 0.68f, 7.12f, -1.42f, -0.42f},
                                                {7.0f, 1.67f, 6.71f, -0.72f, -0.06f},
                                                {13.0f, 2.72f, 6.27f, -0.01f, 0.35f},
                                                {14.1f, 3.15f, 5.95f, 0.12f, 0.41f},
                                                {14.8f, 3.68f, 5.49f, 0.2f, 0.41f},
                                                {15.14f, 4.25f, 4.95f, 0.25f, 0.38f}}};
constexpr std::array<WingStation, 3> kA6m2Tailplane{{{0.3f, -9.08f, -5.32f, 0.14f, 0.6f},
                                                     {5.0f, -8.63f, -6.94f, 0.28f, 0.54f},
                                                     {5.92f, -8.05f, -7.55f, 0.36f, 0.48f}}};

// The rear body from the cockpit to the tail: its flat sides' section, and the round top over them,
// sloping in to half-width `in` at height `crown`.
struct A6m2Body {
    Section side;
    float in = 0.0f;
    float crown = 0.0f;
};
A6m2Body a6m2_rear(float y) {
    const float t = (y + 5.8f) / 5.35f;
    return {section_at(-5.8f, {0.8f, -1.03f, 0.72f}, -0.45f, {1.24f, -1.42f, 0.95f}, y),
            0.42f + (0.7f - 0.42f) * t, 1.15f + (1.55f - 1.15f) * t};
}

// The fin's and rudder's front and back edges at height z (over its base).
A6m2Point a6m2_fin(float z) {
    const auto along = [z](float z0, float y0, float z1, float y1) {
        return y0 + (y1 - y0) * (z - z0) / (z1 - z0);
    };
    if (z <= 2.0f) {
        return {along(1.05f, -5.8f, 2.0f, -6.74f), along(0.7f, -10.85f, 2.0f, -10.5f)};
    }
    if (z <= 3.0f) {
        return {along(2.0f, -6.74f, 3.0f, -7.53f), along(2.0f, -10.5f, 3.0f, -10.2f)};
    }
    return {along(3.0f, -7.53f, 3.83f, -8.25f), along(3.0f, -10.2f, 3.83f, -9.85f)};
}

// ACE: 12TH KOKUTAI, M. SUZUKI (1941), Hankow, May 1941 [19][20]: the plain finish with two blue
// bands right round the rear body, y -2.3 to -2.9 and -3.45 to -4.05, and two level yellow stripes
// across fin and rudder, z 2.5 to 2.85 and 1.9 to 2.25 (cut where the fin's outline bends, z 2).
// The victory marks on the fin and the tail number are left off. Spinner bare metal.
void a6m2_ace(std::vector<Block>& m) {
    constexpr float kProud = 0.04f;
    for (const auto& [front, back] : {std::pair{-2.3f, -2.9f}, std::pair{-3.45f, -4.05f}}) {
        const A6m2Body a = a6m2_rear(front);
        const A6m2Body b = a6m2_rear(back);
        m.push_back(paint(taper_y(front, a.side.half + kProud, a.side.bottom - kProud, a.side.top,
                                  back, b.side.half + kProud, b.side.bottom - kProud, b.side.top,
                                  kBandBlue, Part::Tail)));
        m.push_back(paint(bevel(front, a.side.half + kProud, a.in + kProud, a.side.top,
                                a.crown + kProud, back, b.side.half + kProud, b.in + kProud,
                                b.side.top, b.crown + kProud, kBandBlue, Part::Tail)));
    }
    for (const auto& [low, high] :
         {std::pair{1.9f, 2.0f}, std::pair{2.0f, 2.25f}, std::pair{2.5f, 2.85f}}) {
        const auto [front0, back0] = a6m2_fin(low);
        const auto [front1, back1] = a6m2_fin(high);
        m.push_back(paint(profile(0.2f + kProud,
                                  {{{back0, low}, {front0, low}, {front1, high}, {back1, high}}},
                                  kBandYellow, Part::Tail)));
    }
    paint_spinner(m, kSilverHub);
}

// The Junyo's mottle, each dab at its own fixed place (est.: the sheet draws one side only). On the
// wings' and the tailplane's tops as (x, y), each side its own; on the body and the fin a pair a
// row, the port side's and the starboard's, as (y, z).
constexpr std::array<A6m2Dab, 36> kA6m2WingDabs{
    {{-13.0f, 4.2f, 1.5f, 0.90f, 70.0f, 0},  {-13.0f, 5.4f, 1.6f, 0.88f, -2.0f, 1},
     {-11.9f, 3.1f, 1.4f, 0.92f, -14.0f, 0}, {-11.7f, 5.8f, 1.6f, 0.86f, 10.0f, 0},
     {-10.1f, 5.6f, 1.6f, 0.87f, -40.0f, 0}, {-9.7f, 4.1f, 1.7f, 0.96f, 74.0f, 0},
     {-8.8f, 3.0f, 1.7f, 0.97f, 50.0f, 0},   {-8.7f, 5.7f, 1.5f, 0.83f, -57.0f, 0},
     {-7.0f, 5.4f, 1.7f, 0.81f, -68.0f, 0},  {-6.7f, 2.2f, 1.6f, 0.97f, 59.0f, 0},
     {-5.8f, 2.1f, 1.2f, 0.84f, -81.0f, 2},  {-5.3f, 4.1f, 1.7f, 0.97f, -22.0f, 0},
     {-4.5f, 2.5f, 1.7f, 0.79f, -86.0f, 0},  {-4.1f, 5.2f, 1.7f, 0.97f, -76.0f, 0},
     {-2.9f, 1.9f, 1.7f, 0.91f, 13.0f, 0},   {-2.6f, 3.2f, 1.7f, 0.85f, -30.0f, 0},
     {-2.5f, 4.3f, 1.6f, 0.97f, -31.0f, 0},  {-2.1f, 5.8f, 1.5f, 0.94f, -14.0f, 1},
     {2.1f, 1.9f, 1.7f, 0.82f, -84.0f, 0},   {2.3f, 3.7f, 1.6f, 0.97f, 89.0f, 0},
     {3.0f, 5.8f, 1.6f, 0.87f, 31.0f, 0},    {3.3f, 2.2f, 1.3f, 0.95f, 77.0f, 0},
     {4.1f, 3.8f, 1.6f, 0.96f, -67.0f, 0},   {4.9f, 5.6f, 1.6f, 0.96f, 67.0f, 0},
     {5.2f, 2.1f, 1.6f, 0.97f, 35.0f, 0},    {5.9f, 3.8f, 1.5f, 0.89f, -14.0f, 0},
     {6.5f, 5.4f, 1.6f, 0.95f, -50.0f, 0},   {8.0f, 2.6f, 1.6f, 0.97f, -7.0f, 0},
     {8.1f, 4.4f, 1.3f, 0.92f, 34.0f, 0},    {8.3f, 5.3f, 1.6f, 0.95f, -11.0f, 0},
     {9.8f, 5.8f, 1.6f, 0.97f, -34.0f, 0},   {9.9f, 4.5f, 1.5f, 0.97f, 25.0f, 0},
     {10.1f, 3.0f, 1.6f, 0.82f, 86.0f, 0},   {11.3f, 3.2f, 1.3f, 0.85f, -9.0f, 2},
     {12.4f, 5.6f, 1.6f, 0.98f, -13.0f, 0},  {13.3f, 4.2f, 1.6f, 0.96f, 43.0f, 0}}};
constexpr std::array<A6m2Dab, 8> kA6m2TailDabs{{{-4.5f, -8.3f, 1.5f, 0.88f, -43.0f, 2},
                                                {-3.5f, -7.9f, 1.5f, 0.90f, 78.0f, 0},
                                                {-2.0f, -7.9f, 1.6f, 0.78f, 23.0f, 0},
                                                {-1.8f, -6.6f, 1.5f, 0.76f, 51.0f, 0},
                                                {1.3f, -8.3f, 1.6f, 0.76f, 74.0f, 0},
                                                {1.4f, -6.7f, 1.6f, 0.82f, 7.0f, 0},
                                                {2.3f, -7.7f, 1.5f, 0.95f, -47.0f, 0},
                                                {4.1f, -7.8f, 1.3f, 0.92f, -67.0f, 0}}};
constexpr std::array<A6m2DabPair, 10> kA6m2BodyDabs{
    {{{0.6f, 0.5f, 1.3f, 0.78f, -42.0f, 2}, {2.0f, 0.4f, 1.2f, 0.78f, 1.0f, 0}},
     {{2.3f, 0.1f, 1.1f, 0.58f, 14.0f, 0}, {3.3f, 0.0f, 1.4f, 0.74f, -10.0f, 0}},
     {{3.9f, 0.3f, 1.4f, 0.68f, -58.0f, 0}, {4.5f, 0.4f, 1.2f, 0.69f, -51.0f, 0}},
     {{6.9f, -0.1f, 1.5f, 0.73f, 1.0f, 0}, {6.2f, 0.2f, 1.3f, 0.79f, 9.0f, 0}},
     {{-5.7f, 0.1f, 1.0f, 0.77f, -58.0f, 2}, {-5.6f, 0.2f, 1.0f, 0.76f, 47.0f, 0}},
     {{-4.6f, 0.2f, 1.5f, 0.77f, -21.0f, 0}, {-4.5f, 0.1f, 1.1f, 0.69f, 56.0f, 0}},
     {{-3.5f, -0.3f, 1.2f, 0.71f, 20.0f, 3}, {-3.4f, 0.1f, 1.4f, 0.77f, 37.0f, 0}},
     {{-2.7f, 0.2f, 1.4f, 0.61f, -49.0f, 0}, {-2.3f, -0.1f, 1.4f, 0.57f, -30.0f, 0}},
     {{-8.3f, 0.3f, 1.5f, 0.75f, 19.0f, 0}, {-7.6f, 0.4f, 1.4f, 0.77f, 22.0f, 0}},
     {{-6.7f, 0.5f, 1.5f, 0.79f, -16.0f, 0}, {-6.3f, 0.2f, 1.2f, 0.70f, -14.0f, 2}}}};
constexpr std::array<A6m2DabPair, 3> kA6m2TopDabs{
    {// on the round top: y, and up its slope 0 to 1
     {{-1.6f, 0.5f, 1.2f, 0.60f, -20.0f, 0}, {-2.7f, 0.5f, 1.3f, 0.60f, 15.0f, 1}},
     {{-3.4f, 0.5f, 1.3f, 0.70f, 10.0f, 1}, {-4.2f, 0.4f, 1.1f, 0.60f, -30.0f, 2}},
     {{-5.0f, 0.5f, 1.1f, 0.70f, 25.0f, 2}, {-5.3f, 0.6f, 0.9f, 0.60f, 0.0f, 0}}}};
constexpr std::array<A6m2DabPair, 5> kA6m2FinDabs{
    {{{-10.1f, 1.7f, 1.2f, 0.67f, 82.0f, 0}, {-10.1f, 1.6f, 1.4f, 0.81f, -86.0f, 1}},
     {{-9.2f, 1.3f, 1.5f, 0.68f, -86.0f, 2}, {-9.6f, 3.1f, 1.2f, 0.74f, 65.0f, 2}},
     {{-9.1f, 3.2f, 1.3f, 0.77f, 50.0f, 1}, {-9.0f, 1.6f, 1.4f, 0.83f, -74.0f, 0}},
     {{-8.5f, 2.1f, 1.5f, 0.76f, -83.0f, 0}, {-7.7f, 2.6f, 1.5f, 0.79f, -40.0f, 0}},
     {{-7.0f, 1.4f, 1.5f, 0.76f, -43.0f, 0}, {-7.4f, 1.5f, 1.5f, 0.73f, 52.0f, 2}}}};
// A length of the body's flat sides that one coat follows: y from `back` to `front`, how far out
// and how high they are at each end, and where the green stops above the grey.
struct A6m2Length {
    float back, front;
    float half0, half1;
    float top0, top1;
    float line0, line1;
    Part part;
};
constexpr std::array<A6m2Length, 4> kA6m2Sides{{
    {5.0f, 7.78f, 1.36f, 1.38f, 0.9f, 0.9f, -0.75f, -0.8f, Part::Fuselage},
    {-0.45f, 5.0f, 1.24f, 1.36f, 0.95f, 0.9f, -0.7f, -0.75f, Part::Fuselage},
    {-5.8f, -0.45f, 0.8f, 1.24f, 0.72f, 0.95f, -0.35f, -0.7f, Part::Tail},
    {-9.2f, -5.8f, 0.5f, 0.8f, 0.8f, 1.15f, -0.1f, -0.35f, Part::Tail},
}};

// TOUR COMPLETE: JUNYO FIELD CAMOUFLAGE (1943), the carrier Junyo's fighter group ashore at Buin,
// April 1943 [22][23]: Navy green dabbed over the plain olive-grey, on the body's sides and top
// above z -0.7 (rising to 0 at the tail), the whole fin and rudder, and the wings' and tailplane's
// tops. The green is laid whole, as coats, and the grey left between as dabs over it: the same
// field, about two thirds green, for half the paint. Yellow leading edges, x 1.6 to 7.05. Spinner
// bare metal.
void a6m2_tour(std::vector<Block>& m) {
    for (Block& b : m) {
        // The round top over the body's sides (paint), and the fin and rudder.
        const A6m2Span k = a6m2_span(b);
        if (b.colour == kZeroOliveGrey &&
            ((b.detail && k.low > 0.5f) ||
             (b.part == Part::Tail && k.wide < 0.45f && k.low > -0.6f && k.high > 0.8f))) {
            b.colour = kJpNavyGreen;
        }
    }
    // The body's sides, and on behind the round top over the tail and its cone.
    for (const A6m2Length& l : kA6m2Sides) {
        const float over = l.top1 > 1.0f ? kA6m2Coat : 0.0f;
        m.push_back(
            paint(taper_y(l.back, l.half0 + kA6m2Coat, l.line0, l.top0 + over, l.front,
                          l.half1 + kA6m2Coat, l.line1, l.top1 + over, kJpNavyGreen, l.part)));
    }
    m.push_back(
        paint(taper_y(-11.42f, 0.08f + kA6m2Coat, -0.12f, -0.1f + kA6m2Coat, -9.2f,
                      0.5f + kA6m2Coat, -0.1f, 0.8f + kA6m2Coat, kJpNavyGreen, Part::Tail)));
    // The tops, whole but for the tips' last 0.3 u.
    const auto whole = [](float in, float out) {
        return A6m2Quad{{{in, -99.0f}, {out, -99.0f}, {out, 99.0f}, {in, 99.0f}}};
    };
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 2 < kA6m2Wing.size(); ++i) {
            a6m2_top(m, side, kA6m2Wing, whole(kA6m2Wing[i].x, kA6m2Wing[i + 1].x), kA6m2WingCoat,
                     kJpNavyGreen, wing_part(side));
        }
        for (const auto& [in, out] : {std::pair{0.3f, 5.0f}, std::pair{5.0f, 5.7f}}) {
            a6m2_top(m, side, kA6m2Tailplane, whole(in, out), kA6m2WingCoat, kJpNavyGreen,
                     Part::Tail);
        }
    }
    // The dabs.
    for (const A6m2Dab& d : kA6m2WingDabs) {
        a6m2_on_top(m, kA6m2Wing, a6m2_corners(d), kA6m2WingDab, kZeroOliveGrey, wing_part(d.a));
    }
    for (const A6m2Dab& d : kA6m2TailDabs) {
        a6m2_on_top(m, kA6m2Tailplane, a6m2_corners(d), kA6m2WingDab, kZeroOliveGrey, Part::Tail);
    }
    for (const A6m2DabPair& pair : kA6m2BodyDabs) {
        const auto* l = std::find_if(kA6m2Sides.begin(), kA6m2Sides.end(),
                                     [&pair](const A6m2Length& k) { return pair.port.a > k.back; });
        const auto across = [l](float y, float at0, float at1) {
            return at0 + (at1 - at0) * (y - l->back) / (l->front - l->back);
        };
        const auto cut = [&](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[0] = std::clamp(p[0], l->back, l->front);
                p[1] = std::min(p[1], across(p[0], l->top0, l->top1));
            }
            return q;
        };
        a6m2_sides(
            m, [&](float y, float /*z*/) { return across(y, l->half0, l->half1); }, cut(pair.port),
            cut(pair.starboard), kA6m2Dab, kZeroOliveGrey, l->part);
    }
    for (const A6m2DabPair& pair : kA6m2TopDabs) {
        // Up the slope from the sides' top to the round top's.
        const auto cut = [](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                const A6m2Body at = a6m2_rear(p[0]);
                p[1] = std::lerp(at.side.top, at.crown, std::clamp(p[1], 0.0f, 1.0f));
            }
            return q;
        };
        a6m2_sides(
            m,
            [](float y, float z) {
                const A6m2Body at = a6m2_rear(y);
                return std::lerp(at.side.half, at.in, (z - at.side.top) / (at.crown - at.side.top));
            },
            cut(pair.port), cut(pair.starboard), kA6m2Dab, kZeroOliveGrey, Part::Tail);
    }
    for (const A6m2DabPair& pair : kA6m2FinDabs) {
        const auto cut = [](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[1] = std::clamp(p[1], 0.8f, 3.83f);
                const auto [front, back] = a6m2_fin(p[1]);
                p[0] = std::clamp(p[0], back, front);
            }
            return q;
        };
        a6m2_sides(
            m, [](float /*y*/, float /*z*/) { return 0.2f; }, cut(pair.port), cut(pair.starboard),
            kA6m2Coat, kZeroOliveGrey, Part::Tail);
    }
    for (const float side : {-1.0f, 1.0f}) {
        a6m2_edge(m, side, kA6m2Wing, 1.6f, 7.05f, 0.5f, kOrangeYellow);
    }
    paint_spinner(m, kSilverHub);
}

// Both wear the plain look's six plain discs.
std::optional<insignia::InsigniaSet> a6m2_insignia(bool /*ace*/) {
    return std::nullopt;
}

// ---- Ki43 ----

// Plain: bare metal, grey-green fabric on the rudder, elevators and ailerons, a black panel.

constexpr float kKi43Coat = 0.02f; // the bare metal's coats underneath stand this far off
constexpr float kKi43Mark = 0.04f; // and a mark this far

constexpr std::array<WingStation, 6> kKi43Wing{{{1.0f, 0.64f, 7.13f, -1.5f, -0.45f},
                                                {5.8f, 1.846f, 7.13f, -0.88f, -0.097f},
                                                {8.95f, 2.638f, 7.13f, -0.473f, 0.134f},
                                                {12.3f, 3.48f, 7.13f, -0.04f, 0.38f},
                                                {13.6f, 4.16f, 6.86f, 0.15f, 0.43f},
                                                {14.43f, 5.25f, 6.0f, 0.3f, 0.42f}}};

// The body's section at y, behind the cowling.
Section ki43_body(float y) {
    if (y >= 4.9f) {
        return section_at(4.9f, {1.24f, -1.52f, 1.7f}, 7.65f, {1.42f, -1.44f, 1.6f}, y);
    }
    if (y >= 1.0f) {
        return section_at(1.0f, {1.02f, -1.41f, 1.53f}, 4.9f, {1.24f, -1.52f, 1.45f}, y);
    }
    if (y >= -4.0f) {
        return section_at(-4.0f, {0.64f, -0.98f, 1.12f}, 1.0f, {1.02f, -1.41f, 1.58f}, y);
    }
    return section_at(-9.6f, {0.26f, -0.47f, 0.68f}, -4.0f, {0.64f, -0.98f, 1.12f}, y);
}

// Where the colour above meets the bare metal under the body: z -0.75 (up a little to the cowl's
// own joint in front), rising behind y -4 with the belly to run out along it at the tail.
float ki43_line(float y) {
    if (y >= 4.9f) {
        return -0.75f + 0.18f * (y - 4.9f) / 2.75f;
    }
    return y >= -4.0f ? -0.75f : -0.75f + 0.3f * (-4.0f - y) / 5.6f;
}

// The scheme both looks share: `top` over the body's sides and top, the cowl, the fin and the tops
// of the wings and tailplanes, ailerons too; bare metal underneath, as coats on the painted blocks;
// the whole rudder and both elevators (their ends on the round tips too) `controls`, top and under;
// the bulge in each leading edge's root `bulge`. The black panel and the scoop stay.
void ki43_scheme(std::vector<Block>& m, Rgb8 top, Rgb8 controls, Rgb8 bulge) {
    for (Block& b : m) {
        const Vec3 mid = uk_looks::centre_of(b);
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        if (b.spinner) {
            continue;
        }
        if (b.colour == kJpArmyGreyGreen) {
            // An aileron is a coat on the top, one down the trailing edge and one underneath.
            const WingStation s = a6m2_station(kKi43Wing, std::abs(mid.x));
            b.colour = !wing ? controls : mid.z > s.bottom + 0.1f ? top : kSilverHub;
        } else if (b.colour == kSilver) {
            float high = b.corners[0].z;
            for (const Vec3& c : b.corners) {
                high = std::max(high, c.z);
            }
            const bool fillet = b.part == Part::Fuselage && std::abs(mid.x) > 0.5f;
            b.colour = high > -0.55f || fillet ? top : wing ? bulge : kSilverHub;
        }
    }
    constexpr std::array<float, 5> kJoints{7.65f, 4.9f, 1.0f, -4.0f, -9.6f};
    for (std::size_t i = 0; i + 1 < kJoints.size(); ++i) {
        const float y0 = kJoints[i];
        const float y1 = kJoints[i + 1];
        const Section a = section_at(y0, ki43_body(y0 - 0.001f), y1, ki43_body(y1 + 0.001f), y0);
        const Section b = section_at(y0, ki43_body(y0 - 0.001f), y1, ki43_body(y1 + 0.001f), y1);
        const float front = i == 0 ? y0 + uk_looks::kCover : y0; // over the body's own front end
        m.push_back(paint(taper_y(front, a.half + kKi43Coat, a.bottom - kKi43Coat, ki43_line(y0),
                                  y1, b.half + kKi43Coat, b.bottom - kKi43Coat, ki43_line(y1),
                                  kSilverHub, i < 2 ? Part::Fuselage : Part::Tail)));
    }
    for (const float side : {-1.0f, 1.0f}) {
        // A plate under each wing panel, inside its edges (where a badly worn wing tears, so do
        // they; the yellow edges stand over them), one under the tailplane, and one under the
        // fillet.
        for (std::size_t i = 0; i + 1 < kKi43Wing.size(); ++i) {
            const auto under = [](const WingStation& s, float y) {
                return PlanPoint{s.x, y, s.bottom - 0.03f, s.bottom};
            };
            const WingStation& p = kKi43Wing[i];
            const WingStation& q = kKi43Wing[i + 1];
            m.push_back(paint(
                plan_block(side,
                           {{under(p, p.back + kUnderInset), under(q, q.back + kUnderInset),
                             under(q, q.front - kUnderInset), under(p, p.front - kUnderInset)}},
                           kSilverHub, wing_part(side))));
        }
        const auto tail = [](float x, float y) {
            return PlanPoint{x, y, 0.23f - kKi43Coat, 0.23f};
        };
        m.push_back(paint(plan_block(
            side,
            {{tail(0.45f, -9.35f), tail(4.9f, -9.35f), tail(4.9f, -8.62f), tail(0.45f, -7.4f)}},
            kSilverHub, Part::Tail)));
        m.push_back(paint(plan_block(side,
                                     {{{0.85f, -1.0f, -1.24f, -1.2f},
                                       {1.3f, 0.3f, -1.36f, -1.3f},
                                       {1.75f, 0.8f, -1.41f, -1.36f},
                                       {0.95f, 0.8f, -1.42f, -1.36f}}},
                                     kSilverHub, Part::Fuselage)));
        // The elevator's end, behind its hinge on the round tip.
        const auto end = [](float x, float y) {
            return PlanPoint{x, y, 0.23f - kKi43Mark, 0.54f + kKi43Mark};
        };
        m.push_back(paint(plan_block(
            side,
            {{end(4.76f, -9.802f), end(5.3f, -9.352f), end(5.3f, -9.35f), end(4.76f, -9.35f)}},
            controls, Part::Tail)));
    }
}

// ACE: 50TH SENTAI LEADER, BURMA (1943), Toungoo, January 1943 [24]: dark green over bare metal,
// the whole rudder and both elevators white, a white band round the green part of the rear body, y
// -5.4 to -6.6, the unit's lightning flash in blue on each side (places est.) and yellow leading
// edges, x 1.3 to 5.6. The flash's and the spinner's thin white edges are left off: under a pixel.
// Spinner blue.
void ki43_ace(std::vector<Block>& m) {
    ki43_scheme(m, kArmyDarkGreen, kWhite, kOrangeYellow);
    // The band, round the green part of the rear body.
    const auto band = [](float y) {
        const Section s = ki43_body(y);
        return Section{s.half + kKi43Mark, ki43_line(y), s.top + kKi43Mark};
    };
    m.push_back(paint(section_taper(-5.4f, band(-5.4f), -6.6f, band(-6.6f), kWhite, Part::Tail)));
    // The flash: its upright bolt on the fin and on down the body, and the low one along it.
    m.push_back(paint(profile(0.2f + kKi43Mark,
                              {{{-8.62f, 0.7f}, {-8.03f, 0.74f}, {-8.75f, 3.4f}, {-9.6f, 3.73f}}},
                              kBandBlue, Part::Tail)));
    const auto bolt = [&m](float y0, float z0, float z1, float y1, float z2, float z3) {
        const float lift = kKi43Mark + 0.02f;
        m.push_back(paint(taper_y(y0, ki43_body(y0).half + lift, z0, z1, y1,
                                  ki43_body(y1).half + lift, z2, z3, kBandBlue, Part::Tail)));
    };
    constexpr A6m2Quad kFoot{{{-8.4f, 0.1f}, {-7.9f, 0.1f}, {-8.03f, 0.75f}, {-8.62f, 0.71f}}};
    a6m2_sides(
        m, [](float y, float /*z*/) { return ki43_body(y).half; }, kFoot, kFoot, kKi43Mark,
        kBandBlue, Part::Tail);
    bolt(-8.1f, 0.125f, 0.675f, -3.2f, -0.56f, -0.54f);
    for (const float side : {-1.0f, 1.0f}) {
        a6m2_edge(m, side, kKi43Wing, 1.3f, 5.6f, 0.5f, kOrangeYellow);
    }
    paint_spinner(m, kBandBlue);
}

// TOUR COMPLETE: LIGHT BLUE, CAPE GLOUCESTER (1943) [26]: light blue over bare metal, the rudder
// and both elevators red. Spinner bare metal (est.).
void ki43_tour(std::vector<Block>& m) {
    constexpr Rgb8 kLightBlue{126, 156, 184}; // est.
    ki43_scheme(m, kLightBlue, kRed, kLightBlue);
    paint_spinner(m, kSilverHub);
}

// The Ace: the plain look's wing discs, and a plain disc on each side of the body. The Tour: as
// plain.
std::optional<insignia::InsigniaSet> ki43_insignia(bool ace) {
    if (!ace) {
        return std::nullopt;
    }
    insignia::InsigniaSet s = insignia::plain_insignia(ModelId::Ki43);
    s.push_back({insignia::hinomaru(1.9f),
                 insignia::Surface::Side,
                 insignia::Sides::Both,
                 {ki43_body(-1.7f).half, -1.7f, 0.0f}});
    return s;
}

// ---- Ki45 ----

// Plain: the Army's grey-green all over, engines and all, with dark brown spinners.

constexpr std::array<WingStation, 8> kKi45Wing{{{1.0f, 0.71f, 8.27f, -1.06f, 0.05f},
                                                {5.02f, 1.57f, 8.05f, -0.61f, 0.33f},
                                                {9.0f, 2.4f, 7.84f, -0.12f, 0.58f},
                                                {12.2f, 3.13f, 7.64f, 0.2f, 0.85f},
                                                {15.4f, 3.86f, 7.44f, 0.58f, 1.08f},
                                                {17.5f, 4.46f, 7.26f, 0.8f, 1.25f},
                                                {18.5f, 5.2f, 7.02f, 0.91f, 1.31f},
                                                {18.95f, 5.85f, 6.5f, 1.0f, 1.3f}}};
constexpr std::array<WingStation, 5> kKi45Tailplane{{{0.15f, -12.46f, -8.6f, 0.85f, 1.25f},
                                                     {3.05f, -12.4f, -9.3f, 0.85f, 1.25f},
                                                     {5.2f, -12.2f, -10.06f, 0.85f, 1.25f},
                                                     {6.1f, -11.95f, -10.6f, 0.85f, 1.25f},
                                                     {6.57f, -11.5f, -11.05f, 0.85f, 1.25f}}};
constexpr float kKi45Engine = 5.02f;   // how far out the engines are
constexpr float kKi45Thrust = -0.7f;   // and their thrust line
constexpr float kKi45Keel = 0.27f;     // the shares of the oval body's height where its keel ends
constexpr float kKi45Shoulder = 0.76f; // and its shoulders start,
constexpr float kKi45Under = 0.45f;    // and of its width that its underside
constexpr float kKi45Top = 0.8f;       // and its top have

// The oval body's section at y, from the nose's tip piece back to the tail cone.
Section ki45_section(float y) {
    if (y >= 11.1f) {
        return section_at(11.1f, {0.91f, -1.17f, 1.43f}, 12.65f, {0.55f, -0.68f, 0.92f}, y);
    }
    if (y >= 9.0f) {
        return section_at(9.0f, {1.14f, -1.45f, 1.63f}, 11.1f, {0.91f, -1.17f, 1.43f}, y);
    }
    if (y >= -0.5f) {
        return {1.23f, -1.7f, 1.45f};
    }
    if (y >= -5.0f) {
        return section_at(-5.0f, {0.97f, -1.18f, 1.44f}, -0.5f, {1.22f, -1.66f, 1.46f}, y);
    }
    return section_at(-10.0f, {0.55f, -0.34f, 1.4f}, -5.0f, {0.97f, -1.18f, 1.44f}, y);
}

// A band right round the body from y0 to y1 (no joint between them): keel, waist and shoulders.
void ki45_band(std::vector<Block>& m, float y0, float y1, Rgb8 colour, Part part) {
    const Section a = ki45_section(y0);
    const Section b = ki45_section(y1);
    const float lift = kA6m2Mark;
    m.push_back(
        paint(taper_y(y0, a.half + lift, up(a, kKi45Keel), up(a, kKi45Shoulder), y1, b.half + lift,
                      up(b, kKi45Keel), up(b, kKi45Shoulder), colour, part)));
    m.push_back(paint(bevel(y0, a.half * kKi45Under + lift, a.half + lift, a.bottom - lift,
                            up(a, kKi45Keel), y1, b.half * kKi45Under + lift, b.half + lift,
                            b.bottom - lift, up(b, kKi45Keel), colour, part)));
    m.push_back(paint(bevel(y0, a.half + lift, a.half * kKi45Top + lift, up(a, kKi45Shoulder),
                            a.top + lift, y1, b.half + lift, b.half * kKi45Top + lift,
                            up(b, kKi45Shoulder), b.top + lift, colour, part)));
}

// The yellow leading edges, from the body out to x 9.0, broken by the engines (their ends inside
// the body and the nacelles).
void ki45_edges(std::vector<Block>& m) {
    for (const float side : {-1.0f, 1.0f}) {
        a6m2_edge(m, side, kKi45Wing, 1.1f, 3.9f, 0.5f, kOrangeYellow);
        a6m2_edge(m, side, kKi45Wing, 6.2f, 9.0f, 0.5f, kOrangeYellow);
    }
}

// Both spinners, and the painted sleeve round each one's back.
void ki45_spinners(std::vector<Block>& m, Rgb8 colour) {
    recolour(m, kJpPropBrown, colour);
    paint_spinner(m, colour);
}

// The fin's and rudder's front and back edges at height z (over the body).
A6m2Point ki45_fin(float z) {
    const auto along = [z](float z0, float y0, float z1, float y1) {
        return std::lerp(y0, y1, (z - z0) / (z1 - z0));
    };
    if (z > 4.85f) {
        return {along(4.85f, -10.15f, 5.27f, -10.85f), along(4.85f, -12.35f, 5.27f, -11.85f)};
    }
    return {along(1.4f, -8.35f, 4.85f, -10.15f),
            z > 3.1f ? along(3.1f, -12.95f, 4.85f, -12.35f) : along(1.0f, -13.15f, 3.1f, -12.95f)};
}

// The Ace's green blotches, each at its own fixed place (est.: no source shows both sides). On the
// wings' and the tailplane's tops as (x, y), each side its own; those wrapping a leading edge as
// (from, to) out along it; on the body's waist and the fin a pair a row, port and starboard, as
// (y, z).
constexpr std::array<A6m2Dab, 44> kKi45WingDabs{
    {{-16.5f, 5.1f, 1.5f, 0.96f, -61.0f, 0}, {-15.9f, 6.7f, 1.7f, 0.97f, 25.0f, 0},
     {-15.6f, 5.4f, 1.5f, 0.81f, -66.0f, 2}, {-14.7f, 5.5f, 1.7f, 0.97f, 29.0f, 0},
     {-14.6f, 4.3f, 1.6f, 0.94f, 0.0f, 0},   {-14.3f, 7.0f, 1.6f, 0.99f, 30.0f, 2},
     {-9.5f, 7.0f, 1.4f, 0.99f, 26.0f, 1},   {-8.7f, 4.6f, 1.7f, 0.97f, 83.0f, 0},
     {-8.7f, 6.5f, 1.6f, 0.83f, 70.0f, 0},   {-8.2f, 3.0f, 1.7f, 0.89f, -53.0f, 0},
     {-7.3f, 5.8f, 1.7f, 0.99f, 57.0f, 0},   {-6.8f, 4.2f, 1.7f, 0.94f, 53.0f, 0},
     {-6.4f, 2.5f, 1.6f, 0.99f, -27.0f, 2},  {-5.2f, 3.0f, 1.6f, 0.98f, 81.0f, 2},
     {-3.7f, 1.7f, 1.5f, 0.97f, -15.0f, 0},  {-3.6f, 3.4f, 1.7f, 0.95f, 79.0f, 0},
     {-3.5f, 6.7f, 1.5f, 0.99f, -67.0f, 0},  {-3.2f, 5.0f, 1.7f, 0.98f, -24.0f, 0},
     {-2.1f, 1.6f, 1.6f, 1.00f, 4.0f, 0},    {-2.1f, 6.7f, 1.7f, 0.85f, 79.0f, 0},
     {-1.8f, 3.3f, 1.5f, 0.93f, -65.0f, 0},  {-1.7f, 5.0f, 1.6f, 0.95f, -61.0f, 2},
     {2.0f, 4.8f, 1.5f, 0.92f, 73.0f, 0},    {2.1f, 1.4f, 1.7f, 0.85f, 8.0f, 2},
     {2.5f, 2.9f, 1.7f, 0.90f, 33.0f, 0},    {2.6f, 6.4f, 1.7f, 0.99f, 29.0f, 0},
     {3.1f, 4.3f, 1.7f, 0.90f, 26.0f, 0},    {3.4f, 1.8f, 1.5f, 0.98f, -68.0f, 2},
     {3.8f, 3.5f, 1.6f, 0.89f, 68.0f, 1},    {4.2f, 2.2f, 1.6f, 0.95f, -52.0f, 2},
     {5.5f, 2.6f, 1.7f, 0.97f, -32.0f, 0},   {6.0f, 4.1f, 1.6f, 0.86f, -70.0f, 0},
     {6.4f, 6.6f, 1.6f, 0.81f, 71.0f, 0},    {7.1f, 5.4f, 1.7f, 0.95f, -85.0f, 0},
     {8.0f, 3.2f, 1.7f, 0.99f, 9.0f, 0},     {8.4f, 4.8f, 1.7f, 0.84f, 65.0f, 0},
     {8.8f, 6.6f, 1.6f, 0.96f, -84.0f, 0},   {9.2f, 3.8f, 1.7f, 0.88f, 59.0f, 2},
     {14.1f, 4.2f, 1.6f, 0.81f, -31.0f, 0},  {14.2f, 6.0f, 1.6f, 0.86f, -64.0f, 0},
     {15.2f, 6.9f, 1.7f, 0.95f, -28.0f, 0},  {15.7f, 5.1f, 1.7f, 0.97f, 27.0f, 0},
     {16.8f, 6.4f, 1.6f, 0.85f, 63.0f, 1},   {17.0f, 5.2f, 1.4f, 0.92f, -3.0f, 1}}};
constexpr std::array<A6m2Dab, 10> kKi45TailDabs{{{-5.5f, -10.8f, 1.7f, 0.93f, 28.0f, 0},
                                                 {-4.0f, -11.7f, 1.7f, 0.89f, -6.0f, 0},
                                                 {-2.8f, -10.7f, 1.7f, 0.84f, -17.0f, 0},
                                                 {-2.1f, -9.7f, 1.5f, 0.97f, 10.0f, 0},
                                                 {-1.2f, -10.5f, 1.4f, 0.96f, -87.0f, 0},
                                                 {1.0f, -11.1f, 1.6f, 0.98f, -64.0f, 0},
                                                 {1.8f, -9.4f, 1.6f, 0.96f, -8.0f, 0},
                                                 {2.4f, -10.7f, 1.7f, 0.99f, 37.0f, 0},
                                                 {4.0f, -11.3f, 1.6f, 0.93f, 28.0f, 0},
                                                 {5.4f, -11.0f, 1.6f, 1.00f, 78.0f, 0}}};
constexpr std::array<std::array<float, 2>, 6> kKi45EdgeDabs{{{-14.9f, -13.8f},
                                                             {-16.8f, -15.9f},
                                                             {-18.3f, -17.6f},
                                                             {14.2f, 15.1f},
                                                             {15.7f, 16.9f},
                                                             {17.8f, 18.4f}}};
constexpr std::array<A6m2DabPair, 9> kKi45WaistDabs{
    {{{-9.3f, 0.6f, 1.4f, 0.76f, -7.0f, 0}, {-9.4f, 0.5f, 1.5f, 0.81f, 0.0f, 0}},
     {{-3.9f, 0.1f, 1.4f, 0.89f, -45.0f, 0}, {-3.5f, 0.1f, 1.3f, 0.68f, -16.0f, 0}},
     {{-2.0f, 0.2f, 1.6f, 0.87f, 19.0f, 0}, {-1.7f, -0.2f, 1.6f, 0.83f, -34.0f, 0}},
     {{-0.9f, -0.5f, 1.6f, 0.78f, 4.0f, 1}, {-0.5f, 0.4f, 1.2f, 0.68f, 19.0f, 0}},
     {{2.0f, 0.4f, 1.3f, 0.72f, -18.0f, 2}, {0.4f, 0.2f, 1.4f, 0.75f, 35.0f, 3}},
     {{4.2f, 0.4f, 1.3f, 0.78f, 14.0f, 1}, {6.0f, 0.4f, 1.3f, 0.80f, -23.0f, 2}},
     {{8.7f, 0.2f, 1.2f, 0.79f, -55.0f, 0}, {8.8f, -0.2f, 1.4f, 0.87f, -59.0f, 1}},
     {{9.8f, 0.4f, 1.6f, 0.69f, -17.0f, 0}, {10.2f, 0.4f, 1.6f, 0.71f, -10.0f, 0}},
     {{12.0f, 0.2f, 1.5f, 0.81f, -19.0f, 0}, {12.0f, 0.2f, 1.4f, 0.76f, -4.0f, 0}}}};
constexpr std::array<A6m2DabPair, 5> kKi45FinDabs{
    {{{-11.8f, 3.6f, 1.6f, 0.88f, -89.0f, 0}, {-12.3f, 2.4f, 1.6f, 0.88f, -5.0f, 0}},
     {{-11.5f, 2.2f, 1.7f, 0.88f, 2.0f, 0}, {-11.7f, 4.6f, 1.7f, 0.95f, 47.0f, 1}},
     {{-10.8f, 4.5f, 1.6f, 0.92f, 90.0f, 0}, {-10.6f, 2.3f, 1.5f, 0.82f, 18.0f, 2}},
     {{-10.2f, 1.8f, 1.4f, 0.91f, -8.0f, 1}, {-10.5f, 3.8f, 1.7f, 0.87f, -79.0f, 0}},
     {{-9.6f, 2.6f, 1.6f, 0.86f, -4.0f, 1}, {-9.2f, 1.7f, 1.4f, 0.88f, 44.0f, 0}}}};
// Those over the top of something round, each side of it as (y, share of the way up its shoulder):
// two corners at the foot, two on the crown, back to front and back again. (The Ki-44's too.)
struct Ki45Saddle {
    A6m2Quad port;
    A6m2Quad starboard;
};
constexpr std::array<Ki45Saddle, 6> kKi45BodySaddles{{
    {{{{11.2f, 0.1f}, {12.0f, 0.0f}, {11.9f, 1.0f}, {11.2f, 1.0f}}},
     {{{11.9f, 0.2f}, {12.6f, 0.0f}, {12.5f, 1.0f}, {11.6f, 1.0f}}}},
    {{{{9.8f, 0.0f}, {10.9f, 0.3f}, {11.0f, 1.0f}, {10.4f, 1.0f}}},
     {{{9.2f, 0.0f}, {9.9f, 0.1f}, {10.6f, 1.0f}, {10.1f, 1.0f}}}},
    {{{{-1.3f, 0.0f}, {-0.6f, 0.3f}, {-0.6f, 1.0f}, {-1.2f, 1.0f}}},
     {{{-2.1f, 0.4f}, {-1.0f, 0.0f}, {-0.9f, 1.0f}, {-1.8f, 1.0f}}}},
    {{{{-3.6f, 0.2f}, {-2.3f, 0.0f}, {-2.4f, 1.0f}, {-3.4f, 1.0f}}},
     {{{-2.9f, 0.1f}, {-2.4f, 0.3f}, {-2.2f, 1.0f}, {-2.7f, 1.0f}}}},
    {{{{-4.6f, 0.4f}, {-4.1f, 0.0f}, {-3.9f, 1.0f}, {-4.6f, 1.0f}}},
     {{{-4.4f, 0.1f}, {-3.4f, 0.4f}, {-3.6f, 1.0f}, {-4.1f, 1.0f}}}},
    {{{{-10.0f, 0.0f}, {-9.1f, 0.2f}, {-8.8f, 1.0f}, {-9.6f, 1.0f}}},
     {{{-9.5f, 0.3f}, {-8.9f, 0.0f}, {-8.8f, 1.0f}, {-9.9f, 1.0f}}}},
}};
constexpr std::array<Ki45Saddle, 2> kKi45SpineSaddles{{
    // on the painted hood between the crew
    {{{{5.4f, 0.0f}, {6.2f, 0.3f}, {6.1f, 1.0f}, {5.5f, 1.0f}}},
     {{{4.5f, 0.2f}, {5.8f, 0.0f}, {5.7f, 1.0f}, {4.9f, 1.0f}}}},
    {{{{3.7f, 0.2f}, {4.9f, 0.0f}, {4.5f, 1.0f}, {3.9f, 1.0f}}},
     {{{3.8f, 0.0f}, {4.2f, 0.5f}, {3.9f, 1.0f}, {3.2f, 1.0f}}}},
}};
constexpr std::array<Ki45Saddle, 2> kKi45CowlSaddles{{
    {{{{9.0f, 0.1f}, {9.7f, 0.4f}, {9.8f, 1.0f}, {9.2f, 1.0f}}},
     {{{9.3f, 0.2f}, {10.3f, 0.0f}, {10.2f, 1.0f}, {9.6f, 1.0f}}}},
    {{{{8.3f, 0.3f}, {8.7f, 0.0f}, {8.6f, 1.0f}, {8.3f, 1.0f}}},
     {{{8.3f, 0.0f}, {8.9f, 0.2f}, {9.3f, 1.0f}, {8.5f, 1.0f}}}},
}};
constexpr std::array<Ki45Saddle, 2> kKi45NacelleSaddles{{
    {{{{6.4f, 0.0f}, {7.1f, 0.0f}, {7.4f, 1.0f}, {6.5f, 1.0f}}},
     {{{7.1f, 0.0f}, {7.9f, 0.0f}, {7.9f, 1.0f}, {7.0f, 1.0f}}}},
    {{{{5.1f, 0.0f}, {5.9f, 0.0f}, {6.0f, 1.0f}, {5.4f, 1.0f}}},
     {{{4.4f, 0.0f}, {5.4f, 0.0f}, {5.7f, 1.0f}, {4.7f, 1.0f}}}},
}};

// Lays one of those, `out` along x (mirrored on the left engine), over a shoulder leaning in from
// `rim(y)`'s first half-width and height to its second.
template <typename Rim>
void ki45_saddle(std::vector<Block>& m, const Ki45Saddle& s, const Rim& rim, float out, Rgb8 colour,
                 Part part, Part mount) {
    const float lift = kA6m2Coat;
    Block k;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto corner = [&rim, lift](A6m2Point p, float side) {
            const std::array<A6m2Point, 2> r = rim(p[0]);
            return Vec3{side * (std::lerp(r[0][0], r[1][0], p[1]) + lift), p[0],
                        std::lerp(r[0][1], r[1][1], p[1]) + (p[1] >= 1.0f ? lift : 0.0f)};
        };
        const float turn = out < 0.0f ? -1.0f : 1.0f;
        k.corners[i] = corner(turn < 0.0f ? s.starboard[i] : s.port[i], -1.0f);
        k.corners[i + 4] = corner(turn < 0.0f ? s.port[i] : s.starboard[i], 1.0f);
    }
    k.colour = colour;
    k.part = part;
    k.mount = mount;
    m.push_back(paint(moved(k, out)));
}

// ACE: 4TH SENTAI, OZUKI (1944) [27][28][29]: the plain grey-green with Army dark green blotches at
// about 45% on the body's sides and top, the fin and rudder, the cowls' and nacelles' tops and the
// wings' and tailplane's tops, wrapping 0.4 u round the wings' leading edges. White home-defence
// panels right round the body, y -4.4 to -6.7, and round each wing, x 9.6 to 13.6 (est.), under the
// discs; three white bands round the rear body, 0.3 u each, y -7.35, -7.95 and -8.6; yellow leading
// edges. The tail mark is left off. Spinners propeller brown.
void ki45_ace(std::vector<Block>& m) {
    for (const A6m2Dab& d : kKi45WingDabs) {
        a6m2_on_top(m, kKi45Wing, a6m2_corners(d), kA6m2WingDab, kArmyDarkGreen, wing_part(d.a));
    }
    for (const auto& [from, to] : kKi45EdgeDabs) {
        a6m2_edge(m, from < 0.0f ? -1.0f : 1.0f, kKi45Wing, std::min(std::abs(from), std::abs(to)),
                  std::max(std::abs(from), std::abs(to)), 0.4f, kArmyDarkGreen);
    }
    for (const A6m2Dab& d : kKi45TailDabs) {
        a6m2_on_top(m, kKi45Tailplane, a6m2_corners(d), kA6m2WingDab, kArmyDarkGreen, Part::Tail);
    }
    for (const A6m2DabPair& pair : kKi45WaistDabs) {
        // Kept on the length of the waist the pair's port one is on, below the shoulders.
        constexpr std::array<float, 6> kJoints{12.65f, 11.1f, 9.0f, -0.5f, -5.0f, -10.0f};
        std::size_t i = 0;
        while (i + 2 < kJoints.size() && pair.port.a < kJoints[i + 1]) {
            ++i;
        }
        const float front = kJoints[i];
        const float back = kJoints[i + 1];
        const auto cut = [front, back](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[0] = std::clamp(p[0], back, front - 0.001f);
                const Section s = ki45_section(p[0]);
                p[1] = std::clamp(p[1], up(s, kKi45Keel), up(s, kKi45Shoulder));
            }
            return q;
        };
        a6m2_sides(
            m, [](float y, float /*z*/) { return ki45_section(y).half; }, cut(pair.port),
            cut(pair.starboard), kA6m2Coat, kArmyDarkGreen,
            back < -5.0f ? Part::Tail : Part::Fuselage);
    }
    for (const Ki45Saddle& s : kKi45BodySaddles) {
        ki45_saddle(
            m, s,
            [](float y) {
                const Section k = ki45_section(y);
                return std::array<A6m2Point, 2>{
                    {{k.half, up(k, kKi45Shoulder)}, {k.half * kKi45Top, k.top}}};
            },
            0.0f, kArmyDarkGreen, s.port[0][0] < -5.0f ? Part::Tail : Part::Fuselage,
            Part::Fuselage);
    }
    for (const Ki45Saddle& s : kKi45SpineSaddles) {
        ki45_saddle(
            m, s,
            [](float /*y*/) { return std::array<A6m2Point, 2>{{{0.98f, 1.45f}, {0.5f, 2.42f}}}; },
            0.0f, kArmyDarkGreen, Part::Fuselage, Part::Fuselage);
    }
    for (const float side : {-1.0f, 1.0f}) {
        for (const Ki45Saddle& s : kKi45CowlSaddles) {
            ki45_saddle(
                m, s,
                [](float /*y*/) {
                    constexpr float kRound = 1.45f;
                    constexpr float kFlat = 0.414f * kRound; // an octagon's half-side (round_nose)
                    return std::array<A6m2Point, 2>{
                        {{kRound, kKi45Thrust + kFlat}, {kFlat, kKi45Thrust + kRound}}};
                },
                side * kKi45Engine, kArmyDarkGreen, engine_of(side), wing_of(side));
        }
        for (const Ki45Saddle& s : kKi45NacelleSaddles) {
            ki45_saddle(
                m, s,
                [](float y) {
                    const Section k = y > 6.3f ? section_at(6.3f, {0.92f, -0.6f, 0.52f}, 8.3f,
                                                            {1.38f, -0.6f, 0.7f}, y)
                                               : section_at(3.85f, {0.3f, -0.45f, 0.3f}, 6.3f,
                                                            {0.92f, -0.6f, 0.52f}, y);
                    return std::array<A6m2Point, 2>{{{k.half, 0.2f}, {k.half, k.top}}};
                },
                side * kKi45Engine, kArmyDarkGreen, engine_of(side), wing_of(side));
        }
        // The white panel round the wing.
        const auto at = [](float x, bool front) {
            const WingStation s = a6m2_station(kKi45Wing, x);
            return PlanPoint{x, front ? s.front + 0.02f : s.back - 0.02f, s.bottom - 0.02f,
                             s.top + 0.02f};
        };
        for (const auto& [in, out] : {std::pair{9.6f, 12.2f}, std::pair{12.2f, 13.6f}}) {
            m.push_back(paint(
                plan_block(side, {{at(in, false), at(out, false), at(out, true), at(in, true)}},
                           kWhite, wing_part(side))));
        }
    }
    for (const A6m2DabPair& pair : kKi45FinDabs) {
        const auto cut = [](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[1] = std::clamp(p[1], 1.4f, 5.27f);
                const auto [front, back] = ki45_fin(p[1]);
                p[0] = std::clamp(p[0], back, front);
            }
            return q;
        };
        a6m2_sides(
            m, [](float /*y*/, float /*z*/) { return 0.2f; }, cut(pair.port), cut(pair.starboard),
            kA6m2Coat, kArmyDarkGreen, Part::Tail);
    }
    ki45_band(m, -4.4f, -5.0f, kWhite, Part::Fuselage);
    ki45_band(m, -5.001f, -6.7f, kWhite, Part::Tail);
    for (const float middle : {-7.35f, -7.95f, -8.6f}) {
        ki45_band(m, middle + 0.15f, middle - 0.15f, kWhite, Part::Tail);
    }
    ki45_edges(m);
    ki45_spinners(m, kJpPropBrown);
}

// TOUR COMPLETE: 27TH SENTAI NIGHT BROWN (1944), the Philippines, August to December 1944
// [27][30]: night brown over everything, undersides, engines and tail too, one white band right
// round the rear body, y -7.05 to -7.65, and yellow leading edges. The red tail mark is left off.
// Spinners red-brown.
void ki45_tour(std::vector<Block>& m) {
    constexpr Rgb8 kNightBrown{88, 66, 52}; // est.
    recolour(m, kJpArmyGreyGreen, kNightBrown);
    ki45_band(m, -7.05f, -7.65f, kWhite, Part::Tail);
    ki45_edges(m);
    ki45_spinners(m, kRedBrown);
}

// The Ace: the plain look's wing discs, on the white panels, and a plain disc on each side of the
// body's. The Tour: white-bordered on the body and the wings' tops, plain under them.
std::optional<insignia::InsigniaSet> ki45_insignia(bool ace) {
    using insignia::Sides;
    using insignia::Surface;
    const auto on_body = [](const insignia::Mark& disc, float y) {
        return insignia::Insignia{
            disc, Surface::Side, Sides::Both, {ki45_section(y).half, y, 0.2f}};
    };
    if (ace) {
        insignia::InsigniaSet s = insignia::plain_insignia(ModelId::Ki45);
        s.push_back(on_body(insignia::hinomaru(1.9f), -5.55f));
        return s;
    }
    return insignia::InsigniaSet{
        {insignia::bordered_hinomaru(3.3f, 3.68f),
         Surface::WingTop,
         Sides::Both,
         {11.6f, 5.5f, 0.79f}},
        {insignia::hinomaru(3.3f), Surface::WingUnder, Sides::Both, {11.6f, 5.5f, 0.16f}},
        on_body(insignia::bordered_hinomaru(1.65f, 2.03f), -5.9f)};
}

// ---- Ki44 ----

// Plain: bare metal, grey-green fabric on the rudder, elevators and ailerons, a black panel, a dark
// brown spinner.

constexpr std::array<WingStation, 5> kKi44Wing{{{0.85f, 1.48f, 6.62f, -1.81f, -0.96f},
                                                {5.15f, 2.24f, 6.52f, -1.34f, -0.68f},
                                                {10.1f, 3.42f, 6.32f, -0.84f, -0.29f},
                                                {11.3f, 3.93f, 6.0f, -0.67f, -0.21f},
                                                {11.93f, 4.6f, 5.45f, -0.52f, -0.2f}}};
// How far off the wings' tops the Ace's paint stands: over the ailerons' fabric, itself 0.04 u of
// paint.
constexpr float kKi44Green = 0.045f;
constexpr float kKi44Sliver = 0.05f;
constexpr float kKi44Edge = 0.06f;

// The body's eight-sided section at y: a square one's half-width, underside and top, and how much
// is cut off its corners.
Ki44Ring ki44_ring(float y) {
    struct Length {
        float back;
        Ki44Ring a;
        float front;
        Ki44Ring b;
    };
    constexpr std::array<Length, 7> kLengths{{
        {7.13f, {{1.73f, -1.78f, 1.76f}, 1.01f}, 9.23f, {{1.57f, -1.53f, 1.54f}, 0.92f}},
        {5.47f, {{1.62f, -1.95f, 1.8f}, 0.75f}, 7.13f, {{1.72f, -1.83f, 1.72f}, 1.0f}},
        {3.85f, {{1.446f, -1.921f, 1.83f}, 0.52f}, 5.47f, {{1.62f, -1.95f, 1.8f}, 0.75f}},
        {2.67f, {{1.32f, -1.9f, 1.62f}, 0.35f}, 3.85f, {{1.446f, -1.921f, 1.83f}, 0.52f}},
        {-0.41f, {{0.97f, -1.6f, 1.54f}, 0.05f}, 2.67f, {{1.32f, -1.9f, 1.62f}, 0.35f}},
        {-6.0f, {{0.64f, -1.02f, 1.13f}, 0.0f}, -0.41f, {{0.97f, -1.6f, 1.54f}, 0.0f}},
        {-10.02f, {{0.28f, -0.44f, 0.23f}, 0.0f}, -6.0f, {{0.64f, -1.02f, 1.13f}, 0.0f}},
    }};
    std::size_t i = 0;
    while (i + 1 < kLengths.size() && y < kLengths[i].back) {
        ++i;
    }
    const Length& l = kLengths[i];
    return {section_at(l.back, l.a.s, l.front, l.b.s, y),
            std::lerp(l.a.cut, l.b.cut, (y - l.back) / (l.front - l.back))};
}

// A band right round the square rear body.
void ki44_band(std::vector<Block>& m, float y0, float y1, float lift, Rgb8 colour) {
    const auto round = [lift](float y) {
        const Section s = ki44_ring(y).s;
        return Section{s.half + lift, s.bottom - lift, s.top + lift};
    };
    m.push_back(paint(section_taper(y0, round(y0), y1, round(y1), colour, Part::Tail)));
}

// The yellow leading edges, x 1.3 to 5.0: the swept-out root ahead of the wing, and a strip on out
// from where that has nearly run into it.
void ki44_edges(std::vector<Block>& m) {
    for (Block& b : m) {
        const Vec3 mid = uk_looks::centre_of(b);
        if (b.colour == kSilver && !b.detail && wing_part(mid.x) == b.part && mid.y > 6.5f) {
            b.colour = kOrangeYellow;
        }
    }
    for (const float side : {-1.0f, 1.0f}) {
        a6m2_edge(m, side, kKi44Wing, 2.8f, 5.0f, 0.5f, kOrangeYellow, kKi44Edge);
    }
}

// The Ace's metal slivers, what shows between the green's wavy lines, each at its own fixed place
// (est.). On the wings' tops as (x, y), each side its own; on the body's straight sides, on its
// upper corners as (y, share of the way up), and on the fin and rudder a pair a row, port and
// starboard, as (y, z).
constexpr std::array<A6m2Dab, 24> kKi44WingSlivers{
    {{-10.7f, 5.4f, 1.7f, 0.71f, 67.0f, 2}, {-9.9f, 4.5f, 1.9f, 0.80f, -71.0f, 0},
     {-6.5f, 3.4f, 1.6f, 0.72f, 63.0f, 0},  {-6.5f, 5.6f, 1.7f, 0.70f, -62.0f, 2},
     {-5.3f, 5.4f, 1.7f, 0.81f, 42.0f, 0},  {-5.1f, 3.8f, 2.1f, 0.78f, 42.0f, 0},
     {-4.6f, 3.0f, 2.1f, 0.68f, 64.0f, 2},  {-3.6f, 3.4f, 2.0f, 0.67f, -80.0f, 0},
     {-3.2f, 4.9f, 1.9f, 0.76f, -49.0f, 0}, {-2.1f, 3.6f, 2.1f, 0.75f, 80.0f, 2},
     {-1.8f, 5.4f, 1.9f, 0.81f, -35.0f, 1}, {-1.5f, 2.5f, 1.9f, 0.67f, 67.0f, 0},
     {1.7f, 4.9f, 2.1f, 0.82f, 70.0f, 1},   {2.0f, 3.6f, 2.2f, 0.73f, 58.0f, 0},
     {2.9f, 2.4f, 1.7f, 0.82f, 35.0f, 0},   {3.3f, 4.9f, 2.2f, 0.67f, 76.0f, 0},
     {4.0f, 3.0f, 2.1f, 0.79f, -43.0f, 0},  {4.5f, 5.4f, 1.7f, 0.77f, -43.0f, 2},
     {5.2f, 3.9f, 2.1f, 0.71f, -36.0f, 0},  {5.7f, 5.1f, 2.1f, 0.80f, -41.0f, 0},
     {6.7f, 5.8f, 1.7f, 0.71f, 61.0f, 0},   {7.0f, 3.0f, 2.0f, 0.75f, 38.0f, 3},
     {9.5f, 5.4f, 2.2f, 0.76f, -84.0f, 0},  {10.6f, 5.3f, 2.1f, 0.68f, -73.0f, 0}}};
constexpr std::array<A6m2DabPair, 9> kKi44SideSlivers{
    {{{7.6f, 0.1f, 1.6f, 0.65f, -52.0f, 0}, {8.4f, -0.0f, 1.5f, 0.74f, 25.0f, 0}},
     {{6.1f, 0.0f, 1.9f, 0.68f, 39.0f, 0}, {6.3f, -0.2f, 1.8f, 0.62f, 22.0f, 0}},
     {{4.9f, 0.1f, 1.9f, 0.73f, -45.0f, 0}, {4.7f, 0.1f, 1.5f, 0.71f, -34.0f, 0}},
     {{3.3f, -0.1f, 1.6f, 0.72f, -57.0f, 0}, {3.3f, 0.5f, 1.9f, 0.63f, 48.0f, 0}},
     {{0.5f, -0.6f, 1.7f, 0.72f, -37.0f, 0}, {0.6f, 0.6f, 1.6f, 0.73f, 21.0f, 0}},
     {{1.8f, 0.2f, 1.9f, 0.70f, -17.0f, 2}, {1.1f, -0.2f, 1.8f, 0.73f, 42.0f, 0}},
     {{-0.9f, 0.4f, 1.6f, 0.67f, 59.0f, 0}, {-0.8f, 0.3f, 1.6f, 0.73f, -38.0f, 0}},
     {{-7.7f, -0.1f, 1.4f, 0.56f, -35.0f, 1}, {-7.7f, 0.0f, 1.6f, 0.65f, -30.0f, 1}},
     {{-6.6f, 0.4f, 1.7f, 0.72f, -21.0f, 0}, {-6.6f, 0.0f, 1.8f, 0.66f, -43.0f, 0}}}};
constexpr std::array<A6m2DabPair, 3> kKi44CornerSlivers{
    {{{8.2f, 0.2f, 1.6f, 0.55f, 14.0f, 1}, {8.5f, 0.15f, 1.3f, 0.6f, -16.0f, 2}},
     {{6.1f, 0.2f, 1.4f, 0.6f, -20.0f, 2}, {6.4f, 0.3f, 1.2f, 0.6f, 25.0f, 1}},
     {{4.7f, 0.4f, 1.3f, 0.7f, 20.0f, 1}, {4.6f, 0.3f, 1.4f, 0.6f, -12.0f, 1}}}};
constexpr std::array<A6m2DabPair, 4> kKi44FinSlivers{
    {{{-10.1f, 1.3f, 1.8f, 0.77f, -80.0f, 0}, {-10.3f, 1.6f, 1.8f, 0.79f, -56.0f, 0}},
     {{-10.1f, 2.6f, 1.5f, 0.76f, -21.0f, 2}, {-9.2f, 1.9f, 1.4f, 0.72f, -20.0f, 0}},
     {{-9.0f, 1.5f, 1.9f, 0.71f, -78.0f, 0}, {-8.6f, 1.1f, 1.4f, 0.64f, 39.0f, 0}},
     {{-8.0f, 1.1f, 1.8f, 0.66f, -41.0f, 1}, {-7.8f, 0.7f, 1.8f, 0.72f, 29.0f, 3}}}};
// Over the top of the rear body, and down its sides as a share of 0.6 u.
constexpr std::array<Ki45Saddle, 4> kKi44TopSlivers{{
    {{{{-1.9f, 0.2f}, {-1.3f, 0.0f}, {-1.0f, 1.0f}, {-1.5f, 1.0f}}},
     {{{-1.3f, 0.3f}, {-0.9f, 0.2f}, {-1.3f, 1.0f}, {-1.9f, 1.0f}}}},
    {{{{-2.6f, 0.9f}, {-2.3f, 0.9f}, {-2.1f, 1.0f}, {-2.5f, 1.0f}}},
     {{{-3.1f, 0.9f}, {-2.6f, 0.9f}, {-2.7f, 1.0f}, {-3.2f, 1.0f}}}},
    {{{{-4.1f, 0.9f}, {-3.6f, 0.9f}, {-3.5f, 1.0f}, {-4.1f, 1.0f}}},
     {{{-3.9f, 0.9f}, {-3.7f, 0.9f}, {-3.4f, 1.0f}, {-3.8f, 1.0f}}}},
    {{{{-7.1f, 0.0f}, {-6.5f, 0.3f}, {-6.2f, 1.0f}, {-6.8f, 1.0f}}},
     {{{-6.6f, 0.2f}, {-6.1f, 0.0f}, {-6.3f, 1.0f}, {-7.0f, 1.0f}}}},
}};

// ACE: 85TH SENTAI, Y. WAKAMATSU (1943), Nanking [31][32]: Army dark green over bare metal in long,
// nearly joined wavy lines, about 65%, on the body's sides and top, the cowl, the fin and rudder
// and the wings' tops. It's laid whole, the metal between the lines as slivers over it. The
// tailplanes are left in grey-green primer, the undersides in bare metal, and the black panel
// stays. A red band right round the rear body, y -4.4 to -5.5, edged white 0.15 u each side
// (position est.); yellow leading edges. The tail mark is left off. Spinner red.
void ki44_ace(std::vector<Block>& m) {
    ki44_edges(m);
    for (Block& b : m) {
        const A6m2Span k = a6m2_span(b);
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        if (wing || b.spinner) {
            continue;
        }
        const bool tailplane = b.part == Part::Tail && std::abs(uk_looks::centre_of(b).x) > 0.5f;
        if (b.colour == kSilver && tailplane) {
            b.colour = kJpArmyGreyGreen;
        } else if ((b.colour == kSilver && k.high > 0.0f && k.wide > 0.7f) ||
                   (b.part == Part::Tail && !tailplane)) {
            b.colour = kArmyDarkGreen; // the body but its lower corners, the fin and the rudder
        }
    }
    // The rear body's metal underside.
    for (const auto& [front, back, line0, line1] :
         {std::array{-0.41f, -6.0f, -1.2f, -0.7f}, std::array{-6.0f, -10.02f, -0.7f, -0.3f}}) {
        const Section a = section_at(-6.0f, ki44_ring(-6.0f).s, -0.41f, ki44_ring(-0.42f).s,
                                     std::max(front, -6.0f));
        const Section b = ki44_ring(back).s;
        m.push_back(
            paint(taper_y(front, a.half + 0.02f, a.bottom - 0.02f, line0, back, b.half + 0.02f,
                          b.bottom - 0.02f, line1, kSilverHub, Part::Tail)));
    }
    // The wings' tops, over the ailerons' fabric behind them too.
    auto tops = kKi44Wing;
    for (WingStation& s : tops) {
        s.back -= 0.03f;
    }
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kKi44Wing.size(); ++i) {
            const float in = kKi44Wing[i].x;
            const float out = kKi44Wing[i + 1].x;
            a6m2_top(m, side, tops, {{{in, -99.0f}, {out, -99.0f}, {out, 99.0f}, {in, 99.0f}}},
                     kKi44Green, kArmyDarkGreen, wing_part(side));
        }
    }
    for (const A6m2Dab& d : kKi44WingSlivers) {
        a6m2_on_top(m, kKi44Wing, a6m2_corners(d), kKi44Sliver, kSilverHub, wing_part(d.a));
    }
    // The body's, each kept on the length of it that the pair's port one is on.
    const auto length = [](float y) {
        constexpr std::array<float, 8> kJoints{9.23f, 7.13f,  5.47f, 3.85f,
                                               2.67f, -0.41f, -6.0f, -10.02f};
        std::size_t i = 0;
        while (i + 2 < kJoints.size() && y < kJoints[i + 1]) {
            ++i;
        }
        return std::array{kJoints[i + 1], kJoints[i] - 0.001f};
    };
    const auto part_at = [](float y) {
        return y > 5.47f ? Part::Engine : y > -0.41f ? Part::Fuselage : Part::Tail;
    };
    for (const A6m2DabPair& pair : kKi44SideSlivers) {
        const auto cut = [ends = length(pair.port.a)](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[0] = std::clamp(p[0], ends[0], ends[1]);
                const Ki44Ring r = ki44_ring(p[0]);
                p[1] = std::clamp(p[1], r.s.bottom + r.cut, r.s.top - r.cut);
            }
            return q;
        };
        a6m2_sides(
            m, [](float y, float /*z*/) { return ki44_ring(y).s.half; }, cut(pair.port),
            cut(pair.starboard), kA6m2Coat, kSilverHub, part_at(pair.port.a));
    }
    for (const A6m2DabPair& pair : kKi44CornerSlivers) {
        const auto cut = [ends = length(pair.port.a)](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[0] = std::clamp(p[0], ends[0], ends[1]);
                const Ki44Ring r = ki44_ring(p[0]);
                p[1] = r.s.top - r.cut * (1.0f - std::clamp(p[1], 0.0f, 1.0f));
            }
            return q;
        };
        a6m2_sides(
            m,
            [](float y, float z) {
                const Ki44Ring r = ki44_ring(y);
                return r.s.half - (z - (r.s.top - r.cut));
            },
            cut(pair.port), cut(pair.starboard), kA6m2Coat, kSilverHub, part_at(pair.port.a));
    }
    for (const Ki45Saddle& s : kKi44TopSlivers) {
        ki45_saddle(
            m, s,
            [](float y) {
                const Section k = ki44_ring(y).s;
                return std::array<A6m2Point, 2>{{{k.half, k.top - 0.6f}, {k.half, k.top}}};
            },
            0.0f, kSilverHub, Part::Tail, Part::Fuselage);
    }
    for (const A6m2DabPair& pair : kKi44FinSlivers) {
        const auto cut = [](const A6m2Dab& d) {
            A6m2Quad q = a6m2_corners(d);
            for (A6m2Point& p : q) {
                p[0] = std::clamp(p[0], -11.23f, -7.46f);
                const float y = p[0];
                const float high = y > -9.68f    ? std::lerp(0.99f, 3.04f, (-7.46f - y) / 2.22f)
                                   : y > -10.02f ? std::lerp(3.04f, 3.17f, (-9.68f - y) / 0.34f)
                                   : y > -10.71f ? std::lerp(3.17f, 2.79f, (-10.02f - y) / 0.69f)
                                                 : std::lerp(2.79f, 1.45f, (-10.71f - y) / 0.52f);
                p[1] = std::clamp(p[1], 0.35f, high);
            }
            return q;
        };
        a6m2_sides(
            m, [](float /*y*/, float /*z*/) { return 0.2f; }, cut(pair.port), cut(pair.starboard),
            kA6m2Coat, kSilverHub, Part::Tail);
    }
    ki44_band(m, -4.25f, -5.65f, kA6m2Mark, kWhite);
    ki44_band(m, -4.4f, -5.5f, kA6m2Mark + 0.015f, kRed);
    paint_spinner(m, kRed);
}

// TOUR COMPLETE: 246TH SENTAI, OSAKA (1944), the 3rd Chutai at Taisho [31][32]: the plain finish
// with the whole fin red (the rudder stays grey-green), the cowl flaps red right round, y 7.15
// to 7.7, under the black panel, a red band round the rear body, y -5.2 to -5.9, and the closed
// undercarriage doors red underneath: the legs' in the wings and the wheels' in the belly. Yellow
// leading edges. The disc badge on the tail is left off. Spinner the 3rd Chutai's yellow.
void ki44_tour(std::vector<Block>& m) {
    constexpr float kProud = 0.03f; // the panel stands 0.04 u
    ki44_edges(m);
    for (Block& b : m) {
        if (b.colour == kSilver && b.part == Part::Tail && a6m2_span(b).high > 2.0f) {
            b.colour = kRed;
        }
    }
    const auto flaps = [](float y) {
        Ki44Ring r = ki44_ring(y);
        r.s = {r.s.half + kProud, r.s.bottom - kProud, r.s.top + kProud};
        return r;
    };
    std::vector<Block> ring;
    ki44_round(ring, 7.15f, flaps(7.15f), 7.7f, flaps(7.7f), kRed, Part::Engine);
    for (const Block& b : ring) {
        m.push_back(paint(b));
    }
    ki44_band(m, -5.2f, -5.9f, kA6m2Mark, kRed);
    // The doors: a leg's under each wing, and the two wheels' under the body, side by side.
    const auto under = [](float x, float y) {
        const float bottom = a6m2_station(kKi44Wing, x).bottom;
        return PlanPoint{x, y, bottom - kProud, bottom};
    };
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(paint(plan_block(
            side, {{under(0.95f, 5.5f), under(3.9f, 5.6f), under(3.9f, 6.3f), under(0.95f, 6.45f)}},
            kRed, wing_part(side))));
    }
    const Ki44Ring a = ki44_ring(5.6f);
    const Ki44Ring b = ki44_ring(6.95f);
    m.push_back(
        paint(taper_y(5.6f, a.s.half - a.cut, a.s.bottom - kProud, a.s.bottom, 6.95f,
                      b.s.half - b.cut, b.s.bottom - kProud, b.s.bottom, kRed, Part::Engine)));
    paint_spinner(m, kBandYellow);
}

// The Ace: white-bordered discs on the body and the wings' tops, plain under them. The Tour: as
// plain.
std::optional<insignia::InsigniaSet> ki44_insignia(bool ace) {
    using insignia::Sides;
    using insignia::Surface;
    if (!ace) {
        return std::nullopt;
    }
    return insignia::InsigniaSet{
        {insignia::bordered_hinomaru(2.75f, 3.13f),
         Surface::WingTop,
         Sides::Both,
         {8.0f, 4.75f, -0.45f}},
        {insignia::hinomaru(2.75f), Surface::WingUnder, Sides::Both, {8.0f, 4.75f, -1.05f}},
        {insignia::bordered_hinomaru(2.15f, 2.53f),
         Surface::Side,
         Sides::Both,
         {0.83f, -2.8f, 0.0f}}};
}

// ---- Ki61 ----

// Paint helpers for this plane and the three after it. They take the skin from the model's own
// blocks, so a mark follows the body's tapers and the wings' panels and is split where they are.

using de_looks::lk_body;
using uk_looks::centre_of;
using us_looks::area_of;
using us_looks::clip_to;
using us_looks::Poly;

constexpr float kKi61Coat = 0.03f; // a coat's stand off the skin
constexpr float kKi61Mark = 0.05f; // a band's, over the camouflage's patches
constexpr float kKi61Over = 0.06f; // a coat's on a wing, over the control surfaces' own
constexpr float kKi61Strip = 0.5f; // the yellow leading edges' depth

// A length of a body between two sections, as bevel() builds it: at y0 it's lo0 wide (to each side)
// at its bottom b0 and hi0 at its top t0, and so at y1.
struct Ki61Length {
    float y0, lo0, hi0, b0, t0;
    float y1, lo1, hi1, b1, t1;
    Part part;

    // How far out its side is at (y, z), its bottom and its top at y.
    [[nodiscard]] float half(float y, float z) const {
        const float f = (y - y0) / (y1 - y0);
        const float b = bottom(y);
        const float up = std::clamp((z - b) / (top(y) - b), 0.0f, 1.0f);
        const float lo = lo0 + (lo1 - lo0) * f;
        return lo + (hi0 + (hi1 - hi0) * f - lo) * up;
    }
    [[nodiscard]] float bottom(float y) const { return b0 + (b1 - b0) * (y - y0) / (y1 - y0); }
    [[nodiscard]] float top(float y) const { return t0 + (t1 - t0) * (y - y0) / (y1 - y0); }
};

// The body's lengths in these colours (never the glass, the dark parts or a thin coat).
std::vector<Ki61Length> ki61_body(const std::vector<Block>& m,
                                  std::initializer_list<Rgb8> colours) {
    std::vector<Ki61Length> out;
    for (const Block& b : m) {
        const auto& c = b.corners;
        if (lk_body(b) && c[4].z - c[0].z > 0.1f &&
            std::find(colours.begin(), colours.end(), b.colour) != colours.end()) {
            out.push_back({c[0].y, c[1].x, c[5].x, c[0].z, c[4].z, c[3].y, c[2].x, c[6].x, c[3].z,
                           c[7].z, b.part});
        }
    }
    return out;
}

// Paints a convex outline (y, z) on both sides of a body, cut to its lengths; where the outline
// runs past the top or the belly, the paint goes over it.
void ki61_sides(std::vector<Block>& m, const std::vector<Ki61Length>& body, const Poly& outline,
                Rgb8 colour, float proud = kKi61Coat) {
    for (const Ki61Length& l : body) {
        const Poly p = clip_to(outline, {{l.y0, l.b0}, {l.y1, l.b1}, {l.y1, l.t1}, {l.y0, l.t0}});
        for (std::size_t i = 1; i + 1 < p.size(); i += 2) {
            const std::array<std::size_t, 4> at{0, i, i + 1, std::min(i + 2, p.size() - 1)};
            if (std::abs(area_of({p[at[0]], p[at[1]], p[at[2]], p[at[3]]})) < 0.004f) {
                continue; // a sliver, far under a pixel
            }
            Block k;
            for (std::size_t j = 0; j < 4; ++j) {
                const auto [y, z] = p[at[j]];
                const float w = l.half(y, z) + proud;
                const float to = z > l.top(y) - 1e-3f      ? z + proud
                                 : z < l.bottom(y) + 1e-3f ? z - proud
                                                           : z;
                k.corners[j] = {-w, y, to};
                k.corners[j + 4] = {w, y, to};
            }
            k.colour = colour;
            k.part = l.part;
            m.push_back(paint(k));
        }
    }
}

// A band right round a body from y `front` back to `back`.
void ki61_band(std::vector<Block>& m, const std::vector<Ki61Length>& body, float front, float back,
               Rgb8 colour, float proud = kKi61Mark) {
    ki61_sides(m, body, us_looks::rect(back, front, -4.0f, 4.0f), colour, proud);
}

// A panel of a wing or a tailplane, from station a out to b on `side`.
struct Ki61Panel {
    float side;
    WingStation a;
    WingStation b;
    Part part;
};

// The wings' panels in `colour`, or the tailplane's.
std::vector<Ki61Panel> ki61_panels(const std::vector<Block>& m, Rgb8 colour, bool tail) {
    std::vector<Ki61Panel> out;
    for (const Block& b : m) {
        const auto& c = b.corners;
        const bool wing = b.part == Part::LeftWing || b.part == Part::RightWing;
        if (b.detail || !(b.colour == colour) || (tail ? b.part != Part::Tail : !wing) ||
            c[0].x * c[1].x < 0.01f || std::abs(c[1].x - c[0].x) < 0.1f) {
            continue;
        }
        out.push_back({c[0].x < 0.0f ? -1.0f : 1.0f,
                       {std::abs(c[0].x), c[0].y, c[3].y, c[0].z, c[4].z},
                       {std::abs(c[1].x), c[1].y, c[2].y, c[1].z, c[5].z},
                       b.part});
    }
    return out;
}

// The section `x` out on a panel.
WingStation ki61_at(const Ki61Panel& p, float x) {
    return station_between(p.a, p.b, (x - p.a.x) / (p.b.x - p.a.x));
}

// The yellow identification strips: along both wings' leading edges from x `in` out to `out`, 0.5 u
// deep, each piece wrapped round the edge from the top to the underside.
void ki61_leading_edges(std::vector<Block>& m, const std::vector<Ki61Panel>& wings, float in,
                        float out) {
    const auto at = [](const WingStation& s, bool front) {
        return PlanPoint{s.x, front ? s.front + 0.02f : s.front - kKi61Strip,
                         s.bottom - kKi61Over - 0.01f, s.top + kKi61Coat};
    };
    for (const Ki61Panel& p : wings) {
        const float x0 = std::max(in, p.a.x);
        const float x1 = std::min(out, p.b.x);
        if (x1 - x0 > 0.05f) {
            const WingStation a = ki61_at(p, x0);
            const WingStation b = ki61_at(p, x1);
            m.push_back(
                paint(plan_block(p.side, {{at(a, false), at(b, false), at(b, true), at(a, true)}},
                                 kOrangeYellow, p.part)));
        }
    }
}

// A patch of a mottle: its middle (y, z on a body's sides; on a wing x out and its share of the
// chord from the trailing edge), how long and wide it is, and how it's turned, in degrees.
struct Ki61Patch {
    float a;
    float b;
    float length;
    float width;
    float turn;
};

// Its outline round (a, b): four-cornered and uneven.
Poly ki61_outline(float a, float b, const Ki61Patch& p) {
    constexpr std::array<std::array<float, 2>, 4> kShape{
        {{-1.0f, -0.8f}, {0.85f, -1.0f}, {1.0f, 0.75f}, {-0.75f, 1.0f}}};
    const float t = p.turn * 0.0174533f; // in radians
    Poly out;
    for (const auto& [u, v] : kShape) {
        const float l = 0.5f * p.length * u;
        const float w = 0.5f * p.width * v;
        out.push_back(
            {a + l * std::cos(t) - w * std::sin(t), b + l * std::sin(t) + w * std::cos(t)});
    }
    return out;
}

// A mottle on both sides of a body, its first patch `lift` over a coat's height and each after it
// `step` more: patches that cross then never lie at the same height.
template <std::size_t N>
void ki61_mottle_sides(std::vector<Block>& m, const std::vector<Ki61Length>& body,
                       const std::array<Ki61Patch, N>& patches, Rgb8 colour, float lift = 0.0f,
                       float step = 0.0f) {
    for (const Ki61Patch& p : patches) {
        ki61_sides(m, body, ki61_outline(p.a, p.b, p), colour, kKi61Coat + lift);
        lift += step;
    }
}

// A mottle on the wings' or the tailplane's tops, clear of the front `edge` u of the chord; the
// left's patches lie the other way round along the chord, so the two sides aren't mirrored.
// `lift` and `step` as on a body.
template <std::size_t N>
void ki61_mottle_tops(std::vector<Block>& m, const std::vector<Ki61Panel>& panels,
                      const std::array<Ki61Patch, N>& patches, Rgb8 colour, float edge,
                      float lift = 0.0f, float step = 0.0f) {
    for (const Ki61Patch& patch : patches) {
        for (const float side : {-1.0f, 1.0f}) {
            // Its middle's y, by the panel it's on.
            Poly outline;
            for (const Ki61Panel& p : panels) {
                if (p.side == side && patch.a >= p.a.x && patch.a <= p.b.x) {
                    const WingStation s = ki61_at(p, patch.a);
                    const float share = side < 0.0f ? 1.0f - patch.b : patch.b;
                    Ki61Patch turned = patch;
                    turned.turn *= side;
                    outline =
                        ki61_outline(patch.a, s.back + share * (s.front - edge - s.back), turned);
                }
            }
            for (const Ki61Panel& p : panels) {
                if (p.side != side || outline.empty()) {
                    continue;
                }
                const Poly q = clip_to(outline, {{p.a.x, p.a.back},
                                                 {p.b.x, p.b.back},
                                                 {p.b.x, p.b.front - edge},
                                                 {p.a.x, p.a.front - edge}});
                for (std::size_t i = 1; i + 1 < q.size(); i += 2) {
                    const std::array<std::size_t, 4> at{0, i, i + 1, std::min(i + 2, q.size() - 1)};
                    if (std::abs(area_of({q[at[0]], q[at[1]], q[at[2]], q[at[3]]})) < 0.05f) {
                        continue; // a sliver, far under a pixel
                    }
                    std::array<PlanPoint, 4> k;
                    for (std::size_t j = 0; j < 4; ++j) {
                        const auto [x, y] = q[at[j]];
                        const float top = ki61_at(p, x).top;
                        k[j] = {x, y, top, top + kKi61Over + lift};
                    }
                    m.push_back(paint(plan_block(side, k, colour, p.part)));
                }
            }
        }
        lift += step;
    }
}

// The plain set's places with other marks on them.
insignia::InsigniaSet ki61_marks(ModelId id, const insignia::Mark& body, const insignia::Mark& top,
                                 const insignia::Mark& under) {
    insignia::InsigniaSet s = insignia::plain_insignia(id);
    for (insignia::Insignia& i : s) {
        i.mark = i.on == insignia::Surface::Side      ? body
                 : i.on == insignia::Surface::WingTop ? top
                                                      : under;
    }
    return s;
}

// Plain: bare metal with grey-green control surfaces, a black anti-glare panel and a dark brown
// spinner.

// The bare metal that shows through the field-sprayed green: thicker on the nose, hardly any on the
// rear body and tail.
constexpr std::array<Ki61Patch, 12> kKi61WingGaps{{{2.0f, 0.82f, 1.3f, 0.8f, 20.0f},
                                                   {2.4f, 0.3f, 1.4f, 0.7f, 75.0f},
                                                   {3.5f, 0.58f, 1.2f, 0.8f, -35.0f},
                                                   {3.9f, 0.1f, 1.3f, 0.7f, 10.0f},
                                                   {5.6f, 0.42f, 1.4f, 0.8f, 65.0f},
                                                   {6.4f, 0.75f, 1.1f, 0.8f, -50.0f},
                                                   {6.7f, 0.12f, 1.4f, 0.7f, -10.0f},
                                                   {7.6f, 0.5f, 1.3f, 0.7f, 80.0f},
                                                   {7.9f, 0.94f, 1.2f, 0.7f, 0.0f},
                                                   {11.5f, 0.2f, 1.3f, 0.8f, 25.0f},
                                                   {12.0f, 0.85f, 1.2f, 0.7f, -20.0f},
                                                   {13.8f, 0.5f, 1.2f, 0.7f, 70.0f}}};
constexpr std::array<Ki61Patch, 1> kKi61TailGaps{{{2.1f, 0.45f, 1.3f, 0.7f, 30.0f}}};
constexpr std::array<Ki61Patch, 11> kKi61BodyGaps{{{8.85f, 0.15f, 1.2f, 0.6f, 10.0f},
                                                   {7.3f, 0.5f, 1.3f, 0.6f, -15.0f},
                                                   {6.6f, 1.35f, 1.3f, 0.5f, 5.0f},
                                                   {6.2f, -0.2f, 0.9f, 0.6f, 60.0f},
                                                   {4.8f, 0.5f, 1.3f, 0.7f, 25.0f},
                                                   {2.8f, 0.2f, 1.2f, 0.7f, -30.0f},
                                                   {0.6f, 0.35f, 0.9f, 0.7f, 80.0f},
                                                   {-2.5f, 1.8f, 1.2f, 0.6f, -10.0f},
                                                   {-2.3f, -0.1f, 0.8f, 0.6f, 60.0f},
                                                   {-4.8f, 1.6f, 1.3f, 0.5f, 10.0f},
                                                   {-6.8f, 0.4f, 1.2f, 0.6f, -20.0f}}};

// ACE: 68th Sentai, New Britain, 1943 (US National Archives photos of no. 263): Army dark green
// sprayed roughly over the bare metal of the tops and sides, its undersides and radiator left bare;
// a wide white band behind the cockpit, edged red; a thin one behind the disc; the yellow leading
// edges. The anti-glare panel as plain. Spinner propeller brown.
void ki61_ace(std::vector<Block>& m) {
    for (Block& b : m) {
        if ((b.colour == kSilver && centre_of(b).z > -1.2f) || b.colour == kJpArmyGreyGreen) {
            b.colour = kArmyDarkGreen; // but not the radiator under the belly
        }
    }
    const auto body = ki61_body(m, {kArmyDarkGreen});
    const auto wings = ki61_panels(m, kArmyDarkGreen, false);
    const auto tail = ki61_panels(m, kArmyDarkGreen, true);
    // The bare undersides: the belly up to a line low on the sides, and plates under the wings and
    // the tailplane, stopping short of their edges as every underside's do.
    ki61_sides(m, body, {{9.6f, -0.7f}, {-7.6f, -0.45f}, {-7.6f, -4.0f}, {9.6f, -4.0f}}, kSilver);
    for (const auto& panels : {wings, tail}) {
        for (const Ki61Panel& p : panels) {
            if (p.b.x - p.a.x < 0.8f) {
                continue; // the wing's last half u, its rounded tip
            }
            const bool last = std::none_of(panels.begin(), panels.end(), [&p](const Ki61Panel& q) {
                return q.a.x > p.a.x && q.b.x - q.a.x >= 0.8f;
            });
            const auto at = [](const WingStation& s, bool front) {
                return PlanPoint{s.x, front ? s.front - kUnderInset : s.back + kUnderInset,
                                 s.bottom - kKi61Over, s.bottom};
            };
            const WingStation o = last ? ki61_at(p, p.b.x - kUnderInset) : p.b;
            m.push_back(paint(
                plan_block(p.side, {{at(p.a, false), at(o, false), at(o, true), at(p.a, true)}},
                           kSilver, p.part)));
        }
    }
    ki61_mottle_tops(m, wings, kKi61WingGaps, kSilver, kKi61Strip);
    ki61_mottle_tops(m, tail, kKi61TailGaps, kSilver, 0.1f);
    ki61_mottle_sides(m, body, kKi61BodyGaps, kSilver);
    ki61_band(m, body, 0.05f, -1.65f, kRed, 0.04f);
    ki61_band(m, body, -0.1f, -1.5f, kWhite);
    ki61_band(m, body, -5.6f, -5.95f, kWhite);
    ki61_leading_edges(m, wings, 1.3f, 5.5f);
    paint_spinner(m, kJpPropBrown);
}

// TOUR COMPLETE: the 18th Rensei Hikotai, an operational training unit, Java, winter 1944-45 (FAOW
// 17, p. 81): Army dark green over the whole aircraft, with no anti-glare panel; a white band round
// the rear body; the yellow leading edges. Spinner propeller brown.
void ki61_tour(std::vector<Block>& m) {
    for (const Rgb8 c : {kSilver, kJpArmyGreyGreen, kJpBlack}) {
        recolour(m, c, kArmyDarkGreen);
    }
    ki61_band(m, ki61_body(m, {kArmyDarkGreen}), -5.6f, -6.2f, kWhite);
    ki61_leading_edges(m, ki61_panels(m, kArmyDarkGreen, false), 1.3f, 5.5f);
    paint_spinner(m, kJpPropBrown);
}

// Both, on painted aircraft: the plain places, the body's and the wing tops' discs with the 75 mm
// white border, the undersides' without.
std::optional<insignia::InsigniaSet> ki61_insignia(bool /*ace*/) {
    return ki61_marks(ModelId::Ki61, insignia::bordered_hinomaru(1.9f, 2.28f),
                      insignia::bordered_hinomaru(2.3f, 2.68f), insignia::hinomaru(2.3f));
}

// ---- A6M5 ----

// Plain: the Navy's dark green over grey, a black cowling and a bare metal spinner.

// The yellow leading edges the late Zeros wore, x 1.6 out to 7 (the wing's first joint).
void a6m5_leading_edges(std::vector<Block>& m) {
    ki61_leading_edges(m, ki61_panels(m, kJpNavyGreen, false), 1.6f, 7.0f);
}

// ACE: 203rd Kokutai, Lt. Cdr. Kiyokuma Okajima, Kasanohara, summer 1945 (Lifelike 48-064 no. 4):
// the plain green over grey; three yellow slashes round the rear body behind the disc, tops
// forward; the yellow leading edges. Spinner the plain Navy green.
void a6m5_ace(std::vector<Block>& m) {
    const auto body = ki61_body(m, {kJpNavyGreen, kJpNavyGrey});
    for (const float top : {-2.35f, -3.25f, -4.15f}) {
        // Each 0.5 u wide, from z 1.2 down to -1.3 1.1 u further back, run on past both.
        constexpr float kLean = 1.1f / 2.5f;
        constexpr float kHigh = 0.8f;
        constexpr float kLow = 0.4f;
        const float up = top + kHigh * kLean;
        const float down = top - 1.1f - kLow * kLean;
        ki61_sides(m, body,
                   {{up - 0.5f, 1.2f + kHigh},
                    {up, 1.2f + kHigh},
                    {down, -1.3f - kLow},
                    {down - 0.5f, -1.3f - kLow}},
                   kBandYellow, kKi61Mark);
    }
    a6m5_leading_edges(m);
    paint_spinner(m, kJpNavyGreen);
}

// TOUR COMPLETE: 352nd Kokutai, Omura, March 1945, aircraft 352-177 (Lifelike 48-066 no. 3): the
// plain green over grey; two level white bands across the fin and rudder; the yellow leading edges.
// Spinner the plain Navy green.
void a6m5_tour(std::vector<Block>& m) {
    const auto fin = [&m](const Poly& p) { us_looks::fin_skin(m, p, 0.2f + kKi61Coat, kWhite); };
    // The fin's and rudder's outline: back and front at z, below their step at z 2.8 and above it.
    const auto low = [](float z) {
        return std::array<float, 2>{-10.86f + 0.55f * (z - 0.5f) / 2.3f,
                                    -6.15f - 1.33f * (z - 0.95f) / 1.85f};
    };
    const auto high = [](float z) {
        return std::array<float, 2>{-10.31f + 0.32f * (z - 2.8f) / 0.85f,
                                    -7.48f - 0.68f * (z - 2.8f) / 0.85f};
    };
    const auto band = [&fin](const auto& at, float z0, float z1) {
        fin({{at(z0)[0], z0}, {at(z0)[1], z0}, {at(z1)[1], z1}, {at(z1)[0], z1}});
    };
    band(low, 1.1f, 1.7f);
    band(low, 2.5f, 2.8f);
    band(high, 2.8f, 3.1f);
    a6m5_leading_edges(m);
    paint_spinner(m, kJpNavyGreen);
}

// Ace: the plain places with no white borders anywhere (the body's as the sheet draws it, the wing
// tops' est. from it). Tour Complete: the plain set.
std::optional<insignia::InsigniaSet> a6m5_insignia(bool ace) {
    if (!ace) {
        return std::nullopt;
    }
    return ki61_marks(ModelId::A6M5, insignia::hinomaru(2.02f), insignia::hinomaru(2.95f),
                      insignia::hinomaru(2.95f));
}

// ---- Ki84 ----

// Plain: the Army's olive brown over a warm grey, a dark green spinner.

constexpr Rgb8 kKi84MottleBrown{98, 78, 58}; // the Ace's brown (est.)

// The 22nd Sentai's mottle, on dark green: long patches of brown and of the bare metal, most of
// them run together in bent streaks, some out over the wings' edges. On a wing the inner ones keep
// clear of its yellow strip.
constexpr std::array<Ki61Patch, 5> kKi84InnerBrown{{{2.76f, 0.91f, 1.96f, 1.05f, 61.0f},
                                                    {3.10f, 0.55f, 2.40f, 1.12f, -25.0f},
                                                    {3.35f, 0.36f, 2.40f, 1.12f, -10.0f},
                                                    {2.99f, 0.10f, 2.09f, 1.10f, 74.0f},
                                                    {7.00f, 0.77f, 1.78f, 1.12f, 79.0f}}};
constexpr std::array<Ki61Patch, 3> kKi84OuterBrown{{{8.42f, 0.70f, 2.40f, 1.12f, 84.0f},
                                                    {11.58f, 0.19f, 2.33f, 1.12f, 14.0f},
                                                    {10.00f, 0.94f, 2.30f, 1.00f, -4.0f}}};
constexpr std::array<Ki61Patch, 4> kKi84InnerMetal{{{4.60f, 0.83f, 2.40f, 1.12f, -8.0f},
                                                    {5.75f, 0.64f, 2.40f, 1.12f, -25.0f},
                                                    {5.29f, 0.15f, 2.40f, 1.12f, 10.0f},
                                                    {6.44f, 0.22f, 2.37f, 1.12f, 27.0f}}};
constexpr std::array<Ki61Patch, 2> kKi84OuterMetal{
    {{8.66f, 0.16f, 1.91f, 1.12f, 14.0f}, {12.93f, 0.66f, 2.28f, 1.12f, -72.0f}}};
constexpr std::array<Ki61Patch, 1> kKi84TailBrown{{{1.80f, 0.38f, 2.40f, 1.12f, 35.0f}}};
constexpr std::array<Ki61Patch, 2> kKi84TailMetal{
    {{3.00f, 0.75f, 2.20f, 1.05f, -5.0f}, {3.51f, 0.38f, 2.09f, 1.10f, -13.0f}}};
constexpr std::array<Ki61Patch, 5> kKi84BodyBrown{{{7.28f, 0.75f, 2.00f, 1.10f, -32.0f},
                                                   {3.40f, 0.35f, 2.30f, 1.12f, -17.0f},
                                                   {2.30f, 1.30f, 2.20f, 1.00f, 15.0f},
                                                   {-4.50f, 0.70f, 2.40f, 1.12f, -35.0f},
                                                   {-7.94f, 0.79f, 2.34f, 1.00f, -8.0f}}};
constexpr std::array<Ki61Patch, 4> kKi84BodyMetal{{{9.27f, 0.71f, 1.70f, 1.12f, 54.0f},
                                                   {5.01f, 0.82f, 2.16f, 1.12f, 52.0f},
                                                   {0.20f, 0.74f, 2.06f, 1.12f, 58.0f},
                                                   {-5.61f, 0.23f, 2.20f, 1.00f, 27.0f}}};
// Along the spine, seen from above: (x, y).
constexpr std::array<Ki61Patch, 3> kKi84SpineBrown{{{0.25f, 9.35f, 1.90f, 1.12f, 50.0f},
                                                    {-0.10f, 5.00f, 2.30f, 1.05f, -40.0f},
                                                    {0.05f, -2.90f, 2.40f, 0.90f, 75.0f}}};
constexpr std::array<Ki61Patch, 2> kKi84SpineMetal{
    {{-0.10f, 7.25f, 2.40f, 1.12f, -48.0f}, {0.00f, -5.10f, 2.40f, 0.85f, 103.0f}}};
// Inside the fin's and the rudder's outlines, which are one blade.
constexpr std::array<Ki61Patch, 2> kKi84FinBrown{
    {{-9.50f, 2.35f, 2.20f, 1.05f, 58.0f}, {-11.60f, 2.60f, 2.10f, 1.00f, 85.0f}}};
constexpr std::array<Ki61Patch, 2> kKi84FinMetal{
    {{-10.55f, 2.90f, 2.10f, 1.00f, 65.0f}, {-11.30f, 1.10f, 2.00f, 0.95f, 15.0f}}};

// Where patches cross, the metal's lie over the brown's, and each over the one before it.
constexpr float kKi84Lift = 0.02f;
constexpr float kKi84Step = 0.004f;

// A streak on the body's flat top, its outline (x, y) seen from above, cut to the top.
void ki84_spine(std::vector<Block>& m, const std::vector<Ki61Length>& body, const Poly& outline,
                Rgb8 colour, float proud) {
    for (const Ki61Length& l : body) {
        if (l.t0 < 1.35f) {
            continue; // under the roof
        }
        const Poly p =
            clip_to(outline, {{-l.hi0, l.y0}, {l.hi0, l.y0}, {l.hi1, l.y1}, {-l.hi1, l.y1}});
        for (std::size_t i = 1; i + 1 < p.size(); i += 2) {
            const std::array<std::size_t, 4> at{0, i, i + 1, std::min(i + 2, p.size() - 1)};
            if (std::abs(area_of({p[at[0]], p[at[1]], p[at[2]], p[at[3]]})) < 0.05f) {
                continue; // a sliver, far under a pixel
            }
            std::array<PlanPoint, 4> k;
            for (std::size_t j = 0; j < 4; ++j) {
                const auto [x, y] = p[at[j]];
                k[j] = {x, y, l.top(y) - 0.02f, l.top(y) + proud};
            }
            m.push_back(paint(plan_block(1.0f, k, colour, l.part)));
        }
    }
}

// ACE: 22nd Sentai, Major Jozo Iwahashi, Hankow, August 1944 (US reports: "green and brown in
// madara (mottled) pattern with silver bottom"; the pattern est.): dark green and brown over bare
// metal, bare metal underneath; the yellow leading edges. The tail emblem is left off. Spinner the
// plain dark green.
void ki84_ace(std::vector<Block>& m) {
    recolour(m, kKi84Brown, kArmyDarkGreen);
    recolour(m, kKi84Grey, kSilver);
    const auto body = ki61_body(m, {kArmyDarkGreen});
    // Its sides stop just short of the flat top, so that their patches don't cross it.
    auto sides = body;
    for (Ki61Length& l : sides) {
        if (l.t0 > 1.35f) {
            l.hi0 = l.half(l.y0, l.t0 - 0.05f);
            l.hi1 = l.half(l.y1, l.t1 - 0.05f);
            l.t0 -= 0.05f;
            l.t1 -= 0.05f;
        }
    }
    auto wings = ki61_panels(m, kArmyDarkGreen, false);
    std::erase_if(wings, [](const Ki61Panel& p) { return p.b.x < 2.0f; }); // the roots, inboard
    const auto tail = ki61_panels(m, kArmyDarkGreen, true);
    ki61_mottle_tops(m, wings, kKi84InnerBrown, kKi84MottleBrown, kKi61Strip, 0.0f, kKi84Step);
    ki61_mottle_tops(m, wings, kKi84OuterBrown, kKi84MottleBrown, 0.0f, 0.0f, kKi84Step);
    ki61_mottle_tops(m, wings, kKi84InnerMetal, kSilver, kKi61Strip, kKi84Lift, kKi84Step);
    ki61_mottle_tops(m, wings, kKi84OuterMetal, kSilver, 0.0f, kKi84Lift, kKi84Step);
    ki61_mottle_tops(m, tail, kKi84TailBrown, kKi84MottleBrown, 0.0f, 0.0f, kKi84Step);
    ki61_mottle_tops(m, tail, kKi84TailMetal, kSilver, 0.0f, kKi84Lift, kKi84Step);
    ki61_mottle_sides(m, sides, kKi84BodyBrown, kKi84MottleBrown, 0.0f, kKi84Step);
    ki61_mottle_sides(m, sides, kKi84BodyMetal, kSilver, kKi84Lift, kKi84Step);
    for (const Ki61Patch& p : kKi84SpineBrown) {
        ki84_spine(m, body, ki61_outline(p.a, p.b, p), kKi84MottleBrown, kKi61Coat);
    }
    for (const Ki61Patch& p : kKi84SpineMetal) {
        ki84_spine(m, body, ki61_outline(p.a, p.b, p), kSilver, kKi61Coat);
    }
    for (const Ki61Patch& p : kKi84FinBrown) {
        us_looks::fin_skin(m, ki61_outline(p.a, p.b, p), 0.2f + kKi61Coat, kKi84MottleBrown);
    }
    for (const Ki61Patch& p : kKi84FinMetal) {
        us_looks::fin_skin(m, ki61_outline(p.a, p.b, p), 0.2f + kKi61Coat + kKi84Lift, kSilver);
    }
    ki61_leading_edges(m, wings, 1.9f, 7.0f);
}

// TOUR COMPLETE: 1st Sentai, 3rd Chutai, the Philippines, the turn of 1944-45 (Aeromaster 48-623):
// the plain olive brown over grey; yellow on the whole rudder, along the fin's front edge and top,
// and in a sweep down the rear body from a point behind the disc; the yellow leading edges. The
// badge in the disc is left off. Spinner yellow.
void ki84_tour(std::vector<Block>& m) {
    const auto body = ki61_body(m, {kKi84Brown, kKi84Grey});
    for (Block& b : m) {
        // The rudder's three pieces, behind its hinge, and the round top over it and the fin.
        const auto& c = b.corners;
        const bool blade = b.part == Part::Tail && std::abs(c[0].x - c[3].x) < 1e-3f &&
                           std::abs(c[0].x + c[4].x) < 1e-3f;
        if (blade && b.colour == kKi84Brown &&
            (centre_of(b).y < -10.85f || centre_of(b).z > 3.75f)) {
            b.colour = kBandYellow;
        }
    }
    // The strip along the fin's front edge, 0.7 u wide, and under its top.
    us_looks::fin_skin(m, {{-8.89f, 1.57f}, {-8.02f, 1.65f}, {-9.6f, 3.74f}, {-10.48f, 3.74f}},
                       0.2f + kKi61Coat, kBandYellow);
    us_looks::fin_skin(m, {{-10.85f, 3.5f}, {-10.3f, 3.5f}, {-10.48f, 3.74f}, {-10.85f, 3.74f}},
                       0.2f + kKi61Coat, kBandYellow);
    // The sweep: its upper edge level with the shoulder, its lower one reaching the belly at the
    // rudder's hinge.
    ki61_sides(m, body, {{-3.3f, 1.2f}, {-10.85f, 1.8f}, {-10.85f, 0.0f}}, kBandYellow, kKi61Mark);
    ki61_leading_edges(m, ki61_panels(m, kKi84Brown, false), 1.9f, 7.0f);
    paint_spinner(m, kBandYellow);
}

// Both the plain set: bordered on the body and the wing tops, plain underneath.
std::optional<insignia::InsigniaSet> ki84_insignia(bool /*ace*/) {
    return std::nullopt;
}

// ---- N1K2 ----

// Plain: the Navy's dark green over bare metal, the spinner green too.

// ACE: 343rd Kokutai, Lt. Naoshi Kanno, Matsuyama and Kanoya, spring 1945 (the wartime photo of
// 343-15; Yellowhammer 48-029 for the yellow): the plain paint; two yellow slashes round the body,
// tops forward, the second passing under the disc's front edge; the yellow leading edges out to x
// 8.4. Spinner the plain dark green.
void n1k2_ace(std::vector<Block>& m) {
    const auto body = ki61_body(m, {kJpNavyGreen, kSilver});
    for (const float top : {-1.2f, -2.15f}) {
        // Each 0.6 u wide at z 2.0 and 0.65 at -1.5, 2.05 u further back, run on past both.
        const auto front = [top](float z) { return top - 2.05f * (2.0f - z) / 3.5f; };
        const auto back = [top](float z) { return top - 0.6f - 2.1f * (2.0f - z) / 3.5f; };
        ki61_sides(
            m, body,
            {{back(2.4f), 2.4f}, {front(2.4f), 2.4f}, {front(-1.9f), -1.9f}, {back(-1.9f), -1.9f}},
            kBandYellow, kKi61Mark);
    }
    ki61_leading_edges(m, ki61_panels(m, kJpNavyGreen, false), 1.7f, 8.4f);
}

// TOUR COMPLETE: an N1K2-J prototype on trials, early 1944 (Francillon, p. 326): the Navy's
// orange-yellow for experimental aircraft over the whole aircraft, with a black anti-glare panel on
// the cowling's and the nose's top. Spinner orange-yellow (est.).
void n1k2_tour(std::vector<Block>& m) {
    recolour(m, kJpNavyGreen, kOrangeYellow);
    recolour(m, kSilver, kOrangeYellow);
    // The panel, 0.9 u to each side from y 10.1 back to the windscreen at 4.5: over the cowling's
    // flat top and down its cut-off corners as far as it reaches.
    struct Top {
        float y, half, flat, hi, top;
    };
    constexpr std::array<Top, 5> kTops{{{10.1f, 1.28f, 0.62f, 0.65f, 1.48f},
                                        {9.7f, 1.54f, 0.73f, 0.75f, 1.68f},
                                        {8.0f, 1.68f, 0.8f, 0.85f, 2.0f},
                                        {6.0f, 1.69f, 1.69f, 1.2f, 2.12f},
                                        {4.5f, 1.69f, 1.69f, 1.2f, 2.18f}}};
    constexpr float kWide = 0.9f;
    for (std::size_t i = 0; i + 1 < kTops.size(); ++i) {
        const Top& a = kTops[i + 1];
        const Top& b = kTops[i];
        const auto low = [](const Top& t) {
            const float down = std::max(0.0f, (kWide - t.flat) / (t.half - t.flat + 1e-6f));
            return t.top - down * (t.top - t.hi) - 0.02f;
        };
        m.push_back(paint(bevel(a.y, kWide + kKi61Coat, std::min(a.flat, kWide) + kKi61Coat, low(a),
                                a.top + kKi61Coat, b.y, kWide + kKi61Coat,
                                std::min(b.flat, kWide) + kKi61Coat, low(b), b.top + kKi61Coat,
                                kBlack, i + 2 < kTops.size() ? Part::Engine : Part::Fuselage)));
    }
    paint_spinner(m, kOrangeYellow);
}

// Ace: the plain set (the photo shows the body's border). Tour Complete: the 75 mm white border in
// all six places (est.: the Navy's trainers and test aircraft wore them so).
std::optional<insignia::InsigniaSet> n1k2_insignia(bool ace) {
    if (ace) {
        return std::nullopt;
    }
    return ki61_marks(ModelId::N1K2, insignia::bordered_hinomaru(2.27f, 2.65f),
                      insignia::bordered_hinomaru(2.7f, 3.08f),
                      insignia::bordered_hinomaru(2.7f, 3.08f));
}

// ---- The line ----

struct LineLook {
    PlaneId plane;
    ModelId model;
    void (*ace)(std::vector<Block>&);
    void (*tour)(std::vector<Block>&);
    // The look's insignia; none where it wears the plain look's.
    std::optional<insignia::InsigniaSet> (*marks)(bool ace);
    LookInfo ace_info;
    LookInfo tour_info;
};

constexpr LineLook kLine[] = {
    {PlaneId::A2N3,
     ModelId::A2N,
     a2n_ace,
     a2n_tour,
     a2n_insignia,
     {"KAGA CAMOUFLAGE, CHINA", 1937},
     {"KAGA LEADER, RED BAND", 1937}},
    {PlaneId::Ki10,
     ModelId::Ki10,
     ki10_ace,
     ki10_tour,
     ki10_insignia,
     {"2ND DAITAI, T. KATO", 1938},
     {"YELLOW BANDS, MANCHURIA", 1939}},
    {PlaneId::A5M4,
     ModelId::A5M,
     a5m4_ace,
     a5m4_tour,
     a5m4_insignia,
     {"SORYU BLACK BANDS", 1940},
     {"TRAINER ORANGE", 1944}},
    {PlaneId::Ki27b,
     ModelId::Ki27,
     ki27b_ace,
     ki27b_tour,
     ki27b_insignia,
     {"11TH SENTAI, K. SHIMADA", 1939},
     {"77TH SENTAI CAMOUFLAGE", 1941}},
    {PlaneId::A6M2,
     ModelId::A6M2,
     a6m2_ace,
     a6m2_tour,
     a6m2_insignia,
     {"12TH KOKUTAI, M. SUZUKI", 1941},
     {"JUNYO FIELD CAMOUFLAGE", 1943}},
    {PlaneId::Ki43,
     ModelId::Ki43,
     ki43_ace,
     ki43_tour,
     ki43_insignia,
     {"50TH SENTAI LEADER, BURMA", 1943},
     {"LIGHT BLUE, CAPE GLOUCESTER", 1943}},
    {PlaneId::Ki45,
     ModelId::Ki45,
     ki45_ace,
     ki45_tour,
     ki45_insignia,
     {"4TH SENTAI, OZUKI", 1944},
     {"27TH SENTAI NIGHT BROWN", 1944}},
    {PlaneId::Ki44,
     ModelId::Ki44,
     ki44_ace,
     ki44_tour,
     ki44_insignia,
     {"85TH SENTAI, Y. WAKAMATSU", 1943},
     {"246TH SENTAI, OSAKA", 1944}},
    {PlaneId::Ki61,
     ModelId::Ki61,
     ki61_ace,
     ki61_tour,
     ki61_insignia,
     {"68TH SENTAI, NEW BRITAIN", 1943},
     {"18TH TRAINING UNIT, JAVA", 1944}},
    {PlaneId::A6M5,
     ModelId::A6M5,
     a6m5_ace,
     a6m5_tour,
     a6m5_insignia,
     {"203RD KOKUTAI, K. OKAJIMA", 1945},
     {"352ND KOKUTAI, OMURA", 1945}},
    {PlaneId::Ki84,
     ModelId::Ki84,
     ki84_ace,
     ki84_tour,
     ki84_insignia,
     {"22ND SENTAI, J. IWAHASHI", 1944},
     {"1ST SENTAI YELLOW TAIL", 1945}},
    {PlaneId::N1K2,
     ModelId::N1K2,
     n1k2_ace,
     n1k2_tour,
     n1k2_insignia,
     {"343RD KOKUTAI, N. KANNO", 1945},
     {"PROTOTYPE ORANGE", 1944}},
};

} // namespace jp_looks

bool paint_look_jp(ModelId id, Look look, std::vector<Block>& m) {
    for (const jp_looks::LineLook& l : jp_looks::kLine) {
        if (l.model == id && look != Look::Plain) {
            (look == Look::Ace ? l.ace : l.tour)(m);
            return true;
        }
    }
    return false;
}

std::optional<insignia::InsigniaSet> look_insignia_jp(ModelId id, Look look) {
    for (const jp_looks::LineLook& l : jp_looks::kLine) {
        if (l.model == id && look != Look::Plain) {
            return l.marks(look == Look::Ace);
        }
    }
    return std::nullopt;
}

std::optional<LookInfo> look_info_jp(PlaneId id, Look look) {
    for (const jp_looks::LineLook& l : jp_looks::kLine) {
        if (l.plane == id && look != Look::Plain) {
            return look == Look::Ace ? l.ace_info : l.tour_info;
        }
    }
    return std::nullopt;
}
