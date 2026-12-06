# Hangar fitting: a plane's parts, one by one

Written from the owner's four design rounds (2026-12-05/06). Issue: #262. It replaces the upgrade
rows of `aircraft_tree.md` (Upgrades) once built. Numbers marked **(start)** are tuning values.

## Purpose

Today each plane has one upgrade per row, bought once, and the engine upgrade adds a flat +10%
speed whatever the plane (which overshoots on late planes: about 480 mph for a P-51D). The owner
wants the hangar to work like a real workshop: **pick a plane, then fit it part by part**, each part
a short ladder of the fits that plane really had.

## The fitting screen

- **Selecting a plane opens its fitting screen** (owner). The hangar's plane list stays as it is;
  the plane's upgrade column becomes this screen.
- **No pictures of the plane** (owner, 2026-12-06: "Drop the images"): the screen is its name and figures, its parts and their fits.
- **Its parts listed**, and the selected part's **ladder of fits**.
- **Into and out of fitting** (owner, 2026-12-06): Enter on a plane you own makes it the one you fly
  and opens its fitting screen; buying one does the same. Left and right move between the parts and
  the fits. Esc goes back to the plane list, the cursor on Fly.
- **The plane list's right side** (owner, 2026-12-06) shows the highlighted plane's stats as fitted
  (factory for a plane you don't own): top speed, climb, stall, turn, endurance, guns, fire, armour
  and bombs, and its price if you don't own it.
- **The right panel follows the cursor** (owner, 2026-12-06): it always shows the highlighted
  part's ladder, so moving up and down the parts previews each part's fits; Right steps into it.
  The screen opens on the engine.
- **While you pick a fit, the left panel shows the plane's stats** (owner, 2026-12-06): top speed,
  climb, stall, turn, endurance, guns, fire, armour and bombs, as they would be with the highlighted
  fit, its changes from what is fitted now marked in green, on one line with the unit dropped
  (owner, 2026-12-06: `CLIMB 2,260 > 2,550`; the unchanged lines keep their units). Fire is two
  lines, FIRE (damage a second) and FIRING TIME. While you pick a part it
  shows the parts, each with its fit. The fit's numbers live there, so its details box keeps its
  name, what it bettered and why, its price and what Enter does.
- **Each fit shows** (owner): its real name and year (`MERLIN XII (SPITFIRE II)`, 1940); its price,
  or whether it's owned or fitted; and, highlighted, **what it fixed or bettered on the fit before**
  (owner, 2026-12-06), a sentence or two from the research, with no label in front. Its numbers
  are in the stats on the left.
- **The same screen everywhere** (owner): the hangar, the base shop (landing mid-run) and
  training's setup. Training fits anything free, as today.
- **Layout and controls,** as the approved mock-up (owner, 2026-12-06): the plane's name and key
  figures across the top; down the left the parts (or, while picking a fit, the stats); on the
  right the highlighted part's ladder, one fit a line with its year and its price or OWNED or
  FITTED, and the highlighted fit's details under it. Up and down move through a list, left and right between the parts and the
  ladder; Enter buys (two presses, as today) or fits an owned one; Esc goes back to the plane list.
  The parts list ends in a **BACK** row (owner, 2026-12-06), which Esc matches and the mouse
  clicks; the mouse clicks any of it.

## Parts and ladders

- **Every part has a ladder** (owner): engine, guns, fuel, armour, bombs, flaps, ammunition, the
  bomb sight, fire suppression, and the rear gunner on planes that carried one.
- **The bomb sight and fire suppression are parts of their own** (owner, 2026-12-06): BOMB SIGHT
  (none, then the sight) and FIRE SUPPRESSION (none, the extinguisher, the second bottle), on every
  plane.
- **Ammunition keeps the generic boxes** (owner, 2026-12-06): none, +50%, then double, the same on
  every plane, as today. A ladder has as many real steps as the plane had; some
  have only one.
- **The first step is the factory fit**, owned from the start. What a plane came with (today's
  FACTORY rows) is simply its first step.
- **Ladders stop at the plane's own variants** (owner). Fits from the type's sub-variants that
  aren't their own plane in the line count (the Spitfire II's Merlin XII on the Spitfire I, the
  P-40C's sealed tanks on the P-40B, the Bf 109E-4 and E-7's fits on the E-3), and so do real
  field mods. A plane that is in the line (the Spitfire Vb) never lends its fits, so the next plane
  always stays better.
- **Bought fits stay owned, and you choose which is fitted** (owner), one a part. So trade-offs
  work: the F4F-4's four guns with more rounds, or the Hurricane IIc's 40 mm against its four 20 mm.
