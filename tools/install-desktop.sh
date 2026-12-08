#!/usr/bin/env bash
# Adds Wings of Freedom to the desktop's applications (Linux and the Steam Deck): its icons, and a
# launcher pointing at this folder. Run it once after unpacking the game, and again if you move it.
#
#   ./install-desktop.sh [--quiet] [--remove]
#     --quiet    say nothing unless something goes wrong
#     --remove   take the launcher and its icons away again
set -euo pipefail

# The ID the game gives SDL, so the desktop matches the running window to the launcher.
APP_ID=io.github.swooshiiroll.wingsoffreedom
SIZES="16 32 48 64 128 256"

main() {
  local quiet=0 remove=0
  while [ $# -gt 0 ]; do
    case "$1" in
      --quiet) quiet=1 ;;
      --remove) remove=1 ;;
      *) echo "usage: $0 [--quiet] [--remove]" >&2; return 2 ;;
    esac
    shift
  done

  local dir data apps icons entry size
  dir=$(cd "$(dirname "$0")" && pwd)
  data=${XDG_DATA_HOME:-$HOME/.local/share}
  apps=$data/applications
  icons=$data/icons/hicolor
  entry=$apps/$APP_ID.desktop

  if [ "$remove" -eq 1 ]; then
    rm -f "$entry"
    for size in $SIZES; do
      rm -f "$icons/${size}x${size}/apps/$APP_ID.png"
    done
    refresh "$apps" "$icons"
    [ "$quiet" -eq 1 ] || echo "Removed Wings of Freedom from the applications."
    return 0
  fi

  if [ ! -f "$dir/WingsOfFreedom" ]; then
    echo "No WingsOfFreedom beside this script: run it from the game's folder." >&2
    return 1
  fi
  # These can't go into a launcher's command line without breaking it.
  case "$dir" in
    *'"'* | *'`'* | *'$'* | *'\'*)
      echo "The game's folder has a quote, backtick, dollar or backslash in its path: move it." >&2
      return 1
      ;;
  esac

  for size in $SIZES; do
    mkdir -p "$icons/${size}x${size}/apps"
    cp "$dir/assets/icon/icon-$size.png" "$icons/${size}x${size}/apps/$APP_ID.png"
  done

  mkdir -p "$apps"
  # In the command line a % is written twice.
  cat > "$entry" <<EOF
[Desktop Entry]
Type=Application
Name=Wings of Freedom
Comment=Pixel-art air combat
Exec="${dir//%/%%}/WingsOfFreedom"
Path=$dir
Icon=$APP_ID
Terminal=false
Categories=Game;
StartupWMClass=$APP_ID
EOF
  refresh "$apps" "$icons"
  [ "$quiet" -eq 1 ] || echo "Added Wings of Freedom to the applications, run from $dir"
}

# Tells the desktop to look again, where it has the tools for that.
refresh() {
  if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q "$1" 2>/dev/null || true
  fi
  if [ -d "$2" ]; then
    touch "$2"
    # Only a cache that is already there: making one would hide icons others add without it.
    if [ -f "$2/icon-theme.cache" ] && command -v gtk-update-icon-cache >/dev/null 2>&1; then
      gtk-update-icon-cache -q -t -f "$2" 2>/dev/null || true
    fi
  fi
}

main "$@"
