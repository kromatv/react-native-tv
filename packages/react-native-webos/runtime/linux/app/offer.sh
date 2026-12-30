#!/bin/sh
# Asks what to do with an app that was opened from where it was downloaded: 0 to install it,
# 1 to open it as it is, 2 for neither, 3 to open the installed one, which the app's own
# installer put there.
set -eu
# shellcheck source-path=SCRIPTDIR source=setup.sh
. "$(dirname "$(readlink -f "$0")")/setup.sh"

[ "$(readlink -f "$APPIMAGE")" != "$(readlink -f "$installed")" ] || exit 1

if [ -n "$APP_INSTALLER" ] && [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
  answer=0
  "$setup/../../bin/react-native-webos" --setup "$setup/install.sh" || answer=$?
  # InstallerAnswer in runtime/host/src/installer/InstallerSteps.h.
  case "$answer" in
    0) exit 3 ;;
    3) exit 2 ;;
    4) exit 1 ;;
    *) echo "The app's installer did not open: $answer" >&2 ;;
  esac
fi

question="Install $APP_NAME on this computer?"
if command -v steam > /dev/null; then
  question="Install $APP_NAME and add it to your Steam library?"
fi
if has_desktop kdialog; then
  kdialog --title "$APP_NAME" --yes-label Install --no-label 'Open it once' --yesnocancel "$question" 2> /dev/null
elif has_desktop zenity; then
  zenity --title "$APP_NAME" --question --ok-label Install --cancel-label 'Open it once' --text "$question" 2> /dev/null
else
  exit 1
fi
