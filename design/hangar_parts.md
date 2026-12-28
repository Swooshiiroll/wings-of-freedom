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
- **Right in, Left out** (owner, 2026-12-09, #298): on the plane list, Right on a plane you own does
  what Enter does (in training, on any plane); on a plane to buy, or either secret plane, it does
  nothing, so buying stays on Enter. On the fitting screen opened from the plane list, Left on the
  parts (or on BACK) goes back to the plane list, the cursor on that plane; in the fits it still
  steps back to the parts first. The base shop's and Training Options' fitting screens don't close
  on Left (owner: only the hangar).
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
  ladder; Enter buys and fits (two presses, as today) or fits an owned one; Esc goes back to the plane list.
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
- **Any fit can be bought at any time** (assumed 2026-12-06, the owner not answering; to confirm):
  each priced by its gain over the factory fit, so alternatives sit side by side on one ladder.
  The first pass still buys tiers in order, as today's upgrades did.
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

## Ladder research, first answers (owner, 2026-12-06)

The second pass's research came back in six batches (`out/agents/plane/ladders/<id>.md`, one
approval page each). Answers that cover every plane:

- **Factory armour stays NONE where the game has it so** (the Bf 109F-4, Fw 190A-3, P-40B,
  Hurricane IIc, Spitfire Vb, and the Bf 110C's tanks), even where the real plane had armour from
  the factory: armour stays something to buy.
- **A step may pass the next plane in the line** when it comes from the plane's own variant outside
  the line (the P-47M engine, the F4U-4 engine, the P-51B's boost steps, the Fury I's Kestrel XVI):
  real is real.
- **New calibres: 30 mm, 37 mm and 57 mm** (the MK 101 and MK 108, the BK 3.7, the Molins gun), so
  those fits become steps.
- **Names lose their horsepower and their variant** to free up room: `1,150 HP V-1710 (P-40D)`
  becomes the engine's own name, and `(P-40D)` goes from every fit's name (the note says where a
  fit came from). The horsepower moves to the stats, as its own line.
- **Prototypes and trial fits count** (owner, 2026-12-06) when they have valid data (figures a
  source measured or printed, not our estimate) and outperform the fit before them on the part's own
  measure. The first pass left them out; each ladder is checked again for them. The lending rule
  still holds: a prototype lends only to the line plane of its own type.

## Ladder rules from the question rounds (owner, 2026-12-06)

- **Stripped machines don't count.** A record or unarmed machine's figures (the Speed Spitfire, the
  XF4F-5 as flown, MP469) give no step. A light but armed prototype counts with a like-for-like
  estimate for the armed plane.
- **Engine gains count at the plane's best height**, with the climb counted fully (the +12 and +16 lb
  boosts, the Merlin 50M): no low-level speed stat.
- **A later engine from a heavier variant** gets an engine-alone estimate for the lighter plane
  (power at height, scaled; marked est.), so each step is a real gain.
- **The lending rule applies within a type only:** a Spitfire may carry the Merlin XX although it is
  the Hurricane IIc's factory engine.
- **Steps that help only high up** (GM-1, the DB 605AS, the D-9's boost kit, the HF IX's Merlin 70)
  count by a higher ceiling.
