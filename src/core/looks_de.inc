// The unlockable looks of Germany's line: the Ar 65E to the Fw 190D-9 (#290, design/looks/de.md):
// each fighter's Experte (the Ace look on German planes) and Tour Complete look, as the owner
// picked them (WingsOfFreedom-references\paint\unlocks\final-290.md), with their real spinners and
// national insignia (#294). Included by core/fighter.cpp inside its anonymous namespace, after the
// models' helpers; see the contract there.
//
// The paint is the approved drafts' (paint\unlocks\de\looks-de.cpp), ported: every look repaints
// the plain model, recolouring its blocks or adding paint blocks (detail) over them, and never
// moves, adds or removes structure. Two drafts cut structure in two (the Fw 190A-3's winter sides
// and the Bf 110C's spinner tips); here the cut part is a paint block laid a hair proud over the
// whole one. The spinners (Block::spinner) are never repainted by a look's colour map: each look
// sets its own, as the insignia pictures (insignia\pics\insignia-de.cpp) approved them. The
// insignia are those pictures' sets, built with core/insignia's builders. No swastika anywhere.
//
// Colours (RGB). The line's own where it has one: RLM 02 {118, 128, 104}, 63 {162, 166, 154}, 65
// {146, 172, 196}, 70 {40, 50, 38}, 71 {76, 86, 62}, 74 {72, 80, 76}, 75 {112, 110, 120}, 76 {178,
// 192, 198} and the mottles (fighter.cpp); RLM 04 yellow {232, 172, 32}; JG red (RLM 23) {176, 40,
// 36}; the game's white {236, 236, 232} and black {30, 30, 30}; RLM 22 {30, 30, 28}. Estimates
// (est.): winter white {226, 228, 224}; RLM 79 sand {192, 158, 104}; sand with an RLM 80 olive
// mottle {151, 133, 86}; RLM 78 {150, 178, 196}; RLM 24 blue {40, 70, 140}; the Legion Condor's
// green {78, 98, 58}.
//
// Places in u, the model's frame: x out to the right wingtip, y forward, z up (1.3 ft per u).

namespace de_looks {

// ================================================================================================
// COLOURS
// ================================================================================================

constexpr Rgb8 kRlm04{232, 172, 32};        // RLM 04, the ID marks' yellow
constexpr Rgb8 kLkRed{176, 40, 36};         // JG red, RLM 23
constexpr Rgb8 kLkWhite{236, 236, 232};     // the game's white
constexpr Rgb8 kLkBlack{30, 30, 30};        // the game's black
constexpr Rgb8 kLkBlack22{30, 30, 28};      // RLM 22, the exhaust panel's black
constexpr Rgb8 kLkCondorGreen{78, 98, 58};  // est.
constexpr Rgb8 kLkBlue24{40, 70, 140};      // RLM 24, est.
constexpr Rgb8 kLkWinter{226, 228, 224};    // est.
constexpr Rgb8 kLkSand{192, 158, 104};      // RLM 79, est.
constexpr Rgb8 kLkSandMottle{151, 133, 86}; // RLM 79 with an RLM 80 mottle, est.
constexpr Rgb8 kLk78{150, 178, 196};        // RLM 78, est.

// ================================================================================================
// HELPERS (the drafts', renamed only where a look may not move structure)
// ================================================================================================

// A block's extent: x, y, z, and its nearest and farthest |x| from the middle.
struct LkBox {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    float in = 1e9f, out = 0.0f;
};
LkBox lk_box(const Block& b) {
    LkBox k;
    for (const Vec3& c : b.corners) {
        k.x0 = std::min(k.x0, c.x);
        k.x1 = std::max(k.x1, c.x);
        k.y0 = std::min(k.y0, c.y);
        k.y1 = std::max(k.y1, c.y);
        k.z0 = std::min(k.z0, c.z);
        k.z1 = std::max(k.z1, c.z);
        k.in = std::min(k.in, std::abs(c.x));
        k.out = std::max(k.out, std::abs(c.x));
    }
    return k;
}

// What a look never repaints with its marks: the spinners (each look sets its own), the dark parts,
// the glazing and the pilot.
bool lk_keep(const Block& b) {
    const Rgb8 c = b.colour;
    return b.spinner || c == kDark || c == kGlass || c == kLeather || c == kEngineFace ||
           c == kGreyMetal;
}
bool lk_wing(const Block& b) {
    return b.part == Part::LeftWing || b.part == Part::RightWing;
}
bool lk_engine(const Block& b) {
    return b.part == Part::Engine || b.part == Part::Engine2;
}
// A thin plate (a coat or an underside plate): each corner a coat's thickness under its partner
// (corners i and i + 4), whatever the panel's dihedral.
bool lk_thin(const Block& b) {
    float most = 0.0f;
    for (std::size_t i = 0; i < 4; ++i) {
        most = std::max(most, std::abs(b.corners[i + 4].z - b.corners[i].z));
    }
    return most <= kCoat + 0.01f;
}
// A body taper on the middle line (taper_y, bevel, a box across it, a belly plate): corners 0, 1
// (and 4, 5) at one y, 2, 3 (6, 7) at the other, symmetric about x = 0. Fins and wings aren't.
bool lk_body(const Block& b) {
    const auto& c = b.corners;
    const auto same = [](float p, float q) { return std::abs(p - q) < 1e-3f; };
    return same(c[0].y, c[1].y) && same(c[2].y, c[3].y) && same(c[4].y, c[0].y) &&
           same(c[7].y, c[3].y) && !same(c[0].y, c[3].y) && same(c[0].x, -c[1].x) &&
           same(c[3].x, -c[2].x) && std::abs(c[1].x) > 1e-3f && !lk_keep(b);
}
// Body tapers of the fuselage and tail (for bands round the rear fuselage).
bool lk_fuselage(const Block& b) {
    return b.part == Part::Fuselage || b.part == Part::Tail;
}

template <typename Pred> void lk_paint_where(std::vector<Block>& m, Pred pred, Rgb8 colour) {
    for (Block& b : m) {
        if (!lk_keep(b) && pred(b)) {
            b.colour = colour;
        }
    }
}

// Every block of one colour in another (never a spinner).
void lk_map(std::vector<Block>& m, std::initializer_list<std::pair<Rgb8, Rgb8>> map) {
    for (Block& b : m) {
        if (b.spinner) {
            continue;
        }
        for (const auto& [from, to] : map) {
            if (b.colour == from) {
                b.colour = to;
                break;
            }
        }
    }
}

// The rudder (and its pieces) behind the hinge at `hinge`, on the middle line.
bool lk_is_rudder(const Block& b, float hinge) {
    const LkBox k = lk_box(b);
    return b.part == Part::Tail && k.out <= 0.3f && k.y1 <= hinge + 0.01f && k.z1 - k.z0 > 0.3f;
}
void lk_rudder(std::vector<Block>& m, float hinge, Rgb8 colour) {
    lk_paint_where(m, [hinge](const Block& b) { return lk_is_rudder(b, hinge); }, colour);
}

// The slice of a body taper from y `a` to `c` (its corners 0-3 and 4-7 run from c[0].y to c[3].y).
Block lk_slice(const Block& b, float a, float c) {
    const auto& k = b.corners;
    const float y0 = k[0].y;
    const float y1 = k[3].y;
    const float fa = (a - y0) / (y1 - y0);
    const float fc = (c - y0) / (y1 - y0);
    Block s = b;
    for (const std::size_t o : {std::size_t{0}, std::size_t{4}}) {
        s.corners[o + 0] = mix(k[o + 0], k[o + 3], fa);
        s.corners[o + 1] = mix(k[o + 1], k[o + 2], fa);
        s.corners[o + 3] = mix(k[o + 0], k[o + 3], fc);
        s.corners[o + 2] = mix(k[o + 1], k[o + 2], fc);
    }
    return s;
}

// A band: one colour from y0 to y1.
struct LkRing {
    float y0;
    float y1;
    Rgb8 colour;
};

// Bands round a body: a slice of each body taper `which` picks between each band's y0 and y1,
// pushed `proud` out from the middle line and from the block's own middle height, in the band's
// colour (paint). `depth` > 0 keeps only its top that deep (a spine); `zmax` cuts it off above.
template <typename Which>
void lk_rings(std::vector<Block>& m, std::initializer_list<LkRing> rings, Which which,
              float depth = 0.0f, float zmax = 1e9f, float proud = 0.03f) {
    const std::size_t n = m.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Block b = m[i];
        if (!lk_body(b) || !which(b)) {
            continue;
        }
        const float lo = std::min(b.corners[0].y, b.corners[3].y);
        const float hi = std::max(b.corners[0].y, b.corners[3].y);
        for (const LkRing& r : rings) {
            const float a = std::max(lo, std::min(r.y0, r.y1));
            const float c = std::min(hi, std::max(r.y0, r.y1));
            if (c - a < 0.01f) {
                continue;
            }
            Block s = lk_slice(b, a, c);
            float mid = 0.0f;
            for (const Vec3& p : s.corners) {
                mid += p.z * 0.125f;
            }
            for (Vec3& p : s.corners) {
                if (std::abs(p.x) > 1e-4f) {
                    p.x += p.x > 0.0f ? proud : -proud;
                }
                p.z += p.z > mid ? proud : -proud;
            }
            if (depth > 0.0f) {
                for (std::size_t j = 0; j < 4; ++j) {
                    s.corners[j].z = std::max(s.corners[j].z, s.corners[j + 4].z - depth);
                }
            }
            if (zmax < 1e8f) {
                if (lk_box(s).z0 >= zmax) {
                    continue;
                }
                for (Vec3& p : s.corners) {
                    p.z = std::min(p.z, zmax);
                }
            }
            s.colour = r.colour;
            m.push_back(paint(s));
        }
    }
}

