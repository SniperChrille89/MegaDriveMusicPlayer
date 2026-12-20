# v0.67 — Exact Windows Musashi exception diagnostics

v0.66 Windows test #18 logs `Musashi init: entering` followed by `SEH: Musashi init access violation`. This proves the 68000 core fails before Sonic 1 ROM load; the previous guard combines `m68k_init()` and `m68k_set_cpu_type()` into one SEH block, obscuring the fault site.

v0.67 separates both phases, logging entry/exit of each; it records Windows exception code, faulting instruction address, and failed read/write/execute address for initialization, reset and execution. This is diagnostic only; it is **NOT** a proven crash fix and does **NOT** confirm any Sonic 1 audio playback.

Windows GitHub Actions: run Build Windows Player. From the failed job's `Sonic1-CPU-Crash-Log` artifact open `build/Sonic1_68000_startup.log` and share the complete log. Test #18 should fail safely with a detailed error report rather than hiding the fault. The Sonic 2/3/S3&K paths were not modified.
