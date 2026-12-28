# Fly and fight (v0.1)

The spec for the first playable build. You fly a real pre-war fighter of the US, Germany or the UK, from
its aircraft tree (`aircraft_tree.md`), with full altitude control, burning fuel. You fight the other side's
fighters, bombers and flak with guns and bombs, and take damage part by part. Written from the
owner's answers of 2026-11-26 (flight rounds 1-5, the first draft's open questions, and the
real-planes rounds).
The whole game is in `game.md`; the planes, their real stats and the scale are in `planes.md`.

**Real planes (2026-11-26):**
- Flight, gun and bomb numbers are now **per plane**: each plane's real stats, scaled as
  `planes.md` sets out.
- Where this doc gives single numbers (speeds, turn rate, climb, guns), they're the **P-26A's**
  game values.
- The sim works in units (u). The HUD shows real mph and feet.

Every number here is a **(start)** value. They all live in `tuning.txt`, which the game reloads
while it runs, and are changed by playtest, not settled here.

## What v0.1 is for

Show that flying, shooting, bombing and getting hurt feel right before anything is built on top.
A run is one flight. It ends when you are shot down, crash, or fly off the south edge, and then
a new run starts.

**In:** the player's fighter, light flight physics, fuel, guns, bombs, the full damage model,
mid-air collisions, enemy fighters, bombers and flak, escalating waves, the HUD, the controls
menu, the gunnery height option, the run summary.

**Out (later milestones):** objectives, base visits, runway, SOS and escort, points, kill chains,
shop, pilots, saving, other planes and eras, trucks and tanks, sound, gamepad, co-op.

## World and view

- **Units:** distances in world units (u), time in seconds.
- **View** (owner, 2026-11-27): at 480x270, **north is straight up** the screen and south (home)
  straight down, seen from 30° above. The farmland's field axes run diagonally across it, so the
  fields still look isometric. One unit of ground is about one art pixel.
