# Sonic Soundtracker Desktop v0.53 — Sonic 2 timing diagnostics

This version adds measurements rather than a guessed tempo correction.

While Sonic 2 plays, the status line refreshes every ~3 seconds:
- `active Hz`: region in the actual Z80 session (not simply the selected radio button).
- `audio`: milliseconds the audio engine has rendered from its trace.
- `wall`: milliseconds since the session was created.
- `frames`: Sonic 2 Z80 frames simulated.
- `IRQ pending`: counts at VBlank before/after Z80 execution. These counters may include intentionally delayed interrupts during DAC processing; they are diagnostic, not automatically errors.
- `silence`: PCM samples padded because the asynchronous Z80 trace had not arrived in time. A nonzero value means the sound timeline can lag behind wall time.

## Why
The reported Sonic 2 music runs steadily at roughly 80–90% of expected speed in both PAL and NTSC. Earlier buffer changes did not solve this. We must distinguish trace-render underrun, running-region mismatch, and missing Z80 VBlank execution before changing the tempo. The driver audio, fade-out, FM and PSG logic remain unchanged.

## Test procedure
1. Load the Sonic 2 ROM and start Chemical Plant Zone. Let it play 12–15 seconds. Record the status line (including `audio`, `wall`, `frames`, `IRQ pending`, `silence`).
2. Select NTSC 60 Hz **and restart the song**, since the current version does not switch the active Z80 session's region live. Repeat 12–15 seconds. The line says `active Hz` to prove the actual region.
3. Keep v0.52 as reference. No speed correction has been applied yet.

The measurement is on the application's own audio render position, not direct audio device samples played, so small leads/lags are expected. Consistent deviations ~10–20% are significant.
