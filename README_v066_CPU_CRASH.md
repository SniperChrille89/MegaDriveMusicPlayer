# v0.66 — Isolate real Windows Musashi crash

GitHub Actions reported that test #18 `sonic1_real_musashi_init_reset_and_rts` terminates with Windows 0xC0000409, despite 24 other tests passing. The failing test uses a synthetic ROM consisting of reset vectors and RTS; this proves the problem exists in the 68000 emulator integration before Sonic 1 sound-driver code is involved.

Changes:
- Emit flushed stage markers from the test before/after 68K construction, ROM load/reset, and RTS subroutine.
- Enable built-in `MDA_SONIC1_TRACE=1` logging for this CTest test, retaining the stage immediately preceding a Windows fail-fast crash.
- Upload startup trace from GitHub Actions even when the test step fails.
- No changes to Sonic 2/3/S3&K drivers, YM2612 synthesis or PAL compensation.

IMPORTANT: This is a diagnostic release, NOT a proven fix for the exception or Sonic 1 playback. Inspect the error log from GitHub Actions: `[68K-TEST] ...` should reveal the exact stage, and the `Sonic1-CPU-Crash-Log` artifact may contain finer-stage details.
