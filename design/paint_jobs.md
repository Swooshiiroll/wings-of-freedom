# Paint jobs: every look pictured, picked or not

The owner asked for this record (2026-12-07): "Keep a record of all of the paint jobs. I might do
something with them all in the future". For example, liveries to choose from. Each new plane is
pictured in several looks, and the owner picks one. The game builds only the picked look, so the
others live here.

## Where they are

- **This file (committed):** every plane's pictured looks, the pick, and what each look is.
- **The pictures and the scripts that made them (local, outside the repo):**
  `Documents\WingsOfFreedom-references\paint\`, beside the reference drawings. There's one folder per
  batch: `phase2-3`, `phase4-us`, `phase4-de`, `phase4-uk`, `redo-us` (with each look's sprite
  sheets in `redo-us\sheets`) and `redo-de`.
  - `paint-<id>.png` (and `-banked`) pictures each look beside the other side's planes.
  - `paint-*.sh` / `paint-variants-*.inc` / `paint-compose-*.ps1` patch `core/fighter.cpp`
    temporarily, bake each look and compose the sheet. They were written against the code of
    their day, so treat them as a description, not as something to re-run blind.
  - `unpicked-looks-*.cpp` holds the code of looks that were built and then removed, verbatim.
    These files exist from phase 4 on: `unpicked-looks-us.cpp`, `unpicked-looks-batch1.cpp` and
    `unpicked-looks-d9.cpp` (Germany), `unpicked-looks-uk.cpp`, and `unpicked-looks-redo-us.cpp` (the
    redone P-26A, P-12E and P-36A's looks (a) and (b)).
  - `paint-p51b-malcolm.png` shows the P-51B's looks with the Malcolm hood. It was re-made on
    the final model.
  - `plain-all` (#289): `removed-marks.cpp`, every mark the paint review removed, verbatim, with
    a header per plane naming the look, its colours and its places; `fighter.cpp.before-plain`,
    the whole of `core/fighter.cpp` just before; `fighter.cpp.plain-est`, the file with the Bf
    110C's and Ju 87D's first, estimated plain looks (their code also in `removed-marks.cpp`); the
    plain line-ups, `lineup-us.png`, `lineup-de.png` and `lineup-uk.png` (`lineup-de-est.png` with
    the estimates); and `bf110c-ju87d-before-after.png`.
- **What's lost:** phase 3's US, UK and Bf 110C / Ju 87D pictures. Their worktrees were removed
  after #256 merged. The looks are described below from the #246 record.

**Rules for every look:**
- National insignia: none on any look pictured before #294. Since #294 (below) every fighter's
  plain look wears its real ones, laid by the game on top of the look's paint; the looks recorded
  here are the paint alone.
- Spinners were the game's red, except where noted, until #294 gave every plain look its real one.
- Colours are screen estimates unless a source gives one.

## National insignia and real spinners (#294, 2026-12-09)

The owner chose real national insignia for every fighter (`design/insignia.md`): the roundels,
stars and crosses of its air force in its year, at real size and place, in one set of the period's
colours per nation, with no lettering and never a swastika (a Balkenkreuz in its place). They're
laid by `core/insignia` on the plain look as it's recorded below, so this record's looks don't
change. With them:

- **Every plain look has its real spinner:** the Fury's polished metal; the Gauntlet's and
  Gladiator's bare metal; black on the Hurricane I, Spitfire I and Beaufighter IF; Sky on the
  Hurricane IIc, Spitfire Vb, Typhoon Ib, Spitfire IX and Tempest V; the Mosquito's Ocean Grey;
  bare metal on the P-12E, P-26A, F4F-4 and F6F-3; natural metal on the P-36A and P-51D; olive drab
  on the P-40B, P-40E, P-38F, P-47D and P-51B; the F4U-1D's black hub; RLM 02 on the Ar 65E and He
  51B, RLM 70 on every other German fighter.
- **The Gladiator's plain look corrected:** silver-grey struts, cabane and legs, and a natural
  metal cowling (No. 72 Squadron's K6143; the RAF Museum's K8042), as its picture.
- **The bombers** keep their paint, their rings and their red spinners, with no insignia.
- **The pictures:** `Documents\WingsOfFreedom-references\insignia\pics\insignia-<id>.png` (each
  plane's plain, Ace and Tour Complete looks with insignia, as approved) and `-closeup.png`; the
  scripts and the four drafts (`insignia-{us,de,uka,ukb}.cpp`) beside them; the built line-ups in
  `insignia\built\lineup-{us,de,uk}.png`. The Ace and Tour Complete looks' insignia are #290's.

## Paint review, 2026-12-08: every fighter plain (#289)

The owner went through all 36 fighters plane by plane and chose **plain for every one**.

**The rule:**
- **No ID marks:** none of the game's (the US's white nose, fin and tailplane bands; Germany's
  yellow noses, cowlings, rudders and fins; the UK's red, white and blue fuselage rings), and none of
  the real theatre and unit marks (invasion stripes, Sky bands, the Tempest's and Typhoon's yellow,
  the P-51B's ETO bands, the Typhoon's black-and-white undersides, the Fw 190F-8's 1944 East marks
  and Luftflotte 4's V).
- **Each plane keeps its period finish:** camouflage pattern and colours, undersides, natural metal,
  Navy blues, an anti-glare panel that belongs to the finish (the P-51D's olive drab), the spinners
  exactly as they were (the game's red), canopies, pylons, gear and every other detail. Shapes, sizes
  and stats are untouched.
- **Where a plain look was pictured, the plane wears that one.** The Bf 110C's and Ju 87D's plain
  pictures (#246) are lost, so theirs were first estimated, then rebuilt to each one's researched
  factory finish (owner, 2026-12-08; sources in `design/planes/bf110c.md` and `ju87d.md`, Colours).
  The estimates are archived, and pictured beside the researched looks in
  `plain-all\bf110c-ju87d-before-after.png`.
- **The bombers** are out of the game for now and keep their paint (the Heyford's and Blenheim I's
  rings among it).
- **Every removed mark is kept:** its code, verbatim, in `plain-all\removed-marks.cpp`, and the
  whole `core/fighter.cpp` from just before in `plain-all\fighter.cpp.before-plain`. The looks are
  still described in the sections below.

| Line | Plane | The look before | Now plain |
|---|---|---|---|
| US 1 | P-26A | plain, look (c) | unchanged |
| US 2 | P-12E | plain, look (c) | unchanged |
| US 3 | P-36A | plain natural metal, look (c) | unchanged |
| US 4 | P-40B | (a) white nose band, fin and tailplane bands | olive drab over neutral grey |
| US 5 | P-40E | (a) white nose band, fin and tailplane bands | olive drab over neutral grey |
| US 6 | F4F-4 | (d) white nose band, fin and tailplane bands (1.2 u) | Blue Gray over Light Gray |
| US 7 | P-38F | (a) white nose cone, fin bands and tailplane band | olive drab over neutral grey |
| US 8 | P-47D | (a)+(b) white bands and the June 1944 invasion stripes | look (c), olive drab over neutral grey |
| US 9 | F6F-3 | (a) white bands, Sea Blue as researched | the plain tri-colour, Sea Blue as researched {58, 64, 72} |
| US 10 | P-51B | (b) the ETO's white bands, framed canopy | look (c), framed canopy |
| US 11 | P-51D | (b2) the June 1944 invasion stripes | look (c), natural metal with the olive drab anti-glare panel |
| US 12 | F4U-1D | plain Glossy Sea Blue | unchanged |
| DE 1 | He 51B | plain RLM 02, look (c2) | unchanged |
| DE 2 | Ar 65E | plain RLM 02, look (c) | unchanged |
| DE 3 | Bf 109B | plain RLM 70 and 71 over 65, look (c) | unchanged |
| DE 4 | Bf 109E-3 | (a) yellow nose and rudder with its horn | its pictured NoMarks look (#246): the nose's sides mottled, RLM 71 on top, 65 under it; the rudder and horn mottled |
| DE 5 | Bf 110C | (c) yellow upper nose and whole fins and rudders | its researched 1940 finish (owner, 2026-12-08): 71/02 splinter above, 65 underneath; the nose and nacelles 65 high up their sides under 71; the fuselage sides and the fins and rudders 65 mottled with 02 and 71 (the game's 65 mottle {124, 138, 136}), 65 plates under the fuselage. First built as an estimate (plain fins, unmottled sides), archived |
| DE 6 | Bf 109F-4 | (d) whole nose and rudder yellow | the G-6's look (c): 76 under the exhausts, mottled, 74 on top; oil cooler 76, intake and rudder mottled |
| DE 7 | Fw 190A-3 | (c) whole cowling and rudder yellow | its pictured NoMarks look (#246): the cowling's lower chamfer 76, the rest 74 (front piece) and 75 (rear piece); rudder 76 |
| DE 8 | Ju 87D | (a) cowling yellow all round and the rudder | its researched factory finish (owner, 2026-12-08): the 70/71 splinter far down the sides of the fuselage and the cowling (the cowling 70, the nose cowl 71), 65 plates under them and the oil-cooler scoop 65; fin 71, rudder 70. First built as an estimate (a 65 under-pan to 3/10 up, the rudder 71), archived |
| DE 9 | Bf 109G-6 | (a) yellow nose and rudder | look (c) |
| DE 10 | Fw 190A-8 | (a) whole cowling and rudder yellow | look (c): the cowling 76 below its top chamfer in 74; cheeks and rudder 76 |
| DE 11 | Fw 190F-8 | (b2) 1944 East marks and Luftflotte 4's V | look (c), the A-8's, with its racks |
| DE 12 | Fw 190D-9 | (a) yellow cowling, scoop and rudder | look (c): the cowling 76 below its top chamfer in RLM 81; scoop and rudder 76 |
| UK 1 | Fury I | (c2) silver with the rings | silver |
| UK 2 | Gauntlet II | (c2) silver with the rings | silver |
| UK 3 | Gladiator I | (c2) silver with the rings | silver |
| UK 4 | Hurricane I | 1940 camouflage over Sky with the rings | 1940 camouflage over Sky |
| UK 5 | Spitfire I | 1940 camouflage over Sky with the rings | 1940 camouflage over Sky |
| UK 6 | Beaufighter I | (a) 1940 camouflage over Sky with the rings | 1940 camouflage over Sky |
| UK 7 | Hurricane IIc | (a) Day Fighter Scheme with the rings | Day Fighter Scheme |
| UK 8 | Spitfire Vb | (a) Day Fighter Scheme with the rings | Day Fighter Scheme |
| UK 9 | Typhoon Ib | (b) its 1943 marks: Sky band, yellow cannon stripes and leading edges, black-and-white undersides | look (c) |
| UK 10 | Spitfire IX | (b) the Sky band | look (c) |
| UK 11 | Mosquito FB.VI | (b) the June 1944 invasion stripes | look (c) |
| UK 12 | Tempest V | (b2) Sky band, invasion stripes, yellow outer leading edges | look (c) |

Every spinner stays the game's red, every one of the planes above.

## Redone fighters (#183, #185, #187, 2026-12-08)

The game's first US fighters, rebuilt from reference drawings (`design/planes/<id>.md`), pictured three
ways beside the Ar 65E, He 51B and Bf 109B (pictures and scripts in `redo-us`):
- (a) with the game's US ID marks: white nose band, a 1.2 u band across the fin and rudder, a 1.2 u
  band round each tailplane half;
- (b) with the plane's own period unit marks, as researched;
- (c) plain, in its period colours.

The owner picked **(c) plain** for all three (2026-12-08), as the models are built.

| Plane | Looks pictured | Picked |
|---|---|---|
| P-26A | (a) the whole Townend ring white, fin band z 1.6..2.8, tailplane bands x 1.4..2.6; (b) the 34th Attack Squadron: white fin with a black leading edge, the ring black with white chamfers, a white fuselage flash edged black, white-fronted wheel pants with a black band, black along the tailplane's trailing edges (the Thunderbird disc left off); (c) plain olive drab {92, 98, 56}, chrome yellow {224, 182, 46} wings and tail | **(c)** |
| P-12E | (a) the whole Townend ring white, fin band z 1.8..3.0, tailplane bands x 1.9..3.1; (b) the 6th Pursuit Squadron (the Air Force Museum's 31-559): red ring trimmed white, a red flash along the fuselage edged white, red wheel discs; (c) plain olive drab, struts and gear too, chrome yellow wings and tail | **(c)** |
| P-36A | (a) the cowling white for 24 in from its front, fin band z 3.0..4.2, tailplane bands x 1.8..3.0 (white on silver hardly shows); (b) the 77th Pursuit Squadron, 20th Pursuit Group, 1938-39: a red band round the cowling's front, the black anti-glare panel; (c) plain natural metal {182, 186, 192} (the old yellow wings and tail weren't the P-36A's) | **(c)** |

## The redone pre-war German fighters (#184, #186, #188, 2026-12-08)

Pictures in `redo-de` (`paint-he51b.png`, `paint-ar65.png`, `paint-bf109b.png`, each with a `-banked`
twin, beside the pre-war P-12E, P-26A and Fury I); the code of every look in
`unpicked-looks-redo-de.cpp` beside them (the unpicked ones only there since the pick).

| Plane | Looks pictured | Picked |
|---|---|---|
| He 51B | (c) plain light grey (RLM 63); (c2) plain RLM 02; (a) the game's yellow cowling and rudder; (b) JG 132 "Richthofen": red cowling and top decking (est. {176, 40, 36}); (b2) Legion Condor: green blotches (est. {78, 98, 58}) over RLM 02, white rudder and wingtips | **(c2) plain RLM 02** (owner, 2026-12-08) |
| Ar 65E | (c) plain RLM 02; (a) yellow cowling and rudder; (b) JG 132's red cowling | **(c) plain RLM 02** (owner, 2026-12-08) |
| Bf 109B | (c) plain RLM 70 and 71 over 65; (a) yellow nose and rudder; (b1) 1937: a red band round the tail cone; (b2) Legion Condor: RLM 63 over 65, white wingtips and rudder, black exhaust panel | **(c) plain RLM 70 and 71 over 65** (owner, 2026-12-08) |

## Phase 4: the fighters of 1943-45 (#247, 2026-12-07)

Pictured three ways:
- (a) with the game's 1940-42 ID marks;
- (b) with the plane's own period marks, as researched in `design/planes/<id>.md`;
- (c) plain.

### US
| Plane | Looks pictured | Picked |
|---|---|---|
| P-47D | (a) white nose band 24 in + fin and tailplane bands 1.2 u (also its real 1943 ETO marks); (b) June 1944 invasion stripes, five × 18 in round the rear fuselage and each wing; (a)+(b) together; (c) plain olive drab over grey | **(a)+(b)** |
| F6F-3 | (a) white nose, fin and tailplane bands, in two Sea Blue shades: as researched {58, 64, 72} and bluer {50, 62, 86}; (b)/(c) plain, in both shades (no period ID marks) | **(a), Sea Blue as researched** |
| P-51B | (a) the 1940-42 bands; (b) ETO white bands of Jan-Apr 1944: 12 in nose band, 15 in inner-wing and tailplane bands, 12 in fin band; (c) plain. Each with the framed canopy and with the field-fitted Malcolm hood | **(b), framed canopy** |
| F4U-1D | (a) white bands on Glossy Sea Blue (est. {30, 42, 62}); (a) on the tri-colour (Sea Blue, Intermediate Blue, Insignia White); plain Glossy Sea Blue, the estimate and the measured chip {0, 45, 48}; plain tri-colour. The Navy had no recognition marks in 1944, so (b) is each plain scheme | **plain Glossy Sea Blue, the estimate {30, 42, 62}** (the owner first said the tri-colour, then changed it), factory pylons kept |
| P-51D | natural metal with an olive drab anti-glare panel: (a) the bands in white, and in black (reportedly worn by natural-metal Mustangs in early 1944); (b1) autumn 1944, stripes on the lower rear fuselage only; (b2) June 1944, stripes round the rear fuselage and the wings; (b3) July-August 1944, the lower fuselage and under the wings; (c) plain, and plain with the wings painted silver | **(b2)** |

### Germany
| Plane | Looks pictured | Picked |
|---|---|---|
| Bf 109G-6 | (a) yellow nose and rudder, MG 131 bulges left RLM 74; (b) 1943 Eastern Front: yellow lower cowling, tail band, wingtip undersides; (c) plain RLM 74/75/76 | **(a)** |
| Fw 190A-8 | (a) whole cowling and rudder yellow; (b) Reich Defence: yellow cowling underside + JG 1's red band 0.9 m (RLM 23 est. {176, 40, 36}); (c) plain | **(a)** |
| Fw 190F-8 | (a) whole cowling and rudder yellow; (b) 1944 East: yellow cowling underside, a 40 cm band ahead of the tailplane, yellow wingtip undersides; (b2) (b) + Luftflotte 4's yellow V under the port wing, its arms wrapping over the leading edge; (c) plain | **(b2)**, without Luftflotte 4's cowling band (its place is unsourced) |
| Fw 190D-9 | (a) yellow cowling from the radiator lip to the firewall, the scoop and the rudder; (b) JG 26's white-and-black Reich Defence band, 2 × 1.2 u; (b2) JG 301's yellow-and-red band; (c) plain. All in RLM 81/82 over 76 (est. {96, 84, 70} / {80, 98, 68}, kept by the owner) | **(a)** |

### UK
| Plane | Looks pictured | Picked |
|---|---|---|
| Typhoon Ib | (a) rings round the rear fuselage; (b) its 1943 marks: Sky band, a yellow stripe over each inner cannon, yellow outer leading edges, black-and-white underwing stripes (these hardly show from the game's view); (c) plain | **(b)**, UK yellow {224, 176, 48} |
| Spitfire IX | (a) rings; (b) the Sky band; (c) plain | **(b)** |
| Mosquito FB.VI | (a) rings; (b) June 1944 invasion stripes, five × 1.54 u round the fuselage and each wing, top and bottom; (c) plain | **(b)** |
| Tempest V | (a) rings; (b) June-August 1944: 18 in Sky band ahead of the tail, five 18 in invasion stripes round the fuselage and each wing (checked against IWM CH 14095, No. 3 Squadron's JF-Z); (b2) (b) + yellow outer leading edges; (c) plain | **(b2)** |

## Phase 3: the fighters of 1940-42 (#246, 2026-12-05)

Pictured with and without the ID marks, in several placements (letters as on the pictures). The picks
are from the #246 record. Only the Bf 109E-3, Bf 109F-4 and Fw 190A-3 pictures survive (in `phase2-3`).

| Plane | Picked | Notes |
|---|---|---|
| Bf 109E-3 | (a) yellow nose and rudder | |
| Bf 109F-4 | (d) whole nose yellow and the rudder | |
| Fw 190A-3 | (c) whole cowling yellow and the rudder | |
| Bf 110C | (c) whole fins yellow, with the upper nose | |
| Ju 87D | (a) cowling yellow all round and the rudder | keeps its RLM 70 |
| Beaufighter I | (a) rings | the 1940 camouflage of the Hurricane I and Spitfire I (No. 252 Sqn) |
| Hurricane IIc | (a) rings | the 1941 day-fighter scheme |
| Spitfire Vb | (a) rings | the 1941 day-fighter scheme; Sky tail band left off (V1) |
| P-40B, P-40E, P-38F | (a) white nose and tail bands | one olive drab and grey across the Army planes |
| F4F-4 | (d) | tail bands widened to 1.2 u |

The unpicked letters were other placements of the same marks, and plain.

## Phase 2: the UK arrives (#250, 2026-12-04)

Pictures in `phase2-3` (`paint-fury1/gauntlet2/gladiator1/hurricane1/spitfire1/heyford/blenheim1.png`,
`paint-uk-fuselage.png`).

- **Fury I, Gauntlet II, Gladiator I:** pictured in three looks:
  - silver with squadron bars (Fury No. 1 red, Gauntlet No. 74 yellow/black dogteeth, Gladiator No. 72 red/blue);
  - RAF camouflage;
  - silver with red-white-blue bands round the body and along the top wing.

  The owner picked the RWB bands (c2). Later (2026-12-04) the owner kept the colours **on the fuselage only**, as rings lengthened to 1.2 u.
- **Hurricane I, Spitfire I:** pictured in five looks:
  - camouflage with black and white undersides;
  - camouflage with Sky undersides;
  - lightened camouflage;
  - camouflage with RWB bands;
  - silver with RWB bands.

  The owner picked true camouflage with Sky undersides and RWB bands, then rings on the fuselage only.
- **Heyford, Blenheim I:** true and lightened camouflage, with bands. The owner picked (c) for both, then rings on the fuselage only.

## Earlier planes

The phase 1 bombers came before looks were pictured; each has only the paint it was built with. The
phase 1 fighters (P-12E, P-26A, P-36A, Ar 65E, He 51B, Bf 109B) were redone and pictured in 2026-12
(above).
