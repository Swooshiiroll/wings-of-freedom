#include "core/skill.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "core/ai.hpp"
#include "core/base.hpp"
#include "core/bot_ai.hpp"
#include "core/bots.hpp"
#include "core/game_rules.hpp"
#include "core/planes.hpp"
#include "core/seats.hpp"
#include "core/targeting.hpp"
#include "core/waves.hpp"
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

// --- The enemies' levels (#432) ---

TEST_CASE("A new enemy plane type starts at level 1, and its pilots rise 1.5 levels a wave") {
    const Rules r;
    const int every = r.wave.tier_every;
    REQUIRE(every == 3);
    const auto level = [&](PlaneId type, int wave) {
        return type_level(r.skill, type, wave, every);
    };
    // Every nation's line, the owner's table: step k first comes in wave 3k + 1.
    for (const Nation n : {Nation::US, Nation::UK, Nation::Germany, Nation::Japan}) {
        const FighterLine line = fighter_line(n);
        for (std::size_t k = 0; k < line.size(); ++k) {
            const int first = 3 * static_cast<int>(k) + 1;
            CAPTURE(std::string(plane_type(line[k]).name));
            REQUIRE(enemy_steps(first, every, static_cast<int>(line.size())).hi ==
                    static_cast<int>(k)); // it does come then,
            CHECK((first == 1 || enemy_steps(first - 1, every, static_cast<int>(line.size())).hi <
                                     static_cast<int>(k))); // and not before
            for (const auto& [wave, want] :
                 {std::pair{1, 1.0f}, std::pair{2, 2.5f}, std::pair{3, 4.0f}, std::pair{4, 5.5f},
                  std::pair{5, 7.0f}, std::pair{6, 8.5f}}) {
                CHECK(level(line[k], first + wave - 1) == doctest::Approx(want));
            }
        }
        // The last stays: level 10 from its 7th wave on.
        const int last = 3 * static_cast<int>(line.size() - 1) + 1;
        CHECK(level(line.back(), last + 6) == doctest::Approx(10.0f));
        CHECK(level(line.back(), last + 60) == doctest::Approx(10.0f));
    }
}

TEST_CASE("Pilots of one type in one wave are mixed, up to a level either way") {
    const Rules r;
    Rng rng{7};
    const PlaneId type = fighter_line(Nation::Germany)[2]; // first in wave 7
    float lo = 100.0f;
    float hi = 0.0f;
    for (int i = 0; i < 500; ++i) {
        const float level = pilot_level(r, type, 9, rng); // its 3rd wave: level 4 on average
        lo = std::min(lo, level);
        hi = std::max(hi, level);
        // Its first wave: never below level 1.
        CHECK(pilot_level(r, type, 7, rng) >= kWorstLevel);
    }
    CHECK(lo >= 3.0f);
    CHECK(lo < 3.2f);
    CHECK(hi <= 5.0f);
    CHECK(hi > 4.8f);
}

TEST_CASE("The waves send each pilot at its type's level, whichever nations it's from") {
    // Wave 8 of a network game against Germany and Japan: steps 2 and 3 of each line, in their
    // 5th and 2nd waves (levels 7 and 2.5).
    Rules r;
    for (int s = 0; s < 2; ++s) {
        r.add_fit(Fit{PlaneId::P36A, Outfit{}});
    }
    std::array<int, 2> seen{};
    for (std::uint64_t seed = 1; seed <= 12; ++seed) {
        World w;
        start_seats(w, r, 2, 0b11u);
        w.rng = Rng{seed};
        w.match.rules.enemy_nations = kEnemyGermany | kEnemyJapan;
        w.waves = start_waves(r, Nation::Germany, 8);
        for (int t = 0; t < 12 * kTicksPerSecond; ++t) {
            step(w, std::vector<InputCommand>(2), r);
        }
        for (const Pilot& p : w.pilots) {
            const auto type = static_cast<PlaneId>(w.bodies[static_cast<std::size_t>(p.body)].type);
            const int k = line_step(type);
            REQUIRE((k == 1 || k == 2));
            CAPTURE(std::string(plane_type(type).name));
            const float want = k == 1 ? 7.0f : 2.5f;
            CHECK(p.skill.level >= want - 1.0f);
            CHECK(p.skill.level <= want + 1.0f);
            ++seen[static_cast<std::size_t>(k - 1)];
        }
    }
    CHECK(seen[0] > 5);
    CHECK(seen[1] > 5);
}

