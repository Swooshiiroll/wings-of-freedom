# Sound S2.3 and S2.4a: bombs, crashes, flak, dying engines and wounds (#409, #410)

> **Status: confirmed by the owner (2026-12-23). All five steps are built and the owner approved
> them all: the bombs, the crashes, the flak, the hurt and dying engines and the wounds (decided 16
> to 18 and 23 to 27).** The owner asked for
> "an engine dying sound, crashing, bomb explosions, as well as sounds muffling when the pilot is
> hit", and answered four rounds of questions (Decided, at the end). It ships in **v0.1.2**.
> The audio engine is `design/sound.md`, the guns and hits `design/sound_guns.md`, the engines
> `design/sound_engine_model.md`. Numbers marked **(start)** are tuning values the owner judges by
> ear; *est.* is not yet sourced.

## At a glance

- **Bombs** burst by their real charge, from 10 kg to 1,800 kg, and rush through the air as they
  fall.
- **Crashes** sound by how the plane hits (steep, middle, shallow), its size, and what it's made of.
  Two planes colliding in the air crunch.
- **Flak:** heavy shells bang with a deep whump; light flak guns crack at their real rates.
- **Engines** run rougher as they're damaged, then die by their cause. Shot-down planes howl down.
- **Wounds** shock your hearing for about 4 seconds, with a faint ringing, and leave it a little
  duller for the rest of the flight.
- **Far explosions arrive late in SIMULATION,** as real sound does. In ARCADE they're heard at once.
- **Nothing changes in the simulation,** the saves or the network messages. Everything is worked
  out from what the game already sends, so there is no protocol bump, and co-op clients hear it all.

## Bombs

### The blast

A small model, as the guns and hits have: built at load from real figures, integer-only, the same
on every compiler. Each size has several different blasts, so a stick of bombs is never one sound
repeated.

- **Its layers:**
  - **The crack** of the shock wave: short, broad noise. It carries the sense of nearness, and the
    air takes it away first.
  - **The whump:** the blast's body.
  - **The tail:** a low rumble rolling away, with earth and stones falling back on a close one.
- **By size.** A blast's length grows with the cube root of its charge, so a big bomb is lower and
  longer. Taken literally, a 500 lb bomb's centre would be about 30 Hz and the 1,800 kg's about
  15 Hz, which most speakers can't play. So the real figure sets the length and the order of sizes,
  and the pitch is squeezed into what can be heard (about 45 to 160 Hz).
- **Loudness between sizes:** half the real spread in dB is kept, the guns' own rule
  (`sound.gun_level_spread`): the 1,800 kg is about 11 dB over a 10 kg, not 22.
- **The size** comes from the `Blast` event's radius (`bomb_weight_lb`), so a client needs nothing
  new. Each bomb's real charge is researched in step 0.

### The falling rush (decided 6, 7)

Every bomb is heard falling, yours too: a breathy, rough rush of wind over its fins. Not a clean
film whistle.

- **It follows the bomb:** louder and higher as it speeds up; heavier bombs are lower; by distance,
  pan and Doppler. Yours sinks away from you. One falling near you grows until it bursts.
- **It comes in over half a second** after the release, so it never starts with a jump.
- **The nearest 6** are heard (`sound.whistle_voices`, **(start)**).
- **In SIMULATION** your loud engine and canopy will cover most of your own bombs' rush. That is
  how it really was.

### How far (decided 5)

Every bomb goes by distance alone, yours included. The numbers are the game's existing rule
(`sound.falloff_u`, `sound.height_factor`), dropping from straight above:

| Height | ARCADE | SIMULATION, closed canopy | Heard after (SIMULATION) |
|---|---|---|---|
| 500 ft | -4 dB | -10 dB | 0.4 s |
| 1,000 ft | -6 dB | -12 dB | 0.8 s |
| 2,000 ft | -10 dB | -16 dB | 1.6 s |
| 5,000 ft | -16 dB | -22 dB | 4.1 s |
| 10,000 ft | -21 dB | -27 dB | 8.2 s |
| 15,000 ft | silent | silent | |

Start level: a 500 lb bomb 1,000 ft below you is about as loud as your own guns in ARCADE.

### Late by distance (decided 4)

- **SIMULATION:** a blast, a crash, a collision or a flak burst is heard when its sound has had time
  to reach you, at `sound.speed_u_s`. It's measured to where you are now, not where you were, so
  flying away delays it more.
- **ARCADE:** with the flash.
- **Everything else is as it is today:** engines, guns and hits aren't delayed in either mode.

## Crashes

### Hitting the ground (decided 8)

A crash is heard when its crash site appears, and by the same look (`core/wreck_site`):

