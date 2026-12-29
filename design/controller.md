# Controller support

Written from the owner's design rounds (nine rounds, 2026-12-09). Issue: #307. It brings pads to
the whole game: flying, every menu, naming save slots, rumble, and the launcher (`launcher.md`,
Controls). The owner confirmed it, details included, on 2026-12-09.

## Purpose

The game is keyboard first (`game.md`), but it is meant for the Steam Deck and the couch too. The
owner wants a pad to do everything the keyboard does, with a layout of their own design:

- **Fly with a pad** at a desk, on a TV from the couch, or on a Steam Deck in your hands.
- **Reach every screen** without a keyboard or mouse, naming a save slot included.
- **See the pad's own buttons** in every prompt, so you never have to translate a key name.
- **Feel the plane** through rumble: your guns, hits, blasts and a failing engine.

## Scope

- **In:** pads in flight and in every menu; prompts that show the pad's buttons; a Controller page
  in Options (which pad is yours, its options, its bindings, each button's job; since #358 the
  Controls page's Controller tab); a pad keyboard
  for naming; rumble; the launcher's pad support.
- **Also in, for the keyboard too:** the split between guns and cannons, and four more new actions
  (closest target, sighted target since #396; aim forgiveness, auto-targeting, the targeting
  aid), each with a rebindable key. (The three aiming ones went with #433, below.)
  The extinguisher and SOS become 1 s holds on the keyboard as well as the pad.
- **Out:**
  - Co-op's pads (one each): later, with multiplayer's same-PC play (`multiplayer.md`, phase 4).
    The design keeps it possible (Players and co-op, below).
  - The multiplayer scoreboard itself: Select is kept for it (owner, 2026-12-09), but the
    scoreboard comes with multiplayer.
  - Rebinding the sticks freely: only buttons and triggers are rebound. The sticks come in two
    layouts, Classic and Twin stick (#399, The sticks, below).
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
    Its right trackpad stands in for the right stick (the throttle in Classic, dive and climb in
    Twin stick, #399) in Steam's standard Gamepad layout.
  - **Without Steam,** through SDL's own Steam Controller driver, on by default on Windows and
    Linux. It takes the controller out of its keyboard-and-mouse mode while the game has it open.
  - **To check in phase 1,** on the owner's controller: both ways, and what the right trackpad
    does without Steam.
- **The Deck** runs the Linux build. Its controls are one pad among the others.
- **Steam Input layouts:** the game reads the buttons Steam hands it. Use Steam's standard Gamepad
  layout, or the game's prompts won't match what you press.

### One press, once (#477)

With Steam running and the game started outside it, Steam's desktop layout types a key for each of the
pad's buttons, while the game reads the same pad itself. So every press came twice: a D-pad tap moved
two rows, A chose twice, and in flight B (Steam's Esc) opened the pause menu. A bug fix, not a design
round: the owner hasn't been asked about it yet.

- **The pad's press counts; the key that echoes it doesn't** (`core/pad_echo`), in menus and in flight,
  whether it's tapped or held. If Steam's key comes first and has acted, the pad's press is the one
  dropped.
- **An echo** is the key Steam's desktop layouts give that button, within 0.2 s of its press: the D-pad
  and left stick the arrows, A Enter, B Esc (Space on Steam's PlayStation and Xbox layouts), Start
  Esc, Y Space, Select Tab, LB and RB Left Ctrl and Left Alt, RT and LT the left and right mouse buttons,
  the right stick's click the left one too (Left Shift on the PlayStation and Xbox layouts, where X and
  Y are Page Up and Page Down).
- **The keyboard and mouse still work alongside:** any other key, or one of those pressed at any other
  time, is a real one. A stick resting still off centre takes nothing away from the arrow keys.
- **Left as Steam sends them:**
  - The trackpads and the right stick moving the pointer, and a trackpad's click: only Steam's.
  - The triggers' clicks on screens where the triggers do nothing themselves, and the right stick's
    click in menus.
  - The stick's arrows at base and while watching a teammate (multiplayer), where only the D-pad has a
    job.
- **A pad that isn't yours** has its buttons' echoes dropped too, so A on it can open and answer USE
  THIS PAD?
- **Not covered:** X on a Steam Controller opens Steam's own on-screen keyboard, which the game can't stop; and a layout you've
  changed in Steam to type other keys.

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
- **Rules:**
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
| Left stick, forward/back | Dive / climb (forward dives); Twin stick: throttle | Up / Down |
| Right stick, forward/back | Throttle up / down, while held; Twin stick: dive / climb | Shift / Ctrl |
| RB / R1 | Guns (machine guns), held | Z |
| RT / R2 | Cannons, held | **A** (new) |
| X / Square | Heavy weapon, held | X |
| A / Cross | Switch heavy weapon | C |
| LB / L1 | Maneuver (tight turn; the dive brakes where fitted), held | Space |
| B / Circle | Tap: next target, further out. Hold 0.5 s: sighted target, nearest the nose (#396; was the closest) | T (tap / hold) |
| D-pad Up / Down | Zoom the play area in / out | + / - |
| D-pad Left / Right | Nothing: free to bind (the aiming buttons until #433, below) | |
| LT / L2 | Extinguisher, hold 1 s | F, hold 1 s |
| Y / Triangle | SOS, hold 1 s | P, hold 1 s |
| L3 (left stick click) | Next wave (singleplayer; in multiplayer, the quick-message wheel) | N |
| R3 (right stick click) | Radar range (the jet's radar) | V |
| Start / Options | Pause menu | Esc |
| Select / Share | Scoreboard (multiplayer), held; nothing until then | Tab, held (`multiplayer.md`) |

### The sticks

- **Two layouts** (#399, owner 2026-12-18: "Having turn and pitch on the same stick is strange";
  and in a stick's round gate a corner gives each axis only about 70%, so a hard turn and a steep
  dive couldn't go together). **Stick layout** on the Controller page picks:

  | Layout | Left stick | Right stick |
  |---|---|---|
  | **Classic** (default) | left/right turns, forward/back dives and climbs | forward/back throttle; left/right nothing |
  | **Twin stick** | left/right turns, forward/back throttle (forward opens it) | forward/back dives and climbs; left/right nothing |

  - The **pitch stick** keeps every rule below wherever it is: the nose follows it, centred is let
    go, and Invert, Dead zone and Stick response all apply to it.
  - The **throttle** is a rate and always straight, wherever it is.
  - Saved as `pad_layout = classic | twin`; a file without it reads Classic. Reset buttons
    leaves it. The menus move with the left stick and the D-pad in both.
  - The page's captions say the sticks' jobs: Classic "L STICK: FLY" and "R: THROTTLE", Twin stick
    "L: TURN/THROT." and "R: DIVE/CLIMB". Lit, the row's hint is "Left stick flies, right stick
    throttle" or "Left turns and throttles, right pitches".
  - On the row Twin stick reads `<TWIN STICK>`: any Controller row's value that would run into
    its label drops the spaces inside its arrows (owner, 2026-12-18), as Stick response's
    `<STRAIGHT>` now does too.
  - In the rules below, "the left stick" pitching means Classic's; in Twin stick it's the right
    stick's forward/back, and the throttle is the left stick's.
- **Part-way works:** the flight model already takes part-way input, so half stick gives half the
  bank. **The nose follows the stick** (owner, 2026-12-10): where the left stick is held forward or
  back is the nose's angle, full stick the plane's pitch limit (40 degrees), and the nose gets there
  at the plane's pitch rate, as the bank follows the stick; held still, the nose stays. A held
  pitch key that's stronger than the stick moves the nose at its rate, as ever. The right stick's
  throttle is a rate: half stick moves the throttle half as fast as Shift or Ctrl, and it stays
  where you leave it.
- **Letting go:** the left stick inside its dead zone counts as let go, so auto-leveling eases the
  nose back as when the pitch keys are released (`flight.md`).
- **Joystick Relative** (#325, owner, 2026-12-11): the pad's own auto-leveling, auto-level plus
  glide.
  - **Flying:** a centred stick brings the nose level, or to the glide angle when you're slow or
    the engine has stopped. It flies exactly as On does, and the glide is always on.
  - **When it's offered:** only while your pad is connected; on the keyboard there's no such
    choice. Options > Gameplay > Auto-Leveling then has five choices, the row reading `Joystick Rel.` (the
    full name runs into the label) with the hint "Follows the stick, levels when centred".
  - **When it's set:** each time your pad connects, at start too, auto-leveling switches to it.
    Another mode picked with the pad lasts until the pad disconnects or connects again.
    Disconnecting brings back your keyboard choice, even if a key was tapped in between.
  - **Saved:** only the keyboard choice is saved (`auto_level`). Joystick Relative, and a choice
    made with the pad, never are.
  - **The stick sets the nose's angle in every mode;** the modes differ only when it's centred.
- **Options** (the Controller page):

| Option | Choices (default first) |
|---|---|
| Stick layout | Classic, Twin stick (#399, above) |
| Invert dive/climb | Off (stick forward dives, like Up), On |
| Dead zone | Small, None, Medium, Large (15%, 8%, 25%, 35% of the stick's travel; None is just enough to catch drift, owner, 2026-12-11) |
| Stick response | Curved (gentler near the middle for fine aim, full stick the same), Straight (half stick = half) |

- **Curved** is `0.4 x + 0.6 x³`, worked out after the dead zone.
- **Triggers used as buttons** count as pressed past half their travel.

### Guns and cannons

Today every gun a plane carries fires on one key. Now (owner, 2026-12-09):

- **Guns** (RB, Z) fire the machine guns; **Cannons** (RT, A) fire the cannons. Cannons are the
  calibres of 20 mm and up (`calibres.md`: Cannon20 to Cannon57).
- **A plane with only one kind** (all machine guns, or the all-cannon Hurricane IIc) fires
  everything from either.
- **A plane with both** (Spitfire Vb, Bf 109F/G, Fw 190, Typhoon, P-38F, Mosquito, Beaufighter)
  fires each kind from its own button; hold both to fire everything.
- **Combined fire** (#444; owner, 2026-12-22: "allow both guns and cannons to fire on the same
  button or trigger pull"): a setting, Off by default. While it's on, either fire button, on the pad
  or the keyboard, fires every machine gun and cannon you have.
  - **One setting** for both, on both of the Controls page's tabs: above Fire guns on the
    Controller tab, and below the keys on the Keyboard tab. Its hint reads "Either button fires
    guns and cannons", or "Guns and cannons have their own buttons" while it's off.
  - **The Controller tab's list of jobs** reads ALL GUNS for both fire buttons while it's on.
  - **Everywhere:** every mode, training too. In multiplayer it's each player's own: the command
    carries both flags already, so no message changes.
  - Saved as `combined_fire = on | off`; a file without it reads Off. Neither tab's reset changes
    it.
- **Rules:**
  - Enemy and escort pilots fire everything together, as now.
  - The rear gunner is unaffected.
  - The dashboard's weapons box doesn't change (`dashboard.md`).
- **The input command** (`core/input.hpp`) gains a `cannons` flag beside `guns`, so a host can run
  it in co-op.

### Tap and hold

- **The hold time:** 1 s (owner), but 0.5 s for the target button (owner, 2026-12-24, #472): a
  stray one wastes nothing.
- **A button with a tap and a hold job** (B and T: targets):
  - The tap acts when you let go before the hold's time.
  - The hold acts at that time, while the button is still held.
  - Letting go after a hold does nothing more.
  - So Next target now acts as the key comes up, not as it goes down.
- **A hold-only button** (the extinguisher and SOS, pad and keyboard): letting go before 1 s does
  nothing, so a stray press can't waste the bottle or the round's one SOS.
- **The fill** (owner: "Yes, on the message strip"): while a hold is under way, the strip shows
  its name and a filling bar, e.g. `SOS ▮▮▮▯▯`. It takes the strip while held and gives it back
  on release. A picture is approved before it's built. SOS and the extinguisher's are in the
  strip's red; SIGHTING TARGET is in its notice amber, as news is (owner, 2026-12-24, #472).

### The new actions

- **Sighted target** (#396; owner, 2026-12-19): T's hold jumps the targeting gauge's lock to the
  enemy plane nearest your nose, and Next target (the tap) steps by distance, from the closest
  out to the farthest and round again (`dashboard.md`). The row is "Next / sighted target", the
  hold's fill SIGHTING TARGET (owner, 2026-12-24, #472; it was SIGHTED TARGET). Until #396 the two
  were the other way round: the hold was
  **Closest target**, jumping to the closest enemy plane by distance, and Next target stepped
  outwards from your nose.
- **No aiming buttons** (#433; owner, 2026-12-22): Aiming Tolerance, Target Assistance and the
  Targeting Aid change only in Options > Gameplay, which opens during a game too. Until v0.1.1-3,
  G and D-pad Left cycled Aiming Tolerance, and H and D-pad Right cycled Target Assistance (held
  1 s, the Targeting Aid on or off).
  - **Why:** in multiplayer the settings changed by accident. One stray tap was enough, and D-pad
    Right, which switches the teammate you watch while you wait to respawn, cycled Target
    Assistance as well.
  - **Older files:** a `settings.txt` that still binds them loads without a warning, and the lines
    are gone at the next save. The three settings keep their values.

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
| LB / RB (L1 / R1) | Plane screen: previous / next era page (when the pages show). Controls: the Keyboard / Controller tab (#358) |
| Start / Options | In flight, opens the pause menu, and closes it again (Resume) |
| Right stick | Scrolls long text (the launcher's notes) |
| Y / Triangle, Select / Share | Unused in menus |

- **Repeat while held** (owner): a direction steps once, then after 0.4 s every 0.1 s, on the
  stick, the D-pad and the keyboard's arrows (and W/A/S/D where they move). The game times it,
  not the system's key repeat. Enter and A never repeat.
- **The stick in menus** counts as a direction past half its travel, along its stronger axis
  only, so a push a little off straight doesn't step sideways too.
- **Where Esc does nothing,** B does nothing either: the title, the base panel, the end menu.
- **The plane screen's triggers and bumpers** work from anywhere on the screen, not just on the
  tabs, as Left and Right on that tab would (the cursor goes to it). **The Hangar** (#310) takes
  the triggers for its nations the same way (owner, 2026-12-10).
- **A menu that comes up** (Start, landing at base, the run's end) takes nothing already held on
  the pad until it's let go: a stick pushed in flight doesn't run down the pause menu.
- **A binding waiting for a key** (the Controls page) takes only B (cancel) and X (clear) from the
  pad.
- **Naming a save slot** before the pad keyboard (phase 3): A takes the offered name ("Campaign 1");
  typing another needs the keyboard.
- **The mouse pointer** hides when the pad or keyboard is used, and comes back when the mouse
  moves. While you fly with a mouse button bound, it stays hidden (#445; `menus.md`, Controls).

### The secret codes

The keyboard codes stay as they are (`menus.md`): RAPTOR for the F-22A and XWING for the XF-77
Starling (the code keeps its original spelling). On a pad (owner, 2026-12-09; the Starling's added
with its easter egg):

- **The F-22A's sequence:** hold Select (Share) and press R2, A, L3, B, L1, L1, R1, Up, on the
  plane screen.
- **The XF-77 Starling's:** hold Select and press Up, Up, Down, Down, Left, Right, Left, Right (the
  Konami sequence).
- Both are `kPadCodeRaptor` and `kPadCodeXwing` in `core/menu_nav.hpp`, and both are fed only
  while Select is held. Each unlocks its own plane: RAPTOR does not unlock the XF-77 Starling, nor
  the other way.
- **While Select is held,** those buttons do nothing else, so nothing is bought and you don't
  leave the screen.
- **A wrong press starts over;** letting go of Select does too.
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
- **Rules:**
  - A Shift key on the grid for capitals.
  - The keyboard still types while it's open.
- **A picture first:** the grid is approved before it's built.

## The Controller page

**Options > Controls..., its Controller tab** (#358, 2026-12-13; `menus.md`, Controls), from the
title, the pause menu and the end menu. The Keyboard tab stays keys only (owner: "Separate
Controller page"). It was an Options row of its own, **Controller...**, until the Options were
grouped. Controls opens on this tab when a pad was touched last; LB/RB switch tabs.

- **Rows, top to bottom:**
  1. **Pad:** which is yours (Which pad is yours, above). With none connected: `NO PAD CONNECTED`.
  2. **Stick layout:** Classic or Twin stick (#399; The sticks, above).
  3. **Invert dive/climb**, **Dead zone**, **Stick response** (The sticks, above).
  4. **Combined fire** (#444; Guns and cannons, above).
  5. **Rumble** (below): the row arrives with the rumble itself (phase 4; owner, 2026-12-10).
  6. **The flying actions**, each with its pad button.
- **Binding:** A on an action waits for a pad button, and the button pressed is bound. Any button
  but Start can be bound, A, B and X included; Start (or Esc) cancels the wait, and Delete clears.
- **Each button's job:** listed beside the rows, in two columns, each button by its icon. It follows
  the bindings.
- **No picture of the pad for now** (owner, 2026-12-10). Drawings of each pad, the Steam pads and
  the Deck included, were made and then set aside, to come back to later.
- **Rules:**
  - **One button per action** (the keys have two). A button already used is moved, as with keys.
  - **The tap/hold pairs** (next and sighted target; auto-targeting and the aid) are one row each,
    bound together, on the pad and the keyboard.
  - **Fixed buttons:**
    - Start (pause) can't be rebound; it cancels a binding that's waiting.
    - The menu buttons (A, B, X, the D-pad and the tabs' triggers and bumpers) keep their menu
      jobs whatever flight actions they are given.
- **A picture first:** the page is approved before it's built (approved with the prompt buttons,
  2026-12-10).

## Rumble

| Option | Choices (default first) |
|---|---|
| Rumble | High, Low (half), Off |

What rumbles (owner: all four):

| Event | Feel |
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
since the launcher has its own releases (a LAUNCHER_VERSION bump, the next launcher release). The
controls are `launcher.md`'s Controls table, with the game's prompts and rules:

| Pad | Launcher |
|---|---|
| D-pad, left stick | Move in the list, the type boxes under it (down from its last row, #386) and the buttons (repeats while held) |
| A | Choose / press; ticks the lit type box (STABLE, FIX, TEST) |
| B | Back, close a question |
| Right stick | Scroll the notes |
| Start | Play |

Y did Show test builds; since the three type boxes (#386, owner), it does nothing.

- **Rules:**
  - **The update splash's SKIP** takes B, as Esc skips it.
  - **Any pad** drives the launcher: it has no Controller page, and only one person sits at it.

## Settings and data

- **`settings.txt`** gains:
  - `pad = <name>`
  - `pad_invert`, `pad_dead_zone`, `pad_response` and `rumble`
  - a `pad.<action> = <button>` line for each pad binding
  - the new actions' keys (Cannons `A`; Sighted target as T's hold, #396, was Closest target; aim
    forgiveness `G`; auto-targeting and the aid `H`)
- **Old settings:** a new action whose default key is already in use starts unbound, as today.
  A saved `pad_dead_zone` word keeps its name at the new sizes (owner, 2026-12-11): a file saved
  by pre.95 to pre.99 says `medium`, the old 15% default, which now reads as Medium 25%.
  No key scheme reset is needed: A, G and H are free by default.
- **No change** to save slots, `progress`, the tuning format (until rumble's numbers, phase 4) or
  the save format.

## Players and co-op

- **Per player:** pad input becomes that player's input command, like the keyboard's, never a
  change to the game state.
- **Co-op later:** each player gets their own pad, their own rumble, and their own row on the
  Controller page.
- **Select** is the multiplayer scoreboard when multiplayer comes (owner, 2026-12-09), shown while
  held (owner, 2026-12-12, `multiplayer.md`).
- **L3 in multiplayer** opens the quick-message wheel instead of calling the next wave; multiplayer
  never calls a wave early. Singleplayer keeps L3 = Next wave (owner, 2026-12-12,
  `multiplayer.md`).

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
2. **Menus and prompts,** in two pull requests (owner, 2026-12-10: menus by pad first):
   - **2a, #320:** every screen by pad, with repeat; the hidden mouse pointer. Hint lines still
     name keys.
   - **2b,** after its pictures are approved:
     - pad prompts in the pad's colours;
     - the Controller page (pad choice, options, bindings, each button's job);
     - the "use this pad?" offer;
     - the secret codes.
   **Alongside it, its own pull request:** the launcher's pad support (the next launcher release
   after 1.0.4).
3. **The pad keyboard** for naming.
4. **Rumble.**

**Pictures before building:**
- the prompt buttons and the hold fill (phase 1 or 2);
- the Controller page (phase 2);
- the pad keyboard (phase 3).

## Acceptance

- **Unit tests** (`src/core`, no SDL):
  - **Pad to command:** the pad state becomes an input command, with dead zone, response, invert,
    the throttle rate and the trigger threshold.
  - **Tap and hold:** the tap on release before the hold's time, the hold at it, the fill, the hold-only
    actions.
  - **Guns and cannons:** which guns fire for one-kind and mixed planes.
  - **Settings:** the new settings and bindings, read and written back the same; binding a used
    button moves it.
  - **Menus:** the repeat timing; the pad codes with Select held (and reset).
  - **Pads:** the pad family and its button pictures; which pad is yours (remembered, stand-in,
    the offer).
  - **The pad keyboard:** its grid editing.
- **Shots:** a developer flag shows pad prompts in a shot (`--pad xbox|ps`), and
  `--menu controller` shows the Controller page, so every picture can be checked without a pad.
- **The owner tests** with a PlayStation pad (on Windows, directly and through Steam) and the 2015
  Steam Controller (through Steam, and without it).
- **Not tested on hardware:** an Xbox pad and the Steam Deck. Each pull request says so.

## Open questions

1. **The Deck's prompts** (phase 2): the Xbox-style buttons in their colours, or the Deck's own
   look (white letters on dark grey)?
2. **The scoreboard key** (with multiplayer): Tab? Held to show, or pressed to toggle? **Answered**
   (owner, 2026-12-12, `multiplayer.md`): Tab, held to show.
