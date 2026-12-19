# Sonic Soundtracker Desktop v0.45 — verified Sonic 3 ROM scanning

This version uses a locally inspected European Sonic the Hedgehog 3 ROM (`GM MK-1079 -00`) as a **test reference**, without bundling or distributing any ROM.

## Findings

- ROM header: `SEGA GENESIS`; overseas title is `SONIC THE             HEDGEHOG 3` (two padded fields); product ID `GM MK-1079 -00`.
- `LevelMusic_Playlist` starts at ROM offset `$4680` for this cartridge.
- The 48-byte table occupies `$4680`–`$46AF` and contains 32 unique byte values in the observed original European ROM.
- The first 14 slots correspond to Angel Island through Launch Base acts 1/2. Later slots are left conservatively labelled by index; no unsupported assertion that they all correspond to playable standalone Sonic 3 stages.
- Additional boss, title, SFX and Sound Test sequences are not fully discovered by this table.
- Sonic 3 playback remains **scan-only**; the original Sonic 3 driver bootstrap has not been implemented. Do not feed Sonic 3 ROM to the S3K stream.

## Changes

- Read and de-duplicate the complete 48-entry stage/act table instead of 32 entries.
- Expanded portable catalog test with **small synthetic fixture** reproducing header spacing and the 48-byte stage table. No copyrighted game content beyond these tiny metadata/test bytes, and no actual ROM bundled.
- Original S3K renderer, WAV export and Android project remain untouched.

## Local verification performed

The actual uploaded Sonic 3 (E) ROM was examined locally and used to validate the scanner, but is NOT inside this project archive.

Build the portable catalog and scanner targets with CMake, or build the full desktop app through your normal GitHub Actions Windows workflow. Windows UI has not been run here.
