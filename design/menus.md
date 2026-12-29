# Screens: the title and the plane screen

Agreed with the owner on 2026-11-29; reordered on 2026-12-09 (#310): saves first, then
everything you do inside one.

```
TITLE ──► Singleplayer ──► SAVE SELECTION ──► SINGLEPLAYER MENU
      │                                        ├─► Campaign ──► CAMPAIGN MENU (Escalation)
      │                                        │                  ──► PLANE SCREEN ──► flight
      │                                        ├─► Training ──► PLANE SCREEN (the save's own
      │                                        │      planes and fits; Rules: TRAINING OPTIONS)
      │                                        │      ──► range
      │                                        ├─► Hangar ──► the showcase (paint_unlocks.md)
      │                                        ├─► Options
      │                                        └─► Quit ──► TITLE
      ├─► Multiplayer ──► its screens (`multiplayer.md`, The screens)
      ├─► Options ──► the options and controls pages
      └─► Quit
```

- **Title:** a plain dark screen (an animated opener comes later) with **Singleplayer**,
  **Multiplayer**, **Options** and **Quit**. Multiplayer was greyed out (owner, 2026-12-09) until
  its menus came with phase 1 (`multiplayer.md`, #338). Up/Down and Enter, or the mouse. Esc does nothing here; only Quit quits. The game's full version is in the bottom left corner (`saves.md`, Versions).
- **Save Selection** (`saves.md`, #268): Singleplayer opens the list of save slots, each a named
  file in the game directory. Choose one (or make one with the + NEW SLOT row) to go on; Esc and
  its Back button return to the title. Nothing is lit when the list opens, and its buttons (Play,
  Rename, Copy, Delete; Back always works) are grey until a slot is, including when you come back
  to it from the Singleplayer Menu (#296). Keys: Up/Down pick a row, Left/Right a button, Enter
  presses it (or makes a slot on + NEW SLOT); the buttons have no letter shortcuts (W/A/S/D move as
  in the other menus). The mouse clears what the keys lit; a click lights a slot, a button lights
  only under the pointer, and a double click on a slot plays it. Names are typed with the keyboard
  (Text boxes, below).
- **Singleplayer Menu** (#310): **Campaign**, **Training**, **Hangar**, **Options** and **Quit**,
  all inside the save chosen. Quit goes to the title; Esc goes back to Save Selection.
- **Campaign Menu:** its modes, so far **Escalation** (waves that keep growing; land at base to
  bank your points, `base.md`), and Back. Back and Esc return to the Singleplayer Menu.
- **Hangar:** the showcase of the save's planes and their paint looks (`paint_unlocks.md`). Esc
  returns to the Singleplayer Menu.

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
  unlocks the F-22A Raptor's row on the US tab (`aircraft_tree.md`); typing **XWING** unlocks the
  XF-77 Starling's row beside it (the code keeps its original XWING spelling). Each code is its
  own, so RAPTOR doesn't unlock the XF-77 Starling, nor the other way. A wrong letter or any other
  key starts over. The letters keep their usual jobs while you
  type (A moves left, W moves up). On a pad, with Select held, the sequences are in `controller.md`.
- **Below it:** Up/Down move through the list (planes, then buttons). Enter on a plane you own, or
  buying one, makes it the one you fly and opens its fitting screen (owner, 2026-12-06); back from
  it, the cursor is on Fly. Right on a plane you own does the same as Enter (owner, 2026-12-09,
  #298; in training, on any plane); on a plane to buy, or either secret plane, it does nothing.
- **The fitting screen:** the plane's parts down the left, ending in **Back**; the highlighted
  part's fits on the right. Up/Down move within a column, Left/Right between the parts and the
  fits, Enter buys and fits, or fits an owned one (`hangar_parts.md`, #414). Esc, or Back,
  returns to where it was opened: the plane screen, the base panel or Training Options. Opened
  from the plane screen, Left on the parts (or on Back) returns too, the cursor on the plane rather
  than Fly (#298). The mouse reaches all of it.
- **Campaign:** buying and flying as in `aircraft_tree.md`. Buttons: **Fly**, **Rules** (the save
  slot's GAME RULES, #361, `bots_and_rules.md`), **Reset progress**, **Quit** (to the Singleplayer
  Menu, #310). Esc goes back to the Campaign Menu. What it buys or banks is saved in the
  save slot chosen (`saves.md`).
- **Training** (`training.md`): inside the save, only the planes you own there and the fits you've
  bought for them (owner, 2026-12-09, #310), free to choose among; nothing you choose changes the
  save. Enter on a plane picks it and opens its fitting screen, as in the campaign. Buttons: **Fly** (flies
  the range at once), **Rules** (Training Options, the range's set-up; Back returns here), **Quit**
  (owner, 2026-12-03, #234: Rules sits where the campaign has Reset progress, and replaced the
  Training Options step before every flight; it opens on the first setting, and its Fly row still
  flies). Esc goes to the Singleplayer Menu.

## Getting back

- The pause menu has **Main menu**, which returns to the Singleplayer Menu of the save (#310). In a
  campaign run it asks for a second press, as the run's unbanked points are lost. **Quit game**
  stays.
- **At base** (`base.md`) the panel has Take off, Shop and Stand down. Esc doesn't close it.
- **After a run** (owner, 2026-12-03, #234), the end screen has a menu under the summary (or
  under FLIGHT OVER in training): **Fly again**, **Hangar** (the plane screen; training's, in
  training), **Options**, **Main menu** (the Singleplayer Menu, #310) and **Quit game**. Up/Down (or W/S), Enter and the mouse;
  the first row is lit as it comes up. No shortcut keys: Esc and R do nothing there, and the window
  losing focus doesn't pause it. Main menu and Quit act at once, as the run is already over.
  Options' Back returns to it. Hangar is left out of a developer's `--plane` run, which didn't come
  from the plane screen. `--menu end` shoots it (always with Hangar, to show the whole menu).
  **The stats and the menu are one window** (owner, 2026-12-13, #348): the run's summary (or
  training's FLIGHT OVER line) on top, a thin divider, then the menu, all on one dark panel. The menu's
  rows stay at the bottom of the play area where they were, and the window grows upward from them, 10 px
  a stats row (`core/summary_layout`). If the stats are taller than the room above the menu (112 px at
  the smallest view, 480x270; 130 at a view 288 high), the blank lines between blocks go one at a time,
  and only if that isn't enough each unlock notice goes on one line (`paint_unlocks.md`). The window is
  as wide as the menu's panel (340 px), wider only for a long one-line notice.

## Text boxes

The boxes you type in: a save slot's and a co-op save's name (`saves.md`, `coop_saves.md`), and in
Multiplayer the pilot name, Join's address, both password boxes, the port, ADD IP, and a saved
server's name and address (`multiplayer.md`). Text goes in and comes off at the end; there's no
moving the cursor or selecting part of it. Copy and paste (#456; owner, 2026-12-23):

- **Ctrl+V** adds the clipboard's text at the end. **Ctrl+C** copies the whole box, and **Ctrl+X**
  cuts it.
- **Ctrl+A** highlights the whole box: the next key typed or paste replaces it, and Backspace or
  Delete clears it. An arrow, Tab, Home, End, Page Up or Down, Enter, Esc, a click or moving to
  another box drops the highlight, for good.
- **Passwords** are pasted in but never copied out (owner): Ctrl+C and Ctrl+X do nothing there.
- A paste is the clipboard's first line with text on it, without the spaces around it, kept to
  what the box allows, up to its length. The port takes a paste of digits only, or none of it. When
  nothing fits, the box and its highlight stay.
- An empty box copies nothing, so the clipboard keeps what it had.

## Options

Grouped with the owner on 2026-12-13 (#358). **Options**, from the title, the pause menu and the
end menu, has five rows:

1. **Display...** (below).
2. **Audio...**: the volumes and the sound board (below, #210).
3. **Controls...**: the keys and the pad, on two tabs (below).
4. **Gameplay...**: the Gameplay settings page (below).
5. **Back**.

Back from any of its pages returns to Options on that page's row.

### Gameplay settings

The settings that change how the game plays, under the owner's names. Each row keeps its old
value, hint and `settings.txt` key (the Targeting Aid's hint names its height chevrons since
#394).

| Row (was) | Choices (default first) |
|---|---|
| Auto-Leveling (Auto-leveling) | On, Assisted, Assist + Glide, Off; Joystick Rel. too with a pad (`controller.md`) |
| Aiming Tolerance (Your gun aim) | Loose, Tight, Auto-aim (Forgiving and Strict before #361) |
| Targeting Aid | On, Off (the gauge, its bracket and the height chevrons, #394) |
| Target Assistance (Auto-targeting) | Off, Slight, Hard; fixed while the Targeting Aid is off |
| Cockpit Damage | Full, Looks only, Off |
| Navigation Tips (new) | On, Off |
| Kill Feed (new, #469) | On, Off (multiplayer's, `kill_feed.md`) |

(#361, `bots_and_rules.md`: Enemy Aim and Collisions left this page for each save slot's GAME
RULES; settings.txt keeps their keys, which a slot from before them reads once.)

- **The new names are used everywhere,** these docs too. Aiming Tolerance, the Targeting Aid and
  Target Assistance change only here: their buttons went with #433 (`controller.md`).
- **Navigation Tips Off** hides the key-prompt lines along the bottom of the menu screens: the
  title and its menus, the hangar, the fitting screen, the Hangar (PAINT), the multiplayer screens
  and every menu page (the pause menu, Options and its pages, Training Options and the base). A
  highlighted row's hint that only names keys goes too (the hangar's `LEFT/RIGHT: CHOOSE YOUR
  NATION`, a Back row's). A row's own hint stays: what a setting does, a plane's price or state, a
  binding's wait. The slot list has no bottom line; its dialogs keep their `ENTER: OK   ESC:
  CANCEL`, as the dialog's buttons. It's saved as `navigation_tips = on|off` in `settings.txt`; a
  file without it reads On.

### Audio

Settled with the owner on 2026-12-19 (#210, `sound.md`).

| Row | Choices (default first) |
|---|---|
| Master | A 10-block bar, `< ■■■■■■■■■■ >`: 0 to 100% in steps of 10. Default 100 |
| Effects | The same. Default 100 |
| &nbsp;&nbsp;Engines | The same, indented: a share of Effects (owner, 2026-12-19, #407; `sound.md`, Type volumes). Default 100 |
| &nbsp;&nbsp;Guns | The same: gunfire, hits and near misses (#408) |
| &nbsp;&nbsp;Explosions | The same: bombs, crashes, collisions and flak (#409) |
| &nbsp;&nbsp;Wind & Cues | The same: the wind when a plane has no engine, and the ringing after a wound (#410); the cues later |
| Music | The same. Default 70 |
| Sound Mode | Arcade, Simulation (owner, 2026-12-19, #407; `sound.md`, Sound Mode): open air, or heard from the cockpit |
| Mute | Off, On. While it's on, every volume is dimmed and stays put, its bar in place with no arrows |
| Quiet in Background | On, Off: silent while the game's window isn't the one in use |
| Sound Board... | Test builds only (pre, alpha and dev; never a stable or a fix): opens the sound board |

- **The bars** step one block per Left/Right (held, they repeat) and stop at either end; Select
  steps up, and a click on `<` steps down. They're drawn as blocks between the arrows.
- **No mute key:** muting is this row only (owner).
- **Saved** in `settings.txt` as `master_volume`, `effects_volume` and `music_volume` (0-100; a
  value between steps goes to the nearest), `mute = on|off`, `quiet_in_background = on|off` and
  `sound_mode = arcade|simulation`, and the type volumes as `engines_volume`, `guns_volume`,
  `explosions_volume` and `wind_cues_volume`. A file from before them reads the defaults.
- **Without the Sound Board row,** Back moves up into its place.

### Controls

**A tab row at the top, KEYBOARD | CONTROLLER**, where the page's title was.

- **The Keyboard tab** is the key-binding page as before; **the Controller tab** is the pad page
  (`controller.md`, "The Controller page"), unchanged.
- **Combined fire** (#444), one setting on both tabs: `controller.md`, Guns and cannons.
- **Mouse buttons** (#445; owner, 2026-12-22) bind on the Keyboard tab as keys do.
  - **All five,** under the owner's names: `LMB`, `RMB`, `MMB`, and `MB4` and `MB5` for the side
    buttons, on the page and in prompts. Not the wheel.
  - **Any action, either slot.** None are bound at first. One button an action, Delete clears it
    and Reset to defaults removes them. Holds and taps work as a key's.
  - **While a slot waits for a key,** any mouse button is bound to it, wherever it's clicked, so a
    click on another row doesn't cancel the wait. Esc does. A double-click on a slot only starts the
    wait: a left click within a third of a second of the one that started it is ignored (owner).
  - **In the menus** the mouse works as ever. A click that closes one (Resume) isn't a flight input
    until it's let go.
  - **The pointer** stays inside the window, hidden, while you fly with one bound: a click outside
    a windowed game would go to another window, and pause. In multiplayer that's the whole battle,
    the base panel and the waits to respawn or join too (owner). It's free in menus, the Hangar and
    the end screens, while the window isn't focused, and with none bound.
  - **As a menu takes over** (the end screen or the base menu can open mid-burst), the pointer shows
    and clicks do nothing until it has clearly moved: about 12 pixels from where it was, so a nudge
    from clicking isn't enough (owner). Keys and pads work at once, and a key slot the player sets
    waiting takes a mouse button at once.
  - **Out of the window** (alt-tab in a network game), no mouse button is a flight input, as no key
    is, and one held as you come back waits to be let go.
  - **Saved** as codes past SDL's scancodes, 512 to 516 in SDL's order (left, middle, right, the
    side buttons). v0.1.1 to v0.1.1-2 can't read them: the action gets its default key there, and
    the button is gone once they save (owner: fine).
- **Switching tabs:** click a tab; Left/Right with the cursor on the tab row (Up from the first row,
  or Down from the last, reaches it); Q/E on the keyboard; LB/RB on a pad. The other tab opens on
  its first row, and asking for the tab already shown changes nothing. The cursor stays on the tab
  row if it was there, and a click puts it there.
- **It opens on the device used last,** the one the prompts follow: the pad's tab when a pad was
  touched last, the keyboard's otherwise.
- **Back** (Esc or B) from either tab, or its Back row, returns to Options on Controls.

### Display

Agreed with the owner on 2026-11-29.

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
it (lighting the slot the dialog is about). `--menu options`, `audio`, `gameplay`, `controls` and
`controller` show Options, Audio, the Gameplay settings and the two Controls tabs over the flight
(`--pad xbox|ps|steam|steam2015|deck` shows that pad's prompts). `--zoom close|medium|far` sets the play
area; a shot is composed as on a 1080p screen. `--game-dir DIR` keeps the save slots and
`settings.txt` in DIR instead of the game directory.
