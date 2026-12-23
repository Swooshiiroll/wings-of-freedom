#include "core/skill.hpp"

#include <algorithm>
#include <cstddef>

namespace wof {

float at_level(const ByLevel& v, float level) noexcept {
    // Mark 0 is level 1, the last level 10, evenly between.
    const float span = (kBestLevel - kWorstLevel) / static_cast<float>(kSkillMarks - 1);
    const float at = (std::clamp(level, kWorstLevel, kBestLevel) - kWorstLevel) / span;
    const auto i = std::min(static_cast<std::size_t>(at), v.size() - 2);
    const float t = at - static_cast<float>(i);
    return v[i] + (v[i + 1] - v[i]) * t;
}

Skill skill_at(const SkillParams& p, float level, float avoid_frac) noexcept {
    Skill s;
    s.level = std::clamp(level, kWorstLevel, kBestLevel);
    s.avoid_frac = avoid_frac;
    s.aim_error_deg = at_level(p.aim_deg, s.level);
    s.reaction_s = at_level(p.reaction_s, s.level);
    s.judge = at_level(p.judge, s.level);
    s.turn = at_level(p.turn, s.level);
    s.ease_u = at_level(p.ease_u, s.level);
    s.track = at_level(p.track, s.level);
    s.maneuver_deg = at_level(p.maneuver_deg, s.level);
    s.speed_margin = at_level(p.speed_margin, s.level);
    s.regain_deg = at_level(p.regain_deg, s.level);
    s.stale_s = at_level(p.stale_s, s.level);
    s.choice = at_level(p.choice, s.level);
    s.chase_s = at_level(p.chase_s, s.level);
    s.help_s = at_level(p.help_s, s.level);
    s.notice_s = at_level(p.notice_s, s.level);
    s.press_s = at_level(p.press_s, s.level);
    return s;
}

} // namespace wof
