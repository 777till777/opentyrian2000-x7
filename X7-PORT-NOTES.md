# OpenTyrian2000 / X7 Game 1.1 alpha

Source: https://github.com/KScl/opentyrian2000 (master source archive fetched 2026-12-26). Original tarball SHA-256: 7c52526581c0985f3ff280722f09deffa7bc3f2ca8a000f2b2fc7f2c94191b7f. Full GPL source and build script are included here. Engine data is not included.

Changes: src/x7_backend.[ch], src/video.c, src/keyboard.c, src/loudness.c, src/config.c, src/opentyr.c. The backend selects X7's installed TF_DRIVER shared library, converts VGA's indexed pixels to RGB565 for the device driver, uses the documented joy_key interface, and sends 48 kHz S16 stereo to the device driver via an audio thread. Saves use X7_SAVE_DIR. The port uses the system SDL2 for timers, events, surfaces and threads, not graphics or audio output. Network mode disabled. Build used Bootlin mips32el glibc stable 2024.05-1 (GCC 13.3) and SDL2 2.32.10 headers/shared library for linking; the X7 firmware supplies the runtime SDL2.

Target: R36SX V2.6 running X7 Game 0.6.0-rc2 (latest hardware testing reported by the tester). The port was initially developed against the 0.5.0-rc4 native port sandbox. V2.7/V3.0 hardware is not confirmed. Build is o32 MIPS32r2 little-endian hard float FPXX with 16 KiB PT_LOAD alignment. Requires the system's MIPS glibc and SDL2. This is not a general desktop executable or an ArkOS/PortMaster package.

ABI specification (tested firmware): https://github.com/MarsInsanity/X7Game/blob/v0.6.0-rc2/docs/PORTS-PLAN.md
Original development ABI: https://github.com/MarsInsanity/X7Game/blob/v0.5.0-rc4/docs/PORTS-PLAN.md

Verification: QEMU user-mode 74Kf: --help exits successfully; --x7-selftest uses X7's actual x7-tfdriver source compiled in synthetic device test mode, displays RGB565 color bars through the framebuffer driver, writes zero-only PCM silence, and exits cleanly. Separate SYSV shared memory input test confirmed Space press/release and overlapping shoulder-button aliases. X7's original portcfg validator accepts the ELF and config; the missing-data gate reports missing files. No actual game assets or protected soundtrack were downloaded, embedded, or played. These were the initial synthetic tests; subsequent physical testing on R36SX confirmed actual gameplay, the audio fix and on-screen keyboard. Panel refresh/tearing and quantitative performance were not independently measured. Ports are saved by the original game, not RetroArch save states.


## Alpha 0.2 / 0.3

Alpha 0.2 fixed streaming audio by removing redundant pacing on the blocking
ALSA stream and handling short/failed driver writes. Physical R36SX testing
confirmed that the periodic audio stutter was gone.

Alpha 0.3 adds an asset-independent RGB565 controller keyboard, opened by
Y (Tab) on the title, manual save-name and high-score-name screens.
The original text limits and save format are retained. In a level, holding Y
for 800 ms opens a key-chord selector; selected keys are passed for one call
to the original game hotkey handler and then released. Button states are
suppressed until physical release after dismissal. A short Y still maps to
Tab. No game data is bundled; no original game code is replaced for secrets.
The build uses the extracted Debian bookworm GCC 12 MIPS cross-toolchain,
SDL2 2.32.10, o32 little-endian MIPS32r2 hard-float FPXX and 16 KiB alignment.
The X7 runtime supplies SDL2 and glibc. Test sources in tests/ exercise
mock ALSA and real SysV shared-memory controller input in MIPS QEMU. The
keyboard integration at the game screens is compiled and later tested
on physical R36SX hardware, as reported by the tester.

## 1.0 alpha

User-confirmed 0.3 works on physical R36SX. This release changes only the
virtual keyboard bindings: A adds a letter or toggles a virtual key; X adds
a space. Physical gameplay and original game menus keep their previous
assignments. Documentation, overlay prompts and synthetic MIPS tests
were updated.

## 1.1 alpha — rendering and diagnostics

