# Armour by zone

Written from the owner's design rounds of 2026-12-10. Issue: #315. It is the hangar fitting's
next pass (`hangar_parts.md`, #262), after the real fits (#267), and replaces that doc's
"Armour by zone" rule of 2026-12-06 where the two differ (one fit per zone, not one at a time;
sealed tanks a row of their own). Numbers marked **(start)** are tuning values.

## Purpose

Today the ARMOUR part is one step per plane, and it guards only the pilot. The owner wants armour
to work as it did on real fighters: **plates over the parts that mattered**, each bought on its own,
each costing weight. Armour **only lowers the damage a zone takes** (owner: "the armour just
increases the HP or damage resistance per zone"). It changes nothing else.

## Zones

The zones are the parts of the damage model (`damage.md`):

| Zone | Covers |
|---|---|
| PILOT | the pilot, and the plane's gunners (crew armour: a two-seater's counts here; there is no gunner zone of its own; owner, PQ3) |
| ENGINE | the engine, or both of a twin's: one fit covers both |
| WINGS | both wings |
| TAIL | the tail |
| FUSELAGE | the fuselage |

## What armour does

- **An armoured zone takes half damage** (`upgrade.armour_share`, 0.5 (start); one value for
  every fit, owner: "same for every fit"; it replaces `upgrade.armour_pilot`). On the pilot, a
  wound takes twice the damage to land.
- **It halves** gun and cannon rounds (fighters', gunners' and the flak guns' streams) and flak
  shell and bomb bursts. **It doesn't halve** collisions or fire.
- **Damage resistance, not HP** (owner): HP bars, stages and the damage wireframe stay as they
  are.

## Fitting armour

- **One fit per zone,** and every zone can be armoured at once (owner).
- **A zone holds one fit** (owner: no doubling up). A kit that covers two or three zones (the
  Typhoon's 780 LB EXTRA ARMOUR: ENGINE and PILOT; the Fw 190A-3's GROUND-ATTACK ARMOUR: PILOT,
  ENGINE and FUSELAGE) fills every zone it covers, and fitting it takes off what each of them held.
  It shows in each zone it covers. **A kit comes off whole** (owner, PQ1): fitting anything into
  one of its zones takes it off all of them, and its other zones go back to NONE.
- **TANKS** is a row of its own inside ARMOUR (owner): **NONE** or **SEALED TANKS**, on **every plane**,
  as a field mod where the plane never had them. Sealed tanks halve leaks (`upgrade.sealed_leak`,
  0.5, as today). Kits no longer bring sealing with them: a kit that sealed the tanks is split into
  its armour (its zones) and SEALED TANKS (TANKS).
- **The fits are the research,** regrouped by zone (Data, below): real kits first, and field
  plates for the zones a plane never had armour for. No new research.
- **Factory armour** (the P-40E, F4F-4 and P-38F: a PILOT kit, PILOT and ENGINE on the F4F-4, and
  SEALED TANKS) comes fitted and free, and **can be taken off** (owner) to save its weight, by
  fitting NONE.

## Weight

Every fit weighs what the research gives it, alone (a plate no longer counts a kit it used to sit
on). For each **1%** of the plane's normal gross weight that armour adds (owner, 2026-12-10):

| | Change | Tuning |
|---|---|---|
| Climb | **-1%** | `upgrade.weight_climb`, 1.0 (start) |
| Top speed | **-0.3%** | `upgrade.weight_speed`, 0.3 (start) |
| Stall speed | **+0.5%** | `upgrade.weight_stall`, 0.5 (start), as wing loading works |

Taking factory armour off gives the same back. On a P-40E as it comes from the factory, plating
the other four zones adds 455 lb, 5.5%: climb -5.5%, speed -1.65%, stall +2.75%. Measured from a
P-40E with everything at NONE, all five zones and sealed tanks come to 694 lb, 8.4%. Each plane's
gross weight is the one its ladder's plates were sized from.

**A plane's own real kit weighs nothing when its figures were measured with it on** (owner,
2026-12-10, Q6). This covers every plane whose real figures include the armour kit and sealing it
now sells: the fighters of 1943-45 and any earlier one whose figures were taken with its kit
(the Bf 109F-4, for example, or the Bf 110C's sealing). Wearing its real kit, the plane matches its real
figures. A bigger kit that includes it costs only what it adds: the Typhoon's whole 875 lb kit
costs 780 lb. Field plates and any other fit still cost their weight.

## Prices

- **500 a zone** (`price.armour_zone`, start; owner): a kit costs the sum of its zones, 1,000 for
  two and 1,500 for three.
- **Sealed tanks 700** (`price.sealed_tanks`, start; owner: dearer than a zone).
- Factory fits are free. Training fits anything free, as today.

These replace the gain rule's armour price (`hangar_parts.md`, prices by gain) and today's
`price.armour` key.

## The fitting screen

- **One ARMOUR row** in the parts list (owner), showing how many zones are armoured (`ARMOUR  2
  ZONES`, plus `SEALED` when the tanks are).
- **Choosing it opens the zones:** PILOT, ENGINE, WINGS, TAIL, FUSELAGE, TANKS and BACK, each with
  what's fitted. Choosing a zone shows its fits as any part's ladder: **NONE on the top line,
  then the rest lightest first** (owner, Q1). A factory kit is marked FACTORY, even while it's
  taken off (owner, R2); NONE reads FREE while it isn't fitted. Step numbers keep the research's
  order.
- **Going back** (owner, PQ2): Left, BACK and Esc on the zones go up one level, to the parts list
  on ARMOUR; Esc (or Left) from a zone's fits goes back to the zones. Left from a hangar's parts
  still closes the screen (#298), never from the zones. With the mouse, a click on ARMOUR, or on a
  zone in its list on the right, opens the zones.
- **The stats line** shows the changes in speed, climb and stall as for any fit, and ARMOUR the
  number of zones armoured (`2 ZONES, SEALED`; owner, R1: the zone list and a kit's `COVERS ...`
  line in its details say which).
- **Training Options' "Upgrades... N of M"** counts ARMOUR once, off the factory's if any zone or
  TANKS is (owner, R3).
- The same screen in the hangar, the base shop and training.
- **Nothing new shows in flight** (owner): no wireframe marks.

## Data

`wof-plane` regroups each fighter's ARMOUR rows in `design/ladders/<id>.md` (36 fighters; the
secret planes take none) into an **Armour by zone** table, for the owner to approve on a page
before any code (owner):

| Zone | Step | Name | Year | R/F | Covers | Weight (lb) | Note | Sources |
|---|---|---|---|---|---|---|---|---|

- **Step 0** of each zone is the factory fit: NONE, or the factory kit on the P-40E, F4F-4 and
  P-38F (PILOT, and ENGINE on the F4F-4; SEALED TANKS in TANKS).
- **A kit covering two or three zones** is listed in each, under the same name.
- **Weights are the fit's own:** a plate that sat on a kit loses the kit's weight, and a kit's
  sealing moves to TANKS.
- **Field plates** weigh a share of the plane's normal gross weight, rounded to 5 lb (est.; the
  shared rule of the research): PILOT 1%, ENGINE 2% (each engine of a twin), WINGS 1.5%, TAIL
  0.5%, FUSELAGE 1.5%.
- **SEALED TANKS** weighs about **0.875 lb a US gallon** of the tanks it seals (est., the F4F-4's
  rate; on some Spitfires and the Hurricane I, only one tank), or the research's own sealing
  figure where it printed one in pounds (Q7: never per Imperial gallon).
- **Notes** keep their history. Those that said a plate was "added to the factory armour" are
  reworded, as each fit now stands alone.
- **The plane's gross weight** heads the table.
- **Old saves:** each plane gets the nearest-kit mapping from its armour step before #315 (the old
  `kArmour` table; `kOldArmour` in `core/upgrades.cpp` since) to its new fits.

