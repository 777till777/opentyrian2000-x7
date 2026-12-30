# OpenTyrian2000 for X7 Game OS

**2.1 RC TEST · unofficial native MIPS port for R36SX**

**Hardware tested with earlier builds:** R36SX with stock firmware revision V2.6, running X7 Game OS [0.6.0-rc3](https://github.com/MarsInsanity/X7Game/releases/tag/v0.6.0-rc3). Prior alpha builds also ran on [0.6.0-rc2](https://github.com/MarsInsanity/X7Game/releases/tag/v0.6.0-rc2).

Play the DOS shoot-'em-up Tyrian 2000 through its open-source engine on X7 Game OS, without DOS emulation. This is a community downstream port of [OpenTyrian2000](https://github.com/KScl/opentyrian2000), not an official X7 or upstream release.

## Download and install

1. Open [Releases](../../releases) and download the installable `OpenTyrian2000-X7-2.1-rc-test.zip` asset (not GitHub's automatically generated source ZIP).
2. Extract it, then merge its `roms` directory into the root of the **X7DATA** partition.
3. Obtain the original Tyrian **2000** game data from [the freeware ZIP recommended by OpenTyrian2000](https://www.camanis.net/tyrian/tyrian2000.zip) or from a legally obtained copy (for example [GOG](https://www.gog.com/en/game/tyrian_2000)). Extract the data files into `X7DATA/roms/ports/opentyrian2000/data/`, using lowercase filenames. Tyrian 2.1 data is not compatible. The data is distributed separately from the GPL engine; see the [upstream README](https://github.com/KScl/opentyrian2000).
4. Launch **Games → Ports → OpenTyrian2000 (X7 2.1 RC TEST)**. Rescan or restart if needed.

The game data, including its soundtrack, is not included. The firmware and bootloader are not modified. Back up your saves and old binary before upgrading; keep your existing data and saves directories.

## Controls

**Changed in 1.2:** B and X have exchanged roles; SELECT is the dedicated keyboard button. Y is Tab only.

| Button | Action |
| --- | --- |
| D-pad | Move / navigate |
| A | Fire |
| B | Enter / toggle rear weapon mode |
| X | Escape / options |
| SELECT | Open keyboard / key chords |
| START | Pause |
| Y | Tab |
| L1 / L2 | Left sidekick |
| R1 / R2 | Right sidekick |
| FN | X7 system menu |

Press **SELECT** in a name-entry field or on the title screen to open the text keyboard. D-pad moves across the keyboard; **A** inserts a character, **B** inserts a space, **L2/R2** move the text caret left/right, **L1** backspaces and **Y** deletes the character at the caret. Hold **R1** for one second to clear the line; releasing early or pressing another button cancels the clear. **START** accepts, **X/SELECT** cancels.

![OpenTyrian2000 X7 1.3 beta text keyboard](https://raw.githubusercontent.com/777till777/opentyrian2000-x7/v1.3-beta/docs/keyboard-preview.png)

In a level, press **SELECT** to open the key-chord selector. The selected keys are listed above the grid. **A** toggles a key, **Y** toggles Tab, **L1** clears the selection; **L2** selects the F1 help preset and **R2** selects the F10+Backspace FPS preset. Press **START** to send the selected keys once. **X/SELECT** cancels.

![OpenTyrian2000 X7 1.3 beta FPS key-chord preset](https://raw.githubusercontent.com/777till777/opentyrian2000-x7/v1.3-beta/docs/key-combo-preview.png)

Between missions, select Options → Save Game, select a slot with B, use SELECT to enter a name and START to accept, then confirm the original dialogs with A or B. The LAST LEVEL slot is the game's checkpoint, not a savestate.

## Status

- 2.0 RC: removes nonfunctional desktop Display and Scaler options. Graphics → Aspect Ratio offers 8:5 (raw 320×200) or 4:3 (original CRT proportions, 320×240). Legacy Center and Integer settings load as 4:3. Public game interface remains English; no language catalogs or game assets are included. Existing saves, controls and renderer optimizations are retained. RC verification is synthetic; physical testing of this specific build remains pending.

- 1.3 beta: improved text editing, key-chord presets, multi-key input handling and experimental sprite rendering optimization. The tester reported that the 1.3 candidate worked on their physical R36SX. Release label and documentation finalized; full-game FPS and broader compatibility are not measured.

- The 1.2 test build was play-tested on the physical R36SX, and the tester confirmed the revised controls worked and felt more intuitive. The 1.2 alpha package changes only the release label and documentation from that tested build.

- Alpha builds were play-tested on a physical R36SX V2.6. The tester confirmed the audio stutter fix and on-screen keyboard, and reported testing prior alpha builds on X7 Game OS 0.6.0-rc2. The 1.3 candidate was tested after upgrading to 0.6.0-rc3.
- Version 1.1 improves background rendering and RGB565 conversion. The rendering changes were checked using 5,400 randomized pixel comparisons and synthetic MIPS QEMU tests; full-game FPS on real hardware remains to be measured.
- Uses the X7 native port ABI; originally developed against 0.5.0-rc4 and tested with 0.6.0-rc2 and 0.6.0-rc3. The V2.7/V3.0 variants, other firmware versions, standard RK3326 R36S, stock firmware and TreeFrogUI are not confirmed compatible.
- Multiplayer networking is disabled. This is a release candidate, not a complete compatibility guarantee.

## Performance and reporting issues

Press SELECT in a mission, then **R2** for the FPS preset and **START** to send it (or select **F10** and **BKSP** manually with A). The same chord disables the display. Its rolling FPS and GAME/WAIT/RGB/LCD timings are also available in `X7DATA/system/logs/last-game.log` (lines beginning `x7-perf:`). Game speeds are unchanged from upstream. The port prevalidates small opaque sprites at load time; fully contained validated sprites use a fast path, with the original renderer for edge cases and nonstandard shapes. In CPU-time MIPS QEMU microbenchmarks, opaque rendering was about 1.20–1.25× faster in the final repeated tests (not full-game FPS); 14,400 synthetic full-frame comparisons passed. For a physical A/B comparison, add `"--x7-no-fast-sprites"` to the native port config.json launch args to disable prevalidation, then restart; remove that argument to restore the default. No change to firmware or saves. See [documentation](packaging/README-EN.txt).

If something fails, open an issue with your device model, hardware revision if known, exact X7 version, game speed, detail settings, steps, and relevant log lines. Do not attach game data, save files, or private information.

## Build and source

See [BUILD.md](BUILD.md) for cross-compilation, [X7-PORT-NOTES.md](X7-PORT-NOTES.md) for technical details and provenance, and [CHANGELOG.md](CHANGELOG.md) for changes. An installable package also contains corresponding source and the GPL license.

## Credits and license

- [OpenTyrian](https://github.com/opentyrian/opentyrian) and its development team.
- [OpenTyrian2000](https://github.com/KScl/opentyrian2000), Kaito Sinclaire and contributors.
- Original Tyrian creators for the game.
- [X7 Game OS](https://github.com/MarsInsanity/X7Game), its maintainer and contributors, for the firmware and native port interface.

**Lead developer of this X7 port:** ChatGPT (OpenAI), responsible for the port implementation, optimization, builds, and automated tests.

**Project initiator, direction and physical-console testing:** [777till777](https://github.com/777till777).

This attribution applies to the X7 port only; the original game and upstream OpenTyrian/OpenTyrian2000 engine retain their original credits. The open-source engine and X7 changes are distributed under GPL-2.0-or-later; see [COPYING](COPYING) and the preserved [upstream README](README). Original game data is separate.


## 2.1 RC test
Options now offers Controls Guide instead of desktop joystick, keyboard and mouse settings. The same read-only, three-page reference is available from the mission pause/options menu. D-pad left/right changes pages; X or SELECT returns. No controller bindings, original game data, or save formats have changed.

![New X7 control reference, captured from MIPS QEMU](docs/controls-guide-preview.png)
