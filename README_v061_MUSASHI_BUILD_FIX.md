# v0.61 – Windows build corrections for Sonic 1 Musashi probe

This version fixes two errors from the v0.60 GitHub Actions Windows build log:

1. `src/player.cpp` referenced `activeRomStream` in a seek guard even when `MDA_ENABLE_Z80=OFF`. It now declares the flag for both modes, retaining the original Z80 behavior.
2. The Musashi optional target compiled the 68k CPU/FPU but omitted its SoftFloat implementation. The `mda_m68k` library now compiles upstream `softfloat/softfloat.c`, resolving the missing `floatx80_*`, `int32_to_floatx80`, and related symbols shown in the linker errors.

This is strictly a build fix. It does **not** make Sonic 1 audio playable in the main GUI. GitHub Actions with `MDA_ENABLE_M68K=ON` and the real Windows compiler is still the authoritative build check. No ROMs are included.
