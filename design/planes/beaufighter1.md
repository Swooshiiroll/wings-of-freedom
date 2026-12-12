# Bristol Beaufighter Mk IF (`beaufighter1`)

Researched by `wof-plane`, dispatch 1, 2026-12-04, for #246 (`aircraft_roster.md`, Phase 3: the
fighters of 1940-42). **Step 6 of the UK line, a twin you fly:** one engine out halves the power
(owner). The owner approved it on 2026-12-04 (Owner's decisions, below), and the model was built in
the second dispatch. Numbers marked **(est.)** are estimates. Bracketed numbers are the sources at
the end.

## Owner's decisions (2026-12-04)

Approved in #246 ("everything is good"): the Game values and Upgrades tables below with every
recommended pick, and:

- **Z1, the day fighter without radar,** in the 1940 camouflage of the Hurricane I and Spitfire I
  (No. 252 Squadron): Dark Earth and Dark Green over Sky. Not the night fighter's black.
- **Stats:** top **323 mph**; climb **1,850 ft/min**; stall **78 mph** (Z2, the flaps-down figure,
  counting its factory flaps); full circle **24 s** (est.); endurance **6.4 h** (est.); **2
  engines**; pitch rate 60°/s (a fighter's); year **1940**; no bombs as built; flaps from the
  factory (`factory_flaps`).
- **Hit size and HP by area (C1):** `size` **1.5**; each wing **60**, fuselage **90**, tail **45**
  (a fighter's 40 / 60 / 30 times 1.5); each engine **40** (a fighter's), not the proposed 50 / 70 /
  100 / 45.
- **Guns** as proposed, ten in four entries: the Hispanos as two pairs, `{Cannon20, 1,300
  rounds/min, 120 rounds, ±1.13 u, barrels 2}`; the four starboard Brownings `{Rifle, 4,600, 4,000
  (est.), +13.74 u (est.), barrels 4}`; the two port Brownings `{Rifle, 2,300, 2,000 (est.), -13.36
  u (est.), barrels 2}`. The 60-round drums only (no spare drums), 1,000 rounds a Browning (est.).
  **No rear gun** (the Mk IF's observer had none), so no REAR GUNNER row.
- **Upgrades:** Guns `BELT-FED HISPANOS` (R: entries 0 and 1 from 120 to 480 rounds a pair, rate
  and places unchanged); Engine `HERCULES VI (MK VIF)` (R); Fuel `SLIPPER TANKS (MK IC)` (R);
  Armour `SEAT ARMOUR PLATE` (F); Bombs `2 x 250 LB BOMBS (VIF)` (R: two 250 lb); Flaps: Factory.
- **C8, the game's red spinners** (`kSpinnerColour`), not the real dark ones.
- **The smaller questions** take the recommended values: 323 mph (not 321), the length 41 ft 4 in,
  the Emoscopes tailplane (15.5 u), pitch rate 60°/s.
- **Not in this dispatch (the main session's):** one engine out halving a twin fighter's power, and
  the panel's two tach and oil needles.

**2026-12-05,** from the paint pictures and the report: the paint is **row (a)**, with the rings.
The owner asked for more images to settle **the nose** (round, or the flat cap the two traced outlines
first gave): they settle it, and the nose is now built to them (The nose, below).

### The nose (settled 2026-12-05)

The two traced outlines disagreed: the plan's nose ran out to y 15.82, past the spinners, while the
Mk.I(F) side profile kept everything ahead of the cowlings within the spinners' height. **The plan's
nose is the TF X's AI Mk VIII "thimble" radome:** the Emoscopes drawing's main views are the TF X
(this file, The reference drawing), and its own nose insets show both noses, the thimble and the Mk IF
night fighter's plain round nose with the AI Mk IV arrowhead aerial [19]. The Mk IF has the plain nose
(the day fighter without the aerial).

- **Where it ends:** the plain-nose inset, laid on the Mk.I(F) profile by its canopy frames and side
  window (they fall within 0.2 u of each other), puts the round cap's **tip at y 14.2, z -0.77, about
  level with the cowlings' fronts** (y 14.25-14.3), its joint line at y 13.15, z -1.81 to 0.37 (2.2 u
  deep, the plan's ±1.18 u wide). Behind the near cowling, it stays inside the side outline.
- **The photographs agree:** a Mk Ic at the National Museum of the USAF, from ahead and the front
  three-quarters (2009, 2017), and the same aircraft as A19-43 (2022) [23][24]; an RAAF Mk IC in flight
  [25]; No. 252 Squadron's R2198 (IWM CH 3149) [17]; and a museum nose section from the side [26]: the
  nose is a **round, blunt dome**, about as deep as the cowlings, ending about level with their fronts,
  the propellers well ahead of it.
- **One drawing differs:** the aviastar three-view [20] has the nose 1.3 ft behind the spinners (y
  about 14.9); the Emoscopes inset and the photographs are taken over it.
- **The reference** is changed to match (`reference.txt`: the plan's nose outline and the nose blocks,
  a line for the cap hidden behind the cowling, and a header note); the earlier one is
  `reference-old.txt` and `reference-old.png`, beside it.

### The model as built

Transcribed from the reference's block plan at 1.3 ft per u and checked against it
(`--model-views`, scale 12, half 26, overlaid with `tools/plane-ref/draw.ps1`): the outlines agree
in all three views. **44.5 u across (57 ft 10 in), 31.8 u long (41 ft 4 in), 8.5 u from the
nacelles' bottoms to the fin top**, level, gear up; **two sprite cells** (`model_cells`), as the
Blenheim I. **80 blocks:** 52 for the shape and 28 of paint (the Sky plates, the patches, the
bands), left off the damage wireframe.

- **The fuselage** is the plan's sections, each sloping in from its full width at the bottom to a
  narrower top (the front view's oval, in the game's blocks): the forward fuselage full width to
  z 0.75 and a sloped deck to 1.73 under the canopy, the nose rising from its rounded cap to the
  foot of the windscreen (1.0 at y 12.4, so it stays under the cowlings' line seen from the side),
  the fuselage behind the canopy as tall as it, its belly rising aft, and the rear fuselage tapering
  to the tail.
- **The nose cap** is round (The nose, above): from the nose's joint at y 13.15 (±1.18 u, z -1.82
  to 0.38) in two tapers to its tip at y 14.2 (z about -0.72), about level with the cowlings' fronts.
  (Built first, on 2026-12-04, as a flat cap out to y 15.82, before the two outlines' disagreement
  was settled.)
- **The canopy** (`Cockpit`) is the hood and the windscreen sloping to the nose; **the observer's
  cupola** is three crossed glass blocks, the fuselage's (Fuselage), so side hits there aren't the
  pilot's.
- **The engines:** the left one `Engine`, the right `Engine2`. Each Hercules is the plan's round
  cowling as crossed boxes (as the Blenheim's), a dark engine face, the red spinner, the nacelle's
  fairing over the wing in three tapers to its point at y 3.61, and the gear bay under the wing in
  two, narrower below (the front view's), its end rounded at y 3.9.
- **The wing:** the flat centre section, the outer wing with its 6.3° dihedral (0.45 u thick at the
  tip, as thin as a wing slab may go and still show), the rounded tip in two steps, and the root
  fillet (Fuselage) blending into the fuselage at the trailing edge. The oil-cooler intakes in the
  outer wings' leading edges (0.37 u) are left off: under a pixel at any size.
- **The tail:** the flat tailplane and its rounded tips; the fin and rudder in five pieces (0.4 u
  thick) up the curved leading edge to the rounded top, and the rudder's lobe under the tail.
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): Dark Earth and
  Dark Green over Sky, the game's red spinners. No ID marks and no theatre or unit marks; the marks
  described below are no longer built (their code is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **The paint:** Dark Earth {116, 95, 70} and Dark Green {72, 72, 55} block by block (the nose
  green, the forward fuselage earth, the fuselage behind the canopy green, then earth, the rear
  fuselage green, the fin green; the cowlings green, the nacelles earth; the wings earth inboard to
  port and green to starboard, swapping at each panel, with a patch across the centre section and
  the outer wing; the tailplane earth to port, green to starboard); **Sky** {187, 201, 165} as plates
  under the wings, the fuselage, the cowlings and the gear bays, stopping 0.15 u short of every edge
  so they never show from above; glass canopy and cupola; the UK's **three rings round the rear
  fuselage from y -4.0 back** (red, white, blue, 1.2 u each), following its sloped sides, reaching
  0.08 u under it. At the full sprite size, level, all three show at every heading but 180°.

**Hits** follow the blocks: the wings reach 22.25 u a side, from y 1.24 to 10.15; the engines are
out on the wings, from 5.13 to 8.66 u from the middle, along y 3.61 to 15.9 (a round from a side
meets the near nacelle there while that wing stands); the body runs from the rudder (y -15.9) to the
nose cap (14.2), with no engine in it; the pilot from y 5.19 to 11.7 (his canopy with the margin);
behind y -4.0 the tail. `size` 1.5 and the gun offsets are as approved (the area rule gave 1.49).
The dashboard's damage diagram draws both nacelles, each shaded by its own engine.

**The paint pictures:** `out/agents/plane/paint-beaufighter1.png` (not committed): (a) the default
with the rings (the owner's pick), (b) without them, each at headings 0, 56, 90, 135 and 225 over the
farmland beside the He 51B, Ar 65E and Bf 109B, every plane at its own size; redrawn on 2026-12-05
with the round nose.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/beaufighter1/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 12`, `half 26` (so dispatch 2
uses `--views-scale 12 --views-half 26`). `reference-over-sources.png` beside them lays the traced
drawing over the reference.

## Which Beaufighter I to fly

The **Mk IF**, the Fighter Command version: two Bristol Hercules XI radials, **four 20 mm Hispano
cannon** in the lower nose fed from 60-round drums that the observer changed by hand [1][4][9], and
**six .303 Browning** in the wings, four in the starboard wing and two in the port (the landing light
takes the other two places) [1][3][9]. The first 50 Beaufighters had the cannon only; the wing guns
came from the 51st [1][3][5]. The cannon went over to belt feed in September 1941 [4], which makes it
the guns upgrade below.

- **In service:** the first deliveries from 27 July 1940 [5]; the first production aircraft reached
  Tangmere on 12 August 1940, and Nos. 25, 29, 219 and 604 Squadrons on 2 September [1]; No. 29
  Squadron flew the first patrol on the night of 17/18 September [4] (a 1943 caption says No. 29 got
  its Beaufighters in November 1940 [18]). **Year 1940**, on the hangar's 1940-42 page.
- **Built:** 529 Mk IF new [9] (557 in [3]); 915 Mk I of all kinds [2].
- **Radar:** most Mk IF night fighters had AI Mk IV, with its arrowhead aerial on the nose and dipoles
  on the wings [5][9]; No. 252 Squadron flew Mk IFs by day with no radar [1].

**Recommended: the day fighter, without radar,** as the first Mk IFs came to the squadrons in
autumn 1940 and as No. 252 Squadron flew them in 1941 [15][16][17]. Why:

- **The game is flown by day,** on strikes over farmland. The Beaufighter flew most of its war by day
  (Coastal Command, the Mediterranean) [1][3]; the night fighter's black was a finish for the dark.
- **It matches the UK line:** the Hurricane I and Spitfire I already wear the 1940 day camouflage
  over Sky (`planes.md`), approved from pictures.
- **No radar aerials** to model (thin rods that would only make stray pixels at sprite size).

The alternative, **the night fighter in overall black**, is the famous Blitz Beaufighter
(Colours, below). Both schemes can go on the owner's paint pictures.

## Specs

| Figure | Value | Sources, and disagreements |
|---|---|---|
| Span | **57 ft 10 in** (17.63 m) | [1][2][3][5] |
| Length | **41 ft 4 in** (12.60 m) | [2] (the Mk I); [1] (its TF X table). **41 ft 8 in** for the Mk IF in [3], "typical" in [8]; 12.7 m in [5]. Both drawings used trace shorter, 39.9-40.8 ft spinner to rudder (The reference drawing, below) |
| Height | **15 ft 10 in** (4.83 m), on its wheels | [1][2][5]. Level, gear up, nacelle bottom to fin top, it traces at **11 ft 0 in** (8.5 u) |
| Wing area | **503 sq ft** (46.7 m²) | [1][9]; 46.8 m² in [5] |
| Dihedral | centre section flat; outer wings **6.3°** (traced) | 5° in [9]; traced from the front view of [19] |
| Weights | empty **13,800 lb** (Mk I and II) [8]; 6,120 kg (13,490 lb) [5]. Loaded **"up to 20,800 lb"** [6][7]; 9,048 kg (19,950 lb) [5]; maximum 21,100 lb [2] | Wing loading about 41 lb/sq ft (20,800 lb on 503 sq ft) |
| Engines | **2 × Bristol Hercules XI**, 14-cylinder sleeve-valve radials, **1,500 hp** each on 100 octane | 1,500 hp [3][4]; 1,560 hp [2]. The first production aircraft had the Hercules III, 1,400 hp [5][9] (the table in [5] gives 1,670 hp; [8] gives the Mk I the Hercules III at 1,650 hp) |
| Propellers | de Havilland three-blade constant speed, **12 ft 9 in** | [9] |
| Top speed | **323 mph at 15,000 ft** | [6][7]; 520 km/h (323 mph) [5]. Also **321 mph at 15,800 ft** [3]; 320 mph [2]; "312 mph typical, 330 mph fighter marks" [8]. Lower: 309 mph at 15,000 ft, a loaded Hercules III aircraft [1]. Higher: the first prototype's 335 mph at 16,800 ft "without much of its equipment" [1][4] |
| Climb | **1,850 ft/min** (initial) | [6][7]; [8] (no mark given). 10.1 m/s (1,988 ft/min) [5] |
| Ceiling | **28,900 ft** | [6][7]; 26,500 ft [3][8]; 9,382 m (30,780 ft) [5]. Since #259 the game uses each plane's own ceiling (it was 30,000 ft for every plane) |
| Stall | **no Mk IF figure found.** The TF X's: **104 mph** flaps and wheels up, **80 mph** down [10] (its all-up weight given there: 22,100 lb). Scaled to the Mk IF's 20,800 lb (stall goes with the square root of weight): **101 mph clean, 78 mph flaps down (est.)** | [10] |
| Range | **1,170 miles at 182 mph** at 5,000 ft [3]; **1,500 miles at 194 mph** [6][7]; 1,830 km (1,137 miles) [5]; 1,500-1,750 miles "with additional wing tanks" [2]; 1,540 miles [8] | |
| Endurance | **6.4 h (est.):** 1,170 miles at 182 mph [3]. Or 7.7 h from [6][7] | |
| Cannon | **4 × 20 mm Hispano Mk I**, in the lower nose, **60-round drums** changed by the observer [1][4][9]; **60 rounds a gun** [8]. **About 650 rounds/min (est.)**: 600-750 [12], the game's value for the Spitfire IB's Hispanos | 240 rounds a gun in [11], a model maker's page: the belt-fed later marks' figure [1]. How many spare drums the observer had: no source found |
| Machine guns | **6 × .303 Browning**, four in the starboard wing, two in the port [1][3][9], from the 51st aircraft [1][3][5]; **1,150 rounds/min** each [13]; **1,000 rounds a gun (est.)** | The rounds: only [11] (and the same maker's other pages) gives one, 1,000 a gun; no handbook found |
| Observer's gun | **none on the Mk IF** | [3] gives a rear-firing Vickers K on the observer's canopy with the Mk VI (1941-42); [1] lists "1 × manually operated .303 Browning for the observer, if fitted" for the TF X; [8] lists "one .303 in. Vickers K aimed by observer" for no mark. [3][9] list no rear gun for the Mk I |
| Bombs | **none** | The Mk VIF's racks took two 250 lb bombs [3] |
| Flaps | **from the factory:** hydraulic flaps between the fuselage and the ailerons | [1][9] |
| Crew | 2: pilot; observer and radar operator (who changed the drums) | [1][4] |
| Handling | heavy on the controls; some could not stay up on one engine unless the dead propeller was feathered, and some came without feathering gear [1]; "difficult to fly, especially on one engine" [4] | The owner's twin rule: one engine out halves the power |

## Colours

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

Historical, with **no national insignia** (owner, 2026-12-04): no roundels, fin flash, serials or
squadron codes; the day fighters' Sky band round the rear fuselage [15] gives way to the UK's ID
mark, below.

- **Day fighter (recommended): Dark Earth and Dark Green over Sky.** Sky was ordered for the
  undersides of all Fighter Command aircraft on 6 June 1940 [14], before the first Beaufighters were
  delivered. The IWM photos of No. 252 Squadron's Mk IFs R2153 and R2198, early 1941, show the
  two-tone camouflage above and the pale undersides [15][16][17]. Screen values, the Hurricane's
  and Spitfire's (`planes.md`): Dark Earth {116, 95, 70}, Dark Green {72, 72, 55}, Sky {187, 201,
  165} (BS 381C 450, 641 and 210 [21]).
- **Night fighter (the alternative): overall black.** The night fighter squadrons of winter 1940/41
  "adopted an all-over finish of black 'night' paint" [14]; "all-black painted Beaufighters acted as
  night interceptors" [2]. The matt "Special Night" (RDM2) finish. A No. 29 Squadron Mk IF in it over
  fields by day: [18]. Screen value: the game's Night {40, 43, 47} (BS 381C 642, the Blenheim's), or
  a little darker for the matt RDM2.
- **Not proposed:** Coastal Command's later Dark Green and Ocean Grey over Medium Sea Grey, the
  Middle East's Dark Earth and Middle Stone over Azure, the 1942-43 night fighters' Medium Sea Grey
  and Dark Green.
- **On the blocks** (a suggestion for dispatch 2): each block one colour, the two upper colours
  alternating block by block as on the Hurricane (the cowlings one colour, the nacelle fairings the
  other, the wings in broad patches), Sky plates under the wings, nacelles and fuselage, stopping
  short of the edges so they never show from above. Glass on the pilot's canopy and the cupola.
- **Spinners:** dark in the photos [16]; every model in the game has the red spinner
  (`kSpinnerColour`), as every UK plane does today.

**The UK's rings:** three bands round the rear fuselage, red in front, **1.2 u each**, as every UK
plane: **from y -4.0 back to -7.6** (red -4.0 to -5.2, white to -6.4, blue to -7.6), the same place
as the Blenheim I's. That is behind the observer's cupola (which ends at -1.49) and well ahead of the
fin (from -9.44), where the fuselage is 2.9 to 1.9 u wide and 4.1 to 3.4 u deep; on the fuselage only,
nothing on the wings (owner, 2026-12-04, for every UK plane).

## Game values (proposed)

A new plane: `planes.cpp` has no entry for it, so every value is the owner's to approve. Game units
from the scale (`planes.md`): 0.641 u/s per mph, turn × 4.44, 0.00636 u/s per ft/min, 266.67 s of tank
per hour.

| Field | Game today | Proposed | In game units | Basis |
|---|---|---|---|---|
| `id`, `name` | | `beaufighter1`, "Bristol Beaufighter I" | | #246 |
| `nation`, `role`, `year` | | UK, Fighter, **1940** | hangar page 1940-42; UK line step 6 | [1][5] |
| `top_mph` | | **323** | 207 u/s; dive limit 331 | [5][6][7]; or 321 [3] (206 u/s) |
| `climb_fpm` | | **1,850** | 11.8 u/s | [6][7][8] |
| `stall_mph` | | **78 (est.)** | 50 u/s | the TF X's flaps-down 80 mph [10] at the Mk IF's weight, counting its factory flaps (as the Spitfire I's real flaps-down 64). Or **90 (est.)**: the 101 mph clean stall less the game's 11% for flaps (the Hurricane I's way) |
| `turn_s` | | **24 (est.)** | 67°/s at its best turn speed (151 u/s) | no measured figure. The Bf 110C research's rule: the Spitfire I's 17 s × √(wing loading 41 / 24 lb/sq ft) × √(power loading 0.17 / 0.153 hp/lb) = 23.5 s. Between the fighters (16-18 s) and the bombers (28-34 s) |
| `endurance_h` | | **6.4 (est.)** | a 1,707 s tank at full throttle | 1,170 miles at 182 mph [3]; or 7.7 h [6][7] (2,053 s) |
| `pitch_rate_deg_s` | | 60 | | fighters' (bombers' 30) |
| `engines` | | **2** | one out halves the power | owner |
| `guns[0]` | | `{Cannon20, 1300, 120, -1.13, Fixed, 2}` | | the port pair of Hispanos: 2 × 650 rounds/min (est.) [12], 2 × 60 rounds [8]; ports at x -1.0 and -1.26 (traced) |
| `guns[1]` | | `{Cannon20, 1300, 120, +1.13, Fixed, 2}` | | the starboard pair |
| `guns[2]` | | `{Rifle, 4600, 4000 (est.), +13.74 (est.), Fixed, 4}` | | the four starboard Brownings: 4 × 1,150 [13], 4 × 1,000 rounds (est.) [11]; at x 12.5-15.0 (est., from [20]'s front view) |
| `guns[3]` | | `{Rifle, 2300, 2000 (est.), -13.36 (est.), Fixed, 2}` | | the two port Brownings, at x -13.0 and -13.7 (est., [20]) |
| `gun_count` | | 4 (ten guns) | | the owner's rule: at most four entries, each standing for its guns at their combined rate and rounds; the hangar counts the barrels |
| `bomb_lb`, `bombs` | | 0, 0 | | none as built; the bombs are an upgrade |
| HP | | **engines 50 each, each wing 70, fuselage 100, tail 45 (est.)** | enemies' engines 31 | Open questions 8 |
| `size` | | **1.5 (est.)** | | its model is 44.5 × 31.8 u against the P-36A's 29 × 22 u (size 1.0): the square root of the area ratio is 1.49 (the rule that gives the F-22's 1.6). Open questions 9 |
| `ceiling_ft` | | 0 | | was the game's 30,000 ft; its own since #259 |
| `model` | | a new `ModelId` (Beaufighter) | **two sprite cells** (`model_cells`) | 44.5 u across, wider than the Blenheim I (43.3 u) |
| Flaps | | **Factory** | `factory_flaps()` | [1][9] |

**The guns:** ten guns in four entries. The firepower is far beyond the other fighters': the four
Hispanos fire about 43 rounds a second at 8 damage (347 a second), the six Brownings 115 rifle rounds
(115 a second), about three times the Hurricane I's 153. But the drums empty in **5.5 s** of firing;
the Brownings last 52 s. All fixed, firing ahead; the observer has no gun (no REAR GUNNER row).

**Beside the UK's 1938-40 planes** (`planes.md`):

| | Top | Climb | Stall | Full circle | Tank | Span | Guns |
|---|---|---|---|---|---|---|---|
| Hurricane I | 316 mph | 2,610 ft/min | 70 mph | 17 s | 747 s | 30.8 u | 8 × .303 |
| Spitfire I | 354 mph | 2,895 ft/min | 64 mph | 17 s | 400 s | | 8 × .303 |
| Blenheim I (a raider) | 285 mph | 1,540 ft/min | 85 mph | 30 s | 1,493 s | 43.3 u | 1 + 1 × .303 |
| **Beaufighter IF** | **323 mph** | **1,850 ft/min** | **78 mph** | **24 s** | **1,707 s** | **44.5 u** | **4 × 20 mm, 6 × .303** |

Faster than the Hurricane at height, slower to climb and turn, with the longest tank of any fighter
and a target half again as big.

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names at most 24 characters.

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `BELT-FED HISPANOS` | R | The Hispano Mk II's belt feed, adopted in September 1941 [4] after the drums proved hard to change in the dark [1]: **240 rounds a gun** [1] (the later marks' load). Entries 0 and 1 go from 120 to 480 rounds a pair; rate and places unchanged. *Alternative:* none better: the wing guns are already there, and the 40 mm and rocket fits are later marks' |
| Engine | `HERCULES VI (MK VIF)` | R (close variant) | The Mk VIF's Hercules VI, **1,670 hp**, 333 mph at 15,600 ft [3] (+3%; the game's engine upgrade gives about +10% speed and +13% climb) |
| Fuel | `SLIPPER TANKS (MK IC)` | R (close variant) | The Coastal Command Mk IC (1941) carried 50-gallon "slipper" tanks developed for the Wellington [3] (how many, the source doesn't say). Fixed, like every game tank |
| Armour | `SEAT ARMOUR PLATE` | F | No source found for the Mk IF's crew armour beyond a bullet-proof windscreen and an armoured bulkhead on the pre-production aircraft (a search result only [22]); a field fit like the biplanes' |
| Bombs | `2 x 250 LB BOMBS (VIF)` | R (close variant) | The Mk VIF's bomb racks, two 250 lb bombs [3]; the UK's period bomb |
| Rear gunner | **left out** | | **The Mk IF had no rear gun** (Specs, Observer's gun). The rear-firing Vickers K came with the Mk VI [3]; under the owner's rule (2026-12-04: a REAR GUNNER row only on planes that carried one) the row is not shown |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger ammo boxes: 60 to 90 rounds a cannon, 1,000 to 1,500 a Browning |
| Flaps | Factory | | [1][9] |

## The reference drawing

`../WingsOfFreedom-references/beaufighter1/reference.png` (`reference.txt` beside it), at exactly 1.3
ft per u. For dispatch 2: `--views-scale 12 --views-half 26`.

- **The origin:** x 0 on the centreline, y 0 halfway along (spinners +15.9 u, rudder -15.9), z 0
  halfway up the fuselage (canopy top +2.75, belly -2.70).
- **Size:** **44.5 u across, 31.8 u long, 8.5 u** from the nacelle bottom to the fin top, level, gear
  up. The engines 13.7 u apart (17 ft 9 in, traced), the root chord 8.9 u (11 ft 7 in, traced, the
  Blenheim I's 8.9 u), the tailplane 15.5 u (20 ft 2 in, traced).
- **Traced from** the Emoscopes three-view [19] (CC BY-SA 3.0): its level **Mk.I(F) inset profile**
  for the side view (flat tailplane, no dorsal fin fillet, gear up), its plan (rotated level), and its
  front view for the widths and the outer wings' dihedral. Its scale comes from its metres bar (the
  span measures exactly 57 ft 10 in in both the plan and the front view).
- **Lengths stretched to 41 ft 4 in:** the Emoscopes drawing traces 39.9 ft (profile) and 40.5 ft
  (plan) spinner to rudder, the aviastar three-view [20] 40.8 ft; so y is stretched 2.4-3.6% to the
  documented length. Heights and widths are at the drawing's own scale.
- **Its plan and front view are the TF X** (the drawing's main subject): its dihedral tailplane is
  drawn flat for the Mk I, and its front view, drawn on the wheels, gives no heights (the side view
  does). Its plan's nose is the TF X's thimble radome too: since 2026-12-05 the reference has the Mk
  IF's round nose instead (The nose, above).
- **Checked** by laying the three traced views back over the reference (`reference-over-sources.png`):
  the outlines agree. Photos of No. 252 Squadron's Mk IFs [15][16][17] back up the shape (the flat
  tailplane, the cupola, no radar).
- **A conflict:** the aviastar plan's tailplane spans 18.4 ft (14.2 u) against the Emoscopes
  plan's 20.1 ft (15.5 u); the reference traces the Emoscopes one.

**The planned blocks** (u; "→" is the taper toward the second end):

| Block | Part | x | y | z | |
|---|---|---|---|---|---|
| spinner | Engine (left), Engine2 (right) | ±6.84 ± 0.5 | 14.25 to 15.9 | -1.24 to -0.24 | |
| cowling | Engine, Engine2 | ±6.84 ± 1.71 (5.13 to 8.56) | 10.34 to 14.25 | -2.42 to 1.01 | the Hercules face in front, gills at the back (y 11.84 to 10.34) |
| nacelle | Engine, Engine2 | 5.13 to 8.66 | 3.8 to 10.34 | -2.98 to 1.16 | the fairing over the wing narrows to a point at y 3.61 (plan); the gear bay under it ends rounded at y 3.9 |
| nose | Fuselage | ±1.18 | 12.4 to 14.2 | -2.2 to 1.0 | a round nose cap (2.2 u deep at its joint, y 13.15; the cannon ports under it), its tip about level with the cowlings' fronts; it was 12.4 to 15.82, the TF X's radome, until 2026-12-05 (The nose) |
| forward fuselage | Fuselage | ±1.82 | 4.3 to 12.4 | -2.70 to 1.73 | |
| canopy | Cockpit | ±0.9 | 5.69 to 11.2 | 1.73 to 2.75 | glass; the windscreen slopes from y 11.2 (z 1.61) to 10.4 |
| centre fuselage | Fuselage | ±1.82 | -4.0 to 4.3 | -2.67 → -1.87 to 2.55 | the belly rises aft |
| cupola | Fuselage | ±1.2 | -1.49 to 1.05 | 2.42 to 3.17 | the observer's glass bubble; Fuselage, not Cockpit, so side hits there aren't pilot hits (he has no gun) |
| rear fuselage | Tail | ±1.43 → ±0.3 | -4.0 to -13.3 | -1.87..2.22 → -0.77..1.6 | the rings on it from y -4.0 |
| fin | Tail | ±0.2 | -9.44 to -13.93 | 1.66 to 5.49 | curved leading edge |
| rudder | Tail | ±0.2 | -13.29 to -15.9 | -0.77 to 5.4 | rounded, reaching under the tail |
| tailplane | Tail | ±7.75 | -9.63 to -14.11 (tips -10.5 to -12.5) | 0.96 to 1.48 | flat, rounded tips |
| centre section | LeftWing, RightWing | 1.82 to 8.66 | 1.2 to 10.15 | -1.22 to 0.18 | flat; the trailing edge at 1.24 by the fuselage, 2.14 at the nacelle, the root fillet to 0.2 |
| outer wing | LeftWing, RightWing | 8.66 to 20.74 | 2.2..10.09 → 4.21..8.70 | -0.99..0.15 → 0.70..1.15 | 6.3° dihedral; the leading edge swept 6°; an oil-cooler intake in it at x 10.4-10.7 |
| wingtip | LeftWing, RightWing | 20.74 to 22.25 | 4.21..8.70 → 5.9..6.96 | 0.70 to 1.15 | rounded |

The guns' places are marked on the plan: the four cannon ports under the nose (x ±1.0 and ±1.26), the
starboard Brownings at x 12.5-15.0 and the port pair at x 13.0-13.7 (est., [20]), the port landing
light outboard of them.

## Open questions

1. **Day or night:** the day scheme over Sky, no radar (recommended), or the night fighter's overall
   black? Both for the paint pictures?
2. **Stall:** 78 mph (the flaps-down figure, recommended) or 90 mph (clean less the game's 11%)? No
   Mk IF figure was found; both come from the TF X's.
3. **The (est.) values:** turn 24 s; endurance 6.4 h (or 7.7 h): the longest tank of any fighter,
   2.3 times the Hurricane I's.
4. **The cannon's rounds:** 60 a gun (the drum, proposed), or more for the spare drums the observer
   changed (no source gives how many)? The belt-fed 240 is the guns upgrade.
5. **The Brownings' rounds:** 1,000 a gun rests on one model maker's pages; the Hurricane I's 334
   is the only RAF figure in the game. Keep 1,000 (est.)?
6. **The gun entries** as proposed (the cannon as two pairs, the Brownings as a four and a two)?
   Asymmetric, as the real wing guns were.
7. **Top speed:** 323 mph at 15,000 ft (proposed) or 321 mph at 15,800 ft?
8. **HP:** proposed engines 50 each, each wing 70, fuselage 100, tail 45 (est.): between a fighter's
   (40, 40, 60, 30) and the later bombers' (60, 100, 160, 60), for a fighter of three times the
   Hurricane's weight on a bomber's structure (the Beaufort's wings and tail [1]); its air-cooled
   radials a little tougher than the Bf 110C's liquid-cooled engines (that research proposes 40, 60,
   90, 40). **The three twins you fly (P-38F, Bf 110C, Beaufighter) should probably share one rule**:
   the main session's call.
9. **Hit size:** 1.5 by area (proposed), 2.0 like the bombers (the Blenheim I is its size), or 1.0
   like every fighter?
10. **Pitch rate:** 60°/s like every fighter, or less for a heavy twin?
11. **Length:** 41 ft 4 in (proposed, the drawing stretched to it) or 41 ft 8 in?
12. **The tailplane:** 15.5 u traced (Emoscopes) or the aviastar plan's 14.2 u?
13. **The red spinners** (as every UK plane), or the real dark ones?
14. **The rear gunner:** none on the Mk IF, so no REAR GUNNER row. If the owner wants the Mk VI's
    Vickers K as an upgrade anyway, it would be a later mark's fit, not this plane's.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** No. 252 Squadron's of 1941, in the RAF's dull colours: Type B on the upper wings (50 in,
  est., at x ±19.5, y 6.4), Type A under them (50 in, as IWM CH 2739 shows, before A513/41 took
  them off non-day-fighters), A1 on the fuselage's sloping sides (35 in, at y -5.0), and the 1940
  fin flash (rear edge on the hinge at y -13.29, base z 1.66).
- **Spinners:** black, Night {40, 43, 47}.

## Sources

1. [Wikipedia: Bristol Beaufighter](https://en.wikipedia.org/wiki/Bristol_Beaufighter) (its specifications are the TF X's, from Jane's and Moyes, *The Bristol Beaufighter I & II*, 1966)
2. [BAE Systems Heritage: Bristol Type 156 Beaufighter](https://heritage.baesystems.com/page/bristol-type-156-beaufighter)
3. [HistoryOfWar: Bristol Beaufighter, variants and stats](https://www.historyofwar.org/articles/weapons_beaufighter_variants.html)
4. [HistoryOfWar: Bristol Beaufighter, history](https://www.historyofwar.org/articles/weapons_beaufighter_history.html)
5. [Aviation of World War II: Bristol Beaufighter Mk IF](https://airpages.ru/eng/uk/boif.shtml) (its text and table differ on the engines; both listed)
6. [Pilotfriend: Bristol Beaufighter](https://pilotfriend.com/photo_albums/timeline/ww2/Bristol%20Beaufighter.htm) (the Mk IF figures in its text)
7. [Military.cz: Bristol Beaufighter, history](https://www.military.cz/british/air/war/fighter/beaufighter/history.htm) (the same Mk IF figures)
8. [Warbirds Resource Group: Bristol Beaufighter](https://www.warbirdsresourcegroup.org/BARC/beaufighter.html)
9. [British Aviation, Projects to Production: Bristol Type 156 Beaufighter](https://britishaviation-ptp.com/Companies/B/bristol_156.html)
10. [211 Squadron: Bristol Beaufighter](http://www.211squadron.org/bristol_beaufighter.html) (the TF X's figures: stalling speeds, weights)
11. [Hobby Master archive: Beaufighter IF R2101, No. 604 Squadron](https://hobbymasterarchive.org/HA2302/) (a model maker's page: "240 rounds per gun", "1000 rounds per gun"; treated as an estimate)
12. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404) (the 60-round drum; 600-750 rounds a minute)
13. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the British .303 Mk II: 1,150 rounds a minute)
14. [Dinger's Aviation Pages: black and white undersides](https://dingeraviation.net/articles/blackandwhite.htm) (Sky ordered for Fighter Command's undersides on 6 June 1940; the night fighter squadrons' all-over black in winter 1940/41)
15. [IWM CH 2736 on Wikimedia Commons: Mk IF R2153 'PN-W', No. 252 Squadron, Chivenor](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Beaufighter._CH2736.jpg)
16. [IWM CH 2739 on Wikimedia Commons: Mk IF R2198 'PN-B', No. 252 Squadron, in flight](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Beaufighter._CH2739.jpg)
17. [IWM CH 3149 on Wikimedia Commons: Mk IF R2198 over the West Country in snow](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Type_156_Beaufighter._CH3149.jpg)
18. [Wikimedia Commons: a Mk IF of No. 29 Squadron, from US Naval Aviation News, 15 December 1943](https://commons.wikimedia.org/wiki/File:Bristol_Beaufighter_NAN15Dec43.jpg)
19. [Wikimedia Commons: Bristol Beaufighter three-view, Emoscopes (CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Bristol_Beaufighter.svg) (the TF X, with an inset Mk.I(F) profile)
20. [Aviastar: Bristol Beaufighter](http://www.aviastar.org/air/england/bristol_beaufighter.php) (its three-view; the gun places read from its front view)
21. [W3Schools: British Standard colours (BS 381C)](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
22. [Weapons and Warfare: the Beaufighter](https://weaponsandwarfare.com/?p=20153) (seen only as a search result: the pre-production aircraft's bullet-proof windscreen and armoured bulkhead)
23. Wikimedia Commons, the Mk Ic at the National Museum of the USAF: [2017, front three-quarters (CC BY-SA 4.0)](https://commons.wikimedia.org/wiki/File:2017-12-07_15-18-47.D200.Wright-Patterson_USAF_Musem.4.hdr.jpg); 2009, [from ahead](https://commons.wikimedia.org/wiki/File:Bristol_Beaufighter_Mk.1c_Front_Airpower_NMUSAF_25Sep09_(14599818535).jpg) and [the left front](https://commons.wikimedia.org/wiki/File:Bristol_Beaufighter_Mk.1c_LFront_Airpower_NMUSAF_25Sep09_(14597872904).jpg) (the nose's shape)
24. [Wikimedia Commons: Mk Ic 'Night Mare', RAAF A19-43, cn T5049, 2022 (CC BY-SA 4.0)](https://commons.wikimedia.org/wiki/File:Bristol_156_Beaufighter_Mk.Ic_%27Night_Mare%27_(RAAF_sn_A19-43,_cn_T5049)_(5-19-2022).jpg)
25. [Wikimedia Commons: an RAAF Mk IC in flight, 1944 (CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Bristol_Beaufighter_Mk.IC_1944.jpg)
26. [Wikimedia Commons: a Beaufighter nose section, mark unknown](https://commons.wikimedia.org/wiki/File:Nose_of_Bristol_156_Beaufighter_(ID_unknown)_(50454414347).jpg) (the round cap from the side)
