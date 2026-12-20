# The launcher

Written from the owner's design rounds (2026-12-05). Issue: #257 (this doc and `saves.md`). It
wraps up the 0.1.0 release: a launcher that picks, installs and updates versions of the game.
Save slots and version stamps, which go with it, are in `saves.md`.

## Purpose

Today `update-game.cmd` / `update-game.sh` install the newest release over the game's folder:
one version at a time, always the newest, with no way back and no notes. The owner wants a proper
launcher, like Minecraft Java Edition's:

- **Pick a version:** stable releases, and test builds when you ask for them; play an older one
  when you want.
- **Install only what you want**, side by side, and delete what you don't.
- **Read what changed** before playing.
- **Stay up to date:** new builds are offered when the launcher opens, and the launcher updates
  itself.
- **Feel part of the game:** drawn in the game's pixel style, usable with a controller on the
  Steam Deck.

## Scope

- **In:** the launcher program (Windows and Linux, Steam Deck included); the game directory; the
  version list with its STABLE, FIX and TEST types; installing, deleting and playing versions; release
  notes; game updates offered on start; the launcher updating itself; installers for Windows and
  Linux; retiring the update scripts; the release pipeline changes these need.
- **Out:**
  - Builds before the launcher (up to v0.1.0-pre.72 and whatever comes before the launcher's first
    release): not listed. They stay on the GitHub releases page. Their saves are obsolete.
  - Importing old saves (`progress.txt`) into the new slots: nothing is imported (`saves.md`).
  - Mods, news feeds, accounts, multiplayer servers, several "installations" with their own
    settings (Minecraft's profiles): not asked for.
  - Adding the launcher to Steam automatically on the Deck (a documented manual step).
  - Code signing the Windows installer (Open questions).
- **Built in steps** (owner, 2026-12-07: "get the launcher out" first, controller support after;
  each its own pull request and test build):
  1. **The game directory's saves, slots and version stamps** (`saves.md`).
  2. **The launcher** (this doc, except installers and self-update), with its Saves page for
     restoring backups; keyboard and mouse.
  3. **Installers, signing, the launcher's self-update, retiring the update scripts.**
  4. Then **controller support for the whole game** (`controller.md`, its own design rounds),
     which brings the launcher's controller input with it.
  5. **Release v0.1.0** on the owner's word. Until then everything goes out as test builds
     (`v0.1.0-pre.N`); after it, test builds are `v0.1.1-pre.N` (owner).

## The game directory

One folder holds everything the game and launcher keep, as `.minecraft` does. The owner chose the
plain name in the standard places:

- **Windows:** `%APPDATA%\Wings of Freedom\`
- **Linux and the Deck:** `~/.local/share/Wings of Freedom/` (`$XDG_DATA_HOME` if set)

```
Wings of Freedom/
  versions/
    v0.1.0/            a build as released: the exe, assets, and that build's tuning.txt
    v0.1.1-pre.3/
  saves/               save slots and their backups (saves.md)
    My campaign.txt
    backups/
  settings.txt         options, key bindings, training choices: shared by every slot and version
  launcher.txt         the launcher's own choices (below)
  releases.json        the last release list read from GitHub, for offline use
  logs/                the game's console output from recent runs
```

- The launcher program itself is **not** in here: it lives where its installer put it (below).
- Each version's folder holds exactly what its release download holds (the top folder inside the
  zip or tar.gz is dropped). `tuning.txt` stays with each version, because its format changes
  from build to build.
- With the launcher installed for all users on Windows, the game directory is still per user:
  each Windows account has its own versions and saves.
- A game started directly (without the launcher) finds the same game directory (`saves.md`).
- Save slots come first (step 1), so every version the launcher lists already keeps its saves and
  settings in the game directory, not beside its exe.

`launcher.txt`, `key = value` lines like the game's files:

| Key | Meaning |
|---|---|
| `show_stable` | `0` or `1`: STABLE releases shown in the list (`1` to start, #386) |
| `show_fix` | `0` or `1`: FIX releases shown in the list (`0` to start, #386) |
| `show_test` | `0` or `1`: TEST builds shown in the list (`0` to start) |
| `last_played` | the tag of the version Play starts |
| `fullscreen` | `0` or `1`, as the game's F11 |
| `text_size` | whole steps bigger (`1`, `2`) or smaller (`-1`, ...) than the window's own text size: Ctrl + / Ctrl - |

## Look and window

- **The game's pixel style:** the game's 8 x 8 font scaled up in whole steps, so it feels part of
  the game.
- **Text a size smaller than the game's** (owner, 2026-12-07, after the first build's text was
  huge on a 1440p screen): the scale is aimed at a 640 x 360 view instead of 480 x 270, so 1080p
  draws at 3x, 1440p at 4x and the Steam Deck at 2x. It still follows the window in whole
  steps, the panels grow with the view, and it's never larger than what shows 480 x 270.
- **Ctrl + / Ctrl - (and Ctrl with the mouse wheel)** make the text a step bigger or smaller,
  from 1x up to that largest; Ctrl 0 goes back to the window's own. The choice is kept in
  `launcher.txt` as steps from the window's own size, so it carries over to other windows.
- **The notes' heading fits a narrow panel:** if the status (INSTALLED, NOT INSTALLED) doesn't
  fit beside the version, it moves down beside the date (which drops "RELEASED" if need be),
  unless a remark such as NO LINUX BUILD is there, which says enough.
- **Window like the game's:** resizable, scaled in whole steps; F11 toggles fullscreen and is
  remembered; fullscreen by default on the Steam Deck.
- **Its name:** **Wings of Freedom Launcher** (owner), in the window title, the Start menu and the
  installer.
- **Plain dark background with the game's app icon** (owner), like the title screen. A picture
  of the launcher is made for the owner's approval before the rest of it is built.
- **The header's icon is the 32 x 32 one** (owner, #278; the splash's), with the title centred
  beside it.
- **The Play button reads "LAUNCH v0.1.0"** (owner, #278), or "INSTALL v0.1.0" with a version
  that isn't installed picked (owner, #412; see Play). This doc still calls it Play.

Proposed layout, to be drawn as that picture:

```
+--------------------------------------------------------------+
| WINGS OF FREEDOM                               launcher 1.0.0 |
| UPDATE AVAILABLE: v0.2.0          [ INSTALL ]  [ NOT NOW ]    |
+------------------------+-------------------------------------+
| VERSIONS               | v0.1.0   STABLE   installed         |
|   v0.1.1-pre.3 TEST new| released 2026-12-20                 |
|   v0.1.0-1  FIX   new  |                                     |
| > v0.1.0    STABLE inst| release notes, scrolling            |
|                        | ...                                 |
| [x] STABLE [ ] FIX [x] TEST                                  |
+------------------------+-------------------------------------+
| [ INSTALL ]  [ DELETE ]  [ SAVES ]          [ LAUNCH v0.1.0 ] |
+--------------------------------------------------------------+
```

## The version list

- **Three release types** (owner, 2026-12-18, #386), each marked on its row and beside the
  version in the notes' heading:
  - **STABLE** (`vX.Y.Z`, green): a full release version.
  - **FIX** (`vX.Y.Z-N`, blue): bug fixes and small changes to the UI and functionality of a
    stable, released without the features still in testing. `v0.1.0-1` is v0.1.0's first fix.
    Fixes are made on the stable's `release/X.Y.Z` branch and released straight away, with no
    test build (CLAUDE.md, Releasing a fix).
  - **TEST** (`vX.Y.Z-pre.N`, amber): feature work in testing, and fixes to work that hasn't been
    released as a stable yet.
- **Three boxes on one line under the list:** `[x] STABLE  [ ] FIX  [ ] TEST`. STABLE starts
  ticked, FIX and TEST not; each is remembered in `launcher.txt`. A type is listed only while its
  box is ticked. S, F and T tick them (the keys aren't written on the line: there's no room), as
  does a click on a box or its word. With nothing ticked, the line above the panels says "TICK
  STABLE, FIX OR TEST TO LIST RELEASES."
- **By version, newest first:** a stable's fixes sit just above it (v0.1.1-pre.3, v0.1.0-2,
  v0.1.0-1, v0.1.0), and older fixes stay listed when a newer one comes out (owner).
- **The type is the tag's,** not GitHub's pre-release flag. Launchers before 1.0.5 can't read a
  fix's tag and leave fixes out; installed launchers update themselves to one that can.
- **Which builds:** from **v0.1.0-pre.77** on, the first with save slots (`kOldestListed` in
  `core/releases.hpp`; owner, 2026-12-07, #274). This replaced the first cut-off, "the releases
  that carry the launcher's download", when game releases stopped carrying it. The launcher's
  own releases (`launcher-vX.Y.Z`) are never listed as game versions.
- Each row shows the tag, its type, and **installed**, **new** or nothing. A STABLE or FIX is NEW
  when it's newer than every installed STABLE and FIX build (installed test builds don't count,
  as for the banner, unless they're all that's installed); a TEST build when it's newer than
  everything installed.
- **Installed versions are always listed:** even when older than the cut-off, gone from GitHub,
  or the launcher is offline (marked "not on GitHub" or "offline").
- The list comes from GitHub's releases API, read once when the launcher opens (the repository is
  public, so no account), and is kept in `releases.json` so the launcher still shows the list and
  notes offline. GitHub gives it 100 releases a page; while a page comes back full, the launcher
  reads the next, up to 10 pages (owner, #386: there were already 150 game releases, and the
  stables would have fallen off the first page). If a later page fails, the pages read are topped
  up with the older releases from the copy kept last time, so none drop off the list.

## Installing and deleting versions

- **Nothing is installed until you choose it:** select a version and press Install. A bar shows
  the download; the version is unpacked into `versions/<tag>.part/` and renamed to
  `versions/<tag>/` only once complete, so a failed or cancelled install leaves nothing behind.
- **Installed versions stay until you delete them.** Delete asks first ("Delete v0.1.0? Your saves
  are kept."), and isn't offered for a version that is running.
- Only one download at a time.

## Release notes

- The selected version's **change log**, from its GitHub release, in a **scrollable panel**
  beside the list (mouse wheel, Page Up/Down, or the controller, below). It is the release body's
  `## Change log` section: short notes of what's new since the previous build, written in
  `CHANGES.md` (owner, 2026-12-09). A build from before it shows its notes whole.
- **At the foot,** a link, RELEASE NOTES ON GITHUB, opens the version's page, which has the full
  release notes (click it, or press Enter with the notes focused).
- The notes are Markdown: headings, bold and code marks are dropped and the text wrapped to the
  panel; characters the 8 x 8 font lacks are replaced by plain ones (an en dash by `-`).

## Play

- **Play starts the last played version** (`last_played`), until you pick another. Picking a
  version and pressing Play makes it the last played.
- **With a version that isn't installed picked, Play reads "INSTALL v0.1.0"** (owner, #412) and
  installs that one, like the Install button; once it's installed it reads LAUNCH again. When it
  can't be installed (offline, or no download for this computer) it's a greyed INSTALL, not the
  last played. Enter on a version goes to Play either way.
- **The launcher hides while the game runs** and comes back when the game closes. On the Deck in
  Game Mode, that hands the screen to the game and back.
- The game runs with its own folder as its working folder, so it finds its assets and
  `tuning.txt`.
- The game's console output goes to `logs/latest.txt` (the last 5 runs are kept, numbered).
- If the game closes with an error, the launcher says so when it comes back ("The game closed
  unexpectedly (code N)"), with a button that opens `logs/`.

## Updates on start

- When it opens, the launcher looks for the newest **STABLE or FIX** release whose box is ticked,
  **newer than every installed STABLE and FIX build** (owner, #386). Test builds are never
  offered, and the installed ones don't count: with v0.1.0 and a v0.1.1 test build installed,
  v0.1.0-1 is offered. But with **only** test builds installed, it must be newer than them: an
  older stable is never offered over a test build (owner), so v0.1.1-pre.30 alone gets no banner
  for v0.1.0.
- If there is one, a banner offers it: **"Update available: v0.2.0"** with **Install** and **Not
  now**. Nothing is downloaded until you press Install.
- Install puts it beside the others (nothing is replaced) and makes it the version Play starts.
- Not now hides the banner until the launcher next opens.
- With nothing installed yet, the banner offers the newest ticked STABLE or FIX as "Install the
  game".

## The update check at start (#276)

An installed launcher checks for its own update **before** it opens (owner, 2026-12-07), so a new
launcher is in use from that start on, not the next one.

- **A small splash first:** a normal window titled "Wings of Freedom Launcher", in the middle of
  the screen, not resizable and never fullscreen. It's part of the launcher itself, not a separate
  program.
  - **Look:** the pixel style, at the whole scale the main window would have on that screen (with
    `launcher.txt`'s text size), so its text is the same size: a 256 x 96 view, 768 x 288 at
    1080p.
  - **What it shows:** the app icon, WINGS OF FREEDOM, LAUNCHER and its version, a status line, a
    bar and SKIP.
- **Checking:** "CHECKING FOR UPDATES...", with a block sliding along the bar. Meanwhile it reads
  **GitHub's Latest release** (`/releases/latest`, one small request), which is always the
  launcher's own (below). Game builds never update the launcher.
  - **Up to date** (the Latest release isn't a newer launcher): the splash closes and the main
    window opens.
  - **No connection,** or GitHub fails: it opens at once, as it is.
  - **No answer within 10 seconds:** it gives up, opens as it is, and checks again next start.
- **A newer launcher** is updated straight away, without asking: "UPDATING TO 1.0.2", with a bar
  and "1.2 OF 3.1 MB" under it. SKIP cancels the download and opens this launcher, just this time;
  the next start checks again.
- **Installing:** "INSTALLING 1.0.2..." for a moment, then the installer starts and the launcher
  closes for it. The installer starts the new launcher at the end. There's no SKIP from here on.
  The update is the release's setup (Windows) or its tar.gz (Linux):
  - **installed just for you:** silently;
  - **installed for all users:** Windows asks for admin once, to install the update;
  - **Linux:** silently (it runs the new download's `install.sh --quiet --relaunch`).
- **Anything else that fails** (a broken answer, a failed download, an installer that won't
  start): it opens as it is and tries again next start.
- **SKIP:** the button, Esc, or closing the splash, while checking or downloading.
- **Only an installed launcher** (one with `installed.txt`) has the splash. A portable copy opens
  at once and never updates itself.
- **Game updates stay on the main screen** (the banner above). The splash is for the launcher
  only.
- The launcher has **its own version number** (`LAUNCHER_VERSION`, from 1.0.0), separate from the
  game's, in its download names. It changes only when the launcher does.
- **History:**
  - **1.0.0** (game builds pre.78 to pre.80) updated from the game's releases. It can't see the
    launcher's own releases, so it's reinstalled once by hand.
  - **1.0.1** read GitHub's Latest release after its main screen had opened, and updated from a
    dialog there. 1.0.2's splash replaces that; an installed 1.0.1 updates to 1.0.2 that old way,
    once.

## The launcher's own releases (#274)

The launcher is its own product, released apart from the game (owner, 2026-12-07): a
launcher-only change no longer costs a game test build.

- **Same repository,** sharing the game's core code and pixel font, but with its own tags
  (`launcher-vX.Y.Z`), its own GitHub releases ("Wings of Freedom Launcher X.Y.Z"), its own notes
  (`LAUNCHER_CHANGELOG.md`) and its own workflow (`.github/workflows/launcher-release.yml`).
- **Stable only:** no launcher test builds. A launcher change is tried from its pull request's CI
  artifact, which holds the launcher's setup and tar.gz beside the game.
- **From main only:** merge, then tag. The workflow refuses a tag that isn't on main or doesn't
  match `LAUNCHER_VERSION`, and takes the notes from the version's `LAUNCHER_CHANGELOG.md`
  section.
- **GitHub's "Latest" release is always the launcher:** launcher releases are published as
  Latest, and every game release, test build or stable, as "not latest". The repository page's
  download button always offers the launcher, which installs the game. The launcher finds its
  updates at `/releases/latest`, so it never loses them among the game's builds (the version list
  reads the newest 100 releases).
- **Game releases carry only the game** (`tools/dev.sh build game`); the launcher's workflow
  builds only the launcher (`build launcher`). Plain `build` makes both, for CI's test builds.
- **The bridge from 1.0.0:** the launcher that went out with game builds pre.78 to pre.80 only
  looked in game releases, so test installs (the owner's included) install the first launcher
  release over it once, by hand. Settings, `launcher.txt` and the game directory are kept. There
  is no bridge game build (owner).

## Controls

Keyboard and mouse work everywhere. The controller column comes with the game's controller
support (step 4, matched to `controller.md` then):

| Action | Keyboard | Mouse | Controller |
|---|---|---|---|
| Move in the list, the type boxes and buttons | arrows, Tab | point | D-pad, left stick |
| Choose / press, tick the lit type box | Enter | click | A |
| Back, close a question | Esc | | B |
| Scroll the notes | Page Up / Page Down | wheel | right stick |
| Tick STABLE, FIX, TEST | S, F, T | click the box or its word | down from the list, then A |
| Play | Enter on Play | click | Start |
| Fullscreen | F11 | | |

**The mouse lights only the button it's over** (owner, #278). Once it moves off every button,
none is lit until it's over one again or a key is pressed, which shows the keys' place again. This
covers the bottom buttons, the banner's, a dialog's and the Saves page's. The lit version in the
list is the selection, so it stays lit.

## Installers (step 3)

**Windows: a setup program** (`wings-of-freedom-launcher-<launcher version>-setup.exe`, made with
Inno Setup):

- **It asks: install for me only, or for all users.** For me only installs to
  `%LOCALAPPDATA%\Programs\Wings of Freedom Launcher` with no admin prompt; all users installs to
  Program Files, with an admin prompt.
- A Start menu entry, and a desktop shortcut if ticked.
- **Signed as "Anode Softworks"** (owner, 2026-12-07, in place of a self-made certificate): a
  Code Signing certificate issued by the domain's certificate authority on ANODE-FS. The release
  workflow signs the launcher, its setup and its uninstaller with it (a GitHub secret; a backup
  is kept in an admin-only folder on ANODE-FS). A GPO on ANODE-DC makes the domain's PCs trust it
  as a Trusted Publisher. Everywhere else Windows SmartScreen still warns on first run ("More
  info, Run anyway"), as it would unsigned. Builds without the secret (pull requests) are
  unsigned.
- **`installed.txt`** beside the launcher says how it was installed (`mode = user` or
  `mode = all`), so its own update installs the same way. A launcher without one (unpacked by
  hand, or a build) is portable and never updates itself.

**Linux and the Steam Deck: a tar.gz with `install.sh`**
(`wings-of-freedom-launcher-<launcher version>-linux-x86_64.tar.gz`), the owner's "whatever is
easiest to get a full installation":

- Unpack and run `install.sh`: no root needed. It installs the launcher into
  `~/.local/share/wings-of-freedom-launcher/`, adds an app-menu entry with the icon
  (`~/.local/share/applications/`), and an `uninstall.sh`.
- Works on SteamOS (Desktop Mode), Fedora and others. On the Deck, add it to Steam from the app
  menu ("Add to Steam") to play in Game Mode.

**Uninstalling** (Windows' Apps list, or `uninstall.sh`) removes the launcher and **asks whether
to also delete the game directory** (installed versions and saves). The default is to keep it. On
Windows it can only remove the game directory of the user who uninstalls.

## Releases and the build

- **The launcher's downloads:** first attached to the game's releases (pre.78 to pre.80), as
  portable downloads and then the installers above. Since #274 they are on the launcher's own
  releases only (above): `wings-of-freedom-launcher-<launcher version>-setup.exe` and
  `-linux-x86_64.tar.gz`.
- **The game knows its exact build:** the release workflow passes the full tag (`v0.1.1-pre.3`)
  into the build, so the title screen and save stamps can tell test builds apart (today every test
  build calls itself 0.1.0). Builds that aren't released (local, pull request test builds) call
  themselves `<VERSION>-dev`.
- **The update scripts are retired** in step 3: `tools/update-game.*` are deleted, builds stop
  shipping them, and the "Updating" line in the release notes points to the launcher.
- **Releases stay as they are otherwise:** test builds are tagged pre-releases, stable releases
  `vX.Y.Z`, and fixes `vX.Y.Z-N`, full releases from the stable's `release/X.Y.Z` branch (#386;
  CLAUDE.md, Releasing and Releasing a fix).

## Interactions

- **The game:** it learns its exact build tag (above) and shows it on the title screen
  (`saves.md`); otherwise it runs as today, from its own folder. It doesn't need the launcher to
  run.
- **Saves and settings** (`saves.md`): the launcher lists no slots; its Saves page (step 2)
  restores backups. `launcher.txt` is the launcher's own and separate from the game's
  `settings.txt`.
- **Controller support** (`controller.md`, step 4): brings the launcher's controller input.
- **The update scripts:** they keep working until step 3 retires them.
- **Releases:** the launcher has its own (above, #274); a launcher fix reaches players with the
  next launcher release, and installed launchers take it by themselves.
- **The release workflows:** `release.yml` builds and publishes the game (`tools/dev.sh build
  game`), passing the tag into the game build; `launcher-release.yml` builds, signs and publishes
  the launcher's installers (`build launcher`).
- **The app icon** (#249): the launcher and its installers use the game's icon (proposed).

## How it's built

- **A second program in the repo:** `src/launcher/` (SDL front end) with a CMake target
  `WingsOfFreedomLauncher`, built by `tools/dev.sh build` and CI beside the game. It shares the
  game's drawing basics (pixel scaling, the font).
- **Logic in `src/core`** (no SDL or I/O, unit-tested):
  - **version tags:** reading and ordering them (`0.1.0-pre.72` < `0.1.0` < `0.1.0-1` <
    `0.1.1-pre.1` < `0.2.0`, `-dev` handled) and their release type, shared with the save stamps;
  - **the release list:** reading GitHub's JSON (a small reader), filtering by the type boxes, the
    cut-off, picking the download for the platform;
  - **`launcher.txt`**, and cleaning the notes text for the panel;
  - **the splash** (`core/launcher_splash`): its steps and text, SKIP, the 10-second limit, and
    which launchers have it. `launcher/splash.cpp` runs it before the main window opens, and
    `launcher/splash_view.cpp` draws it.
- **Downloading and unpacking** use the `curl` and `tar` programs that come with Windows 10 and
  later and with SteamOS and other Linux systems, run through SDL's process functions. That keeps
  the code free of platform-specific parts and adds no libraries. (The alternative, linking libcurl
  and a TLS library statically, is much more build work.) The launcher checks they're there and
  says so if not.
- **Paths:** the game directory is SDL's per-user folder for "Wings of Freedom"; the platform
  (`SDL_GetPlatform`) picks the Windows or Linux download.
- **Starting the game:** SDL's process functions, with its own folder as the working folder,
  waiting for it to close.
- **A windowed program on Windows:** no console window, from the Start menu or anywhere. curl,
  tar and the game run in SDL's background mode, which starts them without one; SDL then
  reports their exit codes as 0, so the launcher reads the real one from the process
  (`launcher/proc.cpp`). Started from a console, the developer tools still print there.
- **Installers:** `tools/installer/launcher.iss` (Inno Setup 6) and `install.sh` / `uninstall.sh`,
  built by `tools/dev.sh build`: the setup when Inno Setup is installed (CI installs it), signed
  when `WOF_SIGN_PFX` and `WOF_SIGN_PASSWORD` are set; without Inno Setup, a portable zip.
- **Developer tools** (`WingsOfFreedomLauncher`): `--game-dir DIR` keeps everything in DIR and
  hands it to the game; `--releases FILE` reads the list from a file instead of GitHub;
  `--latest FILE` reads the launcher's Latest release from a file, or from a URL (`http`, `https` or
  `file`), instead of GitHub (an installed launcher's splash updates from it); `--all-builds` ignores the cut-off; `--list`, `--install TAG` and `--play TAG [-- GAME ARGS]`
  do the same as the window without one (for Linux checks); `--shot FILE [--page PAGE]` draws
  the screen, from samples unless a game directory or list is given (`--page splash-check`,
  `splash-download` or `splash-install` draws the splash).

## Edge cases

- **Offline, or GitHub unreachable:** installed versions are listed and playable; notes come from
  the last copy; a line says the launcher is offline; Install and updates are greyed out.
- **GitHub's limit** (60 unauthenticated requests an hour per network): the launcher makes a few a
  start (its own update, and a request per page of the list: two at 150 releases), so only many
  restarts in an hour reach it; it then behaves as offline.
- **Nothing of the ticked types on GitHub** (as before v0.1.0 with only STABLE ticked): the list
  holds only what's installed, with "NO VERSIONS TO SHOW YET." when that's nothing too.
- **Every type box unticked:** installed versions are still listed, under "TICK STABLE, FIX OR
  TEST TO LIST RELEASES."; no update is offered.
- **A download fails or is cancelled, or the PC switches off mid-install:** the `.part` folder is
  removed on the next start.
- **The disk is full:** the install stops with a message, and nothing is left behind.
- **The game directory can't be created or written:** a message names the folder, and the launcher
  closes.
- **A version folder deleted or broken by hand:** listed as not installed (no exe found).
- **The game is already running** (started directly): Play says so instead of starting a second.
- **A release without a download for this platform:** listed but not installable ("No Linux
  build").

## Acceptance

- **Windows:** the setup program installs (for me, or for all users), with a Start menu entry. The
  launcher opens in the game's pixel style and lists stable releases. The FIX and TEST boxes add
  fixes and test builds, from the cut-off on. Nothing is installed until Install; installs land in
  `versions/<tag>/`. Play hides the launcher and starts the game, and the launcher comes back when
  it closes. The last played version is remembered. Delete asks and removes the folder.
- **Linux and the Deck:** `install.sh` adds an app-menu entry. Everything above works. On the Deck
  in Game Mode, the launcher is fully usable with the controller.
- **Updates:** a newer ticked STABLE or FIX is offered on start (never a test build), and Install puts it beside
  the others and selects it. An installed launcher shows its splash on start: a newer launcher (GitHub's
  Latest release) is installed before it opens (just me: silently; all users: one admin prompt),
  and no connection or no answer within 10 seconds opens it as it is.
- **Offline:** installed versions play; nothing breaks.
- **Uninstall** asks about the game directory and keeps it by default.
- **Unit tests:** version ordering (stable, its fixes, test, dev); reading a release list (each
  release's type from its tag, filtering by the type boxes, cut-off, the platform's download, a
  missing one); `launcher.txt` round trip, and an older one without the new boxes; notes cleanup
  (Markdown marks, characters, wrapping); "update available" (the newest ticked STABLE or FIX,
  never a test build, installed test builds ignored); NEW by type; the type boxes' keys, mouse and
  layout; the
  splash's steps, SKIP in each, the 10-second limit, and no splash for a portable copy.

## Open questions

None left. The owner answered them on 2026-12-07:

- **Name:** Wings of Freedom Launcher.
- **Look:** plain dark with the game's app icon.
- **Test builds after v0.1.0:** `v0.1.1-pre.N`.
- **Signing:** a certificate from the domain's CA on ANODE-FS, as "Anode Softworks", trusted on
  the owner's domain PCs by a GPO (changed from self-signed the same day).
- **The proposed details** (the update banner, `logs/`, the controls, the icon) are confirmed as
  written.
- **Self-update:** from test builds until the first stable release. Replaced the same day by the
  launcher's own releases (#274): it updates from GitHub's Latest release, always the launcher's.
- **The launcher's controller support** comes with the game's.
