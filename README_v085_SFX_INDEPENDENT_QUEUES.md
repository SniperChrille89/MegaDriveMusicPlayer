# Sonic Soundtracker Desktop v0.85 – Original-driver SFX queues

This version adds a second scrollable SFX list under the existing music list.

## Controls

- Load one of the four supported Sonic ROMs as usual.
- Start any song from the upper list.
- **Single-click** an entry in the lower list to trigger that SFX, including repeatedly clicking the same entry.
- The SFX is sent to the game's actual original music-driver SFX queue. It is not a WAV sound, a second emulator, or a switch to another song.
- Music playback, fades, the channel mixer, PAL/NTSC logic, WAV/stem export and audio devices remain otherwise unchanged.

## Command paths

- Sonic 1: original 68000 SMPS sound queue 1 at `$FFF00B` (music at `$FFF00A`). Original 68000 driver retains SFX priority/track override control.
- Sonic 2: original Z80 Queue0 at `$1B89` (music QueueToPlay at `$1B88`).
- Sonic 3 / Sonic 3 & Knuckles: original Z80 SFX mailbox at `$1C0B` (music at `$1C0A`).
- Inputs are transferred via an atomic request; emulated CPU/RAM are touched exclusively by the owning render worker at a game-frame boundary.

## SFX tables

- Sonic 1: `$A0`–`$D0` (including one special SFX ID).
- Sonic 2: `$A0`–`$F0` (do **not** mistake S2 SFX `$E0`–`$F0` for S3 music commands).
- Sonic 3 / S3&K: `$32`–`$D8`.
- Established names are shown for select IDs, while remaining entries use honest hex-ID labels instead of inventing titles.

Original game sound drivers decide which FM or PSG channels are temporarily overridden, which sounds take precedence, and when normal music control returns. The implementation delegates those decisions to those original drivers. Game-specific behavior is **not yet confirmed by listening tests** for all four ROMs, and revision compatibility should be checked before release.

## Testing

- 25/25 Linux portable CTest tests pass, including the SFX mailbox/ID range regression test.
- C++ Windows GUI, Musashi/Z80 full CPU execution and the original driver SFX audio output **still require GitHub Actions Windows build and listening tests**.
- Desktop v0.84 remains the proven regression fallback.

References for driver command addresses and IDs:
- https://github.com/sonicretro/s1disasm/blob/AS/s1.sounddriver.asm
- https://github.com/sonicretro/s2disasm/blob/master/s2.sounddriver.asm
- https://github.com/sonicretro/s2disasm/blob/master/s2.constants.asm
- https://github.com/sonicretro/s3ddisasm/blob/master/smps_s3d.asm

No Sega ROMs or SFX audio samples are included.
