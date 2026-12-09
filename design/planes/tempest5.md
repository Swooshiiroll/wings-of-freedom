# Hawker Tempest Mk V (`tempest5`)

Researched by `wof-plane`, dispatch 1, 2026-12-05, for #247 (`aircraft_roster.md`, phase 4: the UK
line's **step 12, the last**, after the Mosquito FB.VI, on the hangar's 1943-45 page). A fighter, not
an attack plane. Nothing here is approved yet: every figure is the owner's to decide. Numbers marked
**(est.)** are estimates, with the method given. Bracketed numbers are the sources at the end.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/tempest5/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 17` (so dispatch 2
uses `--views-scale 20 --views-half 17`). Beside it, `check-source.png` lays the traced 3-view
(magenta) over the reference.

## Approved (2026-12-07, #247)

The owner approved every Proposed figure below and the reference drawing, with these picks:

- **V1:** the Series 1 of spring and summer 1944, with the long Hispano Mk II barrels.
- **Performance:** 432 mph, climb 4,380 ft/min, stall 75 mph, full circle 21 s, endurance 2.2 h.
- **H4:** the ceiling 34,000 ft.
- **Guns:** 4 × 20 mm, 150 rounds a gun inner and 140 outer; `side_u` ±6.3 and ±7.0.
- **X1:** `size` 1.0. No bombs as built. Year 1944.
- **Armour:** **none from the factory** (the owner's rule: every plane buys its armour), so the
  Armour row below is not Factory; its fit comes with the new fitting system (#280).
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): the Day Fighter
  Scheme, Ocean Grey and Dark Green over Medium Sea Grey (its look (c)), the game's red spinner. No
  ID marks and no theatre or unit marks; the marks described below are no longer built (their code
  is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint: look b2** (picked from the paint pictures): the June-August 1944 set, the Sky band, the
  invasion stripes round the rear fuselage and the wings, **and the yellow outer leading edges**,
  in the game's white, its black {30, 30, 30} and the Typhoon's UK yellow {224, 176, 48}; the
  game's red spinner, not the period's Sky; no national insignia (`planes.md`, the Tempest V).

## The owner's decisions so far (2026-12-05, #247)

- **Paint:** period colours, and the owner picks at model time from three looks: **(a)** the UK's
  1940-42 ID mark in the game (three red, white and blue rings round the rear fuselage, 1.2 u each,
  red in front); **(b)** the real ID marks this plane wore in its own period; **(c)** plain. **No
  national insignia** (no roundels, fin flash, serials or codes).
- **Rockets are not built in this phase** (#260): its real rocket fit is recorded below, and no rocket
  upgrade is proposed.
- **Ceiling:** the game's goes to 65,000 ft and each plane's climb fades to nothing at its own service
  ceiling (#259): one figure is proposed below.
- **Hit size 1.0.** Dive brakes only if it had them (it had none). A 30 mm calibre only if a fit needs
  it (none does).
- **A real fit (R) or field mod (F)** for the guns, engine, fuel, armour and bombs rows.

## Which Tempest V

**Recommended: the Series 1 of spring and summer 1944**, as A&AEE measured JN731 and AFDU tried JN737
[3][7]: a **Napier Sabre IIA** (+9 lb combat boost, 3,700 rpm, 100 octane [3][8]), **four long-barrel
20 mm Hispano Mk II** standing out of the leading edges in fairings [1][2][3], 132 gallons (no nose
tank fitted yet [7]), no provision for drop tanks, bombs or rockets [7], factory armour and
self-sealing tanks [7]. This is the Tempest of No. 3 and No. 486 Squadrons at Newchurch, of D-Day and
of the V-1 battle (Series 1 were "the Tempests equipping the Newchurch Wing" [2]); 100 were built
(JN729-JN877), delivered December 1943 to May 1944 [2].

- **Why Series 1, not Series 2:** the game's upgrade rows then come from real Tempest V changes: the
  Series 2's short **Hispano Mk V** cannon (guns), the later batches' **Sabre IIB at +11 lb**
  (engine), the Series 2's **45 gallon drop tanks** (fuel), the April 1944 clearance for **bombs**. A
  Series 2 as the base plane would already have most of them, leaving the guns row with no real fit
  (only the 47 mm Vickers P trial on SN354 after the war [9], which would need a new calibre).
- **The cost:** the Series 1's barrels stand out of the wing as the Typhoon Ib's do. The Tempest still
  reads as a different plane from the Typhoon by its thin elliptical wing, longer nose, bubble canopy,
  four-blade propeller, bigger tailplane and dorsal fin (below). With a Series 2 the barrels would be
  stubs flush with the leading edge [1][9] (NV696's photo [19] shows none).
- **Year 1944** (`PlaneType::year`): deliveries to No. 486 Squadron began in January 1944, No. 3
  Squadron was fully equipped by March and operational in April [2]; Wikipedia gives January 1944 [1].
  The hangar's 1943-45 page either way.

### The engine

- **Sabre IIA** on the first batch (JN) and the second (EJ, Series 2) [2]; "the Sabre IIA series
  engine, which had the distinctive chin radiator" [1]. 2,180 bhp at sea level in M gear, 1,830 bhp at
  11,500 ft in S gear, at 3,700 rpm and +9 lb (data sheet [4]); 2,235 hp [20].
- **Sabre IIB** on the third and fourth batches (NV from September 1944, SN from January 1945) [2]:
  cleared for +11 lb and 3,850 rpm for 5 minutes, 2,420 bhp at sea level; Sabre IIAs with the
  strengthened reduction gear were converted to IIB by Mods 433 and 435 [2] (No. 419 RSU's list of
  conversions, January 1945 [2]). Later +13 lb was approved [2]. "Mainly used in Hawker Tempest V"
  [20]. Wikipedia says "from the EJ-series onward... Sabre IIB and IIC" [1], against [2]'s batch list.
- **Sabre IIC:** 2,065 hp, "similar to Mk VII" [20]; no source ties it to a Tempest V batch. Not used.
- **150 grade fuel:** the Newchurch Wing's V-1 chasers ran on it in summer 1944: RAE measured JN763 at
  393 mph at sea level on +10.5 lb, and estimated 398 at +11 lb [2]; a period table gives 372 against
  386 mph at sea level for +9 and +11 lb [6].

## What changed from the Typhoon Ib

The Typhoon Ib is step 9 of the same line. So the two read as different planes:

| | Typhoon Ib (1942) | Tempest V (proposed) |
|---|---|---|
| **Wing** | thick: 19.5% at the root to 12% at the tip, 41 ft 7 in span, 279 sq ft [21] | **thin, semi-elliptical**: 14.5% to 10%, the deepest point moved back to 37.5% of the chord, 41 ft 0 in span (first drawn at 43 ft, then clipped), 302 sq ft [1][2] |
| **Nose** | the Sabre straight ahead of the cockpit; 31 ft 11.5 in long [21] | a **21 in bay with a 76 gallon tank** between the engine and the cockpit [1]: the engine "moved forward approximately 21 inches" [2]; **33 ft 8 in** long [1][11] |
| **Radiator** | the chin radiator under the engine | **still the chin radiator** [1] (the Tempest I and II had others), but it moved forward with the engine, so it sits about 21 in further ahead of the wing and the cockpit. The dispatch's "radiator moved" is true only in that sense |
| **Tail** | the early small tailplane (the Tempest's came to Typhoons from early 1944 [21]) | **larger tail surfaces** [2][7]: tailplane 13 ft 9 in, 44.5 sq ft [11]; a fin that "almost doubled the vertical tail surface area" [1], with the **long curved dorsal fillet** running forward along the spine (traced: from y -6.0 to the fin) |
| **Canopy** | the framed "car door" cockpit (the bubble from November 1943 production [21]) | the **sliding bubble ("tear drop") hood** from the start [1][7] |
| **Propeller** | three blades (four from early 1944 [21]) | **four blades**, de Havilland, 14 ft [1][3] |
| **Undercarriage** | | longer legs, wider track [1] (gear up in the game) |
| **Speed** | | 15-20 mph faster at all heights [7]; 372 against 350 mph at sea level on +9 lb [6] |

## Specifications

| Figure | Value | Sources |
|---|---|---|
| Span | **41 ft 0 in** (12.50 m) [1][11]; 12.49 m [13]; the data sheet's **43 ft** [4] is the unclipped first wing [1]. The traced 3-view measures 40.8-40.9 ft | [1][4][11][13] |
| Length | **33 ft 8 in** (10.26 m) [1][11][13]; 33.5 ft [4] | [1][4][11][13] |
| Height | 14 ft 10 in, tail in rigging position with a blade vertical [1] ("tail up" [11]); 14 ft tail down [4]. **In flight, gear up, fin top to radiator: 7.54 u = 9 ft 10 in** (traced) | [1][4][11] |
| Wing area | **302 sq ft** gross [1][11]; 28.06 m² [13]; 306 sq ft with the 43 ft wing [4]. Aspect ratio 5.56 [11] | [1][4][11][13] |
| Engine | **Napier Sabre IIA**, 2,180 bhp (M gear, sea level), 1,830 bhp (S gear, 11,500 ft), 3,700 rpm, +9 lb [4]. Sabre IIB 2,420 bhp at +11 lb [2] (its upgrade) | [2][4][20] |
| Propeller | de Havilland Hydromatic, four metal blades, 14 ft [1][3] | [1][3] |
| Weights | take-off 11,400 lb, "the normal fighter load" (A&AEE [3]; AFDU's operational weight 11,400 [7]); data sheet maximum 11,510, mean 10,700, light 9,885, tare 9,010 [4]; about 11,500 [11] | [3][4][7][11] |
| Top speed | **sources disagree:** **432 mph at 18,400 ft** (A&AEE, JN731, Sabre IIA at +8.7 lb; 432 at 18,000 ft corrected to the full +9 lb) [3]; 427 mph at 18,500 ft (data sheet, mean weight) [4]; 436 mph at 18,400 ft (Hawker, JN798 with Mk V cannon) [2]; 435 mph at 19,000 ft (Sabre IIB) [2]; 435 at 17,000 ft [1]; 700 km/h at 5,180 m [13] | [1][2][3][4][13] |
| Low down | 376 mph at sea level (378 at the full +9 lb), 411 at 6,600 ft in M gear [3]; 372 at sea level on +9 lb, **386 on +11 lb** [6]; 393-398 on 150 grade at +10.5-11 lb (RAE, JN763) [2] | [2][3][6] |
| Climb | **sources disagree:** **4,380 ft/min at sea level** at combat rating, 3,815 at normal rating (A&AEE, 11,480 lb) [3]; 4,700 ft/min [1] (the Mk V specification, with a Sabre IIB); 15,000 ft in 5 min at maximum weight (data sheet) [4]; 20,000 ft in 6.55 min [3], in 6 min at combat power [1] | [1][3][4] |
| Service ceiling | **34,000 ft** (A&AEE, JN731, Sabre IIA, take-off weight 11,480 lb, combat rating; absolute estimated 35,600 ft) [3]; **35,000 ft** at maximum weight and **36,000 ft** at mean weight (data sheet, Sabre IIA) [4]; **36,500 ft** [1]; 11,250 m (36,900 ft) [13]; "operational ceiling about 30,000 ft" (AFDU) [7] | [1][3][4][7][13] |
| Stall | **85 mph IAS flaps and undercarriage up, 75 mph IAS down, at 11,500 lb** (pilot's notes) [8]; "no warning of the stall, at which the left wing drops sharply" [8] | [8] |
| Landing | 840 yd over 50 ft at light weight; take-off 600 yd over 50 ft [4]; flaps limit 160 mph [8] | [4][8] |
| Fuel | 76 gal main tank, 2 x 28 gal inter-spar, a 30 gal nose tank in the port wing root "if fitted": 162 gal [8]; **132 gal without the nose tank** ("at present there is no nose tank fitted", AFDU early 1944) [7]; 160 gal [5]; 2 x 45 gal drop tanks [8] (Series 2 [2][9]) | [2][5][7][8][9] |
| Range | 593 mi with 160 gal on a sortie of take-off, climb, 5 min combat, 15 min fast cruise and the rest at the economical 220 mph and 45 gal/h (474 less 20%); 1,011 mi with the drop tanks [5]; 740 mi, 1,530 with drop tanks [9]; 1,190 km [13]; combat range 420 mi [1]. Most economical cruise 246 mph at 15,000 ft [4] | [1][4][5][9][13] |
| Endurance | **2.2 h (est.)** with 132 gal: [5]'s first 55 gal (27 minutes: take-off, climb, 5 min combat, 15 min fast cruise), the other 77 at 45 gal/h (1 h 43 min). 2.8 h with 160-162 gal ([5]'s 2 h 47 min). Standing V-1 patrols of 4.5 h with drop tanks [1] | [1][5][7] |
| Guns | **four 20 mm Hispano Mk II**, two in each wing, belt-fed, long barrels standing out of the leading edge in fairings [1][3][9] (Series 1); **150 rounds a gun inner, 140 outer** ("operational load", AFDU, JN737) [7]; 150 a gun (data sheet) [4]; 200 a gun [1][9] (Wikipedia's specification, and an enthusiast site, both for the Mk V generally; its "800 rounds" in the text [1]). Rate: the Mk II 600 rounds a minute [9]; the game's Hispano uses 650 (est.); the Mk V 700-750 [22], 750 [9] | [1][3][4][7][9][22] |
| Bombs | **none as built** (Series 1: "as yet no provision... for long range tanks, bombs, or R/P" [7]). General clearance for external stores on **8 April 1944** [1]; **2 x 500 lb or 2 x 1,000 lb**, one under each wing [9]; up to 2,000 lb under the wings [1]; "few Tempest Mk.V deployed bombs operationally during the war" [1]; universal armament provision from the SN batch (1945) [2] | [1][2][7][9] |
| Flaps | split flaps from the factory, hydraulic, 20 degrees for reduced-speed flight [8] | [8] |
| Armour | from the factory: 9 mm head and 6 mm back plates, all tanks self-sealing, a "dry cell" bullet-proof windscreen, 1/8 in plate on the outer ammunition tanks [7] | [7] |
| Dive brakes | none (the pilot's notes list none; diving is limited by speed alone [8]) | [8] |
| Turning | AFDU: against the Typhoon "very similar; any difference appears to be in favour of the Typhoon"; against the Fw 190A (BMW 801D) "very little difference... a very slight advantage lies with the Tempest"; against the Bf 109G "slightly better"; "not quite as good as the Mustang III"; the Spitfire "easily out-turns" it. Wing loading 37.4 lb/sq ft (Typhoon 39.7) [7] | [7] |
| Roll | better than the Typhoon at all speeds; "cannot compare with the FW 190"; out-rolls any Spitfire over 350 mph [7] | [7] |

## Rockets (recorded only, #260)

- **The fit:** **eight 60 lb RP-3**, four under each wing on zero-length launchers [9] (Wikipedia's
  "eight... under each wing" [1] reads as eight in all against [9]'s load table, 4 per wing).
- **When:** "several early production Tempest V" went through service trials at Boscombe Down for
  external stores, bombs or RP-3 [1]; general clearance for such ordnance on **8 April 1944** [1]; the
  last batch (SN, January to June 1945) had "universal armament provision" [2].
- **Service:** "Rockets were never used operationally during the war by the Mk.Vs" [1]; "never used
  operationally during the war" [9]. Listed as post-war armament in the specification [1].
- **No rocket upgrade proposed** (owner, #260).

## Colours (the period scheme, no national insignia)

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

**The Day Fighter Scheme**, in which the Tempest V entered service in April 1944 [10] and which AP
2656A (to October 1944) gives for "all normal day fighters" [14]: **Dark Green** (unshaded areas) and
**Ocean Grey** (shaded) above in the disruptive pattern, **Medium Sea Grey** underneath; **Sky**
spinner; and "a vertical band of sky, 18 in. wide around the fuselage immediately forward of the tail
unit" [14]. Photos: JN735 (Series 1, December 1943) and JN766 (No. 486, March 1944) [2], NV696 in
colour (November 1944) [19].

- **Screen colours** (the game's shared UK values, unofficial screen matches): Dark Green
  {72, 72, 55}, Ocean Grey {97, 106, 110} (shared with the Hurricane IIc and Spitfire Vb), Medium Sea
  Grey {142, 155, 156}, Sky {187, 201, 165}; the ID white {236, 236, 232}; invasion-stripe black about
  {28, 28, 28} (est.).
- **How it goes on the blocks** (dispatch 2): grey underneath up to about the wing's mid-height on
  the fuselage and the whole underside of the wings, tailplane and radiator; the two-colour pattern on
  every upper surface; gun-metal barrels {44, 44, 42} as the IIc's.
- **The spinner:** Sky in the period [10][14] (black in 2nd TAF from late 1944 [10]); the game's red
  (`kSpinnerColour`) on every UK plane so far, unless the owner wants Sky.

### The three looks for the paint pictures

**(a) The game's UK rings** (the 1940-42 ID mark, as every UK plane): red, white and blue, **1.2 u
each, red in front**, round the rear fuselage **from y -2.2**: red -2.2 to -3.4, white -3.4 to -4.6,
blue -4.6 to -5.8. That is midway between the wing fillet's end (y -0.5) and the tailplane's leading
edge (-7.57), where the rear fuselage is still deep (half-width 1.11 to 0.75 u); it clears the dorsal
fin, which starts at -6.0. On the fuselage only, as the owner settled for the UK planes.

**(b) The real 1944 marks.** What the Tempest V wore, in order:

1. **Early 1944 (to about 20 April):** the Typhoon's underwing recognition stripes, black and white
   on the undersides of the inner wings [1][10] (12 in black and 24 in white [gaetanmarie, below];
   12 in and 18 in [10]); CH 13970 shows them [18]. Under the wings only: they don't show from above.
2. **June to August 1944, the invasion stripes** (approved 17 May, applied by fighters on 4-5 June
   1944 [15]): **five 18 in stripes, white, black, white, black, white**, round each wing **starting 6
   in inboard of the wing roundel**, and round the rear fuselage **18 in forward of the tailplane's
   leading edge** [15][10]. The Sky band kept its place in the 18 in left ahead of the tailplane: IWM CH
   14095 [17] (No. 3 Squadron's JF-Z, summer 1944) shows from the tail forward the Sky band (the serial
   painted on it), then white, black, white, black and white, the roundel over the last two, and
   stripes on the wings and even the undercarriage doors. The yellow leading-edge strip, outboard
   cannon to tip, was also carried [10][19] (removed from ADGB's anti-V-1 Tempests from 17 August
   [10]).
3. **From 25 August 1944:** the wing stripes removed, the fuselage stripes kept (AEAF Operational
   Memorandum 23, amendment 3, of 19 August) [16]; many units also painted out the upper fuselage
   stripes [16], so **only the lower fuselage** kept them, as No. 501 Squadron's Tempests show
   [13]. [10] gives 25 August to 10 September for the wing removal.
4. **31 December 1944 / 3 January 1945:** all stripes removed (the memorandum's revision of 6 December,
   effective 31 December [16]); in 2nd TAF the Sky band painted out and the spinners black [10].

**Recommended for look (b): the June-August 1944 set** (step 2), placed on this model:

| Mark | Where (model u) | Basis |
|---|---|---|
| Sky band, 18 in | round the fuselage, **y -6.42 to -7.57** (the 1.15 u ahead of the tailplane's leading edge at the root, -7.57) | "immediately forward of the tail unit" [14]; JN735 [2], CH 14095 [17], NV696 [19] |
| Fuselage stripes, 5 x 18 in (1.154 u) | round the fuselage: **white -5.26 to -6.42, black -4.11 to -5.26, white -2.95 to -4.11, black -1.80 to -2.95, white -0.64 to -1.80** | 18 in forward of the tailplane's leading edge [15]; CH 14095 [17] |
| Wing stripes, 5 x 18 in | chordwise round each wing, top and bottom, **white x 7.46-8.62, black 6.31-7.46, white 5.15-6.31, black 4.00-5.15, white 2.85-4.00** (each side) | 6 in inboard of the roundel [15]; the upper roundel's inner edge measured at x 9.0 on the trace source [11] |
| Spinner | Sky (or the game's red) | [10][14] |
| Yellow strip (optional) | the leading edge outboard of the outer cannon, x 7.2 to the tip | [10][19] |

**Why this set:** seen from above, as the game sees planes, it reads at once: the stripes cross the
wings and the rear fuselage, and it is the Series 1's own period (Normandy and the V-1 battle, CH
14095). The autumn set (step 3) would show from above only as the Sky band, almost the plain look; it
is the alternative if the owner wants fewer stripes. The stripes round the wings break the owner's
earlier "fuselage only" rule for the rings (#250), which was about the game's own mark; here they are
the real marks, so the owner may choose fuselage-only (the band and the fuselage stripes) instead.

**(c) Plain:** the Day Fighter Scheme alone (the red or Sky spinner).

## Game values (proposed)

For a new plane the game column of `core/planes.cpp` is empty, so every value is the owner's to
approve. Scaled values use `PlaneScale` (`planes.md`, The scale).

| Field | Proposed | Basis | In the game |
|---|---|---|---|
| `id`, `name` | `tempest5`, "Hawker Tempest V" | #247 | |
| `nation`, `role`, `year` | UK, Fighter, **1944** | Which Tempest V | the 1943-45 page; the UK line's step 12, the last |
| `top_mph` | **432** | A&AEE's JN731 [3], the Series 1 with its Sabre IIA; the data sheet's 427 [4] and the Sabre IIB's 435 [2] the alternatives | 277 u/s (the Spitfire Vb's 238); dive limit 443 u/s |
| `climb_fpm` | **4,380** | A&AEE at sea level, combat rating, 11,480 lb [3]; Wikipedia's 4,700 [1] the alternative (later engine) | 27.9 u/s, the best climb in the UK line (the Spitfire Vb's 20.7) |
| `stall_mph` | **75** | the pilot's notes' flaps-and-wheels-down 75 mph at 11,500 lb [8]; the game's method (the clean 85 less 11% for factory flaps) gives 76 | 48 u/s |
| `turn_s` | **21 (est.)** | AFDU [7]: about the Typhoon's, very slightly better than the Fw 190A (the game's Fw 190A-3 21 s) and the Bf 109G, worse than the Mustang III, far worse than the Spitfire (Vb 17 s); the game's Bf 109F-4 and P-38F are 21 s too, so 20 s would be the choice to show "very slightly better" than the Fw 190 | 76°/s at its best turn speed (202 u/s) |
| `endurance_h` | **2.2 (est.)** | 132 gal on [5]'s sortie (Specifications); 2.8 with the nose tank | a 587 s tank at full throttle |
| `ceiling_ft` | **34,000** | see The ceiling pick | the climb fades from 27,200 ft (80%) to nothing at 34,000 (#259) |
| `pitch_rate_deg_s` | 60 | fighters | |
| `engines` | 1 | | |
| `guns` | **4 entries, one cannon each:** `{Cannon20, 650 (est.), 150, ±6.3, barrels 1}` (entries 0 and 1, the inner guns) and `{Cannon20, 650 (est.), 140, ±7.0, barrels 1}` (entries 2 and 3, the outer) | AFDU's operational load 150 inner, 140 outer [7]; the game's Hispano rate (`kHispano`, est.; the Mk II 600 [9]); places measured at 6.30 and 7.03 u (The reference drawing) | 43 rounds and 347 damage a second (the Hurricane IIc's same); 13.8 s on the trigger inner, 12.9 s outer; the hangar "4 x 20mm", the readout "20mm" |
| `gun_count` | 4 | | |
| `bomb_lb`, `bombs` | **0, 0** as built | Series 1 [7]; the bombs upgrade gives **1,000 x 2** | |
| HP | engine 40, wings 40, fuselage 60, tail 30 | the other fighters' (`planes.md`, Damage) | |
| `size` | **1.0** | the owner, 2026-12-05 (the area rule would give more: it is the widest fighter, 31.54 u) | |
| `dive_brake_mph` | 0 | it had none [8] | |
| `attacker`, `attack_ft` | false, 0 | a fighter (#247) | |
| `model` | a new `ModelId` (Tempest5) | the reference's block plan | two sprite cells wide, as the Hurricane's (31.54 u, wider than its 30.8) |
| Flaps | **Factory** | split flaps [8]: `tempest5` joins `factory_flaps()` | |
| Armour | **Factory** | [7]: `tempest5` joins `factory_armour()` (the wound and leak effects from the start) | |

**The four cannon fit `kMaxGuns` exactly,** one real gun an entry, as on the Hurricane IIc: no
pairing needed.

### The ceiling pick (#259)

**34,000 ft**, A&AEE's measured service ceiling of JN731 [3]: a production Series 1 with the Sabre
IIA, the variant proposed, at the "normal fighter load" (take-off 11,480 lb), climbing at combat
rating. A service ceiling (the height where climb falls to 100 ft/min; the report's absolute, 35,600
ft, is estimated), so it matches #259's "service ceiling". The data sheet's 35,000 ft at maximum
weight [4] is the next choice (a calculated card, as the Hurricane IIc's which ran high); its 36,000
ft is at the lighter mean weight; Wikipedia's 36,500 [1] and airpages' 11,250 m [13] don't say the
engine or weight (likely the Sabre IIB). The real climb at 30,000 ft was 755 ft/min [3], so #259's
fade from 27,200 ft is about right.

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names as they would appear in
`core/upgrades.cpp`'s table (24 characters at most).

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `HISPANO MK V (SERIES 2)` | R (close variant) | The Series 2's four short-barrel **Hispano Mk V** [1][2][9], lighter and faster firing: **750 rounds a minute (est.**; 750 [9], 700-750 [22]) against the Mk II's 650 (est.), in the same places ("the Series One Tempest could be fitted with the Mark 5 gun, and vice versa" [9]). Rounds: **150 a gun (est.**, the Series 1's 150 kept, the outer's 140 raised to match; 200 [1][9] the alternative). About **+15% damage a second**. The model keeps its long barrels (no upgrade changes a model). *Alternative:* the **Vickers 47 mm Class P** in pods under the wings, tried on SN354 "just after the war" [9]: a trial, after the war, and a new 47 mm calibre; not recommended. |
| Engine | `SABRE IIB, +11 LB BOOST` | R | The NV and SN batches' **Sabre IIB**, cleared for **+11 lb and 3,850 rpm**, 2,420 bhp at sea level; IIAs converted in the field by two mods [2]. Real gains: 372 to 386 mph at sea level [6], 432 to 435 mph high up [2], about +4%; the game's engine upgrade (+10% speed, +13% climb) is a little more. *Alternative:* `150 GRADE FUEL, +11 LB` (the Newchurch Wing's V-1 chasers on the Sabre IIA, summer 1944: 393-398 mph at sea level, RAE [2]). |
| Fuel | `2 x 45 GAL DROP TANKS` | R (close variant) | The Series 2's two 45 gallon underwing tanks [2][8][9], carried on the 4.5 hour anti-V-1 standing patrols [1] and routinely on 2nd TAF's armed reconnaissance [1]; +90 gal on 132 (+68%; the game's fuel upgrade is +40-50%). *Alternative:* `30 GAL NOSE TANK` (late Mk Vs [1][8]; +23%). |
| Armour | **Factory**: `ARMOUR, SEALED TANKS` | from the factory | Head and back plates, self-sealing tanks, bullet-proof windscreen as built [7], as the P-40E's (`factory_fit`). No further armour fit found for the Tempest V. |
| Bombs | `2 x 1000 LB BOMBS` | R (close variant) | Cleared 8 April 1944 [1]; one 1,000 lb MC (or US ANM59/65) under each wing [9]; "up to 2,000 lb" [1]. By the game's rule (cube root of the weight) a 1,000 lb bomb is a 43 u blast with 86 damage at its centre. *Alternative:* `2 x 500 LB BOMBS` [9] (the Hurricane IIc's), if the owner wants the Typhoon Ib to stay the stronger bomber. |
| Flaps | Factory | | Split flaps [8]. |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger boxes: 225 and 210 rounds a gun. |

## The reference drawing

- **Traced** from a period-style 3-view of a Series 2 [11] (`R/sources/ht/tempest5large.gif`,
  licence unknown, measured only), scaled by its 33 ft 8 in length to 65.1 px a u; its span came out
  40.8-40.9 ft, so the tips were pushed out 0.05 u to the real 41 ft. The scan is turned about 0.45
  degrees, which each view's mapping takes out (`R/sources.txt`). `check-source.png` shows the
  outlines on the source in all three views.
- **Origin:** x 0 on the centreline, y 0 at mid-length (spinner tip +12.95, rudder -12.95), z 0 at
  mid-fuselage; the thrust line is z +0.42.
- **Size:** **31.54 u span** (41 ft 0 in), **25.9 u long** (33 ft 8 in), **7.54 u from the radiator's
  bottom (z -2.68) to the fin's top (4.86)**, gear up; tailplane 10.5 u (13 ft 9 in).
- **The Series 1 barrels,** added from Caruana's scrap view [12] (the source drawing has the short
  Mk V): two a wing, **0.73 u apart, at x ±6.30 and ±7.03** (the source's front-view muzzles; the
  airpages plan's gun blisters [13] put them at 6.25 and 6.95, the source's blisters at 6.1 and 6.9),
  **z -1.30** (the wing's mid-thickness there, the front view's muzzles), standing **0.78 u (inner, to y
  8.41) and 0.9 u (outer, to y 8.53) ahead of the leading edge** (about 1.0 and 1.2 ft in [12]). Planned as one block each,
  barrel and fairing, **0.3 u square**, as the Hurricane IIc's, so they show at sprite size.
- **The wing:** flat inner panels to 6.0 u out (z -1.78 to -0.95), then the outer panels rise about
  3.6 degrees on the upper surface to the tip at z -0.44; nearly straight leading edge (y 7.68 at the
  root to 7.23 at 13 u), semi-elliptical trailing edge and tip, a root fillet back to y -0.5.
- **Conflict:** the source's front view draws the fin 0.4 u lower (top z 4.45) than its own side view
  (4.86); Caruana's front view agrees with the side view [12], so 4.86 is used everywhere.
- **The block plan** (41 blocks; the tapered ones' end sections are in `reference.txt`):
  - Engine: spinner (y 11.45-12.95), cowl (6.65-11.45, the firewall at 6.65), chin radiator
    (8.7-11.0, z -2.68 to -0.68), its rear fairing (6.65-8.7), two exhaust rows (y 7.8-10.45, z 0.4
    to 0.7, out to ±1.42).
  - Fuselage: tank bay (4.5-6.65, the 21 in bay and its 76 gal tank), cockpit bay (0.4-4.5), rear
    fuselage (-2.0 to 0.4), the two wing-root fillets.
  - Cockpit: windscreen (3.35-4.5), the bubble hood (-0.3 to 3.35, top z 2.75), the pilot.
  - Tail: rear body (-6.0 to -2.0), tail cone (-11.33 to -6.0), rudder foot, two dorsal-fin pieces,
    three fin pieces, the tailplane as inner, outer and tip pieces each side.
  - LeftWing and RightWing: five panels a side (to 6.0, 10.0, 13.0, 14.8 and the tip at 15.77) and
    the two barrels a side.
- **Paint marks drawn** for the pictures: (a) the rings' edges; (b) the Sky band, the fuselage stripes
  and the wing stripes' edges (Colours).

## Open questions

1. **Which Tempest V:** the Series 1 of summer 1944 (recommended: the upgrades are then the Series 2's
   real changes) or a Series 2 (short cannon flush with the wing, and the guns row without a real fit)?
2. **Top speed:** 432 mph (A&AEE, recommended), 427 (data sheet) or 435 (Sabre IIB)?
3. **Climb:** 4,380 ft/min (A&AEE, recommended) or 4,700 (Wikipedia)?
4. **Ceiling:** 34,000 ft (A&AEE, recommended), 35,000 (data sheet, maximum weight), 36,000 (data
   sheet, mean weight) or 36,500 (Wikipedia)?
5. **Stall:** 75 mph (the pilot's notes with flaps, recommended) or 76 (the clean 85 less 11%)?
6. **The (est.) values:** turn 21 s (perhaps checked against the Typhoon Ib's research: AFDU found the
   Typhoon turning "very similar", if anything a little better); endurance 2.2 h (132 gal) or 2.8 h
   (with the 30 gal nose tank)?
7. **Rounds:** 150 inner and 140 outer (AFDU, recommended), 150 each (data sheet) or 200 each?
   **Rate:** 650 (the game's Hispano) or the Mk II's 600 [9]?
8. **The cannon places:** ±6.3 and ±7.0 u (recommended, the source's front-view muzzles) or the
   airpages blisters' 6.25 and 6.95? Barrels 0.3 u square, 0.78 and 0.9 u ahead of the wing?
9. **Upgrades:** the guns row's Mk V at 750 rounds a minute and 150 rounds (or 200); the engine row's
   label (`SABRE IIB, +11 LB BOOST` or `150 GRADE FUEL, +11 LB`); the fuel row (drop tanks or nose
   tank); the bombs (2 x 1,000 lb or 2 x 500 lb).
10. **Paint (b):** the June-August 1944 set (recommended: band, fuselage stripes and wing stripes),
    fuselage only, or the autumn set (lower fuselage stripes and the band)? The Sky spinner or the
    game's red? The yellow leading-edge strip?
11. **`size` and the model's width:** 1.0 (the owner's), with the widest model yet (31.54 u, two
    sprite cells).

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the July 1942 set (B on top until 3 January 1945), in the RAF's dull colours: Type B on the
  upper wings (48 in, est., at x ±10.54, y 4.85), Type C under them (32 in), C1 on the fuselage
  (36 in, at y -1.8), and the 1942 fin flash (rear edge on the hinge at y -11.33, base z 1.45).
- **Spinner:** Sky {187, 201, 165}.

## Sources

1. [Wikipedia: Hawker Tempest](https://en.wikipedia.org/wiki/Hawker_Tempest) (the Mk V specification, the wing, the 21 in fuel bay, the chin radiator, Series 1 and 2, the clearance of 8 April 1944, rockets, the underwing stripes "until 20 April 1944")
2. [Mike Williams, WWII Aircraft Performance: Tempest V Performance (archived)](https://web.archive.org/web/2022/http://www.wwiiaircraftperformance.org/tempest/tempest-V.html) (brief history, the A&AEE summary, JN798 and JN763, the Sabre IIB, the production batches; its links: the data sheets, the range table, photos)
3. [A&AEE, Tempest V JN.731 (Sabre IIA), performance and position error measurements, 1 May 1944 (archived)](https://web.archive.org/web/2022/http://www.wwiiaircraftperformance.org/tempest/tp.html)
4. [Air Ministry aircraft data sheet, Tempest V, Sabre IIA, card 2, 20.6.44 (archived)](https://web.archive.org/web/20221030090858im_/http://www.wwiiaircraftperformance.org/tempest/tempest-v-ads-sabre-IIa.jpg)
5. [Tempest V, 160 gallons: range table (archived)](https://web.archive.org/web/20221030090858im_/http://www.wwiiaircraftperformance.org/tempest/temprange.jpg)
6. [Speed increase with 150 grade fuel, Tempest F. Mk V at +9 and +11 lb (archived)](https://web.archive.org/web/2019id_/http://www.wwiiaircraftperformance.org/tempest/150-grade-boost-increase.jpg)
7. [AFDU: Tempest V tactical trials, JN737, 1944 (archived)](https://web.archive.org/web/2022/http://www.wwiiaircraftperformance.org/tempest/tempestafdu.html) (132 gal, armour, rounds, turning and roll comparisons)
8. [Pilot's Notes, Tempest V, A.P. 2458C-P.N. (Sabre IIA), via the IL-2 Sturmovik forum](https://forum.il2sturmovik.com/applications/core/interface/file/attachment.php?id=38179) (fuel tanks, stalling speeds, flaps, limits)
9. [The Hawker Tempest Page: Armament / drop tanks](https://hawkertempest.newchurchvillage.org/index.php/thetempest/armament-drop-tanks.html) (an enthusiast site: the Mk II and Mk V cannon, rounds, the load table, rockets, drop tanks, the Vickers P trial)
10. [The Hawker Tempest Page: Colours and markings](https://hawkertempest.newchurchvillage.org/index.php/indetail/colours-and-markings.html) (the 1944 scheme, the Sky band and spinner, the yellow strip, the underwing and invasion stripes, 2nd TAF and January 1945 changes)
11. [The Hawker Tempest Page: miscellaneous drawings](https://hawkertempest.newchurchvillage.org/index.php/indetail/2014-05-19-06-01-35/misc-drawings.html): the Tempest V 3-view (the trace source) and its data panel (licence unknown; measured, not copied)
12. [The Hawker Tempest Page: Richard J. Caruana's drawings](https://hawkertempest.newchurchvillage.org/index.php/indetail/2014-05-19-06-01-35/richard-j-caruana.html) (1/72, (c) 2002: the Series I cannon scrap view, profiles, front views; measured only)
13. [Aviation of World War II: Hawker Tempest Mk V](https://airpages.ru/eng/uk/temp5.shtml) (its 3-view, data table, and No. 501 Squadron's photo)
14. [Air of Authority: AP 2656A, camouflage and markings, to AL8 (October 1944)](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (day fighters: Dark Green and Ocean Grey over Medium Sea Grey, Sky spinner, the 18 in Sky band)
15. [Wikipedia: Invasion stripes](https://en.wikipedia.org/wiki/Invasion_stripes) (approved 17 May 1944, applied 4-5 June; 18 in stripes, 6 in inboard of the wing roundels, 18 in forward of the tailplane)
16. [Scale Modelling forum: invasion stripes part 2, removal](https://www.scalemodelling.co.uk/threads/invasion-stripes-pt2-removal.36596) (a forum: AEAF Operational Memorandum 23, amendment 3 of 19 August 1944, wing stripes off from 25 August, the fuselage's kept; revised 6 December, all off from 31 December)
17. [IWM CH 14095 via Wikimedia Commons: Tempest V JF-Z of No. 3 Squadron with invasion stripes (public domain)](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Hawker_Tempest._CH14095.jpg)
18. [IWM CH 13970 via Wikimedia Commons: a Tempest V from below, the underwing stripes and the long barrels (public domain)](https://commons.wikimedia.org/wiki/File:Hawker_Tempest_V_from_below_1944.jpg)
19. [Wikimedia Commons: Tempest V Series II NV696 in flight, 25 November 1944 (public domain)](https://commons.wikimedia.org/wiki/File:Hawker_Tempest_V_in_flight_Nov_1944.jpg)
20. [Wikipedia: Napier Sabre](https://en.wikipedia.org/wiki/Napier_Sabre) (the IIA, IIB and IIC)
21. [Wikipedia: Hawker Typhoon](https://en.wikipedia.org/wiki/Hawker_Typhoon) (the Typhoon Ib's dimensions and wing, the car-door canopy and the bubble from November 1943, the four-blade propeller and the Tempest tailplane from early 1944)
22. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404) (the Mk V: 700-750 rounds a minute; the Tempest V Series I among the Mk II's users, the Series II the Mk V's)

Also read: [Gaëtan Marie: Roland Beamont's JN751](https://www.gaetanmarie.com/a-very-significant-tempest-roland-beamonts-jn751/) (the pre-invasion underwing stripes, 12 in black and 24 in white, replaced by the invasion stripes on 5 June 1944).
