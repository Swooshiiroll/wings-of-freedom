// Japan's fighters after the A2N3 (design/japan.md): the Ki-10 to the N1K2-J, each built from its
// reference drawing at exactly 1.3 ft per u (design/planes/<id>.md). Included by core/fighter.cpp
// after the A2N3, so they can use the models' helpers. The colours every one of them shares are
// here; a plane's own go beside its model.

namespace {

// --- shared colours (design/japan.md) ---
constexpr Rgb8 kJpArmyGreyGreen{177, 196, 177};
constexpr Rgb8 kJpNavyGreen{70, 77, 68};
constexpr Rgb8 kJpNavyGrey{139, 136, 127};
constexpr Rgb8 kJpPropBrown{79, 58, 53};

} // namespace

// ==== Kawasaki Ki-10-II (`ki10`) ====

// The Kawasaki Ki-10-II of 1937, the Army's Type 95 Model 2 fighter (design/planes/ki10.md), from
// its reference drawing at 1.3 ft per u: a long pointed V-12 nose with an exhaust strip a side, the
// oil cooler's bare ring behind the spinner and a radiator under it, an open cockpit whose headrest
// runs into a slim rear body, a tall rounded fin and rudder, and a long flat upper wing cut out
// over the cockpit, well ahead of a smaller lower one that rises 3.5 degrees; both with rounded
// tips and joined by N struts. Bare wheels on V legs. Army grey-green all over; no national
// insignia. 25.3 u across, 19.0 u long, 7.7 u from the wheels to the upper wing's top.
std::vector<Block> ki10_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kJpArmyGreyGreen;
    // The spinner, the oil cooler's ring and the pointed nose over it.
    m.push_back(taper_y(8.8f, 0.62f, -0.62f, 0.62f, 9.53f, 0.15f, -0.15f, 0.15f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(8.29f, 0.93f, -0.86f, 0.62f, 8.8f, 0.62f, -0.62f, 0.62f, kSilver, Part::Engine));
    m.push_back(
        taper_y(7.95f, 1.08f, -0.87f, 1.66f, 8.8f, 0.62f, -0.62f, 0.66f, kBody, Part::Engine));
    // The cowl, its underside sweeping up to the nose; its narrower top; the radiator under it and
    // the shutters over its face.
    m.push_back(
        taper_y(5.05f, 1.08f, -1.38f, 1.35f, 7.95f, 1.08f, -0.87f, 1.35f, kBody, Part::Engine));
    m.push_back(box(-0.8f, 0.8f, 5.05f, 7.95f, 1.35f, 1.73f, kBody, Part::Engine));
    m.push_back(
        taper_y(5.25f, 0.9f, -1.97f, -0.9f, 7.48f, 0.9f, -1.8f, -0.9f, kBody, Part::Engine));
    m.push_back(
        taper_y(7.48f, 0.9f, -1.8f, -0.9f, 8.07f, 0.85f, -0.95f, -0.8f, kDark, Part::Engine));
    // The fuselage, the deck rising to the windscreen, the cockpit's sides and its dark well, and
    // the telescopic sight over the deck.
    m.push_back(
        taper_y(-0.1f, 0.98f, -1.3f, 1.35f, 5.05f, 1.08f, -1.45f, 1.35f, kBody, Part::Fuselage));
    m.push_back(
        taper_y(1.95f, 0.8f, 1.35f, 1.87f, 5.05f, 0.8f, 1.35f, 1.73f, kBody, Part::Fuselage));
    m.push_back(box(-0.85f, 0.85f, -0.1f, 1.95f, 1.35f, 1.7f, kBody, Part::Fuselage));
    m.push_back(paint(box(-0.55f, 0.55f, 0.0f, 1.3f, 1.7f, 1.75f, kDark, Part::Fuselage)));
    m.push_back(paint(box(-0.08f, 0.08f, 1.9f, 2.86f, 1.93f, 2.07f, kDark, Part::Fuselage)));
    // The rear body, its top the headrest, and the tail cone.
    m.push_back(
        taper_y(-5.85f, 0.58f, -0.63f, 1.34f, -0.1f, 0.98f, -1.3f, 1.84f, kBody, Part::Tail));
    m.push_back(
        taper_y(-8.2f, 0.12f, -0.4f, 1.0f, -5.85f, 0.58f, -0.63f, 1.34f, kBody, Part::Tail));
    // The windscreen and the pilot's head.
    m.push_back(profile(0.5f, {{{0.75f, 1.7f}, {1.95f, 1.7f}, {1.95f, 1.87f}, {1.34f, 2.5f}}},
                        kGlass, Part::Cockpit));
    m.push_back(box(-0.42f, 0.42f, 0.15f, 0.8f, 1.45f, 2.4f, kLeather, Part::Cockpit));
    // The fin, the rounded rudder in three pieces down to the tail's end, and the skid.
    m.push_back(profile(0.2f, {{{-8.02f, 1.0f}, {-5.9f, 1.32f}, {-7.45f, 3.22f}, {-7.72f, 3.4f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.2f, {{{-9.22f, 2.4f}, {-7.82f, 2.4f}, {-7.69f, 3.35f}, {-8.45f, 3.42f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.2f, {{{-9.5f, 0.85f}, {-8.03f, 0.85f}, {-7.82f, 2.4f}, {-9.22f, 2.4f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.2f, {{{-8.9f, -0.15f}, {-8.2f, -0.4f}, {-8.03f, 0.85f}, {-9.5f, 0.85f}}},
                        kBody, Part::Tail));
    m.push_back(lean(0.0f, -6.6f, -0.58f, 0.0f, -8.2f, -0.92f, 0.12f, 0.12f, kDark, Part::Tail));
    // The wings, kBiplaneUpper and kBiplaneLower thick about the traced mid-surfaces: the upper
    // flat at z 3.08, the lower from -1.36 at the body to -0.79 at the tip. The tailplane.
    constexpr std::array<WingStation, 6> kUpper{{{0.0f, 2.4f, 5.84f, 2.68f, 3.48f},
                                                 {1.1f, 2.1f, 5.84f, 2.68f, 3.48f},
                                                 {2.1f, 1.8f, 5.84f, 2.68f, 3.48f},
                                                 {11.0f, 2.37f, 5.84f, 2.68f, 3.48f},
                                                 {12.05f, 3.06f, 5.66f, 2.68f, 3.48f},
                                                 {12.644f, 4.2f, 5.2f, 2.88f, 3.28f}}};
    constexpr std::array<WingStation, 5> kLower{{{0.95f, 0.74f, 3.89f, -1.716f, -1.016f},
                                                 {2.4f, 0.74f, 3.89f, -1.627f, -0.927f},
                                                 {9.05f, 1.33f, 3.89f, -1.22f, -0.52f},
                                                 {9.85f, 1.88f, 3.77f, -1.171f, -0.471f},
                                                 {10.335f, 2.75f, 3.35f, -0.967f, -0.617f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.15f, -8.23f, -5.62f, 0.47f, 0.79f},
                                                     {3.2f, -7.85f, -6.21f, 0.47f, 0.79f},
                                                     {4.22f, -7.25f, -6.75f, 0.47f, 0.79f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kUpper.size(); ++i) {
            m.push_back(plain_panel(side, kUpper[i], kUpper[i + 1], kBody, wing));
        }
        for (std::size_t i = 0; i + 1 < kLower.size(); ++i) {
            m.push_back(plain_panel(side, kLower[i], kLower[i + 1], kBody, wing));
        }
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kBody, Part::Tail));
        }
        // The exhaust strip and the gun's trough on the cowl.
        m.push_back(
            paint(side_box(side, 1.08f, 1.16f, 4.75f, 7.9f, 1.05f, 1.34f, kDark, Part::Engine)));
        m.push_back(
            paint(side_box(side, 0.33f, 0.55f, 5.8f, 7.4f, 1.7f, 1.76f, kDark, Part::Engine)));
        // The N strut's two legs and the diagonal between them, leaning out from the lower wing to
        // the upper; the cabane's three struts, the same way.
        for (const auto& [foot, head] :
             {std::pair{3.55f, 5.28f}, std::pair{3.25f, 3.8f}, std::pair{2.08f, 3.62f}}) {
            m.push_back(lean(side * 7.0f, foot, -0.65f, side * 8.1f, head, 2.7f, 0.15f, 0.15f,
                             kBody, wing));
        }
        m.push_back(lean(side * 0.92f, 4.25f, 1.72f, side * 1.35f, 5.3f, 2.7f, 0.15f, 0.15f, kBody,
                         Part::Fuselage));
        m.push_back(lean(side * 0.92f, 4.35f, 1.72f, side * 1.35f, 3.95f, 2.7f, 0.15f, 0.15f, kBody,
                         Part::Fuselage));
        m.push_back(lean(side * 0.92f, 2.52f, 1.48f, side * 1.35f, 3.4f, 2.7f, 0.15f, 0.15f, kBody,
                         Part::Fuselage));
        // The gear: the main leg, the strut behind it, the braces that meet on the middle line, and
        // the wheel with its disc.
        m.push_back(lean(side * 1.02f, 4.85f, -1.45f, side * 2.05f, 5.1f, -3.25f, 0.15f, 0.2f,
                         kBody, Part::Fuselage));
        m.push_back(lean(side * 1.02f, 3.4f, -1.5f, side * 1.95f, 4.75f, -2.8f, 0.12f, 0.12f, kBody,
                         Part::Fuselage));
        m.push_back(
            lean(side * 0.7f, 5.1f, -1.9f, 0.0f, 5.1f, -2.8f, 0.12f, 0.12f, kBody, Part::Fuselage));
        m.push_back(
            lean(0.0f, 5.1f, -2.8f, side * 2.0f, 5.1f, -3.3f, 0.12f, 0.12f, kBody, Part::Fuselage));
        m.push_back(
            side_box(side, 2.12f, 2.62f, 4.33f, 6.01f, -4.22f, -2.54f, kDark, Part::Fuselage));
        m.push_back(paint(
            side_box(side, 2.62f, 2.66f, 4.62f, 5.72f, -3.93f, -2.83f, kBody, Part::Fuselage)));
    }
    return m;
}

// ==== end of ki10 ====

// ==== Mitsubishi A5M4 (`a5m4`) ====

// The Mitsubishi A5M4 of 1938, the Navy's Type 96 No. 4 carrier fighter (design/planes/a5m4.md),
// from its reference drawing at 1.3 ft per u, traced from the Japanese three-view of the type: the
// Kotobuki 41 in a round black cowling with a bare hub, the open cockpit behind a tall windscreen
// and a telescopic sight, the headrest running back as a spine to the fin, the elliptical wing flat
// to the gear and rising from there, and the big teardrop spats. Silver, with the whole tail in the
// Navy's safety red; no belly tank (an upgrade). 27.76 u across, 19.1 u long, 8.1 u from the wheels
// to the rudder's top.
std::vector<Block> a5m4_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kJpSilver;
    constexpr Rgb8 kRed = insignia::kJpRed;
    // The hub, the engine's face, and the cowling with its lip rounded in.
    m.push_back(taper_y(8.77f, 0.38f, -0.38f, 0.38f, 9.55f, 0.14f, -0.14f, 0.14f, kSpinnerColour,
                        Part::Engine));
    m.push_back(box(-0.9f, 0.9f, 8.77f, 8.86f, -0.9f, 0.9f, kEngineFace, Part::Engine));
    round_nose(m, 8.45f, 1.64f, 8.77f, 1.27f, 0.0f, kJpBlack);
    round_nose(m, 6.98f, 1.52f, 8.45f, 1.67f, 0.0f, kJpBlack);
    // The fuselage: behind the cowling to the cockpit, the waist, the rear body, and the tail cone,
    // red from y -5.4 back.
    constexpr Section kFirewall{1.44f, -1.45f, 1.25f}; // y 6.98
    constexpr Section kSeat{1.2f, -1.33f, 1.3f};       // y 2.6
    constexpr Section kWaist{1.0f, -1.11f, 1.13f};     // y -0.6
    constexpr Section kRear{0.6f, -0.76f, 0.66f};      // y -5.4
    constexpr Section kEnd{0.08f, -0.17f, 0.0f};       // y -9.55
    m.push_back(section_taper(2.6f, kSeat, 6.98f, kFirewall, kBody, Part::Fuselage));
    m.push_back(section_taper(-0.6f, kWaist, 2.6f, kSeat, kBody, Part::Fuselage));
    m.push_back(section_taper(-5.4f, kRear, -0.6f, kWaist, kBody, Part::Tail));
    m.push_back(section_taper(-9.55f, kEnd, -5.4f, kRear, kRed, Part::Tail));
    // The gun deck ahead of the cockpit; the headrest and the spine behind it, wider than the real
    // one (half 0.33) so it holds a pixel.
    m.push_back(
        taper_y(4.4f, 0.92f, 1.25f, 1.6f, 6.98f, 0.92f, 1.25f, 1.46f, kBody, Part::Fuselage));
    m.push_back(
        taper_y(2.3f, 0.55f, 1.25f, 2.32f, 2.93f, 0.42f, 1.25f, 1.95f, kBody, Part::Fuselage));
    m.push_back(
        taper_y(-0.6f, 0.45f, 1.05f, 1.87f, 2.3f, 0.55f, 1.2f, 2.32f, kBody, Part::Fuselage));
    m.push_back(taper_y(-4.4f, 0.3f, 0.7f, 1.28f, -0.6f, 0.45f, 1.05f, 1.87f, kBody, Part::Tail));
    // The open cockpit's well, the windscreen, the pilot's head, and the sight through the screen.
    m.push_back(paint(box(-0.7f, 0.7f, 2.95f, 4.1f, 1.24f, 1.29f, kDark, Part::Cockpit)));
    m.push_back(
        taper_y(4.1f, 0.55f, 1.25f, 2.38f, 5.35f, 0.42f, 1.55f, 1.66f, kGlass, Part::Cockpit));
    m.push_back(box(-0.4f, 0.4f, 3.15f, 3.9f, 1.25f, 2.2f, kLeather, Part::Cockpit));
    m.push_back(paint(box(-0.08f, 0.08f, 4.7f, 6.43f, 1.77f, 1.9f, kDark, Part::Fuselage)));
    // The fin on its silver foot, the round rudder in two pieces, both down into the tail cone, and
    // the fixed tailwheel.
    m.push_back(profile(0.2f, {{{-5.8f, 0.55f}, {-4.4f, 0.7f}, {-4.4f, 1.28f}, {-5.8f, 1.6f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.2f, {{{-8.25f, 0.15f}, {-5.8f, 0.5f}, {-5.8f, 1.6f}, {-7.7f, 3.45f}}},
                        kRed, Part::Tail));
    m.push_back(profile(0.19f, {{{-9.39f, 1.9f}, {-7.96f, 1.9f}, {-7.7f, 3.45f}, {-8.6f, 3.27f}}},
                        kRed, Part::Tail));
    m.push_back(profile(0.19f, {{{-9.1f, 0.05f}, {-8.25f, 0.15f}, {-7.96f, 1.9f}, {-9.39f, 1.9f}}},
                        kRed, Part::Tail));
    m.push_back(paint(box(-0.1f, 0.1f, -8.75f, -8.35f, -1.03f, -0.28f, kDark, Part::Tail)));
    // The wing: flat to x 3.5, then its underside rising 8.4 degrees and its top 4.2 to the
    // elliptical tip. The tailplane and its round tip.
    constexpr std::array<WingStation, 5> kWing{{{1.0f, 1.53f, 6.64f, -1.35f, -0.6f},
                                                {3.5f, 1.53f, 6.64f, -1.35f, -0.6f},
                                                {8.6f, 2.2f, 6.35f, -0.63f, -0.15f},
                                                {12.3f, 3.43f, 5.81f, -0.12f, 0.18f},
                                                {13.88f, 4.7f, 5.25f, 0.1f, 0.3f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.1f, -8.5f, -6.08f, -0.26f, 0.04f},
                                                     {3.5f, -8.2f, -6.3f, -0.26f, 0.04f},
                                                     {5.0f, -7.3f, -6.85f, -0.24f, 0.02f}}};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kBody, wing_part(side)));
        }
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kRed, Part::Tail));
        }
        // The fillet behind the wing's root, and the exhaust under the cowling's back edge.
        m.push_back(plan_block(side,
                               {{{1.0f, 0.35f, -1.25f, -0.7f},
                                 {2.0f, 1.5f, -1.25f, -0.7f},
                                 {2.0f, 1.6f, -1.25f, -0.7f},
                                 {1.0f, 1.6f, -1.25f, -0.7f}}},
                               kBody, Part::Fuselage));
        m.push_back(
            paint(side_box(side, 0.85f, 1.15f, 6.75f, 7.45f, -1.52f, -1.1f, kDark, Part::Engine)));
        // The fixed gear: the leg in its fairing, the teardrop spat in two pieces, the wheel.
        m.push_back(
            side_blade(side * 2.95f, side * 3.33f,
                       {{{5.58f, -2.77f}, {6.28f, -2.77f}, {6.28f, -1.35f}, {5.32f, -1.35f}}},
                       kBody, Part::Fuselage));
        m.push_back(side_blade(side * 2.85f, side * 3.43f,
                               {{{5.3f, -2.77f}, {6.75f, -2.8f}, {7.27f, -3.65f}, {6.9f, -4.22f}}},
                               kBody, Part::Fuselage));
        m.push_back(side_blade(side * 2.85f, side * 3.43f,
                               {{{5.3f, -2.77f}, {6.9f, -4.22f}, {5.3f, -4.12f}, {4.12f, -3.4f}}},
                               kBody, Part::Fuselage));
        m.push_back(
            side_blade(side * 2.99f, side * 3.31f,
                       {{{5.45f, -4.12f}, {6.82f, -4.18f}, {6.5f, -4.62f}, {5.75f, -4.62f}}}, kDark,
                       Part::Fuselage));
    }
    return m;
}

// ==== end of a5m4 ====

// ==== Nakajima Ki-27b (`ki27b`) ====

// The Nakajima Ki-27b of 1939, the Army's Type 97 fighter, Otsu (design/planes/ki27b.md), from its
// reference drawing at 1.3 ft per u: a nine-cylinder radial in a round cowling behind a bare hub, a
// slim body, the canopy glass to its point for an all-round view, a low wing with a straight
// leading edge, a trailing edge swept forward to round tips and 7 degrees of dihedral, and the
// fixed gear in big round spats. The Army's grey-green all over; its hinomaru are core/insignia's.
// 28.5 u across, 19.0 u long, 8.1 u from the wheels to the fin top.
std::vector<Block> ki27b_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kJpArmyGreyGreen;
    // The hub, blunt as traced but for its very tip (a finer one vanishes from the sprite seen from
    // the side), the engine's face, the cowling and its rounded lip.
    m.push_back(taper_y(8.54f, 0.3f, -0.3f, 0.3f, 9.5f, 0.28f, -0.28f, 0.28f, kSpinnerColour,
                        Part::Engine));
    m.push_back(box(-0.99f, 0.99f, 8.45f, 8.62f, -0.99f, 0.99f, kEngineFace, Part::Engine));
    round_nose(m, 8.04f, 1.61f, 8.54f, 1.36f, 0.0f, kBody);
    round_nose(m, 6.99f, 1.61f, 8.04f, 1.61f, 0.0f, kBody);
    // The body: the bay behind the cowling, to the windscreen, under the canopy, the rear body and
    // the tail cone.
    constexpr Section kCowlBack{1.52f, -1.61f, 1.6f};   // y 6.99
    constexpr Section kWingFront{1.2f, -1.6f, 1.59f};   // y 5.58
    constexpr Section kScreen{1.1f, -1.56f, 1.36f};     // y 4.0
    constexpr Section kSeat{1.1f, -1.56f, 1.3f};        // y 4.0, under the canopy
    constexpr Section kGlassEnd{0.94f, -1.33f, 1.36f};  // y -1.09
    constexpr Section kRearFront{0.94f, -1.33f, 1.37f}; // y -1.09
    constexpr Section kFinFront{0.58f, -0.91f, 0.97f};  // y -5.06
    constexpr Section kConeEnd{0.1f, -0.25f, 0.83f};    // y -9.35
    m.push_back(section_taper(5.58f, kWingFront, 6.99f, kCowlBack, kBody, Part::Fuselage));
    m.push_back(section_taper(4.0f, kScreen, 5.58f, kWingFront, kBody, Part::Fuselage));
    m.push_back(section_taper(-1.09f, kGlassEnd, 4.0f, kSeat, kBody, Part::Fuselage));
    m.push_back(section_taper(-5.06f, kFinFront, -1.09f, kRearFront, kBody, Part::Tail));
    m.push_back(section_taper(-9.35f, kConeEnd, -5.06f, kFinFront, kBody, Part::Tail));
    // The canopy, all glass: the windscreen, the sliding hood, and the glazing behind it to its
    // point. The telescopic sight through the windscreen.
    m.push_back(
        taper_y(4.36f, 0.55f, 1.3f, 2.33f, 5.05f, 0.45f, 1.4f, 1.6f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(2.43f, 0.55f, 1.28f, 2.29f, 4.36f, 0.55f, 1.28f, 2.35f, kGlass, Part::Cockpit));
    m.push_back(
        taper_y(-1.05f, 0.1f, 1.32f, 1.42f, 2.43f, 0.55f, 1.3f, 2.29f, kGlass, Part::Cockpit));
    m.push_back(paint(box(-0.1f, 0.1f, 4.65f, 5.5f, 1.72f, 1.92f, kDark, Part::Fuselage)));
    // The fin, the round rudder in two pieces, and the tail skid.
    m.push_back(profile(0.2f, {{{-8.1f, 0.83f}, {-5.35f, 0.97f}, {-7.36f, 3.33f}, {-8.1f, 3.78f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.19f, {{{-9.33f, 2.3f}, {-8.1f, 2.3f}, {-8.1f, 3.78f}, {-8.8f, 3.42f}}},
                        kBody, Part::Tail));
    m.push_back(profile(0.19f, {{{-9.5f, 0.83f}, {-8.1f, 0.83f}, {-8.1f, 2.3f}, {-9.33f, 2.3f}}},
                        kBody, Part::Tail));
    m.push_back(lean(0.0f, -8.75f, -0.4f, 0.0f, -9.55f, -0.62f, 0.1f, 0.1f, kDark, Part::Tail));
    // The wing's stations, at its real thickness but for the last two, a little thicker so the tips
    // don't vanish edge-on; the tailplane's.
    constexpr std::array<WingStation, 5> kWing{{{1.0f, 0.84f, 6.22f, -1.47f, -0.65f},
                                                {7.0f, 1.9f, 6.2f, -0.6f, -0.05f},
                                                {12.0f, 2.8f, 6.17f, 0.11f, 0.47f},
                                                {13.4f, 3.47f, 6.05f, 0.29f, 0.59f},
                                                {14.25f, 4.65f, 5.35f, 0.43f, 0.63f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.1f, -9.41f, -7.04f, -0.12f, 0.12f},
                                                     {3.6f, -9.13f, -7.4f, -0.12f, 0.12f},
                                                     {4.98f, -8.55f, -8.05f, -0.12f, 0.12f}}};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kBody, wing_part(side)));
        }
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kBody, Part::Tail));
        }
        // The fillet behind the wing root, and the exhaust under the body.
        m.push_back(plan_block(side,
                               {{{0.9f, -1.09f, -1.42f, -0.95f},
                                 {1.35f, 0.1f, -1.42f, -0.95f},
                                 {1.92f, 1.0f, -1.42f, -0.95f},
                                 {0.9f, 1.0f, -1.42f, -0.95f}}},
                               kBody, Part::Fuselage));
        m.push_back(paint(
            side_box(side, 0.75f, 1.05f, 6.35f, 6.85f, -1.78f, -1.35f, kDark, Part::Fuselage)));
        // The fixed gear: the leg from its fairing under the wing, the spat round the wheel in two
        // pieces, and the wheel under it.
        const auto gear = [&](float in, float out, const Profile& yz, Rgb8 colour) {
            m.push_back(side_blade(side * in, side * out, yz, colour, Part::Fuselage));
        };
        gear(3.42f, 4.08f, {{{4.7f, -0.85f}, {5.35f, -1.5f}, {6.05f, -1.5f}, {6.02f, -0.85f}}},
             kBody);
        m.push_back(
            side_box(side, 3.59f, 3.91f, 5.35f, 6.1f, -2.45f, -1.5f, kBody, Part::Fuselage));
        gear(3.44f, 4.06f, {{{4.65f, -3.25f}, {6.97f, -3.25f}, {6.25f, -2.45f}, {5.3f, -2.45f}}},
             kBody);
        gear(3.44f, 4.06f, {{{5.3f, -3.85f}, {6.8f, -3.93f}, {6.97f, -3.25f}, {4.65f, -3.25f}}},
             kBody);
        gear(3.62f, 3.86f, {{{5.72f, -4.28f}, {6.35f, -4.28f}, {6.65f, -3.85f}, {5.42f, -3.85f}}},
             kDark);
    }
    return m;
}

