# Hawker Hurricane IIc (`hurricane2c`)

Researched by `wof-plane`, dispatch 1, 2026-12-04, for #246 (`aircraft_roster.md`, phase 3: the UK
line's **step 7**, after the Beaufighter I, on the 1940-42 page). Built on the Hurricane I's approved
research (`hurricane1.md`): what still holds is kept, and this file gives what the IIc changes. The
owner approved it on 2026-12-04 (Owner's decisions, below), and the model was built in the second
dispatch. Numbers marked **(est.)** are estimates, with the method given. Bracketed numbers are the
sources at the end.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/hurricane2c/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 16` (the Mk I's, so
dispatch 2 uses `--views-scale 20 --views-half 16`). Beside it, `compare-mk1.png` lays the Mk I's
outlines (orange) over the IIc, and `check-source.png` the traced IIc 3-view (magenta).

## The owner's decisions so far (2026-12-04, phase 3)

- **Period colours** (researched below, one recommended), **plus the UK's ID mark:** three red,
  white and blue rings round the rear fuselage, 1.2 u each, red in front, in the Mk I's place (the
  rear fuselage is unchanged, so it stays: from y -2.6 back). **No national insignia.**
- **Hit size 1.0.** Factory flaps, as the Mk I.
- **A real fit (R) or field mod (F)** for the guns, engine, fuel, armour and bombs rows, not
  repeating what the IIc already has (Upgrades, below).

## Owner's decisions (2026-12-04)

Approved in #246 ("everything is good"): the Game values and Upgrades tables below with every
recommended pick, and:

- **The 1941 day fighter** of the data sheet of August 1941 (Merlin XX, four belt-fed Hispano Mk II,
  97 gallons), **year 1941**, built on the Hurricane I's approved drawing as this file describes.
- **Stats:** top **327 mph** (I2, RAE's chart, not the data sheet's 339); climb **2,490 ft/min**
  (RAE at sea level); stall **71 mph** (est., counting its factory flaps); full circle **18 s**
  (est.); endurance **2.2 h** (est.); one engine; hit size (`size`) **1.0** and a fighter's HP
  (engine 40, each wing 40, fuselage 60, tail 30); no bombs as built; flaps from the factory.
- **Guns:** four Hispanos, one an entry, `{Cannon20, 650 rounds/min (est.), 90 rounds, barrels 1}`,
  the inner pair (entries 0 and 1) at **±4.7 u**, the outer (2 and 3) at **±6.3 u**: the hangar's
  "4 x 20mm".
- **Upgrades:** Guns **`2 x 40 MM CANNON (IID)`** (I1, R: a new 40 mm calibre, strong against ground
  targets, weak against planes; its fit below); Engine `+14 LB COMBAT BOOST` (R); Fuel `2 x 44 GAL
  DROP TANKS` (R); Armour `350 LB ARMOUR (MK IV)` (R: the game's armour, halving hits on the pilot;
  fuel leaks are not halved, as only the P-36A's and P-40B's sealed tanks do); Bombs `2 x 500 LB
  BOMBS` (R: two 500 lb); Flaps: Factory.
- **C8, the game's red spinner** (`kSpinnerColour`), not the period Sky.
- **The smaller questions** take the recommended values: the length 24.5 u (31 ft 10.5 in), the
  barrels 0.3 u square, the Day Fighter Scheme as the default (Colours, below), gun-metal barrels.
  Questions of paint are settled by the paint pictures.

**2026-12-05,** from the paint pictures and the report:

- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): the Day Fighter
  Scheme, Ocean Grey and Dark Green over Medium Sea Grey, the game's red spinner. No ID marks and no
  theatre or unit marks; the marks described below are no longer built (their code is kept outside
  the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **The paint:** row (a), the Day Fighter Scheme with the rings, but with **the Spitfire Vb
  research's bluer Ocean Grey {97, 106, 110}**, one colour shared by both planes, in place of this
  file's {109, 113, 105} (Colours, below).
- **The barrels** stay as built (0.3 u, the true-to-scale look), and so does the small shift of the
  wing's hit zone they bring (The model as built, below).
- **The guns upgrade's fit:** researched (below) and built (owner, 2026-12-05; see "The fit as built").

### The guns upgrade's fit (the IID's 40 mm guns)

The label is `2 x 40 MM CANNON (IID)`, real; the fit needed a new `Calibre` (40 mm), its damage, its
tuning keys and its readout label, which the main session built (#246). Researched on 2026-12-05 (the owner's request); bracketed letters
are this section's sources, listed at its end.

**What the sources settle:**

- **The guns:** the IID carried **one 40 mm Vickers S under each wing**, in a conformal pod
  ("gondola") [A][B][C][D][E], fired electro-pneumatically by the button in the throttle lever once a
  master switch was on [F]. The first IIDs had Rolls-Royce 40 mm guns with **12 rounds**; the Vickers S
  that replaced them carried **15** [A][B]. One source gives "a fifteen-round magazine with an
  additional round inside the chamber" [C]; the others give 15 [B][D][E].
- **The rate:** **100 rounds a minute** [B][E].
- **The shot:** 3 lb (1.4 kg) at 1,870 ft/s [B]; the AP Mk I shell 2 lb 7 oz, the later AP Mk V 3 lb,
  about 10% more penetration [C]; 2.5 lb in [E]. HE shells too [B][C].
- **The aiming guns:** **two .303 Brownings, one in each wing**, kept and **loaded with tracer** for
  ranging and sighting [A][D], "but also to keep the heads of enemy gunners down" [C]. Their rate is
  the British Browning's **1,150 rounds a minute** (`hurricane1.md`, [49] in `planes.md`).
- **Where the 40 mm guns sat:** no source gives figures for the IID. The Hurricane **Mk IV**, whose
  wing took the same two Vickers S [A][G], is drawn with them in a three-view [G], measured at the IIc's
  40 ft span (1.3 ft per u):

  | | Plan view | Front view | Side view |
  |---|---|---|---|
  | Out from the middle | **±4.72 u** (the IIc's inner Hispano's place) | **±4.87 u** | |
  | The muzzle | **2.07 u ahead of the leading edge** (y ≈ 8.6 on this model) | | |
  | The pod | from about the leading edge back 4.97 u (y ≈ 6.5 to 1.6), about 0.7 u across | | |
  | The barrel's height | | 2.36 u under the spinner's axis (z ≈ -1.9) | 2.55 u under it (z ≈ -2.1) |

  A photograph of an IID in North Africa [H] shows the port gun just outboard of the undercarriage leg,
  as the drawing has it.

**What no source settles (open questions, for the owner):**

1. **The 40 mm guns' places on the IID.** (a) Take the Mk IV drawing's: ±4.72 u (plan) or ±4.87 u
   (front view), the muzzle at y 8.6, about z -2.0 (one drawing, of the Mk IV, with the IID photo
   agreeing in the main); (b) look further for an IID drawing or document first.
2. **The Brownings' places.** No source says which wing bay kept its gun. (a) The Mk I's gun bays
   (`hurricane1.md`: ports at ±4.77 to ±6.12 u; the game's pairs at ±5.0 and ±5.9 u); (b) the outer
   Hispano's place on this model, ±6.3 u; (c) look further. (The Mk IV drawing has a small fairing on
   each leading edge at ±4.05 u; nothing identifies it.)
3. **The Brownings' rounds.** No source found. (a) The Hurricane I's 334 a gun (its Air Ministry data
   sheet, `hurricane1.md`; the game's IIB uses it too); (b) look further.
4. **"Loaded with tracer":** the sources don't say whether every round was a tracer. (a) Every round
   a tracer (their wording); (b) the game's every third round, as every other gun.
5. **The Vickers S's rounds:** (a) 15 [A][B][D][E]; (b) 16, with the round in the chamber [C].
6. **The shot for the hit:** (a) the 3 lb shot [B][C]: about **18** a hit (est.: the 20 mm's 8 scaled
   by the cube root of 3 lb against about 0.29 lb, the flak's rule); (b) the earlier 2 lb 7 oz AP Mk I
   [C]: about 16. "Strong against ground targets, weak against planes" (owner, I1) is the main
   session's weapons design either way (30 or 32 rounds in all).

**The owner's answers (2026-12-05):** Q1 (a) the Mk IV drawing's placement, ±4.72 u; Q2 (a) the Mk I's
gun bays, the main session taking the bay's middle, ±5.45 u; Q3 (a) the Hurricane I's 334 rounds;
Q4 (a) every round a tracer; Q5 (a) 15 rounds; Q6 (a) about 18 damage a hit. The 40 mm round's
speed is the Hispano's scaled by 1,870 against 2,880 ft/s (221 u/s, `calibre.cannon40.speed_u_s`),
so it is hard to hit a plane with.

**The fit as built** (`fit_guns`, `kIidVickers` and `kIidBrowning` in `upgrades.cpp`):

| Entry | Stands for | `calibre` | `rpm` | `rounds` | `side_u` | `barrels` |
|---|---|---|---|---|---|---|
| 0 | the port Vickers S | `Cannon40` | 100 | 15 | -4.72 | 1 |
| 1 | the starboard Vickers S | `Cannon40` | 100 | 15 | +4.72 | 1 |
| 2 | the port Browning, every round a tracer (`GunSpec::tracer`) | `Rifle` | 1,150 | 334 | -5.45 | 1 |
| 3 | the starboard Browning, the same | `Rifle` | 1,150 | 334 | +5.45 | 1 |

The hangar reads "2 x .303, 2 x 40mm"; the dashboard counts .303 and 40MM rounds. The pods themselves aren't
modelled: no upgrade changes a model.

Sources for this section:
- [A] [Wikipedia: Hawker Hurricane variants](https://en.wikipedia.org/wiki/Hawker_Hurricane_variants) (the Mk IID: one 40 mm gun in a pod under each wing, one Browning in each wing loaded with tracer; the Rolls-Royce gun's 12 rounds, the Vickers S's 15; the Mk IV's wing)
- [B] [Wikipedia: Vickers 40 mm Class S gun](https://en.wikipedia.org/wiki/Vickers_40_mm_Class_S_gun) (15 rounds against the BF gun's 12; 100 rounds a minute; the 3 lb shot at 1,870 ft/s; conformal pods)
- [C] [WarHistory.org: Hurricanes with Vickers Class 'S' 40 mm gun](https://warhistory.org/2017/04/13/hurricanes-with-vickers-class-s-40mm-gun/) (the fifteen-round magazine and the chambered round; the AP Mk I and Mk V shells; the .303s for ranging and sighting)
- [D] [HistoryOfWar: Hawker Hurricane Mk II](https://www.historyofwar.org/articles/weapons_hawker_hurricaneII.html) (two 40 mm guns with 15 rounds each; two wing guns kept with tracer)
- [E] [Aerospaceweb: question q0174](https://aerospaceweb.org/question/weapons/q0174.shtml) (100 rounds a minute, 15 rounds, a 2.5 lb shell; two 40 mm guns and two .303 Brownings)
- [F] [Pilot's Notes, Hurricane IIA-IV (AP 1564B), the controls](https://airpages.ru/eng/uk/hur_02.shtml) (the 40 mm guns fired by the throttle lever's button)
- [G] [Aviation of World War II: Hurricane Mk IV](https://airpages.ru/eng/uk/hurr4.shtml) and its [three-view with the 40 mm guns](https://airpages.ru/draw/hurmk42.gif) (licence unknown; measured, not copied)
- [H] [HistoryOfWar: Hawker Hurricane IID](https://www.historyofwar.org/Pictures/pictures_HurricaneIID.html) (a photograph of the port Vickers S under the wing)

### The model as built

Built from the Hurricane I's model (one builder, `hurricane_build`, the same blocks with the IIc's
changes) and checked against the IIc's reference (`--model-views`, scale 20, half 16, overlaid with
`tools/plane-ref/draw.ps1`): the outlines agree in all three views. **30.8 u across (40 ft), 24.5 u
long (31 ft 10.5 in), 6.6 u from the radiator to the fin top**; two sprite cells, as the Mk I.
**55 blocks:** 35 for the shape and 20 of paint.

- **The nose:** the firewall, cowling, nose and exhausts 0.26 u further forward (firewall y 7.56);
  **the spinner** one red taper from y 10.80 (0.79 u either side) to a 0.12 u tip at 12.47 (the
  traced ogive's base and tip; one block, as every fighter's, so the nose is found by its red).
- **The nose's underside** stays in camouflage: it slopes up to the spinner steeply enough to face
  you from ahead, and the slimmer spinner no longer hides it, so its Medium Sea Grey plate showed
  as a stray pixel from ahead (as the Spitfire's chin front).
- **The cannon:** each a fairing (0.4 u square) round the gun's front at the leading edge and its
  barrel (0.3 u square) to y 9.00 (inner) and 9.08 (outer), gun metal {44, 44, 42}, the wings'
  blocks (they go with a lost wing). At the full sprite size the barrels show as a pixel or two at
  the leading edge from ahead and astern, and little from the side.
- **The paint:** the Mk I's block for block, Ocean Grey {97, 106, 110} (the colour shared with the
  Spitfire Vb, owner 2026-12-05) for Dark Earth and Medium Sea Grey {142, 155, 156} for Sky (the
  radiator bath too), Dark Green {72, 72, 55}; the UK's rings from y -2.6 back, the Mk I's. At the full
  sprite size, level, all three show at every heading but 180°.

**Hits** follow the blocks. Against the Mk I: the body is 0.42 u longer at the nose (to y 12.47), its
engine zone from the firewall at 7.56; the wings' zone now reaches forward to the barrels' tips (y
9.08, the Mk I's 6.83), as every wing block counts in `core/hitbox.cpp`'s wing box. A round along the
body passes through the wing box either way, so that changes only where along its path a round
meets the wing (and corner clips just ahead of the leading edge). `size` 1.0 and the gun offsets
are as approved. The dashboard's damage diagram draws the barrels as stubs ahead of the wings (each
0.56 u², over the wireframe's 0.5 u² floor).

**The paint pictures:** `out/agents/plane/paint-hurricane2c.png` (not committed). The first set
(2026-12-04): (a) the default, (b) without the rings, (c) the Mk I's 1940 scheme with the rings, (d)
the cannon in the wing's colour, (e) the Spitfire Vb research's Ocean Grey {97, 106, 110}; the owner
picked (a) with (e)'s grey. The picture now shows that pick, with and without the rings, at headings
0, 56, 90, 135 and 225 over the farmland beside the He 51B, Ar 65E and Bf 109B.

## What changed from the Hurricane I

So that it reads as a different plane:

| | Hurricane I (`hurricane1`, approved) | Hurricane IIc (proposed) |
|---|---|---|
| **Nose** | Merlin III; firewall at y 7.3 | **Merlin XX:** the bay ahead of the cockpit 4 in longer [5], so the firewall, cowling, exhausts and spinner all sit **0.26 u further forward** (firewall y 7.56) |
| **Spinner** | Rotol, 1.51 u long (1.96 ft) | the Mk II's **longer, more pointed spinner** [5]: **1.67 u** (2.17 ft), traced (below); same 1.59 u across |
| **Length** | 24.1 u (31 ft 4.5 in), spinner tip y 12.05 | **24.5 u (31 ft 10.5 in)**, tip y 12.47: **0.42 u longer**, all of it in the nose |
| **Guns** | eight Brownings hidden in the wings (ports at ±4.77 to ±6.12 u) | **four 20 mm Hispano Mk II** [1][4], two a wing at **±4.72 and ±6.30 u**, their **barrels standing 2.3-2.6 u (3-3.3 ft) out of the leading edge** in fairings, traced [26]; the Browning ports gone |
| **Engine** | Merlin III, 1,030 bhp at 16,250 ft | **Merlin XX**, two-speed supercharger: 1,260 bhp at 12,250 ft (M gear), 1,175 at 20,500 ft (S gear) [1] |
| **Weight** | mean 6,440 lb | **mean 7,290 lb** (+13%), maximum 7,640 [1]; wing loading 28.3 lb/sq ft against 25 |
| **Armour** | none as flown (an upgrade) | back armour and the armoured windscreen standard by 1941 (Armour, below) |
| **Paint** | Dark Earth and Dark Green over Sky | **Dark Green and Ocean Grey over Medium Sea Grey** (the Day Fighter Scheme, recommended) |
| **Unchanged** | | the wing, the rear fuselage and tail, the canopy, the radiator, the gear, the rings' place |

The IIc is faster high up (327 against 316 mph), climbs about the same low down and better to height,
turns a little wider (est.), carries the same 97 gallons but has a shorter range (460 against 585
miles), and does 2.3 times the Mk I's damage a second, for half as long (Game values).

## Which IIc

The standard 1941 day fighter, as the Air Ministry's data sheet of 6 August 1941 has it [1]: Merlin
XX, four belt-fed Hispano Mk II with 90 rounds a gun, 97 gallons internal, no bombs or drop tanks
fitted (its bomb and range tables are empty). Not the tropical IIc (Vokes filter) or the later
fighter-bomber with its racks and tanks (they are the bombs and fuel upgrades).

- **Year 1941** (`PlaneType::year`, the roster's): the IIC went into production early in 1941 [17],
  its data sheet is dated August 1941 [1], and RAE charted it in December 1941 [2]. That puts it on
  the hangar's 1940-42 page. (One search result dates the IIC prototype to September 1941 with
  deliveries in 1942; that conflicts with the period documents above, so it is not used.)

## Specs

| Figure | Value | Sources |
|---|---|---|
| Span | 40 ft 0 in (12.19 m) | [1][4] |
| Length | **sources disagree:** 32 ft 3 in (9.83 m) [4][6][7]; 32 ft 2 in [16]; 31 ft 6 in (data sheet [1]; its IIB card still gives the Mk I's 31 ft 5 in [9a], so the cards don't follow the longer nose). The Mk I's 31 ft 5 in (`hurricane1.md`) plus the documented changes (4 in bay [5], 2.5 in longer spinner, traced) gives **31 ft 10.5 in**, the reference's length. The traced IIc 3-view draws 32 ft 3.6 in overall, but its rear fuselage runs 0.3 u (5 in) longer than the Mk I's shared outline; ahead of the wing it agrees with 31 ft 10.5 in to 0.04 u [26] | [1][4][6][7][16][26] |
| Height | 13 ft 1.5 in (Jane's, tail down over a blade [4]); 13 ft [6]; 10 ft 6 in (data sheet, attitude not stated [1]); in flight, gear up, fin top to radiator: **8 ft 6 in (6.6 u)**, the Mk I's, unchanged | [1][4][6] |
| Wing area | 258 sq ft [1]; 257.5 sq ft [4] (the Mk I's wing, "slightly modified" for the cannon [5]) | [1][4][5] |
| Engine | **Rolls-Royce Merlin XX**, 1,260 bhp at 12,250 ft (M), 1,175 bhp at 20,500 ft (S) [1]; "peaking at 1,280 hp" [5]; 1,185 hp at 21,000 ft (Jane's [4]); +12 lb emergency boost in M gear allowed from 15 November 1940 [10]; +14 lb approved 18 November 1942 [11] | [1][4][5][10][11] |
| Weights | light (no fuel or ammunition) 6,580 lb, mean 7,290, maximum 7,640 [1]; RAE standard aircraft 7,560 lb, 8,410 with two 43 gal tanks [2][3]; Jane's empty 5,745, gross 7,670, maximum 8,710 [4]; NASM empty 5,785, gross 8,710 [6] | [1][2][3][4][6] |
| Top speed | **sources disagree:** **about 327 mph at 20,000 ft** (RAE chart, 7,560 lb [2]); 339 mph at 22,000 ft and 319 at 13,500 (data sheet, mean weight [1]); 340 mph at 21,000 ft (Jane's [4]); 327 mph at 18,000 ft [7]. A&AEE measured the IIB Z3564 (12 Brownings) at 330 mph at 20,800 ft [8], and RAE notes the 12-gun aircraft is "about 3-4 mph faster" than the IIc [2]: about 326-327 for the IIc. The data sheets run high: the IIB's card says 342 [9a] where the trial gave 330 | [1][2][4][7][8] |
| Low down | about 260 mph at sea level on +9 lb, about 272 with +12 lb (RAE chart [2]) | [2] |
| Climb | **about 2,490 ft/min at sea level**, about 2,400 at 9,500 ft (RAE charts, 7,560 lb [2][3]); 2,780 ft/min (Jane's [4]); 20,000 ft in 9.1 min at maximum weight [1], about 9.2 min (RAE [3]); 15,000 ft in 6 min [7]; the IIB 2,710 ft/min at 7,397 lb [8] | [1][2][3][4][7][8] |
| Ceiling | 35,600 ft at maximum weight, 35,900 at mean [1]; 36,000 ft [4]. Since #259 the game uses each plane's own ceiling (it was 30,000 ft for every plane) | [1][4] |
| Stall | **80-90 mph flaps and wheels up, 60-75 down**, over 7,600-9,200 lb, for all the Hurricane IIs (pilot's notes [12]); at the IIc's 7,290-7,640 lb that is **78-80 mph clean (est.)** (stall goes with the square root of weight) | [12] |
| Landing | approach 95-105 mph with power, 105-115 gliding [12]; landing run 605 yd over 50 ft [1] | [1][12] |
| Fuel and range | 97 gal internal, 29 gal allowance, **range 460 mi** at the most economical 212 mph at 20,000 ft [1]; 600 mi (Jane's [4]); 460 mi [16]; drop tanks 2 x 44 or 45 gal, or 2 x 90 gal [12] | [1][4][12][16] |
| Endurance | **2.2 h (est.):** 460 mi at 212 mph [1] | [1] |
| Guns | **four 20 mm Hispano Mk II** in the wings [1][4][13], belt-fed (a Martin-Baker feed [13]); **90 rounds a gun** (data sheet [1]); 91 in a game wiki (not used); rate **600-700 rounds a minute** for the Mk II [14], 700-750 the HS.404 in general [13]; the game's Hispano (the Spitfire I's IB upgrade) uses 650 (est.) | [1][4][13][14] |
| Bombs | none as built: the data sheet's bomb table is empty [1]; the IIC fighter-bomber carried 2 x 250 lb or 2 x 500 lb [4][6] | [1][4][6] |
| Flaps | split trailing-edge flaps from the factory, as the Mk I [hurricane1.md] | |
| Turning | no figure found for the IIc; the Mk I out-turned the Bf 109E and the Spitfire I (`hurricane1.md`); the IIc is 13% heavier on the same wing | |

## Colours

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

Historical, with **no national insignia** (no roundels, fin flash, serials or squadron codes).

- **Recommended: the Day Fighter Scheme** (from August 1941): **Dark Green and Ocean Grey** above in
  the disruptive pattern, **Medium Sea Grey** underneath [19][20]. The Air Ministry's orders were sent
  out on 8 August, effective 15 August 1941 [20]; the grey took the Dark Earth's place in the same
  pattern ("Dark Green" for the unshaded areas, "Ocean Grey" the shaded [19]). It was the IIc's
  scheme for most of its UK service: IWM CH 3507 shows No. 3 Squadron's BD867 in it, with its Sky
  band and spinner and the cannon standing out of the wing [23]. Why recommended: it is the IIc's
  own, and the grey-green reads at once as a different plane from the Mk I's brown and green.
  - Screen colours (unofficial approximations): **Dark Green** the game's {72, 72, 55} (BS 381C 641,
    the Mk I's and the Spitfire's); **Medium Sea Grey** {142, 155, 156} (`#8e9b9c`, BS 381C 637
    [21]); **Ocean Grey** about {109, 113, 105} (`#6d7169`, a paint maker's match [22]; the game uses
    the Spitfire Vb research's {97, 106, 110} for both planes, owner 2026-12-05; Ocean Grey
    is not in the 1930s BS 381C list, and the first mixes were Medium Sea Grey darkened with black
    [20]).
  - **How it could go on the blocks** (for dispatch 2): the Mk I's paint block for block, with
    Ocean Grey for Dark Earth and Medium Sea Grey for Sky.
