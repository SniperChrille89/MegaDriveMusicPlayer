# v0.73 — MSVC Musashi Release optimization isolation

## Evidence
- In GitHub Actions, the `build-native` RelWithDebInfo Musashi smoke test compiled with `/Od` prints `m68k_init returned`, `m68k_set_cpu_type returned`, and exits with code 0.
- The full Windows Player `Release` build runs the direct Musashi test with MSVC Release flags (notably `/O2`) and segfaults immediately after `entering m68k_init`.
- This comparison supports an **optimization-sensitive integration defect**, although it does not prove which specific C source line is responsible. Stack size also differs in prior builds; the fix must be validated on the same Release job.

## Change
`mda_m68k` is compiled with `/Od` on MSVC Release only, leaving the desktop executable and the Z80, YM2612, PSG and WAV code optimized. No changes were made to Sonic 1 sound commands or to the other games.

## Acceptance criteria
1. `Build Windows Player` must pass `sonic1_musashi_core_direct_init` in Release.
2. Full `ctest --test-dir build -C Release --output-on-failure` must then pass `sonic1_real_musashi_init_reset_and_rts`.
3. Only after these tests succeed should Sonic 1 music output be attempted in the GUI.

This is a focused workaround awaiting Windows verification; it is **not** a confirmed Sonic 1 playback fix.
