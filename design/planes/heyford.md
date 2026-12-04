# Handley Page Heyford (`heyford`)

The UK's early raider (`aircraft_roster.md`, Bombers; issue #250), researched for the `wof-plane`
flow's first dispatch on 2026-12-04. It raids; it isn't flown by the player. Figures marked
**(est.)** are estimates where no source gives one. The owner approved them on 2026-12-04 (Owner's
decisions, below), and the model was built from the reference in the second dispatch. The reference
drawing and the images it was traced from are local, in `../WingsOfFreedom-references/heyford/`
(not committed).

## Owner's decisions (2026-12-04)

Approved in #250: the game values below, with these picks (Y1-Y7):

- **The mark:** the **Mk IA**, **year 1933** (Y1); the name "Handley Page Heyford".
- **Stats:** top 142 mph; cruise 115; climb 700 ft/min; stall 55 (est.); full circle **28 s**
  (Y6); endurance 8.0 h (est.); pitch rate 30, as every bomber; 2 engines; hit size (`size`)
  **2.0**; raids **up to 12,000 ft** (Y4); HP engine 45, each wing 75, fuselage 120, tail 45 (the
  early bombers'); no upgrades.
- **Guns:** **three gunners firing** (Y3): Lewis .303 (`Calibre::Rifle`) in the Nose, Dorsal and
  Ventral mounts, **700 rounds/min** (Y5), 582 rounds each (est., six 97-round drums).
- **Bombs:** **10 × 250 lb** (Y2), the UK's 250 lb GP bomb.
- **The model:** the dustbin turret drawn **lowered** (Y7); the gunners' heads as `Cockpit` blocks
  and their rings as `Fuselage`, as on the B-6A (gunners aren't model parts); the game's red spinner
  on each engine (C4), not bare hubs.
- **Paint: row (c) of the paint pictures** (picked after they were made): NIVO dark grey-green
  overall as built (Colours, below), with the UK's **red, white and blue bands** round the rear
  fuselage. No national markings; the red spinners stay. **Bands on the fuselage only** (owner,
  2026-12-04, for all seven UK planes): row (c)'s bands across the upper wings are gone, the wings
  plain NIVO again.
- **The UK's early raider** (`bombers_of`, `bomber_line`): it flies the first raids; the Blenheim I
  takes over from wave 9.

### The model as built

`heyford_model()` in `core/fighter.cpp`, transcribed from the reference's block plan at exactly
1.3 ft per u and checked against it (`--model-views --plane heyford --views-scale 14 --views-half
32`, overlaid with `tools/plane-ref/draw.ps1`; `R/views.png`, `R/check.png`): the outlines agree in
all three views. **57.7 u across (75 ft 0 in), 44.6 u long (58 ft 0 in) and 15.9 u from the wheels
to the fin tops**, level. Two sprite cells wide (`model_cells`), as every bomber.

- **The blocks (59: 56 for the shape and its details, 3 of bands):** the fuselage in five pieces (the nose tapering to the gunner's ring, the
  cockpit section, the section under the wing reaching up to its underside, the middle, the rear
  fuselage tapering to the tail); the upper wing and its rounded tip each side (0.5 u of dihedral),
  the lower wing from the bomb cells out and its tip (1.0 u); one interplane strut pair a side at x
  ±20.7, sloping back with the stagger; each Kestrel nacelle (a box, its nose, the red spinner, the
  tail tapering up and in) with its radiator under it; the leg, the spat (two side profiles, rounded
  at the front) and the wheel under each engine; the thick centre section of the lower wing (the
  bomb cells, deeper at the front) on a V of keel struts; the windscreen and the pilot's head; the
  nose and dorsal gun rings with the gunners' heads; the dustbin, lowered; the tailplane (its middle,
  outer panels and rounded tips), the twin fins with their lower fins, and the tail wheel on its
  strut.
- **Changes from the plan,** none of them a figure: **the fins and lower fins are 0.6 u thick**
  (0.5 planned, the same middle at x ±4.85): at 0.5 they drop out of the sprite seen from straight
  ahead or behind. The nose's windscreen, the pilot's head and the nose gunner's head start a little
  lower (z 1.6 and 1.3) to sit on the tapering nose; **the tail wheel and its strut are paint** (too
  small to show at every heading), and the struts, legs and keel struts lean as traced (paint, off
  the damage wireframe, like the biplanes' struts).
- **The paint as built:** NIVO {64, 71, 53} on everything painted; a darker shade {48, 54, 40} on the
  radiators and the gun rings; the game's dark {44, 44, 42} on the struts, legs and tyres; glass on
  the windscreen; leather on the heads; the red spinners (`kSpinnerColour`). **The bands** (the
  fighters' red {196, 36, 40}, white {236, 236, 232} and blue {40, 62, 152}), paint, off the
  damage wireframe: three rings round the rear fuselage from y -7.0 back, red in front, each 0.8 u
  long. Nothing on the wings (row (c)'s stripes across the upper wings, x 22.35 to 25.65, were taken
  off on 2026-12-04). At the full sprite size, level, all three ring colours show whenever the
  plane flies across the screen; flying up or down it one drops out (white at north, red at south).
- **Hits follow the blocks:** the wings reach 28.85 u a side, from y 1.65 (the lower wing's
  trailing edge) to 11.35; the engines are out on the wings, from x 5.85 to 7.95 (so
  `engines_inboard` is false: a round over a nacelle hits that engine); the body runs from the
  tailplane's trailing edge (y -22.3) to the nose (22.3), with crew places (`Cockpit`, pilot hits
  from the side) at the pilot (y 15.2-17.9), the nose gunner (20.0-21.8) and the dorsal gunner (-2.5
  to -0.6), as the B-6A has for its rear gunner; it has no engine zone in the nose.
- **`size` 2.0** as approved; its span (57.7 u) is the B-6A's (58 u). Its guns have no side
  offsets (gunners).

**The paint pictures:** `out/agents/plane/paint-heyford.png` (not committed): headings 0, 56, 90,
135 and 225 at the 1080p medium zoom over the farmland, beside the Do 23G, He 111B, He 51B, Ar 65E
and Bf 109B, in rows (a) NIVO as built, (b) NIVO lightened about a third ({90, 100, 75}), (c) NIVO
with the UK's red, white and blue bands across each upper wing (chordwise, x 22.35 to 25.65,
outboard of the interplane struts) and round the rear fuselage (from y -7.0 back). The owner picked
(c), then kept only its bands round the fuselage; nothing of (b) is in the source. All seven UK
planes in their final paint: `out/agents/plane/paint-uk-fuselage.png`.

**The plane:** a twin-engined biplane night bomber with two Rolls-Royce Kestrel V-12s. Its
fuselage hangs from the underside of the upper wing, and the engines are slung under the upper
wing too. The thick centre section of the lower wing, far below, carries the bombs, with the big
spatted wheels at its ends. It had three Lewis guns: nose, dorsal, and a retractable ventral
"dustbin" turret. It was the RAF's last biplane heavy bomber.

## Which mark: the Mk IA (recommended)

| Mark | Built | Engines | Notes |
|---|---|---|---|
| H.P.38 | 1 (J9130) | Kestrel (F.XIV or II, sources differ) [1] | the prototype, flew June 1930 [1][2] |
| Mk I | 15 | 575 hp Kestrel IIIS, two-blade propellers [1][2] | first flew 21 June 1933; with 99 Sqn from November 1933 [1][2] |
| Mk IA | 23 (K4021-K4043; 21 in [3]) | Kestrel IIIS; an engine-driven generator, four-blade propellers [1][2] | |
| Mk II | 16 (K4863-K4878) | 640 hp Kestrel IV [1], or a Kestrel VI run below full power [2] | described in Flight, 1935 [5] |
| Mk III | 70 (K5180-K5199, K6857-K6906) | 695 hp supercharged Kestrel VI, steam-cooled [1] | the last built July 1936 [3]; the last front-line Heyford left 166 Sqn on 2 Sept 1939 [8] |

**The Mk IA**, because:
- **Its performance is published.** The standard data (Thetford's *Aircraft of the Royal Air
  Force 1918-57*, via [1]) is for the Mk IA. No reliable figure for the Mk II's or Mk III's speed
  was found: only Flight's 1935 "in the neighbourhood of 150 m.p.h." expected for the Mk II [5].
- **It fits the date and the role.** The roster has the Heyford at 1933. At 142 mph it raids
  between the B-6A (120 mph) and the Do 23G (160 mph), the other early raiders.
- **It looks the same as the Mk III at block scale.** The Mk III's changes are in its engines and
  their cooling [1]. Propellers aren't modelled.

The Mk III is the alternative: the most numerous mark (70 of 124), in service until 1939, but
its stats would be estimates (about 150 mph, est.).

## Specs (Mk IA unless said)

### Dimensions

| | Value | Sources |
|---|---|---|
| Span | 75 ft 0 in (22.86 m) | [1][3][4][5][6] |
| Length | 58 ft 0 in (17.68 m) | [1][3][4][6] |
| Height | 17 ft 6 in (5.33 m) at rest, tail down | [1][3]; 17 ft 5 in [4]; 17.6 ft [7] |
| Height, level (traced) | 17 ft 0 in, wheels to the top of the upper wing; 11 ft 9 in tail wheel to fin top | [6] |
| Wing area | 1,470 sq ft (136.6 m²), both wings with ailerons | [1][3][4][6] |
| Wing chord, stagger, gap | 10 ft 0 in both wings; upper wing 2.6 ft ahead (traced); gap about 9 ft (traced) | [6] |
| Track, tailplane | wheels 18 ft 0 in apart, under the engines; tailplane 25 ft 0 in span | [6] |
| Weights | empty 9,200 lb; loaded 16,900 lb | [1][3]; empty 10,097 lb [4]; 9,215 and 16,932 lb [7] |

### Engines

| | Value | Sources |
|---|---|---|
| Mk I and IA | 2 × Rolls-Royce Kestrel IIIS (or IIIS-5), 575 hp, rated at 2,700 rpm at 11,500 ft | [2][3][4][5] |
| (disagrees) | Kestrel II-S, 525 hp (the Mk IA data box) | [1][7]; 525 hp in Flight, June 1934 [5] |
| Mk II | 640 hp Kestrel IV; or Kestrel VI at 640 hp; 600 hp Kestrel VI (Flight 1936, 1939) | [1]; [2]; [5] |
| Mk III | 695 hp supercharged Kestrel VI; or 640 hp Kestrel VI run at full power | [1]; [2] |

### Performance

| | Value | Sources |
|---|---|---|
| Top speed | 142 mph at 13,000 ft | [1][4][5] (Flight, 1941); 142 mph at 12,500 ft [2]; 143 mph [7] |
| Cruise | 115 mph at 10,000 ft | [2] (its range figure); "something like 115 m.p.h." (Flight, July 1933) and 185 km/h at 3,050 m [5] |
| Climb | 700 ft/min | [3]; 10,000 ft in 15 min 18 s (654 ft/min average) [1][5]; 655 ft/min [7] |
| Ceiling | 21,000 ft | [1][2][3][4][5] |
| Stall / landing | none found; 55 mph (est.) | below |
| Range | 920 mi at 115 mph with 1,598 lb of bombs; 400 mi with 3,143 lb | [2]; 920 mi [1][3][7], with 1,600 lb [4]; 644 km with 1,426 kg [5] |
| Endurance | none given; 8.0 h (est.) | 920 mi at 115 mph [2] |

- **Stall (est.):** its wing loading, 16,900 lb on 1,470 sq ft = 11.5 lb/sq ft, is almost the
  B-6A's (13,350 lb on 1,145 sq ft = 11.7 [17]), and the B-6A flies with 55 mph (est.).
- **Handling:** "easy to maintain, sturdy and agile"; one was looped at the 1935 Hendon display
  [8].

### Armament and crew

| | Value | Sources |
|---|---|---|
| Guns | 3 × .303 in Lewis: nose, dorsal, and a retractable ventral "dustbin" turret; the nose and dorsal positions open | [1][2][3][4] |
| Rate of fire | 700 rounds/min (the Lewis Mk III aircraft gun) | [9]; about 800 with the aircraft recoil booster, 500-600 for the ground gun [10] |
| Ammunition | 97-round drums | [9][10]; drums on pegs in the rear gunner's cockpit and the nose (Flight, 1933) [5]; how many: not found |
| Bombs | 2,500 lb | [1][7]; up to 3,500 lb [3][4][5]; 2,000 lb [3]'s data box |
| How carried | a central rack of ten bombs, 112 lb to 500 lb, in the thick centre section of the lower wing; more on racks under the lower wings (eight points) | [2]; [4][5] |
| Crew | 4: pilot, co-pilot/navigator, bomb aimer/air gunner, wireless operator/air gunner | [1]; 4 [2][7] |

- **The rear gunner** manned the dustbin but "normally sat in the mid-upper gun position" [2],
  so in practice the dorsal and ventral guns may have shared a man (open question 6).

## Colours: NIVO overall, no markings

The owner's decision (2026-12-04): the Heyford's period night-bomber scheme, with no national
markings.

- **NIVO dark grey-green overall:** "Standard Heyford finish: Nivo green overall" (Air-Britain
  [11]). NIVO (Night Invisible Varnish Orfordness) was the inter-war RAF night bombers' "dark
  grey-green overall finish", with a sheen, and the Heyford is one of the types listed [12]. About
  **RGB 64, 71, 53** (#404735; FS 34096) [12]. The photos show the one uniform dark finish all
  over: fuselage, wings, nacelles, struts, spats and tail [13][14].
- **Left off:** the red and blue roundels (six places), the white serials under the wings, the
  black serials on the rear fuselage and rudder, squadron badges and code letters, and the
  squadrons' coloured spat flashes [11].
- **Proposed model colours:** NIVO for everything painted, with a darker shade of it for the
  radiators; the game's dark for the struts and tyres (as on the B-6A); glass for the windscreen;
  leather for the heads; the game's red spinners (`kSpinnerColour`, its nose marker, not a period
  colour).
- **Not proposed: the late scheme.** By 1938 some Mk IIIs wore a disruptive two-tone camouflage
  (102 Sqn at Honington, 1938 [15]). From the Munich crisis the RAF's scheme was Dark Earth and
  Dark Green above, and night bombers' undersides and lower fuselage sides were black [16].

## Game values (proposed)

A new plane: `planes.cpp` had nothing for it, so every value was the owner's to approve. All
approved as proposed (Owner's decisions, above), the name as "Handley Page Heyford"; they are in
`planes.cpp` now.

| `PlaneType` field | Game today | Proposed | Source or how |
|---|---|---|---|
| `id`, `name` | none | `heyford`, "Handley Page Heyford IA" | #250 |
| `nation`, `role` | none | UK, Bomber | |
| `year` | none | 1933 | the type's service entry, November 1933 [1][2]; 1934 is the introduction year in [1]'s infobox (open question 2) |
| `top_mph` | none | 142 | [1][2][4][5] |
| `climb_fpm` | none | 700 | [3]; 655 average to 10,000 ft [1][7] |
| `stall_mph` | none | 55 (est.) | the B-6A's wing loading and value (above) |
| `turn_s` | none | 28 (est.) | the B-6A's 30 s (est.), at the same wing loading; a little quicker for its noted agility [8] |
| `endurance_h` | none | 8.0 (est.) | 920 mi at 115 mph [2] |
| `pitch_rate_deg_s` | none | 30 | every bomber's |
| `engines` | none | 2 | |
| `guns` | none | 3 × {Rifle, 700 rpm, 582 rounds (est.), `side_u` 0}: Nose, Dorsal, Ventral | [1][9]; six 97-round drums each (est.) |
| `bomb_lb`, `bombs` | none | 250, 10 | the 2,500 lb load [1], ten on the central rack [2]; #250's British 250 lb GP bomb |
| `engine_hp`, `wing_hp`, `fuselage_hp`, `tail_hp` | none | 45, 75, 120, 45 | the early bombers' (`planes.md`, Damage) |
| `model` | none | a new `ModelId::Heyford`, two cells wide like the other bombers | |
| `cruise_mph` | none | 115 | [2][5] |
| `size` | none | 2.0 | every bomber's; its span (57.7 u) is the B-6A's (58 u) |
| `raid_top_ft` | none | 12,000 | the early raiders' band, 8,000-12,000 ft (`flight.md`, Bombers); ceiling 21,000 ft [1] |
| `ceiling_ft`, `jet`, `secret`, `panel` | none | 0 (the game's), false, false, PreWar | as the other bombers |

**What the scale makes of them** (`planes.md`, The scale; `PlaneScale` defaults):

| | Game value |
|---|---|
| Top speed | 91 u/s |
| Cruise | 74 u/s |
| Best climb | 4.5 u/s |
| Stall | 35 u/s |
| Turn rate | 57°/s (a 6.3 s circle) |
| Dive limit | 146 u/s |
| Tank at full throttle | 2,133 s |

## The model's size

At 1.3 ft per u (`planes.md`, Model scale): **span 57.7 u, length 44.6 u**, wheels to the top of
the upper wing 13.1 u, and wheels to the fin tops 15.9 u (level). The B-6A is about 58 u across and
38 u long, the Do 23G 64 by 48. The block plan is in `R/reference.txt` and `R/reference.png`: the
origin is on the centreline at the middle of the length, with z 0 at the middle of the fuselage.

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above): the Mk IA, 1933, six
drums (582 rounds), 700 rounds/min, ten 250 lb bombs, three gunners, up to 12,000 ft, 28 s, the
dustbin lowered, NIVO as given (10: its lightened shade is pictured), the heads as `Cockpit`.

1. **The mark:** the Mk IA (recommended: its performance is published) or the Mk III (the most
   numerous; about 150 mph, est.)?
2. **The year:** 1933 (the Mk I's service entry, as in the roster) or 1934 (the introduction year
   in [1], when the Mk IA followed)?
3. **Ammunition:** no source gives how many drums each gun had; six 97-round drums (582
   rounds, est.) are proposed.
4. **Rate of fire:** 700 rounds/min [9], or about 800 [10]?
5. **Bomb load:** ten 250 lb (2,500 lb [1]); or six 250 lb, near the 1,600 lb carried for its
   full 920 mile range [2]; or the 3,500 lb maximum [3][4]?
6. **Gunners:** the dorsal and ventral guns may have been one man's [2]. Every bomber in the game
   has three gunners firing at once: keep three?
7. **Raid height:** up to 12,000 ft like the other early raiders, or up to 15,000 ft like the
   later ones (its ceiling is 21,000 ft and its best speed at 13,000 ft)?
8. **Turn time:** 28 s (est.), or the B-6A's 30 s?
9. **The dustbin:** drawn lowered, as in action and in the photos, or retracted?
10. **NIVO is very dark** (64, 71, 53): it may need a lighter shade to read over the farmland, as
    the Bf 109B's grey-green was chosen "clear of the fields". To check with shots in dispatch 2.
11. **Gunners' heads** are planned as `Cockpit` blocks and their gun rings as `Fuselage`, as on
    the B-6A (gunners aren't model parts).

## Sources

1. [Wikipedia: Handley Page Heyford](https://en.wikipedia.org/wiki/Handley_Page_Heyford) (Mk IA data from Thetford, *Aircraft of the Royal Air Force 1918-57*)
2. [HistoryOfWar: Handley Page Heyford](https://www.historyofwar.org/articles/weapons_heyford.html)
3. [Aviation History: The Handley Page Heyford](https://www.aviation-history.com/handleypage/heyford.htm)
4. [All-Aero: Handley Page HP.50 Heyford](https://all-aero.com/2025/01/13/handley-page-hp-50-heyford)
5. [Aviadejavu: Handley Page Heyford](https://aviadejavu.ru/Site/Crafts/Craft21858.htm) (extracts from Flight, 1933-1941, and Air-Britain Aeromilitaria)
6. [Flight, July 1933: Handley Page H.P.50 three-view with dimensions](https://aviadejavu.ru/Images6/FT/FT1933/07/25-1.jpg) (the drawing the reference is traced from)
7. [Military Factory: Handley Page Heyford](https://www.militaryfactory.com/aircraft/detail.php?aircraft_id=1479)
8. [RAF Museum: Not Quite Extinct, Handley Page Heyford](https://rafmuseum.org.uk/research/archive-exhibitions/not-quite-extinct/handley-page-heyford)
9. [British Empire: RAF Lewis Mk III machine gun](https://www.britishempire.co.uk/forces/rafarmaments/machineguns/rafmachinegunlewis3.htm)
10. [Wikipedia: Lewis gun](https://en.wikipedia.org/wiki/Lewis_gun)
11. [Air-Britain Aeromilitaria 1994: Heyford profiles and finish](https://aviadejavu.ru/Images6/MI/MI94-1/11-1.jpg)
12. [Wikipedia: NIVO](https://en.wikipedia.org/wiki/NIVO)
13. [IWM ATP 7352C: Heyford I K3489 (Wikimedia Commons)](https://commons.wikimedia.org/wiki/File:Inter_War_British_Aircraft_-_IWM_ATP_7352C.jpg)
14. [IWM H(AM) 197: a 99 Sqn Heyford in flight (Wikimedia Commons)](https://commons.wikimedia.org/wiki/File:Handley_Page_Heyford.jpg)
15. [IWM HU 58005: Heyford Mk III, 102 Sqn, Honington, 1938 (Wikimedia Commons)](https://commons.wikimedia.org/wiki/File:The_Royal_Air_Force_in_the_1930s_HU58005.jpg)
16. [Wikipedia: Aircraft camouflage](https://en.wikipedia.org/wiki/Aircraft_camouflage)
17. [Wikipedia: Keystone B-6](https://en.wikipedia.org/wiki/Keystone_B-6) (the B-6A's weight and wing area, for the stall estimate)
