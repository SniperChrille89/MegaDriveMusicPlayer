# v0.70 — Musashi Windows AddressSanitizer fault localization

The user's v0.69 GitHub Actions run confirms that a C-only `m68k_init()` crashes even without Sonic 1 ROM. This excludes the Sonic ROM and player as the direct cause of that crash but **does not identify the bad instruction or memory access**.

This revision intentionally does not alter musical timing, sound chips, or Sonic 2/3/S3&K. It adds `.github/workflows/sonic1-memcheck.yml`: an x64 MSVC AddressSanitizer /Od /Zi rebuild of the entire 68000 dependency chain and a minimal isolated smoke test. It uploads `Sonic1-Musashi-ASan-Trace` even on failure. The trace is intended to identify source file/line or faulting access (instead of merely reporting "SegFault").

To run: GitHub Actions > Sonic 1 Musashi memory fault (ASan) > Run workflow. Open artifact Sonic1-Musashi-ASan-Trace, inspect `musashi_asan_console.txt` and `musashi_asan.*` files. If compiler or linker rejects sanitizers, inspect its exact build log. A green run would only prove initialization, **not Sonic 1 playback**.

No Sega ROMs or other copyrighted game assets are included. Musashi remains pinned to the same SHA as v0.69; the CPU root cause is not yet fixed or verified.
