# Sonic Soundtracker Desktop v0.85.3 — Stop/resume stream deadlock

Based on v0.85.2.

## Corrected
- ROM CPU frame refills now continue even if the PCM/VGM timeline is exactly exhausted after Stop. Previously a strict `generated > consumed` guard permanently disabled refills at equality, causing an unresponsive music restart.
- Native fade completion no longer suspends CPU frame generation.
- As a fallback, if the renderer has genuinely reached a terminal state, a newly requested song cleanly rebuilds its ROM session after waiting for its prior worker; ordinary transitions continue sharing the original driver.
- Preserve SFX-on-idle behavior added in v0.85.2.

## Verification
The new refill unit test passes locally with g++/C++17. Windows build and actual Sonic ROM playback still require user verification; test Start > Stop (finish fade) > SFX > new song > Stop > restart same song.
