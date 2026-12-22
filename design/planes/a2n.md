# Nakajima A2N3 (`a2n`): Navy Type 90 Model 3 carrier fighter

Researched 2026-12-22 by the `wof-plane` research dispatch. There is **no GitHub issue for it yet**.
**Proposed as step 1 of a Japanese line:** the plane a Japanese pilot would start in, as the P-12E,
Ar 65E and Fury I are for the US, Germany and the UK. `Nation::Japan` is in the code but has no
planes.

**Approved by the contributor, 2026-12-22; the owner's confirmation pending.** That covers the
variant (the A2N3), the reference drawing, the red fin and rudder on a silver airframe, and the
stats below. The contributor is the branch's author, not the repo's owner, so none of it is the
owner's decision yet, and nothing merges before it is. **The upgrades have been put to nobody:**
they are proposals and aren't built. **(est.)** marks an estimate.

**Built so far** (2026-12-22): the model, the stats and the insignia. It flies only with
`--plane a2n`. Japan's fighter line is still empty, so Japan can't be chosen, isn't in the hangar
and is never the enemy.

## The variant

- **The type:** a single-seat biplane carrier fighter with a nine-cylinder Nakajima Kotobuki radial
  and two 7.7 mm guns [A][B][D]. The Navy adopted it in **April 1932** [A][C]; it was in service
  from late 1932 [B].
- **The one built: the A2N3.** It fought from the carriers Kaga and Ryujo over Shanghai in August 1937
  [B][M].

| | Guns | Fuel tanks on the fuselage sides | Upper wing | Wheels in the photos |
|---|---|---|---|---|
| A2N1 | in troughs, low on the nose sides | no | flat | often spats |
| A2N2 | on top of the nose | yes | flat | spats or bare |
| **A2N3** | on top of the nose | yes | **outer panels raised 5°** | bare |

Why the A2N3:

- Two Japanese tables give figures for it by name [B][C].
- It has the best photos: Hokoku-64, and Kaga's deck in 1937.
- Its raised wing with a flat middle sets it apart from the other three starters.
- Its guns sit on top of the nose, as theirs do.

The sources disagree on two points:

- **Which model had the raised upper wing.** The A2N3 in [A][B][C][D][E]; the A2N2 in [G] and [J].
- **Which was the main production model.** The A2N3 in [A]; the A2N2 in [B][D][E].

The runner-up is the A2N2: the same plane with a flat upper wing.

## Specs and sources

| Figure | Value | Sources | Notes |
|---|---|---|---|
| Span | 9.37 m (30 ft 9 in) | [A][B][C] | upper wing |
| Lower span | about 7.72 m (25 ft 4 in) | measured off the three-view [H] | no published figure found |
| Length | 6.18 m (20 ft 3 in) | [A][B][C] | |
| Height | 3.025 m (9 ft 11 in), or 3.20 m | [A]; [B] | [A]'s is the A2N1, [B]'s the A2N3 |
| Wing area | 19.74 m² (212.5 sq ft) | [A] | |
| Loaded weight | 1,400, 1,450, 1,500 or 1,550 kg | [C]; [B]; [F][G][H]; [A] | [B] and [C] are for the A2N3, [A] for the A2N1 |
| Engine | Nakajima Kotobuki 2, nine-cylinder radial, 580 hp | [A][B][C] | 600 hp for take-off, 500 hp at 2,500 m [K]; two-blade metal propeller [A] |
| Top speed | **293 km/h (182 mph) at 3,000 m** | [D][E][F][G] | 292 km/h [B][H]; 287 km/h [C] |
| Climb | **3,000 m in 5 min 45 s** (a mean 1,712 ft/min) | [D][E] | 8.7 m/s, the same mean [I]. No initial rate published |
| Ceiling | 9,000 m (29,527 ft) | [D][E][F][H] | 7,000 m in one source [L] |
| Stall / landing speed | **none found** | | estimated below |
| Turn time | **none found** | | estimated below |
| Range | 270 nautical miles (500 km) | [B][D][E][H] | [F]'s "270 miles" looks like the same figure misread |
| Endurance | 3 h | [D][E][I] | agrees with the range at the 90-knot cruise [D] |
| Guns | 2 × 7.7 mm | [A][B][C][D] | licence-built Vickers |
| Rounds | **none found** | | estimated below |
| Rate of fire | 900 rounds/min, 600-700 synchronised | [N] | for the later Type 97, also a licence Vickers; no A2N figure |
| Bombs | 2 × 30 kg (66 lb), under the lower wing | [B][F][G][I] | |
| Flaps | none mentioned | | ailerons on both wings [O] |
| Built | about 100, 106 or 140 | [A]; [E][F]; [B] | |

