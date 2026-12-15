#include "core/dashboard.hpp"

#include <algorithm>
#include <cmath>

#include "core/world.hpp"

namespace wof {
namespace {

constexpr float kClimbMaxFtMin = 160000.0f;
constexpr float kClimbMaxMs = 800.0f;

} // namespace

int panel_slide_rows(float slide, int panel_h) noexcept {
    const int rows = std::max(panel_h, 0);
    if (!(slide > 0.0f)) { // NaN too
        return 0;
    }
    if (slide >= 1.0f) {
        return rows;
    }
    return std::clamp(static_cast<int>(std::lround(slide * static_cast<float>(rows))), 0, rows);
}

float aim_needle(float deg, float full_deg) noexcept {
    const float share = std::min(1.0f, std::abs(deg) / std::max(1.0f, full_deg));
    return std::copysign(std::sqrt(share), deg);
}

float airspeed_angle(float mph, UnitSystem units) noexcept {
    const float v = units == UnitSystem::Imperial ? mph / 600.0f : mph * kKmhPerMph / 1000.0f;
    return -150.0f + 300.0f * std::clamp(v, 0.0f, 1.0f);
}

AltimeterAngles altimeter_angles(float height_u, UnitSystem units) noexcept {
    const float h = std::max(0.0f, height_in(height_u, units));
    const auto round_per = [h](float once) { return std::fmod(h, once) / once * 360.0f; };
    return {round_per(1000.0f), round_per(10000.0f), round_per(100000.0f)};
}

float turn_angle(float turn_deg_s) noexcept {
    return std::clamp(turn_deg_s / 120.0f, -1.0f, 1.0f) * 45.0f;
}

float climb_angle(float vz_u_s, UnitSystem units) noexcept {
    const float feet_s = vz_u_s * kFeetPerU;
    const float share = units == UnitSystem::Imperial
                            ? std::abs(feet_s * 60.0f) / kClimbMaxFtMin
                            : std::abs(feet_s * kMetresPerFoot) / kClimbMaxMs;
    const float swing = std::sqrt(std::min(share, 1.0f)) * 170.0f;
    return -90.0f + (vz_u_s >= 0.0f ? swing : -swing);
}

float pitch_gauge_angle(float pitch_deg) noexcept {
    return 90.0f - std::clamp(pitch_deg, -40.0f, 40.0f) * 1.25f;
}

float swung(float rest, float reading, float swing) noexcept {
    // Left alone at 1: rest + (reading - rest) needn't come back to the same float.
    return swing == 1.0f ? reading : rest + (reading - rest) * swing;
}

float ball_place(const PanelState& s) noexcept {
    if (s.going_down) {
        return s.turn_deg_s < 0.0f ? 1.0f : -1.0f;
    }
    return s.stall ? std::sin(static_cast<float>(s.tick) * 0.25f) : 0.0f;
}

float leak_blink_hz(float leak, float slow_hz, float fast_hz) noexcept {
    if (leak <= 0.0f) {
        return 0.0f;
    }
    return slow_hz + (fast_hz - slow_hz) * std::min(leak, 1.0f);
}

bool fuel_lamp_lit(float blink_hz, bool low_fuel, std::uint32_t tick) noexcept {
    if (blink_hz <= 0.0f) {
        return low_fuel;
    }
    const auto period = std::max(2L, std::lround(static_cast<float>(kTicksPerSecond) / blink_hz));
    return static_cast<long>(tick) % period < period / 2;
}

float engine_rpm(float throttle, bool running) noexcept {
    return running ? kIdleRpm + (3000.0f - kIdleRpm) * std::clamp(throttle, 0.0f, 1.0f) : 0.0f;
}

float rpm_angle(float rpm) noexcept {
    // From the dial's first tick to its last.
    return -135.0f + 270.0f * std::clamp(rpm / 3000.0f, 0.0f, 1.0f);
}

float gauge_angle(float share) noexcept {
    return -60.0f + 120.0f * std::clamp(share, 0.0f, 1.0f);
}

Colour damage_tint(float health) noexcept {
    if (health <= 0.0f) {
        return rgb(112, 112, 112); // gone: grey, still to be seen on the dark box
    }
    // Green when whole, yellow at two thirds, orange at a third, red at the last.
    struct Stop {
        float at;
        int r;
        int g;
        int b;
    };
    constexpr std::array<Stop, 4> kStops = {{{0.0f, 234, 62, 46},
                                             {1.0f / 3.0f, 242, 138, 46},
                                             {2.0f / 3.0f, 236, 214, 70},
                                             {1.0f, 100, 206, 96}}};
    const float h = std::min(health, 1.0f);
    std::size_t i = 1;
    while (i + 1 < kStops.size() && h > kStops[i].at) {
        ++i;
    }
    const Stop& lo = kStops[i - 1];
    const Stop& hi = kStops[i];
    const float k = (h - lo.at) / (hi.at - lo.at);
    const auto mix = [k](int a, int b) {
        return a + static_cast<int>(std::lround(static_cast<float>(b - a) * k));
    };
    return rgb(mix(lo.r, hi.r), mix(lo.g, hi.g), mix(lo.b, hi.b));
}

int ammo_digit(int rounds, int drum) noexcept {
    int left = std::clamp(rounds, 0, kAmmoCounterMax);
    for (int place = kAmmoDrums - 1; place > drum; --place) {
        left /= 10;
    }
    return left % 10;
}

std::string ammo_digits(int rounds) {
    std::string digits(static_cast<std::size_t>(kAmmoDrums), '0');
    for (int drum = 0; drum < kAmmoDrums; ++drum) {
        digits[static_cast<std::size_t>(drum)] = static_cast<char>('0' + ammo_digit(rounds, drum));
    }
    return digits;
}

float knots_of(float mph) noexcept {
    return mph * 0.868976f;
}

float mach_of(float mph, float height_ft) noexcept {
    const float high = std::clamp(height_ft / 36089.0f, 0.0f, 1.0f);
    return mph / (761.0f - 101.0f * high);
}

std::vector<Caution> cautions_of(const PanelState& s) {
    std::vector<Caution> out;
    if (s.going_down) {
        out.push_back({"GOING DOWN", Tone::Warning});
    }
    const int engines = std::clamp(s.engines, 1, 2);
    const auto engine = [engines](int e) {
        return std::string(engines < 2 ? "ENG" : e == 0 ? "ENG L" : "ENG R");
    };
    for (int e = 0; e < engines; ++e) {
        if (s.engine_burning[static_cast<std::size_t>(e)]) {
            out.push_back({engine(e) + " FIRE", Tone::Warning});
        }
    }
    for (int e = 0; e < engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        if (!s.engine_running[i] && !s.engine_burning[i]) {
            out.push_back({engine(e) + " OUT", Tone::Warning});
        }
    }
    if (s.stall) {
        out.push_back({"STALL", Tone::Warning});
    } else if (s.stall_warning) {
        out.push_back({"STALL", Tone::Notice}); // amber while it's only close
    }
    if (s.own_blast) {
        out.push_back({"OWN BLAST", Tone::Warning});
    }
    if (s.leak_blink_hz > 0.0f) {
        out.push_back({"FUEL LEAK", Tone::Notice});
    }
    if (s.low_fuel) {
        out.push_back({"FUEL LOW", Tone::Notice});
    }
    if (s.edge) {
        out.push_back({"EDGE", Tone::Notice});
    }
    return out;
}

Message panel_message(const MessageInput& in) {
    if (!in.hold_name.empty()) {
        return {in.hold_name, Tone::Warning, std::clamp(in.hold_share, 0.0f, 1.0f)};
    }
    if (in.edge_countdown_s >= 0.0f) {
        return {"RETURN TO THE BATTLE AREA " +
                    std::to_string(static_cast<int>(std::ceil(in.edge_countdown_s))),
                Tone::Warning};
    }
    if (in.own_blast_s > 0.0f) {
        return {"OWN BLAST -" + std::to_string(static_cast<int>(std::lround(in.own_blast_damage))),
                Tone::Warning};
    }
    if (in.going_down) {
        return {in.downed_by.empty() ? std::string("GOING DOWN") : "GOING DOWN: " + in.downed_by,
                Tone::Warning};
    }
    if (in.fire) {
        return {in.bottles > 0 && !in.extinguish_key.empty()
                    ? "ENGINE FIRE! HOLD " + in.extinguish_key + ": EXTINGUISHER (" +
                          std::to_string(in.bottles) + ")"
                    : std::string("ENGINE FIRE! DIVE FAST TO PUT IT OUT"),
                Tone::Warning};
    }
    if (in.turning_back) {
        return {"RUNWAY CLOSED: TURNING BACK", Tone::Warning};
    }
    if (in.runway_warn_s >= 0.0f) {
        const int s = static_cast<int>(std::ceil(in.runway_warn_s));
        const auto two = [](int v) { return (v < 10 ? "0" : "") + std::to_string(v); };
        std::string text = in.runway_once ? std::string("RUNWAY CLOSED - CLEAR THE WAVE")
                                          : "RUNWAY CLOSED - " + two(s / 60) + ":" + two(s % 60);
        // Under Once, no SOS key after it (owner, 2026-12-14).
        if (!in.sos_key.empty() && !in.runway_once) {
            text += "   HOLD " + in.sos_key + ": SOS";
        }
        return {text, Tone::Warning};
    }
    if (!in.engine_out.empty()) {
        return {in.engine_out + ": GLIDE", Tone::Warning};
    }
    if (in.edge_warning) {
        return {"EDGE OF THE BATTLE AREA", Tone::Notice};
    }
    if (in.notice_s > 0.0f && !in.notice.empty()) {
        return {in.notice, in.notice_warns ? Tone::Warning : Tone::Notice};
    }
    if (!in.offer.empty()) {
        return {in.offer, Tone::Notice};
    }
    return {in.status, Tone::Status};
}

} // namespace wof
