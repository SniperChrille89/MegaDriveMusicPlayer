# Sonic Soundtracker Desktop v0.46 — stereo/mono + ROM music references

## Playback
- Added `Mono playback (L + R mix)` checkbox, default off (original stereo).
- Stereo-to-mono uses `(left + right) / 2` with 32-bit intermediates, copied to both output channels.
- Downmix is after rendering and before `waveOutWrite`, so it works for VGM and supported ROM playback and does not change emulator state.
- The stereo 7-stem WAV export stays unchanged; mono affects live speaker playback only.
- Output format remains stereo 16-bit PCM even in mono mode, so stereo DAC initialization and panning are unaffected.

## ROM discovery
- Sonic 3 $4680 level playlist: 48 bytes, duplicate music command IDs grouped (one row per unique command).
- First 14 level/act slots use reference labels.
- Other IDs are presented as `Unidentified music [$XX] (ROM slots ...)`, not invented song names.
- The positions are zero-based, and all ID bytes are taken from the imported ROM.
- IMPORTANT: There is not yet a verified sound-driver master music-pointer table parser, or true complete sound test enumeration. Do not equate every playlist position with a distinct song.
- Sonic 3 standalone still scan-only; audio playback needs the original driver implementation.

## Checks
- Portable `mda_test_rom_catalog` and `mda_test_stereo_mono` tests.
- Windows WinMM UI code requires Windows or GitHub Actions for final build and runtime testing.
- User ROM is not redistributed in project archive.