// A wing's tip panels from `from` out (their whole panel blocks: the structure on top if `top`,
// its underside plate in `under_colour` if `under`), recoloured.
void lk_tips(std::vector<Block>& m, float from, Rgb8 colour, bool top, bool under,
             Rgb8 under_colour) {
    for (Block& b : m) {
        if (!lk_wing(b) || lk_keep(b) || lk_box(b).in < from - 0.01f) {
            continue;
        }
        if (!b.detail && top) {
            b.colour = colour;
        } else if (b.detail && under && lk_thin(b) && b.colour == under_colour) {
            b.colour = colour;
        }
    }
}

// Plates on every wing panel (a plan block: corners 0 and 3 at its root, 1 and 2 at its tip; 0-3
// its underside, 4-7 its top), clipped to x0..x1 out: on its top a coat over it (over any patch),
// or under it a coat under its own underside plate, kept `kUnderInset` inside its edges.
void lk_plates(std::vector<Block>& m, float x0, float x1, Rgb8 colour, bool top) {
    const std::size_t n = m.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Block b = m[i];
        if (!lk_wing(b) || b.detail || lk_keep(b)) {
            continue;
        }
        const auto& c = b.corners;
        const float root = std::abs(c[0].x);
        const float tip = std::abs(c[1].x);
        if (tip - root < 0.05f || std::abs(std::abs(c[3].x) - root) > 1e-3f) {
            continue;
        }
        const float inset = top ? 0.0f : kUnderInset;
        const float a = std::max(x0, root);
        const float e = std::min(x1, tip - (x1 >= tip ? inset : 0.0f));
        if (e - a < 0.05f) {
            continue;
        }
        const std::size_t o = top ? 4 : 0;
        const auto along = [&](std::size_t p, std::size_t q, float x) {
            return mix(c[o + p], c[o + q], (x - root) / (tip - root));
        };
        std::array<Vec3, 4> f{along(0, 1, a), along(0, 1, e), along(3, 2, e), along(3, 2, a)};
        if (!top) {
            for (std::size_t j = 0; j < 4; ++j) {
                f[j].y += j < 2 ? inset : -inset;
            }
        }
        const float lift0 = top ? kCoat : -2.0f * kCoat;
        const float lift1 = top ? 2.0f * kCoat : -kCoat;
        Block k = b;
        for (std::size_t j = 0; j < 4; ++j) {
            k.corners[j] = {f[j].x, f[j].y, f[j].z + lift0};
            k.corners[j + 4] = {f[j].x, f[j].y, f[j].z + lift1};
        }
        k.colour = colour;
        m.push_back(paint(k));
    }
}

// A plate on the flat side (-1 the left) of a body whose half-width at y is `half(y)`: its corners
// (y, z) going round (back-bottom, front-bottom, front-top, back-top), `proud` out of it.
template <typename Half>
Block lk_side_quad(float side, const Half& half, const std::array<std::array<float, 2>, 4>& yz,
                   Rgb8 colour, Part part, float proud = 0.03f) {
    Block k;
    for (std::size_t i = 0; i < 4; ++i) {
        const float h = half(yz[i][0]);
        const float a = side * (h + 0.005f);
        const float b = side * (h + proud);
        k.corners[i] = {std::min(a, b), yz[i][0], yz[i][1]};
        k.corners[i + 4] = {std::max(a, b), yz[i][0], yz[i][1]};
    }
    k.colour = colour;
    k.part = part;
    return paint(k);
}

// Each block `pred` picks painted `colour` from `share` of the way up it (its vertical edges,
// corners i to i + 4) to its top: that part of it as paint, its sides `proud` out from the middle
// line. (The draft cut the block itself in two, the upper part a new colour; a look may not move
// structure, so here the upper part is laid over it.)
template <typename Pred>
void lk_upper(std::vector<Block>& m, Pred pred, float share, Rgb8 colour, float proud = 0.02f) {
    const std::size_t n = m.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (lk_keep(m[i]) || !pred(m[i])) {
            continue;
        }
        Block upper = m[i];
        for (std::size_t j = 0; j < 4; ++j) {
            upper.corners[j] = mix(m[i].corners[j], m[i].corners[j + 4], share);
        }
        for (Vec3& p : upper.corners) {
            if (std::abs(p.x) > 1e-4f) {
                p.x += p.x > 0.0f ? proud : -proud;
            }
        }
        upper.colour = colour;
        m.push_back(paint(upper));
    }
}

// A belly plate under every body taper and wing panel `pred` picks (a biplane's or a new finish's
// underside).
template <typename Pred> void lk_bellies(std::vector<Block>& m, Pred pred, Rgb8 colour) {
    const std::size_t n = m.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Block b = m[i];
        if (!b.detail && !lk_keep(b) && pred(b)) {
            belly(m, b, colour);
        }
    }
}

// A plate of paint on one side (-1 the left) of a body taper, a hair proud of it: from y0, where
// the body is h0 either side of the middle, to y1 (h1 there), and from z0 up to z1.
Block lk_side_plate(float side, float y0, float h0, float y1, float h1, float z0, float z1,
                    Rgb8 colour, Part part) {
    constexpr float kProud = 0.03f;
    const float a0 = side * (h0 + 0.01f);
    const float b0 = side * (h0 + kProud);
    const float a1 = side * (h1 + 0.01f);
    const float b1 = side * (h1 + kProud);
    Block k;
    k.corners = {{{a0, y0, z0},
                  {b0, y0, z0},
                  {b1, y1, z0},
                  {a1, y1, z0},
                  {a0, y0, z1},
                  {b0, y0, z1},
                  {b1, y1, z1},
                  {a1, y1, z1}}};
    k.colour = colour;
    k.part = part;
    return paint(k);
}