- **Each fit sets real figures** (its speed, climb, guns, rounds, endurance, armour, bomb load),
  researched with sources, in place of the flat `upgrade.*` steps.
- **Fits you can see from outside show on the model** (owner): gun gondolas, drop tanks, bombs on
  racks, extra barrels, a different propeller. Engine and armour changes inside don't show.

## Prices

- **Priced by what it gives** (owner): each part has a base price **(start, `price.part.*`)**, and a
  fit costs the base price times its gain over the factory fit on the part's own measure:

  | Part | Measure |
  |---|---|
  | Engine | speed and climb |
  | Guns | damage a second |
  | Fuel | endurance |
  | Armour | protection |
  | Bombs | weight carried |
  | Flaps, ammunition, bomb sight, fire suppression, rear gunner | a set price each (owner,
  2026-12-06: tuning values, as today) |

  A fit that gives twice the gain costs twice as much. The factory fit costs nothing.

## Enemies

- **Enemies fly their factory fits** (owner), as today. They still grow stronger by climbing their
  line every 3 waves.

## Saved data

- `progress.txt` keeps, a plane at a time, the fits owned and the one fitted on each part. Its
  format moves on.
- **Old saves** (owner): every owned upgrade is **refunded as points**, at the price paid, when
  the researched ladders replace them (the second pass; owner, 2026-12-06). In the first pass the
  fits are today's upgrades, so they stay owned and fitted. The planes stay owned.

## Built in steps

1. This doc and its issue.
2. **A mock-up of the fitting screen** for one real plane, in the game's pixel style, for the owner
   to approve. Layout and control questions it raises go back to the owner.
3. **Ladder research** (`wof-plane`, research only) for all 43 planes, a few at a time: each part's
   real fits by the own-variants rule, with sources, year, figures, why it came in and what it bettered, and whether it shows
   on the model. One approval page per batch, as for the planes.
4. **The code**, possibly in two pull requests: first the system and the screen with today's
   one-step data, then the researched ladders and the visible fits. The first is built (2026-12-06):
   the fitting screen in the hangar, base and Training Options, with each plane's upgrade rows as
   one-step ladders, and the save keeping what's taken off (`unfitted`).

The fighters of 1943-45 (#247) carry on meanwhile, three planes a batch; their ladders come with
everyone's.

## Acceptance

- **Tests:**
  - every plane's ladders load, and the first step is its factory fit;
  - buying, owning and choosing fits;
  - prices follow the gain rule;
  - a fitted part changes the plane's figures;
  - old `progress.txt` files refund their upgrades;
  - enemies stay on factory fits;
  - the hangar, base shop and training open the same fitting screen.
- **Looked at:** the fitting screen for a few planes at the three zooms; visible fits on the sprites.

## Open questions

- None. The mock-up (https://claude.ai/artifact/QDm59ft9j3C63qaS7FCtY5) was approved by the owner on
  2026-12-06 ("Mockup is good"), settling the layout and controls.

## Factory names and fit notes (owner, 2026-12-06)

Seen on the first test build (v0.1.0-pre.75), two changes came in with the first code pass:

- **Step 0 names the real factory part**, not AS BUILT or STANDARD: the engine (`525 HP KESTREL IIS`),
  guns (`2 x VICKERS .303`), fuel tanks (`55 GAL TANK`, `400 L TANK`; TANK for a plane with one),
  bombs when carried, and ammunition (`600 ROUNDS A GUN`). A part the factory left empty says NONE.
  Names read like the upgrade labels, at most 21 characters, with commas in thousands and every
  engine in HP (German figures from the sources in hp, else converted from PS). The parts list
  names what is on each part, factory rows included.
- **Each fit's note** (the approved "what it bettered and why", which the first build lacked): a
  sentence or two for every step of every ladder, the factory part's a line of its history.
- Researched in `factory_fits.md` (wof-plane, sources there) and approved on its page. Owner's
  choices: commas and HP everywhere (today's upgrade labels too, the two Allisons as
  `1,150 HP V-1710 (P-40D)` and `1,325 HP V-1710 (P-40K)`); the P-40E's guns `6 x .50 BROWNING`; the
  P-12E's bombs 2 x 122 lb (244 lb, as the sources); the He 51B leaves the factory without bombs (they
  were the C-1/C-2's); the P-12E's belly tank and the P-36A's auxiliary tank are real fits; the Bf
  109B 670 HP, Bf 110C 2 x 1,085 HP and Ju 87D 1,380 HP where sources disagree.
- In the code: `core/fit_text`, generated from `factory_fits.md` section 3.
