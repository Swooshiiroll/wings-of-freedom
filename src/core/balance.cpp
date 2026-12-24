#include "core/balance.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/world.hpp"

namespace wof {
namespace {

using F = EngineFamily;
using P = PlaneId;

float power_of_db(float db) noexcept {
    return std::pow(10.0f, 0.1f * db);
}
float db_of_power(float power) noexcept {
    return 10.0f * std::log10(std::max(power, 1e-12f));
}
// Smoothly from 0 at `from` to 1 at `to`.
float smooth(float x, float from, float to) noexcept {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Each family on the engine model over the Merlin, dB, with one engine and with two (which add up).
struct FamilyLevel {
    F family = F::Merlin;
    float one = 0.0f;
    float two = 2.9f;
};
constexpr std::array kModelLevels{
    FamilyLevel{F::Merlin, 0.0f, 2.9f},          FamilyLevel{F::Merlin2Stage, -0.5f, 2.45f},
    FamilyLevel{F::Db60x, -0.8f, 2.25f},         FamilyLevel{F::Bmw801, -0.5f, 2.5f},
    FamilyLevel{F::DoubleWasp, -0.75f, 2.25f},   FamilyLevel{F::DoubleWaspTurbo, -3.5f, -0.5f},
    FamilyLevel{F::Kotobuki, -0.6f, 2.4f},       FamilyLevel{F::Sakae, -0.05f, 3.0f},
    FamilyLevel{F::SakaeStacks, 0.15f, 3.1f},    FamilyLevel{F::Ha109, 0.05f, 3.1f},
    FamilyLevel{F::Homare, -0.1f, 2.9f},         FamilyLevel{F::Allison, -0.85f, 2.15f},
    FamilyLevel{F::AllisonTurbo, -2.05f, 0.75f}, FamilyLevel{F::Jumo, -0.95f, 2.05f},
    FamilyLevel{F::Jumo213, -1.45f, 1.55f},      FamilyLevel{F::Kestrel, -0.65f, 2.1f},
    FamilyLevel{F::BmwVI, -0.75f, 2.55f},        FamilyLevel{F::Sabre, -1.6f, 1.4f},
};

// Each family's recipe the same (a twin's pair is made as loud as one: kTwinGain), and how much its
// own loudness falls at half throttle and at idle. Those on the model play theirs only if their
// spec is broken or missing.
struct RecipeLevel {
    F family;
    float one;
    float two;
    float half;
    float idle;
};
constexpr std::array kRecipeLevels{
    RecipeLevel{F::Merlin, 3.3f, 3.25f, -0.3f, -2.6f},
    RecipeLevel{F::Merlin2Stage, 3.55f, 3.45f, -0.4f, -2.4f},
    RecipeLevel{F::Db60x, 3.2f, 3.15f, -0.4f, -3.1f},
    RecipeLevel{F::Bmw801, 2.95f, 2.95f, -0.6f, -3.7f},
    RecipeLevel{F::DoubleWasp, 3.5f, 3.5f, -0.5f, -4.0f},
    RecipeLevel{F::DoubleWaspTurbo, 3.45f, 3.45f, -0.6f, -3.6f},
    RecipeLevel{F::Kotobuki, 3.1f, 3.1f, -0.6f, -4.8f},
    RecipeLevel{F::Sakae, 3.6f, 3.7f, -0.3f, -2.9f},
    RecipeLevel{F::SakaeStacks, 3.1f, 3.15f, -0.4f, -2.9f},
    RecipeLevel{F::Ha109, 2.95f, 2.95f, -0.4f, -3.3f},
    RecipeLevel{F::Homare, 3.4f, 3.4f, -0.4f, -3.1f},
    RecipeLevel{F::Kestrel, 3.0f, 3.05f, -0.2f, -2.7f},
    RecipeLevel{F::Mercury, 3.1f, 3.15f, -0.5f, -4.4f},
    RecipeLevel{F::Hercules, 3.25f, 3.25f, -0.3f, -2.7f},
    RecipeLevel{F::Sabre, 3.35f, 3.35f, -0.1f, -1.9f},
    RecipeLevel{F::BmwVI, 2.6f, 2.6f, -0.6f, -4.2f},
    RecipeLevel{F::Jumo, 3.25f, 3.25f, -0.3f, -2.7f},
    RecipeLevel{F::Jumo213, 3.3f, 3.3f, -0.4f, -2.2f},
    RecipeLevel{F::Allison, 3.5f, 3.5f, -0.3f, -2.9f},
    RecipeLevel{F::AllisonTurbo, 3.2f, 3.2f, -0.4f, -3.1f},
    RecipeLevel{F::Wasp, 3.0f, 3.0f, -0.9f, -4.8f},
    RecipeLevel{F::TwinWasp, 3.6f, 3.6f, -0.3f, -2.7f},
    RecipeLevel{F::Cyclone, 2.95f, 2.8f, -1.1f, -5.2f},
    RecipeLevel{F::Jet, 3.05f, 3.05f, -2.3f, -4.8f},
};
static_assert(kRecipeLevels.size() == static_cast<std::size_t>(kEngineFamilies),
              "every family's recipe has its loudness");
// Flame-damping shrouds over the exhausts (the Mosquito's) take this off, dB.
constexpr float kShroudDb = -3.15f;

// A family's row; the first one's (the Merlin's) for a family without: on the model, one with only
// a custom spec.
template <typename Rows> const auto& row_of(const Rows& rows, F f) noexcept {
    const auto it =
        std::find_if(rows.begin(), rows.end(), [f](const auto& l) { return l.family == f; });
    return it != rows.end() ? *it : rows.front();
}

// The engine model's loudness under full throttle's, dB, a tenth of the throttle at a time from
// idle: the Merlin's, and within 2 dB every family's.
constexpr std::array<float, 11> kFall{-26.0f, -19.4f, -15.2f, -11.9f, -9.1f, -6.8f,
                                      -4.9f,  -3.2f,  -1.8f,  -0.9f,  0.0f};

// How loud one engine's propeller is by itself, as a power (1: the Merlin's whole sound standing
// still): the model's own sum of its harmonics (core/engine_model.cpp, build_prop), each K-weighted
// for its pitch. One number, kPropDb, sets it against the engines: measured, it's within 0.1 dB rms
// of the model on every engine row, from standing still to the dive limit.
constexpr float kPropDb = -20.1f;
constexpr float kLoudestTips = 0.97f / 0.8f; // (the model's own ceiling: no louder past it)
float prop_power(const EngineSound& e, float share, float throttle, float mach) noexcept {
    if (e.blades <= 0 || mach <= 0.0f) {
        return 0.0f;
    }
    const float x = 0.8f * std::min(mach, kLoudestTips);
    const float s = std::sqrt(1.0f - x * x);
    const float rho = x * std::exp(s) / (1.0f + s);
    const auto blades = static_cast<float>(e.blades);
    const float pass_hz = std::max(0.0f, share) * static_cast<float>(blade_pass_mhz(e)) / 1000.0f;
    const float each = std::pow(rho, 2.0f * blades);
    float power = 1.0f;
    float sum = 0.0f;
    for (int m = 1; m <= kPropHarmonics; ++m) {
        power *= each;
        const auto n = static_cast<float>(m);
        const float low = 38.0f / std::max(1.0f, n * pass_hz);    // the high-pass's corner
        const float high = 1500.0f / std::max(1.0f, n * pass_hz); // the shelf's, up to 4 dB
        const float heard =
            (1.0f + 1.512f / (1.0f + high * high * high)) / (1.0f + low * low * low * low);
        sum += n * blades / s * power * heard;
    }
    const float torque = 0.2f + 0.8f * std::clamp(throttle, 0.0f, 1.0f); // (the model's)
    return power_of_db(kPropDb) * sum * torque * torque;
}
// An engine's whole sound on the model, as a power: its family's, standing still at full throttle,
// with its propeller's as it flies in place of its propeller's there.
float model_power(const EngineSound& e, float share, float throttle, float mach) noexcept {
    const auto engines = static_cast<float>(std::clamp(e.engines, 1, 2));
    const float still = power_of_db(engine_over_db(e)) -
                        engines * prop_power(e, 1.0f, 1.0f, tip_mach(e, 1.0f, 0.0f));
    return std::max(still, 1e-3f) * power_of_db(throttle_fall_db(throttle)) +
           engines * prop_power(e, share, throttle, mach);
}

// Every fighter's fixed guns at every GUNS step (GunLevel), the same fit the same numbers.
// Measured: 3 s of each through its voice, over six starts of its barrels. The sheet prints these
// rows as it measures them, for a new plane or a changed gun.
constexpr std::array kGuns{
    GunLevel{P::P26A, 0, 133, -4.5f, -1.6f, -4.7f},
    GunLevel{P::P26A, 1, 235, -3.7f, -1.4f, -4.2f},
    GunLevel{P::He51B, 0, 107, -4.7f, -2.8f, -4.3f},
    GunLevel{P::He51B, 1, 160, -3.5f, -1.6f, -3.1f},
    GunLevel{P::P12E, 0, 133, -4.5f, -1.6f, -4.7f},
    GunLevel{P::P12E, 1, 235, -3.7f, -1.4f, -4.2f},
    GunLevel{P::Ar65E, 0, 107, -4.7f, -2.8f, -4.3f},
    GunLevel{P::Ar65E, 1, 160, -3.5f, -1.6f, -3.1f},
    GunLevel{P::P36A, 0, 235, -3.7f, -1.4f, -4.2f},
    GunLevel{P::P36A, 1, 368, -2.1f, -0.6f, -2.3f},
    GunLevel{P::P36A, 2, 501, -0.9f, 0.0f, -1.0f},
    GunLevel{P::P36A, 3, 603, -0.8f, 0.0f, -0.9f},
    GunLevel{P::P36A, 4, 856, -2.0f, -0.6f, -1.8f},
    GunLevel{P::Bf109B, 0, 107, -4.7f, -2.8f, -4.3f},
    GunLevel{P::Bf109B, 1, 160, -3.5f, -1.6f, -3.1f},
    GunLevel{P::Bf109B, 2, 213, -2.5f, -1.6f, -2.3f},
    GunLevel{P::Bf109B, 3, 267, -1.6f, -0.3f, -1.1f},
    GunLevel{P::F22A, 0, 5510, 1.3f, 1.3f, 2.4f},
    GunLevel{P::Fury1, 0, 88, -4.8f, -2.6f, -4.9f},
    GunLevel{P::Fury1, 1, 188, -2.4f, -1.3f, -2.4f},
    GunLevel{P::Gauntlet2, 0, 88, -4.8f, -2.6f, -4.9f},
    GunLevel{P::Gauntlet2, 1, 253, -1.2f, -0.3f, -1.3f},
    GunLevel{P::Gladiator1, 0, 171, -2.3f, -1.2f, -2.6f},
    GunLevel{P::Gladiator1, 1, 192, -2.2f, -1.0f, -2.4f},
    GunLevel{P::Gladiator1, 2, 215, -2.2f, -1.4f, -2.2f},
    GunLevel{P::Gladiator1, 3, 330, -0.9f, -0.2f, -0.9f},
    GunLevel{P::Hurricane1, 0, 460, 0.0f, 0.0f, 0.0f},
    GunLevel{P::Hurricane1, 1, 2180, -1.6f, -1.4f, -0.3f},
    GunLevel{P::Spitfire1, 0, 460, 0.0f, 0.0f, 0.0f},
    GunLevel{P::Spitfire1, 1, 1090, -2.9f, -2.9f, -1.6f},
    GunLevel{P::Spitfire1, 2, 1320, -0.7f, -0.8f, 0.0f},
    GunLevel{P::Bf109E3, 0, 524, -2.5f, -1.4f, -1.9f},
    GunLevel{P::Bf109E3, 1, 733, -2.0f, -0.7f, -1.5f},
    GunLevel{P::Bf109F4, 0, 429, -2.2f, -0.5f, -1.8f},
    GunLevel{P::Bf109F4, 1, 1073, -0.8f, 0.1f, -0.3f},
    GunLevel{P::Fw190A3, 0, 1168, -0.6f, 0.8f, 0.1f},
    GunLevel{P::Fw190A3, 1, 1395, -0.2f, 0.9f, 0.5f},
    GunLevel{P::Fw190A3, 2, 2039, 0.3f, 1.1f, 1.1f},
    GunLevel{P::Bf110C, 0, 682, -0.6f, 1.2f, -0.3f},
    GunLevel{P::Bf110C, 1, 1252, -0.3f, 1.2f, 0.3f},
    GunLevel{P::Bf110C, 2, 900, -0.2f, 1.5f, 0.3f},
    GunLevel{P::Bf110C, 3, 1326, 0.2f, 1.7f, 0.8f},
    GunLevel{P::Bf110C, 4, 833, -0.9f, 0.8f, -0.5f},
    GunLevel{P::Bf110C, 5, 1338, -0.9f, 0.3f, -0.1f},
    GunLevel{P::Ju87D, 0, 128, -3.8f, -4.3f, -3.4f},
    GunLevel{P::Ju87D, 1, 1028, 1.5f, 2.1f, 2.0f},
    GunLevel{P::Ju87D, 2, 644, -2.5f, -2.3f, -2.0f},
    GunLevel{P::Ju87D, 3, 1155, -4.3f, -4.3f, -3.0f},
    GunLevel{P::P40B, 0, 656, -0.6f, 0.0f, -0.5f},
    GunLevel{P::P40B, 1, 1232, -0.5f, 0.1f, -0.3f},
    GunLevel{P::P40E, 0, 1344, -0.3f, -0.1f, -0.3f},
    GunLevel{P::F4F4, 0, 1344, -0.3f, -0.1f, -0.3f},
    GunLevel{P::F4F4, 1, 896, -1.1f, -0.9f, -1.3f},
    GunLevel{P::P38F, 0, 1485, -0.3f, 1.2f, -0.1f},
    GunLevel{P::P38F, 1, 2018, -0.1f, 1.3f, 0.4f},
    GunLevel{P::Beaufighter1, 0, 2525, 0.3f, 0.7f, 1.3f},
    GunLevel{P::Beaufighter1, 1, 2525, 0.3f, 0.7f, 1.3f},
    GunLevel{P::Hurricane2c, 0, 2180, -1.6f, -1.4f, -0.3f},
    GunLevel{P::Hurricane2c, 1, 690, 1.1f, 1.5f, 1.0f},
    GunLevel{P::Hurricane2c, 2, 852, -2.4f, -2.8f, -1.2f},
    GunLevel{P::Spitfire5b, 0, 1320, -0.7f, -0.8f, 0.0f},
    GunLevel{P::Spitfire5b, 1, 1320, -0.7f, -0.8f, 0.0f},
    GunLevel{P::Spitfire5b, 2, 2180, -1.6f, -1.4f, -0.3f},
    GunLevel{P::Bf109G6, 0, 562, -1.5f, 0.4f, -1.7f},
    GunLevel{P::Bf109G6, 1, 1206, -0.4f, 0.9f, -0.2f},
    GunLevel{P::Bf109G6, 2, 696, -1.4f, 0.1f, -1.5f},
    GunLevel{P::Bf109G6, 3, 1474, -0.4f, 0.9f, 0.1f},
    GunLevel{P::Bf109G6, 4, 1608, -0.6f, 0.5f, 0.1f},
    GunLevel{P::Fw190A8, 0, 1528, 0.1f, 1.4f, 0.6f},
    GunLevel{P::Fw190A8, 1, 2172, 0.5f, 1.5f, 1.2f},
    GunLevel{P::Fw190A8, 2, 1796, 0.0f, 1.4f, 0.7f},
    GunLevel{P::Fw190F8, 0, 884, -0.9f, 0.8f, -0.8f},
    GunLevel{P::Fw190F8, 1, 2172, 0.5f, 1.5f, 1.2f},
    GunLevel{P::Fw190D9, 0, 884, -0.9f, 0.8f, -0.8f},
    GunLevel{P::Fw190D9, 1, 1556, -0.6f, 0.3f, 0.0f},
    GunLevel{P::Fw190D9, 2, 966, -1.6f, 0.0f, -1.1f},
    GunLevel{P::Typhoon1b, 0, 2180, -1.6f, -1.4f, -0.3f},
    GunLevel{P::Typhoon1b, 1, 690, 1.1f, 1.5f, 1.0f},
    GunLevel{P::Spitfire9, 0, 1320, -0.7f, -0.8f, 0.0f},
    GunLevel{P::Spitfire9, 1, 1538, -1.1f, -1.0f, -0.5f},
    GunLevel{P::Mosquito6, 0, 2410, 0.0f, 1.1f, 0.9f},
    GunLevel{P::Mosquito6, 1, 2410, 0.0f, 1.1f, 0.9f},
    GunLevel{P::Mosquito6, 2, 1273, -1.4f, 0.4f, -0.7f},
    GunLevel{P::Tempest5, 0, 2180, -1.6f, -1.4f, -0.3f},
    GunLevel{P::Tempest5, 1, 2295, -0.9f, -0.7f, 0.0f},
    GunLevel{P::P47D, 0, 1792, 0.2f, 0.5f, 0.6f},
    GunLevel{P::F6F3, 0, 1344, -0.3f, -0.1f, -0.3f},
    GunLevel{P::F6F3, 1, 2132, -1.3f, -1.2f, 0.1f},
    GunLevel{P::F6F3, 2, 1962, -0.1f, 0.0f, 0.5f},
    GunLevel{P::P51B, 0, 896, -1.5f, -1.3f, -1.6f},
    GunLevel{P::P51B, 1, 2132, -1.4f, -1.3f, -0.2f},
    GunLevel{P::F4U1D, 0, 1344, -0.3f, -0.1f, -0.3f},
    GunLevel{P::F4U1D, 1, 2132, -1.4f, -1.3f, -0.2f},
    GunLevel{P::P51D, 0, 1344, -0.3f, 0.0f, -0.1f},
    GunLevel{P::P51D, 1, 896, -1.5f, -1.3f, -1.6f},
    GunLevel{P::A2N3, 0, 88, -4.8f, -2.6f, -4.9f},
    GunLevel{P::A2N3, 1, 176, -2.7f, -1.6f, -2.5f},
    GunLevel{P::Ki10, 0, 96, -5.0f, -2.9f, -4.9f},
    GunLevel{P::Ki10, 1, 193, -2.9f, -1.9f, -2.6f},
    GunLevel{P::A5M4, 0, 88, -4.8f, -2.6f, -4.9f},
    GunLevel{P::A5M4, 1, 176, -2.7f, -1.6f, -2.5f},
    GunLevel{P::A5M4, 2, 506, -2.5f, -1.1f, -2.3f},
    GunLevel{P::Ki27b, 0, 96, -5.0f, -2.9f, -4.9f},
    GunLevel{P::Ki27b, 1, 161, -4.1f, -1.8f, -4.1f},
    GunLevel{P::A6M2, 0, 506, -2.5f, -1.1f, -2.3f},
    GunLevel{P::A6M2, 1, 506, -2.5f, -1.1f, -2.3f},
    GunLevel{P::Ki43, 0, 161, -4.1f, -1.8f, -4.1f},
    GunLevel{P::Ki43, 1, 225, -3.9f, -1.8f, -3.5f},
    GunLevel{P::Ki43, 2, 457, -3.8f, -2.2f, -3.2f},
    GunLevel{P::Ki44, 0, 396, -1.9f, -0.9f, -1.8f},
    GunLevel{P::Ki44, 1, 525, -1.5f, -0.3f, -1.3f},
    GunLevel{P::Ki45, 0, 611, -2.7f, -0.6f, -2.2f},
    GunLevel{P::Ki45, 1, 924, -2.2f, -0.3f, -1.6f},
    GunLevel{P::Ki61, 0, 525, -1.5f, -0.3f, -1.3f},
    GunLevel{P::Ki61, 1, 869, -1.2f, -0.2f, -0.7f},
    GunLevel{P::A6M5, 0, 664, -2.5f, -1.2f, -1.9f},
    GunLevel{P::A6M5, 1, 688, -2.4f, -1.1f, -1.9f},
    GunLevel{P::A6M5, 2, 800, -2.1f, -0.5f, -1.5f},
    GunLevel{P::A6M5, 3, 1016, -1.6f, -1.6f, -1.0f},
    GunLevel{P::Ki84, 0, 838, -1.4f, -0.4f, -1.1f},
    GunLevel{P::Ki84, 1, 1070, -1.5f, -1.0f, -0.9f},
    GunLevel{P::N1K2, 0, 1200, -3.0f, -2.8f, -2.1f},
    GunLevel{P::N1K2, 1, 1512, -0.7f, 0.2f, 0.0f},
};

} // namespace

float gain_of_db(float db) noexcept {
    return std::pow(10.0f, 0.05f * db);
}

// ---- Engines ----

float engine_over_db(const EngineSound& e) noexcept {
    const FamilyLevel& l = row_of(kModelLevels, e.family);
    return (e.engines > 1 ? l.two : l.one) + (e.shroud ? kShroudDb : 0.0f);
}

float recipe_over_db(const EngineSound& e) noexcept {
    const RecipeLevel& l = row_of(kRecipeLevels, e.family);
    return e.engines > 1 ? l.two : l.one;
}

float throttle_fall_db(float throttle) noexcept {
    const float at = std::clamp(throttle, 0.0f, 1.0f) * static_cast<float>(kFall.size() - 1);
    const auto i = std::min(static_cast<std::size_t>(at), kFall.size() - 2);
    return kFall[i] + (kFall[i + 1] - kFall[i]) * (at - static_cast<float>(i));
}

std::int32_t recipe_level(EngineFamily f, float throttle) noexcept {
    const RecipeLevel& l = row_of(kRecipeLevels, f);
    const float closed = 1.0f - std::clamp(throttle, 0.0f, 1.0f);
    float own = 0.0f; // its own fall: through its half's and its idle's, dB
    if (l.idle < 0.0f && l.half < 0.0f && closed > 0.0f) {
        own = l.idle * std::pow(closed, std::log2(l.idle / l.half));
    }
    const float gain = gain_of_db(std::min(0.0f, throttle_fall_db(throttle) - own));
    return static_cast<std::int32_t>(std::lround(gain * static_cast<float>(kUnity)));
}

float tip_mach(const EngineSound& e, float share, float airspeed_m_s) noexcept {
    if (e.blades <= 0 || e.prop_mm <= 0) {
        return 0.0f;
    }
    constexpr float kSoundMs = 340.0f; // (the model's: kSoundMmS)
    const float turning = std::numbers::pi_v<float> * static_cast<float>(e.prop_mm) / 1000.0f *
                          std::max(0.0f, share) * static_cast<float>(e.rpm) *
                          static_cast<float>(e.reduction) / 10'000.0f / 60.0f;
    return std::hypot(turning, airspeed_m_s) / kSoundMs;
}

float dive_room(float mach) noexcept {
    constexpr float kMostDb = 3.6f; // (0.7 dB more than the loudest of them needs)
    return gain_of_db(kMostDb *
                      std::clamp((mach - kRoomFrom) / (kLoudestTips - kRoomFrom), 0.0f, 1.0f));
}

EngineBalance recipe_balance(const EngineSound& e, float throttle) noexcept {
    return {gain_of_db(-recipe_over_db(e)), throttle_fall_db(throttle)};
}

EngineBalance model_balance(const EngineSound& e, float throttle, float share, float airspeed_m_s,
                            float top_m_s) noexcept {
    const float mach = tip_mach(e, share, airspeed_m_s);
    const float level = -db_of_power(model_power(e, 1.0f, 1.0f, tip_mach(e, 1.0f, top_m_s))) *
                        (1.0f - smooth(mach, 1.05f, 1.2f));
    return {gain_of_db(level), db_of_power(model_power(e, share, throttle, mach)) + level};
}

// ---- Guns ----

std::span<const GunLevel> gun_levels() noexcept {
    return kGuns;
}

const GunLevel* gun_level(PlaneId plane, int step) noexcept {
    const auto it = std::find_if(kGuns.begin(), kGuns.end(), [plane, step](const GunLevel& g) {
        return g.plane == plane && g.step == step;
    });
    return it != kGuns.end() ? &*it : nullptr;
}

const GunLevel* body_guns(const Body& b, const Rules& rules) noexcept {
    const auto type = static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1));
    int step = 0;
    if (b.fit >= 0) {
        const auto at = static_cast<std::size_t>(b.fit);
        if (at < rules.fits.size() && rules.fits[at].type == type) {
            step = rules.fits[at].outfit.at(FitPart::Guns);
        }
    }
    const GunLevel* g = gun_level(type, step);
    return g != nullptr ? g : gun_level(type, 0);
}