// A patch of paint on top of a flat surface at height z, from four points seen from above.
Block lk_top_patch(float side, const std::array<std::array<float, 2>, 4>& xy, float z, Rgb8 colour,
                   Part part) {
    std::array<PlanPoint, 4> p{};
    for (std::size_t i = 0; i < 4; ++i) {
        p[i] = {xy[i][0], xy[i][1], z, z + kCoat};
    }
    return paint(plan_block(side, p, colour, part));
}

// ---- Spinners -----------------------------------------------------------------------------------

// Every spinner (or hub) in `colour`, the scheme's own.
void lk_spinner(std::vector<Block>& m, Rgb8 colour) {
    for (Block& b : m) {
        if (b.spinner) {
            b.colour = colour;
        }
    }
}

// Each spinner's front, from `share` of its length (from its back plate) to its tip, in `colour`:
// a slice of the spinner as paint, a hair proud of it all round and ahead of its tip, so the
// spinner itself (the structure, in the hub's colour) keeps its place. A taper_y's corners 0, 1,
// 4, 5 are its back, 2, 3, 6, 7 its front.
void lk_spinner_tip(std::vector<Block>& m, float share, Rgb8 colour) {
    constexpr float kProud = 0.01f;
    const std::size_t n = m.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!m[i].spinner) {
            continue;
        }
        const Block b = m[i];
        const float y0 = b.corners[0].y;
        const float y1 = b.corners[3].y;
        Block s = lk_slice(b, y0 + (y1 - y0) * share, y1);
        for (const std::array<std::size_t, 4>& end :
             {std::array<std::size_t, 4>{0, 1, 4, 5}, std::array<std::size_t, 4>{2, 3, 6, 7}}) {
            float cx = 0.0f;
            float cz = 0.0f;
            for (const std::size_t j : end) {
                cx += s.corners[j].x * 0.25f;
                cz += s.corners[j].z * 0.25f;
            }
            for (const std::size_t j : end) {
                Vec3& p = s.corners[j];
                p.x += p.x > cx ? kProud : -kProud;
                p.z += p.z > cz ? kProud : -kProud;
                if (end[0] == 2) {
                    p.y += kProud;
                }
            }
        }
        s.spinner = false;
        s.colour = colour;
        m.push_back(paint(s));
    }
}

// ================================================================================================
// ARADO Ar 65E (ar65). Plain (c): RLM 02 all over; spinner RLM 02.
// ================================================================================================

