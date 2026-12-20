# v0.59 — Sonic 1 user-ROM-verified Motorola 68000 music entry

## Verified against the user-provided 512 KiB Sonic the Hedgehog ROM

- ROM Sega product `GM 00001009-00`, copyright (C)SEGA 1991.APR.
- `UpdateMusic` subroutine starts at cartridge offset `$071B4C`.
- Verified both a 68000 Z80-bus-request instruction prologue, terminal Z80 bus release + `RTS`, and actual ROM-internal `JSR` references (not blind address assumptions).
- Corrected the ROM music-table detector: channel data pointers are **signed** 16-bit SMPS-relative offsets. In the uploaded ROM, all **19/19** song headers now validate and the table is identified at `$071A9C`.

## New code

- `locateSonic1SoundEntry`: conservative ROM-dependent Motorola 68000 `UpdateMusic` locator.
- `mda_sonic1_68k_live_probe`: **experimental** optional standalone executable that runs the supplied ROM's music update subroutine in Musashi once per V-blank, posts song IDs through `$FFF00A`, records real YM2612 / PSG register writes to VGM and reports failed returns. It needs `-DMDA_ENABLE_M68K=ON`, which downloads upstream Musashi at CMake configure time. Only available if your build environment has network access.
- New signature validation test. ROM bytes excluded from this source package.

Example after enabling M68K and building:

```
mda_sonic1_68k_live_probe "Sonic the Hedgehog.bin" sonic1_green_hill.vgm 81 5 60
```

This test is **NOT** yet routed into the Windows GUI player; playback still requires working 68000 driver state and DAC Z80 driver initialization. This experiment is intended to show *whether original ROM instructions reach the sound chips*, not as a validated finished player. If 68000 execution stalls or VGM is silent, it explicitly fails. It has not yet been successfully run with Musashi here. No claims of actual working Sonic 1 playback should be made before an audible test.

**Do not change Sonic 2 v0.56 PAL timing, fade or Sonic 3 audio.**
