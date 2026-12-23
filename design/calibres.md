# New gun calibres: 23, 30, 37 and 57 mm (issue #265)

Research by `wof-plane`, 2026-12-06. **Approved and built** (PR #266): the owner's decisions
below replace the proposals where they differ; the rest of the file is the research behind them.
Bracketed numbers are the sources at the end. "Est." means estimated, and "weak" means the figure comes
from a forum, a blog or a game's page.

## Owner's decisions (2026-12-06)

| Calibre | Gun | Damage a hit | Speed (u/s) | Life (s) | Tracers |
|---|---|---|---|---|---|
| Cannon23 | Madsen 23 mm (est.: forum figures) | 9 | 283 | 0.8 | one in three |
| Cannon30 | MK 108 | 13 (by its explosive, not the weight rule's 11) | 196 | 1.0 | one in three |
| Cannon30L | MK 101 | 11 | 356 | 0.8 | one in three |
| Cannon37 | BK 3,7 (HE/AP) | 14 | 314 | 0.8 | every round |
| Cannon57 | Molins 6-pdr | 23 | 346 | 0.8 | every round |

- The 30 mm is two calibres, both reading "30mm".
- The 37 and 57 mm fire every round as a tracer (`CalibreParams::all_tracers`, new), which settles
  the tracer and "For the owner to decide" questions below.

## How today's calibres are set

| Calibre | Damage a hit | Round speed (u/s, on top of the plane's) | Life (s) | Reach (speed x life, u) |
|---|---|---|---|---|
| Rifle (.30, .303, 7.92 mm) | 1 (3.5 since #429) | 360 | 0.8 | 288 |
| Heavy (.50, 13 mm) | 2.5 (6 since #429) | 380 | 0.9 | 342 |
| 20 mm | 8 | 340 | 0.8 | 272 |
| 40 mm (the Hurricane IID's Vickers S) | 18 | 221 | 1.0 | 221 |

- **Damage (the flak rule, design/planes.md, "Light-cannon hits (est.)"):** the 20 mm's 8 scaled by
  the cube root of the shell's weight, against about 0.12 kg: `damage = 8 x (w / 0.12 kg)^(1/3)`.
  - **The 40 mm:** 3 lb is 1.361 kg, so 8 x (11.34)^(1/3) = 8 x 2.247 = 17.97, which gives **18**.
  - `design/planes/hurricane2c.md` words it as "3 lb against about 0.29 lb". Strictly, that gives
    17.4. The built 18 matches 0.12 kg (0.265 lb), so this file uses 0.12 kg throughout.
- **Speed (the 40 mm's rule, `hurricane2c.md`, the owner's answers of 2026-12-05):** the 20 mm's 340
  scaled by the gun's muzzle velocity against the Hispano's 2,880 ft/s: `speed = 340 x v / 2,880 ft/s`.
  The 40 mm: 340 x 1,870 / 2,880 = 220.8, which gives **221**.
- **Life:** 0.8 s for the rifle-calibre guns and the 20 mm, 0.9 for the .50, and 1.0 for the 40 mm.
  Nothing written down gives the 40 mm's reason. I read it as "a slow round lives 1.0 s so that it
  still reaches about 200 u", and propose the same rule here:
  - a slow round (muzzle velocity well under the 20 mm's, so the 40 mm and the MK 108) lives 1.0 s;
  - every other cannon lives 0.8 s.
- **Where a calibre appears in the code** (all of it is the main session's wiring):
  - its damage, speed and life: `CalibreParams`, in `WeaponParams::calibres` (`core/weapons.hpp`);
  - its tuning keys, `calibre.<name>.damage`, `.speed_u_s` and `.life_s`, indexed by the enum
    (`core/tuning.cpp`). New keys bump `kTuningFormat`.
  - **The enum:** `Calibre` and `kCalibres` (`core/planes.hpp`).
  - **The name** (`calibre_name`, `core/planes.cpp`): `gun_label` (`core/units.hpp`) passes every
    calibre but the rifle straight through, to the dashboard's round counter (`game/main.cpp`) and to
    the hangar's gun line (`game/hangar_view.cpp`).
  - **The dashboard's round counter** has room for 3 calibres (`PanelState::ammo`, an array of 3,
    `core/dashboard.hpp`). No ladder fit that uses a new calibre carries more than 3 fixed-gun
    calibres:
    - P-36A GUNS 4: .30, .50 and 23 mm;
    - Bf 109G-6 GUNS 3: 20 mm, 13 mm and 30 mm;
    - Bf 110C GUNS 1: 7.92 mm, 20 mm and 30 mm (MK 101);
    - Fw 190A-8 GUNS 2: 13 mm, 20 mm and 30 mm.
  - **Tracers:** one round in `weapon.tracer_every` (3) per gun is a tracer, or every round when the
    fit sets `GunSpec::tracer` (`core/weapons.cpp`). Every calibre's tracer is drawn the same way, as a
    7 u streak (`game/main.cpp`). (Before #266 no calibre had its own tracer setting; `CalibreParams::all_tracers` is it now.)
  - **Lead:** the enemy pilots (`core/ai.cpp`) and auto-targeting (`core/targeting.cpp`) lead with
    the speed of the calibre of `guns[0]` only.
  - **Sound:** there are no gun sounds yet (v0.3, #211; design/sound.md). The sound notes below are for
    `wof-sound` when it gets there.

## 23 mm: the Madsen (P-36A GUNS 4, the XP-36F)

| Real data | Value | Source |
|---|---|---|
| The gun | the Danish 23 mm Madsen, a 20 mm Madsen built for a necked-out 23 mm round | [16] |
| Cartridge | 23 x 106 mm (named by collectors, with no figures) | [17] (weak) |
| On the XP-36F | P-36A 38-172, a 23 mm Madsen in a fairing under each wing, with the cowl .30 and .50 kept; 6,850 lb, 265 mph; soon taken off. No rounds or rate | [18] |
| Shell weight | **175 g** (weak) | [17], a forum seen only through a search summary |
| Muzzle velocity | **730 m/s** (weak); 720 m/s in another forum, with no source given | [17] |
| Rate | not printed for the 23 mm. The 20 mm Madsen: 400 rounds a minute cyclic, 250 practical | [16] |
| Rounds | not printed. The 20 mm Madsen took 10, 15 or 60-round magazines | [16] |
| Other users | a twin 23 mm Madsen nose on the Fokker G.I prototype [19]; some Siamese Hawk 75Ns (forums only) | [19], [17] |

- **No reliable source gives the 23 mm Madsen's shell or velocity.** The 175 g and 730 m/s may even be
  borrowed from the Soviet 23 x 115 mm round (the search summary's warning). A Madsen reference such
  as Jessen's book would settle it; none is online.
- **The damage is robust anyway:** any shell from 150 g to 200 g gives 8.6 to 9.5 by the rule, so **9**.

## 30 mm: the MK 108 (Bf 109G-6 GUNS 2, 3 and 4; Fw 190A-8 GUNS 2; Fw 190D-9 GUNS 1; Bf 110C GUNS 5)

| Real data | Value | Source |
|---|---|---|
| Cartridge | 30 x 90 mm RB, a steel case | [1][2] |
| Shell | the mine shell (Minengeschoss), **330 g**, with 85 g of RDX; the mine shell and the HE-incendiary were the two loads used in service | [1][2] |
| Muzzle velocity | **500 m/s** [1]; **505 m/s** [2] | [1][2] |
| Rate | **650 rounds a minute** (infobox); 600-850 by variant (text); the MK 108A 850 (no citation) | [1]; 600-650 in [2] |
| Effect | about **four hits** to down a B-17 or B-24, against **15 to 20** for the MG 151/20 (18 g of HE in a 92 g shell) | [1] |
| Sound | "distinctive heavy pounding sound": Allied aircrews called it the "pneumatic hammer" | [1] |
| Rounds as fitted | the K-4's hub gun 65 [20]; the Fw 190A-8/R2's outer guns 55 each, 650 a minute [21] (weak, but agrees with the ladder's own sources); the rest are the ladders' own sources (below) | [20][21] |

## 30 mm: the MK 101 (Bf 110C GUNS 1, the C-6)

| Real data | Value | Source |
|---|---|---|
| Cartridge | 30 x 184 mm B, a steel case: the MK 103's cartridge, not the MK 108's | [3][5] |
| Shell | **330 g**, typical (HE and HE-incendiary 330 g [5]); a tungsten-cored AP round of **450 g** [5] | [2][5] |
| Muzzle velocity | **920 m/s** [2]; 900 m/s [3][5]; 960 m/s [4]. The MK 103's HE was loaded down and lost about 100 m/s against the MK 101's [6] (the MK 103: HE/M 330 g at 860 m/s, APCR 355 g at 940 m/s [6]) | [2][3][4][6] |
| Rate | **230-260 rounds a minute** [3][5]; 230-250 [4]; 230 [2] | [2][3][4][5] |
| Feed | 10-round (early) or 30-round box magazines | [3][4][5] |
| Weight | 139 kg [3][5]; 180 kg [2] | |
| Users | mainly the Hs 129, from late 1941; the He 177A-1/U2; the Bf 110 C-6 and Do 217 E-2/R5 [5]. No source online gives a round count for the Bf 110 C-6 | [3][5] |

## 30 mm: one calibre or two?

**Two calibres. They hit alike but fly very differently.**

- **The same damage:** both guns' main shell weighs 330 g [2][5], so both are **11** by the rule.
  - The MK 101 is heavier only in its AP round: 450 g [5], which would be 12.
  - The brief's "heavier shell" holds only for that AP round. The HE shells weigh the same.
- **Very different speeds:** the MK 101's 920 m/s [2] is 1.8 times the MK 108's 505 m/s:
  - the MK 101 at **356 u/s**, faster than the 20 mm;
  - the MK 108 at **196 u/s**, slower than the 40 mm.
  - One value set would fly the MK 101's rounds at the MK 108's 196 u/s, the slowest round in the game,
    for one of the fastest guns. It would also break their lead. On the Bf 110C, `guns[0]` is the
    MG 17 entry, so the pilots and auto-targeting lead with the rifle round's 360 u/s. That's right for
    a 356 u/s MK 101 and badly wrong for a 196 u/s one.
- **Suggested:** two enum entries, for example `Cannon30` (the MK 108) and `Cannon30L` (the MK 101's
  long 30 x 184 B). Both read "30mm". No ladder fit carries both, so no plane would show two "30mm"
  counters.
- **The owner's call:** the Bf 110C ladder writes GUNS 1 as `Cannon30 (new)`, the MK 108's calibre
  (below).

## 37 mm: the BK 3,7 (Bf 110C GUNS 4, the G-2/R1; Ju 87D GUNS 3, the Ju 87G)

| Real data | Value | Source |
|---|---|---|
| The gun | the 3.7 cm Flak 18 adapted for aircraft; 37 x 263 mm B | [7][9] |
| Shells | HE **640 g** [7], 645 g at **820 m/s** [8]; AT (AP) **680 g** [7], 685 g at **770 m/s** [8]; tungsten-cored APCR **405 g** [7]; the Flak 18's shells 623-659 g [9] | [7][8][9] |
| Muzzle velocity | 800-1,140 m/s across the types [7]; 770-840 m/s for the Flak 18 [9]; **810 m/s**, averaged across the types, with an average shell of **660 g** [2] | [2][7][8][9] |
| Rate | **160 rounds a minute** | [7][8][9] |
| Feed | 6-round clips [9]; **12-round magazines** in the self-contained pods [7]; each Ju 87G pod "loaded with two six-round magazines" [10] | [7][9][10] |
| The Ju 87G's ammunition | "armour-piercing tungsten carbide-cored ammunition" | [10] |
| The Bf 110's | **72 rounds** in a store in the lower cockpit (the R kits of the G-4) [8]; 72 in 6-round magazines loaded by the gunner (the G-2/R1) [11] (weak, a game's page) | [8][11] |

- **Which shell to use:** HE and AP give 14 by the rule; the APCR 12 (arithmetic below).
  - **Proposed: the HE and AP shells, 14 a hit and 314 u/s**, from the 660 g and 810 m/s average [2].
    One calibre then serves both fits, since the Bf 110G-2/R1 fired HE against bombers as well as AP at
    tanks. It also matches the game's 37 mm flak (14) and the Bf 110C ladder's estimate (14).
  - **The alternative, the Ju 87G's tungsten APCR:** 12 a hit, at up to 1,140 m/s [7], which is
    441 u/s, the fastest round in the game.
    - The weight rule undervalues a tungsten core, which is light but deadly against armour.
    - The 40 mm precedent took the shell the gun really fired (the 3 lb AP shot).

## 57 mm: the Molins 6-pounder (Mosquito FB.VI GUNS 2, the FB.XVIII "Tsetse")

| Real data | Value | Source |
|---|---|---|
| The gun | QF 6-pdr Class M Mk I with the Molins Auto Loader Mk III, based on the long-barrelled (50-calibre) 6-pounder; it "fired solid shot" | [12] |
| Shot | AP Mks 1-7, **2.86 kg (6 lb 5 oz)**; APC Mk 8T the same weight; APCBC Mk 9T 3.23 kg; HE about 3 kg (all from the general 6-pounder table) | [12] |
| Muzzle velocity | AP from the 50-calibre gun **892 m/s (2,930 ft/s)** [12]; 2,950 ft/s [15] (weak) | [12][15] |
| Rate | "a cyclic rate of fire of about **55 rounds per minute**" [12]; about 55 a minute automatic [14] (seen only through a search summary); in use, bursts of 3 or 4 "at around one a second" [15] (weak) | [12][14][15] |
| Rounds | **25** [13][15]; **21** [12]; 24 in one source (a search summary, not traced) | [12][13][15] |
| Fit | it replaced the four Hispanos; the .303s were kept to aim it [13]; dived at 30° from 5,000 ft to within 1,800 yd [13] | [13] |

- **Shot and velocity:** the gun fired AP shot, which [12] states. [15]'s "HE with an armour-piercing
  nose" is a blog's. So the proposal uses the AP shot's 2.86 kg and the 50-calibre gun's 2,930 ft/s.

## Proposed values

Today's 20 mm and 40 mm are shown for comparison.

| Calibre (suggested enum) | Guns | Readout | Damage a hit | Speed (u/s) | Life (s) | Reach (u) | Tracers | Suggested tuning keys |
|---|---|---|---|---|---|---|---|---|
| 20 mm (`Cannon20`, today) | | `20mm` | 8 | 340 | 0.8 | 272 | 1 in 3 | `calibre.cannon.*` |
| 40 mm (`Cannon40`, today) | | `40mm` | 18 | 221 | 1.0 | 221 | 1 in 3 | `calibre.cannon40.*` |
| **23 mm** (`Cannon23`) | Madsen | `23mm` | **9** (est.) | **283** (est.) | **0.8** | 226 | 1 in 3 | `calibre.cannon23.*` |
| **30 mm** (`Cannon30`) | MK 108 | `30mm` | **11** | **196** | **1.0** | 196 | 1 in 3 | `calibre.cannon30.*` |
| **30 mm, long** (`Cannon30L`) | MK 101 | `30mm` | **11** | **356** | **0.8** | 285 | 1 in 3 | `calibre.cannon30l.*` |
| **37 mm** (`Cannon37`) | BK 3,7 | `37mm` | **14** | **314** | **0.8** | 251 | 1 in 3 | `calibre.cannon37.*` |
| **57 mm** (`Cannon57`) | Molins 6-pdr | `57mm` | **23** | **346** | **0.8** | 277 | 1 in 3 | `calibre.cannon57.*` |

- **Readout:** every new name is four characters, like "20mm" and "40mm", so it fits the counter's
  label and the hangar's line ("2 x 30mm").
- **Enum order:** appending the new entries after `Cannon40` keeps today's indices. Order doesn't
  matter to a kept `tuning.txt`, which stores keys by name.
- **Tracers:** the one-in-three cadence is the 40 mm's own: the IID's Vickers S rounds use it, and only
  its aiming .303s are all tracer. At a slow rate it leaves long gaps between tracers:
  - the 57 mm (55 a minute): one every 3.3 s;
  - the BK 3,7 (160): one every 1.1 s;
  - the MK 101 (245): one every 0.7 s.
  - **An option for the owner:** `GunSpec::tracer` on the 37 and 57 mm fits, so each heavy shot shows.
    That's a choice for how it reads on screen, not a researched fact.
- **The aiming guns:** like the IID's, the FB.XVIII's .303s were kept to aim the big gun [13]. No source
  says they were loaded with all tracer, so whether its fit sets `GunSpec::tracer` on them is the
  owner's call, as it was for the IID.

## The arithmetic

**Damage:** `8 x (w / 0.12)^(1/3)`, with w in kg.

| Shell | w (kg) | w / 0.12 | Cube root | x 8 | Proposed |
|---|---|---|---|---|---|
| 23 mm Madsen (est., weak) | 0.175 | 1.458 | 1.134 | 9.07 | **9** |
| (23 mm, at 150 g and 200 g) | 0.150 / 0.200 | 1.250 / 1.667 | 1.077 / 1.186 | 8.62 / 9.49 | 9 |
| MK 108 mine shell | 0.330 | 2.750 | 1.401 | 11.21 | **11** |
| MK 101 HE | 0.330 | 2.750 | 1.401 | 11.21 | **11** |
| (MK 101 tungsten AP) | 0.450 | 3.750 | 1.554 | 12.43 | 12 |
| BK 3,7 average [2] | 0.660 | 5.500 | 1.765 | 14.12 | **14** |
| (BK 3,7 HE 645 g; AP 685 g) | 0.645 / 0.685 | 5.375 / 5.708 | 1.752 / 1.787 | 14.01 / 14.30 | 14 |
| (BK 3,7 tungsten APCR) | 0.405 | 3.375 | 1.500 | 12.00 | 12 |
| 57 mm AP shot, 6 lb 5 oz | 2.86 | 23.83 | 2.878 | 23.02 | **23** |
| (57 mm, 6 lb even; APCBC 3.23 kg) | 2.722 / 3.23 | 22.68 / 26.92 | 2.831 / 2.997 | 22.64 / 23.98 | 23 / 24 |
| (check: the 40 mm, 3 lb) | 1.361 | 11.34 | 2.247 | 17.97 | 18 (as built) |
| (check: the US 37 mm flak) | 0.61 | 5.083 | 1.719 | 13.76 | 14 (as built) |

**Speed:** `340 x v / 2,880`, with v in ft/s (1 m/s = 3.281 ft/s).

| Gun | v | ft/s | Speed (u/s) | Proposed |
|---|---|---|---|---|
| 23 mm Madsen (est., weak) | 730 m/s | 2,395 | 282.7 | **283** (279 at 720 m/s) |
| MK 108 | 505 m/s [2] | 1,657 | 195.6 | **196** (194 at [1]'s 500 m/s) |
| MK 101 | 920 m/s [2] | 3,018 | 356.3 | **356** (349 at 900 m/s, 372 at 960) |
| BK 3,7 | 810 m/s [2] | 2,657 | 313.7 | **314** (318 at HE's 820, 298 at AP's 770, 441 at APCR's 1,140) |
| 57 mm, AP from the 50-calibre gun | 2,930 ft/s [12] | 2,930 | 345.9 | **346** (348 at 2,950 ft/s) |
| (check: the 40 mm) | 1,870 ft/s | 1,870 | 220.8 | 221 (as built) |

**Life:** 1.0 s for the slow round (the MK 108, as the 40 mm), 0.8 s for the rest (as the 20 mm).
Reach is speed x life: 283 x 0.8 = 226; 196 x 1.0 = 196; 356 x 0.8 = 285; 314 x 0.8 = 251; 346 x 0.8 = 277.

## Damage a second on the ladder fits (a check)

These use the game's damage table and the proposed values. They agree with every estimate the
ladders printed.

| Fit | Sum | Damage a second | The ladder's estimate |
|---|---|---|---|
| P-36A GUNS 4 (2 x 23 mm) | .30 1,000/60 x 1 + .50 600/60 x 2.5 + 2 x 400/60 x 9 | **162** | "waits on the 23 mm" (148 as a 20 mm; step 3 is 117) |
| Bf 109G-6 GUNS 2 (hub MK 108) | 650/60 x 11 + the MG 131 pair 1,500/60 x 2.5 | 182 | 182 |
| Bf 110C GUNS 1 (MK 101) | the MG 17s 80 + the MG FF 141.3 + 245/60 x 11 | 266 | 266 |
| Bf 110C GUNS 4 (BK 3,7) | the MG 17s 80 + 160/60 x 14 | 117 | 117 |
| Bf 110C GUNS 5 (2 x MK 108) | 1,300/60 x 11 + the MG FF 141.3 | 380 | 379 |
| Ju 87D GUNS 3 (2 x BK 3,7) | 2 x 160/60 x 14 | 75 | none (the D-1's MG 17s: 40) |
| Mosquito GUNS 2 (57 mm) | 55/60 x 23, plus the .303s (4 x 1,150/60 x 1 = 77) | 21 from the gun, 98 in all | "about 22 a hit" |

## Sound notes for `wof-sound`

The guns' real rates set the rhythm, since a sound plays for each round fired. The 40 mm, at 100 a
minute, sits between the BK 3,7 and the 57 mm.

- **23 mm Madsen** (400 a minute, about 7 a second): a steady, chunky chug, a little slower and deeper
  than the 20 mm, with a medium crack.
- **MK 108** (650 a minute, about 11 a second): a deep, heavy pounding, fast and even, like a
  jackhammer: the "pneumatic hammer" of Allied crews [1]. Its 500 m/s is still faster than sound, but
  it comes from a short barrel and a light charge, so each shot is a thud first and a crack second.
  Mostly low and mid frequencies, with less high crack than the 20 mm.
- **MK 101** (about 245 a minute, 4 a second): slow, heavy cracks from a long, high-velocity barrel.
  Each shot stands alone: a sharp crack over a big low thump, harder-edged than the MK 108.
- **BK 3,7** (160 a minute, under 3 a second, fed in 6-round clips): slow, heavy bangs, each with a
  recoil thump and a longer tail. The deepest of the automatic guns.
- **57 mm Molins** (about 55 a minute, just under one a second, fired in bursts of 3 or 4 [15]): a
  single big report each time, a deep boom with a long decay. The biggest gun in the game. A short
  mechanical clank of the auto-loader between shots would fit.

## The ladders' rates and rounds against this research

**Rates and rounds: all agree.** Where sources disagree, the ladders already note it.

| Ladder fit | The ladder | The research | Agrees? |
|---|---|---|---|
| P-36A GUNS 4, 23 mm Madsen | 400 a minute (est., the 20 mm Madsen's), 60 rounds (est., its largest magazine) | no printed rate or rounds for the 23 mm; the 20 mm Madsen: 400 cyclic, 10/15/60-round magazines [16] | yes (both still est.) |
| Bf 109G-6 GUNS 2, hub MK 108 | 650, 65 (60 in one source) | 650 [1]; 65 for the K-4's hub gun [20] | yes |
| Bf 109G-6 GUNS 3 and 4 | 650, 45 (the K-6's wing guns; est. for the gondolas) | 650 [1] | yes |
| Fw 190A-8 GUNS 2 | 650, 55 | 650, 55 [21] | yes |
| Fw 190D-9 GUNS 1 | 650, 55 (est.), 500 m/s | 650, 500 m/s [1] | yes |
| Bf 110C GUNS 5, 2 x MK 108 | 1,300 (2 x 650), 255 (135 + 120) | 650 a gun [1] | yes |
| Bf 110C GUNS 1, MK 101 | 245 (230-260), 60 (est., from a game maker's article) | 230-260 [3][5], 230-250 [4], 230 [2]; 10- or 30-round boxes [3] (60 would be two 30-round boxes) | yes (the rounds are still est.) |
| Bf 110C GUNS 4, BK 3,7 | 160, 72 (66 in one table) | 160 [7][8]; 72 [8][11] | yes |
| Ju 87D GUNS 3, 2 x BK 3,7 | 160, 12 a gun | 160 [7]; 12-round pod magazines [7], two 6-round magazines a pod [10] | yes |
| Mosquito GUNS 2, 57 mm | about 55, 25 (21 or 24 elsewhere) | about 55 [12][14]; 25 [13][15], 21 [12] | yes |

**Mismatches, all outside rates and rounds:**

1. **Bf 110C GUNS 1 gives the MK 101 the MK 108's calibre** (`Cannon30 (new)`). By speed they need
   separate calibres (above). If the owner agrees, GUNS 1's calibre becomes the MK 101's own.
2. **Bf 109G-6 GUNS 2's text says "ABOUT FOUR HITS TO DOWN A HEAVY BOMBER"** (from [1]).
   - **In the game:** at 11 a hit, four hits are 44 damage. That's enough for one enemy bomber engine
     (37.5 HP), but not its tail (60), a wing (100) or the fuselage (160) (design/planes.md, Damage).
   - **The rule's limit:** it goes by weight (330 g against 0.12 kg, 1.4 times the 20 mm). Real
     reports put the mine shell at 4 or 5 times the 20 mm's effect (4 hits against 15-20 [1]).
   - **The owner chooses:**
     - keep the rule's **11** and reword the description;
     - or give the mine shell more. The hit ratio gives 8 x 17.5 / 4 = 35 a hit, which would make
       one hub MK 108 do about 380 a second. The cube root of the HE (85 g against the MG 151/20's
       18 g [1]) gives 8 x 4.72^(1/3) = 13.
3. **Mosquito GUNS 2:**
   - **"About 22 a hit":** that used 0.29 lb (0.13 kg) for the 20 mm. With the 0.12 kg the 40 mm's
     18 matches, it is **23**.
   - **"Weak against planes":** the 40 mm's speed rule makes the 57 mm a fast round (346 u/s, faster
     than the 20 mm), unlike the slow 40 mm. Its weakness against planes would come only from its rate
     and rounds: 21 damage a second, 25 rounds.
4. **Ju 87D GUNS 3:**
   - **The pods' ammunition:** they carried tungsten-cored AP [10]. The proposed 37 mm values come
     from the HE and AP shells, the Bf 110's load, so they fit the Ju 87G less closely (the 37 mm
     question, below).
   - **Its note:** "the 40 mm is 18 a hit, 221 u/s" was a placeholder. It is superseded by these
     values.
5. **Small ones:**
   - **The MK 108's speed:** `fw190a8.md` says about 195 u/s, `bf109g6.md` about 196. 505 m/s gives
     195.6, so 196.
   - **The 72-round store:** [8] gives it for the Bf 110G-4's R kits, not the G-2/R1 that the ladder
     names. [11] gives 72 for the G-2/R1 (weak).

## For the owner to decide

1. **The 30 mm:** two calibres (proposed: the MK 108 at 196 u/s and 1.0 s, the MK 101 at 356 u/s and
   0.8 s, both 11 a hit, both "30mm"), or one value set for both.
2. **The MK 108's mine shell:**
   - the rule's 11, with Bf 109G-6 GUNS 2's "four hits" text reworded;
   - or a higher value for its real effect: 13 by its HE, 35 by the hit ratio.
3. **The 37 mm's shell:** HE and AP (proposed: 14 a hit, 314 u/s), or the Ju 87G's tungsten APCR
   (12, 441 u/s).
4. **The 57 mm's speed:**
   - keep the 40 mm's rule, 346 u/s, a fast round;
   - or slow it by choice, for example to the 20 mm's 340 or below, so that it plays "weak against
     planes" as the 40 mm does.
5. **The 57 mm's damage:** 23 (proposed, the 0.12 kg the 40 mm's 18 uses), or the Mosquito ladder's 22.
6. **The 23 mm's figures:** they rest on forums only (175 g, 730 m/s). Take them as est. (9 a hit,
   283 u/s), or set the speed by choice. The 9 holds for any shell from 150 g to 200 g.
7. **Round life:** the proposed rule is 1.0 s for a slow round and 0.8 s for the rest. Alternatively,
   the 57 mm could get a longer life for its long-range attacks (1.0 s: a reach of 346 u, about the
   .50's 342).
8. **Tracers on the 37 and 57 mm:** one in three (proposed, as the 40 mm), or every round
   (`GunSpec::tracer` in their fits).
9. **Rounds where sources disagree:** the ladders already chose. The 57 mm: 25 (21 in [12]). The
   Bf 110's BK 3,7: 72 (66 in one game table). The MK 101: 60 (est.).

## Sources

1. [Wikipedia: MK 108 cannon](https://en.wikipedia.org/wiki/MK_108_cannon) (30 x 90 RB; the 330 g shell with 85 g of RDX; 500 m/s; 650 a minute, 600-850 by variant; four hits to down a B-17 or B-24 against 15-20 for the MG 151/20, 18 g of HE in a 92 g shell; the "pneumatic hammer")
2. [E. Gustin and A. Williams, The WWII Fighter Gun Debate: the guns' parameters](https://www.oocities.org/CapeCanaveral/Hangar/8217/fgun/fgun-pe.html) (MK 108 330 g, 505 m/s, 600-650 a minute; MK 101 330 g, 920 m/s, 230; MK 103 330 g, 860 m/s; BK 3,7 660 g, 810 m/s, 160; Hispano Mk II 130 g, 880 m/s; MG 151/20 105 g, 725 m/s; MG FF 134 g, 600 m/s. Its shell weights and velocities are averages across a gun's ammunition, or typical values)
3. [Wikipedia: MK 101 cannon](https://en.wikipedia.org/wiki/MK_101_cannon) (30 x 184 B; 230-260 a minute; 900 m/s; 10- or 30-round box magazines; 139 kg; the Hs 129 from late 1941, the He 177A-1/U2)
4. [Warbirds Resource Group: MK 101](https://warbirdsresourcegroup.org/LRG/mk101.html) (230-250 a minute; 960 m/s; 10- or 30-round boxes)
5. [Armed Conflicts (valka.cz): MK 101](https://www.armedconflicts.com/-t179754) (900 m/s; 230-260 a minute; tungsten-cored AP 450 g, HE and HE-incendiary 330 g; the Bf 110 C-6, Do 217 E-2/R5, Hs 129 B-1 and He 177 A-1/U2 as users)
6. [Wikipedia: MK 103 cannon](https://en.wikipedia.org/wiki/MK_103_cannon) (HE/M 330 g at 860 m/s, APCR 355 g at 940 m/s; its HE loaded down, about 100 m/s slower than the MK 101's)
7. [Wikipedia: BK 3,7](https://en.wikipedia.org/wiki/BK_3,7) (from the 3.7 cm Flak 18; 37 x 263 B; APCR 405 g, HE 640 g, AT 680 g; 800-1,140 m/s; 160 a minute; 12-round magazines in the pods)
8. [Aviation of World War II: BK 3,7](https://airpages.ru/eng/lw/bk37.shtml) (160 a minute; fragmentation shell 645 g at 820 m/s, AP 685 g at 770 m/s; the Bf 110G-4's R kits: a 72-round store in the lower cockpit; the Ju 87G-1 and G-2: two guns in containers)
9. [Wikipedia: 3.7 cm Flak 18/36/37/43](https://en.wikipedia.org/wiki/3.7_cm_Flak_18/36/37/43) (shells 623-659 g; 770-840 m/s; 160 a minute cyclic; 6-round clips; the BK 3,7 on the Ju 87G, Ju 88P and Hs 129 B-2/R3)
10. [Wikipedia: Junkers Ju 87](https://en.wikipedia.org/wiki/Junkers_Ju_87) (the G's pods "each loaded with two six-round magazines of armour-piercing tungsten carbide-cored ammunition")
11. [IL-2 Sturmovik museum: Bf 110 G-2](https://il2sturmovik.com/museum/fighters/bf-110-g-2) (the R1's BK 3,7, 72 rounds in 6-round magazines loaded by the gunner; a game's page, seen through a search summary; weak)
12. [Wikipedia: Ordnance QF 6-pounder](https://en.wikipedia.org/wiki/Ordnance_QF_6-pounder) (the Tsetse's Class M Mk I with Auto Loader Mk III, about 55 a minute cyclic, 21 rounds, the 50-calibre gun, solid shot; AP Mks 1-7 2.86 kg at 892 m/s (2,930 ft/s) from the 50-calibre gun; APCBC 3.23 kg; HE about 3 kg)
13. [HistoryOfWar: de Havilland Mosquito FB Mk XVIII](https://www.historyofwar.org/articles/weapons_mosquito_XVIII.html) (25 shells; the .303s kept to aim; the 30° dive from 5,000 ft to 1,800 yd; 248 Squadron from 24 October 1943)
14. [RAF Museum: Molins 6 lb anti-tank gun](https://collections.rafmuseum.org.uk/collection/object/object-53117/) (automatic fire at about 55 a minute; the page refused automated reading, seen through a search summary)
15. [Daily Kos: The QF 6pdr Class M Mark 1, the sting in the Tsetse](https://www.dailykos.com/stories/2012/12/21/1167019/-The-QF-6pdr-Class-M-Mark-1-the-sting-in-the-Tsetse) (25 rounds; bursts of 3 or 4 at about one a second; 2,950 ft/s; a blog, weak)
16. [Wikipedia: Madsen 20 mm cannon](https://en.wikipedia.org/wiki/Madsen_20_mm_cannon) (400 a minute cyclic, 250 practical; 10, 15 or 60-round magazines; a necked-out 23 mm version made, with no figures)
17. [NavWeaps Forums: Madsen 23mm cannon](https://www.tapatalk.com/groups/warships1discussionboards/madsen-23mm-cannon-t8235.html) (730 m/s, 175 g; the Fokker G.1 and Siamese Hawk 75s; the page refused automated reading, seen through a search summary; weak). The 23 x 106 name is from a collectors' forum, [British Cartridge Collectors' Network: Madsen rims](https://www.bocn.co.uk/threads/madsen-rims.80095/latest).
18. [Joe Baugher: Curtiss XP-36F](https://www.joebaugher.com/usaf_fighters/p36_6.html) (two 23 mm Madsens in underwing fairings, the fuselage guns kept; 6,850 lb, 265 mph; soon removed; no rounds or rate)
19. [Wikipedia: Fokker G.I](https://en.wikipedia.org/wiki/Fokker_G.I) (the prototype's twin 23 mm Madsens; no figures)
20. [Wikipedia: Messerschmitt Bf 109 variants](https://en.wikipedia.org/wiki/Messerschmitt_Bf_109_variants) (the K-4's hub MK 108 with 65 rounds; the R IV kit's two MK 108 underwing gun pods)
21. [IL-2 Sturmovik museum: Fw 190 A-8](https://il2sturmovik.com/museum/fighters/fw-190-8) (the R2's MK 108s, 55 rounds each, 650 a minute; a game's page, seen through a search summary; weak, but it agrees with the ladder's own sources)

From the repo: today's values from `core/weapons.hpp` and `core/tuning.cpp`; the 40 mm's rules from
`design/planes/hurricane2c.md` (the owner's answers of 2026-12-05) and `design/planes.md` (Guns by
calibre; Flak, "Light-cannon hits (est.)"); the fits from `design/ladders/p36a.md`, `bf109g6.md`,
`bf110c.md`, `fw190a8.md`, `fw190d9.md`, `ju87d.md` and `mosquito6.md`.
