# Engine sounds: the families (#407, for S2 #211)

Research for the engine recipes: which real engine every plane and engine fit uses, how the
engines group into sound families, the facts each family's recipe is built from, and real
recordings pictured as references. **No recipes yet:** they come after the owner has read this
and answered the questions at the end.

## The owner's rules (2026-12-19)

- **Every sound matches the real one, in 8-bit fashion:** the synth's chip waveforms and noise,
  with full detail (filters, smooth fades). Not strict NES limits, and no bit-crush.
- **One recipe per real engine family,** about 16 (the owner's examples: Kestrel, Mercury, Merlin,
  Griffon, Sabre, DB 60x, Jumo, BMW 801, BMW VI, Allison V-1710, Wasp, Twin Wasp, Double Wasp,
  Cyclone, Hercules, and a jet for the F-22). Planes that share an engine sound alike, and an
  engine fit that changes the engine changes the sound. This replaces `design/sound.md`'s
  `engine-<plane id>` rule.
- **A recipe is written at full throttle,** at the family's real rated rpm: the game maps the
  throttle to 500-3000 on the rev counter and plays the recipe at rpm/3000
  (`throttle_pitch`, `kRecipeRpm` in `core/sound_space.hpp`). So a Merlin recipe's firing note is
  written at 300 Hz (3,000 rpm) and a Sabre's at 740 Hz (3,700 rpm), and each plays at a sixth of
  that at idle.
