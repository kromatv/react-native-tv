#!/usr/bin/env bash
set -euo pipefail

usage() {
  cat >&2 <<'USAGE'
Usage: BASE=<commit> scripts/changed-packages.sh

Prints, for each directory in packages/, three lines in the form GitHub Actions
reads as outputs:

  <package>=true|false         a file of the package changed since BASE
  <package>-native=true|false  one of them is an input of its native runtime,
                               as the package's scripts/native-inputs.ts decides
  <package>-mac=true|false     one of them is named for the Mac, as
                               ThreadHoldMac.cpp is

When a file every package builds from changed, every package did, natively too.
Without a BASE this checkout holds, every line says true.
USAGE
  exit 2
}

[[ $# -eq 0 ]] || usage
cd "$(dirname "${BASH_SOURCE[0]}")/.."

shared=(
  package.json
  bun.lock
  scripts/changed-packages.sh
  scripts/check-screenshot.ts
  .github/workflows/ci.yml
  .github/workflows/package.yml
  .github/workflows/simulator-windows.yml
)

named_for_the_mac='Mac(\.|[A-Z]|$)|[Mm]ac[Oo][Ss]|_mac_|[Dd]arwin'

all=false
mac=false
if [[ -z ${BASE:-} ]] || ! git cat-file -e "$BASE^{commit}" 2>/dev/null; then
  all=true
  mac=true
elif ! git diff --quiet "$BASE" HEAD -- "${shared[@]}"; then
  all=true
fi

for directory in packages/*/; do
  package=$(basename "$directory")
  has_native=false
  [[ -f $directory/scripts/native-inputs.ts ]] && has_native=true
  files=''
  [[ $mac == true ]] || files=$(git -C "$directory" diff --name-only --relative "$BASE" HEAD)
  for_the_mac=$mac
  if grep -E "$named_for_the_mac" <<<"$files" >/dev/null; then for_the_mac=true; fi

  if [[ $all == true ]]; then
    echo "$package=true"
    echo "$package-native=$has_native"
    echo "$package-mac=$for_the_mac"
    continue
  fi

  if [[ -z $files ]]; then
    echo "$package=false"
    echo "$package-native=false"
    echo "$package-mac=false"
    continue
  fi
  echo "$package=true"
  echo "$package-mac=$for_the_mac"
  if [[ $has_native == true ]]; then
    (cd "$directory" && bun scripts/native-inputs.ts <<<"$files") | sed "s/^native=/$package-native=/"
  else
    echo "$package-native=false"
  fi
done
