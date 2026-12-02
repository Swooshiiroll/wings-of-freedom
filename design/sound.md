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
  - **A plane with no recipe yet** plays `engine-default.txt`, and the game logs it once.
  - **Your engine follows the throttle:** pitch and roar follow RPM.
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

## Interactions

- **Tool modes stay silent.** `--shot`, `--sprite-sheet`, `--model-views`, `--layout-preview` and
  `--sound-sheet` never open an audio device, so an agent's renders never play on the owner's
  machine.
- **The sound board** is the only thing that plays sound outside a game. The agents never run it;
  they check its look with `--sound-board --shot`.
- **The audio thread:** SDL calls the mixer from its own thread.
  - **In the callback:** nothing that allocates memory or takes a lock.
  - **Handing over voices and notes:** through a lock-free queue or SDL's stream API.
  - **Only pure core code** runs on that thread (`src/game/CLAUDE.md`).
- **Menus and settings** are the main session's.
  - **Its parts:** the Options > Sound page, and the hooks that make a menu move play a sound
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

**Options > Sound:** master, effects and music sliders and a mute, saved in `settings.txt`. The
page and its settings are the main session's, like the other menus.

## The sound board

- **`--sound-board`:** a developer screen of its own (not a menu page) that lists every file in
  `assets/sound/` and `assets/music/` and plays each on a key. It shows the waveform, and picks
  up a recipe or score as soon as it changes.
- **`--sound-sheet DIR`:** renders every sound and tune, each as a WAV, a waveform and spectrum
  PNG, and its numbers. The agents use it to check their work, and the owner to listen anywhere.

## Architecture (for the v0.3 build)

| Part | Where | What |
|---|---|---|
| Synth | `core/synth.*` | Voices, envelopes, noise and filters, integer-only; renders a recipe to 48 kHz 16-bit samples. Pure and deterministic, pinned by a golden hash. (`wof-sound`) |
| Recipes | `core/sound_recipe.*` | The recipe text format, with errors by line number. Pure: the front end reads the files. (`wof-sound`) |
| Audio engine | `game/audio.*` | SDL3 audio streams and the mixer; position, Doppler, muffling and the volumes; reading and live-reloading recipes. It gives music a bus to play into. (`wof-sound`) |
| Sound board | `game/sound_board.*` | `--sound-board` and `--sound-sheet` (`wof-sound`) |
| Music | `core/music.*` | The score format, the sequencer that turns a score into note events, and the intensity level as a pure function of the game's state. (`wof-music`) |
| Music player | `game/music_player.*` | Reads and live-reloads the scores, plays them on the music bus, and changes level on the beat (`wof-music`) |

## Phases (v0.3)

| Issue | What | Agent |
|---|---|---|
| #210 S1 | The audio engine: synth, recipe format, sound board and `--sound-sheet`, position, Doppler and muffling. The Options > Sound page (main session). | `wof-sound` |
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
