# Hawker Typhoon Mk Ib (`typhoon1b`)

Researched by `wof-plane`, dispatch 1, 2026-12-05, for #247 (`aircraft_roster.md`, Phase 4: the UK
line's **step 9**, after the Spitfire Vb, an **attack plane that flies like a fighter**; a 1942 plane,
so on the hangar's 1940-42 page). A new plane: every figure is the owner's to approve. Numbers marked
**(est.)** are estimates, with the method given. Bracketed numbers are the sources at the end.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/typhoon1b/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 18` (so dispatch 2
uses `--views-scale 20 --views-half 18`). Beside it, `reference-over-sources.png` lays the traced
three-view (magenta) and the car-door canopy's source (green) over the reference.

## The owner's decisions so far (2026-12-05, #247)

- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): the Day Fighter
  Scheme, Ocean Grey and Dark Green over Medium Sea Grey (its look (c)), the game's red spinner. No
  ID marks and no theatre or unit marks; the marks described below are no longer built (their code
  is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint:** period colours, and the owner picks at model time from three looks: (a) the UK's
  1940-42 rings round the rear fuselage (three, 1.2 u each, red in front); (b) this plane's own
  period ID marks; (c) plain. **No national insignia** (no roundels, fin flash, serials or codes).
- **Rockets are not built in this phase** (#260): the real fit is recorded below; no rocket upgrade.
- **Ceiling:** the game's becomes 65,000 ft and each plane's climb fades to nothing at its own
  service ceiling (#259); one figure is proposed below.
- **As an enemy** it makes base runs like the Ju 87D, at its own researched attack height
  (`flight.md`, Enemy attack planes; `PlaneType::attack_ft`).
- Dive brakes only if it had them (it didn't); a 30 mm calibre only if a fit needs it (none does).

## Which Typhoon, which year

| Standard | What it had | When | Sources |
|---|---|---|---|
| Mk IA | twelve .303 Brownings (the first 110 aircraft); car doors and a solid fairing behind the head | from September 1941 (No. 56 Squadron; AFDU's trials aircraft from 31 August 1941) | [4][6] |
| **Mk IB, 1942** | **four 20 mm Hispano Mk II** with bare barrels; the **car-door canopy** with a transparent rear panel; a **three-blade** de Havilland propeller; Sabre II | the Duxford Wing (Nos. 56, 266, 609) through 1942, Dieppe in August 1942; the third batch of 700 IBs delivered from 20 September 1942; 500 lb bomb racks from October 1942 | [1][2][6] |
| Mk IB, 1943 | cannon fairings, faired rudder balance, short exhausts (Hawker: about 400-410 mph); the +9 lb combat rating (A&AEE, July 1943) | 1943 | [2] |
| Mk IB, 1944 | the **sliding bubble canopy** (tested on R8809 from January 1943; production from JR333, about November-December 1943; kits for older aircraft before D-Day); a **four-blade** propeller from early 1944; Sabre IIA/IIB; RP-3 rockets or 2 x 1,000 lb bombs | 1944 | [2][6] |

**Recommended: the 1942 Mk IB, year 1942** (`PlaneType::year`, the roster's): it was in squadron
service in numbers through 1942 (the Duxford Wing from the spring, the second wave of squadrons in
the autumn as 700 more IBs came off the line [2]), and that keeps it on the 1940-42 page, as #247
says. It is flown as A&AEE measured R.7700 in mid-1942 [1]: Sabre II, four Hispanos, three-blade
propeller, 11,070 lb.

### The canopy: recommended the car-door canopy

- **It is the 1942 Typhoon's.** The bubble hood came to production at the end of 1943 [2][6]; every
  Typhoon of 1942 and nearly all of 1943 had the car-door hood (IWM's DN406 of May 1943 and JP853 of
  October 1943 both wear it [15][16]).
- **It goes with the period marks** of look (b): the black-and-white underwing stripes and the white
  nose were the car-door Typhoon's marks of late 1942-43.
- **It keeps the Typhoon apart from the Tempest V** (step 12 of the same line, bubble hood, the same
  chin radiator): from above, the framed hood with its rear panel sloping into a raised spine reads
  differently from a bubble.
- *Alternative:* the bubble hood (Kaboldy's drawing has it [21]): the Typhoon of Normandy, 0.14 u
  higher, ending sooner, with the rear spine the same.

## Specs

| Figure | Value | Sources |
|---|---|---|
| Span | **41 ft 7 in (12.67 m)** [6][7]; 41.5 ft (data sheet [3]) | [3][6][7] |
| Length | **31 ft 11.5 in, "early aircraft 1.5 in shorter"** (31 ft 10 in) (Mason [6]); 31 ft 11 in [7]; 32 ft (data sheet [3]). Traced: **31 ft 10 in (24.47 u)** from Kaboldy's three-view at the true span [21] | [3][6][7][21] |
| Height | 15 ft 4 in, "early aircraft 14 ft 10 in" [6]; 15 ft tail down [3]: both on the ground, tail down, over a propeller blade. In flight, gear up, radiator to fin top, traced: **8 ft 9 in (6.72 u)** [21] | [3][6][21] |
| Wing area | **279 sq ft** [6]; 278 sq ft gross [3]; the trace gives 278 | [3][6] |
| Wing | a flat centre section to 5.8 u (7.5 ft) out, then about 6 deg of dihedral (traced [21]); root NACA 2219, tip 2213 [6]; thick (19% at the root) | [6][21] |
| Engine | **Napier Sabre II**, H-24 sleeve-valve: 2,040 hp (AFDU, 1941 [4]); 2,180 bhp in M gear at sea level, 1,830 bhp in S gear at 11,500 ft, 3,700 rpm +9 lb (data sheet [3]); Sabre IIA 2,180 hp, IIB 2,200, IIC 2,260 [6][8]. Limits in 1942: climb 3,500 rpm +6 lb, level 3,700 rpm +7 lb for 5 min [1]; the +9 lb combat rating came in 1943 [2] | [1][2][3][4][6][8] |
| Propeller | 1942: three-blade de Havilland Hydromatic, 14 ft [1]; four-blade from early 1944 [6] | [1][6] |
| Weights | R.7700 on test 11,070 lb [1]; maximum 11,400, mean 10,600, light 9,800, tare 8,800 lb [3]; Mason: empty 8,840, gross 11,400, maximum 13,250 with two 1,000 lb bombs [6]; 12,450 lb with two 500 lb bombs; 14,000 lb overload with two 1,000 lb [5] | [1][3][5][6] |
| Top speed | **sources disagree:** **394 mph at 20,200 ft** (FS gear) and 376 at 8,500 ft (MS), A&AEE on R.7700, 1942, +7 lb [1]; 405 mph at 18,000 ft and 374 at 5,500 ft, mean weight, +9 lb (data sheet, 1944 [3]); Hawker's production checks 381-404 mph in 1942, 400-417 in 1943 (cleaner finish, sliding hood) [2]; 390 mph at 17,200 ft at +9 lb on the worn R.8762 ("not typical") [2]; 412 mph [7]; 422 mph at 12,500 ft (Sabre IIA, four-blade; Mason via [6]); 405 mph at 22,000 ft (Hawker, R8198, a Mk IA, December 1941 [2]) | [1][2][3][6][7] |
| Low down | 345 mph at 1,000 ft (+7 lb) [1]; 357 at +9 lb [2] | [1][2] |
| Climb | **2,790 ft/min** from sea level to 6,300 ft (MS gear, +6 lb climb rating), 2,000 ft/min at 17,800 ft (FS); 15,000 ft in 6.2 min, 25,000 ft in 12.4 min (A&AEE, R.7700 [1]); 15,000 ft in 6.2 min at maximum weight [3]; **3,840 ft/min** at 1,700 ft at the 1943 combat rating, 15,000 ft in 4.9 min (R.8762 [2]); 2,740 ft/min (Mason [6]) | [1][2][3][6] |
| Service ceiling | **32,200 ft** estimated, absolute 33,000 ft (A&AEE, R.7700, 11,070 lb, climb rating [1]); 34,500 ft (absolute 35,300) at the combat rating (R.8762 [2]); 33,000 ft at maximum weight, 34,000 ft at mean (data sheet [3]); 31,800 ft (Mason [6]); 35,200 ft [7]; 10,300 m (33,800 ft) Sabre IIA/IIB, 10,730 m (35,200 ft) IIC [8]; AFDU: the climb fell to 500 ft/min at 31,500 ft, "operational ceiling for a squadron ... about 26,000 feet" [4] | [1][2][3][4][6][7][8] |
| Stall | **80-90 mph IAS flaps and wheels up, 65-70 down, at the normal 11,400 lb**; 75-80 / 65-70 at 9,900 lb; 90-100 / 70-75 at 12,450 lb with two 500 lb bombs (Pilot's Notes [5]); 88 mph (Mason [6]) | [5][6] |
| Dive limits | 525 mph IAS; 450 with bombs, 480 with rocket rails [5]; AFDU dived it to 480 mph IAS [4] | [4][5] |
| Fuel, range | 154 gal (2 x 40 main, 2 x 37 nose) [5]; 151 gal in four self-sealing wing tanks (1941 [4]); **610 mi at the most economical 254 mph** at 15,000 ft, 560 with bombs, 1,000 with 2 x 45 gal drop tanks (244 gal) [3]; 690 mi clean, 510 with two 500 lb bombs, 1,090 with tanks (Thomas and Shores via [6]) | [3][4][5][6] |
| Endurance | 2 h 30 min at the most economical cruise at 10,000 ft, 2 h 20 min at 20,000 ft, after a climb and return allowance; 1 h at maximum continuous cruise (AFDU [4]); **2.4 h (est.):** 610 mi at 254 mph [3] | [3][4] |
| Guns | **four 20 mm Hispano Mk II** in the wings, belt-fed [6]; **140 rounds a gun** (data sheet [3]; the prototype too [6]); 576 rounds an aircraft in a 1944 planning paper (144 a gun [9]); rate 600-700 rounds/min (HS.404 [20]); the game's Hispano uses 650 (est.) | [3][6][9][20] |
| Bombs | **2 x 500 lb** on wing racks from October 1942 (No. 181 Squadron first) [6]; 2 x 500 lb is the data sheet's load in June 1944 [3]; **2 x 1,000 lb**: tested in 1943 [6][7], in the Pilot's Notes by Amendment List 1 to the November 1943 edition [5], dropped in action by April 1944 (Pentland's logbook [11]; "for two months" before D-Day [13]); a 1944 wing's bombs were 40% 1,000 lb and 60% 500 lb [9] | [3][5][6][7][9][11][13] |
| Flaps | **from the factory:** split trailing-edge flaps, hydraulic [4] | [4] |
| Armour, tanks | **from the factory:** a bullet-proof (armoured glass) windscreen [1][4][23], an armoured backrest [23], four self-sealing wing tanks [4]; more armour was added from 1943 (an unverified secondary claim of about 780 lb round the cockpit, engine bay and radiator bath; no primary source found) | [1][4][23] |
| Dive brakes | **none:** the Pilot's Notes have none [5]; AFDU found its deceleration "poor owing to its clean lines" [4] | [4][5] |

## How it attacked: the attack height (`attack_ft`)

For the enemy's base run (`flight.md`, Enemy attack planes): the height it flies toward the target
at, as the Ju 87D's 10,000 ft is the height it came in at before its dive.

| What | Figure | Sources |
|---|---|---|
| **RAF Tactical Bulletin No 45** (the RP attack, 1944) | against a defended target, "enter a 60 deg dive at about **8,000 feet**"; all eight rockets in one salvo "as the Typhoon passed through 4,000 feet", about 1,700 yd from the target, then a zoom climb out of the light flak's reach. Against light defences, "a 25 deg shallow dive at 3,500 feet", rippled at 1,500 ft and 1,000 yd | [9] (Price, quoting AIR 37/415 via Gooderson) |
| **The bombers' dive:** Harry Hardy, No. 440 Squadron RCAF (bomb Typhoons, 1944) | "We'd climb up to around **12,000 feet** and head straight for the primary target"; "On the beachhead we'd just get up high enough to dive-bomb, **8,000 feet**"; "If we weren't expecting any flak, we'd dive from **8,000-4,000 feet**. That was our standard dive"; against flak, bridges "from 11,000-6,000 feet"; "By the time you got to 4,000 you were doing 500 mph"; "The straighter you go down, the more accurate you are"; two 1,000 lb bombs for a set target, two 500s otherwise | [10][12] |
| S/L W. H. Pentland, No. 440 Squadron, his logbook, April 1944 | "diving **60 deg from 8000'**, pulling out at 1000'"; 1,000 and 500 lb bombs on bridges | [11] |
| Low level | No. 438 Squadron (bombs): "flying low level about 100 to 200 feet off the ground to attack our targets"; on D-Day "150 feet over the water" | [12] |
| 1943 (press) | a New Zealand report of September 1943: Typhoon bombers diving steeply from about 10,000 ft onto airfields, releasing in near-vertical dives (seen only through a search summary; the page is behind a bot wall, so unverified) | [26] |

**Proposed run height: 8,000 ft (160 u).** The height a Typhoon flew to the target at and rolled into
its standard 60 deg dive from: three independent sources agree (the RAF's own tactical bulletin via
Price, Hardy's "standard dive", and Pentland's logbook), for bombs and rockets alike. The bombs went at
about 4,000 ft and the pull-out bottomed at 1,000-3,000 ft. *Alternatives:* 12,000 ft (240 u, Hardy's
transit height to a deep target), 11,000 ft (220 u, his flak-defended bridges), 3,500 ft (70 u, the
shallow attack on light defences), or low level, 150 ft (3 u, No. 438 Squadron on D-Day).

**For the main session:** `flight.md` (Enemy attack planes) says the Fw 190F-8 and the Typhoon Ib
"attacked low, in shallow dives". For the Typhoon that is the exception: its standard attack with
bombs, as with rockets, was a steep 60 deg dive from about 8,000 ft; the 25 deg dive from 3,500 ft
was for lightly defended targets, and low-level runs were costly (Wikipedia gives 380 Typhoons lost
in 1943, largely to flak, against 103 German aircraft [6]).

## The ceiling (#259): 32,200 ft proposed

**32,200 ft:** A&AEE's estimated **service** ceiling for R.7700 [1] (the height where the climb falls
to 100 ft/min, not the absolute 33,000 ft), measured in 1942 at 11,070 lb at the climb rating, the
same trial, weight and rating as the proposed top speed and climb, so the three agree. Its climb fades
from 80% (25,760 ft) to nothing at 32,200 ft (644 u). *Alternatives:* 33,000 ft (the data sheet at
maximum weight [3]), 34,000 ft (its mean weight), 34,500 ft (the 1943 combat rating [2], which goes
with its engine upgrade), 31,800 ft (Mason [6]). It is among the lowest in the line, as the Typhoon
was: a low and medium altitude fighter, flagging above 20,000 ft [4].

## Rockets (recorded only, #260)

- **The fit:** **eight RP-3 three-inch rockets**, four on Mk I rails under each outer wing, with the 60
  lb semi-armour-piercing HE head or the 25 lb solid AP head [6][9]. Double-banked, 16 could be carried
  (rarely), some aircraft 12 [6]. Aluminium Mk III rails replaced the steel Mk I from December 1944 [6].
- **When:** a Mk I rail trial in June 1943; RP rails first fitted to No. 181 Squadron's production
  aircraft in October 1943, and No. 181 made the **first Typhoon rocket attack on 25 October 1943**
  (Caen power station) [6][7]. By D-Day 2nd TAF had **11 RP squadrons and 7 bomb squadrons** of
  Typhoons [6]. A Typhoon carried rockets or bombs, not both.
- **How they flew:** about 1,600 ft/s after launch in about 500 yd [9]; the attack profiles are in the
  table above; aiming was by eye, allowing for the drop, and sideslip, a 2 g pull or wind threw them
  tens of yards [9][13]. A direct hit wrecked a tank, but hits were rare [9].
- **No rocket upgrade is proposed** (the owner, #260).

## Colours and ID marks

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

Historical, with **no national insignia** (no roundels, fin flash, serials or squadron codes).

**The paint: the Day Fighter Scheme**, Dark Green and Ocean Grey in the disruptive pattern above,
**Medium Sea Grey** underneath [18]. The first Typhoons of September 1941 still wore Dark Earth and
Dark Green over Sky; Ocean Grey and Medium Sea Grey and the Sky band followed by the spring of 1942
(No. 266 Squadron's R7634, February-March 1942, in Pearson's profiles [14]). Photographs of 1943 show
the camouflage running low down the fuselage sides, Medium Sea Grey only underneath [16].

- **Screen colours:** the game's UK set, shared with the Hurricane IIc and Spitfire Vb: Dark Green
  {72, 72, 55}, Ocean Grey {97, 106, 110}, Medium Sea Grey {142, 155, 156} (BS 381C 637 [24]); Sky
  {187, 201, 165} (BS 381C 210, the Hurricane I's); for the marks, white {236, 236, 232} (the game's
  ID white), black about {30, 30, 30} (est.) and a yellow (est., see open question 10).
- **The spinner:** Sky in the period [18] (from March 1943 often Sky in front, black behind [14]); the
  game's red (`kSpinnerColour`) as every plane, unless the owner picks Sky.
- **How it goes on the blocks:** the camouflage in whole blocks, the two upper colours alternating
  as on the Hurricane IIc; Medium Sea Grey on the undersides of the wing panels, the tailplane, the
  chin radiator's lower half and the fuselage bottom (below about z -1.8).

### Look (a): the UK's 1940-42 rings

Three rings round the rear fuselage, 1.2 u each, red in front, as every UK plane: **red y -2.6 to
-3.8, white -3.8 to -5.0, blue -5.0 to -6.2.** That is behind the aerial mast (its foot at about y
-2.3) and the cockpit, where the real plane's fuselage roundel and codes sat, and just ahead of
where its Sky band was (marked in the reference, side view).

### Look (b): its own period's marks

| Marks | When | Where on this model | Sources |
|---|---|---|---|
| **Sky band**, 18 in, round the rear fuselage "immediately forward of the tail unit"; **Sky spinner** | the day fighters' marks from 1941 [25], the Typhoon's from early 1942 [14] to 1944 [18] | **y -6.2 to -7.35** (1.15 u), all round, its rear edge at the tailplane's leading edge (DN406, May 1943 [16]) | [14][16][18][25] |
| **White nose**, "the entire nose, as far back as the wing leading edge" | from November 1942 (No. 56 Squadron's R7679 [14]); pilots found it too visible, and it went in early 1943 | **y 8.2 to 10.68**, all round, the cowling and the chin radiator (the spinner Sky) | [6][14] |
| **Black underwing stripes**: four, 12 in wide, 24 in apart, chordwise from the wing root outward; then **white between them** (12 in black, 24 in white) | the black stripes with the white nose, late 1942; the black and white ordered December 1942, seen from February 1943 [14]; kept to D-Day (IWM: JP853, October 1943 [15]; still under MN235's cannon fairings, built early 1944 [17]) | under each wing, **black x 1.45-2.22, 3.76-4.53, 6.06-6.83 and 8.37-9.14, white between** (10 ft from the root, ending just inboard of the roundel's place [15]) | [14][15][17] |
| **Yellow upper-wing stripe**, leading edge to trailing edge over the inner cannon | early 1943 on [6][14] | **x 5.82 to 6.98** (18 in, centred on the inner cannon at 6.4 [6]; Pearson gives 12 in, 6.02 to 6.78 [14]) on both wings | [6][14] |
| **Yellow outer leading edges** | the day fighters' recognition strips, 1941-44; on MN235 under the cannon fairings [17] | **x 8.6 to 14.5** on each leading edge (est. from photographs: from the outer cannon to where the tip curves) | [17] |
| **Invasion stripes**: five 18 in bands, white-black-white-black-white | ordered for fighters on 4 June 1944; upper surfaces off a month later; all gone by the end of 1944 [19] | fuselage **y -0.45 to -6.22** (the rear band 18 in ahead of the tailplane's leading edge [19]); wings, five bands ending 6 in inboard of the wing roundels' place | [19] |

**Recommended for (b): the 1943 set,** worn the longest (February 1943 to June 1944) and by the
car-door Typhoon: **the Sky band, the black-and-white underwing stripes, the yellow upper-wing
stripes and the yellow outer leading edges** (the spinner as the owner picks). Why: these are the
marks that told the Typhoon from the Fw 190 and the RAF's own fighters, unique to it, and the
upper-wing yellow and the Sky band show from above, where the game looks. Not recommended: the white
nose (weeks long, disliked, and it would read like Germany's yellow-nose marks in the game), and the
invasion stripes (1944: the bubble-hood Typhoon's, and every Allied plane's; the Tempest V's own
period). **Note:** the underwing stripes show only in the banked poses, as the game is seen from
above.

## What differs from the game

A new plane: the game has no Typhoon, so every value below is the owner's to approve.

## Game values (proposed)

Scaled values use `PlaneScale` (`planes.md`, The scale).

| Field | Proposed | Basis | In the game |
|---|---|---|---|
| `id`, `name` | `typhoon1b`, "Hawker Typhoon Ib" (`model_name` "Typhoon Ib") | #247 | |
| `nation`, `role`, `year` | UK, Fighter, **1942** | Which Typhoon | the 1940-42 page; line step 9 |
| `top_mph` | **394** | A&AEE, R.7700, 1942 [1], as the Hurricane IIc took RAE's trial over its data sheet; the data sheet's 405 [3] the alternative | 253 u/s (the Spitfire Vb 238); dive limit 404 u/s |
| `climb_fpm` | **2,790** | A&AEE, R.7700, to 6,300 ft [1]; 3,840 at the 1943 combat rating [2] is the engine upgrade's | 17.7 u/s (the Spitfire Vb 20.7) |
| `stall_mph` | **78 (est.)** | Mason's 88 mph clean [6], within the notes' 80-90 at 11,400 lb [5], less the game's 11% for factory flaps (`upgrade.flap_stall`), the method of the P-40E and Hurricane IIc | 50 u/s |
| `turn_s` | **21 (est.)** | heavy for its wing: 39.8 lb/sq ft at 11,070 lb on 278 sq ft, 0.197 hp/lb, about the Fw 190A-3's (44 lb/sq ft, 0.19 hp/lb, 21 s); AFDU's Spitfire VB (17 s in the game) "could always turn more tightly" and got onto its tail in two turns [4] | 76 deg/s at its best turn speed (185 u/s) |
| `endurance_h` | **2.4 (est.)** | 610 mi at 254 mph [3]; AFDU's 2 h 30 min at the most economical cruise [4] | a 640 s tank at full throttle |
| `ceiling_ft` | **32,200** | above | climb fades from 25,760 ft, stops at 644 u |
| `attack_ft` (#247) | **8,000** | above | 160 u |
| `pitch_rate_deg_s` | 60 | fighters | |
| `engines` | 1 | | |
| `guns` | **4 entries, one cannon each:** `{Cannon20, 650 rpm (est.), 140 rounds, barrels 1}`, the inner pair (entries 0, 1) at **side_u -6.4, +6.4**, the outer (2, 3) at **-8.4, +8.4** | 140 a gun [3]; 600-700 rpm [20], 650 as the game's Hispano; places traced at ±6.40 and ±8.40 u [21] (airpages: ±6.51, ±8.50 [22]) | 43 rounds and 347 damage a second (as the Hurricane IIc); 12.9 s on the trigger (the IIc 8.3 s); the hangar "4 x 20mm" |
| `gun_count` | 4 | | |
| `bomb_lb`, `bombs` | **500, 2** | the 1942-43 load [3][5][6] | two 34 u, 68 damage blasts |
| `dive_brake_mph` | 0 | none [4][5] | |
| `attacker` | true | the roster: an attack plane | worth a bomber's 250 points as an enemy |
| HP | engine 40, each wing 40, fuselage 60, tail 30 | the fighters' split (`planes.md`, Damage) | |
| `size` | **1.0** | as every single-engined plane so far (open question 1: by area it is 1.11) | |
| `model` | a new `ModelId` (Typhoon) | | **two sprite cells**: 31.98 u across, past the Hurricane's 30.8 |
| Flaps | **Factory** | split flaps [4]: `typhoon1b` joins `factory_flaps()` | |
| Armour | **Factory** | armoured windscreen and backrest, self-sealing tanks [1][4][23]: joins `factory_armour()` as the P-40E (`ARMOUR, SEALED TANKS`, wound and leak effects from the start) | |

Against the UK line: the fastest UK plane so far (253 u/s against the Spitfire Vb's 238) and the
heaviest-hitting with the Hurricane IIc, with half again its time on the trigger, but it climbs and
turns worse than the Spitfire Vb and tops out about 10,000 ft lower than the Spitfire IX's proposal.

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names as they would appear in
`core/upgrades.cpp`'s table (24 characters at most). The Mk IA's twelve .303s are the earlier fit,
not an upgrade.

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `HISPANO MK V (TEMPEST)` | R (close variant) | No later gun fit is recorded for the Typhoon itself: it kept four Hispano Mk II [6][20]. The **Tempest V Series 2**, the Typhoon's development, carried the short-barrelled **Hispano Mk V**, lighter and faster-firing, 700-750 rounds a minute [20]: entries 0-3 at 750 (est.), the same rounds and places, about +15% fire. *Alternative:* no guns upgrade, the four cannon shown as **Factory** (as the P-40E's six .50s, E3). The Tempest V's own research may settle the Mk V's rate and rounds. |
| Engine | `+9 LB COMBAT RATING` | R | The Sabre II's combat rating, 3,700 rpm +9 lb for 5 minutes, measured by A&AEE on R.8762 in July 1943: climb **3,840 ft/min** against 2,790, 15,000 ft in 4.9 min against 6.2, 14 mph more below the full-throttle heights, but only 2 mph more at the top [2]. The game's engine upgrade (+10% speed, +13% climb) overstates the speed and understates the climb. *Alternative:* `SABRE IIB, 4-BLADE PROP` (R, 1944: 2,200 hp and the four-blade propeller [6]; no measured figures found). |
| Fuel | `2 x 45 GAL DROP TANKS` | R | Two 45 gal tanks, 154 to 244 gal: range 610 to 1,000 mi at the most economical speed [3][5]; fixed, as every game tank. |
| Armour | **Factory** (`ARMOUR, SEALED TANKS`) | | As built (above), as the P-40E's. *Alternative:* `EXTRA ARMOUR (1943)` (R, the armour added from 1943 for low-level work; unsourced weight), with the base plane then flying without its armour, which it had. |
| Bombs | `2 x 1000 LB BOMBS` | R | The two 1,000 lb bombs: tested in 1943, cleared in the Pilot's Notes (A.L.1, 14,000 lb overload, dives to 450 mph IAS) [5][6], used from spring 1944 [11][13]: 2 x 1,000 lb, blasts of 43 u and 86 damage. |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger ammo boxes: 140 to 210 rounds a gun. |
| Flaps | Factory | | Split flaps from the factory [4]. |

## The reference drawing

- **Traced from Kaboldy's three-view** (Wikimedia Commons, CC BY-SA 3.0 [21]) at the true 41 ft 7 in
  span, 50.13 source pixels a u; its length then comes out at 31 ft 10 in, Mason's early-aircraft
  length [6], so no stretching was needed. Its top and front views are drawn turned 90 deg (wings
  vertical) and were turned back in the mapping (`R/sources.txt`). The airpages three-view [22] agrees
  in span and cannon places (its length runs 1.5% long).
- **The 1942 aircraft's differences** from Kaboldy's late Typhoon:
  - **the car-door canopy**, traced from the airpages side view [22] (drawn tail-down: turned 10.1
    deg and scaled onto Kaboldy's by the spinner tip and the windscreen's foot; checked in green in
    `reference-over-sources.png`): the windscreen from y 4.79, the roof to z 2.53 at y 3.1, the rear
    panels sloping into the spine at y -0.26; ±0.80 u wide (the airpages front view: ±0.81);
  - **the bare cannon barrels** with their recoil-spring sleeves at the leading edge (airpages,
    IWM [15][16]), 0.3 u square as the Hurricane IIc's, tips at y 10.10 (2.2-2.3 u ahead of the
    leading edge);
  - the three-blade propeller's spinner maps onto Kaboldy's within 2 px, so it is kept.
- **Origin:** x 0 on the centreline, y 0 at mid-length (spinner tip +12.24, rudder -12.24), z 0 at
  about mid-fuselage (the thrust line +0.52; decking +1.80, belly -2.17, radiator bottom -2.67, fin
  top +4.05).
- **The block plan** (`reference.txt`, with each taper's end sections in its notes):
  - **Engine:** spinner (10.68-12.23), cowl (6.00-10.68, the firewall est. from the panel line), the
    exhaust strips, and **the chin radiator** (7.25-10.30, z -2.67 to -0.40, ±1.56 u): Engine, as it
    sits on the centreline under the engine (as the Ju 87D's oil-cooler scoop), not out under the
    wings where the Hurricane's radiator was made Fuselage.
  - **Fuselage:** the centre (0.20-6.00), the rear piece to -4.60, the wing-root fillets.
  - **Cockpit:** windscreen, hood (with the doors), rear panel, the pilot's head.
  - **Tail:** the cone to the rudder hinge (-10.67), fin in three steps, rudder and its cap,
    tailplane in two panels a side (flat, z 0.38-0.62, 9.46 u span).
  - **LeftWing, RightWing:** four panels a side (the flat centre section to 5.80, then 10.66, 14.60
    and the rounded tip), and each wing's two cannon and sleeves.
- **Gear up.** No aerial mast (stray pixels at sprite sizes, as the Hurricane's).

## Open questions

1. **Hit size:** 1.0 as every single-engined plane (recommended), or 1.1: by its area against the
   P-36A (31.98 x 24.47 u against 29 x 22 u) the rule gives 1.11, the biggest single-engined fighter
   yet (the Hurricane IIc's rule gave 1.09 and was kept at 1.0).
2. **The attack height:** 8,000 ft (recommended), 12,000, 11,000, 3,500 ft or low level?
3. **Top speed and climb:** 394 mph and 2,790 ft/min (A&AEE 1942, recommended), or the data sheet's
   405 mph (1944, +9 lb)? (The 3,840 ft/min combat-rating climb belongs to the engine upgrade.)
4. **The ceiling:** 32,200 ft (recommended), 33,000, 34,000 or 34,500 ft?
5. **The (est.) values:** stall 78 mph, full circle 21 s, endurance 2.4 h, the Hispano's 650 rpm.
6. **The canopy:** the 1942 car-door hood (recommended) or the 1944 bubble?
7. **The guns row:** the Tempest's Hispano Mk V (R, close variant; recommended), or no guns upgrade
   with the four cannon as Factory?
8. **The engine row:** the +9 lb combat rating (recommended) or the Sabre IIB with its four-blade
   propeller?
9. **The armour row:** Factory, as the P-40E's (recommended), or an extra-armour upgrade?
10. **Look (b) and its colours:** the 1943 set (recommended), the white nose, or invasion stripes;
    the yellow upper-wing stripe 18 in (Wikipedia) or 12 in (Pearson); and the yellow's value: the
    German RLM 04 {232, 172, 32} already in the game, or a UK yellow of its own (est. {224, 176,
    48}), since yellow marks on a UK plane may read as German ones from above.
11. **The spinner:** the game's red (as every plane) or the period Sky?
12. **For the main session:** `flight.md`'s "attacked low, in shallow dives" for the Typhoon (above).

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the July 1942 set, as JP853 and DN406 show it, in the RAF's dull colours: Type B on the
  upper wings (48 in, est., at x ±10.45, y 5.3), Type C under them (32 in), C1 on the fuselage
  (36 in, at y -0.7, its front edge at the root fillet's back), and the 1942 fin flash (24 by 24 in,
  red 11, white 2, blue 11, rear edge on the hinge at y -10.67, base z 1.14).
- **Spinner:** Sky {187, 201, 165}.

## Sources

1. [A&AEE: Typhoon IB R.7700 (Sabre II), climb and level speed performance, 3 November 1942, via WWII Aircraft Performance (archived)](http://web.archive.org/web/2023/http://www.wwiiaircraftperformance.org/typhoon/r7700.html)
2. [WWII Aircraft Performance: Typhoon IB Performance Data (archived)](http://web.archive.org/web/20231003075727/http://www.wwiiaircraftperformance.org/typhoon/typhoontest.html) (A&AEE on R.8762 at the combat rating, 31 July 1943; Hawker's test-flight summaries December 1941-December 1943; the production batches, from Mason, *The Hawker Typhoon and Tempest*)
3. [Air Ministry aircraft data sheet, Typhoon F.1(b), Sabre II, card 4, 27.6.44, via WWII Aircraft Performance (archived)](http://web.archive.org/web/2019id_/http://www.wwiiaircraftperformance.org/typhoon/typhoon-ads.jpg)
4. [AFDU Report No. 37, Tactical Trials - Typhoon I Aircraft (AIR 16/933), 1941, via WWII Aircraft Performance (archived)](http://web.archive.org/web/20240225205707id_/http://www.wwiiaircraftperformance.org/typhoon/Typhoon_AFDU_Tactical_Trials.pdf)
5. [Pilot's Notes for Typhoon Marks IA and IB, Sabre II or IIA engine, A.P. 1804A-P.N., 2nd edition (11/43), facsimile via Stephen Taylor](https://stephentaylorhistorian.files.wordpress.com/2020/04/typhoon-1a1b.pdf)
6. [Wikipedia: Hawker Typhoon](https://en.wikipedia.org/wiki/Hawker_Typhoon) (specifications from Mason, *Hawker Aircraft since 1920*, 1991; range from Thomas and Shores, *The Typhoon and Tempest Story*, 1988)
7. [HistoryOfWar: Hawker Typhoon](https://www.historyofwar.org/articles/weapons_hawker_typhoon.html)
8. [Aviation of World War II: Hawker Typhoon](https://airpages.ru/eng/uk/typhoon_1.shtml) (its table by Sabre version)
9. [Alfred Price, "The rocket-firing Typhoons in Normandy", *Air Power Review* vol. 8 no. 1 (RAF Centre for Air and Space Power Studies)](https://www.raf.mod.uk/what-we-do/centre-for-air-and-space-power-studies/aspr/apr-vol8-iss1-5-pdf/) (RAF Tactical Bulletin No 45, AIR 37/415; the 2TAF planning paper of 18.8.44)
10. [David Lesjak, "Typhoon Strikes", *World War II*, May 2006, via HistoryNet](https://historynet.com/typhoon-strikes/) (Harry Hardy, No. 440 Squadron RCAF)
11. [The Typhoon Project: S/L William Harry Pentland, No. 440 Squadron](https://www.thetyphoonproject.org/440/William%20Harry-Pentland.html) (his logbook and the squadron's records)
12. [Esprit de Corps: "The Tiffy & the Spit"](https://www.espritdecorps.ca/history-feature/the-tiffy-the-spit-both-allied-aircraft-made-their-mark-during-the-war-as-did-the-canadians-flying-them) (Hardy, Hilton and Spooner of Nos. 440 and 438 Squadrons)
13. [Bobby White, "The Hawker Typhoon: busting the myths" (a reprint)](https://vidan.org/the-hawker-typhoon-busting-the-myths/) (W/C Healy on the 1,000 lb bombs; the RP's error budget)
14. [Bob Pearson, "Painting Up a Storm: Marking Practices of the Hawker Typhoon, Part 1"](http://www.cbrnp.com/profiles/quarter2/typhoons-1.htm) (from Bowyer, *Fighting Colours*, and Scutts, *Typhoon/Tempest in Action*)
15. [IWM CH 11578 via Wikimedia Commons: Typhoon IB JP853 of No. 486 Squadron, 27 October 1943 (public domain)](https://commons.wikimedia.org/wiki/File:A_Hawker_Typhoon_Mk_IB_of_No._486_Squadron_RAF,_27_October_1943._CH11578.jpg)
16. [IWM CH 9824 via Wikimedia Commons: Typhoon IB DN406 of No. 609 Squadron, Manston, 14 May 1943 (public domain)](https://commons.wikimedia.org/wiki/File:Royal_Air_Force_1939-1945-_Fighter_Command_CH9824.jpg)
17. [RAF Museum: individual history, Hawker Typhoon IB MN235](https://www.rafmuseum.org.uk/documents/collections/74-A-27-Typhoon-MN235.pdf)
18. [Air of Authority: RAF camouflage and markings (AP 2656A, to AL8, October 1944)](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (day fighters: Dark Green and Ocean Grey over Medium Sea Grey, Sky spinner, the 18 in Sky band)
19. [Wikipedia: Invasion stripes](https://en.wikipedia.org/wiki/Invasion_stripes)
20. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404)
21. [Wikimedia Commons: Hawker Typhoon three-view, Kaboldy (CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Hawker_Typhoon.svg) (the trace source)
22. [Aviation of World War II: Typhoon IB three-view](https://airpages.ru/draw/typhoon_1b.gif) (licence unknown; measured, not copied)
23. [Aviation of World War II: Typhoon cutaway](https://airpages.ru/draw/typhoon_1b_.gif) (licence unknown; its key: armoured glass, armoured backrest)
24. [W3Schools: British Standard (BS 381C) colours](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
25. [Dinger's Aviation Pages: Spitfire markings and camouflage](https://www.dingeraviation.net/spitfire/spitmark.htm) (the Sky spinner from late 1940, the Sky band from early 1941)
26. [Papers Past: "Dreaded by enemy", *The Dominion*, 24 September 1943](https://paperspast.natlib.govt.nz/newspapers/DOM19430924.2.39) (not opened: seen only through a search summary)
