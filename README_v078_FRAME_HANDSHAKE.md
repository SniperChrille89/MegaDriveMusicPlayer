# v0.78 — Sonic 1 DAC between-frame acknowledgement (experimental)

**Observed:** v0.77 executed Sonic 1 UpdateMusic at frame 0, but failed to return at frame 1. This is progress, not the same failure as frame 0.

**Change:** Sonic 1 uses a 68000 music driver and Z80 DAC processing. In the audio-only backend, the Z80 is not scheduled at all, so a busy status at $A01FFD can persist indefinitely. Between VBlank updates, the dedicated Sonic 1 engine now clears only that busy bit if set to model the Z80 acknowledging completion. The byte's other seven bits are preserved; Sonic 2/3/S3K code is untouched.

**Failure visibility:** if another stall occurs, the error now includes the 68000 PC and current DAC status (both hexadecimal), rather than only the frame number.

**Limitations:** This is a plausible corrective emulation of a missing Z80 acknowledgement, not yet validated against the actual Windows run. It does NOT implement Sonic 1 DAC/PCM drums or guarantee audible music. Build and verify with Windows Actions before claiming full playback.
