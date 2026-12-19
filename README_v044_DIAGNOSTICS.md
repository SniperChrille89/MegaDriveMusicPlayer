# Sonic Soundtracker Desktop v0.44 — diagnostics

This version addresses the screenshot where a Sonic 3 import displayed `This ROM's original sound driver is not implemented yet` with `Discovered music IDs: 0`.

## Changes

- Normalizes ROM header titles to recognize `SONIC3`, `SONIC-3`, `SONIC 3`, etc.
- In scan-only mode, displays **actual domestic and overseas title, product code, region, detected game profile, and scanner reason**.
- Adds test cases for compact/hyphenated titles.
- Does **not** claim Sonic 3 playback works. The current `$4680` byte scanner is experimental; 0 IDs can also mean the current hardcoded table layout/validation is wrong. The raw original ROM bytes must be examined before adapting further.
- Leaves existing Sonic 3 & Knuckles engine unchanged.

## Next diagnostic

Import the Sonic 3 ROM. Photograph/copy the full diagnostic dialog and send it back; it will reveal whether the ROM header matches an expected game. You may instead run `mda_sonic_music_scan <ROM-path>`; do not share commercial ROM bytes if you prefer not to.
