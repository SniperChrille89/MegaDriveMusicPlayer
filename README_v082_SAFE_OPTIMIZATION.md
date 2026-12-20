# v0.82 — Windows build fix: selective optimization

The v0.81 GitHub Actions job crashed during `sonic1_musashi_core_direct_init` inside `m68k_init()`, before ROM playback. Unlike the proven v0.80 configuration, v0.81 enabled `/O2` on every target except `mda_m68k`. The exact optimization-sensitive cause is not yet isolated.

This revision restores the v0.80 `/Od /Zi /DNDEBUG` *project-wide default* for RelWithDebInfo, including the native Musashi smoke test, 68000 wrapper, and GUI player logic. It retains the v0.81 Sonic 1 DAC, stem-export and performance code.

A safe first performance step is to opt in individually to `/O2` for isolated hot paths: mda_wav_render (YM and rendering), mda_stem_export, mda_z80, mda_rom_audio, and `src/ym3438.c` plus `src/engine.cpp` compiled inside the GUI. No global optimization setting changes.

Expected tests: first direct Musashi initialization, then 68000 reset/RTS, then full CTest. Audible DAC and WAV stem correctness remain to be verified on Windows with a user's legally obtained ROM. No claim of passing Windows CI is made.
