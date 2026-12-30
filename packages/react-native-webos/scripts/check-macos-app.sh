#!/usr/bin/env bash
# Starts a packaged app, one whose screen moves, takes a picture of the screen and quits it, then
# has it update itself to another build of the same app, starts that and takes its picture. Fails
# when the app ends by itself, stands still, draws without Metal, shows a test picture for a film,
# does not quit when asked or does not update.
#
#   check-macos-app.sh <app.app> <update.tgz> <update.pub> <app id> <directory of the pictures>
#
# <update.tgz>.minisig signs the update as version 99.0.0.
set -euo pipefail

if [[ $# -ne 5 ]]; then
  sed -n '2,9s/^# \{0,1\}//p' "$0" >&2
  exit 2
fi
APP="$(cd "$1" && pwd)"
UPDATE="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
readonly APP UPDATE PUBLIC_KEY="$3" APP_ID="$4" PICTURES="$5"
readonly UPDATE_VERSION=99.0.0 PORT=8917
readonly DATA="$HOME/Library/Application Support/$APP_ID"
readonly RESOURCES="$APP/Contents/Resources/res"

fail() {
  cat "$DATA/logs/log.txt" >&2 || true
  echo "$1" >&2
  exit 1
}

wait_until() {
  local problem="$1" seconds="$2"
  shift 2
  for ((i = 0; i < seconds * 2; i++)); do
    if "$@"; then return; fi
    sleep 0.5
  done
  fail "$problem"
}

is_running() {
  pgrep -f "$APP/Contents/MacOS/" > /dev/null
}

is_closed() {
  ! is_running
}

quit_app() {
  osascript -e 'tell application "System Events" to keystroke "q" using command down'
  wait_until 'The app did not quit.' 20 is_closed
}

press() {
  osascript -e "tell application \"System Events\" to key code $1"
}

try_film() {
  local js; js="$(dirname "$0")/now-playing.js"
  osascript -l JavaScript "$js" || true
  open "$APP"; sleep 1
  for _ in 1 2 3 4 5 6 7 8 9 10; do press 125; done
  press 36; sleep 2
  screencapture -x -t png "$PICTURES/pip-1.png"
  osascript -l JavaScript "$js" move 830 600 || true
  sleep 0.6
  osascript -l JavaScript "$js" move 836 610 || true
  sleep 0.6
  screencapture -x -t png "$PICTURES/pip-2.png"
  open -a TextEdit || true; sleep 2
  screencapture -x -t png "$PICTURES/pip-3.png"
  osascript -l JavaScript "$js" move 800 590 || true
  sleep 1
  screencapture -x -t png "$PICTURES/pip-4.png"
  osascript -e 'quit app "TextEdit"' || true
  open "$APP"; sleep 1
  screencapture -x -t png "$PICTURES/pip-5.png"
}

show_app() {
  local picture="$PICTURES/$1" before
  before="$(mktemp)"
  open "$APP"
  sleep 9
  is_running || fail 'The app ended by itself.'
  screencapture -x -t png "$before"
  sleep 2
  screencapture -x -t png "$picture"
  if cmp -s "$before" "$picture"; then fail 'The screen of the app stands still.'; fi
  if [[ $1 == updated.png ]]; then try_film; fi
  quit_app
  grep -q 'Rendering with.*Metal' "$DATA/logs/log.txt" || fail 'The app does not draw with Metal.'
  if grep -q 'test picture' "$DATA/logs/log.txt"; then fail 'The film does not play.'; fi
  cat "$DATA/logs/log.txt"
}

publish_update() {
  cp "$UPDATE" "$1/app.tgz"
  cat > "$1/latest.json" << JSON
{
  "version": "$UPDATE_VERSION",
  "platforms": {
    "darwin-aarch64": {
      "url": "http://127.0.0.1:$PORT/app.tgz",
      "signature": "$(base64 < "$UPDATE.minisig" | tr -d '\n')"
    }
  }
}
JSON
}

look_for_updates() {
  python3 - "$RESOURCES/react-native-webos.json" "$PORT" "$(sed -n 2p "$PUBLIC_KEY")" << 'PYTHON'
import json, sys
file, port, key = sys.argv[1:]
config = json.load(open(file))
config["updates"] = {"feed": f"http://127.0.0.1:{port}/latest.json", "publicKey": key, "version": "1.0.0"}
json.dump(config, open(file, "w"))
PYTHON
  codesign --force --sign - "$APP"
}

bundle_hash() {
  shasum -a 256 "$RESOURCES/index.macos.hbc"
}

has_download() {
  [[ -f "$DATA/updates/$UPDATE_VERSION.tgz" ]]
}

show_app installed.png

SERVED="$(mktemp -d)"
publish_update "$SERVED"
look_for_updates
python3 -m http.server "$PORT" --bind 127.0.0.1 --directory "$SERVED" &
readonly SERVER=$!
trap 'kill "$SERVER"' EXIT
OLD="$(bundle_hash)"
open "$APP"
wait_until 'The app did not download its update.' 60 has_download
quit_app
[[ "$(bundle_hash)" != "$OLD" ]] || fail 'The app did not install its update.'
echo Updated
show_app updated.png
