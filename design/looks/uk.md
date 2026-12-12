# The UK line's unlockable looks (#290)

Every UK fighter flies plain by default (#289) and has two looks to earn: an **Ace** look (kills in
one sortie) and a **Tour Complete** look (clearing a wave), picked by the owner plane by plane
(2026-12-08/09; `WingsOfFreedom-references\paint\unlocks\final-290.md`, "Final v2", and
`decisions-290.md`). This file records each look as built: its name and year, its colours, its
marks, its spinner, its insignia and its sources.

- **Code:** `src/core/looks_uk.inc` (included by `core/fighter.cpp`); tests:
  `tests/test_looks_uk.cpp` and the shared `tests/test_looks.cpp`.
- **The approved pictures** (local, beside the repo): the paint in
  `WingsOfFreedom-references\paint\unlocks\uk-redo\paint-<id>.png`, from
  `looks-uk-redo-a.cpp` and `-b.cpp` (the UK redo: "Redo all of the paint for the british planes,
  and remove the UK striping", owner 2026-12-08); the insignia in
  `WingsOfFreedom-references\insignia\pics\insignia-<id>.png` (#294), researched in
  `insignia\uk.md`. The research and sources of each look are in `paint\unlocks\uk-redo\uk-redo-a.md`
  and `uk-redo-b.md`.
- **The built line-ups:** `out/agents/plane/looks-uk/<id>.png` (not committed).

## Rules

- **Paint only.** A look recolours blocks and adds paint blocks; it never moves, adds or removes
  structure, so a look's shape, hits and flight are the plain look's.
- **No UK striping:** none of the game's red, white and blue fuselage rings or bands. Real unit and
  theatre marks only.
- **Real spinners:** each scheme's own colour, est. where no source gives one.
- **Real national insignia** (#294, `design/insignia.md`), laid by `core/insignia` over the look's
  paint: the RAF's roundels and fin flashes of the look's year, in the colours of its era (owner,
  2026-12-09): **bright** before 1938 and on the post-war TT.5, **dull** 1938-45 (red {131, 62, 51},
  blue {18, 48, 87}, white {236, 236, 232}, yellow {253, 168, 0}), and on the **night** looks the
  dull set with the bright red {196, 36, 40}, so the centres stand out on black. SEAC's dark blue is
  the dull blue, its light blue {127, 142, 160}. Where a look's year and air force are its plain
  look's, it wears the plain look's set.
- **Names** are capitals for the game's 3x5 letters, at most 32 characters, the owner's wording
  where it fits. **Years** are the scheme's; a winter of 1940-41 counts as 1940.

## Colours

RGB screen values. BS 381C ones are W3Schools' unofficial screen values; est. = a screen estimate.

| Colour | RGB | |
|---|---|---|
| Dark Earth | {116, 95, 70} | BS 381C 450 (the plain looks') |
| Dark Green | {72, 72, 55} | BS 381C 641 |
| Sky | {187, 201, 165} | BS 381C 210 |
| Night (Special Night) | {40, 43, 47} | BS 381C 642 |
| Ocean Grey | {97, 106, 110} | est. |
| Medium Sea Grey | {142, 155, 156} | BS 381C 637 |
| Middle Stone | {172, 124, 66} | BS 381C 362 |
| Azure Blue | {96, 136, 180} | est. |
| Extra Dark Sea Grey | {86, 97, 100} | BS 381C 640 |
| Dark Slate Grey | {76, 86, 72} | est. |
| Munich's Dark Earth and Dark Green | {104, 84, 58}, {64, 76, 46} | the biplanes' camouflage (#250) |
| Munich's undersides | black {34, 34, 34}, white {226, 226, 222} | |
| 1940 starboard underside white | {230, 230, 225} | est. |
| Aluminium dope | {196, 200, 206} | the plain biplanes' |
| Polished metal; bare metal | {226, 229, 232}; {182, 186, 192} | |
| White marks | {236, 236, 232} | |
| Black marks and spinners | {30, 30, 30} | est. |
| The UK's yellow marks | {224, 176, 48} | est., owner-approved (#247) |
| A flight's yellow (Fury) | {232, 190, 40} | est. |
| No. 17 Squadron's blue | {36, 56, 140} | est. |
| No. 72 Squadron's red and blue | {200, 36, 36}, {36, 64, 160} | gladiator1.md |
| No. 3 Squadron RAAF's Sky Blue | {150, 186, 206} | est. |
| The game's red (spinners) | {196, 60, 44} | |

Places below are in model u (x out to the right wingtip, y forward, z up; 1.3 ft per u, so 18 in
is 1.154 u).

## The looks

| Rank | Plane | Ace | Tour Complete |
|---|---|---|---|
| 1 | Fury I | NO. 1 SQN FLIGHT COMMANDER (1933) | MUNICH (1938) |
| 2 | Gauntlet II | NO. 17 SQN BLACK DECKING (1936) | MUNICH (1938) |
| 3 | Gladiator I | NO. 72 SQN K6130 (1937) | MUNICH (1938) |
| 4 | Hurricane I | DESERT, NO. 3 SQN RAAF (1941) | NO. 87 SQN NIGHT FIGHTER (1940) |
| 5 | Spitfire I | SKY BAND, WINTER (1940) | BLACK-AND-WHITE UNDERSIDES (1940) |
| 6 | Beaufighter IF | NIGHT FIGHTER (1940) | COASTAL COMMAND T4800 (1942) |
| 7 | Hurricane IIc | BURMA SEAC BANDS (1945) | NO. 87 SQN NIGHT INTRUDER (1942) |
| 8 | Spitfire Vb | WESTERN DESERT (1942) | D-DAY STRIPES (1944) |
| 9 | Typhoon Ib | RECOGNITION MARKS (1943) | INVASION STRIPES (1944) |
| 10 | Spitfire IX | NO. 92 SQN TUNISIA (1943) | INVASION STRIPES (1944) |
| 11 | Mosquito FB.VI | COASTAL STRIKE WING (1944) | INVASION STRIPES (1944) |
| 12 | Tempest V | TT.5 TARGET TUG (1948) | INVASION STRIPES, YELLOW EDGES (1944) |

### Fury I

- **Ace: NO. 1 SQN FLIGHT COMMANDER, 1933** (the redo's N2). No. 1 Squadron, Tangmere, a flight
  commander in yellow {232, 190, 40} (est.): the upper fuselage from the cockpit back to the fin,
  its top and the sides' upper 0.4 of the depth, with the headrest fairing; the fin; the wheel hubs.
  No. 1's red bars (4 in) are left off: under a pixel.
  - Spinner (the boss): yellow.
  - Insignia: as plain, the 1930-34 set, bright: Type A 48 in on the upper wing, 44 in under the
    lower wing, 28 in on the fuselage (over the yellow decking), the rudder stripes red, white and
    blue from the hinge (the yellow fin ahead of them).
  - Sources: Air of Authority's No. 1 Squadron profile ("upper fuselage, fin and wheel hubs painted
    yellow to indicate flight commander"); iModeler (the flight colours).
- **Tour Complete: MUNICH, 1938** (b, the owner's earlier pick kept). The silver painted in
  Munich's blocky bands of Dark Earth and Dark Green, 3.2 u wide, slanting across the plane and
  swapping at the middle line; the wings' lower 0.3 black to port and white to starboard. The
  struts stay silver-grey (as the approved picture).
  - Spinner: polished metal {226, 229, 232} (est.).
  - Insignia: the 1938 set, dull: Type B 48 in on the upper wing's top and 28 in on the fuselage,
    at the plain set's places; nothing underneath (the June 1938 signal); no rudder stripes (gone by
    1934).
  - Sources: Dinger (fury1.md [U]); insignia\uk.md 1.

### Gauntlet II

- **Ace: NO. 17 SQN BLACK DECKING, 1936** (N2). No. 17 Squadron, 1936-38: the upper fuselage black
  {30, 30, 30} from behind the cockpit to the fin (the top and the sides' upper 0.35), the wheel hubs
  blue {36, 56, 140} (est.). The squadron's black zigzag is under a pixel and left off.
  - Spinner (the hub): bare metal {182, 186, 192}, as the profile's.
  - Insignia: as plain, the 1936-38 set, bright: Type A 44 in on the upper wing and under the lower,
    24 in on the fuselage (over the decking); no rudder marks.
  - Source: Air of Authority, No. 17 Squadron markings, "Gauntlet II of No 17 Squadron (pre 1938
    markings)".
- **Tour Complete: MUNICH, 1938** (b), as the Fury's, the nose panels and cowling in the
  bands, the bronze collector ring kept.
  - Spinner (the hub): bare metal (Air of Authority's camouflaged No. 17 Squadron Gauntlet II).
  - Insignia: the 1938 set, dull: Type B 44 in on the upper wing, 24 in on the fuselage; nothing
    underneath.
  - Source: gauntlet2.md [28].

### Gladiator I

- **Ace: NO. 72 SQN K6130, 1937** (N2). K6130, No. 72 Squadron's A Flight commander, Church
  Fenton, June 1937, on the plain look (silver-grey struts, natural metal cowling): No. 72's bars,
  blue {36, 64, 160} outside and red {200, 36, 36} in the middle third, along the fuselage (y
  4.1..-1.0 at z -0.4..0.6, narrowing to y -4.0, z 0.05..0.15) and across the top wing (x ±7.5, y
  4.4..5.6); the red fin (y -8.3..-6.2) and red wheel discs.
  - Spinner: red (est.: the flight colour, as the discs).
  - Insignia: as plain, the 1937-38 set, bright: Type A 44 in on the upper wing and under the lower,
    24 in on the fuselage (over the bar, which ran past it).
  - Sources: Rick Kent's profile of K6130 (gladiator1.md [12][15]).
- **Tour Complete: MUNICH, 1938** (b), as the Fury's, as approved: on the plain look as it was
  built then, so its struts, cabane and legs are dark {44, 44, 42} and its cowling is in the bands
  (the plain look has had silver-grey struts and a natural metal cowling since #294).
  - Spinner: bare metal (est.).
  - Insignia: the 1938 set, dull: Type B 44 in on the upper wing, 24 in on the fuselage; nothing
    underneath; no fin flash.
  - Source: gladiator1.md [24].

### Hurricane I

- **Ace: DESERT, NO. 3 SQN RAAF, 1941** (N2). P3822, Benina, 26 February 1941: Dark Earth and
  Middle Stone {172, 124, 66} (in Dark Green's place) over Sky.
  - Spinner: Sky Blue {150, 186, 206} (est. colour).
  - Insignia: as plain, the August-November 1940 set, dull: Type B 49 in on the upper wings, Type A
    50 in under them, Hawker's 45 in A1 on the fuselage (a 35 in Type A in a 5 in yellow ring), the
    1940 fin flash (27 x 24 in).
  - Source: 3 Sqn RAAF Association, Hurricane page 2 ("Dark Earth and Midstone upper surfaces with
    Sky below"; "the Sky Blue is swept up over the nose and wing leading edges ... and the
    spinner").
- **Tour Complete: NO. 87 SQN NIGHT FIGHTER, 1940** (N3), winter 1940-41: every camouflage and
  underside block Special Night {40, 43, 47}.
  - Spinner: the game's red {196, 60, 44} (the owner's; IWM's BE500 of No. 87).
  - Insignia: the night set (AMO A926/40), the bright red: Type B 49 in on the upper wings (x ±10.5,
    y 4.0), Hawker's 45 in A1 on the fuselage (y -2.1, z 0.1), the 1940 fin flash (added at the
    insignia approval: A926/40 1(c), BE500); nothing underneath.
  - Sources: WW2 in Review, Battle of Britain album 15 (Gleed's P2798 "painted all black for its
    night fighter role"); Air of Authority (the AMOs); ww2aircraft.net (the red spinner).

### Spitfire I

- **Ace: SKY BAND, WINTER, 1940** (N1): the 18 in Sky band round the rear fuselage, y
  -6.69..-7.84; the port wing's underside Night (27 November 1940).
  - Spinner: Sky {187, 201, 165}, ordered with the band.
  - Insignia: Type B 56 in on the upper wings, A1 35 in on the fuselage, the 1940 fin flash; under
    the starboard wing Type A 50 in, under the black port wing a Type A ringed yellow (a 36 in A in
    a 7 in ring, 50 in in all, est.; A926/40 1(d)). Dull.
  - Sources: Dinger, Spitfire markings; Eduard Info 11/2025.
- **Tour Complete: BLACK-AND-WHITE UNDERSIDES, 1940** (a, kept from the earlier picks): every Sky
  block Night to port and white {230, 230, 225} to starboard, the coats across the middle cut there.
  It reads in steep turns and dives; level, it is the plain look with a black spinner.
  - Spinner: black (Night).
  - Insignia: the Dunkirk set of May-June 1940, as the Ace's: B upper, A1 fuselage, the flash, A
    under both wings, the black port one ringed yellow (from 4 June 1940, Dinger).
  - Sources: spitfire1.md [10][11]; Dinger, the black and white undersides.

### Beaufighter IF

- **Ace: NIGHT FIGHTER, 1940** (N1), winter 1940-41: every camouflage and underside block Special
  Night.
  - Spinners: black (Night).
  - Insignia: the night set, the bright red: Type B 50 in on the upper wings (x ±19.5, y 6.4), A1
    35 in on the fuselage (y -5.0), the 1940 fin flash; nothing underneath (A926/40).
  - Sources: Dinger (the night fighter squadrons' "all-over finish of black 'night' paint"); BAE
    Systems Heritage; US Naval Aviation News, 15 December 1943 (a No. 29 Squadron Mk IF).
- **Tour Complete: COASTAL COMMAND T4800, 1942** (N2): No. 236 Squadron's Mk IC T4800 'ND-C' over
  Paris, 12 June 1942, in the Temperate Sea Scheme: Extra Dark Sea Grey {86, 97, 100} in Dark
  Earth's place, Dark Slate Grey {76, 86, 72} (est.) in Dark Green's, Sky below.
  - Spinners: removed on Gatward's aircraft, so the bare hubs dark {44, 44, 42} (est.).
  - Insignia: as the Ace's in the dull colours; nothing underneath (A513/41: Coastal aircraft).
  - Sources: iModeler (Gatward's aircraft, "the standard Coastal Command camouflage of Extra Dark Sea
    Grey, Dark Slate Grey and Sky"; spinners "removed"); Wikipedia, Ken Gatward.

### Hurricane IIc

- **Ace: BURMA SEAC BANDS, 1945** (se): the Far East's Dark Earth (in Ocean Grey's place) and
  Dark Green over Medium Sea Grey, with ACSEA's white bands of 1 February 1945: 28 in round each
  wing (x 6.9..8.7), 18 in round each tailplane (x 1.6..2.75) and across the fin (z 1.3..2.45),
  full chord, top and bottom (places est.).
  - Spinner: white {236, 236, 232}.
  - Insignia: SEAC, no red: 32 in roundels (light blue centre 12.8 in) on and under the wings at the
    plain set's places, a 16 in one (light blue 7 in) on the fuselage, the 24 x 16 in two-blue fin
    flash, light blue forward (est.: the Spitfire VIII's sizes).
  - Sources: ww2aircraft.net, "Frank Carey's Hurricanes in Burma" ("a White spinner with a 28 inch
    wide band around the main planes and 18 inch wide bands around the tailplanes and fin", after
    Bridgewater); Wikipedia, Royal Air Force roundels (SEAC).
- **Tour Complete: NO. 87 SQN NIGHT INTRUDER, 1942** (nf): Special Night over everything; the gun
  metal cannon stay.
  - Spinner: the game's red (the owner's; red in IWM COL 186).
  - Insignia: the night set, the bright red, at this look's measured places: Type B 49 in on the
    upper wings at x ±9.6, y 3.97 (IWM CH 3507), A1 35 in on the fuselage at y -2.5, z 0.0 (IWM COL
    186, BE500), the 1940 fin flash; nothing underneath.
  - Sources: IWM COL 186 (BE500 'LK-A', "an all-black scheme known in the RAF as 'Special
    Night'"); IWM CH 6937; the AMOs.

### Spitfire Vb

- **Ace: WESTERN DESERT, 1942** (ds): the Desert Scheme (AMO A.664/42), Middle Stone (Dark
  Green's place) and Dark Earth (Ocean Grey's) over Azure Blue {96, 136, 180} (est.); the Desert Air
  Force's Vbs of Nos. 92, 145 and 601 Squadrons.
  - Spinner: Middle Stone (the order's).
  - Insignia: the July 1942 set, dull: Type B 56 in on the upper wings, C 32 in under them, C1 36 in
    on the fuselage, the 1942 fin flash (24 x 24 in), at the plain set's places.
  - Sources: Encyclopaedia Romana, HL887 (A.664/42).
- **Tour Complete: D-DAY STRIPES, 1944** (dd): five 18 in invasion stripes, white, black,
  white, black, white, round the rear fuselage (y -1.98 back to -7.75) and round each wing (x
  1.45..7.22, est.: 6 in inboard of the roundels), on the Day Fighter Scheme.
  - Spinner: Sky (AP 2656A).
  - Insignia: the July 1942 set, as the Ace's; the fuselage roundel on the front white stripe.
  - Sources: US Navy 80-G-302108 (a VCS-7 Spitfire at Lee-on-Solent); Eduard Info 06/2024 (No. 402
    Squadron's BL547); Wikipedia, Invasion stripes.

### Typhoon Ib

- **Ace: RECOGNITION MARKS, 1943** (m43), February 1943 to D-Day: the 18 in Sky band (y -6.2..-7.35); a
  yellow {224, 176, 48} stripe over each inner cannon (x 5.82..6.98, 18 in); yellow outer leading
  edges (x 8.6..14.5, 0.3 u deep); under the wings four 12 in black stripes 24 in apart from the
  root, white between.
  - Spinner: Sky in front, black behind (the split est. half way).
  - Insignia: as plain, the July 1942 set: B 48 in upper, C 32 in under, C1 36 in fuselage, the
    1942 flash.
  - Source: Bob Pearson, "Painting Up a Storm" (DN317, March 1943: "paint the rear of the spinner in
    black, leaving the front in Sky"); typhoon1b.md, look (b).
- **Tour Complete: INVASION STRIPES, 1944** (ns): five 18 in stripes round the rear fuselage (y
  -0.45 back to -6.22) and round each wing from x 2.85 out (est.), the Sky band behind them. The
  model keeps its car doors.
  - Spinner: Sky (est. for June 1944).
  - Insignia: as plain; the fuselage roundel on the front white stripe.
  - Sources: Wikipedia, Invasion stripes; typhoon1b.md.

### Spitfire IX

- **Ace: NO. 92 SQN TUNISIA, 1943** (ds): the Desert Scheme, as the Vb's: EN152 'QJ-3' of No.
  92 Squadron at Bou Goubrine, spring 1943.
  - Spinner: black {30, 30, 30} (est.: "almost certainly" black or Night).
  - Insignia: as plain, the July 1942 set ("the standard C1-type RAF roundel ... and fin flash").
  - Source: aerialcombat.co.uk, desert camouflage Spitfire EN152.
- **Tour Complete: INVASION STRIPES, 1944** (ns): five 18 in stripes round the rear fuselage (y
  -2.41 back to -8.18) and round each wing (x 1.45..7.22, est.).
  - Spinner: Sky (AP 2656A).
  - Insignia: as plain.
  - Sources: spitfire9.md (W/C Page's IXE at Longues, June 1944); Wikipedia, Invasion stripes.

### Mosquito FB.VI

- **Ace: COASTAL STRIKE WING, 1944** (cs), autumn 1944: the invasion stripes on the fuselage only,
  five 24 in bands from y -2.13 back to -9.82; the wings plain.
  - Spinners: Ocean Grey (est.).
  - Insignia: as plain, the July 1942 set with nothing underneath: B 72 in upper, C1 36 in, the
    1942 flash.
  - Source: worldwarphotos.info, RS625 ("By September 1944, the invasion stripes were limited to the
    fuselage").
- **Tour Complete: INVASION STRIPES, 1944** (ns): five 24 in bands round the fuselage and round
  each wing, top and bottom (x 8.90..16.59, 24 in outboard of the nacelles), as No. 613 Squadron's
  NS898 at Lasham.
  - Spinners: Ocean Grey (est., the plain look's).
  - Insignia: as plain; the upper roundels over the wing stripes, as photographs show.
  - Sources: mosquito6.md (look b); Wikipedia, Invasion stripes.

### Tempest V

- **Ace: TT.5 TARGET TUG, 1948** (tt): the Tempest V's post-war target-tug conversion, aluminium
  {196, 200, 206} over everything, the ailerons (x 9.6..14.6, 1.0 u forward of the trailing edge)
  and elevators (x 0.6..4.4, 1.3 u) yellow, top and bottom (places est.). Its diagonal black and
  yellow stripes underneath are left off (underneath, and they'd need diagonal blocks).
  - Spinner: aluminium (est.).
  - Insignia: Type D (May 1947), bright, on all six surfaces: 48 in on and under the wings, 36 in on
    the fuselage (est.), the fin's three equal 8 in stripes, 24 in high (est.).
  - Sources: The Hawker Tempest Page, Colours and markings ("finished in Aluminium", "the elevators
    and ailerons Yellow"; Type D from May 1947); Wikipedia, Hawker Tempest (a TT Mk V photographed
    in 1948); AP 2656A Table I (target tugs' underwing roundels).
- **Tour Complete: INVASION STRIPES, YELLOW EDGES, 1944** (jn), the Newchurch Wing: the 18 in Sky band (y
  -6.42..-7.57); five 18 in stripes round the rear fuselage ahead of it and round each wing (x
  2.85..8.62, "6 inches inboard of the upper wing roundels"); the yellow outer leading edges (x
  7.2..15.6, 0.3 u deep) over the stripes.
  - Spinner: Sky.
  - Insignia: as plain, the July 1942 set; the roundels just outboard of the wing stripes and on the
    fuselage stripes.
  - Sources: The Hawker Tempest Page; IWM CH 14095 (No. 3 Squadron's JF-Z).

## How they're built

- **From the approved pictures' code:** each look's paint is `looks-uk-redo-a.cpp`'s or `-b.cpp`'s,
  with the same colours, places and sizes, ported to the contract: recolours skip the spinner, the
  spinner is set by its mark (`Block::spinner`), marks are paint blocks a hair (0.04 u) proud.
- **Munich's bands, and the Typhoon's two-colour spinner:** the pictures cut whole blocks into
  pieces (a wing into its lower 0.3 and 2.8 u pieces of its upper part, a body block into halves, the
  spinner into front and back). A look can't cut structure, so each block stays whole, takes the
  colour of the band at its middle (the spinner Sky), and the pieces of another colour are laid over
  it as paint, cut from the block grown by 0.002 u all round (`kCover`), so they win over its faces
  while the outline stays within a 350th of a pixel of the pictures'.
- **The night Hurricanes' roundels:** the paint pictures drew them as paint in the game's colours;
  they're `core/insignia`'s now, as the insignia pictures approved them, in the night colours.

## Differences from the approved pictures

- **Insignia colours by era** (the owner's decision after the insignia pictures, which used the dull
  set throughout): the biplanes' Ace looks wear the plain look's bright 1930s set; the night looks
  (Hurricane I Tour Complete, Beaufighter Ace, Hurricane IIc Tour Complete) the bright red; the TT.5
  a bright Type D. The pictures' dull blue was {46, 60, 90}; it is {18, 48, 87} everywhere.
- **The insignia are `core/insignia`'s**, not the picture drafts': the same types, sizes and places,
  drawn as `design/insignia.md` describes (its polygon discs, its laying over the paint). A built
  look differs from its approved sheet by about as much as the built plain look does from its own
  approved sheet (3-8 % of the plane's pixels, mostly the roundels' edges and a few strut pixels).
- **Munich** differs a little more (1-2 % of the plane's pixels beyond that), in dives and climbs
  that show the wings nearly edge-on: the baker now draws those wings a row thicker than when the
  pictures were made (#300; the plain look shows it too), and on Munich that row is often the black
  or white of the undersides. It isn't the port: the pictures' own code, cutting the blocks, baked
  on today's baker differs from the built looks by 0.5 % of the pixels, scattered at the edges.
  Level, it matches the pictures.
- **The Gladiator's Munich** keeps the approved picture's dark struts and camouflaged cowling,
  though its plain look has since had silver-grey struts and a natural metal cowling.
- **The Typhoon's spinner** is a Sky block with a black coat over its back half, not two blocks.

## Open questions

1. **The TT.5's year** is 1948 (its scheme's: the TT.5s flew 1948-55), and `tests/test_looks.cpp`
   allows 1930-1946, so that one check fails until its upper bound is raised.
2. **The TT.5's other yellow:** The Hawker Tempest Page also gives yellow stripes on the upper wings
   and round the rear fuselage, and a black fin underside, which the approved picture doesn't show.
   Left as approved.

Names (owner, 2026-12-10): no years in any look's name (the Hangar shows the year beside it); the P-38F's Ace is MARGE, R.I. BONG; the Bf 109E-3's Tour Complete is FRANZISKETS DESERT. Where a name was only a year and a word, it says what the marks are: the Typhoon's 1943 marks are RECOGNITION MARKS, the June 1944 stripes INVASION STRIPES (the Tempest's INVASION STRIPES, YELLOW EDGES).
