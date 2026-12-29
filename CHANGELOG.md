# Changelog

All notable changes to Wings of Freedom. Each pull request adds a line under Unreleased; a release moves
them under its version (see CLAUDE.md, "Releasing").

## [Unreleased]

- **A second secret plane: the XF-77 Starling** (design/planes/xwing.md, design/aircraft_tree.md,
  design/starling_panel.md). A free US easter egg beside the F-22A Raptor, outside the historical
  lines: the **XF-77 Starling** (internal id `xwing`), an original fictional 1977 US starfighter
  and the game's one fictional aircraft, with a shape and figures inspired by the Incom T-65B
  X-wing from *Star Wars*; the game's own name, L-7 cannons and cockpit panel. Type **XWING** on
  the plane screen (the code keeps its original spelling; either case, no time limit, a wrong
  letter starts over) and a FREE row appears under the US planes beside RAPTOR's; `--xwing` opens
  it unlocked and `--plane xwing` flies it at once. It is session-only (nothing is saved), takes no
  fits or upgrades, earns no points or banked score (kills still count), is never flown by enemies
  and is not offered on a multiplayer save. Four engines (the game's **FJ-77** jets) are modelled
  as two wing-pair engine nodes (losing one side loses that pair and half the thrust), and four
  **L-7** laser cannons as four separate wingtip guns, one at each S-foil tip: four 20 mm-equivalent
  entries, 1,000 rounds a minute and 200 rounds each (800 in all), each firing a red laser bolt
  every shot instead of a tracer, with the game's one laser sound, internal spec `xwing-laser`,
  the 29th gun type (a synthesized 2,400 to 500 Hz falling chirp; no recording is copied). No
  bombs. **Its own cockpit panel:** the dark, round-dial Starling panel, with a round radar,
  analogue-style speed and altitude dials, a round attitude indicator, the L-7 charge cells and an
  `XF-77 STARLING` plate; the F-22A keeps its jet panel. Its model is new original block art at
  1.3 ft per u (29.7 u span, 33.8 u long, 6.1 u high), and it has its own engine, crash, hit and
  gun-balance rows. It appears as the **XF-77 Starling** in every menu.
- **Runway Usage can change in a flown save** (#481, design/bots_and_rules.md, Changing Runway Usage
  later). Runway Usage, Return Window and Runway Cooldown stay changeable between battles once a save's
  rules are fixed: a slot's on the plane screen's RULES, a co-op save's in the lobby by the host. Every
  other rule stays fixed, Banks and Points above all (`with_runway` takes only those three). The page
  opens on them and says LOCKED, EXCEPT RUNWAY USAGE; the yellow warning before the first battle, the
  lobby's line and BACK's hint say so too. `kNetProtocol` stays: no message changed. `--menu rules-locked` and `mp-rules-locked` show it.
- **One pad press counts once with Steam open** (#477, design/controller.md, One press, once). With the game
  started outside Steam, Steam's desktop layout types a key for each button of a Steam Controller while
  the game reads the pad itself, so a press moved two rows or chose twice, and in flight B opened the
  pause menu. The key that echoes a pad press within 0.2 s is dropped (`core/pad_echo`), or the pad's
  press if the key came first; other keys and the mouse work alongside as before.
  - Rarer cases (#479): two quick taps in one slow frame count once each; a Controller row chosen with the right
    stick's click doesn't take that click as its button, nor a slow trigger pull start the wait again;
    and in multiplayer a stick held through a respawn or take-off no longer turns as hard as a key.
- **Multiplayer's kill feed** (#469, design/kill_feed.md; owner, 2026-12-24). The top right corner says
  who shot down whom, and how: the pilot, their plane, LEFT WING, TAIL, PILOT, ENGINE or BURNED DOWN,
  and the plane they shot down with the lost part lit red. Everyone's kills on both sides, 3 rows, 5 s
  each, as the plane starts to fall; a flak cannon for flak, two planes nose to nose for a collision, an
  explosion for a crash. Small solid pixel-art shapes from the planes' own models (`core/kill_feed_art`).
  - **The message bar** no longer says ENEMY DOWN there: points just won show apart for 2 s,
    `POINTS 1,240 + 120`, then add up. Singleplayer is as it was.
  - Options > Gameplay has **Kill Feed**, on by default (`kill_feed` in `settings.txt`); off, the bar
    announces kills as before.
  - The host tells each loss once, as an event (`EventKind::PlaneLost`). `kNetProtocol` 16.
  - `--kill-feed N` fills it with sample rows for a shot.
  - It shows over everything in the battle, edge arrows too, but under alerts and messages (#475; owner,
    2026-12-25): the runway pop-up is drawn over it, with a solid backing while a third row shows. Before,
    the feed's third row could cover part of it.
- **Sighted target is quicker, and no warning** (#472; owner, 2026-12-24): holding the target button
  (T, or B on a pad) takes 0.5 s, from 1 s (`kTargetHoldS`), and the message strip says SIGHTING
  TARGET, from SIGHTED TARGET, in its notice amber, not its warning red. SOS and the extinguisher
  keep 1 s and the red.
- **Hard target assistance reworked** (#468, design/dashboard.md, Auto-targeting; owner, 2026-12-24:
  it "had difficulties leading targets and disengaged/fails to engage as close range. Also the
  throttle control needs to be heavily reworked as it fails to recover").
  - **Leading:** the gauge's aim point goes round the turn the enemy is in (`LeadBy::Turn`,
    `turning_deg_s`), and the steering turns along with it instead of trailing it. Slight has both
    too. Enemy pilots and bots aim as before (`LeadBy::Course`).
  - **Close range:** Hard also takes hold within 25 u of the line of the nose, whatever the angle,
    and lets go past twice that angle.
  - **Your keys:** holding the key of a turn you're both in counted as steering away, so Hard let go
    after 0.35 s and stayed off as long as you steered. Such a key now goes with it (with Maneuver,
    Hard's turn is a tight one), and a key away from the target still takes the plane back at once.
    Hard may take hold again 1 s after the last key away, not the last key.
  - **Throttle:** it finds the setting that holds the speed it wants, never slows below your best
    turning speed in a turning fight, opens up fully near the stall, and goes back to where you had
    it when Hard lets go (owner).
  - **Measured** against level-10 pilots, 40 one-minute fights each: on target 13% to 54% in a P-26A,
    4% to 92% in a P-36A, 2% to 83% in a P-51D; stalled 52% to 5%, 45% to 0% and 13% to 0%.
  - `kTuningFormat` 73: `autotarget.near_u`, `near_release_share`, `fight_heading_deg`,
    `fight_turn_deg_s`, `tight_stall_margin` and `follow_share` are new, and `full_throttle_u_s` is
    20, from 10. No protocol change.
- **Bot skill rework: one skill ladder** (#432, design/skill.md; owner, 2026-12-22). The bots' four
  skills played almost the same, an Ace no better than a Veteran, and none ever wasted a shot. Now
  every number that changes with skill sits on a ladder of ten levels (`core/skill`, `SkillParams`,
  `Skill`), a mark at levels 1, 4, 7 and 10 and a straight line between; Rookie, Seasoned, Veteran and
  Ace are those four. A low level misreads its shot and fires when it only thinks it's lined up, turns
  wide, eases off too late, takes the nearest enemy, tires of a chase, and is late to see its player
  under attack. A high level turns with its target instead of after it, which ends the circling
  stalemates, and a Veteran or an Ace that still circles without a shot slows to cut inside, then wins
  its speed back.
  - **Measured** (seven alone for 6 minutes, 32 runs): Hunters 19.0, 37.3, 47.4 and 57.0 kills
    (46, 54, 56 and 53 before); 19.5% to 74% of their rounds hit; a P-40E against a Bf 109F-4 is
    finished in 2 minutes 99% and 100% of the time by a Veteran and an Ace.
  - The bot panel's skill hints say what each is like. `kTuningFormat` 63: `skill.*` and
    `bots.*_level` replace `bots.*_wave`, `ace_aim_deg`, `ace_reaction_s` and the bots' per-skill
    `*_maneuver_deg`, `*_speed_margin`, `*_regain_pitch_deg` and `*_notice_s`. No protocol change: the
    host flies every bot.
- **Enemy skill by plane type** (#432, design/skill.md, The enemies; owner, 2026-12-22). A plane type
  new to the waves starts with level 1 pilots, rising 1.5 levels a wave, each up to a level either way;
  the last type of a line reaches level 10 in its 7th wave (`type_level`, `pilot_level`,
  `enemy_skill`, `core/waves`). It was one skill for everyone by the wave, at its best from wave 7, and
  hardly showed. A poor enemy misreads its shot, turns wide, eases off late, goes for the nearest player
  and breaks off after 2 s; the best fires only when it would hit, turns with you and goes for the
  biggest threat. Enemies still never use Maneuver.
  - **Measured** (hits four Seasoned Hunters take in 6 minutes, 48 runs): 102 from level 1, 330 from
    level 5 and 401 from level 10, against 379 before. Whole runs: from wave 1, 299 (447 before); from
    wave 7, 310 (379); from waves 16 and 31 as before.
  - The practice range's rookie, regular, veteran and ace are levels 1, 4, 7 and 10. Flak, the bombers'
    gunners and the SOS escort still go by the wave. Nothing is saved or sent. `kTuningFormat` 64.
  - `tests/test_net_play.cpp`: the auto-targeting check over the network averages four enemies' dice; it
    hung on one.

- **Fixed: flak guns and planes' gunners saved up shots while holding their fire** (#451). A gun with
  one of its own side in the way kept counting down to its next shot, then fired everything it had
  saved, one round a tick: a German MG 34 held for 2 s fired 45 rounds in the next second instead of
  15, and an MG 15 rear gunner held for half a burst still got all of it off. Now it fires at once
  if it was ready and carries on at its real rate (`fire`, `core/flak`; `fire_crew`,
  `core/gunners`). A gun that never holds its fire is unchanged. No change to tuning, saves or
  messages.

- **A friend close to your screen shows a "!"** (#466; owner, 2026-12-24: "Have friendly arrows turn
  into exclamation marks with an arrow above or below it (depending on altitude relative to the
  player) when they are getting close to the players screen"). A teammate or an SOS escort within
  half a screen of your view has its own "!" in place of its arrow, in its green or blue with a dark
  edge: an arrow over it when they're higher than you, under it when they're lower, a bar over and
  under it when they're within 750 ft of your height. It's drawn over every arrow. Friends' shared
  arrow now slides over when another of them becomes the nearest, in place of jumping.
  `screens_out`, `height_mark` and `mark_rects` in `core/edge_arrows`. No tuning or protocol change.
- **An edge arrow for each enemy** (#464; owner, 2026-12-24: "de-cluster enemy arrow indicators").
  Enemies within about 25 degrees of each other shared one arrow; now each fighter off screen has its
  own. Arrows too close together, teammates' and the escort's too, stand side by side along the edge
  instead of over one another, each still pointing its plane's true way, and slide as planes come, go
  and change places. Past about six in one place (big waves) they squeeze together. Farther
  enemies' arrows are darker, to half as bright at 6,000 u; the locked target's stays white and is on
  top. Teammates still share by direction, as bombers would. New `core/edge_arrows` (`EdgeArrows`,
  `spread_along`); `draw_edge_arrows` only gathers and draws. No tuning or protocol change.
- **Teammates green, your escort blue, enemies red** (#461; owner, 2026-12-23). In a battle every
  teammate, player or bot, has the same green name tag, edge arrow and height chevrons, instead of
  their own colour, and teammates in about the same direction share an arrow; the SOS escort's are
  blue (they were green), and enemies' arrows a clear red (they were orange-red). The jet's radar
  follows. The locked target stays white, an enemy's chevrons still turn red only when you're level,
  and the lobby and the scoreboard keep each player's own colour (`kEnemyArrow`, `kTeammateArrow`,
  `kEscortArrow`, `core/mp_screens`). **The edge arrows no longer have a height mark** beside them
  (higher, level or lower), whoever they point to, and are slimmer, so their tip is plain
  however they're turned (`arrow_outline`, `core/view`).

- **Japan, a fourth nation** (design/japan.md): twelve fighters, the A2N3 (1933) to the N1K2-J (1945), each
  with its model, markings, researched figures, upgrades and armour by zone (design/ladders). It has its
  hangar tab, its progress in the saves (`jp`), five new engine sound families (Kotobuki, Sakae, Sakae
  with stacks, Ha-109, Homare), its flak guns and its bomb. An Allied pilot's Escalation run, and
  training, now meet Germany or Japan, and the game rules tick Japan (`kEnemyJapan`). `--nation jp`.
  Nine of the twelve have 80 to 95% of a fighter's health in the wings, body and tail, being built lighter.
  Each has an Ace and a Tour Complete look (design/looks/jp.md, `core/looks_jp.inc`), and its guns have
  their real sounds, six of them new (design/sound_guns.md, Japan's guns). Network protocol 15.

- **Sound S2.2, guns, step 0: the guns' data for their sound** (#408, design/sound_guns.md, The
  events). Every stock and fitted gun names its real gun (`GunType`, 22 of them, from the
  Browning .303 to the M61A2; `gun_type_id` gives each sound's id) and whether it fires through
  the propeller (`synced`); `design/fit_figures.md`'s gun entries name both and
  `tools/fit-data/gen.pl` writes them. Each round carries the gun slot it came from
  (`Round::gun`, 0 for flak) and a round's hit on a plane names it (`Event::gun`), so a hit and a
  near miss know their calibre on a client too. Nothing in the simulation reads them. Network
  protocol 14 (both are in the snapshot and the events). Options > Audio's Guns row is live.
  **Step A, the gun model:** each gun is built from its real figures (muzzle energy, weight,
  action), as integer-only tables per gun type and rate (`core/gun_model`, pinned by golden
  hashes on MSVC and clang): a muzzle report whose pitch falls and length grows with the cube
  root of its energy, its action's cycle (bolt, feed, slam; not heard since step C), and the thump
  into the airframe, in five mixes (close, cowl, wing, gunner, outside). The gun voice plays
  a plane's guns at exactly the game's rate, its barrels slightly apart. Specs in
  `assets/sound/guns/` (`core/gun_spec`, mistakes by line) for the Browning .303, MG 17,
  .50 Browning, MG 151/20 and Hispano II; `--sound-sheet` renders them and five planes' fits.
  Each shot is thump-led: a heavy thud with its crack 2 dB over it (the owner's pick by ear).
  **Step B, your guns in flight:** `game/gun_sounds` plays your plane's shots as the simulation
  fires them (each `GunState::fired` difference, by `core/gun_listen`), in ARCADE unmuffled and in
  SIMULATION through your cockpit, your own gunner from behind; no guns at a Guns volume of 0. One
  voice a firing plane (`core/gun_voice`: 24 playheads, the shared body) goes through its own
  look-ahead limiter, integer-only, so its peaks never pass -3 dBFS. Eight Brownings then play
  about 6 dB over your engine in ARCADE (`sound.own_guns` 0.4; the owner's pick by ear after
  v0.1.2-pre.8, at 14 dB) and about level with it in SIMULATION (`sim_own_guns` 0.63), your gunner
  at a share of your guns (`own_gunner` 0.7). The mixer keeps your engine and your guns when it's
  full, drops the quietest as heard (a type at volume 0 first) and tells what it dropped; its cap
  is 48. The pause fade applies one share to the types' sum. Specs for the other 17 guns, and a
  generic one for each calibre (`assets/sound/guns/`), with a test that every gun a plane or fit
  carries has its own. The sound board's GUNS rows fire any gun, or any plane's fit, while G (a pad's LT) is held;
  `--sound-sheet` renders every gun and every fighter's fits. `draft-gun-burst` is gone. Tuning
  format 61 (`sound.own_guns`, `sim_own_guns`, `own_gunner`, `gun_level_spread`, `gun_detune`,
  `gun_start_ms`, `gun_drive_db`, `gun_ceiling_db`, `gun_attack_ms`, `gun_release_ms`).
  **Step C, others' guns:** every other plane that fires is heard, fighters and their rear gunners,
  teammates and bots (bombers' gunners too, once bombers are back in the game, #283), the 8
  nearest at once (`sound.gun_voices`; `core/gun_listen`, `OtherGuns`):
  one voice a plane in the outside mix, at a share of your guns' loudness (`other_guns`), by
  distance with pan and Doppler, dulled by the air (`gun_far_hz`) and in SIMULATION by your canopy,
  its barrels each on their own clock however far off. In a joined game they're counted from the rounds the
  host sends (`RoundCounts`), so the messages don't change. Another plane's engine or guns dropped
  in a crush come back as soon as there's room, engines first (`Audio::room`). A synchronised gun
  has the cowl mix wherever it sits, so the Fw 190s' wing-root guns sound the same on every
  version in SIMULATION. In a joined game your engine's revs, heard and on the rev counter, run on
  your own ticks, so late snapshots no longer hold them still. The sound board flies a gun, a fit
  or a bomber's gunners past (F; `--board-fly S` for a shot), and `--sound-sheet` renders fly-bys.
  Tuning format 65. Every gun lost its click (the owner's pick by ear after v0.1.2-pre.10): the
  mechanism is off in every mix, and each shot's crack rises over 0.4 ms times its size instead of
  starting at full height.
  **Step D, hits:** every round that strikes a plane is heard by its calibre and by what it struck:
  fabric, metal, an engine, armour (where `armour_share` halves the damage) or the Mosquito's wood,
  each part by the plane's real construction (`core/hit_sound`, all 55 planes, a test failing on a
  missing row). The bank is integer-only and built at load (`core/hit_model`: 9 calibres, 5 surfaces,
  5 different hits of each), dry and real after the owner found the first build "a little too
  cartoonish": dense, damped rings, no pitch glides, no ticks (checked over every hit). Each struck
  plane has a hit stream in the mixer (`core/hit_voice`), planned from each tick's events
  (`core/hit_listen`): hits on you kept and panned to the wing they struck (`sound.hits_on_you` 1.4),
  yours on others at a set level (`your_hits` 1.0), others' on others by distance (`other_hits`,
  the `hit_voices` 6 nearest). The sound board has a HITS row for each calibre, and `--sound-sheet`
  renders them. Nothing in the simulation or the messages changes. Tuning format 66. Near misses come
  next.
- **Sound S2.3, step 1: bombs** (#409, design/sound_blasts.md). Every bomb is heard falling and
  bursting, yours too. Each of the roster's 23 weights has its real charge, researched with sources
  (`bomb_charge_g`), and a blast built from it, integer-only (`core/blast_model`: 8 sizes, 4
  different blasts of each, noise in layers, no note held, checked against free recordings kept
  outside the repo). `core/blast_listen` plans them from the `Blast` events and the falling bombs:
  by distance and height alone, the far ones' crack taken off by the air. In ARCADE a blast comes
  with its flash; in SIMULATION its sound takes its time to reach you, and waits while the battle is
  held. The rush of a falling bomb (`bomb-rush`) rises with its speed, with pan and Doppler.
  **A final limiter** on what the device is fed (`FinalLimiter`, `core/mixer`): a crowded moment
  that would pass full scale is turned down instead of crackling; under its ceiling every sample is
  as it was, 1 ms later. **Options > Audio:** the Explosions volume is live. The sound board has a
  BOMBS row for each weight, and `--sound-sheet` renders them. `draft-explosion` is gone. Nothing in
  the simulation, the saves or the messages changes. Tuning format 67 (`sound.blasts`, `whistles`,
  `blast_voices`, `whistle_voices`, `blast_far_hz`).
  **Step 2, crashes:** every plane that hits the ground is heard by how it came in (the crash site's
  own split), its real weight and what it's made of: a steep one's slam with the fuel going up, a
  middle one's slam, tearing and fire, a shallow one's long scrape (`core/crash_model`, integer-only;
  `core/crash_sound`, a weight for all 55 planes). A collision in the air crunches and tears by both
  planes. Your own crash is never dropped and rings out over the death screen while everything else
  fades over a second (`EffectsHold`, `Mixer::hold_effects`), as the sounds do when you leave the
  battle area (`sounds_fade_out`). The sound board has CRASHES rows, and
  `--sound-sheet` renders them. Tuning format 68 (`sound.crashes`, `own_crash`, `collisions`,
  `own_collision`, `slide_long_s`, `slide_short_s`, `death_fade_s`).
  **Step 3, flak:** heavy shells burst with a hard crack and a deep whump by their real charge
  (`core/flak_model`, integer-only), their guns thud from the ground when you're low and near, and
  the nearest 4 light guns fire with the gun model's sounds at their real rates (`core/flak_sound`,
  `core/flak_listen`). In a joined game the shots are counted from what the host already sends. All
  of it follows the Explosions volume. With every voice busy, a blast that has nearly died away now
  gives way before a louder engine (`PlayOptions::level`). The sound board has FLAK rows, and
  `--sound-sheet` renders them. Tuning format 69 (`sound.flak_bursts`, `flak_fire`, `flak_near_u`,
  `flak_guns`, `flak_voices`).
  **Fixed on the way:** in a joined game your own crash could leave no crash site (and so no sound),
  when a height correction was still being eased in as you hit (`ClientSync::drawn_own`).
- **Sound S2.4, first part, step 4: hurt and dying engines** (#410, design/sound_blasts.md). Every
  engine runs rougher as it's damaged, by its own health, each of a twin's by itself: misfires from
  a third of its health gone, a metal knock from two thirds, coughs near the end
  (`core/engine_fault`). On the engine model each firing is played or missed by itself; the recipe
  engines and the jet get dropouts and a wavering pitch. It dies by its cause: shot out (a bang,
  grinding, a dead stop), burnt out (it seizes), out of fuel or its tank ruptured (it sputters,
  backfires and fades). Most of a nearly dead engine's coughs backfire too. The cause is worked out
  from what the game already sends (`core/engine_listen`), so a joined game hears the same.
  **Gliding** has the wind, and the propeller's whoosh while it still turns (`core/glide_listen`,
  `game/glide_sounds`, `glide-wind` and `glide-prop`). A plane falling with a good engine races up
  to 25% over its rated revs. **Options > Audio:** the Wind & Cues volume is live, the last of the
  four. The sound board plays an engine's troubles with G, and `--sound-sheet` renders them
  (`hurt-*`). A whole engine sounds sample for sample as before, and nothing in the simulation, the
  saves or the messages changes. Tuning format 70 (`sound.engine_miss`, `engine_knock`,
  `shot_out_s`, `burnt_out_s`, `sputter_s`, `backfire`, `howl_over`, `glide_prop`, `glide_prop_rpm`,
  `glide_wind`).
- **Sound S2.4, first part, step 5: wounds** (#410, design/sound_blasts.md). A wound of yours takes
  everything you hear down to a dull murmur at once (500 Hz, 8 dB), clearing over 4 s, or 5 s from
  the second on, with a faint ringing in its own place outside the voices' limit
  (`wound-ringing`, under Wind & Cues). Until you're patched up your hearing stays duller: in
  ARCADE above 7,000 Hz after one wound and 2,500 Hz after two, in SIMULATION by the cockpit's own
  cutoffs, half an octave down a wound. The fatal one is heard clear, from outside. The mixer does it
  in one place, on the sum of all that pauses with the game (`core/wound_listen`,
  `game/wound_sounds`), so a sound that starts meanwhile is dull from its first sample. Only yours
  in co-op, from what the host already sends. The sound board has a `wound-ringing` row whose scenes
  G plays, and `--sound-sheet` renders them (`wound-*`). Unhurt, every sound is sample for sample as
  before. Tuning format 71 (`sound.wound_hz`, `wound_loss_db`, `wound_first_s`, `wound_second_s`,
  `wound_dull_hz`, `wound_dull_2_hz`, `wound_cockpit`, `wound_ringing`).
- **Sound: the engines and the guns balanced** (#455, #454, design/sound.md, Balance; owner,
  2026-12-23). Every plane's and engine step's own engine is as loud as the Merlin at full throttle,
  measured by BS.1770's loudness (`core/loudness`), and the recipe engines fall with the throttle as
  the engine model's do (7 dB at half, 26 at idle; they hardly fell). Another plane beside you is no
  louder than your own engine (`sound.other_engines`), and a crowd of them at most 3 dB over one
  (`engine_crowd_db`), the nearest turned down least. Every fit's guns are within 3 dB of one
  another, the heavier a little louder and the Hurricane I's eight Brownings unmoved
  (`gun_range_db`), and others' guns have a ceiling of their own (`gun_crowd_db`). The planners do it
  (`core/balance`, `VoiceParams::trim`), so the voices' limit ranks them as before. Whole engines are
  no longer cut flat near the dive limit (16 of 149 plane and step pairs crackled there). Bombs,
  crashes, flak and hits are as they were. Watching a teammate plays at your own engine's level, so
  the sound no longer jumps 8 dB as the view switches in ARCADE. `--sound-sheet` renders `balance-*`
  and fails outside the limits. Tuning format 72.
- **Sound: one standard for everything outside your plane** (#463, design/sound.md, The standard
  for every sound; owner, 2026-12-23). Every outside sound plays at ARCADE's level in both Sound
  Modes, fades with distance, and in SIMULATION then goes through your canopy or open cockpit. Other
  planes' engines, guns, light flak guns and hits took SIMULATION's louder levels before; what's
  yours still does. Your hits on others fade with distance, with Doppler, and sit under the engines
  (`sound.your_hits` 1 to 0.25, `sound.other_hits` 0.7 to 0.18); hits on you don't
  change. The one exception is the plane you watch from the camera: its engine stays at your own
  engine's level. In SIMULATION the rest is about 6 dB louder and clearer from there than through
  your canopy.
  `tests/test_sound_standard.cpp` holds every kind of outside sound to it. `--sound-sheet` renders
  `hits-quiet-*` and `outside-*`. Tuning format 74.
- **Sound: pops for engines on recipes** (#419, decided 57, design/sound_engine_model.md, The
  families on recipes; owner, 2026-12-24). The Allison, Allison Turbo, Jumo 210/211, Jumo 213,
  Kestrel, BMW VI and Sabre keep their recipes, whose steadier, fuller note the owner prefers to
  the engine model's, and pop after a throttle chop and in a dive with the throttle back, as the
  Merlin does. A recipe's `afterfire` line turns them on. They're the engine model's own pops
  (`core/engine_pops`), added beside the recipe in the same voice: with none sounding, the engine
  is sample for sample as before. `--sound-sheet` renders `pops-*`. No new tuning key.
- **Sound, step S1: the audio engine** (#210, design/sound.md). Everything is synthesized from
  text recipes (`assets/sound/*.txt`, a `custom/sound/` file of the same name in its place, both
  re-read live): an integer-only synth (`core/synth`, pinned by golden hashes on MSVC and GCC),
  the recipe format with mistakes listed by line (`core/sound_recipe`), pan, distance and height
  falloff, Doppler and damage muffling (`core/sound_space`), and a mixer with an effects bus, a
  music bus with its own reserved voices, loudness-shaped volumes, a mute, a background fade and
  a pause for the effects (`core/mixer`). `game/audio` runs it on SDL's audio thread, fed through
  a lock-free ring (`core/spsc_ring`); with no audio device the game runs silent. Tuning format
  54 (`sound.*`). **Options > Audio** opens (it was greyed): Master, Effects and Music as 10-block
  bars (defaults 100, 100, 70), Mute, Quiet in Background (On), saved in `settings.txt`; `--menu
  audio`. **The sound board**: `--sound-board`, or Options > Audio's Sound Board row in test
  builds only, plays every recipe, with a fly-by, muffling and a throttle for loops.
  `--sound-sheet DIR` renders each recipe to a WAV, a waveform and spectrum picture and its
  numbers. The sounds so far are synth tests and drafts of a gun burst, an explosion and an
  engine, on the sound board only; nothing plays in flight until S2 (#211).
- **Sound S2.1: engines** (#407, design/sound_engines.md). Every plane's engine is heard in
  flight, matched to the real one in 8-bit fashion. 19 engine families (Kestrel, Merlin and
  two-stage Merlin, Mercury, Hercules, Sabre, BMW VI, Jumo 210/211, Jumo 213, DB 60x, BMW 801,
  Allison and turbo Allison, Wasp, Twin Wasp, Double Wasp and turbo Double Wasp, Cyclone, jet),
  researched with sources and checked against free-licence recordings kept outside the repo.
  `core/engine_sound` gives every plane and engine fit step its real engine, family, rated rpm
  and prop (a coverage test fails on a missing row), so an engine or prop fit changes the sound.
  New recipe lines `rpm`, `idle`, `bark`, `rough`, `follow`, `swell` and `prop` (the S1 golden
  hashes unchanged, a third pins them); twins play two engines slightly apart so they beat.
  `core/engine_listen` and `game/engine_sounds`: your engine is a steady bed under the fight;
  every other plane (the nearest 8) pans, falls off and Doppler-shifts by distance; down or
  watching a teammate you hear from the camera; the effects hold while a singleplayer world is
  paused or frozen. A joiner keeps its own `sound.*` numbers. Tuning format 58 (the high-cut's keys
  below, with `sound.twin_detune`, `sound.own_engine`, `sound.engine_voices`; Sound Mode's
  `sound.canopy_hz`, `sound.canopy_gain`, `sound.open_cockpit_hz`, `sound.open_cockpit_gain`,
  `sound.sim_own_engine`). Tools: `--ref-sheet DIR`
  pictures reference WAVs (with the new pulse panel, an engine's firing note) and the sound
  board plays an engine as each plane that uses it (Q/E; `--board-sound`, `--board-as`).
  **Sound Mode** (Options > Audio, owner 2026-12-19): ARCADE (the default, open air as above) or
  SIMULATION, heard from the cockpit while you fly: the outside muffled through the canopy (less
  in an open cockpit, by each plane's real one) and your engine loud and close; from the camera
  it's open air, and a stopped engine still leaves you in the cockpit. Saved as `sound_mode`;
  the board's C key (pad RT) and `--board-mode arcade|simulation` hear a plane in either mode
  (it opens in ARCADE; Enter plays the engine at that mode's in-flight level).
  **Type volumes** (Options > Audio, owner 2026-12-19): Engines, Guns, Explosions and Wind & Cues,
  indented under Effects, each a share of it (Master x Effects x the type's), default 100, held by
  Mute; Guns, Explosions and Wind & Cues greyed out until their sounds land (#408-#410); the sound
  board follows them. Saved as `engines_volume`, `guns_volume`, `explosions_volume`,
  `wind_cues_volume`.
  **Engine high-cut** (owner 2026-12-19): every engine recipe has a `highcut HZ` line (two 12 dB
  low-passes, integer, after the twin mix), the BMW 801 cut hardest (5500 Hz) for its scratchy top;
  `sound.engine_highcut` moves them all live. In SIMULATION your own engine is muffled too, more
  lightly than the outside (2000 Hz under a canopy, 4500 Hz in an open cockpit). Tuning format 58
  (`sound.engine_highcut`, `sound.sim_own_canopy_hz`, `sound.sim_own_open_cockpit_hz`); a fourth
  golden hash pins the cut.
  **Warm rework** (owner 2026-12-20, "less harsh": rounder, warmer): every engine recipe's tones
  low-passed to track their pitch (`filter ... track`), the Sabre's note a triangle, half-rate rows
  sines, the bark soft (`bark ... rise`) and darker, crackle dark pops, the whines 3-8.5 dB down
  (the turbos and the loudest superchargers most; the BMW 801's fan kept), the jet's hiss a
  third; at full throttle, energy above 2 kHz 8-17 dB down (above 4 kHz 23-32), and more at idle,
  with RMS, pulses and main pitches unchanged (the Sabre's and the Cyclone's main pitch read
  higher at idle and cruise, design/sound_engines.md); a fifth golden hash pins the new synth
  paths.
- **Sound S2.1b: the engine model** (#419, design/sound_engine_model.md; owner 2026-12-20: "Redo
  all of the engine sounds from research", as real as possible, each engine modelled from its
  real specs, per variant). The spec: 32 variants from the game's 79 engine names, free-licence
  recordings analysed, why pre.6 isn't real, the integer model, the spec-file format, the CPU
  budget, validation and the build plan, with the owner's 30 answers. **The engines' rpm, the
  tachometer's now and the sound's from step 4** (`core/engine_revs`, `revs.idle_share` and
  `revs.settle_s`, tuning format 59; until then the sound keeps the recipes' throttle pitch): on
  every plane the revs scale with the throttle, from idle to rated at full throttle and never
  past it (owner, decided 30: "keep the max throttle the highest rpm for engines and scale it
  that way"; no governor, dive overspeed or windmilling), settling on a new throttle over about
  a second. The tachometer reads each engine's revs as a share of its own rated rpm, rated at
  the last tick on every plane (`tach_angle` replaces `rpm_angle`), and the needle wag and
  cockpit damage's stuck tach follow them. **Steps 1-2:** the spec's Validation measures in
  `--sound-sheet` and `--ref-sheet` (`--ref-cylinders N` for the comb); the spec-file format
  (`core/engine_spec`, mistakes by line, `like` and `custom/`) and the integer engine model
  (`core/engine_model`: crank clock with wander, the real firing order with per-cylinder trim and
  jitter, exhaust pulses and the stubs' ring, flow noise, afterfire, the prop's blade-pass, a
  whine only with vanes; no allocation, 0.2-0.4% of a core per engine with the throttle moving).
  **Generic engines** (owner, decided 31-46: "Let's just make some generic engines"): one
  generic spec per engine family, set by ear rather than matched to recordings, no whine, a
  quieter idle (`closed`); the first six in `assets/sound/engines/`: `merlin`, `merlin-2stage`,
  `db60x`, `bmw801` (with a soft fan hum), `double-wasp` and `double-wasp-turbo` (muffled through
  its turbo), each no louder than its pre.6 recipe and no brighter above 2 kHz than the
  two-stage Merlin, rendered by the sheet as a plane of the family at idle, half throttle, full
  and a throttle chop; 19 golden hashes. **In the game** (build plan C, decided 47-52): every
  plane of those six families plays the model on its own row (rated rpm, blades, reduction and a
  new prop-diameter column); a missing spec or one with mistakes falls back to its recipe, logged
  by line; the other families and the jet keep their recipes. Each heard plane has its own revs
  (`core/engine_listen`), and one running rule (`engine_running`) serves the sound and the
  tachometer, which idles at the spec's idle. The mixer keeps a pool of 40 model voices set
  aside at start (Doppler by resampling, fades, nothing allocated on the audio thread). A
  throttle shut at speed brings afterfire as a chop does (`overrun` from the throttle and the
  speed over the flight model's level speed); the Mosquito keeps its shrouds; the model obeys
  `sound.engine_highcut`; the sound board plays the model as the chosen plane at its level
  speed. Peaks held to -6 dBFS (the pops halved); the loudness and brightness guards are tests;
  a busy scene costs about 2.8% of a core (5.3% all twins).

## [0.1.1-3] - 2026-12-23

- **Copy and paste in the text boxes** (#456; owner, 2026-12-23): save slots' and co-op saves'
  names, the pilot name, Join's address, both password boxes, the port, ADD IP, and a saved
  server's name and address (design/menus.md, Text boxes).
  - **Keys:** Ctrl+V adds at the end, Ctrl+C copies the box and Ctrl+X cuts it. Ctrl+A highlights
    all of it, so the next key or paste replaces it, and Backspace or Delete clears it.
  - **Passwords** are pasted in, never copied out (owner).
  - **A paste** is the clipboard's first line with text on it (`paste_line`), kept to what the box
    allows; the port takes only digits, or none of it.
  - **Code:** the highlight is one state in core (`MpFront::selected_box`, `SlotList::selected`)
    with `mp_select_all`, `mp_copy`, `mp_paste` and `slot_select_all`. The front end reads the keys
    by the keyboard's layout (`edit_key`; AltGr still types) and calls SDL's clipboard.
- **The battle keeps real time while someone is in the Hangar** (#424; owner, 2026-12-21: "The
  multiplayer games lag when the host goes into the hangar (treat it like if anyone goes into
  the hangar)").
  - **The bug:** in a network battle, the front-screens branch (the Hangar at base, a late
    joiner's, PAINT and fitting) counted the battle's ticks from `last` to `bg_now`, but reset
    `last` after `present()`. So each frame's drawing and present wait never reached the clock,
    and the battle ran slow: on the host, for everyone.
  - **The fix:** the clock now runs on from `bg_now`, as in flight. Screens with no battle under
    them still reset it after present.
  - **Measured hidden** (temporary test code, not committed): 600 ticks in the host's Hangar took
    16.9 s before the fix and 10.00 s after.
- **Teamkill Penalty None costs the victim nothing** (#423; owner, 2026-12-21, "the killed party
  still loses their points when they shouldnt"). Under the game rules' Penalty None, a player
  shot down by a teammate or a bot used to lose their unbanked points as in any crash, as the
  design said, though the page's hint read "no points lost". Now they keep their unbanked points
  and their multiplier, as on a landing (owner). Under Timed its timer runs on while they're down,
  and the multiplier still carries on only while a player is in the air. The guilty party loses
  nothing, the teamkill is still counted, and under Persistent the death resets nobody's
  multiplier. 1:1 and +1:-1 are unchanged, and a plane down with no teammate to blame loses all
  as before. The hint reads "None: the victim keeps their points and multiplier, and the guilty
  party loses none." The host decides, so `kNetProtocol` stays (`core/seats`, `crashed`;
  `core/game_rules`).
- **A teamkill goes by the hit that sent the plane down** (#423; owner, 2026-12-21, "If the last
  bullet was a teammate"). It went by whoever did the plane the most damage in that life, so a
  player nicked once by a teammate who then flew into the ground counted as teamkilled. Now a
  teamkill is a plane that damage sent down when the last hit before that was a teammate's
  (rounds, blasts and collisions; a hit doing no damage doesn't count; owner). Sent down means
  falling (a wing or the tail off, the pilot killed), every engine destroyed (from the moment the
  last one dies, though a player's plane glides and may still land, which clears it), or the tank
  run dry while leaking (owner). Hits on a plane already sent down don't count, and a plane flown
  into the ground still flyable, or run dry without a leak, is nobody's. Once a tank has run dry
  with no leak, only a fall sends the plane down, not a later hole or a hit on its stopped engine
  (owner; `Seat::ran_dry`). It's the one rule for the
  scoreboard's count and every Penalty; an enemy's kill still goes by the most damage. Each seat
  keeps `last_hit`, fixed into `sent_down_by` when damage first sends the plane down, in place of
  `hurt_by`; both stay on the host. The tick's round and blast hits are taken before the
  collisions (`seats_hits`, run by `step()` after the projectiles move), so a ram comes after
  them as it does in the game (`core/seats`; `core/damage`'s `engines_lost`; `PlayerDown`'s `by`
  is now what sent it down).
- **Combined fire** (#444; owner, 2026-12-22: "allow both guns and cannons to fire on the same button
  or trigger pull"). A setting, off by default, on both of the Controls page's tabs: while it's on,
  either fire button, key or pad, fires every machine gun and cannon. It's above Fire guns on the
  Controller tab, whose list of jobs then reads ALL GUNS for both buttons, and below the keys on the
  Keyboard tab. The resets leave it alone. Saved as `combined_fire` in `settings.txt`
  (`core/controls`, `combine_fire`; `core/menu`; `core/settings`). Bombs, the rear gunner, enemies
  and bots don't change, and `kNetProtocol` stays: the command already carries both flags.
- **Mouse buttons as bindable keys** (#445; owner, 2026-12-22). The Keyboard tab takes the left,
  right, middle and two side buttons (LMB, RMB, MMB, MB4, MB5) for any action, in either slot. None
  are bound at first.
  - **As keys:** they're held, tapped, moved, cleared, reset and saved the same way. A slot waiting
    for a key takes any mouse button, so a click on another row no longer cancels the wait; Esc
    does.
  - **Between the menus and flight:** a click that closes a menu isn't a flight input until it's let
    go (`PadGate`, the pad's). While you fly with one bound the pointer stays inside the window,
    hidden, so a click can't land on another window and pause. As a menu takes over it shows, and
    clicks wait until it has moved about 12 pixels, so firing as the end screen opens can't choose a
    row (owner; `core/menu_nav`, `ClickWait`).
    Out of focus, no mouse button fires.
  - **A double-click on a slot** starts its wait without binding LMB (owner; `double_click`).
  - **Codes:** 512 to 516, past SDL's scancodes (`core/settings`, `mouse_code`). v0.1.1 to v0.1.1-2
    don't read them: that action has its default key there.
- **No button changes how you aim** (#433; owner, 2026-12-22: in multiplayer testing "the target
  assistance and aim tolerances would randomly change during our games"). The Aiming tolerance
  button (G, D-pad Left) and the Target assistance / aid button (H, D-pad Right; held 1 s, the
  Targeting Aid on or off) are gone from the keyboard and the pad, and from the Controls page. The
  three settings change only in Options > Gameplay, during a game too, and keep their values.
  - **Causes:** one stray tap was enough; and while you waited to respawn, D-pad Right switched the
    teammate you watch and cycled Target Assistance too, as the tap-and-hold timers read the pad
    past the spectating code.
  - **Bindings:** G, H and D-pad Left and Right are free. An older `settings.txt`'s lines for the
    two actions are skipped without a warning, and gone at the next save (`core/settings`).
  - **Gone with them:** `cycle_aim`, `cycle_auto_targeting`, `toggle_targeting_aid`, the AIMING
    TOLERANCE: X (GAME RULE) notice and the message strip's red notices, which nothing else used.
    `kNetProtocol` stays: no message changed.
- **Rejoining keeps your Aiming Tolerance** (#440). In multiplayer under Player Aiming Tolerance
  User, a pilot back before their old plane was down had their rounds judged as Loose for the rest
  of the battle: their game says its Aiming Tolerance once, and the host put it on the falling
  plane's seat, which then started afresh. The host now keeps it, as it did an early DONE in the
  Hangar, until the seat is theirs (`net/game_link`, `HostLink::Waiting`).
- **The gauge and the level bars go by the game's rule** (#441). Under Player Aiming Tolerance None,
  Loose or Tight, the targeting gauge's green rim and the red level bars still went by your own
  Aiming Tolerance, though the host judged your rounds by the game's. Both now use the rule in force
  (`core/weapons`, `your_height_rule`). `kNetProtocol` stays for both: no message changed.
- **The machine guns hit harder** (#429; the owner's balance tune, 2026-12-21, from the calibre
  sheet). Damage a hit: rifle calibre (.30, .303, 7.92 mm) **3.5** (was 1), .50 and 13 mm **6**
  (was 2.5); the cannons are unchanged. It goes for every plane's guns: yours, the bots', the
  enemy fighters' and the gunners'. The ground flak keeps its own damage.
  - **The shop stays as it was** (owner): GUNS fits are still priced and ordered by their fire at
    the old 1 and 2.5, the new `price.priced_rifle_damage` and `price.priced_heavy_damage`. At the
    new damage alone, 37 of the 58 gun fits' prices and 4 planes' GUNS lists would have moved.
  - `kTuningFormat` 54 on release/0.1.1 (62 on main), so a kept `tuning.txt` with the old numbers
    is set aside. No protocol bump: the host runs the battle and sends its `tuning.txt`.

## [0.1.1-2] - 2026-12-20

- **A bought upgrade is fitted at once** (#414; owner, 2026-12-20, "upgrades should be immediately
  equipped on purchase"). Buying still takes two presses on the fitting screen, and the second now
  fits it too, in place of the fit on that part, which stays owned; an armour kit goes into every
  zone it covers. It took a third press before. The hint reads `ENTER TWICE: BUY AND FIT` on one
  line; the price stays on the fit's row, and once the first press lights it the row says `BUY?`
  and the hint `ENTER AGAIN: BUY AND FIT` (owner). `buy_fit` and the save format are unchanged, so
  a host's check of a co-op save is too (`core/fitting`, `fitting_select`; `game/hangar_view`).
- **The level height bars are red** (#415; owner, 2026-12-20, "it blends in too much with the
  landscape"). The height chevrons' flat bars, on an enemy or a drone when you're level with it,
  are bright red, rgb(255, 48, 48) (`kTargetingLevel`), not the bracket's amber, and 5 x 3 pixels,
  centred on the middle row, not 4 x 1 (owner: "Make the bar a little thicker", then "3px,
  centered, slightly wider"; every level bar, friendlies' too). Off-level
  chevrons stay white, friendlies' stay in their own colours, and the bracket keeps its amber
  while auto-targeting holds (`core/height_aid`, `game/main.cpp` `draw_height_aid`).
- **Height chevrons on every plane in view** (#418; owner, 2026-12-20, "make the altitude always
  visible"). They were only on planes, and drones, within your guns' reach. Now every enemy,
  escort, flying teammate and practice drone gets them, near or far, and the bars turn red when
  you're level at any range (owner). They're still part of the Targeting Aid, hidden with it off.
  `height_aid_sides` drops its reach check (and its `Rules`), and `drone_in_reach` becomes
  `drone_aided` (any drone).

## [0.1.1-1] - 2026-12-19

- **The runway pop-up's pad button** (#403; owner, 2026-12-19, "The SOS banner has a texture
  error"). With the pad used last, the RUNWAY CLOSED pop-up's `HOLD <button>: SOS` drew the pad
  button's token, a byte from 0x80, through SDL's debug font, which showed it as a checkered box.
  `draw_text_block` and `draw_text_centred` now draw through `game::ui::text`, as the menus do, so
  the token is drawn as the button's picture, and they measure lines with `ui::width_of`.
  Keyboard text draws as before: the pop-up's shot is byte-identical.

## [0.1.1] - 2026-12-19

- **Stick layout: Classic or Twin stick** (#399): a Controller page row, just below the pad
  choice. Classic (the default) is as before: the left stick turns and dives and climbs, the
  right stick's forward/back throttles. Twin stick: the left stick turns and its forward/back is
  the throttle (forward opens it); the right stick's forward/back dives and climbs, its
  left/right unused, so a full turn and a full dive go together. The pitch stick keeps all its
  rules wherever it is (the nose follows it, centred is let go, Invert, Dead zone and Stick
  response); the throttle stays straight. Saved as `pad_layout`; Reset buttons leaves it. The
  page's stick captions follow the layout, and the lit row shows its hint. `--stick-layout
  classic|twin` sets it for a shot. The Controller page's key line moves down to clear its 21
  rows, and a row's value that would run into its label drops the spaces inside its arrows
  (`<TWIN STICK>`; Stick response's `<STRAIGHT>` overlapped its label before).
- **Height chevrons, part of the Targeting Aid** (#394): a pair of chevrons, `>  plane  <`, on
  every plane within your guns' reach (and Training's drones) slides up and down its sides to mark
  where you are against it: low when it's above you, high when below, at the middle when level,
  stopping at the ends at 100 u apart (`look.height_aid_full_u`, tuning format 53). Inside your
  Aiming Tolerance's margin (Loose 10, Tight 3, Auto 40 u) they become flat bars: gold on a
  target, white chevrons otherwise; friendlies' stay in their own colour (teammates') or the
  escort arrows' green, never gold. They show and hide with the Targeting Aid; no new setting.
  `design/flight.md` and `game.md` drop "shadows only, no height markers". `core/height_aid.*`;
  `lead_on` (the gauge's lead on a plane as it flies) shared from `core/targeting`.
- **Design: bots and the game rules** (#361): `design/bots_and_rules.md`, the spec for AI
  teammates in multiplayer (the host fills an empty lobby seat with a bot, which copies a player's
  plane, flies by its behaviour and skill, and gives its seat to a player who joins) and a GAME
  RULES page in the lobby (enemies, wave scaling, friendly fire and its penalty, aim tolerances,
  collisions, the life rule, the runway, the SOS, points, banks and the multiplier), which
  singleplayer runs get too. Easier choices show red (Red-Settings, removed by #389), and the paint looks are
  earned only without them. Defaults are today's game, apart from a few differences the doc
  lists. No code yet.
- **Bots and the game rules, the screens' mock-ups** (#361, step 1): `--shot` with `--menu
  mp-rules`, `mp-rules-mid`, `mp-rules-end`, `mp-rules-guest`, `mp-lobby-bots`, `mp-lobby-ruled`,
  `mp-bot-fill`, `mp-bot-panel`, `mp-bot-edit`, `scoreboard-bots`, `players-bots` and `rules`
  (a save slot's page over the campaign plane screen; `--nation de` for a German pilot's), and
  `--runway once` (RUNWAY CLOSED - CLEAR THE WAVE), drawn from samples for the owner's approval.
  The rules' data (`core/game_rules.*`: rows, defaults, greying, Red-Settings (removed by #389), hints, the lobby's
  summary) and the bots' (`core/bots.*`: behaviours, skills, the owner's 46 callsigns) are in the
  core for step 2. `--tips off` turns Navigation Tips off for a shot. In the game, only the co-op
  scoreboard and PLAYERS change (owner, from the mock-ups): no shade over the battle behind them,
  as the end screen, and PLAYERS 232 px wide (was 300) and tight at the bottom (a line taller
  only while it asks KICK X? PRESS AGAIN).
- **The game rules in the battle** (#361, step 2A): `Match::rules` (a `GameRules`) replaces
  the lobby's three flags and `Rules::enemy_height_rule`/`player_collisions`, and the simulation
  runs every row: enemy nations (per fighter and per flak gun in a network game), fighting style,
  wave scaling, friendly fire, penalty (1:1, +1:-1), enemy and player aiming tolerance,
  collisions (Off, Enemies Only, On), the life rule, runway time and usage with multiplayer's
  Return Window, the SOS rule, voting and SOS Window, points (Individual, Split, Shared) and the
  multiplier (Timed, Per Wave, Persistent). Singleplayer still takes its two rules from
  `settings.txt` and the host from the lobby's settings until the pages go live (B, C). The
  singleplayer trace (`test_trace.cpp`, skipped) is the same hash as on main. Multiplayer's
  defaults change by the spec's Scope list: a landing keeps your multiplier, the windows run
  their full time (the runway no longer shuts at a take-off), the SOS ends with its window, and
  kills while no player is in the air pay x1 and build nothing. A window closes early once its
  landers are off again and nobody flying is left who hasn't landed in it, its cooldown then from
  the last take-off (otherwise from the window's end); under Once, a clear during the window
  leaves the runway open (the owner's answers to the review, written into the spec with four
  more for later steps). On today's non-default settings:
  the lobby's Teamkill penalty On is now 1:1 (docks what the victim lost, not a fighter's worth),
  Enemy Aim's Auto-aim acts as Loose (Forgiving), and Mid-air collisions Off (Enemies Only) stops
  the SOS escort colliding with or dodging enemies too, as the spec has it. A raid's escorts fly
  its bombers' nation. Tuning keys `mp.base_s`, `mp.respawn_s`, `mp.sos_confirm_s`,
  `base.closed_s` and `score.chain_window_s` are gone (tuning format 49); Training keeps its
  2-minute runway. `GameStart` carries the rules (checked against each row's choices,
  `rules_valid`), FlakNews each gun's nation, and the snapshot the runway's new state and each
  seat's SOS (network protocol 7); a player's game keeps the rules through its snapshots. The
  runway dial's numbers are `runway_dial` (core/base).
- **Singleplayer's GAME RULES page, live** (#361, step 2B): the campaign plane screen's buttons
  are FLY, RULES, RESET PROGRESS, QUIT (`kHangarSlotRules`, `HangarAction::SlotRules`). RULES
  opens the save slot's page over it, with keys (Left/Right tick a nation too), the mouse (a click
  steps a rule, back on and around its "<"), the wheel (it scrolls the list) and the pad
  (`core/rules_page.*`: `rules_open`, `rules_input`, `rules_step`, `rules_hit`, `rules_click`,
  `rules_wheel`; `slot_rules_from` and `run_rules` decide a slot's and a run's rules). Each change is saved at once: a slot keeps its rules
  as `rules.*` lines (`SlotStamp::rules`, `rules_to_text`/`rule_from_text`, which C's
  multiplayer.txt will share). A slot from before them takes Enemy Aim and Collisions from
  settings.txt once; new slots start on the defaults. A run flies the slot's rules (Training
  only their Enemy Aim and Collisions) and fights one of its ticked nations (`pick_run_enemy`:
  both ticked is today's draw); the per-frame settings mapping from A is gone. (Until #389) red rules earn no
  looks or bests (`note_unlocks`). Options > Gameplay loses Enemy Aim and Collisions (settings.txt
  keeps the keys), and the aim rules are named loose/tight/auto (forgiving and strict still read).
- **Multiplayer's GAME RULES, live** (#361, step 2C): `LobbySettings::rules` replaces its enemy,
  friendly fire, penalty, enemy aim and collisions; Host setup keeps Mode, Players, Password, IP
  list, Ping limit and Port (`kHostRows` 8, its hints by row name, and its mouse no longer steps
  back on a click left of "<"). The live lobby is #361's (`lobby_361`): the GAME RULES button
  (`mp_lobby_rules`; keys: Up from KICK, BAN, SAVE or LEAVE, owner) opens `MpPage::Rules` over
  it, the host's to change (the lobby's own rules; `MpAction::RulesChanged`: `lobby_rules` clears
  every Ready and the countdown, never in a battle, and only the rules go to `multiplayer.txt`)
  and a player's to read; a player whose Ready a change cancelled is told RULES CHANGED - READY
  CANCELED until they're Ready again (`mp_lobby_seen`, owner). Its words are the owner's.
  Host setup's row enum `MpHostRow` moved to core/mp_screens.hpp, beside its hints. The lobby message carries the rules (protocol 8); `multiplayer.txt` keeps
  them as `host.rules.*` and reads the old game rows by the spec's mapping. Under Permadeath and
  Once per Player the host remembers who's out (shot down, or left in the air) and whose SOS is
  spent, by key or by name from the same IP (`net::PilotMemory`, never a seat's leftover plane;
  `join_seat`'s `out_for_good` and `sos_used`). A raid is one ticked nation at random. The strip while down is
  OUT: 7 / OUT: STAND-BY / DEAD by the Life Rule; the aim key under a forced Player Aiming
  Tolerance says AIMING TOLERANCE: X (GAME RULE); a pilot whose own SOS is spent can still hold
  to confirm a teammate's; red rules earn no looks on multiplayer saves either
  (`seat_save_tick`'s `looks`; both removed by #389). Under Once, RUNWAY OPEN joins WAVE N CLEARED on the banner and the
  jet panel reads CLOSED (owner); a bomber adds RUNWAY +30 S only while a cooldown runs.
- **Design: co-op saves** (#361, `design/coop_saves.md`, owner 2026-12-15): Co-op Escalation's
  games become saves the host keeps, their rules fixed after the first battle, each player's
  planes, fits, paint and points in a data file inside each save, Banks Shared a vault on the save
  that is never split. It replaces step 2D. No code.
- **A slot's GAME RULES fixed after its first campaign run** (#361, owner 2026-12-15): the slot
  keeps `rules.locked`, set as a campaign run starts (Training never sets it); a slot from before
  the rules is locked at once (`slot_rules_locked`), and so is one whose rules pre.18 or pre.19
  wrote (no lock line); a lock line not understood fails closed. Until then the page shows a yellow
  ! RULES CANNOT BE CHANGED LATER ! (`RulesContext::fixed_later`) in place of its old THIS SAVE
  SLOT'S RULES line; once locked it's read-only, as a player reads the host's, BACK back to the
  plane screen.
- **Co-op saves** (#361, `design/coop_saves.md`, step F1): Host game opens CO-OP SAVES
  (`MpPage::CoopSaves`, the slot list's own model and drawing in its co-op words, one-line
  rows; `MpAction::CoopSaves`/`CoopSave`), then Host setup. Each save is
  `mp_saves/coop/<name>/save.txt` (`core/coop_saves.*`: the rules and their lock, the vault, the
  best wave) and `pilots/`, the players' files the host reads and writes in place of the old ones
  loose in `mp_saves/` (`GameDir::*_coop`, folder copy and delete; ADD PILOT lists every save's
  pilots). A save's first battle fixes its rules (`lock_coop`; the lobby page read-only for the
  host too, the yellow warning before, then BACK's "Rules are locked."), each wave cleared can
  raise its best wave, and a rule change is kept in it;
  `multiplayer.txt` no longer keeps the rules. The lobby message and the LAN reply carry the save's
  name (protocol 9; an older host's reply still reads), shown in the lobby's subtitle and the
  Join list. `--host` plays `--coop NAME` ("Co-op 1" by default). New saves are named "Co-op N"
  (`next_slot_name`'s base, `SlotList::new_base`); an older version's save is backed up whole to
  `mp_saves/backups/coop/<name>/` (outside the saves, so no name collides), a newer one's
  blocked, `--coop` included. Co-op saves from test builds pre.21 and pre.22 (`coop_saves/`,
  `coop_backups/`) are moved into `mp_saves/` once, at start (`move_old_coop_saves`). A save.txt
  with no lock line counts as locked; a folder with a name a save can't have isn't listed, and the
  name is sent cut to 24 characters.
- **The vault** (#361, `design/coop_saves.md`, step F2): under Banks Shared, landings bank into the
  co-op save's vault (`seat_save_tick`'s `vault`), never split. The copy a player is sent shows it
  on every nation's tab (`vault_view`); a Hangar purchase on one tab takes it down on them all
  (`even_vault`); the host replays the purchases on the vault's view and takes their total across
  the tabs from it (`hangar_change_from_vault`; more than it holds is refused whole), the buyer's
  file keeping its own points. A vault change is kept in save.txt and every copy sent again; the
  host's own Hangar takes its copy next frame. The Hangar and fitting screen show VAULT for POINTS
  (`Hangar::vault`, `Fitting::vault`; `--menu mp-hangar-vault`). The host reads Banks from its co-op
  save's rules (so its own first copy has the vault); a Hangar whose copy changed only in its
  figure keeps its place, a purchase waiting on its second press too; a plane the host refused
  closes its fitting screen. A refused change's answer says so (`SaveText::refused`, protocol 10),
  and the Hangar or fitting screen shows INSUFFICIENT FUNDS for 3 seconds (`Hangar::refused`,
  `Fitting::refused`; `--menu mp-hangar-refused`).
- **Bots, in the lobby and the battle** (#361, step 3A, `design/bots_and_rules.md`):
  - **The lobby:**
    - The host lights any seat in the pilot list, which now lists every seat in seat order.
      Enter or a click on a free one asks ADD A BOT? (`MpPage::BotFill`). YES opens the bot's panel
      (`MpPage::BotPanel`: BEHAVIOUR, SKILL, PLANE; ADD BOT, CANCEL), its callsign drawn from the
      owner's list (`draw_callsign`).
    - A bot's row reopens it (DONE, REMOVE). Its dialogs' places are `mp_fill_*` and `mp_bot_*`,
      shared by the mouse and the drawing.
    - `LobbySeat::bot`/`setup` (`lobby_add_bot`, `lobby_set_bot`, `lobby_remove_bot`,
      `lobby_bots`). A bot is always Ready, and the most players counts it. KICK, BAN and SAVE are
      greyed for one (`LobbyView::bots`), PLAYERS too.
    - The session puts no joiner in a bot's seat (`Host::set_bot_seats`). Until step 3C a game
      whose only free seats are bots' is full.
  - **Its plane:** a bot copies its player's plane and fits, plain, taking their changes at its
    next take-off (`bots_follow`). When that player leaves, in the lobby or a battle, it keeps the
    plane and a Wingman hunts (owner).
  - **In the battle,** a bot is a seat flown by a pilot kept in it (`Seat::brain`, never in
    `World::pilots`, so it's a teammate):
    - `fly_bots` (new `core/bot_ai.*`) fills its command before `step()` on the host. It is
      hands-off in the opening; low (every gun empty, fuel under 25%, hit points under 50%) and
      the runway open, home to land; otherwise as a Hunter, Wingman or Wingman-then-hunter.
    - Its flying and fighting are `ai.cpp`'s `bot_command` (Turn-Fight, owner; skill by
      `bot_skill`). A Hunter with no enemy up forms up on the nearest player (owner).
    - The rules leave it out: never paid, its kills paying the players by the Points rule
      (Individual: a wingman's to its player, `Seat::pays`, a hunter's split). It keeps nobody's
      multiplier going and doesn't keep the game going. Its teamkills move no points, and its
      crash resets nobody under Persistent. No SOS vote yet (3B). Its rounds use the Enemy
      Aiming Tolerance, and the escort's nations are the players'.
  - **On the network:** a bot's mark in the lobby message, the roster (no JOINED news for one)
    and the snapshot's seats (BOT on the scoreboard): protocol 11.
  - **The game's end:** once it's over, bots fly hands-off and the seats stay as they were
    (`seats_tick` stops), so the host's end screen is final while bots are still up.
  - **Tuning:** `bots.*` (the skills' waves, Ace's aim and reaction, "low", a wingman's station,
    the circle over the base), format 50.
  - **Shots:** `--seats N --bots` (`--bot`, `--bot-skill`), and `--host --lobby --bots`.
- **Bots and the SOS** (#361, step 3B, `design/bots_and_rules.md`):
  - **A bot calls one:** low with the runway shut, it calls an SOS (`fly_bots` presses it). It
    uses the team's SOS under Once per Game and Every Wave, or any time under Unlimited; never
    under Once per Player (owner). The players confirm its call as anyone's.
  - **Bots vote at once** (`seats_sos`): yes when the bot or the caller is low, else no. A no ends
    the call with `EventKind::SosRefused`, and the strip says OSPREY CALLS SOS - ROBIN SAYS NO.
    Bots count among the others flying.
  - **Calling again:** a bot's call that lapses or is turned down waits `bots.sos_retry_s` (60 s,
    owner) before its next (`Seat::sos_wait_s`).
  - **The escort:** for a bot's call, its planes are still the players' nations (the first
    player's, with none flying).
  - Protocol 12 (the new event), tuning format 51.
- **A joiner takes a bot's seat** (#361, step 3C, `design/bots_and_rules.md`, Seats):
  - **Which seat:** with no empty seat, a joiner takes a random bot's (`free_seat`), in the lobby
    or a battle. GAME FULL only when every seat is a player's.
  - **The bot benched:** `HostLink` keeps its callsign, setup and plane. In a battle its plane
    flies on off the seat (`displace_bot`) as a loose bot, a friendly pilot in `World::pilots`
    (`Pilot::bot`, `bot_seat`), with a Hunter's orders from `fly_bots`. The joiner waits in the
    Hangar as any late joiner.
  - **While it flies on:**
    - It's no wave plane (`enemies_alive`), and enemies don't take it for the escort
      (`pick_prey`).
    - With nobody to hunt or guard, it circles the base (`circle_over`, shared with a seat's
      bot).
    - Its plane flies stock (fit -1).
  - **When they take off,** it turns neutral (`bots_neutral`, `neutral_bot`):
    - home over the south edge;
    - no target for enemy fighters, flak or bomber gunners, and it provokes no attack plane;
    - nothing counted if it's shot down.

    The escort's dismissal leaves it alone, and its kills pay as a hunter's.
  - **When they leave,** the bot is back, its scoreboard row as it was:
    - in the lobby, at once;
    - in a battle, once their plane is down (`bot_back`).

    If they never took off (`HostLink::stepped` notes a take-off), it carries on as it was
    (owner): flying where it is, or at base or down. Otherwise it's down, back by the Life Rule.
    The game hears it through `HostLink::take_returned`: its plane (its copied player's as it is
    now, plain), its save state, and a callsign taken meanwhile.
  - **A joiner's seat:** a plane due to it for its last pilot (`due_fit`) isn't theirs.
  - **News:** a player's game words JOINED and LEFT with `roster_notice`, a bot's coming and
    going being no news.
- **The target button cycles by distance** (#396; owner, 2026-12-19). `update_lock` orders by
  distance across the ground: the first lock (nothing locked before) is the closest, as it
  already was for a lost one, and T's tap steps to the next further out, from the farthest back
  round to the closest (it stepped outwards from the nose). T held 1 s (`sighted`, was `closest`)
  takes the one nearest the nose (it took the closest). The Controls row is now "Next / sighted
  target" and the hold's fill SIGHTED TARGET. `design/dashboard.md`, `controller.md` and
  `flight.md` say so. No setting, save, tuning or protocol change.
- **Multiplayer: auto-targeting and the targeting gauge work for players who join** (#391, bug).
  A player's game aimed at the other planes where it shows them, `ClientSync::kBehindTicks`
  behind the newest snapshot, while its own plane flies ahead of the host by the commands the
  host hasn't flown yet. So it aimed where an enemy was 0.1–0.3 s ago: Hard chased a turning
  enemy and never lined up (in the network harness, 13° off on a LAN and 22° at ~150 ms, with no
  ticks on target), and the gauge's on-target light misled the same way.
  - **`ClientSync::aim_world`:** the world with each other plane still in the fight flown on from
    its newest snapshot to your plane's time (`ahead()`: the commands the host hasn't flown,
    from the snapshot's `ack`), turning as it turned between its last two snapshots, its speed,
    pitch and climb held (the climb fading near the ceiling, as `core/flight.cpp`), at most
    `kAimAheadTicks` (30, a network constant beside `kBehindTicks`). A plane the newest
    snapshot has out of the fight is as it has it, so the aim lets go of a kill at once. Your
    plane is as flown; nothing is drawn from it.
  - **The game** aims auto-targeting (`assist`) and the gauge (`aim_at`) in it for a player's
    game (`aim_in`); the host, bots, singleplayer and the lock's choice still use the world.
    Now 3.0°, 3.2°, 3.5° and 5.1° off at 0/0, 2/2, 4/5 and 9/9 ticks of delay, on target on
    326, 275, 256 and 140 of 330 ticks. `design/multiplayer.md` (Edge cases, Lag) says so. No
    tuning, save, setting or protocol change.
- **Red-Settings removed** (#389; owner, 2026-12-18): both halves.
  - **No red values:** `RuleLine::red`, `SummaryLine::red` and `rules_red` are gone, so the Rules
    page, the lobby's GAME RULES and its summary draw every choice alike.
  - **Looks under any rules:** the Ace/Experte and Tour Complete looks and the bests are earned
    under any game rules. Singleplayer's `run_red` is gone, and multiplayer's `seat_save_tick`
    loses its `looks` flag.
  - The design docs (`bots_and_rules.md`, `paint_unlocks.md`, `coop_saves.md`, `multiplayer.md`)
    say so, keeping the old red choices as history. No save, setting, tuning or protocol change.
- **The Hangar paint menu takes the fitting screen's keys, and a BACK button** (#383; owner,
  2026-12-17). `ShowcaseRow` (nation row, planes, BACK) and `showcase_side`:
  - **Keys:** Right opens a plane's looks, and Left goes back from them or leaves from the planes.
    Enter opens or equips. Esc leaves from anywhere; it used to go from the looks back to the
    planes.
  - **Nation:** Up from the first plane lights the nation row, whose Left/Right switch nation, and
    Q/E switch it from anywhere, the looks included (the pad's LT/RT too).
  - **BACK:** fixed in the bottom-left corner, reached with Down from the last plane, wrapping
    round to the nation row.
  - **Mouse:** `showcase_hit` returns a `ShowcaseHit`, so it can light BACK and the nation row; a
    click on the row's left or right half steps the nation.
- **All the game's text in capitals** (#381; owner, 2026-12-17): `ui::set_capitals`, turned on by
  the game at start-up, draws every run of menu text through `capitals()` (`core/text.hpp`: a to z
  only, so pad tokens and the length stay). The title's version line, the Hangar showcase and the
  dev text blocks draw through it too. Typed names show in capitals and are saved as typed. The
  launcher shares `ui_draw` and leaves it off, so its screens are unchanged.
- **The scoreboard's BANKED is the points to spend** (#380, `design/multiplayer.md`, The
  scoreboard; owner, 2026-12-17): each player's save's points for the nation they fly, in place of
  everything banked this game. The game's end table shows the same.
  - **Banks Shared:** every row's BANKED is blank, with `VAULT 3,200` under the table.
  - **A pilot who left in the air** (owner, 2026-12-18) keeps their row while their plane falls:
    - their name, where the row used to read `PILOT 3`;
    - `DIS.` in the PING column;
    - their BANKED as it was, even if a newcomer is waiting for that seat.

    How it works: the host's `table_keep` remembers each seat's name and figure, and `Banked`
    carries the names to the players' games (`table_left`). PLAYERS keeps the roster's names. New
    mock-up: `--menu scoreboard-left`.
  - **From the host:** it keeps the saves, so it sends the figures to everyone in a new `Banked`
    message, when they change and when a player joins. Protocol 13.
  - **Code:** `banked_points` (core/mp_files) works them out; `live_sample` takes them;
    `MpSample::vault` is the line. New mock-up: `--menu scoreboard-vault`.
- **Lobby: Left and Right between the seats and GAME RULES** (#378, `design/bots_and_rules.md`,
  GAME RULES): Right in the pilot list goes to GAME RULES, and Left goes back to the seat that was
  lit. Players light the seats too, only to look (Enter does nothing, the seats' actions stay the
  host's), and `mp_settle` keeps their lit seat. New key lines for the list.
- **Leaving the lobby asks first** (#377, `design/multiplayer.md`, The lobby): Esc, the pad's back
  button and LEAVE open LEAVE THE GAME? (the host's CLOSE THE GAME?, with what closing does) over
  the lobby, YES or NO with NO lit. Esc again is NO. A battle starting closes it unanswered. New
  `MpPage::LeaveAsk`, and the mock-ups `--menu mp-leave` and `mp-leave-host`.
- **Bots fly and fight like players** (#375, `design/bots_and_rules.md`, Flying and fighting like
  a player). These rules are for bots only: enemy pilots and the SOS escort fly as before, and the
  singleplayer fingerprint is unchanged.
  - **Maneuver:** they hold it when the turn needs it, let go to win speed back, and never hold it
    as the dive brakes.
  - **Targets:** they commit to one. Hunters take threats to a teammate first, then the best
    shot. Wingmen go for their player's attackers, switching to one from any other fight.
  - **Aim:** they aim with the targeting gauge's lead (`lead_of`), and fire on its `on_target`.
  - **Defending:** with an enemy on their tail, they break and fight it, but first they finish a
    shot they have lined up (`bots.shot_deg`). Without that, an Ace dropped its fight for every
    enemy passing behind it.
  - **Skill:** it now sets how they fly too, from a per-level ladder (`bots.<level>_*`).
  - **Collision look-ahead:** bots have their own, the same at every level (`bots.avoid_share`,
    0.6 s), in place of the wave's. The longer look-ahead made better bots swerve off their own
    targets, so Aces lost to Rookies.
  - Tuning format 52.
- **Bigger land, and a 16-mile map** (#342): the land is drawn at about real size next to your
  plane, which looked far too big for it: fields 100 to 400 m a side (they were 45 to 110 m),
  roads 8 u wide on a 2,048 u grid, the river 96 u wide with a bend every 1,024 u, and the front
  line's band of mud 800 u deep (it was 400). The battle area grows from 12.5 to 16 miles square,
  the front line still halfway up (about 2.6 minutes from your base, up from 2). The planes, your
  speed and the zoom are as before. Tuning format 46, so an older `tuning.txt` is kept aside and
  the new numbers written. The test layout `assets/maps/test.txt` was drawn for the old size and
  only fills its south-west corner now.
- **Fix: the ground no longer blurs all at once at 30,000 ft, and diving back below it no longer
  freezes** (#341): the near and far ground cross-fade over the 6,000 ft either side of 30,000 ft
  instead of switching, and the near ground is made ahead, a tile a frame, as you come down. The
  dive back used to make about 230 tiles in a single frame (three quarters of a second).
- **Armour by zone** (#315, `design/armour.md`):
  - Five zones (pilot, engine, wings, tail and fuselage), one fit each and all at once. Each armoured zone takes half the damage of rounds (fighters, gunners and flak streams) and of flak and bomb bursts, but not of collisions or fire.
  - Pilot armour covers gunners too.
  - A kit covering two or three zones fills them all, and comes off whole when any of them gets another fit.
  - A TANKS row (SEALED TANKS) on every plane halves leaks.
  - Armour's weight costs climb, top speed and stall speed, and taking factory armour off gives the weight back.
  - Prices: 500 a zone covered and 700 for sealed tanks.
  - The fits come from every ladder's "Armour by zone" section, through `tools/fit-data/gen.pl`.
  - The fitting screen's ARMOUR row opens the zone list. Left, BACK and Esc go up one level.
  - Saves move to progress format 4: an old armour step becomes its kit (and sealed tanks if it sealed them), owned and fitted.
  - Tuning format 47: `upgrade.armour_share` and `upgrade.weight_*`; `price.armour_zone` and `price.sealed_tanks` replace `price.armour`.
  - Screenshots: `--menu armour` and `--menu armour-fits`.
  - With multiplayer: a multiplayer save's Hangar check on the host takes the free fits too (a
    zone's NONE and the factory's armour), and the network protocol moves to 6, since every
    plane's fits carry the six new parts.
- **A run opens with a fly-in** (#233): a new run, Fly again, Restart and the training range start
  with the ground filling the screen and the title (ESCALATION, or TRAINING RANGE) at the centre;
  after a second your plane flies up from below the view to its place; from there it flies on, with
  no controls, while the dashboard slides up from the bottom, its damage diagram flickers alive and
  its needles come up slowly; then your controls go live and the world starts. Only your plane
  moves until then, and a take-off from base starts at once. Tuning format 48 (`intro.*`);
  `--intro S` for shots.
- **The co-op opening** (#233; owner, 2026-12-13; `design/multiplayer.md`, The co-op opening): a
  co-op game's start opens with the formation flying in, under `CO-OP ESCALATION`.
  - The camera waits where the leader (seat 0) will arrive. The formation really flies in,
    hands-off, timed for the furthest view (`intro.co_op_fly_in_s`, 6 s).
  - The camera then glides to your plane (`intro.co_op_glide_s`, 1 s), and your dashboard comes
    up as in singleplayer. Everyone's controls go live together, about 11 s in.
  - A network game never pauses, so the battle runs through it, each player's game flying them
    hands-off, and the first wave waits the opening's length.
  - A late joiner gets none. One out of the Hangar while it plays waits for its end. Both rules
    are core's, set once at the battle's start (`start_opening`, `Match::opening_until`), and
    `GameStart` says which players open (protocol 6).
  - The opening is a new `Glide` phase in `core/intro`, with `intro_co_op`, `opening_eye` and
    `intro_holds_world`. Screenshots: `--seats N --seat S --intro T`, or `--host`/`--join` with
    `--intro T`.
- **End screen** (#348): the run's stats and the menu are one window now, the stats above the
  menu with a thin line between them, instead of two panels. A run that unlocks a paint look no
  longer pushes the last stats under the menu: if the stats are taller than the room above the menu,
  the blank lines between blocks go one at a time, and only if that isn't enough each unlock notice
  goes on one line.
- **Design: multiplayer** (#336): `design/multiplayer.md`, the spec for Co-op Escalation, Versus
  free-for-all and Squadrons, up to 8 players, with the host's PC running the battle. It covers
  multiplayer saves, the lobby, chat and the order of the phases, for the owner to confirm.
- **Multiplayer 1, seats in the simulation** (#338): the world can now hold a seat per player
  (`core/seats.*`) for Co-op Escalation. Nothing in the game uses it yet, and singleplayer plays
  exactly as before: a scripted Escalation run gives the same trace on main and on this change.
  - **Landing:** the battle goes on while you're at base (30 s, or Take off sooner).
  - **Runway and SOS:** one runway and one SOS a wave for the team. Only a take-off from a
    landing closes the runway. The SOS is asked for and must be confirmed by every other player
    flying within 15 s, unless nobody else is flying.
  - **Respawns and the end:** a respawn 10 s after your crash, from your own formation spot. Late
    joiners come in when a wave is cleared. The game ends when every player is down at once.
  - **Waves:** +50% fighters for each player in the game after the first, coming from the flying
    players' middle, and never called early.
  - **Enemies:** they go for the SOS escort first, then the player with the most kills.
  - **The escort:** shared out over the players and their nations, the caller's first.
  - **Points:** every kill pays every player. The kill counts for whoever did it the most damage.
    The escort's kills pay into each SOS landing.
  - **Friendly fire and teamkills:** friendly fire (fire and collisions) and the teamkill penalty
    are match settings.
  - **Per player:** each player's aim height rule, and teammates on the radar.
  - **Tuning:** format 43 (`mp.*`, `net.*`).
- **Multiplayer 2, the screens' mock-ups** (#338): `--shot` with `--menu mp-name`, `mp-lobby`,
  `scoreboard` and the rest draws multiplayer's screens from samples, for the owner to approve
  before they're wired in.
  - **The screens:** your name, the Multiplayer menu, host setup, join (the LAN list and an
    address), the password and refusal dialogs, the lobby, the scoreboard, the respawn view (on the
    message strip), the base panel and its SOS landing, and the game's end.
  - **Colours:** each player has a colour of their own (`core/mp_screens.*`).
- **Multiplayer 3, the network base** (#338): no game uses it yet.
  - **Libraries:** ENet (UDP) and Monocypher (keys) built from pinned sources.
  - **Messages** (`core/net_msg.*`): the join handshake, inputs, refusals and the LAN list.
  - **Sessions** (`src/net`): a host and a player's link. A player proves their key by signing
    the host's nonce, and a password only crosses hashed with it. Refusals cover another
    version, a wrong password, a taken name, a full game and the host's own rules; a player
    who leaves is told apart from one gone silent past the time-out.
  - **Files** (`core/mp_files.*`): `multiplayer.txt` (name and secret seed) and the host's saves
    of players, a lost key's save found again by name and IP.
- **Multiplayer 4, the world in sync** (#338): headless, no game uses it yet.
  - **Messages** (`core/net_sync.*`): the battle's setup, snapshots (your own plane whole, the
    others as they're drawn, new rounds, bombs and flak flashes, each sent twice), a tick's events,
    and the flak guns. Eight players firing into a wave: about 1.9 KB a snapshot, 450 kbit/s to
    each player.
  - **Play** (`core/net_play.*`): the host flies each seat's commands in order, holding the last
    through a gap; a player's game flies its own plane ahead on its commands, bit for bit as the
    host will, eases in a correction, and shows the others 6 ticks behind, between snapshots.
  - **Simulation:** `fly_body()` is one plane's tick out of `step()` (singleplayer unchanged:
    the trace hashes match), and rounds and bombs carry the tick they were fired.
- **Multiplayer 5, the game follows your seat** (#338): singleplayer looks and plays as before (its
  shots are byte for byte the same).
  - **Your seat:** the camera, the dashboard, the radar, the targeting aid, the message strip and
    the effects follow the seat you fly, not the first plane.
  - **Teammates:** a name tag over each in their colour, and edge arrows in it (`arrow_sides`,
    `core/radar.*`). Multiplayer never pauses.
  - **`--seats N --seat S`** (with `--shot`): a game of seats on this PC, to see it.
- **Multiplayer 6, quick co-op over the network** (#338): `--host [PORT] --players N` and
  `--join ADDRESS[:PORT]` (with `--name` and `--password`), until the menus.
  - **Play:** players join a running game (at once before wave 1, else at a wave's clear), fly by the
    host's tuning, and leave or drop out (their plane goes down); the host closing tells them.
  - **Screens:** the scoreboard (Tab / Select held), the 30 s base panel (Up and Down choose a row,
    Enter, Space or A takes it; the Hangar row greyed until the menus), the respawn view on the
    strip (Left and Right switch the teammate), a late joiner's wait on the strip, watching a
    teammate the same way, a teammate's SOS to confirm, join and leave news, and the game's end.
  - **Joining nowhere:** an address with no game says NO GAME FOUND AT it (`LostReason::NoAnswer`),
    not that contact was lost.
  - **Network:** `net/game_link` joins the session and the world's sync; big snapshots go as
    unreliable pieces (ENet would otherwise send them reliably); a Roster of names and a take-off
    Request.
- **Multiplayer 7, the menus and the lobby** (#338, PR 6a): the title's Multiplayer lights up.
  - **Screens** (the approved mock-ups, live, `core/mp_front.*`): your pilot name the first time
    (changed with the menu's new Pilot name row), the Multiplayer menu, Host setup (the IP list and
    the ping limit greyed until the host's powers), Join (the LAN list asked every 2 s, other
    versions greyed; a typed address; the password when a game has one), the joining wait, and why
    a join failed. Keys, mouse and pad; greyed rows and buttons are never lit.
  - **The lobby** (`core/lobby.*`, a `Lobby` message): players by seat with their colour, plane,
    ping and Ready; the countdown (`mp.countdown_s`) once everyone is Ready, which anyone
    un-Readying or joining stops; the host's Start; Leave (the host's closes the game). A player
    joining a battle under way goes straight into it.
  - **After a battle:** everyone down ends it for all; each player goes back to the lobby on their
    own (owner, 2026-12-13), nobody Ready. Main menu leaves a network game for the Multiplayer
    menu; nothing quits the program now.
  - **`multiplayer.txt`:** your name and key (made the first time), Host setup as you last left it,
    the password too (in hex), and the last address typed (owner, 2026-12-13).
  - **Still factory planes:** everyone flies the host's first fighter, and nothing is banked, until
    the multiplayer saves and the Hangar (PR 6b). Kick, Ban, the IP list and the ping limit are
    PR 7.
  - **Command line:** `--host --lobby` opens the lobby first, `--ready` is Ready at once (hidden
    tests); `--join` shows the joining screen, then the lobby or the battle. The message protocol
    is 2.
- **Multiplayer 8, the secure connection** (#338; owner, 2026-12-13): against a host relaying
  another host's challenge to join it as you.
  - **The handshake** agrees keys (X25519 one-time keys on both sides) over a record of the join:
    the nonce, the password flag, the player's whole Hello (version, name, key, one-time key), and
    the host's key and one-time key. The host signs it with its multiplayer key; the player checks
    that, signs it, and sends the Proof sealed.
  - **Every packet after it is sealed** (XChaCha20-Poly1305, `net::Sealer`), with a counter that
    must grow on its channel: forged, damaged or replayed packets are dropped. About 24 bytes a
    packet.
  - **A relay** can only pass the packets on unread; one that puts its own one-time key in, or
    changes the name or version in the Hello, breaks the join. Nobody listening sees the
    password's hash any more. ENet's own connection control stays open (a forger can cut a link,
    never speak on it).
  - **Tests:** the handshake through a relay every way it could try (`test_secure`), and a raw
    ENet peer sending an unsealed Proof, open or damaged packets once in, and a changed Challenge
    (`test_net_sealed`; the tests now link ENet).
  - A Challenge that doesn't check out says THE HOST DIDN'T PROVE ITS KEY
    (`LostReason::Unproved`). The message protocol is 3.
- **Multiplayer 9, multiplayer saves and the Hangar** (#338, PR 6b; owner, 2026-12-13).
  - **Saves on the host:** `mp_saves/<key>.txt`, one a player (the host's own too), found by key,
    or for a lost key by the same name from the same IP (handed to the new key), else new. Each
    keeps its nation tab (`MpSave::nation`).
  - **The Hangar** (singleplayer's plane screen on your multiplayer save, `Hangar::multiplayer`:
    PAINT, DONE under it, no Quit, reset or secret plane): the lobby's HANGAR, the base panel's
    Hangar row (the 30 s run on; at 0 you take off with what you picked), and a late joiner's first
    stop.
    PAINT opens the showcase on the save's looks.
  - **Checked on the host** (`hangar_change`): the purchases made again in order at their prices
    with the host's own points (owner, 2026-12-13), only owned choices kept; else refused, the save
    untouched. Each change is sent as it's made (SaveChange, numbered); the host answers with its
    copy and the last change it took (SaveUpdate).
  - **Each seat flies its save's plane, fits and paint:** from the battle's start, and a Hangar's
    change for the seat's next take-off on every game (FitChange, `Rules::set_fit`); a seat in the
    air gets it once it's down.
  - **Banking:** each landing's payout into the save, the flown plane's nation. **Paint looks**
    are earned into it by singleplayer's goals, and said on the strip.
  - **A late joiner** goes to the Hangar first (`Seat::hangar`, held until `Request::HangarDone`),
    in the game meanwhile and counted in the waves; out of it, they take off at the wave's clear.
    They earn from their take-off (a Joining seat isn't paid), and their Tour counts the waves
    cleared since it (owner, 2026-12-13).
  - **The base Hangar shows its clock** (owner, 2026-12-13): its title, and its fitting screen's,
    reads AT BASE: BACK IN THE AIR IN 0:17 (`--menu mp-hangar-base` shows it from a sample). A key
    held as the take-off closes it isn't a flight key until let go.
  - **Your plane's changes** (a Hangar's, the battle's start) move the dashboard's nation, the
    escort's and the bomb sight with it; a wreck keeps its paint until its take-off.
  - **The host's sums:** a change's points are the host's replay, so a copy that a landing's
    points hadn't reached yet isn't refused; a Hangar shown a copy the host didn't keep takes the
    host's. A save with a line it can't read is kept (a copy beside it as `.bad`), never written
    over.
  - **The battle goes on** while a player (or the host) is in the Hangar: its ticks run behind it.
  - `--menu mp-hangar` shows the Hangar as a multiplayer save does. The message protocol is 4.
- **Multiplayer 10, the host's powers** (#338, PR 7; owner, 2026-12-13).
  - **Kick and ban:** in the lobby, Up from the buttons (or a click) lights a pilot, and KICK, BAN
    and SAVE act on them (never you), each KICK or BAN pressed twice. In a battle the host's pause
    menu has PLAYERS (each pilot's ping, KICK and BAN), and a network game's pause menu has no
    Restart. A kicked player can join again; a ban keeps them out by key or IP
    (`HostLink::remove`, `LostReason::Banned`, THE HOST BANNED YOU FROM THIS GAME).
  - **The IP list** (`core/ip_list`): blacklist or whitelist on Host setup (Left/Right), and Enter
    opens its screen: REMOVE, ADD IP (one exact IPv4), ADD PILOT (who has played here). Bans hold
    in both modes; the host's own PC is always let in. Kept in `multiplayer.txt` (`ban`/`allow`
    lines, `host.ip_list`, `host.ping_limit`).
  - **The ping limit:** OFF or 50-300 ms, judged once as a player joins, on the middle of 3 pings
    the host sends after their key checks out (a `PingCheck` stage in the join), less a frame
    (owner). Over it, or not back by the join's deadline: PING TOO HIGH. Two joiners measured at
    once for the last seat, or with one key, end with one seat.
  - **Names:** a name belongs to the save that has it (`name_refused`, key first): anyone else by
    that name is refused, THAT NAME IS TAKEN HERE.
  - **SAVE** in the lobby hands a save kept here to the lit pilot's key and name (a lost key's;
    `hand_save`), and the new save they came in with goes. Only for a pilot on a new save (owner),
    and re-checked when picked.
  - `--menu mp-give-save|mp-ip-list|mp-ip-add|mp-ip-pilots|players` show the new screens from
    samples. The message protocol is 5.
- **Host setup: arrows on every row that steps, and text boxes** (#356; owner, 2026-12-13): the
  stepped rows show `< >` lit or not, as Options does (MODE, one mode so far, none); PASSWORD and
  PORT are text boxes showing at most 5 characters (a longer password shows 5 stars), centred in a
  box a little wider, typed only (the port no longer steps with Left/Right).
- **Options in groups, Controls tabs, Navigation Tips** (#358; owner, 2026-12-13;
  `design/menus.md`, Options):
  - **Options:** Display..., Audio... (greyed and skipped until #210), Controls..., Gameplay...,
    Back.
  - **Gameplay settings:** the flying settings move from Options to a page of their own, under the
    owner's names: Auto-Leveling, Aiming Tolerance (was Your gun aim), Enemy Aim (was Enemy gun
    aim), Collisions (was Mid-air collisions), Targeting Aid, Target Assistance (was
    Auto-targeting), Cockpit Damage. Values, hints and `settings.txt` keys are unchanged.
  - **Renames apply everywhere:** the action names (`Aiming tolerance`, `Target assistance /
    aid`), the banners (`AIMING TOLERANCE:`, `TARGET ASSISTANCE:`) and the pad's `ASSIST` job.
  - **Navigation Tips** (new, On): Off hides the key-prompt lines along the bottom of every menu
    screen (`ui::tip`), keeping each row's own hint. Saved as `navigation_tips`; a missing key
    reads On.
  - **Controls:** a KEYBOARD | CONTROLLER tab row on its title line, replacing Options'
    Controller row. Tabs switch by a click, Left/Right on the tab row (Up from the first row or
    Down from the last), Q/E or LB/RB. Controls opens on the tab of the device used last (the
    prompts' `pad_last`), and Back from either returns to Options on Controls.
  - `--menu gameplay` shows the new page; `--menu controls` and `controller` show the two tabs.
- **Release types: STABLE, FIX and TEST** (#386): a third kind of game release beside stables
  (`vX.Y.Z`) and test builds (`vX.Y.Z-pre.N`): a **fix**, `vX.Y.Z-N`, for bugs and small UI or
  functionality changes to a released stable, made on its `release/X.Y.Z` branch and released
  straight away (CLAUDE.md, Releasing a fix).
  - **Versions** (`core/version`): `0.1.0-1` reads as v0.1.0's first fix, ordered after v0.1.0
    and before v0.1.1's test builds; `release_type` gives STABLE, FIX or TEST, and `same_stable`
    tells a stable and its fixes.
  - **The launcher** (1.0.5): every row is marked STABLE (green), FIX (blue) or TEST (amber), and
    three boxes under the list, `[x] STABLE  [ ] FIX  [ ] TEST`, pick which are listed (S, F, T,
    a click, or Down from the list and Enter; `launcher.txt`'s `show_stable` and `show_fix`).
    The update banner offers the newest ticked STABLE or FIX, never a test build, and installed
    test builds don't count against it, unless they're all that's installed: an older stable is
    never offered over them. The type is read from the tag, not GitHub's flag. The list is read
    a page of 100 at a time, up to 10 pages, so older stables no longer fall off it.
  - **Multiplayer:** a stable and its fixes join each other's games (`play_together`), and Join's
    saved servers show them as joinable (`server_other_version`); the network protocol must still
    match.
  - **Saves:** a stable and its fixes open each other's slots with a warning and a backup, never
    blocked ("My campaign was saved by v0.1.0-1, another build of v0.1.0."). The warning for a
    slot with no version no longer reads "saved by van unknown".
  - **The release workflow:** a `vX.Y.Z-N` tag is a full release (not a pre-release) whose notes
    are its own `[X.Y.Z-N]` sections, refused unless it comes after `vX.Y.Z`, is on
    `release/X.Y.Z` and `VERSION` says `X.Y.Z`; a tag the game couldn't read (`v0.1.0-01`) is
    refused.
  - `--page types` draws the launcher with the keys on the FIX box.
- **Join: saved servers** (#388, owner 2026-12-18): Join lists your saved servers in place of the
  LAN list (hidden for now; its broadcast is kept), with ADD, EDIT and REMOVE beside the list.
  - **A server** is a name (save-name letters, up to 24) and an address (an IP or a host name,
    `:port` from 1 to 65535 when not 47815: `address_ok`), in the order added, at most 50, kept in
    a file of their own, `servers.txt` (owner: older builds rewriting `multiplayer.txt` would drop
    them), as `server = <address> <name>` lines (`core/mp_files` `to_servers`/`from_servers`).
  - **ADD A SERVER / EDIT SERVER** (`MpPage::ServerEdit`): NAME and ADDRESS lines, OK greyed until
    both are usable; Enter goes on to the next line. EDIT changes the server where it is, and a
    changed address asks again from the start. **REMOVE** (`MpPage::ServerRemove`) asks
    REMOVE <NAME>? with NO lit.
  - **Each row** shows the name, the save or mode, players, and OPEN, PASSWORD, ASKING... or
    OFFLINE; another version's shows its version in red, greyed, and lights (for EDIT and REMOVE)
    but can't be joined. ASKING and OFFLINE servers can be joined. The lit one's whole name and
    address show under the list. Five rows show (four before); the keys and the mouse wheel
    (owner) scroll the rest. Join opens on the first one (owner).
  - **Keys:** Up/Down over the list, Down past it to the address line; Right to ADD, EDIT and
    REMOVE (`JoinFocus::Add|Edit|Remove`), Up/Down among them, Left back; Up from the address
    line with an empty list is ADD. The mouse: a click lights a server, a double click joins it;
    the side buttons light by pointing once the keys are among them, as the bottom row.
  - **The status:** the game asks each server every 2 s (`kServerAskS`; REFRESH: at once) with
    `LanSearch::ask(Address)`, now IPv4 only. A host name is looked up first by `net::lookup` on
    a detached thread filling a promise, one at a time for each name, so neither a frame nor
    quitting ever waits on DNS. Answers are matched by the IP and port they came from
    (`net::LanGame::port`, new; `mp_server_answer`). OFFLINE after 6 s of silence
    (`kServerOfflineS`), without a network too.
  - **JOIN to a host name** (saved or typed) waits for its lookup on the joining screen, so it
    never holds up a frame (CAN'T FIND <NAME> if it can't be found).
  - **The password box** says just ENTER PASSWORD (owner), for every join.
  - **The host's answer:** to anyone, the internet too (was LAN and VPN addresses only), but not
    to an IP its IP list keeps out (`status_answered`, `HostOptions::answers`). The question was
    already padded to the answer's size. No message or protocol change.
  - `--menu mp-server-add`, `mp-server-edit` and `mp-server-remove`; `mp-join` shows the list.

## [0.1.0] - 2026-12-12

### Fly and fight (v0.1)

The first stable release. Fly a fighter of the US, Germany or the UK over a 12.5-mile square of
farmland, north straight up.

- **Three lines of fighters, 1931-45:** twelve for each nation on three era pages, each researched
  and drawn from a real reference, with its real stats. You start in the first and buy the others
  with points.
- **Fits:** each part of a plane (engine, guns, fuel, armour, bombs and more) is a ladder of the
  fits it really had, bought with points and chosen in the Hangar.
- **Paint looks:** every fighter's plain look, plus an Ace (Experte) look and a Tour Complete look
  to earn.
- **Points** from kills and destroyed flak are banked each time you land (fly off the south edge),
  with bonuses for how damaged you got home and the waves you flew; then take off again.
- **Enemy fighters** in waves, growing up their own tree. The next waits until you've dealt with
  the last (or call it after 3 minutes). Attack planes make runs on your base; the bombers are out
  for now (#283).
- **Flak** along a front line halfway up the map, and at sites beyond it.
- **Flying:** throttle, climb and dive, stalls, fuel, each plane's real ceiling (up to 65,000 ft),
  damage part by part, and crash sites that burn.
- **Save slots**, each with Campaign (Escalation), Training (a practice range) and the Hangar.
  Multiplayer is still to come.
- **A cockpit dashboard**, and Options with key and pad rebinding.

**Keys:** Left/Right turn, Up dive, Down climb, Shift/Ctrl throttle, Space maneuver, Z guns,
A cannons, X bombs, C switch heavy weapon, F fire extinguisher (hold 1 s), N next wave (when
offered), T next target (hold: the closest), G aim, H auto-targeting, V radar range, P SOS (hold
1 s), + / - zoom, Esc menu. A pad (Xbox or PlayStation style) works in flight and in every menu.

**Installing and updating:** Wings of Freedom Launcher, from the repository's Latest release: its
setup on Windows, `install.sh` in its tar.gz on Linux and the Steam Deck (its own notes are in
`LAUNCHER_CHANGELOG.md`).

The lines below are in the order built; later ones replace earlier ones.

### Design
- `design/game.md`: the game overview, rules agreed so far, and open questions.
- `design/flight.md`: the v0.1 Fly and fight spec.
- `design/planes.md`: real planes, nations and eras; the v0.1 roster (P-26A, He 51B, B-10B, He 111B-2) with sources and the scale; `game.md` and `flight.md` reworked to match (30,000 ft ceiling with the ground zooming out, guns by calibre, twin engines, choosing your nation).
- `design/map_layout.md`: map layouts: settlements, water, roads and railways, military sites; designed files and generated layouts, an annotated map the owner approves, raised buildings; in three phases (#201).
- `design/sound.md`: sound and music, all synthesized by code: effects with position, Doppler and damage muffling, each plane its own engine, period-feel chiptune music by intensity, a sound board for listening; the wof-sound and wof-music agents (#209).
- `design/aircraft_roster.md`: a long tree of notable planes (sub-versions included) for the US, Germany and the UK, 1931 to 1945, 12 fighters a nation then about 6 bombers, open to buy by points, in pages by era in the hangar, the enemy climbing its own line against a random enemy nation; jets later (#242).
- `design/launcher.md` and `design/saves.md`: a launcher in the game's pixel style that lists stable releases (and test builds when asked), installs versions side by side in a shared game directory, shows their notes, offers updates on start and updates itself, with installers for Windows and Linux; unlimited named save slots stamped with the version that wrote them, a backup when an older save is updated, and newer saves blocked in older versions (#257).
- `design/crash_sites.md`: crash sites: a wreck where a plane hits the ground (a scrap pile, torn up or scratched up by crash angle) with a drag path, burnt patch and strewn bits, the bombs' pixel blast and shake, a 2-minute fire that blackens the wreck, a 5-minute black smoke column; collisions that break the nearest part and fall; the death screen waiting a moment (#236).
- `design/controller.md`: controller support for the whole game: PlayStation, Xbox-style, the 2015 Steam Controller and the Steam Deck; the owner's pad layout for flying (left stick flies, right stick throttle, RB guns and RT cannons as a new split, 1 s holds) and for menus (triggers switch nation, bumpers the era page); five new actions that reach the keyboard too; prompts in the pad's own colours for whatever you touched last; an Options > Controller page with your pad, invert, dead zone, response, rumble, bindings and a picture of the pad; a pad keyboard for naming; rumble; pause when the pad is unplugged; the launcher's pad support; in four phases (#307).
- `design/armour.md`: armour by zone: pilot, engine, wings, tail and fuselage armoured one fit each and all at once, each halving the rounds and bursts that hit it; sealed tanks a row of their own on every plane; armour weight costing climb, speed and stall; 500 a zone and 700 for sealed tanks; every fighter's armour research regrouped by zone in its ladder (200 fits), with a plane's own real kit weightless where its figures include it; old armour upgrades converted to their nearest kit (#315).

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
- The ammunition counter and the bomb box are one weapons box (#228, design/dashboard.md): a row for each weapon you carry, named in short text. The guns come first, with five 7 x 7 drums, a digit each (up to 99,999 rounds), then a divider and a row per heavy weapon, named by its weight in your plane's own units (`116LB`, `100LB`, `10KG`, `50KG`), with a selected lamp and a lamp for each round: big physical lamps for up to 4, small ones in one line up to 8, two lines up to 16. The guns' and the heavy weapons' cracks cover their own parts of the box. The art is drawn by `lamps.ps1`; the layered design file needs the same layers before it is reconverted.
- A bomb leaves a crater in place of the fading scorch discs: a dug pit with a raised rim lit from the upper left, scorch streaks and dirt flecks, a different one each time and bigger for a heavier bomb. It stays for the whole sortie (until you take off again or restart), at most 60 at once (`look.crater_max`, `tuning.txt` is format 28), the oldest fading away over two seconds past that. A plane crash still leaves the old scorch mark.
- Long lines of planes, groundwork (`design/aircraft_roster.md`, #245): each nation's fighters are now a list, ready for long lines. Any plane in your line is open to buy by points, without owning the one before; from the fourth plane the price grows 1.3 times a step (`price.step_growth`; `tuning.txt` is format 31). The plane screen gets a page tab row (1931-39, 1940-42, 1943-45) once a line spans more than one. The SOS escort flies two planes up your line. Escalation picks a German pilot's enemy at random from the Allies in the game. Training gains "their bomber" (and "their nation" once there's a choice), and "their plane" offers the enemy's planes by name; old numbered choices fall back to Mixed. The UK is wired in and appears once its planes are built. The planes on screen are the same as before.
- The UK arrives (`design/aircraft_roster.md`, phase 2, #250): fly the Hawker Fury I, Gloster Gauntlet II, Gloster Gladiator I, Hawker Hurricane I or Supermarine Spitfire I, each researched with sources, drawn at 1.3 ft per u from a reference and approved by the owner, with its own real upgrades. UK raids bring the Handley Page Heyford, then the Bristol Blenheim I; UK flak is the Vickers .303, the 2-pounder pom-pom and the 3-inch 20 cwt; UK bombs are a buff 250 lb GP. The UK's planes wear red, white and blue bands (silver biplanes; camouflage on the rest) so they read apart from the German ones. A German pilot now meets the US or the UK at random in Escalation, and training's "their nation" row lets them choose. British guns read ".303"; the eight-gun fighters fly four pairs and the hangar counts all eight. Bomber hits now go only to the gunners a bomber carries.
- The fighters of 1940-42 (`design/aircraft_roster.md`, phase 3, #246): twelve more planes, each researched with sources, drawn at 1.3 ft per u from an approved reference and painted in its period colours with its nation's ID marks (Germany's yellow, the US's white bands, the UK's rings). The US flies on to the P-40B, P-40E Warhawk, F4F-4 Wildcat and P-38F Lightning; Germany to the Bf 109E-3, Bf 110C, Bf 109F-4, Fw 190A-3 and Ju 87D; the UK to the Beaufighter I, Hurricane IIc and Spitfire Vb, on the hangar's new 1940-42 page. The twins are sized by their area and lose half their power with an engine out; a lost wing now takes its engine with it. The Bf 110C and Ju 87D have a REAR GUNNER upgrade that fires on its own (enemy ones fire back), the Ju 87D's dive brakes hold its dive on Maneuver with the nose 20 degrees down, and enemy Ju 87Ds make for your base at 10,000 ft until provoked, worth a bomber's points. Every gunner, the bombers' too, now leads its target properly, its rounds carrying its plane's motion, and fires only at the other side. Armour the P-40E, F4F-4 and P-38F came with shows as Factory and is theirs whoever flies them; the Hurricane IIc's guns upgrade is the IID's 40 mm cannon; the round counter has five digits; the enemy climbs its line every 3 waves. The Spitfire I's wing sits where it should.
- The end screen has a menu under the summary: Fly again, Hangar, Options, Main menu and Quit game, in place of the Enter, R and Esc keys. Esc, and switching away from the window, no longer open the pause menu on the death screen. The training hangar has a Rules button for the range's options, and Fly flies at once (#234).
- Enemy fighters and escorts evade collisions with you, each other and bombers: they look 1.5 s ahead and climb, dive or turn hard, whichever clears soonest without hitting the floor, the ceiling, a stall, the edge of the battle area or a third plane, and keep shooting while they do. You are evaded even with Mid-air collisions off. Wave-1 rookies see only half as far ahead and sharpen each wave, so the odd collision still happens early on. Your SOS escort keeps station 20 u above you (was 15), so it doesn't break away while forming up. `tuning.txt` is format 32 (#198).
- An app icon: the wing of a Supermarine Spitfire Mk Vb with its roundel in the middle, on the Windows `.exe`, its window and the taskbar. On Linux the window gets it too, and `./install-desktop.sh` puts the game among your applications with it. `tools/icon/make.ps1` draws every size (#249).
- The fitting screen: choosing a plane in the hangar opens it, as do the base's Shop and Training Options' Upgrades. The plane's parts are down the left, each part's fits on the right with their prices; buy a fit with two presses and fit it with another, and switch back to one you own at any time. While you pick a fit, the left side shows the plane's stats with it, each change on one line (CLIMB 2,260 > 2,550). The plane list shows the highlighted plane's stats. The parts list ends in Back. For now each part's fits are the plane's upgrade and its tiers; the researched ladders come next (#262).
- The fitting screen names what a plane left the factory with, part by part (its engine, guns, tanks, bombs and rounds), and each fit says what it improved on the one before and why it came in. Upgrade names read 1,150 HP, every engine in HP. The P-12E carries 2 x 122 lb bombs and the He 51B none from the factory, as the sources have them; the P-12E's belly tank and the P-36A's auxiliary tank count as real fits (#262).
- Four new gun calibres for the researched fits to come: the 23 mm Madsen, the 30 mm MK 108 and MK 101, the 37 mm BK 3,7 and the 57 mm Molins gun, each hitting by its shell (the 37 and 57 mm fire nothing but tracer). `tuning.txt` is format 35 (#265).
- The ceiling is 65,000 ft: each plane climbs to its own real service ceiling, its climb fading from 80% of it (`flight.climb_fade_from`), where every plane used to stop at 30,000 ft. The ground and planes look as before at every height. The altimeter is a three-pointer, a small third needle for tens of thousands, and its feet face reads 0-9 like the metric one. `tuning.txt` is format 36 (#259).
- Save slots: Campaign on the title opens a list of named saves, as many as you like, each `saves/<name>.txt` in the game directory (`%APPDATA%\Wings of Freedom\`, `~/.local/share/Wings of Freedom/`), shared by every version. Make, rename, copy and delete them; each row shows the version that saved it (older or NEWER), when it was last played and the points per nation. A slot from an older version warns, keeps a backup and is updated; one from a newer version is blocked. `settings.txt` moves to the game directory too (copied once from beside the game); `progress.txt` is no longer read. The title shows the full version, and release builds take it from their tag (#268).
- The game is installed, updated and played with Wings of Freedom Launcher, a program of its own released apart from the game (`launcher-vX.Y.Z`, the repository's Latest release; its changes are in `LAUNCHER_CHANGELOG.md`). Game releases carry only the game. The `update-game` scripts are gone: the launcher installs and updates the game (#269, #270, #274).
- Every fighter's real fits: each part of the 23 fighters is a ladder of the fits the plane really had, its own variants', prototypes' and field mods' (researched in `design/ladders/`), each setting its real power, speed, climb, ceiling, guns, endurance or bombs, in place of the flat +10% engine and +45% fuel steps. The 23, 30 and 37 mm guns arm the fits that carried them. Only measured costs apply: the Spitfire I's 40 gal wing tank and the Spitfire Vb's 90 gal slipper tank cost speed (and the slipper climb), the XP-36F's Madsens speed. Any fit can be bought at any time, priced by what it gives over the factory fit (each part's base price buys +10% engine, +25% fire, +45% endurance or 500 lb of bombs, never under a quarter of it, to the nearest 100); double ammunition and the second bottle still go on the step below. Each ladder runs from the least to the most beneficial fit, so its prices go up. The stats lead with POWER (1,150 HP, 2 x 1,085 HP on a twin) and show the CEILING; while picking a fit, a better figure is green and a worse one red. Training keeps what you fit on each plane. Saved progress is format 2: a save slot from before has its upgrades refunded as points when it is opened, every plane back to its factory fits, and the hangar says so once (a slot from an older version is backed up first, as every older slot is). `--upgrades` is now `--fits engine=2,guns=1`. `tuning.txt` is format 37 (#267).
- The fighters of 1943-45 (`design/aircraft_roster.md`, phase 4, #247): thirteen more planes, researched, drawn from approved references and painted in the looks the owner picked (every look pictured is kept in `design/paint_jobs.md`), so every line is twelve long. The US flies on to the P-47D Thunderbolt, F6F-3 Hellcat, P-51B Mustang, F4U-1D Corsair and P-51D; Germany to the Bf 109G-6, Fw 190A-8, Fw 190F-8 and Fw 190D-9; the UK to the Typhoon Ib, Spitfire IX, Mosquito FB.VI and Tempest V, the Typhoon and Spitfire IX on the 1940-42 page and the rest on the new 1943-45 page. Each has its real fits from its ladders; none has factory armour, its real kit being its first armour step to buy (with sealed tanks it halves leaks). Enemy Fw 190F-8s and Typhoons make base runs like the Ju 87D, each at its own height (6,000 and 8,000 ft; the Ju 87D 10,000), the Corsair's dive brakes hold 325 mph, and the German 13 mm guns read "13". Every plane's ceiling is the owner's. `tuning.txt` is format 38 (`ai.attack_height_u` goes).
- Crash sites (PR A of 3, `design/crash_sites.md`): a plane that hits the ground leaves a crash site in place of the smooth fireball and the 30 s scorch disc. The wreck is the plane in its own paint, and how much is left depends on how steeply it came down: over 50 degrees a scrap pile, 20 to 50 torn up (snapped in two, wings ripped off), under 20 scratched up (mostly whole, 1 to 3 parts and some panels torn off; a twin may lose a whole wing with its engine). The shallower crashes leave a drag-path furrow of scraped soil with raised dirt along both edges, and everything lies on a burnt patch with strewn bits (steep: none). The impact is the bombs' pixel blast and view shake, sized by the plane. Every plane leaves one, yours too; sites stay for the sortie, at most 30, the oldest fading away past that. Propellers have the real blade count. `--crash-sheet FILE.png` saves the look as a mock-up sheet and `--wrecks AGE` lays one site of each look ahead of you. Planes destroyed in the air keep the old fireball until collisions fall (PR C); fire, charring and smoke are PR B. `look.scorch_fade_s` is gone; new keys `look.wreck_max`, `look.wreck_steep_deg` and `look.wreck_shallow_deg`; `tuning.txt` is format 39.
- Crash sites B (#238): wrecks burn for 2 minutes, the fire starting at the engines (or at the stage a plane already burning in the air had reached) and dying down all around, while the wreck chars to a burnt shell; a black smoke column rises for 5 minutes, full height while the fire burns, then half. Bits and the parts torn off a shallow wreck keep their paint. Fire and smoke keep playing on the death screen; at the base and under other menus they hold still. New tuning keys `look.wreck_fire_s`, `look.wreck_dying_s`, `look.wreck_smoke_s`, `look.wreck_smoke_late_share` and `look.wreck_smoke_lower_s` (`tuning.txt` is format 40). New developer option `--wreck-plane ID`, which lays any plane's wrecks (bombers too) with `--wrecks AGE`.
- Crash sites C (#239): a plane broken in a mid-air collision no longer vanishes. It loses the part nearest the other plane and falls by that part's rule: a wing spins it down, the tail (or the body, breaking behind the wing) flips it, the cockpit kills the pilot; the engine alone keeps the glide rules (yours glides, an enemy with no engine left falls nose first, a twin with one engine left flies on). Then it crashes and leaves a wreck. A pair collides once while the two overlap. After every crash of yours the death screen waits 1.5 s (`look.death_wait_s`) while the battle goes on, so you see your plane burning; leaving the battle area or getting home doesn't wait. `tuning.txt` is format 41.
- Bombers are out of the game for now (#283): the fighters are squared first, and bombers come back with #248. No raids in Escalation: every wave that would bring one brings as many extra fighters as it would have had bombers (2, 3, then 5), under the six-in-the-air limit like any fighter. Training's bomber rows are hidden and a saved setting brings none. The attack planes still make base runs and count as bombers through. The bombers' code, models and data stay, behind one switch, and the developer tools still show them.
- The six original fighters are redone from researched references (#183-#188): the P-26A, P-12E, P-36A, He 51B, Ar 65E and Bf 109B, each traced at 1.3 ft per u from a real three-view, so their wings sit where the real ones did (further forward) and their tails stand taller. Their guns sit where they really were, in their gun fits too. The P-12E climbs at its sourced 1,920 ft/min and the He 51B stalls at its published 59 mph. All six wear plain period paint, the owner's pick from pictured looks (every look is kept in `design/paint_jobs.md`): the P-36A now in natural metal, the He 51B in RLM 02 and the Bf 109B in its RLM 70/71 splinter over 65.
- Which ammunition drum freezes is random each time the counter cracks: after a repair it picks afresh, where before the same drum froze every time.
- Every fighter now wears plain period paint (#289): no ID or theatre marks (the US white bands, the German yellow noses and rudders, the UK fuselage rings, invasion stripes, Sky and ETO bands), the owner's pick plane by plane; the Bf 110C and Ju 87D in their researched factory finishes. Every removed look is archived, to return as unlockable paint jobs (#290).
- Every fighter now carries its real national insignia, at real size and in its period's colours, enemies included (#294): RAF roundels and fin flashes by year (bright before 1938, toned down 1938-45), US stars from the pre-war red-centre star to the 1943 star and bar, with the Army's rudder stripes, and German Balkenkreuze by year. The pre-war German tails carry their red band and white disc with a Balkenkreuz in the disc; the game never draws a swastika. Each fighter's spinner is now its real colour, and the Gladiator gets its silver struts and natural-metal cowling.
- The hangar: Right on a plane you own opens its fitting screen, as Enter does (in training, on any plane); on a plane to buy, or the secret plane, it does nothing, so buying stays on Enter. Left on the fitting screen's parts (its Back row too) goes back to the plane list with the cursor on that plane; Esc, and Enter on Back, still put it on Fly. The base shop and Training Options' fitting screens are unchanged (#298).
- Thin parts of the planes stay drawn at every heading (#300). Before, the gun barrels standing out of the wings (the Hispanos, the P-47D's .50s), the biplanes' struts and other parts under a pixel across showed at one heading and vanished at the next. Now a part that's thin on the full-size plane keeps a 1 px line through its middle wherever it would drop out at full size, at every size; anything else is drawn as before, so distant planes keep their look. Coats of paint keep no line, so no underside colour leaks at a wing's edge; flying inverted, the F6F-3's blunt wingtips show their top colour; bombs are drawn exactly as before (owner, 2026-12-09). A plane's sprites take about 13% longer to bake.
- The damage diagram is cleaner (#301): each part is one outline, without the seams between the blocks its model is built from, and wing and tail lines stop at the filled body. A biplane's upper and lower wings stay two outlines; the engine, wheels, struts and gun barrels are drawn as before. Every plane now fits its box, 3 px inside it and clear of the PILOT light and label: the widest planes (P-47D, F4U-1D, Tempest, Typhoon) no longer touch the sides, and long tails no longer run under the label.
- Bombs are drawn a little bigger than their real size against the planes (#305): a 100 lb bomb is 4.5 px (`look.bomb_px`, was 8; real is 2.6 u, about 3.5 px), growing with the cube root of its weight, so the Ju 87D's 1,800 kg bomb is about two-fifths of the plane's length instead of two-thirds. No bomb is drawn shorter than `look.bomb_min_px` (3) at any size, and bombs now get the thin parts' 1 px lines from #300, so the slim German and British ones never vanish at any angle (owner, 2026-12-09). `tuning.txt` is format 42 (41 is the collision falls').
- Tracers start from the wing guns as the plane banks (#304): in a turn the low wing's tracers are drawn lower and the high wing's higher, from the guns the banked sprite shows, and keep the barrels' spacing their whole flight. Only the look changes: the guns' spacing doesn't, so rounds fly and hit exactly as before at any bank (owner, 2026-12-09).
- Singleplayer menu (#310): the title is Singleplayer, a greyed-out Multiplayer (Under Construction), Options and Quit. Singleplayer opens Save Selection, then the Singleplayer Menu inside that save: Campaign (its Campaign Menu: Escalation), Training, Hangar, Options and Quit. Main menu, on the pause menu and the end screen, comes back to it. Training offers only the save's own planes and the fits bought for them, and changes nothing in the save. The Hangar shows off the save's planes, from the side and from above at one scale, and is where their paint is chosen.
- Unlockable paint looks (#290, `design/paint_unlocks.md`): every fighter has its plain look plus an Ace look (Experte on German planes) and a Tour Complete look, as the owner picked them, each with its real insignia and spinner. The Ace look unlocks for 5 + rank kills in one sortie in that plane, the Tour Complete look for clearing wave 4 + rank in one Escalation run; the message strip says `ACE ACHIEVED - <LOOK> UNLOCKED` (or EXPERTE, or `TOUR COMPLETE - ...`), and the end screen lists the run's unlocks. Unlocked looks are equipped in the Hangar and kept in the save (`progress.txt` format 3); a look not yet earned isn't shown. Your plane and its wreck wear the look; enemies stay plain. `--look` paints your plane in shots and sheets.
- Release builds install their Linux packages from the same cache as CI, so a slow Ubuntu mirror can no longer run a release past its time limit (#287; twice on 2026-12-08). Only a cache miss still downloads them.
- Fixed: a bomb dropped from high up keeps falling down the view until it lands. It used to slow, stop and creep back up once it was 20,000 ft below you. Between your height and the ground, the drop down the view now shrinks as a real perspective does; the ground, sizes and sideways places are unchanged. Far south of your plane, very high up, the last part of a fall can still drift a few pixels (#324).
- The save slot list opens with nothing selected, and its buttons (Play, Rename, Copy, Delete) stay grey until you pick a slot; Back (and Esc) return to the title. The New button and the N, R, C and Delete keys are gone: the + NEW SLOT row makes a slot. With the mouse, a slot lights only when clicked, a button only under the pointer, the first move clears what the keys lit, and a double click on a slot plays it (#296).
- Fixed: falling bombs no longer jitter and dart about as you fly. They were drawn where each tick left them while the view glides smoothly between ticks, so they jumped up to a tick's flight (about 6 px at 400 mph) ahead; they and their shadows are now drawn between ticks, as the planes are. Once a run is over, the waiting world is drawn as its last tick left it, so the view, planes and bombs no longer rock in place behind the death screen (#324).
- Tracers and Training's practice drones are drawn between ticks too, as the planes and bombs are, so they move smoothly instead of a tick at a time; a drone stays on its circle, its hit count over it (owner, #324).
- Fly with a pad (`design/controller.md`, phase 1): left stick flies (the nose goes to the angle the stick is held at, full stick 40 degrees, and letting go levels it as letting go of the keys does), right stick works the throttle, RB guns and RT cannons, and the rest of the layout in the design; Start pauses, and unplugging your pad pauses too. Guns and cannons now fire separately (Z and A on the keyboard) on planes that have both. New keys: A cannons, G aim (in place of F3), H auto-targeting (held: the targeting aid), and holding T jumps to the closest target. The extinguisher and SOS now need a 1 s hold, shown filling on the message strip. Menus other than pause still need the keyboard or mouse (#311).
- Every menu by pad (`design/controller.md`, phase 2a): the left stick or D-pad moves, A chooses, B goes back, X clears a key binding, and on the plane screen LT/RT change nation and LB/RB the era page from anywhere. A direction held repeats after 0.4 s, every 0.1 s, on the pad and the keyboard's arrows (and W/A/S/D) alike. The mouse pointer hides while you use the keyboard or a pad. Hints still name keys until the pad's own buttons are drawn (#320).
- Release notes now open with a short change log of what's new since the previous build (`CHANGES.md`), followed by the full notes as before. The launcher shows the change log (#313).
- Pad prompts and the Controller page (`design/controller.md`, phase 2b): after you touch the pad, hints and the message strip show its buttons (Xbox-style or PlayStation) in place of key names. Options > Controller picks your pad, sets invert, dead zone (None 8%, Small 15% to start, Medium 25%, Large 35%) and stick response, and rebinds its buttons, with each button's job listed beside them. A on another pad offers to switch to it, and the secret code works on a pad with Select held. The dashboard is 2 px taller to fit the buttons (#322).
- Joystick Relative (#325): a pad-only auto-leveling, auto-level plus glide. It is offered on Options > Auto-leveling only while your pad is connected, and switched to each time your pad connects. A centred stick levels the nose, or flies the glide when you're slow or the engine has stopped. Unplugging the pad brings back your keyboard choice, the only one saved. The stick sets the nose's angle in every mode.
- Paint faults the Hangar's big side and top views showed (#329). The Fury I's Ace roundel was cut by its yellow decking: the decking took the polished nose's width at the joint and stood off the rear fuselage up to 0.14 u, and a mark was lifted by a coat's thickness at the coat's middle, not under the mark. Now each biplane's Ace decking and bars take their own side's section where the fuselage steps (the Fury's, Gauntlet's and Gladiator's), and marks are lifted over a coat as thick as it is under them. An insignia's plate is drawn by its two broad faces only (its edges drew lines seen edge-on: a fuselage roundel from above, a cross wholly on a fin as a tick either side of it), but for a fin mark's edges on the fin's outline, its paint over the fin's top and back. The Hangar's straight-on views also leave out a mark turned less than about 15 degrees to the eye (the roundel under the Fury's lower wing, seen through its dihedral). In flight the sprites change by a pixel or two a pose.
