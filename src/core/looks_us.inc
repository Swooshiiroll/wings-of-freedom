// The unlockable looks of the US line: the P-12E to the P-51D (#290, design/looks/us.md): each
// fighter's Ace and Tour Complete look, as the owner picked them
// (WingsOfFreedom-references\paint\unlocks\final-290.md), with their real spinners and national
// insignia (#294). Included by core/fighter.cpp inside its anonymous namespace, after the models'
// helpers; see the contract there.
//
// The paint is the approved pictures' draft code (paint\unlocks\us\looks-us.cpp), ported as it was;
// the spinners and insignia are the approved #294 pictures' (insignia\pics\insignia-us.cpp,
// insignia\us.md). Marks stand 0.03-0.08 u proud of what they're painted on, are paint (left off
// the damage wireframe) and go with the part they're painted on. Colours are screen estimates
// unless design/looks/us.md gives a source.

namespace us_looks {

// ---- Colours ------------------------------------------------------------------------------------

constexpr Rgb8 kIdWhite = kUkWhite;           // the game's ID white
constexpr Rgb8 kUsStripeBlack{34, 34, 32};    // the invasion stripes' black, est. (p51b.md)
constexpr Rgb8 kP51dBlack{32, 32, 32};        // p51d.md
constexpr Rgb8 kBlack{30, 30, 30};            // outlines and checks
constexpr Rgb8 kOliveDrabLifted{101, 94, 76}; // FS 34088 (p40b.md [16])
constexpr Rgb8 kMiddleStone{176, 142, 86};    // est.
constexpr Rgb8 kAzure{104, 138, 176};         // est.
constexpr Rgb8 kWillowGreen{96, 140, 90};     // est., USS Ranger's tails
constexpr Rgb8 kHazeTop{88, 112, 150};        // est.
constexpr Rgb8 kHazeUnder{132, 156, 184};     // est.
constexpr Rgb8 kExtraDarkSeaGrey{72, 82, 92}; // est.
constexpr Rgb8 kDarkSlateGrey{78, 90, 76};    // est.

constexpr float kBandBelow = 0.08f; // a band reaches this far under a belly's coat
constexpr float kRedoProud = 0.04f;
constexpr float kStripeU = 1.154f; // an 18 in invasion stripe

using Pt = std::array<float, 2>; // (y, z) seen from the side, or (x, y) from above
using Poly = std::vector<Pt>;

// ---- Bands, coats and checks --------------------------------------------------------------------

// A band of `colour` round a body from y0 back to y1, over its sections there: paint.
Block band_round(float y0, Section s0, float y1, Section s1, Part part, Rgb8 colour = kIdWhite) {
    const auto out = [](Section s) {
        return Section{s.half + kBandProud, s.bottom - kBandBelow, s.top + kBandProud};
    };
    return paint(section_taper(y0, out(s0), y1, out(s1), colour, part));
}

// A band chordwise across a tailplane panel (stations a to b on `side`), from x0 to x1 out, over
// its top and round its underside, below any coat there: paint.
void band_across(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                 float x0, float x1, Rgb8 colour = kIdWhite) {
    const WingStation i = station_between(a, b, (x0 - a.x) / (b.x - a.x));
    const WingStation o = station_between(a, b, (x1 - a.x) / (b.x - a.x));
    for (const bool top : {true, false}) {
        const auto at = [top](const WingStation& s, bool front) {
            const float z = top ? s.top : s.bottom - kBandBelow;
            return PlanPoint{s.x, front ? s.front : s.back, z, z + kCoat};
        };
        m.push_back(paint(plan_block(side, {{at(i, false), at(o, false), at(o, true), at(i, true)}},
                                     colour, Part::Tail)));
    }
}

// A band of `colour` round a body from y0 to y1, `proud` out from it, its top at most `cap`.
Block ring(float y0, Section s0, float y1, Section s1, Rgb8 colour, Part part,
           float proud = kBandProud, float cap = 100.0f) {
    const auto out = [proud, cap](Section s) {
        return Section{s.half + proud, s.bottom - kBandBelow, std::min(s.top + proud, cap)};
    };
    return paint(section_taper(y0, out(s0), y1, out(s1), colour, part));
}

// A chordwise band of `colour` from x0 to x1 across the panels of `w`, on its top and/or round
// its underside; only `depth` back from the leading edge if given.
template <std::size_t N>
void strip(std::vector<Block>& m, float side, const std::array<WingStation, N>& w, float x0,
           float x1, Rgb8 colour, Part part, bool on_top, bool under, float depth = 100.0f,
           float lift = 0.0f) {
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const WingStation& a = w[i];
        const WingStation& b = w[i + 1];
        const float lo = std::max(x0, a.x);
        const float hi = std::min(x1, b.x);
        if (hi <= lo || b.x <= a.x) {
            continue;
        }
        const WingStation p = station_between(a, b, (lo - a.x) / (b.x - a.x));
        const WingStation q = station_between(a, b, (hi - a.x) / (b.x - a.x));
        for (const bool top : {true, false}) {
            if ((top && !on_top) || (!top && !under)) {
                continue;
            }
            const auto at = [top, depth, lift](const WingStation& s, bool front) {
                const float z = top ? s.top + lift : s.bottom - kBandBelow - lift;
                return PlanPoint{s.x, front ? s.front : std::max(s.back, s.front - depth), z,
                                 z + kCoat};
            };
            m.push_back(paint(plan_block(
                side, {{at(p, false), at(q, false), at(q, true), at(p, true)}}, colour, part)));
        }
    }
}

// A band round a body from `front` back to `back` (`section(y)` gives it), split at `joints` so
// each piece follows its taper.
template <typename SectionAt>
void body_band(std::vector<Block>& m, const SectionAt& section, float front, float back,
               std::initializer_list<float> joints, Rgb8 colour, Part part,
               float proud = kBandProud) {
    float at = front;
    const auto piece = [&](float y0, float y1) {
        m.push_back(ring(y1, section(y1), y0, section(y0), colour, part, proud));
    };
    for (const float j : joints) {
        if (j < at && j > back) {
            piece(at, j);
            at = j;
        }
    }
    piece(at, back);
}

// A coat over a body's upper part, above the cut z `from`, from `front` back to `back`.
template <typename SectionAt>
void body_coat(std::vector<Block>& m, const SectionAt& section, float front, float back,
               std::initializer_list<float> joints, float from, Rgb8 colour, Part part,
               float proud = 0.03f) {
    float at = front;
    const auto piece = [&](float y0, float y1) {
        const Section a = section(y0);
        const Section b = section(y1);
        const float c0 = std::clamp(from, a.bottom, a.top);
        const float c1 = std::clamp(from, b.bottom, b.top);
        m.push_back(paint(section_taper(y1, {b.half + proud, c1, b.top + proud}, y0,
                                        {a.half + proud, c0, a.top + proud}, colour, part)));
    };
    for (const float j : joints) {
        if (j < at && j > back) {
            piece(at, j);
            at = j;
        }
    }
    piece(at, back);
}

// Checks round a body: rows from `edges[0]` (front) back, each split into levels at `zcuts`, the
// colours alternating by row and level; split at `joints` to follow the body.
template <typename SectionAt>
void body_checks(std::vector<Block>& m, const SectionAt& section, const std::vector<float>& edges,
                 std::initializer_list<float> joints, const std::vector<float>& zcuts, Rgb8 c0,
                 Rgb8 c1, Part part) {
    constexpr float kChecksProud = 0.05f;
    for (std::size_t r = 0; r + 1 < edges.size(); ++r) {
        std::vector<float> cuts{edges[r]};
        for (const float j : joints) {
            if (j < edges[r] && j > edges[r + 1]) {
                cuts.push_back(j);
            }
        }
        cuts.push_back(edges[r + 1]);
        for (std::size_t c = 0; c + 1 < cuts.size(); ++c) {
            const float y0 = cuts[c];
            const float y1 = cuts[c + 1];
            const Section a = section(y0);
            const Section b = section(y1);
            for (std::size_t l = 0; l <= zcuts.size(); ++l) {
                const bool first = l == 0;
                const bool last = l == zcuts.size();
                const auto lo = [&](Section s) {
                    return first ? s.bottom - kBandBelow
                                 : std::clamp(zcuts[l - 1], s.bottom, s.top);
                };
                const auto hi = [&](Section s) {
                    return last ? s.top + kChecksProud : std::clamp(zcuts[l], s.bottom, s.top);
                };
                if (hi(a) - lo(a) < 0.02f && hi(b) - lo(b) < 0.02f) {
                    continue;
                }
                const Rgb8 colour = (r + l) % 2 == 0 ? c0 : c1;
                m.push_back(
                    paint(section_taper(y1, {b.half + kChecksProud, lo(b), hi(b)}, y0,
                                        {a.half + kChecksProud, lo(a), hi(a)}, colour, part)));
            }
        }
    }
}

// ---- Outlines seen from the side or from above: convex polygons, clipped and laid as blocks ----

// The polygon's signed area (positive going anticlockwise).
float area_of(const Poly& p) {
    float a = 0.0f;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const Pt& u = p[i];
        const Pt& v = p[(i + 1) % p.size()];
        a += u[0] * v[1] - v[0] * u[1];
    }
    return 0.5f * a;
}

// `subject` clipped to the convex polygon `clip` (Sutherland-Hodgman).
Poly clip_to(Poly subject, const Poly& clip) {
    const float sense = area_of(clip) >= 0.0f ? 1.0f : -1.0f;
    for (std::size_t e = 0; e < clip.size() && !subject.empty(); ++e) {
        const Pt a = clip[e];
        const Pt b = clip[(e + 1) % clip.size()];
        const auto inside = [&](const Pt& p) {
            return sense * ((b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0]));
        };
        Poly out;
        for (std::size_t i = 0; i < subject.size(); ++i) {
            const Pt& p = subject[i];
            const Pt& q = subject[(i + 1) % subject.size()];
            const float sp = inside(p);
            const float sq = inside(q);
            if (sp >= 0.0f) {
                out.push_back(p);
            }
            if ((sp >= 0.0f) != (sq >= 0.0f)) {
                const float t = sp / (sp - sq);
                out.push_back({p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t});
            }
        }
        subject = out;
    }
    return area_of(subject) * area_of(subject) < 1e-6f ? Poly{} : subject;
}

Poly rect(float a0, float a1, float b0, float b1) {
    return {{a0, b0}, {a1, b0}, {a1, b1}, {a0, b1}};
}

// A coat over a convex side outline (y, z) on both flanks, its half-width at each corner from
// half(y, z): paint, fanned into four-cornered blocks.
template <typename Half>
void skin(std::vector<Block>& m, const Poly& p, const Half& half, Rgb8 colour, Part part) {
    for (std::size_t i = 1; i + 1 < p.size(); i += 2) {
        const std::array<Pt, 4> q{p[0], p[i], p[i + 1], i + 2 < p.size() ? p[i + 2] : p[i + 1]};
        Block k;
        for (std::size_t j = 0; j < 4; ++j) {
            const float w = half(q[j][0], q[j][1]);
            k.corners[j] = {-w, q[j][0], q[j][1]};
            k.corners[j + 4] = {w, q[j][0], q[j][1]};
        }
        k.colour = colour;
        k.part = part;
        m.push_back(paint(k));
    }
}

// The same on a fin of half-width `half` (a blade of constant thickness).
void fin_skin(std::vector<Block>& m, const Poly& p, float half, Rgb8 colour,
              Part part = Part::Tail) {
    skin(m, p, [half](float, float) { return half; }, colour, part);
}

