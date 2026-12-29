#!/usr/bin/env bash
# Starts a packaged app on a virtual screen of a Steam Deck's size and takes its picture. Fails
# when the app ends by itself or draws nothing.
#
#   check-linux-app.sh <app.AppImage> <picture.png>
set -euo pipefail

if [[ $# -ne 2 ]]; then
  sed -n '2,5s/^# \{0,1\}//p' "$0" >&2
  exit 2
fi
APP="$(readlink -f "$1")"
PICTURE="$2"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly APP PICTURE HERE
readonly SECONDS_TO_START=25

WORK="$(mktemp -d)"
(cd "$WORK" && "$APP" --appimage-extract > /dev/null)

shot() {
  "$WORK/squashfs-root/AppRun" &
  local app=$!
  sleep "$SECONDS_TO_START"
  import -window root "$PICTURE"
  kill "$app"
  wait "$app" || [[ $? -eq 143 ]]
}
export WORK PICTURE SECONDS_TO_START
SDL_AUDIODRIVER=dummy xvfb-run -a -s '-screen 0 1280x800x24' \
  bash -euo pipefail -c "$(declare -f shot); shot"
bun "$HERE/../../../scripts/check-screenshot.ts" "$PICTURE"