// ==== end of ki27b ====

// ==== Mitsubishi A6M2 Zero (`a6m2`) ====

namespace {

// The Mitsubishi-built Zeros' factory finish of 1940-42 (design/planes/a6m2.md, Which grey): the
// glossy olive-grey measured on Pearl Harbor wrecks, by its closest standard colour, RAL 7034.
constexpr Rgb8 kZeroOliveGrey{144, 136, 111};

// The A6M2's round cowling from section a at y0 to b at y1, an octagon seen from ahead as
// round_nose's, but as much taller than wide as the real one: the middle band the structure, its
// chamfered top and bottom paint, so the damage wireframe sees one block.
void a6m2_cowl(std::vector<Block>& m, float y0, Section a, float y1, Section b) {
    constexpr float kFlat = 0.414f; // a regular octagon's half-side, as a share of its radius
    const auto low = [](Section s) {
        return (s.bottom + s.top) * 0.5f - (s.top - s.bottom) * 0.5f * kFlat;
    };
    const auto high = [](Section s) {
        return (s.bottom + s.top) * 0.5f + (s.top - s.bottom) * 0.5f * kFlat;
    };
    m.push_back(
        taper_y(y0, a.half, low(a), high(a), y1, b.half, low(b), high(b), kJpBlack, Part::Engine));
    m.push_back(paint(bevel(y0, a.half * kFlat, a.half, a.bottom, low(a), y1, b.half * kFlat,
                            b.half, b.bottom, low(b), kJpBlack, Part::Engine)));
    m.push_back(paint(bevel(y0, a.half, a.half * kFlat, high(a), a.top, y1, b.half, b.half * kFlat,
                            high(b), b.top, kJpBlack, Part::Engine)));
}

// A length of the A6M2's round-topped body from section a at y0 to b at y1: its sides, up to each
// section's top, and over them a shoulder sloping in to half-width `in` at height `crown` (paint,
// so the damage wireframe sees one block).
void a6m2_body(std::vector<Block>& m, float y0, Section a, float in0, float crown0, float y1,
               Section b, float in1, float crown1, Part part) {
    m.push_back(section_taper(y0, a, y1, b, kZeroOliveGrey, part));
    m.push_back(paint(bevel(y0, a.half, in0, a.top, crown0, y1, b.half, in1, b.top, crown1,
                            kZeroOliveGrey, part)));
}

} // namespace

