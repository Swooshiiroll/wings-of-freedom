# Dashboard art

One PNG per part of the instrument panel, and `layout.txt` saying where each sits, in art pixels
on a 1920 x 320 panel (design/dashboard.md in the project).

**To try your own art without a new build,** make a `custom\dashboard` folder next to the game and
put there only the files you want to change (a PNG with the same name, or a whole `layout.txt`),
then restart the game. Updates never touch `custom`.

The files here are made from the design file by `tools/dashboard-art` and are replaced by each
update.