| Look | Angle | What you hear |
|---|---|---|
| Steep | over 50° | One huge slam, and the fuel going up with it |
| Middle | 20° to 50° | A slam, then tearing as it breaks up, then the fuel |
| Shallow | under 20° | A long scraping, ripping slide (1.5 to 2.5 s **(start)**, longer as it's shallower), bits breaking off, a smaller burst of fire |

- **The fuel** is a softer, slower whoomp than a bomb: fuel burns, it doesn't detonate.
- **By size:** bigger planes are deeper, heavier and longer.
- **By what it's made of,** from the construction table the hits use: metal crumples and tears,
  fabric over tube rips and snaps, wood splinters.
- **Dry and real,** as the hits the owner picked: no clean ringing notes and no pitch sweeps.
- **Built from layers** (slam, tear, slide, fuel), so 55 planes don't each need their own.

### Your own crash (decided 9)

It plays to its end over the death screen, which silences everything 1.5 s after the crash today.
Engines and guns fade out over about a second instead of cutting. Leaving the death screen early
fades the crash out quickly. The wreck's fire has no sound (not picked).

### Collisions in the air (decided 14)

A heavy crunch and tear at the `Collision` event, by both planes' materials and sizes. Yours is
the loudest. If both planes fall, each then has its own crash.

## Flak (decided 10)

- **Heavy bursts:** a hard bang with a deep whump behind it, by the shell's real calibre. Close
  ones crack; far ones only thud.
- **Heavy guns' own fire:** a dull thud from the ground, only when you're low and near.
- **Light flak guns** fire with the gun model's sounds at their real rates, from where they stand.
  The nearest 4 are heard (`sound.flak_voices`, **(start)**). Their rounds hitting you already sound.
- **Left out:** a flak gun being destroyed keeps no sound of its own beyond the bomb or rounds that
  did it.

## Engines

### Running rough (decided 10)

- **From a third of its health gone,** when the smoke starts, an engine misfires now and then. It
  gets worse to about a quarter of its firings missing, with short coughs, when it's nearly dead.
- **From two thirds gone** a metal knock joins in, once a turn.
- **Limp mode** (after the standard extinguisher) stays rough for the rest of the flight.
- **A twin's engines** each run rough by themselves, and one dead engine leaves only the live one
  (both play today).
- **Every plane** does it, so you can hear a damaged enemy.
- **Every engine plays its recipe** (#419, decided 57 and 58 in design/sound_engine_model.md; when
  this was decided 11 of the 24 families played on the engine model, which can drop single firings).
  So every plane has the simpler version: short dropouts, a wavering pitch and the bangs, grinding
  and stop over them. Only a `custom/` spec's engine misses firing by firing.

### Dying, by its cause (decided 2)

The game cuts the power at once, whatever the cause.

| Why it stopped | What you hear |
|---|---|
| **Shot out** | A bang, metal grinding as the revs collapse, and a hard, clunking stop, in about 1.2 s **(start)** |
| **Burnt out** | It has been rough and knocking through the fire. Then the knocks bunch up and it seizes, in about 0.8 s **(start)** |
| **Out of fuel** | It coughs in the last 3 s or so of fuel, catches once or twice, and fades as the power goes |
| **Tank ruptured** | The same, starting when the tank goes: it has no warning, so it sputters for about 3 s after the power has gone |

- **Everyone's:** other planes' engines die the same way, by distance. A plane out of fuel that isn't
  yours sputters from when it stops, as only your own fuel is known exactly enough to start sooner.
- **The F-22's jet** has no pistons: shot out, a few deep thumps and a falling whine; out of fuel, it
  simply spools down.

### Gliding (decided 12)

- **Out of fuel or a ruptured tank:** the propeller still turns in the wind, a slow whoosh of its
  blades that follows your airspeed, over the wind.
- **Shot out or burnt out:** the engine has seized, so the blades stand still and there's only the
  wind rushing past.
- **The tachometer stays as it is** (0 with the engine stopped); this is only sound.
- **In SIMULATION** an open cockpit lets in more of the wind than a closed one.

### Falling planes (decided 3)

- **Lost a wing, the tail or its pilot, and the engine still good:** the engine races past its rated
  revs and howls as the plane dives, up to about 25% over **(start)**, until it hits the ground.
- **The engine dead:** only the wind, then the crash.
- **Yours too,** heard from the camera, which follows you down.
- **A falling plane keeps its place** among the 8 engines heard, so its howl isn't cut off halfway.

## Wounds (decided 1, 11, 13)

- **The shock:** when a wound lands, whatever caused it, everything drops to a dull, quiet murmur at
  once (a low-pass at 500 Hz and 8 dB down **(start)**). It clears over about 4 s, and 5 s for the
  second wound.
- **The ringing:** faint and high, fading over the same seconds.
- **What stays:** your hearing settles a little duller after each wound until you land and are
  patched up.
  - **In ARCADE:** everything above about 7,000 Hz is softened after the first wound, and above
    about 2,500 Hz after the second **(start)**. The numbers in the old plan gave 17,000 Hz for the
    first, which nobody would notice.
  - **In SIMULATION** your canopy already cuts far below that, so each wound takes the cockpit's own
    cutoffs down half an octave instead **(start)**.
- **What it covers:** everything you hear from your cockpit, hits on you included. Not the ringing.
- **Damage to the plane doesn't dull sound:** only the pilot's wounds do (decided 27; the plan had
  cockpit damage do it too).
- **The fatal wound:** the view leaves the cockpit and the muffling ends, so you hear your plane howl
  down and crash at full strength.
- **Only yours:** in co-op, a teammate's wounds don't change what you hear, watching them included.

## The mix

- **Options > Audio:** the **Explosions** slider comes alive (bombs, their rush, crashes,
  collisions, flak). Dying and howling engines and the propeller follow **Engines**. **Wind & Cues**
  comes alive with the glide's wind and the ringing.
- **A limiter on the final mix.** Bombs and crashes on top of guns would go past full scale and
  crackle. A limiter turns the whole mix down for a moment instead. Below that point nothing
  changes, so the approved guns and hits stay as they are.
- **Voices:** up to 12 blasts and crashes at once (`sound.blast_voices`, **(start)**). Your own crash
  is never dropped.
- **No clicks or ticks:** the hits' limits hold for every sound here.

## What changes in the code

| | What |
|---|---|
| **New, `wof-sound`** | `core/blast_model` (bombs, fuel, flak bursts), `core/crash_model` (slams, tears, slides, collisions), `core/blast_listen` (which are heard, how loud and how late), the falling rush, the wound hearing in `core/sound_space`, the final limiter in `core/mixer`; their sound board and `--sound-sheet` entries; tests |
| **Changed, `wof-sound`** | `core/engine_model`: misfires, a knock, seizing, turning in the wind and racing. With none of them on, an engine is sample for sample as today, and its golden hashes don't move |
| **Main session** | The two sliders, the death screen's fade, this document, the notes |
| **Tuning** | New `sound.*` keys, one format bump a step |
| **Stays** | The simulation, saves, network messages, and every approved sound |

## Build plan

Two pull requests, five steps. The owner hears each step, as WAVs and in a test build, before the
next, and nothing merges without their yes.

| Step | What | Pull request |
|---|---|---|
| 0 | Research: each bomb's and flak shell's real charge; free (CC0) recordings of blasts, crashes, failing engines and turning propellers, kept outside the repo as references only | #409 |
| 1 | Bombs, their rush, the delay, the final limiter | #409 |
| 2 | Crashes, collisions, your crash over the death screen | #409 |
| 3 | Flak | #409 |
| 4 | Engines: rough, dying, gliding, howling down | #410, first part |
| 5 | Wounds | #410, first part |

It's built on top of the guns and hits (#438, #450), which are merged.

**Left for later:** wind rising with speed and the biplanes' wires, the SOS call, the low-fuel alarm
and the stall buffet (the rest of #410); burning wrecks; menus (#212).

### Step 1 as built

Bombs, their rush, the delay and the final limiter (#409). The owner approved the sounds and their
levels from the recordings (decided 16); how they sit in a fight is still to be flown.

- **The blast** (`core/blast_model.*`): eight tables of charges (1.4, 10.7, 26, 45.5, 110, 240, 530
  and 1,000 kg of TNT), four different blasts of each: a plain one, a duller and heavier, a sharper
  and shorter, a longer and rolling. A bomb plays the table nearest its charge, read a little faster
  or slower and a little louder or softer to its own size.
  - **Its layers,** all of them noise: the crack (from 700 Hz up, gone in tens of milliseconds); the
    whump (one push of pressure at the blast's pitch, its body, the roar round it and rough air over
    it); the tail (a rumble that comes back off the ground in uneven lumps, and earth and stones
    falling back).
  - **By size:** 0.72 s long for 1.4 kg to 5.6 s for 1,000 kg (0.1 s, and 0.55 s x the cube root of
    the kilos); its pitch 160 Hz at 0.9 kg to 45 Hz at 1,000 kg, about 67 Hz for a 500 lb bomb.
    These are the model's own numbers, approved with the sounds (decided 16), not tuning keys.
  - **Tables at 24 kHz:** nothing in a blast is over 12 kHz, and it halves the memory.
- **The loudness spread is wider than the example above.** By the decided rule, the 1,800 kg bomb is
  about 15 dB over the 10 kg, not 11: the 10 kg SC 10 holds only 0.9 kg of explosive, and the
  1,800 kg about a tonne (The bombs' charges), a ratio of about 1,100, not 180.
- **The rush** (`assets/sound/bomb-rush.txt`, `core/blast_listen`): three bands of rough,
  fluttering noise, no pitched wave in it. Its loudness goes with the airspeed to the power 2.5, its
  pitch with the power 0.7, and falls with the bomb's weight to the power 0.2. A bomb's airspeed is
  a real one's from that height, as the game's fall is squeezed with its heights.
  - **It's short,** as the falls are: 0.7 s from 1,000 ft, 1.5 s from 5,000 ft.
  - It's one 10 s sound, each bomb starting at its own place in it. Made live for each bomb, as an
    engine's recipe is, it cost ten times as much.
- **The delay** (`core/blast_listen`): counted in the game's ticks, so a paused or held battle holds
  a blast on its way, and it comes when the battle goes on.
  - **Sound Mode switched:** the blasts on their way still come one by one in their own time. Only
    those that burst after the switch follow the new mode.
  - **A new battle, the title or the hangar** forgets those on their way.
  - **Outflown,** or with its sound faded to nothing before it gets to you, a blast isn't heard.
- **Which are heard:** the loudest 12, by the bomb's size as well as its distance. One more takes
  the place of the one with the least left in it, if it's louder than that.
- **A rush the mixer drops** for want of a voice comes back once there's room, after any engine
  waiting for one, and comes in over half a second again.
- **The air** takes a far blast's crack off: a low-pass at `sound.blast_far_hz` (3,500 Hz, *est.*)
  at `sound.falloff_u`, an octave lower for each doubling of the distance, and your canopy's on top
  in SIMULATION.
- **The final limiter** (`core/mixer`, `FinalLimiter`): both sides under one gain, a ceiling of
  -0.3 dBFS, 1 ms of look-ahead (all the lateness it adds) and a 120 ms release, so it doesn't
  follow a big bomb's 45 Hz. Under the ceiling every sample comes out as it went in, 1 ms later.
  Flying alone it never has to act: the loudest mix measured, six 3,968 lb bombs from 250 ft under
  your held guns in ARCADE, peaks at -2.4 dBFS. With eight planes bombing there at once it takes up
  to 1.5 dB off (1,000 lb bombs) or 4.8 dB (3,968 lb) in ARCADE, and nothing in SIMULATION.
- **Cost:** about 0.9% of a core with 12 blasts, 6 rushes and the limiter all working. Apart, the
  blasts are about 0.5%, the rushes 0.25%, and the limiter 0.03% with nothing to do. 4.3 MB of
  blasts, built in about 80 ms on worker threads, and 1 MB for the rush.
- **Tuning** (format 67): `sound.blasts` and `sound.whistles` (loudness), `sound.blast_far_hz`
  3,500, `sound.blast_voices` 12, `sound.whistle_voices` 6.
- **Start level:** a 500 lb bomb 1,000 ft below you is 0.8 dB under your eight Brownings in ARCADE
  (its loudest 125 ms against their RMS).
- **To listen:** the sound board's BOMBS rows (`design/sound.md`, The sound board), and
  `--sound-sheet`'s `blast-`, `rush-`, `bombs-` and `bomb-near-you` WAVs.

### Step 2 as built

Crashes, collisions in the air, and your own crash over the death screen (#409). The owner approved
the sounds and their levels (decided 17).

- **A crash is a plan of layers** (`core/crash_model.*`): seven, all noise in many small pieces,
  each a few short tables. The thud (the ground), the slam, the tear, the slide, the bits, the fuel,
  and for a collision the crunch, which has no ground in it. The plan says which, when, how loud and
  how fast each is read, and one mixer voice plays it all.
  - **By look,** the crash site's own (`core/wreck_site`, by its tuned split):
    - **Steep:** thud and slam together, the fuel on top of them, bits falling after.
    - **Middle:** a slam, tearing from 0.14 s, the other half landing at about 0.4 s, the fuel at
      about 0.8 s, bits.
    - **Shallow:** the slide, 2.5 s all but level to 1.5 s at 20 degrees, catching and skipping,
      with bits and tears along it and a smaller burst of fire near its end.
  - **By weight** (The planes' weights): a heavier plane's layers are read slower, so they're deeper
    and longer, and play louder.
  - **By stuff,** from the hits' construction table: the fuselage's in the first blow and the slide,
    the wings' mostly in the tears and the bits. So a Hurricane goes in as fabric, and its wings
    tear as metal.
  - **Never the same twice running:** the variants go round, and each crash has its own small
    differences in time, loudness and pitch.
- **The fuel is a soft whoomp:** up over a tenth of a second, all but nothing over 500 Hz.
- **When:** as the crash site appears (`hit_the_ground`), once, for every plane, in a game of your
  own, hosted or joined. A plane lost in the air has no crash site, so no crash.
- **How it's heard:** as a blast there would be: by distance and height, dulled by the air and your
  canopy, late in SIMULATION, among the same 12 voices, the loudest first by how loud each really
  is. A crash counts as at its loudest until its last main layer has had its say, so a long slide
  isn't cut off in the middle.
- **How loud** (`sound.crashes`), 1,000 ft below you against a 500 lb bomb's blast there:

  | | Gladiator, 2.1 t | P-51D, 4.6 t | Mosquito, 9.5 t | He 111, 10 t |
  |---|---|---|---|---|
  | Steep | -9 dB | -4 dB | 0 dB | +1 dB |
  | Middle | -11 dB | -6 dB | -1 dB | -1 dB |
  | Shallow | -14 dB | -10 dB | -4 dB | -4 dB |

- **Your own crash** (`sound.own_crash`) is the loudest thing you hear, 6 to 13 dB over eight
  Brownings of yours whatever you fly and however you go in. It's in the middle and clear, never
  late, and stays so when a game that goes on moves the view to a teammate.
  - **It's never dropped:** a fourth kept voice (`kMaxKept`), beside your engine, your guns and the
    hits on you. It takes one of the 12, so the most voices at once stays as it was.
  - **Over the death screen** it plays to its end, while everything else fades over a second
    (`sound.death_fade_s`) and holds. Leaving the battle area brings the death screen too, and
    the sounds fade the same way there (decided 21).
  - **Leaving early,** by the hangar, the title or a new battle, fades it out in a quarter of a
    second.
  - **A pause** before the death screen holds it at once with everything else, and it goes on from
    there. Once that screen is up nothing holds it: a page opened from the end menu, Options say,
    leaves it ringing.
- **Collisions** (`sound.collisions`, `own_collision`): both planes' crunch, each by its weight and
  stuff, then their tears and bits. One of yours is heard as your crash is. When both planes break,
  the event names only one of them, and the other is the one nearest to where it must have been, if
  there's one near enough to have been in it. With none, it sounds as two of the one named, and
  it's yours only if that one is you.
  - **In a joined game** your own plane flies ahead of the host's news, so it's past the place by
    the time the event shows. It counts by where it has been in the last second or so, and only if
    it's broken, as both planes are.
- **No clicks, no ticks, no note held:** the hits' and the blasts' limits, held by a unit test for
  every plane in every look, and by the sheet for the finished mixes too.
- **Cost:** about 1% of a core at the very busiest, 12 crashes at once with 6 falling bombs and the
  final limiter (0.96 to 1.06% by the run); six crashes among six blasts, the same. 4.2 MB of
  layers, built in about 60 ms on worker threads.
- **Tuning** (format 68): `sound.crashes`, `own_crash`, `collisions`, `own_collision`,
  `slide_long_s`, `slide_short_s` and `death_fade_s`.
- **Against the recordings** (share of the energy by band, dB; ours from 60 to 400 ms in):

  | | 20-60 Hz | 60-120 | 120-250 | 250-500 | 500-1k | 1-2k | 2-4k | 4-8k | over 8k |
  |---|---|---|---|---|---|---|---|---|---|
  | Ours, a P-51D, middle | -19 | -12 | -10 | -6 | -5 | -8 | -12 | -20 | -33 |
  | Recorded "big heavy car crash" | -17 | -9 | -6 | -6 | -7 | -11 | -14 | -16 | -19 |
  | Ours, the fuel alone | -8 | -6 | -4 | -10 | -16 | -22 | -30 | -48 | -58 |
  | Recorded "napalm" | -18 | -3 | -3 | -12 | -23 | -29 | -34 | -49 | -60 |
  | Ours, wood tearing | -34 | -29 | -15 | -7 | -5 | -7 | -8 | -12 | -18 |
  | Recorded "wooden fence" | -42 | -31 | -10 | -10 | -8 | -7 | -6 | -8 | -17 |

  - **Where ours differs:** less over 4 kHz than a car crash close by, so less glass and sheet metal
    in it; and the recorded skids are tyres on a road, squealing on a note, which ours never does.
    No recording of a real aeroplane hitting the ground was found free.
- **To listen:** the sound board's CRASHES rows, and `--sound-sheet`'s `crash-`, `collision-` and
  `crashes-busy` WAVs.

### Step 3 as built

Flak (#409): the heavy shells' bursts, their guns' own fire, and the light guns' fire. Every number
below is a **(start)** value for the owner's ear.

- **A heavy burst** (`core/flak_model.*`): a bang (the shock wave, and the steel case tearing), a
  whump a little behind it, and a short, smooth tail. All of it is noise, on the blasts' parts, with
  no earth and nothing coming back off the ground.
  - **By its charge,** as the bombs are: 0.50 to 0.62 s long, its pitch 161 to 187 Hz, with most of
    the whump below that. The 8.8 cm is the longest, lowest and loudest.
  - **By its calibre:** a thicker case tears a little duller.
  - **Near and far:** the air's low-pass takes the bang first, so a mile off only the thud is left.
  - **Never the same twice running:** five variants of each, and each burst up to 5% higher or lower
    and 1 dB louder or softer.
- **How loud** (`sound.flak_bursts`), against your eight Brownings in ARCADE (a burst's loudest
  125 ms against their RMS):

  | | 30 ft off | 400 ft over you | 800 ft over you | 1,000 ft off | 5,000 ft off |
  |---|---|---|---|---|---|
  | 8.8 cm Flak 18 | +5 dB | +3 dB | 0 dB | -1 dB | -12 dB |
  | 3-inch 20 cwt | +4 dB | +1 dB | -1 dB | -2 dB | -13 dB |
  | 3-inch M3, 75 mm Type 88 | +3 dB | 0 dB | -2 dB | -3 dB | -14 dB |

  - **It's set against your guns, not the bombs.** By its charge an 8.8 cm shell would be about
    10 dB under a 500 lb bomb, and never over your guns. At 1 it's as loud as that bomb, and far
    shorter.
  - **The game's burst reaches 800 ft up but only 37 ft across,** and sound counts height 20 times.
    So one that hurts you from right overhead can be no louder than your guns.
  - **A barrage** of six 8.8 cm guns, 12 bursts in ten seconds, is louder than another plane firing
    150 u behind you 12% of the time, and never by 6 dB.
- **The heavy guns' own fire** (`sound.flak_fire`, `flak_near_u`): a dull thud, nearly nothing over
  700 Hz, by the energy the shell leaves with (The flak shells). **Low and near** is within 900 u:
  about 2,000 ft across, or 2,250 ft straight up. It's at its full level to half of that and fades
  evenly to nothing. The 8.8 cm's is 3 dB under your guns from 300 ft over it, and 12 under from
  1,500 ft. It's never late, as guns aren't.
- **The light guns** (`core/flak_listen.*`, `sound.flak_guns`, `flak_voices`): the nearest 4 firing,
  each one gun at its real rate on the gun model, heard as another plane's guns are. Three of a kind
  as you fly over them at 500 ft are 7 to 11 dB under your own guns.
  - **Two are guns the planes carry:** the .50 Browning and the Vickers .303, whose sounds they
    play. The other six have no spec of their own, so each plays the nearest of the planes' guns.
    All at their own rates:

    | Flak gun | Rate | Plays | Why |
    |---|---|---|---|
    | US .50 cal | 500 | .50 Browning | The same gun |
    | US 37 mm M1 | 90 | BK 3,7 | 217 kJ a shot, the M1's 191 |
    | German MG 34 | 900 | MG 17 | The same round; 12.6 kg against 12.1 |
    | German 2 cm Flak 30 | 120 | Hispano II | 50 kJ, the Flak 30's 49 |
    | UK Vickers .303 | 475 | Vickers .303 | The same gun |
    | UK 2-pdr pom-pom | 96 | Vickers S | A 40 mm too: 221 kJ, the pom-pom's 156 |
    | Japanese 13 mm Type 93 | 450 | Type 3 | The same round |
    | Japanese 20 mm Type 98 | 120 | Ho-3 | 47 kJ, the Type 98's 47; both gas-operated |

  - **Every round is played:** exactly the simulation's in your own game or a host's, and what the
    snapshots bring in a joined one (`design/sound.md`, Flak in flight).
- **All flak is under the Explosions slider,** the light guns' fire too. Their rounds hitting you
  are hits, under Guns.
- **Voices:** bursts and the heavy guns' fire share the blasts' 12, so flak adds only the light
  guns' 4. The busiest fight now asks for 49 of the 48 (`design/sound_guns.md`, The voice limit).
- **When every voice is busy** a blast, crash or burst now counts as what's left of it, not only as
  how far off it is. So one that has all but died away gives way before an engine still heard.
- **Cost:** 12 bursts are 0.5% of a core, and 4 machine guns firing 0.4 to 0.5%. With 12
  bombs, 6 rushes and the final limiter, all at once, 1.4%. 0.8 MB of tables, built in
  about 20 ms.
- **No clicks, no ticks, no note held:** the blasts' limits, held by a unit test for every burst and
  gun, and by the sheet for the finished mixes.
- **Tuning** (format 69): `sound.flak_bursts`, `flak_fire`, `flak_near_u`, `flak_guns` and
  `flak_voices`.
- **Against a recording** (share of the energy by band, dB):

  | | 20-60 Hz | 60-120 | 120-250 | 250-500 | 500-1k | 1-2k | 2-4k | 4-8k | over 8k |
  |---|---|---|---|---|---|---|---|---|---|
  | Ours, the 8.8 cm | -18 | -8 | -6 | -5 | -11 | -10 | -12 | -26 | -25 |
  | Recorded "grenade explodes" | -27 | -13 | -6 | -4 | -8 | -9 | -16 | -28 | -51 |

  - **Where ours differs:** a deeper whump and a harder top close by, as the spec asks. No recording
    of a real flak shell bursting was among the free ones.
- **To listen:** the sound board's FLAK rows, and `--sound-sheet`'s `flak-` WAVs.

### Step 4 as built

Engines running rough, dying by their cause, gliding and howling down (#410). Every number below is
a **(start)** value for the owner's ear.

- **How a hurt engine is made** (`core/engine_fault.*`): on the engine model each firing is played
  or missed by itself, and the crank slows and stops. On a recipe the same faults are short dropouts
  (10 to 35 ms, 14 dB down) and a pitch that wavers by up to 5%. The knock, the grinding, the bangs
  and the stop are the same noise on both, with no note in it.
- **Running rough,** by the engine's own health, in every plane and each engine of a twin:
  - **Misfires** from a third of its health gone: about 1 firing in 130 at first, 1 in 26 at half
    its health, 1 in 8 at a quarter, and 1 in 4 when it's nearly dead (`sound.engine_miss`).
  - **The knock** (`sound.engine_knock`) from two thirds gone: a dry tock from the metal once a
    turn, 9 dB louder by the end.
  - **Coughs** over the last quarter or so of its health: it cuts out for 70 to 190 ms, about once a
    second at worst, and some of them backfire (below).
  - **Limp mode needs nothing of its own.** Only an engine with a third of its health or less burns,
    and nothing mends it in the air, so by its health it stays rough. That matters because a joined
    game isn't told of another plane's limp mode.
- **Dying:**
  - **Shot out** (`sound.shot_out_s`, 1.2 s): a bang, 4 dB over the running engine; it stops firing
    within 0.15 s; the metal grinds as the revs fall, something breaks loose, and it stops dead with
    a clunk.
  - **Burnt out** (`sound.burnt_out_s`, 0.8 s): the knock comes faster and harder, up to five times
    a turn, and it seizes with a clunk.
  - **Out of fuel** (`sound.sputter_s`, 3 s): yours cuts out more and longer over its last three
    seconds of fuel, by the game's own burn at your throttle and any leak, then fades in 0.9 s,
    backfiring all the while (below).
  - **Tank ruptured, and any other plane out of fuel:** it sputters for 3 s from when the power
    goes, catches twice, backfires, and fades.
  - **The F-22's jet:** shot out, three deep thumps and a falling whine in 2.2 s; out of fuel, it
    spools down in 4 s. Hurt, it flutters, with no knock and no backfires.
- **Backfires** (`sound.backfire`; the owner, on hearing the first build: "Should add more
  backfiring when the engine sputters"): what it didn't burn going off in the carburettor or the
  exhaust. Each is a dry report: a crack, a body and a short thump under it, all noise, down 20 dB
  in about 50 ms, its pitch, length and strength its own.
  - **On its last fuel:** about 12 of them in a ruptured tank's 3 s, and 16 through your own last 3
    s of fuel and the fade after. Most come as it cuts out or catches again, the rest at odd times
    between, now and then a quick pair. They're about 10 dB over the running engine, and one or two
    of them 14 dB or more. They thin out as the revs fall, and there are none once it has stopped.
  - **With a badly hurt engine's coughs:** about one in 4 at first and four in 5 near its end,
    likelier the more have passed without. They're 5 dB softer, one at a time.
  - **Never** in the shot-out and burnt-out deaths, nor the jet.
  - **They only add:** they have a chance and a noise of their own, so at 0 every engine is sample
    for sample as it was without them. The one key sets both how many and how hard. The owner heard
    1 and 2 and chose 2 (decided 24); at 1 there are a third fewer on the last fuel, 3 dB softer.
  - **Not the engine model's own afterfire:** that's a flurry of pops, each the size of one firing,
    a few milliseconds apart, and 18 of the 24 families have it (the seven inline ones on their
    recipes too, #419). These are one bang each, the same
    on every engine.
- **How it's known** (`core/engine_listen.*`): from what every plane's state already carries, frame
  by frame. The game writes down why an engine stopped only if the plane isn't already falling, and
  an enemy falls on the tick its engine goes. So the cause is worked out: no health left is shot
  out, or burnt out if the fire took the last of it; health left is the fuel.
  - **In a joined game** a death is heard once, when the news of it comes. News more than half a
    second late, an engine first seen dead, and a second game's clock play none: a twin's engine
    gone so runs down in 0.4 s on the model, nothing firing, or fades on its recipe, so it doesn't
    click. Your own engine's death always plays, however late the news, as it was still running on
    your screen until then.
  - **Your own engine** dies by your own flying, ahead of the host. If the host's word brings it
    back for a few ticks it goes on dying; back for a quarter of a second, it runs.
- **Made whole:** a repair, a landing, a Restart, a new battle and F7 in training leave nothing of
  it, whatever was wrong and however far on, on the model and on a recipe, for a single and a twin.
- **Gliding** (`core/glide_listen.*`, `game/glide_sounds.*`), two new recipes:
  - **The wind** (`glide-wind`, `sound.glide_wind`): a broad rush with slow gusts and no note, 9 dB
    louder at twice the airspeed. It starts about 6 dB under the engine it follows in ARCADE and 13
    in SIMULATION, and sinks as you slow.
  - **The propeller** (`glide-prop`, `sound.glide_prop`, `glide_prop_rpm`): one soft whoosh for each
    blade, no two alike, by your plane's own blades and airspeed: 6.5 a second at 200 mph with three
    blades. Only while an engine is just out of fuel; a seized one stands still.
  - **In SIMULATION** both come through your cockpit, so an open one lets in 3 dB more and brighter.
  - **From the camera** you hear the wind of the plane it follows; a teammate's as it glides at its
    engine's level (#455, design/sound.md, Balance).
- **Falling:**
  - **A good engine** races from its rated revs to 25% over (`sound.howl_over`) as the plane nears
    its dive limit, at full load, and stops at the ground. Its propeller's own beat makes most of
    the howl. The faster it turns the louder the model makes it, up to 3.4 dB over full scale, so
    half of that is taken off, **inside the model** (`EngineInputs::level`), before its samples are
    cut to 16 bits. Turned down after that, by its voice's gain, the howl crackled (the owner, on
    the Bf 110's: "The twin ends up peaking and causing audio crackles"). On the model no sample is
    cut now, on any plane or engine step (a unit test, on the specs kept for the tests).
  - **On its recipe, as every engine is since #419's decided 58,** the howl is another shape. It
    comes up at once as the fall begins, higher as it races, and then sinks by about 3 dB to the
    ground, where the model's rose by 5 to 7. Another plane's, passing right by you, is 3.4 to 4.8
    dB under your own engine; it was up to 3.1 over it. The levels above and the twins' and singles'
    below are the model's. **It's never cut flat either,** in every flight that looked: each engine
    step held at the top of its race for ten minutes, and each one's fall with the game's own noise
    for 32 places in a battle (the closest a Spitfire IX's, 0.18 dB under full scale). A unit test
    and the sheet's guards count it on their own flights (`Mixer::engines_cut`), and the sheet holds
    a howl to being no harsher than the same one made at half the level.
  - **A twin's,** on the model and with the camera, is held further, with two of them right there,
    and for the rest of the fall if it loses one. So every twin's howl is under its own softest
    crash: by 1.4 dB at the closest (the Ki-45), and by 3.3 and 3.4 dB on the P-38F and the
    Beaufighter, whose recipes need none of it. **Singles'** are as loud as the owner approved them:
    on twelve of them the howl's loudest moment is over the softest crash, by 2 dB at most (the
    P-51B).
  - **Another plane's** is held further since the balance (#455, design/sound.md, Balance): up to
    3 dB over your own engine as it passes right by you.
  - **A dead one** leaves the wind, by distance.
  - **Its place:** a falling plane already heard is never put out by a nearer one. The winds of
    others falling take only the places the 8 engines leave.
- **The simulation, the saves, the messages and the tachometer** are as they were. A racing engine
  shows 0 on the tachometer, as a stopped one does.
- **Volumes:** engines and the propeller are under Engines; the wind is under Wind & Cues. At 0 the
  wind never starts.
- **Voices:** the busiest fight asked for 49 of the 48 before this. Gliding adds the wind and the
  propeller and gives back your engine: 50, or 51 while your engine dies. **Every other plane's
  engine dying at that moment is one more:** the ninth nearest takes its place among the 8 at once,
  and it's heard on top until it has rung out (2.1 s shot out, 1.7 s burnt out, 3.9 s out of fuel).
  So two of them dying as you glide make 52, and the very most is 58, with all 16 planes heard
  (`design/sound_guns.md`, Voices in a 16-plane dogfight).
- **Cost:** a whole engine costs what it did (nine on the model 2.9% of a core then; on their
  recipes, as all are now, 6.3%, and 0.6% more in a hard fight). In a hard fight, on the model, two
  of nine nearly dead and two dying, 0.7% more; all nine nearly dead at once 1.7% more, their
  backfires with it. The glide's wind and propeller 0.9%, and another falling plane's wind 0.5%, in
  the place of an engine that costs 0.3 to 0.7%.
- **No clicks, no ticks, no held note:** the hits' limits, held by a unit test for every death and
  the knock, and by the sheet for the finished mixes. A hurt engine's peaks are eased under full
  scale.
- **Tuning** (format 70): `sound.engine_miss`, `engine_knock`, `shot_out_s`, `burnt_out_s`,
  `sputter_s`, `backfire`, `howl_over`, `glide_prop`, `glide_prop_rpm` and `glide_wind`.
- **Against the recordings:**
  - **A small propeller plane sputtering** (Recordings) cuts out for 0.1 to 0.4 s, about 15 dB down,
    and comes straight back, some of them half a second apart. Ours cut for 0.1 to 0.2 s, 15 to 30
    dB down.
  - **An old car sputtering and backfiring** (Recordings) pops 2 to 3 times a second, 0.2 to 0.7 s
    apart and never evenly, 10 to 20 dB over its running, loudest from 250 to 500 Hz and from 1 to 4
    kHz. Ours come about 4 times a second, as the owner chose (2.5 to 3 at 1), just as unevenly, 4
    to 20 dB over, and spread evenly from 40 Hz to 4 kHz, as the thump is ours to add: the
    recordings have little under 120 Hz. Theirs take 50 to 160 ms to fall 10 dB, in the open or an
    echoing street; ours 20 to 35, dry.
  - **A propeller turning on a dead engine:** no free recording was found. A real one on a coarse or
    fixed propeller turns several times faster at 200 mph, some 25 to 35 blades a second *est.*:
    more a flutter than a whoosh. **The owner heard both and chose the slow one** (2026-12-23), so
    `sound.glide_prop_rpm` stays at 130.
- **To listen:** `--sound-sheet`'s `hurt-` WAVs, and G on any engine on the sound board, once for
  each trouble.

### Step 5 as built

Your own wounds, as you hear them (#410). Every number below is a **(start)** value for the owner's
ear.

- **The shock** (`core/wound_listen.*`): the moment a wound lands, whatever caused it, a low-pass at
  500 Hz and 8 dB off everything (`sound.wound_hz`, `wound_loss_db`). It holds a moment, then opens
  evenly by octaves over 4 s, or 5 s from the second wound on (`wound_first_s`, `wound_second_s`).
  On the sheet the first brings the scene down 9.6 dB in ARCADE and 8.8 dB in SIMULATION.
- **The ringing** (`wound-ringing`, `sound.wound_ringing`; 0 is none): one thin note at 5,180 Hz,
  shaded by two a hair above it and one higher still, each coming and going by itself, over a breath
  of hiss. It wavers by about 6 dB, so it's never a steady test tone. It fades to nothing by the
  shock's end. At its loudest it's about 15 dB under the shock's own murmur.
- **What stays:**
  - **In ARCADE** a low-pass on everything: 7,000 Hz after the first wound and 2,500 Hz after the
    second (`wound_dull_hz`, `wound_dull_2_hz`).
  - **In SIMULATION** the four cutoffs of your cockpit (other sounds' and your own engine's, closed
    and open) go down half an octave for each wound (`wound_cockpit`, in octaves). Your hits on
    other planes go with the other sounds (#463). Hits on you aren't heard through the cockpit, so
    wounded they get a cutoff of their own, an octave over your engine's: 2,830 Hz after the first
    wound and 2,000 Hz after the second under a canopy, 6,360 and 4,500 Hz in an open cockpit. The
    shock opens to just there, so nothing jumps as it ends.
- **One place for it:** the mixer (`Mixer::set_hearing`), on the sum of everything that pauses with
  the game, not each planner and not each voice. So a sound that starts in the shock is muffled from
  its first sample, no planner has to know, and it costs one filter however much is playing. Music,
  menu sounds and the ringing are added after it. With clear hearing the stage is skipped
  altogether, so an unhurt mix is sample for sample what it was.
  - **SIMULATION's dullness is the exception.** Each voice there has its own cutoff, by its cockpit,
    so `WoundListen::heard_with` lowers those numbers once, before any planner reads them.
  - **The sound board** has a hearing and a ringing of its own, so trying a wound there never
    touches the game's.
- **When:** from your own plane's count of wounds, on the game's own clock.
  - **A pause or a menu** holds it, and it goes on after.
  - **A repair, a landing, a Restart, a new battle, a respawn, F7, the title and the hangar** clear
    it at once, in the middle of a shock or long after.
  - **The last wound** sends your plane down, and you hear it from the camera: no shock, no ringing
    and nothing dull over the howl and the crash.
  - **A teammate's wounds** change nothing, watching them included.
  - **In a joined game** a wound is heard once, when the news of it comes, between two ticks too.
    News more than half a second late leaves the dullness with no shock, and so does joining or
    taking off wounded.
- **Volumes:** the ringing is under Wind & Cues; everything else keeps its own.
- **Voices:** the ringing has a place of its own outside the 48. It's never dropped, and it never
  puts out an engine or anything else.
- **Cost:** the hearing and the ringing together, about 0.55% of a core while a shock lasts (0.25%
  to 0.73% measured).
- **Cockpit damage** dulls nothing (decided 27). `sound.muffle_from` and `muffle_depth` are the
  sound board's muffle (M) alone.
- **To try it:** the sound board's `wound-ringing` row, G for each scene in turn; `--sound-sheet`'s
  `wound-*`.

## The planes' weights

A crash goes by the real plane's loaded weight, as the game's own `size` is the same for every
single-engined fighter. Only its sound uses it (`core/crash_sound.cpp`); a new plane needs a row,
and a test fails without one. Each is the loaded figure in that plane's own page in
`design/planes/`, to the nearest 10 kg, but for these, which have no page or no figure there:

| Plane | Weight | From |
|---|---|---|
| B-10B | 14,700 lb gross (6,670 kg) | [Martin B-10](https://en.wikipedia.org/wiki/Martin_B-10) |
| B-6A | 13,350 lb gross (6,060 kg) | [Keystone B-6](https://en.wikipedia.org/wiki/Keystone_B-6) |
| Do 23G | 8,750 kg gross | [Dornier Do 23](https://en.wikipedia.org/wiki/Dornier_Do_23) |
| He 111B-2 | 10,000 kg at most | [He 111 B-2](https://airpages.ru/eng/lw/he111b2.shtml) |
| F-22A | 64,840 lb gross (29,410 kg) | [F-22 Raptor](https://en.wikipedia.org/wiki/Lockheed_Martin_F-22_Raptor) |

## The bombs' charges

What each weight the roster drops really holds, as kilograms of TNT (step 0). The `Blast` event
carries only a radius, which tells the weight and not the bomb. So **a weight two nations share
takes the mean of theirs**. A blast's loudness goes with its charge to the power 0.25, so most are
within half a dB of their own. The furthest are the UK's GP bombs, thin on explosive: played by
their own charge the 500 lb would be about 1.1 dB quieter and the 250 lb 0.9 dB. A weight not listed
takes the nearest one's share of explosive.

TNT, amatol and picric acid count as they weigh; RDX with aluminium and wax x 1.3 (*est.*).

| Game | Real bomb | Its explosive | TNT |
|---|---|---|---|
| 20 lb | UK 20 lb F; US M41 | 3 to 3.3 lb of TNT [B, U] | 1.4 kg |
| 22 lb | German SC 10 | 0.9 kg of TNT in 10 kg [G] | 0.9 kg |
| 24.2 lb | German 11 kg incendiary | A burster only | 1.0 kg *est.* |
| 26.5 lb | Swedish 12 kg | Not found | 1.8 kg *est.* |
| 30 lb | US M5 | 4.5 lb of TNT [U] | 2.0 kg |
| 55.1 lb | Japanese 25 kg | Between the 15 kg's 9.56 lb and the 30 kg's [J] | 8.8 kg *est.* |
| 66, 66.1 lb | Japanese Type 99 30 kg | 11.7 kg of TNT and RDX [J] | 13 kg |
| 100 lb | US AN-M30 | 53 lb of amatol, or 57 of TNT [U] | 25 kg |
| 110.2 lb | German SC 50; Japanese Type 94 50 kg | 21 to 25 kg; 20 kg of picric acid [G, J] | 23 kg |
| 122 lb | US 120 lb class | As the Navy's 116 lb: 56% [U] | 29 kg *est.* |
| 132.3 lb | Japanese Type 97 No. 6 | 23 kg; the Model 2, 29 kg [J] | 25 kg |
| 220.5 lb | Japanese Type 94 100 kg | 44.4 kg of picric acid [J] | 45 kg |
| 250 lb | US AN-M57; UK 250 lb GP and MC | 124 to 129 lb; 68 lb, and about half [U, B] | 46 kg |
| 500 lb | US AN-M64; UK 500 lb MC and GP | 265 to 280 lb; 210 lb and 144 lb [U, B] | 110 kg |
| 551 lb | German SC 250; Japanese Type 92, Type 98 No. 25 | 130 kg; 104.5 kg, 96 kg [G, J] | 118 kg |
| 1,000 lb | US AN-M65; UK 1,000 lb MC | 537 to 566 lb; 475 lb [U, B] | 235 kg |
| 1,102 lb | German SC 500 | 220 kg [G] | 220 kg |
| 1,600 lb | US AN-Mk 1, armour-piercing | 215 lb of Explosive D [U] | 97 kg |
| 2,000 lb | US AN-M66 | 1,014 to 1,117 lb [U] | 485 kg |
| 2,205 lb | German SC 1000 | 530 to 620 kg [G] | 590 kg |
| 3,527 lb | German PC 1600, armour-piercing | 230 kg of RDX, aluminium and wax [G] | 300 kg |
| 3,968 lb | German SC 1800 | No weight given; taken as the SC 1000's share | 1,000 kg *est.* |

**The two armour-piercing bombs hold little:** thick steel, meant for ships. So by its real charge
the 1,600 lb sounds smaller than a 500 lb bomb, and the 1,600 kg smaller than the 1,000 kg.

**Sources:**
- **[G]** [TM 9-1985-2, German Explosive Ordnance, 1953](https://archive.org/details/TM919852GermanExplosiveOrdnance1953).
- **[B]** [OP 1665, British Explosive Ordnance](https://archive.org/details/OP1665BritishExplosiveOrdnance).
- **[U]** [TM 9-1904, Ammunition Inspection Guide, 1944](https://archive.org/details/tm-9-1904-ammunition-inspection-guide-1944);
  [OP 1664, US Explosive Ordnance, 1947](https://archive.org/details/us-explosive-ordnance-navord-op-1664-1947).
- **[J]** The Japanese pages of TM 9-1985-4 as [bulletpicker.com](https://www.bulletpicker.com/)
  has them; Wikipedia's [list of Japanese navy bombs](https://en.wikipedia.org/wiki/List_of_Japanese_World_War_II_navy_bombs).

## The flak shells

What step 3's sounds are built from. Rates are the game's (`core/flak.cpp`).

| Gun | Shell | Explosive | Fuze | Rate |
|---|---|---|---|---|
| US 3-inch M3 | 12.8 lb *est.* | 0.86 lb (0.39 kg) of TNT, the M42 [U] | Time | 25 |
| German 8.8 cm Flak 18 | 20.35 lb (9.2 kg) | 1.9 lb (0.86 kg) of amatol, the L/4.5 [1] | Time, or contact | 18 |
| UK 3-inch 20 cwt | 16 lb (7.3 kg) [2] | About 0.5 kg of amatol *est.* | Time [2] | 17 |
| Japanese 75 mm Type 88 | 14.37 lb (6.5 kg) | 0.85 lb (0.385 kg) of TNT, the Type 90 [3] | Time | 18 |
| US 37 mm M1 | 1.34 lb (0.61 kg) | 0.10 lb (45 g) of tetryl, the M54 [U] | Contact, and destroys itself | 90 |
| German 2 cm Flak 30 | 115 to 120 g [4] | 4 to 7 g with tracer, about 20 g without: sources differ | Contact | 120 |
| UK 2-pdr pom-pom | 2 lb (0.91 kg) | 0.16 lb (71 g) [5] | Contact | 96 |
| Japanese 20 mm Type 98 | 4.54 oz (129 g) | RDX, no weight given [3]; about 5 g *est.* | Contact | 120 |
| .50 cal, MG 34, Vickers .303, 13 mm Type 93 | Bullets | None | None | 500, 900, 475, 450 |

- **How fast the heavy ones leave their guns** (step 3, for the guns' own thud): the 3-inch M3's M42
  at 853 m/s (2,800 ft/s) [6]; the 8.8 cm's at 820 m/s [7]; the 3-inch 20 cwt's 16 lb at 610 m/s
  (2,000 ft/s) [2]; the Type 88's at 720 m/s [8]. That's 504, 739, 324 and 402 g of TNT's worth.
- **Heavy shells are small beside bombs:** 0.39 to 0.86 kg, about an SC 10's charge. A flak burst is
  a hard bang with a short whump, 0.5 to 0.6 s long by the bombs' rule.
- **Sources:** [U] and TM 9-1985 as above; [1] [the 8.8 cm shells' figures](https://ww2data.blogspot.com/2017/06/german-projectiles-88mm-projectiles.html);
  [2] [QF 3-inch 20 cwt](https://en.wikipedia.org/wiki/QF_3-inch_20_cwt);
  [3] TM 9-1985-5, Japanese Explosive Ordnance, 1953 (archive.org);
  [4] [2 cm KwK 30](https://en.wikipedia.org/wiki/2_cm_KwK_30), the Flak 30's own ammunition;
  [5] [the 2-pounder Mark VIII](http://www.navweaps.com/Weapons/WNBR_2pounder_m8.php);
  [6] 2,800 ft/s for the M42 in an Army ballistics report on the 76 mm and 3-inch guns
  ([ADA955369](https://apps.dtic.mil/sti/pdfs/ADA955369.pdf)); the 3-inch M3's own firing table
  wasn't seen;
  [7] [8.8 cm Flak](https://en.wikipedia.org/wiki/8.8_cm_Flak_18/36/37/41);
  [8] [Type 88](https://en.wikipedia.org/wiki/Type_88_75_mm_AA_gun).
- **The light guns' speeds** (Step 3 as built, what each plays) are from [5] and the pages of the
  [2 cm Flak 30](https://en.wikipedia.org/wiki/2_cm_Flak_30/38/Flakvierling),
  the [37 mm M1](https://en.wikipedia.org/wiki/37_mm_gun_M1),
  the [MG 34](https://en.wikipedia.org/wiki/MG_34) and
  the [Type 98](https://en.wikipedia.org/wiki/Type_98_20_mm_AA_machine_cannon).

## Recordings

28 free recordings (all CC0), to measure against only: never in the repo, never sampled. They're in
`WingsOfFreedom-references/sound/blasts/`, outside the repo, with where each came from in its
`SOURCES.txt`; two more, of cars backfiring (CC0 too), are in `backfires/` beside it. Most are film
sound effects of their time, their level squeezed, with little under 60 Hz, and their sizes and
distances known only by name.

**Not found free:** a propeller turning on a dead engine, a bomb falling past the microphone, and a
blast of known charge at a known distance. Step 4 made the first by its figures.

How the 500 lb blast compares (each a sound's share of its energy by band, dB):

| | 20-60 Hz | 60-120 | 120-250 | 250-500 | 500-1k | 1-2k | 2-4k | 4-8k |
|---|---|---|---|---|---|---|---|---|
| Ours, 60 to 400 ms in | -14 | -6 | -4 | -8 | -12 | -13 | -18 | -28 |
| Recorded "heavy sharp" | -21 | -6 | -5 | -6 | -10 | -12 | -16 | -29 |
| Recorded "heavy, 2 takes" | -17 | -8 | -4 | -6 | -10 | -15 | -22 | -37 |

- **Length:** ours falls 20 dB in 0.7 to 1.2 s by variant, the 1,000 kg in 1.5 to 3; the recordings
  in 0.8 to 4.6 s, the longer ones with an echoing place round them.
- **No note is held:** through the tail no line stands more than 4.5 dB over those round it in any
  of ours; 2.5 to 4.9 in the recordings.
- **What's ours alone:** more under 60 Hz than the recordings have, and a brighter first 60 ms on
  the sharp variant.
- **Near against far:** from 5,000 ft the game's air takes ours down about 10 dB more from 1 to
  2 kHz than from 1,000 ft, and 20 dB more from 2 to 4 kHz. The recording called "small, muffled"
  starts with that same shape; the one called "medium distant" hardly differs from the near ones.
- **The first try was too dull,** 4 to 13 dB darker than any recorded from 1 to 4 kHz past its first
  instant. The rough air over the whump and the tail is there for that.

## Acceptance

- **By ear, the owner:** each sound on the WAVs, on the sound board and in a fight.
- **Tests:**
  - golden hashes for each new model, the same on MSVC, clang and GCC;
  - every bomb in the roster and all 55 planes' crashes give a sound;
  - the delay, the distance levels and which voices are heard;
  - each `EngineStop` and `Fall` gives its own engine ending;
  - the shock's length, the dullness after each wound, and that landing clears it;
  - no sound clicks or ticks, and the final mix never passes full scale;
  - every sound approved so far renders exactly as before.
- **Cost:** bombs, crashes and flak at their busiest under 1.5% of a core, measured on the sheet (1.4%
  as built, decided 20; the estimate was 1%).

## Decided (owner, 2026-12-23)

| # | Question | Answer |
|---|---|---|
| 1 | Pilot hit | **A shock, then dull:** heavily muffled at the hit, clearing over a few seconds, each wound leaving your hearing a bit duller for the flight |
| 2 | Engine dying | **By its cause** |
| 3 | Falling planes | **Howl down** if the engine still works; only wind if it's dead |
| 4 | Far explosions late | **By Sound Mode:** the real delay in SIMULATION, at once in ARCADE |
| 5 | Your own bombs from high up | **By distance only** |
| 6 | Whistle | **Every bomb,** yours too |
| 7 | What whistle | **A real rush of air,** not the film whistle |
| 8 | Crashes | **By how it hits,** with size and material |
| 9 | Your crash | **Rings out** over the death screen while engines and guns fade |
| 10 | Made along with them | **Flak bursts, engines running rough, the propeller in the wind.** Not burning wrecks |
| 11 | Ears ringing | **Faint ringing** |
| 12 | Gliding | **By why it stopped:** the whoosh when out of fuel, only wind when it has seized |
| 13 | The shock's length, and the fatal wound | **About 4 seconds;** the fatal one is **heard clear, from outside** |
| 14 | Collisions in the air | **Yes** |
| 15 | Release | **v0.1.2** waits for these |
| 16 | The bombs, as recorded for step 1 | **Approved** ("I like the way they sound now"): the blasts, the rush and their levels stay as built. So do the points raised with them, which the owner left as recommended: the wide spread by real charge, the two armour-piercing bombs sounding small, and in SIMULATION the rush stopping as the bomb bursts, before its late blast |
| 17 | The crashes, as recorded for step 2 | **Approved** ("yes, I like the sounds"): the steep, middle and shallow crashes, the collisions, your own crash and their levels stay as built |
| 18 | The flak, as recorded for step 3 | **Approved** ("Yes to all"): the bursts, the heavy guns' thud, the light guns and their levels stay as built |
| 19 | A flak gun that held its fire saves up its shots and then fires them all at once (also in v0.1.1) | **Fix it in v0.1.2** ("Yes to all"), in a pull request of its own |
| 20 | Bombs, crashes and flak at their busiest cost 1.4% of a core, not the 1% estimated | **Accepted** ("Yes to all") |
| 21 | Leaving the battle area: the sounds stop at once | **Fade over a second,** as after a crash ("Yes to all") |
| 22 | A collision that breaks both planes names only one of them | **Take the nearest plane as the other,** as built ("Yes to all") |
| 23 | Hurt and dying engines, as recorded for step 4 | **Approved** ("They're good"): running rough, shot out, burnt out, the howls, the F-22 and their levels stay as built. The howls were made again after this, their crackle fixed ("The twin ends up peaking and causing audio crackles"), and approved again ("Everything is good now") |
| 24 | A sputtering engine | **More backfiring** ("Should add more backfiring when the engine sputters"), and of the two strengths made, **the heavier** ("I prefer B") |
| 25 | The propeller on a dead engine | **The slow whoosh** ("Slow prop when gliding"), not a real one's faster flutter |
| 26 | The wounds, as recorded for step 5 | **Approved** ("Yes the pilot wounding sound amazing"): the shock, the ringing, the dullness that stays, hits on you in SIMULATION included, and the fatal wound stay as built |
| 27 | Whether damage to the plane dulls your hearing too | **No:** "only the pilot getting hit should dull hearing" |
