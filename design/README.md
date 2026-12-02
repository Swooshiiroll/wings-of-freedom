# Design docs

One file per big feature: `design/<feature>.md`, written from the design question rounds and
confirmed by the owner before any code (see CLAUDE.md, "Designing a feature first").
`planes/<id>.md` is different: one per plane, the researched specs of the real aircraft with their
sources, and how they differ from the game's stats (written by `wof-plane`, see CLAUDE.md,
Specialist agents). The reference images and drawings stay out of the repo.

Each doc has: purpose, rules and numbers, interactions, UI, edge cases, scope, acceptance, and an
**Open questions** section. Small features get their spec in the issue instead.

`sound.md`: sound and music, all synthesized by code, and how the owner listens (#209).

`base.md`: base visits, the runway and SOS in Escalation.
`map_layout.md`: map layouts: what is where, designed or generated, drawn from an annotated map (#201).