// Experte: (a) 1940-42 ID marks: the cowl (y 6.5 to 8.85) and both rudder pieces (aft of the
// hinge, y -9.27) RLM 04 yellow. Spinner RLM 70 (est.).
void ar65_a(std::vector<Block>& m) {
    lk_paint_where(m, [](const Block& b) { return lk_engine(b) && lk_box(b).y0 >= 6.4f; }, kRlm04);
    lk_rudder(m, -9.27f, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: N1 Eastern Front glider tug, 1942-43 (tentative): RLM 70 and 71 (est.) in a
// splinter above, the panels and sides swapping, RLM 65 plates under the fuselage and both wings;
// an RLM 04 band round the rear fuselage ahead of the tailplane, y -6.9 to -5.7 (1.2 u, est.);
// RLM 04 under the lower wing's outer 1.5 u (x 10.0 out, est.). Spinner RLM 70 (est.).
void ar65_n1(std::vector<Block>& m) {
    for (Block& b : m) {
        if (b.colour != kRlm02 || b.spinner) {
            continue;
        }
        const LkBox k = lk_box(b);
        const bool right = k.x1 > -k.x0;
        if (lk_wing(b)) {
            b.colour = (right != (k.in >= 10.4f)) ? kRlm70 : kRlm71; // tips swap
        } else if (b.part == Part::Tail && k.out > 0.5f) {
            b.colour = right ? kRlm71 : kRlm70; // the tailplane, one colour a side
        } else {
            b.colour = (k.y1 <= 0.7f && k.y0 >= -3.1f && k.z0 > 2.4f) ? kRlm70 : kRlm71; // hump 70
        }
    }
    lk_bellies(m, [](const Block& b) { return lk_wing(b) || lk_body(b); }, kRlm65);
    lk_rings(m, {{-6.9f, -5.7f, kRlm04}}, lk_fuselage);
    lk_plates(m, 10.0f, 11.5f, kRlm04, false);
    lk_spinner(m, kRlm70);
}

// ================================================================================================
// HEINKEL He 51B (he51b). Plain (c2): RLM 02 all over; spinner RLM 02.
// ================================================================================================

// Experte: (a) 1940-42 ID marks: the cowl (y 6.5 to 9.35) and both rudder pieces (aft of the
// hinge, y -8.4) yellow. Spinner RLM 70 (est.).
void he51b_a(std::vector<Block>& m) {
    lk_paint_where(m, [](const Block& b) { return lk_engine(b) && lk_box(b).y0 >= 6.4f; }, kRlm04);
    lk_rudder(m, -8.4f, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: (b2) Legion Condor: green blotches {78, 98, 58} (est.) over RLM 02 (two on each
// upper wing, one on each lower wing, one on each side of the fuselage, of the rear body and of
// the fin, one on the fuselage top under the upper wing); the rudder and both wingtip pieces (upper
// x 11 to 13.88, lower x 10 to 10.85) white. Spinner RLM 02 (est.).
void he51b_b2(std::vector<Block>& m) {
    lk_rudder(m, -8.4f, kLkWhite);
    lk_paint_where(
        m, [](const Block& b) { return lk_wing(b) && !b.detail && lk_box(b).in >= 9.99f; },
        kLkWhite);
    constexpr float ut = 3.32f + kBiplaneUpper * 0.5f;
    constexpr float lt = -0.575f + kBiplaneLower * 0.5f;
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        m.push_back(lk_top_patch(side, {{{2.0f, 2.2f}, {5.5f, 2.6f}, {5.0f, 5.4f}, {2.6f, 5.8f}}},
                                 ut, kLkCondorGreen, wing));
        m.push_back(lk_top_patch(side, {{{7.5f, 3.6f}, {10.5f, 2.5f}, {10.8f, 5.0f}, {8.0f, 6.0f}}},
                                 ut, kLkCondorGreen, wing));
        m.push_back(lk_top_patch(side, {{{3.5f, 2.3f}, {6.5f, 2.5f}, {6.0f, 4.4f}, {4.0f, 4.3f}}},
                                 lt, kLkCondorGreen, wing));
        m.push_back(lk_side_plate(side, 1.0f, 1.08f, 4.0f, 1.05f, 0.2f, 1.6f, kLkCondorGreen,
                                  Part::Fuselage));
        m.push_back(lk_side_plate(side, -4.0f, 0.70f, -1.5f, 0.95f, -0.2f, 1.3f, kLkCondorGreen,
                                  Part::Tail));
        m.push_back(
            lk_side_plate(side, -7.6f, 0.2f, -6.6f, 0.2f, 2.3f, 3.2f, kLkCondorGreen, Part::Tail));
    }
    m.push_back(lk_top_patch(1.0f, {{{-0.6f, 3.4f}, {0.5f, 3.2f}, {0.7f, 5.6f}, {-0.5f, 5.2f}}},
                             2.1f, kLkCondorGreen, Part::Fuselage));
    lk_spinner(m, kRlm02);
}

// ================================================================================================
// MESSERSCHMITT Bf 109B (bf109b). Plain (c): RLM 70 and 71 over 65; spinner RLM 70.
// ================================================================================================

// The black panel round the exhausts {30, 30, 28}, each side (y 6.5 to 9.35, z -0.4 to 0.35).
void lk_bf109b_exhaust_panel(std::vector<Block>& m) {
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(
            lk_side_plate(side, 6.5f, 0.94f, 9.35f, 0.87f, -0.4f, 0.35f, kLkBlack22, Part::Engine));
    }
}

// Experte: N1 2.J/88 B-2, Spain 1937-38: the plain splinter; white wingtips, the outer 1.5 u
// (x 10.96 out, est.) top and bottom; the rudder white; the black exhaust panel. Spinner RLM 70
// (est.).
void bf109b_n1(std::vector<Block>& m) {
    lk_plates(m, 10.96f, 99.0f, kLkWhite, true);
    lk_plates(m, 10.96f, 99.0f, kLkWhite, false);
    lk_rudder(m, -9.27f, kLkWhite);
    lk_bf109b_exhaust_panel(m);
    lk_spinner(m, kRlm70);
}

// Tour Complete: (b2) Legion Condor 1937: RLM 63 {162, 166, 154} on every upper surface, 65
// below; the outer wing panels (x 11.8 to 12.46) white top and bottom; the rudder white; the black
// exhaust panel. Spinner RLM 70 (est.).
void bf109b_b2(std::vector<Block>& m) {
    lk_map(m, {{kRlm70, kRlm63}, {kRlm71, kRlm63}});
    lk_tips(m, 11.8f, kLkWhite, true, true, kRlm65);
    lk_rudder(m, -9.27f, kLkWhite);
    lk_bf109b_exhaust_panel(m);
    lk_spinner(m, kRlm70);
}

// ================================================================================================
// MESSERSCHMITT Bf 109E-3 (bf109e3). Plain (b): RLM 71/02 over 65, mottled sides; spinner RLM 70.
// ================================================================================================

// The 1940 ID marks, (a): the nose and cowling yellow all round from the firewall (y 6.42) to the
// spinner (10.02), the oil cooler under it too; the rudder (aft of the hinge, y -9.27) and its horn
// balance over the fin.
void lk_bf109e3_yellow(std::vector<Block>& m) {
    lk_paint_where(m, lk_engine, kRlm04);
    lk_rudder(m, -9.27f, kRlm04);
    lk_paint_where(
        m,
        [](const Block& b) {
            const LkBox k = lk_box(b);
            return b.part == Part::Tail && b.detail && k.out <= 0.3f && k.z0 >= 3.39f;
        },
        kRlm04); // the horn
}

// Experte: (c) Mid-August 1940: (a)'s nose and rudder, and the wingtips yellow, top and bottom
// (every wing block from x 11.5 out). Spinner RLM 70 (est.).
void bf109e3_c(std::vector<Block>& m) {
    lk_bf109e3_yellow(m);
    lk_paint_where(m, [](const Block& b) { return lk_wing(b) && lk_box(b).in > 11.5f; }, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: N2 Franzisket's E-7 trop, Libya, June 1941, on the E-3's airframe (paint only):
// RLM 79 sand above (the splinter's 71) with an RLM 80 olive mottle (the splinter's 02 as sand
// mottled with olive, est.); RLM 78 underneath and up the sides (65 and the mottle); the cowling
// yellow all round, as (a)'s nose, and the rudder and horn; a white band round the rear fuselage
// ahead of the tailplane, y -7.4 to -6.2 (1.2 u, est.). Spinner yellow (the source: "yellow engine
// cowling, spinner, and rudder").
void bf109e3_n2(std::vector<Block>& m) {
    lk_map(m, {{kRlm71, kLkSand}, {kRlm02, kLkSandMottle}, {kRlm65, kLk78}, {kRlm65Mottle, kLk78}});
    lk_bf109e3_yellow(m);
    lk_rings(m, {{-7.4f, -6.2f, kLkWhite}}, lk_fuselage);
    lk_spinner(m, kRlm04);
}

// ================================================================================================
// MESSERSCHMITT Bf 110C (bf110c). Plain (b): its researched factory finish, RLM 71 and 02 over 65,
// the sides 65 mottled; spinners RLM 70 (est.).
// ================================================================================================

// Experte: N4 9./ZG 26, Trapani, Sicily, spring 1941 (Eduard's Bf 110D-2 W.Nr. 3406; 9./ZG 26's
// Bf 110Cs of 1941 in RLM 74/75/76 with 74 mottling, Superscale 48-877): RLM 74 and 75 (in 71's and
// 02's places) over 76, the sides the 76 mottle; the whole nose yellow (the MG 17 bay, y 10.6 to
// 15.29, all round); a white band round the rear fuselage, y -11.2 to -9.7 (1.5 u, est.); a yellow
// horizontal stripe across each rudder, z 1.2 to 1.8 (est.). Spinners RLM 70 (est.: not given).
// The rooster and ladybird emblems are left off.
void bf110c_n4(std::vector<Block>& m) {
    lk_map(m, {{kDunkelgruen, kRlm74},
               {kGrau02, kRlm75},
               {kHellblau, kRlm76},
               {kRlm65Mottle, kRlm76Mottle}});
    lk_paint_where(
        m,
        [](const Block& b) {
            return b.part == Part::Fuselage && lk_body(b) && b.corners[0].y >= 10.59f &&
                   b.corners[3].y >= 10.59f;
        },
        kRlm04);
    lk_rings(m, {{-11.2f, -9.7f, kLkWhite}}, lk_fuselage);
    for (const float side : {-1.0f, 1.0f}) {
        const auto [in, out] = across(side, 5.33f, 6.07f);
        m.push_back(paint(side_profile(
            in, out, {{{-14.8f, 1.2f}, {-13.85f, 1.2f}, {-13.85f, 1.8f}, {-14.61f, 1.8f}}}, kRlm04,
            Part::Tail)));
    }
    lk_spinner(m, kRlm70);
}

// Tour Complete: N3 Night fighter, 1940-41 (1./NJG 3's Bf 110C-4 L1+DH, Benghazi, May 1941; NJG
// 1's first black Bf 110s from 1940, Falck's G9+GA): black {30, 30, 30} all over (est.; a smooth
// black lacquer, called RLM 22 from November 1941), every camouflage colour; a white band over the
// top half of the rear fuselage, y -10.4 to -8.9 (1.5 u, est.; the top 1.0 u of the body).
// Spinners RLM 70 tipped white, the Staffel colour: each spinner (y 11.62 to its tip at 12.68)
// white from y 12.3 (est.). Codes, the owl badge and the outlined letter are left off.
void bf110c_n3(std::vector<Block>& m) {
    lk_map(m, {{kDunkelgruen, kLkBlack},
               {kGrau02, kLkBlack},
               {kHellblau, kLkBlack},
               {kRlm65Mottle, kLkBlack}});
    lk_rings(m, {{-10.4f, -8.9f, kLkWhite}}, lk_fuselage, 1.0f);
    lk_spinner(m, kRlm70);
    lk_spinner_tip(m, (12.3f - 11.62f) / (12.68f - 11.62f), kLkWhite);
}

// ================================================================================================
// MESSERSCHMITT Bf 109F-4 (bf109f4). Plain (b): RLM 74/75 over 76, mottled sides; spinner RLM 70.
// The nose coats run y 5.4 to 10.09; the rudder is behind the hinge (y -9.63, its foot to -9.3).
// ================================================================================================

// The Eastern Front's band round the rear body, y -7.0 to -5.7.
void lk_bf109f_band(std::vector<Block>& m, Rgb8 colour) {
    lk_rings(m, {{-7.0f, -5.7f, colour}}, lk_fuselage);
}
// The wingtips' undersides (the tip panels' 76 plates, x 10.6 out).
void lk_bf109f_under_tips(std::vector<Block>& m, Rgb8 colour) {
    lk_tips(m, 10.59f, colour, false, true, kRlm76);
}

// Experte: (d) Yellow motor-nose (picked before #289): the whole nose yellow (y 5.4 to the
// spinner), the oil cooler and the supercharger intake too, and the rudder. Spinner RLM 70 (est.).
void bf109f4_d(std::vector<Block>& m) {
    lk_paint_where(m, lk_engine, kRlm04);
    lk_rudder(m, -9.29f, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: N2 Kath's winter F-4, Stab/JG 54, December 1941: the upper surfaces and sides
// white {226, 228, 224} (74, 75 and the mottle), painted round the markings; the Eastern Front
// marks: the band (y -7.0 to -5.7) and the wingtip undersides, and the rudder, yellow. Spinner
// RLM 70 (est.).
void bf109f4_n2(std::vector<Block>& m) {
    lk_map(m, {{kRlm74, kLkWinter}, {kRlm75, kLkWinter}, {kRlm76Mottle, kLkWinter}});
    lk_bf109f_band(m, kRlm04);
    lk_bf109f_under_tips(m, kRlm04);
    lk_rudder(m, -9.29f, kRlm04);
    lk_spinner(m, kRlm70);
}

// ================================================================================================
// FOCKE-WULF Fw 190A-3 (fw190a3). Plain (b): RLM 74/75 over 76 with 75 patches; spinner RLM 70.
// ================================================================================================

// Experte: (c) Yellow cowling (picked before #289): the whole cowling and the rudder (aft of the
// hinge, y -9.62) yellow. Spinner RLM 70 (est.).
void fw190a3_c(std::vector<Block>& m) {
    lk_paint_where(m, lk_engine, kRlm04);
    lk_rudder(m, -9.62f, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: N2 JG 54 "Grünherz" winter, 1942-43: white {226, 228, 224} all over the upper
// surfaces (74, 75) and the sides (the fuselage's 76 coats white from 40 % of their height up;
// the fin and rudder white), the cowling's lower third and the undersides 76, painted round the
// markings; the Eastern Front marks: a yellow band round the rear fuselage ahead of the tailplane,
// y -7.1 to -5.9 (1.2 u, est.), and yellow under the wingtips, the outer 1.5 u (the tip panels' 76
// plates from x 11.7 out). Spinner RLM 70 (est.).
void fw190a3_n2(std::vector<Block>& m) {
    lk_upper(
        m,
        [](const Block& b) {
            return lk_fuselage(b) && lk_body(b) && !b.detail && b.colour == kRlm76;
        },
        0.4f, kLkWinter);
    lk_map(m, {{kRlm74, kLkWinter}, {kRlm75, kLkWinter}});
    lk_paint_where(
        m,
        [](const Block& b) {
            return b.part == Part::Tail && lk_box(b).out <= 0.3f && b.colour == kRlm76;
        },
        kLkWinter);
    lk_rings(m, {{-7.1f, -5.9f, kRlm04}}, lk_fuselage);
    lk_tips(m, 11.69f, kRlm04, false, true, kRlm76);
    lk_spinner(m, kRlm70);
}

// ================================================================================================
// JUNKERS Ju 87D (ju87d). Plain (b): its researched factory finish, RLM 70 and 71 over 65; spinner
// RLM 70.
// ================================================================================================

// The Eastern Front's marks: a band round the fuselage y -8.4 to -7.6, and under the wingtips
// from x 15.5 out.
void lk_ju87_east(std::vector<Block>& m, Rgb8 colour) {
    lk_rings(m, {{-8.4f, -7.6f, colour}}, lk_fuselage);
    lk_plates(m, 15.5f, 99.0f, colour, false);
}

// Experte: (d) 1942 Eastern Front: (a)'s yellow cowling (all round, y 6.9 to 12.45, the under-pan
// and the oil-cooler scoop too) and rudder (behind the hinge, y -12.3), a yellow fuselage band (y
// -8.4 to -7.6) and yellow under the wingtips (x 15.5 out). Spinner RLM 70 (est.).
void ju87d_d(std::vector<Block>& m) {
    lk_paint_where(
        m,
        [](const Block& b) {
            return lk_engine(b) && std::min(b.corners[0].y, b.corners[3].y) >= 6.89f;
        },
        kRlm04);
    lk_rudder(m, -12.3f, kRlm04);
    lk_ju87_east(m, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: N1 Winter white, Russia, 1941-43: white distemper {226, 228, 224} over the
// splinter (70 and 71, everywhere: the fin, rudder, spats and gear legs too), 65 underneath,
// painted round the markings; the band and underwing tips yellow, as (d). The worn 70/71 showing
// through is left off (it doesn't read). Spinner RLM 70 (est.).
void ju87d_n1(std::vector<Block>& m) {
    lk_map(m, {{kRlm70, kLkWinter}, {kRlm71, kLkWinter}});
    lk_ju87_east(m, kRlm04);
    lk_spinner(m, kRlm70);
}

// ================================================================================================
// MESSERSCHMITT Bf 109G-6 (bf109g6). Plain (c): as the F-4's, with the MG 131 bulges in RLM 74;
// spinner RLM 70.
// ================================================================================================

bool lk_g6_bulge(const Block& b) {
    return lk_engine(b) && b.colour == kRlm74 && lk_box(b).y1 <= 6.15f;
}

// Experte: (a) 1940-42 ID marks (picked before #289): the whole nose yellow (y 5.4 to the spinner,
// the oil cooler and intake too) and the rudder, the MG 131 bulges left RLM 74. Spinner RLM 70
// (est.).
void bf109g6_a(std::vector<Block>& m) {
    lk_paint_where(m, [](const Block& b) { return lk_engine(b) && !lk_g6_bulge(b); }, kRlm04);
    lk_rudder(m, -9.29f, kRlm04);
    lk_spinner(m, kRlm70);
}

// Tour Complete: N3 Hartmann's black tulip, I./JG 53, February 1945: the upper surfaces washable
// white {226, 228, 224} (74 and 75; the mottled sides left); the nose behind the spinner black (a
// band y 8.2 to 10.09) with pointed petals reaching back 1.65 u along the cowling to y 6.6 (two a
// side, each about 1 u across at its foot, and one on top, est.), outlined white (a white band y
// 7.9 to 8.2 and white petals 0.3 u bigger under the black ones). Spinner RLM 70 (est.).
void bf109g6_n3(std::vector<Block>& m) {
    lk_map(m, {{kRlm74, kLkWinter}, {kRlm75, kLkWinter}});
    const auto nose = [](const Block& b) { return lk_engine(b) && !lk_g6_bulge(b); };
    lk_rings(m, {{7.9f, 8.2f, kLkWhite}, {8.2f, 10.09f, kLkBlack}}, nose);
    // The cowling's section at y (bf109f_nose: its firewall at 5.4, its nose at 9.0).
    const auto cowl = [](float y) {
        return section_at(5.4f, {1.02f, -1.36f, 1.29f}, 9.0f, {0.93f, -1.15f, 0.91f}, y);
    };
    const auto half = [&cowl](float y) { return cowl(y).half; };
    // The white petals first, 0.3 u bigger, then the black ones over them.
    struct Petals {
        float grow;
        Rgb8 colour;
        float proud;
    };
    for (const Petals& p : {Petals{0.3f, kLkWhite, 0.05f}, Petals{0.0f, kLkBlack, 0.07f}}) {
        const float back = 6.6f - p.grow;
        for (const float side : {-1.0f, 1.0f}) {
            for (const float mid : {0.4f, -0.6f}) {
                const float hw = 0.48f + p.grow * 0.5f;
                m.push_back(lk_side_quad(side, half,
                                         {{{back, mid - 0.03f},
                                           {8.25f, mid - hw},
                                           {8.25f, mid + hw},
                                           {back, mid + 0.03f}}},
                                         p.colour, Part::Engine, p.proud));
            }
        }
        const float hw = 0.6f + p.grow * 0.5f;
        const float lift = p.proud;
        const auto at = [&cowl, lift](float x, float y) {
            return PlanPoint{x, y, cowl(y).top - 0.02f + lift, cowl(y).top + kCoat + lift};
        };
        m.push_back(paint(
            plan_block(1.0f, {{at(-0.05f, back), at(0.05f, back), at(hw, 8.25f), at(-hw, 8.25f)}},
                       p.colour, Part::Engine)));
    }
    lk_spinner(m, kRlm70);
}

// ================================================================================================
// FOCKE-WULF Fw 190A-8 (fw190a8), Fw 190F-8 (fw190f8), Fw 190D-9 (fw190d9) (late_fw190_build).
// Plain (c): the cowling 76 below its top chamfer, the chamfer the scheme's first colour (74, the
// D-9's 81); the cheeks and the D-9's scoop 76; the rudder 76. Spinners RLM 70.
// ================================================================================================

// (a) 1940-42 ID marks, every late Fw 190's Experte: the whole cowling (lip to firewall), the
// A-8's and F-8's cheeks, the D-9's starboard scoop and the rudder (aft of the hinge) yellow.
// Spinner RLM 70 (est.).
void lk_late_fw_a(std::vector<Block>& m, float hinge) {
    lk_paint_where(m, lk_engine, kRlm04);
    lk_rudder(m, hinge, kRlm04);
    lk_spinner(m, kRlm70);
}

// Fw 190A-8 ---------------------------------------------------------------------------------------

// Experte: (a) yellow cowling (picked before #289), the rudder aft of y -9.6.
void fw190a8_a(std::vector<Block>& m) {
    lk_late_fw_a(m, kFw190A8.cone_y);
}

// Tour Complete: N3 12./JG 5, Herdla, spring 1945 (W.Nr. 350189): the plain look; a yellow and
// black Reich Defence band, 2.27 u (0.9 m) where JG 1's is (y -7.22 to -4.95), the yellow forward
// (y -6.085 to -4.95) and the black behind (-7.22 to -6.085); a blue ring round the cowling's front
// lip, 0.5 u (y 9.26 to 9.76, est.). Spinner blue, RLM 24 (est.: the source's "blue spinner, blue
// cowl ring").
void fw190a8_n3(std::vector<Block>& m) {
    lk_rings(m, {{-6.085f, -4.95f, kRlm04}, {-7.22f, -6.085f, kLkBlack}}, lk_fuselage);
    lk_rings(m, {{9.26f, 9.76f, kLkBlue24}}, lk_engine);
    lk_spinner(m, kLkBlue24);
}

// Fw 190F-8 ---------------------------------------------------------------------------------------

// Experte: (a) yellow cowling (lip y 9.73 to firewall 6.75), the cheeks and the rudder (aft of the
// hinge, y -9.6).
void fw190f8_a(std::vector<Block>& m) {
    lk_late_fw_a(m, kFw190F8.cone_y);
}

// Tour Complete: N1 Winter, Stab I./SG 2, Hungary, 1944-45: the RLM 74/75 upper surfaces
// overpainted white {226, 228, 224}, painted round the markings; the 1944 East's yellow marks
// (est.): the cowling below z -0.5 (the lower chamfer), a yellow band 40 cm wide round the rear
// fuselage, y -7.25 to -6.25 (Luftflotte 4's order), and yellow under the wingtips (the tip
// panels' 76 plates, x 11.7 out). Spinner RLM 70 (est.).
void fw190f8_n1(std::vector<Block>& m) {
    lk_map(m, {{kRlm74, kLkWinter}, {kRlm75, kLkWinter}});
    lk_paint_where(
        m, [](const Block& b) { return lk_engine(b) && !b.detail && b.colour == kRlm76; }, kRlm04);
    lk_rings(m, {{-7.25f, -6.25f, kRlm04}}, lk_fuselage);
    lk_tips(m, kFw190F8.wing[2].x - 0.01f, kRlm04, false, true, kRlm76);
    lk_spinner(m, kRlm70);
}

// Fw 190D-9 ---------------------------------------------------------------------------------------

// Experte: (a) yellow cowling (picked before #289): the cowling from the radiator's lip to the
// firewall, the starboard scoop and the rudder.
void fw190d9_a(std::vector<Block>& m) {
    lk_late_fw_a(m, kFw190D9.cone_y);
}

// Tour Complete: N1 JV 44's "Papageienstaffel", April-May 1945: the plain RLM 81/82 above; red
// {176, 40, 36} (est.) over the whole lower surfaces (the wings' and tailplanes' undersides, plates
// under the fuselage and the cowling), with uneven white stripes across them, 0.5-1 u wide and
// 1-2 u apart (est.): across each wing's underside (different on the two wings) and round the
// belly. Reads only banked. Spinner RLM 70, its front half yellow (the source: "the spinner front
// yellow"; how far, est.).
void fw190d9_n1(std::vector<Block>& m) {
    lk_tips(m, 0.0f, kLkRed, false, true, kRlm76);
    lk_bellies(
        m,
        [](const Block& b) {
            return (lk_body(b) && b.colour == kRlm76) ||
                   (b.part == Part::Tail && lk_box(b).out > 1.0f && !lk_wing(b));
        },
        kLkRed);
    // The stripes across the wings' undersides, a coat under the red: uneven, as painted.
    struct Stripe {
        float side;
        float x0;
        float x1;
    };
    const std::size_t n = m.size();
    for (const Stripe& s :
         {Stripe{1.0f, 2.0f, 2.8f}, Stripe{1.0f, 4.3f, 4.9f}, Stripe{1.0f, 6.2f, 7.1f},
          Stripe{1.0f, 8.6f, 9.2f}, Stripe{1.0f, 10.4f, 11.2f}, Stripe{1.0f, 12.3f, 12.8f},
          Stripe{-1.0f, 1.7f, 2.3f}, Stripe{-1.0f, 3.7f, 4.6f}, Stripe{-1.0f, 5.9f, 6.5f},
          Stripe{-1.0f, 7.8f, 8.8f}, Stripe{-1.0f, 10.0f, 10.6f}, Stripe{-1.0f, 11.9f, 12.7f}}) {
        std::vector<Block> one;
        for (std::size_t i = 0; i < n; ++i) {
            const LkBox k = lk_box(m[i]);
            if (lk_wing(m[i]) && (s.side > 0.0f ? k.x1 > 0.0f : k.x0 < 0.0f)) {
                one.push_back(m[i]);
            }
        }
        const std::size_t before = one.size();
        lk_plates(one, s.x0, s.x1, kLkWhite, false);
        m.insert(m.end(), one.begin() + static_cast<std::ptrdiff_t>(before), one.end());
    }
    // Round the belly: white slices of the red belly plates, pushed under them.
    lk_rings(m,
             {{2.0f, 2.8f, kLkWhite},
              {-1.4f, -0.6f, kLkWhite},
              {-4.6f, -3.9f, kLkWhite},
              {-7.4f, -6.8f, kLkWhite}},
             [](const Block& b) { return b.detail && b.colour == kLkRed; });
    lk_spinner(m, kRlm70);
    lk_spinner_tip(m, 0.5f, kRlm04);
}

// ================================================================================================
// INSIGNIA (insignia\de.md; the sets the pictures approved, insignia\pics\insignia-de.cpp)
// ================================================================================================

// One cross's place: x the surface's side (a hair proud: the surface is found under it), y and z
// its centre (on a wing, z the surface's height), and `a`, its size end to end (u).
struct LkCross {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float a = 0.0f;
};
struct LkPlaces {
    LkCross body;
    LkCross top;
    LkCross under;
    LkCross fin; // on the middle-line fin (x unused)
};

insignia::Insignia lk_put(insignia::Mark mark, insignia::Surface on, const LkCross& at) {
    return {std::move(mark), on, insignia::Sides::Both, {at.x, at.y, at.z}};
}

// The wartime crosses in all six places and on the fin: T3 (1939-43: wide on the fuselage and
// underneath, narrow on top, all outlined, a wide outlined cross on the fin) or T4 late (late
// 1944-45: white angles alone on the fuselage and upper wings, black angles alone under them, and
// a plain black fin cross), as core/insignia's plain sets build them.
insignia::InsigniaSet lk_crosses(const LkPlaces& p, bool t4_late) {
    namespace ins = insignia;
    ins::Cross body{p.body.a, ins::kWide, ins::kOutline};
    ins::Cross top{p.top.a, ins::kNarrow, ins::kOutlineTop};
    ins::Cross under{p.under.a, ins::kWide, ins::kOutline};
    ins::Cross fin{p.fin.a, ins::kWide, ins::kOutline};
    if (t4_late) {
        body = {p.body.a, ins::kWide, 0.0f, false, ins::kDeWhite};
        top = {p.top.a, ins::kNarrow, 0.0f, false, ins::kDeWhite};
        under = {p.under.a, ins::kWide, 0.0f, false, ins::kDeBlack};
        fin = {p.fin.a, 0.0f, 0.0f, true, ins::kDeWhite};
    }
    return {lk_put(ins::balkenkreuz(body), ins::Surface::Side, p.body),
            lk_put(ins::balkenkreuz(top), ins::Surface::WingTop, p.top),
            lk_put(ins::balkenkreuz(under), ins::Surface::WingUnder, p.under),
            lk_put(ins::balkenkreuz(fin), ins::Surface::Fin, {0.0f, p.fin.y, p.fin.z, p.fin.a})};
}

// A bar from p to q, `width` across, run on past both ends by `over` (core/insignia's).
std::vector<insignia::Point> lk_bar(insignia::Point p, insignia::Point q, float width, float over) {
    const float len = std::hypot(q.a - p.a, q.b - p.b);
    const float da = (q.a - p.a) / len;
    const float db = (q.b - p.b) / len;
    const float ha = -db * width * 0.5f;
    const float hb = da * width * 0.5f;
    const insignia::Point s{p.a - da * over, p.b - db * over};
    const insignia::Point e{q.a + da * over, q.b + db * over};
    return {{s.a + ha, s.b + hb}, {e.a + ha, e.b + hb}, {e.a - ha, e.b - hb}, {s.a - ha, s.b - hb}};
}

// The part of the convex `p` inside the box |a| <= ha, |b| <= hb (Sutherland-Hodgman).
std::vector<insignia::Point> lk_clip_box(std::vector<insignia::Point> p, float ha, float hb) {
    struct Edge {
        bool across; // the a limit, else the b limit
        float sign;
        float limit;
    };
    for (const Edge& e : {Edge{true, 1.0f, ha}, Edge{true, -1.0f, ha}, Edge{false, 1.0f, hb},
                          Edge{false, -1.0f, hb}}) {
        const auto room = [&e](insignia::Point q) {
            return e.limit - e.sign * (e.across ? q.a : q.b);
        };
        std::vector<insignia::Point> next;
        for (std::size_t i = 0; i < p.size(); ++i) {
            const insignia::Point cur = p[i];
            const insignia::Point nxt = p[(i + 1) % p.size()];
            const float dc = room(cur);
            const float dn = room(nxt);
            if (dc >= 0.0f) {
                next.push_back(cur);
            }
            if ((dc >= 0.0f) != (dn >= 0.0f)) {
                const float t = dc / (dc - dn);
                next.push_back({cur.a + (nxt.a - cur.a) * t, cur.b + (nxt.b - cur.b) * t});
            }
        }
        p = std::move(next);
    }
    return p;
}

// The Legion Condor's rudder (insignia\de.md, T5): a black saltire from corner to corner of the
// white rudder behind the hinge at y `hinge`, its bars 0.4 u across, both faces. The rudder's
// extent is measured on the model (its middle-line blades behind the hinge, as the approved
// picture's draft measured it), and the bars are cut to it, so none reaches the fin ahead.
insignia::Insignia lk_rudder_saltire(ModelId id, float hinge) {
    float y0 = hinge;
    float z0 = 1e9f;
    float z1 = -1e9f;
    for (const Block& b : built_model(id)) {
        const LkBox k = lk_box(b);
        if (b.part == Part::Tail && !b.detail && k.out <= 0.35f && k.z1 - k.z0 > 0.3f &&
            k.y1 <= hinge + 0.01f) {
            y0 = std::min(y0, k.y0);
            z0 = std::min(z0, k.z0);
            z1 = std::max(z1, k.z1);
        }
    }
    const float hs = (hinge - y0) * 0.5f;
    const float ht = std::max(0.0f, z1 - z0) * 0.5f;
    insignia::Mark mark;
    int layer = 0;
    for (const float flip : {1.0f, -1.0f}) {
        if (hs <= 0.0f || ht <= 0.0f) {
            break; // no rudder found: no saltire (the tests would see it missing)
        }
        mark.pieces.push_back(
            {lk_clip_box(lk_bar({hs, flip * ht}, {-hs, -flip * ht}, 0.4f, 1.0f), hs, ht),
             insignia::kDeBlack, layer++});
    }
    return {std::move(mark),
            insignia::Surface::Fin,
            insignia::Sides::Both,
            {0.0f, (y0 + hinge) * 0.5f, (z0 + z1) * 0.5f}};
}

// T5, Spanish Nationalist (the Legion Condor, 1936-39; no German insignia): a black disc on each
// side of the fuselage at the cross's place, black roundels with a white saltire on top of the
// (upper) wings and under the (lower) wings, and the black saltire on the white rudder.
insignia::InsigniaSet lk_spanish(ModelId id, const LkPlaces& p, float hinge) {
    namespace ins = insignia;
    return {lk_put(ins::rings({{p.body.a, ins::kDeBlack}}), ins::Surface::Side, p.body),
            lk_put(ins::spanish_roundel(p.top.a), ins::Surface::WingTop, p.top),
            lk_put(ins::spanish_roundel(p.under.a), ins::Surface::WingUnder, p.under),
            lk_rudder_saltire(id, hinge)};
}

// The places the plain sets don't have (insignia\de.md, each plane's looks).
// The Ar 65E's (a) and N1: the 1940-41 set (T3) the schools' Ar 65s wore, all est.
constexpr LkPlaces kLkAr65{{0.78f, -2.80f, 0.77f, 2.52f},
                           {9.08f, 4.43f, 4.19f, 2.52f},
                           {6.30f, 2.45f, -1.44f, 2.52f},
                           {0.22f, -8.42f, 3.90f, 1.1f}}; // on the fin ahead of the hinge
// The He 51B's (a): T3 at the plain places [P1], the fin cross ahead of the hinge, est.
constexpr LkPlaces kLkHe51{{0.93f, -2.08f, 0.50f, 2.07f},
                           {8.83f, 4.05f, 3.72f, 2.52f},
                           {5.93f, 3.38f, -0.93f, 2.02f},
                           {0.22f, -7.8f, 2.9f, 1.1f}};
// The He 51B's (b2): discs 0.8 m (2.02 u) at the cross places, est.
constexpr LkPlaces kLkHe51Condor{
    {0.93f, -2.08f, 0.50f, 2.02f}, {8.83f, 4.05f, 3.72f, 2.02f}, {5.93f, 3.38f, -0.93f, 2.02f}, {}};
// The Bf 109B's N1 and (b2): the fuselage disc 0.65 m (1.64 u), the wing roundels 1.0 m, at the
// plain cross places [P2], est.
constexpr LkPlaces kLkBf109b{
    {0.77f, -2.46f, 0.70f, 1.64f}, {7.41f, 3.90f, 0.20f, 2.52f}, {6.70f, 3.87f, -0.36f, 2.52f}, {}};
// The Bf 109G-6's N3: the plain places (the F-4's), T4 late.
constexpr LkPlaces kLkBf109g{{0.70f, -3.53f, 0.43f, 2.02f},
                             {7.47f, 3.90f, -0.17f, 2.52f},
                             {6.76f, 3.86f, -0.69f, 2.52f},
                             {0.24f, -8.96f, 2.68f, 1.26f}};

// ================================================================================================
// THE LINE: each plane's two looks, names and years
// ================================================================================================

using LkPaint = void (*)(std::vector<Block>&);
struct LkLooks {
    ModelId model;
    LkPaint experte;
    LkPaint tour;
};
constexpr LkLooks kLkLooks[] = {
    {ModelId::Ar65, ar65_a, ar65_n1},          {ModelId::He51, he51b_a, he51b_b2},
    {ModelId::Bf109, bf109b_n1, bf109b_b2},    {ModelId::Bf109E, bf109e3_c, bf109e3_n2},
    {ModelId::Bf110, bf110c_n4, bf110c_n3},    {ModelId::Bf109F, bf109f4_d, bf109f4_n2},
    {ModelId::Fw190, fw190a3_c, fw190a3_n2},   {ModelId::Ju87, ju87d_d, ju87d_n1},
    {ModelId::Bf109G, bf109g6_a, bf109g6_n3},  {ModelId::Fw190A8, fw190a8_a, fw190a8_n3},
    {ModelId::Fw190F8, fw190f8_a, fw190f8_n1}, {ModelId::Fw190D9, fw190d9_a, fw190d9_n1},
};

// The names the message strip shows ("EXPERTE ACHIEVED - <NAME> UNLOCKED"), in the owner's words
// from final-290.md, the year left to the look's year; each year the scheme's (the first of a
// span; a 1940-42 ID-mark look on a later plane, that plane's).
struct LkNames {
    PlaneId plane;
    LookInfo experte;
    LookInfo tour;
};
constexpr LkNames kLkNames[] = {
    {PlaneId::Ar65E, {"YELLOW COWL AND RUDDER", 1940}, {"GLIDER TUG", 1942}},
    {PlaneId::He51B, {"YELLOW COWL AND RUDDER", 1940}, {"LEGION CONDOR", 1937}},
    {PlaneId::Bf109B, {"2.J/88 SPAIN", 1937}, {"LEGION CONDOR", 1937}},
    {PlaneId::Bf109E3, {"YELLOW NOSE AND WINGTIPS", 1940}, {"FRANZISKETS E-7 TROP", 1941}},
    {PlaneId::Bf110C, {"9./ZG 26 SICILY", 1941}, {"NIGHT FIGHTER", 1940}},
    {PlaneId::Bf109F4, {"YELLOW MOTOR-NOSE", 1941}, {"KATHS WINTER F-4", 1941}},
    {PlaneId::Fw190A3, {"YELLOW COWLING", 1942}, {"JG 54 WINTER WHITE", 1942}},
    {PlaneId::Ju87D, {"EASTERN FRONT", 1942}, {"WINTER WHITE", 1942}},
    {PlaneId::Bf109G6, {"YELLOW NOSE AND RUDDER", 1943}, {"HARTMANNS BLACK TULIP", 1945}},
    {PlaneId::Fw190A8, {"YELLOW COWLING", 1944}, {"12./JG 5 NORWAY", 1945}},
    {PlaneId::Fw190F8, {"YELLOW COWLING", 1944}, {"SG 2 WINTER, HUNGARY", 1944}},
    {PlaneId::Fw190D9, {"YELLOW COWLING", 1944}, {"JV 44 PARROT FLIGHT", 1945}},
};

} // namespace de_looks

bool paint_look_de(ModelId id, Look look, std::vector<Block>& m) {
    if (look == Look::Plain) {
        return false;
    }
    for (const de_looks::LkLooks& l : de_looks::kLkLooks) {
        if (l.model == id) {
            (look == Look::Ace ? l.experte : l.tour)(m);
            return true;
        }
    }
    return false;
}

std::optional<insignia::InsigniaSet> look_insignia_de(ModelId id, Look look) {
    using namespace de_looks;
    if (look == Look::Plain) {
        return std::nullopt;
    }
    const bool ace = look == Look::Ace;
    switch (id) {
    case ModelId::Ar65: // (a) and N1: T3, the schools' 1940-41 set (est.); no tail flag
        return lk_crosses(kLkAr65, false);
    case ModelId::He51: // (a): T3 (est.); (b2): Spanish Nationalist
        return ace ? lk_crosses(kLkHe51, false) : lk_spanish(id, kLkHe51Condor, -8.4f);
    case ModelId::Bf109: // N1 and (b2): Spanish Nationalist
        return lk_spanish(id, kLkBf109b, -9.27f);
    case ModelId::Bf109G: // (a): as plain (T3 late); N3: T4 late (est.)
        return ace ? insignia::plain_insignia(id) : lk_crosses(kLkBf109g, true);
    case ModelId::Bf109E: // the rest wear their plain sets (T3; T4 early on the A-8 and F-8; T4
    case ModelId::Bf110:  // late on the D-9), painted round on the winter looks; the Bf 110C's
    case ModelId::Bf109F: // night look keeps the standard crosses with their white
    case ModelId::Fw190:
    case ModelId::Ju87:
    case ModelId::Fw190A8:
    case ModelId::Fw190F8:
    case ModelId::Fw190D9:
        return insignia::plain_insignia(id);
    default:
        return std::nullopt;
    }
}

std::optional<LookInfo> look_info_de(PlaneId id, Look look) {
    if (look == Look::Plain) {
        return std::nullopt;
    }
    for (const de_looks::LkNames& n : de_looks::kLkNames) {
        if (n.plane == id) {
            return look == Look::Ace ? n.experte : n.tour;
        }
    }
    return std::nullopt;
}
