#!/bin/sh
# Rebuild against a cross-compiled SDL2 shared library. No game data needed.
set -eu
cd "$(dirname "$0")"
: "${MIPS_CC:?Set MIPS_CC to the MIPS32r2 little-endian glibc GCC executable}"
: "${SDL2_SOURCE:?Set SDL2_SOURCE to the unpacked SDL2 source directory}"
: "${SDL2_BUILD:?Set SDL2_BUILD to a configured/built MIPS SDL2 directory}"
make -j "${JOBS:-4}" WITH_NETWORK=false CC="$MIPS_CC" \
  VCS_IDREV='printf x7-port-2.1-rc-test' \
  SDL_CPPFLAGS="-I$SDL2_BUILD/include -I$SDL2_SOURCE/include" \
  SDL_LDFLAGS="-L$SDL2_BUILD/build/.libs" SDL_LDLIBS='-lSDL2' \
  CFLAGS='-O2 -march=mips32r2 -mtune=74kf2_1 -mhard-float -mfpxx -Wall -Wextra -Wno-format-truncation -Wno-missing-field-initializers' \
  LDFLAGS='-Wl,-z,max-page-size=16384' LDLIBS='-ldl -pthread'
