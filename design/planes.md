# Real planes, nations and eras

Every plane in the game is a real aircraft, with its real stats kept in their real proportions.
Written from the owner's answers of 2026-11-26 (five question rounds). It replaces the single
invented fighter in `flight.md` with a roster.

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
| Model scale | **1.3 ft (0.39 m) per u** for the planes' models, exactly for new and redone ones | every model the right size next to the others: the P-26A's real 27 ft 11.5 in span is 21.5 u (the old models are within 2% of it: today's P-26A is 22 u; measured 2026-12-01, the plane pipeline #177) |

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
- **No national markings.** Each nation's planes have their own colour schemes, so friend and foe
  read apart.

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
| Stall | 79 mph without flaps, 70 with (est., from its landing speeds [2]) | 62 mph (est.) | 65 mph (est.) | 75 mph (est.) |
| Full circle (real) | 16 s (est.) | 13 s (est., biplane) | 30 s (est.) | 34 s (est.) |
| Endurance | 1.8 h (360 mi) [2] | 2.0 h (est.) | 6.4 h (1,240 mi) [6] | 3 h (est.) |
| Engines | 1 | 1 | 2 | 2 |
| Guns | 2 × .30 cal, synchronised (owner, 2026-11-27; the .50 is an upgrade) | 2 × 7.92 mm MG 17, synchronised, 500 rounds each [3] | 3 × .30 cal: nose, dorsal, ventral [5][6] | 3 × 7.92 mm MG 15: nose, dorsal, ventral [7] |
| Rate and ammo | ~1,000 rounds/min each, 500 rounds each (est.) | ~1,000 rounds/min each (est.) | ~1,000 rounds/min each (est.); 500 rounds each (est.) | ~1,000 rounds/min each (est.); 750 rounds each (ten 75-round drums, est.) |
| Bombs | 2 × 100 lb (200 lb max [2]) | 6 × 10 kg [3] | 4 × 500 lb (2,260 lb max [5]) | 6 × 250 kg (1,500 kg max [7]) |
| Crew | pilot | pilot | pilot, 3 gunners (the B-10B's crew of 4) | pilot, 3 gunners |
| Colours | olive drab, chrome yellow wings and tail | light grey | true blue fuselage, chrome yellow wings | dark green and brown splinter, pale blue underneath |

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
| Climb | 1,900 ft/min (est. from 10,000 ft in 5.8 min [15]) | 2,086 ft/min [16][17] | 3,400 ft/min (est.) [21] | 2,200 ft/min [20] |
| Stall | 55 mph (est.) | 60 mph (est.) | 74 mph (est.) | 75 mph (est.) |
| Full circle (real) | 12 s (est., biplane) | 13 s (est., biplane) | 16 s (est.) | 18 s (est.) |
| Endurance | 3.5 h (570 mi) [14] | 2.3 h (350 mi) [16] | 2.3 h (est.) | 1.5 h (est.) |
| Guns | 2 × .30 cal, 600 rounds each [14] | 2 × 7.92 mm MG 17, 500 each [16][17] | 1 × .50 (200, est.) + 1 × .30 (500, est.) [18] | 2 × 7.92 mm MG 17, 500 each (est.) [19][22] |
| Bombs | 2 × 116 lb (244 lb [14]) | none (its 10 kg magazine was dropped from the 65E [16]) | none [18] | none |
| Colours | olive drab, chrome yellow wings and tail | grey-green | bare metal, yellow wings and tail | dark grey-green over pale blue |

Their game values:

| | P-12E | Ar 65E | P-36A | Bf 109B |
|---|---|---|---|---|
| Top speed (u/s) | 121 | 119 | 201 | 187 |
| Best climb (u/s) | 12.1 | 13.3 | 21.6 | 14.0 |
| Stall (u/s) | 35 | 38 | 47 | 48 |
| Turn rate at best turn speed | 133°/s | 123°/s | 100°/s | 89°/s |
| Tank at full throttle | 933 s | 613 s | 613 s | 400 s |

### Their game values (from the scale)

| | P-26A | He 51B | B-10B | He 111B-2 |
|---|---|---|---|---|
| Top speed (u/s) | 150 | 131 | 137 | 147 |
| Best climb (u/s) | 15.0 | 14.9 | 8.8 | 6.4 |
| Stall (u/s) | 51 (45 with flaps) | 40 | 42 | 48 |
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
| Colours | silver, red, white and blue bands round the fuselage | the same | the same |

Their game values (from the scale):

| | Fury I | Gauntlet II | Gladiator I |
|---|---|---|---|
| Top speed (u/s) | 133 | 147 | 162 |
| Best climb (u/s) | 14.4 | 14.6 | 14.6 |
| Stall (u/s) | 38 | 35 | 34 |
| Turn rate at best turn speed | 123°/s | 123°/s | 123°/s |
| Tank at full throttle | 453 s | 613 s | 533 s |

- **Hit size 1.0 and fighter HP** for all three (engine 40, each wing 40, fuselage 60, tail 30), and
  the game's red spinner.
- **The paint**, picked from pictures (owner, 2026-12-04, row c2 of
  `out/agents/plane/paint-<id>.png`): silver with red, white and blue bands round the rear fuselage
  (three, red in front, **1.2 u each**, owner 2026-12-04; first 0.8 u). **On the fuselage only** (owner, 2026-12-04, for all seven UK
  planes): the stripes first put along the top wing are gone. No national markings.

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
| Colours | Dark Earth and Dark Green over Sky, red, white and blue bands round the fuselage | the same |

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
- **Hit size 1.0 and fighter HP**, the red spinner, as the biplanes.
- **The Hurricane is the widest fighter** (30.8 u, its real 40 ft): its sprites take a double cell,
  as the F-22's do.
- **The paint**, picked from pictures (owner, 2026-12-04): the **true 1940 camouflage**, Dark Earth
  {116, 95, 70} and Dark Green {72, 72, 55} (BS 381C 641, one green for both) as built, not
  lightened; **Sky** {187, 201, 165} underneath (BS 381C 210, from June 1940 [62]); and the UK's
  **red, white and blue bands round the rear fuselage**, three like the biplanes' (1.2 u each), **on the
  fuselage only** (owner, 2026-12-04: the chordwise bands first put across the wings are gone). No
  national markings; the red spinner stays.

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

### The UK's fighters of 1940-42 (#246)

The owner approved them on 2026-12-04; each plane's research, sources and decisions are in
`design/planes/<id>.md`. They become the UK line's steps 6 to 8 on the hangar's 1940-42 page when
the main session puts them in the line (`kUkLine`).

| | Bristol Beaufighter IF (`beaufighter1`) | Hawker Hurricane IIc (`hurricane2c`) | Supermarine Spitfire Vb (`spitfire5b`) |
|---|---|---|---|
| Nation, line step | UK, 6 (a twin you fly) | UK, 7 | UK, 8 |
| In service | 1940 (the first deliveries in July and August 1940 [63][65]), flown as the day fighter without radar, as No. 252 Squadron flew it | 1941 (its data sheet of August 1941 [70]) | 1941 (A&AEE tried W3134 in June 1941 [76][77]) |
| Top speed | 323 mph at 15,000 ft [65][66] | 327 mph at 20,000 ft (RAE [71]) | 371 mph at 20,100 ft [76] |
| Climb | 1,850 ft/min [66] | 2,490 ft/min (RAE, at sea level [71]) | 3,250 ft/min at 15,200 ft [76] |
| Stall | 78 mph, with its flaps (est., the TF X's 80 mph [67] at the IF's weight) | 71 mph, with its flaps (est., the pilot's notes' 80 mph clean [72] less the game's 11%) | 65 mph, with its flaps (est., the pilot's notes' 64 mph [48] at the Vb's weight) |
| Full circle (real) | 24 s (est.) | 18 s (est.) | 17 s (est.) |
| Endurance | 6.4 h (est., 1,170 mi at 182 mph [64]) | 2.2 h (est., 460 mi at 212 mph [70]) | 1.5 h (est., the Mk I's fuel and range [79]) |
| Engines | 2 | 1 | 1 |
| Guns | 4 × 20 mm Hispano in the nose, 60-round drums [63][65], about 650 rounds/min (est. [68]); 6 × Browning .303 in the wings, four starboard and two port [63][64], 1,150 rounds/min [49], 1,000 rounds each (est.); no rear gun | 4 × 20 mm Hispano Mk II in the wings, 90 rounds each [70], 650 rounds/min (est. [68]) | 2 × 20 mm Hispano, 60-round drums, 650 rounds/min (est.), and 4 × Browning .303, 350 rounds each [79][81], 1,150 rounds/min [49] |
| Bombs | none (an upgrade) | none (an upgrade) | none (an upgrade) |
| Flaps | from the factory [63] | from the factory | from the factory |
| Colours | Dark Earth and Dark Green over Sky [69], red, white and blue bands round the fuselage | Ocean Grey and Dark Green over Medium Sea Grey (the Day Fighter Scheme from August 1941 [73][80]), the bands | the same, the bands (no Sky band) |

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
  fighter's HP. The game's red spinners on all three (C8).
- **The models,** at exactly 1.3 ft per u: the Beaufighter 44.5 × 31.8 u and the IIc 30.8 × 24.5 u,
  each two sprite cells wide; the Vb 28.3 × 23.0 u. The IIc is built on the Hurricane I's model and
  the Vb on the Spitfire I's.
- **The paint**, picked from pictures (owner, 2026-12-05, row a of
  `out/agents/plane/paint-<id>.png`): the Beaufighter in the 1940 camouflage of the Hurricane I and
  Spitfire I (owner, Z1), Dark Earth {116, 95, 70} and Dark Green {72, 72, 55} over Sky {187, 201,
  165}; the IIc and Vb in the 1941 Day Fighter Scheme, Ocean Grey and Dark Green over Medium Sea Grey
  {142, 155, 156} (BS 381C 637 [75]), with **one Ocean Grey for both, {97, 106, 110}** (the Vb
  research's bluer screen match; not a BS 381C colour; the IIc research's {109, 113, 105} [74] read too
  close to the German grey-greens); each with the UK's **red, white and blue bands** round the rear
  fuselage (1.2 u each, from y -4.0, -2.6 and -2.8). No national markings.
- **The Beaufighter's nose** is the Mk IF's round cap, its tip about level with the cowlings' fronts
  (y 14.2): the traced plan's nose, out past the spinners, was the TF X's radome (`beaufighter1.md`,
  The nose, 2026-12-05).
- **The Spitfire I's wing lowered** (owner, C7): its reference drawing put the wing 0.6 u too high
  (the root fillet's line taken for the wing's top); NACA's front view [78] puts it 0.6 u lower across
  the whole span, its root's underside at the fuselage's bottom. The Spitfire I's model has it now
  (`spitfire1.md`, The wing lowered); its hit zones and damage diagram, both from above, are
  unchanged. It keeps its `20 MM CANNON (MK IB)` upgrade (V2).
- **Still to come (the main session's):** the IIc's guns upgrade, `2 x 40 MM CANNON (IID)`, needs a
  40 mm calibre (its fit in `hurricane2c.md`); one engine out halving the Beaufighter's power, and
  its two engine needles; the three in the UK's line.

### Damage (`flight.md`, Damage, per plane)

- **Fighters:** engine 40, each wing 40, fuselage 60, tail 30 HP (enemies'
  engines 25). The pilot has 3 wounds of 5 damage each.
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
| Rifle calibre (.30 cal, 7.62, 7.7, 7.92 mm) | 1 | 360 u/s + the plane's | 0.8 s |
| Heavy machine gun (.50 cal, 12.7 mm) | 2.5 | 380 u/s + the plane's | 0.9 s |
| 20 mm cannon | 8 | 340 u/s + the plane's | 0.8 s |

- **Round speed and range stay game values,** because real muzzle velocities would make rounds
  almost instant.
- **Each gun keeps its real rate and ammo.**
- **Tracers:** every 3rd round per gun is a tracer.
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
- **Machine-gun hits:** by calibre (Guns by calibre). The .303 is rifle calibre: 1.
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

## Height: 30,000 ft for every plane

- **Ceiling 30,000 ft** for every plane (the owner chose one fixed ceiling). That's 600 u at
  50 ft per u. The one exception is the secret F-22, which goes to 65,000 ft (owner, 2026-11-30).
  Above 30,000 ft the ground goes on shrinking, to a tenth at 65,000 ft (`look.zoom_at_top`).
  Planes below it stay at the smallest size, a quarter. The ground up there is made from every
  other pixel, a few tiles at a time as you near 30,000 ft.
- **The sky is tall to climb** (owner, 2026-11-27: "too quick to climb to that altitude"): a third
  of every climb and dive becomes height (`flight.height_share`). The P-26A and He 51 take about
  2 minutes from the deck to the top, the bombers 3.5 to 4.5. A full-speed pull-up gains about
  2,000 ft, and a full dive from the top takes about 12 s. Speeds, turning, aim bands and the
  altimeter are unchanged; bombs leave with the plane's real up or down speed, and guns still fire
  where the nose points.
- **Depth** (owner, 2026-11-27): everything in the air is sized by how far below or above your
  plane it is, like perspective. Your height is full size; below you things shrink, down to the
  ground's size; above you they grow, up to **1.5×** at a full ceiling above.
  - **From 30,000 ft the ground is drawn a quarter size** (`look.zoom_at_ceiling`), so you see
    much more of the map.
  - **Planes shrink and grow in crisp steps** of an eighth (a quarter to 1.5×), each baked as
    pixel art. The zoomed ground is drawn smooth, the one exception to pixel-perfect.
  - **Speed is the same at every height** (owner): the slower-looking ground up high is
    perspective.
- **The shadow gap** grows with height to **100 px** by about 17,000 ft and then holds (owner,
  2026-11-27: it was about 130 px at 30,000 ft, with the plane riding high up the screen). The
  plane now stays near the middle, at most 30 px above it; the world is scaled about a point below
  the plane to keep the gap (`core/camera.hpp`, `framing_of`).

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
63. [Wikipedia: Bristol Beaufighter](https://en.wikipedia.org/wiki/Bristol_Beaufighter)
64. [HistoryOfWar: Bristol Beaufighter, variants and stats](https://www.historyofwar.org/articles/weapons_beaufighter_variants.html)
65. [Aviation of World War II: Bristol Beaufighter Mk IF](https://airpages.ru/eng/uk/boif.shtml)
66. [Pilotfriend: Bristol Beaufighter](https://pilotfriend.com/photo_albums/timeline/ww2/Bristol%20Beaufighter.htm) (the Mk IF figures)
67. [211 Squadron: Bristol Beaufighter](http://www.211squadron.org/bristol_beaufighter.html) (the TF X's stalling speeds and weights)
68. [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404) (the 60-round drum; 600-750 rounds/min)
69. IWM photographs of No. 252 Squadron's Mk IFs on Wikimedia Commons: [CH 2736](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Beaufighter._CH2736.jpg), [CH 2739](https://commons.wikimedia.org/wiki/File:Aircraft_of_the_Royal_Air_Force_1939-1945-_Bristol_Beaufighter._CH2739.jpg)
70. [Air Ministry data sheet, Hurricane IIC, Merlin XX (6.8.41), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/hurricane/Hurricane-IIC-ADS.jpg)
71. [RAE chart, Hurricane IIc at 7,560 lb, speed and climb against height (4.12.41)](http://www.wwiiaircraftperformance.org/hurricane/hurricane-IIc-raechart-level.jpg)
72. [Pilot's Notes, Hurricane IIA, IIB, IIC, IID and IV (AP 1564B), via Aviation of WWII](https://airpages.ru/eng/uk/hur_08.shtml) (the stalling speeds)
73. [Air of Authority: RAF camouflage and markings (AP 2656)](https://www.rafweb.org/Squadrons/Sqn%20Markings/sqn_codes2.htm) (the day fighters' Dark Green and Ocean Grey over Medium Sea Grey)
74. [Scalemates: Humbrol 106 Ocean Grey](https://www.scalemates.com/colors/humbrol--652/106-ocean-grey-enamel-matt--88) (a paint maker's match)
75. [W3Schools: British Standard (BS 381C) colours](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
76. [A&AEE: Spitfire Mk VB W.3134, brief performance trials, 18 June 1941 (archived)](https://web.archive.org/web/2021/http://www.spitfireperformance.com/w3134.html)
77. [Air Ministry: Aircraft Types, Spitfire V, Merlin 45, July 1941, via WWII Aircraft Performance](https://web.archive.org/web/2021id_/http://www.wwiiaircraftperformance.org/Spitfire_V_Merlin_45_July1941)
78. [NACA WR L-334: Measurements of the flying qualities of a Supermarine Spitfire VA airplane (1942)](https://ntrs.nasa.gov/citations/19930092582) (its three-view with the front view, and photographs)
79. [Wikipedia: Supermarine Spitfire variants: specifications, performance and armament](https://en.wikipedia.org/wiki/Supermarine_Spitfire_variants:_specifications,_performance_and_armament)
80. [Dinger's Aviation Pages: Spitfire markings and camouflage](https://www.dingeraviation.net/spitfire/spitmark.htm)
81. [HistoryOfWar: Supermarine Spitfire, the gun wings](https://www.historyofwar.org/articles/weapons_spitfire_wings.html)

## The secret plane: F-22A Raptor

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
