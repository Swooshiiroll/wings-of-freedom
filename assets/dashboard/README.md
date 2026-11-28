# Dashboard art

One PNG per part of the instrument panel, and `layout.txt` saying where each sits (and its main
colour), in game pixels on a 480 x 80 panel (design/dashboard.md in the project).

**To try your own art without a new build,** make a `custom\dashboard` folder next to the game and
put there only the files you want to change (a PNG with the same name, or a whole `layout.txt`),
then restart the game. Updates never touch `custom`.

Needles and hands are drawn by the game: it takes their colour and reach from `layout.txt`, so
change those in the design file and convert it.

The files here are made from the design file by `tools/dashboard-art` and are replaced by each
update.
