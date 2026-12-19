# Save slots and version stamps

Written from the owner's design rounds (2026-12-05). Issue: #257 (this doc and `launcher.md`).
It comes with the launcher: once several versions are installed side by side, saves move out of
each version's folder into the shared game directory, split into slots, and remember which version
wrote them. Built as step 1 of the launcher's order (`launcher.md`, Scope).

## Purpose

- **One campaign, every version:** progress follows you from version to version, because every
  version reads the same saves.
- **Several campaigns:** as many save slots as you like, each a named file.
- **No silent damage:** a save knows which version wrote it. An older save opened in a newer
  version is backed up before it's updated; a newer save can't be opened in an older version,
  which might lose what it doesn't know (a plane it hasn't got).

## Scope

- **In:** saves and settings in the game directory; named slot files; the slot list in the game;
  version stamps; the warning, the backup and the block; restoring a backup from the launcher.
- **Out:**
  - **Old saves:** everything saved up to now (`progress.txt` from builds up to the launcher) is
    obsolete; nothing is imported.
  - Cloud saves, sharing slots between players, per-slot settings.

## Where saves live

In the game directory (`launcher.md`): `%APPDATA%\Wings of Freedom\` on Windows,
`~/.local/share/Wings of Freedom/` on Linux and the Deck. The game finds it itself, so a game
started without the launcher uses the same saves.

| File | What it holds | Shared by |
|---|---|---|
| `saves/<name>.txt` | one slot: points, planes, their fits and paint looks (format 3, #290), for every nation | every version |
| `saves/backups/<name>.txt` | that slot's backup (below) | |
| `settings.txt` | options, key bindings, training choices, the nation tab | every slot and version |
| `multiplayer.txt` | your pilot name and secret key, Host setup as last left (its game rules are each co-op save's now; older files' `host.rules.*` are read, not written, #361), the last address typed on Join (`multiplayer.md`, #338) | every version |
| `servers.txt` | Join's saved servers, in their order: an address and a name each (`multiplayer.md`, #388) | every version |
| `mp_saves/coop/<name>/save.txt` | as a host: a co-op save, its rules and whether they're fixed, its vault and best wave (`coop_saves.md`, #361) | every version |
| `mp_saves/coop/<name>/pilots/<key>.txt` | as a host: each player's data file in that co-op save (name, key, last IP, nation tab, then the slot format), yours too | every version |
| `mp_saves/backups/coop/<name>/` | a co-op save's backup, whole, taken before an older version's save is opened (`coop_saves.md`; test builds pre.21 and pre.22 kept co-op saves in `coop_saves/` and their backups in `coop_backups/`: the game moves the saves to `mp_saves/coop/` once, and the backups here) | every version |
| `mp_saves/<key>.txt` | before co-op saves, loose in `mp_saves/`: each player's one multiplayer save (`multiplayer.md`, #338); left in place, no longer read (owner) | |
| `versions/<tag>/tuning.txt` | gameplay numbers | that version only (its format changes) |

- **Settings are copied once:** when the game directory has no `settings.txt` and there is one
  beside the game's exe (an old install), the game copies it in, once. Launcher-installed versions
  have none beside them, so they start with the defaults (Open questions).
- **Shots and sheets** (`--shot` and the like) never read or write slots, as they don't read
  progress today.

## Slots

- **As many as you like**, each a plain text file you can open, read and edit: `saves/<name>.txt`,
  where the file name is the slot's name.
- **A slot holds progress only:** banked points, owned planes and fitted upgrades, for each nation
  (today's `progress.txt`). Options and keys stay shared in `settings.txt`. (#361: a slot also
  keeps its game rules, owner, 2026-12-14; `bots_and_rules.md`.)
- **The format:** today's `key = value` lines, plus:
  - `version = 0.1.1-pre.3`: the version that last saved it;
  - `saved = 2026-12-05 14:32`: when (local time);
  - `rules.style = mixed` and the like: its game rules, one line a rule (#361,
    `bots_and_rules.md`). A slot without them is from before the rules, and its rules are fixed at
    once;
  - `rules.locked = yes|no`: fixed since its first campaign run (`coop_saves.md`); rules without
    this line (written by v0.1.1-pre.18 or pre.19) count as fixed.
- **Names** (proposed): 1 to 24 characters of letters, digits, spaces and `- _ ' ( ) . !`; not
  starting or ending with a space or dot; no two the same ignoring case (Windows can't tell them
  apart); and not a name Windows reserves (CON, PRN, AUX, NUL, COM1-9, LPT1-9).

