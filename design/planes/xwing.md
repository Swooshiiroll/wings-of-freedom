# XF-77 Starling (`xwing`)

Researched and written 2026-12-28 for the easter egg; renamed the **XF-77 Starling** and given its
own cockpit for the game's own setting on 2026-12-28 (owner). It is the second secret plane
(`aircraft_tree.md`, The secret planes): US-only, free, session-only, takes no fits and earns no
points. It is the game's **one fictional aircraft**: every other plane is a real aircraft, and
every figure here is either a published T-65B reference figure or a game estimate marked
**(est.)**. The model is the game's own original block art; no copyrighted images are used and no
art is copied. The T-65B and *Star Wars* are Lucasfilm's; they are kept here only as the research
basis, and the game's own name, L-7 cannons and Starling panel are original.

## The research basis: the T-65B X-wing

The **Incom T-65B X-wing starfighter** from the original *Star Wars* trilogy. It first appeared in
*Star Wars* (*A New Hope*), 1977 [1][2][4]. The later T-70 and T-85 of the sequel films are not the
one modelled. Its shape and figures are the basis for the game's fictional **XF-77 Starling**: the
same four-foil silhouette and proportions (owner, 2026-12-28), with the game's own name, guns and
cockpit.

| | T-65B |
|---|---|
| Maker | Incom Corporation [2][3] |
| Role | space superiority fighter [2][3] |
| Crew | one pilot and one astromech droid, in a socket behind the cockpit [1][2][3] |
| Engines | four Incom 4L4 fusial thrust engines, two a side next to the fuselage [3][5]; some had 4j.4s [3] |
| Armament | four Taim & Bak KX9 laser cannons, one at each wingtip [1][2][3]; two Krupx MG7 proton torpedo launchers, six torpedoes [3] |
| Defences | deflector shields and a titanium alloy hull [2][3] |
| First appearance | *Star Wars*, 1977 [1][2][4] |

**In the game:** the XF-77 Starling (`xwing` internally), a fictional 1977 US experimental
starfighter with four **L-7 laser cannons** and its own dark round-dial cockpit panel
(`starling_panel.md`). The internal id `xwing` and the `--xwing` flag keep the name the plane was
first built under; the player sees only XF-77 Starling and L-7, and types **STARFIGHTER** to
unlock it.

The four cannons could fire singly, in alternating pairs, or all at once [2][3]. The S-foils locked
together in flight and opened into the X for attack, spreading the cannons' fire [2][3].

## Published figures and sources

The published figures disagree: Wookieepedia's infobox itself carries a conflict tag [3]. The game
follows the 13.4 m length of StarWars.com [1] and the 11.76 m span and 2.4 m height of English
Wikipedia [2]. The model and hit size are built to it. Figures marked (est.) in the game are not
published figures: they are the game's estimates.

| Figure | Value | Sources | Notes |
|---|---|---|---|
| Length | **13.4 m**; 12.5 m (41 ft) | [1][2]; [3][4][5] | the game uses 13.4 m, StarWars.com's and English Wikipedia's |
| Wingspan | **11.76 m** (38 ft 7 in); 11 m (36 ft 1 in); 11.4 m | [2]; [3]; [4] | the game uses 11.76 m |
| Height | **2.4 m** (8 ft 1 in); 2.3 m; 4.4 m (14 ft 5 in) | [2]; [4]; [3] | the game uses 2.4 m |
| Mass | 10 metric tons; 18,000 kg | [2][3]; [3] | the crash's weight is 10,000 kg, the 10 metric tons |
| Top speed | **1,050 km/h (652 mph)**, the maximum atmospheric speed; 100 MGLT in space | [2][3][4][5] | the game uses 652 mph |
| Maximum acceleration | 3,700 G | [2][3] | not modelled directly: the game gives it a jet's constant thrust |
| Engines | four Incom 4L4 fusial thrust engines; 4j.4 alternative | [3][5]; [3] | the game groups them in two wing-pair nodes |
| Armament | four Taim & Bak KX9 laser cannons; two Krupx MG7 proton torpedo launchers, six torpedoes | [1][2][3]; [3] | the game's four L-7 laser cannons are 20 mm-equivalent; no torpedoes |
| Crew | one pilot and one astromech droid | [1][2][3] | the game flies it with the pilot alone; the astromech dome is on the model |
| Defences | deflector shields; titanium alloy hull | [2][3] | the game's extra hit points; hits sound metal |
| Hyperdrive | Class 1 | [3] | not modelled |
| Consumables | 1 week | [3] | no flight endurance published |
| Climb, stall, turn | none published | | game values, (est.) |

