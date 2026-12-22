# The Japan line's unlockable looks

**Status: approved by the contributor's reviewer, 2026-12-22; the owner's confirmation pending.**
**Built,** 2026-12-22 (As built, below). What the review decided is under Decisions, and what only the owner can
settle is under Left for the owner.

Two looks for each of Japan's twelve fighters: an **Ace** look (kills in one sortie) and a **Tour Complete** look
(a wave cleared in one run), as `design/paint_unlocks.md` sets them out. The plain looks, their
colours and their marks are in `design/planes/<id>.md` and `design/insignia.md`.

- **Code:** `src/core/looks_jp.inc`, with tests in `tests/test_looks_jp.cpp` and
  the shared checks in `tests/test_looks.cpp`.
- **Paint only.** A look recolours the plain airframe's blocks and adds paint blocks; it never
  moves, adds or removes structure.
- **Real schemes only.** Every look is a documented aircraft or unit scheme of that type. Where the
  source shows a close variant, the look says so.
- **Each look's real spinner** (or hub), and **its real national insignia** for its service and
  year.
- **No lettering, codes, serials, nose art, kill tallies or squadron emblems**, no slogans, and no
  special-attack units' aircraft. Several real schemes lose their tail mark to this rule: each look
  says what is left off.
- **Names** are in capitals for the 3x5 letters (no apostrophes or ampersands), at most 32
  characters, with no year in the name; the year is the scheme's. **A pilot is named only where a
  source gives that pilot these very marks**; otherwise the name is the unit's or the ship's.
- **Sources in brackets** ([1], [2]...) are listed at the end. Most are photo captions and decal
  makers' painting guides; the sheets themselves were seen as pictures on review pages, not bought.
  Reference pictures stay outside the repo.

## The looks

| Rank | Plane | Ace | Tour Complete |
|---|---|---|---|
| 1 | A2N3 | KAGA CAMOUFLAGE, CHINA (1937) | KAGA LEADER, RED BAND (1937) |
| 2 | Ki-10-II | 2ND DAITAI, T. KATO (1938) | YELLOW BANDS, MANCHURIA (1939) |
| 3 | A5M4 | SORYU BLACK BANDS (1940) | TRAINER ORANGE (1944) |
| 4 | Ki-27b | 11TH SENTAI, K. SHIMADA (1939) | 77TH SENTAI CAMOUFLAGE (1941) |
| 5 | A6M2 | 12TH KOKUTAI, M. SUZUKI (1941) | JUNYO FIELD CAMOUFLAGE (1943) |
| 6 | Ki-43-I | 50TH SENTAI LEADER, BURMA (1943) | LIGHT BLUE, CAPE GLOUCESTER (1943) |
| 7 | Ki-45 KAI | 4TH SENTAI, OZUKI (1944) | 27TH SENTAI NIGHT BROWN (1944) |
| 8 | Ki-44-II | 85TH SENTAI, Y. WAKAMATSU (1943) | 246TH SENTAI, OSAKA (1944) |
| 9 | Ki-61-I | 68TH SENTAI, NEW BRITAIN (1943) | 18TH TRAINING UNIT, JAVA (1944) |
| 10 | A6M5 | 203RD KOKUTAI, K. OKAJIMA (1945) | 352ND KOKUTAI, OMURA (1945) |
| 11 | Ki-84-I | 22ND SENTAI, J. IWAHASHI (1944) | 1ST SENTAI YELLOW TAIL (1945) |
| 12 | N1K2-J | 343RD KOKUTAI, N. KANNO (1945) | PROTOTYPE ORANGE (1944) |

What each reads as at about 60 px, and how sure its scheme is:

| Plane | Plain | Ace | Sure | Tour Complete | Sure |
|---|---|---|---|---|---|
| A2N3 | silver, red fin | green and brown | medium | silver, red band, whole tail red | medium |
| Ki-10-II | grey-green | grey-green, red band and nose | medium | dark green, yellow bands | medium-high |
| A5M4 | silver, red tail | black and white rear body, black legs | high | orange, black cowl | high |
| Ki-27b | grey-green | red nose, red band, white flash | medium-high | green, brown and black | medium-high |
| A6M2 | olive-grey | two blue bands | medium-high | green speckle over grey | medium-high |
| Ki-43-I | bare metal | dark green, white tail edges and band, blue nose | medium-high | light blue, red tail edges | medium |
| Ki-45 KAI | grey-green | green mottle, white panels | medium | dark brown | high |
| Ki-44-II | bare metal | green mottle, red band | high | bare metal, red fin, yellow nose | high |
| Ki-61-I | bare metal | rough green, wide white band | high | dark green all over | high |
| A6M5 | green over grey | three yellow slashes behind the disc | medium-low | two white bands across the tail | medium-high |
| Ki-84-I | olive brown | green and brown mottle over metal | medium | yellow tail and sweep | medium |
| N1K2-J | green over metal | two yellow slashes | high | orange, black nose top | medium-high |

## Colours

The game's own, as the plain looks use them (`core/models_jp.inc`): Navy silver {191, 194, 194};
Army grey-green {177, 196, 177}; bare metal {182, 186, 192}; Zero olive-grey {144, 136, 111}; Navy
green {70, 77, 68}; Navy grey {139, 136, 127}; Army dark green {50, 63, 51} (Munsell 10GY 2.5/2, a
Ki-43 relic); Ki-84 olive brown {89, 84, 75}; Ki-84 spinner green {83, 86, 64}; black {65, 65, 64};
propeller brown {79, 58, 53}; red-brown {74, 65, 63} (chip 3-1).

The marks' own: hinomaru red {172, 58, 59} (chip 5-1), also every painted red here unless a look
says otherwise; white {236, 236, 232}; orange-yellow {222, 127, 50} (chip 4-1), for the leading-edge
identification strips and the orange aircraft.

The looks' own, **all est.** (screen estimates; no chip was found):

| Colour | RGB | Used on |
|---|---|---|
| China green | {64, 80, 60} | A2N3 Ace |
| China brown | {104, 74, 54} | A2N3 Ace |
| band yellow | {224, 182, 46}, the game's chrome yellow | Ki-10, Ki-27, A6M2, Ki-44, A6M5, Ki-84, N1K2 |
| band blue | {44, 82, 148}, the game's 1934 blue | A6M2 Ace, Ki-43 Ace |
| Army green, 1941 | {64, 74, 54} | Ki-27 Tour |
| Army brown, 1941 | {112, 82, 56} | Ki-27 Tour |
| light blue | {126, 156, 184} | Ki-43 Tour |
| night brown | {88, 66, 52} | Ki-45 Tour |
| mottle brown | {98, 78, 58} | Ki-84 Ace |

