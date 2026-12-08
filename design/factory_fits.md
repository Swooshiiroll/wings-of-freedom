# Factory fits and fit insights (#262)

**Approved by the owner on 2026-12-06 and built** (`src/core/fit_text.cpp`, generated from section 3
by `tools/fit-text/gen.pl`). Section 2 describes the game as it was before the owner's decisions
(section 4), which are now in the game.

`wof-plane`, 2026-12-06. Two jobs for the fitting screen (`design/hangar_parts.md`, `src/core/fitting.cpp`):

1. **Step 0's real name** for every part that has a factory part, in place of today's `AS BUILT` /
   `STANDARD`. Each name is at most 21 characters, upper case, in the style of the upgrade labels in
   `src/core/upgrades.cpp`. A part with nothing in it still says `NONE`.
2. **An insight for every fit** on each ladder: the sentence or two the details box shows when a fit is
   highlighted ("what it fixed or bettered on the fit before", with no label in front). Each one is
   at most about 140 characters, upper case.

Each name matches the game's factory fit in `src/core/planes.cpp`: the guns' count and calibre (pairs
counted as two guns, as the hangar counts them), the rounds per gun, and the factory bomb load. Where
the game and history differ, the game wins and the difference is noted.

**Source tags.** `doc [n]` is source n of `design/planes/<id>.md`, for example `fury1 [A]` or `p40e [6]`.
`planes [n]` is source n of `design/planes.md`. `[W1]`-`[W29]` are new sources found for this task,
listed under Sources at the end. Game files: `[G-planes]` is `src/core/planes.cpp`, `[G-upg]` is
`src/core/upgrades.cpp`. Design docs: `[AT]` is `design/aircraft_tree.md`, `[HP]` is
`design/hangar_parts.md`, `[DM]` is `design/damage.md`. Other marks: **est.** means estimated, and
**conv.** means converted between units (no new figure).

---

## 1. Factory names (step 0)

Conventions, as the owner decided them (2026-12-06):
- **Commas in thousands** (`1,030 HP`, `1,000 + 60 ROUNDS`). The upgrade labels change to match
  (section 5).
- **Every engine in HP**, Germany's included. Where a source gives hp for the rating used, that
  figure is shown. Where only PS is known, it is converted (1 PS = 0.986 hp), rounded to the nearest
  5, and tagged conv. Fuel is in litres for Germany, in Imperial gallons for the UK and in US gallons
  for the US, each as its own upgrade labels have it.
- **`TANK` for a plane documented with one tank** (P-12E, P-26A, He 51B, the three Bf 109s);
  `TANKS` otherwise.
- **Mixed ammunition** lists the rounds per gun in the same order as the guns name.

### US

| Plane | Engine | Guns | Fuel | Bombs | Ammunition |
|---|---|---|---|---|---|
| P-12E | `500 HP WASP` [W1][W5] | `2 x .30 BROWNING` [W2][G-planes] | `55 GAL TANK` [W1][W3] | `2 x 122 LB BOMBS` [W2][W5] (owner, 2026-12-06) | `600 ROUNDS A GUN` [W2] |
| P-26A | `600 HP WASP` [W6][W7] | `2 x .30 BROWNING` [W6][G-planes] | `52 GAL TANK` [W7] (weak) | `2 x 100 LB BOMBS` [W6][G-planes] | `500 ROUNDS A GUN` [W7] (est.) |
| P-36A | `1,050 HP TWIN WASP` [W9][W10] | `1 x .30 + 1 x .50` [W9][G-planes] | `105 GAL TANKS` [W11] | NONE [G-planes] | `500 + 200 ROUNDS` [W12] |
| P-40B | `1,040 HP ALLISON` p40b [4][8] | `2 x .50 + 4 x .30` p40b [1][2] | `156 GAL TANKS` p40b [1] (conv.) | NONE | `380 + 500 ROUNDS` p40b [1][2] |
| P-40E | `1,150 HP ALLISON` p40e [5][6] | `6 x .50 BROWNING` p40e [6][16] (owner, 2026-12-06; today the factory row `6 x .50 WING GUNS`) | `120 GAL TANKS` p40e [1][5] | NONE | `235 ROUNDS A GUN` p40e [6] |
| F4F-4 | `1,200 HP TWIN WASP` f4f4 [1] | `6 x .50 BROWNING` f4f4 [1][7] | `144 GAL TANKS` f4f4 [1] | NONE | `240 ROUNDS A GUN` f4f4 [1][2] |
| P-38F | `2 x 1,325 HP ALLISON` p38f [1][5] | `1 x 20 MM + 4 x .50` p38f [2][14] | `300 GAL TANKS` p38f [8] | NONE | `150 + 500 ROUNDS` p38f [14] |

Factory rows that already show their own name: the armour of the P-40E, F4F-4 and P-38F (`ARMOUR,
SEALED TANKS`), and the flaps of the P-36A and every plane from the P-40B on. Each stays as it is
(factory row, unchanged). The P-40E's guns are a factory row too, but the owner wants them to read
`6 x .50 BROWNING` (section 5).

### Germany

| Plane | Engine | Guns | Fuel | Bombs | Ammunition |
|---|---|---|---|---|---|
| Ar 65E | `750 HP BMW VI 7.3Z` [W13][W14] | `2 x MG 17` [W13] | `218 L TANKS` [W13] | NONE [W13][G-planes] | `500 ROUNDS A GUN` [W13] |
| He 51B | `750 HP BMW VI 7.3Z` [W15][W16] | `2 x MG 17` [W15] | `210 L TANK` [W17][W18] | NONE [W15][W16] (owner, 2026-12-06) | `500 ROUNDS A GUN` [W15] |
| Bf 109B | `670 HP JUMO 210D` [W23] (conv.) | `2 x MG 17` [W21][G-planes] | `235 L TANK` [W23] | NONE | `500 ROUNDS A GUN` [W22] (est.) |
| Bf 109E-3 | `1,085 HP DB 601A` bf109e3 [5] (conv.) | `2 x MG 17 + 2 x MG FF` bf109e3 [3] | `400 L TANK` bf109e3 [3] | NONE | `1,000 + 60 ROUNDS` bf109e3 [3] |
| Bf 110C | `2 x 1,085 HP DB 601A` bf109e3 [5] (conv.) | `4 x MG 17 + 2 x MG FF` bf110c [1][3] | `1,272 L TANKS` bf110c [1][2] | NONE | `1,000 + 180 ROUNDS` bf110c [1][2][3] |
| Bf 109F-4 | `1,185 HP DB 601E` bf109f4 [1][3] (conv.) | `MG 151/20 + 2 x MG 17` bf109f4 [1][2] | `400 L TANK` bf109f4 [1] | NONE | `200 + 500 ROUNDS` bf109f4 [1][2] |
| Fw 190A-3 | `1,560 HP BMW 801D-2` fw190a3 [4][5] | `2 x MG 17 + 4 x 20 MM` fw190a3 [4][14] | `524 L TANKS` fw190a3 [3] | NONE | `900 + 250 + 60 ROUNDS` fw190a3 [14] |
| Ju 87D | `1,380 HP JUMO 211J` ju87d [2] (conv.) | `2 x MG 17` ju87d [1][3] | `800 L TANKS` ju87d [1] | `1 x 500 KG BOMB` [G-planes] (ju87d, Bombs) | `1,000 ROUNDS A GUN` ju87d [6] (est.) |

Factory rows that already show their own name: the flaps of the Bf 109B and every plane from the
Bf 109E-3 on (factory row, unchanged).

### UK

| Plane | Engine | Guns | Fuel | Bombs | Ammunition |
|---|---|---|---|---|---|
| Fury I | `525 HP KESTREL IIS` fury1 [A][B][C] | `2 x VICKERS .303` fury1 [B][C] | `50 GAL TANKS` [W24][W25] (est.) | NONE | `600 ROUNDS A GUN` fury1 [B][C] |
| Gauntlet II | `640 HP MERCURY VI S2` gauntlet2 [2][3] | `2 x VICKERS .303` gauntlet2 [5][7] | `81 GAL TANKS` gauntlet2 [8] | NONE | `600 ROUNDS A GUN` gauntlet2 [5][7] |
| Gladiator I | `840 HP MERCURY IX` gladiator1 [6][7] | `2 VICKERS + 2 LEWIS` gladiator1 [1][2][3] | `84 GAL TANKS` [W27] | NONE | `600 + 97 ROUNDS` gladiator1 [2][3][10] |
| Hurricane I | `1,030 HP MERLIN III` hurricane1 [1] | `8 x BROWNING .303` hurricane1 [1][3] | `97 GAL TANKS` hurricane1 [3] | NONE | `334 ROUNDS A GUN` hurricane1 [1] |
| Spitfire I | `1,030 HP MERLIN III` spitfire1 [1][3] | `8 x BROWNING .303` spitfire1 [1] | `85 GAL TANKS` spitfire1 [4] | NONE | `300 ROUNDS A GUN` planes [45] |
| Beaufighter I | `2 x 1,500 HP HERCULES` beaufighter1 [3][4] | `4 x 20 MM + 6 x .303` beaufighter1 [1][3] | `550 GAL TANKS` [W28] | NONE | `60 + 1,000 ROUNDS` beaufighter1 [8][11] (Brownings est.) |
| Hurricane IIc | `1,260 HP MERLIN XX` hurricane2c [1] | `4 x 20 MM HISPANO` hurricane2c [1][4] | `97 GAL TANKS` hurricane2c [1] | NONE | `90 ROUNDS A GUN` hurricane2c [1] |
| Spitfire Vb | `1,210 HP MERLIN 45` spitfire5b [4][5] | `2 x 20 MM + 4 x .303` spitfire5b [1][2] | `85 GAL TANKS` spitfire5b [6] | NONE | `60 + 350 ROUNDS` spitfire5b [1][2] |

Factory rows that already show their own name: the flaps of the Gladiator I and every plane after it
(factory row, unchanged).

### The fighters of 1943-45 (#247)

Added with their fits (2026-12-07). The engine, guns, fuel and bombs are step 0 of each ladder
(`design/ladders/<id>.md`, owner-approved), so they follow the owner's later rule: no horsepower and
no variant in a name. The ammunition is the game's rounds a gun (`src/core/planes.cpp`), in the
order the guns name them. Every one came with flaps from the factory; none has armour from it in
the game (section 3).

| Plane | Engine | Guns | Fuel | Bombs | Ammunition |
|---|---|---|---|---|---|
| P-47D | `R-2800-63` | `8 x .50 BROWNING` | `305 GAL TANKS` | NONE | `267 ROUNDS A GUN` |
| F6F-3 | `R-2800-10` | `6 x .50 BROWNING` | `250 GAL TANKS` | NONE | `400 ROUNDS A GUN` |
| P-51B | `V-1650-3` | `4 x .50 BROWNING` | `184 GAL TANKS` | NONE | `350 + 280 ROUNDS` |
| F4U-1D | `R-2800-8W` | `6 x .50 BROWNING` | `237 GAL TANK` | NONE | `400 ROUNDS A GUN` |
| P-51D | `V-1650-7` | `6 x .50 BROWNING` | `269 GAL TANKS` | NONE | `400 + 270 ROUNDS` |
| Bf 109G-6 | `DB 605A-1` | `MG 151 + 2 x MG 131` | `400 L TANK` | NONE | `200 + 300 ROUNDS` |
| Fw 190A-8 | `BMW 801D-2, 1.65 ATA` | `2 x 13 MM + 4 x 20 MM` | `640 L TANKS` | NONE | `475 + 250 + 140 RDS` |
| Fw 190F-8 | `BMW 801D-2, 1.65 ATA` | `2 x 13 MM + 2 x 20 MM` | `639 L TANKS` | `1 x 500 KG BOMB` | `475 + 250 ROUNDS` |
| Fw 190D-9 | `JUMO 213A` | `2 x 13 MM + 2 x 20 MM` | `525 L TANKS` | NONE | `475 + 250 ROUNDS` |
| Typhoon Ib | `SABRE II` | `4 x 20 MM HISPANO` | `154 GAL TANKS` | `2 x 500 LB BOMBS` | `140 ROUNDS A GUN` |
| Spitfire IX | `MERLIN 61` | `2 x 20 MM + 4 x .303` | `85 GAL TANKS` | NONE | `120 + 350 ROUNDS` |
| Mosquito FB.VI | `2 x MERLIN 25` | `4 x 20 MM + 4 x .303` | `452 GAL TANKS` | `2 x 500 LB BOMBS` | `150 + 500 ROUNDS` |
| Tempest V | `SABRE IIA` | `4 x 20 MM HISPANO` | `132 GAL TANKS` | NONE | `150 + 140 ROUNDS` |

---

## 2. Notes per plane

### US