float gun_target_db(const GunLevel& g, const SoundParams& p) noexcept {
    constexpr auto kLighter = [](const GunLevel& a, const GunLevel& b) {
        return a.power_kw < b.power_kw;
    };
    constexpr int kLightest = std::min_element(kGuns.begin(), kGuns.end(), kLighter)->power_kw;
    constexpr int kHeaviest = std::max_element(kGuns.begin(), kGuns.end(), kLighter)->power_kw;
    constexpr int kBrownings = 460; // the Hurricane I's
    static_assert(kLightest > 0 && kHeaviest > kLightest);
    const float over =
        std::log(static_cast<float>(std::max(1, g.power_kw)) / static_cast<float>(kBrownings));
    const float all = std::log(static_cast<float>(kHeaviest) / static_cast<float>(kLightest));
    return std::max(0.0f, p.gun_range_db) * over / all;
}

float gun_trim(const GunLevel* g, GunHeard how, const SoundParams& p) noexcept {
    if (g == nullptr) {
        return 1.0f;
    }
    const float now = how == GunHeard::Close     ? g->close
                      : how == GunHeard::Cockpit ? g->cockpit
                                                 : g->outside;
    return std::clamp(gain_of_db(gun_target_db(*g, p) - now), 0.25f, 2.5f);
}

