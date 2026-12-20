# v0.68 – Two internal ROM music engines in one Desktop player

The Windows UI still has one Open ROM / song list / Play / Stop / Pause /
fade / region / audio output. ROM identification now calls
`mda::createRomMusicStream` in `src/hardware/rom_engine_selector.cpp`.

* Sonic 1 -> `mda_sonic1_engine` (68000 SMPS and dedicated Sonic 1 sound RAM).
* Sonic 2, Sonic 3, Sonic 3 & Knuckles -> **unchanged** `mda_rom_audio` / Z80 engine.
* Unknown ROM -> explicit error, never a silent fallback to a wrong engine.
* Both still implement the existing `RomMusicStream` interface and drive the
  shared `MegaDriveEngine` YM2612 / PSG / DAC output in the Windows player.
* Sonic 1 is compiled in an independent library and *not linked into*
  `mda_rom_audio`, so regressions in Sonic 1 cannot modify Sonic 2/3 code.
* `sonic_rom_dispatch_68000_vs_z80` tests dispatch for all four game families.

**Important:** this is a real architectural refactor, NOT a validated Sonic 1
music fix. The Windows Musashi `m68k_init()` access violation has not yet been
fixed. Until that is fixed, Sonic 1 may still fail to start; the other three
engines remain unchanged. No Sega ROMs are included. Distribution additionally
requires an audit of every third-party emulator component's license.
