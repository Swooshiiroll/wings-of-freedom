# Crash sites

Written from the owner's seven design rounds (2026-12-03). Issues: #236 (this doc), #237 (A: the
wreck), #238 (B: fire and smoke), #239 (C: collision falls and the death-screen wait). Numbers
marked **(start)** are tuning values, tuned by playtest.

## Purpose

A plane that hits the ground used to leave a half-second smooth fireball and a dark disc that
faded in 30 s, and then it was gone. A plane destroyed in a mid-air collision blew up in the air
and vanished. The owner asked for **crash sites**: where a plane goes down, a wreck stays, so the
battlefield shows where the fights were.

- **Scenery only.** A crash site does nothing in play: it doesn't block, hurt or score.
- **Every plane that hits the ground** leaves one: enemy fighters and bombers, your escort, and
  yours (you mostly see yours behind the death screen).

## Scope

- **In:** the wreck, its burnt patch and strewn bits, the impact (reusing the bombs' pixel blast
  and shake), the wreck's fire and charring, the black smoke column, collisions that make the
  broken plane fall instead of vanish, and the death screen waiting a moment.
- **Out for now (see Open questions):** water, roads, towns and buildings, wrecks as gameplay,
  crash sounds.
- **Not changed:** how planes fall (the crash styles, `damage.md`), what a crash costs the pilot
  or the score, or the loss messages.

## The wreck

