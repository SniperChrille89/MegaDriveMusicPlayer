# Sonic Soundtracker Desktop v0.84 — channel mixer and playlist UI

Based on v0.83, without replacing the ROM or audio engines.

## Calibrated baseline

The existing private mixer baseline remains unchanged: PSG 75%, FM 120%, DAC 110%, Master 100%, plus the already introduced playback-only +3.00 dB output trim.

The new visible controls are **relative** to that baseline. Every control starts at 100%, and its default multiplier is exactly 1.0; it does NOT replace the hidden per-bus baseline. These channels are FM1, FM2, FM3, FM4, FM5, FM6/DAC, PSG and Master. Their range is 0–200%. FM6/DAC is the single sixth YM output slot, used for DAC by Sonic's original driver. PSG uses its own mixer contribution.

At all-100% settings, the existing synthesis/reconstruction signal path does not run extra per-channel multiplication. The built-in 3 dB playback trim is still downstream of the mix, and Master 100% still means that same reference playback level.

## Rendering, UI and exports

- Channel trim changes apply only to live playback, via the existing 44.1 kHz audio engine.
- Offline 7-stem export uses a separate fresh engine with default 100%-relative channel trims. These controls do not affect exported stems or change prior export levels.
- Track list stays visible on the left. The currently playing row is gold-orange; selection alone receives a neutral background. No animations/timers for channel meters.
- Dark charcoal background, muted grey text, static sliders and explicit percent labels.
- The current track name is displayed on the right, with existing Play/Pause, Prev/Next, Stop, 50/60 Hz and export functions.
- Existing diagnostic YM-combined and optional low-pass controls remain accessible.

## Verification

24/24 portable CTest tests passed on Linux (new reference mix regression test included). The new test confirms exact default-PCM equality at 100% and verifies that the PSG trim reduces a PSG test signal without suppressing the YM baseline.

**Windows UI build, visual layout and real-ROM listening still require user/GitHub Actions verification.** The interface uses lightweight native Win32 controls. No claims are made that it matches a pixel-perfect rendering of the design mockups.
