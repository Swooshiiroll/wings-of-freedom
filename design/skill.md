# Skill: one ladder for every fighter pilot (#432)

How well an AI pilot shoots, flies and chooses. Designed with the owner over four rounds
(2026-12-22) and confirmed the same day; the full spec is #432. Points marked *(proposed)* there were
Claude's, and the owner said yes to them with the rest.

**Built** in two pull requests: the ladder and the bots, then the enemies.

## Why

Measured with fixed seeds, seven Hunters in P-12Es alone for 6 minutes, before this:

- The bots' four skills played almost the same: 46, 54, 56 and 53 kills, the Ace below the Veteran.
- A Rookie never wasted a shot, as every bot fired only when the targeting gauge said it would hit.
- Some duels never finished: a P-40E and a Bf 109F-4 circled out the 2 minutes in 2 of 3.

## The ladder

- **Ten levels,** 1 the worst and 10 the best (owner). A pilot can be between two, as most enemies are.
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
  | **An enemy** presses an attack for | 2 s | 40 s | 80 s | 200 s |

  Maneuver, the stalemate, the chase, helping and noticing are the bots' only. The rest is everyone's.

### Shooting

- **Reading its shot right,** it fires only when a round would hit, by the gauge's sum (its
  target taken to fly straight on, #468).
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

## The enemies

- **A new plane type starts at level 1** (owner): the first pilots in it are the worst, and their
  average rises **1.5 levels a wave** (`skill.wave_step`).
- **Pilots in one wave are mixed** (owner): each is up to a level above or below the average
  (`skill.wave_mix`), never past 1 or 10.
- A type is around for 6 waves (`wave.tier_every`):

  | The type's wave | 1st | 2nd | 3rd | 4th | 5th | 6th |
  |---|---|---|---|---|---|---|
  | Average level | 1 | 2.5 | 4 | 5.5 | 7 | 8.5 |

- **The last type in a line** stays, and reaches level 10 in its 7th wave.
- **It comes from the wave number and the type's place in its nation's line** (`type_level`,
  `core/waves`), so nothing new is saved or sent, and several enemy nations each follow it. An
  escort of a raid goes by its own type.
- **Shooting:** an enemy misreading its shot fires with its nose within 6° of its own aim
  (`skill.enemy_cone_deg`; it was 5° for all). Reading it right, only when a round would hit.
- **Breaking off:** a level 1 presses an attack for 2 s, then flies clear for 7 s (`skill.clear_s`).
- **Choosing:** a poor enemy goes for the nearest player, a good one for the biggest threat (the most
  kills). Each settles which it is as it arrives. The SOS escort comes first for every one.
- **Nothing is shown to the player** (owner).
- **As before:** flak and the bombers' gunners sharpen by the wave, up to wave 7, and the SOS escort
  flies by it too (`skill_of`, `core/ai`). An enemy fighter's rear gunner aims as well as its pilot.
- **How far ahead an enemy sees a collision** grows with its level as it did with the wave: half at
  level 1, all of it from level 6 (`ai.avoid_*`).
- **The practice range's** rookie, regular, veteran and ace are levels 1, 4, 7 and 10.

### Not on the ladder

- **The collision look-ahead:** the bots' own, the same at every level (owner, #375).
- **How soon a bot notices an attacker** is on it, with #375's numbers unchanged.

## Measured (2026-12-22, MSVC)

Seven bots alone for 6 minutes in P-12Es against Germany from wave 1, an average of 32 runs. The
limited versions in `tests/test_bots.cpp` and `tests/test_skill.cpp` keep the order and the gaps.

| | Rookie | Seasoned | Veteran | Ace |
|---|---|---|---|---|
| Hunters' kills, against the old enemies | 19.0 | 37.3 | 47.4 | 57.0 |
| **Hunters' kills, with the enemies on the ladder** | **20.9** | **42.0** | **49.9** | **58.3** |
| Wingmen's kills | 14.5 | 30.2 | 32.3 | 37.7 |
| Of the Hunters' rounds, hits | 17% | 29% | 52% | 77% |
| Hunters lost | 12.7 | 8.4 | 5.8 | 5.0 |
| P-40E against a Bf 109F-4, finished in 2 min | 22% | 29% | 99% | 100% |

- **An Ace gets 2.8 times a Rookie's kills** (owner: about 3 times). Kills top out near 58, as the
  waves only come so fast.
- **Seasoned is back near its strength before #429's harder-hitting guns** (about 38; owner).

How dangerous the enemies are: the hits four Seasoned Hunters take in 6 minutes, over 48 runs.

| Every enemy at | From wave 7 (P-36A) | From wave 16 (P-40E) |
|---|---|---|
| Level 1 | 102 | 179 |
| Level 5 | 330 | 348 |
| Level 10 | 401 | 369 |
| Before (at their best from wave 7) | 379 | 323 |

And whole runs, each type at its own level:

| From wave | 1 | 7 | 16 | 31 |
|---|---|---|---|---|
| Before | 447 | 379 | 323 | 191 |
| Now | 299 | 310 | 323 | 189 |

- **Before, skill hardly showed:** level 1 and level 7 pilots landed 441 and 446.
- **The first waves are easier than they were, the later ones about the same.** It follows from new
  types starting at level 1: in wave 1 everyone is new.

## Open questions

None for the bots. The enemies' levels are specced in #432.
