#!/bin/sh
# Downloads @NAME@ and installs it for this user.
set -eu
feed_url='@UPDATES@'
installed="$HOME/Applications/@FILE@"

fail() {
  message="$1"
  echo "$message" >&2
  if command -v kdialog > /dev/null; then
    kdialog --title '@NAME@' --error "$message" 2> /dev/null || true
  fi
  exit 1
}

echo 'Downloading @NAME@'
feed="$(curl --proto '=https' --tlsv1.2 -fsSL "$feed_url")" ||
  fail 'The download did not start. Check that this computer is online, then try again.'
field() {
  name="$1" shape="$2"
  printf '%s\n' "$feed" | sed -n "s/^ *\"$name\": *\"\\($shape\\)\",*$/\\1/p"
}
url="$(field url 'https:[^"]*')"
digest="$(field sha256 '[0-9a-f]\{64\}')"
mkdir -p "$(dirname "$installed")"
curl --proto '=https' --tlsv1.2 -fL --progress-bar -o "$installed.part" "$url" ||
  fail 'The download stopped. Check that this computer is online, then try again.'
[ "$(sha256sum < "$installed.part")" = "$digest  -" ] ||
  fail 'The download is damaged. Try again.'
chmod 755 "$installed.part"
mv "$installed.part" "$installed"
exec "$installed" --install
