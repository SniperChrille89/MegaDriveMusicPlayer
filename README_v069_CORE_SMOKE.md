# Sonic Soundtracker v0.69 — pinned Musashi + independent C core smoke test

This version does **not** claim Sonic 1 audio is fixed. The previous Windows
log proves `m68k_init()` faults before the 68000 has executed any ROM code.

Changes:

- Pin Musashi FetchContent to upstream commit `313ebf1bd9f4d0d93341eb5ce21fd8a119e9dbdd`
  instead of fetching the moving `master` branch. This revision is identified
  as upstream version 4.60 in a third-party vendoring reference; GitHub Actions
  remains authoritative for checking whether it builds here.
- Introduce `sonic1_musashi_core_direct_init`: a C-only program that calls
  Musashi's real `m68k_init` and `m68k_set_cpu_type`, bypassing our C++ Sonic 1
  driver construction, Sonic 1 ROM and Play action.
- Run that smoke test *first* in the Windows workflow, so no additional
  Desktop testing is necessary until native initialization succeeds.

If it still crashes: examine `Sonic1_68000_startup.log` from the existing
wrapped test and compare with `[CORE] entering m68k_init`. The direct smoke
fails independently if Musashi's generated opcode table is invalid; further
changes must follow evidence of the faulting Windows instruction/address.

All original Sonic 2/3/S3K audio paths unchanged. Do not distribute
copyrighted Sonic ROMs in this source archive. Third-party licenses need audit.