// The Mitsubishi A6M2 Model 21 of late 1940, the Navy's Type 0 carrier fighter, the "Zero" of Pearl
// Harbor (design/planes/a6m2.md), from its reference drawing at 1.3 ft per u, its gear up: a small
// bare spinner, the Sakae's smooth one-piece cowling with its two gun troughs along the top and one
// exhaust pipe low on each side behind it (the A6M5's has separate stubs), the oil cooler under it,
// a round-topped fuselage with a long low canopy, a slim tail running back past the rudder to a
// point, a tall rounded fin, and the 12 m wing, straight-tapered to its long rounded tips (the last
// half metre folds) with 5 degrees of dihedral on the mid-line, the two 20 mm guns' muzzles flush
// in its leading edge. Glossy olive-grey all over with a black cowling, plain (#289), no national
// insignia. 30.3 u across, 22.9 u long, 6.1 u from the oil cooler to the fin top.
std::vector<Block> a6m2_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kZeroOliveGrey;
    // The spinner, the cowling and its rounded lip, and the engine's dark face in it.
    m.push_back(taper_y(10.12f, 0.61f, -0.61f, 0.61f, 11.43f, 0.2f, -0.2f, 0.2f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kCowlBack{1.45f, -1.62f, 1.55f};
    constexpr Section kCowlFront{1.46f, -1.62f, 1.47f};
    constexpr Section kLip{1.17f, -1.26f, 1.17f};
    a6m2_cowl(m, 7.78f, kCowlBack, 9.6f, kCowlFront);
    a6m2_cowl(m, 9.6f, kCowlFront, 10.1f, kLip);
    m.push_back(paint(box(-0.95f, 0.95f, 10.05f, 10.11f, -1.0f, 0.9f, kDark, Part::Engine)));
    // The oil cooler's fairing (the fuselage's: an Engine block there would stretch the engine's
    // hits back under the gun deck, core/hitbox.cpp).
    m.push_back(
        taper_y(6.5f, 0.42f, -1.55f, -1.3f, 8.3f, 0.42f, -1.9f, -1.3f, kBody, Part::Fuselage));
    // The fuselage: the gun deck, its front end behind the cowling round underneath too, where the
    // exhaust pipes run out along it; the body under the canopy, and the long rear body, each with
    // its round top; the tail's body, and the cone running back past the rudder to a point.
    a6m2_body(m, 7.1f, {1.38f, -0.75f, 0.9f}, 0.69f, 1.56f, 7.78f, {1.38f, -0.75f, 0.9f}, 0.66f,
              1.5f, Part::Fuselage);
    m.push_back(paint(bevel(7.1f, 0.75f, 1.38f, -1.48f, -0.75f, 7.78f, 0.75f, 1.38f, -1.47f, -0.75f,
                            kBody, Part::Fuselage)));
    a6m2_body(m, 5.0f, {1.36f, -1.51f, 0.9f}, 0.78f, 1.74f, 7.1f, {1.38f, -1.48f, 0.9f}, 0.69f,
              1.56f, Part::Fuselage);
    a6m2_body(m, -0.45f, {1.24f, -1.42f, 0.95f}, 0.7f, 1.55f, 5.0f, {1.36f, -1.51f, 0.9f}, 0.85f,
              1.33f, Part::Fuselage);
    a6m2_body(m, -5.8f, {0.8f, -1.03f, 0.72f}, 0.42f, 1.15f, -0.45f, {1.24f, -1.42f, 0.95f}, 0.7f,
              1.55f, Part::Tail);
    constexpr Section kTailBack{0.5f, -0.61f, 0.8f};
    m.push_back(section_taper(-9.2f, kTailBack, -5.8f, {0.8f, -1.03f, 1.15f}, kBody, Part::Tail));
    m.push_back(
        section_taper(-11.42f, {0.08f, -0.22f, -0.1f}, -9.2f, kTailBack, kBody, Part::Tail));
    // The windscreen, the hood and the long rear glass, narrower at the top, and the pilot's head.
    m.push_back(bevel(4.55f, 0.82f, 0.38f, 1.33f, 2.54f, 5.95f, 0.6f, 0.4f, 1.33f, 1.72f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(2.55f, 0.82f, 0.38f, 1.33f, 2.47f, 4.55f, 0.82f, 0.38f, 1.33f, 2.54f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.45f, 0.4f, 0.2f, 1.45f, 1.57f, 2.55f, 0.82f, 0.38f, 1.33f, 2.47f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 3.0f, 3.8f, 1.33f, 2.3f, kLeather, Part::Cockpit));
    // The fin and rudder in four steps to their rounded top, and their base, filling the notch
    // between the rudder and the tail cone. The base and the cap reach into the step beside them,
    // so each shows at every heading on its own; they're a hair thinner, so their sides don't
    // share a plane.
    for (const Profile& yz :
         {Profile{{{-10.85f, 0.7f}, {-5.8f, 1.05f}, {-6.74f, 2.0f}, {-10.5f, 2.0f}}},
          Profile{{{-10.5f, 2.0f}, {-6.74f, 2.0f}, {-7.53f, 3.0f}, {-10.2f, 3.0f}}},
          Profile{{{-10.2f, 3.0f}, {-7.53f, 3.0f}, {-8.25f, 3.83f}, {-9.85f, 3.83f}}}}) {
        m.push_back(profile(0.2f, yz, kBody, Part::Tail));
    }
    for (const Profile& yz :
         {Profile{{{-11.42f, -0.1f}, {-9.2f, -0.55f}, {-9.2f, 0.85f}, {-10.85f, 0.75f}}},
          Profile{{{-10.02f, 3.4f}, {-7.87f, 3.4f}, {-8.8f, 4.19f}, {-9.42f, 4.19f}}}}) {
        m.push_back(profile(0.19f, yz, kBody, Part::Tail));
    }
    // The wing: two straight-tapered panels and the long rounded tip in three; the tailplane and
    // its rounded tip.
    constexpr std::array<WingStation, 6> kWing{{{1.2f, 0.68f, 7.12f, -1.42f, -0.42f},
                                                {7.0f, 1.67f, 6.71f, -0.72f, -0.06f},
                                                {13.0f, 2.72f, 6.27f, -0.01f, 0.35f},
                                                {14.1f, 3.15f, 5.95f, 0.12f, 0.41f},
                                                {14.8f, 3.68f, 5.49f, 0.2f, 0.41f},
                                                {15.14f, 4.25f, 4.95f, 0.25f, 0.38f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.3f, -9.08f, -5.32f, 0.14f, 0.6f},
                                                     {5.0f, -8.63f, -6.94f, 0.28f, 0.54f},
                                                     {5.92f, -8.05f, -7.55f, 0.36f, 0.48f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kBody, wing));
        }
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kBody, Part::Tail));
        }
        // The 7.7 mm guns' troughs along the cowling's top, the 20 mm guns' ports, flush in the
        // leading edge, and the exhaust pipe.
        const auto [gun_in, gun_out] = across(side, 0.52f, 0.72f);
        m.push_back(paint(side_profile(
            gun_in, gun_out, {{{7.2f, 1.4f}, {7.78f, 1.4f}, {7.78f, 1.57f}, {7.2f, 1.6f}}}, kDark,
            Part::Fuselage)));
        m.push_back(paint(side_profile(
            gun_in, gun_out, {{{7.78f, 1.4f}, {9.55f, 1.35f}, {9.55f, 1.5f}, {7.78f, 1.57f}}},
            kDark, Part::Engine)));
        m.push_back(paint(side_box(side, 4.78f, 5.02f, 6.8f, 6.92f, -0.8f, -0.56f, kDark, wing)));
        m.push_back(
            paint(side_box(side, 0.85f, 1.15f, 7.35f, 8.05f, -1.5f, -1.2f, kDark, Part::Fuselage)));
    }
    return m;
}

// ==== end of a6m2 ====

// ==== Nakajima Ki-43-I (`ki43`) ====

namespace {

// A Ki-43 aileron's paint on the wing panel between stations a and b, each with the hinge's y
// there: a coat on the top, one underneath and one down the blunt trailing edge. The top and bottom
// ones thin out to the hinge, so no edge catches the light there.
void ki43_aileron(std::vector<Block>& m, float side, const WingStation& a, float hinge_a,
                  const WingStation& b, float hinge_b, Rgb8 colour) {
    constexpr float kHair = 0.01f;
    const Part wing = wing_part(side);
    m.push_back(paint(plan_block(side,
                                 {{{a.x, a.back, a.top, a.top + kCoat},
                                   {b.x, b.back, b.top, b.top + kCoat},
                                   {b.x, hinge_b, b.top, b.top + kHair},
                                   {a.x, hinge_a, a.top, a.top + kHair}}},
                                 colour, wing)));
    m.push_back(paint(plan_block(side,
                                 {{{a.x, a.back, a.bottom - kCoat, a.bottom},
                                   {b.x, b.back, b.bottom - kCoat, b.bottom},
                                   {b.x, hinge_b, b.bottom - kHair, b.bottom},
                                   {a.x, hinge_a, a.bottom - kHair, a.bottom}}},
                                 colour, wing)));
    Block edge;
    edge.corners = {{{side * a.x, a.back, a.bottom},
                     {side * b.x, b.back, b.bottom},
                     {side * b.x, b.back, b.top},
                     {side * a.x, a.back, a.top},
                     {side * a.x, a.back - kCoat, a.bottom},
                     {side * b.x, b.back - kCoat, b.bottom},
                     {side * b.x, b.back - kCoat, b.top},
                     {side * a.x, a.back - kCoat, a.top}}};
    edge.colour = colour;
    edge.part = wing;
    m.push_back(paint(edge));
}

} // namespace

// The Nakajima Ki-43-I Otsu of 1941, the Army's Type 1 fighter, "Hayabusa" (design/planes/ki43.md),
// from its reference drawing at 1.3 ft per u: the Ha-25 radial in a short round cowling with a
// pointed spinner and one deep scoop under its chin, a slim body running back to nothing, the
// telescopic sight through the windscreen of a low glass canopy, the low wing with its dead
// straight leading edge, its trailing edge swept forward to round tips and 4 to 7.5 degrees of
// dihedral, the root fillets, and the tall fin over a tailplane set ahead of the rudder. The wheels
// lie bare under the middle of it, without covers, and the tail wheel is fixed. Natural metal with
// grey-green fabric on the rudder, elevators and ailerons and a black anti-glare panel from the
// cowling's lip to the windscreen (design/japan.md); no national insignia. 28.9 u across, 22.3 u
// long, 5.5 u from the scoop to the fin top.
std::vector<Block> ki43_model() {
    std::vector<Block> m;
    constexpr Rgb8 kMetal = kSilver;
    constexpr Rgb8 kFabric = kJpArmyGreyGreen;
    constexpr float kThrust = 0.05f; // the cowling's middle
    // The spinner, the cowling and its lip with the engine's face in it, and the chin scoop.
    m.push_back(taper_y(9.9f, 0.54f, -0.54f, 0.54f, 11.15f, 0.18f, -0.18f, 0.18f, kSpinnerColour,
                        Part::Engine));
    round_nose(m, 7.65f, 1.5f, 9.45f, 1.5f, kThrust, kMetal);
    round_nose(m, 9.45f, 1.5f, 9.85f, 1.15f, kThrust, kMetal);
    round_nose(m, 9.8f, 1.0f, 9.9f, 1.0f, kThrust, kEngineFace);
    m.push_back(box(-0.42f, 0.42f, 7.75f, 9.6f, -1.74f, -1.0f, kMetal, Part::Engine));
    // The fuselage: behind the cowling, under the canopy, the rear body and the tail cone.
    m.push_back(section_taper(4.9f, {1.24f, -1.52f, 1.7f}, 7.65f, {1.42f, -1.44f, 1.6f}, kMetal,
                              Part::Fuselage));
    m.push_back(section_taper(1.0f, {1.02f, -1.41f, 1.53f}, 4.9f, {1.24f, -1.52f, 1.45f}, kMetal,
                              Part::Fuselage));
    m.push_back(section_taper(-4.0f, {0.64f, -0.98f, 1.12f}, 1.0f, {1.02f, -1.41f, 1.58f}, kMetal,
                              Part::Tail));
    m.push_back(section_taper(-9.6f, {0.26f, -0.47f, 0.68f}, -4.0f, {0.64f, -0.98f, 1.12f}, kMetal,
                              Part::Tail));
    // The black panel: the flat of the cowling's lip and top, and the deck back to the windscreen.
    const auto glare = [&m](float y0, float half0, float top0, float y1, float half1, float top1,
                            Part part) {
        m.push_back(paint(section_taper(y0, {half0, top0, top0 + kBandProud}, y1,
                                        {half1, top1, top1 + kBandProud}, kJpBlack, part)));
    };
    glare(9.45f, 0.62f, 1.55f, 9.85f, 0.476f, 1.2f, Part::Engine);
    glare(7.65f, 0.62f, 1.55f, 9.45f, 0.62f, 1.55f, Part::Engine);
    glare(4.9f, 0.8f, 1.7f, 7.65f, 0.62f, 1.6f, Part::Fuselage);
    // The canopy: the windscreen, the sliding hood and the glass behind it, their sides sloping in
    // to a flat top; the telescope through the windscreen.
    m.push_back(bevel(4.4f, 0.74f, 0.28f, 1.42f, 2.35f, 5.45f, 0.34f, 0.26f, 1.62f, 1.74f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(2.95f, 0.7f, 0.28f, 1.38f, 2.34f, 4.4f, 0.74f, 0.28f, 1.42f, 2.35f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.0f, 0.15f, 0.15f, 1.45f, 1.62f, 2.95f, 0.7f, 0.28f, 1.38f, 2.34f, kGlass,
                      Part::Cockpit));
    m.push_back(paint(box(-0.07f, 0.07f, 4.5f, 5.98f, 1.8f, 1.94f, kDark, Part::Fuselage)));
    // The fin, the rudder in three pieces, and the fixed tail wheel on its leg.
    m.push_back(profile(0.2f, {{{-9.6f, 0.68f}, {-7.2f, 0.8f}, {-8.75f, 3.4f}, {-9.6f, 3.73f}}},
                        kMetal, Part::Tail));
    m.push_back(profile(0.19f, {{{-11.02f, 1.95f}, {-9.6f, 1.95f}, {-9.6f, 3.73f}, {-10.4f, 3.4f}}},
                        kFabric, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-11.14f, 0.55f}, {-9.6f, 0.55f}, {-9.6f, 1.95f}, {-11.02f, 1.95f}}},
                        kFabric, Part::Tail));
    m.push_back(profile(0.19f,
                        {{{-10.88f, -0.24f}, {-9.6f, -0.47f}, {-9.6f, 0.55f}, {-11.14f, 0.55f}}},
                        kFabric, Part::Tail));
    m.push_back(
        paint(lean(0.0f, -7.32f, -0.6f, 0.0f, -7.65f, -1.3f, 0.12f, 0.12f, kDark, Part::Tail)));
    m.push_back(paint(box(-0.08f, 0.08f, -7.88f, -7.52f, -1.5f, -1.14f, kDark, Part::Tail)));
    // The wing, straight from the root to the round tip's start: its joints are the aileron's end
    // and where a badly worn wing tears, 0.62 of its span out. The tailplane, and the elevator
    // behind its hinge.
    constexpr WingStation kRoot{1.0f, 0.64f, 7.13f, -1.5f, -0.45f};
    constexpr WingStation kTipA{12.3f, 3.48f, 7.13f, -0.04f, 0.38f};
    constexpr WingStation kTipB{13.6f, 4.16f, 6.86f, 0.15f, 0.43f};
    const WingStation aileron = station_between(kRoot, kTipA, (5.8f - 1.0f) / 11.3f);
    const WingStation tear = station_between(kRoot, kTipA, (8.95f - 1.0f) / 11.3f);
    const WingStation aileron_tip = station_between(kTipA, kTipB, (13.0f - 12.3f) / 1.3f);
    const std::array<WingStation, 6> wing_stations{
        {kRoot, aileron, tear, kTipA, kTipB, {14.43f, 5.25f, 6.0f, 0.3f, 0.42f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.3f, -9.35f, -7.22f, 0.23f, 0.54f},
                                                     {0.95f, -9.35f, -7.38f, 0.23f, 0.54f},
                                                     {4.76f, -9.35f, -8.3f, 0.23f, 0.54f}}};
    constexpr std::array<WingStation, 3> kElevator{{{0.3f, -9.5f, -9.35f, 0.23f, 0.54f},
                                                    {0.95f, -10.53f, -9.35f, 0.23f, 0.54f},
                                                    {4.76f, -9.8f, -9.35f, 0.23f, 0.54f}}};
    constexpr WingStation kTailTipA{4.76f, -9.8f, -8.3f, 0.23f, 0.54f}; // the round tip, one piece
    constexpr WingStation kTailTipB{5.43f, -9.25f, -8.88f, 0.23f, 0.54f};
    const auto hinge = [](float x) { return 2.77f + (x - 5.8f) * (4.29f - 2.77f) / 7.2f; };
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < wing_stations.size(); ++i) {
            m.push_back(plain_panel(side, wing_stations[i], wing_stations[i + 1], kMetal, wing));
        }
        ki43_aileron(m, side, aileron, hinge(5.8f), tear, hinge(8.95f), kFabric);
        ki43_aileron(m, side, tear, hinge(8.95f), kTipA, hinge(12.3f), kFabric);
        ki43_aileron(m, side, kTipA, hinge(12.3f), aileron_tip, hinge(13.0f), kFabric);
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kMetal, Part::Tail));
            m.push_back(plain_panel(side, kElevator[i], kElevator[i + 1], kFabric, Part::Tail));
        }
        m.push_back(plain_panel(side, kTailTipA, kTailTipB, kMetal, Part::Tail));
        // The leading edge's bulge at the root, over the wheel, and the fillet behind the wing,
        // its underside the body's.
        m.push_back(plan_block(side,
                               {{{1.4f, 6.6f, -1.32f, -0.62f},
                                 {2.15f, 6.6f, -1.32f, -0.62f},
                                 {2.1f, 7.3f, -1.32f, -0.62f},
                                 {1.4f, 7.48f, -1.32f, -0.62f}}},
                               kMetal, wing));
        m.push_back(plan_block(side,
                               {{{0.85f, -1.2f, -1.22f, -0.97f},
                                 {1.3f, 0.2f, -1.34f, -1.09f},
                                 {1.85f, 0.88f, -1.4f, -1.15f},
                                 {0.95f, 0.88f, -1.4f, -1.15f}}},
                               kMetal, Part::Fuselage));
        // The wheel lying bare in the wing's root, in two halves of a hexagon: a coat along the
        // underside there, too thin to leave a stray pixel ahead of the wing.
        const auto tyre = [](float x, float y) {
            const float top = -1.5f + (x - 0.38f) * 0.076f;
            return PlanPoint{x, y, top - 0.09f, top};
        };
        for (const float edge : {6.03f, 7.47f}) {
            m.push_back(paint(plan_block(
                side,
                {{tyre(0.38f, 6.75f), tyre(1.82f, 6.75f), tyre(1.46f, edge), tyre(0.74f, edge)}},
                kDark, Part::Fuselage)));
        }
        // The guns' troughs in the top of the cowling, running out over its lip: coats on the
        // black panel, too thin to stand up over the nose. The exhaust.
        for (const auto& [y0, z0, y1, z1] :
             {std::array{8.5f, 1.55f, 9.45f, 1.55f}, std::array{9.45f, 1.55f, 9.7f, 1.33f}}) {
            Block trough =
                taper_y(y0, 0.11f, z0, z0 + 0.08f, y1, 0.11f, z1, z1 + 0.08f, kDark, Part::Engine);
            for (Vec3& c : trough.corners) {
                c.x += side * 0.55f;
            }
            m.push_back(paint(trough));
        }
        m.push_back(
            paint(side_box(side, 1.3f, 1.56f, 7.1f, 7.6f, -0.17f, 0.33f, kDark, Part::Fuselage)));
    }
    return m;
}