Places are in the model's u (x to the right wingtip, y forward, z up, 1.3 ft per u), measured from
the blocks in `core/models_jp.inc`; positions read off a profile or photo are to about 0.3 u,
**est.** "As plain" is the plain look's insignia set. "Bordered" is a red disc with a 75 mm (0.19 u)
white ring, the size given as red in outside. The yellow leading edges are 0.5 u deep strips on both
wings, top and under, as `design/planes/ki61.md` and `a6m5.md` place them.

**Mottles.** A blotch under 0.5 u across disappears in the sprite, so mottles are drawn coarser than
life: irregular patches 0.7-1.4 u long and 0.5-0.8 u wide, elongated and at mixed angles, at the
cover each look gives. They go on the body's sides and top, the fin and the wings' and tailplanes'
tops, each patch at its own fixed place so the plane looks the same in every pose.

## A2N3

**Ace: KAGA CAMOUFLAGE, CHINA (1937).** The carrier Kaga's fighters in the camouflage put on for the
fighting at Shanghai, August 1937. On 16 August six of Kaga's A2Ns under Lt. Chikamasa Igarashi
fought over Kiangwan, and Akio Matsuba, later an ace of 18, shared his first victory there.
- **Paint:** the body, fin, rudder and upper surfaces in China green and China brown in large
  hard-edged patches; the body's underside, both wings' undersides and the tailplane's underside
  silver. On each side, from the nose: the ring green, its lowest third silver; green y 6.3 to 4.2;
  brown 4.2 to 1.3; green 1.3 to -2.0; brown -2.0 to -4.8; green to the tail, with the whole fin and
  rudder. Each joint leans about 1 u, its top aft. On both wings' tops, brown patches on
  green, measured at y 3: x 0 to 2.4, 4.6 to 7.0 and 9.2 to the tip, each edge moving 0.35 u
  outboard for every 1 u forward (est.: no source shows the tops). The tailplane's top is green. Struts black as
  plain; wheel discs brown.
- **Spinner:** a bare-metal hub {182, 186, 192}.
- **Insignia:** as plain (1.77 u on the body, 2.5 over, 2.2 under, no borders).
- **Sources:** [1] (R-105, Kaga, China, August 1937); [2] (the 16 August fight and Matsuba).
- **How sure:** medium. One profile; the date and unit fit the written history. That Matsuba flew
  this exact aircraft isn't claimed, so the name is the ship's.
- **Rejected:** Hokoku-60, silver with a red fin and rudder: it's the plain look.

**Tour Complete: KAGA LEADER, RED BAND (1937).** A leader's silver aircraft aboard Kaga in Japanese
waters, May 1937, before the camouflage.
- **Paint:** the plain silver, black ring and struts. The fin red; the rudder red with a white
  upright band down its front, y -6.4 to -7.05, over its whole height; **the whole tailplane red**,
  top and under; a red band right round the rear body, y -3.65 to -4.75; the body behind the ring
  dark grey {65, 65, 64}, y 6.3 to 5.3.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain.
