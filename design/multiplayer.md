# Multiplayer: co-op, versus and squadrons

Issue #336. Written from the owner's 16 design rounds of 2026-12-12. It replaces the plan in
`game.md` (Multiplayer: "v0.4 Co-op", friendly fire, direct IP or a hosted server, later one
monitor per player), which now points here. Numbers are **(start)** values, set in `tuning.txt`
and changed by playtest. Anything marked **(proposed)** is a suggestion for the owner to confirm
with this spec. Anything still to decide is in Open questions; nothing there is built until it's
answered.

## Purpose

Fly Wings of Freedom with friends: hold off the waves together, dogfight each other, or fight
squadron against squadron with AI pilots in the empty seats.

- Up to **8 players** in one game.
- Windows and Linux players in the same game.
- Progress of its own: a **multiplayer save** for each player, apart from their singleplayer
  slots.

## Scope

- **In:**
  - three modes: **Co-op Escalation**, **Versus free-for-all** and **Squadrons**;
  - ways to connect: direct IP, a LAN list, a server program, and players on the same PC;
  - multiplayer saves;
  - the lobby;
  - the scoreboard, text chat, a quick-message wheel and voice chat;
  - the host's powers.
- **Out:**
  - Co-op Training: the practice range stays singleplayer.
  - Split screen: same-PC players get a monitor each.
  - Steam (invites, a store page): only if the game is marketed later (`game.md`).
  - Moving a game to another host when the host leaves.
- **Phases** (owner, 2026-12-12; each one or more pull requests with test builds):
  1. **The network base and Co-op Escalation:** direct IP, the LAN list, the lobby, names and
     keys, multiplayer saves, the version check, password, kick and ban, the scoreboard.
  2. **Communication:** text chat, the quick-message wheel, mute, and voice chat.
  3. **The other modes:** Versus free-for-all, then Squadrons.
  4. **The server program**, then same-PC play (Open questions 8).
- **Milestone:** v0.1 Fly and fight (owner). The phases ship in v0.1.x builds as they land.

## The modes

**The versus modes** below means Versus free-for-all and Squadrons together.

### Co-op Escalation (phase 1)

The singleplayer Escalation (`flight.md`, Waves; `base.md`), flown together against the AI.

- **Nations:** any mix. Each player flies a plane of their own nation, and the host picks the
  enemy's nation (Open questions 16 and 17).
- **The battle never pauses** for a landing. (proposed) The Esc menu doesn't pause it either.
- **Landing:** crossing the south edge lands you, as in singleplayer, with full service and the
  shop (`base.md`). The battle goes on, and after **30 s** at base (`mp.base_s`) you're put back in
  the air, taking off as `base.md` describes.
