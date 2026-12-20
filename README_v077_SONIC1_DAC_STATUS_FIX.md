# Sonic Soundtracker Desktop v0.77 — Sonic 1 DAC status loop fix

The user's v0.76 screenshot reports `Sonic 1 original UpdateMusic failed to return at frame 0`.
Root cause identified from the **original user ROM bytes** at `$071B64`:
`08 39 00 07 00 A0 1F FD 67 14` = `BTST #7,($A01FFD).L; BEQ.S .driverinput`.
In Sonic 1, bit 7 CLEAR means the SMPS update proceeds. Bit 7 SET makes the routine release the bus and jump back to `UpdateMusic` repeatedly. v0.65 wrongly initialized Z80 RAM `$1FFD` with `$80`, trapping the core indefinitely.

### Changes
- Initialize `$A01FFD` to `0x00` (DAC ready) in `Sonic1MemoryMap::initializeSoundDriverIdle()`.
- Reverse the previous erroneous portable regression assertion.
- Add `sonic1_68k_dac_ready_branch_ret` using a synthetic Motorola 68000 program with the **actual BTST/BEQ/BRA opcodes and a return**; it checks the real Musashi call and never bundles game ROM bytes.

### Verification
- Portable build/tests run locally; Windows Musashi test requires Windows GitHub Actions.
- This fixes a definite first-frame infinite-loop cause but does not yet prove Sonic 1 emits audible music; original driver still requires valid SMPS initialization and Z80 DAC support.
- No Sonic ROMs are included. Z80 music engine and YM2612/PSG rendering code untouched.
