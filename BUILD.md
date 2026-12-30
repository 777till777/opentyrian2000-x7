# Building the X7 native port (Linux)

The release was cross-compiled with Debian bookworm GCC 12 for MIPS little-endian, SDL2 2.32.10, glibc, o32 FPXX hard float, and 16 KiB ELF load alignment. The target firmware supplies SDL2 and the X7 driver at runtime. No original game files are needed to build or run synthetic tests.

On a Debian 12 build machine or container (use the equivalent packages on other distributions):

```sh
sudo apt install build-essential gcc-mipsel-linux-gnu libc6-dev-mipsel-cross binutils-mipsel-linux-gnu qemu-user wget unzip zip
```

Get [SDL2 2.32.10](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) from its official release, unpack it alongside this repository, then build its shared library for linking:

```sh
# From the repository root; SDL2-2.32.10 is next to the repository.
ROOT="$PWD"
SDL2_SOURCE="$(realpath ../SDL2-2.32.10)"
SDL2_BUILD="$ROOT/../sdl-build-mips"
mkdir -p "$SDL2_BUILD"
cd "$SDL2_BUILD"
"$SDL2_SOURCE/configure" --host=mipsel-linux-gnu \
  CC=mipsel-linux-gnu-gcc \
  CFLAGS='-O2 -march=mips32r2 -mhard-float -mfpxx' \
  --disable-video-x11 --disable-video-wayland --disable-video-kmsdrm \
  --disable-video-opengl --disable-video-opengles --disable-alsa \
  --disable-pulseaudio --disable-oss --disable-dbus --disable-ibus \
  --disable-hidapi --disable-static --disable-joystick --disable-haptic \
  --disable-sensor --disable-power --disable-video-vulkan \
  --disable-video-directfb --disable-libudev
make -j4
cd "$ROOT"
MIPS_CC=mipsel-linux-gnu-gcc SDL2_SOURCE="$SDL2_SOURCE" \
  SDL2_BUILD="$SDL2_BUILD" ./build-x7.sh
mipsel-linux-gnu-strip opentyrian2000
mipsel-linux-gnu-readelf -h -A -l opentyrian2000
```

Link against the SDL2 shared library, not the host's x86 SDL2. The build script disables networking. The exact original extracted-toolchain environment is not required; other compiler versions may produce different binary hashes.

### Package
Run `./package-x7.sh` from the repository root after building the binary. It produces an installable ZIP, corresponding source tarball inside it, and SHA256SUMS for the ZIP. No runtime game data is copied.

### Synthetic testing
The `tests/` directory contains stand-alone render, keyboard, RGB and silent audio test code. Test against the target SDL2 build under QEMU user mode. The mock drivers exercise the interface without a physical panel or audio output. See the technical notes for measured checks and limitations. Real device play-testing is still required.

### Public 1.1 alpha package verification (2026-12-27)

A clean rebuild using the original GCC 12 cross-toolchain and SDL2 2.32.10
produced a byte-identical stripped executable to the previously delivered
1.1 alpha build:

```
aae02b41751f56f72b2f80a3e3218b1158ec7f694f08ee722252f7725af842c4
```

The ELF header was verified as 32-bit little-endian MIPS32r2/o32, hard-float
FPXX, with 0x4000 PT_LOAD alignment. A MIPS QEMU smoke test passed using a
synthetic framebuffer and silent PCM, with no mock audio underruns. These
checks do not measure full-game FPS on physical hardware.

### 1.2 alpha verification (2026-12-28)

Cross-compiled with the same MIPS toolchain; simulated joy_key test verifies independent SELECT, Y/Tab, X/Escape, B/Enter, held/released controls, name entry, cancellation and key chords. Smoke test passed on QEMU with silent PCM and synthetic framebuffer. The 1.2 test build was also play-tested on R36SX; the tester confirmed the revised controls worked. The 1.2 alpha rebuild changes only the release version string and documentation.

### 1.3 beta verification (2026-12-28)

The MIPS QEMU SysV controller test exercises caret movement, insertion, deletion, length limits, accidental-clear protection and Help/FPS presets. The multikey test verifies partial release, duplicates, modal suppression and independent held-key state. Sprite2 tests compare 14,400 randomized full frames across all twelve draw entry points, including nonstandard geometry, padded pitch, edge bounds and metadata ownership/free/reuse. CPU-time MIPS QEMU benchmark final runs measured about 1.20–1.25× for opaque gameplay sprites and 1.24–1.31× for opaque clipped sprites; timings varied and are not measured hardware FPS. The tester reported that the private 1.3 candidate worked on R36SX V2.6 running X7 0.6.0-rc3; this public rebuild changes only the release label and documentation. Real hardware FPS is not measured.

Audio regression: synthetic 96,000 nonzero samples through the actual audio mixer and stereo PCM backend, with mock driver partial writes, passed in 1.2 and 1.3 (no incorrect samples, no simulated buffer underruns). No original game audio is needed. See tests/audio_regression_test.c and tests/audio_regression_driver.c. These tests do not measure analog output noise.

### 2.0 RC verification (2026-12-28)

Built from public 1.3 beta source with the same MIPS toolchain. The
new `tests/aspect_config_test.c` exercises the actual config loader,
canonical save/reload, picker index/label mappings and JE_showVGA with
`tests/aspect_config_driver.c`. Center/Integer and Fit 4:3 all load as
4:3; Fit 8:5 loads as 8:5. Exact RGB565 pixels and frame dimensions
matched in both modes. The original RGB backend, controls, audio and
save format are unchanged. The 14,400 sprite pixel comparisons passed
again; CPU-time MIPS QEMU performance measurements remain synthetic and
vary by host load. The stripped ELF was checked for MIPS32r2/o32 FPXX
and 0x4000 segment alignment, and the silent-audio self-test passed.
This specific RC has not yet been tested on a physical console.

To run the aspect test after a clean MIPS build, use the same CC,
SDL2 include/library paths and QEMU guest sysroot as the port. Rename
the main symbol in obj/opentyr.o with objcopy --redefine-sym
main=opentyrian_main, link the renamed object and all other obj/*.o
with the test's own main, then compile the test driver as a target
shared library. Launch with TF_DRIVER pointing to that library and
X7_SAVE_DIR pointing to a new empty temporary directory. Never point
this test at real game saves, because it creates and overwrites
opentyrian.cfg.

### 2.1 RC test: controller reference
Cross-build uses GCC 12.2, SDL2 2.32.10 and MIPS32r2/o32 FPXX. The asset-independent `tests/controls_guide_test.c` includes the actual options dispatcher and drives the mission options loop using simulated SysV joy_key inputs. It checks compact menu rows, save/load/back selection, parent-menu retention, page wrapping, press/release isolation, and returning to the mission without changing volume, speed or detail. Compile as a test translation unit *instead of* `obj/game_menu.o`; rename `main` in `obj/opentyr.o` as described above. Link all remaining port objects and SDL2. Compile `tests/controls_guide_driver.c` as a target shared library for TF_DRIVER; run under QEMU with a temporary empty save directory and `GUIDE_CAPTURE_DIR` for RGB565 framebuffer captures. No original assets are required. Run with no argument for 8:5, any argument for 4:3. Physical console testing remains necessary.
