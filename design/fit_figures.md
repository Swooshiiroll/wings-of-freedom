# Fit figures: the game's numbers for every researched fit (#267)

Read by hand off each fit's Figures column in `design/ladders/<id>.md` (owner-approved research,
sources there), for the 23 built fighters. `tools/fit-data/gen.pl` turns this file and the ladders'
names, years and notes into `src/core/fit_data.cpp`. Where a row gives more than one figure, the
one the ladder rules pick is used: speed at the best height, the climb counted fully, the
engine-alone estimate for a heavier variant's engine (design/hangar_parts.md).

Step 0 is the factory fit, flown with the plane's own stats (`core/planes.cpp`); only its power is
listed, for the POWER line. A blank figure leaves the plane's own.

## Columns

- **Power:** hp, each engine on a twin.
- **Speed, Climb, Ceiling:** mph, ft/min, ft. A ceiling only where the research gives the fit one
  (owner, 2026-12-07: the fit's ceiling becomes the plane's).
- **Hours:** endurance.
- **Cost:** a measured cost (owner, 2026-12-07: only measured ones), as shares of the plane's speed
  and climb, on a fuel or gun fit.
- **Bombs:** `N x LB`, or `none`.
- **Guns:** the pilot's guns, `;` between entries. Each entry is `Calibre rpm rounds side`, then
  `xN` for N barrels (1 when left out) and `tracer` for every round a tracer. A side of `±S` is two
  entries, at -S and S. A rear gunner's gun is kept as the plane has it.

## ENGINE

| Plane | Step | Power | Speed | Climb | Ceiling |
|---|---|---|---|---|---|
| p26a | 0 | 600 | | | |
| p26a | 1 | 600 | 235 | 2440 | |
| he51b | 0 | 750 | | | |
| he51b | 1 | 750 | 215 | 2574 | |
| p12e | 0 | 500 | | | |
| p12e | 1 | 600 | 195 | 2640 | |
| ar65 | 0 | 750 | | | |
| ar65 | 1 | 750 | 195 | 2295 | |
| p36a | 0 | 1050 | | | |
| p36a | 1 | 1150 | 340 | 3500 | 35000 |
| p36a | 2 | 1200 | 327 | 3890 | 33700 |
| p36a | 3 | 1200 | 322 | 3890 | |
| bf109b | 0 | 670 | | | |
| bf109b | 1 | 685 | 292 | 2697 | |
| bf109b | 2 | 670 | 292 | 2375 | |
| bf109b | 3 | 700 | 296 | 2480 | |
| fury1 | 0 | 525 | | | |
| fury1 | 1 | 600 | 216 | 2580 | |
| fury1 | 2 | 640 | 223 | 2760 | |
| fury1 | 3 | 745 | 233 | 3210 | |
| gauntlet2 | 0 | 640 | | | |
| gauntlet2 | 1 | 640 | 234 | 2430 | |
| gladiator1 | 0 | 840 | | | |
| gladiator1 | 1 | 840 | 257 | 2430 | |
| hurricane1 | 0 | 1030 | | | |
| hurricane1 | 1 | 1310 | 321 | 3570 | |
| hurricane1 | 2 | 1440 | 321 | 4240 | |
| hurricane1 | 3 | 1300 | 330 | 3860 | |
| spitfire1 | 0 | 1030 | | | |
| spitfire1 | 1 | 1310 | 359 | 4000 | |
| spitfire1 | 2 | 1390 | 370 | 4210 | |
| spitfire1 | 3 | 1175 | 359 | 4000 | 37600 |
| bf109e3 | 0 | 1085 | | | |
| bf109e3 | 1 | 1160 | 348 | 3030 | |
| bf109e3 | 2 | 1160 | 359 | 3100 | |
| bf109e3 | 3 | 1160 | 359 | 3100 | 40200 |
| bf109f4 | 0 | 1185 | | | |
| bf109f4 | 1 | 1330 | 410 | 3840 | |
| bf109f4 | 2 | 1330 | 410 | 3840 | 43300 |
| fw190a3 | 0 | 1560 | | | |
| fw190a3 | 1 | 1675 | 390 | 3750 | |
| fw190a3 | 2 | 1725 | 447 | 4330 | |
| bf110c | 0 | 1085 | | | |
| bf110c | 1 | 1160 | 349 | 2530 | |
| bf110c | 2 | 1330 | 366 | 2660 | |
| bf110c | 3 | 1455 | 369 | 2900 | |
| bf110c | 4 | 1455 | 369 | 2900 | 39100 |
| ju87d | 0 | 1380 | | | |
| ju87d | 1 | 1480 | 255 | 1750 | |
| p40b | 0 | 1040 | | | |
| p40b | 1 | 1150 | 358 | 3160 | |
| p40e | 0 | 1150 | | | |
| p40e | 1 | 1300 | 364 | 2710 | 34400 |
| p40e | 2 | 1325 | 362 | 2760 | |
| p40e | 3 | 1200 | 362 | 2500 | 31000 |
| p40e | 4 | 1425 | 422 | 4410 | 39000 |
| f4f4 | 0 | 1200 | | | |
| f4f4 | 1 | 1350 | 294 | 2310 | |
| p38f | 0 | 1325 | | | |
| p38f | 1 | 1425 | 405 | 4000 | |
| p38f | 2 | 1425 | 424 | 4000 | |
| p38f | 3 | 1425 | 432 | 4800 | |
| beaufighter1 | 0 | 1500 | | | |
| beaufighter1 | 1 | 1670 | 335 | 2060 | |
| hurricane2c | 0 | 1260 | | | |
| hurricane2c | 1 | 1490 | 327 | 3190 | |
| spitfire5b | 0 | 1210 | | | |
| spitfire5b | 1 | 1515 | 381 | 4310 | |
| spitfire5b | 2 | 1585 | 350 | 4270 | |