Hoist horizontal/vertical buffer clipping out of the per-pixel background
loop; use the opaque copy path only for the cleared base layer. Preserve
transparent and blend semantics for secondary layers. Convert 200 rows
once, duplicating each first-of-five row for 4:3 in cached RAM. No kernel
or driver changes, CPU clock changes, game-speed/timer changes, or audio
changes. The original debug chord displays a one-second per-frame profile:
FPS, game/other time, pacing wait, RGB conversion, driver present wall time.
Profiling is inactive by default.

Synthetic MIPS QEMU tests: 5,400 identical randomized pixel comparisons,
exact RGB565 with both aspect modes and padded pitch; profiler update/reset
and keyboard regression. Example synthetic per-background frame times:
old transparent 1.105 ms, new opaque 0.198 ms, new transparent 0.177 ms;
old blend 1.370 ms, new blend 0.261 ms. These are emulator-only relative
measurements, NOT performance on real R36SX or a full-game benchmark.
Actual FPS depends on the game, audio, display driver, screen refresh and
X7 firmware. The tester reports testing the latest builds on R36SX V2.6
with X7 0.6.0-rc2; specific FPS figures for 1.1 remain to be measured.
Use the diagnostic overlay for on-device comparison.

## Public distribution

This is an independent downstream source snapshot of OpenTyrian2000, not an
official build from its upstream project or from X7 Game OS. Upstream
copyright and license notices are retained. Game engine files are
GPL-2.0-or-later; X7-specific source, test sources, package metadata and
original port artwork are distributed under the same license. The X7
firmware supplies the separately distributed system driver and SDL2 shared
library; neither is bundled. The desktop upstream files remain for reference.
The published binary corresponds to the 1.1 alpha source; changes made while
preparing the publication kit are documentation, license notices, metadata,
and a synthetic test name, not gameplay or executable changes.

## 1.2 alpha

SELECT emits a dedicated F13 marker, separate from the original Tab/Escape.
Only supported game screens open the on-screen keyboard. In flight SELECT
opens the chord selector immediately; Y toggles Tab within it. All modal
inputs are suppressed until released. B and X swap roles, including space and cancel in the keyboard. A (Space) also confirms the save-name
and high-score-name dialogs. No changes to binary save formats or gameplay physics.

## 1.3 beta

The virtual keyboard has an insertion caret and protects clearing the line with a deliberate one-second R1 hold. L2/R2 move the caret, L1 backspaces and Y forward deletes. In chord mode, L2 and R2 preset Help/FPS respectively; START commits once. The selected keys are shown as text as well as highlighted in the grid. SDL keyboard state now tracks all held keys independently of the engine's one-shot key flags. No timing, audio or save-format change.

### Sprite rendering optimization
During each Sprite2 sheet load, a bounded validation pass marks sprites whose
compressed command geometry fits 12×14 and whose commands remain inside the
sheet. One byte per sprite plus an owning count is stored alongside the sheet;
no decoded graphics are cached. The opaque draw fast path is selected only
when the validated geometry fits the surface with matching pitch. All other
draws retain the original path. A separate opaque clipped path clips each run
once. Filtered/blended/darkened modes are unchanged. Metadata is freed with
the associated sheet and failed allocation falls back to the original path.
Tests compare 14,400 synthetic full frames including nonstandard geometry and
edges, and verify cleanup/fallback. CPU-time MIPS QEMU final repeated timings
showed 1.20–1.25× for opaque gameplay sprites, 1.24–1.31× for opaque clipped
sprites. They do not establish real device FPS improvement.
The `--x7-no-fast-sprites` startup argument disables prevalidation for A/B
tests; clipped run optimization remains enabled. No OS modifications.

## 2.0 RC

The X7 native backend has never switched display windows or used the desktop
scaling algorithms. The graphics setup now exposes only its two real output
modes: 8:5 raw (320x200) and 4:3 CRT (320x240). Older Center/Integer config
values normalize to 4:3 with identical output; existing Fit 8:5/Fit 4:3 config
names remain supported. No changes to the game data, save format, controls,
audio or renderer optimizations. This public build has no language catalogs
or translated game content. Physical RC testing remains pending.
