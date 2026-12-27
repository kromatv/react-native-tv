#!/usr/bin/env bash
# Prints the symbolized backtrace of every thread at the last crash of the
# instance's app, from the core the kernel left or systemd-coredump kept.
set -euo pipefail
# shellcheck source=SCRIPTDIR/instance.sh
source "$(dirname "${BASH_SOURCE[0]}")/instance.sh"

exported="$INSTANCE_DIR/exported.core"
trap 'rm -f "$exported"' EXIT

export_core() {
  local match
  match="COREDUMP_CMDLINE=$(app_command_line "$INSTANCE_DIR")"
  "$@" coredumpctl --no-pager --quiet dump -1 "$match" -o "$exported" >/dev/null 2>&1
}

core="$(core_in "$INSTANCE_DIR")"
if [[ -z "$core" ]]; then
  core="$exported"
  if ! export_core && ! { export_core sudo -n && sudo -n chown "$(id -u)" "$exported"; }; then
    echo "The app in instance $INSTANCE has not crashed."
    exit 0
  fi
fi
gdb -batch -q -iex 'set debuginfod enabled off' -ex 'set print thread-events off' \
  -ex 'thread apply all bt 30' "$LAUNCHER" "$core" 2>&1 |
  grep -v -e '^\[New LWP' -e '^warning:' -e '^$' -e 'libthread_db' || true
