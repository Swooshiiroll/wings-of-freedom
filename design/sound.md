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
- **Engines:** every plane has its own recipe (cylinders, exhaust note, pitch range), so a P-26
  and a Bf 109 sound different.
  - **Finding a plane's recipe:** it's found by the plane's id, `assets/sound/engine-<id>.txt`.
    **To be replaced in S2** (owner, 2026-12-19, #407): one recipe per real engine family
    (about 16), so planes that share an engine sound alike and an engine fit that changes the
    engine changes the sound. The families, which planes and fits use each, and the research
    behind them are in `design/sound_engines.md`. How the game finds a family's recipe (file
    names, the fit lookup) is S2's to settle.
  - **A plane with no recipe yet** plays `engine-default.txt`, and the game logs it once.
  - **Your engine follows the throttle:** pitch and roar follow RPM.
  - **A recipe is written at full throttle** (owner, 2026-12-19): it sounds as written at
    3000 rpm (the rev counter's top, `kRecipeRpm` in `core/sound_space.hpp`), and the game plays
    it lower as the rpm falls, in step with it: at idle (500 rpm) at a sixth of its pitch.
  - **Damage:** it coughs when damaged and goes silent when it stops.
- **Explosions and bombs, flak bursts, and hits** on planes.
- **Cockpit and menus:** which warnings and lamps get sounds is an open question, since period
  cockpits had few.
- **Wind,** rising with speed.

## How sounds are heard

- **Position and distance:** a sound pans left or right by where it is on screen. It gets quieter
  with distance and with the difference in height.
- **Doppler:** planes rise and fall in pitch as they pass you.
- **Damage muffles sound:** heavy cockpit damage or a wounded pilot dulls what you hear.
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
  - **The sound keys (#210, format 54):**

    | Key | Start | What |
    |---|---|---|
    | `sound.falloff_u` | 400 | A sound this far away (u) is half as loud, falling as 1 / distance |
    | `sound.range_u` | 6000 | Nothing is heard from this far; it fades out over the last quarter |
    | `sound.height_factor` | 20 | Each u of height apart counts as this many u across (a u of height is 50 ft, one across 2.3 ft) |
    | `sound.doppler` | 0.5 | Doppler's strength: 1 as real air, 0 none |
    | `sound.speed_u_s` | 488 | The speed of sound (761 mph at `scale.u_per_mph` 0.641) |
    | `sound.muffle_from` | 0.3 | Muffling starts at this share of cockpit damage or pilot wounds (the worse) |
    | `sound.muffle_depth` | 5 | At the worst, the low-pass is this many octaves below 20 kHz (625 Hz) |
    | `sound.pan_edge` | 0.8 | A sound at the screen's edge pans this share of the way to that side |
    | `sound.voice_cap` | 32 | Effects playing at once; past it the quietest effect goes first |
    | `sound.music_voices` | 8 | The music's own voices, on top of `voice_cap`: effects never take them, and music past them drops its own quietest (owner, 2026-12-19) |

    The voice caps are read when the audio device opens: a change to them is heard after a
    restart. The others apply at once.

## Interactions

- **Tool modes stay silent.** `--shot`, the sheets (`--sprite-sheet`, `--bomb-sheet`,
  `--crash-sheet`, `--sound-sheet`), the previews (`--model-views`, `--layout-preview`) and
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

## The sound board

- **`--sound-board`:** a developer screen of its own (not a menu page) that lists every file in
  `assets/sound/` and `assets/music/` and plays each on a key. It shows the waveform, and picks
  up a recipe or score as soon as it changes.
  - **Opening it:** `--sound-board` starts the game on it, and Esc quits. In a test build,
    Options > Audio's SOUND BOARD opens it over whatever shows, and Esc goes back to the Audio
    page as it was. A network game carries on under it.
  - **The list:** the sounds (a custom one marked `*`, one with mistakes in red), then the
    tunes. Until M1 the music list says there are none yet.
  - **The picked sound:** its waveform (a one-shot's whole, a loop's preview), or a bad recipe's
    mistakes by line in its place, silent until it's fixed.
  - **Keys** (the menus' own: the arrows or W/A/S/D, Enter or Space, Esc; a pad's d-pad, A and B):

    | Key | Pad | What |
    |---|---|---|
    | Up / Down | d-pad | Pick a sound (what plays stops) |
    | Enter | A | Play it; a loop plays until Enter again |
    | F | X | Fly it past: from the left to the right over 6 s, 750 u each way, 40 u from you at its closest, at 250 u/s, with its pan, distance falloff and Doppler (`core/sound_space`, `fly_by_heard`) |
    | M | Y | Muffle what plays (the low-pass at its worst, 625 Hz by default), gliding on and off (How the engine runs, What glides) |
    | Left / Right | d-pad | A loop's throttle, in tens of percent: its pitch from the engine's rpm (`engine_rpm`); a recipe sounds as written at full throttle, 3000 rpm, and at a sixth of its pitch at idle |
    | Esc | B | Back |

  - **Volumes:** it follows Master, Effects and Music and Quiet in Background, and plays even with
    Mute on ("MUTED IN GAME" shows). Its sounds don't pause with the game's effects.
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
    predicted firing frequency, to set against the pulse the recording shows.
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
| `voice WAVE` | Starts a voice: `square`, `triangle`, `saw`, `sine` or `noise`. The lines after it, up to the next voice, set it. Up to 8 voices. |
| `pitch HZ` | 1 to 20000 Hz; every voice but noise needs one. For noise it's how often it changes (up to 48000); without it, every sample (a plain hiss). |
| `pitch A -> B over S` | A slide from A to B, in a straight line in Hz, over S seconds, then held. Without `over` it takes until the sound's end. `440->220` needs no spaces. |
| `duty SHARE` | Square only: the share of each cycle it's high, 0.01 to 0.99 (0.5). The synth centres it, so it has no offset at any duty (owner, 2026-12-19): it still swings full scale twice from low to high, so off 0.5 its short part reaches past full scale at gain 1 (1.5 times at 0.25), and is held there. |
| `envelope attack S decay S sustain LEVEL release S` | Rises to full over the attack, falls to the sustain level (0 to 1) over the decay, holds, and falls silent over the release once let go. Any of the four, in any order; the defaults are 0, 0, 1 and 0. |
| `filter lowpass HZ`, `filter highpass HZ` | 10 to 20000 Hz, 12 dB an octave: a low-pass cuts what's above it, a high-pass what's below. `filter lowpass A -> B over S` sweeps like a slide. One of each a voice. |
| `gain SHARE` | The voice's loudness, 0 to 1 (1). |
| `start S` | Seconds after the sound's start that the voice begins (0). |

- **How a voice is made:** its wave, then the low-pass, the high-pass, the envelope and the gain.
  The voices are added together. Past full scale a sample is held at full scale, never wrapped.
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
- **Mistakes:** every one is listed with its line, and the good lines are still read. They include
  a wrong word, a number out of range, a setting given twice, a voice with no pitch, a voice that
  starts at or after the sound's end, and a one-shot's voice whose release (2 ms at least) doesn't
  fit between its start and the sound's end. A sound with mistakes stays silent.
- **Integer maths:** numbers are read in millionths with integer maths, so every compiler reads a
  recipe the same way. Times become 48 kHz samples, pitches milli-Hz, and shares 1/65536ths.

## Architecture (for the v0.3 build)

| Part | Where | What |
|---|---|---|
| Synth | `core/synth.*` | Voices, envelopes, noise and filters, integer-only; renders a recipe to 48 kHz 16-bit samples, and plays a loop block by block with a live pitch and gain (the continuous voice). Pure and deterministic, pinned by a golden hash. (`wof-sound`) |
| Recipes | `core/sound_recipe.*` | The recipe text format, with errors by line number. Pure: the front end reads the files. (`wof-sound`) |
| Sound space | `core/sound_space.*` | Pan, loudness by distance and height, Doppler and muffling, as pure maths; `SoundParams`. (`wof-sound`) |
| Mixer | `core/mixer.*` | The voice pools, the effects and music buses, the volumes (squared, `volume_gain`), the mute, the background fade and pausing the effects; the commands that drive it from the main thread (`MixerCommand`) and which may be thinned (`thin_commands`). Pure; `mix()` allocates nothing and takes no lock, as SDL's audio thread calls it. (`wof-sound`) |
| Audio ring | `core/spsc_ring.hpp` | A fixed-size lock-free queue for one writer and one reader, the main thread's way to the audio thread and back. (`wof-sound`) |
| Sound sheet | `core/sound_sheet.*` | `--sound-sheet`'s and `--ref-sheet`'s pure parts: a sound's WAV bytes, reading a WAV back (`read_wav`), its numbers, its pulse and its picture. (`wof-sound`) |
| Audio engine | `game/audio.*` | The recipes (`SoundLibrary`: read beside the game, `custom/sound/` first, re-read when they change) and SDL3's audio stream (`Audio`); feeding the mixer from the world's events and the planes (S2). (`wof-sound`) |
| Asset files | `game/asset_path.*` | A file beside the game, `custom/` before `assets/`, and a folder's list. (`wof-sound`) |
| Sound board | `game/sound_board.*` | The `--sound-board` screen, and `--ref-sheet`'s file reading and writing (`save_ref_sheet`); `--sound-sheet`'s file writing is in `main.cpp`. (`wof-sound`) |
| Music | `core/music.*` | The score format, the sequencer that turns a score into note events, and the intensity level as a pure function of the game's state. (`wof-music`) |
| Music player | `game/music_player.*` | Reads and live-reloads the scores, plays them on the music bus, and changes level on the beat (`wof-music`) |

### How the engine runs (#210)

- **Two threads:** the main thread reads the recipes and sends commands; SDL's audio thread
  calls `Audio`'s callback, which runs the commands and mixes.
- **The command ring:** play, start, change, stop, stop all, the volumes, the mute, the
  background, pausing and a new bank go from the main thread to the audio thread through a
  lock-free ring (`core/spsc_ring.hpp`, 2048 commands) of plain values (`MixerCommand`,
  `core/mixer.hpp`). If it's full, commands wait on the main thread, in order, and go next frame.
- **When the audio thread isn't keeping up** (8192 commands waiting, then each time what's left
  has doubled; `thin_commands`), only the stale ones go, logged once, and the rest keep their
  order:
  - every play: a one-shot that late would sound at the wrong moment anyway;
  - a voice's change followed by a later change or the stop of the same voice;
  - the volumes, the mute, the background or the pause followed by a later one of its kind.

  A start, a stop, stop all and a new bank are never dropped: a lost stop would leave a loop
  playing for good, and a lost bank would never be freed.
- **What glides, so nothing clicks** (`core/mixer.hpp`):
  - a voice's gain and pan: 256 samples (5.3 ms);
  - the muffle's cutoff: 256 samples, evenly in octaves. Coming on, it sweeps down from open
    hearing as the muffled sound fades in over the plain one. Going off, it sweeps up to open,
    then the plain sound fades back in over another 256 (even open, the filter lags it a
    little), and only then is the filter dropped;
  - a loop's pitch: 480 samples (10 ms);
  - a one-shot's pitch changes at once: it's resampled, so its wave goes on unbroken, only faster
    or slower;
  - a stop: a one-shot fades out over 256 samples, a loop over its recipe's releases;
  - the volumes, the mute and pausing the effects: 256 samples; the background: 0.1 s.
- **Banks:** the main thread renders every recipe into a bank, which never changes once made, and
  hands it over through the ring. The bank it replaces stays with the audio thread until no voice
  plays from it (`Mixer::uses`), then comes back on a second ring, and the main thread frees it.
  So the audio thread never allocates, frees or locks, and a recipe changed mid-sound never cuts
  the sound off. At most 8 banks are out at once; past that, a change waits.
- **Voices the game controls** (an engine, the board's sound) have a handle from `Audio::start`,
  changed with `set` and given back with `stop`; one-shots played with `play` need none.
- **The music's own voices** (`sound.music_voices`, on top of `sound.voice_cap`): effects never
  take them. With every voice of a bus busy, that bus's quietest goes first.
- **Pausing the effects** (`Audio::pause_effects`): the effects that pause fade out over 256
  samples and hold their place, started ones too, and resume from it, fading back in. The music,
  and the effects that don't pause (the sound board's), play on. A held voice that's stopped is
  gone at once. Which music plays while paused is still open (Edge cases).
- **No device:** the game runs silent and logs it once.

## Phases (v0.3)

| Issue | What | Agent |
|---|---|---|
| #210 S1 | The audio engine: synth, recipe format, sound board and `--sound-sheet`, position, Doppler and muffling. The Options > Audio page (main session). | `wof-sound` |
| #211 S2 | Weapons, every plane's engine, explosions, flak and hits | `wof-sound` |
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
  golden hash, as the ground has, tested on Windows and Linux).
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