A **crumpled whole plane**: its own model in its own paint (the planes' blocks, `core/raster`),
turned to the heading it crashed on, bent and smashed. The wreck's look depends on the **crash
angle**, how steeply the nose pointed down at impact:

| Look | Angle **(start)** | Pose | Behind it |
|---|---|---|---|
| Steep | over 50° | nose buried, tail sticking up, wings crumpled | nothing |
| Middle | 20° to 50° | nose dug in, tail low, wings bent | a few bits, close |
| Shallow | under 20° | flat on its belly, propeller bent, wings bent | a trail of bits |

- **Parts lost in the air stay missing.** A wing shot off, or a tail cut loose, is not on the
  wreck either. A twin has both engines.
- **Strewn bits:** the shallower the crash, the more bits and the farther they lie: 6 to 10 over
  two to three plane lengths for a very shallow one, fewer and closer as it steepens, none for a
  steep one. One or two may be big (a wheel, a propeller, a piece of wing); the rest are small
  panels and fragments in the plane's colours. A jet has no propeller: its bits are panels, a
  tail fin and an intake lip.
- **Burnt patch:** scorched ground under and around the wreck, stays as long as the wreck does.
  The bits lie on clean ground. **No crater** (this isn't a bomb).
- **Size and look:** each plane's wreck is its own model, so a B-10B's is bigger than a P-26A's.
  Every wreck is drawn from a seed (its position and the tick it landed), so no two match and a
  screenshot repeats.
- **It lies on the ground,** so it shrinks with the ground as you climb, like a crater.

## The impact

The bombs' **pixel blast** (`bomb_effects.md`, `core/blast_fx`): a flash, a fireball cooling
through orange and red, dirt flecks, the smoke, sized by the plane (its blast radius scales with
the plane's size). It comes with the **view shake**: the view jolts a pixel or two for a third of
a second when it goes off within four times its radius of your plane, like a bomb's.

It replaces today's smooth crash fireball and the 30 s scorch disc (`look.scorch_fade_s`, which
goes).

## The fire

Lasts **2 minutes** (`look.wreck_fire_s` 120 **(start)**).

- **Starts at the engine(s):** both on a twin, the tail on a jet. It **spreads over the whole
  wreck** in the stages a burning plane has in the air: further at 3 s and 6 s, over everything at
  10 s (`burn_stage` in `core/raster.hpp`).
- **Stationary flames:** the in-air flames stream back in the airflow. On a wreck the flames
  **rise straight up** and lick over the broken blocks, in the same painted style, flickering at
  12 frames a second.
- **Burns fully, then dies down** toward 2 minutes: **the flames shrink all around**, everywhere
  at once (owner, 2026-12-03), until the fire fizzles out.
- **Charring:** the wreck starts in its own paint and **blackens over the 2 minutes**, from where
  the fire reached first (the engine) outward, ending as a burnt shell. It stays that way.
- **A plane already burning in the air** starts its wreck fire at the stage it had reached
  (owner, 2026-12-03).
- **Dying down** takes the last 30 s or so (`look.wreck_dying_s` **(start)**, the owner's pick of
  the shape: shrinking all around; the 30 s is a start value to tune).

## The smoke

A thick **black column**, dithered like the bombs' smoke (`core/dither.hpp`), rising from the
wreck and drifting a little, for **5 minutes** (`look.wreck_smoke_s` 300 **(start)**), thinning
only near the end. Visible from a distance, so you can see where wrecks are across the map.

## Lasting and the cap

- The wreck, its bits and its patch **stay for the sortie**: cleared when you land, restart or
  start a run, like bomb craters.
- Fire and smoke burn out on their own timers (2 and 5 minutes).
- At most **30** sites at once (`look.wreck_max` **(start)**). A new one over the limit starts the
  oldest fading, away over about 2 s.

## Mid-air collisions

A plane destroyed in a collision no longer vanishes in the air. As before, the one with the lower
total HP is the one broken, and the other takes what it had left (`flight.md`, Collisions).
Equal totals break both. What's new: the broken plane **loses the part nearest the other plane**,
and falls by that part's rule, then crashes and leaves a wreck.

| Part struck | What follows |
|---|---|
| Wing | the wing-spin fall |
| Tail | the tail flip |
| Cockpit | the pilot is killed (the pilot fall) |
| Fuselage | it breaks behind the wing and the tail goes: the tail flip |
| Engine **only** | the engine rules as before: your plane **glides**, an enemy with no engine left **falls** nose first, a twin with one engine left **flies on** |

- **Nearest part:** the line from the other plane to this one is run through the plane's hit
  zones (`core/hitbox.hpp`, `plane_hit`) to find the part it touches. A collision always breaks
  the part it touched; there are no random odds (unlike a bullet's `strike_part`).
- **Kills** are counted as before, when a plane starts going down (`world.cpp`), so the kill
  credit rules don't change.
- **The loss message** stays COLLISION (`damage.md`, #142).
- **Practice drones** don't collide, as before.

## Your crash and the death screen

After **every** crash of yours (shot down, a collision, or flying into the ground), the death
screen **waits about 1.5 s** (`look.death_wait_s` 1.5 **(start)**), so you see your plane burning
on the ground. During the wait **the battle goes on**: enemies fly, bombs fall, fires burn. The
battle stops when the death screen comes up, as now.

Leaving the battle area, or getting home, doesn't wait.

## Interactions

- **Damage, scoring, the dashboard** are untouched. The wreck's parts come from the body's part
  masks and fire stage when it lands.
- **Bombs:** a bomb's crater and a crash's patch can overlap; both are drawn, the patch under the
  wreck.
- **Saved data:** none. `tuning.txt` gains keys, and its format number goes up in each pull
  request (look.wreck_max, wreck_steep_deg, wreck_shallow_deg; look.wreck_fire_s, wreck_dying_s,
  wreck_smoke_s; look.death_wait_s).
- **Co-op:** each client draws sites locally from what happened (the plane's type, position,
  heading, angle, lost parts and fire stage when it landed), with seeds from position and tick, so
  every client sees the same wreck. Only the shake follows your own plane.
- **Settings:** none. The view shake isn't switchable, as a bomb's isn't.
- **The secret F-22** leaves wrecks like any plane, and stays off the mock-up sheet.

## Built in three steps, after a mock-up

1. **A mock-up first** (the owner's choice): a `--crash-sheet out/crash.png` tool that saves each
   plane's wreck in the three looks, one with a lost wing, the burnt patch and bits, the fire and
   charring at several ages, the smoke at several ages and the impact frame by frame. The owner
   approves the look. Nothing is in the game yet.
2. **Then the game,** as three stacked pull requests, so one test build carries all of them:
   - **A (#237):** the wreck, its patch and bits, the pixel blast and shake, the cap of 30.
   - **B (#238):** the fire, the charring and the smoke column.
   - **C (#239):** collision falls and the death-screen wait.

## Acceptance

- The owner approves the mock-up sheet.
- **Tests:** the angle picks the look at 20° and 50°; a crumpled wreck has its nose lowest in
  Steep and its tail highest, and lost parts are missing; bits are repeatable, none in Steep and
  more and farther as it gets shallower; the patch is repeatable; the field caps at 30 and fades
  the oldest; the fire starts at the engines and covers the wreck by 10 s and is out at 120 s;
  the char darkens over time; the smoke is black and gone at 300 s; the blast scales with the
  plane; a collision breaks the nearest part and the fall follows the table; engine-only keeps the
  glide rules; equal totals break both; a kill is counted once; the death screen waits for
  `death_wait_s`.
- Looked at in a `--shot` at close, medium and far zoom, for a steep and a shallow crash, and
  with the CI Linux build run offscreen on LX.

## Open questions

- **Water:** a crash into a river or lake should splash and sink, not leave a wreck on the
  ground. It waits for map layouts to draw water (#203).
- **Roads, towns and buildings:** whether a wreck sits on or smashes into them waits for the raised
  buildings (#204).
- **Wrecks as gameplay:** a downed pilot to rescue, a wreck to strafe, a mission objective. Not
  designed. The sites are built so a later feature can use them (each knows its plane, position
  and age).
- **Sound:** an impact, and fire crackling on a wreck, from v0.3 (`sound.md`).
- **Many sites:** a long Escalation run may want more or fewer than 30 sites, and a shorter
  smoke, if it clutters the view. Tuned by playtest.
