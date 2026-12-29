# The jet panel

The F-22A's own glass-cockpit dashboard (`aircraft_tree.md`), agreed with the owner on 2026-11-30
from mock-up pictures. The XF-77 Starling has its own panel (`starling_panel.md`). The pre-war panel
(`dashboard.md`) is unchanged.

## Style

The same size (480 x 80, one panel pixel per world pixel), message strip along the bottom and
damage diagram on the right as the pre-war panel, and **the pre-war panel's materials** (owner:
"fit the theme and style of the game"): olive drab, brass-framed black faces, cream and amber
lettering, drum counters and a runway lamp. It reads knots and feet; the **Units** setting doesn't
change a plane's gauges.

## Layout

```
 [warnings] [engines] [ radar  ] [........ heading tape ........] [att.] [ time  ] [        ]
 [        ] [ L   R ] [ square ] [speed] [ targeting ] [ alt ]   [ and ] [ flown ] [ damage ]
 [        ] [ fuel  ] [        ] [     ] [  (centre) ] [     ]   [slip ] [ rnwy  ] [  PILOT ]
 [______________________________ message strip _______________________________]
```

| Screen | Shows |
|---|---|
| Warnings | Words, worst first, in red: GOING DOWN, ENG L/R FIRE, ENG L/R OUT, STALL, OWN BLAST; in amber: FUEL LEAK, FUEL LOW, EDGE. Empty when all is well |
| Engines | For each engine, a thrust bar and a health bar with its percentage; the fuel bar and percentage; the 20 mm rounds on drums |
| Radar | Below |
| Heading tape | Numbered every 30°, N E S W, the heading boxed in the middle |
| Speed | A tape in **knots**, the speed boxed; **Mach** under it (sound is 761 mph at sea level, 660 mph from 36,089 ft) |
| Targeting | Dead centre, under your plane: the pre-war gauge's turn and climb lines, range, LEAD, AUTO, the hit cue, and LEAD OFF when the aid is off |
| Altitude | A tape in feet (marked in thousands), the height boxed; the climb rate under it in thousands of feet a minute |
| Attitude | A narrow artificial horizon (bank and pitch), with the turn needle and slip ball under it |
| Clocks | Time of day, time flown, and the runway: **green** OPEN, **yellow** closed with an SOS to call, **red** closed with it used |
| Damage | The pre-war panel's top-view diagram and PILOT light |

## Radar

- **Square, north up**, your plane in the middle pointing your heading.
- **Shows:** enemy fighters (red squares) and bombers (red crosses), each marked higher, lower or
  level (within 20 u, 1,000 ft), the targeting aid's enemy boxed; your SOS escort (blue, #461) until it
  turns for home; teammates (green); the battle area's edges (amber dashes); your runway (a house, held near the
  scope's foot when it's further off). Training's drones show as enemy fighters.
- **No flak** (owner).
- **Range:** 2, 5 or 12 miles from you to the side of the square, stepped with **V** (rebindable).
  Every flight starts on 5.
- The turning sweep line is decoration: the marks always show where the planes are now.
- `src/core/radar.*` reads the world into the picture; each player will have their own in co-op.

The off-screen enemy arrows stay (owner).

## Damage

The same marks and levels as the pre-war panel (`dashboard.md`, Cockpit damage), on the jet's
screens:

- **In flight:** cracked glass on a screen, one instrument to a screen (the warnings are never
  cracked), and bullet holes and torn patches between the screens. A cracked screen also glitches:
  its picture tears sideways and leaves faint copies; at the next level it cuts out for moments; at
  the worst it can freeze on an old reading, the radar on an old picture.
- **Shot down:** every screen is cracked and breaks like the broken-LCD message strip (torn,
  doubled, flickering, with dead patches and noise), and the strip still says what happened.

## Art

`assets/dashboard_jet/` holds a PNG per part and `layout.txt`, as `assets/dashboard/` does; files
of the same names in `custom/dashboard_jet/` take their place. The frames, labels and panel are
pictures; the game draws what's inside the screens. The layered PSD converts with
`tools/dashboard-art/convert.ps1 design.psd -To dashboard_jet`. The cracks and holes are the shared
`assets/damage/`.

`src/core/jet_panel.cpp` paints it; `PlaneType::panel` says which planes use it.

## Open questions

1. After playtest: the radar's symbol sizes, the tapes' spacing and the warning wording.
2. Later jets (the Cold War and after): whether they share this panel. The XF-77 Starling got its
   own (`starling_panel.md`).
