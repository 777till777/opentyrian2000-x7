# OpenTyrian2000 for X7 Game OS

**1.1 alpha · unofficial native port for R36SX (HiChip E3100)**

Play the DOS shoot-'em-up Tyrian 2000 through its open-source engine on X7 Game OS, without DOS emulation. This is a community downstream port of [OpenTyrian2000](https://github.com/KScl/opentyrian2000), not an official X7 or upstream release.

## Download and install

1. Open [Releases](../../releases) and download the installable `OpenTyrian2000-X7-1.1-alpha.zip` asset (not GitHub's automatically generated source ZIP).
2. Extract it, then merge its `roms` directory into the root of the **X7DATA** partition.
3. Copy the original Tyrian **2000** game data from your own copy into `X7DATA/roms/ports/opentyrian2000/data/`. Use lowercase filenames. [Upstream information about required data](https://github.com/KScl/opentyrian2000). Tyrian 2.1 data is not compatible.
4. Launch **Games → Ports → OpenTyrian2000 (X7 1.1 alpha)**. Rescan or restart if needed.

The game data, including its soundtrack, is not included. The firmware and bootloader are not modified. Back up your saves and old binary before upgrading; keep your existing data and saves directories.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move / navigate |
| A | Fire |
| X | Enter / toggle rear weapon mode |
| B / SELECT | Escape / options |
| START | Pause |
| Y | Tab |
| L1 / L2 | Left sidekick |
| R1 / R2 | Right sidekick |
| FN | X7 system menu |

Press **Y** in a name-entry field or on the title screen to open the virtual keyboard. D-pad moves, **A** selects, **X** inserts a space, **L1** deletes, **R1** clears, **START** accepts, **B/SELECT/Y** cancels.

![Synthetic preview of the virtual keyboard](docs/keyboard-preview.png)

In a level, hold **Y** for about 0.8 seconds to open the virtual key-chord selector. Choose keys with A and send them once with START.

Between missions, select Options → Save Game, select a slot with X, use Y to enter a name and START to accept, then confirm the original dialogs with X. The LAST LEVEL slot is the game's checkpoint, not a savestate.

## Status

- The initial builds and audio stutter fix were play-tested by a R36SX user; the on-screen keyboard worked on hardware.
- Version 1.1 improves background rendering and RGB565 conversion. The rendering changes were checked using 5,400 randomized pixel comparisons and synthetic MIPS QEMU tests; full-game FPS on real hardware remains to be measured.
- Targets the X7 Game OS 0.5.0-rc4 native port ABI. Other firmware versions and devices (including standard RK3326 R36S, stock firmware and TreeFrogUI) are not claimed compatible.
- Multiplayer networking is disabled. This is an alpha, not a complete compatibility guarantee.

## Performance and reporting issues

Hold Y in a mission, select **F10** and **BKSP** with A, then press START. The same chord disables the display. Its rolling FPS and GAME/WAIT/RGB/LCD timings are also available in `X7DATA/system/logs/last-game.log` (lines beginning `x7-perf:`). Game speeds are unchanged from upstream. See [documentation](packaging/README-EN.txt).

If something fails, open an issue with your device model, hardware revision if known, exact X7 version, game speed, detail settings, steps, and relevant log lines. Do not attach game data, save files, or private information.

## Build and source

See [BUILD.md](BUILD.md) for cross-compilation, [X7-PORT-NOTES.md](X7-PORT-NOTES.md) for technical details and provenance, and [CHANGELOG.md](CHANGELOG.md) for changes. An installable package also contains corresponding source and the GPL license.

## Credits and license

- [OpenTyrian](https://github.com/opentyrian/opentyrian) and its development team.
- [OpenTyrian2000](https://github.com/KScl/opentyrian2000), Kaito Sinclaire and contributors.
- Original Tyrian creators for the game.
- [X7 Game OS](https://github.com/MarsInsanity/X7Game), its maintainer and contributors, for the firmware and native port interface.

The port was developed and tested with AI-assisted engineering and physical-console feedback. The open-source engine and X7 changes are distributed under GPL-2.0-or-later; see [COPYING](COPYING) and the preserved [upstream README](README). Original game data is separate.
