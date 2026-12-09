# Gloster Gladiator Mk I (`gladiator1`)

Researched for #250 (the UK arrives), step 3 of the UK line (`aircraft_roster.md`). This is
dispatch 1 of the `wof-plane` flow: the specs and their sources, the proposed game values and
upgrades, and the reference drawing. The owner approved it on 2026-12-04 (Owner's decisions,
below); the model was built from it in the second dispatch.

## Owner's decisions (2026-12-04)

Approved in #250: the game values and upgrade tables below with every recommended pick, and:

- **Stats:** year 1937; top 253 mph; climb 2,300 ft/min; stall 53 mph (with its flaps); full
  circle 13 s (est.); endurance 2.0 h; one engine; HP engine 40, each wing 40, fuselage 60, tail
  30; hit size (`size`) 1.0. **Flaps from the factory** (`factory_flaps`).
- **Guns, option B** (the early fit, as No. 72 Squadron got its first): 2 × Vickers .303 in the
  fuselage sides (Rifle, synchronised, **850 rounds/min**, 600 rounds, side ±1.1 u) and 2 × Lewis
  under the lower wings (Rifle, 800 rounds/min [10], **97 rounds**, one drum, side ±4.84 u). The
  dashboard reads ".303" (the main session's `gun_label`).
- **Upgrades:** Guns **BROWNING GUNS (MK I)** (R): four Brownings in place of the Vickers and the
  Lewis guns, the fuselage pair at 1,000 rounds/min (est., synchronised) with 600 rounds at ±1.1,
  the wing pair at 1,150 [9] with 400 rounds at ±4.84; Engine **MERCURY VIIIA (MK II)** (R); Fuel
  **BELLY TANK** (F); Armour **SEAT ARMOUR PLATE** (F); Bombs **4 x 12 KG BOMBS (F 19)** (R);
  Flaps: from the factory.
- **The spinner** is the game's red (`kSpinnerColour`).
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): silver
  (aluminium dope), the game's red spinner. No ID marks and no theatre or unit marks; the marks
  described below are no longer built (their code is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint,** picked from the pictures (`out/agents/plane/paint-gladiator1.png`, row c2), the same
  for all three biplanes: **silver, with red, white and blue bands** round the rear fuselage (and at
  first spanwise along the top wing in the bars' place), red in front; no squadron bars, wheel discs,
  roundels, fin flashes, serials or codes. Three bands from y -1.2 back, a hair proud of the fuselage,
  **1.2 u long each** (owner, 2026-12-04; first 0.8 u, under a pixel tall flying up or down the
  screen). **Bands on the fuselage only** (owner, 2026-12-04, for all seven UK planes): the stripes
  along the top wing are gone, the wing plain silver again. At full size, level, all three show at
  every heading but 180 degrees, where the white drops out. Dope
  {196, 200, 206}, cowling `kSilverDark`, collector ring {150, 104, 64}, struts and tyres `kDark`,
  red {196, 36, 40}, white {236, 236, 232}, blue {40, 62, 152}.
- **Heights and outlines** follow the reference drawing.

### The model as built

Transcribed from the planned blocks below at 1.3 ft per u and checked against `reference.png`
(`--model-views`, scale 20, half 16): the outlines agree in all three views. **24.7 u across,
21.1 u long, 8.6 u from the wheels to the fin top.** Hits follow the blocks: the wings reach 12.35
u a side, from y 0.94 to 7.12; the body runs from the rudder (y -10.55) to the spinner's tip
(10.55). `size` (1.0) and the gun offsets (±1.1, ±4.84) are as approved.

One change from the plan, so the sprite reads: **the rudder's rounded back and top.** T5b (y
-10.55 to -10.2) runs forward through the rudder to the hinge (y -8.3), and T6 is one
four-cornered cap from the rudder's back (y -10.2, z 2.4) up to its flat top (z 3.69 from y -9.7
to -8.3) and down the fin's leading edge to y -7.6. The planned blocks, 0.35 and 1.4 u long and
0.4 u thick, dropped out of the sprite at some headings. The outline is the same, with the top's
back corner sloped as the traced one is.

