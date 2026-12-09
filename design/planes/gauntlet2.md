# Gloster Gauntlet Mk II (`gauntlet2`)

Researched for #250 (the UK arrives), step 2 of the UK line (`aircraft_roster.md`). This is
dispatch 1 of the `wof-plane` flow: the specs and their sources, the proposed game values and
upgrades, and the reference drawing. The owner approved it on 2026-12-04 (Owner's decisions,
below); the model was built from it in the second dispatch.

## Owner's decisions (2026-12-04)

Approved in #250: the game values and upgrade tables below with every recommended pick, and:

- **Stats:** year **1936**; top 230 mph; climb 2,300 ft/min; stall 55 mph (est.); full circle 13 s
  (est.); endurance 2.3 h (est.); one engine; HP engine 40, each wing 40, fuselage 60, tail 30; hit
  size (`size`) 1.0.
- **Guns:** 2 × Vickers .303 (Rifle) in the fuselage sides, synchronised, **850 rounds/min**, 600
  rounds each, side ±1.0 u. The dashboard reads ".303" (the main session's `gun_label`).
- **No bombs and no factory flaps.**
- **Upgrades:** Guns **2 WING BROWNINGS** (F): two Rifle guns at **±4.9 u** (the inner struts),
  400 rounds, 1,140 rounds/min [13]; Engine **MERCURY IX ENGINE** (F); Fuel **BELLY TANK** (F);
  Armour **SEAT ARMOUR PLATE** (F); Bombs **4 x 20 LB BOMBS** (R); Flaps **WING FLAPS** (F).
- **The hub** is the game's red (`kSpinnerColour`).
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): silver
  (aluminium dope), the game's red spinner. No ID marks and no theatre or unit marks; the marks
  described below are no longer built (their code is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint,** picked from the pictures (`out/agents/plane/paint-gauntlet2.png`, row c2), the same
  for all three biplanes: **silver, with red, white and blue bands** round the rear fuselage (and at
  first spanwise along the top wing in the band's place), red in front; no squadron band, dogteeth,
  roundels, fin flashes, serials or codes. Three bands from y -0.4 back, a hair proud of the fuselage,
  **1.2 u long each** (owner, 2026-12-04; first 0.8 u, under a pixel tall flying up or down the
  screen). **Bands on the fuselage only** (owner, 2026-12-04, for all seven UK planes): the stripes
  along the top wing are gone, the wing plain silver again. At full size, level, all three show at
  every heading but 180 degrees, where the blue drops out. Dope
  {196, 200, 206}, cowling and nose `kSilverDark`, collector ring {150, 104, 64}, struts
  {140, 144, 150}, red {196, 36, 40}, white {236, 236, 232}, blue {40, 62, 152}.
- **Heights and outlines** follow the reference drawing.

### The model as built

Transcribed from the planned blocks below at 1.3 ft per u and checked against `reference.png`
(`--model-views`, scale 24, half 14): the outlines agree in all three views. **25.1 u across,
20.3 u long, 8.5 u from the wheels to the top wing.** Hits follow the blocks: the wings reach 12.56
u a side, from y 1.0 to 6.79; the body runs from the rudder (y -10.1) to the hub (10.16). `size`
(1.0) and the gun offsets (±1.0) are as approved.

One change from the plan: **the gear legs run from the hubs up to the fuselage's underside**,
along the traced front-view lines (x 2.45 at the hub, 1.05 at the fuselage). The planned upright
legs at x 2.32-2.58 stood ahead of the lower wing's leading edge, hanging in the air beside the
fuselage.

The model was first built with No. 74 Squadron's yellow band and black dogteeth; with the bands
(above) the tail cone is one block again, as the dogteeth no longer split it.

### Camouflage (for the paint picture)

- At the Munich crisis (September 1938) the RAF's all-silver Gauntlets, with the Furies,
  Gladiators and Demons, "had their upper surfaces quickly camouflaged in brown and green" (Dark
  Earth and Dark Green), and the black and white undersides were applied: **the port wing's
  underside black, the starboard's white** [28]; half the fuselage's underside each colour from
  AMO A154/39, 27 April 1939 [28].
- Dark Green and Dark Earth stayed the day fighters' upper colours from 1938 until August 1941
  [29].
- No drawing of a Gauntlet's own pattern was found (the article on it, Howley's in *Air
  Enthusiast*, 2005, showed only as a catalogue record): the picture's pattern is a blocky
  two-colour approximation, Dark Earth {104, 84, 58} and Dark Green {64, 76, 46}.

### Still open after the model

1. ~~The paint scheme~~: silver with the red, white and blue bands spanwise in the band's place
   (row c2), owner 2026-12-04 (Paint, above).
2. **`aircraft_roster.md`** still gives the Gauntlet II as 1935; the approved year is 1936 (the
   main session's file).

- **The plane:** a single-seat, two-bay biplane fighter of equal span with rounded tips, a Bristol
  Mercury VI S2 radial in a ringed cowling, an open cockpit, fixed split-axle gear and two
  synchronised Vickers .303 guns in the fuselage sides [1][5][26]. It was the RAF's last
  open-cockpit fighter [1].
- **Mk I and Mk II:** the Mk II is the Mk I built Hawker's way after Hawker bought Gloster in 1934:
  a Hawker-style rear fuselage and wing-spar structure [1][6]. Outside, and in performance, the two
  are the same [4][5]. Mk Is: 24. Mk IIs: **204** [1][6] or **221** [1] (the article's text and its
  infobox disagree); 246 Gauntlets in all, 17 of them built in Denmark [6].
- **In service:** the Mk I from 1935 with No. 19 Squadron (25 May 1935 [4]; January 1935 [21][24]).
  The Mk II from **1936**: K5265 went from the factory to No. 111 Squadron in March 1936 [20], and
  Nos. 56 and 111 were the first Mk II squadrons [1][27]. The roster says 1935; see Open questions.
- **Propeller:** a two-blade wooden Watts, replaced on RAF Gauntlets by a three-blade Fairey metal
  propeller in 1937 [7][19]. Neither is modelled (the game draws a hub only).

Numbers marked **(est.)** are estimates where the sources give nothing or conflict.

## Specifications

| | Gauntlet Mk II | Sources |
|---|---|---|
| Span | **32 ft 9.5 in** (9.99 m) [1][9][12]; 32 ft 9 in [2]; 32.8 ft [3] | [1][2][3][9][12] |
| Length | **26 ft 5 in** (8.05 m) [1][2][3][9]; 8.00 m for the restored GT-400 [12] | [1][2][3][9][12] |
| Height | **10 ft 3 in** (3.12 m) [1][2]; 10.2 ft [3]. No source says in what attitude. The traced three-view gives 11 ft 0 in level (wheels to the top wing) and about 10 ft 8 in tail down | [1][2][3], drawing [26] |
| Wing area | **315 sq ft** (29.3 m²) [1][2]; the traced planforms give 319 sq ft | [1][2] |
| Weights | empty 2,770 lb [1] (2,769 [2][3]); loaded 3,970 lb [1] (3,971 [2][3]) | [1][2][3] |
| Engine | Bristol Mercury VI S2 nine-cylinder radial: **645 hp** [1]; **640 hp** [2][3][6][7][9]; 570 hp [5] | |
| Top speed | **230 mph at 15,800 ft** [1][2][4][10] (370 km/h at 4,800 m [6]). The prototype: 212 mph at 14,500 ft [8][10]; 210 mph at 14,000 ft and 163 mph at sea level with the Mercury VIS [5]. No sea-level figure found for the production aircraft (the restored GT-400, re-engined with a 520 hp Alvis Leonides, gives 300 km/h at sea level [12]) | |
| Climb | **2,300 ft/min** initial [1][2][3][10]; **20,000 ft in 9 min** [1][10] (an average of 2,220 ft/min). The prototype: 2,000 ft/min [5] | |
| Ceiling | **33,500 ft** [1][2][4] (33,497 ft [3]; 10,200 m [6]) | |
| Stall / landing | **no stall figure found.** Landing speed **about 50 mph** [10]; **55 mph** (89 km/h) [11] | [10][11] |
| Range, endurance | range **460 mi** [1][2][3][4][9]; no endurance figure found. Fuel 81 gallons at take-off (the early version) [8] | |
| Flaps | **none**: the Gladiator, developed from the Gauntlet, was "the first British fighter to utilize flaps" [14] | [14] |
| Guns | **two .303 Vickers Mk V**, synchronised, in the fuselage sides [5][7]; **600 rounds a gun** [5][7] ("twin Vickers guns, 1,200 rounds" [8]) | [5][7][8] |
| Rate of fire | the Vickers .303 aircraft gun: **850 rounds/min with its muzzle booster** [13]; synchronised it fires slower, by an amount no source gives | [13] |
| Bombs | none as standard; **"optional underwing bomb racks"** [6]. In 1940, No. 430 Flight's Gauntlets in the Sudan each carried **eight 11 kg incendiaries** (Metemma, 7 September) and **9 kg (20 lb) Cooper bombs** (Galabat fort, 5 October) [6], and No. 3 Squadron RAAF's dive-bombed Italian columns in December [6][7] | [6][7] |
| Crew | pilot | |

## Colours: No. 74 Squadron, Hornchurch, 1937-38

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

The owner's choice for the silver 1930s fighters (2026-12-04): historical colours, with one real
squadron's bright unit bars along the fuselage and across the top wing, and **no national
markings** (no roundels, fin flashes or serials).

- **Finish:** overall aluminium (silver) dope on the fabric [19][10], natural aluminium on the
  metal panels, the cowling and the forward fuselage [19] (the kit's colour chart). The cowling's
  front exhaust collector ring shows bronze-brown in every profile [17][19][21][22][23]. Black
  tyres, silver struts.
- **The squadron: No. 74 ("Tiger")**, at Hornchurch, flew the Gauntlet II from March/April 1937 to
  February 1939 [17][18]. Wikipedia notes the squadron's 1954 Meteors brought back "tiger stripe"
  markings, "something not seen since the Gloster Gauntlets" [18].
- **The bars:** a **yellow band with black dogteeth** (black triangles, points up and down) along
  each side of the fuselage, a short piece ahead of the roundel and a long one behind it to about
  the tailplane, and the same band **across the upper surface of the top wing** between the
  roundels:
  - the Silver Wings painting guide for **K7815** (the CO's aircraft, Hornchurch 1937) shows both,
    the wing bar spanning about 77% of the span and about a third of the chord, a little ahead of
    mid-chord [19];
  - the Air of Authority profile [17] and a photo of **K7817** of No. 74 Squadron [20] show the
    fuselage band about as tall as the roundel (half the fuselage's depth there). The kit's art draws
    it thinner (about 0.4 of the depth); the plan follows the photo.
  - In model u (the reference drawing): fuselage band y 0.6 to -5.5, z -0.80 to 0.65 (about 1 ft
    11 in deep); wing band x -9.6 to 9.6, y 4.4 to 5.9.
- **Left out:** the roundels (so the fuselage band runs through where the roundel was; see Open
  questions), the serials, the CO's red fin and the squadron badge on it [19].
- **Proposed palette** (for dispatch 2, to approve): silver dope a touch brighter and bluer than
  today's `kSilver` {182, 186, 192}, e.g. {196, 200, 206}, so it reads apart from the He 51's
  `kRlmGrey` {176, 179, 168} even before the bars (the Gladiator I's proposal does the same);
  `kSilverDark` for the cowling and nose panels; collector ring {150, 104, 64}; bar yellow
  {232, 190, 40}; dogteeth and tyres `kDark`.
- **Other squadrons, if the owner prefers** (all flew the Mk II [17][21][22][23][27]):
  - **No. 19** (Duxford; Mk I from 1935, Mk II September 1936 to February 1939 [21]): **sky blue and
    white checks**, two rows, either side of the roundel [21][24] (photos of its Mk Is [20]; no photo
    of a 19 Squadron Mk II found, though K7808 was one [25]). Bright, but checks are as hard as
    dogteeth to show in blocks.
  - **No. 111** (Northolt, June 1936 to January 1938 [22][27]): one **black** bar behind the roundel
    [22]; not a bright colour, and not visible in the photos of its K5265 [20].
  - **No. 56**: red and white checks [23]. **No. 151**: a light blue bar with a black centre line;
    **No. 213**: a yellow bar edged in black (the Air of Authority profiles, in `R/sources/`).
- The Fury I's proposal uses No. 1 Squadron's red bars and the Gladiator I's No. 72's red and blue,
  so No. 74's yellow and black keeps the three apart.

## Game values (proposed)

For `core/planes.cpp`, at the scale in `design/planes.md` (speed 0.641 u/s per mph, turn × 4.44,
climb 0.00636 u/s per ft/min, tank 266.67 s per hour). The game column is empty: it's a new plane.

| Field | Game today | Researched | Proposed | Game value from the scale |
|---|---|---|---|---|
| id, name | | | `gauntlet2`, "Gloster Gauntlet II" | |
| nation, role, year | | UK fighter; Mk II from March 1936 [20] | UK, Fighter, **1936** (the roster says 1935) | |
| `top_mph` | | 230 at 15,800 ft [1][2][4][10] | **230** | 147 u/s |
| `climb_fpm` | | 2,300 initial [1][2][3][10] | **2,300** | 14.6 u/s |
| `stall_mph` | | no stall figure; landing about 50 [10] or 55 [11] | **55 (est.)** | 35 u/s |
| `turn_s` | | none found | **13 (est.)** | 123°/s |
| `endurance_h` | | 460 mi range [1][2][3][4][9] | **2.3 (est.)** | 613 s tank |
| `pitch_rate_deg_s` | | | 60 (fighter) | |
| `engines` | | 1 | 1 | |
| guns | | 2 × Vickers .303, 600 rounds each [5][7] | 2 × `Calibre::Rifle`, **850 rpm** [13], **600 rounds** [5][7], `side_u` **-1.0 / +1.0 (est.)**, `Mount::Fixed` | |
| `bomb_lb`, `bombs` | | none as standard [6] | 0, 0 (bombs are its upgrade) | |
| HP | | | engine 40, each wing 40, fuselage 60, tail 30 (as the other fighters) | |
| `model` | | | a new `ModelId::Gauntlet` (dispatch 2) | |
| `size` | | span 32 ft 9.5 in | **1.0** (as every single-seat fighter) | |
| `ceiling_ft` | | 33,500 ft [1][2][4] | 0 (was the game's 30,000 ft; its own since #259) | |
| `cruise_mph`, `raid_top_ft` | | | 0 (fighter) | |

- **Stall (est.):** the two landing speeds (50 and 55 mph [10][11]) are thin sources. The wing
  loading, 3,970 lb on 315 sq ft = 12.6 lb/sq ft, sits between the P-12E's (11.8, stall 55 (est.))
  and the He 51B's (14.3, 62 (est.)), which scales to about 57; 55 splits the two. The P-26A's
  stall was taken from its landing speed the same way (`planes.md`).
- **Turn (est.):** no source gives a sustained turn time. 13 s is the He 51B's and Ar 65E's
  estimate, the biplanes it meets: lighter wing loading than the He 51B but a heavier power loading
  (6.2 lb/hp against 5.6). The P-12E's 12 s would also be defensible for a type famed for its
  handling.
- **Endurance (est.):** no source gives one. The game's other planes come out at their range over
  about 0.85 of top speed (the P-26A 360 mi / 1.8 h = 200 mph; the P-12E 570 / 3.5 = 163); the
  Gauntlet's 460 mi gives 2.35 h, and 81 gallons [8] at a Mercury's cruising thirst of about 30-35
  gallons an hour (est.) gives 2.3-2.7 h. 2.3 h, the Ar 65E's and P-36A's tank (613 s).
- **Rate of fire:** the game's other synchronised rifle-calibre guns use 1,000 rounds/min (est.).
  The Vickers' 850 [13] is its free-firing rate with the booster; synchronised it is lower. 850
  keeps the real figure (the Gladiator I's proposal uses 850 for its Vickers too).
- **Gun side offsets:** the guns sit in troughs in the fuselage sides, ahead of the cockpit; the
  fuselage is about 1.27 u half-width there, so ±1.0 (est.), as the P-26A and He 51B.
- **Size:** 1.0, as the P-26A, He 51B and P-36A. The model is 25.1 u across against the P-26A's
  22 u; if `size` should follow the real span it would be about 1.15.
- **How it compares at step 2:** almost the P-26A's speed (147 u/s against 150) and climb (14.6
  against 15.0), with the He 51B's turn (123°/s against the P-26A's 100) and the lowest stall at
  this step; two rifle-calibre guns at 850 a minute, about 28 rounds a second.

## Upgrades (proposed)

R is a real fit of the type or a close variant, F a field mod (`aircraft_tree.md`). The bomb sight,
fire suppression and ammo boxes are the same on every plane.

| Row | Name (as in the hangar) | R/F | Source or reasoning |
|---|---|---|---|
| Guns | **2 WING BROWNINGS** | F | No Gauntlet carried more than its two Vickers [1][5][6]. The Gladiator, developed from it, carried a .303 under each lower wing [15][16]: Brownings, 400 rounds each [16], about 1,140 rounds/min [13]. Two more entries (`kMaxGuns` is 4), at the shared wing-gun offset ±4.0 or at the inner interplane struts, ±4.9. *Alternative:* **2 WING LEWIS GUNS** (F), the Gladiator prototype's and first batch's fit [15], one 97-round drum each. |
| Engine | **MERCURY IX ENGINE** | F | The Gladiator I's 830-840 hp Mercury IX [15][16] in place of the 640-645 hp VI S2. The upgrade's +10% speed (start) matches the Gladiator's 253 mph against the Gauntlet's 230 [16]. *Alternative:* **FAIREY METAL PROPELLER** (R), the real 1937 change on RAF Gauntlets [7][19], though its real gain was small. |
| Fuel | **BELLY TANK** | F | No auxiliary tank found for any Gauntlet; a field mod, as on the P-12E, P-26A and Ar 65E. |
| Armour | **SEAT ARMOUR PLATE** | F | None found; a field mod, as on the other biplanes. |
| Bombs | **4 x 20 LB BOMBS** | R | "Optional underwing bomb racks" [6]; No. 430 Flight's Gauntlets bombed Galabat fort with 9 kg (20 lb) Cooper bombs on 5 October 1940 [6]. Four is (est.): the sources don't give the count. 20 lb is about a 12 u blast at 23 damage (`planes.md`, Bombs by weight). *Alternative:* **8 x 11 KG INCENDIARIES** (R), 430 Flight's load on 7 September 1940 [6]. |
| Flaps | **WING FLAPS** | F | It left the factory without flaps; the Gladiator brought them in [14]. A field mod, as on the Ar 65E, He 51B and P-12E. |

## The reference drawing

`../WingsOfFreedom-references/gauntlet2/` (local, never committed): `reference.txt`,
`reference.png` (scale 24, half 14: dispatch 2 uses `--views-scale 24 --views-half 14`), and
`reference-bp-check.png`, the reference with the traced three-view laid over it in red.

- **Traced from** the-blueprints.com three-view [26] (`R/sources/bp-gauntlet-2.png`), checked
  against the Finnish Mk II profile, the Air of Authority profiles and the photos in `R/sources/`.
  Each view is scaled by the real figures: the side by the length (26 ft 5 in), the top and front
  by the span (32 ft 9.5 in). The top view's planforms give 319 sq ft of wing against the real
  315, and its length agrees with the side view's to 0.5%.
- **Origin:** x 0 on the centreline; y 0 at the middle of the length (hub tip 10.16, rudder 10.16
  back); z 0 on the thrust line, the middle of the fuselage (fuselage z -1.8 to 1.7).
- **Model size:** 25.1 u across, 20.3 u long, 8.6 u from the wheels to the rudder top.
- **What the drawing shows:** equal-span wings, 4.25 u chord, the top wing staggered 1.5 u ahead,
  both with about 2.2-2.4° of dihedral (a 0.45 u rise at the tips) and rounded tips; a semicircular
  cut-out in the top wing's trailing edge over the cockpit; two bays of struts (x ±4.9 and ±9.5);
  an elliptical tailplane 8.6 u across; a tall rounded fin and rudder; the split-axle gear with the
  wheels 5.0 u apart.

### The planned blocks

| Block | Part | x | y | z | Notes |
|---|---|---|---|---|---|
| hub | Engine | ±0.40 | 9.05..10.16 | ±0.40 | |
| engine face | Engine | ±1.40 | 8.91..9.05 | ±1.40 | dark |
| collector ring | Engine | ±1.70 (cross) | 8.65..8.91 | ±1.70 (cross) | bronze |
| cowling | Engine | ±1.78 × z ±1.25, and ±1.25 × z ±1.78 | 7.56..8.65 | | two crossed boxes, as the P-12E's |
| nose | Engine | ±1.30 | 6.50..7.56 | -1.60..1.60 | natural metal |
| fuselage | Fuselage | ±1.27 | 0.60..6.50 | -1.78..1.66 | |
| windscreen | Cockpit | ±0.55 | 2.62..3.00 | 1.66..2.20 | |
| pilot | Cockpit | ±0.42 | 1.50..2.30 | 1.42..2.55 | |
| tail cone | Tail | ±1.27 to ±0.30 | 0.60 to -7.80 | -1.75..1.64 to -0.95..0.60 | tapered, in three layers: silver, the bar, silver |
| 74 Sqn bar | Tail | the cone's sides | 0.60..-5.50 | -0.80..0.65 | the cone's middle layer for that length |
| fin | Tail | ±0.20 | -7.60..-5.70 | 0.60..3.30 | leading edge from z 0.9 at y -5.7 to 3.3 at y -7.6 |
| rudder | Tail | ±0.20 | -10.10..-7.60 | -0.50..2.60 | plus a top (y -9.50..-7.60, z 2.60..3.50) and a foot (y -9.20..-7.60, z -0.95..-0.50) |
| tailplane | Tail | ±2.00, tips ±2.00..4.28 | -9.00..-5.80, tips -8.60..-6.40 | -0.32..-0.02 | |
| top wing centre | LeftWing / RightWing | 0..±2.60 | 3.30..6.79 | from 2.22, 0.8 thick | the cut-out over the cockpit |
| top wing | LeftWing / RightWing | ±2.60..±11.00 | 2.54..6.79 | slab from 2.22 at the root, 0.8 thick, +0.48 at the tip | |
| top wing tip | LeftWing / RightWing | ±11.00..±12.56 | 3.20..6.20 | | the rounded tip |
| lower wing | LeftWing / RightWing | ±1.27..±11.00 | 1.00..5.28 | slab from -1.79 at the root, 0.7 thick, +0.47 at the tip | |
| lower wing tip | LeftWing / RightWing | ±11.00..±12.56 | 1.90..4.60 | | |
| wing bar | LeftWing / RightWing | 0..±9.60 | 4.40..5.90 | a thin plate on the top wing, 3.02..3.45 | yellow with dogteeth |
| interplane struts | LeftWing / RightWing | ±4.75..5.05 and ±9.35..9.65 | 4.45..4.75 | -0.94..2.41 and -0.75..2.58 | one per station, as the Ar 65E |
| cabane | Fuselage | ±0.85..1.15 | 5.25..5.55 | 1.66..2.25 | |
| wheels | Fuselage | ±2.25..2.75 | 5.11..7.19 | -5.00..-2.92 | |
| legs | Fuselage | ±2.32..2.58 | 5.95..6.35 | -3.90..-1.74 | |
| tail wheel | Fuselage | ±0.15 | -7.13..-6.47 | -1.98..-1.32 | |

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above); what is still open
after the model is listed there.

1. **The squadron:** No. 74's yellow and black (proposed), or No. 19's sky blue and white checks
   (the owner's example; a real Mk II unit, but no photo of one of its Mk IIs found), or No. 111's
   black bar (the other example; not a bright colour).
2. **The dogteeth in blocks:** at the game's 1.2-1.5 px per u, triangles 0.75 u wide are about one
   pixel. Alternating yellow and black blocks along the band (proposed), or a plain yellow band with
   thin black edges, which reads cleaner but isn't the real pattern.
3. **Where the roundels were:** the fuselage band runs straight through (proposed), or a silver gap
   is left; and the wing band stops at x ±9.6, where the roundels were.
4. **The year:** 1936, when the Mk II reached the squadrons [1][20][27], or the roster's 1935 (the
   Mk I's). Either keeps it second in the UK line and on the 1931-39 page.
5. **The estimates:** stall 55, turn 13 s, endurance 2.3 h (all (est.), reasons above).
6. **Rate of fire:** 850 (the Vickers' real rate [13]) or the game's usual 1,000 (est.).
7. **The upgrades' alternatives:** wing Brownings or Lewis guns; the Mercury IX (F) or the real
   Fairey propeller (R); 4 × 20 lb or 8 × 11 kg incendiaries. And which offset the wing guns use.
8. **Height:** the sources' 10 ft 3 in against the drawing's 11 ft 0 in level (about 10 ft 8 in
   tail down). The traced gear may be drawn about 0.3 u long; the plan follows the drawing.
9. **`size`:** 1.0 (proposed), or about 1.15 for its real span.
10. **The HUD's calibre name:** `calibre_name` shows ".30" for every rifle-calibre gun, so the
    Vickers .303s would read ".30" (the main session's call; the same for the Fury and Gladiator).

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** 1936-38, silver, in the RAF's bright colours (owner): Type A on the top of the upper wing
  and under the lower wing (44 in, est., at x ±10.9) and on the fuselage sides (24 in, est., at
  y -1.3); no rudder marks (gone by 1934).
- **Spinner:** the hub in bare metal {182, 186, 192}.

## Sources

1. [Wikipedia: Gloster Gauntlet](https://en.wikipedia.org/wiki/Gloster_Gauntlet) (specifications from D. N. James, *Gloster Aircraft since 1917*, 1971, p. 184)
2. [flugzeuginfo.net: Gloster Gauntlet Mk.II](https://www.flugzeuginfo.net/acdata_php/acdata_gloster_gauntlet_en.php)
3. [Military Factory: Gloster Gauntlet](https://www.militaryfactory.com/aircraft/detail.php?aircraft_id=623)
4. [Classic Warbirds: Gloster Gauntlet](https://www.classicwarbirds.co.uk/british-aircraft/gloster-gauntlet.php)
5. [HistoryOfWar: Gloster Gauntlet (SS.19)](https://www.historyofwar.org/articles/weapons_gloster_gauntlet.html)
6. [Håkans Aviation page: Gloster Gauntlet](http://surfcity.kund.dalnet.se/gauntlet.htm) (from F. K. Mason, *The Gloster Gauntlet*, Profile Publications 10, 1965, and C. Shores, *Dust Clouds in the Middle East*, 1996)
7. [Aircrew Remembered, McGuiness RAAF archive: No. 3 Squadron's Gauntlet operations, September 1940 to January 1941](https://aircrewremembered.com/mcguiness-raaf-archive-3sqn-gauntlet-operations-september-1940-to-january-1941.html)
8. [3 Squadron RAAF Association: the Gauntlet](https://3sqnraafasn.net/subpages/gauntlet.htm)
9. [SA Air Force: Gauntlet Mk II](https://www.saairforce.co.za/the-airforce/aircraft/162/gauntlet-mk-ii) (its length and span are swapped)
10. [Hangar 47: AZ Models Gloster Gauntlet Mk II preview](https://hangar47.com/gloster-gauntlet-mk-ii-preview/)
11. [migflug.com: Gloster Gauntlet](https://migflug.com/aircraft/gloster-gauntlet/) (landing speed 89 km/h; the page blocks automated reading, so this is from a search summary of it: weak)
12. [Lentomuseo Kymi: Gloster Gauntlet GT-400](https://karhulanilmailukerho.fi/lentomuseo/en/gauntlet/) (the world's only survivor, ex-K5271, restored with an Alvis Leonides)
13. [Dinger's Aviation Pages: aircraft machine guns](https://dingeraviation.net/machineguns/aircraftmguns.htm) (Vickers .303: 850 rounds/min with muzzle boost; Browning .303: 1,140)
14. [HistoryNet: the Gloster Gladiator](https://www.historynet.com/gloster-gladiator-ww2/) ("the first British fighter to utilize flaps")
15. [Wikipedia: Gloster Gladiator](https://en.wikipedia.org/wiki/Gloster_Gladiator) (developed from the Gauntlet; Mercury IX 840 hp; the prototype's two Vickers and two Lewis)
16. [HistoryOfWar: Gloster Gladiator](https://www.historyofwar.org/articles/weapons_gloster_gladiator.html) (830 hp Mercury IX, 253 mph at 14,500 ft; wing Brownings with 400 rounds)
17. [Air of Authority: No 74 Squadron aircraft and markings, 1917-1939](https://rafweb.org/Squadrons/Sqn%20Markings/SqnMark074.htm) (Gauntlet II March 1937 to February 1939; profile)
18. [Wikipedia: No. 74 Squadron RAF](https://en.wikipedia.org/wiki/No._74_Squadron_RAF) (Gauntlets from April 1937 at Hornchurch; the tiger stripes)
19. [Large Scale Planes: Silver Wings 1/32 Gloster Gauntlet Mk II](https://www.largescaleplanes.com/reviews/review.php?rid=2452) (painting guide for K7815, No. 74 Squadron, Hornchurch 1937; colour chart; the Fairey three-blade propeller)
20. [RAF-in-Combat: Gloster Gauntlet photos](https://www.raf-in-combat.com/downloads/april-2015-hawker-gauntlet-16-photos/) (K7817 and K7862 of No. 74 Squadron; K5265 of No. 111 from March 1936; No. 19's Mk Is)
21. [Air of Authority: No 19 Squadron aircraft and markings, 1931-1946](https://rafweb.org/Squadrons/Sqn%20Markings/SqnMark019B.htm) (Gauntlet I January 1935 to March 1939, Gauntlet II September 1936 to February 1939)
22. [Air of Authority: No 111 Squadron aircraft and markings, 1936-1947](https://rafweb.org/Squadrons/Sqn%20Markings/SqnMark111A.htm) (Gauntlet I/II June 1936 to January 1938)
23. [Air of Authority: No 56 Squadron aircraft and markings, 1917-1937](https://rafweb.org/Squadrons/Sqn%20Markings/SqnMark056.htm)
24. [Aviation Safety Network: Gauntlet Mk I K4083](https://aviation-safety.net/wikibase/68790) (delivered to No. 19 Squadron in January 1935, in its "blue and white chequer markings"; from a search summary, the page refuses automated reading)
25. [Aviation Safety Network: Gauntlet Mk II K7808](https://aviation-safety.net/wikibase/68849) (a No. 19 Squadron Mk II, lost 4 May 1938; from a search summary)
26. [the-blueprints.com: Gloster Gauntlet three-view](https://www.the-blueprints.com/blueprints/ww2planes/ww2-gloster/46355/view/gloster_gauntlet/) (traced for the reference drawing)
27. [Wikipedia: No. 111 Squadron RAF](https://en.wikipedia.org/wiki/No._111_Squadron_RAF) (Gauntlet Mk II May 1936 to February 1938)
28. [Dinger's Aviation Pages: the black and white undersurfaces](https://dingeraviation.net/articles/blackandwhite.htm) (the Munich crisis camouflage of the silver biplane fighters; AMO A154/39)
29. [Frontline Games: WWII RAF Temperate Land Scheme](https://www.frontlinegames.de/WWII-RAF-Temperate-Land-Scheme) (a paint maker's notes: Dark Green and Dark Earth from 1938 to August 1941; secondary)
