#!/usr/bin/env bash
# Writes stdin to the file $1 of the instance's app data, where the app reads
# it as a file of its document directory.
set -euo pipefail
# shellcheck source=SCRIPTDIR/instance.sh
source "$(dirname "${BASH_SOURCE[0]}")/instance.sh"

path="$1"
if [[ -z "$path" || "/$path/" == */../* ]]; then
  echo "Not a path in the app's data: $path" >&2
  exit 2
fi
target="$RN_TIZEN_SIMULATOR_DATA_DIR/$path"
mkdir -p "$(dirname "$target")"
cat >"$target.partial"
mv "$target.partial" "$target"