- **Height:** 0 is the ground. It is drawn as the gap between a plane and its shadow, **0.4 px per
  u**, sized by depth (design/planes.md, Height).
  - The game's ceiling is **65,000 ft (1300 u)**, and **each plane's climb fades out at its own
    real service ceiling** (owner, 2026-12-05, #259; design/planes.md, Height). It was 30,000 ft
    for every plane (owner, 2026-11-26).
  - **Everything is sized by its depth** from your plane: full size at your height, down to a
    quarter for the ground from 30,000 ft, up to 1.5× above you. Planes change size in crisp
    eighth steps; the ground is drawn smooth (the one exception to pixel-perfect).
  - **The shadow gap** grows to **100 px** by about 17,000 ft, then holds (owner, 2026-11-27, so
    your plane can stay near the middle).
- **Map:** **36,864 u by 36,864 u**, 16 miles square: about 2.5 minutes at cruising speed from
  the middle to any side (owner, 2026-12-12, #342; it was 28,800 u, 12.5 miles and 2 minutes
  from 2026-11-27, when the land was smaller). A mile is 2,304 u (about 2.29 ft a unit, as the
  ground and the speeds go). The ground is flat in v0.1, with drawn detail only.
- **The ground** is a **farmland patchwork** (placeholder look until v0.3's art).
  - Rectangular fields of wheat, barley, ploughed earth, pasture and meadow, plus woods.
  - Hedgerows between fields, dirt roads on a grid, and a winding river every 6000 u, as
    landmarks.
  - **At about real size** (owner, 2026-12-12, #342; the plane models are 1.3 ft a unit against
    the ground's 2.29, so the planes looked far too big for the land, and the owner chose a
    bigger land over smaller planes, picking the size from preview pictures): fields **144 to
    576 u** (100 to 400 m) a side, roads **8 u** wide on a **2,048 u** grid, the river **96 u**
    wide with a bend every **1,024 u**. Hedges (2 u), crop rows (4 u) and the tree clumps in
    woods keep their size. The numbers are `ground.*` start values.
  - It's made from the seed, the same on every computer.
- **Edges:**
  - **Nothing on the ground marks them.** The farmland carries on past every edge, and only the
    HUD's warning and countdown show where the battle area ends.
  - East, west and north are soft. Within **200 u** of one, a warning shows.
  - Past one of them, a **10 s countdown** starts: "Return to the battle area". Flying back inside
    stops it, and it starts again from 10 s the next time you leave. At 0 the plane
    **self-destructs**, and the run ends as "left the battle area".
  - South is the way home. Leaving the south edge lands you at base (`base.md`), or turns you
    back while the runway is closed.
  - Enemy AI keeps its planes inside the map, except bombers, which leave by the south edge.
- **Camera** (owner, 2026-11-27): your plane **stays near the middle** of the view above the
  dashboard. As you climb it rides up, at most **30 px** above the middle, while the shadow gap
  widens. The view looks a little ahead along your heading (**10 u**, at most about 15 px).
- **Zoom** (owner, 2026-11-29): the play area is drawn at its own whole scale, by default one step
  below the view's, so a third more of the world shows each way (`menus.md`, Display). The
  dashboard, menus and text keep the view's scale.
- **Screens that 270 doesn't divide evenly:** the largest whole-number scale is used. The space
  left over shows more of the world, and the HUD stays pinned to the screen edges.
- **The window** opens at the largest whole multiple of 480x270 that fits the screen (1440x810 on
  a 1080p screen). **F11** toggles fullscreen, which is remembered.

**Maneuver** (owner, 2026-11-30; renamed from the tight turn and given quicker rolling,
2026-12-01): holding Space with a turn turns **50% faster** and banks to **60°**, and bleeds speed
off (about a quarter over a full circle at full throttle; turning slow you can stall). While it's
held the plane also **rolls twice as fast**, so hard left to hard right takes about half a second
(`flight.maneuver_roll`). A stalled wing can't. Without a turn Space only quickens the levelling
out; climbing and diving are unchanged. Only players and bots do it (`flight.tight_*`; bots since
#375, `bots_and_rules.md`). Enemy pilots and the SOS escort never do.

**Dive brakes** (owner, 2026-12-04, #246; the Ju 87D and any later plane that had them): with the
nose **20° or more down**, holding Space **locks the dive angle** and opens the brakes, which hold
the plane's **real brake-limited dive speed** instead of building to the dive limit. You can still
**bank and turn** to line up on a target; letting go of Space gives the nose back and closes the
brakes. With the nose less than 20° down Space is the usual Maneuver. There's no lamp: the held
nose and the steady speed show it.

**Your rear gunner** (owner, 2026-12-04, #246; the Bf 110C and Ju 87D): an upgrade, its own
REAR GUNNER row on planes that carried one, at its own price; without it the rear gun stays silent.
Bought, it fires on its own like a bomber's dorsal gunner (Bombers, below): its arc behind, short
bursts, wounds and knock-out, its share of hits from behind. It aims at a fixed middling skill,
whatever the enemy-aim setting or the wave, and its kills are yours, with their points.

- **Its arc is its plane's real one** (owner, C3; `PlaneType::gunner_arc_deg`, up and down):
  the **Ju 87D** fires within **45°** either side of the tail, from **15°** below level to **60°**
  above; the **Bf 110C** within **60°** either side (est., its twin fins block the rest), level or
  above. Within 5 u above or below counts as level (`gunner.level_u`), as for the bombers. The
  same arc serves an enemy's or an escort's Bf 110C and Ju 87D.
- **What it fires at:** the nearest **enemy** plane in its arc within **160 u**
  (`gunner.range_u`), in the bombers' bursts (`gunner.burst_s`, `gunner.pause_s`). Never your
  side: your escort's planes and other players' (co-op). It holds fire (saving no shots up)
  rather than hit another player in the way; your escort is no reason to, as your rounds pass
  through it.
- **Aim:** halfway between the enemy's first and best (`ai.aim_error_first_deg` and
  `aim_error_best_deg`, `ai.reaction_first_s` and `reaction_best_s`): off by up to **5°**, looking
  again every **0.325 s**. Worked out from those keys, with no key of its own. It leads its target
  as every gunner does (Bombers, below).
- **Kills:** its rounds are yours, so what it shoots down counts as your kill, with its points,
  in your chain, as if your own guns had fired.
- **Wounds:** it takes **8%** of hits from behind, out of the fuselage's share, as a bomber's
  dorsal gunner does, and **3 wounds** (5 damage each) knock it out; then it stops firing.
- Each player's plane keeps its own gunner, so co-op players each have theirs.

## Controls

Keyboard first. Every key can be rebound in the controls menu, to a mouse button too (#445,
`menus.md`, Controls), and bindings are saved. A pad flies the plane too (`controller.md`, its
layout there). With Combined fire on (#444, `controller.md`) either fire key fires every gun.

| Action | Default key |
|---|---|
| Turn left / right | Left / Right |
| Maneuver: turn tighter and roll faster (held) | Space |
| Dive / climb | Up / Down |
| Throttle up / down | Shift / Ctrl |
| Fire guns (the machine guns, on a plane with cannons too) | Z |
| Fire cannons, 20 mm and up (a plane with one kind of gun fires all of it from either) | A |
| Release the selected heavy weapon (bombs; rockets and missiles on later planes) | X |
| Switch heavy weapon | C |
| Fire extinguisher (`damage.md`) | F, held 1 s |
| SOS (`base.md`) | P, held 1 s |
| Zoom the play area in / out | + / - |
| Next wave (once it's offered; see Waves) | N |
| Next target, further out; held 0.5 s, the one nearest the nose (the targeting gauge, `dashboard.md`) | T |
| Radar range (the jet's radar, `jet_panel.md`) | V |
| Pause menu | Esc |

Arrows, Z, X and C since 2026-11-29 (owner): saved bindings of the old scheme were replaced once.
The offer of the next wave shows on the dashboard's message strip.

The front end turns keys into one **input command per tick** for the player's plane: turn, pitch,
throttle change, fire guns, release heavy weapon, switch heavy weapon, call the next wave. AI
planes produce the same commands (but never call a wave), so every plane flies by the same rules.

If your settings already give a new action's default key to something else, the new action starts
unbound.

## Flight (light physics)

The simulation runs at a fixed **60 ticks per second**.

- **Speed:** thrust from the throttle, minus drag, minus the pull of gravity along the climb.
  - Climbing costs speed and diving gains it. The strength of that pull is **g = 90 u/s²**, which
    also drops the bombs.
  - **Max level speed** is **150 u/s** at full throttle. **Dive limit** is **240 u/s**; the plane
    can't go faster than that.
  - **How it's worked out** (so all of these numbers hold together):
    - Drag is a parasitic part that grows with speed squared, plus an induced part that shrinks
      with it. For a propeller plane both are worked out from its top speed, its climb and the
      share of full power that level flight needs at its easiest speed: **a third**
      (`flight.level_power`; owner, 2026-12-01). So a third of the throttle holds level at
      about 46% of top speed, half the throttle about 73%.
    - The propeller's thrust is full up to **110 u/s**, then falls as 1/speed, scaled by the
      throttle. Its power is set so that full throttle levels off at 150.
- **Pitch:** Up/Down changes it at **60°/s** (bombers 30°/s), up to **±40°**. What happens when you let
  go is your **auto-leveling** setting (owner, 2026-11-27):
  - **On** (default): the nose eases back to level at the same rate, or, when slow, to the nose-down
    angle that keeps off the stall (below).
  - **Assisted:** only if you let go within **5°** of level (`flight.assist_zone_deg`) or of that
    angle; otherwise it stays, until you're slow, when it takes hold of a nose left higher. A held
    key passes straight through.
  - **Assist + Glide** (owner, 2026-12-01): as Assisted, and when you're slow or the engine stops it
    takes the nose from **any** angle, even a dive you left it in, and flies the gentle glide,
    holding on until the nose is home. A fast, powered dive is left alone, and the pitch keys always
    override.
  - **Off:** the nose stays where you leave it. A stall still drops it.
  - **Joystick Relative** (pad only, #325, owner, 2026-12-11): flies as On. It's offered only
    while your pad is connected and switched to each time it connects (`controller.md`, The
    sticks).
  Height changes at speed × sin(pitch)
  × **1/3** (`flight.height_share`; owner, 2026-11-27: climbing should take a while), climbing and
  diving alike. Speed trades with the climb angle as before.
  - **Best sustained climb:** each plane's real climb rate, scaled. For the P-26A that's **15 u/s**
    of climbing (2,360 ft/min real), a third of it height, so deck to 30,000 ft takes about
    2 minutes. Its thrust is worked out to hit both its top speed and this climb.
  - Holding S climbs at up to 40° and loses speed fast: from 110 u/s to a stall in about 2 s.
- **Turning:** **100°/s** at the best turn speed of **110 u/s**.
  - Below that speed the rate falls with speed (50°/s at 55); above it, with 1/speed (73°/s at
    150).
  - At best speed, a full circle takes about 3.6 s.
- **Bank:** the plane banks **30°** into a turn and levels its wings after. It's for looks only.
  Rolling shows a pose every **15°**, each for the same time (owner, 2026-11-30).
- **Turning** (owner, 2026-12-01): the turn keys roll the plane, at **120°/s** to **30°** of bank,
  and it turns as far as it's banked. So a turn starts and stops over about a quarter second, and
  reversing one passes through level (about half a second). With Maneuver (Space) it rolls on to
  **60°**, turning up to half as fast again. Auto-targeting leads the aim point to make up for the roll.
- **Throttle:** 0-100% in steps while Shift/Ctrl is held, at **50% per second**.
- **Stall speed** (owner, 2026-12-01: flying is built around it): each plane's scaled real stall
  speed (the P-26A's **45 u/s**, about 70 mph), wings level.
  - **Turns raise it**, by the real formula: times the square root of 1 / cos(bank). A normal turn
    adds about 7%, a Maneuver (Space) turn 41%.
  - **Hands off, you don't stall.** The nose stays level while speed bleeds off, then eases down
    just enough to hold about **12 mph** (8 u/s, `scale.stall_margin_u_s`) above the stall speed, so
    you sink gently, engine running or stopped. With power to spare you stay level
    (`flight.sink_hold_deg`, `sink_max_deg`).
  - **Warning:** from **10 mph** above it (`scale.stall_warn_mph`) the STALL light flashes and the
    view shakes by a pixel.
- **Stall:** below the stall speed, until 8 u/s above it again. You get there by holding climb, or by
  turning hard when slow. Height is the safety margin.
  - The nose drops on its own toward **-30°**, easing in over half a second to **60°/s**
    (`flight.stall_nose_rate_deg_s`, `stall_ease_s`). Holding climb only slows that.
  - Turn and pitch control work at **30%**.
  - **You fall** (owner, 2026-11-30): the climb rate drops at 70% of gravity's pull
    (`flight.stall_fall_share`) wherever the nose points, so you lose height as soon as it passes
    zero, nose up or not. It goes as far as a stalled plane with its nose 30° down. Holding climb
    can't stop it. Flying again, it eases back to the nose.
  - Every plane recovers with no power: low-speed drag never exceeds 80% of gravity's pull along
    the stalled nose, so it falls, picks up speed and flies again (fix, 2026-11-29). Let go after
    recovering and you don't stall again.
- **Ceiling:** each plane has its own, its real service ceiling, never above the game's
  **65,000 ft (1300 u)** (#259). From 80% of it (`flight.climb_fade_from`) a climb gains less and
  less height, so a climb never quite reaches it: a plane held nose-up there bleeds speed toward
  a stall (owner, 2026-12-05). A plane placed at its ceiling can't climb, and the nose is pushed
  back to level (design/planes.md, Height).
- **A run starts** in the air near the middle of the south edge, heading north at **160 u**
  (8,000 ft; owner, 2026-11-27) and **110 u/s**, with **80%** throttle.
- **A run's opening** (owner, 2026-12-11, reworked 2026-12-12, #233): a run doesn't start at once.
  It plays for a new Escalation run, Fly again, Restart run or Restart flight, and the training
  range; a take-off from base starts live (`base.md`).
  1. **The run starts and everything waits.** The view sits still over where you'll fly from. The
     ground runs right down to the bottom of the screen, with no dashboard yet, and a title shows
     at the dead centre: `ESCALATION`, or `TRAINING RANGE`. (A wave shows only when it begins, by
     its banner on the message strip.)
  2. **After 1 s** (`intro.delay_s`) your plane flies up the screen from below the view, with its
     shadow, level and heading north, at its real start speed (110 u/s), to where it holds. The
     fly-in takes as long as that distance does: about 2.8 s at Close zoom, 3.6 s at Medium and
     5.4 s at Far on a 1080p screen. The world is held: the plane isn't really travelling, it's
     only drawn sliding to its place.
  3. **From there your plane really flies,** level, at its start speed and with no controls; the
     camera follows it and the ground scrolls. **The dashboard slides up** from the bottom of the
     screen over 1 s (`intro.slide_s`), lit, its needles at zero and its damage diagram dark.
  4. **Then the needles swing up** from zero to their readings over 2 s (`intro.swing_s`,
     design/dashboard.md, Power-on), and **the damage diagram flickers alive** over the first 0.5 s
     of that (`intro.flicker_s`). The jet panel does the same. Your plane flies on.
  5. **Then your controls go live,** the world starts, and the title fades over 0.3 s
     (`intro.title_fade_s`).
  - **Only your plane flies before then.** The wave clock, the enemies, the flak and the training
    range's drones all wait, and so does the world's clock, so wave 1 still comes 10 s after your
    controls go live. No key or button does anything (zoom and the Training developer keys
    included); Esc and a pad's Start still pause, and the opening carries on after.
  - **No skipping.** Multiplayer has its own opening, a formation's, at the game's start only
    (`multiplayer.md`, The co-op opening).
  - **How long:** the wait, the fly-in, then 3 s more, so about 6.8 s at Close zoom, 7.6 s at Medium
    and 9.4 s at Far.
  - **Tuning:** `intro.delay_s`, `slide_s`, `flicker_s`, `swing_s`, `title_fade_s` and `dark_share`
    (how bright the diagram is while dark). `--intro S` takes a shot S seconds in (a plain `--shot`
    skips it).
- **The ground:** touching it is a crash, and the run ends.

### Fuel

- A full tank lasts **8 minutes** (480 s) at full throttle in the P-26A, others in proportion to
  their real endurance. Burn scales with throttle, down to **30%** at idle. A climb to 30,000 ft
  costs about a quarter of it.
- **Engine off** (fuel empty or engine destroyed): no thrust, so the plane **glides** (owner,
  2026-12-01: easy to glide).
  - Every plane glides **12 u forward per 1 u of height** (`flight.engine_off_glide`) at its best
    gliding speed, about 60% of top speed. Whether you get home depends on how high you were.
  - **Hands off** it behaves as any slow plane (Stall speed, above): level while speed bleeds off,
    then down gently just above the stall, **7 to 8 forward per 1 down** and no plane worse than 7
    (`flight.engine_off_slow_glide`; owner, 2026-12-01). Dive a little to glide farther. The pitch
    keys work as ever.

## Weapons

- **Guns** fire with **F**, at any time.
- **Heavy weapons** (bombs, rockets, missiles) are released with **X**. **C** cycles through
  the heavy weapons the plane carries.
- The first fighter carries only bombs, so C has nothing to cycle in v0.1.
- The HUD shows the selected heavy weapon and what's left of each weapon.

### Guns

- Fixed, firing forward along the nose, pitch included.
- **Each plane carries its real guns** (owner, 2026-11-26), with their real rate of fire and ammo.
  Damage depends on calibre (`planes.md`): rifle calibre 1, .50 cal 2.5, 20 mm 8.
- **The P-26A:** two **.30 cal** in the cowling (owner, 2026-11-27: the .50 is an upgrade), 1 u
  either side of the nose.
  - Each fires about 1,000 rounds/min with 500 rounds: about 30 s of fire.
  - With the .50 upgrade, one .30 becomes a .50 (about 600 rounds/min, 200 rounds, 2.5 damage a
    hit).
- **The He 51:** two 7.92 mm MG 17s, the same way. The other fighters' guns are in `planes.md`.
- Rifle-calibre rounds leave at **360 u/s** plus the plane's speed and last **0.8 s**. That's a
  game value, not the real muzzle velocity.
- *(PR 3-4 had 12 rounds/s doing 2 damage each. Real guns replace that, with damage by calibre in
  its place.)*
- **Every 3rd round is a tracer** (owner, 2026-11-26), drawn as a short streak. The others are
  invisible but hit all the same. A tracer is drawn partway between the simulation's ticks, as the
  planes and bombs are (`round_between`, owner 2026-12-11, #324), so it flies smoothly instead of
  jumping a tick at a time ahead of the gliding view.
- **Where a round starts:** `weapon.muzzle_u` ahead of the plane's centre along the nose, and each
  gun's own way out along the wing (`side_u`), flat at right angles to the heading, at the
  plane's height, whatever the bank. "The spacing doesn't change, it's just the perspective"
  (owner, 2026-12-09, #304): banking never changes where rounds fly or what they hit, the
  on-target lamp, or a low plane's rounds (never underground).
  - **The tracer is drawn from the gun the sprite shows** (#304): out along the banked wing,
    so in a turn the low wing's starts lower and the high wing's higher, each seen closer in.
    That offset is looks only (`Round::drawn_dx_u`, `drawn_dy_u` and `lift_u`, the height at the
    model's own height scale, as the sprite draws the gun).
  - The streak keeps that offset its whole flight, so the streaks stay as far apart as the
    barrels look (owner, 2026-12-09: "Keep the barrels' spacing"). Hits are still where the
    rounds are, so in a steep bank a hit's spark can show up to about 10 px off its streak.
    *(pre.93 slid the streak onto its round's line within a tenth of a second instead.)*
- **Hitting a plane:** a round's path crosses its **body**, a box from its nose to its tail
  reaching **4 u** either side, or its **wings** out to their tips (as its model has them), and the
  round is within the height rule's band there (owner, 2026-11-30). Hits are tested along the
  whole path each tick, so fast rounds can't skip through. Every plane, yours too. A lost wing
  can't be hit. What it strikes is under "Where hits land".
- **Strafing:** rounds that reach the ground hit ground targets within **6 u** of their edge.

### The height rule for gunnery (options menu)

Your guns and the enemy's have **separate settings** (owner, 2026-11-27), both Forgiving by default.
(#361: Forgiving and Strict are renamed **Loose** and **Tight** everywhere, and the enemy's rule
becomes a game rule with only those two: the enemy's Auto-aim goes; `bots_and_rules.md`.)

| Rule | A round hits a plane when | Default |
|---|---|---|
| Forgiving band | Within **±10 u** of its height | Yes |
| Strict | Within **±3 u** of its height | |
| Auto-aim in height | The target is within **±12°** of the nose and **±40 u** of height; rounds angle toward it | |

You judge other planes' heights from their **shadows**, and, with the Targeting Aid on, from its
**height chevrons** (#394, owner 2026-12-18; `dashboard.md`, The targeting gauge): a pair on
every plane in view, near or far (#418), marking where you are against it, flat red bars when you're
inside your height rule's margin. It was shadows only, with no height markers, until then.

Under auto-aim, a round's climb is set when it's fired, toward the nearest plane or drone in the
cone. Its hit is then tested with the forgiving band. Options > Gameplay > Aiming Tolerance is your
rule (the G key cycled it until #433; `--height-rule loose|tight|auto` sets it for one run;
forgiving and strict, the old names, still read, #361).

### Bombs

- **Each plane carries its real bombs** (`planes.md`): the P-26A **2 × 100 lb**, the P-12E
  **2 × 122 lb**; the He 51B none from the factory (its 6 × 10 kg were the C-1's; owner, 2026-12-06). The blast scales with the bomb's weight (a 100 lb bomb is the 20 u / 40 damage
  below).
- Each bomb falls from the plane's height and carries its speed, under g. From 120 u at 150 u/s,
  a bomb lands about 245 u ahead.
- **A bomb is drawn as a model**, not a rectangle (`bomb_effects.md`, owner 2026-12-02): one shape
  per nation (the US's fat olive AN-M style with a yellow nose band and box fins; Germany's slim
  dark-grey SC style with ringed fins), a little bigger than its real size against the planes,
  **4.5 px** long for a 100 lb bomb (real, 3.5) and scaling with the cube root of the weight
  (`look.bomb_px`), but never
  shorter than `look.bomb_min_px` (#305). Its nose follows its path as it's drawn, a shallower
  fall than the real one. Its shadow is the small dark mark it was.
- **Hold X to ripple** (owner, 2026-11-26). One bomb drops at once, then one every **0.3 s**
  until you let go or run out. Tapping faster than that doesn't drop two at once.
- **A burst is a pixel fireball and a smoke column** (`bomb_effects.md`, owner 2026-12-02): a flash,
  a fireball cooling through orange and red for about **1 s**, dirt flecks that fly up and fall
  back, a faint ring running out to the blast radius, and a column of smoke that thins over about
  **3 s** more, all in the game's dithered pixel style and bigger for a heavier bomb. When one goes
  off within four times its radius of your plane (80 u for a 100 lb bomb), the view **shakes a pixel or two for
  about a third of a second**, more for a closer or heavier one.
- **Each burst leaves a crater** (`bomb_effects.md`, owner 2026-12-02): a dug pit with a raised rim
  of fresh earth lit from the upper left, scorch streaks and a few dirt flecks round it, sized by
  the blast radius and different each time. It **stays for the whole sortie** (cleared when you
  take off again or restart), at most **60** at once (`look.crater_max`): past that the oldest
  fades away over 2 s. It lies on the ground, so it shrinks with it as you climb. A plane
  crashing leaves a crash site, not a crater (`crash_sites.md`, owner 2026-12-03).
- **Blast radius 20 u**, **40 damage** at the centre, falling to 0 at the edge. The blast reaches
  up as well as across: it hurts any plane within 20 u of the burst, yours included.
- **Bombing low is dangerous.** A bomb keeps the plane's speed, so a plane flying straight on is
  right above it when it lands. Drop from below 20 u and your own blast hits you: at 10 u, for
  20 damage. Those hits land as a flak burst's do.
- The marker (the bomb sight upgrade) is a white ring **lying flat on the ground** round where a
  bomb would land, so it shrinks with the ground as you climb (owner, 2026-11-29).
- **No impact marker in v0.1** (it's a v0.2 upgrade). You aim by your shadow. A developer switch
  (**F4**, in Training only) turns the marker on for testing. It works the fall
  out with the same steps as the simulation, so it's exact.

### Practice targets

Damage (PR 4) and enemies (PR 6) come after weapons, so there are practice targets to shoot at
(owner, 2026-11-26). They stay afterwards as a developer tool.
- **4 drones** circle at **40, 90, 140 and 200 u** at **70 u/s**, just north of the start. They
  use the fighter model, tinted orange-red. Like the planes, they're drawn partway between ticks,
  turned back round their orbits (`target_between`, owner 2026-12-11, #324), with their hit counts
  over them.
- **8 ground targets** (white and red bullseyes, 10 u across) sit along the way north.
- Hits don't hurt them. They glow, and their hit count shows for 2 s. The dashboard's message strip shows the total.
- Not in play: the F2 switch is gone (owner, 2026-11-29). `--targets` still adds them for screenshots, and
  Training's range has its own targets (`training.md`).

## Damage

### Parts and HP (player's fighter and enemy fighters)

| Part | HP | Damaged (gradual) | Destroyed |
|---|---|---|---|
| Engine | 40 (enemies **25**) | Top speed and acceleration fall, to **60%** at 1 HP | No thrust: your plane glides home; an enemy with no engine left falls (below) |
| Left wing, right wing | 40 each | Turn rate falls, to **60%** at 1 HP; the weaker wing sets it. The plane doesn't pull to one side | The wing breaks off and the plane crashes |
| Fuselage | 60 | Fuel leaks, growing to a full tank in **60 s** at 1 HP | All fuel is lost (glide home); then the **tail** takes the hits |
| Tail | 30 | Nothing until it's gone | The tail breaks off and the plane crashes |
| Pilot | 3 wounds | | The third wound kills the pilot and the plane crashes |

- **A pilot wound is 5 damage reaching the pilot** (owner, 2026-11-26, "parts matter").
  - With 2-damage rounds, from ahead an enemy's engine fails after about 21 rounds, or its
    pilot dies after about 38.
  - Enemy engines have **5/8** of yours (owner, 2026-11-30): 25 on a fighter, and about 38 and
    28 on the bombers. From behind, aiming at the middle, an enemy fighter's engine fails after
    about 62 rounds, and its tail after about 60.
- **The effects are gradual:** they grow smoothly as HP falls.
  - **Top speed and acceleration:** 60% + 40% × the engine's share of its HP.
  - **Turn rate:** 60% + 40% × the weaker wing's share.
  - **Leak:** (1 − the fuselage's share) of a full tank per 60 s.
- **Going down** (owner, 2026-11-26; each cause its own way, owner 2026-11-28; the arc, the slower
  spin and the drawn nose, owner 2026-12-01): the engine off, the controls doing nothing, and the
  path (course, speed, dive) flown apart from the attitude.
  - **The path is an arc.** The plane keeps the speed and direction it had, and gravity bends the
    path down by `(1 − lift) · g · cos(path) / speed`, never steeper than **-85°**. As ever, a
    third of the dive becomes height (`planes.md`, Height): about 3.5 s from 8,000 ft, 9 s from
    30,000 ft.

  | Cause | Lift left | The path | The spin | Who |
  |---|---|---|---|---|
  | Engines all shot out | 0.75 | -17° at 2 s, -39° at 5 s | wings level | enemies only |
  | The pilot killed | 0.55 | -15° at 1 s, -30° at 2 s | slowly rolling (**30°/s**) | every plane |
  | A wing shot off | none | -33° at 1 s, -66° at 3 s, drifting toward the lost wing | rolls toward it (**120°/s**); the path turns at up to **14°/s**, about 35° from 8,000 ft (owner, 2026-12-01: a drift, not a spiral) | every plane |
  | The tail cut away | none | as the wing, straight on | flips end over end (**90°/s**), its heading swings (**60°/s**) and it rolls (**75°/s**), **left or right 50/50**: no elevator or rudder, the ailerons still there. The flip is drawn every **15°** (other falls step pitch every 5°) | every plane |

  - **The spin winds up:** every rate rises evenly from nothing over **2 s**, and starts again
    when a worse fall takes over.
  - **The nose is drawn along the path as seen** (except the tail's tumble, drawn as it is). Only a
    third of a dive becomes height, and altitude is drawn squeezed next to the plane's own height,
    so tan(nose) = tan(path) × 1/3 × 0.4 / 1.22: about 4° at a 33° path, 13° at 66°, 51° at 85°.
    It swings there at **60°/s**. Aiming and fire still use the real path. The match is exact for
    planes you watch; above about 17,000 ft your own plane's drop shows only as the ground growing.
  - Worse damage takes over a fall: a wing or the tail over the engine or the pilot, the pilot over
    the engine; between a wing and the tail the first stays.
  - An enemy only out of fuel (its engine sound) glides, as you do.
  - An enemy counts as your kill, and the wave stops waiting for it, as it starts to fall.
  - It trails heavy black smoke and explodes on the ground. Your run ends then, as **SHOT DOWN** or
    **PILOT KILLED** (a killed pilot stays that, whatever comes off after).
  - Numbers in `tuning.txt`: `damage.fall_*`.
- **How damage shows on the plane** (owner, 2026-11-26):
  - an engine smokes from a third gone, thicker as it worsens, and flames while on fire
    (`damage.md`);
  - a leaking fuselage trails fuel spray, thicker the worse it's holed;
  - a damaged wing shows bullet holes, then pieces torn out of it;
  - a lost wing or tail is missing from the sprite. Those sprites are baked the first time they're
    needed.

  The dashboard's wireframe shows each part's stage in colour (dashboard.md).
- **The display is stepped.** The HUD and the damage diagram show each part in one of four stages,
  plus destroyed:

  | Stage | Part HP | Pilot |
  |---|---|---|
  | OK | above 75% | no hits |
  | WARNING | 50-75% | 1 hit |
  | DANGER | 25-50% | |
  | CRITICAL | below 25% | 2 hits |

### Where hits land

Where a round strikes comes from the plane's own shape, seen from above (owner, 2026-11-30:
"shots at the fuselage hit the fuselage"). Its direction is back along its path, relative to the
nose.

**From a side** it hits where it crosses the body. No odds, except at the cockpit:

| Crosses | Hits |
|---|---|
| The nose engine | engine |
| The cockpit | pilot 60%, fuselage 40% |
| Between and behind them | fuselage |
| The rear, fin and tailplane | tail |

A twin's near engine is in the way where the nacelle is, while that wing stands.

**Along the body, from ahead or astern** (±45° of the nose or tail), passing within 4 u of the
middle:

| From | Engine | Pilot | Fuselage | Tail |
|---|---|---|---|---|
| Astern | 20% | 10% | 45% | 25% |
| Ahead | 60% | 20% | 20% | 0% |

On a twin the engine's share is fuselage, since its engines are out on the wings.

**Out on a wing** (more than 4 u out): that wing **80%**, engine **20%** (a twin's engine on that
side). A round over a twin's nacelle hits that engine.

**Flak and bomb bursts** land by their own odds: engine 15%, pilot 10%, wings 45% (either one),
fuselage 30%.

- **A destroyed fuselage:** hits that land on it go to the tail.
- **Tuning:** `hit.ahead.*`, `hit.behind.*`, `hit.wing.*`, `hit.side.cockpit_pilot`,
  `hit.burst.*`, `damage.enemy_engine_share` and `weapon.body_half_u` in tuning.txt.

### Collisions

- **The ground:** touching it is a crash, and it leaves a crash site (`crash_sites.md`). Landing
  on runways comes later.
- **Two planes:** they touch when their outlines overlap within **6 u** of height. Each outline
  is taken as a **7 u** circle, so their centres are within 14 u across.
  - The one with the **lower total HP** (engine + both wings + fuselage + tail) is broken there
    and then: it loses the part nearest the other plane and falls by that part's rule, then
    crashes (`crash_sites.md`, owner 2026-12-03; before, it blew up in the air and vanished).
    The pilot isn't counted, since pilot hits aren't HP.
  - The other takes damage equal to the broken plane's remaining total, spread evenly over its
    five parts.
  - If the totals are equal, both are broken.
  - A pair collides once while the two overlap (the broken one flies on, falling), and afresh only
    once they've been apart (#239).
  - Practice drones don't collide.
- **Collisions option** (owner, 2026-11-27, named Mid-air collisions until #358; Options >
  Gameplay, On by default): switched Off,
  nothing collides with your plane. Enemy planes can still collide with each other, and the ground
  is unchanged. (#361: it becomes a game rule, Off / Enemies Only / On, where today's Off is
  Enemies Only; `bots_and_rules.md`.)
- **Friendly fire** is always on. In v0.1 that only matters for bombers' gunners and the flak,
  whose shots can hit their own side.

## Enemies

Enemy planes use the same flight and damage model as the player, driven by AI input commands.

The enemy is the **other side** (`planes.md`; `aircraft_roster.md`, The enemy): fly the US and
you fight Germany's He 51s and He 111Bs over German flak; fly Germany and you fight US P-26As and
B-10Bs over US flak.

(#361, `bots_and_rules.md`: the game rules pick the enemy's nations and their fighters' style.)

**Built in three steps** (owner, 2026-11-27): fighters and waves, then bombers and their gunners,
then flak.

### Fighters

| | |
|---|---|
| Plane | From the enemy's aircraft tree, growing with the waves (`aircraft_tree.md`) |
| Style | Each fighter gets one of three, at random |
| Turn-fighter | Gets on your tail and stays there |
| Dive-and-climb | Climbs above you, dives through, climbs away |
| Head-on | Lines up for passes from the front |

- **Skill** (owner, 2026-12-22, #432; `skill.md`): ten levels. A plane type new to the waves starts
  with level 1 pilots, who miss a lot, turn wide and soon break off; they rise about 1.5 levels a
  wave, up to 10. It replaced one skill for everyone by wave, at its best from wave 7 (2026-11-27).
- **Unlimited ammunition and fuel** (owner).
- Every pilot leads its shots, fires whenever it has one, or thinks so (within **220 u**, its nose within
  **6°** of its own aim; `skill.md`), pulls up before **40 u** (2,000 ft) and turns back **250 u** inside the edges.
- **Evading collisions** (owner, 2026-12-02, #198; replaces "never ramming you" of 2026-11-27):
  - **Who:** fighters and escorts evade; bombers hold their course, so the others avoid them.
  - **What:** any plane they could collide with: other fighters, escorts and bombers. **You are
    always evaded,** even when nothing can collide with you (Mid-air collisions Off, or the
    practice range with Damage off), as before.
  - **When:** a pilot looks **1.5 s** ahead, and evades if its path would pass within **60 u**
    across (scaled by the two planes' size) and **15 u** in height (2.5 times the collision
    height). It expects a turning plane to keep turning, and a damaged engine to climb less.
  - **How:** it tries a hard turn left, a hard turn right, a climb and a dive (**30°**, full
    throttle). It drops any that would take it below the floor, above its ceiling, near a stall,
    out of the battle area, or into a third plane. Of the rest, it takes one that never comes within the zone if it can,
    else the one that clears soonest. If none is safe it takes the least bad. It keeps that
    choice until clear. It chooses again only if another plane becomes clearly the graver
    danger (sooner, or nearer at about the same time), if its way out doesn't clear a new
    danger, or if the same plane turns into it. It keeps shooting if its target is in its cone.
  - **Always:** evading beats turning back at the edges (which resumes after), and a fighter
    diving to blow out a fire, or your escort heading home, evades too.
  - **Rookies slip, veterans don't:** a level 1 pilot sees only **half** the look-ahead, a tenth
    more each level, and the full look-ahead from level 6 (by the wave until #432). So the odd collision still happens early
    on, and two enemies colliding is still a kill for you.
  - **Tuning:** `ai.avoid_s`, `ai.avoid_u`, `ai.avoid_first_frac`, `ai.avoid_best_frac`,
    `ai.avoid_step_frac` and `ai.escape_pitch_deg` in tuning.txt. `ai.avoid_u = 0` switches
    evading off.
- **Attacking before evading** (owner, 2026-11-27: no constant climbing in a dogfight):
  - **Dive-and-climb** climbs only on the way in, toward you, to **80 u** (4,000 ft) above where
    you were when it started, for **8 s** at most. **Head-on** gets **400 u** in front first, also
    for 8 s at most.
  - Within **350 u** there's no setting up: every style turns and fights, and doesn't climb or
    line up again until you're **1,050 u** apart.
  - After a pass it flies clear for **1.5 s**, level. A plane on its tail it turns against.
- **A kill** is an enemy that goes down after you have damaged it, or after a collision: rammed by
  you, or two enemies running into each other, which counts for both (owner, 2026-11-29).
- **Their rear gunners** (owner, C4, 2026-12-05): an enemy Bf 110C's or Ju 87D's rear gunner
  fires at you, or your escort, as a bomber's gunner does, in its plane's own arc (Your rear
  gunner, above), aiming as well as **its own pilot** (`skill.md`), and cold on the
  practice range when the enemy holds fire. Your escort's rear gunners fire only at the enemy.

### Bombers

**Out of the game for now** (owner, 2026-12-07, #283): the fighters are squared first, and bombers
return with #248. Their code, models and data stay behind one switch (`kBombersInGame`). Meanwhile
every wave that would bring a raid brings as many extra fighters as the raid would have had bombers
(2, 3, then 5), under `wave.max_alive` like any fighter, and there are no raid escorts. The attack
planes (Ju 87D, Fw 190F-8, Typhoon Ib) still count as bombers through. What follows is how bombers
fly when they're back.

Two a nation, with their real stats (`planes.md`). The early ones fly the first raids so the early
fighters can catch them (owner, 2026-11-27).

| | Waves 3 and 6 | Wave 9 on | Toughness (engine / wing / fuselage / tail) |
|---|---|---|---|
| US | Keystone B-6A (cruise 103 mph) | Martin B-10B (193 mph) | 45 / 75 / 120 / 45, then 60 / 100 / 160 / 60 |
| Germany | Dornier Do 23G (130 mph) | Heinkel He 111B-2 (229 mph) | the same |
| UK (#250) | Handley Page Heyford (115 mph) | Bristol Blenheim I (200 mph) | the same |

- **Every 3rd wave** brings a formation: **a pair** at wave 3, **a V of three** at wave 6, **five**
  from wave 9, spaced **80 u** across and **50 u** back (`wave.*`, start values).
- From wave 6 they have **escort fighters**: one for each pair (three bring 1, five bring 2), of the
  enemy types for that wave. Escorts **guard** their bombers: they break off to fight you within
  **600 u** of the formation and return once you're beyond **1,200 u** (start values). Neither
  bombers nor escorts count toward the 6 fighters in the air at most.
- They come in at the **north edge** within **3,000 u** of your base's line and fly **straight to
  your base**, **holding course** under fire, at their real cruising speed: the early ones at
  **8,000-12,000 ft** (their real ceiling, or for the Heyford its raiding band), the later ones at
  **8,000-15,000 ft**. Escorted
  formations slow to **90%** of their slowest escort's top speed.
- They're **announced as they enter**: how many, their height, their direction from you, and any
  escorts.
- **Two engines** (losing one halves the power). They're **bigger marks**: rounds and rams reach
  twice a fighter's distance.
- **Up to three gunners** (nose, dorsal, ventral: the Blenheim I has only the dorsal one), with the
  bomber's real guns and rate, fire at the nearest
  plane of the other side (you, or your escort) within **160 u** in their arcs, in **short bursts**
  (0.6 s on, 0.6 s off). They follow
  your enemy aim setting and sharpen with later waves. They hold fire rather than hit their own
  side, and save no shots up while they do (#451).
  - **They lead properly** (owner, 2026-12-05; every gunner, a fighter's rear gunner too, on both
    sides): their rounds carry their own plane's motion, as the pilot's rounds do, and they aim
    where the target will be when a round gets there, from its seen motion, climb or dive
    included, and the round's real time of flight to that point. With no aim error a steady
    target behind and above, below, crossing, climbing or diving is hit under the Strict height
    rule as well as Forgiving; their misses come from their aim error and from looking again only
    every so often.
  - **Nose:** forward, ±60° of the nose.
  - **Dorsal:** behind and level or above, ±120° of the tail.
  - **Ventral:** behind and level or below, ±60° of the tail.
- **Each gunner can be knocked out on its own.** It takes **3 wounds** (5 damage each), like a
  pilot, and then stops firing; the bomber flies on.
  - The nose gunner takes **10%** of hits from ahead, out of the engines' share.
  - The dorsal and ventral gunners each take **8%** of hits from behind, out of the fuselage's
    share. A knocked-out gunner's share goes back, and a bomber without one of them has no share
    for it (#250).
  - A fixed forward gun (the Blenheim I's) is kept in its data only: raiders never fire it.
- A bomber reaching the south edge shows **"Bomber reached your base"**, counted in the run
  summary. It costs nothing until v0.2. A falling bomber crossing the edge doesn't count.
- Shooting one down is worth **250 points** (`aircraft_tree.md`). Their off-screen arrows are drawn
  larger.

### Flak guns

The enemy nation's real guns (`planes.md`; owner, 2026-11-27).

- **Where:** a **front line halfway up** the map (about 2.6 minutes' flying from your base), **14
  groups of 3** spread across it with gaps to slip through, four of them **strongpoints**; and **6
  sites** of 3 guns farther north, where ground targets will go (`flak.*`, start values).
- **The front line shows:** an **800 u** band of mud, zigzag trenches and shell holes (it was 400 u
  on the smaller land, #342; the trenches and shell holes are already about real size, so only
  the band is deeper, its three trench lines a quarter of it apart).
- **They step up with the waves:**
  - waves 1-4: **machine guns**;
  - from wave 5, surviving machine guns are **swapped in place** for **light cannon**;
  - from wave 9, **heavy guns** at the sites and the strongpoints.
- **Reinforcements:** a gun added to a group or site every 2 waves, up to 8. Destroyed guns stay
  destroyed, as wrecks.
- **Aim:** like the enemy pilots, following your enemy aim setting and sharpening with the waves.
  - Machine guns and cannon fire aimed streams at their real rate, every round a tracer.
  - Heavy guns fire timed shells to where you're heading. Bursts scatter **4 u** plus **0.15 u**
    per u of your height, and damage like a bomb's blast.
- Guns fire only at players and hold fire rather than shoot through their own planes. Holding, they
  save no shots up: when the way clears they fire at once if they were ready, then at their real
  rate (#451). A burst can still catch an enemy that flies into it.
- **Warning:** only what you see: flashes, tracers and black bursts.
- **Destroying them:** strafe (rounds reaching the ground on the gun) or bomb. A machine gun has
  **20 HP**, a cannon **30**, a heavy **45**. Light guns are worth **50 points**, heavy ones
  **150**, in chains like kills.

### Waves

- The first wave sets out at **10 s**.
- **The next waits until everything is down** (owner, 2026-11-27): fighters, bombers and escorts,
  shot down or gone (a bomber that reaches your base is gone). Fighters still waiting for room
  count as up. Then a "wave cleared" notice and a **10 s** break (`wave.break_s`).
- **Calling the next wave:** if a wave is still up **3 minutes** after it set out
  (`wave.call_after_s`), a popup offers the next: press **N**. Nothing is forced. The old planes
  stay, and the following wave needs them all down too (or another 3 minutes).
- Fighters appear **6,000 u** from you (`wave.out_u`, about a minute of their flying), from the
  **north, east or west**, never the south: those arriving together from one side with room on
  the map, abreast of you or north of you. Flying to meet them, the fight starts in about half a
  minute.
- Bomber raids still come in at the north edge, so an un-met raid takes several minutes to reach
  your base.
- **Wave n** brings **1 + n/2 fighters** (rounded down). Every 3rd wave adds a bomber formation
  (above), outside the 6 at most. While bombers are out (#283), that wave brings as many more
  fighters instead (2, 3, then 5), inside the 6.
- The fighters **grow up the enemy's aircraft tree**: step 1 in waves 1-4, mixed with step 2 in
  5-8, steps 2 and 3 in 9-12, step 3 from wave 13 (`aircraft_tree.md`).
- Fighters arrive **within about 3,000 ft of your height** (owner, 2026-11-27). At most **6** are in
  the air; the rest of a wave waits for a place.
- **Every wave is announced** with a notice on the dashboard (its size and height), which also counts waves
  and kills (owner).
- **Off-screen enemies** each get a red arrow at the screen edge (owner, 2026-11-27; a clear red since
  #461, white for the target you've locked). Until #464, those in about the same direction shared one.
  - **Side by side** (owner, 2026-12-24, #464; `core/edge_arrows`): arrows too close together, every
    side's, stand next to each other along the edge, none overlapping. Each still points its plane's
    true way, keeps its order round the edge, and moves no further than it has to. They slide there,
    so no enemy fighter's jumps when one arrives or goes or two change places. (The bombers' shared
    one moves over at once when another of its planes becomes the nearest; friends' slides, #466.)
  - **A crowd squeezes** (owner; the 80 px is a start value): past about six in one place, or four
    friends' "!"s, which are taller, those further out are packed ever tighter, over one another,
    and none ends more than **80 px** from its own place. One player at Wave Scaling 1:1 never meets
    that many enemies: 6 fighters are in the air at most, 12 at 2:1, 27 with 8 players and 54
    with both.
  - **Farther is darker** (owner; start values): full red within **400 u**, down to half as bright
    at **6,000 u**, where a wave sets out. The locked target is white at any distance.
  - **On top:** the nearer enemy over the farther, friends' arrows over enemies', the locked target
    over those, and over all the "!" of a friend close to the view (#466; `multiplayer.md`, Edge
    arrows).
  - **Bombers** in about the same direction (25°) share one big arrow; their escorts have their own.
  - No numbers, and no height: the mark beside it for higher, level or lower was taken out (owner,
    2026-12-23, #461); only a friend's "!" shows one. The arrow is slim, with a notch behind, so you
    can tell its tip however it's turned.
- A plane **shot down** loses its arrow and bracket at once, while it is still falling (owner,
  2026-11-29).

### Enemy attack planes

The Ju 87D, the Fw 190F-8 and the Typhoon Ib, and any later plane marked as an attack plane
(`PlaneType::attacker`; owner, 2026-12-05, #246 and #247). It comes as one of a wave's fighters,
from the same sides and in the same count, taking one of the 6 places.

- **It makes for your base**, as a raiding bomber does: straight for the middle of the south edge,
  at the speed it came in at (80% of its top speed), evading what it could run into as every enemy
  does (#227). Its rear gunner fires as any enemy's (Fighters, above).
- **At its real attack height** (owner, 2026-12-05): it climbs or dives on the way to its run
  height. **Each attack plane has its own** (`PlaneType::attack_ft`, researched in its
  `planes/<id>.md`; #247; the Fw 190F-8's 6,000 ft and the Typhoon Ib's 8,000 ft, owner F1 and Y1). The
  Ju 87D's is **10,000 ft** (200 u; it was `ai.attack_height_u` until #247), the height Ju 87s came
  in at before their dive, not where they released (`planes/ju87d.md`, Approach height). Alfred Price, from three
  Stuka pilots' accounts: "On the way to the target these aircraft typically flew at altitudes
  around 3,000 metres (about 10,000 feet)", then an 80° dive of about 15 s to a release about
  700 m above the ground (*Air Power Review* vol. 3 no. 4). Other figures: 12,000 ft (Ju 87Bs in
  a 1939 exercise), 4,000 m, 13,100 ft (StG 2 at Stalingrad, 1942, in Hozzel's account), and
  4,600 m, 15,100 ft (Wikipedia's dive procedure). A climb eases off rather than slow it below 85%
  of its run speed.
- **Provoked, it breaks off to dogfight:** when a round of yours or your escort's hits it (not a
  bomb's blast; owner, 2026-12-05), or you or your escort come within **350 u**
  (`ai.attack_break_u`, the distance inside which every enemy fighter turns and fights, and inside
  your guns' reach, so a careful approach from behind still gets the first burst). Flak's and the
  enemy's own rounds don't count.
- **Once provoked it fights to the end**, like any of the wave's fighters, and never goes back to
  its run.
- **One that reaches your base counts exactly as a bomber reaching it:** the same "Bomber reached
  your base" notice, the same count in the run summary, and the same time added to a closed
  runway. Then it's gone, as a bomber is.
- **Shooting one down is worth a bomber's 250 points**, wherever kills are scored: in your chain,
  and your escort's share. It counts as a **bomber** in the run summary's tally too (owner,
  2026-12-05).
- **Only as a wave's fighter:** escorting a raid, or as your escort, it escorts as any fighter
  does; on the practice range it fights like the range's other fighters (there is no base there).

## HUD

- **The cockpit dashboard** (owner, 2026-11-27): an instrument panel across the bottom, with every
  gauge and warning. See `dashboard.md`.
- **Height and speed** read in the nation's units on the gauges:
  - Height at **50 ft per u**; the game's ceiling reads 65,000 ft (#259). The simulation itself
    works in u.
  - Speed as **real mph**, at **1.56 mph per u/s** (`planes.md`'s scale): the P-26A's top level
    speed reads its real 234 mph, the He 51's 205 mph.
- **Radar / minimap:** nearby enemy planes, flak guns, and an arrow toward the base (south), for
  eras that had radar (not the pre-war one). It shows positions only, never heights.

## Run end and menus

- **End of a run:** shot down, crashed, pilot killed, left the battle area, or standing down at
  base (`base.md`; this spec's first version ended it on reaching home).
  A summary shows the cause, time flown, kills by type, and the points: banked (with the bonuses)
  or lost (`aircraft_tree.md`). A menu under it (owner, 2026-12-03, #234; `menus.md`) has Fly
  again, Hangar, Options, Main menu and Quit game. Bombers that reached base join it with the
  bombers.
- **Pause menu (Esc;** owner, 2026-11-27): also opens when the window loses focus. Resume, restart
  run, options, main menu (`menus.md`), quit.
  - **Only while you're flying** (owner, 2026-12-03, #234): on the death screen (from the moment
    you're shot down, while you fall) there's nothing to pause, so neither Esc nor losing focus
    opens it. Once the run has ended, the end screen's own menu takes over, and Esc does nothing
    there either.
  - **Options** (grouped in #358, `menus.md`): **Display** (zoom, fullscreen, units, frame rate,
    VSync, needle wag), **Audio** (from #210), **Controls** (Keyboard and Controller tabs) and
    **Gameplay** (Auto-Leveling, Aiming Tolerance, Targeting Aid, Target Assistance, Cockpit Damage
    (`dashboard.md`), Navigation Tips; Enemy Aim and Collisions moved to each save slot's GAME
    RULES, #361).
  - **Controls:** two keys per action, or mouse buttons (#445). Binding a key already in use moves it here; Delete clears
    one; reset to defaults. Esc and F1-F12 are reserved.
  - Menus take arrows (or W/S), Enter and Esc, and the mouse. The title and plane screens (`menus.md`) work
    the same way.
  - Choices are saved in `settings.txt` in the game directory (`saves.md`), shared by every
    installed version; one beside the game from before is copied in once.
- **Training** (`training.md`): from the title, to a practice range with nothing at stake.
- **Before a run**, the title leads to the **plane screen** (`menus.md`), where you choose your
  nation and your plane (`aircraft_tree.md`). The enemy comes from the other side (owner, 2026-11-26;
  `aircraft_roster.md`, The enemy).

## Look (placeholder art)

- Planes are **simple blocky 3D shapes**, baked when the game starts into sprites at:
  - **32 headings**;
  - **9 pitches**, one every 10° from -40° to +40° (owner, 2026-11-26), so the nose visibly
    rises and drops;
  - **3 banks** (left, level, right).
- That's 864 poses, in 48x48 cells, baked in about 0.1 s before #294 and about 40% longer since,
  as the national insignia are paint plates, more blocks to draw; the thin parts' skeletons (#300,
  below) add about 13% more. A plane's full size bakes on the main thread the first time it's
  seen, so that first sight takes the longer bake too; the other sizes bake in the background, and
  the poses drawn one at a time (tumbling, worn, burning) build the model once and keep it.
- **Every plane is a blocky original model of the real aircraft,** in its nation's period colours
  (`planes.md`); every fighter wears its real national insignia (below).
  - **Boeing P-26A** (owner, 2026-11-26): low wing, big round radial cowling, wheel spats, open
    cockpit with headrest. Olive drab fuselage, yellow wings and tail, a bare metal hub (#294).
  - **Heinkel He 51:** biplane (upper and lower wings with struts), inline engine, fixed gear.
    RLM 02 (owner, 2026-12-08, #184).
  - **Boeing P-12E:** a short, stubby biplane with a radial engine; olive drab and chrome yellow.
  - **Arado Ar 65E:** a big biplane, long inline engine, deep chin radiator, two struts a side;
    grey-green.
  - **Curtiss P-36A:** low-wing monoplane with a radial and an enclosed canopy; natural metal
    overall, no yellow wings or tail (owner, 2026-12-08, #187).
  - **Messerschmitt Bf 109B:** slim low-wing monoplane, pointed nose, square wingtips; RLM 70 and
    71 splinter over 65 (owner, 2026-12-08, #188).
  - **Martin B-10B:** twin-engine, glazed nose turret, enclosed cockpits. True blue fuselage,
    yellow wings.
  - **Heinkel He 111B:** twin-engine, rounded wings, stepped cockpit, dorsal and ventral guns.
    Green and brown splinter over pale blue.
  - Twin-engined planes are 7 parts: each engine is its own part, so a lost engine can smoke on
    its own.
- **Every fighter is plain** (owner, 2026-12-08, #289): its period finish (camouflage, undersides,
  natural metal, Navy blues, an anti-glare panel that belongs to the finish), with **no ID marks**:
  no US white bands, no German yellow noses or rudders, no UK rings, and none of the real theatre
  or unit marks (invasion stripes, Sky bands, the Typhoon's and Tempest's yellow, the ETO bands, the
  Fw 190F-8's 1944 East marks). The bombers keep their paint. Every removed look is in
  `paint_jobs.md`.
- **Every fighter wears its real national insignia** (owner, 2026-12-09, #294; `insignia.md`): its
  air force's roundels, stars or crosses of its year, at real size and in their real places,
  nothing enlarged, in one set of the period's colours per nation, with no lettering and never a
  swastika (a Balkenkreuz in its place). Enemies and escorts wear theirs too. Each plain look has
  its **real spinner** (the Fury's polished metal; black on the 1940 RAF scheme, Sky on the later
  ones; olive drab, bare or natural metal on the US fighters, the F4U-1D's black hub; RLM 70 on the
  German fighters, RLM 02 on the He 51B and Ar 65E). The bombers and the secret planes have no
  insignia; the bombers and the F-22A keep their red spinners.
- The models are drawn in the true 2:1 view, flat-shaded by a sun from the upper left. A 1 px
  dark outline makes them read on any field.
- **Thin parts stay drawn** (#300): a block's faces fill only the pixels whose centres they hold,
  so a part under a pixel across (the cannon barrels, the P-47D's .50s, the biplanes' struts, a
  fin seen edge-on) would show at one heading and vanish at the next. A block under 1 u in some
  of its directions on the full-size plane keeps a 1 px skeleton through its middle (a line, the
  outline of a flat quad, or a dot), drawn only in the poses where its outline would be under a
  pixel across on the full-size plane (and under a pixel as drawn, at the bigger sizes), in the
  colour of its face turned most to the eye, with the same fire, wear and shadow as its faces.
  Both are told at the model's own size, so at every size only the parts that drop out at full
  size (barrels, struts, thin fins and tips) get lines and stay steady; a distant plane otherwise
  looks as before, and nothing fattens above full size (owner, 2026-12-09). Wherever a block isn't
  that thin, nothing changes. A centreline fin or spinner is still nudged half a pixel
  (`centre_sliver`). Paint keeps no skeleton: the insignia, and the coats of paint a hair thick
  (the undersides, camouflage patches and bands, under 0.1 u at the model's own size), which lie
  flush on what they paint and would only show as a stray pixel of their colour at its outline
  (owner, 2026-12-09). Parts built as paint but thicker, such as the P-47D's .50s, keep theirs.
  Accepted: a sliver whose underside is a coat, such as the F6F-3's blunt wingtips, shows its top
  colour from below. Up to half size a thin wingtip can reach the cell's edge, and its outline
  is clipped there. The wrecks keep theirs. The bombs kept none while they were drawn at twice
  their real size; drawn near it (#305) they have them too, so the slim ones never vanish
  (owner, 2026-12-09).
- Lost wings and the tail are left off the model, so damage shows at every angle without
  drawing each one.
- Shadows are the same shapes flattened onto the ground.
- Flak, bursts, tracers and bombs are simple drawn shapes. Real art replaces all of it in v0.3.

## Developer tools

- `--seed N`, `--wave N` (start at a wave), `--window WxH`.
- `--shot FILE`: fly `--ticks N` ticks (default 120) with no input, save the view as a PNG, and
  exit, for checking the drawing.
  - `--heading DEG`, `--height U`, `--pitch DEG`, `--throttle PCT` and `--at X,Y` set how the
    plane starts.
  - `--overlay` starts with the F1 overlay shown.
  - `--intro S` keeps the run's opening in the shot and takes it S seconds in (a shot skips it
    otherwise, so existing shots don't change).
  - `--fire` and `--bomb` hold the guns or the bomb release throughout.
  - `--menu pause|options|controls` shows a menu page over the shot (shots use the default
    settings); `--menu title|modes|hangar|training-hangar` saves those screens.
  - `--training`, `--range`, `--menu training|upgrades`: the practice range (`training.md`).
  - `--auto-target off|slight|hard`: auto-targeting for the shot.
- `--sprite-sheet FILE`: saves every baked plane pose to a PNG and exits (your plane's);
  `--sprite-scale PCT` picks the size (25-150, in eighth steps).
- `--model-views FILE`: saves your plane's model seen straight from the side, top and front on a
  u grid, and exits; `--views-scale N` (px per u, 8) and `--views-half U` (40) set the layout.
  `tools/plane-ref/draw.ps1` draws a reference drawing in the same layout, and lays these views
  over it to check a model (#181).
- `--layout-preview FILE --layout PATH`: saves a map layout's annotated map (`map_layout.md`) and
  exits, or lists the layout file's mistakes by line; `--preview-scale U` sets its u per pixel (32)
  (#202).
- `--plane ID` (p12e, p26a, p36a, p40b, p40e, f4f4, p38f, ar65, he51b, bf109b, bf109e3, bf110c,
  bf109f4, fw190a3, ju87d, fury1, gauntlet2, gladiator1, hurricane1, spitfire1, beaufighter1,
  hurricane2c, spitfire5b, p47d, f6f3, p51b, f4u1d, p51d, bf109g6, fw190a8, fw190f8, fw190d9,
  typhoon1b, spitfire9, mosquito6, tempest5) flies it at once, without the hangar;
  `--nation us|de|uk|jp` sets the nation.
- `--fits LIST`, `--points N`, `--unlock-all`: see `aircraft_tree.md`. Nothing is saved.
- **`tuning.txt` format:** the file starts with `format = 9`. A file of an older format is renamed
  `tuning-format<N>.txt` (a file with no format line is format 1) and the defaults are written, so
  its old ceiling, tank and zoom numbers don't quietly win. Each plane's speeds, climb, stall, turn, pitch rate and tank
  come from its real stats through the `scale.*` keys, so they're no longer in the file.
- `--targets` adds the practice targets (there is no key for them), `--height-rule` your gun aim,
  **F4** the bomb marker (Training only).
- **Damage testing** (owner, 2026-11-26, for before enemies; still handy). F5-F7 work in Training only
  (owner, 2026-11-29: not in Escalation):
  - **F5** takes a 5-round gun burst from ahead, astern or a side, placed like real rounds;
  - **F6** takes a flak-sized hit (12 damage);
  - **F7** repairs everything;
  - the **number pad** damages single parts (owner, 2026-11-30), laid out like the plane: 8
    engine, 4 and 6 the wings, 5 fuselage, 2 tail, 0 pilot. Each press takes a quarter of the
    part, or one pilot wound;
  - `--damage engine=10,lwing=0,rwing=,fuselage=,tail=,pilot=` starts with damage, for
    screenshots.
- **F1:** an overlay of hitboxes, part HP numbers, and AI styles.
- **Switches** for the bomb marker and for invulnerability.

## How it's built (pull requests, one issue each)

1. Window, 480x270 scaling with more world on uneven screens, the isometric ground and the camera.
2. Flight: physics, fuel, glide, stall, edges, shadow, the baked plane sprites.
3. Weapons: guns, bombs, the three height rules, heavy-weapon switching.
4. Damage: parts, hit location, effects, stages, breakage, crashes, collisions.
5. **Real planes** (owner, 2026-11-26):
   - the roster and scale from `planes.md`, so each plane flies, climbs, turns and stalls by its
     real stats;
   - guns by calibre with real rates and ammo, and bombs by weight;
   - twin engines;
   - the 30,000 ft ceiling with the ground zoom, and real mph and feet;
   - the He 51 model;
   - choosing the US or Germany.
6. Enemies, in three builds (owner, 2026-11-27): the other nation's fighters (three styles) and
   waves; then bombers with three gunners and the B-10B and He 111B models; then light and heavy
   flak.
7. Pause and options menus (rebinding, auto-leveling, aim; pulled forward, owner 2026-11-27), then
   the cockpit dashboard (design/dashboard.md), the nation screen and the run summary.

The simulation (`src/core`) has no SDL in it. It's deterministic for a given seed and list of
input commands, so tests can replay scripted flights.

## Acceptance

**Unit tests** (core only):
- **Real planes:** each plane's worked-out flight hits its scaled top speed, best climb and stall
  (within 3%), and its turn rate; guns fire at their real rates with their real ammo; damage
  follows calibre; a twin loses half its power with one engine; each plane's ceiling is its own
  real one, never above the game's 65,000 ft (#259; it was 30,000 ft for every plane).
- **Flight:**
  - climbing loses speed and diving gains it, up to the dive limit;
  - stall below 55 u/s drops the nose;
  - the ceiling holds, and a climb fades out from 80% of a plane's ceiling (#259);
  - a fighter climbs 30,000 ft in about 2 minutes, a bomber longer;
  - sizes by depth: a quarter for the ground from 30,000 ft and a tenth from 65,000 ft, up to
    1.5x above.
- **Fuel:**
  - burn follows the throttle;
  - an empty tank glides, hands off, without stalling;
- **Damage effects:** each part's effect scales with its HP, and the stage thresholds are right.
- **Breakage:**
  - a destroyed wing crashes the plane;
  - a destroyed engine or fuselage leaves it gliding;
  - the tail breaks after the fuselage;
  - the third pilot hit crashes it;
  - a bomber gunner stops firing after 3 hits, and the bomber flies on.
- **Hit location:** the weights hold for each direction, including the bomber gunners' shares.
- **Height rules:** each one hits and misses at its own limits.
- **Bombs:**
  - impact point and blast falloff;
  - your own blast hits you when you drop from below 20 u, and not from above.
- **Collisions:** the lower total HP is broken (it loses the nearest part and falls) and the
  survivor takes the remainder; ground contact crashes and leaves a crash site.
- **Edges and waves:**
  - past a soft edge the countdown runs, stops when the plane flies back in, and destroys it at 0;
  - leaving south ends the run;
  - wave sizes follow the formula, and waves come only from the north, east and west.
- **View:** north draws straight up and east to the right; planes' noses follow their headings.
- **Enemies:** pilots turn to their target and only fire close and nose on, pull out of dives, stay
  in the area, get onto a tail, climb before diving, aim better each wave, and never run out; kills
  are credited; edge arrows point the right way and stand side by side.
- **Determinism:** the same seed and inputs give the same result.

**Playtest by the owner:** the CI Windows build. Numbers change in `tuning.txt` from the notes.

## Open questions

The first draft's eight questions are answered above, and so are the two that came out of them:
speed shows in mph, and bomber gunners are knocked out as described under Bombers.

The gunners' hit shares (as written under Bombers) and their cruising heights of 8,000-15,000 ft
are confirmed (owner, 2026-11-27). Still open, from the real-planes rework (and `planes.md`'s own
open questions):
1. **Flak** reaches, groups and timing: start values to check in play.
