# Junkers Ju 87D-1 (`ju87d`)

Researched by `wof-plane`, dispatch 1, 2026-12-04, for #246 (`aircraft_roster.md`, Phase 3: the
fighters of 1940-42; Germany's line, **step 8**, an attack plane that flies like a fighter). The
owner approved it on 2026-12-04 (Owner's decisions, below); the model was built from it in the
second dispatch. Numbers marked **(est.)** are estimates. Bracketed numbers are the sources at the
end.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/ju87d/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 19` (so dispatch 2
uses `--views-scale 20 --views-half 19`). `reference-over-b2.png` lays the traced Ju 87B-2
three-view over it (magenta), `reference-over-d.png` the wartime Ju 87D silhouette (green).

## Owner's decisions (2026-12-04)

Approved in #246 ("everything as recommended"): the game values and upgrade tables below with every
recommended pick, and these, which win where they differ from the tables:

- **The variant:** the **D-1** (Open questions 1); **year 1942**; its name in the game **"Junkers Ju
  87D"** (`model_name` "Ju 87D").
- **Stats:** top **255 mph**; climb **1,500** ft/min (est.); stall **76 mph** (est., counting its
  factory flaps); full circle **22 s** (est.); endurance **2.25 h**; pitch rate 60, a fighter's; one
  engine; flaps from the factory (`factory_flaps`); **its real ceiling, 24,000 ft** (`ceiling_ft`;
  owner, 2026-12-05, #259: every plane's climb fades out at its own ceiling, Open questions 12).
- **Hit size 1.0** (C2, like every single-engined plane; the table's proposed 1.2 is replaced) and
  **a fighter's HP:** engine 40, each wing 40, fuselage 60, tail 30.
- **Guns** (Open questions 7, 8 and 10): `guns[0]`, `guns[1]` the wing MG 17s (Rifle, **1,200**
  rounds/min, 1,000 rounds (est.), side ±5.0 u); `guns[2]` the radio operator's MG 81Z (Rifle,
  3,000 rounds/min, **2,000** rounds, `Mount::Dorsal`, `barrels` 2).
- **Bombs as built: one SC 500** (J3, Open questions 9): `bomb_lb` 1,102, `bombs` 1; the four 50 kg
  wing bombs left off.
- **Upgrades,** all R: Guns **`2 x 20 MM MG 151 (D-5)`** (entries 0 and 1 Cannon20, 700 rounds/min,
  500 rounds a gun (est.), the same places); Engine **`JUMO 211P ENGINE`**; Fuel **`2 x 300 L DROP
  TANKS`**; Armour **`EXTRA ARMOUR (D-3)`**; Bombs **`1 x 1000 KG BOMB`** (1 x 2,205 lb); Flaps from
  the factory.
- **The dive brakes** are modelled under the outer wings as the drawing shows, fixed blocks; nothing
  moves.
- **The length:** the traced 11.1 m (28.1 u), the approved reference drawing's (Open questions 2).
- **The spinner:** the game's red (C8, `kSpinnerColour`).
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain), in its
  researched factory finish (Colours, "The plain finish as built"): the RLM 70 and 71 splinter far
  down the sides of the fuselage and the cowling, on the fin and rudder and the spats, 65
  underneath; the game's red spinner. No ID marks and no theatre or unit marks; the marks described
  below are no longer built (their code is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint** (Open questions 13; owner, 2026-12-05, picked from the paint pictures): RLM 70 and 71
  over 65, the D-1's 1942 standard, with Germany's real ID marks and no national insignia, **row
  (a): the cowling yellow all round and the rudder**, and the game's red spinner. **The colours are
  the German line's one set, the Bf 109E-3's 1940 values** (not this research's estimates): RLM 71
  {76, 86, 62}, 65 {146, 172, 196}, RLM 04 yellow {232, 172, 32}; RLM 70, which the Bf 109E-3
  doesn't wear, stays this research's {40, 50, 38}.
- **The main session's, after the model** (not built here): the REAR GUNNER row and its price, the
  gate that keeps the MG 81Z silent until it is bought, its fixed middling aim, its real arc (C3),
  enemy Ju 87Ds' rear gunners firing (C4), the ammo boxes covering the rear gun (C5, Open questions
  11), and the dive brakes on Space (J1, J2).

**Figures for the main session:**

- **The rear gunner's mount:** the MG 81Z in the GSL-K 81 lens mount at the back of the gunner's
  hood, in the model's frame **x 0, y -1.3, z 2.45** (its barrels reaching back and up to y -2.9, z
  2.75); the gunner sits under the hood at y -0.6 to 0.3.
- **Its arc (C3):** **45° either side of dead astern, up to 60° above level and down to 15° below**
  (NII VVS, via [2]; the same for the D-3), not counting the tail's shadow (the fin and rudder stand
  dead astern).
- **The dive brakes (J1, J2):** they hold **335 mph (215 u/s)** in a braked dive, at the game's 40°
  dive angle; unbraked it keeps the game's dive limit, 1.6 x top speed (408 mph, 262 u/s).
- **Enemy rear gunners' aim** (Open questions 14; owner, 2026-12-05): an enemy Ju 87D's rear gunner
  aims as its own pilot does, like a bomber's gunners (the main session's code).
- **Open for the main session** (the rest of Open questions 14, which the approvals don't answer):
  whether an enemy Ju 87D dive-bombs or fights as a fighter (`wof-npc`).

### The model as built

`ju87_model()` in `core/fighter.cpp`, transcribed from the reference's block plan at exactly 1.3 ft
per u and checked against it (`--model-views out/agents/plane/ju87d-views.png --plane ju87d
--views-scale 20 --views-half 19`, overlaid by `tools/plane-ref/draw.ps1` as
`out/agents/plane/ju87d-check.png`): the outlines agree in all three views. **34.8 u across (45 ft 3
in), 28.1 u long (36 ft 6 in) and 10.8 u from the wheels to the fin top** (14 ft 1 in), in flight.
**Two sprite cells wide** (`model_cells`): its wingtips reach 17.4 u from the middle, past the
Hurricane's 16.1 u that already needed a double cell.

- **The blocks:** the pointed spinner; the nose cowl and the cowling to the firewall, each cut 30% of
  the way up into the upper cowling and the under-pan, all yellow; the oil-cooler scoop under them;
  the exhausts; the fuselage in three pieces (its belly rising behind the wing), the rear body and
  the tail cone, in a splinter of 70 and 71 with 65 plates under them; the decking ahead of the
  windscreen; the windscreen, the pilot's hood and the gunner's hood in two pieces curving down to
  the decking, with the pilot and the gunner inside; the MG 81Z; the fin, the yellow rudder (a hair
  thinner than the fin, so their sides don't share a plane) and the tailwheel; each wing as five
  tapered panels (the drooping centre section, three outer panels rising 8.5°, and the tip) in a
  splinter of 70 and 71 with a 65 plate under each and a patch of the other colour on the three
  inner ones; the dive brake under the outer wing; the coolant radiator under the centre section;
  the leg in its fairing, the spat and the wheel; the tailplane, one colour a side.
- **Changes from the plan,** none of them a figure:
  - **The fuselage is three pieces,** not a box, so its belly rises behind the wing as the outline
    does; and **a decking block** fills the outline between the cowling's top (2.45) and the
    windscreen (2.55) from y 5.1 to 6.9, where the plan's fuselage stops at 1.85.
  - **The oil-cooler scoop** reaches back to the firewall (the plan's 7.6), filling the outline under
    the cowling there.
  - **The tip panel** ends in a short chord at x 17.42 (y 4.4 to 5.85), for the rounded tip.
  - **The tail cone** is one taper to y -12.6, its belly rising to the rudder; its 65 plate stops at
    y -11 (on the narrow end a plate showed past its edges from above).
  - **The radiators and the dive brakes are paint,** inside the wing's outline seen from above, in
    65: the radiators the fuselage's (not Engine, so hits under the wings aren't engine hits), the
    brakes the wings'. The aerial mast and the tailplane struts are left off (stray pixels at sprite
    sizes, as the plan says).
  - **The pilot and the gunner** are `Cockpit` blocks inside the hoods (the gunner isn't a model part,
    as on the Blenheim I); the MG 81Z is `Fuselage`.
- **Hit zones** (they follow the blocks): wings out to 17.42 u, from y -1.45 to 7.02; one engine in
  the nose (y 6.9 to 14.08), all ahead of the cockpit; the body from y -14.0 to 14.08.
- **`size` and `side_u`** as approved (1.0; ±5.0) fit the model: the MG 17 fairings are traced at
  ±5.0 u, just outboard of the legs (x 3.38 to 4.2).
- **The paint pictures** (`out/agents/plane/paint-ju87d.png`, beside the Hurricane I, Spitfire I and
  P-36A over the farmland, headings 0, 56, 90, 135 and 225 at the 1080p medium zoom): (a) the default,
  RLM 70 and 71 over 65 with the cowling yellow all round and the rudder; (b) the same without the ID
  marks; (c) the yellow only underneath (the under-pan and scoop) and the rudder; (d) the default
  with the 1942 yellow fuselage band (y -7.6 to -8.4) and yellow under the wingtips (x 15.5 out).
  They were drawn in this research's estimates (RLM 71 {64, 76, 52}). **The owner picked (a)**
  (2026-12-05), the model's paint, in the German line's colours (Paint, above).

## Already decided (owner, 2026-12-04)

- **An attack plane that flies like a fighter** (`aircraft_roster.md`): fighter pitch rate and
  handling, its bomb load its strength.
- **Dive brakes on Maneuver** (`flight.md`, Dive brakes): with the nose 20 degrees or more down,
  holding Space locks the dive angle and the brakes hold its **real brake-limited dive speed**
  (below: 335 mph proposed); banking and turning still work; letting go gives the nose back.
- **The rear gunner is an upgrade:** its own **REAR GUNNER** row (shown only on planes that carried
  one), at its own price. Without it the rear MG 81Z stays silent. Bought, it fires on its own like a
  bomber's dorsal gunner: fixed middling aim, short bursts, wounds and knock-out, its kills yours
  (`flight.md`, Your rear gunner). Its real figures are below and in the upgrades table.
- **Paint:** the period colours plus Germany's ID marks, **a yellow nose and rudder**; **no national
  insignia** (no crosses, swastikas, codes, Werknummern, Staffel badges or coloured spinner tips).

## Which Ju 87D to fly

| Sub-variant | What changed | When | Sources |
|---|---|---|---|
| D-1 | the new D airframe: Jumo 211J, coolant radiators under the inner wing and the oil cooler in the old chin place, a lower, cleaner canopy, more armour, the MG 81Z twin gun in the GSL-K 81 mount, up to 1,800 kg of bombs | 495 ordered, delivered May 1941 to March 1942 [1]; first in action on the Eastern Front and in North Africa early in 1942 [2] | [1][2] |
| D-2 | a glider tug (stronger tail and tailwheel, a towing hook), mostly in Africa | 1942 [1][2] | [1][2] |
| D-3 | an improved D-1 for ground attack: 2-inch armoured glass windscreen, 8 mm chrome-nickel steel on the cockpit sides, more armour round the gunner, under the oil cooler and round the centre fuel tanks; dive brakes kept; the GSL-K 81Z's wider arcs | 1942-43; 1,559 built, the most numerous Stuka [2] | [1][2] |
| D-5 | wings 0.6 m longer, two 20 mm MG 151/20 in place of the MG 17s, dive speed 650 km/h to 2,000 m; the dive brakes deleted in later batches | 1943 [1][2] | [1][2] |
| D-7, D-8 | night attackers rebuilt from D-1s and D-3s to D-5 standard (flame dampers); the D-8 table gives the Jumo 211P of 1,500 PS | 1944 [1][2] | [1][2] |

**Recommended: the D-1.** Why:

- **It is the 1942 Stuka:** delivered from May 1941 and in action in Russia and Africa early in
  1942 [1][2], the roster's year. The D-3 that followed is the same airframe with more armour.
- **It is still the dive bomber:** dive brakes, the two MG 17s and the 1,800 kg bomb load; the
  D-5 and later lost the brakes in time.
- **Its figures are the D-1's:** the standard data (*Warplanes of the Third Reich*, via [1]) are for
  the D-1.
- **The later fits stay free as real upgrades:** the D-3's armour, the D-5's cannon, the D-8's Jumo
  211P, the D's drop tanks and its heavier bombs.

The drawing fits a D-1 or a D-3 alike (the D-3's armour is inside the skin); the D-5's longer wing
would need a new outer panel.

**The year: 1942** (`PlaneType::year`), as the roster: the hangar's 1940-42 page.

## Specs

| Figure | Value | Sources |
|---|---|---|
| Span | **13.8 m (45 ft 3.3 in)** | [1][4][5][6]; the D-5's longer wing 15.25 m [5], the D-8's 14.98 m [2] |
| Length | **sources disagree:** 11.5 m (37 ft 8.75 in) [1] (*Warplanes of the Third Reich*), as the D-8's 11.50 m [2]; 11.1 m (36 ft 5 in) [4][5]; 11.0 m [6]. Traced: **11.1 m (36 ft 6 in)** from the B-2 three-view at the real span [19], about 11.07 m from the D silhouette [20] | [1][2][4][5][6][19][20] |
| Height | 3.9 m (12 ft 9.25 in) [1][4][5]; 3.88 m (D-8) [2]; at rest, attitude not stated. Traced in flight, wheels to fin top: **4.28 m (14 ft 1 in)** [19] | [1][2][4][19] |
| Wing area | **31.9 sq m (343 sq ft)** [1][6]; D-5 and D-8 33.68 sq m [2]; traced 30.6 sq m [19] | [1][2][6] |
| Wing shape | inverted gull: the centre section droops **12 degrees** from the fuselage, the outer panels rise **8 degrees** (Jackson, *Legend Ju 87 Stuka* p. 14, via [22]); the centre section reaches only 1 m beyond each fuselage side [1]; Junkers "double wing": flaps and ailerons as a separate aerofoil under the trailing edge [1] | [1][22] |
| Engine | **Junkers Jumo 211J-1**, inverted V-12: 1,400 PS for take-off at 2,600 rpm, 1,410 PS at 4,300 m at 2,700 rpm (1,260 PS rated at 3,800 m) [2]; 1,420 PS [1]; "1,300 hp" [4][5]; three-blade Junkers constant-speed propeller [1] | [1][2][4][5] |
| Weights | empty equipped 3,900 kg (8,598 lb), maximum 6,600 kg (14,550 lb) [1][3]; loaded 5,720 kg (12,600 lb) [4][5]; standard (no bombs) 4,835 kg, maximum 6,684 kg [6] | [1][3][4][5][6] |
| Top speed | **410 km/h (255 mph) at 4,100 m** [1]; 255 mph at 12,600 ft (3,840 m) [3]; 408 km/h [4][5]; 255 mph at 13,780 ft [13]; D-3 at climb power 367 km/h at sea level, 389 at 2,000 m, 422 at 6,000 m [6] (a game's figures); D-8 400 km/h [2] | [1][3][4][5][6][13] |
| Cruise | 319 km/h (198 mph) at 5,100 m [1]; 320 km/h at 5,090 m [3] | [1][3] |
| Climb | **sources disagree, and few give the load:** 8 m/s (1,575 ft/min) at sea level, 7 m/s at 3,000 m (D-3 at 4,835 kg [6], a game's figure); 1,180 ft/min [13] (load not given); 4,115 m (13,500 ft) in 10 min, about 1,350 ft/min on average [5]; 5,000 m (16,400 ft) in 20 min, about 820 ft/min on average [1] (likely at full load); the D-8 250 m/min (820 ft/min) [2] | [1][2][5][6][13] |
| Ceiling | 7,300 m (24,000 ft) [1]; 7,320 m [4][5]; 7,000 m [6]. Since #259 the game uses each plane's own ceiling (it was 30,000 ft for every plane) (`planes.md`) | [1][4][5][6] |
| Stall | **no primary figure found:** stall 137-176 km/h IAS clean, 123-155 km/h IAS with flaps and gear for landing, by weight (85-109 and 76-96 mph) [6]; landing 125-145 km/h [6] (a game's figures, from manuals it doesn't name) | [6] |
| Fuel and endurance | 800 L internal (780 L usable) with the D's new wing tanks: **2 h 15 min** in Rechlin's tests; 4 h with two 300 L drop tanks [1]; 3.4 h at 3,000 m and 300 km/h IAS [6] | [1][6] |
| Range | 1,535 km (954 mi) at 5,100 m, the most [1][3]; 1,000 km (620 mi) with the bomb load [4][5] | [1][3][4][5] |
| Guns | **two 7.92 mm MG 17 in the wings** [1][3][4]; **one 7.92 mm MG 81Z twin gun aft** in the GSL-K 81 mount [1][2]; see Guns below | [1][2][3][4] |
| Bombs | see Bombs below: typical 500-1,200 kg, at most 1,800 kg (short range, overload) [1] | [1][2][6] |
| Dive brakes | under the outer wings' leading edges, hydraulic, turning 90 degrees [1]; see Dive brakes below | [1][7][8] |
| Flaps | **from the factory:** the Junkers double wing's flaps, for short take-off and landing runs [1] | [1] |
| Crew | two: the pilot, and the radio operator who manned the rear gun [1] | [1] |

### Dive brakes: the speed they held

| What | Figure | Sources |
|---|---|---|
| **Held with the brakes out** (Eric Brown, flying a captured Ju 87D in a vertical dive) | **335 mph (540 km/h)**, reached in about 4,500 ft, then "creeping up slowly" toward the limit | [7][8] |
| The limit (never exceed) | **373 mph (600 km/h)**, "the absolute permitted limit" [7]; 375 mph in [8]'s quote; the airframe was built for 600 km/h [1]; the R-2 strengthened for 600 km/h [1] | [1][7][8] |
| The dive in general | 60-90 degrees, "holding a constant speed of 500-600 km/h (310-370 mph) due to dive-brake deployment" [1]; Brown: "a genuine 90 degree screamer" [7][8] | [1][7][8] |
| Later Ds | the D-5: 650 km/h (404 mph) up to 2,000 m [1]; the D-8 and a D-3: 650 km/h limit [2][6] | [1][2][6] |
| The pull-out | the bomb's release started an automatic 6 g pull-out, at least 450 m (1,480 ft) above the ground [1][7] | [1][7] |

**Proposed brake-held speed: 335 mph (215 u/s)**, the speed Brown's dive settled at, below the real
373 mph limit. The alternatives: 350 mph (the middle of [1]'s 310-370), or 373 mph (the limit
itself, 239 u/s).

Two things for the main session (flight is not this agent's):

- **The game's dive angle is at most 40 degrees** (`pitch_limit_deg`), where the Stuka's real dives
  were 60-90 degrees; at 20-40 degrees the real brakes would have held a lower speed. The owner's
  rule holds the real 335 mph anyway, so it reads as a Stuka dive.
- **The game's dive limit is 1.6 times top speed: 408 mph (262 u/s)** for this plane, above its real
  373 mph limit, so diving without the brakes it could go faster than the real airframe was allowed.
  See Open questions.

### Approach height: where it came in before its dive

For the enemy's attack run (`flight.md`, Enemy attack planes; owner, 2026-12-05: the height it came
in at before its dive, not the release height). Researched by `wof-npc`.

| What | Figure | Sources |
|---|---|---|
| **A typical Ju 87 attack** | "On the way to the target these aircraft typically flew at altitudes around **3,000 metres (about 10,000 feet)**"; then an 80° dive of about 15 s, the bombs released at the set height, "typically 700 metres (2,300 feet) above the ground", bottoming out about 300 m (1,000 ft) above the target. From interviews with the Ju 87 pilots Helmut Bode, Helmut Mahlke and Otto Schmidt | [25] |
| The dive procedure | "Flying at **4,600 m (15,100 ft)**, the pilot located his target through a bombsight window in the cockpit floor", then dived at 60-90°; release usually at least 450 m (1,480 ft) | [1] |
| StG 2 "Immelmann" at Stalingrad, 1942 (the Ju 87D's time) | each sortie's timing included "the climb to an altitude of **4,000 meters**" (13,100 ft) before picking up the target and diving | [26] (a forum transcription of the 1978 talk; the original not opened) |
| Ju 87Bs at Neuhammer, 15 August 1939 (an exercise) | "Flying in at **12,000 feet**, the Stukas approached their objective" | [27] |
| 1942 onward | "Increasingly, the Ju 87s were used in shallow dive or low altitude attacks which were less risky but also less accurate" (no height given) | [25] |

**Proposed run height: 10,000 ft (200 u)**, [25]'s typical approach, the best sourced (an aviation
historian from three Stuka pilots' accounts), and consistent with its 15 s, 80° dive to a 700 m
release. The alternatives: 12,000 ft (240 u, [27], a 1939 Ju 87B exercise), 13,100 ft (262 u,
[26], the D's own year and front, but one account through a forum), or 15,100 ft (302 u, [1]). It is
plane data since #247: `PlaneType::attack_ft` (it was the tuning value `ai.attack_height_u`).

### Guns

| Gun | Rate | Rounds | Place | Sources |
|---|---|---|---|---|
| 2 x MG 17, 7.92 mm, in the wings (not synchronised) | **1,200 rounds/min** [9] (the game's other MG 17s use 1,000 (est.), as synchronised fuselage guns) | **1,000 a gun** (est.: [6], a game's figure; no primary source found) | just outboard of the undercarriage legs, outside the 3.4 m propeller disc: their fairings traced at **±5.0 u** on the B-2 three-view [19] | [6][9][19] |
| MG 81Z, twin 7.92 mm, in the GSL-K 81 mount aft (the rear gunner) | **2,800-3,200 rounds/min** for the pair (1,400-1,600 a gun) [10] | **sources disagree:** 2,000 for the pair ("most sources", books [11]); D-series manuals give 1,000, 850 (two manuals) or 700 a gun [11]; [1] says the D-4's was "increased by 1,000 to 2,000", so perhaps 1,000 before; 500 a gun in [6] | the canopy's rear, about y -1.3, z 2.4 | [1][6][10][11] |

**The rear gun's arc** (NII VVS, the Soviet air force's test institute, via [2]): **45 degrees each
side** of straight back, **up to 60 degrees** above level and **down to 15 degrees** below it, not
counting the tail's shadow; [2] gives the same angles for the D-3's GSL-K 81Z ("sideways up to 45,
up to 60, down to 15"). Captured gunners called the mount very hard to use [2]. The game's dorsal
gunner covers **120 degrees each side** of the tail, level or above (`GunnerParams::dorsal_arc_deg`,
one value for every plane): much wider than the real mount.

### Bombs

| Load | Sources |
|---|---|
| Typical 500-1,200 kg; at most **1,800 kg** (short range, overload) | [1] |
| The D-1's racks: the centre crutch usually carried **one SC 1000** (1,000 kg) or a 1,400 kg PC armour-piercing bomb, with **a pair of 50-70 kg bombs** on the outer wing racks; or 250 kg under the fuselage; the first Ds' gear held the load to 1,000 kg | [2] |
| Under the fuselage 1,000, 500 or 250 kg; under the wings **4 x 50 kg or 2 x 250 kg** (D-8 table) | [2] |
| Up to 4 x SD 70, up to **3 x SC 250**, an SC 500, an SC 1000 or an SC 1800 (D-3) | [6] |
| [1]'s specification box: 1 x 250 kg under the fuselage and 4 x 50 kg under the wings | [1] |

**Proposed as built: one SC 500, 1,102 lb** (`bomb_lb` 1102, `bombs` 1): the Stuka's classic
centre bomb, a blast of 44.5 u and 89 damage (`planes.md`, Bombs by weight). **The four 50 kg wing
bombs that went with it can't be shown,** because the game drops identical bombs. The ways to
represent a mixed load (an open question, as the code isn't this agent's):

- **a) The SC 500 alone** (proposed): one big bomb, the four small ones dropped from the data.
- **b) A second bomb type:** the loadout carries two weights (1 x 1,102 lb and 4 x 110 lb), the C
  key choosing between them as `flight.md` already describes for heavy weapons. Code in weapons and
  the loadout.
- **c) A real all-identical load: 3 x SC 250** (551 lb), one under the fuselage and one under each
  wing [2][6]: 750 kg, three ripple drops of 35 u and 71 damage, no code change.
- **d) One "total" bomb** (700 kg): not a real bomb, not recommended.

## Colours and ID marks

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

**The plain finish as built (#289, owner 2026-12-08: the D-1/D-3 factory scheme, RLM 70/71 over 65,
without unit or theatre marks):**

| Where | Finish | Sources |
|---|---|---|
| Upper surfaces, wings and tailplane | "angular patches of black green (RLM 70) on a background of dark green (RLM 71)", as built: whole panels alternating, a patch of the other colour on the three inner wing panels, the tailplane one colour a side | [14] (quoted), [15]; the block layout est. |
| Fuselage | the splinter far down its sides ("Notice how far the pattern extends down the flanks of the fuselage"), 65 only underneath, as plates under each piece | [14], [21] (the RAF Museum's G-2: dark sides to near the belly) |
| Cowling and nose cowl | the splinter down their sides as the fuselage's, the cowling 70 and the nose cowl 71 running on from the fuselage's 71; 65 plates underneath | [21] (dark cowling sides to their bottom edge); the colours' order est. |
| Oil-cooler scoop | RLM 65, an underside | [14]; est. (no photo shows it clearly) |
| Fin and rudder | the splinter's two colours: the fin 71, the rudder 70 | [21] (dark fin and rudder); the split between the two est. |
| Spats | the splinter, as built (71 and 70 a side) | [14] ("for the upper surfaces and wheel spats") |
| Spinner | the game's red | (C8) |

- The colours are the German line's one set (owner, 2026-12-05): RLM 70 {40, 50, 38}, 71 {76, 86,
  62}, 65 {146, 172, 196}.
- **The first, estimated plain look** (a 65 under-pan up to 3/10 of the cowling, the rudder 71) is
  archived in `plain-all\removed-marks.cpp` and pictured beside this one in
  `plain-all\bf110c-ju87d-before-after.png`.

**The 1942 scheme: RLM 70 Schwarzgrün and RLM 71 Dunkelgrün in an angular splinter pattern above
(and on the spats), RLM 65 Hellblau underneath** [14][15]. "Of the camouflage schemes used by the
Luftwaffe during World War II, that of the Ju 87 changed the least" [14]; bombers kept 70/71 over 65
until 1944 [15]. The RAF Museum's Ju 87G-2 (a D airframe) wears it [21], as do the D-1s of StG 2 in
Russia, 1942 [23].

The variants, for the paint pictures: **winter**, white distemper ("Ikarin") over the splinter
[14] (Russia, winters 1941-43); **desert**, RLM 79 Sandgelb (with 80 Olivgrün) over 78 Himmelblau
from late 1941, with a white theatre band [14][15].

**Recommended: RLM 70/71 over 65**, the D-1's 1942 standard in Russia, where most Ds flew.
Approximate screen colours (est., no RGB source found; the owner picks from pictures, as for the UK
planes): RLM 70 about {40, 50, 38}, RLM 71 about {64, 76, 52}, RLM 65 the game's existing pale
blue {146, 172, 196} (`kRlmBlue`); the splinter in whole blocks, as the Hurricane's camouflage.

**Germany's ID marks on Stukas, as worn:**

| Where and when | Marks | Sources |
|---|---|---|
| The Channel, September 1940 | **yellow engine nose and yellow rudder: ordered for fighters** ("For fighters: yellow motor-nose, yellow rudder", 9 Sept 1940; "Fighters yellow engine cowling and yellow rudder", 23 Sept 1940); Stukas are not named | [16] |
| The Balkans, April 1941 | a Ju 87R of 7./StG 77: **"theatre markings (yellow cowl, wingtips and rudder)"**; a Ju 87B-1 of 6./StG 77: a yellow band and wingtips | [17][18] |
| The Eastern Front, 1941-42 | a **yellow ring round the fuselage and yellow under the wingtips** expected on every aircraft (GAF Command East, 24 Sept 1942: aircraft lacking them could be fired on); "the typical yellow bands" of that front [23]; the RAF Museum's G-2 wears both [21] | [16][21][23] |

**Proposed placement of the owner's yellow nose and rudder** (the Balkans Stukas' own marks [17]):

- **The nose:** the whole engine cowling yellow all round, from behind the spinner back to the
  firewall (the reference's nose-cowl and cowl blocks, y 6.9 to 12.45; the oil-cooler scoop under
  it too).
- **The rudder:** the moving rudder behind the hinge (y -12.3 to -14.0, z 0.5 to 5.43), its own
  block in the plan so it can take the colour.
- **The spinner:** the game's red spinner, as on every plane (`kSpinnerColour`), or yellow, or the
  period RLM 70: an open question.

Variants for the paint pictures: only the **lower cowling** yellow (the Eastern Front's
"under-pan"); the 1942 **yellow fuselage band** (round the rear body at y -7.6 to -8.4) and
**yellow underwing tips** (x 15.5 out) added or instead; no marks.

## What differs from the game

A new plane: the game has no Ju 87, so every value below is the owner's to approve.

## Game values (proposed)

Scaled values use `PlaneScale` (`planes.md`, The scale).

| Field | Game today | Proposed | Basis | In the game |
|---|---|---|---|---|
| `id`, `name` | | `ju87d`, "Junkers Ju 87D-1" | #246 | |
| `nation`, `role`, `year` | | Germany, Fighter, **1942** | the roster; an attack plane flies like a fighter | hangar page 1940-42 |
| `top_mph` | | **255** | 410 km/h at 4,100 m [1][3] | 163 u/s; dive limit 262 u/s (408 mph) |
| `climb_fpm` | | **1,500 (est.)** | a clean initial climb between [6]'s 1,575 at sea level and [5]'s 1,350 average to 13,500 ft; [1]'s 820 average is likely at full load | 9.5 u/s |
| `stall_mph` | | **76 (est.)** | about 85 mph clean at a light weight, less the game's 11% for factory flaps (`upgrade.flap_stall`), as the Hurricane's; equal to [6]'s light landing-configuration stall (123 km/h) | 49 u/s |
| `turn_s` | | **22 (est.)** | heavier and lower-powered than the fighters: wing loading 152 kg/sq m (31 lb/sq ft) at [6]'s standard 4,835 kg on 31.9 sq m, 0.13 hp/lb (Hurricane 25 lb/sq ft, 0.16 hp/lb); [6]'s 22.2 s at sea level (a game's figure); the game's fighters are 16-18 s, its bombers 28-34 s | 73 deg/s at its best turn speed (119 u/s) |
| `endurance_h` | | **2.25** | 2 h 15 min, Rechlin [1] | a 600 s tank at full throttle |
| Dive brake speed (new) | | **335 mph** | Brown [7][8]; the limit 373 mph | 215 u/s held in a braked dive |
| `pitch_rate_deg_s` | | 60 | fighters | |
| `engines` | | 1 | | |
| `guns[0]`, `guns[1]` | | **MG 17:** Rifle, **1,200 rpm**, **1,000 rounds (est.)**, `side_u` **-5.0, 5.0**, `Mount::Fixed`, `barrels` 1 | [9]; rounds [6]; places traced [19] | 40 rounds and 40 damage a second; 50 s of fire |
| `guns[2]` | | **MG 81Z:** Rifle, **3,000 rpm**, **2,000 rounds**, `side_u` 0, **`Mount::Dorsal`**, `barrels` **2** | the middle of 2,800-3,200 [10]; the books' 2,000 [11]. **Silent until REAR GUNNER is bought** (owner) | 40 s of fire, about 80 s in 0.6 s bursts |
| `gun_count` | | 3 | | |
| `bomb_lb`, `bombs` | | **1,102, 1** (one SC 500) | Bombs above; the mixed load is an open question | blast 44.5 u, 89 damage |
| HP | | engine 40, each wing 40, fuselage 60, tail 30 (as the other fighters); the rear gunner 3 wounds once bought | the brief: HP as the fighters | |
| `size` | | **1.2 (est.)** | its model is 34.8 x 28.1 u against the P-36A's 29 x 22 u (size 1.0): the square root of the area ratio is 1.24; the owner kept the Hurricane at 1.0 where the same rule gave 1.08 | |
| `ceiling_ft` | | 0 | its real 24,000 ft since #259 (it was the game's 30,000 ft) | |
| `model` | | a new `ModelId` (Ju87) | | |
| Flaps | | **Factory** | the Junkers double wing [1]: `ju87d` joins `factory_flaps()` | |

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names as in
`core/upgrades.cpp`'s table (24 characters at most).

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `2 x 20 MM MG 151 (D-5)` | R | The D-5's two MG 151/20 in place of the MG 17s [1][2]: entries 0 and 1 become Cannon20, **700 rpm** (the MG 151/20's 600-750 [12]), **500 rounds a gun (est.**, none found), same places. About 23 rounds and 187 damage a second. *Alternative:* `2 WB 81 GUN PODS` (R, the D-1's WB 81A pods, three MG 81Z each [2]: two entries of 6 barrels), but it takes the wing bomb racks. |
| Engine | `JUMO 211P ENGINE` | R | The Jumo 211P: 1,500 PS for take-off, 1,410 PS at 4,300 m, flown on a production D-3 [2] and in the D-8's table [2]; the game's engine upgrade (about +10% speed, +13% climb) is about that. |
| Fuel | `2 x 300 L DROP TANKS` | R | The D's two 300 L drop tanks: 2 h 15 min to 4 h [1]; fixed, as every game tank (the game's fuel upgrade gives +40-50%; the real gain was +78%). |
| Armour | `EXTRA ARMOUR (D-3)` | R | The D-3's ground-attack armour: the 2-inch armoured windscreen, 8 mm chrome-nickel steel on the cockpit sides, more round the gunner's head, 5 mm under the oil cooler, plates round the centre tanks [2]. |
| Bombs | `1 x 1000 KG BOMB` | R | The SC 1000, the D-1's usual centre bomb [2]: 1 x 2,205 lb, a blast of 56 u and 112 damage. *Alternative:* `SC 1800 BOMB (OVERLOAD)` (R, 1 x 3,968 lb [1][2], short range: in reality it often meant leaving the gunner behind). |
| Rear gunner | `REAR GUNNER (MG 81Z)` | R | The radio operator's MG 81Z in the GSL-K 81 mount [1][2]: `guns[2]` above (Rifle, 3,000 rpm, 2,000 rounds, `Mount::Dorsal`, 2 barrels). Owner's decision: its own row, its own price, shown only on planes that carried one; silent until bought. |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger ammo boxes: 1,500 MG 17 rounds a gun (whether they cover the rear gun: Open questions). |
| Flaps | Factory | | The Junkers double wing's flaps [1]. |

## The reference drawing

- **Traced from** the CC BY-SA Commons three-view of the Ju 87B-2 [19], scaled so the span is the
  real 13.8 m: **34.83 u** (48.29 source px a u). The traced length is **28.1 u (36 ft 6 in, 11.1
  m)**, the height in flight, wheels to fin top, **10.8 u (14 ft 1 in)**.
- **The D's own shapes** come from the wartime Ju 87D silhouette [20] and photos [21][24]: the lower,
  shorter canopy ending in the gunner's lens mount and the MG 81Z, the smaller oil-cooler scoop
  under the nose (the B's deep chin radiator is gone), and the two coolant radiators under the
  centre section (est. from the silhouette and photos). Both sources draw the fuselage datum level,
  so the side view is in flight, the fixed gear down. The silhouette agrees with the trace in plan
  and side to about 0.3 u; its front view shows the gull a little deeper and its gear about 0.6 u
  further out (low-resolution).
- **The gull:** the outer wing traced at 8.5 degrees of dihedral (published 8 [22]); the centre
  section's mid-line droops about 10 degrees (published 12 [22]; the B-2 drawing shows it flatter,
  the D silhouette deeper) to the crank at the gear legs, x 4.0 u.
- **Origin:** x 0 on the centreline, y 0 at mid-length (spinner tip +14.08, rudder -14.00), z 0 at
  mid-fuselage (belly -1.57, canopy sill 1.92; the spinner axis at z 0.41).
- **The block plan** (`reference.txt`; its comments give each tapered block's end sections and the
  wing stations for `wing_panel`):
  - **Engine:** spinner, nose cowl, cowl to the firewall (y 6.9), the oil-cooler scoop, exhausts.
  - **Fuselage:** the centre fuselage, the two radiators, the gear legs, spats and wheels (fixed
    gear, as the P-26A's spats), the MG 81Z.
  - **Cockpit:** the pilot's hood, the gunner's hood, the pilot and the gunner (as the Blenheim's
    turret, the gunner is not a model part).
  - **LeftWing, RightWing:** the centre section (root to crank), three outer panels and the tip a
    side, and the dive brakes under the outer leading edge (x 4.6 to 9.6).
  - **Tail:** rear body, tail cone, fin, a separate rudder block (for its yellow), the tailplane and
    the tailwheel.
- **The radiators are Fuselage, not Engine:** an Engine block under the wings would turn hits there
  into engine hits (`core/hitbox.cpp`), as the Hurricane's radiator decision.
- **Optional:** the aerial mast and the tailplane struts are drawn as lines; at sprite sizes they
  would be stray pixels (the Hurricane's mast was left off).

## Open questions

1. **The sub-variant:** the D-1 (recommended), or the D-3 (the most numerous; its armour then is
   standard and the armour row needs another fit)?
2. **The length:** the traced 11.1 m (28.1 u; two drawings agree, as do [4][5]'s 11.1 m), or [1]'s
   11.5 m (29.5 u)?
3. **The dive brake speed:** 335 mph (recommended), 350, or the 373 mph limit?
4. **The dive limit:** the game's 1.6 x top (408 mph), above the real 373 mph limit, or a per-plane
   limit for the Ju 87 (373 mph, 239 u/s)? (Flight, the main session's.)
5. **The dive angle:** the game's dives stop at 40 degrees; the Stuka dived at 60-90. Does a steeper
   dive come with the brakes, or does it stay at 40? (Flight, the main session's.)
6. **The rear gun's arc:** the bombers' dorsal arc (120 degrees each side, level or above), or the
   real 45 degrees each side, up 60, down 15 (a per-plane arc; `wof-npc` and the main session)?
7. **The rear gun's rounds:** 2,000 (the books, recommended), 1,700 (two manuals' 850 a gun), or
   1,000?
8. **The MG 17's rate:** 1,200 (the real unsynchronised wing guns, recommended), or the game's 1,000
   (est.) of the other MG 17s?
9. **The bombs as built and the mixed load:** the SC 500 alone (recommended), a second bomb type,
   3 x SC 250, or a "total" bomb (Bombs, a to d)?
10. **The (est.) values:** climb 1,500 ft/min, stall 76 mph, turn 22 s, `size` 1.2, MG 17 rounds
    1,000, gun offsets ±5.0 u.
11. **Ammo boxes and the rear gun:** do the ammunition upgrades (+50%, double) cover the MG 81Z?
12. **The ceiling:** the game's 30,000 ft, or its real 24,000 ft (`ceiling_ft`, as the F-22 has its
    own)? *Answered by #259 (owner, 2026-12-05): its own real ceiling, as every plane's.*
13. **The paint:** RLM 70/71 over 65 (recommended), winter white, or desert; the yellow nose all
    round or only underneath; the rudder; the 1942 band and underwing tips; the spinner red, yellow
    or RLM 70?
14. **Enemy Ju 87Ds:** when the enemy flies it, does its rear gunner fire, and does it dive-bomb or
    fight as a fighter (AI, `wof-npc`)? *Settled (owner, 2026-12-04/05): its rear gunner fires; it
    makes for your base at its approach height (above) and fights once provoked (`flight.md`, Enemy
    attack planes).*

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** T3 (1939-43): wide outlined crosses on both fuselage sides (2.27 u, est., at y -5.60) and
  under the wings (3.15 u, est., outboard of the crank, clear of the dive brakes), narrow ones on
  top (2.52 u, on the outer wing); a wide cross on the fin, ahead of the rudder (2.15 u, est.).
  **Never a swastika.**
- **Spinner:** RLM 70 {40, 50, 38} (est.).

## Sources

1. [Wikipedia: Junkers Ju 87](https://en.wikipedia.org/wiki/Junkers_Ju_87) (Design, Ju 87 D, and the Specifications (Ju 87D-1) from *Warplanes of the Third Reich*)
2. [Уголок неба (airwar.ru): Junkers Ju 87D](http://www.airwar.ru/enc/bww2/ju87d.html) (Jumo 211J and 211P ratings, D-1 and D-3 armour, the GSL-K 81's arcs from NII VVS, D-1 bomb loads, the D-8 table)
3. [HistoryOfWar: Junkers Ju 87 Stuka](https://www.historyofwar.org/articles/weapons_ju87.html) (Specification D-1)
4. [Warbirds Resource Group: Ju 87D specifications](https://warbirdsresourcegroup.org/LRG/luftwaffe_junkers_ju87_specifications_ju87d.html)
5. [Junkers Ju 87B and D Series Technical Information](https://www.geocities.ws/pentagon/2833/luftwaffe/closesupport/ju87/ju87data.html)
6. [IL-2 Sturmovik: Great Battles, Ju 87 D-3](https://il2sturmovik.com/museum/sturmoviks/ju-87-d-3/) (a game's specifications: used only as estimates)
7. [PPRuNe: Dive-bomb mechanism](https://www.pprune.org/776857-post3.html) (quoting Eric Brown, *Wings of the Luftwaffe*, 1987, on the Ju 87D)
8. [Military Times: Screaming bird of prey](https://www.militarytimes.com/news/your-air-force/2018/06/20/screaming-bird-of-prey-how-the-ju-87-stuka-exceeded-its-life-span-and-carried-the-luftwaffe-through-wwii) (Brown quoted)
9. [Wikipedia: MG 17 machine gun](https://en.wikipedia.org/wiki/MG_17_machine_gun)
10. [Wikipedia: MG 81 machine gun](https://en.wikipedia.org/wiki/MG_81_machine_gun)
11. [IL-2 forum: Stuka rear gunner ammo](https://forum.il2sturmovik.com/topic/13426-stuka-rear-gunner-ammo) (books against D-series manuals; a forum, so unverified)
12. [Wikipedia: MG 151 cannon](https://en.wikipedia.org/wiki/MG_151_cannon)
13. [Military Machine: Ju 87D](https://militarymachine.com/ww2-aircraft/ju-87d)
14. [Encyclopaedia Romana: Ju 87 camouflage](https://penelope.uchicago.edu/encyclopaedia_romana/luftwaffe/ju-87camouflage.html)
15. [Encyclopaedia Romana: Luftwaffe colours](https://penelope.uchicago.edu/encyclopaedia_romana/luftwaffe/colors.html)
16. [Ghost Bombers: wartime notices on German markings](https://ghostbombers.com/markings/misc2.html)
17. [Air International, July 1979, "Model enthusiast", via Aviadejavu](https://aviadejavu.ru/Site/Arts/Art6962.htm) (Ju 87R S2+MR, 7./StG 77, Balkans, April 1941)
18. [Cartalana: Ju 87 profiles](https://www.cartalana.com/023-04.php) (Ju 87B-1 of 6./StG 77, Balkans, spring 1941)
19. [Wikimedia Commons: Junkers Ju 87B-2 three-view](https://commons.wikimedia.org/wiki/File:Junkers_Ju_87B-2_Stuka.svg) (CC BY-SA 3.0, Kaboldy)
20. [HistoryOfWar: plans of the Junkers Ju 87D](https://www.historyofwar.org/Pictures/pictures_ju_87D_plans.html)
21. [Wikimedia Commons: Junkers Ju 87G-2, RAF Museum London](https://commons.wikimedia.org/wiki/File:Junkers_87_D_G-2,_RAF_Museum_London.jpg) (CC BY-SA 4.0)
22. [IL-2 forum: Ju 87D question](https://forum.il2sturmovik.com/topic/469-ju-87d-question/) (quoting Robert Jackson, *Legend Ju 87 Stuka*, p. 14: 12 and 8 degrees)
23. [Modeling Madness: Ju 87D decal review](https://modelingmadness.com/scott/decals/ss48719.htm) (a D-1 of StG 2, Russia, 1942; "the typical yellow bands")
24. [Wikimedia Commons: Bundesarchiv Bild 101I-646-5188-17, Ju 87s over Russia](https://commons.wikimedia.org/wiki/File:Bundesarchiv_Bild_101I-646-5188-17,_Flugzeuge_Junkers_Ju_87.jpg) (CC BY-SA 3.0 DE)
25. [Alfred Price, "The Rise and Demise of the Stuka", *Air Power Review* vol. 3 no. 4 (RAF Centre for Air and Space Power Studies)](https://www.raf.mod.uk/what-we-do/centre-for-air-and-space-power-studies/aspr/apr-vol3-iss4-3-pdf/) (The Attack Dive; its notes 3-7: interviews with Helmut Bode, Helmut Mahlke and Otto Schmidt)
26. [IL-2 forum: Conversations with a Stuka pilot](https://forum.il2sturmovik.com/topic/10768-conversations-with-a-stuka-pilot/) (a transcription of Paul-Werner Hozzel's 1978 talk at the National War College; StG 2 at Stalingrad, 1942)
27. [Thomas Hajewski, "The Stuka Story", *Air Force Magazine*, May 1987](https://www.airandspaceforces.com/article/0587stuka/) (the Neuhammer exercise, 15 August 1939)
