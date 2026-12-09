# Vought F4U-1D Corsair (`f4u1d`)

Researched by `wof-plane`, dispatch 1, 2026-12-05, for #247 (`aircraft_roster.md`, Phase 4: the
fighters of 1943-45; the US line, step 11, after the P-51B; a Navy plane). Numbers marked **(est.)**
are estimates. Bracketed numbers are the sources at the end.

**Approved by the owner on 2026-12-07:** 409 mph with the factory pylons (K2), 3,370 ft/min, stall
87.5 mph, turn 19 s, endurance 5.4 h, the 39,300 ft ceiling (H3), six .50s with 400 rounds a gun at
±6.5 (pairs) and ±7.16 u, **dive brakes 325 mph** (K1: the lowered main wheels, set by
`dive_brake_mph` alone), no bombs as built, hit size 1.0 and a fighter's HP (X1), wings spread with
the raised frameless hood, a double sprite cell, and the other Proposed values below. **Armour is
bought, not factory** (the owner's rule: every plane buys its armour), so the Armour rows below are
no longer Factory; the factory flaps come with the fitting rework (#280). The short name is "F4U-1D",
the nickname dropped, as the F6F-3's. Built in dispatch 2 (`core/planes.cpp`, `core/fighter.cpp`).

**The paint, picked from the pictures (owner, 2026-12-07): plain, in Glossy Sea Blue overall, the
estimate {30, 42, 62}** (row 3 of `paint-f4u1d.png`; the owner first picked the tri-colour, then
changed to this), with no marks (none existed in 1944 but the insignia). **The pylons are kept**
(owner). The unpicked looks, the tri-colour (plain and with the bands), the measured chip
{0, 45, 48} and the bands on Glossy Sea Blue, are kept in `out/agents/plane/unpicked-looks-us.cpp`.

The reference drawing (not committed, `wof-plane.md`): `../WingsOfFreedom-references/f4u1d/`
`reference.txt` and `reference.png`, at exactly 1.3 ft per u, `scale 20`, `half 17` (so dispatch 2
uses `--views-scale 20 --views-half 17`). `trace-check.png` beside it lays the traced source over
the drawing.

## Owner's decisions given with the dispatch (2026-12-05)

- **Paint:** period colours (Glossy Sea Blue overall or the tri-colour scheme, recommended below);
  the owner picks at model time from three looks: **(a)** the US's game ID marks, white nose and tail
  bands; **(b)** the real ID marks this plane wore in its own period; **(c)** plain. **No national
  insignia** (no stars, bars, serials, codes or nose art).
- **National insignia and its real spinner** (owner, 2026-12-09, #294): where this list says
  the game's red spinner or no national insignia, that's superseded. The plain look wears its
  nation's real insignia at their real size and places, and its spinner is its real colour
  (National insignia and spinner (#294), below; `design/insignia.md`).
- **Rockets are not built in this phase** (#260): recorded below, no rocket upgrade proposed.
- **Ceiling:** the game's becomes 65,000 ft and each plane's climb fades to nothing at its own
  service ceiling (#259): one figure proposed below.
- **A Navy plane flown from the same land base** as every fighter until naval missions exist, its
  **wings spread**. Hit size 1.0 unless its size argues otherwise (an open question below).
- **Dive brakes** go on any plane that really had them (the owner's rule, #246).

## Which F4U-1D to fly

**The standard Vought F4U-1D of 1944-45**, as it left the factory: the R-2800-8W with water
injection, six .50s with 400 rounds a gun, the raised seat and the frameless blown hood, the two
centre-section pylons (capped when empty) and the fuselage rack built in, the outer-wing fuel tanks
deleted, rocket provisions, armour and self-sealing tanks; 237 gal inside [2][3].

- **Introduced April 1944**, built beside the F4U-1C [6]; NASM's F4U-1D BuNo 50375 was delivered
  on 26 April 1944 [13]. Vought built 1,685 (or 1,675) and Goodyear 1,997 as the FG-1D [6][14].
  **Year 1944**, the roster's: the hangar's 1943-45 page.
- **What changed from the F4U-1A** (Vought's -1D specification lists the production changes built
  in [3], p. 2): the pylons with their tank and bomb provisions, the removal of the outer-panel tanks,
  the 150 gal Navy tank, the rocket installation, the stronger main-wheel drag links "to use landing
  gear as a dive brake", the redesigned tail-wheel yoke, a Jack and Heintz starter.
- **Its figures** are the Navy's for the plane as it flew: the BuAer characteristics sheet of
  1 August 1945, "based on flight test", at the combat weight of 12,175 lb with **the two capped
  pylons and the fuselage rack aboard** [2]. Vought's estimates for the -1D [3] and the earlier
  F4U-1's sheet [4] are listed beside them.
- **Flaps:** yes, from the factory: NACA slotted flaps over 46% of the span, 21% of the chord, down
  to 50 degrees, power operated [3], p. 8-9.
- **Armour and sealed tanks, from the factory** [2], p. 8: armour plate in front of (35 lb) and
  behind (155 lb) the pilot, a 25 lb deflection plate, bullet-resistant glass and 179 lb of
  self-sealing cells (the oil-tank armour was the F4U-1's only). As the P-40E's, F4F-4's and P-38F's.
- **Water injection** was built in (the -8W, 10 gal of mixture [3], p. 3): it is in the top speed and
  climb below, not an upgrade.

## Specs

| Figure | Value | Sources |
|---|---|---|
| Span | **40 ft 11.73 in** (12.50 m) [3]; 40 ft 11 23/32 in [2]; folded 17 ft 0.5 in [3]; 40.90 ft [14] | [2][3][14] |
| Length | **33 ft 4.13 in** maximum [3]; 33 ft 4 5/8 in (BuAer drawing [2]); 33.30 ft [14]; 33 ft 4 in [15] | [2][3][14][15] |
| Height | on its wheels, thrust line level: **11 ft 4.09 in over the cabin, 15 ft 1.28 in over the tail**; 14 ft 8.48 in over the propeller, tail down [3]; 16 ft 4.13 in tail down, prop vertical (Vought's 3-view [3]); 16.10 ft [14]; 15 ft 1 1/8 in (NASM [13]); **traced in flight, gear up, crank's underside to fin top: 11 ft 0.4 in** [11] | [3][11][13][14] |
| Wing area | **314 sq ft**, including 37.7 sq ft of fuselage [3][2]; NACA 23018 at the root to 23009 at the tip; root chord 105 in, tip 71.38 in, MAC 94.0 in; outer panels 8.5 degrees dihedral, leading edge swept 4 deg 10 min [3] | [2][3] |
| Tailplane span | 16 ft 6 in [2][3] (traced 16 ft 8 in [11]) | [2][3] |
| Engine | **Pratt & Whitney R-2800-8W** Double Wasp, two-stage, two-speed, with water injection: **combat (war emergency) 2,250 hp at sea level**, 2,135 hp at 12,400 ft, 1,975 hp at 16,900 ft; military 2,000 hp to 1,700 ft, 1,650 hp at 21,000 ft; normal 1,675 hp to 5,500 ft, 1,550 hp at 22,000 ft; take-off 2,000 hp [2][3] | [2][3] |
| Propeller | Hamilton Standard Hydromatic, three blades, 13 ft 1 in [2][3] | [2][3] |
| Weights | empty 9,014 lb actual [2] (8,823 lb estimated [3]; 8,982 lb [14]); **combat 12,175 lb** with 237 gal [2]; Vought's fighter 12,086 lb [3]; with one 150 gal tank 13,265 lb, with 2 x 1,000 lb bombs 14,170 lb [2] | [2][3][14] |
| Top speed | **409 mph at 19,900 ft**, combat power, pylons capped and the fuselage rack aboard (flight test) [2]; **417 mph at 20,000 ft clean** (pylons and rack removed) [2]; 400 mph at 19,900 ft with the rocket launchers [2]; 396 mph at 23,900 ft military, 394 mph at 24,800 ft normal [2]; Vought's estimate 416 mph at 20,000 ft on war emergency power, 398 mph at 23,000 ft military [3]; F4U-1(A) No. 17930, no pylons: 431 mph at 20,300 ft on war emergency power [5]; Corsair IV KD.227: 400 mph at 18,400 ft with water injection [8]; the F4U-1's sheet: 417 mph at 19,900 ft [4]; 425 mph at 20,000 ft, often quoted [6][14]. At sea level 358 mph (combat) [2] | [2][3][4][5][6][8][14] |
| Climb | at sea level: **3,370 ft/min** at combat power, 2,830 military, 2,280 normal, at 12,175 lb [2]; 10,000 ft in 3.3 min and 20,000 ft in 7.1 min at combat power [2]; Vought's estimate 3,110 (war emergency), 2,990 (military), 2,650 (normal) ft/min at 12,086 lb [3]; F4U-1(A) No. 17930: 3,210 ft/min [5]; the F4U-1's sheet 2,890 [4]; 3,100 [14] | [2][3][4][5][14] |
| Service ceiling | **40,000 ft** (combat power), **39,800** (military), **39,300** (normal), at 12,175 lb [2]; 37,800 ft with a 150 gal tank, 36,500 with 2 x 1,000 lb [2]; Vought's estimate **37,100 ft** for the fighter (12,086 lb, normal power), 38,700 for the interceptor, 31,400 for the long-range bomber [3]; the F4U-1's sheet: 36,900 / 36,800 / 37,000 ft at 12,039 lb [4]; F4U-1 No. 02155 measured 38,200 (normal) and 38,400 ft (military) [1]; FG-1A No. 14575 37,000 ft, F3A-1 No. 04691 38,000 ft [1]; 37,000 ft [14]; 36,900 ft [15] | [1][2][3][4][14][15] |
| Stall | power off, landing condition: **87.5 mph** at 12,175 lb, 82.2 mph without fuel [2]; Vought: 89.0 mph at 12,086 lb, 79.5 mph with power [3]; F4U-1 No. 02158 at 11,194 lb: 83.0 mph landing and 101.5 mph clean, power off [1]; Corsair I: 100 mph ASI flaps and gear up, 86 mph ASI down, engine off [7]; Corsair II: 96 and 83 mph ASI [7b] | [1][2][3][7][7b] |
| Fuel, range, endurance | 237 gal inside, self-sealing, in the fuselage (the outer-panel tanks deleted) [2][3]; **980 mi at 182 mph** at 1,500 ft, with 5% added to the fuel used [2]; Vought: 1,264 mi at 191 mph, the longest endurance 6.62 h at 5,500 ft, 1.15 h at high speed [3]; with one 150 gal tank 1,500 mi at 176 mph [2] | [2][3] |
| Guns | **six .50 in Brownings (AN/M2), three a wing in the outer panels, 400 rounds a gun (2,400)** [2][3]; the F4U-1's were 400 for the inner pair, 375 for the outer [6]; AN/M2 rate 750-850 rounds/min [17] (800 used, as the game's P-40E and F4F-4); traced at 8 ft 2 in, 8 ft 9 in and 9 ft 4 in from the centreline, just outboard of the wing fold [11] | [2][3][6][11][17] |
| Bombs | **on the two centre-section pylons: 2 x 1,000 lb, 2 x 500 lb, 2 x 250 lb or 6 x 100 lb**; on the fuselage rack one 1,000, 500 or 250 lb, instead of the belly tank [2]; Lindbergh flew one with 4,000 lb (a 2,000 lb bomb on the centreline and a 1,000 lb under each wing) in 1944 [6] | [2][6] |
| Dive brakes | **the lowered main wheels**, a built-in feature: see Dive brakes below | [3][7][9] |
| Rockets | eight 5 in HVAR or 5 in AR on Mk 5 launchers under the outer wings, or two 11.75 in rockets on the pylons: see Rockets below (recorded only) | [2][3][6][16] |
| Flaps | **NACA slotted, from the factory:** 46% of the span, 21% of the chord, 50 degrees [3] | [3] |
| Armour | **from the factory** (above) [2] | [2] |
| Wings | folding, hydraulically, at the outer panels just outboard of the crank [2][3]; flown spread | [2][3] |
| Turning | no figure found; Navy trials found the F4U-1 "far superior" to the Fw 190A-4 in turns [10b] and superior to the P-51B "in maneuverability" [10]; see `turn_s` below | [10][10b] |

## Dive brakes: the lowered main wheels

**Real, and a design feature, not only a pilot practice.**

- **Built in at the factory:** Vought's detail specification for the F4U-1D lists among its
  production changes PCN 134 / MCR 510, "Increase strength of main wheel drag link brace tubes to use
  landing gear as a dive brake" [3], p. 2.
- **Its own control:** A&AEE's Corsair I trial (JT.118, November 1943): "The main wheels could be
  lowered separately to form a dive brake. The control for this was within easy reach of the pilot,
  on the left of the instrument panel" [7], 4.13 (c). The Air Ministry's Pilot's Notes for the
  Corsair I-IV (AP 2351A-D, August 1944), as quoted on a 1998 page: "The main wheels are used as dive
  brakes and may be lowered or raised independently of the tailwheel by the control on the left of
  the u/c indicator", and "on later aircraft the dive brake control is combined with the u/c
  control" [9].
- **The speed it held:** A&AEE: "The aircraft was dived to **325 mph ASI** with the dive brakes
  extended. Extension of the dive brakes took about ten seconds and caused a considerable nose down
  change of trim. The aircraft was dived at about 60 degrees and was very steady in the dive.
  Practice would be required to achieve accuracy in bombing ... because of the extremely heavy stick
  forces" [7], 4.26 (b). Unbraked, the same aircraft was dived to 430 mph ASI [7]; the Corsair II's
  limiting dive speed was 460 mph ASI [7b].
- **Its limits** (Pilot's Notes, dive bombing, via [9]): 375 knots IAS (432 mph) at most with the
  wheels up; **250 knots IAS (288 mph) the most for lowering the wheels as dive brakes**; 350 knots
  (403 mph) the most with them down. A US handbook passage quoted on a forum (AN 01-45HA-1, not seen:
  the Museum of Flight's scan [18] refused automated reading) says that above 260 knots the wheels
  "trail instead of extending fully and locking but are nevertheless effective as a dive brake".
- **Combat use:** the British notes give dive-bombing limits for it, so it was operating guidance;
  but **no primary source found says it was used in combat**. Forum accounts (VF-17 using the main
  wheels alone as dive brakes; Marine dive bombing with the gear down) are anecdotal, and one widely
  shared photo of Corsairs bombing with their wheels down shows level bombing from the landing
  pattern at Peleliu [9]. An open question.

**Proposed: `dive_brake_mph` 325** (208 u/s), the speed A&AEE's braked 60-degree dive was taken to,
the Ju 87D's method (the speed a real braked dive reached; the game's dive angle is at most 40
degrees). It is an ASI, and A&AEE gives it as the speed dived to, not one it settled at. The
alternatives: 288 mph (250 knots, the most for lowering them), or none. Unbraked it keeps the game's
dive limit, 1.6 x top speed (654 mph at 409 mph), well past the real 460 mph ASI limit (flight, the
main session's; as noted for the Ju 87D).

## Rockets (recorded only; #260)

- **The fit:** eight rockets on **Mk 5 zero-length launchers under the outer wings, four a side:
  5 in HVAR or 5 in AR** (the earlier 5 in FFAR, a 5 in head on a 3.25 in motor); or **two 11.75 in
  rockets (Tiny Tim) on the pylons**, instead of the drop tanks [2], p. 1. The launchers were carried
  only for rocket missions [2], p. 2, and cost about 9 mph (400 against 409 mph [2]).
- **A factory fit of the -1D:** "Installation of rocket projectiles" is among the production changes
  in Vought's specification [3], p. 2; the F4U-1D carried twice the -1A's rockets, on permanent
  launching rails [6].
- **The HVAR:** 5 in, 134 lb, a 7.5 lb TNT or Composition B head, 1,375 ft/s plus the aircraft's
  speed; its testing was complete by D-Day (6 June 1944) [16].
- **In service on this type:** from late 1944 into 1945. By the beginning of 1945 Corsairs were
  striking with bombs, napalm and HVARs, and used Tiny Tims; Corsairs and Avengers made the most use
  of the HVAR in the Pacific after VE Day [6][16]. No source found gives the first Corsair rocket
  attack. Not proposed as an upgrade.

## Colours and ID marks

**No national insignia** (owner): no stars or bars, no serials, codes or nose art.

- **The two period schemes:**
  - **The tri-colour scheme** (BuAer SR-2c, 5 January 1943, effective 1 February 1943 [19][20]):
    Semi-gloss Sea Blue (ANA 606) on the wings' upper surfaces, Non-specular Sea Blue (ANA 607) on the
    fuselage top, Intermediate Blue (ANA 608) on the fuselage sides and fin, Insignia White (ANA 601)
    underneath; on the Corsair the undersides of the outer panels, outboard of the fold, were
    Intermediate Blue (they show when folded) [19].
  - **Glossy Sea Blue overall** (ANA 623): the Navy specified it for all its fighters on 13 March 1944
    [19]; Thomason dates the directive replacing the tri-colour to 26 June 1944 [20] (SR-2e, made
    official on 7 October 1944 [19]); it reached the squadrons from late 1944 [19].
- **Recommended: Glossy Sea Blue overall.** The -1D was built from April 1944 into 1945 (the FG-1D
  through 1945), so most of them, and the carrier and Marine Corsairs of 1945, wore it; the first
  ones left the factory in the tri-colour (a 1996 newsgroup claim that every -1D was blue from April
  1944 is disputed [20b]). It also sets the Corsair apart from the F6F-3's 1943 tri-colour. The
  owner may prefer the tri-colour for a mid-1944 -1D.
- **Shades** (screen values are estimates: no official sRGB):
  - Glossy Sea Blue, FS 15042: FED-STD-595C's measured chip [21] gives about {0, 45, 48} (a very
    dark blue-green; W3Schools' #002d30 [22] is the same data); a paint maker's match is #3F464A,
    {63, 70, 74} [23]. **Proposed {30, 42, 62} (est.)**, between them and reading as a dark navy
    blue; the paint pictures can show the measured one too. The gloss reads lighter in the sun.
  - Tri-colour, from the same data [21]: ANA 606 {38, 47, 57}, ANA 607 {55, 58, 66}, ANA 608
    {100, 110, 131}, ANA 601 {241, 234, 238} (the game's white {236, 236, 232}).
- **The propeller:** black blades and hub with 4 in Orange Yellow tips (Navy order of 1 February
  1943 [12]); the game's red spinner is the other planes' choice (C8).
- **The ID-mark sets:**
  - **(a) The game's US marks** (white nose and tail bands, the US's 1943 ETO marks, used early in
    the game; the bands 1.2 u wide as on every US plane): **the nose band 24 in back from the cowl lip,
    y 9.71 to 11.25** (the Corsair's cowl is 3 ft 8 in long, so this is its front half; the whole
    cowl, back to the cowl flaps at y 8.43, is the alternative); **the fin and rudder band z 3.76 to
    4.96**, centred 26 in below the fin top (z 6.03); **the tailplane bands x 3.69 to 4.89**, top and
    bottom, centred 33 in from each tip (x 6.41). White {236, 236, 232}.
  - **(b) Its own period's real marks: none.** The Navy's markings chronology lists no recognition
    marks for 1943-45 beyond the national insignia (the yellow ring of Operation Torch, 1942, was
    short-lived); on 7 October 1944 tactical commanders were allowed optional identification markings,
    which became the carrier air groups' geometric tail symbols from January 1945 [12]: unit
    markings, left out. So **(b) is the plain period colours**, the same as (c).
  - **(c) Plain.**

## Game values (proposed)

For a new plane the game column of `core/planes.cpp` is empty, so every value is the owner's to
approve. Scaled values use `PlaneScale` (`planes.md`, The scale).

| Field | Game today | Proposed | Basis | In the game |
|---|---|---|---|---|
| `id`, `name` | | `f4u1d`, "Vought F4U-1D Corsair" | #247 | `model_name` "F4U-1D Corsair" |
| `nation`, `role`, `year` | | US, Fighter, 1944 | the roster; Which F4U-1D | the 1943-45 page |
| `top_mph` | | **409** | the Navy's flight-tested combat-power figure at 19,900 ft, with the pylons and rack it was built with [2]; *alternatives:* 417 (clean [2]), 416 (Vought's estimate [3]), 425 (often quoted [6][14]) | 262 u/s; dive limit 420 u/s |
| `climb_fpm` | | **3,370** | the same sheet's combat-power climb at sea level, 12,175 lb [2]; *alternatives:* 3,110 (Vought [3]), 2,830 (military [2]) | 21.4 u/s |
| `stall_mph` | | **87.5** | power off, landing condition, at 12,175 lb [2], its factory flaps counted (the F4F-4's method); Vought's 89.0 [3] | 56 u/s |
| `turn_s` | | **19 (est.)** | the heaviest wing loading of the game's fighters (38.8 lb/sq ft [2]; the F4F-4 30.7) but the most power for its weight (6.2 lb/hp at combat power [2]); the Navy found it turned far better than the Fw 190A-4 (21 s in the game) and out-manoeuvred the P-51B [10][10b]; the F4F-4 18 s, the P-40E 20 s | 84 deg/s at its best turn speed (191 u/s) |
| `endurance_h` | | **5.4 (est.)** | 980 mi at 182 mph [2] (the F4F-4's method, range at its speed); Vought's 1,264 mi at 191 mph gives 6.6 [3] | a 1,440 s tank at full throttle |
| `ceiling_ft` (#259) | | **39,300** | see The ceiling pick | the climb fades from 31,440 ft |
| `dive_brake_mph` | | **325** | A&AEE's braked dive [7]; see Dive brakes | 208 u/s held in a braked dive |
| `pitch_rate_deg_s` | | 60 | fighters | |
| `engines` | | 1 | | |
| `guns` | | **4 entries:** each wing's inner pair: Heavy, **1,600 rpm, 800 rounds**, `barrels = 2`, `side_u` **-6.5, 6.5**; each outer gun: Heavy, **800 rpm, 400 rounds**, `barrels = 1`, `side_u` **-7.16, 7.16** | 6 x 800 rpm [17], 400 a gun [2][3]; the guns at 6.27, 6.72 and 7.16 u each side (traced [11]); the F4F-4's layout A | 80 rounds and 200 damage a second; 30 s of fire |
| `gun_count` | | 4 | | the hangar counts "6 x .50" |
| `bomb_lb`, `bombs` | | 0, 0 (or Factory: Open questions 6) | the pylons were built in, but no bomb is carried without the upgrade, as the other fighters | |
| HP | | engine 40, wings 40, fuselage 60, tail 30 | the other fighters' split | |
| `size` | | **1.0** | the owner's default; Open questions 5 (the area rule gives 1.1) | |
| `model` | | a new `ModelId` (say `Corsair`), **two sprite cells** | 31.5 u across, wider than the Hurricane I (30.8 u), which takes a double cell | |
| Flaps | | **Factory** | NACA slotted flaps [3]: `f4u1d` joins `factory_flaps()` | |
| Armour | | **Factory** | as the F4F-4 (C6): `factory_armour()` | |
| `attacker` | | false | a fighter-bomber, not one of #247's attack planes (the Fw 190F-8, Typhoon Ib) | |

Against the built ones: faster than any US fighter so far (the P-38F 395 mph); it climbs second only
to the Bf 109F-4 (3,650 ft/min; the Spitfire Vb 3,250), with the F4F-4's fire for 30 s instead of 18;
it stalls higher than every fighter but the Fw 190A-3 (105 mph) and the P-38F (100), and turns slower
than the F4F-4.

### The ceiling pick

**39,300 ft**: the service ceiling (the height where it still climbs 100 ft/min, not the absolute
one) that the Navy's flight-tested sheet gives for **this exact variant at its combat weight**
(12,175 lb, 237 gal, pylons capped) **at normal rated power**, the power service ceilings are quoted
at (Vought marks its figure so too) [2]. The combat- and military-power figures (40,000 and 39,800
ft) are within 700 ft of it. *The alternative:* about **37,000 ft** (Vought's estimate of 37,100 ft
for the -1D fighter [3], and the F4U-1's 1944 sheet [4]), the figure most books quote. Loaded, it
was lower: 37,800 ft with a drop tank, 36,500 with two 1,000 lb bombs [2].

## Upgrades (proposed)

**R** a real fit of the type or a close variant, **F** a field mod. Names as they would appear in
`core/upgrades.cpp`'s table (24 characters at most).

| Row | Name | R/F | Source and reasoning |
|---|---|---|---|
| Guns | `4 x 20 MM (F4U-1C)` | R (close variant) | The F4U-1C, 200 built beside the -1D from July to November 1944, had four 20 mm AN/M2 cannon with 231 rounds a gun (924) in place of the six .50s [6][2], in combat from 1945 (Okinawa) [6]. Four entries, Cannon20, **650 rpm (est.,** the game's Hispano rate), 231 rounds, at **±6.72 and ±7.16 u (est.,** from the BuAer drawing's barrels at about 8 ft 9 in and 9 ft 4 in [2]). 4 x 8 damage at 650 a minute: about 347 damage a second against 200, for 21 s. No 30 mm needed. |
| Engine | `R-2800-18W (F4U-4)` | R (close variant) | The F4U-4's R-2800-18W, 2,100 hp, 2,450 hp with water-alcohol injection, with a four-blade propeller (448 mph) [6]; the game's engine upgrade (about +10% speed, +13% climb) stands for it. *Alternative:* the Navy's higher combat rating tried on the F4U-1 in 1944-45 (2,030-2,250 bhp, 422 mph [1]). |
| Fuel | `2 x 150 GAL DROP TANKS` | R | Two 150 gal tanks on the wing pylons, 300 gal (or one 175 gal on the fuselage rack) [2]; fixed, like every game tank. |
| Armour | `ARMOUR, SEALED TANKS` | Factory | From the factory [2]: shown as Factory and in effect from the start, as the F4F-4's (C6). |
| Bombs | `2 x 1000 LB BOMBS` | R (or Factory) | Two 1,000 lb bombs on the built-in centre-section pylons [2]: 1,000 x 2. Open questions 6. |
| Bomb sight, fire suppression, ammo boxes | generic | | Larger ammo boxes: 400 to 600 rounds a gun. |
| Flaps | Factory | | Slotted flaps from the factory [3]. |

## The reference drawing

- **Traced from** the Commons three-view of the F4U-1 by Kaboldy [11] (CC BY-SA 3.0, kept local),
  scaled to Vought's figures for the -1D [3]: the span 40 ft 11.73 in (31.52 u) across, the length
  33 ft 4.13 in (25.65 u) along and up. The drawing is 1% longer than its span says, so each axis is
  scaled to its own real figure. Checked against the Navy's drawings [2] and Vought's [3]: the
  tailplane traced 16 ft 8 in (16 ft 6 in quoted), the root chord 103 in (105 in), the cowl 4 ft 10 in,
  the fin top 6.03 u above the thrust line in both the side and front views.
- **The hood:** the trace is the early "birdcage" F4U-1, so its hood is replaced by the -1D's raised,
  frameless blown hood, traced from Ssawka's late-Corsair profile [11b], mapped onto the trace by its
  hub and tail tips (its turtle deck then lies on the trace's to 1 px). The top is 3.28 u above the
  thrust line, as on the trace; Vought's heights put the -1D's cabin about 2.5 in higher above the
  thrust line than the F4U-1's of 1943 [3][3b] (a small difference, within the drawings' accuracy).
  Its outline from above is an estimate.
- **Laid over the source** (the 3840 px render mapped into the sheet, `draw.ps1 -Overlay`,
  `trace-check.png`): the outlines agree in all three views, but the hood (on purpose).
- **The model's size:** **31.5 u across (40 ft 11.7 in), 25.65 u long (33 ft 4.1 in) and 8.5 u from
  the crank's underside to the fin top (11 ft 0.4 in)**, wings spread, gear up.
- **Origin:** x 0 on the centreline, y 0 at mid-length (the hub's tip +12.82, the tail cone's
  tip -12.82), z 0 on the thrust line, about mid-fuselage (the fuselage runs z -1.84 to +1.85 at the
  cowl).
- **The inverted gull** (the front view): the inner wing falls about 22 degrees from the root to the
  **crank at 4.70 u out (6 ft 1 in), its underside 2.49 u below the thrust line**, the lowest point of
  the plane; the outer panels rise 8.5 degrees to the tips (Vought; traced 7 on top, 10 underneath).
  Planned as two slanted inner blocks a side (wing root, wing inner) and four rising outer blocks
  (outer 1 to 3, tip), each given by its end sections in `reference.txt`.
- **Gear up:** the main wheels turn 90 degrees and lie flat in the inner wing under doors; the tail
  wheel and the hook retract; nothing hangs out.
- **The block plan** (`reference.txt`):
  - Engine: the hub (a round cap, no spinner), the cowl.
  - Fuselage: the forward fuselage, the centre fuselage under the hood (top at the sill, z 2.0),
    the rear fuselage with its high turtle deck.
  - Cockpit: the hood, the pilot (est.).
  - LeftWing and RightWing: wing root, wing inner, outer 1 to 3 and the tip a side, and the
    **pylons** (est.: small blocks under each wing root at 1.9 u out, 2 ft 6 in, from BuAer's tank
    drawing [2]; built in and capped when empty, so they could show always). Optional.
  - Tail: the rear body, the tail cone (the hook's "stinger"), the fin in three pieces (low, mid, top),
    the tailplane (inner, outer and tip pieces).
- **Left off:** the two aerial masts and the wire, the retractable landing light, the cooler intakes'
  detail in the wing roots (the blocks cover them).
- **The sprite cell:** the tips reach 15.76 u from the middle; it is wider than the Hurricane I
  (30.8 u), which takes a double cell, so this one takes two cells too.

## Open questions

1. **Top speed:** 409 mph (recommended: the Navy's flight test, pylons capped as built), the clean
   417, Vought's 416, or the often-quoted 425?
2. **Climb:** 3,370 ft/min (recommended, the same sheet), Vought's 3,110, or military power's 2,830?
3. **The ceiling (#259):** 39,300 ft (recommended) or about 37,000 ft (Vought's estimate, the books'
   figure)?
4. **The (est.) values:** turn 19 s; endurance 5.4 h (Vought's figures give 6.6 h); stall 87.5 mph.
5. **Hit size:** 1.0 (the owner's default), or **1.1** by its area against the P-36A (31.5 x 25.65 u
   against 29 x 22 u: the square root of 1.27 is 1.13; the rule the Bf 110C, P-38F and Beaufighter
   took)? The Corsair is the biggest single-engined fighter in the game, the Hurricane I and the
   F4F-4 kept 1.0.
6. **Bombs:** the -1D's pylons came from the factory (unlike the other fighters' racks). Fly it with
   no bombs and sell `2 x 1000 LB BOMBS` as its R upgrade (recommended, as every other fighter), or
   count the bombs as Factory, carried from the start like the Ju 87D's (needs `factory_fit` for the
   bombs row, a small code change)?
7. **The dive brakes:** 325 mph (recommended, A&AEE's braked dive), 288 mph (the most for lowering
   them), or none? Their combat use is unconfirmed by a primary source.
8. **The paint:** Glossy Sea Blue overall (recommended) or the tri-colour; the Sea Blue's screen value
   ({30, 42, 62} est., or the measured {0, 45, 48}); (a)'s nose band 24 in (the cowl's front half) or
   the whole cowl. (b) is plain: the period had no ID marks but the insignia.
9. **The hub:** the game's red spinner (as the other planes) or the real black hub; the yellow
   propeller tips as paint?
10. **The pylons:** model them as small blocks under the wing roots (built in, capped when empty), or
    leave them off?
11. **The guns upgrade:** the F4U-1C's four 20 mm at 650 rpm (est.) at ±6.72 and ±7.16 u (est.)?
12. **The hood's outline from above** is an estimate (no -1D top view was found at a usable size).

## National insignia and spinner (#294)

On the plain look, as approved (owner, 2026-12-09; `design/insignia.md`), laid by `core/insignia`
at real size and place, nothing enlarged, with no lettering:

- **Set:** type F, the star and bars with the blue border (by the book in 1944): both fuselage sides
  (40 in, est., at y -4.10), the upper left wing and the lower right wing (45 in, est., at
  x 11.13, y 4.08). On Glossy Sea Blue the disc and border vanish: a white star and bars, as in
  life.
- **Spinner:** the Navy's black hub {30, 30, 30} (the order of 1 February 1943).

## Sources

1. [WWII Aircraft Performance: F4U Corsair performance trials](http://www.wwiiaircraftperformance.org/f4u/f4u.html) (summaries of the Navy trials: F4U-1 No. 02155 and 02158, FG-1A No. 14575, F3A-1 No. 04691, F4U-1 No. 50030 and 55937's combat ratings)
2. [BuAer NAVAER 1335D: Airplane Characteristics & Performance, Model F4U-1D/-1C (also FG-1D), 1 August 1945, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/f4u-1d-acp.pdf) (page 1-2: loadings, performance, engine ratings, tanks, bombs and rockets; the descriptive arrangement drawing; armament and tanks)
3. [Chance Vought Report No. 6756: Detail Specification for Model F4U-1D Airplane, revised 15 February 1945, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/f4u-1d-detail-specification.pdf)
3b. [Chance Vought Report No. 6195: Detail Specification for Model F4U-1, revised 1 April 1943, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/f4u-1-detail-specification.pdf)
4. [BuAer: Airplane Characteristics & Performance, Model F4U-1, 1 March 1944, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/f4u-1-acp.pdf)
5. [NAS Patuxent River: F4U-1 No. 17930, flight test of water injection equipment, 28 April 1944, via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/f4u-1-17930.pdf)
6. [Wikipedia: Vought F4U Corsair](https://en.wikipedia.org/wiki/Vought_F4U_Corsair) (the F4U-1C and F4U-1D, the F4U-4, the F4U-1's ammunition, Lindbergh's loads, the fighter-bomber role)
7. [A&AEE Report 814, 6th part: Corsair I JT.118, handling trials (November 1943), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/jt118-handling.pdf)
7b. [A&AEE Report 814a, 4th part: Corsair F. Mk II JT.259 and JT.257, handling trials (November 1943 - January 1944), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/jt259-handling.pdf)
8. [A&AEE: Corsair F. Mk IV KD.227, level speeds with and without water injection (21 April 1945), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/kd227.pdf)
9. ["F4U using gear as dive brakes" (1998), archived](http://web.archive.org/web/20110109013613/http://homepage.eircom.net:80/~frontacs/WBStored/F4UGearAsDivebrakes.html) (quotes the Air Ministry's *Pilot's Notes for Corsair I-IV*, AP 2351A-D, August 1944, paras 7 and 44; a secondary page)
10. [NAS Patuxent River: evaluation and comparison trials of the P-51B and F4U-1 airplanes (1944), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/f4u/p-51b-f4u-1-navycomp.pdf)
10b. [NAS Patuxent River: comparative combat evaluation of the Fw 190A-4 with the F4U-1 and F6F-3 (1944), via WWII Aircraft Performance](http://www.wwiiaircraftperformance.org/fw190/ptr-1107.pdf)
11. [Wikimedia Commons: Vought F4U-1 Corsair 3-view (Kaboldy, CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Vought_F4U-1_Corsair_3-view.svg)
11b. [Wikimedia Commons: Vought F4U Corsair (Ssawka, GFDL / CC BY-SA 3.0)](https://commons.wikimedia.org/wiki/File:Vought_F4U_Corsair.png)
12. [Naval History and Heritage Command: Aircraft markings, chronology (archived 2025)](http://web.archive.org/web/20251208073803/https://www.history.navy.mil/research/histories/naval-aviation-history/aircraft-markings.html)
13. [Smithsonian NASM: Vought F4U-1D Corsair, BuNo 50375](https://airandspace.si.edu/collection-objects/vought-f4u-1d-corsair/nasm_A19610124000)
14. [Vought Heritage: Model F4U-1 Corsair specifications](https://vought.org/products/html/f4u-1spec.html); [HistoryOfWar: Chance Vought F4U Corsair statistics](https://www.historyofwar.org/articles/weapons_F4U_stats.html) (production)
15. [HistoryOfWar: Chance Vought F4U-1 Corsair](https://www.historyofwar.org/articles/weapons_F4U-1.html)
16. [Wikipedia: High Velocity Aircraft Rocket](https://en.wikipedia.org/wiki/High_Velocity_Aircraft_Rocket)
17. [Wikipedia: M2 Browning](https://en.wikipedia.org/wiki/M2_Browning) (the AN/M2 aircraft gun: 750-850 rounds a minute)
18. [Museum of Flight Digital Collections: Pilot's handbook for Navy model F4U-1, F4U-1C, F4U-1D, F3A-1, FG-1, FG-1D airplanes](https://digitalcollections.museumofflight.org/nodes/view/2829) (not read: it refused automated access)
19. [The World Wars.net (R. Aguilera): Aircraft colors and camouflage, US Navy](http://www.theworldwars.net/resources/file.php?r=camo_usn)
20. [Tommy H. Thomason: a brief F4U Corsair-oriented history of US Navy camouflage (2011)](https://thanlont.blogspot.com/2011/06/brief-f4u-corsair-oriented-history-of.html)
20b. [rec.models.scale: F4U-1D colours (1996)](https://groups.google.com/g/rec.models.scale/c/L7z2ALa5Ql0) (a newsgroup, unverified)
21. [A. Jaffer: FED-STD-595C colorimetric data (CIE XYZ), MIT](https://people.csail.mit.edu/jaffer/Color/FED-STD-595C.txt) (converted to sRGB here; approximate)
22. [W3Schools: FS 595 colours](https://www.w3schools.com/colors/colors_fs595.asp) (unofficial screen approximations)
23. [Hextoral: FS 595c 15042 Sea Blue (#3F464A)](https://hextoral.com/hex-color/3f464a/federal-std-595c/) (a paint-matching list)
