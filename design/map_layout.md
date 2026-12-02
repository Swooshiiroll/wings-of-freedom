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
  Escalation and quick play (phase 2). **Escalation flies over a new generated layout every run.**
- **Both make the same layout,** so everything after that (the ground, the look, the buildings)
  treats them alike.
- **The small detail is always generated from the seed:** single fields inside farmland, single
  houses inside a town, the field patterns around a village.
- **Co-op:** layouts and everything generated from them are integer-only, as the ground is now.
  So a designed file plus a seed, or a seed alone, gives every client the same map.

## What a layout covers

- **The battle area** (28,800 u, 12.5 miles square, `core/map.hpp`) **plus about 3 miles
  (6,912 u) past every edge.** So towns, rivers and railways carry on past any edge you can see
  or reach. Past an east, west or north edge you get 10 s to fly back in, about a mile.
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
| Rivers | lines with a width (u) and an optional name | a map can have none, one or several |
| Lakes | outlines | |
| Sea and coast | outlines | the coast is where the sea's outline meets land |
| Main roads | lines with a width | between the settlements; the farmland's small roads stay generated |
| Railways | lines | a fixed track width |
| Bridges | none: automatic | wherever a road or railway crosses water |
| Airfields | a point, a runway heading and length, a side and a name | |
| Bases, depots, AA sites | a point, a side and a name | |
| The front | none: as now | its trenches run along the front line, halfway up |

**Military features are on both sides:**
- **Yours, south of the front:** your home airfield in the south margin, depots, AA sites.
- **The enemy's, north of it:** airfields, bases, depots.

## The layout file

Plain text, one item a line, `#` starts a comment. Coordinates are world u: x east, y north,
with (0, 0) the battle area's south-west corner, written `x,y`. Decimals are rounded to whole u.
Names are in double quotes.

```
layout 1                                  # the format's version, first
name Test Valley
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

`core/layout.hpp` documents the format exactly. It's the source of truth, and the parser reports
mistakes with their line numbers.

## The annotated map

`WingsOfFreedom --layout-preview out.png --layout assets/maps/test.txt` renders the layout from
above, at 1 px per 32 u by default (`--preview-scale U`).
- **The features:** colour-coded, with their names.
- **Guides:** a grid line every mile, the battle area outlined, and the front line.
- **A legend** of every kind.

This is what the owner approves, and what `wof-texture` builds the look from.

## The look

- **Ground features** are drawn in the ground layer by `ground_view` (phase 1b): water by width,
  settlement ground, roads, track, runways and aprons, and military compounds.
- **Buildings are raised blocks** (phase 1c): small blocky 3D models with height and shadows
  (houses, a church, factories, hangars, barracks, water towers, bridge spans).
  - **Baking:** by the planes' software baker (`core/raster`) at the ground's size steps.
  - **Drawing:** by depth, like the planes.
  - **Placement:** generated from the seed and the layout.
- `wof-texture` builds the looks and the building models, from the approved annotated map.

## The method

1. **`wof-map` designs.** It writes the layout file (or, for phase 2, the generator's rules with
   previews from several seeds), renders the annotated map, and stops.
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
- **Overlaps:** later items in a file draw over earlier ones, so a river drawn after a town runs
  through it.
- **Outside the covered rectangle:** a layout's features stop there, and the generated farmland
  (with its scattered civilization, from phase 2) carries on.
- **A bad file:** the parser lists every mistake with its line number, and the game refuses the
  layout rather than guessing.

## Acceptance

- **1a:** the parser's tests (good files, mistakes with line numbers, rounding) and the preview's
  tests pass. The test layout's preview shows every feature with its name.
- **Later phases:** shots of the test layout show every feature drawn and every kind of building.
  The generator's previews across seeds follow the approved rules.

## Open questions

1. **The generator's rules:** counts, sizes and spacing of settlements, how rivers wind and how
   wide, where railways and bases go. `wof-map` proposes them in phase 2.
2. **The building set:** which buildings, at what sizes, and how dense in each size of settlement.
   Phase 1c, confirmed with the owner.
3. **What carries on past the covered rectangle:** do rivers and railways run on into the endless
   farmland, or stop at its edge? Phase 2.
4. **Names:** whether settlement names show in the game (on the map or the HUD), or only in the
   preview.
