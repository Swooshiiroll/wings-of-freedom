# Real planes, nations and eras

Every plane in the game but the XF-77 Starling easter egg is a real aircraft, with its real stats
kept in their real proportions. The XF-77 Starling (`planes/xwing.md`, internal id `xwing`) is the
game's one fictional exception, with published figures for the T-65B it is inspired by where they
exist and game estimates otherwise. Written from the
owner's answers of 2026-11-26 (five question rounds). It replaces the single invented fighter in
`flight.md` with a roster.

Numbers marked **(est.)** are estimates where sources give nothing or conflict; the owner checks
them. Every game value is a **(start)** value in `tuning.txt`.

## How real: real readouts, scaled action

- **Each plane's stats come from the real aircraft**: top speed, climb, stall speed, endurance,
  turning, guns, rate of fire, ammunition and bomb load. A faster or tighter-turning plane really
  is faster or tighter-turning in the game, by the same ratio.
- **The HUD shows the real numbers:** mph, feet and rounds per minute.
- **Fixed scale factors keep the action arcade-paced.** Taken literally, the P-26 would need
  about 18 s for a full circle and 5 minutes to climb 12,000 ft.

### The scale

| What | Factor (start) | So that |
|---|---|---|
| Speed | **0.641 u/s per mph** (the readout is 1.56 mph per u/s) | the P-26A's real 234 mph is today's 150 u/s |
| Turning | the real sustained turn rate **× 4.44** | the P-26A's (est.) 16 s full circle takes today's 3.6 s |
| Climb | **0.00636 u/s per ft/min**, then a **third** of every climb and dive becomes height | the P-26A's real 2,360 ft/min is 15 u/s of climbing, 5 u/s of height: deck to 30,000 ft in about 2 minutes (owner, 2026-11-27) |
| Stall | the real stall speed, scaled like speed | |
| Dive limit | **1.6 ×** the plane's top speed | |
| Endurance | the P-26A's tank lasts **8 minutes** (480 s) at full throttle; others in proportion to their real endurance | doubled (owner, 2026-11-27), as climbing takes longer |
| Guns | the **real rounds per minute and ammunition**, in real time | |
| Model scale | **1.3 ft (0.39 m) per u** for the planes' models, exactly for new and redone ones | every model the right size next to the others: the P-26A's real 27 ft 11.5 in span is 21.5 u (the old models are within 2% of it: today's P-26A is 21.5 u, redone at the exact scale, #183; it was 22 u, measured 2026-12-01, the plane pipeline #177) |

- Gravity (90 u/s²) and the pitch rate stay game values. The pitch rate is 60°/s for fighters
  and 30°/s for bombers.
- The flight model's thrust and drag are worked out per plane so that it hits its scaled top
  speed and climb, with level flight on a third of full power (flight.md, Flight).

## Eras

| Era | Years | |
|---|---|---|
| Pre-war | 1930s | **v0.1** starts here |
| WWII | 1939-45 | |
| Korea | 1950-53 | the first jets |
| Vietnam | 1960s-70s | |
| Cold War | 1980s-90s | |

The campaign moves through them, each unlocking the next.

## Nations and sides

- **Six nations:** the US, the UK, Germany, Italy, Japan and the USSR.
- **You choose your country before a mission**, Axis or Allied, and fly its planes.
- **Each mission is against one nation of the other side.**
- **Sides follow history:**
  - **Pre-war and WWII:** the Allies (US, UK, USSR) against the Axis (Germany, Italy, Japan).
  - **Korea onwards:** the West (US, UK, with Germany, Italy and Japan flying Western types)
    against the East (USSR, and China later).
- **Maps by theatre:** the European farmland now, and a Pacific map later for Japan.
- **Each nation's planes have their own colour schemes,** so friend and foe read apart, and every
  real fighter wears its **real national insignia** at real size and place, of its year, with its
  real spinner (owner, 2026-12-09, #294; `insignia.md` has each plane's set). The bombers, the F-22
  and the XF-77 Starling have none.

## v0.1: the US against Germany, pre-war

You fly the US, Germany or the UK. The other side is the enemy (`aircraft_roster.md`, The enemy). Each
nation's fighters form its **aircraft tree** (`aircraft_tree.md`).

### The planes

| | Boeing P-26A | Heinkel He 51B | Martin B-10B | Heinkel He 111B-2 |
|---|---|---|---|---|
| Nation, role | US fighter | German fighter | US bomber | German bomber |
| In service | 1934 | 1935 | 1935 | 1937 |
| Top speed | 234 mph [1][2] | 205 mph at sea level [3] | 213 mph [5] | 230 mph at 13,000 ft [7] |
| Climb | 2,360 ft/min [4] | 2,340 ft/min (1,000 m in 1 min 24 s) [3] | 1,380 ft/min [5] | 1,000 ft/min (est.) |
| Stall | 79 mph without flaps, 70 with (est., from its landing speeds [2]) | 59 mph (est., its 95 km/h landing speed [3]; owner, 2026-12-08, #184; 62 until then) | 65 mph (est.) | 75 mph (est.) |
| Full circle (real) | 16 s (est.) | 13 s (est., biplane) | 30 s (est.) | 34 s (est.) |
| Endurance | 1.8 h (360 mi) [2] | 2.0 h (est.) | 6.4 h (1,240 mi) [6] | 3 h (est.) |
| Engines | 1 | 1 | 2 | 2 |
| Guns | 2 × .30 cal, synchronised (owner, 2026-11-27; the .50 is an upgrade) | 2 × 7.92 mm MG 17, synchronised, 500 rounds each [3] | 3 × .30 cal: nose, dorsal, ventral [5][6] | 3 × 7.92 mm MG 15: nose, dorsal, ventral [7] |
| Rate and ammo | ~1,000 rounds/min each (est.), 500 rounds each [129] | ~1,000 rounds/min each (est.) | ~1,000 rounds/min each (est.); 500 rounds each (est.) | ~1,000 rounds/min each (est.); 750 rounds each (ten 75-round drums, est.) |
| Bombs | 2 × 100 lb (200 lb max [2]) | none as built (the 6 × 10 kg were the C-1/C-2's; owner, 2026-12-06, `factory_fits.md`) | 4 × 500 lb (2,260 lb max [5]) | 6 × 250 kg (1,500 kg max [7]) |
| Crew | pilot | pilot | pilot, 3 gunners (the B-10B's crew of 4) | pilot, 3 gunners |
| Colours | olive drab, chrome yellow wings and tail | RLM 02 (owner, 2026-12-08, #184; light grey until then) | true blue fuselage, chrome yellow wings | dark green and brown splinter, pale blue underneath |

Notes:
- **P-26A stall:** its flaps were a retrofit that cut the landing speed from 82.5 to 73 mph
  [2]. Here the plane comes without them (stall 79 mph) and flaps are an upgrade (70 mph;
  `aircraft_tree.md`). Owner, 2026-12-01.
- **P-26A climb:** some sources give "719 ft/min", which is really **719 m/min (= 2,360 ft/min)**.
- **He 111B-2 speed:** sources range from 230 to 242 mph. The 242 mph figure is the later
  E-series [7].
- **P-26A guns:** two .30s (owner, 2026-11-27), as P-26As carried; the other real fit, one .30 and
  one .50 (600 rounds/min and 200 rounds [13], estimates), is its gun upgrade.

### The tree's other fighters

| | Boeing P-12E | Arado Ar 65E | Curtiss P-36A | Messerschmitt Bf 109B-1 |
|---|---|---|---|---|
| Nation, tree step | US, 1 | Germany, 1 | US, 3 | Germany, 3 |
| In service | 1931 | 1933 | 1938 | 1937 |
| Top speed | 189 mph at 7,000 ft [14][15] | 186 mph [16][17] | 313 mph at 10,000 ft [18] | 292 mph at 13,000 ft [19][20] |
| Climb | 1,920 ft/min [128] (owner, 2026-12-08, #185; 1,900 until then, estimated from 10,000 ft in 5.8 min [15]) | 2,086 ft/min [16][17] | 3,400 ft/min [21][130] | 2,200 ft/min [20] |
| Stall | 55 mph (est.) | 60 mph (est.) | 74 mph (est.) | 75 mph (est.) |
| Full circle (real) | 12 s (est., biplane) | 13 s (est., biplane) | 16 s (est.) | 18 s (est.) |
| Endurance | 3.5 h (570 mi) [14] | 2.3 h (350 mi) [16] | 2.3 h (est.) | 1.5 h (est.) |
| Guns | 2 × .30 cal, 600 rounds each [14] | 2 × 7.92 mm MG 17, 500 each [16][17] | 1 × .50 (200, est.) + 1 × .30 (500, est.) [18] | 2 × 7.92 mm MG 17, 500 each (est.) [19][22] |
| Bombs | 2 × 122 lb (244 lb [14]; 116 lb each until 2026-12-06) | none (its 10 kg magazine was dropped from the 65E [16]) | none [18] | none |
| Colours | olive drab, chrome yellow wings and tail | RLM 02, grey-green | natural metal overall (owner, 2026-12-08: the yellow wings and tail weren't the P-36A's) | RLM 70 and 71 splinter over 65 (owner, 2026-12-08, #188; dark grey-green over pale blue until then) |

Their game values:

| | P-12E | Ar 65E | P-36A | Bf 109B |
|---|---|---|---|---|
| Top speed (u/s) | 121 | 119 | 201 | 187 |
| Best climb (u/s) | 12.2 | 13.3 | 21.6 | 14.0 |
| Stall (u/s) | 35 | 38 | 47 | 48 |
| Turn rate at best turn speed | 133°/s | 123°/s | 100°/s | 89°/s |
| Tank at full throttle | 933 s | 613 s | 613 s | 400 s |

- **The P-26A, P-12E and P-36A redone (#183, #185, #187; owner, 2026-12-08):** each model rebuilt
  from its reference drawing at exactly 1.3 ft per u (`design/planes/<id>.md`): the P-26A 21.5 by
  18.15 u, the P-12E 23.1 by 15.6 u, the P-36A 28.7 by 21.9 u. The P-12E's cowl guns at ±0.35 u and
  the P-36A's at ±0.4 u (both ±1.0 before), and their gun fits with them; `size` 1.0 for all
  three. **The paint (owner, 2026-12-08, picked from the pictures, `paint_jobs.md`): plain** for all
  three, the P-26A and P-12E in olive drab with chrome yellow wings and tail, the P-36A in natural
  metal; no ID marks. Their insignia (#294): the pre-war Army set, red-centred stars over and
  under both wings and the rudder stripes; bare metal hubs, the P-36A's spinner natural metal.
- **The He 51B, Ar 65E and Bf 109B redone (#184, #186, #188; owner, 2026-12-08):** each model
  rebuilt from its reference drawing at exactly 1.3 ft per u, its old origin kept
  (`design/planes/<id>.md`): the He 51B 27.8 by 21.2 u, the Ar 65E 28.3 by 21.2 u, the Bf 109B 24.9
  by 21.6 u. The He 51B's stall 59 mph (its 95 km/h landing speed); each pair of MG 17s at its real
  troughs, the He 51B's at ±0.4 u, the Ar 65E's at ±0.5 u and the Bf 109B's at ±0.27 u (all ±1.0
  before), and their gun fits with them; `size` 1.0 for all three. **The paint (owner, 2026-12-08,
  picked from the pictures, `paint_jobs.md`): plain,** the He 51B and Ar 65E in RLM 02, the Bf 109B
  in RLM 70 and 71 splinter over 65; no ID marks. Their insignia (#294): the Ar 65E's 1933 tail
  flags (to port the red band and white disc with a Balkenkreuz, to starboard the black-white-red
  stripes); the He 51B's and Bf 109B's narrow outlined crosses and the flag on both faces; never a
  swastika. Spinners RLM 02 (He 51B, Ar 65E) and RLM 70 (Bf 109B).

### Their game values (from the scale)

| | P-26A | He 51B | B-10B | He 111B-2 |
|---|---|---|---|---|
| Top speed (u/s) | 150 | 131 | 137 | 147 |
| Best climb (u/s) | 15.0 | 14.9 | 8.8 | 6.4 |
| Stall (u/s) | 51 (45 with flaps) | 38 | 42 | 48 |
| Turn rate at best turn speed | 100°/s | 123°/s | 53°/s | 47°/s |
| Best turn speed (0.73 × top) | 110 | 96 | 100 | 108 |
| Dive limit (u/s) | 240 | 210 | 218 | 236 |
| Tank at full throttle | 240 s | 267 s | 853 s | 400 s |
| Pitch rate | 60°/s | 60°/s | 30°/s | 30°/s |

### The UK's first fighters (#250)

The owner approved them on 2026-12-04; each plane's research, sources and decisions are in
`design/planes/<id>.md`. They are the UK's line.

| | Hawker Fury I (`fury1`) | Gloster Gauntlet II (`gauntlet2`) | Gloster Gladiator I (`gladiator1`) |
|---|---|---|---|
| Nation, line step | UK, 1 | UK, 2 | UK, 3 |
| In service | 1931 [34] | 1936 (the Mk II) [36] | 1937 [38] |
| Top speed | 207 mph at 14,000 ft [35] | 230 mph at 15,800 ft [36] | 253 mph at 14,500 ft [38][39] |
| Climb | 2,260 ft/min (est. from 10,000 ft in 4 min 25 s [34][35]) | 2,300 ft/min [36] | 2,300 ft/min [38] |
| Stall | 60 mph (est.) | 55 mph (est., from its landing speeds) | 53 mph, with its flaps [38] |
| Full circle (real) | 13 s (est., biplane) | 13 s (est., biplane) | 13 s (est., biplane) |
| Endurance | 1.7 h (est., 305 mi [35]) | 2.3 h (est., 460 mi [36]) | 2.0 h [38] |
| Guns | 2 × Vickers .303, synchronised, 600 each [35], 850 rounds/min [40] | 2 × Vickers .303, synchronised, 600 each [37], 850 rounds/min [40] | 2 × Vickers .303 (600 each, 850 rounds/min [40]) and 2 × Lewis under the lower wings (one 97-round drum, about 800 rounds/min [41]) [38][39] |
| Bombs | none (an upgrade) | none (an upgrade) | none (an upgrade) |
| Flaps | none (an upgrade) | none (an upgrade) | from the factory [38] |
| Colours | silver, plain (owner, 2026-12-08, #289; until then red, white and blue bands round the fuselage) | the same | the same |

Their game values (from the scale):

| | Fury I | Gauntlet II | Gladiator I |
|---|---|---|---|
| Top speed (u/s) | 133 | 147 | 162 |
| Best climb (u/s) | 14.4 | 14.6 | 14.6 |
| Stall (u/s) | 38 | 35 | 34 |
| Turn rate at best turn speed | 123°/s | 123°/s | 123°/s |
| Tank at full throttle | 453 s | 613 s | 533 s |

- **Hit size 1.0 and fighter HP** for all three (engine 40, each wing 40, fuselage 60, tail 30).
- **Insignia and spinners (#294):** Type A roundels in the RAF's bright colours on the top of the
  upper wing, under the lower and on the fuselage, the Fury's rudder striped red, white and blue;
  the Fury's boss polished metal, the Gauntlet's and Gladiator's bare metal. The Gladiator's
  struts, cabane and legs silver-grey and its cowling natural metal.
- **The paint: plain silver** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`). Until
  then, picked from pictures (owner, 2026-12-04, row c2 of `out/agents/plane/paint-<id>.png`):
  silver with red, white and blue bands round the rear fuselage (three, red in front, 1.2 u each),
  on the fuselage only. No national markings.

Then the monoplanes, each flown to the standard its research recommends:

| | Hawker Hurricane I (`hurricane1`) | Supermarine Spitfire I (`spitfire1`) |
|---|---|---|
| Nation, line step | UK, 4 | UK, 5 |
| In service | 1938 (No. 111 Squadron from December 1937 [44]); flown to its 1940 standard: metal wings, Rotol constant-speed propeller, Merlin III, 87 octane | 1939 (No. 19 Squadron from August 1938 [45]); flown as in early 1940: Merlin III, constant-speed propeller, 87 octane, no back armour |
| Top speed | 316 mph at 18,000-20,000 ft [42][43] | 354 mph at 18,900 ft [46] |
| Climb | 2,610 ft/min [43] | 2,895 ft/min at 10,000 ft [45][46] |
| Stall | 70 mph, with its flaps (est., from the prototype's 77 and 57 mph [43] at the Mk I's weight [42]) | 64 mph, flaps and wheels down [48] |
| Full circle (real) | 17 s (est.) | 17 s (est., from RAE's 19 s at 12,000 ft [46]) |
| Endurance | 2.8 h (est., 585 mi at 212 mph [42]) | 1.5 h (est., 395 mi [47]) |
| Guns | 8 × Browning .303 in the wings, 334 rounds each [42], 1,150 rounds/min [49] | 8 × Browning .303 in the wings, 300 rounds each [45], 1,150 rounds/min [49] |
| Bombs | none (an upgrade) | none (an upgrade) |
| Flaps | from the factory [44] | from the factory [45] |
| Colours | Dark Earth and Dark Green over Sky, plain (owner, 2026-12-08, #289; until then red, white and blue bands round the fuselage) | the same |

Their game values (from the scale):

| | Hurricane I | Spitfire I |
|---|---|---|
| Top speed (u/s) | 203 | 227 |
| Best climb (u/s) | 16.6 | 18.4 |
| Stall (u/s) | 45 | 41 |
| Turn rate at best turn speed | 94°/s | 94°/s |
| Tank at full throttle | 747 s | 400 s |

- **The eight guns are four entries, each a pair** at twice one gun's rate and rounds (owner,
  2026-12-04): 2,300 rounds/min each; the Hurricane's 668 rounds a pair at ±5.0 and ±5.9 u, the
  Spitfire's 600 at ±6.1 and ±8.7 u (their real places). The hangar counts the barrels.
- **Hit size 1.0 and fighter HP**, as the biplanes; a black spinner (#294).
- **The Hurricane is the widest fighter** (30.8 u, its real 40 ft): its sprites take a double cell,
  as the F-22's do.
- **The paint**, picked from pictures (owner, 2026-12-04): the **true 1940 camouflage**, Dark Earth
  {116, 95, 70} and Dark Green {72, 72, 55} (BS 381C 641, one green for both) as built, not
  lightened; **Sky** {187, 201, 165} underneath (BS 381C 210, from June 1940 [62]); **plain** (owner,
  2026-12-08, #289), no longer with the UK's red, white and blue bands round the rear fuselage.
  Their insignia (#294): the day fighters' set of August to November 1940 in the RAF's dull
  colours, B on the upper wings, A under them, A1 on the fuselage and the 1940 fin flash.

### The UK's bombers (#250)

The owner approved them on 2026-12-04; each plane's research, sources and decisions are in
`design/planes/<id>.md`. They are the UK's bombers (`bombers_of`, `bomber_line`):
the Heyford flies the first raids, the Blenheim I takes over from wave 9.

| | Handley Page Heyford IA (`heyford`) | Bristol Blenheim I (`blenheim1`) |
|---|---|---|
| Nation, role | UK, early bomber | UK, later bomber |
| In service | 1933 (No. 99 Squadron, November 1933) [50][51] | 1937 (No. 114 Squadron, March 1937) [57] |
| Top speed | 142 mph at 13,000 ft [50][53] | 285 mph at 15,000 ft [56][58] |
| Cruise | 115 mph [51][53] | 200 mph [58] |
| Climb | 700 ft/min [52] | 1,540 ft/min [58] |
| Stall | 55 mph (est., from the B-6A's wing loading) | 85 mph, flaps up (84.5 mph measured at 11,400 lb [60]) |
| Full circle (real) | 28 s (est.) | 30 s (est.) |
| Endurance | 8.0 h (est., 920 mi at 115 mph [51]) | 5.6 h (est., 1,125 mi [56][58] at 200 mph) |
| Engines | 2 | 2 |
| Guns | 3 × Lewis .303: nose, dorsal and the ventral "dustbin" [50][51], 700 rounds/min [54], 582 rounds each (est., six 97-round drums) | 1 × Vickers K .303 in the dorsal turret, 950 rounds/min, 400 rounds [61]; the pilot's fixed Browning in the port wing (1,140 rounds/min, 400 rounds est.) in its data only: raiders never fire fixed guns |
| Bombs | 10 × 250 lb (2,500 lb [50]) | 4 × 250 lb (1,000 lb [56][57][61]) |
| Raid height | up to 12,000 ft (ceiling 21,000 ft [50]) | up to 15,000 ft (ceiling 27,280 ft [59]) |
| Crew | pilot, 3 gunners | pilot, 1 gunner |
| Colours | NIVO dark grey-green overall [55], red, white and blue bands round the fuselage | Dark Earth and Dark Green over Night, red, white and blue bands round the fuselage |

Their game values (from the scale):

| | Heyford | Blenheim I |
|---|---|---|
| Top speed (u/s) | 91 | 183 |
| Cruise (u/s) | 74 | 128 |
| Best climb (u/s) | 4.5 | 9.8 |
| Stall (u/s) | 35 | 54 |
| Turn rate at best turn speed | 57°/s | 53°/s |
| Tank at full throttle | 2,133 s | 1,493 s |
| Pitch rate | 30°/s | 30°/s |

- **Hit size 2.0**, as every bomber; the Heyford the early bombers' HP (engines 45, each wing 75,
  fuselage 120, tail 45), the Blenheim I the later ones' (60, 100, 160, 60). No upgrades.
- **Gunners:** hits go only to the gunners a plane carries: the Blenheim I's nose and ventral places
  take none.
- **The models,** at exactly 1.3 ft per u, two sprite cells wide: the Heyford 57.7 × 44.6 u (its
  dustbin lowered, the gunners' heads as `Cockpit` blocks, as on the B-6A), the Blenheim I 43.3 ×
  30.6 u. The game's red spinner on each engine.
- **The paint**, picked from pictures (owner, 2026-12-04, row c of
  `out/agents/plane/paint-<id>.png`): the true period colours, the Heyford NIVO {64, 71, 53}
  overall and the Blenheim I Dark Earth and Dark Green over Night {40, 43, 47} (Night a third of
  the way up its fuselage sides), each with the UK's **red, white and blue bands** round the rear
  fuselage, three like the fighters' (1.2 u each), **on the fuselage only** (owner, 2026-12-04: row c's bands
  across the wings are gone). No national markings; the red spinners and hubs stay.

### Germany's fighters of 1939-42 (#246)

The owner approved them on 2026-12-04; each plane's research, sources and decisions are in
`design/planes/<id>.md`. They are Germany's steps 4, 6 and 7 in `aircraft_roster.md` (Phase 3), in the
line since 2026-12-05.

| | Messerschmitt Bf 109E-3 (`bf109e3`) | Messerschmitt Bf 109F-4 (`bf109f4`) | Focke-Wulf Fw 190A-3 (`fw190a3`) |
|---|---|---|---|
| In service | 1939 (the hangar's 1931-39 page) [67]; flown as in summer 1940: DB 601A, no armour plate | 1941 [67]; as delivered in 1941, the DB 601E at 1.3 ata | 1942 (the Channel units from March 1942) [77]; de-rated, as measured in mid-1942 |
| Top speed | 345 mph at 5,000-6,000 m [63] | 395 mph at 6,000 m [70] | 375 mph at 18,000 ft (measured) [73][74] |
| Climb | 2,840 ft/min [64] | 3,650 ft/min (2 km in 1.8 min) [69][70] | 3,050 ft/min [73][74] |
| Stall | 72 mph (est.: the measured 81 mph clean [65] less 11% for its factory flaps) | 77 mph (est., the E-3's method) | 105 mph, gear and flaps down (measured) [75] |
| Full circle (real) | 21 s (est.) | 21 s (est.) | 21 s (est.) |
| Endurance | 1.5 h (est., 410 mi at about 270 mph [63][67]) | 1.5 h (est., 440 mi [72]) | 1.7 h (est., 1 h 40 min at the recommended cruise [76]) |
| Guns | 2 × MG 17 over the engine, 1,000 rounds each, and 2 × 20 mm MG FF in the wings, a 60-round drum each [66], 520 rounds/min [68] | 1 × MG 151/20 through the hub, 200 rounds, 700 rounds/min (est.) [69][71], and 2 × MG 17, 500 each [69] | 2 × MG 17 (900 each), 2 × MG 151/20 in the wing roots (250 each), 2 × MG FF outboard (60 each) [73][78][68] |
| Bombs | none (an upgrade) | none (an upgrade) | none (an upgrade) |
| Flaps | from the factory [65] | from the factory [67] | from the factory [73] |
| Colours | RLM 71 and 02 over 65, mottled sides; plain (#289; until then a yellow nose and rudder [79][80]) | RLM 74 and 75 over 76, mottled sides; plain (#289; until then the whole nose yellow, the 1940 "yellow motor-nose", and the rudder [79][81]) | RLM 74 and 75 over 76, 76 sides with patches of 75; plain (#289; until then the whole cowling yellow and the rudder [79][82]) |

The synchronised MG 17s fire 1,000 rounds/min (est.), as the game's other MG 17s.

Their game values (from the scale):

| | Bf 109E-3 | Bf 109F-4 | Fw 190A-3 |
|---|---|---|---|
| Top speed (u/s) | 221 | 253 | 240 |
| Best climb (u/s) | 18.1 | 23.2 | 19.4 |
| Stall (u/s) | 46 | 49 | 67 |
| Turn rate at best turn speed | 76°/s | 76°/s | 76°/s |
| Tank at full throttle | 400 s | 400 s | 453 s |

- **Hit size 1.0 and fighter HP** (engine 40, each wing 40, fuselage 60, tail 30) for all three, and
  an RLM 70 spinner (#294).
- **The guns:** the E-3's four, one gun an entry, the MG 17s at ±0.27 u and the MG FFs at ±5.38 u;
  the F-4's three, the cannon on the middle line and the MG 17s at ±0.28 u; **the Fw 190A-3's six in
  four entries** (owner, 2026-12-04), each gun type at its own rate, rounds and burst: the MG 17 pair
  and the MG 151/20 pair on the middle line (2,000 and 1,400 rounds/min, 1,800 and 500 rounds,
  `barrels` 2), each MG FF alone at ±6.2 u. The hangar counts the barrels.
- **Upgrades,** every one a real fit: the E-3's E-2 motor cannon, DB 601N, 300 l drop tank, head
  and back armour and SC 250; the F-4's R1 gondolas, 1.42 ata, drop tank, armour glass and tank
  plate, SC 250; the Fw 190A-3's A-6 outer MG 151/20s, full power (about 412 mph), drop tank, the
  A-3/U3's extra armour, SC 250. Each bomb upgrade is one 250 kg (551 lb) bomb.
- **The models,** at exactly 1.3 ft per u, one fighter cell each: the E-3 24.9 × 21.8 u, the F-4
  25.0 × 22.55 u, the Fw 190A-3 26.5 × 22.1 u.
- **The paint: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`): the period
  colours with no ID marks (no codes or numbers), the nose and rudder in the camouflage, as each
  plain look was pictured, and since #294 the 1939-43 crosses (wide on the fuselage and
  underneath, narrow on top, outlined; a cross on the fin where the swastika was): **the Bf 109E-3** the nose's
  sides mottled and RLM 71 on top, 65 under it, the rudder mottled; **the Bf 109F-4** as the G-6's
  plain look (c), 76 under the exhausts, the mottle and 74 on top, the rudder mottled; **the Fw
  190A-3** its cowling's lower chamfer 76, the rest 74 and 75 as the splinter runs, the rudder 76.
  RLM 70 spinners on all three (#294). Until then (owner, 2026-12-05): a yellow nose and rudder,
  the E-3's row (a), the F-4's row (d), the A-3's row (c).
- **One set of RLM colours for every German plane** (owner, 2026-12-05; screen estimates, no source
  gives sRGB values): 1940's RLM 71 {76, 86, 62}, 02 {118, 128, 104} and 65 {146, 172, 196}, the
  sides' mottled 65 {124, 138, 136}; 1941-42's RLM 74 {72, 80, 76}, 75 {112, 110, 120} and 76 {178,
  192, 198} (the Bf 109F-4's research), the sides' mottled 76 {150, 160, 164}. (The old ID marks'
  RLM 04 yellow {232, 172, 32}, the Bf 109E-3's research, is no longer used: #289.)

### Germany's fighters of 1940-42: the Bf 110C and the Ju 87D (#246)

The owner approved them on 2026-12-04 (#246); each plane's research, sources and decisions are in
`design/planes/bf110c.md` and `ju87d.md`. In the German line since 2026-12-05 (its steps 5 and 8,
`aircraft_roster.md`).

| | Messerschmitt Bf 110C (`bf110c`) | Junkers Ju 87D (`ju87d`) |
|---|---|---|
| Nation, role | Germany, twin fighter (step 5) | Germany, attack plane flown as a fighter (step 8) |
| In service | 1940; flown as the C-4 of summer 1940 without its crew armour (its upgrade), two DB 601A | 1942; the D-1, a Jumo 211J |
| Top speed | 336 mph at 6,000 m ([A1][A2]; the DB 601N's 349 mph is its engine upgrade) | 255 mph at 4,100 m [B1][B2] |
| Climb | 2,165 ft/min (11 m/s [A1][A2]) | 1,500 ft/min (est., between [B4]'s 1,575 at sea level and [B3]'s 1,350 average) |
| Stall | 80 mph, with its flaps (est., from its 93 mph landing approach [A1][A2]) | 76 mph, with its flaps (est., [B4]) |
| Full circle (real) | 22 s (est.) | 22 s (est.) |
| Endurance | 3.1 h (est., 680 mi at 217 mph [A1][A2]) | 2.25 h (Rechlin's 2 h 15 min [B1]) |
| Engines | 2 | 1 |
| Guns | 4 × MG 17 in the upper nose, 1,000 rounds each, 1,200 rounds/min [A1][A3]; 2 × MG FF, 180 rounds each [A1][A2], 530 rounds/min [A4]; the radio operator's MG 15 aft, 750 rounds [A2], 1,000 rounds/min | 2 × MG 17 in the wings, 1,200 rounds/min [A3], 1,000 rounds each (est.); the radio operator's MG 81Z twin gun aft, 3,000 rounds/min for the pair [B5], 2,000 rounds |
| Bombs | none (an upgrade: the C-4/B's 2 × 250 kg) | 1 × SC 500 (500 kg) |
| Flaps | from the factory [A1] | from the factory [B1] |
| Colours | RLM 71 and 02 over 65, high up the sides, the sides and the fins and rudders mottled; plain (#289; until then the yellow ID marks on the upper nose and the whole fins and rudders) | RLM 70 and 71 over 65; plain (#289; until then the yellow ID marks on the cowling, all round, and the rudder) |

Their game values (from the scale):

| | Bf 110C | Ju 87D |
|---|---|---|
| Top speed (u/s) | 215 | 163 |
| Best climb (u/s) | 13.8 | 9.5 |
| Stall (u/s) | 51 | 49 |
| Turn rate at best turn speed | 73°/s | 73°/s |
| Tank at full throttle | 827 s | 600 s |

- **Hit size and HP:** the Bf 110C by its area against the P-36A (owner, C1): `size` **1.4**, each
  wing 56, fuselage 84, tail 42 (a fighter's times 1.4), each engine a fighter's 40; the Ju 87D a
  fighter's 1.0 and 40, 40, 60, 30 (C2). Each its own real ceiling since #259 (Each plane's
  ceiling, below).
- **Guns as entries** (the owner's rule for more guns than entries, #250): the Bf 110C's four MG 17s
  as two pairs (2,400 rounds/min, 2,000 rounds, ±0.4 u) and its MG FF as one pair (1,060 rounds/min,
  360 rounds); the rear guns `Mount::Dorsal`, silent until the REAR GUNNER upgrade (the main
  session's).
- **The models,** at exactly 1.3 ft per u, two sprite cells wide: the Bf 110C 41.0 × 30.6 u (5.65 u
  from its gear bays to its fin tops, gear up), the Ju 87D 34.8 × 28.1 u (10.8 u from its fixed
  wheels to its fin top), its dive brakes under the outer wings as fixed blocks. RLM 70 spinners
  (#294).
- **The paint: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`): Germany's
  period colours with no ID marks (no codes or numbers), and since #294 the 1939-43 crosses (the
  Bf 110C's fin crosses on the twin fins' outer faces), each in its researched factory finish
  (owner, 2026-12-08; sources in each plane's md):
  **the Bf 110C** RLM 71 and 02 over 65 with the high demarcation, the nose and nacelles 65 high up
  their sides under 71, the fuselage sides and the fins and rudders 65 mottled with 02 and 71;
  **the Ju 87D** the 70/71 splinter far down the sides of the fuselage and the cowling, on the fin
  (71) and rudder (70), 65 only underneath and on the oil-cooler scoop. Until then (owner, 2026-12-05): the
  Bf 110C's row (c), the whole fins and rudders and the upper nose yellow; the Ju 87D's row (a), the
  cowling all round and the rudder yellow. **The German line's one set of colours, the Bf 109E-3's 1940 values,** shared by
  both: RLM 71 {76, 86, 62}, 02 {118, 128, 104}, 65 {146, 172, 196};
  and the Ju 87D's RLM 70 {40, 50, 38} (its research's estimate; the Bf 109E-3 has none). The
  research's own values (Marshall's chart [A5] for the Bf 110C) are in each plane's md.
- **Enemy rear gunners** (C4) fire, aiming as their own pilot does, like a bomber's gunners (owner,
  2026-12-05).

Sources for this section (each plane's md has the full list):
[A1] [Wikipedia: Messerschmitt Bf 110](https://en.wikipedia.org/wiki/Messerschmitt_Bf_110);
[A2] [Warbirds Resource Group: Bf 110C-1](https://warbirdsresourcegroup.org/LRG/luftwaffe_messerschmitt_bf110_specifications_bf110c-1.html) and [C-4](https://warbirdsresourcegroup.org/LRG/luftwaffe_messerschmitt_bf110_specifications_bf110c-4.html);
[A3] [Wikipedia: MG 17](https://en.wikipedia.org/wiki/MG_17_machine_gun);
[A4] [Wikipedia: MG FF](https://en.wikipedia.org/wiki/MG_FF_cannon);
[A5] [W. S. Marshall: Digital Luftwaffe WW2 Colours (PDF)](https://www.gyges.dk/Digital%20Luftwaffe%20WW2%20colours.pdf);
[B1] [Wikipedia: Junkers Ju 87](https://en.wikipedia.org/wiki/Junkers_Ju_87);
[B2] [HistoryOfWar: Junkers Ju 87](https://www.historyofwar.org/articles/weapons_ju87.html);
[B3] [Ju 87B and D technical information](https://www.geocities.ws/pentagon/2833/luftwaffe/closesupport/ju87/ju87data.html);
[B4] [IL-2 Sturmovik: Great Battles, Ju 87 D-3](https://il2sturmovik.com/museum/sturmoviks/ju-87-d-3/) (a game's figures: estimates only);
[B5] [Wikipedia: MG 81](https://en.wikipedia.org/wiki/MG_81_machine_gun).

### Germany's fighters of 1943-45, batch 1: the Bf 109G-6, Fw 190A-8 and Fw 190F-8 (#247)

The owner approved them on 2026-12-07 (every Proposed figure in `design/planes/bf109g6.md`,
`fw190a8.md` and `fw190f8.md`, and the picks below); each plane's research, sources and decisions
are in its md. In the German line since #247 as steps 9 to 11 (the A-8 before the F-8, X7).

| | Messerschmitt Bf 109G-6 (`bf109g6`) | Focke-Wulf Fw 190A-8 (`fw190a8`) | Focke-Wulf Fw 190F-8 (`fw190f8`) |
| Focke-Wulf Fw 190D-9 (`fw190d9`) | **36,400** (11,100 m), approved 2026-12-07 | 11,600 m at take-off power [2]; 10,500-10,900 m measured on production aircraft [1][7]; 12,000 m quoted [9][10][11] | `planes/fw190d9.md` [2][3] (Focke-Wulf, 1944-45) |
|---|---|---|---|
| Nation, role | Germany, fighter | Germany, fighter | Germany, attack plane flown as a fighter |
| In service | 1943; the G-6 of late 1943, the DB 605A-1 cleared for 1.42 ata (G1) | 1944; with the raised boost every A-8 had from July 1944 (A1) | 1944; clean (F2) |
| Top speed | 398 mph (640 km/h at 6.6 km) | 405 mph (652 km/h at 5.5 km) | 395 mph (est., clean) |
| Climb | 3,350 ft/min (17.0 m/s) | 3,500 ft/min (est., at the raised boost) | 2,350 ft/min (est.) |
| Stall | 80 mph (est., the E-3's method, with its factory flaps) | 110 mph (est., the A-3's measured 105 by the root of the weight) | 105 mph (measured on a series F-8, gear and flaps down) |
| Full circle (real) | 22 s (est.) | 22 s (est.) | 24 s (est.) |
| Endurance | 1.4 h (est.) | 2.1 h (est.) | 1.8 h (est.) |
| Ceiling | 36,700 ft (11,200 m) | 33,800 ft (10.3 km) | 32,800 ft (10,000 m) |
| Guns | 1 × MG 151/20 through the hub, 200 rounds, 700 rounds/min (est.); 2 × 13 mm MG 131, 300 each, 750 rounds/min (est.) | 2 × MG 131 (475 each), 2 × MG 151/20 in the roots (250 each), 2 × MG 151/20 outboard (140 each) | 2 × MG 131 (475 each), 2 × MG 151/20 in the roots (250 each) |
| Bombs | none (an upgrade) | none (an upgrade) | 1 × SC 500 (500 kg, 1,102 lb), as the Ju 87D's (F3) |
| Flaps | from the factory | from the factory | from the factory |
| Colours | RLM 74 and 75 over 76, mottled sides; plain (#289; until then the whole nose and the rudder yellow, the MG 131 bulges camouflaged) | RLM 74 and 75 over 76, patches of 75; plain (#289; until then the whole cowling and the rudder yellow) | the A-8's, plain (#289; until then the 1944 Eastern Front marks: the cowling's underside yellow, a 40 cm yellow band ahead of the tailplane, yellow under the wingtips, Luftflotte 4's yellow V under the port wing) |

Their game values (from the scale):

| | Bf 109G-6 | Fw 190A-8 | Fw 190F-8 |
|---|---|---|---|
| Top speed (u/s) | 255 | 260 | 253 |
| Best climb (u/s) | 21.3 | 22.3 | 14.9 |
| Stall (u/s) | 51 | 71 | 67 |
| Turn rate at best turn speed | 73°/s | 73°/s | 67°/s |
| Tank at full throttle | 373 s | 560 s | 480 s |
| Ceiling (u) | 734 | 676 | 656 |

- **Hit size 1.0 and fighter HP** (engine 40, each wing 40, fuselage 60, tail 30) for all three (X1).
- **The guns:** the G-6's three, one gun an entry, the cannon on the middle line and the MG 131s at
  ±0.27 u (traced); **the A-8's six in four entries,** as the A-3's: the MG 131 pair (1,500
  rounds/min, 950 rounds) and the root MG 151/20 pair (1,400 rounds/min, 500 rounds) on the middle
  line, `barrels` 2, each outer MG 151/20 alone at ±5.87 u (traced); the F-8's four, one gun an
  entry at their traced places, the MG 131s at ±0.28 u and the MG 151/20s at ±2.33 u. The MG 131 is
  the game's Heavy calibre (its readout, "13" for German planes, X4, is the main session's).
- **The F-8 is an attack plane** (`attacker`), as the Ju 87D: as an enemy it makes for your base
  and is worth a bomber's points.
- **The models,** at exactly 1.3 ft per u, one fighter cell each: the G-6 25.0 × 22.55 u, the Bf
  109F-4's airframe with the MG 131 bulges and the fixed tailwheel; the A-8 and F-8 26.5 × 22.4 u,
  each from its own trace of the same drawing, the A-8 with the barrels of its four MG 151/20s and
  the bulges over its main wheels, the F-8 with its ETC 501 and four ETC 50 racks (their places
  across the span estimated, x ±5.6 and ±6.4 u). RLM 70 spinners (#294).
- **The paint: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`), each its
  pictured look (c); its crosses (#294) the G-6's without the outline (late 1943), the A-8's and
  F-8's of 1944 (white angles alone on the upper wings): the cowling 76 below its top (the G-6's mottled
  four-fifths up), the top RLM 74, the rudder 76 (the G-6's mottled), the G-6's MG 131 bulges 74.
  Until then (owner, 2026-12-07, picked from the paint pictures,
  `out/agents/plane/paint-<id>.png`): **the Bf 109G-6** and **the Fw 190A-8**
  with Germany's 1940-42 marks in the game (row a), the whole nose or cowling and the rudder
  yellow, the G-6's MG 131 bulges left in RLM 74 so they read against the yellow; **the Fw 190F-8**
  with its own 1944 Eastern Front marks and Luftflotte 4's V (row b2): the cowling's lower
  chamfer yellow, a yellow band 40 cm wide round the rear fuselage ahead of the tailplane, yellow
  under the wingtips (from 11.7 u out), and the yellow V under the port wing, its arms 0.64 u
  wide at 45 degrees and reaching over the leading edge onto the top for 0.6 m. Luftflotte 4's
  yellow cowling band is left off (no source places it).
- **No factory armour:** every plane buys its armour (owner, 2026-12-07), the G-6 and F-8 too.

### Germany's fighters of 1943-45, batch 2: the Fw 190D-9 (#247)

The owner approved it on 2026-12-07 (every Proposed figure in `design/planes/fw190d9.md`, and W1);
its research, sources and decisions are in its md. In the German line since #247 (its
step 12, the last).

| | Focke-Wulf Fw 190D-9 (`fw190d9`) |
|---|---|
| Nation, role | Germany, fighter |
| In service | 1944; as delivered in late 1944, measured (W1): the Jumo 213A without MW 50 |
| Top speed | 407 mph at 19,850 ft (Focke-Wulf, W.Nr. 210002, with the rack) |
| Climb | 3,350 ft/min (17.0 m/s, Rechlin, measured) |
| Stall | 110 mph (est., the A-3's measured 105 by the root of the weight) |
| Full circle (real) | 22 s (est.) |
| Endurance | 1.8 h (est.) |
| Ceiling | 36,400 ft (11,100 m, Focke-Wulf's at combat power) |
| Guns | 2 × 13 mm MG 131 over the engine, 475 rounds each, 750 rounds/min (est.); 2 × MG 151/20 in the wing roots, 250 each, 700 rounds/min (est.) |
| Bombs | none (an upgrade) |
| Flaps | from the factory |
| Colours | RLM 81 {96, 84, 70} and 82 {80, 98, 68} (est.; the owner: they look right) over 76, patches of 82; plain (#289: its look (c), the cowling 76 below its top chamfer in RLM 81, the scoop and the rudder 76; until then Germany's 1940-42 ID marks in the game, row a, picked 2026-12-07: the whole cowling from the radiator's lip to the firewall, the scoop and the rudder yellow) |

Its game values (from the scale): top speed 261 u/s, best climb 21.3 u/s, stall 71 u/s, 73°/s at
its best turn speed, a 480 s tank at full throttle, ceiling 728 u.

- **Hit size 1.0 and fighter HP** (X1); no factory armour (the owner's rule).
- **The guns:** four, one an entry at their traced places, the MG 131s at ±0.33 u and the MG
  151/20s at ±2.35 u.
- **The model,** at exactly 1.3 ft per u, one fighter cell: 26.5 × 26.0 u (the drawing's length,
  10.30 m), 5.42 u from the belly to the fin top. The Jumo 213's long nose behind the annular
  radiator's lip ring, six exhaust stubs a side (the engine's), the starboard supercharger scoop, the
  blown hood, the rear body with the tail plug, and the early fin, built 0.44 u thick (the
  drawing's 0.40) and its rudder 0.36 (0.30), as the A-8's. An RLM 70 spinner, and the crosses of
  1944-45 (#294): angles only, white (black underneath), a plain black cross on the fin.

### The US fighters of 1940-42 (#246)

The owner approved them on 2026-12-04; each plane's research, sources and decisions are in
`design/planes/<id>.md`. In the US line since 2026-12-05 (its steps 4 to 7).

| | Curtiss P-40B (`p40b`) | Curtiss P-40E Warhawk (`p40e`) | Grumman F4F-4 Wildcat (`f4f4`) | Lockheed P-38F Lightning (`p38f`) |
|---|---|---|---|---|
| Nation, role | US fighter | US fighter | US Navy fighter, flown from the land base | US twin-engined fighter, the P-38F-1 |
| In service | 1941 (first flight 13 March 1941 [83]) | 1941 [86][88] | 1942 [95] | 1942 [96][97] |
| Top speed | 352 mph at 15,000 ft [83][84] | 362 mph at 15,000 ft (the maker's test [88]; [86][89]) | 318 mph at 19,400 ft [93][95] | 395 mph at 25,000 ft [96][97][98] |
| Climb | 2,860 ft/min [83][84] | 2,400 ft/min, its best, at 10,000 ft [87] | 1,820 ft/min (six guns, 7,933 lb [94]) | 3,000 ft/min at sea level [99] |
| Stall | 73 mph, with its flaps [85] | 80 mph (the clean 90 less the factory flaps' 11%; 80 measured flaps down [91]) | 81 mph, with its flaps, at 7,975 lb [92][93] | 100 mph (the clean 112 [100] less the factory flaps' 11%) |
| Full circle (real) | 18 s (est.) | 20 s (est.) | 18 s (est.) | 21 s (est.) |
| Endurance | 2.7 h (est., 730 mi at 273 mph [83][84]) | 2.3 h (est., 716 mi at 308 mph) | 4.8 h (est., 925 mi at 192 mph [93]) | 4.1 h (est., 900 mi at 219 mph [98]) |
| Engines | 1 | 1 | 1 | 2 |
| Guns | 2 × .50 in the cowling, synchronised, 380 rounds each, 600 rounds/min (est.); 4 × .30 in the wings, 500 each [83][85], 1,200 rounds/min [49] | 6 × .50 in the wings, 235 rounds each [90], 800 rounds/min [102] | 6 × .50 in the wings, 240 rounds each [92][93], 800 rounds/min [102] | 1 × 20 mm, 150 rounds, 650 rounds/min, and 4 × .50, 500 each, 850 rounds/min, in the nose [101] |
| Bombs | none (an upgrade) | none (an upgrade) | none (an upgrade) | none (an upgrade) |
| Flaps | from the factory [85] | from the factory [103] | from the factory [93] | from the factory (Fowler) [98] |
| Armour | an upgrade | from the factory [90] | from the factory [92] | from the factory [98] |
| Colours | olive drab over neutral grey, plain (#289; until then the US's white ID bands) | the same | Blue Gray over Light Gray, plain (#289; until then the white ID bands) | olive drab over neutral grey, plain (#289; until then the white ID marks) |

Their game values (from the scale):

| | P-40B | P-40E | F4F-4 | P-38F |
|---|---|---|---|---|
| Top speed (u/s) | 226 | 232 | 204 | 253 |
| Best climb (u/s) | 18.2 | 15.3 | 11.6 | 19.1 |
| Stall (u/s) | 47 | 51 | 52 | 64 |
| Turn rate at best turn speed | 89°/s | 80°/s | 89°/s | 76°/s |
| Tank at full throttle | 720 s | 613 s | 1,280 s | 1,093 s |

- **More guns than entries** stand as pairs at twice one gun's rate and rounds (the owner's rule,
  #250), and the hangar counts the barrels: the P-40B's cowl .50s at ±0.35 u and wing pairs of .30s
  at ±5.3 u; the P-40E's inner pairs at ±5.18 and outer .50s at ±6.09 u; the F4F-4's at ±5.3 and ±7.8
  u; the P-38F's 20 mm on the centreline and its .50s as two pairs at ±0.56 u.
- **Hit size 1.0 and fighter HP** for the single-engined three (engine 40, each wing 40, fuselage 60,
  tail 30). **The P-38F by area** (owner, C1): `size` 1.35, each wing 54, fuselage 81, tail 40.5,
  each engine 40.
- **Upgrades** (each plane's file): the P-40B's guns `4 WING .50S FOR .30S` (a field mod) and its
  sealed tanks halving a leak as the P-36A's; the F4F-4's guns `4 x .50, 430 RDS (FM-1)`, a trade;
  the P-38F's second 20 mm and two 1,000 lb bombs. What a plane came with shows as Factory (C6, E3):
  the P-40E's guns, and the armour of the P-40E, F4F-4 and P-38F.
- **The models,** at exactly 1.3 ft per u: the P-40B 28.6 × 24.4 u, the P-40E 28.7 × 24.4 u, the F4F-4
  29.2 × 22.0 u (wings spread), all in a fighter's cell; the P-38F 40.0 × 29.1 u in a double cell.
  Their spinners (#294): olive drab, the F4F-4's a bare metal hub.
- **The paint: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`): the period
  colours, no ID marks. Their insignia (#294): the P-40B's and P-40E's red-centred stars of 1941
  (the fuselage, the upper left and lower right wing); the F4F-4's star alone in six places (the
  Navy's 1942 layout); the P-38F's star alone on the booms' outboard sides, the upper left and lower
  right wing. Until then (owner, 2026-12-04): the period colours
  plus the US's real ID marks, white nose and tail bands (its 1943 marks, used early), picked from
  the paint pictures (owner, 2026-12-05, `out/agents/plane/paint-<id>.png`): row (a) for the P-40B,
  P-40E and P-38F, row (d) for the F4F-4.
  - **One US Army colour set** for the three Army planes: olive drab {81, 76, 64} (FS 34087's match)
    above, neutral grey {112, 120, 127} (FS 36173) underneath (on the P-40E low on the chin and
    fuselage, on the P-38F the lower half of the gondola and booms). The F4F-4 the Navy's Blue Gray
    {99, 125, 139} over Light Gray {176, 174, 170}.
  - **The fin and tailplane bands were 1.2 u wide** on all four (removed by #289), as the UK's
    rings, each centred where its research placed it; the nose bands 24 in (the P-38F's gondola nose
    cone, its front 24 in). White {236, 236, 232}, the UK bands'. The F4F-4's hub kept at 0.7 u.

### The UK's fighters of 1940-42 (#246)

The owner approved them on 2026-12-04; each plane's research, sources and decisions are in
`design/planes/<id>.md`. They are the UK line's steps 6 to 8, on the hangar's 1940-42 page, since
2026-12-05.

| | Bristol Beaufighter IF (`beaufighter1`) | Hawker Hurricane IIc (`hurricane2c`) | Supermarine Spitfire Vb (`spitfire5b`) |
|---|---|---|---|
| Nation, line step | UK, 6 (a twin you fly) | UK, 7 | UK, 8 |
| In service | 1940 (the first deliveries in July and August 1940 [104][106]), flown as the day fighter without radar, as No. 252 Squadron flew it | 1941 (its data sheet of August 1941 [111]) | 1941 (A&AEE tried W3134 in June 1941 [117][118]) |
| Top speed | 323 mph at 15,000 ft [106][107] | 327 mph at 20,000 ft (RAE [112]) | 371 mph at 20,100 ft [117] |
| Climb | 1,850 ft/min [107] | 2,490 ft/min (RAE, at sea level [112]) | 3,250 ft/min at 15,200 ft [117] |
| Stall | 78 mph, with its flaps (est., the TF X's 80 mph [108] at the IF's weight) | 71 mph, with its flaps (est., the pilot's notes' 80 mph clean [113] less the game's 11%) | 65 mph, with its flaps (est., the pilot's notes' 64 mph [48] at the Vb's weight) |
| Full circle (real) | 24 s (est.) | 18 s (est.) | 17 s (est.) |
| Endurance | 6.4 h (est., 1,170 mi at 182 mph [105]) | 2.2 h (est., 460 mi at 212 mph [111]) | 1.5 h (est., the Mk I's fuel and range [120]) |
| Engines | 2 | 1 | 1 |
| Guns | 4 × 20 mm Hispano in the nose, 60-round drums [104][106], about 650 rounds/min (est. [109]); 6 × Browning .303 in the wings, four starboard and two port [104][105], 1,150 rounds/min [49], 1,000 rounds each (est.); no rear gun | 4 × 20 mm Hispano Mk II in the wings, 90 rounds each [111], 650 rounds/min (est. [109]) | 2 × 20 mm Hispano, 60-round drums, 650 rounds/min (est.), and 4 × Browning .303, 350 rounds each [120][122], 1,150 rounds/min [49] |
| Bombs | none (an upgrade) | none (an upgrade) | none (an upgrade) |
| Flaps | from the factory [104] | from the factory | from the factory |
| Colours | Dark Earth and Dark Green over Sky [110], plain (#289; until then red, white and blue bands round the fuselage) | Ocean Grey and Dark Green over Medium Sea Grey (the Day Fighter Scheme from August 1941 [114][121]), plain (#289; until then the bands) | the same, plain (#289; until then the bands, no Sky band) |

Their game values (from the scale):

| | Beaufighter IF | Hurricane IIc | Spitfire Vb |
|---|---|---|---|
| Top speed (u/s) | 207 | 210 | 238 |
| Best climb (u/s) | 11.8 | 15.8 | 20.7 |
| Stall (u/s) | 50 | 46 | 42 |
| Turn rate at best turn speed | 67°/s | 89°/s | 94°/s |
| Tank at full throttle | 1,707 s | 587 s | 400 s |

- **Guns as four entries** (the owner's rule, #250), the hangar counting the barrels: the
  Beaufighter's cannon as two pairs (1,300 rounds/min and 120 rounds a pair, ±1.13 u) and its
  Brownings as a four (4,600 rounds/min, 4,000 rounds, +13.74 u) and a two (2,300, 2,000, -13.36 u);
  the IIc's cannon one an entry (±4.7 and ±6.3 u); the Vb's cannon one an entry (±5.2 u) and its
  Brownings as pairs (±8.7 u).
- **Hit size and HP:** the Beaufighter by its area against the P-36A (owner, C1): `size` 1.5, each
  wing 60, fuselage 90, tail 45 (a fighter's times 1.5), each engine 40; the IIc and Vb 1.0 and a
  fighter's HP. Their spinners (#294): the Beaufighter's black, the IIc's and Vb's Sky.
- **The models,** at exactly 1.3 ft per u: the Beaufighter 44.5 × 31.8 u and the IIc 30.8 × 24.5 u,
  each two sprite cells wide; the Vb 28.3 × 23.0 u. The IIc is built on the Hurricane I's model and
  the Vb on the Spitfire I's.
- **The paint**, picked from pictures (owner, 2026-12-05, row a of
  `out/agents/plane/paint-<id>.png`): the Beaufighter in the 1940 camouflage of the Hurricane I and
  Spitfire I (owner, Z1), Dark Earth {116, 95, 70} and Dark Green {72, 72, 55} over Sky {187, 201,
  165}; the IIc and Vb in the 1941 Day Fighter Scheme, Ocean Grey and Dark Green over Medium Sea Grey
  {142, 155, 156} (BS 381C 637 [116]), with **one Ocean Grey for both, {97, 106, 110}** (the Vb
  research's bluer screen match; not a BS 381C colour; the IIc research's {109, 113, 105} [115] read too
  close to the German grey-greens); each **plain** (owner, 2026-12-08, #289), no longer with the UK's
  red, white and blue bands round the rear fuselage (1.2 u each, from y -4.0, -2.6 and -2.8). Their
  insignia (#294): the RAF's 1941 set in its dull colours, B, A underneath (the Beaufighter's
  before A513/41 took them off), A1 and the 1940 fin flash.
- **The Beaufighter's nose** is the Mk IF's round cap, its tip about level with the cowlings' fronts
  (y 14.2): the traced plan's nose, out past the spinners, was the TF X's radome (`beaufighter1.md`,
  The nose, 2026-12-05).
- **The Spitfire I's wing lowered** (owner, C7): its reference drawing put the wing 0.6 u too high
  (the root fillet's line taken for the wing's top); NACA's front view [119] puts it 0.6 u lower across
  the whole span, its root's underside at the fuselage's bottom. The Spitfire I's model has it now
  (`spitfire1.md`, The wing lowered); its hit zones and damage diagram, both from above, are
  unchanged. It keeps its `20 MM CANNON (MK IB)` upgrade (V2).
- **The IIc's guns upgrade,** `2 x 40 MM CANNON (IID)` (owner, I1 and its fit's answers 2026-12-05):
  a 40 mm Vickers S under each wing at the Mk IV drawing's ±4.72 u, 15 rounds at 100 a minute, about
  18 damage a hit (the new 40 mm calibre, `calibre.cannon40.*`, a slow round); and one aiming .303
  Browning a wing in the Mk I's gun bay (its middle, ±5.45 u), the Hurricane I's 334 rounds at 1,150
  a minute, every round a tracer. The Beaufighter, as every twin, loses half its power with an
  engine out, its two engine needles on the panel.

### The UK's fighters of 1942-43, batch 1 (#247)

The owner approved them on 2026-12-07 (every Proposed figure in `design/planes/<id>.md`, and the
picks below); each plane's research, sources and reference drawing are there. They joined the UK's
line as steps 9 to 11 with #247.

| | Hawker Typhoon Ib (`typhoon1b`) | Supermarine Spitfire IX (`spitfire9`) | de Havilland Mosquito FB.VI (`mosquito6`) |
|---|---|---|---|
| Nation, line step | UK, 9 (an attack plane that flies like a fighter) | UK, 10 | UK, 11 (a twin you fly) |
| Which, year | the 1942 Mk Ib, the car-door canopy, as A&AEE tried R.7700 (Sabre II, three-blade propeller); 1942 | the F IX of 1942 as A&AEE tried BF274 (Merlin 61) (S1); 1942 | the Series 2, Merlin 25s at +18 lb; 1943 |
| Top speed | 394 mph (Y2) | 403 mph | 378 mph |
| Climb | 2,790 ft/min | 3,860 ft/min, at the combat rating (S2) | 2,850 ft/min (est., at the combat rating, Q1) |
| Ceiling | 32,200 ft | 43,400 ft (S2) | 33,000 ft (Q1) |
| Stall | 78 mph, with its flaps (est.) | 70 mph, with its flaps (est.) | 121 mph (est., flaps and wheels down at its service load) |
| Full circle (real) | 21 s (est.) | 17 s (est.) | 24 s (est.) |
| Endurance | 2.4 h (est.) | 1.6 h (est.) | 4.3 h (est.) |
| Engines | 1 | 1 | 2 |
| Guns | 4 × 20 mm Hispano Mk II in the wings, 140 rounds a gun, 650 rounds/min (est.) | the C wing's 2 × 20 mm Hispano, belt-fed, 120 rounds a gun, 650 rounds/min (est.), and 4 × Browning .303, 350 rounds a gun, 1,150 rounds/min | 4 × 20 mm Hispano under the floor, 150 rounds a gun, and 4 × Browning .303 in the nose, 500 rounds a gun; all in the nose; no rear gun (two crew side by side) |
| Bombs as built | 2 × 500 lb on its wing racks (from October 1942) | none | 2 × 500 lb in its bay (Q3) |
| Hit size | 1.0 (X1) | 1.0 (X1) | 1.4, each wing 56, fuselage 84, tail 42, each engine 40 (Q2) |

Their game values (from the scale):

| | Typhoon Ib | Spitfire IX | Mosquito FB.VI |
|---|---|---|---|
| Top speed (u/s) | 253 | 258 | 242 |
| Best climb (u/s) | 17.7 | 24.5 | 18.1 |
| Stall (u/s) | 50 | 45 | 78 |
| Turn rate at best turn speed | 76°/s | 94°/s | 67°/s |
| Tank at full throttle | 640 s | 427 s | 1,147 s |

- **Guns as four entries** (#250): the Typhoon's cannon one an entry (±6.4 and ±8.4 u, traced); the
  IX's cannon one an entry (±5.2 u, the C wing's inner bay) and its Brownings as pairs (±9.1 u, est.);
  the Mosquito's as two cannon pairs (1,300 rounds/min and 300 rounds a pair, ±0.55 u) and two
  Browning pairs (2,300 rounds/min and 1,000 rounds a pair, ±0.48 u).
- **Bombs as built,** as the Ju 87D carries its bomb: the Typhoon's two 500 lb on its wing racks
  and the Mosquito's two 500 lb in its bay, in `PlaneType::bomb_lb` and `bombs`.
- **The Typhoon is an attack plane** (`attacker`): as an enemy it makes base runs. Its run height
  (8,000 ft, `typhoon1b.md`) is its `PlaneType::attack_ft` since #247.
- **The models,** at exactly 1.3 ft per u: the Typhoon 32.0 × 24.5 u and the Mosquito 41.7 × 31.7 u
  (over the guns), each two sprite cells wide; the IX 28.3 × 23.9 u, one cell, built on the Spitfire
  Vb's airframe 0.43 u further aft with its longer nose, two equal radiators and the C wing. All three
  in the Day Fighter Scheme, Ocean Grey {97, 106, 110} and Dark Green {72, 72, 55} over Medium Sea
  Grey {142, 155, 156}; Sky spinners, the Mosquito's Ocean Grey, and the July 1942 set of insignia
  (#294): B on top, C underneath (none on the Mosquito, not a day fighter), C1 and the 1942 flash.
- **No ID marks: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`), each
  plane's look (c). Until then, each plane's own period marks (owner, 2026-12-07, look b of
  `out/agents/plane/paint-<id>.png`):
  - the Typhoon's 1943 set: the Sky {187, 201, 165} band round the rear fuselage (y -6.2 to -7.35),
    an 18 in yellow stripe over each inner cannon (x 5.82-6.98), yellow outer leading edges (x
    8.6-14.5), and four black stripes under each wing from the root out, white between (x 1.45 to
    9.14). The yellow is a UK yellow of its own, {224, 176, 48} (est.), not Germany's RLM 04; the
    black {30, 30, 30} (est.). The underwing stripes hardly show from the game's view;
  - the Spitfire IX's Sky band, 18 in, just ahead of the tailplane (y -7.03 to -8.18);
  - the Mosquito's June 1944 invasion stripes, five 24 in bands, white, black, white, black, white,
    round the rear fuselage (y -2.13 to -9.82) and round each wing, upper and lower surfaces (x 8.90
    to 16.59), in the game's white and that black.
- **Armour** (owner, 2026-12-07): every plane buys its armour, so none of the three has factory
  armour.

### The UK's fighters of 1943-45, batch 2: the Tempest V (#247)

The owner approved it on 2026-12-07 (every Proposed figure in `design/planes/tempest5.md`, and the
picks below); its research, sources and reference drawing are there. It joined the UK's line as step
12, the last, with #247.

| | Hawker Tempest V (`tempest5`) |
|---|---|
| Nation, line step | UK, 12 (a fighter) |
| Which, year | the Series 1 of spring and summer 1944 with its long-barrelled Hispano Mk IIs, as A&AEE tried JN731 (Sabre IIA, +9 lb) (V1); 1944 |
| Top speed | 432 mph |
| Climb | 4,380 ft/min, the best in the game |
| Ceiling | 34,000 ft (H4) |
| Stall | 75 mph, flaps and wheels down (the pilot's notes) |
| Full circle (real) | 21 s (est.) |
| Endurance | 2.2 h (est., 132 gal) |
| Guns | 4 × 20 mm Hispano Mk II in the wings, 150 rounds a gun inner and 140 outer (AFDU), 650 rounds/min (est.) |
| Bombs as built | none |
| Hit size | 1.0 (X1) |
| Armour | none from the factory (the owner's rule: every plane buys its armour) |

Its game values: 277 u/s top speed, 27.9 u/s best climb, 48 u/s stall, 76°/s at its best turn
speed, a 587 s tank at full throttle. Its guns one an entry, at ±6.3 u (inner) and ±7.0 u (outer).
**The model,** at exactly 1.3 ft per u: 31.5 × 25.9 u, 7.5 u from the radiator to the fin top, two
sprite cells wide; the Day Fighter Scheme with a Sky spinner and the July 1942 set of insignia
(#294).
**No ID marks: plain** (owner, 2026-12-08, #289, its look (c); `paint_jobs.md`). Until then (owner,
2026-12-07, look b2 of `out/agents/plane/paint-tempest5.png`), its June-August 1944 set (IWM CH 14095): the Sky {187, 201, 165} band, 18 in, immediately ahead of the
tailplane (y -6.42 to -7.57); five 18 in invasion stripes, white, black, white, black, white, round
the rear fuselage ahead of it (y -0.64 to -6.42) and round each wing, upper and lower surfaces, from
6 in inboard of where the roundel was (x 2.85 to 8.62); and the yellow strip on the outer leading
edges, outer cannon to tip (x 7.2 to 15.6), over the stripes. The game's white {236, 236, 232}, black
{30, 30, 30} (est.) and UK yellow {224, 176, 48} (est., the Typhoon's).

### The US fighters of 1943-45, the first batch (#247)

The owner approved them on 2026-12-07 (the phase 4 approval sheet: every recommended pick); each
plane's research, sources and decisions are in `design/planes/<id>.md`. In the US line and the hangar
since #247 (steps 8 to 10).

| | Republic P-47D Thunderbolt (`p47d`) | Grumman F6F-3 Hellcat (`f6f3`) | North American P-51B Mustang (`p51b`) |
|---|---|---|---|
| Nation, role | US fighter, the razorback D-10/-11 of late 1943 (T1) | US Navy fighter, flown from the land base | US fighter, the P-51B-1/-5 of winter 1943-44 |
| In service | 1943 | 1943 | 1943 |
| Top speed | 433 mph at 30,000 ft, war emergency power with its factory water injection (T2) | 380 mph at 23,200 ft, full load, military power | 441 mph at 29,800 ft, the official AAF test (M1) |
| Climb | 2,750 ft/min at 5,000 ft, war emergency (T2) | 2,900 ft/min at sea level, full load (N1) | 3,600 ft/min at sea level |
| Stall | 100 mph (est.: the measured 112 clean less the factory flaps' 11%) | 86 mph, measured, with its flaps | 89 mph (est.: NACA's lift for the same wing, with its flaps) |
| Full circle (real) | 21 s (est.) | 19 s (est.) | 21 s (est.) |
| Endurance | 3.6 h (est., 835 mi at long-range cruise) | 6.0 h (est., 955 mi at 160 mph) | 2.8 h (est., 750 mi at maximum cruise) |
| Ceiling (service) | 40,500 ft | 37,000 ft | 42,000 ft |
| Engines | 1 | 1 | 1 |
| Guns | 8 × .50 in the wings, 267 rounds each (T3), 800 rounds/min | 6 × .50 in the wings, 400 rounds each, 800 rounds/min | 4 × .50 in the wings, 350 rounds inboard and 280 outboard, 800 rounds/min |
| Bombs | none (an upgrade) | none (an upgrade) | none (an upgrade) |
| Flaps | from the factory (with the fitting rework, #280) | the same | the same |
| Armour | an upgrade (the owner's rule: every plane buys its armour) | the same | the same |
| Colours | olive drab over neutral grey, plain (#289; until then the US's white ID bands and the June 1944 invasion stripes) | the Navy's 1943 tri-colour (Sea Blue, Intermediate Blue, Insignia White), plain (#289; until then the white ID bands) | olive drab over neutral grey, plain (#289; until then the ETO's white bands of early 1944) |

Their game values (from the scale):

| | P-47D | F6F-3 | P-51B |
|---|---|---|---|
| Top speed (u/s) | 278 | 244 | 283 |
| Best climb (u/s) | 17.5 | 18.4 | 22.9 |
| Stall (u/s) | 64 | 55 | 57 |
| Turn rate at best turn speed | 76°/s | 84°/s | 76°/s |
| Tank at full throttle | 960 s | 1,600 s | 747 s |

- **Guns as four entries** (the owner's rule, #250), the hangar counting the barrels: the P-47D's
  eight as four pairs (1,600 rounds/min and 534 rounds a pair) at ±7.07 and ±7.85 u; the F6F-3's inner
  pairs (1,600 and 800) at ±6.17 u and outer guns (800 and 400) at ±6.88 u; the P-51B's one an entry
  at ±5.22 (350 rounds) and ±5.67 u (280 rounds). The places are the reference drawings' gun ports.
- **Hit size 1.0 and fighter HP** for all three (owner, X1: engine 40, each wing 40, fuselage 60,
  tail 30), though the area rule would give the P-47D 1.17 and the F6F-3 1.15. The Mustang's belly
  radiator counts against the fuselage, as now (X8).
- **The models,** at exactly 1.3 ft per u: the P-47D 31.4 × 27.8 u and the F6F-3 32.9 × 25.8 u (wings
  spread), each two sprite cells wide; the P-51B 28.5 × 24.8 u in a fighter's cell. Their spinners
  (#294): olive drab, the F6F-3's a bare metal hub.
- **The paint: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`), each its
  pictured plain look (c) (the F6F-3 in Sea Blue as researched). Their insignia (#294): the star
  and bars with the blue border, on the fuselage, the upper left and lower right wing. Until then,
  picked from the paint pictures (owner, 2026-12-07,
  `out/agents/plane/paint-<id>.png`), the marks below.
  - **The colours:** the Army pair in the US Army set, olive drab {81, 76, 64} over neutral grey
    {112, 120, 127} (the P-47D grey below the wing root's underside, the P-51B low on its sides and
    the whole radiator scoop); the F6F-3 Sea Blue as researched {58, 64, 72} on top, Intermediate
    Blue {100, 112, 129} on the sides and the fin, Insignia White {236, 232, 224} underneath.
  - **P-47D, looks (a) and (b) together:** the US's white ID bands (24 in round the cowl and its
    chin; 1.2 u across the fin, centred 32 in below its top, and across each tailplane, centred 33 in
    in from its tip), and the invasion stripes of June 1944, five 18 in bands, white, black {34, 34,
    32}, white, black, white, round the rear fuselage and its spine (y -7.95 to -2.18) and round each
    wing (x 2.30 to 8.07, est.).
  - **F6F-3, look (a):** the white ID bands (24 in round the cowl from its lip; 1.2 u across the fin,
    centred 26 in below its top, and across each tailplane, centred 33 in from its tip).
  - **P-51B, look (b), with the framed canopy:** the ETO's white bands of January to April 1944: 12 in
    round the nose behind the spinner, 15 in round each inner wing (centred at x 7.0, est.) and across
    each tailplane, 12 in across the fin. The Malcolm hood was pictured and not picked.

### The US fighters of 1943-45, the second batch (#247)

The owner approved them on 2026-12-07 (the phase 4 approval sheet, and the picks K1, K2, H3 and D1);
each plane's research, sources and decisions are in `design/planes/<id>.md`. In the
US line and the hangar since #247 (steps 11 and 12).

| | Vought F4U-1D Corsair (`f4u1d`) | North American P-51D Mustang (`p51d`) |
|---|---|---|
| Nation, role | US Navy fighter, flown from the land base, wings spread | US fighter, the D-15/-20 of late 1944 |
| In service | 1944 | 1944 |
| Top speed | 409 mph at 19,900 ft, combat power, with the centre-section pylons it was built with (K2) | 437 mph at 24,500 ft |
| Climb | 3,370 ft/min at sea level, combat power | 3,600 ft/min, its best, at 4,800 ft |
| Stall | 87.5 mph, measured, with its flaps | 93 mph, measured, with its flaps and the gear down (D1) |
| Full circle (real) | 19 s (est.) | 21 s (est.) |
| Endurance | 5.4 h (est., 980 mi at 182 mph) | 3.6 h (est., 1,000 mi at 275 mph) |
| Ceiling (service) | 39,300 ft, normal power (H3) | 41,600 ft |
| Guns | 6 × .50 in the outer wings, 400 rounds each, 800 rounds/min | 6 × .50 in the wings, 400 rounds inboard and 270 for the others, 800 rounds/min |
| Bombs | none as built (an upgrade) | none (an upgrade) |
| Dive brakes | **its lowered main wheels, holding 325 mph** (K1, A&AEE's braked dive) | none |
| Flaps | from the factory (with the fitting rework, #280) | the same |
| Armour | an upgrade (every plane buys its armour) | the same |
| Colours | Glossy Sea Blue overall, no marks | natural metal, an olive drab anti-glare panel, plain (#289; until then the June 1944 invasion stripes) |

Their game values (from the scale):

| | F4U-1D | P-51D |
|---|---|---|
| Top speed (u/s) | 262 | 280 |
| Best climb (u/s) | 21.4 | 22.9 |
| Stall (u/s) | 56 | 60 |
| Turn rate at best turn speed | 84°/s | 76°/s |
| Tank at full throttle | 1,440 s | 960 s |
| Dive brakes hold (u/s) | 208 | none |

- **Guns as four entries** (#250), the hangar counting six barrels: the F4U-1D's inner pairs (1,600
  rounds/min, 800 rounds) at ±6.5 u and outer guns (800, 400) at ±7.16 u; the P-51D's inboard guns
  alone (800, 400) at ±5.19 u and each wing's centre and outboard guns as a pair (1,600, 540) at ±5.89
  u. The places are the reference drawings' gun ports.
- **Hit size 1.0 and fighter HP** for both (X1); the Mustang's belly radiator counts against the
  fuselage (X8).
- **The Corsair's dive brakes** are only its `dive_brake_mph` (325), which the flight rules already
  read for the Ju 87D: no other code.
- **The models,** at exactly 1.3 ft per u: the F4U-1D 31.5 × 25.6 u (wings spread), two sprite cells
  wide, its inverted gull wing falling 22 degrees to the crank at 4.7 u out, the lowest point, and the
  -1D's raised frameless hood; the P-51D 28.5 × 24.8 u in a fighter's cell, with its bubble canopy,
  dorsal fin fillet and kinked wing root. Their spinners (#294): the F4U-1D's black hub, the
  P-51D's natural metal; their insignia the star and bars with the blue border.
- **The paint**, picked from the paint pictures (owner, 2026-12-07, `out/agents/plane/paint-f4u1d.png`,
  `paint-p51d.png`; the unpicked looks are kept in `out/agents/plane/unpicked-looks-us.cpp`). (The
  insignia and the real spinners came later, #294.)
  - **F4U-1D, plain, in Glossy Sea Blue overall** (row 3): the estimate {30, 42, 62}, between the
    measured FS 15042 chip and a paint maker's match, on every surface. No marks: the Navy had no
    recognition marks in 1944 but the insignia. Its capped centre-section pylons are kept. (The
    model's scheme is one parameter of `corsair_build`, so the tri-colour, pictured and not picked,
    stays easy to restore.)
  - **P-51D, plain** (owner, 2026-12-08, #289: its look (c), natural metal with the olive drab
    anti-glare panel, which belongs to the finish; the stripes below removed). Until then, **look
    (b2), the invasion stripes of June 1944, on natural metal:** natural metal
    {182, 186, 192} (`kSilver`), the US Army olive drab {81, 76, 64} on top of the cowling from the
    windscreen forward, down to z 0.55; five 18 in (1.154 u) stripes, white {236, 236, 232}, black
    {34, 34, 32} (the P-47D's, one black for the game; the pictures had {32, 32, 32}), white, black,
    white, round the rear fuselage and the radiator scoop from y -1.80 back to -7.57 (behind the
    wing: the order's spacing doesn't fit the Mustang) and round each wing, top and bottom, from x
    2.30 to 8.07 (est.).

### Japan's first fighter: the A2N3 (awaiting the owner)

**Approved by the contributor, 2026-12-22; the owner's confirmation pending.** Its research, sources
and open questions are in `design/planes/a2n.md`. Since then Japan has its whole line of twelve
(`design/japan.md`), and this is its first step. **The other eleven's figures are in `design/japan.md`**
(The rows for `core/planes.cpp`, which the code matches), with their sources in
`design/planes/<id>.md`.

| | Nakajima A2N3 (`a2n`) |
|---|---|
| Nation, line step | Japan, 1 |
| In service | 1933 |
| Top speed | 182 mph at 3,000 m |
| Climb | 1,900 ft/min (est., from 3,000 m in 5 min 45 s) |
| Ceiling | 29,500 ft (9,000 m) |
| Stall | 60 mph (est., a little under what its wing loading suggests) |
| Full circle (real) | 12 s (est., biplane) |
| Endurance | 3.0 h |
| Guns | 2 × 7.7 mm Vickers, synchronised, 500 rounds each (est.), 850 rounds/min (as the UK's) |
| Bombs | 2 × 30 kg (66 lb) |
| Hit size | 1.0 |
| Colours | silver, the fin and rudder red; plain hinomaru (`insignia.md`) |

Its game values: 117 u/s top speed, 12.1 u/s best climb, 38 u/s stall, 133°/s at its best turn
speed, an 800 s tank at full throttle, and fighter HP (engine 40, each wing 40, fuselage 60, tail
30). Its guns sit at ±0.45 u.
**The model,** at exactly 1.3 ft per u: 23.6 × 15.6 u and 7.5 u high, one sprite cell; the outer upper wings raised, the engine ring and struts black.
**For the owner:** its engine-out glide is 8.9 to 1, inside the unit test's 9 but past the 7 to 8 in
`flight.md` (Fuel) (`planes/a2n.md`, Open questions, 7).

### Damage (`flight.md`, Damage, per plane)

- **Fighters:** engine 40, each wing 40, fuselage 60, tail 30 HP (enemies'
  engines 25). The pilot has 3 wounds of 5 damage each. **Nine of Japan's fighters** have 80 to 95% of
  that in the wings, fuselage and tail (`japan.md`, Health).
- **Bombers:**
  - **two engines, 60 HP each.** Losing one roughly halves the power (the twin-engine rule). Each
    smokes on its own.
  - each wing 100, fuselage 160 and tail 60 HP (enemy engines 37.5);
  - each of its gunners (up to 3) has 3 wounds, like a pilot.
  - the early bombers (below): engines 45 (enemies' about 28), each wing 75, fuselage 120 and
    tail 45 HP.
- **Hits:** a twin's engines are hit by rounds over their nacelles or missing that wing, not by
  rounds along its body (`flight.md`, Where hits land).

### Guns by calibre

| Calibre | Damage per hit | Round speed (game) | Life |
|---|---|---|---|
| Rifle calibre (.30 cal, 7.62, 7.7, 7.92 mm) | 3.5 (was 1, #429) | 360 u/s + the plane's | 0.8 s |
| Heavy machine gun (.50 cal, 12.7 mm) | 6 (was 2.5, #429) | 380 u/s + the plane's | 0.9 s |
| 20 mm cannon | 8 | 340 u/s + the plane's | 0.8 s |
| 40 mm (Vickers S, #246) | 18 | 221 u/s + the plane's | 1.0 s |
| 23 mm (Madsen, #265, est.) | 9 | 283 u/s + the plane's | 0.8 s |
| 30 mm MK 108 (#265) | 13 | 196 u/s + the plane's | 1.0 s |
| 30 mm MK 101 (#265) | 11 | 356 u/s + the plane's | 0.8 s |
| 37 mm BK 3,7 (#265) | 14 | 314 u/s + the plane's | 0.8 s |
| 57 mm Molins (#265) | 23 | 346 u/s + the plane's | 0.8 s |

- **The machine guns hit harder** (owner's balance tune, 2026-12-21, #429, v0.1.1-3): the rifle
  calibre 3.5 and the .50 6, from 1 and 2.5. The cannons keep the weight rule. Eight .303s now
  out-fire four 20 mm in a fight.
- **The shop doesn't follow it** (owner, #429): GUNS fits are still priced and ordered by their
  fire at the old 1 and 2.5 (`price.priced_rifle_damage`, `priced_heavy_damage`), so no price or
  ladder moved.

The four calibres of #265 came with the researched fit ladders (`calibres.md`, owner
2026-12-06): damage by the cube root of the shell's weight against the 20 mm's 8 at 0.12 kg (the
MK 108 by its mine shell's explosive), speed by muzzle velocity against the Hispano's. The 37 and
57 mm fire every round as a tracer. No plane carries them until the ladders' fit data comes in.

- **Round speed and range stay game values,** because real muzzle velocities would make rounds
  almost instant.
- **Each gun keeps its real rate and ammo.**
- **Tracers:** every 3rd round per gun is a tracer; the 37 and 57 mm, and the IID's aiming
  Brownings, fire nothing but tracer.
- **The readout** shows rounds left per gun type.
- **How fast that kills:**
  - **The He 51's** two rifle-calibre guns fire about 33 rounds and 33 damage a second. From
    ahead, a fighter's engine fails after about 90 hits (about 3 s on target).
  - **A .30 and a .50** (the P-36A, or an upgraded P-26A) fire about 27 rounds but 42 damage a
    second. That's about 2 s on target from ahead.

### Bombs by weight

Blast radius and damage scale with the cube root of the bomb's weight. A 100 lb bomb is today's
20 u blast with 40 damage at the centre.

| Bomb | Blast radius | Damage |
|---|---|---|
| 10 kg (22 lb) | 12 u | 24 |
| 100 lb | 20 u | 40 |
| 500 lb | 34 u | 68 |
| 250 kg (551 lb) | 35 u | 71 |

### Flak: machine guns, light cannon and heavy guns

| | Rate | Reaches (height; across) | Hit | HP |
|---|---|---|---|---|
| **German machine gun:** MG 34 | 900 rounds/min [27] | 3,000 ft (est.); 180 u | rifle rounds, 1 | 20 |
| **German light:** 2 cm Flak 30 | 120 rounds/min practical [8] | ~3,500 ft effective [9]; 240 u | 8 a hit | 30 |
| **German heavy:** 8.8 cm Flak 18 | 15-20 rounds/min [10], 18 used | 26,000 ft [10]; 400 u | timed bursts: 16 u, 14 damage | 45 |
| **US machine gun:** water-cooled .50 | 450-600 rounds/min [28], 500 used | 5,000 ft (est. from [28]); 180 u | .50 rounds, 2.5 | 20 |
| **US light:** 37 mm M1 | ~90 practical [11] | ~10,500 ft (est.); 240 u | 14 a hit | 30 |
| **US heavy:** 3-inch M3 | ~25 rounds/min (est.) | ~28,000 ft [12]; 400 u | timed bursts: 15 u, 13 damage | 45 |
| **UK machine gun:** Vickers .303 on an AA mounting [30] | 450-500 rounds/min [29], 475 used | 3,000 ft (est., as the MG 34); 180 u | rifle rounds, 1 | 20 |
| **UK light:** QF 2-pounder pom-pom (40 mm), high-velocity round | 96-98 rounds/min on controlled fire, 115 automatic [31], 96 used | ~5,100 ft (1,700 yd effective [31]); 240 u | 15 a hit (est.) | 30 |
| **UK heavy:** QF 3-inch 20 cwt | 16-18 rounds/min [32], 17 used | 16,000 ft effective [32]; 400 u | timed bursts: 15 u, 13 damage (est.) | 45 |
| **Japanese machine gun:** 13 mm Type 93 (the Army's Type Ho) | 450 rounds/min [131] | 3,300 ft (1,000 m effective [131]); 180 u | heavy rounds, 2.5 | 20 |
| **Japanese light:** 20 mm Type 98 | 120 rounds/min [132] | 3,500 ft (est., as the Flak 30: 12,000 ft is its maximum [132]); 240 u | 8 a hit | 30 |
| **Japanese heavy:** 75 mm Type 88 | 15-20 rounds/min [133], 18 used as for the 8.8 | 23,800 ft (7,250 m effective [133]); 400 u | timed bursts: 15 u, 13 damage (est.) | 45 |

- **Light guns** fire aimed streams: deadly low, useless above their reach.
- **Heavy guns** fire timed bursts that scatter more the higher you are (`flight.md`).

#### The UK's guns

The owner chose the three guns on 2026-12-04 (#250) and approved these numbers the same day; they
are the UK's row in `flak.cpp`.

Their game values (`FlakStats`, `core/flak.hpp`):

| | Vickers .303 | 2-pounder pom-pom | 3-inch 20 cwt |
|---|---|---|---|
| `name` | `Vickers .303 AA` | `2-pdr pom-pom` | `3-inch 20 cwt` |
| `rpm` | 475 | 96 | 17 |
| `damage` | 1 | 15 | 13 (at the burst's centre) |
| `reach_u` (height) | 60 | 102 | 320 |
| `range_u` (across) | 180 | 240 | 400 |
| `hp` | 20 | 30 | 45 |
| `speed_u_s` | 360 | 340 | 400 |
| `burst_u` | 0 | 0 | 15 |

**How they were made,** the same way as the US and German rows:

- **Reach:** the gun's effective AA ceiling (or effective range), at 50 ft a u.
- **Range across and HP:** by kind, the same for every nation.
- **Round speed:** by kind and calibre (rifle rounds 360, cannon 340, heavy shells 400), not the
  real muzzle velocity.
- **Machine-gun hits:** by calibre (Guns by calibre). The .303 is rifle calibre: 1. The flak's
  own `damage` stayed 1 when the planes' rifle calibre went to 3.5 (#429).
- **Light-cannon hits (est.):** the 37 mm's 14 is the 20 mm's 8 scaled by the cube root of the
  shell's weight (0.61 kg against about 0.12 kg), the rule the bombs use. That is inferred: the
  table doesn't say how 14 was made. The pom-pom's 0.82 kg high-velocity shell gives
  14 × (0.82 / 0.61)^⅓ = 15.4, so **15**.
- **Heavy bursts (est.):** the two existing rows don't follow one rule (the 8.8's shell weighs 1.6
  times the M3's, its burst is 1.07 times wider). The 20 cwt's 16 lb shell lies between the M3's
  12.8 lb and the 8.8's 20 lb, nearer the M3's, and it is the same 3-inch calibre, so it takes the
  **M3's 15 u and 13**. The cube-root rule would give 14.8 u and 13.0 from the 8.8, or 16.2 u and
  14.0 from the M3.

The real guns:

- **Vickers .303:** the Army's water-cooled medium machine gun. It fired .303 Mk VII ball at
  2,440 ft/s, 450-500 rounds/min (the article's text says 450-600), effective to 2,000 m against
  ground targets [29]. For AA it was reversed on its Mk IV tripod for more elevation, or carried on
  the "Mountings, Seat, A.A." in the back of a 15-cwt truck (Army Council Instruction 66 of 1939)
  [30]. No source gives an AA ceiling, so its reach is the MG 34's: the same class of rifle round
  at about the same speed.
- **2-pounder pom-pom:** the Navy's 40 mm automatic AA gun; the Mk VIII from 1930, on single, quad
  and eight-barrel mountings, and 57 twin mountings were made for the Army. 96-98 rounds/min a
  barrel on controlled fire, 115 automatic. The high-velocity round (1938) is a 1.81 lb shell at
  2,400 ft/s, effective to 1,700 yd, with an AA ceiling of 13,300 ft. The older low-velocity round
  is 2.0 lb at 1,920 ft/s, effective to 1,200 yd. It was obsolescent by 1939: a low velocity, a
  small burster, and no tracer until 1941 [31].
- **3-inch 20 cwt:** the Army's heavy AA gun from 1914 until the 3.7-inch came from 1938; Britain
  had about 500 when the war began. A 16 lb HE shell (from 1916) at 2,000 ft/s, 16-18 rounds/min,
  an effective ceiling of 16,000 ft and a maximum of 22,000 ft [32]. Another page gives 20-25
  rounds/min and ceilings of 15,700 and 25,200 ft [33].

Against the others:

- **Machine gun:** the Vickers fires about half the MG 34's rate with the same rifle round and
  reach (8 damage a second against 15), and the .50 out-hits it (21 a second) and out-reaches it
  (100 u): the UK's is the weakest of the three.
- **Light:** the pom-pom does the most damage of the three (24 a second, against the 2 cm's 16 and
  the 37 mm's 21) and reaches between them (102 u, against 70 and 210).
- **Heavy:** the 20 cwt has the M3's burst but reaches only 16,000 ft (320 u, against the 8.8's 520
  and the M3's 560) and fires the slowest (17 a minute, against 18 and 25): above 16,000 ft the
  UK's heavy flak can't touch you.

The owner's answers (2026-12-04):

1. **The pom-pom's round:** the 1938 high-velocity one (not the 1930s low-velocity one: 1,200 yd,
   about 3,600 ft, 72 u, 16 a hit).
2. **The 20 cwt's reach:** its effective ceiling, 16,000 ft (320 u), not its maximum (22,000 ft).
   The US M3's 28,000 ft may be a maximum ([12]'s Wikipedia page gives 21,000 ft effective): checked
   in its own issue, #252.
3. **The 20 cwt's rate:** 17 a minute from [32] (Routledge), not the 20-25 of [33].
4. **Its slow shell:** kept at the heavy guns' 400 u/s, not scaled to its real 2,000 ft/s (about
   290 u/s).
5. **The Vickers' rate:** 475, the middle of 450-500.

#### Japan's guns (awaiting the owner)

Chosen for the contributor, 2026-12-22, and made the same way as the UK's; the owner's
confirmation is pending. They are Japan's row in `flak.cpp`.

| | 13 mm Type 93 | 20 mm Type 98 | 75 mm Type 88 |
|---|---|---|---|
| `rpm` | 450 | 120 | 18 |
| `damage` | 2.5 | 8 | 13 (at the burst's centre) |
| `reach_u` (height) | 66 | 70 | 476 |
| `range_u` (across) | 180 | 240 | 400 |
| `hp` | 20 | 30 | 45 |
| `speed_u_s` | 380 | 340 | 400 |
| `burst_u` | 0 | 0 | 15 |

- **13 mm Type 93:** the Hotchkiss built under licence. Its heavy round hits as the US .50's, at a little
  less rate, but it reaches only 66 u, a little over a rifle-calibre gun's 60.
- **20 mm Type 98:** the Army's light gun of 1938. The rate and the round are the Flak 30's class, so
  it takes the Flak 30's hit and reach.
- **75 mm Type 88:** the Army's standard heavy gun from 1928. Its 14.4 lb (6.5 kg) shell lies between
  the US M3's 12.8 lb and the 20 cwt's 16 lb, which share one burst, so it takes theirs. It reaches
  higher than the UK's (320 u) and lower than the 8.8 (520) and the M3 (560).

## Height: the 65,000 ft ceiling and each plane's own

- **The game's ceiling is 65,000 ft** (1300 u at 50 ft per u, `flight.ceiling_u`; owner,
  2026-12-05, #259: "Raise it to 65,000, the flight ceiling of the F-22. High enough for all jets
  later on"). It was 30,000 ft for every plane (owner, 2026-11-26), with only the secret F-22
  above it (the XF-77 Starling now reaches it too).
- **Each plane's climb fades toward its own real service ceiling and stops there** (owner,
  2026-12-05). A 1931 Fury I tops out about 28,000 ft and a Spitfire IX about 43,000 ft, while the
  F-22 and the XF-77 Starling still reach 65,000 ft. Enemy planes follow the same rule.
  - Each plane's ceiling is its researched **service ceiling** (`PlaneType::ceiling_ft`, in the
    table below), never above the game's 65,000 ft.
  - **The fade:** the height a climb gains falls off in a straight line, from full at **80%
    (start, `flight.climb_fade_from`)** of the plane's ceiling to nothing at the ceiling. The
    speed a climb costs doesn't fade, so a plane nosing up near its ceiling bleeds speed and
    barely rises, as real planes did.
  - **The fade does the work near the top** (owner, 2026-12-05). A climb closes in on the
    ceiling more and more slowly and never quite reaches it, so a plane held nose-up there bleeds
    speed toward a stall, as real planes mushed near their ceiling. Only a plane placed at its
    ceiling (by `--height` or a spawn) meets the old rule: it can't climb, and the nose is pushed
    back to level.
  - Dives and level flight are unchanged.
  - **Enemies follow the same rule** (owner, 2026-12-05: left as it is). One chasing you above its
    own ceiling noses up into its fade and loses speed; a high enough player is safe from it.
  - **Known simplifications:** the aim and lead predictions (enemy pilots, gunners, flak,
    auto-targeting), a bomb's release speed and a falling plane's arc use the full climb rate,
    not the faded one. They differ only within the top fifth of a plane's ceiling, where rounds
    fly well under a second and flak scatter is far bigger than the error.
- **The ground and planes look as before at every height.** The ground is a quarter size at
  30,000 ft (`look.zoom_at_ceiling`) and goes on shrinking to a tenth at 65,000 ft
  (`look.zoom_at_top`). The height these sizes are measured from is its own value
  (`look.zoom_height_u`, 600 u = 30,000 ft), no longer the ceiling. Planes below 30,000 ft stay at
  the smallest size, a quarter. The ground up there is made from every other pixel. The two levels are
  filtered differently, so they **cross-fade** over the 6,000 ft either side of 30,000 ft (36,000
  down to 24,000 ft; `core/view_xf.hpp`, `ground_blend`) instead of switching at once, which
  showed as a sudden blur (#341). Each is made a tile a frame ahead of being drawn (the far
  ground from 0.7 ceilings up, the near ground from 1.5 ceilings down), because a tile takes 2 to
  10 ms to make and the near ground's 230 or so tiles, all in one frame on the dive back, froze
  the game for three quarters of a second.
- **The sky is tall to climb** (owner, 2026-11-27: "too quick to climb to that altitude"): a third
  of every climb and dive becomes height (`flight.height_share`). The P-26A and He 51 climb about
  30,000 ft in 2 minutes, the bombers in 3.5 to 4.5, until their climb starts to fade near their
  own ceiling (#259). A full-speed pull-up gains about
  2,000 ft, and a full dive from 30,000 ft takes about 12 s. Speeds, turning and aim bands are
  unchanged by the height share; bombs leave with the plane's real up or down speed, and guns
  still fire where the nose points. (The altimeter reads the real height, and since #259 it has a
  third needle: `dashboard.md`.)
- **Depth** (owner, 2026-11-27): everything in the air is sized by how far below or above your
  plane it is, like perspective. Your height is full size; below you things shrink, down to the
  ground's size; above you they grow, up to **1.5×** at 30,000 ft above (`look.zoom_height_u`).
  - **From 30,000 ft the ground is drawn a quarter size** (`look.zoom_at_ceiling`), so you see
    much more of the map.
  - **Planes shrink and grow in crisp steps** of an eighth (a quarter to 1.5×), each baked as
    pixel art. The zoomed ground is drawn smooth, the one exception to pixel-perfect.
  - **Speed is the same at every height** (owner): the slower-looking ground up high is
    perspective.
  - **What falls keeps falling down the view** (#324): between your height and the ground, a
    point's drop down the view shrinks as a real perspective does (`core/view_xf.hpp`,
    `drop_scale`), meeting the ground's own scale at the ground. Sizing it by the straight-line
    depth scale made the drop stop growing 20,000 ft below you, so a bomb dropped from higher
    stopped and crept back up before it landed. Sizes and the ground are unchanged. Only the drop
    changed: a point's north-south place still shrinks by the size scale, so far south of the
    point the view is scaled about (more than about 20 px below it at 30,000 ft, 12 px at
    65,000 ft) the last of a fall can still drift a few pixels back up. Scaling that by the drop's
    scale too would fix it but squash formations north-south against their sprites' sizes.
- **The shadow gap** grows with height to **100 px** by about 17,000 ft and then holds (owner,
  2026-11-27: it was about 130 px at 30,000 ft, with the plane riding high up the screen). The
  plane now stays near the middle, at most 30 px above it; the world is scaled about a point below
  the plane to keep the gap (`core/camera.hpp`, `framing_of`).

### Each plane's ceiling (picks for the owner)

One figure a plane for `PlaneType::ceiling_ft`: its real **service ceiling** (where its best climb
has fallen to about 100 ft/min; not the absolute ceiling, where it stops), at a normal weight, for
the version the game flies. Where the plane's research doc already chose, the pick is the figure it
cites first. The owner confirms each pick on #247's approval page. In the Sources column,
`planes/<id>.md [n]` is source n of that plane's research doc, and the numbers in that row's Other
figures are the doc's too; in the other rows they are this file's list (Sources, below).

| Plane | Ceiling picked (ft) | Other figures | Sources |
|---|---|---|---|
| Boeing P-12E (`p12e`) | **26,300** | none found | [14] (from Angelucci), [124] |
| Boeing P-26A (`p26a`) | **27,400** | none found | [4] (HistoryOfWar and Planes of Fame), [123] |
| Curtiss P-36A (`p36a`) | **32,700** | 33,000 ft [18] | [21] (from Dean and Hagedorn; Swanborough and Bowers) |
| Curtiss P-40B (`p40b`) | **32,400** | 32,000 ft [6]; 9,906 m (32,500 ft) [8]; "effective ceiling about 25,000 ft", from its single-stage supercharger [9] | `planes/p40b.md` [2] (Baugher) |
| Curtiss P-40E (`p40e`) | **30,000** | 31,350 ft absolute [2]; 29,000 ft [10]; 29,100 ft [12]; 28,000 ft [6]; 30,000 ft [9] | `planes/p40e.md` [2] (the AAF's performance summary) |
| Grumman F4F-4 (`f4f4`) | **34,000** | 33,600 ft with six guns, 34,800 with four [2]; 35,000 ft (No. 4058) [3]; 33,100 ft (No. 02135 at 7,933 lb, whose climb the game uses) [5]; 33,700 ft [8] | `planes/f4f4.md` [1] (BuAer) |
| Lockheed P-38F (`p38f`) | **39,000** | Eglin: service about 38,000 ft, operational about 30,000 ft (coolant and carburettor air temperatures) [8] | `planes/p38f.md` [5][6] |
| Arado Ar 65E (`ar65`) | **24,935** (7,600 m) | none found | [16] (from Green), [17] |
| Heinkel He 51B (`he51b`) | **25,300** (7,700 m) | 7,400 m (24,280 ft) for the B-2, the floatplane [125] | [3] (from Donald), [125] |
| Messerschmitt Bf 109B (`bf109b`) | **26,575** (8,100 m) | 9,000 m (29,530 ft) for the B-1 [126] | [20] (the source of its speed and climb) |
| Messerschmitt Bf 109E-3 (`bf109e3`) | **34,100** (10,400 m) | 11,000 m (36,100 ft) "service ceiling" [6]; 10,500 m (34,450 ft) [15]; 36,000 ft [16]; 32,000 ft absolute, measured in the French trial of No. 1304 [8] | `planes/bf109e3.md` [5] (Messerschmitt, 1942) |
| Messerschmitt Bf 110C (`bf110c`) | **32,810** (10,000 m) | none: its six sources agree | `planes/bf110c.md` [1][2][3][4][6][7] |
| Messerschmitt Bf 109F-4 (`bf109f4`) | **38,060** (11,600 m) | 11,800 m (38,710 ft) [2]; 11,000 m (36,090 ft) [5]; 37,000 ft (the F-2) [6] | `planes/bf109f4.md` [1] (Messerschmitt, flown, 1941), [4] |
| Focke-Wulf Fw 190A-3 (`fw190a3`) | **34,450** (10,500 m) | 32,800 ft de-rated, to 500 ft/min, a stricter mark [4]; 35,000 ft de-rated, 36,500 ft at full rating (est.) [5]; 34,775 ft [9]; 10,600 m (34,780 ft) [12] | `planes/fw190a3.md` [1] (Focke-Wulf, 1942) |
| Junkers Ju 87D (`ju87d`) | **24,000** (7,300 m) | 7,320 m (24,020 ft) [4][5]; 7,000 m (22,970 ft) [6] (a game's figure) | `planes/ju87d.md` [1] |
| Messerschmitt Bf 109G-6 (`bf109g6`) | **36,700** (11,200 m), approved 2026-12-07 | 11,500 m with MW 50 [2]; 11,130 m (G-6 trop) [6]; 12,000 m (the G-6/AS) [1][2][12] | `planes/bf109g6.md` [1] (GL/C-E 2, 1944) |
| Focke-Wulf Fw 190A-8 (`fw190a8`) | **33,800** (10.3 km), approved 2026-12-07 | 9.95 km (32,640 ft) at 4,300 kg, 10.6 km (34,780 ft) at the raised boost [3]; 10,350 m [11] | `planes/fw190a8.md` [2] (RLM, 1944) |
| Focke-Wulf Fw 190F-8 (`fw190f8`) | **32,800** (10,000 m), approved 2026-12-07 | 10,600 m (34,780 ft) [7]; 10,360 m (34,000 ft) [10]; 6,250 m with the full bomb load [9] | `planes/fw190f8.md` [8] (the F-3's practical ceiling) |
| Hawker Fury I (`fury1`) | **28,000** | 29,200 ft in a trial [D] | `planes/fury1.md` [B][C][G] |
| Gloster Gauntlet II (`gauntlet2`) | **33,500** | 33,497 ft [3]; 10,200 m [6] | `planes/gauntlet2.md` [1][2][4] |
| Gloster Gladiator I (`gladiator1`) | **32,800** | 33,000 ft [3][5] | `planes/gladiator1.md` [1][2][4] |
| Hawker Hurricane I (`hurricane1`) | **33,500**, at mean weight (6,440 lb) | 32,500 ft at maximum weight [1]; 33,750 ft (est., L2026 on trial at 6,316 lb) [6]; the prototype 34,500 ft (est.) [10] | `planes/hurricane1.md` [1] (the Air Ministry data sheet) |
| Supermarine Spitfire I (`spitfire1`) | **34,700** (N3171, the standard flown) | 34,400 ft (est., K9793, two-pitch) [3]; 31,900 ft (K9787, wooden fixed pitch) [3a] | `planes/spitfire1.md` [3] (A&AEE) |
| Bristol Beaufighter IF (`beaufighter1`) | **28,900** | 26,500 ft [3][8]; 9,382 m (30,780 ft) [5] | `planes/beaufighter1.md` [6][7] |
| Hawker Hurricane IIc (`hurricane2c`) | **35,600**, at maximum weight (7,640 lb, nearest the RAE's 7,560 lb the game's speed and climb are from) | 35,900 ft at mean weight (7,290 lb) [1]; 36,000 ft [4] | `planes/hurricane2c.md` [1] (the Air Ministry data sheet) |
| Supermarine Spitfire Vb (`spitfire5b`) | **37,500** (est. by A&AEE on W3134, the trial the game's figures are from) | 35,000 ft [2]; 37,000 ft [9] | `planes/spitfire5b.md` [3a] |
| Hawker Typhoon Ib (`typhoon1b`) | **32,200** (A&AEE's estimate on R.7700, approved 2026-12-07) | 33,000 ft at maximum weight [3]; 34,500 ft at the combat rating [2]; 31,800 ft [6] | `planes/typhoon1b.md` [1] |
| Supermarine Spitfire IX (`spitfire9`) | **43,400** (BF274 at the combat rating, approved 2026-12-07, S2) | 42,100 ft at the normal climb rating [1]; 43,000 ft [2][3] | `planes/spitfire9.md` [1] |
| de Havilland Mosquito FB.VI (`mosquito6`) | **33,000** (approved 2026-12-07, Q1) | 29,800 ft estimated on HJ679 with drop tanks [1]; 33,300 ft [11] | `planes/mosquito6.md` [14] |
| Hawker Tempest V (`tempest5`) | **34,000** (A&AEE on JN731, approved 2026-12-07, H4) | 35,000 ft at maximum weight, 36,000 ft at mean [4]; 36,500 ft [1] | `planes/tempest5.md` [3] |
| Republic P-47D (`p47d`) | **40,500** (the D-10 at 13,234 lb; owner, 2026-12-07) | 41,300 ft absolute [5]; 39,000 ft (a D-6 without water) [6]; 35,000-36,000 ft [9]; 42,000 ft [10] | `planes/p47d.md` [5] |
| Grumman F6F-3 (`f6f3`) | **37,000** (No. 40164, overload, military power; owner, 2026-12-07) | 37,800-38,900 ft lighter [4]; 38,800 ft (the -10W) [1]; 34,400-35,500 ft (Grumman est.) [2] | `planes/f6f3.md` [3] |
| North American P-51B (`p51b`) | **42,000** (Wright Field; owner, 2026-12-07) | 42,600 ft absolute [2]; 42,800 ft at combat rating [8]; 40,500 ft (the V-1650-7) [4] | `planes/p51b.md` [2][3] |
| Vought F4U-1D (`f4u1d`) | **39,300** (BuAer, normal power, 12,175 lb; owner, H3) | 40,000 ft combat and 39,800 military power [2]; 37,100 ft (Vought est.) [3]; 37,000 ft [14] | `planes/f4u1d.md` [2] |
| North American P-51D (`p51d`) | **41,600** (Wright Field, D-15-NA 44-15342; owner, 2026-12-07) | 41,900 ft [1][2]; 41,500 ft at mean weight [5]; 40,500 ft [14] | `planes/p51d.md` [6] |
| Nakajima A2N3 (`a2n`) | **29,500** (9,000 m), the owner's confirmation pending | 7,000 m (22,970 ft) [L] | `planes/a2n.md` [D][E][F][H] |
| Japan's other eleven | in `design/japan.md`, The line; the owner's confirmation pending | in each one's file | `planes/<id>.md` |
| Keystone B-6A (`b6a`) | **14,100** | none found | [23], [24] |
| Martin B-10B (`b10b`) | **24,200** | none found | [5] (from Swanborough and Bowers), [6] (HistoryOfWar) |
| Dornier Do 23G (`do23g`) | **13,800** (4,200 m) | none found | [25] (from Green; Donald), [26] |
| Heinkel He 111B-2 (`he111b`) | **22,965** (7,000 m) | none found | [7] (its figures are the B-2's: DB 600CG, 229.9 mph), [127] |
| Handley Page Heyford IA (`heyford`) | **21,000** | none: its five sources agree | `planes/heyford.md` [1][2][3][4][5] |
| Bristol Blenheim I (`blenheim1`) | **27,280** | 32,000 ft [3] (its text); 7,500 m (24,600 ft) [3] (its table) | `planes/blenheim1.md` [4] |
| Lockheed Martin F-22A Raptor (`f22`) | **65,000** | | the owner's (2026-12-05, #259) |
| XF-77 Starling (`xwing`) | **65,000** | the game's ceiling; no real service ceiling (the T-65B it is inspired by has none either) | `planes/xwing.md` |

Every bomber's ceiling is above the height it raids at (`raid_top_ft`). The B-6A and the Do 23G
raid up to 12,000 ft, though, above where their climb starts to fade (80% of their ceilings: 11,280
and 11,040 ft), so near the top of their band a climb gains only about three quarters and two
thirds of its height.

### The early bombers (the first raids)

| | Keystone B-6A | Dornier Do 23G |
|---|---|---|
| Nation | US | Germany |
| In service | 1931 | 1934 |
| Top speed | 120 mph [23][24] | 160 mph [25][26] |
| Cruise | 103 mph [23] | 130 mph [25][26] |
| Climb | 690 ft/min [24] | 890 ft/min [25][26] |
| Stall | 55 mph (est.) | 65 mph (est.) |
| Full circle (real) | 30 s (est.) | 32 s (est.) |
| Endurance | 8 h (825 mi at cruise) [23] | 7.5 h [25] |
| Engines | 2 | 2 |
| Guns | 3 × .30: nose, rear cockpit, ventral [24]; 500 rounds each (est.) | 3 × 7.92 mm MG 15: nose, dorsal, ventral [25][26]; 750 each (est.) |
| Bombs | 4 × 500 lb (2,000 lb standard [24]) | 4 × 250 kg (1,000 kg [25]) |
| Raid height | up to 12,000 ft (ceiling 14,100 ft [23]) | up to 12,000 ft (ceiling 13,800 ft [25]) |
| Colours | olive drab, chrome yellow wings and tail | light grey |

The later bombers raid from wave 9 at their real cruising speeds: the **B-10B 193 mph** [5] and
the **He 111B-2 229 mph** [7] (owner, 2026-11-27).

## The later roster (names only; an open list)

For the US, Germany and the UK from 1931 to 1945 the lines are now chosen (12 fighters a nation to
start, then about 6 bombers): `aircraft_roster.md` (owner, 2026-12-04). The table below stays the
open list for the other nations and the later eras.

| Era | US | UK | Germany | Italy | Japan | USSR |
|---|---|---|---|---|---|---|
| Pre-war | P-12E, P-26A, P-36A, B-10B, B-17B | Gladiator, Hurricane I, Blenheim I | Ar 65, He 51, Bf 109B/D, He 111B, Do 17 | CR.32, CR.42, SM.79 | Ki-27, A5M, G3M, Ki-21 | I-15, I-16, SB |
| WWII | P-40, P-38, P-47, P-51, F4F, F6F, F4U, B-25, B-17, B-24 | Spitfire, Typhoon, Mosquito, Lancaster | Bf 109E-K, Fw 190, Bf 110, Ju 87, Ju 88, Me 262 | C.202, C.205 | A6M, Ki-43, Ki-84, N1K, G4M | Yak-9, La-5, Il-2, Pe-2 |
| Korea | F-86, F-80, F9F, B-29 | Meteor | (West) | (West) | (West) | MiG-15, Il-28 |
| Vietnam | F-4, F-105, F-8, A-4 | | | | | MiG-17, MiG-21 |
| Cold War | F-15, F-16, F/A-18, A-10 | Tornado, Harrier | Tornado | Tornado | F-15J | MiG-23, MiG-29, Su-27 |

## Open questions

1. **The (est.) figures** in the v0.1 table: check them, or point to better sources.
2. ~~P-26A armament~~: two .30s, the .50 an upgrade (owner, 2026-11-27).
3. **The scale factors** (speed 0.641, turn 4.44, climb 0.00636) are start values for
   playtesting.
4. **The Pacific map** for Japan: in v0.3 with the other four nations, or later?
5. **Jets** (Korea onwards) are 2-3 times faster than these planes. The map, the scale or both will
   need to grow for those eras.

## Sources

1. [National Museum of the USAF: Boeing P-26A](https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/198089/boeing-p-26a/)
2. [Smithsonian NASM: Boeing P-26A Peashooter](https://si.edu/object/nasm_A19730273000)
3. [Wikipedia: Heinkel He 51](https://en.wikipedia.org/wiki/Heinkel_He_51)
4. [HistoryOfWar: Boeing P-26](https://www.historyofwar.org/articles/weapons_boeing_P-26.html); [Planes of Fame: P-26A](https://planesoffame.org/aircraft/plane-P-26A) (as m/min)
5. [Wikipedia: Martin B-10](https://en.wikipedia.org/wiki/Martin_B-10)
6. [National Museum of the USAF: Martin B-10](https://www.nationalmuseum.af.mil/Visit/MuseumExhibits/FactSheets/Display/tabid/509/Article/197393/martin-b-10.aspx); [HistoryOfWar: Martin B-10](https://www.historyofwar.org/articles/weapons_martin_B-10.html)
7. [HistoryOfWar: Heinkel He 111B](https://www.historyofwar.org/articles/weapons_he111B.html)
8. [Wikipedia: 2 cm Flak 30, Flak 38 and Flakvierling 38](https://en.wikipedia.org/wiki/2_cm_Flak_30,_Flak_38_and_Flakvierling_38)
9. [Lone Sentry: TM-E 30-451, German antiaircraft guns](https://lonesentry.com/manuals/german_aa/gaa7_german_antiaircraft_aa_guns.html)
10. [Wikipedia: 8.8 cm Flak 18/36/37/41](https://en.wikipedia.org/wiki/8.8_cm_Flak_18/36/37/41)
11. [Wikipedia: 37 mm gun M1](https://en.wikipedia.org/wiki/37_mm_gun_M1)
12. [Wikipedia: 3-inch anti-aircraft gun M3](https://en.wikipedia.org/wiki/3-inch_anti-aircraft_gun_M3); [WW2DB](https://ww2db.com/weapon.php?q=a161)
13. [War Thunder wiki: P-26A-34 M2](https://wiki.warthunder.com/P-26A-34_M2) (the .50's 200 rounds; a game reference, so treated as an estimate)
14. [Wikipedia: Boeing P-12](https://en.wikipedia.org/wiki/Boeing_P-12)
15. [HistoryOfWar: Boeing P-12](https://www.historyofwar.org/articles/weapons_boeing_P-12.html)
16. [Wikipedia: Arado Ar 65](https://en.wikipedia.org/wiki/Arado_Ar_65)
17. [Warbirds Resource Group: Ar 65](https://warbirdsresourcegroup.org/LRG/ar65.html)
18. [HistoryOfWar: Curtiss P-36A](https://www.historyofwar.org/articles/weapons_curtiss_P-36A.html)
19. [HistoryOfWar: Bf 109B](https://www.historyofwar.org/articles/weapons_bf_109B.html)
20. [Warbirds Resource Group: Bf 109B](https://warbirdsresourcegroup.org/LRG/luftwaffe_messerschmitt_bf109b_specifications.html)
21. [Wikipedia: Curtiss P-36](https://en.wikipedia.org/wiki/Curtiss_P-36_Hawk)
22. [HistoryOfWar: Bf 109C](https://www.historyofwar.org/articles/weapons_bf_109C.html)
23. [Wikipedia: Keystone B-6](https://en.wikipedia.org/wiki/Keystone_B-6)
24. [HistoryOfWar: Keystone B-6A](https://www.historyofwar.org/articles/weapons_keystone_B-6A_Panther.html)
25. [Wikipedia: Dornier Do 23](https://en.wikipedia.org/wiki/Dornier_Do_23)
26. [Warbirds Resource Group: Do 23G](https://warbirdsresourcegroup.org/LRG/luftwaffe_dornier_do23_specifications.html)
27. [Lone Sentry: TM-E 30-451, German MG 34](https://lonesentry.com/manuals/tme30/ch7sec2sub6.html)
28. [NavWeaps: .50 cal M2 machine gun](https://navweaps.com/Weapons/WNUS_50cal-M2_MG.htm)
29. [Wikipedia: Vickers machine gun](https://en.wikipedia.org/wiki/Vickers_machine_gun)
30. [Vickers MG Collection & Research Association: Mountings, tripods and stands](https://vickersmg.blog/in-use/accessories/mountings-and-stands/)
31. [NavWeaps: British 2-pdr Mark VIII](https://navweaps.com/Weapons/WNBR_2pounder_m8.php); [Wikipedia: QF 2-pounder naval gun](https://en.wikipedia.org/wiki/QF_2-pounder_naval_gun)
32. [Wikipedia: QF 3-inch 20 cwt](https://en.wikipedia.org/wiki/QF_3-inch_20_cwt) (its rate and ceilings from Routledge, *Anti-Aircraft Artillery 1914-55*, 1994, p. 13)
33. [Royal Artillery 1939-45: 3 inch 20 cwt gun](https://ra39-45.co.uk/guns-equipment/3-inch-20-cwt-gun)
34. [Wikipedia: Hawker Fury](https://en.wikipedia.org/wiki/Hawker_Fury)
35. [Aviation History: Hawker Fury](http://www.aviation-history.com/hawker/fury.html) (Fury I specifications)
36. [Wikipedia: Gloster Gauntlet](https://en.wikipedia.org/wiki/Gloster_Gauntlet)
37. [HistoryOfWar: Gloster Gauntlet](https://www.historyofwar.org/articles/weapons_gloster_gauntlet.html)
38. [Wikipedia: Gloster Gladiator](https://en.wikipedia.org/wiki/Gloster_Gladiator)
39. [HistoryOfWar: Gloster Gladiator](https://www.historyofwar.org/articles/weapons_gloster_gladiator.html)
40. [Dinger's Aviation Pages: aircraft machine guns](https://dingeraviation.net/machineguns/aircraftmguns.htm) (the Vickers .303's 850 rounds/min with its muzzle booster)
41. [Wikipedia: Lewis gun](https://en.wikipedia.org/wiki/Lewis_gun)
42. [Air Ministry data sheet, Hurricane I, Merlin III, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/hurricane/hurricane-I-ads.jpg)
43. [WWII Aircraft Performance: Hurricane I](http://www.wwiiaircraftperformance.org/hurricane/hurricane-I.html) (A&AEE's trial of L2026, Rotol, June 1940); [A&AEE: the prototype K5083](http://www.wwiiaircraftperformance.org/hurricane/k5083.html) (its stalling speeds)
44. [Wikipedia: Hawker Hurricane](https://en.wikipedia.org/wiki/Hawker_Hurricane); [Hawker Hurricane variants](https://en.wikipedia.org/wiki/Hawker_Hurricane_variants)
45. [Wikipedia: Supermarine Spitfire (early Merlin-powered variants)](https://en.wikipedia.org/wiki/Supermarine_Spitfire_(early_Merlin-powered_variants))
46. [Mike Williams: Spitfire Mk I Performance Testing](https://web.archive.org/web/2021/http://www.spitfireperformance.com/spitfire-I.html) (A&AEE's trial of N3171, March 1940; RAE's turning trials)
47. [Warbirds Resource Group: Supermarine Spitfire](https://warbirdsresourcegroup.org/BARC/spitfire.html)
48. [RAF Jever: Spitfire Mk II Pilot's Notes, stalling speeds](https://www.rafjever.org/spitfirepic047.htm)
49. [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun) (the British .303 Mk II: 1,150 rounds/min)
50. [Wikipedia: Handley Page Heyford](https://en.wikipedia.org/wiki/Handley_Page_Heyford) (Mk IA data from Thetford, *Aircraft of the Royal Air Force 1918-57*)
51. [HistoryOfWar: Handley Page Heyford](https://www.historyofwar.org/articles/weapons_heyford.html)
52. [Aviation History: The Handley Page Heyford](https://www.aviation-history.com/handleypage/heyford.htm)
53. [Aviadejavu: Handley Page Heyford](https://aviadejavu.ru/Site/Crafts/Craft21858.htm) (extracts from Flight, 1933-1941)
54. [British Empire: RAF Lewis Mk III machine gun](https://www.britishempire.co.uk/forces/rafarmaments/machineguns/rafmachinegunlewis3.htm)
55. [Wikipedia: NIVO](https://en.wikipedia.org/wiki/NIVO)
56. [BAE Systems Heritage: Bristol 142M Blenheim I](https://www.baesystems.com/heritage/page/bristol-142m-blenheim-i)
57. [Wikipedia: Bristol Blenheim](https://en.wikipedia.org/wiki/Bristol_Blenheim)
58. [Aviation of World War II: Bristol Blenheim Mk I](https://airpages.ru/eng/uk/blenh1.shtml)
59. [HistoryOfWar: Bristol Blenheim, production and performance figures](https://www.historyofwar.org/articles/weapons_bristol_blenheim_stats.html)
60. [G. E. Pringle, Stalling Tests on a Blenheim, ARC R&M 1966 (1939), Cranfield AERADE](https://aerade.cranfield.ac.uk/handle/1826.2/1443)
61. [211 Squadron: Blenheim armament](https://211squadron.org/blenheim_armament.html) (from AP 1530A Vol I, 1937)
62. [Dinger's Aviation Pages: black and white undersides](https://dingeraviation.net/articles/blackandwhite.htm) (Sky ordered for the fighters' undersides on 6 June 1940)
63. [Flugzeugdatenblatt, 109 E-1 and E-3 (Flugzeughandbuch, Anlage 4), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/me109/Me-109e-flugzeugdatenblatt.jpg)
64. [Bf 109 E Flugzeughandbuch, flight performance curves, 16 December 1939](http://www.wwiiaircraftperformance.org/me109/me109e-handbookcurve.jpg)
65. [A&AEE report /755: Messerschmitt 109 Fighter, Brief Handling Trials (June 1940)](http://www.wwiiaircraftperformance.org/me109/me109e-aaee.pdf) (its stalling speeds)
66. [Muster eines Ladeplanes BF 109 E-3 (sample loading plan)](http://www.wwiiaircraftperformance.org/me109/Me109e3-ladeplanes.jpg)
67. [Wikipedia: Messerschmitt Bf 109 variants](https://en.wikipedia.org/wiki/Messerschmitt_Bf_109_variants)
68. [Wikipedia: MG FF cannon](https://en.wikipedia.org/wiki/MG_FF_cannon)
69. [Messerschmitt AG, Datenblatt 109 F 4, flown (29.11.41), via Kurfürst](http://www.kurfurst.org/Performance_tests/109F4_Datenblatts/109F4_dblatt_flown.html)
70. [Messerschmitt AG, Datenblatt 109 F 4, calculated (1.7.42), via Kurfürst](http://www.kurfurst.org/Performance_tests/109F4_Datenblatts/109F4_dblatt_calculated.html)
71. [Wikipedia: MG 151 cannon](https://en.wikipedia.org/wiki/MG_151_cannon)
72. [Warbirds Resource Group: Bf 109F specifications](https://warbirdsresourcegroup.org/LRG/luftwaffe_messerschmitt_bf109f_specifications.html)
73. [Report No. 234, Air Ministry and M.A.P., 5 August 1942: Focke-Wulf 190A-3, M.P.499](http://www.wwiiaircraftperformance.org/fw190/fw-190-rep234.pdf)
74. [Air Ministry A.I.2(g) Report No. 2092, 11 August 1942: Performance of Fw 190 Fighter](http://www.wwiiaircraftperformance.org/fw190/fw-190-rep2092.pdf)
75. [*Flying to the Limit*, chapter 9, "Focke-Wulf Fw 190A"](https://erenow.org/ww/flying-limit-testing-world-war-ii-single-engined-fighter-aircraft/9.php) (the AFDU trial of MP499: its stalling speeds)
76. [RLM Technisches Amt, 30 July 1942: Vorläufige Flugstrecken Fw 190 A-3](http://www.wwiiaircraftperformance.org/fw190/fw-190-a3-glctt-30july42.pdf)
77. [WWII Aircraft Performance: Fw 190 A-3 Performance](http://www.wwiiaircraftperformance.org/fw190/fw190a3.html) (the units' strength returns, 1942)
78. [Wikimedia Commons: Fw 190 weapons arrangement](https://commons.wikimedia.org/wiki/File:Fw_190_weapons_arrangement.jpg) (from the Fw 190 A-2 armament manual)
79. [Ghost Bombers: miscellaneous markings, page 2](https://ghostbombers.com/markings/misc2.html) (the orders for a yellow nose and rudder, September 1940)
80. [Eduard Info 08/2024: markings for the Bf 109E-4](https://info.eduard.com/en/08-2024-1/markings-for-bf-109e-4-1-32) (1940 camouflage and ID marks)
81. [Eduard Info 10/2025: markings for the Bf 109F-4](https://info.eduard.com/en/10-2025-1/markings-for-bf-109f-4-1-48)
82. [Eduard Info 02/2025: markings for the Fw 190A-3](https://info.eduard.com/en/02-2025-1/markings-for-fw-190a-3-1-48)
83. [Joe Baugher: Curtiss P-40B](http://www.joebaugher.com/usaf_fighters/p40_4.html)
84. [HistoryOfWar: Curtiss P-40 Warhawk performance figures](https://www.historyofwar.org/articles/weapons_P-40_stats.html)
85. [Air Publication 2013A, Pilot's Notes, Tomahawk I (transcribed by Daniel Ford), Warbird's Forum](https://warbirdforum.com/manual.htm)
86. [Joe Baugher: Curtiss P-40E](http://www.joebaugher.com/usaf_fighters/p40_8.html)
87. [AAF Official Performance Summary, P-40E, via WWII Aircraft Performance (archived)](https://web.archive.org/web/20231202054516/http://www.wwiiaircraftperformance.org/P-40/P-40E_Official_Performance_Summary.jpg)
88. [Memorandum report, P-40E A.C. 40-405, 1 December 1941 (archived)](https://web.archive.org/web/20231202054516/http://www.wwiiaircraftperformance.org/P-40/P-40E_40-405_PHQ-M-19-1320-A.jpg)
89. [National Museum of the USAF: Curtiss P-40E Warhawk (archived)](https://web.archive.org/web/20231205125454/https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/196309/curtiss-p-40e-warhawk/)
90. [AFDIS data sheet, P-40E "Kittyhawk I", 16 June 1943 (archived)](https://web.archive.org/web/2022/http://www.wwiiaircraftperformance.org/P-40/P-40E-Specifications_Performance.jpg)
91. [IL-2 Sturmovik forum: P-40 turn rate / flight model check, page 4](https://forum.il2sturmovik.com/topic/25323-p-40-turn-rateflight-model-check/page/4) (quoting the Kittyhawk I Pilot's Notes and an A&AEE report; secondary)
92. [Bureau of Aeronautics: Airplane Characteristics & Performance, Model F4F-4, 1 July 1943, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4f/f4f-4.pdf)
93. [Grumman Report 1471C: Detail Specification for Model F4F-4 Airplane, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4f/f4f-4-detail-specification.pdf)
94. [NAS Anacostia: F4F-4 No. 02135, miscellaneous tests at military power (September 1942), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4f/f4f-4-02135.pdf)
95. [Wikipedia: Grumman F4F Wildcat](https://en.wikipedia.org/wiki/Grumman_F4F_Wildcat)
96. [Joe Baugher: Lockheed P-38F Lightning](https://www.joebaugher.com/usaf_fighters/p38_10.html)
97. [HistoryOfWar: Lockheed P-38F Lightning](https://www.historyofwar.org/articles/weapons_P-38F.html)
98. [Warbirds Resource Group: P-38 specifications](https://warbirdsresourcegroup.org/URG/p38_specifications.html); [P-38 variants](https://warbirdsresourcegroup.org/URG/p38_variants.html)
99. [Wright Field: performance chart, P-38F, 23 May 1942 (archived)](https://web.archive.org/web/20211215182350if_/http://www.wwiiaircraftperformance.org/p-38/P-38F-chart-1400.jpg)
100. [Wright Field: P-38G 42-12690, stall tests, 22 October 1942 (archived)](https://web.archive.org/web/20211215182350if_/http://www.wwiiaircraftperformance.org/p-38/P-38G_42-12690_FS-M-19-1492-A.pdf)
101. [Wikipedia: Lockheed P-38 Lightning](https://en.wikipedia.org/wiki/Lockheed_P-38_Lightning) (its armament and rates)
102. [Wikipedia: M2 Browning](https://en.wikipedia.org/wiki/M2_Browning) (the AN/M2 aircraft gun: 750-850 rounds a minute)
103. [AAF Official Summary of Characteristics, P-40E, via WWII Aircraft Performance (archived)](https://web.archive.org/web/20231202054516/http://www.wwiiaircraftperformance.org/P-40/P-40E_Official_Summary_of_Characteristics.jpg)
104. [Wikipedia: Bristol Beaufighter](https://en.wikipedia.org/wiki/Bristol_Beaufighter)
105. [HistoryOfWar: Bristol Beaufighter, variants and stats](https://www.historyofwar.org/articles/weapons_beaufighter_variants.html)
106. [Aviation of World War II: Bristol Beaufighter Mk IF](https://airpages.ru/eng/uk/boif.shtml)
107. [Pilotfriend: Bristol Beaufighter](https://pilotfriend.com/photo_albums/timeline/ww2/Bristol%20Beaufighter.htm) (the Mk IF figures)
108. [211 Squadron: Bristol Beaufighter](http://www.211squadron.org/bristol_beaufighter.html) (the TF X's stalling speeds and weights)
109. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404) (the 60-round drum; 600-750 rounds/min)
110. IWM photographs of No. 252 Squadron's Mk IFs on Wikimedia Commons: [CH 2736](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Beaufighter._CH2736.jpg), [CH 2739](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Beaufighter._CH2739.jpg)
111. [Air Ministry data sheet, Hurricane IIC, Merlin XX (6.8.41), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/hurricane/Hurricane-IIC-ADS.jpg)
112. [RAE chart, Hurricane IIc at 7,560 lb, speed and climb against height (4.12.41)](http://www.wwiiaircraftperformance.org/hurricane/hurricane-IIc-raechart-level.jpg)
113. [Pilot's Notes, Hurricane IIA, IIB, IIC, IID and IV (AP 1564B), via Aviation of WWII](https://airpages.ru/eng/uk/hur_08.shtml) (the stalling speeds)
114. [Air of Authority: RAF camouflage and markings (AP 2656)](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (the day fighters' Dark Green and Ocean Grey over Medium Sea Grey)
115. [Scalemates: Humbrol 106 Ocean Grey](https://www.scalemates.com/colors/humbrol--652/106-ocean-grey-enamel-matt--88) (a paint maker's match)
116. [W3Schools: British Standard (BS 381C) colours](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
117. [A&AEE: Spitfire Mk VB W.3134, brief performance trials, 18 June 1941 (archived)](https://web.archive.org/web/2021/http://www.spitfireperformance.com/w3134.html)
118. [Air Ministry: Aircraft Types, Spitfire V, Merlin 45, July 1941, via WWII Aircraft Performance](https://web.archive.org/web/2021id_/http://www.wwiiaircraftperformance.org/Spitfire_V_Merlin_45_July1941)
119. [NACA WR L-334: Measurements of the flying qualities of a Supermarine Spitfire VA airplane (1942)](https://ntrs.nasa.gov/citations/19930092582) (its three-view with the front view, and photographs)
120. [Wikipedia: Supermarine Spitfire variants: specifications, performance and armament](https://en.wikipedia.org/wiki/Supermarine_Spitfire_variants:_specifications,_performance_and_armament)
121. [Dinger's Aviation Pages: Spitfire markings and camouflage](https://www.dingeraviation.net/spitfire/spitmark.htm)
122. [HistoryOfWar: Supermarine Spitfire, the gun wings](https://www.historyofwar.org/articles/weapons_spitfire_wings.html)
123. [Wikipedia: Boeing P-26 Peashooter](https://en.wikipedia.org/wiki/Boeing_P-26_Peashooter) (its P-26A specifications, from Aviation-history.com)
124. [Planes of Fame: P-12E (F4B-3)](https://planesoffame.org/aircraft/plane-P-12E-F4B-3)
125. [Aviation of World War II: Heinkel He 51](https://airpages.ru/eng/lw/he51.shtml) (its He 51B-1 and B-2 columns)
126. [Wikipedia (German): Messerschmitt Bf 109](https://de.wikipedia.org/wiki/Messerschmitt_Bf_109) (its technical data, the B-1 column)
127. [Classic Warbirds: Heinkel He 111](https://www.classicwarbirds.co.uk/german-aircraft/heinkel-he-111.php)
128. [Joe Baugher: Boeing P-12](https://www.joebaugher.com/usaf_fighters/p12.html) (the P-12E's initial climb, 1,920 ft/min; `planes/p12e.md` [2])
129. [All-Aero: Boeing 266 / P-26 / 281 Peashooter](https://all-aero.com/2024/01/05/boeing-266-p-26-281-peashooter/) (the P-26A's 500 rounds a .30; `planes/p26a.md` [10])
130. [Joe Baugher: Curtiss P-36A](https://www.joebaugher.com/usaf_fighters/p36_1.html) (3,400 ft/min initial; `planes/p36a.md` [2])
131. [Wikipedia: Type 93 heavy machine gun](https://en.wikipedia.org/wiki/Type_93_heavy_machine_gun) (its range from NavWeaps)
132. [Lone Sentry: Intelligence Bulletin, September 1943, Type 98 AA/AT gun](https://www.lonesentry.com/articles/jp_type98/)
133. [Wikipedia: Type 88 75 mm AA gun](https://en.wikipedia.org/wiki/Type_88_75_mm_AA_gun)

## The secret planes

### F-22A Raptor

(owner, 2026-11-30; `aircraft_tree.md`) Figures marked (est.) are game estimates, for the owner to
check; the real ones are classified, vary by source, or don't apply at this scale.

| | F-22A |
|---|---|
| Year | 2005 |
| Top speed | 1,500 mph |
| Climb | 62,000 ft/min (est.) |
| Stall | 120 mph (est.) |
| Full circle | 15 s (est.) |
| Endurance | 3 h (est.) |
| Ceiling | 65,000 ft |
| Engines | two, side by side in the body |
| Gun | one M61A2 20 mm, 6,000 rounds a minute, 480 rounds |
| Bombs | none |
| Hit points | twice a fighter's (owner) |

- **A jet:** constant thrust up to its top speed, where a propeller gives constant power.
- **Its engines** are hit along the body and from either side, not out on the wings. Losing one
  leaves half the thrust.
- **The model:** blocky and original, with no national markings, shaped from a three-view of the
  real aircraft (owner, 2026-12-01: it should show the real likeness): diamond wings swept 42
  degrees in front, the trailing edge angling forward to clipped tips; six-sided tailplanes;
  trapezoid fins canted 28 degrees; a chined nose and a rounded bubble canopy; a deep body with
  parallelogram intakes leaning in toward the keel; two flat nozzles.
- **True size** (owner, 2026-12-01), so it is a bigger target than the other fighters (size 1.6).
  Hit zones and the damage diagram follow the shape.
- **In the game's style** (owner, 2026-11-30): flat colours like the other planes: three greys
  with a dark belly, a gold canopy and a red glow in the nozzles.

### The easter egg: XF-77 Starling

The second secret plane (`planes/xwing.md`, `aircraft_tree.md`): the game's own **XF-77 Starling**
(internal id `xwing`), a fictional 1977 US starfighter and the game's one exception to the
real-aircraft rule. Its shape and figures are inspired by the Incom T-65B X-wing from *Star Wars*;
its name, L-7 cannons and cockpit panel are the game's own. It is US-only, a FREE row on the US
tab beside the Raptor's; type **XWING** on the plane screen to unlock it (the code keeps its
original spelling). A developer can open it with `--xwing` and fly it with `--plane xwing`. Its
figures are published T-65B figures or game estimates, with the sources in `planes/xwing.md`.

| | XF-77 Starling |
|---|---|
| Year | 1977 |
| Top speed | 652 mph (1,050 km/h) |
| Climb | 40,000 ft/min (est.) |
| Stall | 85 mph (est.) |
| Full circle | 8 s (est.) |
| Endurance | 4 h (est.) |
| Ceiling | 65,000 ft (the game's ceiling) |
| Engines | four engines, as two wing-pair nodes (one a side), inspired by the T-65B's four Incom 4L4s |
| Guns | four **L-7 laser cannons**, one at each S-foil tip: 20 mm-equivalent laser bolts, 1,000 rounds a minute and 200 rounds a cannon (800 in all) |
| Bombs | none (its two proton torpedo launchers aren't modelled) |
| Hit points | engine 60, each wing 60, fuselage 100, tail 50 (deflector shields) |
| Size | 1.25 |

- **A jet in the game's rules:** constant thrust, no propeller, the 65,000 ft ceiling, and its own
  dark round-dial **Starling panel** (`starling_panel.md`) with a round radar. Losing one
  wing-pair engine node loses that pair and half the thrust.
- **The model,** at 1.3 ft per u: 29.7 u across (11.76 m), 33.8 u long (13.4 m), 6.1 u high
  (2.4 m). Off-white and light grey with red stripes, a dark canopy at mid-body with the
  blue-and-white astromech dome behind it, four S-foils open in an X, four engine pods with a red glow
  and four wingtip cannons; no national insignia or spinner. Original block art, on two sprite
  cells (`model_cells` 2), as the F-22A's.
- **No fits or upgrades**, and **no points** are earned or banked in it (kills still count); it is
  session-only and never flies as an enemy. Its cannons use the game's 20 mm calibre for their
  damage and hit sound, fire red laser bolts (9 u, three pixels wide, a pale core), and sound as
  the game's one laser, `xwing-laser` (the internal spec id; its in-game name is the L-7:
  `planes/xwing.md`, `sound_guns.md`).
