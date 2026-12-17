# Mega Drive Music Player v0.40 – Original Sonic 3K fade in 7-stem WAV export

Starting with v0.39.1, the **Export 7 Channel WAVs** dialog offers three radio choices:

- **None** – no fade (all stems end at the configured total time).
- **3 seconds** – send Sonic 3K original `$E1` command at the start of the final 3 seconds.
- **5 seconds** – send `$E1` at the start of the final 5 seconds (default).

The fade duration **is included in** the requested length. `7:00` with 5-second fade means normal playback up to approximately `6:55`, then the original 40-step FM fade until `7:00`. The sound-driver code performs its own PSG/DAC behavior; no post-render amplitude automation or manual FM TL modifications are applied.

The export uses a **single continuously running Z80/YM2612/PSG session** for all seven stems. The command is queued once, the five-frame rendering chunk is split at the fade boundary, and the 500,000-cycle initialization offset is accounted for (to within a video frame). Existing audio rendering and PCM sample format are unchanged.

The 7 WAV files continue to use 44,100 Hz / 16-bit stereo with the exact total PCM frame count. Partial files and size validation from v0.39.1 remain in place.

## Build and verification

- Portable CMake/CTest suite: 12 tests passing, including new PAL/NTSC fade schedule test.
- A C++ unit test verifies 0/3/5-second options for 50/60 Hz and 5–3600-second exports.
- The optional ROM integration test (`MDA_TEST_SONIC3K_ROM`) now requests a 7-second export with 3-second fade, checking all seven WAV lengths; requires Z80 support and a locally supplied game ROM.
- Windows GUI build, full Sonic 3K end-to-end listening and multi-minute exports **not verified** in this environment. Previous report of 7:00 yielding 1:04 cannot be considered resolved by this change.
