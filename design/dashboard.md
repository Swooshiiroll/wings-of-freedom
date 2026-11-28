# The cockpit dashboard

Gauges and indicators on an instrument panel across the bottom of the screen. Agreed with the owner
on 2026-11-27; it replaces v0.1's temporary text readout and pitch ladder.

## Styles follow the era

Every era of aircraft gets its own panel style and its own set of instruments (owner). v0.1 has the
**pre-war** panels, one per nation:

| Nation | Panel | Units |
|---|---|---|
| US | olive drab, brass-rimmed black dials | mph, feet, thousands of ft/min |
| Germany | the same art with German dial numbers; the rifle guns labelled 7.9 | km/h, metres, m/s |

A plane's gauges always read its nation's units. The **Units** setting only changes the enemy
arrows, wave banners and other text: **Nation** (default), **Imperial** or **Metric**.

## Layout and art

The panel is drawn from **the owner's art** (2026-11-28) at the window's own resolution; the
world above stays pixel art. The art is a 1920 x 320 design (four art pixels to a view pixel),
one design for both nations, whose German dial numbers are separate parts.

```
 [clock]   STALL ENGINE FUEL   [ .30  0500 ]                        (climb) (pitch)  [        ]
           EDGE  DOWN   BLAST                  (AIRSPD)(TARGET)(ALTIM)               [ damage ]
 [compass]  (oil)  (fuel)      [BOMBS oooooo]         (rpm)             (turnbank)  [        ]
 [______________________________________ message strip _________________________________]
```

- The targeting dial is dead centre, under your plane; the bomb lights sit in a row after BOMBS.
- **Dashboard size** (a setting): **Medium 80 px** of the 270-row screen (default, the art's own
  size), **Small 64** (80%, the panel's colour at the sides), **Large 96** (120%; for now its ends
  fall off screen, until the owner draws a large one). A wider screen gets the panel centred.
- **Files:** `assets/dashboard/` beside the game: a PNG per part and `layout.txt`. Files of the
  same names in `custom/dashboard/` take their place (updates leave that folder alone).
- **Making the files:** `tools/dashboard-art/convert.ps1 design.psd` turns a layered design (one
  group per instrument, layers named as the parts) into them. Parts turn about the middle of
  their dial's `_face`; draw needles pointing up.
- **Drawn by the game:** the message and the targeting range (pixel font), the gun labels, the
  ammunition digits (from the art's digit strip) and the damage wireframe.
- `src/core/dashboard_art.*` reads the layout and works out what shows where; `src/game/dashboard_view`
  draws it. `--panel 96|80|64` and `--units` set a screenshot up.

## Instruments (pre-war)

| Instrument | Shows |
|---|---|
| Airspeed | 0-300 mph, or 0-500 km/h |
| Altimeter | long needle: hundreds (once round per 1,000); short needle: thousands (once round at 30,000 ft or 10,000 m) |
| Compass | a card turning under the top mark: north (the enemy), south (home) |
| Turn-and-bank | needle: turn rate (full at 120°/s); ball: centred, thrown off in a stall or a spin |
| Climb | what the altimeter is doing (owner). Zero at 9 o'clock; tight near zero, wide at the ends, where it stops (160,000 ft/min or 800 m/s), as dives are very fast |
| Pitch | -40° to +40°, level at 3 o'clock, the Assisted auto-leveling zone marked |
| Tachometer | 600-2,400 rpm with the throttle, 0 with the engine out; a second needle on twins |
| Fuel | empty to full |
| Oil pressure | falls with engine damage, flutters when critical; a needle per engine |
| Clock | main hands: the computer's time of day; inner dial: time since the run started (owner) |
| Ammunition | drum counters per gun type (owner) |
| Bombs | a lamp per bomb still on the rack |
| Lamps | STALL, ENGINE, FUEL (below 15%), EDGE, DOWN, BLAST (your own bomb caught you) |
| Damage | a top-view wireframe of your plane, from its model: parts coloured by stage (green, yellow, orange, red), destroyed parts gone, the pilot marked |

**No radar:** 1930s fighters had none (owner).

## The targeting gauge (an aid, not a period instrument)

Unrealistic but helpful (owner, 2026-11-28): **Options → Targeting gauge**, On by default. A
big dial in the middle of the panel, under your plane.

- **Needles:** a vertical one says turn left or right, a level one climb or dive; both on the
  centre ring means lined up. They're spread out near the middle (full at 45° of turn, 20° of
  pitch), and park at the ends with no enemy.
- **Range** across the ground under them, in the panel's units.
- **Lead:** out of your guns' reach it points at the plane; in reach (LEAD) it points where the
  plane will be when a round gets there, allowing for your first gun's speed.
- **Would hit:** the rim turns green when firing now would hit, under your height rule.
- **Lock:** the enemy plane (fighter, escort or bomber) nearest your nose, kept until it's down or
  gone; **T** (rebindable) moves to the next one outwards from your nose.
- **On screen:** corner brackets round it; when it's off screen, its edge arrow is white.
- Off, its place on the panel is left empty and there are no brackets. It never steers your plane.
- `src/core/targeting.*` does the sums; each player will have their own lock in co-op.

## The message strip

Loudest first: the edge countdown, your own blast, going down, the area edge, a new wave or "enemy
down" while it lasts, and otherwise the wave, kills, your aim and auto-leveling.

## Open questions

1. Later eras (WWII, Korea, Vietnam, Cold War): their panel styles and instruments (gyro horizon,
   radar, gunsight?).
2. Whether Germany gets its own panel art again (the first pixel-art panel was RLM grey).
3. A large (96 px) design of its own.
4. Bombers, when they can be flown: a second set of engine gauges is ready; crew positions are not.
