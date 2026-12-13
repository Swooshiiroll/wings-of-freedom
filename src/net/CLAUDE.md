# src/net: multiplayer's network

Rules for this directory, on top of the root CLAUDE.md (design/multiplayer.md, The network).

- **No SDL here.** The game and the server program (phase 4) both link it. The messages' bytes
  are written and read in `src/core/net_msg.*`, with no I/O, so the tests pin them; this directory
  only moves them.
- **ENet is the only socket code in the game.** It brings its own Windows and Linux layers, so
  there are still no platform `#ifdef`s in `src/`.
- **Everything runs on the main thread:** `service()` is called once a frame and never waits.
- **Keys:** a player's secret seed never leaves their game. A host sees only the public key and a
  signature over its own nonce (`crypto.*`, Monocypher). Passwords cross only as a hash with the
  host's nonce.
