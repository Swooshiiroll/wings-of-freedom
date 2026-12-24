# Engine sounds: the families (#407, for S2 #211)

Research for the engine recipes: which real engine every plane and engine fit uses, how the
engines group into sound families, the facts each family's recipe is built from, and real
recordings pictured as references. **The recipes** (24, one per family) and how each compares
with its recordings are in The recipes, below; the game's table of every plane and step is
`core/engine_sound.cpp` (The game's table). Each plane's cockpit, open or closed, for Sound Mode
is in Each plane's cockpit.

**Being redone (owner, 2026-12-20):** every engine modelled from its real specs, a family at a time,
in `design/sound_engine_model.md`. Eighteen of the 24 play the model in the game (all but the Wasp,
Twin Wasp, Cyclone, Mercury and Hercules, and the jet), and their recipes here only if their spec is
broken or missing.

**Japan's engines (2026-12-22):** five more families, 20 to 24, and a row for each of Japan's twelve
fighters (Japan's engines, below). Asked for by the contributor, 2026-12-22; the owner's and the
contributor's ears pending. The owner's nineteen families and rules are as they were.

## The owner's rules (2026-12-19)

- **Every sound matches the real one, in 8-bit fashion:** the synth's chip waveforms and noise,
  with full detail (filters, smooth fades). Not strict NES limits, and no bit-crush.
  - **The engines since 2026-12-20: rounder and warmer** (owner: "I'd still like to make the engine
    sounds less harsh"): a deliberate step away from the chip waveforms' buzz, more like a real
    engine's rumble even if less chiptune. Rounded tones and a dark, soft bark, their filters
    following the rpm, if less far than the pitch: rounder at idle and cruise too, though less
    than at full throttle (The warm rework).
- **One recipe per real engine family:** 19 of them (the answers below). Planes that share an
  engine sound alike, and an engine fit that changes the engine changes the sound. This replaces
  `design/sound.md`'s `engine-<plane id>` rule.
- **A recipe is written at full throttle,** at its family's rated rpm (its `rpm` line,
  `design/sound.md`, Engine lines): the game maps the throttle to its 500-3000 line
  (`engine_rpm`) and plays the recipe at that rpm share times the engine's rated rpm over the recipe's. So a
  Merlin recipe's firing note is written at 300 Hz (3,000 rpm) and a Sabre's at 740 Hz
  (3,700 rpm), each plays at a sixth of that at idle, and a Sabre IV (4,000 rpm) plays the Sabre
  recipe 4,000 / 3,700 higher.
- **Real recordings are references only,** kept outside the repo in
  `../WingsOfFreedom-references/sound/<family>/` (beside the repo): never shipped,
  sampled or committed. They're pictured like our sheet (`--ref-sheet`, `design/sound.md`), and
  the owner judges by ear.

**The owner's answers** (2026-12-19, to the questions at the end):

1. **The Merlin splits** into single-stage and two-stage. Single-stage: the Hurricanes, the early
   Spitfires, the P-40E's V-1650-1 and the Mosquito's Merlin 25. Two-stage: the Spitfire IX, the
   P-51B and D, and the Mosquito's MERLIN 72.
2. **The Jumo 213 is its own family;** the Bf 109B and Ju 87 share the Jumo 210/211.
3. **The two turbo engines get their own families,** each with a softer bark and a turbo whine:
   the Allison turbo (the P-38, and the P-36's V-1710-11 TURBO step) and the Double Wasp turbo
   (the P-47, its R-2800-57 CH-5 step too). So 19 families.
4. **Each engine plays its family's recipe higher or lower** by its rated rpm (a pitch factor), no
   extra recipes.
5. **Each plane's prop sets its own blade-pass beat,** so a prop-only fit is heard.
6. **Each fit step sounds as its own real engine:** the P-40E's step 2 onwards is an Allison
   again, and the Mosquito's step 2 is a Merlin 25.
7. **Three new synth tools:** the bark, a separate whine, and pulse roughness.
8. **Every plane with 2 engines** has two engines slightly apart in pitch, so they beat.
9. **The jet has its own idle share;** the pistons keep the 500-3000 mapping.
10. **References: free licences only.** No GFDL-only and no unlicensed recordings: keep what's
    here, add only free-licensed ones.
11. **`--ref-mark` stays.**

## Reading the numbers

- **Firing frequency** (four-stroke): rpm / 60 x cylinders / 2. The engine's basic note: how
  many exhaust pulses a second.
- **Prop blade-pass:** rpm x reduction / 60 x blades. The prop's beat, a fixed share of the
  firing frequency for a given engine and prop, so it follows the throttle with it.
- **Engine orders:** a line at rpm / 60 x N is the Nth order. A V12's firing is the 6th; one bank
  heard on its own (six stubs on one side) is the 3rd, half the firing frequency. Uneven
  cylinders add half orders, which is the roughness of a radial or a tired engine.
- **Rated rpm** is the take-off or combat rating, the full throttle a recipe is written at.
- Figures marked *(not confirmed)* are from memory or a single weak source: check them before a
  recipe leans on them.

## The families

Twenty-four: Japan's five (20 to 24, asked for by the contributor, 2026-12-22; Japan's engines) and
the owner's nineteen (the owner's answers 1-3): the owner's fifteen (the Griffon dropped: no plane or fit
uses one), with the Merlin two-stage, the Jumo 213 and the two turbos split off. The recipe is
`assets/sound/engine-<id>.txt`; "written at" is its `rpm` line, and each engine plays it times
its own rated rpm over that.

