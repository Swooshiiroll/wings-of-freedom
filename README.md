# Wings of Freedom

A pixel-art isometric air-combat game: fly strike missions behind enemy lines, solo or in co-op.

## Getting the latest build

Install **Wings of Freedom Launcher** from the
[Latest release](https://github.com/Swooshiiroll/wings-of-freedom/releases/latest), which is
always the launcher's (`launcher-vX.Y.Z`; its changes are in `LAUNCHER_CHANGELOG.md`). It lists the
game's versions, installs the ones you choose side by side, shows their notes and plays them; it
offers newer builds when it opens, and keeps itself up to date.

- **Windows:** `wings-of-freedom-launcher-<version>-setup.exe`. It asks whether to install for you
  only or for everyone, and adds a Start menu entry. Uninstall it from Windows' apps list.
- **Linux / Steam Deck:** unpack `wings-of-freedom-launcher-<version>-linux-x86_64.tar.gz` and run
  `./install.sh` (no root; it needs `curl` and `tar`). It's then in the applications menu; on the
  Deck add it to Steam from there to play in Game Mode. `uninstall.sh` beside it takes it away.

Saves and installed versions live in the game directory (`%APPDATA%\Wings of Freedom\` or
`~/.local/share/Wings of Freedom/`), shared by every version. The game's own downloads are still on
each of the game's releases (`vX.Y.Z`, test builds `vX.Y.Z-pre.N`), to unpack and run by hand.

## Development

How work is planned, built, tested and released: [workflow page](https://claude.ai/artifact/TvBohXytmXAzz5gBharuo3) and `CLAUDE.md`.
Board: https://github.com/users/Swooshiiroll/projects/5

```sh
tools/dev.sh setup   # once
tools/dev.sh check
tools/dev.sh test
tools/dev.sh build
```

Needs CMake 3.28+, a C++20 compiler and clang-format 22.1.3. Linux packages:
`sudo tools/linux-deps.sh`. The first `setup` downloads SDL3 and doctest (pinned by SHA256).
