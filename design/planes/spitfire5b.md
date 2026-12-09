# Supermarine Spitfire Mk Vb (`spitfire5b`)

Researched for #246 (`aircraft_roster.md`, phase 3: the fighters of 1940-42): the UK line's step 8,
after the Hurricane IIc. `wof-plane`'s first dispatch gave the specs and their sources, the proposed
game values and upgrades, what changes from the Spitfire I, and the open questions; the owner
approved them on 2026-12-04 (Owner's decisions, below), and the model was built in the second
dispatch. Figures marked **(est.)** are estimates, with the method given.

It starts from the Spitfire I (`spitfire1.md`): the same airframe, so its traced outlines, origin
and block plan carry over, and only what the Vb changes is new research.

The reference drawing (1.3 ft per u) is local only, in
`../WingsOfFreedom-references/spitfire5b/reference.png`, with its sources listed beside it and
`reference-vs-trace.png`, the drawing with the sources laid over it.

## The owner's decisions so far (2026-12-04, #246)

- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): the Day Fighter
  Scheme, Ocean Grey and Dark Green over Medium Sea Grey, the game's red spinner. No ID marks and no
  theatre or unit marks; the marks described below are no longer built (their code is kept outside
  the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint:** the period colours (the 1941-42 day-fighter scheme, below) plus the UK's ID mark,
  **three red, white and blue rings round the rear fuselage, 1.2 u each, red in front**, as on
  every UK plane, in the Spitfire I's place: the fuselage hasn't changed, so from y -2.8 back to
  -6.4. **No national insignia.**
- **Hit size (`size`) 1.0.** Factory flaps, as the Spitfire I.
- **Upgrades:** a real fit (R) or field mod (F) proposed for the guns, engine, fuel, armour and
  bombs rows, not repeating what the Vb already has (below).

## Owner's decisions (2026-12-04)

Approved in #246 ("everything is good"): the Game values and Upgrades tables below with every
recommended pick, and:

- **The 1941 standard,** as A&AEE tried W3134 (Merlin 45, +9 lb, a standard Spitfire I airscrew);
  **year 1941**.
- **Stats:** top **371 mph**; climb **3,250 ft/min**; stall **65 mph** (est., counting its factory
  flaps); full circle **17 s** (est.); endurance **1.5 h** (est.); one engine; hit size (`size`)
  **1.0** and a fighter's HP; no bombs as built; flaps from the factory.
- **Guns:** the B wing, four entries: the Hispanos `{Cannon20, 650 rounds/min (est.), 60 rounds,
  ±5.2 u, barrels 1}` (entries 0 and 1), the Browning pairs `{Rifle, 2,300, 700, ±8.7 u, barrels 2}`
  (2 and 3): the hangar's "2 x 20mm, 4 x .303".
- **Upgrades:** Guns `4 x 20 MM CANNON (VC)` (R: all four entries Hispanos, 650 rounds/min, 120
  rounds each, the inner pair at ±5.2 u, the outer at ±5.9 u (est.), no Brownings); Engine `+16 LB
  BOOST (COMBAT)` (R); Fuel `45 GAL SLIPPER TANK` (R); Armour `UNDER-SEAT ARMOUR (VC)` (R); Bombs `1 x
  500 LB BELLY BOMB` (R: one 500 lb); Flaps: Factory.
- **V1, no Sky tail band:** the UK's rings alone, in the Mk I's place.
- **V2, the Spitfire I keeps its `20 MM CANNON (MK IB)` upgrade**, though it fires as the Vb.
- **C7, the wing 0.6 u lower:** this model has it, and **the Spitfire I's was fixed the same way**
  in this work (`spitfire1.md`, The wing lowered).
- **C8, the game's red spinner** (`kSpinnerColour`), not the period Sky.
- **The smaller questions** take the recommended values: the Mk I's spinner shape, the oil cooler's
  estimated size, the turn and stall above. Questions of paint are settled by the paint pictures.

**2026-12-05,** from the paint pictures and the report: the paint is **row (a)**, and this file's
bluer **Ocean Grey {97, 106, 110} is the one colour for both planes in the scheme** (the Hurricane
IIc takes it too). **The barrels stay as built** (0.2 u, true to scale), with the small shift of
the wing's hit zone they bring.

### The model as built

Built from the Spitfire I's model (one builder, `spitfire_build`, the same blocks with the Vb's
changes) and checked against this file's reference (`--model-views`, scale 24, half 15, overlaid with
`tools/plane-ref/draw.ps1`): the outlines agree in all three views, the wing at the NACA front
view's height. **28.3 u across (36 ft 10 in), 23.0 u long (29 ft 11 in), 6.3 u from the radiator to
the fin top**; one sprite cell. **64 blocks:** 34 for the shape and 30 of paint.