| # | Family | Recipe id | Layout | Rated rpm | Written at | Firing there | Prop blade-pass | Planes and steps | Recordings |
|---|---|---|---|---|---|---|---|---|---|
| 1 | Kestrel | `kestrel` | 60° V12, 21.25 L, geared 0.553 | 2,700-3,000 | 2,750 | 275 Hz | 50-55 Hz (2-blade) | fury1, heyford; bf109b 1 | none |
| 2 | Merlin (single-stage) | `merlin` | 60° V12, 27 L, geared 0.477 / 0.42 | 3,000 | 3,000 | 300 Hz | 63-72 Hz (3-blade) | hurricane1, spitfire1, hurricane2c, spitfire5b, mosquito6 0 and 2; p40e 1 | 2 |
| 3 | Merlin two-stage | `merlin-2stage` | as 2, two-stage supercharger, intercooler | 3,000 | 3,000 | 300 Hz | 63-96 Hz (4-blade; the Mosquito's 3) | spitfire9, p51b, p51d; mosquito6 1 | 2 |
| 4 | Mercury | `mercury` | 9-cyl radial, 24.9 L, geared 0.5 | 2,750 | 2,750 | 206 Hz | 46 Hz (2-blade), 69 (3) | gauntlet2, gladiator1, blenheim1 | none |
| 5 | Hercules | `hercules` | 14-cyl sleeve-valve radial, 38.7 L, geared 0.444 | 2,800 | 2,800 | 327 Hz | 62 Hz (3-blade) | beaufighter1 | none |
| 6 | Sabre | `sabre` | H-24 sleeve valve, 36.7 L, geared 0.274 | 3,700-4,000 | 3,700 | 740 Hz | 51 Hz (3-blade), 68-73 (4) | typhoon1b, tempest5 | none |
| 7 | BMW VI | `bmw6` | 60° V12, 46.9 L, direct drive (the U geared) | 1,700-2,000 | 1,700 | 170 Hz | 57 Hz (2-blade), 35 (the U's), 100 (the Ki-10's 3) | he51b, ar65, do23g, ki10 | none |
| 8 | Jumo 210/211 | `jumo` | inverted V12, 19.7 / 35 L | 2,600-2,700 | 2,700 | 270 Hz | 58 Hz (2-blade), 77-80 (3) | bf109b 0, 2-3; ju87d | none |
| 9 | Jumo 213 | `jumo-213` | inverted V12, 35 L | 3,250 | 3,250 | 325 Hz | 68 Hz (3-blade, reduction not confirmed) | fw190d9 | none |
| 10 | DB 60x | `db60x` | inverted 60° V12, 33.9-44.5 L | 2,400-2,800 | 2,600 | 260 Hz | 70-87 Hz (3-blade) | bf109e3, bf109f4, bf109g6, bf110c, he111b, ki61; fw190a3 2 | 2 |
| 11 | BMW 801 | `bmw801` | 14-cyl radial, 41.8 L, cooling fan | 2,450-2,700 | 2,700 | 315 Hz | 67-73 Hz (3-blade); fan 929 Hz | fw190a3 0-1, fw190a8, fw190f8 | 1 |
| 12 | Allison V-1710 | `allison` | 60° V12, 28 L, geared 0.5 | 3,000 | 3,000 | 300 Hz | 75 Hz (3-blade), 100 (4) | p40b, p40e 0 and 2-4 | 1 |
| 13 | Allison turbo | `allison-turbo` | as 12, exhaust through turbo-superchargers | 3,000 | 3,000 | 300 Hz | 75 Hz (3-blade) | p38f; p36a 1 | 1 |
| 14 | Wasp (R-1340) | `wasp` | 9-cyl radial, 22 L, direct drive | 2,250 | 2,250 | 169 Hz | 75 Hz (2-blade) | p12e, p26a | 1 |
| 15 | Twin Wasp (R-1830) | `twin-wasp` | 14-cyl radial, 30 L, geared 0.5625 | 2,700 | 2,700 | 315 Hz | 76 Hz (3-blade) | p36a 0 and 2, f4f4 0 | none |
| 16 | Double Wasp (R-2800) | `double-wasp` | 18-cyl radial, 45.9 L, geared 0.5 | 2,700-2,800 | 2,700 | 405 Hz | 68 Hz (3-blade), 93 (4) | f6f3, f4u1d | 2 |
| 17 | Double Wasp turbo | `double-wasp-turbo` | as 16, exhaust through a turbo-supercharger | 2,700-2,800 | 2,700 | 405 Hz | 90-93 Hz (4-blade) | p47d | 1 |
| 18 | Cyclone (R-1820) | `cyclone` | 9-cyl radial, 29.9 L | 1,900-2,700 | 2,200 | 165 Hz | 62-76 Hz (2- and 3-blade) | b10b, b6a; p36a 3, f4f4 1 | 2 |
| 19 | Jet (F119) | `jet` | twin-spool afterburning turbofan | - | (idle 0.6) | none (broadband) | - | f22 | 1 (music over it) |
| 20 | Kotobuki | `kotobuki` | 9-cyl radial, 24.1 L, collector ring; direct drive or geared 0.6875 | 2,300-2,600 | 2,600 | 195 Hz | 60-77 Hz (2-blade), 89 (3) | a2n, a5m4, ki27b | none |
| 21 | Sakae | `sakae` | 14-cyl radial, 27.9 L, collector ring, geared 0.6875 | 2,550-2,700 | 2,700 | 315 Hz | 62 Hz (2-blade), 88-93 (3) | a6m2, ki43, ki45 | none |
| 22 | Sakae stacks | `sakae-stacks` | as 21, separate thrust stacks, geared 0.5833 | 2,750 | 2,750 | 321 Hz | 80 Hz (3-blade) | a6m5 | none |
| 23 | Ha-109 | `ha109` | 14-cyl radial, 37.5 L, collector ring, geared 0.6875 | 2,650 | 2,650 | 309 Hz | 91 Hz (3-blade) | ki44 | none |
| 24 | Homare | `homare` | 18-cyl radial, 35.8 L, separate stacks, geared 0.5 | 2,900-3,000 | 3,000 | 450 Hz | 97-100 Hz (4-blade) | ki84, n1k2 | none |

## Every plane and engine fit

From `src/core/planes.cpp`, `design/planes/*.md` and the ENGINE rows of `design/ladders/*.md`
(armour rows left out). A step names the fit the plane has at that engine level. "Same engine" is
a boost, fuel or injection fit on the engine already fitted: same family, same sound under the
owner's rule.

| Plane | As built | Engine fits (step: fit, engine, family) |
|---|---|---|
| p12e | R-1340-17 Wasp | 1: R-1340-19, Wasp |
| p26a | R-1340-27 Wasp | 1: R-1340-33, Wasp |
| p36a | R-1830-13 Twin Wasp | 1: V-1710-11 TURBO, **Allison turbo**; 2: R-1830-17, Twin Wasp; 3: R-1820-95 CYCLONE, **Cyclone** |
| bf109b | Jumo 210D | 1: KESTREL VI, **Kestrel**; 2: HAMILTON PROPELLER, Jumo (prop only: 2-blade metal for wooden); 3: JUMO 210GA, Jumo |
| he51b | BMW VI 7.3Z | 1: BOOSTED BMW VI, same engine |
| ar65 | BMW VI 7.3Z | 1: BOOSTED BMW VI, same engine |
| b10b | 2 x R-1820-33 Cyclone | none (enemy bomber) |
| b6a | 2 x R-1820-1 Cyclone | none (enemy bomber) |
| he111b | 2 x DB 600C/G | none (enemy bomber) |
| do23g | 2 x BMW VI U (geared) | none (enemy bomber) |
| f22 | 2 x F119-PW-100 | none |
| fury1 | Kestrel IIS | 1: KESTREL S; 2: KESTREL VI; 3: KESTREL XVI (all Kestrel) |
| gauntlet2 | Mercury VI S2 | 1: FAIREY 3-BLADE PROP, Mercury (prop only: 3-blade metal for 2-blade wooden) |
| gladiator1 | Mercury IX | 1: MERCURY VIIIA (Mk II), Mercury, with a 3-blade metal prop for the 2-blade wooden |
| heyford | 2 x Kestrel IIIS | none |
| blenheim1 | 2 x Mercury VIII | none |
| hurricane1 | Merlin III | 1: 100 OCTANE +12 LB, same; 2: +16 LB BOOST, same; 3: PACKARD MERLIN 29, Merlin single-stage |
| spitfire1 | Merlin III | 1: +12 LB, same; 2: MERLIN XX, Merlin single-stage; 3: MERLIN XII, Merlin single-stage |
| bf109e3 | DB 601A | 1: DB 601AA; 2: DB 601N; 3: DB 601N WITH GM-1 (all DB 60x) |
| bf109f4 | DB 601E | 1: DB 601E 1.42 ATA, same; 2: WITH GM-1, same |
| fw190a3 | BMW 801D-2 | 1: BMW 801D-2 1.42 ATA, same; 2: DB 603A, **DB 60x** |
| bf110c | 2 x DB 601A | 1: 2 x DB 601N; 2: 2 x DB 601F; 3: 2 x DB 605B; 4: 2 x DB 605B WITH GM-1 (all DB 60x) |
| ju87d | Jumo 211J | 1: JUMO 211P, Jumo |
| p40b | V-1710-33 | 1: V-1710-39, Allison |
| p40e | V-1710-39 | 1: V-1650-1 MERLIN, **Merlin single-stage**; 2: V-1710-73; 3: V-1710-81; 4: V-1710-121 (all Allison) |
| f4f4 | R-1830-86 Twin Wasp | 1: R-1820-56 CYCLONE, **Cyclone** |
| p38f | 2 x V-1710-49/53 (turbo) | 1: 2 x V-1710-89/91; 2: CHIN INTERCOOLERS, same; 3: 2 x V-1710-75/77 (all Allison turbo) |
| beaufighter1 | 2 x Hercules XI | 1: 2 x HERCULES VI, Hercules |
| hurricane2c | Merlin XX | 1: +14 LB, same |
| spitfire5b | Merlin 45 | 1: +16 LB, same; 2: MERLIN 50M, Merlin single-stage |
| bf109g6 | DB 605A-1 | 1: GM-1, same; 2: DB 605AM; 3: DB 605AS; 4: DB 605DB; 5: DB 605DC 1.98 ATA (all DB 60x) |
| fw190a8 | BMW 801D-2 | 1: GM-1, same; 2: BMW 801 TS, BMW 801 |
| fw190f8 | BMW 801D-2 | 1: BMW 801 TS, BMW 801 |
| fw190d9 | Jumo 213A | 1: BOOST KIT, same; 2: MW 50, same |
| typhoon1b | Sabre II | 1: +9 LB, same; 2: SABRE IV; 3: SABRE IIB (all Sabre) |
| tempest5 | Sabre IIA | 1: SABRE IV (4,000 rpm); 2: SABRE IIB (3,850 rpm) (both Sabre) |
| spitfire9 | Merlin 61 | 1: MERLIN 66; 2: MERLIN 70; 3: 66 AT +25 LB (all Merlin two-stage) |
| mosquito6 | 2 x Merlin 25 | 1: 2 x MERLIN 72, **Merlin two-stage**; 2: +25 LB, **Merlin single-stage** (the Merlin 25's own rating, so the step is a Merlin 25 again: owner) |
| p47d | R-2800-63 (turbo) | 1: PADDLE-BLADE PROP, same (prop only); 2: 70 IN HG, same; 3: R-2800-57 CH-5 TURBO (all Double Wasp turbo) |
| f6f3 | R-2800-10 | 1: R-2800-10W, same; 2: R-2800-18W (4-blade prop), Double Wasp |
| p51b | V-1650-3 | 1: V-1650-7; 2: 75 IN, same; 3: MERLIN 100; 4: +25 LB, same (all Merlin two-stage) |
| f4u1d | R-2800-8W | 1: R-2800-18W (4-blade, 2,800 rpm), Double Wasp |
| p51d | V-1650-7 | 1: 75 IN, same; 2: +25 LB, same |

Japan's twelve, as built, are in Japan's engines (below), with their engine fits.

**Fits that change the family** (in bold above): p36a's V-1710-11 TURBO and R-1820-95 CYCLONE,
bf109b's KESTREL VI, fw190a3's DB 603A, p40e's V-1650-1 MERLIN (and back to the Allison from
step 2), f4f4's R-1820-56 CYCLONE, and mosquito6's MERLIN 72 (and back to the Merlin 25 at
step 2). Each step sounds as its own engine (owner's answer 6).

## The game's table

**Where it lives** (decided 2026-12-19, told to the owner): the spec first had the main session
tag the fit data (ladders → `tools/fit-data/gen.pl` → `fit_data.cpp`). Instead the sound's data
sits in its own table beside the ladders, owned by `wof-sound`, so the fit data stays untouched
and the tests check the table against it.

`core/engine_sound.cpp` holds every plane and engine step, 149 in all (121, and Japan's 28
since 2026-12-22): each step's own real
engine (owner's answer 6), its family, its rated rpm, its prop's blades and reduction, and from
the plane, how many engines (`PlaneType::engines`). The tests (`tests/test_engine_sound.cpp`)
check that every plane has its step 0 and every engine step of every ladder its row, and nothing
else; and that each row is its ladder step's engine: a step that names an engine names the row's
in its first words (`DB 601N WITH GM-1`, a twin's `2 x MERLIN 72`), and a step that names none (a
boost, fuel or prop step) repeats the engine of an earlier step that names it. So a ladder step
that's reordered, or changes its engine, fails them.

- **Blade-pass** is rated rpm x reduction x blades / 60, at full throttle; the prop voice plays
  it (owner's answer 5). **Factor** is the rated rpm over the family recipe's `rpm` line: the
  recipe plays that much higher or lower (answer 4).
- **A boost, fuel or prop step** repeats its engine's row, a prop step with its own blades.
- **Twins** (the plane marked) play two engines, the second `sound.twin_detune` faster
  (answer 8). The jet has no rpm, prop or factor: its recipe's `idle` share moves it (answer 9).
- **Not confirmed** (from memory or a single weak source; check before leaning on them) are
  marked `*` and listed below the table.

| Plane | Step | Engine | Family | Rated rpm | Blades | Reduction | Blade-pass Hz | Factor |
|---|---|---|---|---|---|---|---|---|
| p12e | 0 | R-1340-17 WASP | Wasp | 2,250 | 2 | 1 (direct)* | 75.0 | 1.00 |
|  | 1 | R-1340-19 WASP | Wasp | 2,250 | 2 | 1 (direct)* | 75.0 | 1.00 |
| p26a | 0 | R-1340-27 WASP | Wasp | 2,250 | 2 | 1 (direct)* | 75.0 | 1.00 |
|  | 1 | R-1340-33 WASP | Wasp | 2,250 | 2 | 1 (direct)* | 75.0 | 1.00 |
| p36a | 0 | R-1830-13 TWIN WASP | Twin Wasp | 2,700 | 3 | 0.5625 | 75.9 | 1.00 |
|  | 1 | V-1710-11 TURBO | Allison turbo | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 2 | R-1830-17 TWIN WASP | Twin Wasp | 2,700 | 3 | 0.5625 | 75.9 | 1.00 |
|  | 3 | R-1820-95 CYCLONE | Cyclone | 2,500* | 3 | 0.5625* | 70.3 | 1.14 |
| p40b | 0 | V-1710-33 | Allison | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 1 | V-1710-39 | Allison | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
| p40e | 0 | V-1710-39 | Allison | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 1 | V-1650-1 MERLIN | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 2 | V-1710-73 | Allison | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 3 | V-1710-81 | Allison | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 4 | V-1710-121 | Allison | 3,000 | 4 | 0.5 | 100.0 | 1.00 |
| f4f4 | 0 | R-1830-86 TWIN WASP | Twin Wasp | 2,700 | 3 | 0.5625 | 75.9 | 1.00 |
|  | 1 | R-1820-56 CYCLONE | Cyclone | 2,700* | 3 | 0.5625* | 75.9 | 1.23 |
| p38f (twin) | 0 | V-1710-49/53 | Allison turbo | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 1 | V-1710-89/91 | Allison turbo | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 2 | V-1710-89/91 | Allison turbo | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
|  | 3 | V-1710-75/77 | Allison turbo | 3,000 | 3 | 0.5 | 75.0 | 1.00 |
| p47d | 0 | R-2800-63 | Double Wasp turbo | 2,700 | 4 | 0.5* | 90.0 | 1.00 |
|  | 1 | R-2800-63 | Double Wasp turbo | 2,700 | 4 | 0.5* | 90.0 | 1.00 |
|  | 2 | R-2800-63 | Double Wasp turbo | 2,700 | 4 | 0.5* | 90.0 | 1.00 |
|  | 3 | R-2800-57 | Double Wasp turbo | 2,800 | 4 | 0.5* | 93.3 | 1.04 |
| f6f3 | 0 | R-2800-10 | Double Wasp | 2,700 | 3 | 0.5* | 67.5 | 1.00 |
|  | 1 | R-2800-10W | Double Wasp | 2,700 | 3 | 0.5* | 67.5 | 1.00 |
|  | 2 | R-2800-18W | Double Wasp | 2,800 | 4 | 0.5* | 93.3 | 1.04 |
| f4u1d | 0 | R-2800-8W | Double Wasp | 2,700 | 3 | 0.5* | 67.5 | 1.00 |
|  | 1 | R-2800-18W | Double Wasp | 2,800 | 4 | 0.5* | 93.3 | 1.04 |
| p51b | 0 | V-1650-3 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
|  | 1 | V-1650-7 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
|  | 2 | V-1650-7 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
|  | 3 | MERLIN 100 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
|  | 4 | V-1650-3* | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
| p51d | 0 | V-1650-7 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
|  | 1 | V-1650-7 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
|  | 2 | V-1650-7 | Merlin two-stage | 3,000 | 4 | 0.479* | 95.8 | 1.00 |
| b6a (twin) | 0 | R-1820-1 CYCLONE | Cyclone | 1,900* | 2* | 1 (direct)* | 63.3 | 0.86 |
| b10b (twin) | 0 | R-1820-33 CYCLONE | Cyclone | 2,200* | 3 | 0.5625* | 61.9 | 1.00 |
| f22 (twin) | 0 | F119-PW-100 | Jet | - | - | - | - | - |
| ar65 | 0 | BMW VI 7.3Z | BMW VI | 1,700 | 2 | 1 (direct) | 56.7 | 1.00 |
|  | 1 | BMW VI 7.3Z | BMW VI | 1,700 | 2 | 1 (direct) | 56.7 | 1.00 |
| he51b | 0 | BMW VI 7.3Z | BMW VI | 1,700 | 2 | 1 (direct) | 56.7 | 1.00 |
|  | 1 | BMW VI 7.3Z | BMW VI | 1,700 | 2 | 1 (direct) | 56.7 | 1.00 |
| bf109b | 0 | JUMO 210D | Jumo 210/211 | 2,700 | 2 | 0.645* | 58.0 | 1.00 |
|  | 1 | KESTREL VI | Kestrel | 2,700 | 2 | 0.553 | 49.8 | 0.98 |
|  | 2 | JUMO 210D | Jumo 210/211 | 2,700 | 2 | 0.645* | 58.0 | 1.00 |
|  | 3 | JUMO 210GA | Jumo 210/211 | 2,700 | 2 | 0.645* | 58.0 | 1.00 |
| bf109e3 | 0 | DB 601A | DB 60x | 2,400 | 3 | 0.645 | 77.4 | 0.92 |
|  | 1 | DB 601AA | DB 60x | 2,500 | 3 | 0.645 | 80.6 | 0.96 |
|  | 2 | DB 601N | DB 60x | 2,600 | 3 | 0.645 | 83.8 | 1.00 |
|  | 3 | DB 601N | DB 60x | 2,600 | 3 | 0.645 | 83.8 | 1.00 |
| bf109f4 | 0 | DB 601E | DB 60x | 2,700 | 3 | 0.645 | 87.1 | 1.04 |
|  | 1 | DB 601E | DB 60x | 2,700 | 3 | 0.645 | 87.1 | 1.04 |
|  | 2 | DB 601E | DB 60x | 2,700 | 3 | 0.645 | 87.1 | 1.04 |
| fw190a3 | 0 | BMW 801D-2 | BMW 801 | 2,450 | 3 | 0.543 | 66.5 | 0.91 |
|  | 1 | BMW 801D-2 | BMW 801 | 2,700 (owner) | 3 | 0.543 | 73.3 | 1.00 |
|  | 2 | DB 603A | DB 60x | 2,700 | 3 | 0.517* | 69.8 | 1.04 |
| bf110c (twin) | 0 | DB 601A | DB 60x | 2,400 | 3 | 0.645 | 77.4 | 0.92 |
|  | 1 | DB 601N | DB 60x | 2,600 | 3 | 0.645 | 83.8 | 1.00 |
|  | 2 | DB 601F | DB 60x | 2,700 | 3 | 0.645 | 87.1 | 1.04 |
|  | 3 | DB 605B | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
|  | 4 | DB 605B | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
| ju87d | 0 | JUMO 211J | Jumo 210/211 | 2,600 | 3 | 0.595 | 77.3 | 0.96 |
|  | 1 | JUMO 211P | Jumo 210/211 | 2,700 | 3 | 0.595 | 80.3 | 1.00 |
| bf109g6 | 0 | DB 605A-1 | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
|  | 1 | DB 605A-1 | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
|  | 2 | DB 605AM | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
|  | 3 | DB 605AS | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
|  | 4 | DB 605DB | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
|  | 5 | DB 605DC | DB 60x | 2,800 | 3 | 0.594 | 83.2 | 1.08 |
| fw190a8 | 0 | BMW 801D-2 | BMW 801 | 2,700 | 3 | 0.543 | 73.3 | 1.00 |
|  | 1 | BMW 801D-2 | BMW 801 | 2,700 | 3 | 0.543 | 73.3 | 1.00 |
|  | 2 | BMW 801 TS | BMW 801 | 2,700 | 3 | 0.543 | 73.3 | 1.00 |
| fw190f8 | 0 | BMW 801D-2 | BMW 801 | 2,700 | 3 | 0.543 | 73.3 | 1.00 |
|  | 1 | BMW 801 TS | BMW 801 | 2,700 | 3 | 0.543 | 73.3 | 1.00 |
| fw190d9 | 0 | JUMO 213A | Jumo 213 | 3,250 | 3 | 0.417* | 67.8 | 1.00 |
|  | 1 | JUMO 213A | Jumo 213 | 3,250 | 3 | 0.417* | 67.8 | 1.00 |
|  | 2 | JUMO 213A | Jumo 213 | 3,250 | 3 | 0.417* | 67.8 | 1.00 |
| do23g (twin) | 0 | BMW VI U | BMW VI | 1,700 | 2 | 0.625* | 35.4 | 1.00 |
| he111b (twin) | 0 | DB 600C | DB 60x | 2,400* | 3 | 0.645 | 77.4 | 0.92 |
| fury1 | 0 | KESTREL IIS | Kestrel | 2,750 | 2 | 0.553 | 50.7 | 1.00 |
|  | 1 | KESTREL S | Kestrel | 2,750 | 2 | 0.553 | 50.7 | 1.00 |
|  | 2 | KESTREL VI | Kestrel | 2,700 | 2 | 0.553 | 49.8 | 0.98 |
|  | 3 | KESTREL XVI | Kestrel | 3,000 | 2 | 0.553 | 55.3 | 1.09 |
| gauntlet2 | 0 | MERCURY VI S2 | Mercury | 2,750 | 2 | 0.5 | 45.8 | 1.00 |
|  | 1 | MERCURY VI S2 | Mercury | 2,750 | 3 | 0.5 | 68.8 | 1.00 |
| gladiator1 | 0 | MERCURY IX | Mercury | 2,750* | 2 | 0.5 | 45.8 | 1.00 |
|  | 1 | MERCURY VIIIA | Mercury | 2,750* | 3 | 0.5 | 68.8 | 1.00 |
| hurricane1 | 0 | MERLIN III | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 1 | MERLIN III | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 2 | MERLIN III | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 3 | PACKARD MERLIN 29 | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
| spitfire1 | 0 | MERLIN III | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 1 | MERLIN III | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 2 | MERLIN XX | Merlin | 3,000 | 3 | 0.42* | 63.0 | 1.00 |
|  | 3 | MERLIN XII | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
| beaufighter1 (twin) | 0 | HERCULES XI | Hercules | 2,800* | 3 | 0.444 | 62.2 | 1.00 |
|  | 1 | HERCULES VI | Hercules | 2,800* | 3 | 0.444 | 62.2 | 1.00 |
| hurricane2c | 0 | MERLIN XX | Merlin | 3,000 | 3 | 0.42* | 63.0 | 1.00 |
|  | 1 | MERLIN XX | Merlin | 3,000 | 3 | 0.42* | 63.0 | 1.00 |
| spitfire5b | 0 | MERLIN 45 | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 1 | MERLIN 45 | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
|  | 2 | MERLIN 50M | Merlin | 3,000 | 3 | 0.477 | 71.5 | 1.00 |
| typhoon1b | 0 | SABRE II | Sabre | 3,700 | 3 | 0.274 | 50.7 | 1.00 |
|  | 1 | SABRE II | Sabre | 3,700 | 3 | 0.274 | 50.7 | 1.00 |
|  | 2 | SABRE IV | Sabre | 4,000 | 4 | 0.274 | 73.1 | 1.08 |
|  | 3 | SABRE IIB | Sabre | 3,850 | 4 | 0.274 | 70.3 | 1.04 |
| spitfire9 | 0 | MERLIN 61 | Merlin two-stage | 3,000 | 4 | 0.477 | 95.4 | 1.00 |
|  | 1 | MERLIN 66 | Merlin two-stage | 3,000 | 4 | 0.477 | 95.4 | 1.00 |
|  | 2 | MERLIN 70 | Merlin two-stage | 3,000 | 4 | 0.477 | 95.4 | 1.00 |
|  | 3 | MERLIN 66 | Merlin two-stage | 3,000 | 4 | 0.477 | 95.4 | 1.00 |
| mosquito6 (twin) | 0 | MERLIN 25 | Merlin | 3,000 | 3 | 0.42 | 63.0 | 1.00 |
|  | 1 | MERLIN 72 | Merlin two-stage | 3,000 | 3 | 0.42 | 63.0 | 1.00 |
|  | 2 | MERLIN 25 | Merlin | 3,000 | 3 | 0.42 | 63.0 | 1.00 |
| tempest5 | 0 | SABRE IIA | Sabre | 3,700 | 4 | 0.274 | 67.6 | 1.00 |
|  | 1 | SABRE IV | Sabre | 4,000 | 4 | 0.274 | 73.1 | 1.08 |
|  | 2 | SABRE IIB | Sabre | 3,850 | 4 | 0.274 | 70.3 | 1.04 |
| heyford (twin) | 0 | KESTREL IIIS | Kestrel | 2,700 | 2 | 0.553 | 49.8 | 0.98 |
| blenheim1 (twin) | 0 | MERCURY VIII | Mercury | 2,750* | 3 | 0.5 | 68.8 | 1.00 |
| a2n | 0 | KOTOBUKI 2 | Kotobuki | 2,300 | 2 | 1 (direct) | 76.7 | 0.88 |
| ki10 | 0 | HA-9-II | BMW VI | 2,000 | 3 | 1 (direct) | 100.0 | 1.18 |
| a5m4 | 0 | KOTOBUKI 41 | Kotobuki | 2,600 | 3 | 0.6875 | 89.4 | 1.00 |
| ki27b | 0 | HA-1B | Kotobuki | 2,600 | 2 | 0.6875 | 59.6 | 1.00 |
| a6m2 | 0 | SAKAE 12 | Sakae | 2,550 | 3 | 0.6875 | 87.7 | 0.94 |
| ki43 | 0 | HA-25 | Sakae | 2,700 | 2 | 0.6875 | 61.9 | 1.00 |
| ki44 | 0 | HA-109 | Ha-109 | 2,650 | 3 | 0.6875 | 91.1 | 1.00 |
| ki45 (twin) | 0 | HA-102 | Sakae | 2,700 | 3 | 0.6875* | 92.8 | 1.00 |
| ki61 | 0 | HA-40 | DB 60x | 2,500 | 3 | 0.645 | 80.6 | 0.96 |
| a6m5 | 0 | SAKAE 21 | Sakae stacks | 2,750 | 3 | 0.5833 | 80.2 | 1.00 |
| ki84 | 0 | HA-45-21 | Homare | 2,900 | 4 | 0.5 | 96.7 | 0.97 |
| n1k2 | 0 | HOMARE 21 | Homare | 2,900 | 4 | 0.5 | 96.7 | 0.97 |

**Not confirmed** (`*` above):

- **The Wasp's direct drive** on the P-12 and P-26 (Wasp, Facts).
- **The Cyclones:** the R-1820-95's 2,500 rpm and the -56's 2,700 (their ratings not found), the
  0.5625 reduction on the -95, -56 and -33 (the -97's figure from the B-17 recording, itself not
  confirmed), the B-6A's -1 at 1,900 rpm on a direct-drive 2-blade prop, and the B-10B's -33 at
  2,200.
- **The R-2800's 0.5 reduction** (Double Wasp, Facts).
- **The V-1650-3's and -7's 0.479** (Merlin two-stage, Facts), and **p51b's step 4** named the
  V-1650-3: its ladder's +25 LB, the RAF Mustang III's boost, read as the V-1650-3's (it plays
  exactly as the Merlin 100 before it, so the name is all that's in doubt; the owner keeps it,
  question 13).
- **The Merlin XX's 0.42** on the Hurricane IIC and spitfire1's step 2 (the bomber Merlins'
  gear; a fighter XX's not found).
- **The Jumo 210's 0.645** (given as 1:1.55 or 1:1.63), **the Jumo 213's 0.417, the DB 603A's
  0.517 and the BMW VI U's 0.625** (not found), and **the DB 600C's 2,400 rpm** (given as both
  2,400 and 3,000).
- **The Mercury VIII's, VIIIA's and IX's 2,750 rpm** and **the Hercules XI's and VI's 2,800**
  (only the VI-S's and the II's ratings found).
- **The Ki-45's Ha-102's 0.6875** (est.: the Ha-26's, the engine it was developed from; its own not
  found). The rest of Japan's: Japan's engines, Still needs a source.

**The owner's choice** (2026-12-19, question 12): fw190a3's step 1, the BMW 801D-2 cleared to
1.42 ata in October 1942, plays at **2,700 rpm,** its take-off and emergency rating
(`design/planes/fw190a3.md`), against step 0's de-rated 2,450.

## Splits and merges

**Merged** (each one family, as the owner listed them):

- **DB 60x** takes the DB 600 (He 111B), 601, 605 and 603: one maker's inverted 60° V12, the same
  layout, exhaust stubs and fluid-coupled supercharger (the 600's is gear-driven), 2,400 to
  2,800 rpm. The 603 is bigger (44.5 L) but turns 2,700.
- **Jumo** takes the 210 and the 211: the same maker's inverted V12 at 2,600-2,700 rpm; the 211 is
  bigger (35 L against 19.7 L) and direct-injected.
- **Kestrel, Mercury, Wasp, Twin Wasp, Double Wasp, Cyclone, Hercules, BMW VI, BMW 801 and the
  Sabre** each cover their own variants: within each, the layout and exhaust are the same and the
  rated rpm differs by up to 10% (the Sabre 8%, 3,700-4,000).
- **The Griffon is dropped:** no plane or fit has one.

**Split** (the owner's answers 1-3, 2026-12-19):

- **Merlin two-stage** (spitfire9, p51b, p51d, mosquito6's MERLIN 72): the same firing note as
  the single-stage Merlin (both 3,000 rpm), but a second supercharger stage and intercooler (more
  whine), individual exhaust stubs where the early Spitfires and Hurricanes had paired ones
  (pprune, single source), and 4-blade props against 3 (84-96 Hz blade-pass against 72).
- **Jumo 213** (fw190d9): rated 3,250 rpm against the 211's 2,600, so its firing note is 25% higher
  (325 Hz against 260). Its own recipe, harder and faster than the Jumo's.
- **Allison turbo** (p38f, and p36a's V-1710-11 TURBO step): the P-38's exhaust went through its
  turbo-superchargers, and period accounts call it unusually quiet (13. Allison turbo). Same
  firing note as the P-40's, a much softer bark, plus the turbo's whine.
- **Double Wasp turbo** (p47d, all its steps, the R-2800-57 CH-5 included): the P-47's exhaust
  ran back to its turbo-supercharger in the fuselage, so the same treatment as the P-38's: the
  Double Wasp's firing note, a softer bark and a turbo whine (owner).

## The families in detail

Each gives the planes, the facts with sources (numbered, in Sources), what the period said of the
sound where anything was found, the recipe plan and the recordings. Recordings are pictured over
a steady window with `--ref-mark` at the predicted rated firing frequency: none of them is at
rated rpm (ground runs, taxiing and fly-pasts), so the pulse is compared with the rpm it implies.

### 1. Kestrel

- **Planes:** fury1 (Kestrel IIS, 2-blade Watts wooden prop), heyford (2 x Kestrel IIIS), and the
  fits fury1 1-3 (KESTREL S, VI, XVI) and bf109b 1 (KESTREL VI: the Bf 109 V1 prototype's engine).
- **Facts** [1]: 60° V12, liquid-cooled, 5 x 5.5 in, 21.25 L. Reduction 0.553. Single-stage
  gear-driven supercharger on the S (supercharged) marks. IIS 2,750 rpm (5-minute rating); IIIS
  2,700 (the Heyford's, `design/planes/heyford.md`); V 2,900; VI 2,700; XVI 3,000.
- **Firing:** 2,700 rpm 270 Hz, 2,750 275 Hz, 3,000 300 Hz. **Blade-pass:** Fury's 2-blade at 2,750:
  51 Hz; Heyford's 2-blade at 2,700: 50 Hz (4-blade on later Heyfords: 100 Hz).
- **Exhaust:** short stubs (Fury) or collector pipes; *(not confirmed which on each plane)*.
- **Period description:** none found.
- **Recipe plan:** firing square at 275 Hz, narrow duty (sharp stub pulses); a quieter square at
  half that (one bank); low-pass noise bark; a faint supercharger sine high up; a 2-blade prop
  thrum at 51 Hz (triangle). Lighter and thinner than the Merlin: two-thirds the size.
- **Recordings:** none found with a free licence (no running Kestrel in public archives).

### 2. Merlin (single-stage)

- **Planes:** hurricane1, spitfire1 (Merlin III), hurricane2c (XX), spitfire5b (45),
  mosquito6 (2 x 25); fits hurricane1 3 (Packard Merlin 29), spitfire1 2-3 (XX, XII),
  spitfire5b 2 (50M), p40e 1 (V-1650-1, the Packard Merlin 28).
- **Facts** [2][3]: 60° V12, 5.4 x 6.0 in, 27 L, 3,000 rpm. Reduction 0.477 (Spitfire and
  Hurricane) or 0.42 (bomber Merlins: the Mosquito's 25). Superchargers: single-stage single-speed
  (II, III, XII, 45, 50M) or two-speed (X, XX, 25; the V-1650-1). Ejector exhaust stubs from 1937.
  The Hurricane I and Spitfire I as flown here: 3-blade props (Rotol or de Havilland; a 2-blade
  Watts on the first ones, `design/planes/hurricane1.md`, `spitfire1.md`).
- **Firing:** 300 Hz. **Blade-pass:** 3-blade at 0.477: 72 Hz; the early 2-blade Watts: 48 Hz;
  Mosquito's 3-blade at 0.42: 63 Hz.
- **Period description:** none found. A study of a Battle of Britain Memorial Flight Merlin from
  842 to 2,740 rpm [4] found that "some speeds exhibit well-defined, single ignitions whereas
  others show varying degrees of after-firing type effects": the crackle, uneven from one pulse to
  the next.
- **Recipe plan:** firing square at 300 Hz, narrow duty; a half-rate square for the bank beat;
  exhaust bark as noise whose change rate is tied to the firing rate (the synth's noise `pitch`),
  band-limited 200-3,000 Hz, so its grain follows the rpm; supercharger whine as a quiet high sine;
  prop thrum at 72 Hz.
- **Recordings** (`...\sound\merlin-1stage\`):
  - `hurricane12a-spitfire5c-paine-2010` (CC0, John Veit [R1]): Flying Heritage Collection's
    Hurricane XIIA (Packard Merlin 29) and Spitfire Vc starting and flying, Paine Field, 2010.
    Window 41-45 s, the Hurricane taxiing (from a contact sheet of the video's frames).
    **Pulse 155.3 Hz (+25 dB), main pitch 155 Hz:** firing at about 1,550 rpm, against 300 Hz
    rated. Spectrum: a hump at 100-200 Hz, then flat noise to 15 kHz (centre 3.1 kHz). The start-up
    (6-15 s) reads 97-105 Hz, about 1,000 rpm.
  - `spitfire-halton-2011` (CC BY-SA 3.0, LouiseBrown1981 [R2]): a Spitfire fly-past, RAF Halton.
    Window 10-13 s. **Pulse 112.7 Hz (+27 dB),** with lines at 225 and 340 Hz in the pulse panel
    and the spectrum. If 225 Hz is the firing (2,250 rpm, a fly-past power), the strongest line is
    half of it: one bank heard. The mark and the airframe are unknown, so this one's engine isn't
    certain (a Griffon Spitfire would fit too). Little above 2 kHz (distance).

### 3. Merlin two-stage

- **Planes:** spitfire9 (Merlin 61), p51b (V-1650-3), p51d (V-1650-7); fits spitfire9 1-3 (66, 70),
  p51b 1 and 3 (V-1650-7, Merlin 100), mosquito6 1 (Merlin 72).
- **Facts** [2][3]: as the Merlin, 3,000 rpm; two-stage two-speed supercharger with intercooler
  (the V-1650-3's step-up gears 6.391 and 8.095). Reduction 0.477 on the game's Spitfire IX
  (BF274, `design/planes/spitfire9.md`; some IXs had a 0.42 gear), 0.42 on the Mosquito's Merlin
  72, 0.479 on the V-1650-3 and -7 (*not confirmed*). Individual exhaust stubs, six a side.
- **Firing:** 300 Hz. **Blade-pass:** Spitfire IX's 4-blade at 0.477: 95 Hz; P-51's 4-blade at
  0.479: 96 Hz; the Mosquito's 3-blade at 0.42: 63 Hz.
- **Period description:** none found in a citable source (the P-51's "distinctive sound" pages
  found are unsourced).
- **Recipe plan:** as the Merlin, with the supercharger's whine louder and a 4-blade prop at
  95-96 Hz (its own family: answer 1).
- **Recordings** (`...\sound\merlin-2stage\`):
  - `p51d-x3-paine-2010` (CC0, John Veit [R3]): three P-51Ds start up and fly, Paine Field, 2010.
    Window 38-40.8 s, a run-up. **Pulse 247.7 Hz (+23 dB), main pitch 248 Hz:** firing at about
    2,480 rpm, the closest to rated of all the recordings and the clearest firing line. A faint
    tone near 1 kHz shows briefly in the spectrum over time.
  - `merlin66-startup-temora` (CC BY-SA 3.0, Peter Ellis [R4]): a Merlin 66 starting, Temora
    (Spitfire VIII/XVI). Window 6-9 s, idling. **Pulse 79.8 Hz (+17 dB), main pitch 120 Hz:**
    if 120 Hz is the firing (1,200 rpm), 80 Hz is the 4th order. The file has nothing above
    about 3.5 kHz (its encoding).

### 4. Mercury

- **Planes:** gauntlet2 (VI S2, 2-blade Watts wooden), gladiator1 (IX, 2-blade wooden),
  blenheim1 (2 x VIII, 3-blade); fits gauntlet2 1 (Fairey 3-blade metal prop: prop only),
  gladiator1 1 (Mercury VIIIA with a 3-blade metal prop).
- **Facts** [5]: 9-cylinder single-row radial, 5.75 x 6.5 in, 24.9 L. Take-off 2,750 rpm (the
  VI-S's figures; the VIII's and IX's rpm not found). Reduction 0.5 (Farman epicyclic).
  Single-speed centrifugal supercharger. Exhaust into a collector ring.
- **Firing:** 2,750 rpm 206 Hz. **Blade-pass:** 2-blade 46 Hz, 3-blade 69 Hz.
- **Period description:** none found. (Wikipedia [5] links "Recorded sound of the Mercury V S2
  engine" but not its licence.)
- **Recipe plan:** firing at 206 Hz, a softer, wider-duty square (the collector ring smooths the
  pulses); half orders from a quieter voice at half the firing rate (a nine's unevenness); a
  low-passed bark; a 2-blade thrum at 46 Hz, louder than a V12's (a big slow prop in front).
- **Recordings:** none found with a free licence (the flying Gladiators and Blenheim have no
  CC or public-domain recordings on Commons or archive.org).

### 5. Hercules

- **Planes:** beaufighter1 (2 x Hercules XI), fit 1 (2 x Hercules VI).
- **Facts** [6]: 14-cylinder two-row radial with sleeve valves, 5.75 x 6.5 in, 38.7 L. Hercules II
  take-off 2,800 rpm (the XI's and VI's not found). Reduction 0.44. Single-speed supercharger
  (the VI two-speed). Beaufighter: 3-blade Rotol props [7].
- **Firing:** 2,800 rpm 327 Hz. **Blade-pass:** 62 Hz.
- **Period description:** "a British journalist reported that the Japanese called it the
  'whispering death' for its quiet engines", though "this is not supported by Japanese sources";
  "The Beaufighter's Hercules engines used sleeve valves, which lacked the noisy valve gear common
  to poppet valve engines. This was most apparent in a reduced noise level at the front of the
  engine" [7].
- **Recipe plan:** firing at 327 Hz, smoother than the Wasps; much less high mechanical noise
  (no valve gear); a twin's two engines slightly apart in pitch, so they beat (answer 8).
- **Recordings:** none found (no Hercules runs in a free-licence recording found).

### 6. Sabre

- **Planes:** typhoon1b (Sabre II: flown as A&AEE's R.7700 of 1942, `design/planes/typhoon1b.md`),
  tempest5 (Sabre IIA); fits typhoon1b 2-3 (IV, IIB), tempest5 1-2 (IV, IIB).
- **Facts** [8]: H-24 (two flat-12s, two crankshafts), sleeve valves, 5.0 x 4.75 in, 36.7 L.
  Reduction 0.274. II/IIA 3,700 rpm (+9 lb), IIB 3,850 (+11 lb), IV 4,000. Two-speed single-stage
  supercharger. The Typhoon IB as flown here: a 3-blade de Havilland prop (4-blade from early
  1944, `design/planes/typhoon1b.md`); the Tempest V: 4-blade.
- **Firing:** 3,700 rpm 740 Hz, 3,850 770 Hz, 4,000 800 Hz, counting each cylinder. But they fire in
  pairs, two at once (`design/sound_engine_model.md`, What the research adds), so its real note is
  half that, 370 Hz at 3,700 rpm (decided 21): the engine model plays that, the recipe 740.
  **Blade-pass** at 3,700: 3-blade 51 Hz, 4-blade 68 Hz.
- **Period description:** none found in a citable source; forum posters call it like "sewing
  machines" or "a two-stroke lawn mower" (not period, not used). No Sabre runs today.
- **Recipe plan:** a high, buzzy firing note at 740 Hz (a saw or narrow square); its bank and
  crank sub-orders below (a voice at a quarter, 185 Hz, carries the weight); little valve noise;
  a strong prop thrum at 68 Hz under it. The most different engine in the game. Since the warm
  rework (owner, 2026-12-20) the high note is a rounded triangle, still the main pitch.
- **Recordings:** none (no running engine; the Imperial War Museum's archive recordings have no
  free licence).

### 7. BMW VI

- **Planes:** he51b, ar65 (7.3Z, direct drive, 2-blade), do23g (2 x VI U, geared); fits he51b 1
  and ar65 1 (BOOSTED BMW VI: same engine).
- **Facts** [9]: 60° V12, 160 x 190/199 mm, 46.9 L, not supercharged. 7.3Z: direct drive, take-off
  1,700 rpm (1 minute), 1,650 for 5 minutes, 1,530 continuous. The "U" marks are geared (ratio not
  found).
- **Firing:** 1,700 rpm 170 Hz. **Blade-pass:** direct 2-blade: 57 Hz.
- **Period description:** none found.
- **Recipe plan:** a big, slow, deep V12: firing at 170 Hz, wide duty; a strong half-rate voice
  (85 Hz); a heavy prop beat at 57 Hz (direct drive, so the prop turns at engine speed); no
  supercharger whine.
- **Recordings:** none (no BMW VI or its Soviet M-17 runs in a free-licence recording found).

### 8. Jumo (210, 211)

- **Planes:** bf109b (Jumo 210D, 2-blade), ju87d (211J, 3-blade); fits bf109b 2 (Hamilton prop:
  prop only) and 3 (210GA), ju87d 1 (211P).
- **Facts:** Jumo 210 [10]: inverted V12, 124 x 136 mm, 19.7 L, 2,700 rpm, two-speed supercharger,
  reduction 1:1.55 or 1:1.63. Jumo 211 [11]: 60° inverted V12, 150 x 165 mm, 35 L; J 2,600 rpm
  take-off, P 2,700; reduction 0.595 or 0.645; two-speed supercharger, direct injection.
- **Firing:** 210D 270 Hz; 211J 260 Hz; 211P 270 Hz. **Blade-pass:** 210D 2-blade at 0.645: 58 Hz;
  211J 3-blade at 0.595: 77 Hz.
- **Period description:** none found for the engine (the Stuka's dive siren is a separate sound).
- **Recipe plan:** as the DB 60x in kind (inverted V12, stubs), a touch thinner; firing at 265 Hz.
- **Recordings:** none (no Jumo 210 or 211 runs in a free-licence recording found).

### 9. Jumo 213

- **Planes:** fw190d9 (213A); fits 1-2 (boost kit, MW 50: same engine).
- **Facts** [12]: 150 x 165 mm, 35 L, 3,250 rpm, single-stage two-speed supercharger; 2,100 PS
  with MW 50. Reduction not found. Annular radiator in front, so it looks like a radial. 3-blade
  prop.
- **Firing:** 3,250 rpm 325 Hz.
- **Recipe plan:** a faster, harder Jumo: firing at 325 Hz.
- **Recordings:** none.

### 10. DB 60x

- **Planes:** bf109e3 (601A), bf109f4 (601E), bf110c (2 x 601A), bf109g6 (605A-1), he111b
  (2 x 600C/G); fits bf109e3 1-3, bf109f4 1-2, bf110c 1-4, bf109g6 1-5, fw190a3 2 (DB 603A).
- **Facts:** DB 601 [13]: 60° inverted V12, 150 x 160 mm, 33.9 L, direct injection; A-1 2,400 rpm,
  Aa 2,500, N 2,600, E and F 2,700; reduction 0.645. DB 605 [14]: 154 x 160 mm, 35.7 L, 2,800 rpm,
  reduction 0.594, fluid-coupled variable-speed supercharger. DB 600 [15]: 33.9 L, carburettors,
  reduction 0.645 (C), single-speed supercharger; its take-off rpm is given as both 2,400 and
  3,000. DB 603 [16]: 162 x 180 mm, 44.5 L, 2,700 rpm. 3-blade VDM props.
- **Firing:** 601A 240 Hz, 601N 260, 601E 270, 605A 280, 603A 270. **Blade-pass:** 601A at 0.645:
  77 Hz; 605A at 0.594: 83 Hz.
- **Period description:** none found.
- **Recipe plan:** firing at 240-280 Hz (each engine its own: answer 4; the recipe is written at 2,600), narrow duty for the stubs; a
  half-rate bank voice; the fluid coupling's whine as a sine that rises more than the rest with
  rpm (`follow`: answer 7); 3-blade thrum at 70-87 Hz.
- **Recordings** (`...\sound\db60x\`):
  - `bf109e3-fw190a5-paine-2011` (CC0, John Veit [R5]): the Flying Heritage Collection's
    Bf 109 E-3 (DB 601A) and Fw 190 A-5 start, taxi and fly, Paine Field, 2011. Window 32-38 s,
    the 109 running (5-40 s is the 109 on its own, from a contact sheet). **Pulse 140.5 Hz
    (+24 dB), main pitch 140 Hz:** about 1,400 rpm, against 240 Hz rated. A tone near 600 Hz
    shows for a second. This part of the video has nothing above about 7 kHz (it was encoded
    differently), so its centre (400 Hz) can't be set against the Fw 190's.
  - `bf109-dfwme-hahnweide-2011` (CC BY 3.0, LEJ.approach/dvldi [R14]): the Messerschmitt
    Stiftung's Bf 109 D-FWME displaying at Hahnweide, 2011 (its engine isn't given; probably a
    DB 605, *not confirmed*). Window 6-8.5 s, a pass. **Pulse 222.6 Hz (+23 dB), main pitch
    223 Hz:** about 2,230 rpm (Doppler not taken out), against 280 Hz rated for a DB 605. The
    pulse panel shows a comb of lines, by eye about 19 Hz apart, from 200 to 330 Hz: the half
    orders of 2,230 rpm (18.6 Hz), the cylinders' unevenness. Nothing above about 8 kHz.
  - `p47d-bf109e3-paine-2009` (CC0, John Veit [R6]): the same E-3 with the P-47D, 2009; used for
    the P-47 (Double Wasp), as the 109 is hardly heard on its own.

### 11. BMW 801

- **Planes:** fw190a3, fw190a8, fw190f8 (801D-2); fits fw190a3 1 (1.42 ata: 2,700 rpm, the
  owner's choice), fw190a8 1-2 (GM-1, 801 TS), fw190f8 1 (801 TS).
- **Facts** [17]: 14-cylinder two-row radial, 156 x 156 mm, 41.8 L, 2,700 rpm (de-rated 2,450
  until October 1942, `design/planes/fw190a3.md`). Two-speed supercharger. A 12-blade cooling fan
  (10 on early engines) at 1.72 times crank speed (3.17 times the prop's), so the prop turns at
  about 0.543 of the crank. 3-blade VDM prop.
- **Firing:** 2,700 rpm 315 Hz (2,450: 286 Hz). **Blade-pass:** 73 Hz. **Fan blade-pass:**
  2,700 x 1.72 x 12 / 60 = **929 Hz,** a whine no other engine here has.
- **Period description:** none found.
- **Recipe plan:** firing at 315 Hz; radial roughness from a half-rate voice; the fan's whine as a
  quiet sine or triangle at 929 Hz; a hiss band higher than the V12s'.
- **Recordings** (`...\sound\bmw801\`):
  - `fw190a5-bf109e3-paine-2011`: a copy of the DB 60x folder's CC0 video [R5]. The Fw 190 A-5
    (BMW 801D-2) starts at about 42 s and ground-runs to 58 s. Window 51-55 s. **Pulse 142.3 Hz
    (+17 dB), main pitch 142 Hz:** about 1,220 rpm, against 315 Hz rated. Strong broadband noise
    up to 15 kHz (centre 5.6 kHz). No fan line at 1,220 rpm's 420 Hz stands out.

### 12. Allison V-1710

- **Planes:** p40b (V-1710-33), p40e (-39); fits p40b 1 (-39), p40e 2-4 (-73, -81, -121).
- **Facts** [18]: 60° V12, 5.5 x 6 in, 28 L, 3,000 rpm (the P-40B's take-off, `design/planes/p40b.md`);
  reduction 2:1; single-stage single-speed supercharger; six short exhaust stacks a side
  (`design/sound_engine_model.md`, Exhausts). 3-blade Curtiss Electric prop.
- **Firing:** 300 Hz. **Blade-pass:** 75 Hz.
- **Period description:** none found.
- **Recipe plan:** like the Merlin's in kind, its own balance: less supercharger whine, a rounder
  bark; firing at 300 Hz.
- **Recordings** (`...\sound\v1710\`):
  - `p40c-spitfire-paine-2010` (CC0, John Veit [R7]): a Spitfire and the Flying Heritage
    Collection's P-40C (V-1710-33, the P-40B's engine) start and fly, Paine Field, 2010. The P-40
    runs at 36-52 s (contact sheet). Window 49-52 s. **Pulse 143.4 Hz (+29 dB), main pitch
    144 Hz:** about 1,430 rpm, against 300 Hz rated. The pulse panel shows a comb of lines below
    300 Hz. At 36-46 s it idles at 77 Hz (about 770 rpm).

### 13. Allison turbo (V-1710 turbo)

- **Planes:** p38f (2 x V-1710-49/53, GE turbo-superchargers); fits p38f 1-3, p36a 1 (V-1710-11
  TURBO).
- **Facts** [18][19]: as the V-1710, 3,000 rpm, 2:1 reduction, 3-blade Curtiss Electric props;
  the exhaust drove the turbo-superchargers.
- **Firing:** 300 Hz. **Blade-pass:** 75 Hz.
- **Period description** [19]: "The turbosuperchargers also muffled the exhaust, making the P-38's
  operation relatively quiet" (Blake, 2020); "the P-38 was a very quiet plane, because its exhaust
  exited through the turbosuperchargers on top of the plane" (quoted in Blake); "The engines were
  unusually quiet because the exhausts were muffled" (Kaplan and Saunders, 1991).
- **Recipe plan:** the Allison's firing at 300 Hz with the bark cut hard (low-pass, low gain);
  the turbo's whine as a high sine; a twin's beat (answer 8).
- **Recordings** (`...\sound\v1710-turbo\`):
  - `p38l-b25-hahnweide-2011` (CC BY 3.0, LEJ.approach/dvldi [R8]): the Flying Bulls' P-38L and
    B-25 displaying at Hahnweide, 2011. The P-38 passes at 9-18, 57-63 and 72-81 s (contact
    sheet). Window 15-17 s. **Pulse 139.1 Hz (+20 dB), main pitch 139 Hz,** falling from 147 Hz at
    12 s as it passes (Doppler). Either the firing at about 1,400 rpm or, likelier for a display,
    half of it at about 2,800 rpm (one bank): a pass can't settle which. Against the 109 at the
    same show (above), its spectrum has no strong lines: a broad, flat hump from 100 Hz to 2 kHz.
    That fits the muffled exhaust, but one distant pass doesn't show it.

### 14. Wasp (R-1340)

- **Planes:** p12e (R-1340-17), p26a (-27); fits p12e 1 (-19), p26a 1 (-33).
- **Facts** [20]: 9-cylinder radial, 5.75 x 5.75 in, 22 L; 600 hp at 2,250 rpm. Direct drive on
  the P-12 and P-26 *(not confirmed)*; 2-blade props.
- **Firing:** 2,250 rpm 169 Hz. **Blade-pass:** direct 2-blade: 75 Hz.
- **Period description:** the Harvard (the same R-1340, direct drive) is known for a "harsh,
  rasping" note at take-off, put down to its prop tips nearing the speed of sound [21] (a single
  enthusiast source).
- **Recipe plan:** firing at 169 Hz, wide-duty and rough (a nine's half orders); a rasping saw at
  the blade-pass for the prop tips; light supercharger. Since the warm rework (owner, 2026-12-20)
  the tips' saw is low-passed to a growl, not a rasp.
- **Recordings** (`...\sound\wasp\`):
  - `harvard4-n7757-zero-replica` (CC BY-SA 4.0, Cody Logan [R9]): a Harvard Mk IV (R-1340-AN-1,
    direct-drive 2-blade prop) dressed as a Zero, in flight, 11.6 s. Window 6-9 s. **Pulse
    285.0 Hz (+19 dB), main pitch 284 Hz,** with a comb of lines below it, by eye about 19 Hz
    apart: the R-1340's half order at 2,250 rpm is 18.75 Hz, so the comb fits the engine near its
    rated rpm. The strongest line is not the predicted 169 Hz firing, though, and nothing here
    says what it is (Doppler and the prop's tips are both in it). At 9-11 s it reads 87-88 Hz
    (+21 to +29 dB), near the 75 Hz blade-pass if Doppler-shifted.

### 15. Twin Wasp (R-1830)

- **Planes:** p36a (R-1830-13), f4f4 (-86, two-stage two-speed); fit p36a 2 (-17).
- **Facts** [22]: 14-cylinder two-row radial, 5.5 x 5.5 in, 30 L, 2,700 rpm take-off; reduction
  16:9 (0.5625). F4F-4's -86: 1,200 hp for take-off at 2,700 rpm (`design/planes/f4f4.md`). 3-blade
  Curtiss Electric props.
- **Firing:** 2,700 rpm 315 Hz. **Blade-pass:** 76 Hz.
- **Period description:** none found.
- **Recipe plan:** firing at 315 Hz, smoother than the nine-cylinder Wasp; a quiet half-rate
  voice; 3-blade thrum at 76 Hz.
- **Recordings:** none found (no DC-3, Catalina or Wildcat recording with a free licence that's
  usable: the one found is 123 MB and shared with an Airbus A350).

### 16. Double Wasp (R-2800)

- **Planes:** f6f3 (-10), f4u1d (-8W); fits f6f3 1-2 (-10W, -18W with a 4-blade prop), f4u1d 1
  (-18W, 4-blade, 2,800 rpm). The P-47's turbo R-2800s are the Double Wasp turbo (17).
- **Facts** [23]: 18-cylinder two-row radial, 5.75 x 6 in, 45.9 L. -10 and -63 2,700 rpm; -18W
  2,800. Reduction 0.5 *(not confirmed)*. The -8 and -10 two-stage two-speed; the P-47's turbo.
  F6F and F4U-1D 3-blade, P-47D 4-blade.
- **Firing:** 2,700 rpm 405 Hz; 2,800 420 Hz. **Blade-pass:** 3-blade 68 Hz; 4-blade 90 Hz (93 at
  2,800).
- **Period description:** the Corsair's "Whistling Death" is put down to air through its wing-root
  intakes in a dive [24] (the nickname's origin is disputed); a dive sound, not the engine's.
- **Recipe plan:** a deep, powerful firing note at 405 Hz with a strong low half-rate voice; big
  prop thrum.
- **Recordings** (`...\sound\double-wasp\`; the P-47's is under 17):
  - `f4u4-hahnweide-2013` (CC BY 3.0, LEJ.approach/dvldi [R10]): the Flying Bulls' F4U-4
    (R-2800-18W, 4-blade: f4u1d's fit 1) displaying at Hahnweide, 2013. Window 63-66 s, a pass.
    **Pulse 207.7 Hz (+20 dB), main pitch 206 Hz,** with its double at about 415 Hz in the pulse
    panel, near the 420 Hz mark. If 415 Hz is the firing, it's turning about 2,770 rpm and the
    strongest line is half of it; the other reading (firing at 1,385 rpm) is unlikely in a
    display. A steady band at 200 Hz with a ladder of harmonics to 1 kHz.
  - `f7f-f8f-paine-2012` (CC0, John Veit [R11]): an F7F-3 Tigercat (2 x R-2800) and F8F-2A
    Bearcat (R-2800) taxi, take off and fly, Paine Field, 2012. Window 17-21 s, a take-off.
    **Pulse none;** in 1 s windows it reads 60-90 Hz at up to +20 dB (prop beats, likely). A hump
    at 1.5-2.5 kHz stands out. The sound is cut by an edit at about 22 s.

### 17. Double Wasp turbo (owner's answer 3)

- **Planes:** p47d (R-2800-63), all its fits: 1 (paddle-blade prop: prop only), 2 (70 in Hg:
  same), 3 (R-2800-57 with the CH-5 turbo, 2,800 rpm).
- **Facts** [23]: as the Double Wasp, exhaust turbo-supercharged (a GE C-23 on the D,
  `design/planes/p47d.md`): its exhaust drives the turbo's turbine in the rear fuselage, so less
  of it leaves as a bark (the layout from memory, *not confirmed* here). 4-blade prop.
- **Firing:** 2,700 rpm 405 Hz; 2,800 420 Hz. **Blade-pass:** 90 Hz (93 at 2,800).
- **Period description:** none found that calls it quiet, as the P-38's are called; the treatment
  is the owner's (answer 3: the same as the Allison turbo's).
- **Recipe plan:** the Double Wasp's firing and half-rate voice, its bark muffled (low-passed,
  shallow), and a turbo's whine rising faster than the crank.
- **Recordings** (`...\sound\double-wasp\`):
  - `p47d-bf109e3-paine-2009` (a copy of the DB 60x folder's CC0 video [R6]): the Flying Heritage
    Collection's P-47D "Tallahassee Lassie" ground-runs at 14-30 s (contact sheet), the 109 maybe
    running too. Window 14-30 s. **Pulse none;** in 2 s windows it wanders from 84 to 140 Hz at up
    to +20 dB (about 560-930 rpm, idling). Main pitch 121 Hz; a broad hump at 50-200 Hz. Nothing
    above about 7 kHz (encoding).

### 18. Cyclone (R-1820)

- **Planes:** b10b (2 x R-1820-33, 775 hp), b6a (2 x R-1820-1, 575 hp); fits f4f4 1 (-56), p36a 3
  (-95).
- **Facts** [25]: 9-cylinder radial, 6.125 x 6.875 in, 29.9 L; the G2 1,000 hp at 2,200 rpm. The
  -33's, -1's, -56's and -95's rpm and the reductions not found.
- **Firing:** 2,200 rpm 165 Hz.
- **Period description:** none found.
- **Recipe plan:** a big, slow nine: firing at 165 Hz, rough half orders, heavy prop beat.
- **Recordings** (`...\sound\cyclone\`):
  - `b17-b25-paine-2011` (CC0, John Veit [R12]): the B-17G "Sentimental Journey" (4 x
    R-1820-97) starts at 8-20 s and takes off at 28-44 s; the B-25 that follows (68-104 s) has
    R-2600s, not Cyclones (contact sheet). Window 30-36 s, the B-17's take-off run, marked at
    187.5 Hz (2,500 rpm). **Pulse 71.5 Hz (+15 dB), main pitch 72 Hz,** with its double at
    143 Hz: that's the 3-blade blade-pass at about 2,540 rpm if the -97's reduction is 0.5625
    (*not confirmed*). At take-off power the props, not the exhaust, carry the strongest beat.
    The start-up (9-16 s) reads 110-117 Hz (four engines at once).
  - `i16-ash62-paine-2011` (CC0, John Veit [R13]): a Polikarpov I-16 (Shvetsov ASh-62, 9
    cylinders, descended from the licence-built Cyclone) starts and flies, Paine Field, 2011.
    Window 42-48 s, idling. **Pulse 49.7 Hz (+17 dB), main pitch 49 Hz,** with lines at 100 and
    150 Hz: a nine firing at about 660 rpm. Broadband noise up to 15 kHz over it.

### 19. Jet (F119)

- **Planes:** f22 (2 x F119-PW-100).
- **Facts** [26]: twin-spool afterburning turbofan, the spools counter-rotating; 3-stage fan,
  6-stage compressor, 1 + 1 turbine stages; bypass ratio 0.30; 26,000 lbf dry, over 35,000 with
  afterburner; 2D thrust-vectoring nozzle. Spool speeds and fan blade counts not found.
- **No firing note:** a jet's sound is broadband roar from the exhaust, with tones from the fan.
- **Recipe plan:** noise in layers (a low rumble under 200 Hz, a roar band around 1 kHz, a high
  hiss), a fan whine as a sine (its pitch by ear, as it's not known), and afterburner crackle as
  slow-changing noise. Its own idle share (answer 9): 0.6, not confirmed.
- **Recordings** (`...\sound\jet-f119\`):
  - `f22-demo-avalon-2025` (public domain, US Air Force [R15]): the F-22 Demonstration Team at
    Avalon, 2025, a vertical b-roll reel; the F-22 flies at 22-38 s (contact sheet). Window
    26-36 s, no mark. **Pulse none, main pitch 111 Hz.** Steady tones at 110, 221, 443, 664 and
    778 Hz and regular beats in the spectrum over time run through the whole reel, the ground
    shots too: a music bed, so it is **not a clean engine reference**. Under it, broadband roar
    swells toward the end of the window.
  - Not used: archive.org's F-22 demos (1.4 GB each, CC BY-NC-ND, shared with F-35s) and Kogo's
    "F-22 Raptor.ogv" on Commons (GFDL only). A public-domain US Air Force clip with natural sound
    is still to find.

## Japan's engines (2026-12-22)

Asked for by the contributor, 2026-12-22; **the owner's and the contributor's ears pending:** nobody
has listened to any of these yet. They follow the owner's standing rules: one generic sound per
real engine family on the engine model (decided 31, 32), each plane at its own rpm and prop
(decided 33), no whine (decided 38), a quiet idle (decided 39), the rpm straight with the throttle
(decided 30). The five new families are engine-model specs (`assets/sound/engines/<id>.txt`), each
with a fallback recipe; their numbers are in `design/sound_engine_model.md`, Japan's families.

**Where the figures come from:** mostly the engines' own Japanese manuals, held by the US Strategic
Bombing Survey and digitised by Japan's National Diet Library [J1-J10]. A figure with no source is
marked (est.).

| Plane | Engine | Layout | Rated rpm | Gear | Prop | Exhaust |
|---|---|---|---|---|---|---|
| a2n | Kotobuki 2 | 9-cyl, 24.1 L | 2,300 take-off [J11] | direct: the prop's taper is on the crankshaft itself in the manual's drawing [J3] | 2-blade, 2.65 m (`design/planes/a2n.md`) | short pipes on some, a collector on others (photographs); the family's collector |
| ki10 | Ha-9-II (a grown BMW VI) | V12, 160 x 170/178 mm, 42.0 L | 2,000, its manual's maximum (1,850 normal) [J1] | direct [J12] | 3-blade, 2.9 m [J12] | its family's |
| a5m4 | Kotobuki 41 (the Ha-1b's Navy twin) | 9-cyl, 24.1 L | 2,600 [J2] | 0.6875 [J2] | 3-blade, 2.98 m | collector (est.) |
| ki27b | Ha-1b | 9-cyl, 146 x 160 mm, 24.1 L | 2,600, its manual's maximum [J2] | 0.6875 (11/16) [J2] | 2-blade, 2.9 m | collector, one short outlet low each side (photographs) |
| a6m2 | Sakae 12 | 14-cyl, 130 x 150 mm, 27.9 L | 2,550 take-off [J13] | 0.6875 [J13] | 3-blade, 2.9 m | collector, one outlet low each side (photographs) |
| ki43 | Ha-25 (Type 99, 950 hp) | as the Sakae | 2,700 take-off [J4] | 0.6875 [J4] | 2-blade, 2.900 m [J4] | collector (photographs) |
| ki44 | Ha-109 | 14-cyl, 146 x 160 mm, 37.5 L | 2,650 take-off [J14] | 0.6875 (`design/planes/ki44.md`) | 3-blade, 3.0 m | collector, a round outlet each side (photographs) |
| ki45 (twin) | Ha-102 (Mitsubishi Zuisei 21) | 14-cyl, 140 x 130 mm, 28.0 L | 2,700 take-off [J15] | 0.6875 (est.: the Ha-26's [J6]) | 3-blade, 2.95 m | collector (photographs) |
| ki61 | Ha-40 (a licence DB 601A) | inverted V12, 33.9 L | 2,500 take-off [J16] | 0.645 (the DB 601's 20:31) | 3-blade, 3.14 m: 10.3 ft [J17] | the DB 60x's stubs |
| a6m5 | Sakae 21 | as the Sakae 12 | 2,750 take-off [J13] | 0.5833 [J13] | 3-blade, 3.05 m | separate thrust stacks (photographs) |
| ki84 | Ha-45-21 | 18-cyl, 130 x 150 mm, 35.8 L | 2,900: held to it as built (`design/ladders/ki84.md`); 3,000 in full [J10] | 0.5 [J10] | 4-blade, 3.05 m [J18] | separate stacks (photographs) |
| n1k2 | Homare 21 | the same engine | 2,900: held to it as built (`design/ladders/n1k2.md`) | 0.5 | 4-blade, 3.3 m (its manual, `design/planes/n1k2.md`) | six stubs a side, more below (photographs) |

**Why these families:**

- **The Kotobuki** covers three planes: the Kotobuki 41 and the Army's Ha-1b are one engine, and the
  Kotobuki 2 is its direct-drive forebear, the same nine cylinders. The A2N3's plays lower (2,300).
- **The Ki-45's Ha-102 plays the Sakae's sound,** though it's a Mitsubishi: 28.0 L against 27.9, the
  same 2,700 rpm, a collector ring, and the manuals give both the same firing order.
- **The A6M5 has its own, Sakae stacks:** the A6M2's engine by another exhaust, as the P-47D's is the
  Double Wasp by another exhaust (owner's answer 3). Its spec is `like sakae`, with a sharper pulse,
  shorter pipes and three groups of outlets for two.
- **The Ha-109 is no Sakae:** a third bigger, on the Ha-1b's wide cylinders (2.7 L each).
- **The Homare** is one engine under two names, both planes' through separate stacks. It isn't the
  Double Wasp: 35.8 L against 45.9, and faster.
- **The Ki-10 and the Ki-61 need no new family:** their engines are Kawasaki's BMW VI and DB 601
  lines. The BMW VI is still on its recipe (decided 53), so the Ki-10 is 2 to 3 dB louder at full
  throttle than the other single-engined ones, and as loud at idle as at full, as every engine on
  a recipe is (open question 27).

### 20. Kotobuki

- **Planes:** a2n (Kotobuki 2), a5m4 (Kotobuki 41), ki27b (Ha-1b).
- **Firing order:** 1 3 5 7 9 2 4 6 8, every other cylinder [J2, section 63].
- **Firing:** 2,600 rpm 195 Hz; the A2N3's 2,300, 172.5 Hz.
- **Meant to be:** big, slow, separate thumps through a ring: the roughest and slowest-firing of
  Japan's radials.

### 21. Sakae

- **Planes:** a6m2 (Sakae 12), ki43 (Ha-25), ki45 (2 x Ha-102).
- **Firing order:** rear 3, front 4, rear 5, front 6, rear 7, front 1, rear 2, front 3, rear 4,
  front 5, rear 6, front 7, rear 1, front 2: the Ha-115's manual (a Sakae) [J5] and the Ha-26's (the
  Ha-102's forebear) [J6] both give it.
- **Firing:** 2,550 rpm 297.5 Hz; 2,700 315 Hz.
- **Meant to be:** a light, quick, even fourteen, its edges rounded off by the collector ring.

### 22. Sakae stacks

- **Planes:** a6m5 (Sakae 21).
- **Firing:** 2,750 rpm 321 Hz, in the Sakae's order.
- **Meant to be:** the Sakae with the ring taken off: a harder, brighter bark.

### 23. Ha-109

- **Planes:** ki44.
- **Firing order:** the Ha-5's, which it was developed from: rear 1, front 2, rear 3 and so on, the
  Sakae's round again [J7]. The Ha-109's own manual wasn't found.
- **Firing:** 2,650 rpm 309 Hz.
- **Meant to be:** heavier and darker than the Sakae at nearly the same note, a slower beat under it.

### 24. Homare

- **Planes:** ki84 (Ha-45-21), n1k2 (Homare 21).
- **Firing order:** rear 4, front 5, rear 6, front 7, rear 8, front 9, rear 1 and so on, from the
  captured Ki-84's manual [J10], which also numbers the cylinders: clockwise from the cockpit, the
  front row from the bottom, the rear from the top.
- **Firing:** 2,900 rpm 435 Hz; 3,000 450 Hz, the highest of the game's radials.
- **Period description:** the captured one "idled very smoothly", its vibration minor [J10].
- **Meant to be:** a smooth, dense, high roar, with the least unevenness of the five.

### The engine fits

`design/ladders/` gives Japan's planes sixteen engine steps. Their rows go into the table with the
ladders themselves (a row without its step fails a test), at these figures:

| Plane | Step | Engine | Family | Rpm | Blades | Gear | Prop | From |
|---|---|---|---|---|---|---|---|---|
| a2n | 1 | HIKARI 1 | Cyclone | 2,150 | 2 | direct | 2.65 m (est.: step 0's) | its manual: 160 x 180 mm, 32.6 L, 2,150 maximum (1,950 nominal), 730 hp, direct [J8]. Nakajima took the Wright Cyclone F's design nearly whole [J19], so the Cyclone's family |
| ki10 | 1 | HA-9-II OTSU | BMW VI | 2,000 (est.: step 0's) | 3 | direct | 2.9 m | the same engine, liquid-cooled |
| a5m4 | 1 | BOOSTED KOTOBUKI 41 | Kotobuki | 2,600 | 3 | 0.6875 | 2.98 m | the same engine |
| ki27b | 1 | HA-25 | Sakae | 2,700 | 2 | 0.6875 | 2.9 m | the Ki-43-I's engine and prop [J4] |
| a6m2 | 1 | SAKAE 21 | Sakae | 2,750 | 3 | 0.5833 | 3.05 m (est.: the A6M5's) | [J13]; on the A6M3, still through a collector |
| ki43 | 1 | HA-115 | Sakae | 2,800 | 3 | 0.6875 | 2.80 m [J20] | its manual: 2,800 take-off, 11/16 [J5] |
| ki43 | 2 | HA-115-II | Sakae stacks | 2,800 | 3 | 0.6875 | 2.80 m | [J13]; separate stubs |
| ki44 | 1 | HA-109 | Ha-109 | 2,650 | 3 | 0.6875 | 3.0 m | step 0's: no family for its stacks yet, so it sounds as built (open question 29) |
| ki44 | 2 | HA-145 | Homare | 3,000 (est.: the Ha-45-21's) | 3 (as the plane is drawn; the Ki-44-III had the Ki-84's 4 [J14]) | 0.5 (est.) | 3.05 m | a Ha-45 with a two-stage supercharger; the Ki-44-III had single stacks [J14] |
| ki45 | 1 | HA-102 | Sakae stacks | 2,700 | 3 | 0.6875 (est.) | 2.95 m | step 0's engine by separate stacks |
| ki45 | 2 | HA-112-II | Sakae | 2,600 | 3 | 0.633 | 3.0 m (est.: this engine's on the D4Y3) | [J21, J9]; the Ki-96's photograph shows a collector's single outlet [J26] |
| ki61 | 1 | HA-140 | DB 60x | 2,750 | 3 | 0.645 (est.: the Ha-40's) | 3.14 m (est.: step 0's) | [J16]. A US sheet gives the II 4 blades and 10 ft, but from "fragmentary" evidence and with the I's photographs [J25], so not used |
| a6m5 | 1 | KINSEI 62 | Sakae stacks | 2,600 | 3 | 0.633 | 3.0 m | the Ha-112-II's Navy name [J21]; the A6M8 took the D4Y3's prop [J22], 3.0 m [J23] |
| ki84 | 1 | HA-45-21 | Homare | 3,000 | 4 | 0.5 | 3.05 m | its full rating [J10] |
| n1k2 | 1 | HOMARE 21 | Homare | 3,000 | 4 | 0.5 | 3.3 m | its full rating |
| n1k2 | 2 | HOMARE 23 | Homare | 3,000 (est.: the 21's) | 4 | 0.5 | 3.3 m | the 21 with low-pressure fuel injection [J24] |

**The Kinsei plays the Sakae's sound** (HA-112-II, KINSEI 62): it's the Zuisei's long-stroke sister
(140 x 150 mm, 32.3 L), so it goes where the Ha-102 goes, and its manual gives the Sakae's firing
order exactly [J9]. It's 16% bigger than the Sakae, and as far from the Ha-109.

### Still needs a source

- **Which cylinders feed which outlet,** on every one of the five: all (est.), the cylinders nearest
  each outlet.
- **The Ha-109's own manual:** its firing order is the Ha-5's, its rating from Wikipedia.
- **The Ha-102's gear** (est.), **the Ha-9-II Otsu's rpm**, **the Ha-145's rpm and gear**, **the
  Ha-140's gear**, and the props marked (est.) above.
- **The A5M4's exhaust** (est.: a collector, the family's).
- **Real recordings:** none looked for on this PC, whose reference folder isn't here, so none of the
  five has been set beside a real engine.

## What the recordings show

- **Hardly any is at rated rpm:** they're ground runs, taxiing, take-offs and display passes. On
  the ground the pulse (the firing frequency where it's clear) reads 140-250 Hz on the V12s, so
  1,400-2,500 rpm, short of the marked rated frequency (300 Hz on the Merlin and Allison, 240 on
  the DB 601, 315 on the BMW 801, 405 on the R-2800). Only the F4U-4's pass may be near it, if its
  415 Hz line is the firing. They show the kind of sound, not its pitch at full throttle.
- **The firing line is clear on the V12s** running up (+23 to +29 dB on the Merlins, Allison and
  DB 601; +17 on the Merlin 66 idling) and weaker or missing on the two radials (+17 dB on the
  BMW 801, none on the P-47 idling). Likely, though not shown, because 14 or 18 evenly spaced
  pulses make a smoother envelope than 12 heard through stubs.
- **Lower lines** under the firing (half and other orders) show on the V12s: the half-rate voice
  in the plans. On two passes (the Hahnweide 109 and the Harvard) a comb of lines about 19 Hz
  apart shows the half orders themselves: each cylinder a little different.
- **In flight the strongest line is often half the firing frequency** (the F4U-4 at 208 Hz with
  415 above it, likely the P-38 and the Halton Spitfire), and **at take-off the prop's beat can
  lead** (the B-17 at 71.5 Hz). Passes are Doppler-shifted, so their rpm is only rough.
- **Video soundtracks** are mostly clipped (most of the Paine Field videos hit full scale) and
  some are cut above 3.5-7 kHz by their encoding, so their high end and loudness aren't the
  engines'.

## What the synth has (#407)

The recipe format had square, triangle, saw, sine and noise voices, filters, envelopes and
slides. The owner's answer 7 added the three it lacked, with the lines that play a family's
recipe as each engine (`design/sound.md`, Engine lines):

- **The bark** (`bark HZ width depth`): a voice swelling at the firing rate, full at each
  stroke's start and falling away, so noise comes in pulses: the exhaust.
- **A whine apart** (`follow POWER`, with `swell POWER` for its loudness): a voice whose pitch
  rises faster than the crank's as the throttle opens (the turbos, the DB 60x's fluid coupling,
  the superchargers' loudness).
- **Pulse roughness** (`rough SHARE`): each stroke (or tone cycle) at its own random level,
  seeded, so no two are alike: the uneven after-firing [4].
- **Per engine:** `rpm` (the recipe's full throttle, for the pitch factor), `idle` (the jet's),
  `prop` (the plane's own blade-pass) and the twin's second engine (`sound.twin_detune`).

All integer-only, pinned by a third golden hash in `tests/test_synth.cpp`; the older recipes and
both older hashes are unchanged. Since (owner, 2026-12-19) a recipe's **high-cut** (`highcut HZ`,
The high-cut) takes the scratchy top off the whole sound, pinned by a fourth. Since the warm
rework (owner, 2026-12-20), a **soft bark** (`bark ... rise SHARE`: S-curves up and down, no edge)
and a **tracked filter** (`filter ... track [POWER]`: its cutoff following the voice's pitch),
pinned by a fifth.

## The recipes

Twenty-four, `assets/sound/engine-<id>.txt`, each a loop with a 2 s preview, written at its family's
full throttle. Those of the eighteen families on the engine model play only when its spec can't.
Japan's five (2026-12-22) aren't in the comparisons below, made before them. **What each is meant to
be,** its numbers from `--sound-sheet` (its preview, as written, no plane), and how it reads against
the recordings. Whether any sounds right is the owner's call, by ear on the sound board (as each
plane, Q and E) or the sheet's WAVs.

**The common build** (warm since 2026-12-20, The warm rework): a soft noise bark at the firing
rate (rough, dark, its band following the rpm, a little louder with it); a narrow-duty square at
the firing note, low-passed at twice its pitch at full throttle (tracked at power 0.5, so 2.3 times
at cruise and 4.9 at idle; the turbos' 1.8 and 1.5 times); a sine at the half-rate bank beat (a
V12's six stubs a side, a radial's row) or, on the nines, a rounded square at the crank's own
turn, swelling unevenly; the crank's turn as a low sine; the prop as a triangle at the family's
own blade-pass (`prop 1`, so each plane plays its own), low-passed to a thrum; the after-firing
crackle as sparse, rough, dark pops at the bank rate (the V12s); the supercharger's whine as a
quiet sine that swells with the rpm. Every recipe was about -17.7 dBFS RMS at full throttle before
the high-cut (the jet -18.4; its gains scaled to match; with the cut the BMW 801 is -18.6, the rest
within 0.4 dB), and the warm rework kept each one's level.

The table's "Its own touch" is as written since the warm rework; the pulses are unchanged by it.

| Recipe | Meant to be | Firing (written) | Pulse read | Its own touch |
|---|---|---|---|---|
| `kestrel` | The Fury's and Heyford's Kestrel: a lighter, thinner Merlin | 275 Hz | 275.0 Hz | sharp stubs (duty 0.2), the lightest thump (high-passed at 260 Hz), no crank sine |
| `merlin` | The single-stage Merlin's stub bark and crackle | 300 Hz | 300.0 Hz | after-firing pops on the bank strokes; supercharger at 2,150 Hz |
| `merlin-2stage` | As the Merlin, harder, with the two-stage blower's whine | 300 Hz | 300.0 Hz | tighter, rougher bark (width 0.35, rough 0.4), more crackle, a second whine at 3,350 Hz (swell 3), a 4-blade prop at 95 Hz |
| `mercury` | A nine in a collector ring: soft pulses, a big slow prop | 206 Hz | 206.2 Hz | wide-duty firing, the bark low-passed at 800 Hz, a loud prop thrum (46 Hz) |
| `hercules` | The quiet sleeve-valve fourteen | 327 Hz | 326.7 Hz | a shallow bark (depth 0.5), the least roughness of all (0.15), dark (900 Hz), no valve noise |
| `sabre` | The H-24's high, hard note | 740 Hz | 370.0 Hz (half) | a rounded triangle at 740 Hz over a square at 370 and a sine at 185; main pitch 740 Hz |
| `bmw6` | A big slow direct-drive V12 | 170 Hz | 170.0 Hz | a strong half-rate voice (85 Hz), heavy prop beat at 57 Hz, no supercharger |
| `jumo` | The Jumo 210/211: an inverted V12 like the DB, a touch thinner | 270 Hz | 270.0 Hz | as the DB 60x in kind, no fluid coupling |
| `jumo-213` | A faster, harder Jumo | 325 Hz | 325.0 Hz | a tight, rough bark (width 0.35, rough 0.42), loud crackle |
| `db60x` | The DB 601/605's stub bark and fluid-coupled supercharger | 260 Hz | 260.0 Hz | the coupling's whine at 1,500 Hz rising faster than the crank (follow 1.6) |
| `bmw801` | The Fw 190's fourteen with its cooling fan | 315 Hz | 315.0 Hz | the fan's whine (a sine at 928.8 Hz), a breathier bark (high-passed at 400 Hz), cut hardest at 5.5 kHz (The high-cut) |
| `allison` | The P-40's V12: like the Merlin, rounder, less blower | 300 Hz | 300.0 Hz | a wider, softer bark (width 0.6, depth 0.7), a quieter crackle and whine |
| `allison-turbo` | The P-38's quiet, muffled Allison and its turbos | 300 Hz | 300.0 Hz (+24 dB, the weakest) | the bark low-passed at 700 Hz and shallow (depth 0.4); turbo sines at 3.4 and 5.1 kHz and air noise, rising fast (follow 2.2) and near silent at idle (swell 3); main pitch 150 Hz |
| `wasp` | The P-12's and P-26's rough, rasping nine | 169 Hz | 168.8 Hz | a rough bark (rough 0.5), a crank voice at 37.5 Hz, a growling saw at the prop's blade-pass for its tips, low-passed (swell 3) |
| `twin-wasp` | A smoother fourteen | 315 Hz | 315.0 Hz | a quiet half-rate voice, a shallow bark |
| `double-wasp` | The R-2800's deep eighteen | 405 Hz | 202.5 Hz (half) | the half-rate voice louder than the firing (as the F4U-4 reads), a big prop |
| `double-wasp-turbo` | The P-47: the R-2800 muffled by its turbo | 405 Hz | 202.5 Hz (half, +25 dB) | as the Allison turbo's treatment: a shallow, low-passed bark, turbo sines at 3.6 and 5.4 kHz |
| `cyclone` | A big slow nine, the prop leading | 165 Hz | 165.0 Hz | rough half orders (a crank voice at 36.7 Hz), the loudest prop of all with its overtone (`prop 2`) |
| `kotobuki` | A nine of big cylinders in a collector ring (fallback) | 195 Hz | 195.0 Hz | as the Mercury in kind; its uneven voice at 2.5 times the crank (108 Hz), as half the firing would wobble against the A5M4's prop; no supercharger |
| `sakae` | A small, quick fourteen in a collector ring (fallback) | 315 Hz | 315.0 Hz | a rounder, darker bark than its stacks', no supercharger |
| `sakae-stacks` | The Sakae through separate stacks (fallback) | 321 Hz | 320.8 Hz | a sharper bark, cut at 8.5 kHz, no supercharger |
| `ha109` | A big fourteen in a collector ring (fallback) | 309 Hz | 309.2 Hz | a strong half-rate voice (155 Hz), the darkest of Japan's fourteens (centre 399 Hz), no supercharger |
| `homare` | A small, fast eighteen through separate stacks (fallback) | 450 Hz | 225.0 Hz (half) | the half-rate voice over the firing, as the Double Wasps; no supercharger |
| `jet` | The F-22's broadband roar | none | none | a rumble under 220 Hz, a roar band at 300 to 900 Hz following the spool, a faint hiss, a soft afterburner crackle (bark 22, rough 0.9) and fan tones at 2.9 and 4.7 kHz (by ear: their real frequencies not found), spooling from 60% at idle; centre 534 Hz |

**Against the recordings** (re-rendered after the warm rework, 2026-12-20): each family with a
recording was rendered at the rpm share the recording implies, as its plane (factor, prop and
twin; the I-16 with the recipe's own prop), 3 s with the last 2 pictured (`--ref-sheet`, marked at
the predicted line), and set beside the recording's picture. **This table was first made before
the high-cut and the warm rework;** its pulses and centres are now the current recipes', and the
first renders' centres are kept beside them ("first"), as are the bullets below it that weren't
measured again.

| Render | Its pulse now (clearness) | The recording's | Centre: render now / first / recording |
|---|---|---|---|
| `merlin`, Hurricane XIIA at 1,550 rpm | 155.0 Hz (+28 dB) | 155.3 Hz | 286 / 572 / 3,067 Hz |
| `merlin-2stage`, P-51D at 2,480 rpm | 248.0 Hz (+30) | 247.7 Hz | 430 / 1,006 / 3,178 Hz |
| `db60x`, Bf 109 E-3 at 1,405 rpm | 140.5 Hz (+31) | 140.5 Hz | 284 / 550 / 397 Hz |
| `db60x`, Bf 109 (DB 605) at 2,230 rpm | 223.0 Hz (+29) | 222.6 Hz | 392 / 864 / 405 Hz |
| `bmw801`, Fw 190 A-5 at 1,220 rpm | 142.4 Hz (+32) | 142.3 Hz | 338 / 811 / 5,601 Hz |
| `allison`, P-40C at 1,430 rpm | 143.0 Hz (+30) | 143.4 Hz | 254 / 527 / 4,029 Hz |
| `allison-turbo`, P-38 (twin) at 2,780 rpm | 139.3 Hz (half, +21) | 139.1 Hz | 379 / 855 / 724 Hz |
| `double-wasp`, F4U-4 at 2,770 rpm | 207.7 Hz (half, +31) | 207.7 Hz | 417 / 1,039 / 806 Hz |
| `wasp`, Harvard at 2,250 rpm | 168.8 Hz (+29) | 285.0 Hz | 282 / 785 / 544 Hz |
| `double-wasp-turbo`, P-47D at 750 rpm | 56.2 Hz (+26) | none (idling) | 141 / 299 / 335 Hz |
| `cyclone`, B-17 (as a twin) at 2,540 rpm | 190.8 Hz (+28) | 71.5 Hz (the prop) | 308 / 697 / 667 Hz |
| `cyclone`, I-16 at 660 rpm | 49.5 Hz (+24) | 49.7 Hz | 119 / 189 / 1,769 Hz |

- **The pulse matches** on nine of the twelve, the same pulses as the first renders' (the B-17's
  190.9 Hz then). The Harvard's 285 Hz is still unexplained (Wasp, Recordings); at the B-17's
  take-off its props lead, where the recipe's firing does.
- **The centres** are now about half the first renders' (the high-cut and the warm rework
  together; the rework alone, against the same renders with the high-cut, took each to 0.37 to
  0.63 of what it was). Every render's centre is now under its recording's, the nearest the
  DB 605's (392 against 405 Hz), where six were above.
- **The highs:** the Paine Field videos are clipped and carry flat noise to 15 kHz (centres
  3-5.6 kHz: wind, crowd and the camera as much as the engine); the Hahnweide passes are cut
  above 7-8 kHz. Neither is the engine's own top end, so the recipes aren't matched to them.
- **The lows** (the first renders', not measured again): the renders hold 15-25 dB more below
  about 150 Hz than every recording (the crank sine and the bank voice), which are distant camera
  microphones. Whether the cockpit should have that weight is the owner's ear's to say.
- **The tones:** the renders' firing and half-rate lines stand out more cleanly than the
  recordings', which smear into a comb of half orders (the Bf 109's, the Harvard's): the
  roughness evens it a little, not as much. Since the warm rework they stand 3 to 9 dB less clear
  than with the high-cut alone (+21 to +32 now, the recordings' +15 to +29): still clearer than the
  recordings', but level with the P-40C's and the P-38's (within 1 dB).

## The high-cut (owner, 2026-12-19)

"Engines like the BMW801 have a lot of scratchy noise at the high end." Every recipe now has a
`highcut` line (`design/sound.md`, Engine high-cut): two 12 dB low-passes in a row on the whole
sound, 24 dB an octave, 6 dB down at the cutoff; `sound.engine_highcut` moves them all together.

**How it was measured:** each recipe rendered by the game's own synth (a continuous voice, as
written, no plane, seed 1), 1 s skipped and 2 s analysed (8,192-point Hann frames, half
overlapped, power averaged), at full throttle (rpm share 1) and at idle (a sixth; the jet its
`idle` 0.6). The top end is the energy above 4 kHz and above 8 kHz, in dB under the whole
(`>4k`, `>8k`); the centre is the spectrum's mean. Each voice was also played alone for its own
top, and each tone voice alone (roughness off, 32,768-point frames) for its power off its
harmonics: its aliasing.

**Where the scratch is, and why:**

- **The noise barks.** In every piston recipe the exhaust bark (a noise voice) carries nearly all
  the energy above 4 kHz: the BMW 801's bark alone is -23 dBFS above 4 kHz, its tone voices -57
  to -100. The BMW 801's is the brightest by design: low-passed at 9 kHz (the others 1.5 to 7 kHz),
  high-passed at 500 Hz, its noise changing 16,000 times a second, written to match the "hiss band
  higher than the V12s'" of the Paine Field Fw 190 run. That recording's top (centre 5.6 kHz,
  flat to 15 kHz, clipped) is as much wind, crowd and camera as engine (What the recordings show).
  At full throttle the BMW 801 had -6.7 dB above 4 kHz and -14.2 above 8 kHz, the next (the
  Kestrel) -9.4 and -18.5, the cleanest radials about -22 and -32. That's the over-bright layer.
- **The crackle and the turbos' air:** the V12s' after-firing crackle (noise high-passed at 1.1 to
  1.5 kHz with no low-pass, changing 8,000 to 10,000 times a second) and the turbo air noise
  (20,000 a second, high-passed at 3 kHz, no low-pass) fill 12 to 24 kHz, -44 to -56 dBFS, with
  their sample-and-hold steps. The jet's hiss (noise every sample, high-passed at 5 kHz) is the
  brightest of all above 16 kHz (-37 dBFS).
- **Not aliasing:** every tone voice's power off its harmonics is 33 to 65 dB under it; the most
  is the Sabre's 740 Hz saw, -25 dB under itself (about -45 dBFS in all), not a scratch.
- **At idle** every top is far lower (the noise clocks follow the rpm): the BMW 801's 22 dB under
  above 4 kHz. The scratch is a full-throttle one.

**The rule:** each family cut where its energy above 8 kHz at full throttle sits 32 dB under the
whole, as the cleanest radials' (the Mercury, Hercules, BMW VI and Cyclone) already did, rounded
to 500 Hz. Then by judgement: the **BMW 801 a step harder** (5,500 Hz, the rule's 5,800), as the one
the owner named; the **jet lighter** (10,000 Hz, the rule's 8,600), as a jet's roar is broadband
hiss (open question 19); and those already that clean at **16,000 to 18,000 Hz,** barely touched.
The 24 dB slope keeps the bite under the cut: the BMW 801 cut at 5.8 kHz with one 12 dB filter
would need 3 kHz, and its centre would fall to 0.8 kHz rather than 1.2.

| Recipe | Cut (Hz) | >4k / >8k / centre before | after | Loudness | Idle >4k before / after |
|---|---|---|---|---|---|
| `bmw801` | 5,500 | -6.7 / -14.2 dB / 2,111 Hz | -12.3 / -33.8 dB / 1,134 Hz | -0.9 dB | -22.3 / -27.5 dB |
| `kestrel` | 6,500 | -9.4 / -18.5 / 1,416 | -12.8 / -33.4 / 1,005 | -0.4 | -26.0 / -29.5 |
| `jumo-213` | 7,000 | -11.0 / -19.0 / 1,200 | -14.0 / -32.5 / 912 | -0.2 | -27.3 / -29.9 |
| `sabre` | 7,000 | -10.5 / -20.3 / 1,458 | -13.1 / -33.1 / 1,201 | -0.3 | -24.5 / -26.6 |
| `merlin-2stage` | 7,500 | -11.3 / -20.3 / 1,247 | -13.6 / -32.0 / 1,029 | -0.1 | -28.0 / -30.4 |
| `merlin` | 7,500 | -10.9 / -20.9 / 1,186 | -13.0 / -32.4 / 972 | -0.1 | -28.5 / -31.1 |
| `double-wasp` | 8,000 | -11.3 / -22.9 / 1,038 | -12.8 / -31.8 / 892 | -0.1 | -29.3 / -31.2 |
| `db60x` | 8,000 | -12.1 / -22.1 / 1,052 | -13.7 / -32.6 / 908 | -0.1 | -29.8 / -31.8 |
| `jumo` | 8,000 | -11.8 / -22.4 / 1,040 | -13.4 / -32.7 / 897 | -0.1 | -29.7 / -31.7 |
| `twin-wasp` | 9,000 | -11.3 / -25.0 / 1,276 | -12.1 / -31.7 / 1,196 | 0.0 | -29.2 / -30.3 |
| `allison-turbo` | 9,500 | -16.2 / -23.4 / 970 | -17.5 / -32.0 / 906 | -0.1 | -41.5 / -43.0 |
| `allison` | 10,000 | -13.1 / -25.9 / 1,055 | -13.6 / -32.0 / 1,008 | 0.0 | -30.4 / -31.0 |
| `double-wasp-turbo` | 10,000 | -16.6 / -24.1 / 977 | -17.8 / -31.7 / 924 | -0.1 | -41.2 / -42.7 |
| `jet` | 10,000 | -14.8 / -17.3 / 1,024 | -18.2 / -28.7 / 745 | -0.1 | -20.9 / -25.1 |
| `wasp` | 11,000 | -13.5 / -27.8 / 786 | -13.8 / -32.0 / 759 | 0.0 | -29.5 / -29.9 |
| `cyclone` | 16,000 | -16.6 / -30.4 / 584 | -16.7 / -32.4 / 578 | 0.0 | -32.8 / -33.0 |
| `bmw6` | 18,000 | -21.6 / -30.6 / 447 | -21.8 / -32.2 / 442 | 0.0 | -37.8 / -38.2 |
| `hercules` | 18,000 | -18.0 / -31.6 / 929 | -18.1 / -33.1 / 926 | 0.0 | -33.7 / -33.8 |
| `mercury` | 18,000 | -22.0 / -32.7 / 487 | -22.1 / -34.2 / 484 | 0.0 | -37.4 / -37.7 |
| `default` | 18,000 | -43.2 / -61.7 / 166 | -43.2 / -61.8 / 166 | 0.0 | -52.0 / -52.0 |

- **After:** every piston recipe's top above 8 kHz is 32 to 34 dB under its whole at full throttle
  (the jet 29), where it was 14 to 33. The BMW 801 is still the brightest above 4 kHz (-12.3 dB),
  in character with its bark, and loses 0.9 dB in all (its sheet's RMS -17.7 to -18.6 dBFS); every
  other recipe 0.4 dB or less. Pulses and main pitches are unchanged (the sheet's `numbers.txt`).
- **Against the recordings:** the ground runs at Paine Field have more top than any recipe before
  or after (the Fw 190 A-5 -2.7 dB above 4 kHz, the Hurricane and P-51D -5.2, clipped and windy);
  the passes have less (the Bf 109 E-3 -22.7, the Harvard -24.6, the P-47D -23.0, cut by distance
  and encoding). So the recordings don't settle where an engine's own top is; the cut is by
  measure and by the owner's ear.
- **A recipe fix not made:** the BMW 801's bark could be written darker itself (its low-pass at
  9 kHz brought down) rather than cut after. It's left as written so the cut alone moves it: the
  owner's choice (open question 20, answered 2026-12-20). Since then the warm rework (below) has
  written every bark darker, the BMW 801's too.

## The warm rework (owner, 2026-12-20)

"I'd still like to make the engine sounds less harsh." Harsh both ways: the buzzy, raspy tone
(the squares' and saws' upper harmonics) and the hiss and grit (the noise layer), in every
engine, all the time, idle and cruise too. "Rounder, warmer": toward triangles and filtered tones,
more like a real engine's rumble even if less chiptune, a deliberate step away from the chip
waveforms' full detail for the engines (The owner's rules). **Kept:** each family's firing pulse,
main pitch, rhythm (twins, half-rate pulses, after-firing), prop beat and rpm-following, matched
to the recordings' rhythm and pitch, not their brightness; its loudness (RMS within about 1 dB);
the high-cuts and `sound.engine_highcut`. The jet rounder too, keeping its broadband roar and fan,
with less hiss.

**Where the harshness came from** (each voice played alone, as in The high-cut):

- **The tones' filters stood still.** Each firing square was low-passed at a fixed 700 to 1,500 Hz
  (the bank's 400 to 800, the Sabre's 740 Hz saw at 3,500): 2 to 5 times its pitch at full
  throttle, but 14 to 30 times at idle, where the pitch is a sixth. So the buzz was loudest at
  idle and cruise, where the owner hears it most.
- **The bark's edge.** A bark jumped to full at each stroke's start, then fell away. That step
  spreads its noise up the spectrum whatever it's filtered to: the sizzle. In every piston recipe
  the bark carried most of the energy above 2 kHz (the Merlin's bark -25 dBFS above 2 kHz, its
  firing square -43).
- **Roughness as steps.** `rough` changed a tone's level at the start of each of its cycles, after
  its filters, so a square stepped up and down unfiltered: a rasp. (A sine's cycle starts at zero,
  so a sine's roughness stays smooth.)
- **Bright noise.** The barks' noise changed 9,000 to 16,000 times a second under low-passes at
  1.5 to 9 kHz; the crackle's 6,000 to 10,000 with only a high-pass (900 to 1,500 Hz); the turbo
  air's 20,000 high-passed at 3 kHz; the jet's hiss every sample above 5 kHz. And at idle a bark's
  noise slows with the rpm (to about 2,500 a second) under a cutoff that doesn't: its steps come
  through as grit.
- **The whines** (superchargers, turbos, the jet's fan) are pure sines at 1.5 to 5.4 kHz: not
  harsh in themselves, but with the rest darker they'd stand out (the Merlin's at 2,150 Hz was
  -33 dBFS, its whole top above 2 kHz -24).

**Two synth lines,** each opt-in and integer-only (`design/sound.md`, Recipe format and Engine
lines):

- **A soft bark** (`bark ... rise SHARE`): the swell rises on an S-curve over `rise` of the cycle
  and falls on another over `width`, so it has no edge anywhere. Its roughness sets each swell's
  height, the floor between them steady, so a new stroke's level brings no step either.
- **A tracked filter** (`filter ... track [POWER]`): the cutoff follows the voice's own pitch, to
  POWER (1: in step; 0.5: half as far in octaves). At power 1 a pulse low-passed at twice its pitch
  stays that round at any rpm. The firing's filters use 0.5, so they're rounder at idle and cruise
  too, though less than at full throttle: the cutoff sits at twice the pitch at full throttle, 2.3
  times at cruise and 4.9 at idle (the fixed ones were 14 to 30 times at idle). The barks' 0.35
  falls less still: at idle, where the pitch is a sixth, their band is about half (0.53) as
  high. The props are at power 1, in step.

A recipe without them plays bit for bit as before: the four golden hashes didn't move, and a
fifth pins the new lines.

**What changed, voice by voice** (every piston recipe the same way):

- **The firing:** still a narrow square at the firing note, its duty kept, but low-passed at twice
  its pitch at full throttle, tracked at power 0.5 (2.3 times at cruise, 4.9 at idle), and with no
  roughness of its own (the bark carries it): its third harmonic and up fall away at full
  throttle, so it's round, not buzzing. The two turbos' are duller still, low-passed at 1.8 times
  (the Allison turbo, 540 Hz) and 1.5 times (the Double Wasp turbo, 600 Hz). The Sabre's high note
  is a triangle at 740 Hz low-passed at 1,500 Hz (tracked 0.5), where it was a saw; its
  crankshaft's square at 370 Hz is low-passed at twice its pitch as the others' firing.
- **The bank** (the V12s' half-rate voice, the radials' row, the Sabre's quarter): a sine where it
  was a wide square, its roughness kept (smooth on a sine), but for the Merlin's and the two-stage
  Merlin's, raised from 0.1 to 0.15. The nines' crank voice (Wasp, Cyclone) a wide square
  low-passed at 150 Hz (tracked 0.5), uneven now by a soft swell each turn (`bark` at its own
  pitch, rise 0.5, rough 1, where its roughness was 0.4 and 0.45), not by steps.
- **The prop:** its triangle low-passed at 2.5 times its blade-pass, fully tracked, so it thrums.
  The Cyclone's overtone the same.
- **The bark:** a soft bark (rise 0.1 to 0.15), its noise changing 3,500 to 6,000 times a second
  (was 9,000 to 16,000), between a high-pass at 90 to 400 Hz and a low-pass at 700 to 1,400 Hz,
  both tracked at power 0.35. Its swell (0.25, was 0.5) keeps more of it at idle, where the tones
  lost their buzz; without that, idle would be heard much quieter (below). Its width, depth and
  roughness are as before but for the Sabre's: narrower and deeper (width 0.45 to 0.4, depth 0.75
  to 1, so silent between strokes).
- **The after-firing crackle:** dark pops: a soft bark (rise 0.04; the BMW VI's 0.05), its noise
  at 2,800 to 4,000 a second, between 250 to 400 Hz and 1.1 to 1.6 kHz (tracked 0.5), where it
  was high-passed at 0.9 to 1.5 kHz with nothing above.
- **The whines:** at their own frequencies, swells and `follow`, only their gains lowered, and the
  BMW 801's fan a sine (was a triangle). Against the whole, whose RMS at full throttle is as before
  (to 0.1 dB), each whine's change is its gain's (the turbos', the jet's and the BMW 801's,
  rendered alone at full throttle, agree to 0.1 dB):

  | Kind | Whines (Hz): change in dB | Range |
  |---|---|---|
  | The loud superchargers | `merlin` (2,150) -6.3; `jumo-213` (2,300) -7.6; `sabre` (2,600) -7.7; `merlin-2stage` first stage (2,150) -7.4, second (3,350) -8.4 | -6.3 to -8.4 |
  | The faint superchargers | `kestrel` (2,000) -6.0; `bmw801` (2,100) -5.5; `cyclone` (1,600) -5.4; `jumo` (1,750) -5.2; `allison` (1,950) -5.0; `twin-wasp` (2,000) -4.9; `double-wasp` (2,100) -4.4; `wasp` (1,500) -4.2; `mercury` (1,700) -4.1; `hercules` (1,800) -3.5 | -3.5 to -6.0 |
  | The DB 60x's fluid coupling | `db60x` (1,500, follow 1.6) -3.2 | -3.2 |
  | The turbos | `allison-turbo` turbo (3,400) -7.0, compressor (5,100) -8.5; `double-wasp-turbo` turbo (3,600) -6.5, compressor (5,400) -8.2 | -6.5 to -8.5 |
  | The jet | fan (2,900) -3.0; compressor (4,700) -6.0 | -3.0 to -6.0 |
  | The BMW 801's cooling fan | 929 Hz, a triangle at 0.047 to a sine at 0.041: its fundamental +0.6 (+0.5 in all) | +0.6 |

  The BMW VI and `engine-default` have none. **The turbos' air:** a soft, steady rush, no longer
  barking at the turbo's pitch: its noise at 7,000 a second (was 20,000) between 800 and 2,200 Hz
  (the P-47's 850 and 2,300; tracked 0.5), where it was high-passed at 3 kHz with nothing above.
  Its gain is 2 to 2.4 dB lower, but its level is as before (within 0.3 dB): it moved down, its
  part above 4 kHz 18 to 19 dB lower.
- **The Wasp's tips:** the saw at the prop's blade-pass low-passed at 4 times it (tracked), not
  high-passed: a growl, still swelling at full power.
- **The jet:** its roar band from noise at 9,000 a second (was 18,000), between 300 and 900 Hz,
  tracked to the spool; its hiss from noise at 16,000 a second between 3 and 7 kHz, a third of its
  gain (6 dB down in all, 7.7 above 4 kHz); its crackle a soft bark; its fan and compressor tones
  3 and 6 dB down.
- **`engine-default`** (S1): its saw low-passed at twice its pitch and its beat's square at 2.67
  times (both tracked 0.5), its roar darker.
- **Gains** rebalanced so each recipe's RMS at full throttle is its own before (to 0.1 dB); the
  Sabre's high note and crankshaft voice, and the P-47's firing and row voices, rebalanced so their
  pulse reads as before (370 and 202.5 Hz). The high-cuts are unchanged: they take only what's
  left of the top.

**How it was measured:** each recipe by the game's synth (a continuous voice, as written, no plane,
seed 1), 1 s skipped and 3 s analysed (8,192-point Hann frames, half overlapped), at full throttle
(rpm share 1), cruise (70% throttle: 0.75 of the rpm, the jet 0.88) and idle (a sixth; the jet
0.6). RMS in dBFS; an A-weighted level (A, dB) as a guide to how loud it's heard; the spectrum's
centre; the energy above 2 kHz and above 4 kHz in dB under the whole; the sheet's pulse (with its
clearness) and main pitch (`sound_numbers`). Before / after, at full throttle:

| Recipe | RMS | A | Centre (Hz) | >2k | >4k | Pulse (Hz) | Main pitch (Hz) |
|---|---|---|---|---|---|---|---|
| `kestrel` | -16.9 / -16.9 | -20.5 / -22.0 | 1004 / 489 | -7.8 / -18.0 | -12.8 / -39.3 | 275.0 (+37) / 275.0 (+30) | 275 / 275 |
| `merlin` | -16.7 / -16.7 | -20.4 / -21.9 | 975 / 475 | -7.7 / -17.3 | -13.0 / -40.0 | 300.0 (+36) / 300.0 (+29) | 300 / 300 |
| `merlin-2stage` | -16.6 / -16.6 | -20.1 / -21.7 | 1025 / 501 | -7.1 / -15.2 | -13.6 / -36.9 | 300.0 (+36) / 300.0 (+30) | 300 / 300 |
| `mercury` | -16.5 / -16.5 | -22.8 / -23.9 | 484 / 313 | -12.6 / -29.1 | -22.1 / -45.5 | 206.2 (+33) / 206.2 (+28) | 206 / 206 |
| `hercules` | -16.5 / -16.5 | -19.7 / -22.3 | 919 / 410 | -8.6 / -26.0 | -18.0 / -45.5 | 326.7 (+31) / 326.7 (+29) | 327 / 327 |
| `sabre` | -16.8 / -16.8 | -19.4 / -20.7 | 1199 / 576 | -6.7 / -18.3 | -13.0 / -36.6 | 370.0 (+37) / 370.0 (+36) | 740 / 740 |
| `bmw6` | -16.6 / -16.6 | -23.4 / -24.5 | 445 / 279 | -12.6 / -28.6 | -21.8 / -45.2 | 170.0 (+35) / 170.0 (+29) | 170 / 170 |
| `jumo` | -16.6 / -16.6 | -20.6 / -22.2 | 899 / 437 | -8.5 / -19.4 | -13.3 / -40.5 | 270.0 (+36) / 270.0 (+30) | 270 / 270 |
| `jumo-213` | -16.7 / -16.7 | -20.3 / -21.8 | 917 / 489 | -8.2 / -16.3 | -14.0 / -36.8 | 325.0 (+37) / 325.0 (+30) | 325 / 325 |
| `db60x` | -16.7 / -16.7 | -20.5 / -22.0 | 906 / 466 | -8.9 / -19.7 | -13.7 / -40.9 | 260.0 (+37) / 260.0 (+30) | 260 / 260 |
| `bmw801` | -17.4 / -17.4 | -20.7 / -21.4 | 1126 / 602 | -6.8 / -16.6 | -12.3 / -39.2 | 315.0 (+38) / 315.0 (+32) | 315 / 315 |
| `allison` | -16.6 / -16.6 | -20.1 / -22.1 | 1013 / 437 | -7.6 / -22.2 | -13.5 / -44.6 | 300.0 (+33) / 300.0 (+28) | 300 / 300 |
| `allison-turbo` | -16.6 / -16.6 | -20.1 / -22.9 | 902 / 408 | -9.0 / -17.4 | -17.5 / -27.6 | 300.0 (+27) / 300.0 (+25) | 150 / 150 |
| `wasp` | -16.5 / -16.4 | -21.9 / -24.4 | 782 / 282 | -8.4 / -25.8 | -13.6 / -45.8 | 168.8 (+35) / 168.8 (+29) | 169 / 169 |
| `twin-wasp` | -16.5 / -16.5 | -19.6 / -21.3 | 1191 / 506 | -6.5 / -20.0 | -12.2 / -43.0 | 315.0 (+34) / 315.0 (+29) | 315 / 315 |
| `double-wasp` | -16.6 / -16.6 | -21.1 / -22.7 | 890 / 414 | -8.3 / -19.5 | -12.9 / -41.3 | 202.5 (+37) / 202.5 (+30) | 203 / 203 |
| `double-wasp-turbo` | -16.6 / -16.6 | -20.0 / -23.2 | 923 / 399 | -9.1 / -17.4 | -17.8 / -27.5 | 202.5 (+28) / 202.5 (+26) | 203 / 202 (202.5 both) |
| `cyclone` | -16.5 / -16.5 | -22.8 / -24.9 | 587 / 256 | -9.8 / -27.1 | -16.4 / -45.6 | 165.0 (+33) / 165.0 (+29) | 165 / 165 |
| `jet` | -16.6 / -16.6 | -20.7 / -21.5 | 745 / 521 | -10.1 / -14.9 | -18.2 / -25.3 | none / none | 132 / 133 |
| `default` | -11.0 / -11.0 | -22.3 / -26.4 | 166 / 111 | -30.0 / -46.2 | -43.1 / -58.5 | 75.0 (+40) / 75.0 (+40) | 75 / 75 |

At idle and at cruise:

| Recipe | Idle RMS | Idle A | Idle centre | Idle >2k | Idle pulse | Cruise RMS | Cruise A | Cruise centre | Cruise >2k |
|---|---|---|---|---|---|---|---|---|---|
| `kestrel` | -17.1 / -16.5 | -28.6 / -30.5 | 159 / 111 | -22.7 / -44.0 | 45.8 / 45.8 | -16.8 / -16.8 | -21.3 / -22.8 | 817 / 400 | -8.8 / -22.2 |
| `merlin` | -16.8 / -16.4 | -28.8 / -30.8 | 147 / 106 | -23.6 / -44.7 | 50.0 / 50.0 | -16.6 / -16.6 | -21.3 / -22.7 | 765 / 383 | -9.3 / -23.6 |
| `merlin-2stage` | -16.7 / -16.2 | -28.9 / -30.6 | 145 / 105 | -24.1 / -43.7 | 50.0 / 50.0 | -16.7 / -16.4 | -21.3 / -22.6 | 738 / 393 | -9.8 / -21.2 |
| `mercury` | -16.8 / -16.7 | -30.5 / -34.0 | 93 / 72 | -27.0 / -52.7 | 34.4 / 34.4 | -16.5 / -16.4 | -23.5 / -24.9 | 405 / 256 | -13.5 / -36.8 |
| `hercules` | -17.3 / -16.8 | -28.1 / -32.6 | 168 / 96 | -22.4 / -51.2 | 54.4 / 54.5 | -16.4 / -16.4 | -20.3 / -23.5 | 779 / 329 | -9.6 / -32.3 |
| `sabre` | -17.5 / -16.7 | -26.2 / -32.1 | 258 / 110 | -18.3 / -47.1 | 30.8 / 61.7 | -16.9 / -16.7 | -20.1 / -21.9 | 1015 / 445 | -7.9 / -23.1 |
| `bmw6` | -16.7 / -16.8 | -32.3 / -34.6 | 71 / 63 | -27.4 / -52.3 | 28.3 / 28.3 | -16.5 / -16.4 | -24.3 / -25.4 | 358 / 230 | -13.9 / -36.4 |
| `jumo` | -16.6 / -16.2 | -29.0 / -31.2 | 136 / 97 | -24.0 / -45.1 | 45.0 / 45.0 | -16.5 / -16.4 | -21.5 / -23.1 | 709 / 352 | -9.6 / -23.9 |
| `jumo-213` | -16.5 / -16.2 | -28.3 / -30.4 | 154 / 110 | -23.6 / -43.7 | 54.2 / 54.2 | -16.6 / -16.5 | -21.3 / -22.7 | 716 / 393 | -10.3 / -21.5 |
| `db60x` | -17.0 / -16.4 | -29.7 / -31.6 | 130 / 95 | -24.0 / -45.4 | 43.3 / 43.3 | -16.7 / -16.6 | -21.8 / -23.2 | 695 / 359 | -9.9 / -24.0 |
| `bmw801` | -18.2 / -18.0 | -28.9 / -30.2 | 177 / 133 | -21.4 / -40.4 | 52.5 / 52.5 | -17.4 / -17.4 | -21.4 / -22.3 | 959 / 491 | -7.5 / -20.7 |
| `allison` | -17.0 / -16.5 | -28.8 / -31.2 | 149 / 104 | -22.6 / -48.7 | 50.0 / 50.0 | -16.5 / -16.3 | -20.8 / -22.9 | 808 / 355 | -8.6 / -27.6 |
| `allison-turbo` | -17.5 / -16.7 | -28.2 / -33.1 | 163 / 91 | -27.4 / -53.7 | 50.0 / 50.0 | -16.8 / -16.5 | -21.3 / -24.2 | 585 / 299 | -14.5 / -31.9 |
| `wasp` | -17.5 / -16.7 | -31.4 / -34.2 | 94 / 64 | -23.2 / -50.8 | 28.1 / 28.1 | -16.7 / -16.5 | -23.0 / -25.4 | 581 / 236 | -9.8 / -31.7 |
| `twin-wasp` | -17.4 / -16.6 | -28.0 / -30.7 | 179 / 115 | -21.7 / -47.0 | 52.5 / 52.5 | -16.5 / -16.5 | -20.3 / -22.2 | 975 / 412 | -7.5 / -25.8 |
| `double-wasp` | -16.8 / -16.8 | -29.4 / -31.6 | 132 / 94 | -24.1 / -44.6 | 33.8 / 33.7 | -16.6 / -16.5 | -21.9 / -23.6 | 706 / 336 | -9.5 / -24.5 |
| `double-wasp-turbo` | -17.5 / -16.9 | -28.2 / -33.5 | 166 / 86 | -27.0 / -53.8 | 33.8 / 33.8 | -16.7 / -16.6 | -21.0 / -24.5 | 607 / 290 | -14.0 / -31.8 |
| `cyclone` | -17.2 / -16.6 | -32.4 / -34.9 | 72 / 56 | -24.7 / -51.2 | 55.0 / 27.5 | -16.5 / -16.4 | -23.8 / -25.9 | 447 / 208 | -11.2 / -33.9 |
| `jet` | -19.8 / -20.5 | -25.4 / -29.2 | 489 / 251 | -14.5 / -27.5 | none / none | -17.4 / -17.7 | -22.0 / -23.6 | 660 / 425 | -10.8 / -16.2 |
| `default` | -11.2 / -10.9 | -29.4 / -35.9 | 44 / 27 | -37.1 / -61.0 | 25.0 / 25.0 | -11.0 / -11.0 | -23.1 / -27.6 | 139 / 88 | -32.7 / -45.1 |

- **Clearly warmer:** at full throttle every piston recipe's centre falls by a third to nearly two
  thirds (the Merlin's 975 to 475 Hz, the BMW 801's 1,126 to 602), its energy above 2 kHz 8 to
  17 dB lower and above 4 kHz 23 to 32 dB lower (the two turbos 10: what's left above 4 kHz is
  nearly all their compressor sine, itself 8.2 to 8.5 dB down). At cruise the drop above 2 kHz is
  11 to 23 dB, at idle 19 to 29.
- **Identity, kept but for two families' part-throttle readings:** every pulse and main pitch is
  the same at full throttle, and in the sheet's previews (`numbers.txt`). At cruise and idle every
  pulse is the same and every main pitch within a hertz, but the Sabre's and the Cyclone's, whose
  readings moved to the voices that lead at full throttle (open question 26):
  - **The Sabre's main pitch** is its 740 Hz note's at every throttle now: 555 Hz at cruise (was
    139, its quarter-firing voice's) and 123 Hz at idle (was 61, its crankshaft's 370 Hz voice's).
    **Its idle pulse** reads its crankshaft's (61.7 Hz), as at full throttle, where it read its
    quarter-firing (30.8).
  - **The Cyclone's main pitch** at cruise is its firing's, 124 Hz (165 x 0.75), as at full
    throttle, where its prop's beat led (46 Hz at cruise, read as 44); at idle it's 23 Hz both
    times (the spectrum's lowest reading). **Its idle pulse** reads its firing (27.5 Hz), as at
    full throttle, where it read twice that (55.0).
- **The pulses stand less clear** above their neighbours (the soft bark's swell is gentler): 1 to
  7 dB at full throttle, 1 to 9 at cruise, and up to 10 at idle (the Allison and the Twin Wasp 36
  to 26 dB, the Allison turbo 33 to 25; the Sabre and the Wasp unchanged). Still +25 or more at
  full throttle and at cruise; at idle +18 to +34, the Cyclone's now the weakest (+18, was +22),
  the BMW VI's next (+23, was +26).
- **Loudness:** RMS as before at full throttle, within 0.8 dB at idle and 0.3 at cruise. How loud
  each is heard is another matter: with the top gone, the A-weighted level is 0.7 to 3.2 dB lower
  at full throttle (the default 4.1), 0.9 to 3.5 at cruise and 1.3 to 5.9 at idle (the default
  6.5): the turbos, the Hercules and the Sabre most (open question 22).
- **The jet:** centre 745 to 521 Hz, above 4 kHz -18.2 to -25.3 dB: still the brightest, as its
  roar and fan tones are; the hiss itself 6 dB down in all and 7.7 above 4 kHz.
- **Against the recordings:** re-rendered at the recordings' rpm (The recipes, Against the
  recordings), every pulse reads as before, 3 to 9 dB less clear, and every centre is now under its
  recording's.

## Each plane's cockpit (Sound Mode, #407)

Sound Mode's SIMULATION (owner, 2026-12-19; `design/sound.md`, Sound Mode) hears the outside
through your own plane's cockpit: a closed canopy muffles it more than an open cockpit. Each plane
follows its real cockpit as it was built; a bomber's is its pilot's place. The game's table is
`kCockpits` in `core/engine_sound.cpp` (`cockpit_of`), and its test
(`tests/test_engine_sound.cpp`) checks that every plane has its row, once, and that the open
ones are these twelve.

**Open (12):** the biplanes but the Gladiator (Japan's A2N3 and Ki-10 with them), the P-26A, the
A5M4, and the B-6A, Heyford and Do 23G's pilots.

| Plane | Cockpit | Source |
|---|---|---|
| p12e | open | C1; the model's open cockpit with the Panama headrest (`design/planes/p12e.md`) |
| p26a | open | C2: "the open cockpit, fixed landing gear, externally braced wing design was the last such design procured by the USAAC as a fighter" |
| he51b | open | `design/planes/he51b.md` (Crew: pilot, open cockpit) |
| ar65 | open | `design/planes/ar65.md` (Crew: pilot, open cockpit) |
| fury1 | open | `design/planes/fury1.md` (Crew: pilot, open cockpit) |
| gauntlet2 | open | `design/planes/gauntlet2.md` (an open cockpit; the RAF's last open-cockpit fighter) |
| heyford | open | C3: "Open positions were provided for the pilot and both the nose and dorsal gunners" |
| b6a | open | C4, C5: open gun positions, the nose gunner in an open cockpit ahead of the pilots, as in the First World War's bombers; the model's open cockpits. The pilots' own cockpit being open is from photographs: no text found says so in as many words |
| do23g | open (the owner's choice, 2026-12-19: open as researched; open question 18) | C6: the pilot and co-pilot side by side ahead of the wing, the bomb aimer in the glazed nose with an open gun position above, a gunner behind the wing; C7: a scale plan of the Do 23G with "three open cockpits"; it was the Do 11's line, whose crew places were open (C8). No source says outright whether the pilots' place was roofed. The game's model has a 3 u glass block over the cockpit and no pilot's head, which reads more like a canopy; the sound follows the research, not the model |
| a2n | open | `design/planes/a2n.md` and its photographs: a biplane's open cockpit, as the model's |
| ki10 | open | `design/planes/ki10.md` (a windscreen alone, from photographs), as the model's |
| a5m4 | open | `design/planes/a5m4.md`: "an open cockpit" |
| gladiator1 | closed | `design/planes/gladiator1.md`: "the RAF's last biplane fighter and its first with an enclosed cockpit" |
| b10b | closed | C9: after the XB-10, "addition of canopies for all crew positions" (the prototype's were open), and the B-10B "had only minor changes from the YB-10" |
| he111b | closed | C10: the early He 111s "initially had a conventional stepped cockpit"; C11: "a stepped cabin with a separate cockpit enclosure" (the glazed nose of the P came in 1939) |
| blenheim1 | closed | `design/planes/blenheim1.md`: the glazed nose of the pilot and navigator |
| bf109b | closed | `design/planes/bf109b.md` (Crew: pilot, enclosed framed canopy) |
| p36a | closed | `design/planes/p36a.md` (the canopy) |
| every other plane | closed | the 1939-45 monoplanes (Hurricanes, Spitfires, Bf 109E to G, Fw 190s, Bf 110, Ju 87, P-40s, F4F, P-38, Beaufighter, Typhoon, Mosquito, Tempest, P-47, F6F, P-51s, F4U; Japan's Ki-27b, A6M2, Ki-43, Ki-44, Ki-45, Ki-61, A6M5, Ki-84 and N1K2-J) and the F-22: each one's `design/planes/<id>.md` models its canopy or hood |

**Coming with later phases** (owner, 2026-12-19): an open cockpit also lets in more wind than a
closed canopy (S2.4, #410), and your own guns thump through the airframe in SIMULATION (S2.2,
#408). The cockpit table is what both will read.

## Open questions

**Answered** (the owner, 2026-12-19: the answers above, in The owner's rules):

1. Merlin: one family or two? **Two** (answer 1).
2. Jumo 213: its own family? **Yes** (answer 2).
3. The turbo engines? **Their own families,** the P-47 too (answer 3).
4. Variants at different rpm? **A pitch factor,** no extra recipes (answer 4).
5. Prop-only fits? **Each plane's prop sets its own beat** (answer 5).
6. Steps after an engine change? **Each step its own engine** (answer 6).
7. New synth features? **All three** (answer 7).
8. Twins? **Two engines, slightly apart** (answer 8).
9. The jet's throttle? **Its own idle share** (answer 9).
10. Recordings with no free licence? **Left out;** free licences only (answer 10).

**Answered** (the owner, 2026-12-19, from the recipes, #407):

11. **Prop fits that change nothing** (bf109b's HAMILTON PROPELLER, 2 blades for 2; p47d's
    PADDLE-BLADE PROP, 4 for 4)? **Left as they are:** the real blade count and gearing didn't
    change, so neither does the beat.
12. **fw190a3's step 1** (BMW 801D-2 at 1.42 ata): 2,450 rpm or 2,700? **2,700,** its take-off and
    emergency rating (the table above).
13. **p51b's step 4,** named the V-1650-3 (the RAF's +25 lb Mustang III), playing as the step
    before? **The name stays.**

**Open** (from the recipes, #407; for the owner's ear in the test build):

14. **The twin's beat:** `sound.twin_detune` 0.004 beats 1.2 times a second at full throttle on a
    300 Hz note. By ear on the board.
15. **Loudness:** the new recipes are about 5.6 dB quieter in RMS than `engine-default` (-17.7
    against -12.1 dBFS), as their energy is spread over more voices. Raise them all together, or
    leave the level to the mix (S2's in-flight playback)?
16. **Half-rate pulses:** the Sabre's and both Double Wasps' strongest pulse is half their firing
    (370 and 202.5 Hz), as the F4U-4 recording reads; the Allison turbo's main pitch is half its
    firing too. Meant so; by ear.
17. **The jet's figures:** its idle share 0.6 and its fan tones are not confirmed for the F119.

**Answered** (the owner, 2026-12-19, from Sound Mode, #407):

18. **The Do 23G's cockpit** (Each plane's cockpit, Sound Mode): taken as open, as its line's and
    a scale plan's, though no source says outright; and the game's simple model draws a glass
    block over the pilot's place that reads like a canopy. Open it stays, or closed to match the
    model? **Open, as researched.**

**Open** (from the high-cut, owner 2026-12-19; for the owner's ear):

19. **The jet's cut:** 10,000 Hz, lighter than the rule's 8,600 Hz, keeping more of its hiss (its
    top above 8 kHz 29 dB under the whole, the pistons' 32 to 34). Keep, or cut it as the rest?
    **Keep it lighter** (owner, 2026-12-20).
20. **The BMW 801's bark:** cut at 5,500 Hz, its bark still written to 9 kHz. Leave the cut to do
    it, or also write the bark darker in the recipe? And its 0.9 dB loss in loudness: leave it, or
    raise its gain to match the others? **Leave it to the cut, and leave the loudness**
    (owner, 2026-12-20).
21. **The cuts by ear:** each family's value is a start value (The high-cut); `sound.engine_highcut`
    moves them all at once (0.5 an octave duller, 2 an octave brighter), and each recipe's own
    line moves one.

**Open** (from the warm rework, owner 2026-12-20; for the owner's ear):

22. **Heard loudness:** each recipe's RMS is as before, but with its top gone it's heard quieter:
    about 1 to 3 dB at full throttle and cruise, 1.3 to 5.9 dB at idle (the turbos, the Hercules
    and the Sabre most; `engine-default` 4 to 6.5). Leave it (an engine is quieter at idle anyway),
    raise the darker ones' gains, or keep more of the bark at idle (its `swell`, 0.25 now)?
23. **How dark at idle:** the tones' filters follow the rpm at power 0.5 and the barks' at 0.35, so
    idle is darker than full throttle, though less so than the pitch (idle centres 56 to 133 Hz,
    were 71 to 258), and less round: the firing's low-pass is at twice its pitch at full throttle,
    2.3 times at cruise and 4.9 at idle. A little brighter at idle (lower powers), or darker
    (higher, up to 1: as round as at full throttle)?
24. **The whines:** quieter against the whole, so they don't stand out over the darker rest (The
    warm rework, the whines' table): the loud superchargers (Merlin, two-stage Merlin, Jumo 213,
    Sabre) 6.3 to 8.4 dB, the faint ones 3.5 to 6.0, the DB 60x's coupling 3.2, the turbos' sines
    6.5 to 8.5, the jet's fan 3.0 and its compressor 6.0; the BMW 801's fan about as before
    (+0.6 dB, a sine for a triangle). Loud enough, or bring any back up?
25. **The BMW 801's bark** is written darker now too (low-passed at 1,300 Hz, tracked), where open
    question 20's answer left its darkening to the high-cut: the warm rework's "darker noise in
    every engine" was taken to cover it. Its loudness is as before (as that answer asked).
26. **The Sabre's and the Cyclone's part-throttle readings:** "main pitch" was a keep. At full
    throttle every family's is as before, but at cruise and idle two families' readings moved (The
    warm rework, Identity):
    - **The Sabre:** its main pitch at cruise is 555 Hz (was 139) and at idle 123 Hz (was 61),
      now its 740 Hz note at every throttle, where its quarter-firing and crankshaft voices led at
      part throttle; its idle pulse reads 61.7 Hz, its crankshaft's (was 30.8, its
      quarter-firing's).
    - **The Cyclone:** its main pitch at cruise is 124 Hz, its firing (was 44, its prop's beat);
      at idle 23 Hz as before. Its idle pulse reads 27.5 Hz, its firing (was 55.0, twice that), and
      is now the weakest of all at idle (+18 dB, was +22).

    Each now reads at part throttle as it does at full. Keep the new readings, or bring back the
    old ones?

**Open** (from Japan's engines, 2026-12-22; for the owner's and the contributor's ears):

27. **The Ki-10 on the BMW VI's recipe** (answered by what came after): it was 2 to 3 dB louder at
    full throttle than Japan's other single-engined fighters, and at idle as loud as at full. The
    balance (#455) levelled every engine and its fall, and the BMW VI is on the model since build
    plan E's inline engines. The A2N3's HIKARI 1 is balanced on the Cyclone's recipe till its own
    comes.
28. **Shared sounds:** the Ki-45's Ha-102, and its HA-112-II and the A6M5's KINSEI 62, on the
    Sakae's two sounds. Close enough by ear, or a Mitsubishi family of their own?
29. **The Ki-44's THRUST STACKS** (engine step 1) sounds as the Ki-44 does as built: the Ha-109 has
    no stacks spec. Leave it, or add one, as the Sakae's has?
30. **The five by ear:** each family's values are set by numbers alone.

## Sources

1. Rolls-Royce Kestrel: https://en.wikipedia.org/wiki/Rolls-Royce_Kestrel (ratings from Lumsden).
2. Rolls-Royce Merlin: https://en.wikipedia.org/wiki/Rolls-Royce_Merlin
3. Packard V-1650 Merlin: https://en.wikipedia.org/wiki/Packard_V-1650_Merlin
4. J. C. Bennett, "Analysis of the free-space acoustic signature of a BBMF Rolls-Royce Merlin
   engine from 842 rpm to 2740 rpm", Proc. IMechE Part G (2021), doi:10.1177/09544100211033403
   (abstract).
5. Bristol Mercury: https://en.wikipedia.org/wiki/Bristol_Mercury
6. Bristol Hercules: https://en.wikipedia.org/wiki/Bristol_Hercules
7. Bristol Beaufighter: https://en.wikipedia.org/wiki/Bristol_Beaufighter (citing Moyes 1966,
   Bowyer 1994).
8. Napier Sabre: https://en.wikipedia.org/wiki/Napier_Sabre; the ratings in
   `design/planes/typhoon1b.md` and `tempest5.md`.
9. BMW VI: https://en.wikipedia.org/wiki/BMW_VI (ratings from Schneider 1944).
10. Junkers Jumo 210: https://en.wikipedia.org/wiki/Junkers_Jumo_210
11. Junkers Jumo 211: https://en.wikipedia.org/wiki/Junkers_Jumo_211; `design/planes/ju87d.md`.
12. Junkers Jumo 213: https://en.wikipedia.org/wiki/Junkers_Jumo_213; `design/planes/fw190d9.md`.
13. Daimler-Benz DB 601: https://en.wikipedia.org/wiki/Daimler-Benz_DB_601
14. Daimler-Benz DB 605: https://en.wikipedia.org/wiki/Daimler-Benz_DB_605
15. Daimler-Benz DB 600: https://en.wikipedia.org/wiki/Daimler-Benz_DB_600
16. Daimler-Benz DB 603: https://en.wikipedia.org/wiki/Daimler-Benz_DB_603
17. BMW 801: https://en.wikipedia.org/wiki/BMW_801; `design/planes/fw190a3.md`.
18. Allison V-1710: https://en.wikipedia.org/wiki/Allison_V-1710; `design/planes/p40b.md`.
19. Lockheed P-38 Lightning: https://en.wikipedia.org/wiki/Lockheed_P-38_Lightning (quoting Blake
    2020, p. 300, and Kaplan and Saunders 1991, p. 56).
20. Pratt & Whitney R-1340 Wasp: https://en.wikipedia.org/wiki/Pratt_%26_Whitney_R-1340_Wasp
21. MiGFlug, North American T-6 Texan: https://migflug.com/aircraft/t-6-texan/ (enthusiast site).
22. Pratt & Whitney R-1830 Twin Wasp:
    https://en.wikipedia.org/wiki/Pratt_%26_Whitney_R-1830_Twin_Wasp
23. Pratt & Whitney R-2800 Double Wasp:
    https://en.wikipedia.org/wiki/Pratt_%26_Whitney_R-2800_Double_Wasp; `design/planes/f6f3.md`,
    `f4u1d.md`, `p47d.md`.
24. SOFREP, the Corsair's nickname: https://sofrep.com/fightersweep/whistling-death-corsair-nickname/
25. Wright R-1820 Cyclone: https://en.wikipedia.org/wiki/Wright_R-1820_Cyclone_9
26. Pratt & Whitney F119: https://en.wikipedia.org/wiki/Pratt_%26_Whitney_F119

**Japan's engines** (read 2026-12-22). The manuals are the National Diet Library's digital copies,
`https://dl.ndl.go.jp/pid/<number>`, public domain:

- J1. Type 95 800 hp engine (Ha-9-II), manual, revised January 1938: 8815766.
- J2. Type 97 650 hp engine (Ha-1b), manual, May 1938: 8815763.
- J3. Kotobuki 2 Kai 1, 2 and 3, comparison table, 1938-40: 8815774 (p. 18, the crankshaft; the
  direct drive is read off the drawing).
- J4. Type 1 fighter (Ki-43-I), manual, January 1942: 8815753.
- J5. Type 2 1,150 hp engine (Ha-115), course book, September 1944: 8815759.
- J6. Type 99 900 hp engine (Ha-26, Models 1 and 2), manual, May 1941: 8815757.
- J7. Type 97 850 hp engine (Ha-5), manual, May 1938: 8815764.
- J8. Hikari 1 and 2, manual, February 1936: 8815758.
- J9. Kinsei 51, manual, December 1941: 8815770 (2,600 rpm take-off, 0.633, its firing order).
- J10. The captured Ki-84's manual, Middletown Air Technical Service Command, May 1946:
  http://www.wwiiaircraftperformance.org/japan/K-84_MATSC.pdf (pp. 14, 84-85, 126, 129).
- J11. Kotobuki: https://ja.wikipedia.org/wiki/寿_(エンジン)
- J12. Ki-10, airwar.ru (quoting a Soviet institute's trial): http://www.airwar.ru/enc/fww2/ki10.html
- J13. Sakae: https://ja.wikipedia.org/wiki/栄_(エンジン)
- J14. Type 2 single-seat fighter (Ki-44): https://ja.wikipedia.org/wiki/二式単座戦闘機
- J15. Zuisei: https://ja.wikipedia.org/wiki/瑞星_(エンジン)
- J16. Type 3 fighter (Ki-61): https://ja.wikipedia.org/wiki/三式戦闘機
- J17. US Technical Air Intelligence Center data sheet 154A, Tony 1, December 1944:
  http://www.wwiiaircraftperformance.org/japan/Ki-61-154A.pdf
- J18. Type 4 fighter (Ki-84): https://ja.wikipedia.org/wiki/四式戦闘機 (3.05 m; the Technical Air
  Intelligence Center's sheet says 10.16 ft, 3.10 m)
- J19. Hikari: https://ja.wikipedia.org/wiki/光_(エンジン)
- J20. Type 1 fighter (Ki-43): https://ja.wikipedia.org/wiki/一式戦闘機 (the II's prop, cut from 2.90 m
  to 2.80)
- J21. Kinsei: https://ja.wikipedia.org/wiki/金星_(エンジン)
- J22. Zero: https://ja.wikipedia.org/wiki/零式艦上戦闘機
- J23. Suisei (D4Y): https://ja.wikipedia.org/wiki/彗星_(航空機)
- J24. Homare: https://ja.wikipedia.org/wiki/誉_(エンジン)
- J25. The same, 154B, Tony 2, March 1945 (marked provisional):
  http://www.wwiiaircraftperformance.org/japan/Ki-61-154B.pdf
- J26. The Ki-96's third prototype, a photograph on Wikimedia Commons, looked at for its exhaust
  only: https://commons.wikimedia.org/wiki/File:Ki-96-2s.jpg

**The cockpits** (Each plane's cockpit, read 2026-12-19):

- C1. `design/planes/p12e.md`, and the model's comment in `core/fighter.cpp` ("the Panama
  headrest behind the open cockpit").
- C2. Boeing P-26 Peashooter: https://en.wikipedia.org/wiki/Boeing_P-26_Peashooter
- C3. Handley Page Heyford: https://en.wikipedia.org/wiki/Handley_Page_Heyford
- C4. Keystone B-6A Panther, History of War:
  https://www.historyofwar.org/articles/weapons_keystone_B-6A_Panther.html (from a search summary)
- C5. MiGFlug, Keystone B-3A to B-6A: https://migflug.com/aircraft/keystone-b-4/ (enthusiast site,
  from a search summary)
- C6. Dornier Do 23, History of War: https://www.historyofwar.org/articles/weapons_dornier_do23.html
- C7. Outerzone, Dornier Do 23 plan (a model plan, Model Airplane News, August 1978):
  https://outerzone.co.uk/plan_details.asp?ID=13820 (a hobby source)
- C8. Dornier Do 11: https://en.wikipedia.org/wiki/Dornier_Do_11 (its guns "in each of open nose,
  dorsal and ventral positions"). The English and German Wikipedia Do 23 pages
  (https://en.wikipedia.org/wiki/Dornier_Do_23, https://de.wikipedia.org/wiki/Dornier_Do_23) say
  nothing of its cockpit.
- C9. Martin B-10: https://en.wikipedia.org/wiki/Martin_B-10
- C10. Heinkel He 111: https://en.wikipedia.org/wiki/Heinkel_He_111
- C11. War History, Early Heinkel He 111 bombers:
  https://warhistory.org/2016/06/22/early-heinkel-he-111-bombers/

## Recordings

All in `../WingsOfFreedom-references/sound/<family>/` (beside the repo): the original as
downloaded, `source.txt` (its page, file URL, licence, author, date, description and what's in
it), and a folder of its own with the converted WAV (`ffmpeg -i ORIGINAL -vn -ac 1 -ar 48000
-sample_fmt s16`), its `--ref-sheet` picture and `numbers.txt`. Each picture's window and mark
are in its numbers line.

- R1. Hawker Hurricane and Supermarine Spitfire start-up and fly-by at Paine Field USA Aug 2010,
  John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:Hawker_Hurricane_and_Supermarine_Spitfire_start-up_and_fly-by_at_Paine_Field_USA_Aug_2010_with_sound.ogv
- R2. Spitfire fly past at RAF Halton, LouiseBrown1981, CC BY-SA 3.0:
  https://commons.wikimedia.org/wiki/File:Spitfire_fly_past_at_RAF_Halton.ogg
- R3. 3 P-51 Mustangs start-up and make a fly-by at Paine Field USA June 2010, John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:3_P-51_Mustangs_start-up_and_make_a_fly-by_at_Paine_Field_USA_June_2010_with_sound.ogv
- R4. RR Merlin 66-266, Peter Ellis, CC BY-SA 3.0:
  https://commons.wikimedia.org/wiki/File:RR_Merlin_66-266.ogg
- R5. Messerschmitt BF 109 E-3 (Emil) and Focke Wulf 190 A-5 make a fly-by at Paine Field USA
  Aug 2011, John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:Messerschmitt_BF_109_E-3_(Emil)_and_Focke_Wulf_190_A-5_make_a_fly-by_at_Paine_Field_USA_Aug_2011_with_sound.ogv
- R6. Republic Aviation - P-47D Thunderbolt and Messerachmitt ME 109 start-up and make a fly-by at
  Paine Field USA 2009, John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:Republic_Aviation_-_P-47D_Thunderbolt_and_Messerachmitt_ME_109_start-up_and_make_a_fly-by_at_Paine_Field_USA_2009_with_sound.ogv
- R7. Supermarine Spitfire and Curtiss P-40C Tomahawk start-up and fly-by at Paine Field USA May
  2010, John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:Supermarine_Spitfire_and_Curtiss_P-40C_Tomahawk_start-up_and_fly-by_at_Paine_Field_USA_May_2010_with_sound.ogv
- R8. Hahnweide Vintage Air Show 2011 - Flying Bulls B-25 And P-38, LEJ.approach/dvldi, CC BY 3.0:
  https://commons.wikimedia.org/wiki/File:Hahnweide_Vintage_Air_Show_2011_-_Flying_Bulls_B-25_And_P-38.ogv
- R9. Mitsubishi A6M Zero replica N7757 in flight (a Harvard Mk IV), Cody Logan, CC BY-SA 4.0:
  https://commons.wikimedia.org/wiki/File:Mitsubishi_A6M_Zero_replica_N7757_in_flight.webm
- R10. Chance Vought F4U Corsair at Hahnweide Air Show 2013, LEJ.approach/dvldi, CC BY 3.0:
  https://commons.wikimedia.org/wiki/File:Chance_Vought_F4U_Corsair_at_Hahnweide_Air_Show_2013.ogv
- R11. Grumman F7F-3 Tigercat and Grumman F8F-2A Bearcat take off and make a fly-by at Paine Field
  USA May 2012, John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:Grumman_F7F-3_Tigercat_and_Grumman_F8F-2A_Bearcat_take_off_and_make_a_fly-by_at_Paine_Field_USA_May_2012_with_sound.ogv
- R12. B-17 Flying Fortress and B-25 Bomber start-up and take off at Paine Field USA Aug 2011,
  John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:B-17_Flying_Fortress_and_B-25_Bomber_start-up_and_take_off_at_Paine_Field_USA_Aug_2011_with_sound.ogv
- R13. Russian Polikarpov I-16 start-up and fly-by at Paine Field USA Sept 2011, John Veit, CC0:
  https://commons.wikimedia.org/wiki/File:Russian_Polikarpov_I-16_start-up_and_fly-by_at_Paine_Field_USA_Sept_2011_with_sound_-_includes_mock_attack_on_bi-wing.ogv
- R14. Hahnweide Vintage Air Show 2011 - Messerschmitt Bf-109, LEJ.approach/dvldi, CC BY 3.0:
  https://commons.wikimedia.org/wiki/File:Hahnweide_Vintage_Air_Show_2011_-_Messerschmitt_Bf-109.ogv
- R15. F-22 Raptor Aerial Demonstration Team performs at the Avalon Australia International Air
  Show 2025 - Reel 1 (993018), U.S. Air Force (Staff Sgt. Michael Bowman), public domain:
  https://commons.wikimedia.org/wiki/File:F-22_Raptor_Aerial_Demonstration_Team_performs_at_the_Avalon_Australia_International_Air_Show_2025-_Reel_1_(993018).webm
