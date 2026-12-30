#!/usr/bin/env bash
# Starts a packaged app on a virtual screen of a Steam Deck's size and takes its picture. Fails
# when the app ends by itself or draws nothing, or asks for a newer glibc than Ubuntu 22.04's.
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

for file in bin/react-native-webos lib/libmpv.so.2; do
  newer="$(objdump -T "$WORK/squashfs-root/usr/$file" | awk 'match($0, /GLIBC_2\.[0-9]+/) && substr($0, RSTART + 8, RLENGTH - 8) + 0 > 35')"
  if [[ -n "$newer" ]]; then
    printf '%s asks for more than glibc 2.35, add it to runtime/linux/older_glibc.c:\n%s\n' "$file" "$newer" >&2
    exit 1
  fi
done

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