- **The wing** as the plan: the Mk I's four panels a side, 0.6 u lower (root -1.63..-0.82, tip
  -0.11..0.39); the radiator's top (now inside the wing) at -1.40.
- **The cannon:** the plan's barrel (0.2 u square, y 6.69 to 8.63, z -1.15..-0.95) and sleeve, gun
  metal {44, 44, 42}, the wings' blocks. At that thickness they're under a pixel at the full sprite
  size, and the baker keeps them as a 1 px line at every heading (#300), so the cannon show in the
  game.
- **The drum blisters:** paint teardrops 0.2 u over the inner panel, in its colour. At sprite size
  they show only seen from ahead or behind (headings 0 and 16, level), as one pixel a shade darker
  on each wing, in its camouflage colour, where the baker keeps their thin line (#300).
- **The oil cooler:** the larger housing under the port wing (x -2.60..-1.85, y 4.40..6.40, z
  -2.05..-1.45), Medium Sea Grey, with its round entry a dark plate on its front.
- **The paint:** the Mk I's block for block, Ocean Grey {97, 106, 110} for Dark Earth and Medium Sea
  Grey {142, 155, 156} for Sky (the radiator, the coolers and the intake too), Dark Green {72, 72,
  55}; the rings from y -2.8 back. At the full sprite size, level, all three show at every heading
  but 168.75, 180 and 191.25 degrees, as the Mk I's.

**Hits** follow the blocks: as the Mk I's, but the wings' zone reaches forward to the barrels' tips
(y 8.63, the Mk I's 6.85), as every wing block counts in `core/hitbox.cpp`'s wing box (a round
along the body passes through it either way; only where it meets the wing, and corner clips just
ahead of the leading edge, change). `size` 1.0 and the gun offsets are as approved. The
dashboard's damage diagram is the Mk I's (the barrels are under its 0.5 u² floor).

**The paint pictures:** `out/agents/plane/paint-spitfire5b.png` (not committed): (a) the default,
(b) without the rings, (c) the Mk I's 1940 scheme with the rings, (d) the Hurricane IIc research's
Ocean Grey {109, 113, 105}, each at headings 0, 56, 90, 135 and 225 over the farmland beside the He
51B, Ar 65E and Bf 109B. The owner picked (a) on 2026-12-05.

## Which Spitfire Vb

| Standard | Engine and rating | Top speed | Best climb | Notes |
|---|---|---|---|---|
| Va, X4922 (April 1941) | Merlin 45, +9 lb | 375 mph at 20,800 ft [3] | 3,140 ft/min at 14,400 ft [3] | eight Brownings, 6,450 lb |
| **Vb, W3134 (June 1941, recommended)** | **Merlin 45, +9 lb, "a standard Spitfire I airscrew"** | **371 mph at 20,100 ft** [3a] | **3,250 ft/min at 15,200 ft** [3a] | **fully equipped, 6,525 lb** |
| Vb from mid-1942 | Merlin 45, +16 lb for 3 minutes in combat | 369 mph at 13,000 ft (AA878, a Vc at 6,965 lb) [3b] | 3,710 ft/min at 8,800 ft [3b] | the engine upgrade, below |
| LF Vb, W3228 (1943) | Merlin 50M, cropped impeller, +18 lb | 350 mph at 5,900 ft, 336 at 20,000 [3] | 4,270 ft/min at 3,850 ft [3] | most had clipped wings [1][2] |
| Vb (trop), AB320 | Merlin 45, Vokes filter | 354 mph at 17,400 ft [3] | 2,660 ft/min at 14,000 ft [3] | desert role, 6,695 lb |

**Recommended: the 1941-42 temperate Vb as A&AEE tried W3134**, fully operationally equipped. Why:
- **One trial gives every figure** (speed and climb at each height, ceiling, weight) [3a], and the
  Air Ministry's July 1941 type sheet gives the same weight and top speed [4].
- **It is the Vb of the Channel sweeps of 1941-42**, in the day-fighter colours ordered in August
  1941 [20][14], flying in this page's years.
- **The +16 lb combat rating becomes the engine upgrade**, a real 1942 change (as the Mk I's +12 lb
  boost was).
- **Year 1941:** Mk Ib conversions from early 1941 [1], No. 92 Squadron's R6923 a Vb by spring
  1941 [14], the first production Vb (P8532) in June 1941 [1].

## What changes from the Spitfire I

So the Vb reads as a different plane from the step 5 Spitfire I:

- **The cannon barrels:** a 20 mm Hispano in each wing's innermost gun bay, its barrel and sleeve
  standing **2 ft 6 in (1.95 u) ahead of the leading edge**, low on the edge, 5.22 u out [1][17].
  The second Browning bay went, and the outer pairs stayed [1]. Seen from any angle, two spikes
  ahead of the wing are what the Mk I hasn't.
- **The drum blisters** on the upper wing over each 60-round drum, a teardrop 0.5 u wide and 2 u
  long just outboard of the cannon [1][17] (and smaller ones underneath, two shapes [1]).
- **The larger oil cooler** under the port wing, "a deeper housing with a circular entry", which
  replaced the Mk I's small semicircular one [1].
- **The paint:** Ocean Grey and Dark Green over Medium Sea Grey [14][15], where the Mk I wears Dark
  Earth and Dark Green over Sky. The biggest difference at the game's size.
- **The engine:** the Merlin 45 (a new single-stage supercharger, 100 octane): **+17 mph at height
  and +12% climb** on the game's figures (371 against 354 mph, 3,250 against 2,895 ft/min), about
  8% heavier (6,525 against 6,050 lb) [3a][4].
- **The guns:** two cannon and four Brownings, about 60% more damage a second in the game (250
  against 153), but 5.5 s of cannon fire.
- **Not different, though it sounds it:** the **three-blade constant-speed propeller**. The early
  1940 Mk I the game flies already had one (Rotol or DH), W3134 flew with "a standard Spitfire I
  airscrew" set 34-54° [3a] (the 20° range of the DH unit on AA878 [3b]), and the game's models
  have no blades, only the spinner. Castle Bromwich Vbs (most of them) had the broad-bladed Rotol,
  whose spinner is longer and more pointed, adding 3.5 in to the length [1]: the drawing keeps the
  Mk I's spinner, as W3134 had (Open questions). The fishtail ejector exhausts, metal ailerons and
  internal armoured windscreen of later Vbs [1][4] are too small to show.

**The guns overlap the Spitfire I's upgrade.** The Mk I's **20 MM CANNON (MK IB)** gives it the
Vb's exact armament: two Hispanos at 650 rounds a minute (est.) with 60 rounds each, and the outer
pairs with 700 rounds a pair (`core/upgrades.cpp`, `kHispano`, `kBWingRoundsAPair`). Only the
cannon's place differs (5.4 u there, 5.2 here: 3 in). So an upgraded Mk I fires like a Vb, and what
sets the Vb apart in the game is its engine, its looks and its own upgrades (Open questions).

**A correction to the Mk I's drawing, carried into this one.** The Spitfire I's plan puts the wing
**0.6 u too high on the fuselage**. NACA's front view [6] puts the wing's mid-plane 0.5-0.7 u below
the Mk I plan's across the whole span, with the root's underside at the fuselage bottom; Marek's
side view puts the root's leading edge at z -1.2 and the wing's underside at the radiator at -1.78,
where the Mk I's wing is at -0.6 and -0.9; NACA's head-on photograph shows the wing meeting the
bottom of the fuselage. (The Mk I plan's root top, -0.22, matches the root fillet's top line, -0.20,
which looks like the cause.) This drawing lowers the wing by 0.6 u, keeping its thickness and
dihedral, and then matches NACA's front view within about 0.1 u from root to tip (overlaid in
green in `reference-vs-trace.png`; the Mk I's plan against the same overlay is
`scratch/mk1-vs-sources.png`). It is not a Vb change: the Mk I model has the same high wing
(Open questions).

## Specifications

| | Figure | Sources |
|---|---|---|
| Span | 36 ft 10 in (11.23 m) | [2][4]; 36 ft 11 in [6] |
| Length | 29 ft 11 in (9.12 m) | [2][9]; 3.5 in more with the Rotol spinner [1] |
| Height | 11 ft 5 in (3.48 m), tail down over the propeller tip | [2]; 10 ft 11 in, datum level, wheels down (the VA) [6]; 8 ft 2 in level with the gear up, measured on the reference |
| Wing area | 242.1 sq ft (22.5 m²) | [2]; 242 sq ft [4] |
| Wing | the Mk I's elliptical wing as the "B" type: the A wing with a cannon in the innermost gun bay, the second bay's gun deleted, the drum where the inner guns' ammunition was, blisters above and below; metal ailerons | [1] |
| Weight | 6,525 lb (W3134, fully equipped; the type sheet's normal weight); empty 4,963 lb | [3a][4][2]; 6,750 lb loaded, 5,065 lb empty [9]; 6,450 lb (X4922, the Va) [3] |
| Engine | one Rolls-Royce Merlin 45, V-12, single-stage single-speed supercharger, 100 octane; 1,210 hp at 18,250 ft at +9 lb and 3,000 rpm; take-off 1,175 hp at +12 lb | [4][5] |
| | 1,440 hp at take-off | [1] |
| | 1,470 hp at 11,000 ft | [2] |
| | +16 lb for 3 minutes in combat, cleared in 1942 (No. 129 Sqn speed-tested at +16 lb on 30 June 1942) | [3][3b] |
| Fuel | 85 gal (Imp.) in two tanks ahead of the cockpit | [6] |
| Top speed | **371 mph at 20,100 ft** (W3134, +9 lb); 331 at 10,000 ft, 351 at 15,000, 359 at 25,000 | [3a]; 371 at 20,000 ft [2][4] |
| | 365 mph at 18,800 ft with a snowguard on the intake (W3134) | [3a][4] |
| | 375 mph at 20,800 ft (X4922, the Va) | [3][1] |
| | 369 mph at 19,500 ft | [9] |
| | 359 mph at 19,900 ft at +9 lb; 369 mph at 13,000 ft at +16 lb (AA878, a Vc at 6,965 lb) | [3b] |
| | 354 mph at 17,400 ft (AB320, tropical) | [3] |
| Climb | **3,250 ft/min at 15,200 ft** (full-throttle height); 3,240 ft/min from sea level to 6,500 ft; 6.4 min to 20,000 ft (W3134) | [3a]; 3,250 at 15,000 ft [2] |
| | 3,140 ft/min at 14,400 ft, 7.1 min to 20,000 ft (X4922, the Va) | [3][1] |
| | 3,710 ft/min at 8,800 ft at +16 lb; 2,650 at 14,900 ft at +9 lb (AA878, 6,965 lb) | [3b] |
| | 4,750 ft/min (variant not given) | [9]; the LF Vb's are 4,270 [3] and 4,720 [1] |
| Ceiling | 37,500 ft (W3134, est. by A&AEE) | [3a]; 35,000 ft [2]; 37,000 ft [9] |
| Stall | no Vb figure found. 73 mph clean, 64 mph with flaps and wheels down, indicated, at about 6,250 lb (Spitfire Pilot's Notes) | [8]; at the Vb's 6,525 lb these are 75 and 65 mph (est.: × √(6,525 / 6,250)). NACA's stall report on a VA gives time histories only [7] |
| Turn | no trial of a Vb found; RAE's Spitfire I took 19 s for 360° at 12,000 ft | `spitfire1.md` |
| Endurance and range | 248 mi combat range on internal fuel (the same figure as for the Mk I); 1,135 mi ferry | [2] |
| Guns | two 20 mm Hispano Mk II cannon, a 60-round drum each, and four .303 Brownings in the outer bays, 350 rounds each | [1][2]; "4 Browning guns and 2-20 m/m cannon (drum feed)" [4]; W3134 "2-20mm. guns and four 0.303 inch guns" [3a] |
| Rate of fire | Browning 1,150 rounds a minute | [13]; 1,200 (20 a second) [12] |
| | Hispano 600 rounds a minute | [12]; 600-700, 650-700 and 700-750 in different places [11] |
| Gun places | cannon 5.22 u (6 ft 9 in) out, measured on Marek's top view; the Browning No. 1 bay it took was 7.0 ft out; the Brownings 9.8 and 12.9 ft out (the A wing's outer pairs, unchanged) | [17][6][1] |
| Bombs | none as built (1941). Later fighter-bomber fits: two 250 lb under the wings or one 500 lb under the fuselage | [2][10] |
| Crew | pilot | |

## Colours: the 1941-42 day-fighter scheme, no national insignia

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

| Where | Colour | Approx. sRGB | Sources |
|---|---|---|---|
| Upper surfaces and fuselage sides | Ocean Grey and Dark Green, the disruptive pattern with Ocean Grey in Dark Earth's place | Dark Green (BS 381C 641) {72, 72, 55}, as the Mk I's; Ocean Grey {97, 106, 110} (est.: it isn't a BS 381C colour; between 638 Dark Sea Grey and 640 Extra Dark Sea Grey) | [14][15][16] |
| Undersides | Medium Sea Grey | (BS 381C 637) #8E9B9C = {142, 155, 156} | [14][15][16] |
| Spinner | Sky | (BS 381C 210) {187, 201, 165} | [14][15] |
| Band round the rear fuselage | Sky, 18 in wide, "immediately forward of the tail unit" | as the spinner | [15][14]; in photographs just behind the roundel, ahead of the tailplane [6][18] |
| Outer wing leading edges | yellow strips | | [14] |
| Propeller | black, yellow tips (not modelled) | | [15] |
| Canopy, pilot | the game's `kGlass`, `kLeather` | | |

- **Dates:** Fighter Command's day fighters went from Dark Earth and Dark Green over Sky to Ocean
  Grey and Dark Green over Medium Sea Grey once they took the fight across the Channel in 1941, the
  brown standing out over the sea [14]: the regulations went out on 8 August 1941, to be applied
  from 15 August, with Sky codes, spinner and tail band and the yellow leading edges [20] (a forum
  post by the author of a newsletter article; no date in [14]). The Sky spinner came from late 1940
  and the Sky band from early 1941 [14]. AP 2656A sets the scheme out (day fighters: Dark Green and
  Ocean Grey, Medium Sea Grey underneath, Sky spinners and the 18 in Sky band) [15].
- **Left off:** roundels, the fin flash, serials, squadron codes (the owner's rule: no national
  insignia).
- The hex values are screen approximations [16], not matched paint.

**Proposed for the Sky band and spinner next to the rings:**

- **The Sky band: leave it off (recommended).** Its real place on this model is y -6.6 to -7.75,
  starting **0.2 u behind the blue ring's end (-6.4)**: from most headings it would read as a
  fourth, pale ring, and blur the three-ring mark every UK plane shares. The rings already do the
  band's job, an ID mark round the rear fuselage. The paint pictures can show both (rings only, and
  rings plus the band); the reference marks both places.
- **The spinner: the game's red (recommended),** as the Mk I and every plane (the tests find the
  nose by `kSpinnerColour`). The Sky spinner is the period one; it can go in the paint pictures if
  the nose test may change.
- **The yellow leading edges: leave them off.** Yellow is Germany's ID colour in this phase (its
  yellow nose and rudder), and the thin strip is under a pixel at the game's size.

## Game values (proposed)

A new plane: the game has no values yet. Scaled with `planes.md`'s factors (0.641 u/s per mph,
turn × 4.44, climb 0.00636 u/s per ft/min, 266.67 s of tank per hour). The Spitfire I's approved
values beside it.

