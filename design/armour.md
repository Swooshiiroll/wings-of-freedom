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
| PILOT | the pilot (a two-seater's crew armour counts here; there is no gunner zone) |
| ENGINE | the engine, or both of a twin's: one fit covers both |
| WINGS | both wings |
| TAIL | the tail |
| FUSELAGE | the fuselage |

## What armour does

- **An armoured zone takes half damage** (`upgrade.armour_share`, 0.5 (start); one value for
  every fit, owner: "same for every fit"). On the pilot, a wound takes twice the damage to land.
- **It halves** gun and cannon rounds (fighters', gunners' and the flak guns' streams) and flak
  shell and bomb bursts. **It doesn't halve** collisions or fire.
- **Damage resistance, not HP** (owner): HP bars, stages and the damage wireframe stay as they
  are.

## Fitting armour

- **One fit per zone,** and every zone can be armoured at once (owner).
- **A zone holds one fit** (owner: no doubling up). A kit that covers two zones (the Typhoon's
  780 lb: ENGINE and PILOT) fills both, and fitting it takes off what either held. It shows in each
  zone it covers.
- **TANKS** is a row of its own inside ARMOUR (owner): **NONE** or **SEALED**, on **every plane**,
  as a field mod where the plane never had them. Sealed tanks halve leaks (`upgrade.sealed_leak`,
  0.5, as today). Kits no longer bring sealing with them: a kit that sealed the tanks is split into
  its armour (its zones) and SEALED (TANKS).
- **The fits are the research,** regrouped by zone (Data, below): real kits first, and field
  plates for the zones a plane never had armour for. No new research.
- **Factory armour** (the P-40E, F4F-4 and P-38F: a PILOT kit and SEALED tanks) comes fitted and
  free, and **can be taken off** (owner) to save its weight, by fitting NONE.

## Weight

Every fit weighs what the research gives it, alone (a plate no longer counts a kit it used to sit
on). For each **1%** of the plane's normal gross weight that armour adds (owner, 2026-12-10):

| | Change | Tuning |
|---|---|---|
| Climb | **-1%** | `upgrade.weight_climb`, 1.0 (start) |
| Top speed | **-0.3%** | `upgrade.weight_speed`, 0.3 (start) |
| Stall speed | **+0.5%** | `upgrade.weight_stall`, 0.5 (start), as wing loading works |

Taking factory armour off gives the same back. All five zones and sealed tanks come to about 8% on
a P-40E: climb -8%, speed -2.4%, stall +4%. Each plane's gross weight is the one its ladder's
plates were sized from.

## Prices

- **500 a zone** (`price.armour_zone`, start; owner): a two-zone kit costs the sum, 1,000.
- **Sealed tanks 700** (`price.sealed_tanks`, start; owner: dearer than a zone).
- Factory fits are free. Training fits anything free, as today.

These replace the gain rule's armour price (`hangar_parts.md`, prices by gain).

## The fitting screen

- **One ARMOUR row** in the parts list (owner), showing how many zones are armoured (`ARMOUR  2
  ZONES`, plus `SEALED` when the tanks are).
- **Choosing it opens the zones:** PILOT, ENGINE, WINGS, TAIL, FUSELAGE, TANKS and BACK, each with
  what's fitted. Choosing a zone shows its fits, NONE first, as any part's ladder.
- **The stats line** shows the changes in speed, climb and stall as for any fit, and ARMOUR lists
  the zones covered.
- The same screen in the hangar, the base shop and training.
- **Nothing new shows in flight** (owner): no wireframe marks.

## Data

`wof-plane` regroups each fighter's ARMOUR rows in `design/ladders/<id>.md` (36 fighters; the
F-22 takes none) into an **Armour by zone** table, for the owner to approve on a page before any
code (owner):

| Zone | Step | Name | Year | R/F | Covers | Weight (lb) | Note | Sources |
|---|---|---|---|---|---|---|---|---|

- **Step 0** of each zone is the factory fit: NONE, or the factory kit on the P-40E, F4F-4 and
  P-38F (PILOT, and SEALED in TANKS).
- **A two-zone kit** is listed in both zones, under the same name.
- **Weights are the fit's own:** a plate that sat on a kit loses the kit's weight, and a kit's
  sealing moves to TANKS.
- **TANKS SEALED** weighs the research's sealing figure where it has one, else about **0.875 lb a
  US gallon** of the factory tanks (est., the F4F-4's rate).
- **Notes** keep their history. Those that said a plate was "added to the factory armour" are
  reworded, as each fit now stands alone.
- **The plane's gross weight** heads the table.
- **Old saves:** each plane gets the nearest-kit mapping from today's armour step (`kArmour` in
  `core/upgrades.cpp`) to its new fits.

## Old saves

- The progress format moves on (format 3).
- **Each owned armour step converts** (owner): it becomes the nearest researched kit of the same
  name, or the closest one, in all the zones that kit covers, **owned and fitted**. A step that
  sealed the tanks also gives **TANKS: SEALED**, owned and fitted.
- Nothing is refunded for armour.

## Enemies

Enemies still fly their factory fits here (`hangar_parts.md`, Enemies), so the enemy P-40E, F4F-4
and P-38F keep their PILOT kit and sealed tanks. **Enemy fits that grow with the waves** get their
own issue and design rounds after this one (owner, 2026-12-10), using these zones.

## Not in this

- Enemy fits (next issue).
- Armour drawn on the models (the visible-fits pull request).
- Wireframe or dashboard marks.

## Built in steps

1. This doc and #315.
2. **The regrouped ladders** (`wof-plane`), on an approval page for the owner.
3. **The code,** one pull request: the zones in the damage model, the fitting screen's zone list,
   TANKS, weight costs, prices, progress format 3 and the conversion, tuning keys
   (`kTuningFormat` bumped).

## Acceptance

- **Tests:**
  - each zone halves rounds and bursts on it, and only on it; collisions and fire are unchanged;
  - a pilot's wound takes twice the damage when the pilot is armoured;
  - one fit per zone; a two-zone kit takes both zones' places and takes off what they held;
  - sealed tanks halve leaks on any plane;
  - weight costs climb, speed and stall by the tuning values, and taking factory armour off gives
    them back;
  - prices: 500 a zone covered, 700 for sealed tanks, factory fits free;
  - old saves: every armour step converts to its mapped kit and, where it sealed, TANKS: SEALED;
  - enemies stay on factory fits.
- **Looked at:** the ARMOUR row and its zone list on the fitting screen for a few planes, at the
  three zooms.

## Open questions

- **Order within a zone:** every fit protects the same, so the "least to most beneficial" order of
  `hangar_parts.md` doesn't decide it. Proposed: NONE, then by weight, lightest first. To confirm
  on the approval page.