## The slot list

```
TITLE ──► Singleplayer ──► SLOT LIST ──► SINGLEPLAYER MENU ──► Campaign, Training, Hangar
```

**Singleplayer** on the title screen opens the slot list (#310, `menus.md`). Everything after it
happens inside the save chosen: the campaign, Training (which earns and loses nothing, and changes
nothing in the save) and the Hangar. Options doesn't need a slot.

Each row shows, as the owner chose:

- the **name**;
- the **version** that last saved it, marked **older** or **NEWER** when it isn't this version;
- when it was **last played**;
- the banked **points** for each nation.

```
SAVE SLOTS                                  v0.2.0
  My campaign      v0.2.0         2026-12-05 14:32   US 4,500  DE 1,200  UK 0
  Hardcore UK      v0.1.0 older   2026-11-30 21:10   US 0      DE 0      UK 9,000
  Test             v0.2.1 NEWER   2026-12-07 10:02   US 300    DE 0      UK 0
  + NEW SLOT

      [ PLAY ]  [ RENAME ]  [ COPY ]  [ DELETE ]  [ BACK ]   (grey until a slot is lit; BACK always live)
```

- **Order** (proposed): last played first. **Nothing is lit when the list opens** (owner,
  2026-12-09), each time: the slot played last is at the top, but it has to be picked, also when
  you come back from the campaign modes. The slot a rename or copy made, or one a failed action was
  about, is lit afterwards; after a delete, nothing is.
- **Buttons:** Play, Rename, Copy and Delete, **grey until a slot is lit** (Play, Rename and Copy
  also stay grey for a slot that can't be read; + NEW SLOT isn't a save, so they're grey on it).
  There is no New button, since the + NEW SLOT row makes a slot. **Back** (always live) and **Esc**
  return to the title (Back was taken away on 2026-12-09 and put back on 2026-12-11, owner).
- **Choose a slot** to go on to the campaign modes, as Campaign does today.
- **New slot:** the + NEW SLOT row asks for a name, offering "Campaign 1" (or the next free
  number), proposed; then goes on with an empty slot.
- **Rename**, **Copy** (makes "<name> (copy)", then asks for a name), **Delete** (asks first:
  "Delete My campaign? This can't be undone."). Deleting a slot deletes its backup too (proposed).
- **Controls:** Up/Down pick a row (from nothing, Down lights the first slot and Up + NEW SLOT),
  Left/Right a button, Enter presses it. **The mouse** (owner, 2026-12-11): its first move clears
  what the keys lit, a slot lights only when clicked, a button only while the pointer is on it,
  and a double click on a slot plays it (any key gives the keys their lit button back). No
  **letter shortcuts for the buttons** (N, R, C, Delete were taken away, with the
  hint line, owner, 2026-12-09); W/A/S/D move as in the other menus. Names are typed with the
  keyboard, or with the on-screen keyboard from controller support (`controller.md`).
- **Reset progress** on the plane screen resets the current slot.
- **Empty list:** just + NEW SLOT.

## Versions

Every save records the version that wrote it. The game compares that with its own version when you
choose a slot:

| The slot was saved by | The game does |
|---|---|
| this version | opens it |
| an **older** version | warns, backs the slot up, and opens it on Play |
| another build of **the same stable** (v0.1.0, v0.1.0-1, v0.1.0-2: a stable and its fixes, #386) | warns, backs the slot up, and opens it on Play, older or newer (owner, 2026-12-18) |
| a **newer** version | **blocks it** (owner, 2026-12-05) |
| no version (made by hand) | treats it as older |

- **The warning** (older): "My campaign was saved by v0.1.0, an older version. It will be updated
  to v0.2.0; a backup of it is kept." with **Play** and **Back**.
- **The warning** (the same stable): "My campaign was saved by v0.1.0-1, another build of v0.1.0.
  A backup is kept before it opens." with **Play** and **Back**. The list marks the slot `older`,
  or `newer` (amber, not the blocked NEWER) when it's a later fix. Co-op and multiplayer saves
  follow the same rule. v0.1.0 itself can't read a fix's number: it takes a fix's save as one with
  no version, which warns and keeps a backup the same way.
- **The block** (newer): "My campaign was saved by v0.2.1, newer than this version (v0.2.0). Play
  it in v0.2.1 or later." with **Back** only. Nothing is written to the slot.
- **The warnings are in the game only**, not the launcher (owner).
- **Ordering:** `0.1.0` < `0.1.0-1` < `0.1.1-pre.1` < `0.1.1-pre.2` < `0.2.0` < `0.2.1` (shared with the
  launcher, `launcher.md`, How it's built).
- **Builds that aren't released** (local builds, pull request test builds) call themselves
  `<VERSION>-dev`. Proposed: they warn but are never blocked, so a test build can open real slots.
  A slot one of them saved never counts as newer either (built in #268): a dev build's version
  says nothing about which release it was built after, so released versions open it with the
  older warning, and its backup.
- The title screen shows the game's full version (`v0.1.1-pre.3`), in its bottom left corner.
  Release builds take it from their tag (the release workflow passes it to CMake as
  `WOF_BUILD_TAG`).

## Backups

- **One backup per slot:** `saves/backups/<name>.txt`, the slot as it was when it was loaded by a
  different version. The owner chose "just the save being loaded": each version change replaces it.
- **Made** when you press Play on the older-version warning, before anything is written.
- **Restored from the launcher:** its **Saves** page (step 2) lists the slots that have a backup,
  with the backup's version and date. **Restore** asks first, then swaps the slot and its backup
  (proposed), so a mistaken restore can be undone by restoring again.
- **Renaming a slot** renames its backup with it.

## Interactions

- **`progress.txt` beside the exe** is no longer read or written: replaced by slots.
- **The aircraft tree and the hangar** (`aircraft_tree.md`, `aircraft_roster.md`): unchanged,
  they read and write the chosen slot instead of `progress.txt`.
- **The secret plane** stays session-only: never in a slot.
- **The nation tab** stays remembered in `settings.txt`, so it's shared by every slot.
- **Training** reads the slot it's in (its planes, bought fits and paint looks, #310) and writes
  nothing to it.
- **The launcher:** lists no slots (the slot list is in the game); its Saves page restores backups.
- **Older builds** (before slots) aren't listed by the launcher, and their saves are obsolete.
- **Other docs** updated when slots are built: `menus.md` (the slot list in the title flow) and
  `aircraft_tree.md` (progress in a slot, not `progress.txt` beside the game).

## Edge cases

- **A slot file can't be read** (broken by hand): its row says "can't read"; it can only be
  deleted, or fixed in a text editor.
- **Bad or unknown values** in a slot: read as today (bad values fall back to defaults); unknown
  keys are dropped on the next save.
- **A slot changed outside the game while it's open** (in a text editor): the game's next save
  wins.
- **Two copies of the game at once:** not handled. The launcher only starts one, but a second
  started by hand could overwrite the first's saves.
- **The game directory can't be created or written:** the game says so and carries on without
  saving, naming the folder.
- **A name that's taken or not allowed:** refused with the reason, and the name stays editable.
- **A backup with no slot** (the slot deleted outside the game): listed in the launcher's Saves page,
  where Restore brings the slot back.

## Acceptance

- New slots can be made, named, renamed, copied and deleted, with no limit on their number; each
  is `saves/<name>.txt`, readable in a text editor.
- Rows show the name, version (with older and NEWER marks), last played and points per nation.
- A slot from this version opens straight away. An older one warns, keeps a backup, and opens
  updated. A newer one is blocked and left untouched.
- The launcher's Saves page restores a backup, and restoring again undoes it.
- Settings are shared by every slot and version; `tuning.txt` stays with each version.
- A game started without the launcher uses the same slots.
- **Unit tests:** slot name rules; reading and writing the `version` and `saved` lines; the
  open, warn or block decision for same, older, newer, missing and dev versions; the backup swap;
  copy-once of `settings.txt`.

## Open questions

None left. On 2026-12-07 the owner confirmed the doc as written, including settings copied once
only from beside the exe and every detail marked proposed. Until controller support comes, names
are typed with the keyboard.
