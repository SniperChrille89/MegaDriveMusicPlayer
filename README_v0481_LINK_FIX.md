# v0.48.1 — GitHub Actions linker fix

Fixes `LNK2019 unresolved external symbol mda::inspectRom(...)` while linking `mda_test_stem_export` in the Z80-enabled Windows build.

Cause: `src/hardware/rom_audio.cpp` now calls `mda::inspectRom()` (implemented in `mda_rom_catalog`), but `mda_rom_audio` did not declare a link dependency on that library. The main Windows app linked the catalog explicitly and therefore succeeded, whereas the stem-export test inherited `mda_rom_audio` without the catalog.

Change: `target_link_libraries(mda_rom_audio PUBLIC mda_z80 mda_sonic_driver_image mda_rom_catalog)`.

This also propagates the catalog link requirement transitively to other consumers of `mda_rom_audio`. No emulator, timing, GUI, ROM data or audio logic changed.

Test: portable build + ctest in local Linux environment. Windows MSVC GitHub Actions build must still be verified after push.