- **Real recordings are references only,** kept outside the repo in
  `C:\Users\anode admin\Documents\WingsOfFreedom-references\sound\<family>\`: never shipped,
  sampled or committed. They're pictured like our sheet (`--ref-sheet`, `design/sound.md`), and
  the owner judges by ear.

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

Fifteen families come straight from the owner's list (the Griffon is dropped: no plane or fit
uses one). Three more are possible splits, each an open question (Splits and merges): so 15 to
18, which fits "about 16" either way.

| # | Family | Layout | Rated rpm | Firing | Prop blade-pass | Planes as built | Recordings |
|---|---|---|---|---|---|---|---|
| 1 | Kestrel | 60° V12, 21.25 L, geared 0.553 | 2,700-3,000 | 270-300 Hz | 50 Hz (2-blade) | fury1, heyford | none |
| 2 | Merlin (single-stage) | 60° V12, 27 L, geared 0.477 / 0.42 | 3,000 | 300 Hz | 72 Hz (3-blade) | hurricane1, spitfire1, hurricane2c, spitfire5b, mosquito6 | 2 |
| 3 | Merlin two-stage *(split?)* | as 2, two-stage supercharger | 3,000 | 300 Hz | 84-96 Hz (4-blade) | spitfire9, p51b, p51d | 2 |
| 4 | Mercury | 9-cyl radial, 24.9 L, geared 0.5 | 2,750 | 206 Hz | 46 Hz (2-blade), 69 (3) | gauntlet2, gladiator1, blenheim1 | none |
| 5 | Hercules | 14-cyl sleeve-valve radial, 38.7 L, geared 0.44 | 2,800 | 327 Hz | 62 Hz (3-blade) | beaufighter1 | none |
| 6 | Sabre | H-24 sleeve valve, 36.7 L, geared 0.274 | 3,700-4,000 | 740-800 Hz | 51 Hz (3-blade), 68 (4) | typhoon1b, tempest5 | none |
| 7 | BMW VI | 60° V12, 46.9 L, direct drive | 1,700 | 170 Hz | 57 Hz (2-blade) | he51b, ar65, do23g | none |
| 8 | Jumo (210, 211) | inverted V12, 19.7 / 35 L | 2,600-2,700 | 260-270 Hz | 58 Hz (2-blade), 77 (3) | bf109b, ju87d | none |
| 9 | Jumo 213 *(split?)* | inverted V12, 35 L | 3,250 | 325 Hz | not found | fw190d9 | none |
| 10 | DB 60x | inverted 60° V12, 33.9-44.5 L | 2,400-2,800 | 240-280 Hz | 77-83 Hz (3-blade) | bf109e3, bf109f4, bf109g6, bf110c, he111b | 2 |
| 11 | BMW 801 | 14-cyl radial, 41.8 L, cooling fan | 2,700 | 315 Hz | 73 Hz (3-blade); fan 929 Hz | fw190a3, fw190a8, fw190f8 | 1 |
| 12 | Allison V-1710 | 60° V12, 28 L, geared 0.5 | 3,000 | 300 Hz | 75 Hz (3-blade) | p40b, p40e | 1 |
| 13 | V-1710 turbo *(split?)* | as 12, exhaust through turbos | 3,000 | 300 Hz | 75 Hz (3-blade) | p38f | 1 |
| 14 | Wasp (R-1340) | 9-cyl radial, 22 L, direct drive | 2,250 | 169 Hz | 75 Hz (2-blade) | p12e, p26a | 1 |
| 15 | Twin Wasp (R-1830) | 14-cyl radial, 30 L, geared 0.5625 | 2,700 | 315 Hz | 76 Hz (3-blade) | p36a, f4f4 | none |
| 16 | Double Wasp (R-2800) | 18-cyl radial, 45.9 L, geared 0.5 | 2,700-2,800 | 405-420 Hz | 68 Hz (3-blade), 90 (4) | f6f3, f4u1d, p47d | 3 |
| 17 | Cyclone (R-1820) | 9-cyl radial, 29.9 L | about 2,200 | about 165 Hz | not found | b10b, b6a | 2 |
| 18 | Jet (F119) | twin-spool afterburning turbofan | - | none (broadband) | - | f22 | 1 (music over it) |

## Every plane and engine fit

From `src/core/planes.cpp`, `design/planes/*.md` and the ENGINE rows of `design/ladders/*.md`
(armour rows left out). A step names the fit the plane has at that engine level. "Same engine" is
a boost, fuel or injection fit on the engine already fitted: same family, same sound under the
owner's rule.

| Plane | As built | Engine fits (step: fit, engine, family) |
|---|---|---|
| p12e | R-1340-17 Wasp | 1: R-1340-19, Wasp |
| p26a | R-1340-27 Wasp | 1: R-1340-33, Wasp |
| p36a | R-1830-13 Twin Wasp | 1: V-1710-11 TURBO, **V-1710 turbo** (or Allison); 2: R-1830-17, Twin Wasp; 3: R-1820-95 CYCLONE, **Cyclone** |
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
| p38f | 2 x V-1710-49/53 (turbo) | 1: 2 x V-1710-89/91; 2: CHIN INTERCOOLERS, same; 3: 2 x V-1710-75/77 (all V-1710 turbo) |
| beaufighter1 | 2 x Hercules XI | 1: 2 x HERCULES VI, Hercules |
| hurricane2c | Merlin XX | 1: +14 LB, same |
| spitfire5b | Merlin 45 | 1: +16 LB, same; 2: MERLIN 50M, Merlin single-stage |
| bf109g6 | DB 605A-1 | 1: GM-1, same; 2: DB 605AM; 3: DB 605AS; 4: DB 605DB; 5: DB 605DC 1.98 ATA (all DB 60x) |
| fw190a8 | BMW 801D-2 | 1: GM-1, same; 2: BMW 801 TS, BMW 801 |
| fw190f8 | BMW 801D-2 | 1: BMW 801 TS, BMW 801 |
| fw190d9 | Jumo 213A | 1: BOOST KIT, same; 2: MW 50, same |
| typhoon1b | Sabre IIA | 1: +9 LB, same; 2: SABRE IV; 3: SABRE IIB (all Sabre) |
| tempest5 | Sabre IIA | 1: SABRE IV (4,000 rpm); 2: SABRE IIB (3,850 rpm) (both Sabre) |
| spitfire9 | Merlin 61 | 1: MERLIN 66; 2: MERLIN 70; 3: 66 AT +25 LB (all Merlin two-stage) |
| mosquito6 | 2 x Merlin 25 | 1: 2 x MERLIN 72, **Merlin two-stage**; 2: +25 LB (the Merlin 25's rating: see question 6) |
| p47d | R-2800-63 (turbo) | 1: PADDLE-BLADE PROP, Double Wasp (prop only); 2: 70 IN HG, same; 3: R-2800-57 CH-5 TURBO, Double Wasp |
| f6f3 | R-2800-10 | 1: R-2800-10W, same; 2: R-2800-18W (4-blade prop), Double Wasp |
| p51b | V-1650-3 | 1: V-1650-7; 2: 75 IN, same; 3: MERLIN 100; 4: +25 LB, same (all Merlin two-stage) |
| f4u1d | R-2800-8W | 1: R-2800-18W (4-blade, 2,800 rpm), Double Wasp |
| p51d | V-1650-7 | 1: 75 IN, same; 2: +25 LB, same |

**Fits that change the family** (in bold above): p36a's V-1710-11 TURBO and R-1820-95 CYCLONE,
bf109b's KESTREL VI, fw190a3's DB 603A, p40e's V-1650-1 MERLIN (and back to the Allison from
step 2), f4f4's R-1820-56 CYCLONE and mosquito6's MERLIN 72 (if Merlin two-stage is its own
family).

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

**Possible splits** (questions 1-3):

- **Merlin two-stage** (spitfire9, p51b, p51d, mosquito6's MERLIN 72): the same firing note as
  the single-stage Merlin (both 3,000 rpm), but a second supercharger stage and intercooler (more
  whine), individual exhaust stubs where the early Spitfires and Hurricanes had paired ones
  (pprune, single source), and 4-blade props against 3 (84-96 Hz blade-pass against 72).
  Kept as one Merlin, the difference could still be a fit-level detail if S2 gets one.
- **Jumo 213** (fw190d9): rated 3,250 rpm against the 211's 2,600, so its firing note is 25% higher
  (325 Hz against 260). With one Jumo recipe, a D-9 would sound like a Stuka's engine; the other
  way out is a per-engine pitch factor (question 4).
- **V-1710 turbo** (p38f, and p36a's V-1710-11 TURBO step): the P-38's exhaust went through its
  turbo-superchargers, and period accounts call it unusually quiet (the V-1710 turbo section). Same
  firing note as the P-40's, much softer bark, plus the turbo's whine.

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

### 3. Merlin two-stage *(split?)*

- **Planes:** spitfire9 (Merlin 61), p51b (V-1650-3), p51d (V-1650-7); fits spitfire9 1-3 (66, 70),
  p51b 1 and 3 (V-1650-7, Merlin 100), mosquito6 1 (Merlin 72).
- **Facts** [2][3]: as the Merlin, 3,000 rpm; two-stage two-speed supercharger with intercooler
  (the V-1650-3's step-up gears 6.391 and 8.095). Reduction 0.42 (Merlin 61), 0.477 (66),
  0.479 (V-1650-7, *not confirmed*). Individual exhaust stubs, six a side.
- **Firing:** 300 Hz. **Blade-pass:** Spitfire IX's 4-blade at 0.42: 84 Hz; P-51's 4-blade at
  0.479: 96 Hz.
- **Period description:** none found in a citable source (the P-51's "distinctive sound" pages
  found are unsourced).
- **Recipe plan:** as the Merlin, with the supercharger's whine louder and a 4-blade prop at
  84-96 Hz. As one Merlin family, these would differ only if fits or planes could change the
  prop voice (question 5).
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
  (no valve gear); a twin's two engines slightly apart in pitch, so they beat (question 8).
- **Recordings:** none found (no Hercules runs in a free-licence recording found).

### 6. Sabre

- **Planes:** typhoon1b, tempest5 (Sabre IIA); fits typhoon1b 2-3 (IV, IIB), tempest5 1-2 (IV,
  IIB).
- **Facts** [8]: H-24 (two flat-12s, two crankshafts), sleeve valves, 5.0 x 4.75 in, 36.7 L.
  Reduction 0.274. II/IIA 3,700 rpm (+9 lb), IIB 3,850 (+11 lb), IV 4,000. Two-speed single-stage
  supercharger. The Typhoon IB as flown here: a 3-blade de Havilland prop (4-blade from early
  1944, `design/planes/typhoon1b.md`); the Tempest V: 4-blade.
- **Firing:** 3,700 rpm 740 Hz, 3,850 770 Hz, 4,000 800 Hz: two and a half times a Merlin's.
  **Blade-pass** at 3,700: 3-blade 51 Hz, 4-blade 68 Hz.
- **Period description:** none found in a citable source; forum posters call it like "sewing
  machines" or "a two-stroke lawn mower" (not period, not used). No Sabre runs today.
- **Recipe plan:** a high, buzzy firing note at 740 Hz (a saw or narrow square); its bank and
  crank sub-orders below (a voice at a quarter, 185 Hz, carries the weight); little valve noise;
  a strong prop thrum at 68 Hz under it. The most different engine in the game.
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

### 9. Jumo 213 *(split?)*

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
- **Recipe plan:** firing at 240-280 Hz (question 4 decides which), narrow duty for the stubs; a
  half-rate bank voice; the fluid coupling's whine as a sine that rises more than the rest with
  rpm (it can't yet: question 7); 3-blade thrum at 77-83 Hz.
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

- **Planes:** fw190a3, fw190a8, fw190f8 (801D-2); fits fw190a3 1 (1.42 ata: same), fw190a8 1-2
  (GM-1, 801 TS), fw190f8 1 (801 TS).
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
  reduction 2:1; single-stage single-speed supercharger; long exhaust stacks. 3-blade Curtiss
  Electric prop.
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

### 13. V-1710 turbo *(split?)*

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
  the turbo's whine as a high sine; a twin's beat (question 8).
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
  the blade-pass for the prop tips; light supercharger.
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

- **Planes:** f6f3 (-10), f4u1d (-8W), p47d (-63, turbo); fits f6f3 1-2 (-10W, -18W with a 4-blade
  prop), f4u1d 1 (-18W, 4-blade, 2,800 rpm), p47d 1 (paddle-blade prop: prop only), 2 (70 in Hg:
  same), 3 (-57 with the CH-5 turbo).
- **Facts** [23]: 18-cylinder two-row radial, 5.75 x 6 in, 45.9 L. -10 and -63 2,700 rpm; -18W
  2,800. Reduction 0.5 *(not confirmed)*. The -8 and -10 two-stage two-speed; the P-47's turbo.
  F6F and F4U-1D 3-blade, P-47D 4-blade.
- **Firing:** 2,700 rpm 405 Hz; 2,800 420 Hz. **Blade-pass:** 3-blade 68 Hz; 4-blade 90 Hz (93 at
  2,800).
- **Period description:** the Corsair's "Whistling Death" is put down to air through its wing-root
  intakes in a dive [24] (the nickname's origin is disputed); a dive sound, not the engine's.
- **Recipe plan:** a deep, powerful firing note at 405 Hz with a strong low half-rate voice; big
  prop thrum; the P-47's turbo muffles it (question 3).
- **Recordings** (`...\sound\double-wasp\`):
  - `p47d-bf109e3-paine-2009` (a copy of the DB 60x folder's CC0 video [R6]): the Flying Heritage
    Collection's P-47D "Tallahassee Lassie" ground-runs at 14-30 s (contact sheet), the 109 maybe
    running too. Window 14-30 s. **Pulse none;** in 2 s windows it wanders from 84 to 140 Hz at up
    to +20 dB (about 560-930 rpm, idling). Main pitch 121 Hz; a broad hump at 50-200 Hz. Nothing
    above about 7 kHz (encoding).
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

### 17. Cyclone (R-1820)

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

### 18. Jet (F119)

- **Planes:** f22 (2 x F119-PW-100).
- **Facts** [26]: twin-spool afterburning turbofan, the spools counter-rotating; 3-stage fan,
  6-stage compressor, 1 + 1 turbine stages; bypass ratio 0.30; 26,000 lbf dry, over 35,000 with
  afterburner; 2D thrust-vectoring nozzle. Spool speeds and fan blade counts not found.
- **No firing note:** a jet's sound is broadband roar from the exhaust, with tones from the fan.
- **Recipe plan:** noise in layers (a low rumble under 200 Hz, a roar band around 1 kHz, a high
  hiss), a fan whine as a sine (its pitch by ear, as it's not known), and afterburner crackle as
  slow-changing noise. How the throttle should move a jet (question 9).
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

## What the synth needs (for S2)

The recipe format (`design/sound.md`, Recipe format) has square, triangle, saw, sine and noise
voices, filters, envelopes and slides. For these engines:

- **It can do:** the firing note and its orders (squares and saws at fixed ratios, which all
  follow the rpm together), the prop thrum, whines, and a bark of noise whose change rate is tied
  to the firing rate.
- **It can't yet:**
  - **swell a noise voice at the firing rate** (amplitude modulation: noise in pulses), the
    closest match to an exhaust's bark;
  - **move one voice's pitch differently from the rest with rpm** (a turbo's or fluid coupling's
    whine, which doesn't follow the crank one to one);
  - **randomise each pulse a little** (the Merlin's uneven after-firing [4]).

  Whether S2 adds any of these is question 7.

## Open questions

1. **Merlin: one family or two?** The two-stage Merlins (Spitfire IX, P-51B/D, the Mosquito's
   MERLIN 72) have the same firing note as the single-stage ones but more supercharger whine,
   individual stubs and 4-blade props. The owner listed one Merlin.
2. **Jumo 213: its own family, or in the Jumo?** It's rated 3,250 rpm against the 211's 2,600, so
   its note is 25% higher. In the Jumo family, the Fw 190 D-9 sounds like the Ju 87's engine
   unless question 4's pitch factor comes in.
3. **The turbo-supercharged engines:** the P-38's (and p36a's V-1710-11 TURBO step) were famously
   quiet. Their own family, or the Allison's? And the P-47's R-2800 is turbo-supercharged too:
   the same treatment, or left in the Double Wasp?
4. **Variants within a family at different rpm:** the DB 601A (2,400) and DB 605 (2,800), the
   Kestrel IIS (2,750) and XVI (3,000), the Sabre IIA (3,700) and IV (4,000). With one recipe each
   sounds the same. Should a fit's engine carry its own rated rpm, so the family's recipe plays a
   little higher or lower (a pitch factor; no new recipes)?
5. **Prop-only fits** (bf109b HAMILTON PROPELLER, gauntlet2 FAIREY 3-BLADE PROP, p47d PADDLE-BLADE
   PROP, and the gladiator1 Mk II's 3-blade prop) change the blade-pass (2 to 3 blades is +50%).
   Should they change the sound (a prop voice per plane or fit), or not, as they don't change the
   engine?
6. **Fit steps after an engine change:** mosquito6's step 2, +25 LB, is the Merlin 25's rating,
   but step 1 already fitted the MERLIN 72; p40e goes to a Merlin at step 1 and back to an Allison
   at step 2. Which engine sounds at each step: the step's own (as the table above reads it), or
   the last engine fitted?
7. **New synth features for S2:** noise swelling at the firing rate (the exhaust bark), a voice
   whose pitch moves apart from the others with rpm (turbo and fluid-coupling whines), and a
   little randomness from pulse to pulse. Any, all, or none (the recipes make do)?
8. **Twins and bombers** (heyford, blenheim1, bf110c, beaufighter1, p38f, mosquito6, b10b, b6a,
   he111b, do23g, f22): one voice per plane, or two engines slightly apart so they beat as real
   twins do?
9. **The jet's throttle:** a jet idles at a large share of its top spool speed, so the game's
   500-3000 mapping (a sixth of the pitch at idle) would make its idle far too low. Keep the
   mapping, or give the jet its own idle share?
10. **Recordings with no free licence:** Commons has a Bf 109 G-10 and other Messerschmitt clips by
   Kogo under the GFDL only, and the Imperial War Museum's Sabre recordings have none. Leave them
   out (as done), or may the owner listen to such references privately?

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

## Recordings

All in `C:\Users\anode admin\Documents\WingsOfFreedom-references\sound\<family>\`: the original as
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
