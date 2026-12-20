# v0.58 — Sonic 1 68000 execution infrastructure (experimental)

## What changed

- Added a guarded Musashi `M68KDriver::callSubroutine` runner with an emulated 68000 stack and return sentinel. Its entry point MUST be located and verified for each user-supplied Sonic 1 ROM. This is a genuine CPU subroutine execution path, not synthetic song rendering.
- Added `queueSound` for Sonic 1's authentic SMPS sound queue ($FFF00A), independent of the Sonic 2 Z80 command mailbox.
- Added a drift-free 50/60 Hz frame scheduler. Sonic 1 purposely has no Sonic 2-style PAL compensation; at 50 Hz the music driver receives 50 updates/s versus 60 updates/s at NTSC.
- Extended FM dual-port and sound-queue memory regression tests. Sonic 2, 3 and 3&K source and audio pipelines are unchanged.

## Critical limitations

**Sonic 1 does NOT yet play music through the GUI.** This implementation supplies CPU subroutine execution machinery but not a verified Sonic 1 sound routine ROM locator, its initialization sequence or Z80 DAC sample playback. It is not safe to guess entry points from a disassembly address and enable playback on arbitrary ROMs.

The Musashi interpreter is optional (`-DMDA_ENABLE_M68K=ON`) and fetches the upstream source during CMake configuration. Offline/portable tests only validate interfaces and scheduling, not live 68000 playback. This package does not contain copyrighted ROM bytes. For next steps, a clean user-supplied Sonic 1 cartridge ROM is needed to validate a verified sound driver init/update routine and original Z80 DAC program.

See source: sonicretro/s1disasm `s1.sounddriver.asm`, `sonic.asm`. Do not modify the stable v0.56 Sonic 2 PAL mechanism.
