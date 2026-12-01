# tools: scripts and art converters

Rules for this directory, on top of the root CLAUDE.md.

- **Dashboard PSDs are the owner's art.** `dashboard-art/convert.ps1` turns a PSD the owner hands
  over into `assets/dashboard/` (or `-To dashboard_jet`). Run it; never edit the PSD, and never
  hand-edit the PNGs it makes: a fix to the art goes back to the owner.
- **`damage-art/make.ps1` draws the cockpit damage art** into `assets/damage/` (flat colours, our
  own art). Don't run it over art the owner has repainted; their versions go in `custom/damage/`
  beside the game, which updates leave alone.
- **`ci-scope.sh` decides whether CI runs the unit tests** (only when a system or object changed).
  Anything under `tools/` counts as one, so a change here runs the full tests.
