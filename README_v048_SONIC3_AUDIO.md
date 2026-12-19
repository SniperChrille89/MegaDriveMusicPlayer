# Sonic Soundtracker Desktop v0.48 - Sonic 3 original Z80 bootstrap (experimental)

- Verified Sonic 3 (E) original M68K sound initialization copies $1BFE bytes directly from $E6000 to Z80 $0000 and 16 default variables from $15D2 to Z80 $1C00. This replaces the incompatible S3K Kosinski bootstrap for Sonic 3 only.
- Stereo/Mono remains after synthesizer output, unchanged.
- Adds non-stage original SMPS music command labels ($18, $19, $1B, $1F, $25-$31) in addition to the 32 IDs referenced by the stage table. Names are from disassembly reference tables; not embedded ROM text.
- Original ROM is NEVER embedded in this project. Users load a locally owned binary.
- A dedicated `mda_s3_z80_probe` tool tests native Z80 execution and generates a VGM/WAV diagnostic with the user's ROM. Sound correctness must be confirmed by listening; a positive write count alone does NOT prove correct playback.
- WARNING: This is an experimental new original-driver adapter. Sonic 3 fade commands and all track transitions require separate end-to-end testing against actual hardware. The existing Sonic 3 & Knuckles bootstrap is untouched.

## Testing
- Run `mda_s3_rom_scan.exe "C:\path\to\Sonic3.bin"` to verify the standalone sound driver extraction (does not need to execute Z80).
- Run `mda_s3_z80_probe.exe "C:\path\to\Sonic3.bin" "sonic3.vgm" 01 "sonic3.wav"` (requires `MDA_ENABLE_Z80=ON`, as used by GitHub Actions).
- Open the Windows application built by `.github/workflows/windows.yml` and import Sonic 3.
- Existing Sonic 3 & Knuckles testing remains mandatory. The standalone Z80 driver has not yet been heard or compared to a console capture; do not call it audio-verified until that test succeeds.