// ==== end of ki43 ====

// ==== Nakajima Ki-44-II (`ki44`) ====

namespace {

constexpr Rgb8 kKi44Glare{65, 65, 64}; // the black anti-glare panel ahead of the windscreen
constexpr float kKi44Coat = 0.04f;     // how far its paint stands proud of the metal

// A section of the round nose and the body behind it: a fuselage section with its four corners cut
// by `cut` u, so seen from ahead it's an octagon.
struct Ki44Ring {
    Section s;
    float cut = 0.0f;
};

// The body between two such sections: the straight sides are the structure, the chamfered top and
// bottom paint, as round_nose's, so the damage wireframe sees one block.
void ki44_round(std::vector<Block>& m, float y0, const Ki44Ring& a, float y1, const Ki44Ring& b,
                Rgb8 colour, Part part) {
    const Section& p = a.s;
    const Section& q = b.s;
    m.push_back(taper_y(y0, p.half, p.bottom + a.cut, p.top - a.cut, y1, q.half, q.bottom + b.cut,
                        q.top - b.cut, colour, part));
    m.push_back(paint(bevel(y0, p.half - a.cut, p.half, p.bottom, p.bottom + a.cut, y1,
                            q.half - b.cut, q.half, q.bottom, q.bottom + b.cut, colour, part)));
    m.push_back(paint(bevel(y0, p.half, p.half - a.cut, p.top - a.cut, p.top, y1, q.half,
                            q.half - b.cut, q.top - b.cut, q.top, colour, part)));
}

// The anti-glare panel on the top of that body, `wide0` u to either side at y0 and `wide1` at y1:
// down the chamfers as far as it reaches, a hair proud.
void ki44_glare(std::vector<Block>& m, float y0, const Ki44Ring& a, float wide0, float y1,
                const Ki44Ring& b, float wide1, Part part) {
    const float flat0 = a.s.half - a.cut;
    const float flat1 = b.s.half - b.cut;
    m.push_back(paint(bevel(y0, wide0 + kKi44Coat, std::min(flat0, wide0) + kKi44Coat,
                            a.s.top - std::max(0.0f, wide0 - flat0) - 0.02f, a.s.top + kKi44Coat,
                            y1, wide1 + kKi44Coat, std::min(flat1, wide1) + kKi44Coat,
                            b.s.top - std::max(0.0f, wide1 - flat1) - 0.02f, b.s.top + kKi44Coat,
                            kKi44Glare, part)));
}

// A fabric control surface along a panel's trailing edge from station a to b, hinged at y `hinge0`
// and `hinge1`: grey-green paint round the panel's rear, top, bottom and edge. It ends at the
// panel's own stations at its rear, so a badly worn wing tears both alike (core/raster.cpp).
Block ki44_fabric(float side, const WingStation& a, float hinge0, const WingStation& b,
                  float hinge1, Part part) {
    const auto at = [](const WingStation& s, float y) {
        return PlanPoint{s.x, y, s.bottom - kKi44Coat, s.top + kKi44Coat};
    };
    return paint(plan_block(
        side, {{at(a, a.back - 0.02f), at(b, b.back - 0.02f), at(b, hinge1), at(a, hinge0)}},
        kJpArmyGreyGreen, part));
}

} // namespace

// The Nakajima Ki-44-II Ko Shoki, the Army's Type 2 single-seat fighter of 1942
// (design/planes/ki44.md), from its reference drawing at 1.3 ft per u: a big round cowling over the
// two-row Ha-109 with the oil cooler under it, a body that narrows from the cowl all the way to a
// slim tail, a small low wing well forward, swept out at its roots and rising 5.1 degrees, with a
// 12.7 mm barrel standing out of each side, the hood close behind the wing's middle, and a tall
// rounded fin and rudder set behind the tailplane. Natural metal with grey-green fabric ailerons,
// elevators and rudder, a black anti-glare panel and the Army's dark brown spinner; no national
// insignia here (core/insignia). Its gear is up. 23.9 u across, 22.5 u long, 5.3 u from the oil
// cooler to the fin top.
std::vector<Block> ki44_model() {
    std::vector<Block> m;
    constexpr Rgb8 kMetal = kSilver;
    // The spinner, the cowling's lip, the cowling, and the dark engine in its opening; the bay
    // behind it and the oil cooler under both. The cowl is a regular octagon, and its corners fill
    // out on the way back to the cockpit.
    constexpr Ki44Ring kOpening{{1.2f, -1.06f, 1.17f}, 0.7f};
    constexpr Ki44Ring kLip{{1.57f, -1.53f, 1.54f}, 0.92f};
    constexpr Ki44Ring kCowl{{1.73f, -1.78f, 1.76f}, 1.01f};
    constexpr Ki44Ring kBay{{1.72f, -1.83f, 1.72f}, 1.0f};
    constexpr Ki44Ring kFirewall{{1.62f, -1.95f, 1.8f}, 0.75f};
    constexpr Ki44Ring kScreen{{1.446f, -1.921f, 1.83f}, 0.52f};
    constexpr Ki44Ring kSeat{{1.32f, -1.9f, 1.62f}, 0.35f};
    constexpr Ki44Ring kWaist{{0.97f, -1.6f, 1.54f}, 0.05f};
    m.push_back(taper_y(9.8f, 0.66f, -0.66f, 0.66f, 11.23f, 0.12f, -0.12f, 0.12f, kSpinnerColour,
                        Part::Engine));
    ki44_round(m, 9.23f, kLip, 9.8f, kOpening, kMetal, Part::Engine);
    ki44_round(m, 7.13f, kCowl, 9.23f, kLip, kMetal, Part::Engine);
    std::vector<Block> face;
    constexpr Ki44Ring kFace{{0.98f, -0.98f, 0.98f}, 0.57f};
    ki44_round(face, 9.8f, kFace, 9.86f, kFace, kDark, Part::Engine);
    for (const Block& b : face) {
        m.push_back(paint(b));
    }
    ki44_round(m, 5.47f, kFirewall, 7.13f, kBay, kMetal, Part::Engine);
    m.push_back(box(-0.32f, 0.32f, 7.0f, 7.95f, -2.14f, -1.6f, kMetal, Part::Engine));
    m.push_back(
        taper_y(7.95f, 0.32f, -2.14f, -1.6f, 8.3f, 0.32f, -1.9f, -1.6f, kMetal, Part::Engine));
    // The body back to behind the cockpit, the rear body and the tail cone.
    ki44_round(m, 3.85f, kScreen, 5.47f, kFirewall, kMetal, Part::Fuselage);
    ki44_round(m, 2.67f, kSeat, 3.85f, kScreen, kMetal, Part::Fuselage);
    ki44_round(m, -0.41f, kWaist, 2.67f, kSeat, kMetal, Part::Fuselage);
    constexpr Section kRear{0.64f, -1.02f, 1.13f};
    m.push_back(section_taper(-6.0f, kRear, -0.41f, kWaist.s, kMetal, Part::Tail));
    m.push_back(section_taper(-10.02f, {0.28f, -0.44f, 0.23f}, -6.0f, kRear, kMetal, Part::Tail));
    // The anti-glare panel from the windscreen to the lip.
    ki44_glare(m, 3.85f, kScreen, 1.0f, 5.47f, kFirewall, 1.0f, Part::Fuselage);
    ki44_glare(m, 5.47f, kFirewall, 1.0f, 7.13f, kBay, 1.0f, Part::Engine);
    ki44_glare(m, 7.13f, kCowl, 1.0f, 9.23f, kLip, 1.0f, Part::Engine);
    // (Ending just inside the lip's front face, or the two ends speckle seen from ahead.)
    ki44_glare(m, 9.23f, kLip, 1.0f, 9.78f, kOpening, 0.8f, Part::Engine);
    // The sloping windscreen with the telescopic sight through it, the hood, the glazing down to
    // the spine behind it, and the pilot's head.
    m.push_back(bevel(2.67f, 0.62f, 0.3f, 1.6f, 2.55f, 3.85f, 0.5f, 0.5f, 1.8f, 1.85f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.09f, 0.6f, 0.3f, 1.56f, 2.5f, 2.67f, 0.62f, 0.3f, 1.6f, 2.55f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.1f, 0.48f, 0.25f, 1.54f, 2.15f, 1.09f, 0.6f, 0.3f, 1.56f, 2.5f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-1.04f, 0.15f, 0.15f, 1.5f, 1.6f, 0.1f, 0.48f, 0.25f, 1.54f, 2.15f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.32f, 0.32f, 1.45f, 2.15f, 1.56f, 2.3f, kLeather, Part::Cockpit));
    m.push_back(paint(box(-0.12f, 0.12f, 2.9f, 4.2f, 1.95f, 2.15f, kDark, Part::Cockpit)));
    // The fin and its rounded top, metal; the rudder and its rounded trailing edge, grey-green.
    m.push_back(profile(0.2f, {{{-9.68f, 0.1f}, {-7.46f, 0.6f}, {-7.46f, 0.99f}, {-9.68f, 3.04f}}},
                        kMetal, Part::Tail));
    m.push_back(profile(0.2f,
                        {{{-10.02f, 0.1f}, {-9.68f, 0.1f}, {-9.68f, 3.04f}, {-10.02f, 3.17f}}},
                        kMetal, Part::Tail));
    m.push_back(
        profile(0.2f, {{{-10.71f, -0.35f}, {-10.02f, -0.44f}, {-10.02f, 3.17f}, {-10.71f, 2.79f}}},
                kJpArmyGreyGreen, Part::Tail));
    m.push_back(profile(0.2f,
                        {{{-11.23f, 0.1f}, {-10.71f, -0.35f}, {-10.71f, 2.79f}, {-11.23f, 1.45f}}},
                        kJpArmyGreyGreen, Part::Tail));
    // The wing about its traced middle, thicker than the real one towards the tip so it shows edge
    // on: inner and outer panels and the rounded tip in two; and the tailplane the same way.
    constexpr std::array<WingStation, 5> kWing{{{0.85f, 1.48f, 6.62f, -1.81f, -0.96f},
                                                {5.15f, 2.24f, 6.52f, -1.34f, -0.68f},
                                                {10.1f, 3.42f, 6.32f, -0.84f, -0.29f},
                                                {11.3f, 3.93f, 6.0f, -0.67f, -0.21f},
                                                {11.93f, 4.6f, 5.45f, -0.52f, -0.2f}}};
    constexpr std::array<WingStation, 4> kTailplane{{{0.4f, -8.72f, -5.9f, 0.0f, 0.32f},
                                                     {3.34f, -8.33f, -6.76f, 0.0f, 0.32f},
                                                     {4.05f, -8.12f, -6.96f, 0.0f, 0.32f},
                                                     {4.42f, -7.72f, -7.28f, 0.04f, 0.28f}}};
    // The swept-out root ahead of the leading edge, and the fillet behind the trailing one.
    constexpr WingStation kRootIn{1.5f, 6.55f, 7.42f, -1.6f, -1.0f};
    constexpr WingStation kRootOut{3.4f, 6.55f, 6.62f, -1.4f, -0.95f};
    constexpr WingStation kFilletIn{0.95f, -0.35f, 1.75f, -1.6f, -1.25f};
    constexpr WingStation kFilletOut{1.8f, 1.55f, 1.75f, -1.6f, -1.25f};
    // The aileron ends inside the tip's first piece.
    const WingStation aileron_end = station_between(kWing[2], kWing[3], 1.0f / 1.2f);
    const WingStation elevator_root = station_between(kTailplane[0], kTailplane[1], 0.05f);
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kMetal, wing));
        }
        m.push_back(plain_panel(side, kRootIn, kRootOut, kMetal, wing));
        m.push_back(plain_panel(side, kFilletIn, kFilletOut, kMetal, wing));
        m.push_back(ki44_fabric(side, kWing[1], 3.28f, kWing[2], 4.045f, wing));
        m.push_back(ki44_fabric(side, kWing[2], 4.045f, aileron_end, 4.2f, wing));
        // The 12.7 mm gun's barrel, and the exhaust behind the cowl.
        m.push_back(paint(side_box(side, 4.43f, 4.63f, 6.4f, 7.18f, -1.16f, -0.96f, kDark, wing)));
        m.push_back(
            paint(side_box(side, 1.55f, 1.8f, 6.65f, 7.15f, -0.65f, -0.15f, kDark, Part::Engine)));
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kMetal, Part::Tail));
        }
        m.push_back(ki44_fabric(side, elevator_root, -7.9f, kTailplane[1], -7.9f, Part::Tail));
        m.push_back(ki44_fabric(side, kTailplane[1], -7.9f, kTailplane[2], -7.9f, Part::Tail));
    }
    return m;
}

