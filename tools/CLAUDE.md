# tools: scripts and art converters

Rules for this directory, on top of the root CLAUDE.md. `plane-ref/` arrives with #182; the rest
is on main.

- **Dashboard PSDs are the owner's art.** `dashboard-art/convert.ps1` turns a PSD the owner hands
  over into `assets/dashboard/` (or `-To dashboard_jet`). Run it; never edit the PSD, and never
  hand-edit the PNGs it makes: a fix to the art goes back to the owner. The exception is the
  script-drawn parts below.
- **`dashboard-art/lamps.ps1`, `runway.ps1` and `altimeter.ps1` draw our own dashboard art:** the
  status lamps, the SOS bulb, the weapons box (#228: the box, a drum, a name's sample, and the heavy
  weapons' 7x7, 3x3 and 3x7 lamps), the runway timer dial, a broken-bar overlay in
  `assets/damage/`, and the altimeter's third needle and its imperial 0-9 face (the owner asked for
  that one layer to be redrawn, #259).
  `wof-dashboard` sets their layout (which parts, sizes, places in `assets/dashboard/layout.txt`)
  and `wof-texture` draws how they look (owner, #177). The same layers must go into the owner's
  `pixel-dashboard.psd` before it is reconverted, or the converter's `layout.txt` drops them, so
  say so whenever one is added or resized.
- **`dashboard-art/starling_panel.py` draws the XF-77 Starling's own panel** into
  `assets/dashboard_starling/` (`design/starling_panel.md`): our own art, drawn in Python/Pillow
  until or unless the owner paints a PSD for it; files of the same names in
  `custom/dashboard_starling/` take their place beside the game.
- **`damage-art/make.ps1` draws the cockpit damage art** into `assets/damage/` (flat colours, our
  own art). Don't run it over art the owner has repainted; their versions go in `custom/damage/`
  beside the game, which updates leave alone.
- **`icon/make.ps1` draws the app icon** into `assets/icon/` (our own art, #249). Change its maps
  and run it again; don't hand-edit the PNGs or the `.ico`.
- **`plane-ref/draw.ps1` draws a plane's reference drawing** from a plain-text reference, in the
  layout of the game's `--model-views`. `-Overlay` lays a model's views over it. Its reference
  files and images live in `../WingsOfFreedom-references/<id>/` and are never committed
  (`wof-plane`, "A new or redone plane").
- **`fit-data/gen.pl` writes the researched fits** (#267): every built fighter's engine, guns, fuel,
  bombs and flaps ladders in `src/core/fit_data.cpp`, between its `BEGIN GENERATED` and
  `END GENERATED` lines: each fit's name, year and note from `design/ladders/<id>.md` (the
  owner-approved research) and its numbers from `design/fit_figures.md`. Each ladder's "Armour by
  zone" section (#315) gives its armour fits by zone, their weights and the plane's gross weight;
  the script dies on a table the game can't take (a zone without NONE, a kit that differs between
  its zones, a name over 21 characters). Edit the docs, never the table:
  `perl tools/fit-data/gen.pl`, then clang-format the file.
- **`fit-text/gen.pl` writes the other parts' words** (#262): the ammunition names and the notes of
  ammunition, the rear gunner and the parts every plane shares, in `src/core/fit_text.cpp`, from
  `design/factory_fits.md` section 3 (armour's words come from the ladders since #315). The same
  way: `perl tools/fit-text/gen.pl`, then clang-format the file.
- **`ci-scope.sh` decides whether CI runs the unit tests** (only when a system or object changed).
  Anything under `tools/` counts as one, so a change here runs the full tests; so do the sound's
  recipes and scores (`assets/sound/`, `assets/music/`), which a test reads (#210).
- **`installer/` makes the launcher's installers** (#270): `launcher.iss` (Inno Setup 6, the
  Windows setup) and `install.sh` / `uninstall.sh` (Linux, in its tar.gz); `dev.sh build` (or
  `build launcher`, which the launcher's own release workflow runs, #274) uses them and signs
  when `WOF_SIGN_PFX` is set. Never change `launcher.iss`'s `AppId`: Windows tells
  an update from a second install by it. Test installs with `/DIR=` into `out/`, silently, and
  uninstall them again.
