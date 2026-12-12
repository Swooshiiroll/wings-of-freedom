# The US line's unlockable looks

Issue #290 (with #294's insignia). Every US fighter flies plain by default and has two looks to earn
in it: an **Ace** look (kills in one sortie) and a **Tour Complete** look (a wave cleared in one
run). The owner picked each one plane by plane (2026-12-08/09) from the pictured looks, and
approved each look's spinner and insignia in the #294 pictures.

- **Code:** `src/core/looks_us.inc` (included by `core/fighter.cpp`). **Tests:**
  `tests/test_looks_us.cpp`, and the shared checks in `tests/test_looks.cpp`.
- **Paint only.** A look recolours the plain airframe's blocks and adds paint blocks; it never
  moves, adds or removes structure, so it changes no hit zone, size, wreck or damage diagram.
- **Each look's real spinner** (or hub), and **its real national insignia** for its air force and
  year (`design/insignia.md`), laid over the look's paint. Foreign looks wear their own air force's:
  the AVG's Chinese sun, and the RAF's dull 1938-45 set for No. 112 Squadron's Kittyhawk and the
  Fleet Air Arm's Hellcat.
- **No lettering, codes, serials, nose art, kill tallies or squadron emblems.**
- **Names** are in capitals for the 3x5 letters (no apostrophes or ampersands), at most 32
  characters; the year is the scheme's.
