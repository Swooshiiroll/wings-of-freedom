# Sound S2.2: guns and hits (#408)

> **Status: confirmed by the owner (2026-12-20, rounds 1-3).** Phase 2 of S2 (#211). Each real gun type gets
> its own sound at its real rate of fire, and hits sound by calibre and by what they strike,
> loudest on your own plane. The owner's answers of 2026-12-19 and 2026-12-20 are in Decided at
> the end (rows 1-9). Anything they don't settle is in Open questions, each with a
> recommendation. Nothing here changes the simulation's results, sync or saves. The audio engine
> is `design/sound.md`, and the engines' model is `design/sound_engine_model.md`.
>
> **The XF-77 Starling's laser (2026-12-28):** the easter egg's `xwing-laser` (the L-7 in game), a
> 29th gun type and the model's one laser (A laser's bolt), heard and approved by the owner.
> Nothing else about the guns changes.

## At a glance

- **28 real gun types** in the game (22, and Japan's six), from the Vickers .303 to the M61A2, each at the rate its
  data gives (Guns in the game), and **one laser**: the XF-77 Starling's L-7 (spec id
  `xwing-laser`), the game's only fictional gun (A laser's bolt).
- **A small gun model**, not recipes. Each gun type has a spec file of real figures: muzzle
  energy, action, cycle and weight (the laser's `laser` line takes the place of the action, weight
  and recoil). At load, the spec builds a few shot tables, the way the engine model builds from
  real specs. It is integer-only and deterministic (The gun model).
- **One gun voice per firing plane**, not one per shot. Inside it, each real gun is a barrel with
  its own clock, a little off the others' rate and phase. Eight Brownings become eight rhythms
  drifting in and out of step: a thick roar. The shot count matches the simulation's exactly.
- **Hits by calibre × surface:** fabric, metal, an engine's block, armour and wood. The surface is
  chosen per part, from a construction table covering all 56 planes.
- **Near misses** crack by calibre (the real N-wave), with a whizz on very close passes. **An
  empty-gun click** sounds in your cockpit.
- **Most of it is derived in the front end** from what the simulation already sends. The main
  session adds three things: a gun-type id on the gun data, the gun's slot on each round, and the
  slot on the hit event. These are data only, with a protocol bump. No per-shot event.
- **Japan's guns** (asked for by the contributor, 2026-12-22): six more types, which
  Japan's twelve fighters carry (Japan's guns, at the end).
- **The carried notes are settled:**
  - your own sounds are kept and never dropped;
  - the mixer tells the main thread about each voice it drops, so a dropped voice can come back;
  - the drop order counts the type volume;
  - the pause fade is rounded once.

## The owner's decisions

Two rounds:

- **Round 1 (2026-12-19), rows 1-4:** whose guns and which hits are heard; the out-of-step roar;
  the surfaces.
- **Round 2 (2026-12-20), rows 5-9:** surfaces per part by real construction; your hits as
  feedback; the click and near misses in, ground strikes out; your own guns in ARCADE and
  SIMULATION.

The table with each answer and where this spec carries it out is Decided, at the end.

## What changes and what stays

| | What |
|---|---|
| **New: sound (`wof-sound`)** | `core/gun_model`: the gun spec files and the shot tables. `assets/sound/guns/<type>.txt`. The gun voice in `core/mixer`. Hit, near-miss and click banks. `core/gun_listen`: the pure front-end logic for firing, hits and near misses, as `core/engine_listen` is for engines. The construction table. New `sound.*` tuning keys. Sheet and board cases. Tests. |
| **New: main session (simulation data)** | E1 to E3 (The events): a `GunType` id and `synced` bit on `GunSpec` and `FitGun`; `Round::gun`; the gun slot on `RoundHitPlane`. A `kNetProtocol` bump. The Guns row in Options > Audio turned on. |
| **Changes in the mixer** | A keep flag. Drop notices. The drop order by heard gain, type volume included. The pause share applied once. |
| **Stays** | The simulation's results. The synth and its five golden hashes. The engine model. The recipes. The outside rule, `Ear::outside` (falloff, pan, Doppler, muffles). Light flak guns' own reports stay with #409; their rounds' hits and near misses are heard here. |
| **Goes** | `assets/sound/draft-gun-burst.txt`, the board's draft (six cracks 75 ms apart), at build step B, once real guns play. |

## The guns in the game

### The gun types

