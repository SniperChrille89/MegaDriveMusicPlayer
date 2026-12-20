# v0.60 — Sonic 1 SMPS 68000 bootstrap and safe subroutine return

## Concrete root cause identified

Stock Sonic 1 sound RAM starts at `$FFF000`. `$FFF009` is the current sound ID, which **must be initialized to `$80` (idle)**. The `CycleSoundQueue` routine checks that byte before moving the new track command from `$FFF00A` into the playback command slot. Versions through v0.59 reset the entire RAM to zeros but never established this sentinel, potentially **preventing all 19 songs from starting** even though the ROM catalog was correct.

## Changes

- `Sonic1MemoryMap::initializeSoundDriverIdle()` seeds `$FFF009` with `$80`. Called by `M68KDriver::reset()` before audio-only ROM execution; song ID remains original command byte in `$FFF00A`.
- Musashi instruction hook now catches the 68000 `RTS` trampoline **at** the fake RAM return address, with a safe NOP in case Musashi completes one instruction. Avoids accidental execution of opcode `$0000` / bus exceptions after each frame, while keeping a per-call CPU cycle budget.
- Standalone optional 68000 probe reports initial and final queue/current sound-ID values plus emitted YM2612/PSG writes.
- Portable memory regression checks both the `$FFF009` idle value and queue `$FFF00A` with original 68000 big-endian reads.

## Verification

- Portable Linux CMake unit tests run; source edits compiled.
- **Musashi cannot currently be fetched in this execution environment**, so the 68000 CPU hook and real Sonic 1 audio have not been executed against your ROM. The probe will build in GitHub Actions / a networked machine with `-DMDA_ENABLE_M68K=ON`, then run `mda_sonic1_68k_live_probe "Sonic the Hedgehog.bin" green_hill.vgm 81 5 60`.
- No ROM content is included in this archive.
- GUI Sonic 1 playback remains intentionally disabled until the real 68000 ROM execution produces verified FM/PSG commands. No changes were made to Sonic 2 v0.56 or Sonic 3 audio paths.

The repository also includes a dedicated GitHub Actions workflow `Sonic 1 real 68000 probe build` to compile the upstream Musashi bridge and publish a ROM-free Windows diagnostic executable.
