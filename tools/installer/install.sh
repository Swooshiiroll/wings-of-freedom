#!/bin/sh
# Installs Wings of Freedom Launcher for you (design/launcher.md, Installers): Linux and the Steam
# Deck, no root needed. Run it from the unpacked download:
#
#   ./install.sh [--quiet] [--relaunch]
#     --quiet     say nothing unless something goes wrong
#     --relaunch  start the launcher when it's done (the launcher's own update)
#
# It goes into ~/.local/share/wings-of-freedom-launcher/ with an entry in the applications menu
# and uninstall.sh beside it. Installing again (or a newer one) replaces it; the game directory
# (~/.local/share/Wings of Freedom/: installed versions and saves) is never touched.
set -eu

# The ID the launcher gives SDL, so the desktop matches its window to the menu entry.
APP_ID=io.github.swooshiiroll.wingsoffreedom.launcher
SIZES="16 32 48 64 128 256"

quiet=0
relaunch=0
for arg in "$@"; do
  case "$arg" in
    --quiet) quiet=1 ;;
    --relaunch) relaunch=1 ;;
    *) echo "usage: $0 [--quiet] [--relaunch]" >&2; exit 2 ;;
  esac
done

here=$(cd "$(dirname "$0")" && pwd)
data=${XDG_DATA_HOME:-$HOME/.local/share}
dest=$data/wings-of-freedom-launcher
apps=$data/applications
icons=$data/icons/hicolor

if [ ! -f "$here/WingsOfFreedomLauncher" ]; then
  echo "No WingsOfFreedomLauncher beside install.sh: run it from the unpacked download." >&2
  exit 1
fi
# These can't go into a menu entry's command line without breaking it.
case "$dest" in
  *'"'* | *'`'* | *'$'* | *'\'*)
    echo "The install folder ($dest) has a quote, backtick, dollar or backslash in it." >&2
    exit 1
    ;;
esac

# Copied beside it first, then swapped in: a launcher that's running keeps its old files open
# until it closes, and a copy cut short never replaces a working one.
if [ "$here" != "$dest" ]; then
  rm -rf "$dest.new"
  mkdir -p "$dest.new"
  cp -R "$here/." "$dest.new/"
  rm -rf "$dest.old"
  if [ -d "$dest" ]; then
    mv "$dest" "$dest.old"
  fi
  mv "$dest.new" "$dest"
  rm -rf "$dest.old"
fi
chmod +x "$dest/WingsOfFreedomLauncher" "$dest/install.sh" "$dest/uninstall.sh"
# How it was installed, for the launcher's own update (core/self_update.hpp).
printf '# Written by install.sh: how the launcher was installed.\nmode = user\n' > "$dest/installed.txt"

for size in $SIZES; do
  mkdir -p "$icons/${size}x${size}/apps"
  cp "$dest/assets/icon/icon-$size.png" "$icons/${size}x${size}/apps/$APP_ID.png"
done
mkdir -p "$apps"
# In the command line a % is written twice.
exec_path=$(printf '%s' "$dest/WingsOfFreedomLauncher" | sed 's/%/%%/g')
cat > "$apps/$APP_ID.desktop" <<ENTRY
[Desktop Entry]
Type=Application
Name=Wings of Freedom Launcher
Comment=Install and play Wings of Freedom
Exec="$exec_path"
Path=$dest
Icon=$APP_ID
Terminal=false
Categories=Game;
StartupWMClass=$APP_ID
ENTRY

# Tells the desktop to look again, where it has the tools for that.
if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database -q "$apps" 2>/dev/null || true
fi
touch "$icons"
# Only a cache that is already there: making one would hide icons others add without it.
if [ -f "$icons/icon-theme.cache" ] && command -v gtk-update-icon-cache >/dev/null 2>&1; then
  gtk-update-icon-cache -q -t -f "$icons" 2>/dev/null || true
fi

[ "$quiet" -eq 1 ] || echo "Installed Wings of Freedom Launcher in $dest: it's in the applications menu."
if [ "$relaunch" -eq 1 ]; then
  nohup "$dest/WingsOfFreedomLauncher" >/dev/null 2>&1 &
fi