Each type but one is a real gun with its own sound. The id names its spec file. *Rate* is the real
cyclic rate of one gun. *Game* is the rate the game's data uses for one gun: `GunSpec::rpm`
divided by `barrels`. The exception is `xwing-laser`: the XF-77 Starling's L-7 laser cannon
(`design/planes/xwing.md`; the T-65B's Taim & Bak KX9 in its research basis), the game's one
fictional gun, which fires a falling chirp rather than a muzzle report.

| Id | Real gun | Game calibre | Real rate | Game | Muzzle velocity | Projectile | Action | Sources |
|---|---|---|---|---|---|---|---|---|
| `browning-303` | Browning .303 Mk II | Rifle | 1,150 | 1,150 wing; 1,000 synchronised | 750 m/s | 10.6 g | short recoil; open bolt in British service *nc* | S1 S14 |
| `vickers-303` | Vickers .303 (aircraft) | Rifle | 850 synchronised | 850 | 744 m/s | 11.3 g | recoil, toggle lock, closed bolt | S8 [planes 40] |
| `lewis-303` | Lewis (aircraft, Mk III) | Rifle | about 800 (1918 aircraft); 700 (Mk III page) | 800; 700 on the Heyford | 744 m/s | 11.3 g | gas, rotating open bolt, 97-round pan | S9 [planes 41, 54] |
| `vickers-k` | Vickers K (VGO) | Rifle | 950-1,200 | 950 | 760 m/s | 11.3 g | gas, open bolt, 100-round pan (96-97 loaded) | S10 |
| `browning-30` | .30 Browning M2 (aircraft) | Rifle | 1,200 (1,200-1,500) | 1,000 synchronised; 1,200 P-40B wings; 1,000 P-36A wings (Q13a) | 870 m/s | 10.5 g | short recoil, closed bolt | S1 S14 |
| `browning-50` | .50 Browning AN/M2 | Heavy | 750-850 | 800 wing; 600 synchronised; 850 P-38 nose | 880-890 m/s | 43.3 g | short recoil, closed bolt | S2 S14 |
| `mg17` | MG 17 | Rifle | 1,200 | 1,000 synchronised; 1,200 wing and nose | 775 m/s | 10.8 g | recoil, closed bolt | S3 S14 |
| `mg15` | MG 15 | Rifle | 1,000-1,050 | 1,000 | 755 m/s | 10.8 g *nc* | recoil, open bolt, 75-round saddle drum | S11 |
| `mg81` | MG 81 / MG 81Z | Rifle | 1,400-1,600 a gun; 2,800-3,200 the Z pair | 1,500 a gun | 705-745 m/s | 10.8 g | recoil, gas-assisted, open bolt | S12 S14 |
| `mg131` | MG 131 | Heavy | 900 | 750 (est.) (Q13d) | 730 m/s | 36.2 g | short recoil, open bolt, electric priming | S6 S14 |
| `mg-ff` | MG FF and FF/M | Cannon20 | 520-540 | 520; 530 on the Bf 110 | 600 m/s (FF), 640 (FF/M) | 134 g (FF), 104 g (FF/M) | API blowback | S7 S14 [cal 2] |
| `mg151-20` | MG 151/20 | Cannon20 | 600-750 (700-750) | 700 | 705-805 m/s; 725 average | 105 g | short recoil, open bolt | S4 S14 |
| `hispano-ii` | Hispano Mk II | Cannon20 | 600 (600-700) | 650 (est.) | 880 m/s | 130 g | gas-unlocked delayed blowback, closed bolt | S5 S14 |
| `hispano-v` | Hispano Mk V | Cannon20 | 700-750 | 750 | 840 m/s | 130 g | the same, a shorter barrel | S5 S14 |
| `an-m2-20` | US M1 and AN/M2 20 mm | Cannon20 | 650-700 | 650 | 870 m/s | 130 g | the same as the Hispano | S5 |
| `madsen-23` | Madsen 23 mm | Cannon23 | 400 (est.) | 400 | 730 m/s (weak) | 175 g (weak) | recoil *nc* | [cal 17] |
| `mk108` | MK 108 | Cannon30 | 600-650 | 650 | 505 m/s | 330 g (85 g RDX) | API blowback, open bolt | S14 [cal 1, 2] |
| `mk101` | MK 101 | Cannon30L | 230-260 | 245 | 920 m/s | 330 g | recoil | S14 [cal 2, 3] |
| `bk37` | BK 3,7 | Cannon37 | 160 | 160 | 810 m/s | 660 g | recoil, 6-round clips | S14 [cal 2, 7-9] |
| `vickers-s` | Vickers S 40 mm | Cannon40 | 100 | 100 | 570 m/s (1,870 ft/s) | 1,361 g solid shot | long recoil *nc*, 15-round magazine | S15 |
| `molins-57` | Molins 6-pdr (Class M) | Cannon57 | about 55 | 55 | 892 m/s | 2,860 g solid shot | autoloader | S16 [cal 12] |
| `m61a2` | M61A2 | Cannon20 | 4,000 or 6,000 (switchable) | 6,000 | 1,050 m/s *nc* | about 100 g *nc* | electric rotary, 6 barrels | S13 |
| `xwing-laser` | L-7 laser cannon (the XF-77 Starling) | Cannon20 | — | 1,000 | — | — | laser: a falling chirp, no mechanism | [xwing] |

*nc*: not confirmed. [cal n] is a source in `design/calibres.md`, and [planes n] one in
`design/planes.md`; [xwing] is `design/planes/xwing.md`.

### Who carries which

Fits are written `plane step` (the ladder's GUNS step; 0 is the plane's stock guns). The rate is
one gun's, in the game's data.

| Id | Planes and fits |
|---|---|
| `browning-303` | **Gladiator I:** 2 (4 guns: fuselage pair 1,000, wings 1,150); 3 (6 guns). **Hurricane I:** 0 (8). **Spitfire I:** 0 (8); 2 (4). **Beaufighter I:** 0-1 (6 in the wings). **Hurricane IIc:** 1 (12); 2 (2 tracer guns). **Spitfire Vb:** 0-1 (4). **Typhoon Ib:** 1 (12). **Spitfire IX:** 0 (4). **Mosquito VI:** 0-2 (4 in the nose). **Blenheim I:** the fixed gun, 1,140, data only. |
| `vickers-303` | **Fury I:** 0-1 (2 on the cowling). **Gauntlet II:** 0-1 (2 fuselage). **Gladiator I:** 0-1 (2 fuselage). |
| `lewis-303` | **Gladiator I:** 0 (2 under the wings, 800). **Gauntlet II:** 1 (4 in the wings, 800). **Heyford:** 3 gunners, 700. |
| `vickers-k` | **Gladiator I:** 1 (2 wing guns). **Blenheim I:** the dorsal gunner. |
| `browning-30` | **P-26A:** 0-1. **P-12E:** 0-1. **P-36A:** 0-3 (cowl and wings). **P-40B:** 0 (4 in the wings, 1,200). **B-10B and B-6A:** 3 gunners each (S24, S25). |
| `browning-50` | **P-26A, P-12E:** 1 (one cowl gun, 600). **P-36A:** 0 and 3 (cowl, 600). **P-40B:** 0 (2 cowl, 600); 1 (4 wing, 800). **P-40E:** 0 (6). **F4F-4:** 0 (6); 1 (4). **P-38F:** 0-1 (4 in the nose, 850). **Spitfire IX:** 1 (2). **P-47D:** 0 (8). **F6F-3:** 0 (6); 2 (4). **P-51B:** 0 (4). **F4U-1D:** 0 (6). **P-51D:** 0 (6); 1 (4). |
| `mg17` | **He 51B, Ar 65E:** 0-1 (2-3, 1,000). **Bf 109B:** 0-3 (2-5, 1,000; Q13b). **Bf 109E-3, F-4:** 2 cowl, 1,000. **Fw 190A-3:** 0-2 (2 cowl, 1,000). **Bf 110C:** 0-4 (4 in the nose, 1,200). **Ju 87D:** 0 (2 wing, 1,200). |
| `mg15` | **Bf 110C:** the rear gunner. **He 111B-2, Do 23G:** 3 gunners each. |
| `mg81` | **Ju 87D:** the rear gunner's MG 81Z (3,000 the pair); 1, the WB 81 pods (12 guns, 1,500 each). |
| `mg131` | **Bf 109G-6:** 0, 1 (2 cowl). **Fw 190A-8, F-8, D-9:** 0 (2 cowl). |
| `mg-ff` | **Bf 109E-3:** 0 (2 wing); 1 (and one in the hub). **Fw 190A-3:** 0 (2 outer). **Bf 110C:** 0, 1, 3, 5 (2 in the nose, 530; kept "as built" at 3 and 5). |
| `mg151-20` | **Bf 109F-4:** 0 (hub); 1 (and 2 gondolas). **Fw 190A-3:** 0 (2 roots); 1 (4); 2 (6). **Bf 110C:** 2-3. **Ju 87D:** 2. **Bf 109G-6:** 0 (hub); 1 (3). **Fw 190A-8:** 0 (4); 1 (6). **Fw 190F-8:** 0 (2); 1 (6). **Fw 190D-9:** 0 (2); 2 (3). |
| `hispano-ii` | **Hurricane I:** 1 (4). **Spitfire I:** 1-2 (2, drum-fed). **Beaufighter I:** 0-1 (4). **Hurricane IIc:** 0 (4). **Spitfire Vb:** 0-1 (2); 2 (4). **Typhoon Ib:** 0 (4). **Spitfire IX:** 0-1 (2). **Mosquito VI:** 0-1 (4 under the floor). **Tempest V:** 0 (4). |
| `hispano-v` | **Tempest V:** 1 (4, 750). |
| `an-m2-20` | **P-38F:** 0 (1); 1 (2). **F6F-3:** 1 (4); 2 (2). **P-51B:** 1 (4, the Allison P-51's: US-built guns *nc*). **F4U-1D:** 1 (4). |
| `madsen-23` | **P-36A:** 4 (2 under the wings). |
| `mk108` | **Bf 110C:** 5 (2). **Bf 109G-6:** 2 (hub); 3 (2 gondolas); 4 (3). **Fw 190A-8:** 2 (2). **Fw 190D-9:** 1 (2). |
| `mk101` | **Bf 110C:** 1 (1 under the fuselage). |
| `bk37` | **Bf 110C:** 4 (1). **Ju 87D:** 3 (2 pods). |
| `vickers-s` | **Hurricane IIc:** 2 (2 pods). |
| `molins-57` | **Mosquito VI:** 2 (1). |
| `m61a2` | **F-22A** (1). |
| `xwing-laser` | **XF-77 Starling** (4: one at each S-foil tip, upper and lower on either side, 1,000 a minute each). |

- **The Fury I's Yugoslav wing guns** (GUNS 1: 1,000 est.) are of unknown type: the ladder gives
  no calibre beyond 7.7 mm. Q13e.
- **Bombers are out of the game for now** (`kBombersInGame`, #283). Their gunners are designed
  for here, and are heard once the bombers return.
- **Light flak fires rounds too.** The rounds belong to the MG 34, the 2 cm Flak 30, the
  water-cooled .50, the 37 mm M1, the Vickers .303 AA and the 2-pdr pom-pom (`design/planes.md`,
  Flak). Their hits and near misses are heard here, at the calibre of the flak gun's kind:
  `owner` −2 − the gun's index gives the gun, and its `FlakStats` give the kind. The guns' own
  reports are #409's.

### What the data can't say today

Neither `GunSpec` nor `FitGun` names the gun: only its calibre. A Rifle entry could be a Vickers,
a Lewis, a Browning or an MG 17. So each needs a type id, and a `synced` bit for guns that fire
through the propeller (E1). The rates that look wrong are Q13. The game isn't changed for them,
and the sound plays the game's rate either way.

## How a gun sounds

### The report

- **The muzzle blast.** The gas leaving the muzzle makes a shock: one sharp positive pressure
  peak, then a longer, shallower negative phase. This is the Friedlander shape.
- **Its size grows with the cube root of its energy** (Hopkinson-Cranz blast scaling, S28): the
  positive phase lengthens, and the pitch falls, with E^(1/3). The spec takes muzzle energy
  (½ m v²) as the proxy for the gas's energy *nc*.
- **A gun's report:**
  - its length scale is s = (E / 3.0 kJ)^(1/3), from the .303's 3.0 kJ;
  - its centre is 1,600 Hz / s (the .303's 1,600 Hz is a start value, est.);
  - its level is 5 log10(E / 3.0 kJ) dB over the .303's.

  That level is half the real spread (a tuning key, `sound.gun_level_spread`, start 0.5). It
  keeps the 57 mm 13 dB over a .303 rather than 26 dB, so the light guns stay heard.
- **A short barrel blasts harder** (more pressure left at the muzzle). Each spec has a `blast`
  trim in dB, start 0, set by ear.
- **The report is a crack and a body** (step A2, decided 26; all est., set by ear):
  - **The crack:** the Friedlander pulse, with the gas's turbulent noise round the centre
    (band-passed at it, Q 0.8, dying over 5 ms × s).
  - **The crack's start** (decided 45): it rises over 0.4 ms × s (`kCrackRiseUs`; 0.4 ms on a .303,
    2.9 ms on the 57 mm), a smooth step from nothing, before it's brought to its level. It had
    started at full height at once, which the owner heard as a tick on the front of each shot.
  - **The body:** the gas's lower roar. Noise from a tenth of the centre to half of it, rising
    over 0.5 ms × s and dying over 10 ms × s, 2 dB under the crack by energy. Like the gas, it is
    one noise stream for every gun, time-scaled by its centre, so the centres keep the energies'
    order.
  - **Why:** step A had the crack alone (its gas Q 1.2, over 3 ms × s). The owner heard plinks,
    not machine-gun fire: "too hollow sounding". Its spectrum had a deep scoop between the thump
    (about 120 Hz) and the crack (1-2 kHz). The body fills it: the Browning's 200-800 Hz share
    went from −12.7 dB to −4.7 dB.
  - **The centre in the table below is the crack's.** The body pulls the measured report centre
    under it. The .303's measures about 1,105 Hz (1,150 before decided 45's softer start; step A:
    1,730), the Hispano's about 450 Hz (470; step A: 680).

| Gun | E (kJ) | s | Report centre (Hz, est.) | Level over the .303 (dB) |
|---|---|---|---|---|
| `browning-303` | 3.0 | 1.00 | 1,600 | 0 |
| `vickers-303`, `lewis-303`, `mg15` | 3.1 | 1.01 | 1,580 | +0.1 |
| `mg81` | 3.0 | 1.00 | 1,600 | 0 |
| `mg17` | 3.2 | 1.02 | 1,570 | +0.1 |
| `vickers-k` | 3.3 | 1.03 | 1,550 | +0.2 |
| `browning-30` | 4.0 | 1.10 | 1,455 | +0.6 |
| `mg131` | 9.6 | 1.47 | 1,085 | +2.5 |
| `browning-50` | 16.8 | 1.78 | 900 | +3.7 |
| `mg-ff` | 24.1 | 2.00 | 800 | +4.5 |
| `mg151-20` | 27.6 | 2.10 | 765 | +4.8 |
| `mk108` | 42.1 | 2.41 | 665 | +5.7 |
| `hispano-v` | 45.9 | 2.48 | 645 | +5.9 |
| `madsen-23` | 46.6 (weak) | 2.49 | 640 | +6.0 |
| `an-m2-20` | 49.2 | 2.54 | 630 | +6.1 |
| `hispano-ii` | 50.3 | 2.56 | 625 | +6.1 |
| `m61a2` | 55.1 *nc* | 2.64 | 605 | +6.3 |
| `mk101` | 139.7 | 3.60 | 445 | +8.3 |
| `bk37` | 216.5 | 4.16 | 385 | +9.3 |
| `vickers-s` | 221.1 | 4.19 | 380 | +9.3 |
| `molins-57` | 1,138 | 7.24 | 220 | +12.9 |

The XF-77 Starling's L-7 is the one gun type not in this table: it has no muzzle report. Its spec's
`energy` (55.1 kJ, the 20 mm's) sets only its level; its pitch is its own falling chirp (A laser's
bolt).

### The mechanism's cycle

**Not heard since decided 45,** in any mix: the owner heard its events as a click after each shot
(on the Molins, the breech going back 218 ms after it) and picked the guns without it. The model
below stays, turned off in the mix table (The shot tables), so it can come back by ear.

What you hear of the mechanism is a train of metal-on-metal events, placed in each gun's cycle
(60 / rate seconds). The phases are fractions of the cycle, est. *nc*, refined against recordings
where any exist (Recordings).

| Action | Guns | Events (phase: what) |
|---|---|---|
| Short recoil, closed bolt | `browning-30`, `browning-50`, `mg17`, `vickers-303` (toggle) | 0: shot; 0.10: unlock and recoil back; 0.40: buffer; 0.50: feed and link drop; 0.85: forward and lock |
| Short recoil, open bolt | `browning-303` *nc*, `mg131`, `mg151-20`, `mg15`, `mg81` | −0.06: bolt slams home; 0: shot; 0.10: unlock; 0.42: buffer; 0.55: feed |
| API blowback, open bolt | `mg-ff`, `mk108` | −0.02: the heavy bolt home, firing as it closes; 0.45: buffer, a deep heavy thud (the MK 108's "pneumatic hammer", [cal 1]) |
| Gas, open bolt, pan-fed | `lewis-303`, `vickers-k` | −0.06: bolt home; 0: shot; 0.15: gas piston and bolt back; 0.45: rear; 0.55: the pan turns a step |
| Gas-unlocked delayed blowback, closed bolt | `hispano-ii`, `hispano-v`, `an-m2-20` | 0: shot; 0.08: gas unlock; 0.30: bolt back; 0.45: buffer; 0.55: feed; 0.85: forward and lock |
| Recoil, big guns | `madsen-23`, `mk101`, `bk37`, `vickers-s` | 0: shot; 0.15: barrel and breech back; 0.50: the breech run-out and a clip or magazine step; 0.85: closing |
| Autoloader | `molins-57` | 0: shot; 0.20: recoil run-out; 0.50: the loader's heavy clank |
| Electric rotary | `m61a2` | no bolt events: the drive motor's whine (est. 400-800 Hz), the feed's chatter, and the shots at 100 a second fusing into a tone |

- **Each event is a short metal transient** (band-passed noise, 1-4 ms, Q 1.4), followed by the
  receiver's ring. Step A2 lowered each event kind's band by about a quarter (the bolt home from
  3,000 Hz to 2,200 Hz for a 10 kg gun) and broadened it (Q 2.5 to 1.4): bright ticks over a
  hollow middle had been part of the plink.
- **The ring is quiet and short** (A2): three inharmonic modes at 0.05 of a full tone's size at
  the event's level (step A: 0.15), dying over 6 ms (step A: 12 ms; a spec's `ring` line still
  sets its own). Pitched ringing was the plink.
- **The ring's pitch falls with the gun's weight:** 2,400 Hz × (10 kg / m)^(1/3) (est.). So:

  | Gun | Weight | Ring |
  |---|---|---|
  | .303 Browning | 10 kg | 2,400 Hz |
  | .50 | 29 kg | 1,680 Hz |
  | MG 151/20 | 42 kg | 1,490 Hz |
  | Hispano Mk II | 50 kg | 1,400 Hz |
  | MK 108 | 60 kg | 1,320 Hz |
  | BK 3,7 | 295 kg | 780 Hz |

  The weights are G&W's (S14).
- **It was heard only close** (until decided 45): your own guns and a gunner on your own plane.
  Others' guns have always been the report only.

### The calibre's weight

- **Recoil shakes the airframe.** Each shot's impulse is about 1.3 times its projectile's
  momentum (the gas adds the rest, est.):
  - .303: 10 N·s
  - .50: 50 N·s
  - MG 151/20: 99 N·s
  - Hispano: 149 N·s
  - MK 108: 217 N·s
  - Vickers S: 1,010 N·s
  - the 57 mm: 3,300 N·s
- **Inside your plane, that is the thump.** It's a low knock (40-120 Hz) and a panel rattle,
  heard through the airframe. Its level is 5 log10(I / I_.303) dB, the same half spread as the
  report. A Hispano thumps 5.8 dB over a .303, and the 57 mm 12.5 dB.
- **The thump is a thud, not a tone** (step A2; all est., set by ear). It has three parts, set
  against each other by energy:
  - **The knock:** a sine falling from 1.6 × its pitch onto it (a glide dying over 3 ms), rising
    over 1 ms and dying over 25 ms (step A: a plain sine, rising over 1.5 ms and dying over
    20 ms).
  - **The airframe's body,** 2 dB under it: noise from half the knock to 2.5 × it, rising over
    1 ms and dying over 20 ms (new in A2).
  - **The panels' rattle,** 4 dB under it: noise band-passed at 380 Hz, broad (Q 1), dying over
    25 ms. Step A's was 420 Hz, Q 2.5, over 12 ms: a ringing tone.
- **Where the gun sits changes the cockpit mix** (`GunSpec`: mount and `side_u`):
  - **Cowl and hub guns** (|side_u| up to 1.5 u on a single-engined plane) are right ahead of
    you: full thump.
  - **A synchronised gun is one of these wherever its `side_u`** (decided 42): it fires through the
    propeller, so it's right ahead. The Fw 190s' wing-root MG 151/20s then sound the same on every
    version. The A-3's and A-8's are one entry at 0 u; the F-8's and D-9's are two, 2.3 u out, and
    had the wing mix.
  - **Nose guns on twins** (the P-38's, Bf 110's, Beaufighter's and Mosquito's, some under the
    floor) are the same.
  - **Wing guns** fire out in the open air a few metres away: more report, the
    thump through the spar.
  - **Your gunner** is behind you.

### What tells the five named guns apart

| | .303 Browning | MG 17 | .50 M2 | MG 151/20 | Hispano Mk II |
|---|---|---|---|---|---|
| Rate a gun (game) | 1,150 | 1,200 wing; 1,000 synchronised | 800 wing; 600 synchronised | 700 | 650 |
| A usual fit's shots a second | 8 guns: 153 | 2 synchronised: 33; Bf 110's 4: 80 | 6: 80; 8: 107 | hub: 12; 4: 47 | 4: 43 |
| Muzzle energy | 3.0 kJ | 3.2 kJ | 16.8 kJ | 27.6 kJ | 50.3 kJ |
| Report | 1,600 Hz, light and sharp | 1,570 Hz, a touch heavier | 900 Hz, heavy | 765 Hz, solid | 625 Hz, big, deep, with an edge |
| Action (not heard since decided 45) | short recoil, open bolt *nc* | recoil, closed bolt | short recoil, closed bolt, long heavy bolt | short recoil, open bolt | delayed blowback, heavy bolt |
| Meant to be heard as | a fast, light rattle; eight make a high, tearing buzz | like the Browning, drier; on the cowl, right in front, in the prop's lilting stutter (Q7) | a pounding chug, each shot clear at 13 a second; six or eight make a deep, ripping roar | a quick, even "bang-bang", lighter and higher than the Hispano | a slow, heavy boom at 11 a second; the airframe shakes with each |

## The gun model (recommended) or recipes

### Why a model

- **Recipes can't do it.** A recipe renders a fixed sound: `draft-gun-burst` has six cracks at
  75 ms baked in. It can't follow the real rate, the trigger, or eight barrels drifting apart.
  Its voices (oscillators, noise, two-pole filters and envelopes) can make one shot. But they
  have no N-wave or Friedlander shape, no inharmonic ring with a set decay, and no way to place
  mechanism events in a cycle.
- **A small model can.** It works like the engine model, which the owner chose for "as real as
  possible" engines: a spec file of real figures per gun type, built at load into a few shot
  tables. The gun voice (below) plays them at the real rate. A new gun needs mostly data.
- **Cost.** It costs less than the engine model:
  - The model runs only at load. Its output is tables.
  - In play, the voice only sums table reads, so it can be cheap.
  - Recipes rendered into a bank would cost the same in play. But each gun would need a
    hand-tuned recipe, and recipes can't put the five guns' differences in their physical terms.

So: **the model**, integer-only (no float, sin, exp or pow), with nothing allocated on the audio
thread. The tables are built on the main thread or the loader and handed over in a `Bank`, as
recipes' one-shots are. Whether guns sound as real as the engines now do, or keep the chip
sound `design/sound.md` keeps for other effects, is Q1.

### The gun spec files

`assets/sound/guns/<id>.txt`, one per gun type, with `like` inheritance and mistakes reported by
line, as `assets/sound/engines/` does. A `custom/sound/guns/` file of the same name comes first.

| Line | Meaning |
|---|---|
| `gun 1` | the format |
| `like <id>` | starts from another gun's spec |
| `name <text>` | shown on the board |
| `energy <kJ>` | muzzle energy: the report's size and level (above) |
| `report <Hz>` | the report's centre, if not from the energy |
| `blast <dB>` | trim for a short or long barrel |
| `action closed-bolt / open-bolt / blowback / gas / recoil / loader / rotary` | the cycle's events (above) |
| `event <phase> <Hz> <dB> <ms>` | a mechanism event, replacing the action's |
| `weight <kg>` | the receiver ring's pitch |
| `impulse <N·s>` | the cockpit thump |
| `ring <Hz> <ms>` | the receiver ring, if not from the weight |
| `variants <n>` | shot variants (start 4) |
| `jitter <share>` | shot-to-shot cycle jitter (start 0.01) |
| `spin <s>` | rotary guns: spin-up time (0: none) |
| `laser <from> <to> <over>` | a laser instead of a firearm: a falling chirp from `from` Hz to `to` Hz over `over` s (A laser's bolt) |

- **`action`, `event`, `weight` and `ring` change nothing you hear** while every mix has the mechanism
  off (decided 45), but for `action rotary`'s shorter table. The sound board and `numbers.txt` leave
  them out.
- **A laser leaves `action`, `weight` and `impulse` out:** its `laser` line is its sound, while its
  `calibre` still sets the damage and the hit sound of its bolts and its `energy` their level. A
  firearm still needs all six fields.
- **A gun type with no spec plays its calibre's generic spec** (`rifle`, `heavy`, `cannon20`,
  ...), so a new gun type always sounds. A test fails if a gun type used by any plane has no spec
  (as a missing engine row does).

### The shot tables

At load, each spec builds its tables. All the building is integer maths: decays by repeated
Q16 multiplies, the sine table, xorshift noise and the synth's `Svf`.

- **Three mixes, each in `variants` versions** (different noise seeds, ±1 dB):
  - **Close** (ARCADE, your guns): the report full; thump −6 dB.
  - **Cockpit** (SIMULATION, your guns, one per installation that the game's planes use):

    | Installation | Report | Thump |
    |---|---|---|
    | cowl, hub or nose | −6 dB | 0 dB |
    | wing | −3 dB | −6 dB |
    | gunner | −3 dB | −12 dB |

    All est., by ear.
  - **Outside** (others' guns): the report only.
  - **The mechanism is off in every mix** (decided 45; `kGunMixOff`). It was at −12 dB close, −6 dB
    in the cowl, −18 dB in the wing and −12 dB for the gunner.
- **Before a mix's dB apply, each part (report, mechanism, thump) is brought to its level** in
  one of two ways (decided 30). The choice is one line, the default of `GunSoundParams::lead` in
  `core/gun_model.hpp`. **Thump-led is the default** (decided 37). Crack-led stays selectable,
  and the sheet still renders it as the reference.
  - **Thump-led** (`GunLead::Thump`), "thump-led + crack" (decided 37):
    - **The weight:** the thump and the mechanism are brought to their peaks, and the thump goes
      3 dB more (`kThumpLeadCdb`). By peak alone the long thump only drew level with the
      report's energy.
    - **The crack:** the report is brought by its energy to 2 dB over the thump's, as the close mix
      hears it (`kThumpCrackCdb`, est., the one line to change after a listen). It also keeps the
      level spread between the report's muzzle energy and the thump's impulse.
    - **Every gun gets the same balance.** Measured in the close mix before decided 45, the report
      carried 1.7-2.1 dB more energy than the thump and mechanism together, its peak 3.6-7.3 dB over
      theirs. With the mechanism off it's set against the thump alone, as above.
    - **Why by energy:** in A2's first thump-led (everything by peak, decided 34's listen), a big
      gun's long report carried far more energy for its peak than a .303's. The report sat 2.5 dB
      under the thump and mechanism on the .303, but 1.75 dB over them on the Hispano. A lift of a
      set dB would have left the .303 level with its thump and put the Hispano almost back at
      crack-led.
  - **Crack-led** (`GunLead::Crack`): each part by its energy (its RMS over 10 ms). The report
    carries the most energy and the thump sits under it, as loud as the mix's dB say. In the
    close mix, the report's energy is about 6 dB over the thump's (about 5 over the thump and
    mechanism together, before decided 45).
  - **Each lead's level is set by its loudest fit:** four Hispanos peak at −3 dBFS in the close
    mix, before the voice's drive and the mode's gain. Thump-led's comes from the peak the .303's
    mechanism would have (`kThumpLedPeak`: now only what the thump is set from), crack-led's from
    its report level (`kReportLevel`).
- **The report is rendered at 4 times the rate and filtered down,** so a sub-millisecond pulse
  doesn't alias.
- **Lengths:**

  | Calibre | Table length |
  |---|---|
  | Rifle-calibre guns, the M61A2 | 60 ms |
  | Heavy | 80 ms |
  | 20-23 mm | 150 ms |
  | 30 mm | 200 ms |
  | 37-40 mm | 300 ms |
  | 57 mm | 450 ms |
  | A laser (the XF-77 Starling's L-7) | its chirp and a tail: 1.5 × `over` + 20 ms (50-770 ms) |

  Longer tails come from the voice's shared body (below), not from each firearm's table. A laser's
  table is its own whole sound, tail included.

  **A laser's bolt (the XF-77 Starling's L-7, `xwing-laser`).** A spec with `laser` builds no report,
  mechanism or thump: its table is one synthesized bolt per variant (`core/gun_model.cpp`,
  `render_laser`), at the report's levels alone. The T-65B's four KX9s could fire all at once, a
  quad burst (S30), and the game's four L-7s do the same; the bolt is the classic laser "pew": a
  struck metal spring's quick high-to-low chirp (S29), synthesized here from the model's own waves
  and not sampled.
  - a **fundamental**: a sine with a saw under it (60% sine, 40% saw), its phase stepping at the
    falling pitch;
  - a **ring** at 2.74 times the pitch, 36% of the fundamental, for the metallic bite;
  - a **low thrum** at half the pitch, 20%, for the bolt's weight;
  - a **tick**: noise high-passed at 2.2 kHz, 18%, over the front.

  The pitch falls from `from` to `to` over `over`, easing out: it does 81% of the fall in the first
  10% of the time, the high frequencies leading. Every part rises over 2 ms (so no shot starts on a
  tick) and dies over its share of the chirp: the fundamental over a third of it, the ring over a
  sixth, the thrum over half, the tick over a twentieth (at least 2 ms). The table is the chirp and
  a tail, 1.5 × `over` + 20 ms, faded over its last 3 ms. Its level is the report's, by energy,
  from its `energy`; it has no lead, no thump and no mechanism, so close and outside are the same
  sound and the cockpit installations are that report turned down as the table above says.
  Variants also differ in pitch by 3% either way, on top of the model's ±1 dB and their own noise.
  `xwing-laser` sets `jitter 0` (a laser has no mechanism to rattle its timing), and the gun voice
  skips `start_ms` for a laser's table, so the four cannons fire together as a quad burst.
  With the L-7's 2,400 Hz to 500 Hz over 0.11 s, a single shot measures a 3.4 kHz centre,
  its zero-crossings falling from about 4 kHz in the first 40 ms to about 900 Hz in the last 60 ms.

## Many guns at once: the gun voice

### One voice per firing plane

- **A plane that fires gets one mixer voice** (`StartGuns`). It holds up to 4 slots (the plane's
  `GunSpec` entries) and up to 24 playheads.
- **One voice carries one gain, one pan, one Doppler and one muffle.** That's right for guns all
  at one point in the game's sound space. There is no voice per gun or per shot.
- **Each slot has its gun type's tables, and its barrels:** `GunSpec::barrels` real guns, each
  at rate / barrels (#250: "an eight-gun fighter is four pairs").
- **Each shot starts a playhead** on one of the type's variants, chosen by the voice's own
  xorshift. The playhead reads the table to its end. When all 24 are busy, the oldest is
  dropped (its tail is the quietest).
- **A shared body under the shots:** two resonators for the airframe (your guns) or the air
  (others'), excited by every shot's impulse. The overlapping tails thicken into one roar, with
  no extra playheads.

### Barrels out of step (decided 3)

- **Barrel 0 of each slot runs at exactly the game's rate.** A single gun's shots therefore land
  where its tracers do.
- **The others are detuned** by up to ±`sound.gun_detune` (start 0.02), spread evenly and
  shuffled by the voice's seed. The detunes add up to zero, so the slot's total rate is the
  game's.
  - Two Brownings 2% apart (19.17 and 19.55 shots a second) drift through each other about every
    2.6 s.
  - Eight make a churning roar that never locks into one beat.
- **The burst's first barrel fires the instant the trigger is pressed** (decided 29): the first
  slot's barrel 0. An open bolt's lead (its bolt going home, about 3 ms) went with the mechanism
  (decided 45): every gun's table starts at its shot.
- **Every other barrel starts up to `sound.gun_start_ms` late** (start 25 ms; real guns'
  solenoids and bolts don't move as one). Every barrel also jitters ±`jitter` of its cycle from
  shot to shot.
- **The seed is the plane's body index and the slot.** The same plane always sounds the same,
  and nothing reads the clock.

### Exact shot counts: the budget

- **Each tick the voice gets each slot's new rounds:** the `GunState::fired` difference since the
  last tick (The events, F1).
- **The barrels fire on their own clocks while their slot has budget.**
  - A barrel that's due with none left waits up to `late` (2 ticks + 5 ms; client snapshots come
    every 2 ticks).
  - If budget doesn't come in that time, the barrel stops, and its clock resets for the next
    burst.
  - Budget left over at the end of a block lets the earliest barrel fire early.
- **So the sound fires exactly the simulation's rounds:** no phantom shot after a burst ends, and
  the 57 mm's single shots land on its own. The barrels keep their own rhythm meanwhile.
- **The first shot comes one tick and one mix block after the simulation's:** about 17-25 ms.

### Synchronised guns (Q7)

A gun firing through the propeller waits for a gap between the blades. Its shots fall on the
blade-pass clock, so the rhythm lilts.

An example:

- A Merlin at 2,850 rpm, reduction 0.477, 3 blades: the blade pass is 68 Hz (14.7 ms).
- A synchronised Browning at 1,000 a minute fires every 60 ms on the game's clock (4.1 blade
  passes).
- Each shot moves to the nearest blade gap, so the shots come 4 or 5 passes apart (59 and 74 ms),
  unevenly. They still average the game's 60 ms.

If the owner agrees, the voice snaps `synced` slots' shots to the plane's blade-pass clock. The
listener sends the period from the engine's rpm, blades and reduction. It is cheap. The count is
unchanged, and the budget still holds it.

**Which guns are `synced`** (E1, as built): cowl and fuselage guns firing through the propeller
arc, on the P-26A, P-12E, P-36A and P-40B; the Bf 109s' and Fw 190s' cowl MG 17s and MG 131s; the
Fw 190s' wing-root MG 151/20s; the Fury's, Gauntlet's and Gladiator's Vickers (and the Gladiator's
fuselage Brownings at GUNS 2-3); the He 51B's and Ar 65E's MG 17s, their middle-line third gun
too. **Not synced:** wing, nose and gondola guns, gunners' guns, and hub guns, which fire through
the propeller's shaft (the Bf 109s' hub MG FF, MG 151/20, MK 108 and the Bf 109B's hub MG 17,
the Fw 190D-9's at GUNS 2). The Bf 109B's GUNS 3 entry is the cowl pair and the hub gun as one (3
barrels): it is marked synced, as two of its three are.

### Numbers

Playheads are the shots in flight at once, on average: shots a second × table length.

| Fit | Shots a second | Average playheads |
|---|---|---|
| Hurricane I, 8 × .303 | 153 | 9 |
| Hurricane IIc or Typhoon Ia, 12 × .303 | 230 | 14 |
| Ju 87D, WB 81 pods (12 × MG 81) | 300 | 18 |
| P-47D, 8 × .50 | 107 | 9 |
| Beaufighter, 4 × Hispano + 6 × .303 | 43 + 115 | 13 |
| Fw 190A-3, 2 × MG 17 + 2 × MG 151/20 + 2 × MG FF | 33 + 23 + 17 | 8 |
| F-22A, M61A2 | 100 | 6 |
| XF-77 Starling, 4 × L-7 laser | 67 | 12 |
| Mosquito XVIII, 57 mm + 4 × .303 | 0.9 + 77 | 5 |

The cap of 24 leaves room above the busiest fit's average. As built, only the Ju 87D's two MG 17s
and WB 81 pods reach it (step B's sheet): in 3 s, 43 of 1,020 shots lose the end of their tail.

### Early shots (as built, step B)

- **Only a real surplus fires early:** the rounds left at a block's end (256 samples, 5.3 ms)
  beyond those the slot's barrels will fire within `late`.
- **A surplus fires at once, one round a block for each slot,** however far ahead of the barrel's
  clock: after a stall, or a late burst of client snapshots, the caught-up rounds come as a quick
  rattle. The count stays right and the rhythm doesn't. How that sounds is unheard yet: it
  matters most for others' guns in multiplayer (step C).
- **A single 57 mm round** fires at the press, and nothing follows it.

### The gun voice's limiter (decided 35)

Thump-led, eight Brownings sat only 3.4 dB over your engine bed, where the level budget was then
12-18 dB (4-8 dB since decided 39). Raising the voice would clip its peaks, so the voice has a limiter of its own: it
raises the roar and holds the peaks.

- **The drive:** the voice's sum (its shots and its body) is multiplied by `sound.gun_drive_db`
  (start 9 dB, est.).
- **A look-ahead peak limiter, integer, on the audio thread:**
  - for each driven sample, the gain it needs to stay under the ceiling,
    `sound.gun_ceiling_db` (start −3 dBFS, est.);
  - the gain applied is the least of those needs over the look-ahead window (a running minimum),
    `sound.gun_attack_ms` long (start 1 ms, 48 samples; the key goes up to 5 ms);
  - it climbs back towards unity over `sound.gun_release_ms` (start 40 ms, a one-pole release to
    1/e), never above what the window needs;
  - then it is averaged over the look-ahead, so it glides down rather than stepping;
  - the sound is delayed by the look-ahead, so the gain is down before each peak arrives. No
    sample ever passes the ceiling (a test drives a voice hard and checks every sample).
- **Each gun voice has its own,** for one plane's guns: never across the mix. The mixer's own
  hard limit stays as it was.
- **Its cost** is part of the voice's fixed cost (with the body): about 0.17% of a core for a voice
  with one gun, measured on the sheet.
- **It adds 1 ms** (the look-ahead) to the 17-25 ms the first shot already takes.

**The drive, measured on the sheet** (thump-led; your engine bed −27.5 dBFS RMS; the limiter's
deepest cut in brackets):

| Drive | Hurricane I, 8 × .303 | Ju 87D, 2 × MG 17 + WB 81 pods (12 × MG 81) | Typhoon IB, 4 × Hispano | Mosquito VI at GUNS 2, 57 mm + 4 × .303 |
|---|---|---|---|---|
| 0 dB | +6.4 dB (0) | +11.5 dB (2.1) | +8.3 dB (1.3) | +4.1 dB (0) |
| 3 dB | +9.4 dB (0.5) | +13.9 dB (5.1) | +10.1 dB (4.3) | +7.1 dB (1.1) |
| 6 dB | +12.1 dB (3.5) | +15.1 dB (8.1) | +11.2 dB (7.3) | +9.7 dB (4.1) |
| **9 dB (start)** | **+13.8 dB (6.5)** | **+15.8 dB (11.1)** | **+12.1 dB (10.3)** | **+12.3 dB (7.1)** |
| 12 dB | +14.8 dB (9.5) | +16.3 dB (14.1) | +13.1 dB (13.3) | +13.9 dB (10.1) |
| 15 dB | +15.6 dB (12.5) | +16.8 dB (17.1) | +14.2 dB (16.3) | +14.8 dB (13.1) |

Measured again after decided 45: the levels are within 0.2 dB of before, the limiter's cuts within
1.7 dB.

- **Why 9 dB:** it put eight Brownings inside the 12-18 dB band of the time with about 7 dB of limiting at the
  peaks. Past it, 3 dB more drive buys the Hurricane 1 dB or less and costs 3 dB more limiting,
  which flattens each shot's attack against the roar. The middle of the band (15 dB) would take
  12-13 dB of drive. The keys reload live: the owner's ear decides.
- **These are the voice's own levels,** before `own_guns` or `sim_own_guns` turns it down (decided
  39). The drive sets the guns' character, how dense the roar is; those two set how loud it plays.

**How loud your guns play** (decided 39 and 40; the voice's level × the mode's gain, eight
Brownings against your engine at full throttle, its level reckoned as in design/sound_engine_model.md):

| Mode | Gain | Your engine | Eight Brownings while firing | Over the engine |
|---|---|---|---|---|
| ARCADE | `sound.own_guns` 0.4 (−8 dB) | −27.5 dBFS RMS | −21.6 dBFS RMS | about 6 dB |
| SIMULATION | `sound.sim_own_guns` 0.63 (−4 dB) | −19.5 dBFS RMS | −18.7 dBFS RMS | about 1 dB: level |

- **The gain comes after the limiter,** so all the guns come down together and none changes its
  character or its place against the others.
- **At half throttle** the engine is about 6 dB quieter, so the guns stand out by that much more.
- **Your gunner is a share of your guns:** `sound.own_gunner` 0.7 (−3 dB) times the mode's gain,
  in both modes, so each of the gunner's shots stays a bit under your own guns' wherever they're set.
- **Plane by plane it differs,** as measured on the sheet's renders against each plane's own engine
  model at full throttle (firing RMS; the P-47D's engine is quieter and its guns louder). The
  Bf 110C is against one of its two engines, so against both it's about 3 dB lower (est.):

  | Guns | ARCADE | SIMULATION |
  |---|---|---|
  | Hurricane I, 8 × .303 | +6 dB | +1 dB |
  | Spitfire Vb, 4 × 20 mm | +6 dB | +1 dB |
  | P-51D, 6 × .50 | +8 dB | +4 dB |
  | Fw 190A-8 | +8 dB | +5 dB |
  | P-47D, 8 × .50 | +11 dB | +7 dB |
  | Bf 110C | +7 dB | +5 dB |
  | Bf 110C's rear gunner, one MG 15 | −7 dB | −12 dB |

- **The guards** (Validation) hold eight Brownings, as played, 4-8 dB over the engine in ARCADE and
  within 3 dB of it in SIMULATION.

## Hits

### What a hit sounds like (decided 4)

- **Dry and real, not cartoonish** (decided 47). The first build rang each surface on 3 to 5 clean
  notes, which is how a cartoon clang is made: its five strongest lines held 89% of a rifle hit's
  energy over 300 Hz on metal, where recordings of struck sheet metal hold 16-41%. Nothing glides in
  pitch, no hit is the same twice, and what rings is dense and damped.
- **Every hit starts with an impact transient,** sized by the projectile's energy. The surface
  then answers:

  | Surface | What answers | Meant to be heard as |
  |---|---|---|
  | **Fabric** (doped, drum-tight) | a bullet goes through with a snap: a broad crack of noise and a few threads, over in about 55 ms; a shell tears a ragged hole: a rough, jerky rip of noise with no sweep in pitch, 100-130 ms for a 20 or 23 mm, up to about 340 for the 57 mm | snaps and rips |
  | **Metal** (stressed aluminium skin, 1-2 mm) | the panel's many modes at once, densely and randomly spread (a 1.2 mm bay has some 40 a kHz), damped by its rivets and frames, blurring into noise higher up: a dry, coloured crack, not a note, 40 dB down in about 135 ms (170 for a 20 mm) | clangs and bangs |
  | **Engine** (a cast block; metal's heavier tone) | the same, lower, shorter and duller: a solid clank with a thud under it | a heavy clank |
  | **Armour** (steel plate, 6-12 mm) | a short, hard tack with a trace of ring: fewer modes than skin, but the plate is bolted down, so it doesn't chime (decided 47; until then a 0.3-0.6 s ping); a dull thud under it for cannon | a tack with a trace of ping |
  | **Wood** (decided 12: the Mosquito's plywood) | a dry, hollow knock (resonances from about 210 to 800 Hz, fast decay) and a splintering crackle | knocks and splinters |

- **Cannon shells burst.** HE and mine shells add a small blast, sized by their charge, and a
  rattle of fragments.
- **Solid shot doesn't burst:** the 40 mm Vickers S and the 57 mm fired solid shot. They make an
  enormous clang or crash instead.
- **No clicks** (as decided 45 for the guns): no part of a hit starts at full height. Each rises by
  a smooth step (the impact over 600 µs × s, by the round's energy) before it's levelled, and
  nothing in a hit stops short: a sound cut for another fades over 3 ms.
- **No ticks:** no hit steps more than 90% of its own peak from one sample to the next, and its
  energy over 6 kHz is at least 12 dB under the whole. From 30 ms on, no step is over 35% of the
  peak, so no late tick stands alone. A peak held down is turned down around it, for 1 ms either
  side, never bent. (With `sound.gun_level_spread` at 0.75 or more, over its 0.5, the biggest hits
  pass full scale and are cut flat there, as the guns' tables are.)
- **Body, not plinks** (as decided 26 for the guns): a hit on skin has the low thud of the panel
  under its ring, and the ring is quieter than the impact.
- **Five different hits of each kind** (three until decided 47): a plain one, one lighter and
  shorter, three duller, two of those heavier, each with its own modes; shells have three bursts
  between the five. Struck by hand, two hits in the recordings differ 1.2 to 2.3 times in brightness;
  these, mostly 1.2 to 1.9.
- **A shell's fragments** come within 10-30 ms (a mine shell's spread out several times longer),
  thinned at random and mostly buried in its burst.

### The calibres' numbers

Hits use the game's calibre (the projectile), not the gun type.

| Calibre | Projectile (est. for the game's calibre) | Speed | HE |
|---|---|---|---|
| Rifle | 10.8 g | 760 m/s | none |
| Heavy | 40 g | 800 m/s | none (API) |
| Cannon20 | 120 g | 800 m/s | about 12 g (Hispano HE/I about 10 g *nc*; MG 151/20 mine shell 18 g [cal 1]) |
| Cannon23 | 175 g | 730 m/s | about 10 g *nc* |
| Cannon30 (MK 108) | 330 g | 505 m/s | 85 g [cal 1] |
| Cannon30L (MK 101) | 330 g | 920 m/s | about 20 g *nc* |
| Cannon37 | 660 g | 810 m/s | about 20 g *nc* (the game's shell is half HE, half AP) |
| Cannon40 | 1,361 g | 570 m/s | none (solid AP) |
| Cannon57 | 2,860 g | 892 m/s | none (solid AP, [cal 12]) |

- **The bank:** 9 calibres × 5 answers (fabric, metal, engine, armour, wood) × 5 variants = 225
  one-shots, built at load by the same integer code. (This spec first said 4 answers and 3 variants,
  108.)
- **How much louder a bigger round is:** by its energy, its shell's burst included, at half the real
  spread in dB, as the guns are (`sound.gun_level_spread`).

### Construction by part (decided 5)

- **Parts and surfaces:**
  - The damage model's parts are engine (and Engine2), left and right wing, fuselage, tail, and
    cockpit (the pilot); and on bombers the nose, dorsal and ventral gunners.
  - Each part has one surface, its main covering by area.
  - Gunner positions take the fuselage's surface unless the table gives them their own (the
    Heyford).
  - A hit on the pilot takes the fuselage's surface too (and the armour's tack where the pilot has some).
  - Engines are always metal, played with the engine's heavier tone.
- **Mixed parts** (decided 13): one surface each, but for the F4U's wings, where every third hit on a
  wing is fabric; and the Heyford's fuselage hits are fabric, its longer, after part (*nc*).
- **Armour** is the next section.
- **Where the table comes from:** the plane docs and their sources. *nc* marks a row or cell no
  source here confirms. Most are all-metal monoplanes whose covering is well known but uncited.
  Many metal planes had fabric-covered control surfaces (ailerons, rudder, elevators). Their
  tails count as metal (the fixed surfaces' area) unless Q4 says otherwise.

| Plane | Engine | Wings | Fuselage | Tail | Pilot armour in the game | Sources |
|---|---|---|---|---|---|---|
| P-26A | metal | metal | metal | metal | field plates only | S21 ("all-metal") |
| He 51B | metal | fabric | fabric (metal panels forward *nc*) | fabric | field plates only | S19 ("all-metal construction and fabric covering") |
| P-12E | metal | fabric (wooden *nc*) | metal (semi-monocoque) | metal *nc* | field plates only | S20, `p12e.md` |
| Ar 65E | metal | fabric *nc* | fabric *nc* | fabric *nc* | field plates only | none found |
| P-36A | metal | metal *nc* | metal *nc* | metal *nc* | field plates only | general |
| Bf 109B | metal | metal *nc* | metal *nc* | metal *nc* | field plates only | general |
| Fury I | metal | fabric | fabric (metal panels forward) | fabric | field plates only | `fury1.md` [M][R] |
| Gauntlet II | metal | fabric | fabric | fabric | field plates only | `gauntlet2.md` [10][19] |
| Gladiator I | metal | fabric | fabric *nc* | fabric *nc* | field plates only | S22 ("taut canvas wings") |
| Hurricane I | metal | **metal** (the game's 1940 standard; early ones fabric) Q2 | fabric (doped linen over wooden formers; metal panels between the cockpit and cowling) | fabric *nc* | a real fit | S17, `hurricane1.md` |
| Spitfire I | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Bf 109E-3 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Bf 109F-4 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Fw 190A-3 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Bf 110C | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Ju 87D | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| P-40B | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| P-40E | metal | metal *nc* | metal *nc* | metal *nc* | factory | general, `armour.md` |
| F4F-4 | metal | metal *nc* | metal *nc* | metal *nc* | factory | general, `armour.md` |
| P-38F | metal | metal *nc* | metal *nc* | metal *nc* | factory | general, `armour.md` |
| Beaufighter I | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Hurricane IIc | metal | metal | fabric (as the Mk I) | fabric *nc* | a real fit | S17 |
| Spitfire Vb | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Bf 109G-6 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Fw 190A-8 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Fw 190F-8 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Fw 190D-9 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Typhoon Ib | metal | metal *nc* | metal (tubes with duralumin panels forward; semi-monocoque aft) | metal *nc* | a real fit | S26 |
| Spitfire IX | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Mosquito VI | metal | **wood** (Q3) | **wood** (balsa-plywood sandwich, doped fabric over it) | wood *nc* | a real fit | `mosquito6.md` [8] |
| Tempest V | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| P-47D | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| F6F-3 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| P-51B | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| F4U-1D | metal | metal, the outer wing fabric aft of the spar (Q4) | metal (spot-welded panels) | metal; fabric rudder and plywood elevators (Q4) | a real fit (150 lb of plate) | S18 |
| P-51D | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| F-22A | metal | metal (and composites *nc*) | metal | metal | none (no fits) | general |
| XF-77 Starling | metal | metal | metal | metal | none (no fits) | alloy hull, `planes/xwing.md` |
| B-10B | metal | metal | metal | metal | none (no fits) | S25 ("all-metal monoplane airframe") |
| He 111B-2 | metal | metal *nc* | metal *nc* | metal *nc* | none (no fits) | general |
| B-6A | metal | fabric *nc* | fabric *nc* | fabric *nc* | none (no fits) | S24 (its forebear the B-4A: "canvas-and-wood") |
| Do 23G | metal | metal *nc* | metal *nc* | metal *nc* | none (no fits) | none found |
| Heyford | metal | fabric (on a metal frame) | metal forward (the cockpit, the nose gunner); fabric aft (the dorsal and ventral gunners) | fabric *nc* | none (no fits) | S23 |
| Blenheim I | metal | metal *nc* | metal *nc* | metal *nc* | none (no fits) | general |
| A2N3 | metal | fabric | fabric (on a metal frame) | fabric *nc* | field plates only | J14 ("a fabric-covered metal fuselage and a similarly skinned wing") |
| Ki-10-II | metal | fabric (on metal) | fabric (light alloy skin forward) | fabric *nc* | field plates only | J15 J16 |
| A5M4 | metal | metal | metal | metal *nc* | field plates only | `a5m4.md` ("all-metal") |
| Ki-27b | metal | metal *nc* | metal *nc* | metal *nc* | field plates only | general |
| A6M2 | metal | metal | metal | metal *nc* | field plates only | J17 |
| Ki-43-I | metal | metal | metal | metal *nc* | a real fit (the Ki-43-II's) | J18 ("all-metal") |
| Ki-44-II | metal | metal | metal | metal | factory | J19 ("metal-skinned except for the control surfaces") |
| Ki-45 | metal | metal *nc* | metal *nc* | metal *nc* | a real fit | general |
| Ki-61-I | metal | metal | metal | metal *nc* | a real fit | J20 ("all-metal, semi-monocoque") |
| A6M5 | metal | metal | metal | metal *nc* | a real fit (the 52c's) | J17 |
| Ki-84-I | metal | metal | metal | metal | a real fit | J21 ("of all-metal construction, except for the fabric-covered control surfaces") |
| N1K2-J | metal | metal | metal | metal | a real fit | J22 ("All-metal monocoque construction") |

- **The pilot armour column** is from the armour ladder (`core/fit_data.cpp`, kArmour, the PILOT
  zone; `design/armour.md`):
  - **factory:** fitted as the plane comes; enemies fly it.
  - **a real fit:** an upgrade the plane really had.
  - **field plates only:** not real, the owner's fits for zones a plane never had armour for.
  - **none:** no fits.
- **The table lives in sound data** (`core/hit_sound.cpp`, keyed by `PlaneId`). A test fails if
  a plane has no row. A new plane gets its row from `wof-sound`, as its engine row is added
  today.

### Armour (decided 4 and 5)

- **A hit strikes armour (its tack, decided 47) when the game's armour covers the part it struck:** `armour_share(part, the
  target's DamageParams)` below 1, in any zone (engine, wings, tail, fuselage, and the pilot, the
  gunners included).
  - The tack plays over a softer hit (6 dB down, start) on the part's own surface: the plate behind
    the skin.
  - The damage in that case is halved, so the sound matches what the game did.
- **Field plates on early planes count too.** Decided 14.

### Levels (decided 2 and 6)

**Each level is a share of your guns' loudness:** hits on you in the Sound Mode's (`own_guns` in
ARCADE, `sim_own_guns` in SIMULATION from your cockpit), those on other planes ARCADE's in both, as
others' guns' is (#463; design/sound.md, The standard for every sound). This spec set them against
your guns at 1.0, and decided 39 and 40 have turned those down since. The owner picked the first by
ear, from mixes, as decided 44 was (decided 48). #463 replaces decided 49's set level for yours on
others, and lowers decided 50's in step, at the second of the three strengths made (decided 51).

| Hit | Level | Heard |
|---|---|---|
| **On your plane** | `sound.hits_on_you` 1.4 (decided 48): the loudest | In your cockpit. Panned to the side of the part hit: left wing left, right wing right, the rest centred. Never muffled but by your own wounds (#410): it's your own plane. In SIMULATION it adds the airframe's thud. |
| **Yours on others** | `sound.your_hits` 0.25 (#463; 1.0 at any distance until then, decided 49), then by distance | An outside sound: falloff, pan, Doppler, the air's dulling (decided 17), and the canopy muffle in SIMULATION from your cockpit, your wounds' with it. |
| **Others on others** | `sound.other_hits` 0.18 (#463; 0.7 until then, decided 50), then by distance | The same rule, 3 dB under yours. |

- **On another plane a hit is fairly quiet even up close** (#463), under the engines' noise: at the
  default (b), the loudest 125 ms of a burst, two rounds in five hitting, against your own engine at
  full throttle / the engine of the Bf 109E it lands on, dB (`--sound-sheet` prints them; the mixes
  are `hits-quiet-*`):

  | | | 100 u | 300 u | 800 u |
  |---|---|---|---|---|
  | ARCADE, eight Brownings | before | +4.5 / +6.3 | +4.5 / +9.2 | +4.5 / +13.9 |
  | | a (0.5, 0.35) | −3.5 / −1.6 | −6.4 / −1.6 | −11.1 / −1.7 |
  | | **b (0.25, 0.18)** | −9.5 / −7.7 | −12.4 / −7.7 | −17.1 / −7.7 |
  | | c (0.125, 0.09) | −15.5 / −13.7 | −18.4 / −13.7 | −23.2 / −13.7 |
  | ARCADE, four Hispanos | before | +5.7 / +7.5 | +6.2 / +10.9 | +5.7 / +15.1 |
  | | a | −2.3 / −0.5 | −4.7 / 0 | −9.9 / −0.5 |
  | | **b** | −8.3 / −6.5 | −10.7 / −6.0 | −15.9 / −6.5 |
  | | c | −14.3 / −12.5 | −16.8 / −12.1 | −21.9 / −12.5 |
  | SIMULATION, eight Brownings | before (that engine was louder too) | +0.5 | +0.5 | +0.5 |
  | | a | −18.8 / −2.8 | −21.8 / −2.8 | −26.5 / −2.8 |
  | | **b** | −24.9 / −8.8 | −27.8 / −8.8 | −32.5 / −8.8 |
  | | c | −30.9 / −14.8 | −33.8 / −14.8 | −38.5 / −14.8 |
  | SIMULATION, four Hispanos | before | +1.9 | +2.3 | +1.9 |
  | | a | −17.4 / −1.5 | −20.0 / −1.1 | −25.0 / −1.5 |
  | | **b** | −23.4 / −7.5 | −26.0 / −7.2 | −31.0 / −7.5 |
  | | c | −29.4 / −13.6 | −32.0 / −13.2 | −37.0 / −13.6 |

  A hit falls with the engine of the plane it lands on, so it's as far under that at any distance.
- **What you make out is its crack,** over 2 kHz, where an engine has next to nothing: at 4 kHz a burst
  100 u off still stands some 14 dB over your engine at b in ARCADE, and 8 at c (a third of an octave,
  an estimate). A canopy takes just that away, so in SIMULATION at full throttle hits on others are all
  but gone at any of the three.
- **Yours keep their pan** (by the target's place on screen, as every outside sound's) **and gain
  Doppler:** the engine they land on has it, and so do others' hits on the same plane.
- **Two keys still,** though they now differ only by their level: yours come through your own guns'
  fire, and are the ones you want to know about. To hear them alike, set the two keys alike.

- **"Yours" is any round whose owner is your plane:** your fixed guns and your own gunner. A
  teammate's hits are others'.
- **When you're watching from the camera** (down, spectating, going down; `ear_of`), everything
  is by distance from the camera, hits on the plane it follows at full level.
- **The hit that brings a plane down is heard as the ones before it:** yours from your cockpit, though
  the view has left it by then; yours on others by distance, as ever.

### Many hits: hit streams

- **Hits come fast.** Eight Brownings at close range land 50-90 hits a second on a target (est.).
  A one-shot voice per hit would fill the voice cap in a tick.
- **So each struck plane gets a hit stream:** the gun voice's playhead machinery, fed hit by hit
  (`Hit{handle, table, gain}`) instead of by barrel clocks. Up to 12 playheads; the oldest go
  first, fading over 3 ms.
- **It ends in the guns' limiter,** so fifty hits a second thicken instead of clipping.
- **Under it, a body:** in SIMULATION the hits on you ring your airframe (the thud: the guns' shared
  body, `kGunBody`, louder); hits on others, the air's.
- **One stream per struck plane:**
  - **Yours:** kept, never dropped.
  - **Each plane you're hitting:** by distance, in one of four places of their own.
  - **Others':** at most `sound.hit_voices` (start 6), the nearest first.
  - **A plane struck by you and by others** at once has two, as they're heard differently: yours at
    their own level, theirs at theirs.
- **A stream ends 0.5 s after its last hit's tail.** Several hits in one tick are spread evenly
  across the tick, so they don't land as one.
- **The hits are collected tick by tick** (a frame can run several), each once, as the effects take
  them. In a joined game they come as the host's events, at the tick shown (decided 25).
- **What isn't a hit here:** bombs' and shells' blasts, collisions and drones (#409), and the test
  keys' damage, which no gun fired.

## Near misses and the empty click (decided 7)

### What counts as a near miss

A near miss is any round not your own that passes close to your plane. That includes enemies',
teammates', gunners' and light flak's rounds.

- **The test is the hit test, made wider:**
  - its path this tick comes within `sound.near_miss_u` (start 40 u, about 90 ft) across the
    ground of your plane's middle (closest approach of the round relative to your plane);
  - it does so within the height band the hit test uses (`band_of`: 3 u, or 10 u forgiving);
  - and it doesn't hit (beyond `hit_radius_u` 8).
- **Each round can count once,** at its closest approach: a straight path has one. It sounds at
  that moment within the tick.
- **Only while you fly your plane.** From the camera there are no near misses.

### How it sounds

- **Every round in the game is supersonic in real life.** The slowest, the MK 108, leaves the
  muzzle at 505 m/s (Mach 1.5). So the main sound is its shock, the N-wave crack, from Whitham's
  formula (S27):
  - duration T = 1.82 M^(1/8) d r^(1/4) / (c (M² − 1)^(3/8) l^(1/4));
  - peak Δp = 0.53 p0 (M² − 1)^(1/8) d / (r^(3/4) l^(1/4)).

  Here d and l are the projectile's diameter and length (*nc* lengths), and r the miss distance.
- **Bigger shells crack longer, lower and louder:**

  | Calibre | T at 10 m | Peak over a .303 |
  |---|---|---|
  | Rifle (.303, MG 17) | 115 µs | 0 dB |
  | Heavy (.50; MG 131 175 µs) | 145 µs | +3.3 dB |
  | Cannon20 | 220 µs | +6.3 dB |
  | Cannon23 | 270 µs | +6.9 dB |
  | MK 101 | 270 µs | +9.1 dB |
  | Cannon37 | 350 µs | +10.1 dB |
  | 57 mm | 445 µs | +13.1 dB |
  | MK 108 (slow and fat) | 490 µs | +7.6 dB |
  | 40 mm (slow) | 505 µs | +9.6 dB |

- **Distance:** the crack falls as r^(−3/4) over the near-miss range. From the hit radius (8 u)
  out to 40 u it is 10.5 dB quieter.
- **The whizz** (decided 7's "whizzing") is the round's wake, heard only very close: inside
  `sound.whizz_u` (start 16 u). It's a short tearing whoosh after the crack, longer for a round
  that crosses slowly (a round overtaking you from behind) and shorter head-on. Its length is
  the wake length over the crossing speed: 30-150 ms. Q9.
- **Level and placement:**
  - level: `sound.near_miss` (start 0.6) at the hit radius;
  - panned to the side the round passed on screen;
  - the canopy muffle in SIMULATION, as an outside sound;
  - one near-miss stream, like a hit stream.

### The empty-gun click

- **When it sounds:** a trigger pressed when every gun it fires is empty. That's one click per
  press: the firing gear's dry snap and the solenoid. The guns and cannons triggers are separate
  when a plane has both (`fire_weapons`' split).
- **Running dry mid-burst:** a held trigger whose last gun runs dry clicks once. A gun that runs
  dry while others in its group still fire just drops out of the roar. Q10.
- **How it's heard:** in your cockpit at `sound.click` (start 0.25), never muffled, the same in
  both modes. A one-shot from the bank, a few milliseconds of metal.

## The events the game must give the sound (decided 1-2, 7)

### Main session: simulation data and wiring

None of these is read by any simulation decision, so no result, hash or AI choice changes.

- **E1. A gun-type id.**
  - `GunType` (the 22 ids above) on `GunSpec` and `FitGun`, and a `synced` bit for guns that
    fire through the propeller.
  - The ladders' gun column names the type, and `tools/fit-data/gen.pl` writes it. `planes.cpp`
    sets it for stock guns.
  - It is compiled data. `GunSpec` isn't networked, and a mismatch between versions would only
    change a sound, so E1 alone needs no protocol bump.
- **E2. `Round::gun`:** the owner plane's `GunSpec` slot (0-3) the round came from. It's set in
  `fire_weapons` and `fire_crew`, and is 0 for flak. `write_round` carries it in bits 2-3 of the
  flags byte that already holds `tracer` and `gunner`. That gives near misses their calibre on
  clients, where a round's damage isn't sent.
- **E3. The gun slot on `RoundHitPlane`:** an `Event` field (or 2 bits packed with `part`), set
  from the round in `move_projectiles`, and written by `write_event`.
- **E2 and E3 change messages, so they bump `kNetProtocol`.** Results don't change.
- **The Guns row in Options > Audio is turned on** (decided in `design/sound.md`, Type volumes:
  "a greyed row comes alive when its phase lands"). It is already saved as `guns_volume`.

### Front end only (`core/gun_listen`, pure, like `core/engine_listen`)

- **F1. Shots.** Each tick, each body's `GunState::fired` difference per slot is that slot's
  budget. That covers fixed guns and gunners alike.
  - The host reads its world. A client reads its own predicted plane, and its gunner's from the
    snapshots.
  - **On a client the others' come from their rounds** (as built, step C; this spec first said the
    snapshots carry every plane's `fired`, but only your own plane comes with its guns). Each
    snapshot brings the rounds fired since the last, each once, with its owner, gun slot (E2) and
    tick, so they are counted from those (`RoundCounts`), none twice. Two kinds are missed, and
    neither is drawn either:
    - one that hits something within about 2 ticks of being fired (point-blank), as it's never
      sent;
    - one whose snapshots are both lost. The host sends each round in two, so one lost snapshot
      costs nothing. With two in a row lost out of every seven, a test heard 98 of 115 rounds.
  - This holds at the default `net.snapshot_hz`, 30. At 5 a second some rounds arrive too old to
    play (`kGunJumpTicks`).
  - A drop (a respawn, a reconciliation) counts as 0. A jump over a tick's possible rounds is
    capped.
  - A plane's gun voice starts on its first budget. It stops 2 s after its last shot's tail, or
    when the plane leaves range.
- **F2. Near misses** from `world.rounds` against your plane (above).
- **F3. The empty trigger** from your `InputCommand` (guns, cannons) and the group's rounds.
- **F4. Each hit's sound:**
  - the calibre comes from E3's slot and the shooter's plane;
  - for light flak, from the gun's kind (`by` is −2 − the gun);
  - the surface comes from the construction table and the part, and the armour from
    `armour_share`.
- **F5. Whose hit:** `by` is your body, or `who` is.

### Why no per-shot event

- **Shots are already in what the game sends.** `fired` counts every round, and it's in every
  snapshot. A real `ShotFired` event would add up to 300 events a second per plane (the WB 81
  pods) to `TickEvents` and the network, and tell the sound nothing more.
- **If the main session prefers events,** burst start and stop events per slot would do (two a
  burst). Q12.
- **Without E2 and E3,** a hit's calibre could be read back from its damage today: the
  calibre's damage × the part's armour share, matched against the shooter's calibres. But that
  breaks the day damage varies by range, and near misses on clients would have no calibre. So E2
  and E3 are recommended.

### Multiplayer

- **Your hits on others are heard when the host's event is shown:** about 100 ms
  (`kBehindTicks`) plus the ping after you fire. Predicting hits on the client would sometimes
  play a hit the host didn't count. Q16.
- **Your own guns play from your predicted plane,** so they're immediate. Others' guns are
  `kBehindTicks` behind, as their planes are.
- **Each gun's rounds are counted on the clock its plane moves by** (`GunClocks`, as built in step
  B):
  - your plane's guns on your own ticks (`ClientSync::sequence`), so late snapshots never silence
    them or lose a round;
  - your own gunner's on the newest snapshot's tick: his aim is the host's, so his rounds come with
    the snapshots, a few at once after a lost one;
  - the others' on the tick shown (`ClientSync::shown`), in step C: late snapshots hold their guns
    with their planes, and the caught-up rounds come as a quick rattle (Early shots);
  - in a game on this PC, or a host's, all on the world's tick.
  - A clock that starts again or changes (a battle joined, left or begun afresh) is a new count:
    the voice stops, and nothing fired before is played.
- **Your engine's revs run on your own ticks too** (decided 43, step C), its sound and the rev
  counter's needle alike. They followed the tick shown, so they stood still while snapshots were
  late. The other planes' stay on the tick shown.

## How it's heard (decided 1, 6, 9)

### ARCADE and SIMULATION

| Sound | ARCADE | SIMULATION |
|---|---|---|
| **Your guns** (decided 9, 39, 40) | `sound.own_guns` 0.4: over your engine when you fire, by about 6 dB for eight Brownings, without burying it. The close mix: punchy, full report. Unmuffled. | Through your cockpit, as your engine is: the same muffle (`own_engine_muffle`: 2,000 Hz closed canopy, 4,500 Hz open cockpit). The cockpit mix: thump up, report down ("a deep thump and rattle", `design/sound.md`). `sound.sim_own_guns` 0.63: about level with your engine (Q15). |
| **Your gunner** (Q6) | `sound.own_gunner` 0.7 of your guns' loudness, from behind, the gunner mix | the same, with your engine's muffle |
| **Hits on you** (decided 48) | `sound.hits_on_you` 1.4 of your guns' loudness, unmuffled | the same, of your guns' there, plus the airframe's thud |
| **Your hits on others** (#463) | the outside rule, at `sound.your_hits` | the same, with `outside_muffle` |
| **Others' guns** (step C, decided 44) | `sound.other_guns` 1.0 of your guns' loudness, then the outside rule: falloff, pan, Doppler | the same, and `outside_muffle` (canopy 1,200 Hz −6 dB; open cockpit 3,000 Hz −3 dB) |
| **Others on others** | the outside rule | the same, with `outside_muffle` |
| **Near misses** | 0.6 at the hit radius, r^(−3/4) | the same, with `outside_muffle` |
| **The click** | 0.25, unmuffled | the same |

- **The level budget:** a gun voice peaks at −3 dBFS at most (its limiter), and the mode's gain
  turns it down from there: in ARCADE the loudest fits peak about −11 dBFS. How loud your guns sit
  against your engine: "How loud your guns play" (The gun voice's limiter). The sheet checks both
  (Validation).
- **The levels still to come** (others' guns in step C, hits in D, near misses and the click in E)
  were set against your guns at 1.0. Each is set again against your guns as they now play, and put
  to the owner, in its own step.
- **Every fit is balanced** (#455, design/sound.md, Balance): within 3 dB of the others, the eight
  Brownings as they were; and all the others' guns together have a ceiling, 3 dB over one plane's.
- **Others' guns are a share of yours** (step C): `sound.other_guns`, 1.0 (decided 44), times your guns'
  gain in ARCADE (`own_guns`), in both Sound Modes. So in ARCADE the same guns right beside you are
  as loud as your own before the distance, as this spec first set them, and they follow if your
  guns' level moves. The share is the owner's pick by ear, the same in both modes. In SIMULATION
  from your cockpit they took `sim_own_guns` until #463, 4 dB louder; the standard for every sound
  (design/sound.md) has the outside at one level in both, and then your canopy.

### Distance, Doppler and pan

- **Others' guns follow `Ear::outside`,** as `design/sound.md` says every outside sound does:
  `sound_gain`, `sound_pan`, and `doppler_ratio` at `sound.doppler` 0.5.
- **Doppler moves the whole voice:**
  - the playheads read faster (a straight line between samples, as engine-model voices do);
  - **the barrel clocks follow it only as far as the count allows** (as built, step C; this spec
    first had them run at the full ratio). A shot can't come before its round, so an approaching
    plane's barrels keep the game's rate: run faster, they'd wait for each tick's rounds and fire
    together, one 38 Hz beat for eight Brownings. A receding plane's fall up to 10 ms behind.
- **No propagation delay,** as no sound has one today.
- **A far plane's barrels stay apart** (decided 46): every barrel keeps its own clock at any distance,
  so eight guns churn far off as they do close. Until then (v0.1.2-pre.10 and 11) a slot's barrels
  became one stream beyond `sound.gun_merge_u`, 1,500 u: it saved nothing, as an exact count is still
  a playhead a shot, and it made one steady 38 Hz beat of eight Brownings.
- **Under others' guns, the air's body** instead of the airframe's: two broad resonances at 120 and
  280 Hz (`kGunAir`, est., set by ear).
- **A distance low-pass is new** (air dulls a far gun to a thud, Q8): open up to `falloff_u`, then
  falling evenly by octaves to `sound.gun_far_hz` (start 1,500 Hz) at `range_u`. It stacks with
  `outside_muffle` (`stack_muffles`).
- **The nearest firing planes are heard:** `sound.gun_voices` (start 8, at most 16) of them besides
  your own, the loudest by heard gain, like `sound.engine_voices`: a plane already heard ranks
  2 dB louder (`kKeepHeard`), and a new one starts only from −48 dB (`kStartGain`).
- **Every plane but yours is an "other":** fighters, bombers and their gunners, teammates and bots.
  Bombers are out of the game for now (#283), so in flight it's the fighters' rear gunners (the
  Bf 110's, the Ju 87's) that are heard; bombers' play on the board and the sheet until they're back.
  One plane's fixed guns and gunners share its one voice, all in the outside mix.
- **From the camera** (you're down, or watching a teammate) every plane that fires is heard from
  there, the one the view follows too, at full loudness and with no Doppler, as its engine is.
- **A plane first seen counts from then:** none of the rounds it fired before are played. The same
  goes for a body that becomes another plane or fit, and for a battle begun afresh.

### The Guns type volume

- **Everything in this phase is `kind guns`:** gun voices, hit streams, near misses and the
  click.
- **The Guns row multiplies them** (Master × Effects × Guns, each squared), as it does Engines
  today, and the board shows "TYPE: GUNS".
- **The row is greyed until this phase lands.** Turning it on is the main session's (E-list).

### The voice limit (carried note 1)

**Finding:** the pool of 40 (`kEngineModelVoices`, #419 C) holds only the engine models' memory.
`play_engine` still calls `pick_slot`, and `start_slot` takes an effects slot. So engine-model
voices share the 32 effects slots with everything else, guns included. The pool doesn't protect
them.

The spec:

1. **A keep flag** (`PlayOptions::keep`) on your engine bed, your gun voice and your hit stream.
   `pick_slot` never drops a kept voice. At most four are kept (your own crash is the fourth since
   #409's step 2), so the cap always leaves room.
   Your own engine is never cut (#407).
2. **Drop notices:**
   - When the mixer ends a voice to make room, it posts `Ended{handle, Dropped}` on its return
     ring (the one banks come back on).
   - When it refuses a new voice, it posts `Ended{handle, Refused}`.
   - Both are lock-free, with no allocation.
   - The main thread reads the notices each frame, so its engine and gun listeners know their
     handle is dead.
3. **A way back:**
   - The mixer stores its free effects slots in a relaxed atomic after each chunk.
   - Each tick there's room, the engine listener restarts its nearest dropped engine, one a
     tick. Another plane's engine comes back as soon as there's room (#407).
   - Gun voices and hit streams do the same, after engines: a dropped plane's guns start again with
     its next rounds once there's room and no dropped engine is waiting.
   - **As built (step C):** the audio thread tells its free effects slots after each block, with the
     starts it has run by then, so one place never starts two voices. The nearest dropped come
     back first, one a tick, and one that came back and was dropped again waits 1 s.
   - This is step C's. **In step B,** an engine told its voice is gone lets it go: your own starts
     again at once; another plane's stays silent until it's heard afresh (it had gone out of range,
     been out-ranked or stopped). With no word of room yet, trying again each frame would only have
     it refused or dropped each frame.
4. **The cap.** In a 16-plane fight this phase adds up to about 17 voices (Cost, Voices). Raising
   `sound.voice_cap` from 32 to 48 is Q11.

### Type volumes in the drop order (carried note 2)

- **Recommended: the type volume counts.**
  - `pick_slot` compares heard gain: the voice's own gain × its type's volume (the ramp's
    target, after the square curve). Master and Effects are left out, as they scale every effect
    alike.
  - A type at 0 is the first to go, even before a voice that can still be heard fading out.
  - And the main thread doesn't start a voice whose type is at 0. It starts its loops (engines,
    guns) when the type comes back up.
- **So a muted type takes no slots.**

### The pause fade (carried note 3)

- **Adopt it:**
  - held = Σ (held_k × type_k) >> 16;
  - then fx = ((held × share) >> 16) + Σ (free_k × type_k) >> 16.
- **What it fixes:** the share is applied once, so the result no longer drifts 1 LSB per extra
  fading type. At share 100% and type volumes at 100 it equals the single sum exactly, and a
  test pins that.
- **The multiplies:** by my count, 9 a side either way.
  - Today: 5 share multiplies and 4 type multiplies a side.
  - The note's form: 4 + 1 + 4.
  - So the change is for exactness, not speed. The "four fewer" doesn't show up in my count;
    recount at build.

## Cost

### CPU (est.; measured on the sheet at step B as the engines' are)

- **A gun voice:**
  - each playhead is a table read (and an interpolation under Doppler): about 8 integer
    operations a sample;
  - the body's two resonators and the scheduler add about 60.
- **So:**
  - a Hurricane I's eight Brownings: about 9 playheads, about 130 operations a sample: about
    0.2% of a core;
  - the busiest fit (WB 81 pods, 18 playheads): about 0.3%.
- **Hit streams** are 1-4 playheads: about 0.05% each (as built 0.14-0.17%: the limiter and body).
- **The near-miss stream** costs less than that.
- **A 16-plane dogfight** (your guns plus the 8 nearest firing, 8 hit streams, near misses):
  - worst case about 3% of one core, every voice at the busiest fits;
  - typically 1-1.5%;
  - merging a far plane's barrels, meant to cut this, saved nothing and is gone (decided 46).
- **Budget: 3% of a core** in that case. With the engines' measured 2.8% (singles) to 5.3%
  (twins), the audio stays under 9%.
- **Measured on the sheet (step B), with the limiter and body:**
  - a voice with one gun: about 0.17% of a core, nearly all of it fixed (the limiter and body);
  - a plane's whole fit: 0.17-0.24% on a quiet machine, the busiest (the Ju 87D's two MG 17s and
    WB 81 pods, 340 shots a second) 0.20%. The timing is rough: a run beside other work gave up
    to 0.31%.
- **Measured on the sheet (step C)**, through the mixer at a Doppler ratio and behind a canopy (a
  busy machine, so rough):
  - another plane's eight Brownings: 0.20% of a core; the busiest fit: 0.27%;
  - the worst case above, yours and 8 others all at the busiest fit: 2.35%, which leaves about
    0.65% of the 3% for hits and near misses. With `gun_voices` at its most, 16, it's 4.3%.
  - The limiter now divides in 32 bits, to the same samples: a voice's fixed cost is about half
    step B's.
- **The listener's front-end work** (fired differences, near-miss tests over a few hundred rounds
  a tick) is a few microseconds a tick.

### Voices in a 16-plane dogfight

| Voices | At most |
|---|---|
| Your engine (kept) + 8 heard engines | 9 |
| Your guns (kept) + 8 heard firing planes | 9 |
| Your hit stream (kept) + planes you're hitting + others' streams | 1 + 2 + 6 |
| The near-miss stream; the click | 1 + rarely 1 |
| Blasts, crashes, flak bursts and heavy flak guns, your own crash (kept) among them; falling bombs (#409) | 12 + 6 |
| Light flak guns (#409) | 4 |
| Gliding (#410): the wind and your propeller, once your engine has given back its voice | 1, or 2 as it dies |
| Other planes' engines dying at that moment, on top of the 8 (#410) | 1 each, 7 at the very most |
| Your ears ringing after a wound (#410) | none of these: a place of its own outside the cap |
| **Total** | **about 53, and 1 more for each engine dying** |

- **It's past the 48** (Q11, decided 20) in the very busiest fight. Without near misses and the
  click, which aren't built yet, it's 49, and 50 as you glide (51 for the few seconds your engine
  takes to die). **Each other plane's engine dying just then is one more:** the ninth nearest takes
  its place among the 8 at once, and it's heard on top for 2.1 s shot out, 1.7 s burnt out or 3.9 s
  out of fuel. With two of them it's 52 as you glide; with all 16 planes heard, 58. Crashes and
  flak's bursts share the blasts' 12 (design/sound_blasts.md, The mix); the light flak guns are 4
  more. Falling planes' winds take the places the 8 engines leave, so they add none. The cues and
  the rest of the wind (#410) will add about 3 *est.*: some 55 with everything, and 1 more for each
  engine dying.
- **What a higher cap would cost** (measured with every built voice above playing, this machine):
  5.8% of a core at 48, and 6.1% at 56 with six more voices; 7.3% and 7.8% with every other plane a
  twin. The cost is the sounds that play, not the cap: 64 costs what 56 does. It stays 48 until the
  owner says.
- **What goes first when it's full** is the quietest by its gain x its type's volume, a blast, crash
  or burst by what's left of it too (#409, step 3): one all but died away, or a rush just let go, as
  it comes in from nothing; then the farthest engines, guns (flak's too) and hits, whose gain is
  their distance's. Your engine, your guns, the hits on you and your own crash never go. As places
  free up the engines come back first, then the rest.
- **What a blast is worth there** (`PlayOptions::level`, `full`, `length`; #409, step 3): its gain x
  its table's own loudness (14 dB from the smallest bomb to the largest) x how far it has died away.
  `core/blast_listen` ranks its own 12 the same way. Every other sound says neither, and is ranked
  by its gain as before.

### Memory and load

- **Gun tables:** 22 types × (close + outside + 1-3 cockpit installations) × 4 variants:
  about 5 MB.
- **Hits:** 225 one-shots of up to about 500 ms: about 6 MB (4.7 MB with three variants).
- **Near misses and the click:** about 0.3 MB.
- **Built at load:** about 4 M samples by integer code, est. 50-100 ms, on the loader beside the
  recipes.
- **Gun voices** come from a pool set aside when the mixer is made (`kGunVoices`, start 32), as
  engine models do: playhead state and the body's resonators, about 1 KB each.
- **As built (step B):**
  - the tables come to **7.0 MB** (7.1 in step B): 30 gun types and rates (each gun type at its sheet rate, and
    every rate a plane flies one at), built in 85-110 ms at load. Since decided 45 a gun's tables
    are the same at every rate, so 8 of the 30 repeat another (12 of 40 with Japan's); they're kept (decided 31), as the
    mechanism would need them again;
  - a gun voice is **9,840 bytes** since step D (9,832 in C, 9,432 in B; its limiter over half of
    it), so the pool of 32 (24 until the light flak guns, #409) is about 0.31 MB;
  - a hit stream (step D) is **15,392 bytes**, so its pool of 26 is about 0.4 MB.

## Determinism and tests

- **Deterministic:** integer-only, seeded by the plane's body index, slot, part and variant,
  never the clock. The same commands give the same samples on MSVC and GCC.
- **New golden hashes:** one shot table for each action (closed bolt, open bolt, blowback, gas,
  delayed blowback, big recoil, loader, rotary; `tests/test_gun_model.cpp`), and one second of an
  eight-Browning gun voice fed as the game feeds it, close (ARCADE) and in the wing (SIMULATION),
  with its body and limiter (`tests/test_gun_voice.cpp`, since step B); each crack-led and
  thump-led. Since decided 45 each action is pinned with its mechanism turned back on too, so the
  model kept for it can't drift unheard. The synth's five hashes don't move. Step C adds one of an outside voice, passing with
  its Doppler (`tests/test_gun_voice.cpp`). Step D adds the hits' bank, a hash a surface, and hit
  streams' (`tests/test_hit_model.cpp`, `tests/test_hit_voice.cpp`). The XF-77 Starling's L-7 adds
  one of its laser bolt at 1,000 a minute, every mix and variant (`tests/test_gun_model.cpp`).
- **Tests:**
  - the budget: exact counts, including a single 57 mm shot;
  - barrel 0 lands on the game's shot times, and the detunes sum to zero;
  - no allocation in the gun voice;
  - the keep flag and the drop order by heard gain, with a type at 0 dropped first;
  - drop and refuse notices;
  - the pause fade equals the single sum at 100;
  - near-miss closest approach (once per round, inside the band, not a hit);
  - fired differences (a drop is 0, a jump is capped);
  - every plane has a construction row;
  - every gun type used has a spec;
  - every spec parses with no mistakes.

## Recordings

Free-licence recordings may be studied (CC0, CC-BY, public domain), never committed, shipped or
sampled, as for the engines.

- **What to look for:**
  - ground firing of a Browning .303, an MG 17, a .50 M2, an MG 151/20 and a Hispano
    (museum and airshow demonstrations, Wikimedia Commons, Freesound);
  - and, for near misses, range recordings of supersonic cracks.
- **For the hits (2026-12-23):** struck sheet metal, anvils, drums, cloth, wood and bullet impacts, all
  CC0, from the Internet Archive (the USC / Sunset Editorial library; Nicholas A. Judy's The Designer's
  Choice) and OpenGameArt (rubberduck, blacklodge, BMacZero). Measured only: how long they last, how
  few lines hold their energy, how much two hits differ. The guns were built without any.
- **`--ref-sheet` pictures them.** Its pulse measure gives a recording's firing rate, and its
  centre gives the report's.
- **They're checks, not targets.** As the owner found with the engines, old recordings can be
  poor. The owner's ear decides.

## Build plan

Each step is a test build, with WAVs from `--sound-sheet` for the owner's phone. **Hear:** says
what to listen for.

- **0. Main session:** E1-E3, the protocol bump, the Guns row. This is data only and can go
  first or alongside A.
- **A. The gun model and the five named guns** (`wof-sound`): `core/gun_model`, its spec parser
  and table builder, and specs for `browning-303`, `mg17`, `browning-50`, `mg151-20` and
  `hispano-ii`. The sheet renders for each:
  - `gun-<id>-single.wav`: one shot, close;
  - `gun-<id>-burst.wav`: one gun, 1.5 s, close;
  - `gun-<id>-outside.wav`: the same burst at 400 u;
  - the fit WAVs: `gun-hurricane1-0.wav` (8 Brownings, out of step), `gun-bf109f4-0.wav`,
    `gun-p47d-0.wav`, `gun-fw190a3-0.wav` and `gun-spitfire5b-0.wav`, each also `-sim` (the
    cockpit mix);
  - their measures in `numbers.txt` (peak, RMS, report centre, the pulse as shots a second, cost
    as a share of a core);
  - and one chip-style Browning burst for Q1.

  **Hear:** the five guns side by side: rate, weight, the eight-gun roar, close against cockpit.
- **A2. Body** (decided 26-33, `wof-sound`): the report's body, the wider and longer gas, the
  quiet short ring, the lower and broader transients, the thud of a thump (How a gun sounds and
  The shot tables), and the first barrel at the press (decided 29). Every `gun-*` render of A
  comes twice, `-crack` and `-thump` (decided 30): `gun-<id>-{single,burst,outside}-{crack,thump}`,
  `gun-<fit>-{crack,thump}` and `gun-<fit>-sim-{crack,thump}`. `gun-browning-303-chip` stays,
  once, at the crack-led burst's RMS. Each thump-led render also has a listening copy,
  `<name>-matched` (`gun-hurricane1-0-thump-matched.wav`), at its crack-led twin's whole-file RMS,
  or at a −1 dBFS peak if that's less (decided 34), with its gain in `numbers.txt`; the model and
  its levels don't change. `numbers.txt` adds each render's power under 200 Hz,
  200-800 Hz and over 1 kHz, and gives the measures and guards for each lead. **Hear:** body, not
  plinks; crack-led against thump-led, to pick one. The owner picked thump-led with more crack
  (decided 37): its report 2 dB over its thump by energy, now the default. Crack-led and the
  matched copies stay on the sheet for the next listen.
- **B. Your guns in flight:**
  - the gun voice in the mixer (`StartGuns`, budgets, playheads, the shared body);
  - the keep flag, notices and the drop order;
  - the pause fade;
  - your guns in ARCADE and SIMULATION;
  - the other 17 specs;
  - the board plays a gun type, or a plane's fit, while a key is held;
  - `draft-gun-burst` removed.

  The sheet gets every gun's burst and every fit (`gun-<plane>-<step>.wav`). **Hear:** every
  plane's guns from your cockpit, in both modes.

  **As built:**
  - **The sheet** renders, thump-led: `gun-<id>-single` and `gun-<id>-burst` for all 22 gun types
    (a burst at the gun's sheet rate, at least 1.5 s and six shots, fed as the game feeds it);
    `gun-<id>-burst-crack` for the five named guns only, so crack-led stays renderable; and
    `gun-<plane>-<step>` and `-sim` for every fighter at every GUNS step (the trigger's guns), with
    `gun-<plane>-gunner` and `-gunner-sim` for a plane that takes a rear gunner. The `-outside`
    renders, the matched copies and the chip burst are gone: the outside comes back with C's
    fly-by. Each line gives its rounds, shots, limiter depth and cost, and a table sweeps the drive.
  - **The sound board's GUNS rows:** every gun type, after the tunes. Holding G (the pad's LT)
    fires it: alone, one gun at its sheet rate in the close mix at full loudness; or, with Q and
    E, as each plane and GUNS step whose trigger fires it (and each plane's own gunner), as yours
    in flight in the preview's Sound Mode (C). Let go, its last shots ring out. The panel shows the
    gun's figures, the guns that fire and their mixes, the drive and ceiling, and one shot's
    waveform (scaled to its peak). `--board-sound browning-303 --board-as hurricane1:0` opens it
    on a fit (`:gunner` for a gunner).
- **C. Others' guns and gunners** (`wof-sound`):
  - F1 for every plane, with Doppler (its barrel clocks too), distance, the air low-pass and muffles
    (Distance, Doppler and pan; the far merge, built here, went with decided 46);
  - the nearest N, and the voice limit's way back for engines and guns (The voice limit, 3);
  - `sound.other_guns`, `gun_voices` and `gun_far_hz` (tuning format 65; test builds
    v0.1.2-pre.10 and 11 had them as 62, with `gun_merge_u`, gone since decided 46);
  - the synchronised guns' cockpit mix (decided 42) and your engine's revs on your own ticks
    (decided 43);
  - the board: the fly-by key on a GUNS row flies that gun, or the plane picked, past you firing;
    and a bomber's gunners join the planes to pick from.

  Sheet, each as played (its share, distance and Doppler), firing as it passes 40 u off, as the
  engines' fly-by:
  - `gun-<id>-flyby.wav`, one gun of each type;
  - `gun-<plane>-<step>-flyby.wav` for step A's five fits, and `-flyby-sim`, heard through a closed
    canopy;
  - `gun-<bomber>-gunners-flyby.wav` for each bomber with gunners.

  `numbers.txt` also gives eight Brownings of another plane at 100, 400, 1,000 and 2,000 u against
  your own and against your engine, in both modes. The owner picks `other_guns` from mixes.

  **Hear:** a dogfight's guns around you; a bomber's gunners; how loud others' guns are against
  yours; an engine dropped and coming back.

  **As built:**
  - **The fly-bys** are mono, so their pan isn't in them. A bomber's gunners fire together in
    0.6 s bursts, as the game times them, one of them at the closest point.
  - **Two more guards:** the loudest fly-by peaks under −1 dBFS, and every fly-by fires exactly its
    rounds. The 3% budget is timed and reported.
  - **Eight Brownings of another plane** at `other_guns` 1.0, against your own eight / your engine
    at full throttle:

    | | Your own | 100 u | 400 u | 1,000 u | 2,000 u |
    |---|---|---|---|---|---|
    | ARCADE | −21.6 dBFS | −3 / +3 dB | −7 / −1 dB | −12 / −6 dB | −17 / −11 dB |
    | SIMULATION, closed canopy | −18.7 dBFS | −10 / −9 dB | −14 / −13 dB | −19 / −18 dB | −23 / −23 dB |
    | SIMULATION, open cockpit | −18.3 dBFS | −6 / −5 dB | −10 / −9 dB | −15 / −14 dB | −19.5 / −18 dB |

    Since #463 the two SIMULATION rows are 4 dB lower: at ARCADE's level, then through the cockpit
    (design/sound.md, The standard for every sound).
  - **On the board,** F flies a GUNS row past you, and G on a bomber fires its gunners as another
    plane right beside you. `--board-fly S`, with `--shot`, shows a sound S seconds into its fly-by.
  - **Decided 42 changes four fits' SIMULATION renders:** `fw190f8-0` and `fw190d9-0` to `-2`, 0.7 to
    1.5 dB louder while firing, with more under 200 Hz. Every other render is byte-identical to
    the approved build's.
  - **Then decided 45 changed every gun:** the click's two causes gone, the fits' levels while firing
    within 0.4 dB of before (eight Brownings +5.9 dB over your engine in ARCADE, +0.8 in
    SIMULATION). Away from its shot, nothing above 4 kHz now stands more than 6.4 dB over what's
    around it; the Molins's click stood 49 dB over.
- **D. Hits** (`wof-sound`):
  - `core/hit_model`: the bank (What a hit sounds like; The calibres' numbers), integer-only;
  - `core/hit_sound`: the construction table, and an event's calibre, surface and armour (F4);
  - the hit streams in `core/mixer`, and `core/hit_listen`, pure: whose hit it is, how it's heard and
    which streams play (Levels; Many hits), with the voice limit's keep flag, notices and way back;
  - `sound.hits_on_you`, `your_hits`, `other_hits` and `hit_voices` (tuning format 66);
  - the board's HITS rows, after GUNS, one a calibre: Q and E pick what's struck, holding G lands
    that calibre's usual gun on you at its rate, F flies a plane past you being hit, C is the
    Sound Mode;
  - no change to the simulation or the network: step 0 brought all the events need.

  Sheet, each as played (the mixer, the limiter, the mode):
  - `hit-<calibre>-<surface>.wav` for all 45 pairs: its five hits half a second apart, then a
    second of that calibre's usual gun at its rate, all hitting. The armour's tack is over metal skin,
    as in the game;
  - `hit-armour-ping.wav`, a 20 mm on the plate alone;
  - `hits-on-you-<plane>.wav` and `-sim`: your engine at full throttle, and rifle rounds, then 20 mm,
    on each part in turn (fuselage, engine, a wing, the tail, the pilot's armour): the Hurricane I
    (fabric and metal), the Spitfire IX (metal), the Mosquito VI (wood);
  - `hits-yours.wav` and `-sim`: your eight Brownings firing at a Bf 109E 300 u ahead, two in five
    hitting; and `hits-yours-cannon`, a Tempest V's four Hispanos;
  - `hits-others.wav` and `-sim`: a fight 400 u off, then 1,200 u, its guns and hits.

  `numbers.txt` gives each hit's peak, RMS, length and power by band, and each scene's hits against
  your guns and your engine. Guards: a hit peaks under −1 dBFS; the calibres rise in level in their
  energy order on every surface; a shell's fabric holds less in five
  lines than its metal, and a bullet's dies sooner (about 55 ms against 140); the middle one of a
  kind's five hits has at most half of its energy over 300 Hz in five lines on metal, 65% on armour
  (decided 47; the MK 108 on armour left out, as its own boom leads); no hit passes the No ticks
  limits; a hit stream costs under 0.2% of a core.

  **Hear:** hits on you by part (a Hurricane's fuselage rips; its engine clanks; its armour
  tacks), your hits on others, others' far off.

  **As built:**
  - **How loud a hit is:** a rifle round's hit is 3 dB under a .303's own shot. Level with it, the
    limiter flattened the cannon's hits towards the rifle's.
  - **Then decided 47 changed every hit:** the owner heard the first build as "a little too
    cartoonish" and picked B of four versions. The clean rings, the tear's sweep (3.2 kHz to 700 Hz),
    the falling thud, the crackles that stood out after a cannon hit and the armour's chime are gone.
  - **The airframe's thud in SIMULATION** is the guns' body 14 dB louder: at 6 dB it added almost
    nothing.
  - **Hits on you are one stream with two sides,** so both wings can be struck at once.
  - **The 2-pounder's flak is heard as the 37 mm:** its shell bursts, and the bank's 40 mm is the
    Vickers S's solid shot. **A shooter or gun that's gone** counts as a rifle round.
  - **The guards:** calibres within 40% of each other in energy (0.7 dB) may fall in either order, as
    the limiter decides those; no sample steps more than twice a smooth rise to the hit's peak.
  - **`hits-yours` and `hits-others` have no engine in them;** the mixes for the levels do.
  - **Cost:** a stream of hits on you, all its playheads busy, 0.16% of a core; the others about 0.14%.
    The bank is 6.0 MB, built a calibre to a thread at load: 80-115 ms on many cores, 160 on four, 330
    on one. Everything at its absolute busiest (your guns,
    8 others' and 7 hit streams, nine planes each firing 340 rounds a second) is 3.5%, over the
    3% budget; nine planes with eight Brownings and 7 planes hit 60 times a second, 2.7%.
  - **At the owner's levels** (decided 48 and 49), RMS while they land, against your eight Brownings /
    your engine at full throttle:

    | Hits | ARCADE | SIMULATION |
    |---|---|---|
    | On you, 12 rifle rounds a second | −8 to −9 / −2 to −3 dB | −4 to −6 / −3 to −5 dB |
    | On you, five 20 mm a second | −4 to −6 / 0 to +2 dB | −1 to −3 / −2 to 0 dB |
    | Yours, eight Brownings hitting | −4 / +2 dB | −3 / −2 dB |
    | Others', 400 u off | −13 / −7 dB | −19 / −18 dB |
    | Others', 1,200 u off | −19 / −13 dB | −25 / −24 dB |

    Since #463 hits on others are far quieter, yours by distance too: Levels, above.
  - **Near full scale in SIMULATION:** the sheet's and the mixes' mono renders are 3 dB louder than what
    each ear gets in the game, where most sounds sit in the middle. In the game's own mix, all volumes
    at 100, your engine, your guns and five cannon hits a second never pass full scale; with two or
    three others firing close and four engines round you, once in about 15 minutes, for 0.2 ms. ARCADE
    never does (−1.5 dBFS at most).
- **E. Near misses and the click.** Sheet:
  - `nearmiss-<calibre>-8u.wav`, `-20u.wav` and `-40u.wav`;
  - `nearmiss-<calibre>-whizz.wav`;
  - `click.wav`.

  **Hear:** rounds cracking past, by calibre; the click on an empty trigger.
- **F. Synchronised guns' lilt (if Q7 is yes) and the tuning pass.** Sheet: `gun-bf109e3-0.wav`
  with and without the lilt. **Hear:** cowl guns stuttering with the prop.

**Validation on the sheet (automatic guards, not targets):**

- each firearm's pulse is within 2% of its game rate (measured dry, with no body or limiter, while it
  fires; past 50 shots a second, the M61A2's 100, the shots are a tone, so its rate is read from
  the pulse spectrum's peak near it instead);
- the report centres fall in the energy order above;
- `xwing-laser` is left out of the report-centre guard only: it has no report whose centre the
  energy sets. Its dry pulse still reads its 16.7 shots a second (the sheet's full-level burst
  picture says 33.3 Hz, that envelope's second harmonic). Its own test checks the chirp falls, its
  close and outside mixes are the same report, its variants differ, and it starts and ends in
  silence;
- the loudest ARCADE fit peaks under −1 dBFS;
- an eight-Browning burst, as played, is 4-8 dB over your engine's RMS in ARCADE and within 3 dB of
  it in SIMULATION (decided 39 and 40; until then 12-18 dB, ARCADE only);
- the busiest fit's voice costs under 0.4% of a core.

## Open questions

**Step D's** (2026-12-23), waiting on the owner:

1. **How loud hits on you are.** Answered: decided 48.
2. **How loud your hits on others are.** Answered: decided 49, then 51.
3. **The CPU budget** in the case nobody should meet, 3.5% against 3%. **Recommended: accept it.**
4. **A limiter on the final mix.** Built with #409's step 1 (`FinalLimiter`; design/sound_blasts.md,
   Step 1 as built): both sides under one gain, a ceiling of −0.3 dBFS, and every sound under it as
   it was, 1 ms later.

**Step C's** (2026-12-22; 2 and 3 are still the owner's to answer):

1. **How loud others' guns are** (`sound.other_guns`). Answered: decided 44, then 52.
2. **Doppler on the rhythm.** The pitch carries it; an approaching plane's rhythm can't quicken
   without shots before their rounds, or every burst starting late. **Recommended: leave it.**
3. **Others' shots in a joined game.** Counted from their rounds, which misses point-blank ones and
   those lost with two snapshots in a row on a bad connection (F1); or a count for each plane in
   the snapshots, with a protocol bump. **Recommended: leave it.**
4. **A trace of mechanism on close passes.** Settled by decided 45: none, near or far.
5. **The far merge.** Answered: off, decided 46.

**The design's own:**

All 16 were answered on 2026-12-20 (Decided, round 3); the owner took every recommendation.
They stay below for their reasoning.

1. **Style.** As real as possible (the engines' rule since 2026-12-20), or the chip sound
   `design/sound.md` keeps for other effects? **Recommended: real,** so guns sit with the
   engines. Step A's sheet carries one chip-style Browning burst to compare by ear.
2. **The Hurricane I's wings.** The owner's example has its wings fabric. But the game's
   Hurricane I is the 1940 standard with metal stressed-skin wings (`hurricane1.md`; fabric wings
   were the early ones, S17). Its fabric is the rear fuselage and the control surfaces.
   **Recommended: as the game flies it:** metal wings, a fabric fuselage and tail, so a hit on
   its fuselage rips and its wings clang. The same goes for the IIc.
3. **Wood.** The Mosquito is wooden (balsa-plywood, with doped fabric over it). **Recommended: a
   fourth surface, wood** (a dry, hollow knock with splintering), as its real construction. The
   alternative is fabric, but a rip doesn't fit plywood.
4. **Mixed parts.** One surface per part (its main covering by area), or a share where a part
   was really mixed?
   - The F4U's outer wings were fabric aft of the spar.
   - Many tails had fabric rudders and elevators.
   - The Heyford's and Hurricane's fuselages were metal forward and fabric aft.

   **Recommended:**
   - one surface per part;
   - the Heyford's gunners by position (in the table);
   - the F4U's wings with a fabric share (est. a third, by area from its drawings);
   - every tail its fixed surfaces' covering.
5. **Where armour pings.** Wherever the game's armour covers the part (real plates and field
   plates alike), or only where the real plane had it? **Recommended: wherever the game's armour
   covers it,** in every zone, so the ping always matches the halved damage. Field plates exist
   only on the early planes.
6. **Gunners on two-seaters.** The Bf 110C's and Ju 87D's rear gunners fire too, enemy and your
   own (`fire_crew` runs for players' planes). **Recommended: heard like bombers' gunners.** Your
   own gunner is one of your plane's guns (from behind, in your cockpit, at 0.7 of your guns).
7. **Synchronised guns' lilt.** Gate cowl guns' shots to the propeller's blade gaps, so they
   stutter with the engine? **Recommended: yes,** at step F, for every plane's `synced` guns.
8. **Distance dulls guns.** Add an air low-pass by distance for guns and hits (open at
   `falloff_u`, about 1,500 Hz at `range_u`), so a far gun is a thud? It's new to the outside
   rule. **Recommended: yes for this phase's sounds;** the engines could take it later.
9. **Near misses' whizz.** Every round really is supersonic, so every near miss cracks. The whizz
   is the wake, heard only very close. **Recommended:**
   - a crack within 40 u, by calibre and distance;
   - a whizz too within 16 u, its length set by the crossing speed.
10. **The click's moments.** **Recommended:**
    - a click on each press of an empty trigger;
    - and one when a held trigger's last gun runs dry;
    - a gun running dry in a still-firing group drops out of the roar silently.
11. **The voice cap.** Today's 32 effects slots would be about one short in a 16-plane fight
    with this phase. **Recommended: `sound.voice_cap` 48,** with `sound.gun_voices` 8 and
    `sound.hit_voices` 6. The mixer's cost is in voices that sound, not in slots.
12. **For the main session: the shot event.** Derive shots from `fired` (no simulation change),
    or add burst start and stop events? **Recommended: derive.** E1-E3 are all the simulation
    needs.
13. **Game data that looks wrong** (the game isn't changed; the sound plays the game's rate):
    - a. **The P-36A's wing .30s at 1,000** (fits 1-3), against the P-40B's wing .30s at 1,200.
      They're the same unsynchronised M2 .30; real 1,200 (S1, S14). **Recommended: 1,200.**
    - b. **The Bf 109B's wing MG 17s at 1,000** (fits 2-3), against 1,200 on the Bf 110's and
      Ju 87's (real unsynchronised 1,200, S3). **Recommended: 1,200.**
    - c. **The Lewis at 800** (Gladiator, Gauntlet prototype; [planes 41]: "about 800" for the
      1918 aircraft gun) **and 700** (Heyford; [planes 54]: the RAF's Mk III). **Recommended: one
      rate,** the Mk III page's 700, if both planes' guns were Mk IIIs *nc*.
    - d. **The MG 131 at 750 (est.),** against a real 900 (S6, S14). Every MG 131 in the game is
      a synchronised cowl gun, so 750 may stand for the synchronised rate. **Recommended: keep
      750 and note it as synchronised;** otherwise 900.
    - e. **The Yugoslav Fury's wing guns** (type unknown). **Recommended: sound them as Browning
      .303s** at the data's 1,000 (est.), until a source names them.
14. **Hits on ground targets** (`RoundHitTarget`: vehicles, guns, buildings) aren't in decided
    2, and ground strikes are out (decided 8). **Recommended: leave them for #409,** with the
    ground's blasts.
15. **Your guns' level in SIMULATION.** "Through the cockpit, as the engine is" sets the muffle.
    **Recommended: the level as the engine's** (`sim_own_guns` 1.0, as `sim_own_engine`). The
    guns' peaks still top the engine when they fire.
16. **Late hit sounds in multiplayer.** On a client your hits are heard about 100 ms plus the
    ping after you fire. **Recommended: accept it.** A predicted hit the host didn't count would
    be a false cue.

## Decided

### Round 1 (2026-12-19)

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 1 | Whose guns are heard? | Yours, other fighters' (enemies and teammates, by distance with Doppler), and bomber gunners'. | Gun voices for your plane and the nearest 8 firing planes, gunners included (F1). Others by `Ear::outside` with Doppler on the voice and its barrel clocks. Two-seaters' gunners: Q6. |
| 2 | Which hits are heard? | Hits on your plane, your hits on others, and others hitting others. | Hit streams: yours (kept), each target you hit, and the nearest 6 others' (Levels). |
| 3 | Several guns of one type (eight Brownings)? | Out of step, a thick roar; each gun its own rhythm, slightly apart. | One voice per plane, a barrel per real gun: barrel 0 at the game's rate, the rest detuned up to ±2% (summing to zero), started up to 25 ms apart, jittered 1%. Exact counts by budget. |
| 4 | How do hits differ? | By calibre and surface: fabric rips and snaps, metal clangs and bangs, armour plate rings with a ping. | The hit model: 9 calibres × surfaces × 5 variants (3 until decided 47); HE bursts; solid shot's crash. |

### Round 2 (2026-12-20)

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 5 | Surface by what? | Per part, by its real construction (engine, left or right wing, fuselage, tail, pilot): a Hurricane I's fabric wings rip while its engine clangs, and a hit at the pilot pings off armour plate where the plane really had it. | The construction table, all 43 planes. Armour by the game's `armour_share`. The Hurricane I's wings: Q2. Where armour pings: Q5. |
| 6 | Your hits on others? | Always clear, as feedback, at a set level a bit under hits on your own plane, whatever the distance. | `sound.your_hits` 0.7 against `sound.hits_on_you` 1.0 (−3 dB). No falloff, no Doppler, never muffled. (Until decided 51: by distance now, as every outside sound.) |
| 7 | Extras, yes? | An empty-gun click, and near misses (rounds cracking or whizzing past your plane). | The click (F3); near misses (F2) by Whitham's N-wave with a close whizz (Q9, Q10). |
| 8 | Extras, no? | Rounds hitting the ground. | None. Ground targets: Q14. |
| 9 | Your own guns? | In ARCADE: full and punchy, the loudest thing when you fire, over your engine. In SIMULATION: heard through the cockpit, as the engine is. | ARCADE: the close mix, 1.0, 8 dB over the bed (0.4 since decided 39). SIMULATION: your engine's muffle and the cockpit mix by installation. Level: Q15. |

### Round 3 (2026-12-20): the spec's open questions

All 16 answered; the owner took every recommendation. The rates of fire that look wrong (Q13)
are fixed in the game in a separate gameplay issue, not here; the sound plays whatever rate the
game has.

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 10 | Q1 Style | Real, like the engines. | The gun model; step A's sheet carries one chip-style burst to compare. |
| 11 | Q2 The Hurricane I's wings | As the game flies it (told: the 1940 standard's metal wings): its fuselage and tail rip, its wings clang. The IIc the same. | The construction table. |
| 12 | Q3 Wood | Add wood, a fourth surface. | The Mosquito's wood. |
| 13 | Q4 Mixed parts | One surface per part; the Heyford's gunners by position; the F4U's wings with a fabric share; tails by their fixed surfaces. | The construction table. |
| 14 | Q5 Where armour pings | Wherever the game's armour covers the part, field plates included. | `armour_share`. |
| 15 | Q6 Two-seaters' gunners | Heard like bombers' gunners; your own gunner one of your guns, at 0.7. | F1. |
| 16 | Q7 Synchronised guns | Yes, the stutter with the propeller. | Step F. |
| 17 | Q8 Distance dulls guns | Yes, an air low-pass by distance for guns and hits. | Distance, Doppler and pan. |
| 18 | Q9 Near misses | A crack within 40 u by calibre and distance, and a whizz too within 16 u. | Near misses. |
| 19 | Q10 The click | On each press of an empty trigger, and once when a held trigger runs dry. | The empty-gun click. |
| 20 | Q11 The voice cap | `sound.voice_cap` 48, with `sound.gun_voices` 8 and `sound.hit_voices` 6. | The voice limit. |
| 21 | Q12 The shot event | Derive shots from `fired`: E1-E3 only. | The events. |
| 22 | Q13 Game data | Fix the rates in their own gameplay issue (a: P-36A wing .30s 1,200; b: Bf 109B wing MG 17s 1,200; c: one Lewis rate, 700 if both are Mk IIIs; d: the MG 131 kept at 750, noted as synchronised; e: the Yugoslav Fury's wing guns as Browning .303s). | Guns in the game. |
| 23 | Q14 Hits on ground targets | Left for #409. | Out of scope. |
| 24 | Q15 Your guns in SIMULATION | As loud as your engine (`sim_own_guns` 1.0; 0.63 since decided 40, to make it so). | ARCADE and SIMULATION. |
| 25 | Q16 Late hits in multiplayer | Accepted; no prediction. | Multiplayer. |

The owner confirmed the design by answering every question (2026-12-20). Building starts from
step 0.

### After step A (2026-12-21): the owner listened to the five guns and five fits

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 26 | How the guns sound | Needs changes: "They're too hollow sounding. They need a little bit more body to them. They sound like plinks rather than machine gun fire." | Step A is redone (A2) for body before B. |
| 27 | The level budget (eight Brownings 3.4 dB over the bed, not 12-18) | Not chosen yet: body raises the average level, so it is measured again after A2 and asked then. | Levels. |
| 28 | Which barrels are exact | One per gun entry, as built: each entry's first barrel on the game's rate, its others detuned (the steady beat between entries stays). | The gun voice. |
| 29 | A burst's start | The first barrel fires the instant the trigger is pressed; every other barrel keeps its 0-25 ms start. | The gun voice. |
| 30 | Crack against thump (a shot's parts mixed by energy or by peak) | Render both, crack-led and thump-led, each with more body; the owner picks by ear. | Step A2. |
| 31 | Tables per gun type and rate | Per rate, as built (a few MB in all). | The gun model. |
| 32 | The Fw 190A-3's MG FF on the sheet | The MG 151/20's sound stands in until the MG FF's own spec in B. | Step B. |
| 33 | The spec format's `calibre` line and `delayed-blowback` action | Keep both. | The spec format. |

### After step A2 (2026-12-21): crack-led and thump-led, with body

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 34 | Crack-led or thump-led | Not picked yet: level-match them first. Thump-led came out about 2.5 dB quieter by RMS, which biases a side-by-side, so the sheet adds listening copies of the thump-led renders at the crack-led ones' loudness. The model, its levels and its guards are unchanged. | Step A2. |
| 35 | The level budget (decided 27): eight Brownings 5.9 dB over the bed crack-led, 3.4 thump-led | A limiter on the gun voice in step B, so the roar sits 12-18 dB over the bed without clipping. | Levels; step B. As played it's 4-8 dB since decided 39. |
| 36 | The first barrel on the trigger (decided 29) | As built: the plane's first gun's first barrel fires at the press; an open-bolt gun's bolt is heard from the press and its shot about 3 ms later (until decided 45: the bolt isn't heard, so the shot is at the press). | The gun voice. |
| 37 | Crack-led or thump-led, heard at equal loudness | "Add more crack", on thump-led: keep thump-led's weight and raise its crack over it, a balance between the two. | Step A2. |
| 38 | The five guns and five fits, thump-led with more crack (report 2 dB over the thump by energy, `kThumpCrackCdb` 200) | Approved: "Good, go on to B". | Step B. |

### After step B (2026-12-21): the test build v0.1.2-pre.8

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 39 | Your guns' loudness against your engine in ARCADE (eight Brownings about 14 dB over it, decided 35) | "The guns are louder than the engines". Of four mixes over a Merlin at full throttle (guns as built, or 4, 8 or 12 dB down), the third: 8 dB down. | How loud your guns play; ARCADE and SIMULATION. |
| 40 | The same in SIMULATION (about 5 dB over the engine) | Decided 24 stands: as loud as your engine. `sim_own_guns` 1.0 didn't give that, since the limiter came after it; 4 dB down does. Heard in v0.1.2-pre.9 and left there (41). | How loud your guns play; ARCADE and SIMULATION. |

### After the test build v0.1.2-pre.9 (2026-12-22): your guns turned down

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 41 | Step B's sounds as played in v0.1.2-pre.9: the 17 new guns, every fit, and your guns' levels in both modes (39 and 40) | Approved: "I am quite happy with the sounds so far". No change asked for to any gun, plane or gunner. | Step B. |
| 42 | The Fw 190s' inner (wing-root) guns, which differ in SIMULATION between the A-3/A-8 (the cowl mix) and the F-8/D-9 (the wing mix) | The same on every version. The cowl mix, by their synchronising: they fire through the propeller, and it's how the A-8 sounded in the approved build. | The calibre's weight; step C. |
| 43 | In a joined game your engine's revs pause while snapshots are late | Fix it with step C. | Multiplayer; step C. |
| 44 | How loud others' guns are, as a share of yours (step C, v0.1.2-pre.10) | "B for both arcade and simulation": of four mixes in each mode (a share of 0.5, 1, 1.4 or 2), the second, 1. The same guns right beside you are as loud as your own, before the distance and the canopy. (Since decided 52, as loud as ARCADE's own guns in both modes: 4 dB lower than this in SIMULATION.) | ARCADE and SIMULATION; step C. |
| 45 | A click on the guns, clearest on the Molins (v0.1.2-pre.10) | "There's a click noise on the guns that can be removed". Of four versions (as now; without the mechanism; with a softer start to each shot; both), "D sounds the best": both. | The report; The mechanism's cycle; The shot tables. |
| 46 | The far merge: past 1,500 u a plane's barrels became one steady beat (step C, v0.1.2-pre.11) | "Turn off blending". Far guns keep their churn. | Distance, Doppler and pan. |

### After step D's first build (2026-12-23): the sound of hits

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 47 | How the hits sound (step D's first WAVs) | "The sounds feel a little too cartoonish". Of four versions (A as built; B dry and real; C, B with more thump, cannon hits led by the explosion; D, B dulled), "Yeah, B". Its armour is a short tack with a trace of ring, in place of decided 4's ping. | What a hit sounds like. |
| 48 | How loud hits on you are, as a share of your guns' loudness | "C" of four mixes in each mode (0.5, 1, 1.4, 2): 1.4, in both. A rifle hit's loudest moment is then about 6 dB over your engine in ARCADE and 3 in SIMULATION. | Levels. |
| 49 | How loud your hits on others are | "C" of four (0.35, 0.7, 1, 1.4): 1, in both modes, 3 dB under hits on you (decided 6). Replaced by 51. | Levels. |
| 50 | The guns and hits in flight (v0.1.2-pre.12 to pre.15) | "I like the sounds", then "go ahead and merge": others' guns, the hits, and others' hits on others at 0.7 stay as built. (Since then 51 lowered others' hits, and 52 others' guns in SIMULATION.) | Levels. |

### After the balance (2026-12-23 to 2026-12-25): what's outside turned down (#463)

| # | Question | The owner's answer | In this spec |
|---|---|---|---|
| 51 | How loud hits on other planes are, once the engines were balanced (#455) | "When in arcade mode, hits on other planes should be fairly quiet even up close from all the engine noise, but should be even more quiet in simulation mode". Three strengths were made (yours 0.5, 0.25 or 0.125, others' 3 dB under). The test build v0.1.2-pre.22 played the second, 0.25 and 0.18, both by distance; the owner then said "Merge for v0.1.2", without naming a strength, so it stands as played. Replaces 49 and decided 6's set level, and lowers 50's 0.7. | Levels. |
| 52 | Whether that holds for other sounds too | "That should be standard for all sound rules pretty much": everything outside your plane, but for the engine and gliding wind of a plane you watch, plays at ARCADE's level in both modes, fades with distance, then goes through your canopy. Your own guns keep 39's and 40's levels. | Levels; design/sound.md, The standard for every sound. |

## Still unconfirmed

- **Muzzle energy as the blast's measure,** and the .303's 1,600 Hz report centre. Both are
  starting points, set by ear.
- **The mechanism events' phases and levels;** the receiver ring's weight rule.
- **The British .303 Browning's open bolt** (widely given, not read in this pass).
- **The M61A2's projectile and velocity,** and its motor's whine (not modelled in step B: its
  spec has a feed chatter event, est., and no jitter).
- **The step B guns' weights marked *nc*** (the Vickers .303's, Lewis's, .30 Browning's, AN/M2
  20 mm's, Madsen's and 6-pounder's), and the Vickers S's long recoil.
- **The projectiles' lengths** used in the crack. The HE charges of the 20 mm (game average),
  23 mm, MK 101 and 37 mm.
- **The panels' damping.** Real skin's loss factor is about 0.02-0.05 (general figures), so its high
  modes die first. The hits' modes all last about as long as each other (metal's about 26 ms to 1/e),
  as in the version the owner picked: by the real figures a rifle hit would last half as long and
  ring on fewer notes.
- **The panels' size** and the wood surface's resonances. No clean close recording of a bullet through aircraft skin or doped fabric was found.
- **Every *nc* cell in the construction table.** In particular:
  - the Ar 65E, B-6A and Do 23G (no source read);
  - the P-12E's tail;
  - the Gladiator's fuselage;
  - the Typhoon's and Tempest's wings;
  - the Ki-27b and Ki-45 (no source read gives their covering), and the A2N3's and Ki-10's tails.
- **The Vickers S's action,** and whether the P-51B fit's cannon were US-built.
- **All levels and lengths marked "start".**

## Sources

- **S1** [Wikipedia: M1919 Browning machine gun](https://en.wikipedia.org/wiki/M1919_Browning_machine_gun): the M1919's short recoil and closed bolt; the AN/M2 .30's 1,200-1,500 a minute; 2,800 ft/s.
- **S2** [Wikipedia: M2 Browning](https://en.wikipedia.org/wiki/M2_Browning): the AN/M2's 750-850 a minute; short recoil; 2,910 ft/s with M33 ball.
- **S3** [Wikipedia: MG 17 machine gun](https://en.wikipedia.org/wiki/MG_17_machine_gun): 1,200 a minute; recoil, closed bolt; 885-905 m/s with light bullets; 10.2 kg.
- **S4** [Wikipedia: MG 151 cannon](https://en.wikipedia.org/wiki/MG_151_cannon): the MG 151/20's 600-750 a minute; short recoil, open bolt; 705-805 m/s by shell.
- **S5** [Wikipedia: Hispano-Suiza HS.404](https://en.wikipedia.org/wiki/Hispano-Suiza_HS.404): the Mk V's 700-750 a minute and 840 m/s; the US M1's 650-700 and 870 m/s; gas-unlocked delayed blowback, closed bolt; the US guns' unreliability.
- **S6** [Wikipedia: MG 131 machine gun](https://en.wikipedia.org/wiki/MG_131_machine_gun): 900 a minute (930 HE); 710-770 m/s; short recoil, open bolt; electric priming.
- **S7** [Wikipedia: MG FF cannon](https://en.wikipedia.org/wiki/MG_FF_cannon): 520-540 a minute; API blowback; 585-718 m/s by shell and variant.
- **S8** [Wikipedia: Vickers machine gun](https://en.wikipedia.org/wiki/Vickers_machine_gun): recoil with a gas boost, toggle lock, closed bolt; 744 m/s with Mk VII ball; the ground gun's 450-600 a minute.
- **S9** [Wikipedia: Lewis gun](https://en.wikipedia.org/wiki/Lewis_gun): gas, rotating open bolt; 744 m/s; 47 and 97-round pans; the 1918 aircraft gun's "about 800 rounds per minute".
- **S10** [Wikipedia: Vickers K machine gun](https://en.wikipedia.org/wiki/Vickers_K_machine_gun): 950-1,200 a minute; 760 m/s; gas, open bolt; the 100-round pan (96-97 loaded).
- **S11** [Wikipedia: MG 15 machine gun](https://en.wikipedia.org/wiki/MG_15_machine_gun): 1,000-1,050 a minute; 755 m/s; recoil, open bolt; the 75-round saddle drum.
- **S12** [Wikipedia: MG 81 machine gun](https://en.wikipedia.org/wiki/MG_81_machine_gun): 1,400-1,600 a minute; the MG 81Z's 2,800-3,200; 705 m/s with sS ball; recoil, gas-assisted, open bolt.
- **S13** [Wikipedia: M61 Vulcan](https://en.wikipedia.org/wiki/M61_Vulcan): the M61A2 on the F-22; switchable 4,000 or 6,000 a minute (up to 6,600); 1,050 m/s with PGU-28/B (the M61's general figure).
- **S14** [E. Gustin and A. Williams, The WWII Fighter Gun Debate: the guns' parameters](https://www.oocities.org/CapeCanaveral/Hangar/8217/fgun/fgun-pe.html): rate, muzzle velocity, projectile and gun weight for each gun:

  | Gun | Rate | Velocity | Projectile | Gun weight |
  |---|---|---|---|---|
  | Browning .303 | 1,150 | 750 m/s | 10.6 g | 10 kg |
  | MG 17 | 1,200 | 775 m/s | 10.8 g | 12.6 kg |
  | MG 81 | 1,600 | 745 m/s | | 6.3 kg |
  | .30 M2 | 1,200 | 870 m/s | 10.5 g | |
  | .50 M2 | 750-850 | 880 m/s | 43.3 g | 29 kg |
  | MG 131 | 900 | 730 m/s | 36.2 g | 17 kg |
  | MG FF/M | 530 | 640 m/s | 104 g | |
  | MG 151/20 | 700-750 | 725 m/s | 105 g | 42 kg |
  | Hispano Mk II | 600 | 880 m/s | 130 g | 50 kg |
  | Hispano Mk V | 750 | 840 m/s | | 42 kg |
  | MK 108 | 600-650 | 505 m/s | 330 g | 60 kg |
  | MK 101 | 230 | 920 m/s | | 180 kg |
  | BK 3,7 | 160 | 810 m/s | 660 g | 295 kg |
- **S15** [Wikipedia: Vickers 40 mm Class S gun](https://en.wikipedia.org/wiki/Vickers_40_mm_Class_S_gun), via `design/planes/hurricane2c.md` [B]: 100 a minute; the 3 lb shot at 1,870 ft/s; 15 rounds.
- **S16** [Wikipedia: Ordnance QF 6-pounder](https://en.wikipedia.org/wiki/Ordnance_QF_6-pounder), via `design/calibres.md` [12]: the Tsetse's gun, about 55 a minute; 2.86 kg AP at 892 m/s; solid shot.
- **S17** [Wikipedia: Hawker Hurricane](https://en.wikipedia.org/wiki/Hawker_Hurricane): the Warren-truss fuselage with wooden formers "covered with doped linen", metal panels "between the cockpit and the engine cowling"; the early fabric wing and the all-metal stressed-skin wing (April or late 1939); "the majority of the flight control surfaces ... had fabric coverings".
- **S18** [Wikipedia: Vought F4U Corsair](https://en.wikipedia.org/wiki/Vought_F4U_Corsair): fabric on the outer wings aft of the main spar, and on the ailerons and rudder; plywood elevators; spot-welded aluminium fuselage panels; 150 lb of armour plate.
- **S19** [Wikipedia: Heinkel He 51](https://en.wikipedia.org/wiki/Heinkel_He_51): "all-metal construction and fabric covering".
- **S20** [Wikipedia: Boeing P-12](https://en.wikipedia.org/wiki/Boeing_P-12): the P-12E's semi-monocoque metal fuselage; its sister F4B-3's wings "constructed primarily of wood and covered in fabric".
- **S21** [Wikipedia: Boeing P-26 Peashooter](https://en.wikipedia.org/wiki/Boeing_P-26_Peashooter): "the first American production all-metal fighter aircraft".
- **S22** [Wikipedia: Gloster Gladiator](https://en.wikipedia.org/wiki/Gloster_Gladiator): Dahl's "taut canvas wings", not "stressed steel like a Hurricane or a Spit".
- **S23** [Wikipedia: Handley Page Heyford](https://en.wikipedia.org/wiki/Handley_Page_Heyford): fabric-covered wings on a twin-bay metal frame; an aluminium monocoque forward fuselage and "a fabric-covered frame to the rear".
- **S24** [Wikipedia: Keystone B-6](https://en.wikipedia.org/wiki/Keystone_B-6): the B-6A's 3 × .30 Brownings; the B-4A, "the last canvas-and-wood biplane bombers".
- **S25** [Wikipedia: Martin B-10](https://en.wikipedia.org/wiki/Martin_B-10): an "all-metal monoplane airframe"; 3 × .30 Brownings.
- **S26** [Wikipedia: Hawker Typhoon](https://en.wikipedia.org/wiki/Hawker_Typhoon): the forward fuselage of "bolted and welded duralumin or steel tubes covered with skin panels"; the rear "a flush-riveted, semi-monocoque structure".
- **S27** G. B. Whitham, "The flow pattern of a supersonic projectile", *Communications on Pure and Applied Mathematics* 5 (1952), 301-348: the N-wave's duration and peak pressure. This is the standard formula; the paper wasn't re-read for this spec.
- **S28** Hopkinson-Cranz (cube-root) blast scaling: a blast's length and time scale with the cube root of its energy. This is the standard law, applied here by proxy.
- **S29** [The Sound of a Laser Blaster: Acoustic Dispersion in Metal Springs Analyzed with Mobile Devices and Open-Source PC Audio Software](https://aipp.silverchair.com/aapt/pte/article/60/1/28/2848254/), *The Physics Teacher* 60 (2022), 28: a struck metal spring's signal changes from high to low pitch very quickly, "tiuu", the laser blaster's sound. The chirp's shape, not its samples: the model synthesizes its own.
- **S30** [Wookieepedia: T-65B X-wing starfighter](https://starwars.fandom.com/wiki/T-65B_X-wing_starfighter): the four Taim & Bak KX9 lasers could fire singly, in alternating pairs, or all at once. The game's four L-7s fire as a quad burst.
- **The game's own documents:**
  - `design/planes.md`: gun tables, rates and their sources [40], [41], [49], [54], and Flak;
  - `design/calibres.md`: the 23, 30, 37 and 57 mm, sources [1]-[17];
  - `design/planes/*.md`: each plane's guns and construction notes;
  - `design/armour.md`: zones, factory armour, field plates;
  - `core/fit_data.cpp`: the generated gun and armour fits;
  - `core/weapons.cpp`, `core/gunners.cpp`, `core/net_sync.cpp`, `core/net_play.cpp`,
    `core/mixer.cpp`: how rounds, hits, snapshots and voices work today.

## Japan's guns

> **Status: asked for by the contributor, 2026-12-22; the owner's and the contributor's ears
> pending.** Nothing here is the owner's decision. The Japanese fighters
> (`design/japan.md`) carry them, stock and fitted. Nothing above changes: every earlier gun keeps its
> figures, its spec and, sample for sample, its sheet WAVs.

### The six new types

The six join the other 22 real guns, 28 real gun types in all (29 with the XF-77 Starling's L-7
laser, A laser's bolt). *Game* is the rate `design/japan.md` gives one gun. The rates
marked est. are the ones through the propeller.

| Id | Gun | Calibre | Game rate | Velocity | Projectile | Weight | Action | Sources |
|---|---|---|---|---|---|---|---|---|
| `type89` | 7.7 mm Type 89 fixed (Army) | Rifle | 850 synchronised | 810 m/s | 10.5 g | 12.7 kg | recoil, closed bolt | S14 J1 |
| `ho103` | 12.7 mm Ho-103 (Army) | Heavy | 900 wing; 675 synchronised (est.) | 765 m/s | 34.2 g | 23 kg | short recoil, closed bolt | S14 J4 |
| `type3-13` | 13.2 mm Type 3 (Navy) | Heavy | 800 wing; 600 synchronised (est.) | 795 m/s | 49.5 g | 28 kg | short recoil, closed bolt | S14 J5 |
| `type99-2` | 20 mm Type 99 Mark 2 (Navy) | Cannon20 | 480 drum; 500 belt | 750 m/s | 128 g | 37 kg | API blowback | S14 J7 |
| `ho5` | 20 mm Ho-5 (Army) | Cannon20 | 750 wing; 560 synchronised (est.) | 715 m/s | 96 g | 37 kg | short recoil, closed bolt | S14 J9 J10 |
| `ho3` | 20 mm Ho-3 (Army) | Cannon20 | 400 | 805 m/s | 144 g | 45 kg | gas, open bolt | S14 J11 J12 |

What the model makes of them (the sheet, thump-led; the ring isn't heard since decided 45, which takes
the click off these guns too):

| Gun | E (kJ) | Report centre (Hz) | Ring (Hz) | Knock (Hz) | Meant to sound like |
|---|---|---|---|---|---|
| `type89` | 3.4 | 1,535 | 2,216 | 117 | the Vickers .303's steady rattle, a touch heavier |
| `ho103` | 10.0 | 1,071 | 1,818 | 88 | the .50's chug at a quicker beat, lighter and higher |
| `type3-13` | 15.6 | 924 | 1,703 | 80 | nearly the .50 Browning: a pounding chug |
| `type99-2` | 36.0 | 699 | 1,552 | 64 | the MG FF's slow thud, half as much again behind each shell |
| `ho5` | 24.5 | 795 | 1,552 | 69 | a fast, hard hammering, nearer a heavy machine gun than a Hispano |
| `ho3` | 46.7 | 641 | 1,454 | 61 | a big, deep, unhurried boom |

### The guns that share a type here

A Japanese gun uses a type already here when it's a copy of that gun, with its energy and impulse
within about a tenth, at the same game rate.

| Gun | Type | Why |
|---|---|---|
| 7.7 mm Type 97 (Navy), and the Navy's earlier Vickers | `vickers-303` | the same Vickers firing the same .303: 3.0-3.2 kJ against 3.1 (S14 J2) |
| 7.92 mm Type 98 flexible | `mg15` | the MG 15 built under licence: 3.0-3.2 kJ against 3.1, 1,000 a minute (S14 J3) |
| 20 mm Type 99 Mark 1 | `mg-ff` | the same Oerlikon FF: 128 g at 600 m/s is 23.0 kJ against 24.1, 520 a minute (J7 J8 J13) |
| 13 mm Type 2 flexible | `mg131` | a copy of the MG 131, with the same figures in S14 (J6). No fighter in the line needs it |

The Type 89 isn't shared: its longer round gives a tenth more energy than the .303.

### Who carries which

(S) is through the propeller.

| Plane | Guns as built | Gun upgrades |
|---|---|---|
| A2N | 2 × `vickers-303` 850 (S) | + 2 wing `vickers-303` 850 |
| Ki-10 | 2 × `type89` 850 (S) | + 2 wing `type89` 850 |
| A5M4 | 2 × `vickers-303` 850 (S) | + 2 wing `vickers-303` 850; or + 2 wing `mg-ff` 520 |
| Ki-27b | 2 × `type89` 850 (S) | one becomes `ho103` 675 (S) |
| A6M2 | 2 wing `mg-ff` 520, 2 × `vickers-303` 850 (S) | the same guns, bigger drums |
| Ki-43 | `ho103` 675 (S), `type89` 850 (S) | 2 × `ho103` 675 (S); then 2 × `ho5` 560 (S) |
| Ki-45 | 2 × `ho103` 900, `ho3` 400, `mg15` 1,000 dorsal | the nose pair becomes `ho5` 750 |
| Ki-44 | 2 wing `ho103` 900, 2 × `type89` 850 (S) | the nose pair becomes `ho103` 675 (S) |
| Ki-61 | 2 wing `ho103` 900, 2 × `ho103` 675 (S) | the wing pair becomes `mg151-20` 700 |
| A6M5 | 2 wing `type99-2` 480, 2 × `vickers-303` 850 (S) | `type99-2` at 500; then one nose gun becomes `type3-13` 600 (S); then + 2 wing `type3-13` 800, no 7.7 mm |
| Ki-84 | 2 wing `ho5` 750, 2 × `ho103` 675 (S) | the nose pair becomes `ho5` 560 (S) |
| N1K2-J | 4 wing `type99-2` 500 | + 2 nose `type3-13` 600 (S) |

- **Their second rates** are held to their beat by their own test (`tests/test_gun_model.cpp`).
- **Memory and load:** 36 types and rates in place of 30, 8.4 MB in place of 7.1, built in 56-59 ms
  in place of 51 on the machine that measured both. The planes' second
  rates since make it 40; not measured again.
- **Their construction,** which the hits need, is in Construction by part (step D).

### Still unconfirmed about them

- **The synchronised rates** (675, 600 and 560) are three quarters of the free ones (est.). J4 has
  400 for the Ho-103, disputed there, and J9 has 500 for the Ho-5.
- **The Type 3's figures** are so near the .50 Browning's that the two may not be told apart by ear.
  Its weight is 28 kg (J5) or 31 (S14), its bullet 49.5 g (S14) or 52 (J5).
- **The Ho-3's weight:** 45 kg (S14) or 33 (J11, J12). The lighter would ring at about 1,610 Hz, not
  1,454. Its action is gas in J11 and J12; English Wikipedia says short recoil.
- **The Type 99 Mark 1's velocity:** 525 m/s in S14, near 600 everywhere else.
- **No recording was measured** for any of them.

### Sources for them

J1-J22 are this section's own (J14-J22 are Construction by part's). Wikipedia pages were read on 2026-12-22.

- **J1** Wikipedia: [Type 89 machine gun](https://en.wikipedia.org/wiki/Type_89_machine_gun) and [八九式固定機関銃](https://ja.wikipedia.org/wiki/八九式固定機関銃): a Vickers Class E built under licence for the 7.7 x 58 mm round; 820 m/s; 12.7 kg; 700-900 a minute.
- **J2** Wikipedia: [九七式七粍七固定機銃](https://ja.wikipedia.org/wiki/九七式七粍七固定機銃): the Navy's Vickers, firing the .303 round; 745 m/s; 900 a minute, 600-700 synchronised.
- **J3** Wikipedia: [Type 98/Type 1 machine gun](https://en.wikipedia.org/wiki/Type_98/Type_1_machine_gun): the MG 15 built under licence; 7.2 kg; about 750 m/s; 1,000 a minute.
- **J4** Wikipedia: [Ho-103 machine gun](https://en.wikipedia.org/wiki/Ho-103_machine_gun): from the Browning; recoil; 23 kg; 780 m/s; 900 a minute.
- **J5** Wikipedia: [三式十三粍固定機銃](https://ja.wikipedia.org/wiki/三式十三粍固定機銃): from the Browning, for the 13.2 mm Hotchkiss round; the Navy's 1944 figures of 800 a minute, 800 m/s, 28 kg and 52 g; 600-700 synchronised.
- **J6** Wikipedia: [二式十三粍旋回機銃](https://ja.wikipedia.org/wiki/二式十三粍旋回機銃): the MG 131 copied as a flexible gun; 750 m/s; 900 a minute.
- **J7** Wikipedia: [九九式二〇ミリ機銃](https://ja.wikipedia.org/wiki/九九式二〇ミリ機銃): the Oerlikon FF and FFL built under licence; API blowback; Mark 1 600 m/s, 520 a minute; Mark 2 750 m/s, 480 from the drum (37 kg), 500 from the belt (38 kg).
- **J8** US Catalog of Enemy Ordnance Materiel (1945), archived: [Model 99 Mark 1](https://web.archive.org/web/2011/http://www.lonesentry.com/ordnance/20-mm-aircraft-automatic-cannon-model-99-mk-1-flexible.html) (1,930 ft/s, 510 a minute) and [Type 99 Mark II](https://web.archive.org/web/20100526090655/http://www.lonesentry.com/ordnance/20-mm-aircraft-cannon-type-99-mk-ii.html) (400-500 a minute, est.).
- **J9** Wikipedia: [Ho-5 cannon](https://en.wikipedia.org/wiki/Ho-5_cannon): short recoil; 37 kg; 735-750 m/s; 750 a minute, 500 synchronised.
- **J10** The same US catalogue, archived: [Ho 5, Browning principle](https://web.archive.org/web/20110525112801/http://www.lonesentry.com/ordnance/20-mm-aircraft-cannon-ho-5-browning-principle.html): grown from the Army's 12.7 mm copy of the .50; recoil; 2,304-2,430 ft/s.
- **J11** Wikipedia: [ホ3 (機関砲)](https://ja.wikipedia.org/wiki/ホ3_(機関砲)): gas; 400 a minute; 800 m/s; 32.6 kg.
- **J12** The same US catalogue, archived: [Modified Model 97](https://web.archive.org/web/20100526090655/http://www.lonesentry.com/ordnance/20-mm-aircraft-machine-gun-mod-type-97.html): gas, the sear holding the piston back; 74 lb; 300 a minute (est.).
- **J13** [A. Williams and E. Gustin, WWII fighter gun effectiveness](https://web.archive.org/web/2015/http://www.quarryhs.co.uk/WW2guneffect.htm), archived: the 20 x 72RB round's 128 g at 600 m/s.
- **J14** [All-Aero: Nakajima NY / A2N / Type 90](https://all-aero.com/2025/02/22/nakajima-ny-a2n-type-90): "a fabric-covered metal fuselage and a similarly skinned wing of mixed construction". Read 2026-12-22, as J15-J22 were.
- **J15** [All-Aero: Kawasaki Ki-10](https://all-aero.com/2025/01/27/kawasaki-ki-10-type-95): "alloy sheet and fabric-covered", with "a flush riveted light alloy skin over the forward fuselage".
- **J16** [Airpages: Ki-10](https://airpages.ru/eng/jp/ki10.shtml): wings of "fabric-covered metal"; the fuselage "a welded frame with a mixed metal-cloth covering".
- **J17** [Wikipedia: Mitsubishi A6M Zero](https://en.wikipedia.org/wiki/Mitsubishi_A6M_Zero): "Most of the aircraft was built of a new top-secret aluminium alloy".
- **J18** [Wikipedia: Nakajima Ki-43](https://en.wikipedia.org/wiki/Nakajima_Ki-43_Hayabusa): the army's first "all-metal" fighter with an enclosed cockpit and retracting undercarriage.
- **J19** [Wikipedia: Nakajima Ki-44](https://en.wikipedia.org/wiki/Nakajima_Ki-44): "metal-skinned except for the control surfaces, which were fabric covered".
- **J20** [Wikipedia: Kawasaki Ki-61](https://en.wikipedia.org/wiki/Kawasaki_Ki-61): "The all-metal, semi-monocoque fuselage"; three-spar wings; "fabric-covered ailerons, elevators and rudders".
- **J21** [Wikipedia: Nakajima Ki-84](https://en.wikipedia.org/wiki/Nakajima_Ki-84): "of all-metal construction, except for the fabric-covered control surfaces".
- **J22** [Smithsonian: Kawanishi N1K2-Ja](https://airandspace.si.edu/collection-objects/kawanishi-n1k2-ja-shiden-violet-lightning-kai-modified-george/nasm_A19830237000): "All-metal monocoque construction".
