# The cockpit dashboard

Gauges and indicators on an instrument panel across the bottom of the screen. Agreed with the owner
on 2026-11-27; it replaces v0.1's temporary text readout and pitch ladder. The secret planes have
their own glass/CRT panels instead: the F-22A's jet panel (`jet_panel.md`) and the XF-77 Starling's
(`starling_panel.md`); this page is the pre-war one.

## Styles follow the era

Every era of aircraft gets its own panel style and its own set of instruments (owner). v0.1 has the
**pre-war** panels, one per nation:

| Nation | Panel | Units |
|---|---|---|
| US | olive drab, brass-rimmed black dials | mph, feet, thousands of ft/min |
| Germany | the same art with German dial numbers; the rifle guns labelled 7.9 | km/h, metres, m/s |
| UK (#250) | the same art as the US; the rifle guns labelled .303 | mph, feet, thousands of ft/min |

A plane's gauges always read its nation's units. The **Units** setting only changes the enemy
arrows, wave banners and other text: **Nation** (default), **Imperial** or **Metric**.

## Layout and art

The panel is **pixel art at the game's own scale** (owner, 2026-11-28): 480 x 82, one panel pixel
per world pixel, in the owner's layout (the PSD stays 480 x 80: the game
makes the message strip 2 px taller for the pad's button pictures, 3 px narrower, and the damage
diagram's box 79 x 79 beside it, with the gauges re-centred; owner, 2026-12-10). One design for both nations, whose German dial numbers
are separate parts.

```
 [clock]   STL  ENG  FUEL   [ .30  00500 ]                       (climb) (pitch)  [        ]
           EDGE DWN  BLST  [ .50  00200 ]  (AIRSPD)(TARGET)(ALTIM)                [ damage ]
 [compass]  (oil)  (fuel)  [ |100LB ## ]       (rpm)           (turnbank)     [  PILOT ]
 [____________________________________ message strip ___________________________________]
```

- The targeting dial is dead centre, under your plane. One size; a wider screen gets the panel
  centred, its colour running out to the sides.
- **Files:** `assets/dashboard/` beside the game: a PNG per part and `layout.txt` (each part's
  place and main colour). Files of the same names in `custom/dashboard/` take their place
  (updates leave that folder alone).
- **The design file:** a layered 480 x 80 PSD, one group per instrument.
  `tools/dashboard-art/convert.ps1 design.psd` turns it into those files.
- **Used as painted:** faces, numbers, labels, boxes, lights and the turn ball.
- **Drawn by the game:** needles and hands (pixel lines: their layer gives the colour and the
  reach, two pixels wide for a broad one), the compass card (ticks and letters in their layers'
  colours), and in the pixel font the message, targeting range, gun labels and ammunition
  figures; the damage diagram.
- `src/core/dashboard_art.*` paints the panel onto a canvas (so every platform shows the same
  pixels); `src/game/dashboard_view` loads the files and shows it.

## Instruments (pre-war)

| Instrument | Shows |
|---|---|
| Airspeed | 0-600 mph, or 0-1,000 km/h. A red arc up to the stall speed and amber for the 10 mph above it; both move up in turns |
| Altimeter | a three-pointer (owner, 2026-12-05, #259): long needle hundreds (once round per 1,000), short needle thousands (once round per 10,000), a small third needle tens of thousands (once round per 100,000), thin with a triangle tip; feet, or metres in metric. The metric face already read 0-9; the imperial face, a 0-30 dial in thousands of feet, is redrawn 0-9 like it (owner, 2026-12-05: "Agent redraws it 0-9"; `tools/dashboard-art/altimeter.ps1`, a layer to add to the PSD before its next reconvert). (Until #259 the short needle went once round at 30,000 ft or 10,000 m, so above that height it started round again.) |
| Compass | a card turning under the top mark: north (the enemy), south (home) |
| Turn-and-bank | needle: turn rate (full at 120°/s); ball: centred, thrown off in a stall or a spin |
| Climb | what the altimeter is doing (owner). Zero at 9 o'clock; tight near zero, wide at the ends, where it stops (160,000 ft/min or 800 m/s), as dives are very fast |
| Pitch | -40° to +40°, level at 3 o'clock, the Assisted auto-leveling zone marked |
| Tachometer | the engine's revs, the same rpm its sound turns at (#419, owner 2026-12-20; `sound_engine_model.md`, Crank clock, rpm and load; `core/engine_revs.hpp`), as a share of that engine's own rated rpm: rated at the last tick (3,000) on every plane, so the printed numbers aren't real rpm; idling at the first notch up (`revs.idle_share`); 0, at the bottom, with the engine out, spinning down over a second. The needle follows the throttle on every plane, in a straight line from idle to the last tick at full throttle, and never goes past it (decided 30), settling on a new throttle over about a second. A second needle on twins |
| Fuel | empty to full |
| Oil pressure | falls with engine damage, flutters when critical; a needle per engine |
| Runway timer | the dial opposite the tachometer, the same size: how long the runway stays closed (`base.md`), with a lamp between the two, a 15x6 bar like the six status lamps (owner, 2026-12-02; it began as a round 8 px bulb, then 12 px): green open, yellow closed with an SOS to call, red closed with it used, and the word SOS under it, the lamp three pixels higher than first drawn (owner, 2026-12-02) |
| Clock | main hands: the computer's time of day; inner dial: time since the run started (owner) |
| Weapons box | one box for the guns and the heavy weapons (owner, 2026-12-02, #228; it replaces the ammunition counter and the bomb box): a row for each weapon the plane carries, each named in short text; see below |
| Lamps | six flat bars, 15x6 pixels with the corners cut and a brass rim (owner, 2026-12-01: first 15x5), each with its label: STL (stalled; flashing from 10 mph above the stall speed), ENG (an engine stopped), FUEL (below 20%, where the fuel gauge's red mark ends, steady; **blinking for a fuel leak**, see below), EDGE (near or past the battle area's edge), DWN (going down), BLST (your own bomb caught you) |
| Damage | a top-view wireframe of your plane, from its model: parts shading with what's left of them from green through yellow and orange to red (owner, 2026-11-29), destroyed parts turned grey, the body filled with the fuselage's colour; a PILOT light shows your wounds. Each surface is one outline, its outside edge only, with no seams between the blocks it's built from: a part's blocks whose heights meet are one surface, so a biplane's upper and lower wings stay two; wing and tail lines stop at the filled body; the engine, wheels, struts and gun barrels are drawn as they are; paint never shows (owner, 2026-12-09, #301). The plane is drawn at about a 28 u span across the box, a bigger one shrunk until what's drawn fits 3 px inside the box and 3 px above the PILOT light and label, centred in that space |

**The weapons box** (owner, 2026-12-02, #228; mock-ups seen at 8x): **64 x 62 at (94, 5)**, drawn by
`tools/dashboard-art/lamps.ps1` like the lamps (fill 52,55,37, a dark top and left edge, a light
bottom and right). Everything sits on a pixel grid, from the box's corner; the places are in
`core/weapons_box.*` and the parts' pictures carry the look.

- **Rows** are 7 tall and 1 apart (8 px pitch): the **guns** first, one per calibre as before, then,
  only if the plane has heavy weapons, a **divider** (1 px gap, a dark line, a light line, 1 px
  gap: 4 px), then the **heavy weapons**. At most 7 rows. With both kinds, the divider sits across the
  middle of the box (its dark line 30 px down) and each kind is centred in its own half, the guns in
  the top 29 px and the heavy weapons in the bottom 29 (owner, 2026-12-08: "Center them in their
  partitions"; a half too small for its rows, four heavy weapons say, falls back to one group).
  With one kind there is no divider and the group is centred in the box (the spare odd pixel
  below). The heavy weapons so far are bombs; rockets and
  missiles will be more rows.
- **Columns:** the selected lamp at +3 to +5, the name from +7 (at most five characters, label
  colour), and a heavy weapon's readout from +30 to +60 in four cells 7 wide at +30, +38, +46 and
  +54.
- **A gun row:** its calibre (`.30`, `7.9`, `20mm`: at most four characters), centred between
  the rim and the first drum (owner, 2026-12-08), and five 7 x 7 drums, up to 99,999 rounds like
  the counters they replace (owner, 2026-12-05: the Beaufighter's .303s carry 12,000), at +22,
  +30, +38, +46 and +54, ending at +60 like a heavy weapon's readout (owner, 2026-12-08: five drums
  in the box, then one pixel further left). Each digit is centred (+2 across, +1
  down); the digits as before, in the warning colour at zero.
- **A heavy row:** its name is the weapon's weight in the plane's own nation's units, to the
  nearest whole number (`116LB`, `100LB`, `10KG`, `50KG`; the Units setting does not change it, like
  the gauges). The **selected lamp** is a 3 x 7 upright bar (cut corners, a 1 px glass column, a
  glint at the top), lit; with one heavy weapon it is always lit. Then **a lamp per round**: for 1
  to 4 rounds a 7 x 7 physical lamp each, 8 px apart (the status lamps' look: cut corners, brass
  rim, 3 x 3 glass and a glint, dull when the round is gone); for 5 to 8 a single line of 3 x 3
  lamps, 4 px apart; for 9 to 16 two lines, the top one with half the rounds (rounded up). The
  lamps are centred in the readout (+30 to +60), two lines in columns from the top line's start
  (owner, 2026-12-08: "Center the lights for the bombs"). A used-up weapon keeps its row, its
  drums at 00000 in the warning colour or its lamps all dull.
- **Damage:** the guns' counters and the heavy weapons' lamps still crack separately, each crack
  covering its own part of the box: above the divider (the middle of the box with no heavy
  weapons) for the guns, below it for the heavy weapons, kept inside the box. A cracked counter
  freezes drums as before; cracked heavy-weapon lamps blink; shot down, every heavy-weapon lamp,
  the selected lamp too, goes out under cracked glass.

**No radar:** 1930s fighters had none (owner).

**The FUEL lamp and a fuel leak** (owner, 2026-12-01): a holed fuselage leaks fuel
(`damage.md`), and the FUEL lamp blinks while it does: **once a second at the smallest leak, up
to six a second at the worst** (`look.fuel_blink_slow_hz`, `look.fuel_blink_fast_hz`), half a
period lit and half dark, the rate following the fuel really lost each second (`leak_share` in
`src/core/damage.*`: the worst is the fuselage all but gone on an unsealed tank, so a sealed tank,
which leaks half as fast, blinks slower). It blinks even when the fuel is low. With no leak the
lamp is steady below 20% fuel (where the fuel gauge's red mark ends; it was 15%, which read as coming on late, owner 2026-12-01). The glass panels' warnings screens list an amber FUEL LEAK for
the same.

## Needle wag

(owner, 2026-12-01) The needles are alive, not snapped to their readings. Five instruments wag:
the **airspeed** and **climb** needles, the **compass** card, and the **turn needle and slip
ball** of the turn-and-bank. The **altimeter's** needles sway too, without lagging (owner,
2026-12-02): they spin too fast in a climb or a dive to follow with a spring. The rest (pitch,
tachometer, fuel, oil, clock, targeting, runway timer) stay steady.

- **Springy:** a needle lags a change, swings past the new reading by about a quarter of the
  change (`look.wag_overshoot` 0.25) and has settled within half a second (`look.wag_settle_s`
  0.5). The compass card turns the short way round north.
- **Sway:** a small, slow wander, about 1.5 pixels wide at a needle's tip flat out
  (`look.wag_quiver_px`). The first try was a 2 pixel shiver at 7 and 12 times a second, and the
  owner found it shook too much and wanted it more natural and smooth (2026-12-01): now it is a
  smooth random wander (owner, 2026-12-02: more randomness, and the altimeter too): a new random
  throw about 1.4 times a second eased into the last (`look.wag_quiver_hz`), with a quicker,
  weaker one on top 2.3 times as often, never the same twice and each needle on its own. It grows
  and fades over about half a second as the
  revs and the speed change instead of jumping. It comes from the engine's revs (60%,
  `look.wag_rpm_share`) and the airspeed (the rest, full at 250 mph, `look.wag_full_mph`), so a
  fast glide with the engine out still sways a little, and a stopped plane at idle hardly at all.
  It is a fixed pattern of the tick, so a screenshot is always the same and a paused game holds
  still.
- **Slip ball:** besides its usual places (thrown in a stall or a spin) it slides to the outside
  while the turn rate is changing, as you roll into or out of a turn, then settles
  (`look.wag_ball_kick`).
- **Cockpit damage:** a stuck gauge holds still, wag and all; a cracked one keeps its jitter on top
  of the wag; shot down, the wreck keeps its own hanging and twitching.
- **The glass panels** (the F-22A's and the XF-77 Starling's) have no needles and don't wag.
- **Options > Display > Needle wag:** On (the default) or Off, saved in settings.txt as
  `needle_wag`. Off is the steady needles of before.

It only reads the panel's readings (`src/core/needle_wag.*`, kept per player like the cockpit
damage), so the simulation is the same with it or without. All numbers are (start) values in
`tuning.txt`.

## Power-on

(owner, 2026-12-11, #233; reworked 2026-12-12) In a run's opening (`flight.md`, A run's opening)
the panel **slides up from the bottom** of the screen, **lit**, its colour beside it on a wide
screen coming up with it. Its needles sit at zero until they **swing up** to their readings,
springing past them by the wag's overshoot and settling back, whatever Options > Display > Needle
wag says; the timing is the opening's (`flight.md`). The needles that swing are the airspeed,
climb, the turn needle, pitch, the tachometer, fuel, oil and the runway timer, each from where its
dial reads zero; the swing acts on the needle as the wag, a crack's jitter or a stuck gauge leaves
it. The **altimeter rounds to the altitude** instead, like a real one climbing (owner, 2026-12-13):
it reads the height swung up, so its three needles go round through whole turns from zero, past
the height by the swing's overshoot and back; the wag, a crack's jitter or a stuck gauge act on it
as always. The compass card, the clock, the targeting gauge, the slip ball, the weapons box, the
lamps and the message strip are simply there. Only the **damage diagram** is dark, its whole box
(the plane, the PILOT light, any crack), at `intro.dark_share` of its brightness, and it
**flickers alive**; nothing else on the panel is ever dimmed. The glass panels do the same, their own
diagram box dark: its speed and altitude readings (the jet's tapes, the Starling's round dials with
digital windows) and figures (Mach and the climb too) count up from 0, and its engine and fuel bars
and their figures rise from empty, never past full.

`core/intro.*` drives it through two numbers on the panel's state: `diagram_glow`, the diagram
box's brightness (it replaced `glow`, which dimmed the whole panel), and `swing`, how far the
needles have come (the altimeter reads the height times it). At 1 and 1 the panel is as it always
is. The slide is only where the panel is
drawn: `DashboardView::draw`'s `slide`, the share of the panel still below the bottom (1 all, 0
none), pushes it and its colour beside it down whole rows.

## The targeting gauge (an aid, not a period instrument)

Unrealistic but helpful (owner, 2026-11-28): **Options → Targeting aid** (renamed from
"Targeting gauge", owner, 2026-11-29), On by default. A
big dial in the middle of the panel, under your plane.

- **Needles:** a vertical one says turn left or right, a level one climb or dive; both on the
  centre ring means lined up. They're spread out near the middle (full at 45° of turn, 20° of
  pitch), and park at the ends with no enemy.
- **Range** across the ground under them, in the panel's units.
- **Lead:** out of your guns' reach it points at the plane; in reach (LEAD) it points where the
  plane will be when a round gets there, allowing for your first gun's speed and, since #468, for
  the turn the plane is in (it took every plane to fly straight on). Enemy pilots and bots still
  aim as if it flew straight on.
- **Would hit:** the rim turns green when firing now would hit, under your height rule: your Aiming
  Tolerance, or a multiplayer game's Player Aiming Tolerance (#441).
- **Lock:** the **closest** enemy plane (fighter, escort or bomber), across the ground, kept until
  it's down or gone; then the closest one takes its place (owner, 2026-11-29). **T** (rebindable)
  steps to the next one further out, and from the farthest back round to the closest; held 0.5 s
  (1 s until #472), it jumps to the one nearest your nose (owner, 2026-12-19, #396: the first lock was the one
  nearest the nose, T stepped outwards from the nose, and its hold took the closest). The aid and
  auto-targeting change only in Options > Gameplay (H did both until #433).
- **On screen:** corner brackets round it; when it's off screen, its edge arrow is white.
- **Height chevrons** (#394, owner 2026-12-18; `src/core/height_aid.*`): shadows alone made it
  hard to judge your height against another plane, so the aid marks it.
  - **The shape:** a pair, `>  plane  <`, on every plane in view, near or far (owner,
    2026-12-20, #418, v0.1.1-2: "make the altitude always visible"; until then only those in your
    guns' LEAD reach), their tips just outside the bracket's sides.
  - **They mark where you are** on that plane's height. It's above you: they sit low on its
    sides. Below you: high. Level: the middle.
  - **Travel:** in a straight line with the gap (centre to centre, as the gun band measures),
    stopping at the bracket's corners at **100 u** (about 5,000 ft) apart
    (`look.height_aid_full_u`).
  - **Lined up:** inside the same height rule's margin (Loose 10 u, Tight 3 u, Auto 40 u) they
    become **flat bars** at the middle, **red** on a target: rgb(255, 48, 48), `kTargetingLevel`
    (owner, 2026-12-20, #415, v0.1.1-2: the bracket's amber they had blended into the land). Off
    it, a target's are **white**, as the bracket. Red means you're at its height, at any range
    (owner, #418).
  - **Who gets them:** enemy fighters and bombers, and all of Training's drones, white and red.
    Friendlies never turn red: a teammate's or seat bot's are green, an AI escort's blue, as
    their edge arrows (#461). None on you, a seat not flying, an escort heading home, or a
    plane going down.
  - **A fixed size**, 3 x 5 pixel chevrons and 5 x 3 bars at any depth (since v0.1.1-2, #415:
    "3px, centered, slightly wider", owner; they were 4 x 1), the bars centred on the middle row
    as the chevrons are, their inner ends at the chevrons' tips; only their places scale.
  - **Hidden** with the aid off, during a run's opening and while your plane isn't flying.
    Off-screen planes have only their edge arrow: its height mark went with #461. (A friend close
    to the view shows a "!" with its height, #466: `multiplayer.md`, Edge arrows.)
- **Off** (owner, 2026-11-29): the dial and its centre ring stay, with LEAD above the ring and
  OFF below it. No needles, range, brackets or height chevrons.
- The gauge itself only reads; only auto-targeting, below, steers.
- `src/core/targeting.*` does the sums; each player will have their own lock in co-op.

## Auto-targeting (an aid)

(owner, 2026-11-29) **Options → Gameplay → Target Assistance: Off / Slight / Hard** (named
Auto-targeting until #358), Off by default. It needs
the targeting aid on: with it off the row reads "Off (needs aid)" and can't be changed,
and your choice comes back with the gauge. Players only, in battles and training; points are the
same. All numbers are (start) values, `tuning.txt` `autotarget.*`.

- **Takes hold** of the locked enemy when it's in gun reach (LEAD) and the aim point is within 15°
  of turn and 10° of pitch. **Lets go** past 20° (Slight) or 45° (Hard), in turn or pitch, or out
  of reach; it takes hold again as soon as the enemy is back within 15° and 10°.
- **Up close Hard goes by distance too** (#468; owner, 2026-12-24: it "disengaged/fails to engage
  as close range"): it also takes hold with the aim point within **25 u** of the line of the nose
  (`autotarget.near_u`; 32° at 40 u), beside it or above and below, and lets go past twice that angle
  (`near_release_share`), up to 90°. That's the wider rule from about 95 u in for turn, 140 u for pitch and 60 u for letting
  go; further off, the angles above are.
- **Steers** toward the lead point: Slight with up to a quarter of full turn and pitch, Hard with
  all of it; full strength from 10° off in turn, 5° in pitch. Auto-leveling waits while it holds.
  It **turns along with the aim point** as well (#468, `autotarget.follow_share`): steering only by
  how far off it was, it always trailed an enemy that kept turning.
- **Your keys** (owner, 2026-11-29): with **Slight** they add to it, so you can help or fight it.
  Steering, it leads how fast the aim point is moving off the nose by 0.3 s
  (`autotarget.turn_lead_s`), as the plane takes a moment to roll (design/flight.md, Turning).
  **Hard** takes hold even while you steer onto the target. A key **pressed away** from
  the target **takes the plane back at once** (owner, 2026-11-30); a key you were already holding
  that carries you past does after 0.35 s (`autotarget.takeover_s`). It lets go, stays off while
  you steer away, and may take hold again 1 s after your last key away from the target
  (`autotarget.resume_s`). Your throttle keys take just the throttle back.
  - **Which way is away** (#468) counts where the aim point is going, not only how far off it is:
    turning after an enemy, the key of that turn goes with the chase. Lined up, it used to count as
    away, so holding it lost Hard after 0.35 s and kept it off for as long as you steered.
  - **A pad's stick** asks for a climb or dive angle, so held within 10° of the aim point's
    (`engage_pitch_deg`) it goes with the chase too.
  - **A key that goes with the chase** adds nothing to Hard's own turn, so it can't throw the nose
    past the aim point. **Maneuver** held with it makes Hard's turn a tight one; Hard never uses it
    by itself.
- **Hard works the throttle** (reworked in #468; owner: it "needs to be heavily reworked as it
  fails to recover"): it closes to half your first gun's reach and holds that range by matching the
  enemy's speed, throttling back rather than flying past. It moves the throttle to the setting that
  holds the speed it wants, as your plane climbs or dives and with its engine as damaged as it is,
  and up to all of it more or less until it's at that speed (`autotarget.full_throttle_u_s`).
  - **In a turning fight it never slows below your best turning speed:** the enemy heading 45° or
    more off your way, or turning 30° a second or faster (`fight_heading_deg`, `fight_turn_deg_s`),
    and part of the way there below those. It used to match the enemy's speed *along your way*, so
    one turning across your nose looked nearly stopped, and Hard throttled back into a stall.
  - Against a plane heading more than 90° from your way there's no range to hold: it goes for your
    best turning speed, ready to turn after it.
  - **When it lets go, the throttle goes back to where you had it** (owner), whatever it let go
    for, unless you move it yourself.
- **Measured** (#468; 40 one-minute fights each against level-10 pilots, neither plane able to be
  shot down, a simulated pilot who lets go of the keys while it holds): on target 13% before and
  54% after in a P-26A, 4% and 92% in a P-36A, 2% and 83% in a P-51D (19%, 29% and 16% with it
  off); stalled 52%, 45% and 13% of the time before, 5%, 0% and 0% after. A pilot who holds the key
  of the turn was held 2 to 5% of the time before, 79 to 96% after. The figures with it off are from
  after the change, the gauge leading turns.
- **A plane much faster than its enemy** (a P-51D after an He 51B, the F-22 after a propeller plane)
  still flies past it in a turning fight: slowed to its enemy's speed it turns far slower than it, so
  Hard keeps its turning speed up. It hits 2 to 6 times as often as no
  assistance there too, but holds only a quarter of the time or less.
- **Safety:** below 1,000 ft it never pushes the nose down, and it lets go if the aim point is
  below that. Near the stall it doesn't climb and opens the throttle all the way, and your
  auto-leveling applies.
  It lets go during the area-edge countdown and once you're going down.
- **While it holds:** the brackets turn amber and the gauge's LEAD reads AUTO.
- It only adds to your input command (`assist` in `src/core/targeting.*`), so it works the same on a
  co-op client.

## Cockpit damage

(owner, 2026-11-29) The cockpit shows your damage. The look takes its feel from the cockpit of
Ultimate Air Combat (NES) when shot down, in our own art: flat colours, sharp straight cracks from
star-shaped impacts, angular shards, jagged torn metal.

**In flight**, only the dashboard is marked:

- A mark for each **8%** of your hit points lost, the pilot's wounds counted in. Each lands at
  random: a cracked gauge (a **starburst** or **shattered** glass), or on the bare panel a bullet
  hole, which from 40% damage is a jagged **torn patch**.
- Any instrument can be cracked: every dial, the ammunition counters and the heavy-weapon lamps
  (both in the weapons box, each with its own crack). The
  message strip and the warning lamps are never touched. Holes and tears keep off the damage
  diagram too, but its glass cracks (owner, 2026-11-30): once at a quarter of your hit points lost
  and again at half. A stuck gauge holds still.
- **A cracked gauge reads badly:** its needle jitters, more at each level; at the worst it can
  stick at an old reading for a few seconds. The level rises with each crack on it, and at 25% and
  50% damage (owner, 2026-11-30). The pre-war gauges, compass card and clock are physical dials
  and never go black (owner, 2026-12-02: they used to cut out from level 2). The heavy-weapon lamps blink
  instead, from the first level, and the glass panels' screens cut out from the second. A cracked
  **ammunition counter** freezes some of its five drums rather than blinking as a whole (owner,
  2026-12-02: "some numbers stay fixed on the number it was at before it was damaged and never
  change"): when it cracks, one drum, picked at random each run, sticks on the digit it showed
  and never changes again until you're mended; a worse crack freezes a second and a third, never
  all five, and the others keep counting. **Only a drum showing a digit freezes** (owner,
  2026-12-05), never one showing a leading zero (under 10,000 rounds the first drum, under 1,000
  the first two, and so on; a count of 0 shows one digit), so every crack visibly sticks a
  number; a count with fewer such drums than the crack wants freezes all it has. Each calibre's
  counter picks from its own count's drums. After a repair it picks afresh, so the same drum
  doesn't freeze every time (owner, 2026-12-02: "it should be random what number breaks"). Whole
  gauges always read true.
- The targeting dial can crack too. The brackets and auto-targeting carry on as before.
- A new run, and a mend (training's F7), clear the marks.

**Options → Cockpit damage:** Full (the default), **Looks only** (marks, gauges read true) or Off.

**Shot down** (the moment you start going down, or at once for a death without a fall; not on
getting home), whatever that setting:

- The **canopy** over the play area is shattered: impacts with see-through holes and long cracks.
  It's drawn at the dashboard's scale, whatever the zoom.
- The **dashboard** is wrecked: every instrument cracked, needles hanging and twitching, lamps
  out and smashed (the runway lamp too, owner 2026-12-02: its glass and glint go dull like an
  unlit status lamp's, under cracked glass; the glass panels' runway lamps the same), the diagram
  cracked. The message strip is cracked and behaves like a broken LCD (owner,
  2026-11-30): its words jitter left and right, leave faint copies to the sides, tear between rows
  and flicker, and still say what happened. The run summary and menus are drawn clean on top.

All numbers are (start) values, `tuning.txt` `cockpit.*`. The marks only read the plane and have
their own random numbers (`src/core/cockpit_damage.*`), so the simulation is the same with them.
The art is `assets/damage/`; files of the same names in `custom/damage/` take its place.

## The message strip

Loudest first: the edge countdown, your own blast, going down, the area edge, a new wave or "enemy
down" while it lasts, and otherwise the wave, kills, your aim and auto-leveling.

**A stopped engine** (owner, 2026-11-29), while you glide: FUEL TANK RUPTURED, OUT OF FUEL, ENGINE
(or ENGINES) DESTROYED or BURNED OUT, each followed by GLIDE. It shows under fire and runway
warnings and over everything else. The first thing that stopped the engine is the reason, and a
crash keeps it on the strip and the run summary (CRASHED: FUEL TANK RUPTURED).

Going down and "enemy down" say how (owner, 2026-11-28; wording 2026-11-30): ENGINE DESTROYED, LEFT
or RIGHT WING CUT OFF, TAIL CUT LOOSE, PILOT KILLED; an enemy that crashes without falling says
CRASHED, and one broken in a collision COLLISION. When **fire** dealt the blow (it burned the engine out, or took a wing, the tail, the
fuselage or the pilot), it says PLANE BURNED DOWN instead. When a **mid-air collision** dealt the
blow (owner, 2026-12-01: it broke the plane, or its damage stopped the engine or sent it down),
it says COLLISION; a plane already falling keeps its first cause. The run summary and training's end
banner use the same words.

**In multiplayer with the kill feed on** (owner, 2026-12-24, #469, `kill_feed.md`), the strip doesn't
say "enemy down": the feed does. Points just won show apart in amber for 2 s, POINTS 1,240 + 120,
then add up.

## Open questions

1. Later eras (WWII, Korea, Vietnam, Cold War): their panel styles and instruments (gyro horizon,
   radar, gunsight?).
2. Whether Germany gets its own panel art again (the first pixel-art panel was RLM grey).
3. Bombers, when they can be flown: a second set of engine gauges is ready; crew positions are not.
