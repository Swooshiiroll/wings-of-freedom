# Kill feed

Multiplayer's list of who shot down whom, and how (#469). Settled with the owner on 2026-12-24, in
four rounds with mock-ups.

It's **multiplayer only**: singleplayer keeps its kill messages on the message bar.

## A row

In the play area's top right corner, under the frame rate if that shows.

| What happened | Row, left to right |
|---|---|
| **A kill** | the pilot's name, their plane, how, the plane shot down, its name |
| **Burned down** | the same, with all of the lost plane orange |
| **Shot down by flak** | a flak cannon, how, the plane, its pilot's name |
| **A collision** | the two planes nose to nose, each with its name, no words; what each lost is lit |
| **A crash** nobody caused | the pilot's name, their plane, an explosion |

- **How:** LEFT WING, RIGHT WING, TAIL, PILOT, ENGINE (ENGINES on a twin), FUEL TANK, BURNED DOWN.
  An enemy a player hurt that then flew into the ground says CRASHED. The part that was lost is lit
  red on the plane, at least two pixels of it.
- **Look** (the owner's pick, mock-up C, over a high-definition outline): solid shapes from above in
  the game's own art pixels, made from each plane's model (`core/kill_feed_art`). Rows are 15 pixels
  tall, a pixel apart, on a see-through dark strip. A plane is 0.49 pixels to the u, smaller only if it
  wouldn't fit the row.
- **Names:** a player or bot by their name (cut at 16 letters), an enemy by its plane without the
  maker, the escort as ESCORT. A bot flying on off its seat (`bots_and_rules.md`) counts as the escort
  here, as it does for the edge arrows.
- **Colours** as in the battle (#461): teammates green, the escort blue, enemies red (paler than their
  arrows, so a lost part shows on them). **Your own name and plane are white.**
- **A teamkill** is green on green, with nothing else marking it.

## Rules

- **Everyone's losses, both sides.**
- **3 rows at most, 5 seconds each** (`kFeedRows`, `kFeedRowS`). The newest is on top, and a fourth
  pushes the oldest out early.
- **When:** as the plane starts to fall. A player gliding with no engine may still get home, so theirs
  shows only if they crash, with what stopped the engine.
- **Who gets it:** an enemy goes to the player who did it the most damage, as its points do; a
  player's loss to the hit that sent them down (#423); the escort's to its last hit; a collision to
  the plane it ran into. Two planes that bring each other down are one row.
- **A crash** is also being lost outside the battle area, and to your own bomb.
- **Leaving the game** in the air shows nothing.
- **What it covers** (#475; owner, 2026-12-25: "Kill Feed shows over all", "All except on-screen alerts
  or messages"): it's drawn over the battle, name tags, the developer readout, and the edge arrows and
  "!"s, which don't move out of its way. The runway pop-up, the message strip and the opening's title
  are drawn over it. The third row comes down to the pop-up, whose backing is solid while it shows.
- **Hidden** under the scoreboard, a menu, the base's panel and the game's end; its rows still run out.
  It carries on while you watch a teammate.
- **The setting:** Options > Gameplay, Kill Feed: On (default) or Off (`kill_feed` in `settings.txt`).
  Off, the message bar announces kills as before.

## The message bar

With the feed on, it no longer says ENEMY DOWN. When your points go up it shows
**POINTS 1,240 + 120** for **2 seconds** (`kPointsSumS`), the new points in amber, then adds them up.
Points won meanwhile join the + number and start the time again. Its other messages (waves, the SOS,
FLAK GUN DESTROYED) stay as they are.

## How it works

- **The host** notices each loss once (`tell_losses`, `core/kill_feed`, run by `seats_tick`) and sends
  it as an event, `EventKind::PlaneLost`: which planes, how, and whether they collided. Both planes'
  types go with it, as a seat can be in another by the time it's shown. `kNetProtocol` 16.
- **Every player's game** builds its own rows from it (`feed_row`), and draws the picture again only
  when a row comes or goes (`game/feed_view`).
- **For a shot:** `--shot F --seats 4 --kill-feed N` fills it with sample rows, N from 1 to 4, and
  shows points being added up.

## Open questions

None.
