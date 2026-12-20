# Wings of Freedom Launcher changelog

The launcher's own changes. It is released apart from the game, as `launcher-vX.Y.Z`
(design/launcher.md, The launcher's own releases). Each pull request that changes the launcher adds
a line under Unreleased. A release moves them under its version, with `LAUNCHER_VERSION` set to
match (see CLAUDE.md, "Releasing the launcher"). The game's changes are in CHANGELOG.md.

**Installing:** the setup on Windows (`wings-of-freedom-launcher-<v>-setup.exe`), or `install.sh`
in the tar.gz on Linux and the Steam Deck. Both are on the repository's Latest release. Once
installed, the launcher updates itself.

## [Unreleased]

## [1.0.6] - 2026-12-19

- **The big button reads INSTALL for a version that isn't installed** (#412): pick one in the
  list and the button at the bottom right says `INSTALL <version>` and installs it, instead of
  launching the last played version. Once it's installed, it reads LAUNCH again. Enter on a
  version goes to that button either way.

## [1.0.5] - 2026-12-18

- **Three release types: STABLE, FIX and TEST** (#386): every version is marked STABLE (green),
  FIX (blue: fixes to a stable, `v0.1.0-1`) or TEST (amber). Three boxes under the list,
  `[x] STABLE  [ ] FIX  [ ] TEST`, pick which are listed: S, F and T, a click, or Down from the
  list and Enter. STABLE starts ticked; SHOW TEST BUILDS's choice carries over to TEST. The update
  on offer is the newest ticked STABLE or FIX, never a test build, and never older than a test
  build that's all you have installed.
- **The whole release list** (#386): GitHub's list is read 100 at a time, up to 1,000 releases,
  so older versions no longer fall off the end.

## [1.0.4] - 2026-12-12

- **A short change log in the notes panel** (#313): the panel shows a version's short change log,
  with a link at the bottom to its release notes on GitHub (click it, or Enter with the notes
  focused). Builds from before the change log show their notes whole.

## [1.0.3] - 2026-12-07

- **A larger icon in the header** (#278): the 32 x 32 app icon, as on the splash, with the title
  beside it.
- **Buttons light only under the mouse** (#278): moving the mouse off a button unlights it, instead
  of leaving it lit. A key shows where the keys are again.
- **"LAUNCH v0.1.0-pre.81"** (#278) on the big button, instead of "PLAY ...".

## [1.0.2] - 2026-12-07

- **Checks for its update before opening** (#276): an installed launcher first opens a small
  splash, "CHECKING FOR UPDATES...". A newer launcher is downloaded with a progress bar and
  installed straight away, then the launcher starts again. SKIP (or Esc, or closing the splash)
  opens this one just this time, until the installer runs. If GitHub can't be reached, or gives no
  answer within 10 seconds, it opens as it is and checks again next start. A portable copy has no
  splash. This replaces 1.0.1's update from the main screen.

## [1.0.1]

- **Released on its own** (#274): `launcher-vX.Y.Z` tags, always GitHub's Latest release. An
  installed launcher updates itself from it. Game releases no longer carry the launcher.
- **Moving from 1.0.0:** a launcher 1.0.0 from game test builds pre.78 to pre.80 can't see these
  releases. Install this one over it once; settings, `launcher.txt` and the game directory are kept.
- **The version list** shows game builds from v0.1.0-pre.77, the first with save slots, on
  (before, it showed releases that carried the launcher).
- **Smaller text** (#270): a size smaller than the game's (3x at 1080p, 4x at 1440p), still sharp
  and following the window.
  - Ctrl + / Ctrl - (or Ctrl and the mouse wheel) change it, and it's remembered.
  - Ctrl 0 resets it.
- **Fixed** (#270): a version's heading no longer runs into NOT INSTALLED on a narrow window, and
  the list's "more below" mark no longer covers SHOW TEST BUILDS (T).

## [1.0.0] - 2026-12-07

Carried by the game's test builds v0.1.0-pre.78 to pre.80, before the launcher had releases of
its own.

- **Wings of Freedom Launcher** (#269), a second program beside the game, in its pixel style:
  - lists the releases (test builds with Show test builds);
  - installs the ones you choose side by side in the game directory's `versions/`, and deletes
    them;
  - shows their notes;
  - plays one, hiding itself until the game closes (the game's output goes in `logs/`, the last 5
    runs kept);
  - offers a newer build on start, and works offline from the last list it read;
  - its Saves page restores a slot's backup.
- **Installers** (#270):
  - a Windows setup, for you only or for everyone, with a Start menu entry;
  - `install.sh` / `uninstall.sh` in the Linux tar.gz (the applications menu, no root).

  Uninstalling asks whether the game directory goes too; it's kept unless you say so. Both are
  signed "Anode Softworks" on Windows.
- **A windowed program** (#270): no console window, and none for the game it starts.
- **It updates itself** (#270): an installed launcher updates itself when it opens.
