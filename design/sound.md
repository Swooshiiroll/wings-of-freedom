# Sound and music

Every sound in the game, and its music, made by code: original by construction (`game.md`: all art,
sound and code are original). Two specialist agents build them, `wof-sound` (effects) and
`wof-music` (the score). Decided with the owner in three question rounds, 2026-12-02 (#209). The
agents and this doc come now; the engine and the sounds come in v0.3.

## Purpose

- **Hear the fight:** your engine straining in a climb, guns by calibre, flak bursting nearby, an
  enemy roaring past. You also hear when your engine coughs, and when it stops.
- **Music that sets the period:** 1930s-40s marches and swing, played by chiptune voices, so it
  sounds of its time and of the pixel art at once.

## Agents can't hear

Claude can't listen to a sound, so nobody ships a sound or a tune the owner hasn't heard.

1. **The agent builds and renders it,** then looks at what it can check: a waveform and spectrum
   picture, and numbers (length, peak, loudness, main pitch).
2. **It reports what it meant the sound to be:** "a short dry crack, mostly 2-4 kHz, falling
   away in 0.15 s". It never claims a sound is right, only that its numbers match its intent.
3. **The owner listens** on the sound board, in a local build or the pull request's test build.
   They approve it or ask for changes before the merge.

## Everything is synthesized

- **Sounds are recipes:** waveforms (square, triangle, saw, sine), noise, envelopes, pitch slides
  and filters, mixed into each sound.
  - No recorded audio files are ever committed.
  - The game renders each recipe as it loads, except continuous sounds (engines, wind), which it
    synthesizes as it plays so they can follow the throttle.
- **Recipes are text,** in `assets/sound/*.txt`.
- **Music is scores,** in `assets/music/*.txt`: tracker-style rows of notes for each voice, played
  by the same synth voices.
- **Both reload while the game runs,** so a tweak can be heard at once on the sound board.
  - **What it watches:** the files next to the game. The build copies `assets/` there, and a file
    of the same name in `custom/sound/` or `custom/music/` takes its place, as `custom/damage/`
    does for the damage art.
  - **The owner's tweaks** go in `custom/`, and the agent ports the ones the owner keeps back
    into `assets/` in the repo.
- **The synth is integer-only** (fixed point: phase accumulators, a sine table, shift-register
  noise, integer filters). It renders 48 kHz mono 16-bit samples, which SDL converts for the
  device.
  - **Why integers:** a recipe gives exactly the same samples on every compiler, as the ground
    does, so a golden hash can pin it. Floating-point maths (`sin`, `exp`) differs between
    compilers and platforms.
  - **Running the tests:** they run on Windows as well as on CI's Linux.

## Effects

- **Weapons** by calibre.
- **Engines:** one recipe per real engine family (owner, 2026-12-19, #407), 19 of them and Japan's
  five (asked for by the contributor, 2026-12-22; approved by the owner, 2026-12-25), so planes that
  share an engine sound alike and an engine fit that changes the engine changes the sound. The
  families, which plane and step uses each, and the research behind them are in
  `design/sound_engines.md`.
  - **Being redone** (owner, 2026-12-20): an engine model per engine family,
    `design/sound_engine_model.md`. The owner heard it beside the recipes and chose the recipes
    (decided 57 and 58 there), so every family plays its recipe as below. What came of it: every
    piston engine pops after a throttle chop and in a dive with it back (The families on recipes
    there). A `custom/sound/engines/` spec still plays its family's planes on the model.
  - **Finding an engine's recipe** (`core/engine_sound.hpp`): a plane and its engine step (its
    `Outfit`'s ENGINE level) give an `EngineSound`: the step's real engine, its family, its rated
    rpm, its prop's blades and reduction, and how many engines the plane has. A step the table
    doesn't have falls back to the plane's step 0. The family's recipe is
    `assets/sound/engine-<family>.txt` (`family_recipe`: `engine-merlin`, `engine-db60x`, ...).
  - **A family with no recipe** plays `engine-default.txt`, and the game logs it once.
  - **Warm, not buzzy** (owner, 2026-12-20: "I'd still like to make the engine sounds less harsh";
    "rounder, warmer"): the engines step away from the chip waveforms' full buzz, more like a real
    engine's rumble. The firing a pulse rounded off at about twice its pitch, triangles and sines
    for the rest, and a dark, soft bark that thumps rather than sizzles; their filters follow the
    rpm (`track`, Engine lines), if less far than the pitch, so they're rounder at idle and
    cruise too, though less than at full throttle: the firing's low-pass sits at twice its pitch at
    full throttle, 2.3 times at cruise and 4.9 at idle. Each family keeps its firing pulse, main
    pitch (at full throttle; two families' part-throttle readings moved, open question 26 there),
    rhythm and prop beat (`design/sound_engines.md`, The warm rework). Other effects keep the chip
    sound.
  - **Each step sounds as its own engine** (owner): the P-40E's step 1 is a Merlin and its step 2
    an Allison again; the Mosquito's step 1 is a two-stage MERLIN 72 and its step 2 a Merlin 25.
    A boost, fuel or prop step repeats its engine's figures (a prop step its own blades).
  - **Your engine follows the throttle:** pitch and roar follow RPM.
  - **A recipe is written at full throttle,** at its `rpm` line (Engine lines): the game plays it
    at the throttle's rpm share (the throttle's 500-3000 line, `engine_rpm`, so a sixth of its
    pitch at idle, `engine_share` in `core/sound_space.hpp`) times the engine's rated rpm over the recipe's
    (`rpm_factor`). So the family's one recipe plays each engine at its own rpm: the DB 60x,
    written at 2,600, plays a DB 601A at 2,400 / 2,600 of its pitch and a DB 605 at 2,800 / 2,600
    (owner: a pitch factor, no extra recipes).
  - **The jet** has its own idle share (owner): its recipe's `idle` line, 0.6, so it idles at 60%
    of its full pitch and rises in a straight line to full.
  - **The prop:** a recipe's prop voice (`prop`) plays the plane's own blade-pass (blades x
    reduction x rated rpm / 60), so a prop-only fit is heard (owner).
  - **Twins** (every plane with 2 engines: the Heyford, Blenheim, Bf 110, Beaufighter, P-38,
    Mosquito, B-10, B-6, He 111, Do 23 and F-22) play two engines, the second `sound.twin_detune`
    faster (0.4%), so the two beat as real twins do (owner). On a recipe the recipe plays twice,
    mixed at 0.707 each so the pair is as loud as one; on the engine model (a `custom/` spec's) each
    engine is its own model and the two add as in air, with no twin gain
    (`design/sound_engine_model.md`, Headroom: your own twin under full scale up to a gain of about
    1.5, so not at the own-engine keys' most).
  - **Damage:** it coughs when damaged and goes silent when it stops.
- **Explosions and bombs, flak bursts, and hits** on planes. Bombs (Blasts in flight), crashes,
  flak, dying engines and wounds are in `design/sound_blasts.md` (#409, #410).
- **Cockpit and menus:** which warnings and lamps get sounds is an open question, since period
  cockpits had few.
- **Wind,** rising with speed.

## How sounds are heard

- **Position and distance:** a sound pans left or right by where it is on screen. It gets quieter
  with distance and with the difference in height.
- **Doppler:** planes rise and fall in pitch as they pass you.
- **Wounds muffle sound:** a wounded pilot hears duller, after a shock (owner, 2026-12-23;
  design/sound_blasts.md, Wounds). Damage to the plane doesn't (the same, decided 27).
- **Sound is front-end only:** the simulation doesn't change, so co-op isn't affected. Each
  client hears its own world.
  - **The listener** is the local player's view.
  - **Every other plane,** other players' included, sounds from its own recipe by distance. No
    "body 0" shortcuts.
- **Where sounds come from:** the simulation's events (`world.events`: hits, explosions, kills,
  and so on) and each plane's state (throttle, RPM, damage).
  - **The sound code reads them itself.** It never hooks into `game/effects.*`, which draws the
    visual effects and is `wof-texture`'s.
  - **An event that doesn't exist yet,** such as a shot fired, is added by the main session
    (weapons are its area).
- **The numbers** (distance falloff, the height factor, Doppler strength, muffling depth, the cap
  on voices, the intensity distances and hold time) are (start) values in the tuning file.
  - **Where:** `SoundParams` with `sound.*` keys, and `MusicParams` with `music.*` keys.
  - **Changing one:** bumps `kTuningFormat`.
  - **The sound keys (#210, format 54; #407, formats 55, 56, 57 and 58; #408, formats 60, 61, 65 and
    66; #409, formats 67, 68 and 69; #410, formats 70 and 71; #455, format 72; #463, format 74):**

    | Key | Start | What |
    |---|---|---|
    | `sound.falloff_u` | 400 | A sound this far away (u) is half as loud, falling as 1 / distance |
    | `sound.range_u` | 6000 | Nothing is heard from this far; it fades out over the last quarter |
    | `sound.height_factor` | 20 | Each u of height apart counts as this many u across (a u of height is 50 ft, one across 2.3 ft) |
    | `sound.doppler` | 0.5 | Doppler's strength: 1 as real air, 0 none |
    | `sound.speed_u_s` | 488 | The speed of sound (761 mph at `scale.u_per_mph` 0.641) |
    | `sound.muffle_from` | 0.3 | The sound board's muffle (M) starts at this share; nothing in flight uses it |
    | `sound.muffle_depth` | 5 | At the worst, the low-pass is this many octaves below 20 kHz (625 Hz) |
    | `sound.pan_edge` | 0.8 | A sound at the screen's edge pans this share of the way to that side |
    | `sound.voice_cap` | 48 | Effects playing at once (32 until format 60: #408, Q11); past it the quietest as heard goes first, never a kept one (How the engine runs, The voice limit) |
    | `sound.music_voices` | 8 | The music's own voices, on top of `voice_cap`: effects never take them, and music past them drops its own quietest (owner, 2026-12-19) |
    | `sound.twin_detune` | 0.004 | A twin's second engine runs this share faster than its first, so the two beat (0 to 0.05; #407, owner 2026-12-19): 1.2 beats a second on a 300 Hz firing note at full throttle, slower as the throttle falls |
    | `sound.own_engine` | 0.4 | Your own engine in flight, the bed under the fight, heard at this gain (-8 dB; 0 to 2; #407) |
    | `sound.canopy_hz` | 1200 | SIMULATION from your cockpit (Sound Mode, format 57): the outside through a closed canopy, a low-pass at this cutoff (100 to 20000 Hz) |
    | `sound.canopy_gain` | 0.5 | ... and at this share of its loudness (-6 dB; 0 to 1) |
    | `sound.open_cockpit_hz` | 3000 | The outside through an open cockpit (a windscreen and the pilot's helmet): less muffled (100 to 20000 Hz) |
    | `sound.open_cockpit_gain` | 0.7 | ... and at this share (-3 dB; 0 to 1) |
    | `sound.sim_own_engine` | 1 | Your own engine in SIMULATION: loud and close (0 dB, 8 dB over `own_engine`; 0 to 2) |
    | `sound.sim_own_canopy_hz` | 2000 | Your own engine in SIMULATION through a closed canopy (format 58, owner 2026-12-19): a low-pass at this cutoff with no loss, lighter than the outside's (100 to 20000 Hz) |
    | `sound.sim_own_open_cockpit_hz` | 4500 | ... through an open cockpit: lighter still, its bark getting through (100 to 20000 Hz) |
    | `sound.engine_highcut` | 1 | Every engine's high-cut together (format 58, owner 2026-12-19; Engine high-cut): each engine recipe's `highcut` and each engine spec's `highcut` (#419, decided 50 and 52) times this. 2 is an octave brighter, 0.5 an octave duller (0.125 to 8; no cut goes past 20,000 Hz, so 8 is about as with none) |
    | `sound.engine_voices` | 8 | Other planes' engines heard at once, the nearest first, with your own on top (0 to 32; #407) |
    | `sound.own_guns` | 0.4 | Your own guns in ARCADE, close and unmuffled: eight Brownings about 6 dB over your engine at full throttle (-8 dB; 1 until format 61; 0 to 2; #408, as all below: design/sound_guns.md, How loud your guns play) |
    | `sound.sim_own_guns` | 0.63 | Your own guns in SIMULATION, through your cockpit as your engine is: eight Brownings about level with it (-4 dB; 1 until format 61; 0 to 2) |
    | `sound.own_gunner` | 0.7 | Your own rear gunner, as a share of your guns' loudness in both, wherever that's set (-3 dB; 0 to 2) |
    | `sound.gun_level_spread` | 0.5 | The share of the real level spread between guns that's kept: at 0.5 a 57 mm is 13 dB over a .303, not 26 (0 to 2) |
    | `sound.gun_detune` | 0.02 | An entry's other barrels run up to this share faster or slower than its rate, so they churn (0 to 0.25) |
    | `sound.gun_start_ms` | 25 | Each barrel's first shot comes up to this late, but the burst's first (0 to 500 ms) |
    | `sound.gun_drive_db` | 9 | A gun voice is driven this hard into its limiter (est.; -24 to 24 dB) |
    | `sound.gun_ceiling_db` | -3 | ... which holds it under this peak (est.; -24 to 0 dBFS) |
    | `sound.gun_attack_ms` | 1 | ... its gain coming down over this look-ahead (est.; 0.02 to 5 ms) |
    | `sound.gun_release_ms` | 40 | ... and back up over this (est.; 1 to 2000 ms) |
    | `sound.other_guns` | 1 | Other planes' guns, as a share of `sound.own_guns` in both Sound Modes, before the distance and your canopy (format 65, #408; 0 to 2; Guns in flight) |
    | `sound.gun_voices` | 8 | Other planes' guns heard at once, the nearest firing planes, with your own on top (format 65; 0 to 16) |
    | `sound.gun_far_hz` | 1500 | The air's low-pass on guns and hits at `sound.range_u`, opening evenly by octaves to none at `sound.falloff_u`: a far gun is a thud (format 65; 100 to 20000 Hz) |
    | `sound.other_engines` | 1 | Another plane's engine right beside you, as a share of `sound.own_engine` in both Sound Modes, before your canopy (format 72, #455, as the next three: Balance; 0 to 3) |
    | `sound.engine_crowd_db` | 3 | How much louder than that all the others' engines together can be, dB (0 to 20; 20 is no ceiling to speak of) |
    | `sound.gun_range_db` | 3 | How far apart the lightest fit of guns and the heaviest are, dB; the Hurricane I's eight Brownings stay as they are (0 to 12) |
    | `sound.gun_crowd_db` | 3 | How much louder than one plane's all the others' guns together can be, dB (0 to 20) |
    | `sound.hits_on_you` | 1.4 | Hits on your own plane, as a share of your guns' loudness in the Sound Mode (+3 dB; format 66, #408, as the next three: Hits in flight; 0 to 2) |
    | `sound.your_hits` | 0.25 | Your hits on other planes, as a share of `sound.own_guns` in both Sound Modes, then by distance and through your canopy (1, at any distance, until format 74, #463; 0 to 2) |
    | `sound.other_hits` | 0.18 | Others' hits on others, the same way, 3 dB under yours (0.7 until format 74; 0 to 2) |
    | `sound.hit_voices` | 6 | Planes others are hitting heard at once, the nearest, with the hits on you and yours on others on top (0 to 16) |
    | `sound.blasts` | 1 | How loud every bomb's blast is: at 1, a 500 lb bomb 1,000 ft below you is about as loud as eight Brownings of yours in ARCADE (format 67, #409, as the next four: Blasts in flight; 0 to 2) |
    | `sound.whistles` | 1 | The rush of air over a falling bomb: at 1, a 500 lb bomb at 375 mph right beside you is about as loud as those guns (0 to 2) |
    | `sound.blast_far_hz` | 3500 | The air's low-pass on bombs at `sound.falloff_u`, an octave lower for each doubling of the distance: a far blast only thuds (100 to 20000 Hz) |
    | `sound.crashes` | 1 | How loud another plane's crash is, by its weight, before its distance: at 1, a big bomber's is about as loud as a 500 lb bomb as far off, a fighter's 4 to 14 dB under it (format 68, #409, as the next six: Crashes in flight; 0 to 2) |
    | `sound.own_crash` | 1.6 | Your own crash, the loudest thing you hear, wherever the view is (0 to 2) |
    | `sound.collisions` | 1 | Two other planes colliding in the air, before the distance (0 to 2) |
    | `sound.own_collision` | 1.5 | A collision of yours (0 to 2) |
    | `sound.slide_long_s` | 2.5 | How long a shallow crash slides, all but level, s (0.3 to 3) |
    | `sound.slide_short_s` | 1.5 | And at `look.wreck_shallow_deg`, s (0.3 to 3) |
    | `sound.death_fade_s` | 1 | How long the other effects take to fade as the death screen comes up, after your crash or leaving the battle area, s (0 to 5) |
    | `sound.flak_bursts` | 1 | How loud a heavy flak shell's burst is, by its charge, before its distance: at 1, an 8.8 cm's is as loud as a 500 lb bomb as far off, a 75 mm's 1.7 dB under it (format 69, #409, as the next four: Flak in flight; 0 to 2) |
    | `sound.flak_fire` | 0.5 | A heavy flak gun's own fire, a thud from the ground, on the same scale (0 to 2) |
    | `sound.flak_near_u` | 900 | ... fading to nothing this far off (u; about 2,000 ft across, 2,250 ft of height), so only low and near (0 to 6000) |
    | `sound.flak_guns` | 1 | Light flak guns' fire, as a share of `sound.own_guns` in both Sound Modes, as `other_guns` is (0 to 2) |
    | `sound.flak_voices` | 4 | Light flak guns heard at once, the nearest firing (0 to 8) |
    | `sound.engine_miss` | 0.25 | The share of its firings an all but dead engine misses; fewer the healthier it is, none over two thirds of its health (format 70, #410, as the next nine: Hurt engines and gliding; 0 to 0.9) |
    | `sound.engine_knock` | 1 | How loud a badly hurt engine's metal knock is: 1 as made (0 to 2) |
    | `sound.shot_out_s` | 1.2 | How long an engine shot out takes to grind to its stop, s (0.2 to 10) |
    | `sound.burnt_out_s` | 0.8 | How long one burnt out takes to seize, s (0.2 to 10) |
    | `sound.sputter_s` | 3 | How long the last of your fuel coughs, and how long a ruptured tank or another plane's dry one sputters, s (0.2 to 10) |
    | `sound.backfire` | 2 | How much an engine backfires on its last fuel and as it coughs: more of them and harder, 3 dB for each doubling; 0 never (0 to 3) |
    | `sound.howl_over` | 0.25 | How far over its rated revs a falling plane's good engine races at its dive limit, a share (0 to 0.5) |
    | `sound.glide_prop` | 1 | How loud your propeller is, turning in the wind with no fuel (0 to 3) |
    | `sound.glide_prop_rpm` | 130 | ... and how fast it turns at 200 mph, rpm; it follows the airspeed (10 to 1000) |
    | `sound.glide_wind` | 1 | How loud the wind is over a plane with no engine (0 to 3) |
    | `sound.wound_hz` | 500 | A wound's shock: the low-pass on everything as it lands, Hz (format 71, #410, as the next seven: Wounds; 100 to 20,000) |
    | `sound.wound_loss_db` | 8 | ... and how much quieter, dB (0 to 40) |
    | `sound.wound_first_s` | 4 | How long your first wound's shock takes to clear, s (0.1 to 20) |
    | `sound.wound_second_s` | 5 | ... and a later one's (0.1 to 20) |
    | `sound.wound_dull_hz` | 7000 | ARCADE: the low-pass that stays after one wound, Hz (100 to 20,000) |
    | `sound.wound_dull_2_hz` | 2500 | ... and after two (100 to 20,000) |
    | `sound.wound_cockpit` | 0.5 | SIMULATION: how far each wound takes the cockpit's own cutoffs down, octaves (0 to 3) |
    | `sound.wound_ringing` | 1 | How loud your ears ring; 0 not at all (0 to 4) |
    | `sound.blast_voices` | 12 | Blasts, crashes, flak bursts and heavy flak guns heard at once, the loudest (0 to 24) |
    | `sound.whistle_voices` | 6 | Falling bombs heard at once, the nearest (0 to 16) |

    The voice caps are read when the audio device opens: a change to them is heard after a restart.
    A change to `own_gunner` or a `gun_` key is heard once your guns' voice starts afresh, 2.5 s
    after their last shots (`gun_level_spread` builds the guns' and the hits' tables, and the
    blasts' and the flak's, again first; the `gun_` keys of the voice itself are read by every
    plane's as it starts, and by every hit stream's). The others apply at once, format 65's to 74's
    among them.

### The standard for every sound (#463)

The owner, 2026-12-23, on hits on other planes: "When in arcade mode, hits on other planes should be
fairly quiet even up close from all the engine noise, but should be even more quiet in simulation
mode". And then: "That should be standard for all sound rules pretty much". So every sound is one of
two kinds, and a new one starts from here:

| | ARCADE | SIMULATION |
|---|---|---|
| **Yours** | Clear | Louder: you're in the cockpit |
| **Outside** | Quieter the farther it is. What's always there (engines, hits) is no louder than your own engine up close | ARCADE's level, then through your canopy or open cockpit: quieter still, and duller |

A blast, a crash or a shell close by may still stand out: they're meant to.

**How a new outside sound keeps it:**
1. Its level is a key of its own, or a share of an ARCADE level (`own_engine`, `own_guns`). Never of
   SIMULATION's (`sim_own_engine`, `sim_own_guns`): those are yours alone.
2. That times `distance_gain` of its `heard_distance`, with the air's low-pass.
3. Then through `Ear::outside` (`stack_muffles`), which is open air in ARCADE and from the camera.

`tests/test_sound_standard.cpp` flies one battle with every kind of outside sound in it, by every
planner (`core/*_listen`), in both Sound Modes, near and far, from the cockpit and the camera. It
fails on a sound that breaks the standard, on one it hears and doesn't know, and on a new planner. A
new sound in an old planner needs something in that battle to set it off, so add that with it.

**What's outside.** All of these fade with distance and height apart. SIMULATION is against ARCADE,
the same sound as far off: the loudest 125 ms by `core/loudness` where the sheet measures it
(`--sound-sheet`, "the standard for every outside sound"), else the cockpit's own loss, 6 dB or 3,
before its low-pass.

| Outside sound | Fades with distance | ARCADE: its level | SIMULATION, canopy | SIMULATION, open cockpit |
|---|---|---|---|---|
| Other planes' engines | yes | `other_engines` of `own_engine` | -6.3 dB (until #463, about 2 dB louder) | -3.1 dB |
| ... howling down as they fall | yes | up to 3 dB over that | -7.1 dB | -3.1 dB |
| ... dying, their knocks and backfires | yes | with their engine | as their engine | as their engine |
| The wind over another plane falling | yes | `glide_wind` | -6 dB | -3 dB |
| Other planes' guns, their gunners' too | yes | `other_guns` of `own_guns` | -8.2 dB (until #463, about 4) | -3.5 dB |
| Light flak guns | yes | `flak_guns` of `own_guns` | -6 dB (until #463, 2) | -3 dB |
| Your hits on other planes | yes (until #463, no) | `your_hits` of `own_guns` | -7.7 dB (until #463, 4 dB louder) | -3.7 dB |
| Others' hits on others | yes | `other_hits` of `own_guns` | -7.7 dB (until #463, about 4) | -3.7 dB |
| Bombs' blasts, yours too | yes | `blasts` | -6.6 dB | -3.3 dB |
| Bombs' rush, yours too | yes | `whistles` | -6 dB | -3 dB |
| Other planes' crashes | yes | `crashes` | -6.9 dB | -3.3 dB |
| Two others colliding | yes | `collisions` | -6 dB | -3 dB |
| Heavy flak's bursts | yes | `flak_bursts` | -7.2 dB | -3.4 dB |
| Heavy flak guns' own fire | yes, to nothing at `flak_near_u` | `flak_fire` | -6 dB | -3 dB |

**What's yours,** never by distance: your engine, your guns and your gunner, hits on you, your crash
and your collisions, your wounds. And two that could be taken for outside:
- **The plane you watch,** from the camera: its engine, and its wind as it glides, are at your own
  engine's level in the Sound Mode while you ride with it, so the view changing doesn't jump
  (Balance; the owner heard both modes and kept it). Its guns and the hits on it are outside sounds
  right beside you.
- **Your own plane's wind and propeller as you glide:** they take your engine's place, at its level
  (the owner approved them as they are).

**What it leaves of the outside in SIMULATION.** Your own engine is 8 dB louder there and the
outside 6 dB quieter, so at full throttle, under a canopy, a plane passing right by you is 14 dB
under your own engine (6 before; 11 in an open cockpit). By an estimate, band by band, it's at the
very edge of being made out for most planes, and just made out once you throttle back to half.
`sound.canopy_gain` (0.5) is the one key that lifts all of the outside there together, and keeps the
standard whatever it is.

### Engines in flight (#407)

Every plane's engine is heard in flight (`core/engine_listen.*` plans it each frame, pure and
unit-tested; `game/engine_sounds.*` plays the plan on `Audio`'s voices). It reads the world and the
fits, and never changes them.

- **The listener** is the local player's view (`ear_of`, from your plane and the plane the view
  follows, `main.cpp`'s `view_body`). It hears from one of two places (owner, 2026-12-19):
  - **Your cockpit,** while the view follows your own plane (the seat's own body in multiplayer)
    and it flies, not going down (`in_the_fight`): everything else is heard from your plane, at
    its place and speed, and your engine is the bed while it runs. With the engine stopped (out of
    fuel, shot out or burnt out, gliding) it's still your cockpit (owner, 2026-12-19), with the wind
    where the bed was (#410). Going down (`design/flight.md`, Going down: a wing, the tail or the pilot
    lost, its power cut with it) is the camera's.
  - **The camera,** at any other time: there's no bed, and every plane flying with its engine
    running, or racing as it goes down (#410), is heard as another plane, the one the view follows
    too. The camera rides with the plane the view follows, at its place and its speed through the
    air (a wreck or a landed plane is still). So that plane is heard with no falloff, at your own
    engine's level (Balance; your own as it falls, at full loudness), panned by where the view draws
    it, with no Doppler (they move together);
    every other plane's pan, falloff and Doppler are measured from the camera, its speed counting
    toward the Doppler.
- **Case by case:**
  - **Flying** (singleplayer, co-op, the training range, the run's opening): your cockpit. In the
    co-op opening the camera waits for the leader and glides to you, but your plane is flying with
    its engine running, so it's still your cockpit, the others panned by where the view draws them.
  - **Gliding** with your engine stopped (out of fuel, shot out or burnt out): still your cockpit,
    with no bed but the wind (Hurt engines and gliding). It hears from the same place the camera
    riding with your plane would (your plane's place and speed), so the only change from the camera
    is Sound Mode's: SIMULATION keeps the outside muffled through your cockpit. ARCADE hears it in
    open air either way.
  - **Down in co-op, watching a teammate** (waiting to respawn, or a late joiner waiting to take
    off; Left and Right switch): the camera on the teammate you watch, who is heard at full
    loudness. Switching to another teammate moves the camera; a plane heard before and after keeps
    its voice and is set to how it's heard now.
  - **Waiting in co-op with no teammate in the air:** the view stays on your own plane (down, where
    it fell), and so does the camera: no bed, the battle heard from there.
  - **Going down, and down in singleplayer:** the camera on your plane. While it goes down, the
    camera rides down with it (its fall in the Doppler); on the ground it's still, where it fell.
    No bed; the others are heard from there, in open air in either Sound Mode. The death screen
    then holds everything silent (Pausing, below).
  - **Landed at base in co-op:** the camera on your plane where it came home over the line, still;
    no bed, and the battle goes on heard from there, by distance, under the base panel (a network
    game never pauses). Opening the multiplayer Hangar stops every engine.
  - **Landed in singleplayer:** the base panel holds everything silent (Pausing, below).
- **Your own engine, the bed:** always there while you hear from your cockpit with it running, at
  `sound.own_engine` (0.4), centred, with no falloff and no Doppler. It plays your fitted engine
  (`Rules::fits[body.fit]`, `engine_sound`) with its rpm factor, prop beat and twin beat, at your
  throttle's rpm share (`engine_share`). Kept under the action, so guns, hits and planes passing
  close cut through it. In SIMULATION it's loud and close instead, and duller through your cockpit
  (Sound Mode, below).
- **The Engines volume** (Type volumes): every engine, the bed and every other plane's, plays at
  Master x Effects x Engines, on top of its gain here. It's the recipe that says so: each engine
  recipe has `kind engines` (Recipe format), which a test checks for every `engine-*` file. A
  recipe without it (an old copy in `custom/sound/`) follows Effects alone, and the game logs that
  as it reads it.
- **Sound Mode** (Options > Audio's setting, Settings, Sound Mode; `main.cpp` passes it to
  `EngineSounds::update`, which hands core its own `HearMode`, so the sound maths needn't know the
  menus). ARCADE is everything above. SIMULATION changes only what you hear from your cockpit:
  - **Your engine** at `sound.sim_own_engine` (1, 0 dB) in place of `sound.own_engine`'s bed
    (`own_engine_gain`), and through your own cockpit too (owner, 2026-12-19;
    `own_engine_muffle`): duller but still loud, and the loudest thing you hear. Its top is cut and
    its rumble kept, lighter than the outside's muffle, with no loss of its own (its loudness stays
    `sim_own_engine`'s). A closed canopy is a low-pass at `sound.sim_own_canopy_hz` (2,000 Hz); an
    open cockpit (the nine of `kCockpits`) muffles it less, `sound.sim_own_open_cockpit_hz`
    (4,500 Hz), so its bark gets through. Your plane's own cockpit (`cockpit_of`), as for the
    outside. ARCADE's bed is open air, as ever; from the camera and gliding there's no bed.
  - **Every other plane through your cockpit** (`Ear::outside`, `outside_muffle` in
    `core/sound_space.hpp`): your plane's own cockpit as it was built (`cockpit_of`,
    `core/engine_sound.cpp`; `design/sound_engines.md`, Each plane's cockpit). A closed canopy is a
    low-pass at `sound.canopy_hz` (1,200 Hz) and `sound.canopy_gain` (0.5, -6 dB) on top of the
    distance; an open cockpit muffles less, `sound.open_cockpit_hz` (3,000 Hz) and
    `sound.open_cockpit_gain` (0.7, -3 dB). Pan, Doppler and rpm are as in ARCADE. A plane starts
    muffled; it never starts plain and then dulls.
  - **From the camera** (going down, down, watching a teammate, landed in co-op) there's no cockpit:
    open air, as ARCADE, the bed gone as ever; how loud each is, Balance, below. Gliding with your
    engine stopped is still your cockpit: the outside muffled through it, with no engine of yours
    (owner, 2026-12-19).
  - **One rule for every outside sound** (The standard for every sound, above): `Ear::outside` is
    what every sound from outside your plane goes through, at ARCADE's level. Other planes' guns
    and hits on them do, yours too (#408, #463, Guns in flight, Hits in flight); and so do bombs,
    crashes and flak (#409, Blasts, Crashes and Flak in flight).
  - **Stacking** (`stack_muffles`): for a muffle on top of the cockpit's, as the sound board's M is
    in SIMULATION. (Wounds don't use it: Wounds, below.) The losses multiply, and the two low-passes in a row are
    heard as one at the pair's own -3 dB point (the mixer's filter is a 12 dB-an-octave
    Butterworth), a little under the lower cutoff: the canopy's 1,200 Hz and the worst damage's
    625 Hz make about 605 Hz; two at one cutoff, 80% of it. Every engine's own high-cut (Engine
    high-cut, below) is in the synth, before all of them, so they stack on it whatever they are.
  - **Switching mid-flight** sets every voice once (the bed's gain and muffle, each other plane's
    gain and muffle), and the mixer glides them over 256 samples, the muffle's cutoff in octaves (What
    glides); nothing is started again, and nothing more is sent until something moves. A change on
    the Options page is sent at once: a network game's engines play on under the menu, so it's
    heard there; a singleplayer battle's are held, so it's heard as the battle resumes.
  - **Your own guns too** (#408, S2.2): in SIMULATION each gun's cockpit mix, by where it sits,
    thumps through the airframe and your cockpit as your engine does (`own_guns_heard`;
    design/sound_guns.md, ARCADE and SIMULATION).
  - **The glide's wind** (#410) comes through your cockpit too, so an open one lets in more than a
    closed canopy. Wind and cockpit noise with the engine running come later (owner, 2026-12-19).
- **Every other plane** (enemies, escorts, bombers, teammates, bots) plays its own engine's recipe
  by its own fit (a plane with no fit of its type, its type's as built):
  - panned by where the view draws it (`ViewXf::at`, `sound_pan`);
  - quieter with distance and height apart (`sound_gain`), from a share of your own engine's
    loudness at the closest, and less of it in a crowd (Balance, below);
  - its pitch moved by Doppler from the closing speed (`doppler_ratio`): each plane's velocity is
    its airspeed along its flight path (a falling plane's course and dive, a stalled one's sink),
    so a climb is heard at the plane's airspeed, not at the squeezed height it gains (Height in
    `design/planes.md`);
  - a twin's two engines beat (`sound.twin_detune`).
- **Which are heard:** of the planes flying with their engines running (or racing as they go down,
  #410: one of those already heard keeps its place whoever is nearer) and in range, the nearest
  `sound.engine_voices` (8), so the loudest. Ranked by heard loudness; one already heard counts
  25% louder (2 dB), so two at nearly the same distance don't trade a voice back and forth; one not
  yet heard starts only from 1/256 (-48 dB); equals go by body. From the camera, the plane it rides
  with is one of them (the loudest), as there's no bed on top. The 8 is a start value for the
  owner's listening, not yet confirmed. Past `sound.voice_cap` the mixer drops the quietest effect
  as heard, never your own engine (#408; How the engine runs, The voice limit).
- **Changes are sent** only when they've moved enough: how loud it is (its gain and trim) by 2%, the
  pan by 0.01, the pitch and rpm share by 0.1%, the tune at any change. Each frame costs a pass over
  the bodies (a distance each), a sort of those in range, and at most one command a heard plane.
- **Its revs' clock** (`RevsClocks`; #408, decided 43): each plane's engine follows its throttle on
  the ticks that plane moves by. In a game on this PC, or a host's, that's the world's tick. In a
  joined game your own plane flies on its own ticks (`ClientSync::sequence`), so late snapshots
  never hold its revs still, in its sound or on the tachometer; every other plane's are on the tick
  shown.
- **A plane whose engine or recipe changes** (another plane in its body, a recipe read again)
  starts again on it. A family with no recipe plays `engine-default`, logged once.
- **Stopping:** an engine that stops in the air dies by its cause first (#410, Hurt engines and
  gliding). One still running as its plane lands or crashes is let go over its recipe's releases (on
  the model it spins down); so is a plane that's gone.
- **Pausing** (`Audio::hold_effects`): the effects pause while a menu holds the battle (the pause
  menu, Options, Training Options) and while a singleplayer world waits (the base panel, the death
  and end screens), and resume as it flies on. A network game never pauses: its engines play on
  under its menus.
- **Where engines play:** the battle, the training range (its drones have none), the run's opening
  and co-op (each client hears its own world). The title, the hangar (the multiplayer Hangar too,
  its battle going on unheard) and the save slots have none. Tool modes open no device.
- **Cut in a crush** (#408, S2.2): your bed is never cut. Another plane's engine the mixer drops or
  refuses stays silent until there's room, and comes back as soon as there is (How the engine runs,
  The voice limit).
- **Left for later** (owner, 2026-12-19):
  - **Damage to the plane** muffles nothing (design/sound_blasts.md, decided 27).

### Guns in flight (#408)

Every firing plane's guns are heard in flight (`core/gun_listen.*` plans them each frame, pure and
unit-tested; `game/gun_sounds.*` plays the plan on `Audio`'s gun voices). The spec is
`design/sound_guns.md`; what each piece reads and sends is here.

- **Your own guns and gunner** (`GunListen`): one voice, kept, from your cockpit only. How loud and
  through what: Sound Mode, above, and `design/sound_guns.md`, ARCADE and SIMULATION.
- **Everyone else's** (`OtherGuns`): enemies, escorts, bombers and their gunners, teammates and
  bots, one voice a plane for all its guns.
  - **From outside** (`other_guns_heard`): `sound.other_guns` of your guns' loudness in ARCADE, in
    both Sound Modes, then as an engine is: by distance and height apart, panned by where the view
    draws it, its pitch moved by Doppler, and through your cockpit in SIMULATION (`Ear::outside`).
    The air dulls it too (`air_muffle`). Its barrels keep their own clocks at any distance (decided
    46).
  - **From the camera** every plane that fires is heard, yours and the one the view follows too, in
    open air at your ARCADE level.
  - **Balanced** by their fit, and all together under a ceiling (Balance, below).
  - **Which:** the nearest `sound.gun_voices` (8) that fire, chosen as the engines are.
- **The rounds** are what each plane has fired since the last frame (`GunState::fired`), so the
  count is the simulation's. A plane first seen, another in its body, a battle begun afresh, and a
  jump of the clock over 12 ticks all count from now: nothing old is ever played.
- **In a joined game** (`GunClocks`) your plane's rounds are on your own ticks, your gunner's on the
  newest snapshot's, and the others' on the tick shown. The host sends no other plane's count of
  rounds, so theirs are counted from the rounds it does send (`RoundCounts`: each names its plane,
  its gun and the tick it was fired).
- **The Guns volume** (Type volumes) scales them all, and at 0 none starts.

### Hits in flight (#408)

Rounds striking planes are heard (`core/hit_listen.*` plans them, pure and unit-tested;
`game/hit_sounds.*` plays the plan on `Audio`'s hit streams). The spec is `design/sound_guns.md`,
Hits; what each piece reads and sends is here.

- **The events** (`HitSounds::collect`, once a tick, after the world has stepped): each
  `RoundHitPlane` a gun fired. So a frame that runs several ticks misses none, and none is heard
  twice. In a joined game they're the host's events, at the tick shown. A test key's damage, blasts,
  collisions and drones aren't hits.
- **What each is** (`core/hit_sound.*`):
  - **its calibre,** the shooter's gun slot's; a light flak gun's, by its kind and nation. If the
    shooter or its gun isn't there any more, a rifle round's;
  - **its surface,** the part's in the construction table: fabric, metal, wood or an engine. Every
    plane has a row, and a test fails on one without. Every third hit on the F4U's wings is fabric;
  - **armour,** where the game's armour covers the part: a short tack off the plate with a trace of
    its ring, over the skin's own hit 6 dB down.
- **Whose, and so how loud:**

  | Hits | Level | Heard |
  |---|---|---|
  | On you, from your cockpit | `sound.hits_on_you` of your guns' in the Sound Mode | A wing's from its side, the rest centred; never muffled; in SIMULATION over the airframe's thud. One stream, never dropped |
  | Yours on others, your gunner's too | `sound.your_hits` of `sound.own_guns` in both | An outside sound (#463), as that plane's guns are: distance, pan, Doppler, the air and your canopy. Up to four planes at once, in places of their own |
  | Others' on others | `sound.other_hits` of `sound.own_guns` in both | The same way. The nearest `sound.hit_voices` planes |

  - **On another plane they're fairly quiet even up close** (#463; The standard for every sound): a
    burst hitting a plane 100 u off is 8 to 10 dB under your own engine at its loudest in ARCADE, 23
    to 25 in SIMULATION. You make them out by their crack, over 2 kHz, where an engine has next to
    nothing.
  - **From the camera** every hit is heard the third way, from there.
  - **The hit that brings you down,** and those before it, are heard from your cockpit, though the
    view has left it by then.
- **The sounds** (`core/hit_model.*`): 9 calibres x 5 surfaces x 5 variants, built as the game
  loads, beside the guns' tables, each calibre on a thread of its own.
  - **Dry and real** (owner, 2026-12-23, "a little too cartoonish" of the first ones): a struck
    plate is many modes close together, spread at random and soon dead, never a few clean notes,
    and nothing in a hit glides in pitch. The spec's What a hit sounds like has the rest.
  - **Five of each kind** differ in weight, brightness and length, so a burst is never one sound
    repeated.
  - **No clicks or ticks:** nothing in them starts at full height or stops short, and no two samples
    running are further apart than 90% of the hit's peak. A peak that's too high is turned down
    around it, never bent. A unit test holds every hit to it, and `--sound-sheet` too.
- **Hit streams** (`core/hit_voice.*`): one voice for each plane struck, up to 12 hits sounding in
  it. One more takes the oldest's place, which fades over 3 ms. It ends in the guns' limiter, so
  fifty hits a second thicken instead of clipping. A tick's hits are spread evenly over the tick. A
  stream stops half a second after its last hit has died away.
- **The Guns volume** (Type volumes) scales them all, and at 0 none starts.

### Blasts in flight (#409)

Bombs are heard falling and bursting (`core/blast_listen.*` plans them, pure and unit-tested;
`game/blast_sounds.*` plays the plan on `Audio`'s voices). The spec, and what was built of it, is
`design/sound_blasts.md`; what each piece reads and sends is here.

- **The events** (`BlastSounds::collect`, once a tick, after the world has stepped): each `Blast`.
  So a frame that runs several ticks misses none, and none is heard twice. In a joined game they're
  the host's events, at the tick shown. The radius tells the bomb's weight, and the weight its real
  charge (`bomb_charge_g`).
- **How loud:** `sound.blasts`, then by distance and height alone, yours too. The air takes a far
  one's crack off (`blast_air`: a low-pass at `sound.blast_far_hz` at `sound.falloff_u`, an octave
  lower for each doubling). In SIMULATION it's heard through your cockpit, as other planes are.
- **How late:** in ARCADE with its flash. In SIMULATION once its sound has had time to get to where
  you are now, at `sound.speed_u_s`. Engines, guns and hits are never late.
  - **Held** (paused, or the death screen), it waits with the battle, as its time is the game's ticks.
  - **Sound Mode switched,** a blast keeps the mode it burst in, so those on their way come in
    their own time and never all at once.
  - **A new battle,** the title or the hangar stops every one and forgets those on their way.
- **Which are heard:** the loudest `sound.blast_voices`, by the bomb's size as well as its distance
  (`blast_level`). One more takes the place of the one with the least left in it, if it's louder
  than that.
- **The falling rush** (the recipe `bomb-rush`): every bomb in the air, yours too, the nearest
  `sound.whistle_voices`. Louder and higher the faster it falls, lower the heavier it is, with its
  distance, pan and Doppler. It comes in over half a second and stops as the bomb bursts. One the
  mixer drops comes back as a plane's guns do (How the engine runs, The voice limit): once there's
  room, after any engine waiting, one a tick; and it comes in over half a second again.
- **The sounds** (`core/blast_model.*`): 8 sizes x 4 variants at 24 kHz, built as the game loads,
  beside the guns' and the hits' tables, each a task of its own on the worker threads.
  - **Dry and real,** as the hits: noise in layers, with no note held and nothing gliding in pitch.
  - **Never the same one twice running,** so a stick of bombs isn't one sound repeated.
  - **No clicks or ticks:** the hits' limits, held by a unit test and by `--sound-sheet`.
- **The Explosions volume** (Type volumes) scales them all. At 0 none starts, and what bursts
  meanwhile isn't heard later.

### Crashes in flight (#409)

A plane hitting the ground, and two colliding in the air, are heard by the same code as the blasts
(`core/blast_listen.*`, `game/blast_sounds.*`). The spec, and what was built of it, is
`design/sound_blasts.md`.

- **What's taken, once a tick:** each plane that has just reached the ground
  (`hit_the_ground(before, after)`, so exactly those that leave a crash site), and each `Collision`
  event. What it is comes from `core/crash_sound.*`: the crash site's look, the plane's real weight
  and its construction.
- **Another plane's** goes by a blast's rules: distance and height, the air, your cockpit, how late,
  and the same `sound.blast_voices`, ranked by how loud each really is.
- **Yours** plays at one level (`sound.own_crash`, `own_collision`), in the middle, at once,
  wherever the view goes. Your crash has a place of its own among the `sound.blast_voices`: nothing
  takes it.
- **The death screen** (`EffectsHold::Ending`, How the engine runs): your crash rings out over it
  while the rest fades over `sound.death_fade_s`. Only a pause before that screen holds it, with
  everything else: a page opened from the end menu, Options say, doesn't. Leaving the battle area
  fades the sounds the same way (`sounds_fade_out`, `core/wreck_site.hpp`).
- **A new battle** stops it from its first frame, before its first tick, as does the title or the
  hangar: it fades over a quarter of a second.

### Flak in flight (#409)

The guns on the ground, as the simulation has them (`core/flak.*`, which nothing here changes). The
spec, and what was built of it, is `design/sound_blasts.md`.

- **The heavy shells' bursts** go with the blasts (`core/blast_listen.*`): each `FlakBurst` event,
  where it is in the air, by the shell of the gun that fired it (`core/flak_model.*`). They follow a
  blast's rules in everything, late in SIMULATION and among the `sound.blast_voices` too.
- **The heavy guns' own fire** goes with them, but is never late, as a gun's never is. It fades to
  nothing at `sound.flak_near_u`.
- **The light guns' fire** has a planner of its own (`core/flak_listen.*`): the nearest
  `sound.flak_voices` guns firing, each on a gun voice (Guns in flight) as another plane's guns are:
  the outside mix, distance, pan and Doppler, the air, your cockpit. A voice stops 2.5 s after its
  gun's last round. One the mixer drops comes back as a plane's guns do.
- **The shots are counted, never guessed.**
  - **In a game on this PC, or a host's:** a gun has fired when `FlakGun::since_fired_s` is 0 after
    the tick.
  - **In a joined game** the light guns' rounds are counted from the host's snapshots, each with its
    gun and its tick (`Round::owner`, `born`), as other planes' are. The heavy guns' shots, whose
    shells aren't sent, come from the guns' flashes in those snapshots. The bursts are the host's
    events. A shot is missed only if both snapshots that carry it are lost, or a round hits
    something within about two ticks. A light gun's rounds come up to 2 ticks (33 ms) late, and its
    own clock spaces them out again.
- **All of it plays at the Explosions volume** (`Audio::start_guns` takes the type for this). At 0
  none starts.
- **`game/blast_sounds` carries both plans out,** so the game loop has nothing new to call.

### Hurt engines and gliding (#410)

An engine runs rough, dies by its cause and howls as its plane falls, and a plane with none leaves
the wind. The spec, and what was built of it, is `design/sound_blasts.md`, Engines.

- **Its faults go with its voice** (`EngineFaults` in `EngineInputs`): the share of its firings
  missed, how loud it knocks, its coughs, how near your fuel is to its end, how much it backfires,
  and how it's dying. `core/engine_listen.*` works them out each frame; the model, or a recipe's
  voice, plays them (`core/engine_fault.*`). A whole engine's samples are as they were.
- **From the planes as they are:** each engine's health, the fuel, `burning`, `burned` and
  `going_down`, which every snapshot carries. So a host and a joined game hear the same. How an engine
  dies is told by what changed since it was last seen running:
  - it's played once, and kept until it has rung out, about a second after its end;
  - one first seen dead, or whose end came in a gap of more than 0.5 s of that plane's clock, is
    silent;
  - one whose voice was dropped as it died isn't played again;
  - on the ground it stops, dying or racing;
  - one that runs again within 0.25 s goes on dying: a host's correction in a joined game can bring
    yours back for a few ticks;
  - one patched up, or another plane's in its place, is whole, on the model and on a recipe.
- **Revs:** a falling plane's good engine heads for `RevsInput::race`, which only the sound sets.
  The tachometer reads the same revs' rules without it, so it's as it was.
- **A racing engine is held down inside the model** (`EngineInputs::level`), as its samples would go
  over full scale and be cut flat there: turned down later, by its voice's gain, it crackles.
  `EngineModel::cut` counts any that are, `ContinuousVoice::cut_flat` a recipe's own, and
  `Mixer::engines_cut` both.
- **The wind and the propeller** have a planner of their own (`core/glide_listen.*`), carried out by
  `game/glide_sounds.*`: yours or the camera's, then the nearest planes falling with no engine, in
  the places the 8 engines leave. One the mixer drops comes back when there's room, after the
  engines, one a tick and a second on at the soonest.
- **Volumes:** by each recipe's `kind`, `glide-prop` at Engines and `glide-wind` at Wind & Cues.
  `main.cpp` passes both volumes to `GlideSounds::update`; at 0 that one takes no voice.

### Wounds (#410)

Your own wounds dull what you hear from your cockpit (`core/wound_listen.*` plans it each frame,
pure and unit-tested; `game/wound_sounds.*` carries it out). What it sounds like and when it clears:
design/sound_blasts.md, Step 5 as built.

- **The hearing** (`Mixer::set_hearing`): one low-pass and loss on the sum of every effect that
  pauses with the game, after their volumes and before the music, the menus' sounds and the final
  limiter. It glides over a few milliseconds, so nothing clicks. Open with no loss, it's skipped,
  and the mix is sample for sample as without it. Sounds that don't pause (the sound board's) have a
  second one of their own.
- **The ringing** (`PlayOptions::ears`) is mixed after the hearing, in one slot of its own outside
  `voice_cap`. It pauses with the game and follows Wind & Cues. A second one takes the first's
  place; the sound board's, which doesn't pause, has a slot of its own.
- **SIMULATION's lower cutoffs:** `WoundListen::heard_with` hands every other planner the sound
  numbers with your cockpit's four cutoffs lowered, so `main.cpp` updates the wounds before them.
  Hits on you have none of the four, and get one of their own (`SoundParams::own_hits_hz`, which
  isn't a tuning key); yours on others go through the cockpit with the rest of the outside (#463).

### Balance (#455)

The owner (2026-12-23): "We should also try to balance the volume for all engines as well (and guns
separately) as some are louder than others and can be startling". So no engine and no fit of guns
stands out beside another by more than a little, and a crowd of planes has a ceiling. The numbers
and rules are in `core/balance.*` (pure and unit-tested); the planners put them on the voices.

- **The measure** (`core/loudness.*`): K-weighted loudness in LUFS, by ITU-R BS.1770, over both
  sides. It weighs the low end and the top as an ear does, which a plain level (dBFS RMS) doesn't.
  - **Guns** are measured as short as the ear hears a shot: the loudest 125 ms of each second they
    fire. By their average the Ju 87D's two BK 37s are the quietest guns there are, 9 dB under the
    eight Brownings, though each shot is as loud: it's mostly the silence between them. Levelled by
    that, every shot would jump 8 dB.
- **Your own engine** (each family's recipe has its own row of numbers; one on the engine model has
  one, and its propeller's by the model's own formula):
  - **Every plane and engine step is as loud** at full throttle and top speed as the engine model's
    Merlin was, within 0.5 dB, a twin's pair as one. A recipe is 3.0 to 3.7 dB over it as made. A
    `custom/` spec's engine isn't measured: it goes by the number its family's shipped spec had (the
    eleven families that had one), or by the Merlin's for any other, so one made louder than that
    plays louder.
  - **The recipes fall with the throttle** as the model does: 7 dB at half throttle, 26 at idle
    (`EngineTune::level`). It's the engine's own sound alone, so a knock or a backfire over it is as
    loud as ever.
  - **In a dive** the propeller takes over from the engine as its tips near the speed of sound, and
    every family's is about as loud there. So the balance is let go from Mach 1.05 to 1.2 at the
    tips: near its dive limit your engine is as loud as it was.
- **The dive crackle** (#454), on the engine model only, so now for a `custom/` spec's: 16 of the
  149 engine steps were cut flat inside the model near their dive limit (the P-47D, the P-51s and
  the F4U-1D the worst), and crackled. Now the model has up to 3.6 dB more room as the tips pass
  Mach 1.10 (`EngineInputs::level`), which its voice gives back after. No level flight reaches that:
  the fastest tips there are the P-47D's at Mach 1.03.
- **Other planes' engines:**
  - **One right beside you is as loud as your own** at full throttle in ARCADE
    (`sound.other_engines`), and quieter by the same distance rule as ever. In SIMULATION it's at
    that same level and then through your cockpit (#463, The standard for every sound), so 14 dB
    under your own engine there, which is 8 dB louder; until then it went with it, and was 6 under.
  - **However fast it dives,** it's no louder than that. Shot down with a good engine, its howl may
    be up to 3 dB over that as it passes.
  - **All of them together** are never more than 3 dB over one right beside you
    (`sound.engine_crowd_db`).
- **The ceiling** (`crowd_ceiling`):
  - **Up to one plane's worth** nothing is touched. Past it the whole grows ever more slowly towards
    the ceiling.
  - **The nearest gives up the least,** the farther ones more, 12 dB at most. Each plane's share
    goes by its own loudness alone, so nothing jumps as two change places.
  - **It glides,** so the others don't pump as one starts, stops or crashes: over about a quarter of
    a second, but guns come back up over about two (a silent one at once). They fire in short
    bursts, and at a quarter of a second a plane firing on among seven others swung by up to 2.8 dB
    within a second; now by 0.7 at most.
  - **One that isn't sounding just then** (between two bursts, or its voice dropped by the voice
    limit) isn't counted, but waits at the level it needs once it's among the rest. So it never
    comes back too loud.
  - **A plane falling or dying keeps all of its own,** and the rest make room: its howl, its bangs
    and its backfires stand out for a moment. In a steep dive its bang is as loud as in level
    flight: what holds a diving plane's propeller down is let go as its engine dies.
- **Guns, apart from the engines:**
  - **Every fit is within 3 dB,** the heavier the louder, by the muzzle energy it fires a second
    (`sound.gun_range_db`). The Hurricane I's eight Brownings play exactly as they did: the bombs,
    the hits and the flak are set against them. The most any fit is turned is 5 dB up (the two
    BK 37s) and 1.5 dB down (the Ju 87D's gun pods).
  - **Your gunner,** and a bomber's gunners, are as loud as they were.
  - **All the other planes firing at once** are never more than 3 dB over one close by
    (`sound.gun_crowd_db`). Yours are never turned down for them, and the light flak guns are
    neither counted nor turned down.
- **Where it sits:** on each voice's own trim (`VoiceParams::trim`), which the voice limit doesn't
  count. So which voice makes room for another is as it was, and the audio thread does nothing new.
- **From the camera** (the owner, 2026-12-23: "Simulation should have the louder cockpit and own
  guns but quieter everything outside. Arcade should be equal"):
  - **A plane you watch** plays its engine at your own engine's level in the Sound Mode
    (`sound.own_engine`, `sim_own_engine`), so going from your cockpit to a teammate, to another and
    back doesn't jump. It was 8 dB louder in ARCADE. Its wind as it glides goes with it.
  - **Shot down as you watch,** it rises to full loudness, as your own fall is heard, but keeps its
    own balance, its recipe's row: 3.0 to 3.7 dB under what yours would be.
  - **Your own fall** (howl, crash, wind) is as the owner approved it, in both. Landed in co-op, or
    gone from the battle area, your engine is let go over its recipe's releases (one on the model
    spins down at the level it had in your cockpit).
  - **As the view cuts** every engine and gun goes to its level at once: one held down far off may
    be the nearest now.
  - **The other planes'** are at ARCADE's level in both Sound Modes (`outside_engine_gain`), as
    their guns are; and since #463 from your cockpit too, where your canopy then takes 6 dB off.
  - **Hits on a plane you watch** are at `sound.other_hits`, as on any other's right beside you. The
    owner keeps them so (2026-12-23): "keep them quieter. The sounds should get quieter the farther
    they are from the player".
- **Not touched:** the bombs, crashes, flak, hits and your wounds; and the wind, but for a plane's
  you watch.
- **A new plane** needs its rows in `core/balance.cpp` for its guns at each GUNS step (the sound
  sheet prints them as it measures them), and a new engine family its loudness. A test fails
  without.

Measured in LUFS, before the balance (most engines on the model then) and now, every one on its
recipe (the sheet prints them again as it runs; its `-before` files are now the recipes unbalanced):

| | Before | Now |
|---|---|---|
| Your own engine at full throttle, ARCADE | -31.9 to -24.9 | -29.2 to -28.5 |
| The same in SIMULATION | -23.9 to -17.2 | -21.2 to -20.5 |
| A recipe at half throttle, against full | 0 to -2 dB | -6 to -7 dB |
| A recipe at idle, against full | -2 to -6 dB | -25 to -27 dB |
| Others right beside you, ARCADE: one | -21.6 | -28.6 |
| ... four | -13.7 | -26.2 |
| ... eight | -10.1 | -25.9 |
| Others 150 u off, ARCADE: one | -24.3 | -31.3 |
| ... eight | -12.9 | -26.1 |
| Others right beside you, SIMULATION: one | -27.9 | -35.2 (-27.2 until #463) |
| ... eight | -16.5 | -32.6 (-24.6 until #463) |
| Another at its dive limit beside you, over your own engine, ARCADE | up to +16.8 dB | up to +0.4 dB |
| Another howling down beside you, over your own engine, ARCADE | up to +17.2 dB | -4.8 to -3.4 dB (up to +3.1 on the model, until #419's decided 58) |
| Every fit of guns against the eight Brownings, yours in ARCADE | -5.0 to +1.5 dB | -1.2 to +1.8 dB |

### Engine high-cut (owner, 2026-12-19)

"Lets put a noise filter for high frequencies. Engines like the BMW801 have a lot of scratchy
noise at the high end." Every engine has a high-cut of its own: the scratchiest cut hardest, the
clean ones barely touched.

- **What it is:** a recipe's `highcut HZ` line (Recipe format): the whole sound, every voice added
  (a twin's two engines too), through two of the synth's 12 dB low-passes in a row: 6 dB down at
  the cutoff, 24 dB an octave above it. The steep slope takes the scratch above it away and keeps
  the bark's bite under it, where one 12 dB filter low enough to quiet the top would dull the
  middle too (measured on the BMW 801: a 24 dB cut at 5.8 kHz leaves its top above 8 kHz 32 dB
  under the whole and its centre at 1.2 kHz; a 12 dB one needs 3 kHz for that, and its centre
  falls to 0.8 kHz).
- **In the synth** (`ContinuousVoice`, integer-only): the cut is on the summed voices, after a
  twin's mix and before the live gain. So it's the same everywhere an engine plays: your bed, every
  other plane's engine, the sound board (Enter and F, as written and as a plane) and
  `--sound-sheet`'s WAV and picture. The sheet and the board's waveform picture are each recipe's
  own cut as written (the tuning key at 1); only what plays follows the key. A recipe without the
  line skips it and plays bit for bit as before (the three older golden hashes didn't move; a
  fourth pins the cut).
- **The tuning key** `sound.engine_highcut` (1) moves every engine's cut together: each recipe's
  cutoff times it, kept from 10 Hz to 20,000 Hz (2 an octave brighter, 0.5 an octave duller, 8
  about as with none, for listening with and without). It's part of each voice's `EngineTune`
  (`engine_tune`, `EngineTune::highcut`), so a reload is a new tune: every engine playing is set
  once (`worth_sending`) and its synth glides the cutoff there over 10 ms (480 samples), with no
  restart. The board sets what it plays again when the tuning reloads. Each engine's own cutoff
  lives in its recipe, live-reloaded and overridable from `custom/sound/`.
- **On the engine model** (#419, decided 50; a `custom/` spec's): the same key, by the same rule. It
  plays through its own `highcut` line (not its recipe's) times `sound.engine_highcut`, held to 10
  Hz-20,000 Hz, two low-passes in a row, gliding over 480 samples when the key moves (each engine's
  `EngineInputs::highcut`, sent once when it changes); a spec with no `highcut` line cuts nothing
  whatever the key, as a recipe with none (design/sound_engine_model.md, Decided 47-50, as built).
- **Under the muffles:** the canopy's and the open cockpit's (the outside's, and your engine's own
  in SIMULATION), and the board's M are the mixer's, after the synth: they stack
  on the high-cut as they are, in both Sound Modes. Only the mixer's muffles stack with each other
  (`stack_muffles`); the high-cut is the sound itself.
- **The values** (`design/sound_engines.md`, The high-cut): each family's cut where its energy
  above 8 kHz at full throttle sits about 32 dB under the whole, as the cleanest radials' already
  does, rounded to 500 Hz; the BMW 801 a step harder (5,500 Hz), the jet lighter (10,000 Hz: a
  jet's roar is broadband hiss), and the ones already that clean at 16,000 to 18,000 Hz. At idle
  every engine's top is far lower (its noise clocks follow the rpm), so the cut changes their loudness
  almost nothing there, though the brightest (the BMW 801, the Kestrel, the jet) lose 3 to 5 dB of
  their top. Since the warm engines (owner, 2026-12-20) the barks themselves are written dark, so
  the cuts, kept at these values, take only what's left of the top (`design/sound_engines.md`, The
  warm rework).
- **The board** shows it under the throttle when an engine is picked: `HIGH CUT 5500 HZ`, or with
  the tuning's scale and what it makes, `HIGH CUT 5500 HZ X0.50: 2750 HZ`.

## Interactions

- **Tool modes stay silent.** `--shot`, the sheets (`--sprite-sheet`, `--bomb-sheet`,
  `--crash-sheet`, `--sound-sheet`, `--ref-sheet`), the previews (`--model-views`, `--layout-preview`) and
  `--sound-board --shot` never open an audio device, so an agent's renders never play on the
  owner's machine.
- **The sound board** is the only thing that plays sound outside a game. The agents never run it;
  they check its look with `--sound-board --shot`.
- **The audio thread:** SDL calls the mixer from its own thread.
  - **In the callback:** nothing that allocates memory or takes a lock.
  - **Handing over voices and notes:** through a lock-free queue or SDL's stream API.
  - **Only pure core code** runs on that thread (`src/game/CLAUDE.md`).
- **Menus and settings** are the main session's.
  - **Its parts:** the Options > Audio page, and the hooks that make a menu move play a sound
    (#212).
  - **The agents' parts:** they provide the sounds and an interface to play them.

## Music

- **Style:** period-feel instrumental chiptune, marches and swing for chiptune voices.
  - **Every melody is new.** No real period songs, and above all none from Nazi-era Germany.
- **Where it plays:**
  - **Title and menus:** a theme.
  - **Hangar and shop:** a calmer tune.
  - **In flight:** by intensity, at three levels, changing on the beat:
    - **calm:** cruising;
    - **alert:** enemies on the way or in sight;
    - **combat:** dogfighting or under fire.
  - **No stings** for moments like a wave cleared or a landing.
- **Nations:** the tunes are shared, and each nation gets its own original motif in the title and
  the hangar, in its period style.

## Settings

**Options > Audio:** master, effects and music sliders and a mute, saved in `settings.txt`. The
page and its settings are the main session's, like the other menus.

- **The volume curve** (owner, 2026-12-19): a slider at P percent plays at a gain of (P / 100)²,
  so each step sounds about as big as the last: 50 is a quarter (-12 dB), 10 is a hundredth
  (-40 dB). Master multiplies the effects' and the music's. Changes glide over 256 samples.
- **Pan** is equal-power: a sound in the middle plays at 0.707 on each side, so it's as loud as
  one at either edge (owner, 2026-12-19).
- **Quiet in Background:** the whole mix fades out over 0.1 s while the window is unfocused, and
  back in after.

### Type volumes (owner, 2026-12-19, #407)

Options > Audio gets a slider for each type of effect, indented under Effects:
**Engines**, **Guns**, **Explosions** and **Wind & Cues**. Each is a 10-block bar like the
others, 0 to 100 in steps of 10, default 100. Mute holds them like the other volumes.

- **Each is a share of Effects.** A sound plays at Master x Effects x its type's volume, through
  the same (P / 100)² curve, so turning Effects down quietens them all.
- **One slider per type:** yours and other planes' sounds alike.
  - **Engines:** every engine, your bed and other planes'.
  - **Guns:** gunfire and hits (#408).
  - **Explosions:** bombs, planes blowing up and all flak, the light guns' fire too (#409). Their
    rounds hitting you are hits, so Guns.
  - **Wind & Cues:** the wind as you glide and over planes falling with no engine, and your ears
    ringing after a wound (#410). Later bracing wires, cockpit noise, and the SOS call, low-fuel
    alarm and stall buffet.
- **All four are live.** Guns, Explosions and Wind & Cues started greyed out, until #408, #409 and
  #410 brought their first sounds.
- **The sound board follows them too,** so a sound there plays at the level the game will play
  it. Sounds with no type (the `test-*` sounds) follow Effects alone.
- **Saved** as `engines_volume`, `guns_volume`, `explosions_volume` and `wind_cues_volume`.

### Sound Mode (owner, 2026-12-19, #407)

The row **Sound Mode** on Options > Audio sits under Music and above Mute. Its values are
**ARCADE** (the default) and **SIMULATION**. It is saved as `sound_mode = arcade|simulation`, and
every build has it.

- **ARCADE:** open air and clear, as S2.1 built it. Your engine is a steady bed under the fight
  (`sound.own_engine`), and everything outside is heard plainly.
- **SIMULATION:** heard from your cockpit.
  - **The outside is muffled** through the canopy and airframe: duller (a low-pass) and quieter.
    - This covers other planes' engines, guns and hits (#408), and bombs, crashes and flak (#409).
  - **Your engine dominates:** it's loud and close, as in a real cockpit, not a bed under the
    fight.
    - **You hear it through the firewall and the airframe** (owner, 2026-12-19): it's muffled too,
      but more lightly than the outside. It's duller, with the top cut and the rumble kept, and
      still the loudest thing you hear.
    - **It follows the real cockpit:** an open cockpit lets the exhaust bark through, so it's
      lightly muffled; a closed canopy is duller.
  - **Your own guns thump** through the airframe: a deep thump and rattle rather than a sharp
    report (#408, built; design/sound_guns.md, ARCADE and SIMULATION).
  - **More wind and cockpit noise,** rising with speed. This comes with S2.4's wind (#410).
  - **By the real cockpit:** an open cockpit muffles the outside less and lets more wind in than
    a closed canopy. That covers the P-26, P-12, He 51, Ar 65, Fury, Gauntlet and the rest
    researched as open; each plane follows its real cockpit.
  - **Only from the cockpit:** when you hear from the camera (down, or watching a teammate), there
    is no cockpit, so it's open air as in ARCADE, and everything outside is as loud as in ARCADE.
    The one thing that differs is the plane you watch: its engine is at your own engine's level in
    the mode (Balance).
  - **While you fly, you're in the cockpit,** even with your engine stopped (out of fuel, shot
    out or burnt out, gliding). The outside stays muffled through your canopy, with silence
    where your engine was (owner, 2026-12-19).
  - **On the sound board,** C flips an as-plane preview between the modes, and it always opens
    in ARCADE. Enter plays your engine at the mode's in-flight level: the ARCADE bed or
    SIMULATION's loud engine. That way C compares the two (owner, 2026-12-19).
- **Wounds** (S2.4, #410) dull both modes. In SIMULATION they lower the cockpit's own cutoffs.
- **The numbers** (the canopy's cutoff and loss, an open cockpit's, your engine's loudness in
  SIMULATION) are start values in the tuning file, judged by the owner's ear.
- **How it's built:** the keys (How sounds are heard, The numbers), Engines in flight's Sound Mode
  item, the sound board's C (The sound board), and each plane's cockpit in
  `design/sound_engines.md` (Each plane's cockpit).

## The sound board

- **`--sound-board`:** a developer screen of its own (not a menu page) that lists every file in
  `assets/sound/` and `assets/music/` and plays each on a key. It shows the waveform, and picks
  up a recipe or score as soon as it changes.
  - **Opening it:** `--sound-board` starts the game on it, and Esc quits. In a test build,
    Options > Audio's SOUND BOARD opens it over whatever shows, and Esc goes back to the Audio
    page as it was. A network game carries on under it.
  - **The list:** the sounds (a custom one marked `*`, one with mistakes in red), then the tunes.
    Until M1 the music list says there are none yet. Then the GUNS rows (#408): every gun type by
    its id, amber where it plays its calibre's generic spec, red with none (design/sound_guns.md,
    Build plan: B as built, and C). Then the HITS rows (#408): a calibre each, `hit-rifle` to
    `hit-cannon57` (design/sound_guns.md, Build plan, D). Then the BOMBS rows (#409): each weight
    the roster drops, `bomb-20lb` to `bomb-3968lb`; the CRASHES rows, `crash-steep`, `-middle`,
    `-shallow` and `-collision`; and the FLAK rows, `flak-us-heavy`, `-cannon` and `-mg`, and the
    same for `de`, `uk` and `jp`.
  - **The picked sound:** its waveform (a one-shot's whole, a loop's preview), or a bad recipe's
    mistakes by line in its place, silent until it's fixed.
  - **Keys** (the menus' own: the arrows or W/A/S/D, Enter or Space, Esc; a pad's d-pad, A and B):

    | Key | Pad | What |
    |---|---|---|
    | Up / Down | d-pad | Pick a sound (what plays stops) |
    | Enter | A | Play it; a loop plays until Enter again. As a plane, as your engine at its Sound Mode's in-flight level (C); as written, at full loudness. A BOMBS row (#409): drop one from your plane, in level flight at the height picked. A CRASHES row (#409): the plane picked crashes, as far off as picked. A FLAK row (#409): a heavy shell bursts that far off, level with you, or a light gun fires for a second that far under you |
    | F | X | Fly it past: from the left to the right over 6 s, 750 u each way, 40 u from you at its closest, at 250 u/s, with its pan, distance falloff and Doppler (`core/sound_space`, `fly_by_heard`). A GUNS row (#408): that gun, or the plane picked, past you firing as another plane's guns are heard in flight (Guns in flight); a gunner's in bursts. A HITS row (#408): a plane past you, being hit. A BOMBS row (#409): you're at 500 ft, and another plane's falls past you and bursts close by. A CRASHES row: one you fly past at 500 ft. A FLAK row: you fly over three of the guns firing at you by the game's own rule, at 3,000 ft (heavy) or 500 ft |
    | M | Y | Muffle what plays (the low-pass at its worst, 625 Hz by default), gliding on and off (How the engine runs, What glides). Not on a BOMBS, a CRASHES or a FLAK row |
    | Left / Right | d-pad | A loop's throttle, in tens of percent: its rpm share (`engine_share`): a recipe sounds as written at full throttle, a piston at a sixth of its pitch at idle, the jet at its `idle` share. A CRASHES row: how far off, 500 to 10,000 ft. A FLAK row: the same, 30 to 10,000 ft for a heavy shell, 500 to 5,000 ft for a light gun |
    | Q / E | LB / RB | An engine recipe: play it as the previous or next plane and step that uses it, then back to as written (#407). A GUNS row: the planes and steps that fire it, a bomber's gunners among them, then alone (#408). A HITS row: what's struck, metal, fabric, an engine, armour (over metal) or wood. A BOMBS row: where they fall from, 1,000, 2,000, 5,000, 10,000 or 500 ft, or 1,000 ft with your eight Brownings firing over a stick. A CRASHES row: which plane, any of them |
    | C | RT | As a plane: its Sound Mode for the preview, ARCADE (where it starts) or SIMULATION, gliding as in flight: Enter's level and F's cockpit (#407; nothing as written). On a GUNS or a HITS row, its preview (#408), and on a BOMBS, a CRASHES or a FLAK row (#409) |
    | G (held) | LT (held) | A GUNS row (#408): fire that gun while it's held, alone or as the plane picked with Q and E, as yours in flight (a bomber's gunners as another plane's, right beside you); let go, its last shots ring out. A HITS row: that calibre's usual gun lands on you at its rate, every round, at `sound.hits_on_you`. A BOMBS row (#409): a stick, one every `weapon.bomb_interval_s`. A CRASHES row: your own crash, once a press. A FLAK row: a heavy gun's own fire from 300 ft over it, once a press; a light gun, for as long as it's held |
    | G | LT | An engine (#410): what goes wrong with it, the next trouble at each press: rough at three stages, dying four ways and gliding, going down with it good and dead, and another's going down past you. As the plane picked, or the first that has it, in the Sound Mode shown |
    | G | LT | `wound-ringing` (#410): your wounds, the next scene at each press: the first, the second, what stays after one and after two, wounded under fire, and the last. In the Sound Mode shown |
    | Esc | B | Back |

  - **As plane** (#407): an engine family's recipe plays as written (`AS WRITTEN, AT 3000 RPM`,
    and how many planes and steps play it) until Q or E picks one of them, in the table's order
    (`core/engine_sound.cpp`: the US, Germany, the UK). Then it shows the plane and step
    (`AS 10/13: SPITFIRE IX STEP 1`), the step's engine with its rated rpm and the factor it plays
    the recipe at (`MERLIN 66: 3000 RPM X1.00`), and its prop (`4 BLADES X 0.477: 95.4 HZ`; a
    direct drive `1 (DIRECT)`; `, TWIN` for a twin; the jet `NO PROP`), and plays with that
    plane's factor, prop and twin. The throttle line reads the rpm it's at (`THROTTLE 50%:
    1750 RPM`), the jet's its spool (`SPOOL 80%`). A loop playing restarts as the new plane, and so
    does a fly-by (it flies past again from the start: the plane may change between the model and
    the recipe). Picking another sound goes back to as written.
  - **On the engine model** (#419, build plan C): as a plane whose family has a good
    `custom/sound/engines/` spec, Enter and F play the model on that plane's row instead of the
    recipe, and the line under the plane says so: `ENGINE MODEL: MERLIN-2STAGE (CUSTOM)` (`,
    SHROUDS` for the Mosquito's). A spec with mistakes says `RECIPE: ITS SPEC HAS MISTAKES`, and the
    recipe plays. With no spec, as shipped, there's no such line. On the model the engine line has
    no factor (`MERLIN 66: 3000 RPM`: the model plays the rpm itself) and it plays as heard in
    flight (decided 49): its rpm from its spec's idle to rated with the throttle, following it over
    about a second as the game's revs do (`revs.*`), at the speed that plane and step fly level at
    that throttle (the game's flight model, `level_speed_u_s`: no dive, so no dive's afterfire). The
    throttle line reads where the revs head and that speed (`THROTTLE 100%: 3000 RPM AT 407 MPH`, a
    Spitfire IX at step 1). The waveform is still the recipe's preview.
  - **Sound Mode as a plane** (#407, Sound Mode): C (the pad's RT) switches the preview between
    ARCADE and SIMULATION. It starts in ARCADE, always, never in the game's Sound Mode (owner,
    2026-12-19; `--board-mode` below opens it in SIMULATION for a shot), and keeps its mode as the
    sound or plane changes, heard only as a plane. The panel shows it with that plane's cockpit
    (`ARCADE, OPEN COCKPIT`, `SIMULATION, CLOSED CANOPY`), and under it Enter's level and the
    outside: `YOU -11.3 DB, OUTSIDE OPEN AIR` in ARCADE (a Spitfire I's: -8.0, less what its recipe
    is turned down by, Balance); in SIMULATION your engine's level and its cockpit's cutoff, then
    the outside's, on two lines (one would pass the panel's 37 characters): `YOU -3.3 DB 2000 HZ`
    and `OUTSIDE 1200 HZ -6.0 DB`. As the waveform's lines grow, the waveform gives them room.
    - **Enter plays it as your engine at that mode's in-flight level** (owner, 2026-12-19), so C
      compares the two modes: centred, at `own_engine_gain`; open air in ARCADE, through that
      plane's cockpit in SIMULATION (`own_engine_muffle`).
    - **ARCADE:** Enter at the bed's level (`sound.own_engine`, 0.4, -8 dB); F flies it past in
      open air.
    - **SIMULATION:** Enter as your engine from that plane's cockpit (`sound.sim_own_engine`, 1,
      0 dB), through its lighter muffle (`sound.sim_own_canopy_hz` 2,000 Hz, or
      `sound.sim_own_open_cockpit_hz` 4,500 Hz in an open cockpit); F flies it past as another
      plane heard through that plane's cockpit (`outside_muffle`: the canopy's or the open
      cockpit's low-pass and loss on top of the fly-by's falloff). M stacks damage's worst muffle
      on either (`stack_muffles`), as #410 will in flight.
    - **As written** (no plane) it plays as ever: Enter at full loudness, F in open air.
  - **An engine's high-cut** (Engine high-cut): every engine plays through its recipe's, times
    `sound.engine_highcut`, as written and as a plane, Enter and F alike, under every muffle. The
    panel says where it is, under the throttle (`HIGH CUT 5500 HZ`; with the key moved,
    `HIGH CUT 5500 HZ X0.50: 2750 HZ`). On the engine model it's its spec's, by the same rule
    (decided 50): `HIGH CUT 6000 HZ (ITS SPEC)`, `HIGH CUT 6000 HZ X0.50: 3000 HZ`, or `NO HIGH
    CUT (ITS SPEC)` for a spec without one (nothing cut, whatever the key). A tuning reload sets
    what plays anew, so a changed key is heard on a loop already playing.
  - **A changed recipe or spec** (read again as it's saved) starts a loop playing again with it,
    once the audio has the new sounds (a new bank can wait while old ones are still out), so it
    never starts on the old.
  - **`--board-mode arcade|simulation`** (with `--board-as`) opens it in that mode, for a shot:
    `--sound-board --board-sound engine-merlin-2stage --board-as spitfire9:1 --board-mode
    simulation --shot out/board.png`. Without `--board-as` it's a usage error (exit code 2).
  - **A BOMBS row** (#409) flies a little flight of the board's own: your plane in level flight, the
    bombs falling by the game's rule, heard by the game's own code (`core/bomb_flight`,
    `game/blast_sounds`). The panel shows its real charge, how loud its blast is straight below you,
    how late, and what's falling and on its way. In a shot: `--board-sound bomb-500lb --board-as
    5000ft` (`1000ft`, `2000ft`, `10000ft`, `500ft` or `guns`).
  - **A CRASHES row** (#409) uses the same little flight. The panel shows the plane's weight and
    what it's made of, how loud and how late it's heard from there, and how loud yours is. In a
    shot: `--board-sound crash-steep --board-as p51d`.
  - **A FLAK row** (#409) uses it too. The panel shows a heavy gun's shell, or which gun's sound a
    light one plays and its rate; how loud and how late it's heard from there; and, for a heavy gun,
    how loud its own fire is and where it ends. In a shot: `--board-sound flak-de-heavy --board-as
    5000ft`.
  - **An engine's troubles** (#410) fly a little flight of the board's own (`core/hurt_flight`), whole
    for 1.5 s and then hurt, heard by the game's own code (`game/engine_sounds`,
    `game/glide_sounds`). The panel shows the next one, and how far in it is as it plays.
  - **Your wounds** (#410), on the row `wound-ringing`: G plays the next scene on a little flight of
    the board's own (`core/wound_flight`), your guns firing and a Bf 109E passing, heard by the
    game's own code (`game/wound_sounds` and the engines', guns', hits' and blasts'). Enter plays
    the ringing alone, C picks the Sound Mode.
  - **`--board-fly S`** (with `--board-sound` and `--shot`) shows the picked sound S seconds into its
    fly-by, for a shot (#408).
  - **`--board-sound NAME [--board-as ID[:STEP]]`** opens the board on that sound, played as that
    plane and step (step 0 without one), for a shot: `--sound-board --board-sound
    engine-merlin-2stage --board-as spitfire9:1 --shot out/board.png`. Both go with
    `--sound-board`, and `--board-as` with `--board-sound`: without them it's a usage error
    (exit code 2). A sound it can't find, or a plane and step that don't play that sound, is said
    on stderr. With `--shot` that's a failure: no shot is saved and the run ends with exit code 1,
    so a shot of the wrong sound can't pass unnoticed. Opened to play, the board opens on the
    sound as written, or on the first sound if it has none by that name.

  - **Volumes:** it follows Master, Effects and Music, the type volumes and Quiet in Background,
    and plays even with Mute on ("MUTED IN GAME" shows). Its sounds don't pause with the game's
    effects.
    - **The type volumes** (#407, Type volumes): a sound plays at its recipe's type's volume on top
      of Effects, as the game plays it (the board and the game share one audio, so it's the same
      mixer doing it). The panel says which, under the volumes: `TYPE: ENGINES, VOLUME 80`, or
      `TYPE: NONE, EFFECTS ALONE` for a sound with no `kind` line (the `test-*` sounds).
    - **The drafts are gone:** the guns play from their own model since #408's build step B
      (`draft-gun-burst`), and the bombs from theirs since #409's step 1 (`draft-explosion`).
  - **The agents** only ever save it with `--sound-board --shot FILE.png`, which opens no audio
    device.
- **`--sound-sheet DIR`:** renders every sound and tune, each as a WAV, a waveform and spectrum
  PNG, and its numbers. The agents use it to check their work, and the owner to listen anywhere.
  - **Each sound:** `NAME.wav` (48 kHz mono 16-bit; a loop's preview: its first `length`, faded
    out at the end with its release, so it doesn't click) and `NAME.png`, 1080 x 1000, in four
    panels: its waveform, its spectrum over time from 20 Hz to 24 kHz, its spectrum as a whole,
    and its pulse spectrum (below).
  - **`numbers.txt`:** a line for each: its length, peak and RMS in dBFS (and how many samples
    are at full scale, if any), its main pitch (the spectrum's strongest frequency) and centre
    (its mean), when it's loudest and when it has fallen 40 dB from that, and its pulse.
  - **The pulse** (#407) is the strongest periodicity of the sound's envelope: for an engine, its
    firing frequency. It's read from the spectrum of the half-wave rectified sound (65,536-point
    Hann frames, half overlapped, averaged; 0.73 Hz steps): the clearest peak from 20 to
    1,500 Hz that stands at least 12 dB above the median of its neighbourhood (prominence counted
    up to 30 dB; among peaks within 3 dB of the clearest, the strongest wins), refined between
    steps. So a square or sine reads its own pitch, and noise swelling 170 times a second reads
    170 Hz. With no such peak it reads `pulse none` (hiss, silence, a slow swell). The fourth
    panel shows that spectrum from 0 to 1,600 Hz, linear, in dB below its strongest peak, with
    the pulse marked.
  - **The engine measures** (#419, `design/sound_engine_model.md`, Validation): under a loop's
    line, its firing line, pulse prominence, r(T), r(half), r(cycle), wander, pulse spread,
    interval spread, spectrum shares, slope, flatness, crest, kurtosis, roughness and third
    octaves, looked for near its pulse. A recipe has no cylinders, so a recipe loop's r(half)
    and r(cycle) always read "-" (and it has no comb); the engine model's renders have both.
  - **The engine model's renders** (#419, build plan B): each engine family with a
    `custom/sound/engines/FAMILY.txt` (none is shipped) as a representative plane: the Merlin as the
    Spitfire I, the Merlin two-stage as the Spitfire IX, the DB 60X as the Bf 109G-6, the BMW 801 as
    the Fw 190A-8, the Double Wasp as the F6F-3, the Double Wasp turbo as the P-47D, the Kotobuki as
    the Ki-27b, the Sakae as the A6M2, the Sakae with stacks as the A6M5, the Ha-109 as the Ki-44
    and the Homare as the Ki-84. Each is rendered at idle, half throttle, full and a throttle chop,
    as `model-FAMILY-CONDITION.wav` and `.png`, with their numbers, measures and render cost
    (`design/sound_engine_model.md`, The sheet's renders). A spec with mistakes is listed by line
    and left out (exit code 1). Then `recipe-busy-single` and `recipe-busy-twins` in `numbers.txt`,
    with no WAV: what the engines of a busy fight cost, yours and eight others' (`model-busy-*` with
    a `custom/` spec).
  - **The pops of the engines** (#419, `game/pops_sheet`), yours in ARCADE: for each of the 23
    piston families `pops-FAMILY` (idling, opened to full, chopped, then at half), `-before`, the
    same without them, and `-dive`, dived with the throttle shut. Then how many and how loud against
    the Merlin's, their cost and the limits.
  - **The bombs' renders** (#409, `game/blast_sheet`): `blast-WEIGHT-near` and `-far` for eight
    weights, 1,000 and 5,000 ft below you, four variants in turn; `rush-WEIGHT`, one falling past;
    `bombs-stick-1000ft` and `-5000ft`, `bomb-near-you`, and `bombs-guns`, your guns over a stick
    (`bombs-guns-eight`, eight planes' sticks), these through the final limiter and `-unlimited`
    without it; in ARCADE and, `-sim`, in SIMULATION. Then their measures, their loudness against your
    guns, what the limiter does, what it all costs, and the spec's guards.
  - **The crashes' renders** (#409, `game/crash_sound_sheet`): `crash-LOOK-PLANE`, each look of four
    planes, near and far, in ARCADE and then in SIMULATION; `crash-yours` and `-sim`,
    `crash-yours-shallow` and `crash-yours-leaving`, into the death screen; `collision-yours` and
    `-sim`, `collision-others`; and `crashes-busy` and `-sim`, bombs, guns and crashes at once. Then
    their measures, their loudness against a bomb and your guns, their cost, and the spec's guards.
  - **The flak's renders** (#409, `game/flak_sheet`): `flak-burst-NATION` and `-sim`, each nation's
    heavy shell close, 1,000 ft and 5,000 ft off; `flak-guns-NATION`, its light guns firing at you
    as you pass and fly over; `flak-heavy-guns`, the heavy guns' own fire; `flak-barrage` and
    `-sim`; and `flak-busy`, bombs, guns, a crash and flak at once. Then their measures, their
    loudness against your guns, their cost, and the spec's guards.
  - **The hurt engines' renders** (#410, `game/fault_sheet`), for a V12 (`merlin`), a radial
    (`bmw801`), another V12 (`allison`) and a twin with only its right engine hurt (`twin`), each in
    ARCADE and, `-sim`, in SIMULATION: `hurt-rough-ID`, `hurt-shot-out-ID`, `hurt-burnt-out-ID`,
    `hurt-out-of-fuel-ID` and `hurt-tank-ID`, with the glide after; then `hurt-howl-past-ID` and
    `hurt-howl-yours-ID`, `hurt-fall-dead`, `hurt-dying-beside`, `hurt-glide-open-sim`, `hurt-jet`
    and `hurt-busy`. Then what they cost and the guards.
  - **The balance's renders** (#455, `game/balance_sheet`), each as it is and, `-before`, as it was:
    `balance-engines` and `balance-engines-half`, every engine family in turn; `balance-throttle`;
    `balance-passes` and `balance-arriving`, one plane to eight; `balance-guns` and
    `balance-other-guns`; `balance-bursts`, one plane firing on among five in short bursts;
    `balance-watching` (and `-sim`), from your cockpit to your fall, a teammate, another and back,
    and `balance-watching-guns`, the same among firing planes; `balance-dive-p51b-3` and
    `balance-dive-p47d-1`; and `balance-busy` (the passes, the arrival, the dives and the fight
    `-sim` too). Before them, how loud every plane, engine step and fit of guns is, near and far,
    alone and in a crowd, each held to its limit.
  - **What's outside** (#463, `game/outside_sheet`; The standard for every sound): how loud each
    kind of it is, near and far, in ARCADE and in SIMULATION through a canopy and in an open cockpit,
    held to the standard, and the hits on other planes against your engine and theirs. Then
    `hits-quiet-STRENGTH-MODE`, your hits on a Bf 109E at 100, 300 and 800 u over your engine and
    guns, STRENGTH `before`, `a`, `b` (the default) or `c` and MODE `arcade` or `sim`; and
    `outside-engines`, `outside-guns` and `outside-busy`, each `-before-sim` and `-now-sim`.
  - **The wounds' renders** (#410, `game/wound_sheet`), each in ARCADE and, `-sim`, in SIMULATION:
    `wound-first`, `wound-second`, `wound-on-you`, `wound-dull` (unhurt, after one wound, after two)
    and `wound-busy`; then `wound-fatal`, and the ringing alone as it fades, `wound-ringing-fading`
    (its recipe's own `wound-ringing` is steady). Then their measures, their cost and the guards.
  - It needs no window and plays nothing. A recipe with mistakes is listed by line and left out,
    and the run ends with exit code 1.
- **`--ref-sheet DIR`** (#407): pictures every `*.wav` in DIR, real recordings kept outside the
  repo (`design/sound_engines.md`), as `NAME.png` beside it, with a `numbers.txt` in DIR. The
  pictures and numbers are the same as `--sound-sheet`'s, so a recording and a recipe can be
  laid side by side.
  - **The files:** 48 kHz, mono, 16-bit PCM WAV only (plain or extensible format; RIFF only, not
    RF64). Anything else is refused with what it is and the ffmpeg line that converts it:
    `ffmpeg -i IN -ac 1 -ar 48000 -sample_fmt s16 OUT.wav`.
  - **`--ref-from S --ref-len S`:** pictures only that window of each file (from S seconds, for
    S seconds, cut at the file's end), to look at a steady stretch. The numbers line says which
    stretch, `recording A-B s of T s`.
  - **`--ref-mark HZ`:** draws HZ and its multiples dashed on the spectrum and pulse panels: the
    predicted firing frequency, to set against the pulse the recording shows. Each file's numbers
    carry the engine measures (above), the firing line looked for near HZ (else its pulse).
  - **`--ref-cylinders N`** (#419): the engine's firing events a cycle (1-24: a V12's 12), for
    the measures' half-order comb and r(half), r(cycle); without it, no comb.
  - **No window and no audio device;** it returns before SDL starts. Exit code 0 when every file
    was pictured; 1 if any wasn't (not a WAV, the wrong format, cut short, or `--ref-from` past
    its end): the file is named on stderr and in `numbers.txt` as `NAME  NOT PICTURED: why`, and
    the others are still pictured. The `--ref-` options without `--ref-sheet` are a usage error
    (exit code 2).
  - **The recordings are references only:** never shipped, sampled or committed (owner,
    2026-12-19).

## Recipe format

A recipe is a text file in `assets/sound/` (#210; `core/sound_recipe.hpp` says the same).

- **Lines:** one setting a line. `#` starts a comment, and blank lines and indentation don't matter
  (indent a voice's lines so it reads easily).
- **Numbers:** plain decimals with no minus sign, in seconds, Hz, or shares from 0 to 1.

```
sound 1                      # the format: always the first line
kind guns                    # its type volume (optional)
length 0.40                  # seconds
voice square                 # square, triangle, saw, sine or noise
  pitch 440 -> 220 over 0.30
  duty 0.25
  envelope attack 0.005 decay 0.10 sustain 0.6 release 0.20
  gain 0.8
voice noise
  envelope decay 0.15 sustain 0
  filter lowpass 2000 -> 400
  gain 0.5
```

| Line | What it sets |
|---|---|
| `sound 1` | The format. Always the first line. |
| `length S` | Seconds, above 0 and up to 60. A one-shot's whole length. For a loop, its preview's: the waveform the sound board shows and the WAV `--sound-sheet` saves, faded out at the end with the loop's release. The board itself plays a loop until Enter again. |
| `loop` | A continuous sound (an engine, the wind), synthesized as it plays for as long as the game wants it. Without it the sound is a one-shot, rendered when it loads. |
| `kind WORD` | Top level, once (#407): its type, which of Options > Audio's type volumes it plays at on top of Effects (Type volumes): `engines`, `guns`, `explosions` or `wind-cues`. Without it the sound has no type and follows Effects alone. |
| `highcut HZ` | Top level, once (owner, 2026-12-19; Engine high-cut): the whole sound, its voices added, through two 12 dB low-passes in a row at this cutoff (10 to 20000 Hz): 6 dB down at it, 24 dB an octave above. Every engine recipe has one (a test checks); a plane's engine plays it times `sound.engine_highcut`. Without it nothing is cut, and the sound plays bit for bit as before. Its mistakes: a number out of range or not one number, and the line twice. |
| `voice WAVE` | Starts a voice: `square`, `triangle`, `saw`, `sine` or `noise`. The lines after it, up to the next voice, set it. Up to 8 voices. |
| `pitch HZ` | 1 to 20000 Hz; every voice but noise needs one. For noise it's how often it changes (up to 48000); without it, every sample (a plain hiss). |
| `pitch A -> B over S` | A slide from A to B, in a straight line in Hz, over S seconds, then held. Without `over` it takes until the sound's end. `440->220` needs no spaces. |
| `duty SHARE` | Square only: the share of each cycle it's high, 0.01 to 0.99 (0.5). The synth centres it, so it has no offset at any duty (owner, 2026-12-19): it still swings full scale twice from low to high, so off 0.5 its short part reaches past full scale at gain 1 (1.5 times at 0.25), and is held there. |
| `envelope attack S decay S sustain LEVEL release S` | Rises to full over the attack, falls to the sustain level (0 to 1) over the decay, holds, and falls silent over the release once let go. Any of the four, in any order; the defaults are 0, 0, 1 and 0. |
| `filter lowpass HZ`, `filter highpass HZ` | 10 to 20000 Hz, 12 dB an octave: a low-pass cuts what's above it, a high-pass what's below. `filter lowpass A -> B over S` sweeps like a slide. One of each a voice. |
| `filter ... track [POWER]` | Last on a filter line (owner, 2026-12-20, the warm engines): its cutoff follows the voice's own pitch as it plays (the rpm, the engine's factor or prop, Doppler), times the voice's pitch ratio to POWER (0.01 to 2; 1 without it: in step, so a tone keeps its colour at any rpm; 0.5 falls half as far in octaves). The ratio is read on a 1/1024 grid, so a glide sets the filter again only as it moves. At ratio 1 (the sheet, the board as written at full throttle) it's as written. Without it the cutoff is as written, and the voice plays bit for bit as before. Its mistakes: a power out of range, and a filter with no cutoff before it. |
| `gain SHARE` | The voice's loudness, 0 to 1 (1). |
| `start S` | Seconds after the sound's start that the voice begins (0). |

- **How a voice is made:** its wave, then the low-pass, the high-pass, the envelope and the gain
  (an engine voice's bark, rough and swell come between the envelope and the gain: Engine lines).
  The voices are added together (a twin's pair mixed), then go through the `highcut` if there is
  one, then the live gain. Past full scale a sample is held at full scale, never wrapped.
- **Letting go:**
  - **A one-shot's voices** are let go their release before its end, so each ends with it. A
    voice whose start and release reach the end would be silent, so it's a mistake.
  - **A loop's** are let go when the game stops it.
  - **A loop's preview** (its `length`) lets them go their release before the preview's end, as if
    the game stopped it there. A voice whose release doesn't fit after its start fades over its
    second half instead (no mistake: the loop itself is fine).
  - **A release** is never shorter than 2 ms, so nothing ends with a click.
- **A loop as it plays:**
  - Its attack and decay play as it starts, and its sustain holds for as long as it plays.
  - Its slides and sweeps run once from its start, then hold.
  - The game changes its pitch and loudness live (the throttle, Doppler): its pitch glides over
    10 ms (480 samples), its loudness and pan over 256 samples (How the engine runs, What
    glides).
- **A sound's type** (#407, Type volumes) is its recipe's `kind` line, and nothing else: not its
  file name, not the code that plays it. So a sound plays at the same type volume wherever it
  plays (in flight, on the sound board), and each new sound of a later phase says its own: a gun
  or a hit `kind guns` (#408), a bomb, a blast or flak `kind explosions` (#409), the wind, the
  wires, the cockpit noise and the cues `kind wind-cues` (#410). It's top level, so it may come
  anywhere after `sound 1` (by the format line reads best), and the synth never reads it: a
  recipe's samples, and the golden hashes, are the same with it as without. `sound 1` stays the
  format; a recipe without the line reads as it always did. Its mistakes: a word that isn't one of
  the four (`none` included: leave the line out), a second word, and the line twice.
- **Mistakes:** every one is listed with its line, and the good lines are still read. They include
  a wrong word, a number out of range, a setting given twice, a voice with no pitch, a voice that
  starts at or after the sound's end, and a one-shot's voice whose release (2 ms at least) doesn't
  fit between its start and the sound's end. A sound with mistakes stays silent.
- **Integer maths:** numbers are read in millionths with integer maths, so every compiler reads a
  recipe the same way. Times become 48 kHz samples, pitches milli-Hz, and shares 1/65536ths.

### Engine lines (#407)

An engine family's recipe (`assets/sound/engine-<family>.txt`, `design/sound_engines.md`) is a
`loop` written at full throttle, at its family's rated rpm. These lines make it play as each
plane's engine. None of them changes a recipe that doesn't use them: `sound 1` stays the format,
and the two older golden hashes are unchanged.

```
sound 1
loop
kind engines                 # every engine plays at the Engines volume (Recipe format)
length 2.0
highcut 7500                 # its scratchy top cut (Engine high-cut)
rpm 3000                     # written at 3,000 rpm: a Merlin at full throttle
voice noise                  # the exhaust bark: a soft, dark thump
  pitch 5000
  bark 300 width 0.45 depth 0.85 rise 0.1
  rough 0.35
  filter lowpass 1200 track 0.35
  swell 0.25
voice square                 # the firing: rounded off at twice its pitch (4.9 times at idle)
  pitch 300
  duty 0.2
  filter lowpass 600 track 0.5
voice triangle               # the prop: its pitch the plane's own blade-pass
  pitch 71.55
  prop 1
  filter lowpass 180 track
voice sine                   # a turbo: rises faster than the crank
  pitch 3400
  follow 2.2
  swell 3
```

| Line | What it sets |
|---|---|
| `rpm N` | Top level, once: the rpm the recipe is written at, its full throttle (100 to 10000; without it, 3000). The game plays it at the throttle's rpm share times the engine's rated rpm over N (`rpm_factor`, `core/engine_sound.hpp`), so one recipe serves every engine of its family at its own rpm. |
| `idle SHARE` | Top level, once: a jet's. At idle it plays at this share of its full pitch, rising in a straight line to full at full throttle (0.01 to 1). Without it, a piston's: the throttle's 500-3000 line (`engine_rpm`), a sixth at idle. |
| `afterfire SIZE [rate N] [for S] [muffle HZ]` | Top level, once, in a loop (#419): it pops after a throttle chop and in a dive with the throttle back, as the engine specs' line of the same name says it (`design/sound_engine_model.md`): their size (0 to 1), how often (1 to 20 a second; 4) and for how long after a chop (0.2 to 5 s; 1.5); `muffle` a low-pass they sound through (100 to 4000 Hz), a turbo's turbine. They're heard only as a plane's engine, added to the recipe and never in it: with none sounding it plays bit for bit as without the line. Without it, no pops. |
| `bark HZ [width SHARE] [depth SHARE] [rise SHARE]` | The exhaust bark, any voice (made for noise): the voice swells HZ times a second at full throttle (1 to 20000), its rate following the engine's speed as a pitch does. Each swell is a firing stroke's pulse: full at its start, falling away squared over `width` of the cycle (0.05 to 1; 0.5), down by `depth` (0 to 1; 1, silent between). With `rise` (owner, 2026-12-20, the warm engines; 0.01 to 1, rise and width a whole cycle at most) it's a **soft bark**: it rises from the floor on an S-curve over `rise` of the cycle, then falls on another over `width`, so it has no edge anywhere and thumps rather than sizzles. Without `rise`, the sharp bark, bit for bit as before. |
| `rough SHARE` | Pulse roughness: each cycle (the bark's, or a tone's own) plays at a random level from 1 - SHARE to 1, so no two strokes are alike (0 to 1). The levels come from the sound's seed, so a seed always gives the same ones. A noise voice needs a bark for it. On a soft bark it sets only each swell's height: the floor between swells stays steady, so a new stroke's level brings no step either. |
| `follow POWER` | A whine apart from the crank (a turbo, the DB 60x's fluid coupling): its pitch follows the throttle's rpm share to this power (0 to 4; 1, with the crank). 2 rises two octaves for each octave the engine rises. At full throttle it's as written. |
| `swell POWER` | Its loudness follows the rpm share to this power (0 to 4; 0, steady): 1 is half as loud at half the rpm, 3 a turbo that's near silent at idle. Never louder than written. |
| `prop TIMES` | The prop's beat, tone voices only (0.25 to 8): played for a plane, the voice's pitch is that plane's blade-pass (blades x reduction x rated rpm / 60) times this, following the throttle, so a prop-only fit is heard. Its `pitch` line is what plays with no plane (the sound sheet, the board as written): the family's own blade-pass. |

- **The order in a voice:** its wave, the filters (a tracked one's cutoff from the voice's pitch
  as it plays), the envelope, then the bark, the rough level (on a soft bark, inside it), the swell
  and the gain.
- **The pitch it plays at** (`ContinuousVoice`, `core/synth.hpp`): its pitch line x the live
  pitch (Doppler) x the engine's factor (or, for a prop voice, its blade-pass over its pitch
  line) x the rpm share (or the share to the `follow` power). A step that would change nothing is
  skipped, so the older sounds play bit for bit as before.
- **A twin** (`EngineTune::engines` 2) plays each voice twice, the second at the rpm share x
  (1 + `sound.twin_detune`), the pair mixed at 0.707 each. The second engine's bark and rough
  levels run on their own. (A recipe's twin; on the engine model a twin's two models add with no
  twin gain, `design/sound_engine_model.md`.)
- **Integer-only, as the rest:** the powers are `pow_q16` (a log2 and exp2 in fixed point, to
  1/65536), the roughness is the synth's own noise, seeded per voice. The rpm share glides over
  10 ms, like the pitch. The audio thread still allocates nothing: a voice holds room for 16
  (8 voices x 2 engines).
- **Mistakes** (each by line, the good lines still read): a number out of range; any of these
  lines given twice in its place (the recipe's `rpm` or `idle`, a voice's `bark`, `rough`,
  `follow`, `swell` or `prop`), or `width`, `depth` or `rise` twice on one bark line; a word after
  `bark` other than `width`, `depth` and `rise`; a soft bark's rise and width past a whole cycle;
  a filter's `track` power out of range; `prop` on noise; and `rough` on noise with no bark.
- **The warm lines** (`rise`, `track`; owner, 2026-12-20) change nothing in a recipe without
  them: the four older golden hashes didn't move, and a fifth pins them (Acceptance).

## Architecture (for the v0.3 build)

| Part | Where | What |
|---|---|---|
| Synth | `core/synth.*` | Voices, envelopes, noise and filters, integer-only; renders a recipe to 48 kHz 16-bit samples, and plays a loop block by block with a live pitch and gain (the continuous voice). Pure and deterministic, pinned by a golden hash. (`wof-sound`) |
| Recipes | `core/sound_recipe.*` | The recipe text format, with errors by line number; a sound's type (`SoundKind`, its `kind` line, #407). Pure: the front end reads the files. (`wof-sound`) |
| Sound space | `core/sound_space.*` | Pan, loudness by distance and height, Doppler and muffling, as pure maths; `SoundParams`; an engine's rpm share (`engine_share`); Sound Mode's rule for the outside and for your own engine (`HearMode`, `Muffle`, `outside_muffle`, `own_engine_muffle`, `stack_muffles`, #407). (`wof-sound`) |
| Engine sounds | `core/engine_sound.*` | Every plane and engine step's real engine, family, rated rpm, prop and engines (#407, `design/sound_engines.md`); its recipe's name, its rpm factor, its blade-pass and its `EngineTune` for a continuous voice (with the tuning's high-cut scale, `highcut_q16`); each plane's cockpit, open or closed (`cockpit_of`, Sound Mode). Reads the planes and fits, never changes them. (`wof-sound`) |
| Engines in flight | `core/engine_listen.*` | Which planes' engines are heard and how (#407, Engines in flight): the listener, the bed, the heard planes, each one's `VoiceParams`, and the voices' starts, sets and stops as a plan. Pure. (`wof-sound`) |
| Engine voices | `game/engine_sounds.*` | Plays the plan on `Audio`'s voices, one a heard plane; reads the engine recipes from the library (`wof-sound`) |
| Guns | `core/gun_spec.*`, `core/gun_model.*`, `core/gun_voice.*` | The gun spec format, the model that builds each gun's shot tables, and the voice that fires a plane's guns from them, with its body and limiter (#408, design/sound_guns.md). Integer-only, pinned by golden hashes. (`wof-sound`) |
| Hits | `core/hit_model.*`, `core/hit_voice.*`, `core/hit_sound.*` | Every calibre's hit on every surface, built from the rounds' figures with the gun model's own parts (`core/shot_parts.*`); the stream that plays a struck plane's; each plane's construction, and what an event's hit is (#408, design/sound_guns.md, Hits). The first two integer-only, pinned by golden hashes. (`wof-sound`) |
| Hits in flight | `core/hit_listen.*`, `game/hit_sounds.*` | Each tick's hits, whose they are and how they're heard, as a plan (pure), and what plays it on `Audio`'s hit streams (#408, Hits in flight). (`wof-sound`) |
| Guns in flight | `core/gun_listen.*`, `game/gun_sounds.*` | Every firing plane's rounds and how its guns are heard, yours and the others', as a plan (pure), and what plays it on `Audio`'s gun voices (#408, Guns in flight). (`wof-sound`) |
| Bombs | `core/blast_model.*` | Every bomb's real charge by its weight, and a blast of each size, built from it with the guns' and hits' own parts (`core/shot_parts.*`; #409, design/sound_blasts.md). Integer-only, pinned by golden hashes. (`wof-sound`) |
| Crashes | `core/crash_model.*`, `core/crash_sound.*` | The layers a crash is made of, a crash's plan of them and the voice that plays it (integer-only, pinned by golden hashes); each plane's weight, and what a crash in the game is (#409, design/sound_blasts.md). Its tables and the blasts' are built from `core/blast_parts.*`. (`wof-sound`) |
| Flak | `core/flak_model.*`, `core/flak_sound.*` | The four heavy guns' shells, and a burst and a gun's own fire of each, built from `core/blast_parts.*` (integer-only, pinned by golden hashes); when a gun on the ground has fired, whose it is, and which plane's gun a light one sounds as (#409, design/sound_blasts.md, Flak). (`wof-sound`) |
| Blasts, crashes and heavy flak in flight | `core/blast_listen.*`, `game/blast_sounds.*` | Each tick's blasts, crashes and heavy flak, how loud, how late and which are heard, and the falling bombs' rush, as a plan (pure), and what plays it on `Audio`'s voices, the light flak guns' plan too (#409, Blasts, Crashes and Flak in flight). (`wof-sound`) |
| Light flak guns in flight | `core/flak_listen.*` | Which light flak guns are heard and how, each round of theirs counted, as a plan (pure) (#409, Flak in flight). (`wof-sound`) |
| Pops | `core/engine_pops.*` | What an engine recipe's `afterfire` line plays over it: the engine model's own afterfire, of an engine with no cylinders (#419, `design/sound_engine_model.md`, The families on recipes). Integer-only, pinned by golden hashes. (`wof-sound`) |
| Hurt engines | `core/engine_fault.*` | One engine's faults, sample by sample: missed firings, coughs, a knock, its last fuel, and each way it dies; for the engine model and, as dropouts and a wavering pitch, a recipe's voice (#410, design/sound_blasts.md, Engines). Integer-only, pinned by golden hashes. (`wof-sound`) |
| Gliding | `core/glide_listen.*`, `game/glide_sounds.*` | The wind over a plane with no engine and your propeller turning in it, as a plan (pure), and what plays it on `Audio`'s voices (#410, Hurt engines and gliding). (`wof-sound`) |
| Wounds | `core/wound_listen.*`, `game/wound_sounds.*` | Your own wounds' shock, the ringing and what stays, as a plan (pure), and what carries it out on `Audio`'s hearing (#410, Wounds). (`wof-sound`) |
| Balance | `core/balance.*` | How loud every engine and fit of guns is as made, what brings each level with the others, and the ceilings on a crowd of them, for the planners (pure; #455, Balance). (`wof-sound`) |
| Loudness | `core/loudness.*` | BS.1770's K-weighted loudness, for the sheet and the tests (#455). (`wof-sound`) |
| Mixer | `core/mixer.*` | The voice pools, the effects and music buses, the volumes (squared, `volume_gain`) and the effects' type volumes (`Volume::Engines` to `WindCues`, `type_volume`, #407), the mute, the background fade and pausing the effects; the commands that drive it from the main thread (`MixerCommand`) and which may be thinned (`thin_commands`); the final limiter (`FinalLimiter`, #409), which `play_out()`, what the device is fed, goes through and `mix()` doesn't. Pure; neither allocates or takes a lock, as SDL's audio thread calls them. (`wof-sound`) |
| Audio ring | `core/spsc_ring.hpp` | A fixed-size lock-free queue for one writer and one reader, the main thread's way to the audio thread and back. (`wof-sound`) |
| Sound sheet | `core/sound_sheet.*` | `--sound-sheet`'s and `--ref-sheet`'s pure parts: a sound's WAV bytes, reading a WAV back (`read_wav`), its numbers, its pulse and its picture. (`wof-sound`) |
| Audio engine | `game/audio.*` | The recipes (`SoundLibrary`: read beside the game, `custom/sound/` first, re-read when they change) and SDL3's audio stream (`Audio`); feeding the mixer from the world's events and the planes (S2); the volumes and type volumes from Options > Audio (`set_volumes`, `set_type_volumes`; `main.cpp` sends them as they change), and every sound's type from its recipe. (`wof-sound`) |
| Asset files | `game/asset_path.*` | A file beside the game, `custom/` before `assets/`, and a folder's list. (`wof-sound`) |
| Sound board | `game/sound_board.*` | The `--sound-board` screen, and `--ref-sheet`'s file reading and writing (`save_ref_sheet`); `--sound-sheet`'s file writing is in `main.cpp`. (`wof-sound`) |
| Music | `core/music.*` | The score format, the sequencer that turns a score into note events, and the intensity level as a pure function of the game's state. (`wof-music`) |
| Music player | `game/music_player.*` | Reads and live-reloads the scores, plays them on the music bus, and changes level on the beat (`wof-music`) |

### How the engine runs (#210)

- **Two threads:** the main thread reads the recipes and sends commands; SDL's audio thread
  calls `Audio`'s callback, which runs the commands and mixes.
- **The command ring:** play, start (a sound, an engine model, a plane's guns or its hits, a bomb's
  blast, a crash, a flak burst or gun), a gun voice's rounds, a stream's hits, change, stop, stop
  all, the volumes, the type volumes, the mute, the background, pausing, your hearing (Wounds) and a
  new bank go from the main thread to the audio thread through a lock-free ring
  (`core/spsc_ring.hpp`, 2048 commands) of plain values (`MixerCommand`, `core/mixer.hpp`). If it's
  full, commands wait on the main thread, in order, and go next frame.
- **When the audio thread isn't keeping up** (8192 commands waiting, then each time what's left
  has doubled; `thin_commands`), only the stale ones go, logged once, and the rest keep their
  order:
  - every play and every hit: a one-shot that late would sound at the wrong moment anyway;
  - a voice's change followed by a later change or the stop of the same voice;
  - the volumes, the type volumes, the mute, the background, the pause or a hearing (Wounds)
    followed by a later one of its kind (the type volumes are their own kind, and so are the game's
    hearing and the sound board's, so the latest of each always goes through).

  A start of any kind (`Start`, `StartEngine`, `StartGuns`, `StartHits`, `StartBlast`,
  `StartCrash`, `StartFlak`), a gun voice's rounds (`Fire`), a stop, stop all and a new bank are
  never dropped: a lost stop would leave a loop playing for good, lost rounds would be shots never
  heard, and a lost bank would never be freed.
- **What glides, so nothing clicks** (`core/mixer.hpp`):
  - a voice's gain and pan: 256 samples (5.3 ms);
  - the muffle's cutoff: 256 samples, evenly in octaves. Coming on, it sweeps down from open
    hearing as the muffled sound fades in over the plain one. Going off, it sweeps up to open,
    then the plain sound fades back in over another 256 (even open, the filter lags it a
    little), and only then is the filter dropped;
  - a loop's pitch: 480 samples (10 ms);
  - an engine's high-cut, when `sound.engine_highcut` changes: 480 samples (10 ms);
  - a one-shot's pitch changes at once: it's resampled, so its wave goes on unbroken, only faster
    or slower;
  - a stop: a one-shot fades out over 256 samples (your own crash over a quarter of a second), a
    loop over its recipe's releases;
  - the volumes, the type volumes, the mute and pausing the effects: 256 samples; the background:
    0.1 s.
- **Banks:** the main thread renders every recipe into a bank, which never changes once made, and
  hands it over through the ring. The bank it replaces stays with the audio thread until no voice
  plays from it (`Mixer::uses`), then comes back on a second ring, and the main thread frees it.
  So the audio thread never allocates, frees or locks, and a recipe changed mid-sound never cuts
  the sound off. At most 8 banks are out at once; past that, a change waits.
- **Voices the game controls** (an engine, the board's sound) have a handle from `Audio::start`,
  changed with `set` and given back with `stop`; one-shots played with `play` need none.
- **The music's own voices** (`sound.music_voices`, on top of `sound.voice_cap`): effects never
  take them. With every voice of a bus busy, that bus's quietest goes first.
- **The voice limit** (#408; design/sound_guns.md, The voice limit): when every effects voice is
  busy and one more starts,
  - **the quietest as heard goes:** each voice's own gain times its type's volume (Effects and
    Master are left out, as they turn every effect down alike). So one of a type at 0 goes first
    of all, then one already fading out, then the quietest; of equals, the oldest;
  - **a blast, a crash or a flak burst counts as what's left of it** (#409, `PlayOptions::level`,
    `full`, `length`): its gain says only how far off it is, so it also tells the mixer how loud its
    own samples are and how it dies away. One that has all but gone gives way before an engine.
    Every other sound is ranked by its gain, as before;
  - **a kept voice never goes** (`PlayOptions::keep`): your own engine, your guns, the hits on
    you and your crash; at most four at once, so there's always room for the rest;
  - **a new one quieter than all of them is refused,** unless it's to be kept itself;
  - **the main thread is told:** a notice of each voice dropped or refused comes back on a third
    ring (`Audio::ended`), and whoever held it lets it go. Your engine starts again at once, your
    guns with their next rounds, the hits on you with the next hit;
  - **a way back for the others:** the audio thread says how many effects voices are free after each
    block it mixes (`Audio::room`, less the starts still on their way to it). While there's room the
    nearest dropped engine starts again, one a tick; with none waiting, so do a dropped plane's
    guns, with its next rounds, and a struck plane's hits, with its next hit. One that has come back
    doesn't again within a second, and with no room nothing is tried, so a full mixer never has a
    voice started and dropped frame after frame.
- **The type volumes** (#407, Type volumes): a voice keeps its type from its start
  (`PlayOptions::kind`, which `Audio` sets from the recipe's `kind` line; the music's voices have
  none). The mixer adds each effect into its type's own sum (those that pause and those that don't
  apart, as before), and once a frame scales each type's sum by that type's volume, then all the
  effects by Effects, then everything by Master: Master x Effects x type, each squared. A sound of
  no type skips the type step, and at 100 a type's sum passes unchanged. The pause fade is
  applied once, to the sum of every type's pausing effects already at their volumes (#408, The
  pause fade), so with every type at 100 it's the single sum exactly, however many types fade.
- **Pausing the effects** (`Audio::hold_effects`): the effects that pause fade out over 256
  samples and hold their place, started ones too, and resume from it, fading back in. The music,
  and the effects that don't pause (the sound board's), play on. A held voice that's stopped is
  gone at once. Which music plays while paused is still open (Edge cases).
  - **The death screen, after a crash of yours or leaving the battle area**
    (`EffectsHold::Ending`, #409): they fade over
    `sound.death_fade_s` instead, and one that rings (`PlayOptions::rings`: your crash) plays on.
- **The final limiter** (#409, `FinalLimiter`): bombs over guns over an engine can pass full scale,
  and cut flat there they crackle. What the device is fed (`Mixer::play_out`) is turned down for
  that moment instead.
  - **Both sides by one gain,** so nothing moves across; a ceiling of -0.3 dBFS; 1 ms of look-ahead,
    which is all the lateness it adds; a 120 ms release.
  - **Under the ceiling nothing changes:** each sample comes out exactly as it went in, 1 ms later,
    and exactly so again once its gain is back up.
  - `Mixer::mix` is the same mix without it, for the sheet's renders and the tests.
- **No device:** the game runs silent and logs it once.

## Phases (v0.3)

| Issue | What | Agent |
|---|---|---|
| #210 S1 | The audio engine: synth, recipe format, sound board and `--sound-sheet`, position, Doppler and muffling. The Options > Audio page (main session). | `wof-sound` |
| #211 S2 | Weapons, every plane's engine, explosions, flak and hits, in four phases (owner, 2026-12-19), each its own pull request and test build: | `wof-sound` |
| #407 S2.1 | Engines: yours and every plane's, by real engine family (design/sound_engines.md) | `wof-sound` |
| #408 S2.2 | Guns and hits: each real gun at its real rate, hits by calibre; the voice limit | `wof-sound`, main session (gun ids, shot event) |
| #409 S2.3 | Bombs, crashes, collisions and flak, by real size (design/sound_blasts.md, steps 0-3) | `wof-sound` |
| #410 S2.4 | First part, in v0.1.2 (design/sound_blasts.md, steps 4-5): engine damage (misfires, rough running, seizing, windmilling, dry-tank sputter, one-engine twins), falling planes, wounds. Later: wind and biplane wires, and the cues (Morse SOS, low-fuel double whoop, stall buffet) | `wof-sound` |
| #212 S3 | Cockpit and menu sounds, and wind | `wof-sound` |
| #213 M1 | The music engine; the title and menu theme with national touches; the hangar tune | `wof-music` |
| #214 M2 | In-flight music at three intensity levels | `wof-music` |

## Edge cases

- **No audio device,** or SDL fails to open one: the game runs silent and logs it once.
- **A bad recipe or score:** its mistakes are listed by line. The sound is left silent until it's
  fixed, and the game keeps running.
- **Pausing** pauses the effects. What music plays while paused is an open question.
- **Many sounds at once,** for example a big flak barrage: a cap on voices drops the quietest and
  farthest first.

## Acceptance

- **S1:** the synth's output for a recipe is identical on every run and on every compiler (a
  golden hash, as the ground has, tested on Windows and Linux). `tests/test_synth.cpp` pins
  five: a one-shot (`0xd404cd2a2e828423`), a loop with live pitch and gain
  (`0xe34cc85908b8b82e`), since #407 an engine loop with every engine line, as a twin, its
  rpm share and tune changed as it plays (`0x425f7af73a523ecc`: the same on every compiler, MSVC
  and clang checked, GCC in CI), since the engine high-cut (owner, 2026-12-19) the same lines
  with a `highcut`, as a twin, its scale moved twice as it plays (`0x228a1bf87a009b4c`, MSVC and
  clang checked), and since the warm engines (owner, 2026-12-20) soft barks and tracked filters
  at several powers, as a twin from idle, its rpm, pitch and tune changed as it plays
  (`0xd5c1474b5473dfc2`, MSVC and clang checked). None of the older ones moved: their recipes
  have no `highcut` (the first three), and none has a `rise` or a `track`.
  - Mistakes are reported by line, and the sound board plays every sound.
  - Position, Doppler and muffling are unit-tested on their numbers.
  - Tool modes open no audio device.
- **M1 and M2:**
  - Score mistakes are reported by line, and the sequencer's events are unit-tested.
  - Level changes land on the beat.
  - Each loop joins its start with no gap.
- **Every sound and tune:** the owner has listened and approved it before its pull request merges.

## Open questions

1. **The full list of effects,** and which cockpit warnings and lamps get sounds. Settled before
   S2 and S3.
2. **What triggers each intensity level exactly:** how far enemies must be, and for how long the
   music holds combat after a fight. Settled before M2.
3. **How many tunes,** and how long each loops.
4. **Each nation's motif:** which period style for each.
5. **Music at the edges:**
   - what plays in the pause menu, at the base panel, after a run, and on the training range;
   - how one screen's tune hands over to the next (a fade, or on the beat).
6. **The three levels:** layers of one piece, added and taken away, or separate tunes at a shared
   tempo.

Each agent stops and reports when its spec reaches one of these unsettled.
