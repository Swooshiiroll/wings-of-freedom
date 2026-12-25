# Design docs

One file per big feature: `design/<feature>.md`, written from the design question rounds and
confirmed by the owner before any code (see CLAUDE.md, "Designing a feature first").
`planes/<id>.md` is different: one per plane, the researched specs of the real aircraft with their
sources, and how they differ from the game's stats (written by `wof-plane`, see CLAUDE.md,
Specialist agents). The reference images and drawings stay out of the repo.

Each doc has: purpose, rules and numbers, interactions, UI, edge cases, scope, acceptance, and an
**Open questions** section. Small features get their spec in the issue instead.

`base.md`: base visits, the runway and SOS in Escalation.
`map_layout.md`: map layouts: what is where, designed or generated, drawn from an annotated map (#201).
`sound.md`: sound and music, all synthesized by code, and how the owner listens (#209).
`sound_blasts.md`: the sound of bombs, crashes, flak, dying engines and wounds (#409, #410).
`bomb_effects.md`: the bomb model, its blast and its crater, in the game's pixel style (#220).
`aircraft_roster.md`: the long tree of notable planes for the US, Germany and the UK, 1931 to 1945 (#242).
`launcher.md`: the launcher: versions side by side in a game directory, release notes, updates, installers (#257).
`saves.md`: save slots in the game directory, stamped with the version that wrote them (#257).
`crash_sites.md`: the wreck, fire and smoke a crash leaves, collisions that fall, the death-screen wait (#236).
`controller.md`: controller support: pads in flight and every menu, pad prompts, the Controller page, a pad keyboard, rumble, the launcher (#307).
`multiplayer.md`: multiplayer: Co-op Escalation, Versus free-for-all and Squadrons, up to 8 players, the host running the battle, multiplayer saves, chat (#336).
`bots_and_rules.md`: AI teammates and the GAME RULES page, the lobby's and each save slot's (#361; Red-Settings removed, #389).
`skill.md`: how well AI pilots shoot, fly and choose, on one ladder of ten levels (#432).
`coop_saves.md`: co-op saves the host keeps, their rules fixed after the first battle, each player's data file in them, Banks Individual and Shared (#361, owner 2026-12-15).
`kill_feed.md`: multiplayer's kill feed, who shot down whom and how, and points adding up on the message bar (#469, owner 2026-12-24).
