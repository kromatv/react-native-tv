#!/bin/sh
# Replaces the installed app with the newest one its feed names, for the next start.
# Stops with the app, whose process it is given: Steam shows a program as running until
# everything it started has ended.
set -eu
# shellcheck source-path=SCRIPTDIR source=setup.sh
. "$(dirname "$(readlink -f "$0")")/setup.sh"
app="$1"

[ -n "$APP_UPDATES" ] || exit 0
[ "$(readlink -f "${APPIMAGE:-/nowhere}")" = "$(readlink -f "$installed")" ] || exit 0

feed="$(curl --proto '=https' --tlsv1.2 -fsSL --max-time 20 --max-filesize 65536 "$APP_UPDATES")"
field() {
  name="$1" shape="$2"
  printf '%s\n' "$feed" | sed -n "s/^ *\"$name\": *\"\\($shape\\)\",*$/\\1/p"
}
url="$(field url 'https:[^"]*')"
digest="$(field sha256 '[0-9a-f]\{64\}')"
[ -n "$url" ] && [ -n "$digest" ] || exit 1
[ "$(sha256sum < "$installed")" != "$digest  -" ] || exit 0

part="$installed.part"
curl --proto '=https' --tlsv1.2 -fsSL --max-time 1800 -o "$part" "$url" &
download=$!
while kill -0 "$download" 2> /dev/null; do
  if ! kill -0 "$app" 2> /dev/null; then
    kill "$download"
    exit 0
  fi
  sleep 1
done
wait "$download"
[ "$(sha256sum < "$part")" = "$digest  -" ] || exit 1
chmod 755 "$part"
mv "$part" "$installed"