Read with care:
- **The Spitfire I's +12 lb:** 359 mph at 11,500 ft, its best height (RAE), not the 314 at sea level.
- **The Hurricane I's +16 lb:** about 321 mph at its best height (est., as step 1), not 315 at 7,500 ft.
- **The Bf 110C's DB 601F and DB 605B:** each engine alone on the C (est.), not the heavier F-2's and G-2's speeds.
- **The F4F-4's FM-2 Cyclone:** on the game's basis (est.) 294 mph and 2,310 ft/min, not the British sheet's 307 mph and 2,750 ft/min.
- **The Spitfire Vb's +16 lb:** on the game's Vb (est.) 381 mph and 4,310 ft/min, not AA878's own 369 and 3,710.
- **The Spitfire Vb's Merlin 50M:** W3228's own 350 mph at 5,900 ft (its best height) and 4,270 ft/min: slower, but it climbs much better.
- **The Ju 87D's Jumo 211P:** climb about 1,750 ft/min (est.).
- **The P-26A's R-1340-33:** about 2,440 ft/min on the P-26A (est.), not the heavier P-26B's 2,360.
- **The Bf 109B's Jumo 210GA:** 296 mph and 2,480 ft/min on the lighter B (est.).

## FUEL

| Plane | Step | Hours | Cost |
|---|---|---|---|
| p26a | 1 | 3.2 | |
| he51b | 1 | 3.6 | |
| p12e | 1 | 7.0 | |
| ar65 | 1 | 3.3 | |
| p36a | 1 | 3.6 | |
| bf109b | 1 | 2.2 | |
| fury1 | 1 | 2.5 | |
| gauntlet2 | 1 | 3.3 | |
| gladiator1 | 1 | 2.9 | |
| hurricane1 | 1 | 5.1 | |
| spitfire1 | 1 | 2.0 | |
| spitfire1 | 2 | 2.5 | |
| spitfire1 | 3 | 3.1 | |
| spitfire1 | 4 | 2.2 | speed 0.927 |
| bf109e3 | 1 | 2.6 | |
| bf109f4 | 1 | 2.6 | |
| fw190a3 | 1 | 2.8 | |
| fw190a3 | 2 | 3.2 | |
| bf110c | 1 | 5.7 | |
| bf110c | 2 | 7.5 | |
| bf110c | 3 | 4.6 | |
| ju87d | 1 | 4.0 | |
| p40b | 1 | 3.6 | |
| p40e | 1 | 3.0 | |
| p40e | 2 | 3.3 | |
| f4f4 | 1 | 7.4 | |
| p38f | 1 | 8.6 | |
| p38f | 2 | 5.6 | |
| p38f | 3 | 12.3 | |
| beaufighter1 | 1 | 7.0 | |
| beaufighter1 | 2 | 7.3 | |
| beaufighter1 | 3 | 7.1 | |
| beaufighter1 | 4 | 8.7 | |
| hurricane2c | 1 | 4.5 | |
| hurricane2c | 2 | 6.3 | |
| spitfire5b | 1 | 2.0 | |
| spitfire5b | 2 | 3.1 | speed 0.953 climb 0.806 |
| spitfire5b | 3 | 2.3 | |

