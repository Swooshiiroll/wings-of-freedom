# Co-op saves

Co-op Escalation's games become **saves the host keeps**, like singleplayer's save slots: a co-op
save has its own GAME RULES, fixed once its first battle flies, and each player has their own
planes, fits, paint and points inside it. It replaces #361's planned step 2D (Banks Shared as a
purse split at a game's end) and changes how the game rules are fixed in both modes.

Status: **spec, for the owner's confirmation.** The owner's answers (2026-12-15) are written in;
the points marked *Proposed* are the main session's suggestions for what wasn't decided, gathered
in Open questions.

Related: `bots_and_rules.md` (the game rules, Red-Settings), `multiplayer.md` (Co-op Escalation,
the lobby, saves on the host), `saves.md` (singleplayer slots), `menus.md`.

## Why

The owner (2026-12-15): it makes more sense for the lobby to set the rules, get the planes and
start the game, with the rules fixed for the save, than to build a new lobby style. A shared bank
then keeps its points on the save, and with Individual each player's points are kept in their own
data file for the save.

## The co-op save

- **A save the host keeps** (owner): made in the lobby's first session with its GAME RULES, and
  continued in later sessions with the same group, or anyone else (below).
- **Battles:** each battle starts fresh at wave 1, as today (owner). The save remembers its **best
  wave cleared**: the highest wave the team cleared in any of its battles (owner).
- **Its rules** (owner):
  - a new save starts on the **default** rules;
  - the host changes them in the lobby **until the save's first battle takes off**; from then on
    they're read-only for everyone, the host included (the page shows them as a player's does).
- **Who plays in it:** **anyone** (owner). A player joining a save for the first time gets a new
  data file in it.

## Each player's data file

- Each player has a **data file inside each co-op save** (owner): their planes, fits, paint looks
  and, under Banks Individual, their points. Planes bought in one save are that save's only, as a
  singleplayer slot's are.
- **A new player** in a save starts as a new singleplayer slot does (owner): no points, their
  nation's first plane.
- **Known as today's multiplayer saves are:** by key, or by name from the same IP (a lost key's
  path, the lobby's SAVE button), within that save.
- **Red-Settings** as today: a save whose rules are red earns no paint looks or bests for anyone in
  it; points and planes as usual.

## Banks

- **Individual** (owner): every landing's banked points go into the player's own data file for the
  save, as today's multiplayer saves bank.
- **Shared** (owner): the save keeps one **purse**:
  - every landing's banked points (after the bonuses) go into it, whatever the nation flown;
  - **anyone in the save spends it** in the Hangar (the lobby's or at base), on any nation's planes
    and fits; what they buy goes into their own data file;
  - it's **never split** (owner): it stays on the save for later sessions.
  - The host keeps it and checks every purchase from it, as it checks a save's today.
  - *Proposed:* the Hangar shows **PURSE 1,234** where it shows POINTS.

## Hosting

- **Multiplayer > Host game** opens a **CO-OP SAVES** list, as Campaign's slot list (owner): the
  saves (the last played first), **+ NEW SAVE**, and **PLAY, RENAME, COPY, DELETE, BACK**. PLAY (or
  a new save once named) goes on to Host setup, then the lobby.

  ```
  MULTIPLAYER > HOST GAME
    CO-OP SAVES
    > THURSDAY CREW    3 PILOTS
      RAID NIGHT       5 PILOTS
      + NEW SAVE
    [PLAY] [RENAME] [COPY] [DELETE] [BACK]
    -> Host setup -> Lobby
  ```

  - *Proposed* columns: the name, its pilots (data files), its best wave, and when it was last
    played, as the slot list shows the version and date.
  - *Proposed:* names follow the slot names' rules (1 to 24 characters, `saves.md`).
  - *Proposed:* DELETE asks for a second press, as the slot list's does; COPY copies everything
    (rules and whether they're locked, the purse, the best wave, every data file).
- **Host setup** stays as step 2C made it (the connection only).
- **The lobby** shows the save: *Proposed* subtitle `CO-OP ESCALATION - THURSDAY CREW - HOSTED BY
  KESTREL`. GAME RULES is the host's to change until the save's first battle, then read-only for
  all; a change before then cancels everyone's Ready, as step 2C made it.
- *Proposed:* the LAN list shows the save's name beside the host's.

## Today's multiplayer saves

- **Start fresh** (owner): today's one-per-player saves (`mp_saves/`) are kept aside in a backup
  folder and not read; co-op saves start empty.

## Singleplayer's rules, fixed too

- A save slot's GAME RULES are **changeable until its first campaign run takes off**, then
  read-only (owner). **Training never locks them** (owner).
- **A slot from before the rules** (played already) gets the default rules, with Options' old
  Enemy Aim and Collisions, and they're **locked at once** (owner).
- The plane screen's RULES still opens the page: read-only once locked.

## Files (*Proposed*)

- `coop_saves/<name>/save.txt`: the version and time last saved, the rules (`rules.*`, as a slot
  keeps them) and whether they're locked, the purse (Shared), the best wave.
- `coop_saves/<name>/pilots/<key>.txt`: each player's data file, in today's multiplayer save format
  (name, key, last IP, nation tab, then the slot format).
- `mp_saves/` is renamed `mp_saves_old/` once, the first time this version hosts.
- `multiplayer.txt` stops keeping the lobby's rules (`host.rules.*`, step 2C): the save keeps its
  own, and a new one starts on the defaults (owner).

## Landing it

- Steps 2A to 2C (#364, #365, #366) stay as they are, tested as v0.1.1-pre.17 to pre.19 (owner).
- Then a small pull request: singleplayer's rules fixed after the first campaign run.
- Then co-op saves, replacing step 2D (owner): the list, the save files, the data files, Banks
  Individual and Shared, the rules' lock, the best wave.

## Open questions

The *Proposed* points above, for the owner:

1. The co-op saves list's columns (name, pilots, best wave, last played).
2. Save names by the slot names' rules; DELETE asking twice; COPY copying everything.
3. The Hangar's **PURSE** label under Shared.
4. The lobby's subtitle with the save's name, and the LAN list showing it.
5. The file layout, `mp_saves/` renamed `mp_saves_old/`, and `multiplayer.txt` dropping
   `host.rules.*`.