**P-12E**
- Engine: Pratt & Whitney R-1340-17 Wasp, 500 hp ("500 horsepower at 7,000 feet" [W1]; NMUSAF 500 hp
  [W5]; Wikipedia's box 500 hp [W2]). HistoryOfWar and Baugher give 525 hp, Baugher for the P-12D's
  R-1340-17 [W3]. Picked 500 (the museum and the magazine). The full name `500 HP R-1340-17 WASP` is
  exactly 21 characters and fits too; I used the short form, which reads like `525 HP KESTREL IIS`.
- Fuel: "Internal fuel capacity was fifty-five gallons", plus "another fifty-five gallons in an external
  belly tank" [W1]; Baugher: "a 55-gallon auxiliary fuel tank could be fitted between the
  undercarriage legs" [W3]; Armed Conflicts 55-110 US gal [W4] (from a search summary). That belly
  tank was a real P-12 fit, so the `BELLY TANK` upgrade becomes a real fit (owner, 2026-12-06). Its
  flag in `upgrade_info` is still `false` (code to change, section 5).
- Bombs: **2 x 122 lb as built** (owner, 2026-12-06): "244 lb of bombs carried externally" [W2]; the
  NMUSAF gives the same 244 lb [W5]. The game still carries 2 x 116 lb (`bomb_lb` 116 in `planes.cpp`,
  and 116 in `fit_bombs`), which is code to change. Neither source names the bomb, so the 122 lb
  each is the 244 lb total halved. The BOMBS upgrade follows it: `4 x 116 LB BOMBS` becomes
  `4 x 122 LB BOMBS`, still a field mod, 488 lb. That is within the "up to 700 lb" Baugher gives
  the P-12 series [W3].
- Guns: 2 x .30 Browning, 600 rounds a gun [W2].
- Shortened: none.

**P-26A**
- Engine: R-1340-27 Wasp, 600 hp [W6][W7]; Baugher 500 hp at 7,500 ft (its rated power) [W8]. Picked
  600.
- Fuel: **weak.** All-Aero gives the P-26A "Fuel: 52-107 USG", with a main belly tank and two
  removable 26 gal tanks in the wing roots [W7]. No museum or manual figure was found (the NASM page
  refuses automated reading). I took the main tank, 52 gal, as the factory fit, since the game's 1.8 h
  endurance fits it better than 107 gal. The alternative is `107 GAL TANKS`.
- Ammunition: 500 a gun (est.). The only figure is for the XP-936 prototype, "500 rounds each" for the
  .30s [W7]; planes.md already marks it est.
- Bombs: 2 x 100 lb GP, or 5 x 31 lb [W6].
- Shortened: none.

**P-36A**
- Engine: R-1830-17 Twin Wasp, 1,050 hp [W9][W10]; MNVDET gives 1,050 take-off and 900 normal [W11].
  HistoryOfWar's text names an "R-1820-12 or 13", which contradicts its own spec box [W10].
- Fuel: 105 gal in the wing tanks and a 58 gal fuselage tank, 163 gal in all (MNVDET's table [W11]). A
  forum post (seen only in a search) calls the third tank an overload tank. Others give 320 L internal
  plus a 182 L optional fuselage tank [W12], and 140 gal (AeroCorner). Picked 105 gal. The 58 gal
  fuselage tank makes the `AUXILIARY TANK` upgrade a real fit (owner, 2026-12-06). Its flag in
  `upgrade_info` is still `false` (code to change, section 5).
- Ammunition: .30 500 rounds, .50 200 [W12]. This matches the game's estimates. The name puts the .30
  first, as the guns name does.
- Shortened: `1 x .30 + 1 x .50 BROWNING` (26) to `1 x .30 + 1 x .50`. `1,050 HP R-1830-17 TWIN WASP`
  (28) to `1,050 HP TWIN WASP`.

**P-40B**
- Engine: V-1710-33, 1,040 hp for take-off p40b [4][8][11]; 1,090 hp at 15,000 ft [6][8]. The
  alternative full name is `1,040 HP V-1710-33` (18).
- Fuel: 130 Imp gal in three tanks (the Tomahawk I pilot's notes [1]), which is 156 US gal (conv.).
  The notes also say 132.6 gal; the P-40C had 134 US gal [3]. US gallons keep it in line with the US
  upgrade labels (`52 GAL DROP TANK (P-40C)`).
- Ammunition: 380 a cowl .50 and 500 a wing .30 [1][2]. airpages gives 235 and 500/480 [8].
- Shortened: `2 x .50 + 4 x .30 BROWNING` (26) to `2 x .50 + 4 x .30`. `1,040 HP ALLISON V-1710-33` (26)
  to `1,040 HP ALLISON`.

**P-40E**
- Guns: a factory row (`factory_fit`, E3), which shows its `upgrade_info` label `6 x .50 WING GUNS`
  today. The owner chose the real name, `6 x .50 BROWNING` (AN/M2 [16], six in the wings [6]),
  2026-12-06. The label in `upgrade_info` changes to it (section 5).
- Fuel: the owner's own example, 120 gal, the normal load [1][5]. The tanks hold 32 + 51 + 62.5 = 146
  gal full ([5]; 146 normal in [6]).
- Engine: V-1710-39, 1,150 hp for take-off and military [5][6]. Wikipedia gives 1,240 hp [12].
- Armour and flaps: factory rows, unchanged.
- Shortened: `1,150 HP ALLISON V-1710-39` (26) to `1,150 HP ALLISON`.

**F4F-4**
- Engine: R-1830-86 Twin Wasp, 1,200 hp for take-off [1]. `TWIN WASP` matches the upgrade label's
  `1,350 HP CYCLONE (FM-2)`.
- Fuel: 144 gal, self-sealing, 117 main and 27 under the seat [1].
- Ammunition: 240 a gun [1][2][7] (the BuAer sheet's label says 1,400 in all [1]).
- Armour and flaps: factory rows, unchanged.
- Shortened: `1,200 HP R-1830-86 TWIN WASP` (28) to `1,200 HP TWIN WASP`.

**P-38F**
- Engines: two V-1710-49/-53, 1,325 hp each for take-off [1][5]; 1,225 hp [6]; Lockheed's military
  rating 1,150 bhp [10][12]. Picked 1,325.
- Fuel: 300 US gal internal (Eglin [8]); 306 gal for the early models [6].
- Ammunition: cannon 150, each .50 500 [2][8][14].
- Armour and flaps: factory rows, unchanged.
- Shortened: `2 x 1,325 HP ALLISON V-1710` (27) to `2 x 1,325 HP ALLISON`. `1 x 20 MM HISPANO + 4 x .50`
  (28) to `1 x 20 MM + 4 x .50`.

### Germany

**Ar 65E**
- Engine: BMW VI 7.3Z, "750 hp for take-off, 500 hp continuous" [W13]; 750 hp [W14]. Shown as the
  sources' 750 hp.
- Fuel: 218 L [W13]. How many tanks: not found.
- Guns: 2 x MG 17, 500 rounds a gun [W13]. No bombs: the 65E lost the 65D's magazine of six 10 kg
  bombs [W13][W14].
- Shortened: none.

**He 51B**
- Engine: BMW VI 7.3Z, 750 hp [W15][W16].
- Fuel: 210 L in a tank under the cockpit, pumped up to a small gravity tank over the engine [W17] (a
  search summary of fliegerweb). The German Wikipedia's table gives 210 L, plus a 170 L extra tank, but
  that table is headed He 51 C [W18].
- **Bombs: `NONE` as built** (owner, 2026-12-06). Wikipedia gives the "6 × 10 kg bombs" to the "C-1/C-2
  ground attack variants only" [W15], and HistoryOfWar gives the B-1 none [W16]. The game still
  carries 6 x 10 kg (`bomb_lb` 22.05, `bombs` 6 in `planes.cpp`; planes.md cites Wikipedia [3]), which
  is code to change. The BOMBS upgrade `4 x 50 KG BOMBS (C-1)` is unchanged. Its insight now says the B
  carried none: the C-1 "could carry small 50kg bombs" [W16], how many isn't given, and four is est.
- Ammunition: 500 a gun [W15].
- Shortened: none.

**Bf 109B**
- Engine: Jumo 210D, **670 hp (conv.)**, from the German tables' 680 PS for take-off [W23] (680 x
  0.986 = 670.5, so 670). The sources that give hp disagree with each other: 635 hp, the rating not
  stated (WRG [W20]); 661 hp, which is English Wikipedia's own conversion of its 670 PS [W19]; and 720
  hp at take-off (HistoryOfWar [W21]), more than the German 680 PS. With no hp figure the sources
  agree on, I converted the best-documented one, the German take-off rating. **Owner check:** 635,
  660 or 720 are the alternatives.
- Fuel: 235 L [W23] (the German Wikipedia's table and the Fliegerhorst Oldenburg PDF, both seen only
  through a search summary). No handbook figure was found.
- Ammunition: 500 a gun (est.). The Bf 109C's fuselage MG 17s had "500 rpg" [W22]; nothing was found
  for the B.
- Shortened: none.

**Bf 109E-3**
- Engine: DB 601A, 1,100 PS for take-off on Messerschmitt's sheet [5], **1,085 hp (conv.)**. The doc
  gives the same 1,085 hp beside it. The DB 601Aa had 1,175 PS, or 1,159 hp [14][15].
- Fuel: 400 L (88 Imp gal) [3], in one tank.
- Guns and rounds: the owner's own examples. MG 17 1,000 each, MG FF 60 each (the drum) [3].
- Shortened: none (both names are the owner's).

**Bf 110C**
- Engines: DB 601A, **1,085 hp each (conv.)**, the Bf 109E-3's figure for the same engine (1,100 PS
  on Messerschmitt's sheet, bf109e3 [5]). bf110c's own sources give hp, but they disagree:
  - 1,050 hp for take-off [1][2], though Wikipedia's variant list gives that to the C-1's DB 601B-1;
  - 1,100 hp, the rating not stated [4][6];
  - 1,150 hp [5], whose own text says 1,100.

  I kept the E-3's figure so the same engine reads the same on both planes. **Owner check:**
  `2 x 1,100 HP DB 601A` (20 characters, [4][6]) or `2 x 1,050 HP DB 601A` ([1][2]) both fit. [3]
  gives the C-4 the DB 601N, which is the upgrade here.
- Fuel: 1,272 L in four centre-section tanks [1][2]; 279 Imp gal [3].
- Ammunition: MG 17 1,000 each; MG FF 180 each, in three 60-round drums [1][2][3]. The radio operator's
  MG 15 has 750 rounds [3], but it belongs to the REAR GUNNER part, so it isn't in the name.
- Shortened: `2 x 1,085 HP DB 601A-1` (22) to `2 x 1,085 HP DB 601A`.

**Bf 109F-4**
- Engine: DB 601E as delivered in 1941, held to 1.3 ata: 1,200 PS [1][3], **1,185 hp (conv.**,
  1,183.2 rounded). No source gives hp. The full 1,350 PS (1,330 hp conv.) is the upgrade, now
  `1.42 ATA, 1,330 HP` (section 5).
- Fuel: 400 L (fuel 304 kg) [1]; the AFDU's F-2 had a self-sealing tank [8].
- Ammunition: the cannon 200, each MG 17 500 [1][2][3].
- Shortened: `1 x MG 151/20 + 2 x MG 17` (25) to `MG 151/20 + 2 x MG 17` (the "1 x" dropped).

**Fw 190A-3**
- Engine: the game flies the de-rated A-3 of mid-1942. **The RAF's measured 1,560 bhp** for take-off at
  2,450 rpm on MP499 [4][5] is shown as it is (owner, 2026-12-06). The full rating, 1,700 PS [10]
  (1,675 hp conv.), is the upgrade `FULL POWER (1.42 ATA)`, so it isn't used here.
- Fuel: 524 L in two fuselage tanks (Focke-Wulf's data sheet [3]); RLM's ranges use 525 L [6].
- Guns: six guns in four entries. Two MG 17s, two MG 151/20s in the wing roots and two MG FF outboard,
  so the hangar counts 2 x 7.9 + 4 x 20 mm.
- Ammunition: MG 17 900, MG 151/20 250, MG FF 60 (the A-2 armament manual [14]; the game's values).
  Others: 1,000 / about 200 / 60 [4]; MG FF 55 [9].
- Shortened: `2 x MG 17 + 2 x MG 151/20 + 2 x MG FF` (37) to `2 x MG 17 + 4 x 20 MM`. Alternatives that
  fit: `6 GUNS, 4 OF THEM 20 MM` (23, too long), `MG 17, MG 151, MG FF` (20, but no counts).

**Ju 87D**
- Engine: Jumo 211J-1, 1,400 PS for take-off [2], **1,380 hp (conv.**, 1,380.4). Also 1,420 PS [1].
  WRG and the geocities page give "1,300 hp" [4][5] without saying which rating. I converted airwar's
  take-off figure [2] instead, because the same source rates the upgrade's Jumo 211P (1,500 PS, 1,480
  hp conv.) on the same basis, which keeps the step between them a true 100 hp. **Owner check:**
  `1,300 HP JUMO 211J` (18) is the alternative. `JUMO 211J-1` would make the name 20 characters,
  which also fits.
- Fuel: 800 L internal (780 usable), with the D's new wing tanks [1].
- Bombs: the game's factory load is one SC 500 (1,102 lb). `1 x 500 KG BOMB` matches the upgrade label
  `1 x 1,000 KG BOMB`. Alternative: `SC 500 BOMB`.
- Ammunition: 1,000 a wing MG 17 (est.: [6], a game's figure; no primary source). The rear MG 81Z is
  the REAR GUNNER part's.
- Shortened: none.

### UK

**Fury I**
- Engine: the owner's own example. Kestrel IIS, 525 hp [A][B][C]; 550 hp for the later Fury Is [D][F].
- Fuel: **est.** "About 227 litres (about 50 Imp gal)" in a main fuselage tank and a gravity tank
  upstairs (valka.cz [W24] and migflug [W25], both seen only through search summaries, and both say
  "about"). The War Thunder wiki's 0.16 t of fuel is about 49 gal, which agrees (a game, not used). No
  RAF or Flight figure was found.
- Guns and rounds: the owner's own example. 2 x Vickers .303 Mk III, 600 a gun [B][C].
- Shortened: `2 x VICKERS .303 MK III` (23) to `2 x VICKERS .303` (the owner's).

**Gauntlet II**
- Engine: Mercury VI S2, 640 hp [2][3][6][7][9]; 645 hp (Wikipedia, from James [1]); 570 hp [5].
  Picked 640, the figure most sources give. The designation is also written `VIS2` [8]:
  `640 HP MERCURY VIS2` is 19 characters, against 20 for the name shown.
- Fuel: "a take-off fuel load of 81 gallons" [8]. The passage follows the Mercury VIS2 change of 1933, so it
  may be the Mk I's. No Mk II figure was found.
- Rounds: 600 a gun [5][7]; "twin Vickers guns, 1,200 rounds" [8].
- Shortened: `2 x VICKERS .303 MK V` (21, fits) to `2 x VICKERS .303`, to match the Fury.

**Gladiator I**
- Engine: Mercury IX at 840 hp [3][6][7][8] (BAE Systems Heritage [6] and the RAF Museum [7] among
  them); 830 hp [1][2]; 825 hp [4]. Picked 840.
- Guns: the game flies the early fit, two Vickers in the fuselage and a Lewis under each lower wing
  [1][2][3]. The Brownings are its upgrade.
- Fuel: "A main tank and a gravity tank had a fuel capacity of 64 gallons and 20 gallons respectively"
  [W27], so 84 gal (from Poolman, 1954). Others: 83 gal (the Sea Gladiator and Mk II), 85 gal (a
  flight-sim review), 70 gal (Armed Conflicts), all seen through a search.
- Ammunition: Vickers 600 each, Lewis 97 each (one drum) [2][3][10].
- Shortened: `2 x VICKERS + 2 x LEWIS` (23) to `2 VICKERS + 2 LEWIS` (19). Alternative: `2 x VICKERS + 2 LEWIS`
  (21), which keeps one "x".

**Hurricane I**
- Engine: Merlin III, 1,030 bhp at 16,250 ft (the data sheet [1]).
- Fuel: 97 gal, two 34.5 gal wing tanks and a 28 gal reserve [3].
- Rounds: 334 a gun [1].
- Shortened: `8 x BROWNING .303 MK II` (23) to `8 x BROWNING .303`.

**Spitfire I**
- Engine: Merlin III, 1,030 hp at 16,000 ft, 87 octane, +6 lb [1][2][3].
- Fuel: 85 Imp gal in two tanks ahead of the cockpit [4] (84 gal on K9787 [3a]).
- Rounds: 300 a gun (planes.md [45]).
- Shortened: as the Hurricane I.

**Beaufighter I**
- Engines: two Hercules XI, 1,500 hp [3][4]; 1,560 hp [2]. The first production aircraft had the
  1,400 hp Hercules III [5][9].
- Fuel: "a total of 550 Imperial gallons (2500 litres) in four fuel tanks" (Pilotfriend [W28], which is
  beaufighter1 [6]). The page sits beside its TF X figures, but 550 gal is also the figure given for
  the Mk IF elsewhere (search results).
- Ammunition: the cannon's 60-round drum [8]. The Brownings' 1,000 a gun is est. (a model maker's page
  [11]). Cannon first, as in the guns name.
- Shortened: `2 x 1,500 HP HERCULES XI` (24) to `2 x 1,500 HP HERCULES`. `4 x 20 MM + 6 x BROWNING .303`
  (30) to `4 x 20 MM + 6 x .303`.

**Hurricane IIc**
- Engine: Merlin XX, 1,260 bhp at 12,250 ft (M gear) on the data sheet [1]; "peaking at 1,280 hp" [5];
  1,185 hp at 21,000 ft [4].
- Fuel: 97 gal internal [1].
- Rounds: 90 a gun [1].
- Shortened: `4 x 20 MM HISPANO MK II` (23) to `4 x 20 MM HISPANO`.

**Spitfire Vb**
- Engine: Merlin 45, 1,210 hp at 18,250 ft at +9 lb [4][5], the rating W3134 flew at. Others: 1,440
  hp at take-off [1], 1,470 hp at 11,000 ft [2], and take-off 1,175 hp at +12 lb [4][5]. Picked 1,210.
- Fuel: 85 gal in two tanks ahead of the cockpit [6].
- Ammunition: each cannon's 60-round drum, 350 a Browning [1][2].
- Shortened: `2 x 20 MM + 4 x BROWNING .303` (29) to `2 x 20 MM + 4 x .303`.

### The fighters of 1943-45 (#247)

Their engine, guns, fuel and bombs notes are in their ladders, with the sources. For the two parts
here (2026-12-07):
- **Ammunition:** the game's rounds a gun, each plane's doc and sources giving them: the P-47D's
  267 (the normal load; 425 the most), the F6F-3's and F4U-1D's 400, the P-51B's 350 and 280, the
  P-51D's 400 and 270 (the maintenance manual), the G-6's 200 and 300, the Fw 190s' 475 and 250 (and
  the A-8's 140 outboard), the Typhoon's 140, the Spitfire IX's 120 and 350, the Mosquito's 150 and
  500 and the Tempest's 150 and 140. The seconds of fire are the rounds at the game's rates (800 a
  minute a .50, 750 an MG 131, 700 an MG 151/20, 650 a Hispano, 1,150 a Browning .303). The Fw
  190A-8's three figures need `RDS` to fit in 21 characters (`475 + 250 + 140 ROUNDS` is 22), as
  the F4F-4's and P-51D's gun fits use it.
- **Armour:** each kit's name is its ladder's. Its note keeps the ladder's history, but the ten that
  said "as built" or "from the factory" are reworded to begin `THE REAL FACTORY KIT`, so none implies
  the kit comes fitted (owner, 2026-12-07). The P-51D's, Fw 190A-8's and Fw 190F-8's notes stand as
  their ladders give them.

---

## 3. Fit insights

Each entry is the text for the details box: upper case, at most about 140 characters, with no label in
front. Step 0 is the factory part, steps 1 and 2 are the ladder's fits. The names are the fits' names
as the screen shows them: the new factory names, and the labels from `upgrade_info`.

### US

| Plane | Part | Step | Fit name | Insight | Source |
|---|---|---|---|---|---|
| P-12E | ENGINE | 0 | 500 HP WASP | THE P-12E'S R-1340-17 WASP RADIAL GAVE 500 HP AT 7,000 FT, ENOUGH FOR 189 MPH. | [W1][W5] |
| P-12E | GUNS | 0 | 2 x .30 BROWNING | TWO .30S IN TROUGHS IN THE DECK AHEAD OF THE PILOT, FIRING THROUGH THE PROPELLER. | [W1][W2] |
| P-12E | FUEL | 0 | 55 GAL TANK | 55 GALLONS INSIDE. A SECOND 55 GAL TANK COULD HANG BETWEEN THE WHEEL LEGS. | [W1][W3] |
| P-12E | BOMBS | 0 | 2 x 122 LB BOMBS | TWO 122 LB BOMBS, 244 LB IN ALL, CARRIED UNDER THE P-12E: ENOUGH FOR LIGHT STRIKES. | [W2][W5] |
| P-12E | AMMUNITION | 0 | 600 ROUNDS A GUN | A 600-ROUND BELT FOR EACH .30, ABOUT 36 SECONDS OF FIRE. | [W2], planes (rate est.) |
| P-12E | GUNS | 1 | .50 FOR A .30 | A REAL P-12 FIT: A .50 IN PLACE OF ONE .30. FEWER ROUNDS, BUT EACH HIT DOES FAR MORE DAMAGE. | [W2][W3] |
| P-12E | ENGINE | 1 | 600 HP ENGINE (P-12F) | A REAL FIT OF THE P-12F: ITS 600 HP R-1340-19 WASP, 100 HP MORE THAN THE P-12E'S. | [W3] |
| P-12E | FUEL | 1 | BELLY TANK | A REAL FIT OF THE P-12: A 55 GAL TANK SLUNG BETWEEN THE WHEEL LEGS, DOUBLING ITS FUEL. | [W1][W3] |
| P-12E | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: THE P-12E HAD NO ARMOUR, SO A STEEL PLATE BEHIND THE SEAT GUARDS THE PILOT. | [AT] |
| P-12E | BOMBS | 1 | 4 x 122 LB BOMBS | A FIELD MOD THAT DOUBLES THE LOAD. THE P-12 SERIES COULD LIFT UP TO 700 LB OF BOMBS. | [W3] |
| P-12E | WING FLAPS | 1 | WING FLAPS | A FIELD MOD: THE P-12E HAD NO FLAPS. WITH THEM IT FLIES SLOWER BEFORE IT STALLS. | [AT] |
| P-26A | ENGINE | 0 | 600 HP WASP | A 600 HP R-1340-27 WASP IN THE ARMY'S FIRST ALL-METAL MONOPLANE FIGHTER, GOOD FOR 234 MPH. | [W6], planes [1] |
| P-26A | GUNS | 0 | 2 x .30 BROWNING | TWO .30S IN THE FUSELAGE SIDES, FIRING BETWEEN THE ENGINE'S CYLINDERS. | [W6][W8] |
| P-26A | FUEL | 0 | 52 GAL TANK | THE MAIN TANK SAT IN THE BELLY. TWO 26 GAL TANKS COULD GO IN THE WING ROOTS FOR RANGE. | [W7] |
| P-26A | BOMBS | 0 | 2 x 100 LB BOMBS | TWO 100 LB BOMBS, OR FIVE 31 LB ONES: THE P-26A COULD BOMB AS WELL AS FIGHT. | [W6] |
| P-26A | AMMUNITION | 0 | 500 ROUNDS A GUN | 500 ROUNDS A GUN, AS ON THE PROTOTYPE (EST. FOR THE P-26A): ABOUT HALF A MINUTE OF FIRE. | [W7] |
| P-26A | GUNS | 1 | .50 FOR A .30 | A REAL P-26A FIT: ONE .50 AND ONE .30. THE .50 HAD ONLY 200 ROUNDS BUT HIT FAR HARDER. | [W6][W7] |
| P-26A | ENGINE | 1 | INJECTED ENGINE (P-26B) | A REAL FIT OF THE P-26B: A FUEL-INJECTED WASP IN PLACE OF THE CARBURETTOR ONE, ON ONLY TWO PLANES. | [W6][W7] |
| P-26A | FUEL | 1 | BELLY TANK | A FIELD MOD. THE REAL P-26A'S EXTRA FUEL WENT IN TWO REMOVABLE 26 GAL TANKS IN THE WING ROOTS. | [W7] |
| P-26A | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: THE P-26A HAD NO ARMOUR, SO A PLATE BEHIND THE SEAT GUARDS THE PILOT'S BACK. | [AT] |
| P-26A | BOMBS | 1 | 4 x 100 LB BOMBS | A FIELD MOD: TWICE THE FACTORY PAIR. THE P-26A'S OWN RACKS TOOK ONLY 200 LB. | [W6], planes [2] |
| P-26A | WING FLAPS | 1 | WING FLAPS | A REAL RETROFIT: FLAPS ADDED TO P-26AS CUT THEIR LANDING SPEED FROM 82.5 TO 73 MPH. | planes [2] |
| P-36A | ENGINE | 0 | 1,050 HP TWIN WASP | A 1,050 HP TWIN WASP PULLED THE ARMY'S NEW MONOPLANE, WITH ITS RETRACTING WHEELS, TO 313 MPH. | [W9][W10], planes [18] |
| P-36A | GUNS | 0 | 1 x .30 + 1 x .50 | ONE .30 AND ONE .50 IN THE COWLING, FIRING THROUGH THE PROPELLER: THE P-12'S GUNS ON A 1938 FIGHTER. | [W9][W10][W2] |
| P-36A | FUEL | 0 | 105 GAL TANKS | 105 GALLONS IN THE WING TANKS, PLUS A 58 GAL FUSELAGE TANK: 163 GALLONS IN ALL. | [W11] |
| P-36A | AMMUNITION | 0 | 500 + 200 ROUNDS | 500 ROUNDS FOR THE .30 AND 200 FOR THE .50: THE HEAVY GUN RUNS DRY IN ABOUT 20 SECONDS. | [W12] |
| P-36A | GUNS | 1 | 2 WING .30S (P-36C) | A REAL FIT OF THE P-36C: A .30 IN EACH WING, 500 ROUNDS EACH, DOUBLING THE GUNS. | [W12][W29] |
| P-36A | ENGINE | 1 | 1,200 HP ENGINE (P-36C) | A REAL FIT OF THE P-36C: ITS TWIN WASP GAVE 1,200 HP, 150 HP MORE THAN THE P-36A'S. | [W29] |
| P-36A | FUEL | 1 | AUXILIARY TANK | A REAL FIT: THE P-36A'S 58 GAL FUSELAGE TANK, FILLED AS WELL AS ITS WING TANKS, 163 GAL IN ALL. | [W11] |
| P-36A | ARMOUR | 1 | ARMOUR, SEALED TANK | AS ON THE P-36G EXPORT HAWK (EST.): PILOT ARMOUR AND A SELF-SEALING TANK THAT HALVES FUEL LEAKS. | [AT] |
| P-36A | BOMBS | 1 | 2 x 100 LB BOMB RACKS | A REAL FIT: SOME P-36AS WERE LATER GIVEN A RACK UNDER EACH WING FOR A BOMB OF UP TO 100 LB. | [W12] |
| P-40B | ENGINE | 0 | 1,040 HP ALLISON | THE V-1710-33 ALLISON, 1,040 HP FOR TAKE-OFF: A LIQUID-COOLED V-12 BEHIND THE P-40'S LONG NOSE. | p40b [4][8] |
| P-40B | GUNS | 0 | 2 x .50 + 4 x .30 | TWO .50S IN THE COWLING AND TWO .30S IN EACH WING: THE TOMAHAWK'S FIT, AS THE FLYING TIGERS FLEW IT. | p40b [1][2][9] |
| P-40B | FUEL | 0 | 156 GAL TANKS | THREE TANKS, 130 IMPERIAL (156 US) GALLONS, BUT ONLY PARTLY PROTECTED AGAINST LEAKS. | p40b [1][9] |
| P-40B | AMMUNITION | 0 | 380 + 500 ROUNDS | 380 ROUNDS FOR EACH COWL .50 AND 500 FOR EACH WING .30, AS THE TOMAHAWK'S NOTES GIVE THEM. | p40b [1][2] |
| P-40B | GUNS | 1 | 4 WING .50S FOR .30S | A FIELD MOD: .50S IN PLACE OF THE WING .30S, AS LATER P-40D AND E WINGS CARRIED. FAR HARDER HITS. | p40b [5] |
| P-40B | ENGINE | 1 | 1,150 HP V-1710 (P-40D) | A CLOSE VARIANT'S FIT: THE P-40D'S V-1710-39, 1,150 HP, 110 HP MORE THAN THE B'S ALLISON. | p40b [5] |
| P-40B | FUEL | 1 | 52 GAL DROP TANK (P-40C) | A CLOSE VARIANT'S FIT: THE P-40C ADDED A 52 GAL TANK UNDER THE BELLY, ABOUT A THIRD MORE FUEL. | p40b [3] |
| P-40B | ARMOUR | 1 | SEALED TANKS (P-40C) | A CLOSE VARIANT'S FIT: THE P-40C'S TANKS SEALED THEMSELVES BETTER; THE B'S WERE ONLY PARTLY PROTECTED. | p40b [3][9] |
| P-40B | BOMBS | 1 | 1 x 500 LB BOMB (P-40C) | A CLOSE VARIANT'S FIT: THE P-40C'S BELLY SHACKLE COULD TAKE A 500 LB BOMB INSTEAD OF A TANK. | p40b [5][9] |
| P-40E | ENGINE | 0 | 1,150 HP ALLISON | THE V-1710-39 GAVE 1,150 HP. ITS NEW GEARBOX RAISED THE THRUST LINE 6 IN ABOVE THE P-40B'S. | p40e [5][6][11][13] |
| P-40E | GUNS | 0 | 6 x .50 BROWNING | SIX .50 BROWNINGS IN THE WINGS, THREE A SIDE, AND NONE IN THE NOSE: THE WARHAWK'S HEAVIER, SIMPLER FIT. | p40e [3][6][9][16] |
| P-40E | FUEL | 0 | 120 GAL TANKS | A NORMAL LOAD OF 120 GALLONS, IN TWO WING TANKS AND A FUSELAGE TANK THAT HOLD 146 WHEN FULL. | p40e [5][6] |
| P-40E | ARMOUR | 0 | ARMOUR, SEALED TANKS | 109 LB OF ARMOUR, BULLET-PROOF GLASS AND LEAK-PROOF TANKS CAME FROM THE FACTORY ON THE P-40E. | p40e [1][6] |
| P-40E | AMMUNITION | 0 | 235 ROUNDS A GUN | 235 ROUNDS A GUN, 1,410 IN ALL: SIX GUNS ON SHORT BELTS, ABOUT 18 SECONDS OF FIRE. | p40e [6] |
| P-40E | ENGINE | 1 | 1,325 HP V-1710 (P-40K) | A REAL FIT OF THE P-40K: THE 1,325 HP V-1710-73, NOTICEABLY BETTER THAN THE E LOW DOWN. | p40e [13] |
| P-40E | FUEL | 1 | 52 GAL BELLY TANK | A REAL P-40E FIT: A 52 GAL TANK ON THE BELLY SHACKLE, 43% MORE FUEL THAN THE 120 GAL INSIDE. | p40e [1][5] |
| P-40E | BOMBS | 1 | 1 x 500 LB BELLY BOMB | A REAL P-40E FIT: ONE 500 LB BOMB ON THE BELLY SHACKLE, WHERE THE DROP TANK OTHERWISE HUNG. | p40e [11] |
| F4F-4 | ENGINE | 0 | 1,200 HP TWIN WASP | THE R-1830-86 TWIN WASP GAVE 1,200 HP FOR TAKE-OFF AND STILL 1,150 HP AT 11,500 FT. | f4f4 [1] |
| F4F-4 | GUNS | 0 | 6 x .50 BROWNING | SIX .50S IN THE FOLDING OUTER WINGS: TWO MORE THAN THE F4F-3, BUT FEWER ROUNDS FOR EACH. | f4f4 [1][7] |
| F4F-4 | FUEL | 0 | 144 GAL TANKS | 144 GALLONS IN SELF-SEALING TANKS: 117 IN THE MAIN TANK AND 27 UNDER THE PILOT'S SEAT. | f4f4 [1] |
| F4F-4 | ARMOUR | 0 | ARMOUR, SEALED TANKS | ARMOUR FORE AND AFT, AN ARMOURED OIL TANK, A BULLET-RESISTANT WINDSCREEN AND SEALED TANKS, AS BUILT. | f4f4 [1][2] |
| F4F-4 | AMMUNITION | 0 | 240 ROUNDS A GUN | 240 ROUNDS A GUN: UNDER 20 SECONDS OF FIRE, AGAINST THE FOUR-GUN F4F-3'S 34. PILOTS COMPLAINED. | f4f4 [7] |
| F4F-4 | GUNS | 1 | 4 x .50, 430 RDS (FM-1) | A CLOSE VARIANT'S FIT: THE FM-1 WENT BACK TO FOUR GUNS WITH 430 ROUNDS EACH, AS PILOTS ASKED. A TRADE. | f4f4 [1][7] |
| F4F-4 | ENGINE | 1 | 1,350 HP CYCLONE (FM-2) | A CLOSE VARIANT'S FIT: THE FM-2'S 1,350 HP WRIGHT CYCLONE, SO STRONG IT NEEDED A TALLER FIN. | f4f4 [7] |
| F4F-4 | FUEL | 1 | 2 x 58 GAL DROP TANKS | A REAL F4F-4 FIT: TWO 58 GAL WING TANKS ON LATE-PRODUCTION BRACKETS, 260 GAL IN ALL. | f4f4 [1][8] |
| F4F-4 | BOMBS | 1 | 2 x 100 LB BOMBS | A REAL FIT: GRUMMAN'S BOMBER LOADING HUNG A 100 LB BOMB UNDER EACH WING. | f4f4 [2][8] |
| P-38F | ENGINE | 0 | 2 x 1,325 HP ALLISON | TWO TURBO-SUPERCHARGED ALLISONS TURNING OPPOSITE WAYS, SO THE LIGHTNING HAD NO TORQUE TO FIGHT. | p38f [1][8] |
| P-38F | GUNS | 0 | 1 x 20 MM + 4 x .50 | A 20 MM CANNON AND FOUR .50S, ALL IN THE NOSE: NO SYNCHRONISING, NO CONVERGENCE, ONE STRAIGHT STREAM. | p38f [14] |
| P-38F | FUEL | 0 | 300 GAL TANKS | 300 GALLONS INSIDE, AS EGLIN FIELD MEASURED IT: A LONG REACH FOR A FIGHTER OF 1942. | p38f [8] |
| P-38F | ARMOUR | 0 | ARMOUR, SEALED TANKS | ARMOUR GLASS AND COCKPIT ARMOUR CAME FROM THE FACTORY, AS ON EVERY LIGHTNING SINCE THE P-38D. | p38f [7][8][14] |
| P-38F | AMMUNITION | 0 | 150 + 500 ROUNDS | 150 CANNON ROUNDS AND 500 FOR EACH .50: ABOUT 14 S OF CANNON FIRE AND 35 S OF .50 FIRE. | p38f [14] |
| P-38F | GUNS | 1 | 2ND 20 MM (XP-49 TRIAL) | A REAL TRIAL FIT, NOT A PRODUCTION ONE: ONE P-38G TESTED THE XP-49'S TWO CANNON AND FOUR .50S. | p38f [2] |
| P-38F | ENGINE | 1 | V-1710-89/91 (P-38H) | A CLOSE VARIANT'S FIT: THE P-38H'S 1,425 HP ALLISONS, TO 20,000 FT IN 6.5 MIN AGAINST THE F'S 8.8. | p38f [3] |
| P-38F | FUEL | 1 | 2 x 165 GAL DROP TANKS | A REAL FIT: THE F-1'S RACKS TOOK TWO DROP TANKS, 165 GAL THE TYPICAL SIZE, FOR LONG ESCORTS. | p38f [1][6] |
| P-38F | BOMBS | 1 | 2 x 1,000 LB BOMBS | A REAL FIT: THE P-38F-1'S RACKS CARRIED A 1,000 LB BOMB UNDER EACH SIDE OF THE CENTRE WING. | p38f [1][5] |

### Germany

| Plane | Part | Step | Fit name | Insight | Source |
|---|---|---|---|---|---|
| Ar 65E | ENGINE | 0 | 750 HP BMW VI 7.3Z | A BMW VI V-12: 750 HP FOR TAKE-OFF, BUT ONLY 500 HP COULD BE KEPT UP FOR LONG. | [W13] |
| Ar 65E | GUNS | 0 | 2 x MG 17 | TWO MG 17S OVER THE ENGINE, FIRING THROUGH THE PROPELLER: THE GERMAN FIGHTERS' PAIR OF THE 1930S. | [W13][W14] |
| Ar 65E | FUEL | 0 | 218 L TANKS | 218 LITRES OF FUEL, ENOUGH FOR ABOUT 350 MILES. | [W13], planes [16] |
| Ar 65E | AMMUNITION | 0 | 500 ROUNDS A GUN | 500 ROUNDS FOR EACH MG 17, ABOUT HALF A MINUTE OF FIRE. | [W13] |
| Ar 65E | GUNS | 1 | THIRD MG 17 | A FIELD MOD: A THIRD MG 17 ON THE MIDDLE LINE, HALF AS MUCH FIRE AGAIN. | [AT] |
| Ar 65E | ENGINE | 1 | BOOSTED BMW VI | A FIELD MOD: THE BMW VI RUN NEARER ITS 750 HP TAKE-OFF POWER FOR LONGER THAN IT WAS MEANT TO (EST.). | [AT][W13] |
| Ar 65E | FUEL | 1 | BELLY TANK | A FIELD MOD: AN EXTRA TANK UNDER THE BELLY FOR LONGER PATROLS. NO AR 65 TANK FIT WAS FOUND. | [AT] |
| Ar 65E | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: NO AR 65 CARRIED ARMOUR, SO A PLATE BEHIND THE SEAT GUARDS THE PILOT. | [AT] |
| Ar 65E | BOMBS | 1 | 6 x 10 KG BOMBS | A REAL FIT: EARLIER AR 65S CARRIED SIX 10 KG BOMBS IN A FUSELAGE MAGAZINE, TAKEN OUT OF THE 65E. | [W13][W14] |
| Ar 65E | WING FLAPS | 1 | WING FLAPS | A FIELD MOD: THE AR 65 HAD NO FLAPS. WITH THEM IT FLIES SLOWER BEFORE IT STALLS. | [AT] |
| He 51B | ENGINE | 0 | 750 HP BMW VI 7.3Z | THE AR 65'S 750 HP BMW VI IN A CLEANER AIRFRAME: ABOUT 20 MPH FASTER. | [W15][W16], planes [3][16] |
| He 51B | GUNS | 0 | 2 x MG 17 | TWO MG 17S ABOVE THE ENGINE. IN SPAIN THE HE 51 WAS OUTCLASSED BY THE SOVIET I-15. | [W15][W16] |
| He 51B | FUEL | 0 | 210 L TANK | 210 LITRES IN A TANK UNDER THE COCKPIT, PUMPED UP TO A SMALL TANK OVER THE ENGINE. | [W17] |
| He 51B | AMMUNITION | 0 | 500 ROUNDS A GUN | 500 ROUNDS FOR EACH MG 17, ABOUT HALF A MINUTE OF FIRE. | [W15] |
| He 51B | GUNS | 1 | THIRD MG 17 | A FIELD MOD: A THIRD MG 17 ON THE MIDDLE LINE, HALF AS MUCH FIRE AGAIN. | [AT] |
| He 51B | ENGINE | 1 | BOOSTED BMW VI | A FIELD MOD: THE BMW VI RUN NEARER ITS 750 HP TAKE-OFF POWER FOR LONGER THAN IT WAS MEANT TO (EST.). | [AT][W15] |
| He 51B | FUEL | 1 | 170 L TANK (B-1) | A REAL FIT OF THE B-1: A 170 L DROP TANK UNDER THE FUSELAGE, NEARLY DOUBLING THE 210 L INSIDE. | [W16][W17] |
| He 51B | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: NO HE 51 CARRIED ARMOUR, SO A PLATE BEHIND THE SEAT GUARDS THE PILOT. | [AT] |
| He 51B | BOMBS | 1 | 4 x 50 KG BOMBS (C-1) | A REAL FIT OF THE C-1, THE GROUND-ATTACK HE 51 SENT TO SPAIN: RACKS FOR 50 KG BOMBS. THE B CARRIED NONE. | [W15][W16] (count est.) |
| He 51B | WING FLAPS | 1 | WING FLAPS | A FIELD MOD: THE HE 51 HAD NO FLAPS. WITH THEM IT FLIES SLOWER BEFORE IT STALLS. | [AT] |
| Bf 109B | ENGINE | 0 | 670 HP JUMO 210D | THE JUMO 210D, ABOUT 670 HP FOR TAKE-OFF, TURNED A TWO-BLADE PROPELLER IN THE FIRST PRODUCTION BF 109S. | [W19][W23] (conv.) |
| Bf 109B | GUNS | 0 | 2 x MG 17 | TWO MG 17S OVER THE ENGINE. SOME BF 109BS ALSO TRIED A THIRD, FIRING THROUGH THE PROPELLER HUB. | [W20][W21] |
| Bf 109B | FUEL | 0 | 235 L TANK | 235 LITRES IN ONE TANK: THE FIRST BF 109S HAD SHORT LEGS, ABOUT 1.5 HOURS (EST.). | [W23], planes (est.) |
| Bf 109B | AMMUNITION | 0 | 500 ROUNDS A GUN | 500 ROUNDS FOR EACH MG 17 (EST.), AS THE BF 109C'S FUSELAGE GUNS CARRIED. | [W22] |
| Bf 109B | GUNS | 1 | 2 WING MG 17S (C-1) | A REAL FIT OF THE C-1: AN MG 17 IN EACH WING WITH 420 ROUNDS, DOUBLING THE GUNS. | [W22] |
| Bf 109B | ENGINE | 1 | INJECTED JUMO (C-1) | A REAL FIT OF THE C-1: THE FUEL-INJECTED JUMO 210GA, 700 HP, WHICH KEPT ITS POWER UNDER NEGATIVE G. | [W22] |
| Bf 109B | FUEL | 1 | DROP TANK | A FIELD MOD: NO BF 109B CARRIED A DROP TANK. THE 300 L TANK CAME WITH THE E-7 IN 1940. | bf109e3 [14] |
| Bf 109B | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: THE BF 109B HAD NO ARMOUR. HEAD ARMOUR ONLY CAME WITH THE E-4 IN 1940. | bf109e3 [14] |
| Bf 109B | BOMBS | 1 | 4 x 50 KG BELLY RACK | A FIELD MOD, BASED ON THE LATER E-1/B'S ETC 500 RACK, WHICH TOOK FOUR 50 KG BOMBS. | bf109e3 [14] |
| Bf 109E-3 | ENGINE | 0 | 1,085 HP DB 601A | THE DB 601A'S DIRECT INJECTION KEPT IT RUNNING UNDER NEGATIVE G, WHERE CARBURETTOR ENGINES CUT OUT. | bf109e3 [5], [W22] |
| Bf 109E-3 | GUNS | 0 | 2 x MG 17 + 2 x MG FF | TWO MG 17S OVER THE ENGINE AND A 20 MM MG FF IN EACH WING: THE CANNON HIT HARD BUT RAN OUT FAST. | bf109e3 [3][16] |
| Bf 109E-3 | FUEL | 0 | 400 L TANK | 400 LITRES: A FRENCH TRIAL USED 230 L IN A 50-MINUTE FLIGHT, SO ABOUT 1.5 HOURS ON A FULL TANK. | bf109e3 [3][8] |
| Bf 109E-3 | AMMUNITION | 0 | 1,000 + 60 ROUNDS | 1,000 ROUNDS FOR EACH MG 17, BUT ONLY A 60-ROUND DRUM FOR EACH CANNON: ABOUT 7 SECONDS OF FIRE. | bf109e3 [3][18] |
| Bf 109E-3 | GUNS | 1 | MOTOR CANNON MG FF (E-2) | A CLOSE VARIANT'S FIT: A THIRD MG FF THROUGH THE PROPELLER HUB, AS ON THE E-2. IT GAVE TROUBLE IN SERVICE. | bf109e3 [14][15] |
| Bf 109E-3 | ENGINE | 1 | DB 601N ENGINE (E-4/N) | A REAL FIT OF THE E-4/N: THE DB 601N ON 100 OCTANE, 1,160 HP AND STRONGER HIGH UP, FROM JULY 1940. | bf109e3 [14] (conv.) |
| Bf 109E-3 | FUEL | 1 | 300 L DROP TANK (E-7) | A CLOSE VARIANT'S FIT: THE E-7'S 300 L DROP TANK, 75% MORE FUEL. EARLIER EMILS GOT ITS FITTINGS FROM LATE 1940. | bf109e3 [14] |
| Bf 109E-3 | ARMOUR | 1 | HEAD AND BACK ARMOUR | A REAL RETROFIT: THE E-3 WAS BUILT WITHOUT ARMOUR, AND THE E-4'S HEAD ARMOUR WAS ADDED TO MANY. | bf109e3 [3][14] |
| Bf 109E-3 | BOMBS | 1 | SC 250 BOMB (E-4/B) | A CLOSE VARIANT'S FIT: ONE 250 KG BOMB ON THE E-4/B'S RACK, AS ITS FIGHTER-BOMBERS CARRIED IT OVER ENGLAND. | bf109e3 [14][19] |
| Bf 110C | ENGINE | 0 | 2 x 1,085 HP DB 601A | THE BF 109E'S DB 601A, TWICE OVER, IN A HEAVY TWIN BUILT TO ESCORT BOMBERS FAR INTO ENEMY SKIES. | bf110c [1][2], bf109e3 [5] |
| Bf 110C | GUNS | 0 | 4 x MG 17 + 2 x MG FF | FOUR MG 17S AND TWO 20 MM MG FF IN THE NOSE, ALL FIRING STRAIGHT AHEAD: A HEAVY PUNCH, NO SPREAD. | bf110c [1][3] |
| Bf 110C | FUEL | 0 | 1,272 L TANKS | 1,272 LITRES IN FOUR CENTRE-SECTION TANKS FOR ITS ESCORT WORK, ABOUT 680 MILES AT ECONOMICAL CRUISE. | bf110c [1][2] |
| Bf 110C | AMMUNITION | 0 | 1,000 + 180 ROUNDS | 1,000 ROUNDS AN MG 17. EACH CANNON HAD THREE 60-ROUND DRUMS, CHANGED BY THE RADIO OPERATOR IN FLIGHT. | bf110c [1][2][3] |
| Bf 110C | GUNS | 1 | 2 x MG 151/20 (G-2) | A CLOSE VARIANT'S FIT: LATER G-2S SWAPPED THE MG FF FOR TWO BELT-FED MG 151/20S, 350-400 ROUNDS EACH. | bf110c [12][14] |
| Bf 110C | ENGINE | 1 | DB 601N ENGINES | A REAL FIT: 100-OCTANE DB 601NS, ON THE C-4/B AND LATER, RAISED TOP SPEED FROM 336 TO 349 MPH. | bf110c [3][4] |
| Bf 110C | FUEL | 1 | 2 x 300 L TANKS (D-3) | A CLOSE VARIANT'S FIT: THE D-3'S TWO 300 L WING TANKS, 47% MORE THAN THE 1,272 L INSIDE. | bf110c [1][13] |
| Bf 110C | ARMOUR | 1 | CREW ARMOUR (C-4) | A REAL FIT OF THE C-4: BETTER ARMOUR FOR THE CREW, WITH 9 MM OF PLATE FOR THE PILOT. | bf110c [1][4][13] |
| Bf 110C | BOMBS | 1 | 2 x 250 KG BOMBS (C-4/B) | A REAL FIT OF THE C-4/B: TWO 250 KG BOMBS, AS ERPROBUNGSGRUPPE 210 FLEW THEM OVER ENGLAND. | bf110c [4][5] |
| Bf 110C | REAR GUNNER | 1 | REAR GUNNER | A REAL FIT: THE RADIO OPERATOR'S MG 15, 750 ROUNDS IN 75-ROUND DRUMS, FIRED IN SHORT BURSTS AT ANYONE BEHIND. | bf110c [1][3][10][16] |
| Bf 109F-4 | ENGINE | 0 | 1,185 HP DB 601E | THE DB 601E, HELD TO 1.3 ATA AND ABOUT 1,185 HP WHEN NEW. ITS FULL 1,330 HP WAS CLEARED IN 1942. | bf109f4 [1][2][3] (conv.) |
| Bf 109F-4 | GUNS | 0 | MG 151/20 + 2 x MG 17 | A 20 MM CANNON THROUGH THE PROPELLER HUB AND TWO MG 17S: FEWER GUNS THAN THE E, ALL NEAR THE CENTRE. | bf109f4 [1][3] |
| Bf 109F-4 | FUEL | 0 | 400 L TANK | THE E'S 400 LITRES, IN A SELF-SEALING TANK. | bf109f4 [1][8] |
| Bf 109F-4 | AMMUNITION | 0 | 200 + 500 ROUNDS | 200 BELT-FED CANNON ROUNDS, AGAINST THE E-3'S 60-ROUND DRUMS, AND 500 FOR EACH MG 17. | bf109f4 [1][2] |
| Bf 109F-4 | GUNS | 1 | 2 MG 151 GONDOLAS (R1) | A REAL FIT OF THE F-4/R1: AN MG 151/20 IN A GONDOLA UNDER EACH WING, 135 ROUNDS EACH. ABOUT 240 WERE BUILT. | bf109f4 [3] |
| Bf 109F-4 | ENGINE | 1 | 1.42 ATA, 1,330 HP | A REAL FIT: THE DB 601E WAS CLEARED FOR ITS FULL 1,330 HP BY FEBRUARY 1942, ABOUT 5% MORE TOP SPEED. | bf109f4 [2][3] (conv.) |
| Bf 109F-4 | FUEL | 1 | 300 L DROP TANK | A REAL FIT: THE F'S 300 L DROP TANK, 75% MORE FUEL, TOOK ITS RANGE FROM 400 TO 525 MILES. | bf109f4 [3][4] |
| Bf 109F-4 | ARMOUR | 1 | ARMOUR GLASS, TANK PLATE | A REAL FIT: A BULLET-RESISTANT WINDSCREEN AND LAYERED ARMOUR BEHIND THE PILOT AND TANK, ADDED ABOUT 1942. | bf109f4 [3][8] |
| Bf 109F-4 | BOMBS | 1 | SC 250 BOMB (F-4/B) | A REAL FIT OF THE F-4/B FIGHTER-BOMBER: ONE 250 KG BOMB, AS 10.(JABO)/JG 2 FLEW IT IN 1942. | bf109f4 [4][20] |
| Fw 190A-3 | ENGINE | 0 | 1,560 HP BMW 801D-2 | THE BMW 801D TWIN-ROW RADIAL, HELD TO 2,450 RPM IN 1942. THE RAF MEASURED 1,560 HP ON A CAPTURED ONE. | fw190a3 [4][5][8] |
| Fw 190A-3 | GUNS | 0 | 2 x MG 17 + 4 x 20 MM | TWO MG 17S, TWO MG 151/20S IN THE WING ROOTS AND TWO MG FF OUTBOARD: SIX GUNS, FOUR OF THEM CANNON. | fw190a3 [4][9][10][14] |
| Fw 190A-3 | FUEL | 0 | 524 L TANKS | 524 LITRES IN TWO FUSELAGE TANKS, ABOUT 1 H 40 MIN AT THE RECOMMENDED CRUISE. | fw190a3 [3][6] |
| Fw 190A-3 | AMMUNITION | 0 | 900 + 250 + 60 ROUNDS | 900 FOR EACH MG 17, 250 FOR EACH ROOT CANNON, AND ONE 60-ROUND DRUM FOR EACH OUTER MG FF. | fw190a3 [14][17] |
| Fw 190A-3 | GUNS | 1 | MG 151/20 OUTBOARD (A-6) | A CLOSE VARIANT'S FIT: THE A-6 OF 1943 PUT BELT-FED MG 151/20S OUTBOARD IN PLACE OF THE DRUM-FED MG FF. | fw190a3 [10] |
| Fw 190A-3 | ENGINE | 1 | FULL POWER (1.42 ATA) | A REAL FIT: THE BMW 801D WAS CLEARED FOR FULL POWER IN OCTOBER 1942, ABOUT 390 MPH AGAINST 375. | fw190a3 [5][8][18] |
| Fw 190A-3 | FUEL | 1 | 300 L DROP TANK | A REAL FIT: A 300 L TANK ON THE ETC 501 RACK, 815 L IN ALL, ABOUT TWO-THIRDS MORE RANGE. | fw190a3 [6] |
| Fw 190A-3 | ARMOUR | 1 | EXTRA ARMOUR (A-3/U3) | A REAL FIT OF THE A-3/U3 GROUND-ATTACK PLANE: EXTRA ARMOUR ROUND THE NOSE, ON TOP OF THE A-3'S 109 KG. | fw190a3 [3][9] |
| Fw 190A-3 | BOMBS | 1 | SC 250 BOMB (ETC 501) | A REAL FIT: ONE 250 KG BOMB ON THE ETC 501, AS THE CHANNEL JABO STAFFELN FLEW IT IN 1942. | fw190a3 [4][6] |
| Ju 87D | ENGINE | 0 | 1,380 HP JUMO 211J | THE JUMO 211J, ABOUT 1,380 HP FOR TAKE-OFF, LET THE D LIFT UP TO 1,800 KG OF BOMBS OVER SHORT RANGES. | ju87d [1][2] (conv.) |
| Ju 87D | GUNS | 0 | 2 x MG 17 | AN MG 17 IN EACH WING, CLEAR OF THE PROPELLER, SO NOT SYNCHRONISED: MORE FOR STRAFING THAN DOGFIGHTS. | ju87d [1][3][9] |
| Ju 87D | FUEL | 0 | 800 L TANKS | 800 LITRES, WITH NEW WING TANKS ON THE D: 2 H 15 MIN IN RECHLIN'S TESTS. | ju87d [1] |
| Ju 87D | BOMBS | 0 | 1 x 500 KG BOMB | ONE SC 500, THE STUKA'S CLASSIC CENTRE BOMB, SWUNG CLEAR OF THE PROPELLER ON A CRUTCH TO DROP. | ju87d [1][2] |
| Ju 87D | AMMUNITION | 0 | 1,000 ROUNDS A GUN | 1,000 ROUNDS FOR EACH MG 17 (EST.: NO PRIMARY SOURCE FOUND), ABOUT 50 SECONDS OF FIRE. | ju87d [6] |
| Ju 87D | GUNS | 1 | 2 x 20 MM MG 151 (D-5) | A REAL FIT OF THE D-5: A 20 MM MG 151 IN PLACE OF EACH WING MG 17, FOR TANKS AND TRUCKS. | ju87d [1][2] |
| Ju 87D | ENGINE | 1 | JUMO 211P ENGINE | A REAL FIT: THE JUMO 211P, ABOUT 1,480 HP, FLOWN ON A PRODUCTION D-3: 100 HP MORE FOR TAKE-OFF. | ju87d [2] (conv.) |
| Ju 87D | FUEL | 1 | 2 x 300 L DROP TANKS | A REAL FIT: TWO 300 L DROP TANKS UNDER THE WINGS TOOK ENDURANCE FROM 2 H 15 MIN TO 4 HOURS. | ju87d [1] |
| Ju 87D | ARMOUR | 1 | EXTRA ARMOUR (D-3) | A REAL FIT OF THE D-3: A 2-INCH ARMOURED WINDSCREEN AND MORE STEEL ROUND THE CREW, FOR LOW ATTACKS. | ju87d [2] |
| Ju 87D | BOMBS | 1 | 1 x 1,000 KG BOMB | A REAL FIT: THE SC 1000, THE D-1'S USUAL CENTRE BOMB, TWICE THE WEIGHT OF THE FACTORY SC 500. | ju87d [2] |
| Ju 87D | REAR GUNNER | 1 | REAR GUNNER (MG 81Z) | A REAL FIT: THE RADIO OPERATOR'S MG 81Z TWIN GUN, ABOUT 3,000 ROUNDS A MINUTE, 45 DEGREES EACH SIDE OF THE TAIL. | ju87d [2][10] |

### UK

| Plane | Part | Step | Fit name | Insight | Source |
|---|---|---|---|---|---|
| Fury I | ENGINE | 0 | 525 HP KESTREL IIS | THE SUPERCHARGED KESTREL IIS MADE THE FURY THE FIRST RAF FIGHTER TO TOP 200 MPH IN LEVEL FLIGHT. | fury1 [A][B] |
| Fury I | GUNS | 0 | 2 x VICKERS .303 | TWO VICKERS .303S IN TROUGHS ON THE COWLING, FIRING THROUGH THE PROPELLER. | fury1 [B][C] |
| Fury I | FUEL | 0 | 50 GAL TANKS | ABOUT 50 GALLONS (EST.) IN A MAIN TANK AND A GRAVITY TANK, FOR A RANGE OF ABOUT 300 MILES. | [W24][W25], fury1 [B] |
| Fury I | AMMUNITION | 0 | 600 ROUNDS A GUN | 600 ROUNDS A GUN, ABOUT 42 SECONDS OF FIRE AT 850 ROUNDS A MINUTE. | fury1 [B][C][H] |
| Fury I | GUNS | 1 | 2 WING .303S (YUGOSLAV) | A REAL FIT OF THE YUGOSLAV FURY: TWO MORE GUNS UNDER THE LOWER WINGS, DOUBLING ITS FIRE. | fury1 [A][D] |
| Fury I | ENGINE | 1 | 640 HP ENGINE (FURY II) | A REAL FIT OF THE FURY II: ITS 640 HP KESTREL VI GAVE ABOUT 8% MORE SPEED AND 15% MORE CLIMB. | fury1 [A] |
| Fury I | FUEL | 1 | BELLY TANK | A FIELD MOD: NO FURY CARRIED AN EXTRA TANK, AND THE FURY II'S RANGE WAS EVEN SHORTER. | fury1 [A] |
| Fury I | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: THE FURY CARRIED NO ARMOUR, SO A PLATE BEHIND THE SEAT GUARDS THE PILOT. | fury1 (upgrades) |
| Fury I | BOMBS | 1 | 4 x 20 LB BOMBS (NIMROD) | A CLOSE VARIANT'S FIT: THE NIMROD, THE FURY'S NAVAL SISTER, CARRIED FOUR 20 LB BOMBS UNDER ITS WINGS. | fury1 [J] |
| Fury I | WING FLAPS | 1 | WING FLAPS | A FIELD MOD: THE FURY HAD NO FLAPS, ONLY AILERONS ON THE UPPER WING. WITH THEM IT STALLS SLOWER. | fury1 [S][T] |
| Gauntlet II | ENGINE | 0 | 640 HP MERCURY VI S2 | THE MERCURY VI S2 RADIAL, 640 HP, GAVE THE GAUNTLET 230 MPH, 23 MORE THAN THE FURY I. | gauntlet2 [1][2] |
| Gauntlet II | GUNS | 0 | 2 x VICKERS .303 | TWO VICKERS .303S IN THE FUSELAGE SIDES, SYNCHRONISED TO FIRE THROUGH THE PROPELLER. | gauntlet2 [5][7] |
| Gauntlet II | FUEL | 0 | 81 GAL TANKS | 81 GALLONS AT TAKE-OFF, FOR A RANGE OF ABOUT 460 MILES. | gauntlet2 [8][1] |
| Gauntlet II | AMMUNITION | 0 | 600 ROUNDS A GUN | 600 ROUNDS A GUN, 1,200 IN ALL: ABOUT 42 SECONDS OF FIRE. | gauntlet2 [5][7][8] |
| Gauntlet II | GUNS | 1 | 2 WING BROWNINGS | A FIELD MOD: THE GLADIATOR'S WING BROWNINGS, 400 ROUNDS EACH, ADDED TO A GAUNTLET. NONE HAD THEM. | gauntlet2 [15][16] |
| Gauntlet II | ENGINE | 1 | MERCURY IX ENGINE | A FIELD MOD: THE GLADIATOR'S 830-840 HP MERCURY IX IN PLACE OF THE 640 HP VI S2. | gauntlet2 [15][16] |
| Gauntlet II | FUEL | 1 | BELLY TANK | A FIELD MOD: NO EXTRA TANK WAS FOUND FOR ANY GAUNTLET. | gauntlet2 (upgrades) |
| Gauntlet II | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: THE GAUNTLET CARRIED NO ARMOUR, SO A PLATE BEHIND THE SEAT GUARDS THE PILOT. | gauntlet2 (upgrades) |
| Gauntlet II | BOMBS | 1 | 4 x 20 LB BOMBS | A REAL FIT: IN 1940 NO. 430 FLIGHT'S GAUNTLETS BOMBED GALABAT FORT WITH 20 LB COOPER BOMBS. | gauntlet2 [6] |
| Gauntlet II | WING FLAPS | 1 | WING FLAPS | A FIELD MOD: THE GAUNTLET HAD NO FLAPS. THE GLADIATOR WAS THE FIRST RAF FIGHTER TO HAVE THEM. | gauntlet2 [14] |
| Gladiator I | ENGINE | 0 | 840 HP MERCURY IX | THE 840 HP MERCURY IX GAVE THE RAF'S LAST BIPLANE FIGHTER 253 MPH. | gladiator1 [1][6] |
| Gladiator I | GUNS | 0 | 2 VICKERS + 2 LEWIS | THE FIRST GLADIATORS HAD TWO VICKERS IN THE FUSELAGE AND A LEWIS UNDER EACH LOWER WING. | gladiator1 [1][2][3] |
| Gladiator I | FUEL | 0 | 84 GAL TANKS | A 64 GAL MAIN TANK AND A 20 GAL GRAVITY TANK, ABOUT 2 HOURS OF FLYING. | [W27], gladiator1 [1] |
| Gladiator I | AMMUNITION | 0 | 600 + 97 ROUNDS | 600 ROUNDS FOR EACH VICKERS, BUT EACH LEWIS HAD ONE 97-ROUND DRUM: ABOUT 7 SECONDS OF FIRE. | gladiator1 [2][3][10] |
| Gladiator I | GUNS | 1 | BROWNING GUNS (MK I) | A REAL FIT: FROM MARCH 1937 FOUR BELT-FED BROWNINGS REPLACED THE VICKERS AND LEWIS GUNS. | gladiator1 [1][2] |
| Gladiator I | ENGINE | 1 | MERCURY VIIIA (MK II) | A REAL FIT OF THE MK II: THE MERCURY VIIIA AND A METAL THREE-BLADE PROPELLER, 257 MPH AND A QUICKER CLIMB. | gladiator1 [2][4][6] |
| Gladiator I | FUEL | 1 | BELLY TANK | A FIELD MOD: NO DROP OR EXTRA TANK WAS FOUND FOR ANY GLADIATOR. | gladiator1 (upgrades) |
| Gladiator I | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: A PLATE BEHIND THE SEAT. SOME GLADIATORS HAD AN ARMOURED WINDSCREEN, BUT NO SEAT ARMOUR. | gladiator1 [20] |
| Gladiator I | BOMBS | 1 | 4 x 12 KG BOMBS (F 19) | A CLOSE VARIANT'S FIT: SWEDEN'S F 19 FLEW ITS GLADIATORS IN FINLAND IN 1940 WITH FOUR 12 KG BOMBS. | gladiator1 [19][20] |
| Hurricane I | ENGINE | 0 | 1,030 HP MERLIN III | THE MERLIN III, 1,030 HP ON 87 OCTANE, TOOK THE HURRICANE TO 316 MPH. | hurricane1 [1][6] |
| Hurricane I | GUNS | 0 | 8 x BROWNING .303 | EIGHT BELT-FED BROWNINGS, FOUR IN EACH WING, CLEAR OF THE PROPELLER, 1,150 ROUNDS A MINUTE EACH. | hurricane1 [1][3][12] |
| Hurricane I | FUEL | 0 | 97 GAL TANKS | TWO 34.5 GAL WING TANKS AND A 28 GAL RESERVE AHEAD OF THE COCKPIT: 97 GALLONS. | hurricane1 [3] |
| Hurricane I | AMMUNITION | 0 | 334 ROUNDS A GUN | 334 ROUNDS A GUN, ABOUT 17 SECONDS OF FIRE: SHORT BURSTS HAD TO COUNT. | hurricane1 [1][12] |
| Hurricane I | GUNS | 1 | 12 BROWNINGS (IIB) | A CLOSE VARIANT'S FIT: THE MK IIB'S WING, TWO MORE BROWNINGS EACH SIDE, FIRST TRIED IN THE SUMMER OF 1940. | hurricane1 [3] |
| Hurricane I | ENGINE | 1 | 100 OCTANE, 12 LB BOOST | A REAL 1940 FIT: 100 OCTANE ALLOWED +12 LB BOOST, 1,310 HP AND 25-35 MPH MORE BELOW 15,000 FT. | hurricane1 [2][3][6] |
| Hurricane I | FUEL | 1 | 2 x 40 GAL WING TANKS | A REAL FIT: FIXED 40 GAL TANKS UNDER EACH WING, FOR HURRICANES FERRIED TO MALTA AND NORTH AFRICA. | hurricane1 [3] |
| Hurricane I | ARMOUR | 1 | ARMOUR, ARMOURED SCREEN | A REAL 1940 FIT: ABOUT 70 LB OF HEAD AND BACK ARMOUR, AND ARMOURED GLASS IN THE WINDSCREEN. | hurricane1 [3][6] |
| Hurricane I | BOMBS | 1 | 2 x 250 LB BOMBS (IIB) | A CLOSE VARIANT'S FIT: THE MK IIB FIGHTER-BOMBER CARRIED A 250 LB BOMB UNDER EACH WING. | hurricane1 [2] |
| Spitfire I | ENGINE | 0 | 1,030 HP MERLIN III | THE MERLIN III ON 87 OCTANE, 1,030 HP, WITH THE CONSTANT-SPEED PROPELLER BEHIND ITS FAMOUS CLIMB. | spitfire1 [1][3] |
| Spitfire I | GUNS | 0 | 8 x BROWNING .303 | EIGHT BROWNINGS SPREAD ALONG THE THIN ELLIPTICAL WING, THE "A" WING. | spitfire1 [1][4] |
| Spitfire I | FUEL | 0 | 85 GAL TANKS | 85 GALLONS IN TWO TANKS AHEAD OF THE COCKPIT: A SHORT RANGE, ABOUT 1.5 HOURS (EST.). | spitfire1 [4][3a] |
| Spitfire I | AMMUNITION | 0 | 300 ROUNDS A GUN | 300 ROUNDS A GUN, ABOUT 16 SECONDS OF FIRE FROM ALL EIGHT. | planes [45][49] |
| Spitfire I | GUNS | 1 | 20 MM CANNON (MK IB) | A REAL FIT OF THE MK IB: TWO 20 MM CANNON FOR THE INNER GUNS, WITH NO. 19 SQUADRON BY AUGUST 1940. | spitfire1 [1][3] |
| Spitfire I | ENGINE | 1 | +12 LB BOOST (100 OCT) | A REAL FIT FROM MARCH 1940: 100 OCTANE AND +12 LB BOOST, 1,310 HP AND ABOUT 30 MPH MORE LOW DOWN. | spitfire1 [1][2][3] |
| Spitfire I | FUEL | 1 | 40 GAL TANK (MK II LR) | A CLOSE VARIANT'S FIT: THE MK II LONG RANGE'S FIXED 40 GAL TANK UNDER THE PORT WING, 47% MORE FUEL. | spitfire1 [1] |
| Spitfire I | ARMOUR | 1 | SEAT AND HEAD ARMOUR | A REAL MID-1940 FIT: 73 LB OF STEEL FOR THE PILOT'S HEAD AND BACK, WHICH EARLY 1940 SPITFIRES LACKED. | spitfire1 [1][3] |
| Spitfire I | BOMBS | 1 | 2 x 250 LB WING BOMBS | A FIELD MOD: NO SPITFIRE I CARRIED BOMBS. BASED ON MALTA'S 1942 SPITFIRE VC, A 250 LB BOMB UNDER EACH WING. | spitfire1 [1] |
| Beaufighter I | ENGINE | 0 | 2 x 1,500 HP HERCULES | TWO 1,500 HP HERCULES XI SLEEVE-VALVE RADIALS, ON 100 OCTANE, IN A FIGHTER BUILT FROM THE BEAUFORT BOMBER. | beaufighter1 [1][3][4] |
| Beaufighter I | GUNS | 0 | 4 x 20 MM + 6 x .303 | FOUR 20 MM CANNON UNDER THE NOSE AND SIX BROWNINGS IN THE WINGS: TEN GUNS IN ALL. | beaufighter1 [1][3][9] |
| Beaufighter I | FUEL | 0 | 550 GAL TANKS | 550 GALLONS IN FOUR TANKS, FOR PATROLS OF OVER SIX HOURS (EST.). | [W28], beaufighter1 [3] |
| Beaufighter I | AMMUNITION | 0 | 60 + 1,000 ROUNDS | EACH CANNON HAD A 60-ROUND DRUM THE OBSERVER CHANGED BY HAND. THE BROWNINGS' 1,000 ROUNDS EACH ARE EST. | beaufighter1 [1][8][11] |
| Beaufighter I | GUNS | 1 | BELT-FED HISPANOS | A REAL FIT FROM SEPTEMBER 1941: BELT FEED, 240 ROUNDS A CANNON, AS THE DRUMS WERE HARD TO CHANGE IN THE DARK. | beaufighter1 [1][4] |
| Beaufighter I | ENGINE | 1 | HERCULES VI (MK VIF) | A CLOSE VARIANT'S FIT: THE MK VIF'S 1,670 HP HERCULES VI, ABOUT 10 MPH FASTER. | beaufighter1 [3] |
| Beaufighter I | FUEL | 1 | SLIPPER TANKS (MK IC) | A CLOSE VARIANT'S FIT: COASTAL COMMAND'S MK IC CARRIED 50 GAL SLIPPER TANKS MADE FOR THE WELLINGTON. | beaufighter1 [3] |
| Beaufighter I | ARMOUR | 1 | SEAT ARMOUR PLATE | A FIELD MOD: NO CREW ARMOUR WAS FOUND FOR THE MK IF BEYOND A BULLET-PROOF WINDSCREEN. | beaufighter1 [22] |
| Beaufighter I | BOMBS | 1 | 2 x 250 LB BOMBS (VIF) | A CLOSE VARIANT'S FIT: THE MK VIF'S RACKS TOOK TWO 250 LB BOMBS. | beaufighter1 [3] |
| Hurricane IIc | ENGINE | 0 | 1,260 HP MERLIN XX | THE MERLIN XX'S TWO-SPEED SUPERCHARGER: 1,260 HP LOW DOWN AND STILL 1,175 HP AT 20,500 FT. | hurricane2c [1] |
| Hurricane IIc | GUNS | 0 | 4 x 20 MM HISPANO | FOUR BELT-FED 20 MM HISPANOS IN PLACE OF THE MK I'S EIGHT BROWNINGS: FAR HEAVIER HITS. | hurricane2c [1][4][13] |
| Hurricane IIc | FUEL | 0 | 97 GAL TANKS | THE MK I'S 97 GALLONS IN A HEAVIER PLANE: ITS RANGE FELL TO ABOUT 460 MILES. | hurricane2c [1], hurricane1 [1] |
| Hurricane IIc | AMMUNITION | 0 | 90 ROUNDS A GUN | 90 ROUNDS A CANNON, ABOUT 8 SECONDS OF FIRE: EVERY HIT COUNTED. | hurricane2c [1] |
| Hurricane IIc | GUNS | 1 | 2 x 40 MM CANNON (IID) | A CLOSE VARIANT'S FIT: THE IID'S TWO 40 MM TANK GUNS, 15 ROUNDS EACH, WITH A BROWNING A WING FOR AIMING. | hurricane2c [5][15] |
| Hurricane IIc | ENGINE | 1 | +14 LB COMBAT BOOST | A REAL FIT: THE MERLIN XX WAS CLEARED FOR +14 LB BOOST IN NOVEMBER 1942, ABOVE THE +12 LB IT HAD. | hurricane2c [10][11] |
| Hurricane IIc | FUEL | 1 | 2 x 44 GAL DROP TANKS | A REAL FIT: TWO 44 GAL TANKS UNDER THE WINGS, NEARLY DOUBLING THE 97 GAL INSIDE. | hurricane2c [12] |
| Hurricane IIc | ARMOUR | 1 | 350 LB ARMOUR (MK IV) | A CLOSE VARIANT'S FIT: THE MK IV'S EXTRA 350 LB OF ARMOUR ROUND THE RADIATOR, COCKPIT AND FUEL TANKS. | hurricane2c [5] |
| Hurricane IIc | BOMBS | 1 | 2 x 500 LB BOMBS | A REAL FIT: THE IIC FIGHTER-BOMBER, A "HURRIBOMBER", CARRIED A 500 LB BOMB UNDER EACH WING. | hurricane2c [4][6] |
| Spitfire Vb | ENGINE | 0 | 1,210 HP MERLIN 45 | THE MERLIN 45 ON 100 OCTANE, 1,210 HP AT 18,250 FT, TOOK THE VB TO 371 MPH. | spitfire5b [3a][4][5] |
| Spitfire Vb | GUNS | 0 | 2 x 20 MM + 4 x .303 | THE "B" WING: TWO 20 MM HISPANOS IN THE INNER BAYS AND FOUR BROWNINGS OUTBOARD. | spitfire5b [1] |
| Spitfire Vb | FUEL | 0 | 85 GAL TANKS | THE MK I'S 85 GALLONS AHEAD OF THE COCKPIT. THE VB WAS THE FIRST SPITFIRE TO CARRY SLIPPER TANKS. | spitfire5b [6][1] |
| Spitfire Vb | AMMUNITION | 0 | 60 + 350 ROUNDS | A 60-ROUND DRUM FOR EACH CANNON, ABOUT 6 SECONDS, AND 350 ROUNDS FOR EACH BROWNING. | spitfire5b [1][2] |
| Spitfire Vb | GUNS | 1 | 4 x 20 MM CANNON (VC) | A REAL FIT OF THE VC: ITS "C" WING TOOK FOUR BELT-FED HISPANOS, 120 ROUNDS EACH, AND NO BROWNINGS. | spitfire5b [10][1] |
| Spitfire Vb | ENGINE | 1 | +16 LB BOOST (COMBAT) | A REAL 1942 FIT: +16 LB BOOST FOR 3 MINUTES IN COMBAT, ABOUT 35 MPH MORE BELOW 13,000 FT. | spitfire5b [3][3b] |
| Spitfire Vb | FUEL | 1 | 45 GAL SLIPPER TANK | A REAL FIT: A 45 GAL SLIPPER TANK UNDER THE CENTRE SECTION, 53% MORE FUEL. | spitfire5b [1][19] |
| Spitfire Vb | ARMOUR | 1 | UNDER-SEAT ARMOUR (VC) | A CLOSE VARIANT'S FIT: THE VC ADDED ARMOUR UNDER THE SEAT AND OVER THE WING AMMUNITION BOXES. | spitfire5b [1] |
| Spitfire Vb | BOMBS | 1 | 1 x 500 LB BELLY BOMB | A REAL FIT: SPITFIRE VB FIGHTER-BOMBERS CARRIED ONE 500 LB BOMB UNDER THE FUSELAGE. | spitfire5b [2][10] |

### The fighters of 1943-45 (#247)

Their engine, guns, fuel and bombs take every name and note from their ladders
(`design/ladders/<id>.md`, step 0 the factory part). Here are the two parts the ladders don't give
yet. **Armour:** none of the 13 has factory armour in the game (owner, 2026-12-07), so its real
factory kit (its ladder's ARMOUR 0, or the Fw 190A-8's ARMOUR 1) is its first armour step to buy,
with that kit's name and its note (reworded where it said the kit came fitted, owner 2026-12-07),
as on the Bf 109F-4 and Fw 190A-3, until the armour pull request.
**Ammunition:** the rounds a gun the game flies (`src/core/planes.cpp`), named as section 1 names
them, with the seconds of fire at the game's rates.

| Plane | Part | Step | Fit name | Insight | Source |
|---|---|---|---|---|---|
| P-47D | AMMUNITION | 0 | 267 ROUNDS A GUN | 267 ROUNDS A GUN, THE NORMAL LOAD: ABOUT 20 SECONDS OF FIRE FROM ALL EIGHT. THE BOXES TOOK UP TO 425. | p47d [1][8][9] |
| P-47D | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: 3/8 IN PLATE FORE AND AFT OF THE PILOT, BULLET-RESISTANT GLASS AND SELF-SEALING TANKS. | ladders/p47d.md, ARMOUR 0 |
| F6F-3 | AMMUNITION | 0 | 400 ROUNDS A GUN | 400 ROUNDS A GUN, 2,400 IN ALL: ABOUT 30 SECONDS OF FIRE, AGAINST THE WILDCAT'S 18. | f6f3 [1][7][9] |
| F6F-3 | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: 212 LB OF COCKPIT ARMOUR, AN ARMOURED OIL TANK AND COOLER, ARMOUR GLASS AND SEALED CELLS. | ladders/f6f3.md, ARMOUR 0 |
| P-51B | AMMUNITION | 0 | 350 + 280 ROUNDS | 350 ROUNDS FOR EACH INNER .50 AND 280 FOR EACH OUTER ONE, 1,260 IN ALL: ABOUT 26 AND 21 SECONDS OF FIRE. | p51b [5][6][9] |
| P-51B | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: SEAT AND HEAD ARMOUR, A BULLET-RESISTANT WINDSCREEN AND SELF-SEALING TANKS. | ladders/p51b.md, ARMOUR 0 |
| F4U-1D | AMMUNITION | 0 | 400 ROUNDS A GUN | 400 ROUNDS A GUN, 2,400 IN ALL: ABOUT 30 SECONDS OF FIRE. THE F4U-1'S OUTER GUNS HAD ONLY 375. | f4u1d [2][3][6] |
| F4U-1D | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: PLATE BEFORE AND BEHIND THE PILOT, A DEFLECTION PLATE, BULLET-RESISTANT GLASS AND SEALED TANKS. | ladders/f4u1d.md, ARMOUR 0 |
| P-51D | AMMUNITION | 0 | 400 + 270 ROUNDS | 400 ROUNDS FOR EACH INBOARD .50 AND 270 FOR THE OTHER FOUR, 1,880 IN ALL: ABOUT 30 AND 20 SECONDS OF FIRE. | p51d [3][14] |
| P-51D | ARMOUR | 1 | ARMOUR, SEALED TANKS | ARMOUR GLASS IN THE WINDSCREEN, HEAD AND BACK PLATES AND A FIREWALL PLATE, WITH SEALED TANKS AND LINES. | ladders/p51d.md, ARMOUR 0 |
| Bf 109G-6 | AMMUNITION | 0 | 200 + 300 ROUNDS | 200 ROUNDS FOR THE HUB CANNON AND 300 FOR EACH MG 131: ABOUT 17 AND 24 SECONDS OF FIRE. | bf109g6 [1][12] |
| Bf 109G-6 | ARMOUR | 1 | ARMOUR, SEALED TANK | THE REAL FACTORY KIT, 78 KG: BACK AND HEAD ARMOUR, AN ARMOURED SCREEN, RADIATOR ARMOUR AND A SELF-SEALING TANK. | ladders/bf109g6.md, ARMOUR 0 |
| Fw 190A-8 | AMMUNITION | 0 | 475 + 250 + 140 RDS | 475 FOR EACH MG 131, 250 FOR EACH ROOT CANNON AND 140 FOR EACH OUTER ONE: THE OUTER GUNS RUN DRY IN ABOUT 12 SECONDS. | fw190a8 [1][2] |
| Fw 190A-8 | ARMOUR | 1 | PILOT AND COWL ARMOUR | A REAL FIT, THE A-8'S OWN: SEAT, SHOULDER AND HEAD PLATES, A 50 MM SCREEN, RINGS ROUND THE OIL COOLER AND TANK. | ladders/fw190a8.md, ARMOUR 1 |
| Fw 190F-8 | AMMUNITION | 0 | 475 + 250 ROUNDS | 475 ROUNDS FOR EACH MG 131 AND 250 FOR EACH ROOT CANNON: ABOUT 38 AND 21 SECONDS OF FIRE. | fw190f8 [9][12] |
| Fw 190F-8 | ARMOUR | 1 | ARMOUR, SEALED TANKS | ABOUT 360 KG OF PLATE ROUND THE PILOT, ENGINE, TANKS AND GEAR, OVER THREE TIMES THE A-3'S, AND SEALED TANKS. | ladders/fw190f8.md, ARMOUR 0 |
| Fw 190D-9 | AMMUNITION | 0 | 475 + 250 ROUNDS | 475 ROUNDS FOR EACH MG 131 AND 250 FOR EACH ROOT CANNON, AS ON THE A-8: ABOUT 38 AND 21 SECONDS OF FIRE. | fw190d9 [7][9] |
| Fw 190D-9 | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: SEAT AND HEAD ARMOUR, AN ARMOURED WINDSCREEN AND AN ARMOURED RING ROUND THE RADIATOR. | ladders/fw190d9.md, ARMOUR 0 |
| Typhoon Ib | AMMUNITION | 0 | 140 ROUNDS A GUN | 140 ROUNDS FOR EACH HISPANO, AS THE DATA SHEET GIVES THEM: ABOUT 13 SECONDS OF FIRE. | typhoon1b [3][6] |
| Typhoon Ib | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: AN ARMOURED-GLASS SCREEN, AN ARMOURED SEAT BACK AND FOUR SELF-SEALING WING TANKS. | ladders/typhoon1b.md, ARMOUR 0 |
| Spitfire IX | AMMUNITION | 0 | 120 + 350 ROUNDS | 120 BELT-FED ROUNDS FOR EACH CANNON, TWICE THE VB'S DRUMS, AND 350 FOR EACH BROWNING: ABOUT 11 AND 18 SECONDS. | spitfire9 [4][5] |
| Spitfire IX | ARMOUR | 1 | PILOT ARMOUR PLATES | THE REAL FACTORY KIT OF A VC AIRFRAME, AS THE IX WAS: HEAD, BACK AND UNDER-SEAT ARMOUR AND A BULLET-PROOF SCREEN. | ladders/spitfire9.md, ARMOUR 0 |
| Mosquito FB.VI | AMMUNITION | 0 | 150 + 500 ROUNDS | 150 ROUNDS FOR EACH CANNON AND 500 FOR EACH BROWNING: ABOUT 14 AND 26 SECONDS OF FIRE. | mosquito6 [4][8] |
| Mosquito FB.VI | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: A BULLET-PROOF WINDSCREEN WITH A DEFLECTOR PLATE AHEAD OF IT, AND SELF-SEALING FUEL TANKS. | ladders/mosquito6.md, ARMOUR 0 |
| Tempest V | AMMUNITION | 0 | 150 + 140 ROUNDS | 150 ROUNDS FOR EACH INNER CANNON AND 140 FOR EACH OUTER ONE, AFDU'S OPERATIONAL LOAD: ABOUT 14 SECONDS OF FIRE. | tempest5 [7] |
| Tempest V | ARMOUR | 1 | ARMOUR, SEALED TANKS | THE REAL FACTORY KIT: 9 MM HEAD AND 6 MM BACK PLATES, A BULLET-PROOF SCREEN AND SELF-SEALING TANKS. | ladders/tempest5.md, ARMOUR 0 |

### Fits every plane shares

Plane-neutral. The rear gunner's two planes have their own entries above (Bf 110C, Ju 87D).

| Plane | Part | Step | Fit name | Insight | Source |
|---|---|---|---|---|---|
| every plane | BOMB SIGHT | 1 | BOMB SIGHT | A FIELD MOD: A SIMPLE SIGHT THAT SHOWS WHERE YOUR BOMBS WILL LAND. WITHOUT IT, YOU JUDGE THE DROP BY EYE. | [AT] |
| every plane | FIRE SUPPRESSION | 1 | FIRE SUPPRESSION | A FIELD MOD: AN ENGINE EXTINGUISHER THAT PUTS A FIRE OUT WITHOUT LEAVING THE ENGINE LIMPING AFTERWARDS. | [AT][DM] |
| every plane | FIRE SUPPRESSION | 2 | SECOND BOTTLE | A FIELD MOD: A SECOND EXTINGUISHER BOTTLE, SO A SECOND ENGINE FIRE CAN BE PUT OUT TOO. | [AT][DM] |
| every plane | AMMUNITION | 1 | LARGER AMMO BOXES | A FIELD MOD: BIGGER BOXES FOR EVERY GUN, SO EACH ONE CARRIES MORE ROUNDS INTO A FIGHT. | [AT] |
| every plane | AMMUNITION | 2 | EXTRA AMMO BOXES | A FIELD MOD: MORE BOXES ON TOP OF THE LARGER ONES, FOR THE LONGEST FIGHTS. | [AT] |
| factory flaps (P-36A, Bf 109B, Gladiator I and every plane after each, the fighters of 1943-45 too) | WING FLAPS | 0 | WING FLAPS | FLAPS CAME FROM THE FACTORY ON THIS PLANE, SO ITS STALL SPEED ALREADY COUNTS THEM. | [AT] |

The ammunition entries give no percentages on purpose: the stats panel shows the numbers, and
`upgrade.ammo_step` is a tuning value.

---

## 4. Lists for the owner

### Names over 21 characters before shortening (18 rows; Hurricane I and Spitfire I share one)

| Plane | Natural name | Length | Shortened to | Length |
|---|---|---|---|---|
| P-36A | `1,050 HP R-1830-17 TWIN WASP` | 28 | `1,050 HP TWIN WASP` | 18 |
| P-36A | `1 x .30 + 1 x .50 BROWNING` | 26 | `1 x .30 + 1 x .50` | 17 |
| P-40B | `1,040 HP ALLISON V-1710-33` | 26 | `1,040 HP ALLISON` | 16 |
| P-40B | `2 x .50 + 4 x .30 BROWNING` | 26 | `2 x .50 + 4 x .30` | 17 |
| P-40E | `1,150 HP ALLISON V-1710-39` | 26 | `1,150 HP ALLISON` | 16 |
| F4F-4 | `1,200 HP R-1830-86 TWIN WASP` | 28 | `1,200 HP TWIN WASP` | 18 |
| P-38F | `2 x 1,325 HP ALLISON V-1710` | 27 | `2 x 1,325 HP ALLISON` | 20 |
| P-38F | `1 x 20 MM HISPANO + 4 x .50` | 27 | `1 x 20 MM + 4 x .50` | 19 |
| Bf 110C | `2 x 1,085 HP DB 601A-1` | 22 | `2 x 1,085 HP DB 601A` | 20 |
| Bf 109F-4 | `1 x MG 151/20 + 2 x MG 17` | 25 | `MG 151/20 + 2 x MG 17` | 21 |
| Fw 190A-3 | `2 x MG 17 + 2 x MG 151/20 + 2 x MG FF` | 37 | `2 x MG 17 + 4 x 20 MM` | 21 |
| Fury I | `2 x VICKERS .303 MK III` | 23 | `2 x VICKERS .303` | 16 |
| Gladiator I | `2 x VICKERS + 2 x LEWIS` | 23 | `2 VICKERS + 2 LEWIS` | 19 |
| Hurricane I, Spitfire I | `8 x BROWNING .303 MK II` | 23 | `8 x BROWNING .303` | 17 |
| Beaufighter I | `2 x 1,500 HP HERCULES XI` | 24 | `2 x 1,500 HP HERCULES` | 21 |
| Beaufighter I | `4 x 20 MM + 6 x BROWNING .303` | 29 | `4 x 20 MM + 6 x .303` | 20 |
| Hurricane IIc | `4 x 20 MM HISPANO MK II` | 23 | `4 x 20 MM HISPANO` | 17 |
| Spitfire Vb | `2 x 20 MM + 4 x BROWNING .303` | 29 | `2 x 20 MM + 4 x .303` | 20 |

### Gaps and weak figures

- **P-26A fuel (weak):** only All-Aero's "52-107 USG" and its tank layout [W7]. No museum or manual figure.
- **Fury I fuel (est.):** "about 50 Imp gal", from two sites seen only through search summaries [W24][W25].
- **Gauntlet II fuel:** 81 gal "at take-off" [8], possibly the Mk I's; no Mk II figure.
- **Ar 65E fuel:** 218 L [W13]; how many tanks is not known.
- **Bf 109B fuel and power:** 235 L and 680 PS come only from German secondary tables [W23], seen through
  a search. Its 670 hp is converted from them; the sources that give hp disagree (635, 661, 720).
- **German engines converted from PS (conv.):** Bf 109B 670, Bf 109E-3 and Bf 110C 1,085, Bf 109F-4
  1,185, Ju 87D 1,380 hp. The Ar 65E's and He 51B's 750 hp and the Fw 190A-3's 1,560 hp are source
  figures. The Bf 110C and Ju 87D have source hp figures that I didn't use; the notes say why, and
  each is marked as an owner check.
- **Rounds estimated in the game already:** P-26A 500, Bf 109B 500, Ju 87D 1,000, the Beaufighter's
  Brownings 1,000 (planes.md and the docs mark them est.).
- **P-12E bombs:** 122 lb each is the 244 lb total [W2][W5] halved; no source names the bomb.
- **Pages read only through search summaries** (blocked or not opened): NMUSAF P-12E [W5], Armed
  Conflicts P-12E [W4], fliegerweb He 51 [W17], German Wikipedia tables [W18][W23], valka.cz and
  migflug Fury [W24][W25], HistoryOfWar P-36C [W29].
- **Insights:** a few rest on the game's own reasoning, not a history source. These are the field
  mods (`[AT]`), the shared fits, and the Ar 65E and He 51B `BOOSTED BMW VI` (marked est.).

### Decided by the owner (2026-12-06)

1. **Commas, and HP everywhere:** applied to every name and insight here; the upgrade labels are in
   section 5.
2. **`TANK` for one-tank planes, `TANKS` otherwise:** kept.
3. **P-40E guns:** step 0 is `6 x .50 BROWNING`.
4. **History fixes:**
   - P-12E bombs are now 2 x 122 lb, and its upgrade is `4 x 122 LB BOMBS`.
   - The He 51B's bombs are `NONE` as built; its step-0 bombs entry is gone, and the C-1 upgrade's
     insight is reworded.
   - The P-12E's `BELLY TANK` and P-36A's `AUXILIARY TANK` are real fits, and both insights say so.

### Settled after the research (owner, 2026-12-06)

- **Engine figures:** the Bf 109B 670 HP, Bf 110C 2 x 1,085 HP and Ju 87D 1,380 HP, as shown.
- **The two Allison labels:** `1,150 HP V-1710 (P-40D)` and `1,325 HP V-1710 (P-40K)`.
- **The Gladiator I's armour:** its doc proposed `ARMOURED WINDSCREEN`, but the game has `SEAT ARMOUR
  PLATE` (F). The insight follows the game.

### Code changed for the decisions (done, 2026-12-06)

- `src/core/planes.cpp`:
  - P-12E `bomb_lb` 116 → 122.
  - He 51B `bomb_lb` 22.05 → 0 and `bombs` 6 → 0.
  - The He 51B's comment, and the P-12E's comment "244 lb of bombs" (already right).
- `src/core/upgrades.cpp`:
  - `fit_bombs`: the P-12E's `t.bomb_lb = 116.0f` → 122.
  - `kTable` labels as in section 5. The P-40E's guns label becomes `6 x .50 BROWNING`.
  - The P-12E's `BELLY TANK` and P-36A's `AUXILIARY TANK` flags `false` → `true`.
- `src/core/fitting.cpp`, `fit_name`: step 0 returns these names in place of `AS BUILT`/`STANDARD`.
  `fit_note` returns these insights.
- `design/planes.md` and `design/aircraft_tree.md`: the P-12E's 2 x 116 lb and the He 51B's 6 x 10 kg,
  and the R/F marks of the two tanks.
- The tests that pin the He 51B's or P-12E's bombs (`tests/test_planes.cpp`, `test_tree.cpp`, the
  hangar tests) may need updating.

---

## 5. Upgrade labels with commas and HP

Every label in `upgrade_info` (`src/core/upgrades.cpp`, `kTable`, all planes) that has a 4-digit
number or a PS figure, in its new form, and the two labels changed by the owner's other decisions.
The limit asked for is 23 characters. Six of today's labels are already 24: `MOTOR CANNON MG FF
(E-2)`, `MG 151/20 OUTBOARD (A-6)`, `ARMOUR GLASS, TANK PLATE`, `52 GAL DROP TANK (P-40C)`, `4 x 20 LB
BOMBS (NIMROD)` and `2 x 250 KG BOMBS (C-4/B)`.

| Plane | Row | Today | New | Length | Source |
|---|---|---|---|---|---|
| P-36A | Engine | `1200 HP ENGINE (P-36C)` | `1,200 HP ENGINE (P-36C)` | 23 | comma only |
| P-40B | Engine | `1150 HP ALLISON (P-40D)` | `1,150 HP V-1710 (P-40D)` | 23 (owner: V-1710) | comma only |
| P-40E | Engine | `1325 HP ALLISON (P-40K)` | `1,325 HP V-1710 (P-40K)` | 23 (owner: V-1710) | comma only |
| F4F-4 | Engine | `1350 HP CYCLONE (FM-2)` | `1,350 HP CYCLONE (FM-2)` | 23 | comma only |
| P-38F | Bombs | `2 x 1000 LB BOMBS` | `2 x 1,000 LB BOMBS` | 18 | comma only |
| Ju 87D | Bombs | `1 x 1000 KG BOMB` | `1 x 1,000 KG BOMB` | 17 | comma only |
| Bf 109F-4 | Engine | `1.42 ATA, 1350 PS` | `1.42 ATA, 1,330 HP` | 18 | 1,350 PS x 0.986 = 1,331, so 1,330 (conv.), bf109f4 [2][3] |
| P-12E | Bombs | `4 x 116 LB BOMBS` | `4 x 122 LB BOMBS` | 16 | the 2 x 122 lb factory load doubled (owner; [W2][W5]) |
| P-40E | Guns (factory row) | `6 x .50 WING GUNS` | `6 x .50 BROWNING` | 16 | owner; p40e [6][16] |

- **The two over 23**, with shorter forms that keep the comma:
  - `1,150 HP V-1710 (P-40D)` (23) or `1,150 HP (P-40D)` (16);
  - `1,325 HP V-1710 (P-40K)` (23) or `1,325 HP (P-40K)` (16).
- **Left alone:** `V-1710-89/91 (P-38H)` (P-38F engine). Its 1710 is part of the engine's designation,
  not a quantity, so it takes no comma.
- **No other label** has a 4-digit number or a PS figure. The figures inside the insights already use
  commas and HP.

---

## Sources

The `design/planes/<id>.md` and `design/planes.md` sources are listed in those files. New for this task:

- [W1] [Air & Space Forces Magazine: The P-12 Comes Home](https://www.airandspaceforces.com/article/0786p12/) (the P-12E's 500 hp at 7,000 ft, 55 gal internal and a 55 gal belly tank, guns in the turtle deck)
- [W2] [Wikipedia: Boeing P-12](https://en.wikipedia.org/wiki/Boeing_P-12) (2 x .30 Browning, 600 rounds a gun; 244 lb of bombs)
- [W3] [Joe Baugher: Boeing P-12](https://www.joebaugher.com/usaf_fighters/p12.html) (the 55 gal tank between the undercarriage legs; the P-12F's 600 hp R-1340-19; up to 700 lb of bombs)
- [W4] [Armed Conflicts: Boeing P-12E](https://www.armedconflicts.com/Boeing-P-12E-t81282) (55-110 US gal; search summary only)
- [W5] [National Museum of the USAF: Boeing P-12E](https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/195996/boeing-p-12e/) (R-1340-17, 500 hp; 244 lb of bombs; the page refuses automated reading, so from a search summary)
- [W6] [Wikipedia: Boeing P-26 Peashooter](https://en.wikipedia.org/wiki/Boeing_P-26_Peashooter) (R-1340-27, 600 hp; guns; 2 x 100 lb or 5 x 31 lb bombs)
- [W7] [All-Aero: Boeing 266 / P-26 / 281 Peashooter](https://all-aero.com/2024/01/05/boeing-266-p-26-281-peashooter/) (P-26A fuel 52-107 US gal, a belly tank and removable 26 gal wing-root tanks; the XP-936's 500 rounds a .30; the P-26B's fuel injection)
- [W8] [Joe Baugher: Boeing P-26A](https://www.joebaugher.com/usaf_fighters/p26_2.html) (500 hp at 7,500 ft; guns in the fuselage sides firing through the cylinder banks)
- [W9] [Wikipedia: Curtiss P-36 Hawk](https://en.wikipedia.org/wiki/Curtiss_P-36_Hawk) (R-1830-17, 1,050 hp; one .30 and one .50)
- [W10] [HistoryOfWar: Curtiss P-36A](https://www.historyofwar.org/articles/weapons_curtiss_P-36A.html) (1,050 hp; guns; no bombs)
- [W11] [Parametric Analysis of WWII Aircraft: Curtiss H-75/P-36](https://www.mnvdet.com/PAOWWIIACWTS/Curtiss_H-75_P-36.html) (P-36A fuel: wing tanks 105 gal, fuselage 58, total 163)
- [W12] [WarDrawings: Curtiss P-36A Hawk data](http://www.wardrawings.be/WW2/Files/2-Airplanes/Allies/1-USA/01-Fighters/P-36AHawk/Data/P-36A.htm) (.50 200 rounds, .30 500; 320 L internal plus a 182 L optional tank; the P-36C's wing .30s; later underwing racks for 45 kg bombs)
- [W13] [Wikipedia: Arado Ar 65](https://en.wikipedia.org/wiki/Arado_Ar_65) (BMW VI 7.3z, 750 hp take-off and 500 continuous; 218 L; 2 x MG 17, 500 rpg; the 65E without the 65D's bomb magazine)
- [W14] [Warbirds Resource Group: Ar 65](https://warbirdsresourcegroup.org/LRG/ar65.html) (BMW VI 7.3, 750 hp; the 65E's removed magazine of six 10 kg bombs)
- [W15] [Wikipedia: Heinkel He 51](https://en.wikipedia.org/wiki/Heinkel_He_51) (BMW VI 7.3Z, 750 hp; 2 x MG 17, 500 rpg; 6 x 10 kg bombs, "C-1/C-2 ground attack variants only")
- [W16] [HistoryOfWar: Heinkel He 51](https://www.historyofwar.org/articles/weapons_heinkel_he_51.html) (the B-1's 170 L drop tank; the C-1's 50 kg bombs; outclassed by the I-15 in Spain, moved to ground attack)
- [W17] [Fliegerweb: Heinkel He 51](https://fliegerweb.com/de/lexicon/Geschichte/Heinkel+He+51-783) (the 210 L tank under the cockpit; search summary only)
- [W18] [Wikipedia (de), via Wikiwand: Heinkel He 51](https://www.wikiwand.com/de/Heinkel_He_51) (210 L internal, 170 L extra tank, in a table headed He 51 C; search summary only)
- [W19] [Wikipedia: Messerschmitt Bf 109 variants](https://en.wikipedia.org/wiki/Messerschmitt_Bf_109_variants) (the B-1's 670 PS Jumo 210D and two-blade propeller)
- [W20] [Warbirds Resource Group: Bf 109B specifications](https://warbirdsresourcegroup.org/LRG/luftwaffe_messerschmitt_bf109b_specifications.html) (Jumo 210D 635 hp; 2 MG 17 over the engine, one through the hub)
- [W21] [HistoryOfWar: Messerschmitt Bf 109B](https://www.historyofwar.org/articles/weapons_bf_109B.html) (Jumo 210D, 720 hp at take-off; two MG 17 over the cowling)
- [W22] [HistoryOfWar: Messerschmitt Bf 109C](https://www.historyofwar.org/articles/weapons_bf_109C.html) (the C-1's 700 hp fuel-injected Jumo 210Ga; four MG 17, 500 rpg fuselage, 420 wing)
- [W23] [Wikipedia (de), via Wikiwand: Messerschmitt Bf 109](https://www.wikiwand.com/de/Messerschmitt_Bf_109) and [Fliegerhorst Oldenburg: Me 109 (PDF)](https://fliegerhorst-oldenburg.de/wp-content/uploads/2019/07/Me_109.pdf) (Bf 109B: 680 PS, 235 L; search summary only)
- [W24] [valka.cz: Hawker Fury Mk.I](https://www.valka.cz/Hawker-Fury-Mk-I-t39719) (about 227 L, about 50 Imp gal; search summary only)
- [W25] [migflug: Hawker Fury](https://migflug.com/aircraft/hawker-fury/) (a main fuselage tank and a gravity tank, about 227 L; search summary only)
- [W26] [3 Squadron RAAF Association: the Gauntlet](https://3sqnraafasn.net/subpages/gauntlet.htm) (the same page as gauntlet2 [8]: "a take-off fuel load of 81 gallons")
- [W27] [3 Squadron RAAF Association: Gloster Gladiators](http://www.3sqnraafasn.net/subpages/gladiator.htm) ("a main tank and a gravity tank ... 64 gallons and 20 gallons", from Poolman, 1954)
- [W28] [Pilotfriend: Bristol Beaufighter](http://www.pilotfriend.com/photo_albums/timeline/ww2/Bristol%20Beaufighter.htm) (the same page as beaufighter1 [6]: "550 Imperial gallons (2500 litres) in four fuel tanks")
- [W29] [HistoryOfWar: Curtiss P-36C](https://www.historyofwar.org/articles/weapons_curtiss_P-36C.html) (the P-36C's 1,200 hp R-1830-17 and two wing .30s; search summary only)