TEST_CASE(
    "The SOS escort keeps going by the wave, and an enemy sees as far ahead as it did (#432)") {
    Rules r;
    r.wave.first_s = 1e6f; // no enemy about
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, 14400.0f, 14400.0f, 0.0f));
    w.bodies[0].z = 300.0f;
    w.bodies[0].speed_u_s = 150.0f;
    w.waves.current = 7;
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r));
    InputCommand open;
    open.throttle = static_cast<std::int8_t>(kAxisFull);
    for (int t = 0; t < static_cast<int>((r.base.sos_escort_s + 1.0f) * kTicksPerSecond); ++t) {
        step(w, std::array{open}, r);
    }
    int escorts = 0;
    for (const Pilot& p : w.pilots) {
        escorts += p.friendly ? 1 : 0;
        if (p.friendly) {
            CHECK(p.skill.aim_error_deg == skill_of(r.ai, 7).aim_error_deg);
            CHECK(p.skill.turn == 1.0f); // as able as ever,
            CHECK(p.skill.track == 0.0f);
            CHECK(p.skill.judge == 0.0f); // and firing by its own aim
        }
    }
    CHECK(escorts == r.base.escorts);
    // An enemy's collision look-ahead grows with its level as it did with the wave.
    CHECK(enemy_skill(r, 1.0f).avoid_frac == doctest::Approx(skill_of(r.ai, 1).avoid_frac));
    CHECK(enemy_skill(r, 4.0f).avoid_frac == doctest::Approx(skill_of(r.ai, 4).avoid_frac));
    CHECK(enemy_skill(r, 10.0f).avoid_frac == doctest::Approx(1.0f));
}

namespace {

// Two players out in the middle of the map, seat 1 a kill ahead (the biggest threat), and an enemy
// turn-fighter of `level` `d` behind seat 0, flying its way: the nearer of the two.
World hunted(Rules& r, float level, float d) {
    r.fits.clear();
    r.fitted.clear();
    for (int s = 0; s < 2; ++s) {
        r.add_fit(Fit{PlaneId::P36A, Outfit{}});
    }
    World w;
    start_seats(w, r, 2, 0b11u);
    for (Body& b : w.bodies) {
        b.x = 14400.0f;
        b.y = 14400.0f;
        b.z = 300.0f;
        b.heading_deg = 0.0f;
    }
    w.bodies[1].x += 1500.0f;
    w.seats[1].score.fighters = 1;
    spawn_fighter(w, r, PlaneId::Bf109B, Style::Turn, enemy_skill(r, level), 14400.0f, 14400.0f - d,
                  300.0f, 0.0f);
    return w;
}

} // namespace

TEST_CASE("A poor enemy goes for the nearest player, the best for the biggest threat (#432)") {
    const auto picks = [](float level) {
        Rules r;
        std::array<int, 2> got{};
        for (std::uint64_t seed = 1; seed <= 40; ++seed) {
            World w = hunted(r, level, 600.0f);
            Pilot p = new_pilot(2, Style::Turn, enemy_skill(r, level), w.rng = Rng{seed});
            static_cast<void>(ai_command(p, w, r, w.rng));
            REQUIRE((p.target == 0 || p.target == 1));
            ++got[static_cast<std::size_t>(p.target)];
        }
        return got;
    };
    CHECK(picks(1.0f)[0] == 40);  // the nearer, every time
    CHECK(picks(10.0f)[1] == 40); // the threat, every time
    const auto middling = picks(5.0f);
    CHECK(middling[0] > 5); // some of each between
    CHECK(middling[1] > 5);
}

