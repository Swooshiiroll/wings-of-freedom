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

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> a5m4_model() {
    return a2n3_model();
}

// ==== end of a5m4 ====

// ==== Nakajima Ki-27b (`ki27b`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> ki27b_model() {
    return a2n3_model();
}

// ==== end of ki27b ====

// ==== Mitsubishi A6M2 Zero (`a6m2`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> a6m2_model() {
    return a2n3_model();
}

// ==== end of a6m2 ====

// ==== Nakajima Ki-43-I (`ki43`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> ki43_model() {
    return a2n3_model();
}

// ==== end of ki43 ====

// ==== Nakajima Ki-44-II (`ki44`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> ki44_model() {
    return a2n3_model();
}

// ==== end of ki44 ====

// ==== Kawasaki Ki-45 KAI (`ki45`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> ki45_model() {
    return a2n3_model();
}

// ==== end of ki45 ====

// ==== Kawasaki Ki-61-I (`ki61`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> ki61_model() {
    return a2n3_model();
}

// ==== end of ki61 ====

// ==== Mitsubishi A6M5 Zero (`a6m5`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> a6m5_model() {
    return a2n3_model();
}

// ==== end of a6m5 ====

// ==== Nakajima Ki-84-I (`ki84`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> ki84_model() {
    return a2n3_model();
}

// ==== end of ki84 ====

// ==== Kawanishi N1K2-J (`n1k2`) ====

// PLACEHOLDER: the A2N3 stands in until this plane's own model is built.
std::vector<Block> n1k2_model() {
    return a2n3_model();
}

// ==== end of n1k2 ====