// Checks of `size` over a fin's outline (its blades' side profiles), within y0..y1, the grid's
// corner at (gy, gz): paint, `half` out.
void fin_checks(std::vector<Block>& m, const std::vector<Poly>& fin, float half, float gy, float gz,
                float size, Rgb8 c0, Rgb8 c1, float y0 = -100.0f, float y1 = 100.0f) {
    float lo_y = 100.0f;
    float hi_y = -100.0f;
    float lo_z = 100.0f;
    float hi_z = -100.0f;
    for (const Poly& p : fin) {
        for (const Pt& c : p) {
            lo_y = std::min(lo_y, c[0]);
            hi_y = std::max(hi_y, c[0]);
            lo_z = std::min(lo_z, c[1]);
            hi_z = std::max(hi_z, c[1]);
        }
    }
    const int i0 = static_cast<int>(std::floor((lo_y - gy) / size));
    const int i1 = static_cast<int>(std::ceil((hi_y - gy) / size));
    const int j0 = static_cast<int>(std::floor((lo_z - gz) / size));
    const int j1 = static_cast<int>(std::ceil((hi_z - gz) / size));
    for (int i = i0; i < i1; ++i) {
        for (int j = j0; j < j1; ++j) {
            const float a0 = std::max(gy + size * static_cast<float>(i), y0);
            const float a1 = std::min(gy + size * static_cast<float>(i + 1), y1);
            if (a1 <= a0) {
                continue;
            }
            const Poly cell = rect(a0, a1, gz + size * static_cast<float>(j),
                                   gz + size * static_cast<float>(j + 1));
            const Rgb8 colour = ((i + j) % 2 + 2) % 2 == 0 ? c0 : c1;
            for (const Poly& p : fin) {
                const Poly q = clip_to(cell, p);
                if (q.size() >= 3) {
                    fin_skin(m, q, half, colour);
                }
            }
        }
    }
}

// A camouflage patch on a panel's top: from the trailing edge between shares back0 and back1 of
// the way out, to the leading edge between front0 and front1.
void patch(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
           std::array<float, 4> shares, Rgb8 colour, Part part) {
    const auto at = [&a, &b](float t, bool front) {
        const WingStation s = station_between(a, b, t);
        return PlanPoint{s.x, front ? s.front : s.back, s.top, s.top + kCoat};
    };
    const auto [back0, back1, front0, front1] = shares;
    m.push_back(paint(
        plan_block(side, {{at(back0, false), at(back1, false), at(front1, true), at(front0, true)}},
                   colour, part)));
}

// A plate under a panel, stopping short of its edges: paint.
void under_plate(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                 Rgb8 colour, Part part) {
    if (b.x - a.x <= 2.0f * kUnderInset + 0.05f) {
        return;
    }
    const float in = kUnderInset / (b.x - a.x);
    const WingStation i = station_between(a, b, in);
    const WingStation o = station_between(a, b, 1.0f - in);
    const auto plate = [](const WingStation& s, bool front) {
        return PlanPoint{s.x, front ? s.front - kUnderInset : s.back + kUnderInset,
                         s.bottom - kCoat, s.bottom};
    };
    m.push_back(paint(plan_block(
        side, {{plate(i, false), plate(o, false), plate(o, true), plate(i, true)}}, colour, part)));
}

// ---- Telling a model's blocks apart -------------------------------------------------------------

struct Extent {
    float x0 = 100.0f;
    float x1 = -100.0f;
    float y0 = 100.0f;
    float y1 = -100.0f;
    float z0 = 100.0f;
    float z1 = -100.0f;
};
Extent extent(const Block& b) {
    Extent e;
    for (const Vec3& c : b.corners) {
        e.x0 = std::min(e.x0, c.x);
        e.x1 = std::max(e.x1, c.x);
        e.y0 = std::min(e.y0, c.y);
        e.y1 = std::max(e.y1, c.y);
        e.z0 = std::min(e.z0, c.z);
        e.z1 = std::max(e.z1, c.z);
    }
    return e;
}
void recolour(std::vector<Block>& m, Rgb8 from, Rgb8 to) {
    for (Block& b : m) {
        if (b.colour == from) {
            b.colour = to;
        }
    }
}
template <typename Pred> void recolour_if(std::vector<Block>& m, const Pred& pred, Rgb8 to) {
    for (Block& b : m) {
        if (pred(b, extent(b))) {
            b.colour = to;
        }
    }
}
bool is_wing(const Block& b) {
    return b.part == Part::LeftWing || b.part == Part::RightWing;
}
// A fin blade (a profile `half` either side of the middle) or a twin's, on the tail.
bool is_fin(const Block& b, const Extent& e, float half) {
    return b.part == Part::Tail && e.x1 - e.x0 <= 2.0f * half + 0.02f && e.z1 - e.z0 > 0.45f;
}
// A tailplane panel or the plate under it.
bool is_tailplane(const Block& b, const Extent& e) {
    return b.part == Part::Tail && e.z1 - e.z0 < 0.45f && e.x1 - e.x0 > 0.9f;
}

// The spinner (or hub) in the scheme's own colour (#294): every block airframe_model() marked.
void paint_spinner(std::vector<Block>& m, Rgb8 colour) {
    for (Block& b : m) {
        if (b.spinner) {
            b.colour = colour;
        }
    }
}

// ---- The redone pre-war fighters' helpers -------------------------------------------------------

// A paint band round a round cowling (an octagon, as round_nose) from y0 to y1 at radius r.
void v_nose_band(std::vector<Block>& m, float y0, float y1, float r, float at, Rgb8 colour) {
    std::vector<Block> band;
    round_nose(band, y0, r, y1, r, at, colour);
    for (Block& b : band) {
        m.push_back(paint(b));
    }
}

// A slab painted along both fuselage sides between heights z0 and z1, over the sections `s`
// (y, half-width) going back, `out` proud of them.
void v_side_band(std::vector<Block>& m, const std::vector<std::array<float, 2>>& s, float z0,
                 float z1, float out, Rgb8 colour, Part part) {
    for (std::size_t i = 0; i + 1 < s.size(); ++i) {
        m.push_back(paint(taper_y(s[i + 1][0], s[i + 1][1] + out, z0, z1, s[i][0], s[i][1] + out,
                                  z0, z1, colour, part)));
    }
}

// A plate along a tailplane's trailing edge, `deep` forward of it, on its top and underside.
void v_trailing(std::vector<Block>& m, float side, const WingStation& a, const WingStation& b,
                float deep, Rgb8 colour) {
    for (const bool top : {true, false}) {
        const auto at = [top, deep](const WingStation& s, bool front) {
            const float z = top ? s.top : s.bottom - kCoat;
            return PlanPoint{s.x, front ? s.back + deep : s.back, z, z + kCoat};
        };
        m.push_back(paint(plan_block(side, {{at(a, false), at(b, false), at(b, true), at(a, true)}},
                                     colour, Part::Tail)));
    }
}

// =================================================================================================
// P-12E (p12_model)
// =================================================================================================

// Ace: (b) the 6th Pursuit Squadron, 18th Pursuit Group, Wheeler Field, Hawaii (the Air Force
// Museum's 31-559): the Townend ring red (kUkRed) with a white trim at its back (y 5.83-5.97); a
// red flash along each fuselage side y 5.83 to -1.36, z 0.55-1.05, edged white (z 0.45-1.15); red
// wheel discs (both faces of each wheel, y 3.45-4.81, z -3.79 to -2.43).
void p12e_b(std::vector<Block>& m) {
    recolour(m, kArmyOliveDark, kUkRed);
    v_nose_band(m, 5.83f, 5.97f, 1.55f + kRedoProud, 0.2f, kIdWhite);
    const std::vector<std::array<float, 2>> sides{
        {5.83f, 1.05f}, {2.85f, 1.05f}, {0.28f, 1.05f}, {-1.36f, 1.0f}};
    v_side_band(m, sides, 0.45f, 1.15f, 0.03f, kIdWhite, Part::Fuselage);
    v_side_band(m, sides, 0.55f, 1.05f, 0.05f, kUkRed, Part::Fuselage);
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(paint(
            side_box(side, 2.65f, 2.69f, 3.45f, 4.81f, -3.79f, -2.43f, kUkRed, Part::Fuselage)));
        m.push_back(paint(
            side_box(side, 2.21f, 2.25f, 3.45f, 4.81f, -3.79f, -2.43f, kUkRed, Part::Fuselage)));
    }
}

// Tour Complete: N2, the Navy's F4B-4 (the P-12E's twin), VF-3B, USS Langley, 1934, a section
// leader. The fuselage, struts, gear, tail and lower wing kSilver; the upper wing's top kArmyYellow
// (its underside a silver plate); the whole Townend ring kUkRed; a red band round the fuselage
// behind the cockpit, y -1.8 to -3.0 (1.2 u, est.), edged black 0.3 u each side, over the headrest
// too; a red chevron edged black on the upper wing's top, its point forward on the middle line (y
// 3.6), each arm back to x 3.6, y 1.6 (red 0.9 u wide, black 1.5 u; est.).
void p12e_N2(std::vector<Block>& m) {
    for (Block& b : m) {
        const Extent e = extent(b);
        if (b.colour == kArmyOlive) {
            b.colour = kSilver;
        } else if (b.colour == kArmyOliveDark) {
            b.colour = kUkRed;
        } else if (b.colour == kArmyYellow && !(is_wing(b) && e.z0 > 2.0f)) {
            b.colour = kSilver; // the tail and the lower wing; the upper wing stays yellow
        }
    }
    constexpr float kUp = 0.4f;
    constexpr std::array<WingStation, 3> kUpper{{{0.0f, 0.78f, 4.63f, 2.87f - kUp, 2.87f + kUp},
                                                 {9.63f, 0.78f, 4.63f, 2.87f - kUp, 2.87f + kUp},
                                                 {11.54f, 2.2f, 3.2f, 2.87f - kUp, 2.87f + kUp}}};
    const auto body = [](float y) {
        return section_at(-7.9f, {0.1f, -0.3f, 1.1f}, -1.36f, {1.0f, -1.2f, 1.92f}, y);
    };
    const auto rest = [](float y) { // the headrest
        return section_at(-3.8f, {0.3f, 1.4f, 2.01f}, -1.36f, {0.55f, 1.4f, 2.34f}, y);
    };
    body_band(m, body, -1.5f, -3.3f, {}, kBlack, Part::Tail, 0.04f);
    body_band(m, rest, -1.5f, -3.3f, {}, kBlack, Part::Fuselage, 0.04f);
    body_band(m, body, -1.8f, -3.0f, {}, kUkRed, Part::Tail, 0.07f);
    body_band(m, rest, -1.8f, -3.0f, {}, kUkRed, Part::Fuselage, 0.07f);
    constexpr float kWingTop = 2.87f + kUp;
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        for (std::size_t i = 0; i + 1 < kUpper.size(); ++i) {
            under_plate(m, side, kUpper[i], kUpper[i + 1], kSilver, wing);
        }
        const auto arm = [&](float wide, float out, float z, Rgb8 c) {
            m.push_back(paint(plan_block(side,
                                         {{{0.0f, 3.6f + wide, z, z + kCoat},
                                           {out, 1.6f + wide, z, z + kCoat},
                                           {out, 1.6f - wide, z, z + kCoat},
                                           {0.0f, 3.6f - wide, z, z + kCoat}}},
                                         c, wing)));
        };
        arm(0.75f, 3.9f, kWingTop, kBlack);
        arm(0.45f, 3.6f, kWingTop + kCoat, kUkRed);
    }
}

// =================================================================================================
// P-26A (fighter_model)
// =================================================================================================

constexpr WingStation kP26TailRoot{0.3f, -8.2f, -5.23f, 0.3f, 0.48f};
constexpr WingStation kP26TailTip{3.65f, -7.3f, -6.95f, 0.33f, 0.45f};

