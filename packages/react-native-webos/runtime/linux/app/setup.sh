# shellcheck shell=sh
# Where the app is installed on this computer, for the scripts beside this one.
setup="$(dirname "$(readlink -f "$0")")"
# shellcheck source=/dev/null
. "$setup/app.env"

data="${XDG_DATA_HOME:-$HOME/.local/share}"
# shellcheck disable=SC2034 # the scripts that read this one use them
installed="$HOME/Applications/$APP_FILE" \
  menu_entry="$data/applications/$APP_ID.desktop" \
  icon="$data/icons/hicolor/512x512/apps/$APP_ID.png"

has_desktop() {
  program="$1"
  [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && command -v "$program" > /dev/null
}

say() {
  message="$1"
  [ -z "${quiet:-}" ] || return 0
  echo "$message"
  if has_desktop kdialog; then
    kdialog --title "$APP_NAME" --msgbox "$message" 2> /dev/null || true
  elif has_desktop zenity; then
    zenity --title "$APP_NAME" --info --text "$message" 2> /dev/null || true
  fi
}
