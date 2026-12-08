#!/bin/sh
# Uninstalls Wings of Freedom Launcher (design/launcher.md, Installers): the launcher, its menu
# entry and icons. It asks whether the game directory goes too (installed versions and saves);
# the default is to keep it.
#
#   ./uninstall.sh [--keep-game | --delete-game]   (no question with either)
set -eu

APP_ID=io.github.swooshiiroll.wingsoffreedom.launcher
SIZES="16 32 48 64 128 256"

answer=ask
for arg in "$@"; do
  case "$arg" in
    --keep-game) answer=keep ;;
    --delete-game) answer=delete ;;
    *) echo "usage: $0 [--keep-game | --delete-game]" >&2; exit 2 ;;
  esac
done

data=${XDG_DATA_HOME:-$HOME/.local/share}
dest=$data/wings-of-freedom-launcher
game="$data/Wings of Freedom"

rm -f "$data/applications/$APP_ID.desktop"
for size in $SIZES; do
  rm -f "$data/icons/hicolor/${size}x${size}/apps/$APP_ID.png"
done
if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database -q "$data/applications" 2>/dev/null || true
fi
rm -rf "$dest" "$dest.new" "$dest.old"
echo "Uninstalled Wings of Freedom Launcher."

if [ -d "$game" ] && [ "$answer" = ask ]; then
  printf 'Also delete the game directory, %s?\n' "$game"
  printf 'It holds the installed versions of the game and your saves. [y/N] '
  read -r reply || reply=
  case "$reply" in
    y | Y | yes | Yes | YES) answer=delete ;;
    *) answer=keep ;;
  esac
fi
if [ -d "$game" ] && [ "$answer" = delete ]; then
  rm -rf "$game"
  echo "Deleted $game."
elif [ -d "$game" ]; then
  echo "Kept $game."
fi
