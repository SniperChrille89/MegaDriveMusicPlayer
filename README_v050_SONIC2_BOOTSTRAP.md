# Sonic Soundtracker Desktop v0.50 - Sonic 2 driver analysis

- Added `findSonic2Z80Bootstrap()` to identify the Sonic 2 68000 Saxman decompression routine, locate the compressed driver through a PC-relative pointer and decode it into 8 KiB Z80 RAM.
- Added `mda_test_sonic2_bootstrap` regression test.
- **No Sonic 2 playback yet.** The GUI continues to safely show Sonic 2 as scan-only. The Sonic 2 music queue is at `$1B88` (not S3K `$1C0A`), with game-specific ROM bank mapping and per-song Saxman decompression. These require integration and verification before enabling playback.
- Existing Sonic 3 and Sonic 3 & Knuckles audio paths, fades and Stereo/Mono remain unchanged.
- The test user's Sonic 2 file `Sonic the Hedgehog 2 (JUE) [b7].bin` has a Sega header checksum mismatch (`D951` stored, `AB7D` calculated); this does not automatically render the driver invalid, but the revision needs caution. ROM is not redistributed.
