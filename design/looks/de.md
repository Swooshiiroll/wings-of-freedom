# Germany's unlockable looks

Issue #290. Each fighter of the German line flies plain by default and has two more looks, picked by
the owner plane by plane (2026-12-09): an **Experte** look (the Ace look on German planes; unlocked
by kills in one sortie) and a **Tour Complete** look (unlocked by clearing a wave). The picks, the
research and the approved pictures are local, beside the repo, in
`WingsOfFreedom-references/paint/unlocks/` (`final-290.md`, `decisions-290.md`, `de.md`, `de/`) and
`WingsOfFreedom-references/insignia/` (`de.md`, `pics/insignia-<id>.png`). Code:
`src/core/looks_de.inc`; tests: `tests/test_looks_de.cpp` and the shared `tests/test_looks.cpp`.

## Rules

- **Paint only.** A look recolours the plain model's blocks or lays paint over them; no block of the
  airframe moves, and its hits, size and flight don't change.
- **Each look has its scheme's real spinner** (est. where no source names it): RLM 70, the standard
  propeller colour from 1937, unless the scheme had its own. Where the scheme had a coloured tip,
  the tip is a slice of paint over the spinner.
- **Each look wears its air force's insignia** of its year (`design/insignia.md`): the German types
  T3 (1939-43), T3 late (late 1943), T4 early (1943-44) and T4 late (late 1944-45), and the Legion
  Condor's Spanish Nationalist marks (T5). **Never a swastika:** a Balkenkreuz goes in its place,
  and no look carries the pre-war tail flag. The winter looks are painted round the markings.
- **Left off:** codes, numbers, emblems, kill bars, names and lettering.
- **Names** are in the owner's words, in capitals for the 3x5 letters, with no apostrophe ("KATHS",
  "HARTMANNS", "FRANZISKETS"); the year goes in the look's year, not its name (the first year of a
  span; a 1940-42 ID-mark look on a later plane takes that plane's year).

## Colours

