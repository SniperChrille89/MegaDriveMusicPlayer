# Sonic Soundtracker Desktop v0.47 — verified Sonic 3 stage music titles

## What changed
Sonic 3 standalone ROM discovery now maps **all 48 slots** of `LevelMusic_Playlist` at ROM offset `$4680` to names documented by Sonic Retro's `s3.asm` disassembly (`LevelMusic_Playlist`). It still reads the actual music command IDs from the imported ROM and groups duplicate references into 32 tracks for the supplied Sonic 3 (E) ROM. For modified ROMs, the name reflects the slot's level/bonus role rather than claiming the underlying audio has not changed.

The 14 Sonic 3 stage tracks retain their labels. The remaining discovered command IDs now receive the zone/music identity attached to each table slot: Mushroom Hill, Sandopolis, Lava Reef, Sky Sanctuary, Death Egg, Doomsday, Special Stage, Azure Lake, Balloon Park, Desert Palace, Chrome Gadget, Endless Mine, Gumball, and Slot Machine. **S&K stage slots exist in Sonic 3's table, but are reserved and should not be mistaken for playable S&K music in Sonic 3 standalone.** These entries are marked `(S&K reserved)`.

## Limits
These are **documented slot names**, not ASCII song names extracted from ROM and not verification of the full soundtrack's audio data. Sonic 3 playback remains unimplemented (scan-only). Additional music, including the title screen, miniboss, credits and other non-level music, requires sound driver / call-site discovery. Existing S3K playback and stereo/mono code are unchanged. No Sega ROM included.

Reference: https://github.com/sonicretro/skdisasm/blob/master/s3.asm (search `LevelMusic_Playlist:`).

## Tests
Portable CMake `mda_test_rom_catalog` verifies names and that IDs still come from ROM bytes; Windows UI must be tested on Windows / GitHub Actions.
