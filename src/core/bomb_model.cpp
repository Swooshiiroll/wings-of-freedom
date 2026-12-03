#include "core/bomb_model.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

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

} // namespace

std::vector<Block> bomb_model(Nation nation, float weight_lb, float px_100lb) {
    const float by_weight = std::cbrt(std::max(1.0f, weight_lb) / 100.0f);
    const float by_size = std::max(0.1f, px_100lb) / kBombPx;
    return scaled_model(nation == Nation::Germany ? de_bomb() : us_bomb(), by_weight * by_size);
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
