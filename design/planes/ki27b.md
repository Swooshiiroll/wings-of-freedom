# Nakajima Ki-27b (`ki27b`): Army Type 97 fighter, Otsu ("Nate")

Researched 2026-12-22 by the `wof-plane` research dispatch. There is **no GitHub issue for it yet**.
**Proposed as step 4 of a Japanese line,** beside the P-40B, Bf 109E-3 and Hurricane I.

**Approved by the contributor's reviewer, 2026-12-22; the owner's confirmation pending.** That
covers the variant, the reference drawing, the paint and the stats below, as `design/japan.md`
settles them. **The upgrades** are built, from `design/ladders/ki27b.md`, approved the same way.
**(est.)** marks an estimate.

**Built so far** (2026-12-22): the model, the stats and the insignia. In the hangar, and flown by
the enemy, since Japan was switched on (`design/japan.md`, In the game).

## The variant

- **The type:** a single-seat low-wing monoplane with a nine-cylinder radial, fixed gear in spats and
  a closed canopy [A][C]. First flown 15 October 1936, adopted in December 1937 [B][C].
- **The one built: the Ki-27b (Ki-27 Otsu), year 1939,** when it went into production [C];
  it was in service from March 1939 [G]. 1,492 were built [A].

| | Behind the sliding hood | Under the wing | Built |
|---|---|---|---|
| Ki-27a (Ko) | a metal fairing | nothing | the first ones, from December 1937 |
| **Ki-27b (Otsu)** | **glass to its point, for an all-round view** | racks for four 25 kg bombs or two drop tanks | from 1939 |

Why the Ki-27b:

