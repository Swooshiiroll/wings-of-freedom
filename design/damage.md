# Damage effects and engine fire

Agreed with the owner on 2026-11-29. The numbers are (start) values in `tuning.txt`
(`damage.fire_*`, `price.suppression`, `price.bottle`).

## Engine fire

- **Smoke** once a third of an engine's health is gone.
- **Catches** by chance (owner, 2026-11-30): a hit that first leaves a third or less of it
  (`fire_ignite_share`) has a **50%** chance (`fire_first_chance`), rolled once. A **destroyed**
  engine never catches: it's shot out. Each of a twin's engines catches by itself.
- **Burns** what was left at that point in about **20 s**. From **10 s** it spreads, damaging the
  fuselage (1.5/s), each wing (0.5/s) and the pilot (0.25/s). It burns until put out, even with the
  engine dead, so a fire ignored brings the plane down.
- **Falls:** an enemy whose engine burns out goes down ("PLANE BURNED DOWN").
- **Put out** by a dive of at least **75%** of the plane's dive limit, nose 10° or more down, held
  **3 s**; or by the extinguisher.
- **Re-igniting:** once put out, each further hit on that engine has a **30%** chance of lighting it
  again.
- **Training** with damage off: hits do no harm, so nothing catches.

## Extinguisher (F)

Fitted to every plane. Holding its key or button for 1 s puts out every burning engine (owner,
2026-12-09), so a stray press can't waste a bottle.

| | Uses a flight | Engine afterwards |
|---|---|---|
| Standard | 1 | **limp mode:** 35% of a healthy engine's power, whatever the damage: just enough to hold level for the rest of the flight |
| Upgrade **Fire suppression** (500) | 1 | unharmed by the extinguisher |
| Upgrade **Second bottle** (400, needs the first) | 2 | unharmed |

A press with no fire uses nothing.

## What you see

- The **ENG** light flashes.
- The message strip: `ENGINE FIRE! HOLD F: EXTINGUISHER (1)`, or `ENGINE FIRE! DIVE FAST TO PUT IT OUT`
  with none left. Then `FIRE OUT`, `FIRE BLOWN OUT` or `FIRE OUT: ENGINE IN LIMP MODE`.
- Flames and black smoke from the burning engine.

## Enemies

A burning enemy fighter, escorts too, breaks off and dives to blow it out, pulling up short of the
ground. Bombers hold their course and burn.

## Visual effects

The cockpit's own damage (cracked gauges, holes, the shot-down canopy) is in `dashboard.md`.

- **Ribbons:** smoke and fuel spray are hard pixels in two flat tones that thin out in a checker
  pattern fixed to the ground (owner, 2026-11-30), not see-through puffs. At your height a smoke
  ribbon is about 5 px wide at the plane, growing to about 13, and lasts 1.7 s; spray is thinner
  and shorter.
- **Fuel leak:** a faint spray at the first fuselage damage, thicker as it grows, until the tank is
  empty or the fuselage is destroyed. It comes from one side, apart from the engine's smoke.
- **Wings:** bullet holes from a quarter damage, more at half, torn pieces missing at three
  quarters (you see the ground through them), then the wing breaks off. Every plane; painted on the
  wing itself, so the marks stay put in any attitude.
- **Engine:** smoke once a third is gone, thicker as it worsens, black below a third. A twin's
  engines each smoke and burn by themselves.
- **Fire:** painted on the plane itself, so it follows every attitude and size and is never drawn
  over planes above (owner, 2026-11-30). Flames flicker on the burning engine and the skin
  behind it (4 frames, 12 a second), with tongues licking past the edges. They creep back as it
  burns: further at 3 s and 6 s, to the cockpit at 10 s (a twin's back across the wing). Out, it
  leaves scorch as far as it reached until the plane is repaired. Looks only.

## Collisions

A plane broken in a mid-air collision loses **the part nearest the other plane** and falls by that
part's rule (`crash_sites.md`, owner 2026-12-03): a wing spins, the tail flips, the cockpit kills
the pilot, the fuselage breaks behind the wing (the tail goes, so it flips). A destroyed engine
alone keeps the engine rules: you glide, an enemy with no engine left falls, a twin with one left
flies on. It then crashes and leaves a wreck; the loss message stays COLLISION.

## Open question

From the usual starting height (160 u, 8,000 ft), the dive that blows a fire out costs about
150 u for the first fighters, 200 u for the P-26A and 280 to 310 u for the P-36A and Bf 109B,
pull-out included. So down low, and always in the fastest fighters at that height, the
extinguisher is the only way. 65% held 2 s would cost 95, 130, 190 and 175 u.
