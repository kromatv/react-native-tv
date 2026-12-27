#!/usr/bin/env bash
# Installs the archive $2, which pack-runtime.sh wrote on another computer, as
# the runtime build $1.
set -euo pipefail
# shellcheck source=SCRIPTDIR/runtimes.sh
source "$(dirname "${BASH_SOURCE[0]}")/runtimes.sh"

key="$1"
archive="$2"
if [[ ! "$key" =~ $RUNTIME_KEY ]]; then
  echo "Not a runtime key: $key" >&2
  exit 2
fi
mkdir -p "$RUNTIMES_DIR"
staging="$(mktemp -d "$RUNTIMES_DIR/.install-XXXXXX")"
trap 'rm -rf "$staging"' EXIT
tar -xzf "$archive" -C "$staging" --no-same-owner
if [[ ! -x "$(launcher_in "$staging")" ]]; then
  echo "The archive $archive holds no simulator runtime." >&2
  exit 1
fi
chmod 755 "$staging"
touch "$staging/$RUNTIME_USED_FILE"
runtime="$(runtime_dir "$key")"
rm -rf "$runtime"
mv "$staging" "$runtime"
