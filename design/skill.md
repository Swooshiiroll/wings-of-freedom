# Skill: one ladder for every fighter pilot (#432)

How well an AI pilot shoots, flies and chooses. Designed with the owner over four rounds
(2026-12-22) and confirmed the same day; the full spec is #432. Points marked *(proposed)* there were
Claude's, and the owner said yes to them with the rest.

**Built so far:** the ladder and the bots. **To come, in its own pull request:** the enemies (a new
plane type starts at level 1). Until then enemy pilots aim and react by the wave, as before
(`skill_of`, `core/ai`).

## Why

Measured with fixed seeds, seven Hunters in P-12Es alone for 6 minutes, before this:

- The bots' four skills played almost the same: 46, 54, 56 and 53 kills, the Ace below the Veteran.
- A Rookie never wasted a shot, as every bot fired only when the targeting gauge said it would hit.
- Some duels never finished: a P-40E and a Bf 109F-4 circled out the 2 minutes in 2 of 3.

## The ladder

- **Ten levels,** 1 the worst and 10 the best (owner). A pilot can be between two (an enemy's will be).
- **The bots' four skills are fixed levels** (owner: the names stay): Rookie 1, Seasoned 4, Veteran 7,
  Ace 10 (`bots.*_level`).
- **Each number has a mark at levels 1, 4, 7 and 10,** and a straight line between them
  (`core/skill`, `SkillParams`; tuning `skill.<name>_1`, `_4`, `_7`, `_10`). All are (start) values:

  | | 1 (Rookie) | 4 (Seasoned) | 7 (Veteran) | 10 (Ace) |
  |---|---|---|---|---|
  | **Shooting:** aim off by up to, each way | 11° | 8.5° | 6° | 1° |
  | Looks at its target again every | 0.7 s | 0.5 s | 0.4 s | 0.1 s |
  | Reads its shot right, of its looks | 0% | 10% | 35% | 100% |
  | **Flying:** of a full turn, it dares | 45% | 65% | 82% | 100% |
  | Starts to ease off behind its target at | 60 u | 140 u | 220 u | 250 u |
  | Turns with a target in reach, not after it | 0% | 0% | 20% | 100% |
  | Maneuver when the turn is past | 60° | 30° | 20° | 10° |
  | Lets go of it below (× stall speed) | 1.05 | 1.2 | 1.3 | 1.4 |
  | Nose down to win speed back | 0° | 0° | 4° | 6° |
  | Gets out of a stalemate after | never | never | 8 s | 4 s |
  | **Choosing:** picks its target well | 0% | 40% | 80% | 100% |
  | Chases without a shot for | 8 s | 25 s | 60 s | 120 s |
  | Sees its player is under attack after | 3 s | 1 s | 0.3 s | at once |
  | Notices an enemy on its own tail after | 2 s | 1 s | 0.6 s | 0.3 s |

### Shooting

- **Reading its shot right,** it fires only when a round would hit, by the gauge's own sum.
- **Misreading it,** it fires when it *thinks* it's lined up: its nose within 3° (`skill.think_deg`)
  of where its own aim says, however far off that is. Most of those miss, and it doesn't take a good
  shot it hasn't seen. So a Rookie wastes its rounds.

### Flying

- **Clumsy:** a low level never turns as hard as its plane can, and eases off too late behind a
  target, so it turns wide and overshoots. Out of a collision's way, and back from the edge, every
  level turns as hard as it can.
- **Turning with its target.** A nose that only follows a turning enemy trails it by about 7°, for
  good. Two planes that turn alike then circle without a shot: that was the stalemate. A good pilot
  turns *with* the target, ahead of it, and has its shot.
- **Out of a stalemate** (owner: a Veteran or an Ace, never a Rookie or a Seasoned). After circling
  its target without a shot, it slows and pulls harder to cut inside for 4 s, then lets the turn go,
  nose down, to win its speed back for 3 s, by turns. Turning with the target does most of the work;
  this finishes more: over 2,448 duels between 408 pairings of planes, a Veteran's unfinished fights
  went from 9.6% to 6.6%, an Ace's from 4.1% to 1.3%.
- **Maneuver stays the players' and the bots'.** Enemies never use it (owner, #375).

### Choosing

- **Picking well** is #375's rules (`bots_and_rules.md`): a threat to a player or a bot first, then
  the best shot. **Picking badly** is the nearest enemy.
- **It tires of a chase:** after so long without a shot it tries another enemy, if one is up.
- **A Wingman** of a low level is late to see an enemy attacking its player.

### Not on the ladder

- **The collision look-ahead:** the bots' own, the same at every level (owner, #375).
- **How soon a bot notices an attacker** is on it, with #375's numbers unchanged.

## Measured (2026-12-22, MSVC)

Seven bots alone for 6 minutes in P-12Es against Germany from wave 1, an average of 32 runs. The
limited versions in `tests/test_bots.cpp` keep the order and the gaps.

| | Rookie | Seasoned | Veteran | Ace |
|---|---|---|---|---|
| Hunters' kills | 19.0 | 37.3 | 47.4 | 57.0 |
| Wingmen's kills | 13.3 | 28.3 | 31.5 | 38.6 |
| Of the Hunters' rounds, hits | 19.5% | 31% | 52% | 74% |
| Hunters lost | 13.9 | 11.4 | 8.1 | 7.5 |
| P-40E against a Bf 109F-4, finished in 2 min | 22% | 29% | 99% | 100% |

- **An Ace gets 3.0 times a Rookie's kills** (owner: about 3 times). Kills top out near 57, as the
  waves only come so fast.
- **Seasoned is back at its strength before #429's harder-hitting guns** (about 38; owner).

## Open questions

None for the bots. The enemies' levels are specced in #432.
