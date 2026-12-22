# Fit figures: the game's numbers for every researched fit (#267)

Read by hand off each fit's Figures column in `design/ladders/<id>.md` (owner-approved research,
sources there), for the 23 built fighters. `tools/fit-data/gen.pl` turns this file and the ladders'
names, years and notes into `src/core/fit_data.cpp`. Where a row gives more than one figure, the
one the ladder rules pick is used: speed at the best height, the climb counted fully, the
engine-alone estimate for a heavier variant's engine (design/hangar_parts.md). The 13 fighters of
1943-45 (#247) joined them with their models, read off their ladders the same way, and Japan's twelve
(design/japan.md) after them.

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
- **Guns:** the pilot's guns, `;` between entries. Each entry is `Calibre rpm rounds side gun`,
  then `xN` for N barrels (1 when left out), `tracer` for every round a tracer and `sync` for a gun
  firing through the propeller. `gun` is the real gun's id, for its sound only (#408,
  `design/sound_guns.md`, The gun types): `browning-303`, `mg151-20` and so on. A side of `±S` is
  two entries, at -S and S. A rear gunner's gun is kept as the plane has it.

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
| bf109g6 | 0 | 1455 | | | |
| bf109g6 | 1 | 1455 | 398 | 3350 | 39000 |
| bf109g6 | 2 | 1775 | 404 | 4600 | |
| bf109g6 | 3 | 1415 | 410 | 3350 | 39400 |
| bf109g6 | 4 | 1800 | 421 | 4600 | |
| bf109g6 | 5 | 1975 | 421 | 5115 | |
| fw190a8 | 0 | 1950 | | | |
| fw190a8 | 1 | 1950 | 405 | 3500 | 37400 |
| fw190a8 | 2 | 1970 | 406 | 3535 | |
| fw190f8 | 0 | 1950 | | | |
| fw190f8 | 1 | 1970 | 396 | 2375 | |
| fw190d9 | 0 | 1725 | | | |
| fw190d9 | 1 | 1875 | 407 | 3600 | |
| fw190d9 | 2 | 2070 | 422 | 4130 | |
| typhoon1b | 0 | 2040 | | | |
| typhoon1b | 1 | 2180 | 396 | 3840 | |
| typhoon1b | 2 | 2240 | 452 | 4150 | |
| typhoon1b | 3 | 2420 | 399 | 4200 | |
| spitfire9 | 0 | 1565 | | | |
| spitfire9 | 1 | 1720 | 407 | 4700 | |
| spitfire9 | 2 | 1710 | 415.5 | 4530 | 45000 |
| spitfire9 | 3 | 2000 | 407 | 5650 | |
| mosquito6 | 0 | 1635 | | | |
| mosquito6 | 1 | 1710 | 405 | 3150 | 37000 |
| mosquito6 | 2 | 1900 | 384 | 3400 | |
| tempest5 | 0 | 2180 | | | |
| tempest5 | 1 | 2240 | 462 | 4700 | |
| tempest5 | 2 | 2420 | 435 | 4700 | |
| p47d | 0 | 2300 | | | |
| p47d | 1 | 2300 | 435 | 3100 | |
| p47d | 2 | 2700 | 444 | 3260 | |
| p47d | 3 | 2800 | 473 | 3960 | |
| f6f3 | 0 | 2000 | | | |
| f6f3 | 1 | 2250 | 382 | 3350 | |
| f6f3 | 2 | 2100 | 417 | 3070 | |
| p51b | 0 | 1400 | | | |
| p51b | 1 | 1490 | 439 | 3900 | |
| p51b | 2 | 1800 | 444 | 4380 | |
| p51b | 3 | 2000 | 455 | 4500 | |
| p51b | 4 | 1820 | 443 | 4690 | |
| f4u1d | 0 | 2250 | | | |
| f4u1d | 1 | 2450 | 452 | 4770 | |
| p51d | 0 | 1490 | | | |
| p51d | 1 | 1800 | 442 | 4060 | |
| p51d | 2 | 1940 | 439 | 4110 | |
| a2n | 0 | 570 | | | |
| a2n | 1 | 720 | 219 | 2390 | |
| ki10 | 0 | 840 | | | |
| ki10 | 1 | 935 | 264 | 2890 | |
| a5m4 | 0 | 700 | | | |
| a5m4 | 1 | 700 | 283 | 3070 | |
| ki27b | 0 | 700 | | | |
| ki27b | 1 | 965 | 306 | 3700 | |
| a6m2 | 0 | 925 | | | |
| a6m2 | 1 | 1115 | 336 | 3300 | |
| ki43 | 0 | 965 | | | |
| ki43 | 1 | 1135 | 320 | 3750 | |
| ki43 | 2 | 1175 | 348 | 4000 | |
| ki45 | 0 | 1065 | | | |
| ki45 | 1 | 1065 | 348 | 2500 | |
| ki45 | 2 | 1480 | 373 | 3470 | |
| ki44 | 0 | 1500 | | | |
| ki44 | 1 | 1500 | 385 | 3940 | |
| ki44 | 2 | 1975 | 403 | 5180 | |
| ki61 | 0 | 1160 | | | |
| ki61 | 1 | 1480 | 383 | 3120 | |
| a6m5 | 0 | 1115 | | | |
| a6m5 | 1 | 1540 | 358 | 3660 | |
| ki84 | 0 | 1825 | | | |
| ki84 | 1 | 1970 | 392 | 3270 | |
| n1k2 | 0 | 1775 | | | |
| n1k2 | 1 | 1965 | 400 | 3875 | 36900 |
| n1k2 | 2 | 1970 | 407 | 3895 | 36900 |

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
- **The GM-1 steps (Bf 109G-6, Fw 190A-8):** speed and climb as the factory engine's, which they go
  on; they count by their higher ceiling, as the Bf 109E-3's and F-4's do. Their gains above the
  rated height (+19 to +36 mph) have no figure in the game, which has one top speed.
