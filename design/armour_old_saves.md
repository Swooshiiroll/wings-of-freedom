# Armour by zone: old saves (#315)

How each plane's armour step before #315 (the old `kArmour` in `src/core/upgrades.cpp`; `kOldArmour` there since) converts to the regrouped fits in
`design/ladders/<id>.md` (Armour by zone), by `design/armour.md` (Old saves), revised for the owner's decisions of
2026-12-10. It becomes the nearest researched kit of the same name, or the closest one, in every zone it covers;
and SEALED TANKS when today's step sealed the tanks (its `sealed` flag, or `factory_armour()`). Every converted
fit is **owned and fitted**, whether or not today's step was fitted (owner, Q10). Nothing is refunded.

Today the ARMOUR part has two steps (0 NONE, 1 the step below), or one on the three factory planes. Step 0
converts to NONE in every zone and NONE in TANKS (on the factory planes, to their factory fits).

**Weight** is what the converted fits cost the plane (the weight its stats lose to them), then the kits' whole
weight where they differ: a plane's own real kit and sealing weigh nothing where its figures were measured with
them (owner, Q6).

| Plane | Today's step (`kArmour`) | Today seals? | New fits, owned and fitted | SEALED TANKS | Weight (lb) |
|---|---|---|---|---|---|
| P-12E | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 25 |
| P-26A | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 30 |
| P-36A | ARMOUR, SEALED TANK | yes | PILOT: SEAT ARMOUR PLATE (the step's armour half, renamed) | yes | 145 (55 + 90) |
| Ar 65E | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 45 |
| He 51B | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 40 |
| Bf 109B | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 50 |
| Fury I | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 35 |
| Gauntlet II | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE | no | 40 |
| Gladiator I | SEAT ARMOUR PLATE | no | PILOT: SEAT ARMOUR PLATE (Malta's plate) | no | 45 |
| Hurricane I | ARMOUR, ARMOURED SCREEN | no | PILOT: ARMOUR AND SCREEN (the ladder's rename) | no | 70 |
| Spitfire I | SEAT AND HEAD ARMOUR | no | PILOT, ENGINE: SEAT AND HEAD ARMOUR | no | 73 |
| Bf 109E-3 | HEAD AND BACK ARMOUR | no | PILOT: HEAD AND BACK ARMOUR | no | 44 |
| Bf 109F-4 | ARMOUR GLASS, TANK PLATE | no | PILOT, FUSELAGE: ARMOUR GLASS, PLATES (the ladder's rename) | no (1) | 106 (whole kit 146) |
| Fw 190A-3 | EXTRA ARMOUR (A-3/U3) | no | PILOT, ENGINE, FUSELAGE: GROUND-ATTACK ARMOUR (the ladder's rename) | no (1) | 555 (whole kit 795) |
| Bf 110C | CREW ARMOUR (C-4) | no | PILOT: CREW ARMOUR | no (1) | 77 |
| Ju 87D | EXTRA ARMOUR (D-3) | no | PILOT, ENGINE, FUSELAGE: GROUND-ATTACK ARMOUR (the ladder's rename) | no | 110 (whole kit 440) |
| P-40B | SEALED TANKS (P-40C) | yes | PILOT: PILOT ARMOUR PLATES (2) | yes | 115 (plates 0, in the figures; sealing 115) |
| P-40E | ARMOUR, SEALED TANKS | factory | nothing to convert: PILOT step 0, ARMOUR AND GLASS (FACTORY), stays fitted | factory (TANKS step 0) | 0 (factory: in the figures) |
| F4F-4 | ARMOUR, SEALED TANKS | factory | nothing to convert: PILOT and ENGINE step 0, PILOT AND OIL ARMOUR (FACTORY), stays fitted | factory (TANKS step 0) | 0 (factory: in the figures) |
| P-38F | ARMOUR, SEALED TANKS | factory | nothing to convert: PILOT step 0, COCKPIT ARMOUR, GLASS (FACTORY), stays fitted | factory (TANKS step 0) | 0 (factory: in the figures) |
| Beaufighter I | SEAT ARMOUR PLATE | no | PILOT: ARMOUR DOORS, SCREEN (3) | no | 303 |
| Hurricane IIc | 350 LB ARMOUR (MK IV) | no | PILOT, ENGINE: 350 LB EXTRA ARMOUR (the ladder's rename) | no (1) | 350 (whole kit 445) |
| Spitfire Vb | UNDER-SEAT ARMOUR (VC) | no | PILOT, ENGINE: UNDER-SEAT ARMOUR | no | 25 (whole kit 143) |
| Bf 109G-6 | ARMOUR, SEALED TANK | yes | PILOT, ENGINE, FUSELAGE: SEAT, RADIATOR ARMOUR | yes | 0 (in the figures; kit 172, sealing 90) |
| Fw 190A-8 | PILOT AND COWL ARMOUR | yes | PILOT, ENGINE: PILOT AND COWL ARMOUR | yes | 0 (in the figures; kit 304, sealing 150) |
| Fw 190F-8 | ARMOUR, SEALED TANKS | yes | PILOT, ENGINE, FUSELAGE: GROUND-ATTACK ARMOUR | yes | 0 (in the figures; kit 795, sealing 150) |
| Fw 190D-9 | ARMOUR, SEALED TANKS | yes | PILOT, ENGINE: PILOT AND RING ARMOUR | yes | 0 (in the figures; kit 305, sealing 120) |
| Typhoon Ib | ARMOUR, SEALED TANKS | yes | PILOT: SEAT ARMOUR, SCREEN | yes | 0 (in the figures; kit 95, sealing 160) |
| Spitfire IX | PILOT ARMOUR PLATES | no | PILOT, ENGINE: PILOT ARMOUR PLATES | no | 0 (in the figures; kit 143) |
| Mosquito FB.VI | ARMOUR, SEALED TANKS | yes | PILOT: ARMOURED SCREEN | yes | 0 (in the figures; kit 40, sealing 475) |
| Tempest V | ARMOUR, SEALED TANKS | yes | PILOT: HEAD AND BACK ARMOUR | yes | 0 (in the figures; kit 105, sealing 140) |
| P-47D | ARMOUR, SEALED TANKS | yes | PILOT: PILOT ARMOUR, GLASS | yes | 0 (in the figures; kit 135, sealing 265) |
| F6F-3 | ARMOUR, SEALED TANKS | yes | PILOT, ENGINE: COCKPIT, OIL ARMOUR | yes | 0 (in the figures; kit 200, sealing 190) |
| P-51B | ARMOUR, SEALED TANKS | yes | PILOT: SEAT AND HEAD ARMOUR | yes | 0 (in the figures; kit 90, sealing 160) |
| F4U-1D | ARMOUR, SEALED TANKS | yes | PILOT: PILOT ARMOUR, GLASS | yes | 0 (in the figures; kit 215, sealing 179) |
| P-51D | ARMOUR, SEALED TANKS | yes | PILOT: HEAD AND BACK ARMOUR | yes | 0 (in the figures; kit 100, sealing 235) |

36 planes: 17 give SEALED TANKS (14 bought steps with the `sealed` flag and the 3 factory kits); 19 don't. Where a
kit's name changed under Q2, the mapping follows the fit, not the name.

**Notes**

1. **The flag decides, not the ladder.** Today's Bf 109F-4, Fw 190A-3, Bf 110C and Hurricane IIc steps have no
   `sealed` flag, although the ladder's kit for each carried sealing (the F-4's ARMOUR 2, the A-3's ARMOUR 2,
   the 110C's ARMOUR 1, the IIc's ARMOUR 5 through ARMOUR 1). armour.md says a step that sealed the tanks gives
   SEALED TANKS, so these don't. (On the F-4, A-3, 110C and IIc the SEALED TANKS fit would now weigh nothing, Q6.)
2. **P-40B, a judgment call.** Today's step is named for the sealed tanks, but it also armours the pilot
   (the old `armoured()` was true for any armour step), and the ladder made it the whole P-40C kit: its plates and the
   sealing. Both halves carry over: PILOT ARMOUR PLATES and SEALED TANKS. The alternative is SEALED TANKS alone.
3. **Beaufighter I, the closest kit.** Today's field-mod seat plate isn't in the ladder any more: the real crew
   armour replaced it in the PILOT zone, so it converts to that.