## Old saves

- The progress format moves on (format 4; the paint looks took 3). An old file is known by its
  `<id>.armour` line.
- **The mapping, plane by plane,** is in `armour_old_saves.md`.
- **Each owned armour step converts** (owner): it becomes the nearest researched kit of the same
  name, or the closest one, in all the zones that kit covers, **owned and fitted**. A step that
  sealed the tanks also gives **SEALED TANKS**, owned and fitted.
- Nothing is refunded for armour.

## Enemies

Enemies still fly their factory fits here (`hangar_parts.md`, Enemies), so the enemy P-40E, F4F-4
and P-38F keep their factory kit and sealed tanks. **Enemy fits that grow with the waves** get their
own issue and design rounds after this one (owner, 2026-12-10), using these zones.

## Not in this

- Enemy fits (next issue).
- Armour drawn on the models (the visible-fits pull request).
- Wireframe or dashboard marks.

## Built in steps

1. This doc and #315.
2. **The regrouped ladders** (`wof-plane`), on an approval page for the owner. **Approved
   2026-12-10** (version 3): each ladder's "Armour by zone" section, 200 armour fits and SEALED
   TANKS on all 36 fighters. `tools/fit-data/gen.pl` stops at that section, as its ENGINE rows
   aren't the engine's.
3. **The code** (built 2026-12-12, closing #315), one pull request: the zones in the damage
   model, the fitting screen's zone list, TANKS, weight costs, prices, progress format 4 (the paint
   looks took 3) and the conversion, tuning keys (`kTuningFormat` 47: `upgrade.armour_pilot`
   becomes `upgrade.armour_share`, `price.armour` becomes `price.armour_zone`, and
   `price.sealed_tanks` and `upgrade.weight_*` are new). The armour fits' names, notes and weights
   are generated from the ladders' Armour-by-zone tables, as `tools/fit-data/gen.pl` does for the
   other researched parts; `factory_fits.md` section 3's armour rows are retired.

