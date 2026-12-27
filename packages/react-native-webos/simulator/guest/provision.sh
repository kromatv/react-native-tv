#!/usr/bin/env bash
# Installs what the simulator builds and runs with. Run as root inside the VM;
# it does nothing until this file changes. With --missing it installs nothing:
# it prints the packages a Linux computer lacks, where it has dpkg to ask.
set -euo pipefail

# Skia is built with GN (generate-ninja); SDL's X11 backend needs the X
# headers, and Mesa's llvmpipe stands in for the TV's OpenGL ES driver. ICU is
# for Hermes' compiler, which runs in the VM; the runtime compiles its own, and
# its own libcurl, which links zlib as it does the TV's. libmpv plays the video.
packages=(
  clang lld cmake ninja-build generate-ninja pkg-config ccache git python3 gdb curl unzip
  libegl-dev libgles-dev libgl1-mesa-dri zlib1g-dev libicu-dev
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev
  libxtst-dev libxkbcommon-dev
  xvfb matchbox-window-manager xdotool x11-utils imagemagick libmpv2
  fonts-dejavu-core fonts-noto-core
)
# The VM's live screen, and its cores; elsewhere the kernel leaves those itself.
vm_packages=(x11vnc novnc websockify systemd-coredump)

missing_packages() {
  local installed package
  command -v dpkg-query >/dev/null || return 0
  installed="$(dpkg-query -W -f '${Package} ${db:Status-Status}\n' "${packages[@]}" 2>/dev/null || true)"
  for package in "${packages[@]}"; do
    grep -qxF "$package installed" <<<"$installed" || printf '%s ' "$package"
  done
}

if [[ "${1:-}" == --missing ]]; then
  missing_packages
  exit 0
fi

stamp=/var/lib/rn-webos-simulator/provisioned
fingerprint="$(sha256sum "${BASH_SOURCE[0]}" | cut -d ' ' -f 1)"
if [[ -f "$stamp" && "$(cat "$stamp")" == "$fingerprint" ]]; then exit 0; fi

export DEBIAN_FRONTEND=noninteractive

apt-get update -q
apt-get install -y -q --no-install-recommends "${packages[@]}" "${vm_packages[@]}"
mkdir -p "$(dirname "$stamp")"
echo "$fingerprint" >"$stamp"
