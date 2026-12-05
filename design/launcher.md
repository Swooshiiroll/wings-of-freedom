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
  version list with stable and test channels; installing, deleting and playing versions; release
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
- **Built in steps** (owner's order, each its own pull requests and test build):
  1. **Controller support for the whole game** (`controller.md`, its own design rounds; the
     launcher's controller input reuses it).
  2. **The launcher** (this doc, except installers and self-update): a portable download for
     testing.
  3. **The game directory's saves, slots and version stamps** (`saves.md`), and the launcher's
     Saves page for restoring backups.
  4. **Installers, the launcher's self-update, retiring the update scripts.**
  5. **Release v0.1.0** (CLAUDE.md, Releasing).

## The game directory

One folder holds everything the game and launcher keep, as `.minecraft` does. The owner chose the
plain name in the standard places:

- **Windows:** `%APPDATA%\Wings of Freedom\`
- **Linux and the Deck:** `~/.local/share/Wings of Freedom/` (`$XDG_DATA_HOME` if set)

```
Wings of Freedom/
  versions/
    v0.1.0/            a build as released: the exe, assets, and that build's tuning.txt
    v0.2.0-pre.3/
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
- Until step 3, versions keep `progress.txt` and `settings.txt` beside their exe, as today; step 3
  moves them into `saves/` and the game directory.

`launcher.txt`, `key = value` lines like the game's files:

| Key | Meaning |
|---|---|
| `show_test` | `0` or `1`: test builds shown in the list |
| `last_played` | the tag of the version Play starts |
| `fullscreen` | `0` or `1`, as the game's F11 |

## Look and window

- **The game's pixel style:** drawn at the game's 480 x 270 and scaled up in whole steps, with
  the game's 8 x 8 font, so it feels part of the game.
- **Window like the game's:** resizable, scaled in whole steps; F11 toggles fullscreen and is
  remembered; fullscreen by default on the Steam Deck.
- **Background art, palette and title:** Open questions (the owner's call). A picture of the
  launcher is made for the owner's approval before it's built, as for the dashboard.

Proposed layout, to be drawn as that picture:

```
+--------------------------------------------------------------+
| WINGS OF FREEDOM                               launcher 1.0.0 |
| UPDATE AVAILABLE: v0.2.0          [ INSTALL ]  [ NOT NOW ]    |
+------------------------+-------------------------------------+
| VERSIONS               | v0.1.0   stable   installed         |
|   v0.2.0      new      | released 2026-12-20                 |
| > v0.1.0      installed|                                     |
|   v0.2.0-pre.3  test   | release notes, scrolling            |
|                        | ...                                 |
| [x] SHOW TEST BUILDS   |                                     |
+------------------------+-------------------------------------+
| [ INSTALL ]  [ DELETE ]  [ SAVES ]          [  PLAY v0.1.0  ] |
+--------------------------------------------------------------+
```

## The version list

- **Stable releases** (tags `vX.Y.Z`) are always listed, newest first.
- **Test builds** (pre-releases, `vX.Y.Z-pre.N`) are listed too when **Show test builds** is on
  (off to start, remembered in `launcher.txt`), marked TEST.
- **Which builds:** from the launcher's first release on. Once save slots land (step 3), builds
  before them drop off the list. The cut-off is a tag set in the launcher's code.
- Each row shows the tag, stable or TEST, and **installed**, **new** (newer than anything
  installed) or nothing.
- **Installed versions are always listed:** even when older than the cut-off, gone from GitHub,
  or the launcher is offline (marked "not on GitHub" or "offline").
- The list comes from GitHub's releases API, read once when the launcher opens (one request; the
  repository is public, so no account), and is kept in `releases.json` so the launcher still shows
  the list and notes offline.

## Installing and deleting versions

- **Nothing is installed until you choose it:** select a version and press Install. A bar shows
  the download; the version is unpacked into `versions/<tag>.part/` and renamed to
  `versions/<tag>/` only once complete, so a failed or cancelled install leaves nothing behind.
- **Installed versions stay until you delete them.** Delete asks first ("Delete v0.1.0? Your saves
  are kept."), and isn't offered for a version that is running. Until step 3 the message says the
  version's own saves go with it.
- Only one download at a time.

## Release notes

- The selected version's notes, from its GitHub release, in a **scrollable panel** beside the
  list (mouse wheel, Page Up/Down, or the controller, below).
- The notes are Markdown: headings, bold and code marks are dropped and the text wrapped to the
  panel; characters the 8 x 8 font lacks are replaced by plain ones (an en dash by `-`).

## Play

- **Play starts the last played version** (`last_played`), until you pick another. Picking a
  version and pressing Play makes it the last played.
- **The launcher hides while the game runs** and comes back when the game closes. On the Deck in
  Game Mode, that hands the screen to the game and back.
- The game runs with its own folder as its working folder, so it finds its assets and
  `tuning.txt`.
- The game's console output goes to `logs/latest.txt` (the last 5 runs are kept, numbered).
- If the game closes with an error, the launcher says so when it comes back ("The game closed
  unexpectedly (code N)"), with a button that opens `logs/`.

## Updates on start

- When it opens, the launcher looks for a release **newer than every installed version**, in the
  channels shown: stable only, or stable and test with Show test builds on.
- If there is one, a banner offers it: **"Update available: v0.2.0"** with **Install** and **Not
  now**. Nothing is downloaded until you press Install.
- Install puts it beside the others (nothing is replaced) and makes it the version Play starts.
- Not now hides the banner until the launcher next opens.
- With nothing installed yet, the banner offers the newest version in the shown channels as
  "Install the game".

## The launcher updates itself (step 4)

- When it opens, before the main screen, the launcher checks the **newest stable release** for a
  newer launcher (test builds never update the launcher, even with Show test builds on).
- If there is one, it updates at once ("Updating the launcher to 1.0.1...") and restarts:
  - **installed just for you:** silently;
  - **installed for all users:** Windows asks for admin once, to install the update;
  - **Linux:** silently (it runs the new installer's `install.sh`).
- If the check or the download fails (offline, GitHub down), the launcher starts as it is and
  tries again next time.
- The launcher has **its own version number** (`LAUNCHER_VERSION`, from 1.0.0), separate from the
  game's, in its download names. It changes only when the launcher does.

## Controls

Keyboard, mouse and controller all work everywhere. Proposed (to match `controller.md` once it is
designed):

| Action | Keyboard | Mouse | Controller |
|---|---|---|---|
| Move in the list and buttons | arrows, Tab | point | D-pad, left stick |
| Choose / press | Enter | click | A |
| Back, close a question | Esc | | B |
| Scroll the notes | Page Up / Page Down | wheel | right stick |
| Show test builds | T | click the box | Y |
| Play | Enter on Play | click | Start |
| Fullscreen | F11 | | |

## Installers (step 4)

**Windows: a setup program** (`wings-of-freedom-launcher-<launcher version>-setup.exe`, made with
Inno Setup):

- **It asks: install for me only, or for all users.** For me only installs to
  `%LOCALAPPDATA%\Programs\Wings of Freedom Launcher` with no admin prompt; all users installs to
  Program Files, with an admin prompt.
- A Start menu entry, and a desktop shortcut if ticked.
- It's unsigned, so Windows SmartScreen warns on first run ("More info, Run anyway") until the
  installer is code-signed (Open questions).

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

- **Every release attaches the launcher** beside the two game downloads: in step 2 as portable
  downloads (`wings-of-freedom-launcher-<launcher version>-windows-x64.zip`, `-linux-x86_64.tar.gz`),
  from step 4 as the installers above.
- **The game knows its exact build:** the release workflow passes the full tag (`v0.2.0-pre.3`)
  into the build, so the title screen and save stamps can tell test builds apart (today every test
  build calls itself 0.1.0). Builds that aren't released (local, pull request test builds) call
  themselves `<VERSION>-dev`.
- **The update scripts are retired** in step 4: `tools/update-game.*` are deleted, builds stop
  shipping them, and the "Updating" line in the release notes points to the launcher.
- **Releases stay as they are otherwise:** test builds are tagged pre-releases, stable releases
  `vX.Y.Z` (CLAUDE.md, Releasing).

## Interactions

- **The game:** it learns its exact build tag (above) and shows it on the title screen
  (`saves.md`); otherwise it runs as today, from its own folder. It doesn't need the launcher to
  run.
- **Saves and settings** (`saves.md`): the launcher lists no slots; its Saves page (step 3)
  restores backups. `launcher.txt` is the launcher's own and separate from the game's
  `settings.txt`.
- **Controller support** (`controller.md`, step 1): the launcher's controller input reuses it.
- **The update scripts:** they keep working until step 4 retires them.
- **Releases:** the launcher has no releases of its own; it ships with the game's, so a launcher
  fix reaches players with the next release.
- **The release workflow** (`.github/workflows/release.yml`) and `tools/dev.sh build`: build and
  attach the launcher, pass the tag into the game build, and (step 4) make the installers.
- **The app icon** (#249): the launcher and its installers use the game's icon (proposed).

## How it's built

- **A second program in the repo:** `src/launcher/` (SDL front end) with a CMake target
  `WingsOfFreedomLauncher`, built by `tools/dev.sh build` and CI beside the game. It shares the
  game's drawing basics (pixel scaling, the font).
- **Logic in `src/core`** (no SDL or I/O, unit-tested):
  - **version tags:** reading and ordering them (`0.1.0-pre.72` < `0.1.0` < `0.2.0-pre.1` <
    `0.2.0`, `-dev` handled), shared with the save stamps;
  - **the release list:** reading GitHub's JSON (a small reader), stable and test filtering, the
    cut-off, picking the download for the platform;
  - **`launcher.txt`**, and cleaning the notes text for the panel.
- **Downloading and unpacking** use the `curl` and `tar` programs that come with Windows 10 and
  later and with SteamOS and other Linux systems, run through SDL's process functions. That keeps
  the code free of platform-specific parts and adds no libraries. (The alternative, linking libcurl
  and a TLS library statically, is much more build work.) The launcher checks they're there and
  says so if not.
- **Paths:** the game directory is SDL's per-user folder for "Wings of Freedom"; the platform
  (`SDL_GetPlatform`) picks the Windows or Linux download.
- **Starting the game:** SDL's process functions, with its own folder as the working folder,
  waiting for it to close.

## Edge cases

- **Offline, or GitHub unreachable:** installed versions are listed and playable; notes come from
  the last copy; a line says the launcher is offline; Install and updates are greyed out.
- **GitHub's limit** (60 unauthenticated requests an hour per network): the launcher makes one or
  two a start, so only many restarts in an hour reach it; it then behaves as offline.
- **No stable release yet** (before v0.1.0): the list is empty with Show test builds off, with a
  line saying so.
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
  launcher opens in the game's pixel style and lists stable releases. Show test builds adds test
  builds, from the cut-off on. Nothing is installed until Install; installs land in
  `versions/<tag>/`. Play hides the launcher and starts the game, and the launcher comes back when
  it closes. The last played version is remembered. Delete asks and removes the folder.
- **Linux and the Deck:** `install.sh` adds an app-menu entry. Everything above works. On the Deck
  in Game Mode, the launcher is fully usable with the controller.
- **Updates:** a newer build in the shown channels is offered on start, and Install puts it beside
  the others and selects it. A newer launcher in a stable release updates itself on start (just
  me: silently; all users: one admin prompt).
- **Offline:** installed versions play; nothing breaks.
- **Uninstall** asks about the game directory and keeps it by default.
- **Unit tests:** version ordering (stable, test, dev); reading a release list (filtering, cut-off,
  the platform's download, a missing one); `launcher.txt` round trip; notes cleanup (Markdown marks,
  characters, wrapping); "update available" (newer than every installed version, by channel).

## Open questions

1. **The launcher's name** (the owner's call): "Wings of Freedom Launcher" is a placeholder.
2. **Its look:** background art (the farmland with planes going over? a hangar? an airfield?),
   palette (the dashboard's olive and brass?), title. Then a picture to approve.
3. **Test-build numbering after v0.1.0:** toward the next milestone (`v0.2.0-pre.N`) or the next
   patch (`v0.1.1-pre.N`)?
4. **Proposed, to confirm:** Install from the update banner makes the new version the one Play
   starts; Not now hides the banner until next start; `logs/` keeps the last 5 runs; the controls
   table (until `controller.md`); the launcher uses the game's icon.
5. **Code signing** the Windows installer would remove the SmartScreen warning, but needs a paid
   certificate. Leave it out?
