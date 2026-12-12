# Heinkel He 51B-1 (`he51b`)

Researched by `wof-plane`, dispatch 1, 2026-12-08, for #184: the redo of one of the game's original
German fighters (step 2 of the German line, between the Ar 65E and the Bf 109B; the first raids'
German escort). Dispatch 1 researched the real aircraft and drew the reference; the owner approved
it on 2026-12-08 (below) and dispatch 2 built the model. **(est.)** marks an estimate. Bracketed letters are the sources at the
end.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/he51b/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 15` (so dispatch 2
uses `--views-scale 20 --views-half 15`). `reference-old.png` lays today's model over it;
`trace-check.png` lays the two traced sources over it.

## Owner's decisions (2026-12-08)

The reference approved as drawn, everything as recommended: the upper wing flat, the game's red
spinner, the gun offsets at the troughs (**±0.40 u**), the stall **59 mph** (est., its 95 km/h
landing speed), the year kept at 1935, every other stat as the game has it, `size` 1.0. The wing
thickness left to the sprite sheets. **Paint picked** from the pictures (owner, 2026-12-08): (c2) plain RLM 02, not the light grey.

- **National insignia and its real spinner** (owner, 2026-12-09, #294): where the decision above
  or the model as built, below, says the game's red spinner or no national insignia, that's
  superseded. The plain look wears its nation's real insignia at their real size and places, and
  its spinner is its real colour (National insignia and spinner (#294), below;
  `design/insignia.md`).

### The model as built (dispatch 2)

- **Size:** 27.8 u across (the lower wing 21.7), 21.2 u long, 8.6 u from the tyres to the fin top
  (old 28.0, 25.0, 22.2 and 7.8). `check.png` beside the reference lays the model on it: the
  outlines agree in all three views.
- **Wing thickness:** 0.8 u for the upper wing and 0.7 u for the lower, on the real wings'
  mid-surfaces (the real ones are about 0.6 and 0.35). Baked both ways, the real ones read at full
  size but thin out at the smaller size steps, so the slabs follow the UK biplanes' (the Fury's
  0.8, the Gauntlet's 0.7 lower).
- **Hits** follow the blocks: the wings reach 13.88 u a side (old 14.0), the upper chord from y 1.53
  to 6.26 and the lower from 2.15 to 4.60 (old 0.2 to 4.4 and -1.0 to 3.0); the body runs from the
  rudder (y -10.7) to the spinner (10.5). `size` (1.0) is unchanged and still fits; the guns are at
  ±0.40.
- **Changes from the plan,** so the sprite reads (no figure changes): the rudder splits at y -10.0
  (planned -9.6), as a shorter piece drops out of the sprite at some headings; the spats are one
  box with a short taper at each end and a tyre under it.
- **Paint:** RLM 02 all over (the owner's pick, look (c2)), the struts, legs, radiator and exhaust
  stubs dark; the game's red spinner; no national insignia. The other looks pictured are recorded in
  `design/paint_jobs.md`.

## The variant

- **The He 51B-1**, the main production He 51: a single-seat biplane fighter with a BMW VI 7.3Z
  V-12, two synchronised MG 17s and fixed, spatted gear; a structurally strengthened A-1 [A][B].
- **Production:** 12 B-0s early in 1936, then about 450 B-1s by Heinkel, AGO, Erla and Fieseler [B];
  the A-1 (150 built) went to JG 132 "Richthofen" from April 1935 [B][C].
- **The B-1 could carry a 170 l drop tank** under the fuselage [B]; the airpages drawing shows it.
  The game's B-1 is as built without it (the tank is its FUEL 1 fit, `design/ladders/he51b.md`).
- **Not the B-2** (the floatplane: 9.1 m long, 3.9 m high [D]) and not the C-1/C-2 (ground attack,
  bomb racks).

## Specs and sources

| Figure | Value | Sources | Notes |
|---|---|---|---|
| Span | 11.00 m (36 ft 1 in), upper wing | [A][C][D] | the lower wing 8.60 m [C] |
| Length | 8.40 m (27 ft 6.75 in) | [A][B][C][D] | |
| Height | 3.20 m | [A][C] | 3.30 m [D]; 10 ft 6 in [B]: on the ground, tail down |
| Wing area | 27.2 m² (293 sq ft), both wings | [A][C][D] | |
| Weights | empty 1,460-1,474 kg, loaded 1,900 kg | [A][C][D] | 3,219 / 4,178 lb in [B] |
| Engine | BMW VI 7.3Z, V-12, liquid cooled, 750 PS for take-off | [A][B][C][D] | the same engine as the Ar 65 |
| Propeller | two-blade | [A] | [A] says variable pitch; the drawings show a two-blade propeller |
| Top speed | **330 km/h (205 mph) at sea level**; 310 km/h (193 mph) at 4,000 m; 285 km/h at 6,000 m | [A][B][C] | [D] gives 310 km/h at 4,000 m as its maximum |
| Climb | **1,000 m in 1 min 24 s** (2,340 ft/min); 2,000 m in 3.1 min, 4,000 m in 7.8 min, 6,000 m in 16.5 min | [A][C][D] | |
| Ceiling | 7,700 m (25,260 ft) | [A][B][C][D] | |
| Cruise | 280 km/h (174 mph) | [A][B] | 258 km/h at 4,000 m in [D] |
| Range | 570 km (354 mi) | [A][B][D] | |
| Endurance | none published | | 570 km at 280 km/h is 2.0 h |
| Landing speed | **95 km/h (59 mph)** | [C] | given for the C, the same wing and weight; no stall speed published |
| Guns | 2 × 7.92 mm MG 17 over the engine, synchronised, **500 rounds each** | [A][B][C] | |
| Rate of fire | MG 17 about 1,000-1,200 rounds/min | | no He 51 figure; the game's 1,000 (est.) for synchronised guns |
| Gun places | two troughs on the cowl top at about x ±0.40 u (traced, top view) | [E] | |
| Bombs | none on the B-1 | [A][B] | the C-1's racks (6 × 10 kg, or 4 × 50 kg) are its upgrades |
| Flaps | none | [E] | |
| Crew | pilot | | open cockpit |

## What differs from the game

The game's row in `src/core/planes.cpp` against the research. **No stat is changed here:** each one
is the owner's to decide.

| Field | Game today | Researched | Sources | Recommended |
|---|---|---|---|---|
| `year` | 1935 | the B-1 entered service in 1936; the A-1 in April 1935 | [B][C] | keep 1935: the type's year, and the signed-off ladder's step 0 is 1935. (1936 if the year should be the B-1's own.) |
| `top_mph` | 205 | 205 mph at sea level | [A][B][C] | keep 205 |
| `climb_fpm` | 2,340 | 1,000 m in 1 min 24 s = 2,343 ft/min | [A][C][D] | keep 2,340 |
| `stall_mph` | 62 (est.) | landing speed 95 km/h (59 mph) [C]; from the wing loading (1,900 kg on 27.2 m², a biplane's CLmax 1.35-1.5) 61-64 mph (est.) | [C] | **59 (est.)**, the published landing speed, or keep 62. The P-26A's stall is its landing speed less 4% (82.5 to 79); that rule gives 57 |
| `turn_s` | 13 (est.) | none found | | keep 13 (est.) |
| `endurance_h` | 2.0 (est.) | 570 km at the 280 km/h cruise = 2.0 h | [A][B] | keep 2.0 |
| guns | 2 × Rifle, 1,000 rpm, 500 rounds, side ±1.0 u | 2 × MG 17, 500 rounds each, troughs at about ±0.40 u | [A][B][C][E] | keep the guns; the side offsets are dispatch 2's question (below) |
| `bomb_lb`, `bombs` | 0, 0 | none on the B-1 | [A][B] | keep |
| `ceiling_ft` | 25,300 | 7,700 m (25,262 ft) | [A][B][C][D] | keep 25,300 |
| `size` | 1.0 | span 11.0 m | | keep 1.0 (dispatch 2 suggests any change) |

Only the stall has a published figure that differs from the game's estimate.

### For dispatch 2 (not stats, noted now)

- **Gun offsets (`side_u`):** today ±1.0 u; the real troughs are at about **±0.40 u**. Recommended
  for dispatch 2: ±0.40.
- **Size:** the new model is 27.8 u across (today 28.0), so `size` 1.0 still fits.

## Size: the old model against the reference

| | Old model | Reference (real, at 1.3 ft per u) |
|---|---|---|
| Span (upper wing) | 28.0 u | **27.8 u** (11.0 m) |
| Span (lower wing) | 25.0 u | **21.7 u** (8.60 m) |
| Length | 22.2 u | **21.2 u** (8.40 m) |
| Height, level, wheels to the top | 7.8 u (wheels to the upper wing) | **8.6 u** (spats -4.33 to the fin top 4.29) |

What moves, keeping today's origin (y 0 at the old model's mid-length, z 0.2 on the spinner axis):

- **Both wings move forward** (the upper chord from y 0.2..4.4 to 1.53..6.26, the lower from
  -1.0..3.0 to 2.15..4.60), with the real stagger (the upper wing 1.6 u ahead of the lower).
- **The lower wing is much shorter and narrower** than today's (21.7 u span, 2.45 u chord, against
  25.0 and 4.0): on the real He 51 the lower wing is clearly the smaller one.
- **The tail:** the tailplane moves forward to y -5.65..-9.25 (from -8.4..-10.6) and up to z 1.1-1.3
  (from 0.1-0.4); the fin and the big rounded rudder stand taller (4.29, from 3.0).
- **The gear:** big teardrop spats on V legs at x ±2.9 (today plain legs and wheels at ±2.2).
- **The ventral radiator** under the nose and the six exhaust stubs a side are planned.

## The reference drawing

`../WingsOfFreedom-references/he51b/` (local, never committed): `reference-src.txt` (the source,
with mirror shorthand), `reference.txt`, `reference.png`, `views-old.png`, `reference-old.png`,
`trace-airpages.png`, `trace-1933.png`, `trace-check.png`, `sources.txt` and `sources/`.

- **Traced from** the airpages He 51B-1 three-view [E]. Its side view is drawn tail down on the
  wheels, so it is turned level by **14°**, the angle of its engine axis (the spinner and the row of
  exhaust stubs). The 1933 He 51A three-view [F], drawn level, agrees with the levelled side view
  (`trace-check.png`: magenta [E], green [F]), and with the fin height that 14° gives.
- **Scales:** x by the 11.0 m span, y by the 8.40 m length (the top view is 0.7% short for its span),
  heights at the side view's length scale. The front view is drawn in the ground attitude too, so it
  gives only spans, the struts' spanwise places and the wings' flatness; heights come from the side.
- **Origin kept** from today's model: y 0 is the old model's mid-length (old spinner tip 11.0, tail
  -11.2), so the new spinner tip is at y 10.5 and the rudder at -10.7; z 0.2 is the spinner axis, as
  the old spinner block's centre; x 0 the centreline. Fixed gear, as built.
- **The planned blocks** (each with its `Part`; the full list with every taper is at the top of
  `reference.txt`):
  - **Engine:** the spinner, the cowl (a taper to the pointed nose), the exhaust stubs, the ventral
    radiator.
  - **Fuselage:** the fuselage to y 0 (a taper), the headrest decking, the cabane struts, the gear
    legs and the spats.
  - **Cockpit:** windscreen and the pilot's head.
  - **Tail:** the rear body and tail cone (tapers), the fin's leading edge and the fin, the rudder in
    two pieces, the tailplane and its rounded tips, the tailskid.
  - **Each wing:** the upper wing (flat, 0.6 u thick) and its elliptical tip; the lower wing (flat,
    0.35 u thick) and its rounded tip; the N strut's two legs, leaning out from x 7.1 to 9.0.
- **Wing area** as planned: about 170 sq u against the real 27.2 m² (173 sq u).
- **Thin lines only:** the bracing wires, the aerial, and the drop tank's outline (its fit).
- **For dispatch 2:** the real wings are thinner (0.6 and 0.35 u) than the 0.8 u slabs the old
  biplanes use so that a wing seen edge-on still reads; the build may need the same thickening.

## Paint

The period colours, so that dispatch 2 can picture three looks (the game's ID marks, the period's
real marks, plain) for the owner to pick from. **No national insignia, ever** (no swastika tail
band, no black-white-red tricolour, no crosses, no Spanish Nationalist discs or saltire).

- **The finish:** grey overall. The early Luftwaffe fighters were delivered in **RLM 02** grey(-green)
  [G][H]; some profiles give the He 51 in **RLM 63** light grey, a shade still argued over (some
  put it near RLM 02, others a true light grey) [G][I]. Today's model uses a light grey
  {176, 179, 168}; RLM 02 would be a greener grey, about {130, 132, 112} (est.).
- **JG 132 "Richthofen", 1935-36** (the first He 51 unit): **the Geschwader's red** on the nose
  (the cowling) and often the top decking back to the cockpit; 2. Staffel aircraft added white bands
  round the nose and the fuselage; codes such as "21+D11" (I./JG 132) and individual numbers such
  as "White 10" [H]. A Bulgarian He 51 carried a red nose running back along the fuselage in a
  tapering flash [H].
- **JG 135, 1937-38:** the Geschwader colour blue on the upper fuselage over RLM 63 [I].
- **Legion Condor, Spain:** RLM 02 with field-applied green camouflage, **white rudder and
  wingtips** (Nationalist ID colours; the rudder's black saltire and the fuselage disc are insignia
  and are left off) [I].
- **Looks that could be pictured:**
  - (a) the game's 1940-42 ID marks, as on the German line's later planes: a **yellow cowling and
    rudder**;
  - (b) JG 132 "Richthofen": **red cowling and top decking**, optionally with 2. Staffel's white
    bands [H];
  - (b2) Legion Condor: green blotches over RLM 02, white rudder and wingtips [I];
  - (c) plain grey, in RLM 02 and in the light grey.
- **Spinner:** the game's red (on (b) the red nose would include it).

## Upgrades

The researched fit ladders are in `design/ladders/he51b.md`, signed off by the owner; this dispatch
doesn't redo them. Nothing found contradicts a ladder figure: the 205 mph at sea level, the
2,340 ft/min, the two MG 17s with 500 rounds, the 170 l drop tank of the B-1 and the C-1's bomb loads
all agree with the sources above.

## Open questions for the owner

1. **The stall:** 59 mph (est., the published 95 km/h landing speed [C]), 57 (est., the P-26A's rule)
   or keep 62 (est.). Recommended: 59.
2. **The year:** keep 1935 (the He 51's service entry, the ladder's step 0) or 1936 (the B-1's own).
   Recommended: keep 1935.
3. **The 14° levelling** of the airpages side view: it rests on the engine axis and is confirmed by
   the level 1933 drawing. The airpages side view then shows the upper wing at a few degrees of
   negative incidence, which no real He 51 had; the planned upper wing is flat, as the 1933 drawing
   and the front view show. Recommended: as planned.
4. **The paint look:** pictured in dispatch 2. Recommended to picture (a), (b), (b2) and (c); no pick
   recommended before the pictures.
5. **The gun offsets** for dispatch 2: ±0.40 u (the real troughs) instead of ±1.0. Recommended:
   ±0.40.
6. **The wing thickness** in the build: the real 0.6 / 0.35 u, or the old biplanes' 0.8 u so edge-on
   wings read. Recommended: decide in dispatch 2 from the sprite sheets.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** T2 (1935-39), as I./JG 132's in summer 1935: narrow Balkenkreuze with a thin black
  outline on both fuselage sides (2.07 u, measured, at y -2.08), the top of the upper wing (2.52 u,
  est.) and under the lower wing (2.02 u, est.).
- **The tail flag,** both faces: the red band (z 2.22 to 3.55) across the fin and rudder, the white
  disc 1.13 u on the hinge, and in it a Balkenkreuz in place of the swastika. **Never a swastika.**
- **Spinner:** RLM 02 {118, 128, 104} (est.).

## Sources

- [A] [Wikipedia: Heinkel He 51](https://en.wikipedia.org/wiki/Heinkel_He_51) (its specifications are
  the He 51B-1's)
- [B] [HistoryOfWar: Heinkel He 51](https://www.historyofwar.org/articles/weapons_heinkel_he_51.html)
  (the B-1's specifications, the drop tank, production)
- [C] [Wikipedia (German): Heinkel He 51](https://de.wikipedia.org/wiki/Heinkel_He_51) (its
  technical data, for the He 51 C: lower span, landing speed, times to height)
- [D] [Aviation of World War II (airpages): Heinkel He 51](https://airpages.ru/eng/lw/he51.shtml)
  (its He 51B-1 and B-2 columns)
- [E] [airpages: He 51B-1 three-view](https://airpages.ru/draw/he51b1.gif) (the trace source)
- [F] [Wikimedia Commons: He 51A three-view, 1933](https://commons.wikimedia.org/wiki/File:Heinkel_He_51A_3c.gif)
  (public domain; the level cross-check)
- [G] [Encyclopaedia Romana: Luftwaffe colours](https://penelope.uchicago.edu/encyclopaedia_romana/luftwaffe/colors.html)
  (the RLM colour numbers)
- [H] [HyperScale: Classic Airframes He 51 review](https://hyperscale.com/2009/reviews/kits/ca4154reviewse_1.htm)
  (marking options: I./JG 132 early 1936, "21+D11" with the Geschwader's red nose, 2./JG 132 White
  10, a Bulgarian aircraft; a model review, secondary)
- [I] [Modeling Madness: Classic Airframes He 51B-1](https://mail.modelingmadness.com/review/preww2/cleaverhe51.htm)
  (RLM 63 overall, after Tom Tullis's profiles; JG 135's blue; a Legion Condor aircraft; secondary)