- **One runway for the team:** it closes for **2 minutes** after **anyone's** take-off, with
  `base.md`'s 30 s added for each bomber that reaches the base. While it's closed, nobody can
  land. (Whether respawns and late joiners' take-offs close it too: Open questions 14.)
- **SOS:** one per wave **for the whole team**. Any player can call it (hold P, 1 s) while the
  runway is closed and the team's SOS is unused. It opens the runway, and the escort covers
  everyone (`base.md`, The escort). Whose landing then counts as the SOS landing is Open
  questions 15.
- **Next wave:** when the next wave is offered (`flight.md`, Waves), it comes only when **every
  player flying** has asked for it.
  - Keyboard: **N**.
  - Pad: L3 is the wheel in multiplayer, so the vote is in the pause menu. Singleplayer keeps
    L3 = Next wave.
  - (proposed) The offer on the message strip counts the votes: NEXT WAVE 2/3.
- **Shot down:** you **respawn after 10 s** (`mp.respawn_s`), taking off from base as after a
  landing. Meanwhile the view **follows a teammate's plane**, Left and Right to switch, with the
  countdown on screen. What you earned since your last landing is lost, as in singleplayer.
- **Joining a game already flying:** you join when the current wave is cleared, and take off in
  the break before the next one.
- **The game ends when every player is down at once** (all waiting to respawn), or when the host
  quits. A player can leave at any time, keeping what they've banked.
- **Points:** each player's own. (proposed) They're banked at each landing into the player's
  multiplayer save, with `base.md`'s damage tiers and wave bonus, as in singleplayer. Kills belong
  to whoever shot the plane down, as now.
- **Friendly fire:** a lobby setting, **on** by default. On, your rounds, bombs and blasts hit
  teammates, and teammates **collide**. Off, they pass through each other, as the escort does
  today. The same setting covers both (owner). How it sits beside the game's own Mid-air
  collisions option is Open questions 22.
- **Teamkills:** a lobby setting: no penalty, or a penalty (Open questions 9).

### Versus free-for-all (phase 3)

Every player for themselves.

- **Winning:** the host picks the rule in the lobby:
  - the **most kills in a set time**; or
  - the **first to a set number of kills**.
- **Shot down:** you respawn after **10 s**.
- **Taking off:** from a **random side** of the map at each take-off. (Landing: Open questions 19.)
- **Planes:** the host's limits (below).

### Squadrons (phase 3)

Team against team (the owner's mode). The pre-game menu sets the number of squadrons, how many
planes each squadron has, and the teams.

- **Squadrons:** 2 to 4. A squadron can be all players, all AI pilots, or a mix. Players can all
  fit into one squadron (replacing its AI pilots) against AI squadrons, or split between several.
- **Planes per squadron** (owner):

  | Squadrons | Planes each, at most |
  |---|---|
  | 2 | 8 |
  | 3 | 5 |
  | 4 | 4 |

- **Seats** without a player are flown by **AI pilots** (the enemy pilots of `flight.md`, flying
  for the squadron's side).
- **Teams:** the host groups squadrons into teams, or leaves each squadron on its own: with 4
  squadrons, two against two or three against one; with 3, two against one.
- **Sides:** each squadron has **a side** (an edge) of the map. You take off, respawn and land
  there.
- **At your side:** landing gives full service, the shop, and a **change of plane**, for 30 s, as
  at the Co-op base. (The runway at a side: Open questions 19.)
- **Winning:** the host picks, as in free-for-all: the most kills in a set time, or the first team
  to a set number of kills.
- **Shot down:** you respawn after **10 s**.
- **Joining late:** a player who joins during the game takes over an AI pilot's seat in their
  squadron, at that plane's next respawn.
- **A player who drops out** is replaced by an AI pilot.
- **Friendly fire and teamkills:** the same lobby settings as Co-op, for teammates.

### Planes in the versus modes

- The host sets a **lowest and highest rank** of plane (Open questions 1).
- The host can also **allow or deny single planes**.
- Whether they come from your multiplayer save is Open questions 5.

## Players, names and saves

- **Your name:** asked the first time you open Multiplayer; changed later in Options.
- **Your key:** on first opening, the game makes a **secret key**.
  - It's kept with your name in the game directory, as `multiplayer.txt` (proposed).
  - (proposed) It's a key pair: a host only ever gets the public half, and you prove you hold the
    secret half when you join. So no host can use what it holds to be you on another host.
- **Telling players apart:** a host knows you by your **name, your IP address and your key**,
  "for redundancy" (owner). What the IP decides is Open questions 2.
- **Multiplayer saves live on the host** (the server program, or a player's PC when they host).
  - The host keeps one save for each player who has played there, in its game directory under
    `mp_saves/` (proposed).
  - Each save also records the name, the public key and the last IP.
  - So a player's multiplayer progress is per host: a new host means a new save.
- **A new multiplayer save** starts like a new singleplayer slot: each nation's first fighter,
  its factory fits, no points.
- **Format:** the slot format (`saves.md`), stamped with the version that wrote it.
  - (proposed) A newer version backs up and updates a host's multiplayer saves, as it does slots.
  - (proposed) Names follow the slot-name rules (`saves.md`, Slots).
  - When built, `saves.md`'s table of game-directory files gains `multiplayer.txt` and
    `mp_saves/`.
- **Banking:** saved on the host at each landing, as singleplayer slots are.
- **The host's own multiplayer save** is kept on their PC like anyone else's.
- **Players on one PC** (phase 4) each need a name, a key and a save (Open questions 20).

## Connecting

The host's PC runs the battle; the others join it. Built in this order:

1. **Direct IP:** type the host's address (a LAN, a VPN, or the internet).
2. **The LAN list:** games hosted on your network show up by themselves.
3. **The server program:** a small program of its own, built from the same simulation code. It
   runs games and keeps their saves, with no window (phase 4).
4. **Same PC:** one monitor for each player. Each extra player brings a pad or their own keyboard.
   - To check in phase 4: SDL3 can tell keyboards apart with raw input on Windows (a hint, off by
     default) and XInput2 on X11, but Wayland merges them.
   - With a window on each monitor, only one window has the focus.

Then:

- **Over the internet:** the game only explains. The host screen shows the host's address and the
  port to forward on their router. There's no automatic port opening (UPnP). LAN and VPN need
  nothing.
- **Versions:** a player whose version differs from the host's is **refused**. The message names
  both (THE HOST RUNS v0.1.2; YOU HAVE v0.1.1), and the player switches version with the launcher.
- **Password:** optional, set by the host.

## The screens (proposed)

```
TITLE ──► Multiplayer ──► (the first time) YOUR NAME
                      ──► MULTIPLAYER MENU
                            ├─► Host game ──► HOST SETUP (the mode, its settings, the port and
                            │                  your addresses) ──► LOBBY
                            ├─► Join game ──► JOIN (the LAN list, and an address to type)
                            │                  ──► (the password) ──► LOBBY
                            ├─► Options
                            └─► Back ──► TITLE
LOBBY ──► countdown ──► the game ──► the summary ──► LOBBY
```

A mock-up of each, in the game's pixel style, goes to the owner before phase 1's menus are built
(Open questions 23).

## The lobby

- **Ready:** players mark themselves **Ready**. When everyone is, a **10 s countdown** starts
  (`mp.countdown_s`). The host can also start at once, once everyone is Ready.
- **The host's settings:**
  - the mode;
  - the enemy nation (Co-op);
  - friendly fire, which covers collisions too;
  - the teamkill penalty;
  - the password;
  - the win rule and its time or kill count (the versus modes);
  - squadrons, planes per squadron and teams (Squadrons);
  - the lowest and highest plane rank, and planes allowed or denied (the versus modes).
- **Each player** sees the list of players and picks their plane (Open questions 5).

## In the game

### The scoreboard

Shown while **Tab** is held (pad: **Select**, held); rebindable. This answers `controller.md`'s
open question 2. One row a player:

- name;
- plane and nation;
- kills and deaths;
- points: Co-op shows the sortie's and what they've banked this game; the versus modes show the
  kill score;
- ping (ms).

In Squadrons, the team totals sit at the top.

### Text chat (phase 2)

- **Enter** opens a line.
- **Tab** inside the line switches between **everyone** and **your team**.
- (proposed) Enter sends, Esc closes. While the line is open, keys type instead of flying.

### The quick-message wheel (phase 2)

- **Opening it:** hold its key (**Q**, proposed; rebindable), or **L3** on the pad in
  multiplayer. Point, and let go to send. (Which stick points on the pad, and whether the plane
  flies on meanwhile: Open questions 21.)
- **9 slices** (owner):

  | Slice | Notes |
  |---|---|
  | Help! | |
  | Bandits + location | the nearest enemy fighters' direction, filled in: BANDITS NORTH-EAST! |
  | Covering you | |
  | Check your six! | to the teammate nearest you |
  | Thanks! | |
  | Sorry! | |
  | Yes | |
  | No | |
  | Good kill! | |

- (proposed) They show as chat lines, to your team.

### Voice chat (phase 2)

- **Sending:** the player's choice in Options, **push to talk** (the default; its key is Open
  questions 10) or an **open mic** above a level they set.
- **Who hears:** **your team only** (in Co-op, everyone).
- **Muting:** (proposed) each player can mute another for themselves. The host can mute a player
  for everyone.
- **How (proposed):**
  - SDL3's audio capture for the microphone.
  - The Opus codec (BSD licence) to send it.
  - Playback through the game's audio engine (`game/audio.*`), by `sound.md`'s audio-thread rules.

### The host's powers

- **Password:** optional.
- **Kick:** removes a player.
- **Ban:** kicks a player and refuses them again on that host, by their key and IP (owner).
- **Mute:** silences a player's text and voice for everyone (phase 2).

## Leaving and dropping out

- **A player leaves or drops out:** they keep what they've banked.
  - In Squadrons, an AI pilot takes their seat.
  - In Co-op and free-for-all, see Open questions 6.
- **The host quits or drops out:** the game ends for everyone. What wasn't banked is lost.
- **Time-outs:** see Open questions 8.

## The network (technical)

- **The host runs the battle** (owner: host-authoritative).
  - The host runs the one real `World` at 60 ticks a second, from its own input commands and the
    ones the players send.
  - This is the one way that works between Windows and Linux. The simulation does its sums in
    floating point, and the two compilers already give slightly different answers (GCC fuses
    multiply-adds, which has broken pinned test prints on Linux CI), so a lockstep game would
    drift apart.
- **Players send:**
  - each tick's `InputCommand` (`core/input.hpp`), a few bytes. Each packet repeats the last few
    commands, so a lost packet costs nothing;
  - **reliable requests** for what isn't a command: Ready, the plane choice, take-off, shop buys
    and fits, a change of plane, and chat.
- **The host sends:**
  - **Snapshots** of the world, **30 times a second** (`net.snapshot_hz`): planes, rounds and
    bombs, the waves, the base and the flak.
  - **Reliable messages:** the lobby, kills, chat, and the events (`world.events`) that effects,
    wrecks and sounds are drawn from. The bomb effects, crash sites and sound docs already ask for
    effects drawn locally from events.
- **Your own plane is predicted** (owner). Your game flies your plane from your commands at once.
  When a snapshot arrives, it puts the plane where the host says and replays the commands the
  host hasn't seen yet. So your plane answers the keys at once, whatever your ping.
- **Other planes** are drawn a little behind (about 100 ms, proposed), between two snapshots, so
  they move smoothly.
- **Transport (proposed):** UDP through **ENet** (MIT licence, small, with reliable and unreliable
  channels).
  - It's pulled in by CMake like SDL3 and doctest.
  - One port, with a default, changeable in the host screen (Open questions 8).
  - The LAN list is a UDP broadcast on that port. Hosts answer with their name, mode, players and
    version.
- **Where the code lives (proposed):**
  - The message format is pure encoding and decoding, unit-tested: `src/core/net_msg.*`, no I/O.
  - Sockets, the session, the lobby and prediction: a new `src/net`.
  - The server program: `src/server`, linking core and net, with no SDL.
- **Rules kept:** players drive planes only through input commands, and nothing assumes one
  player (CLAUDE.md).
- **Phase 1's code:**
  - `BaseState` (`core/base.hpp`) stays one for the team, since Co-op has one runway and one SOS.
  - What follows one player becomes per-player: who the escort covers, `escort_waiting`, whose
    landing is the SOS landing (Open questions 15), and who the enemies go for (Open questions
    18).
  - About 70 places use body 0 as the player (`core/ai`, `base`, `waves`, `game/main.cpp`).
    Training's can stay, as Training stays singleplayer.
  - Phase 1 gets its own plan before any code.

## Interactions

- **Singleplayer:** unchanged. Its saves are never read or written by multiplayer.
  - Its pad L3 stays Next wave.
  - The title's **Multiplayer** item lights up when phase 1 lands (`menus.md`).
- **Settings** (`settings.txt`):
  - the voice mode and its level;
  - the new keys (scoreboard, chat, wheel, push to talk), on the Controls page and, for the pad,
    the Controller page.
  - The name and key live in `multiplayer.txt` (above), changed from Options.
- **The world's options:** today the aim height rule, the enemy height rule and Mid-air
  collisions come from each player's `settings.txt` into `Rules`. Whose apply in a multiplayer
  game is Open questions 22.
- **Tuning:** `mp.base_s`, `mp.respawn_s`, `mp.countdown_s`, `net.snapshot_hz` and the
  time-outs. Adding them bumps `kTuningFormat`. (proposed) The host's tuning is the game's: the
  host sends its numbers in the lobby, so everyone flies by the same rules.
- **The base, SOS and escort** (`base.md`): one runway and one SOS for the team in Co-op.
- **Waves** (`flight.md`, Waves): their growth with more players is Open questions 3. Where they
  appear (today 6,000 u from you, near your height) is Open questions 11.
- **The mission intro** (#233): it plays at a run's start in singleplayer. In multiplayer, see
  Open questions 12.
- **Controllers** (`controller.md`): each same-PC player has their own pad, rumble and row on the
  Controller page.

## Edge cases

- **Wrong password, full game, banned, or another version:** refused, with the reason.
- **Two players with the same name:** (proposed) the second is refused, unless their key matches
  a save there.
- **A lost key file:** see Open questions 2.
- **Lag:** a laggy player's own plane still answers at once (prediction). Only their view of
  others is late. A player silent past the time-out drops out.
- **Players on Windows and Linux together:** supported, and tested (Acceptance).
- **The host on a VPN or LAN:** works with no port forwarding.

## Acceptance

- **Phase 1:**
  - Two to eight players on Windows and Linux, on one LAN and over the VPN, finish a Co-op
    Escalation game together.
  - The runway, the team SOS, the next-wave vote, 30 s at base, the 10 s respawn and the end when
    all are down work as above.
  - Saves bank on the host.
  - A wrong version, a wrong password, a full game and a ban are refused with their messages.
- **Phase 2:** chat, the wheel and voice reach the right people, and mute works.
- **Phase 3:** free-for-all and Squadrons games end by their rules; AI seats hand over both ways.
- **Phase 4:** the server program runs a game with no player hosting; same-PC players each fly on
  their own monitor.
- **Unit tests** (each phase adds its own):
  - messages encode and decode exactly, and bad or short packets are refused;
  - a host and a client stepping the same commands agree;
  - prediction replays to the host's state;
  - the team runway and SOS, the vote and respawns;
  - saves found by the identity rule (Open questions 2);
  - the version check;
  - the win rules;
  - seats handing over.

## Open questions

Questions 1 to 4 were asked in round 4, which went unanswered.

1. **Rank** for planes in the versus modes: the plane's step in its nation's line, its year, or a
   rank the player earns?
2. **What the IP does** in telling players apart: a new IP needs the host's approval; any two of
   name, key and IP are enough; all three must match; or it's only recorded? This also settles a
   lost key file.
3. **Co-op waves and the number of players:** more enemies per player, more and tougher, a
   difficulty the host sets, or unchanged? Needed for phase 1.
4. **Do the versus modes pay** points into the multiplayer save (for kills, plus a win bonus?), or
   are they just for fun?
5. **Choosing your plane:**
   - In Co-op: in the lobby, from your multiplayer save? Can you change it at base, as Squadrons
     can?
   - In the versus modes: from your multiplayer save, or any plane within the host's limits?
6. **A dropped player's plane** in Co-op and free-for-all: removed, or flown on by an AI pilot?
7. **How teammates look:** edge arrows (and their colour), a name over each plane?
8. **Numbers and order:**
   - the default port;
   - the time-out before a silent player drops;
   - a ping limit;
   - whether same-PC play comes after the server program or before.
9. **The teamkill penalty:** what it costs (a teamkill takes that plane's kill value off your
   sortie? Squadrons: a kill off your team?).
10. **The push-to-talk key** and pad button.
11. **Where waves appear** with several players: today 6,000 u from you and near your height.
    From which player, or from the team's middle?
12. **The mission intro** (#233) in multiplayer: at the game's start for everyone, and at each
    respawn?
13. **Calling a wave early:** does a called wave (N) let a waiting joiner in, as a cleared one
    does?
14. **The runway with many players:** with eight players, each take-off closes it for 2 minutes,
    so it may be closed most of the time. Do respawn and late-join take-offs close it too? Watch
    it in playtest; the team's SOS opens it.
15. **The SOS landing in Co-op:** in singleplayer the SOS keeps the runway open until you land,
    and that landing banks half and has no shop.
    - Whose landing is the SOS landing: the caller's, the first to land, or everyone's until it
      closes?
    - Does the runway close after the first landing?
    - The escort stays 30 s past take-off after an SOS landing: whose take-off?
16. **The escort's planes in mixed-nation Co-op:** `base.md` takes them from your nation's line.
    Whose nation?
17. **A player of the enemy's nation:** can a German player join a Co-op game whose enemy is
    Germany?
18. **Who the enemies go for:** today they hunt body 0 (`core/ai`); with several players, the
    nearest player (as they choose between you and an escort, `base.md`)?
19. **Landing in the versus modes:** is there anywhere to land in free-for-all? Does a Squadrons
    side have a runway that closes, and an SOS?
20. **Players on one PC:** each needs their own name, key and multiplayer save, but a game
    directory has one `multiplayer.txt`. How are they set up?
21. **The wheel on the pad:** L3 is the left stick's click, and the left stick flies the plane
    (the right stick is the throttle). Which stick points while the wheel is open? Does the plane
    fly on, or hold its controls? Is L3 held, or tapped to open?
22. **The world's options:** the aim height rule, the enemy height rule and Mid-air collisions come
    from each player's `settings.txt`. In multiplayer, the host's, lobby settings, or per player?
    And how does Mid-air collisions sit beside friendly fire, which covers teammate collisions?
23. **The screens:** the flow above, and the look of each, from a mock-up.
