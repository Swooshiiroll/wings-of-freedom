# src/game: the SDL3 front end

Rules for this directory, on top of the root CLAUDE.md.

- **The front end never changes the simulation's state directly.** It turns the player's keys
  into per-tick input commands (`core/input.hpp`) and draws what `src/core` gives it.
- **Pixel-perfect view:** the world is drawn 1:1 in art pixels into a render target the size of the
  view, and shown at a whole-number scale (`core/view.hpp`). Never draw at a fractional scale.
- **Depth and pixel-perfect:** everything is sized by its depth from the player's plane
  (`core/view_xf.hpp`). The ground below is drawn at full size into its own target and shrunk
  smoothly (the one exception to pixel-perfect). Planes are never stretched: each size step is
  baked as pixel art, in the background, and only until it's ready is the nearest one stretched.
- **`std::thread` (the sprite baker) uses only the pure core functions;** SDL textures are made
  on the main thread. The one other worker is Join's host-name lookup (#388): `net::lookup` on a
  detached `std::thread` filling a promise (one at a time for each name), its address read back
  on the main thread once it's ready, never waited for, not even on quitting. (The sounds' tables
  are built on short-lived workers inside `src/core`, which their caller waits for.)
- **The audio callback (`game/audio`, #210, `design/sound.md`)** runs on SDL's audio thread: no
  memory allocation, no locks and no freeing in it, only pure core functions (`core/mixer`,
  `core/synth`). Commands reach it through `core/spsc_ring`; sample banks never change once
  handed over, and the main thread frees the ones it hands back. Tool modes (`--shot`, sheets,
  previews, `--sound-sheet`, `--ref-sheet`, `--sound-board --shot`) never open an audio device.
