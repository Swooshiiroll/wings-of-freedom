# Bristol Blenheim I (`blenheim1`)

The UK's later raider (#250, `aircraft_roster.md` phase 2): it takes over from the Heyford as the
B-10B and the He 111B-2 take over from the B-6A and the Do 23G (`flight.md`, Bombers). It raids;
it isn't flown. Researched by `wof-plane`, dispatch 1 (2026-12-04); the owner approved it on
2026-12-04 (Owner's decisions, below), and the model was built in the second dispatch.

The reference drawing is local, not committed: `../WingsOfFreedom-references/blenheim1/reference.png`
(drawn from `reference.txt` there, at `--views-scale 12 --views-half 26`).

## Owner's decisions (2026-12-04)

Approved in #250: the game values below, with these picks (B1-B6):

- **Stats:** year 1937; top **285 mph** (B3); cruise 200; climb 1,540 ft/min; stall **85 mph**
  (B4, the measured true stall); full circle 30 s (est.); endurance 5.6 h (est.); pitch rate 30, as
  every bomber; 2 engines; hit size (`size`) **2.0** (B5); raids up to 15,000 ft; HP engine 60,
  each wing 100, fuselage 160, tail 60 (the later bombers', the code's 60 for the tail); no
  upgrades.
- **The gunner:** a **Vickers K** (`Calibre::Rifle`) in the Dorsal mount, 950 rounds/min, 400
  rounds (B2). Hits go only to the gunners a plane carries (`DamageParams::gunner_at`, the main
  session's change): the Blenheim's nose and ventral places take none.
- **The fixed gun:** the pilot's Browning in the port wing **in its data only** (B1):
  `Mount::Fixed`, Rifle, 1,140 rounds/min, 400 rounds (est.), side -9.5 u (est.). Raiders never fire
  fixed guns (a raider's pilot holds its course and never presses fire), so it changes nothing.
- **Bombs:** **4 × 250 lb** (B6), the UK's 250 lb GP bomb.
- **The model:** the game's red hub on each engine (C4), not bare hubs.
- **Paint: row (c) of the paint pictures** (picked after they were made): Dark Earth and Dark Green
  above, Night below and a third of the way up the fuselage sides, as built (Colours, below), with
  the UK's **red, white and blue bands** across each wing, running front to back where the roundels
  would be, and round the rear fuselage, as the Hurricane and Spitfire wear them. No national
  markings; the red hubs stay.
- **The UK's later raider** (`bombers_of`, `bomber_line`): it takes over from the Heyford at wave 9.

### The model as built

`blenheim_model()` in `core/fighter.cpp`, transcribed from the reference's block plan at exactly
1.3 ft per u and checked against it (`--model-views --plane blenheim1 --views-scale 12
--views-half 26`, overlaid with `tools/plane-ref/draw.ps1`; `R/views.png`, `R/check.png`): the
outlines agree in all three views. **43.3 u across (56 ft 4 in), 30.6 u long (39 ft 9 in) and 8.6 u
from the belly to the fin top**, level. Two sprite cells wide (`model_cells`), as every bomber.

- **The blocks (60: 51 for the shape and its paint, 9 of bands):** the glazed nose and its tip; the fuselage in three pieces (ahead of the wing,
  behind it, and the rear fuselage with its belly rising to the tail), each split a third of the way
  up its sides; the turret's dome (two crossed boxes read round) and its gun; the fin with its sloped
  leading edge, the rudder and its rounded top, and the lobe under the tail; each wing as three
  tapered panels (the centre section, the outer wing with its dihedral, the tip) with a Night plate
  under each and a patch of the other colour on the two inner ones; each Mercury as a ringed cowling
  (two crossed boxes), the dark engine face and the red hub, the fairing over the wing narrowing to a
  point at mid-chord, and the gear bay under the wing back to the trailing edge; the tailplane and
  its rounded tip each side.
- **Changes from the plan,** none of them a figure:
  - **The turret's dome is `Cockpit`** (glass), and its gun `Fuselage`, not the plan's
    `DorsalGunner`: gunners aren't model parts (`core/body.hpp`; a block of a gunner's part would
    never be drawn). The B-10B's rear glazing is `Cockpit` too.
  - **The fuselage** is three pieces, not a box and a belly: its underside rises from y 3 to the tail
    as the outline does.
  - **The nacelle** is four pieces (the fairing in two, narrowing to its point, and the gear bay in
    two); **the rudder** is three (its rounded top a hair thinner where it overlaps the piece below,
    so their sides don't share a plane); **the rear fuselage** ends 0.55 u either side at the rudder,
    as the top view's outline (0.4 planned).
  - **The hubs** sit in front of a dark engine face, inside the cowling's front.
- **The paint as built** (each block one colour): Dark Earth {116, 95, 70} and Dark Green {72, 72,
  55}, the fighters' values: the fuselage earth ahead of the wing, green behind it, earth again on
  the rear fuselage; the fin and rudder green; the cowlings earth and the fairings over the wing
  green; the centre section earth to port and green to starboard, swapping at each panel; the
  tailplane earth to port and green to starboard. **Night** {40, 43, 47} on the lower third of the
  fuselage all along (paint: its outline from above is the upper piece's), under every wing panel
  (plates stopping 0.15 u short of the edges) and on the gear bays. Glass on the nose and the dome.
  **The bands** (the fighters' red {196, 36, 40}, white {236, 236, 232} and blue {40, 62, 152}),
  all paint, off the damage wireframe: three stripes across the top of each outer wing, red
  inboard, each 1.1 u wide, from x 11.6 to 14.9 (the middle of the outer wing; the roundel's real
  place wasn't researched), and three rings round the rear fuselage, over its Night third too, from
  y -4.0 back, red in front, each 0.8 u long. The wing bands start 0.25 u further out than in the
  paint picture (x 11.35 there): at 11.35 the blue stripe fell between pixel rows when flying east
  or west. Now all three wing-band colours show at every one of the 32 headings at the full sprite
  size, level (a unit test checks it).
- **Hits follow the blocks:** the wings reach 21.67 u a side, from y 1.5 to 10.35; the engines are
  out on the wings, from x 4.3 to 7.7 (`engines_inboard` false); the body runs from the rudder (y
  -15.28) to the nose (15.29), with crew places (`Cockpit`, pilot hits from the side) in the glazed
  nose (y 10.0-15.8) and at the turret (-1.8 to 1.4); it has no engine zone in the nose.
- **`size` 2.0** as approved (the md's alternative by span was 1.6). The fixed gun's -9.5 u sits on
  the port wing's leading edge, outboard of the engine (x -7.7), as the research placed it.

**The paint pictures:** `out/agents/plane/paint-blenheim1.png` (not committed): headings 0, 56, 90,
135 and 225 at the 1080p medium zoom over the farmland, beside the Do 23G, He 111B, He 51B, Ar 65E
and Bf 109B, in rows (a) the camouflage as built, (b) lightened about a third ({156, 128, 94} and
{106, 106, 82}, as the fighters' pictures), (c) as built with the UK's red, white and blue bands
across each wing (chordwise, on the outer wing from x 11.35 to 14.65) and round the rear fuselage
(from y -4.0 back). The owner picked (c), now the model's paint (its wing bands from x 11.6, above);
nothing of (b) is in the source.

## The variant

The **Bristol Type 142M Blenheim Mk I**: a three-seat light bomber with two Bristol Mercury VIII
radials, the **short glazed nose**, one fixed gun in the port wing and one gun in a semi-retractable
dorsal turret. No. 114 Squadron received the first on 10 March 1937 [2][5]; 1,280 were built [5].

Not this plane: the Mk IV (1939, the nose 2 ft 10 in longer, Mercury XV, more guns) or the Mk IF
fighter (a pack of four guns under the belly) [2].

## Specs and sources

Where sources disagree, all are listed. [16] and [17] are newspaper reports seen only as search
results (the pages wouldn't load), so they are noted but not relied on.

| | Blenheim Mk I | Sources, and disagreements |
|---|---|---|
| Span | 56 ft 4 in (17.17 m) | [1][3]; 17.14 m in [6] |
| Length | 39 ft 9 in (12.12 m) | [3][6] (12.11 m in [6]); the Mk IV is 42 ft 7 in [2] |
| Height | 9 ft 10 in (3.0 m), on its wheels, tail down | [3] (table, 3.0 m); level in flight, belly to fin top, it traces at 11 ft 2 in (the reference). A height of 12 ft 10 in (3.91 m) for "early models" appeared in one search result, unconfirmed |
| Wing area | 469 sq ft (43.57 m²) | [3]; the same wing on the Mk IV [2] |
| Weights | 8,100 lb empty, 12,250 lb loaded | [3]; 12,250 lb maximum [1]. Wing loading 26 lb/sq ft |
| Engines | 2 × Bristol Mercury VIII, 9-cylinder radials, 840 hp each | [1][4][7], [2] (variants); 860 hp in [2] (design section, citing Moyes 1966); 850 hp in [5] |
| Top speed | **285 mph at 15,000 ft** | 285 mph [1]; 285 mph at 15,000 ft [6] (the Mk IF, the same airframe and engines); 285 mph [3] (text). Lower: 279 mph [4]; 447 km/h (278 mph) [3] (table); 279 mph at 14,000 ft "with full military load" in the official Martlesham trials [16]. (266 mph at 11,800 ft is the Mk IV [2].) |
| Cruise | 200 mph | [3]; the Mk IV's is 198 mph [2] |
| Climb | 1,540 ft/min (initial) | [3]. 13,000 ft in just over 11 minutes at full military load [17] (about 1,180 ft/min on average); the heavier Mk IV reached 6,500 ft in 4 min 10 s [2] |
| Ceiling | 27,280 ft | [4]; 32,000 ft [3] (text); 7,500 m (24,600 ft) [3] (table) |
| Stall | 84.5 mph at 11,400 lb, flaps and gear up | [8]: computed from the measured CLmax of 1.34. The airspeed indicator read about 70 mph at that stall (engines off, gills closed), and about 60 mph with flaps and gear down [8] (table 1): the gap is the indicator's error near the stall. At 12,250 lb, 84.5 mph becomes about 88 mph |
| Range | 1,125 miles | [1][3]; 1,000 miles [4]; 1,700 km (1,056 miles) [3] (table) |
| Endurance | 5.6 h (est.) | No source gives one: 1,125 miles at the 200 mph cruise |
| Fixed gun | 1 × .303 in Browning in the port wing, outboard of the engine, firing forward (the pilot's) | [1][2][5][7]. About 1,140 rounds/min [10]. Rounds: no source found, **400 (est.)** |
| Turret gun | 1 × .303 in in the Bristol B.I semi-retractable dorsal turret: a **Lewis** at first (B.I Mk I turret), a **Vickers K** (VGO) from 1939 (B.I Mk III) | [2][7][9]. Lewis: about 400 rounds, seven spare pans racked on the fuselage sides (AP 1530A, 1937, in [9]); about 700 rounds/min (the aircraft Lewis, [10]). Vickers K: about 950 rounds/min [9][10]; "400 rounds all up", four drums of about 100 (loaded to 97) [9] |
| Bombs | 1,000 lb internal: 4 × 250 lb GP or 2 × 500 lb GP | 1,000 lb [1][2][3][7]; the loads by bay cell (two cells), also small-bomb containers, and two light series carriers under the fuselage for four 40 lb or 20 lb bombs each [9] |
| Crew | 3: pilot, navigator and bomb aimer, wireless operator and air gunner | [1][7] |
| In service | March 1937 | [2][5] |

## Colours: the period scheme, no national markings

Owner's decision (2026-12-04): the Blenheim I's period camouflage, no roundels, fin flash, serials
or squadron codes.

- **Upper surfaces: Dark Earth and Dark Green** in the RAF's disruptive pattern (the Temperate Land
  Scheme) [12][13]. The restored Mk I L6739 and the wartime photo IWM CH 655 [15] show it.
- **Undersurfaces: Night (black).** "All Blenheims left the factory configured and painted as
  bombers with all-black undersurfaces" [11]. Decal sheets give the 1937 Mk Is of No. 114 Squadron
  as dark earth and dark green over black (Night) [12][13]. CH 655 shows the dark underside. The
  black comes about a third of the way up the fuselage side (L6739 photos).
- **Not aluminium:** no source gives silver undersides for RAF Blenheim Is (silver was the first
  Spitfires' and Hurricanes', [11]).
- **Other schemes, not proposed:** the Mk IF fighters' black and white undersides (1938-40), Sky
  undersides after mid-1940 [11], and the Middle East's dark earth and middle stone over blue [12].
- **The paint codes:** Dark Earth BS 381C 450, about #745F46; Dark Green BS 381C 641, about #484837;
  Night BS 381C 642, about #282B2F [14] (approximate screen values).
- **Glass:** the nose glazing and the turret dome.
- **Propellers:** three-blade, with no spinners (photos). Every model in the game has a red hub
  (`kSpinnerColour`): see Open questions.

**Proposed model colours** (for dispatch 2): Dark Earth {116, 95, 70}, Dark Green {72, 72, 55},
Night {40, 43, 47}, the paint codes as they are. Each block takes one of the two upper colours,
alternating as the pattern does (on L6739: earth on the cowlings and the fuselage top, green on the
nacelle fairings, the wings in broad bands of both), and the fuselage's lower third is Night. If
the green vanishes over the fields in a `--shot`, lift it a little, as the Bf 109B's was.

## Game values (proposed)

A new plane: `planes.cpp` had no entry for it, so every row was the owner's to approve. All were
approved as proposed (Owner's decisions, above), and they are in `planes.cpp` now. Game units from the scale (`planes.md`): 0.641 u/s per mph, turn × 4.44,
0.00636 u/s per ft/min, 266.67 s of tank per hour.

| `PlaneType` field | Proposed | In game units | Basis |
|---|---|---|---|
| `id`, `name` | `blenheim1`, "Bristol Blenheim I" | | #250 |
| `nation`, `role`, `year` | UK, Bomber, 1937 | | [2][5] |
| `top_mph` | **285** | 183 u/s; dive limit 292 | [1][3][6]; or 279 [4] (179 u/s) |
| `climb_fpm` | **1,540** | 9.8 u/s | [3] |
| `stall_mph` | **85** | 54 u/s | [8] (true stall, flaps up). Or 70 (the indicator's reading, 45 u/s), nearer the other bombers' estimates (B-10B 65, He 111B-2 75) |
| `turn_s` | **30 (est.)** | 53°/s at its best turn speed, 133 u/s | No source. The B-10B's 30 s (est.): a twin of its class, smaller (56 ft span against 70) with more power for its weight (1,680 hp for 12,250 lb) but a higher wing loading (26 lb/sq ft). A raider holds its course, so it rarely matters |
| `endurance_h` | **5.6 (est.)** | a 1,493 s tank at full throttle | 1,125 miles [1][3] at the 200 mph cruise [3] |
| `pitch_rate_deg_s` | 30 | | as every bomber |
| `engines` | 2 | | |
| `guns[0]` | `{Rifle, 1140, 400 (est.), -9.5 (est.), Mount::Fixed}` | | the port wing Browning [1][2][10]: see Open questions 1 |
| `guns[1]` | `{Rifle, 950, 400, 0, Mount::Dorsal}` | | the Vickers K [9][10]; or the 1937 Lewis, `{Rifle, 700, 400, 0, Dorsal}` [9][10]: Open questions 3 |
| `gun_count` | 2 (one of them a gunner) | | |
| `bomb_lb`, `bombs` | **250, 4** | blast 27 u, 54 damage (cube root of the weight) | 4 × 250 lb GP [9], the phase's British 250 lb GP bomb (#250); or 2 × 500 lb [9] |
| `engine_hp`, `wing_hp`, `fuselage_hp`, `tail_hp` | 60, 100, 160, 60 | enemies' engines 37.5 | the later bombers' (the B-10B's and He 111B-2's in `planes.cpp`) |
| `model` | a new `ModelId` (say `Blenheim`) | 2 sprite cells, as every bomber | |
| `cruise_mph` | **200** | 128 u/s | [3] |
| `size` | **2.0** | | as every bomber; its span is about twice the P-26A's (56 ft 4 in against 27 ft 11.5 in). Or 1.6, scaled from the B-10B's 2.0 by span (56 ft against 70 ft) |
| `raid_top_ft` | 15,000 | | as the B-10B and He 111B-2 (its real ceiling is 27,280 ft [4]) |
| `ceiling_ft` | 0 (the game's 30,000 ft) | | as every other plane |

**Beside the other later raiders:**

| | Top speed | Cruise (raids at) | Climb | Span | Gunners |
|---|---|---|---|---|---|
| Martin B-10B (US) | 213 mph | 193 mph | 1,380 ft/min | 70 ft 6 in | 3 |
| Heinkel He 111B-2 (Germany) | 230 mph | 229 mph | 1,000 ft/min | 74 ft 2 in | 3 |
| **Bristol Blenheim I (UK)** | **285 mph** | **200 mph** | **1,540 ft/min** | **56 ft 4 in** | **1** |

(The B-10B's and He 111B-2's figures are `planes.md`'s; their spans are from its sources, Wikipedia's
Martin B-10 and HistoryOfWar's He 111B.)

- **The fastest bomber by top speed,** but raiders fly at their cruising speed, so its raids are
  slower than the He 111B-2's.
- **Its 200 mph cruise is faster than the Ar 65E's 186 mph top speed** and just under the He 51B's
  205 mph, as the B-10B's 193 mph already is. Escorted formations slow to 90% of their slowest
  escort (`flight.md`, Bombers).
- **Smaller than the other bombers:** 43 u across against the B-10B's 55.
- **One gunner, firing aft:** from ahead it has no defence but the fixed wing gun.

## The reference drawing

`../WingsOfFreedom-references/blenheim1/reference.png` (`reference.txt` beside it), at exactly
1.3 ft per u. For dispatch 2: `--views-scale 12 --views-half 26`.

- **The origin:** x 0 on the centreline, y 0 halfway along (nose +15.29 u, rudder -15.29), z 0
  halfway up the fuselage (cockpit roof +2.13, belly under the wing -2.13).
- **Size:** 43.3 u across, 30.6 u long, 8.6 u from belly to fin top, level.
- **Traced from** a public-domain Mk I three-view (the plan, and the Mk I nose) and a CC BY 3.0
  line drawing (the front view, and the level Mk IV side view for everything aft of the cockpit,
  the same airframe), checked by laying both over the drawing. Photos of the flying Mk I L6739 and
  IWM CH 655 back them up (`sources.txt` there lists each file, its link and its licence).
- **Traced, with no figure in the sources:** the tailplane's span (12.8 u, 16 ft 8 in), the engines'
  spacing (12.0 u, 15 ft 7 in), the root chord (8.9 u, 11 ft 6 in) and the outer wing's dihedral
  (about 5°).

**The planned blocks** (u; "→" is the taper toward the second end):

| Block | Part | x | y | z | |
|---|---|---|---|---|---|
| nose glazing | Cockpit | ±1.6 → ±1.45 | 10.5 to 13.6 | -2.1..2.1 → -2.0..1.4 | glass, the pilot and navigator |
| nose tip | Cockpit | ±1.45 → ±0.35 | 13.6 to 15.3 | -2.0..1.4 → -1.1..-0.6 | glass |
| fuselage | Fuselage | ±1.6 | -3.0 to 10.5 | -0.8 to 2.1 | camouflage |
| belly | Fuselage | ±1.6 | -3.0 to 10.5 | -2.1 to -0.8 | Night |
| rear fuselage | Tail | ±1.5 → ±0.4 | -3.0 to -12.6 | -1.2..2.1 → 0.1..2.1 | its lower third Night |
| turret | DorsalGunner | ±1.0 | -1.3 to 0.9 | 2.1 to 3.0 | glass dome |
| turret gun | DorsalGunner | ±0.15 | -2.8 to -1.3 | 2.6 to 2.9 | dark |
| centre section | LeftWing, RightWing | 1.6 to 8.0 | 1.5..10.35 → 2.6..10.1 | -1.25..0.15 → -0.83..0.33 | mid-wing, through the fuselage |
| outer wing | LeftWing, RightWing | 8.0 to 18.0 | 2.6..10.1 → 4.3..8.9 | -0.83..0.33 → 0.39..0.92 | about 5° dihedral |
| wingtip | LeftWing, RightWing | 18.0 to 21.67 | 4.3..8.9 → 6.3..7.9 | 0.39..0.92 → 0.83..1.13 | rounded tip |
| cowling | Engine (left), Engine2 (right) | 6.0 ± 1.7 | 10.4 to 13.3 | -2.0 to 1.4 | dark engine face at the front |
| hub | Engine, Engine2 | 6.0 ± 0.5 | 13.3 to 14.2 | -0.8 to 0.2 | |
| nacelle | Engine, Engine2 | 6.0 ± 1.5 | 2.0 to 10.4 | -2.0 to 1.3 | tapers aft: the fairing over the wing ends at mid-chord, the gear bay under it at the trailing edge |
| tailplane | Tail | ±6.4 | -13.8..-9.3 (tips -12.6..-10.1) | 1.55 to 1.85 | |
| fin | Tail | ±0.2 | -12.6 to -8.9 | 2.1 to 5.7 | sloped leading edge |
| rudder | Tail | ±0.2 | -15.3 to -12.6 | 0.2 to 6.5 | rounded, with a lobe below the tail |

The fixed gun sits in the port wing's leading edge at about x -9.5 (est.: "outboard of the port
engine" [7]; no drawing shows its exact place).

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above): the fixed gun in its
data only (1), the main session's gunner hits (2), the Vickers K (3), 285 mph (4), stall 85 (5),
size 2.0 (6), the tail's 60 HP (7), 4 × 250 lb (8), the red hubs (9). The wiring (10) is the main
session's.

1. **The fixed forward gun.** The game's bombers have only gunners. A `Mount::Fixed` gun on a raider
   would never fire: `fire_gunners` skips fixed guns, and a raider's AI holds its course and never
   presses fire. Options: (a) leave it out; (b) carry it as data only (the real armament, not
   fired), as proposed; (c) let a raider fire it at a plane dead ahead (within a few degrees of its
   nose), a new behaviour for `wof-npc`. Proposed: (b) now, (c) the owner's call.
2. **One gunner.** `core/damage.cpp` gives a bomber's nose gunner 10% of hits from ahead and the
   ventral gunner 8% from astern whenever it has any gunner, so on a one-gunner Blenheim hits
   would land on gunners it doesn't have. The shares need to skip the positions a plane lacks (the
   main session's area, damage). The Heyford's gunners may raise the same question.
3. **The turret gun:** the 1937 Lewis (about 700 rounds/min, 400 rounds) or the 1939 Vickers K
   (950 rounds/min, 400 rounds)? Proposed: the Vickers K, as most sources list it.
4. **Top speed:** 285 mph (most sources, the manufacturer's heritage page) or 279 mph (the full-load
   trial figure)? Proposed: 285.
5. **Stall:** 85 mph (the measured true stall, flaps up) or 70 (the indicator's reading, nearer the
   other bombers' estimates)? Proposed: 85.
6. **Size:** 2.0 like every bomber, or 1.6 by span against the B-10B? Proposed: 2.0.
7. **The tail's HP:** `planes.cpp` gives the later bombers a 60 HP tail, `flight.md` (Bombers) says
   40. Proposed: 60, as the code has it.
8. **The bomb load:** 4 × 250 lb (the phase's British 250 lb GP bomb) or 2 × 500 lb? Proposed:
   4 × 250 lb.
9. **The red propeller hubs:** the real Blenheim had none. Keep the game's red hub on every model,
   or leave the hubs dark?
10. **Its wiring** (dispatch 2 or the main session): `bombers_of(Nation::UK)` gives the US's bombers
    today; it becomes the Heyford, then the Blenheim, and `bomber_line(Nation::UK)` lists both.

## Sources

1. [BAE Systems Heritage: Bristol 142M Blenheim I](https://www.baesystems.com/heritage/page/bristol-142m-blenheim-i)
2. [Wikipedia: Bristol Blenheim](https://en.wikipedia.org/wiki/Bristol_Blenheim) (variants; design; the Mk IV's specifications)
3. [Aviation of World War II: Bristol Blenheim Mk I](https://airpages.ru/eng/uk/blenh1.shtml) (its text and its table differ; both listed)
4. [HistoryOfWar: Bristol Blenheim, production and performance figures](https://www.historyofwar.org/articles/weapons_bristol_blenheim_stats.html)
5. [HistoryOfWar: Bristol Blenheim Mk I](https://www.historyofwar.org/articles/weapons_bristol_blenheim_I.html)
6. [Battle of Britain 1940: Bristol Blenheim (Mk IF specifications)](https://battleofbritain1940.com/british-aircraft-of-the-battle-of-britain/bristol-blenheim/)
7. [British Aviation, Projects to Production: Bristol Types 142, 143, 149 and 160](https://britishaviation-ptp.com/Companies/B/bristol_142.html)
8. [G. E. Pringle, Stalling Tests on a Blenheim, ARC R&M 1966 (1939), Cranfield AERADE](https://aerade.cranfield.ac.uk/handle/1826.2/1443)
9. [211 Squadron: Blenheim armament](https://211squadron.org/blenheim_armament.html) (from AP 1530A Vol I, 1937, AP 1664 and RAF Armament, 1954)
10. [Dinger's Aviation Pages: RAF aircraft machine guns](https://dingeraviation.net/machineguns/aircraftmguns.htm)
11. [Dinger's Aviation Pages: black and white undersides](https://dingeraviation.net/articles/blackandwhite.htm)
12. [Modeling Madness: Euro Decals 72115, Blenheim I/IF](https://modelingmadness.com/scott/decals/euro/72/euro72115.htm)
13. [Scalemates: Xtradecal X72202, Bristol Blenheim I and IF](https://scalemates.com/kits/xtradecal-x72202-bristol-blenheim-i-and-if--1572113/inthebox) (K7040, 114 Sqn, March 1937, "Dark Earth Dark Green over Night"; seen as a search result, the page refused a fetch)
14. [W3Schools: British Standard colours (BS 381C)](https://www.w3schools.com/colors/colors_british.asp) (approximate screen values)
15. [IWM CH 655 on Wikimedia Commons: Blenheim Mk I L1295 in flight](https://commons.wikimedia.org/wiki/File:Aircraft_Ofthe_Royal_Air_Force,_1939-1941-_Bristol_Type_142m_Blenheim_I._CH655.jpg)
16. [Papers Past: New Zealand Herald, 9 July 1937](https://paperspast.natlib.govt.nz/newspapers/NZH19370709.2.26) (search result only)
17. [Papers Past: Nelson Evening Mail, 9 December 1938, "Fastest bomber"](https://paperspast.natlib.govt.nz/newspapers/NEM19381209.2.96) (search result only)
