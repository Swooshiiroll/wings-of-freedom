# Multiplayer: co-op, versus and squadrons

Issue #336. Written from the owner's design rounds of 2026-12-12: sixteen for the shape, then five
for phase 1's open questions. It replaces the plan in `game.md` (Multiplayer: "v0.4 Co-op",
friendly fire, direct IP or a hosted server, later one monitor per player), which now points
here. Numbers are **(start)** values, set in `tuning.txt` and changed by playtest. Anything marked
**(proposed)** is a suggestion for the owner to confirm with this spec. Anything still to decide is
in Open questions; nothing there is built until it's answered.

**Co-op saves** (owner, 2026-12-15, `coop_saves.md`): Co-op Escalation's games become saves the
host keeps, with their rules fixed after the first battle (except Runway Usage, #481) and each player's planes, fits, paint
and points in a data file inside each save; today's one-per-player multiplayer saves below start
fresh.

**Game rules and bots** (#361, `bots_and_rules.md`, 2026-12-14): many of Co-op's fixed rules below
(the respawn, the 30 s at base, the runway, the team SOS and its confirming, points, the waves'
growth) become **game rules** the host sets in the lobby, with the values here as their defaults;
the lobby settings (friendly fire, the teamkill penalty, enemy aim and collisions) move there and
gain choices. The host can also fill empty seats with **bots**. Where the two docs differ, that one
is newer.

## Purpose

Fly Wings of Freedom with friends: hold off the waves together, dogfight each other, or fight
squadron against squadron with AI pilots in the empty seats.

- Up to **8 players** in a Co-op game, and **16** in Squadrons (owner, 2026-12-12).
- Windows and Linux players in the same game.
- Progress of its own: a **multiplayer save** for each player, apart from their singleplayer
  slots.

## Scope

- **In:**
  - three modes: **Co-op Escalation**, **Versus free-for-all** and **Squadrons**;
  - ways to connect: direct IP, saved servers (#388; a LAN list hidden for now), a server
    program, and players on the same PC;
  - multiplayer saves;
  - the lobby;
  - the scoreboard, text chat, a quick-message wheel and voice chat;
  - the host's powers.
- **Out:**
  - Co-op Training: the practice range stays singleplayer.
  - Split screen: same-PC players get a monitor each.
  - Steam (invites, a store page): only if the game is marketed later (`game.md`).
  - Moving a game to another host when the host leaves.
  - Calling the next wave early (owner).
- **Phases** (owner, 2026-12-12; each one or more pull requests with test builds):
  1. **The network base and Co-op Escalation:** direct IP, the LAN list, the lobby, names and
     keys, multiplayer saves, the version check, password, kick and ban, the IP lists, the
     scoreboard.
  2. **Communication:** text chat, the quick-message wheel, mute, and voice chat.
  3. **The other modes:** Versus free-for-all, then Squadrons.
  4. **The server program**, then same-PC play (Open questions 7).
- **Milestone:** v0.1 Fly and fight (owner). The phases ship in v0.1.x builds as they land.

## The modes

**The versus modes** below means Versus free-for-all and Squadrons together.

### Co-op Escalation (phase 1)

The singleplayer Escalation (`flight.md`, Waves; `base.md`), flown together against the AI.

- **Nations:** any mix. The host picks the enemy's nation. A player may fly the enemy's nation
  too: Bf 109s can fight Bf 109s.
- **Your plane:** picked in the lobby from your multiplayer save. At a landing (in your 30 s) you
  can switch to another plane you own.
  - **The Hangar** (the lobby's HANGAR, the base panel's Hangar row, #338 PR 6b) is singleplayer's
    plane screen on your multiplayer save: buy planes and fits with its points, pick the plane to
    fly, fit it. Its Fly is **DONE**, its Reset is **PAINT**, with DONE under PAINT (owner,
    2026-12-13), and it has no Quit.
  - **Paint looks:** PAINT picks any look your multiplayer save owns, and multiplayer games
    **earn** the Ace and Tour Complete looks into it, by singleplayer's goals (owner, 2026-12-13).
    Under any game rules (`bots_and_rules.md`; Red-Settings, which needed default or harder
    rules, was removed: #389.)
  - **At base the clock runs on** in the Hangar (owner, 2026-12-13), and shows there (BACK IN THE
    AIR IN 0:17): at 0 you take off with what you've picked, and the Hangar closes. Each change
    goes to the host as it's made.
- **The battle never pauses** for a landing. (proposed) The Esc menu doesn't pause it either.
- **Landing:** crossing the south edge lands you, as in singleplayer, with full service
  (`base.md`). The battle goes on, and after **30 s** at base (the Runway Time game rule; was `mp.base_s`) you're put back in
  the air. The panel (owner, 2026-12-12):
  - **Take off** leaves sooner;
  - **Hangar** opens the hangar on your multiplayer save, for fits and a change of plane (it
    replaces singleplayer's Shop);
  - after an **SOS landing** there's no Hangar: Take off, and **Emergency Services Only** greyed
    out.
- **Taking off** (owner, 2026-12-12): at the game's start everyone takes off **together in
  formation**, in lobby order: the leader in the middle, then right and left of it, a rank further
  back each (`mp.formation_right_u`, `mp.formation_back_u`). Every later take-off, after a landing,
  a respawn or a join, starts from **your own spot in that formation**, so take-offs never collide.
- **One runway for the team:**
  - It closes for **2 minutes** after anyone's take-off **from a landing**, with `base.md`'s 30 s
    added for each bomber that reaches the base.
  - Respawns and late joiners take off without closing it.
  - While it's closed, nobody can land.
- **SOS:** one per wave **for the whole team**.
  - **It needs confirming** (owner, 2026-12-12). Any player can ask for it (hold P, 1 s) while
    the runway is closed and the team's SOS is unused.
    - The others see `<NAME> CALLS SOS - HOLD P TO CONFIRM` on the message strip (the pad's SOS
      button for a pad player), with the time left. An alert sound comes with sound (v0.3).
    - **Every other player flying** must hold SOS to confirm. Then the runway opens and the
      escort comes.
    - Not confirmed in **15 s** (the Vote Timer game rule; was `mp.sos_confirm_s`), the request lapses, and the team's SOS is
      still unused.
    - With nobody else flying, the caller's SOS is called at once.
    - **Bots** (`bots_and_rules.md`, #361 step 3B) count among the others flying, and vote at
      once: yes if the bot or the caller is low, otherwise no, which ends the call (`<NAME> CALLS
      SOS - <BOT> SAYS NO`). A low bot calls one too, and the players confirm it as anyone's.
  - It opens the runway until the next take-off from a landing closes it. **Everyone who lands
    meanwhile** gets an SOS landing: half the sortie's points banked, no shop.
  - **The escort's kills** pay half their value to **anyone who lands under that SOS** (owner).
    They go into the SOS's own pot, added to each SOS landing's points before its half is banked.
    So its kills after the last SOS landing (in its 30 s after the SOS ends) pay nobody.
  - An escort that hasn't arrived when the SOS ends meets that take-off, then leaves 30 s later.
  - The escort covers everyone (`base.md`, The escort). Its four fighters are **shared among the
    players' nations**. (proposed) As evenly as they go, the caller's nation first.
  - (proposed) After the SOS, the escort stays 30 s past the take-off that closes the runway, then
    heads home.
- **Waves:**
  - **More enemies for each player:** each player **in the game** (flying, at base or waiting to
    respawn) after the first adds **50%** to every wave's fighters (`mp.wave_per_player`), and the
    6-in-the-air limit grows by the same share, both rounded half up (wave 1 for two players: 1.5,
    so 2). The pilots' skill is as in singleplayer.
  - **Where they come from:** measured from the **middle of the flying players**, at their average
    height (today's 6,000 u away, within about 3,000 ft). With nobody flying (all at base, or
    falling), the waves carry on from the players' last middle.
  - **No calling the next wave early:** in multiplayer a wave comes only when the last is cleared.
    N does nothing, and the pad's L3 is the quick-message wheel.
- **Who the enemies go for:**
  - **The escort first** (owner): while the SOS escort is flying, enemy fighters go for its
    fighters before any player. (proposed) Each goes for the escort fighter nearest it.
  - Otherwise the **biggest threat**: the player with the most kills this sortie (planes, not
    flak). With no kills yet, or a tie, it's a random pick among the tied players, and the pick
    holds while that player is still among the most. (#361: bots count too, a neutral bot never;
    `bots_and_rules.md`.)
- **Shot down:** you **respawn 10 s after your crash** (the Delay game rule; was `mp.respawn_s`; owner: from the plane
  hitting the ground, not from being shot down), taking off from your formation spot. Meanwhile
  the view **follows a teammate's plane**, Left and Right to switch. The countdown and whom you're
  watching are on the dashboard's **message strip** (owner, 2026-12-12): `OUT: 7 - WATCHING: OSPREY -
  LEFT/RIGHT: SWITCH` (worded by the Life Rule since #361: `OUT: STAND-BY` under Wave Clear, `DEAD`
  under Permadeath; it was `RESPAWN IN 7 - WATCHING OSPREY`). What you earned since your last landing is lost, as in
  singleplayer.
- **Joining a game already flying:** you join when the current wave is cleared, and take off in
  the break before the next one. Until then the view follows a teammate, as the respawn view does
  (accepted with the phase-1 plan, 2026-12-12), and the message strip says so (proposed wording):
  `JOINING AFTER THIS WAVE - WATCHING OSPREY - LEFT/RIGHT: SWITCH`.
  - **You load into the Hangar first** (owner, 2026-12-13), to pick your plane. You're in the
    game from the start meanwhile: on the scoreboard, and counted in the waves' size. There's no
    time limit there; the battle goes on. Leaving it (DONE), you wait for the wave's clear as
    above (before wave 1, you take off at once).
  - **You earn from your take-off** (owner, 2026-12-13): the kills made while you're in the
    Hangar or waiting for the wave's clear don't pay you, and your Tour Complete counts only the
    waves cleared since you took off.
- **The co-op opening** (#233, owner, 2026-12-13): the mission intro, for a formation. It plays
  only at the game's start (each game from the lobby, and `--host`'s battle), never for a late
  joiner; respawns and landings take off live.
  1. **The title** `CO-OP ESCALATION` shows at the centre, and the view sits still for 1 s
     (`intro.delay_s`) over the spot where the formation's leader (seat 0, the host: the middle
     plane at the front of the V) will arrive.
  2. **The formation flies in** from below the view, in its V, level and hands-off at the start
     speed, the camera on the leader. It's **timed for the furthest view**: the leader reaches the
     centre `intro.co_op_fly_in_s` (6 s) after the wait, about Far zoom's fly-in on a 1080p
     window, so on a closer view the formation comes into sight a little later, and everyone's
     reaches the centre at the same moment.
  3. **The camera glides to your own plane** over `intro.co_op_glide_s` (1 s); the leader's view
     doesn't move. The planes fly on, hands-off.
  4. **Your dashboard comes up** as in singleplayer (`flight.md`, A run's opening): it slides up,
     its damage diagram flickers alive and its needles swing up.
  5. **Everyone's controls go live together,** and the title fades.
  - **The world:** a network game never pauses, so the battle's clock runs through the opening.
    But nothing happens in it: every plane flies hands-off, and the first wave waits the
    opening's length too, so wave 1 still comes 10 s after the controls go live (about 11 s of
    opening at the start values). The formation really flies the whole time; it isn't only drawn
    sliding in, as singleplayer's fly-in is.
  - **A player who joins while it plays** is a late joiner: no opening, the Hangar first, and their
    DONE takes off only once the opening is over.
  - **Esc** opens the network menu over it, and the opening goes on.
  - Each player's opening runs from their battle's start, so a player's is about half a ping
    behind the host's.
  - `--seats N --intro S` shows it in a shot.
- **The game ends when every player is down at once** (all waiting to respawn), or when the host
  quits. A player can leave at any time, keeping what they've banked. The game-over screen says
  `GAME OVER` / `SQUADRON KILLED IN ACTION - WAVE 4 REACHED` (owner, 2026-12-12), over the
  players' table, with Back to lobby.
- **Points go to everyone** (owner, 2026-12-12): each kill's value (and each flak gun's) goes into
  **every player's** unbanked sortie points, each in their own chain. Each player banks their own
  at their landings, with `base.md`'s damage tiers and wave bonus, and loses their own if they
  crash first (unless a teamkill's Penalty keeps them: `bots_and_rules.md`, Teamkills).
- **The kill itself** counts for the player who did **the most damage** to that plane (owner): on
  the scoreboard, and for the enemies' biggest threat. Rams count as damage: what the rammed plane
  lost. A plane brought down by enemies colliding with each other counts for nobody, but still
  pays everyone.
- **Friendly fire:** a lobby setting, **on** by default. On, your rounds, bombs and blasts hit
  teammates, and teammates **collide**. Off, they pass through each other, as the escort does
  today. The same setting covers both (owner).
- **Teamkills:** a lobby setting: no penalty, or a penalty. The penalty takes **that plane's kill
  value** off your unbanked sortie points, down to 0.
  - Now the game rules' **Penalty** (1:1, +1:-1, None): `bots_and_rules.md`, Teamkills. Under
    None a teamkill costs nobody anything: the victim keeps their points and multiplier (#423).
  - A teamkill is a player whose plane damage sent down when the last hit before that was a
    teammate's (rounds, blasts and collisions count; #423, `bots_and_rules.md`, Teamkills). Until
    v0.1.1-3 it went by who did the plane the most damage in that life.
  - It counts as a death for them, and as a kill for nobody.

### Versus free-for-all (phase 3)

Every player for themselves.

- **Winning:** the host picks the rule in the lobby:
  - the **most kills in a set time**; or
  - the **first to a set number of kills**.
- **Shot down:** you respawn after **10 s**.
- **Taking off:** from a **random side** of the map at each take-off. (Landing: Open questions 5.)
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
  for the squadron's side). (#361, `bots_and_rules.md`: Squadrons' seats and bots are specced
  later, with phase 3; owner, 2026-12-14.)
- **Teams:** the host groups squadrons into teams, or leaves each squadron on its own: with 4
  squadrons, two against two or three against one; with 3, two against one.
- **Sides:** each squadron has **a side** (an edge) of the map. You take off, respawn and land
  there.
- **At your side:** landing gives full service and the **Hangar** (fits and a **change of
  plane**), for 30 s, as at the Co-op base. (The runway at a side: Open questions 5.)
- **Winning:** the host picks, as in free-for-all: the most kills in a set time, or the first team
  to a set number of kills.
- **Shot down:** you respawn after **10 s**.
- **Joining late:** a player who joins during the game takes over an AI pilot's seat in their
  squadron, at that plane's next respawn.
- **A player who drops out** is replaced by an AI pilot.
- **Friendly fire and teamkills:** the same lobby settings as Co-op, for teammates. A teamkill's
  penalty takes a kill off the team's score.

### Planes in the versus modes

- The host sets a **lowest and highest rank** of plane (Open questions 1).
- The host can also **allow or deny single planes**.
- Whether they come from your multiplayer save is Open questions 3.

## Players, names and saves

- **Your name:** asked the first time you open Multiplayer; changed later with the Multiplayer
  menu's **Pilot name** row (owner, 2026-12-13).
- **Your key:** on first opening, the game makes a **secret key**.
  - It's kept with your name in the game directory, as `multiplayer.txt` (#338). The same file
    remembers Host setup as you last left it, the password too, and the last address you typed on
    Join (owner, 2026-12-13).
  - It's a key pair (#338): a host only ever gets the public half, and you prove you hold the
    secret half by signing a record of the join, with the host's fresh nonce in it, when you join
    (below, The secure connection). What a host keeps (your public key,
    a used signature) can't make you join anywhere else later.
  - **The connection is locked to that proof** (owner, 2026-12-13: against a host passing another
    host's challenge on to you, to join that host as you). Below, The network: the secure
    connection.
- **Telling players apart:** a host knows you by your **name, your IP address and your key**
  (owner). The IP identifies you, and it's what the host's IP list works by (The host's powers).
- **Multiplayer saves live on the host** (the server program, or a player's PC when they host).
  - The host keeps one save for each player who has played there, inside each of its **co-op
    saves** (`mp_saves/coop/<name>/pilots/`, `coop_saves.md`, #361; before that, one loose in
    `mp_saves/`, now left unread).
  - Each save also records the name, the public key and the last IP.
  - So a player's multiplayer progress is per host and per co-op save: a new host, or a new
    co-op save, means a new data file.
- **A lost key file** (a new PC, a reinstall):
  - joining with the **same name from the same IP** as on record hands the save to the new key by
    itself;
  - otherwise **the host can hand it over** with the lobby's SAVE button (below, The host's
    powers).
- **A new multiplayer save** starts like a new singleplayer slot: each nation's first fighter,
  its factory fits, no points.
- **Format:** the slot format (`saves.md`), stamped with the version that wrote it.
  - A newer version backs up a co-op save whole before opening it, and a newer version's can't be
    opened, as with slots (`coop_saves.md`, owner).
  - A co-op save's name follows the slot-name rules (`saves.md`, Slots; owner).
  - `saves.md`'s table of game-directory files has `multiplayer.txt`, `mp_saves/coop/` and the
    old files loose in `mp_saves/` (#338, #361).
  - Each save also keeps the nation tab it flies from.
- **Banking:** saved on the host at each landing, as singleplayer slots are. Points go to the
  nation of the plane flown.
- **Your game never writes your save** (#338, PR 6b): the host sends you its copy, your Hangar
  changes a copy of it, and each change goes back to the host. The host makes the same purchases
  again on its own copy (the planes, then the fits, each at its price) and keeps only the choices
  the save owns; the points are its own count (owner, 2026-12-13), never the player's figure, so a
  copy a landing hadn't reached yet still buys what the save affords. Anything else is refused,
  and the save stays as it was: a modified game can't buy what it can't afford. Paint looks and
  bests only ever come from the host's own judging (earned). A Hangar shown a copy the host didn't
  keep takes the host's, once the host has taken its last change (each change is numbered); if
  the host refused that change, the Hangar says INSUFFICIENT FUNDS (`coop_saves.md`, owner).
- **The host's own multiplayer save** is kept on their PC like anyone else's.
- **Players on one PC** (phase 4) each need a name, a key and a save (Open questions 6).

## Connecting

The host's PC runs the battle; the others join it. Built in this order:

1. **Direct IP:** type the host's address (a LAN, a VPN, or the internet).
2. **Saved servers** (#388, owner 2026-12-18, in place of the LAN list for now): Join lists the
   servers you've saved, each a name of your choosing and an address (an IP or a host name, with
   `:port` from 1 to 65535 when it isn't 47815), in the order you added them, at most 50, kept in
   `servers.txt`, a file of their own (owner: older builds rewriting `multiplayer.txt` would drop
   them). ADD, EDIT and REMOVE sit beside the list; ADD and EDIT ask for the name and the
   address, and REMOVE asks REMOVE <NAME>? with NO lit. Join opens on the first one (owner). Each
   server is asked for its status every 2 s (REFRESH: at once): ASKING... until it answers, then
   its save or mode, players, and OPEN or PASSWORD (a server of another version: its version in
   red, greyed, and JOIN can't take it, though it still lights for EDIT and REMOVE; a build of the
   same stable isn't another, as Versions below says); OFFLINE after
   6 s of silence, which JOIN still tries. Five show at once; the keys and the mouse wheel
   (owner) scroll the rest. A host name is looked up off the main thread, for the status and for
   JOIN (the joining screen waits for it). The password box says just ENTER PASSWORD (owner). The
   line to type an address stays, for a one-off join. **The LAN list** (games on your network
   showing up by themselves) is hidden for now; its broadcast is kept, to come back.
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
- **The port:** (proposed) 47815 by default, changeable on the host screen.
- **Versions:** a player whose version differs from the host's is **refused**. The message names
  both (THE HOST RUNS v0.1.2; YOU HAVE v0.1.1), and the player switches version with the launcher.
  A stable and its fixes play together (owner, #386): v0.1.1, v0.1.1-1 and v0.1.1-2 join each
  other, and Join's saved servers (and the LAN list, when it comes back) show their games as
  joinable, as long as the network protocol matches.
- **Password:** optional, set by the host.
- **Ping limit:** a lobby setting, **off** by default. Players above it can't join (judged once,
  at join: The host's powers).
- **Time-out:** a player whose connection is silent for **20 s** (`net.timeout_s`) drops out.
  Meanwhile their plane gets no commands and flies straight on.

## The screens

```
TITLE ──► Multiplayer ──► (the first time) YOUR NAME
                      ──► MULTIPLAYER MENU
                            ├─► Host game ──► CO-OP SAVES (pick, or + NEW SAVE; coop_saves.md)
                            │                  ──► HOST SETUP (the mode, its settings, the port
                            │                  and your addresses) ──► LOBBY
                            ├─► Join game ──► JOIN (the saved servers, and an address to type)
                            │                  ──► (the password) ──► LOBBY
                            ├─► Pilot name ──► YOUR NAME
                            ├─► Options
                            └─► Back ──► TITLE
LOBBY ──► countdown ──► the game ──► the summary ──► LOBBY
```

The owner approved a mock-up of each on 2026-12-12 (#338, PR 2); they're built in PR 6a.

- **Pilot name** on the menu changes your name (owner, 2026-12-13: here, not in Options).
- **Back to the lobby:** the battle ends for everyone when everyone is down. Each player goes back
  to the lobby on their own from the summary (owner, 2026-12-13); nobody is Ready there until
  they say so again, so the next battle waits for everyone.
- **Main menu** on the pause menu leaves a network game for the Multiplayer menu (the host's
  closes it for everyone).
- **Joining a battle under way** goes straight into it, as a late joiner.
- **The host's powers** (PR 7): KICK, BAN and SAVE in the lobby, PLAYERS on the pause menu, and
  the IP list and ping limit on Host setup (The host's powers). As everywhere, what can't be chosen
  is greyed and never lit.

## The lobby

- **Ready:** players mark themselves **Ready**. When everyone is, a **10 s countdown** starts
  (`mp.countdown_s`). The host can also start at once, once everyone is Ready.
- **The host's settings** (Host setup since #361: the connection; the game's own rows, the enemy
  nations, friendly fire, the penalty, the aiming tolerances and collisions, are the lobby's GAME
  RULES, `bots_and_rules.md`):
  - the mode;
  - the most players (owner): 1 to 8 in Co-op (16 in Squadrons);
  - the password, the IP list's mode, the ping limit and the port;
  - the win rule and its time or kill count (the versus modes);
  - squadrons, planes per squadron and teams (Squadrons);
  - the lowest and highest plane rank, and planes allowed or denied (the versus modes).
  - They're set on Host setup and remembered for next time, the password too (owner,
    2026-12-13), in `multiplayer.txt`. The lobby shows them; to change them, the host goes back
    to Host setup (which closes the lobby). The GAME RULES are changed in the lobby itself and kept
    in the co-op save, until its first battle fixes them, except Runway Usage (#481;
    `coop_saves.md`; a change cancels everyone's Ready, #361).
- **Each player** sees the list of players and picks their plane (Co-op) with the lobby's
  **HANGAR** button: the singleplayer hangar's own screen, on their multiplayer save (owner,
  2026-12-12).
- **Colours:** each player gets a colour of their own, in lobby order. It marks their row in the
  lobby and on the scoreboard; in the battle every teammate is the same green (owner, 2026-12-23,
  #461; it marked their edge arrow and name tag too). There are 8; players 9 to 16 (Squadrons) take
  them again with a mark beside them (owner, 2026-12-12).
- **Bots** (`bots_and_rules.md`, #361 step 3):
  - The pilot list shows every seat in seat order, a free one as "—". Right in it goes to GAME
    RULES and Left comes back to the same seat; players light seats too, only to look (#378,
    `bots_and_rules.md`, GAME RULES).
  - The host lights a free seat and fills it with a bot (ADD A BOT?, then its panel). Lighting a
    bot reopens its panel, to change or REMOVE it.
  - Bots are always Ready, and the most players counts them.
  - A joiner with no free seat takes a random bot's seat (step 3C), in the lobby or a battle. The
    bot is back when they leave. The game is full only when every seat is a player's.
- **Leaving asks first** (#377; owner, 2026-12-17). The lobby's Esc, the pad's back button and
  its LEAVE button all open a box over the lobby with **YES** and **NO**. Nothing leaves the lobby
  without it.
  - **A player** sees **LEAVE THE GAME?**. **The host** sees **CLOSE THE GAME?**, with *All players
    will be disconnected.* under it (owner's words).
  - **NO is lit** as it opens. Left and Right, or the mouse, pick, and Enter or a click chooses.
    **Esc or back again is NO**: the box closes, and the lobby is as it was (the button lit, and
    your Ready). The hint line reads `ARROWS OR MOUSE   ENTER: CHOOSE   ESC: NO`.
  - **YES** leaves, as leaving always has: a player leaves the game, and the host closes it.
  - **While it's open,** a battle starting (the countdown running out, or START) closes it
    unanswered, and the battle starts as usual (owner). Being kicked or banned, or the host closing
    the game, shows its usual notice in its place.
  - Leaving a battle (the pause menu's Main menu) doesn't ask; it's unchanged.
  - Mock-ups: `--menu mp-leave` (a player's) and `mp-leave-host`.

## In the game

### Teammates

- **Colours in the battle** (owner, 2026-12-23, #461): **teammates green, your escort blue, enemies
  red** (`kTeammateArrow`, `kEscortArrow`, `kEnemyArrow`, `core/mp_screens.hpp`), and the target
  you've locked white.
- **Edge arrows:** a teammate off screen gets a green edge arrow, whoever they are; teammates in
  about the same direction share one, which slides over when another of them becomes the nearest
  (owner, 2026-12-24, #466). It stands beside enemies' arrows, never under them (`flight.md`,
  Enemies; #464).
- **Close to your screen** (owner, 2026-12-24, #466: "Have friendly arrows turn into exclamation
  marks with an arrow above or below it (depending on altitude relative to the player) when they are
  getting close to the players screen"): a teammate or an SOS escort within **half a screen** of your
  view shows a **"!"** in place of its arrow, in the same green or blue (`core/edge_arrows`).
  - **By distance alone,** whichever way they're flying (owner: "just when a player is within the
    threshold"; the first build went by who was on course to come in): within half the view's width
    of its left or right edge and half its height of its top or bottom. It's an arrow again **5%** of
    a screen past that, so it doesn't flicker.
  - **Its height against yours:** an arrow over the "!" when they're higher, one under it when
    they're lower, and a flat bar over and under it when they're level, within **15 u** (750 ft):
    about where pilots start to evade one another. Once level it stays so up to 18 u, so it doesn't
    flicker. (The height chevrons beside planes in view are the other way about: they mark where
    *you* are against the plane.)
  - **One each,** where their arrow would stand, side by side with the others and drawn over every
    arrow. Those farther out still share one by direction.
  - **The look:** steady, with a dark edge, since a teammate's green is close to the fields'.
  - No setting, and it shows with the Targeting Aid off. The half screen and the 15 u are start
    values. In bots' battles, seen from the seat of one of six, the "!" is typically up for about a
    second before its friend comes in (0.3 s with jets), and some "!" is up about two thirds of the
    time. A friend flying beside you just out of view shows one all along, and so does one that has
    just flown out.
- **Names:** a small green name tag over each teammate's plane tells you who it is.
- **The kill feed,** top right, says who shot down whom, and how (#469, `kill_feed.md`).
- **Radar and targeting:** teammates show on the jet's radar, and the targeting gauge never locks
  them, as with the escort.

### The scoreboard

Shown while **Tab** is held (pad: **Select**, held); rebindable. This answers `controller.md`'s
open question 2. One row a player:

- name;
- plane and nation;
- kills and deaths;
- points:
  - Co-op shows the **sortie's**, and under **BANKED** the points the player can spend (owner,
    2026-12-17, #380). That's their save's points for the nation they fly, as their Hangar shows
    POINTS, not everything banked this game. It goes up with a landing and down with a purchase.
  - Under **Banks Shared**, BANKED is blank on every row, and one line under the table reads
    `VAULT 3,200`: the vault everyone spends from (owner). The game's end shows the same.
  - A bot's points are blank, and so is a player whose save the host hasn't found yet.
  - **A pilot who left in the air** keeps their row while their plane falls (owner, 2026-12-18):
    - their name, whole;
    - `DIS.` in the PING column;
    - their BANKED as it was, even if a newcomer is waiting for that seat.

    The row goes once the plane is down. The host's PLAYERS panel still lists each seat's pilot
    as they are now, the one KICK and BAN act on. Only the host sees at once who left in the air,
    so it sends their names in the `Banked` message.
  - The figures keep updating on the game's end too: players back in the lobby may be spending
    (owner, 2026-12-18).
  - The host keeps the saves, so it sends everyone the figures (the `Banked` message) when they
    change and when a player joins.
  - The versus modes show the kill score.
- ping (ms).

In Squadrons, the team totals sit at the top.

### Text chat (phase 2)

- **Enter** opens a line.
- **Tab** inside the line switches between **everyone** and **your team**.
- (proposed) Enter sends, Esc closes. While the line is open, keys type instead of flying.

### The quick-message wheel (phase 2)

- **Opening it:** hold its key (**Q**, proposed; rebindable), or **L3** on the pad in
  multiplayer. Point, and let go to send. (Which stick points on the pad, and whether the plane
  flies on meanwhile: Open questions 9.)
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

Built in #338's PR 7; the owner's answers of 2026-12-13 are marked (owner).

- **Password:** optional.
- **Kick:** removes a player. They can join again straight away (owner): only a ban keeps them
  out. In a battle their plane goes down as if they'd left.
- **Ban:** kicks a player and refuses them again on that host, by their key and IP (owner): **by
  either** (owner), so a new key from the same IP is still refused. Over the internet that keeps
  out everyone behind the same router; on a LAN or the VPN each PC has its own IP. Bans hold in
  both of the IP list's modes, and are kept in `multiplayer.txt` (owner).
- **Picking whom** (owner): in the lobby, Up from the buttons goes into the pilot list (or click a
  pilot), and KICK and BAN act on the lit pilot. They're greyed, and never lit, until a pilot other
  than you is lit. Each asks for a second press: KICK OSPREY? PRESS AGAIN (as the Hangar's
  purchases do).
- **In a battle** (owner): the host's pause menu has a **PLAYERS** page: each pilot's colour, name
  and ping, with KICK and BAN on the lit pilot (pressed twice). Players have no PLAYERS page (their
  scoreboard lists everyone), and in a network game neither the host's nor a player's pause menu
  shows Restart, which a network game can't do (owner).
- **The IP list** has two modes (owner), switched on Host setup's IP LIST row with Left and Right:
  - **Blacklist:** anyone can join except the banned. The default.
  - **Whitelist:** only the listed IPs can join, one exact IP each (owner; no ranges). The host's
    own PC is always let in.
  - **Enter on the row, or a click on its name, opens the IP LIST screen** (owner; a click on its
    value switches the mode): the list of the mode showing (bans, or the IPs allowed), each with its
    pilot's name (if any) and IP. REMOVE takes the lit one off (a ban lifted), ADD IP types one in,
    and ADD PILOT picks from the pilots who have played on this host (their last IP; in blacklist
    mode, their key too). BACK goes back to Host setup.
- **Ping limit** (owner): Left and Right go OFF, 50, 75, 100, 150, 200, 250, 300 ms. It's judged
  **once, as a player joins**: the middle of 3 pings the host sends them after their key checks out,
  less one frame (17 ms: the pings are timed in each game's frame loop, owner 2026-12-13). Over the
  limit, or not back by the join's 10 s deadline, they're refused (PING TOO HIGH). It's never
  checked again, so a lag spike in a battle throws nobody out.
- **Names** (owner): a name belongs to the save that has it. A player is refused (THAT NAME IS
  TAKEN HERE) when a pilot in the game has the name, or a save here has it and neither their key nor
  their name and IP match that save. A key that has a save is always that save's pilot (owner,
  2026-12-13: key first), so it can't take another save's name.
- **Handing a save to a new key** (owner): a pilot who lost their key file and joins from a new IP
  is refused by the name rule, so they join under another name (WREN2) and get a new save. The host
  lights them in the lobby and presses **SAVE**: a list of the saves kept here (pilot, last IP, last
  played), the saves of pilots in the game greyed. Picking WREN's moves that save to WREN2's key and
  name, and the new save they came in with is removed. They can then take back their name with
  Pilot name. SAVE is the host's, in the lobby only, between KICK/BAN and LEAVE, and only for a
  pilot who came in on a new save this game (owner, 2026-12-13): an established save is never
  thrown away by it.
- **Mute:** silences a player's text and voice for everyone (phase 2).

## Leaving and dropping out

- **A player leaves:** they keep what they've banked. Leaving in the air is like dropping out:
  the plane goes down.
- **A player drops out** (silent for 20 s):
  - In Co-op and free-for-all, their **plane goes down as if the pilot were killed**. What they
    hadn't banked is lost. They can join again as a late joiner. A player whose game crashed
    can join again at once: their key takes over from their old connection before it times out
    (#338).
  - In Squadrons, an AI pilot takes their seat.
- **The host quits or drops out:** the game ends for everyone. What wasn't banked is lost.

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
- **Other planes** are drawn a little behind (6 ticks, 100 ms, behind the newest snapshot; #338),
  between two snapshots, so they move smoothly. Their rounds and bombs come in snapshots once,
  when fired, and each game moves them itself; your own guns' and bombs' are already in yours.
- **A small correction to your plane** (under 30 u: a command the host flew late, say) is eased in
  over 6 ticks; a big one (a take-off, a respawn) jumps (#338).
- **The host flies each player's commands in order,** one a tick. In a gap it flies the last one
  again, without its presses, for 15 ticks, then none; a player's game far ahead has its oldest
  dropped (#338).
- **Transport (proposed):** UDP through **ENet** (MIT licence, small, with reliable and unreliable
  channels).
  - It's pulled in by CMake like SDL3 and doctest.
  - A status question goes to the game's port: to each saved server's address (#388), or as a
    broadcast for the LAN list (hidden for now). Hosts answer with their name, mode, players and
    version, and whether the game has a password: PASSWORD or OPEN in the list (owner). They
    answer anyone, the internet too (owner, 2026-12-18; until #388 only LAN and VPN addresses),
    but not an IP their IP list keeps out (a ban's IP, or in whitelist mode one not listed), to
    whom the host shows OFFLINE. The question is padded to the answer's size, so it can't be used
    to multiply traffic aimed at someone else.
- **The secure connection** (owner, 2026-12-13, #338). Joining proves who you are and agrees a
  secret only the two ends know; everything after it is locked to that secret.
  - **The keys:** a player's key, and the host's own (its multiplayer key from `multiplayer.txt`).
    Each join also makes a fresh one-time key pair on each side (X25519).
  - **The handshake:**
    - The player's Hello carries their one-time public key.
    - The host's Challenge carries its nonce, its one-time public key, its own public key, and its
      signature over the join's record.
    - The record is a hash of the nonce, whether the game asks for a password, the player's whole
      Hello (version, name, key, one-time key), and the host's key and one-time key. So a relay
      can't even change the name you join under.
    - The player checks the host's signature, signs the same record, and sends that as the Proof,
      already sealed.
    - Both sides work out the shared secret from the one-time keys (X25519), and from it and the
      record a key for each direction (BLAKE2b).
  - **Every packet after that** is sealed (XChaCha20-Poly1305, Monocypher): encrypted, with a tamper
    check. It carries a counter that must grow on its channel, so a packet that's forged, damaged
    or replayed is dropped. About 24 bytes a packet.
  - **Against a relay:**
    - A host passing another host's challenge on to you can only pass the packets on unread. It
      can't send a word as you.
    - Putting its own one-time key in makes the record you sign differ from the real host's, and
      the real host refuses the join.
  - **It also means:**
    - nobody listening on the network sees the password's hash, to guess it offline;
    - nobody can slip in messages as another player.
  - **Open, as there's nothing secret in them:** the Hello, the Challenge, a refusal at the Hello
    (another version, a taken name, a full game), and the status question and answer (the saved
    servers' and the LAN list's).
  - **ENet's own connection control stays open too:** someone on the path can cut a link (a forged
    disconnect), never speak on it.
  - **It doesn't solve** a lost key by name and IP behind a shared router (The host's powers).
- **Where the code lives (proposed):**
  - The message format is pure encoding and decoding, unit-tested: `src/core/net_msg.*`, no I/O.
  - Sockets, the session, the lobby and prediction: a new `src/net`.
  - The server program: `src/server`, linking core and net, with no SDL.
- **Rules kept:** players drive planes only through input commands, and nothing assumes one
  player (CLAUDE.md).
- **Phase 1's code:**
  - `BaseState` (`core/base.hpp`) stays one for the team, since Co-op has one runway and one SOS.
  - What follows one player becomes per-player: who the escort covers, `escort_waiting`, the SOS
    landings, and who the enemies go for (the escort first, then the biggest threat).
  - About 70 places use body 0 as the player (`core/ai`, `base`, `waves`, `game/main.cpp`).
    Training's can stay, as Training stays singleplayer.
  - Phase 1 gets its own plan before any code.

## Interactions

- **Singleplayer:** unchanged. Its saves are never read or written by multiplayer.
  - Its N key and pad L3 stay Next wave.
  - The title's **Multiplayer** item lights up when phase 1 lands (`menus.md`).
- **Settings** (`settings.txt`):
  - the voice mode and its level;
  - the new keys (scoreboard, chat, wheel, push to talk), on the Controls page and, for the pad,
    the Controller page.
  - The name and key live in `multiplayer.txt` (above); your name is changed with the
    Multiplayer menu's Pilot name row.
- **The world's options** (owner), which today come from each player's `settings.txt` into
  `Rules`:
  - **the aim height rule** stays each player's own, for their own rounds, from their own Options
    as in singleplayer (owner, 2026-12-12: not in the lobby). (#361: the game rules' Player Aiming
    Tolerance can now set it for everyone; its default, User, keeps this);
  - **the enemy height rule** and **Mid-air collisions** (with enemies) become lobby settings.
    Friendly fire covers teammates.
- **Tuning** (format 43, #338): `mp.wave_per_player`, `mp.formation_right_u`, `mp.formation_back_u`, `mp.countdown_s`,
  `net.snapshot_hz` and `net.timeout_s`. The host's tuning is the game's: the host sends its
  numbers at join, so everyone flies by the same rules. (`mp.base_s`, `mp.respawn_s` and
  `mp.sos_confirm_s` went in format 49: the game rules set them, #361.)
- **The base, SOS and escort** (`base.md`): one runway and one SOS for the team in Co-op.
- **Waves** (`flight.md`, Waves): more per player, from the players' middle, never called early.
- **The mission intro** (#233): the co-op opening at the game's start (above, Co-op Escalation);
  none for a late joiner. Tuning `intro.co_op_fly_in_s` and `intro.co_op_glide_s` (format 48).
- **Controllers** (`controller.md`): in multiplayer, L3 is the wheel and Select the scoreboard.
  Each same-PC player has their own pad, rumble and row on the Controller page.

## Edge cases

- **Wrong password, full game, banned, not on the whitelist, ping over the limit, or another
  version:** refused, with the reason.
- **Two players with the same name:** the second is refused (owner, 2026-12-13), unless their
  key, or the name and IP, match the save that has it (The host's powers, Names).
- **Lag:** a laggy player's own plane still answers at once (prediction). Only their view of
  others is late. The targeting gauge and auto-targeting don't aim at that late view: they aim
  at the others flown on to your plane's time (`ClientSync::aim_world`, #391).
- **Players on Windows and Linux together:** supported, and tested (Acceptance).
- **The host on a VPN or LAN:** works with no port forwarding.

## Acceptance

- **Phase 1:**
  - Two to eight players on Windows and Linux, on one LAN and over the VPN, finish a Co-op
    Escalation game together.
  - The team runway, the team SOS and its landings, 30 s at base, the 10 s respawn, waves that
    grow with players, the biggest-threat targeting and the end when all are down work as above.
  - Saves bank on the host, and a lost key gets its save back by name and IP.
  - A wrong version, a wrong password, a full game, a ban, the whitelist and the ping limit refuse
    with their messages; a player silent for 20 s drops out.
- **Phase 2:** chat, the wheel and voice reach the right people, and mute works.
- **Phase 3:** free-for-all and Squadrons games end by their rules; AI seats hand over both ways.
- **Phase 4:** the server program runs a game with no player hosting; same-PC players each fly on
  their own monitor.
- **Unit tests** (each phase adds its own):
  - messages encode and decode exactly, and bad or short packets are refused;
  - a host and a client stepping the same commands agree;
  - prediction replays to the host's state;
  - the team runway and SOS, waves by player count, targeting by threat, and respawns;
  - saves found by key, or by name and IP;
  - the IP list's two modes, and the version check;
  - the win rules;
  - seats handing over.

## Open questions

Phase 1's were answered on 2026-12-12 (owner). Left:

1. **Rank** for planes in the versus modes: the plane's step in its nation's line, its year, or a
   rank the player earns? (phase 3)
2. **Do the versus modes pay** points into the multiplayer save (for kills, plus a win bonus?), or
   are they just for fun? (phase 3)
3. **Planes in the versus modes:** from your multiplayer save, or any plane within the host's
   limits? (phase 3)
4. **A dropped player in free-for-all** reconnects: as a new arrival, or their kills kept?
   (phase 3)
5. **Landing in the versus modes:** is there anywhere to land in free-for-all? Does a Squadrons
   side have a runway that closes, and an SOS? (phase 3)
6. **Players on one PC:** each needs their own name, key and multiplayer save, but a game
   directory has one `multiplayer.txt`. How are they set up? (phase 4)
7. **Same PC's place:** after the server program, or before? (phase 4)
8. ~~**The screens:** the flow above, and the look of each, from a mock-up.~~ Answered: the
   mock-ups were approved on 2026-12-12 and built in #338 PR 6a. (phase 1)
9. **The wheel on the pad:** L3 is the left stick's click, and the left stick flies the plane
    (the right stick is the throttle; in Twin stick the left stick turns and throttles and the
    right one dives and climbs, #399). Which stick points while the wheel is open? Does the plane
    fly on, or hold its controls? Is L3 held, or tapped to open? (phase 2)
10. **The push-to-talk key** and pad button. (phase 2)
