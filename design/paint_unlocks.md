# Paint looks: earned in the plane (#290)

Agreed with the owner on 2026-12-08 and 2026-12-09 (issue #290 and its comments; the menus around
it are #310, `menus.md`). Every fighter flies **plain** by default (#289); its other paint jobs are
**achievements**, unlocked by flying that plane.

## The looks

- **Three looks per fighter:** **Plain** (the factory finish, always owned), an **Ace** look
  (called **Experte** on German planes) and a **Tour Complete** look. For the US, Germany
  and the UK the owner picked them plane by plane: `WingsOfFreedom-references\paint\unlocks\final-290.md` ("Final v2"), with the log in
  `decisions-290.md` beside it. Each line's looks, their colours, marks and sources are in
  `design/looks/us.md`, `de.md` and `uk.md`. **Japan's** 24 (`design/looks/jp.md`) were picked by the
  contributor's reviewer, 2026-12-22; the owner's confirmation is pending.
- **Real insignia and spinners:** each look wears its year's and its air force's national
  insignia (#294, `insignia.md`; foreign looks their own air force's), and its scheme's real
  spinner colours.
- **Paint only:** a look never changes a plane's shape, hits or how it flies.
- **Who wears them:** only your plane. Enemies and escorts always fly plain. The bombers and the
  secret planes have no other looks.
- **Wrecks** keep the look's paint, still without insignia (owner, 2026-12-09).
- **Code:** `core/look.hpp` (`Look`, `look_info`), `airframe_model` and `plane_model` by look
  (`core/fighter.hpp`), one file per line (`core/looks_us.inc`, `looks_de.inc`, `looks_uk.inc`,
  `looks_jp.inc`).
  The sprites are baked per look. `--look plain|ace|tour` paints your plane in shots and sheets.

## Goals

The numbers come from the plane's **rank**, its step in its line (1 to 12; owner, 2026-12-08):

| Look | Goal |
|---|---|
| Ace (Experte) | shoot down **5 + rank** planes in **one sortie**, flying that plane |
| Tour Complete | **clear wave 4 + rank** in **one Escalation run**, flying that plane |

- **Kills count planes only:** fighters, bombers and attack planes. Flak guns and drones don't.
- **A sortie** runs from take-off until you land at base or go down. Landing to rearm starts a
  new one.
- **A wave is cleared** when its last enemy is down (the next wave waits for that).
- **Only the campaign counts,** and multiplayer games (`multiplayer.md`). Training never unlocks
  anything.
- **Game rules** (#361, `bots_and_rules.md`): under any game rules, in singleplayer and multiplayer
  alike (owner, 2026-12-18, #389: Red-Settings, which needed default or harder rules and showed
  easier choices red, was removed).
- **Bests:** each plane's best kills in one sortie and best wave cleared are kept (Reset
  progress keeps them), for the later Achievements page to show against the goals.

## When a look unlocks

- **At once, mid-flight.** The message strip says:
  - `ACE ACHIEVED - <LOOK> UNLOCKED`
  - `EXPERTE ACHIEVED - <LOOK> UNLOCKED` (German planes)
  - `TOUR COMPLETE - <LOOK> UNLOCKED`
- **The end screen** lists the run's unlocks the same way, each on two lines (`ACE ACHIEVED -` over
  `<LOOK> UNLOCKED`), in the one end window with the menu (`menus.md`, #348). If the stats are taller
  than the room above the menu (112 px at the smallest view, 480x270), the blank lines between blocks
  go one at a time, and only if that isn't enough each notice goes on one line. A run can unlock two
  looks at most (a plane's Ace and Tour): at the smallest view, on a saved game that didn't end at base
  (the NOT HOME row and the nation's points row), that is 6 px more than the room, and the window runs
  4 px off the top of the screen, hidden by its padding, rather than under the menu.
- **It's saved at once,** so it stays unlocked even if the run ends badly.

## The Hangar (#310)

The Singleplayer Menu's **Hangar** shows off the save's planes. It is the only place paint is
chosen (the fitting screen has no Paint part).

- **The planes:** a menu-style list of the planes you own, by nation (the plane screen's nation
  tab), the highlighted one drawn in its fitted look from the side and from above (nose up), side
  by side at one scale (owner, 2026-12-11, after the pre.97 test). Scrolling jumps only
  between owned planes.
- **Its looks:** selecting a plane moves to its looks. Plain, then the Ace (Experte) look and the
  Tour Complete look once earned, each with its name and year.
  - An unlocked look is shown on the plane's views as you scroll to it. Selecting it equips it for the
    save, for that plane.
  - **A locked look isn't shown** (owner, 2026-12-10, from the pre.97 test; it used to be greyed
    out with its goal and your best, e.g. `6 KILLS IN ONE SORTIE - BEST 3`). Earning one still says
    so in flight.
- **No parts here:** fits stay on the fitting screen.

## Training (#310)

Training sits inside a save. It offers only the planes you own there, their bought fits and their
unlocked looks. The secret planes, once unlocked by their codes, can still be practised there
(owner, 2026-12-10). What you choose in Training doesn't change the save, and it earns, loses and
unlocks nothing.

## Saved

Per plane, in the save slot (`saves.md`; `progress.txt` format 3):
- `<plane>.looks`: the unlocked looks (`ace`, `tour`);
- `<plane>.look`: the fitted look (plain when missing);
- `<plane>.best_kills`: the best kills in one sortie;
- `<plane>.best_wave`: the best wave cleared.

A new save, and a save from before format 3, has only Plain. **Reset progress** keeps a nation's
looks and bests: they're achievements (owner, 2026-12-10); its planes must be bought again to wear
them.

## Later

- **Achievements page:** a page listing every achievement, earned or not (its own issue).

## Acceptance

- A new save offers only Plain.
- Killing 5 + rank in one sortie, or clearing wave 4 + rank, unlocks the right look mid-flight,
  with its strip message, kept in that save only. A landing starts the sortie count over.
- Training never unlocks, and offers only the save's unlocked looks, owned planes and bought fits.
- Enemies stay plain. A fitted look shows on your plane's sprites and its wreck.
- The Hangar steps only through owned planes, and shows only the looks earned.

## Open questions

None at the time of writing.
