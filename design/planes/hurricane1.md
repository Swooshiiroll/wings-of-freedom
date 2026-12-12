# Hawker Hurricane I (`hurricane1`)

Researched by `wof-plane`, dispatch 1, 2026-12-04, for #250 (`aircraft_roster.md`, the UK line,
step 4). The owner approved it on 2026-12-04 (Owner's decisions, below); the model was built from
it in the second dispatch. Numbers marked **(est.)** are estimates. Bracketed numbers are the
sources at the end.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/hurricane1/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 16` (so dispatch 2
uses `--views-scale 20 --views-half 16`).

## Owner's decisions (2026-12-04)

Approved in #250: the game values and upgrade tables below with every recommended pick, and:

- **The standard:** the 1940 one (metal wings, Rotol three-blade constant-speed propeller, Merlin
  III, 87 octane), without its back armour; **year 1938**.
- **Stats:** top 316 mph; climb 2,610 ft/min; stall **70 mph** (counting its factory flaps); full
  circle 17 s (est.); endurance 2.8 h (est.); one engine; HP engine 40, each wing 40, fuselage 60,
  tail 30; hit size (`size`) **1.0** (every UK fighter, C5); no bombs as built; flaps from the
  factory (`factory_flaps`).
- **Guns:** the eight Brownings as **four entries, each a pair** (C1): Rifle, 2,300 rounds/min, 668
  rounds, `barrels = 2`, at side **±5.0 u** (entries 0 and 1, the inner pairs) and **±5.9 u**
  (entries 2 and 3). The hangar counts the barrels ("8 x .303"), the readout says ".303" (C3).
- **Upgrades:** Guns **12 BROWNINGS (IIB)** (R): each entry three Brownings in the same place, 3,450
  rounds/min, 1,002 rounds, `barrels = 3`; Engine **100 OCTANE, 12 LB BOOST** (R); Fuel **2 x 40 GAL
  WING TANKS** (R); Armour **ARMOUR, ARMOURED SCREEN** (R); Bombs **2 x 250 LB BOMBS (IIB)** (R, two
  250 lb); Flaps: from the factory.
- **The radiator is Fuselage,** not Engine (hit zones, below).
- **The spinner** is the game's red (`kSpinnerColour`, C4), not the period black.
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
  Hurricane and the Spitfire; **Sky undersides** (not black and white); and the UK's **red, white
  and blue bands round the rear fuselage**, like the biplanes'. The red spinner stays. **Bands on
  the fuselage only** (owner, 2026-12-04, for all seven UK planes): the chordwise bands first put
  across each wing are gone, the wings plain camouflage again.
- **Heights and outlines** follow the reference drawing.

### The model as built

Transcribed from the reference's block plan at 1.3 ft per u and checked against it (`--model-views`,
scale 20, half 16, overlaid with `tools/plane-ref/draw.ps1`): the outlines agree in all three views.
**30.8 u across (40 ft 0 in), 24.1 u long (31 ft 4 in) and 6.6 u from the radiator to the fin top**,
in flight with the gear up. Hits follow the blocks: the wings reach 15.38 u a side, from y 0.33 to
6.83; the body runs from the rudder (y -12.03) to the spinner's tip (12.05), its engine zone from the
firewall (y 7.3) forward, all of it ahead of the cockpit. `size` 1.0 and the gun offsets are as
approved; at its true size against the P-36A's 29 x 22 u the area rule would give 1.08, for the
owner if wanted.

Changes from the plan, none of them a figure:

- **The fin** is three pieces shaped to the traced outline (the plan's four boxes), the cap reaching
  down into the piece below so it shows at every heading; **the rudder's foot** under the tail cone
  (y -12.03 to -10.9, down to z -0.9) is added, as the outline has it. 0.44 u thick, as planned.
- **The cowling** tapers to the nose as the outline does (planned as a box); **the spinner** is a
  taper to a 0.25 u tip; **the keel and the radiator** are side profiles with the traced slopes;
  **the canopy** is a sloping windscreen and a hood.
- **The aerial mast** is left out (optional in the plan): it stood above the fin as a stray pixel.
- **The sprite cell is double** (`model_cells` 2, as the F-22's and the bombers'): the rounded
  wingtips reach 16.1 u from the middle, past what a fighter's 48 px cell holds at the smallest
  sizes (a quarter and 3/8). The plane is drawn the same size; only its texture is bigger.

**The paint as built** (each block one colour): Dark Earth {116, 95, 70} and Dark Green {72, 72,
55} (BS 381C 641, the Spitfire research's value; this file's {79, 82, 65} was given as BS 381C 241)
alternate block by block, green inboard on the starboard wing and earth on the port, with a
patch of the other colour painted across each inner and outer panel; the cowling and nose green,
the centre fuselage earth, the decking, rear body and fin green, the tail cone earth, the tailplane
earth to port and green to starboard. **Underneath, Sky** {187, 201, 165} (BS 381C 210) under both
wings, the fuselage and the radiator bath, as plates a hair under the blocks that stop 0.15 u short
of every edge, so they never show from above. **The bands** (red {196, 36, 40}, white {236, 236,
232}, blue {40, 62, 152}, the biplanes'): three round the rear body from y -2.6 back, red in front,
each **1.2 u long** (owner, 2026-12-04; first 0.8 u, under a pixel tall flying up or down the
screen), reaching 0.08 u under it so the Sky plate doesn't cut them. Nothing on the wings (the
chordwise wing bands, x 8.6 to 11.9, were taken off on 2026-12-04). At the full sprite size, level,
all three ring colours show at every heading but 180 degrees, where the white drops out. 48 blocks: 27 for the shape and 21 of paint (the undersides, the patches, the
exhausts, the bands), left off the damage wireframe.

**The paint pictures:** `out/agents/plane/paint-hurricane1.png` (not committed), rows (a) the
period default as first built (Night and White undersides), (a2) Sky undersides, (b) the camouflage
lightened about a third ({156, 128, 94} and {106, 106, 82}), (c) the camouflage with the biplanes'
red, white and blue bands round the body and spanwise along the wings, (d) silver with the bands;
`paint-hurricane1-banked.png` shows (a) and (a2) banked. The owner's pick combines (a), (a2) and the
bands, with the wing bands chordwise; then the bands on the fuselage only.

## Which Hurricane I to fly

The Mk I changed a lot in production:

| Standard | When | Wings | Propeller | Engine | Armour |
|---|---|---|---|---|---|
| Early | deliveries from Dec 1937 [3] | fabric-covered [3] | Watts two-blade, fixed pitch, wooden [3] | Merlin II [3][4] | none [3] |
| 1939 | metal wing from April 1939 (some sources: late 1939) [2] | metal stressed skin [2][3] | de Havilland three-blade two-pitch, from April 1939 [2] | Merlin II or III [3] | bullet-proof windscreen panels from late 1939 [6] |
| 1940 | Rotol from May 1940 [2]; all new deliveries Rotol by 29 June 1940 [8] | metal | Rotol three-blade constant speed, 10 ft 9 in [6] | Merlin III [1][3] | about 70 lb of head and back armour from around May 1940, armoured glass [3][6] |

**Recommended: the 1940 standard, without its two late fits.** Metal wings, Merlin III, Rotol
constant-speed propeller (with its big pointed spinner), +6¼ lb boost on 87 octane, no back armour,
and the black-and-white undersides worn until June 1940 (Colours, below). The two fits that came in
spring and summer 1940, **100-octane +12 lb boost** and **back armour with an armoured screen**,
become its engine and armour upgrades. Why:

- It is the Hurricane of France and the Battle of Britain, the one people know.
- Its figures are the best documented: an A&AEE trial of exactly this fit (L2026, Rotol, Merlin
  III, June 1940 [6]) and the Air Ministry's own data sheet [1].
- The CC0 three-view used for the reference shows this fit: metal wing, Rotol spinner [18].
- It leaves real 1940 fits for the engine and armour rows.

The early fabric-wing, Watts-propeller Hurricane was a peacetime machine with a long take-off
(1,230 ft against 750 ft with the de Havilland propeller [2]) and no good trial figures; the 1939
two-pitch Hurricane is close in speed (320 mph [5]) but its climb figures are only from a forum
(1,800 ft/min at 2,000 ft [9]), so they are not used.

**The year stays 1938** (`PlaneType::year`), when the type entered squadron service (No. 111
Squadron, from December 1937 [3][4]). It is the roster's date and keeps the plane on the hangar's
1931-39 page; 1940 would move it to the 1940-42 page.

## Specs

| Figure | Value | Sources |
|---|---|---|
| Span | 40 ft 0 in (12.19 m) | [1][2] |
| Length | 31 ft 5 in (9.58 m), Merlin II/III nose | [1]; the Mk IIC's longer Merlin XX nose is 32 ft 3 in [2]; traced 31 ft 4 in (side view) to 31 ft 5 in (top view) [18] |
| Height | **sources disagree:** 10 ft 6 in [1] (attitude not stated); 13 ft 1.5 in [2] (the Mk IIC's figure from Jane's, tail down with a blade upright); traced in flight, gear up, fin top to radiator: 8 ft 6 in [18] | [1][2][18] |
| Wing area | 258 sq ft [1]; 257.5 sq ft [2]; traced 251 sq ft [18] | [1][2] |
| Engine | Rolls-Royce Merlin III, 1,030 bhp at 16,250 ft [1]; early aircraft Merlin II [3][4]; with 100 octane and +12 lb boost 1,310 hp at 9,000 ft [2] (1,305 hp for five minutes [3]) | [1][2][3][4] |
| Propeller | Rotol three-blade constant speed, 10 ft 9 in [6]; DH two-pitch 11.03 ft [5]; Watts two-blade wooden on the first aircraft [3] | [3][5][6] |
| Weights | tare 5,234 lb, light 5,820, mean 6,440, maximum 6,793 [1]; L2026 on trial 6,316 lb [6] | [1][6] |
| Top speed | **316 mph** at 18,000-20,000 ft (L2026, Rotol, +6¼ lb [6]; the report gives both heights); 316 mph at 17,750 ft (data sheet, mean weight [1]); 320 mph at 17,500 ft (L1547, DH two-pitch, 6,363 lb [5]); 314 mph at 20,000 ft and 261 mph at sea level (RAE chart, 1941 [7]); 324 mph at 15,600 ft [4]; the prototype 314 mph at 15,000 ft [6] | [1][4][5][6][7] |
| With +12 lb boost | 25-35 mph more below 15,000 ft [2] | [2][6] |
| Climb | **2,610 ft/min at sea level**, 2,640 at 10,000 ft; 20,000 ft in 8.35 min (L2026 [6]); 20,000 ft in 9.7 min at maximum weight [1]; the prototype 2,810 ft/min at 5,000 ft at 5,672 lb [10]; two-pitch P5170: 1,800 ft/min at 2,000 ft (forum, unverified [9]) | [1][6][9][10] |
| Ceiling | 33,500 ft at mean weight, 32,500 at maximum [1]; 33,750 ft (L2026, est. [6]); prototype 34,500 (est. [10]). Since #259 the game uses each plane's own ceiling (it was 30,000 ft for every plane) (`planes.md`) | [1][6][10] |
| Stall | **sources differ by weight:** prototype 77 mph flaps up, 57 mph flaps down at 5,672 lb [10]; Mk II pilot's notes 80-90 up, 60-75 down at 7,600-9,200 lb [11]; scaled to the Mk I's mean 6,440 lb (stall goes with the square root of weight): **74-82 mph clean, 55-61 mph flaps down (est.)** | [10][11] |
| Landing | 59 mph touchdown, 70 mph best approach (prototype [10]) | [10] |
| Fuel and range | 97 gal: two 34.5 gal wing tanks and a 28 gal reserve ahead of the cockpit [3]; range 585 mi at the most economical 212 mph at 20,000 ft, with a 20 gal allowance [1]; prototype 525 mi [4] | [1][3][4] |
| Endurance | **2.8 h (est.):** 585 mi at 212 mph [1] | [1] |
| Guns | **eight .303 in Browning Mk II**, four in each outer wing [3][1]; **1,150 rounds a minute** each [12]; **334 rounds a gun** [1] | [1][3][12] |
| Bombs | none: the data sheet's bomb tables are empty [1] | [1] |
| Flaps | split trailing-edge flaps, hydraulic, from the factory [2] | [2] |
| Turning | out-turned a captured Bf 109E in 1940 trials [13]; turn radius at 10,000 ft (Ackroyd and Lamont's recalculation): Hurricane I 663 ft, Spitfire IA 686 ft, Bf 109E-3 853 ft [14] | [13][14] |

## Colours

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

Historical, with **no national markings** (owner, 2026-12-04): no roundels (above, below or on the
fuselage), no fin flash, serials, squadron codes, yellow roundel rings or sky band.

- **Upper surfaces:** the Temperate Land Scheme, **Dark Earth and Dark Green** in a disruptive
  pattern [15][16]. Approximate screen colours (unofficial [17]): Dark Earth (BS 381C 450)
  `#745f46` (116, 95, 70), or `#7b6b4f` for BS 350; Dark Green (BS 381C 241) `#4f5241` (79, 82, 65).
- **Undersides, recommended (the 1940 standard until 6 June 1940): black and white.** **Night
  (black) under the left wing, White under the right** [15][16]. From AMO A154/39 (27 April 1939) the
  fuselage underside was split the same way, white on the right half and black on the left [15];
  before that, and on some aircraft, it stayed aluminium (silver), and many ailerons stayed silver
  [15]. Night is about `#282b2f` (40, 43, 47) [17]. The photo of No. 87 Squadron in France shows the
  white right underwing (`R/sources/photo-87sqn-lille-1939.jpg`).
- **Alternative (summer 1940): Sky** underneath, a pale duck-egg green ordered on 6 June 1940 and
  common by August [15][16]; BS 381C 210, about `#bbc9a5` (187, 201, 165) [17].
- **Spinner:** black in 1940 [16]; Sky from December 1940 [15].
- **How it could go on the blocks** (a suggestion for dispatch 2): each block is one colour, so each
  wing block and the fuselage become an upper slab and a lower slab (as the Bf 109B's two fuselage
  halves are). The pattern is simplified to whole blocks in the two colours, alternating: for
  example, the cowl Dark Green, the centre fuselage Dark Earth, the rear body Dark Green, the tail cone
  Dark Earth, the fin Dark Green; the left wing's inner block Dark Earth and outer block Dark Green, the
  right wing the other way round; the tailplane halves one each.

## Game values (proposed)

For a new plane the game column of `core/planes.cpp` is empty, so every value is the owner's to
approve. Scaled values use `PlaneScale` (`planes.md`, The scale).

| Field | Game today | Proposed | Basis | In the game |
|---|---|---|---|---|
| `id`, `name` | | `hurricane1`, "Hawker Hurricane I" | #250 | |
| `nation`, `role`, `year` | | UK, Fighter, 1938 | the roster; Which Hurricane I | hangar page 1931-39 |
| `top_mph` | | **316** | [1][6] | 203 u/s; dive limit 324 u/s |
| `climb_fpm` | | **2,610** | L2026 at sea level [6] | 16.6 u/s |
| `stall_mph` | | **70 (est.)** | clean about 78 mph (74-82 above), less the game's 11% for factory flaps (`upgrade.flap_stall`), as flaps always work in the game | 45 u/s |
| `turn_s` | | **17 (est.)** | between the game's P-36A (16 s, est.) and Bf 109B (18 s, est.): a light wing loading (25 lb/sq ft: 6,440 lb on 258 sq ft [1]) but modest power for its weight (1,030 hp [1], 0.16 hp/lb); it out-turned the Bf 109E [13][14] | 94°/s at its best turn speed (148 u/s) |
| `endurance_h` | | **2.8 (est.)** | 585 mi at 212 mph [1] | a 747 s tank at full throttle |
| `pitch_rate_deg_s` | | 60 | fighters | |
| `engines` | | 1 | | |
| `guns` | | **4 entries, each a pair of Brownings:** Rifle, **2,300 rpm**, **668 rounds**, `side_u` **-5.9, -5.0, 5.0, 5.9 (est.)** | 8 × 1,150 rpm [12], 334 rounds a gun [1]; ports traced at 4.77, 5.22, 5.67 and 6.12 u each side [18] | 153 rounds a second; see The eight guns |
| `gun_count` | | 4 | | |
| `bomb_lb`, `bombs` | | 0, 0 | [1] | the bombs are an upgrade |
| HP | | engine 40, wings 40, fuselage 60, tail 30 | the other fighters' split (`planes.md`, Damage) | |
| `size` | | **1.1 (est.)** | its model is 30.8 × 24.2 u against the P-36A's 29 × 22 u (size 1.0): the square root of the area ratio is 1.08 (the same rule gives the F-22's 1.6) | |
| `ceiling_ft` | | 0 | was the game's 30,000 ft; its own since #259 | |
| `model` | | a new `ModelId` (Hurricane) | | |
| Flaps | | **Factory** | split flaps [2]: `hurricane1` joins `factory_flaps()` | |

