# Controller support

Written from the owner's design rounds (nine rounds, 2026-12-09). Issue: #307. It brings pads to
the whole game: flying, every menu, naming save slots, rumble, and the launcher (`launcher.md`,
Controls). Details marked **proposed** were not asked; they are in Open questions to confirm.

## Purpose

The game is keyboard first (`game.md`), but it is meant for the Steam Deck and the couch too. The
owner wants a pad to do everything the keyboard does, with a layout of their own design:

- **Fly with a pad** at a desk, on a TV from the couch, or on a Steam Deck in your hands.
- **Reach every screen** without a keyboard or mouse, naming a save slot included.
- **See the pad's own buttons** in every prompt, so you never have to translate a key name.
- **Feel the plane** through rumble: your guns, hits, blasts and a failing engine.

## Scope

- **In:** pads in flight and in every menu; prompts that show the pad's buttons; a Controller page
  in Options (which pad is yours, its options, its bindings, a picture of the pad); a pad keyboard
  for naming; rumble; the launcher's pad support.
- **Also in, for the keyboard too:** the split between guns and cannons, and four more new actions
  (closest target, aim forgiveness, auto-targeting, the targeting aid), each with a rebindable key.
  The extinguisher and SOS become 1 s holds on the keyboard as well as the pad.
- **Out:**
  - Co-op's pads (one each): later, with co-op (v0.4). The design keeps it possible (Players and
    co-op, below).
  - The multiplayer scoreboard itself: Select is kept for it (owner, 2026-12-09), but the
    scoreboard comes with multiplayer.
  - Rebinding the sticks: they keep their jobs; only buttons and triggers are rebound.
  - Joysticks, flight sticks and wheels that SDL doesn't know as a gamepad.
  - Motion controls, touchpads and trackpads as pointers, adaptive triggers, light bars.
  - Developer tools (F1 to F12, the number pad's damage keys): keyboard only.
- **Milestone:** after v0.1.0 (owner, 2026-12-09). v0.1.0 can go out without pads.

## The pads

| Pad | How it reaches the game | Buttons shown as | Owner can test |
|---|---|---|---|
| PlayStation (DualShock 4, DualSense) | directly through SDL, or through Steam Input | cross, circle, square, triangle | yes |
| Steam Controller (the 2015 one, trackpads) | through Steam Input, or SDL's own driver without Steam (below) | A, B, X, Y | yes |
| Xbox-style (Xbox One/Series, most PC pads) | directly through SDL | A, B, X, Y | no |
| Steam Deck's own controls | through Steam Input, in Game Mode and on the desktop | A, B, X, Y | no |

- **Detection:** SDL tells the game which family a pad belongs to (`SDL_GetGamepadType`),
  through Steam Input too, which presents every pad as a virtual one but passes on what it really
  is. Unknown pads are treated as Xbox-style.
- **The 2015 Steam Controller** has two ways in:
  - **Through Steam Input,** with the game (or the launcher) added to Steam as a non-Steam game.
    Its right trackpad stands in for the right stick (throttle) in Steam's standard Gamepad
    layout.
  - **Without Steam,** through SDL's own Steam Controller driver, on by default on Windows and
    Linux. It takes the controller out of its keyboard-and-mouse mode while the game has it open.
  - **To check in phase 1,** on the owner's controller: both ways, and what the right trackpad
    does without Steam.
- **The Deck** runs the Linux build. Its controls are one pad among the others.
- **Steam Input layouts:** the game reads the buttons Steam hands it. Use Steam's standard Gamepad
  layout, or the game's prompts won't match what you press.

## Which pad is yours

Your pad flies your plane and drives the menus. Other pads are ignored, menus included, except for
the offer below. The keyboard and mouse always work alongside it.

- **The Controller page's Pad row** lists the connected pads by name ("DualSense Wireless
  Controller", "Steam Deck"). Left and Right pick yours. It is remembered by name in
  `settings.txt` (`pad = ...`).
- **Pressing A (Cross) on a pad that isn't yours** opens `USE THIS PAD?  A: YES  B: NO`, in menus
  only: any menu screen, the pause menu included. In flight, other pads are ignored, so a bumped
  pad can't interrupt a dogfight (owner: "Menus only").
- **Default:** the first pad connected, until you pick one.
- **Proposed:**
  - When the remembered pad isn't connected, the first one connected stands in. When it comes
    back, it is yours again.
  - Two pads with the same name: the first one connected wins.
- **Co-op later** gives each player their own pad, and this row becomes one per player.

## Prompts

Every prompt shows the buttons of what you touched last (owner: "Match pad, last touched"). Touch
the pad and you see its buttons; touch the keyboard or mouse and you see key names again, at once.

- **Where:** the message strip's offers (`PRESS N FOR THE NEXT WAVE`, the extinguisher, SOS),
  menu hint lines (`Enter: rebind  Delete: clear  Esc: back`), the slot list, the pad keyboard,
  the launcher, and training lessons when they come (`training.md`, Lessons).
- **Look** (owner: "Real colours"): pixel-art buttons in each pad's own colours.
  - **Xbox-style:** round face buttons, A green, B red, X blue, Y yellow.
  - **PlayStation:** the four shapes in their colours: cross blue, circle red, square pink,
    triangle green.
  - **Both families:** shoulder and trigger tabs (LB/RB, LT/RT or L1/R1, L2/R2), the D-pad, the
    sticks and their clicks, and Start/Select (Menu/View, Options/Share).
  - **A picture first:** every button at the menu text's size, for the owner to approve before
    it's built.
- **The Steam Controller and the Deck** use the Xbox-style buttons. Whether the Deck gets its
  own look is in Open questions.

## Flying

The owner's layout (2026-12-09; Next wave moved to L3 the same day). Xbox names first, PlayStation
second. The keyboard column is the default key for the same action; everything is rebindable on
the Controls page (keys) and the Controller page (pad).

| Pad | Action | Key |
|---|---|---|
| Left stick, left/right | Turn | Left / Right |
| Left stick, forward/back | Dive / climb (forward dives) | Up / Down |
| Right stick, forward/back | Throttle up / down, while held | Shift / Ctrl |
| RB / R1 | Guns (machine guns), held | Z |
| RT / R2 | Cannons, held | **A** (new) |
| X / Square | Heavy weapon, held | X |
| A / Cross | Switch heavy weapon | C |
| LB / L1 | Maneuver (tight turn; the dive brakes where fitted), held | Space |
| B / Circle | Tap: next target. Hold 1 s: closest target (new) | T (tap / hold) |
| D-pad Up / Down | Zoom the play area in / out | + / - |
| D-pad Left | Cycle aim forgiveness (new as a key) | **G** (was F3) |
| D-pad Right | Tap: cycle auto-targeting strength. Hold 1 s: targeting aid on/off (new) | **H** (tap / hold) |
| LT / L2 | Extinguisher, hold 1 s | F, hold 1 s |
| Y / Triangle | SOS, hold 1 s | P, hold 1 s |
| L3 (left stick click) | Next wave | N |
| R3 (right stick click) | Radar range (the jet's radar) | V |
| Start / Options | Pause menu | Esc |
| Select / Share | Scoreboard (multiplayer); nothing until then | (proposed: Tab) |

### The sticks

- **Part-way works:** the flight model already takes part-way input, so half stick gives half the
  bank and half the pitch rate. The right stick's throttle is a rate: half stick moves the throttle
  half as fast as Shift or Ctrl (proposed), and it stays where you leave it.
- **Letting go:** the left stick inside its dead zone counts as let go, so auto-leveling eases the
  nose back as when the pitch keys are released (`flight.md`).
- **Options** (the Controller page):

| Option | Choices (default first) |
|---|---|
| Invert dive/climb | Off (stick forward dives, like Up), On |
| Dead zone | Medium, Small, Large (proposed: 15%, 8%, 25% of the stick's travel) |
| Stick response | Curved (gentler near the middle for fine aim, full stick the same), Straight (half stick = half) |

- **Curved** is proposed as `0.4 x + 0.6 x³`, worked out after the dead zone.
- **Triggers used as buttons** count as pressed past half their travel (proposed).

### Guns and cannons

Today every gun a plane carries fires on one key. Now (owner, 2026-12-09):

- **Guns** (RB, Z) fire the machine guns; **Cannons** (RT, A) fire the cannons. Cannons are the
  calibres of 20 mm and up (`calibres.md`: Cannon20 to Cannon57).
- **A plane with only one kind** (all machine guns, or the all-cannon Hurricane IIc) fires
  everything from either.
- **A plane with both** (Spitfire Vb, Bf 109F/G, Fw 190, Typhoon, P-38F, Mosquito, Beaufighter)
  fires each kind from its own button; hold both to fire everything.
- **Proposed:**
  - Enemy and escort pilots fire everything together, as now.
  - The rear gunner is unaffected.
  - The dashboard's weapons box doesn't change (`dashboard.md`).
- **The input command** (`core/input.hpp`) gains a `cannons` flag beside `guns`, so a host can run
  it in co-op.

### Tap and hold

- **One hold time:** 1 s for every hold (owner).
- **A button with a tap and a hold job** (B and T: targets; D-pad Right and H: auto-targeting and
  the aid):
  - The tap acts when you let go before 1 s.
  - The hold acts at 1 s, while the button is still held.
  - Letting go after a hold does nothing more.
  - So Next target now acts as the key comes up, not as it goes down.
- **A hold-only button** (the extinguisher and SOS, pad and keyboard): letting go before 1 s does
  nothing, so a stray press can't waste the bottle or the round's one SOS.
- **The fill** (owner: "Yes, on the message strip"): while a hold is under way, the strip shows
  its name and a filling bar, e.g. `SOS ▮▮▮▯▯`. It takes the strip while held and gives it back
  on release (proposed). A picture is approved before it's built.

### The new actions

- **Closest target:** the targeting gauge's lock jumps to the closest enemy plane by distance
  (proposed reading; today's Next target steps outwards from your nose, `dashboard.md`).
- **Aim forgiveness:** cycles your gun aim's height rule, as F3 does today. F3 is retired in favour
  of G, so the developer keys stay F-keys only (proposed). The banner shows `GUN AIM: ...` as now.
- **Auto-targeting strength:** cycles Off, Slight, Hard, with a banner.
- **Targeting aid:** the targeting gauge and its bracket on or off, with a banner.
- All three are your settings, the same ones the Options pages change. They are saved in
  `settings.txt`.

### In flight, other details

- **A button that closes a menu** isn't a flight input until it's let go, as for keys today:
  choosing Resume with A doesn't switch the heavy weapon.
- **The death screen** takes no pad input, as Esc does nothing there. The end menu, the base panel
  and the pause menu are menus (below).

## Menus

The owner's layout (2026-12-09), on every screen: title, save slots, campaign modes, the plane
screen, the fitting screen, the pause, options, display, controls, controller, training, base and
end menus.

| Pad | Menus |
|---|---|
| Left stick, D-pad | Up, down, left, right |
| A / Cross | Select (Enter) |
| B / Circle | Back (Esc), wherever Esc goes back |
| X / Square | Clear a binding (Delete), on the Controls and Controller pages |
| LT / RT (L2 / R2) | Plane screen: previous / next nation |
| LB / RB (L1 / R1) | Plane screen: previous / next era page (when the pages show) |
| Start / Options | In flight, opens the pause menu, and closes it again (Resume) |
| Right stick | Scrolls long text (the launcher's notes) |
| Y / Triangle, Select / Share | Unused in menus |

- **Repeat while held** (owner): a direction steps once, then after 0.4 s every 0.1 s, on the
  stick, the D-pad and the keyboard's arrows (and W/A/S/D where they move). The game times it,
  not the system's key repeat (proposed). Enter and A never repeat.
- **The stick in menus** counts as a direction past half its travel (proposed).
- **Where Esc does nothing,** B does nothing either: the title, the base panel, the end menu.
- **The plane screen's triggers and bumpers** work from anywhere on the screen, not just on the
  tabs (proposed).
- **The mouse pointer** hides when the pad or keyboard is used, and comes back when the mouse
  moves (proposed).

### The secret code

RAPTOR on the keyboard stays as it is. On a pad (owner, 2026-12-09):

- **The sequence:** hold Select (Share) and press R2, A, L3, B, L1, L1, R1, Up, on the plane
  screen.
- **While Select is held,** those buttons do nothing else, so nothing is bought and you don't
  leave the screen.
- **A wrong press starts over;** letting go of Select does too (proposed).
- **The prompts** name the buttons by family (R2 is RT on an Xbox-style pad).

### Naming a save slot: the pad keyboard

The owner chose the game's own keyboard over Steam's or default names, so it works the same on
Windows, Linux and the Deck.

- **When it opens:** naming starts from the pad (New slot, Rename, Copy, `saves.md`). Started from
  the keyboard, typing works as now.
- **Controls:**
  - D-pad or left stick: move.
  - A: type the letter.
  - X: delete a letter.
  - Y: a space.
  - Start: done.
  - B: cancel.
- **Letters:** the characters a slot name allows (`saves.md`, Names: letters, digits, spaces and
  `- _ ' ( ) . !`), in a grid in the menus' pixel style. Up to 24 of them.
- **Proposed:**
  - A Shift key on the grid for capitals.
  - The keyboard still types while it's open.
- **A picture first:** the grid is approved before it's built.

## The Controller page

**Options > Controller...**, beside Controls, from the title, the pause menu and the end menu. The
Controls page stays keys only (owner: "Separate Controller page").

- **Rows, top to bottom:**
  1. **Pad:** which is yours (Which pad is yours, above). With none connected: `NO PAD CONNECTED`.
  2. **Invert dive/climb**, **Dead zone**, **Stick response** (The sticks, above).
  3. **Rumble** (below).
  4. **The flying actions**, each with its pad button.
- **Binding:** A on an action waits for a pad button, and the button pressed is bound.
- **The picture** (owner, 2026-12-09): a drawing of your pad's family, Xbox-style or PlayStation,
  with each button's job on it. It follows the bindings.
- **Proposed:**
  - **One button per action** (the keys have two). A button already used is moved, as with keys.
  - **The tap/hold pairs** (next and closest target; auto-targeting and the aid) are one row each,
    bound together, on the pad and the keyboard.
  - **Fixed buttons:**
    - Start (pause) can't be rebound; it cancels a binding that's waiting.
    - The menu buttons (A, B, X, the D-pad and the tabs' triggers and bumpers) keep their menu
      jobs whatever flight actions they are given.
- **A picture first:** the page and the pad drawings are approved before they're built.

## Rumble

| Option | Choices (default first) |
|---|---|
| Rumble | High, Low (half), Off |

What rumbles (owner: all four):

| Event | Feel (proposed) |
|---|---|
| Your guns firing | A light buzz while they fire; cannons heavier |
| Hits you take | A jolt for each hit; bigger for flak bursts and cannon shells |
| Blasts and crashes | Your bombs going off below you, flak nearby (by distance), your own crash (long and heavy) |
| Engine trouble | Shaking while stalled, while on fire, and running rough when damaged |

- **Strengths and lengths** are (start) values in the tuning file, tuned by playtest.
- **Only your pad** rumbles; nothing rumbles under the pause menu.
- **Pads that can't rumble** just don't.

## Unplugged

If your pad disconnects mid-flight (battery, cable), the pause menu opens, as when the window loses
focus (owner). It stays open until you choose Resume. Nothing happens in menus, or on the death and
end screens. Plugging it back in makes it yours again.

## The launcher

Built alongside the game's menus (owner: "Yes, alongside the game"), as its own pull request,
since the launcher has its own releases (LAUNCHER_VERSION bump, `launcher-v1.0.4`). The controls
are `launcher.md`'s Controls table, with the game's prompts and rules:

| Pad | Launcher |
|---|---|
| D-pad, left stick | Move in the list and buttons (repeats while held) |
| A | Choose / press |
| B | Back, close a question |
| Right stick | Scroll the notes |
| Y | Show test builds |
| Start | Play |

- **Proposed:**
  - **The update splash's SKIP** takes B, as Esc skips it.
  - **Any pad** drives the launcher: it has no Controller page, and only one person sits at it.

## Settings and data

- **`settings.txt`** gains (proposed names):
  - `pad = <name>`
  - `pad_invert`, `pad_dead_zone`, `pad_response` and `rumble`
  - a `pad.<action> = <button>` line for each pad binding
  - the new actions' keys (Cannons `A`; Closest target as T's hold; aim forgiveness `G`;
    auto-targeting and the aid `H`)
- **Old settings:** a new action whose default key is already in use starts unbound, as today.
  No key scheme reset is needed: A, G and H are free by default.
- **No change** to save slots, `progress`, the tuning format (until rumble's numbers, phase 4) or
  the save format.

## Players and co-op

- **Per player:** pad input becomes that player's input command, like the keyboard's, never a
  change to the game state.
- **Co-op later:** each player gets their own pad, their own rumble, and their own row on the
  Controller page.
- **Select** is the multiplayer scoreboard when multiplayer comes (owner, 2026-12-09).

## Phases

Each phase is its own pull request and test build:

0. **This doc** (#307).
1. **Flying:**
   - the pad in flight (sticks, buttons, dead zone, response, invert);
   - tap and hold, with the message-strip fill;
   - the guns and cannons split;
   - the five new actions with their keys;
   - the extinguisher and SOS holds;
   - pause when unplugged.
   Menus are still keyboard and mouse in this phase, apart from Start for pause.
2. **Menus and prompts:**
   - every screen by pad, with repeat;
   - pad prompts in the pad's colours;
   - the Controller page (pad choice, options, bindings, the picture);
   - the "use this pad?" offer;
   - the secret code;
   - the hidden mouse pointer.
   **Alongside it, its own pull request:** the launcher's pad support (`launcher-v1.0.4`).
3. **The pad keyboard** for naming.
4. **Rumble.**

**Pictures before building:**
- the prompt buttons and the hold fill (phase 1 or 2);
- the Controller page and the pad drawings (phase 2);
- the pad keyboard (phase 3).

## Acceptance

- **Unit tests** (`src/core`, no SDL):
  - **Pad to command:** the pad state becomes an input command, with dead zone, response, invert,
    the throttle rate and the trigger threshold.
  - **Tap and hold:** the tap on release before 1 s, the hold at 1 s, the fill, the hold-only
    actions.
  - **Guns and cannons:** which guns fire for one-kind and mixed planes.
  - **Settings:** the new settings and bindings, read and written back the same; binding a used
    button moves it.
  - **Menus:** the repeat timing; the pad code with Select held (and reset).
  - **Pads:** the pad family and its button pictures; which pad is yours (remembered, stand-in,
    the offer).
  - **The pad keyboard:** its grid editing.
- **Shots:** a developer flag shows pad prompts in a shot (proposed: `--pad xbox|ps`), and
  `--menu controller` shows the Controller page, so every picture can be checked without a pad.
- **The owner tests** with a PlayStation pad (on Windows, directly and through Steam) and the 2015
  Steam Controller (through Steam, and without it).
- **Not tested on hardware:** an Xbox pad and the Steam Deck. Each pull request says so.

## Open questions

1. **The mouse pointer** hides while the pad or keyboard is used (proposed).
2. **Numbers** (proposed start values):
   - dead zones 15/8/25%;
   - Curved = `0.4 x + 0.6 x³`;
   - triggers press at half travel, and the menu stick at half;
   - half right stick = half the throttle rate;
   - rumble strengths in tuning.
3. **Closest target** means the closest enemy plane by distance, not nearest your nose.
4. **F3 retired** in favour of G for aim forgiveness.
5. **Auto-targeting while the aid is off:** today Off is in use whenever the targeting aid is off.
   Should cycling auto-targeting with the aid off switch the aid on, or only change the setting,
   with the banner saying the aid is off?
6. **The hold fill** takes the message strip while held, over anything else on it.
7. **Controller page rules:**
   - one button per action;
   - the tap/hold pairs bound as one row (on the keyboard too);
   - Start fixed;
   - the menu buttons keep their menu jobs.
8. **The Deck's prompts:** the Xbox-style buttons in their colours, or the Deck's own look (white
   letters on dark grey)? Does the Deck get its own drawing on the Controller page?
9. **Which pad:** when the remembered pad is missing, the first connected stands in; with two of
   the same name, the first connected wins.
10. **The plane screen's triggers and bumpers** work from anywhere on it, not just on the tabs.
11. **The pad keyboard:**
    - a Shift key for capitals;
    - the keyboard still types while it's open.
12. **The secret code:** letting go of Select starts it over.
13. **The launcher:**
    - B skips the update splash;
    - any pad drives it.
14. **Select in single player:** nothing until multiplayer. And on the keyboard: Tab for the
    scoreboard? Is it held to show, or pressed to toggle?
15. **The keyboard's arrows repeat** in menus on the game's timing (0.4 s, then every 0.1 s), not
    the system's.
16. **Settings names** in `settings.txt` (Settings and data).