- It's the version of the Nomonhan fighting (May to September 1939), the type's best-known campaign.
- It's the best documented: both cutaways are of it, and so is the one survivor, at Tachiarai [B].
- The canopy is what sets it apart from the rest of step 4.
- The measured figures apply to it. The captured one the Soviets tested was a **Ki-27a**, by its
  photos (a metal fairing with small windows behind the pilot's head), but the Ki-27b kept the same
  engine, wing and guns [C].

## Specs and sources

| Figure | Value | Sources | Notes |
|---|---|---|---|
| Span | 11.31 m (37 ft 1¼ in) | [A][B][C][J] | 11.35 m measured [D] |
| Length | 7.53 m (24 ft 8½ in) | [A][B][C][D] | |
| Height | 3.25 m (10 ft 8 in), or 3.28 m | [A]; [B] | 3.335 m measured [D] |
| Wing area | 18.56 m² (199.8 sq ft) | [A][B] | 18.61 m² measured [D] |
| Weights | empty 1,110 kg, maximum 1,790 kg | [A] | normal 1,496 to 1,547 kg [I]; flown at 1,598 kg in the Soviet trial, 1,174 empty [D] |
| Engine | Nakajima Ha-1b (Ha-1 Otsu, a Kotobuki), nine-cylinder radial: 710 hp for take-off, 780 hp at 2,900 m | [A] | 800 hp at 3,500 m [B]; rated 650 hp in the Soviet trial [D] |
| Propeller | two-blade metal, about 2.9 m | photos; [A][G] | set on the ground [G], or variable pitch [A]. The Soviet report says it should have had three blades [D], but the photos of ones in Japanese service show two |
| **Top speed** | **470 km/h (292 mph) at 3,500 m** | [A][B][C][J][L] | below |
| Climb | **5,000 m in 5 min 22 s** (a mean 3,057 ft/min) | [A][B] | 920 m/min (3,018 ft/min) measured [D]; 15.3 to 15.5 m/s [I][K]. No initial rate published for the service aircraft |
| Ceiling | **10,040 m (32,940 ft) measured**, or 12,250 m (40,190 ft) | [D]; [I][J][N] | about 10,000 m [H] |
| Stall / landing speed | **none found** | | estimated below |
| **Turn time** | **12 s a full circle, measured** | [D][E] | below |
| Range | 627 km (390 miles) at 350 km/h | [A][C] | 332 litres [B]; about 1,000 to 1,100 km with two drop tanks [D][G][I]; 1,710 km ferry [A] |
| Guns | 2 × 7.7 mm Type 89, synchronised | [A][B][D] | |
| Rounds | 500 a gun | [A][B] | 1,000 to 1,100 in all [D] |
| Rate of fire | 900 rounds/min | [K] | the gun's own rate |
| Bombs | 4 × 25 kg (55 lb) under the wing | [A][C][J] | instead of the drop tanks |
| Flaps | small split flaps to 45°, wound by hand (21 turns) | [D] | "not very effective" |
| Protection | none: no armour, tanks unsealed | [A][G] | |

**The top speed: two sets of figures.**

| | At its best height | At sea level | What it is |
|---|---|---|---|
| Japanese | 470 km/h at 3,500 m [A]; 460 [M] | | the service aircraft |
| Japanese Army trial, 1937 | 468 km/h at 4,000 m [F] | | the second prototype |
| **Soviet trial, 1939-40** | **444 km/h (276 mph)** [D] | 395 km/h (245 mph) [D] | a captured Ki-27a, worn and repaired, with a lighter I-16 propeller and the ring oil cooler taken out |

No American (TAIC) figure was found. The Japanese figure is the one used: it is the service aircraft on
its own propeller, and the Army's trial agrees with it to 2 km/h.

**The turn: two trials, two kinds of turn.**

| Trial | Ki-27 | The others |
|---|---|---|
| **Soviet (NII VVS), November 1939 to June 1940, 38 flights** [D][E] | **12 s left or right, 11 s at times; three circles in 37 s; best at 200 km/h** | I-16, in the same report: 16 to 17 s |
| Japanese Army, 1937 [F][G] | 8.1 s, radius 86.3 m | Ki-28 9.5 s, Ki-33 9.8 s |

- **12 s is a sustained turn.** 200 km/h and 12 s is about 3.1 g on a 106 m radius, at a lift
  coefficient near 1.4. Three circles in 37 s says it could hold it.
- **8.1 s isn't.** With its radius it comes to 241 km/h and about 5.4 g, which that engine can't hold:
  the tightest moment of a turn. The game's `turn_s` is the sustained one.
- **It could be beaten.** The same page has Soviet I-153s getting on its tail within two circles [D].
- **A check:** a rough sustained-turn sum (the A2N3's kind, not its exact numbers) gives 10.7 s here,
  13.9 for the P-36A, 15.3 for the Hurricane I and 17.2 for the Bf 109E-3. The game has 16, 17 and 21,
  or 1.1 to 1.2 times the sum, and the same step on 10.7 is 12 to 13 s. The P-40B doesn't follow it:
  18.3 by the sum, 18 in the game.

## Game values (built; the owner's confirmation pending)

In `core/planes.cpp`, at the scale in `design/planes.md` (speed 0.641 u/s per mph, turn × 4.44, climb
0.00636 u/s per ft/min, tank 266.67 s per hour). The second column is empty: it's a new plane.

| Field | Before | Researched | Built | Game value from the scale |
|---|---|---|---|---|
| id, name | | | `ki27b`, "Nakajima Ki-27b" | |
| nation, role, year | | in production from 1939 [C][G] | Japan, Fighter, **1939** | |
| `top_mph` | | 292 [A][B][C]; 276 measured, captured [D] | **292** | 187 u/s |
| `climb_fpm` | | mean 3,057 [A][B]; 3,018 measured [D] | **3,300 (est.)** | 21.0 u/s |
| `stall_mph` | | none found | **65 (est.)**, flaps down | 41.7 u/s |
| `turn_s` | | 12 measured [D][E] | **12** | 133°/s |
| `endurance_h` | | 627 km at 350 km/h [A][C] | **1.8 (est.)** | 480 s tank |
| `pitch_rate_deg_s` | | | 60 (fighter) | |
| `engines` | | 1 | 1 | |
| guns | | 2 × 7.7 mm, 500 rounds each [A][B] | 2 × Rifle, **850** rpm, **500** rounds, side **-0.95** and **+0.95** (est.), Fixed, 1 barrel | 28 rounds a second |
| `bomb_lb`, `bombs` | | 4 × 25 kg racks [A][C] | **0, 0**, the bombs as the upgrade | |
| HP | | | engine 40, each wing 36, fuselage 54, tail 27: 90% of a fighter's (`design/japan.md`, Health; the owner agreed to less, 2026-12-22, the figure is the contributor's reviewer's) | |
| `model` | | | `ModelId::Ki27` | |
| `cruise_mph`, `raid_top_ft` | | | 0, 0 (bombers only) | |
| `size` | | span 11.31 m | **1.0** (28.54 u across, the P-36A's 28.7) | |
| `ceiling_ft` | | 32,940 measured [D]; 40,190 [I][J][N] | **32,900** | 658 u |

- **Climb (est.):** only times and means are known for the service aircraft. In the 1937 trial the
  prototype took 1 min 3 s over its first 1,000 m (3,125 ft/min) and 5 min 38 s to 5,000 m [F], and
  its best stretch was about 3,450 ft/min. The P-36A's initial rate is 1.09 times its mean; the same
  ratio on 3,057 gives 3,325. **3,050,** the published mean, is the floor.
- **Stall (est.):** no source. With its flaps counted, as every plane that had them from the factory
  (`aircraft_tree.md`): 1,598 kg on 18.56 m² at a maximum lift coefficient of 1.65 gives 104 km/h
  (65 mph). Clean, at 1.4, it's 70 mph. The trial's glide at 130 to 140 km/h with flaps [D], over the
  usual 1.3, gives 62 to 67.
- **The glide:** the stall is 22% of the top speed, as on the other step-4 planes, so it is far from
  the third that broke the A2N3's glide.
- **Endurance (est.):** range over cruising speed, 627 / 350 = 1.8 h, without drop tanks.
- **Rate of fire:** 850, as the A2N3's and the Fury I's synchronised guns.
- **The guns' place (est.):** both cutaways put them **low on each side of the engine**, firing
  between the cylinders and out through the cowling's opening [B]. One page says above the engine [H];
  the cutaways are clear. ±0.95 u is read off a perspective drawing, good to about 0.15 u.
- **Ceiling:** the measured figure. The Soviet report has fuel and oil feeding only to 8,500 m [D],
  which speaks against 12,250.

### Beside the other step-4 planes

| | Year | Top speed | Climb | Stall | Full circle | Endurance | Guns | Bombs | Ceiling |
|---|---|---|---|---|---|---|---|---|---|
| **Ki-27b** | 1939 | 292 mph | 3,300 ft/min (est.) | 65 mph (est.) | **12 s (measured)** | 1.8 h (est.) | 2 × 7.7 mm, 850 rpm, 500 rounds | none | 32,900 ft |
| P-40B | 1941 | 352 mph | 2,860 ft/min | 73 mph | 18 s (est.) | 2.7 h | 2 × .50, 4 × .30 | none | 32,400 ft |
| Bf 109E-3 | 1939 | 345 mph | 2,840 ft/min | 72 mph (est.) | 21 s (est.) | 1.5 h | 2 × 7.92 mm, 2 × 20 mm | none | 34,100 ft |
| Hurricane I | 1938 | 316 mph | 2,610 ft/min | 70 mph (est.) | 17 s (est.) | 2.8 h | 8 × .303 | none | 33,500 ft |
| P-36A (step 3) | 1938 | 313 mph | 3,400 ft/min | 74 mph (est.) | 16 s (est.) | 2.3 h | 1 × .30, 1 × .50 | none | 32,700 ft |

- **Weak points:** 24 to 60 mph slower than the rest of step 4, by far the least fire (two rifle-calibre
  guns against six, four and eight), and no protection.
- **Strong points:** its turn. 12 s is level with the A2N3 and P-12E and 5 to 9 s better than its
  opponents. It also climbs best of the step and stalls slowest.
- **In play** it's a turn fighter that can't run or chase, and must hold its aim for a long time. On
  speed and guns it is nearer a step 3 plane.

## Colours (built; the owner's confirmation pending)

Plain, as every fighter (#289): no unit colours, no numbers, no white tail band.

| Where | Colour | RGB | Basis |
|---|---|---|---|
| Whole airframe: wings, fuselage, cowling, tail, spats | Army grey-green (*hairyokushoku*, Army colour 1), one colour above and below | {177, 196, 177}, `kJpArmyGreyGreen` | below |
| Hub | bare metal | {182, 186, 192} | photos; the game's `kSilver` |
| Tyres, engine face, exhausts, gun sight, tail skid | dark | `kDark` | photos |
| Canopy | glass | `kGlass` | |

- **That it was grey-green is solid.** Army documents say the type was factory-painted in colour 1 [Q],
  and a study of Nomonhan markings has all its Ki-27s "pale light gray with a faint greenish tint",
  taken for white at a distance [O]. Not bare metal.
- **The shade is disputed.** The review chose **{177, 196, 177} for every Army plane of the line**: a
  published rendering of the Army's colour standard, and clearly not silver on screen
  (`design/japan.md`, Paint and insignia). This spec first proposed {195, 205, 193}, converted from the
  same chip: numerically a little nearer, but close to white and to silver in play. The two measured
  candidates behind it:

| | Munsell | RGB (converted here) | For | Against |
|---|---|---|---|---|
| **The Army's colour standard (the one used)** | 10GY 8/1 to 8/2 [R] | {195, 205, 193}; built as {177, 196, 177} | matches well-kept paint on an Army camera [R], the "almost white" of the witnesses [O], and the photos below | not measured on a Ki-27 |
| The Tachiarai survivor | 2.5GY 6.8/1.3 [Q] | {170, 171, 157} | the only sample from a Ki-27 | it lay in Hakata Bay from 1945 to 1996 [B]; old samples darken and yellow [S] |

- **A rough check on the photos:** beside the white tail band the paint reflects about 0.65 to 0.8
  times as much as the white. The standard's colour fits that; the survivor's is too dark. The shade
  as built is between them. Period film makes this soft.
- **The cowling** was the airframe's colour (the Nomonhan photo). The dark or red ones were unit or
  leader's marks. No black panel ahead of the windscreen shows in any photo.
- **The propeller** is bare metal in front, dark behind in some photos.
- **The owner's eye is wanted** on the shade, on this model (`design/japan.md`).

### National insignia and hub (#294)

The hinomaru: a plain red disc with **no white border**, in **four places, all on the wing**.

| Where | Size | Basis |
|---|---|---|
| Top of each wing, at x ±11.2, y 4.4 | 0.95 m, 2.4 u | measured on a photo from above (airwar-ki27-19) fitted to the plan; good to about 0.1 m |
| Under each wing, the same place | 0.95 m, 2.4 u (est.) | judged from two ground photos |

- **None on the fuselage in 1939** [O]. The photos agree, and the Army still had none there in the
  opening months of the Pacific war [U]. The discs on some profiles and one photo are later.
- **The white band round the rear fuselage** (the "combat stripe") was ordered for aircraft in combat,
  and many never had it [O]. It marks service in a combat zone, not the nation, so it's left off
  (#289).
- **Yellow bands on the wing's leading edge** are in none of the photos. They're a later recognition
  mark and don't apply to 1939.
- **The red:** the Army's own hinomaru red was a separate chip, 5-2, about {187, 76, 64} [P]. It's
  slightly lighter and more orange than the Navy's 5-1, the game's `kJpRed` {172, 58, 59}. The whole
  nation has one red, `kJpRed` (`design/japan.md`).
- **The hub** is bare metal: the plane has no spinner.

## Upgrades (as first researched)

What was built is in `design/ladders/ki27b.md`, which wins where the two differ. The owner's
confirmation is pending.

R is a real fit of the type or a close variant, F a field mod (`aircraft_tree.md`). The bomb sight, fire
suppression and ammo boxes are the same on every plane.

| Row | Name (as in the hangar) | R/F | Source or reasoning |
|---|---|---|---|
| Guns | **12.7 MM HO-103 FOR ONE 7.7** | R | "Later models" had one of each [A][J]. `Calibre::Heavy` fits. **675 rpm synchronised (est.)**, the whole line's figure (`design/japan.md`, Guns), and 250 rounds (est.). Published: 900 free-firing and 400 synchronised [V], which that page itself disputes |
| Engine | **980 HP HA-25 (KI-43)** | F | No stronger engine was fitted to the type. This is the Ki-43-I's [W]. *Alternative (R):* the lightened Ki-27 Kai of 1940, two built, only 295 mph [A][C] |
| Fuel | **2 x 130 L DROP TANKS** | R | Its own [A][C][D]; about 80% more fuel, against the game's +40-50% |
| Armour | **SEAT ARMOUR PLATE** | F | None fitted to the type |
| Bombs | **4 x 25 KG BOMBS** | R | Its own racks [A][C]: `bomb_lb` 55, `bombs` 4 |
| Flaps | shown as **Factory** | | Split flaps from the start [D], counted in the stall |

The tanks and the bombs used the same racks. The game lets both be fitted, as on the Hurricane I.

## The reference drawing

`../WingsOfFreedom-references/ki27b/` (local, never committed): `reference.txt`, `reference.png`,
`trace-check.png` (the source's lines in red over the drawing), `sources.txt` and `sources/`.

- **Traced from** one three-view on Wikimedia Commons [T], upright and straight on in all three views,
  at exactly 1.3 ft per u, `scale 26`, `half 15` (so `--views-scale 26 --views-half 15`).
- **Size:** span 28.54 u, length 19.00 u from the hub to the rudder, 8.16 u from the wheels to the mast
  top, level. The planned wing blocks come to 18.60 m² against the published 18.56.
- **One thing changed:** the source draws the Ki-27a's plain fairing behind the hood. The drawing makes
  it glass, from the photos and both cutaways.
- **One correction from the review:** the tailplane starts at x 0.10, not 0.30. The tail cone is only
  0.10 u half wide at its end, so the first plan left a slit of up to 0.2 u each side. The source closes
  it.
- **Origin:** x 0 on the centreline, y 0 at the middle of the length, z 0 on the thrust line.

| View | How far to trust it |
|---|---|
| Side | Very good. It is 1.7% short lengthwise at the span's scale, so it was stretched by that much. Level, its height is 3.23 m against the published 3.25 |
| Top | Very good. The source's own wing area comes out within 1% of the published one. The hinomaru are from a photo |
| Front | Very good. The dihedral comes out at the published 7°. The guns and the exhausts' distance from the centreline are (est.): the source doesn't show them |

- **47 blocks** (the P-36A has 28; the fixed gear alone takes 10): an octagonal cowling, a wing in four
  panels a side with rounded tips, and the glass canopy in three pieces. Every coordinate and taper is
  at the top of `reference.txt`.
- **The gear is Part Fuselage,** as the Ju 87D's and He 51B's, so it stays when a wing goes.
- **Left out:** the aerial mast and wire, the pitot, the flare tubes and the propeller's blades.

## The model as built

`ki27b_model()` in `core/models_jp.inc`, from the approved block list.

| | Real | Built |
|---|---|---|
| Span | 11.31 m (37.1 ft) | 28.50 u (37.05 ft): -0.1% |
| Length | 7.53 m (24.7 ft) | 19.00 u (24.70 ft) from the hub to the rudder; the skid reaches 0.15 u further, +0.8% |
| Height, level | 3.25 m (10.66 ft), to the mast top | 8.06 u (10.48 ft) to the fin top, without the mast: -1.7% |

- **47 blocks,** one sprite cell. The outlines agree with the reference in all three views.
- **One change from the approved plan:** the hub's tip is 0.28 u half wide, not 0.14. With the finer tip
  the hub vanished from the sprite at headings 90 and 270; at 0.28 it shows at every heading, pitch and
  bank tried. The source's hub is that wide to about y 9.2 and narrows only at its very tip.
- **The tips and the last wing stations** are a little thicker than the real wing, so they don't vanish
  edge-on.
- **Hit zones** (they follow the blocks): the wings reach 14.25 u a side, from y 0.84 to 6.22; the body
  runs from y -9.65 (the skid) to 9.50, its tail from -1.09 back.
- **`size` 1.0 and the guns at ±0.95 u** fit the model: it is within 1% of the P-36A in span, and the
  guns are inside the cowling's opening.
- **The national insignia:** four plain hinomaru of 2.4 u, on the top and underside of each wing. None on
  the fuselage.
- **The propeller:** two blades (`core/wreck.hpp`). The hub is bare metal.
- **The engine sound:** researched by `wof-sound`, every engine step (`design/sound_engines.md`, Japan's
  engines); the owner hasn't listened yet.

## What the game can't show

- **Weak in a dive.** Captured pilots said they kept steep dives short because the wings vibrated and
  the engine cooled; I-153 pilots saw 700 to 1,000 m at most, and twice reported a wing panel tearing
  off in one [D]. The Soviet report calls the strength "insufficient" [D]. The game has one dive limit
  for every plane, so a Ki-27b in it dives as safely as a P-40B.
- **A gentle stall.** It sank flat down to 80 to 90 km/h, then dropped its nose straight, without
  dropping a wing [D].

## The questions, settled

**Settled by the contributor's reviewer, 2026-12-22** (`design/japan.md`, Ki-27b); the owner's
confirmation is pending on each:

| Question | Settled as |
|---|---|
| The plane | right for step 4, and weak in guns |
| Turn | 12 s, the trial's usual figure |
| Top speed | 292 mph, the service figure, not the captured one's 276 |
| Climb | 3,300 ft/min (est.) |
| Stall | 65 mph (est.), flaps counted |
| Ceiling | 32,900 ft, measured |
| Bombs | the upgrade, none from the start |
| Grey-green | {177, 196, 177}, on every Army plane of the line |
| Red | `kJpRed` for the whole nation |
| White tail band | off |
| Engine upgrade | the Ki-43's Ha-25 (F) |
| The Ho-103 | 675 rpm synchronised, 250 rounds (est.) |
| The guns' place | ±0.95 u (est.) |

**Still open:**

1. **The grey-green, by eye,** on this model: the owner's.
2. **An issue** for the plane.
3. **The engine sound:** done (`design/sound_engines.md`); the owner is still to listen.

## Sources

- [A] [Wikipedia: Nakajima Ki-27](https://en.wikipedia.org/wiki/Nakajima_Ki-27) (its table is
  Francillon's)
- [B] [Wikipedia (Japanese): Type 97 fighter](https://ja.wikipedia.org/wiki/九七式戦闘機)
- [C] [History of War: Nakajima Ki-27](https://www.historyofwar.org/articles/weapons_nakajima_ki-27.html)
- [D] [Airwar: Ki-27](http://www.airwar.ru/enc/fww2/ki27.html) (Russian; quotes the Soviet Air Force
  institute's trial of a captured one; also most of the photos and both cutaways)
- [E] [Cyclowiki: the Ki-27's trials at the NII VVS](https://cyclowiki.org/wiki/Испытания_Nakajima_Ki-27_в_НИИ_ВВС_РККА)
  (Russian, read from an archived copy; the same report)
- [F] [Airwar: Ki-28](http://www.airwar.ru/enc/fww2/ki28.html) (Russian; the Japanese Army's 1937
  comparative trial)
- [G] [Valka: Ki-27](https://www.armedconflicts.com/topic/view/35095)
- [H] [Airpages: Ki-27](https://airpages.ru/eng/jp/ki27.shtml)
- [I] [Wikipedia (Polish): Nakajima Ki-27](https://pl.wikipedia.org/wiki/Nakajima_Ki-27)
- [J] [Wikipedia (German): Nakajima Ki-27](https://de.wikipedia.org/wiki/Nakajima_Ki-27)
- [K] [Wikipedia (Russian): Nakajima Ki-27](https://ru.wikipedia.org/wiki/Nakajima_Ki-27)
- [L] [Dave's Warbirds: Nate](http://www.daveswarbirds.com/Nippon/aircraft/Nate.htm)
- [M] [Airplane museum: Type 97 fighter](https://www.ne.jp/asahi/airplane/museum/cl-pln6/97Fighter.html)
  (Japanese)
- [N] [Aviastar: Ki-27](http://www.aviastar.org/air/japan/nakajima_ki-27.php)
- [O] [Kondratiev, Colors of Khalkin Gol](https://j-aircraft.com/research/George_Mellinger/colorsofkhalkingol.htm)
  (translated by G. Mellinger)
- [P] [Emma's Planes: Japanese colour standards](https://emmasplanes.com/?p=3083) (measured chips of the
  1945 standard, converted to RGB here)
- [Q] [Aviation of Japan: The Colours of the 97-Sen, part 1](http://www.aviationofjapan.com/2008/03/colours-of-97-sen.html)
  (K. Owaki's documents and paint match)
- [R] [Aviation of Japan: Army Hairyokushoku, part 1](http://www.aviationofjapan.com/2008/03/army-hairyokushoku-part-1.html)
- [S] [Aviation of Japan: Mr Color Ki-27 Mix](http://www.aviationofjapan.com/2010/07/paint-matters-mr-color-ki-27-mix.html)
- [T] [Wikimedia Commons: Nakajima Ki-27, three-view by Kaboldy](https://commons.wikimedia.org/wiki/File:Nakajima_Ki-27.svg)
  (CC BY-SA 3.0)
- [U] [J. Lansdale on wartime descriptions of Japanese markings](https://www.j-aircraft.com/research/jimlans1.htm)
- [V] [Wikipedia: Ho-103 machine gun](https://en.wikipedia.org/wiki/Ho-103_machine_gun)
- [W] [Airpages: Ki-43](https://airpages.ru/eng/jp/ki43.shtml)
