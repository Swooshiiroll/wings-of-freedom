# Wings of Freedom: working in this repo

A pixel-art isometric air-combat game: fly strike missions behind enemy lines, solo or in co-op. Built with C++20, SDL3 3.4.18 and CMake (tests: doctest). Two people work on it: the owner, who decides and tests, and
Claude, who implements.

- Repo: https://github.com/Swooshiiroll/wings-of-freedom
- Board: https://github.com/users/Swooshiiroll/projects/5
- Workflow page: https://claude.ai/artifact/TvBohXytmXAzz5gBharuo3

## Models

- **Planning** (plan mode: design rounds, bug triage, the plan itself): the latest Opus, xhigh effort.
- **Carrying out an approved plan:** Sonnet 5.5, high effort.
- **Specialist subagents** (below): the latest Opus, xhigh effort, set in each agent's file (owner's
  choice, #177). `opusplan` isn't a valid subagent model, and agents only carry out approved
  specs, so they don't switch.

The `opus` alias always means the newest Opus (the owner's choice): never pin a version, in an agent's
file or in `ANTHROPIC_DEFAULT_OPUS_MODEL`.

This is automatic: the owner's Claude Code user settings use `opusplan`, which switches from Opus to
Sonnet when a plan is approved, with the effort set per model. So plan in plan mode. If a session
is on the wrong model for the phase, say so; the owner switches with `/model`.

## Designing a feature first

For a **new feature or a rework** of an existing one (not bug fixes or small tweaks), design it
with the owner before writing any code.

1. **Ask questions, lots of them, in rounds.** Each round builds on the answers to the last. Keep
   going until nothing important is unclear.
   - Use multiple choice (AskUserQuestion) where there are clear options.
   - Ask open questions for creative matters: look, feel, names.
   - Never fill a gap with an assumption.

   Cover:
   - **Purpose:** what it's for, and the experience it should create.
   - **Rules and numbers:** limits, timings, defaults, how it scales.
   - **Interactions:** with the existing features, saved data and formats (a migration?), settings.
   - **UI and controls:** where it lives, feedback, what the user sees.
   - **Edge cases:** old data, empty and huge inputs, failure and offline cases.
   - **Scope:** what's out, and whether it ships in phases.
   - **Acceptance:** how we'll know it's right, and what the tests must check.
2. **Write the answers down.**
   - **Big features** (a new system, many files, a data-format change) go in `design/<feature>.md`,
     with an Open questions section.
   - **Small ones** get a spec in their issue.
   - Link the doc from the issue.
3. **Get the owner's confirmation** of the spec before creating the branch. Questions that come up
   while building go back to the owner too.
4. **Map the pull request to the spec.** Its description says which points it covers and any it
   leaves for later.

## Every change goes through a pull request

`main` is protected: it only takes pull requests whose CI checks pass. Never push to `main`.


1. **Start from an issue.** Find or create it (`gh issue list`, `gh issue create`).
   - Give it the templates' labels, and a milestone if it belongs to one.
   - Add it to the board with `--project "Wings of Freedom"`.
   - Columns: Backlog → Next → In progress → In review → Done. Move the issue as work moves
     (`gh project item-edit`, or drag it on the board).
2. **Branch:** `feat/<issue>-slug`, `fix/…`, `perf/…`, `design/…`, `docs/…` or `chore/…`.
3. **Work in small commits.**
   - **Unit tests:** every behaviour change adds or updates unit tests.
   - **Before pushing:** run `tools/dev.sh check` and `tools/dev.sh test`.
4. **Open the pull request:** `gh pr create`, using the template.
   - Put `Closes #<issue>` in it.
   - Add a line to `CHANGELOG.md` under Unreleased (the release notes).
   - For a change to the game, add a short note for players to `CHANGES.md` under Unreleased, on
     one line starting `- ` (more than one sentence is fine). It's the change log the launcher
     shows.
5. **Wait for CI:** `gh pr checks --watch`. Then give the owner the test-build link: the run's
   Artifacts, `wings-of-freedom-<branch>-<sha>`.
6. **Merge only when the owner says so:** `gh pr merge --squash --delete-branch`.

**Releasing:**
1. Move the Unreleased notes of `CHANGELOG.md` and `CHANGES.md` under a new `## [x.y.z] - date`
   heading in each.
2. Run `tools/dev.sh version x.y.z`.
3. Merge that pull request, then tag: `git tag vx.y.z && git push origin vx.y.z`.
4. The release workflow checks, tests, builds and publishes it, with that changelog section as the
   notes. Game releases carry only the game, and are never GitHub's "Latest".

**Three release types** (owner, #386; design/launcher.md, The version list): STABLE `vX.Y.Z`
(above), FIX `vX.Y.Z-N` (below) and TEST `vX.Y.Z-pre.N` (test builds of feature work). Fixes go to
FIX, feature development goes to TEST: a bug in a released stable, or a small change to its UI or
functionality, is a FIX; a bug only in unreleased work is fixed in the next TEST build.

**Releasing a fix** (`vX.Y.Z-N`, a full release, never tested first: another go is the next N):
1. **The first fix of a stable** starts its branch from the stable's tag:
   `git push origin "vX.Y.Z^{commit}:refs/heads/release/X.Y.Z"`. Ask the owner to protect it like
   main (pull requests and CI only). v0.1.0's tree knows nothing of fixes (v0.1.1 and later
   already do, so their release branches need none of this), so a first pull request
   into `release/0.1.0` brings #386's game parts: `core/version` (reading a fix's tag),
   `core/slots` and `game/slots_view` (a stable and its fixes share saves), `net/session` and
   `core/mp_screens` (`server_other_version`) where the stable has multiplayer (they play together), `release.yml` and
   `tools/release-notes.sh`. The launcher's parts stay on main: it's released from there.
2. **Each fix:** a `fix/<issue>-slug` branch from `release/X.Y.Z`, and a pull request into it with
   its notes under a new `## [X.Y.Z-N] - date` heading in `CHANGELOG.md` and `CHANGES.md`.
   `VERSION` stays `X.Y.Z`. Merge on the owner's word, then tag the release branch:
   `git tag vX.Y.Z-N && git push origin vX.Y.Z-N`. The workflow refuses a fix that doesn't come
   after `vX.Y.Z` or isn't on `release/X.Y.Z`, and publishes it as a full release with its own
   sections as the notes.
3. **Into main too:** the same fix in a pull request to main, its notes under the same
   `## [X.Y.Z-N]` heading (not Unreleased), so later versions keep it.

A stable and its fixes join each other's multiplayer games, so a fix that changes a message, or
anything both ends must share (plane or fit lists, ids in `GameStart`), bumps `kNetProtocol`
(`core/net_msg.hpp`): then the protocol check keeps them apart.

**Releasing the launcher** (its own releases, design/launcher.md; stable only, from main only):
1. A pull request that changes the launcher adds a line under Unreleased in
   `LAUNCHER_CHANGELOG.md` and bumps `LAUNCHER_VERSION`, so installed launchers see a newer one.
2. To release: move those notes under `## [x.y.z] - date` (x.y.z = `LAUNCHER_VERSION`) and merge.
3. Tag main: `git tag launcher-vx.y.z && git push origin launcher-vx.y.z`.
4. `launcher-release.yml` refuses a tag off main or unlike `LAUNCHER_VERSION`. Otherwise it checks,
   tests, builds the signed setup and the Linux tar.gz, and publishes them as GitHub's Latest
   release, which installed launchers update from.
5. A launcher change never takes a game test-build tag (`vX.Y.Z-pre.N`). Try it from its pull
   request's CI artifact instead.

## Commands (`tools/dev.sh`, or `tools/dev.ps1` from PowerShell)

| Command | What it does |
|---|---|
| `setup` | First run on a fresh checkout (CI runs it too) |
| `check` | Format, version consistency, warnings-as-errors build (CI check `check`) |
| `test` | Unit tests (CI runs them inside `check`, see below) |
| `build [game\|launcher]` | Builds into `build/` (CI check `build`; uploaded as the test build). Plain `build` makes both; each release workflow builds its own part |
| `version x.y.z` | Sets the version everywhere (`VERSION` is the source) |

Logs go to `out/`.

## Rules

- **Never push to `main`; merge only on the owner's go-ahead.**
- **Design before code** for features and reworks (above).
- **Backups:** before editing a critical file outside this repo, copy it to
  `D:\<Device>\<DriveLetter>\<path>`.

## Project-specific rules

The rules for one directory are in its own CLAUDE.md: `src/core/CLAUDE.md` (no SDL or I/O,
coordinates, integer-only ground and synth, the audio thread's mixer), `src/game/CLAUDE.md`
(pixel-perfect drawing, threads, the audio callback),
`src/net/CLAUDE.md` (multiplayer's network: no SDL, ENet the only socket code, keys) and
`tools/CLAUDE.md` (the art converters). Read them before working there.

- **CI has two required checks, `check` and `build`** (no separate `unit-tests` check). `check`
  runs the unit tests only when a system or object changed (`tools/ci-scope.sh`); `build` covers the
  Linux and Windows builds.
- **Players drive planes through per-tick input commands**, never by the front end changing state
  directly, and nothing may assume there is only one player.
- **No platform-specific code** outside SDL: Windows and Linux now, Android kept possible.
- **Gameplay numbers are (start) values** in a live-reloaded tuning file, tuned by playtest.
  The defaults are member initialisers in each system's `*Params` struct (`AiParams` in
  `core/ai.hpp`, `GroundParams` in `core/ground.hpp`, …); `core/tuning.cpp` only lists the keys
  and their ranges. A changed default or key bumps `kTuningFormat` in `core/tuning.hpp`, with a
  line in its history comment: otherwise a kept `tuning.txt` quietly wins over the new numbers.
- **Original art only.** Ultimate Air Combat is a style reference; nothing is copied from it.
- **Smoke run:** `WingsOfFreedom --shot out/shot.png` flies 120 ticks with no input, saves the view
  as a 1920 x 1080 PNG and exits. `--window`, `--plane ID` (or `--nation us|de|uk|jp`), `--fits LIST` (`engine=2,guns=1`, or `all`),
  `--heading`, `--height`, `--pitch`, `--throttle`, `--at`, `--overlay`, `--wave N` and
  `--targets` set up the shot (the first wave arrives at 10 s, so `--ticks 600` or more shows
  enemies). `--intro S` keeps the run's opening in a shot (design/flight.md, A run's opening) and
  takes it S seconds in; without it a shot skips the opening. With `--seats`, `--host` or `--join`
  it's the co-op opening (design/multiplayer.md; a late joiner has none, so its shot comes at
  once). `--sprite-sheet out/sheet.png` saves every baked pose of your plane, at
  `--sprite-scale PCT`; `--model-views out/views.png` saves its model from the side, top and
  front on a u grid (`--views-scale N`, `--views-half U`), the layout `tools/plane-ref/draw.ps1`
  draws reference drawings in. `--layout-preview out/map.png --layout assets/maps/test.txt`
  saves a map layout's annotated map (`--preview-scale U`, design/map_layout.md) and lists the
  file's mistakes by line. `--crash-sheet out/crash.png` saves the mock-up sheet of the crash-site
  look (design/crash_sites.md), and `--wrecks AGE` lays a crash site of your plane in each look
  (steep, middle, shallow) side by side ahead of where the shot ends, AGE seconds old when the
  shot is saved, with its fire, charring and smoke at that age; `--wreck-plane ID` lays any
  plane's instead, bombers too (`b10b`, `he111b`, `b6a`, `do23g`). `--sound-sheet DIR` renders
  every recipe in `assets/sound/` (a `custom/sound/` file of the same name first) into DIR as
  `NAME.wav` (48 kHz mono 16-bit; a loop its `length` preview, let go at its end) and `NAME.png`
  (waveform, spectrum over time, spectrum, pulse spectrum), with `numbers.txt` (length, peak, RMS,
  main pitch, centre, pulse: the envelope's strongest periodicity, an engine's firing note; when
  it's loudest and 40 dB down, and an engine loop's measures from design/sound_engine_model.md,
  Validation), with no window and no audio device; a recipe with mistakes is
  listed by line and left out (exit code 1). It also renders each engine-model spec the sheet has
  a plane for (#419, one generic spec per engine family: eleven so far, from `assets/sound/engines/`,
  a `custom/sound/engines/` file of the same name first) as
  `model-FAMILY-{idle,half,full,chop}.wav` and `.png`, each with its measures and its
  cost as a share of a core; a spec with mistakes is listed by line and left out (exit code 1). It
  also renders the gun model (#408, design/sound_guns.md; specs in `assets/sound/guns/`, a
  `custom/sound/guns/` file of the same name first): `gun-ID-{single,burst}` for each of
  the 29 gun types, `xwing-laser` the XF-77 Starling's L-7 laser (five also `-burst-crack`, the crack-led
  reference, #408 decided 37),
  `gun-PLANE-STEP` and `-sim` for every fighter's fit at each GUNS step (ARCADE and SIMULATION),
  a rear gunner's `gun-PLANE-gunner` and `-gunner-sim`, and others' guns flown past you firing
  (`gun-ID-flyby` for each gun type, `gun-PLANE-0-flyby` and `-flyby-sim` for five fits,
  `gun-BOMBER-gunners-flyby` for each bomber), `.wav` and `.png`, with their measures and guards
  in `numbers.txt`; and the hits (#408, design/sound_guns.md, Hits): `hit-CALIBRE-SURFACE` for
  each of 9 calibres on fabric, metal, an engine, armour and wood, `hit-armour-ping`,
  `hits-on-you-PLANE` for three planes, `hits-yours`, `hits-yours-cannon` and `hits-others`, each
  of those also `-sim`, with their measures, guards and cost; and the bombs, crashes and flak (#409,
  design/sound_blasts.md; every name is in design/sound.md): `blast-*`, `rush-*`, `bomb-*` and
  `bombs-*`, `crash-LOOK-PLANE`, `crash-yours*`, `crashes-busy`, `collision-*` and `flak-*`, with
  the same; and the hurt and dying engines (#410, the same doc): `hurt-TROUBLE-ENGINE` and `-sim`,
  `hurt-howl-*`, `hurt-jet` and `hurt-busy`; and the wounds: `wound-*`; and
  the engines' and guns' balance (#455, design/sound.md, Balance): `balance-*`, each with a `-before`; and
  the pops of the engines on recipes (#419): `pops-FAMILY`, with `-before` and `-dive`; and
  what's outside your plane (#463, the same doc, The standard for every sound): `hits-quiet-*` and
  `outside-*`.
  `--ref-sheet DIR` pictures every 48 kHz mono 16-bit
  `*.wav` in DIR (real recordings, kept outside the repo; design/sound_engines.md) as `NAME.png`
  beside it, with a `numbers.txt` in DIR, in the same panels and numbers; `--ref-from S --ref-len
  S` pictures a window of each, `--ref-mark HZ` marks a frequency and its multiples dashed (and
  the engine measures look for the firing line near it), and `--ref-cylinders N` (firing events a
  cycle) adds the comb measure; no
  window, no audio device, exit code 1 if any file can't be pictured. `--sound-board` starts the game on the sound board
  (design/sound.md, The sound board; Esc quits), and with `--shot` saves it at 1080p and exits
  without opening an audio device; `--board-sound NAME --board-as ID[:STEP]` opens it on a sound
  played as a plane at an engine step (`--board-as spitfire9:1`), or on a gun (its id, #408) as a
  plane's fit at a GUNS step or its rear gunner (`--board-sound mg15 --board-as bf110c:gunner`; a bomber's gunners, `heyford:gunner`), or on a calibre's hits as what they strike (`--board-sound hit-cannon20 --board-as fabric`: metal, fabric, engine, armour or wood), or on a bomb from a height or under your guns (`--board-sound bomb-500lb --board-as 5000ft`, or `guns`), a crash as a plane (`crash-steep --board-as p51d`; `-middle`, `-shallow`, `-collision`) or a flak gun that far off (`flak-de-heavy --board-as 5000ft`; `-cannon`, `-mg`), `--board-mode
  arcade|simulation` hears it in that Sound Mode (with `--board-as`), and `--board-fly S` (with `--shot`) shows it S seconds into its fly-by. Shots and sheets skip the title
  and the hangar, and never save progress. `--menu pause|options|display|audio|gameplay|controls|controller|base|shop|end` shows a menu page over the shot (controls and controller are the Controls page's Keyboard and Controller tabs; base and shop
  land you first, shop with the fitting screen open; end ends the run), `--runway S` closes the runway (`--runway once`: shut until the wave is cleared, #361's mock-up), `--sos` calls the SOS, `--tips off` turns Navigation Tips off and `--targeting off` the Targeting Aid (its bracket, gauge needles and height chevrons, #394), `--stick-layout classic|twin` sets the pad's stick layout (#399), and `--combined-fire on` turns Combined fire on (#444); `--menu hangar`
  (with `--points N` or `--unlock-all`) shows the hangar (`--raptor` with the F-22A unlocked,
  `--xwing` with the XF-77 Starling unlocked), `--menu fitting` its fitting screen (`--menu armour` with ARMOUR's zones open,
  `--menu armour-fits` on PILOT's next fit, #315; `--menu fits` with the cursor on the engine's next
  fit; with `--plane ID` that plane, owned and flown, `--fits` bought and fitted), `--menu title|slots|single|modes|training-hangar`
  those screens (`slots` a sample slot list, `single` the Singleplayer Menu; `--menu showcase` the Hangar on your plane, `showcase-looks` with its looks open; `--look plain|ace|tour` paints your plane in a shot or sheet, #290; `--game-dir DIR` keeps a run's save slots and
  `settings.txt` in DIR). `--training` flies the practice range
  (`--range fighters=3,flak=mg` sets it up; `--menu training|upgrades` shows its setup, upgrades with the fitting screen open). `--menu mp-name|mp|mp-host|mp-join|mp-password|mp-refused|mp-lobby|scoreboard|spectate|mp-base|mp-base-sos|mp-summary|mp-joining|mp-give-save|mp-ip-list|mp-ip-add|mp-ip-pilots|players|mp-coop-saves` (with `--shot`) shows a multiplayer screen from samples (design/multiplayer.md; scoreboard, players and after over the battle), and `--menu mp-hangar` the Hangar as a multiplayer save shows it (DONE and PAINT; `mp-hangar-base` opened at base, its clock its title; `mp-hangar-vault` under Banks Shared, VAULT for POINTS, and `mp-hangar-refused` with a purchase just refused, INSUFFICIENT FUNDS). Bots and the game rules (#361, design/bots_and_rules.md) have mock-ups too: `--menu mp-rules|mp-rules-mid|mp-rules-end|mp-rules-guest|mp-rules-locked|mp-lobby-bots|mp-lobby-ruled|mp-bot-fill|mp-bot-panel|mp-bot-edit|scoreboard-bots|players-bots`, the lobby's leave prompt (#377) `--menu mp-leave|mp-leave-host`, the scoreboard under Banks Shared (#380) `--menu scoreboard-vault` and with a pilot who left in the air `scoreboard-left`, Join's saved servers (#388) `--menu mp-server-add|mp-server-edit|mp-server-remove` (`mp-join` shows the list), and `--menu rules` a save slot's GAME RULES over the campaign plane screen (`rules-locked` once it has flown) (`--nation de` for a German pilot's). `--seats N` (2-8, with `--shot`) flies a multiplayer game on this PC, every seat in your plane in formation and the others hands-off, and `--seat S` is yours (each starts at its formation spot, so `--at` and `--heading` don't apply): teammates show with their name tags and edge arrows. `--bots` makes the others bots on your wing (#361 step 3; `--bot hunter|wingman|wingman-hunter`, `--bot-skill rookie|seasoned|veteran|ace`), and with `--host --lobby` fills every free seat with a bot as the lobby opens. `--host [PORT] [--players N]` hosts a co-op game on the network, its battle at once (`--lobby`: its lobby first), and `--join ADDRESS[:PORT]` joins one, on the joining screen and then its lobby or battle (`--name`, `--password`, `--ready` for Ready in the lobby at once; two copies on one PC need their own `--game-dir`); the title's Multiplayer has the same in its screens. `--host` plays the co-op save `--coop NAME` ("Co-op 1" by default, made if it's new; design/coop_saves.md). Each player flies their multiplayer save's plane, kept by the host (in memory in a shot, which has no game directory); a late joiner's Hangar is left at once in a shot; with `--shot` they run hidden in real time and save the shot at `--ticks` of the host's battle. Shots
  use the default settings, not `settings.txt`. `--units nation|imperial|metric`
  sets the dashboard's units; `--zoom close|medium|far` the play area (a shot is composed as at
  1080p); the cockpit clock reads 10:10 in a shot.
- **The launcher** (`src/launcher`, design/launcher.md): `WingsOfFreedomLauncher --shot out/l.png`
  draws its screen as a 1080p window shows it, from samples (`--page main|types|install|delete|busy|message|saves|restore`,
  `types` with the keys on the FIX box, `install` with a version that isn't installed lit (#412),
  or `splash-check|splash-download|splash-install` for the update splash an installed launcher opens
  with; with `--game-dir`, that `launcher.txt`'s `text_size`). With
  `--game-dir DIR` (never the real game directory in tests) it uses DIR; `--releases FILE` reads
  a saved copy of GitHub's list instead of GitHub, `--latest FILE` (or a URL) a saved Latest launcher
  release (an installed launcher's splash updates from it; to test one, put `installed.txt` with
  `mode = user` beside a copy of the build), `--all-builds` lists game builds from before
  v0.1.0-pre.77, and `--list`, `--install TAG` and `--play TAG [-- GAME ARGS]` work without a window.

## Specialist agents

Eight subagents in `.claude/agents/` (#177, #209). The main session dispatches them; they never
talk to the owner.

| Agent | Area |
|---|---|
| `wof-plane` | Everything on a plane: its block model, paint, damage wear; new and redone planes, researched and drawn as a reference first |
| `wof-dashboard` | The dashboard's code-drawn parts and its layout; converts a PSD the owner hands over |
| `wof-texture` | How the ground looks (every map-layout feature), the raised buildings, the cockpit damage art, visual effects, the script-drawn lamps' look |
| `wof-map` | Map layouts (designed and generated, as annotated maps), the ground generator, the battle area, mission maps, new theatres |
| `wof-npc` | Enemy and escort pilots, waves, gunners, flak: behaviour, new types, tuning, balance |
| `wof-sound` | The audio engine and every sound effect, synthesized from recipes; the sound board (from v0.3) |
| `wof-music` | The music: score format, sequencer, menu and hangar tunes, in-flight intensity (from v0.3) |
| `wof-reviewer` | Read-only: checks a diff against this file's rules |

**The main session:**

1. Runs the design rounds and gets the spec confirmed (agents can't ask the owner).
2. Owns git, `gh`, the board, `CHANGELOG.md` and the pull request.
3. Dispatches one agent at a time in the same worktree, giving it the issue number or the spec.
   Two agents run at once only when their files don't overlap.
4. Takes an agent's open questions to the owner, and sends the answers back. It never answers
   them itself.
5. **A new or redone plane** takes two `wof-plane` dispatches (its file, "A new or redone
   plane").
   - **Between them,** the main session shows the owner the reference drawing and the stat
     differences. It sends `reference.png` with `SendUserFile`, or offers to open it, since
     nothing pops up on the owner's desktop unasked. For a redo it also sends
     `reference-old.png` and the size change.
   - **The second dispatch** goes only after the owner approves, with their decisions on each
     stat, and on `size` and the gun offsets.
   - **The same decisions go to `wof-reviewer`** for that pull request.
6. **A map layout** (`design/map_layout.md`) goes `wof-map` first, then `wof-texture`.
   - **`wof-map`** designs the layout, or the generator's rules, and stops with its annotated
     preview.
   - **The main session** sends the owner the preview with `SendUserFile`, along with anything
     `wof-map` left for them to decide.
   - **`wof-texture`** is dispatched only after the owner approves, with the approved layout
     named in its spec.
7. Runs `wof-reviewer` on the diff before every pull request, and fixes or reports what it finds.
8. Keeps the work outside the seven areas itself: flight, damage, weapons, the base, menus, the
   hangar, settings.

**Sound and music** (`design/sound.md`): the agents can't hear.
- **After a `wof-sound` or `wof-music` dispatch,** the main session tells the owner what to listen
  to and where: the sound board (`--sound-board`) in a local build or the PR's test build, or the
  WAVs from `--sound-sheet`, which it sends with `SendUserFile`.
- **Approval:** the owner's approval of every new or changed sound and tune goes to
  `wof-reviewer`, and nothing merges before it.
- **Menus and settings:** the Options > Audio page, its settings, the menu hooks for menu sounds,
  and any new simulation event a sound needs (weapons) stay the main session's.
- **A new plane or engine fit** (from v0.3): after `wof-plane`'s second dispatch (or a new engine
  step in a ladder), dispatch `wof-sound` for its engine's rows in `core/engine_sound.cpp` (its real
  engine, family, rated rpm, prop; design/sound_engines.md), and a new
  `assets/sound/engine-<family>.txt` only if its engine is a new family. **A new plane also needs
  its row in `core/hit_sound.cpp`** (what its wings, fuselage and tail are made of: metal, fabric or
  wood, from its real construction; design/sound_guns.md, Construction by part), so a hit on it
  sounds right, **and in `core/crash_sound.cpp`** (its real loaded weight; design/sound_blasts.md,
  The planes' weights), so its crash does, **and its guns' rows in `core/balance.cpp`** (printed by
  `--sound-sheet`; a new engine family needs its loudness there), so it's as loud as the others. A
  missing row of any fails a test. The owner listens to it. A new bomb weight needs its real charge
  too (`bomb_charge_g`, The bombs' charges).

**Every area agent:**

- **Works only from a confirmed spec.** A gap, or a choice the spec doesn't make, stops the work:
  it returns the question instead of guessing.
- **Edits only the files it owns** (listed in its file), and may read anything. Small wiring in
  shared files is allowed, and each edit is listed in its report: `src/game/main.cpp`,
  `src/core/tuning.cpp` and `tuning.hpp` (keys, ranges, the format bump), the
  `CMakeLists.txt` in `src/core`, `src/game` and `tests` (new files), the tree and the hangar.
- **Reads first** this file, the CLAUDE.md of each directory it touches, and its design docs.
- **Tests:** every behaviour change adds or updates unit tests. It runs `tools/dev.sh check` and
  `tools/dev.sh test` (or `tools/dev.ps1`) and fixes what fails.
- **Looks at its work:** visual changes are checked with `--shot` and `--sprite-sheet` PNGs (see
  Smoke run) saved in `out/agents/<area>/` (`plane`, `dashboard`, …), then looked at, and redone
  until right. `--damage engine=10,lwing=0,rwing=,fuselage=,tail=,pilot=` sets up damage for a
  shot (and `--burn S` sets a fire).
- **Never** runs git or `gh`, edits the owner's PSD art or the PNGs converted from it, or copies
  anything from Ultimate Air Combat.
- **Reports:** files changed; which spec points are done and which are left; checks run and their
  results; screenshot paths; wiring edits outside its area; open questions.
