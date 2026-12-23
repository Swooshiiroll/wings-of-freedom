# Change log

Short notes for players, one line each (more than one sentence is fine). The launcher shows a
build's new ones; the full detail is in CHANGELOG.md, the release notes. Each pull request that
changes the game adds a line under Unreleased.

## [Unreleased]

## [0.1.1-3] - 2026-12-22

- You can copy and paste in the text boxes: save names, your pilot name, server names and addresses, the IP list's addresses, passwords and the port. Ctrl+V pastes, Ctrl+C copies the box, Ctrl+X cuts it, and Ctrl+A highlights it so the next thing you type or paste replaces it. Passwords can be pasted in but not copied out.
- Multiplayer no longer slows down while someone is in the Hangar: the battle keeps going at full speed, whether the host or another player is in there.
- With the teamkill Penalty set to None, a player shot down by a teammate (or a bot) now keeps their unbanked points and their multiplier, and the one who downed them loses nothing.
- A teamkill now goes by the hit that sent the plane down: it counts only when a teammate's shot, bomb or collision was the last hit before the plane started going down (a wing or the tail off, the pilot killed, every engine destroyed, or the tank run dry while leaking). A plane a teammate only nicked, which then flies into the ground, is no longer anyone's teamkill.
- New Combined fire setting in Options > Controls: turn it on and either fire button, on the keyboard or a pad, fires your machine guns and cannons together. It's off until you turn it on.
- You can now bind mouse buttons in Options > Controls: left, right, middle and the two side buttons, for any action. While you fly with one bound, the pointer stays inside the game's window.
- Your aiming settings no longer change by accident during a game: the buttons for Aiming Tolerance (G, D-pad Left) and Target Assistance (H, D-pad Right, which also switched the Targeting Aid) are gone. Change all three in Options > Gameplay, which you can open mid-game. Those keys and buttons are free for you to bind.
- In multiplayer, your Aiming Tolerance no longer goes back to Loose when you rejoin a battle while your old plane is still falling.
- When a multiplayer game sets everyone's Aiming Tolerance, the targeting gauge's green light and the red level bars now go by that setting, so they only light up when your shots would hit.
- Machine guns hit harder: a .30, .303 or 7.92 mm round now does 3.5 damage (was 1), and a .50 or 13 mm round 6 (was 2.5). This goes for the enemy's guns too. Gun upgrades cost the same as before.

## [0.1.1-2] - 2026-12-20

- An upgrade you buy in the Hangar or the base's shop is fitted to your plane at once, with no extra press to put it on.
- The bars that show you're level with an enemy are now red instead of gold, and thicker and a little wider, so they stand out against the land.
- The height markers beside other planes now show on every plane in view, not just those in range of your guns.

## [0.1.1-1] - 2026-12-19

- With a pad, the RUNWAY CLOSED warning that pops up as you head back to base now shows your pad's SOS button, in place of a broken box.

## [0.1.1] - 2026-12-19

