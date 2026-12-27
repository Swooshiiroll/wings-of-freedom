# Co-op saves

Co-op Escalation's games become **saves the host keeps**, like singleplayer's save slots: a co-op
save has its own GAME RULES, fixed once its first battle flies (except Runway Usage, #481), and each player has their own
planes, fits, paint and points inside it. It replaces #361's planned step 2D (Banks Shared as a
purse split at a game's end) and changes how the game rules are fixed in both modes.

Status: **confirmed by the owner (2026-12-15); being built.** The owner's answers are written in,
the main session's proposals among them once the owner accepted them. Steps F1 (the saves, the
list, the lock, the best wave, the names in the lobby and LAN list) and F2 (the vault) are built.

Related: `bots_and_rules.md` (the game rules), `multiplayer.md` (Co-op Escalation,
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
    they're read-only for everyone, the host included, except Runway Usage and its sub-rows, which
    the host still changes between battles (#481; `bots_and_rules.md`, Changing Runway Usage later).
    Until then the host's page warns, in yellow under its title, as a slot's does before its first
    campaign run (owner, 2026-12-15).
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
- **The paint looks and bests** are earned under any rules, as points and planes are
  (Red-Settings, which stopped them under easier rules, was removed: owner 2026-12-18, #389).

## Banks

- **Individual** (owner): every landing's banked points go into the player's own data file for the
  save, as today's multiplayer saves bank.
- **Shared** (owner): the save keeps one **vault** (the owner's name for it, 2026-12-15):
  - every landing's banked points (after the bonuses) go into it, whatever the nation flown;
  - **anyone in the save spends it** in the Hangar (the lobby's or at base), on any nation's planes
    and fits; what they buy goes into their own data file;
  - it's **never split** (owner): it stays on the save for later sessions.
  - The host keeps it and checks every purchase from it, as it checks a save's today.
  - The Hangar shows **VAULT 1,234** where it shows POINTS (owner).
  - How (step F2): the copy of a save a player is sent shows the vault on every nation's tab, so
    the Hangar prices against it as it does against points; a purchase on one tab takes it down on
    every tab; the host replays the purchases and takes their total, across the tabs, from the
    vault (more than it holds is refused whole), and sends everyone their copy again.
  - A purchase the host refuses (a teammate spent the vault first) is undone in the buyer's Hangar,
    which says **INSUFFICIENT FUNDS** in red for 3 seconds, in its hint's place (the fitting
    screen's: in its key tips' place) (owner). The host's answer says it refused (protocol 10).
    Any refusal says it: in a game as made, the only ones are a purchase the points or vault no
    longer cover. Only the answer to the last change sent shows it, and closing the Hangar
    clears it.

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

  - Each row, on one line (owner): the name, its pilots (data files), its best wave, and when it
    was last played: `THURSDAY CREW   3 PILOTS  BEST WAVE 12  2026-12-14`.
  - A new save's suggested name is **Co-op 1**, Co-op 2 and so on (owner), typed over as a slot's.
  - A save from another version is treated as a slot is (owner): an older one warns, and is backed
    up whole (`mp_saves/backups/coop/<name>/`) before it opens; a newer one can't be opened.
  - The best wave is recorded whatever the rules: it's the save's history, not a look.
  - Host setup's IP list is the host's: its ADD PILOT lists the pilots of every co-op save.
  - Names follow the slot names' rules (1 to 24 characters, `saves.md`; owner).
  - DELETE asks for a second press, as the slot list's does; COPY copies everything: the rules and
    whether they're locked, the vault, the best wave, every data file (owner).
- **Host setup** stays as step 2C made it (the connection only).
- **The lobby** shows the save in its subtitle: `CO-OP ESCALATION - THURSDAY CREW - HOSTED BY
  KESTREL` (owner). GAME RULES is the host's to change until the save's first battle, then only Runway
  Usage is (#481); a change cancels everyone's Ready, as step 2C made it. Once they're fixed, the
  host's BACK says "Rules are locked, except Runway Usage. Back to the lobby."; a player's still says
  the host sets them.
- The LAN list shows the save's name beside the host's (owner); Join's saved servers (#388), which
  replace it for now, show it beside the server's name.
- **Bots** (`bots_and_rules.md`, #361 step 3; owner, 2026-12-15): a save keeps none, and the host
  fills seats with them afresh each session, locked rules or not. PILOTS counts players only: a
  bot has no data file and banks nothing (its kills pay the players by the Points rule).

## Today's multiplayer saves

- **Start fresh** (owner): today's one-per-player saves stay where they are (loose in
  `mp_saves/`), no longer read; co-op saves start empty.

## Singleplayer's rules, fixed too

- A save slot's GAME RULES are **changeable until its first campaign run takes off**, then
  read-only (owner), except Runway Usage (#481, above). **Training never locks them** (owner).
- **A slot from before the rules** (played already) gets the default rules, with Options' old
  Enemy Aim and Collisions, and they're **locked at once** (owner).
- The plane screen's RULES still opens the page once locked.

## Files (owner)

- Every multiplayer save is in `mp_saves/<game type>/` (owner, 2026-12-15): Co-op Escalation's are
  in `mp_saves/coop/`.
- `mp_saves/coop/<name>/save.txt`: the version and time last saved, the rules (`rules.*`, as a slot
  keeps them) and whether they're locked, the vault (Shared), the best wave.
- `mp_saves/coop/<name>/pilots/<key>.txt`: each player's data file, in today's multiplayer save
  format (name, key, last IP, nation tab, then the slot format).
- `mp_saves/backups/coop/<name>/`: a save's backup, whole, taken before an older version's save is
  opened (owner); outside `mp_saves/coop/`, so no save's name can be the backups' folder, as
  singleplayer's are in `saves/backups/`.
- A folder in `mp_saves/coop/` whose name a save couldn't have (too long, a character the game
  doesn't allow) isn't listed: its name would break the lobby's message.
- The one-per-player files from before co-op saves stay loose in `mp_saves/`, no longer read
  (owner).
- Test builds pre.21 and pre.22 kept co-op saves in `coop_saves/` and their backups in
  `coop_backups/`: the game moves them into `mp_saves/` once, at start (owner). A save whose name
  is taken there already stays where it was, and its backup with it.
- `multiplayer.txt` stops keeping the lobby's rules (`host.rules.*`, step 2C): the save keeps its
  own, and a new one starts on the defaults (owner).
- The developer's `--host` flies the co-op save `--coop NAME` ('Co-op 1' by default, made if it's
  new) on its rules (a new one's: the defaults), against the run's enemy; its battle starts at once,
  so they're fixed then (once hosting has opened). `--host --lobby` opens that save's lobby. As
  Host game's PLAY: an older version's save is backed up first, a newer one's refused.

## Landing it

- Steps 2A to 2C (#364, #365, #366) stay as they are, tested as v0.1.1-pre.17 to pre.19 (owner).
- Then a small pull request: singleplayer's rules fixed after the first campaign run.
- Then co-op saves, replacing step 2D (owner), in two stacked pull requests, each with its own test
  build:
  - **F1:** the list, the save files, the data files (Banks Individual as before), the rules' lock,
    the best wave, the save's name in the lobby and the LAN list.
  - **F2:** Banks Shared's vault: landings bank into it, anyone spends it, VAULT in the Hangar.

## Open questions

None: the owner answered the five proposals on 2026-12-15 (the list's rows, names and COPY and
DELETE, the save's name in the lobby and the LAN list, the vault's name, the files), and the
questions from building it the same day:

- The host's BACK hint on locked rules: "Rules are locked." (above; since #481 it adds "except Runway Usage").
- Under Shared the Hangar still says "NEED 900 MORE POINTS" (owner: keep it).
- A vault purchase the host refuses (a teammate spent it first) says "INSUFFICIENT FUNDS" (F2).
- Shared saves flown on pre.21, before the vault, banked into each pilot's points: left as they
  are (owner).
- The launcher's Saves page restores multiplayer backups too: a later launcher release (owner,
  #371).
