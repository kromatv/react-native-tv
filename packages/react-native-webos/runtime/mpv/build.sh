#!/usr/bin/env bash
# One libmpv with FFmpeg, dav1d, libplacebo, libass and Mbed TLS inside, LGPL parts only.
#
#   build.sh <target> <archives> <work> <prefix>
#
# <target> is a file beside this one: `linux`, `macos`, or `windows`, cross-compiled by the
# llvm-mingw in LLVM_MINGW_DIR. <archives> holds one <name>.tar per source it needs.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly HERE TARGET="$1" ARCHIVES="$2" WORK="$3" PREFIX="$4"
readonly JOBS="${MPV_BUILD_JOBS:-$(getconf _NPROCESSORS_ONLN)}"

export CFLAGS="-O2 -ffunction-sections -fdata-sections"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig"

# What the file of the target may add to.
meson_target=(--buildtype=release)
cmake_target=(-DCMAKE_BUILD_TYPE=Release)
launcher="$(command -v ccache || true)"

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
    quietly "$WORK/$name.log" meson setup "$WORK/$name/out" "$WORK/$name" "${meson_target[@]}" \
      --prefix="$PREFIX" --libdir=lib \
      -Ddefault_library=static -Db_staticpic=true "$@"
  quietly "$WORK/$name.log" ninja -C "$WORK/$name/out" -j"$JOBS" install
}

with_cmake() {
  local name="$1"
  shift
  echo "$name"
  unpack "$name"
  quietly "$WORK/$name.log" env -u CC -u CXX cmake -S "$WORK/$name" -B "$WORK/$name/out" -G Ninja \
    "${cmake_target[@]}" -DCMAKE_C_COMPILER_LAUNCHER="$launcher" \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_POSITION_INDEPENDENT_CODE=ON "$@"
  quietly "$WORK/$name.log" cmake --build "$WORK/$name/out" -j"$JOBS" --target install
}

with_mbedtls() {
  unpack mbedtls
  local config="$WORK/mbedtls/include/mbedtls/mbedtls_config.h"
  grep -q '^#define MBEDTLS_THREADING_PTHREAD' "$config" ||
    printf '#define MBEDTLS_THREADING_C\n#define MBEDTLS_THREADING_PTHREAD\n' >> "$config"
  with_cmake mbedtls -DENABLE_PROGRAMS=OFF -DENABLE_TESTING=OFF -DGEN_FILES=OFF -DMBEDTLS_FATAL_WARNINGS=OFF
}

with_ffmpeg() {
  echo ffmpeg
  unpack ffmpeg
  mkdir -p "$WORK/ffmpeg/out"
  cd "$WORK/ffmpeg/out"
  [[ -f ffbuild/config.mak ]] ||
    quietly "$WORK/ffmpeg.log" ../configure --prefix="$PREFIX" --cc="$CC" --cxx="$CXX" --enable-version3 \
      --enable-pic --enable-static --disable-shared \
      --disable-programs --disable-doc --disable-debug --disable-autodetect \
      --disable-encoders --disable-muxers --disable-devices --disable-avdevice \
      --enable-libdav1d --enable-mbedtls --enable-zlib --enable-hwaccels \
      --extra-cflags="-I$PREFIX/include" --extra-ldflags="-L$PREFIX/lib" --pkg-config-flags=--static "$@"
  quietly "$WORK/ffmpeg.log" make -j"$JOBS" install
  cd "$WORK"
}

# libplacebo includes them with Vulkan off too.
with_vulkan_headers() {
  unpack vulkan-headers
  mkdir -p "$PREFIX/include"
  cp -R "$WORK"/vulkan-headers/include/{vulkan,vk_video} "$PREFIX/include/"
}

# Its submodules, which its archive leaves out: the templates of its shaders, and the numbers a
# Mac's own library reads from macOS 26 on.
with_libplacebo_submodules() {
  local name
  unpack libplacebo
  for name in jinja markupsafe fast_float; do
    tar -xf "$ARCHIVES/$name.tar" -C "$WORK/libplacebo/3rdparty/$name" --strip-components=1
  done
}

# A Mac and Windows have no OpenGL ES but ANGLE's.
with_angle_headers() {
  unpack sdl
  mkdir -p "$PREFIX/include"
  cp -R "$WORK"/sdl/src/video/khronos/{EGL,GLES2,GLES3,KHR} "$PREFIX/include/"
  cp "$HERE/eglext_angle.h" "$PREFIX/include/EGL/"
}

# What FFmpeg and mpv are linked with on every computer.
with_libraries() {
  with_vulkan_headers
  with_mbedtls
  with_meson dav1d -Denable_tools=false -Denable_tests=false
  with_meson freetype -Dharfbuzz=disabled -Dbrotli=disabled -Dpng=disabled -Dbzip2=disabled -Dzlib=internal
  with_meson fribidi -Ddocs=false -Dbin=false -Dtests=false
  with_meson harfbuzz -Dtests=disabled -Ddocs=disabled -Dutilities=disabled -Dglib=disabled -Dgobject=disabled \
    -Dcairo=disabled -Dicu=disabled -Dfreetype=enabled -Dbenchmark=disabled
  with_meson libass -Dfontconfig=disabled -Drequire-system-font-provider=false -Dlibunibreak=disabled -Dasm=enabled
  with_libplacebo_submodules
  CFLAGS="$CFLAGS -I$PREFIX/include" with_meson libplacebo -Dvulkan=disabled -Dopengl=disabled -Dd3d11=disabled -Dglslang=disabled -Dshaderc=disabled \
    -Dlcms=disabled -Ddovi=enabled -Dlibdovi=disabled -Ddemos=false -Dtests=false -Dxxhash=disabled -Dunwind=disabled
}

with_mpv() {
  with_meson mpv -Ddefault_library=shared -Db_lundef=true -Dgpl=false -Dlibmpv=true -Dcplayer=false -Dbuild-date=false \
    --auto-features=disabled -Dlua=disabled -Dprefer_static=true -Dgl=enabled -Dplain-gl=enabled \
    -Dvector=enabled -Dzlib=enabled -Diconv=enabled "$@"
}

# The LGPL asks that its text goes with the library, and the others that their notices do.
keep_licences() {
  local source name
  for source in "$WORK"/*/; do
    name="$(basename "$source")"
    mkdir -p "$PREFIX/licenses/$name"
    find "$source" -maxdepth 1 -type f \
      \( -iname 'copying*' -o -iname 'licen[cs]e*' -o -name Copyright -o -name readme.txt \) \
      -exec cp {} "$PREFIX/licenses/$name" \;
  done
}

mkdir -p "$WORK" "$PREFIX"
# shellcheck source=/dev/null
. "$HERE/$TARGET.sh"
keep_licences