- **The Bf 109G-6's DB 605AS:** 410 mph at its best height and step 0's climb (est.), with its
  12,000 m ceiling.
- **The Spitfire IX's Merlin 70:** BS551's own 415.5 mph and 4,530 ft/min (one trial), not the
  data table's 416 mph.
- **The F6F-3's R-2800-18W:** 2,100 hp, the first figure the ladder gives (its 2,450 with water is
  the F4U-4's combat rating), 417 mph and 3,070 ft/min as given.
- **Every est. figure** stays as its ladder gives it (the P-51B's Merlin 100 and +25 lb, the
  Typhoon's Sabre IV and IIB, the Mosquito's Merlin 72 and +25 lb, the Tempest's Sabre IV, the
  G-6's DB 605DB and DC, and so on).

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
| bf109g6 | 1 | 2.4 | |
| bf109g6 | 2 | 3.5 | |
| fw190a8 | 1 | 3.0 | |
| fw190a8 | 2 | 3.8 | |
| fw190f8 | 1 | 2.6 | |
| fw190f8 | 2 | 3.4 | |
| fw190d9 | 1 | 2.4 | |
| fw190d9 | 2 | 2.8 | |
| typhoon1b | 1 | 3.9 | |
| spitfire9 | 1 | 2.2 | |
| spitfire9 | 2 | 3.3 | |
| spitfire9 | 3 | 2.1 | |
| spitfire9 | 4 | 2.4 | |
| spitfire9 | 5 | 3.0 | |
| mosquito6 | 1 | 5.3 | |
| mosquito6 | 2 | 6.2 | |
| tempest5 | 1 | 4.5 | |
| tempest5 | 2 | 2.8 | |
| p47d | 1 | 4.5 | |
| p47d | 2 | 4.9 | |
| p47d | 3 | 4.4 | |
| p47d | 4 | 7.1 | |
| f6f3 | 1 | 9.6 | |
| f6f3 | 2 | 16.8 | |
| p51b | 1 | 5.1 | |
| p51b | 2 | 4.1 | |
| p51b | 3 | 7.4 | |
| f4u1d | 1 | 8.2 | |
| f4u1d | 2 | 8.8 | |
| f4u1d | 3 | 12.2 | |
| p51d | 1 | 5.6 | |
| p51d | 2 | 7.6 | |
| a2n | 1 | 3.4 | |
| ki10 | 1 | 4.6 | |
| a5m4 | 1 | 4.0 | |
| a5m4 | 2 | 4.4 | |
| ki27b | 1 | 3.2 | |
| a6m2 | 1 | 9.6 | |
| ki43 | 1 | 8.7 | |
| ki45 | 1 | 6.0 | |
| ki44 | 1 | 3.5 | |
| ki61 | 1 | 5.0 | |
| ki61 | 2 | 6.3 | |
| a6m5 | 1 | 9.6 | |
| ki84 | 1 | 4.9 | |
| n1k2 | 1 | 4.9 | |

The measured costs: the Spitfire I's 40 gal port wing tank, 26 mph slower ((354 - 26) / 354);
the Spitfire Vb's 90 gal slipper tank, AB320 337.5 mph against 354 and 2,145 ft/min against
2,660. Three more are on the GUNS part: the XP-36F, 265 mph against the P-36A's 313 (Baugher), the
weight and drag of its Madsens (265 / 313); and the Bf 109G-6's two gondola fits (#247): the R6's
MG 151/20 gondolas 8 km/h slower (bf109g6 [4]), taken against the G-6's 640 km/h (632 / 640), and
the R IV's MK 108 mock-ups, 322 mph against 326 in Messerschmitt's drag test (322 / 326), each
0.988.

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
| bf109g6 | 0 | none |
| bf109g6 | 1 | 1 x 1102 |
| bf109g6 | 2 | 1 x 551 |
| bf109g6 | 3 | 4 x 110.2 |
| fw190a8 | 0 | none |
| fw190a8 | 1 | 1 x 551 |
| fw190a8 | 2 | 1 x 1102 |
| fw190a8 | 3 | 3 x 551 |
| fw190a8 | 4 | 1 x 2205 |
| fw190a8 | 5 | 1 x 3527 |
| fw190a8 | 6 | 1 x 3968 |
| fw190f8 | 0 | 1 x 1102 |
| fw190f8 | 1 | 3 x 551 |
| fw190f8 | 2 | 8 x 110.2 |
| fw190f8 | 3 | 1 x 2205 |
| fw190f8 | 4 | 1 x 3527 |
| fw190f8 | 5 | 1 x 3968 |
| fw190d9 | 0 | none |
| fw190d9 | 1 | 1 x 1102 |
| typhoon1b | 0 | 2 x 500 |
| typhoon1b | 1 | 2 x 1000 |
| spitfire9 | 0 | none |
| spitfire9 | 1 | 1 x 500 |
| mosquito6 | 0 | 2 x 500 |
| mosquito6 | 1 | 4 x 500 |
| tempest5 | 0 | none |
| tempest5 | 1 | 2 x 500 |
| tempest5 | 2 | 2 x 1000 |
| p47d | 0 | none |
| p47d | 1 | 1 x 500 |
| p47d | 2 | 3 x 500 |
| p47d | 3 | 2 x 1000 |
| f6f3 | 0 | none |
| f6f3 | 1 | 1 x 1000 |
| f6f3 | 2 | 2 x 1000 |
| f6f3 | 3 | 1 x 2000 |
| p51b | 0 | none |
| p51b | 1 | 2 x 500 |
| p51b | 2 | 2 x 1000 |
| f4u1d | 0 | none |
| f4u1d | 1 | 2 x 1000 |
| p51d | 0 | none |
| p51d | 1 | 2 x 500 |
| p51d | 2 | 2 x 1000 |
| a2n | 0 | 2 x 66 |
| a2n | 1 | 2 x 132.3 |
| ki10 | 0 | none |
| ki10 | 1 | 2 x 66 |
| a5m4 | 0 | none |
| a5m4 | 1 | 2 x 66 |
| a5m4 | 2 | 2 x 132.3 |
| ki27b | 0 | none |
| ki27b | 1 | 4 x 55.1 |
| a6m2 | 0 | none |
| a6m2 | 1 | 2 x 132.3 |
| a6m2 | 2 | 1 x 551 |
| ki43 | 0 | none |
| ki43 | 1 | 2 x 66.1 |
| ki43 | 2 | 2 x 551 |
| ki45 | 0 | none |
| ki45 | 1 | 2 x 110.2 |
| ki45 | 2 | 2 x 551 |
| ki44 | 0 | none |
| ki44 | 1 | 2 x 220.5 |
| ki44 | 2 | 1 x 551 |
| ki61 | 0 | none |
| ki61 | 1 | 2 x 220.5 |
| ki61 | 2 | 2 x 551 |
| a6m5 | 0 | none |
| a6m5 | 1 | 2 x 132.3 |
| a6m5 | 2 | 1 x 551 |
| ki84 | 0 | none |
| ki84 | 1 | 2 x 551 |
| n1k2 | 0 | none |
| n1k2 | 1 | 4 x 132.3 |
| n1k2 | 2 | 2 x 551 |

Kilogram bombs in pounds: 10 kg 22.05, 11 kg 24.25, 12 kg 26.46, 50 kg 110.2, 250 kg 551,
500 kg 1,102, 1,000 kg 2,205, 1,600 kg 3,527, 1,800 kg 3,968.

The Spitfire IX's 500 lb bomb was measured 22 mph slower with its rack (BS428), but a bomb fit has
no cost in the game yet (as the Bf 109E-3's 500 kg bomb, 405 against 445 km/h), so it isn't
charged.

## GUNS

| Plane | Step | Guns | Cost |
|---|---|---|---|
| p26a | 1 | Rifle 1000 500 -1 browning-30 sync; Heavy 600 200 1 browning-50 sync | |
| he51b | 1 | Rifle 1000 500 ±0.4 mg17 sync; Rifle 1000 500 0 mg17 sync | |
| p12e | 1 | Rifle 1000 600 -0.35 browning-30 sync; Heavy 600 200 0.35 browning-50 sync | |
| ar65 | 1 | Rifle 1000 500 ±0.5 mg17 sync; Rifle 1000 500 0 mg17 sync | |
| p36a | 1 | Rifle 1000 500 -0.4 browning-30 sync; Heavy 600 200 0.4 browning-50 sync; Rifle 1000 500 ±4 browning-30 | |
| p36a | 2 | Rifle 1000 500 -0.4 browning-30 sync; Heavy 600 200 0.4 browning-50 sync; Rifle 2000 1000 ±4 browning-30 x2 | |
| p36a | 3 | Heavy 1200 400 0 browning-50 x2 sync; Rifle 2000 1000 ±4 browning-30 x2 | |
| p36a | 4 | Rifle 1000 500 -0.4 browning-30 sync; Heavy 600 200 0.4 browning-50 sync; Cannon23 400 60 ±4 madsen-23 | speed 0.847 |
| bf109b | 1 | Rifle 1000 500 ±0.27 mg17 sync; Rifle 1000 500 0 mg17 | |
| bf109b | 2 | Rifle 1000 500 ±0.27 mg17 sync; Rifle 1000 420 ±4 mg17 | |
| bf109b | 3 | Rifle 3000 1500 0 mg17 x3 sync; Rifle 1000 420 ±4 mg17 | |
| fury1 | 1 | Rifle 850 600 ±0.5 vickers-303 sync; Rifle 1000 500 ±4 browning-303 | |
| gauntlet2 | 1 | Rifle 850 600 ±1 vickers-303 sync; Rifle 1600 194 ±4 lewis-303 x2 | |
| gladiator1 | 1 | Rifle 850 600 ±1.1 vickers-303 sync; Rifle 950 96 ±4.84 vickers-k | |
| gladiator1 | 2 | Rifle 1000 600 ±1.1 browning-303 sync; Rifle 1150 400 ±4.84 browning-303 | |
| gladiator1 | 3 | Rifle 1000 425 ±1.1 browning-303 sync; Rifle 2300 850 ±4.84 browning-303 x2 | |
| hurricane1 | 1 | Cannon20 650 90 ±4.72 hispano-ii; Cannon20 650 90 ±6.3 hispano-ii | |
| spitfire1 | 1 | Cannon20 650 60 ±5.4 hispano-ii | |
| spitfire1 | 2 | Cannon20 650 60 ±5.4 hispano-ii; Rifle 2300 700 ±8.7 browning-303 x2 | |
| bf109e3 | 1 | Rifle 2000 2000 0 mg17 x2 sync; Cannon20 520 60 0 mg-ff; Cannon20 520 60 ±5.38 mg-ff | |
| bf109f4 | 1 | Cannon20 700 200 0 mg151-20; Rifle 2000 1000 0 mg17 x2 sync; Cannon20 700 135 ±4.8 mg151-20 | |
| fw190a3 | 1 | Rifle 2000 1800 0 mg17 x2 sync; Cannon20 1400 500 0 mg151-20 x2 sync; Cannon20 700 125 ±6.2 mg151-20 | |
| fw190a3 | 2 | Rifle 2000 1800 0 mg17 x2 sync; Cannon20 1400 500 0 mg151-20 x2 sync; Cannon20 1400 290 ±5 mg151-20 x2 | |
| bf110c | 1 | Rifle 4800 4000 0 mg17 x4; Cannon20 1060 360 0 mg-ff x2; Cannon30L 245 60 0 mk101 | |
| bf110c | 2 | Rifle 2400 2000 ±0.4 mg17 x2; Cannon20 1400 750 0 mg151-20 x2 | |
| bf110c | 3 | Rifle 4800 4000 0 mg17 x4; Cannon20 1060 360 0 mg-ff x2; Cannon20 1400 400 0 mg151-20 x2 | |
| bf110c | 4 | Rifle 2400 2000 ±0.4 mg17 x2; Cannon37 160 72 0 bk37 | |
| bf110c | 5 | Cannon20 1060 360 0 mg-ff x2; Cannon30 1300 255 0 mk108 x2 | |
| ju87d | 1 | Rifle 2400 2000 0 mg17 x2; Rifle 9000 1500 ±6.5 mg81 x6 | |
| ju87d | 2 | Cannon20 700 500 ±5 mg151-20 | |
| ju87d | 3 | Cannon37 160 12 ±6 bk37 | |
| p40b | 1 | Heavy 600 380 ±0.35 browning-50 sync; Heavy 1600 500 ±5.3 browning-50 x2 | |
| f4f4 | 1 | Heavy 1600 860 ±5.3 browning-50 x2 | |
| p38f | 1 | Cannon20 650 150 0 an-m2-20; Heavy 1700 1000 ±0.56 browning-50 x2; Cannon20 650 150 0 an-m2-20 | |
| beaufighter1 | 1 | Cannon20 1300 480 ±1.13 hispano-ii x2; Rifle 4600 4000 13.74 browning-303 x4; Rifle 2300 2000 -13.36 browning-303 x2 | |
| hurricane2c | 1 | Rifle 3450 990 ±4.7 browning-303 x3; Rifle 3450 990 ±6.3 browning-303 x3 | |
| hurricane2c | 2 | Cannon40 100 15 ±4.72 vickers-s; Rifle 1150 334 ±5.45 browning-303 tracer | |
| spitfire5b | 1 | Cannon20 650 120 ±5.2 hispano-ii; Rifle 2300 700 ±9.1 browning-303 x2 | |
| spitfire5b | 2 | Cannon20 650 120 ±5.2 hispano-ii; Cannon20 650 120 ±5.9 hispano-ii | |
| bf109g6 | 1 | Cannon20 700 200 0 mg151-20; Heavy 1500 600 0 mg131 x2 sync; Cannon20 700 135 ±4.8 mg151-20 | speed 0.988 |
| bf109g6 | 2 | Cannon30 650 65 0 mk108; Heavy 750 300 ±0.27 mg131 sync | |
| bf109g6 | 3 | Cannon20 700 200 0 mg151-20; Heavy 1500 600 0 mg131 x2 sync; Cannon30 650 45 ±4.8 mk108 | speed 0.988 |
| bf109g6 | 4 | Cannon30 650 65 0 mk108; Heavy 1500 600 0 mg131 x2 sync; Cannon30 650 45 ±5.4 mk108 | |
| fw190a8 | 1 | Heavy 1500 950 0 mg131 x2 sync; Cannon20 1400 500 0 mg151-20 x2 sync; Cannon20 1400 290 ±5.87 mg151-20 x2 | |
| fw190a8 | 2 | Heavy 1500 950 0 mg131 x2 sync; Cannon20 1400 500 0 mg151-20 x2 sync; Cannon30 650 55 ±5.87 mk108 | |
| fw190f8 | 1 | Heavy 1500 950 0 mg131 x2 sync; Cannon20 1400 500 0 mg151-20 x2 sync; Cannon20 1400 290 ±5 mg151-20 x2 | |
| fw190d9 | 1 | Cannon20 700 250 ±2.35 mg151-20 sync; Cannon30 650 55 ±6.2 mk108 | |
| fw190d9 | 2 | Cannon20 700 250 0 mg151-20; Cannon20 700 250 ±2.35 mg151-20 sync | |
| typhoon1b | 1 | Rifle 3450 1500 ±6.4 browning-303 x3; Rifle 3450 1500 ±8.4 browning-303 x3 | |
| spitfire9 | 1 | Cannon20 650 120 ±5.6 hispano-ii; Heavy 800 250 ±5.2 browning-50 | |
| mosquito6 | 1 | Cannon20 1300 350 ±0.55 hispano-ii x2; Rifle 2300 1400 ±0.48 browning-303 x2 | |
| mosquito6 | 2 | Cannon57 55 25 0 molins-57; Rifle 2300 1000 ±0.48 browning-303 x2 | |
| tempest5 | 1 | Cannon20 750 200 ±6.3 hispano-v; Cannon20 750 200 ±7 hispano-v | |
| f6f3 | 1 | Cannon20 1300 400 ±6.17 an-m2-20 x2 | |
| f6f3 | 2 | Cannon20 650 225 ±5.93 an-m2-20; Heavy 1600 800 ±6.64 browning-50 x2 | |
| p51b | 1 | Cannon20 650 125 ±5.22 an-m2-20; Cannon20 650 125 ±5.67 an-m2-20 | |
| f4u1d | 1 | Cannon20 650 231 ±6.72 an-m2-20; Cannon20 650 231 ±7.16 an-m2-20 | |
| p51d | 1 | Heavy 800 500 ±5.19 browning-50; Heavy 800 500 ±6.11 browning-50 | |
| a2n | 1 | Rifle 850 500 ±0.45 vickers-303 sync; Rifle 850 500 ±4 vickers-303 | |
| ki10 | 1 | Rifle 850 450 ±0.45 type89 sync; Rifle 850 450 ±4 type89 | |
| a5m4 | 1 | Rifle 850 500 ±0.4 vickers-303 sync; Rifle 850 500 ±4 vickers-303 | |
| a5m4 | 2 | Cannon20 520 60 ±4.5 mg-ff; Rifle 850 500 ±0.4 vickers-303 sync | |
| ki27b | 1 | Heavy 675 250 -0.95 ho103 sync; Rifle 850 500 0.95 type89 sync | |
| a6m2 | 1 | Cannon20 520 100 ±4.9 mg-ff; Rifle 850 700 ±0.62 vickers-303 sync | |
| ki43 | 1 | Heavy 675 270 ±0.55 ho103 sync | |
| ki43 | 2 | Cannon20 560 60 ±0.55 ho5 sync | |
| ki45 | 1 | Cannon20 750 150 ±0.36 ho5; Cannon20 400 100 0.45 ho3 | |
| ki44 | 1 | Heavy 900 250 ±4.53 ho103; Heavy 675 250 ±0.61 ho103 sync | |
| ki61 | 1 | Cannon20 700 120 ±5.84 mg151-20; Heavy 675 250 ±0.46 ho103 sync | |
| a6m5 | 1 | Cannon20 500 125 ±4.96 type99-2; Rifle 850 700 ±0.55 vickers-303 sync | |
| a6m5 | 2 | Cannon20 500 125 ±4.96 type99-2; Heavy 600 240 0.55 type3-13 sync; Rifle 850 700 -0.55 vickers-303 sync | |
| a6m5 | 3 | Cannon20 500 125 ±4.96 type99-2; Heavy 800 240 ±5.95 type3-13 | |
| ki84 | 1 | Cannon20 750 150 ±5.02 ho5; Cannon20 560 150 ±0.65 ho5 sync | |
| n1k2 | 1 | Cannon20 1000 450 ±6.07 type99-2 x2; Heavy 600 240 ±0.65 type3-13 sync | |

Places the research doesn't give are est.: the P-36A's wing guns at ±4 u (today's wing-gun place),
the Madsens under the wings there too, the Hurricane I's cannon at the IIc's places. The Bf 110C's
MK 101 is the long 30 mm (`Cannon30L`), its MK 108s the short one (`Cannon30`), as the calibres
were approved (#265). The P-40E's six .50s are its only fit.

The fighters of 1943-45 (#247): the P-47D's eight .50s are its only fit. The Typhoon's twelve
Brownings sit at its cannon places (est.: the ladder gives none), and the Mosquito's 57 mm on the
middle line, under the nose. Where a fit keeps a gun, it is written as the ladder's Figures write
it (the G-6's and A-8's MG 131s as one pair on the middle line). The Fw 190D-9's root cannon come
first, then its new guns.

## LEFT OUT

Ladder steps the game can't fit yet; `tools/fit-data/gen.pl` skips them.

| Plane | Part | Step | Why |
|---|---|---|---|
| spitfire9 | BOMBS | 2 | `500 LB + 2 x 250 LB`, two bomb weights on one plane: it waits for mixed bomb loads (design/hangar_parts.md, Later). |