- **Length:** StarWars.com gives 13.4 m [1], as does English Wikipedia [2]; Wookieepedia, from the
  *Rebel Starfighters Owners' Workshop Manual* [3], and French [4] and Russian [5] Wikipedia give
  12.5 m. Note that Wookieepedia's article is the T-65B, while StarWars.com's "X-wing Starfighter"
  page gives the 13.4 m length; the game's 13.4 m is the StarWars.com figure.
- **Wingspan and height:** the sources range from 11 to 11.76 m across and 2.3 to 4.4 m high. The
  game takes the 11.76 m span and 2.4 m height of English Wikipedia [2], with the 13.4 m length
  from StarWars.com [1].
- **Mass:** the infobox's 10 metric tons [2][3] is the crash's 10,000 kg; Wookieepedia's text also
  gives 18,000 kg [3]. The game uses the infobox figure.
- **No performance table exists:** these are the franchise's reference figures, not flight-test
  measurements. Climb, stall, turn and endurance have no published figures; the game's values for
  them are estimates, marked (est.). The 1,050 km/h is the maximum atmospheric speed; Wookieepedia
  notes the ship could go faster and suffer heat and system failures when it did [3].

## Game values (built)

In `core/planes.cpp`, at the scale in `design/planes.md` (The scale): speed 0.641 u/s per mph,
turn × 4.44, climb 0.00636 u/s per ft/min, tank 266.67 s per hour, 50 ft per u, and 1.3 ft per u
for the model.

| Field | Published or basis | In the game | Scale value |
|---|---|---|---|
| `id`, `name` | | `xwing`, "XF-77 Starling" | |
| `nation`, `role`, `year` | US, fighter, 1977 [2][4] | US, Fighter, **1977** | |
| `top_mph` | 652 [2][3][4][5] | **652** | 418 u/s; dive limit 669 u/s |
| `climb_fpm` | none published | **40,000 (est.)** | 254 u/s |
| `stall_mph` | none published | **85 (est.)** | 54.5 u/s |
| `turn_s` | none published | **8 (est.)** | 200°/s at its best turn speed (305 u/s) |
| `endurance_h` | none published (consumables 1 week [3]) | **4.0 (est.)** | a 1,067 s tank |
| `ceiling_ft` | none published | **65,000** | 1,300 u, the game's ceiling |
| `engines` | four 4L4s [3][5] | **2 nodes**, one a side, a wing pair each; the game's **FJ-77** jets | |
| `guns` | four KX9s [1][2][3] | **4 L-7 entries, 1 barrel each**: 20 mm-equivalent laser bolts, 1,000 rpm and 200 rounds a cannon, one at each S-foil tip (±14.4 u across, ±2.70 u up or down), `GunType::XWingLaser` | 800 rounds; 12 s on the trigger |
| `bomb_lb`, `bombs` | two MG7 torpedo launchers [3] | **0, 0** | none |
| Hit points | deflector shields, titanium hull [2][3] | engine **60**, each wing **60**, fuselage **100**, tail **50** (390 in all) | |
| `size` | | **1.25** | area rule against the P-36A's 29 × 22 u |
| `model` | T-65B [2][3] | `ModelId::XWing` | |
| `jet`, `panel` | | **true**, **Starling** | constant thrust, no propeller, its own Starling panel |
| `secret` | | **true** | code or `--xwing`; no fits, no points, session-only |

The climb's code note cites the 3,700 G peak acceleration [2][3], kept inside the game's 65,000 ft
ceiling; no real climb rate is published. The turn's 8 s is a game estimate for a ship of its
published manoeuvrability; the game's turn factor makes it a 200°/s full circle.