- **Where the looks came from:** the approved pictures and their draft code,
  `Documents\WingsOfFreedom-references\paint\unlocks\us\` (`looks-us.cpp`, `paint-<id>.png`, the
  research in `paint\unlocks\us.md`), and the insignia pictures
  `insignia\pics\insignia-<id>.png` (`insignia-us.cpp`, `insignia\us.md`). The owner's picks:
  `paint\unlocks\final-290.md` and `decisions-290.md`. Colours are screen estimates (est.) unless a
  source is named.

## The looks

| Rank | Plane | Ace | Tour Complete |
|---|---|---|---|
| 1 | P-12E | 6TH PURSUIT SQN (1934) | NAVY F4B-4, VF-3B (1934) |
| 2 | P-26A | 34TH ATTACK SQN (1935) | AIR CORPS BLUE/YELLOW (1934) |
| 3 | P-36A | 20TH PG COMMANDER (1938) | PEARL HARBOR (1941) |
| 4 | P-40B | FLYING TIGERS (1942) | WHITE BANDS, LIFTED OLIVE DRAB (1941) |
| 5 | P-40E | ALEUTIAN TIGERS (1942) | NO. 112 SQN KITTYHAWK (1942) |
| 6 | F4F-4 | TRI-COLOUR (1943) | PRE-WAR YELLOW WINGS, VF-4 (1940) |
| 7 | P-38F | MARGE, R.I. BONG (1944) | F-5A PHOTO LIGHTNING (1943) |
| 8 | P-47D | 348TH FG, NEW GUINEA (1943) | ETO WHITE BANDS (1943) |
| 9 | F6F-3 | FAA HELLCAT I, 800 SQN (1944) | GLOSSY SEA BLUE (1945) |
| 10 | P-51B | RED TAILS P-51C (1944) | 4TH FG NATURAL METAL (1944) |
| 11 | F4U-1D | VMF-312 CHECKERBOARDS (1945) | WHITE BANDS ON TRI-COLOUR (1944) |
| 12 | P-51D | INVASION STRIPES (1944) | RED TAILS (1944) |

## Colours

The game's own, as the plain looks use them: olive drab (pre-war) {92, 98, 56} and its ring
{70, 76, 44}; chrome yellow {224, 182, 46}; bare and natural metal {182, 186, 192}; the 1934 Air
Corps blue {44, 82, 148} (est., the B-10B's); olive drab {81, 76, 64} (FS 34087) over neutral grey
{112, 120, 127} (FS 36173); the red {196, 36, 40} and white {236, 236, 232} of the game's marks;
Dark Earth {116, 95, 70}, Dark Green {72, 72, 55} and Sky {187, 201, 165} (BS 381C 450, 641, 210);
the Navy's Blue Gray {99, 125, 139}, Light Gray {176, 174, 170}, Sea Blue {58, 64, 72},
Intermediate Blue {100, 112, 129}, Insignia White {236, 232, 224} and Glossy Sea Blue {30, 42, 62}.

The looks' own (all est. but the lifted olive drab): black {30, 30, 30} (outlines, checks, the
Navy's hub), the stripes' black {34, 34, 32} and the P-51D's {32, 32, 32}; olive drab lifted to FS
34088 {101, 94, 76}; Middle Stone {176, 142, 86} and Azure Blue {104, 138, 176}; Ranger's willow
green {96, 140, 90}; Synthetic Haze {88, 112, 150} above and {132, 156, 184} below; Extra Dark Sea
Grey {72, 82, 92} and Dark Slate Grey {78, 90, 76}.

The insignia's (`core/insignia.hpp`): the US Insignia Blue {54, 56, 72}, Red {155, 10, 24} and
White {241, 234, 238} (China's sun in the same blue and white); the RAF's dull set, red
{131, 62, 51}, white {236, 236, 232}, blue {18, 48, 87}, yellow {253, 168, 0}.

Sizes in inches are the insignia's (the blue disc, or the roundel's outside); places are in the
model's u (x to the right wingtip, y forward, z up, 1.3 ft per u). "As plain" is the plain look's
set (`design/insignia.md`).

## P-12E

**Ace: 6TH PURSUIT SQN (1934).** The 6th Pursuit Squadron, 18th Pursuit Group, Wheeler Field,
Hawaii, as the Air Force Museum's 31-559 wears it (look b).
- **Paint:** the Townend ring red with a white trim at its back (y 5.83-5.97); a red flash along
  each fuselage side from the ring back to y -1.36, z 0.55-1.05, edged white (z 0.45-1.15); red
  wheel discs. On the plain olive drab and chrome yellow.
- **Spinner:** a bare-metal hub {182, 186, 192}.
- **Insignia:** as plain (type A 36 in over and under both wings, the coarse Army rudder stripes).
- **Year:** 31-559 served with the 6th from 29 December 1933 to November 1939; 1934, its first full
  year there.
- **Sources:** `design/planes/p12e.md` [6][11]; Davis-Monthan Register's 31-559 page quoting Joe
  Baugher (dmairfield.org/airplanes/31_559, from a search summary); the NMUSAF fact sheet (Hawaii
  to November 1939).

**Tour Complete: NAVY F4B-4, VF-3B (1934).** The P-12E's Navy twin, VF-3B, USS Langley, 1934, a
section leader's (look N2).
- **Paint:** fuselage, struts, gear, tail and lower wing silver {182, 186, 192}; the upper wing's top
  chrome yellow, its underside a silver plate; the whole Townend ring red; a red band behind the
  cockpit (y -1.8 to -3.0, est.) edged black 0.3 u each side, over the headrest too; a red chevron
  edged black on the top wing, its point forward on the middle line (y 3.6), each arm back to
  x 3.6, y 1.6 (est.).
- **Spinner:** a bare-metal hub.
- **Insignia:** the Navy's 1934 set: type A 36 in over and under both wings in the plain places, no
  rudder stripes, no "U.S. NAVY".
- **Sources:** ModelingMadness, Starfighter Decals 72-145 (VF-3B 3-F-1, 1934); Cybermodeler, US Navy
  pre-war colours; `insignia\us.md` (P-12E N2).

## P-26A

**Ace: 34TH ATTACK SQN (1935).** The 34th Attack Squadron, 17th Attack Group, March Field (look b).
- **Paint:** the fin white with a black {34, 34, 32} leading edge; the ring black with white
  chamfers; a white fuselage flash edged black (y 7.2 to 0.6, z 0.1-0.75); white-fronted wheel
  pants with a black band; black along the tailplanes' trailing edges (0.45 u deep). The
  Thunderbird disc is left off.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain.
- **Year:** the 17th Pursuit Group became the 17th Attack Group in March 1935; its P-26As wore these
  marks at March Field that summer, before they left the group in October 1935.
- **Sources:** `design/planes/p26a.md` [5][11][12]; airhistory.net, 34th Attack Squadron, March
  Field; iModeler, Peashooters of the 17th Pursuit Group (summer 1935; from a search summary).

**Tour Complete: AIR CORPS BLUE/YELLOW (1934).** The Air Corps standard approved in February
1934 (look N1).
- **Paint:** fuselage, Townend ring and wheel pants blue {44, 82, 148} (est.); the wings and tail
  chrome yellow.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain.
- **Sources:** War History, USAAF Blue and Yellow Period; `design/planes/p26a.md` [12].

## P-36A

**Ace: 20TH PG COMMANDER (1938).** The 20th Pursuit Group's commander, Barksdale Field, 1938-39
(look N1).
- **Paint:** natural metal; the cowl in three 0.7 u rings, red (y 7.92-8.62), yellow (7.22-7.92) and
  blue (6.52-7.22) (layout est.); three 0.8 u command bands, red, yellow and blue, round the rear
  fuselage and its spine from y -4.4 back (est.); the black anti-glare panel.
- **Spinner:** natural metal {182, 186, 192}.
- **Insignia:** as plain (type A, the rudder stripes).
- **Year:** 1938, the first of its two years.
- **Sources:** HyperScale, Yellow Wings 32-016 ("red, yellow and blue squadron command bands");
  `design/planes/p36a.md` [11].

**Tour Complete: PEARL HARBOR (1941).** Wheeler Field, 7 December 1941 (look N2).
- **Paint:** the Army's 1941 camouflage: olive drab above, neutral grey underneath (bellies under
  the fuselage, the cowling's lower chamfer, plates under the wings and tailplanes, the wheel
  bulges); no marks.
- **Spinner:** olive drab {81, 76, 64} (est., the camouflage).
- **Insignia:** the Army's camouflage set of 1941: type A 30 in on both fuselage sides (y -3.83,
  z 0.76), the upper left and lower right wing (x 10.06, y 3.38); no rudder stripes.
- **Sources:** NMUSAF, Lt. Philip Rasmussen and his P-36A; WIX forum, Pearl Harbor P-36 colours
  (secondary); `insignia\us.md` (P-36A N2).

## P-40B

**Ace: FLYING TIGERS (1942).** The AVG's 3rd Squadron "Hell's Angels", Burma (the Hawk 81-A-2, the
P-40B/C's export twin; look N1).
- **Paint:** Dark Earth in the olive drab's place with Dark Green patches (the nose above the
  exhausts' foot, the rear fuselage y -2.8 to -5.6, the fin's top, the left tailplane, across the
  wings; pattern est.); light grey {176, 174, 170} underneath (est.); the shark mouth on the chin
  and nose (black lips, red mouth, two white teeth above and one below, coarse; no eye); a red band
  round the rear fuselage, y -6.6 to -7.8 (place est.).
- **Spinner:** Dark Green {72, 72, 55} (est.).
- **Insignia:** China's blue sky and white sun, 35 in (est.), over and under both wings at the US
  star's station (x 9.96, y 2.75); no fuselage roundel, no rudder stripes.
- **Year:** 1942 (the 3rd Squadron's P-40s of 1941-42; the source pictures R.T. Smith's in 1942).
- **Sources:** HistoryNet, R.T. Smith's shark-mouthed P-40; iModeler, AVG colours; ww2aircraft.net,
  AVG Hawk 81-A-2 colours.

**Tour Complete: WHITE BANDS, LIFTED OLIVE DRAB (1941).** The US white ID bands with the olive drab
lifted (look c, kept as a look by the owner).
- **Paint:** olive drab lifted to FS 34088 {101, 94, 76}; white bands: round the nose and over the
  chin's front (y 9.3 to the spinner), across the fin and rudder (z 1.985-3.185, in two pieces), and
  over and under each tailplane half (x 2.17-3.37).
- **Spinner:** the lifted olive drab (est.).
- **Insignia:** as plain (the 1941 set, type A 35 in).
- **Sources:** `design/planes/p40b.md` [16] (FS 34088), and its ID bands.

## P-40E

**Ace: ALEUTIAN TIGERS (1942).** The 11th Fighter Squadron, Alaska (look N2).
- **Paint:** olive drab over neutral grey; a yellow tiger head over the chin and the lower nose from
  the spinner back to y 6.2, with three slanting black stripes (0.45 u); the dark intake left open
  as its mouth. The face is too small to draw.
- **Spinner:** olive drab (est.).
- **Insignia:** type D, the star alone (the campaign began in June 1942), in plain's places.
- **Sources:** National WWII Museum, A different kind of tiger; 1000aircraftphotos, Ray Crupi
  collection; ModelingMadness, Hasegawa P-40E Aleutian Tiger.

**Tour Complete: NO. 112 SQN KITTYHAWK (1942).** No. 112 Squadron RAF, Kittyhawk I, February 1942
(look N1).
- **Paint:** the desert scheme: Middle Stone in the olive drab's place, Dark Earth patches (the nose
  above z -0.3 from y 6.0, the rear fuselage y -2.6 to -5.4, the fin's top, the left tailplane,
  across the wings), Azure Blue underneath; the shark mouth on the chin (black lips, red middle,
  white teeth, no eyes).
- **Spinner:** red {196, 36, 40}, the Desert Air Force's recognition red (est. for the Kittyhawk).
- **Insignia:** the RAF's day-fighter set of August 1940 to June 1942, in the dull colours: A1 35 in
  on both fuselage sides, low behind the wing (y -2.6, z -0.6, est.); B 50 in over both wings
  (est.: not found); A 50 in under both wings (x 9.97, y 2.81); the 27 x 24 in fin flash in three
  8 in stripes, red forward, its rear edge on the hinge (y -10.06) and its base on the fuselage's
  top line (z 1.3).
- **Sources:** IPMS Stockholm, Camouflage and markings of No. 112 Squadron, part 1; Wikipedia, Royal
  Air Force roundels; `insignia\uk.md`.

## F4F-4

**Ace: TRI-COLOUR (1943).** The Navy's three-tone scheme from 1 February 1943, F4F-4 / FM-1
(look N2).
- **Paint:** Sea Blue on the tops of the wings and tailplanes and over the fuselage's top (above
  z 1.6); Intermediate Blue on the fuselage's sides and the fin; Insignia White underneath.
- **Spinner:** a bare-metal hub.
- **Insignia:** the February 1943 layout, type F (the star and bar, blue border) by the 1943 rule:
  both fuselage sides 35 in, the upper left and lower right wing 40 in.
- **Sources:** `design/planes/f4f4.md` [11]; `design/planes/f6f3.md`; `insignia\us.md`.

**Tour Complete: PRE-WAR YELLOW WINGS, VF-4 (1940).** VF-4 (VF-41 from 1941), USS Ranger, an F4F-3,
a section leader's (look N1).
- **Paint:** fuselage and the wings' undersides silver; the wings' tops chrome yellow; fin, rudder
  and tailplanes Ranger's willow green (est.); the cowling red and a red band behind the cockpit,
  y -3.0 to -4.2 (section colour proposed red, place est.). The chevron is left off (about 1 px).
- **Spinner:** a bare-metal hub.
- **Insignia:** type A, the Navy's before February 1941: 50 in over and under both wings
  (x 10.36, y 3.32), and the Neutrality Patrol's 30 in on both sides of the forward fuselage
  (y 3.0, z 0.0, est.), at its real place under the wing's root, where it hardly shows (owner).
- **Sources:** Large Scale Planes, Trumpeter F4F-3; Cybermodeler, US Navy pre-war colours;
  ww2aircraft.net, Navy identification colours (secondary).

## P-38F

**Ace: MARGE, R.I. BONG (1944).** Richard Bong's Marge, P-38J-15 42-103993 (look N2).
- **Paint:** natural metal all over; red on the gondola's nose cone (y 13.0 to the tip), the
  wingtips (outboard of x 18.53, top and under) and the fins' and rudders' round tops (above z 3.9).
  Nose art and kill flags left off.
- **Spinners:** red.
- **Insignia:** type F (the star and bar, blue border) in plain's places: each boom's outboard side
  25 in, the upper left and lower right wing 30 in.
- **Sources:** Pacific Wrecks, P-38J 42-103993 Marge ("a red nose cone, propeller spinners,
  wingtips, and tail tips"); MPR News, Marge found (2024).

**Tour Complete: F-5A PHOTO LIGHTNING (1943).** The photo Lightning in Synthetic Haze (look N1).
- **Paint:** haze blue overall, {88, 112, 150} in the olive drab's places, {132, 156, 184} in the
  grey's (est.). No marks.
- **Spinners:** the upper haze {88, 112, 150} (est., sprayed with the rest).
- **Insignia:** as plain (type D, spring 1943).
- **Sources:** AFMC, Olive Drab, Haze Blue and Jet Black; ww2aircraft.net, P-38 haze paint.

## P-47D

**Ace: 348TH FG, NEW GUINEA (1943).** The 348th Fighter Group, late 1943, Neel Kearby's group (look
N3).
- **Paint:** olive drab over grey; the whole tail white (fin, rudder, both tailplanes, top and
  under); white wing leading edges 0.6 u deep, top and under, root to tip.
- **Spinner:** olive drab (est.).
- **Insignia:** as plain (type F).
- **Sources:** IPMS Stockholm, William Dunham's Thunderbolts; Wikipedia, Neel E. Kearby.

**Tour Complete: ETO WHITE BANDS (1943).** VIII Fighter Command's ID bands of 1943 (look a).
- **Paint:** white: the 24 in nose band (y 10.69 to the cowl's front, round the cowl and its chin),
  the fin band (z 2.61-3.81), the tailplane bands (x 3.44-4.64).
- **Spinner:** olive drab (est.).
- **Insignia:** as plain.
- **Sources:** `design/planes/p47d.md` and `p40b.md` (the ETO bands).

## F6F-3

**Ace: FAA HELLCAT I, 800 SQN (1944).** The Fleet Air Arm's 800 Squadron, HMS Emperor, Operation
Dragoon, August-September 1944 (look N1).
- **Paint:** the Temperate Sea Scheme: Extra Dark Sea Grey in the Sea Blue's and Intermediate
  Blue's places, Dark Slate Grey patches (the cowl and nose above z 0.3, the rear fuselage y -2.3
  to -6.3, the fin's top, the left tailplane, across the wings); Sky underneath (open: Sky or Beige
  Green); invasion stripes, three white and two black, 18 in each, round the rear fuselage from
  y -2.4 and round each outer wing from x 5.0 (est.), top and under.
- **Spinner:** a bare-metal hub (est.).
- **Insignia:** the RAF's 1942-45 set in the dull colours, at plain's places: C1 36 in on both
  fuselage sides, B 45 in over both wings (est.), C 32 in under both wings, the 24 in square fin
  flash (11-2-11 in) with its rear edge on the rudder hinge (y -11.2, est.) and its base on the
  fuselage's top line (z 0.5).
- **Sources:** iModeler, Invasion stripes, Hellcat Mk I (JV131); historyofwar, 800 NAS; FineScale
  forum, Royal Navy Hellcat camouflage (secondary); Wikipedia, Royal Air Force roundels.

**Tour Complete: GLOSSY SEA BLUE (1945).** The Navy's overall scheme of 1944-45, as on the F6F-5
(look N2).
- **Paint:** Glossy Sea Blue {30, 42, 62} overall. No marks.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain (type F, the border kept, by the book).
- **Sources:** `design/planes/f4u1d.md` (Glossy Sea Blue).

## P-51B

**Ace: RED TAILS P-51C (1944).** The 332nd Fighter Group's 100th FS, Ramitelli, summer 1944 (look
N5).
- **Paint:** olive drab over grey; red on a 12 in nose band (y 9.89 to the spinner, over the
  carburettor intake), the tail feathers and the wingtips (outboard of x 13.6); a yellow band round
  each wing about 6 ft in from the tip, x 9.0-10.2 (the 15th Air Force's, est.).
- **Spinner:** red.
- **Insignia:** as plain.
- **Sources:** CAF Rise Above, Where the Red Tails came from; worldwarphotos, P-51C Stinky II.

**Tour Complete: 4TH FG NATURAL METAL (1944).** The 4th Fighter Group, late 1944 (look N6).
- **Paint:** natural metal, with an olive drab anti-glare panel from the windscreen (y 3.94) forward,
  down to z 0.55 (est.); the red nose band widened to 24 in in December 1944 (y 9.12 to the
  spinner).
- **Spinner:** red.
- **Insignia:** as plain.
- **Sources:** American Air Museum, 44-13779.

## F4U-1D

**Ace: VMF-312 CHECKERBOARDS (1945).** Kadena, Okinawa, April 1945 (look N1).
- **Paint:** Glossy Sea Blue; red and white checks (colours est.) in 1.2 u squares: two rows round
  the cowling from its lip back (y 11.25 to 8.85), three levels up each side, and over the rudder
  (aft of y -8.55).
- **Spinner:** the Navy's black hub {30, 30, 30}.
- **Insignia:** as plain.
- **Sources:** Naval Aviation Resource Center, VMF-312; Wikipedia, VMFA-312.

**Tour Complete: WHITE BANDS ON TRI-COLOUR (1944).** The white ID bands on the tri-colour (look a2,
kept as a look by the owner).
- **Paint:** the tri-colour as the model builds it (Sea Blue above z 1.0, Insignia White below
  z -1.2 and under the inner wing, Intermediate Blue between and under the outer panels); white
  bands: the 24 in nose band (y 9.71 to the lip), the fin band (z 3.76-4.96), the tailplane bands
  (x 3.69-4.89).
- **Spinner:** the black hub.
- **Insignia:** as plain.
- **Sources:** `design/planes/f4u1d.md` [19][20] (the tri-colour).

## P-51D

**Ace: INVASION STRIPES (1944).** The invasion stripes of June 1944 (look b2).
- **Paint:** five 18 in stripes, white, black {32, 32, 32}, white, black, white, round the rear
  fuselage and the scoop from y -1.80 back, and round each wing from x 2.30 (est.), top and under.
- **Spinner:** natural metal (est.).
- **Insignia:** as plain; the upper wing's star and bar lie over the stripes' outer edge, as in the
  approved picture.
- **Sources:** `design/planes/p51d.md` [16].

**Tour Complete: RED TAILS (1944).** The 332nd Fighter Group, 15th Air Force, Italy (look N2).
- **Paint:** natural metal; the whole tail red (fin, rudder, both tailplanes, top and under); a red
  1.2 u nose band behind the spinner (y 9.56 to the front, est.); a yellow band round each wing
  about 6 ft in from the tip, x 9.0-10.2 (est.).
- **Spinner:** red.
- **Insignia:** as plain.
- **Year:** 1944 (red tails on the P-51s from July 1944).
- **Sources:** CAF Rise Above, Where the Red Tails came from; worldwarphotos, P-51C Stinky II;
  SimOutHouse forum (the 15th Air Force's bands; secondary).

## Against the approved pictures

The paint is the approved draft code, unchanged but for how it reaches the model (each spinner by
its `Block::spinner` mark; the Corsair's tri-colour recoloured onto the plain airframe block by
block). The differences:

- **The RAF blue** on the P-40E's and F6F-3's roundels and fin flashes is the owner's one RAF blue
  {18, 48, 87} (#294), a little darker than the US pictures' {46, 60, 90}.
- **The insignia are laid by `core/insignia`** (#294), not the pictures' draft layer, and baked by
  the current baker (thin blocks kept, #300): edges differ by a pixel here and there, on the plain
  looks as on these.

Names (owner, 2026-12-10): no years in any look's name (the Hangar shows the year beside it); the P-38F's Ace is MARGE, R.I. BONG; the Bf 109E-3's Tour Complete is FRANZISKETS DESERT. Where a name was only a year and a word, it says what the marks are: the Typhoon's 1943 marks are RECOGNITION MARKS, the June 1944 stripes INVASION STRIPES (the Tempest's INVASION STRIPES, YELLOW EDGES).