| `PlaneType` field | Proposed | In the game (scaled) | Spitfire I | From |
|---|---|---|---|---|
| `id`, `name` | `spitfire5b`, "Supermarine Spitfire Vb" | | | #246 |
| `nation`, `role` | UK, Fighter | | | |
| `year` | **1941** | the 1940-42 page | 1939 | W3134 June 1941, P8532 June 1941 [1][3a] |
| `top_mph` | **371** | 238 u/s; dive limit 381 u/s | 354 (227 u/s) | W3134 at 20,100 ft [3a] |
| `climb_fpm` | **3,250** | 20.7 u/s | 2,895 (18.4 u/s) | W3134's best, at 15,200 ft (3,240 from sea level) [3a]; the Mk I's 2,895 is its best too |
| `stall_mph` | **65 (est.)** | 41.7 u/s | 64 | the Pilot's Notes' 64 mph flaps and wheels down at 6,250 lb [8], scaled to 6,525 lb; factory flaps counted, as on the Mk I (75 clean, est.) |
| `turn_s` | **17 (est.)** | 94°/s | 17 (est.) | No Vb trial. The Mk I's 17 s (from RAE's 19 s at 12,000 ft): 8% heavier (wing loading 27.0 against 25.0 lb/sq ft) but with 17-43% more power (1,210 hp at 18,250 ft to 1,470 at 11,000, against the Merlin III's 1,030 at 16,000 ft), which roughly cancel |
| `endurance_h` | **1.5 (est.)** | 400 s tank | 1.5 (est.) | the same 85 gal and the same 248 mi combat range as the Mk I [2][6]; no endurance figure found |
| `pitch_rate_deg_s` | 60 | | 60 | as the other fighters |
| `engines` | 1 | | 1 | |
| `guns` | see below | 250 damage a second | 153 | |
| `gun_count` | 4 | | 4 | |
| `bomb_lb`, `bombs` | 0, 0 | | 0, 0 | none as built [2] |
| `engine_hp`, `wing_hp`, `fuselage_hp`, `tail_hp` | 40, 40, 60, 30 | | the same | as the other fighters (`planes.md`, Damage) |
| `model` | a new `ModelId` (dispatch 2) | | `Spitfire` | |
| `size` | **1.0** | | 1.0 | the owner, 2026-12-04 |
| `ceiling_ft` | 0 (was the game's 30,000 ft; its own since #259) | | 0 | real 37,500 ft [3a] |
| flaps | factory (`factory_flaps`) | **Factory** | factory | split flaps, as the Mk I [6] |

**The guns, as four entries** (the owner's rule: at most four entries; more guns become entries
standing for several, at their combined rate and rounds):

| Entry | `calibre` | `rpm` | `rounds` | `side_u` | `barrels` | Stands for |
|---|---|---|---|---|---|---|
| 0 | `Cannon20` | 650 (est.) | 60 | -5.2 | 1 | the port Hispano, its drum |
| 1 | `Cannon20` | 650 (est.) | 60 | 5.2 | 1 | the starboard Hispano |
| 2 | `Rifle` | 2,300 | 700 | -8.7 | 2 | the port wing's two Brownings, 350 rounds each |
| 3 | `Rifle` | 2,300 | 700 | 8.7 | 2 | the starboard wing's two |

- **The cannon's rate:** 650 (est.), as the Mk I's MK IB upgrade uses for the same gun; the sources
  give 600 [12] to 750 [11]. The hangar would read "2 x 20mm, 4 x .303".
- **The places:** the cannon at ±5.2 u, traced on Marek's top view (the MK IB upgrade has them at
  ±5.4, the Browning bay's place [6]); the Brownings' pair middles at ±8.7 u (7.54 and 9.92 u
  [6]), as the Mk I's outer pairs.
- **How fast it kills:** the two cannon 173 damage a second, the Brownings 77, together 250 (the
  Mk I's eight Brownings 153). The cannon empty in 5.5 s, the Brownings in 18.3 s (the Mk I's
  15.7 s).
- **Where it sits:** the fastest fighter built so far (the Mk I 354 mph, the Hurricane I 316), with
  the best climb after the P-36A's (est.) 3,400 ft/min. The other 1940-42 planes are being
  researched alongside it.

## Upgrades (proposed)

The guns, engine, fuel, armour and bombs rows; the sight, fire suppression and ammunition rows are
the generic ones, and the flaps row shows **Factory**. None repeats what the Vb has: the Mk I's
armour and guns rows (seat and head armour, the IB's cannon) came with it, and the Merlin 45 runs on
the 100 octane fuel of the Mk I's engine row [5].

| Row | Name | R or F | Source or reasoning |
|---|---|---|---|
| Guns | 4 x 20 MM CANNON (VC) | R | The Vc's "C" (universal) wing, from October 1941, took four belt-fed Hispanos with 120 rounds each [10][1]; A&AEE flew AA873 so in March 1942 (374 mph at 19,000 ft, 2,900 ft/min, handling as other Vs) [3]. Fitted: all four entries `Cannon20`, 650 rounds/min (est.), 120 rounds, `barrels = 1`; inner pair at ±5.2 u, outer at ±5.9 u (est.: the C wing's second cannon bay, just outboard; not measured). No Brownings: 347 damage a second for 11.1 s. Its weight isn't modelled (the guns row changes no performance). |
| Engine | +16 LB BOOST (COMBAT) | R | The Merlin 45 cleared for +16 lb for 3 minutes in combat in 1942: +1,050-1,100 ft/min of climb below 8,800 ft and about +35 mph below 13,000 ft, nothing at 20,000 ft (AA878) [3b]; No. 129 Sqn speed-tested at +16 lb in June 1942 [3]. The game's engine upgrade adds 10% speed and 13% climb at every height (331 to 366 mph at 10,000 ft is +11%; 3,250 to 3,710 ft/min +14%). |
| Fuel | 45 GAL SLIPPER TANK | R | The Vb was the first Spitfire to carry slipper drop tanks under the centre section [1]; the Spitfire V's notes cover 30, 45 and 90 gal tanks [19]. 85 + 45 gal is 53% more, against the game's 45% (30 gal would be 35%, 90 gal 106%: AB320 flew with one [3]). Tanks can't be dropped in the game. |
| Armour | UNDER-SEAT ARMOUR (VC) | R | The Vc added armour under the pilot's seat and over the wing ammunition boxes [1]. The Vb already had the 73 lb head and back plates, the plate over the glycol tank, the 3 mm cover over the fuel tanks and the bullet-proof windscreen of the 1940 Spitfires [1]. The game's armour halves hits on the pilot. |
| Bombs | 1 x 500 LB BELLY BOMB | R | Spitfire Vbs were fitted as fighter-bombers with two 250 lb bombs under the wings or one 500 lb under the fuselage [2][10]. The 500 lb is today's 34 u blast with 68 damage (`planes.md`, Bombs by weight); the wing pair (the Mk I's field-mod fit, from the Malta Vc) would be the alternative. |
| Flaps | WING FLAPS | Factory | Split flaps from the factory, as the Mk I [6]; counted in its 65 mph stall (est.). |

The names are 19-22 characters, within the 24 allowed.

**Considered and not proposed:**
- **Clipped wings** (32 ft 2 in [1]): they change the model's span, and no upgrade row changes the
  model.
- **The Merlin 50:** a normal one was rated at +16 lb in combat [3], what the engine row already
  gives.
- **The Merlin 45M or 50M of the LF Vb** (+18 lb, cropped impeller): 4,270 ft/min at 3,850 ft and
  350 mph at 5,900 ft, but slower than the Vb above about 15,000 ft (336 mph at 20,000) [3], and
  most had clipped wings. The game's engine row adds speed at every height, which the +16 lb rating
  matches better.
- **The Merlin 46:** rated for more height, so its gain is high up (W3322, which also had a
  fuel-injection pump: 368 mph at 22,500 ft [3]); the engine row adds speed at every height.
- **Belt-fed cannon with the Brownings kept** (the C wing's usual fit: 120 rounds a cannon [10][1])
  would be the guns row's milder alternative: 11 s of cannon fire, the Brownings as now.

## The model (for dispatch 2)

The block plan is in the reference drawing, every block with its Part. It is the Spitfire I's plan
(`spitfire1.md`, The model as built, and `spitfire_model()`) with:

- **The wing 0.6 u lower** (the correction above): the four panels a side keep their x stations,
  outlines, thicknesses and 6° dihedral, the mid-plane now -1.23 at the root and +0.14 at the tip;
  R1 -1.63..-0.82 at x 1.2 to -1.05..-0.35 at x 6.2, R2 to -0.54..0.05, R3 to -0.28..0.25, R4 to
  -0.11..0.39. The radiator's top follows the wing (z -2.47..-1.40).
- **The cannon** (`LeftWing`, `RightWing`): a barrel 0.2 u square, x ±5.12..5.32, y 6.69..8.63, z
  -1.15..-0.95, and its sleeve x ±5.05..5.39, y 6.69..6.97, z -1.20..-0.88. Thin, like the
  Gladiator's struts (0.15 u); dark grey. Losing a wing takes its cannon.
- **The drum blisters** (`LeftWing`, `RightWing`): x ±5.36..5.84, y 2.0..3.96, z -0.45..-0.20, 0.2 u
  over the wing's top. Paint-sized: it may not show, and can be left off if it doesn't.
- **The oil cooler** (`LeftWing`): x -2.60..-1.85, y 4.40..6.40, z -2.05..-1.45, with the circular
  entry drawn in the front view (est. size: no drawing found shows the Vb's).
- **The paint:** Ocean Grey in place of Dark Earth block for block, Medium Sea Grey in place of Sky
  underneath, the rings in the Mk I's place; the Sky band and spinner per the owner's pick.
- **Size:** 28.3 u across, 23.0 u long (23.2 with a Rotol spinner), about 6.3 u from the radiator to
  the fin top, as the Mk I.

## Open questions

1. **The standard:** W3134's 1941 Vb (recommended), or a later one (the +16 lb rating fitted, which
   would take the engine row), or the LF Vb (clipped wings, a low-level engine)?
2. **The Sky band:** leave it off next to the rings (recommended), or show it at its real place
   0.2 u behind the blue ring, in the paint pictures?
3. **The spinner:** the game's red (recommended) or the period Sky (the nose test would need
   another way to find the nose)?
4. **The overlap with the Spitfire I's MK IB upgrade:** an upgraded Mk I fires exactly the Vb's
   guns. Keep it (it is the real Mk Ib, and the Vb's cannon came from it), or give the Mk I another
   guns upgrade?
5. **The guns row:** four cannon (the Vc, recommended; no Brownings) or belt-fed cannon keeping the
   Brownings? And the outer cannon's place, ±5.9 u (est.)?
6. **The stall, 65 mph (est.):** no Vb figure was found; it is the Mk I's Pilot's Notes figure
   scaled to the Vb's weight. Or keep the Mk I's 64?
7. **The turn, 17 s (est.),** the same as the Mk I, or 16 s for the extra power, or 18 s for the
   extra weight?
8. **The wing height:** this drawing lowers the wing 0.6 u to match NACA's front view and Marek's
   side view. Build the Vb so (recommended), or keep the Mk I's height so the two match? And should
   the Spitfire I be corrected too (its model, hit zones and damage diagram), in its own change?
9. **The spinner's shape:** the Mk I's (drawn; W3134 flew "a standard Spitfire I airscrew") or the
   longer, pointed Rotol most Vbs had (0.22 u longer; Rotol Vbs were a little faster above 20,000 ft
   [1], not in the figures)?
10. **The oil cooler's size** is an estimate; NACA's VA drawing shows a round cooler in the same
    place. A Vb underside photograph would settle it.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the 1941 set, as the Spitfire I's: Type B on the upper wings (56 in), Type A under them
  (50 in), A1 on the fuselage (35 in), and the 1940 fin flash, in the RAF's dull colours.
- **Spinner:** Sky {187, 201, 165}.

## Sources

1. [Wikipedia: Supermarine Spitfire (early Merlin-powered variants)](https://en.wikipedia.org/wiki/Supermarine_Spitfire_(early_Merlin-powered_variants)) (the Mk V and the B and C wings; Price 1999, 2002; Morgan and Shacklady 2000; Matusiak 2004; Barbic 1996)
2. [Wikipedia: Supermarine Spitfire variants: specifications, performance and armament](https://en.wikipedia.org/wiki/Supermarine_Spitfire_variants:_specifications,_performance_and_armament) (the Mk Vb W3134 and LF Vb W3228 columns, from Price 1999 and 2010)
3. [Mike Williams: Spitfire Mk V Performance Testing](https://web.archive.org/web/2021/http://www.spitfireperformance.com/spitfire-V.html) (A&AEE reports: X4922, W3134, AA873, AB320, AA878, W3322, W3228; No. 129 Sqn ORB; archived, as the site is offline)
   - 3a. [A&AEE: Spitfire Mk VB W.3134, brief performance trials, 18 June 1941](https://web.archive.org/web/2021/http://www.spitfireperformance.com/w3134.html)
   - 3b. [A&AEE: Spitfire Mk VC AA.878, climb, speed and cooling tests at combat rating, 25 November 1942](https://web.archive.org/web/2021/http://www.spitfireperformance.com/aa878.html)
4. [Air Ministry: Aircraft Types, Spitfire V, Merlin 45, July 1941, via WWII Aircraft Performance](https://web.archive.org/web/2021id_/http://www.wwiiaircraftperformance.org/Spitfire_V_Merlin_45_July1941)
5. [Merlin XLV operational limitations, 1941, via WWII Aircraft Performance](https://web.archive.org/web/2021id_/http://www.wwiiaircraftperformance.org/Merlin-45-limitations-July_1941.jpg)
6. [NACA WR L-334: Measurements of the flying qualities of a Supermarine Spitfire VA airplane (1942)](https://ntrs.nasa.gov/citations/19930092582) (dimensions, fuel, three-view with the front view, photographs)
7. [NACA: Stalling characteristics of the Supermarine Spitfire VA airplane (Vensel and Phillips, 1942)](https://ntrs.nasa.gov/citations/19930092581)
8. [RAF Jever: Spitfire Pilot's Notes, stalling speeds](https://www.rafjever.org/spitfirepic047.htm)
9. [HistoryOfWar: Supermarine Spitfire Mk V](https://www.historyofwar.org/articles/weapons_spitfire_mkV.html)
10. [HistoryOfWar: Supermarine Spitfire, the gun wings](https://www.historyofwar.org/articles/weapons_spitfire_wings.html)
11. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404)
12. [Anthony G. Williams: WW2 fighter armament effectiveness](https://web.archive.org/web/2017/http://quarryhs.co.uk/WW2guneffect.htm) (rates of fire: Hispano II 10 a second, Browning .303 20)
13. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the British .303 Mk II: 1,150 rounds/min)
14. [Dinger's Aviation Pages: Spitfire markings and camouflage](https://www.dingeraviation.net/spitfire/spitmark.htm)
15. [Air of Authority: Development of squadron markings and codes 1939-1945](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (AP 2656A, the camouflage chapter: day fighters)
16. [W3Schools: British Standard (BS 381) colours](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
17. [Marek Cel: Supermarine Spitfire Mk Vb three-view (CC0)](https://commons.wikimedia.org/wiki/File:Supermarine_Spitfire_Mk_Vb_3-view.svg) (the traced outlines, cannon and blisters)
18. Photographs of Spitfire Vb BM597 on Wikimedia Commons: [by Kogo (GFDL)](https://commons.wikimedia.org/wiki/File:Spitfire_F_VB_BM597.jpg), [by Tony Hisgett (CC BY 2.0)](https://commons.wikimedia.org/wiki/File:Spitfire_F_VB_BM597_(5927191592).jpg) (cross-checks: the cannon, the band's place)
19. [Air Corps Library: Spitfire F Mk V, 30 gallon and 45 gallon drop tanks standardized (AP 1565E)](https://aircorpslibrary.com/spitfire-f-mk-v-30-gallon-and-45-gallon-drop-tanks-standardized/) (a listing of the modification leaflets; a 30 and 90 gal leaflet beside it)
20. [PPRuNe forum: RAF camouflage colours during WWII, post 9](https://www.pprune.org/11039332-post9.html) (the Day Fighter Scheme's dates; a forum, so secondary)
