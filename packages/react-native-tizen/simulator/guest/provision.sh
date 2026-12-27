#!/usr/bin/env bash
# Installs what the simulator builds and runs with. Run as root inside the VM;
# it does nothing until this file changes. With --missing it installs nothing:
# it prints the packages a Linux computer lacks, where it has dpkg to ask.
set -euo pipefail

packages=(
  clang lld cmake ninja-build pkg-config ccache git python3 gdb
  libefl-all-dev libevas1-engines-x libcurl4-openssl-dev libmpv2
  libx11-dev libxcomposite-dev libxdamage-dev libxfixes-dev libxrender-dev
  xvfb xdotool x11-utils imagemagick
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

stamp=/var/lib/rn-tizen-simulator/provisioned
fingerprint="$(sha256sum "${BASH_SOURCE[0]}" | cut -d ' ' -f 1)"
if [[ -f "$stamp" && "$(cat "$stamp")" == "$fingerprint" ]]; then exit 0; fi

export DEBIAN_FRONTEND=noninteractive

apt-get update -q
apt-get install -y -q --no-install-recommends "${packages[@]}" "${vm_packages[@]}"
mkdir -p "$(dirname "$stamp")"
echo "$fingerprint" >"$stamp"