- **Sources:** [1] (three of Kaga's aircraft, May 1937, all with the band and the red tailplane; the
  white rudder band is the leader's); [3], a 1937 photo of Kaga's deck: the aircraft in front has a
  dark tail and tailplane and a pale upright band in the tail.
- **How sure:** medium. The profile matches the photo's tail; the photo hides the body band.
- **Rejected:** carrier Ryujo, 1935-36 [1]: the band without the white rudder band, closer to plain.
- **Against plain:** told apart in seven of eight headings in the test render. The red tailplane
  carries it, so it must be red right across; the wide band helps from the side.

## Ki-10-II

**Ace: 2ND DAITAI, T. KATO (1938).** Captain Tateo Kato's aircraft when he led the 1st Chutai of the
2nd Hiko Daitai in north China, 1937-38: the Army's best-known fighter leader of the China war.
- **Paint:** the plain grey-green all over; one red band right round the rear body, y -1.3 to -2.5
  (drawn 0.35 u wider than the profiles' est. 0.85 u: at that width it was one pixel);
  the wheel discs red. The tail character and the row of victory marks are left off.
- **Spinner:** red.
- **Insignia:** as plain (2.2 u over, 2.0 under, none on the body).
- **Sources:** [4] (two profiles of the same aircraft); [5] (ICM's Ki-10-II kit of Kato's aircraft:
  its paint list has Insignia Red and no yellow).
- **How sure:** medium. The band, the spinner and the layout agree in both profiles; **the colour
  doesn't**: one is red-orange, as the kit's paint list suggests, the other yellow. Red also keeps
  it apart from the Tour look's yellow bands.
- **Rejected:** spats with red fronts, on both profiles: the model has bare wheels, so only the
  discs are coloured.

**Tour Complete: YELLOW BANDS, MANCHURIA (1939).** A dark green Type 95 of a unit in Manchuria,
1939, from a line of them in a wartime photo.
- **Paint:** Army dark green over the body, fin, upper wing top and lower wing and tailplane tops;
  undersides, struts and the whole rudder grey-green. Three yellow bands right round the rear body,
  each 0.4 u wide: y -1.6 to -2.0, -2.45 to -2.85, -3.3 to -3.7; one white band y -4.8 to -5.4.
- **Spinner:** band yellow.
- **Insignia:** as plain on the wings; on the body a bordered disc, 1.45 in 1.85 u, at y 0.45, z 0.
- **Sources:** [4] (the profile); [6], a photo of the line: dark aircraft, a white-ringed disc and
  four pale bands.
- **How sure:** medium-high for the shapes, medium for yellow. The photo is of the earlier
  **Ki-10-I**, which looks the same at game size.
- **Rejected:** a silver Kumagaya school aircraft [7]: too near plain.

## A5M4

**Ace: SORYU BLACK BANDS (1940).** A flight commander's A5M4 of the carrier Soryu's fighter group,
1939-40. Older drawings and kits call it W-102, the aircraft of PO1c Matsuo Hagiri, an ace of 13.
- **Paint:** the plain silver, black cowl and red tail. A thin black line round the body at y 1.85,
  0.12 u wide; white from there back to the red; a black band right round, y -0.25 to -2.15; a
  second black band leaning back, y -3.3 to -4.5 at the bottom and -4.2 to -5.7 at the top (1.2-1.5
  u wide), ending where the red tail starts. Spine and headrest take the same bands. Legs and spats
  black. On each wing top a red stripe 0.6 u wide with a thin yellow edge, slanting from x 1.4, y
  6.2 to x 5.0, y 2.2.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain (1.77 u on the body, inside the white; 2.25 on the wings).
- **Sources:** [8] (Lifelike 48-053 no. 2, from photos: "flight commander's A5M4 from the Soryu
  Group in 1940", its wing stripe shown); [9] (FAOW 27: W-102, Hagiri, Soryu, 1938-39); [10] (the
  profile as W-102); [11] (Fujimi 72041).
- **How sure:** high for the paint. **The pilot is disputed:** the 2018 sheet, the best researched,
  gives these bands to W-100 (its last digit queried) and draws Hagiri's W-102 with one thin red
  band. So the name is the ship's.
- **Rejected:** the Akagi commander's aircraft, late 1939, with the same layout in red and white
  [8]: a good spare, but red bands beside a red tail blur at 60 px.

**Tour Complete: TRAINER ORANGE (1944).** An A5M4 that ended its days as a trainer with the
Kasumigaura Kokutai, January 1944, in the Navy's overall orange-yellow.
- **Paint:** everything orange-yellow {222, 127, 50}: body, wings top and under, whole tail, legs
  and spats. Cowl black. No red tail.
- **Spinner:** a bare-metal hub.
- **Insignia:** bordered discs in all six places: body 1.77 in 2.15 u, wings 2.25 in 2.63, places as
  plain.
- **Sources:** [8] (no. 12); [10] (the same aircraft); [12] (the two-seat A5M4-K at Omura, overall
  orange-yellow).
- **How sure:** high. The colour's shade is the Navy's chip.
- **Rejected:** the 13th Kokutai's brown and green of 1938 [10]: too near the A2N3's Ace.

## Ki-27b

**Ace: 11TH SENTAI, K. SHIMADA (1939).** Captain Kenji Shimada, leader of the 1st Chutai, 11th
Sentai, at Nomonhan in the summer of 1939: 27 victories, killed on 15 September, the day before the
ceasefire.
- **Paint:** the plain grey-green. The cowl's front ring red, y 8.54 to 7.7; a red band right round
  the rear body, y -4.1 to -4.9; the 11th Sentai's lightning flash in white across fin and rudder on
  both sides, from the fin's front at z 1.3 up to the rudder's back at z 3.2, about 0.7 u wide with
  one step in the middle. The row of stars is left off.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain (2.4 u on the wings, none on the body).
- **Sources:** [13] (Lifelike 48-057 no. 3, from photos, May 1939); [14] (the 11th's flash, white
  for the 1st Chutai; chutai leaders' bands; his aircraft is one of two known from photos with
  victory marks); [15] (FAOW 29, June 1939).
- **How sure:** medium-high. **Two versions exist:** an older profile [16] has no red on the cowl, a
  white body band, and red legs and spats. The 2020 sheet is used; it cites its photo.
- **Rejected:** that older version. The white flash on pale grey is faint, so the red cowl ring and
  band carry the look; the ring is required.

**Tour Complete: 77TH SENTAI CAMOUFLAGE (1941).** The 3rd Chutai of the 77th Sentai, which fought
over Burma from December 1941.
- **Paint:** the body's sides and top, the fin and rudder, and the wing and tailplane tops in Army
  green, Army brown and black {65, 65, 64}, in wavy upright patches 1.2-2.5 u wide; undersides, legs
  and spats grey-green. On the wing and tailplane tops (est.), from the middle outwards: black to x
  2.0, green to 4.4, brown to 6.2, black to 8.2, green to 10.6, brown to 12.4, black to the tip, the
  joints waving about 0.5 u. On the sides from the nose: black over the cowl to y 6.2, green to 4.4,
  brown to 3.0, green to 0.8, brown to -0.4, black to -3.0, then green to the tail. A yellow band
  right round, y -3.1 to -3.8; a white band, y -3.95 to -4.25. Two level yellow stripes across fin
  and rudder, z 2.25-2.65 and 1.0-1.3; the arrow mark between them is left off.
- **Spinner:** a bare-metal hub.
- **Insignia:** as plain.
- **Sources:** [13] (no. 7: "dark green, green, and brown on the upper surfaces", Mingaladon,
  December 1941); [17] (Lifelike 48-058 no. 7: the 24th Sentai's aircraft in the same three colours,
  Philippines, December 1941).
- **How sure:** medium-high for the side; the wing tops' pattern is est. Mingaladon was still
  British in December 1941, so the sheet's place or month is wrong; the name leaves the place out.
- **Rejected:** Sgt. Susumu Kajinami, 246th Sentai, January 1943 [15][16][18]: a red cowl running
  into a red side flash, a white panel and blue bands. The brightest Ki-27 of all, but it shares a
  red nose with the Ace and white panels with the Ki-45's Ace. The best spare.

## A6M2

**Ace: 12TH KOKUTAI, M. SUZUKI (1941).** Lieutenant Minoru Suzuki, 12th Kokutai, Hankow, May 1941:
credited with 8 victories.
- **Paint:** the plain olive-grey and black cowl; two blue bands right round the rear body, y -2.3
  to -2.9 and -3.45 to -4.05; two level yellow stripes across fin and rudder on both sides, z
  2.5-2.85 and 1.9-2.25. The rows of victory marks on the fin are left off.
- **Spinner:** bare metal {182, 186, 192}.
- **Insignia:** as plain (2.27 u on the wings, 1.89 on the body, no borders).
- **Sources:** [19] (Lifelike 48-063 no. 11, "Type 11 of Lt. Minoru Suzuki of 12 Kokutai based at
  Hankou AB in May 1941"); [20] (Hobby Master HA8806: the pilot, 1941, 8 victories; from a search
  summary).
- **How sure:** medium-high. It's a **Model 11**, not the game's Model 21: the differences (no
  folding wingtips, no arrester hook) don't show. The sources disagree on the tail number, which
  isn't drawn.
- **Rejected:** Saburo Sakai's V-128, Tainan Kokutai, August 1942: the most famous Zero, but its
  marks are thin slashes under a pixel wide, and their colour is argued over (Eduard paints blue
  from Sakai's own memory and lists black and yellow as rivals [21]). Tetsuzo Iwamoto's EII-102,
  Zuikaku, December 1941: two white bands, faint on pale grey.

**Tour Complete: JUNYO FIELD CAMOUFLAGE (1943).** A Model 21 of the carrier Junyo's fighter group
ashore at Buin, Bougainville, April 1943, its grey dabbed over with green in the field.
- **Paint:** Navy green blotches at about 60% cover over the plain olive-grey, on the body's sides
  and top above a line at z -0.7 (dropping forward, rising to z 0 at the tail), the whole fin and
  rudder, and the wing and tailplane tops. Undersides plain. Cowl black. Yellow leading edges, x 1.6
  to 7.05.
- **Spinner:** bare metal.
- **Insignia:** as plain (no borders).
- **Sources:** [22] (Lifelike 48-064 no. 12); [23] (48-065 no. 16: the 251st Kokutai's green net
  over grey, Rabaul, May 1943, "possible camouflage scheme").
- **How sure:** medium-high for the side; the wing tops est. from the 251st's.
- **Rejected:** the 251st's bolder net: a Model 22, and the sheet itself calls its pattern possible
  only. Dark green over orange, Tsukuba Kokutai, 1944 [19]: too near the A6M5.

## Ki-43-I

**Ace: 50TH SENTAI LEADER, BURMA (1943).** The aircraft of the 50th Sentai's commander, Major
Tadashi Ishikawa, Toungoo, Burma, January 1943. The white tail and band marked the commander.
- **Paint:** Army dark green over the body's sides and top above z -0.75, fin, and wing and
  tailplane tops with the ailerons; undersides bare metal; the black anti-glare panel. The **whole
  rudder** (y -9.6 back) and **both elevators** (y -9.35 back), top and under, white. A broad white
  band round the green part of the rear body, y -5.4 to -6.6. The unit's lightning flash in band
  blue on each side, in two bolts: an upright one on the fin, a wedge from the fin's top (z 3.6,
  about y -8.6 to -9.6) narrowing to y -7.9 to -8.4 at z 0.1; and a low one from there forward along
  the body, over the white band, 0.55 u deep at y -8.1, z 0.4 narrowing to a point at y -3.2, z
  -0.55 (places est.). Yellow leading edges, x 1.3 to 5.6. The flash's thin white edge and the
  spinner's thin white ring are left off: under a pixel.
- **Spinner:** band blue.
- **Insignia:** as plain on the wings (2.8 u, no borders); on the body a plain disc 1.9 u at y -1.7,
  z 0.
- **Sources:** [24] (Lifelike 48-041 no. 3, with its text: "two splendid photos", white rudder and
  elevators, "a broad white band ... to indicate Commander's machine", yellow inner leading edges,
  spinner and flash "medium blue").
- **How sure:** medium-high. The sheet works from two photos, which weren't seen for this document;
  the blue is its reading of black and white. The sheet says the aircraft "is claimed to be" his and
  doesn't find him in the aces' list, so the name says leader and leaves him out.
- **Rejected:** Sergeant Satoru Anabuki, 3rd Chutai, 50th Sentai, the same month [24][25]: the
  famous ace, 30 victories, but [24] says **no photo is known**, and in the test render his dark
  green with a thin white flash was close to the Ki-61's Tour. The spare, if a named ace matters
  more: dark green over metal, a white flash from the rudder at z 1.9 down to y -3.2, a white band y
  -6.5 to -6.9, a dark green spinner. Lt. Col. Tateo Kato's 64th Sentai aircraft: he's already on
  the Ki-10.

**Tour Complete: LIGHT BLUE, CAPE GLOUCESTER (1943).** Ki-43-I no. 776, found when US Marines took
Cape Gloucester airfield, New Britain, at the end of December 1943, and described by Allied
intelligence.
- **Paint:** light blue on the body's sides and top, fin, wing and tailplane tops; undersides bare
  metal; the **rudder and both elevators red**, top and under. Ailerons light blue. No bands or
  flashes. The black anti-glare panel as plain (est.).
- **Spinner:** bare metal (est.).
- **Insignia:** as plain (2.8 u on the wings, none on the body).
- **Sources:** [26]: the crash report, "Light blue upper. Unpainted, lower", red rudder and
  elevators and no other unit marks; Allied Air Forces SWPA Intelligence Summary 218, 21 June 1944,
  two Type 1 fighters "painted BLUE ... with unpainted under surfaces". [14] and [26]: the 1st
  Sentai coloured its rudders and elevators by chutai.
- **How sure:** medium. Two wartime reports, which is better than any drawing, but no colour photo:
  the known one is black and white and can't show blue, and the shade is a guess.
- **Rejected:** Major Kinshiro Takeda, commander of the 1st Sentai, Hanoi, October 1942 [24]: white
  slashes on the wings, yellow elevators, a white spinner, three known photos. The
  boldest Ki-43 in the test render, and the spare if blue is refused, though a second dark green
  one.

## Ki-45 KAI

**Ace: 4TH SENTAI, OZUKI (1944).** The 4th Sentai at Ozuki, western Japan, which met the B-29s from
their first raid on Japan. Isamu Kashiide, its best-known interceptor pilot, flew a green-blotched
Ki-45 like this one; 7 bombers are generally accepted as his.
- **Paint:** the plain grey-green with Army dark green blotches at about 45% cover on the body's
  sides and top, the fin and rudder, the engine cowls' and nacelles' tops, and the wing and
  tailplane tops, wrapping 0.4 u round the leading edges. White home-defence panels: right round the
  body, y -4.4 to -6.7, and round each wing, x 9.6 to 13.6 (est.), under the discs. Three thin white
  bands round the rear body, each 0.3 u: y -7.35, -7.95, -8.6. Yellow leading edges from the body to
  x 9.0, broken by the engines. The tail mark is left off.
- **Spinner:** propeller brown {79, 58, 53}, both.
- **Insignia:** as plain on the wings (3.3 u, now on white); on the body a plain disc 1.9 u at y
  -5.55, z 0.2, on the panel.
- **Sources:** [27] (FAOW 21, p. 6: Kashiide's aircraft, "grey with green splotches", wrapping the
  leading edge); [28] (a 4th Sentai profile, with the panel and the three bands); [29] (his record;
  from a search summary).
- **How sure:** medium. The camouflage is his aircraft's by caption; the panel and bands are his
  unit's, from a profile that doesn't name him. No source shows both on his aircraft, so the name is
  the unit's.
- **Rejected:** Totaro Ito, 5th Sentai, November 1944: 13 victories, overall dark green [27]. A
  better score but another plain dark green.

**Tour Complete: 27TH SENTAI NIGHT BROWN (1944).** The 27th Sentai in the Philippines, August to
December 1944, its aircraft painted brown all over for night work.
- **Paint:** night brown over the whole aircraft, undersides, engines and tail too. One white band
  right round, y -7.05 to -7.65. Yellow leading edges as the Ace. The red tail mark is left off.
- **Spinner:** red-brown {74, 65, 63}, both.
- **Insignia:** bordered: body 1.65 in 2.03 u at y -5.9, z 0.2; wing tops 3.3 in 3.68; wing
  undersides 3.3 plain. Places as plain.
- **Sources:** [27] (p. 7: "overall brown camouflage was applied for night fighting duties"); [30]
  (Aeromaster 48-168, "overall dark brown", 27th Sentai, 2nd Chutai, end of 1944); [28] (a profile
  with grey-green undersides).
- **How sure:** high for brown, medium for its shade and for brown undersides: two sources against
  one.
- **Rejected:** the 53rd Sentai's black [28]: nothing else supports black, and its slash is the mark
  of the unit's ramming flight.

## Ki-44-II

**Ace: 85TH SENTAI, Y. WAKAMATSU (1943).** Captain Yukiyoshi Wakamatsu, leader of the 2nd Chutai,
85th Sentai, Nanking, China, 1943: the unit's top ace, with 18 or more victories, all fighters.
- **Paint:** Army dark green over bare metal at about 65% cover, in long, nearly joined wavy lines,
  on the body's sides and top, the cowl, fin and rudder and the wing tops; **the tailplanes left
  grey-green**; undersides bare metal; the black anti-glare panel. A red band right round the rear
  body, y -4.4 to -5.5, edged white 0.15 u each side (position est.). Yellow leading edges, x 1.3 to
  5.0. The tail mark is left off.
- **Spinner:** red (he was known as the "Red Dharma" leader).
- **Insignia:** bordered: body 2.15 in 2.53 u at y -2.8, z 0; wing tops 2.75 in 3.13; undersides
  2.75 plain. Places as plain.
- **Sources:** [31] (FAOW 16, pp. 6, 40 and 79: the pattern, the tailplanes in primer, the leader's
  wide band, red with white trim for the 2nd Chutai); [32] (a mottled profile in the same style,
  Akeno school).
- **How sure:** high for the camouflage and band, medium for the red spinner.
- **Rejected:** his overall dark green aircraft with the same band [31]: less to see.

**Tour Complete: 246TH SENTAI, OSAKA (1944).** The 3rd Chutai of the 246th Sentai at Taisho
airfield, the air defence of Osaka, in the red the unit had carried since its Ki-27 days.
- **Paint:** the plain bare metal, grey-green control surfaces and black anti-glare panel. The
  **whole fin red** (the rudder stays grey-green); the cowl flaps red, y 7.15 to 7.7 right round; a
  red band round the rear body, y -5.2 to -5.9; the undercarriage doors red where they show. Yellow
  leading edges. The disc badge on the tail is left off.
- **Spinner:** band yellow, the 3rd Chutai's colour.
- **Insignia:** as plain (no borders).
- **Sources:** [31] (p. 49: "cowl flaps, landing gear covers, rear portion of the fuselage and
  vertical fin painted in red. The spinner is in yellow"; p. 79: the bands and flaps common to all
  its planes); [32] (the same aircraft drawn with those parts yellow).
- **How sure:** high: a photo caption in the standard reference. The profile's yellow is the rival
  reading.
- **Rejected:** brown with a red fin stripe, Clark Field, 1945 [32]: too near the Ki-45's brown.
  White home-defence panels: some of the unit's aircraft had them, but these captions don't mention
  them.

## Ki-61-I

**Ace: 68TH SENTAI, NEW BRITAIN (1943).** Ki-61 no. 263, 2nd Chutai, 68th Sentai, found almost whole
at Cape Gloucester, New Britain, at the end of December 1943. Most accounts give it to Captain Shogo
Takeuchi, 16 victories; one gives it to another ace.
- **Paint:** Army dark green sprayed roughly over bare metal at about 75% cover, near solid on the
  rear body and tail, thinner on the nose, with short pale gaps; wing and tailplane tops the same;
  undersides bare metal. **A wide white band right round behind the cockpit**, y -0.1 to -1.5, edged
  dark red 0.15 u each side, rough. A thin white band behind the disc, y -5.6 to -5.95. Yellow
  leading edges, x 1.3 to 5.5. The tail mark and the bird under the cockpit are left off.
- **Spinner:** propeller brown {79, 58, 53}.
- **Insignia:** bordered: body 1.9 in 2.28 u at y -3.8, z 0.35; wing tops 2.3 in 2.68; undersides
  2.3 plain. Places as plain.
- **Sources:** [33] (US National Archives photos of the aircraft: the bands and the bordered disc
  are read off them); [34] (no. 263, Takeuchi's; from a search summary); [35] (FAOW 17 calls a 2nd
  Chutai aircraft in its book the commander's).
- **How sure:** high for the paint, from photos; the edging's red is by caption. **The pilot is
  disputed:** [33] gives it to Lt. Yoshimitsu Tarui, also an ace, of the same chutai. So
  the name is the unit's.
- **Rejected:** Major Teruhiko Kobayashi, 244th Sentai, 1945: well known and striking, but the red
  tails belong to that unit's ramming flight.

**Tour Complete: 18TH TRAINING UNIT, JAVA (1944).** The 18th Rensei Hikotai, an operational training
unit formed in Java in October 1944, photographed at Malang that winter.
- **Paint:** Army dark green over the **whole** aircraft, undersides, radiator and control surfaces
  too. A white band right round the rear body, y -5.6 to -6.2 (place est.). Yellow leading edges. No
  anti-glare panel. The white and red tail mark is a drawn "18", so it's left off.
- **Spinner:** propeller brown.
- **Insignia:** bordered, as the Ace.
- **Sources:** [36] (a translation of the FAOW 17 caption, p. 81: "The fuselage is painted overall
  deep green, fuselage's Hinomaru has a white frame", with a white band at the rear; and the unit's
  history from Bueschel).
- **How sure:** high for the body, medium for green undersides, which the caption doesn't mention.
  The aircraft is a **Ki-61-I Tei**, its nose 0.5 u longer: it looks the same at game size.
- **Rejected:** the 18th Sentai's red rays over a bare-metal tail, early 1945 [37]: the best-looking
  Hien, but a writer in [36] believes that mark was the unit's ramming flight's. The Chinese Air
  Force's captured Ki-61, 1945 [38]: no line has a captured aircraft yet, so it would need a
  decision.

## A6M5

**Ace: 203RD KOKUTAI, K. OKAJIMA (1945).** Lieutenant Commander Kiyokuma Okajima, 203rd Kokutai,
Kasanohara, southern Kyushu, summer 1945. He had flown fighters since the China war.
- **Paint:** the plain Navy green over grey and black cowl. **Three yellow slashes** round the rear
  body behind the disc, in band yellow, each 0.5 u wide, tops forward: their front edges at the top
  (z 1.2) y -2.45, -3.35 and -4.25, at the bottom (z -1.3) y -3.55, -4.45 and -5.35. Yellow leading
  edges, x 1.6 to 7.05. The tail number is left off.
- **Spinner:** the plain Navy green {70, 77, 68}.
- **Insignia:** **no white borders**: body 2.02 u, wings 2.95 over and under, places as plain. The
  body's is drawn so on the sheet; the wing tops' is est. from it.
- **Sources:** [22] (Lifelike 48-064 no. 4, "Type 52 hei of Lt. Com. Kiyokuma Okajima of 203 Kokutai
  at Kasanohara AB in the summer of 1945", its profile seen); [9] (Okajima in China with the 12th
  Kokutai).
- **How sure:** medium-low: one careful sheet, and no photo was found. It's a **Type 52 Hei**, whose
  extra guns don't show at game size.
- **Rejected:** Tetsuzo Iwamoto, 253rd Kokutai, Truk, February 1944: a far more famous ace, but his
  white slashes are on one sheet [39], the more careful one draws him **without** them [40], and no
  photo or unit record of them was found. Without them he's the plain look. The 203rd Kokutai at
  Omura, April 1945 [23] (no. 13): two white slashes, a ringed disc and a red spinner. **The spare**,
  if three yellow slashes are too near the N1K2's two. A 302nd Kokutai night fighter, Atsugi, 1945
  [54] (no. 1): one red slash edged white and a red spinner, lost on dark green in the test render.
  Sadaaki Akamatsu's and Takeo Tanimizu's: no bands, so they look plain.

**Tour Complete: 352ND KOKUTAI, OMURA (1945).** The Zero squadron of the 352nd Kokutai, formed in
August 1944 to defend Sasebo, Nagasaki and Omura against the B-29s: aircraft 352-177, March 1945,
probably Lieutenant Nao Sugisaki's, who led the squadron and was killed in the air on 31 March.
- **Paint:** the plain Navy green over grey and black cowl. **Two level white bands** right across
  fin and rudder on both sides, z 2.5 to 3.1 and 1.1 to 1.7. Yellow leading edges, x 1.6 to 7.05.
  The tail number between the bands is left off.
- **Spinner:** the plain Navy green {70, 77, 68}.
- **Insignia:** as plain (bordered on the body and over the wings, plain under).
- **Sources:** [54] (Lifelike 48-066 no. 3, "Type 52 hei from 352 Kokutai at Omura AB in March
  1945", its profile seen: the bands, the ringed disc, the green spinner); [53] (Eduard's text on
  352-177, its likely pilot and the unit's work).
- **How sure:** medium-high: two makers draw this aircraft, and the unit's history is written down.
  The bands' height is est. from the profile. Eduard says a Nakajima-built Zero's spinner left the
  factory in bare metal and units often repainted it green or brown; the sheet's green is used. Also
  a Type 52 Hei.
- **Not a special-attack aircraft:** Eduard's kit is about those units, but its text says the 352nd
  "was not assigned to provide its own aircraft or pilots" for such attacks; it flew escort.
- **Rejected:** the white surrender aircraft with green crosses, Rabaul to Jacquinot Bay, 18
  September 1945 [41][42][43]: the best documented Zero of all and the easiest to tell apart, but it
  isn't a fighting scheme, a disarmed aircraft being handed over is an odd prize for clearing a
  wave, no line has one, and it needs a mark `core/insignia` doesn't have. The Genzan Kokutai's green
  over orange: those aircraft went to special-attack units. A captured Zero in bare metal and US
  marks: no precedent, and thin evidence for its finish.

## Ki-84-I

**Ace: 22ND SENTAI, J. IWAHASHI (1944).** Major Jozo Iwahashi, who tested the Ki-84 and took the
first unit to fly it, the 22nd Sentai, to Hankow in August 1944. About 20 victories; killed at Xi'an
on 21 September.
- **Paint:** Army dark green and mottle brown patches over **bare metal**, about 50% green and 25%
  brown, on the body's sides and top, fin and rudder and the wing and tailplane tops; undersides
  bare metal. Yellow leading edges, x 1.9 to 7.0 (est.). The unit's tail emblem is left off.
- **Spinner:** the plain dark green {83, 86, 64}.
- **Insignia:** as plain (bordered on the body and over the wings, plain under).
- **Sources:** [44] (US reports and Akimoto: "green and brown in madara (mottled) pattern with
  silver bottom"; the unit's history); [45] (Lifelike 48-031 no. 1, a mottled Ki-84 in the same
  style); [46] (a mottled 22nd Sentai profile).
- **How sure:** medium. The colours are written down, in the note on the aircraft Iwahashi died in;
  the pattern is est.
- **Rejected:** Captain Wakamatsu's last aircraft, 85th Sentai, December 1944 [45]: red band and
  spinner, but the sheet says no photo exists, and he's on the Ki-44.

**Tour Complete: 1ST SENTAI YELLOW TAIL (1945).** The 3rd Chutai of the 1st Sentai, in the
Philippines at the turn of 1944-45. The unit had told its chutais apart by coloured tails since the
1930s.
- **Paint:** the plain olive brown over warm grey. In yellow on both sides: the **whole rudder**; a
  strip 0.7 u wide along the fin's front edge and top; and a sweep along the body, from a point at y
  -3.3, z 1.2 just behind the disc, widening down and back to the full depth of the rear body at y
  -10.8. The fin's middle stays olive. Yellow leading edges.
- **Spinner:** band yellow.
- **Insignia:** as plain. The badge drawn inside the disc is left off.
- **Sources:** [47] (Aeromaster 48-623: "this yellow-tailed 'Frank'. Yellow is also on the
  spinner"); [14] (the unit's coloured tails).
- **How sure:** medium. One sheet, in line with the unit's habit, though [14] gives the 3rd Chutai
  green in 1939. The guide's dark green upper surfaces are drawn here in the plain look's olive
  brown, which `design/planes/ki84.md` holds is the right colour.
- **Rejected:** the 29th Sentai headquarters' blue sweep and spinner with a white band, Formosa,
  1945 [48]: the same shape in blue, on three sheets, so better sourced, but blue on dark olive is
  hard to see at 60 px. Bare metal with red tail slashes, 73rd Sentai, late 1944 [48]: also good,
  and the furthest from plain.

## N1K2-J

**Ace: 343RD KOKUTAI, N. KANNO (1945).** Lieutenant Naoshi Kanno, leader of the 301st Hikotai, 343rd
Kokutai, the Navy's picked fighter unit, Matsuyama and Kanoya, spring 1945.
- **Paint:** the plain Navy green over bare metal. Two yellow slashes round the body ahead of the
  disc, each 0.6 u wide, tops forward: at the top y -1.2 to -1.8 and -2.15 to -2.75; at the bottom y
  -3.25 to -3.9 and -4.2 to -4.8, the second passing under the disc's front edge. Yellow leading
  edges as `n1k2.md` places them. The code, the number on the disc and the victory marks are left
  off.
- **Spinner:** the plain dark green.
- **Insignia:** as plain (body 2.27 in 2.65 u bordered, wings 2.7 with no border). The photo shows
  the ring on the body.
- **Sources:** [49] (the wartime photo of 343-15: two pale slashes and the ringed disc); [50]
  (Yellowhammer 48-029, the slashes in yellow).
- **How sure:** high for the shapes, medium for yellow (the photo is black and white).
- **Rejected:** Lt. Takashi Oshibuchi's 343-45, the 701st Hikotai: two slashes that one sheet paints
  white and another red [51].

**Tour Complete: PROTOTYPE ORANGE (1944).** An N1K2-J prototype on trials at the start of 1944, in
the Navy's colour for experimental aircraft.
- **Paint:** orange-yellow {222, 127, 50} over the whole aircraft, undersides, cowl and tail too; a
  black anti-glare panel on the cowl and nose top, x ±0.9, y 10.1 to 4.5.
- **Spinner:** the same orange-yellow (est.).
- **Insignia:** bordered discs in all six places: body 2.27 in 2.65 u, wings 2.7 in 3.08; places as
  plain (est.: the Navy's trainers and test aircraft wore them so).
- **Sources:** [52]: Francillon, p. 326, a photo of an N1K2-J prototype overall orange with a black
  panel; Thorpe on the experimental colour, 1939-44; the mix, 95% yellow and 5% red, from Model Art
  272.
- **How sure:** medium-high: a described photo and two references. The photo itself wasn't seen for
  this document.
- **Rejected:** a US-marked 343rd Kokutai aircraft after the war [51]: no precedent for captured
  aircraft.

## Too alike?

Checked on 2026-12-22 with a scratch render, outside the repo: each look painted roughly onto the
merged model at these places and drawn by the game's own baker at game size, eight headings, level,
beside plain. In most headings all 24 looks can be told from their plain look and from each other on
their plane; from dead ahead or astern the ones that are only bands (Ki-10 Ace, A6M5) show little
more than a spinner or the yellow leading edges. It was a rough test, before the build; the
built sprites were looked at too.

- **A2N3 Tour and plain:** apart in seven of eight headings, by the red tailplane.
- **Ki-10 Ace and plain:** the weakest of the 24. The red band shows from the side and behind, the
  red spinner and wheels from ahead; the band was widened for it.
- **Ki-44, Ki-61 and Ki-84 Aces:** all dark mottle over bare metal. The Ki-44 is told by its pale
  tailplane and red band, the Ki-61 by its wide white band, the Ki-84 by brown in the mottle and no
  band. Keep the Ki-84's patches the largest of the three (1.0-1.4 u).
- **A6M5 Ace and N1K2 Ace:** the closest pair across two planes: yellow slashes on Navy green. Three
  thin ones **behind** a plain disc, against two wide ones **ahead of** a ringed disc. Accepted, as
  Germany's line repeats its yellow noses; the A6M5's spare is above.
- **A5M4 Tour and N1K2 Tour:** both orange, plainly different aircraft: fixed gear and a black cowl
  against a slim orange nose with a black top.
- **Ki-61 Tour and Ki-43 Ace:** both dark green; the Ki-43's white tail edges and blue nose settle
  it.
- **Ki-10 Tour and N1K2 Ace:** yellow bands on dark green, on a biplane and a monoplane.
- **Dark green on top:** six of the 24 (Ki-10 Tour, Ki-43 Ace, Ki-61 Tour, both A6M5s, N1K2 Ace).
  Late-war Japanese fighters were. Each carries a different mark; the Ki-61's Tour carries the
  least, but its plain look is bare metal.

## Decisions

The reviewer's, 2026-12-22, on the questions this document first asked:

1. **Surrender white (A6M5):** no. Replaced by the 352nd Kokutai, so no green cross is needed: every
   look uses the insignia the game has.
2. **A6M5 Ace:** Okajima, not Iwamoto, whose slashes the better sheet doesn't draw.
3. **Ki-10 Ace:** Kato's band is red: the kit's paint list has red and no yellow, and the Tour look
   has the yellow bands.
4. **Ki-43 Ace:** Ishikawa's aircraft, on photos, not Anabuki's, on none; named for the leader, not
   as an ace.
5. **Ki-43 Tour:** light blue stays. Two wartime reports describe it, and the shade is marked est.,
   as other lines' estimated looks are.
6. **Two orange aircraft:** both stay.
7. **Pilots' names:** only where a source gives the pilot these marks. Takeuchi's name comes off no.
   263 and Kashiide's off the 4th Sentai's composite; Hagiri stays off the A5M4. Shimada stays on
   the Ki-27: the 2020 sheet gives him these marks.
8. **Captured and foreign-marked aircraft:** left out.

## As built

All 24 follow the places and colours above. Where they differ:

- **Mottles:** each keeps its cover near the figure given, seen from above. The A6M2 Tour is about 67% green
  (60 asked), the Ki-44 Ace 62% (65), the Ki-45 Ace 37 to 44% (45), the Ki-61 Ace about 84% (75), and the
  Ki-84 Ace 55% green, 23% brown and 22% metal (50, 25, 25). Where the paint covers most of a plane it's laid
  whole, with what shows between it dabbed on top. The Ki-44's metal slivers run up to
  2.2 u and the Ki-84's patches to 2.4 × 1.1 u; the A6M2 Tour's and Ki-45 Ace's dabs to about 1.7 × 1.0 u.
- **The heaviest,** in blocks without insignia: the Ki-45 Ace 211 (its plain model 98), the Ki-61 Ace 148
  (75), the Ki-84 Ace 142 (72) and the A6M2 Tour 132 (51).
- **A2N3 Ace:** the wing's last brown starts at the lower wing's tip panel (x 8.7).
- **Ki-27b Tour:** each inner wing joint bends once, the others run straight.
- **Ki-44 Tour:** the red doors' places are from a three-view. **Ki-44, both:** the whole swept wing root is yellow.
- **Ki-61 Ace:** the white band's edging is the hinomaru red; the radiator stays bare metal.
- **A6M5 Ace:** the slashes sit 0.1 u further forward, or they'd merge in the level side view.
  **A6M5, both:** the yellow edges stop at x 7.0.

## Left for the owner

1. **Confirm the 24 looks and their names,** as built.
2. **The Ki-43's Ace** is a commander who isn't known as an ace. If an Ace look should be an ace's,
   Anabuki is the spare.
3. **The A6M5's Ace** rests on one decal sheet and is near the N1K2's. The spare is the 203rd's two
   white slashes with a red spinner.
4. **The Ki-43's light blue:** no chip or colour photo exists. Is an estimated blue all right? The
   spare is Takeda's.
5. **The Ki-45's Ace** joins two sources: one aircraft's green blotches and another of the same
   unit's white panels. Is that near enough to a documented scheme?
6. **Lightning flashes:** the 11th Sentai's (Ki-27 Ace) and the 50th's (Ki-43 Ace) are the units'
   tail marks. They're kept as plain stripes of colour, while badges, characters and drawn numbers
   are left off. If the no-emblems rule covers them too, drop them: both looks still read without.

## Sources

- [1] Surfcity's A2N page, archived:
  https://web.archive.org/web/2009/http://surfcity.kund.dalnet.se/a2n.htm (profiles)
- [2] http://surfcity.kund.dalnet.se/japan_matsuba.htm (H. Gustavsson, Biplane Fighter Aces:
  Matsuba)
- [3] https://commons.wikimedia.org/wiki/File:Kaga_air_operations_full_deck_1937.jpg (photo)
- [4] http://www.airwar.ru/enc/fww2/ki10.html (profiles c2, c4 and c5)
- [5] https://icm.com.ua/wp-content/uploads/2023/07/72311_instr-vkl_web-2.pdf and
  https://scalemates.com/kits/icm-72311-ki-10-ii--104356
- [6] https://pacificeagles.net/wp-content/uploads/ngg_featured/Kawasaki_Ki-10.jpg (photo)
- [7] https://commons.wikimedia.org/wiki/File:Ki-10_Kumagaya.jpg (photo)
- [8] https://modelingmadness.com/scott/decals/lifelike/ll48053.htm (and ll48055.htm for W-102)
- [9] https://j-aircraft.com/translations/faow/faow_a5m.htm
- [10] http://www.airwar.ru/enc/fww2/a5m.html (profiles c2, c4 and c6)
- [11] https://modelingmadness.com/scott/axis/previews/fujimi/72041.htm (three Soryu options with
  black cowls and red tails)
- [12] https://arawasi-wildeagles.blogspot.com/2012/12/mitsubishi-a5m4-k-1-photos.html
- [13] https://modelingmadness.com/scott/decals/lifelike/48/ll48057.htm
- [14] https://j-aircraft.com/research/George_Mellinger/colorsofkhalkingol.htm
- [15] https://j-aircraft.com/translations/faow/faow_ki27.htm
- [16] http://www.airwar.ru/enc/fww2/ki27.html (profiles c1 and c4)
- [17] https://modelingmadness.com/scott/decals/lifelike/48/ll48058.htm
- [18] https://modelingmadness.com/scott/decals/lifelike/48/ll48056.htm
- [19] https://modelingmadness.com/scott/decals/lifelike/48/ll48063.htm
- [20] https://hobbymasterarchive.org/HA8806/
- [21] https://info.eduard.com/en/01-2024-1/page-109
- [22] https://modelingmadness.com/scott/decals/lifelike/48/ll48064.htm
- [23] https://modelingmadness.com/scott/decals/lifelike/48/ll48065.htm
- [24] https://hyperscale.com/2013/reviews/decals/lifelike48041reviewrk_1.htm (with the sheet's
  text)
- [25] https://modelingmadness.com/scott/decals/berna/bd7238.htm
- [26] https://j-aircraft.com/faq/ki43_pt3.htm (R. Dunn, J. Lansdale and L. Hickey)
- [27] https://j-aircraft.com/translations/faow/faow_ki45.htm
- [28] http://www.airwar.ru/enc/fww2/ki45.html (profiles c2, c4 and c5)
- [29] https://en.wikipedia.org/wiki/Isamu_Kashiide
- [30] https://modelingmadness.com/scott/decals/aero/48/1/am48168.htm
- [31] https://j-aircraft.com/translations/faow/faow_ki44shoki.htm
- [32] http://www.airwar.ru/enc/fww2/ki44.html (profiles c2, c3 and c8)
- [33] https://arawasi-wildeagles.blogspot.com/2015/02/68th-sentai-kawasaki-ki-61-hien-tony.html
  (photos)
- [34] https://pacificwrecks.com/aircraft/ki-61/263.html
- [35] https://j-aircraft.com/translations/faow/faow_ki61.htm
- [36] https://j-aircraft.com/faq/ki61.htm
- [37] https://modelingmadness.com/scott/decals/lifelike/ll48050.htm (no. 4)
- [38] https://commons.wikimedia.org/wiki/File:Kawasaki_Ki-61_China.jpg (photo)
- [39] Zotz 32-032, a review by Erik Lind;
  https://www.scalemates.com/kits/zotz-decals-32032-a6m5-zero-gekitsuio-aircraft--932423
- [40] https://modelingmadness.com/scott/decals/lifelike/48/ll48061.htm
- [41] https://commons.wikimedia.org/wiki/File:Surrendered_A6M5s_at_Jacquinot_Bay_1945.jpeg and
  https://www.awm.gov.au/collection/C51671
- [42] https://www.vintagewings.ca/stories/green-cross-to-bear
- [43] https://emmasplanes.com/paints/ijaaf-ijnas-markings-japan/
- [44] https://arawasi-wildeagles.blogspot.com/2014/07/22nd-sentai-hayate-in-china.html
- [45] https://cybermodeler.com/hobby/decals/life/decal_ll48031.shtml
- [46] http://www.airwar.ru/enc/fww2/ki84.html (profile c2)
- [47] https://modelingmadness.com/scott/decals/aero/am48623.htm
- [48] https://modelingmadness.com/scott/decals/aero/am48616.htm (also Aeromaster 48-040 and Eagle
  Strike 32-067)
- [49] The photo of 343-15, saved as `n1k2/sources/commons-kanno.jpg` (Wikimedia Commons, public
  domain)
- [50] https://modelingmadness.com/scott/decals/yh48029.htm
- [51] https://mail.modelingmadness.com/scott/decals/yh48030.htm (white) and Aeromaster 48-327 (red)
- [52] https://j-aircraft.com/faq/N1K.htm
- [53] https://info.eduard.com/en/04-2025-1/markings-for-kamikaze-tokkotai-1-48 (352-177: Sugisaki
  and the 352nd Kokutai)
- [54] https://modelingmadness.com/scott/decals/lifelike/48/ll48066.htm