// ==== end of ki44 ====

// ==== Kawasaki Ki-45 KAI (`ki45`) ====

namespace {

// A stretch of the Ki-45's oval body from section a at y0 to b at y1: a keel narrowing to its
// underside, a straight waist (the structure, so the damage wireframe sees one block) and shoulders
// leaning in to its top. The shares are the traced front view's.
void ki45_body(std::vector<Block>& m, float y0, Section a, float y1, Section b, Part part) {
    constexpr float kKeel = 0.27f; // the keel's and shoulders' shares of the height
    constexpr float kShoulder = 0.76f;
    constexpr float kUnder = 0.45f; // the underside's and top's shares of the width
    constexpr float kTop = 0.8f;
    m.push_back(taper_y(y0, a.half, up(a, kKeel), up(a, kShoulder), y1, b.half, up(b, kKeel),
                        up(b, kShoulder), kJpArmyGreyGreen, part));
    m.push_back(
        paint(bevel(y0, a.half * kUnder, a.half, a.bottom, up(a, kKeel), y1, b.half * kUnder,
                    b.half, b.bottom, up(b, kKeel), kJpArmyGreyGreen, part)));
    m.push_back(paint(bevel(y0, a.half, a.half * kTop, up(a, kShoulder), a.top, y1, b.half,
                            b.half * kTop, up(b, kShoulder), b.top, kJpArmyGreyGreen, part)));
}

// A round piece of the Ki-45's engine on `side` (round_nose, for an engine out on a wing).
void ki45_round(std::vector<Block>& m, float side, float at, float y0, float r0, float y1, float r1,
                float z, Rgb8 colour, bool detail) {
    std::vector<Block> ring;
    round_nose(ring, y0, r0, y1, r1, z, colour);
    for (Block b : ring) {
        b.part = engine_of(side);
        b.detail = b.detail || detail;
        m.push_back(moved(b, at));
    }
}

} // namespace

// The Kawasaki Ki-45 KAI Ko Toryu (design/planes/ki45.md), the Army's twin-engined fighter of 1942,
// from its reference drawing at 1.3 ft per u: a long slim oval body with two 12.7 mm guns on top of
// its round nose and the belly cannon's slot low to starboard, one long canopy, glass over the
// pilot and the gunner and painted between them, open at the back over the gunner's 7.92 mm; the
// tapered wing with rounded tips rising 5.3 degrees; two round-cowled Ha-102s far ahead of it,
// their nacelles running under it with the gear up; a tall rounded fin and a tapered tailplane. The
// factory finish, the Army's grey-green all over (#289), with dark brown spinners; its insignia,
// discs on the wings only, is laid on by core/insignia. 37.9 u across, 26.8 u long, 7.8 u from the
// oil coolers to the fin top.
std::vector<Block> ki45_model() {
    std::vector<Block> m;
    constexpr Rgb8 kBody = kJpArmyGreyGreen;
    // The body from the nose tip (the landing light in it) to the tail cone.
    constexpr Section kTip{0.28f, -0.3f, 0.35f};
    constexpr Section kNose{0.55f, -0.68f, 0.92f};
    constexpr Section kFore{0.91f, -1.17f, 1.43f};
    constexpr Section kWindscreen{1.14f, -1.45f, 1.63f};
    constexpr Section kMiddle{1.23f, -1.7f, 1.45f};
    constexpr Section kRear{1.22f, -1.66f, 1.46f};
    constexpr Section kAft{0.97f, -1.18f, 1.44f};
    constexpr Section kCone{0.55f, -0.34f, 1.4f};
    constexpr Section kEnd{0.12f, 0.3f, 1.0f};
    m.push_back(section_taper(12.65f, kNose, 13.37f, kTip, kBody, Part::Fuselage));
    ki45_body(m, 11.1f, kFore, 12.65f, kNose, Part::Fuselage);
    ki45_body(m, 9.0f, kWindscreen, 11.1f, kFore, Part::Fuselage);
    ki45_body(m, -0.5f, kMiddle, 9.0f, kMiddle, Part::Fuselage);
    ki45_body(m, -5.0f, kAft, -0.5f, kRear, Part::Fuselage);
    ki45_body(m, -10.0f, kCone, -5.0f, kAft, Part::Tail);
    m.push_back(section_taper(-13.37f, kEnd, -10.0f, kCone, kBody, Part::Tail));
    m.push_back(paint(box(-0.2f, 0.2f, 13.3f, 13.42f, -0.2f, 0.2f, kGlass, Part::Fuselage)));
    // The canopy: the windscreen and the pilot's glass, the painted spine with two small windows a
    // side, the gunner's glass and the hood over him, open behind.
    m.push_back(bevel(9.0f, 0.95f, 0.5f, 1.45f, 2.42f, 10.1f, 0.5f, 0.45f, 1.45f, 1.63f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(7.2f, 0.98f, 0.5f, 1.45f, 2.42f, 9.0f, 0.98f, 0.5f, 1.45f, 2.42f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(2.96f, 0.98f, 0.5f, 1.45f, 2.42f, 7.2f, 0.98f, 0.5f, 1.45f, 2.42f, kBody,
                      Part::Fuselage));
    for (const float window : {3.1f, 6.3f}) {
        m.push_back(paint(bevel(window, 0.92f, 0.65f, 1.65f, 2.2f, window + 0.5f, 0.92f, 0.65f,
                                1.65f, 2.2f, kGlass, Part::Fuselage)));
    }
    m.push_back(bevel(1.58f, 0.98f, 0.5f, 1.45f, 2.42f, 2.96f, 0.98f, 0.5f, 1.45f, 2.42f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.22f, 0.62f, 0.45f, 1.75f, 2.02f, 1.58f, 0.98f, 0.5f, 1.45f, 2.42f, kGlass,
                      Part::Cockpit));
    // The gunner's open end and his Type 98; the two Ho-103s on the nose, and the Ho-3's slot under
    // the starboard side of the belly.
    m.push_back(paint(box(-0.8f, 0.8f, -0.5f, 0.6f, 1.46f, 1.52f, kDark, Part::Fuselage)));
    m.push_back(paint(box(-0.08f, 0.08f, -1.4f, 1.3f, 1.54f, 1.7f, kDark, Part::Fuselage)));
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(
            paint(side_box(side, 0.28f, 0.44f, 12.2f, 13.1f, 0.71f, 0.87f, kDark, Part::Fuselage)));
    }
    m.push_back(paint(box(0.27f, 0.63f, 4.5f, 8.5f, -1.8f, -1.62f, kDark, Part::Fuselage)));
    // The fin and its rounded tip, and the rudder in two steps down to the tail light.
    for (const Profile& yz :
         {Profile{{{-11.25f, 1.2f}, {-8.35f, 1.4f}, {-10.15f, 4.85f}, {-11.15f, 4.85f}}},
          Profile{{{-12.35f, 4.85f}, {-10.15f, 4.85f}, {-10.85f, 5.27f}, {-11.85f, 5.27f}}},
          Profile{{{-12.95f, 3.1f}, {-11.2f, 3.1f}, {-11.15f, 4.85f}, {-12.35f, 4.85f}}},
          Profile{{{-13.15f, 1.0f}, {-11.27f, 1.0f}, {-11.2f, 3.1f}, {-12.95f, 3.1f}}}}) {
        m.push_back(profile(0.2f, yz, kBody, Part::Tail));
    }
    // The wing's stations from inside the body to its rounded tip, about its real thickness, and
    // the tailplane's.
    constexpr std::array<WingStation, 8> kWing{{{1.0f, 0.71f, 8.27f, -1.06f, 0.05f},
                                                {5.02f, 1.57f, 8.05f, -0.61f, 0.33f},
                                                {9.0f, 2.4f, 7.84f, -0.12f, 0.58f},
                                                {12.2f, 3.13f, 7.64f, 0.2f, 0.85f},
                                                {15.4f, 3.86f, 7.44f, 0.58f, 1.08f},
                                                {17.5f, 4.46f, 7.26f, 0.8f, 1.25f},
                                                {18.5f, 5.2f, 7.02f, 0.91f, 1.31f},
                                                {18.95f, 5.85f, 6.5f, 1.0f, 1.3f}}};
    constexpr std::array<WingStation, 5> kTailplane{{{0.15f, -12.46f, -8.6f, 0.85f, 1.25f},
                                                     {3.05f, -12.4f, -9.3f, 0.85f, 1.25f},
                                                     {5.2f, -12.2f, -10.06f, 0.85f, 1.25f},
                                                     {6.1f, -11.95f, -10.6f, 0.85f, 1.25f},
                                                     {6.57f, -11.5f, -11.05f, 0.85f, 1.25f}}};
    constexpr float kThrust = -0.7f;
    for (const float side : {-1.0f, 1.0f}) {
        const Part engine = engine_of(side);
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kBody, wing_part(side)));
        }
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            m.push_back(plain_panel(side, kTailplane[i], kTailplane[i + 1], kBody, Part::Tail));
        }
        // The fillet behind the wing's root.
        m.push_back(plan_block(side,
                               {{{1.0f, -0.45f, -0.6f, -0.2f},
                                 {1.2f, -0.45f, -0.6f, -0.2f},
                                 {2.0f, 0.95f, -0.6f, -0.2f},
                                 {1.0f, 0.95f, -0.6f, -0.2f}}},
                               kBody, Part::Fuselage));
        // The Ha-102: its spinner, fuller toward its back (the painted sleeve; one block is the
        // spinner, so the damage diagram draws it and a crash puts the propeller on it), the
        // cowling's rounded lip with the engine's dark face in it, the cowling, the exhausts and
        // the oil cooler under it.
        const float at = side * 5.02f;
        m.push_back(moved(taper_y(10.87f, 0.57f, kThrust - 0.57f, kThrust + 0.57f, 12.42f, 0.12f,
                                  kThrust - 0.12f, kThrust + 0.12f, kSpinnerColour, engine),
                          at));
        m.push_back(
            moved(paint(taper_y(10.87f, 0.58f, kThrust - 0.58f, kThrust + 0.58f, 11.85f, 0.37f,
                                kThrust - 0.37f, kThrust + 0.37f, kJpPropBrown, engine)),
                  at));
        ki45_round(m, side, at, 10.9f, 0.88f, 11.0f, 0.88f, kThrust, kEngineFace, true);
        ki45_round(m, side, at, 10.3f, 1.38f, 10.94f, 0.95f, kThrust, kBody, false);
        ki45_round(m, side, at, 8.3f, 1.45f, 10.3f, 1.45f, kThrust, kBody, false);
        for (const float face : {-1.0f, 1.0f}) {
            m.push_back(moved(
                paint(side_box(face, 1.35f, 1.62f, 8.2f, 8.75f, -1.7f, -1.35f, kDark, engine)),
                at));
        }
        m.push_back(moved(paint(box(-0.5f, 0.5f, 8.0f, 9.3f, -2.5f, -2.1f, kBody, engine)), at));
        m.push_back(
            moved(paint(box(-0.42f, 0.42f, 9.3f, 9.35f, -2.44f, -2.16f, kDark, engine)), at));
        // The nacelle: over the wing, fading out by mid-chord, and under it, the closed gear bay
        // running back to its tail.
        m.push_back(moved(
            section_taper(6.3f, {0.92f, -0.6f, 0.52f}, 8.3f, {1.38f, -0.6f, 0.7f}, kBody, engine),
            at));
        m.push_back(moved(
            section_taper(3.85f, {0.3f, -0.45f, 0.3f}, 6.3f, {0.92f, -0.6f, 0.52f}, kBody, engine),
            at));
        m.push_back(moved(
            section_taper(6.3f, {1.0f, -2.1f, -0.5f}, 8.3f, {1.38f, -2.12f, -0.6f}, kBody, engine),
            at));
        m.push_back(moved(
            section_taper(3.83f, {0.9f, -2.08f, -0.4f}, 6.3f, {1.0f, -2.1f, -0.5f}, kBody, engine),
            at));
        m.push_back(moved(section_taper(1.65f, {0.35f, -0.95f, -0.42f}, 3.83f,
                                        {0.9f, -2.08f, -0.4f}, kBody, engine),
                          at));
    }
    hang_engines(m);
    return m;
}

// ==== end of ki45 ====

// ==== Kawasaki Ki-61-I (`ki61`) ====

namespace {

// A coat of paint on the flat top of a body between y0 (behind) and y1: `half0` and `half1` to
// each side, lying on the top there at `top0` and `top1`.
Block ki61_top_coat(float y0, float half0, float top0, float y1, float half1, float top1,
                    Rgb8 colour, Part part) {
    return paint(
        taper_y(y0, half0, top0, top0 + kCoat, y1, half1, top1, top1 + kCoat, colour, part));
}

// A fabric-covered control surface as coats of paint on a panel from station a to b, from its
// hinge (y at each end) back to the trailing edge: one on top, and one underneath stopping short of
// the edges, as every underside's does.
void ki61_control(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                  float hinge_a, float hinge_b, Part part) {
    constexpr Rgb8 kFabric = kJpArmyGreyGreen;
    m.push_back(paint(plan_block(side,
                                 {{{a.x, a.back, a.top, a.top + kCoat},
                                   {b.x, b.back, b.top, b.top + kCoat},
                                   {b.x, hinge_b, b.top, b.top + kCoat},
                                   {a.x, hinge_a, a.top, a.top + kCoat}}},
                                 kFabric, part)));
    m.push_back(paint(plan_block(side,
                                 {{{a.x, a.back + kUnderInset, a.bottom - kCoat, a.bottom},
                                   {b.x, b.back + kUnderInset, b.bottom - kCoat, b.bottom},
                                   {b.x, hinge_b, b.bottom - kCoat, b.bottom},
                                   {a.x, hinge_a, a.bottom - kCoat, a.bottom}}},
                                 kFabric, part)));
}

} // namespace