// Ace: (b) the 34th Attack Squadron, 17th Attack Group, March Field, 1935: the fin white with a
// black leading edge; the ring black with white chamfers; a white fuselage flash edged black (y 7.2
// to 0.6, z 0.1-0.75); white-fronted wheel pants with a black band; black along the tailplanes'
// trailing edges (0.45 u deep). The Thunderbird disc left off.
void p26a_b(std::vector<Block>& m) {
    for (Block& b : m) {
        if (b.colour == kArmyOliveDark) {
            b.colour = b.detail ? kIdWhite : kUsStripeBlack; // the ring black, its chamfers white
        }
        // The fin (the only Tail blade reaching forward to y -5.6) white.
        if (b.part == Part::Tail && b.colour == kArmyYellow && !b.detail) {
            float front = -100.0f;
            float wide = 0.0f;
            for (const Vec3& c : b.corners) {
                front = std::max(front, c.y);
                wide = std::max(wide, std::abs(c.x));
            }
            if (wide < 0.21f && front > -5.7f) {
                b.colour = kIdWhite;
            }
        }
    }
    m.push_back(paint(profile(0.2f + kRedoProud,
                              {{{-6.2f, 0.92f}, {-5.6f, 0.92f}, {-7.4f, 3.2f}, {-7.62f, 3.12f}}},
                              kUsStripeBlack, Part::Tail)));
    const std::vector<std::array<float, 2>> sides{
        {7.2f, 1.12f}, {4.8f, 1.33f}, {2.4f, 1.30f}, {0.6f, 1.17f}};
    v_side_band(m, sides, 0.1f, 0.75f, 0.03f, kUsStripeBlack, Part::Fuselage);
    v_side_band(m, sides, 0.22f, 0.63f, 0.05f, kIdWhite, Part::Fuselage);
    for (const float side : {-1.0f, 1.0f}) {
        m.push_back(
            paint(side_blade(side * 1.56f, side * 2.44f,
                             {{{5.45f, -3.74f}, {6.34f, -3.83f}, {6.2f, -2.2f}, {5.25f, -2.4f}}},
                             kIdWhite, Part::Fuselage)));
        m.push_back(
            paint(side_blade(side * 1.57f, side * 2.43f,
                             {{{4.85f, -3.66f}, {5.45f, -3.74f}, {5.25f, -2.4f}, {4.6f, -2.2f}}},
                             kUsStripeBlack, Part::Fuselage)));
        v_trailing(m, side, kP26TailRoot, kP26TailTip, 0.45f, kUsStripeBlack);
    }
}

// Tour Complete: N1, the Air Corps blue and yellow, 1934: the fuselage, Townend ring and wheel
// pants kBlue {44, 82, 148}; the wings and tail stay kArmyYellow.
void p26a_N1(std::vector<Block>& m) {
    recolour(m, kArmyOlive, kBlue);
    recolour(m, kArmyOliveDark, kBlue);
}

// =================================================================================================
// P-36A (p36_model)
// =================================================================================================

constexpr WingStation kP36TailRoot{0.3f, -10.64f, -6.76f, 1.66f, 1.92f};
constexpr WingStation kP36TailJoint{4.21f, -10.16f, -6.76f, 1.66f, 1.92f};
constexpr WingStation kP36TailTipIn{3.6f, -10.3f, -6.8f, 1.67f, 1.91f};
constexpr WingStation kP36TailTip{4.98f, -8.7f, -7.95f, 1.68f, 1.9f};
constexpr std::array<WingStation, 4> kP36Wing{{{1.2f, -0.89f, 5.45f, -1.09f, -0.32f},
                                               {8.0f, 0.91f, 5.33f, -0.68f, -0.1f},
                                               {13.4f, 2.37f, 5.23f, -0.3f, 0.1f},
                                               {14.36f, 3.6f, 4.6f, -0.15f, 0.06f}}};

// The P-36A's black anti-glare panel.
void p36_glare(std::vector<Block>& m) {
    m.push_back(paint(taper_y(3.4f, 0.55f, 2.4f, 2.48f, 6.4f, 0.55f, 2.01f, 2.09f, kUsStripeBlack,
                              Part::Fuselage)));
    m.push_back(paint(
        taper_y(6.4f, 0.5f, 1.78f, 1.86f, 7.8f, 0.5f, 1.78f, 1.86f, kUsStripeBlack, Part::Engine)));
}

// Ace: N1, the 20th Pursuit Group commander, Barksdale Field, 1938-39. Natural metal; the cowl in
// three rings front to back, red kUkRed (y 7.92-8.62), yellow kArmyYellow (7.22-7.92) and blue
// kBlue (6.52-7.22), 0.7 u each (layout est.); three command bands, red, yellow and blue, 0.8 u
// each, round the rear fuselage and its spine ahead of the tail (y -4.4 back to -6.8, est.); the
// black anti-glare panel.
void p36a_N1(std::vector<Block>& m) {
    v_nose_band(m, 7.92f, 8.62f, 1.5f + kRedoProud, 0.3f, kUkRed);
    v_nose_band(m, 7.22f, 7.92f, 1.5f + kRedoProud, 0.3f, kArmyYellow);
    v_nose_band(m, 6.52f, 7.22f, 1.5f + kRedoProud, 0.3f, kBlue);
    const auto body = [](float y) {
        return section_at(-7.0f, {0.4f, -0.18f, 2.22f}, -1.2f, {1.05f, -1.0f, 2.1f}, y);
    };
    const auto spine = [](float y) {
        return section_at(-6.9f, {0.25f, 1.98f, 2.22f}, -0.6f, {0.72f, 1.98f, 3.04f}, y);
    };
    float front = -4.4f;
    for (const Rgb8 c : {kUkRed, kArmyYellow, kBlue}) {
        body_band(m, body, front, front - 0.8f, {}, c, Part::Tail);
        body_band(m, spine, front, front - 0.8f, {}, c, Part::Fuselage);
        front -= 0.8f;
    }
    p36_glare(m);
}

// Tour Complete: N2, Pearl Harbor, Wheeler Field, 7 December 1941. The Army's 1941 camouflage:
// kOliveDrab41 above, kNeutralGrey43 underneath (bellies under the fuselage, the cowling's lower
// chamfer, plates under the wings and tailplanes, the wheel bulges); no marks.
void p36a_N2(std::vector<Block>& m) {
    const std::vector<Block> before = m;
    for (Block& b : m) {
        if (!(b.colour == kSilver)) {
            continue;
        }
        const Extent e = extent(b);
        const bool chamfer_under = b.part == Part::Engine && b.detail && e.z1 < 0.3f;
        const bool bulge = is_wing(b) && e.z1 < -0.9f;
        b.colour = chamfer_under || bulge ? kNeutralGrey43 : kOliveDrab41;
    }
    for (const Block& b : before) {
        const Extent e = extent(b);
        if (b.colour == kSilver && !b.detail &&
            (b.part == Part::Fuselage || (b.part == Part::Tail && e.x1 - e.x0 > 0.5f)) &&
            e.z1 - e.z0 > 0.5f && e.x1 - e.x0 > 0.5f) {
            belly(m, b, kNeutralGrey43);
        }
    }
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i + 1 < kP36Wing.size(); ++i) {
            under_plate(m, side, kP36Wing[i], kP36Wing[i + 1], kNeutralGrey43, wing_part(side));
        }
        under_plate(m, side, kP36TailRoot, kP36TailJoint, kNeutralGrey43, Part::Tail);
        under_plate(m, side, kP36TailTipIn, kP36TailTip, kNeutralGrey43, Part::Tail);
    }
}

// =================================================================================================
// P-40B (p40b_model)
// =================================================================================================

constexpr Section kP40bNoseBack{1.2f, -0.9f, 1.25f};
constexpr Section kP40bNoseFront{0.85f, -0.72f, 0.83f};
constexpr WingStation kP40bTailRoot{0.15f, -12.14f, -7.82f, 0.42f, 0.8f};
constexpr WingStation kP40bTailJoint{3.95f, -11.2f, -9.2f, 0.42f, 0.8f};
constexpr WingStation kP40bTailTipRoot{3.5f, -11.31f, -9.04f, 0.47f, 0.75f};
constexpr WingStation kP40bTailTip{4.55f, -10.5f, -10.0f, 0.47f, 0.75f};
constexpr std::array<WingStation, 5> kP40bWing{{{1.25f, -1.75f, 5.1f, -2.12f, -1.09f},
                                                {7.0f, -0.18f, 4.93f, -1.37f, -0.72f},
                                                {12.5f, 1.35f, 4.79f, -0.62f, -0.22f},
                                                {13.56f, 1.95f, 4.7f, -0.32f, -0.12f},
                                                {14.32f, 3.3f, 3.9f, -0.16f, -0.02f}}};
// The P-40B's body section at y, nose to tail cone (the cowl and nose; the centre box; the rear).
Section p40b_body(float y) {
    if (y >= 8.6f) {
        return section_at(8.6f, kP40bNoseBack, 10.85f, kP40bNoseFront, y);
    }
    if (y >= 4.3f) {
        return section_at(4.3f, {1.27f, -0.9f, 1.2f}, 8.6f, kP40bNoseBack, y);
    }
    if (y >= 2.0f) {
        return {1.25f, -2.5f, 0.72f};
    }
    if (y >= -2.6f) {
        return section_at(-2.6f, {1.1f, -2.1f, 0.72f}, 2.0f, {1.25f, -2.5f, 0.72f}, y);
    }
    if (y >= -8.1f) {
        return section_at(-8.1f, {0.3f, -1.32f, 1.29f}, -2.6f, {1.0f, -1.87f, 1.79f}, y);
    }
    return section_at(-12.0f, {0.1f, -0.47f, 0.6f}, -8.1f, {0.3f, -1.32f, 1.29f}, y);
}
const std::vector<Poly> kP40bFin{
    {{-12.2f, 0.6f}, {-8.13f, 1.29f}, {-9.07f, 2.53f}, {-11.84f, 2.53f}},
    {{-11.84f, 2.53f}, {-9.07f, 2.53f}, {-9.62f, 3.2f}, {-11.29f, 3.2f}},
    {{-11.84f, 2.53f}, {-9.07f, 2.53f}, {-10.2f, 3.66f}, {-10.8f, 3.6f}}};

// The P-40B's camouflage over `under`: Dark Earth kDarkEarth in the olive drab's place, Dark Green
// kDarkGreen patches over it (soft-edged in life; here blocks): the nose and cowl front above the
// exhausts' foot (y 6.4 to the spinner, z above -0.3), the rear fuselage (y -2.8 to -5.6), the
// fin's top and the left tailplane, and a patch across each wing's inner and outer panels and the
// right wingtip (pattern est., after the Curtiss export scheme).
void p40b_camo(std::vector<Block>& m, Rgb8 under) {
    recolour(m, kOliveDrab41, kDarkEarth);
    recolour(m, kNeutralGrey43, under);
    body_coat(m, p40b_body, 10.85f, 6.4f, {8.6f}, -0.3f, kDarkGreen, Part::Engine);
    body_coat(m, p40b_body, -2.8f, -5.6f, {}, -0.3f, kDarkGreen, Part::Tail);
    for (const Poly& p : kP40bFin) {
        const Poly q = clip_to(p, rect(-13.0f, -8.0f, 2.3f, 4.0f));
        if (q.size() >= 3) {
            fin_skin(m, q, 0.23f, kDarkGreen);
        }
    }
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        if (side < 0.0f) {
            patch(m, side, kP40bWing[0], kP40bWing[1], {0.0f, 0.5f, 0.3f, 0.8f}, kDarkGreen, wing);
            patch(m, side, kP40bWing[1], kP40bWing[2], {0.4f, 1.0f, 0.0f, 0.5f}, kDarkGreen, wing);
            patch(m, side, kP40bTailRoot, kP40bTailJoint, {0.0f, 1.0f, 0.0f, 1.0f}, kDarkGreen,
                  Part::Tail);
            patch(m, side, kP40bTailTipRoot, kP40bTailTip, {0.0f, 1.0f, 0.0f, 1.0f}, kDarkGreen,
                  Part::Tail);
        } else {
            patch(m, side, kP40bWing[0], kP40bWing[1], {0.5f, 1.0f, 0.1f, 0.6f}, kDarkGreen, wing);
            patch(m, side, kP40bWing[1], kP40bWing[2], {0.0f, 0.45f, 0.5f, 1.0f}, kDarkGreen, wing);
            for (std::size_t i = 2; i + 1 < kP40bWing.size(); ++i) {
                patch(m, side, kP40bWing[i], kP40bWing[i + 1], {0.0f, 1.0f, 0.0f, 1.0f}, kDarkGreen,
                      wing);
            }
        }
    }
}

