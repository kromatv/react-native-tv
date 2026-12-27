#!/usr/bin/env bash
# Installs what the simulator builds and runs with or, with `run`, only what a
# runtime built elsewhere runs with. Run as root inside the VM; it does nothing
# until this file changes. With --missing it installs nothing:
# it prints the packages a Linux computer lacks, where it has dpkg to ask, all
# of them or, with --missing run, the ones a runtime built elsewhere runs with.
set -euo pipefail

build_packages=(
  clang lld cmake ninja-build pkg-config ccache git python3
  libefl-all-dev libcurl4-openssl-dev
  libx11-dev libxcomposite-dev libxdamage-dev libxfixes-dev libxrender-dev
)
run_packages=(
  libelementary1 libevas1-engines-x libcurl4t64 libmpv2 libatomic1
  libx11-6 libxcomposite1 libxdamage1 libxfixes3 libxrender1
  gdb xvfb xdotool x11-utils imagemagick
  fonts-dejavu-core fonts-noto-core
)
# The VM's live screen, and its cores; elsewhere the kernel leaves those itself.
vm_packages=(x11vnc novnc websockify systemd-coredump)

missing_packages() {
  local installed package
  command -v dpkg-query >/dev/null || return 0
  installed="$(dpkg-query -W -f '${Package} ${db:Status-Status}\n' "$@" 2>/dev/null || true)"
  for package in "$@"; do
    grep -qxF "$package installed" <<<"$installed" || printf '%s ' "$package"
  done
}

if [[ "${1:-}" == --missing ]]; then
  if [[ "${2:-all}" == run ]]; then
    missing_packages "${run_packages[@]}"
  else
    missing_packages "${build_packages[@]}" "${run_packages[@]}"
  fi
  exit 0
fi

packages=("${run_packages[@]}" "${vm_packages[@]}")
which="${1:-all}"
if [[ "$which" != run ]]; then packages+=("${build_packages[@]}"); fi

stamps=/var/lib/rn-tizen-simulator
fingerprint="$(sha256sum "${BASH_SOURCE[0]}" | cut -d ' ' -f 1)"
for stamp in "$stamps/all" "$stamps/$which"; do
  if [[ -f "$stamp" && "$(cat "$stamp")" == "$fingerprint" ]]; then exit 0; fi
done

export DEBIAN_FRONTEND=noninteractive

apt-get update -q
apt-get install -y -q --no-install-recommends "${packages[@]}"
mkdir -p "$stamps"
echo "$fingerprint" >"$stamps/$which"
