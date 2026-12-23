#pragma once

#include <array>

namespace wof {

// The skill ladder (#432, design/skill.md): ten levels, 1 the worst and 10 the best, for every
// fighter pilot. A bot's skill is a fixed level (BotParams::level).
inline constexpr float kWorstLevel = 1.0f;
inline constexpr float kBestLevel = 10.0f;

// A number that changes with skill: its value at levels 1, 4, 7 and 10 (Rookie, Seasoned, Veteran
// and Ace), in a straight line between them.
inline constexpr int kSkillMarks = 4;
using ByLevel = std::array<float, kSkillMarks>;
[[nodiscard]] float at_level(const ByLevel& v, float level) noexcept;

// tuning.txt `skill.*` (`skill.<name>_1`, `_4`, `_7`, `_10`), all (start) values.
struct SkillParams {
    // Shooting: how far off its aim can be, each way (degrees); how often it looks at its target
    // again (s); and the share of its looks in which it reads its shot right, firing only when a
    // round would hit. In the rest it fires when it thinks it's lined up: its nose within
    // think_deg of where its own aim says, however far off that is.
    ByLevel aim_deg{11.0f, 8.5f, 6.0f, 1.0f};
    ByLevel reaction_s{0.7f, 0.5f, 0.4f, 0.1f};
    ByLevel judge{0.0f, 0.1f, 0.35f, 1.0f};
    float think_deg = 3.0f;
    // Flying: the share of a full turn it dares; and how far behind its target it starts to ease
    // off, rather than overshoot (u).
    ByLevel turn{0.45f, 0.65f, 0.82f, 1.0f};
    ByLevel ease_u{60.0f, 140.0f, 220.0f, 250.0f};
    // How well it turns with a target it has in reach, rather than after it: 0 its nose trails a
    // turning enemy for good, 1 it stays on it.
    ByLevel track{0.0f, 0.0f, 0.2f, 1.0f};
    // Maneuver, a bot's only (owner, #375: enemies never use it): held while the turn it wants is
    // past this (degrees); let go below this times its stall speed in a full Maneuver turn; so
    // slow, its nose held at least this far down to win speed back (degrees).
    ByLevel maneuver_deg{60.0f, 30.0f, 20.0f, 10.0f};
    ByLevel speed_margin{1.05f, 1.2f, 1.3f, 1.4f};
    ByLevel regain_deg{0.0f, 0.0f, 4.0f, 6.0f};
    // A stalemate, circling its target this long without a shot, and it gets out (s; Rookie and
    // Seasoned never do, owner): for cut_in_s it slows and holds Maneuver past cut_in_deg to cut
    // inside, then for speed_up_s lets go, its nose at least speed_up_deg down, and so on by turns.
    ByLevel stale_s{600.0f, 600.0f, 8.0f, 4.0f};
    float cut_in_s = 4.0f;
    float cut_in_deg = 2.0f;
    float speed_up_s = 3.0f;
    float speed_up_deg = 5.0f;
    // Choosing: the share of its picks made well (else it takes the nearest enemy); how long it
    // chases without a shot before it tries another (s); how long an enemy has been attacking the
    // player it guards before it goes to help (s); and how long an enemy has been on its own tail
    // before it notices (s).
    ByLevel choice{0.0f, 0.4f, 0.8f, 1.0f};
    ByLevel chase_s{8.0f, 25.0f, 60.0f, 120.0f};
    ByLevel help_s{3.0f, 1.0f, 0.3f, 0.0f};
    ByLevel notice_s{2.0f, 1.0f, 0.6f, 0.3f};
    // An enemy's: how long it presses an attack before it breaks off (s), and flies clear for
    // clear_s; and, misreading its shot, it fires with its nose within enemy_cone_deg of where its
    // own aim says.
    ByLevel press_s{2.0f, 40.0f, 80.0f, 200.0f};
    float clear_s = 7.0f;
    float enemy_cone_deg = 6.0f;
    // An enemy plane type's pilots start at level 1 and rise this much a wave (owner: about 1.5),
    // each up to wave_mix above or below that.
    float wave_step = 1.5f;
    float wave_mix = 1.0f;

    friend constexpr bool operator==(const SkillParams&, const SkillParams&) = default;
};

// How good one pilot is: what the ladder gives its level (the defaults are wave 1's enemies').
struct Skill {
    float aim_error_deg = 8.0f; // the most its aim is off, each way
    float reaction_s = 0.5f;    // between looks at its target
    float avoid_frac = 0.5f;    // the share of the look-ahead (ai.avoid_s) it sees a collision in
    float level = kWorstLevel;
    float judge = 0.0f;
    float turn = 1.0f;
    float ease_u = 250.0f;
    float track = 0.0f;
    float maneuver_deg = 30.0f;
    float speed_margin = 1.2f;
    float regain_deg = 0.0f;
    float stale_s = 600.0f;
    float choice = 1.0f;
    float chase_s = 120.0f;
    float help_s = 0.0f;
    float notice_s = 1.0f;
    float press_s = 600.0f;
};
// Level `level`'s skill (clamped to 1..10), but for its collision look-ahead, which isn't on the
// ladder: `avoid_frac` as given.
[[nodiscard]] Skill skill_at(const SkillParams& p, float level, float avoid_frac) noexcept;

} // namespace wof
