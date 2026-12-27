#!/usr/bin/env bash
# Writes the build of runtime $1 as the archive $2, for install-runtime.sh on
# another computer: the runtime, its launcher and the compositor, with the
# symbols `crash` names functions by and without their debug information.
set -euo pipefail
# shellcheck source=SCRIPTDIR/runtimes.sh
source "$(dirname "${BASH_SOURCE[0]}")/runtimes.sh"

runtime="$(runtime_dir "$1")"
archive="$2"
staging="$(mktemp -d)"
trap 'rm -rf "$staging"' EXIT
for binary in "$(launcher_in "$runtime")" "$(compositor_in "$runtime")" "$(library_in "$runtime")"; do
  packed="$staging${binary#"$runtime"}"
  mkdir -p "$(dirname "$packed")"
  strip --strip-debug -o "$packed" "$binary"
done
mkdir -p "$(dirname "$archive")"
tar -czf "$archive.partial" -C "$staging" .
mv "$archive.partial" "$archive"
