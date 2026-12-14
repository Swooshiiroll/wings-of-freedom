# Map layouts

What is where on the map: farmland, cities, towns and villages, rivers and lakes, roads and
railways, military bases. The map agent (`wof-map`) designs a layout and writes it as an annotated
map. The owner approves it, and the texture agent (`wof-texture`) builds its look. Decided with
the owner in five question rounds, 2026-12-01/02 (#201).

## Purpose

- **A map with places in it.** The ground today is endless generated farmland with one river
  every 6,000 u. Layouts give each map its geography: towns to fly over, a river to follow, the
  enemy's airfields beyond the front, your own airfield as you come home.
- **Looks only for now.** Targets and objectives use these features later, with Strike (v0.2).

## Where layouts come from

- **Designed:** a layout file written by `wof-map` (`assets/maps/<name>.txt`), for Strike missions
  and the campaign (phase 3).
- **Generated:** made from the run's seed by rules `wof-map` proposes and the owner approves, for
  Escalation (phase 2). **Escalation flies over a new generated layout every run.**
- **Both make the same layout,** so everything after that (the ground, the look, the buildings)
  treats them alike.
- **The small detail is always generated from the seed:** single fields inside farmland, single
  houses inside a town, the field patterns around a village.
- **Co-op:** layouts and everything generated from them are integer-only, as the ground is now.
  So a designed file plus a seed, or a seed alone, gives every client the same map.

## What a layout covers

- **The battle area** (36,864 u, 16 miles square, `core/map.hpp`; 28,800 u and 12.5 miles until #342) **plus about 3 miles
  (6,912 u) past every edge.** So, in a v0.1 plane, towns, rivers and railways carry on past any
  edge you can see or reach.
  - **Past an edge:** past the east, west or north edge you get 10 s to fly back in, at most about
    half a mile at full speed.
  - **The exception:** the secret F-22, which is much faster and sees much further from its
    height. It can see, and nearly reach, past the margin.
- **Past that, the endless generated farmland gets scattered civilization of its own** (phase 2):
  villages, farmsteads and the roads between them, so nowhere looks empty.
- **Your home airfield sits in the south margin,** just past the south edge, as scenery. Flying
  off the south edge still lands you, as now (`base.md`).

## Features

| Kind | In a layout | Notes |
|---|---|---|
| Farmland | everywhere not covered by something else | today's fields, hedges and road grid |
| Woods | outlines | |
| Cities, towns, villages | outlines with names | three sizes; their houses are generated inside them |
| Rivers | lines with a width (u) and an optional name | a map can have none, one or several; a river that widens is several `river` items, each starting where the last ends, wider each time |
| Lakes | outlines | |
| Sea and coast | outlines | the coast is where the sea's outline meets land |
| Main roads | lines with a width | between the settlements; the farmland's small roads stay generated |
| Railways | lines | a fixed track width (6 u) |
| Bridges | none: automatic | wherever a road or railway crosses a river (Interactions) |
| Airfields | a point (the runway's middle), a runway heading (compass degrees: 0 north, 90 east) and length, a side and a name | |
| Bases, depots, AA sites | a point, a side and a name | |
| The front | none: as now | its trenches run along the front line, halfway up |

**Military features are on both sides.** Any military kind can go on either side.
- **Yours go south of the front,** with your home airfield in the south margin.
- **The enemy's go north of it.**

They're scenery for now. The real flak guns are still placed by `place_flak` as today, and a
layout's `aa` sites are just how the place looks.

## The layout file

Plain text, one item a line, `#` starts a comment. Coordinates are world u: x east, y north,
with (0, 0) the battle area's south-west corner, written `x,y`. Decimals are rounded to whole u
(half away from zero, so 2.5 is 3 and -2.5 is -3). Names are in double quotes. `name`, the
layout's own name, takes the rest of its line.

```
layout 1                                  # the format's version, first
name Test Valley                          # the rest of the line
covers -6912,-6912 35712,35712            # optional: the default is the battle area plus 6,912 u
woods 1200,3000 2400,3100 2300,4200 ...   # an outline
lake 9000,20000 9800,20100 ...
sea 34000,-6912 35712,-6912 35712,35712 33000,35712 ...
city "Caen" 14000,24000 15800,24200 ...   # city, town or village, with a name
river "Orne" 40 13000,35712 13400,30000 ...   # a name (optional), a width, then the line
road 8 1000,500 6000,8000 ...             # a main road: a width, then the line
railway 400,-6912 2000,14000 ...          # a railway: the line
airfield "Home" ours 14400,-2400 0 900    # a side (ours or enemy), position, runway heading, length
base "Barracks" enemy 20000,22000         # base, depot or aa: a side and a position
```

`core/layout.hpp` (#202) documents the format exactly. It's the source of truth, and the parser
reports mistakes with their line numbers.

Sizes a layout doesn't give are `GroundParams` (start) values, chosen in 1b and tuned by playtest:
the width of a runway, its apron, and a military compound.

## The annotated map

`WingsOfFreedom --layout-preview out.png --layout assets/maps/test.txt` renders the layout from
above, at 1 px per 32 u by default (`--preview-scale U`).
- **The features:** colour-coded, with their names where they have one.
- **Guides:** a grid line every mile (2,304 u: 36,864 u is 16 miles), the margin washed paler,
  the battle area outlined, and the front line.
- **A legend** of every kind.

This is what the owner approves, and what `wof-texture` builds the look from.

## The look

- **Ground features** are drawn in the ground layer by `ground_view` (phase 1b): water by width,
  settlement ground, roads, track, runways and aprons, and military compounds.
- **Buildings are raised blocks** (phase 1c): small blocky 3D models with height and shadows
  (houses, a church, factories, hangars, barracks, water towers, bridge spans).
  - **In core (`core/buildings.*`):** the models, their placement (generated from the seed and
    the layout, integer-only), and their order by depth.
  - **In the front end (`game/building_sprites.*`):** baking with the planes' software baker
    (`core/raster`) on the baker thread, textures on the main thread (`src/game/CLAUDE.md`), and
    drawing by depth.
  - **Matching the ground:** how buildings stay in step with the ground, which is drawn full size
    and shrunk smoothly (to a tenth above 30,000 ft), is decided in 1c (Open questions).
- `wof-texture` builds the looks and the building models, from the approved annotated map.

## Interactions

- **Today's generated rivers are left out inside a layout's covered area.** The layout decides
  where rivers run, if anywhere. Outside the covered area they carry on as now (but see Open
  questions).
- **The farmland's road grid** doesn't run through water or settlements. It still runs through
  woods, as it does now.
- **Bridges:**
  - **Where:** wherever a layout road or railway crosses a river. A farmland grid road that
    meets a layout river gets a small bridge, as today's roads do over the generated river.
  - **Lakes and the sea:** roads don't cross them; `wof-map` routes roads around.
  - **Drawing:** a bridge is drawn over the river whatever the order in the file.
- **Draw order:** areas draw in the file's order (a town after a wood sits on it). Lines draw over
  every area, then sites over everything.
- **The front's band of trenches:** see Open questions for where it meets layout features.
- **The flak guns, the practice targets and the training range** are unchanged in phase 1.

## The method

1. **`wof-map` designs.**
   - **For a designed map:** it writes the layout file, renders its annotated map, and stops.
   - **For phase 2:** it writes the generator's rules, together with example layouts written by
     hand in `out/agents/map/`, each with its annotated map, to show what the rules would make.
     No generator code is written before the owner approves the rules.
2. **The owner approves.** The main session sends them the preview and comes back with their
   approval or changes.
3. **`wof-texture` builds the look** from the approved layout. The owner reviews shots of it in the
   pull request.

## Phases

| Phase | Issue | What |
|---|---|---|
| 1a | #202 | The layout format and parser, the annotated preview, and a test layout. Nothing changes in play. |
| 1b | #203 | The ground draws a layout's features; `--layout PATH` flies over one |
| 1c | #204 | Raised buildings |
| 2 | #205 | The generator's rules (proposed and approved), the generator, scattered civilization past the layout, and Escalation on a new layout every run |
| 3 | #206 | Designed maps for Strike missions (v0.2) |

## Edge cases

- **No layout:** the ground is exactly today's, and its golden hash doesn't change. Each layout
  gets its own golden hash once the ground draws it (1b).
- **Overlaps:** areas draw in the file's order, and lines and sites draw over them (Interactions).
- **Outside the covered rectangle:** a layout's features stop there, and the generated farmland
  (with its scattered civilization, from phase 2) carries on.
- **A bad file:** the parser lists every mistake with its line number, and the game refuses the
  layout rather than guessing.

## Acceptance

- **1a:** the parser's tests (good files, mistakes with line numbers, rounding) and the preview's
  tests pass. The test layout's preview shows every feature, each named feature with its name.
- **Later phases:** shots of the test layout show every feature drawn and every kind of building.
  The generator's layouts across seeds follow the approved rules.

## Open questions

1. **The generator's rules:** counts, sizes and spacing of settlements, how rivers wind and how
   wide, where railways and bases go. `wof-map` proposes them in phase 2.
2. **The building set:** which buildings, at what sizes, and how dense in each size of settlement.
   Phase 1c, confirmed with the owner.
3. **What carries on past the covered rectangle:** do rivers and railways run on into the endless
   farmland, or stop at its edge? Phase 2.
4. **Names:** whether settlement names show in the game (on the map or the HUD), or only in the
   preview.
5. **The front and layout features:** where the front's band of mud and trenches crosses a town,
   a river or a wood, which wins? To settle before 1b.
6. **Buildings and the ground's scale:** planes use baked size steps, but the ground shrinks
   smoothly, to a tenth above 30,000 ft. How do buildings stay in step with it? For example, finer
   steps at the ground's depth, or drawing the smallest as flat roofs. To settle in 1c.
7. **The training range:** does it fly over a layout once Escalation does (phase 2), or keep
   plain farmland?
