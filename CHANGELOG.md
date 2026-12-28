# X7 port changelog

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
