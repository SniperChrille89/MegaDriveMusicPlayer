# v0.83 – Default playback trim (+3 dB)

Based on stable v0.82. The Windows live audio path now applies a fixed linear
+3.00 dB (x1.4125375446) gain **after** FM/PSG/DAC summing and optional analog
low-pass, and **before** conversion to signed 16-bit PCM.

- The existing PSG/FM/DAC gains, native Sonic 1 DAC, original Z80/68000 drivers,
  timings, fades, master volume slider defaults and 50/60 Hz remain unchanged.
- The GUI Master slider remains at 100% by default. This is now 3 dB stronger
  on the live playback path than in v0.82.
- Offline WAV and seven-channel stem exports are intentionally **not** boosted.
  They preserve their previous reference PCM levels; +3 dB can be applied
  afterwards by the user if desired. The playback boost therefore **does not**
  alter exported audio or its prior channel summation behavior.
- No limiter or compression. A sufficiently hot song may clip at 0 dBFS,
  so check actual sample peaks with full-length tracks before release.
- Android app not included in this Desktop source archive. Apply the identical
  playback-only 1.4125375446 gain in Android immediately before final PCM16
  conversion, not to the existing system volume controls. Android was not
  modified or built in this version.

Verification: 23/23 portable CTest tests passed under Linux, including a new
linear-gain and unmodified-stems regression. Windows GitHub Actions build and
full ROM listening tests still need confirmation.