## Acceptance

- **Tests:**
  - each zone halves rounds and bursts on it, and only on it; collisions and fire are unchanged;
  - a pilot's wound takes twice the damage when the pilot is armoured;
  - one fit per zone; a kit covering two or three zones takes each one's place and takes off what
    each held;
  - sealed tanks halve leaks on any plane;
  - weight costs climb, speed and stall by the tuning values, and taking factory armour off gives
    them back;
  - prices: 500 a zone covered, 700 for sealed tanks, factory fits free;
  - old saves: every armour step converts to its mapped kit and, where it sealed, SEALED TANKS;
  - enemies stay on factory fits.
- **Looked at:** the ARMOUR row and its zone list on the fitting screen for a few planes, at the
  three zooms.

## The regroup's decisions (owner, 2026-12-10)

These were asked on the approval page (https://claude.ai/artifact/76apzfdESPFzuD6RJcep17): Q1-Q10 on
version 1, NQ1-NQ4 (raised by applying them) on version 2. All are answered.

| | Question | Decision |
|---|---|---|
| Q1 | Order within a zone | NONE on the top line, then the rest lightest first; a factory kit is marked FACTORY |
| Q2 | Kits split from their sealing, still named `ARMOUR, SEALED TANK(S)` | Rename them with the proposed names (e.g. P-40E `ARMOUR AND GLASS`, P-51D `HEAD AND BACK ARMOUR`), within 21 characters. The split notes are approved. The TANKS fit is named **SEALED TANKS**. |
| Q3 | A real kit built on an earlier kit | **The whole kit,** carrying the plates it included: Typhoon 875 lb, Hurricane IIc 445, Mosquito 940, F4U-1D 247 (PILOT and ENGINE), Bf 109F-4 146; the Fw 190A-3's 795, Ju 87D's 440 and Beaufighter's 470 as they were |
| Q4 | The Bf 109E-3's engine fit | Follows Q3: the whole 148 lb kit, PILOT and ENGINE, with its old name |
| Q5 | The F4F-4's factory kit | One 164 lb kit, step 0 of PILOT and ENGINE |
| Q6 | Kits whose weight is in the plane's figures | They weigh nothing, on every plane whose figures were measured with them; a bigger kit including one costs only what it adds (Weight, above) |
| Q7 | Sealing per US or Imperial gallon | **US gallon** everywhere: the British research figures are redone (e.g. Typhoon 135 to 160 lb) |
| Q8 | The Spitfire Vb/IX kit's lower-tank sealing | Split like every kit: the kit 143 lb, the sealing in SEALED TANKS |
| Q9 | Zones armoured only by a bigger kit | Every zone whose only fit is a kit covering other zones too gets its own field plate, by the shared rule |
| Q10 | Old saves owning today's step with it taken off | Always converted **owned and fitted**, as Old saves says |
| NQ1 | "Lightest first": by what a fit costs, or its whole weight | By **what it costs**, so a weightless kit comes straight after NONE |
| NQ2 | Q6's borderline cases | The Bf 110C (only its sealing weightless), Spitfire Vb and P-40B stay as regrouped. The **Beaufighter is charged in full** (303 and 470 lb), as the evidence that its figures include the armour is weak. |
| NQ3 | Q9 plates heavier than a weightless kit covering more | Keep them all: cheaper to buy, heavier to carry |
| NQ4 | The Spitfire I's sealed tanks | A real 1940 fit like the Vb's and IX's: the lower tank's Linatex cover, 40 lb |

Asked while the code was planned (PQ, 2026-12-10) and reviewed (R, 2026-12-12):

| | Question | Decision |
|---|---|---|
| PQ1 | A fit into one zone of a multi-zone kit | The **whole kit comes off**; its other zones go to NONE |
| PQ2 | Esc and Left in the zone list | **Up one level**: from a zone's fits to the zones, from the zones to the parts on ARMOUR |
| PQ3 | Two-seaters' gunners | PILOT armour **covers the gunners** too (crew armour) |
| R1 | The stats line's ARMOUR | The **count** (`2 ZONES, SEALED`); the zone list and the COVERS line give which |
| R2 | A factory kit's row while it's taken off | Still **FACTORY** |
| R3 | Training Options' "N of M" | ARMOUR **counts once** |

## Open questions

None.
