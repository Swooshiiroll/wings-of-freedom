# Engine sounds: the engine model (redo of #407's engines)

> **No engine plays the model now (decided 57 and 58, 2026-12-25).** The owner heard eighteen
> families on it beside their old recipes and chose the recipes, with the model's pops: The families
> on recipes. The model stays in the code. The pops are its own, a `custom/sound/engines/` spec
> still plays through it, and the jet's may be built on it. Its eleven spec files are the tests'
> now, in `tests/engines/`. What's below says how it was built, as of its dates.

> **Generic engines now (the owner's third round, 2026-12-20, decided 31-46):** one generic sound
> per engine family on the engine model, tuned by ear, not one per variant matched to recordings.
> The next section is the plan; the rest of this document is the research and the model it builds
> on, and where they disagree the next section wins.

## Generic engines (the third round, 2026-12-20)

After listening to the model's Merlins beside the recordings: **"Let's just make some generic
engines. It's difficult to really get a sense of the engine sound due to their age and the
quality of the samples."**

- **One sound per family** (decided 31): the game's 19 engine families (`core/engine_sound.cpp`:
  18 piston families and the jet) each get one generic sound, not the 32 variants. Replaces
  "Per engine variant" below. A family's spec file is `assets/sound/engines/<family>.txt` (the
  family id, as the recipes' `engine-<family>.txt`), so the game's table needs no variant column.
- **Built on the engine model** (decided 32): steps 1-2's model (firing rhythm from the family's
  real cylinder layout and firing order, exhaust pulses, the stubs' ring, flow noise, afterfire,
  the prop), with generic spec values **set by ear**, not fitted to recordings. The recordings and
  Validation's targets are no longer the test of a sound; the owner's ear is. Kept as automatic
  guards: no louder than pre.6 at full power, and no brighter above 2 kHz than the model's Merlin
  66 (the harshness pre.6 was rejected for).
- **Planes still differ a little** (decided 33): every plane plays its family's sound at its own
  rated rpm, with its own prop (blades, reduction, diameter), so a family's planes share a
  character but not a note.
- **Heard in the game** (decided 34): judged in a test build, on the sound board and in flight,
  and as WAVs too, sent to the owner's phone with each build.
- **A few first** (decided 35, 42, 45): the first test build moves the **Merlin, Merlin two-stage,
  DB 60X, BMW 801, Double Wasp and Double Wasp Turbo** families onto the model; the other
  families keep today's recipes until the next build. The recipes stay the fallback for any
  family without a good spec (decided 2).
  - **Japan's five** (asked for by the contributor, 2026-12-22) came straight onto the model, which
    made eleven families on it, of 24 (Japan's families). All eleven are back on their recipes since
    decided 58.
- **The jet keeps today's recipe** until its own model (decided 55, which replaces 36).
- **Direction stays** (decided 37): the sound changes with where it's heard from (prop ahead,
  exhaust bark beside, roar behind, a fly-by sweeping through them, on every plane; your own
  plane from the chase view: decided 10 and 11). It comes in the test build after the first
  (decided 43: the first comes sooner, with today's panning, distance and Doppler).
- **The Mosquito keeps its flame-damping shrouds** (decided 7, 44): its Merlins are heard
  duller, with a softer bark than the other Merlin planes.
- **Prop diameters** (a hidden figure, decided 9): a plane's own where its plane doc gives one,
  otherwise a typical size for its blade count, set by ear.
- **No supercharger whine** on any engine (decided 38), replacing decided 17 and 24 and the
  Allisons' whines in step 5. The model keeps the code (no spec turns it on). The BMW 801's
  cooling fan isn't a supercharger: it's a soft hum (decided 46).
- **A quieter idle** (decided 39): smaller pulses at a closed throttle than the quarter built in
  step 2; a start value, set by ear in the test build.
- **The pulse rebuild's cost is fixed now** (decided 40), before the model plays in the game with
  several planes at once: 0.5% of a core per engine with the throttle moving, not 0.6.
- **The click fix stays** (decided 41): each pulse dies away fully, an over-long one is
  shortened at very low rpm, and a spec whose pulse can't fit is a mistake.
- **Carried over:** the recipes as the fallback (2), afterfire "noticeable" (5), rpm only with
  altitude (12), the prop's rasp softened on the early fixed-prop planes (18), twins slightly
  detuned (19), reference playback on the board in local builds (20; the recordings stay for
  comparison by ear), the Sabre's real note (paired firing, 21), the scaled tachometer (29) and
  the rpm following the throttle, full throttle the highest (30).
- **Replaced or dropped:** 32 variants (3) by 31; matching recordings (14, 16) by the owner's ear
  (32); the exhaust-confirmation pass (6, 22: a family's generic outlets are enough); the vane
  research and the gears that only set the whine's pitch (8, 17, 23, 24, 25) by 38; the jet's
  afterburner and spool lag (13) wait for a jet model (36); the assumed Spitfire IX prop and
  Merlin III stubs (set by ear for the family).

Research specs for real engines (below) remain the starting point for each family's layout,
firing order and outlets.
**The owner answered every open question on 2026-12-20** (Decided, at the end, in two rounds: 21
from the first research pass, 8 more from the second); the spec below follows the answers. What is
still unconfirmed is listed in Still unconfirmed. The research it builds on (every plane's
engine, the families, the first recordings) is `design/sound_engines.md`; the audio engine is
`design/sound.md`.

## The owner's decision (2026-12-20)

After test build pre.6 (the warm rework): **"Redo all of the engine sounds from research."**

- **What's wrong with pre.6:** the engines are **not like the real ones**, and they are **still
  harsh**.
- **Realism: "As real as possible."** No chip or 8-bit character. This replaces "in 8-bit
  fashion" (`design/sound_engines.md`, The owner's rules) and pre.6's "rounder, warmer".
- **Method: "Model each engine."** A new engine model in the synth, computed from each engine's
  real specs: cylinders, layout, bank angle and rows; firing order and the real firing intervals;
  exhaust stacks, collectors and turbos; supercharger stages, gears and drive ratio; reduction
  gear and prop blades. Tuned against free-licence recordings, so a new engine needs mostly data.
- **Granularity: "Per engine variant."** Separate sounds where variants differ audibly (the Merlin
  III against the Merlin 61, a single-row against a two-row radial), so more than the 19 families
  and the jet.

## What changes and what stays

- **Replaced as the engines' sound:** the 19 engine recipes (`assets/sound/engine-<family>.txt`,
  kept as the fallback below) and the families as the unit of sound; "one recipe per real engine
  family" (owner's answer 1-4 in `design/sound_engines.md`) becomes one spec per engine variant, with the plane's own prop and
  exhausts. The recipes and their engine lines (`rpm`, `idle`, `bark`, `rough`, `follow`,
  `swell`, `prop`, `track`) stay as the **fallback** (decided 2): a variant whose spec file is
  missing or has mistakes plays its family's recipe as pre.6 does. Not a menu option.
- **Kept:** the game's table of every plane and step (`core/engine_sound.cpp`: real engine, rated
  rpm, blades, reduction), engines heard in flight (`core/engine_listen`), the mixer's distance,
  pan, Doppler and muffles (`core/sound_space`), Sound Mode and each plane's cockpit, type volumes,
  the voice limits, `--sound-sheet` and `--ref-sheet`, the sound board. The owner's rules on
  references stay: free licences only, never shipped, sampled or committed (answer 10).

## The variants

### How they group

A variant gets its own spec file when something the model hears from differs: the cylinders and
their layout, the firing order and intervals, the supercharger (stages, gears, impeller, fan),
a turbo, or the exhausts. What the game's table already gives per plane and step stays per row,
not per file: the rated rpm, the reduction, the blades, and (new) the prop's diameter. Boost, fuel
and water injection only change power, so they share a file (the model's loudness follows the
throttle). Near-twins are cheap: a file can start `like <variant>` and change a line or two.

That gives **32 engine variants** (31 piston, 1 jet), and **34 spec files** with the Mosquito's
two Merlins as their own files for their shrouded, muffled exhausts (decided 7). The game's 79
different engine names all map to one of them; the 32 are accepted (decided 3).

### The table

Rated rpm, reduction and blades are the game's rows (`core/engine_sound.cpp`). Firing is even
(720 degrees over the cylinders: 60 degrees on a V12, 80 on a nine, 51.4 on a fourteen, 40 on an
eighteen) except the Sabre's paired events. *nc* = not confirmed (from memory or one weak source).
Source numbers: S1-S9 below, [n] in `design/sound_engines.md`'s Sources.

| # | Variant | Game engines | Planes (step) | Layout | Firing order | Supercharger | Exhaust | Rec. |
|---|---|---|---|---|---|---|---|---|
| 1 | `kestrel` | Kestrel IIS, S, VI, XVI, IIIS | fury1 0-3, heyford (2), bf109b 1 | 60° V12 upright, 21.25 L [1] | as the Merlin and Buzzard (likely) [S10] | 1 stage, 1 speed, ratio not found | not found (Exhausts) | none |
| 2 | `merlin-iii` | Merlin III, XII | hurricane1 0-2, spitfire1 0-1, 3 | 60° V12, 27 L [2] | 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B [S1][S10] | 1 stage, 1 speed; III 8.588 *nc* | 3 triple-ejector outlets a side, 2 cylinders each (likely) [S12][S13] | R2 (mark unknown) |
| 3 | `merlin-xx` | Merlin XX, Packard 29, V-1650-1 | hurricane2c 0-1, spitfire1 2, hurricane1 3, p40e 1 | as 2 | as 2 | 1 stage, 2 speeds, 8.15 / 9.49 [S2] | Hurricane: as 2, later fishtails (likely) [S12]; P-40E: as 29 | R1 (Packard 29) |
| 4 | `merlin-25` | Merlin 25 | mosquito6 0, 2 (2) | as 2 | as 2 | as 3 (`like merlin-xx`) | flame-damping shrouds, muffled (decided 7) | none |
| 5 | `merlin-45` | Merlin 45, 50M | spitfire5b 0-2 | as 2 | as 2 | 1 stage, 1 speed, the XX's impeller *nc*; 50M cropped 9.5 in [S2] | 3 paired fishtail ejectors a side (plane docs) | R1 (Vc) |
| 6 | `merlin-61` | Merlin 61, 70, V-1650-3 | spitfire9 0, 2, p51b 0, 4 | as 2 | as 2 | 2 stages, 2 speeds, intercooled; 61: 6.39 / 8.03 [S1]; V-1650-3 6.391 / 8.095 [2] | 6 stubs a side | R4 |
| 7 | `merlin-72` | Merlin 72 | mosquito6 1 (2) | as 2 | as 2 | as 6 (`like merlin-61`) | shrouds, as 4 | none |
| 8 | `merlin-66` | Merlin 66, V-1650-7, Merlin 100 | spitfire9 1, 3, p51b 1-3, p51d 0-2 | as 2 | as 2 | as 6; 66 and 100: 5.79 / 7.06 [S1] | 6 stubs a side | R3, N1, N2 |
| 9 | `mercury` | Mercury VI S2, VIII, VIIIA, IX | gauntlet2, gladiator1, blenheim1 (2) | 9-cylinder radial, 24.9 L [5] | 1 3 5 7 9 2 4 6 8 [S5] | 1 stage, 1 speed | front collector ring (plane docs) | none |
| 10 | `hercules` | Hercules XI, VI | beaufighter1 (2) | 14-cylinder two-row, sleeve valves [6] | the 14's 1 10 5 14 9 4 13 8 3 12 7 2 11 6 *nc* | 1 stage (XI), 2 speeds (VI) *nc* | collector ring *nc* | none |
| 11 | `sabre-ii` | Sabre II, IIA, IIB | typhoon1b 0, 1, 3, tempest5 0, 2 | H-24, two cranks at 180°, sleeve valves [S3] | 12 paired events: T1/B6 T9/B10 T5/B2 T12/B7 T3/B4 T8/B11 T6/B1 T10/B9 T2/B5 T7/B12 T4/B3 T11/B8 [S3] | 1 stage, 2 speeds, double-sided impeller; II 4.48 / 6.62 [S3] | 12 ports a side, each stack an upper and a lower port (6 a side); early Typhoons 4-into-1 [S3] | none |
| 12 | `sabre-iv` | Sabre IV | typhoon1b 2, tempest5 1 | as 11 | as 11 | single-sided, 4.68 / 5.83 [S3] | as 11 | none |
| 13 | `bmw6` | BMW VI 7.3Z, VI U | he51b, ar65e, do23g (2) | 60° V12 upright, 46.9 L, unsupercharged [9] | not found | none | 6 stubs a side (he51b doc) | none |
| 14 | `jumo-210` | Jumo 210D, 210GA | bf109b 0, 2, 3 | inverted V12, 19.7 L [10] | 1 9 4 11 2 7 6 10 3 8 5 12 (210/G) [S10] | 2 speeds [10] | not found | none |
| 15 | `jumo-211` | Jumo 211J, 211P | ju87d 0-1 | 60° inverted V12, 35 L [11] | as 14 (211B/F/G/J) [S10] | 2 speeds; shrouded impeller (211F, J) [S17] | ejector stubs, count not found (likely) [S18] | none |
| 16 | `jumo-213` | Jumo 213A | fw190d9 0-2 | inverted V12, 35 L [12] | as 14 (213A) [S10] | 1 stage, 2 speeds | 6 stubs a side (fw190d9 doc) | none |
| 17 | `db600` | DB 600C | he111b2 (2) | 60° inverted V12, 33.9 L, carburettors [15] | not found (the DB 601's likely) | 1 stage, 1 speed | not found | none |
| 18 | `db601` | DB 601A, AA, N, E, F | bf109e3 0-3, bf109f4 0-2, bf110c 0-2 (2) | 60° inverted V12, 33.9 L [13] | 1 8 5 10 3 7 6 11 2 9 4 12 (601A/E/F/N) [S10] | fluid-coupled, variable speed *nc* | 6 stubs a side (bf110c doc) | R5, R6 |
| 19 | `db605` | DB 605A-1, AM, B | bf109g6 0-2, bf110c 3-4 (2) | 35.7 L [14] | as 18 (605A/B) [S10] | fluid-coupled [14] | 6 stubs a side | R14 |
| 20 | `db605as` | DB 605AS, DB, DC | bf109g6 3-5 | as 19 | as 18 (likely) | the DB 603's bigger supercharger *nc* | as 19 | none |
| 21 | `db603` | DB 603A | fw190a3 2 | 44.5 L [16] | 1 11 2 9 4 7 6 8 5 10 3 12 (603A/E/L) [S10] | fluid-coupled *nc* | 6 stubs a side *nc* | none |
| 22 | `bmw801` | BMW 801D-2, TS | fw190a3 0-1, fw190a8 0-2, fw190f8 0-1 | 14-cylinder two-row, 41.8 L [17] | the 14's *nc* | 2 speeds; 12-blade fan at 1.72 x crank [17] | 13 outlets: 4 grouped each side above the wing root, 5 under the centre section, cylinders 9 and 10 sharing one [S4] | R5 |
| 23 | `wasp` | R-1340-17, -19, -27, -33 | p12e 0-1, p26a 0-1 | 9-cylinder radial, 22 L [20] | 1 3 5 7 9 2 4 6 8 [S5] | 1 stage *nc* | not found (their rings are Townend drag rings, not collectors) | R9 |
| 24 | `twin-wasp` | R-1830-13, -17 | p36a 0, 2 | 14-cylinder two-row, 30 L [22] | 1 10 5 14 9 4 13 8 3 12 7 2 11 6 [S5] | 1 stage, 1 speed | not found | none |
| 25 | `twin-wasp-86` | R-1830-86 | f4f4 0 | as 24 | as 24 | 2 stages, 2 speeds, intercooled (f4f4 doc) | collector *nc* | none |
| 26 | `cyclone-f` | R-1820-1, -33 | b6a (2), b10b (2) | 9-cylinder radial, 29.9 L [25] | 1 3 5 7 9 2 4 6 8 | 1 stage *nc* | not found | R12, R13 |
| 27 | `cyclone-g` | R-1820-56, -95 | f4f4 1, p36a 3 | as 26 | as 26 | 1 stage, 2 speeds (-56) *nc* | not found | R12, R13 |
| 28 | `allison-c` | V-1710-33 | p40b 0 | 60° V12, 28 L [18] | RH: 1L 2R 5L 4R 3L 1R 6L 5R 2L 3R 4L 6R, numbered from the rear [S6][S10] | 1 stage, 1 speed; 15-vane 9.5 in impeller [S11] | 6 short stubs a side in a row (confirmed, photo) [S14] | R7 |
| 29 | `allison-f` | V-1710-39, -73, -81, -121 | p40b 1, p40e 0, 2-4 | as 28 | as 28 | 1 stage, 1 speed, ratios differ *nc*; 15-vane 10.25 in impeller [S11] | P-40E: 6 round stacks a side, flattened part-way through production (likely) [S15]; P-40B: as 28 | R7 |
| 30 | `allison-turbo` | V-1710-11, -49/53, -89/91, -75/77 | p36a 1, p38f 0-3 (2) | as 28 | as 28 (LH on the P-38's left engine) [S6][S10] | 15-vane gear stage [S11] and GE turbo, rated 21,300-24,000 rpm [S16] | into the turbos, muffled [19] | R8 |
| 31 | `double-wasp` | R-2800-8W, -10, -10W | f6f3 0-1, f4u1d 0 | 18-cylinder two-row, 45.9 L [23] | 1 12 5 16 9 2 13 6 17 10 3 14 7 18 11 4 15 8 [S5] | 2 stages, 2 speeds | collectors to outlets *nc* | R10, R11 |
| 32 | `double-wasp-c` | R-2800-18W | f6f3 2, f4u1d 1 | as 31 | as 31 | C series, not found | as 31 | R10 |
| 33 | `double-wasp-turbo` | R-2800-63, -57 | p47d 0-3 | as 31 | as 31 | gear stage and GE turbo (C-23; -57 CH-5) [23] | ducted aft to the turbo *nc* | R6 |
| 34 | `jet-f119` | F119-PW-100 | f22a (2) | two-spool afterburning turbofan [26] | none | none | 2D vectoring nozzle | R15 (not clean) |

(34 rows: 32 variants and the two shrouded Mosquito files.)

### What the research adds or corrects

- **The Sabre fires in pairs** [S3]: one cylinder of each crankshaft at once, 12 firing events in
  two turns, not 24. Its firing note at 3,700 rpm is **370 Hz, not 740** (`design/sound_engines.md`
  and pre.6 assume 740); the model uses the real 370 (decided 21). Each pair is an upper and a
  lower cylinder on the same side, feeding one
  ejector stack, and the pairs alternate sides: each side's stacks fire at 185 Hz.
- **The Merlin's firing order** is from the 1946 maintenance manual [S1]: 1A 6B 4A 3B 2A 5B 6A 1B
  3A 4B 5A 2B, both banks alternating every 60 degrees. The same manual gives the two-stage
  supercharger gears (Merlin 61 and 72: 6.39 and 8.03; 66 and 100: 5.79 and 7.06) and the
  reductions: **0.420 for the Merlin 61** (and 67, 72, 73, 76, 77, 85, 100, 104, 113, 114, 130),
  0.477 for the 66, 70 and 71. The same firing order is in enginehistory.org's firing-order data
  for the Merlin and V-1650 [S10].
- **The Spitfire IX's gear (decided 8, then 23):** the game's Spitfire IX has the **Merlin 61** at
  step 0 (the F IX as A&AEE tried BF274, report of 22 October 1942, `design/planes/spitfire9.md`),
  the **Merlin 66** at steps 1 and 3, and the **Merlin 70** at step 2. The manual's standard for
  the Merlin 61 is 0.420, but the plane's own source records BF274's Merlin 61 with a **0.477**
  gear, and Merlin 61 IXs flew with both. The owner keeps **0.477 on every step** (decided 23):
  the row stays as it is, its blade-pass at 3,000 rpm 95 Hz.
- **Early Merlins had paired exhausts:** the Spitfire I and V and the Hurricane had three ejector
  outlets a side, so each served two cylinders; individual stubs came with the two-stage Merlins
  (likely: Exhausts, below). Two cylinders on one outlet don't fire evenly in time, so each
  outlet's pulses come in an uneven rhythm: an audible difference from the Merlin 61's six stubs.
- **The Fw 190 A's exhausts** [S4]: 13 outlets for 14 cylinders, 8 grouped into four outlets a side
  above the wing root, 5 under the centre section between the wheel wells. A grouped, uneven
  pattern, not a collector ring.
- **Radial firing orders** [S5]: nines 1-3-5-7-9-2-4-6-8; the R-1830's fourteen 1-10-5-14-9-4-13-8-3-12-7-2-11-6
  (checked against a C-47 manual by the poster); the R-2800's eighteen
  1-12-5-16-9-2-13-6-17-10-3-14-7-18-11-4-15-8 (forum). Radials fire evenly; what's uneven is
  where each cylinder's pipe ends and how much each cylinder gets of the mixture.
- **The Allison's firing order** [S6] (an overhaul shop, quoted on a forum): right-hand rotation
  1L-2R-5L-4R-3L-1R-6L-5R-2L-3R-4L-6R, left-hand 1L-6R-5L-2R-3L-4R-6L-1R-2L-5R-4L-3R, numbered
  from the rear. The P-38's two engines turn opposite ways.
- **The German V12s' firing orders** [S10] (enginehistory.org's data, cylinders 1-6 one bank and
  7-12 the other): DB 601A/E/F/N and DB 605A/B 1-8-5-10-3-7-6-11-2-9-4-12; DB 603A/E/L
  1-11-2-9-4-7-6-8-5-10-3-12; Jumo 210/G, 211B/F/G/J and 213A 1-9-4-11-2-7-6-10-3-8-5-12. All
  alternate banks every 60 degrees. The same data gives the Rolls-Royce Buzzard (the Kestrel's
  bigger sibling) the Merlin's order, so the Kestrel's is likely the same.
- **Not found:** the BMW VI's and DB 600's firing orders (even firing in an inline six's bank order
  is assumed; the DB 600 likely as the DB 601), the Kestrel's and Hercules' details, most exhaust
  layouts of the 1930s planes (Exhausts, below), most supercharger vane counts (Superchargers,
  below), the F119's spool speeds and blade counts (Pratt & Whitney publishes neither; one
  unsourced page gives "15,000 rpm" without saying which spool).
