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
- **Campaign:** its modes, so far **Escalation** (waves that keep growing; get home to bank your
  points), and Back. Esc goes back.

## The plane screen

The hangar (`aircraft_tree.md`), with a **nation tab** across the top, above the planes and the
upgrades.

- **Nation tab:** Up from the top of either column reaches it. There, Left/Right (or a click on its
  `<` or `>` half) go through the nations (United States and Germany so far). The other nation is
  the enemy. The game remembers the choice (`settings.txt`).
- **Below it:** Up/Down move within a column; Left/Right swap between the left column (planes,
  buttons) and the upgrades, returning to where you were in each.
- **Campaign:** buying and flying as in `aircraft_tree.md`. Buttons: **Fly**, **Reset progress**,
  **Quit** (to the title). Esc goes back to the campaign modes.
- **Training** (`training.md`): every plane and upgrade free. Enter on a plane picks it; Enter on an
  upgrade fits or removes it. Buttons: **Fly** (to Training Options), **Quit**. Esc goes to the title.

## Getting back

- The pause menu has **Main menu**. In a campaign run it asks for a second press, as the run's
  points are lost. **Quit game** stays.
- After a run, Enter goes to the plane screen; R flies again.

## Developer options

`--plane`, `--training` and `--shot` skip the title. `--menu title|modes|hangar|training-hangar`
with `--shot` saves those screens.
