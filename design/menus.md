# Screens: the title and the plane screen

Agreed with the owner on 2026-11-29.

```
TITLE ──► Campaign ──► CAMPAIGN (Escalation) ──► PLANE SCREEN ──► flight
      ├─► Multiplayer (in-development): darkened, can't be chosen
      ├─► Training ──► PLANE SCREEN (all free) ──► TRAINING OPTIONS ──► range
      ├─► Options ──► the options and controls pages
      └─► Exit
```

- **Title:** a plain dark screen (an animated opener comes later) with **Campaign**,
  **Multiplayer (in-development)**, **Training**, **Options** and **Exit**. Up/Down and Enter, or
  the mouse. Esc does nothing here; only Exit quits.
- **Campaign:** its modes, so far **Escalation** (waves that keep growing; land at base to bank your
  points, `base.md`), and Back. Esc goes back.

## The plane screen

The hangar (`aircraft_tree.md`), with a **nation tab** across the top, above the planes and the
upgrades.

- **Nation tab:** Up from the top of either column reaches it (through the page tabs, when shown).
  There, Left/Right (or a click on its `<` or `>` half) go through the playable nations (United
  States and Germany so far; the UK once its planes are in). The enemy comes from the other side
  (`aircraft_roster.md`). The game remembers the choice (`settings.txt`).
- **Page tabs** (`aircraft_roster.md`): under the nation tab, when the nation's planes span more
  than one of 1931-39, 1940-42 and 1943-45 (none does yet). Up/Down move between the nation row,
  the page row and the list; Left/Right or a click flip pages. Empty pages are hidden.
- **A code** (owner, 2026-11-30): typing **RAPTOR** here, in either case and with no time limit,
  unlocks the secret plane (`aircraft_tree.md`). A wrong letter or any other key starts over. The
  letters keep their usual jobs while you type (A moves left).
- **Below it:** Up/Down move within a column; Left/Right swap between the left column (planes,
  buttons) and the upgrades, returning to where you were in each.
- **Campaign:** buying and flying as in `aircraft_tree.md`. Buttons: **Fly**, **Reset progress**,
  **Quit** (to the title). Esc goes back to the campaign modes.
- **Training** (`training.md`): every plane and upgrade free. Enter on a plane picks it and moves the
  cursor to Fly, as in the campaign; Enter on an upgrade fits or removes it. Buttons: **Fly** (to
  Training Options), **Quit**. Esc goes to the title.

## Getting back

- The pause menu has **Main menu**. In a campaign run it asks for a second press, as the run's
  unbanked
  points are lost. **Quit game** stays.
- **At base** (`base.md`) the panel has Take off, Shop and Stand down. Esc doesn't close it.
- After a run, Enter goes to the plane screen; R flies again.

## Options, Display

Agreed with the owner on 2026-11-29. **Options** has **Display...**, from the title and the pause
menu.

| Row | Choices (default first) |
|---|---|
| Zoom | Medium, Far, Close |
| Fullscreen | Off, On. Remembered; F11 changes the same setting |
| Units | Nation, Imperial, Metric: arrows and banners (gauges keep theirs) |
| Frame rate | Off, On: a small `60 FPS` at the top right |
| VSync | On, Off. Off stops at 240 frames a second |
| Needle wag | On, Off: the dashboard's needles lag, swing past and sway (`dashboard.md`) |

**Zoom** is the play area only: the world, planes, effects, target arrows and brackets. The
dashboard, menus and messages stay as they are. It moves in whole pixel steps, so everything
stays crisp:

| Level | 1080p fullscreen | World seen | 1080p window (3x) |
|---|---|---|---|
| Close | 4x | the 480x270 view's | 3x |
| **Medium** | 3x | a third more each way | 2x |
| Far | 2x | twice as much each way | 1x |

Medium and Far are one and two steps out from the screen's normal scale, never below 1x.
**+** and **-** (the `=` and `-` keys, and the keypad's) change it in flight, rebindable on the
Controls page.

## Developer options

`--plane`, `--training` and `--shot` skip the title. `--menu title|modes|hangar|training-hangar`
with `--shot` saves those screens (`--menu display` for Display, over the flight). `--zoom
close|medium|far` sets the play area; a shot is composed as on a 1080p screen.
