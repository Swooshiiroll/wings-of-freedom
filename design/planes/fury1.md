# Hawker Fury I (`fury1`)

Researched for #250 (`aircraft_roster.md`, phase 2: the UK arrives) by the `wof-plane` research
dispatch, 2026-12-04. **Step 1 of the UK line:** the plane a UK pilot starts in, as the P-12E and
Ar 65E are for the US and Germany. The owner approved it on 2026-12-04 (Owner's decisions, below);
the model was built from it in the second dispatch. **(est.)** marks an estimate.

## Owner's decisions (2026-12-04)

Approved in #250: the game values and upgrade tables below with every recommended pick, and:

- **Stats:** year 1931; top 207 mph; climb 2,260 ft/min (est.); stall 60 mph (est.); full circle
  **13 s** (est.); endurance 1.7 h (est.); one engine; HP engine 40, each wing 40, fuselage 60,
  tail 30; hit size (`size`) 1.0.
- **Guns:** 2 × Vickers .303 (Rifle), synchronised, **850 rounds/min**, 600 rounds each, side
  ±0.5 u. The dashboard reads ".303" (the main session's `gun_label`).
- **No bombs and no factory flaps.**
- **Upgrades:** Guns **2 WING .303S (YUGOSLAV)** (R): two more Rifle guns at ±4.0 u, 500 rounds,
  1,000 rounds/min (est.); Engine **640 HP ENGINE (FURY II)** (the Kestrel VI; shortened to fit the hangar row) (R); Fuel **BELLY TANK** (F);
  Armour **SEAT ARMOUR PLATE** (F); Bombs **4 x 20 LB BOMBS (NIMROD)**, counted **R**; Flaps
  **WING FLAPS** (F).
- **The spinner** is the game's red (`kSpinnerColour`), not a flight colour.
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): silver
  (aluminium dope), the game's red spinner. No ID marks and no theatre or unit marks; the marks
  described below are no longer built (their code is kept outside the repo, `design/paint_jobs.md`).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Paint,** picked from the pictures (`out/agents/plane/paint-fury1.png`, row c2), the same for
  all three biplanes: **silver, with red, white and blue bands** round the rear fuselage (and at
  first spanwise along the top wing in the bars' place), red in front; no squadron bars, wheel discs,
  roundels, fin flashes, serials or codes. Three bands from y -2.8 back, a hair proud of the fuselage,
  **1.2 u long each** (owner, 2026-12-04; first 0.8 u, under a pixel tall flying up or down the
  screen). **Bands on the fuselage only** (owner, 2026-12-04, for all seven UK planes): the stripes
  along the top wing are gone, the wing plain silver again. At full size, level, all three show at
  every heading but four, where one drops out: 11, 157.5, 180 and 202.5 degrees. Dope
  {196, 200, 206}, polished metal {226, 229, 232}, struts {140, 144, 150}, red {196, 36, 40}, white
  {236, 236, 232}, blue {40, 62, 152}.
- **Heights and outlines** follow the reference drawing.

### The model as built

Transcribed from the reference's block plan at 1.3 ft per u and checked against `reference.png`
(`--model-views`, scale 20, half 14): the outlines agree in all three views. **23.1 u across,
20.4 u long, 8.0 u from the wheels to the fin top.** Hits follow the blocks: the wings reach 11.54
u a side, from y 0.12 to 5.95; the body runs from the rudder (y -10.2) to the spinner's tip
(10.24). `size` (1.0) and the gun offsets (±0.5) are as approved.

Three changes from the plan, each so the sprite reads (no figure changes):

- **The wing slabs are 0.8 u thick** (planned 0.44 and 0.42), on the real wings' mid-surfaces: the
  thin ones broke up edge-on in banked poses, which is why the other biplanes use 0.8.
- **The fin and rudder are 0.4 u thick** (planned 0.22), as on the other fighters: the thin rudder
  dropped out of the sprite seen from nearly ahead or behind.
- **The N struts lean** out and forward along the traced lines (from x 6.42 on the lower wing to
  7.43 under the upper), where the plan had upright blocks at their mean place.

The model was first built with No. 1 Squadron's red bars at their real width (about 0.27 u, 4 in),
thinner than a pixel at the game's sizes, so they showed as broken red dots; the owner then picked
the bands (above), which read at every size.

### Camouflage (for the paint picture)

- At the Munich crisis (September 1938) the RAF's all-silver Furies, Gauntlets, Gladiators and
  Demons "had their upper surfaces quickly camouflaged in brown and green" (Dark Earth and Dark
  Green), and the black and white undersides were applied: **the port wing's underside black, the
  starboard's white** [U]. Air Ministry Order A154/39 (27 April 1939) made it the rule for all RAF
  aircraft, with half the fuselage's underside in each colour [U].
- Dark Green and Dark Earth stayed the day fighters' upper colours from 1938 until August 1941
  [V].
- No drawing of a Fury's own pattern was found: the picture's pattern is a blocky two-colour
  approximation of the scheme, with Dark Earth {104, 84, 58} and Dark Green {64, 76, 46}.

### Answered after the model

1. ~~The bars' width~~ and 2. ~~the paint scheme~~: silver with the red, white and blue bands
   spanwise in the bars' place (row c2), owner 2026-12-04 (Paint, above).

## The variant

- **The Fury Mk I**, the RAF's production fighter: a single-seat biplane interceptor with a
  Rolls-Royce Kestrel IIS V-12 and two synchronised Vickers .303 guns [A][B][C].
- **First flown** at Brooklands on 25 March 1931; **in service** from May 1931 with No. 43
  Squadron at Tangmere, the first RAF fighter able to exceed 200 mph in level flight [A][G].
- **Squadrons:** No. 43 (May 1931 to January 1939), No. 1 (February 1932 to November 1938) and
  No. 25 (February 1932 to October 1937) [A].
- **Not the Fury II** (Kestrel VI, 1936-37, often with wheel spats) and not the export versions
  (Yugoslav, Persian, Norwegian, Portuguese, Spanish) [A][D]. The Fury II and the Yugoslav Fury are
  proposed as upgrades (below).
- **No wheel spats** on the Mk I: plain wheels with discs [O][R].

## Specs and sources

| Figure | Value | Sources | Notes |
|---|---|---|---|
| Span | 30 ft 0 in (9.14 m) | [A][B][C] | upper wing |
| Lower span | about 26 ft 1 in (7.95 m) | measured off the three-view [S] | no published figure found |
| Length | 26 ft 8 in (8.13 m) | [B][C] | [A] gives 26 ft 9 in (8.15 m), for the Fury II |
| Height | 10 ft 2 in (3.10 m) | [A][B][C] | on the ground, tail down, as heights are usually given |
| Wing area | 252 sq ft (23.4 m²) | [A][B] | [A]'s is the Fury II's, same wings |
| Weights | empty 2,623 lb, maximum 3,490 lb | [B][C] | 3,317 lb loaded in a trial against the Fury II [D] |
| Engine | Rolls-Royce Kestrel IIS, 525 hp for take-off; V-12, liquid cooled, fully supercharged; two-blade Watts wooden propeller | [A][B][C][E] | 550 hp for the second and later Fury Is [D]; the IIS's ratings: 550 bhp for 5 minutes, 480 hp continuous [F] |
| Top speed | **207 mph at 14,000 ft** | [B][C][G] | 200 mph at 20,000 ft in the trial [D]; the prototype 202 mph at 10,800 ft on a Kestrel IB [D] |
| Climb | **10,000 ft in 4 min 25 s** (a mean 2,264 ft/min) | [A][B][C] | 20,000 ft in 10.6 min (a mean 1,887 ft/min) [D]. No initial rate published |
| Ceiling | 28,000 ft | [B][C][G] | 29,200 ft in the trial [D] |
| Stall / landing speed | **none found** | | estimated below |
| Range | 305 mi (490 km) | [B][C] | 270 mi in [G], which is [A]'s Fury II figure: probably mixed up |
| Endurance | **none found** | | estimated below |
| Guns | 2 × Vickers .303 Mk III, synchronised, in the upper forward fuselage | [B][C] | the Fury II: Vickers Mk IV [A] |
| Rounds | 600 a gun | [B][C] | the Fury II's also 600 [A] |
| Rate of fire | Vickers .303 aircraft gun: **850 rounds/min** with its muzzle booster | [H] | no Fury figure; synchronised it fires slower by an amount no source gives. A game reference gives the Vickers E 900 [I] (est. only) |
| Bombs | none | [A][B][C][G] | none of them lists any bomb fit for the RAF Fury |
| Flaps | none | [S][T] | ailerons on the upper wing only, no flaps on either wing |
| Crew | pilot | | open cockpit |

## Colours: No. 1 Squadron, Tangmere, about 1933

**Plain since #289** (owner, 2026-12-08): the model wears none of the marks below; they stay
here as the record of what was researched and pictured.

The owner's choice for the silver 1930s fighters (2026-12-04): historical colours, with one real
squadron's bright unit bars along the fuselage and across the top wing, and **no national
markings** (no roundels, fin flashes, serials or badges).

- **Finish:** "aluminium dope and polished metal panels", the panels polished to a mirror finish
  [M]. On the Fury the polished metal is the nose and the forward fuselage back to just behind the
  cockpit; the fabric (wings, tail, rear fuselage) is aluminium doped [M][R].
- **The squadron: No. 1**, at Tangmere, flew the Fury I from February 1932 to November 1938 [A][N].
  Chosen because its bars are **red**, the bright choice: No. 43's checks and No. 25's bars are
  black [O][Q].
- **The bars:** two parallel red bars, joined at their ends [M][O]:
  - **along each side of the fuselage,** from under the cockpit back to a point near the
    tailplane: a long narrow wedge, its front end closed by a short upright bar, the roundel sitting
    between the two bars [O] (key A, K2048) [N][P];
  - **along the top of the upper wing,** between the roundels, as a long thin outlined rectangle
    [O] (key A, and the photo of K2043, K2040, K2881 and K5673 from above);
  - the bands were thin and wide apart at first, later closer together and thicker [M]. The
    reference follows Thetford's key (bars about 0.27 u, 4 in, wide).
  - **Without the roundels** the bars stay on their own, with the space between them empty.
- **Flight colours:** line aircraft had the propeller boss (spinner) and the wheel discs in their
  flight's colour, red for A, yellow for B, blue for C; flight commanders also the top decking and
  the fin [M][N]. **Proposed: an A Flight line aircraft:** red spinner and red wheel discs, which
  match the bars (K5674 wears red ones today [R]).
- **Struts and gear:** silver-grey [R]. Tyres black, the radiator's matrix dark.
- **Proposed palette** (for dispatch 2, to approve): dope {200, 204, 208}; polished metal
  {226, 229, 232}; bar and spinner red {196, 32, 36}; struts {140, 144, 150}; radiator, exhausts and
  tyres `kDark`. Lighter and cooler than the He 51's `kRlmGrey` {176, 179, 168}, and the red bars
  and spinner set it apart even at the smallest size.
- **Other squadrons, if the owner prefers:** No. 43's black checks along the fuselage and across
  the top wing (K5674 today) [O][Q][R], or No. 25's two black bars [O][D].

## Game values (proposed)

For `core/planes.cpp`, at the scale in `design/planes.md` (speed 0.641 u/s per mph, turn × 4.44,
climb 0.00636 u/s per ft/min, tank 266.67 s per hour). The game column is empty: it's a new plane.

| Field | Game today | Researched | Proposed | Game value from the scale |
|---|---|---|---|---|
| id, name | | | `fury1`, "Hawker Fury I" | |
| nation, role, year | | UK fighter, May 1931 [A] | UK, Fighter, 1931 | |
| `top_mph` | | 207 at 14,000 ft [B][C][G] | **207** | 133 u/s |
| `climb_fpm` | | 10,000 ft in 4 min 25 s [A][B][C] | **2,260 (est.)** | 14.4 u/s |
| `stall_mph` | | none found | **60 (est.)** | 38 u/s |
| `turn_s` | | none found | **13 (est.)** | 123°/s |
| `endurance_h` | | 305 mi [B][C]; 270 mi [G] | **1.7 (est.)** | 453 s tank |
| `pitch_rate_deg_s` | | | 60 (fighter) | |
| `engines` | | 1 | 1 | |
| guns | | 2 × Vickers .303, 600 rounds [B][C], 850 rounds/min [H] | 2 × Rifle, **850** rpm, **600** rounds, side **-0.5** and **+0.5**, Fixed | 28 rounds a second |
| `bomb_lb`, `bombs` | | none | 0, 0 | |
| HP | | | engine 40, each wing 40, fuselage 60, tail 30 (as the other fighters) | |
| `model` | | | a new `ModelId` for the Fury (dispatch 2) | |
| `size` | | span 30 ft | **1.0** (as every single-seat fighter; the model is 23.1 u across, the P-12E's 23 u) | |
| `ceiling_ft` | | 28,000-29,200 ft | 0 (was the game's 30,000 ft; its own since #259) | |

- **Climb (est.):** the only figures are times to height. The Kestrel IIS was fully supercharged,
  holding its power up to its rated height (top speed at 14,000 ft), so the climb rate near the
  ground was about the mean to 10,000 ft: 2,264 ft/min, rounded to 2,260. (The P-12E's unblown
  Wasp was the other way round: its 1,900 is above its mean.)
- **Stall (est.):** from the wing loading: 3,317 to 3,490 lb on 252 sq ft is 13.2 to 13.9 lb/sq ft;
  with a biplane's maximum lift coefficient of about 1.35 that stalls at 60 to 62 mph. The
  He 51B (62, est.) and Ar 65E (60, est.) have about the same loading.
- **Turn (est.):** no source gives a sustained turn time. 13 s, as the He 51B and Ar 65E (est.),
  biplanes of about the same wing loading. The Fury was famous for its handling, so 12 s (the
  P-12E's) is defensible too; but it had less power for its weight (6.6 lb/hp against about 5.5
  for the He 51), which costs a sustained turn.
- **Endurance (est.):** 305 mi at a cruise of about 180 mph (est.) is 1.7 h; [G]'s 270 mi would
  give 1.5 h. Its tank (453 s) sits between the P-26A's 480 s and the Bf 109B's 400 s.
- **Guns:** 850 rounds/min is the Vickers aircraft gun's rate [H], as the Gladiator's research
  also proposes; the game's other synchronised rifle guns use 1,000 (est.). The side offsets follow
  the gun troughs on top of the cowling, ±0.47 u in the top view [S].
- **The readout:** `calibre_name` shows ".30" for every rifle-calibre gun, so the Fury's .303s
  would read ".30" (not this agent's file; see Open questions).
- **How it compares at step 1:** faster than the other step-1 planes, the P-12E (121 u/s) and
  Ar 65E (119), and a touch faster than the step-2 He 51B (131); it climbs better than both step-1
  planes (12.1 and 13.3 u/s) and a little worse than the He 51B (14.9). The same two rifle guns,
  with more rounds than the Ar 65E. The best of the three starters, as the real 1931 Fury was.

## Upgrades (proposed)

R is a real fit of the type or a close variant, F a field mod (`aircraft_tree.md`). The bomb sight,
fire suppression and ammo boxes are the same on every plane.

| Row | Name (as in the hangar) | R/F | Source or reasoning |
|---|---|---|---|
| Guns | **2 WING .303S (YUGOSLAV)** | R | The Yugoslav Fury had provision for two more guns under the lower wings [A]; one version was illustrated with four guns [D]. In the game: two Rifle guns at ±4.0 u (`kWingGunU`, as the P-36C's), 500 rounds (est.), 1,000 rpm (est.). |
| | or **2 x 13.2 MM (SPANISH)** | R | The Spanish Fury: "two 13.2-mm. Hispano guns" in place of the Vickers [D]. Two Heavy guns at ±0.5, 200 rounds (est.), 600 rpm (est., as the game's .50): a bigger step than the other planes' gun upgrades. |
| Engine | **640 HP ENGINE (FURY II)** | R | The Fury II: 223 mph at 16,500 ft and 10,000 ft in 3 min 50 s [A], +8% speed and +15% climb; the game's upgrade gives +10% and +13%. |
| Fuel | **BELLY TANK** | F | No extra tank found for any Fury; the Fury II's range was shorter, not longer [A]. A field mod, as on the other biplanes. |
| Armour | **SEAT ARMOUR PLATE** | F | None fitted to the type; as on the others. |
| Bombs | **4 x 20 LB BOMBS (NIMROD)** | R (close variant) | The Hawker Nimrod, the Fury's naval sister (Camm's, with "an overall similarity to the Fury"), carried 4 × 20 lb bombs on underwing racks [J]. No RAF Fury bomb fit was found, so if only the Fury itself counts, the same load is F. A 20 lb bomb is a 12 u blast, as the Ar 65E's 10 kg ones. |
| Flaps | **WING FLAPS** | F | No flaps from the factory (ailerons on the upper wing only) [S][T]; a field mod, as on the P-12E, Ar 65E and He 51B. |

## The reference drawing

`../WingsOfFreedom-references/fury1/` (local, never committed): `reference.txt`, `reference.png`,
`trace-check.png` (the source three-view's lines laid over it in red, to show the fit),
`sources.txt` and `sources/`.

- **Traced from** the aviastar three-view [S], at exactly 1.3 ft per u, `scale 20`, `half 14`
  (so `--views-scale 20 --views-half 14` in dispatch 2). Cross-checked against the Hornet
  three-view [T], K5674 [R] and the No. 1 Squadron photos [O][P].
- **Size:** span 23.1 u (upper; the lower 20.1 u), length 20.5 u, 8.0 u from the wheels to the
  fin top level (the real 10 ft 2 in, 7.8 u, is tail down). Wing area as planned (the blocks): about 147 sq u
  against the real 149.
- **Origin:** x 0 on the centreline, y 0 at the middle of the length (the spinner tip at y 10.24,
  the rudder at -10.24), z 0 on the thrust line (the spinner tip).
- **The planned blocks** (the full list with every coordinate and taper is at the top of
  `reference.txt`):
  - **Engine:** the cowl and the nose as two tapers, the spinner, the chin radiator between the
    gear legs, the exhaust rows.
  - **Fuselage:** the polished forward fuselage (a box to just behind the cockpit), the headrest
    fairing, the cabane struts, the gear legs (leaning out) and wheels.
  - **Cockpit:** windscreen and the pilot's head.
  - **Tail:** the rear fuselage as one taper, the fin, the rudder (a taper that reaches below the
    fuselage, as the real one does), the tailplane and its rounded tips.
  - **Each wing:** the upper wing (flat, no dihedral) and its rounded tip, the lower wing (about
    3.5° dihedral, staggered 2.2 u behind the upper) and its tip, and the N strut's two legs.
  - **The red bars,** as thin paint blocks: two fuselage bars that converge aft (each in two
    pieces, on the fuselage and on the tail cone, so each part keeps its own paint), the short
    upright bar joining them at the front, and on each half of the top wing two bars and an end
    bar.
- **The fit:** in `trace-check.png` the outlines lie on the source's lines in all three views. The
  front view on the source sheet sits about 0.17 u lower against its side view; the trace shifts it
  to line up its wings, fin, tailplane and wheels with the side view.

## Open questions

Dispatch 1's questions, answered on 2026-12-04 (Owner's decisions, above); what is still open
after the model is listed there.

1. **The (est.) stats:** the climb (2,260), stall (60), turn (13 s) and endurance (1.7 h). No
   source found gives a stall or landing speed, an endurance or an initial climb rate for the Mk I.
2. **Rate of fire:** 850 rounds/min (the Vickers aircraft gun's rate [H]) or the game's 1,000
   (est.) used for the other synchronised rifle guns.
3. **Range:** 305 mi [B][C] or 270 mi [G] (which matches the Fury II's in [A]). The proposal uses
   305.
4. **Engine power:** 525 hp [A][B][C] or 550 hp [D][F]. It doesn't change a game stat (power isn't
   one); noted for the record.
5. **The three-view [S] isn't labelled Mk I or Mk II.** Its plain wheels, its length (26 ft 8 in on
   the side view, to within 1%) and its match with K5674 and the 1 Squadron photos say Mk I.
6. **The squadron:** No. 1's red bars (proposed) or No. 43's black checks; and the flight colour of
   the spinner and wheel discs: A Flight red (proposed), or plain silver.
7. **The guns upgrade:** the Yugoslav underwing pair (proposed) or the Spanish 13.2 mm pair.
8. **The bombs upgrade:** the Nimrod's 4 × 20 lb as R (a close variant) or as F.
9. **The ".30" readout** for the .303 (`calibre_name`): the main session's to decide; the other UK
   planes have the same question.

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** 1930 to about 1934, silver, in the RAF's bright colours (owner): Type A on the top of the
  upper wing (48 in, est., at x ±9.0, y 4.0, its outer edge cut to the tip block), under the lower
  wing (44 in, est.) and on the fuselage sides (28 in, est., at y -2.2).
- **The rudder stripes:** red at the hinge, white, blue at the trailing edge, upright, 0.6 u each,
  filling the rudder (AMWO 349/1930). The owner asked for about 0.8 u; the rudder is only 1.8 u
  long, so the approved picture's three 0.6 u stripes are what fills it.
- **Spinner:** the boss in polished metal {226, 229, 232}.

## Sources

- [A] [Wikipedia: Hawker Fury](https://en.wikipedia.org/wiki/Hawker_Fury) (its specifications are
  the Fury II's, from F. K. Mason, *The British Fighter since 1912*)
- [B] [Aviation History: Hawker Fury](http://www.aviation-history.com/hawker/fury.html) (Fury I
  specifications)
- [C] [Dauntless MetalWings: Hawker Fury I](https://www.dauntless-soft.com/MetalWings/HA8001.asp)
  (a model maker's specification sheet; secondary)
- [D] [Hawker Fury page 1](https://www.oocities.org/lucktam/fury1.htm) and
  [page 3](https://www.oocities.org/lucktam/fury3.htm) (variant histories and a Fury I against
  Fury II trial; secondary)
- [E] [Wikipedia (German): Hawker Fury](https://de.wikipedia.org/wiki/Hawker_Fury) (Kestrel IIS,
  525 PS)
- [F] [Wikipedia: Rolls-Royce Kestrel](https://en.wikipedia.org/wiki/Rolls-Royce_Kestrel) (the
  Kestrel IIS's ratings)
- [G] [Classic Warbirds: Hawker Fury](https://www.classicwarbirds.co.uk/british-aircraft/hawker-fury.php)
- [H] [Dinger's Aviation Pages: aircraft machine guns](https://dingeraviation.net/machineguns/aircraftmguns.htm)
  (Vickers .303, 850 rounds/min with the muzzle booster)
- [I] [War Thunder wiki: Fury Mk I](https://wiki.warthunder.com/Fury_Mk_I) (a game; an estimate at
  most)
- [J] [Wikipedia: Hawker Nimrod](https://en.wikipedia.org/wiki/Hawker_Nimrod) (4 × 20 lb bombs on
  underwing racks)
- [M] [iModeler: RAF Hawker Fury Mk.1](https://imodeler.com/?p=343205) (finish, No. 1's red bands,
  flight colours)
- [N] [Air of Authority: No. 1 Squadron markings](https://rafweb.org/Squadrons/Sqn%20Markings/SqnMark001A.htm)
  (Fury I profile in standard squadron markings)
- [O] O. Thetford, "On Silver Wings" part 16, *Aeroplane Monthly*, January 1992: the Fury
  squadron colour key (No. 1's K2048, No. 25, No. 43) and photos of 1 Squadron's Furies, as
  reproduced at [aviadejavu.ru](https://aviadejavu.ru/Site/Arts/Art20678.htm)
- [P] [Wikimedia Commons: Fury Mk I K2900, No. 1 Squadron](https://commons.wikimedia.org/wiki/File:Hawker_Fury_Mk.I_K2900_No._1_Squadron_RAF.jpg)
  (SDASM Archives)
- [Q] [Wikimedia Commons: a 43 Squadron Fury](https://commons.wikimedia.org/wiki/File:HawkerFury43sqn.jpg)
- [R] [Wikimedia Commons: Fury I K5674 at Duxford](https://commons.wikimedia.org/wiki/File:Hawker_Fury_I_K5674_(G-CBZP)_(6839677044).jpg)
  (the Historic Aircraft Collection's Fury I, in 43 Squadron's colours)
- [S] [Aviastar: Hawker Fury three-view](http://www.aviastar.org/air/england/hawker_fury.php)
- [T] [Wikimedia Commons: Hawker Hornet three-view, *Aero Digest*, December 1930](https://commons.wikimedia.org/wiki/File:Hawker_Hornet_3-view_Aero_Digest_December,1930.jpg)
- [U] [Dinger's Aviation Pages: the black and white undersurfaces](https://dingeraviation.net/articles/blackandwhite.htm)
  (the Munich crisis camouflage of the silver biplane fighters; AMO A154/39)
- [V] [Frontline Games: WWII RAF Temperate Land Scheme](https://www.frontlinegames.de/WWII-RAF-Temperate-Land-Scheme)
  (a paint maker's notes: Dark Green and Dark Earth from 1938 to August 1941; secondary)