- **Idle and cruise rpm** per variant aren't in the game: the throttle maps 500-3,000 on the rev
  counter for every piston engine (`design/sound.md`). Typical figures: idle 500-700 rpm,
  maximum continuous about 2,650 on the Merlin and 2,550 on the R-2800 *nc*. The model takes an
  `idle` rpm per variant (how rpm and load follow the throttle: decided 30, Crank clock, rpm and
  load).

### Exhausts: the confirmation pass (decided 6)

The owner asked for each layout found only on forums or in kits to be confirmed first. The second
pass looked for period manuals, drawings, captioned period photographs and histories:

| Plane (variant) | Layout | Source | Confidence |
|---|---|---|---|
| Hurricane I (`merlin-iii`) | "Triple ejector" manifolds: three outlets a side, two cylinders each; "kidney" manifolds on the first Merlin II aircraft until about July 1938 | Battle of Britain history site and a Hyperscale Mk I review [S12] | likely (two histories; no manual or period photo checked) |
| Hurricane II (`merlin-xx`) | The Mk I's ejector type; fishtail outlets later | kit parts sold as "Hurricane Mk I/II ejector" and "Mk II fishtail" exhausts [S12] | likely (inferred from kit sets) |
| Spitfire I (`merlin-iii`) | Triple round ejectors, three a side, from 1937-38 | Kotare's early Mk I review (K9 and L10 serials), a Key.aero thread's photo of a Merlin III Mk I, a Secret Projects thread (K5054, K5084, September 1937) [S13] | likely |
| Spitfire V (`merlin-45`) | Three paired outlets a side, fishtail ends | the game's plane docs (spitfire5b, spitfire9: "Vb's three pairs"); six-outlet fishtails came with the 60-series [S13] | likely |
| P-40B (`allison-c`) | Six short individual stubs a side, in a row | a period photograph of Tomahawk IIA AH965 (the P-40B's export twin) [S14] | **confirmed** (photo) |
| P-40E (`allison-f`) | Six round stacks a side, flattened part-way through production | a P-40E modelling review [S15] | likely |
| Ju 87D (`jumo-211`) | Ejector stubs; long flame-damping tubes only on night versions (D-7, D-8) | Key.aero's Ju 87D-3 cutaway, IPMS's review of night exhausts, Nevington War Museum [S18] | likely (stubs); count a side not found |
| Fury I, Heyford (`kestrel`) | not found (the one Heyford photo checked is too small) | | not found |
| P-12E, P-26A (`wasp`) | not found. The P-26A's ring round its cylinders is a drag ring, not an exhaust collector: its engine is described as "enclosed in an NACA cowling ring", and the Townend-ring article lists the P-26 | a P-26A description and the Townend ring article [S19] | not found (the earlier "collector ring" is withdrawn) |
| B-10B, B-6A (`cyclone-f`), P-36A (`twin-wasp`) | not found | | not found |

Per decided 6, a variant is built on its layout only once it is confirmed. **Confirmed** (decided
22) means any one of: a captioned period photograph of the type where the exhausts show, a period
manual, parts list or factory drawing, or two independent reputable published histories that
agree. The one exception: step 2 builds the **Merlin III on its "likely" layout** (three triple
ejectors a side), marked unconfirmed and changed if later evidence differs (decided 22).

### Superchargers: impeller vanes (decided 17)

The whine's pitch is crank rpm x gear x vanes / 60 (one tone per stage). Searched: the Merlin
manual's transcription, NACA reports on NTRS, the Aircraft Engine Historical Society, engine spec
sites, German sources (Laderrad, Schaufeln), Commons photographs:

| Variant | Impeller | Vanes | Source | Status |
|---|---|---|---|---|
| `allison-c` (V-1710-33, C series) | 9.5 in | 15 | "Supercharging the Allison V-1710" (a single article copy) [S11] | found, one source |
| `allison-f`, `allison-turbo` (F series and turbo engines' gear stage) | 10.25 in | 15 | Warbirds Resource Group's V-1710 specifications; a museum fact sheet [S11] | found |
| `bmw801` (its cooling fan, not the supercharger) | fan at 1.72 x crank | 12 fan blades | `design/sound_engines.md` [17] | found |
| `jumo-211` | the 211F's shrouded impeller, tested by NACA (ARR E5B03, 1945) | in the report, not read: the copy online is a scan with no text layer | [S17] | to read |
| `merlin-*` (single-stage 10.25 in on the XX; two-stage 11.5 or 12 in and 10.1 in) | diameters only | not found | Packard test data and forum figures [S20] | not found |
| GE turbos (P-38's B series, P-47's C-23 and CH-5) | rated turbine speed 21,300-24,000 rpm (B series) | not found | a forum post quoting GE data [S16] | speeds only |
| `bmw6` | no supercharger | none | [9] | no whine |
| every other variant (Kestrel, Mercury, Hercules, Sabre, Jumo 210 and 213, DB 600-605 and 603, BMW 801, Wasp, Twin Wasp, Cyclone, Double Wasp) | | not found | | not found |

So only the Allisons' whines can be computed from a found count now. The rest stay unbuilt while
the research continues (decided 17), and an engine whose count never turns up has **no whine**
(decided 24): no pitch borrowed from a recording or a sibling. The Allison's at 3,000 rpm: 3,000 x gear (8.8 *nc*) x 15 / 60, about 6.6 kHz.

### Props and tip speed

The prop's sound depends on how fast its tips move: rotational tip speed = pi x diameter x prop rpm
/ 60. Near the speed of sound (about 340 m/s) the higher blade-pass harmonics grow fast: the rasp.
Each plane and prop step gets its researched diameter as a hidden figure in the sound data only,
never an in-game stat (decided 9). The research is still to do; the figures below are from memory
*nc*:

| Plane | Prop | Prop rpm | Tip speed | Tip Mach |
|---|---|---|---|---|
| p26a, p12e (Wasp, direct) | 2-blade, about 2.7 m | 2,250 | 318 m/s | 0.94 |
| Harvard (same R-1340, R9) | 2-blade, 2.74 m | 2,250 | 323 m/s | 0.95 |
| he51b, ar65e (BMW VI 7.3Z, direct) | 2-blade, about 3.2 m | 1,700 | 285 m/s | 0.84 |
| spitfire1 (Merlin III, 0.477) | 3-blade, 3.28 m | 1,431 | 246 m/s | 0.72 |
| p51d (V-1650-7, 0.479) | 4-blade, 3.40 m | 1,437 | 256 m/s | 0.75 |
| p47d (R-2800, 0.5) | 4-blade, 3.96 m | 1,350 | 280 m/s | 0.82 |
| tempest5 (Sabre IIA, 0.274) | 4-blade, 4.27 m | 1,014 | 227 m/s | 0.66 |

So the direct-drive 2-blades (the P-12, P-26, He 51 and Ar 65) would rasp as the Harvard does;
on those four the rasp is **kept softened**, as pre.6's warm rework has it (decided 18): their
upper blade-pass harmonics are held below what their tip Mach gives. The Sabre's big slow prop is
the quietest. Forward speed adds to the tips' speed (the helical tip Mach),
so the rasp grows in a fast dive.

## Recordings

All free-licence, from Wikimedia Commons, kept in `../WingsOfFreedom-references/sound/`: R1-R15 in
the family folders (`design/sound_engines.md`, Recordings), N1-N10 new in `dl-2026-12-20/`, each in
its own folder with its source, licence and author in `source.txt`.

| # | Recording | Licence, author | Aircraft and engine | Conditions | Used for |
|---|---|---|---|---|---|
| R1 | hurricane12a-spitfire5c-paine-2010 | CC0, John Veit | Hurricane XIIA (Packard Merlin 29), Spitfire Vc | start, taxi 41-45 s (1,550 rpm), clipped | 3, 5 |
| R2 | spitfire-halton-2011 | CC BY-SA 3.0, LouiseBrown1981 | a Spitfire, mark unknown | distant pass | 2, 5 |
| R3 | p51d-x3-paine-2010 | CC0, John Veit | P-51D (V-1650-7) | run-up, clipped | 8 |
| R4 | merlin66-startup-temora | CC BY-SA 3.0, Peter Ellis | Merlin 66 | start, idle 1,200 rpm, cut above 3.5 kHz | 6, 8 |
| R5 | bf109e3-fw190a5-paine-2011 | CC0, John Veit | Bf 109 E-3 (DB 601A), Fw 190 A-5 (BMW 801D-2) | ground runs 1,405 and 1,220 rpm | 18, 22 |
| R6 | p47d-bf109e3-paine-2009 | CC0, John Veit | P-47D (R-2800), Bf 109 E-3 | P-47 idling | 33 |
| R7 | p40c-spitfire-paine-2010 | CC0, John Veit | P-40C (V-1710-33) | ground run 1,430 rpm, idle 770, clipped | 28, 29 |
| R8 | p38l-b25-hahnweide-2011 | CC BY 3.0, LEJ.approach/dvldi | P-38L (V-1710 turbo) | display passes | 30 |
| R9 | harvard4-n7757-zero-replica | CC BY-SA 4.0, Cody Logan | Harvard IV (R-1340, direct) | in flight, 11.6 s | 23 |
| R10 | f4u4-hahnweide-2013 | CC BY 3.0, LEJ.approach/dvldi | F4U-4 (R-2800-18W) | display pass, about 2,770 rpm | 31, 32 |
| R11 | f7f-f8f-paine-2012 | CC0, John Veit | F7F-3, F8F-2A (R-2800) | take-off | 31 |
| R12 | b17-b25-paine-2011 | CC0, John Veit | B-17G (R-1820-97) | start, take-off (props lead) | 26, 27 |
| R13 | i16-ash62-paine-2011 | CC0, John Veit | I-16 (ASh-62, the Cyclone's descendant) | idle 660 rpm | 26, 27 |
| R14 | bf109-dfwme-hahnweide-2011 | CC BY 3.0, LEJ.approach/dvldi | Bf 109 D-FWME (DB 605 *nc*) | display pass, about 2,230 rpm | 19 |
| R15 | f22-demo-avalon-2025 | public domain, US Air Force | F-22 | music bed under it: not clean | 34 (shape only) |
| N1 | spitfire16-hahnweide-2011 | CC BY 3.0, LEJ.approach/dvldi | Spitfire XVI G-MXVI (Packard Merlin 266, the 66's US build *nc*) | start, run-up, display, 160 s, not clipped, cut above 7.5 kHz; **run-up at 120-126 s, 2,630 rpm**: the cleanest V12 near rated | 8 (anchor) |
| N2 | spitfires-paine-2011 | CC0, John Veit | two Spitfires, marks not given | loud and close, windy (centre 2.5-3.5 kHz), firing lines weak | 2, 5, 8 (rough) |
| N3 | a6m3-p51d-paine-2012 | CC0, John Veit | P-51D (V-1650-7), A6M3 | start-up and fly-by; scanned: close and windy (centre 5.7-5.9 kHz), no steady firing line above +17 dB | not an anchor |
| N4 | p47-p51-fw190-paine-2012 | CC0, John Veit | P-47D, P-51, Fw 190 A-5 | start-up and fly-by; scanned: windy (centre 1.7-4 kHz), lines at 41-54 Hz only (+16 to +21 dB) | not an anchor |
| N5 | p47-il2-paine-2012 | CC0, John Veit | P-47D, Il-2M3 | ground run at 8-18 s, its line at 152-171 Hz; which plane isn't known | to identify |
| N6 | b25-paine-2011 | CC0 | B-25 (R-2600, a two-row Cyclone, not in the game) | start-up and fly-by; not analysed (no roster engine) | two-row radials (shape) |
| N7 | a1-skyraider-paine-2011 | CC0, John Veit | AD-4 (R-3350, 18 cylinders, not in the game) | start-up and fly-by; not analysed (no roster engine) | 18-cylinder radials (shape) |
| N8 | r3350-startup-lelystad | CC BY-SA 3.0, Felix Stember | Constellation engine 4 (R-3350) | start-up, 17 s | starts (shape) |
| N9 | ford-trimotor-eaa | CC BY-SA 3.0, Alexf | Ford Trimotor NC8407 (nine-cylinder radials *nc*) | recorded alongside | nines (shape) |
| N10 | cessna-crane-engine | CC BY-SA 4.0, Cantons-de-l'Est | Cessna Crane's engine, museum | engine run | small radial (shape) |

- **Still to get:** "P-51 (F-AZSB) at Hahnweide Air Show 2013" (CC BY 3.0, 165 MB; the download
  failed). Commons' search refused most queries for being busy, so more may be found later.
- **Not used:** "Merlin24 XX.ogv" (a Merlin 24 and XX ground-running, exactly variant 3) and
  "Bf109g10.ogv" (a DB 605 Bf 109 G-10 displaying) are GFDL only, which the owner's rule 10 rules
  out.
- **No recording at all:** variants 1, 2 (R2's mark is unknown), 4, 7, 9-17, 20, 21, 24, 25,
  34 (a clean one). They're derived from a sibling with a recording and the spec differences: the Kestrel
  from the Merlin (smaller, 0.553 gear, 2-blade); the Mercury from the I-16 and the Harvard (a nine
  with a collector ring); the Hercules from the 14-cylinder BMW 801 with no valve gear; the Sabre
  from first principles and its spec (H-24 pairs, sleeve valves, slow big prop); the BMW VI, Jumo
  and DB 600/603 from the DB 601 and DB 605 with their sizes, rpm and gears; the R-1830 from the
  R-2800 and the BMW 801.

## What the recordings show

Every recording was measured over a steady window against pre.6's recipe rendered at the same rpm
(the scratch analysis behind this doc, to be built into `--ref-sheet`'s numbers: Build plan, step
1). The measures:

- **Pulse:** how far the firing line stands above its neighbours in the envelope's spectrum (the
  envelope being the 100-4,000 Hz band's loudness over time). High = a steady, pitched beat.
- **r(T):** how alike one firing interval is to the next (the envelope's correlation at one firing
  period; 1 is identical).
- **Wander:** how much the firing frequency drifts in half-second steps.
- **Comb:** the envelope's lines at every half order (firing / cylinders x k): an engine whose
  cylinders differ has them; a perfect one only has the firing line.
- **Centre, >2k, slope:** the spectrum's centre, its share above 2 kHz, and its fall per octave
  above the firing.
- **Kurtosis:** how spiky the waveform is (3 is noise-like; higher is clicky).
- **Roughness:** how deeply the 2 kHz and 4 kHz bands are chopped at 20-300 Hz (a rasp or buzz).

| Recording (rpm) | Pulse | r(T) | Wander | Comb | Centre | >2k | Slope | Kurt | Rough 2k/4k |
|---|---|---|---|---|---|---|---|---|---|
| R1 Hurricane XIIA taxi (1,550) | +11 | -0.10 | 2.4% | 3.8 | 3,062* | -4.1* | +2.3* | 1.9* | 0.56/0.44 |
| pre.6 merlin (1,550) | +29 | 0.54 | 0 | 1.8 | 290 | -32.3 | -9.9 | 5.5 | 0.83/0.91 |
| N1 Spitfire XVI run-up (2,630) | +7 | 0.02 | 4.2% | 2.4 | 467 | -24.3 | -9.8 | 3.3 | 0.83/0.55 |
| pre.6 merlin-2stage (2,480) | +28 | 0.19 | 0 | 4.4 | 423 | -19.8 | -8.2 | 4.5 | 0.59/0.74 |
| R4 Merlin 66 idle (1,200) | +6 | 0.14 | 4.3% | 2.5 | 187 | -20.0 | -4.0 | 3.1 | 0.83/0.93 |
| pre.6 merlin-2stage (1,200) | +30 | 0.65 | 0 | 1.9 | 244 | -35.9 | -9.5 | 6.4 | 1.01/1.16 |
| R5 Bf 109 E-3 run (1,405) | +18 | 0.00 | 0.7% | 4.3 | 396 | -13.1 | -1.6 | 1.7 | 0.65/0.56 |
| pre.6 db60x (1,405) | +30 | 0.58 | 0 | 2.3 | 285 | -31.7 | -9.8 | 5.6 | 0.86/0.93 |
| R14 Bf 109 pass (2,230) | +13 | 0.10 | 0.3% | 2.5 | 408 | -24.2 | -8.1 | 3.2 | 0.68/0.62 |
| pre.6 db60x (2,230) | +27 | 0.21 | 0 | 4.1 | 393 | -21.9 | -9.0 | 4.2 | 0.70/0.74 |
| R7 P-40C run (1,430) | +18 | -0.01 | 0.4% | 5.4 | 4,043* | -2.8* | +1.7* | 2.2* | 0.51/0.43 |
| pre.6 allison (1,430) | +25 | 0.42 | 0.3% | 2.5 | 256 | -38.0 | -11.7 | 4.0 | 0.71/0.64 |
| R5 Fw 190 A-5 run (1,220) | +10 | 0.02 | 2.6% | 3.5 | 5,565* | -1.4* | +2.7* | 2.7* | 0.54/0.40 |
| pre.6 bmw801 (1,220) | +25 | 0.33 | 0 | 2.6 | 340 | -32.8 | -9.8 | 3.5 | 0.59/0.67 |
| R10 F4U-4 pass (2,770) | +9 | 0.02 | 3.3% | 2.9 | 809 | -11.6 | -5.2 | 3.4 | 0.51/0.48 |
| pre.6 double-wasp (2,770) | +19 | -0.13 | 0.1% | 3.5 | 415 | -19.4 | -10.9 | 2.7 | 0.47/0.47 |
| R8 P-38 pass (about 2,780) | +8 | 0.10 | 4.8% | 3.7 | 727 | -16.7 | -6.8 | 3.4 | 0.72/0.66 |
| pre.6 allison-turbo (2,780) | +14 | -0.09 | 2.7% | 3.4 | 364 | -19.6 | -6.6 | 3.1 | 0.49/0.57 |
| R9 Harvard pass (2,250) | +14 | 0.09 | 2.5% | 2.6 | 544 | -15.2 | -3.5 | 3.4 | 0.64/0.49 |
| pre.6 wasp (2,250) | +25 | 0.32 | 0 | 4.0 | 283 | -25.8 | -9.2 | 3.1 | 0.76/0.78 |
| R13 I-16 idle (660) | +13 | 0.03 | 2.6% | 2.6 | 1,774* | -4.1* | +2.0* | 3.0 | 0.67/0.58 |
| pre.6 cyclone (660) | +20 | 0.27 | 0 | 1.9 | 128 | -45.0 | -11.9 | 3.4 | 0.88/1.20 |

\* Clipped or windy close recordings: their brightness isn't the engine's.

What it shows:

1. **Real engines are far less periodic than pre.6.** Their firing line stands 6-18 dB above its
   neighbours, pre.6's 14-30 (6-24 dB more than its matched recording's); one firing interval is
   barely like the next (r(T) -0.10 to 0.17, against pre.6's 0.19-0.65 at ground-run rpm). Each
   pulse's timing spreads about a quarter of an interval in every recording (0.21-0.25), against
   0.07-0.16 in pre.6's V12s and BMW 801 (0.17-0.23 in its radials and twin).
2. **Real engines wander:** 0.3-4.8% in half a second, pre.6 none (0.00%, except the P-38's twin
   beat).
3. **The V12s repeat per half turn, not per firing.** On every V12 ground run the envelope's
   strongest lines after the firing are at every second crank order (k = 4, 8, 12, 16, 20 in
   twelfths of the firing): the Hurricane 21, 7, 11, 8, 10 dB, the DB 601 23, 12, 18, 16, 11, the
   P-40C 18, 9, 18, 12, 13; on the Spitfire XVI's run-up the k = 4 line (twice the crank speed) is
   16 dB *stronger* than the firing line itself. On the ground runs (R1, R5, R7) the envelope
   correlates better at half a cycle and a whole cycle (0.24-0.43) than at one firing (about 0). So something about groups of three
   firings repeats each half turn; the cause isn't established (stack grouping, crank-throw pairs,
   mixture distribution are candidates). pre.6 has only the firing line and its half-rate voice
   (k = 6), everything else 22-28 dB down.
4. **The half orders are a comb, not one line.** The Spitfire XVI's run-up shows lines every
   22 Hz (2,630 / 120) from 50 to 500 Hz; the 109's pass and the Harvard's the same at 19 Hz.
   `design/sound_engines.md`'s "the strongest line is often half the firing" holds on some passes
   (F4U-4, Halton), but a single half-rate voice is not what's there.
5. **The spectrum is a broad hump, not lines.** The Spitfire XVI near rated: the firing line on
   top (250 Hz band at -3 dB), a plateau from 600 Hz to 1.3 kHz (-11 to -16 dB), falling 10 dB an
   octave above. Passes: centre 400-800 Hz, falling 3.5-8 dB an octave. pre.6 has isolated peaks
   (its oscillators' harmonics, such as 79, 157 and 315 Hz) with gaps between. Near full rpm its
   top is about the clean recordings' (above 2 kHz -19.8 dB against the Spitfire XVI's -24.3,
   -21.9 against the 109 pass's -24.2); at ground-run rpm its centre is 130-340 Hz, with 16-41 dB
   less above 2 kHz than the close (partly windy) recordings and 10 dB less than the Harvard's pass.
6. **Radials are smoother:** the BMW 801, the R-2800 idle and the B-17 have weak firing lines
   (+5 to +10) and little comb (1.5-3.5 dB); the nines (I-16, Harvard) more (13-16 dB at their
   strongest half order).
7. **At take-off the prop leads** (the B-17's blade-pass, R12), and the turbo P-38's pass is a
   broad flat hump with a weak firing line (+8): its muffled exhaust.
8. **The recordings' tops can't be trusted:** the Paine Field ground runs are clipped and windy,
   several videos are cut above 3.5-8 kHz. Shape below 2 kHz, timing and the comb are trusted;
   brightness only from the unclipped passes and N1.

## Why pre.6 isn't real, and why it's harsh

In plain words:

1. **It's a machine-perfect drone.** Every firing pulse comes exactly on time and almost the same
   size, at an exactly steady rpm. A real engine's pulses are each a little early or late and
   bigger or smaller, and its rpm drifts. That perfection makes pre.6's firing a steady, buzzing
   pitch (a pulse line 6-24 dB stronger than its matched recording's): the main thing that reads
   as synthetic.
2. **The cylinders aren't there.** A real engine's rhythm repeats once a turn or a cycle, because
   each cylinder and each exhaust stack is a little different and sits at its own place (item 3
   above); pre.6 repeats every firing, with one extra oscillator at half the rate. So it has the
   right note but not the engine's lope.
3. **What's harsh is most likely a buzz, not brightness.** Near full rpm pre.6's top is about as
   dark as the clean recordings', and darker at lower rpm (item 5 above). But what's up there is
   chopped in time with the firing (roughness 0.83-1.2 at 2-4 kHz on the Merlins, DB 601 and
   Cyclone at ground-run rpm, against 0.4-0.7 in most recordings and 0.83-0.93 in the idling
   Merlin 66), and it's mostly tones (spectral flatness above 1 kHz -6 to -13 dB, against -0.1 to
   -8 in all but the distant Halton pass and N1's cut run-up). A tone that buzzes 100-300 times a
   second is a rasp, and the warm rework's lower cut made it duller, not smoother. Its waveform is
   spiky too (kurtosis 3.5-6.4 at ground-run rpm, against 1.7-3.4): the narrow-duty squares and
   quick bark attacks click. The owner hears all three (decided 15): **a steady buzzy pitch**
   (item 1), **rasp or grit** (this item), and **too loud or piercing** (its level and the
   clicks), so validation checks each (Validation).
4. **Lines instead of a body.** pre.6's spectrum is its oscillators' harmonics with gaps between;
   a real engine's is a broad hump shaped by its pipes, with the firing line on top.
5. **The prop is a triangle wave.** A real prop makes a series of blade-pass harmonics whose
   strength depends on its tip speed and on where you stand, plus broad blade noise; strongest to
   the side, weak straight ahead and behind.
6. **It sounds the same from everywhere.** A real plane approaching is prop and supercharger,
   alongside it's exhaust bark, going away it's exhaust roar.
7. **The throttle only slides the pitch.** On a real plane with a constant-speed prop the rpm
   hardly moves in combat; the throttle changes the boost, so loudness and roughness change while
   the note stays. Decided 4 had the model do this; decided 30 keeps the pitch following the
   throttle instead, full throttle the highest, with the load still changing the loudness and
   roughness.
8. **The Sabre's note is an octave too high** (paired firing, above).

## The model

One engine model per engine (a twin has two), rendering 48 kHz samples, integer-only like the rest
of the synth. It's built from physical parts, each driven by the variant's spec and the plane's row,
so the sound follows from the data, with a few tuned numbers per variant fitted to the recordings.

    crank clock -> firing events -> each cylinder's exhaust pulse -> its outlet (stack, pair,
    collector, shroud, turbo) with its arrival delay and gain for where the listener is
    -> outlet group resonators (stub / pipe / collector) -> exhaust sum
    + pulse-carried flow noise + afterfire
    + mechanical (valve gear, reduction gear) + supercharger / fan / turbo whine
    + prop (blade-pass harmonics by tip Mach and angle, broadband blade noise)
    -> each part's gain for the listener's angle -> one sample -> the mixer (distance, pan,
       Doppler, muffles, Sound Mode, type volume) as now

### Crank clock, rpm and load

- **A 32-bit phase over the cycle** (720 degrees: two turns); each sample adds rpm / 120 / 48,000
  of it. The rpm (below) is multiplied by a slow **wander**: a smoothed random walk (0.3-2 Hz,
  depth per variant: 0.3-5% measured).
- **The rpm scales with the throttle on every plane** (decided 30, which replaces the governor, dive
  overspeed and windmilling of decided 4, 27 and 28): from the engine's idle at a closed throttle,
  in a straight line, to its rated rpm at full throttle, the highest it ever turns. No governor
  holds it, a dive doesn't overspeed it and a climb doesn't slow it, whatever the prop. The **load**
  (how hard it works: loudness and roughness) is the throttle too. The revs reach a new throttle's
  rpm over about a second, and spin down over about a second when an engine stops with its plane,
  landed or crashed (one that stops in the air dies by its cause instead: #410,
  `design/sound_blasts.md`, Dying). Start values, tuned by ear: idle at 1/6 of rated
  (`revs.idle_share`), a second to settle (`revs.settle_s`).
- **One rpm for the sound and the rev counter** (decided 26): the rpm and load come from a shared,
  pure model in `src/core/engine_revs` (the main session's: flight and dashboard), stepped each
  tick per engine from what each plane's state already carries (throttle and running): no new
  network data. The engine sound (every plane), the dashboard's tachometer and the
  needle wag all read it. Its start values are tuning keys (a `kTuningFormat` bump).
- **The tachometer, scaled per plane** (decided 29): one dial serves every piston plane, so each
  needle shows its engine's rpm as a share of that engine's own rated rpm, rated at the last tick
  (the Sabre's 3,700 and a radial's 2,400 both read full there). The printed numbers no longer
  mean real rpm. At idle the needle sits at the engine's idle share, and full throttle puts it on
  the last tick (decided 30: never past it). Twins keep a needle each.
- **Load** (0..1) is the second input beside rpm: how hard the engine works. It sets the pulses'
  size and sharpness, the flow noise and the supercharger's level.

### Firing events

- **Each event** is a crank angle and a cylinder (from the firing order and layout; even unless
  the spec gives angles, as the Sabre's pairs do). When the phase passes an event, the cylinder
  fires.
- **Each firing's size** = load x the cylinder's **trim** (a fixed per-cylinder offset, a few dB,
  fitted to the recordings' comb) x (1 + a random **jitter**, about 15-35%, measured pulse CV
  0.17-0.37). Its **timing** gets a random shift (the recordings' quarter-interval spread is mostly
  this plus the outlets' delays). At idle and low load: larger jitter and rare misfires.
- **Afterfire, noticeable** (decided 5): after a throttle chop and in a dive with the throttle
  back, random late pops and crackle (a Merlin's), clearly heard but not every pulse: start value
  a pop every few tenths of a second for a second or two after a chop, tuned by ear.

### The exhaust pulse

- **Shape:** when an exhaust valve opens, gas rushes out: the sound radiated is the rate of change
  of that flow, a sharp positive spike (0.2-0.5 ms rise), a decay (1-3 ms, longer at low rpm) and a
  shallower negative dip. A table per variant and rpm band, rebuilt at control rate (every 256
  samples) from three spec numbers (rise, decay, dip), each event scaled into it. Sleeve-valve
  engines (Hercules, Sabre) open more gradually: a softer rise.
- **Flow noise:** each pulse carries a burst of turbulent noise, decaying slower than the pressure
  spike, band-shaped by the outlet. Its share against the clean pulse is the bark's grain, and
  what keeps the top from buzzing (item 3 above).

### Outlets and where the listener is

- **Each cylinder feeds an outlet** given by the exhaust layout: a stub (one cylinder), a pair
  (two cylinders: early Merlins, the Sabre's stacks), a group (the Fw 190's four), a collector
  ring with one or two tail pipes (radials), a shroud (the Mosquito), a turbo (the P-38 and P-47).
- **Each outlet has a place** on the plane (metres: along the nose, side, height, from the spec's
  outlet line). At control rate the model takes the listener's direction in the plane's frame and
  gives each outlet an **arrival delay** (path difference over the speed of sound: up to about
  2.5 ms across a row of stubs, close to a firing interval at full rpm) and a **gain** (the
  fuselage shields the far side, more at high frequencies). So a row of stubs heard from ahead
  doesn't beat evenly, and one heard abeam puts its near bank first: the uneven rhythm changes as a
  plane flies past.
- **Outlets add into groups** (left, right, under, collector) so the resonators below run per
  group, not per stack: sound adds linearly, so this is exact for stacks of the same shape.

### Resonators

- **Stubs and stacks:** a few band-pass resonators per group (two-pole state-variable filters,
  as the synth's), one at the stub's quarter-wave (hot gas about 600 m/s: a 0.3 m stub rings near
  500 Hz) and two or three formants from the spec, fitted to the recordings' hump.
- **Pipes, collector rings and shrouds:** a delay-line waveguide (a comb with a damping low-pass
  in its loop), its length from the pipe's: a ring's long path smooths and colours the pulses (the
  radials' softer firing line); a shroud adds a low-pass and a longer pipe (muffled).
- **Turbos:** the exhaust goes through the turbine first: a strong low-pass and a lower level on
  the bark (`design/sound_engines.md`'s Allison turbo quotes), plus the turbo's whine.

### Mechanical

- **Valve gear:** small ticks at the cam's events (poppet-valve engines), louder ahead of the
  engine; none on sleeve valves (the Beaufighter's quieter front: [7]).
- **Reduction gear:** an optional quiet gear-mesh whine at prop rpm x teeth (teeth not found:
  off unless tuned).

### Supercharger, fan and turbo

- **Supercharger whine:** a tone at crank rpm x gear x vanes / 60 with a little jitter, one per
  stage, its level growing with load. **By rpm only** (decided 12): no gear change with height,
  no fluid-coupling slip by height (the DB 60x), no turbo spooling with height; a two-speed
  supercharger whines always in its **high gear** (decided 25). Built only where the vane count
  is found (decided 17, Superchargers above); never found, no whine (decided 24).
- **The BMW 801's fan:** 12 blades at 1.72 x crank speed: 929 Hz at 2,700 rpm [17], heard ahead.
- **Turbo whine:** the turbine's blade-pass, its speed following rpm and load only (decided 12; up
  to the B series' rated 21,300-24,000 rpm [S16]), heard from the turbo's outlet (the P-47's rear
  fuselage, the P-38's booms). Its blade count isn't found, so it waits as the superchargers do.

### The prop

- **Blade-pass harmonics** (prop rpm x blades / 60 and its multiples, up to 12): each harmonic's
  level from the helical tip Mach (rotation and forward speed) and the listener's angle to the
  prop's axis, after Gutin's classic prop-noise result in a simple fitted form: the harmonics
  strongest a little behind the prop's plane and weak on the axis; the higher harmonics grow fast
  as the tips near Mach 1 (the rasp; kept softened on the P-12, P-26, He 51 and Ar 65, decided
  18). Built as a one-cycle table at control rate (12 harmonics), read at the blade-pass: cheap.
- **Blade noise:** band-passed noise swelling once per blade-pass (the prop's whoosh), off-axis
  most.

### Twins

Each engine its own model: its own random seed and wander, a fixed slight rpm detune
(`sound.twin_detune`, kept: decided 19), and its place (left and right nacelles) giving its own delays and
pan. The two add as they would in air; the fixed 1/sqrt(2) twin gain goes.

### Position, flyby and Sound Mode

- **Each part has a pattern, on every heard plane** (decided 11), by the listener's angle around
  the plane: the prop (strong to the
  side, weak ahead and behind), the exhausts (to the side and behind; masked ahead), the intake
  and supercharger whine (ahead), the turbo (behind and above). Gains per part, smoothed at
  control rate. The mixer's distance, pan and Doppler (`core/sound_space`, sound speed
  488 u/s, Doppler factor 0.5) stay as they are; the model takes the Doppler as a time scale on
  its rpm and resonators, as `EngineTune` does now.
- **A flyby:** approaching, prop and whine, higher (Doppler); abeam, the exhaust bark at its
  loudest and roughest; going away, lower, the exhaust's roar and crackle, less prop.
- **Your own engine** (Sound Mode): in SIMULATION from the cockpit, behind the engine, both banks'
  stubs ahead either side, in the prop's near field (a fixed cockpit pattern per variant, not the
  far-field rule), then the canopy muffles as now; in ARCADE **from the chase view, behind**
  (decided 10): the plane's pattern from behind, exhaust and roar, less prop. The canopy and
  open-cockpit muffles, `sound.own_engine` and the outside muffle stay.

### The jet

The F119 (two-spool afterburning turbofan, bypass 0.30, counter-rotating spools [26]):

- **Jet mixing noise:** broadband, peaked (a Strouhal number of about 0.2 x jet speed / nozzle
  width: about 120-180 Hz for 600-900 m/s through a nozzle about a metre across *nc*), falling
  either side, loudest behind at about 140 degrees from the nose.
- **Fan and compressor tones:** the fan's blade-pass (several kHz) ahead; with supersonic fan tips
  at high power, the "buzz-saw" tones at multiples of the fan shaft's speed, ahead.
- **Core noise:** a low combustion rumble; turbine tones faint, behind.
- **Afterburner above 95% throttle** (decided 13): more and lower roar, and crackle: sparse sharp
  positive pulses (a heavily skewed waveform) heard behind.
- **Real spool lag** (decided 13): the fan's speed follows the throttle over a few seconds, so the
  sound swells after the throttle moves.
- Blade counts and spool speeds aren't public: generic values, tuned by ear against a clean
  recording when one is found (R15 has a music bed).

### Integer-only and the audio thread

- **Integer-only** (`src/core/CLAUDE.md`): Q16 fixed point, the synth's sine table, xorshift noise
  and filters; control-rate maths (delays, gains, filter coefficients, the prop table, the pulse
  table) uses integer approximations as the synth's `pow_q16` does. No float, `sin`, `exp` or
  `pow`.
- **The audio thread:** the engine models are preallocated in the mixer (one pool: two per engine
  voice slot, `kEngineSlots` x 2), each with fixed-size delay lines and pulse queues (10.8 KB an
  engine since #410's faults, 2.7 of them; 23.7 KB a voice with the samples it keeps ahead, and 0.95
  MB for the pool). A variant's compiled spec is immutable; the game thread builds a new one on a
  reload and hands it over through the command ring, and frees the old one only after the mixer has
  let go of it. No allocation, locks or freeing in `Mixer::mix`.

## Cost and levels of detail

- **pre.6, measured** (a 3.8 GHz Xeon W-2235, the recipe's continuous voice): 0.59% of one core
  for a single engine, 0.66% for the two-stage Merlin, 1.22% for the Bf 110's twin, 0.98% for the
  F-22's. The busiest default (your own plus 8 heard, all twins) is about 11%.
- **The model, measured as a scratch prototype** (12 cylinders, events with per-outlet delays and
  jitter, two groups of 4 resonators and a waveguide, flow noise, two whines, a 12-harmonic prop
  and blade noise): **0.20-0.29% of one core per engine**, the same per engine for 1, 2, 9 and 18
  engines.
- **Budget:** 0.5% per engine at full detail (room for the patterns, mechanics, afterfire, turbo),
  with levels of detail by distance and loudness:

  | Level | When | What's dropped | Budget |
  |---|---|---|---|
  | Full | your own engines and the 2 nearest heard planes | nothing | 0.5% |
  | Middle | up to 1,500 u *nc* | one resonator group per side merged, 6 prop harmonics, no valve ticks | 0.2% |
  | Far | beyond | no per-outlet delays (one event stream), one resonator, no blade noise; the parts' angle patterns stay (decided 11: every heard plane) | 0.08% |

- **The worst case:** your own twin plus 8 heard twins = 18 engines: 6 full (3%) + 4 middle
  (0.8%) + 8 far (0.6%), about **4.5% of one core**, against pre.6's 11%. At the setting's maximum
  of 32 heard planes (66 engines), about 9%. Levels change smoothly (a short crossfade of the
  dropped parts), never mid-pulse.

## Determinism and golden hashes

- Integer-only, so a spec and its inputs give the same samples on MSVC and GCC. Each engine's
  random seed comes from its variant, its engine (left or right) and its voice, never the clock.
- **New golden hashes** pin the model: three variants (`merlin-iii`, `bmw801`, `jet-f119`) each at
  idle, cruise and full, for one second, at a fixed listener angle. The existing five synth hashes
  don't move: the recipes stay as the fallback (decided 2) and the model is new code beside the
  synth.
- **As built in step 2** (`tests/test_engine_model.cpp`): the shipped `merlin-iii` and `merlin-66`
  at idle, cruise and full (the sheet's conditions below, one second each, seeded by
  `engine_seed(variant, 0, 0)`), and a test spec using every built line (a whine and a high-cut
  too) through a throttle chop: seven hashes. The rule is MSVC and GCC: clang (Windows) agrees
  locally, and CI's GCC `check` is the proof. The `bmw801` and `jet-f119` hashes come with their
  steps. A tuned Merlin spec changes its hashes on purpose, in the same pull request.
  - **Changed after the review of step 2:** the two idles and the test spec's (a pulse too long
    for its table is shortened to fit, not cut off: The model's numbers; the test spec's 20.3 ms
    pulse was cut at 20 ms even at full power) and the two cruises (decided 30: half throttle,
    1,800 rpm, not 2,650). Full power's didn't move.
  - **Since build plan A and B:** nineteen hashes, the six families at idle, half throttle and
    full (each at its sheet plane's row and prop, seeded by `engine_seed(family, 0, 0)`) and the
    test spec through its chop, now with `closed`, `pipe`, `fan` and `turbo` lines too. Every one
    moved: the decay built a sample at a time (one multiply; its last bits aren't `exp_fixed`'s),
    the phase step's and the load's glides ending exactly, the formants on the groups' sum, a
    stretched pulse filling the table in the spec's proportion, the quieter idle (decided 39), and
    new files and rows. clang (Windows, against the MSVC library) gives all nineteen
    alike; CI's GCC `check` is the proof.
  - **Since decided 52:** the eighteen family hashes moved again in their last bits, each spec's
    new `highcut 20000` (the key's default) putting its engine through the two low-passes; the
    test spec's (already `highcut 6000`) didn't. (The headroom change of the review of build plan
    B had moved all nineteen before.)
  - **Since Japan's families (2026-12-22):** thirty-four, fifteen new ones for the five new specs.
    The nineteen before them didn't move: the model and the older specs are untouched. GCC (Linux)
    gave the new ones; MSVC hasn't been run on them yet.

## The spec files

- **Where:** `custom/sound/engines/<family>.txt`, one per family. None is shipped since decided 58
  (one in `assets/sound/engines/` would still be read, after a `custom/` one of its name); the
  eleven that were are in `tests/engines/`, for the model's tests. Read by the front end, parsed in
  `src/core` (`core/engine_spec.*`, pure). Mistakes are logged by line number and the file is left
  out: the variant falls back to its family's recipe (decided 2). They aren't listed on the sound
  board (decided 20). Live reload as recipes: the sound board picks up a changed file.
- **The game's table** (`core/engine_sound.cpp`) keeps every row (plane, step, engine name, rated
  rpm, blades, reduction) and gains the variant's id (beside the family, which names the fallback
  recipe) and the prop's diameter (sound only, decided 9). Whether a prop is fixed or
  constant-speed no longer matters to the rpm (decided 30), so the table doesn't carry it. A
  missing spec for a row's variant fails a test, as a missing row does now. The Spitfire IX keeps 0.477 on
  every step (decided 23).

An example (values for the shape, not tuned):

    # Merlin 66: two-stage, two-speed. Spitfire IX steps 1 and 3, P-51B and D (V-1650-7).
    name MERLIN 66
    layout vee 12 60
    order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B
    rpm idle 600
    # no vanes yet: no whine until the Merlin's count is found (decided 17)
    supercharger 2 gears 5.79 7.06 level -28
    outlets stubs 6 side spacing 0.15 from 0.6 height 0.3
    pulse rise 0.3 decay 1.2 dip 0.4
    stub 0.12
    formant 220 2 -4
    formant 900 1.5 -10
    formant 2000 1.2 -18
    flow 0.4
    jitter 0.25 timing 0.03 wander 0.03 1.0
    trim 0 -1 1 0 -2 1 0 1 -1 0 2 -1
    valves 0.3
    afterfire 0.3

    # Merlin 72: the Mosquito's shrouded exhausts.
    like merlin-61
    name MERLIN 72
    outlets shroud 2 side length 1.2

The keys: `name`, `like`, `layout` (vee, inverted-vee, radial ROWS, h; cylinders; bank angle),
`order`, `angles` (explicit event angles, the Sabre's pairs), `rpm idle`, `supercharger` (stages,
gears, vanes, level; with no `vanes` it has no whine), `fan` (blades, ratio, level), `turbo` (blades, level, muffle), `outlets`
(stubs, pairs, groups, ring, shroud, turbo; count, sides, places), `pulse`, `stub`, `pipe`,
`formant` (Hz, Q, dB; repeated), `flow`, `jitter`, `trim` (dB per cylinder), `valves`, `gear`,
`afterfire`, `cockpit` (the own-engine pattern), `highcut` (optional). Each has a range; unknown
keys and out-of-range values are mistakes by line.

### What happens to the recipe parts

- **`kind`:** the model's output is an engine sound: it plays at the Engines type volume, as now
  (Type volumes unchanged).
- **`highcut`:** an optional spec line, scaled by `sound.engine_highcut` as now; with a real top
  the model shouldn't need it (no default cut).
- **Twins:** above; `sound.twin_detune` stays, the fixed twin gain goes.
- **Sound Mode:** its settings and muffles stay; the own engine is heard from the cockpit or the
  chase view (above).
- **`sound.*` tuning:** the keys stay. New (proposed): `sound.engine_detail_near_u` and
  `sound.engine_detail_far_u` (the levels' distances), bumping `kTuningFormat`.

## Step 2 as built (2026-12-20)

What the build of step 2 settled where the plan above left it open. The code: `core/engine_spec`
(the format), `core/engine_model` (the model), `game/engine_sheet` (the sheet's renders).

### The spec format

- **Units and ranges** (a value outside is a mistake at its line, and the file is refused):
  - `name TEXT` (1-24 letters, digits, spaces, `- . / ( )`).
  - `layout vee|inverted-vee CYLINDERS ANGLE` (2-24, even; 15-180 degrees), `layout radial ROWS
    CYLINDERS` (1-4; 3-24), `layout h 16|24`.
  - `order`: each event's cylinder(s) as fired. On a vee `1A`/`6B` or `1L`/`6R` (number, then
    bank), or 1 to its cylinders straight through; on a radial 1 to its cylinders; on an h a pair
    `T1/B6` each event, one T and one B (a pair is an h's only). Each cylinder once; at most 24
    events.
  - `angles`: one per event, degrees 0 up to 720 as rounded to the thousandth (719.9995 is 720,
    refused: it would be the next cycle's 0), each above the last (without it, even).
  - `rpm idle RPM` (200-1,500).
  - `supercharger STAGES gears G [G2] [vanes V [V2]] [level DB]` (1-2 stages; 1-2 gears, 1-15; a
    vane count a stage, 3-40; level -60 to 0 dB, default -30). No `vanes`, no whine.
  - `outlets stubs|pairs N side spacing M from M height M` (spacing 0.05-1, from 0-5, height -1
    to 1, metres): a vee's, `stubs` = cylinders / 2 a side, `pairs` = cylinders / 4. A radial's
    are `outlets groups left 1 2 3 right 4 5 6 under 7 8 9` (build plan B): each group named once
    with its cylinders, in any order, every cylinder in one group; a vee's can't be groups, a
    radial's can't be stubs or pairs. `ring`, `shroud` and `turbo` say they come with build plan
    C (the Mosquito's shrouds) or E; an h's outlets with its build (E).
  - `pulse rise MS decay MS dip SHARE` (0.05-2, 0.2-8, 0.05-1), and the whole pulse at rated rpm
    and full load, rise + decay + (rise + 6 x decay) / dip, at most 42.6 ms (the model's pulse
    table, The model's numbers): 0.4, 0.9 and 0.6 (the Merlin 66's) is 11 ms, 0.5, 3 and 0.6 is
    34 ms, 0.5, 3 and 0.4 is 50 ms and refused.
  - `stub METRES [q Q] [level DB]` (0.03-1; Q 0.3-20, default 2; -40 to 12 dB, default -6): its
    quarter-wave ring at 150 / metres Hz (hot gas at 600 m/s), every group's unless a `pipe`
    gives the group its own.
  - `pipe left|right|under METRES [q Q] [level DB]` (as `stub`; one line a group, the first in a
    file replacing its `like`'s): a group's own pipe, its ring and how late its pulses arrive
    (build plan B). A group the outlets don't have is a mistake (a vee has left and right).
  - `closed SHARE` (0.02-1, default 0.125: decided 39): a firing's size at a closed throttle, as
    a share of a full-load firing's.
  - `fan BLADES RATIO [level DB]` (2-40; its turns a crank turn, 0.1-10; -60 to 0 dB at rated
    rpm, default -30): a cooling fan's hum (the BMW 801's).
  - `turbo muffle HZ [level DB]` (100-4,000; -40 to 0 dB, default -6): the exhaust through a
    turbo-supercharger's turbine. No turbine whine (decided 38).
  - `formant HZ Q DB` (20-8,000; 0.3-20; -40 to 12), up to four.
  - `direct DB` (-40 to 12, default 0): the dry pulse beside the resonators.
  - `flow SHARE` (0-1), `jitter SIZE [timing SHARE] [wander DEPTH RATE]` (size 0-1, timing 0-0.4
    of a firing interval, wander 0-0.1 of the rpm at 0.1-5 Hz; each a standard deviation).
  - `trim DB ...` (-12 to 12): one per event **in firing order**, as the comb is fitted.
  - `afterfire SIZE [rate N] [for S]` (0-1; 1-20 pops a second, default 4; 0.2-5 s, default 1.5).
  - `highcut HZ` (100-20,000; none by default, so nothing is cut). Every shipped spec has one of
    its own (decided 52; a test checks, as for the recipes).
  - `valves`, `gear` and `cockpit` are refused as not built yet, naming the step that brings each
    (`cockpit` build plan D). Step 2 refused `fan`, `turbo` and `pipe` too; build plan B built
    them.
- **`like VARIANT`** must be the first setting, VARIANT lower-case letters, digits and `-` (its
  file's name in `custom/sound/engines/`: nothing that reaches another folder, such as `../../x`;
  with none shipped, a `custom/` spec's base must be a `custom/` file too). The base's settings come
  first; each line after replaces the base's whole line (a `supercharger` line its stages, gears and
  vanes together), and the first `formant` replaces all the base's formants. A new `layout` needs
  its `order` given again; a new `order` drops the base's trims unless `trim` follows. A base's
  mistakes, a missing base and a chain over four deep (a loop) are each one mistake at the `like`
  line. Each key once a file (formants up to four). A `layout` line with a mistake is that one
  mistake: the order, its angles and trims aren't read against it; an order with no layout at all
  says "the order needs a layout" once, not "an engine needs a layout" too (build plan A). `#`
  starts a comment. As recipes, the files are plain UTF-8 with no byte-order mark.
- **The two Merlins (step 2):** `merlin-66.txt` was fitted to N1, and `merlin-iii.txt` was `like
  merlin-66` with one stage at 8.588, pairs and a longer stub. Build plan B made them the
  `merlin-2stage` and `merlin` family files (Generic families as built, below).

### The model's inputs (for step 4)

- **`EngineRow`** (the plane's side): rated rpm, blades, reduction (ten-thousandths) and the
  prop's diameter (mm), from the game's table (the diameter joins it in step 4, decided 9).
- **`EngineInputs`**, set any time: `rpm` (Q16; 0 stopped, silent), `load` (Q16 0..1: closed
  throttle 0, full boost 1), `overrun` (Q16 0..1: the prop driving the engine, throttle back in a
  dive; it brings afterfire as a chop does, at idle too since decided 47), `airspeed` (m/s, for the
  helical tip Mach), `firing`, and `highcut` (Q16, the tuning's `sound.engine_highcut` on the spec's
  `highcut`, decided 50; added after C, last, so the inputs' order is kept); and `faults` (#410,
  `core/engine_fault.hpp`: its misfires, coughs, knock, last fuel and backfires, and how it dies;
  none by default, and then it plays exactly as before), and `level` (Q16, 1 by default: how far a
  racing engine is held down before its samples are cut to 16 bits, gliding over a block). The rpm
  is the shared rpm model's (decided 26): the model has **no throttle-to-rpm logic** and no governor
  of its own. The rpm moves to a new value over one control block (5.3 ms), the load over about 40
  ms.
- **`EngineBuild`** = `build_engine(spec, row)`: plain fixed-size numbers, built on the game thread
  and handed over. **`EngineModel`**: `start(build, seed, inputs)`, `set(inputs)`, `render(out,
  count)`; fixed size (7.7 KB in build plan A, 7.9 KB since C, 10.8 KB with #410's faults),
  trivially copyable, allocating nothing; `dropped()` counts firings dropped for want of room (none
  for any spec the parser takes, up to 4,000 rpm) and `load()` is the load as it glides.
  **`engine_seed(variant, engine, voice)`** gives its seed (a family's id since build plan B).

### The model's numbers

- **Control rate** every 256 samples: inputs, wander, the pulse's table, the prop's table,
  afterfire. The crank's phase step glides over each block from exactly where the last ended (so
  a stopped crank's is exactly 0: step 2 truncated the glide and left a stopped crank creeping
  round to a lone firing every 29-219 s); the load glides an eighth of the way a block and ends
  exactly on its target (build plan A). The prop's table is built again only when the rpm, load
  or airspeed has moved.
- **Wander:** every 1 / rate seconds a new target, minus half the last plus 0.87 x depth x a
  normal random number, reached on an S-curve: mean-reverting, so its depth is its standard
  deviation and a few seconds' firing line stays within 1% (a free random walk drifted it).
- **A firing's size:** closed + (1 - closed) x load (`closed` the spec's, an eighth by default
  since build plan A, decided 39: (1 + 7 x load) / 8; step 2 had a quarter, (1 + 3 x load) / 4)
  x its trim x (1 + jitter x a normal number), never below a twentieth of the load's share (so a
  jitter far below the mean doesn't turn a pulse over); at no load the jitter is 1.5 times;
  below a quarter load up to 2% of firings misfire (an eighth of their size). Its timing shifts
  by `timing` x a firing interval x a normal number, at most 40% of it.
- **The pulse's shape:** a raised-cosine rise over `rise`, an exponential decay over `decay` (to
  e^-6), minus a dip: the spike again, `dip` as deep and 1 / `dip` as long, starting one decay
  after the top; scaled so the whole pulse has no area (no offset). The spike-to-dip spacing
  shapes the spectrum: a hump at about 1 / (2 x spacing) and a notch at 1 / spacing (N1's notch
  near 500 Hz). Rise and decay lengthen at low rpm by (rated / rpm)^0.75, rated / rpm taken as 9 at
  most (so at most about 5.2 times), and soften at low load (1.4 times at none); rebuilt when the
  rpm moves 3% or the load a sixteenth.
- **The pulse's table:** 2,048 16-bit samples (42.7 ms, 4 KB a model). The whole pulse, its dip
  and all, always fits: one the stretch makes longer is the pulse that fills the table, its rise
  and decay in the spec's own proportion (build plan A: the stretch is the same on both, so it's
  the same pulse however far it's stretched), so it always ends at its dip's own end (near 0,
  e^-6 of the dip) and the dip's area matches the spike's (its scaling about 1). The Merlin
  two-stage's fills it at no load below about 770 rpm (at its 600 rpm idle it's 0.83 of the
  stretch, at 200 rpm 0.53); above that it's whole as stretched. The parser refuses a pulse too
  long even at rated rpm and full load, and one at its limit is played as written there (a test).
  Step 2 first had a 20 ms table and cut a longer pulse off: below about 2,100 rpm every idle
  pulse ended with a step (at 600 rpm 14% of the spike, at 200 rpm 58%), a click each firing, and
  a pulse the parser accepted could start its dip at the table's end and blow its scaling up (the
  review of step 2).
- **Its rebuild's cost** (build plan A, decided 40): a pulse asked for again with the same shape
  (rise, decay and dip, in 256ths of a sample) keeps its table, so below the fill point (every
  idle) a rebuild costs nothing; each decay is built with one multiply a sample (its first
  sample's e^-x, then e^-1/decay a sample, Q30, from a seven-term series) instead of `exp_fixed`
  each sample; only the samples a shorter pulse leaves are cleared. The table changes only at a
  control block, never mid-block. Pulses already sounding keep reading it (step 4's note, left
  for listening in the game).
- **Flow noise:** white noise low-passed at 1 kHz (12 dB an octave: undarkened it lifted the
  2-5 kHz share over N1's), its level set by each pulse (its size x `flow`) and decaying six
  times slower than the pulse (its decay as stretched: the noise isn't in the table, so it isn't
  shortened with it), fed to the resonators with it. The direct path is held to the resonators'
  input range too.
- **Outlets in step 2:** two groups, a bank's side each (an event's from its cylinder's bank),
  each with the stub ring and the formants; no delays or places yet (step 3).
- **Outlets since build plan B:** up to three groups, a vee's two banks or a radial's named
  `outlets groups` (left, right, under; those in use numbered in that order). Each group has its
  own flow noise and ring (its `pipe`'s, else the stub's). A group whose pipe is longer than the
  shortest group's hears its pulses later by the difference at 600 m/s ((mm - shortest) x 2 / 25
  samples: 0.7 m against 0.3 m is 32 samples, 0.67 ms), the turbulence arriving with them; a new
  modelling choice, so a radial's groups don't all fire into one place at once. The formants run
  once, on the groups' sum (a resonator is linear, so that's each group's through them, summed;
  it keeps a three-group radial's cost near a vee's). Every group is heard from the same place
  until build plan D gives them places and patterns.
- **Room for pulses:** 72 sounding at once, a pipe's wait included: the most the parser allows
  (24 events, a pulse at the limit, the longest pipe) at 4,000 rpm with wander and timing at their
  limits and a dive's pops keeps under it (a test). One past it is dropped and counted
  (`dropped()`), never silently.
- **Afterfire:** a chop is the load falling 0.35 below its recent top (the top falling 0.7 a
  second) at 1.3 times idle rpm or more. Then pops come at `rate` a second for the first half of
  `for`, fading to none over the second half; `overrun` brings them at its share of `rate`. Each
  is one to three pops 3-12 ms apart, 3 x `afterfire` x 0.6-1.0 the size of a full-load pulse,
  through a random group's resonators. A pop carries more turbulence than a firing: flow noise of
  its size x (1 + `flow`), against a firing's size x `flow`.
- **A turbo's muffle** (`turbo`, build plan B): the whole exhaust (pulses, rings, formants, flow
  noise and pops) through one 12 dB-an-octave low-pass (the synth's) at its Hz and at its level,
  as pre.6's turbo recipes low-passed their bark at 700 Hz; the prop and the fan aren't muffled.
- **A cooling fan's hum** (`fan`, build plan B): a sine at rpm / 60 x blades x ratio, its level at
  rated rpm falling with (rpm / rated)^2 (a fan's tone grows with its tip speed), to nothing
  stopped, faded from 16 kHz to nothing at 20 kHz as the whine. Heard from everywhere alike until
  build plan D, which should weight it ahead ("mostly heard from ahead": the fan is at the
  cowling's mouth, and the BMW 801's open front blows it forward), as the prop's harmonics are.
- **The prop:** its tips' helical Mach from rotation and airspeed; harmonic m's level from
  Gutin's form, x = 0.8 x tip Mach (at most 0.97), its Bessel term (of order n = m x blades,
  Debye's form) approximated as sqrt(m x blades / s) x (x e^s / (1 + s))^(m x blades) with
  s = sqrt(1 - x^2), times its share of the torque (0.2 + 0.8 x load); 12 harmonics in a one-cycle
  table. Blade noise: noise band-passed at 10 times the blade-pass (Q 0.8), swelling once a
  blade-pass, by torque x Mach^2. Heard abeam until step 3.
- **The whine** (with `vanes` only): each stage at rpm x its high gear x vanes / 60, its level by
  load. Below idle its level falls with the rpm, to nothing stopped (not a tone frozen at its last
  phase, an offset); and each stage's tone fades from 16 kHz to nothing at 20 kHz, so none
  reaches 24 kHz and folds back down (the ranges allow 3,000 x 15 x 40 / 60 = 30 kHz). The fade
  doesn't touch a found whine: the Allison's is about 6.6 kHz at 3,000 rpm.
- **Level:** full power at about -19.5 dBFS RMS, half-throttle cruise -25, idle -39 in step 2
  (-45 since build plan A's quieter idle); pre.6's Merlin recipes reach -17.8 (decided 15).

### The sheet's renders

`--sound-sheet` renders each engine family that has a `custom/` spec on the model as a
representative plane (every family with a shipped spec until decided 58; build plan B; its row's
rated rpm, blades and reduction, and its prop's diameter: its plane doc's, else a typical one for
its blades, decided 9):

| Family | Plane | rpm, blades, reduction | Prop |
|---|---|---|---|
| `merlin` | Spitfire I step 0 (Merlin III) | 3,000, 3, 0.477 | 3.28 m: typical (its doc gives none) |
| `merlin-2stage` | Spitfire IX step 1 (Merlin 66) | 3,000, 4, 0.477 | 3.277 m (Rotol, 10 ft 9 in) |
| `db60x` | Bf 109G-6 step 0 (DB 605A-1) | 2,800, 3, 0.594 | 3.0 m (VDM) |
| `bmw801` | Fw 190A-8 step 0 (BMW 801D-2) | 2,700, 3, 0.543 | 3.3 m (VDM) |
| `double-wasp` | F6F-3 step 0 (R-2800-10) | 2,700, 3, 0.5 | 3.988 m (Hamilton Standard, 13 ft 1 in) |
| `double-wasp-turbo` | P-47D step 0 (R-2800-63) | 2,700, 4, 0.5 | 3.708 m (Curtiss Electric, 12 ft 2 in) |
| `kotobuki` | Ki-27b step 0 (Ha-1b) | 2,600, 2, 0.6875 | 2.9 m |
| `sakae` | A6M2 step 0 (Sakae 12) | 2,550, 3, 0.6875 | 2.9 m |
| `sakae-stacks` | A6M5 step 0 (Sakae 21) | 2,750, 3, 0.5833 | 3.05 m |
| `ha109` | Ki-44 step 0 (Ha-109) | 2,650, 3, 0.6875 | 3.0 m |
| `homare` | Ki-84 step 0 (Ha-45-21) | 2,900, 4, 0.5 | 3.05 m |

Each is six seconds after a quarter-second settle, seeded by `engine_seed(family, 0, 0)`, as
`model-FAMILY-CONDITION.wav` (20 ms fades at its ends) and `.png` (its firing frequency marked),
with its numbers, measures and render cost in `numbers.txt`:

| Condition | rpm | Load | Airspeed |
|---|---|---|---|
| `idle` | the spec's idle | 0 | 0 |
| `half` | half throttle: the spec's idle + half of rated less idle | 0.5 | 120 m/s |
| `full` | rated | 1 | 150 m/s |
| `chop` | rated | 1, then 0 from 3 s | 150 m/s |

`half` is one throttle setting as the game plays it (decided 30: the rpm follows the throttle in
a straight line from idle to rated); step 2 called it `cruise`, and its first renders took a
governed 2,650 at half load. Step 2's `n1-2630` (N1's ground run-up, 2,630 rpm at 0.45) went with
build plan B: no recording is a sound's test now (decided 32), and no test needs it.

### Results (step 2)

**The Merlin 66 against N1** (2,630 rpm, the sheet's render against N1's 120-126 s; the comb with
12 cylinders). Re-run after the review's fixes: the same render, sample for sample (its pulse fits
the old table too, so nothing in it moved):

| Measure | Render | N1 | Target | |
|---|---|---|---|---|
| Firing line | 260.4 Hz | 263.0 | within 1% of 263.0 | pass (-1.0%) |
| Pulse prominence | +8.9 dB | +6.8 | N1 + 4 or less | pass |
| r(T); r(half), r(cycle) | -0.07; 0.23 | 0.02; 0.18 | 0.25 or less; one above r(T) | pass |
| Comb mean | 2.7 dB | 2.4 | within 2 dB | pass |
| Comb k = 4, 8, 12, 16, 20 | 17.2, 8.2, 8.9, 4.5, 1.6 | 20.4, 8.2, 6.8, 1.0, 3.2 | each within 6 dB | pass |
| Wander; interval spread | 2.3%; 0.22 | 4.2%; 0.23 | 0.5-5%; 0.18 or more | pass |
| Third octaves 100 Hz-2 kHz | worst 5.3 dB off (2 kHz) | | within 6 dB | pass |
| Centre | 367 Hz | 467 | within 30% | pass |
| Roughness 2k, 4k | 0.57, 0.49 | 0.83, 0.55 | N1 + 0.1 or less | pass |
| Kurtosis; crest | 3.3; 12.7 dB | 3.3; 13.1 | 3.5 or less; 14 or less | pass |
| Brightness: slope 250 Hz-4 kHz | -11.4 dB/oct | -9.8 | about -10 (decided 14) | pass |
| Loudness: RMS (full power) | -19.6 dBFS | pre.6 -17.8 | no louder than pre.6 (decided 15) | pass |
| 2-5 kHz share | -28.2 dB | -24.3 | N1's or less | pass |

Across eight other seeds seven pass every line; one's firing line is 1.3% high (its six seconds'
wander).

**Idle against R4** (R4's 6-9 s, the model at 1,200 rpm and no load, six seconds seeded as the
sheet's; not a step-2 target), before and after the pulse's click fix:

| Measure | Before | After | R4 |
|---|---|---|---|
| Pulse prominence | +15 dB | +15 dB | +6 |
| Kurtosis; crest | 4.8; 15.1 dB | 4.9; 15.1 dB | 3.1; 13.9 dB |
| Wander | 1.0% | 1.0% | 4.3% |
| The sheet's idle (600 rpm): kurtosis; crest; pulse | 5.5; 16.2 dB; +14 | 6.4; 16.3 dB; +15 | |

So the click wasn't what made the idle spiky (at 1,200 rpm its step was 2% of the spike): the
model's idle is spikier, more periodic and steadier than R4's, left for the owner's ear and a
later fit. At 600 rpm the fixed idle reads spikier than before, likely because the old step was a
second, smaller click between the spikes (spreading the energy, which the kurtosis reads as less
spiky) and the pulse is now 0.83 of its stretch (fitting the table). **Cost** (MSVC Release, the
3.8 GHz Xeon W-2235 above, 30 s renders three times, after the fixes): 0.27-0.32% of one core per
engine at idle, 0.30-0.34% at half-throttle cruise, 0.35-0.43% at full power: under the 0.5%
budget. Swept from idle to full and back every four seconds without a pause (the pulse rebuilt
every few blocks, up to 2,048 samples long at low rpm), 0.57-0.65%: over it while the throttle
moves.

## Generic families as built (build plan A and B, 2026-12-20)

Build plan A (the model's fixes) and B (the first families) as built. What each family is meant to
be is said here; whether it is is the owner's ear (decided 32).

### A: the model's fixes

- **The rebuild's cost** (decided 40): a rebuild whose shape doesn't change keeps its table, each
  decay is one multiply a sample, and a stretched pulse past the table is the same pulse however
  far (The model's numbers). Also the prop's table only when its inputs move, and the formants
  once on the groups' sum. **Cost** (MSVC Release, the 3.8 GHz Xeon W-2235 above, 30 s renders
  three times, each family at its sheet plane's row): steady **0.21-0.31%** of one core per
  engine (idle 0.21-0.29, half throttle 0.22-0.31, full 0.21-0.30; the BMW 801's three groups the
  dearest), and swept from 600 to 3,000 rpm and no load to full and back every 4 s
  **0.29-0.41%** (step 2: 0.57-0.65%). Under the 0.5% budget either way.
- **Step 4's list:**
  - A stopped engine stays silent: the phase step's glide ends exactly on its target, so a
    stopped crank's step is exactly 0 (a test: four minutes after a stop nothing moves; a
    two-pole filter's last bit may sit at -2 of 32,767, still).
  - The load's glide ends exactly on its target (a test).
  - `kMaxActivePulses` raised to 72, with a count of any dropped (a test at the parser's worst
    case: none).
  - Tests added: a pulse at the parser's limit is played as written at rated rpm and full load
    (and fills the table in its own proportion below), and one each for the measures
    `above_4k_db`, `below_150_db`, `r_two`, `comb_max`, `comb_signal` and `comb_re_firing`
    (`tests/test_sound_sheet.cpp`). The whine tests stay as they are (no spec has a whine).
  - A missing `layout` is reported once.
  - Pulses already sounding keep reading a rebuilt table: left for listening in the game, as the
    list says.
- **A quieter idle** (decided 39): a spec line, `closed`, an eighth by default, (1 + 7 x load) / 8
  (step 2's quarter). Idle went from about -39 dBFS to -45 on the Merlins.

### B: the families

Six spec files (in `tests/engines/` since decided 58), named by family id: the five of decided 35
and 42 and the P-47's `double-wasp-turbo` (the owner's answer, decided 45; the BMW 801's fan,
decided 46). `merlin-iii.txt` and `merlin-66.txt` are gone; the Merlin 66's values are the
`merlin-2stage` family's. No spec gives `vanes` (decided 38). Layout, firing order and outlets come
from each family's real engine; the rest is generic, set by ear within the two guards:

| Family | Layout, order | Outlets | Pulse (ms) | Idle | Its own values, and why |
|---|---|---|---|---|---|
| `merlin-2stage` | vee 12 60, the Merlin's [S1] | stubs 6 a side, stub 0.17 m | 0.4, 0.9, 0.6 | 600 | Step 2's Merlin 66 (fitted to N1) as it was, its supercharger line gone (no whine). |
| `merlin` | as `merlin-2stage` (`like`) | pairs 3 a side (the early Merlins' ejectors), stub 0.22 m | as above | 600 | The single-stage Merlins: the same engine, a longer ejector pipe ringing lower (680 Hz against 880). |
| `db60x` | inverted-vee 12 60, 1 8 5 10 3 7 6 11 2 9 4 12 [S10] | stubs 6 a side, height -0.3 (under the crank), stub 0.15 m | 0.45, 1.05, 0.6 | 600 | Bigger cylinders (34-36 L) blowing down longer; formants lower (240, 380, 1,150 Hz against 270, 420, 1,300); a deeper half-turn lope (trims 3 -6 1, R5's DB 601 the strongest); steadier rpm (wander 0.6% against 1.1%: the 109 recordings' 0.3-0.7%); fewer pops (0.3: direct injection). |
| `bmw801` | radial 2 14, the fourteen's 1 10 5 14 9 4 13 8 3 12 7 2 11 6 [S5] *nc* | groups: left 12 13 14 1, right 2 3 4 5, under 6-11 (thirteen outlets [S4], 9 and 10 sharing; which cylinders feed which *nc*), stub 0.3 m, pipe under 0.7 m | 0.45, 1, 0.6 | 550 | Smoother than a vee (jitter and timing 0.1); the under group's longer pipes ring lower and arrive 0.67 ms later, so the groups take turns (left, under, right round the order: lines at 9/14 and 5/14 of the firing); wander 1% (the Fw 190's 2.6%); fewer pops (direct injection); its fan (below). |
| `double-wasp` | radial 2 18, 1 12 5 16 9 2 13 6 17 10 3 14 7 18 11 4 15 8 [S5] | groups: left 10-18, right 1-9 (each side's collector *nc*), stub 0.5 m q 1.2 (a collector rings lower and duller) | 0.6, 1.2, 0.5 | 500 | The biggest (45.9 L): the longest, softest blowdown, formants lowest (210, 340, 950); alternate firings ±1.5 dB, a half-rate voice under the 405 Hz firing (the F4U-4 pass's strongest line, pre.6's too). |
| `double-wasp-turbo` | as `double-wasp` (`like`) | as `double-wasp` | as above | 500 | `turbo muffle 700 level -2`: the exhaust through the turbine, one 12 dB-an-octave low-pass at 700 Hz (pre.6's turbo recipes' bark filter) and 2 dB down; fewer pops (0.25). No turbine whine. |

The BMW 801's **fan**: `fan 12 1.72 level -20`, a soft hum at its blade-pass, 12 blades at 1.72 x
crank ([17]; 3.17 x the prop's), 929 Hz at 2,700 rpm, its line about 20 dB under the firing
line's at full power (the sheet's spectrum), and falling with the rpm squared (189 Hz and 28 dB
softer at its 550 rpm idle, lost under the exhaust). One level for now; build plan D gives it its
pattern, mostly heard from ahead.

**The renders** (`--sound-sheet`, The sheet's renders; six seconds each):

| Family | Idle RMS | Full: RMS, peak | Firing line | Centre | Kurtosis | Above 2 kHz | Pulse; comb mean |
|---|---|---|---|---|---|---|---|
| `merlin` | -45.0 | -19.0, -7.2 | 298.7 Hz (300) | 383 Hz | 3.1 | -28.7 dB | +13; 2.6 |
| `merlin-2stage` | -45.1 | -19.6, -7.3 | 298.9 Hz (300) | 415 Hz | 3.4 | -27.2 dB | +11; 2.4 |
| `db60x` | -44.9 | -19.8, -6.9 | 279.8 Hz (280) | 406 Hz | 3.4 | -27.8 dB | +10; 3.3 |
| `bmw801` | -43.8 | -19.2, -9.2 | 314.4 Hz (315) | 316 Hz | 2.2 | -34.5 dB | +9; 4.0 |
| `double-wasp` | -40.9 | -19.3, -7.2 | 403.7 Hz (405) | 338 Hz | 2.8 | -31.6 dB | +13; 2.2 |
| `double-wasp-turbo` | -43.1 | -22.1, -10.0 | 405.5 Hz (405) | 301 Hz | 2.7 | -49.1 dB | +13; 2.5 |

**The guards** (decided 32), at full power: every family's RMS is under its pre.6 recipe's
(`merlin` -19.0 against -17.9, `merlin-2stage` -19.6 against -17.8, `db60x` -19.8 against -17.9,
`bmw801` -19.2 against -18.6, `double-wasp` -19.3 against -17.7, `double-wasp-turbo` -22.1
against -17.9), and none is brighter above 2 kHz than the `merlin-2stage` (step 2's Merlin 66),
-27.2 dB, which is the guard itself.

**What makes each its own,** in numbers: the V12s fire 12 a cycle with a strong half-turn line
(k = 4: 19-22 dB) and a centre near 400 Hz; the DB's half-turn line is the strongest (22 dB), its
firing note 280 Hz, its rpm the steadiest, its spectrum with a hump near 1 kHz (its short stubs)
over a dip near 600 Hz. The radials' pulses stand out no less as a group (+9 on the BMW 801,
+13 on the Double Wasps, against the V12s' +10 to +13), but their sound is darker (centres
300-340 Hz, 32-35 dB down above 2 kHz). The BMW 801 fires 14 a cycle with its groups
taking turns (comb lines at 5/14 and 9/14 of the firing, a mean of 4 dB) and its fan's line at 929
Hz. The Double Wasp fires 18 a cycle, 405 Hz at rated, its half-rate voice at 203 Hz the loudest
line; the turbo's is the same engine 3 dB quieter and far darker (49 dB down above 2 kHz: a broad
hump to 1 kHz, falling 12 dB an octave above). The inverted vee's outlets under the crank are
heard only once build plan D gives the groups their places: until then the DB differs from the
Merlins by its values, not its layout.

### The review of B, and C: the families in the game

**Headroom** (the review of B): every shipped family's full and chop renders peak at -6 dBFS or
lower at the model's output, each engine of four voices (a test). Met by the whole engine 1 dB
down (`kEngineGain` 15,500 to 13,815) and the afterfire's pops half the size (`kPopGain` 3 to
1.5); the mixer has no limiter or soft clip. A twin's two engines add as in air, no twin gain:
at the model's output their peaks meeting at once would reach about -1.2 dBFS at worst on the
sheet's rows, under full scale. That holds at the model's output only (corrected in the review of
C): the mixer then plays your own engine at `sound.own_engine` (ARCADE, 0.4) or
`sound.sim_own_engine` (SIMULATION, 1.0), each allowed up to 2, centred at 0.707 a side. Measured
on every twin on the model (the Bf 110C's five steps and the He 111B-2 on `db60x`, the Mosquito
FB.VI's three on `merlin` with its shrouds), eight seeds each, full power and through a chop:

- **The bound** (each engine's own peak landing on the same sample): -0.8 dBFS at the model's
  output at worst (the Bf 110C's step 2), -3.8 dBFS through the mixer at a gain of 1. Your own
  twin stays under full scale up to a gain of about **1.5** (the Mosquito's, shrouded, up to 2.7),
  so at the defaults (0.4 and 1.0) always; at the keys' most, **2.0**, its peaks could reach
  **+2.3 dBFS** and be held at full scale (the mixer's clip).
- **As they fell:** the two never summed that high; the most was -2.9 dBFS at the model's output,
  -5.9 dBFS through the mixer at 1 (clipping only above 1.98; +0.1 dBFS at 2.0). The cockpit's
  muffle in SIMULATION (2 kHz under a canopy) takes a little more off.

Whether a twin gets a gain, the keys a cap or the mixer a limiter is the owner's (an open question
from the review of C); nothing changed here. The sheet's peaks (dBFS), before and after:

| Family | Full | Chop |
|---|---|---|
| `merlin` | -7.2, -8.2 | -4.1, -8.2 |
| `merlin-2stage` | -7.3, -8.3 | -1.0, -7.9 |
| `db60x` | -6.9, -7.9 | -6.9, -7.9 |
| `bmw801` | -9.2, -10.2 | -9.2, -10.2 |
| `double-wasp` | -7.2, -8.2 | -7.0, -8.2 |
| `double-wasp-turbo` | -10.0, -11.0 | -10.8, -11.8 |

**The guards, now tests** (decided 32, `tests/test_engine_model.cpp`): each family at full power on
its sheet row is no louder (RMS) than its pre.6 recipe as the game plays it (the synth's steady
voice at full throttle), and no brighter above 2 kHz than a pinned -27.2 dB (step 2's Merlin 66,
now `merlin-2stage`). After the headroom change, both measured from 1 s: RMS -20.0, -20.6, -20.8,
-20.3, -20.2 and -23.2 dBFS (`merlin`, `merlin-2stage`, `db60x`, `bmw801`, `double-wasp`,
`double-wasp-turbo`) against the recipes' -16.7, -16.6, -16.9, -17.4, -16.5 and -16.6; above
2 kHz -28.7, -27.2, -27.8, -34.5, -31.6 and -49.1 dB. (B's renders table above is from before the
headroom change: each family is about 1 dB quieter now.)

**C, as built:**

- **Which planes:** every plane whose family has a good spec plays the model at its own row: the six
  families' planes then, only a `custom/sound/engines/FAMILY.txt`'s since decided 58. The other
  families and the jet keep their recipes. A missing spec, or one with mistakes (logged by line as
  it's read, and again on every reload), leaves its family on its recipe (decided 2). The specs are
  watched with the recipes, all read again when any changes (one may be another's `like`), and a
  changed spec starts its engines again.
- **The table** (`core/engine_sound.cpp`) gained each row's prop diameter (decided 9, hidden: the
  plane doc's where it gives one for that prop, else a typical one for its blades, Still
  unconfirmed) and the Mosquito's shrouds (decided 44: its rows, not its family); `engine_row`
  is the model's row.
- **Fed from the revs** (decided 26, 30): `core/engine_listen` keeps an `EngineRevs` for every
  plane heard, stepped at the tick shown, and yours in a joined game at your own (`RevsClocks`,
  since #408's decided 43; cosmetic, nothing on the network). Each engine's rpm is
  its revs times its row's rated rpm (a twin's right engine `twin_detune` higher, decided 19), its
  load `engine_load` (the throttle while it runs), it fires while it runs, and the plane's
  airspeed (m/s) goes to its prop's tips. A running engine's overrun (a dive's afterfire,
  decided 47) and the tuning's high-cut scale (decided 50) go with them: below.
- **Idle:** each engine idles at its spec's `rpm idle` over its row's rated rpm
  (`RevsInput::idle_share`, `idle_share_of`; `revs.idle_share` for a family on its recipe), the
  tachometer's too, so the needle and the sound idle together (a Spitfire IX at 600 / 3,000).
- **Running:** one rule, `engine_running` (flying and switched on), moved to `core/engine_revs`
  and used by both; `revs_input` now needs it too, so the tachometer reads stopped once a plane
  has crashed, gone home or been shot down, as the sound does.
- **An engine still running as its plane lands or crashes** (note 7) stops firing at once and is
  heard spinning down (its prop and fan, where it's heard from) while its revs fall; it's let go
  once they're under 1% (`kSpunDown`, about 1.5 s at `revs.settle_s` 1). A body that's gone is let
  go at once.
- **One that stops in the air** dies by its cause (#410, `design/sound_blasts.md`, Dying), a twin's
  while the other plays on, and then falls silent. Patched up, it runs again.
- **The mixer** (note 6): a pool of `kEngineModelVoices` (40) voices' engines set aside when it's
  made (two models each, 10.8 KB a model, 0.95 MB), a `StartEngine` command (never thinned), each
  engine-model voice's pitch a time scale (Doppler: resampled, a straight line between samples,
  within 0.5-2), a fade in over 0.3 s and out over 0.4 s (the recipes' attack and release, start
  values), retired at the fade's end or once every engine is `silent()`. Gain, pan, muffles, the
  Engines type volume and pausing as every voice; `sound.voice_cap` and `sound.engine_voices`
  unchanged. No direction effects (decided 43).
- **Sound Mode, muffles and twins** as before: your own engine centred (ARCADE's bed, SIMULATION's
  loud engine through your cockpit), the others panned, Doppler'd and muffled.
- **The sound board** (TEST builds): as a plane (Q/E, `--board-as`) whose family has a good spec,
  Enter and F play the model on that plane's row, as heard in flight since decided 49 (below),
  and the panel says ENGINE MODEL (and SHROUDS) or RECIPE and why, with the spec's high-cut. Its
  waveform is still the recipe's preview. The specs aren't listed. The reference playback beside
  the model (decided 20) is left for later.
- **Cost** (the sheet's `model-busy` lines, your own and 8 heard on the model through the mixer):
  2.5% of a core with single engines, 4.7% with every plane a twin (18 engines); pre.6's busiest
  was about 11%.

### Decided 47-50, and the review of C (as built)

- **A dive's afterfire (decided 47).** `core/engine_listen`, pure and cosmetic (nothing on the
  network): `level_speed_u_s(aero, flight, throttle)` is the speed the flight model settles at
  hands-off with that throttle, from its own thrust and drag (`core/flight.hpp`): slowing from
  above, the fastest speed where they balance; where the throttle can't hold the plane level
  anywhere (below about a third on the shipped planes, `flight.level_power`), the stall's margin
  it sinks at (`stall_u_s` + `stall_margin_u_s`). Full throttle gives its top speed
  (`max_level_u_s`). A Spitfire IX: 52 u/s up to 30% throttle, then 139 at 35%, 207 at 60%, 258
  at full; flown for two minutes in the flight model it settles there (a test). The overrun is
  `overrun_of(throttle, speed, level, flight)` = **back x dive**:
  - back = (`kOverrunThrottle` - throttle) / `kOverrunThrottle`, held to 0..1: all of it at a
    closed throttle, none from `kOverrunThrottle` (**0.3**) up;
  - dive = (speed - from) / (`dive_limit_u_s` - from), held to 0..1, where from = the level speed
    at that throttle + `kOverrunFrom` (**0.05**) of its top speed: none in level flight or just
    over it, all of it at the dive limit.

  Start values (constants beside the formula in `core/engine_listen.hpp`, set by ear, decided 32;
  not tuning keys). On the shipped planes a shut throttle at the plane's top speed gives about
  0.5-0.55 (half the spec's afterfire rate, about 2 pops a second at the default 4), 0.6 at 1.1
  times it and 1 at the dive limit; 15% throttle at 1.3 times top speed about 0.38. `body_overrun`
  takes a plane's own rules (`plane_of`) and its engine's power as damaged (`aero_now`), and gives 0
  to a plane not flying; every running engine of the plane gets it, a dead one nothing. It's sent
  by `kLoadStep`, and at once when it comes or ends. In the model a dive's overrun now pops at any
  rpm the engine turns at: the revs follow the throttle (decided 30), so a dive with it shut turns
  at idle, where C's "not near idle" kept every pop out. A chop's pops are as they were (not near
  idle, at their rate for half their time then fading), and a stopped engine pops nothing.
  `body_overrun` gives 0 before it looks for the level speed when the plane is no faster than the
  least level speed it can have (the stall's margin, or the search's last step should float
  rounding end it a hair under) plus `kOverrunFrom` of its top speed: the dive's share is 0 there
  by the same float steps (the review of C's fixes). The same result at every speed, a test
  checks, for less work at a slow plane.
- **Overrun from cruise (decided 51): kept.** No plane holds level flight with the throttle shut,
  so closing it at speed in level flight pops while the plane slows, more in a dive. The review's
  figures, flown in the flight model: a Spitfire IX closing the throttle at its top speed in level
  flight pops for about 19 s, a P-47D for about 30 s; a turn-fighter AI pulling its throttle to 0
  pops too.
- **The board at flying speed (decided 49).** The model's airspeed on the board is
  `level_speed_u_s` for that plane at that engine step (`fit_plane`) at the board's throttle, in
  m/s as the game gives it (`airspeed_m_s`): the speed it flies level at, so no overrun. Its rpm
  follows the throttle as the game's revs do (an `EngineRevs` stepped by the board's clock in the
  world's ticks, `revs.*`: about a second to settle), starting on its aim; the throttle line shows
  where the revs head and the speed ("THROTTLE 100%: 3000 RPM AT 407 MPH", a Spitfire IX at step
  1). Below about a third of the throttle a plane can't fly level, so the board plays it at the
  stall's margin it would sink at.
- **`sound.engine_highcut` on the model (decided 50).** The recipes' rule exactly (`core/synth`):
  a spec with a `highcut` line plays at that cutoff times the key's scale (`highcut_q16`, 1/8 to
  8), held to 10 Hz-20 kHz, two low-passes in a row, the scale gliding over 480 samples (10 ms)
  when the key moves; a spec with no `highcut` line cuts nothing, whatever the key, as a recipe
  with none. The board's panel shows it as for a recipe: `HIGH CUT 20000 HZ (ITS SPEC)`,
  `HIGH CUT 20000 HZ X0.50: 10000 HZ`, or (a `custom/` spec with none) `NO HIGH CUT (ITS SPEC)`.
- **The six specs' `highcut 20000` (decided 52).** Each shipped spec has a `highcut 20000` line of
  its own (the two `like` children too, so each family's cut is set in its file), so the key
  scales every family as it does every recipe: 0.5 cuts at 10 kHz, 0.125 at 2.5 kHz; above 1
  nothing more, as no cut goes past 20 kHz. A shipped spec without the line fails a test, as an
  engine recipe without one does. At the key's default of 1 the sheet's figures are as they were:
  every peak and RMS within 0.1 dB, and every above-2 kHz share within 0.1 dB but one, the P-47's
  idle (-50.7 to -49.7 dB of the whole), whose top already sat at the 16-bit floor (about -95
  dBFS) and gained the two filters' own rounding. That rounding shows above 4 kHz in the quiet
  renders too, all near -100 dBFS (the idles up to 0.4 dB, the P-47's half 1.1 dB and idle 2.8
  dB); at full power the 20 kHz band falls 2-3 dB (16 kHz's up to 1 dB), 70 dB or more under the
  whole. The headroom and guard tests pass as before; the eighteen family golden hashes moved
  (their last bits), the test spec's didn't. The two low-passes cost about 0.04% of a core an
  engine: the model's renders 0.25-0.31% (were 0.21-0.29%), the sheet's busiest 2.8% with single
  engines and 5.3% with twins (were 2.4% and 4.6%).
- **A spec or family put on the model while its bank waits** (the review of C, 1). `Audio::update`
  makes a new bank only while fewer than 8 banks are out, the one the audio plays counted: it waits
  while that one and 7 old ones (their last voices playing) are, so a library read again could be
  ahead of the bank the audio plays. `game/engine_sounds` now reads the library's recipes and
  specs only once the bank made from that version is handed over (`Audio::has_version`), so a
  family goes onto the model, or a changed spec starts its engines again, only with its build there
  to start them on. A Start the front end has no voice for (no handle, or the bank without the
  family's build) lets its slot go (`EngineListen::forget`), and the next frame starts it again. A
  Start the audio thread refuses (the mixer's: the effects bus full of louder voices, or every
  engine-model voice in use with none fading out) has its voice on the main thread, so it isn't
  started again: that engine stays silent while it's heard, as it always has on a recipe (the
  review of C's fixes). The board waits the same way before starting a playing loop again on a
  changed library.
- **The mixer** (the review of C, 4): `play_engine` checks it can have a voice before taking a
  fading voice's engines, so one that can't start ends nothing.
- **A stopped engine's pulse** (the review of C, 4): while nothing fires, its pulse table isn't
  built again as the revs fall (no new pulse needs it; the last ones ring out on the table they
  began on). The prop's table still follows the revs: the prop is what's heard spinning down. The
  golden hashes don't stop an engine, so they hold.

## Japan's families (2026-12-22)

Five more generic families, asked for by the contributor, 2026-12-22. **The owner chose their
recipes over them, 2026-12-25** (decided 58 and 60). The engines behind them, their sources and what
each is meant to be are in `design/sound_engines.md`, Japan's engines (20 to 24). Built as build
plan B's, within the same guards, and with the owner's rules: no `vanes` (decided 38), the idle as
quiet as the others' (`closed` left at its eighth, decided 39), a `highcut 20000` line each (decided
52). Nothing in the model changed for them.

| Family | Layout, order | Outlets | Pulse (ms) | Idle | Its own values, and why |
|---|---|---|---|---|---|
| `kotobuki` | radial 1 9, 1 3 5 7 9 2 4 6 8 | groups: left 1 6 7 8 9, right 2 3 4 5 (*est.*), stub 0.5 m q 1.2 | 0.55, 1.15, 0.5 | 500 | 2.7 L a cylinder through a collector ring: a long, soft blowdown, formants low (200, 330, 900 Hz); the most uneven of the five (jitter 0.13, timing 0.12, trims to 1.2 dB, wander 1%). |
| `sakae` | radial 2 14, rear 3, front 4, rear 5 and so on | groups: left 1 2 3 4 12 13 14, right 5 to 11 (*est.*), stub 0.45 m q 1.2 | 0.4, 0.95, 0.55 | 500 | 2 L a cylinder, quicker pulses, formants a little higher (240, 385, 1,050 Hz); alternate firings 1 dB apart. |
| `sakae-stacks` | as `sakae` (`like`) | groups: left 3 4 13 14, right 5 6 8 9 10, under 1 2 7 11 12 (*est.*), stub 0.28 m q 1.4, pipe under 0.42 m | 0.36, 0.85, 0.6 | 500 | Separate stacks: a shorter, sharper pulse, short pipes ringing higher, formants higher and louder (265, 420, 1,200 Hz). |
| `ha109` | radial 2 14, the Sakae's round from rear 1 | as `sakae`'s, stub 0.55 m q 1.2 | 0.55, 1.15, 0.5 | 500 | The Kotobuki's big cylinders, fourteen of them: long pulses, the lowest formants of the fourteens (210, 340, 950 Hz), alternate firings 1.4 dB apart, a half-rate voice under the note. |
| `homare` | radial 2 18, rear 4, front 5, rear 6 and so on | groups: left 3 4 5 16 17 18, right 6 7 8 10 to 13, under 1 2 9 14 15 (*est.*), stub 0.28 m q 1.4, pipe under 0.42 m | 0.38, 0.9, 0.55 | 500 | Small cylinders, separate stacks, firing fastest: formants 250, 410 and 1,150 Hz, the steadiest of the five (jitter 0.09, timing 0.08, wander 0.6%). |

**The renders** (The sheet's renders; six seconds each, at the model's output):

| Family | Idle RMS | Full: RMS, peak | Chop peak | Firing line | Centre | Kurtosis | Above 2 kHz | Pulse; comb mean |
|---|---|---|---|---|---|---|---|---|
| `kotobuki` | -46.6 | -20.2, -9.5 | -9.5 | 195.3 Hz (195.0) | 246 Hz | 2.6 | -38.3 dB | +15; 2.7 |
| `sakae` | -46.2 | -20.2, -11.2 | -11.6 | 297.2 Hz (297.5) | 324 Hz | 2.1 | -34.8 dB | +16; 2.3 |
| `sakae-stacks` | -46.4 | -20.0, -10.0 | -10.0 | 321.4 Hz (320.8) | 373 Hz | 2.3 | -31.4 dB | +17; 4.4 |
| `ha109` | -44.3 | -19.7, -9.4 | -9.4 | 309.9 Hz (309.2) | 310 Hz | 2.2 | -36.0 dB | +13; 2.4 |
| `homare` | -45.1 | -20.0, -10.1 | -10.2 | 436.4 Hz (435.0) | 441 Hz | 2.2 | -30.4 dB | +17; 3.9 |

- **The guards** (tests): every full and chop peak is under -6 dBFS; each full RMS is under its
  fallback recipe's; none is as bright above 2 kHz as -27.2 dB.
- **The level:** full power about -20 dBFS and idle -44 to -47, where the first six are (-20 to -21,
  the turbo -23; idle about -42 to -46).
- **The exhaust, in numbers:** the A6M5's stacks against the A6M2's ring: the centre 373 Hz against
  324, 3.4 dB more above 2 kHz, and the groups' turns stronger (comb mean 4.4 dB against 2.3).
- **The size, in numbers:** the Ha-109 against the Sakae: the centre 310 Hz against 324 at a firing
  note 12 Hz higher, 1.2 dB less above 2 kHz.
- **Cost:** 0.13 to 0.18% of a core an engine on the PC they were made on (another than the tables'
  above); the busy mix there 1.5% with nine engines, 2.9% with eighteen.
- **Since decided 58** the five play their recipes, with pops, as every family does.

## The families on recipes (decided 57 and 58, 2026-12-25)

The owner heard eighteen families on the model beside their old recipes, the seven inline ones first
and then the eleven that had flown on it, and chose the recipes both times: "a steadier, cleaner
note, and fuller, more body", then "Use the old with pops". So **all 23 piston families play their
recipes,** exactly as they were, and gained one thing: they pop after a throttle chop, as the
model's Merlin did.

- **The eleven specs** left `assets/sound/engines/` for `tests/engines/`, where the model's tests
  read them. The build clears `sound/engines` out of its own copy of the assets, or an old build
  folder would go on playing the model.
- **A `custom/sound/engines/FAMILY.txt`** still puts its family on the model. One that's `like`
  another needs that file in `custom/` too, as none is shipped.
- **How a family is switched on:** a line in its recipe, `afterfire SIZE [rate N] [for S] [muffle
  HZ]` (`design/sound.md`, Engine lines), the engine specs' own line of that name. A recipe without
  it never pops: the jet's and `engine-default`. It's in the recipe because it belongs to that
  sound: it's read again as the file is saved, a `custom/` recipe has its own, and there's no tuning
  key and no list of families in the code.
- **When they pop** is the model's rule and the model's code: after a chop (decided 5), in a dive
  with the throttle back (47) and slowing from cruise with it shut (51). Each engine's pops are an
  `EngineModel` of an engine with no cylinders (`EngineBuild::events` 0; `core/engine_pops.*`), so
  only its afterfire is left. It's fed the plane's revs, throttle and overrun as a Merlin's model
  is.
- **What they sound like** is the model's Merlin's: its pulse and its exhausts, at the size and rate
  of the family's line, lengthening as its revs fall. The two turbos' go through a low-pass, their
  turbines (720 Hz the Allison's, 700 Hz the Double Wasp's), and are the smallest.
- **How loud:** as far over their own engine as the model's Merlin's were over it. A recipe plays
  about 3.2 dB over a model and its balance takes that off again, so the pops go up by as much
  (`kPopsOver`).
- **Never in the recipe:** the mixer adds them to what the recipe's voice plays, before that voice's
  muffle, gain and pan. So the canopy, distance, Doppler, the ceilings and your wounds treat them as
  part of the engine, and they need no voice of their own. The sum is wider than 16 bits, so the
  pops are never cut flat. The recipe under them can be (Near full scale, below).
- **With no pop sounding the recipe is sample for sample as it was** (tests): at any steady
  throttle, and again once a pop has rung out, through any muffle. Two things see to that. Between
  pops the layer is exactly 0 (`EngineModel::resting`: half a second after the last pop it's
  emptied, whatever a filter's rounding still holds. Two steps in 32,768 always counted as quiet;
  the turbo Double Wasp's filters held three, for good). And what the pops need is sent apart from
  the rest (`VoiceParams::pops`, `pops_worth_sending`): a change in it alone leaves the recipe's own
  glides as they were (`Mixer::apply`).
- **Hurt engines** (#410) keep their coughs and backfires, and pop as well. One that's stopped,
  dead, dying or racing as its plane falls doesn't.
- **The pool:** the pops use the engine models' pool (`kEngineModelVoices`). If it ever ran out, an
  engine on the model would have the place and the recipe would play on without its pops.
- **On the sound board** they pop as a plane, as the throttle is brought back there.

**Each line's size:**

- **The eighteen that had a spec** pop by its size, all at 4 a second for 1.5 s after a chop.
- **The five radials that never had one are start values,** for the owner's ear. They go by the
  radials that did: roughly, a bigger cylinder pops bigger (the Kotobuki and the Ha-109 0.45 at 2.7
  L, the Sakae and the Homare 0.4 at 2.0; the Double Wasp is over that line, 0.5 at 2.5), and a
  muffled or direct-injected engine less (the turbo Double Wasp 0.25, the BMW 801 0.3).

| Family | Size (start) | Why |
|---|---|---|
| `cyclone` | 0.5 | 3.3 L a cylinder, the biggest of the radials: as the Double Wasp, the most any has |
| `wasp` | 0.45 | 2.4 L a cylinder, near the Kotobuki's 2.7 |
| `mercury` | 0.45 | 2.8 L a cylinder into a collector ring, as the Kotobuki |
| `twin-wasp` | 0.4 | 2.1 L a cylinder, as the Sakae |
| `hercules` | 0.3 | 2.8 L a cylinder, but known for how quiet it was; its exhaust wasn't found |

**Measured** (`--sound-sheet`, twelve takes each, yours in ARCADE; peaks against the engine's own at
full throttle and at idle):

| Family | Size | Pops a second: chop, dive | Loudest over full throttle: chop, dive | Over idle: chop, dive |
|---|---|---|---|---|
| `merlin` | 0.5 | 3.1, 2.6 | +5.7, +6.2 dB | +32.2, +32.7 dB |
| `merlin-2stage` | 0.5 | 4.3, 2.6 | +3.9, +5.9 dB | +30.9, +32.9 dB |
| `db60x` | 0.3 | 2.8, 2.8 | -0.1, +3.1 dB | +25.6, +28.7 dB |
| `bmw801` | 0.3 | 2.9, 2.8 | +3.1, +2.7 dB | +28.2, +27.9 dB |
| `double-wasp` | 0.5 | 2.3, 2.5 | +4.7, +6.4 dB | +29.0, +30.7 dB |
| `double-wasp-turbo` | 0.25, muffled | 2.7, 2.8 | -1.0, +2.3 dB | +23.9, +27.2 dB |
| `kotobuki` | 0.45 | 1.8, 2.4 | +4.8, +8.6 dB | +28.8, +32.6 dB |
| `sakae` | 0.4 | 2.0, 2.5 | +1.2, +6.4 dB | +27.2, +32.3 dB |
| `sakae-stacks` | 0.4 | 3.1, 2.7 | +3.4, +6.4 dB | +29.4, +32.4 dB |
| `ha109` | 0.45 | 2.6, 2.5 | +3.8, +6.7 dB | +29.0, +31.9 dB |
| `homare` | 0.4 | 2.4, 2.7 | +3.2, +4.4 dB | +28.5, +29.7 dB |
| `wasp` | 0.45 | 2.9, 3.0 | +2.8, +6.3 dB | +27.7, +31.2 dB |
| `twin-wasp` | 0.4 | 2.8, 2.8 | +4.0, +4.4 dB | +30.0, +30.3 dB |
| `cyclone` | 0.5 | 3.1, 2.9 | +7.4, +8.4 dB | +30.8, +31.9 dB |
| `mercury` | 0.45 | 2.8, 2.5 | +5.4, +8.1 dB | +29.9, +32.6 dB |
| `hercules` | 0.3 | 3.8, 4.4 | +2.9, +4.7 dB | +28.1, +29.8 dB |
| `allison` | 0.3 | 2.3, 2.7 | +0.5, +2.9 dB | +26.8, +29.1 dB |
| `allison-turbo` | 0.2, muffled | 4.4, 4.4 | -5.1, -0.8 dB | +19.1, +23.4 dB |
| `jumo` | 0.3 | 3.0, 2.9 | -0.9, +1.8 dB | +25.8, +28.5 dB |
| `jumo-213` | 0.3 | 3.0, 2.9 | +0.1, +2.1 dB | +26.1, +28.1 dB |
| `kestrel` | 0.45 | 2.7, 2.7 | +5.1, +5.0 dB | +31.1, +31.0 dB |
| `bmw6` | 0.45 | 3.2, 2.9 | +3.6, +6.5 dB | +29.0, +31.9 dB |
| `sabre` | 0.4 | 2.7, 2.7 | +2.8, +5.4 dB | +28.8, +31.5 dB |

The turbo Allison's are the P-38F's two engines' and the Hercules's the Beaufighter's two, so there
are more of them.

- **The cost** (the sheet, both on one PC, yours and eight others', mixed):

  | | On the model | On recipes |
  |---|---|---|
  | Nine single engines | 3.0% of a core | 5.5% |
  | Nine twins, 18 engines | 5.7% | 10.3% |

  The pops cost nothing to speak of between them, and 1.2% more with all nine planes popping at
  once.
- **Near full scale:** a recipe's voice is made in 16 bits, and at full throttle its noise now and
  then piles up past that and is cut flat. Measured with an hour of full throttle for each of the 65
  engine steps in the six families that come closest: on twelve steps a stray peak is cut, about
  once in 20 to 60 minutes, for 9 samples at most (0.2 ms) and by 0.6 dB at most. They're the
  Mosquito FB.VI's 0 and 1, the Spitfire IX's 0 to 3, the P-51B's 2 to 4, the P-51D's 0, the Bf
  110C's 0 and the Fw 190D-9's 2. The other 18 families had none in ten minutes a step. Howls had
  none at all (`design/sound_blasts.md`, Falling), and nor do the sheet's or the tests' own flights,
  which their guards hold to it.
- **What the eleven gave up with the model:**
  - **Their revs' lag:** a recipe's note follows the throttle at once. The rev counter still takes
    about a second (`revs.*`), and every engine idles at `revs.idle_share` on it, not at its spec's
    idle (500 or 600 rpm).
  - **Spinning down** after a landing or a crash: a recipe is let go over its releases.
  - **Single missed firings** as a hurt engine misses: short dropouts and a wavering pitch instead.
  - **The howl's build-up** (`design/sound_blasts.md`, Falling): your own no longer rises to the
    ground, and another plane's is about 7 dB quieter as it passes.
  - **The Mosquito's shrouds** (decided 7, 44): its Merlins play unmuffled, as every other Merlin.
  - **A propeller that grows with airspeed and its own diameter,** in a dive most of all: a recipe's
    has the plane's blade-pass, and no more.
- **What came back with the recipes:** the faint supercharger and turbo whines that decided 38 left
  off the model, and the BMW 801's fan as its recipe has it. The owner heard them in the comparison.
- **What else moved:** nothing. The eleven with their pops taken out are byte for byte what the
  owner compared, the seven are byte for byte as before, and so is every WAV of the sheet with none
  of the sixteen in it.

## Validation

"Real" is checked in numbers against the recordings, then by the owner's ear.

- **Step 1 builds the measures into the tools:** `--ref-sheet` and `--sound-sheet` write the
  pulse prominence, r(T), r(half cycle), r(cycle), wander, the half-order comb, slope, kurtosis
  and roughness to `numbers.txt`, so a recording and a render are measured by the same code.
  As built: `core/sound_sheet.hpp`'s `engine_measures`; `--ref-sheet` looks for the firing line
  near `--ref-mark` and takes the comb's cylinders from **`--ref-cylinders N`** (firing events a
  cycle, 1-24; without it, no comb); a sheet render gives both from its spec and rpm. The
  **wander** takes each half-second frame's firing line at the strongest bin of a 32,768-point
  spectrum, not interpolated between bins: 1.46 Hz steps, so a 60 Hz idle line's wander reads in
  steps of about 2.4%. Kept so deliberately: the recordings and the renders are read alike, and
  the figures above stay as measured. A recipe loop's line on the sheet has no r(half) or
  r(cycle) ("-"): a recipe has no cylinders to give them.
- **Each variant with a recording** is rendered at the recording's rpm (from its pulse) and
  situation (ground run abeam, or a pass with Doppler), and must meet:

  | Measure | Target |
  |---|---|
  | Firing line | within 1% of the rpm's prediction |
  | Pulse prominence | no more than the recording's + 4 dB |
  | r(T) | 0.25 or less; on V12s r(half cycle) or r(cycle) above r(T) |
  | Comb | mean within 2 dB of the recording's; on V12s the k = 4, 8, 12, 16, 20 lines within 6 dB |
  | Wander, timing spread | 0.5-5%; interval spread 0.18 or more |
  | Spectrum | 1/3-octave bands 100 Hz-2 kHz within 6 dB of the recording's after matching level; centre within 30% (unclipped recordings) |
  | Roughness at 2 and 4 kHz | no more than the recording's + 0.1 |
  | Kurtosis, crest | 3.5 or less, 14 dB or less |
  | Brightness (decided 14) | matched at close range to the close, clean recordings (N1's run-up first: a body to 1.3 kHz, falling about 10 dB an octave above); distance and the muffles darken it in the game |
  | Loudness (decided 15: "too loud or piercing") | at the same type volume, no louder than pre.6 at full throttle (RMS), and its 2-5 kHz share no more than the clean recording's |

- **Variants with no recording** (decided 16) are built from their specs and their nearest
  recorded sibling, meet the measures that don't need one (r(T), wander, the comb's presence,
  roughness, kurtosis, loudness) and are judged by the owner's ear.
- **Flyby render:** the prop's harmonics at least 10 dB weaker straight ahead than abeam; the
  exhaust's share largest abeam and behind.
- **The owner's ear:** the anchors side by side with their recordings on the sound board, which
  plays a reference recording beside the model (decided 20: local builds only, with the references
  folder beside the repo; never shipped, and nothing of a recording is built into the game): Merlin 66 / N1 run-up, DB 601 / R5,
  Allison / R7, BMW 801 / R5, R-2800 / R10, R-1340 / R9, a nine / R13. The owner's "real enough"
  on these is the acceptance; then the whole roster in a test build.

## Build plan

**The generic engines' plan (decided 31-46)** replaces steps 3-8 below, which stay for the record.
Steps 1 and 2 are built (PR #420).

- **A. The model's fixes** (`wof-sound`): the pulse rebuild made cheap enough for 0.5% of a core
  with the throttle moving (decided 40); step 4's list below ("Before the model goes on the audio
  thread"); a quieter idle (decided 39). **Built** (Generic families as built).
- **B. Six generic families** (`wof-sound`): `merlin`, `merlin-2stage`, `db60x`, `bmw801`,
  `double-wasp` and `double-wasp-turbo` spec files (the P-47's the sixth, decided 45), each from
  its family's real layout and firing order (the research tables above), set by ear, no whine;
  `merlin-iii` and `merlin-66` become the two Merlin families' files. The sheet renders each
  family at idle, half throttle, full and a chop, as WAVs for the owner's phone. **Built**, with
  the BMW 801's fan (decided 46; Generic families as built).
- **C. In the game** (`wof-sound`, main session wiring; step 4 below): the six families on the
  model for every plane of theirs, each at its own rated rpm and prop, the Mosquito through its
  shrouds, fed from `EngineRevs`; the other families and the jet on their recipes; Sound Mode and
  twins; the board's reference playback in local builds. Then the first test build
  (`v0.1.2-pre.N`) with WAVs. **Hear:** a Spitfire I, a Spitfire IX, a Bf 109, an Fw 190 and a
  P-47 on the board and in flight. **Built** (The review of B, and C), but the board's reference
  playback.
- **D. Direction** (`wof-sound`, step 3 below; decided 43; **open since decided 58:** it was planned
  on the model's outlets, and a recipe has none): outlet patterns and delays, a flyby on the sheet,
  the angle effect on every heard plane. **Goes last,** after E and F, over every engine (decided
  56).
- **E. The other 12 piston families** (Kestrel, Mercury, Hercules, Sabre, BMW VI, Jumo 210/211, Jumo
  213, Allison, Allison Turbo, Wasp, Twin Wasp, Cyclone), in two batches, the inline engines first
  (decided 54); then levels of detail and the cost check (step 8). **Replaced** (decided 57 and 58):
  every piston family keeps its recipe, with pops (The families on recipes). **Built.**
- **F. The jet** (decided 55; The jet, below): a model of its own.

Each step a test build the owner can listen to.

1. **Measures in the tools** (`--ref-sheet`, `--sound-sheet` numbers). Nothing new to hear;
   the numbers above are reproducible.
2. **The core model, one engine:** crank clock, rpm and load (decided 30), events, pulses,
   outlets, resonators, flow noise, afterfire, prop, from `merlin-iii` and `merlin-66` spec files,
   with no supercharger whine until their vane counts are found (decided 17) and the Merlin III on
   its likely triple ejectors (decided 22); rendered by `--sound-sheet` at idle,
   cruise, full and at N1's 2,630 rpm. **Hear:** a Merlin III and a Merlin 66 side by side, and the
   66 against the Spitfire XVI run-up.
3. **Position:** the patterns and outlet delays; the sheet renders a flyby (ahead, abeam, behind,
   with Doppler) and the own-engine cockpit. **Hear:** a Spitfire flying past; your own engine
   from the cockpit.
4. **In the game:** the engine pool in the mixer (audio-thread rules), the variant id and prop
   diameter in the game's table, the
   spec files' parsing, logging and reload, the recipe fallback, Sound Mode, twins; the sound
   board's reference playback (local builds only, decided 20). **Hear:** the Merlins in flight,
   and on the board beside their recordings. The sound is fed from `EngineRevs` (decided 26),
   which settles here:
   - **Idle:** each engine's own idle share (its spec file's `rpm idle` over rated) goes into
     `RevsInput`, with `revs.idle_share` the fallback, so the needle and the sound idle together.
   - **The jet's** revs get its spool lag (decided 13) in the shared rpm model, slower than a
     piston engine's second.
   - **Running** means the same for both: whether an engine sounds after a landing or a crash
     (`engine_listen` hears only flying planes) goes for the tachometer too.
   - The comments that call the recipes' pitch "the rev counter's 500-3000 rpm"
     (`sound_recipe.hpp`, `sound_space.hpp`, `design/sound.md`, `sound_engines.md`) become "the
     throttle's 500-3000 line (`engine_rpm`)".
   - **Before the model goes on the audio thread** (the second review of step 2, 2026-12-20;
     done in build plan A but the note on a rebuilt table, left for listening: Generic families
     as built):
     - A stopped engine must stay silent. `inc_step_ = (inc_to - inc_) / kEngineBlock` truncates,
       leaving `inc_` at 0-255 for good after a stop, so the clock creeps on and fires a lone
       pulse every 29-219 s. End each block exactly on its target, or fire nothing at rpm 0, and
       test it long after a stop.
     - The load glide (`load_ += (target - load_) / 8`) stops 1-7 short of its target; end it
       exactly on it.
     - `kMaxActivePulses` (40): a `custom/` spec the parser allows (24 events on a 3,700 rpm row,
       a pulse at the limit) keeps about 41 live and drops firings silently. Raise it, or have
       the parser refuse what can't fit.
     - Pulses already sounding keep reading a rebuilt table, and a shorter one drops their
       tails: small (under 1% of full scale for a 3% rpm move), and to be heard in the game.
     - Tests still to add: a pulse at the parser's limit is never shortened at rated rpm and full
       load; points inside the whine's 16-20 kHz fade and between 0 and idle; the measures
       `above_4k_db`, `below_150_db`, `r_two`, `comb_max`, `comb_signal` and `comb_re_firing`.
     - A missing `layout` gives two mistakes for one cause ("the order needs a layout" and "an
       engine needs a layout"); report it once.
5. **The other V12s:** Kestrel, Allison (three), DB 600/601/605/603, Jumo (three), BMW VI; each
   once its exhaust layout is confirmed (decided 6), the Allisons with their whines.
6. **The radials:** Mercury, Wasp, Cyclone (two), Twin Wasp (two), Double Wasp (two), Hercules
   (no valves), BMW 801 (fan, grouped outlets), the turbos; each once its exhaust layout is
   confirmed (decided 6).
7. **The Sabre and the jet.**
8. **Levels of detail, cost check, golden hashes.** The recipes stay as the fallback (decided 2).
   Whines are added engine by engine as their vane counts are found. The pulse rebuild's cost
   came back here (fixed in build plan A: 0.29-0.41% swept): since the 2,048-sample table (the click fix), a throttle swept from idle to
   full and back every 4 s costs 0.57-0.65% of a core per engine, over the 0.5% budget (steady
   throttle 0.27-0.43%, leaving little room for the patterns, mechanics and turbo). Cheap
   remedies: skip a rebuild whose shortened rise and decay don't change (below the table's fill
   point, 768 rpm on the Merlin 66 at no load, every rebuild is the same), build the decay with
   one multiply a sample instead of `exp_fixed`, or spread a rebuild over several blocks.

**Beside steps 1-3, the main session** builds the shared rpm model and the tachometer (decided
26, 29 and 30): the model in `src/core/engine_revs` with its tests and tuning keys (`revs.*`),
and the tachometer and needle wag reading it; the engine sound is fed from it in step 4.
**See:** the needle following the throttle, idle at the first notch and full throttle at the
last tick on every plane. Its files don't overlap `wof-sound`'s, so the two run side by side.

**Branch** (decided 1): `feat/419-engine-model`, issue #419, stacked on `feat/407-engine-sounds`
(PR #411). #411 may merge first with pre.6's engines, after the owner has listened. Each step is
a test build; merge only on the owner's word, after listening.

## Decided (the owner's answers, 2026-12-20)

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 1 | Where to build it | A new branch stacked on #411; #411 can merge first with pre.6's engines, after the owner has listened. | Build plan, Branch |
| 2 | The old recipes | Kept as a fallback, used when a spec file is broken or missing. Not a menu option. | What changes; The spec files |
| 3 | How many sounds | 32 variants accepted; rpm, boost and prop differences share a file. | The variants |
| 4 | Throttle | Real constant-speed behaviour: rpm near rated once opened, the throttle sets loudness and roughness, slight overspeed in steep dives. The fixed-prop P-12, P-26, He 51 and Ar 65 keep rpm following the throttle. **Replaced by 30.** | Crank clock, rpm and load |
| 5 | Afterfire | Noticeable: crackle on throttle chops and in dives. | Firing events |
| 6 | Unconfirmed exhaust layouts | Confirm each first. | Exhausts: the confirmation pass |
| 7 | The Mosquito FB.VI | Shrouded and muffled, as its model has it. | The table (4, 7) |
| 8 | The Spitfire IX's gear | The manual's figure for the engine the plane has (the main session's recommendation, asked for by the owner). Superseded by 23. | What the research adds |
| 9 | Prop diameters | Researched per plane and prop step, a hidden figure in the sound data only, never an in-game stat. | Props and tip speed |
| 10 | Own engine in ARCADE | From the chase view, behind. | Position, flyby and Sound Mode |
| 11 | Angle effect (ahead, abeam, behind) | Every heard plane. | Position; Cost |
| 12 | Altitude | Rpm only: no gear changes, coupling or turbo spool with height. | Supercharger, fan and turbo |
| 13 | The jet | Afterburner above 95% throttle, with real spool lag (a few seconds). | The jet |
| 14 | Brightness | Match close, clean recordings; distance and muffles darken it in the game. | Validation |
| 15 | pre.6's harshness | A steady buzzy pitch, rasp or grit, too loud or piercing (all three). | Why pre.6 isn't real; Validation |
| 16 | Engines with no recording | Built from specs plus the nearest recorded sibling, judged by the owner's ear. | Recordings; Validation |
| 17 | Supercharger vane counts | Keep researching (manuals, cutaways) before the whines are built. | Superchargers: impeller vanes |
| 18 | Prop tip rasp on the P-12, P-26, He 51, Ar 65 | Keep it softened. | Props and tip speed; The prop |
| 19 | Twins | A fixed slight detune, as now. | Twins |
| 20 | The sound board | Reference-recording playback beside the model, local builds only, never shipped. Spec mistakes are not listed on the board (still logged by line). | The spec files; Validation |
| 21 | The Sabre | The real note: about 370 Hz at 3,700 rpm (paired firing). | What the research adds |

### The second round (2026-12-20, from the second research pass)

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 22 | What confirms an exhaust layout | Any of: a captioned period photograph, a period manual or drawing, two independent histories. Step 2 may build the Merlin III on its "likely" triple ejectors now, marked unconfirmed, fixed if better proof turns up. | Exhausts: the confirmation pass; Build plan |
| 23 | The Spitfire IX's step 0 gear | Keep 0.477: what BF274, the game's own Spitfire IX, had (the main session corrected its earlier advice once the plane's source turned up). | What the research adds; The game's table |
| 24 | An engine whose vane count never turns up | No whine. | Superchargers: impeller vanes |
| 25 | Two-speed superchargers, by rpm only | Always the high gear. | Supercharger, fan and turbo |
| 26 | The rev counter | Shows the same rpm as the sound: one shared rpm model (the main session's). | Crank clock, rpm and load |
| 27 | Fixed props in a dive | Rpm rises with airspeed in a dive (and falls in a climb). **Replaced by 30.** | Crank clock, rpm and load |
| 28 | Other fixed or two-pitch props | All follow the throttle as fixed props: the Bf 109B-1, Fury I, Gladiator I, Gauntlet II, the early Hurricane I and Spitfire I (their Watts and two-pitch steps), the Heyford, Do 23G and B-6A. **Replaced by 30.** | Crank clock, rpm and load; The game's table |
| 29 | The Sabre's 3,700 rpm on a dial printed to 3,000 | Scale every dial: each needle shows its engine's share of its own rated rpm, rated at the last tick. | Crank clock, rpm and load |

### Later (2026-12-20, after the rev counter was built)

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 30 | How the rpm follows the throttle | "Let's keep the max throttle the highest rpm for engines and scale it that way": on every plane the rpm scales with the throttle, from idle to rated at full throttle, and never goes past it. It replaces 4's governor and dive overspeed, 27's windmilling in a dive and climb, and 28's fixed-prop list (no longer needed). The load stays the throttle. | Crank clock, rpm and load |

### The third round (2026-12-20, generic engines)

After the model's Merlins and the recordings: "Let's just make some generic engines. It's
difficult to really get a sense of the engine sound due to their age and the quality of the
samples."

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 31 | How many sounds | Keep the 19 families: one generic sound each, not 32 variants. Replaces 3. | Generic engines |
| 32 | Built from | The new engine model, set by ear. Replaces 14 and 16. | Generic engines |
| 33 | Planes sharing a family | Still a little different, from each plane's rated rpm and prop. | Generic engines |
| 34 | How to judge them | In the game, in a test build; and as WAVs as well. | Generic engines; Build plan |
| 35 | All at once or a few | A few first: Merlin, DB 60X, BMW 801, Double Wasp. | Build plan |
| 36 | The jet | Keeps today's recipe. | Generic engines |
| 37 | Sound by direction and the fly-by | Keep it. | Generic engines; Build plan D |
| 38 | Supercharger whine | None, on any engine. Replaces 17 and 24. (On the model. The recipes the engines play since 58 have a faint one, heard and approved with them: 60.) | Generic engines |
| 39 | Idle | Quieter than step 2's quarter at a closed throttle. | Build plan A |
| 40 | The pulse rebuild's cost | Fix it now. | Build plan A |
| 41 | The click fix | Keep it. | The model's numbers |
| 42 | "Merlin" in the first batch | Both Merlins: the single-stage and the two-stage. | Generic engines; Build plan B |
| 43 | Direction in the first test build | No: the first comes sooner, direction in the next. | Build plan C, D |
| 44 | The Mosquito | Keeps its muffled shrouds. | Generic engines |
| 45 | The P-47 (its own `double-wasp-turbo` family, not the plain Double Wasp the main session had first named it under) | Add it to the first batch: six families. | Generic engines; Build plan B |
| 46 | The BMW 801's cooling fan (not a supercharger, so 38 didn't decide it) | A soft fan hum, rising with rpm, mostly heard from ahead (the ahead part with direction, build plan D). | Generic families as built |

### The questions from C (2026-12-20)

| # | Question | Owner's answer | Where |
|---|---|---|---|
| 47 | What makes a dive's afterfire (the `overrun` input, fed 0 in C) | Throttle back and diving: pops keep coming while the throttle is low and the plane is faster than level flight, more of both bringing more. A chop's pops stay as they are. | Build plan C |
| 48 | A prop diameter for a plane whose doc gives none | Keep the typical size by blades (3.0 m two, 3.28 m three, 3.4 m four). | Build plan C |
| 49 | The sound board's airspeed (a ground run, 0, in C) | Flying speed: the board plays the model as heard in flight, at a speed that goes with the throttle. | Build plan C |
| 50 | `sound.engine_highcut` on the model (C used only each spec's own) | The model obeys it too: one setting tames every engine's top end. | Build plan C |
| 51 | Overrun from cruise: with the throttle shut no plane can hold level flight, so closing it while cruising level pops as the plane slows (about half a dive's rate at top speed) | Keep it: throttle back at speed pops while the plane slows, more in a dive. | Decided 47-50, as built |
| 52 | How 50 reaches the six family specs, none of which has a `highcut` line (so the key changed nothing on them) | Add a `highcut 20000` line to each: nothing changes at the key's default, and the key then scales them as it does every recipe. | Decided 47-50, as built |

### After pre.7 (2026-12-20)

| # | Question | Owner's answer | Where |
|---|---|---|---|
| 53 | What next after the first test build (v0.1.2-pre.7) | "Engines are good for now, lets move on": the six families stand as built; D (direction) and E (the other 12 piston families) wait for a later round, and the sound work moves on to guns (#408). | Build plan D, E |

The owner confirmed the plan: "Yes, build it" (2026-12-20).

### The remaining engines (2026-12-23)

v0.1.2 was ready to release. Asked whether to, or to wait for the engines still on recipes: "Hold for
the remaining engines".

| # | Question | Owner's answer | Where |
|---|---|---|---|
| 54 | The families still on recipes | In v0.1.2, which waits for them. In two batches: first the inline engines (Allison, Allison Turbo, Jumo 210/211, Jumo 213, Kestrel, BMW VI, Sabre), then the radials (Wasp, Twin Wasp, Cyclone, Mercury, Hercules) | Build plan E |
| 55 | The jet | **Build a jet model,** in v0.1.2 too. Replaces 36; 13 holds: an afterburner above 95% throttle and real spool lag | The jet; Build plan F |
| 56 | Direction (37, 43) | In v0.1.2 too, on every engine | Build plan D |
| 57 | The seven inline families on the model, heard against their recipes (2026-12-24) | "I think I prefer the before ones": a steadier, cleaner note, and fuller, more body. **Old sound, plus the pops:** the seven keep their recipes, and pop after a throttle chop as the Merlin does. Replaces 54's first batch; the radials wait until the owner has compared the first eleven families the same way (58) | The families on recipes |
| 58 | The first eleven families (both Merlins, DB 60x, BMW 801, both Double Wasps, Kotobuki, both Sakaes, Ha-109, Homare) on the model, heard against their recipes (2026-12-25) | **"Use the old with pops":** all eleven go back to their recipes, with pops as the seven's. The radials follow, as the owner had been told they would: they keep their recipes and gain pops. So every piston family plays its recipe with pops, and none the model. Replaces 53's six families as built and 54's second batch | The families on recipes |
| 59 | Whether v0.1.2 still waits for the rest | "Yes wait": for these, the jet (55) and direction (56) | Build plan D, F |
| 60 | The sixteen as built: the eleven on their recipes with pops, the five radials' pops at their start sizes, and the howl of a falling plane, which no longer builds up and is about 7 dB quieter on another's plane (2026-12-25) | "Everything is fine now": all of it stays as built | The families on recipes |

The order: every piston family on its recipe with pops (57, 58), F, then D over all of them, with the
volume balance (#455) measured again. Each is heard before the next.

## Still unconfirmed

After the second pass (2026-12-20):

- **Exhaust layouts:** likely: the Hurricane I and II, Spitfire I and V, P-40E, the Ju 87D's
  stubs; not found: the Fury, Heyford, P-12E, P-26A, B-10B, B-6A, P-36A, the Ju 87D's count a
  side, the Bf 109 V1's Kestrel, the Bf 109B's Jumo 210, the He 111B's DB 600, the Hercules', the
  R-2800s' collectors, the P-38's and P-47's turbo ducting; from the game's plane docs only: the
  Mercury's front collector ring, the BMW VI's, Jumo 213's, DB 601's and DB 605's six stubs a side.
- **Firing orders:** the BMW VI (not found), the DB 600 and DB 605AS/DB/DC (likely as the DB 601
  and 605), the Kestrel (likely as the Merlin and Buzzard), the Hercules and BMW 801 (a fourteen's
  order assumed), the R-2800 (forum), the Sabre's (one source, S3).
- **Supercharger vanes:** every variant but the Allisons; the Jumo 211F's count is in NACA ARR
  E5B03 (a scan, to be read by eye). Turbo blade counts.
- **Supercharger gears:** the Merlin III's 8.588 and 45's 9.089, the Merlin 70's (not in the
  manual's lists), the V-1650-7's, the Allisons', and the German and radial engines'.
- **Prop diameters** (decided 9): the plane docs' where they give one for the prop (build plan C,
  `core/engine_sound.cpp`); the rest take a typical one for their blades (start values: two
  blades 3.0 m, three 3.28 m, four 3.4 m): the planes whose docs give none (the Spitfire I and V,
  Hurricane II, the biplanes, the P-12E, P-26A, P-36A, Bf 109B, Bf 110C, the bombers) and the
  steps whose prop has other blades than the doc's (the F6F's and F4U's four-blade R-2800-18W, the
  Typhoon's four-blade Sabres, the P-40E's last step).
- **Japan's families:** which cylinders feed which outlets on all five, and the rest of
  `design/sound_engines.md`, Japan's engines, Still needs a source.
- **Idle rpm:** each family's spec's (600 the V12s, 550 the BMW 801, 500 the other radials),
  generic, set by ear. On their recipes, as every engine is since decided 58, they idle at
  `revs.idle_share`.
- **The F119's** fan blade counts and spool speeds (not published).
- **The Kestrel's** marks' differences and the **Hercules XI's and VI's** rpm and superchargers.
- **The cause** of the V12s' half-turn pattern (the model fits it from the recordings either way).
- **Recordings:** N1's engine (a Packard Merlin 266 is assumed for G-MXVI) and which plane N5's
  ground run is.
- **From step 2's build:** the Merlin III's stub length (0.22 m, a guess for its ejector pairs);
  (decided 30 leaves no governor, so no governor hunt either). The Spitfire IX's prop is its doc's
  10 ft 9 in (3.277 m) now. The model's idle differs from R4's (Results above) and is left so:
  the families are built by ear, not fitted to recordings (decided 32). The idle pulse's size was
  answered by decided 39 (`closed`, an eighth).

## Sources

New here; [1]-[26], and Japan's J1-J26, are `design/sound_engines.md`'s.

- **S1** Rolls-Royce Merlin maintenance manual (1946), transcribed at airpages.ru
  (`airpages.ru/eng/mt/merlin02.shtml`): firing order, supercharger gears, reductions.
- **S2** Wikipedia, "Rolls-Royce Merlin": Merlin XX's gears 8.15 and 9.49; 50M's cropped 9.5 in
  impeller; ejector exhausts; "Spitfire engines, apart from the Merlin 61, used .477:1".
- **S3** Old Machine Press, "Napier Sabre" (2020): paired firing and order, reduction 0.2742,
  supercharger gears, exhaust ports and stacks, ratings.
- **S4** Warbirds Resource Group, Focke-Wulf Fw 190 A: the 13 exhaust outlets; the 12-blade fan.
- **S5** PPRuNe forum, radial firing orders: the nine's, the R-1830's (checked by the poster
  against a C-47 manual) and the R-2800's. Forum: *nc* where not cross-checked.
- **S6** PPRuNe forum, the V-1710's firing orders, quoting an Allison overhaul shop. Forum.
- **S7** PPRuNe forum and model-kit references: the early Merlins' triple ejectors (two cylinders
  a stack), individual stubs from the Merlin 61 Spitfires. Not authoritative.
- **S8** Gutin, "On the sound field of a rotating propeller" (1936; NACA TM 1195, 1948): the
  prop's blade-pass harmonics, their dependence on tip Mach and direction.
- **S9** Wikimedia Commons file pages for N1-N10 (licence, author, description), as listed in
  `dl-2026-12-20/source.txt` beside the recordings.

Added by the second pass (2026-12-20):

- **S10** Aircraft Engine Historical Society, "V-12 Firing Order Display" and its data file
  (`enginehistory.org/Piston/fo/FO.shtml`, `engine.txt`): firing orders and rotation by engine and
  sub-type for the Merlin and V-1650, Buzzard, V-1710 (E, F, C, the XP-38's pair), DB 601, 605, 603
  and 612, Jumo 210, 211 and 213. Numbering as on each engine's data plate.
- **S11** Warbirds Resource Group, "Allison V-1710 specifications"
  (`powerplants.warbirdsresourcegroup.org`): the 15-vane, 10.25 in impeller; "Supercharging the
  Allison" (an article copy on Scribd): the C series' 9.5 in, 15 vanes. One source for the C series.
- **S12** battleofbritain1940.com, "Hawker Hurricane" (kidney then triple ejector manifolds, from
  about July 1938); Hyperscale's Hurricane Mk I features and kit reviews; kit makers' Hurricane
  ejector and fishtail exhaust sets. Histories and the kit trade, no manual.
- **S13** Hyperscale's review of Kotare's early Spitfire Mk I (K9 and L10 serials, triple
  ejectors), Kotare's exhaust sets; Secret Projects forum, "Merlin ejector exhausts" (first on
  K5054, September 1937); Key.aero forum, "Question regarding Merlin engine exhausts". Forums and
  kit reviews.
- **S14** Wikimedia Commons, "Curtiss Tomahawk Mk.IIA AH965.jpg": a period photograph showing six
  short stubs a side. Looked at for its layout only; not used in the game.
- **S15** Modeling Madness, P-40E kit review: round stacks, flattened part-way through
  production. A modeller's review.
- **S16** ww2aircraft.net forum, "General Electric turbo supercharger" and "What of the Republic
  P-47 turbo supercharger": the B series' rated 21,300 rpm, 24,000 on the B-11 and B-33, quoting
  GE. Forum.
- **S17** NACA ARR E5B03, Klein (1945), "Performance characteristics of a Junkers Jumo 211F engine
  supercharger with a DVL fully shrouded impeller and scroll diffuser" (on NTRS): the impeller's
  details, vane count not yet read (a scan).
- **S18** Key.aero, "Junkers Ju 87D-3" (cutaway: Jumo 211J-1, ejector exhaust stubs); IPMS USA's
  reviews of the Ju 87D's early and night exhausts; Nevington War Museum's Ju 87D page.
- **S19** Wikipedia, "Townend ring" (lists the P-26) and "Boeing P-26 Peashooter"; a P-26A
  description ("enclosed in an NACA cowling ring").
- **S20** Aircraft Engine Historical Society, "Packard Builds the Merlin", part 3: the two-stage
  Merlin's impeller diameters (second stage 10.1 in); ww2aircraft.net forum threads on
  superchargers (first stage 11.5 then 12.0 in). No vane counts.
