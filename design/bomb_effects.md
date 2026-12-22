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

| | US | Germany | UK (#250, mock-up) |
|---|---|---|---|
| Style | AN-M general purpose | SC (Sprengbombe, cylindrical) | 250 lb GP (Mk IV, late 1930s) |
| Body | fat teardrop, length about 3.2 times its width | slimmer, about 4.2 times | a teardrop, fattest just behind the nose, about 3.7 times |
| Nose | rounded | long and pointed | bluntly rounded |
| Tail | short cone inside a square box fin | longer cone, cross fins inside a ring | long cone, four fins in a round drum no wider than the body |
| Colour | olive drab, yellow nose band | dark grey, lighter grey fins | buff yellow, red nose band, light green body band |

- **Size:** **a little bigger than real** against the planes (owner, 2026-12-09, #305: "Realistic
  size. Adjust scaling so they at least stay visible", then "We can make them a little bigger").
  Real, a 100 lb bomb is the AN-M30's 40.4 in on the planes' scale (1.3 ft per u), **2.6 u**,
  about 3.5 px across the view; it's drawn **4.5 px** (`look.bomb_px`, 4.5 **(start)**, 3.4 u).
  It scales with the cube root of the weight, like the blast, which matches real bombs closely
  (the SC 1800 comes out 8.9 u against its real 3.5 m). Drawn: 10 kg held up to 3 px (below), about
  8 px for 500 lb and 250 kg, and 15 px for the Ju 87D's 1,800 kg bomb, about two-fifths of the
  plane (real, under a third).
  - *(Until #305 it was drawn bigger than real so it could be read: 6 u, about 8 px, for 100 lb.
    Then the Stuka's 1,800 kg bomb was two-thirds as long as the plane.)*
- **Never too small to see:** no bomb is drawn shorter than `look.bomb_min_px` (3 px
  **(start)**), at any size step, so small bombs and bombs far below you stay visible. Only the
  length is held up; the bomb keeps its shape.
- **The thin parts' lines (#300):** a real-size bomb is under a pixel across, so it's drawn with
  the 1 px lines thin parts get. Without them the slim German and British bombs vanished at some
  angles (owner, 2026-12-09, #305). Every pose of every bomb shows at least 8 pixels, its outline
  included. *(In #300, when bombs were drawn bigger, they kept none, to look as approved.)*
- **Turning:** the nose follows the bomb's path **as seen**, as a falling plane's does. The model's
  own height is drawn taller than altitude, so the seen angle is shallower than the real one: a
  bomb falling at 44 degrees shows about 18 degrees nose-down. It leaves the plane nose-forward and
  tips over as gravity bends its path. Poses are baked on first use and cached.
- **Nation:** the dropping plane's. Heavier bombs are bigger, not different. A nation without its
  own bomb yet (Italy, the USSR) drops the US one.
- **Smooth fall** (#324): a bomb and its shadow are drawn partway between the simulation's ticks,
  as the planes are (`bomb_between`, `core/weapons.hpp`). Drawn at the tick itself, a bomb jumped
  ahead of the view, which glides between ticks, by up to a tick's flight (about 6 px at 400 mph),
  so it jittered and darted along your path. When the run is over the world waits, and it's drawn
  as its last tick left it (before, the view, planes and bombs rocked by a tick's flight there).

### The UK's bomb (#250)

The British 250 lb GP bomb of the late 1930s, the one the Heyford and the Blenheim I carried. A
mock-up on `--bomb-sheet` for the owner's approval, in the same sizes and poses as the other two.

- **Shape:** British bombs were "highly streamlined" (OP 1665): a cast body fattest just behind a
  blunt rounded nose, tapering into a sheet-steel tail cone nearly as long as the body, with four
  fins held by a **cylindrical strut** (a drum) at the back. The drum is as wide as the body (tail
  width 10.2 in, body 10.2 in), so unlike the US box fin and the German ring nothing sticks out.
  Real figures (Mk IV): 56.0 in overall, body 25.6 in, tail 27.7 in, 10.2 in across, 230 lb; the
  Mk I-III were 54.2 in overall, body 28 in, 10.3 in across.
- **Model:** built 6 u long at 100 lb like the others (drawn smaller since #305, see Size);
  1.64 u across at its fattest (a quarter back from
  the nose), so about 3.7 times as long as wide where the real bomb is about 5.5: drawn fatter
  so it reads, as the US one is. The drum is an eight-sided ring 1.05 u long, flush with the body;
  the cone starts at the middle.
- **Colour:** **buff yellow** overall, a red band round the nose and a light green band round the
  body (drawn wider than real so they show). British HE bombs were painted yellow until the
  change to dark green "at about the same time that the United States changed to olive drab"
  (OP 1665): late 1940 by forum accounts, gradually, with yellow stocks used up after. The 1930s
  roster's bombs were yellow. The wartime scheme (OP 1665's Mk IV: dark green, 1/2 in red band
  1 in from the nose, 1 in light green band 6 in from it) would read almost like the US olive at
  these sizes.
- **Sources:**
  - US Navy Bureau of Ordnance, *British Explosive Ordnance*, OP 1665 (1946), pp. 2-4 (tails,
    colour markings) and 17-19 (G.P. 250-lb Mks I-III and IV-VI):
    https://stephentaylorhistorian.com/wp-content/uploads/2020/02/op-1665-british-explosive-ordnance.pdf
  - The G.P. 250-lb Mk I drawing from OP 1665 (public domain):
    https://commons.wikimedia.org/wiki/File:British_250lb_General_Purpose_Bomb.png
  - IWM C 337, 250 lb GP bombs beside an AASF Blenheim IV in France, winter 1939-40:
    https://commons.wikimedia.org/wiki/File:Royal_Air_Force-_France,_1939-1940._C337.jpg
  - RAF Museum, Colindale, GP bombs 1937-1945 (a buff one with its green body band, red nose
    band and drum tail): https://commons.wikimedia.org/wiki/File:RAF_Museum,_Colindale,_London_-_DSC06036.JPG
  - The tail's construction: https://bulletpicker.com/bomb_-250-lb-gp_-mk-4_-mk-5_-m.html
  - A summary of OP 1665 (it gives the Mk IV as 66 in overall and the Mk I as 10.8 in across,
    against OP 1665's 56.0 and 10.3):
    https://ww2data.blogspot.com/2016/12/british-explosive-ordnance-general.html
  - Yellow to green in late 1940 (a collectors' forum, not official):
    https://www.bocn.co.uk/threads/what-colour-raf-bombs-in-1940-1942.109632/

### Japan's bomb (awaiting the owner)

The Navy's Type 97 No. 6 land bomb (60 kg), the size the Zero carried. Chosen for the
contributor, 2026-12-22, on `--bomb-sheet` like the others; the owner's confirmation is pending.

- **Shape:** a tube body with a cast nose welded on, a long tail cone, and four fins braced by a
  single set of box struts. About 40 in long (its diameter wasn't found, so the width is est.).
- **Colour:** grey overall, a green band on the nose, green tail struts and a blue band round the body.
  Its two thin red lines along the sides are too fine to draw at this size.
- **Every Japanese plane drops it,** the Army's too: heavier bombs are bigger, not different.
- **Source:** https://bulletpicker.com/bomb_-60-kg-land_-type-97-no_-.html (from TM 9-1985-4, 1953, and
  OP 1667, 1946).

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
- Tests: the models differ (the UK's from both others, #250) and scale with weight; the nose
  follows the seen path; the fireball grows, cools and ends in about a second; the smoke is gone
  by 4 s; flecks are repeatable and land inside the radius; the shake falls off with distance; the
  crater is repeatable and its rim is lighter on the lit side; the crater list caps at 60 and
  fades the oldest.
- Tests (#305): a 100 lb bomb is 2.6 u at its real size and the cube root fits the SC 1800; the
  Stuka's 1,800 kg bomb against the Ju 87D; no bomb shorter than the floor at any size step; every
  baked pose of every bomb at every size step shows at least 8 pixels; a bomb the floor holds up
  bakes the same sprite at every step it's held at.
- A bombing run is checked at the three zoom levels, and a low drop for the ring and the shake.

## Open questions

- **Water:** a bomb on a river or lake should splash, not leave a crater. It waits for map layouts
  to draw water (#203); until then every bomb cratering is harmless.
- **Roads, towns and buildings:** whether a crater should look different on them, and whether a
  building is damaged, waits for the raised buildings (#204).
- **Plane crashes** adopt the new blast: answered in `crash_sites.md`. **Flak** adopting it is
  still open.
- **Sound:** a bomb's whistle and its blast, from v0.3 (`sound.md`).