The model was first built with No. 72 Squadron's bars (blocks P1-P3 below), whose 0.3-0.4 u bands
were thinner than a pixel; the owner then picked the red, white and blue bands (above), 0.8 u
each at first, now 1.2 u.

### Camouflage (for the paint picture)

- At the Munich crisis (September 1938) older all-silver Gladiators, with the Gauntlets, Furies and
  Demons, "had their upper surfaces quickly camouflaged in brown and green" (Dark Earth and Dark
  Green), and the black and white undersides were applied: **the port wing's underside black, the
  starboard's white** [24]; half the fuselage's underside each colour from AMO A154/39, 27 April
  1939 [24]. Many Gladiators left the factory silver and were camouflaged in service.
- Dark Green and Dark Earth stayed the day fighters' upper colours from 1938 until August 1941
  [25].
- No drawing of a Gladiator's own 1938 pattern was found (Rick Kent's article [17] refused to load):
  the picture's pattern is a blocky two-colour approximation, Dark Earth {104, 84, 58} and Dark
  Green {64, 76, 46}.

### Answered after the model

1. ~~The paint scheme~~: silver with the red, white and blue bands spanwise in the bars' place (row
   c2), owner 2026-12-04 (Paint, above). The red wheel discs (D4) went with it: row c2 had none.

- **The plane:** the RAF's last biplane fighter and its first with an enclosed cockpit. A
  single-bay biplane of equal span with rounded tips, a Bristol Mercury radial in a ringed cowling,
  a two-blade wooden propeller (Mk I), cantilever main legs with internally sprung wheels, four
  .303 guns, and flaps on both wings [1][5][6].
- **In service:** the first production aircraft, K6129, was accepted on 16 February 1937 [1][6];
  No. 72 Squadron at Tangmere was the first squadron, from February 1937 [1][6][12]. 378 Mk Is
  were built in 1936-37 [2].
- **The variant flown:** the Mk I with the Mercury IX. The Mk II (Mercury VIIIA, three-blade metal
  propeller, 257 mph) is proposed as its engine upgrade, below.

Numbers marked **(est.)** are estimates where the sources give nothing or conflict.

## Specifications

