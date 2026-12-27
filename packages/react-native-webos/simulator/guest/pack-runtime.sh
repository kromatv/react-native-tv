#!/usr/bin/env bash
# Writes the build of runtime $1 as the archive $2, for install-runtime.sh on
# another computer: the executable alone, with the symbols `crash` names
# functions by and without their debug information.
set -euo pipefail
# shellcheck source=SCRIPTDIR/runtimes.sh
source "$(dirname "${BASH_SOURCE[0]}")/runtimes.sh"

runtime="$(runtime_dir "$1")"
archive="$2"
staging="$(mktemp -d)"
trap 'rm -rf "$staging"' EXIT
packed="$(launcher_in "$staging")"
mkdir -p "$(dirname "$packed")" "$(dirname "$archive")"
strip --strip-debug -o "$packed" "$(launcher_in "$runtime")"
tar -czf "$archive.partial" -C "$staging" .
mv "$archive.partial" "$archive"
