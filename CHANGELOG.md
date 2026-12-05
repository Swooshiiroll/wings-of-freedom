# Changelog

All notable changes to Wings of Freedom. Each pull request adds a line under Unreleased; a release moves
them under its version (see CLAUDE.md, "Releasing").

## [Unreleased]

### Fly and fight (v0.1)

The first playable build. Choose the US or Germany and fly a pre-war fighter over a 12.5-mile
square of farmland, north straight up.

- **Your aircraft tree:** P-12E, P-26A and P-36A (US) or Ar 65E, He 51B and Bf 109B (Germany),
  with their real stats. You start in the first and earn the others, and ten upgrades for each.
- **Points** from kills and destroyed flak are banked each time you land (fly off the south edge),
  with bonuses for how damaged you got home and the waves you flew; then take off again.
- **Enemy fighters** in waves, growing up their own tree. The next waits until you've dealt with
  the last (or call it after 3 minutes).
- **Enemy bombers** every 3rd wave, heading for your base, with gunners and later escorts.
- **Flak** along a front line halfway up the map, and at sites beyond it.
- **Flying:** throttle, climb and dive, stalls, fuel, a 30,000 ft ceiling, damage part by part.
- **A cockpit dashboard**, and a pause menu with key rebinding and aim options.

**Keys:** Left/Right turn, Up dive, Down climb, Shift/Ctrl throttle, Space maneuver, Z guns, X bombs, C switch
heavy weapon, F fire extinguisher, N next wave (when offered), T next target, P SOS, + / - zoom, Esc menu. **Updating:** run `update-game.cmd` (Windows) or `update-game.sh` (Linux, Steam
Deck) in the game's folder.

The lines below are in the order built; later ones replace earlier ones.

