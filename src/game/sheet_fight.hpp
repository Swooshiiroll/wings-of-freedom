#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/damage.hpp"
#include "core/engine_listen.hpp"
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
    // The speed it flies level at a throttle.
    [[nodiscard]] float level(const Body& b, float throttle) const {
        const PlaneRules& p = plane_of(rules_, b);
        return level_speed_u_s(p.aero, p.flight, throttle);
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

// One flight to hear it by, in parts, one after another: as it is, or as it was.
struct Recording {
    bool before = false;
    Samples mono;
    Samples both;
    double lowest = 1.0; // the final limiter's
    int most = 0;
    std::int64_t cut = 0;

    // A scene's sound from `from` seconds in, onto the end.
    void part(HeardScene& s, double from = 0.0) {
        most = std::max(most, s.most());
        cut += s.cut();
        lowest = std::min(lowest, s.limiter().lowest_q24() / 16'777'216.0);
        Samples one = s.take();
        one.erase(one.begin(), one.begin() + static_cast<std::ptrdiff_t>(samples_at(from)));
        fade_ends(one);
        mono.insert(mono.end(), one.begin(), one.end());
        both.insert(both.end(),
                    s.stereo().begin() + static_cast<std::ptrdiff_t>(2 * samples_at(from)),
                    s.stereo().end());
    }
    // Its loudest 0.4 s, both sides: what startles.
    [[nodiscard]] double loudest() const {
        const std::size_t window = 2 * samples_at(0.4);
        double most_lufs = kSilentLufs;
        for (std::size_t at = 0; at + window <= both.size(); at += 2 * samples_at(0.1)) {
            most_lufs =
                std::max(most_lufs, loudness_stereo_lufs(std::span(both).subspan(at, window)));
        }
        return most_lufs;
    }
};

} // namespace wof::game
