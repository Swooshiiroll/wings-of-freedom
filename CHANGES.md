# Change log

Short notes for players, one line each (more than one sentence is fine). The launcher shows a
build's new ones; the full detail is in CHANGELOG.md, the release notes. Each pull request that
changes the game adds a line under Unreleased.

## [Unreleased]

- The campaign plane screen has a RULES button: each save slot keeps its own GAME RULES (a German pilot's enemy nations, the enemy's fighting style, wave scaling, enemy aim, collisions, the runway, the SOS and the multiplier). Easier choices show in red and earn no paint looks while they're set. Enemy Aim and Collisions moved there from Options (an older save takes yours from Options the first time it's opened), and the aiming tolerances are now called Loose and Tight.
- Co-op battles now play by the new game rules' defaults: landing keeps your score multiplier; the first landing keeps the runway open for 30 seconds so others can land too (it shuts sooner once everyone flying has landed), and then it's shut for 2 minutes, counted from the last of them taking off or the 30 seconds' end; an SOS stays open for 30 seconds from the first SOS landing instead of ending at a take-off; and kills while no player is in the air pay without a multiplier. With the teamkill penalty on, a teamkill now costs the teammate what the victim lost. An enemy aim of Auto-aim (from Options before) now aims as Loose, and with collisions off for you (Enemies Only) your SOS escort no longer collides with enemies either.
- In a co-op game the scoreboard and the host's PLAYERS list no longer darken the battle behind them, and PLAYERS is narrower and shorter.
- Groundwork for multiplayer: the battle can now hold several players. Nothing changes in singleplayer, which plays exactly as before.
- A first multiplayer test: two or more copies can fly co-op together over the network, started from the command line with `--host` and `--join ADDRESS`.
- Multiplayer is on the title screen: pick your pilot name, host a co-op game or join one from your network's list or by address, meet in the lobby and press Ready. When everyone is down the game is over, and Back to lobby takes you to the lobby for the next one.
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
