#!/bin/sh
# Synthetic equivalence and benchmark. Set CC and QEMU_RUN if cross-compiling.
# SDL_CFLAGS and SDL_LIBS should refer to target SDL2.
set -eu
cd "$(dirname "$0")/.."
: "${CC:=cc}"
: "${SDL_CFLAGS:=$(sdl2-config --cflags)}"
: "${SDL_LIBS:=$(sdl2-config --libs)}"
exe="$(mktemp)"
trap 'rm -f "$exe"' EXIT
# shellcheck disable=SC2086
$CC ${CFLAGS:--O2} -ffunction-sections -fdata-sections -I src $SDL_CFLAGS tests/sprite_render_test.c src/sprite.c tests/sprite_reference.c -Wl,--gc-sections $SDL_LIBS -lm -o "$exe"
# shellcheck disable=SC2086
${QEMU_RUN:-} "$exe"