### The eight guns

`GunSpec` is one gun and `kMaxGuns` is 4, so the eight Brownings can't be eight entries. Options (no
code is changed here):

- **A (recommended): four entries, each a pair:** 2,300 rpm and 668 rounds, at ±5.0 u (the inner
  pairs) and ±5.9 u (the outer pairs). The same total fire, rounds and time on the trigger (17 s), four
  streams of fire from the wings, and no code change. Tracers (every 3rd round of each entry) come
  from four streams, not eight.
- **B: two entries, one bank of four a wing:** 4,600 rpm and 1,336 rounds at ±5.5 u. Leaves two
  entries free for a guns upgrade, but one stream a wing.
- **C: raise `kMaxGuns` to 8 (or 12 for the IIB upgrade):** real per-gun entries; it touches the
  fixed-size arrays and everything that walks them (weapons, the readout), outside the plane's data.

Also: the readout names the Rifle calibre ".30" (`calibre_name`), so it would read ".30" for the
.303s. And the firepower is real: 153 rifle rounds a second, about 4.6 times the He 51's 33, so an
enemy fighter's 25 HP engine fails in a fraction of a second on target.

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names as they would appear in
`core/upgrades.cpp`'s table (23 characters at most, like the existing ones).

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `12 BROWNINGS (IIB)` | R | The Mk IIB's 12-gun wing (two more Brownings each side, outboard of the landing lights), trialled June-July 1940 [3]. With option A each pair entry becomes three guns (3,450 rpm, 1,002 rounds). *Alternative:* `2 x 20 MM OERLIKON` (R, a 1940 trial fit in underwing pods, flown by No. 151 Squadron [3]), but cannon are the Hurricane IIc's mark (step 7) and need a free gun entry. |
| Engine | `100 OCTANE, 12 LB BOOST` | R | 100-octane fuel from early 1940 allowed +12 lb emergency boost: 1,310 hp at 9,000 ft and 25-35 mph more below 15,000 ft [2][3][6]. The game's engine upgrade (about +10% speed, +13% climb) is about that. *Alternative:* `MERLIN XX (MK IIA)` (R, the close variant). |
| Fuel | `2 x 40 GAL WING TANKS` | R | Fixed cylindrical 40 gal tanks under each wing on the Mk Is ferried to Malta and North Africa [3]; fixed, like every game tank. |
| Armour | `ARMOUR, ARMOURED SCREEN` | R | About 70 lb of head and back armour from around May 1940 and an armoured glass panel in the windscreen [3]; squadron records note rear armour fitted from March to May 1940 and bullet-proof windscreen sections from October 1939 [6]. |
| Bombs | `2 x 250 LB BOMBS (IIB)` | R (close variant) | The Mk IIB fighter-bomber carried two 250 lb or two 500 lb bombs [2]; the 250 lb is the UK's period bomb in #250. |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger ammo boxes: 334 to 501 rounds a gun. |
| Flaps | Factory | | Split flaps from the factory [2]. |

