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

The panel is **pixel art at the game's own scale** (owner, 2026-11-28): 480 x 80, one panel pixel
per world pixel, in the owner's layout. One design for both nations, whose German dial numbers
are separate parts.

```
 [clock]   STL  ENG  FUEL   [ .30 0500 ]                         (climb) (pitch)  [        ]
           EDGE DWN  BLST                  (AIRSPD)(TARGET)(ALTIM)                [ damage ]
 [compass]  (oil)  (fuel)   [BOMBS ......]         (rpm)           (turnbank)     [  PILOT ]
 [____________________________________ message strip ___________________________________]
```

- The targeting dial is dead centre, under your plane. One size; a wider screen gets the panel
  centred, its colour running out to the sides.
- **Files:** `assets/dashboard/` beside the game: a PNG per part and `layout.txt` (each part's
  place and main colour). Files of the same names in `custom/dashboard/` take their place
  (updates leave that folder alone).
- **The design file:** a layered 480 x 80 PSD, one group per instrument.
  `tools/dashboard-art/convert.ps1 design.psd` turns it into those files.
- **Used as painted:** faces, numbers, labels, boxes, lights and the turn ball.
- **Drawn by the game:** needles and hands (pixel lines: their layer gives the colour and the
  reach, two pixels wide for a broad one), the compass card (ticks and letters in their layers'
  colours), and in the pixel font the message, targeting range, gun labels and ammunition
  figures; the damage diagram.
- `src/core/dashboard_art.*` paints the panel onto a canvas (so every platform shows the same
  pixels); `src/game/dashboard_view` loads the files and shows it.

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
| Lamps | STL (stall), ENG (an engine stopped), FUEL (below 15%), EDGE (near or past the battle area's edge), DWN (going down), BLST (your own bomb caught you) |
| Damage | a top-view wireframe of your plane, from its model: parts shading with what's left of them from green through yellow and orange to red (owner, 2026-11-29), destroyed parts turned grey, the body filled with the fuselage's colour; a PILOT light shows your wounds |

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

Going down and "enemy down" say how (owner, 2026-11-28): ENGINE SHOT OUT, LEFT or RIGHT WING SHOT
OFF, TAIL SHOT OFF, PILOT KILLED; an enemy lost without falling says COLLISION or CRASHED.

## Open questions

1. Later eras (WWII, Korea, Vietnam, Cold War): their panel styles and instruments (gyro horizon,
   radar, gunsight?).
2. Whether Germany gets its own panel art again (the first pixel-art panel was RLM grey).
3. Bombers, when they can be flown: a second set of engine gauges is ready; crew positions are not.
