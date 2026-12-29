#!/usr/bin/env bash
# One libmpv.so.2 with FFmpeg, dav1d, libplacebo, libass and Mbed TLS inside, LGPL parts only.
# libva, libdrm, libgbm, EGL and libpulse stay the computer's: they talk to its driver and its
# sound server.
#
#   build.sh <archives> <work> <prefix>
#
# <archives> holds one <name>.tar per entry of sources.json, and mbedtls.tar.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly HERE ARCHIVES="$1" WORK="$2" PREFIX="$3"
readonly JOBS="${MPV_BUILD_JOBS:-$(nproc)}"

export CC=clang CXX=clang++
export CFLAGS="-O2 -fPIC -ffunction-sections -fdata-sections"
export CXXFLAGS="$CFLAGS"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig"

launcher=()
if command -v ccache > /dev/null; then
  launcher=(ccache)
  export CC="ccache clang" CXX="ccache clang++"
fi

quietly() {
  local log="$1"
  shift
  "$@" >> "$log" 2>&1 || {
    tail -n 40 "$log" >&2
    exit 1
  }
}

unpack() {
  local name="$1"
  [[ -d "$WORK/$name" ]] && return
  mkdir -p "$WORK/$name.part"
  tar -xf "$ARCHIVES/$name.tar" -C "$WORK/$name.part" --strip-components=1
  [[ -f "$HERE/$name.patch" ]] && patch -s -p1 -d "$WORK/$name.part" -i "$HERE/$name.patch"
  mv "$WORK/$name.part" "$WORK/$name"
}

with_meson() {
  local name="$1"
  shift
  echo "$name"
  unpack "$name"
  [[ -f "$WORK/$name/out/build.ninja" ]] ||
    quietly "$WORK/$name.log" meson setup "$WORK/$name/out" "$WORK/$name" \
      --prefix="$PREFIX" --libdir=lib --buildtype=release \
      -Ddefault_library=static -Db_staticpic=true "$@"
  quietly "$WORK/$name.log" ninja -C "$WORK/$name/out" -j"$JOBS" install
}

with_mbedtls() {
  echo mbedtls
  unpack mbedtls
  local config="$WORK/mbedtls/include/mbedtls/mbedtls_config.h"
  grep -q '^#define MBEDTLS_THREADING_PTHREAD' "$config" ||
    printf '#define MBEDTLS_THREADING_C\n#define MBEDTLS_THREADING_PTHREAD\n' >> "$config"
  quietly "$WORK/mbedtls.log" env -u CC -u CXX cmake -S "$WORK/mbedtls" -B "$WORK/mbedtls/out" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_C_COMPILER_LAUNCHER="${launcher[*]}" \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DENABLE_PROGRAMS=OFF -DENABLE_TESTING=OFF -DGEN_FILES=OFF -DMBEDTLS_FATAL_WARNINGS=OFF
  quietly "$WORK/mbedtls.log" cmake --build "$WORK/mbedtls/out" -j"$JOBS" --target install
}

with_ffmpeg() {
  echo ffmpeg
  unpack ffmpeg
  mkdir -p "$WORK/ffmpeg/out"
  cd "$WORK/ffmpeg/out"
  [[ -f ffbuild/config.mak ]] ||
    quietly "$WORK/ffmpeg.log" ../configure --prefix="$PREFIX" --cc="$CC" --enable-version3 \
      --enable-pic --enable-static --disable-shared \
      --disable-programs --disable-doc --disable-debug --disable-autodetect \
      --disable-encoders --disable-muxers --disable-devices --disable-avdevice \
      --enable-vaapi --enable-libdrm --enable-libdav1d --enable-mbedtls --enable-zlib --enable-hwaccels \
      --extra-cflags="-I$PREFIX/include" --extra-ldflags="-L$PREFIX/lib" \
      --extra-libs="-lmbedtls -lmbedx509 -lmbedcrypto -lpthread -lm" --pkg-config-flags=--static
  quietly "$WORK/ffmpeg.log" make -j"$JOBS" install
  cd "$WORK"
}

# The LGPL asks that its text goes with the library, and the others that their notices do.
keep_licences() {
  local source name
  for source in "$WORK"/*/; do
    name="$(basename "$source")"
    mkdir -p "$PREFIX/licenses/$name"
    find "$source" -maxdepth 1 -type f \( -iname 'copying*' -o -iname 'licen[cs]e*' -o -name Copyright \) \
      -exec cp -t "$PREFIX/licenses/$name" {} +
  done
}

mkdir -p "$WORK" "$PREFIX"
with_mbedtls
with_meson dav1d -Denable_tools=false -Denable_tests=false
with_meson freetype -Dharfbuzz=disabled -Dbrotli=disabled -Dpng=disabled -Dbzip2=disabled -Dzlib=internal
with_meson fribidi -Ddocs=false -Dbin=false -Dtests=false
with_meson harfbuzz -Dtests=disabled -Ddocs=disabled -Dutilities=disabled -Dglib=disabled -Dgobject=disabled \
  -Dcairo=disabled -Dicu=disabled -Dfreetype=enabled -Dbenchmark=disabled
with_meson libass -Dfontconfig=disabled -Drequire-system-font-provider=false -Dlibunibreak=disabled -Dasm=enabled
with_meson libdisplay-info
with_meson libplacebo -Dvulkan=disabled -Dopengl=disabled -Dd3d11=disabled -Dglslang=disabled -Dshaderc=disabled \
  -Dlcms=disabled -Ddovi=enabled -Dlibdovi=disabled -Ddemos=false -Dtests=false -Dxxhash=disabled -Dunwind=disabled
with_ffmpeg
export LDFLAGS="-L$PREFIX/lib -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,-s -Wl,-z,defs"
LDFLAGS+=" -Wl,--push-state,-Bstatic -lstdc++ -lgcc_eh -Wl,--pop-state"
with_meson mpv -Ddefault_library=shared -Dgpl=false -Dlibmpv=true -Dcplayer=false -Dbuild-date=false \
  --auto-features=disabled -Dlua=disabled -Dprefer_static=true -Dgl=enabled -Degl=enabled -Dplain-gl=enabled \
  -Ddrm=enabled -Dgbm=enabled -Degl-drm=enabled -Dvaapi=enabled -Dvaapi-drm=enabled -Dpulse=enabled \
  -Dvector=enabled -Dzlib=enabled -Diconv=enabled
keep_licences