| Colour | RGB | Source |
|---|---|---|
| RLM 04 yellow (the ID marks) | {232, 172, 32} | the line's |
| RLM 23 red (JG red, JV 44's undersides) | {176, 40, 36} | the line's |
| White (bands, tips, the Condor's rudders) | {236, 236, 232} | the game's |
| Black (the night fighter, the tulip, 12./JG 5's band) | {30, 30, 30} | the game's |
| RLM 22 black (the exhaust panel) | {30, 30, 28} | the line's |
| Winter white | {226, 228, 224} | est. |
| RLM 79 sand | {192, 158, 104} | est. |
| RLM 79 with an RLM 80 olive mottle | {151, 133, 86} | est. (79 with 35 % of 80) |
| RLM 78 | {150, 178, 196} | est. |
| RLM 24 blue | {40, 70, 140} | est. |
| Legion Condor green | {78, 98, 58} | est. |
| RLM 02, 63, 65, 70, 71, 74, 75, 76 and the mottles | as `core/fighter.cpp` | the plain looks' |

Places are in u, the model's frame (x to the right wingtip, y forward, z up; 1.3 ft per u).

## The looks

| Rank | Plane | Experte | Year | Tour Complete | Year |
|---|---|---|---|---|---|
| 1 | Ar 65E | (a) YELLOW COWL AND RUDDER | 1940 | N1 GLIDER TUG | 1942 |
| 2 | He 51B | (a) YELLOW COWL AND RUDDER | 1940 | (b2) LEGION CONDOR | 1937 |
| 3 | Bf 109B | N1 2.J/88 SPAIN | 1937 | (b2) LEGION CONDOR | 1937 |
| 4 | Bf 109E-3 | (c) YELLOW NOSE AND WINGTIPS | 1940 | N2 FRANZISKETS DESERT | 1941 |
| 5 | Bf 110C | N4 9./ZG 26 SICILY | 1941 | N3 NIGHT FIGHTER | 1940 |
| 6 | Bf 109F-4 | (d) YELLOW MOTOR-NOSE | 1941 | N2 KATHS WINTER F-4 | 1941 |
| 7 | Fw 190A-3 | (c) YELLOW COWLING | 1942 | N2 JG 54 WINTER WHITE | 1942 |
| 8 | Ju 87D | (d) EASTERN FRONT | 1942 | N1 WINTER WHITE | 1942 |
| 9 | Bf 109G-6 | (a) YELLOW NOSE AND RUDDER | 1943 | N3 HARTMANNS BLACK TULIP | 1945 |
| 10 | Fw 190A-8 | (a) YELLOW COWLING | 1944 | N3 12./JG 5 NORWAY | 1945 |
| 11 | Fw 190F-8 | (a) YELLOW COWLING | 1944 | N1 SG 2 WINTER, HUNGARY | 1944 |
| 12 | Fw 190D-9 | (a) YELLOW COWLING | 1944 | N1 JV 44 PARROT FLIGHT | 1945 |

### Arado Ar 65E (plain: RLM 02 all over, the 1933 tail flags, spinner RLM 02)

- **Experte (a) YELLOW COWL AND RUDDER, 1940:** the game's 1940-42 ID marks, which the schools'
  Ar 65s may have worn: the cowl (y 6.5 to 8.85) and both rudder pieces (behind the hinge, y -9.27)
  RLM 04. Spinner RLM 70 (est.). Insignia: T3, the 1940-41 set the schools' Ar 65s wore (est.):
  wide outlined fuselage crosses 1.0 m (2.52 u) at (±0.78, -2.80, 0.77); narrow outlined crosses
  1.0 m on top of the upper wing at (±9.08, 4.43); wide outlined 1.0 m under the lower wing at
  (±6.30, 2.45); a wide outlined cross 1.1 u on the fin ahead of the hinge, at (-8.42, 3.90).
- **Tour Complete N1 GLIDER TUG, 1942** (tentative: the finish is unknown): RLM 70 and 71 (est.) in a
  splinter over the RLM 02 (the wings swap at the tips, the tailplane one colour a side, the hump
  behind the cockpit 70), RLM 65 plates under the fuselage and both wings; an RLM 04 band round the
  rear fuselage, y -6.9 to -5.7 (1.2 u, est.), and RLM 04 under the lower wing's outer 1.5 u (x 10.0
  to 11.5, est.), the East's marks ordered on 24 September 1942. Spinner RLM 70 (est.). Insignia:
  T3 as (a). Sources: 1-72depot's Ar 65 history (Ergänzungs-Schleppgruppen 1 and 2, the Kuban,
  1942-43); WorldWarPhotos' Ar 65 gallery; Ghost Bombers' wartime notices on the East's markings.

### Heinkel He 51B (plain: RLM 02 all over, T2, spinner RLM 02)

- **Experte (a) YELLOW COWL AND RUDDER, 1940:** the cowl (y 6.5 to 9.35) and both rudder pieces
  (behind y -8.4) RLM 04. Spinner RLM 70 (est.). Insignia: T3 (est.): wide outlined fuselage crosses
  0.82 m (2.07 u) at the plain place (±0.93, -2.08, 0.50); narrow outlined 1.0 m on the upper wing at
  (±8.83, 4.05); wide outlined 0.8 m under the lower wing at (±5.93, 3.38); a wide outlined fin
  cross 1.1 u ahead of the hinge, at (-7.8, 2.9).
- **Tour Complete (b2) LEGION CONDOR, 1937** (est.: the green came in the field): green blotches
  {78, 98, 58} over RLM 02, two on each upper wing, one on each lower wing, one on each side of the
  fuselage (y 1.0 to 4.0), of the rear body (y -4.0 to -1.5) and of the fin (y -7.6 to -6.6), one on
  the fuselage top under the upper wing; the rudder and the wingtips (upper x 11 to 13.88, lower
  x 10 to 10.85) white. Spinner RLM 02 (est.). Insignia: T5, Spanish Nationalist, no German
  insignia (all est.): a black disc 0.8 m (2.02 u) on each side of the fuselage at the cross's place;
  black roundels with a white saltire 0.8 m on top of the upper wing and under the lower wing, at
  the plain cross places; a black saltire from corner to corner of the white rudder, its bars 0.4 u
  across. Source: he51b.md [I].

### Messerschmitt Bf 109B (plain: RLM 70/71 over 65, T2, spinner RLM 70)

- **Experte N1 2.J/88 SPAIN, 1937:** the B-2 of 2.J/88, 1937-38: the plain splinter; white wingtips,
  the outer 1.5 u (x 10.96 out, est.), top and bottom; the rudder (behind y -9.27) white; the black
  RLM 22 panel round the exhausts (y 6.5 to 9.35, z -0.4 to 0.35) each side. Spinner RLM 70 (est.).
  Insignia: T5: a black fuselage disc 0.65 m (1.64 u) at (±0.77, -2.46, 0.70); black roundels with
  a white saltire 1.0 m (2.52 u) on top of the wings at (±7.41, 3.90) and under them at (±6.70,
  3.87); the black saltire on the white rudder. Sources: Modeling Madness, Cutting Edge 48264 decals;
  bf109b.md [L].
- **Tour Complete (b2) LEGION CONDOR, 1937:** an early B-1: RLM 63 {162, 166, 154} on every upper
  surface (70's and 71's places), 65 below; the outer wing panels (x 11.8 to 12.46) white, top and
  bottom; the rudder white; the black exhaust panel. Spinner RLM 70 (est.). Insignia: T5 as N1.
  Source: bf109b.md [K].

### Messerschmitt Bf 109E-3 (plain: RLM 71/02 over 65, mottled sides, T3, spinner RLM 70)

- **Experte (c) YELLOW NOSE AND WINGTIPS, 1940** (mid-August 1940): the nose and cowling yellow all
  round from the firewall (y 6.42) to the spinner (10.02), the oil cooler too; the rudder (behind
  y -9.27) and its horn balance; the wingtips, top and bottom (every wing block from x 11.5 out).
  Spinner RLM 70 (est.). Insignia: as plain (T3).
- **Tour Complete N2 FRANZISKETS DESERT, 1941:** Franzisket's E-7 trop, Stab I./JG 27, Libya,
  June 1941, painted on the E-3's airframe (the E-7's filter and canopy don't change; paint only):
  RLM 79 sand above (the splinter's 71) mottled with RLM 80 olive (the splinter's 02, est.); RLM 78
  underneath and up the sides (65 and the mottle); the cowling yellow all round, the rudder and horn
  yellow; a white band round the rear fuselage, y -7.4 to -6.2 (1.2 u, est.). Spinner yellow (the
  source's "yellow engine cowling, spinner, and rudder"). Insignia: as plain (T3); the band is clear
  of the cross. Source: HyperScale, Eduard Bf 109E-7 trop review.

### Messerschmitt Bf 110C (plain: RLM 71/02 over 65, mottled sides, T3, spinners RLM 70)

- **Experte N4 9./ZG 26 SICILY, 1941:** 9./ZG 26, Trapani, spring 1941: RLM 74 and 75 (in 71's and
  02's places) over 76, the sides the 76 mottle; the whole nose yellow (the MG 17 bay, y 10.6 to
  15.29, all round); a white band round the rear fuselage, y -11.2 to -9.7 (1.5 u, est.); a yellow
  stripe across each rudder, z 1.2 to 1.8 (est.). Spinners RLM 70 (est.: not given). The rooster and
  ladybird emblems are left off. Insignia: as plain (T3; the crosses on the fins' outer faces).
  Sources: Eduard Info 07/2025 (Bf 110D-2 W.Nr. 3406); Modeling Madness, Superscale 48-877.
- **Tour Complete N3 NIGHT FIGHTER, 1940:** 1./NJG 3's L1+DH (Benghazi, May 1941) and NJG 1's
  first black Bf 110s (1940): black {30, 30, 30} all over (est.), every camouflage colour; a white
  band over the top half of the rear fuselage, y -10.4 to -8.9 (1.5 u, est.; the top 1.0 u of the
  body). Spinners RLM 70 with white tips, the Staffel colour, from y 12.3 (each spinner runs 11.62
  to 12.68; est.). Codes, the owl and the outlined letter are left off. Insignia: as plain, the
  standard crosses with their white (no source tones them down before 1942). Sources:
  Encyclopaedia Romana, L1+DH and G9+GA.

### Messerschmitt Bf 109F-4 (plain: RLM 74/75 over 76, mottled sides, T3, spinner RLM 70)

- **Experte (d) YELLOW MOTOR-NOSE, 1941:** the whole nose yellow (y 5.4 to the spinner), the oil
  cooler and the supercharger intake too, and the rudder (behind y -9.29). Spinner RLM 70 (est.).
  Insignia: as plain (T3).
- **Tour Complete N2 KATHS WINTER F-4, 1941:** Kath's F-4, Stab/JG 54, Staraya Russa, December 1941:
  winter white over the upper surfaces and the sides (74, 75 and the 76 mottle), painted round the
  markings; the East's marks yellow: a band round the rear body (y -7.0 to -5.7), the wingtips'
  undersides (x 10.6 out) and the rudder. The green heart is left off. Spinner RLM 70 (est.).
  Insignia: as plain (T3). Source: Eduard Info 10/2025 (W.Nr. 7243).

### Focke-Wulf Fw 190A-3 (plain: RLM 74/75 over 76 with 75 patches, T3, spinner RLM 70)

- **Experte (c) YELLOW COWLING, 1942:** the whole cowling and the rudder (behind y -9.62) yellow.
  Spinner RLM 70 (est.). Insignia: as plain (T3).
- **Tour Complete N2 JG 54 WINTER WHITE, 1942:** JG 54 "Grünherz", Leningrad front, winter 1942-43:
  winter white over the upper surfaces (74, 75, the side patches) and up the sides (the fuselage's
  76 coats white from 40 % of their height up, as paint over them), the fin and rudder white; the
  cowling's lower third and the undersides 76; painted round the markings; the East's marks yellow:
  a band round the rear fuselage, y -7.1 to -5.9 (1.2 u, est.), and the wingtips' undersides (the
  outer 1.5 u, x 11.7 out). The green heart is left off. Spinner RLM 70 (est.). Insignia: as plain
  (T3). Source: Modeling Madness, Luftwaffe winter camouflage part 1.

### Junkers Ju 87D (plain: RLM 70/71 over 65, T3, spinner RLM 70)

- **Experte (d) EASTERN FRONT, 1942:** the cowling yellow all round (y 6.9 to 12.45, the under-pan
  and the oil-cooler scoop too) and the rudder (behind y -12.3); a yellow band round the fuselage,
  y -8.4 to -7.6; yellow under the wingtips (x 15.5 out). Spinner RLM 70 (est.). Insignia: as plain
  (T3); the band is clear of the cross. Source: ju87d.md.
- **Tour Complete N1 WINTER WHITE, 1942:** white distemper over the 70/71 splinter everywhere (the
  fin, rudder, spats and gear legs too), 65 underneath, painted round the markings; the band and the
  wingtip undersides yellow, as (d). The worn green showing through is left off. Spinner RLM 70
  (est.). Insignia: as plain (T3). Source: Encyclopaedia Romana, Ju 87 camouflage ("Ikarin").

### Messerschmitt Bf 109G-6 (plain: RLM 74/75 over 76, mottled sides, T3 late, spinner RLM 70)

- **Experte (a) YELLOW NOSE AND RUDDER, 1943:** the whole nose yellow (y 5.4 to the spinner, the oil
  cooler and intake too) and the rudder, the MG 131 bulges left RLM 74. Spinner RLM 70 (est.).
  Insignia: as plain (T3 late).
- **Tour Complete N3 HARTMANNS BLACK TULIP, 1945:** I./JG 53, February 1945: the upper surfaces
  washable white (74 and 75; the mottled sides left); the nose behind the spinner black (y 8.2 to
  10.09) with pointed petals reaching back along the cowling to y 6.6, two a side and one on top
  (est.), outlined white (a white band y 7.9 to 8.2 and white petals 0.3 u bigger under the black).
  The chevrons are left off. Spinner RLM 70 (est.). Insignia: T4 late (est.): white angles alone on
  the fuselage (0.8 m) and the upper wings (1.0 m), black angles alone under the wings, a plain black
  fin cross (0.5 m), at the plain places. Sources: Eduard Info 04/2024 (Hartmann's Gustav);
  Falkeeins (his G-10's tulip "outlined in white").

### Focke-Wulf Fw 190A-8 (plain: RLM 74/75 over 76, T4 early, spinner RLM 70)

- **Experte (a) YELLOW COWLING, 1944:** the whole cowling (lip to firewall), the cheeks and the
  rudder (behind the tail cone's end) yellow. Spinner RLM 70 (est.). Insignia: as plain (T4 early).
- **Tour Complete N3 12./JG 5 NORWAY, 1945:** 12./JG 5, Herdla, spring 1945 (W.Nr. 350189): a Reich
  Defence band 0.9 m (2.27 u) round the rear fuselage (y -7.22 to -4.95), yellow forward (to
  y -6.085) and black behind; a blue RLM 24 ring round the cowling's lip, y 9.26 to 9.76 (0.5 u,
  est.). Spinner blue, RLM 24 (the source's "blue spinner, blue cowl ring"; the shade est.).
  Insignia: as plain (T4 early, est.). Source: Eduard Info 01/2026.

### Focke-Wulf Fw 190F-8 (plain: the A-8's camouflage, T4 early, spinner RLM 70)

- **Experte (a) YELLOW COWLING, 1944:** the whole cowling (lip y 9.73 to firewall 6.75), the cheeks
  and the rudder yellow. Spinner RLM 70 (est.). Insignia: as plain (T4 early).
- **Tour Complete N1 SG 2 WINTER, HUNGARY, 1944:** Stab I./SG 2, Hungary, winter 1944-45: the 74/75
  upper surfaces overpainted white, painted round the markings; the 1944 East's yellow marks (est.):
  the cowling below z -0.5 (its lower chamfer), a 40 cm band round the rear fuselage (y -7.25 to
  -6.25) and the wingtips' undersides (the tip panels, x 11.7 out). Spinner RLM 70 (est.).
  Insignia: as plain (T4 early). Source: Eduard Info 03/2026.

### Focke-Wulf Fw 190D-9 (plain: RLM 81/82 over 76, T4 late, spinner RLM 70)

- **Experte (a) YELLOW COWLING, 1944:** the cowling from the radiator's lip to the firewall, the
  starboard scoop and the rudder yellow. Spinner RLM 70 (est.). Insignia: as plain (T4 late).
- **Tour Complete N1 JV 44 PARROT FLIGHT, 1945:** JV 44's "Papageienstaffel", Munich-Riem,
  April-May 1945: the plain 81/82 above; red over the whole lower surfaces (the wings' undersides,
  plates under the body, the cowling and the tailplanes), with uneven white stripes across them,
  0.5-1 u wide and 1-2 u apart (est.), six under each wing, different on the two, and four round the
  belly (y 2.0-2.8, -1.4 to -0.6, -4.6 to -3.9, -7.4 to -6.8). Reads only banked. Spinner RLM 70,
  its front half yellow (the source's "spinner front yellow"; how far, est.). Insignia: as plain
  (T4 late), the black underwing angles over the red and white (unsourced, est.). Sources: Eduard
  Info 07/2024 (Red Doras); Modeling Madness, building the Papagei Staffel.

## How they were built

The paint is the approved drafts' (`paint/unlocks/de/looks-de.cpp`), ported to the game's looks
with these changes, none of which shows at the game's sizes:

- **The Fw 190A-3's winter sides:** the draft cut each fuselage 76 coat in two at 40 % of its
  height; here the upper part is a paint block 0.02 u proud over the whole coat.
- **The spinner tips** (the Bf 110C's night look, the D-9's JV 44): the draft cut each spinner in
  two; here the spinner stays whole in its hub colour and the tip is a slice of paint 0.01 u proud
  over it (a pixel or so larger at some poses).
- **The spinners** are no longer the game's red: each look sets its own, as the insignia pictures
  approved them.
- **The insignia** are built with `core/insignia`'s marks at the approved pictures' places; the
  Legion Condor's rudder saltire is cut to the rudder (measured on the model behind the hinge), as
  the pictures' draft cut it.

Names (owner, 2026-12-10): no years in any look's name (the Hangar shows the year beside it); the P-38F's Ace is MARGE, R.I. BONG; the Bf 109E-3's Tour Complete is FRANZISKETS DESERT. Where a name was only a year and a word, it says what the marks are: the Typhoon's 1943 marks are RECOGNITION MARKS, the June 1944 stripes INVASION STRIPES (the Tempest's INVASION STRIPES, YELLOW EDGES).
