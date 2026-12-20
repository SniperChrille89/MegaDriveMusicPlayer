# v0.55 – Seamless PAL/NTSC switch (experimental)

- A PAL/NTSC click now queues a region change to the live original-driver Z80 session rather than resetting it and restarting the song.
- The render worker applies the change on the next generated video frame and writes Sonic 2 PAL flag ($1B97) / Sonic 3-family PAL flag ($1C02).
- CPU cycle / VGM sample timeline remains monotonic. A new frame-scheduling epoch anchors the current Z80 cycles, so frame scheduling can change from 50 to 60 Hz and back without reinterpreting elapsed frames.
- FM/PSG/DAC state, RAM, bank selection, music position and original fade mechanism are preserved. ROM changes still reset the emulator as before.
- The native chip clocks and already-generated VGM header stay at the **session's original region clock**, even after an in-session region switch. This intentionally prioritizes uninterrupted music and stable pitch; it is **not a bit-perfect emulation of a physical PAL-to-NTSC clock swap**.
- Audio render jobs can be ahead by ~450 ms in Sonic 2; region selection takes effect when the next queued native render chunk reaches the frame boundary, not instantaneously in already buffered audio.

## Test

Play Sonic 2 Chemical Plant in 60Hz, switch live to 50Hz, use Stop (five-second fade), select Emerald Hill, and return live to 60Hz. Check that the selected song does not restart upon a region switch, fade-out still works and tempo does not get stuck slow. Verify diagnostic `Hz active`, `PALflag` after the next chunk. Compare Sonic 3 and S3K live switches for regressions.

Portable regression covers timing epochs only; true Windows audio behavior and exact musical timing need user validation.