// The P-40B's shark mouth (coarse, its teeth about 1.2 u): on the chin and the nose under the
// exhausts, from just behind the spinner back to y 6.3. Black kBlack lips, red kUkRed mouth, white
// kUkWhite teeth, two along the upper lip and one on the lower; no eye. The mouth is big, its upper
// lip rising to just under the exhausts, so it reads at 48 px.
void p40b_shark(std::vector<Block>& m) {
    // Its half-width: the nose's above z -0.9, the chin's (0.95) below.
    const auto half = [](float layer) {
        return [layer](float y, float z) {
            return (z > -0.88f ? p40b_body(std::max(y, 4.3f)).half : 0.95f) + 0.03f * layer;
        };
    };
    skin(m, {{6.3f, -0.9f}, {10.84f, 0.4f}, {10.84f, -0.72f}}, half(1.0f), kBlack, Part::Engine);
    skin(m, {{6.3f, -0.9f}, {9.92f, -0.9f}, {9.83f, -1.45f}, {9.2f, -1.85f}, {7.0f, -2.05f}},
         half(1.0f), kBlack, Part::Engine);
    skin(m, {{7.0f, -0.9f}, {10.8f, 0.15f}, {10.8f, -0.76f}, {9.92f, -0.9f}}, half(2.0f), kUkRed,
         Part::Engine);
    skin(m, {{7.0f, -0.9f}, {9.85f, -0.9f}, {9.75f, -1.4f}, {9.2f, -1.75f}, {7.8f, -1.85f}},
         half(2.0f), kUkRed, Part::Engine);
    const auto upper = [](float y) { return -0.9f + (y - 7.0f) * 0.276f; };
    for (const float y : {7.8f, 9.0f}) {
        skin(m,
             {{y, upper(y) - 0.02f},
              {y + 1.2f, upper(y + 1.2f) - 0.02f},
              {y + 0.6f, upper(y + 0.6f) - 0.75f}},
             half(3.0f), kUkWhite, Part::Engine);
    }
    const auto lower = [](float y) { return -0.9f - (y - 7.0f) * 0.386f; };
    skin(m, {{7.8f, lower(7.8f) + 0.02f}, {8.4f, lower(8.4f) + 0.75f}, {9.0f, lower(9.0f) + 0.02f}},
         half(3.0f), kUkWhite, Part::Engine);
}

// Ace: N1, the AVG's 3rd Squadron "Hell's Angels", Burma, 1941-42 (the Hawk 81-A-2, the P-40B/C's
// export twin). Dark Earth and Dark Green above (p40b_camo); light grey kNavyLightGray underneath
// (est.); the shark mouth (p40b_shark); a red kUkRed band round the rear fuselage ahead of the
// tail, y -6.6 to -7.8 (1.2 u, place est.).
void p40b_N1(std::vector<Block>& m) {
    p40b_camo(m, kNavyLightGray);
    p40b_shark(m);
    body_band(m, p40b_body, -6.6f, -7.8f, {}, kUkRed, Part::Tail, 0.05f);
}