TEST_CASE(
    "A level 1 enemy soon breaks off its attack and flies clear; a good one presses it (#432)") {
    // Seat 0 flies straight on, the enemy close behind: how much of 20 s it spends flying clear.
    const auto clear_s = [](float level) {
        Rules r;
        World w = hunted(r, level, 200.0f);
        w.bodies[0].unhurt = true;
        w.bodies[1].unhurt = true;
        w.seats[1].score.fighters = 0;
        w.seats[0].score.fighters = 1; // it's after seat 0, however it picks
        int ticks = 0;
        for (int t = 0; t < 20 * kTicksPerSecond; ++t) {
            step(w, std::vector<InputCommand>(2), r);
            REQUIRE(w.pilots.size() == 1u);
            ticks += w.pilots[0].clear_s > 0.0f ? 1 : 0;
        }
        return static_cast<float>(ticks) * kTickSeconds;
    };
    CHECK(clear_s(1.0f) > 6.0f);
    CHECK(clear_s(4.0f) == 0.0f);
    CHECK(clear_s(10.0f) == 0.0f);
}

TEST_CASE("A level 1 enemy fires when it thinks it's lined up, a level 10 when it is (#432)") {
    // Close behind seat 0, its nose off by `off_deg`: of 200 fresh looks, how many it fires in, and
    // in how many of those a round would hit.
    const auto looks = [](float level, float off_deg) {
        Rules r;
        World w = hunted(r, level, 150.0f);
        w.seats[0].score.fighters = 5;
        w.bodies[2].heading_deg = off_deg;
        std::pair<int, int> out{0, 0};
        for (int i = 0; i < 200; ++i) {
            Pilot p = w.pilots[0];
            p.look_s = 0.0f;
            if (ai_command(p, w, r, w.rng).guns) {
                ++out.first;
                out.second +=
                    aim_on(r, w.bodies[2], w.bodies[0], HeightRule::Forgiving).on_target ? 1 : 0;
            }
        }
        return out;
    };
    const auto poor = looks(1.0f, 9.0f);
    CHECK(poor.first > 20);  // 9 degrees off, it fires now and then,
    CHECK(poor.second == 0); // for nothing
    CHECK(looks(10.0f, 9.0f).first == 0);
    CHECK(looks(10.0f, 0.0f).first == 200);
}

TEST_CASE(
    "The better an enemy, the more it hits; the middle about as today's best (a measure, #432)") {
    // Four Seasoned Hunters in P-36As against waves from 7 with every enemy at one level, 6
    // minutes, seeds 1-3: the hits they take. Built (MSVC), 48 seeds: level 1 102, 5 330, 10 401;
    // 379 from the pilots of before (skill_of, at their best from wave 7).
    const auto taken = [](float level) {
        int hits = 0;
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            Rules r;
            for (int s = 0; s < 5; ++s) {
                r.add_fit(Fit{PlaneId::P36A, Outfit{}});
            }
            World w;
            start_seats(w, r, 5, 0b11111u);
            w.rng = Rng{seed};
            for (int s = 1; s < 5; ++s) {
                seat_bot(w, r, s, BotSetup{BotBehaviour::Hunter, BotSkill::Seasoned, 0});
            }
            w.bodies[0].unhurt = true;
            w.waves = start_waves(r, Nation::Germany, 7);
            std::size_t known = 0;
            for (int t = 0; t < 360 * kTicksPerSecond; ++t) {
                std::vector<InputCommand> cmds(5);
                cmds[0].turn = 40;
                fly_bots(w, r, cmds);
                step(w, cmds, r);
                for (; known < w.pilots.size(); ++known) {
                    Pilot& p = w.pilots[known];
                    p.skill = level > 0.0f ? enemy_skill(r, level) : skill_of(r.ai, 7);
                    p.picks_well = w.rng.next_float() < p.skill.choice; // settled as it came
                }
                for (const Event& e : w.events) {
                    hits += e.kind == EventKind::RoundHitPlane && e.who >= 0 && e.who < 5 ? 1 : 0;
                }
            }
        }
        return static_cast<float>(hits) / 3.0f;
    };
    const float worst = taken(1.0f);
    const float middle = taken(5.0f);
    const float best = taken(10.0f);
    const float before = taken(0.0f);
    MESSAGE("hits taken: level 1 " << worst << ", 5 " << middle << ", 10 " << best << "; before "
                                   << before);
    CHECK(best > worst * 2.0f); // the spec: 2.5 times (looser here, over 3 seeds)
    CHECK(middle > worst * 1.3f);
    CHECK(middle > before * 0.65f); // within 15% over many
    CHECK(middle < before * 1.35f);
}