## Game values (built; the owner's confirmation pending)

In `core/planes.cpp`, at the scale in `design/planes.md` (speed 0.641 u/s per mph, turn × 4.44,
climb 0.00636 u/s per ft/min, tank 266.67 s per hour). The second column is empty: it's a new plane.

| Field | Before | Researched | Built | Game value from the scale |
|---|---|---|---|---|
| id, name | | | `a2n`, "Nakajima A2N3" | |
| nation, role, year | | adopted April 1932 [A]; the A2N3 from 1933 [H] | Japan, Fighter, **1933** | |
| `top_mph` | | 182 [D][E][F][G]; 181 [B]; 178 [C] | **182** | 117 u/s |
| `climb_fpm` | | 3,000 m in 5 min 45 s [D][E] | **1,900 (est.)** | 12.1 u/s |
| `stall_mph` | | none found | **60 (est.)** | 38 u/s |
| `turn_s` | | none found | **12 (est.)** | 133°/s |
| `endurance_h` | | 3 h [D][E][I] | **3.0** | 800 s tank |
| `pitch_rate_deg_s` | | | 60 (fighter) | |
| `engines` | | 1 | 1 | |
| guns | | 2 × 7.7 mm | 2 × Rifle, **850** rpm, **500** rounds (est.), side **-0.45** and **+0.45**, Fixed | 28 rounds a second |
| `bomb_lb`, `bombs` | | 2 × 30 kg [B][F][G][I] | **66, 2** | |
| HP | | | engine 40, each wing 40, fuselage 60, tail 30 (as the other fighters) | |
| `model` | | | `ModelId::A2N` | |
| `size` | | span 9.37 m | **1.0** (as every single-seat fighter; 23.64 u across, the Fury's 23.1) | |
| `ceiling_ft` | | 29,527 [D][E][F][H] | **29,500** | 590 u |

- **Climb (est.):** only the time to height is known. The P-12E's initial rate (1,920) is 1.11 times
  its mean to about the same height (1,724); the same ratio on 1,712 gives 1,906.
- **Stall (est.):** 1,400 to 1,550 kg on 212.5 sq ft is 14.5 to 16.1 lb/sq ft. At the maximum lift
  coefficient used for the Fury (1.35) that stalls at 65 to 68 mph. **60** is below that range,
  the Ar 65E's and Fury I's figure, chosen for the glide (next).
- **The glide, a side effect of the stall:** with the engine stopped and hands off, the A2N3 glides
  **8.9 forward for 1 down**. `flight.md` (Fuel) asks for 7 to 8, and the unit test allows up to 9.
  The stall was first proposed at 64 mph, which glides 9.5; the contributor lowered it to 60 on
  2026-12-22. 55 would give 8.0.
- **Turn (est.), the softest figure here:** a rough sustained-turn sum gives 12.0 s at 1,450 kg and
  13.0 s at 1,550 kg. The same sum gives the P-12E 10.4 s against the game's 12, so it can't
  separate 12 from 13. 12 follows the type's reputation as more manoeuvrable than its foreign
  contemporaries [C]; its higher wing loading argues for 13 (123°/s).
- **Guns:** 850 rounds/min is what the game's other synchronised Vickers guns use (the Fury I). 500
  rounds is the Ar 65E's figure. The ±0.45 u is measured off the front view [H].

### Beside the other starters

| | Year | Top speed | Climb | Stall | Full circle | Endurance | Guns | Bombs | Ceiling |
|---|---|---|---|---|---|---|---|---|---|
| **A2N3** | 1933 | 182 mph | 1,900 ft/min (est.) | 60 mph (est.) | 12 s (est.) | 3.0 h | 2 × 7.7 mm, 850 rpm, 500 rounds (est.) | 2 × 66 lb | 29,500 ft |
| P-12E | 1931 | 189 mph | 1,920 ft/min | 55 mph | 12 s | 3.5 h | 2 × .30, 1,000 rpm, 600 rounds | 2 × 122 lb | 26,300 ft |
| Ar 65E | 1933 | 186 mph | 2,086 ft/min | 60 mph | 13 s | 2.3 h | 2 × 7.92 mm, 1,000 rpm, 500 rounds | none | 24,935 ft |
| Fury I | 1931 | 207 mph | 2,260 ft/min | 60 mph | 13 s | 1.7 h | 2 × .303, 850 rpm, 600 rounds | none | 28,000 ft |

- **Weak points:** the slowest of the four, the lowest climb, and less fire than the P-12E or Ar 65E.
- **Strong points:** level with the P-12E for the tightest turn, long endurance, bombs from the
  start, the highest ceiling.
- **Against the P-12E,** the closest match, it wins only on ceiling. At 13 s it would lose the turn
  as well.

## Colours (built; the owner's confirmation pending)

Plain, as every fighter (#289): no unit codes, no Hokoku (donated aircraft) lettering.

| Where | Colour | RGB | Basis |
|---|---|---|---|
| Wings, fuselage, tailplane | silver | {191, 194, 194} | the Navy's silver, chip 9-1 [P] |
| Engine ring, wing and cabane struts | black | {65, 65, 64} | photos; the Navy's black, chip 7-1 [P] |
| Fin and rudder | red | {172, 58, 59} | below; the Navy's hinomaru red, chip 5-1 [P] |
| Hub | bare metal | {182, 186, 192} | photos; the game's `kSilver` |
| Gear legs, wheel discs | silver | as the wings | photos |
| Tyres, engine face, exhausts | dark | `kDark` | photos |

- **The RGB values are screen conversions** of measured chips from a 1945 colour standard [P], not
  measurements of an A2N. The photos are all black and white.
- **The red tail:** a safety colour adopted across the Navy on 5 June 1933 [Q]. The earliest known
  factory-applied ones were at a ceremony on 14 April 1934, Hokoku-60 among them [R]. Before that
  the tail was silver, as on Hokoku-14 when delivered.
- **How much was red varied.** On the A2N3s in the photos (Hokoku-64; Kaga's 118 in 1937), and on
  Hokoku-60, only the fin and rudder are dark and the tailplane is silver. On Hokoku-14 as repainted
  the tail cone and tailplane are dark too, and artists' profiles often show it that way [L].

### National insignia and hub (#294)

The hinomaru: a plain red disc with **no white border**, in six places.

| Where | Size | Basis |
|---|---|---|
| Each fuselage side, centred at y -0.5, z 0 | 0.70 m (27.5 in), 1.77 u | measured on Hokoku-60's side view and two profiles |
| Top of the upper wing, at x ±10.0, y 3.95 | about 1.0 m, 2.5 u (est.) | judged from Hokoku-17 seen from behind |
| Under the lower wing, at x ±7.9, y 2.1 | about 0.87 m, 2.2 u (est.) | judged from a front view |

Nothing is painted under the upper wing or on top of the lower one. The hub is bare metal: the plane
has no spinner. In `core/insignia` the disc is `hinomaru`, its red `kJpRed` and the plane's set
`jp_plain`.

## Upgrades (proposals: put to nobody yet, not built)

R is a real fit of the type or a close variant, F a field mod (`aircraft_tree.md`). The bomb sight,
fire suppression and ammo boxes are the same on every plane. The close variant is the **Nakajima
A4N1** of 1936, which replaced the A2N and is described as very similar to it [T].

| Row | Name (as in the hangar) | R/F | Source or reasoning |
|---|---|---|---|
| Guns | **2 WING 7.7 MM** | F | No A2N or A4N had more than two guns. Two Rifle guns at ±4.0 u, 500 rounds (est.), as the Fury's upgrade. Or a third 7.7 mm on the nose (F), as the Ar 65E's |
| Engine | **730 HP HIKARI (A4N1)** | R | The A4N1's Hikari 1, 670-730 hp, 219 mph [S]. The A2N's own later Kotobuki, 585 hp [H], is too small a step |
| Fuel | **WING TANKS (A4N1)** | R | The A4N1's auxiliary tanks under the wings [U] |
| Armour | **SEAT ARMOUR PLATE** | F | None fitted to the type; as on the others |
| Bombs | **2 x 60 KG BOMBS (A4N1)** | R | The A4N1's load [S][T]. Or 4 × 30 kg (F) |
| Flaps | **WING FLAPS** | F | None found on the type; as on the others |

## The reference drawing

`../WingsOfFreedom-references/a2n/` (local, never committed): `reference.txt`, `reference.png`,
`trace-check.png` (the source's lines in red over the drawing), `sources.txt` and `sources/`.

- **Traced from** one three-view [H], at exactly 1.3 ft per u, `scale 30`, `half 13` (so
  `--views-scale 30 --views-half 13`). The sheet is **titled "A2N2"** and doesn't name
  its author.
- **It mixes two models.** Its front view draws the raised outer wings of the A2N3; its side view
  draws the A2N2's flat wing. The drawing takes the wing from the front view.
- **Size:** span 23.65 u, length 15.6 u, 7.5 u from the wheels to the tail light. The planned wing
  blocks come to 19.45 m² against the published 19.74.
- **Origin:** x 0 on the centreline, y 0 at the middle of the length, z 0 on the thrust line.

| View | How far to trust it |
|---|---|
| Side | Good. With the scale set by the span, its length comes out within 0.2% of the published one. The source's wheel spats are left off, because the A2N3s in the photos have none. The raised wing tips are added from the front view. The pilot is (est.) |
| Top | Good, with two corrections: the source is drawn turned by 34°, and is 2% short lengthwise, so it was turned and stretched to match the side view. The lower wing's leading edge is hidden under the upper wing: straight from the side view, its tip curve (est.) |
| Front | Good for the shape. The outer wings rise 4.2° as drawn, against the published 5°: 0.14 u at the tip |

The block list, with every coordinate and taper, is at the top of `reference.txt`. The wing blocks
are 0.8 and 0.7 u thick, about twice the real wings, because thin ones broke up edge-on on the other
biplanes (`fury1.md`).

## The model as built

`a2n3_model()` in `core/fighter.cpp`, from the approved block list.

- **Size:** 23.64 u across, 15.62 u long and 7.5 u high (30.7, 20.3 and 9.8 ft), beside the P-12E's
  23.1, 15.6 and 7.6. The outlines agree with the reference drawing in all three views.
- **One change from the plan:** the black engine ring is an octagon (`round_nose`, radius 1.66 u), as
  on the P-12E, not two crossed boxes. It has the same extents, and it is closer to the traced
  circle.
- **Hit zones** (they follow the blocks): the wings reach 11.82 u a side, from y 0.30 to 5.43; the
  body runs from y -7.81 to 7.81, its tail from 0.70 back.
- **`size` 1.0 and the guns at ±0.45 u** fit the model: it is within 3 % of the P-12E and the Fury I
  in span, and the guns sit on the two on the cowl top.
- **The propeller:** two blades (`core/wreck.hpp`).
- **The engine sound is provisional:** the row in `core/engine_sound.cpp` borrows the Wasp family
  (nine cylinders, about 22 litres against the Kotobuki's 24), at 2,100 rpm and direct drive (both
  est.). `wof-sound` has still to settle it.

## Open questions

**2 to 10 and 13 were settled on 2026-12-22** by the contributor's approval, each on its proposed
value; the owner has still to confirm them, and whether #289 allows the red tail (4). **1, 11 and 12
are open.** 14 is built. 15 is `wof-sound`'s.

1. **The plane:** is the A2N right for step 1 of a Japanese line, and should it have an issue?
2. **The variant:** the A2N3 (proposed) or the A2N2, with its flat upper wing.
3. **The year:** 1933 for the A2N3 (one source, [H]), or 1932, when the type was adopted.
4. **The tail:** red fin and rudder (proposed, right from about 1934), all silver (right for
   1932-33), or the whole tail red. Is a service-wide safety colour allowed under the plain-paint
   rule (#289)?
5. **The red's shade:** the 1945 chip {172, 58, 59}, or something brighter.
6. **The turn:** 12 s (proposed) or 13 s.
7. **Stall (60 mph) and climb (1,900 ft/min):** both (est.). At 60 mph the engine-out glide is 8.9
   to 1, inside the test's 9 but past the 7 to 8 in `flight.md`.
8. **Rate of fire:** 850 (proposed), 900 (the gun's own rate) or 600-700 (synchronised).
9. **Rounds:** 500 a gun (est.), or 600 as the P-12E and Fury I.
10. **Bombs from the start:** 2 × 30 kg as factory bombs (proposed), or kept for the upgrade.
11. **The guns upgrade:** two wing guns (proposed) or a third nose gun. Both are F.
12. **The A4N1's fits:** do they still count as R if the A4N1 later becomes its own step in the
    line?
13. **The outer wings' rise:** 4.2° as drawn (proposed) or the published 5°.
14. **The gun readout** (built): `gun_label` (`core/units.hpp`) shows "7.7" for a Japanese
    rifle-calibre gun in metric. In imperial it stays ".30".
15. **The engine sound:** a provisional row for now (The model as built, above).

## Sources

- [A] [Wikipedia: Nakajima A2N](https://en.wikipedia.org/wiki/Nakajima_A2N) (its specifications are
  the A2N1's)
- [B] [Wikipedia (Japanese): Type 90 carrier fighter](https://ja.wikipedia.org/wiki/九〇式艦上戦闘機)
  (its table is the A2N3's)
- [C] [Airplane museum TW013](https://www.ne.jp/asahi/airplane/museum/cl-pln2/TW013.html) (Japanese;
  the A2N3)
- [D] [Japanese Aircraft of WWII: A2N](https://japaneseaircraftofwwii.blogspot.com/2015/03/carrier-fighters-nakajima-a2n1-navy.html)
  (a blog repeating Mikesh and Abe's text)
- [E] [All-Aero: Nakajima A2N](https://all-aero.com/2025/02/22/nakajima-ny-a2n-type-90) (repeats
  Green and Swanborough's text)
- [F] [History of War: Nakajima A2N](https://www.historyofwar.org/articles/weapons_nakajima_A2N.html)
- [G] [j-aircraft: A2N](https://j-aircraft.com/main/newkits/a2ndesc.htm) (cites Munson)
- [H] [Airwar: A2N](http://www.airwar.ru/enc/fww1/a2n.html) (Russian; also the three-view and most of
  the photos. Its variant captions are unreliable)
- [I] [Wikipedia (Polish): Nakajima A2N](https://pl.wikipedia.org/wiki/Nakajima_A2N)
- [J] [Valka: A2N](https://en.valka.cz/topic/view/86249)
- [K] [Wikipedia (Japanese): Kotobuki engine](https://ja.wikipedia.org/wiki/寿_(エンジン))
- [L] [Surfcity: A2N](https://web.archive.org/web/2009/http://surfcity.kund.dalnet.se/a2n.htm)
  (archived; colour profiles)
- [M] [Modeling Madness: A2N3](https://modelingmadness.com/review/preww2/j/4003.htm) (T. Cleaver's
  history in a kit review; secondary)
- [N] [Wikipedia: Type 97 aircraft machine gun](https://en.wikipedia.org/wiki/Type_97_aircraft_machine_gun)
- [O] [Wikipedia (Italian): Nakajima A2N](https://it.wikipedia.org/wiki/Nakajima_A2N)
- [P] [Emma's Planes: Japanese colour standards](https://emmasplanes.com/?p=3083) (measured chips of
  the 1945 standard 8609, converted to RGB here)
- [Q] [Arawasi: Mitsubishi A5M](https://arawasi-wildeagles.blogspot.com/2013/03/mitsubishi-a5m1-a5m2a-claude.html)
  (the red tail's dates)
- [R] [Warbird Information Exchange](https://www.warbirdinformationexchange.org/phpBB3/viewtopic.php?p=32023)
  (a forum post by D. Aiken on the first red tails)
- [S] [Wikipedia: Nakajima A4N](https://en.wikipedia.org/wiki/Nakajima_A4N)
- [T] [History of War: Nakajima A4N](https://www.historyofwar.org/articles/weapons_nakajima_A4N.html)
- [U] [Airplane museum TH019](https://www.ne.jp/asahi/airplane/museum/cl-pln3/TH019.html) (Japanese;
  the A4N1)