The measured costs: the Spitfire I's 40 gal port wing tank, 26 mph slower ((354 - 26) / 354);
the Spitfire Vb's 90 gal slipper tank, AB320 337.5 mph against 354 and 2,145 ft/min against
2,660. One more is on the GUNS part: the XP-36F, 265 mph against the P-36A's 313 (Baugher), the
weight and drag of its Madsens (265 / 313).

## BOMBS

| Plane | Step | Bombs |
|---|---|---|
| p26a | 0 | 2 x 100 |
| p26a | 1 | 4 x 100 |
| he51b | 0 | none |
| he51b | 1 | 6 x 22.05 |
| he51b | 2 | 4 x 110.2 |
| p12e | 0 | 2 x 122 |
| p12e | 1 | 4 x 122 |
| ar65 | 0 | none |
| ar65 | 1 | 6 x 22.05 |
| p36a | 0 | none |
| p36a | 1 | 2 x 100 |
| bf109b | 0 | none |
| bf109b | 1 | 4 x 110.2 |
| fury1 | 0 | none |
| fury1 | 1 | 4 x 20 |
| gauntlet2 | 0 | none |
| gauntlet2 | 1 | 8 x 24.25 |
| gauntlet2 | 2 | 4 x 20 |
| gladiator1 | 0 | none |
| gladiator1 | 1 | 4 x 26.46 |
| hurricane1 | 0 | none |
| spitfire1 | 0 | none |
| bf109e3 | 0 | none |
| bf109e3 | 1 | 1 x 551 |
| bf109e3 | 2 | 4 x 110.2 |
| bf109e3 | 3 | 1 x 1102 |
| bf109f4 | 0 | none |
| bf109f4 | 1 | 1 x 551 |
| bf109f4 | 2 | 4 x 110.2 |
| fw190a3 | 0 | none |
| fw190a3 | 1 | 1 x 551 |
| fw190a3 | 2 | 1 x 1102 |
| fw190a3 | 3 | 3 x 551 |
| bf110c | 0 | none |
| bf110c | 1 | 2 x 551 |
| bf110c | 2 | 2 x 1102 |
| ju87d | 0 | 1 x 1102 |
| ju87d | 1 | 1 x 2205 |
| ju87d | 2 | 3 x 551 |
| ju87d | 3 | 1 x 3968 |
| p40b | 0 | none |
| p40b | 1 | 6 x 20 |
| p40b | 2 | 1 x 500 |
| p40b | 3 | 6 x 30 |
| p40e | 0 | none |
| p40e | 1 | 1 x 500 |
| p40e | 2 | 3 x 500 |
| p40e | 3 | 1 x 1000 |
| f4f4 | 0 | none |
| f4f4 | 1 | 2 x 100 |
| f4f4 | 2 | 2 x 250 |
| p38f | 0 | none |
| p38f | 1 | 2 x 1000 |
| p38f | 2 | 2 x 1600 |
| p38f | 3 | 2 x 2000 |
| beaufighter1 | 0 | none |
| beaufighter1 | 1 | 2 x 250 |
| beaufighter1 | 2 | 2 x 1000 |
| hurricane2c | 0 | none |
| hurricane2c | 1 | 2 x 250 |
| hurricane2c | 2 | 2 x 500 |
| spitfire5b | 0 | none |
| spitfire5b | 1 | 2 x 250 |
| spitfire5b | 2 | 1 x 500 |

Kilogram bombs in pounds: 10 kg 22.05, 11 kg 24.25, 12 kg 26.46, 50 kg 110.2, 250 kg 551,
500 kg 1,102, 1,000 kg 2,205, 1,800 kg 3,968.

## GUNS