- **Alternative: the Temperate Land Scheme,** Dark Earth and Dark Green over Sky (the Mk I's paint),
  the fighters' scheme until August 1941 [18][20], so the first IIcs of spring and summer 1941 wore
  it: right for the year, but the IIc would then look like the Mk I in paint.
- **Alternative: night black** (Special Night), worn by the IIc night intruders (No. 1 Squadron's
  BD983 from November 1941 [25]; the IIc's intruder sorties of 1942 [4]): striking, but black over
  the farmland.
- **Left off as markings:** the 18 in **Sky band** round the rear fuselage just ahead of the tail
  (an identification band [19]; the UK's three rings stand in its place), the **yellow strips** on
  the outer wings' leading edges [18], the Sky codes.
- **The spinner:** Sky in the period [18][19]; the game's red (`kSpinnerColour`) as on every UK plane
  so far, unless the owner wants Sky.
- **The rings:** red, white and blue, 1.2 u each, red in front, round the rear body from y -2.6 to
  -6.2, exactly the Mk I's (marked in the reference).
- **The cannon:** gun-metal dark (as the exhausts) or the wing's colour; the barrels show best dark.

## Game values (proposed)

For a new plane the game column of `core/planes.cpp` is empty, so every value is the owner's to
approve. Scaled values use `PlaneScale` (`planes.md`, The scale).

| Field | Game today | Proposed | Basis | In the game |
|---|---|---|---|---|
| `id`, `name` | | `hurricane2c`, "Hawker Hurricane IIc" | #246 | |
| `nation`, `role`, `year` | | UK, Fighter, **1941** | Which IIc | hangar page 1940-42; line step 7, after the Beaufighter I |
| `top_mph` | | **327** | RAE chart at 7,560 lb [2], A&AEE IIB less RAE's 3-4 mph [2][8]; the data sheet's 339 [1] is the alternative | 210 u/s (Mk I 203); dive limit 335 u/s |
| `climb_fpm` | | **2,490** | RAE at sea level [2][3], as the Mk I took A&AEE's sea-level figure; Jane's 2,780 [4] the alternative | 15.8 u/s (Mk I 16.6); Jane's would give 17.7 |
| `stall_mph` | | **71 (est.)** | the pilot's notes' 80 mph clean at 7,600 lb [12], about the IIc's loaded 7,640 [1], less the game's 11% for factory flaps (`upgrade.flap_stall`), the Mk I's method; at mean weight it would be 70 | 46 u/s (Mk I 45) |
| `turn_s` | | **18 (est.)** | the Mk I's 17 s (est.), one second more: 13% more weight on the same wing (28.3 against 25 lb/sq ft) with only a little more power for its weight (0.17 against 0.16 hp/lb at the M-gear rating [1]), and about 600 lb of cannon and ammunition out in the wings (est.: four guns of 42-50 kg [13] and 360 rounds) | 89°/s at its best turn speed (153 u/s) (Mk I 94°/s) |
| `endurance_h` | | **2.2 (est.)** | 460 mi at 212 mph [1] | a 587 s tank at full throttle (Mk I 747 s) |
| `pitch_rate_deg_s` | | 60 | fighters | |
| `engines` | | 1 | | |
| `guns` | | **4 entries, one cannon each:** Cannon20, **650 rpm (est.)**, **90 rounds**, `side_u` **-4.7, 4.7** (entries 0 and 1, the inner guns), **-6.3, 6.3** (entries 2 and 3, the outer), `barrels` 1 | 90 rounds a gun [1]; 600-700 rpm [14], 650 as the game's Hispano (`kHispano`, the Spitfire IB's); places traced at ±4.72 and ±6.30 u [26] | 43 rounds and 347 damage a second (the Mk I 153 and 153); 8.3 s on the trigger (the Mk I 17 s); the hangar "4 x 20mm", the readout "20mm" |
| `gun_count` | | 4 | | |
| `bomb_lb`, `bombs` | | 0, 0 | [1] | the bombs are an upgrade |
| HP | | engine 40, wings 40, fuselage 60, tail 30 | the other fighters' split (`planes.md`, Damage) | |
| `size` | | **1.0** | the owner, 2026-12-04 (the area rule would give 1.09 at 30.8 x 24.5 u) | |
| `ceiling_ft` | | 0 | was the game's 30,000 ft; its own since #259 | |
| `model` | | a new `ModelId` (Hurricane2c) | the Mk I's builder with the longer nose and spinner, the cannon and the new paint could be shared | |
| Flaps | | **Factory** | split flaps, as the Mk I: `hurricane2c` joins `factory_flaps()` | |

**The four cannon fit `kMaxGuns` exactly,** one real gun an entry (`barrels = 1`), so no pairing is
needed. At 650 rounds a minute and 8 a hit (`planes.md`, Guns by calibre), the IIc does 2.3 times the
Mk I's damage a second, with about the same damage in all (2,880 against 2,672) spent in half the
time. Against the Spitfire I's IB upgrade (two cannon and four Brownings) it is the first plane with
four cannon.

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names as they would appear in
`core/upgrades.cpp`'s table (24 characters at most). The Mk I's rows are not repeated: the IIc
already has its cannon, the +12 lb boost on 100 octane [10] and the armour and armoured screen.

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `2 x 40 MM CANNON (IID)` | R (close variant) | **See open question 1.** The only real gun fit after the four Hispanos: the IID's two Vickers S 40 mm anti-tank guns under the wings, 15 rounds each [5][15], 100 rounds a minute, a 3 lb shot [15], with one Browning a wing kept, loaded with tracer, for aiming [5]. It needs a 40 mm `Calibre` (about 18 a hit (est.), the 20 mm's 8 scaled by the cube root of the shot's weight, the flak rule), which is code outside the plane's data, and in the game it is weaker against planes (30 rounds in all). **Alternative:** no guns upgrade (the row shows the four cannon as from the factory, as flaps do today; a small code change, since only flaps have a factory mark), as no fighter gun fit beyond them exists. |
| Engine | `+14 LB COMBAT BOOST` | R | The Merlin XX was approved for +14 lb take-off and combat boost in low gear, for 5 minutes, on 18 November 1942 [11] (the IIc already has +12 lb [10]). RAE's chart even shows a +16 lb line below 4,000 ft, about 310 mph [2]. The game's engine upgrade (about +10% speed, +13% climb) is a little more than that. *Alternative:* `MERLIN 27 (MK IV)` (the Mk IV's 1,620 hp engine), but the RAF's own records show most Mk IVs kept the Merlin XX [5]. |
| Fuel | `2 x 44 GAL DROP TANKS` | R | Two 44 or 45 gal underwing tanks [12] (RAE charted the IIc with two 43 gal tanks at 8,410 lb [3]); fixed, like every game tank. |
| Armour | `350 LB ARMOUR (MK IV)` | R (close variant) | The Mk IV's extra 350 lb of armour round the radiator, the cockpit and the fuel tanks [5]; the IID had extra armour for the pilot, radiator and engine [5]. In the game armour halves the pilot's damage (and, as on the P-36, could halve fuel leaks for the tank armour). |
| Bombs | `2 x 500 LB BOMBS` | R | The IIC fighter-bomber's two 500 lb bombs on wing racks [4][6] (the Mk I's upgrade is two 250 lb). The game's 500 lb blast is 34 u and 68 damage (`planes.md`, Bombs by weight). *Alternative:* `2 x 250 LB BOMBS`, the UK's period bomb in #250. |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger ammo boxes: 90 to 135 rounds a gun. |
| Flaps | Factory | | Split flaps from the factory, as the Mk I. |

## The reference drawing

- **Built from the Mk I's reference** (`../WingsOfFreedom-references/hurricane1/reference.txt`, traced
  from the CC0 three-view at the real 40 ft span): its wing, rear fuselage, tail, canopy, radiator and
  block plan carry over unchanged, as does its origin (x 0 on the centreline, y 0 the Mk I's
  mid-length, z 0 mid-fuselage), so the IIc's nose tip is at y 12.47 and its rudder at -12.05, 0.21 u
  off its own mid-length.
- **What the IIc changes, traced** from a Mk IIC three-view [26] scaled to the 40 ft span (24.47 px a
  u), anchored at the wing's leading edge in the top view and at the windscreen's foot and the
  spinner axis in the side view (the transforms are in `R/sources.txt`):
  - **The nose:** everything ahead of the firewall moves forward 0.26 u (4 in [5]): the firewall
    from y 7.3 to 7.56, the cowl 7.56-9.46, the nose 9.46-10.80, the exhausts 7.86-9.96.
  - **The spinner:** 10.80 to 12.47, 1.59 u across (as the Mk I's), an ogive traced from the IIc's
    top view (half-widths 0.21 at y 12.27, 0.46 at 11.89, 0.62 at 11.50, 0.73 at 11.12). Its length
    is the Mk I's 1.51 u grown by what the same artist's Mk I and Mk II drawings differ by (2.08 to
    2.28 ft [26][27]), so 1.67 u.
  - **Checked:** the traced IIc's spinner tip falls at y 12.43 (top view) and 12.45 (side view)
    against the reference's 12.47; its cannon places, barrel tips and spinner outline lie on the
    reference (`check-source.png`). Its rear fuselage runs 0.3 u longer and its fin 0.45 u taller
    than the Mk I's outline; the Mk I's approved outline is kept there.
  - **The cannon:** inner at x ±4.72, outer at ±6.30; the barrels end at y 9.00 (inner) and 9.08
    (outer), 2.3 and 2.6 u ahead of the leading edge; a fairing round each gun's front at the leading
    edge (0.4 u wide, about 0.55-0.8 u long), then the recoil sleeve (0.25 u) and the muzzle (0.16 u).
    From ahead the muzzles sit at the wing's mid-thickness, **z -1.0** (the traced front and side
    views give -0.85 and -0.93 against the source's own wing, which sits 0.2 u higher than the Mk I's).
- **The block plan** (the Mk I's, plus):
  - Engine: spinner 10.80-12.47, nose 9.46-10.80, cowl 7.56-9.46, exhaust stacks 7.86-9.96.
  - Fuselage: the centre fuselage now to 7.56 (the plug).
  - LeftWing and RightWing, a pair each side: **cannon in** (fairing, x 4.52-4.92, y 6.55-7.12),
    **barrel in** (x 4.57-4.87, y 7.12-9.00), **cannon out** (x 6.10-6.50, y 6.40-7.20), **barrel
    out** (x 6.15-6.45, y 7.20-9.08); fairings z -1.2 to -0.8, barrels -1.15 to -0.85. **The barrels
    are planned 0.3 u square,** a little over the real sleeve (0.25 u), so they show at sprite size
    (open question 8). Being wing blocks, they go with a lost wing.
  - The rest as the Mk I's: spine, rear body, tail cone, keel, fin pieces, tailplane and tips,
    canopy, pilot, radiator (Fuselage, not Engine), fillets, wing panels.
- **Gear up,** as the Mk I.

## Open questions

1. **The guns row:** the IID's two 40 mm guns (R, the only real fit; needs a 40 mm `Calibre`, weaker
   against planes), or no guns upgrade (the four cannon as from the factory)?
2. **Top speed:** 327 mph (RAE's chart, and the IIB trial less 3-4 mph; recommended) or the data
   sheet's 339 (Jane's 340)?
3. **Climb:** 2,490 ft/min (RAE, recommended; below the Mk I's 2,610) or Jane's 2,780?
4. **Stall:** 71 mph (est., recommended), 70 (at mean weight), or 78-80 clean?
5. **The Hispano's rate:** 650 (the game's Hispano, recommended) or 600? **Rounds:** 90 (the data
   sheet) as proposed.
6. **The (est.) values:** turn 18 s, endurance 2.2 h.
7. **The length:** 24.5 u (31 ft 10.5 in, the Mk I plus the documented nose changes) against the
   quoted 32 ft 3 in; matching 32 ft 3 in would mean a longer spinner than any drawing shows, or a
   rear fuselage longer than the Mk I's.
8. **The barrels' thickness:** 0.3 u (planned, to show at sprite size) or the real 0.25 u?
9. **Colours:** the Day Fighter Scheme (recommended), the Temperate Land Scheme as the Mk I, or night
   black; and the Ocean Grey value (no official screen colour). Gun-metal barrels?
10. **The spinner:** the game's red (recommended, as every UK plane) or the period Sky?
11. **The bombs row:** two 500 lb (recommended) or two 250 lb?

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the 1941 set, as the Hurricane I's (its year; the C types came in July 1942): Type B on
  the upper wings (49 in), Type A under them (50 in), Hawker's 45 in A1 on the fuselage, and the
  1940 fin flash, in the RAF's dull colours.
- **Spinner:** Sky {187, 201, 165}.

## Sources

1. [Air Ministry data sheet, Hurricane IIC, Merlin XX (card 1, 6.8.41), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/hurricane/Hurricane-IIC-ADS.jpg)
2. [RAE chart, Hurricane IIc at 7,560 lb, speed and climb against height (4.12.41)](http://www.wwiiaircraftperformance.org/hurricane/hurricane-IIc-raechart-level.jpg)
3. [RAE chart, Hurricane IIc, rate of climb and time to height, standard and with 2 x 43 gal tanks (15.1.42)](http://www.wwiiaircraftperformance.org/hurricane/hurricane-IIc-raechart-climb.jpg)
4. [Wikipedia: Hawker Hurricane](https://en.wikipedia.org/wiki/Hawker_Hurricane) (the Mk IIC specifications are Jane's, Bridgman 1946)
5. [Wikipedia: Hawker Hurricane variants](https://en.wikipedia.org/wiki/Hawker_Hurricane_variants) (the Mk IIA's 4 in longer bay and moved intake, the IIB's longer spinner, the IIC wing, the IID, the Mk IV's armour and engine)
6. [Smithsonian NASM: Hawker Hurricane Mk IIC](https://airandspace.si.edu/collection-objects/hawker-hurricane-mk-iic/nasm_A19700066000)
7. [Aviation of World War II (airpages.ru): Hawker Hurricane Mk II](https://airpages.ru/eng/uk/hurr2.shtml)
8. [A&AEE: Hurricane IIB Z3564 and IIA Z2346, Merlin XX, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/hurricane/z3564.html)
9. [WWII Aircraft Performance: Hurricane II](http://www.wwiiaircraftperformance.org/hurricane/hurricane-II.html); 9a. [its Hurricane IIB data sheet (6.8.41)](http://www.wwiiaircraftperformance.org/hurricane/Hurricane-IIB-ADS.jpg)
10. [AP 1590G: Merlin XX, use of +12 lb boost in low gear (15.11.40)](http://www.wwiiaircraftperformance.org/hurricane/merlin-xx-15nov40.jpg)
11. [Letter: increased boost on Merlin XX type engines, +14 lb (18 November 1942)](http://www.wwiiaircraftperformance.org/hurricane/merlin-xx-18nov42.jpg)
12. [Pilot's Notes, Hurricane IIA, IIB, IIC, IID and IV (AP 1564B), via Aviation of WWII](https://airpages.ru/eng/uk/hur_08.shtml)
13. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404)
14. [Armed Conflicts: Hispano Mk II](https://www.armedconflicts.com/-t179385) (600-700 rounds a minute)
15. [Wikipedia: Vickers S gun](https://en.wikipedia.org/wiki/Vickers_S_gun)
16. [Aviastar: Hawker Hurricane](https://www.aviastar.org/air/england/hawker_hurricane.php) (Merlin XX figures)
17. [HistoryOfWar: Hawker Hurricane Mk II](https://www.historyofwar.org/articles/weapons_hawker_hurricaneII.html)
18. [Dinger's Aviation Pages: Spitfire markings](https://www.dingeraviation.net/spitfire/spitmark.htm) (the 1940-41 changes: Ocean Grey, Sky band and spinner, yellow leading edges)
19. [Air of Authority: RAF camouflage and markings (AP 2656, to AL8, October 1944)](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (day fighters: Dark Green and Ocean Grey over Medium Sea Grey, Sky spinner, the 18 in Sky band)
20. [PPRuNe: RAF camouflage colours in WWII](https://www.pprune.org/11039332-post9.html) (a forum: the orders of 8 August, effective 15 August 1941; Ocean Grey's origins)
21. [W3Schools: British Standard colours](https://www.w3schools.com/colors/colors_british.asp) (unofficial screen approximations of BS 381C)
22. [Scalemates: Humbrol 106 Ocean Grey](https://www.scalemates.com/colors/humbrol--652/106-ocean-grey-enamel-matt--88) (a paint maker's match, `#6d7169`)
23. [IWM CH 3507 via Wikimedia Commons: Hurricane IIC BD867 of No. 3 Squadron (public domain)](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force,_1939-1945-_Hawker_Hurricane._CH3507.jpg)
24. [Wikimedia Commons: Hurricane IIC PZ865 (CC BY 4.0)](https://commons.wikimedia.org/wiki/File:Hawker_Hurricane_Mk_IIC_PZ865.png)
25. [Wikimedia Commons: Hurricane IIc BD983 profile, No. 1 Squadron (CC BY-SA 4.0)](https://commons.wikimedia.org/wiki/File:Hurricane_Mk.IIc_BD983,_SL_James_MacLachlan,_No.1_Sqn.,_Northold_from_November_1941_to_June_1942.png)
26. [Aviation of World War II: Hawker Hurricane Mk IIC three-view](https://airpages.ru/draw/hur2c_1.gif) (the trace source; licence unknown, not copied into the repo)
27. [Aviation of World War II: Hurricane Mk I three-view](https://airpages.ru/draw/hur1_1.gif) and [Mk IIA three-view](https://airpages.ru/draw/hur2_1.gif) (the spinners compared)