// The Kawasaki Ki-61-I Otsu Hien ("Tony") of 1943 (design/planes/ki61.md), from its reference
// drawing at 1.3 ft per u, traced from a three-view labelled Ki-61-Ib: the long pointed nose of its
// inverted V-12 with the exhausts low on its sides and the intake on the left, the framed hood
// faired into a high spine, the square radiator under the belly behind the wing, and the long,
// narrow, tapered wing. Bare metal as Kawasaki shipped it, a black anti-glare panel ahead of the
// windscreen, a dark brown spinner, and the fabric rudder, elevators and ailerons in the Army's
// grey-green. Gear up; the tailwheel, fixed down on the Otsu, is detail. 30.28 u across, 22.08 u
// long, 6.1 u high.
std::vector<Block> ki61_model() {
    std::vector<Block> m;
    constexpr Rgb8 kMetal = kSilver;
    // The pointed spinner (one cone, its blunt tip keeping the traced curve's fullness halfway),
    // then the nose and the cowling over the engine, each a straight-sided lower half and a top
    // leaning in.
    m.push_back(taper_y(9.55f, 0.8f, -0.8f, 0.84f, 11.04f, 0.15f, -0.15f, 0.15f, kSpinnerColour,
                        Part::Engine));
    m.push_back(
        taper_y(8.1f, 1.03f, -1.15f, 0.95f, 9.55f, 0.82f, -0.82f, 0.6f, kMetal, Part::Engine));
    m.push_back(bevel(8.1f, 1.0f, 0.62f, 0.95f, 1.39f, 9.55f, 0.8f, 0.45f, 0.6f, 0.86f, kMetal,
                      Part::Engine));
    m.push_back(
        taper_y(5.7f, 1.07f, -1.35f, 1.0f, 8.1f, 1.03f, -1.15f, 0.95f, kMetal, Part::Engine));
    m.push_back(bevel(5.7f, 1.03f, 0.66f, 1.0f, 1.72f, 8.1f, 1.0f, 0.62f, 0.95f, 1.39f, kMetal,
                      Part::Engine));
    // The supercharger's intake on the left side, and its mouth.
    m.push_back(paint(box(-1.38f, -1.03f, 4.7f, 6.15f, 0.1f, 0.65f, kMetal, Part::Engine)));
    m.push_back(paint(box(-1.36f, -1.05f, 6.15f, 6.22f, 0.13f, 0.62f, kDark, Part::Engine)));
    // The body from the firewall to behind the cockpit, the deck ahead of the windscreen, and the
    // sill the hood stands on.
    m.push_back(
        taper_y(1.15f, 1.1f, -1.2f, 1.05f, 5.7f, 1.07f, -1.35f, 1.0f, kMetal, Part::Fuselage));
    m.push_back(bevel(3.8f, 1.03f, 0.68f, 1.02f, 1.87f, 5.7f, 1.03f, 0.66f, 1.0f, 1.72f, kMetal,
                      Part::Fuselage));
    m.push_back(bevel(1.15f, 1.05f, 0.8f, 1.05f, 1.32f, 3.8f, 1.05f, 0.8f, 1.02f, 1.32f, kMetal,
                      Part::Fuselage));
    // The black anti-glare panel along the deck and the cowling's top.
    m.push_back(ki61_top_coat(3.8f, 0.5f, 1.87f, 5.7f, 0.5f, 1.72f, kJpBlack, Part::Fuselage));
    m.push_back(ki61_top_coat(5.7f, 0.5f, 1.72f, 8.1f, 0.5f, 1.39f, kJpBlack, Part::Engine));
    m.push_back(ki61_top_coat(8.1f, 0.5f, 1.39f, 9.4f, 0.45f, 0.915f, kJpBlack, Part::Engine));
    // The radiator under the belly: the square duct, its mouth, and its rear closing up to the
    // body.
    m.push_back(
        taper_y(-0.65f, 1.08f, -1.86f, -1.15f, 1.13f, 1.12f, -1.9f, -1.2f, kMetal, Part::Fuselage));
    m.push_back(taper_y(-2.1f, 0.95f, -1.52f, -1.05f, -0.65f, 1.08f, -1.86f, -1.15f, kMetal,
                        Part::Fuselage));
    m.push_back(paint(box(-0.98f, 0.98f, 1.13f, 1.18f, -1.84f, -1.28f, kDark, Part::Fuselage)));
    // The windscreen, the hood and the pilot's head under it.
    m.push_back(bevel(3.0f, 0.72f, 0.46f, 1.32f, 2.42f, 3.8f, 0.7f, 0.68f, 1.32f, 1.8f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.15f, 0.78f, 0.45f, 1.32f, 2.48f, 3.0f, 0.78f, 0.45f, 1.32f, 2.48f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.3f, 0.3f, 1.6f, 2.4f, 1.32f, 2.4f, kLeather, Part::Cockpit));
    // The rear body under its high spine, both tapering to the tail cone.
    m.push_back(taper_y(-2.2f, 1.07f, -1.18f, 1.1f, 1.15f, 1.1f, -1.2f, 1.1f, kMetal, Part::Tail));
    m.push_back(bevel(-2.2f, 1.0f, 0.42f, 1.1f, 2.15f, 1.15f, 1.03f, 0.45f, 1.1f, 2.38f, kMetal,
                      Part::Tail));
    m.push_back(
        taper_y(-7.5f, 0.58f, -0.6f, 0.95f, -2.2f, 1.07f, -1.18f, 1.1f, kMetal, Part::Tail));
    m.push_back(bevel(-7.5f, 0.52f, 0.18f, 0.95f, 1.58f, -2.2f, 1.0f, 0.42f, 1.1f, 2.15f, kMetal,
                      Part::Tail));
    m.push_back(
        taper_y(-9.81f, 0.25f, -0.33f, 1.2f, -7.5f, 0.58f, -0.6f, 1.58f, kMetal, Part::Tail));
    // The fin, and the rudder behind its hinge.
    using Quad = std::array<std::array<float, 2>, 4>;
    for (const Quad& yz :
         {Quad{{{-9.81f, 1.2f}, {-7.5f, 1.5f}, {-8.2f, 2.47f}, {-9.81f, 2.47f}}},
          Quad{{{-9.81f, 2.47f}, {-8.2f, 2.47f}, {-9.25f, 4.0f}, {-9.81f, 4.2f}}}}) {
        m.push_back(profile(0.2f, yz, kMetal, Part::Tail));
    }
    for (const Quad& yz :
         {Quad{{{-10.65f, -0.14f}, {-9.81f, -0.34f}, {-9.81f, 0.9f}, {-11.04f, 0.9f}}},
          Quad{{{-11.04f, 0.9f}, {-9.81f, 0.9f}, {-9.81f, 2.6f}, {-11.04f, 2.6f}}},
          Quad{{{-11.04f, 2.6f}, {-9.81f, 2.6f}, {-9.81f, 4.2f}, {-10.45f, 3.92f}}}}) {
        m.push_back(profile(0.2f, yz, kJpArmyGreyGreen, Part::Tail));
    }
    // The tailwheel and its leg.
    m.push_back(paint(box(-0.12f, 0.12f, -9.0f, -8.42f, -1.34f, -0.76f, kDark, Part::Tail)));
    m.push_back(paint(box(-0.07f, 0.07f, -8.65f, -8.35f, -0.76f, -0.45f, kDark, Part::Tail)));
    // The wing in one long taper to its rounded tip.
    constexpr std::array<WingStation, 6> kWing{{{1.0f, -0.1f, 5.74f, -1.27f, -0.53f},
                                                {5.0f, 0.46f, 5.44f, -0.98f, -0.26f},
                                                {9.5f, 1.13f, 5.1f, -0.48f, 0.02f},
                                                {13.2f, 1.73f, 4.82f, -0.11f, 0.26f},
                                                {14.5f, 2.3f, 4.56f, 0.08f, 0.33f},
                                                {15.14f, 3.05f, 3.95f, 0.17f, 0.31f}}};
    // The ailerons from x 7.55 to 14.1, their hinge line nearly straight across the taper.
    constexpr float kAileronIn = 7.55f;
    constexpr float kAileronOut = 14.1f;
    const auto hinge = [](float x) { return 2.0f + (x - kAileronIn) * 0.11f; };
    // The tailplane and its rounded tip, the elevators behind a straight hinge.
    constexpr WingStation kTailRoot{0.3f, -10.52f, -7.66f, 0.87f, 1.09f};
    constexpr WingStation kTailEnd{3.5f, -10.22f, -8.5f, 0.87f, 1.09f};
    constexpr WingStation kTailTip{4.81f, -9.78f, -9.1f, 0.87f, 1.09f};
    constexpr float kElevatorHinge = -9.58f;
    for (const float side : {-1.0f, 1.0f}) {
        // The exhausts, and the guns' troughs in the cowling's top.
        m.push_back(
            paint(side_box(side, 1.0f, 1.2f, 5.75f, 8.85f, -0.47f, -0.13f, kDark, Part::Engine)));
        m.push_back(paint(
            taper_y(5.9f, 0.12f, 1.69f, 1.77f, 7.2f, 0.12f, 1.51f, 1.59f, kDark, Part::Engine)));
        for (Vec3& c : m.back().corners) {
            c.x += side * 0.46f;
        }
        // The fixed panes behind the hood, let into the spine's leaning side.
        const auto on_spine = [side](float y, float z, float proud) {
            const float t = (1.15f - y) / 3.35f; // from the spine's front to its back
            const float top = 2.38f - 0.23f * t;
            const float up = (z - 1.1f) / (top - 1.1f);
            const float x = (1.03f - 0.03f * t) * (1.0f - up) + (0.45f - 0.03f * t) * up;
            return Vec3{side * (x + proud * 0.91f), y, z + proud * 0.41f};
        };
        Block pane;
        const Quad corners{{{1.15f, 1.42f}, {1.15f, 2.15f}, {-0.35f, 2.15f}, {0.35f, 1.42f}}};
        for (std::size_t i = 0; i < corners.size(); ++i) {
            pane.corners[i] = on_spine(corners[i][0], corners[i][1], 0.0f);
            pane.corners[i + 4] = on_spine(corners[i][0], corners[i][1], kCoat);
        }
        pane.colour = kGlass;
        pane.part = Part::Cockpit;
        m.push_back(paint(pane));
        // The fillet behind the wing's root.
        m.push_back(plan_block(side,
                               {{{1.0f, -1.3f, -0.95f, -0.75f},
                                 {1.1f, -1.3f, -0.95f, -0.75f},
                                 {1.85f, -0.05f, -0.95f, -0.75f},
                                 {1.0f, -0.05f, -0.95f, -0.75f}}},
                               kMetal, Part::Fuselage));
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            const WingStation& a = kWing[i];
            const WingStation& b = kWing[i + 1];
            m.push_back(plain_panel(side, a, b, kMetal, wing_part(side)));
            const float in = std::max(a.x, kAileronIn);
            const float out = std::min(b.x, kAileronOut);
            if (in < out) {
                ki61_control(m, side, station_between(a, b, (in - a.x) / (b.x - a.x)),
                             station_between(a, b, (out - a.x) / (b.x - a.x)), hinge(in),
                             hinge(out), wing_part(side));
            }
        }
        // The wing gun's port in the leading edge.
        m.push_back(paint(
            side_box(side, 5.72f, 5.96f, 5.3f, 5.5f, -0.66f, -0.42f, kDark, wing_part(side))));
        m.push_back(plain_panel(side, kTailRoot, kTailEnd, kMetal, Part::Tail));
        m.push_back(plain_panel(side, kTailEnd, kTailTip, kMetal, Part::Tail));
        ki61_control(m, side, station_between(kTailRoot, kTailEnd, 0.1f), kTailEnd, kElevatorHinge,
                     kElevatorHinge, Part::Tail);
        ki61_control(m, side, kTailEnd, station_between(kTailEnd, kTailTip, 0.8f), kElevatorHinge,
                     kElevatorHinge, Part::Tail);
    }
    return m;
}

// ==== end of ki61 ====

// ==== Mitsubishi A6M5 Zero (`a6m5`) ====

