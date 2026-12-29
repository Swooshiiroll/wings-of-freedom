# The XF-77 Starling's cockpit panel

The XF-77 Starling's own cockpit (`planes/xwing.md`): the game's second glass/CRT panel, beside
the F-22A's (`jet_panel.md`). **Agreed with the owner on 2026-12-28** from a mock-up: the Starling
gets its own panel rather than sharing the F-22A's, in a **darker, more science-fiction** style.
The pre-war panel (`dashboard.md`) is unchanged.

## Style

The same 480 x 82 panel, one panel pixel per world pixel, the same message strip along the bottom
and the damage diagram on the right as the other panels. **Dark gunmetal and steel instead of
olive and brass:** a charcoal panel with a cream-over-red livery stripe along its top edge, chamfered
steel bezels, and black CRT screens in amber and red. The panel is original pixel art drawn by
`tools/dashboard-art/starling_panel.py` (see Art).

## Layout

```
 [warnings][engines][ round ][heading tape][speed][target][alt][horizon][clocks][        ]
 [        ][ L  R  ][ radar ][            ][dial ][  CRT   ][dial][ turn  ][XF-77 ][ damage ]
 [        ][fuel/L-7]       [            ][     ][        ][    ][ slip  ][STARLING]        ]
 [_______________________________ message strip _________________________________________]
```

| Screen | Shows |
|---|---|
| Warnings (`caution_face`) | The same cautions and tones as the F-22A's (worst first), under a `CAUTION` heading |
| Engines (`engine_face`) | L and R thrust bars and health bars with their percentages; the fuel bar and percentage; the L-7's **four charge cells**, one a cannon, and its total rounds |
| Radar (`radar_face`) | A **round green-amber scope**: the same north-up picture as the jet's (enemies, bombers, escort, teammates, battle-area edges, runway, you, range) |
| Heading (`heading_face`) | The same heading tape: numbered every 30°, the boxed value in the middle |
| Speed (`speed_face`) | A **round dial**, 0-800 knots, with a digital knots window and Mach under it |
| Target (`target_face`) | The same lead-computing CRT: turn and climb lead lines, range, LEAD/AUTO, the hit cue |
| Altitude (`alt_face`) | A **round dial**, 0-70,000 ft, with a digital feet window and climb under it |
| Horizon (`horizon_face`) | A **round attitude indicator** with the turn needle and slip ball under it |
| Clocks (`clocks_face`) | Time of day, time flown, the runway lamp and word, and the `XF-77 STARLING` plate |
| Damage (`damage_background`) | The same top-view wireframe of the plane and PILOT light as the other panels |

- **The round radar** keeps the jet's picture and range key (V): 2, 5 or 12 miles, every flight on
  5. Its sweep is amber; the blips keep their colours (enemies red, escort blue, teammates green).
- **The laser readout:** the four cells are one per L-7 cannon (each 8 x 3 pixels, the share of
  its 200 rounds), and the three-digit total sits beside the `L-7` label. The cells stay lit at
  power-on, like the jet's ammunition counter.
- **The speed and altitude dials** are in knots and feet, as the jet's tapes are; the Units setting
  doesn't change a plane's gauges.

## Damage

It is a glass panel like the F-22A's, so it uses the same rules (`dashboard.md`, Cockpit damage;
`jet_panel.md`, Damage):

- **In flight:** a cracked face glitches (tearing, faint copies, cutting out, a dead patch), and the
  other faces take bullet holes and tears in the gaps.
- **Shot down:** every face breaks like the jet's, the message strip breaks, and the runway lamp
  goes out.
- **No needle wag:** the glass panel has no needles that wag.
- The faces are the same names and places as the jet's, so the shared crack and hole maps
  (`core/cockpit_damage.cpp`) land correctly: cracks can hit the speed, altitude, heading,
  horizon, target, engine/fuel/laser, clock and radar faces.

## Art

`assets/dashboard_starling/` holds one PNG per part and `layout.txt`, with the same part names and
face places as `assets/dashboard_jet/` (its runway lamps sit 4 px higher, beside the Starling's
RWY label); files of the same names in `custom/dashboard_starling/` take their place.
`tools/dashboard-art/starling_panel.py` draws the whole set (our own art, in Pillow;
`tools/CLAUDE.md`). The frames, static labels, dial faces, ticks, digital-window frames, the round
radar bezel and the `XF-77 STARLING` plate are in the pictures; the game draws the readings, needles,
bars, sweep and blips, radar picture, damage and cracks.

## Code

- `PanelKind::Starling` (`core/planes.hpp`); the XF-77's row says it. `glass_panel(panel)` is true
  for `Jet` and `Starling`: the shared glass-panel rules (no needle wag, cracks, cut-outs, radar).
- `paint_starling_panel` (`core/jet_panel.cpp`) paints it; `paint_panel` chooses it by `s.panel`.
- `DashboardView` loads `dashboard_starling` (`game/dashboard_view.cpp`).
- `panel_state` (`game/main.cpp`) labels the XF-77's ammunition `L-7` and `guns_text`
  (`game/hangar_view.cpp`) its hangar guns `4 x L-7`, through `gun_display_label` (`core/units.hpp`).
- Power-on: the speed and altitude dials count up from zero, and the engine and fuel bars rise, as
  on the jet panel (`dashboard.md`, Power-on); the laser cells stay lit.

## Tests

`tests/test_starling_panel.cpp`: the art is all shipped and fits the panel; only the two secret
planes fly glass panels; each reading changes only its own screen; the round radar's blip colours;
the four L-7 cells and total; damage cracks only the face it is on, and every face breaks when shot
down; the dials always show a number; power-on; the runway lamp goes out. The panel-kind, crack and
no-wag rules are also checked in `test_jet_panel.cpp`, `test_cockpit_damage.cpp` and
`test_needle_wag.cpp`.

## Open questions

1. After the owner's listen and playtest: whether the radar sweep or the dial's labels want
   adjusting by eye.
2. Whether the owner wants to paint a PSD for this panel later; `starling_panel.py` is a stand-in
   for that.
