#include "core/crash_sound.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "core/hit_sound.hpp"
#include "core/world.hpp"
#include "core/wreck_site.hpp"

namespace wof {
namespace {

// Loaded, to the nearest 10 kg: each plane's own figure in design/planes/, or as
// design/sound_blasts.md, The planes' weights, has it.
constexpr std::array<PlaneWeight, kPlaneTypes> kWeights{{
    {PlaneId::P26A, 1'340},       {PlaneId::He51B, 1'900},        {PlaneId::B10B, 6'670},
    {PlaneId::He111B2, 10'000},   {PlaneId::P12E, 1'230},         {PlaneId::Ar65E, 1'930},
    {PlaneId::P36A, 2'480},       {PlaneId::Bf109B, 2'120},       {PlaneId::B6A, 6'060},
    {PlaneId::Do23G, 8'750},      {PlaneId::F22A, 29'410},        {PlaneId::XWing, 10'000},
    {PlaneId::Fury1, 1'580},      {PlaneId::Gauntlet2, 1'800},    {PlaneId::Gladiator1, 2'080},
    {PlaneId::Hurricane1, 2'920}, {PlaneId::Spitfire1, 2'740},    {PlaneId::Heyford, 7'670},
    {PlaneId::Blenheim1, 5'560},  {PlaneId::Bf109E3, 2'610},      {PlaneId::Bf109F4, 2'890},
    {PlaneId::Fw190A3, 3'850},    {PlaneId::Bf110C, 6'030},       {PlaneId::Ju87D, 5'720},
    {PlaneId::P40B, 3'320},       {PlaneId::P40E, 3'670},         {PlaneId::F4F4, 3'620},
    {PlaneId::P38F, 7'210},       {PlaneId::Beaufighter1, 9'050}, {PlaneId::Hurricane2c, 3'480},
    {PlaneId::Spitfire5b, 2'960}, {PlaneId::Bf109G6, 3'200},      {PlaneId::Fw190A8, 4'400},
    {PlaneId::Fw190F8, 4'870},    {PlaneId::Fw190D9, 4'300},      {PlaneId::Typhoon1b, 5'020},
    {PlaneId::Spitfire9, 3'380},  {PlaneId::Mosquito6, 9'480},    {PlaneId::Tempest5, 5'170},
    {PlaneId::P47D, 6'120},       {PlaneId::F6F3, 5'550},         {PlaneId::P51B, 4'080},
    {PlaneId::F4U1D, 5'520},      {PlaneId::P51D, 4'580},         {PlaneId::A2N3, 1'500},
    {PlaneId::Ki10, 1'740},       {PlaneId::A5M4, 1'670},         {PlaneId::Ki27b, 1'550},
    {PlaneId::A6M2, 2'420},       {PlaneId::Ki43, 2'050},         {PlaneId::Ki44, 2'760},
    {PlaneId::Ki45, 5'280},       {PlaneId::Ki61, 3'130},         {PlaneId::A6M5, 2'730},
    {PlaneId::Ki84, 3'760},       {PlaneId::N1K2, 4'200},
}};

CrashStuff stuff_of(HitSurface s) noexcept {
    return s == HitSurface::Fabric ? CrashStuff::Fabric
           : s == HitSurface::Wood ? CrashStuff::Wood
                                   : CrashStuff::Metal;
}

PlaneId type_of(const Body& b) noexcept {
    return static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1));
}

} // namespace

std::span<const PlaneWeight> plane_weights() noexcept {
    return kWeights;
}

CrashPlane crash_plane(PlaneId plane) noexcept {
    CrashPlane p;
    const auto it = std::find_if(kWeights.begin(), kWeights.end(),
                                 [plane](const PlaneWeight& w) { return w.plane == plane; });
    if (it != kWeights.end()) {
        p.mass_kg = it->kg;
    }
    if (const Construction* c = construction_of(plane)) {
        p.body = stuff_of(c->fuselage);
        p.wings = stuff_of(c->wings);
    }
    return p;
}

CrashKind ground_crash(const Body& before, const Body& after, float steep_deg,
                       float shallow_deg) noexcept {
    const CrashSite site = crash_site(before, after, 0, steep_deg, shallow_deg);
    CrashKind k;
    k.look = site.look == WreckLook::Steep    ? CrashLook::Steep
             : site.look == WreckLook::Middle ? CrashLook::Middle
                                              : CrashLook::Shallow;
    k.angle_mdeg =
        static_cast<std::int32_t>(std::lround(std::clamp(site.angle_deg, 0.0f, 90.0f) * 1000.0f));
    k.plane = crash_plane(type_of(after));
    return k;
}

namespace {

// Whether a collision that breaks a plane could have left it so (core/world.cpp, break_part): it's
// going down, or an engine has stopped for good.
bool broken(const Body& b) noexcept {
    const Damage& d = b.damage;
    return b.outcome != Outcome::Flying || d.going_down || d.engine <= 0.0f ||
           (d.engines > 1 && d.engine2 <= 0.0f);
}

} // namespace

Colliders colliders_of(const Event& e, std::span<const Body> bodies, const CollisionReach& reach,
                       const OwnPath& path) noexcept {
    const auto there = [&bodies](int i) {
        return i >= 0 && static_cast<std::size_t>(i) < bodies.size() ? i : -1;
    };
    if (e.who >= 0) {
        return {there(e.who), there(e.by)};
    }
    Colliders c{there(e.by), -1};
    if (c.one < 0) {
        return c;
    }
    // Where body `i` was as near a point as it has been: your plane by its path, any other as it
    // is.
    const auto on_path = [&path](int i) { return i == path.body && !path.spots.empty(); };
    const auto off_u = [](const PathSpot& p, float x, float y, float z) {
        return std::hypot(p.x - x, p.y - y,
                          (p.z - z) * 20.0f); // (a u of height is about 20 across)
    };
    const auto place = [&](int i, float x, float y, float z) {
        const Body& b = bodies[static_cast<std::size_t>(i)];
        if (!on_path(i)) {
            return PathSpot{b.x, b.y, b.z};
        }
        return *std::min_element(path.spots.begin(), path.spots.end(),
                                 [&](const PathSpot& p, const PathSpot& q) {
                                     return off_u(p, x, y, z) < off_u(q, x, y, z);
                                 });
    };
    const Body& a = bodies[static_cast<std::size_t>(c.one)];
    const PathSpot was = place(c.one, e.x, e.y, e.z);
    float nearest = 0.0f;
    for (std::size_t n = 0; n < bodies.size(); ++n) {
        const auto i = static_cast<int>(n);
        const Body& b = bodies[n];
        // (your own may be down already, seen flying into it)
        if (i == c.one || (on_path(i) ? !broken(b) : b.outcome != Outcome::Flying)) {
            continue;
        }
        const PathSpot spot = place(i, 2.0f * e.x - was.x, 2.0f * e.y - was.y, 2.0f * e.z - was.z);
        const float size = plane_type(type_of(a)).size + plane_type(type_of(b)).size;
        const auto was_there = [&](int body, const PathSpot& p) {
            // (in a dive it drops a u of height or so a tick)
            const auto slack =
                static_cast<float>(on_path(body) ? kPathSlackTicks : kCollisionSlackTicks);
            const float flown = std::abs(bodies[static_cast<std::size_t>(body)].speed_u_s) * slack /
                                static_cast<float>(kTicksPerSecond);
            return std::hypot(p.x - e.x, p.y - e.y) <= reach.radius_u * size * 0.5f + flown &&
                   std::abs(p.z - e.z) <= reach.height_u * 0.5f + slack;
        };
        if (!was_there(c.one, was) || !was_there(i, spot)) {
            continue;
        }
        const float off = off_u(spot, 2.0f * e.x - was.x, 2.0f * e.y - was.y, 2.0f * e.z - was.z);
        if (c.other < 0 || off < nearest) {
            c.other = i;
            nearest = off;
        }
    }
    return c;
}

CrashKind collision_crash(const Colliders& c, std::span<const Body> bodies) noexcept {
    CrashKind k;
    k.look = CrashLook::Collision;
    k.angle_mdeg = 0;
    const int one = c.one >= 0 ? c.one : c.other;
    const int other = c.other >= 0 ? c.other : c.one;
    if (one >= 0) {
        k.plane = crash_plane(type_of(bodies[static_cast<std::size_t>(one)]));
        k.other = crash_plane(type_of(bodies[static_cast<std::size_t>(other)]));
    }
    return k;
}

} // namespace wof
