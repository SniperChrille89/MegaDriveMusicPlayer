# Sonic Soundtracker Desktop v0.42 — initial ROM-driven stage-music discovery

**Status: experimental ROM-analysis integration, not full sound-driver support.**

## What changed

- Sonic 3 standalone no longer reuses a curated Sonic 3 & Knuckles Sound Test track list.
- The ROM catalog now reads 32 raw zone/act music-command slots beginning at **$4680** from the imported standalone Sonic 3 cartridge. This location is documented for the original game, but the scanner may reject regional revisions, hacks and unsupported layouts.
- Values come directly from the user's ROM. The UI shows them with hex IDs. Repeated commands are de-duplicated and impossible/blank entries are skipped.
- Zone labels for the first 14 slots are **provisional context labels** (not extracted from title-card graphics). Remaining slots are marked *unverified*.
- A standalone command-line scanner `mda_sonic_music_scan` prints all detected IDs from a user's Sonic 3 ROM even when its Z80 playback bootstrap is not yet compatible. The Windows GUI still refuses to switch to an incompatible playback session.
- If the table looks invalid, the program shows no fabricated Sonic 3 track list. The known-good Sonic 3 & Knuckles catalog is untouched.
- Separate reading of the remaining sound driver music pointer tables (bosses, credits, jingles etc.) is required before this can produce a *complete* automatic soundtrack list.
- Sonic 3 standalone playback also still requires its original Z80 bootstrap to pass the existing compatibility check; the table parser alone doesn't guarantee audible output.

## Verification

`cmake -S . -B build -DBUILD_TESTING=ON -DMDA_ENABLE_Z80=OFF`
`cmake --build build --target mda_test_rom_catalog`
`ctest --test-dir build -R rom_catalog --output-on-failure`

A synthetic ROM test verifies that changing a command byte at `$4680` changes the discovered music ID. The test deliberately does **not** claim that a real Sonic 3 game ROM has passed.

**Do not bundle or distribute Sega ROMs or driver binaries.**

## CLI discovery on desktop

`mda_sonic_music_scan path/to/your/sonic3.bin`

This command lists any detected IDs without running the soundtrack. For builds on Windows, the executable is produced by CMake alongside other tools.
