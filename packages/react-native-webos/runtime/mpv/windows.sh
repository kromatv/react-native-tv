# libmpv-2.dll for Windows 10 and 11, decoding with Direct3D 11 into the textures of ANGLE, whose
# headers SDL carries (docs/reference/windows-computer.md, section 4).
# shellcheck shell=bash disable=SC2034,SC2154

readonly TRIPLE=x86_64-w64-mingw32
readonly TOOLS="$LLVM_MINGW_DIR/bin/$TRIPLE"

export CC="${launcher[*]} $TOOLS-clang" CXX="${launcher[*]} $TOOLS-clang++"
export CFLAGS="$CFLAGS -D_WIN32_WINNT=0x0A00"
export CXXFLAGS="$CFLAGS"
# pkg-config would answer with the libraries of the computer that compiles.
export PKG_CONFIG_LIBDIR="$PREFIX/lib/pkgconfig"

list() {
  printf "'%s', " "$@"
}

cat > "$WORK/windows.ini" << INI
[binaries]
c = [$(list "${launcher[@]}" "$TOOLS-clang")]
cpp = [$(list "${launcher[@]}" "$TOOLS-clang++")]
ar = '$LLVM_MINGW_DIR/bin/llvm-ar'
strip = '$LLVM_MINGW_DIR/bin/llvm-strip'
windres = '$TOOLS-windres'
pkg-config = 'pkg-config'
nasm = 'nasm'

[host_machine]
system = 'windows'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
INI
meson_target=(--cross-file "$WORK/windows.ini")
cmake_target=(
  -DCMAKE_SYSTEM_NAME=Windows
  -DCMAKE_SYSTEM_PROCESSOR=x86_64
  -DCMAKE_C_COMPILER="$TOOLS-clang"
  -DCMAKE_RC_COMPILER="$TOOLS-windres"
)

with_angle_headers() {
  unpack sdl
  mkdir -p "$PREFIX/include"
  cp -R "$WORK"/sdl/src/video/khronos/{EGL,GLES2,GLES3,KHR} "$PREFIX/include/"
  cp "$HERE/eglext_angle.h" "$PREFIX/include/EGL/"
}

with_angle_headers
with_cmake zlib -DZLIB_BUILD_SHARED=OFF -DZLIB_BUILD_TESTING=OFF
# zlib gives its static library a name of its own on Windows, where nothing looks for it.
cp "$PREFIX/lib/libzs.a" "$PREFIX/lib/libz.a"
with_cmake win-iconv -DWIN_ICONV_BUILD_SHARED=OFF -DWIN_ICONV_BUILD_EXECUTABLE=OFF
with_libraries
with_ffmpeg --enable-cross-compile --target-os=mingw32 --arch=x86_64 --pkg-config=pkg-config \
  --ar="$LLVM_MINGW_DIR/bin/llvm-ar" --ranlib="$LLVM_MINGW_DIR/bin/llvm-ranlib" \
  --nm="$LLVM_MINGW_DIR/bin/llvm-nm" --strip="$LLVM_MINGW_DIR/bin/llvm-strip" --windres="$TOOLS-windres" \
  --enable-w32threads --enable-d3d11va --disable-filter=ddagrab,gfxcapture \
  --extra-libs="-lmbedtls -lmbedx509 -lmbedcrypto -lpthread -lbcrypt -lws2_32"
export CFLAGS="$CFLAGS -I$PREFIX/include" CXXFLAGS="$CXXFLAGS -I$PREFIX/include"
# Meson looks for iconv in the folders of the compiler alone.
export LDFLAGS="-L$PREFIX/lib -liconv -lc++ -lunwind -lpthread -static -Wl,--gc-sections -Wl,-s"
with_mpv -Dgl-win32=enabled -Degl-angle=enabled -Dd3d-hwaccel=enabled -Dwasapi=enabled -Dwin32-threads=enabled
