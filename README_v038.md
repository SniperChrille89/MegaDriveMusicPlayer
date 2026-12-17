# Mega Drive Music Player v0.38 — Original S3K fade step scheduler fix

## Root cause corrected

In v0.37.1, `OriginalFadeClock::prepare()` wrote `2` to the Z80 fade delay counter ($1C0F) while waiting for the next scheduled attenuation step. The original Z80 routine decrements that counter each update, so a value of `2` was NOT a hold: it still allowed one fade step every two frames. Thus all 40 FM attenuation steps could complete in ~80 frames (~1.6 s PAL / 1.33 s NTSC), while the host UI waited for 3 or 5 seconds and then abruptly stopped/replaced the track.

v0.38 uses a genuine per-step gate: when the next original Z80 step is not yet due, the delay counter is held at `0x7F`; when a step is due, the counter is set to `1`. All 40 attenuation steps are performed by the ROM's existing Z80 `$E1` fade routine. No custom FM operator total-level changes, PCM gain fades, PSG/DAC register rewriting, or alterations to the v0.25 YM2612 audio reconstruction.

## Intended playback behavior

- Stop: 5-second original Z80 FM fade; PSG and DAC handled by the game's own fade routine.
- Next/previous/select another track: 3-second original Z80 FM fade.
- Select pending new track again: immediate switch.
- PAL and NTSC timing preserved.

## Tests

`tests/test_original_fade_clock.cpp` now checks the exact number of completed original attenuation steps on EVERY frame against the expected 40-step schedule, testing 150, 250, 180, and 300-frame fades with several simulated prior loop counts. This catches the previous bug, which the old test missed because it checked `finished()` time instead of step timing.

All 11 portable CTest tests pass on Linux (BUILD_TESTING=ON, MDA_ENABLE_Z80=OFF). Windows MSVC build, actual Z80 ROM playback, and long-loop listening must still be verified on the user's computer through GitHub Actions. The simulation does not prove the real driver has no further loop-related bug.
