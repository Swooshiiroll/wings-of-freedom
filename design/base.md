# Base visits, the runway and SOS (Escalation)

Issue #86; owner, 2026-11-29. Flying home no longer ends an Escalation run: you land, get serviced
and take off again. The runway closing for a while, and the SOS with its escort, are what make
going home a choice. Numbers are (start) values in `tuning.txt` (`base.*`, `score.*`).

## Landing and taking off

- Crossing the south edge (not while going down) **lands you**. The battle is **paused** while you
  are at base.
- **Full service, automatically:** fuel, plane and pilot, ammunition, bombs and extinguisher.
- A **panel** over the paused battle shows the sortie's report, then:
  - **Take off**;
  - **Shop:** the fitting screen for the plane you're flying (`hangar_parts.md`, #262; no changing
    planes). Two presses buy and fit (#414);
  - **Stand down:** ends the run, with a summary. Death ends it too.
- **Take off:** just north of the south edge (**300 u**), heading north at **8,000 ft**, the battle
  as you left it (rounds and bombs in the air are gone). It starts live: the run's opening
  (`flight.md`, A run's opening) plays only when a run starts, not at a take-off (#233).

## Points

- **Banked at every landing**; the sortie then starts from zero. Dying (or leaving the area) loses
  only what you earned since.
- A **damage tier**, by the share of your hit points lost, plane and pilot together. What your
  **own bombs** did, and any fire they started, is left out (owner, 2026-12-01): it earns no tier
  and doesn't cost Untouchable.

| Damage | Tier | Bonus |
|---|---|---|
| none | Untouchable | +50% |
| under 20% | Just a Scratch | +10% |
| under 40% | Battle Torn | +25% |
| under 60% | Shot to Pieces | +50% |
| 60% or more | Beyond Repair | +100% |

- Plus **+10%** for each wave that arrived since you took off.
- The run summary shows kills over all sorties, what the last one lost, your landings and the total
  banked.
- Quitting or restarting a run keeps what's banked and loses the rest.

## The runway

(#361: in singleplayer the runway and the SOS become game rules on the save slot's Rules page,
with what's written here as their defaults; `bots_and_rules.md`.)

- Open at the start of a run. After each take-off it is **closed for 2 minutes**.
- Each enemy bomber reaching your base adds **30 s**, only while it is already closed.
- While it is closed, flying **toward** the south edge within **20 s** of it shows
  **RUNWAY CLOSED - mm:ss** on the message strip, with the SOS key while there's an SOS to call.
- Crossing while closed, the plane **turns itself back north**; your turn and dive/climb keys do
  nothing until it has.
- **Dashboard:** a timer dial the size of the tachometer and opposite it, between the targeting
  dial and the altimeter (its needle sweeps down the closed time), and a lamp between the two:
  **green** open, **yellow** closed with an SOS to call, **red** closed with it used. Cockpit damage
  can crack the dial, not the lamp (which breaks only when you're shot down).

## SOS

**Called by holding its key or button for 1 s** (owner, 2026-12-09): it can be called only once a
sortie, so a stray press does nothing.

- Key **P** (Options, Controls), only while the runway is closed, **once per wave** (it recharges
  as the next wave arrives).
- Opens the runway at once and calls an escort, which arrives after **20 s**.
- The runway stays open until you land. That landing is an **SOS landing**: full service, **half**
  the sortie's points (after bonuses) banked, **no shop**; Take off or Stand down.

## The escort

- **Four fighters** two steps above yours in your nation's line, the line's last past its end
  (`aircraft_roster.md`; with today's three planes, always the third), as skilled as the current
  wave's enemies, flying in from the south. They can be shot down.
- Enemy fighters go for whoever is nearer, you or an escort; bomber gunners and flak shoot at
  either.
- They **can't hurt you**, you can't hurt them (rounds and blasts pass), and you can't collide.
- They keep station **20 u** above you (owner, 2026-12-02, #198), above the height at which
  pilots evade you, so they don't break away from you while forming up.
- Their kills pay **half**, outside your chain and your "shot down" tally.
- They cover you until you land. Land before they arrive and they meet you at take-off. After an
  SOS landing they stay **30 s** past take-off, then head home.
- Blue edge arrows (owner, 2026-12-23, #461; they were green), each a "!" with its height when it's
  within half a screen of your view (#466; `multiplayer.md`, Edge arrows). The targeting gauge
  never locks them.

## Training

Landing, the runway, push-back, SOS and escort all work on the range. There are no waves, so the SOS
recharges at each take-off. The panel offers **Take off** or **Leave training**; nothing is banked
or bought.

## For co-op later

The runway, SOS and escort are in the world (`core/base.*`), driven by input commands. Today they
follow the first player. Co-op (`multiplayer.md`, owner, 2026-12-12) keeps **one runway and one SOS
for the team**: it closes after anyone's take-off from a landing, any player can call the SOS,
everyone who lands while it's open gets an SOS landing, and the escort covers everyone. The battle
doesn't pause at base there; you get 30 s.

## Open questions

- Should the SOS-opened runway close again if you stay out for a long time? Today it waits, and the
  landing counts as an SOS landing however late.
- The dashboard's design file (PSD) doesn't have the timer dial and lamp yet. Add them before
  reconverting it, or `layout.txt` loses them (`tools/dashboard-art/runway.ps1` draws the parts).
