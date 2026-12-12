# Supermarine Spitfire Mk I (`spitfire1`)

Researched for #250 (the UK arrives, `aircraft_roster.md` phase 2): the UK line's step 5, the last
plane of the 1931-39 page. `wof-plane`'s first dispatch gave the specs and their sources, the
proposed game values and upgrades, and the open questions; the owner approved them on 2026-12-04
(Owner's decisions, below), and the model was built in the second dispatch. Figures marked
**(est.)** are estimates, with the method given.

The reference drawing (1.3 ft per u) is local only, in
`../WingsOfFreedom-references/spitfire1/reference.png`, with its sources listed beside it.

## Owner's decisions (2026-12-04)

Approved in #250: the game values and upgrade tables below with every recommended pick, and:

- **The standard:** early 1940 (Merlin III, a constant-speed propeller, 87 octane, no back armour);
  **year 1939**.
- **Stats:** top 354 mph; climb 2,895 ft/min; stall **64 mph** (counting its factory flaps); full
  circle **17 s** (est.); endurance 1.5 h (est.); one engine; HP engine 40, each wing 40, fuselage
  60, tail 30; hit size (`size`) **1.0** (every UK fighter, C5); no bombs as built; flaps from the
  factory (`factory_flaps`).
- **Guns:** the eight Brownings as **four entries, each a pair** (C1): Rifle, 2,300 rounds/min, 600
  rounds, `barrels = 2`; entries 0 and 1 the inner pairs at **±6.1 u**, entries 2 and 3 the outer
  pairs at **±8.7 u**, the real places (S5). The hangar counts the barrels ("8 x .303"), the readout
  says ".303" (C3).
- **Upgrades:** Guns **20 MM CANNON (MK IB)** (R): entries 0 and 1 become single 20 mm cannon
  (`Calibre::Cannon20`) at ±5.4 u, 650 rounds/min (est.), 60 rounds each, `barrels = 1`; the outer
  pairs stay, with the "b" wing's 700 rounds a pair (est., the table below); Engine **+12 LB BOOST
  (100 OCT)** (R); Fuel **40 GAL TANK (MK II LR)** (R); Armour **SEAT AND HEAD ARMOUR** (R); Bombs
  **2 x 250 LB WING BOMBS** (F, kept, S6); Flaps: from the factory.
- **The spinner** is the game's red (`kSpinnerColour`, C4).
- **The model:** about 37 blocks for the elliptical wing (S7).
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): the true 1940
  camouflage, Dark Earth and Dark Green over Sky, the game's red spinner. No ID marks and no theatre
  or unit marks; the marks described below are no longer built (their code is kept outside the repo,
  `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint** (picked from the paint pictures, 2026-12-04): the **true 1940 camouflage**, Dark Earth
  and Dark Green as built (not lightened), one Dark Green {72, 72, 55} (BS 381C 641) for the
  Spitfire and the Hurricane; **Sky undersides** (not black and white); and the UK's **red, white
  and blue bands round the rear fuselage**, like the biplanes'. The red spinner stays. **Bands on
  the fuselage only** (owner, 2026-12-04, for all seven UK planes): the chordwise bands first put
  across each wing are gone, the wings plain camouflage again.
- **Heights and outlines** follow the reference drawing.

### The model as built

Transcribed from the reference's block plan at 1.3 ft per u and checked against it (`--model-views`,
scale 24, half 15, overlaid with `tools/plane-ref/draw.ps1`): the outlines agree in all three views.
**28.3 u across (36 ft 10 in), 23.0 u long (29 ft 11 in) and 6.3 u from the radiator to the fin
top**, in flight with the gear up. Hits follow the blocks: the wings reach 14.15 u a side, from y
0.55 to 6.85 (the radiator and the oil cooler inside them); the body runs from the rudder (y -11.51)
to the spinner's tip (11.51), its engine zone from the firewall (y 6.76) forward, all of it ahead of
the cockpit. `size` 1.0 and the gun offsets are as approved (the area rule against the P-36A would
give 1.01).

Changes from the plan, none of them a figure:

- **The chin** is two tapers following its curve (one in the plan); the front one, steep enough to
  face you from ahead, stays in camouflage.
- **The fin** is three pieces shaped to the traced outline, the top one reaching down to z 3.0 so it
  shows at every heading, and **the rudder's foot** runs down to the tail cone's end (z -0.43) as
  the outline does; all **0.4 u thick** (planned 0.3), as the other fighters' fins.
- **The spinner** is a taper to a 0.25 u tip; **the cowling** narrows from 1.01 to 0.88 u as the top
  view does; **the hood** rises from 2.12 at its back to 2.28 at its front.
- **The tailwheel** is paint: too small to show at every heading, it still goes with the tail.
- **The tailplane's root** starts at x 0.3 (0.5 planned), to meet the tail cone.

**The paint as built** (each block one colour): Dark Earth {116, 95, 70} and Dark Green {72, 72,
55} alternate block by block, green inboard on the starboard wing and earth on the port, swapping at
each panel, with a patch of the other colour painted across the two inner panels; the cowling and
chin green, the tank bay earth, the cockpit green, the decking earth, the tail cone green then
earth, the fin green, the tailplane earth to port and green to starboard. **Underneath, Sky** {187,
201, 165} (BS 381C 210) under both wings and the fuselage, as plates a hair under the blocks that
stop 0.15 u short of every edge, so they never show from above; the radiator, the oil cooler and
the carburettor intake Sky too. From above and behind a pixel of the radiator can show beside the
starboard wing root, as the real one hangs below the wing. **The bands** (the biplanes' red, white
and blue): three round the tail cone from y -2.8 back, red in front, each **1.2 u long** (owner,
2026-12-04; first 0.8 u, under a pixel tall flying up or down the screen), the last running onto the
tail cone's aft taper, reaching 0.08 u under it so the Sky plate doesn't cut them. Nothing on the
wings (the chordwise wing bands, x 7.2 to 10.5, were taken off on 2026-12-04). At the full sprite
size, level, all three ring colours show at every heading but 168.75, 180 and 191.25 degrees, where
the blue drops out. **57 blocks:** 30
for the shape (the approved "about 37" was the plan's, which split the fuselage blocks for the
undersides) and 27 of paint (the undersides, the patches, the exhausts, the coolers, the tailwheel,
the bands), left off the damage wireframe.

**The paint pictures:** `out/agents/plane/paint-spitfire1.png` (not committed), rows (a) the
period default as first built (Night and White undersides), (a2) Sky undersides, (b) the camouflage
lightened about a third ({156, 128, 94} and {106, 106, 82}), (c) the camouflage with the biplanes'
red, white and blue bands round the body and spanwise along the wings, (d) silver with the bands;
`paint-spitfire1-banked.png` shows (a) and (a2) banked. The owner's pick combines (a), (a2) and the
bands, with the wing bands chordwise; then the bands on the fuselage only.

### The wing lowered (#246, owner 2026-12-04, C7)

The reference drawing put the wing **0.6 u too high** on the fuselage: its root's top (-0.22) is the
root fillet's top line (-0.20). NACA WR L-334's front view and head-on photograph put the wing's
mid-plane 0.5-0.7 u lower across the whole span, its root's underside at the fuselage's bottom, and
Marek Cel's side view agrees (`spitfire5b.md`, A correction to the Mk I's drawing). So the wing is
now **0.6 u lower across the whole span**, the drawing's numbers kept otherwise: the panels from
-1.63..-0.82 at the root to -0.11..0.39 at the tip (were -1.03..-0.22 and 0.49..0.99), the same
thickness, outlines and 6° dihedral. The radiator and the oil cooler under it keep their bottoms (z
-2.47 and, lowered with the wing, -2.05), their tops inside the wing (-1.40 and -1.45). Checked
against the Vb's reference (the same airframe with the corrected wing) with `--model-views` (scale
24, half 15): the outlines agree in all three views.

- **The height,** radiator to fin top, stays 6.3 u: the radiator's bottom is the lowest point.
- **The hit zones and the damage diagram** are worked out from the model seen from above
  (`core/hitbox.cpp`, `core/wireframe.cpp`), so they follow it and don't change: the wings still
  reach 14.15 u a side, from y 0.55 to 6.85. Only the sprites change.
- **The `20 MM CANNON (MK IB)` upgrade stays** (owner, V2).

## Which Spitfire I

The Mk I changed a lot between its first squadron, No. 19 in August 1938, and the Battle of
Britain [1][3]:

| Standard | Propeller and engine | Top speed | Best climb | Armour | Undersides |
|---|---|---|---|---|---|
| 1938-39, first 77 | Watts two-blade wooden, fixed pitch; Merlin II | 362 mph at 18,500 ft (K9787) [3a] | 2,530 ft/min at 11,000 ft [3a] | none | aluminium, then Night/White |
| 1939, from the 78th | de Havilland three-blade two-pitch; Merlin III from the 175th [1] | 367 mph at 18,600 ft (K9793) [3] | 2,175 ft/min at 9,700 ft [3] | none | Night/White |
| **Early 1940 (recommended)** | **Rotol (or DH) constant-speed; Merlin III, 87 octane, +6¼ lb** | **354 mph at 18,900 ft (N3171)** [3] | **2,895 ft/min at 10,000 ft** [3] | **none (N3171 lacked the 73 lb plate) [3]** | **Night/White** |
| Battle of Britain, Aug 1940 | constant-speed; 100 octane, +12 lb emergency boost | 353-355 mph at 18-20,000 ft [1][3] | 2,895 ft/min [1] | 73 lb seat and head plate, armoured glass | Sky |

**Recommended: the early-1940 Mk Ia** with a constant-speed propeller (the Rotol Spitfires of
Nos. 19 and 54 Squadrons from November-December 1939 [3]; DH kits converted the rest from 24 June
to 16 August 1940 [1]), still on 87 octane fuel and without the back armour. Why:
- **One trial gives every figure:** A&AEE's comparative trial of N3171, 19 March 1940 [3].
- **It is the Spitfire's famous climb** (2,895 ft/min), where the two-pitch K9793 managed 2,175.
- **The engine and armour rows become real 1940 retrofits:** +12 lb boost on 100 octane (from
  March 1940) and the 73 lb seat and head armour (mid-1940) [1][2][3]. Buying both makes it the
  Battle of Britain Spitfire.
- **Its period undersides are the Night/White split** (until June 1940), which reads apart from
  the German pale blue.

The Mk Ia has eight .303 Brownings (the "A" wing); the cannon Mk Ib is its guns upgrade (below).

## Specifications

| | Figure | Sources |
|---|---|---|
| Span | 36 ft 10 in (11.23 m) | [2][6][7]; 36 ft 11 in [4] |
| Length | 29 ft 11 in (9.12 m) | [2][4][6][7] |
| Height | 11 ft 5 in (3.48 m), tail down over the propeller tip | [7]; 9 ft 10 in (3.02 m) [2]; 10 ft 11 in, datum level, wheels down [4]; 8 ft 2 in level with the gear up, measured on the reference |
| Wing area | 242.1 sq ft (22.48 m²) | [2]; 242 sq ft [4] |
| Wing | elliptical; NACA 2212 section at the root to 2208 at the tip; aspect ratio 5.62; mean chord 7 ft 1 in; dihedral 6° on the leading edge; split flaps to 85° | [4] |
| Tailplane | span 10 ft 6 in | [4] |
| Weight | 5,935 lb (K9793), 6,050 lb (N3171, no armour), 5,819 lb (K9787) on trials; 4,306-4,810 lb empty | [3][2][6] |
| Engine | one Rolls-Royce Merlin III (Merlin II in the first 174), V-12, liquid-cooled; 1,030 hp at 16,000 ft on 87 octane at +6 lb; 1,310 hp at 9,000 ft at +12 lb on 100 octane (5 minutes, from March 1940) | [1][2][3] |
| Fuel | 85 gal (Imp.) in two tanks ahead of the cockpit (84 gal on K9787) | [4][3a] |
| Top speed | **354 mph at 18,900 ft** (N3171, constant-speed, +6¼ lb) | [3] |
| | 367 mph at 18,600 ft (K9793, two-pitch) | [2][3] |
| | 362 mph at 18,500 ft (K9787, wooden fixed pitch) | [1][3a][6] |
| | 353 mph at 20,000 ft (Battle of Britain Mk I) | [1] |
| | 355 mph at 17,800 ft (R6774, DH constant-speed, with armour and armoured glass) | [3] |
| | +12 lb boost: 314 mph at sea level, 359 mph at 11,500 ft (RAE) | [3] |
| | 355-362 mph | [7] |
| Climb | **2,895 ft/min at 10,000 ft** (N3171; 2,820 at 2,000 ft, 2,905 at 11,000 ft, 7.7 min to 20,000 ft) | [1][3] |
| | 2,175 ft/min at 9,700 ft (K9793, two-pitch; 1,625 at 2,000 ft, 11.4 min to 20,000 ft) | [2][3] |
| | 2,530 ft/min at 11,000 ft (K9787; 2,090 at sea level, 9.4 min to 20,000 ft) | [3a][6][7] |
| Ceiling | 34,700 ft (N3171); 34,400 ft (K9793, est.); 31,900 ft (K9787) | [3][3a] |
| Stall | 73 mph clean, 64 mph with flaps and wheels down (indicated, at 6,250 lb; Mk II Pilot's Notes) | [5] |
| | 64 mph clean, 58 mph flaps and wheels down (indicated, uncorrected; K9787 at 5,800 lb) | [3b] |
| | best approach 85 mph; flaps cut the stall by about 12 mph (K5054) | [3b][3c] |
| Turn | 19 s for 360° at 12,000 ft, full throttle, without losing height (696 ft radius, 2.65 g); the Me 109E took 25 s (885 ft) | RAE, Sept 1940 [3] |
| Endurance and range | 395 mi on internal fuel | [7] |
| | 248 mi (400 km) combat range | [2] |
| | 78.8 gal/h at 322 mph (7,000 ft, +6 lb): about 1.1 h; 24 gal/h at 200 mph: about 3.5 h | [3b] |
| Guns | eight .303 in Browning Mk II, four in each wing, outside the propeller disc | [1][8] |
| Rate of fire | 1,150 rounds a minute each | [8] |
| Rounds | 300 a gun (2,400), about 15 s of fire | [1]; 350 a gun [2] (its list isn't by variant) |
| Gun positions | 7.0, 8.9, 9.8 and 12.9 ft out from the centreline, each wing (measured on NACA's front view) | [4] |
| Bombs | none | [1][6] |
| Crew | pilot | |

## Colours: the early-1940 scheme, no national markings

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

| Where | Colour | Approx. sRGB | Sources |
|---|---|---|---|
| Upper surfaces and fuselage sides | Dark Earth and Dark Green in the disruptive Temperate Land Scheme (the "A" pattern; its mirror, the "B" pattern, went on alternate airframes until early 1941) | Dark Earth (BS 381C 450) #745F46 = (116, 95, 70); Dark Green (BS 381C 641) #484837 = (72, 72, 55) | [10][12][13][16] |
| Undersides, port | Night (black), wing and half the fuselage | (BS 381C 642) #282B2F = (40, 43, 47) | [10][11] |
| Undersides, starboard | White, wing and half the fuselage | about (230, 230, 225) | [10][11] |
| Spinner | black | | [10][12] |
| Propeller | black, yellow tips (not modelled) | | |
| Canopy, pilot | glass; leather helmet (the game's `kGlass`, `kLeather`) | | |

- **The split:** AMO A154/39 (27 April 1939) set it: starboard underside and half the fuselage
  white, port black, no underwing roundels. Fighter Command had used it since the Munich crisis
  (September 1938). Early deliveries had silver (aluminium) undersides, and some factories kept
  silver on the nose and tail for a while [10][11].
- **Later:** Sky (BS 381C 210, #BBC9A5 = (187, 201, 165)) on all undersides from 6 June 1940; the
  port wing black again over Sky from 27 November 1940; Sky spinners from late 1940 and a Sky
  band round the rear fuselage from early 1941 [10][11][12].
- **Left off (owner, 2026-12-04):** roundels, the fin flash, serials, squadron codes, the gas
  patch and the red fabric patches over the gun ports.
- The hex values are screen approximations of the BS 381C standards [13], not matched paint.

## What differs from the game: the proposed game values

A new plane: the game has no values yet, and every figure is the owner's to approve. Scaled with
`planes.md`'s factors (0.641 u/s per mph, turn × 4.44, climb 0.00636 u/s per ft/min, 266.67 s of
tank per hour).

| `PlaneType` field | Proposed | In the game | From |
|---|---|---|---|
| `id`, `name` | `spitfire1`, "Supermarine Spitfire I" | | #250 |
| `nation`, `role` | UK, Fighter | | |
| `year` | 1939 | | the roster; in squadron service from 4 Aug 1938 [1] (1938 would keep it on the 1931-39 page too) |
| `top_mph` | **354** | 227 u/s; dive limit 363 u/s | N3171 [3] |
| `climb_fpm` | **2,895** | 18.4 u/s | N3171 at 10,000 ft [1][3] (2,820 at 2,000 ft) |
| `stall_mph` | **64** | 41 u/s | flaps and wheels down [5]: factory flaps are counted, as on the P-36A and Bf 109B (73 clean) |
| `turn_s` | **17 (est.)** | 94°/s | RAE's 19 s at 12,000 ft [3], quicker low down: 19 × √0.69 (the air density there) ≈ 16 s, rounded up for the Merlin III's lower power at sea level |
| `endurance_h` | **1.5 (est.)** | 400 s tank | 395 mi [7] at about 270 mph |
| `pitch_rate_deg_s` | 60 | | as the other fighters |
| `engines` | 1 | | |
| `guns` | 4 × {Rifle, **2,300 rpm, 600 rounds**}, `side_u` -6.1, 6.1, -8.7, 8.7 | 9,200 rounds/min, 2,400 rounds, 15.7 s of fire; 153 damage a second | each entry is a pair of Brownings (1,150 rpm, 300 rounds each) [1][8]; see Open questions |
| `gun_count` | 4 | | |
| `bomb_lb`, `bombs` | 0, 0 | | none [1] |
| `engine_hp`, `wing_hp`, `fuselage_hp`, `tail_hp` | 40, 40, 60, 30 | | as the other fighters (`planes.md`, Damage) |
| `model` | a new `ModelId::Spitfire` | | dispatch 2 |
| `size` | **1.0** | | every fighter but the F-22 is 1.0; the P-36A (37 ft 4 in span) is the same size as the Spitfire. True to the P-26A it would be about 1.3 |
| `ceiling_ft` | 0 (was the game's 30,000 ft; its own since #259) | | real 34,700 ft [3] |
| flaps | factory (`factory_flaps`) | shown as **Factory** | split flaps, 85° [4] |

- **The gun offsets** are the pairs' middles: guns 1 and 2 at 7.0 and 8.9 ft (5.4 and 6.9 u),
  guns 3 and 4 at 9.8 and 12.9 ft (7.5 and 9.9 u) [4]. Entries 0 and 1 are the inner pairs, so
  the guns upgrade can swap them for cannon.
- **Where it sits:** the fastest plane in the game so far (P-36A 313 mph, Bf 109B 292), climbing
  slower than the P-36A's (est.) 3,400 ft/min.

## Upgrades (proposed)

The guns, engine, fuel, armour and bombs rows; the sight, fire suppression and ammunition rows are
the generic ones, and the flaps row shows **Factory**.

| Row | Name | R or F | Source or reasoning |
|---|---|---|---|
| Guns | 20 MM CANNON (MK IB) | R | The Mk IB: 24 cannon Spitfires with No. 19 Sqn by 16 August 1940 [1]; A&AEE tried the 2 cannon + 4 Browning fit on Mk Is X4257 and R6770 in February 1941 [3]. Fitted: entries 0 and 1 become 20 mm cannon at ±5.4 u, 650 rounds/min (est., 600-750 [9]), 60 rounds each (the drum [9]); the outer pairs stay (350 rounds a gun on the "b" wing, so 700 a pair (est.)). |
| Engine | +12 LB BOOST (100 OCT) | R | 100 octane fuel and +12 lb emergency boost from March 1940: 1,310 hp at 9,000 ft, 28-34 mph more below 10,000 ft (RAE: 314 mph at sea level, 359 at 11,500 ft) but little at its best height [1][2][3]. The game's engine upgrade adds 10% speed and 13% climb at every height. |
| Fuel | 40 GAL TANK (MK II LR) | R | A close variant: the Mk II Long Range of early 1941 had a fixed 40 gal tank under the port wing [1]. 85 + 40 gal is 47% more, against the game's 45%. |
| Armour | SEAT AND HEAD ARMOUR | R | 73 lb of steel plate for the pilot's head and back from mid-1940; N3171 hadn't it in March 1940 [1][3]. The game's armour halves hits on the pilot. |
| Bombs | 2 x 250 LB WING BOMBS | F | No Spitfire I carried bombs. Modelled on the Malta Spitfire Vc field fit of 1942, a 250 lb bomb under each wing (EP201) [1]. |
| Flaps | WING FLAPS | Factory | Split flaps from the factory, 85° down [4]; counted in its 64 mph stall. |

The names are kept to 23 characters, as long as today's longest ("INJECTED ENGINE (P-26B)").

## The model (for dispatch 2)

The block plan is in the reference drawing, with every block's Part:
- **Engine:** spinner, cowling, chin, exhausts. **Fuselage:** tank bay, cockpit bay, spine, chin
  intake, wing-root fillets. **Cockpit:** windscreen, the blown hood, the pilot's head. **Tail:**
  two tail-cone tapers, the rudder foot, a three-step rounded fin, the tailplane, the fixed
  tailwheel.
- **Each wing:** four tapered panels following the traced ellipse (the leading and trailing edges
  at each end are on the drawing), with 6° dihedral; at least 0.5 u thick, as thinner slabs break
  up edge-on.
- **Under the wings:** the radiator under the right wing (`RightWing`), the small oil cooler under
  the left (`LeftWing`). As `Engine` blocks inside 3 u of the centreline they would stretch the
  nose's hit zone back over the cockpit (`core/hitbox.cpp`).
- **Size:** 28.3 u across, 23.0 u long, 6.3 u from the radiator to the fin top. Origin: x 0 on the
  centreline, y 0 at the middle of the length, z 0 at the middle of the fuselage.
- **Colours:** the fuselage blocks split into a camouflaged top and a lower half in Night (port)
  and White (starboard), as the Bf 109B's fuselage is split; the camouflage alternates Dark Earth
  and Dark Green from block to block in the "A" pattern.

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above): four pairs (C1), the
real gun places, early 1940, 1939, stall 64, turn 17 s, the cannon upgrade and the field-mod bombs
kept, the red spinner, about 37 blocks. The undersides (9) and the colours over the farmland (11)
went to the paint pictures, and the owner picked from them on 2026-12-04: Sky undersides, the
camouflage true, and the red, white and blue bands.

1. **The eight guns.** `kMaxGuns` is 4 and each `GunSpec` is one gun. Proposed: four entries,
   each standing for a pair, at twice the rate (2,300 rounds/min) and twice the rounds (600). The
   rounds, the rate and the 15.7 s of fire are real; the change is four streams of rounds and
   tracers instead of eight. The alternatives need code: raise `kMaxGuns` to 8, or give `GunSpec`
   a count of barrels. Which?
2. **The gun offsets:** the real places (pairs at ±6.1 and ±8.7 u) put the streams 12-17 u apart,
   as the guns fired straight ahead in the game while the real ones were harmonised to meet at
   about 250 yd by mid-1940. Keep the real places, or pull them in (the P-36A's wing guns are at
   4 u)?
3. **The standard to fly:** the early-1940 constant-speed Mk Ia (recommended), the 1939 two-pitch
   one (367 mph but 2,175 ft/min), or the Battle of Britain one (its engine and armour rows would
   then be fitted already, and the undersides Sky)?
4. **The year:** 1939 (the roster) or 1938 (its first squadron)? Both keep it on the 1931-39 page.
5. **The stall:** 64 mph (flaps down, counted as factory flaps) or 73 mph (clean)?
6. **The turn:** 17 s (est.) or RAE's measured 19 s at 12,000 ft? The game's Bf 109B has 18 s
   (est.); a 19 s Spitfire would turn worse than it, where RAE found the Spitfire well ahead of
   the 109E (19 s against 25 s).
7. **The guns upgrade** is the Spitfire Vb's armament (step 8 of the line). Keep it, or choose
   another (none fits in four entries without dropping guns)?
8. **The bombs row:** a field mod on a fighter that carried no bombs in 1940. Keep it, or leave
   the plane without one?
9. **The undersides:** a block has one colour, so the wings' black and white undersides would
   need eight thin underside slabs (the other fighters' wings are one colour top and bottom).
   Add them, or split only the fuselage? And the period scheme (Night/White) or Sky?
10. **The spinner:** the period one was black, but the game's tests find the nose by
    `kSpinnerColour` (red) on every plane. Keep the red?
11. **Dark Earth and Dark Green over the farmland** may be hard to see (the Bf 109B's green was
    picked to stay clear of the fields). Keep the period colours, or lighten them a little?
12. **Block count:** about 37 blocks, against about 14 for the other fighters, for the ellipse,
    the rounded fin and the underside colours. Fine?
13. **The trace:** Marek Cel's three-view is about 4.5% long for its span (and NACA's own top view
    more), so the length and the span were scaled separately (the wing then comes to 241 sq ft).
    Heights in the profiles differ by up to 4%; the reference uses Marek Cel's.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the day fighters' of August to November 1940, in the RAF's dull colours: Type B on the
  upper wings (56 in, at x ±9.4, y 3.9), Type A under them (50 in), A1 on the fuselage (35 in, at
  y -2.12, Supermarine's place), and the 1940 fin flash (rear edge on the hinge at y -10.3, base
  z 1.35, its red cut back to the leading edge).
- **Spinner:** black, Night {40, 43, 47}.

## Sources

1. [Wikipedia: Supermarine Spitfire (early Merlin-powered variants)](https://en.wikipedia.org/wiki/Supermarine_Spitfire_(early_Merlin-powered_variants)) (Price 1996, 2002; Morgan and Shacklady 2000)
2. [Wikipedia: Supermarine Spitfire variants: specifications, performance and armament](https://en.wikipedia.org/wiki/Supermarine_Spitfire_variants:_specifications,_performance_and_armament)
3. [Mike Williams: Spitfire Mk I Performance Testing](https://web.archive.org/web/2021/http://www.spitfireperformance.com/spitfire-I.html) (A&AEE and RAE trial reports 1936-41: K9787, K9793, L1007, N3171, R6774, X4257 and R6770; RAE turning trials; Squadron ORBs; archived, as the site is offline)
   - 3a. [A&AEE: K9787 performance trials, 6 January 1939](https://web.archive.org/web/2021/http://www.spitfireperformance.com/k9787.html)
   - 3b. [A&AEE: K9787 fuel consumption, handling and diving trials, 15 June 1939](https://web.archive.org/web/2021/http://www.spitfireperformance.com/k9787-fuel.html)
   - 3c. [A&AEE: K5054 handling trials, September 1936](https://web.archive.org/web/2021/http://www.spitfireperformance.com/k5054.html)
4. [NACA WR L-334: Measurements of the flying qualities of a Supermarine Spitfire VA airplane (1942)](https://ntrs.nasa.gov/citations/19930092582) (the A-wing airframe; description, three-view)
5. [RAF Jever: Spitfire Mk II Pilot's Notes, stalling speeds](https://www.rafjever.org/spitfirepic047.htm)
6. [HistoryOfWar: Supermarine Spitfire Mk I](https://www.historyofwar.org/articles/weapons_spitfire_mkI.html)
7. [Warbirds Resource Group: Supermarine Spitfire](https://warbirdsresourcegroup.org/BARC/spitfire.html) (it gives the Mk I four Brownings, which is wrong)
8. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the .303 Browning, 1,150 rounds/min)
9. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404)
10. [Dinger's Aviation Pages: Spitfire markings](https://www.dingeraviation.net/spitfire/spitmark.htm)
11. [Dinger's Aviation Pages: black and white undersides](https://dingeraviation.net/articles/blackandwhite.htm)
12. [Classic Warbirds: Fighter Command camouflage during the Battle of Britain](https://www.classicwarbirds.co.uk/articles/fighter-command-camouflage-during-the-battle-of-britain.php)
13. [W3Schools: British Standard (BS 381) colours](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
14. [Marek Cel: Supermarine Spitfire Mk Vb three-view (CC0)](https://commons.wikimedia.org/wiki/File:Supermarine_Spitfire_Mk_Vb_3-view.svg) (the traced outlines)
15. [B. Huber: Spitfire Mk I profile (CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Spitfire_MKI_Wiki.jpg) (a cross-check)
16. [ww2aircraft.net: RAF "A" and "B" pattern Spitfire camouflage](https://ww2aircraft.net/forum/threads/raf-a-and-b-pattern-spitfire-camo.33013/) (a forum, so secondary)
