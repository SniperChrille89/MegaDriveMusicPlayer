# v0.75 – Stable CPU build baseline (no new claims of Sonic 1 playback)

## Why this approach
GitHub Windows `RelWithDebInfo` + `/Od` passed the isolated native Musashi `m68k_init` / CPU selection smoke test, whereas ordinary Release failed. The Windows application had continued to build Release. This switches the *entire Windows player pipeline* to the *configuration that demonstrated success for init*, without affecting the actual source logic of Sonic 2/3/S3K.

## Changes
- Build Windows Player: x64 RelWithDebInfo, explicit `/Od /Zi /DNDEBUG` for C and C++. This is intentional and may decrease performance.
- Fail early on native Musashi init, then on synthetic reset/RTS. Don't package an EXE until all tests pass.
- Package from `build/RelWithDebInfo/`.
- Explicit marker about Sonic 1 live audio not yet verified.
- Optional Sonic 1 probe uses the same RelWithDebInfo build.

## Next objective
If both 68000 tests pass, use the existing probe with user's private Sonic 1 ROM to verify *actual chip register writes*. Do not claim Sonic 1 playback solely based on green synthetic tests.

## No commercial ROMs
No ROMs included.