## What the game makes of it

- **A jet, for the game's rules.** `jet = true`: constant thrust up to its top speed, no
  propeller, the 65,000 ft ceiling and its own dark, round-dial **Starling panel**
  (`starling_panel.md`), not the F-22A's jet panel. It has a round radar and the L-7 readout.
- **Four engines, two nodes.** The four engines (T-65B-inspired) are grouped as a wing pair each
  side, one engine node a side (they are not in the body, as the F-22A's are); the game's engine
  sound row calls them **FJ-77** (`design/sound_engines.md`). A hit that takes the node or its
  wing loses that pair and half the thrust; each node has 60 hit points.
- **Four cannons, one per S-foil tip.** The four **L-7** laser cannons are four separate gun entries,
  one at each S-foil tip: upper left, upper right, lower left and lower right, at ±14.4 u across
  and ±2.70 u up or down, the heights the model's cannon muzzles are drawn at. Each fires a single
  bolt: the game's 20 mm calibre stands in for the laser cannon, at 1,000 rounds a minute and 200
  rounds a cannon (12 s on the trigger and 800 rounds in all, the same weight of fire and
  ammunition as the two-pair stand-in it first used). Every round is a tracer, so every shot is
  seen: a red-orange bolt 9 u long and three pixels wide, with a pale core and tip
  (`game/main.cpp`, `draw_scene`), not a yellow tracer. **No bombs:** the game has no proton
  torpedo, so the two MG7 launchers and their six torpedoes are not modelled.
- **Its laser sound.** `assets/sound/guns/xwing-laser.txt` is the game's 29th gun type and its only
  laser (`GunType::XWingLaser`, internal spec `xwing-laser`; in game the **L-7**): a bright falling chirp, 2,400 Hz down to 500 Hz
  over 0.11 s, the *Star Wars* "pew", synthesized by the gun model's laser branch
  (`core/gun_model.cpp`, `render_laser`), not sampled (`design/sound_guns.md`, A laser's bolt). It
  takes no firearm's action, weight or recoil: its 20 mm calibre gives the bolt's damage and hit
  sound, and the 20 mm shell's 55.1 kJ is a stand-in for its level. The four cannons are four
  slots of the one gun voice, each at 1,000 rounds a minute, firing together as a quad burst
  (a laser skips the gun voice's start delay) with each shot's own variant, pitch and noise;
  the balance row keeps the XF-77 Starling's guns as loud as the others' (`core/balance.cpp`).
- **Deflector shields as hit points.** The game has no separate shield. Its deflector shields are
  extra hit points: engine 60 (two nodes), each wing 60 (two wings), fuselage 100, tail 50: 390 in
  all, against the P-26A's 210 (40 + 2 × 40 + 60 + 30) and the F-22A's 500 (2 × 80 + 2 × 80 + 120 +
  60).
- **No fits or upgrades.** It has no fitting screen, and nothing to buy in the hangar, at base or
  in training: no bomb sight, flaps, armour, ammunition boxes or bombs. It is flown as built.
- **The plane list and the protocol.** `kNetProtocol` (`core/net_msg.hpp`) is 17 for it in the
  shared plane list, as a plane crosses as its number (`design/multiplayer.md`). It is not offered
  on a multiplayer save, but a developer host (`--host --plane xwing`) sends it like any other
  plane.
- **No points; session-only; never an enemy.** It earns no points or banked score (kills still
  count), and nothing about it is saved, in the save slots or `settings.txt`. It is outside both
  trees, so no enemy flies it; it is not offered on a multiplayer save, as the F-22A isn't. Its
  SOS escort, if called, is the US line's last plane (the P-51D), as for the F-22A.
- **Unlocking.** Type **STARFIGHTER** on the plane screen, in the campaign or training: in either
  case, with no time limit, a wrong letter or any other key starts over, and the letters keep
  their usual jobs. It appears as a FREE row on the US tab beside the F-22A Raptor's: on 1931-39 the
  F-22A is the fourth row and the XF-77 Starling the fifth, under the three pre-war planes; with only the
  XF-77 Starling unlocked, its row sits directly under the planes (fourth on 1931-39). Each code is
  its own: RAPTOR still opens the F-22A, not the XF-77 Starling. A developer can open it unlocked with
  `--xwing` and fly it at once with `--plane xwing`; `--raptor` and `--plane f22` remain the
  F-22A's, as before. On a pad, with Select held, its sequence is the Konami code
  (`controller.md`): Up, Up, Down, Down, Left, Right, Left, Right.
- **Size and model.** `size` 1.25 by the area rule against the P-36A: 29.7 × 33.8 u against
  29 × 22 gives sqrt(1003.9 / 638) = 1.25. At 1.3 ft per u, the model is 29.7 u across (11.76 m),
  33.8 u long (13.4 m) and 6.1 u high (2.4 m): off-white and light grey with red stripes, a dark
  bubble canopy at mid-body, the blue-and-white astromech dome behind it between the engine pods, four
  S-foils open in an X, four engine pods with a red glow, and four wingtip cannons. No national
  insignia and no spinner. It is original block art; no images or other art are copied. It takes
  **two sprite cells** (`model_cells` = 2, as the F-22A does): its 33.8 u length fills 47.8 px of
  a fighter's 48 px cell at heading 90 and full size (the 29.7 u span alone reaches 42.0 px), so
  only the length forces the double cell (`core/fighter.hpp`).
- **Layout from the reference views.** The canopy sits at 51-62% of the length from the nose, the astromech dome
  at about 67%, the engine-pod fronts at about 72%, the S-foil roots at 73-88%, and the wingtip
  cannon tips reach forward to about 42% (checked against the T-65B top/side blueprint and
  papercraft views kept in `../WingsOfFreedom-references/xwing/`).
- **Sound and crash.** Its engine row is `FJ-77` in the game's jet family
  (`core/engine_sound.cpp`); its hits are all metal, the titanium alloy hull and S-foils
  (`core/hit_sound.cpp`); its crash weight is 10,000 kg, the 10 metric tons
  (`core/crash_sound.cpp`); its guns are `xwing-laser`, the game's one laser (above), with their
  balance row in `core/balance.cpp`.

## Sources

1. [StarWars.com Databank: X-wing Starfighter](https://www.starwars.com/databank/x-wing-starfighter)
   (length 13.4 m; four laser cannons and two proton torpedo launchers; astromech co-pilot; its
   film appearances)
2. [Wikipedia: X-wing fighter](https://en.wikipedia.org/wiki/X-wing_fighter) (the T-65B: 13.4 m,
   11.76 m wide, 2.4 m high, 10 metric tons, 1,050 km/h / 652 mph, 3,700 G, 100 MGLT, 1.0 HCR, four
   fusial thrust engines, four laser cannons, two proton torpedo launchers, deflector shields,
   titanium alloy hull, one pilot and one astromech, 1977 debut)
3. [Wookieepedia: T-65B X-wing starfighter](https://starwars.fandom.com/wiki/T-65B_X-wing_starfighter)
   (read through Fandom's API; the article page itself returned HTTP 403: its infobox's 12.5 m
   length, 11 m width, 4.4 m height, 10 metric tons, 3,700 G, 100 MGLT, 1,050 km/h, four Incom 4L4
   fusial thrust engines, four Taim & Bak KX9 laser cannons, two Krupx MG7 proton torpedo launchers
   with six torpedoes, Class 1 hyperdrive, Chempat "Defender" deflector shield, titanium alloy
   hull, one pilot and one astromech, 1 week consumables, the conflict tag and the 18,000 kg in its
   text)
4. [Wikipedia (French): X-wing](https://fr.wikipedia.org/wiki/X-wing) (12.5 m long, 11.4 m wide,
   2.3 m high; 4 KX9 and 2 MG7; one pilot and one astromech; first appearance 1977)
5. [Wikipedia (Russian): X-wing](https://ru.wikipedia.org/wiki/X-wing) (12.5 m long; four Incom
   4L4 engines; 4 KX9 or IX4; proton torpedo launchers; one pilot and one astromech; 1,050 km/h)
