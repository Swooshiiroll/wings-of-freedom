# src/net: multiplayer's network

Rules for this directory, on top of the root CLAUDE.md (design/multiplayer.md, The network).

- **No SDL here.** The game and the server program (phase 4) both link it. The messages' bytes
  are written and read in `src/core/net_msg.*`, with no I/O, so the tests pin them; this directory
  only moves them.
- **ENet is the only socket code in the game.** It brings its own Windows and Linux layers, so
  there are still no platform `#ifdef`s in `src/`.
- **Everything runs on the main thread:** `service()` is called once a frame and never waits.
  The one exception is `lookup()` (a saved server's host name, #388), which waits on DNS: the game
  calls it on a worker thread, and asks the address it gives.
- **Keys:** a player's secret seed never leaves their game. A host sees only the public key and a
  signature over the join's record (`crypto.*`, Monocypher). Passwords cross only as a hash with
  the host's nonce, and sealed.
- **Every packet after the handshake is sealed** (`Sealer`, design/multiplayer.md, The secure
  connection): never send or read one raw past the Challenge. Only the Hello, the Challenge, a
  refusal at the Hello and the status question and answer (the saved servers' and the LAN list's)
  go open. One-time keys and session keys are wiped
  (`forget`) once used.