// ---- A crowd's ceiling ----

namespace {

// No more than this is taken off anyone (12 dB), so a far one is softer in a crowd but never gone.
constexpr float kMostGiven = 1.0f / 16.0f;
// What one of `power` keeps of it: the louder the more.
float kept(float power, float k) noexcept {
    return std::max(kMostGiven, power * power / (power * power + k));
}

// The k that holds those sounding, and `also`, under the ceiling; 0 if they are already.
float crowd_k(std::span<const CrowdOne> crowd, const CrowdOne* also, float over_db) noexcept {
    const auto sounds = [also](const CrowdOne& c) { return !c.silent || &c == also; };
    float all = 0.0f;
    float out = 0.0f; // of those that stand out
    for (const CrowdOne& c : crowd) {
        all += sounds(c) ? c.power : 0.0f;
        out += sounds(c) && c.stands_out ? c.power : 0.0f;
    }
    const float rest = all - out;
    if (all <= 1.0f || rest <= 0.0f) {
        return 0.0f;
    }
    // Past one plane's worth the whole bends towards the ceiling, smoothly.
    const float room = power_of_db(std::max(0.0f, over_db)) - 1.0f;
    const float past = all - 1.0f;
    const float whole = 1.0f + (room > 0.0f ? past * room / (past + room) : 0.0f);
    // What's left for the rest under those that stand out, but never quite nothing.
    const float left = std::max(whole - out, 0.1f * rest * whole / all);
    // The one k that makes it `left` in all, found by halving.
    float lo = -30.0f; // log2 of k
    float hi = 30.0f;
    for (int i = 0; i < 40; ++i) {
        const float k = std::exp2(0.5f * (lo + hi));
        float sum = 0.0f;
        for (const CrowdOne& c : crowd) {
            sum += sounds(c) && !c.stands_out ? c.power * kept(c.power, k) : 0.0f;
        }
        (sum > left ? lo : hi) = 0.5f * (lo + hi);
    }
    return std::exp2(hi);
}

} // namespace

void crowd_ceiling(std::span<CrowdOne> crowd, float over_db) noexcept {
    for (CrowdOne& c : crowd) {
        c.power = std::max(0.0f, c.power);
    }
    const float together = crowd_k(crowd, nullptr, over_db);
    for (CrowdOne& c : crowd) {
        c.gain = 1.0f;
        if (c.stands_out || c.power <= 0.0f) {
            continue;
        }
        const float k = c.silent ? crowd_k(crowd, &c, over_db) : together;
        c.gain = k > 0.0f ? std::sqrt(kept(c.power, k)) : 1.0f;
    }
}

float outside_engine_gain(HearMode mode, bool from_cockpit, const SoundParams& p) noexcept {
    return own_engine_gain(from_cockpit ? mode : HearMode::Arcade, p);
}

float glide_db(float now_db, float to_db, std::uint32_t ticks, float up_ticks) noexcept {
    const float over = to_db > now_db ? std::max(1.0f, up_ticks) : kGlideTicks;
    const float left = std::exp(-static_cast<float>(std::min<std::uint32_t>(ticks, 6'000)) / over);
    return to_db + (now_db - to_db) * left;
}

} // namespace wof
