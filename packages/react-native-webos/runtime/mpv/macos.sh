# libmpv.2.dylib for a Mac with Apple silicon, decoding with VideoToolbox into the textures of
# ANGLE, whose headers SDL carries (docs/reference/macos-computer.md, section 4). macOS' own zlib
# and iconv stay outside: every version has them.
# shellcheck shell=bash disable=SC2034,SC2154,SC2153

# The oldest macOS an app runs on (runtime/CMakeLists.txt).
export MACOSX_DEPLOYMENT_TARGET=14.0
export CC="$launcher clang" CXX="$launcher clang++"
export CXXFLAGS="$CFLAGS"
# Homebrew's libraries are not on every Mac.
export PKG_CONFIG_LIBDIR="$PREFIX/lib/pkgconfig"
cmake_target+=(-DCMAKE_C_COMPILER=clang -DCMAKE_FIND_FRAMEWORK=NEVER -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew)

with_angle_headers
with_libraries
with_ffmpeg --enable-videotoolbox --extra-libs="-lmbedtls -lmbedx509 -lmbedcrypto"
# Told to prefer static libraries, Meson finds macOS' own iconv only where the flags name it, and
# libplacebo has C++ in it that mpv, linked by a C compiler, does not know of.
export CFLAGS="$CFLAGS -I$PREFIX/include" LDFLAGS="-L$PREFIX/lib -liconv -lc++ -Wl,-dead_strip"
unpack mpv
cp "$HERE/hwdec_mac_gl.c" "$WORK/mpv/video/out/hwdec/"
with_mpv -Dcoreaudio=enabled -Dvideotoolbox-gl=enabled
library="$PREFIX/lib/libmpv.2.dylib"
strip -x "$library"
install_name_tool -id "@rpath/libmpv.2.dylib" "$library"
