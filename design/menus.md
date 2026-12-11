# Screens: the title and the plane screen

Agreed with the owner on 2026-11-29.

```
TITLE ──► Campaign ──► SAVE SLOTS ──► CAMPAIGN (Escalation) ──► PLANE SCREEN ──► flight
      ├─► Multiplayer (in-development): darkened, can't be chosen
      ├─► Training ──► PLANE SCREEN (all free; Rules: TRAINING OPTIONS) ──► range
      ├─► Options ──► the options and controls pages
      └─► Exit
```

- **Title:** a plain dark screen (an animated opener comes later) with **Campaign**,
  **Multiplayer (in-development)**, **Training**, **Options** and **Exit**. Up/Down and Enter, or
  the mouse. Esc does nothing here; only Exit quits. The game's full version is in the bottom left
  corner (`saves.md`, Versions).
- **Save slots** (`saves.md`, #268): Campaign opens the list of save slots, each a named file in the
  game directory. Choose one (or make one with the + NEW SLOT row) to go on; Esc returns to the
  title, as does its Back button. Nothing is lit when the list opens, and its buttons (Play,
  Rename, Copy, Delete; Back always works) are grey
  until a slot is, including when you come back to it from the modes. Keys: Up/Down pick a row,
  Left/Right a button, Enter presses it (or makes a slot on + NEW SLOT); the buttons have no
  letter shortcuts (W/A/S/D move as in the other menus). The mouse clears what the keys lit; a
  click lights a slot, a button lights only under the pointer, and a double click on a slot
  plays it. Names are typed with the keyboard.
- **Campaign:** its modes, so far **Escalation** (waves that keep growing; land at base to bank your
  points, `base.md`), and Back. Back and Esc return to the slot list.

## The plane screen

The hangar (`aircraft_tree.md`), with a **nation tab** across the top, above the planes; the
highlighted plane's stats beside them. A plane's upgrades are on its **fitting screen**
(`hangar_parts.md`, #262).

- **Nation tab:** Up from the top of the list reaches it (through the page tabs, when shown).
  There, Left/Right (or a click on its `<` or `>` half) go through the playable nations (United
  States, Germany and the United Kingdom). The enemy comes from the other side
  (`aircraft_roster.md`). The game remembers the choice (`settings.txt`).
- **Page tabs** (`aircraft_roster.md`): under the nation tab, when the nation's planes span more
  than one of 1931-39, 1940-42 and 1943-45 (none does yet). Up/Down move between the nation row,
  the page row and the list; Left/Right or a click flip pages. Empty pages are hidden.
- **A code** (owner, 2026-11-30): typing **RAPTOR** here, in either case and with no time limit,
  unlocks the secret plane (`aircraft_tree.md`). A wrong letter or any other key starts over. The
  letters keep their usual jobs while you type (A moves left).
- **Below it:** Up/Down move through the list (planes, then buttons). Enter on a plane you own, or
  buying one, makes it the one you fly and opens its fitting screen (owner, 2026-12-06); back from
  it, the cursor is on Fly.
- **The fitting screen:** the plane's parts down the left, ending in **Back**; the highlighted
  part's fits on the right. Up/Down move within a column, Left/Right between the parts and the
  fits, Enter buys or fits (`hangar_parts.md`). Esc, or Back, returns to where it was opened: the
  plane screen, the base panel or Training Options. The mouse reaches all of it.
- **Campaign:** buying and flying as in `aircraft_tree.md`. Buttons: **Fly**, **Reset progress**,
  **Quit** (to the title). Esc goes back to the campaign modes. What it buys or banks is saved in the
  save slot chosen (`saves.md`).
- **Training** (`training.md`): every plane and fit free. Enter on a plane picks it and opens its
  fitting screen, as in the campaign. Buttons: **Fly** (flies
  the range at once), **Rules** (Training Options, the range's set-up; Back returns here), **Quit**
  (owner, 2026-12-03, #234: Rules sits where the campaign has Reset progress, and replaced the
  Training Options step before every flight; it opens on the first setting, and its Fly row still
  flies). Esc goes to the title.

## Getting back

- The pause menu has **Main menu**. In a campaign run it asks for a second press, as the run's
  unbanked
  points are lost. **Quit game** stays.
- **At base** (`base.md`) the panel has Take off, Shop and Stand down. Esc doesn't close it.
- **After a run** (owner, 2026-12-03, #234), the end screen has a menu under the summary (or
  under FLIGHT OVER in training): **Fly again**, **Hangar** (the plane screen; training's, in
  training), **Options**, **Main menu** and **Quit game**. Up/Down (or W/S), Enter and the mouse;
  the first row is lit as it comes up. No shortcut keys: Esc and R do nothing there, and the window
  losing focus doesn't pause it. Main menu and Quit act at once, as the run is already over.
  Options' Back returns to it. Hangar is left out of a developer's `--plane` run, which didn't come
  from the plane screen. `--menu end` shoots it (always with Hangar, to show the whole menu).

## Options, Display

Agreed with the owner on 2026-11-29. **Options** has **Display...**, from the title, the pause
menu and the end menu.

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

`--plane`, `--training` and `--shot` skip the title. `--menu
title|slots|modes|hangar|training-hangar` with `--shot` saves those screens (`--menu display` for
Display, over the flight); `slots` shows a sample list (nothing lit), `slots-pick` the same with a
slot lit, and `slots-name`, `slots-older`, `slots-newer` and `slots-delete` open that dialog over
it (lighting the slot the dialog is about). `--zoom close|medium|far` sets the play
area; a shot is composed as on a 1080p screen. `--game-dir DIR` keeps the save slots and
`settings.txt` in DIR instead of the game directory.