- Controllers have a Stick layout option (Options > Controls > Controller): Twin stick turns and throttles on the left stick and dives and climbs on the right, so you can turn hard and dive at the same time. Classic, the old layout, stays the default.
- A stable release and its fixes (v0.1.1, v0.1.1-1, v0.1.1-2) open each other's saves, with a warning and a backup, and can play multiplayer together.
- The target button (T, or B on a pad) now goes by distance: the first target is the closest, and each tap moves to the next one further away, then back round to the closest. Hold it for a second to take the enemy nearest your nose instead (its Controls row is now "Next / sighted target").
- Auto-targeting works for players who join a multiplayer game: it used to aim where an enemy had been a moment before, so it never lined up a shot. The targeting gauge's on-target light is right for them now too.
- Join lists your saved servers instead of games on your network: ADD, EDIT and REMOVE sit beside the list, each server with a name and an address (an IP or a name, with :port if it isn't 47815). Each shows whether it's up, its players and OPEN or PASSWORD, or OFFLINE, over the internet too. You can still type an address for a one-off join. A host's banned IPs (or, with a whitelist, anyone not listed) see it as OFFLINE. The password box now just says ENTER PASSWORD.
- The Targeting Aid now shows your height against other planes: a pair of chevrons on each plane in gun range slides up its sides when you're above it and down when you're below, and turns into gold bars when you're level enough to hit it. Teammates' and escorts' stay in their own colours.
- The Ace and Tour Complete paint looks (and your bests) are earned whatever game rules you play under, in singleplayer and multiplayer.
- The Hangar's paint menu works like the fitting screen: Right opens a plane's paint, Left goes back (or leaves from the plane list), Enter equips, and Esc leaves from anywhere. Change nation with Q/E, or on the nation row at the top (Up from the first plane). A BACK button sits in the bottom-left corner.
- All the game's text is in capitals now: menus, hints and messages. Names you type show in capitals too, but are kept as you typed them.
- The multiplayer scoreboard's BANKED now shows the points each player can spend, the same figure their Hangar shows, rather than everything banked this game. Under Banks Shared it's blank, and VAULT under the table shows what everyone spends from. A player who leaves mid-air keeps their row, with DIS. for their ping, until their plane is down.
- In a multiplayer lobby, Right in the pilot list goes to GAME RULES and Left comes back to the same seat. Players can move through the seats too now (Up from READY or HANGAR), just to look.
- Leaving a multiplayer lobby asks first: Esc, the pad's back button or LEAVE opens LEAVE THE GAME? (the host's CLOSE THE GAME?, as everyone leaves with them), with NO lit. Esc again is NO.
- Bots fly and fight like players. They use Maneuver to turn tight, stick with one target, go first for whoever is attacking you or another teammate, and break and fight back when an enemy gets on their tail. Their skill now shows in how they fly, too: a Rookie fights clumsily, while an Ace flies like a good player.
- Joining a game with bots: when no seat is free, you take a bot's seat (in the lobby or a battle). In a battle the bot flies on while you're in the Hangar, then heads home once you take off. When you leave, the bot comes back: straight away if you never took off, otherwise by the Life Rule. A game is full only when every seat is a player's.
- Bots and the SOS: a bot that's low on ammunition, fuel or health while the runway is shut calls an SOS, which you confirm as you would a teammate's. When the vote is Democratic, bots vote at once: yes if they or the caller is low, otherwise no, which ends the call (the strip says who said no). Under Once per Player SOS, bots can't call one. A bot whose call came to nothing waits a minute before calling again.
- Bots in co-op: as the host, light a free seat ("-") in the lobby's pilot list and press Enter (or click it) to add an AI teammate. Its panel sets its behaviour (Hunter, Wingman, or Wingman, then hunter), its skill (Rookie to Ace) and whose plane it copies; light its row again to change or remove it. Bots are always Ready, fly in the plain look, land when they're low and come back by the Life Rule, and their kills pay the players. They don't keep the game going, and a co-op save doesn't keep them.
- Banks Shared works in co-op: every landing's points go into the co-op save's VAULT, which anyone in the save can spend in the Hangar on any nation's planes and fits (what you buy is yours). The Hangar shows VAULT in place of POINTS, and the vault stays with the save for later sessions. If a teammate spends it first, your purchase is undone and the Hangar says INSUFFICIENT FUNDS.
- Co-op saves: Multiplayer > Host game now opens a list of your co-op saves (PLAY, RENAME, COPY, DELETE, + NEW SAVE), each kept with its own GAME RULES, which are fixed once its first battle flies, and its best wave. Every player has their own planes, fits, paint and points inside each save, starting fresh in a new one. The lobby and the Join list show the save's name. Multiplayer saves from before this aren't carried over.
- A save slot's GAME RULES are now fixed once its first campaign run takes off (Training doesn't fix them): until then the RULES page warns in yellow that they can't be changed later, and after it shows them read-only. A save from before this (older versions, or opened in test builds pre.18 and pre.19) has its rules fixed already.
- Co-op's GAME RULES are live: the host sets them in the lobby (the GAME RULES button under the settings, reached with Up from the right-hand buttons or a click), and players open it to read them. A change cancels everyone's Ready, and a player who was Ready is told. Host setup keeps only the connection (mode, players, password, IP list, ping limit, port); its old game rows are now game rules, and your saved ones carry over. Under Permadeath a player who is shot down, or leaves while flying, stays out even if they join again, and under Once per Player SOS a used SOS stays used. While you're down the strip says OUT: 7, OUT: STAND-BY (Wave Clear) or DEAD (Permadeath). When the host sets the aiming tolerance, the aim key says so instead of changing it.
- The campaign plane screen has a RULES button: each save slot keeps its own GAME RULES (a German pilot's enemy nations, the enemy's fighting style, wave scaling, enemy aim, collisions, the runway, the SOS and the multiplier). Enemy Aim and Collisions moved there from Options (an older save takes yours from Options the first time it's opened), and the aiming tolerances are now called Loose and Tight.
- Co-op battles now play by the new game rules' defaults: landing keeps your score multiplier; the first landing keeps the runway open for 30 seconds so others can land too (it shuts sooner once everyone flying has landed), and then it's shut for 2 minutes, counted from the last of them taking off or the 30 seconds' end; an SOS stays open for 30 seconds from the first SOS landing instead of ending at a take-off; and kills while no player is in the air pay without a multiplier. With the teamkill penalty on, a teamkill now costs the teammate what the victim lost. An enemy aim of Auto-aim (from Options before) now aims as Loose, and with collisions off for you (Enemies Only) your SOS escort no longer collides with enemies either.
- In a co-op game the scoreboard and the host's PLAYERS list no longer darken the battle behind them, and PLAYERS is narrower and shorter.
- Groundwork for multiplayer: the battle can now hold several players. Nothing changes in singleplayer, which plays exactly as before.
- Multiplayer is on the title screen: pick your pilot name, host a co-op game or join one from your saved servers or by address, meet in the lobby and press Ready. When everyone is down the game is over, and Back to lobby takes you to the lobby for the next one.
- Multiplayer connections are now encrypted, and nobody can join a game pretending to be you by passing your join on from another game.
- Multiplayer saves: each player now has their own save on the host, with its own points, planes, fits and paint. Use the Hangar in the lobby or at base (the 30 seconds keep running, and its title shows them) to buy and pick your plane; landings bank your points, and the Ace and Tour Complete looks can be earned. Joining a game already flying takes you to the Hangar first, and you earn from your take-off.
- Hosts can kick and ban players: light a pilot in the lobby (or use Players on the pause menu in a battle) and press KICK or BAN twice. Host setup's IP list keeps bans or a whitelist of IPs, and its ping limit turns away slow connections as they join. Each name belongs to one pilot's save, and a host can hand a save to a pilot who lost their key with SAVE in the lobby.
- Host setup shows the < > arrows on every setting you can change, not only the one picked, and the password and port are text boxes you type into.
- The land is now about real size beside your plane (fields 100 to 400 m across, wider roads and river), and the map is 16 miles square instead of 12.5, with the front line still halfway up, so it is a little further from your base. Diving back below 30,000 ft no longer freezes the game for a moment, and the ground no longer blurs all at once as you pass 30,000 ft: it softens gradually between 24,000 and 36,000 ft.
- Armour by zone: in the Hangar, ARMOUR now opens five zones (pilot, engine, wings, tail and fuselage), and every one can be armoured at once. An armoured zone takes half the damage of gun rounds, flak and bomb blasts, and pilot armour protects gunners too. A new TANKS row lets you seal any plane's fuel tanks, halving leaks. Armour's weight costs speed and climb and raises the stall speed, and armour your plane came with can be taken off to save it. Armour you'd already bought carries over as its nearest kit, fitted.
- A run now opens with a fly-in. Your plane flies up the screen to its place and flies on while the dashboard slides up, its damage diagram flickers alive and its needles come up slowly; only then do your controls work and the battle start. It plays for a new run, Fly again, Restart and the training range; taking off from base is as quick as before. A co-op game opens with your formation flying in together under CO-OP ESCALATION, the camera on the leader, then gliding to your own plane as your dashboard comes up; everyone's controls go live at once, and wave 1 still comes 10 seconds later. Players who join a game already under way skip it.
- The end screen is one window now: the stats above the menu, with a thin line between them. A run that unlocks a paint look no longer cuts off the last lines under the menu: the blank lines between blocks go if the window is too tall, and an unlock notice goes on one line only if it still doesn't fit.
- Options are grouped: Display, Audio (coming with sound), Controls and Gameplay. Gameplay holds the flying settings under clearer names (Aiming Tolerance, Enemy Aim, Collisions, Target Assistance and more) and a new Navigation Tips switch that hides the key hints along the bottom of the menus. Controls has Keyboard and Controller tabs: click one, or use Q/E or LB/RB, and it opens on whichever you used last.

## [0.1.0] - 2026-12-12

- The first stable release of Wings of Freedom.
- Bombs dropped from high up keep falling down the screen all the way to the ground, instead of stopping and drifting back up.
- Falling bombs move smoothly instead of jittering and darting about as you fly, and the view holds still behind the death screen.
- Tracers and Training's practice drones move smoothly too, and a drone's hit count stays over it.
- The save list has its BACK button again. With the mouse, a save lights only when you click it, a button only while the pointer is on it, and a double click on a save plays it.
- The Hangar shows only the paint looks you've earned.
- Pad dead zones: None, Small (the new default), Medium and Large, each bigger than before.
- The Hangar shows your plane from the side and from above, side by side.
- Joystick Relative: with a pad, auto-leveling starts on the pad's own mode. Centre the stick and the nose levels, or glides when you're slow or the engine has stopped. Unplug the pad and your keyboard choice comes back.
- Cleaner paint in the Hangar: the Fury's Ace roundel shows whole on its yellow decking, and no more stray lines of roundels and crosses along wing and fuselage edges.
