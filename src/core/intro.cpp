#include "core/intro.hpp"

#include <algorithm>

#include "core/camera.hpp"

namespace wof {
namespace {

// Where in the diagram's flicker (0 to 1) it's lit: short blips that grow, then on for good.
struct Span {
    float from;
    float to;
};
constexpr Span kLit[] = {{0.15f, 0.25f}, {0.40f, 0.50f}, {0.60f, 0.75f}, {0.85f, 1.01f}};

// The needle swing's shape: out to the overshoot by this share of the swing, then back.
constexpr float kPeakAt = 0.6f;

// When each part of the opening begins, in seconds from the run's start.
struct Times {
    float appears; // the plane appears below the view
    float arrives; // it reaches its spot; the dashboard starts to slide up
    float slid;    // the dashboard is up; the swing and the diagram's flicker begin
    float total;   // the needles have settled: your controls go live
};

Times times_of(const Intro& i, const IntroParams& p) noexcept {
    Times t{};
    t.appears = std::max(0.0f, p.delay_s);
    t.arrives = t.appears + i.fly_in_s;
    t.slid = t.arrives + std::max(0.0f, p.slide_s);
    t.total = t.slid + std::max(0.0f, p.swing_s);
    return t;
}

} // namespace

Intro intro_live_now() noexcept {
    Intro i;
    i.live = true;
    i.since_live_s = 1.0e6f; // long ago: the title is gone
    return i;
}

float intro_distance_u(const ViewXf& xf, float x, float y, float z, int full_h) noexcept {
    // South from here to below the view: down the view a unit of the way moves it, and how far it
    // has to go for its sprite (half of `half` high) to be clear of the bottom.
    const auto clear_u = [&](float at_z, float half) {
        const float here = xf.at(x, y, at_z).y;
        const float per_u = xf.at(x, y - 1.0f, at_z).y - here;
        return per_u > 0.0f ? (static_cast<float>(full_h) + half - here) / per_u : 0.0f;
    };
    return std::max(
        {0.0f, clear_u(z, kCameraPlaneHalf), clear_u(0.0f, kCameraPlaneHalf * xf.scale_at(0.0f))});
}

float fly_in_seconds(float distance_u, float speed_u_s) noexcept {
    return speed_u_s > 0.0f && distance_u > 0.0f ? distance_u / speed_u_s : 0.0f;
}

void intro_set_fly_in(Intro& i, const IntroParams& p, float seconds) noexcept {
    // Not once the fly-in's flown.
    if (i.live || (i.fly_in_set && i.t_s >= times_of(i, p).arrives)) {
        return;
    }
    i.fly_in_s = std::max(0.0f, seconds);
    i.fly_in_set = true;
}

bool intro_tick(Intro& i, const IntroParams& p, float dt) noexcept {
    if (i.live) {
        i.since_live_s += dt;
        return true;
    }
    if (!i.fly_in_set) {
        return false; // the view hasn't said how long the fly-in is: nothing starts yet
    }
    i.t_s += dt;
    const float total = times_of(i, p).total;
    if (i.t_s >= total) {
        i.t_s = total;
        i.live = true;
        i.since_live_s = 0.0f;
    }
    return i.live;
}

float intro_elapsed_s(const Intro& i) noexcept {
    return i.t_s + (i.live ? i.since_live_s : 0.0f);
}

IntroPhase intro_phase(const Intro& i, const IntroParams& p) noexcept {
    if (i.live) {
        return IntroPhase::Live;
    }
    if (!i.fly_in_set) {
        return IntroPhase::Wait;
    }
    const Times t = times_of(i, p);
    return i.t_s < t.appears   ? IntroPhase::Wait
           : i.t_s < t.arrives ? IntroPhase::FlyIn
           : i.t_s < t.slid    ? IntroPhase::SlideIn
                               : IntroPhase::Swing;
}

bool intro_live(const Intro& i) noexcept {
    return i.live;
}

bool intro_flying(const Intro& i, const IntroParams& p) noexcept {
    const IntroPhase phase = intro_phase(i, p);
    return phase == IntroPhase::SlideIn || phase == IntroPhase::Swing;
}

float fly_in_remaining_s(const Intro& i, const IntroParams& p) noexcept {
    switch (intro_phase(i, p)) {
    case IntroPhase::Wait:
        return i.fly_in_s;
    case IntroPhase::FlyIn:
        return std::max(0.0f, times_of(i, p).arrives - i.t_s);
    default:
        return 0.0f;
    }
}

float fly_in_share(const Intro& i, const IntroParams& p) noexcept {
    return i.fly_in_s > 0.0f ? std::clamp(fly_in_remaining_s(i, p) / i.fly_in_s, 0.0f, 1.0f) : 0.0f;
}

float panel_slide(const Intro& i, const IntroParams& p) noexcept {
    switch (intro_phase(i, p)) {
    case IntroPhase::Wait:
    case IntroPhase::FlyIn:
        return 1.0f;
    case IntroPhase::SlideIn: {
        const Times t = times_of(i, p);
        const float u =
            std::clamp((i.t_s - t.arrives) / std::max(t.slid - t.arrives, 1.0e-6f), 0.0f, 1.0f);
        return (1.0f - u) * (1.0f - u); // quick at first, easing in to its place
    }
    default:
        return 0.0f;
    }
}

bool panel_shown(const Intro& i, const IntroParams& p) noexcept {
    const IntroPhase phase = intro_phase(i, p);
    return phase != IntroPhase::Wait && phase != IntroPhase::FlyIn;
}

bool diagram_lit(const Intro& i, const IntroParams& p) noexcept {
    switch (intro_phase(i, p)) {
    case IntroPhase::Live:
        return true;
    case IntroPhase::Swing: {
        const float since = i.t_s - times_of(i, p).slid;
        if (p.flicker_s <= 0.0f || since >= p.flicker_s) {
            return true;
        }
        const float u = std::clamp(since / p.flicker_s, 0.0f, 1.0f);
        return std::any_of(std::begin(kLit), std::end(kLit),
                           [u](const Span& s) { return u >= s.from && u < s.to; });
    }
    default:
        return false; // no panel yet, or it's still sliding in
    }
}

float needle_swing(const Intro& i, const IntroParams& p, float overshoot) noexcept {
    if (intro_phase(i, p) != IntroPhase::Swing) {
        return i.live ? 1.0f : 0.0f;
    }
    const float u =
        std::clamp((i.t_s - times_of(i, p).slid) / std::max(p.swing_s, 1.0e-6f), 0.0f, 1.0f);
    const float peak = 1.0f + std::max(0.0f, overshoot);
    if (u < kPeakAt) {
        const float q = u / kPeakAt;
        return peak * (1.0f - (1.0f - q) * (1.0f - q));
    }
    const float q = (u - kPeakAt) / (1.0f - kPeakAt);
    return peak - (peak - 1.0f) * (q * q * (3.0f - 2.0f * q));
}

float title_alpha(const Intro& i, const IntroParams& p) noexcept {
    if (!i.live) {
        return 1.0f;
    }
    return p.title_fade_s > 0.0f ? std::clamp(1.0f - i.since_live_s / p.title_fade_s, 0.0f, 1.0f)
                                 : 0.0f;
}

} // namespace wof
