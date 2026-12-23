#include "core/skill.hpp"

#include <array>
#include <cstddef>

#include "core/bot_ai.hpp"
#include "core/bots.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The skill ladder (#432, design/skill.md): what each of the ten levels gives a pilot.

TEST_CASE("A number on the ladder is its mark at levels 1, 4, 7 and 10, a straight line between") {
    const ByLevel v{10.0f, 40.0f, 70.0f, 80.0f};
    CHECK(at_level(v, 1.0f) == doctest::Approx(10.0f));
    CHECK(at_level(v, 4.0f) == doctest::Approx(40.0f));
    CHECK(at_level(v, 7.0f) == doctest::Approx(70.0f));
    CHECK(at_level(v, 10.0f) == doctest::Approx(80.0f));
    CHECK(at_level(v, 2.5f) == doctest::Approx(25.0f)); // halfway
    CHECK(at_level(v, 8.5f) == doctest::Approx(75.0f));
    // Nobody is worse than level 1 or better than 10.
    CHECK(at_level(v, -3.0f) == doctest::Approx(10.0f));
    CHECK(at_level(v, 12.0f) == doctest::Approx(80.0f));
    CHECK(skill_at(SkillParams{}, 12.0f, 0.4f).level == kBestLevel);
    CHECK(skill_at(SkillParams{}, 0.0f, 0.4f).level == kWorstLevel);
}

TEST_CASE("Every step up the ladder shoots, flies and chooses at least as well as the one below") {
    const SkillParams p;
    Skill lo = skill_at(p, 1.0f, 0.4f);
    for (int level = 2; level <= 10; ++level) {
        const Skill hi = skill_at(p, static_cast<float>(level), 0.4f);
        CAPTURE(level);
        CHECK(hi.aim_error_deg < lo.aim_error_deg);
        CHECK(hi.reaction_s < lo.reaction_s);
        CHECK(hi.judge > lo.judge);
        CHECK(hi.turn > lo.turn);
        CHECK(hi.ease_u > lo.ease_u);
        CHECK(hi.track >= lo.track);
        CHECK(hi.maneuver_deg < lo.maneuver_deg);
        CHECK(hi.speed_margin > lo.speed_margin);
        CHECK(hi.regain_deg >= lo.regain_deg);
        CHECK(hi.stale_s <= lo.stale_s);
        CHECK(hi.choice > lo.choice);
        CHECK(hi.chase_s > lo.chase_s);
        CHECK(hi.help_s < lo.help_s);
        CHECK(hi.notice_s < lo.notice_s);
        CHECK(hi.avoid_frac == 0.4f); // the collision look-ahead isn't on the ladder
        lo = hi;
    }
    // The ends (owner): the worst reads no shot right and the best every one.
    CHECK(skill_at(p, 1.0f, 0.4f).judge == 0.0f);
    CHECK(skill_at(p, 10.0f, 0.4f).judge == 1.0f);
    CHECK(skill_at(p, 10.0f, 0.4f).turn == 1.0f);
    CHECK(skill_at(p, 10.0f, 0.4f).choice == 1.0f);
}

TEST_CASE("The bots' four skills are levels 1, 4, 7 and 10 of the ladder (owner)") {
    const Rules r;
    for (int s = 0; s < kBotSkills; ++s) {
        const auto i = static_cast<std::size_t>(s);
        const Skill got = bot_skill(r, static_cast<BotSkill>(s));
        CAPTURE(s);
        CHECK(got.level == static_cast<float>(1 + 3 * s));
        CHECK(got.aim_error_deg == doctest::Approx(r.skill.aim_deg[i]));
        CHECK(got.reaction_s == doctest::Approx(r.skill.reaction_s[i]));
        // How soon each notices an attacker is as it was (#375).
        CHECK(got.notice_s == doctest::Approx(std::array{2.0f, 1.0f, 0.6f, 0.3f}[i]));
        // Their collision look-ahead is their own, the same at every level (owner, #375).
        CHECK(got.avoid_frac == r.bots.avoid_share);
    }
    CHECK(r.bots.avoid_share == doctest::Approx(0.4f));
}
