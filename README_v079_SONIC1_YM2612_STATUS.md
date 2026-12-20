# Sonic Soundtracker Desktop v0.79 – Sonic 1 YM2612 status polling

## Observed failure
The Windows UI reported `UpdateMusic failed to return at frame 1 (PC=$C572750, DAC=$00)`.
Note: `$C572750` masked to the 68000 address bus (24 bits) is `$572750`, **not** `$072750`. The previous hypothesis that the PC value *directly* proved the busy loop at `$072750` was incorrect.

## Independently identified bug and fix
The stock Sonic 1 ROM contains the YM2612 write routine near ROM `$072730..$072770`, which polls bit 7 of the YM2612 status register at `$A04000`. Our SoundBus defaults to returning the last latched YM port byte when `emulateYmStatusReads` is disabled. A previous write with bit 7 set then looks like an eternally busy YM2612.

The Sonic 1-specific memory bootstrap now activates `SoundBus::emulateYmStatusReads(true)`. The current minimal bus consistently returns ready (busy bit 7 = 0), while retaining every FM/PSG output register write. This change is limited to Sonic 1's own bus and does not change the Z80-driven Sonic 2/3/S3&K engines.

## Validation and limitations
The extended memory-map regression test writes `$B4` and `$A4` into YM address latches and asserts that `$A04000/$A04002` status returns clear, without dropping subsequent writes. The portable tests can run without fetching Musashi.

This is a **real status-port emulation fix**, not proof of working music. Without running the original ROM via Musashi on Windows, the remaining bad-PC value, driver bootstrap, full DAC, and audible Green Hill playback are NOT verified. Do not claim Sonic 1 now plays unless an actual audio test passes.

No Sega ROMs are included.