- **Unrecorded field mods kept from today's upgrades stay**, marked FIELD MOD.
- **Estimated rounds may stand in** where everything else about a gun fit is sourced (marked est.).
- **Armour by zone.** The ARMOUR part's fits protect zones of the damage model: the pilot, the
  engine(s), the wings, the tail and the fuselage. A fit covers the zones it really covered (the
  Typhoon's 780 lb: the engine and the pilot) and halves damage there; sealed tanks still halve
  leaks. One fitted at a time. Real kits first, researched per plane, with field-mod plates filling
  the zones a plane never had armour for. Armour costs speed and climb by its weight.
  *Redesigned 2026-12-10 in `armour.md` (#315): one fit per zone, every zone at once, and sealed
  tanks a row of their own.*
- **More lenders:** the Bf 109K lends to the G-6 (by type and date), and the production two-stage
  Mosquitoes (B.IX, B.XVI, NF.30) to the FB.VI.
- **Calibres:** 23 mm joins the 30, 37 and 57 mm (the XP-36F's Madsens).
- **Per-plane answers** from the rounds are kept with the research (`out/agents/plane/ladders/`,
  applied in the final revision): among them the Fw 190A-3's V16 DB 603A, the Tempest V's Sabre IV,
  the P-36A's XP-37 and the Typhoon's Sabre IV (on Napier's claim) are in; the Hurricane I's IIB
  fits go to the IIc; the Spitfire IX's Merlin 63 and the Tempest's 150-grade step go.

## Later (owner, 2026-12-06)

Raised by the ladder research, to design after the second pass:
- **Mixed bomb loads** (two bomb weights at once: the Spitfire IX's 500 lb and 2 x 250 lb).
- **Griffon Spitfires** (the Mk XII and XIV) as lenders to the Spitfire IX.
- **Fits that change two parts** (the Beaufighter's wing tanks that took its wing guns' place).
- **A gun-sight part:** ring and bead, reflector, then a gyro sight with a lead marker.

## New calibres (owner, 2026-12-06, #265)

Approved from wof-plane's research (`design/calibres.md`): damage by the cube root of shell
weight against the 20 mm's 8 at 0.12 kg (the MK 108 by its explosive content), speed by muzzle
velocity against the Hispano's 2,880 ft/s.

| Calibre | Gun | Damage a hit | Speed (u/s) | Life (s) | Tracers |
|---|---|---|---|---|---|
| Cannon23 | Madsen 23 mm (est.: forum figures) | 9 | 283 | 0.8 | one in three |
| Cannon30 | MK 108 | 13 | 196 | 1.0 | one in three |
| Cannon30L | MK 101 | 11 | 356 | 0.8 | one in three |
| Cannon37 | BK 3,7 (HE/AP) | 14 | 314 | 0.8 | every round |
| Cannon57 | Molins 6-pdr | 23 | 346 | 0.8 | every round |

## The second pass in code (owner, 2026-12-07, #267)

The researched ladders (`design/ladders/<id>.md`) become the 23 built fighters' fits. Settled in two
question rounds on 2026-12-07.

### Scope

- **One pull request** (owner): the real fits, owning any fit in any order, `progress.txt` format 2
  and the refund. Then armour by zone and weight, then the visible fits on the models, each a pull
  request of its own.
- **Researched parts in this pass:** ENGINE, GUNS, FUEL, BOMBS and WING FLAPS take their ladders
  from the research. ARMOUR keeps today's one step until the armour pull request, which brings its
  researched ladder with the zones and weights.
- **Generic parts** stay as today, as ladders: BOMB SIGHT (none, the sight), FIRE SUPPRESSION
  (none, the extinguisher, the second bottle), AMMUNITION (factory, +50%, double), REAR GUNNER
  (none, the gunner).
- **The fighters of 1943-45 (#247)** get their fits with their models. The secret planes take none.
- **Enemies fly factory fits**, as today.

### What a fit sets

- **ENGINE:** power (`hp`, shown, each engine on a twin), top speed, climb and, where the research
  gives one, the ceiling (owner: the fit's ceiling becomes the plane's; #259 fades each plane's climb
  at its own). The figures are those in each fit's row (speed at best height, climb counted fully,
  marked est. where estimated).
- **GUNS:** the pilot's guns, as the row lists them (calibre, rate, rounds, place, barrels); a rear
  gunner's gun is kept as it is.
- **FUEL:** endurance. A cost applies **only where the research measured one** (owner): the
  Spitfire I's 40 gal wing tank 26 mph slower; the Spitfire Vb's 90 gal slipper tank 337.5 mph
  against 354 and 2,145 ft/min against 2,660, each taken as a share of the plane's speed and climb.
- **BOMBS:** the number and weight of bombs.
- **AMMUNITION** multiplies the rounds of whichever guns are fitted, the rear gunner's too, as
  today.
- **The figures** come from one hand-checked table, `design/fit_figures.md`, read off each row's
  Figures column (the game's speeds and climbs match every factory row's), and a generator turns it
  and the ladders' names, years and notes into the code, as `tools/fit-text/gen.pl` does now.

### Owning and fitting

- **Each part keeps the fits you own and the one fitted.** The factory fit is owned from the start.
  Any fit can be bought at any time (owner, 2026-12-07); buying takes two presses, fitting an owned
  one one press. A fit you buy is fitted at once, in place of the one on that part, which stays
  owned (owner, 2026-12-20, #414, v0.1.1-2; until then a third press fitted it). The first press
  turns the fit's price on its row into **BUY?**, and the hint under the ladder reads ENTER TWICE:
  BUY AND FIT, then ENTER AGAIN: BUY AND FIT.
- **Prices** (owner): each part's base price buys a set gain over the factory fit, and a fit costs
  in proportion, never under a quarter of the base price. All (start) values in `tuning.txt`:

  | Part | Base price | Buys | Measure |
  |---|---|---|---|
  | Engine | 800 (`price.engine`) | +10% | top speed and climb, the two gains averaged |
  | Guns | 800 (`price.guns`) | +25% | fire (damage a second) |
  | Fuel | 500 (`price.fuel`) | +45% | endurance |
  | Bombs | 500 (`price.bombs`) | 500 lb | the weight carried, all bombs together |
  | Floor | | | a quarter of the base price (`price.fit_floor`) |

  A fit with little or no gain on its measure (the F4F-4's four guns with more rounds, the P-40N's
  Allison) costs the floor. A GM-1 step is priced by its engine's speed and climb over the
  factory fit, so it costs as much as the engine it goes on; its higher ceiling isn't counted. The
  generic parts keep today's set prices. Prices round to the nearest 100 (owner, 2026-12-07), the
  floor too.
- **Each ladder is in order of benefit** (owner, 2026-12-07: "from least beneficial to most
  beneficial, which also aligns with cost"): the factory fit first, then the fits by their gain
  on the part's measure, so by price; a tie (a GM-1 step and its engine) puts the higher ceiling
  last. The order is worked out at the default calibres, so tuning never reshuffles it, and the
  steps keep their research numbers in `progress.txt`: only the rows move.
- **Stacked generic fits are bought in order** (owner, 2026-12-07): double ammunition needs the
  +50% boxes first, the second bottle the extinguisher, at today's prices.
- **Training** fits anything free, as today, and keeps what you fit on each plane.

### The stats

- **A POWER line** (owner) heads the stats on the plane list and while picking a fit:
  `POWER 1,150 HP`, a twin `POWER 2 x 1,085 HP`; a change reads `POWER 1,150 > 1,300`.

### Saved data

- **`progress.txt` format 2:** a plane's line for each part lists the fits owned and the one
  fitted.
- **Old saves** (owner, 2026-12-07): every plane goes back to its factory fits on every part, the
  unchanged ones too, and the points paid for all its upgrades come back, at today's prices. Planes stay owned. The hangar says so once.
- **With save slots** (#268, merged first): progress lives in `saves/<name>.txt`, so the refund
  happens as a slot is opened (`from_slot` with the tuning's prices). The slot is saved straight
  after, as every opened slot is, so it's refunded only once; a slot from an older version is
  backed up before it opens, as design/saves.md has it.

### Built (#267)

- `core/fit_data` (generated by `tools/fit-data/gen.pl` from the ladders and
  `design/fit_figures.md`) holds the 23 fighters' 268 researched steps; `core/upgrades` turns an
  `Outfit` (the fitted step of each part) into a plane's figures; `core/fitting` prices a fit by its
  gain; `core/progress` keeps each part's owned steps and the outfit (format 2) and refunds a
  format-1 file.
- **One measured cost beyond the question round:** the XP-36F's Madsens, 265 mph against the
  P-36A's 313 (Baugher), a gun fit's cost, by the owner's rule that measured costs apply. The
  research had left it uncharged only because the guns part had no costs then.
- **Today's armour names** stay until the armour pull request: three are longer than a fit row's 21
  characters and are cut with a `.` (`ARMOUR GLASS, TANK PLATE`, `ARMOUR, ARMOURED SCREEN`,
  `UNDER-SEAT ARMOUR (VC)`).

### Built for the fighters of 1943-45 (#247, 2026-12-07)

- **The 13 new fighters' fits** come the same way, from their ladders and `fit_figures.md`: 166
  more researched steps, 434 in all. Each came with flaps from the factory.
- **Armour** (owner, 2026-12-07): none of the 13 has factory armour in the game. Its real factory
  kit (its ladder's ARMOUR 0; the Fw 190A-8's ARMOUR 1, its step 0 being NONE) is its one armour
  step to buy, named after the kit, until the armour pull request. A kit that sealed the tanks
  halves a leak, as the P-36A's does (all but the Spitfire IX's).
- **Two more measured costs,** by the owner's rule: the Bf 109G-6's R6 gondolas (8 km/h slower)
  and R IV MK 108 mock-ups (322 mph against 326), each 0.988 of its speed.
- **Left out until the system has a place for them:** the Spitfire IX's `500 LB + 2 x 250 LB` (a
  mixed bomb load), and its 500 lb bomb's measured 22 mph (a bomb fit has no cost yet, as the Bf
  109E-3's 500 kg bomb). `fit_figures.md` lists them.
- **Answered by the owner (2026-12-07):**
  - **The G-6's gondola costs** stay, 0.988 each.
  - **Sealed tanks:** a bought kit with sealed tanks halves leaks (all but the Spitfire IX's).
  - **The F6F-3's R-2800-18W** stays at 2,100 hp.
  - **Kit notes:** every armour-kit note that said "as built" or "from the factory" is reworded,
    keeping its history, so none implies the kit comes fitted (`THE REAL FACTORY KIT: ...`).

### Answered while building (owner, 2026-12-07)

- **Green for better, red for worse:** while picking a fit, a changed stat is green when it
  improves and red when it gets worse (a lower stall speed or turn time is better).
- **A CEILING line** after CLIMB, on the plane list and while picking a fit (feet, or metres in
  metric units), so a GM-1 step shows what it does.
- **The Beaufighter's 74 gal wing tanks** keep the Brownings until "fits that change two parts"
  (Later) is built; their note no longer says the guns go.

### Open questions

- None.
