# Supermarine Spitfire F Mk IX (`spitfire9`)

Researched for #247 (`aircraft_roster.md`, phase 4: the fighters of 1943-45): the UK line's step 10,
after the Typhoon Ib, on the hangar's 1940-42 page (a 1942 plane). This is `wof-plane`'s first
dispatch: the specs and their sources, the proposed game values and upgrades, what changes from the
Spitfire Vb, the paint's two mark sets, the rocket fit (recorded only), and the open questions.
Nothing here is approved yet. Figures marked **(est.)** are estimates, with the method given.

It starts from the Spitfire Vb (`spitfire5b.md`): the IX was a Vc airframe with a two-stage Merlin,
so the Vb's traced outlines and block plan carry over aft of the firewall, and only what the IX
changes is new research.

The reference drawing (1.3 ft per u) is local only, in
`../WingsOfFreedom-references/spitfire9/reference.png`, with its sources listed beside it and
`reference-vs-trace.png`, the drawing with the sources laid over it.

## The owner's decisions so far (2026-12-05, #247)

- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): the Day Fighter
  Scheme, Ocean Grey and Dark Green over Medium Sea Grey (its look (c)), the game's red spinner. No
  ID marks and no theatre or unit marks; the marks described below are no longer built (their code
  is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint:** the period colours, and the owner picks at model time from three looks: **(a)** the
  UK's three red, white and blue rings round the rear fuselage, 1.2 u each, red in front; **(b)**
  the plane's own period ID marks; **(c)** plain. **No national insignia.**
- **Hit size (`size`) 1.0.** Factory flaps, as the Spitfire I.
- **Rockets are not built in this phase** (#260): the real fit is recorded below, no upgrade.
- **Ceiling:** the game's ceiling becomes 65,000 ft and each plane's climb fades out at its own
  service ceiling (#259); one figure is proposed below.
- **Dive brakes** only if it had them (it didn't). A 30 mm calibre only if a fit needs it (none does).
- **Upgrades:** a real fit (R) or field mod (F) for the guns, engine, fuel, armour and bombs rows,
  not repeating what the IX already has.

## Which Spitfire IX

| Standard | Engine and rating | Top speed | Best climb | Service ceiling | In service |
|---|---|---|---|---|---|
| **F IX, BF274 (recommended)** | **Merlin 61, +15 lb combat rating, Rotol four-blade, 0.477:1 gear** | **403 mph at 27,400 ft** (380.5 at 15,400) [1] | **3,860 ft/min at 12,600 ft** (combat); 3,200 at 13,500 (normal climb rating) [1] | **43,400 ft** (combat); 42,100 (normal) [1] | **July 1942**, No. 64 Sqn [3] |
| F IX re-rated, +18 lb | Merlin 61 or 63, +18 lb | 409 mph at 28,000 ft [2]; Merlin 63: 408 at 25,000 [1] | 3,230 ft/min at 20,000 ft [2] | 43,000 [2]; Merlin 63: 44,000 [1] | 1943 [4] |
| LF IX | Merlin 66, +18 lb | 404 mph at 21,000 ft; 384 at 10,500 [1] | 4,700 ft/min at 7,000 ft (BS543) [1]; 4,745 at 10,000 [5] | 42,500 [1][5] | March 1943 [4] |
| LF IX at +25 lb (1944) | Merlin 66, 150 grade fuel | 389 mph at 13,800 ft; 364 at 2,800 [1] | 5,080 ft/min (M.S. gear); 5,740 at sea level (Rolls-Royce) [1] | | 1944 [1] |
| HF IX | Merlin 70 | 416 mph at 27,500 ft [1]; 405 at 25,400 (7,320 lb) [4] | 4,530 ft/min at 11,900 ft (BS551) [1] | 45,000 [1] | spring 1944 [4] |

**Recommended: the F IX of 1942 as A&AEE tried BF274** (Merlin 61, report of 22 October 1942).
Why:
- **It is the 1942 plane** the roster puts at step 10 and on the 1940-42 page: the first IXs were Vc
  conversions, AFDU flew AB505 in April 1942, production began in June and No. 64 Sqn took it into
  action in July 1942, its first kill on 30 July [3][4]. The LF IX first flew operationally in March
  1943 [4], so it would move the plane to the 1943-45 page (the UK's pages would then hold 4 and 3).
- **One trial gives every figure:** speed at both supercharger gears, climb at both ratings, times to
  height and the service ceiling [1], as W3134 gave the Vb's.
- **The LF IX (Merlin 66), the most-built IX (over 4,000 [4]), becomes the engine upgrade** (R).
- **The F IX's guns are the C wing's two cannon and four Brownings** [2][6]; the E wing of 1944 is
  the guns upgrade (R).

## What changes from the Spitfire Vb

So the IX reads as a different plane from the step 8 Vb:

- **The longer nose: 13.5 in (0.86 u) longer in all** (31 ft 0.5 in [3] against 29 ft 11 in). The
  Merlin 61's two-stage supercharger made the engine bay 7 in longer [4], and the four-blade
  Rotol's spinner is longer and pointed [4]. In the drawing the cowling is 4.01 u (the Vb's 3.20)
  and the spinner 1.60 u, as the MK356 photographs show it; seen from above or the side, the nose
  ahead of the wing is a quarter longer than the Vb's.
- **Two equal radiators, one under each wing**, where the Vb has one radiator to starboard and a
  round oil cooler to port. The intercooler needed its own radiator, so the starboard housing held
  half the coolant radiator beside the intercooler radiator, and a new port housing held the other
  half beside a square oil cooler [4]. From below and from ahead the IX is symmetrical; the Vb isn't.
- **Six fishtail exhaust stacks a side** [4] in a row 2.37 u long (the Vb's three pairs, 1.6 u).
- **The four-blade propeller** [4] (10 ft 9 in): the game's models draw no blades, so only the
  spinner's shape shows it.
- **A shorter, wider carburettor intake** under the nose on early and mid IXs [4].
- **The C wing:** the cannon belt-fed with 120 rounds each (11 s of fire, the Vb's drums 5.5 s),
  shorter barrel fairings, a rubber stub on the empty outer cannon port, and on the first IXs the
  Vc's large blisters over the feed motors [4]. The inner Browning moved one bay outboard [4].
- **The engine:** +32 mph at height (403 against 371 mph), +19% best climb at the combat rating
  (3,860 against 3,250 ft/min; reaching 30,000 ft in 9.2 min against the Vb's 12.15), and a ceiling
  6,000 ft higher (43,400 against 37,500 ft) [1]. It is about 14% heavier (7,450 against 6,525 lb).
- **Not different:** the paint (the Day Fighter Scheme, below), the wing's shape and span, the tail
  (the IX of 1942 kept the rounded rudder; the pointed one came on mid and late IXs [4]).

## Specifications

| | Figure | Sources |
|---|---|---|
| Span | 36 ft 10 in (11.23 m), standard tips | [3][4][7]; clipped tips 32 ft 6 in (LF IXe) [5] |
| Length | 31 ft 0.5 in (9.46 m) | [3]; 31 ft 1 in (9.47 m) (LF IXe) [5]; 9.30 m (30 ft 6 in) [7]; Huber's profile and the MK356 side photograph, scaled on the Vb's fuselage, measure 30 ft 7-8 in (Open questions) |
| Height | 12 ft 8 in (3.86 m), tail down over the propeller tip | [5]; 3.85 m [7]; 8 ft 2 in level with the gear up (the Vb's, measured on the reference) |
| Wing area | 242.1 sq ft (22.5 m²) | [5] (the standard wing); 22.48 m² [7] |
| Wing | the "C" or universal wing: two or four 20 mm Hispanos, belt feed (120 rounds a gun), the inner Browning bay moved out between ribs 13 and 14, smaller blisters on later IXs, no upper-wing wheel bulges, the undercarriage raked 2 in forward | [4] |
| Weight | 7,450 lb (the F, LF and HF IX in one A&AEE report) | [1]; 7,500 lb, empty 5,610 lb [3]; 7,400 lb, empty 5,090 lb (LF IXe) [5]; 3,310 kg (7,297 lb) maximum, 2,640 kg empty [7] |
| Engine | one Rolls-Royce Merlin 61, V-12, two-stage two-speed supercharger with intercooler: 1,565 hp at 12,250 ft (M.S. gear, +15 lb), 1,390 hp at 25,900 ft (F.S. gear) | [5] (Price 1995); 1,560 hp [3]; 1,565 PS [7] |
| | Rotol R3/4F5/3 four-blade metal propeller, 10 ft 9 in, 0.477:1 reduction gear (BF274) | [1][4] |
| | Merlin 63: 1,710 hp at 8,500 ft; Merlin 66: 1,720 hp at 5,750 ft; Merlin 70: 1,710 hp at 11,000 ft | [1] |
| Fuel | 85 gal (Imp.): 48 upper and 37 lower; slipper tanks of 30, 45 or 90 gal; later a 50 gal cylinder on the bomb rack; late IXs added 41 + 34 gal in the rear fuselage | [4] |
| Top speed | **403 mph at 27,400 ft** (F.S. gear) and 380.5 mph at 15,400 ft (M.S.), +15 lb, BF274 without its 30 gal tank | [1] |
| | 380 mph at 15,000 ft, 405 at 28,000, 394 at 30,000 (+15 lb); 385, 409 and 394 at +18 lb | [2] |
| | 409 mph at 28,000 ft; 408 at 25,000 | [3] (text, table) |
| | 656 km/h (408 mph) | [7] |
| Climb | **3,860 ft/min at 12,600 ft** (M.S. gear) and 3,020 at 25,200 (F.S.) at the combat rating (+15 lb, 3,000 rpm); 20,000 ft in 5.6 min, 30,000 in 9.2, 40,000 in 16.6 (BF274) | [1] |
| | 3,200 ft/min at 13,500 ft and 2,540 at 25,900 at the normal climb rating; 20,000 ft in 6.5 min, 30,000 in 10.7, 40,000 in 20.2 (BF274) | [1] |
| | 2,950 ft/min at 20,000 ft (+15 lb), 3,230 (+18 lb), with the 0.477 gear; 2,540 and 2,750 with the 0.42 gear | [2] |
| | 4,000 ft/min (text), 4,100 ft/min (table) | [3] |
| Service ceiling | **43,400 ft at the combat rating; 42,100 ft at the normal climb rating** (100 ft/min, BF274) | [1] |
| | 43,000 ft with the 0.477 gear, 41,000 ft with the 0.42 gear ("max., no load") | [2] |
| | 43,000 ft | [3]; 13,000 m (42,650 ft) [7] |
| | Merlin 63: 44,000 ft; LF IX: 42,500 ft; HF IX: 45,000 ft (at 7,450 lb) | [1]; LF IXe 42,500 [5] |
| | AFDU on AB505 (April 1942): "will climb easily to 38,000 feet and when levelled off there can be made to climb in stages to above 40,000 feet" | [4] (Delve 2007) |
| | a stripped IX intercepted a Ju 86R at 43,000 ft over Southampton, 12 September 1942 | [3]; "over 40,000 ft" [4] |
| Stall | no IX figure found. The Spitfire Pilot's Notes give 73 mph clean and 64 mph with flaps and wheels down at about 6,250 lb: at 7,450 lb these are **80 and 70 mph (est.: × √(7,450 / 6,250))** | [8] |
| Turn | no turning trial found. AFDU: "Its manoeuvrability is as good as a Spitfire V up to 30,000 feet and above is very much better" | [4] (Delve 2007) |
| Endurance and range | 434 mi on the 85 gal at 220 mph; 980 mi with a 90 gal tank | [9] (Stoddart, from Morgan and Shacklady and A&AEE); 248 mi combat range (the same figure as every early mark) [5] |
| Guns | two 20 mm Hispano Mk II, 120 rounds each, and four .303 Brownings, 350 rounds each (1,400 rounds) | [5][4]; "2 x 20 mm. and 4 x .303" [2]; [7] |
| Rate of fire | Hispano 600 rounds a minute | [10]; 650-700 and 700-750 in different places [11] |
| | Browning .303: 1,150 rounds a minute | [12] |
| | .50 AN/M2 (the E wing's): about 800 rounds a minute | [13] |
| Gun places | inner cannon bay 5.22 u out (the Vb's cannon, traced on Marek's Vb); outer cannon bay about 5.6 u (the E wing's cannon, measured on the MK356 underside photograph); Brownings at the outer bay 9.92 u (NACA) and the moved inner bay, est. 8.3 u | [14][15][16] |
| Bombs | none as built (1942). BS428 was flown with one 500 lb bomb on an unfaired rack "designed and fitted by Fighter Command personnel" in March 1943 (22 mph slower). From June 1944 the 2nd TAF's IXs (Modification 1209) carried one 500 lb under the fuselage and a 250 lb under each wing | [1]; [4] (Shores and Thomas); [5]; [17] (photograph, June 1944) |
| Rockets | one RP-3 under each wing on some IXe and XVIe of No. 74 Sqn, early 1945 (below) | [4] (Price 1999) |
| Dive brakes | none | |
| Crew | pilot | |

## Colours: the Day Fighter Scheme, 1942-44, no national insignia

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

The same scheme as the Spitfire Vb's (`spitfire5b.md`, Colours), unchanged from August 1941 to
the end of 1944: AP 2656A to its amendment of October 1944 still orders it for every day fighter
[18].

| Where | Colour | Approx. sRGB | Sources |
|---|---|---|---|
| Upper surfaces and fuselage sides | Dark Green and Ocean Grey, the disruptive pattern | Dark Green {72, 72, 55}; Ocean Grey **{97, 106, 110}**, the bluer screen match the owner picked for the Vb and the Hurricane IIc (2026-12-05) | [18][19][20] |
| Undersides | Medium Sea Grey | {142, 155, 156} (BS 381C 637) | [18][19][20] |
| Spinner | Sky | {187, 201, 165} (BS 381C 210) | [18][19] |
| Band round the rear fuselage | Sky, 18 in wide, "immediately forward of the tail unit" | as the spinner | [18]; the photographs [21][22] |
| Outer wing leading edges | yellow strips | | [19] |
| Canopy, pilot | the game's `kGlass`, `kLeather` | | |

- **The same three colours as the Vb:** nothing in the sources argues for another Ocean Grey; the
  Huber profile [7] shows the same three over Medium Sea Grey.
- **Left off:** roundels, the fin flash, serials, squadron codes (the owner's rule).

### The three looks for the paint pictures

**(a) The UK's game ID mark:** three rings, red, white and blue, 1.2 u each, red in front, round the
rear fuselage in the Vb's place: the fuselage aft of the cockpit is the Vb's, so **y -3.23 to -6.83**
in this plane's frame (the Vb's -2.8 to -6.4, moved 0.43 u aft with everything else).

**(b) The IX's own period marks.** What it wore from its first day in 1942 to late 1944 [18][19]:

- **The Sky band:** 18 in (1.15 u), **y -7.03 to -8.18**, just ahead of the tailplane's root (-8.27),
  as BS456's and 611 Sqn's photographs show it [21][22]. In look (b) there are no rings, so it no
  longer reads as a fourth ring (the reason the Vb left it off).
- **The Sky spinner:** the period colour. The game's spinners are red (`kSpinnerColour`; the tests
  find the nose by it), and the Vb kept red (C8): recommended **red** again, unless the nose test may
  change.
- **The yellow strips on the outer leading edges:** about 4 in deep (0.3 u), from about the cannon to
  near the tip (est. x ±5.5 to ±13.2; no drawing gives the ends). Recommended **left off**, as on the
  Vb: under a pixel at the game's size, and yellow is Germany's ID colour in the game.
- **Recommended for (b): the Sky band alone** (and the red spinner).
- **(b2), the 1944 alternative: the D-Day stripes.** Ordered for the invasion on 4 June 1944: five
  alternating 18 in bands, white, black, white, black, white, round the rear fuselage and front to
  back round both wing surfaces; on the wings 6 in inboard of the roundels, on the fuselage 18 in
  forward of the tailplane's leading edge; removed from the upper surfaces a month later and gone by
  the end of 1944 [23]. On Spitfires the 7.5 ft set rarely fitted as ordered: most had the aft white
  band partly over the Sky band [24] (a forum, secondary). Proposed places: **fuselage y -8.18
  forward to -2.41** (the aft white over the band); **wings x ±1.45 to ±7.22** (est.: 6 in inboard
  of where the roundels were, which aren't drawn), each band 1.155 u. Not recommended for this plane:
  it is the 1942 IX, and the stripes belong to the 1944 fighter-bombers (the E wing and bombs
  upgrades' period).

**(c) Plain:** the camouflage alone.

## Game values (proposed)

A new plane: the game has no values yet. Scaled with `planes.md`'s factors (0.641 u/s per mph,
turn × 4.44, climb 0.00636 u/s per ft/min, 266.67 s of tank per hour). The Spitfire Vb's approved
values beside it.

| `PlaneType` field | Proposed | In the game (scaled) | Spitfire Vb | From |
|---|---|---|---|---|
| `id`, `name` | `spitfire9`, "Supermarine Spitfire IX" | | | #247 |
| `nation`, `role` | UK, Fighter | | | |
| `year` | **1942** | the 1940-42 page | 1941 | production June, No. 64 Sqn July 1942 [3][4] |
| `top_mph` | **403** | 258 u/s; dive limit 413 u/s | 371 (238 u/s) | BF274 at 27,400 ft, +15 lb [1] |
| `climb_fpm` | **3,860** | 24.5 u/s | 3,250 (20.7 u/s) | BF274's best at the combat rating (+15 lb, 3,000 rpm), the Merlin 61's all-out rating as the game flies at full throttle; at the normal climb rating, the basis of W3134's 3,250, it is 3,200 (20.4 u/s) (Open questions) [1] |
| `stall_mph` | **70 (est.)** | 44.9 u/s | 65 | the Pilot's Notes' 64 mph flaps and wheels down at 6,250 lb [8], scaled to 7,450 lb [1]; factory flaps counted (80 clean, est.) |
| `turn_s` | **17 (est.)** | 94°/s | 17 (est.) | No trial. AFDU: as manoeuvrable as a Spitfire V up to 30,000 ft [4], so the Vb's 17 s: 14% heavier (wing loading 30.8 against 27.0 lb/sq ft), with 6% more power at medium height and far more above 20,000 ft |
| `endurance_h` | **1.6 (est.)** | 427 s tank | 1.5 (est.) | 434 mi on the 85 gal [9] at the Vb's basis of about 270 mph (the Mk I's 395 mi on the same fuel gave 1.5 h); at the source's 220 mph it would be 2.0 h |
| `ceiling_ft` | **43,400** | | 0 (37,500 real) | below |
| `pitch_rate_deg_s` | 60 | | 60 | as the other fighters |
| `engines` | 1 | | 1 | |
| `guns`, `gun_count` | see below, 4 | 250 damage a second | 250 | |
| `bomb_lb`, `bombs` | 0, 0 | | 0, 0 | none as built [1][4] |
| `engine_hp`, `wing_hp`, `fuselage_hp`, `tail_hp` | 40, 40, 60, 30 | | the same | as the other fighters (`planes.md`, Damage) |
| `size` | **1.0** | | 1.0 | the owner, 2026-12-05 |
| `dive_brake_mph` | 0 | | 0 | it had none |
| `model` | a new `ModelId` (dispatch 2) | | `Spitfire5b` | |
| flaps | factory (`factory_flaps`) | **Factory** | factory | split flaps, as the Mk I and Vb |

**The ceiling: 43,400 ft.** BF274's service ceiling (the height where the climb falls to 100 ft/min,
not the absolute ceiling) at the combat rating, the same trial and rating as the proposed climb and
speed: the F IX with the Merlin 61, the standard 0.477:1 gear and Rotol four-blade propeller,
without its 30 gal tank (the excerpt gives no weight; IXs weighed about 7,450 lb [1]). The climb
fades from 80% of it, 34,700 ft (#259). The alternatives: **42,100 ft**, the same trial at the normal
climb rating, if the climb is 3,200 (the pair the Vb's W3134 figures match); **43,000 ft**, the Air
Ministry's round figure for the same standard [2][3]. The LF IX's 42,500 and the HF IX's 45,000 [1]
belong to the other engines.

**The guns, as four entries** (the owner's rule: at most four; more guns become entries standing for
several, at their combined rate and rounds):

| Entry | `calibre` | `rpm` | `rounds` | `side_u` | `barrels` | Stands for |
|---|---|---|---|---|---|---|
| 0 | `Cannon20` | 650 (est.) | 120 | -5.2 | 1 | the port Hispano, belt-fed |
| 1 | `Cannon20` | 650 (est.) | 120 | 5.2 | 1 | the starboard Hispano |
| 2 | `Rifle` | 2,300 | 700 | -9.1 (est.) | 2 | the port wing's two Brownings, 350 rounds each |
| 3 | `Rifle` | 2,300 | 700 | 9.1 (est.) | 2 | the starboard wing's two |

- **The cannon's rate:** 650 (est.), as the Vb and the Spitfire I's MK IB upgrade; the sources give
  600 [10] to 750 [11]. The hangar reads "2 x 20mm, 4 x .303", as the Vb's.
- **The places:** the cannon in the C wing's inner bay, the Vb's traced ±5.2 u. The Brownings: the
  outer at the A and B wings' 9.92 u, the inner moved one bay outboard [4], est. 8.3 u, so the pair's
  middle **±9.1 u (est.)**; the Vb's ±8.7 is the alternative if the C wing's move isn't wanted.
- **How fast it kills:** the same 250 damage a second as the Vb (173 from the cannon, 77 from the
  Brownings), but the cannon fire for 11.1 s against the Vb's 5.5 s; the Brownings 18.3 s.
- **Where it sits:** the fastest plane of the UK line so far (the Vb 371 mph) and the best climber of
  every line built (the Bf 109F-4's 3,650 ft/min was the best).

## Upgrades (proposed)

The guns, engine, fuel, armour and bombs rows; the sight, fire suppression and ammunition rows are
the generic ones, and the flaps row shows **Factory**.

| Row | Name | R, F or Factory | Source or reasoning |
|---|---|---|---|
| Guns | 20 MM + .50 (E WING) | R | The E wing, from March 1944 standard on the 2nd TAF's IXs: the cannon moved to the outer bay and a .50 Browning with 250 rounds in the inner, the .303s gone [4][17]. Fitted: entries 0-1 `Cannon20`, 650 (est.), 120 rounds, ±5.6 u (the MK356 photograph); entries 2-3 `Heavy`, 800 rounds/min [13], 250 rounds, ±5.2 u, `barrels = 1`. In the game's numbers it is a trade, as it was a trade in life: 240 damage a second against 250, but the .50s reach 19% farther (380 u/s for 0.9 s against 360 for 0.8 s) from 5.2 u instead of 9.1, so the fire groups tighter; the .303s were dropped as too light and too far out to harmonise [4]. The hangar would read "2 x 20mm, 2 x .50". |
| Engine | MERLIN 66 (LF IX) | R | The LF IX's Merlin 66 (+18 lb, Bendix-Stromberg carburettor), from March 1943, over 4,000 built [4]: BS543 climbed at 4,700 ft/min against BF274's 3,860 (+22%) and flew 384 mph at 10,800 ft and 407 at 22,000 (+1% at height) [1]. The game's engine row adds 10% speed and 13% climb at every height. |
| Fuel | 45 GAL SLIPPER TANK | R | Slipper tanks of 30, 45 or 90 gal under the centre section [4]. 85 + 45 gal is 53% more against the game's 45% (30 gal 35%: BF274 was tried with one [1]; 90 gal 106%). Tanks can't be dropped in the game. |
| Armour | UNDER-SEAT ARMOUR (VC) | **Factory** | The IX was a Vc airframe, so it came with the Vc's armour under the seat and over the ammunition boxes [4] (Morgan and Shacklady), which the Vb buys as this same upgrade, on top of the 1940 head and back plates, the plate over the glycol tank and the armoured windscreen [16]. Shown as Factory, as the P-40E's armour: the wound effect from the start. The lower fuel tank's self-sealing cover [16] is on the Vb too and not counted there, so no leak effect is proposed (Open questions). |
| Bombs | 500 LB + 2 x 250 LB | R | Modification 1209, flown from June 1944 by the 2nd TAF: one 500 lb under the fuselage and a 250 lb under each wing [4][5], as Page's IXE carried it in Normandy [17]. The game's bomb row holds one weight a plane (`bomb_lb`, `bombs`), so this needs a second weight (a code question for the main session); without it, **1 x 500 LB BELLY BOMB** (R: BS428's 1943 trial [1]), the Vb's. |
| Flaps | WING FLAPS | Factory | Split flaps, as the Mk I and Vb; counted in the 70 mph stall (est.). |

The names are 17-22 characters, within the 24 allowed.

**Considered and not proposed:**
- **Four cannon** (the C wing's other fit, 120 rounds each: 347 damage a second for 11.1 s): the Vb's
  guns upgrade already, and rare on IXs.
- **The HF IX's Merlin 70:** 416 mph at 27,500 ft and a 45,000 ft ceiling, 4,530 ft/min [1]: its gain
  is high up and in the ceiling, which the engine row doesn't change.
- **+25 lb boost** on the Merlin 66 (150 grade fuel, 1944): +950 ft/min and +30 mph below full
  throttle height, nothing above 20,000 ft [1]. A step beyond the LF IX; it could replace it as the
  engine row's name (`MERLIN 66, +25 LB BOOST`).
- **The +18 lb re-rating of the Merlin 61/63** (1943): +4 mph and +9% climb at 20,000 ft [2], milder
  than the row's effect.
- **Clipped wings** (32 ft 6 in [5]): they change the model's span, and no upgrade row changes the
  model.
- **The rear fuselage tanks** of late IXs (41 + 34 gal, 88% more): they made the plane unstable, with
  only gentle manoeuvres allowed [4].

## Rockets (recorded only, #260)

- **No. 74 Squadron, early 1945:** some of its Spitfire IXe and XVIe carried a single RP-3 (the 60 lb
  rocket) under each wing, "believed to be the only RAF Spitfire unit to use rockets operationally"
  [4] (Price 1999, p. 158).
- **Disputed:** a reader of Shores and Thomas's four-volume history of the 2nd TAF found no account of
  rockets used on Mk IXs [25] (a forum, secondary).
- Two rockets, 1945, one squadron: no rocket upgrade is proposed, per the owner's decision.

## The model (for dispatch 2)

The block plan is in the reference drawing, every block with its Part, in all three views. It is the
Spitfire Vb's plan (`spitfire5b.md`, The model as built) with:

- **The frame:** y 0 at the middle of the IX's 23.88 u, so every block aft of the firewall is the Vb's
  with **y - 0.43**; x and z unchanged (thrust line z +0.58).
- **The nose:** the firewall at 6.33; the cowling 6.33 to 10.34 (the Vb's cross-section, stretched);
  the chin to 9.89; the spinner 10.34 to 11.94, an ogive to a point at z 0.58 (the drawing's outline);
  six exhaust stacks as one block a side, y 7.19..9.56, x ±1.01..1.21, z 0.70..1.05.
- **The radiators:** two equal housings, `RightWing` and `LeftWing`, x ±1.40..3.20, y 1.05..3.90,
  z -2.47..-1.40 (width est.); the Vb's round oil cooler goes.
- **The intake:** x ±0.45, y 4.57..6.17, z -2.08..-1.62 (est.).
- **The C wing:** the cannon barrel y 6.26..8.06 (1.8 u ahead of the edge) at ±5.12..5.32, its sleeve
  y 6.26..6.54; a stub on the outer port, x ±5.58..5.74, y 6.22..6.46, z -1.12..-0.92; the Vc's large
  blisters, x ±5.15..5.95, y 1.57..3.53, z -0.45..-0.20 (est., paint-sized).
- **The paint:** the Vb's block for block, with the look the owner picks (a, b or c above).
- **Size:** 28.3 u across, 23.9 u long, about 6.3 u from the radiators to the fin top; likely one
  sprite cell, as the Vb (to check).

## Open questions

1. **The standard:** the F IX of 1942 (recommended), or the LF IX of 1943 (the most built; it moves the
   plane to the 1943-45 page and takes the engine row's place)?
2. **The climb and ceiling pair:** 3,860 ft/min and 43,400 ft at the combat rating (recommended: the
   game flies at full throttle, and at the normal rating the IX would climb 50 ft/min slower than the
   Vb though it reached 30,000 ft 1.5 min sooner), or 3,200 and 42,100 at the normal climb rating, the
   basis of the Vb's W3134 figures?
3. **The length:** the drawing follows the official 31 ft 0.5 in [3]; the Huber profile [7] (whose
   caption says 9.30 m) and the MK356 side photograph, scaled on the Vb's fuselage, make it 30 ft 7-8
   in, with a shorter cowling. Keep the official length (recommended, as every drawing follows its
   official dimensions)?
4. **The armour row as Factory** (recommended), and should it bring the leak effect too? Today
   `factory_armour()` halves leaks for every plane in it (the P-40E's sealed tanks); the IX's lower
   tank only was self-sealing, as the Vb's, which isn't counted.
5. **The bombs row:** the real 1944 fit of 500 lb + 2 x 250 lb needs a second bomb weight in the data;
   or one 500 lb as the Vb's?
6. **The guns row:** the E wing (recommended, real, a trade of 4% damage a second for reach and a
   tighter group), or four cannon (the Vb's upgrade again, a clear gain)?
7. **The Brownings' place:** ±9.1 u (est., the C wing's moved inner bay) or the Vb's ±8.7?
8. **Look (b):** the Sky band alone (recommended), with the red spinner (C8) or the Sky one; the
   yellow leading edges left off; or the D-Day stripes (b2) instead?
9. **The engine row:** the LF IX's Merlin 66 (recommended), the Merlin 66 at +25 lb, or the HF IX's
   Merlin 70?
10. **The (est.) values:** stall 70 mph, turn 17 s, endurance 1.6 h (2.0 h at the source's 220 mph);
    the radiators' width and the intake's size; the blisters.
11. **The sources:** spitfireperformance.com and the Internet Archive couldn't be read on 2026-12-05;
    the A&AEE figures come from a faithful-looking transcription of them [1]. Worth checking against
    the original pages when they can be fetched.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the July 1942 set, in the RAF's dull colours: Type B on the upper wings (56 in, at x ±9.4,
  y 3.5), Type C under them (32 in), C1 on the fuselage (36 in, at y -2.55), and the 1942 fin flash
  (rear edge on the hinge at y -10.73, base z 1.35).
- **Spinner:** Sky {187, 201, 165}.

## Sources

1. [M. Nealon, "Spitfire Prop Speed" (Eastern Oklahoma State College)](https://www.mnealon.eosc.edu/SpitfirePropSpeed.htm), transcribing from spitfireperformance.com: A&AEE, Spitfire F IX BF274 (Merlin 61), climb and level speed, 22 October 1942; BS428 with a 500 lb bomb, 17 March 1943; BS543 (Merlin 66) and BS551 (Merlin 70), 4 March 1943, with the F, LF and HF IX data table; EN524 and BS310 (Merlin 70); JL165 at +25 lb, 1 February 1944, and Rolls-Royce's +25 lb figures, 8 October 1943; MA648, 31 March 1944
2. [The same page](https://www.mnealon.eosc.edu/SpitfirePropSpeed.htm): Air Ministry A.I.2.(g), "Spitfire IX v. German Fighters", 20 March 1943
3. [HistoryOfWar (J. Rickard): Supermarine Spitfire Mk IX](https://www.historyofwar.org/articles/weapons_spitfire_mkIX.html)
4. [Wikipedia: Supermarine Spitfire (late Merlin-powered variants)](https://en.wikipedia.org/wiki/Supermarine_Spitfire_(late_Merlin-powered_variants)) (the C and E wings, the Mk IX; Barbic 1996, Price 1995 and 1999, Morgan and Shacklady 2000, Matusiak 2007, Delve 2007, Shores and Thomas 2008, Air Ministry 1946)
5. [Wikipedia: Supermarine Spitfire variants: specifications, performance and armament](https://en.wikipedia.org/wiki/Supermarine_Spitfire_variants:_specifications,_performance_and_armament) (the LF IXe column from Morgan and Shacklady; the Merlin 61's ratings from Price 1995)
6. [Wikipedia: Supermarine Spitfire (late Merlin-powered variants), Mk IX](https://en.wikipedia.org/wiki/Supermarine_Spitfire_(late_Merlin-powered_variants)#Mk_IX_(type_361))
7. [B. Huber: Supermarine Spitfire Mk IX profile, EN398 (CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Spitfire_MKIX.jpg), with its data box
8. [RAF Jever: Spitfire Pilot's Notes, stalling speeds](https://www.rafjever.org/spitfirepic047.htm)
9. [P. Stoddart, "Spitfire to Berlin?", Hush-Kit, 14 November 2018](https://hushkit.net/2018/11/14/spitfire-to-berlin-making-supermarines-finest-an-escort-fighter/) (from Morgan and Shacklady, Quill and A&AEE reports)
10. [Anthony G. Williams: WW2 fighter armament effectiveness](https://web.archive.org/web/2017/http://quarryhs.co.uk/WW2guneffect.htm)
11. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404)
12. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the British .303 Mk II)
13. [Wikipedia: M2 Browning](https://en.wikipedia.org/wiki/M2_Browning) (the AN/M2: about 800 rounds a minute)
14. [Marek Cel: Supermarine Spitfire Mk Vb three-view (CC0)](https://commons.wikimedia.org/wiki/File:Supermarine_Spitfire_Mk_Vb_3-view.svg) (the traced outlines aft of the firewall)
15. [NACA WR L-334: flying qualities of a Spitfire VA (1942)](https://ntrs.nasa.gov/citations/19930092582) (the front view; the A wing's gun places)
16. [Wikipedia: Supermarine Spitfire (early Merlin-powered variants)](https://en.wikipedia.org/wiki/Supermarine_Spitfire_(early_Merlin-powered_variants)) (the 1940 armour, the lower tank's covering)
17. [RAF photograph: Wg Cdr A. G. Page's Spitfire IXE at Longues, June 1944 (IWM; public domain)](https://commons.wikimedia.org/wiki/File:GeoffreyPageSpitfire.jpg) (500 lb and 2 x 250 lb, the E wing, D-Day stripes)
18. [Air of Authority: Development of squadron markings and codes 1939-1945](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (AP 2656A's camouflage chapter to AL8, October 1944: day fighters)
19. [Dinger's Aviation Pages: Spitfire markings and camouflage](https://www.dingeraviation.net/spitfire/spitmark.htm)
20. [W3Schools: British Standard (BS 381) colours](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
21. [RAF photograph: Spitfire IX BS456, No. 306 Sqn, Northolt (public domain)](https://commons.wikimedia.org/wiki/File:SpiIX306.jpg)
22. [RAF photograph: Spitfire IXs of No. 611 Sqn, late 1942 (public domain)](https://commons.wikimedia.org/wiki/File:SpitIX611b.jpg)
23. [Wikipedia: Invasion stripes](https://en.wikipedia.org/wiki/Invasion_stripes)
24. [Key Aero forum: D-Day markings](https://www.key.aero/forum/historic-aviation/131639-d-day-markings) (Spitfires' stripes against the Sky band; a forum)
25. [IL-2 Sturmovik forum: Spitfire IXe and rocket projectiles](https://forum.il2sturmovik.com/topic/37009-spitfire-ixe-and-rocket-projectiles) (a forum)
26. Photographs for the drawing (local only, listed in the reference folder's `sources.txt`): [MK356 at RIAT 2010, side (CC BY-SA 2.0)](https://commons.wikimedia.org/wiki/File:Spitfire_MK356_at_RIAT_Fairford_2010_Flickr_4823647106.jpg), [MK356 from below, RIAT 2019 (CC BY-SA 2.0)](https://commons.wikimedia.org/wiki/File:Spitfire_Belly_Fairing_(48712711406).jpg), [HistoryOfWar's IX recognition silhouettes](https://www.historyofwar.org/Pictures/pictures_spitfire_IX_plan.html)
