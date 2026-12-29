# The aircraft roster

Written from the owner's four design rounds (2026-12-04). Issue: #242 (this doc). It extends
`aircraft_tree.md` (three planes a nation) to a long line of notable planes and sub-versions for the
US, Germany and the UK. Numbers marked **(start)** are tuning values.

## Purpose

The tree is three planes a nation, so a run of play reaches its end in a few hours, and the war's
real fighters (the Bf 109E to G, the Fw 190, the Spitfire marks, the P-40, P-47 and P-51) are all
missing. The owner wants the notable planes in, **sub-versions included**, from the early 1930s
biplanes to the last piston fighters of 1945, with Britain as a third nation.

## Scope

- **In:** the US, Germany and the UK; 1931 to 1945; piston types; a line of 12 fighters a nation to
  start, then a bomber line of about 6 a nation; open-by-points unlocking; the hangar in pages by
  era; the enemy climbing its own line; a random enemy nation.
- **Out for now:**
  - **Jets and the Me 163 rocket plane** (Me 262, He 162, Meteor, P-59, F-80, F-86): they are 2 to 3
    times faster, so the scale and the map must grow first (`planes.md`, Open questions). They
    come with the Korea era.
  - **Italy and the USSR** (v0.3, `planes.md`). Japan has its line now: `japan.md`.
  - **Flying the bombers** (the enemy's raiders only).
- **Not changed:** how a plane flies, its upgrades (`aircraft_tree.md`), damage, the base
  (`base.md`), the secret planes (the F-22A and the XF-77 Starling, `aircraft_tree.md`).

## The lines

Each nation has **one long line**, in order of the year the plane entered service. You start in
step 1. A plane is its own step when it is a **notable sub-version**; all other sub-versions are
**upgrades** on a plane, as the P-36C's engine and guns are today.

**A sub-version is notable (its own plane) when any of these holds:**
- a **big armament change** (machine guns to cannon: Bf 109E-1 to E-3, Hurricane I to IIc; a new
  gun fit: P-40B to P-40E's six .50s);
- a **big engine or speed jump** (Spitfire I to Vb to IX, Bf 109F to G, P-51A to B);
- an **airframe change you can see** (the P-51D's bubble canopy, the Fw 190D's long nose);
- a **famous version**, even if the change is small (Spitfire IX, Fw 190A-8, Bf 109G-6).

Heavy and twin-engined fighters, ground attackers and fighter-bombers, and Navy types are in the
line too, mixed in by date.

| # | US | Germany | UK |
|---|---|---|---|
| 1 | Boeing P-12E (1931) | Arado Ar 65E (1933) | Hawker Fury I (1931) |
| 2 | Boeing P-26A (1934) | Heinkel He 51B (1935) | Gloster Gauntlet II (1936) |
| 3 | Curtiss P-36A (1938) | Messerschmitt Bf 109B (1937) | Gloster Gladiator I (1937) |
| 4 | Curtiss P-40B (1940) | Bf 109E-3 (1939) | Hawker Hurricane I (1938) |
| 5 | Curtiss P-40E (1941) | Bf 110C (1940), twin | Supermarine Spitfire I (1939) |
| 6 | Grumman F4F-4 (1942), Navy | Bf 109F-4 (1941) | Bristol Beaufighter I (1940), twin |
| 7 | Lockheed P-38F (1942), twin | Focke-Wulf Fw 190A-3 (1942) | Hurricane IIc (1941) |
| 8 | Republic P-47D (1943) | Junkers Ju 87D (1942), attack | Spitfire Vb (1941) |
| 9 | Grumman F6F-3 (1943), Navy | Bf 109G-6 (1943) | Hawker Typhoon Ib (1942), attack |
| 10 | North American P-51B (1943) | Fw 190F-8 (1943), attack | Spitfire IX (1942) |
| 11 | Vought F4U-1D (1944), Navy | Fw 190A-8 (1944) | de Havilland Mosquito FB.VI (1943), twin |
| 12 | North American P-51D (1944) | Fw 190D-9 (1944) | Hawker Tempest V (1944) |

- **Steps 1 to 3 of the US and Germany are today's tree** (`aircraft_tree.md`), already built.
- **Dates and variants are from memory.** Each plane is researched with sources
  (`design/planes/<id>.md`, the `wof-plane` flow in CLAUDE.md) before it is built, and the owner
  approves the reference and every stat then. A variant may move or change at that point.
- **Reserve list** (candidates for later, not in the first 12): P-61 Black Widow, P-39, P-63, F8F
  Bearcat, Me 410, Bf 109K-4 and the other Bf 109 and Fw 190 marks, Defiant, Whirlwind, Seafire,
  Sea Hurricane, Firefly, and each family's other sub-versions.
- **Attack planes** (Ju 87D, Fw 190F-8, Typhoon Ib) fly like fighters, slow or not, with a bomb or
  rocket load as their strength; the Ju 87D, a dive bomber, is one of them (owner, 2026-12-04).
- **Navy types** are in the line with the Army's (owner, 2026-12-04). Naval missions may come
  later.

## Unlocking and prices

- **Open by points** (owner, 2026-12-04): any plane is open to buy once you have banked its price.
  Today's "own the one before" rule goes. Planes already owned stay owned.
- **Prices (start):** the line sets the price, not the order you buy in. Step 2 stays 3,000 and step
  3 stays 8,000; from step 4 it is step 3's price times **1.3** (`price.step_growth`) for each
  further step, rounded to the nearest 500 (about 10,500 at step 4 to about 85,000 at step 12). A
  formula, so a longer line needs no table.
- Choosing a plane you own makes it the one you fly; buying and resetting still take two presses;
  **Reset progress** erases the nation shown, not the others (`aircraft_tree.md`).

## The hangar: pages by era

The plane list is split into **pages by the year the plane entered service** (owner, 2026-12-04):
**1931-39, 1940-42 and 1943-45**, the chosen plane's upgrades beside the page. There is a **nation
tab** for each of the US, Germany and the UK (`menus.md`). Page sizes differ by nation (the UK's
first page is five planes, its last two).

- **A page tab row under the nation tabs** (owner, 2026-12-04): up and down move between the nation
  row, the page row and the list; left and right on a tab row flip it; the mouse clicks a tab. The
  screen opens on the page of the plane you fly.
- **Pages with no planes yet are hidden** (owner, 2026-12-04); with only one page the row isn't
  shown.

## The enemy

- **Enemy planes climb their own nation's line by wave number**, whatever you fly (today's rule,
  extended): early waves bring its early planes, later waves its later ones, mixed between the two
  nearest steps. `wave.tier_every` was set to 4 for three steps, and is 3 (start) since the lines grew (#246).
- **Escalation's enemy nation: random from the other side** (owner, 2026-12-04). A US or UK pilot
  meets Germany, or Japan since it flies (`japan.md`; the owner's confirmation pending); an Axis pilot
  meets the US or the UK, picked at random when a
  run starts and kept for that run. This follows the Allies against the Axis (`planes.md`).
  **Missions** (later) set their own enemy; only Escalation is in scope now (owner).
- **A pilot sees planes of any year**, as before: a P-51D can meet an Ar 65 in wave 1. Matching the
  enemy to your plane's year was offered and not chosen.

## Bombers

- **A bomber line matched to the fighters, about 6 a nation to start**, spread over the years.
  They are the enemy's raiders and climb with the waves, as the early and later bombers do today
  (`flight.md`, Bombers; every 3rd wave).
- **Starting lists** (each confirmed with sources when it is built): US B-6A, B-10B, B-17E,
  B-24D, B-25C, B-17G; Germany Do 23G, He 111B-2, Ju 88A, He 111H, Do 217, Ju 88C; **the UK**
  (owner, 2026-12-04) Handley Page Heyford (1933), Bristol Blenheim I, Handley Page Hampden,
  Vickers Wellington, Handley Page Halifax and Avro Lancaster. The B-6A, B-10B, Do 23G and
  He 111B-2 are built.
- **Built after the fighters** (owner, 2026-12-04). Flying them stays out of scope.

## The SOS escort and the training range

- **SOS escort** (owner, 2026-12-04): four fighters of your nation, **two steps above yours** in
  its line; flying step 11 or 12, they fly the last one (step 12). Today they fly the tree's last
  step.
- **Training's enemy plane** (owner, 2026-12-04): **Their plane** offers **Mixed** (default,
  random from the whole line) or **any plane of the enemy nation's line by name**, where today it
  offers one of their three.
- **Training's enemy nation:** a new **Their nation** row (owner, 2026-12-04), shown only to a
  German pilot once the UK is in: the US, the UK or Mixed. Since Japan flies, an Allied pilot has it
  too: Germany, Japan or Mixed (the owner's confirmation pending). (Today the enemy is simply the other nation from your plane: `training.md`.)
- **Training's bombers** (owner, 2026-12-04; hidden while bombers are out, #283): a **Their bomber** row, like the fighters': **Mixed**
  (default) or any of that nation's bombers by name. (Today skill picks the early or the later
  type.)

## Interactions

What assumes three steps today, and changes:

- **`kTreeSteps` and `FighterTree`** (`core/planes.hpp`): the tree becomes a per-nation list, so
  adding a plane is data, not a new constant. Used by the hangar's rows (`core/hangar.cpp`), prices
  and unlocking (`core/progress.cpp`: `valid_step`, `plane_price`, `plane_state`, `upgrade_state`),
  the enemy tiers (`core/waves.cpp`, `enemy_steps`), the SOS escort (`core/base.cpp`) and the
  training range (`core/training.cpp`, its setup page and `training.*` settings).
- **`progress.txt`** is keyed by plane id, so old files stay valid. A step that is no longer in a
  line is ignored; new planes read as not owned. The version of the file moves if its layout does.
- **The UK:** `Nation::UK` exists. It needs a hangar tab, its planes' colour schemes (no markings;
  each nation's planes have their own colours), its bomber line, and an Escalation run that picks a
  random enemy.
- **Upgrades:** each plane keeps its rows. A plane that came with an upgrade already counts it as
  **Factory**, as the P-36A's flaps do (a P-40E's six .50s, a Spitfire's flaps).
- **Weapons and calibres:** `Calibre` has rifle (.30 and .303), heavy (.50 and 13 mm) and 20 mm
  cannon; check each plane against it, and the heavy-weapon list (bombs, rockets) when specifying
  it (the Typhoon's and P-47D's rockets, the attackers' bombs).
- **Twin-engined fighters** (Bf 110, P-38, Beaufighter, Mosquito) use the two-engine rules the
  bombers have (damage per engine, limp mode on one).
- **Saved data and co-op:** nothing new; nothing may assume one nation or one tree.

## Built in phases

1. **Groundwork** (#245): the mechanics, with the planes that exist (see below).
2. **The UK arrives** (#250, built 2026-12-04): its 1930s fighters (Fury I, Gauntlet II,
   Gladiator I, Hurricane I, Spitfire I), the Heyford and the Blenheim I so that UK waves have
   raids from the start, and UK flak and bombs.
3. **Fighters 1940-42** for all three nations (#246, built 2026-12-05; its spec below).
4. **Fighters 1943-45** (#247; its spec below).
5. **Bombers**, the rest of the six a nation.

Each fighter and bomber is built by the two-dispatch `wof-plane` flow (research and a reference
drawing, the owner approves the stats, then the model), then `wof-sound`'s engine from v0.3. Each
phase is its own issue.

## Phase 1: the groundwork

Settled with the owner on 2026-12-04 (two rounds).

- **Lines as data:** each nation's fighter line is a list, so adding a plane adds data. The US and
  Germany keep their three; **the UK's line is empty until phase 2, so its tab and its being an
  enemy stay hidden.**
- **Hangar:** the page row and hidden empty pages (above): with three planes each, today's screen
  looks as it does now.
- **Open by points** and the price formula (above).
- **Escalation's enemy** picked at random from the playable nations of the other side (today
  always Germany, or the US).
- **SOS escort** two steps above yours, the last step past the end.
- **Training:** the three rows above.
- **Saved files:** `progress.txt` is keyed by plane id, so old files read unchanged (owned planes
  kept, unknown ids ignored). `settings.txt` gains `uk` for the nation and the new training keys;
  an old `training.*` plane choice that no longer reads falls back to the default.
- **Enemy tiers** keep `wave.tier_every` until the lines are longer.

## Phase 3: the fighters of 1940-42

Settled with the owner on 2026-12-04 (four rounds), after the UK arrived (#253). Issue #246.

- **The planes (12):** US P-40B, P-40E, F4F-4 (Navy), P-38F (twin); Germany Bf 109E-3, Bf 110C
  (twin), Bf 109F-4, Fw 190A-3, Ju 87D (attack); UK Beaufighter I (twin), Hurricane IIc, Spitfire
  Vb (the table's steps 4-7, 4-8 and 6-8). The lines become 7, 8 and 8 long, and each nation's
  plane screen shows the 1931-39 and 1940-42 page row. Variants may move with the research.
- **Approvals as the UK's:** all twelve researched and drawn first, one approval page, then the
  models in batches.
- **Paint: plain** (owner, 2026-12-08, #289, the paint review: every fighter plain): each plane's
  period colours, **no ID marks** (`paint_jobs.md`); since #294 its real national insignia and
  spinner too (`insignia.md`). Before #289: its period colours plus its nation's real ID marks, **Germany** a yellow nose and rudder (its 1940-41
  ID marks), **the US** white nose and tail bands (its 1943 marks, used early), **the UK** its
  fuselage rings, picked from pictures of each plane with and without its marks, beside the other
  side's planes over the farmland.
- **Your rear gunner** (the Bf 110C and Ju 87D): **an upgrade** (owner, 2026-12-04): its own
  **REAR GUNNER** part on the fitting screen (`hangar_parts.md`, #262), shown only on planes that carried
  one, at **its own price** (a tuning value, starting at the guns upgrade's). Without it the rear gun
  stays silent. Bought, it fires on its own like a bomber's dorsal gunner (`flight.md`, Bombers): its
  arc behind, short bursts, wounds and knock-out, its share of hits from behind. It aims at a
  **fixed middling** skill whatever the enemy-aim setting or wave, and **its kills are yours**, with
  their points.
- **Dive brakes** (the Ju 87D, and later any plane that had them): see `flight.md`, Maneuver.
- **Enemy pace:** the enemy climbs its line **every 3 waves** (was 4), now the lines are long.
- **Navy planes** (the F4F-4) fly from the same land base until naval missions.
- **Twins you fly** (P-38F, Bf 110C, Beaufighter): one engine out halves the power, as on the
  bombers; the panel shows both engines' tach and oil needles.
- **Not in this:** sound, the 1943-45 fighters (#247), the bombers (#248), naval missions.

## Phase 4: the fighters of 1943-45

Settled with the owner on 2026-12-05 (three rounds), after phase 3 merged (#256). Issue #247.

- **The planes (13):** US P-47D, F6F-3 (Navy), P-51B, F4U-1D (Navy), P-51D; Germany Bf 109G-6,
  Fw 190F-8 (attack), Fw 190A-8, Fw 190D-9; UK Typhoon Ib (attack), Spitfire IX, Mosquito FB.VI
  (twin), Tempest V (the table's steps 8-12, 9-12 and 9-12). Every line becomes 12 long and every
  nation's plane screen shows its 1943-45 page. The Typhoon Ib and Spitfire IX are 1942 planes, so
  they join the UK's 1940-42 page. Variants may move with the research.
- **Approvals as phase 3's:** all thirteen researched and drawn first, one approval page, then the
  models in parallel batches by nation.
- **Rockets later** (owner, 2026-12-05): they get their own issue (#260), designed after this
  phase. These planes get guns and bombs only for now; their research records each one's real
  rocket fit.
- **Paint: plain** (owner, 2026-12-08, #289: every fighter plain; `paint_jobs.md`). Before that,
  pictures of each plane with the **1940-42 ID marks**, with **its own period's real marks**
  (researched: e.g. the Reich Defence bands, invasion stripes, the RAF's Sky band and spinner, the
  Typhoon's underwing stripes), and **plain**; the owner picked per batch. Never national
  insignia.
- **Enemy attack planes** (owner, 2026-12-05): the Fw 190F-8 and Typhoon Ib make base runs like the
  Ju 87D, **each at its own researched attack height** (`flight.md`, Enemy attack planes), set at
  the approval.
- **The ceiling** rises to 65,000 ft for every plane, each plane's climb fading at its real ceiling
  (#259, built first in its own PR). Each new plane's service ceiling is researched, and the
  approval page carries every plane's ceiling pick.
- **Enemy pace:** stays every 3 waves; the last step first comes at wave 34.
- **As phase 3:** Navy planes fly from the land base; the Mosquito uses the two-engine rules, with
  a hit size by area set at approval; dive brakes on any plane that had them; guns past four as
  entries with barrels; a 30 mm calibre only if a standard fit or an upgrade needs it.
- **Not in this:** rockets (#260), the bombers (#248), sound (#210), naval missions, jets.

## Acceptance

- The owner confirms this doc, then the first phase's spec.
- **Tests:** the tree is a list per nation and every PlaneId in it exists once; `progress.txt` of
  the old format reads back (owned planes kept, unknown ids ignored); unlocking by points: any
  plane is open at its price, a bought plane stays; prices follow the formula; the pages split the
  line by year; enemy tiers use the enemy's line at each wave; the random enemy nation is one of
  the other side's nations and is repeatable from the run's seed; the SOS escort flies two
  steps above yours, the last step from 11 up; training's **Their plane** offers every plane of the
  enemy's line, **Their nation** offers the US and UK to a German pilot only, and **Their bomber**
  offers every bomber of that nation or Mixed.
- **Looked at:** the hangar pages for each nation at the three zooms.

## Open questions

- **The price curve and the enemy tier pacing** are start values to tune by playtest
  (`price.step_growth`, `wave.tier_every`).
- **Naval missions** may be planned later (owner, 2026-12-04); nothing is designed.
- **Jets and the Korea era:** the Me 262, Meteor, P-59, F-80 and F-86 and the scale and map they
  need (`planes.md`). To be discussed at a later date (owner).
