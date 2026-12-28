# Bots and the game rules

Issue #361. Written from the owner's design rounds of 2026-12-14 (eleven rounds, plus the owner's
own list of the game rules). The owner then answered the ten open questions and every proposed
point in fifteen more rounds the same day. Two features designed together, as the owner asked:
**bots**, AI teammates in multiplayer, and **the game rules**, a page of rules the host sets in the
lobby, which singleplayer Escalation gets too.

Marks, as in the other design docs: **(owner)** is the owner's decision; **(proposed)** is a
suggestion for the owner to confirm. Every proposed point has now been confirmed or changed by the
owner, and the owner gave the bots' callsigns; nothing is left open. Numbers not set by a rule are
**(start)** values in `tuning.txt`.

## Purpose

- **Bots:** fill a game's empty seats with AI pilots, so two friends can fly a full squadron, or
  one player can fly Co-op with wingmen. A player who joins later takes a bot's seat, and gives it
  back when they leave.
- **The game rules:** let the host shape the game (how hard, how forgiving, how points are shared)
  without touching `tuning.txt`. Singleplayer gets the same page for its runs.

## Scope

- **In:**
  - the multiplayer GAME RULES page, opened from the lobby;
  - singleplayer's GAME RULES page, opened from the campaign plane screen;
  - bots in Co-op Escalation, and in Versus free-for-all when it comes (phase 3);
  - renaming the aim rules Loose and Tight everywhere;
  - ~~Red-Settings~~ (easier choices shown in red, the looks earned only without them): removed by
    the owner on 2026-12-18 (#389). The looks are earned under any rules.
- **Out:**
  - bots in singleplayer;
  - changing the rules during a battle (owner: lobby only);
  - adding or removing bots during a battle (owner: lobby only);
  - Training: it keeps its own Rules page (`training.md`);
  - Squadrons' seats and bots: specced with phase 3 (owner).
- **Defaults are today's game** (owner): a host or a player who never opens the page plays as
  before. Each row below gives its default. Even on the defaults, a few things differ from today,
  each said where it comes up:
  - **In multiplayer a landing keeps your multiplier** (owner); today it starts a fresh chain
    (`core/seats.cpp`, `landed()`).
  - **The enemy's Auto-aim goes:** Enemy Aiming Tolerance has only Loose and Tight (owner).
  - **The Return Window and the SOS Window run their full time** (owner): an early take-off from
    base no longer shuts the runway, as today's first take-off from a landing does.
  - **The SOS ends only with its window** (owner): today any take-off from a landing ends it, even
    an on-time one after a normal landing made before the call, or before anyone has made an SOS
    landing.
  - **In multiplayer, kills while no player is in the air** pay x1 and build no multiplier
    (owner); today they pay every seat into its chain, at base or down too (`core/seats.cpp`,
    `pay_all`).
  - **The runway dial,** between a window's end and the last lander's take-off, shows the longest
    the wait can still be (owner).
- **Built in steps (owner):**
  1. **Mock-ups** of the new screens for the owner's approval, as multiplayer's were (#338 PR 2):
     the multiplayer GAME RULES page, the bot's prompt and panel, the lobby with bots, the
     scoreboard with a bot, and singleplayer's Rules page.
  2. **The game rules:** the rules in `src/core`, both pages, the lobby wiring, saving them.
  3. **Bots.**

  Each step is a pull request with its own test build.

## The game rules

### Where they are

- **Multiplayer** (owner): a **GAME RULES** button in the lobby.
  - The host changes the rules there **between battles**, without closing the lobby. Players
    open it to read: for them every row is shown, but can't be changed
    (owner).
  - The rules can't be changed during a battle (owner).
  - **Fixed per co-op save** (owner, 2026-12-15; `coop_saves.md`): a Co-op Escalation game is a
    save the host keeps; its rules are the host's to change only until the save's first battle
    takes off, then read-only for everyone, except Runway Usage (Changing Runway Usage later,
    below). (Step 2C, built before this, lets the host change them
    between battles; the co-op saves pull request fixes them.)
  - **The keys** reach it by Up from the right-hand buttons (KICK, BAN, SAVE, LEAVE); Up from
    READY, HANGAR and START goes to the pilot list as before, and Down comes back (owner,
    2026-12-15). The mouse clicks it.
    - **Across from the seats** (#378, owner 2026-12-17): Right in the pilot list goes to GAME
      RULES, and Left on GAME RULES goes back to the seat that was lit (the first time, the last
      pilot's, as Up from the buttons). A player can do this too, and light the seats to look
      (Up from READY or HANGAR, or a click); Enter on a seat does nothing for them, and the
      seats' actions stay the host's.
  - **Its words** (owner, 2026-12-15): lit, the line under the buttons says *Modify game rules.*
    (the host) or *Read game rules.* (a player); the key line is ARROWS OR MOUSE   UP: SELECT
    SEATS   ESC: CLOSE LOBBY for the host, and (since #378) ARROWS OR MOUSE   UP: SELECT
    SEATS   ESC: LEAVE for a player. In the list it's UP/DOWN: SEAT   ENTER: CHOOSE   RIGHT:
    RULES   ESC: BACK for the host, and UP/DOWN: SEAT   RIGHT: GAME RULES   ESC: TO THE BUTTONS
    for a player, with no line under the buttons for a player's lit seat. A change of the rules
    tells a player whose Ready it cancelled: RULES CHANGED - READY CANCELED, until they're Ready
    again (owner).
  - Host setup's OPEN LOBBY and BACK stay where they were (owner, 2026-12-15). `--host` without
    a lobby (the developer's start) flies the default rules (owner).
  - **Host setup keeps only the game's connection:** Mode, Players, Password, IP list, Ping limit
    and Port. Its game rows (Enemy, Friendly fire, Teamkill penalty, Enemy aim, Enemy collisions)
    move to GAME RULES (owner).
  - The host's rules are remembered for next time in `multiplayer.txt`, as Host setup's are
    (owner). (Since co-op saves, each save keeps its own instead: `coop_saves.md`.)
  - A kept `multiplayer.txt` reads its old values as the nearest new ones (owner): `host.enemy`
    → that nation alone ticked; `host.friendly_fire` on → All, off → None;
    `host.enemy_collisions` on → On, off → Enemies Only; `host.enemy_aim` forgiving or auto →
    Loose, strict → Tight; `host.teamkill_penalty` on → 1:1 (today's penalty, the downed plane's
    kill value, goes), off → None.
  - A change to a rule clears everyone's Ready and stops the countdown, so nobody starts under
    rules they haven't seen. The lobby's settings panel shows a short summary of the rules (owner):
    only the rules changed from their defaults; DEFAULT RULES when none is;
    and past the panel's lines, + N MORE (owner).
- **Singleplayer** (owner): below, Singleplayer's page.

### The page

- **Three sections**, in this order: **Gameplay**, **Spawning and base**, **Points and scoring**.
- **Each row** is changed with Left and Right, as on Host setup. The line under the page says what
  the lit row's choice does: the hints below, in the owner's words.
- **Sub-rows:** a row that belongs to another sits indented under it. One that applies only to
  some of its parent's choices is shown only then (Delay) or greyed (the others), as each row
  says. As everywhere, a greyed row is never lit.
- **Reset to defaults** at the bottom, above **Back** (owner).
- **It scrolls** (owner), keeping the lit row in view, as the slot list does: it's longer than the
  screen.
- **Spacing** (owner, from the step-1 mock-ups): a blank line between the sections, a gap between
  the options, and a much smaller one between an option and its sub-rows, so they read as one.
- **One style for both pages** (owner, from the step-1 mock-ups): a large framed panel over the
  screen it opens from (the lobby, or the campaign plane screen), shaded behind. With Navigation
  Tips off the list also takes the key line's room.
- Every choice is drawn alike: no value shows in red (Red-Settings removed, owner 2026-12-18, #389).

### Gameplay

- **Enemy Nation(s):** a tick for each nation the enemy can be: United States, Germany, United
  Kingdom, Japan (the owner's confirmation pending). Default: **Germany**.
  - On the page (owner): a heading row, then an indented row for each nation with its box; Enter
    or Left/Right ticks the lit one.
  - With more than one ticked, **each enemy fighter** picks one of them at random (owner), so a
    wave can hold Bf 109s and Spitfires together.
  - At least one stays ticked: the last tick can't be taken off.
  - The flak guns pick from the ticked nations the same way, one at random each (owner).
  - A raid (when bombers come back, #248) is one nation, at random among those ticked (owner,
    2026-12-15), its escorts too.
  - Players may fly a nation they fight, as today (`multiplayer.md`).
- **Enemy Fighting Style:** Turn-Fight / Climb & Dive / Hit & Run / Mixed. Default: **Mixed**.
  - Every enemy fighter of the waves flies that style. They're today's three styles
    (`flight.md`): Turn-Fight is the turn-fighter, Climb & Dive the dive-and-climb, and Hit & Run
    the head-on (owner). Mixed is today's random pick for each fighter.
  - The style covers every enemy fighter (owner): a raid's escorts too, and an attack plane once
    it's provoked into hunting (today each draws a random style for that). Bombers, and attack
    planes on their run, fly their own duty.
- **Wave Scaling:** 1:4 / 1:2 / 1:1 / 2:1. Default: **1:1**.
  - Hint: *1:4: a quarter of the enemies. 1:2: half the enemies. 1:1: standard scaling. 2:1:
    double the enemies.*
  - It scales **the whole wave** (owner): the wave's size after every player's and bot's add
    (`multiplayer.md`, Waves) times ¼, ½, 1 or 2. So even one player meets more or fewer.
  - Rounded half up, never below 1 (owner). The most enemies in the air at once (6, and its
    per-player share) is scaled the same way (owner).
- **Friendly Fire:** None / Collisions Only / Weapons Only / All. Default: **All** (today's On).
  - What teammates, players and bots, do to each other.
  - **Weapons:** rounds, bombs and their blasts, and rear gunners' rounds (owner: Weapons, not
    only bullets).
  - **Collisions:** teammates can run into each other.
  - **None:** both pass through, as the SOS escort's do today.
  - **Penalty** (a sub-row): 1:1 / +1:-1 / None. Default: **None**. Greyed under Friendly Fire
    None. Below, Teamkills.
- **Enemy Aiming Tolerance:** Loose / Tight. Default: **Loose**.
  - The height rule for the enemy's rounds: today's Enemy aim. Loose is today's Forgiving (a
    round hits within ±10 u of a plane's height), Tight today's Strict (±3 u). Tight makes the
    enemy miss you more.
  - **Today's third choice for the enemy, Auto-aim, goes:** the owner's list has only Loose and
    Tight. A kept `enemy_aim = auto` (`settings.txt`) or `host.enemy_aim = auto`
    (`multiplayer.txt`) reads as Loose (owner): auto-aimed rounds are tested with the forgiving
    band, and Tight would make the game easier.
- **Player Aiming Tolerance:** None / Loose / Tight / User. Default: **User**.
  - The height rule for every player's own rounds.
  - **None:** auto-aim (owner): rounds angle toward the target's height, so no tolerance is
    needed.
  - **Loose** and **Tight:** every player's rounds follow that rule, whatever their own Options say.
  - **User:** each player's own Options > Gameplay > Aiming Tolerance, as today.
  - Under None, Loose or Tight, your own Aiming Tolerance waits in Options until a game under User.
    (The G key, which cycled it and named the host's rule instead, went with #433.)
  - **Your gauge follows the rule in force** (#441, v0.1.1-3): the targeting gauge's green rim and
    the red level bars go by the game's rule, or your own under User.
  - **Joining a seat whose last plane is still falling** (#440, v0.1.1-3): your own Aiming Tolerance
    is kept with your other requests until the seat is yours.
  - This puts the players' aim rule in the lobby, which `multiplayer.md` had left to each player
    (owner, 2026-12-12); User keeps that as the default.
  - **Bots' rounds** follow the Enemy Aiming Tolerance, as every AI pilot's do today, the SOS
    escort's included (owner).
- **Collisions:** Off / Enemies Only / On. Default: **On**.
  - Collisions **with and among enemies**. Teammates with each other are Friendly Fire's.
  - **Off:** nothing collides with an enemy, and enemies pass through each other.
  - **Enemies Only:** enemies collide with each other, and nothing else does with them (owner).
  - **On:** players and bots collide with enemies too, as today (today's Enemy collisions On;
    enemies always collide with each other today). The SOS escort follows this row as the players
    do (owner).
  - **Today's Off is the new Enemies Only:** today's option stops only your collisions with
    enemies, and enemies still collide with each other. The new Off is new.

### Teamkills

- **What a teamkill is** (owner, 2026-12-21, #423; until v0.1.1-3 it went by the most damage in
  that life): a plane that **damage sent down** when the **last hit before that** was a
  teammate's.
  - **Sent down by damage** (owner) means any of these:
    - it's falling: a wing or the tail off, or the pilot killed;
    - every engine it has is destroyed, by hits or a fire. It counts the moment the last engine
      dies, though a player's plane glides and may still land. A landing clears it;
    - its tank runs dry while it's leaking from a holed fuselage.
    - A tank that ran dry with no leak is a plain glide, the pilot's own doing. After that only a
      fall (a wing, the tail or the pilot) sends the plane down. A hole in the empty tank or a hit
      on the stopped engine doesn't (owner).
  - Any hit counts: rounds, bomb and rocket blasts, and collisions. A hit that does no damage
    doesn't (owner).
  - A collision comes after the tick's rounds and blasts, as it does in the game.
  - Hits on a plane already sent down don't count. An enemy shooting a plane a teammate sent down
    doesn't take the teamkill away, and a teammate shooting one an enemy or flak sent down doesn't
    make one.
  - A plane that wasn't sent down by damage is nobody's teamkill: one flown into the ground while
    still flyable, or run dry without a leak.
  - The one rule covers the scoreboard's count and every Penalty. An enemy's kill still counts
    for whoever did it the most damage.
  - Leaving the game is nobody's teamkill.
- **Penalty** (owner):
  - Hint: *1:1: the guilty party is docked the points the victim lost. +1:-1: the victim keeps
    their points, and takes up to the points they would have lost from the guilty party. None: the
    victim keeps their points and multiplier, and the guilty party loses none.*
  - **1:1:** the victim loses their unbanked points, as in any crash. The guilty player loses the
    same amount from their unbanked points, down to 0.
  - **+1:-1:** the victim keeps their unbanked points, **and** takes up to the same amount from the
    guilty player's unbanked points (owner). Example: the victim had 400, the guilty player 300.
    The victim ends with 700, the guilty player with 0.
  - **None:** a teamkill costs nobody anything (owner, 2026-12-21, #423; it was "the victim loses
    their unbanked points as in any crash" until v0.1.1-3).
    - **The victim keeps their unbanked points and their multiplier,** as on a landing. Under
      Timed its timer runs on while they're down, and, as on a landing, the multiplier carries on
      only while a player is in the air.
    - **The guilty party loses nothing.** The teamkill is still counted.
    - **Under Persistent** the victim's death resets nobody's multiplier.
  - Only unbanked points move; banked points never do (owner, as today's penalty).
  - It replaces today's penalty (the downed plane's kill value).
- **Bots** (owner): a bot shooting down a player, or a player shooting down a bot, is counted on
  the scoreboard as a teamkill, but no points move.
  - A player downed by a bot keeps or loses their own unbanked points as the Penalty says for a
    victim (lost under 1:1; kept under +1:-1; kept with their multiplier under None, #423), but
    nothing is taken from a bot or paid by one. A bot downing a bot is counted, and nothing more
    (owner).

### Spawning and base

- **Life Rule:** Permadeath / Wave Clear / Time Delay / Instant. Default: **Time Delay**.
  - Hint: *Permadeath: no respawning. Wave Clear: respawn when the wave ends. Time Delay: respawn
    after an amount of time. Instant: respawn immediately.*
  - **Delay** (a sub-row, shown only under Time Delay, owner): 5 s to 60 s in steps of 5. Default
    **10 s**. It counts from the crash, as today's respawn does.
  - **Permadeath:** shot down, you're out until the game ends. Leaving and joining again doesn't
    bring you back (owner): the host knows you by your key (and by name and IP, as for saves), and
    you watch the battle until the next game. A player out for good still counts as in the game
    for the waves' size (owner, 2026-12-14), so losing players makes it harder. Leaving while
    flying counts as out too, and Once per Player's spent SOS is kept the same way, by key or by
    name from the same IP (owner, 2026-12-15).
  - **Wave Clear:** you take off again when the current wave is cleared. Shot down in the break
    between waves, when no wave is in the air, you take off at once (owner).
  - **Instant:** you take off again the moment your plane hits the ground.
  - Respawning takes off from your formation spot, as today.
  - **The message strip** while you're down (owner, 2026-12-14; it replaces today's `RESPAWN IN 7 -
    WATCHING OSPREY`): Permadeath `DEAD - WATCHING: OSPREY`, Wave Clear `OUT: STAND-BY -
    WATCHING: OSPREY`, Time Delay `OUT: 7 - WATCHING: OSPREY` (the respawn's countdown).
    Left/Right still switch whom you watch.
  - **Bots** follow it too (owner).
  - **The game ends** when every player is down at once, as today (owner): bots don't keep it
    going. Under Permadeath, that's when the last player is shot down. (Under Wave Clear, every
    player down at once ends it too, even mid-wave.)
- **Runway Time:** 15 s / 30 s / 45 s / 60 s. Default: **30 s**.
  - How long a plane stays at base after a landing, before it's put back in the air (today's
    30 s). It covers every landing, SOS landings too, players and bots (owner: "all
    encompassing"). It's the Hangar's clock at base.
- **Runway Usage:** Once / Cooldown / Open. Default: **Cooldown**.
  - Hint: *Once: one use per wave. Cooldown: the runway reopens with time. Open: the runway is
    always usable.*
  - **The runway is open** when the game starts.
  - **Return Window** (a sub-row; greyed under Open): 15 s / 30 s / 45 s / 1 min / 1.5 min / 2 min.
    Default **30 s**. Hint: *How long players have to land after the first player lands.*
    - The **first landing** while the runway is open starts it: a player's or a bot's (owner).
      Everyone who lands before it ends gets a normal landing. When it ends, **the runway shuts**.
    - **It closes early** once every plane that landed in it has taken off again and nobody flying
      is left who hasn't landed in it (owner, 2026-12-14): players down or joining don't count,
      and if the last who could still land is shot down, it closes then. While someone can still
      land, it runs to its end.
  - **Once:** one use **per wave** (owner). After the window the runway stays shut until **the
    wave is cleared** (owner): it opens the moment the wave's last enemy is down, so the break
    between waves can be used to land. A wave cleared while the window is still running counts
    (owner, 2026-12-14): the runway stays open when the window ends, and the next wave starts with
    a fresh use.
  - **Cooldown:** the runway opens again after the **Runway Cooldown**.
    - **Runway Cooldown** (a sub-row; only under Cooldown): 30 s / 45 s / 1 min / 1.5 min / 2 min
      / 2.5 min / 3 min. Default **2 min**.
    - It counts from **the last take-off** of the planes that landed in that window (owner), or
      from the window's end if someone could still land until then (owner, 2026-12-14; the window
      closing early, above).
  - **Open:** the runway is never shut. There's nothing for an SOS to open, so the SOS rows are
    greyed (owner).
  - While the runway is shut, the dashboard's runway dial and lamp, and the strip's RUNWAY CLOSED,
    work as today (`base.md`). Between the window's end and the last lander's take-off, when the
    cooldown hasn't started, they show the longest it can still be: that lander's time left at
    base plus the cooldown (owner). Under Once, the dial shows full and the strip says **RUNWAY
    CLOSED - CLEAR THE WAVE** (owner). The step-1 mock-ups settle the look. The secret planes'
    small runway screen, which has no dial, reads CLOSED then (owner, 2026-12-15).
  - Each enemy bomber reaching the base adds 30 s while the runway is shut, as today (owner;
    asleep while bombers are out of the waves). What it does under Once (no timer), or before a
    cooldown has started, is decided with #248, when bombers come back (owner).
  - **The windows run their full time** (owner): an early take-off (the base panel's Take off)
    doesn't end the Return Window, so a teammate leaving base early never shuts the runway on
    someone still coming home.
  - **Against today:** today the runway shuts at **the first take-off from a landing**, for 2
    minutes. That take-off comes after 30 s at base, or sooner with the base panel's Take off. So
    the Return Window's default matches today when the first lander stays their 30 s, and differs
    only when someone leaves base early. (The SOS differs more: Scope.)
- **SOS:** Disabled / Once per Game / Once per Player / Every Wave / Unlimited. Default: **Every
  Wave**. Greyed under Runway Usage Open.
  - Called only while the runway is shut, as today; it opens the runway and calls the escort.
  - **Once per Game:** one SOS for the team for the whole game (owner).
  - **Once per Player:** each player one SOS for the whole game (owner). It sticks to the
    player, by their key as Permadeath does (owner, 2026-12-14): leaving and joining again doesn't
    give a new one; a new player in that seat has their own.
  - **Every Wave:** one for the team each wave (today).
  - **Unlimited:** any time the runway is shut (owner).
  - **Disabled:** none.
  - **Bots' calls** (below, Bots) use the team's SOS under Once per Game and Every Wave, and can
    come any time the runway is shut under Unlimited. Under Once per Player bots get none of their
    own, so they can't call (owner).
- **SOS Voting:** Open / Democratic. Default: **Democratic** (today). Greyed under Runway Usage
  Open, or SOS Disabled.
  - Hint: *Open: the SOS is called when anyone calls it. Democratic: all players must confirm the
    SOS.*
  - **Democratic** is today's confirming (`multiplayer.md`, SOS): every other player flying must
    hold SOS to confirm. Bots flying vote too (owner; below, Bots). A bot's no ends the call at
    once, and the strip says so (owner): OSPREY CALLS SOS - ROBIN SAYS NO.
  - **Vote Timer** (a sub-row; greyed under Open): 10 s / 15 s / 20 s / 30 s. Default **15 s**.
    How long the others have to confirm before the call lapses.
- **SOS Window:** 15 s / 30 s / 45 s / 1 min. Default: **30 s**. Greyed under Runway Usage Open,
  or SOS Disabled.
  - Hint: *How long players have to land after the first player lands under the SOS.*
  - The SOS opens the runway until it's used: the **first SOS landing** starts this window, and
    everyone who lands in it gets an SOS landing (half the sortie banked, no Hangar, as today).
    When it ends, the runway shuts again (owner): under Cooldown its cooldown counts from the last
    of those take-offs, as after a normal window; under Once it stays shut until the wave is
    cleared.
  - It runs its full time, as the Return Window does (owner). Against today: today the SOS ends at
    the first take-off from any landing, even a normal one made before the SOS was called.
  - The escort comes and goes as today (`base.md`, The escort).

### Points and scoring

- **Points:** Individual / Split / Shared. Default: **Shared** (today).
  - Hint: *Individual: players earn their own points. Split: points earned are split between
    players. Shared: all players earn full points.*
  - **Individual:** a kill's value goes only to the player credited with the kill (the most damage,
    as today).
  - **Split:** a kill's value is divided evenly among **the players flying** when it's made (owner).
    Each share is rounded half up (owner).
  - **Shared:** every player gets its full value, as today.
  - **Bots' kills** (owner): under Shared they pay every player in full; under Split they're split
    among the players flying; under Individual a wingman's pay the player it flies with, and a
    hunter's are split with everyone (owner). "Everyone" is Split's: the players flying (owner).
    A Wingman-then-hunter's kills while it hunts, and a Bomber hunter's, pay as a hunter's
    (owner). Under Individual, a Wingman guarding another player while its own isn't flying pays
    the player it guards (owner).
  - A flak gun destroyed pays by the same rule as a kill (owner).
  - **While no player is flying,** "the players flying" (Split, and a hunter's kills under
    Individual) means every player at base or waiting to respawn (owner). Joiners are left out
    (owner, 2026-12-14): they earn from their take-off under every Points rule.
    Such kills pay at x1 (Multiplier, below).
  - Whatever a player is paid goes into their own multiplier, as today.
- **Banks:** Individual / Shared. Default: **Individual** (today).
  - Hint: *Individual: points are banked by each player. Shared: players bank points into a shared
    pool.*
  - **Shared** makes the co-op save's **vault** (the owner's word), **never split** (owner,
    2026-12-15; `coop_saves.md`, which replaces the purse split at a game's end planned before):
    - every landing's banked points (after the bonuses) go into the vault, whatever the nation of
      the plane flown;
    - anyone in the save spends it in the Hangar, on any nation's planes and fits, as much as they
      like: one player can spend all of it (owner);
    - what they buy goes into their own data file in the save;
    - The Hangar shows VAULT in place of the player's points. The host keeps the vault and
      checks every purchase from it, as it checks a save's (`multiplayer.md`, Your game never
      writes your save).
  - **Individual** keeps each player's points in their own data file for the save (owner,
    2026-12-15).
- **Multiplier:** Timed / Per Wave / Persistent. Default: **Timed**.
  - Hint: *Timed: the multiplier climbs with kills within a time frame; each kill resets the timer.
    Per Wave: the multiplier resets when the wave ends. Persistent: the multiplier climbs until a
    player is shot down.*
  - **Mult. Timer** (a sub-row; greyed unless Timed): 10 s / 15 s / 20 s / 30 s / 45 s / 60 s.
    Default **20 s** (owner; today's `score.chain_window_s`).
  - **Timed:** today's chain: a kill within the timer of the last raises the multiplier.
  - **Per Wave:** it climbs with every kill until the wave is cleared, then starts again.
  - **Persistent:** it climbs until **any** player is shot down, which resets **everyone's**
    (owner).
  - **In multiplayer, under all three** (owner):
    - a landing **keeps** your multiplier. This changes today's Co-op, where a landing starts a
      fresh chain (`core/seats.cpp`, `landed()`), so it differs from today even on the defaults;
    - it carries on only while **at least one player is in the air**. When every player is off the
      air at once (at base, waiting to respawn, or joining; owner), everyone's resets;
    - a bot in the air doesn't keep it going (owner).
  - **Being shot down** resets your own multiplier under Timed and Per Wave, as today (you lose
    your unbanked points too; owner). Under Persistent it resets everyone's (owner). A **bot** shot
    down resets nobody's (owner), and neither does a teamkill under Penalty None: the victim keeps
    their multiplier and points (Teamkills; owner, 2026-12-21, #423).
  - While no player is in the air, kills (bots' kills, or a falling player's rounds) pay at x1 and
    don't build anyone's multiplier (owner).
  - The steps stay as today: x1, x1.5, x2 … up to x4.

### Singleplayer's page

- **Where** (owner): a **Rules** button on the campaign plane screen, as Training has. The
  buttons become Fly, Rules, Reset progress, Quit (owner). Its hint: ENTER: SET THE GAME RULES
  (owner, 2026-12-15).
- **The mouse wheel** scrolls the list; the lit rule stays where it is until it's pointed at or a
  key moves it (owner, 2026-12-15).
- **RESET TO DEFAULTS** resets every rule of the slot, the German pilot's enemy ticks too, even on
  an Allied pilot's page where they don't show (owner, 2026-12-15).
- **Kept per save slot** (owner): each slot keeps its own rules, so one slot can be a hard run and
  another an easy one. New slots start on the defaults. They're **fixed once the slot's first
  campaign run takes off** (owner, 2026-12-15; Training never fixes them); a slot from before the
  rules is fixed at once (owner). After that RULES shows them read-only (`coop_saves.md`), except
  Runway Usage (below). Until then the page warns, in yellow under its title.
- **Changing Runway Usage later** (#481; asked for by Newton667, who passed on the owner's approval,
  2026-12-26): once a save has flown, **Runway Usage** and its two sub-rows, **Return Window** and
  **Runway Cooldown**, still change: how often the runway shuts, and for how long. The next battle
  flies by them.
  - **When:** between battles, never during one: a slot's on the plane screen's RULES, a co-op save's
    in the lobby's GAME RULES, by the host. A change there cancels everyone's Ready, as before the lock.
  - **Everything else stays fixed,** Points and **Banks** above all: points already banked are in each
    pilot's save or in the vault, so changing Banks would upset who has what. The save takes only
    those three rules from the page (`with_runway`), whatever the page says. Runway Time (how long you
    stay at base) and the SOS rows stay fixed too, and there's no RESET TO DEFAULTS.
  - **The page:** opens on Runway Usage, only those rows have `<` and `>`, and under the title it says
    **LOCKED, EXCEPT RUNWAY USAGE** (a slot's had no line there once fixed: owner, 2026-12-15). Before the first battle the yellow warning reads **! ONLY RUNWAY
    USAGE CAN BE CHANGED LATER !** (it was RULES CANNOT BE CHANGED LATER, owner, 2026-12-15).
  - **The lobby's line** for a host with GAME RULES lit is then *Modify Runway Usage.*; BACK's hint says
    "Rules are locked, except Runway Usage. Back to the lobby."
  - **Saves from before this** can change them too: the lock is saved as it was.
- **Its rows:**
  - Enemy Nation(s): only the other side's nations (owner).
    - An Axis pilot chooses the United States, the United Kingdom, or both; an Allied one, since
      Japan flies (`japan.md`; the owner's confirmation pending), Germany, Japan, or both. Default:
      both.
    - **One nation per run** (owner): with both ticked, a run picks one of them at random and
      fights only it, as today. (Multiplayer mixes them fighter by fighter, above.)
    - A slot flies every nation (the plane screen's nation tab), so it keeps both sides' ticks. A
      slot from before Japan has none for an Allied pilot, so it counts as both ticked, its rules
      fixed or not. (Until Japan, the row showed Germany, unchangeable: owner.)
  - Enemy Fighting Style, Wave Scaling, Enemy Aiming Tolerance and Collisions, as above.
  - Runway Usage (no Return Window: one pilot) and Runway Cooldown.
  - SOS: Disabled / Once per Game / Every Wave / Unlimited.
  - Multiplier and Mult. Timer.
- **Not on it:**
  - Friendly Fire, Penalty, SOS Voting, Points and Banks (one pilot);
  - Player Aiming Tolerance: your aim stays in Options (owner);
  - the Life Rule: singleplayer stays Permadeath, a crash ends the run (owner);
  - Runway Time: singleplayer's battle waits while you're at base (`base.md`);
  - SOS Window: the SOS opens the runway until you land, as today (owner).
- **Options > Gameplay** (owner): Aiming Tolerance stays there. Enemy Aim and Collisions leave
  Options for the game rules.
  - The first time an **older slot** (saved before the game rules) is loaded, it takes their
    values from `settings.txt` (owner):
    `enemy_aim` forgiving or auto becomes Loose and strict becomes Tight; `mid_air_collisions` on
    becomes On and off becomes **Enemies Only** (today's Off).
  - `settings.txt` **keeps carrying** `enemy_aim` and `mid_air_collisions`, though Options no
    longer shows them, so an older slot imports them whenever it's first opened, however late
    (owner). A save file is only touched when it's opened.
  - A slot that comes in with Tight or Enemies Only keeps them, its rules fixed at once (owner,
    2026-12-15). It still earns the looks (Red-Settings removed, #389).
  - A slot whose rules were written by v0.1.1-pre.18 or pre.19 (no lock mark) counts as fixed
    (owner, 2026-12-15).
- **Training** keeps its own Rules page. Its runway and SOS keep today's numbers, and its enemy aim
  and collisions come from the slot's game rules (owner).
- **The multiplier alone:** a landing is everyone on the ground, so in singleplayer a landing
  resets it under every choice, as today; Persistent lasts until you land.

### The looks under any rules (Red-Settings removed)

- **Removed (owner, 2026-12-18, #389):** Red-Settings is gone.
  - No choice is drawn in red: not on the lobby's GAME RULES, not on singleplayer's Rules page,
    and not in the lobby's summary.
  - The Ace and Tour Complete looks (`paint_unlocks.md`) and the bests (BEST n in the looks' goals)
    are earned under any game rules, in singleplayer and multiplayer alike, as points and planes
    always were.
- **History:** until #389, each choice easier than the defaults showed red and stopped the looks
  and bests for that run or game (owner, 2026-12-14 and 2026-12-15). Those choices were:
  - 1:4 or 1:2 waves;
  - Tight enemy aim;
  - Collisions Off or Enemies Only;
  - an Open runway, or a Cooldown under 2 min;
  - Unlimited SOS;
  - in multiplayer: Player Aiming Tolerance None, an Instant life rule or a Time Delay under 10 s,
    a Return Window or SOS Window over 30 s, and Open SOS voting.

### Aim rule names

- **Forgiving becomes Loose, Strict becomes Tight, everywhere** (owner): Options > Gameplay's
  Aiming Tolerance, the game rules. Options' third choice for your own aim
  stays AUTO-AIM; the enemy's Auto-aim goes (above).
- `settings.txt` and `--height-rule` read the old names too, so nothing kept breaks, and files are
  written with the new names (owner).

## Bots

### Filling a seat

- **In the lobby** (owner), the host clicks an empty seat (a "—" row in the pilot list), or lights
  it from the keys, and is asked whether to fill it with a bot: **ADD A BOT?**, YES or NO, and
  nothing more (owner, from the step-1 mock-ups; it was FILL THIS SEAT WITH A BOT?). Yes opens
  **the bot's panel**, set per bot (owner). The look of the prompt, the panel and the bot's rows
  (WINGS FOR OSPREY, BOT, below) is settled by the step-1 mock-ups.
  - **BEHAVIOUR:** Hunter / Wingman / Wingman, then hunter / Bomber hunter. Bomber hunter is greyed
    until bombers are back in the waves (owner). A new bot starts as a **Wingman** (owner), on the
    host, whose plane PLANE copies.
  - **SKILL:** Rookie / Seasoned / Veteran / Ace (owner). A new bot starts **Seasoned** (owner).
  - **PLANE:** whose plane it copies, picked from the players (owner), the host's by default
    (owner). A Wingman, or Wingman then hunter, copies **the player it flies with** (owner), so
    for them this row picks that player: WINGS FOR OSPREY.
- Lighting a bot's row later and pressing Enter (or clicking it) reopens its panel, with
  **REMOVE**; KICK, BAN and SAVE are greyed for a bot. Only the host fills, changes and removes
  bots. Bots are always Ready (owner).
- **Lobby only** (owner): bots are added, changed and removed only in the lobby, never during a
  battle. So during a battle a bot's row on the PLAYERS page has KICK and BAN greyed too.
- **Bots take seats:** the Players setting (the most players) counts players and bots together.
- **Co-op saves** (`coop_saves.md`; owner, 2026-12-15): a save keeps **no bots**. The host fills
  seats afresh each session. Bots aren't rules, so a save's locked rules don't lock them: the host
  adds, changes and removes them in any lobby. The save list's PILOTS counts players only.
- **Built** (#361 step 3, PR 3A):
  - The host lights a free seat ("—") from the keys or with a click. Its hint reads **Enter: add
    a bot here.** (proposed).
  - A bot's panel steps BEHAVIOUR and SKILL with Left and Right. PLANE goes round the players in
    the game.
  - Enter on a setting does as ADD BOT or DONE.
  - `--seats N --bots` (with `--bot hunter|wingman|wingman-hunter` and `--bot-skill
    rookie|seasoned|veteran|ace`) flies bots in a shot. `--host --lobby --bots` fills every free
    seat with one as the lobby opens.

### What a bot flies

- **The copied player's plane and fits** (owner). If that player changes plane or fits at base,
  the bot takes the change at its next take-off (owner).
- **That player leaves the game:** the bot keeps the plane and fits it last copied (owner). The
  same in the lobby, before any battle: it keeps their plane, and a Wingman becomes a Hunter
  (owner, 2026-12-16). Its panel's PLANE row then shows the plane it kept until the host picks a
  player; picking a wingman's behaviour with none picked picks the host.
- It flies that plane's **plain** look (owner), as enemies and the escort do, so the earned looks
  stay the players' own.

### Behaviour

As the owner picked them from the rounds' descriptions. Every bot flies **Turn-Fight**, as the
escort does (owner, 2026-12-16).

- **Hunter:** goes after the enemies on its own, picking its own targets, like a player. Since
  #375 it commits to a target, and picks threats to a teammate first, then its best shot ("Flying
  and fighting like a player", below). Until #375 it picked the nearest enemy plane and kept it
  only until its next look. **With no enemy up** (between
  waves), it forms up on the nearest player flying until enemies come (owner, 2026-12-16).
- **Wingman:** keeps station on its player's wing, as the SOS escort keeps station on the players
  (`base.md`), and breaks off to fight enemies near that player, its player's attackers first
  (#375, below).
  - **While its player isn't flying** (at base, waiting to respawn, or joining), it guards **the
    nearest other flying player** the same way, and goes back to its own player when they're in
    the air again (owner).
  - **While no player is flying** (all at base, down or joining), it circles the base and fights
    what comes near it, until a player takes off (owner).
  - **Its player leaves the game:** it becomes a **Hunter** (owner), keeping the plane it last
    copied.
- **Wingman, then hunter:** a Wingman that hunts on its own while its player is at base, waiting
  to respawn or joining (owner).
- **Bomber hunter** (greyed for now): goes for the bombers and attack planes making for the base
  first, and fighters only when none are left.

### Flying and fighting like a player (#375)

The owner's playtest (2026-12-16): "By wave 3, with 8 players the wave is completely overrun with
enemies". Bots count as players for wave size, but a fixed-seed measure showed they couldn't carry
their share. Seven Seasoned Hunters, with your plane unhurt and unarmed, got 14 kills for 8 losses
and only reached wave 3 after 5½ minutes. Ace did no better, and seven Wingmen got 3 kills in 6
minutes. The owner asked for bots that "maneuver like the player". The answers below are from
three design rounds (owner, 2026-12-16), for **bots only**: enemy pilots and the SOS escort fly as
before.

- **Maneuver** (Space, `design/flight.md`): a bot holds it **when it needs the turn**, like a good
  player. That's while the turn it wants is past its skill's angle (either way, so a big
  reversal counts too and it rolls over fast) and it has speed to spare. During a break it holds
  Maneuver whatever the angle. It lets go to win speed back. It's never held as the dive brakes.
- **A Hunter commits** to its target until it's down or clearly out of reach. When it picks,
  **threats come first**: an enemy attacking a player or a bot. Otherwise it picks the enemy it
  has the best shot at, near and close to its nose.
- **A Wingman goes for its player's attackers** first: the enemy on or closing on its player's
  tail, kept until it's down or gone. Then it goes for others near its player, committed to them
  too. It goes back to the wing when none are near.
  - **An attacker outranks the rest** (owner, 2026-12-17). If a Wingman is fighting an enemy
    that isn't attacking its player and another enemy gets on its player's tail, it switches to
    that one. If it's already fighting one of its player's attackers, it finishes that one first.
  - **Once seen, an attacker stays an attacker** (owner, 2026-12-17). An enemy the Wingman has
    seen on its player's tail, and is fighting, counts as its player's attacker until it's down or
    gone, even while its nose swings off the player in the turn fight. At a new pick, only enemies
    attacking its player at that moment count (below). Measured with seven Seasoned Wingmen over
    four runs: 85 kills with this, against 61 if it re-checks every moment. Re-checking, they
    flip between attackers. It forgets that attacker when it guards another player, or itself.
  - **After defending itself, it fights on** with the enemy it turned on, until that enemy is down
    or gone, then picks again, with its player's attackers first (owner, 2026-12-17). As with any
    enemy that isn't attacking its player, an enemy that gets on its player's tail meanwhile takes
    it off that fight. Going back
    to its player's earlier attacker instead put Ace Wingmen below Seasoned again: over 8 runs of
    7 Wingmen, kills were 165 / 188 / 161 for Seasoned / Veteran / Ace that way, and
    161 / 212 / 190 fighting on.
- **It aims like the targeting gauge.** It uses the gauge's sums, but leads its target as if it
  flew straight on, where a player's gauge leads it round its turn (#468), and fires when they say
  the shot would hit, out to its guns' real reach. Its skill sets how far off it is, and
  since #432 how often it misreads its shot (`skill.md`).
- **It defends itself.** With an enemy on its tail, it breaks hard with Maneuver, turns the fight
  round and takes that enemy as its target. Its skill sets how soon it notices.
  - **It finishes the shot first** (owner, 2026-12-17). While its own target is in its sights
    (within its guns' reach and 30° of its nose, `bots.shot_deg`), it holds off the break. If
    the enemy is still on its tail once the shot is over, it breaks at once, since the noticing
    time has already counted.
  - **Why:** most enemies behind a bot are only passing; 97% are gone within 1 s. Before
    this rule, an Ace noticed them after 0.3 s and dropped its own fight about 7 times a minute,
    so seven Ace Wingmen got fewer kills than seven Seasoned ones (123 against 157 over 8 runs).
    Measured with the rule: 189 against 161, with the notice times unchanged.
- **Strength** (owner): a **Seasoned** bot is about **an average player**. It wins most fights
  against waves 1–3, and seven of them clear wave 3 at 1:1 with 8 seats on their own. Fixed-seed
  measures in `tests/test_bots.cpp` keep this true. They're limited, not balance data.
- **Its own collision look-ahead, the same at every level** (owner, 2026-12-17): (start) 0.4 of
  the full look-ahead, 0.6 s (`bots.avoid_share`).
  - **Why:** the first build kept #361's look-ahead (the wave's, an Ace's full). Measured, a
    bot that looks further ahead spends more of each fight swerving away from the plane it's
    chasing. In a duel that was Ace 29% of the time, Veteran 27%, Seasoned 22% and Rookie 2%, so
    the skills came out in the wrong order: Rookie squads beat Ace squads, and seven Seasoned
    couldn't clear wave 3.
  - **With 0.4,** every target above is met, and collisions stay rare: 0 to 2 in three
    6-minute runs. With no look-ahead at all, there were about 20.
  - Skill shows through aim, Maneuver, speed and noticing attackers instead.
- **Wave Scaling stays 1:1** by default (owner). 1:2 can be picked in GAME RULES.

### Skill

- **One ladder of ten levels** (owner, 2026-12-22, #432; `skill.md` has every number and what each
  level does badly). It replaced the numbers here: Rookie, Seasoned and Veteran aimed as the enemies
  of waves 1, 4 and 7, an Ace a step past any, and each had its own Maneuver, speed and noticing.
  All four played almost the same, and none ever wasted a shot.
- **Four fixed levels** (owner): Rookie 1, Seasoned 4, Veteran 7, Ace 10. A bot's skill doesn't
  change with the waves, and its plane is the copied player's, whatever the wave.
- **An Ace gets about 3 times a Rookie's kills** (owner).
- **The panel's hints** say what each is like: "Misses a lot, flies clumsily and picks its fights
  badly.", "About as good as an average player.", "Shoots straight, flies well and helps where it's
  needed." and "Rarely misses, and stays on a tail once it's there."

  The shared (start) values:
  - an enemy is **attacking** a plane within 300 u of it with its nose within 30° of it. The
    first build had 500 u, but at that range an enemy behind a bot is still out of gun range
    (enemies fire inside 220 u). Aces broke at every enemy turning their way, and spent 17% of
    their time defending;
  - the collision look-ahead is 0.4 of the full one (0.6 s) at every level;
  - an enemy is **on its tail** within 60° of its tail (`bots.tail_deg`);
  - it's **on its shot** with its target in its guns' reach and the aim point within 30° of its
    nose (`bots.shot_deg`);
  - a target further than 2,500 u is let go;
  - a Wingman lets go past 1.5 × the cover range from its player;
  - each degree off the nose counts as 8 u when picking the best shot;
  - a break lasts 1 s.

### In the battle

- **Taking off:** with the formation at the start, in its seat's spot, and in the co-op opening.
- **Shot down:** it comes back by the **Life Rule** (owner), as a player does.
- **Landing** (owner): like a player. When it's out of rounds, low on fuel or badly hurt, it flies
  south and lands while the runway is open. Its landing starts the Return Window like a player's
  (owner), it stays the Runway Time at base for full service, and its take-off counts toward the
  cooldown.
  - **Low** means: guns out of rounds, fuel under 25%, or hit points under 50% (owner; (start)
    values in tuning). Out of rounds is **every gun and cannon empty** (owner, 2026-12-16): it
    fights on while anything still fires.
  - A bot that needs to land while the runway is shut calls an SOS if one can be called (below).
    Otherwise it fights on while it has rounds, or keeps close to the nearest player while it has
    none, until the runway opens (owner).
- **The SOS** (owner): a bot **can call one** when it's low on rounds, fuel or health and the
  runway is shut. In a **Democratic** vote, a bot votes **yes** when it **or the caller** is low on
  rounds, fuel or health (owner), and **no** otherwise (owner), which ends the call. A bot's own
  call needs the same confirming. Which SOS a bot's call uses, and what a no does: above, SOS and
  SOS Voting.
  - **Calling again:** a bot's call that lapses, or that a bot says no to, comes to nothing. That
    bot then waits **60 s** before it calls again (owner, 2026-12-16; `bots.sos_retry_s`). A no
    spends nothing: the caller can ask again.
  - **Built** (#361 step 3B):
    - A bot flying counts among "the others flying". So a player's call with only bots up
      besides is asked of them, and they answer at once. A bot's call with nobody else flying,
      or under Open voting, is called at once.
    - When a bot calls, the escort's planes are still the players' nations. With no player
      flying, they're the first player in the game's: the host's (proposed).
- **The SOS escort** covers bots as it covers players (owner); its fighters are shared among the
  players' nations only, as today.
- **Waves:** a bot counts like a player toward every wave's size (owner). A seat counts once: from
  the moment a player joins into a bot's seat, the player counts and the bot doesn't, though it
  flies on until they take off; a neutral bot doesn't count (owner).
- **The enemies' biggest threat** (the pilot with the most kills this sortie, `multiplayer.md`)
  counts bots too (owner): enemies go after a bot that's racking up kills.
- **Its kills** pay like a player's (owner), by the Points rule above.
- **The multiplier:** a bot in the air doesn't keep it going (owner).
- **Friendly fire:** bots are teammates under Friendly Fire. Their teamkills count, but nobody is
  penalised for them (above, Teamkills).
- **The game's end:** bots don't keep a game going (owner): it ends when every player is down at
  once.
- **No save:** a bot banks nothing and has no Hangar.

### Seats: joining and leaving

The owner's rule (2026-12-14):

- **A player joins with an empty seat free:** they take it, as today. When they leave, their plane
  goes down, doesn't respawn, and the seat is empty again.
- **A player joins and every seat is taken, some by bots:** they take **a random bot's seat**
  (owner). They load into the Hangar and wait for the wave's clear as any late joiner does.
  Meanwhile the bot **flies on**; the moment the player takes off, it turns **neutral**: it no
  longer attacks, and heads home and lands. Shot down on its way, nothing comes of it (no death
  counted, nothing lost). Then it waits, off the battle.
  - Enemies don't pick a neutral bot as a target, though stray rounds can still hit it (owner).
- **That player leaves** (or drops out): their plane goes down, and the bot **comes back in by the
  Life Rule**, as if it had just been shot down (owner). Under Permadeath it doesn't come back.
  - **If they leave before ever taking off,** the bot simply carries on: back in its seat with
    its name and scoreboard row, flying where it was (owner, 2026-12-16).
- **In the lobby,** a joiner with no free seat takes a random bot's seat too, and the bot is back
  in its seat when they leave (owner, 2026-12-16).
- **Every seat taken by players:** the joiner is refused (GAME FULL), as today.
- **Built** (#361 step 3C):
  - **While it flies on,** the bot is a plane of its own, flown as the SOS escort is: a
    teammate, never an enemy or a kill.
    - Its seat, with its name tag, is the joiner's now. Its scoreboard row is kept for its
      return.
    - It flies its plane type stock (its fits were the seat's), and needs no landing.
    - It hunts as a seated Hunter does (committed, threats first, then its best shot; #375), or
      keeps by the nearest player. With neither up, it circles the base.
    - Enemy fighters go for it as for any teammate, not first as they do the escort.
    - Its kills pay the players as a hunter's. The escort leaving after an SOS doesn't send it
      home.
    - It takes no place among the wave's.
  - **Once neutral,** no enemy fighter, flak gun or bomber gunner aims at it, and it provokes no
    attack plane.
  - **"Simply carries on"** (the joiner never took off): a bot at base or down when they came is
    back as it was, never put out for good.

### Names and the scoreboard

- **Callsigns from a built-in list** (owner), never one a player in the game has. The list is the
  owner's (2026-12-14), 46 birds, shown in capitals:

  ORIOLE, SPARROW, SWALLOW, ROBIN, WREN, CRANE, JACKDAW, PENGUIN, PUFFIN, TOUCAN, PARROT, MACAW,
  CROW, VULTURE, FINCH, CUCKOO, MALLARD, BLUEJAY, HERON, KIWI, GOOSE, SWAN, FALCON, CARDINAL,
  HAWK, EAGLE, PELICAN, ALBATROSS, WIGEON, GROUSE, ROADRUNNER, SWIFT, RAIL, SANDPIPER, WHIMBREL,
  GODWIT, TURNSTONE, JAEGER, GULL, PETREL, KINGFISHER, MERLIN, KESTREL, VIREO, SHRIKE, RAVEN.

  - **Each bot draws one at random** when it's filled, never one already used in that game, so
    the names vary from game to game (owner).
  - **A player joining with a bot's callsign** (ROBIN while the bot ROBIN flies): the bot takes
    another free name from the list, and the player keeps theirs (owner). Names are compared
    without regard to case.
- In the pilot list, the scoreboard and the PLAYERS page, a bot's ping column says **BOT** (owner).
  It has its seat's colour there, and a teammate's green name tag and edge arrow in the battle, as a
  player does.
- The scoreboard shows its kills and deaths; its points columns are blank (owner).

### The versus modes (phase 3)

- **Free-for-all:** a bot is one more pilot, flying for itself against everyone (owner).
- **Squadrons:** specced later, with phase 3 (owner). Until then `multiplayer.md`'s rule stands
  there (its seats are filled by AI pilots on their own).

## Interactions

- **`multiplayer.md`:**
  - Host setup keeps the connection; the lobby gets GAME RULES and bots.
  - Co-op's fixed rules become game rules with today's values as defaults: the respawn, the 30 s
    at base, the runway, the team SOS and its confirming, the points and the waves' growth. Its
    lobby settings (friendly fire, the teamkill penalty, enemy aim and collisions) move to GAME
    RULES and gain choices.
  - The players' own aim rule, which it left to each player, gets a lobby rule whose default
    (User) keeps that.
  - Squadrons' AI seats and drop-outs: unchanged until phase 3 is specced (owner).
- **`base.md`:** the runway and SOS become singleplayer game rules, today's as defaults.
- **`training.md`:** Training keeps today's runway and SOS; its enemy aim and collisions come from
  the slot's game rules.
- **`flight.md`:** the enemy's styles and nations, the height rule's names, and the Collisions
  option's choices.
- **`menus.md`:** the campaign plane screen's Rules button; Options > Gameplay loses Enemy Aim and
  Collisions, and says Loose and Tight.
- **`paint_unlocks.md`:** the looks under any rules, in singleplayer and multiplayer (Red-Settings,
  which needed default or harder rules, was removed: #389).
- **`saves.md`:** each slot keeps its game rules (owner), which `saves.md` had left out ("per-slot
  settings" were out of its scope). The slot format changes: an older slot reads as the defaults,
  with Enemy Aim and Collisions from `settings.txt` (owner).
- **`settings.txt`:** `enemy_aim` and `mid_air_collisions` leave Options, read once into each older
  slot; the file keeps carrying them for slots opened later (owner).
- **`multiplayer.txt`:** the host's game rules (until co-op saves, `coop_saves.md`, which keep
  them in each save's `save.txt`).
- **Tuning:**
  - The rules replace the tuning keys they now set (owner): `mp.base_s` (Runway Time),
    `mp.respawn_s` (Delay), `mp.sos_confirm_s` (Vote Timer), `base.closed_s` (Runway Cooldown) and
    `score.chain_window_s` (Mult. Timer). `mp.wave_per_player` stays: each player's add, before
    Wave Scaling.
  - New keys: the bots' four skill levels (`bots.*_level` on the skill ladder since #432) and their
    "low" thresholds.
  - `kTuningFormat` goes up, with its history line.
- **The network:** the lobby's message carries the rules and the bots; the game's start carries
  the rules. The protocol number goes up.

## Edge cases

- **Every nation but one unticked:** the last tick stays.
- **Wave Scaling 1:4 at wave 1:** still one fighter.
- **A bot's copied player leaves the game:** it keeps the plane and fits it last copied (owner).
  A Wingman's player leaving also makes it a Hunter (owner).
- **The host fills every seat with bots:** a player joining takes a random bot's seat.
- **Permadeath and a rejoin:** kept out until the game ends, watching.
- **An old slot:** loads with the default rules, but Enemy Aim and Collisions from `settings.txt`
  (owner).
- **A player on an older version:** refused as today (the protocol changes).
- **A player leaves before the game ends under Banks Shared:** nothing to share: the vault stays on
  the co-op save (`coop_saves.md`; before, no share of the purse, owner).

## Acceptance

- **The defaults play as today**, in both singleplayer and Co-op: a scripted run gives the same
  trace on main and on the branch (as #338's PR 1 checked), apart from the differences listed in
  Scope. Each of those gets a test of its own.
- Each rule's choices do what this doc says, and unit tests check each.
- **No Red-Settings** (#389): no choice shows red, and the looks and bests come under any rules, in
  singleplayer and multiplayer.
- **Singleplayer:** each slot keeps its own rules; the looks come under any of them.
- **Bots:** filled, changed and removed in the lobby; they fly, land, respawn by the Life Rule,
  call and vote on SOS, and score by the Points rule; a joiner takes a bot's seat, and the bot comes
  back when they leave.
- **The owner's tests:** a Co-op game with bots, each runway and SOS rule, a joiner taking a bot's
  seat and leaving again, and a singleplayer run on easier and harder rules.

## Open questions

None. The ten earlier open questions, every proposed point and the bots' callsigns were answered
by the owner on 2026-12-14; each answer is written into its section above. Six more from the
first pull request's review were answered the same day and are written in too: the window
closing early, a wave cleared during the window under Once, Permadeath and the waves' size, Split
and joiners, Once per Player and a rejoin, and the message strip while down.
