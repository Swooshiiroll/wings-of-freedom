#include "core/wound_flight.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/damage.hpp"
#include "core/iso.hpp"
#include "core/planes.hpp"
#include "core/view_xf.hpp"
#include "core/weapons.hpp"

namespace wof {
namespace {

constexpr float kHeight = 100.0f; // u: 5,000 ft
constexpr float kDive = -45.0f;
constexpr float kFallS = 5.0f;     // from the last wound to the ground
constexpr float kEvery = 6.0f;     // s: the other comes past
constexpr float kPassAt = 3.4f;    // s: the first time, in the middle of the shock
constexpr float kAside = 60.0f;    // u
constexpr float kFiresFrom = 0.9f; // s before it's by you

} // namespace

const char* wound_scene_word(WoundScene s) noexcept {
    switch (s) {
    case WoundScene::First:
        return "FIRST WOUND";
    case WoundScene::Second:
        return "SECOND WOUND";
    case WoundScene::AfterOne:
        return "AFTER ONE WOUND";
    case WoundScene::AfterTwo:
        return "AFTER TWO WOUNDS";
    case WoundScene::OnYou:
        return "WOUNDED, UNDER FIRE";
    case WoundScene::Fatal:
        return "THE LAST WOUND";
    case WoundScene::Unhurt:
        return "UNHURT";
    case WoundScene::Busy:
        return "WOUNDED IN THE THICK OF IT";
    }
    return "";
}

WoundFlight::WoundFlight(const Rules& rules, WoundScene scene) : rules_(rules), scene_(scene) {
    const auto plane = [&](PlaneId type) {
        Body b;
        b.type = static_cast<std::uint8_t>(type);
        b.z = kHeight;
        b.heading_deg = 90.0f; // along +x
        b.throttle = 1.0f;
        repair(b, plane_of(rules_, b).damage);
        b.speed_u_s = 0.85f * plane_of(rules_, b).flight.max_level_u_s;
        return b;
    };
    Body you = plane(PlaneId::Hurricane1);
    you.damage.wounds = scene == WoundScene::Second || scene == WoundScene::AfterOne  ? 1
                        : scene == WoundScene::AfterTwo || scene == WoundScene::Fatal ? 2
                                                                                      : 0;
    world_.bodies.push_back(you);
    if (scene == WoundScene::Busy) {
        for (int k = 0; k < 8; ++k) {
            Body b = plane(k % 3 == 0   ? PlaneId::Fw190A8
                           : k % 3 == 1 ? PlaneId::Bf109E3
                                        : PlaneId::P40E);
            b.x = 160.0f * std::cos(static_cast<float>(k));
            b.y = (k % 2 == 0 ? 1.0f : -1.0f) * (50.0f + 25.0f * static_cast<float>(k));
            b.speed_u_s = you.speed_u_s;
            world_.bodies.push_back(b);
        }
    } else {
        Body b = plane(PlaneId::Bf109E3);
        b.heading_deg = 270.0f;
        b.y = kAside;
        world_.bodies.push_back(b);
    }
    held_.assign(world_.bodies.size(), 0);
    before_ = world_.bodies;
}

float WoundFlight::length_s(const SoundParams& p) const noexcept {
    switch (scene_) {
    case WoundScene::Second:
        return kWoundAt + p.wound_second_s + 2.0f;
    case WoundScene::AfterOne:
    case WoundScene::AfterTwo:
    case WoundScene::Unhurt:
        return kEvery;
    case WoundScene::Fatal:
        return kWoundAt + kFallS + 4.0f;
    case WoundScene::First:
    case WoundScene::OnYou:
    case WoundScene::Busy:
        break;
    }
    return kWoundAt + p.wound_first_s + 2.0f;
}

Listener WoundFlight::listener(HearMode mode) const {
    const Body& you = world_.bodies.front();
    Listener l;
    l.you = 0;
    l.eye = 0;
    l.xf = make_view(to_screen(you.x, you.y, you.z), you.z, 600.0f, 0.25f, 640, 360);
    l.view_w = 640.0f;
    l.mode = mode;
    return l;
}

void WoundFlight::fire(std::size_t body, bool firing) {
    if (!firing) {
        held_[body] = 0;
        return;
    }
    Body& b = world_.bodies[body];
    const int held = ++held_[body];
    const GunFit fit = gun_fit_of(plane_of(rules_, b));
    for (int s = 0; s < fit.count; ++s) {
        const auto k = static_cast<std::size_t>(s);
        const std::int32_t rpm = fit.slot[k].rpm * fit.slot[k].guns;
        b.loadout.guns[k].fired +=
            static_cast<int>(rounds_by_tick(rpm, held - 1) - rounds_by_tick(rpm, held - 2));
    }
}

void WoundFlight::tick() {
    constexpr float kDt = 1.0f / static_cast<float>(kTicksPerSecond);
    before_ = world_.bodies;
    world_.events.clear();
    ++tick_;
    ++world_.tick;
    const float t = seconds();
    Body& you = world_.bodies.front();
    const bool hurts = scene_ != WoundScene::AfterOne && scene_ != WoundScene::AfterTwo &&
                       scene_ != WoundScene::Unhurt;
    if (hurts && tick_ == static_cast<std::uint32_t>(kWoundAt * kTicksPerSecond)) {
        ++you.damage.wounds;
        if (scene_ == WoundScene::Fatal) {
            you.engine_on = false; // (core/damage.cpp, go_down)
            you.damage.going_down = true;
            you.damage.fall = Fall::Pilot;
            you.damage.course_deg = you.heading_deg;
            you.damage.dive_deg = kDive;
        }
    }
    // You fly on, or fall.
    if (you.outcome == Outcome::Flying) {
        if (you.damage.going_down) {
            you.speed_u_s =
                std::min(plane_of(rules_, you).flight.dive_limit_u_s, you.speed_u_s + 45.0f * kDt);
            you.z = std::max(0.0f, you.z - kHeight / kFallS * kDt);
            you.x += you.speed_u_s * std::cos(kDive * 0.0174533f) * kDt;
            you.outcome = you.z <= 0.0f ? Outcome::PilotKilled : Outcome::Flying;
        } else {
            you.x += you.speed_u_s * kDt;
        }
    }
    // Your guns in bursts, whatever happens to you, till you fall.
    const float burst = std::fmod(t, 1.6f);
    const bool flies = you.outcome == Outcome::Flying && !you.damage.going_down;
    fire(0, flies && burst > 0.3f && burst < 1.2f);
    if (scene_ == WoundScene::Busy) {
        for (std::size_t i = 1; i < world_.bodies.size(); ++i) {
            world_.bodies[i].x += world_.bodies[i].speed_u_s * kDt;
            fire(i, std::fmod(t + 0.37f * static_cast<float>(i), 2.0f) < 1.1f);
        }
        if (tick_ % 24 == 0) { // bombs bursting under you all
            const float aside = 60.0f * static_cast<float>(tick_ / 24 % 5) - 120.0f;
            world_.events.push_back(Event{EventKind::Blast, -1, 0, you.x + 40.0f, you.y + aside,
                                          0.0f, blast_of(500.0f, rules_.weapon).radius_u});
        }
    } else {
        // The other, by you every kEvery seconds, from ahead to behind.
        Body& other = world_.bodies[1];
        const float closing = you.speed_u_s + other.speed_u_s;
        const float since = std::fmod(t - kPassAt + 1.5f * kEvery, kEvery) - 0.5f * kEvery;
        other.x = you.x - since * closing;
        fire(1, since > -kFiresFrom && since < 0.1f);
    }
    // OnYou's go on past the shock, to hear them as they stay.
    if (t > 1.0f &&
        (scene_ == WoundScene::OnYou || (scene_ == WoundScene::Busy && t < kWoundAt + 3.5f))) {
        // A burst on you: its machine guns, and now and then its cannon.
        if (tick_ % 5 == 0 || tick_ % 23 == 0) {
            const Part part = tick_ % 15 == 0   ? Part::LeftWing
                              : tick_ % 10 == 0 ? Part::RightWing
                                                : Part::Fuselage;
            const std::size_t by = 1;
            Event e{EventKind::RoundHitPlane, 0, static_cast<int>(by), you.x, you.y, you.z, 1.0f};
            e.part = static_cast<std::int8_t>(part);
            e.gun = static_cast<std::int8_t>(tick_ % 23 == 0 ? 1 : 0);
            world_.events.push_back(e);
        }
    }
}

} // namespace wof