## The reference drawing

- **Traced from** the CC0 Wikimedia three-view [18] (made from the aviastar drawing), scaled so the
  span is the real 40 ft: 30.8 u. The traced length is 24.1-24.2 u (31 ft 4-5 in against the real
  31 ft 5 in [1]), the in-flight height 6.6 u (8 ft 6 in).
- **The source's front view runs about 7% tall** against its own side view (it is drawn in the ground
  attitude), so the front view's heights come from the side view and only its widths and wing line are
  traced.
- **Origin:** x 0 on the centreline, y 0 at mid-length (nose +12.05, rudder -12.05), z 0 at
  mid-fuselage (the spinner axis is at z 0.44).
- **Gear up** (it retracted inward), as the P-36A's model.
- **The block plan** (`reference.txt`; its comments give each tapered block's end sections):
  - Engine: spinner, nose (tapering to the spinner), cowl, exhaust stacks.
  - Fuselage: the centre fuselage, the spine behind the canopy, the radiator bath under the
    centre section, the wing root fillets, the aerial mast (optional: 0.16 u thick).
  - Cockpit: the canopy, the pilot.
  - LeftWing and RightWing: inner, outer and tip blocks a side, thick at the root and stepping up
    with the dihedral (the wing's mid-line rises 0.55 u, about 2.7°, as traced).
  - Tail: rear body, tail cone, ventral keel, the fin in four pieces (root, fin, top, tip) to follow
    its rounded outline, the tailplane and its two tips.
- **The radiator is planned as Fuselage, not Engine.** An Engine block under the cockpit would make
  side hits there count as engine hits before cockpit hits (`core/hitbox.cpp`, `zone_at`).

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above): the 1940 standard, 1938,
four pairs with the ".303" label, stall 70, the estimates as proposed but `size` 1.0, the red spinner,
12 Brownings and 100 octane. The undersides (6) and readability (8) went to the paint pictures, and
the owner picked from them on 2026-12-04: Sky undersides, the camouflage true, and the red, white
and blue bands.

1. **The standard:** the 1940 Rotol Hurricane (recommended), the 1939 two-pitch one, or the early
   fabric-wing one?
2. **The year:** 1938 (the type's service entry; hangar page 1931-39) for a plane flying the 1940
   standard?
3. **The eight guns** (above): four pairs (recommended), two banks, or a larger `kMaxGuns`? And the
   ".30" label for the .303s.
4. **Stall:** 70 mph (clean less the game's factory-flap 11%, recommended), 61 mph (the real
   flaps-down stall at mean weight), or 78 mph (clean)?
5. **The (est.) values:** turn 17 s, endurance 2.8 h, `size` 1.1, the gun offsets ±5.0 and ±5.9 u.
6. **The undersides:** black and white (recommended, the period of this standard), or Sky? Is the
   black-and-white scheme fine under "no national markings" (it was an identification scheme, not an
   insignia)? Split fuselage belly, or silver?
7. **The spinner:** black, as real, or the game's usual red spinner?
8. **Readability:** Dark Earth and Dark Green were made to hide over English farmland, which is the
   game's ground. The colours may need lifting a little against the fields (as the Bf 109B's
   "clear of the fields" green), or keep them true?
9. **The upgrades:** the guns row (12 Brownings, or a cannon trial fit?) and the engine row (100
   octane, or the Merlin XX?).
10. **The height figures conflict** (10 ft 6 in against 13 ft 1.5 in); the drawing uses the traced
    in-flight height, which the model needs.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** the day fighters' of August to November 1940, to match its Sky undersides, in the RAF's
  dull colours: Type B on the upper wings (49 in, est., at x ±10.5, y 4.0), Type A under them
  (50 in), Hawker's A1 on the fuselage (45 in: a 35 in Type A in a 5 in yellow ring, at y -2.1), and
  the 1940 fin flash (27 by 24 in, three 8 in stripes, red forward, its rear edge on the hinge at
  y -10.9, its base on the tailplane, z 0.8).
- **Spinner:** black, Night {40, 43, 47} (normal until Sky spinners came with the Sky band).

## Sources

1. [Air Ministry data sheet, Hurricane I, Merlin III (card 1, 6.8.41), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/hurricane/hurricane-I-ads.jpg)
2. [Wikipedia: Hawker Hurricane](https://en.wikipedia.org/wiki/Hawker_Hurricane) (the Mk IIC specifications are Jane's, Bridgman 1946)
3. [Wikipedia: Hawker Hurricane variants](https://en.wikipedia.org/wiki/Hawker_Hurricane_variants)
4. [HistoryOfWar: Hawker Hurricane I](https://www.historyofwar.org/articles/weapons_hawker_hurricaneI.html)
5. [A&AEE: Hurricane L1547, trials with a two-pitch metal airscrew (January 1939)](http://www.wwiiaircraftperformance.org/hurricane/l1547.html)
6. [WWII Aircraft Performance: Hurricane I](http://www.wwiiaircraftperformance.org/hurricane/hurricane-I.html), with [A&AEE: Hurricane L2026, Merlin III, Rotol (June 1940)](http://www.wwiiaircraftperformance.org/hurricane/l2026.html) and its boost and squadron armour records
7. [RAE chart, Hurricane I, Merlin III (26.8.41)](http://www.wwiiaircraftperformance.org/hurricane/hurricane-I-raechart.jpg)
8. [Ministry of Aircraft Production letter, 29 June 1940: two-pitch conversions; new Hurricane Is all Rotol](http://www.wwiiaircraftperformance.org/hurricane/hurricane-csprop.jpg)
9. [ww2aircraft.net forum: Hawker Hurricane Mk.I propellers](https://ww2aircraft.net/forum/threads/hawker-hurricane-mk-i-propellers.49602/) (a forum, so unverified)
10. [A&AEE: Hawker F.36/34 K5083, the prototype (April 1936)](http://www.wwiiaircraftperformance.org/hurricane/k5083.html)
11. [Pilot's Notes, Hurricane IIA, IIB, IIC, IID and IV (AP 1564B), via Aviation of WWII](https://airpages.ru/eng/uk/hur_08.shtml)
12. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the British .303 Mk II: 1,150 rounds a minute)
13. [W/Cdr G.H. Stainforth: turning circles of the Me 109, Spitfire and Hurricane (9 June 1940)](http://www.wwiiaircraftperformance.org/hurricane/109-spit-hurri-turn.pdf)
14. [AeroCorner: Hawker Hurricane](https://aerocorner.com/aircraft/hawker-hurricane/) (Mason's 1967 table and Ackroyd and Lamont's recalculated radii)
15. [Dinger's Aviation Pages: RAF black and white undersides](https://dingeraviation.net/articles/blackandwhite.htm)
16. [Classic Warbirds: Fighter Command camouflage during the Battle of Britain](https://www.classicwarbirds.co.uk/articles/fighter-command-camouflage-during-the-battle-of-britain.php)
17. [W3Schools: British Standard colours](https://www.w3schools.com/colors/colors_british.asp) (unofficial screen approximations of BS 381C)
18. [Wikimedia Commons: Hawker Hurricane 3-view (CC0)](https://commons.wikimedia.org/wiki/File:Hawker_Hurricane_3-view.svg)
