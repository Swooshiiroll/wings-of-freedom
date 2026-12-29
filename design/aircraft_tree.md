# The aircraft tree

You start in an early fighter and earn better ones. Written from the owner's answers of
2026-11-27 (six question rounds), after the owner called the P-26A a testing stand-in.

Built in two pull requests: **the planes**, then **points, the hangar and upgrades**.
The bombers (`flight.md`, Bombers) come after both. Numbers marked **(start)** are tuning values.

**This three-step tree is being extended** (owner, 2026-12-04, #242): `aircraft_roster.md` makes it
a line of about 12 fighters a nation for the US, Germany and the UK, 1931 to 1945, with notable
sub-versions as planes, open by points (not in order) and shown in pages by era in the hangar. The
steps below are the first of them for the US and Germany. Where the two docs differ on unlocking,
prices and the hangar, the roster is the newer.

## The tree

| Step | US | Germany | UK (#250) |
|---|---|---|---|
| 1 (you start here) | Boeing P-12E (1931) | Arado Ar 65E (1933) | Hawker Fury I (1931) |
| 2 | Boeing P-26A (1934) | Heinkel He 51B (1935) | Gloster Gauntlet II (1936) |
| 3 | Curtiss P-36A (1938) | Messerschmitt Bf 109B (1937) | Gloster Gladiator I (1937) |
| 4 | | | Hawker Hurricane I (1938) |
| 5 | | | Supermarine Spitfire I (1939) |

Their real stats, looks and sources are in `planes.md`.

- **The P-26A starts with two .30s.** Its .50 becomes an upgrade.
- A developer can fly any of them at once with `--plane`, without the hangar.

## Enemy fighters grow with the waves

The enemy's fighters come from its own tree, whatever you fly (`wave.tier_every`, 3 (start); it
was 4 while the lines had three steps, #246):

| Waves | Enemy fighters |
|---|---|
| 1-3 | step 1 |
| 4-6 | steps 1 and 2, mixed |
| 7-9 | steps 2 and 3, mixed |
| 10-12 | steps 3 and 4, mixed |
| and so on | one step more every 3 waves, to the line's last |

A starter is much slower than the types it meets from wave 4.

## Points

- **Kills:** fighters **100**, bombers **250**; flak guns **50** (light) and **150** (heavy), also in
  chains. Light and heavy plane types get their own values later.
- **Chains:** a kill within **20 s** of the last raises the multiplier by **0.5** (x1, x1.5, x2 …
  up to **x4**). 20 s without a kill resets it.
- **Banking:** points are banked **each time you land** at base (`base.md`). Dying loses what you
  earned since your last landing; quitting or restarting does too. A plane going down isn't "home".
- **Landing bonus**, added together:
  - by how damaged you are: **+50%** untouched, else **+10%** to **+100%** (the tiers, `base.md`);
  - **+10%** for each wave that arrived since you took off.
- An **SOS landing** banks half.
- **Separate** US and German points.
- **Waves flown** are the waves that arrived while you were flying.
- The dashboard shows this run's points and the chain.
- **Prices (start):** a step 2 fighter **3,000** (2-3 good runs), step 3 **8,000**. Upgrades: guns
  and engine 800, fuel and bombs 500, armour 400, bomb sight 300, fire suppression 500, second
  bottle 400, larger ammunition boxes 500, extra ammunition boxes 800, flaps 400.

## Upgrades

*To be replaced by part-by-part fitting (`hangar_parts.md`, #262): each part a ladder of the
plane's real fits, chosen on a fitting screen. The rows below are how it works until that is built.*

Per plane, bought once. **R** is a real fit of that type or a close variant, **F** a field mod
(pilots did refit their own planes).

| US | P-12E | P-26A | P-36A |
|---|---|---|---|
| Guns | .50 replaces a .30 (R) | .50 replaces a .30 (R) | two wing .30s, P-36C (R) |
| Engine | 600 hp, P-12F (R) | fuel-injected, P-26B, tuned (R) | 1,200 hp, P-36C (R) |
| Fuel | belly tank (R; owner, 2026-12-06) | belly tank (F) | auxiliary tank (R; owner, 2026-12-06) |
| Armour | seat plate (F) | seat plate (F) | plate and sealed tank, P-36G (R, est.) |
| Bombs | 4 × 122 lb (F) | 4 × 100 lb (F) | 2 × 100 lb wing racks (R, est.) |

| Germany | Ar 65E | He 51B | Bf 109B |
|---|---|---|---|
| Guns | third MG 17 (F) | third MG 17 (F) | two wing MG 17s, C-1 (R) |
| Engine | boosted BMW VI (F) | boosted BMW VI (F) | injected Jumo 210Ga, C-1 (R) |
| Fuel | belly tank (F) | 170 L tank, B-1 (R) | drop tank (F) |
| Armour | seat plate (F) | seat plate (F) | seat plate (F) |
| Bombs | 6 × 10 kg magazine, Ar 65a (R) | 4 × 50 kg, C-1 (R) | 4 × 50 kg belly rack (F) |

The UK's (owner, 2026-12-04, #250; sources in `planes/<id>.md`):

| UK | Fury I | Gauntlet II | Gladiator I | Hurricane I | Spitfire I |
|---|---|---|---|---|---|
| Guns | two wing .303s, Yugoslav (R) | two wing Brownings (F) | four Brownings replace the Vickers and Lewis (R) | 12 Brownings, IIB (R) | two 20 mm in the inner pairs' place, Mk IB (R) |
| Engine | 640 hp Kestrel VI, Fury II (R) | Mercury IX (F) | Mercury VIIIA, Mk II (R) | 100 octane, +12 lb boost (R) | 100 octane, +12 lb boost (R) |
| Fuel | belly tank (F) | belly tank (F) | belly tank (F) | 2 × 40 gal wing tanks (R) | 40 gal tank, Mk II LR (R) |
| Armour | seat plate (F) | seat plate (F) | seat plate (F) | armour and armoured screen (R) | seat and head armour (R) |
| Bombs | 4 × 20 lb, Nimrod (R) | 4 × 20 lb (R) | 4 × 12 kg, F 19 (R) | 2 × 250 lb, IIB (R) | 2 × 250 lb (F) |

The Hurricane's and Spitfire's eight guns are four entries of a pair each (the IIB's twelve, four of
three): each at the rate and rounds of its guns together, so their real fire is kept within four
gun entries; the hangar counts every gun (owner, #250).

Every plane also has a **bomb sight**: the impact marker. Without it there is no marker (F4 stays
a developer switch, in Training only).

And two for engine fire (`damage.md`): **Fire suppression** (the extinguisher no longer leaves the
engine in limp mode) and **Second bottle** (a second use; needs the first).

And two for ammunition (owner, 2026-11-29): **Larger ammo boxes** (+50% rounds for every gun the
pilot fires, the guns upgrade's too) and **Extra ammo boxes** (double in all; needs the first).
No cost in flight.

**Flaps** (owner, 2026-12-01), for the planes that came without them: the P-12E, P-26A, Ar 65E,
He 51B, Fury I and Gauntlet II (the Gladiator I, Hurricane I and Spitfire I had them from the
factory). Fitted, they always work (owner, 2026-12-01): the stall speed is **11%** lower
(`upgrade.flap_stall`) at any speed, turns included, with no key and no drag, and the dial's red arc
sits lower from the start. The P-26A's were
a real retrofit (R); on the others they're a field mod (F). The P-36A and Bf 109B had them from the
factory, already counted in their stall speeds, and show them as **Factory**, as does every
fighter from each line's third on. That's eleven a plane.

**What a plane came with** (owner, 2026-12-04, #246: C6 and E3) shows as **Factory** too, already
in effect, with nothing to buy (`factory_fit`): the armour and sealed tanks of the P-40E, F4F-4
and P-38F (in force from the start; since armour by zone, #315, they can be taken off to save
their weight, `armour.md`), and the P-40E's six .50s, its guns row.

**The rear gunner** (owner, 2026-12-04, #246) is a twelfth upgrade, **REAR GUNNER**, on its own
row shown only on the planes that carried one (the Bf 110C, and the Ju 87D's `REAR GUNNER (MG
81Z)`), at its own price (`price.gunner`, the guns' 800 to start). Without it the gun isn't
carried: silent, and no gunner to hit. The ammunition boxes add to its rounds too (C5).

**Tiers share a row** (owner, 2026-11-29): fire suppression with its second bottle, and the two
ammunition upgrades, are one row each, **Fire suppression** and **Ammo boxes**. On the fitting
screen (`hangar_parts.md`, #262) each row is a part, its tiers the steps of its ladder: nine parts,
ten on a plane with a rear gunner.

**Effects (start):** engine about +10% speed and +13% climb (owner, 2026-11-29); fuel +40-50%
endurance; armour, by zone since #315 (`armour.md`), halves the rounds and bursts on each zone it
covers, and sealed tanks halve fuel leaks. Tanks can't be dropped.

## Screens

- **Hangar** (the plane screen, `menus.md`): a nation tab, points, your tree (owned, or its
  price), the highlighted plane's stats as fitted, **Fly**, **Reset progress** and **Quit**. Its
  upgrades are on its fitting screen (`hangar_parts.md`, #262). Keyboard and
  mouse; Esc goes back.
  - Planes are **open by points**, in any order (`aircraft_roster.md`, owner 2026-12-04); before,
    the third needed the second.
  - Buying and resetting take **two presses**; moving away cancels.
  - **Reset progress** erases the nation shown, not the others, in the slot being played.
  - Choosing a plane you own makes it the one you fly.
  - Choosing or buying a plane makes it the one you fly and opens its fitting screen; back from
    it, the cursor is on **Fly** (owner, 2026-12-06; before, it went straight to Fly).
- **At base** (`base.md`): the sortie's report and what it banked, then Take off, Shop or Stand
  down.
- **Run summary:** how it ended, time, kills, what was lost, your landings and the total banked.
  The end menu under it (`menus.md`, #234) flies again or goes to the hangar, Options, the main
  menu or Quit.
- The **dashboard strip** shows the wave, kills, this run's points and the chain. (The gun aim and
  auto-leveling words left it to make room; F3 shows the new aim for a moment.)
- Progress is saved in the save slot chosen from the title (`saves.md`): `saves/<name>.txt` in the
  game directory, shared by every installed version. It's saved after every purchase and banked
  run, and when the slot is opened. The developer options below never save. (Before slots, it
  was `progress.txt` next to the game; that file is no longer read.)

## Developer options

`--plane ID` and `--fits LIST` (`engine=2,guns=1`, or `all`; #267) fly at once; `--points N`, `--unlock-all` set up the hangar;
`--raptor` (as before) opens the F-22A unlocked, and `--xwing` the XF-77 Starling; `--plane f22`
and `--plane xwing` fly them directly. `--menu hangar` with `--shot` saves its screen.

## Not in this

Flying the bombers (the enemy raids are in `flight.md`), pilots and the campaign (v0.2), and later eras.

## The secret planes

(owner, 2026-11-30; the XF-77 Starling added 2026-12-28) Two hidden planes for fun, both outside the
historical lines and kept out of the campaign's economy:

- **Lockheed Martin F-22A Raptor** (`f22`): the first secret plane, its real stats at the usual
  scale (`planes.md`), far beyond anything else.
- **XF-77 Starling** (`xwing`, the internal id it kept from its inspiration): the second, a
  fictional 1977 US starfighter easter egg and the game's one exception to the real-aircraft rule.
  Its shape and figures are inspired by the Incom T-65B X-wing from *Star Wars*; its own name,
  guns and cockpit are original. Its figures, sources and game values are in `planes/xwing.md`.

- **Unlocking:** type **RAPTOR** on the plane screen, in the campaign or training (`menus.md`), for
  the F-22A, or **STARFIGHTER** for the XF-77 Starling. Nothing announces either: the plane just
  appears. Each code is its own; the case doesn't matter, there is no time limit, a wrong letter
  or any other key starts over, and the letters keep their usual jobs while you type (A moves
  left, S moves down, W moves up).
  On a pad, with Select held, the F-22A's sequence is in `controller.md`; the XF-77 Starling's is the
  Konami sequence, Up, Up, Down, Down, Left, Right, Left, Right.
- **Two FREE rows on the US tab**, under the page's planes: on 1931-39, after the three pre-war
  fighters, the F-22A is the fourth row and the XF-77 Starling the fifth. Germany and the other
  nations never get either. With only the XF-77 Starling unlocked, its row sits directly under the
  page's planes
  (fourth on 1931-39). Reset progress leaves them.
- **Until the game closes.** Nothing about either is saved, in `progress.txt` or `settings.txt`.
  Neither is offered on a multiplayer save.
- **No points** are earned or banked in either. Kills still count.
- **No upgrades**, in the hangar, at base or in training: no fitting screen, and no bombs. The
  XF-77 Starling's proton torpedoes aren't modelled.
- **Outside both trees**, so no enemy flies either.
- **Dashboards:** the F-22A keeps its own glass-cockpit **jet panel**, with a radar
  (`jet_panel.md`); the XF-77 Starling has its own dark, round-dial **Starling panel**
  (`starling_panel.md`).
