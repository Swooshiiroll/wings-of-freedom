# Japan's fighter line

Twelve fighters, 1933 to 1945, reviewed as one line. Each plane's research is in
`design/planes/<id>.md`. **Where a plane's spec and this doc differ, this doc is right**, and that
plane's builder corrects its spec from here.

## Purpose

Japan gets a line as long as the US's, Germany's and the UK's (`aircraft_roster.md`). The twelve were
researched separately, so shared questions (one gun's rate of fire, one paint) had several answers.
This doc gives each one answer, and the final `core/planes.cpp` row for every plane.

## Status

**Decided by the contributor's reviewer on 2026-12-22. The owner's confirmation is pending, on all of
it but the lower health.** Nothing here is the owner's decision unless it says so.

| What | Who decided |
|---|---|
| A2N3: its figures, look and insignia, as built | the contributor (`planes/a2n.md`); owner pending |
| Lower health for the lightly built planes (Health) | the owner agreed, 2026-12-22, as the contributor passed on |
| Everything else here | the contributor's reviewer; owner pending |
| Existing rules leaned on: plain paint (#289), one set of colours a nation (#294), order by month of entry (X7), real figures | the owner, earlier |

**(est.)** marks an estimate. Everything else has a source in the plane's spec.

## The line

| Step | `id` | Plane | Year | Top speed | Climb | Stall | Full circle | Endurance | Damage a second | Ceiling |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `a2n` | Nakajima A2N3 (Navy) | 1933 | 182 mph | 1,900 ft/min (est.) | 60 mph (est.) | 12 s (est.) | 3.0 h | 28 | 29,500 ft |
| 2 | `ki10` | Kawasaki Ki-10-II (Army) | 1937 | 249 | 2,600 (est.) | 63 (est.) | 15 (est.) | 3.2 (est.) | 28 | 32,800 |
| 3 | `a5m4` | Mitsubishi A5M4 (Navy) | 1938 | 270 | 2,790 | 63 (est.) | 14 (est.) | 2.7 (est.) | 28 | 32,150 |
| 4 | `ki27b` | Nakajima Ki-27b (Army) | 1939 | 292 | 3,300 (est.) | 65 (est.) | 12 | 1.8 (est.) | 28 | 32,900 |
| 5 | `a6m2` | Mitsubishi A6M2 Zero (Navy) | 1940 | 331 | 3,000 (est.) | 69 | 14 (est.) | 5.5 | 167 | 38,500 |
| 6 | `ki43` | Nakajima Ki-43-I Hayabusa (Army) | 1941 | 308 | 3,200 (est.) | 61 (est.) | 13 (est.) | 5.1 (est.) | 42 | 38,500 |
| 7 | `ki45` | Kawasaki Ki-45 KAI Toryu (Army, twin) | 1942 | 340 | 2,500 | 78 (est.) | 20 (est.) | 4.7 (est.) | 128 | 35,200 |
| 8 | `ki44` | Nakajima Ki-44-II Shoki (Army) | 1942 | 376 | 3,940 | 93 | 19 (est.) | 2.3 (est.) | 103 | 36,745 |
| 9 | `ki61` | Kawasaki Ki-61-I Hien (Army) | 1943 | 367 | 2,440 | 76 (est.) | 18 (est.) | 3.65 | 131 | 35,100 |
| 10 | `a6m5` | Mitsubishi A6M5 Zero (Navy) | 1943 | 351 | 3,140 | 71 | 15 (est.) | 5.5 (est.) | 156 | 38,500 |
| 11 | `ki84` | Nakajima Ki-84-I Hayate (Army) | 1944 | 388 | 3,000 (est.) | 92 | 18.5 | 3.1 (est.) | 256 | 36,100 |
| 12 | `n1k2` | Kawanishi N1K2-J Shiden Kai (Navy) | 1945 | 380 | 3,470 | 90 (est.) | 18 (est.) | 3.5 | 267 | 35,300 |

- Damage a second is the fixed guns only: rounds a minute ÷ 60 × damage a hit (Rifle 1, Heavy 2.5,
  Cannon20 8). Every such figure here is at that scale, from before the machine guns' tune (#429,
  v0.1.1-3: Rifle 3.5, Heavy 6 in a fight, Japan's too); the shop still prices guns by it.
- The hangar's three pages get four planes each: 1931-39, 1940-42, 1943-45.
- The line in code:
  `A2N3, Ki10, A5M4, Ki27b, A6M2, Ki43, Ki45, Ki44, Ki61, A6M5, Ki84, N1K2`.

## The rows for `core/planes.cpp`

Complete and final. Every row stops at `ceiling_ft`, so the later fields keep their defaults (no jet,
not secret, `PanelKind::PreWar`, no dive brake, no gunner, no attacker); only the Ki-45 sets more.
A gun is calibre, rounds a minute, rounds, side, mount, barrels.

```cpp
    {"a2n", "Nakajima A2N3", Nation::Japan, Role::Fighter, 1933,
     182.0f,
     1900.0f, // est.
     60.0f,   // est.
     12.0f,   // est.
     3.0f, 60.0f, 1,
     {{{Calibre::Rifle, 850.0f, 500, -0.45f, Mount::Fixed}, // 500 rounds est.
       {Calibre::Rifle, 850.0f, 500, 0.45f, Mount::Fixed}}},
     2, 66.0f, 2,
     40.0f, 40.0f, 60.0f, 30.0f, ModelId::A2N, 0.0f, 1.0f, 0.0f, 29500.0f},

    {"ki10", "Kawasaki Ki-10-II", Nation::Japan, Role::Fighter, 1937,
     249.0f,
     2600.0f, // est.: the published 3,280 is a mean its only trial contradicts
     63.0f,   // est.
     15.0f,   // est.: 17 measured, 8% overweight
     3.2f,    // est.
     60.0f, 1,
     {{{Calibre::Rifle, 850.0f, 450, -0.45f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 450, 0.45f, Mount::Fixed, 1}}},
     2, 0.0f, 0,
     40.0f, 40.0f, 60.0f, 30.0f, ModelId::Ki10, 0.0f, 1.0f, 0.0f, 32800.0f},

    {"a5m4", "Mitsubishi A5M4", Nation::Japan, Role::Fighter, 1938,
     270.0f,
     2790.0f,
     63.0f, // est., with its factory flaps
     14.0f, // est.
     2.7f,  // est.
     60.0f, 1,
     {{{Calibre::Rifle, 850.0f, 500, -0.4f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 500, 0.4f, Mount::Fixed, 1}}},
     2, 0.0f, 0,
     40.0f, 38.0f, 57.0f, 28.5f, ModelId::A5M, 0.0f, 1.0f, 0.0f, 32150.0f},

    {"ki27b", "Nakajima Ki-27b", Nation::Japan, Role::Fighter, 1939,
     292.0f,
     3300.0f, // est.
     65.0f,   // est., with its factory flaps
     12.0f,   // measured on a captured one
     1.8f,    // est.
     60.0f, 1,
     {{{Calibre::Rifle, 850.0f, 500, -0.95f, Mount::Fixed, 1}, // places est.
       {Calibre::Rifle, 850.0f, 500, 0.95f, Mount::Fixed, 1}}},
     2, 0.0f, 0,
     40.0f, 36.0f, 54.0f, 27.0f, ModelId::Ki27, 0.0f, 1.0f, 0.0f, 32900.0f},

    {"a6m2", "Mitsubishi A6M2 Zero", Nation::Japan, Role::Fighter, 1940,
     331.0f,
     3000.0f, // est.
     69.0f,   // with its factory flaps
     14.0f,   // est.
     5.5f, 60.0f, 1,
     {{{Calibre::Cannon20, 520.0f, 60, -4.9f, Mount::Fixed, 1},
       {Calibre::Cannon20, 520.0f, 60, 4.9f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 700, -0.62f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 700, 0.62f, Mount::Fixed, 1}}},
     4, 0.0f, 0,
     40.0f, 34.0f, 51.0f, 25.5f, ModelId::A6M2, 0.0f, 1.0f, 0.0f, 38500.0f},

    {"ki43", "Nakajima Ki-43-I Hayabusa", Nation::Japan, Role::Fighter, 1941,
     308.0f,
     3200.0f, // est.
     61.0f,   // est., with its factory flaps
     13.0f,   // est.
     5.1f,    // est.
     60.0f, 1,
     {{{Calibre::Heavy, 675.0f, 270, -0.55f, Mount::Fixed, 1}, // the rate est.
       {Calibre::Rifle, 850.0f, 500, 0.55f, Mount::Fixed, 1}}},
     2, 0.0f, 0,
     40.0f, 36.0f, 54.0f, 27.0f, ModelId::Ki43, 0.0f, 1.0f, 0.0f, 38500.0f},

    {"ki45", "Kawasaki Ki-45 KAI Toryu", Nation::Japan, Role::Fighter, 1942,
     340.0f, 2500.0f,
     78.0f, // est., with its factory flaps
     20.0f, // est.
     4.7f,  // est.
     60.0f, 2,
     {{{Calibre::Heavy, 900.0f, 250, -0.36f, Mount::Fixed, 1},
       {Calibre::Heavy, 900.0f, 250, 0.36f, Mount::Fixed, 1},
       {Calibre::Cannon20, 400.0f, 100, 0.45f, Mount::Fixed, 1},
       {Calibre::Rifle, 1000.0f, 1050, 0.0f, Mount::Dorsal, 1}}},
     4, 0.0f, 0,
     40.0f, 45.0f, 67.5f, 33.75f, ModelId::Ki45, 0.0f, 1.25f, 0.0f, 35200.0f,
     false, false, PanelKind::PreWar, 0.0f, 90.0f, 80.0f, 20.0f},

    {"ki44", "Nakajima Ki-44-II Shoki", Nation::Japan, Role::Fighter, 1942,
     376.0f, 3940.0f,
     93.0f, // with its factory flaps
     19.0f, // est.
     2.3f,  // est.
     60.0f, 1,
     {{{Calibre::Heavy, 900.0f, 250, -4.53f, Mount::Fixed, 1},
       {Calibre::Heavy, 900.0f, 250, 4.53f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 500, -0.61f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 500, 0.61f, Mount::Fixed, 1}}},
     4, 0.0f, 0,
     40.0f, 40.0f, 60.0f, 30.0f, ModelId::Ki44, 0.0f, 1.0f, 0.0f, 36745.0f},

    {"ki61", "Kawasaki Ki-61-I Hien", Nation::Japan, Role::Fighter, 1943,
     367.0f, 2440.0f,
     76.0f, // est.: 72 measured light, scaled to full weight; with its factory flaps
     18.0f, // est.
     3.65f, 60.0f, 1,
     {{{Calibre::Heavy, 900.0f, 250, -5.84f, Mount::Fixed, 1},
       {Calibre::Heavy, 900.0f, 250, 5.84f, Mount::Fixed, 1},
       {Calibre::Heavy, 675.0f, 250, -0.46f, Mount::Fixed, 1}, // the rate est.
       {Calibre::Heavy, 675.0f, 250, 0.46f, Mount::Fixed, 1}}},
     4, 0.0f, 0,
     40.0f, 36.0f, 54.0f, 27.0f, ModelId::Ki61, 0.0f, 1.0f, 0.0f, 35100.0f},

    {"a6m5", "Mitsubishi A6M5 Zero", Nation::Japan, Role::Fighter, 1943,
     351.0f, 3140.0f,
     71.0f, // 68 measured light, scaled to full weight; with its factory flaps
     15.0f, // est.
     5.5f,  // est.
     60.0f, 1,
     {{{Calibre::Cannon20, 480.0f, 100, -4.96f, Mount::Fixed, 1},
       {Calibre::Cannon20, 480.0f, 100, 4.96f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 700, -0.55f, Mount::Fixed, 1},
       {Calibre::Rifle, 850.0f, 700, 0.55f, Mount::Fixed, 1}}},
     4, 0.0f, 0,
     40.0f, 32.0f, 48.0f, 24.0f, ModelId::A6M5, 0.0f, 1.0f, 0.0f, 38500.0f},

    {"ki84", "Nakajima Ki-84-I Hayate", Nation::Japan, Role::Fighter, 1944,
     388.0f,
     3000.0f, // est.
     92.0f,   // 90 measured at 7,900 lb, scaled to 8,297; with its factory flaps
     18.5f,
     3.1f, // est.
     60.0f, 1,
     {{{Calibre::Cannon20, 750.0f, 150, -5.02f, Mount::Fixed, 1},
       {Calibre::Cannon20, 750.0f, 150, 5.02f, Mount::Fixed, 1},
       {Calibre::Heavy, 675.0f, 350, -0.65f, Mount::Fixed, 1}, // the rate est.
       {Calibre::Heavy, 675.0f, 350, 0.65f, Mount::Fixed, 1}}},
     4, 0.0f, 0,
     40.0f, 36.0f, 54.0f, 27.0f, ModelId::Ki84, 0.0f, 1.0f, 0.0f, 36100.0f},

    {"n1k2", "Kawanishi N1K2-J Shiden Kai", Nation::Japan, Role::Fighter, 1945,
     380.0f, 3470.0f, // both from its handling manual's approximate values
     90.0f,           // est., with its factory flaps
     18.0f,           // est.
     3.5f, 60.0f, 1,
     {{{Calibre::Cannon20, 500.0f, 200, -5.68f, Mount::Fixed, 1},
       {Calibre::Cannon20, 500.0f, 200, 5.68f, Mount::Fixed, 1},
       {Calibre::Cannon20, 500.0f, 250, -6.45f, Mount::Fixed, 1},
       {Calibre::Cannon20, 500.0f, 250, 6.45f, Mount::Fixed, 1}}},
     4, 0.0f, 0,
     40.0f, 34.0f, 51.0f, 25.5f, ModelId::N1K2, 0.0f, 1.0f, 0.0f, 35300.0f},
```

**What changes from the provisional rows** (commit `d5c8366`), besides the order of the planes:

| Plane | Changes |
|---|---|
| `a2n`, `ki27b` | none |
| `ki10` | climb 3,280 → 2,600 |
| `a5m4` | turn 13 → 14; bombs 66 × 2 → none |
| `a6m2` | turn 15 → 14; 7.7 mm rounds 500 → 700; ceiling 32,800 → 38,500; cannon listed first |
| `ki43`, `ki45` | name |
| `ki44` | name; 12.7s listed first |
| `ki61` | name; nose guns 600 → 675; endurance 3.6 → 3.65; wing guns listed first |
| `a6m5` | bombs 132 × 2 → none |
| `ki84` | name; nose guns 750 → 675; stall 90 → 92; cannon listed first |
| `n1k2` | name; top speed 369 → 380; climb 2,900 → 3,470 |

**Gun order:** the pair that does the most damage comes first, because auto-targeting and the
computer's pilots aim with `guns[0]`'s round.

**Beside the rows:**

- **Factory flaps** (`factory_flaps`): all but the A2N3 and Ki-10, as already in the code. Those two
  join `takes_flaps`, so they can buy them.
- **Short names:** add " Zero", " Hayabusa", " Toryu", " Shoki", " Hien", " Hayate" and " Shiden Kai"
  to `model_name`'s nicknames.
- **Two sprite cells:** the Ki-45, the A6M2 and the Ki-61 (both 30.3 u across).
- **`kNetProtocol`** (`core/net_msg.hpp`) is 15 for all twelve and the rules' tick: 14 is #408's gun slots.

## Decisions for the whole line

### Guns

| Gun | Free-firing | Synchronised | Why |
|---|---|---|---|
| 7.7 mm Type 89, Type 97 | | **850** | the A2N3's, already agreed |
| 7.92 mm Type 98 (Ki-45's rear) | **1,000** | | published; the MG 15's copy |
| **12.7 mm Ho-103** | **900** | **675 (est.)** | below |
| **20 mm Ho-5** | **750** | **560 (est.)** | 750 is a Japanese Army figure, and the lowest usual one. 560 is three quarters of it, a little above the published 500 |
| 20 mm Type 99 Mark 1 (A6M2) | **520** | never | published; the same as the game's MG FF, also an Oerlikon |
| 20 mm Type 99 Mark 2 | **480** drum-fed (A6M5), **500** belt-fed (A6M5a, N1K2-J) | never | published |
| 20 mm Ho-3 (Ki-45) | **400** | never | published. Its drum changes aren't in the game |
| 13 mm Type 2, 13.2 mm Type 3 (upgrades) | **900**, **800** | **675**, **600** (est.) | the same three quarters |

- **Why 675:** the Ho-103 is a Browning action. The game's own Browning, the .50, goes from 800 in a
  wing to 600 behind a propeller on the P-36A and P-40B: three quarters.
  - **400** is published, but the page that gives it disputes it.
  - **750** (`ki84.md`) borrows the ratio of the German guns, which fired electrically.
  - **600** (`ki61.md`) copies the .50's number instead of its ratio.
- **The readout:** a Japanese `Heavy` gun reads **"12.7"** in metric, as a German one reads "13", and
  ".50" in imperial. The Ki-45's 7.92 mm will read "7.7": accepted, it's one gun.
- **No new calibre.** The 37 mm Ho-203 and 40 mm Ho-301 fit none of the game's: the owner's call
  (below).

### Paint and insignia

| What | Value | Where |
|---|---|---|
| **Army grey-green** | **{177, 196, 177}** | Ki-10, Ki-27b and Ki-45 all over; the fabric control surfaces of the Ki-43, Ki-44 and Ki-61 |
| **Hinomaru red** | **`kJpRed` {172, 58, 59}** | every plane, Army and Navy |
| **Border white** | **`kJpWhite` {236, 236, 232}** | the borders below |
| Bare metal | `kSilver` {182, 186, 192} | Ki-43, Ki-44 and Ki-61; under the N1K2-J |
| Army propeller brown | {79, 58, 53} | spinners of the Ki-45, Ki-44 and Ki-61 |

- **The grey-green:** a published rendering of the paint standard, already used by three specs, and
  clearly not silver in play. `ki27b.md`'s {195, 205, 193} is numerically nearer the same chip, but
  close to white and to silver on screen. **The owner's eye is wanted.**
- **One red:** the Army had a slightly more orange chip, but `insignia.md` gives a nation one set of
  colours.
- **White borders, 75 mm (0.19 u):**

  | Plane | Fuselage | Wing tops | Under the wings |
  |---|---|---|---|
  | A6M5 | yes | yes | no |
  | Ki-84 | yes | yes | no |
  | N1K2-J | yes | **no**, as both restored aircraft | no |
  | all others | no | no | no |

- **Yellow leading edges: off, on every plane.** They're a recognition mark, not insignia; the Spitfire
  Vb's and IX's are off; and yellow is Germany's ID colour here. They were ordered for all aircraft in
  October 1942, so they suit the looks (#290).
- **Red Navy tails** (A2N3, A5M4): **on**. It was a safety colour for the whole service, not a unit's.
  Whether #289 allows it is the owner's call.
- **Off everywhere:** white fuselage bands, white panels behind the discs, unit marks and codes.

### The Ki-43-I's finish: natural metal

**Awaiting the owner's confirmation.** This replaces `ki43.md`'s dark green.

| Where | Colour |
|---|---|
| Whole airframe, spinner | natural metal, `kSilver` {182, 186, 192} |
| Ailerons, elevators, rudder | Army grey-green {177, 196, 177} |
| Top of the cowling to the windscreen | black anti-glare {65, 65, 64} |
| Exhausts, gun troughs, wheels | `kDark` |

**Why:** the plain look is the factory finish (#289), and for a Ki-43-I delivered in 1941 the sources
say that was metal. The dark green was put on by units, just before the war.

| Evidence | What it says |
|---|---|
| Aviation of Japan (`ki43.md` [L]) | a Ki-43-I of the 64th Sentai in autumn 1941, "in overall natural metal prior to the application of dark green" |
| F. Weill, on a forum (`ki44.md` [P2]) | from the Hayabusa on, single-engine fighters left the factory in bare metal with grey-green fabric; units added camouflage |
| Two photos captioned Ki-43-I (`ki43-4`, `ki43-8`) | bare metal, with a dark panel ahead of the windscreen. Undated |

**How sure:**

- **Natural metal: high.** Three kinds of source agree. None is an official document.
- **Grey-green control surfaces: medium.** One forum account. The photos are black and white, and the
  rudder is only a little darker than the fin.
- **The black panel: medium.** From the photos only.

**In play:** from above it no longer looks like the dark A6M5 or Ki-84. It now shares bare metal with
the Ki-44 and Ki-61. Its spinner is metal and theirs are brown, and its wing discs have no fuselage
ones beside them; the outlines must do the rest. The two Zeros stay as their specs have them: olive-grey
with plain discs, and dark green with white-ringed ones.

**The dark green {50, 63, 51} over metal** is its Ace look's (#290, `looks/jp.md`).

### Turn times

Trials first, then ratios from trials, then a rough sum. Only the Ki-27b's and Ki-84's figures were
measured on the version in the game at about its normal weight.

| Plane | Full circle | From |
|---|---|---|
| Ki-27b | **12** | a Soviet trial of a captured one: 12 s, 11 at best, three circles in 37 s |
| A2N3 | **12 (est.)** | kept |
| Ki-43-I | **13 (est.)** | reported just behind the Ki-27 (14.0 against 13.0 s, on a forum), scaled to the Ki-27b's 12 |
| A5M4 | **14 (est.)** | the Army's 1937 trial: the A5M's sister, the Ki-33, took 9.8 s to the Ki-27's 8.1. On the Ki-27b's 12 that's 14.5. The weaker A5M2b measured 15. A sum gives 12, so 13 can be argued |
| A6M2 | **14 (est.)** | less wing loading than the A6M5, so it must turn tighter |
| A6M5 | **15 (est.)** | US Navy trials against the F4U-1D, F6F-5 and FM-2 give 13.6 to 15.8 |
| Ki-10-II | **15 (est.)** | 17 measured, 8% overweight |
| Ki-61-I | **18 (est.)** | sums of 16.5 to 18. The US trial compared turning circles, not times, and flew it 750 lb light |
| N1K2-J | **18 (est.)** | about the Ki-84's wing loading, and combat flaps |
| Ki-84-I | **18.5** | its manual: 17.05 s left, 20.0 s right |
| Ki-44-II | **19 (est.)** | sums of 17 to 20 |
| Ki-45 | **20 (est.)** | the twins' rule |

Trust the order more than the figures: each estimate is good to about 1 to 2 s.

### Climb

**One rule: a sourced sea-level rate if there is one. If not, the mean from the time to height, raised
by about a tenth** (a fifth for the Ki-84, as the F4U-1D and Fw 190A-8).

| Plane | ft/min | From |
|---|---|---|
| Ki-10-II | **2,600 (est.)** | below |
| A5M4 | **2,790** | published. It's barely over the mean of 2,747, so it may be a rounded mean; the rule would give about 3,000 |
| Ki-27b | **3,300 (est.)** | mean 3,057, raised |
| A6M2 | **3,000 (est.)** | mean 2,640, raised; the US measured 2,750 |
| Ki-43-I | **3,200 (est.)** | mean 2,983, raised |
| Ki-45 | **2,500** | US sheet, military power |
| Ki-44-II | **3,940** | published; a later US sheet has 3,640 at sea level and 4,220 at 7,000 ft |
| Ki-61-I | **2,440** | US sheet. The Japanese times disagree: 6,000 m in 8 min 30 s fits it, 5,000 m in 5 min 31 s would give about 3,250 |
| A6M5 | **3,140** | US calculation, at emergency power; the rule gives about 3,100 |
| Ki-84-I | **3,000 (est.)** | mean 2,461, raised by a fifth, and a US manual's "approximately 3,000" |
| N1K2-J | **3,470** | its manual: 3,000 m in 2 min 50 s |

**The Ki-10's published 3,280 isn't believable as it stands.** It is "5,000 m in 5 minutes", a mean.
The only trial, Soviet, found the captured one much worse than the I-15 in the vertical, and an I-15
took 6.2 minutes. It was 8% overweight, which doesn't cover the gap. `ki10.md`'s sum gives about 2,500
on its rivals' footing. 2,600 still leads the P-26A, He 51B and Gauntlet.

### The two Zeros on one basis

- **Ceiling 38,500 ft for both:** a US trial of the A6M2 found about 38,500, and the Navy's figure for
  the A6M5 is 11,740 m (38,517 ft). The Japanese A6M2 figure is 10,080 to 10,300 m, on an unknown basis.
- **7.7 mm rounds 700 for both:** the Japanese tables, and a US sheet for the A6M5. Another US sheet and
  the captured A6M2 have 500.

### The Ki-84 and the N1K2-J

**380 mph and 3,470 ft/min for the N1K2-J, 388 and 3,000 for the Ki-84, and no swap.**

- **Compare like with like.** The Ki-84's 388 is the figure in its handling manual. Japanese Wikipedia
  credits it to a prototype and puts production aircraft near 580 km/h (360 mph).
- **The N1K2-J's own manual** gives an "approximate" 330 knots (380 mph) at 6,000 m, at its restricted
  engine rating. `n1k2.md` proposed 369 instead, which was measured at full load.
- **400 is a calculation** at light weight and full rating: the engine upgrade.
- **380 isn't a measurement.** The manual's column for measured figures is blank. If the owner wants
  measured figures only, it's 369 and 2,900.
- **The order stands:** 1944 then 1945, and the N1K2-J climbs better and hits a little harder.

### Order and years

- **The Ki-45 moves to step 7 and the Ki-44 to step 8.** The owner's rule is year, then month: the Ki-45
  was adopted in February 1942, the Ki-44-II in December. It also puts the twin beside the P-38F.
- **The Ki-61 stays at 9, before the A6M5.** The A6M5 dates from August 1943 and the Ki-61 Otsu from
  September, but the Hien was fighting from spring 1943.
- **Every proposed year stands.** The A6M2 is 1940, though the Model 21 came late that year.

### Bombs from the start

**Only the A2N3 has them.** The game gives factory bombs to the P-12E and P-26A at steps 1 and 2, and
after that only to types that attacked the ground. The A5M4's and A6M5's real racks become their bombs
upgrade.

### Fairness

Real figures stay real. The levers used are the sub-variant, the real gun fits and factory armour.

- **Ki-43-I (42 a second, rivals 127 to 462): stays the Otsu.** The Hei is only 56, and the best study
  of its guns supports the mixed pair. Its upgrade ladder gets **two gun steps:** the Hei's 2 × 12.7 mm,
  then **the 2 × 20 mm Ho-5 of the Ki-43-III prototypes (149)**. The P-36A already has a prototype's
  guns as a real fit.
- **Ki-44-II (103, rivals 40 to 267): stays the Ko,** the only II of 1942. The Hei's 4 × 12.7 mm (131)
  is the upgrade.
- **Ki-61-I (131, rivals 156 to 347): stays the Otsu,** whose figures these are. The Hei's MG 151/20s
  (243) are the upgrade.
- **Factory armour follows the owner's rule for the other nations.** The P-40E, F4F-4 and P-38F of 1942 come with
  their kit fitted; none of the fighters of 1943-45 does (owner, 2026-12-07): the real kit is a fit to buy, and
  weighs nothing, being in the plane's figures. So the Ki-44-II of 1942 has its kit, and the three after it buy theirs.

| Plane | Real factory kit | In the game |
|---|---|---|
| Ki-44-II | 13 mm behind the head and back; sealed tanks | fitted and free |
| Ki-61-I | seat and head plates; the radiator plate, from No. 514; sealed tanks | to buy, weightless |
| Ki-84-I | 13 mm plate and armour glass; sealed tanks | to buy, weightless |
| N1K2-J | armoured windscreen; a US examination said its tanks didn't seal | to buy, weightless, as the Mosquito's |
| all others, the Ki-43-I too | none | field plates, and later variants' kits |

One source gives the Ki-43-I light sealed tanks and three don't, so they're its upgrade, not factory-fitted.

## Balance

Top speed (mph) / climb (ft/min) / full circle (s) / damage a second. The rivals' are from
`core/planes.cpp`.

| Step | Japan | US | Germany | UK |
|---|---|---|---|---|
| 1 | A2N3 182/1,900/12/28 | P-12E 189/1,920/12/33 | Ar 65E 186/2,086/13/33 | Fury I 207/2,260/13/28 |
| 2 | Ki-10-II 249/2,600/15/28 | P-26A 234/2,360/16/33 | He 51B 205/2,340/13/33 | Gauntlet II 230/2,300/13/28 |
| 3 | A5M4 270/2,790/14/28 | P-36A 313/3,400/16/42 | Bf 109B 292/2,200/18/33 | Gladiator I 253/2,300/13/55 |
| 4 | Ki-27b 292/3,300/12/28 | P-40B 352/2,860/18/130 | Bf 109E-3 345/2,840/21/172 | Hurricane I 316/2,610/17/153 |
| 5 | A6M2 331/3,000/14/167 | P-40E 362/2,400/20/200 | Bf 110C 336/2,165/22/221 | Spitfire I 354/2,895/17/153 |
| 6 | Ki-43-I 308/3,200/13/42 | F4F-4 318/1,820/18/200 | Bf 109F-4 395/3,650/21/127 | Beaufighter I 323/1,850/24/462 |
| 7 | Ki-45 340/2,500/20/128 | P-38F 395/3,000/21/228 | Fw 190A-3 375/3,050/21/359 | Hurricane IIc 327/2,490/18/347 |
| 8 | Ki-44-II 376/3,940/19/103 | P-47D 433/2,750/21/267 | Ju 87D 255/1,500/22/40 | Spitfire Vb 371/3,250/17/250 |
| 9 | Ki-61-I 367/2,440/18/131 | F6F-3 380/2,900/19/200 | Bf 109G-6 398/3,350/22/156 | Typhoon Ib 394/2,790/21/347 |
| 10 | A6M5 351/3,140/15/156 | P-51B 441/3,600/21/133 | Fw 190A-8 405/3,500/22/436 | Spitfire IX 403/3,860/17/250 |
| 11 | Ki-84-I 388/3,000/18.5/256 | F4U-1D 409/3,370/19/200 | Fw 190F-8 395/2,350/24/249 | Mosquito FB.VI 378/2,850/24/423 |
| 12 | N1K2-J 380/3,470/18/267 | P-51D 437/3,600/21/200 | Fw 190D-9 407/3,350/22/249 | Tempest V 432/4,380/21/347 |

- **The line's character:** from step 4 it nearly always turns tightest, and it's usually slower and
  lighter-gunned than its rivals until 1944.
- **Weakest spots:**
  - **Step 4, Ki-27b:** about a fifth of its rivals' fire, and the slowest. Its circle and climb are the
    best.
  - **Step 6, Ki-43-I:** the slowest, with a third of the next lowest fire. **The likeliest to feel
    unfair;** its second gun step is there for that.
  - **Step 9, Ki-61-I:** the slowest, the poorest climb and the least fire.
  - **Step 10, A6M5:** 52 mph slower than the next slowest.
  - **Step 12, N1K2-J:** 27 mph slower than the next slowest.
- **Strongest spots:** the A6M2 at step 5 (best circle, best climb, cannon) and the Ki-84 at step 11
  (tightest circle, second in fire).

## Upgrades: the direction for each plane

Built from `design/ladders/<id>.md`, which hold the final names and figures. R is a real fit of the type or a close variant, F a field mod. The bomb sight,
fire suppression and ammunition boxes are as on every plane. **"Factory"** needs nothing bought.

| Plane | Guns (damage a second) | Engine | Fuel | Armour | Bombs | Flaps |
|---|---|---|---|---|---|---|
| A2N3 | + 2 wing 7.7 mm, F (57) | 730 hp Hikari, A4N1, R | wing tanks, A4N1, R | seat plate, F | 2 × 60 kg, A4N1, R | F |
| Ki-10-II | + 2 wing 7.7 mm, F (57) | 950 hp Ha-9-II Otsu, Kai, R | belly tank, F | seat plate, F | 2 × 30 kg, F | F |
| A5M4 | 1: + 2 wing 7.7 mm, F (57). 2: 2 wing 20 mm, A5M1a, R (167) | boosted Kotobuki 41, F | 160 L drop tank, R | seat plate, F | 1: 2 × 30 kg, R. 2: 2 × 60 kg, F | Factory |
| Ki-27b | 12.7 mm for one 7.7, R (42) | 980 hp Ha-25, F | 2 × 130 L drop tanks, R | seat plate, F | 4 × 25 kg, R | Factory |
| A6M2 | 100-round drums, R (167, for longer) | 1,130 hp Sakae 21, A6M3, R | 330 L drop tank, R | seat plate, F | 1: 2 × 60 kg, R. 2: 1 × 250 kg, R | Factory |
| Ki-43-I | 1: 2 × 12.7 mm, Hei, R (56). 2: 2 × 20 mm Ho-5, III prototypes, R (149) | 1: 1,150 hp Ha-115, II, R. 2: 1,190 hp Ha-115-II, III, R | 2 × 200 L drop tanks, R | 13 mm seat plate, II, R; sealed tanks | 1: 2 × 30 kg, R. 2: 2 × 250 kg, II, R | Factory |
| Ki-45 | 2 × 20 mm Ho-5 in the nose, F (253) | 1: thrust stacks, R. 2: 2 × 1,500 hp Ha-112-II, planned, R | 2 × 200 L drop tanks, R | 17 mm plate, R; sealed tanks, R | 1: 2 × 50 kg, R. 2: 2 × 250 kg, R | Factory |
| Ki-44-II | 4 × 12.7 mm, Hei, R (131) | 1: thrust stacks, late Hei, R. 2: 2,000 hp Ha-145, Ki-44-III, R | 2 × 130 L drop tanks, R | Factory | 1: 2 × 100 kg, R. 2: 1 × 250 kg, R | Factory |
| Ki-61-I | 2 wing MG 151/20, Hei, R (243) | 1,500 hp Ha-140, Ki-61-II, R | 1: 200 L fuselage tank, Ko, R. 2: 2 × 200 L drop tanks, R | the real kit, R | 1: 2 × 100 kg, R. 2: 2 × 250 kg, R | Factory |
| A6M5 | 1: belt-fed 20 mm, 125 rounds, 52a, R (162). 2: a 13.2 mm for one 7.7, 52b, R (172). 3: + 13.2 mm in each wing, no 7.7s, 52c, R (200) | 1,540 hp Kinsei 62, A6M8 prototypes, R | 320 L belly tank, R | seat plate and glass, 52c, R | 1: 2 × 60 kg, R. 2: 1 × 250 kg, R | Factory |
| Ki-84-I | 4 × 20 mm, Otsu, R (349) | Ha-45-21 at full boost, R | 2 × 200 L drop tanks, R | the real kit, R | 2 × 250 kg, R | Factory |
| N1K2-J | + 2 × 13 mm in the nose, N1K3-J, R (about 317) | Homare 21 at full rating (400 mph), then Homare 23, R | 400 L drop tank, R | the real windscreen, R; sealed tanks, N1K3-J, R | 1: 4 × 60 kg, R. 2: 2 × 250 kg, N1K2-Ja, R | Factory |

- The Ki-45 also has its **REAR GUNNER** row.
- The N1K2-J with nose guns has six guns and the code holds four, so each wing's cannon pair up as one
  entry: 1,000 rounds a minute, 450 rounds, 2 barrels.
- The Ki-84 Otsu's nose cannon fire at 560 (est.), not the 625 in its spec.

## Plane by plane

Each spec's open questions by number, then what its builder corrects. "The issue" means whether the
plane gets its own GitHub issue: the owner's to say, for all of them.

### A2N3 (`a2n`)

- **1, the plane:** right for step 1.
- **2 to 10 and 13:** as the contributor approved. **14:** built, and now "12.7" joins it.
- **11, guns upgrade:** two wing guns.
- **12, the A4N1's fits:** they count as R. If the A4N1 becomes a step, it stops lending them.
- **15, sound:** done by `wof-sound` (`sound_engines.md`, Japan's engines); the owner is still to listen.

Corrections: none to the row.

### Ki-10-II (`ki10`)

- **1, variant and year:** Ki-10-II, 1937. The I has no trial.
- **2, climb:** 2,600 (est.).
- **3, turn:** 15 (est.).
- **4, ceiling:** 32,800. The trial's 9,200 m, brought to normal weight, supports it, not 37,700.
- **5, stall and endurance:** 63 mph and 3.2 h (est.).
- **6, grey-green:** {177, 196, 177}.
- **7, red:** `kJpRed`.
- **8, bombs upgrade:** F. One source isn't enough for R.
- **9, front view:** good enough to build from.

Corrections: the climb.

### A5M4 (`a5m4`)

- **1, variant and year:** A5M4, 1938.
- **2, turn:** 14 (est.).
- **3, stall:** 63 (est.).
- **4, belly tank:** the fuel upgrade; not on the model.
- **5, bombs from the start:** no.
- **6, red tail:** the whole tail, as the photos show, though the A2N3's is fin and rudder only.
- **7, guns upgrade:** wing 7.7s first, then the 20 mm pair at 520 rounds a minute, 60 rounds (est.).
- **8, engine upgrade:** its own Kotobuki 41 boosted, F, as the Ar 65E's and He 51B's engines are. The
  Ki-33's Ha-1a is no stronger than the Kotobuki 41, and the Ka-14 prototypes' heavier Hikari has no
  printed performance (`design/ladders/a5m4.md`).
- **9, sound:** `wof-sound`'s.

Corrections: turn, bombs, and its comparison table.

### Ki-27b (`ki27b`)

- **1, the plane:** right for step 4, and weak in guns (Balance).
- **2, turn:** 12, the trial's usual figure.
- **3, top speed:** 292, the service figure, not the captured one's 276.
- **4, climb:** 3,300 (est.).
- **5, stall:** 65 (est.).
- **6, ceiling:** 32,900, measured.
- **7, bombs:** the upgrade.
- **8, grey-green:** {177, 196, 177}, not {195, 205, 193}.
- **9, red:** `kJpRed`.
- **10, white tail band:** off.
- **11, engine upgrade:** the Ki-43's Ha-25, F. The Kai was hardly faster.
- **12, Ho-103:** 675 synchronised, 250 rounds (est.).
- **13, guns' place:** ±0.95 (est.).

Corrections: the grey-green.

### A6M2 (`a6m2`)

- **1, variant and year:** Model 21, 1940.
- **2, turn:** 14 (est.).
- **3, top speed:** 331.
- **4, climb:** 3,000 (est.).
- **5, ceiling:** 38,500.
- **6, grey:** {144, 136, 111}.
- **7, 7.7 mm rounds:** 700.
- **8, wing discs:** 0.90 m; the place is (est.).
- **9, bombs:** none as built.
- **10, toughness:** 85% of a fighter's HP (Health, below), and no armour or sealed tanks.
- **11, guns upgrade:** the 100-round drum is enough, as it's already the strongest plane of the line's
  first half.
- **12, sound:** `wof-sound`'s.

Corrections: turn, ceiling, rounds.

### Ki-43-I (`ki43`)

- **1, sub-variant:** Otsu.
- **2, guns upgrade:** both, as two steps.
- **3, Ho-103:** 675 (est.).
- **4, turn:** 13 (est.).
- **5, climb, stall and endurance:** 3,200, 61 and 5.1 (all est.).
- **6, finish:** **natural metal** (above; awaiting the owner).
- **7, upper wing discs:** 2.8 u, as the underside's.
- **8, bombs from the start:** none.
- **9, the plane:** right for step 6 as history, and the weakest there.

Corrections: name; the finish, with its reasons; sealed tanks as an upgrade, not factory-fitted.

### Ki-45 (`ki45`, now step 7)

- **1, variant and year:** the Ko, 1942.
- **2, guns upgrade:** two Ho-5s in the nose, F, unless the owner adds a slow 37 mm.
- **3, top speed:** 340.
- **4, turn:** 20 (est.).
- **5, stall and endurance:** 78 and 4.7 (est.).
- **6, Ho-3:** 400.
- **7, rear gun's arc:** the real 90, 80, 20.
- **8, armour:** an upgrade, and sealed tanks too. The source describes later aircraft.
- **9, grey-green:** {177, 196, 177}.
- **10, spinners:** dark brown.
- **11, red:** `kJpRed`.
- **12, `size`:** 1.25; HP 40, 45, 67.5 and 33.75: a twin's for that size, at 90% (Health, below).

Corrections: the step and its comparison table.

### Ki-44-II (`ki44`, now step 8)

- **1, the plane:** right for the line, at step 8.
- **2, variant and year:** II Ko, 1942.
- **3, stall:** 93.
- **4, turn:** 19 (est.).
- **5, endurance:** 2.3 (est.).
- **6, 7.7 mm rounds:** 500, by the US sheets. One figure for every gun (250) looks copied across.
- **7, Ho-103:** 900 free, 675 synchronised (est.).
- **8, light guns:** accepted. Its climb is the best of the step by about 700 ft/min.
- **9, upgrades:** the Hei's guns; thrust stacks, then the Ki-44-III's engine.
- **10, leading edges:** off.
- **11, control surfaces:** grey-green {177, 196, 177}.
- **12, readout:** "12.7".
- **13, sound:** `wof-sound`'s.

Corrections: the step and its comparison table (now the P-47D, Ju 87D and Spitfire Vb); gun order.

### Ki-61-I (`ki61`)

- **1, the step:** 9, by date.
- **2, variant:** Otsu.
- **3, top speed and climb:** 367 and 2,440.
- **4, turn:** 18 (est.).
- **5, synchronised Ho-103:** 675 (est.).
- **6, paint:** bare metal.
- **7, leading edges:** off.
- **8, spinner:** dark brown.
- **9, guns upgrade:** the Hei's MG 151/20s.
- **10, bombs upgrade:** both, as two steps.
- **11, wing hinomaru:** 0.9 m (est.).
- **12, readout:** "12.7".

Corrections: nose guns, endurance; **grey-green ailerons, elevators and rudder**, by the same factory
practice as the Ki-43 and Ki-44; the Bf 109G-6's ceiling is 36,700 ft in the code, not 36,400; the US
trial's turning circle was flown at 6,150 lb.

### A6M5 (`a6m5`)

- **1, the plane:** right for step 10.
- **2, variant:** the plain Model 52.
- **3, name:** "Mitsubishi A6M5 Zero".
- **4, top speed:** 351.
- **5, turn:** 15 (est.).
- **6, endurance:** 5.5 (est.).
- **7, ceiling:** 38,500.
- **8, bombs from the start:** none.
- **9, leading edges:** off.
- **10, spinner:** bare metal.
- **11, underside:** {139, 136, 127}.
- **12, cowling:** the chip's black, `kJpBlack`.
- **13, guns upgrade:** both, as two steps.
- **14, engine upgrade:** the Kinsei 62 counts as R, as other prototypes' fits do.

Corrections: bombs. **Its step 10 rival is the Fw 190A-8** (405 mph, 436 a second), not the F-8, which
is step 11.

### Ki-84-I (`ki84`)

- **1, the plane:** the Ko, step 11.
- **2, top speed:** 388.
- **3, turn:** 18.5.
- **4, climb and endurance:** 3,000 and 3.1 (est.).
- **5, rates:** Ho-103 675 synchronised (est.), Ho-5 750 in the wings.
- **6, scheme:** olive brown {89, 84, 75} over grey {139, 136, 127}.
- **7, red and white:** `kJpRed` and `kJpWhite`, not {187, 76, 64} and {230, 230, 222}.
- **8, leading edges:** off.
- **9, readout:** "12.7".
- **10, guns upgrade:** the Otsu.
- **11, sound:** `wof-sound`'s.

Corrections: nose guns, stall, red, white; armour is factory-fitted. **388 mph is the manual's figure,
which its own source [B] credits to a prototype; "a service aircraft" isn't supported.**

### N1K2-J (`n1k2`)

- **1, the plane:** right for step 12.
- **2, speed and climb:** 380 and 3,470. The spec's 3,400 for that pair is under the manual's own mean
  to 3,000 m (3,474).
- **3, order:** no swap.
- **4, variant and year:** N1K2-J with the broad fin, 1945.
- **5, turn:** 18 (est.).
- **6, combat flaps:** the factory-flap rule.
- **7, stall:** 90 (est.).
- **8, endurance:** 3.5.
- **9, rate of fire:** 500.
- **10, green:** {70, 77, 68}, the A6M5's.
- **11, spinner:** dark green.
- **12, wing-top border:** none.
- **13, leading edges:** off.
- **14, guns upgrade:** the two 13 mm nose guns.
- **15, wings' rise:** 5.4°, as drawn.
- **16, sound:** `wof-sound`'s.

Corrections: speed, climb; the border's white is `kJpWhite`; the armoured windscreen is factory-fitted;
"adopted January 1945" is disputed in its own source's footnote.

## Health

**In the game. The owner agreed to it, 2026-12-22** (passed on by the contributor). Nine of the twelve have
less health than the owner's rule for fighters (X1: engine 40, each wing 40, fuselage 60, tail 30; a twin
gets more for its size), because they were built lighter. No other nation has this. The exact numbers are
the contributor's reviewer's: **playtest them.**

**Where the numbers come from:** how much aircraft there was for its size, which is the empty weight for
each square metre of wing, against the average of the plane's rivals at its step (not the Ju 87D, and the
Ki-45 against the four twins). A plane built lighter than its rivals loses **half** the difference, to the
nearest 5%. None goes above 100%. Engines stay at 40, as they do on the twins: the engines weren't flimsier.

**The Ki-27b and Ki-43-I have 90%,** not the 75% and 80% the sum gives. They already have the least fire
at their steps, so the full cut would hit the weakest planes hardest.

| Step | Plane | Empty, kg | kg/m² | Rivals' kg/m² | Health | Each wing | Fuselage | Tail |
|---|---|---|---|---|---|---|---|---|
| 1 | A2N3 | 1,045 | 53 | 48 | **100%** | 40 | 60 | 30 |
| 2 | Ki-10-II | 1,360 | 59 | 56 | **100%** | 40 | 60 | 30 |
| 3 | A5M4 | 1,216 | 68 | 80 | **95%** | 38 | 57 | 28.5 |
| 4 | Ki-27b | 1,110 | 60 | 113 | **90%** (sum: 75%) | 36 | 54 | 27 |
| 5 | A6M2 | 1,680 | 75 | 111 | **85%** | 34 | 51 | 25.5 |
| 6 | Ki-43-I | 1,580 | 72 | 129 | **90%** (sum: 80%) | 36 | 54 | 27 |
| 7 | Ki-45 (100% is 50, 75, 37.5) | 3,695 | 115 | 146 | **90%** | 45 | 67.5 | 33.75 |
| 8 | Ki-44-II | 2,095 | 140 | 131 | **100%** | 40 | 60 | 30 |
| 9 | Ki-61-I | 2,380 | 119 | 142 | **90%** | 36 | 54 | 27 |
| 10 | A6M5 | 1,876 | 88 | 144 | **80%** | 32 | 48 | 24 |
| 11 | Ki-84-I | 2,660 | 127 | 154 | **90%** | 36 | 54 | 27 |
| 12 | N1K2-J | 2,660 | 113 | 165 | **85%** | 34 | 51 | 25.5 |

**How sure:** the order is fair, the exact percentages are a judgement (halving the difference is a choice,
not a measurement). Empty weights aren't all counted the same way: the Bf 109F-4's includes its equipment,
and the British ones are partly tare weights. The weights are from each plane's spec, but three are commonly
published figures the specs don't have: the A2N's (its A2N1), the A6M2's and the P-47D's. A small wing
raises the figure, which flatters the Ki-44.

**What to watch in playtests:**

- **It counts lightness twice.** Most of these planes already have no factory armour or sealed tanks.
- **Collisions.** In a mid-air collision the plane with less health left breaks. Undamaged, a player's
  standard fighter has 210 and an enemy's 195, so the player's wins. The Ki-27b, Ki-43, Ki-61 and Ki-84
  (193), A6M2 and N1K2-J (184.5) and A6M5 (176) now lose to one. The A5M4 (201.5) and Ki-45 still win.
- **It isn't only Japan.** By the same measure other nations' heavy fighters should gain, the P-47D most.

## In the game

Switched on, 2026-12-22 (the owner's confirmation pending):

- **The hangar, saves and menus:** Japan is the fourth nation tab. A save keeps its points and planes
  under `jp`, and a save from before starts Japan fresh, with the A2N3.
- **Who it fights:** as Axis, a Japanese pilot meets the US and the UK. An Allied pilot now meets
  Germany or Japan at random, unless one is unticked in the rules (`bots_and_rules.md`). Multiplayer
  still fights Germany alone unless Japan is ticked.
- **Paint looks:** an Ace and a Tour Complete for each (`looks/jp.md`).
- **Gun sounds:** every gun has its real one, six of them new (`sound_guns.md`, Japan's guns).
- **Flak and bomb:** its own (`planes.md`, Japan's guns; `bomb_effects.md`, Japan's bomb).
- **Over the same European farmland,** until the Pacific map.
- **No bombers yet:** bombers are out of the game for now (#283). Japan needs its own before they return.

## Left for the owner

1. **Confirm the line:** the twelve planes, their order and their figures.
2. **The Ki-43-I's natural metal,** in place of the wartime dark green.
3. **Red safety tails** on the A2N3 and A5M4: does #289 allow a colour the whole service wore?
4. **Yellow leading edges:** off here, though ordered for every aircraft in October 1942.
5. **New calibres:** a slow 37 mm for the Ki-45's Ho-203 (about 13 damage, 221 u/s) and a 40 mm for the
   Ki-44's Ho-301. Without them those two well-known fits are left out.
6. **The Ki-10's climb:** 2,600 (est.) here, or the published 3,280.
7. **The N1K2-J:** 380 mph and 3,470 ft/min from its manual, or the measured 369 with 2,900 (est.),
   which makes step 12 slower than step 11 by 19 mph.
8. **The Ki-43-I at step 6:** keep it weak and real, or start it with the Hei's guns?
9. **The grey-green,** by eye, on a built Ki-27b.
10. **Issues** for the line, and which release it belongs to.
11. ~~Lower health for the lightly built planes~~ **Settled:** the owner agreed, 2026-12-22 (Health, above).
12. **Germany and Japan as an Allied pilot's enemies,** at random by default, in old saves too?
13. **The flak guns and the bomb** above.
14. **The sounds, by ear:** the five engine families and the six new guns. Nobody has approved them yet.
