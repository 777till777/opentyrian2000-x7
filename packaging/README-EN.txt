OpenTyrian2000 for X7 Game OS — 2.1 RC TEST
=========================================

Native MIPS32r2 port for R36SX; earlier builds tested on the V2.6 revision running
X7 Game OS 0.6.0-rc3. Prior alpha builds were tested on rc2.
V2.7/V3.0 and other devices are not confirmed.
Not DOSBox, ArkOS, PortMaster or an x86 executable.

2.0 RC simplifies Graphics to Aspect Ratio: 8:5 raw (320x200) or
4:3 CRT (320x240). Nonfunctional desktop Display and Scaler controls
are removed. Legacy Center and Integer settings load as 4:3.
Controls, audio, save format and renderer optimizations are unchanged.
This public build uses the English game interface and has no language
catalogs or translated game content. Physical RC testing is pending.

Versions 0.1–0.3 were play-tested by an R36SX user. Version 0.2 fixed
periodic audio stutter, and 0.3 introduced an on-screen keyboard.
Version 1.0 alpha changed virtual keyboard A/X bindings.
Version 1.1 alpha optimizes background tile drawing and RGB565 conversion
and provides live FPS/timing diagnostics. Full console FPS is unverified.
Version 1.2 alpha separates SELECT (keyboard) from Y (Tab); B/X are swapped. The tester confirmed the revised controls on physical R36SX.
1.3 beta adds caret editing, Help/FPS presets, and a multi-key state fix.
The private 1.3 candidate was play-tested on R36SX; the tester reported
that it worked. The public release finalizes the label and documentation.
The sprite renderer uses
an experimental validated opaque-sprite fast path. 14,400 synthetic
full-frame comparisons matched the original. MIPS QEMU final repeated
CPU-time microbenchmarks measured about 1.20–1.25x opaque rendering;
actual device FPS gains are not verified.
The audio mixer and driver path are unchanged; a synthetic 96,000-sample
regression test passed on both 1.2 and 1.3 with partial writes.
The new bindings were tested with a simulated controller in MIPS QEMU.
Prior alpha builds were tested on R36SX V2.6 / X7 0.6.0-rc2.
The 1.3 candidate was tested on 0.6.0-rc3.
Full-game FPS and broader compatibility are not established.

Installation
------------
1. Merge the archive's roms directory into the root of X7DATA.
2. Copy your own original Tyrian 2000 game data into
   X7DATA/roms/ports/opentyrian2000/data/. Use lowercase filenames.
   The upstream project https://github.com/KScl/opentyrian2000 links to
   the separate freeware archive: https://www.camanis.net/tyrian/tyrian2000.zip
   Alternatively use your own legally obtained copy, e.g. GOG:
   https://www.gog.com/en/game/tyrian_2000
   Tyrian 2.1 data is incompatible. Game data is not GPL-licensed engine code.
3. Launch Games -> Ports -> OpenTyrian2000 (X7 2.1 RC TEST).
   Rescan or restart if it does not appear.

Updates: back up your saved games and old executable, then merge roms
as above. Do not delete data or saves. The port ID remains the same.
No changes to firmware or bootloader are needed.

Controls
--------
D-pad: movement / navigation. A: fire. B: enter / rear weapon mode.
X: escape / in-game options. START: pause. Y: Tab. SELECT: keyboard.
L1/L2: left sidekick; R1/R2: right sidekick. FN: X7 system menu.

On-screen keyboard: press SELECT at the title screen, in the save-name field,
or when entering a high-score name.
D-pad: move; A: insert character; B: space. L2/R2: move text caret.
L1: backspace; Y: forward delete; hold R1 for 1 second to clear.
Release R1 early or press another button to cancel the clear.
START: accept; X/SELECT: cancel. Maximum save name length is 14
characters; high-score name 28. The original font limits characters.

In a level, press SELECT to open the key-chord selector.
D-pad: move; A: toggle a key; L1: clear; L2: Help preset (F1);
R2: FPS preset (F10+Backspace). Selected keys are listed above the grid.
START: send selected keys once;
X/SELECT: cancel. Y toggles Tab in the selector; otherwise Y is Tab.

Save between levels: Options -> Save Game -> select a slot (B).
Press SELECT to type a name, START to accept, and A or B twice to confirm the
original save dialogs. LAST LEVEL is the game's checkpoint, not a save
state. Saves live in X7DATA/saves/ports/opentyrian2000/. Quit through
the game menu rather than the firmware menu to preserve settings.

Performance diagnostics (1.1 alpha)
-----------------------------------
In a level, press SELECT, then R2 and START (or manually choose F10 and BKSP with A).
Toggle off with the same chord. The display updates once a second:
FPS is completed gameplay frames per second; GAME is other game work
and scheduling; WAIT is the original game timer wait; RGB is VGA-to-
RGB565 conversion; LCD is the full X7 video driver call. The last four
are mean milliseconds per frame. Lines are also logged as x7-perf.
For A/B testing, add "--x7-no-fast-sprites" to the launch.args array in
roms/ports/opentyrian2000/config.json to disable sprite prevalidation,
then relaunch. Remove the argument to restore the default. This does not
change saves or firmware. The clipped cursor path stays optimized.
Compare the same level, speed and detail; optionally compare with
music disabled. Long pauses reset the sampling window.

The optimized background functions were tested against the previous
renderer in 5,400 randomized pixel comparisons (opaque, alpha, blend).
The VGA conversion was checked for exact RGB565 pixels at 4:3 and 8:5.
Synthetic MIPS QEMU tests showed faster background routines, not a
measured speedup of the complete game on the console. No pacing,
game logic, controls, save format, audio path or output aspect changed.

Technical notes
---------------
320x200 indexed VGA converted to RGB565, 320x240 4:3 presentation by
default. X7 TF_DRIVER video and 48 kHz stereo PCM output; SYSV joy_key
controller input. SDL2 timers and events. Network mode disabled.
MIPS32r2 little-endian o32 hard-float FPXX, 16 KiB ELF segment alignment.
No original Tyrian game data or music is bundled.

Source code and licensing
-------------------------
OpenTyrian2000 is GPL-2.0-or-later. The full corresponding port source,
test sources, and build script are in OpenTyrian2000-x7-source.tar.gz.
See COPYING. Upstream: https://github.com/KScl/opentyrian2000
X7 Game OS: https://github.com/MarsInsanity/X7Game

If reporting issues, provide the X7 version, hardware revision, and
X7DATA/system/logs/last-game.log. Please distinguish this X7-specific
port from the upstream OpenTyrian2000 project.


## 2.1 RC test
Options now offers Controls Guide instead of desktop joystick, keyboard and mouse settings. The same read-only, three-page reference is available from the mission pause/options menu. D-pad left/right changes pages; X or SELECT returns. No controller bindings, original game data, or save formats have changed.
