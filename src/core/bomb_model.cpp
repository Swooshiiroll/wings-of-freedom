#include "core/bomb_model.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "core/iso.hpp"

namespace wof {
namespace {

constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;

constexpr Rgb8 kUsBody{86, 92, 54};    // olive drab
constexpr Rgb8 kUsTail{66, 72, 42};    // the fin, a shade darker
constexpr Rgb8 kUsBand{224, 186, 50};  // the yellow nose band
constexpr Rgb8 kDeBody{68, 72, 78};    // dark grey
constexpr Rgb8 kDeFin{104, 108, 114};  // lighter grey fins and ring
constexpr Rgb8 kDeNose{150, 146, 128}; // the fuze at the tip
constexpr Rgb8 kUkBody{198, 160, 84};  // the pre-war buff yellow
constexpr Rgb8 kUkTail{172, 138, 72};  // the sheet-steel tail, a shade darker
constexpr Rgb8 kUkBand{96, 170, 108};  // the light green body band
constexpr Rgb8 kUkNose{184, 54, 42};   // the red band round the nose
constexpr Rgb8 kJpBody{142, 148, 146}; // the Navy's light grey
constexpr Rgb8 kJpGreen{58, 104, 70};  // the nose band and the tail struts
constexpr Rgb8 kJpBand{66, 96, 150};   // the blue band round the body

// A block along y from y0 to y1, with a different cross-section at each end: at y0 it spans x
// -w0..w0 and z b0..t0, at y1 x -w1..w1 and z b1..t1.
Block taper_y(float y0, float w0, float b0, float t0, float y1, float w1, float b1, float t1,
              Rgb8 colour) {
    Block k;
    k.corners = {{{-w0, y0, b0},
                  {w0, y0, b0},
                  {w1, y1, b1},
                  {-w1, y1, b1},
                  {-w0, y0, t0},
                  {w0, y0, t0},
                  {w1, y1, t1},
                  {-w1, y1, t1}}};
    k.colour = colour;
    k.part = Part::Fuselage;
    return k;
}

// A round-ish piece from y0 to y1, radius r0 to r1: two crossed boxes (a plus-shaped section)
// read as a cylinder at this size.
void round_piece(std::vector<Block>& m, float y0, float r0, float y1, float r1, Rgb8 colour) {
    constexpr float kArm = 0.72f;
    m.push_back(taper_y(y0, r0, -kArm * r0, kArm * r0, y1, r1, -kArm * r1, kArm * r1, colour));
    m.push_back(taper_y(y0, kArm * r0, -r0, r0, y1, kArm * r1, -r1, r1, colour));
}

// A thin flat plate, as a fin or part of a ring.
void plate(std::vector<Block>& m, float x0, float x1, float y0, float y1, float z0, float z1,
           Rgb8 colour) {
    m.push_back(box(x0, x1, y0, y1, z0, z1, colour, Part::Tail));
}

// The AN-M style: fat, rounded nose, a square box fin round a short tail cone, olive drab with a
// yellow band near the nose.
std::vector<Block> us_bomb() {
    std::vector<Block> m;
    constexpr float kR = 0.95f;
    constexpr float kFin = 1.2f;
    constexpr float kThick = 0.16f;
    // The box fin: four plates forming a square tube round the tail cone.
    plate(m, -kFin - kThick, -kFin, -3.0f, -1.8f, -kFin, kFin, kUsTail);
    plate(m, kFin, kFin + kThick, -3.0f, -1.8f, -kFin, kFin, kUsTail);
    plate(m, -kFin, kFin, -3.0f, -1.8f, kFin, kFin + kThick, kUsTail);
    plate(m, -kFin, kFin, -3.0f, -1.8f, -kFin - kThick, -kFin, kUsTail);
    round_piece(m, -2.8f, 0.30f, -1.3f, kR, kUsTail); // the tail cone
    round_piece(m, -1.3f, kR, 1.7f, kR, kUsBody);     // the body
    round_piece(m, 1.25f, kR + 0.03f, 1.65f, kR + 0.03f, kUsBand);
    round_piece(m, 1.7f, kR, 2.2f, 0.78f, kUsBody); // the rounded nose, in three steps
    round_piece(m, 2.2f, 0.78f, 2.65f, 0.50f, kUsBody);
    round_piece(m, 2.65f, 0.50f, 3.0f, 0.14f, kUsBody);
    return m;
}

// The SC style: slimmer, a long pointed nose, cross fins inside a square ring, dark grey.
std::vector<Block> de_bomb() {
    std::vector<Block> m;
    constexpr float kR = 0.72f;
    constexpr float kFin = 1.2f;
    constexpr float kThick = 0.14f;
    // The cross fins and the ring that joins their tips.
    plate(m, -kFin, kFin, -3.0f, -1.9f, -0.08f, 0.08f, kDeFin);
    plate(m, -0.08f, 0.08f, -3.0f, -1.9f, -kFin, kFin, kDeFin);
    plate(m, -kFin - kThick, -kFin, -2.7f, -2.3f, -kFin - kThick, kFin + kThick, kDeFin);
    plate(m, kFin, kFin + kThick, -2.7f, -2.3f, -kFin - kThick, kFin + kThick, kDeFin);
    plate(m, -kFin, kFin, -2.7f, -2.3f, kFin, kFin + kThick, kDeFin);
    plate(m, -kFin, kFin, -2.7f, -2.3f, -kFin - kThick, -kFin, kDeFin);
    round_piece(m, -2.8f, 0.22f, -1.0f, kR, kDeBody); // the tail cone
    round_piece(m, -1.0f, kR, 1.0f, kR, kDeBody);     // the body
    round_piece(m, 1.0f, kR, 1.9f, 0.60f, kDeBody);   // the long nose, in three steps
    round_piece(m, 1.9f, 0.60f, 2.6f, 0.34f, kDeBody);
    round_piece(m, 2.6f, 0.34f, 3.0f, 0.10f, kDeNose);
    return m;
}

// A round drum from y0 to y1: eight flat plates round the y axis, their outsides `outer` from it
// and their insides `inner`, flat on top, bottom and sides (where the fins meet them).
void drum(std::vector<Block>& m, float y0, float y1, float inner, float outer, Rgb8 colour) {
    constexpr int kSides = 8;
    constexpr float kStep = 2.0f * std::numbers::pi_v<float> / static_cast<float>(kSides);
    // The corners sit on the octagon's vertices, half a step either side of each flat.
    const float to_corner = 1.0f / std::cos(kStep * 0.5f);
    const float ri = inner * to_corner;
    const float ro = outer * to_corner;
    for (int i = 0; i < kSides; ++i) {
        const float a0 = (static_cast<float>(i) - 0.5f) * kStep;
        const float a1 = a0 + kStep;
        const auto at = [](float r, float a, float y) {
            return Vec3{r * std::cos(a), y, r * std::sin(a)};
        };
        Block k;
        k.corners = {{at(ri, a0, y0), at(ri, a1, y0), at(ri, a1, y1), at(ri, a0, y1),
                      at(ro, a0, y0), at(ro, a1, y0), at(ro, a1, y1), at(ro, a0, y1)}};
        k.colour = colour;
        k.part = Part::Tail;
        m.push_back(k);
    }
}

// The British GP style (the 250 lb GP Mk IV of the late 1930s): a streamlined teardrop, fattest
// just behind the rounded nose, tapering into a long sheet-steel tail cone; four fins held by a
// round drum no wider than the body. Buff yellow, as British bombs were painted until 1940, with a
// red band round the nose and a light green band round the body.
std::vector<Block> uk_bomb() {
    std::vector<Block> m;
    constexpr float kR = 0.82f;     // the body at its fattest
    constexpr float kOuter = 0.84f; // the drum, as wide as the body
    constexpr float kInner = 0.70f;
    constexpr float kHalf = 0.07f; // half a fin's thickness
    // The fins: from the cone out to the drum, then straight back inside it.
    const auto fins = [&m](float y0, float w0, float y1, float w1) {
        Block across = taper_y(y0, w0, -kHalf, kHalf, y1, w1, -kHalf, kHalf, kUkTail);
        Block upright = taper_y(y0, kHalf, -w0, w0, y1, kHalf, -w1, w1, kUkTail);
        across.part = Part::Tail;
        upright.part = Part::Tail;
        m.push_back(across);
        m.push_back(upright);
    };
    fins(-0.7f, 0.52f, -1.95f, kInner + 0.04f);
    fins(-1.95f, kInner + 0.04f, -3.0f, kInner + 0.04f);
    drum(m, -3.0f, -1.95f, kInner, kOuter, kUkTail);
    round_piece(m, -2.05f, 0.24f, 0.0f, 0.66f, kUkTail); // the tail cone
    round_piece(m, 0.0f, 0.66f, 1.1f, kR, kUkBody);      // the body, fattest towards the nose
    round_piece(m, 1.1f, kR, 1.8f, kR, kUkBody);
    round_piece(m, 1.25f, kR + 0.01f, 1.7f, kR + 0.01f, kUkBand);
    round_piece(m, 1.8f, kR, 2.3f, 0.68f, kUkBody); // the rounded nose, in three steps
    round_piece(m, 2.3f, 0.68f, 2.68f, 0.42f, kUkBody);
    round_piece(m, 2.68f, 0.42f, 3.0f, 0.14f, kUkNose);
    return m;
}

// The Japanese Navy's Type 97 No. 6 land bomb (60 kg): a plain cylinder with a short rounded cast
// nose and a long tail cone, four fins braced by one square set of struts. Grey, with a green band
// on the nose, a blue one round the body and green struts (design/bomb_effects.md).
std::vector<Block> jp_bomb() {
    std::vector<Block> m;
    constexpr float kR = 0.80f;
    constexpr float kFin = 1.05f;
    constexpr float kThick = 0.14f;
    plate(m, -kFin, kFin, -3.0f, -1.7f, -0.08f, 0.08f, kJpBody);
    plate(m, -0.08f, 0.08f, -3.0f, -1.7f, -kFin, kFin, kJpBody);
    plate(m, -kFin - kThick, -kFin, -2.8f, -2.4f, -kFin - kThick, kFin + kThick, kJpGreen);
    plate(m, kFin, kFin + kThick, -2.8f, -2.4f, -kFin - kThick, kFin + kThick, kJpGreen);
    plate(m, -kFin, kFin, -2.8f, -2.4f, kFin, kFin + kThick, kJpGreen);
    plate(m, -kFin, kFin, -2.8f, -2.4f, -kFin - kThick, -kFin, kJpGreen);
    round_piece(m, -2.9f, 0.16f, -0.6f, kR, kJpBody); // the long tail cone
    round_piece(m, -0.6f, kR, 2.0f, kR, kJpBody);     // the body
    round_piece(m, 0.3f, kR + 0.02f, 0.7f, kR + 0.02f, kJpBand);
    round_piece(m, 2.0f, kR, 2.5f, 0.64f, kJpGreen); // the short nose, in two steps
    round_piece(m, 2.5f, 0.64f, 3.0f, 0.16f, kJpBody);
    return m;
}

} // namespace

float bomb_px_at(float weight_lb, float px_100lb, float min_px, float scale) noexcept {
    const float by_weight = std::cbrt(std::max(1.0f, weight_lb) / 100.0f);
    return std::max(px_100lb * scale, min_px / by_weight);
}

std::vector<Block> bomb_model(Nation nation, float weight_lb, float px_100lb) {
    const float by_weight = std::cbrt(std::max(1.0f, weight_lb) / 100.0f);
    const float by_size = std::max(0.1f, px_100lb) / kBombPx;
    std::vector<Block> model;
    switch (nation) {
    case Nation::Germany:
        model = de_bomb();
        break;
    case Nation::UK:
        model = uk_bomb();
        break;
    case Nation::Japan:
        model = jp_bomb();
        break;
    default:
        model = us_bomb();
        break;
    }
    return scaled_model(std::move(model), by_weight * by_size);
}

Pose bomb_pose(float vx, float vy, float vz) noexcept {
    const float across = std::hypot(vx, vy);
    Pose p;
    if (across > 1e-3f) {
        p.heading_deg = wrap_heading(std::atan2(vx, vy) / kDegToRad);
    }
    p.pitch_deg = std::atan2(vz * kHeightPxPerU / kModelHeightPxPerU, across) / kDegToRad;
    return p;
}

BombPoseKey bomb_pose_key(const Pose& pose) noexcept {
    constexpr float kHeadingStep = 360.0f / static_cast<float>(kBombHeadings);
    BombPoseKey k;
    k.heading = static_cast<int>(std::lround(wrap_heading(pose.heading_deg) / kHeadingStep)) %
                kBombHeadings;
    k.pitch = std::clamp(static_cast<int>(std::lround(pose.pitch_deg / kBombPitchStepDeg)) +
                             (kBombPitches - 1) / 2,
                         0, kBombPitches - 1);
    return k;
}

Pose bomb_pose_of(const BombPoseKey& key) noexcept {
    Pose p;
    p.heading_deg = static_cast<float>(key.heading) * (360.0f / static_cast<float>(kBombHeadings));
    p.pitch_deg = static_cast<float>(key.pitch - (kBombPitches - 1) / 2) * kBombPitchStepDeg;
    return p;
}

float bomb_weight_lb(float blast_radius_u, float radius_100lb_u) noexcept {
    if (radius_100lb_u <= 0.0f || blast_radius_u <= 0.0f) {
        return 100.0f;
    }
    const float k = blast_radius_u / radius_100lb_u;
    return 100.0f * k * k * k;
}

int bomb_cell_px(const std::vector<Block>& model) noexcept {
    float reach = 0.0f;
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            reach = std::max(reach, std::sqrt(c.x * c.x + c.y * c.y + c.z * c.z));
        }
    }
    const int half = static_cast<int>(std::ceil(reach * 1.45f)) + 3;
    return half * 2;
}

} // namespace wof
