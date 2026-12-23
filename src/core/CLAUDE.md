# src/core: the simulation

Rules for this directory, on top of the root CLAUDE.md.

- **No SDL and no I/O here.** The simulation lives in `src/core` and is all the tests link, so a
  host or headless server can run it for co-op later. The SDL3 front end is `src/game`.
- **The pure view maths lives here:** the projection (`core/iso.hpp`), the view fit
  (`core/view.hpp`), the depth scale (`core/view_xf.hpp`) and the camera (`core/camera.hpp`).
  The drawing that uses it is in `src/game`.
- **World and farmland coordinates differ.** The world is x east, y north, and the view looks
  north (`core/iso.hpp`); the farmland has its own axes at 45° to that, so its fields look
  isometric. Look up the ground under a world point with `farmland_of`, never with world x and y.
- **Ground generation is integer-only** (hashes, no floats), so a seed gives the same farmland on
  MSVC and GCC, as co-op clients will generate it themselves. The golden hash in
  `tests/test_ground.cpp` pins it on both. If you change the generator on purpose, update the hash
  in the same pull request and say why.
- **The sprite baker's thread calls these functions,** so anything it uses (the models,
  `core/raster`) stays pure: no shared mutable state, no SDL.
- **The synth is integer-only too** (`core/synth`, `core/sound_recipe`: no float, `sin`, `exp` or
  `pow`), and so are the samples the sound models make (`core/engine_model`, `engine_fault`,
  `gun_model`, `hit_model`, `blast_model`, `crash_model`, `flak_model`; which sound to play and how
  loud may use floats), so each is the same on MSVC and GCC; the golden hashes in their tests pin
  them. A deliberate change updates them in the same pull request and says why (`design/sound.md`).
- **SDL's audio thread calls the mixer** (`Mixer::mix`, `Mixer::play_out`, the models' voices, the
  synth's filters, `core/spsc_ring`): no memory allocation, no locks and no freeing on that path
  (#210, `src/game/CLAUDE.md`).
- **The hits', blasts', crashes' and flak's tables are built on worker threads** (`std::async`, a
  task for each table, or each calibre's hits), and whoever asked waits for them all. So what a table is built from
  (`core/shot_parts`, `core/blast_parts`, `core/synth`) stays pure: no shared mutable state.
