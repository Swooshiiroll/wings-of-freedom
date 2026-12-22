# National insignia

Issue #294. Written from the owner's decisions on #294 (2026-12-09): the research reports, then
the US, German and UK picture rounds, each approved with the changes listed below. Code:
`src/core/insignia.*`; tests: `tests/test_insignia.cpp`.

## What

Every fighter carries its **real national insignia** on its plain look, the roundels, stars and
crosses of its air force in the plane's year, **at their real size and in their real place**.

- **Nothing is enlarged.** Whatever is too small to show at a sprite's size (the A1's red centre,
  the US star's border, the narrow crosses' white) drops out on its own; it's still in the model
  and shows at the bigger sizes and in the model views.
- **One set of colours per nation**, the period's (below).
- **No lettering:** no codes, serials, "U.S. ARMY" or registrations.
- **Never a swastika, anywhere.** The pre-war tail flag keeps its red band and white disc, with a
  Balkenkreuz in the disc; the wartime tails carry a Balkenkreuz where the swastika was. The tests
  check every German mark is its own mirror image (a swastika never is).
- **Enemies and escorts** fly the plain looks, so they wear the insignia too.
- **The bombers** (out of the game for now) **and the F-22** have none of these; of the bombers
  only the Heyford and the Blenheim carry marks, the red, white and blue rings round their bodies
  they were built with, and every bomber keeps its red spinners.
- **Each plain look has its real spinner** (below), and the Gladiator its silver-grey struts,
  cabane and legs and its natural metal cowling.
