# Bomb, blast and crater look

Written from the owner's three design rounds (2026-12-02). Issues: #220 (this doc), #221 (the
bomb), #222 (the blast), #223 (the crater). Numbers marked **(start)** are tuning values.

## Purpose

A bomb used to be a 3 x 2 pixel dark rectangle, its blast a half-second smooth flash with a grey
disc and an orange ring, and its crater two see-through dark discs fading in 30 s. None of it was
in the game's pixel style. The owner asked for a bomb that looks like a general-purpose bomb, a new
explosion animation, and a new crater.

## Scope

- **In:** the falling bomb, its explosion, and the crater it leaves.
- **Out for now ("planes later"):** flak bursts keep their look. Plane crashes were left out too,
  and now use the new blast: see `crash_sites.md` (#236). The blast is written so a crash can use
  it: it takes a radius, a position and a seed, nothing about bombs.
- **Not changed:** what a bomb does. The fall, the blast radius and damage (`flight.md`, Bombs),
  the impact marker and the bomb's shadow stay as they are.

## The bomb

A blocky original model, baked by the same baker as the planes and the raised buildings
(`core/raster`), one shape per nation, scaled by the bomb's weight.

| | US | Germany |
|---|---|---|
| Style | AN-M general purpose | SC (Sprengbombe, cylindrical) |
| Body | fat teardrop, length about 3.2 times its width | slimmer, about 4.2 times |
| Nose | rounded | long and pointed |
| Tail | short cone inside a square box fin | longer cone, cross fins inside a ring |
| Colour | olive drab, yellow nose band | dark grey, lighter grey fins |

- **Size:** drawn bigger than real so it can be read: **6 u** long for a 100 lb bomb, about 8 px
  across the view (`look.bomb_px`, 8 **(start)**). It scales with the cube root of the weight, like
  the blast: about 5 px for 10 kg, about 14 px for 500 lb and 250 kg.
- **Turning:** the nose follows the bomb's path **as seen**, as a falling plane's does. The model's
  own height is drawn taller than altitude, so the seen angle is shallower than the real one: a
  bomb falling at 44 degrees shows about 18 degrees nose-down. It leaves the plane nose-forward and
  tips over as gravity bends its path. Poses are baked on first use and cached.
- **Nation:** the dropping plane's. Heavier bombs are bigger, not different.

## The blast

All in the dithered pixel style of the smoke and fire (`core/dither.hpp`): hard pixels, never
see-through. Everything scales with the blast radius R (100 lb: 20 u).

| Time | What |
|---|---|
| 0 to 0.1 s | A white-yellow flash, a disc of 0.55 R |
| 0 to 1 s | A fireball growing to about 0.6 R and rising a little: yellow at the core, orange, red, then dark red as it thins into smoke |
| 0 to 0.9 s | **Dirt flecks**: about 10 + R/2 dark soil pixels thrown out of the fire on arcs that peak near 0.8 R and land inside 0.9 R |
| 0 to 0.5 s | A faint **ring** on the ground running out to R (the damage radius), dithered, thinning as it goes |
| 0.15 to 4 s | A **smoke column** of dark puffs rising to about 1.2 R and spreading, from black through grey, thinning to nothing at 4 s |

- **Shake:** when a blast lands within 4 R of the player's plane (owner, 2026-12-03: 2 R was too short), the view jolts by 1 to 2 px for
  about a third of a second, more for a closer or heavier blast. Players only, like the stall
  warning's pixel shake.
- Effects age with the simulation's ticks, so a screenshot is repeatable.

## The crater

A **dug pit with a raised rim**, drawn flat on the ground (the 30-degree view makes it a 2:1
ellipse), in pixels:

- a dark pit, with its upper-left wall in shadow;
- a ring of lighter, fresh earth around it, lit from the upper left like everything else;
- a halo of scorch streaks, and a few dirt flecks lying around it.

Size: the pit is about 0.3 R across its radius, the rim reaches 0.4 R and the scorch 0.55 R.

- **Lasting:** a crater stays for the whole sortie: it is cleared when you land, restart or start
  a run. At most **60** at once (`look.crater_max`, **(start)**): past that, the oldest fades away
  over about 2 s. A ripple of bombs makes a line of craters.
- **Crashes** leave a crash site instead of a scorch mark (`crash_sites.md`), a wreck and a burnt
  patch rather than a crater, so `look.scorch_fade_s` goes.

## Interactions

- **Damage and the dashboard** are untouched. The BLST lamp and the own-blast rules are as before.
- **The bomb sight** (the white ring) is untouched.
- **Saved data:** none. `tuning.txt` gains two keys and its format number goes up.
- **Co-op:** the effects are drawn locally from the simulation's events and know nothing about
  who owns the camera, except the shake, which follows your own plane.

## Built in two steps

1. **A mock-up first** (the owner's choice): the pure code and a `--bomb-sheet` tool that saves
   one picture of each nation's bomb at three sizes and in several poses, the blast frame by frame
   for a 100 lb bomb, and the crater at three sizes. The owner approves the look. Nothing is in the
   game yet.
2. **Then the game:** the bomb (#221), the blast and shake (#222) and the crater (#223), as three
   stacked pull requests, so one test build carries all of them.

## Acceptance

- The owner approves the mock-up sheet.
- Tests: the two models differ and scale with weight; the nose follows the seen path; the fireball
  grows, cools and ends in about a second; the smoke is gone by 4 s; flecks are repeatable and land
  inside the radius; the shake falls off with distance; the crater is repeatable and its rim is
  lighter on the lit side; the crater list caps at 60 and fades the oldest.
- A bombing run is checked at the three zoom levels, and a low drop for the ring and the shake.

## Open questions

- **Water:** a bomb on a river or lake should splash, not leave a crater. It waits for map layouts
  to draw water (#203); until then every bomb cratering is harmless.
- **Roads, towns and buildings:** whether a crater should look different on them, and whether a
  building is damaged, waits for the raised buildings (#204).
- **Plane crashes** adopt the new blast: answered in `crash_sites.md`. **Flak** adopting it is
  still open.
- **Sound:** a bomb's whistle and its blast, from v0.3 (`sound.md`).
