# src/game: the SDL3 front end

Rules for this directory, on top of the root CLAUDE.md.

- **The front end never changes the simulation's state directly.** It turns the player's keys
  into per-tick input commands (`core/input.hpp`) and draws what `src/core` gives it.
- **Pixel-perfect view:** the world is drawn 1:1 in art pixels into a render target the size of the
  view, and shown at a whole-number scale (`core/view.hpp`). Never draw at a fractional scale.
- **Depth and pixel-perfect:** see the root CLAUDE.md. That rule moves here once the open pull
  request stack has landed, as it sits next to lines the stack still changes (#177).
- **`std::thread` (the sprite baker) uses only the pure core functions;** SDL textures are made
  on the main thread.