// The Mitsubishi A6M5 Zero (design/planes/a6m5.md), the Navy's Model 52 of 1943, from its reference
// drawing at 1.3 ft per u: a big pointed spinner on the Sakae 21's round cowling, the oil cooler
// under it and three of its separate exhaust stubs a side, the long framed canopy running down to a
// thin rear body, the 11 m wing with its short rounded tips and the Mark 2 cannon's long barrels, a
// tall rounded fin and the tail cone ending in a point behind it. The Navy's dark green over grey,
// the grey low on the body from the wing's root to the tail (Mitsubishi's line), a black cowling
// and a bare metal spinner; plain (#289), no national insignia. 27.8 u across, 23.0 u long, 6.1 u
// from the oil cooler to the fin top, its gear up.
std::vector<Block> a6m5_model() {
    std::vector<Block> m;
    constexpr Rgb8 kTop = kJpNavyGreen;
    constexpr Rgb8 kUnder = kJpNavyGrey;
    // The spinner, the cowling with its rounded lip, the engine's face in it, the
    // cowl flaps, and the oil cooler under them.
    m.push_back(taper_y(10.1f, 0.64f, -0.64f, 0.64f, 11.51f, 0.24f, -0.24f, 0.24f, kSpinnerColour,
                        Part::Engine));
    constexpr Section kLip{1.15f, -1.08f, 1.12f};
    constexpr Section kCowlFront{1.52f, -1.46f, 1.54f};
    constexpr Section kCowlBack{1.53f, -1.56f, 1.66f};
    round_cowl3(m, 9.35f, kCowlFront, 10.1f, kLip, kJpBlack, kJpBlack, kJpBlack);
    round_cowl3(m, 8.0f, kCowlBack, 9.35f, kCowlFront, kJpBlack, kJpBlack, kJpBlack);
    round_cowl3(m, 7.38f, {1.48f, -1.55f, 1.45f}, 8.0f, {1.48f, -1.55f, 1.45f}, kJpBlack, kJpBlack,
                kJpBlack);
    m.push_back(
        paint(box(-0.95f, 0.95f, 10.06f, 10.16f, -0.95f, 0.95f, kEngineFace, Part::Engine)));
    m.push_back(
        taper_y(6.33f, 0.42f, -1.62f, -1.45f, 8.0f, 0.42f, -1.95f, -1.45f, kUnder, Part::Engine));
    // The gap behind the cowl flaps, which sets the black cowling off from the green.
    m.push_back(paint(box(-1.5f, 1.5f, 7.34f, 7.42f, -1.61f, 1.29f, kDark, Part::Engine)));
    // The fuselage under the canopy, the rear body in three and the tail cone, green over grey: the
    // cut runs straight from the wing root's back to the tail's end. The tail starts behind the
    // side's disc, so rounds from the side can strike the middle of the body too.
    constexpr Section kFront{1.46f, -1.58f, 1.25f};
    constexpr Section kBack{1.38f, -1.54f, 1.25f};
    constexpr Section kTailFront{1.093f, -1.246f, 1.182f};
    constexpr Section kRear{0.96f, -1.11f, 1.15f};
    constexpr Section kConeFront{0.5f, -0.57f, 0.72f};
    constexpr Section kConeEnd{0.06f, -0.22f, 0.02f};
    two_colour(m, 0.0f, 1.1f, kBack, -1.15f, 7.38f, kFront, -1.15f, kTop, kUnder, Part::Fuselage);
    two_colour(m, 0.0f, -2.8f, kTailFront, -0.856f, 1.1f, kBack, -1.15f, kTop, kUnder,
               Part::Fuselage);
    two_colour(m, 0.0f, -4.6f, kRear, -0.72f, -2.8f, kTailFront, -0.856f, kTop, kUnder, Part::Tail);
    two_colour(m, 0.0f, -9.1f, kConeFront, -0.3f, -4.6f, kRear, -0.72f, kTop, kUnder, Part::Tail);
    two_colour(m, 0.0f, -11.51f, kConeEnd, -0.1f, -9.1f, kConeFront, -0.3f, kTop, kUnder,
               Part::Tail);
    // The deck from the cowling to the windscreen, and the spine behind the canopy, split where
    // the body under it is, so its back goes with a lost tail.
    m.push_back(
        taper_y(5.5f, 0.95f, 1.25f, 1.78f, 8.0f, 0.95f, 1.25f, 1.58f, kTop, Part::Fuselage));
    m.push_back(
        taper_y(-2.8f, 0.594f, 1.1375f, 1.326f, 0.2f, 0.75f, 1.2f, 1.52f, kTop, Part::Fuselage));
    m.push_back(
        taper_y(-4.6f, 0.5f, 1.1f, 1.21f, -2.8f, 0.594f, 1.1375f, 1.326f, kTop, Part::Tail));
    // The sloping windscreen, the hood and the long rear glass falling to the spine, their sides
    // leaning in, and the pilot's head.
    m.push_back(bevel(4.53f, 0.92f, 0.42f, 1.25f, 2.55f, 5.92f, 0.85f, 0.55f, 1.25f, 1.77f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(2.72f, 0.92f, 0.42f, 1.25f, 2.47f, 4.53f, 0.92f, 0.42f, 1.25f, 2.55f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.33f, 0.45f, 0.3f, 1.25f, 1.5f, 2.72f, 0.9f, 0.42f, 1.25f, 2.46f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.38f, 0.38f, 2.95f, 3.75f, 1.25f, 2.3f, kLeather, Part::Cockpit));
    // The fin and rudder in three steps to the rounded top, and the rudder's foot down to the end
    // of the cone.
    for (const Profile& yz :
         {Profile{{{-10.86f, 0.5f}, {-6.15f, 0.95f}, {-7.48f, 2.8f}, {-10.31f, 2.8f}}},
          Profile{{{-10.31f, 2.8f}, {-7.48f, 2.8f}, {-8.16f, 3.65f}, {-9.99f, 3.65f}}},
          Profile{{{-9.99f, 3.65f}, {-8.16f, 3.65f}, {-8.75f, 4.12f}, {-9.5f, 4.12f}}},
          Profile{{{-11.43f, -0.05f}, {-9.3f, -0.3f}, {-9.3f, 0.65f}, {-10.86f, 0.5f}}}}) {
        m.push_back(profile(0.2f, yz, kTop, Part::Tail));
    }
    // The wing with 6 degrees of dihedral, straight-tapered to x 12, its rounded tip in two; the
    // tailplane and its rounded tip.
    constexpr std::array<WingStation, 5> kWing{{{1.3f, 0.62f, 7.1f, -1.42f, -0.42f},
                                                {7.0f, 1.63f, 6.67f, -0.7f, 0.06f},
                                                {12.0f, 2.49f, 6.28f, -0.02f, 0.41f},
                                                {13.1f, 3.04f, 5.91f, 0.2f, 0.46f},
                                                {13.88f, 4.05f, 5.05f, 0.3f, 0.44f}}};
    constexpr std::array<WingStation, 3> kTailplane{{{0.4f, -9.14f, -5.2f, 0.24f, 0.54f},
                                                     {5.2f, -8.55f, -6.83f, 0.26f, 0.52f},
                                                     {5.94f, -8.05f, -7.45f, 0.28f, 0.5f}}};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kTop, kUnder, wing);
        }
        for (std::size_t i = 0; i + 1 < kTailplane.size(); ++i) {
            plated_panel(m, side, kTailplane[i], kTailplane[i + 1], kTop, kUnder, Part::Tail);
        }
        // The trough of the 7.7 mm gun in the cowling's top.
        m.push_back(
            paint(side_box(side, 0.47f, 0.63f, 8.8f, 9.4f, 1.4f, 1.6f, kDark, Part::Engine)));
        // The Type 99 Mark 2's long barrel, and the exhaust stubs behind the cowl flaps.
        m.push_back(paint(side_box(side, 4.88f, 5.04f, 6.7f, 8.24f, -0.64f, -0.48f, kDark, wing)));
        for (const auto& [in, low] :
             {std::array<float, 2>{1.16f, 0.8f}, std::array<float, 2>{1.44f, 0.1f},
              std::array<float, 2>{1.38f, -0.62f}}) {
            m.push_back(paint(side_box(side, in, in + 0.24f, 6.95f, 7.62f, low, low + 0.32f, kDark,
                                       Part::Engine)));
        }
    }
    return m;
}

// ==== end of a6m5 ====

// ==== Nakajima Ki-84-I (`ki84`) ====

namespace {

// The late-war factory finish (design/planes/ki84.md, Colours): the Army's olive brown, its colour
// No. 7, over a warm grey. Chips 1-1 and 2-6 of the 1945 standard as screen colours; the grey is
// the Navy's too.
constexpr Rgb8 kKi84Brown{89, 84, 75};
constexpr Rgb8 kKi84Grey = kJpNavyGrey;

// A slice across the Ki-84's body: where it is, its section, and how high its sides stay upright.
struct Ki84Slice {
    float y = 0.0f;
    Section s;
    float shoulder = 0.0f;
};

// The body from slice a back to front at b: upright sides, a roof leaning in to 0.55 of the width,
// and the lowest 0.2 u in the underside's grey (paint), sloping in under the belly so that from
// above it never shows as a stray pixel.
void ki84_body(std::vector<Block>& m, const Ki84Slice& a, const Ki84Slice& b, Part part) {
    constexpr float kGrey = 0.2f;
    constexpr float kRoof = 0.55f;
    constexpr float kBelly = 0.5f;
    m.push_back(section_taper(a.y, {a.s.half, a.s.bottom + kGrey, a.shoulder}, b.y,
                              {b.s.half, b.s.bottom + kGrey, b.shoulder}, kKi84Brown, part));
    m.push_back(bevel(a.y, a.s.half, a.s.half * kRoof, a.shoulder, a.s.top, b.y, b.s.half,
                      b.s.half * kRoof, b.shoulder, b.s.top, kKi84Brown, part));
    m.push_back(
        paint(bevel(a.y, a.s.half * kBelly, a.s.half, a.s.bottom, a.s.bottom + kGrey, b.y,
                    b.s.half * kBelly, b.s.half, b.s.bottom, b.s.bottom + kGrey, kKi84Grey, part)));
}

// The cowling from section a at y0 to b at y1, an octagon seen from ahead: upright from z -0.5 to
// 0.9, leaning in to 0.6 of the width at the top and the bottom, the lower slope grey. All three
// are structure, so the dashboard's diagram sees the oil cooler as part of the cowling.
void ki84_cowl(std::vector<Block>& m, float y0, Section a, float y1, Section b) {
    constexpr float kLow = -0.5f;
    constexpr float kHigh = 0.9f;
    constexpr float kFlat = 0.6f;
    m.push_back(
        taper_y(y0, a.half, kLow, kHigh, y1, b.half, kLow, kHigh, kKi84Brown, Part::Engine));
    m.push_back(bevel(y0, a.half, a.half * kFlat, kHigh, a.top, y1, b.half, b.half * kFlat, kHigh,
                      b.top, kKi84Brown, Part::Engine));
    m.push_back(bevel(y0, a.half * kFlat, a.half, a.bottom, kLow, y1, b.half * kFlat, b.half,
                      b.bottom, kLow, kKi84Grey, Part::Engine));
}

} // namespace

// The Nakajima Ki-84-I Ko Hayate (design/planes/ki84.md), the Army's Type 4 fighter of 1944, from
// its reference drawing at 1.3 ft per u: a pointed spinner on the Ha-45's smooth, tight cowling
// with its separate exhaust stubs and the oil cooler under it, the low hood well forward on a
// straight, slim body, the wing with a straight leading edge, all its taper behind and rounded
// tips, a Ho-5 in each, and the small tailplane well ahead of the tall round rudder. Its gear is
// up. Olive brown over a warm grey, plain, with a dark green spinner; no national insignia. 28.4 u
// across, 25.0 u long, 6.6 u from the oil cooler to the fin top.
std::vector<Block> ki84_model() {
    std::vector<Block> m;
    // The spinner, the dark intake round it (an octagon, as the lip's), the lip, the cowling and
    // the gills.
    m.push_back(taper_y(11.0f, 0.6f, -0.6f, 0.6f, 12.5f, 0.12f, -0.12f, 0.12f, kSpinnerColour,
                        Part::Engine));
    m.push_back(paint(box(-0.95f, 0.95f, 10.95f, 11.0f, -0.5f, 0.9f, kDark, Part::Engine)));
    m.push_back(paint(box(-0.6f, 0.6f, 10.95f, 11.0f, -1.0f, 1.2f, kDark, Part::Engine)));
    constexpr Section kGillsBack{1.54f, -1.64f, 2.12f};
    constexpr Section kCowlBack{1.62f, -1.66f, 2.05f};
    constexpr Section kLipBack{1.48f, -1.57f, 1.82f};
    ki84_cowl(m, 10.2f, kLipBack, 10.95f, {1.05f, -1.12f, 1.35f});
    ki84_cowl(m, 8.4f, kCowlBack, 10.2f, kLipBack);
    ki84_cowl(m, 6.15f, kGillsBack, 8.4f, kCowlBack);
    // The oil cooler under it and its dark opening.
    m.push_back(box(-0.55f, 0.55f, 7.1f, 8.75f, -2.34f, -1.6f, kKi84Grey, Part::Engine));
    m.push_back(paint(box(-0.5f, 0.5f, 8.75f, 8.79f, -2.28f, -1.64f, kDark, Part::Engine)));
    // The fuselage under the hood, and behind it the rear body and the tail cone.
    constexpr Ki84Slice kFirewall{6.15f, kGillsBack, 1.15f};
    constexpr Ki84Slice kWingEnd{1.2f, {1.34f, -1.4f, 2.14f}, 1.15f};
    constexpr Ki84Slice kHoodEnd{-1.6f, {1.07f, -1.13f, 2.08f}, 1.1f};
    constexpr Ki84Slice kTailFront{-6.6f, {0.61f, -0.48f, 1.83f}, 1.0f};
    constexpr Ki84Slice kHinge{-10.85f, {0.2f, 0.24f, 1.42f}, 0.85f};
    ki84_body(m, kWingEnd, kFirewall, Part::Fuselage);
    ki84_body(m, kHoodEnd, kWingEnd, Part::Fuselage);
    ki84_body(m, kTailFront, kHoodEnd, Part::Tail);
    ki84_body(m, kHinge, kTailFront, Part::Tail);
    // The windscreen, the sliding hood to its top and down, the glazing behind it, and the pilot's
    // head.
    m.push_back(bevel(2.75f, 0.76f, 0.35f, 2.05f, 2.93f, 4.1f, 0.45f, 0.3f, 2.05f, 2.17f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.4f, 0.78f, 0.35f, 2.05f, 2.88f, 2.75f, 0.76f, 0.35f, 2.05f, 2.93f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(0.35f, 0.74f, 0.33f, 2.05f, 2.64f, 1.4f, 0.78f, 0.35f, 2.05f, 2.88f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-1.45f, 0.1f, 0.05f, 2.05f, 2.1f, 0.35f, 0.74f, 0.33f, 2.05f, 2.64f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.36f, 0.36f, 1.35f, 2.15f, 2.05f, 2.8f, kLeather, Part::Cockpit));
    // The fin, the rudder in three from its foot up, and the round top over both.
    for (const Profile& yz :
         {Profile{{{-10.85f, 1.4f}, {-8.02f, 1.65f}, {-9.61f, 3.75f}, {-10.85f, 3.75f}}},
          Profile{{{-12.1f, 0.6f}, {-10.85f, 0.24f}, {-10.85f, 1.5f}, {-12.5f, 1.5f}}},
          Profile{{{-12.5f, 1.5f}, {-10.85f, 1.5f}, {-10.85f, 2.7f}, {-12.27f, 2.7f}}},
          Profile{{{-12.27f, 2.7f}, {-10.85f, 2.7f}, {-10.85f, 3.75f}, {-11.72f, 3.7f}}},
          Profile{{{-11.72f, 3.7f}, {-9.6f, 3.75f}, {-10.35f, 4.22f}, {-11.0f, 4.18f}}}}) {
        m.push_back(profile(0.2f, yz, kKi84Brown, Part::Tail));
    }
    // The wing outside its root to the round tip, rising 5.4 degrees; the ailerons start at x 7.7.
    // The root's trailing edge runs back in a fillet, its underside rising to the belly (below).
    // The tailplane and its round tip (from inside it, so on its own it shows at every heading).
    constexpr std::array<WingStation, 5> kWing{{{1.9f, 1.15f, 6.99f, -1.54f, -0.57f},
                                                {7.7f, 2.29f, 6.99f, -0.82f, -0.2f},
                                                {13.0f, 3.33f, 6.99f, -0.155f, 0.14f},
                                                {13.75f, 3.9f, 6.72f, -0.06f, 0.14f},
                                                {14.18f, 5.05f, 6.05f, 0.0f, 0.12f}}};
    constexpr WingStation kTailRoot{0.4f, -10.0f, -6.58f, 1.0f, 1.3f};
    constexpr WingStation kTailEnd{4.9f, -9.68f, -7.8f, 1.0f, 1.3f};
    constexpr WingStation kTipRoot{4.6f, -9.7f, -7.72f, 1.02f, 1.26f};
    constexpr WingStation kTip{5.71f, -9.05f, -8.4f, 1.02f, 1.26f};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        m.push_back(plan_block(side,
                               {{{1.2f, -0.5f, -1.25f, -0.6f},
                                 {1.9f, 1.15f, -1.54f, -0.57f},
                                 {1.9f, 6.99f, -1.54f, -0.57f},
                                 {1.2f, 6.99f, -1.6f, -0.6f}}},
                               kKi84Brown, wing));
        m.push_back(paint(plan_block(side,
                                     {{{1.35f, 0.0f, -1.38f, -1.3f},
                                       {1.75f, 0.95f, -1.53f, -1.46f},
                                       {1.75f, 6.84f, -1.6f, -1.54f},
                                       {1.35f, 6.84f, -1.64f, -1.57f}}},
                                     kKi84Grey, wing)));
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            plated_panel(m, side, kWing[i], kWing[i + 1], kKi84Brown, kKi84Grey, wing);
        }
        plated_panel(m, side, kTailRoot, kTailEnd, kKi84Brown, kKi84Grey, Part::Tail);
        plated_panel(m, side, kTipRoot, kTip, kKi84Brown, kKi84Grey, Part::Tail);
        // The Ho-5's barrel; the exhaust stubs, four beside the wing root and two over them; and
        // the Ho-103's trough in the top of the cowling.
        m.push_back(paint(side_box(side, 4.94f, 5.1f, 6.9f, 7.52f, -0.73f, -0.58f, kDark, wing)));
        m.push_back(
            paint(side_box(side, 1.55f, 1.75f, 7.65f, 8.12f, -0.28f, 0.38f, kDark, Part::Engine)));
        m.push_back(
            paint(side_box(side, 1.12f, 1.42f, 7.65f, 8.12f, 1.15f, 1.5f, kDark, Part::Engine)));
        m.push_back(paint(moved(
            taper_y(8.72f, 0.1f, 1.9f, 2.06f, 10.38f, 0.1f, 1.66f, 1.82f, kDark, Part::Engine),
            side * 0.65f)));
    }
    return m;
}