### Design
- `design/game.md`: the game overview, rules agreed so far, and open questions.
- `design/flight.md`: the v0.1 Fly and fight spec.
- `design/planes.md`: real planes, nations and eras; the v0.1 roster (P-26A, He 51B, B-10B, He 111B-2) with sources and the scale; `game.md` and `flight.md` reworked to match (30,000 ft ceiling with the ground zooming out, guns by calibre, twin engines, choosing your nation).
- `design/map_layout.md`: map layouts: settlements, water, roads and railways, military sites; designed files and generated layouts, an annotated map the owner approves, raised buildings; in three phases (#201).
- `design/sound.md`: sound and music, all synthesized by code: effects with position, Doppler and damage muffling, each plane its own engine, period-feel chiptune music by intensity, a sound board for listening; the wof-sound and wof-music agents (#209).
- `design/aircraft_roster.md`: a long tree of notable planes (sub-versions included) for the US, Germany and the UK, 1931 to 1945, 12 fighters a nation then about 6 bombers, open to buy by points, in pages by era in the hangar, the enemy climbing its own line against a random enemy nation; jets later (#242).
- `design/launcher.md` and `design/saves.md`: a launcher in the game's pixel style that lists stable releases (and test builds when asked), installs versions side by side in a shared game directory, shows their notes, offers updates on start and updates itself, with installers for Windows and Linux; unlimited named save slots stamped with the version that wrote them, a backup when an older save is updated, and newer saves blocked in older versions (#257).

### Added
- Hits go where you aim: from a side, a round hits what it crosses (engine, cockpit, fuselage or tail); from ahead or astern it can hit the tail and finds the engine far more often; a round on a wing may miss it for the fuselage or engine. Enemy engines are weaker (25 on fighters) and tails tougher (30 on fighters).
- Training developer keys: the number pad damages single parts (8 engine, 4/6 wings, 5 fuselage, 2 tail, 0 pilot).
- Engines catch fire by chance (50% when first badly hit; a destroyed engine is shot out), fires reach the wings and burn the fuselage faster, limp mode gives 35% power, number pad 9 starts a fire in training, and a hit out on a wing damages the wing 80% of the time. `tuning.txt` is format 14.
- A stall loses height as soon as the climb rate passes zero, even with the nose still up; rolling shows a pose every 15 degrees at an even pace; and Hard auto-targeting lets go the moment you press away from the target.
- Cockpit: the damage diagram cracks in flight, stuck gauges hold still, and the RPM gauge idles at its first notch. Training's base panel says only AT BASE, and the runway warning also pops up over the game.
- New wording: ENGINE DESTROYED, TAIL CUT LOOSE, LEFT or RIGHT WING CUT OFF, and PLANE BURNED DOWN when fire is what brought a plane down.
- Smoke and fuel spray trail as dithered pixel ribbons, thicker and longer-lasting, in place of soft see-through discs.
- Fire is painted on the burning plane and animated, creeping back toward the cockpit, with scorch marks left until repaired, in place of discs drawn over every plane.
- Limp mode gives 50% power.
- Fixed: the fuel trail starts as a thread and thickens as the fuselage is holed worse. `tuning.txt` is format 15.
- Gliding is easier: with the engine stopped the plane has half the drag, and hands off it settles into a glide that holds its best gliding speed.
- Cracked gauges cut out from 25% damage (was 35%) and can stick from 50% (was 60%). `tuning.txt` is format 16.
- A mid-air collision that brings a plane down says COLLISION, also when you survive the impact and its damage takes your tail or wing off (it read TAIL CUT LOOSE).
- A stall tips the nose forward twice as fast. `tuning.txt` is format 18.
- Less drag: level flight needs a third of full power (it took about half), speed bleeds off more slowly, and top speed and climb are unchanged. Limp mode gives 35% of a healthy engine, whatever the damage, enough to hold level. `tuning.txt` is format 19.
- Turning follows the bank: the plane rolls into a turn and out of it, and reversing passes through level first.
- Flying is built around stall speed: hands off at low or no power the nose stays level and then sinks gently just above the stall instead of stalling (engine stopped: 7 to 8 forward per 1 down); turns raise the stall speed (7% in a turn, 41% in a tight one); the STALL light flashes and the view shakes from 10 mph above it; and a stall drops more softly. `tuning.txt` is format 20.
- The airspeed dial marks your stall speed: a red arc up to it and amber just above, moving up in turns.
- A **Flaps** upgrade (400 points) for the P-12E, P-26A, Ar 65E and He 51B: they cut the stall speed by 11% at any speed, with nothing to press. The P-36A and Bf 109B had them from the factory. The P-26A now stalls at 79 mph without them (70 with).
- Fixed: Hard auto-targeting takes hold again while you steer onto a target; hold a key away from the target to take the plane back.
- What's hidden on the plane screen is now shaped like the real thing, with depth to it, at its true size.
- Planes going down spin more gently, winding up as they go; they arc down under their own momentum and point the way they're seen to travel. A lost wing spirals; a lost tail tumbles and swings round. `tuning.txt` is format 20.
- A lost wing now drifts toward that side instead of spiralling. A lost tail twists left or right, either way, and its flip has fewer animation steps. `tuning.txt` is format 22.
- What's hidden on the plane screen now has its own cockpit. The controls menu has a new key for it: Radar range (V).
- Hold Space while turning for a tighter turn: 50% faster with a harder bank, at the cost of speed.
- The bomb sight's ring now lies flat on the ground instead of facing the screen.
- When your locked enemy is shot down, the lock moves to the closest enemy (it used to take the one nearest your nose).
- Hard auto-targeting lets go while you turn, dive or climb (and takes hold again a second after you stop); your throttle keys take the throttle back. The option is now called Targeting aid, and the dial reads LEAD OFF when it's off.
- Tiered upgrades share one row (Fire suppression, Ammo boxes) with a mark per tier, and the ammunition tiers now give +50% each (double with both).
- The engine upgrade is stronger: +10% top speed and +13% climb (was +6% and +10%). `tuning.txt` is format 12.
- When your engine stops, the message strip says why (tank ruptured, out of fuel, shot out, burned out), and a crash afterwards keeps the reason.
- In the hangar, choosing or buying a plane moves the cursor straight to Fly.
- The bomb sight is a white ring instead of a red crosshair.
- Escalation no longer has the F2 practice targets, and the developer keys F4-F7 (bomb marker, taking hits, repair) now work only in Training.
- The runway timer dial is as big as the tachometer and sits opposite it, with its lamp between the two.
- Two ammunition upgrades: Larger ammo boxes (+50% rounds for your guns) and Extra ammo boxes (double in all).
- Escalation runs go on after you fly home: you land, are fully serviced, shop for upgrades and take off again, and points are banked at every landing with a bonus for how damaged you got home. The runway then closes for 2 minutes (a new timer dial and lamp); P sends an SOS that opens it and calls four fighters to cover you. `tuning.txt` is format 10: an older one is kept as `tuning-format9.txt`.
- A plane you shoot down loses its arrow straight away, instead of keeping it while it falls.
- The cockpit shows damage: cracked gauges that jitter, cut out and stick, bullet holes and torn metal on the panel, and when you're shot down a shattered canopy you can see through and a wrecked dashboard. Options: Cockpit damage (Full, Looks only, Off). `tuning.txt` format 9.
- Shot down, the message strip now behaves like a broken LCD: its words jitter left and right, double, tear and flicker.
- Something is hidden on the plane screen. The ground also keeps shrinking above 30,000 ft for planes that can go higher. `tuning.txt` format 17.
- The RPM gauge now swings its whole range with the throttle: closed on the first tick, wide open on the last.
- Options has a new Display page: zoom (the play area now starts one step further out; + and - change it in flight), fullscreen (remembered), units (moved there), a frame rate counter and VSync.
- The airspeed dial reads to 600 mph (1,000 km/h), so fast dives no longer peg it at 300 mph.
- Damage you can see: wings show bullet holes and then torn pieces, a holed fuselage leaks fuel (more as it worsens), engines smoke from a third gone and flame while on fire.
- Engine fire: a badly hit engine catches, burns out in 20 s and spreads. Dive fast to blow it out, or press F: the standard extinguisher leaves the engine in limp mode. New upgrades: Fire suppression (no limp mode) and Second bottle. Burning enemy fighters dive to put theirs out.
- New keys: arrows fly (Up dives, Down climbs), Z guns, X bombs, C switch heavy weapon; saved key bindings are replaced once. The next-wave offer is on the message bar, not a pop-up.
- Auto-targeting (Options: Off, Slight, Hard; off to start): with the targeting gauge's enemy in gun reach and nearly lined up, your plane steers onto the aim point; Hard also works the throttle to follow. The brackets turn amber and the gauge reads AUTO while it holds. With the gauge off, its dial now stays and reads TARGETING OFF. `tuning.txt` format 8.
- The damage diagram shades each part smoothly from green through yellow and orange to red as it's hit, so every hit shows; the PILOT light too. A destroyed part stays, in grey.
- Fixed: two enemies that crash into each other now both count as your kills (and the message says how many went down).
- A title screen: Campaign (Escalation), Multiplayer (in development), Training, Options and Exit. The nation screen is now a tab on the plane screen (remembered), whose columns Left/Right swap. Training starts from the title on the same screen with everything free, then Training Options. The pause menu has Main menu.
- Wings are part of the target (yours and enemies'): rounds that cross them hit, and a round out to one side strikes that wing (or a twin's engine there), so you can aim to shoot a wing off. The targeting gauge's would-hit light allows for them.
- Fixed: stalling with the engine off or throttled back could leave a plane hanging in the air (the P-36A and Bf 109B), or never recovering. Every plane now falls, picks up speed and recovers.
- Fixed: clicking a menu value's < arrow now goes to the previous choice (it went to the next).
- The message strip says how a plane was downed: yours as you go down, and each enemy as you get it.
- Planes crash according to what was hit: an enemy with no engine left noses slowly over (your own plane still glides home), a lost wing rolls you into a dive, a lost tail tumbles end over end, a killed pilot dives slowly rolling. An enemy counts as your kill as it starts to fall. `tuning.txt` is format 7: an older one is kept as `tuning-format6.txt`.
- The dashboard is redrawn in the game's pixel style (480 x 80, the same layout): needles and the compass card drawn as pixel lines, short light names (STL, ENG, FUEL, EDGE, DWN, BLST), the damage diagram's body filled with the fuselage's colour and a PILOT light for wounds. One size: the Dashboard size option is gone. The design file is now a 480 x 80 layered PSD.
- Fixed the dashboard's needles and compass card smearing off their dials on Linux.
- A new dashboard design, drawn from art at screen resolution: the targeting dial in the middle, warning lights, the bomb lights in a row after BOMBS, one panel for both nations with each nation's dial numbers. Medium is now the default size (change a saved Large in Options; large cuts off the ends for now). Art lives in `assets/dashboard` (files in `custom/dashboard` take their place); `tools/dashboard-art` makes it from a design file. Screenshots (`--shot`) are 1920 x 1080.
- A targeting gauge on the dashboard (an aid you can switch off in Options): needles to turn and climb onto an enemy, the range, where to shoot once in gun reach, a green rim when firing would hit; brackets on the enemy and a white edge arrow; it locks the enemy nearest your nose, and T moves on.
- Training: a practice range from the hangar (design/training.md). Fly any of the six fighters with any upgrades against what you choose: enemy fighters (number, plane, style, skill, shooting), bombers with escorts, a flak battery, drones and ground targets; invulnerable and with unlimited supplies unless you switch them off; enemies and flak come back; a box counts rounds and accuracy, bomb misses, kills and hits taken. Change anything from the pause menu. Nothing is earned or lost. Lessons come next.
- Enemy pilots: they dodge instead of ramming you (collisions should only happen if you steer into them), and attack rather than evade: no climbing back out of a dogfight, dive-and-climb climbs only on the way in (to a fixed height, 8 s at most), shorter level break-offs after a pass, and a shot taken whenever there is one. `tuning.txt` is format 6: an older one is kept as `tuning-format5.txt`.
- A "Mid-air collisions" option (On by default): switched Off, nothing collides with your plane; enemies can still collide with each other.
- Waves wait for you: the next sets out 10 s after everything is down (fighters, bombers, escorts), with a "wave cleared" notice; after 3 minutes a popup lets you call it with N (rebindable); fighters appear about a minute out. Runs start at 8,000 ft. Your plane stays near the middle of the view, with the shadow gap holding at its widest from about 17,000 ft. `tuning.txt` is format 5: an older one is kept as `tuning-format4.txt`.
- Releases no longer attach their own notes file as a download.
- Enemy flak: a front line of gun groups with trenches and shell holes halfway up the map and sites beyond; machine guns, then light cannon from wave 5 and heavy guns from wave 9, with reinforcements; destroyed by strafing or bombs for 50 or 150 points.
- Enemy bombers: the Keystone B-6A and Dornier Do 23G in the first raids, the B-10B and He 111B-2 from wave 9; formations every 3rd wave flying to your base, warned as they enter; nose, dorsal and ventral gunners in bursts that can be knocked out; escorts from wave 6; a counter for bombers that reach your base; larger bomber arrows.
- The aircraft tree: points from kills with chains, banked only when you get home (with condition and wave bonuses); a run summary; a hangar after the nation screen to buy the next fighter and six upgrades per plane; the bomb sight as an upgrade; progress saved in `progress.txt`; points and chain on the dashboard.
- The aircraft tree's planes: the P-12E, Ar 65E, P-36A and Bf 109B with their real stats and models; the P-26A starts with two .30s; enemy fighters grow up their tree with the waves; a plane screen with all six (and `--plane`).
- A bigger, north-up map: north is straight up the screen (fields still look diagonal) over 28,800 x 28,800 u, with a river every 6,000 u; fighter waves fly in from the north, east or west edges (the first fight about 2 minutes in); one edge arrow per direction, marked higher, level or lower; practice targets by the new start.
- Cockpit dashboard (design/dashboard.md): a bottom instrument panel (96, 80 or 64 px) with pre-war US and German styles and units, airspeed, altimeter, compass, turn-and-bank, climb, pitch, tachometer, fuel, oil pressure, clock, ammo drums, bomb and warning lamps, a message strip and a damage wireframe; a Units setting for arrows and banners; replaces the text readout and pitch ladder.
- Pause menu (Esc, focus loss, run-end screen): resume, restart, options, quit, by keyboard or mouse; rebinding with two keys per action, saved in `settings.txt`; auto-leveling On/Assisted/Off; separate aim strictness for your guns and the enemy's; a pitch ladder on the HUD; the nation screen clickable.
- v0.1 enemy fighters and waves: the other nation's fighter in three styles (turn-fighter, dive-and-climb, head-on) that sharpen with each wave and never run out; waves from 10 s then every 40 s (1 + n/2, at most 6 in the air) arriving near your height with a banner; kills in the readout; arrows toward off-screen enemies with their height against yours; F1 labels each pilot; practice targets now off at the start (F2 or `--targets`), and `--wave N`.
- v0.1 real planes: the P-26A, He 51B, B-10B and He 111B-2 fly by their real speed, climb, stall, turn and endurance (scaled), with their real guns (rounds per minute, ammo, damage by calibre) and bomb loads (blasts by weight); twin engines take hits and smoke on their own; the He 51 biplane model; a 30,000 ft ceiling that takes about 2 minutes to climb to (a third of every climb and dive is height; tanks doubled); everything sized by its depth from your plane, with the ground a quarter size from the top and planes baked as crisp pixel art at each size; a nation screen (US or Germany) and `--nation us|de`; readouts in real mph with rounds per gun type. An older `tuning.txt` is kept as `tuning-format<N>.txt` and the new defaults are written.
- Updater: `update-game.cmd` / `update-game.ps1` (Windows) and `update-game.sh` (Linux, Steam Deck) install or update the game to the newest build on GitHub, keeping `tuning.txt`; they ship inside every build.
- v0.1 damage: engine, wings, fuselage, tail and pilot with gradual effects (top speed, turning, fuel leak) and OK/WARN/DNGR/CRIT/GONE stages; hits land by direction; rounds do 2 damage and a pilot wound takes 5; lost wings, tail or pilot send the plane spinning down; plane collisions; engine smoke, fuel spray and missing parts on the sprite; developer keys F5-F7 and --damage.
- v0.1 weapons: two cowl guns (F, every 3rd round a tracer) with the forgiving, strict and auto-aim height rules; bombs (Space, hold to ripple) that fall from your height and speed, with blasts that can catch you if you drop low and scorch marks that fade; practice drones and ground targets that count hits; developer keys F2-F4.
- v0.1 flight: throttle, climb and dive with speed traded for height, stall, fuel and gliding, the edge countdown, flying home, and ground crashes; the placeholder P-26 Peashooter-style fighter baked at 32 headings x 9 pitches x 3 banks, with its shadow; a run-end banner and temporary readout.
- v0.1 window and camera: 480x270 pixel art at whole-number scales (more world on uneven screens), the isometric farmland, and a camera that follows a stand-in plane; live tuning file and screenshot tools.
- Project set up: CI (check, unit tests, test build), tag releases, issue and pull request templates.
- Board and workflow page links.
- Development: specialist Claude agents for planes, the dashboard, textures and effects, maps, and enemy pilots, plus a rules reviewer run before every pull request; area rules now live in `src/core`, `src/game` and `tools` CLAUDE.md files.
- The Space turn is now called **Maneuver**, and while you hold it the plane rolls twice as fast, so swapping sides is quicker. `tuning.txt` is format 23.
- A fourth Auto-leveling choice, **Assist + Glide**: like Assisted, and when you're slow or the engine stops it takes the nose from any angle and flies the gentle glide.
- The airspeed dial's red and amber stall marks are half as thick.
- Damage from your own bombs, and any fire they start, no longer affects the landing bonus.
- Needle wag: the airspeed and climb needles, the compass card, the turn needle and the slip ball lag a change, swing past it and settle, and sway slowly and smoothly with the revs and the airspeed. **Options > Display > Needle wag** turns it off. `tuning.txt` is format 26 (`look.wag_*`).
- The status lamps (STL, ENG, FUEL, EDGE, DWN, BLST) are flat 15x6 bars with a brass rim, and the runway (SOS) lamp is a bigger, 12 px bulb. The FUEL lamp (and the jet's FUEL LOW) comes on below 20% fuel, where the gauge's red mark ends (was 15%).
- The FUEL lamp blinks while the fuel is leaking: once a second at the smallest leak, up to six a second at the worst (a sealed tank leaks, and blinks, slower). Low fuel without a leak keeps it on steadily. The jet's warnings list FUEL LEAK. `tuning.txt` is format 26 (`look.fuel_blink_*`).
- The dashboard's needle sway is random and smooth rather than a regular wave, and the altimeter's needles sway too. The pre-war gauges, compass card and clock no longer cut out to black when cracked (they jitter and can stick); the ammunition counters still blink and the jet's screens still cut out. The runway (SOS) lamp is a 15x6 bar like the status lamps.
- The runway lamp sits three pixels higher with the word SOS under it. A cracked ammunition counter freezes some of its digits on the number they showed before the damage (one to three of the four, picked at random, for good until you are mended) instead of blinking as a whole. When you are shot down the runway lamp goes out too, under cracked glass like the others, on the pre-war and the jet panel.
- Developer tools for building planes from a reference: `--model-views` saves a plane's model seen from the side, top and front on a u grid, and `tools/plane-ref/draw.ps1` draws a reference drawing in the same layout, with the model laid over it to compare.
- Map layouts, phase 1a: the layout file format (`core/layout.hpp`) and `--layout-preview`, which draws a layout as an annotated map; `assets/maps/test.txt` has every kind of feature. Nothing changes in play yet.
- Bombs are drawn as models: a general-purpose bomb for each nation (the US's fat olive AN-M style with a yellow nose band and box fins, Germany's slim dark-grey SC style with ringed fins), about 8 pixels long for a 100 lb bomb and scaling with the cube root of the weight, its nose along its path as it falls. `look.bomb_px` sets the size; `tuning.txt` is format 27. `--bomb-sheet` saves a picture of the bombs, their blast and the crater (no window).
- A bomb's blast is a pixel fireball and smoke column in the dithered style, replacing the grey disc and ring: a flash, about a second of fire cooling from orange to red, dirt flecks that fly up and fall back, a faint ring out to the blast radius, then about three seconds of smoke, bigger for a heavier bomb. A blast within four times its radius of your plane shakes the view a pixel or two for a third of a second. Plane crashes and flak keep their old look for now.
- A bomb leaves a crater in place of the fading scorch discs: a dug pit with a raised rim lit from the upper left, scorch streaks and dirt flecks, a different one each time and bigger for a heavier bomb. It stays for the whole sortie (until you take off again or restart), at most 60 at once (`look.crater_max`, `tuning.txt` is format 28), the oldest fading away over two seconds past that. A plane crash still leaves the old scorch mark.
- Long lines of planes, groundwork (`design/aircraft_roster.md`, #245): each nation's fighters are now a list, ready for long lines. Any plane in your line is open to buy by points, without owning the one before; from the fourth plane the price grows 1.3 times a step (`price.step_growth`; `tuning.txt` is format 31). The plane screen gets a page tab row (1931-39, 1940-42, 1943-45) once a line spans more than one. The SOS escort flies two planes up your line. Escalation picks a German pilot's enemy at random from the Allies in the game. Training gains "their bomber" (and "their nation" once there's a choice), and "their plane" offers the enemy's planes by name; old numbered choices fall back to Mixed. The UK is wired in and appears once its planes are built. The planes on screen are the same as before.
- The UK arrives (`design/aircraft_roster.md`, phase 2, #250): fly the Hawker Fury I, Gloster Gauntlet II, Gloster Gladiator I, Hawker Hurricane I or Supermarine Spitfire I, each researched with sources, drawn at 1.3 ft per u from a reference and approved by the owner, with its own real upgrades. UK raids bring the Handley Page Heyford, then the Bristol Blenheim I; UK flak is the Vickers .303, the 2-pounder pom-pom and the 3-inch 20 cwt; UK bombs are a buff 250 lb GP. The UK's planes wear red, white and blue bands (silver biplanes; camouflage on the rest) so they read apart from the German ones. A German pilot now meets the US or the UK at random in Escalation, and training's "their nation" row lets them choose. British guns read ".303"; the eight-gun fighters fly four pairs and the hangar counts all eight. Bomber hits now go only to the gunners a bomber carries.
- The end screen has a menu under the summary: Fly again, Hangar, Options, Main menu and Quit game, in place of the Enter, R and Esc keys. Esc, and switching away from the window, no longer open the pause menu on the death screen. The training hangar has a Rules button for the range's options, and Fly flies at once (#234).
- Enemy fighters and escorts evade collisions with you, each other and bombers: they look 1.5 s ahead and climb, dive or turn hard, whichever clears soonest without hitting the floor, the ceiling, a stall, the edge of the battle area or a third plane, and keep shooting while they do. You are evaded even with Mid-air collisions off. Wave-1 rookies see only half as far ahead and sharpen each wave, so the odd collision still happens early on. Your SOS escort keeps station 20 u above you (was 15), so it doesn't break away while forming up. `tuning.txt` is format 32 (#198).
