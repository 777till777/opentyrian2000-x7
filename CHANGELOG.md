# X7 port changelog

## 2.0 RC — 2026-12-28
- Simplified Graphics options to Aspect Ratio: 8:5 raw or 4:3 CRT. Removed nonfunctional desktop Display and Scaler controls.
- Existing Center and Integer config values normalize to 4:3; Fit 8:5 and Fit 4:3 retain their output.
- Retains 1.3 beta controls, save format, audio and sprite optimizations.
- Public English game interface; no translated game assets or language catalogs.
- Physical verification of this RC remains pending.

## 1.3 beta — 2026-12-28
- Added a text caret, insertion, backspace and forward delete.
- R1 must be held for one second to clear; early release or another key cancels.
- Key-chord selection summary and Help/FPS presets (L2/R2, then START).
- Fixed aggregate keydown state when one of multiple buttons is released.
- Prevalidated opaque Sprite2 fast path for fully contained 12×14 sprites; original fallback for edge or nonstandard geometry. Optimized clipped opaque runs.
- Audio regression test: 96,000 synthetic PCM samples verified with partial writes.
- Added `--x7-no-fast-sprites` to disable prevalidation for comparison testing.
- The tester reported that the private candidate worked on R36SX V2.6 / X7 0.6.0-rc3; the public release finalizes the label and documentation.


## 1.2 alpha — 2026-12-28
- SELECT opens text entry or the in-game key chord selector; Y is a separate Tab.
- B maps to Enter, X maps to Escape; SELECT or X cancels the on-screen keyboard.
- Y toggles Tab in the chord selector; A and B confirm name dialogs.
- The tester confirmed the revised controls on a physical R36SX; release label and documentation finalized.

## 1.1 alpha — 2026-12-27
- Optimized background tiles and palette-to-RGB565 conversion.
- Added live one-second FPS and timing diagnostics via the F10 + Backspace chord.
- No changes to game pacing, audio, or save format.
- First public prerelease.

## 1.0 alpha
- A selects symbols and keys on the virtual keyboard; X inserts a space.
- Retained original gameplay and menu controls.

## 0.3 alpha
- Controller-driven text entry on title, save-name and high-score screens.
- Long Y opens a virtual key-chord selector.

## 0.2 alpha
- Fixed periodic audio stutter by removing redundant pacing of the blocking audio stream.
- Handled short audio writes.

## 0.1 alpha
- First native MIPS32r2 build, X7 RGB565/PCM driver, controller input and saves.


## 2.1 RC test
Options now offers Controls Guide instead of desktop joystick, keyboard and mouse settings. The same read-only, three-page reference is available from the mission pause/options menu. D-pad left/right changes pages; X or SELECT returns. No controller bindings, original game data, or save formats have changed.