// ==== end of ki84 ====

// ==== Kawanishi N1K2-J (`n1k2`) ====

namespace {

// One end of a stretch of the N1K2-J's cowling, an octagon seen from ahead: `half` wide from `lo`
// up to `hi`, its corners cut back to `flat` at the `bottom` and the `top`, and bare metal below
// `cut` (between `bottom` and `lo`).
struct ShidenRing {
    float half = 0.0f;
    float flat = 0.0f;
    float bottom = 0.0f;
    float cut = 0.0f;
    float lo = 0.0f;
    float hi = 0.0f;
    float top = 0.0f;
};

// The cowling from ring a at y0 to ring b at y1, dark green above the cut and bare metal under it.
// As round_nose(), but taller than it's wide: the middle band is the structure, the corners cut
// off above and below it are paint.
void shiden_cowl(std::vector<Block>& m, float y0, const ShidenRing& a, float y1,
                 const ShidenRing& b) {
    const auto at_cut = [](const ShidenRing& r) {
        return r.half - (r.half - r.flat) * (r.lo - r.cut) / (r.lo - r.bottom);
    };
    m.push_back(
        taper_y(y0, a.half, a.lo, a.hi, y1, b.half, b.lo, b.hi, kJpNavyGreen, Part::Engine));
    m.push_back(paint(bevel(y0, a.half, a.flat, a.hi, a.top, y1, b.half, b.flat, b.hi, b.top,
                            kJpNavyGreen, Part::Engine)));
    m.push_back(paint(bevel(y0, at_cut(a), a.half, a.cut, a.lo, y1, at_cut(b), b.half, b.cut, b.lo,
                            kJpNavyGreen, Part::Engine)));
    m.push_back(paint(bevel(y0, a.flat, at_cut(a), a.bottom, a.cut, y1, b.flat, at_cut(b), b.bottom,
                            b.cut, kSilver, Part::Engine)));
}

// The N1K2-J's bare-metal undersides: a coat under the panels between `stations`, running across
// their joints and stopping short of the edges and the two ends. plated_panel() leaves a gap in the
// coat at each joint, which showed as dark green bars across the metal.
template <std::size_t N>
void shiden_underside(std::vector<Block>& m, float side, const std::array<WingStation, N>& stations,
                      Part part) {
    const auto point = [](const WingStation& s, bool front) {
        return PlanPoint{s.x, front ? s.front - kUnderInset : s.back + kUnderInset,
                         s.bottom - kCoat, s.bottom};
    };
    for (std::size_t i = 0; i + 1 < N; ++i) {
        WingStation a = stations[i];
        WingStation b = stations[i + 1];
        const float in = kUnderInset / (b.x - a.x);
        if (i == 0) {
            a = station_between(stations[i], stations[i + 1], in);
        }
        if (i + 2 == N) {
            b = station_between(stations[i], stations[i + 1], 1.0f - in);
        }
        m.push_back(paint(
            plan_block(side, {{point(a, false), point(b, false), point(b, true), point(a, true)}},
                       kSilver, part)));
    }
}

} // namespace

// The Kawanishi N1K2-J Shiden Kai of 1945, the Navy's land-based interceptor "George 21"
// (design/planes/n1k2.md), from its reference drawing at 1.3 ft per u: the Homare's oval cowling,
// deeper than it's wide, behind a pointed spinner, with the oil cooler under it; the glazed hood
// high on a deep fuselage that tapers all the way to the tail; the low wing, broad at the root,
// rising 5.4 degrees (as the three-view draws it) to its rounded tips, with four 20 mm cannon
// standing out of it; the tailplane high on the tail cone, and the early type's broad, round-topped
// fin with the rudder's foot under the tail. The Navy's dark green over bare metal, which starts
// low on the body and comes up the tail cone's sides under the tailplane; plain, with no national
// insignia, and the game's red spinner (dark green in play). 30.3 u across, 23.6 u long, 6.7 u from
// the belly to the fin top.
std::vector<Block> n1k2_model() {
    std::vector<Block> m;
    constexpr Rgb8 kGreen = kJpNavyGreen;
    constexpr Rgb8 kMetal = kSilver;
    // The spinner, the engine's dark face, and the cowling from its lip back, an octagon that
    // squares off into the fuselage.
    m.push_back(taper_y(10.24f, 0.75f, -0.75f, 0.75f, 11.79f, 0.24f, -0.24f, 0.24f, kSpinnerColour,
                        Part::Engine));
    m.push_back(paint(box(-0.92f, 0.92f, 10.17f, 10.24f, -0.85f, 1.05f, kDark, Part::Engine)));
    constexpr ShidenRing kLip{1.28f, 0.62f, -1.22f, -1.0f, -0.45f, 0.65f, 1.48f};
    constexpr ShidenRing kLipBack{1.54f, 0.73f, -1.62f, -1.0f, -0.6f, 0.75f, 1.68f};
    constexpr ShidenRing kCowlMid{1.68f, 0.8f, -1.84f, -1.0f, -0.65f, 0.85f, 2.0f};
    constexpr ShidenRing kCowlBack{1.69f, 1.69f, -1.87f, -1.3f, -0.9f, 1.2f, 2.12f};
    shiden_cowl(m, 9.7f, kLipBack, 10.17f, kLip);
    shiden_cowl(m, 8.0f, kCowlMid, 9.7f, kLipBack);
    shiden_cowl(m, 6.0f, kCowlBack, 8.0f, kCowlMid);
    m.push_back(paint(box(-0.5f, 0.5f, 6.2f, 7.87f, -2.02f, -1.84f, kMetal, Part::Engine)));
    // The fuselage ahead of the cockpit, the cockpit bay (its sill low, under the glass), the body
    // behind it in two and the tail cone, green above a line low on their sides.
    constexpr Section kFirewall{1.69f, -1.87f, 2.12f};
    constexpr Section kDash{1.69f, -1.85f, 2.18f};
    constexpr Section kSillFront{1.69f, -1.85f, 1.85f};
    constexpr Section kSillBack{1.65f, -1.77f, 1.95f};
    constexpr Section kSpine{1.65f, -1.77f, 2.07f};
    constexpr Section kRearA{1.37f, -1.54f, 2.0f};
    constexpr Section kRearB{0.95f, -1.12f, 1.8f};
    constexpr Section kCone{0.43f, -0.7f, 1.62f};
    constexpr Section kEnd{0.2f, -0.5f, 1.45f};
    two_colour(m, 0.0f, 4.4f, kDash, -1.26f, 6.0f, kFirewall, -1.3f, kGreen, kMetal,
               Part::Fuselage);
    two_colour(m, 0.0f, 0.5f, kSillBack, -1.16f, 4.4f, kSillFront, -1.26f, kGreen, kMetal,
               Part::Fuselage);
    two_colour(m, 0.0f, -2.5f, kRearA, -1.08f, 0.5f, kSpine, -1.16f, kGreen, kMetal, Part::Tail);
    two_colour(m, 0.0f, -6.2f, kRearB, -0.98f, -2.5f, kRearA, -1.08f, kGreen, kMetal, Part::Tail);
    // The tail cone in three, the metal coming up its sides to the tailplane.
    constexpr float kRise = -7.3f;
    constexpr float kRisen = -7.6f;
    constexpr float kUnderTail = 0.8f;
    const Section rise = section_at(-9.13f, kCone, -6.2f, kRearB, kRise);
    const Section risen = section_at(-9.13f, kCone, -6.2f, kRearB, kRisen);
    two_colour(m, 0.0f, kRise, rise, -0.95f, -6.2f, kRearB, -0.98f, kGreen, kMetal, Part::Tail);
    two_colour(m, 0.0f, kRisen, risen, kUnderTail, kRise, rise, -0.95f, kGreen, kMetal, Part::Tail);
    two_colour(m, 0.0f, -9.13f, kCone, kUnderTail, kRisen, risen, kUnderTail, kGreen, kMetal,
               Part::Tail);
    // The tail's end all green, the metal's edge a little ahead of the drawn one: from behind and
    // above, metal here was a stray pale pixel beside the rudder.
    m.push_back(section_taper(-10.45f, kEnd, -9.13f, kCone, kGreen, Part::Tail));
    // The windscreen and the sliding hood, their sides leaning in to the roof, the glazing behind
    // running down onto the spine, and the pilot's head.
    m.push_back(bevel(3.35f, 0.88f, 0.42f, 1.85f, 2.99f, 4.5f, 0.7f, 0.42f, 1.85f, 2.2f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(1.4f, 0.9f, 0.42f, 1.84f, 2.86f, 3.35f, 0.88f, 0.42f, 1.85f, 3.01f, kGlass,
                      Part::Cockpit));
    m.push_back(bevel(-0.44f, 0.2f, 0.12f, 2.02f, 2.12f, 1.4f, 0.85f, 0.42f, 1.84f, 2.84f, kGlass,
                      Part::Cockpit));
    m.push_back(box(-0.35f, 0.35f, 2.0f, 2.8f, 1.85f, 2.8f, kLeather, Part::Cockpit));
    // The fin and rudder in three steps to the round top, and the rudder's foot under the tail.
    fin_steps(m, 0.2f,
              {{{{-11.72f, 1.3f}, {-7.5f, 1.72f}, {-8.35f, 3.0f}, {-11.54f, 3.0f}}},
               {{{-11.55f, 2.9f}, {-8.3f, 2.9f}, {-9.06f, 4.25f}, {-11.2f, 4.25f}}},
               {{{-11.25f, 4.15f}, {-9.0f, 4.15f}, {-9.75f, 4.82f}, {-10.65f, 4.82f}}},
               {{{-11.4f, -0.12f}, {-10.25f, -0.52f}, {-10.25f, 1.5f}, {-11.79f, 1.3f}}}},
              kGreen);
    // The wing: three panels rising to the tip and thinning outward, and the tip in two; and the
    // tailplane, the same way.
    constexpr std::array<WingStation, 6> kWing{{{1.6f, 0.43f, 6.93f, -1.73f, -0.65f},
                                                {6.0f, 1.19f, 6.49f, -1.09f, -0.35f},
                                                {10.5f, 1.97f, 6.17f, -0.62f, -0.09f},
                                                {13.5f, 2.49f, 5.97f, -0.23f, 0.1f},
                                                {14.55f, 3.1f, 5.48f, -0.14f, 0.13f},
                                                {15.13f, 3.95f, 4.87f, -0.04f, 0.08f}}};
    constexpr std::array<WingStation, 4> kTailplane{{{0.3f, -11.02f, -7.38f, 0.79f, 1.24f},
                                                     {2.7f, -10.8f, -8.18f, 0.85f, 1.16f},
                                                     {4.8f, -10.58f, -8.87f, 0.91f, 1.1f},
                                                     {5.68f, -10.2f, -9.65f, 0.95f, 1.05f}}};
    constexpr WingStation kTailTip{4.5f, -10.61f, -8.76f, 0.91f, 1.1f};
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kWing.size(); ++i) {
            m.push_back(plain_panel(side, kWing[i], kWing[i + 1], kGreen, wing));
        }
        shiden_underside(m, side, kWing, wing);
        // The tailplane's tip starts inside its outer panel, so on its own it shows at every
        // heading.
        m.push_back(plain_panel(side, kTailplane[0], kTailplane[1], kGreen, Part::Tail));
        m.push_back(plain_panel(side, kTailplane[1], kTailplane[2], kGreen, Part::Tail));
        m.push_back(plain_panel(side, kTailTip, kTailplane[3], kGreen, Part::Tail));
        shiden_underside(m, side, kTailplane, Part::Tail);
        // The cannon barrels, gun metal, 0.3 u square (as the Hurricane IIc's), the outer one
        // higher with the wing's rise. The wing's, and gone with it.
        for (const auto& [x, z] :
             {std::array<float, 2>{5.68f, -0.78f}, std::array<float, 2>{6.45f, -0.7f}}) {
            m.push_back(side_box(side, x - 0.15f, x + 0.15f, 6.3f, 7.9f, z - 0.15f, z + 0.15f,
                                 kDark, wing));
        }
        // The long fillet behind the wing's root, and the exhausts down the cowling's side.
        const auto fillet = [side](float bottom, float top, Rgb8 colour) {
            return plan_block(side,
                              {{{1.3f, -2.6f, bottom, top},
                                {1.4f, -2.6f, bottom, top},
                                {2.42f, 0.6f, bottom, top},
                                {1.3f, 0.6f, bottom, top}}},
                              colour, Part::Fuselage);
        };
        m.push_back(fillet(-1.7f, -1.15f, kGreen));
        m.push_back(paint(fillet(-1.7f - kCoat, -1.7f, kMetal)));
        m.push_back(
            paint(side_box(side, 1.4f, 1.82f, 7.2f, 7.65f, -0.55f, 1.1f, kDark, Part::Engine)));
    }
    return m;
}

// ==== end of n1k2 ====