- **Foreign looks** (#290, later) wear their own air force's insignia: the AVG's Chinese sun, No.
  112 Squadron's and the FAA Hellcat's RAF sets, the Legion Condor's Spanish saltire roundels. The
  marks are built and tested; the looks will supply their own sets.

## Colours

| Nation | Colours (screen values) | Source |
|---|---|---|
| RAF and FAA, 1938-45 (dull) | red {131, 62, 51} FS 20109; blue {18, 48, 87} FS 15050 (25050), cross-checked against FS 595C's Lab; white {236, 236, 232} est.; yellow {253, 168, 0} FS 23538 | owner, #294 |
| RAF, before 1938 and post-war (bright) | red {196, 36, 40}; blue {40, 62, 152}; white {236, 236, 232}; yellow {224, 176, 48} (all est., the UK report's) | owner: bright for the Fury, Gauntlet and Gladiator, and the TT.5 |
| RAF night looks | the dull set with the bright red, so the centres stand out on black | owner |
| SEAC | dark blue = the RAF blue; light blue {127, 142, 160} est. (blue mixed 50:50 with white) | |
| US, Army and Navy | Insignia Blue {54, 56, 72} FS 35044; Red {155, 10, 24} FS 11136; White {241, 234, 238} FS 37875 | owner |
| Germany | black {30, 30, 28} RLM 22; white {230, 230, 222} RLM 21; red {171, 37, 36} RLM 23 (the pre-war tail band) | owner |
| Japan (the owner's confirmation pending) | red {172, 58, 59}, the Navy's chip 5-1 of 1945 as a screen value; a border's white {236, 236, 232} | `planes/a2n.md` |
| China (#290) | the US blue and white (est.) | |
| Spain (#290) | Germany's black and white | |

The UK picture agents disagreed on the RAF blue; {18, 48, 87} is the one used everywhere.

## Each plane's set

The year sets, types, sizes and places are the research reports' (local, beside the repo:
`WingsOfFreedom-references/insignia/{us,de,uk}.md`), with the owner's changes. Sizes are the
blue disc (US), the outside diameter (RAF) or a Balkenkreuz end to end (Germany); "est." where the
report estimated them.

### The US

- **Type A** (to May 1942): the white star on the blue disc with the red centre. **D** (1942-43):
  the star alone. **F** (from late 1943): the star and bars with the blue border.
- **The pre-war Army set:** stars on the top of both wings and under both wings near the tips, none
  on the fuselage, and the **rudder stripes**: the blue band behind the hinge at its real width, then
  red and white horizontal stripes about 0.8 u each, red at the top and the bottom (coarse: the
  real 13 were under half a pixel; owner).
- **The 1941-45 Army layout:** both fuselage sides, the upper left and the lower right wing.

| Plane | Set | Places and sizes | Spinner |
|---|---|---|---|
| P-12E | A, pre-war, 5 rudder stripes | 36 in; upper wing top and lower wing underside | bare metal |
| P-26A | A, pre-war, 5 stripes | 36 in (measured on Karlstrom's four-view) | bare metal |
| P-36A | A, pre-war, 5 stripes | 36 in | natural metal |
| P-40B | A, 1941 layout | fuselage 35 in at y -4.1; wings 35 in | olive drab |
| P-40E | A (its game year, 1941), 1941 layout | as the P-40B, fuselage at y -4.73 | olive drab |
| F4F-4 | D, the Navy's 1942 layout: all four wing places and both sides | fuselage 45 in at y -5.0, wings 50 in | bare metal |
| P-38F | D (no Torch ring) | each boom's outboard side 25 in; upper left and lower right 30 in | olive drab |
| P-47D | F | fuselage 35 in, wings 45 in | olive drab |
| F6F-3 | F | fuselage 40 in, wings 45 in | bare metal |
| P-51B | F | fuselage 30 in, wings 35 in | olive drab |
| F4U-1D | F | fuselage 40 in, wings 45 in | black (the Navy's black hub) |
| P-51D | F | fuselage 35 in, wings 35 in | natural metal |

The F4F-4's VF-4 forward fuselage star isn't on the plain look: it's #290's VF-4 look.

### Germany

- **T1, 1933-35:** the tail flags only. **T2, 1935-39:** narrow crosses with a thin black outline in
  all six places, and the tail flag on both faces. **T3, 1939-43:** wide crosses on the fuselage and
  underneath, narrow on top, outlined; a cross on the fin. **T3 late (late 1943):** the outline
  dropped. **T4 early (1943-44):** the upper wings' white angles alone. **T4 late (1944-45):** angles
  only, white (black on the light undersides), a plain black cross on the fin.
- **The Balkenkreuz:** a black plus a/4 wide; white angles a/20 (narrow) or a/8 (wide) either side;
  a black outline a/30 on the upper wings and a/32 elsewhere (after Ullmann).

| Plane | Set | Places and sizes (a) | Spinner |
|---|---|---|---|
| Ar 65E | T1 | port: the red band (z 3.25-4.55), the white disc 1.1 u on the hinge, a Balkenkreuz in it; starboard: the 1933 black-white-red stripes in the band's place | RLM 02 |
| He 51B | T2 | fuselage 2.07 u (measured), upper wing 2.52, under the lower 2.02; the flag (band z 2.22-3.55, disc 1.13 u) | RLM 02 |
| Bf 109B | T2 | fuselage 1.64 u (measured), wings 2.52; the flag (band from z 2.48 to the fin's top, the disc 1.09 u centred in it: owner) | RLM 70 |
| Bf 109E-3 | T3 | fuselage 2.27 u (measured), wings 2.52, fin 1.0 | RLM 70 |
| Bf 110C | T3 | fuselage 2.27, top 2.52, under 3.15; the twin fins' outer faces 1.5 | RLM 70 |
| Bf 109F-4 | T3 | fuselage 2.02, wings 2.52, fin 1.26 | RLM 70 |
| Fw 190A-3 | T3 | fuselage 2.02 (measured), wings 2.52, fin 1.67 (measured) | RLM 70 |
| Ju 87D | T3 | fuselage 2.27, top 2.52, under 3.15, fin 2.15 | RLM 70 |
| Bf 109G-6 | T3 late | as the F-4 | RLM 70 |
| Fw 190A-8 | T4 early | fuselage 2.02, wings 2.52, fin 1.67 | RLM 70 |
| Fw 190F-8 | T4 early | as the A-8, the underwing crosses out past the outer ETC 50 rack | RLM 70 |
| Fw 190D-9 | T4 late | as the A-8 | RLM 70 |

### The UK

- **Types** by their rings' diameters: A red : white : blue 1:3:5; A1 1:3:5:7 (yellow outside); B
  red : blue 2:5; C 3:4:8; C1 3:4:8:9; D (1947) 1:2:3; SEAC light blue : dark blue 2:5.
- **Fin flashes,** the rear edge on the rudder hinge, the base on the tailplane or the fuselage's
  top line, cut back to the leading edge: 1940, 27 by 24 in, three 8 in stripes, red forward; 1942,
  24 by 24 in, red 11, white 2, blue 11.
- **The Fury's rudder stripes** (1930-34): red at the hinge, white, blue at the trailing edge, each
  0.6 u, filling the rudder. The owner asked for about 0.8 u; the rudder is only 1.8 u long, so the
  approved picture's three 0.6 u stripes are what fills it.

| Plane | Set | Places and sizes | Spinner |
|---|---|---|---|
| Fury I | 1930-34, bright | A: upper wing 48 in, under the lower 44, fuselage 28; rudder stripes | polished metal |
| Gauntlet II | 1936-38, bright | A: 44, 44, fuselage 24; no rudder marks | bare metal |
| Gladiator I | 1937-38, bright | A: 44, 44, fuselage 24 | bare metal |
| Hurricane I | Aug-Nov 1940, dull | B 49 in on top, A 50 under, A1 45 in (a 35 in A in a 5 in ring), the 1940 flash | black |
| Spitfire I | Aug-Nov 1940 | B 56, A 50, A1 35, the 1940 flash | black |
| Beaufighter IF | 1941 (No. 252 Sqn) | B 50, A 50 under (before A513/41), A1 35, the 1940 flash | black |
| Hurricane IIc | 1941 | as the Hurricane I | Sky |
| Spitfire Vb | 1941 | as the Spitfire I | Sky |
| Typhoon Ib | July 1942 set | B 48, C 32, C1 36, the 1942 flash | Sky |
| Spitfire IX | July 1942 set | B 56, C 32, C1 36, the 1942 flash | Sky |
| Mosquito FB.VI | July 1942 set, none under (not a day fighter) | B 72, C1 36, the 1942 flash | Ocean Grey |
| Tempest V | July 1942 set | B 48, C 32, C1 36, the 1942 flash | Sky |

### Japan (awaiting the owner)

Approved by the contributor (the A2N3) and the contributor's reviewer (the rest), 2026-12-22; the
owner's confirmation pending (`japan.md`, Paint and insignia).

- **The hinomaru:** a plain red disc on top of the wing (a biplane's upper one), under it (a
  biplane's lower one) and, on most, on both fuselage sides. None on the tail.
- **The white border,** 75 mm: only on the A6M5, Ki-84 and N1K2-J, where the table says.

| Plane | Set | Places and sizes | Spinner |
|---|---|---|---|
| A2N3 | 1933-37 | upper wing 1.0 m (est.), under the lower 0.87 m (est.), fuselage 0.70 m | none: the hub bare metal |
| Ki-10-II | 1937 | upper wing 0.87 m, under the lower 0.79 m, none on the fuselage | the airframe's grey-green |
| A5M4 | 1938 | wings 0.89 m (est.), fuselage 0.70 m | bare metal |
| Ki-27b | 1939 | wings 0.95 m, none on the fuselage | none: the hub bare metal |
| A6M2 | 1940-42 | wings 0.90 m, fuselage 0.75 m | bare metal |
| Ki-43-I | 1941 | wings 1.1 m, none on the fuselage | bare metal |
| Ki-45 KAI | 1942 | wings 1.3 m (est.), none on the fuselage | dark brown, both |
| Ki-44-II | 1942-43 | wings 1.09 m, fuselage 0.85 m | dark brown |
| Ki-61-I | 1943 | wings 0.9 m (est.), fuselage 0.75 m | dark brown |
| A6M5 | 1943 | wings 1.17 m, bordered on top; fuselage 0.80 m, bordered | bare metal |
| Ki-84-I | 1944 | wings 1.1 m on top, bordered, and 1.05 m under; fuselage 0.91 m, bordered | dark green (est.) |
| N1K2-J | 1945 | wings 1.07 m, no border; fuselage 0.90 m, bordered | Navy green |

## How it's built (`core/insignia`)

- **Marks:** each mark is drawn flat in its own plane, as convex pieces in layers (a disc, the
  star on it, its centre on that), by one set of builders: `raf_roundel` (every type), `rings`,
  `raf_fin_flash`, `raf_rudder_stripes`, `us_star` (A, D, E, F), `us_army_rudder`, `balkenkreuz`
  (every pattern), `tail_flag`, `reich_stripes`, `hinomaru`, `roc_sun` and `spanish_roundel`.
- **Sets:** a plane's insignia are data, an `InsigniaSet`: each mark with its surface (a wing's top
  or underside, a side of the body, the fin both faces, one face of the fin, a twin's outer fin),
  its sides and its centre. `plain_insignia(id)` gives each fighter's; the #290 looks will supply
  their own.
- **Laying, one way for every nation:** the mark is laid on the model's own surface, found by
  looking at the model from outside along the surface's outward direction. Each piece is cut to
  the faces of the blocks under it (the structure, and a body's flush paint with no structure
  behind it), so it follows the dihedral and the taper and stops at the surface's outline. The
  whole mark is lifted over the thickest coat of paint under it (camouflage patches, the
  undersides' plates, a squadron's decking), so it lies smooth and over the paint. A coat's
  thickness is measured under the mark itself, across where the two meet, not at the coat's
  middle: a coat that isn't even (a decking tapering apart from the fuselage) is thickest
  elsewhere, and the Fury's Ace roundel sank under its yellow decking (#329). Pieces hidden under
  something else of the surface are left off.
- **Paint plates only:** every piece is a paint block (off the damage wireframe), of the block it
  lies on, never reaching past that block's outline. So the hit zones and sizes (`core/hitbox`), the
  damage wireframe, `model_cells` and the wreck's chunking don't change (tested on every model).
- **The fin's marks** are slabs through the fin, both faces at once, on the middle line as the fin
  is. Each plate records the width of the blade it lies on (`Block::blade`), and the baker nudges
  it half a pixel exactly when it nudges that blade (`centre_sliver`), so mark and fin stay
  together at every size. The Ar 65E's two faces differ: each is a slab with its other face buried
  a fixed 0.005 u inside the fin's far face.
- **The baker** draws only the faces of an insignia's plates turned to the eye (the others are
  always behind them): the same pixels, for less work. Of those, only a plate's two broad faces,
  the paint's own: its edges are a thickness real paint hasn't, and seen edge-on in the Hangar's
  big views they drew lines (a roundel under a lower wing seen from the side, a fuselage roundel
  seen from above, #329). A mark through the fin keeps the edges lying on the fin's outline, with
  no fin beyond them (`Block::edges`): its paint over the fin's top, back or leading edge, as the
  rudder stripes fill the Fury's rudder and the Bf 109E's cross is cut by its fin's leading edge.
  Its edges inside the outline stay off, or a cross wholly on a fin drew a tick either side of it
  seen from above. A worn wing's plates take their holes and tears from
  what they lie on (the coat of paint or the skin under each plate's middle), so they are holed
  and torn where the wing is.
- **The Hangar's straight-on views** (`render_ortho`: the side and top views, and
  `--model-views`) also leave out a plate's face turned less than about 15 degrees toward the eye.
  These views look exactly along the plane's axes, so a mark on a surface turned a few degrees
  toward them (the roundel under the Fury's lower wing, seen through its dihedral from the side)
  was a streak a pixel or two tall (#329). The game's sprites keep such marks: at their size a
  sliver like that is under a pixel.
- **Look paint isn't a plate:** a look's bars and bands (Block::detail) are drawn as shape, with
  the 1 px lines thin parts get at game size (#300), so No. 72 Squadron's bars on the Gladiator's
  Ace stay visible in flight. Seen straight from above in the Hangar, though, the bars' 0.04 u
  stand-off off the fuselage's sides shows as a blue tick along each edge. The owner chose to
  leave the ticks (#329): making the bars plates would hide them, but it would also cost the bars'
  lines, so their 0.33 u stripes would drop out of many poses in flight.
- **Wrecks** are built from `airframe_model`, so they keep no insignia (owner), and so are the hit
  zones, the dashboard's damage diagram and the crash sheet's models.
- **Pure:** no SDL, no I/O, no shared state. `plane_model(id)` builds the airframe
  (`airframe_model(id)`) and lays the set each time: about 0.2 ms a model (0.3 to 0.5 ms at
  most; #329's measuring of the coats under each mark added about a fifth). The insignia add 36 to 105 plates a fighter (about as many again as its airframe's
  blocks), so a full-size sheet of poses takes about 40 % longer to bake.

### The spinner

Each model is still built with its spinner in the game's red; `airframe_model` marks those blocks
(`Block::spinner`) and paints each fighter's its real colour. The mark, not the colour, is how a
wreck finds its propeller and the tests find the nose.

### Wrecks

A crash site is built from the airframe, without the insignia: a wreck's heap scatters every block
and its crumpling sinks plates into their panels, so the marks would show as specks and stray
pixels. The crash sites stay as approved but for the spinners' colours. (Open question below.)

## Deviations from the approved pictures

- **The Ar 65E's starboard tail** has the 1933 black-white-red stripes, and **the Bf 109B's disc**
  is centred in its band: both the owner's changes at approval (the pictures had the flag on both
  faces and the disc low in the band).
- **Spinners** are each plain row's.
- **Polygon discs:** a disc is a regular polygon of the disc's area with 8 to 16 corners by its
  size (the pictures used 12 to 24). Indistinguishable in the sprites; a little more angular in the
  close-up views.

## Open questions

1. **Insignia on wrecks:** none for now (above). They'd need the wreck to keep its plates on their
   panels and the crash sheets to draw near-coplanar plates the same way everywhere.
2. **Baking cost:** the sheets take about 40 % longer to bake with the insignia. Fewer corners on
   the small discs, or culling back faces for every block (which changes a few existing pixels
   per sheet), would win some back.

## Sources

The research reports and pictures are local and not committed (the repo is public):
`WingsOfFreedom-references/insignia/` (`us.md`, `de.md`, `uk.md`; `pics/insignia-<id>.png` and
`-closeup.png`, the approved pictures; `pics/insignia-{us,de,uka,ukb}.cpp`, the picture drafts
this module merges; `built/lineup-{us,de,uk}.png`, the built line-ups). The reports cite their
sources: for the RAF the AMOs of 1939-42 (A926/40, A513/41, A664/42) and AP 2656A via Air of
Authority, Wikipedia's Royal Air Force roundels and Dinger's Aviation Pages; for the US the Naval
History and Heritage Command's markings chronology, the T.O. 07-1-1 series as quoted by Crazy
Horse, and measured photographs and drawings; for Germany Luftarchiv.de, the German Wikipedia's
Deutsche Flugzeugkennzeichen bis 1945, Ullmann's *Luftwaffe Colours 1935-1945* (via 12 O'Clock
High) and Ringlstetter's profiles, measured.
