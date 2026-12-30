#!/bin/sh
# Installs the app for this user: the file, its menu entry, and its place in Steam's library.
# With --quiet it shows nothing, and says how it went by its exit code: 0, or with a Steam
# library 10 when the app is in it and 11 when Steam did not take it.
set -eu
# shellcheck source-path=SCRIPTDIR source=setup.sh
. "$(dirname "$(readlink -f "$0")")/setup.sh"

quiet="${1:-}"
if [ -z "$quiet" ] && has_desktop kdialog; then
  timeout 15 kdialog --title "$APP_NAME" --passivepopup "Installing $APP_NAME" 10 2> /dev/null &
fi

if [ -n "${APPIMAGE:-}" ] && [ "$(readlink -f "$APPIMAGE")" != "$(readlink -f "$installed")" ]; then
  mkdir -p "$(dirname "$installed")"
  cp "$APPIMAGE" "$installed.part"
  chmod 755 "$installed.part"
  mv "$installed.part" "$installed"
fi

mkdir -p "$(dirname "$menu_entry")" "$(dirname "$icon")"
cp "$setup/icon.png" "$icon"
sed -e "s|@EXEC@|$installed|g" -e "s|@ICON@|$icon|g" "$setup/menu.desktop" > "$menu_entry"
chmod 755 "$menu_entry"

if ! command -v steam > /dev/null; then
  say "$APP_NAME is installed. It is in the applications menu."
elif python3 "$setup/steam_library.py" "$menu_entry" "$installed" "$APP_NAME" "$setup/steam"; then
  say "$APP_NAME is installed. Go back to Game Mode: it is in your library, under Non-Steam."
  [ -z "$quiet" ] || exit 10
else
  say "$APP_NAME is installed, but Steam did not add it to your library. Open the applications menu, right click $APP_NAME and choose Add to Steam."
  [ -z "$quiet" ] || exit 11
fi