// Tour Complete: (c) the US white ID bands with the olive drab lifted to FS 34088 {101, 94, 76}:
// the nose band y 9.3 to 10.87 round the nose and over the chin's front; the fin and rudder band z
// 1.985-3.185 in two profiles; a band across each tailplane half x 2.17-3.37. White kIdWhite.
void p40b_c(std::vector<Block>& m) {
    recolour(m, kOliveDrab41, kOliveDrabLifted);
    for (const float side : {-1.0f, 1.0f}) {
        band_across(m, side, kP40bTailRoot, kP40bTailJoint, 2.17f, 3.37f);
    }
    m.push_back(band_round(9.3f, section_at(8.6f, kP40bNoseBack, 10.85f, kP40bNoseFront, 9.3f),
                           10.87f, kP40bNoseFront, Part::Engine));
    m.push_back(paint(profile(0.95f + kBandProud,
                              {{{9.3f, -1.78f}, {9.86f, -1.42f}, {9.95f, -0.86f}, {9.3f, -0.86f}}},
                              kIdWhite, Part::Engine)));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-11.94f, 1.985f}, {-8.66f, 1.985f}, {-9.07f, 2.53f}, {-11.84f, 2.53f}}},
          std::array<std::array<float, 2>, 4>{
              {{-11.84f, 2.53f}, {-9.07f, 2.53f}, {-9.61f, 3.185f}, {-11.3f, 3.185f}}}}) {
        m.push_back(paint(profile(0.2f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
}

// =================================================================================================
// P-40E (p40e_model)
// =================================================================================================

constexpr Section kP40eCowlBack{1.06f, -1.0f, 1.33f};
constexpr Section kP40eCowlFront{1.01f, -1.0f, 1.23f};
constexpr Section kP40eChinBack{1.0f, -2.32f, -1.0f};
constexpr Section kP40eChinDeep{1.0f, -2.71f, -1.0f};
constexpr Section kP40eChinRise{0.97f, -2.5f, -1.0f};
constexpr Section kP40eChinFront{0.95f, -1.96f, -1.0f};
constexpr WingStation kP40eTailRoot{0.2f, -12.15f, -7.76f, 0.65f, 1.0f};
constexpr WingStation kP40eTailJoint{3.97f, -11.3f, -9.13f, 0.65f, 1.0f};
constexpr WingStation kP40eTailTipRoot{3.5f, -11.41f, -8.96f, 0.7f, 0.95f};
constexpr WingStation kP40eTailTip{4.88f, -10.45f, -10.05f, 0.7f, 0.95f};
constexpr std::array<WingStation, 6> kP40eWing{{{1.23f, -1.69f, 5.06f, -1.95f, -1.02f},
                                                {7.6f, -0.05f, 4.96f, -1.09f, -0.51f},
                                                {8.0f, 0.085f, 4.946f, -1.037f, -0.477f},
                                                {13.6f, 1.97f, 4.75f, -0.29f, -0.02f},
                                                {14.04f, 2.44f, 4.49f, -0.21f, -0.04f},
                                                {14.34f, 3.2f, 3.9f, -0.17f, -0.03f}}};
// The P-40E's body at y: the cowl, the fuselage, the rear body and the tail cone.
Section p40e_body(float y) {
    if (y >= 4.5f) {
        return section_at(4.5f, kP40eCowlBack, 10.29f, kP40eCowlFront, y);
    }
    if (y >= -1.5f) {
        return section_at(-1.5f, {1.08f, -2.06f, 1.33f}, 4.5f, {1.23f, -2.31f, 1.33f}, y);
    }
    if (y >= -7.83f) {
        return section_at(-7.83f, {0.53f, -1.12f, 1.48f}, -1.5f, {1.08f, -2.06f, 2.11f}, y);
    }
    return section_at(-10.06f, {0.2f, -0.9f, 1.21f}, -7.83f, {0.53f, -1.12f, 1.48f}, y);
}
// Its chin at y (4.5 to 9.96).
Section p40e_chin(float y) {
    if (y >= 9.2f) {
        return section_at(9.2f, kP40eChinRise, 9.96f, kP40eChinFront, y);
    }
    if (y >= 7.6f) {
        return section_at(7.6f, kP40eChinDeep, 9.2f, kP40eChinRise, y);
    }
    return section_at(4.5f, kP40eChinBack, 7.6f, kP40eChinDeep, y);
}
const std::vector<Poly> kP40eFin{
    {{-12.19f, 1.21f}, {-8.03f, 1.48f}, {-9.3f, 3.05f}, {-11.54f, 3.05f}},
    {{-11.77f, 2.61f}, {-8.94f, 2.61f}, {-10.0f, 3.84f}, {-11.03f, 3.63f}}};

// Ace: N2, the 11th Fighter Squadron "Aleutian Tigers", Alaska, 1942. Olive drab over neutral
// grey; a yellow kArmyYellow tiger head over the chin and the lower nose from the spinner back to
// y 6.2 (the whole chin, and the cowl's flank under a line rising from z -1.0 at y 6.2 to z 0.3 at
// the spinner), with three slanting black kBlack stripes across it (0.45 u wide); the mouth open
// at the intake (the dark intake left as it is). The face itself is too small to draw.
void p40e_N2(std::vector<Block>& m) {
    body_band(m, p40e_chin, 9.98f, 6.2f, {9.2f, 7.6f}, kArmyYellow, Part::Engine, 0.04f);
    const auto half = [](float layer) {
        return [layer](float y, float z) {
            return (z > -0.98f ? p40e_body(std::min(std::max(y, 4.5f), 10.29f)).half : 1.0f) +
                   0.03f * layer + 0.04f;
        };
    };
    const auto top = [](float y) { return -1.0f + (y - 6.2f) / 4.07f * 1.3f; };
    skin(m, {{6.2f, -1.0f}, {10.27f, top(10.27f)}, {10.27f, -1.0f}}, half(1.0f), kArmyYellow,
         Part::Engine);
    const auto bottom = [](float y) { return p40e_chin(std::min(y, 9.96f)).bottom; };
    for (const float y : {7.0f, 8.2f, 9.3f}) {
        const float up = y + 0.6f;
        skin(m,
             {{y, bottom(y) - 0.04f},
              {y + 0.45f, bottom(y + 0.45f) - 0.04f},
              {up + 0.45f, top(up + 0.45f) - 0.05f},
              {up, top(up) - 0.05f}},
             half(2.0f), kBlack, Part::Engine);
    }
}

// The P-40E's shark mouth on the chin: its middle red kUkRed, white teeth kUkWhite (two on the
// upper lip, one on the lower), black kBlack lips, no eyes.
void p40e_shark(std::vector<Block>& m) {
    const auto half = [](float layer) {
        return [layer](float y, float z) {
            return (z > -0.98f ? p40e_body(std::min(std::max(y, 4.5f), 10.29f)).half : 1.0f) +
                   0.03f * layer + 0.04f;
        };
    };
    skin(m, {{6.0f, -1.0f}, {10.28f, 0.1f}, {10.28f, -1.0f}}, half(1.0f), kBlack, Part::Engine);
    skin(m, {{6.0f, -1.0f}, {9.96f, -1.0f}, {9.96f, -2.1f}, {9.2f, -2.55f}}, half(1.0f), kBlack,
         Part::Engine);
    skin(m, {{7.0f, -1.0f}, {10.25f, -0.2f}, {10.25f, -1.0f}}, half(2.0f), kUkRed, Part::Engine);
    skin(m, {{7.0f, -1.0f}, {9.9f, -1.0f}, {9.9f, -1.9f}, {9.2f, -2.3f}}, half(2.0f), kUkRed,
         Part::Engine);
    const auto upper = [](float y) { return -1.0f + (y - 7.0f) * 0.246f; };
    for (const float y : {7.9f, 9.0f}) {
        skin(m,
             {{y, upper(y) - 0.02f},
              {y + 1.1f, upper(y + 1.1f) - 0.02f},
              {y + 0.55f, upper(y + 0.55f) - 0.75f}},
             half(3.0f), kUkWhite, Part::Engine);
    }
    const auto lower = [](float y) { return -1.0f - (y - 7.0f) * 0.59f; };
    skin(m,
         {{7.8f, lower(7.8f) + 0.02f}, {8.35f, lower(8.35f) + 0.75f}, {8.9f, lower(8.9f) + 0.02f}},
         half(3.0f), kUkWhite, Part::Engine);
}

// Tour Complete: N1, No. 112 Squadron RAF, Kittyhawk I, February 1942. The desert scheme: Middle
// Stone (est. {176, 142, 86}) in the olive drab's place, Dark Earth kDarkEarth patches (the nose
// and cowl front above z -0.3 from y 6.0, the rear fuselage y -2.6 to -5.4, the fin's top, the
// left tailplane, across each wing), Azure Blue (est. {104, 138, 176}) underneath; the shark mouth
// (p40e_shark).
void p40e_N1(std::vector<Block>& m) {
    recolour(m, kOliveDrab41, kMiddleStone);
    recolour(m, kNeutralGrey43, kAzure);
    body_coat(m, p40e_body, 10.29f, 6.0f, {}, -0.3f, kDarkEarth, Part::Engine);
    body_coat(m, p40e_body, -2.6f, -5.4f, {}, -0.3f, kDarkEarth, Part::Tail);
    for (const Poly& p : kP40eFin) {
        const Poly q = clip_to(p, rect(-13.0f, -8.0f, 2.6f, 4.0f));
        if (q.size() >= 3) {
            fin_skin(m, q, 0.23f, kDarkEarth);
        }
    }
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        if (side < 0.0f) {
            patch(m, side, kP40eWing[0], kP40eWing[1], {0.0f, 0.5f, 0.3f, 0.8f}, kDarkEarth, wing);
            patch(m, side, kP40eWing[2], kP40eWing[3], {0.4f, 1.0f, 0.0f, 0.5f}, kDarkEarth, wing);
            patch(m, side, kP40eTailRoot, kP40eTailJoint, {0.0f, 1.0f, 0.0f, 1.0f}, kDarkEarth,
                  Part::Tail);
            patch(m, side, kP40eTailTipRoot, kP40eTailTip, {0.0f, 1.0f, 0.0f, 1.0f}, kDarkEarth,
                  Part::Tail);
        } else {
            patch(m, side, kP40eWing[0], kP40eWing[1], {0.5f, 1.0f, 0.1f, 0.6f}, kDarkEarth, wing);
            patch(m, side, kP40eWing[2], kP40eWing[3], {0.0f, 0.45f, 0.5f, 1.0f}, kDarkEarth, wing);
            for (std::size_t i = 3; i + 1 < kP40eWing.size(); ++i) {
                patch(m, side, kP40eWing[i], kP40eWing[i + 1], {0.0f, 1.0f, 0.0f, 1.0f}, kDarkEarth,
                      wing);
            }
        }
    }
    p40e_shark(m);
}

// =================================================================================================
// F4F-4 (f4f4_model)
// =================================================================================================

constexpr Section kF4fCowlBack{1.82f, -1.87f, 1.87f};
constexpr Section kF4fLip{1.25f, -1.2f, 1.43f};
// The F4F-4's body at y, the lip back to the tail cone's end.
Section f4f_body(float y) {
    if (y >= 7.45f) {
        return section_at(7.45f, kF4fCowlBack, 9.43f, kF4fLip, y);
    }
    if (y >= 4.42f) {
        return section_at(4.42f, {1.86f, -1.97f, 2.18f}, 7.45f, kF4fCowlBack, y);
    }
    if (y >= 1.2f) {
        return section_at(1.2f, {1.8f, -1.87f, 1.8f}, 4.42f, {1.86f, -1.97f, 2.18f}, y);
    }
    if (y >= -2.0f) {
        return section_at(-2.0f, {1.62f, -1.55f, 2.28f}, 1.2f, {1.75f, -1.87f, 2.91f}, y);
    }
    if (y >= -6.3f) {
        return section_at(-6.3f, {0.95f, -0.92f, 1.71f}, -2.0f, {1.62f, -1.55f, 2.28f}, y);
    }
    return section_at(-10.34f, {0.2f, -0.11f, 1.5f}, -6.3f, {0.95f, -0.92f, 1.71f}, y);
}

// Ace: N2, the Navy's 1943 tri-colour (F4F-4 / FM-1). kNavySeaBlue on the tops of the wings and
// tailplanes and over the fuselage's top (above z 1.6); kNavyIntermediateBlue on the fuselage's
// sides and the fin; kNavyInsigniaWhite underneath (the Light Gray's places). No marks.
void f4f4_N2(std::vector<Block>& m) {
    for (Block& b : m) {
        const Extent e = extent(b);
        if (b.colour == kNavyLightGray) {
            b.colour = kNavyInsigniaWhite;
        } else if (b.colour == kNavyBlueGray) {
            b.colour = (is_wing(b) || is_tailplane(b, e)) ? kNavySeaBlue : kNavyIntermediateBlue;
        }
    }
    body_coat(m, f4f_body, 9.43f, -10.34f, {7.45f, 4.42f, 1.2f, -2.0f, -6.3f}, 1.6f, kNavySeaBlue,
              Part::Fuselage, 0.02f);
}

// Tour Complete: N1, the pre-war "yellow wings", VF-4 (VF-41 from 1941), USS Ranger, 1940-41
// (F4F-3), a section leader. The fuselage and the wings' undersides kSilver; the wings' upper
// surfaces kArmyYellow; the fin, rudder and tailplanes Ranger's willow green {96, 140, 90} (est.);
// the cowling red kUkRed and a red band round the fuselage behind the cockpit, y -3.0 to -4.2 (1.2
// u, the section colour proposed red, place est.). The chevron left off (about 1 px).
void f4f4_N1(std::vector<Block>& m) {
    for (Block& b : m) {
        const Extent e = extent(b);
        if (!(b.colour == kNavyBlueGray) && !(b.colour == kNavyLightGray)) {
            continue;
        }
        if (is_fin(b, e, 0.31f) || is_tailplane(b, e)) {
            b.colour = kWillowGreen;
        } else if (b.part == Part::Engine) {
            b.colour = kUkRed;
        } else if (is_wing(b) && !b.detail) {
            b.colour = kArmyYellow;
        } else {
            b.colour = kSilver;
        }
    }
    body_band(m, f4f_body, -3.0f, -4.2f, {}, kUkRed, Part::Tail);
}

// =================================================================================================
// P-38F (p38f_model)
// =================================================================================================

constexpr Section kP38NoseTip{0.15f, -0.3f, 0.1f};
constexpr Section kP38NoseCone{0.62f, -1.2f, 0.85f};
constexpr Section kP38Nose{0.99f, -1.6f, 1.25f};

// The gondola's nose cone from y 13.0 to its tip at 14.55, in `colour`.
void p38_nose_cone(std::vector<Block>& m, Rgb8 colour) {
    m.push_back(band_round(13.0f, section_at(11.5f, kP38Nose, 13.3f, kP38NoseCone, 13.0f), 13.3f,
                           kP38NoseCone, Part::Fuselage, colour));
    m.push_back(band_round(13.3f, kP38NoseCone, 14.55f, kP38NoseTip, Part::Fuselage, colour));
}

// Ace: N2, Richard Bong's Marge, 1944 (P-38J-15, 42-103993). Natural metal kSilver all over; red
// kUkRed on the gondola's nose cone (y 13.0 to the tip), the spinners, the wingtips (the outer
// wing from x 18.53, top and underneath) and the fins' and rudders' round tops (above z 3.9). Nose
// art and kill flags left off.
void p38f_N2(std::vector<Block>& m) {
    for (Block& b : m) {
        const Extent e = extent(b);
        if (!(b.colour == kOliveDrab41) && !(b.colour == kNeutralGrey43)) {
            continue;
        }
        const bool tip = is_wing(b) && std::max(std::abs(e.x0), std::abs(e.x1)) > 18.6f &&
                         std::min(std::abs(e.x0), std::abs(e.x1)) >= 18.4f;
        const bool fin_top = b.part == Part::Tail && e.z0 >= 3.85f && e.x1 - e.x0 < 0.5f;
        b.colour = tip || fin_top ? kUkRed : kSilver;
    }
    p38_nose_cone(m, kUkRed);
}

// Tour Complete: N1, the F-5A photo Lightning in Synthetic Haze, 1943. Haze blue overall: the
// olive drab's places {88, 112, 150}, the grey's {132, 156, 184} (both est.). No marks.
void p38f_N1(std::vector<Block>& m) {
    recolour(m, kOliveDrab41, kHazeTop);
    recolour(m, kNeutralGrey43, kHazeUnder);
}

// =================================================================================================
// P-47D (p47d_model)
// =================================================================================================

constexpr Section kP47CowlBack{1.66f, -1.0f, 1.97f};
constexpr Section kP47CowlFront{1.45f, -1.0f, 1.3f};
constexpr Section kP47ChinBack{1.22f, -2.73f, -1.0f};
constexpr Section kP47ChinFront{1.0f, -2.1f, -1.0f};
constexpr std::array<WingStation, 7> kP47Wing{{{1.2f, 0.18f, 7.25f, -1.75f, -0.82f},
                                               {7.0f, 0.66f, 6.97f, -1.04f, -0.38f},
                                               {9.5f, 1.215f, 6.835f, -0.72f, -0.21f},
                                               {12.0f, 1.77f, 6.7f, -0.4f, -0.04f},
                                               {14.6f, 3.2f, 6.43f, -0.06f, 0.13f},
                                               {15.25f, 3.85f, 6.08f, 0.0f, 0.14f},
                                               {15.68f, 4.7f, 5.4f, 0.04f, 0.14f}}};
constexpr WingStation kP47TailOut{3.2f, -13.31f, -9.97f, 0.67f, 0.87f};
constexpr WingStation kP47TailEnd{5.6f, -12.68f, -10.88f, 0.67f, 0.87f};

// Ace: N3, the 348th Fighter Group, New Guinea, late 1943 (Neel Kearby's group). Olive drab over
// grey; the whole tail white kUkWhite (the fin, rudder and both tailplanes, top and under); white
// wing leading edges, 0.6 u deep, top and underneath, from the root to the tip.
void p47d_N3(std::vector<Block>& m) {
    recolour_if(
        m,
        [](const Block& b, const Extent& e) {
            return (b.colour == kOliveDrab41 || b.colour == kNeutralGrey43) &&
                   (is_fin(b, e, 0.18f) || is_tailplane(b, e));
        },
        kUkWhite);
    for (const float side : {-1.0f, 1.0f}) {
        strip(m, side, kP47Wing, 1.2f, 15.68f, kUkWhite, wing_part(side), true, true, 0.6f);
    }
}

// Tour Complete: (a) the 1943 ETO white ID bands: the 24 in nose band y 10.69-12.25 round the cowl
// and its chin; the fin band z 2.61-3.81; tailplane bands x 3.44-4.64.
void p47d_a(std::vector<Block>& m) {
    m.push_back(band_round(10.69f, section_at(8.24f, kP47CowlBack, 12.23f, kP47CowlFront, 10.69f),
                           12.25f, kP47CowlFront, Part::Engine));
    m.push_back(band_round(10.69f, section_at(8.24f, kP47ChinBack, 12.15f, kP47ChinFront, 10.69f),
                           12.17f, kP47ChinFront, Part::Engine));
    for (const auto& yz :
         {std::array<std::array<float, 2>, 4>{
              {{-13.594f, 2.61f}, {-9.816f, 2.61f}, {-10.25f, 3.35f}, {-13.47f, 3.35f}}},
          std::array<std::array<float, 2>, 4>{
              {{-13.45f, 3.35f}, {-10.253f, 3.35f}, {-10.541f, 3.81f}, {-13.233f, 3.81f}}}}) {
        m.push_back(paint(profile(0.18f + kBandProud, yz, kIdWhite, Part::Tail)));
    }
    for (const float side : {-1.0f, 1.0f}) {
        band_across(m, side, kP47TailOut, kP47TailEnd, 3.44f, 4.64f);
    }
}

// =================================================================================================
// F6F-3 (f6f3_model)
// =================================================================================================

constexpr Section kF6fCowlMid{1.8f, -2.43f, 1.86f};
constexpr Section kF6fLip{1.43f, -1.77f, 1.27f};
constexpr WingStation kF6fTailRoot{0.15f, -12.17f, -8.07f, -0.55f, -0.1f};
constexpr WingStation kF6fTailMid{3.0f, -12.17f, -8.7f, -0.55f, -0.1f};
constexpr WingStation kF6fTailEnd{6.4f, -12.17f, -9.67f, -0.55f, -0.1f};
constexpr std::array<WingStation, 6> kF6fWing{{{1.6f, -0.41f, 7.23f, -1.62f, -0.42f},
                                               {4.6f, 0.08f, 6.99f, -1.6f, -0.45f},
                                               {9.5f, 0.88f, 6.55f, -0.8f, 0.0f},
                                               {14.5f, 1.7f, 6.1f, 0.02f, 0.46f},
                                               {16.22f, 1.98f, 5.94f, 0.28f, 0.6f},
                                               {16.47f, 2.75f, 5.67f, 0.32f, 0.58f}}};
// The F6F-3's body at y, the lip back to the tail's end.
Section f6f_body(float y) {
    if (y >= 9.6f) {
        return section_at(9.6f, kF6fCowlMid, 11.23f, kF6fLip, y);
    }
    if (y >= 7.86f) {
        return section_at(7.86f, {1.91f, -2.55f, 1.97f}, 9.6f, kF6fCowlMid, y);
    }
    if (y >= 4.62f) {
        return section_at(4.62f, {1.93f, -2.8f, 2.13f}, 7.86f, {1.91f, -2.55f, 1.97f}, y);
    }
    if (y >= 1.64f) {
        return section_at(1.64f, {1.87f, -2.83f, 2.13f}, 4.62f, {1.93f, -2.8f, 2.13f}, y);
    }
    if (y >= -2.3f) {
        return section_at(-2.3f, {1.36f, -2.71f, 1.6f}, 1.64f, {1.75f, -2.83f, 1.9f}, y);
    }
    if (y >= -6.3f) {
        return section_at(-6.3f, {0.88f, -2.51f, 0.79f}, -2.3f, {1.36f, -2.71f, 1.6f}, y);
    }
    return section_at(-9.3f, {0.45f, -2.29f, 0.55f}, -6.3f, {0.88f, -2.51f, 0.79f}, y);
}
const std::vector<Poly> kF6fFin{
    {{-12.89f, -1.4f}, {-9.3f, 0.0f}, {-9.92f, 2.4f}, {-12.66f, 2.4f}},
    {{-12.66f, 2.3f}, {-9.87f, 2.3f}, {-10.39f, 3.2f}, {-12.39f, 3.2f}},
    {{-12.5f, 2.95f}, {-10.22f, 2.95f}, {-10.9f, 3.64f}, {-12.0f, 3.64f}}};

// Ace: N1, the Fleet Air Arm's Hellcat I, 800 Squadron, HMS Emperor, Operation Dragoon, August-
// September 1944. The Temperate Sea Scheme: Extra Dark Sea Grey (est. {72, 82, 92}) in the Sea
// Blue's and Intermediate Blue's places, Dark Slate Grey (est. {78, 90, 76}) patches over it (the
// cowl and nose above z 0.3, the rear fuselage y -2.3 to -6.3 above z 0.3, the fin's top, the left
// tailplane, across each wing); Sky kSky underneath (open: Sky or Beige Green); the invasion
// stripes, three white and two black (kUkWhite, kBlack) 1.154 u each, round the rear fuselage from
// y -2.4 back to -8.17 and round each outer wing x 5.0-10.77 (est.), top and bottom.
void f6f3_N1(std::vector<Block>& m) {
    recolour(m, kNavySeaBlue, kExtraDarkSeaGrey);
    recolour(m, kNavyIntermediateBlue, kExtraDarkSeaGrey);
    recolour(m, kNavyInsigniaWhite, kSky);
    body_coat(m, f6f_body, 11.23f, 7.86f, {9.6f}, 0.3f, kDarkSlateGrey, Part::Engine);
    body_coat(m, f6f_body, -2.3f, -6.3f, {}, 0.3f, kDarkSlateGrey, Part::Fuselage);
    for (const Poly& p : kF6fFin) {
        const Poly q = clip_to(p, rect(-13.0f, -9.0f, 1.6f, 4.0f));
        if (q.size() >= 3) {
            fin_skin(m, q, 0.22f + 0.03f, kDarkSlateGrey);
        }
    }
    for (const float side : {-1.0f, 1.0f}) {
        const Part wing = wing_part(side);
        if (side < 0.0f) {
            patch(m, side, kF6fWing[1], kF6fWing[2], {0.0f, 0.5f, 0.3f, 0.8f}, kDarkSlateGrey,
                  wing);
            patch(m, side, kF6fWing[2], kF6fWing[3], {0.4f, 1.0f, 0.0f, 0.5f}, kDarkSlateGrey,
                  wing);
            patch(m, side, kF6fTailRoot, kF6fTailMid, {0.0f, 1.0f, 0.0f, 1.0f}, kDarkSlateGrey,
                  Part::Tail);
            patch(m, side, kF6fTailMid, kF6fTailEnd, {0.0f, 1.0f, 0.0f, 1.0f}, kDarkSlateGrey,
                  Part::Tail);
        } else {
            patch(m, side, kF6fWing[0], kF6fWing[1], {0.0f, 1.0f, 0.0f, 1.0f}, kDarkSlateGrey,
                  wing);
            patch(m, side, kF6fWing[2], kF6fWing[3], {0.0f, 0.45f, 0.5f, 1.0f}, kDarkSlateGrey,
                  wing);
        }
    }
    constexpr std::array<Rgb8, 5> kFaa{kUkWhite, kBlack, kUkWhite, kBlack, kUkWhite};
    for (std::size_t i = 0; i < kFaa.size(); ++i) {
        const float front = -2.4f - kStripeU * static_cast<float>(i);
        body_band(m, f6f_body, front, front - kStripeU, {-6.3f}, kFaa[i], Part::Tail);
        for (const float side : {-1.0f, 1.0f}) {
            const float x0 = 5.0f + kStripeU * static_cast<float>(i);
            strip(m, side, kF6fWing, x0, x0 + kStripeU, kFaa[i], wing_part(side), true, true,
                  100.0f, 0.03f);
        }
    }
}

// Tour Complete: N2, overall Glossy Sea Blue, 1945 (F6F-5): kGlossySeaBlue {30, 42, 62} overall
// (the tri-colour's three colours recoloured), no marks.
void f6f3_N2(std::vector<Block>& m) {
    recolour(m, kNavySeaBlue, kGlossySeaBlue);
    recolour(m, kNavyIntermediateBlue, kGlossySeaBlue);
    recolour(m, kNavyInsigniaWhite, kGlossySeaBlue);
}

// =================================================================================================
// P-51B (p51b_model)
// =================================================================================================

constexpr Section kP51Cowl{1.2f, -1.92f, 1.26f};
constexpr Section kP51CowlMid{1.08f, -1.68f, 1.07f};
constexpr Section kP51CowlFront{0.9f, -1.13f, 0.92f};
constexpr std::array<WingStation, 4> kP51Wing{{{1.21f, -0.96f, 5.51f, -1.95f, -0.95f},
                                               {7.0f, 0.1f, 5.07f, -1.25f, -0.58f},
                                               {13.6f, 1.32f, 4.57f, -0.44f, -0.16f},
                                               {14.24f, 2.9f, 4.1f, -0.38f, -0.13f}}};

// The nose band from y `back` to the spinner, round the cowl and over the carburettor intake, in
// `colour`.
void p51_nose(std::vector<Block>& m, float back, Rgb8 colour) {
    if (back < 9.27f) {
        m.push_back(band_round(back, section_at(7.0f, kP51Cowl, 9.27f, kP51CowlMid, back), 9.27f,
                               kP51CowlMid, Part::Engine, colour));
        m.push_back(band_round(9.27f, kP51CowlMid, 10.68f, kP51CowlFront, Part::Engine, colour));
    } else {
        m.push_back(band_round(back, section_at(9.27f, kP51CowlMid, 10.66f, kP51CowlFront, back),
                               10.68f, kP51CowlFront, Part::Engine, colour));
    }
    m.push_back(paint(
        box(-0.46f, 0.46f, std::max(back, 9.4f), 10.64f, -1.48f, -1.01f, colour, Part::Engine)));
}

// The P-51B's body from the spinner back to the tail cone (the cowl tapers, the fuselage).
Section p51b_body(float y) {
    if (y >= 9.27f) {
        return section_at(9.27f, kP51CowlMid, 10.66f, kP51CowlFront, y);
    }
    if (y >= 7.0f) {
        return section_at(7.0f, kP51Cowl, 9.27f, kP51CowlMid, y);
    }
    if (y >= 4.6f) {
        return section_at(4.6f, {1.21f, -1.94f, 1.41f}, 7.0f, kP51Cowl, y);
    }
    return section_at(-1.6f, {1.0f, -1.62f, 1.23f}, 4.6f, {1.21f, -1.94f, 1.23f}, y);
}

// Ace: N5, the 332nd Fighter Group "Red Tails", 100th FS, Ramitelli, summer 1944, a P-51C. Olive
// drab over grey (as delivered); red kUkRed on the spinner, a 12 in nose band (y 9.89 to the
// spinner), the tail feathers (fin, rudder and both tailplanes, top and under) and the wingtips
// (the tip panels from x 13.6); a yellow kArmyYellow band round each wing about 6 ft in from the
// tip, x 9.0-10.2 (the 15th Air Force's, est.).
void p51b_N5(std::vector<Block>& m) {
    recolour_if(
        m,
        [](const Block& b, const Extent& e) {
            const bool tip = is_wing(b) && std::min(std::abs(e.x0), std::abs(e.x1)) >= 13.55f;
            return (b.colour == kOliveDrab41 || b.colour == kNeutralGrey43) &&
                   (is_fin(b, e, 0.17f) || is_tailplane(b, e) || tip);
        },
        kUkRed);
    p51_nose(m, 9.89f, kUkRed);
    for (const float side : {-1.0f, 1.0f}) {
        strip(m, side, kP51Wing, 9.0f, 10.2f, kArmyYellow, wing_part(side), true, true);
    }
}

// Tour Complete: N6, the 4th Fighter Group, late 1944, a natural-metal P-51B. Natural metal
// kSilver with an olive drab anti-glare panel over the top of the nose from the windscreen (y 3.94)
// forward, down to z 0.55 (est., as the P-51D's); the group's red kUkRed nose band widened to 24
// in in December 1944 (y 9.12 to the spinner) and the red spinner.
void p51b_N6(std::vector<Block>& m) {
    recolour(m, kOliveDrab41, kSilver);
    recolour(m, kNeutralGrey43, kSilver);
    body_coat(m, p51b_body, 9.12f, 3.94f, {9.27f, 7.0f, 4.6f}, 0.55f, kOliveDrab41, Part::Engine,
              0.03f);
    p51_nose(m, 9.12f, kUkRed);
}

// =================================================================================================
// F4U-1D (corsair_build)
// =================================================================================================

constexpr NavyScheme kTriColour{kNavySeaBlue, kNavyIntermediateBlue, kNavyInsigniaWhite,
                                kNavyIntermediateBlue};
constexpr Section kF4uCowlBack{1.86f, -1.84f, 1.85f};
constexpr Section kF4uCowlMid{1.8f, -1.8f, 1.79f};
constexpr Section kF4uLip{1.45f, -1.5f, 1.5f};
const std::vector<Poly> kF4uFin{{{-10.95f, 1.5f}, {-6.6f, 1.95f}, {-7.13f, 3.4f}, {-10.6f, 3.4f}},
                                {{-10.62f, 3.3f}, {-7.1f, 3.3f}, {-7.62f, 4.9f}, {-10.29f, 4.9f}},
                                {{-10.42f, 4.7f}, {-7.55f, 4.7f}, {-8.63f, 6.03f}, {-9.9f, 5.4f}}};
Section f4u_cowl(float y) {
    return y >= 10.5f ? section_at(10.5f, kF4uCowlMid, 11.25f, kF4uLip, y)
                      : section_at(8.43f, kF4uCowlBack, 10.5f, kF4uCowlMid, y);
}

// The Corsair's plain airframe `m` repainted in another Navy scheme, as corsair_build() paints it:
// its blocks there are the plain model's, block for block, but for their colours and the scheme's
// coats. So each of m's blocks takes its colour from there (the hub keeps its own), and the coats
// go in where they come; nothing of m's is moved, added or taken away. (Blocks match by place
// within a hair, not bit for bit: a compiler may fuse the two builds' arithmetic differently.)
void corsair_scheme(std::vector<Block>& m, const NavyScheme& s) {
    const auto same_place = [](const Block& a, const Block& b) {
        constexpr float kHair = 1e-4f;
        for (std::size_t i = 0; i < a.corners.size(); ++i) {
            if (std::abs(a.corners[i].x - b.corners[i].x) > kHair ||
                std::abs(a.corners[i].y - b.corners[i].y) > kHair ||
                std::abs(a.corners[i].z - b.corners[i].z) > kHair) {
                return false;
            }
        }
        return a.part == b.part && a.detail == b.detail;
    };
    const std::vector<Block> painted = corsair_build(s);
    std::vector<Block> out;
    out.reserve(painted.size() + m.size());
    std::size_t next = 0;
    for (const Block& t : painted) {
        if (next < m.size() && same_place(m[next], t)) {
            Block b = m[next++];
            if (!b.spinner) {
                b.colour = t.colour;
            }
            out.push_back(b);
        } else if (t.detail) {
            out.push_back(t); // a coat the scheme adds
        }
    }
    out.insert(out.end(), m.begin() + static_cast<std::ptrdiff_t>(next), m.end());
    m = std::move(out);
}

// Ace: N1, VMF-312 "Checkerboards", Kadena, Okinawa, April 1945. Glossy Sea Blue; red kUkRed and
// white kUkWhite checks (colours est.) in 1.2 u squares: two rows round the cowling from its lip
// back (y 11.25 to 8.85), three levels up each side (cut at z -0.6 and 0.6); and over the rudder
// (the fin's blades aft of y -8.55: two columns, the grid from y -10.95 and z 1.5).
void f4u1d_N1(std::vector<Block>& m) {
    body_checks(m, f4u_cowl, {11.25f, 10.05f, 8.85f}, {10.5f}, {-0.6f, 0.6f}, kUkRed, kUkWhite,
                Part::Engine);
    fin_checks(m, kF4uFin, 0.15f + 0.05f, -10.95f, 1.5f, 1.2f, kUkWhite, kUkRed, -11.5f, -8.55f);
}

// Tour Complete: (a2) the white ID bands on the tri-colour (Sea Blue above z 1.0, Insignia White
// below z -1.2 and under the inner wing, Intermediate Blue between and under the outer panels): the
// 24 in nose band y 9.71-11.27; the fin band z 3.76-4.96; tailplane bands x 3.69-4.89.
void f4u1d_a2(std::vector<Block>& m) {
    corsair_scheme(m, kTriColour);
    m.push_back(band_round(9.71f, section_at(8.43f, kF4uCowlBack, 10.5f, kF4uCowlMid, 9.71f), 10.5f,
                           kF4uCowlMid, Part::Engine));
    m.push_back(band_round(10.5f, kF4uCowlMid, 11.27f, kF4uLip, Part::Engine));
    m.push_back(
        paint(profile(0.15f + kBandProud,
                      {{{-10.542f, 3.76f}, {-7.246f, 3.76f}, {-7.677f, 4.96f}, {-10.242f, 4.96f}}},
                      kIdWhite, Part::Tail)));
    constexpr WingStation kF4uTailRoot{0.3f, -12.24f, -8.71f, 0.95f, 1.3f};
    constexpr WingStation kF4uTailEnd{5.22f, -11.67f, -9.49f, 0.95f, 1.3f};
    for (const float side : {-1.0f, 1.0f}) {
        band_across(m, side, kF4uTailRoot, kF4uTailEnd, 3.69f, 4.89f);
    }
}

// =================================================================================================
// P-51D (p51d_model)
// =================================================================================================

constexpr Section kD51CowlMid{1.08f, -1.74f, 1.21f};
constexpr Section kD51CowlFront{0.96f, -1.48f, 1.02f};
constexpr Section kD51RingBack{0.96f, -1.1f, 1.02f};
constexpr Section kD51RingFront{0.9f, -0.98f, 0.98f};
constexpr std::array<WingStation, 8> kD51Wing{{{1.21f, -1.1f, 5.95f, -1.92f, -0.62f},
                                               {1.67f, -0.97f, 5.61f, -1.81f, -0.62f},
                                               {3.0f, -0.71f, 5.33f, -1.5f, -0.6f},
                                               {7.2f, 0.084f, 5.025f, -0.996f, -0.302f},
                                               {8.6f, 0.349f, 4.923f, -0.828f, -0.203f},
                                               {13.75f, 1.32f, 4.55f, -0.2f, 0.15f},
                                               {13.9f, 1.97f, 4.47f, -0.18f, 0.13f},
                                               {14.24f, 3.0f, 4.1f, -0.08f, 0.08f}}};

// The rear fuselage's section at y; the radiator scoop's.
Section d51_body(float y) {
    constexpr Section kBody{1.21f, -1.92f, 1.45f};
    constexpr Section kBodyBack{0.97f, -1.85f, 1.54f};
    constexpr Section kRear{0.54f, -1.02f, 1.55f};
    if (y >= -2.1f) {
        return section_at(-2.1f, kBodyBack, 5.0f, kBody, y);
    }
    if (y >= -7.5f) {
        return section_at(-7.5f, kRear, -2.1f, kBodyBack, y);
    }
    return section_at(-10.5f, {0.24f, -0.49f, 1.3f}, -7.5f, kRear, y);
}
bool d51_scoop(float y, Section& out) {
    if (y >= -1.9f && y <= 0.25f) {
        out = section_at(-1.9f, {0.8f, -2.43f, -1.85f}, 0.25f, {0.8f, -2.8f, -1.85f}, y);
        return true;
    }
    if (y >= -4.4f && y < -1.9f) {
        out = section_at(-4.4f, {0.55f, -1.5f, -1.48f}, -1.9f, {0.8f, -2.43f, -1.85f}, y);
        return true;
    }
    return false;
}

// Ace: (b2) the June 1944 invasion stripes: five 18 in stripes, white, black, white, black, white,
// from y -1.80 back to -7.57 round the rear fuselage and the scoop under it, and round each wing
// from x 2.30 to 8.07 (est.), top and bottom.
void p51d_b2(std::vector<Block>& m) {
    constexpr std::array<Rgb8, 5> kColours{kIdWhite, kP51dBlack, kIdWhite, kP51dBlack, kIdWhite};
    for (std::size_t i = 0; i < kColours.size(); ++i) {
        const float front = -1.8f - kStripeU * static_cast<float>(i);
        const float back = front - kStripeU;
        std::array<float, 4> cuts{back, front, -2.1f, -7.5f};
        std::sort(cuts.begin(), cuts.end());
        for (std::size_t c = 0; c + 1 < cuts.size(); ++c) {
            const float y0 = std::max(cuts[c], back);
            const float y1 = std::min(cuts[c + 1], front);
            if (y1 - y0 < 0.01f) {
                continue;
            }
            const float mid = 0.5f * (y0 + y1);
            const Part part = mid >= -2.1f ? Part::Fuselage : Part::Tail;
            m.push_back(ring(y0, d51_body(y0), y1, d51_body(y1), kColours[i], part));
            Section s0;
            Section s1;
            std::array<float, 4> scoop_cuts{y0, -4.4f, -1.9f, y1};
            std::sort(scoop_cuts.begin(), scoop_cuts.end());
            for (std::size_t k = 0; k + 1 < scoop_cuts.size(); ++k) {
                const float z0 = std::max(scoop_cuts[k], y0);
                const float z1 = std::min(scoop_cuts[k + 1], y1);
                if (z1 - z0 > 0.01f && d51_scoop(z0 + 0.001f, s0) && d51_scoop(z1 - 0.001f, s1)) {
                    d51_scoop(z0, s0);
                    d51_scoop(z1, s1);
                    m.push_back(ring(z0, s0, z1, s1, kColours[i], Part::Fuselage));
                }
            }
        }
        for (const float side : {-1.0f, 1.0f}) {
            const float x0 = 2.3f + kStripeU * static_cast<float>(i);
            strip(m, side, kD51Wing, x0, x0 + kStripeU, kColours[i], wing_part(side), true, true);
        }
    }
}

// Tour Complete: N2, the 332nd Fighter Group "Red Tails" (the Tuskegee Airmen), 15th Air Force,
// Italy, 1944-45. Natural metal; the whole tail red kUkRed (the fin and its dorsal fillet, the
// rudder, both tailplanes top and under); the red spinner with a red 1.2 u nose band behind it (y
// 9.56-10.76, est.); a yellow kArmyYellow band round each wing about 6 ft in from the tip, x
// 9.0-10.2 (est.), top and bottom.
void p51d_N2(std::vector<Block>& m) {
    recolour_if(
        m,
        [](const Block& b, const Extent& e) {
            return b.colour == kSilver && (is_fin(b, e, 0.14f) || is_tailplane(b, e));
        },
        kUkRed);
    m.push_back(ring(9.56f, section_at(8.5f, kD51CowlMid, 10.25f, kD51CowlFront, 9.56f), 10.25f,
                     kD51CowlFront, kUkRed, Part::Engine, 0.08f));
    m.push_back(ring(10.25f, kD51RingBack, 10.76f, kD51RingFront, kUkRed, Part::Engine, 0.08f));
    for (const float side : {-1.0f, 1.0f}) {
        strip(m, side, kD51Wing, 9.0f, 10.2f, kArmyYellow, wing_part(side), true, true);
    }
}

// =================================================================================================
// Each plane's two looks: the paint and the spinner
// =================================================================================================

using Painter = void (*)(std::vector<Block>&);

// `look` painted on m: the Ace look's paint and spinner, or the Tour Complete look's.
bool dress(std::vector<Block>& m, Look look, Painter ace, Rgb8 ace_spinner, Painter tour,
           Rgb8 tour_spinner) {
    if (look == Look::Ace) {
        ace(m);
        paint_spinner(m, ace_spinner);
    } else {
        tour(m);
        paint_spinner(m, tour_spinner);
    }
    return true;
}

// The spinners (insignia\pics\insignia-us.cpp, as approved; design/looks/us.md): bare metal on the
// P-12E's and P-26A's hubs and the Navy's (but the Corsair's black), natural metal on the P-36A
// and P-51D, olive drab or the look's own colour on the Army's, and red where the scheme's nose is.
bool repaint(ModelId id, Look look, std::vector<Block>& m) {
    if (look == Look::Plain) {
        return false;
    }
    switch (id) {
    case ModelId::P12:
        return dress(m, look, p12e_b, kSilver, p12e_N2, kSilver);
    case ModelId::P26:
        return dress(m, look, p26a_b, kSilver, p26a_N1, kSilver);
    case ModelId::P36:
        return dress(m, look, p36a_N1, kSilver, p36a_N2, kOliveDrab41);
    case ModelId::P40:
        return dress(m, look, p40b_N1, kDarkGreen, p40b_c, kOliveDrabLifted);
    case ModelId::P40E:
        return dress(m, look, p40e_N2, kOliveDrab41, p40e_N1, kUkRed);
    case ModelId::Wildcat:
        return dress(m, look, f4f4_N2, kSilver, f4f4_N1, kSilver);
    case ModelId::P38:
        return dress(m, look, p38f_N2, kUkRed, p38f_N1, kHazeTop);
    case ModelId::P47:
        return dress(m, look, p47d_N3, kOliveDrab41, p47d_a, kOliveDrab41);
    case ModelId::Hellcat:
        return dress(m, look, f6f3_N1, kSilver, f6f3_N2, kSilver);
    case ModelId::P51B:
        return dress(m, look, p51b_N5, kUkRed, p51b_N6, kUkRed);
    case ModelId::Corsair:
        return dress(m, look, f4u1d_N1, kBlack, f4u1d_a2, kBlack);
    case ModelId::P51D:
        return dress(m, look, p51d_b2, kSilver, p51d_N2, kUkRed);
    default:
        return false;
    }
}

// =================================================================================================
// Each look's insignia (insignia\us.md, each plane's "Unlockable looks"; the approved pictures)
// =================================================================================================

insignia::Insignia put(insignia::Mark mark, insignia::Surface on, insignia::Sides sides, float x,
                       float y, float z) {
    return {std::move(mark), on, sides, {x, y, z}};
}

// The 1941-45 layout (Army from February 1941; Navy from February 1943): both fuselage sides, the
// upper left and the lower right wing; sizes in inches.
struct UsLayout {
    float body_y, body_z, body_x, body_d; // the fuselage star's centre, its side, its size
    float wing_x, wing_y, top_z, under_z, wing_d;
};
insignia::InsigniaSet us_layout(const UsLayout& p, insignia::Star type) {
    using insignia::Sides;
    using insignia::Surface;
    insignia::InsigniaSet s;
    s.push_back(put(insignia::us_star(type, insignia::in(p.body_d)), Surface::Side, Sides::Both,
                    p.body_x, p.body_y, p.body_z));
    s.push_back(put(insignia::us_star(type, insignia::in(p.wing_d)), Surface::WingTop, Sides::Left,
                    p.wing_x, p.wing_y, p.top_z));
    s.push_back(put(insignia::us_star(type, insignia::in(p.wing_d)), Surface::WingUnder,
                    Sides::Right, p.wing_x, p.wing_y, p.under_z));
    return s;
}

std::optional<insignia::InsigniaSet> insignia_of(ModelId id, Look look) {
    using insignia::in;
    using insignia::Roundel;
    using insignia::Sides;
    using insignia::Star;
    using insignia::Surface;
    const insignia::RafColours& raf = insignia::kRafDull; // one RAF set, 1938-45 (owner)
    const bool ace = look == Look::Ace;
    switch (id) {
    case ModelId::P12: {
        if (ace) {
            return insignia::plain_insignia(id); // (b): the pre-war Army set, as plain
        }
        // N2, the Navy's 1934 set: type A in the same four places, with no Army rudder stripes and
        // no lettering.
        insignia::InsigniaSet s;
        s.push_back(put(insignia::us_star(Star::A, in(36.0f)), Surface::WingTop, Sides::Both, 9.14f,
                        2.71f, 3.27f));
        s.push_back(put(insignia::us_star(Star::A, in(36.0f)), Surface::WingUnder, Sides::Both,
                        7.73f, 1.15f, -1.09f));
        return s;
    }
    case ModelId::P36:
        if (ace) {
            return insignia::plain_insignia(id); // N1, 1938-39: as plain
        }
        // N2, Pearl Harbor: the Army's camouflage set of 1941 (type A, 30 in), no rudder stripes.
        return us_layout({-3.83f, 0.76f, 0.76f, 30.0f, 10.06f, 3.38f, -0.02f, -0.54f, 30.0f},
                         Star::A);
    case ModelId::P40: {
        if (!ace) {
            return insignia::plain_insignia(id); // (c), 1941: as plain
        }
        // N1, the AVG: China's blue sky and white sun, 35 in (est.), over and under both wings
        // at the US star's station; no fuselage roundel, no rudder stripes.
        insignia::InsigniaSet s;
        s.push_back(
            put(insignia::roc_sun(in(35.0f)), Surface::WingTop, Sides::Both, 9.96f, 2.75f, -0.45f));
        s.push_back(put(insignia::roc_sun(in(35.0f)), Surface::WingUnder, Sides::Both, 9.96f, 2.75f,
                        -0.97f));
        return s;
    }
    case ModelId::P40E: {
        if (ace) {
            // N2, the Aleutians from June 1942: type D, the star alone, in plain's places.
            return us_layout({-4.73f, 0.10f, 0.80f, 35.0f, 9.97f, 2.81f, -0.32f, -0.77f, 35.0f},
                             Star::D);
        }
        // N1, No. 112 Squadron's Kittyhawk I, February 1942: the RAF day fighters' set of August
        // 1940 to June 1942: the fuselage A1 35 in, low behind the wing (est., as the Tomahawk's);
        // the upper wings B 50 in (est.); under the wings A 50 in; the 27 x 24 in fin flash in
        // three 8 in stripes, red forward, its rear edge on the hinge (y -10.06) and its base on
        // the fuselage's top line (z 1.3).
        insignia::InsigniaSet s;
        s.push_back(put(insignia::raf_roundel(Roundel::A1, in(35.0f), raf), Surface::Side,
                        Sides::Both, 0.98f, -2.6f, -0.6f));
        s.push_back(put(insignia::raf_roundel(Roundel::B, in(50.0f), raf), Surface::WingTop,
                        Sides::Both, 9.97f, 2.81f, -0.32f));
        s.push_back(put(insignia::raf_roundel(Roundel::A, in(50.0f), raf), Surface::WingUnder,
                        Sides::Both, 9.97f, 2.81f, -0.77f));
        s.push_back(put(insignia::raf_fin_flash(insignia::Flash::F1940, raf), Surface::Fin,
                        Sides::Both, 0.0f, -10.06f, 1.3f));
        return s;
    }
    case ModelId::Wildcat: {
        if (ace) {
            // N2, the tri-colour: the February 1943 layout, type F (star and bar, blue border) by
            // the 1943 rule: the fuselage 35 in, the upper left and lower right wing 40 in.
            return us_layout({-5.0f, 0.38f, 1.15f, 35.0f, 10.36f, 3.32f, 0.99f, 0.46f, 40.0f},
                             Star::F);
        }
        // N1, VF-4 in 1940: type A in all four wing places, 50 in, and the Neutrality Patrol's on
        // both sides of the forward fuselage, 30 in (est. y 3.0, z 0.0): its real place, under the
        // wing's root, where it hardly shows (owner, 2026-12-09).
        insignia::InsigniaSet s;
        s.push_back(put(insignia::us_star(Star::A, in(30.0f)), Surface::Side, Sides::Both, 1.83f,
                        3.0f, 0.0f));
        s.push_back(put(insignia::us_star(Star::A, in(50.0f)), Surface::WingTop, Sides::Both,
                        10.36f, 3.32f, 0.99f));
        s.push_back(put(insignia::us_star(Star::A, in(50.0f)), Surface::WingUnder, Sides::Both,
                        10.36f, 3.32f, 0.46f));
        return s;
    }
    case ModelId::P38: {
        if (!ace) {
            return insignia::plain_insignia(id); // N1, the F-5A, spring 1943: type D, as plain
        }
        // N2, Marge, 1944: type F (star and bar, blue border) in plain's places: each boom's
        // outboard side 25 in, the upper left and lower right wing 30 in.
        insignia::InsigniaSet s;
        s.push_back(put(insignia::us_star(Star::F, in(25.0f)), Surface::Side, Sides::Both, 7.03f,
                        -1.6f, 0.44f));
        s.push_back(put(insignia::us_star(Star::F, in(30.0f)), Surface::WingTop, Sides::Left,
                        15.78f, 3.92f, 1.76f));
        s.push_back(put(insignia::us_star(Star::F, in(30.0f)), Surface::WingUnder, Sides::Right,
                        15.78f, 3.92f, 1.29f));
        return s;
    }
    case ModelId::Hellcat: {
        if (!ace) {
            return insignia::plain_insignia(id); // N2, Glossy Sea Blue: type F, as plain
        }
        // N1, the Fleet Air Arm, 1944: the RAF's 1942-45 set in plain's places: the fuselage C1
        // 36 in, the upper wings B 45 in (est., the US star's size there), under the wings C 32 in,
        // the 24 in square fin flash 11-2-11 in, its rear edge on the rudder hinge (est. y -11.2)
        // and its base on the fuselage's top line (z 0.5).
        insignia::InsigniaSet s;
        s.push_back(put(insignia::raf_roundel(Roundel::C1, in(36.0f), raf), Surface::Side,
                        Sides::Both, 1.13f, -4.24f, -0.71f));
        s.push_back(put(insignia::raf_roundel(Roundel::B, in(45.0f), raf), Surface::WingTop,
                        Sides::Both, 11.62f, 3.79f, 0.20f));
        s.push_back(put(insignia::raf_roundel(Roundel::C, in(32.0f), raf), Surface::WingUnder,
                        Sides::Both, 11.62f, 3.79f, -0.45f));
        s.push_back(put(insignia::raf_fin_flash(insignia::Flash::F1942, raf), Surface::Fin,
                        Sides::Both, 0.0f, -11.2f, 0.5f));
        return s;
    }
    case ModelId::P26:  // (b) 1935 and N1 1934: the pre-war Army set
    case ModelId::P47:  // N3 and (a), 1943: type F
    case ModelId::P51B: // N5 and N6, 1944: type F
    case ModelId::Corsair:
    case ModelId::P51D:
        return insignia::plain_insignia(id); // as plain
    default:
        return std::nullopt;
    }
}

} // namespace us_looks

bool paint_look_us(ModelId id, Look look, std::vector<Block>& m) {
    return us_looks::repaint(id, look, m);
}

std::optional<insignia::InsigniaSet> look_insignia_us(ModelId id, Look look) {
    if (look == Look::Plain) {
        return std::nullopt;
    }
    return us_looks::insignia_of(id, look);
}

std::optional<LookInfo> look_info_us(PlaneId id, Look look) {
    if (look == Look::Plain) {
        return std::nullopt;
    }
    const bool ace = look == Look::Ace;
    const auto pick = [ace](LookInfo a, LookInfo t) { return ace ? a : t; };
    switch (id) {
    case PlaneId::P12E:
        return pick({"6TH PURSUIT SQN", 1934}, {"NAVY F4B-4, VF-3B", 1934});
    case PlaneId::P26A:
        return pick({"34TH ATTACK SQN", 1935}, {"AIR CORPS BLUE/YELLOW 1934", 1934});
    case PlaneId::P36A:
        return pick({"20TH PG COMMANDER", 1938}, {"PEARL HARBOR 1941", 1941});
    case PlaneId::P40B:
        return pick({"FLYING TIGERS", 1942}, {"WHITE BANDS, LIFTED OLIVE DRAB", 1941});
    case PlaneId::P40E:
        return pick({"ALEUTIAN TIGERS", 1942}, {"NO. 112 SQN KITTYHAWK", 1942});
    case PlaneId::F4F4:
        return pick({"1943 TRI-COLOUR", 1943}, {"PRE-WAR YELLOW WINGS, VF-4", 1940});
    case PlaneId::P38F:
        return pick({"MARGE, R.I. BONG", 1944}, {"F-5A PHOTO LIGHTNING", 1943});
    case PlaneId::P47D:
        return pick({"348TH FG, NEW GUINEA", 1943}, {"1943 ETO WHITE BANDS", 1943});
    case PlaneId::F6F3:
        return pick({"FAA HELLCAT I, 800 SQN", 1944}, {"GLOSSY SEA BLUE", 1945});
    case PlaneId::P51B:
        return pick({"RED TAILS P-51C", 1944}, {"4TH FG NATURAL METAL", 1944});
    case PlaneId::F4U1D:
        return pick({"VMF-312 CHECKERBOARDS", 1945}, {"WHITE BANDS ON TRI-COLOUR", 1944});
    case PlaneId::P51D:
        return pick({"JUNE 1944 STRIPES", 1944}, {"RED TAILS", 1944});
    default:
        return std::nullopt;
    }
}