| | Gladiator Mk I | Sources |
|---|---|---|
| Span | 32 ft 3 in (9.83 m [1][8]; 9.85 m [3][5]; 9.80 m [4]) | [1][2][3][4][5][6][8] |
| Length | 27 ft 5 in (8.36 m [1][8]; 8.38 m [3][5]) | [1][2][3][4][5][8] |
| Height | **11 ft 9 in** (3.58 m) [1]; **10 ft 4 in** (3.17 m) [3][5]; neither says in what attitude. The three-view traced here gives 11 ft 2 in level, wheels to fin top | [1][3][5], drawing [4] |
| Wing area | 323 sq ft (30.0 m²) | [1][4] |
| Weights | empty 3,217 lb [1][4] or 3,450 lb [2]; loaded 4,594 lb [1][4] or 4,592 lb [2] | [1][2][4] |
| Engine | Bristol Mercury IX nine-cylinder radial: **830 hp** [1][2], **840 hp** [3][6][7][8], **825 hp** [4]; two-blade fixed-pitch propeller, wooden (Watts) [2][4] (the specification table in [1] says metal) | [1][2][3][4][6][8] |
| Top speed | **253 mph at 14,500 ft** | [1][2][3][4][5] |
| | (257 mph at 14,600 ft in [8] is the Mk II's figure [2][4][6]; the prototype made 242 mph [6]) | |
| Cruise | 210 mph | [1] |
| Climb | **2,300 ft/min** initial [1][3][5]; 10,000 ft in 4 min 45 s [1][4] (an average of 2,100 ft/min) | [1][3][4][5] |
| Ceiling | 32,800 ft [1][2][4]; 33,000 ft [3][5] | |
| Stall | **53 mph** (one source only; it doesn't say flaps up or down) | [1] |
| Endurance | **2 hours** [1]; range 428 mi [2], 440 mi [3][5], 690 km (429 mi) [4] (about 2 h at the 210 mph cruise) | [1][2][3][4][5] |
| Flaps | **from the factory**, on both the upper and lower wings [5]; pilots new to the type crashed landing with their "generous top and bottom flap area" [1][5] | [1][5] |
| Guns | four .303s: two synchronised in the fuselage sides, one under each lower wing [1][2][3][5] (details below) | |
| Ammunition | Brownings: **600 rounds a gun in the fuselage, 400 in the wings** [2][3][5] | [2][3][5] |
| Rate of fire | Browning .303 Mk II: **1,150 rounds/min** [9]; Lewis (aircraft, 97-round drum): about 800 [10]; Vickers: 450-600 on the ground [11], faster in aircraft (no figure found) | [9][10][11] |
| Bombs | **none** on the RAF Mk I [1][2][3]. Sweden's Gladiators (J 8 the Mk I, J 8A the Mk II [20]) could carry 4 × 12 kg HE or 4 × 6 kg incendiary bombs for light strikes; F 19 flew them so in Finland in 1940, on its Mk IIs [19][20] | [19][20] |

### The guns: which the Mk I carried, and when

- **The early fit:** two synchronised **Vickers** (Mk V [2]) in the fuselage sides and two **Lewis**
  guns under the lower wings [1][2][3][5]. The first 71 aircraft were built this way [3][5]; one
  source counts the first 23 (delivered February-March 1937) and the first 37 of the second order
  [5]. The Lewis guns were soon replaced by Vickers K guns, then all four by Brownings [2].
  72 Squadron's first aircraft (K6130-K6144, delivered 22 February to 31 March 1937 [12]) were from
  that first batch.
- **The Browning fit:** four .303 **Browning Mk II**, in the same places [1][3][5]. No. 54 Squadron
  was the first Browning-armed unit, on 27 March 1937 [1]; all later Mk Is had them, the early ones
  were refitted [2], and the Mk II had them from the start [1].
- **A six-gun trial:** in September 1941 Mk I K8042 flew a "short and successful" trial at
  Boscombe Down with a further pair of .303s under the top wing, **six guns with 425 rounds each**
  [7]. Sea Gladiators had provision for the same two guns, but the service trials weren't finished
  [1].

### Colours: No. 72 Squadron, Church Fenton, 1937

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

The owner's choice for the silver 1930s fighters (2026-12-04): historical colours, with one real
squadron's bright unit bars along the fuselage and across the top wing, and **no national
markings** (no roundels, fin flashes, serials or codes).

- **The squadron: No. 72**, the first Gladiator squadron (Tangmere from February 1937 [1][6],
  Church Fenton from June 1937 to April 1939 [12]). It flew the Mk I until May 1939 [14], in silver
  through 1937 and 1938 [15].
- **Finish:** overall aluminium (silver) dope [14][15][18]. The cowling's front exhaust collector
  ring shows as bronze-brown in the profiles and the model [12][14][18]. Black tyres; the Mk I's
  wooden propeller.
- **The bars:** "bands of red and blue atop the upper wing and along the fuselage sides" [16];
  "red/blue bars (repeated across the top wing between the roundels)" [17]. On the fuselage the bar
  runs from just behind the cowling and the lower wing's leading edge to past the roundel,
  narrowing to a point aft of it [12][14]: about y 4.1 to y -4.0 in model u, about 1 u deep, a
  little above the thrust line. On the top wing it spans between the roundels, about x -7.5 to 7.5.
  **How the two colours are arranged is not settled by the sources** (open question 3):
  - **red outer bands with a blue centre stripe:** the Air of Authority profile [14], and the
    Oxford Diecast model's top wing (mostly blue with thin red edges) [18];
  - **blue outer bands with a red centre:** Rick Kent's profile of K6130 [12];
  - a modeller who repainted 72 Sqn found his first version had the red and blue reversed, from
    photos [23].
- **Flight colours:** flight commanders' aircraft had the fin and the wheel hubs in the flight's
  colour, red ('A'), yellow or blue [15][16]; the rest of 'A' Flight had red wheel covers only
  [15]. K6130 (June 1937) was the 'A' Flight commander's aircraft, red fin and wheel discs [12][15].
- **Proposed palette** (for dispatch 2, to approve): silver dope a touch brighter and bluer than
  today's `kSilver` {182, 186, 192}, e.g. {196, 200, 206}, so it reads apart from the He 51's
  `kRlmGrey` {176, 179, 168} even before the bars; a darker silver for the cowling and fabric
  shading, like `kSilverDark`; bar red {200, 36, 36}; bar blue {36, 64, 160}; collector ring
  {150, 104, 64}; tyres and struts `kDark`; red wheel discs ('A' Flight).
- **Another squadron, if the owner prefers:** No. 87 (Debden, June 1937 to July 1938 [13]) had a
  green wave with a black line through it [13], and the RAF Museum's own Mk I K8042 is painted as
  87 Squadron's CO's aircraft, Debden 1938 [7]. A wave is much harder to read as blocks than 72's
  straight bars.

## Game values (proposed)

For `core/planes.cpp`, at the scale in `design/planes.md` (speed 0.641 u/s per mph, turn × 4.44,
climb 0.00636 u/s per ft/min, tank 266.67 s per hour). The game column is empty: it's a new plane.

| Field | Game today | Researched | Proposed | Game value from the scale |
|---|---|---|---|---|
| id, name | | | `gladiator1`, "Gloster Gladiator I" | |
| nation, role, year | | UK fighter, Feb 1937 [1][6] | UK, Fighter, 1937 | |
| `top_mph` | | 253 at 14,500 ft [1][2][3][4][5] | **253** | 162 u/s |
| `climb_fpm` | | 2,300 initial [1][3][5] | **2,300** | 14.6 u/s |
| `stall_mph` | | 53, with flaps [1] | **53** (factory flaps counted) | 34 u/s |
| `turn_s` | | none found | **13 (est.)** | 123°/s |
| `endurance_h` | | 2 h [1]; 428-440 mi [2][3][5] | **2.0** | 533 s tank |
| `pitch_rate_deg_s` | | | 60 (fighter) | |
| `engines` | | 1 | 1 | |
| guns | | see above | **Option B** (below): fuselage 2 × Vickers .303, Rifle, 850 rpm (est.), 600 rounds (est.), side ±1.1 (est.); wings 2 × Lewis .303, Rifle, 800 rpm [10], 97 rounds (one drum) [10], side ±4.84 | |
| | | | or **Option A**: fuselage 2 × Browning, Rifle, 1,000 rpm (est., synchronised) or 1,150 [9], 600 rounds [2][3][5], side ±1.1 (est.); wings 2 × Browning, Rifle, 1,150 rpm [9], 400 rounds [2][3][5], side ±4.84 | |
| `bomb_lb`, `bombs` | | none [1][2][3] | 0, 0 | |
| HP | | | engine 40, each wing 40, fuselage 60, tail 30 (as the other fighters) | |
| `model` | | | a new `ModelId::Gladiator` (dispatch 2) | |
| `size` | | span 32 ft 3 in | **1.0** (as every single-seat fighter; it is 24.8 u across, the P-36A's model 29 u, the Bf 109B's 25 u) | |
| `ceiling_ft` | | 32,800-33,000 ft | 0 (was the game's 30,000 ft; its own since #259) | |
| `cruise_mph`, `raid_top_ft` | | 210 mph cruise [1] | 0 (fighter) | |

- **Turn (est.):** no source gives a sustained turn time. 13 s is the He 51B's estimate: a biplane
  of the same wing loading and power loading (Gladiator 4,594 lb on 323 sq ft = 14.2 lb/sq ft and
  5.5 lb/hp; He 51B-1 4,189 lb on 293 sq ft = 14.3 lb/sq ft and 5.6 lb/hp [22]). The Gladiator was
  famed for its turn, so 12 s (the P-12E's) would also be defensible.
- **Gun side offsets:** the wing guns are traced from the front view, 1.90 m from the centreline
  (4.84 u; the P-36A's wing guns use 4.0). The fuselage guns sit inside the fuselage sides (half
  width about 1.2-1.4 u there): ±1.1 (est.), like the P-26A's ±1.0.
- **Rate of fire:** the game's other synchronised rifle guns use 1,000 rounds/min (est.). The
  Browning's 1,150 [9] is its free-firing rate; synchronised it fires slower by an amount no source
  gives, hence 1,000 (est.) for the fuselage pair, or 1,150 for all four if the owner prefers.
- **How it compares at step 3:** slower than the P-36A (201 u/s) and Bf 109B (187), but the lowest
  stall in the game and the He 51's turn; with four Brownings it fires about 72 rounds a second,
  the most of any fighter so far (option B starts at 55, falling to 28 when the Lewis drums run dry
  after about 7 s).

## Upgrades (proposed)

R is a real fit of the type or a close variant, F a field mod (`aircraft_tree.md`). The bomb sight,
fire suppression and ammo boxes are the same on every plane.

| Row | Name (as in the hangar) | R/F | Source or reasoning |
|---|---|---|---|
| Guns | **BROWNING GUNS (MK I)** (option B) | R | The early fit (two Vickers, two Lewis) was replaced by four Brownings, 600 and 400 rounds, from March 1937 [1][2][3][5]. Fits `kMaxGuns` 4, and follows 72 Sqn's own 1937 aircraft. |
| | or **2 TOP-WING GUNS (K8042)** (option A) | R | K8042's 1941 trial: six .303s, 425 rounds each [7]; the Sea Gladiator's provision [1]. Needs `kMaxGuns` raised from 4 to 6. |
| Engine | **MERCURY VIIIA (MK II)** | R | The Mk II's Mercury VIIIA and three-blade metal propeller: 257 mph at 14,600 ft and a quicker climb (10,000 ft in 4.5 min) [2][4][6]. K8042, a Mk I, was delivered with a Mercury VIIIA [7]. |
| Fuel | **BELLY TANK** | F | No auxiliary or drop tank found for any Gladiator; a field mod, as on the other biplanes. |
| Armour | **ARMOURED WINDSCREEN** | R (est.) | "the armour-plated windscreen fitted to some aircraft" [20]; thin evidence (a kit review, no dates). The fallback is **SEAT ARMOUR PLATE** (F), as on the others. |
| Bombs | **4 x 12 KG BOMBS (F 19)** | R (close variant) | Swedish Gladiators could carry 4 × 12 kg HE (m/37, m/39G) or 4 × 6 kg incendiaries; F 19's Mk IIs flew light strikes with them in Finland in 1940 [19][20]. 12 kg is 26.5 lb (a 13 u blast). The alternative is **4 x 20 LB BOMBS** (F), the RAF's light bomb, but no Gladiator fit was found. |
| Flaps | WING FLAPS: **Factory** | | On both wings from the factory [1][5], already counted in the 53 mph stall. |

## The reference drawing

`../WingsOfFreedom-references/gladiator1/` (local, never committed): `reference.txt`,
`reference.png`, `reference-trace-check.png` (the source three-view laid over it, to show the fit),
`sources.txt` and `sources/`.

- **Traced from** the airpages.ru Mk I three-view [4] (scale bar 0-3 m, 77.5 px per m), lengthwise
  points scaled to the real length and spanwise to the real span; the span cross-checked against
  the Commons three-view [21] (9.80 m).
- **Scale and origin:** exactly 1.3 ft per u, `scale 20`, `half 16`. x 0 on the centreline; y 0 at
  the middle of the length (spinner tip +10.55, rudder trailing edge -10.56); z 0 on the thrust line,
  the middle of the fuselage (bottom -1.55, cockpit deck 1.67).
- **Size:** span 24.8 u (32 ft 3 in), length 21.1 u (27 ft 5 in), height 8.6 u level, wheels to fin
  top (11 ft 2 in).
- **Key stations (u):** cowling y 7.4 to 9.22, radius 1.65; upper wing chord y 2.79 to 7.12, lower
  y 0.94 to 5.40 (a stagger of 1.7 u); upper wing underside z 2.44 at the root, 2.93 at the tip;
  lower wing z -1.58 to -1.22 at the root, -1.06 to -0.71 at the tip; canopy y -0.15 to 2.97, top
  z 2.59; fin top z 3.69 at y -8.33; tailplane y -5.92 to -9.48, span 8.6 u, z 0; main wheels
  centred y 6.11, z -3.95, diameter 1.9 u, x ±2.5 to 3.08; tail wheel y -7.17, z -1.46.

### The planned blocks

All boxes unless noted; the right side is listed (the left mirrors it in x). Tapers give both end
sections. The wing slabs are 0.8 u thick, like the other biplanes (thinner ones break up
edge-on), centred on the real wing's mid-surface.

| Block | Part | x | y | z | Note |
|---|---|---|---|---|---|
| E1 cowl (wide) | Engine | ±1.65 | 7.40..9.22 | -1.15..1.15 | crossed with E2 to read round |
| E2 cowl (tall) | Engine | ±1.15 | 7.40..9.22 | -1.65..1.65 | |
| E3 engine face | Engine | ±1.35 | 9.22..9.42 | -1.35..1.35 | dark; collector ring bronze |
| E4 spinner | Engine | ±0.55 | 9.42..10.55 | -0.55..0.55 | `kSpinnerColour` |
| F1 fuselage | Fuselage | taper | -1.0..7.4 | | at y -1.0: x ±1.22, z -1.55..1.67; at 7.4: x ±1.37, z -1.55..1.45 |
| T1 rear fuselage | Tail | taper | -6.2..-1.0 | | at -1.0: x ±1.2, z -1.45..1.62; at -6.2: x ±0.76, z -0.76..1.02 |
| T2 tail cone | Tail | taper | -9.0..-6.2 | | at -6.2 as T1; at -9.0: x ±0.2, z -0.45..0.8 |
| C1 canopy | Cockpit | ±0.72 | -0.15..2.57 | 1.67..2.59 | glass |
| C2 windscreen | Cockpit | ±0.72 | 2.57..2.97 | taper | z 1.67..2.59 at 2.57, 1.67..1.75 at 2.97 |
| C3 pilot | Cockpit | ±0.4 | 0.4..1.2 | 1.67..2.7 | the head just shows above the glass, as on the P-36A |
| W1 upper centre | Left/RightWing | 0..3.65 | 3.4..7.12 | 2.23..3.15 | slab, from the root; the cut-out over the cockpit |
| W2 upper outer | Left/RightWing | 3.65..10.5 | 2.79..7.12 | 2.35..3.39 | slab, dihedral continued |
| W3, W3b upper tip | Left/RightWing | 10.5..11.6, 11.6..12.35 | 3.1..6.95, 3.8..6.3 | 2.59..3.45 | steps for the rounded tip |
| W4 lower wing | Left/RightWing | 1.25..10.0 | 0.94..5.40 | -1.65..-0.47 | slab: underside -1.65 at the root, 0.8 thick |
| W5, W5b lower tip | Left/RightWing | 10.0..11.6, 11.6..12.35 | 1.25..5.1, 2.0..4.6 | -1.27..-0.38 | steps for the rounded tip |
| SF, SR struts | Left/RightWing | 8.97..9.27 | SF 4.72..6.43, SR 2.57..4.39 | -0.5..2.54 | a front and a rear strut, each leaning forward at the top (bottom y 4.72 / 2.57, top 6.43 / 4.39) |
| W7 wing gun | Left/RightWing | 4.61..5.05 | 1.84..4.92 | -1.9..-1.3 | the gun fairing under the lower wing |
| F3 cabane | Fuselage | 1.4..2.7 | 4.3..4.8 | 1.0..2.3 | leans out from x 1.43 at the fuselage to 2.67 at the wing |
| F4 main leg | Fuselage | 2.0..2.45 | 5.9..6.3 | -3.6..-1.55 | leans out from x 1.19 to 2.50 at the hub |
| F5 main wheel | Fuselage | 2.5..3.08 | 5.17..7.05 | -4.89..-3.01 | dark tyre (its red disc went with the bars, 2026-12-04) |
| F6 tail wheel | Fuselage | ±0.15 | -7.5..-6.84 | -1.79..-0.75 | leg and wheel |
| T3, T3b tailplane | Tail | ±2.6; 2.6..4.3 | -9.4..-6.0; -8.7..-6.7 | -0.1..0.2 | steps for the elliptical tailplane |
| T4 fin | Tail | ±0.2 | -8.3..-6.2 | 0.8..3.69 | taper: z 0.8..3.69 at -8.3, 0.8..1.0 at -6.2 |
| T5, T5b rudder | Tail | ±0.2 | -10.2..-8.3; -10.55..-10.2 | -0.55..3.0; 0.1..2.3 | the rudder reaches below the fuselage |
| T6 rudder top | Tail | ±0.2 | -9.7..-8.3 | 3.0..3.69 | |
| P1 squadron bar | Fuselage | on F1's side | -1.0..4.1 | -0.4..0.6 | paint, three bands (see Colours); replaced by the red, white and blue bands (owner, 2026-12-04) |
| P2 bar tail | Tail | on T1's side | -4.0..-1.0 | -0.15..0.35 | paint, the narrowing aft part; replaced, as P1 |
| P3 top-wing bar | Left/RightWing | -7.5..7.5 | 4.4..5.6 | on W1/W2's top | paint, three spanwise bands; red, white and blue at 4.06..6.46, then left off (owner, 2026-12-04: the bands on the fuselage only) |

- **Dihedral:** the upper wing's tips are about 0.42 u higher than its root, the lower wing's 0.47 u
  (about 2° each), traced from the front view.
- **Guns on the model:** wing guns at x ±4.84, z about -1.6, muzzles at y 4.9; fuselage guns in
  the fuselage sides at x about ±1.1, z about -0.15 (no block of their own).

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above); what is still open
after the model is listed there.

1. **Guns, option A or B.** B (recommended): the early fit as 72 Squadron received it (two Vickers,
   two Lewis with one 97-round drum each), the four Brownings its R upgrade; fits `kMaxGuns` 4.
   A: four Brownings from the start, as nearly every Mk I fought, and K8042's six-gun trial as the
   upgrade, which needs `kMaxGuns` 6 (an engine change for the main session).
2. **The synchronised guns' rate:** 1,000 rounds/min (est., as the game's other synchronised guns)
   or the Browning's free 1,150. The Vickers Mk V's rate (850, est.) has no source.
3. **72 Squadron's bars: which colour is outside?** Red bands with a blue centre [14][18], or blue
   bands with a red centre [12]. Also whether three bands read at the sprite sizes, or one blue
   stripe on a red bar is enough.
4. **Flight colour:** a plain 'A' Flight aircraft (red wheel discs only), or K6130 as the 'A'
   Flight commander had it, with a red fin too [12][15]?
5. **The silver tone:** a brighter, bluer silver than `kSilver`, to separate it from the German
   light grey?
6. **Height:** the drawing gives 11 ft 2 in level; the sources say 10 ft 4 in or 11 ft 9 in.
7. **Stall 53 mph** comes from one source [1]; **turn 13 s** is an estimate.
8. **Armour:** an armoured windscreen (R, thin evidence) or the usual seat plate (F)?
9. **Bombs:** the Swedish J 8's 4 × 12 kg (R, close variant) or 4 × 20 lb (F)? The UK's bomb art
   in this phase is a 250 lb GP bomb (#250).
10. **The propeller:** the Mk I's two-blade wooden Watts, the Mk II's three-blade metal one; the
    game's models draw only the spinner.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** 1937-38, silver, in the RAF's bright colours (owner): Type A on the top of the upper wing
  and under the lower wing (44 in, est., at x ±10.6) and on the fuselage sides just aft of the hood
  (24 in, est., at y -0.9); no rudder marks.
- **The plain look corrected (#294):** the struts, cabane and legs silver-grey {140, 144, 150} and
  the cowling natural metal {182, 186, 192}, as No. 72 Squadron's K6143 and the RAF Museum's K8042.
- **Spinner:** bare metal {182, 186, 192}.

## Sources

1. [Wikipedia: Gloster Gladiator](https://en.wikipedia.org/wiki/Gloster_Gladiator) (specification of the Mk I, from James, *Gloster Aircraft since 1917*; Mason, *The Gloster Gladiator*, Profile Publications; Thetford, *Aircraft of the Royal Air Force 1918-57*)
2. [HistoryOfWar: Gloster Gladiator](https://www.historyofwar.org/articles/weapons_gloster_gladiator.html)
3. [Warbirds Resource Group: Gloster Gladiator](https://warbirdsresourcegroup.org/BARC/gladiator.html)
4. [Aviation of World War II (airpages.ru): Gloster Gladiator](https://airpages.ru/eng/uk/glad.shtml), with its Mk I three-view
5. [Pilotfriend: Gloster Gladiator](https://pilotfriend.com/photo_albums/timeline/ww2/Gloster%20Gladiator.htm)
6. [BAE Systems Heritage: Gloster Gladiator](https://www.baesystems.com/heritage/page/gloster-gladiator)
7. [RAF Museum: individual history of Gladiator Mk I K8042](https://www.rafmuseum.org.uk/documents/collections/74-A-17_Gladiator_K8042_2017.pdf)
8. [Battle of Britain 1940: Gloster Gladiator](https://battleofbritain1940.com/british-aircraft-of-the-battle-of-britain/gloster-gladiator/)
9. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the .303 Browning Mk II, 1,150 rounds/min)
10. [Wikipedia: Lewis gun](https://en.wikipedia.org/wiki/Lewis_gun) (97-round drum; about 800 rounds/min in aircraft)
11. [Wikipedia: Vickers machine gun](https://en.wikipedia.org/wiki/Vickers_machine_gun) (the Gladiator the last RAF fighter armed with the Vickers)
12. [Håkans Aviation page: Gladiator in 72 Squadron service](http://surfcity.kund.dalnet.se/gladiator_raf_72.htm) (serials and dates; Rick Kent's profile of K6130, June 1937)
13. [Håkans Aviation page: Gladiator in 87 Squadron service](http://surfcity.kund.dalnet.se/gladiator_raf_87.htm) (Rick Kent's profile of K8027, October 1937)
14. [Air of Authority: No 72 Squadron aircraft and markings](http://www.rafweb.org/Squadrons/Sqn%20Markings/SqnMark072.htm)
15. [HyperScale: Pheon Gladiator decals review](https://www.hyperscale.com/2013/reviews/decals/pheon48021reviewjf_1.htm) (silver Mk Is; 72 Sqn K6130 and K8004, 'A' Flight red; 87 Sqn flight colours)
16. [*Swift to Battle: No 72 Fighter Squadron RAF in Action, 1937-1942*](https://www.everand.com/book/444837743/Swift-to-Battle-No-72-Fighter-Squadron-RAF-in-Action-1937-1942-Phoney-War-Dunkirk-Battle-of-Britain-Offensive-Operations) (the red and blue bands; flight commanders' fins and hubs)
17. [IPMS Stockholm: Camouflage and markings of Gloster Gladiator](https://www.ipmsstockholm.se/home/camouflage-and-markings-of-gloster-gladiator) (Rick Kent; the bars repeated across the top wing; read through search results, the page itself refuses scripts)
18. [The Flying Mule: Oxford Diecast AC122, Gladiator K6130, 72 Sqn, Church Fenton 1937](https://www.flyingmule.com/products/OD-AC122) (a model maker's reading, secondary)
19. [Hans Högman: Swedish Air Force F 19 in Finland](https://hhogman.se/svc-air-wing.htm) (the Gladiator's bombs)
20. [Scale Modelling Now: Airfix Gladiator Mk I/II (A02063) review](https://scalemodellingnow.com/?p=61993) (armour-plated windscreen on some aircraft; J 8 = Mk I, J 8A = Mk II)
21. [Wikimedia Commons: Gloster Gladiator 3-view line drawing](https://commons.wikimedia.org/wiki/File:Gloster_Gladiator_3-view_line_drawing.svg) (Emoscopes, CC BY-SA 3.0)
22. [Wikipedia: Heinkel He 51](https://en.wikipedia.org/wiki/Heinkel_He_51) (for the turn estimate's comparison)
23. [CBFS forum: Gladiator Mk I pre-war paint](https://cbfsim.co.uk/cbfs_bb/viewtopic.php?p=87869) (72 Sqn repaint; red and blue reversed in a first version)
24. [Dinger's Aviation Pages: the black and white undersurfaces](https://dingeraviation.net/articles/blackandwhite.htm) (the Munich crisis camouflage of the silver biplane fighters; AMO A154/39)
25. [Frontline Games: WWII RAF Temperate Land Scheme](https://www.frontlinegames.de/WWII-RAF-Temperate-Land-Scheme) (a paint maker's notes: Dark Green and Dark Earth from 1938 to August 1941; secondary)
