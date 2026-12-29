#!/bin/sh
# Takes the app off this computer. What it keeps for its user stays, and so does its place in
# Steam's library, which only Steam removes.
set -eu
# shellcheck source-path=SCRIPTDIR source=setup.sh
. "$(dirname "$(readlink -f "$0")")/setup.sh"

rm -f "$installed" "$menu_entry" "$icon"
say "$APP_NAME is removed. To take it out of Steam too, open its page in your library, then Manage, Remove non-Steam game."
