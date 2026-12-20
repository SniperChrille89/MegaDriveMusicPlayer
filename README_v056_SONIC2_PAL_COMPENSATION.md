# v0.56 Sonic 2 PAL music timing fix (experimental)

This version corrects Sonic 2 PAL driver initialization during live region switching. Sonic 2 source `s2.sounddriver.asm` uses `IsPalFlag AND zPalModeByte` before taking the `zPALUpdTick` extra-update path. v0.55 wrote only IsPalFlag (`$1B97`), but `zPalModeByte` (`$0007`) is zero in the stock driver, disabling the compensation.

For Sonic 2 only, write both mode bytes and initialize `$12FE` tick to 5 on entry to PAL. In NTSC, disable compensation. This applies both at Z80 session start and at live 50/60 Hz transitions. No emulator reset or song restart. Sonic 3 and S3K code paths unaffected. Sonic 1 will deliberately retain its pronounced PAL slowdown when implemented.

Caveats: compatibility of these addresses with different Sonic 2 revisions is not yet established. Real Windows playback and seamless switching must be tested. The fix is grounded in the uploaded Sonic 2 JUE ROM and Sonic Retro driver disassembly.