| Plane | Step | Guns | Cost |
|---|---|---|---|
| p26a | 1 | Rifle 1000 500 -1; Heavy 600 200 1 | |
| he51b | 1 | Rifle 1000 500 ±1; Rifle 1000 500 0 | |
| p12e | 1 | Rifle 1000 600 -1; Heavy 600 200 1 | |
| ar65 | 1 | Rifle 1000 500 ±1; Rifle 1000 500 0 | |
| p36a | 1 | Rifle 1000 500 -1; Heavy 600 200 1; Rifle 1000 500 ±4 | |
| p36a | 2 | Rifle 1000 500 -1; Heavy 600 200 1; Rifle 2000 1000 ±4 x2 | |
| p36a | 3 | Heavy 1200 400 0 x2; Rifle 2000 1000 ±4 x2 | |
| p36a | 4 | Rifle 1000 500 -1; Heavy 600 200 1; Cannon23 400 60 ±4 | speed 0.847 |
| bf109b | 1 | Rifle 1000 500 ±1; Rifle 1000 500 0 | |
| bf109b | 2 | Rifle 1000 500 ±1; Rifle 1000 420 ±4 | |
| bf109b | 3 | Rifle 3000 1500 0 x3; Rifle 1000 420 ±4 | |
| fury1 | 1 | Rifle 850 600 ±0.5; Rifle 1000 500 ±4 | |
| gauntlet2 | 1 | Rifle 850 600 ±1; Rifle 1600 194 ±4 x2 | |
| gladiator1 | 1 | Rifle 850 600 ±1.1; Rifle 950 96 ±4.84 | |
| gladiator1 | 2 | Rifle 1000 600 ±1.1; Rifle 1150 400 ±4.84 | |
| gladiator1 | 3 | Rifle 1000 425 ±1.1; Rifle 2300 850 ±4.84 x2 | |
| hurricane1 | 1 | Cannon20 650 90 ±4.72; Cannon20 650 90 ±6.3 | |
| spitfire1 | 1 | Cannon20 650 60 ±5.4 | |
| spitfire1 | 2 | Cannon20 650 60 ±5.4; Rifle 2300 700 ±8.7 x2 | |
| bf109e3 | 1 | Rifle 2000 2000 0 x2; Cannon20 520 60 0; Cannon20 520 60 ±5.38 | |
| bf109f4 | 1 | Cannon20 700 200 0; Rifle 2000 1000 0 x2; Cannon20 700 135 ±4.8 | |
| fw190a3 | 1 | Rifle 2000 1800 0 x2; Cannon20 1400 500 0 x2; Cannon20 700 125 ±6.2 | |
| fw190a3 | 2 | Rifle 2000 1800 0 x2; Cannon20 1400 500 0 x2; Cannon20 1400 290 ±5 x2 | |
| bf110c | 1 | Rifle 4800 4000 0 x4; Cannon20 1060 360 0 x2; Cannon30L 245 60 0 | |
| bf110c | 2 | Rifle 2400 2000 ±0.4 x2; Cannon20 1400 750 0 x2 | |
| bf110c | 3 | Rifle 4800 4000 0 x4; Cannon20 1060 360 0 x2; Cannon20 1400 400 0 x2 | |
| bf110c | 4 | Rifle 2400 2000 ±0.4 x2; Cannon37 160 72 0 | |
| bf110c | 5 | Cannon20 1060 360 0 x2; Cannon30 1300 255 0 x2 | |
| ju87d | 1 | Rifle 2400 2000 0 x2; Rifle 9000 1500 ±6.5 x6 | |
| ju87d | 2 | Cannon20 700 500 ±5 | |
| ju87d | 3 | Cannon37 160 12 ±6 | |
| p40b | 1 | Heavy 600 380 ±0.35; Heavy 1600 500 ±5.3 x2 | |
| f4f4 | 1 | Heavy 1600 860 ±5.3 x2 | |
| p38f | 1 | Cannon20 650 150 0; Heavy 1700 1000 ±0.56 x2; Cannon20 650 150 0 | |
| beaufighter1 | 1 | Cannon20 1300 480 ±1.13 x2; Rifle 4600 4000 13.74 x4; Rifle 2300 2000 -13.36 x2 | |
| hurricane2c | 1 | Rifle 3450 990 ±4.7 x3; Rifle 3450 990 ±6.3 x3 | |
| hurricane2c | 2 | Cannon40 100 15 ±4.72; Rifle 1150 334 ±5.45 tracer | |
| spitfire5b | 1 | Cannon20 650 120 ±5.2; Rifle 2300 700 ±9.1 x2 | |
| spitfire5b | 2 | Cannon20 650 120 ±5.2; Cannon20 650 120 ±5.9 | |

Places the research doesn't give are est.: the P-36A's wing guns at ±4 u (today's wing-gun place),
the Madsens under the wings there too, the Hurricane I's cannon at the IIc's places. The Bf 110C's
MK 101 is the long 30 mm (`Cannon30L`), its MK 108s the short one (`Cannon30`), as the calibres
were approved (#265). The P-40E's six .50s are its only fit.
