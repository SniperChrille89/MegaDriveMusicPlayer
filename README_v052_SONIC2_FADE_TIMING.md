# Sonic Soundtracker Desktop v0.52 – Sonic 2 fade and stream timing repair

## Sonic 2 original fade-out
The Sonic 2 sound driver's `zUpdateFadeout` routine checks FadeOutDelay ($1B85)
**before decrementing**. If it is nonzero, the routine decrements and returns;
only zero performs the next FM and PSG attenuation step. In v0.51 our frame
scheduler erroneously wrote 1 each time a fade step was due, preventing the
original FM fade loop from being entered reliably. The scheduler now sets **0**
for due frames, holds the counter at $7F when the next step is not due, and
accepts any valid initial 1..40 count. DAC is stopped by Sonic 2's own driver.

## Sonic 2 timing / PCM starvation
The desktop worker previously generated only **one** Sonic 2 video frame at a
time (16.7–20 ms) and maintained just 60 ms of look-ahead. If the asynchronous
Z80 + DAC generation was late, Windows would receive a buffer containing zeros
without advancing the emulated song timeline. The music therefore sounded slower
than it should, even when both PAL and NTSC clocks were correct.

Sonic 2 now starts by requesting **30 frames**, refills in **8-frame** blocks,
and starts a refill when ahead is below **450 ms**. Sonic 3 and Sonic 3 & Knuckles
retain their v0.51 buffering policy. These changes do not multiply Z80 clock
speed, pitch-shift, alter the ROM or fake extra game interrupts.

## Validation
Portable fade scheduler test simulates the Sonic 2 driver's actual delay/volume
step semantics and confirms all 39 audible ramp steps plus final mute, including
FM. Full Windows / real Z80 playback still requires GitHub Actions and a human
listening test with the user's own ROM. A new `Sonic 2 audio buffer underrun` diagnostic appears in the status bar
if the Z80 trace runs dry during playback. Report the total silent samples if
tempo is still wrong, so we can distinguish real-time starvation from a
Z80/tempo register issue. If there are no underruns but tempo still sounds
slow, inspect Z80 VBlank and native tempo state next, not an artificial
speed multiplier.
