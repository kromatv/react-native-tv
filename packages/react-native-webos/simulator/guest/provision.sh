#!/usr/bin/env bash
# Installs what the simulator builds and runs with or, with `run`, only what a
# runtime built elsewhere runs with. Run as root inside the VM; it does nothing
# until this file changes. With --missing it installs nothing:
# it prints the packages a Linux computer lacks, where it has dpkg to ask, all
# of them or, with --missing run, the ones a runtime built elsewhere runs with.
set -euo pipefail

# Skia is built with GN (generate-ninja); SDL's X11 backend needs the X
# headers, and Mesa's llvmpipe stands in for the TV's OpenGL ES driver. ICU is
# for Hermes' compiler, which runs in the VM; the runtime compiles its own, and
# its own libcurl, which links zlib as it does the TV's. libmpv plays the video.
build_packages=(
  clang lld cmake ninja-build generate-ninja pkg-config ccache git python3 curl unzip
  libegl-dev libgles-dev zlib1g-dev libicu-dev
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev
  libxtst-dev libxkbcommon-dev
)
run_packages=(
  libegl1 libgles2 libgl1-mesa-dri libatomic1 zlib1g
  libx11-6 libxext6 libxrandr2 libxcursor1 libxi6 libxfixes3 libxss1 libxkbcommon0
  gdb xvfb matchbox-window-manager xdotool x11-utils imagemagick libmpv2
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

stamps=/var/lib/rn-webos-simulator
fingerprint="$(sha256sum "${BASH_SOURCE[0]}" | cut -d ' ' -f 1)"
for stamp in "$stamps/all" "$stamps/$which"; do
  if [[ -f "$stamp" && "$(cat "$stamp")" == "$fingerprint" ]]; then exit 0; fi
done

export DEBIAN_FRONTEND=noninteractive

apt-get update -q
apt-get install -y -q --no-install-recommends "${packages[@]}"
mkdir -p "$stamps"
echo "$fingerprint" >"$stamps/$which"
