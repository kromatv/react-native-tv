# libmpv.so.2 for a Linux computer. libva, libdrm, libgbm, EGL and libpulse stay the computer's:
# they talk to its driver and its sound server.
# shellcheck shell=bash disable=SC2034,SC2154

export CC="$launcher clang" CXX="$launcher clang++"
export CFLAGS="$CFLAGS -fPIC"
export CXXFLAGS="$CFLAGS"
cmake_target+=(-DCMAKE_C_COMPILER=clang)

clang -O2 -ffunction-sections -fPIC -c "$HERE/../linux/older_glibc.c" -o "$PREFIX/older_glibc.o"

with_libraries
with_meson libdisplay-info
with_ffmpeg --enable-vaapi --enable-libdrm --extra-libs="-lmbedtls -lmbedx509 -lmbedcrypto -lpthread -lm"
export LDFLAGS="-L$PREFIX/lib -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,-s -Wl,-z,defs"
LDFLAGS+=" -Wl,--push-state,-Bstatic -lstdc++ -lgcc_eh -Wl,--pop-state $PREFIX/older_glibc.o"
with_mpv -Degl=enabled -Ddrm=enabled -Dgbm=enabled -Degl-drm=enabled -Dvaapi=enabled -Dvaapi-drm=enabled \
  -Dpulse=enabled
