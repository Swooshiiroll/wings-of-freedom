#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/damage.hpp"
#include "core/iso.hpp"
#include "core/loudness.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"
#include "game/sheet_flight.hpp"
#include "game/sheet_scene.hpp"

namespace wof::game {

// A little battle of its own: planes placed and flown by hand, never the game's. The first is you.
class SheetFight {
  public:
    explicit SheetFight(const Rules& rules) : rules_(rules) {}

    // A plane with those steps fitted, at `speed` of its top speed; its number.
    std::size_t add(PlaneId type, float x, float y, float throttle = 1.0f, int engine = 0,
                    int guns = 0, float speed = 1.0f) {
        Body b;
        b.type = static_cast<std::uint8_t>(type);
        b.fit = static_cast<std::int8_t>(rules_.fits.size());
        rules_.add_fit(
            Fit{type, outfit_with(FitPart::Guns, guns, outfit_with(FitPart::Engine, engine))});
        b.x = x;
        b.y = y;
        b.z = 100.0f;
        b.throttle = throttle;
        repair(b, plane_of(rules_, b).damage);
        b.speed_u_s = speed * top(b);
        world_.bodies.push_back(b);
        held_.push_back(0);
        return world_.bodies.size() - 1;
    }
    [[nodiscard]] Body& at(std::size_t i) { return world_.bodies[i]; }
    [[nodiscard]] float top(const Body& b) const {
        return plane_of(rules_, b).flight.max_level_u_s;
    }
    [[nodiscard]] float limit(const Body& b) const {
        return plane_of(rules_, b).flight.dive_limit_u_s;
    }
    // Its fixed guns, on each tick that says so; how many rounds.
    int fire(std::size_t body, bool firing) {
        if (!firing) {
            held_[body] = 0;
            return 0;
        }
        Body& b = world_.bodies[body];
        const int held = ++held_[body];
        const GunFit fit = gun_fit_of(plane_of(rules_, b));
        int all = 0;
        for (int s = 0; s < fit.count; ++s) {
            const auto k = static_cast<std::size_t>(s);
            if (!fit.slot[k].gunner) {
                const std::int32_t rpm = fit.slot[k].rpm * fit.slot[k].guns;
                const auto now =
                    static_cast<int>(rounds_by_tick(rpm, held - 1) - rounds_by_tick(rpm, held - 2));
                b.loadout.guns[k].fired += now;
                all += now;
            }
        }
        return all;
    }
    // A round of `by`'s first gun striking `who` this tick (from a step of `hear`).
    void hit(std::size_t who, std::size_t by, Part part) {
        const Body& b = world_.bodies[who];
        Event e{EventKind::RoundHitPlane,
                static_cast<int>(who),
                static_cast<int>(by),
                b.x,
                b.y,
                b.z,
                1.0f};
        e.part = static_cast<std::int8_t>(part);
        e.gun = 0;
        world_.events.push_back(e);
    }
    // Something else the world tells of this tick.
    void event(const Event& e) { world_.events.push_back(e); }
    // Shot down with a good engine, at its dive limit.
    void fall(std::size_t body) {
        Body& b = world_.bodies[body];
        b.engine_on = false;
        b.damage.going_down = true;
        b.damage.fall = Fall::Pilot;
        b.damage.course_deg = b.heading_deg;
        b.damage.dive_deg = -45.0f;
        b.speed_u_s = limit(b);
    }
    // Which plane the view follows.
    void watch(std::size_t eye) noexcept { eye_ = eye; }

    // `seconds` of it as `scene` hears it, `step` before each tick.
    template <typename Step>
    void hear(HeardScene& scene, HearMode mode, double seconds, Step step) {
        const auto ticks = static_cast<int>(std::lround(seconds * kSecond));
        for (int t = 0; t < ticks; ++t) {
            const std::vector<Body> before = world_.bodies;
            world_.events.clear();
            ++world_.tick;
            step(t);
            const Body& eye = world_.bodies[eye_];
            Listener l;
            l.you = 0;
            l.eye = static_cast<int>(eye_);
            l.xf = make_view(to_screen(eye.x, eye.y, eye.z), eye.z, 600.0f, 0.25f, 640, 360);
            l.view_w = 640.0f;
            l.mode = mode;
            scene.tick(world_, before, rules_, l, static_cast<std::uint32_t>(world_.tick));
        }
    }
    void hear(HeardScene& scene, HearMode mode, double seconds) {
        hear(scene, mode, seconds, [](int) {});
    }

  private:
    Rules rules_;
    World world_;
    std::vector<int> held_;
    std::size_t eye_ = 0;
};

[[nodiscard]] inline float seconds_of(int tick) {
    return static_cast<float>(tick) / static_cast<float>(kSecond);
}

// The last `seconds` of a scene, both sides.
[[nodiscard]] inline double loud(const HeardScene& s, double seconds) {
    const Samples& all = s.stereo();
    const std::size_t n = std::min(all.size(), 2 * samples_at(seconds));
    return loudness_stereo_lufs(std::span(all).subspan(all.size() - n));
}

} // namespace wof::game
