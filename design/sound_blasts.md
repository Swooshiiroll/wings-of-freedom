# Sound S2.3 and S2.4a: bombs, crashes, flak, dying engines and wounds (#409, #410)

> **Status: confirmed by the owner (2026-12-23), not built yet.** The owner asked for "an engine
> dying sound, crashing, bomb explosions, as well as sounds muffling when the pilot is hit", and
> answered four rounds of questions (Decided, at the end). It ships in **v0.1.2**.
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
  and the pitch is squeezed into what can be heard (about 45 to 160 Hz **(start)**).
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
- **Two kinds of engine sound:** 11 of the 24 engine families play on the engine model, which can
  drop single firings. The other 13 (the Allisons, Kestrel, Sabre, Hercules, Wasps, Jumos and so on,
  and the jet) still play from their recipes (#419). Those get a simpler version: short dropouts, a
  wavering pitch and the same bangs, grinding and stop over them. They get the full one as #419
  moves each to the model.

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
- **Cockpit damage** dulls sound too, as already planned; the duller of the two counts.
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

It's built on top of the hits (#450). The guns and hits still merge as soon as the owner approves
them.

**Left for later:** wind rising with speed and the biplanes' wires, the SOS call, the low-fuel alarm
and the stall buffet (the rest of #410); burning wrecks; menus (#212).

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
- **Cost:** under 1% of a core more in a heavy fight *est.*, measured on the sheet.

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
