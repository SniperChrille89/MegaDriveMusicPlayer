# v0.39 – PAL ROM clock and WAV export integrity

- ROM-generated VGM now declares its actual PAL/NTSC rate at header offset 0x24. Previously it was 0, triggering a second PAL/NTSC chip-clock conversion in MegaDriveEngine. PAL ROM rendering now uses its actual PAL chip clocks once (not twice). This does **not** make PAL hardware identical to NTSC; authentic PAL hardware retains its ~0.9% lower pitch.
- Seven WAVs are written to .partial paths, validated against the requested duration, and only then renamed as complete .wav files. If processing fails, incomplete files are removed rather than being presented as valid exports.
- The GUI displays the requested export duration and receives incremental progress updates. A finished export validates 44 + durationSeconds * 44100 * 4 bytes in every stem.
- A 7:00 stereo 16-bit WAV at 44,100 Hz must contain exactly 18,522,000 PCM frames and measure 74,088,044 bytes, per file.
- A full 7-minute Sonic 3K ROM export and Windows GUI build have NOT been run in this environment. If export still stops at 1:04, report the status/error message and actual WAV byte size.
