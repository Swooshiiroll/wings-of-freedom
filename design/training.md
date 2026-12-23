# Training

Somewhere to get the feel of the planes, the controls and combat without a mission's pressure
(owner, 2026-11-28). Built in two steps: **the range** first, then **lessons**.

## Getting in

**Training** in the Singleplayer Menu (owner, 2026-11-29; inside a save since 2026-12-09, #310)
opens the plane screen with the save's own planes and their bought fits, free to choose among
(`menus.md`); nothing chosen there changes the save, and it unlocks no paint looks
(`paint_unlocks.md`). Pick a plane and its fits, set up the range with **Rules** (**Training Options**:
the enemy and range settings) if you like, and **Fly** (owner, 2026-12-03, #234: Fly no longer
stops at Training Options first). In training, the pause menu has **Training Options** (everything,
the plane and upgrades included) and **Leave training** (back to the plane screen).

## The range (built)

The flight starts with the run's opening (`flight.md`, A run's opening, #233): your plane flies in
over the ground and the dashboard slides up before your controls go live, with the title TRAINING
RANGE at the centre. The drones and enemies wait until then, and so does the range's report.

The setup page comes before flying, and the same choices are in the pause menu mid-flight. They
take effect when the menu closes; a new plane or upgrades start the flight again. The choices are
remembered in `settings.txt` (`training.*`).

| Choice | Options (default first) |
|---|---|
| Plane | Any fighter of any nation's line (your hangar's first) |
| Upgrades | Opens the fitting screen for the range's plane, everything free (`hangar_parts.md`, #262) |
| Enemy fighters | Off, or 1 to 6 |
| Their nation | Shown only when there's more than one to fight (every plane, since Japan): Mixed, then the other side's nations: US, UK or Germany, Japan |
| Their plane | Mixed, or any plane of the enemy line by name |
| Their style | Mixed, turn-fighter, dive-and-climb, head-on |
| Their skill | Rookie, regular, veteran, ace (levels 1, 4, 7 and 10, `skill.md`) |
| They shoot | On, off |
| Bombers | Off, or a formation of 1 to 5; escorts off or on (hidden for now, #283) |
| Their bomber | Mixed, or any of the enemy's bombers by name (hidden for now, #283) |
| Flak | Off, machine guns, cannon, heavy |
| Drones, ground targets | On, on |
| Damage | **Off** (can't be hurt), on |
| Supplies | **Unlimited** ammunition, bombs and fuel, or real |

The two bomber rows and the escorts are hidden while bombers are out of the game (#283), and a saved
setting brings none; they come back with the bombers (#248).

- **Start:** as a mission (south edge, 8,000 ft, heading north).
- **Enemies** appear about **2,000 u ahead** of you (about 10 s), fighters coming at you, bombers
  flying your way. Mixed picks each at random (`aircraft_roster.md`). They come back **5 s** after
  the last of them is gone, bombers and escorts too.
- **Flak:** a battery of four guns **2,500 u** north of the start; it comes back 5 s after the last
  gun is destroyed.
- **Can't be hurt:** hits still count but do nothing, and nothing collides with you. Flying into
  the ground or off the map still ends the flight. Its end screen's menu (`menus.md`) flies again,
  goes back to the training hangar, or opens Options, the main menu or Quit.
- **Base** (`base.md`): flying home lands you, and the runway, SOS and escort work as in
  Escalation. (#361, `bots_and_rules.md`: Training keeps today's runway and SOS whatever the slot's
  game rules say; its enemy aim and collisions come from the slot's game rules.)
- **Feedback** (top left): rounds fired, hits on planes and targets, accuracy; the last and best
  bomb miss from a ground target; enemies downed and how long the last lot took; hits you've
  taken. A rear gunner's rounds, hits and kills count with yours (owner, 2026-12-05, #246).
- **Nothing is earned or lost:** no points, no progress.

## Lessons (step 2, not built yet)

Four lessons in your nation's first plane (P-12E or Ar 65E, stock), listed on the training setup
with a tick once done. A box on screen shows the current step, with your own key bindings, and
ticks each off. Supplies are unlimited.

1. **Flying basics:** turn left and right; climb 1,000 ft and dive back; full throttle and idle;
   stall and recover; fly home.
2. **Gunnery:** hit a drone 10 times; hit a higher one (match its height); hit a crossing one (lead
   your shots).
3. **Bombing and strafing:** a bomb within 200 ft of a target (watch your shadow); strafe a target
   with 20 hits; ripple bombs across two targets.
4. **Combat:** shoot down a rookie fighter; then a bomber with gunners; then destroy two flak guns.
   Here you can be damaged, and being shot down restarts the step.

**Reward:** 500 points the first time you finish each lesson, per nation (up to 2,000 for the US and
2,000 for Germany). The step numbers are (start) values.

## Developer options

**F4** (bomb marker), **F5** (a gun burst), **F6** (a flak hit), **F7** (repair) and the number pad (one part at a time; 9 starts an engine fire) work here and not
in Escalation (owner, 2026-11-29).

`--training` flies the range at once; `--range name=value,...` sets choices over `settings.txt`
(the `training.*` names, e.g. `fighters=3,flak=mg`); `--menu training|upgrades` shows the setup
pages for screenshots.
